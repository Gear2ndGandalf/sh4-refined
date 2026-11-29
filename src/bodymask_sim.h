// v3.62 HB362: the body mask, the pure part (test\bodymask_sim_test.c, test\build_bm_test.cmd). No game memory, no
// device: every rule bodymask.inc and hudbars.inc ask. Plan: staging\v362_feedback\w6_bars\PLAN.md.
//
// USER_FEEDBACK_v361 issue 6: "Enemy health bars appear through our character in all filters and on no filter." The bars
// are drawn at the HUD call 0x4EFBFD, after the 3D pass, so they lie over everything. There the depth buffer is no use
// (the light grid 0x433F00 writes depth 0.000596 over the screen in lit rooms: KB 147, FQ360), so the bodies are marked
// earlier, at Depth of Field's frame hook 0x4EFBCA (before the light grid; the scene's depth whole), in three stencil
// bits of their own:
//   1. for each body (the player, companion Eileen, Cynthia) a screen box around her (BM_HALF wide each side, BM_TOP
//      tall, from the 8 projected corners: BmBoxFrom) is drawn with no colour and no depth write at the depth of a
//      point BM_BACK behind her centre (along the eye's ray: bodymask.inc BmAddBody), depth test LESS (the depth is reversed, near large: the quad's z below
//      the scene's = the scene is nearer than that point); where it passes, the body's bit is set (REPLACE);
//   2. at the HUD call each bar asks which bodies hide it (BmBarMask): a body whose threshold lies in front of the bar
//      (and in front of the enemy's own body: BM_OWN_FRONT); the bar is drawn with the stencil test EQUAL 0 on those
//      bits, so it is hidden pixel by pixel where something nearer than her back threshold was drawn inside her box;
//   3. the bits are cleared again over the marked boxes at the HUD call, whatever happens in between.
// Every marked pixel holds a drawn surface nearer than the threshold, and the threshold is nearer than the bar, so a
// hidden pixel is always a pixel where something really stands in front of the bar: her body, what she holds, what is
// in front of her (the floor at her feet from above: a bar is never under the floor). Never the enemy's own body: a bar
// is tested against a body only when the enemy's centre lies BM_OWN_FRONT (a boss BM_OWN_FRONT_BOSS) beyond the
// threshold, so its own surfaces are behind the threshold and never marked as nearer. A bar moved from its place (held at
// the view's edge, pushed inside the viewport) is never tested: its pixels are not where its depth is.
#ifndef BODYMASK_SIM_H
#define BODYMASK_SIM_H

#define BM_N 3                 // bodies: 0 the player, 1 companion Eileen, 2 Cynthia
#define BM_BIT_PLAYER  0x40u   // three of Depth of Field's top four stencil bits (dof_sim.h DOF_STENCIL_MASK 0xF0): DoF
#define BM_BIT_EILEEN  0x20u   // clears them before and after its own pass (both before ours at 0x4EFBCA); Item Shine's
#define BM_BIT_CYNTHIA 0x10u   // see-through mark is 0x80 (items_draw.inc SP_STENCIL_BIT): never touched here
#define BM_BITS (BM_BIT_PLAYER | BM_BIT_EILEEN | BM_BIT_CYNTHIA)
#define BM_HALF  80.0f         // the box's half width round her feet (x and z, world units): arms, a held weapon
#define BM_TOP   420.0f        // its top above her feet (Henry is about 330 tall: Item Shine's capsule; a raised weapon)
#define BM_FOOT  12.0f         // its bottom below her feet
#define BM_CHEST 165.0f        // her depth point above her feet (the capsule's middle, as Item Shine's SpAddOcc)
#define BM_BACK  35.0f         // the threshold behind her centre (view depth): her back, her hair
#define BM_OWN_FRONT      50.0f   // how far an enemy's body may reach toward the camera from its centre (its own surfaces
#define BM_OWN_FRONT_BOSS 180.0f  // stay behind the threshold); bosses (Walter / the Bodies, the Wall boss) are bigger
#define BM_PAD   2.0f          // pixels added round the box
#define BM_SEG_MAX 16          // draw segments a frame (hudbars.inc: at most HB_DRAW_MAX bars + the rings)

static const unsigned kBmBit[BM_N] = { BM_BIT_PLAYER, BM_BIT_EILEEN, BM_BIT_CYNTHIA };
static const char *const kBmName[BM_N] = { "the player", "companion Eileen", "Cynthia" };

// the 8 corners of her box (world, y down): bit 0 x, bit 1 z, bit 2 the top
static void BmCorners(const float feet[3], float c[8][3])
{
    int i;
    for (i = 0; i < 8; ++i) {
        c[i][0] = feet[0] + ((i & 1) ? BM_HALF : -BM_HALF);
        c[i][1] = feet[1] + ((i & 4) ? -BM_TOP : BM_FOOT);
        c[i][2] = feet[2] + ((i & 2) ? BM_HALF : -BM_HALF);
    }
}

typedef struct { float x0, y0, x1, y1; } BmRect;
enum { BMB_NONE, BMB_BOX, BMB_VIEW };  // BmBoxFrom's answers
// The screen box of the projected corners (ok[i] = corner i is in front of the camera; sx / sy its pixels), padded and
// clipped to the viewport. A corner behind the camera (the camera is inside or close to her box: an over-the-shoulder
// view) gives the whole viewport: still only what is nearer than her threshold is marked. BMB_NONE: nothing on screen.
static int BmBoxFrom(const float *sx, const float *sy, const int *ok, int n, float vx, float vy, float vw, float vh, BmRect *r)
{
    float x0 = 1e30f, y0 = 1e30f, x1 = -1e30f, y1 = -1e30f;
    int i;
    if (n <= 0 || !(vw > 0.0f) || !(vh > 0.0f)) return BMB_NONE;
    for (i = 0; i < n; ++i) {
        if (!ok[i]) {
            r->x0 = vx, r->y0 = vy, r->x1 = vx + vw, r->y1 = vy + vh;
            return BMB_VIEW;
        }
        if (sx[i] < x0) x0 = sx[i];
        if (sx[i] > x1) x1 = sx[i];
        if (sy[i] < y0) y0 = sy[i];
        if (sy[i] > y1) y1 = sy[i];
    }
    x0 -= BM_PAD, y0 -= BM_PAD, x1 += BM_PAD, y1 += BM_PAD;
    if (x0 < vx) x0 = vx;
    if (y0 < vy) y0 = vy;
    if (x1 > vx + vw) x1 = vx + vw;
    if (y1 > vy + vh) y1 = vy + vh;
    if (!(x1 > x0 + 0.5f) || !(y1 > y0 + 0.5f)) return BMB_NONE;
    r->x0 = x0, r->y0 = y0, r->x1 = x1, r->y1 = y1;
    return BMB_BOX;
}

typedef struct { float wThr; unsigned bit; } BmBody;  // a body marked this frame
// The bits a bar is hidden behind: wBar = its anchor's view depth, wMid = its enemy's middle's, k = the view depth per
// world unit (the matrix's w column's length: a body of radius r spans at most r k of view depth), placed = the bar is at
// its own projected place. 0 = drawn over everything (as v3.61).
static unsigned BmBarMask(const BmBody *b, int n, float wBar, float wMid, float k, int boss, int placed)
{
    const float front = (boss ? BM_OWN_FRONT_BOSS : BM_OWN_FRONT) * k;
    unsigned m = 0;
    int i;
    if (!placed || !(wBar > 0.0f) || !(wMid > 0.0f) || !(k > 0.0f)) return 0;
    for (i = 0; i < n && i < BM_N; ++i)
        if (b[i].bit && b[i].wThr > 0.0f && wBar >= b[i].wThr && wMid - front >= b[i].wThr) m |= b[i].bit & BM_BITS;
    return m;
}

// The draw segments of a frame's batch (hudbars.inc HbFlush): from vertex v0 on, the stencil mask (0 = no test).
typedef struct { int v0; unsigned mask; } BmSeg;
typedef struct { BmSeg s[BM_SEG_MAX]; int n; } BmSegs;
static void BmSegsReset(BmSegs *g) { g->n = 0; }
// The triangles from vertex vn on draw with mask. A segment with no triangle yet takes the new mask; a full list merges
// into the last segment with the masks' intersection (it may hide less, never more: a bar is never hidden wrongly).
static void BmSegAt(BmSegs *g, int vn, unsigned mask)
{
    if (vn < 0) vn = 0;
    if (!g->n) {  // the first segment starts at vertex 0 (triangles queued before any call draw with no test)
        g->s[0].v0 = 0, g->s[0].mask = vn > 0 ? 0u : mask;
        g->n = 1;
    }
    if (g->s[g->n - 1].mask == mask) return;
    if (g->s[g->n - 1].v0 >= vn) {  // the last segment has no triangle yet: it takes the new mask
        g->s[g->n - 1].mask = mask;
        if (g->n >= 2 && g->s[g->n - 2].mask == mask) --g->n;  // (back to the one before: one segment again)
        return;
    }
    if (g->n >= BM_SEG_MAX) {
        g->s[g->n - 1].mask &= mask;
        return;
    }
    g->s[g->n].v0 = vn, g->s[g->n].mask = mask;
    ++g->n;
}
static int BmSegsMasked(const BmSegs *g)  // 1 = some segment has a mask (else the batch draws as one, as v3.61)
{
    int i;
    for (i = 0; i < g->n; ++i)
        if (g->s[i].mask) return 1;
    return 0;
}
// segment i's vertex range [*a, *b) in a batch of vn vertices (whole triangles), 0 = empty
static int BmSegRange(const BmSegs *g, int i, int vn, int *a, int *b)
{
    int e;
    if (i < 0 || i >= g->n) return 0;
    *a = g->s[i].v0 < 0 ? 0 : g->s[i].v0;
    e = i + 1 < g->n ? g->s[i + 1].v0 : vn;
    if (e > vn) e = vn;
    *b = *a + (e - *a) / 3 * 3;
    return *b > *a;
}
#endif
