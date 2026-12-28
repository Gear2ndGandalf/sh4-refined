// hudbelt_sim.h: v3.86 U5: the pure rules of hudbelt.inc (no device, no game memory, no clock): which draw of the game may be
// recoloured under a vision, in which phase, with which ramp; the belt's two selection colours; the examine hand's picture.
// Needs HstLook / HstMap / HstMix (hudstyle_api.h, hudstyle_sim.h). Test: test\hudbelt_test.c.
#ifndef HUDBELT_SIM_H
#define HUDBELT_SIM_H

// ---------------------------------------------------------------- 1. who draws (the RETURN address of the game's call)
// Two choke points draw every 2D piece of the game: the sprite draw 0x565840 (100 callers) and the 2D flush 0x564210 (98
// callers). Only the ones below may ever be recoloured; every other one is stock by default: the fade 0x56622D, the cinema bars
// 0x4F49BF / 0x4F49D7, the movie frame 0x412E5D, the loading picture 0x431DEB / 0x431FFF, the item box of the menus 0x50C762 ..
// 0x50CDC3, the title, the maps, the save screens, the world's own effects. (NOTES_U5.md has the whole table.)
enum { HBLG_NONE, HBLG_HUD, HBLG_TEXT, HBLG_EYE };                       // which gate the site stands behind
enum { HBLR_PICTURE, HBLR_TEXT, HBLR_BOX, HBLR_CURSOR, HBLR_N };          // which ramp it gets
typedef struct { unsigned ret; unsigned char gate, ramp; } HbltSite;
static const HbltSite kHbltSprite[] = {
    { 0x4F4D16u, HBLG_EYE, HBLR_PICTURE },    // Room 302's eye: the icon and its two echoes (drawn BEFORE the filter: never a ramp)
    { 0x4F4EE1u, HBLG_EYE, HBLR_PICTURE },
    { 0x4F4F67u, HBLG_EYE, HBLR_PICTURE },
    { 0x50D77Du, HBLG_HUD, HBLR_CURSOR },     // the belt cursor's arms
    { 0x50ED19u, HBLG_HUD, HBLR_PICTURE },    // the stock health gauge: fill, change, frame
    { 0x50ED56u, HBLG_HUD, HBLR_PICTURE },
    { 0x50ED85u, HBLG_HUD, HBLR_PICTURE },
    { 0x513DF0u, HBLG_HUD, HBLR_TEXT },       // the belt's E mark
    { 0x51401Du, HBLG_HUD, HBLR_TEXT },       // the belt's counts (three digit draws)
    { 0x51407Eu, HBLG_HUD, HBLR_TEXT },
    { 0x5140D7u, HBLG_HUD, HBLR_TEXT },
    { 0x514593u, HBLG_HUD, HBLR_PICTURE },    // the worn medallion / candle states over an icon
    { 0x514689u, HBLG_HUD, HBLR_PICTURE },
    { 0x514705u, HBLG_HUD, HBLR_PICTURE },
    { 0x5148F4u, HBLG_HUD, HBLR_PICTURE },    // the item / weapon icon (two branches)
    { 0x51490Cu, HBLG_HUD, HBLR_PICTURE },
    { 0x558DF1u, HBLG_TEXT, HBLR_BOX },       // the text window (the chosen answer's box)
    { 0x5599F5u, HBLG_TEXT, HBLR_TEXT },      // the "more" mark
};
static const HbltSite kHbltFlush[] = {
    { 0x50D5C4u, HBLG_HUD, HBLR_CURSOR },     // the belt cursor's trail
    { 0x50EBC0u, HBLG_HUD, HBLR_PICTURE },    // the health / charge pie
    { 0x55919Fu, HBLG_TEXT, HBLR_BOX },       // the text window's trail
    { 0x55931Fu, HBLG_TEXT, HBLR_PICTURE },   // textured boxes of a text (two textures)
    { 0x559356u, HBLG_TEXT, HBLR_PICTURE },
    { 0x5594B0u, HBLG_TEXT, HBLR_BOX },       // plain boxes
    { 0x5596F0u, HBLG_TEXT, HBLR_PICTURE },   // button pictures in a text
    { 0x5598FDu, HBLG_TEXT, HBLR_PICTURE },
    { 0x559D8Cu, HBLG_TEXT, HBLR_TEXT },      // the glyphs: prompts, subtitles, message text
};
#define HBLT_NSPRITE (sizeof kHbltSprite / sizeof kHbltSprite[0])
#define HBLT_NFLUSH (sizeof kHbltFlush / sizeof kHbltFlush[0])
static const HbltSite *HbltFind(const HbltSite *t, unsigned n, unsigned ret)
{
    unsigned i;
    for (i = 0; i < n; ++i)
        if (t[i].ret == ret) return &t[i];
    return 0;
}
static const HbltSite *HbltSpriteSite(unsigned ret) { return HbltFind(kHbltSprite, HBLT_NSPRITE, ret); }
static const HbltSite *HbltFlushSite(unsigned ret) { return HbltFind(kHbltFlush, HBLT_NFLUSH, ret); }

// ---------------------------------------------------------------- 2. when (the user: everything in play; menus, loading, movies normal)
enum { HBLP_NONE, HBLP_SCENE, HBLP_PHOTO };
//   HBLP_NONE: stock. HBLP_SCENE: the look of the filter this frame's scene pass draws (HstVisionNow). HBLP_PHOTO: a message or
//   pickup prompt stands over the frozen picture: the look of the filter that picture was taken with.
typedef struct {
    int hudIn;                 // inside the game's own HUD call 0x4F4A20
    int gameplay;              // the running game (FxGameplay)
    int phase;                 // [0xFD5C20]: 0 play, 1 an in-engine cut-scene, 2 an overlay over the frozen picture
    int movie;                 // the text system's movie flag [0x12A1DA6]
    int loading;               // the loading picture's task [0xFC7040] is up
    int ended;                 // Game Over, the results, the end save (FxEndScreen)
    int subKind;               // [0x107BF54]: 1 = the overlay belongs to a message script
    unsigned subCb;            // [0x107BF5C]: the overlay's callback
    unsigned askCb;            // Discard Broken's own box (DcAskFrameAddr)
    unsigned menuCb;           // v3.88 P: the floating menu's (MfCbAddr)
    int msgState;              // [0x108CE70]: 4 .. 9 = the message shows a full picture (a memo): that is a page, not play
} HbltGate;
#define HBLT_MSG_CB 0x50A5A0u
static int HbltPhase(const HbltGate *g, int gate)
{
    if (!g->gameplay || g->loading || g->ended || g->movie) return HBLP_NONE;
    if (gate == HBLG_HUD) return g->hudIn && (g->phase == 0 || g->phase == 1) ? HBLP_SCENE : HBLP_NONE;
    if (gate != HBLG_TEXT) return HBLP_NONE;
    if (g->phase == 0 || g->phase == 1) return HBLP_SCENE;
    if (g->phase != 2 || g->subKind != 1) return HBLP_NONE;
    if (g->askCb && g->subCb == g->askCb) return HBLP_PHOTO;
    if (g->menuCb && g->subCb == g->menuCb) return HBLP_PHOTO;   // v3.88 P: the menu over the frozen picture: its subtitle sample has the vision's colours too
    return g->subCb == HBLT_MSG_CB && !(g->msgState >= 4 && g->msgState <= 9) ? HBLP_PHOTO : HBLP_NONE;
}

// ---------------------------------------------------------------- 3. the belt's selection colours (0xAABBGGRR, 0x80 = full)
#define HBLT_STOCK_WEAPON 0x8004047Bu
#define HBLT_STOCK_ITEM   0x8004641Bu
static unsigned HbltPs2(unsigned rgb)      // 0xRRGGBB -> the game's colour, opaque (0xFF -> 0x80, Playable Eileen's own rounding)
{
    const unsigned r = rgb >> 16 & 0xFF, g = rgb >> 8 & 0xFF, b = rgb & 0xFF;
    return 0x80000000u | (b * 128 + 127) / 255 << 16 | (g * 128 + 127) / 255 << 8 | (r * 128 + 127) / 255;
}
static unsigned HbltRgbOfPs2(unsigned c)   // the game's colour -> 0xRRGGBB (0x5637A0: each channel x 2, at most 255)
{
    unsigned o = 0;
    int i;
    for (i = 0; i < 3; ++i) {
        unsigned v = (c >> (8 * i) & 0xFF) * 2;
        o |= (v > 255 ? 255 : v) << (16 - 8 * i);
    }
    return o;
}
// the setter 0x50D110's argument: By Type translates the two stock constants; every other value (the grey of an item that
// cannot be used, an older Playable Eileen's own colours) passes unchanged
static unsigned HbltSelMap(unsigned ps2, int byType, unsigned weaponRgb, unsigned itemRgb)
{
    if (!byType) return ps2;
    return ps2 == HBLT_STOCK_WEAPON ? HbltPs2(weaponRgb) : ps2 == HBLT_STOCK_ITEM ? HbltPs2(itemRgb) : ps2;
}
// v3.98.0 HUD: the seed of the cursor's bracket arms (0x50CFA0: the weapon's red with an alpha of its own)
static unsigned HbltSeedMap(unsigned ps2, int byType, unsigned weaponRgb)
{
    return byType && (ps2 & 0xFFFFFFu) == (HBLT_STOCK_WEAPON & 0xFFFFFFu) ? (ps2 & 0xFF000000u) | (HbltPs2(weaponRgb) & 0xFFFFFFu) : ps2;
}
enum { HBLS_WEAPON, HBLS_ITEM, HBLS_OFF };
static int HbltSelKind(unsigned ps2, unsigned weaponRgb, unsigned itemRgb)  // what the cursor stands on, from its colour now
{
    const unsigned rgb = HbltRgbOfPs2(ps2), r = rgb >> 16, g = rgb >> 8 & 0xFF, b = rgb & 0xFF;
    const unsigned mx = r > g ? (r > b ? r : b) : (g > b ? g : b), mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
    if (ps2 == HBLT_STOCK_WEAPON || ps2 == HbltPs2(weaponRgb)) return HBLS_WEAPON;
    if (ps2 == HBLT_STOCK_ITEM || ps2 == HbltPs2(itemRgb)) return HBLS_ITEM;
    if (mx - mn > 0x18) return HBLS_ITEM;            // an older Playable Eileen's colour
    return mx >= 0xF0 ? HBLS_WEAPON : HBLS_OFF;       // her white; the game's grey
}
// Under a vision a hue tells nothing (the stock red and green are equally bright): the weapon frame gets the look's brightest
// fill, the item frame its middle one, the greyed frame the line colour.
static unsigned HbltSelRgb(const HstLook *l, int kind)
{
    const int ink = l->vision == HBT_SKETCH;       // on paper the strongest ink is the darkest
    return kind == HBLS_WEAPON ? HstMap(l, ink ? 0x000000u : 0xFFFFFFu, HSR_FILL)
         : kind == HBLS_ITEM ? HstMap(l, ink ? 0xFFFFFFu : 0x8C8C8Cu, HSR_FILL) : HstMap(l, 0x909090u, HSR_LINE);
}

// ---------------------------------------------------------------- 4. the ramp: brightness L of (texture x vertex colour) -> three colours
//   colour = lo + sat(2 L) x (mid - lo) + sat(2 L - 1) x (hi - mid); alpha as the stock draw
typedef struct { unsigned lo, mid, hi; float w[3]; } HbltRamp;       // w: the weights of L (red, green, blue)
#define HBLT_PIC_GAIN 1.7f
static void HbltRampMake(HbltRamp *r, const HstLook *l, int kind, unsigned selRgb)
{
    // weights: a pure red or blue is not dark to the eye that looks for it (HstMap's rule). PICTURE's sum is 1: greys keep their
    // brightness (x HBLT_PIC_GAIN below). The others may saturate: a coloured word or a blue answer box must not drown.
    static const float kW[HBLR_N][3] = { { 0.36f, 0.44f, 0.20f }, { 0.40f, 0.45f, 0.35f }, { 0.45f, 0.45f, 0.60f }, { 0, 0, 0 } };
    int i;
    for (i = 0; i < 3; ++i) r->w[i] = kW[kind][i];
    switch (kind) {
    case HBLR_TEXT:
        r->lo = l->shadow, r->mid = l->textDim, r->hi = l->text;
        break;
    case HBLR_BOX:
        r->lo = l->panel1, r->mid = HstMix(l->panel1, l->accent, l->vision == HBT_SKETCH ? 0.50f : 0.31f), r->hi = l->accent;
        break;
    case HBLR_CURSOR:
        r->lo = r->mid = r->hi = selRgb;
        break;
    default:
        if (l->vision == HBT_SKETCH) r->lo = l->text, r->mid = l->line, r->hi = l->knob;   // ink on paper: dark stays dark
        else r->lo = l->panel1, r->mid = l->heat ? l->accent : HstMix(l->line, l->accent, 0.60f), r->hi = l->text;
        // the icons are dark photographs: on a one-hue picture their own hue no longer lifts them off the scene, light must
        if (!l->heat && l->vision != HBT_SKETCH) for (i = 0; i < 3; ++i) r->w[i] *= HBLT_PIC_GAIN;
        break;
    }
}
static float HbltSat(float x) { return x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x; }
static unsigned HbltRampAt(const HbltRamp *r, float L)               // what the shader makes of a brightness, 0xRRGGBB
{
    const float a = HbltSat(2.0f * HbltSat(L)), b = HbltSat(2.0f * HbltSat(L) - 1.0f);
    unsigned o = 0;
    int sh;
    for (sh = 0; sh <= 16; sh += 8) {
        const float p = (float)(r->lo >> sh & 0xFF), q = (float)(r->mid >> sh & 0xFF), h = (float)(r->hi >> sh & 0xFF);
        o |= (unsigned)(p + a * (q - p) + b * (h - q) + 0.5f) << sh;
    }
    return o;
}
static float HbltLum(const HbltRamp *r, unsigned rgb)
{
    return HbltSat((r->w[0] * (float)(rgb >> 16 & 0xFF) + r->w[1] * (float)(rgb >> 8 & 0xFF) + r->w[2] * (float)(rgb & 0xFF)) / 255.0f);
}
static void HbltConsts(float c[16], const HbltRamp *r)               // c0 weights, c1 lo, c2 mid - lo, c3 hi - mid
{
    int i;
    for (i = 0; i < 16; ++i) c[i] = 0.0f;
    for (i = 0; i < 3; ++i) {
        const int sh = 16 - 8 * i;
        const float p = (float)(r->lo >> sh & 0xFF) / 255.0f, q = (float)(r->mid >> sh & 0xFF) / 255.0f, h = (float)(r->hi >> sh & 0xFF) / 255.0f;
        c[i] = r->w[i], c[4 + i] = p, c[8 + i] = q - p, c[12 + i] = h - q;
    }
}
// No pixel shader on this device: only the vertex colour can change. An untextured draw is the ramp itself; a textured one is
// tinted (the vertex colour multiplies the picture), so it takes the ramp's upper middle, not its near white top.
static unsigned HbltVtxRgb(const HbltRamp *r, unsigned rgb, int textured)
{
    const float L = HbltLum(r, rgb);
    return HbltRampAt(r, textured ? 0.70f * L : L);
}
static unsigned HbltVtxPs2(const HbltRamp *r, unsigned ps2, int textured)   // the same on a sprite's colour (alpha kept)
{
    return (ps2 & 0xFF000000u) | (HbltPs2(HbltVtxRgb(r, HbltRgbOfPs2(ps2), textured)) & 0xFFFFFFu);
}

// ---------------------------------------------------------------- 5. the ps.1.1 programs
// Live finding (this repository): one constant register an instruction, at most 8 arithmetic instructions.
#define HBPS_VER   0xFFFF0101u
#define HBPS_END   0x0000FFFFu
#define HBPS_D(n)    (0x800F0000u | (n))     // destination r[n], all channels
#define HBPS_DRGB(n) (0x80070000u | (n))
#define HBPS_DA(n)   (0x80080000u | (n))
#define HBPS_SAT     0x00100000u
#define HBPS_X2      0x01000000u
#define HBPS_R(n)    (0x80E40000u | (n))
#define HBPS_C(n)    (0xA0E40000u | (n))
#define HBPS_T0      0xB0E40000u
#define HBPS_V0      0x90E40000u
#define HBPS_RA(n)   (0x80FF0000u | (n))     // r[n].a in every channel
#define HBPS_BIAS    0x02000000u             // x - 0.5
enum { HBPS_MOV = 1, HBPS_MAD = 4, HBPS_MUL = 5, HBPS_DP3 = 8 };
#define HBPS_TAIL                                                                                           \
    HBPS_DP3, HBPS_D(1) | HBPS_SAT, HBPS_R(0), HBPS_C(0),                       /* r1 = L (all channels) */   \
    HBPS_MOV, HBPS_DA(1) | HBPS_SAT | HBPS_X2, HBPS_R(1) | HBPS_BIAS,           /* r1.a = sat(2 L - 1) */     \
    HBPS_MOV, HBPS_DRGB(1) | HBPS_SAT | HBPS_X2, HBPS_R(1),                     /* r1.rgb = sat(2 L) */       \
    HBPS_MOV, HBPS_DRGB(0), HBPS_C(1),                                          /* lo */                      \
    HBPS_MAD, HBPS_DRGB(0), HBPS_R(1), HBPS_C(2), HBPS_R(0),                    /* + sat(2 L) (mid - lo) */   \
    HBPS_MAD, HBPS_DRGB(0) | HBPS_SAT, HBPS_RA(1), HBPS_C(3), HBPS_R(0),        /* + sat(2 L - 1) (hi - mid) */ \
    HBPS_END
enum { HBLV_TEX, HBLV_TEXV, HBLV_PLAIN, HBLV_N };   // texture alpha counts (tcc 1) / only the vertex alpha (tcc 0) / no texture
static const unsigned kHbltPsTex[] = {          // the stock stage is MODULATE x 1: r0 = t0 x v0, alpha t0.a x v0.a
    HBPS_VER, 0x00000042u, 0xB00F0000u, HBPS_MUL, HBPS_D(0), HBPS_T0, HBPS_V0, HBPS_TAIL };
static const unsigned kHbltPsTexV[] = {
    HBPS_VER, 0x00000042u, 0xB00F0000u, HBPS_MUL, HBPS_DRGB(0), HBPS_T0, HBPS_V0, HBPS_MOV, HBPS_DA(0), HBPS_V0, HBPS_TAIL };
static const unsigned kHbltPsPlain[] = {        // the stock stage 0 is DISABLE: the vertex colour alone
    HBPS_VER, HBPS_MOV, HBPS_D(0), HBPS_V0, HBPS_TAIL };
static const unsigned *const kHbltPs[HBLV_N] = { kHbltPsTex, kHbltPsTexV, kHbltPsPlain };
static int HbltVariant(int textured, int tcc) { return !textured ? HBLV_PLAIN : tcc ? HBLV_TEX : HBLV_TEXV; }

// ---------------------------------------------------------------- 6. the curse rings' colours (hudbars.inc HbArgb while HbCurse draws)
// roles 0 .. 4 = HSR_*; HBLT_STAGE + s: the ring's own fill at stage s. A stage is told by brightness, not by a hue: the four
// steps rise, and the last one (Possessed) is the look's alert colour.
enum { HBLT_STAGE = 8 };
static unsigned HbltRingRgb(const HstLook *l, unsigned rgb, int role, float greyK)
{
    static const unsigned kStep[3] = { 0x606060u, 0x8C8C8Cu, 0xB8B8B8u };
    unsigned o;
    if (role >= HBLT_STAGE) {
        const int s = role - HBLT_STAGE;
        const unsigned r = rgb >> 16 & 0xFF, g = rgb >> 8 & 0xFF, b = rgb & 0xFF, mx = r > g ? (r > b ? r : b) : (g > b ? g : b);
        o = s >= 3 ? HstMap(l, rgb, HSR_ALERT) : HstMap(l, kStep[s < 0 ? 0 : s], HSR_FILL);
        if (l->vision != HBT_SKETCH) o = HstMix(l->panel1, o, 0.55f + 0.45f * (float)mx / 255.0f);  // (the band's dark inner edge)
    } else {
        o = HstMap(l, rgb, role);
    }
    return greyK > 0.0f ? HstMix(o, HstMap(l, rgb, role == HSR_BACK ? HSR_BACK : HSR_LINE), greyK > 1.0f ? 1.0f : greyK) : o;
}

// ---------------------------------------------------------------- 7. the examine hand ([HUD] Eye = Hand)
// Room 302's eye is a 40 x 48 canvas unit sprite. The hand is Playable Eileen's drawing of the same place (a slender right hand
// from the back, fingers up, a soft halo), made here from its shapes: no picture of the game. Distances in units of its length L.
#define HBLT_HAND_N 128                        // texels a side; the whole texture is the sprite's cell
#define HBLT_CELL_W 40.0f
#define HBLT_CELL_H 48.0f
static float HbltSeg(float px, float py, float ax, float ay, float bx, float by, float ra, float rb)
{
    const float dx = bx - ax, dy = by - ay, t = HbltSat(((px - ax) * dx + (py - ay) * dy) / (dx * dx + dy * dy));
    const float qx = ax + dx * t - px, qy = ay + dy * t - py;
    return sqrtf(qx * qx + qy * qy) - (ra + (rb - ra) * t);
}
static float HbltSmin(float a, float b, float k)
{
    const float h = HbltSat(0.5f + 0.5f * (b - a) / k);
    return b * (1.0f - h) + a * h - k * h * (1.0f - h);
}
static float HbltHandDist(float x, float y)    // the hand's frame: x right, y up to the fingers
{
    static const float kPalm[10][2] = { { -0.135f, 0.02f }, { 0.120f, 0.02f }, { 0.185f, 0.290f }, { 0.190f, 0.400f }, { 0.135f, 0.495f },
                                        { 0.020f, 0.540f }, { -0.105f, 0.530f }, { -0.195f, 0.455f }, { -0.200f, 0.290f }, { -0.160f, 0.12f } };
    static const float kFinger[4][7] = {       // knuckle x, y, angle (degrees from up, to the right), length, radius, tip radius, bend
        { -0.150f, 0.490f, -13.0f, 0.440f, 0.052f, 0.029f, 4.0f }, { -0.045f, 0.520f, -3.0f, 0.500f, 0.054f, 0.030f, 2.0f },
        { 0.060f, 0.495f, 8.0f, 0.465f, 0.052f, 0.029f, -1.0f }, { 0.150f, 0.425f, 20.0f, 0.355f, 0.046f, 0.026f, -4.0f } };
    static const float kPart[3] = { 0.45f, 0.32f, 0.23f };
    static const float kThumb[4][3] = { { -0.090f, 0.110f, 0.105f }, { -0.225f, 0.205f, 0.066f }, { -0.350f, 0.330f, 0.048f }, { -0.435f, 0.465f, 0.035f } };
    static const float kWrist[3][3] = { { 0.000f, 0.10f, 0.118f }, { -0.005f, -0.10f, 0.100f }, { -0.015f, -0.32f, 0.098f } };
    float palm = 1e9f, d, e;
    int i, j, in = 0;
    for (i = 0; i < 10; ++i) {
        const float *a = kPalm[i], *b = kPalm[(i + 1) % 10];
        e = HbltSeg(x, y, a[0], a[1], b[0], b[1], 0.0f, 0.0f);
        if (e < palm) palm = e;
        if ((a[1] > y) != (b[1] > y) && x < (b[0] - a[0]) * (y - a[1]) / (b[1] - a[1]) + a[0]) in ^= 1;
    }
    palm = (in ? -palm : palm) - 0.030f;
    d = palm;
    for (i = 0; i < 4; ++i) {
        const float *f = kFinger[i];
        float ax = f[0], ay = f[1], ang = f[2] * 0.01745329f, s0 = 0.0f, best = 1e9f;
        for (j = 0; j < 3; ++j) {
            const float bx = ax + sinf(ang) * f[3] * kPart[j], by = ay + cosf(ang) * f[3] * kPart[j], s1 = s0 + kPart[j];
            e = HbltSeg(x, y, ax, ay, bx, by, f[4] + (f[5] - f[4]) * s0, f[4] + (f[5] - f[4]) * s1);
            if (e < best) best = e;
            ax = bx, ay = by, s0 = s1, ang += f[6] * 0.01745329f;
        }
        e = HbltSmin(palm, best, 0.065f);
        if (e < d) d = e;
    }
    for (i = 0, e = 1e9f; i < 3; ++i) {
        const float s = HbltSeg(x, y, kThumb[i][0], kThumb[i][1], kThumb[i + 1][0], kThumb[i + 1][1], kThumb[i][2], kThumb[i + 1][2]);
        if (s < e) e = s;
    }
    e = HbltSmin(palm, e, 0.09f);
    if (e < d) d = e;
    for (i = 0, e = 1e9f; i < 2; ++i) {
        const float s = HbltSeg(x, y, kWrist[i][0], kWrist[i][1], kWrist[i + 1][0], kWrist[i + 1][1], kWrist[i][2], kWrist[i + 1][2]);
        if (s < e) e = s;
    }
    e = HbltSmin(palm, e, 0.05f);
    return e < d ? e : d;
}
// alpha 0..1 at texel (x, y); aspect = how much wider than tall a canvas unit is on this screen (4:3: 1.1667), so the hand has
// its own proportions on every picture
static float HbltHandAlpha(int x, int y, float aspect)
{
    const float L = 33.0f, tilt = -14.0f * 0.01745329f, px = HBLT_CELL_H / (float)HBLT_HAND_N;    // px: a texel's height in canvas units
    const float W = HBLT_CELL_W * aspect, sx = ((float)x + 0.5f) / (float)HBLT_HAND_N * W, sy = ((float)y + 0.5f) * px;
    const float dx = (sx - 0.53f * W) / L, dy = -(sy - 0.565f * HBLT_CELL_H) / L, c = cosf(-tilt), s = sinf(-tilt);
    const float hx = dx * c - dy * s, hy = dx * s + dy * c + 0.47f;
    const float d = HbltHandDist(hx, hy) * L;                                                   // canvas units, < 0 inside
    float fade = HbltSat((hy + 0.21f) / 0.20f) * HbltSat((HBLT_CELL_H - sy) / 7.0f), core = HbltSat(0.5f - d / px), halo = HbltSat(1.0f - d / 6.5f), edge;
    if (x == 0 || y == 0 || x == HBLT_HAND_N - 1 || y == HBLT_HAND_N - 1) return 0.0f;            // the cell's border stays clear
    fade = fade * fade * (3.0f - 2.0f * fade);                                                   // the forearm fades out below the wrist
    halo = 0.40f * halo * halo * halo;
    edge = HbltSat(((sx < W - sx ? sx : W - sx) < (sy < HBLT_CELL_H - sy ? sy : HBLT_CELL_H - sy) ? (sx < W - sx ? sx : W - sx) :
                    (sy < HBLT_CELL_H - sy ? sy : HBLT_CELL_H - sy)) / 2.5f);                     // no cut halo at the cell's edge
    return fade * (core > halo * edge ? core : halo * edge);
}
static int HbltHandWanted(int row, int peOn, int peYields)  // [HUD] Eye = Hand, and Playable Eileen does not draw her own
{
    return row == 1 && (peOn != 1 || peYields);
}
#endif
