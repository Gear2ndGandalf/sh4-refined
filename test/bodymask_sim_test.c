// v3.62 HB362: native test of src\bodymask_sim.h (test\build_bm_test.cmd): the body box (corners, the screen box, the
// whole-view fallback when the camera is inside it), which bars a body hides (in front of the bar, never the enemy's own
// body, never a bar moved from its place, bosses' bigger reach), the stencil bits (inside DoF's top four, never Item
// Shine's 0x80), and the draw segments (one draw when nothing is masked, bars and rings in order, a full list never hides
// more). A small depth-buffer model checks the promise of the design: a pixel hidden is a pixel where something drawn is
// really in front of the bar.
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../src/bodymask_sim.h"
#include "../src/dof_sim.h"  // DOF_STENCIL_MASK

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void TestBits(void)
{
    int i;
    CHECK((BM_BITS & ~DOF_STENCIL_MASK) == 0, "our bits are among Depth of Field's top four (it clears them around its pass)");
    CHECK((BM_BITS & 0x80u) == 0, "Item Shine's see-through bit 0x80 is never ours");
    CHECK(BM_BIT_PLAYER != BM_BIT_EILEEN && BM_BIT_EILEEN != BM_BIT_CYNTHIA && BM_BIT_PLAYER != BM_BIT_CYNTHIA, "a bit a body");
    for (i = 0; i < BM_N; ++i) CHECK((kBmBit[i] & BM_BITS) == kBmBit[i] && kBmName[i][0], "body %d: its bit and name", i);
    CHECK(BM_SEG_MAX >= 8 + 2, "segments for HB_DRAW_MAX (8) bars and the rings");
}

static void TestCorners(void)
{
    const float f[3] = { 100.0f, -160.0f, 300.0f };
    float c[8][3];
    int i;
    BmCorners(f, c);
    for (i = 0; i < 8; ++i) {
        CHECK(fabsf(fabsf(c[i][0] - f[0]) - BM_HALF) < 1e-3f && fabsf(fabsf(c[i][2] - f[2]) - BM_HALF) < 1e-3f, "corner %d: x / z", i);
        CHECK((i & 4) ? fabsf(c[i][1] - (f[1] - BM_TOP)) < 1e-3f : fabsf(c[i][1] - (f[1] + BM_FOOT)) < 1e-3f,
              "corner %d: the top above her feet (y down), the bottom just under them", i);
    }
    CHECK(BM_TOP > 330.0f + 40.0f, "the box holds Henry (330, Item Shine's capsule) with a raised weapon");
}

static void TestBox(void)
{
    float sx[8], sy[8];
    int ok[8], i, k;
    BmRect r;
    for (i = 0; i < 8; ++i) sx[i] = 500.0f + (i & 1) * 100.0f, sy[i] = 300.0f + (i & 4 ? -200.0f : 0.0f) + (i & 2) * 5.0f, ok[i] = 1;
    k = BmBoxFrom(sx, sy, ok, 8, 0.0f, 0.0f, 1920.0f, 1080.0f, &r);
    CHECK(k == BMB_BOX && fabsf(r.x0 - (500.0f - BM_PAD)) < 1e-3f && fabsf(r.x1 - (600.0f + BM_PAD)) < 1e-3f &&
          fabsf(r.y0 - (100.0f - BM_PAD)) < 1e-3f && fabsf(r.y1 - (310.0f + BM_PAD)) < 1e-3f, "the corners' box, padded (%g %g %g %g)",
          r.x0, r.y0, r.x1, r.y1);
    for (i = 0; i < 8; ++i) sx[i] -= 560.0f;  // half off the left edge
    k = BmBoxFrom(sx, sy, ok, 8, 0.0f, 0.0f, 1920.0f, 1080.0f, &r);
    CHECK(k == BMB_BOX && r.x0 == 0.0f && fabsf(r.x1 - (40.0f + BM_PAD)) < 1e-3f, "clipped to the viewport");
    for (i = 0; i < 8; ++i) sx[i] -= 500.0f;  // all off screen
    CHECK(BmBoxFrom(sx, sy, ok, 8, 0.0f, 0.0f, 1920.0f, 1080.0f, &r) == BMB_NONE, "off screen: nothing marked");
    for (i = 0; i < 8; ++i) sx[i] += 1060.0f;
    ok[5] = 0;  // a corner behind the camera (over the shoulder)
    k = BmBoxFrom(sx, sy, ok, 8, 10.0f, 20.0f, 1900.0f, 1000.0f, &r);
    CHECK(k == BMB_VIEW && r.x0 == 10.0f && r.y0 == 20.0f && r.x1 == 1910.0f && r.y1 == 1020.0f, "the camera in her box: the whole view");
    CHECK(BmBoxFrom(sx, sy, ok, 0, 0.0f, 0.0f, 1920.0f, 1080.0f, &r) == BMB_NONE, "no corners");
    ok[5] = 1;
    CHECK(BmBoxFrom(sx, sy, ok, 8, 0.0f, 0.0f, 0.0f, 1080.0f, &r) == BMB_NONE, "no viewport");
}

static void TestMask(void)
{
    BmBody b[BM_N] = { { 1000.0f + BM_BACK, BM_BIT_PLAYER }, { 2000.0f + BM_BACK, BM_BIT_EILEEN }, { 0.0f, 0 } };
    const float k = 1.0f;
    // an enemy far behind the player (and in front of Eileen)
    CHECK(BmBarMask(b, 2, 1500.0f, 1500.0f, k, 0, 1) == BM_BIT_PLAYER, "behind the player: her bit only");
    CHECK(BmBarMask(b, 2, 2600.0f, 2600.0f, k, 0, 1) == (BM_BIT_PLAYER | BM_BIT_EILEEN), "behind both");
    CHECK(BmBarMask(b, 2, 900.0f, 900.0f, k, 0, 1) == 0, "in front of the player: never hidden by her");
    CHECK(BmBarMask(b, 2, 1500.0f, 1500.0f, k, 0, 0) == 0, "moved from its place (the view's edge, pushed inside): never tested");
    // the enemy's own body: its surfaces reach BM_OWN_FRONT toward the camera; they must lie behind her threshold
    CHECK(BmBarMask(b, 1, 1000.0f + BM_BACK + 10.0f, 1000.0f + BM_BACK + BM_OWN_FRONT - 1.0f, k, 0, 1) == 0,
          "an enemy pressed against her back: its own body could be marked as nearer: not tested");
    CHECK(BmBarMask(b, 1, 1000.0f + BM_BACK + 10.0f, 1000.0f + BM_BACK + BM_OWN_FRONT + 1.0f, k, 0, 1) == BM_BIT_PLAYER,
          "just beyond its own reach: tested");
    CHECK(BmBarMask(b, 1, 1300.0f, 1200.0f, k, 1, 1) == 0 && BmBarMask(b, 1, 1300.0f, 1000.0f + BM_BACK + BM_OWN_FRONT_BOSS + 1.0f,
          k, 1, 1) == BM_BIT_PLAYER, "a boss reaches further: tested only beyond BM_OWN_FRONT_BOSS");
    CHECK(BmBarMask(b, 1, 1300.0f, 1200.0f, 4.0f, 0, 1) == 0 && BmBarMask(b, 1, 1300.0f, 1200.0f, 2.0f, 0, 1) == BM_BIT_PLAYER,
          "the reach is in view depth: world units x the matrix's scale k");
    CHECK(BmBarMask(b, 1, 1500.0f, 1500.0f, 0.0f, 0, 1) == 0 && BmBarMask(b, 1, -1.0f, 1500.0f, k, 0, 1) == 0 &&
          BmBarMask(b, 1, 1500.0f, 0.0f, k, 0, 1) == 0, "no scale, no depth: no test");
    CHECK(BmBarMask(b, 3, 5000.0f, 5000.0f, k, 0, 1) == (BM_BIT_PLAYER | BM_BIT_EILEEN), "an unused slot (bit 0, no threshold) adds nothing");
    CHECK(BmBarMask(b, 0, 5000.0f, 5000.0f, k, 0, 1) == 0, "no body marked: no test");
    b[0].bit = 0x80u;
    CHECK(BmBarMask(b, 1, 5000.0f, 5000.0f, k, 0, 1) == 0, "a bit outside ours is never asked");
}

// The design's promise on a model: one screen column of pixels with the scene's view depth; marks set where the scene is
// nearer than the threshold inside the box; a bar pixel is hidden where its mask meets a mark. Every hidden pixel must hold a
// scene surface nearer than the bar; the enemy's own body (its surfaces within BM_OWN_FRONT of its centre) never hides it.
static void TestPromise(void)
{
    enum { NPX = 64 };
    float scene[NPX];
    unsigned st[NPX];
    int i, trial, hiddenAny = 0;
    for (trial = 0; trial < 400; ++trial) {
        const float wHer = 300.0f + (float)(trial % 37) * 40.0f;
        const float wEnemy = wHer - 200.0f + (float)((trial * 7) % 23) * 30.0f;  // in front of her .. far behind
        const float wBar = wEnemy;  // the bar is over its enemy
        BmBody b = { wHer + BM_BACK, BM_BIT_PLAYER };
        const unsigned m = BmBarMask(&b, 1, wBar, wEnemy, 1.0f, 0, 1);
        for (i = 0; i < NPX; ++i) {  // her body on pixels 20..39, the enemy's own body on 30..49 (its front at its centre - 45)
            float w = 9000.0f;       // the far wall
            if (i >= 20 && i < 40 && wHer - 20.0f < w) w = wHer - 20.0f;
            if (i >= 30 && i < 50 && wEnemy - 45.0f < w) w = wEnemy - 45.0f;
            if (i >= 56) w = wHer - 60.0f;  // the floor in front of her feet
            scene[i] = w;
            st[i] = (i >= 16 && i < 60 && scene[i] < b.wThr) ? BM_BIT_PLAYER : 0;  // the box: pixels 16..59
        }
        for (i = 0; i < NPX; ++i) {
            const int hidden = (st[i] & m) != 0;
            hiddenAny |= hidden;
            if (hidden) CHECK(scene[i] < wBar, "trial %d px %d: hidden only where a surface is nearer than the bar", trial, i);
            if (hidden && i >= 30 && i < 50 && !(i >= 20 && i < 40) && i < 56)
                CHECK(0, "trial %d px %d: hidden by the enemy's own body (her %g, enemy %g)", trial, i, wHer, wEnemy);
        }
    }
    CHECK(hiddenAny, "the model hid something (her body in front of a bar far behind her)");
}

static void TestSegs(void)
{
    BmSegs g;
    int a, b;
    BmSegsReset(&g);
    BmSegAt(&g, 0, 0);
    BmSegAt(&g, 120, 0);
    BmSegAt(&g, 300, 0);
    CHECK(g.n == 1 && !BmSegsMasked(&g), "nothing masked: one segment, one draw (as v3.61)");
    CHECK(BmSegRange(&g, 0, 300, &a, &b) && a == 0 && b == 300, "it covers the batch");
    BmSegsReset(&g);
    BmSegAt(&g, 0, BM_BIT_PLAYER);   // bar 1 behind her
    BmSegAt(&g, 90, BM_BIT_PLAYER);  // bar 2 too: the same segment
    BmSegAt(&g, 180, 0);             // bar 3 in front of her
    BmSegAt(&g, 270, 0);             // the rings
    CHECK(g.n == 2 && g.s[0].v0 == 0 && g.s[0].mask == BM_BIT_PLAYER && g.s[1].v0 == 180 && g.s[1].mask == 0, "two segments (%d)", g.n);
    CHECK(BmSegsMasked(&g) && BmSegRange(&g, 0, 300, &a, &b) && a == 0 && b == 180 && BmSegRange(&g, 1, 300, &a, &b) && a == 180 && b == 300,
          "the ranges in draw order");
    BmSegsReset(&g);
    BmSegAt(&g, 60, BM_BIT_EILEEN);  // triangles were queued before the first call: they draw with no test
    CHECK(g.n == 2 && g.s[0].v0 == 0 && g.s[0].mask == 0 && g.s[1].v0 == 60, "the first segment starts at vertex 0");
    BmSegsReset(&g);
    BmSegAt(&g, 0, BM_BIT_PLAYER);
    BmSegAt(&g, 0, 0);  // a bar that drew nothing, then one in front
    CHECK(g.n == 1 && g.s[0].mask == 0, "an empty segment takes the next mask");
    BmSegAt(&g, 30, BM_BIT_PLAYER);
    BmSegAt(&g, 30, 0);  // back to no mask with no triangle between: one segment again
    CHECK(g.n == 1 && g.s[0].mask == 0, "merged back (%d)", g.n);
    BmSegsReset(&g);
    for (a = 0; a < BM_SEG_MAX + 4; ++a) BmSegAt(&g, a * 6, (a & 1) ? BM_BIT_PLAYER : (BM_BIT_PLAYER | BM_BIT_EILEEN));
    CHECK(g.n == BM_SEG_MAX && (g.s[g.n - 1].mask & ~(unsigned)BM_BIT_PLAYER) == 0, "a full list merges with the intersection (never hides more)");
    BmSegsReset(&g);
    BmSegAt(&g, 0, BM_BIT_PLAYER);
    CHECK(BmSegRange(&g, 0, 7, &a, &b) && b - a == 6, "whole triangles only");
    CHECK(!BmSegRange(&g, 1, 7, &a, &b) && !BmSegRange(&g, -1, 7, &a, &b), "no such segment");
}

int main(void)
{
    TestBits();
    TestCorners();
    TestBox();
    TestMask();
    TestPromise();
    TestSegs();
    printf("bodymask_sim_test: %d check(s), %d failure(s)\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
