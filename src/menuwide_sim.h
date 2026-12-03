// v3.62 MN362: pure rules of the wide menus (menuwide.inc). Native test: test\menuwide_sim_test.c
// (test\build_mw_test.cmd); the mock-up tools\mw362_mockup.py parses the MW_ numbers below, so the sheet shows what the
// code draws. No game, no Windows headers.
//
// The user (USER_FEEDBACK_v361, improvement 6): "fix all the menus in the game for widescreen and ultra wide just like we
// are trying to accomplish for cutscenes". Menus43 keeps every 2D picture 4:3 in the middle (the squeeze S = 3w / 4h);
// v1.8 / v2.1 (MenuPillars) cleared the sides of the full-screen pictures (memos, Scrap Book, item box, map, close-ups,
// Game Over, results, save / load screens) to black, and the title / Options backdrop (the wobbling grid, 0x552FA0)
// was stretched S times to the full width. v3.62 fills those sides with an AMBIENT EDGE: the picture's own outer band
// (MW_BAND_PERMILLE of its width), mirrored at the picture's edge so the side continues it without a seam, stretched
// over the side and darkened from MW_K_IN beside the picture to MW_K_OUT at the screen edge (vertex colours, Gouraud).
// Nothing new is revealed (no content the 4:3 picture does not hold) and text / HUD stay 4:3.
//
// strcmp: the includer brings <string.h>.
//
// Coordinates. A 2D draw is in its canvas units: the sprite canvas (512 x 448; 640 x 480 while [0x137F980]) or a batch's
// shader space (space 0: GS units, centre 2048; space 1: 640 units, centre 320). Under the game's own ("native")
// constants the screen spans cx - hw .. cx + hw; under Menus43's interface set a unit x lands where native would put
// n(x) = cx + (x - cx) / S. So a picture drawn 4:3 over [px0, px1] covers native [n(px0), n(px1)] and the sides are
// native [cx - hw, n(px0)] and [n(px1), cx + hw]: each strip is drawn with the native set over that span (MW_PAST_PX
// past the screen edge, MW_OVERLAP_PX under the picture, which is drawn after it; a canvas unit is wpx / (2 hw) pixels).
#ifndef MENUWIDE_SIM_H
#define MENUWIDE_SIM_H

#define MW_BAND_PERMILLE 80  // the edge band mirrored into a side: 8 % of the picture's width
#define MW_BAND_MIN 2        // texels (a sprite's u is whole texels)
#define MW_K_IN 104          // brightness of the side beside the picture, of 256 (0.41)
#define MW_K_OUT 18          // brightness at the screen edge, of 256 (0.07)
#define MW_OVERLAP_PX 1.0f   // pixels a strip runs under the picture (no seam; the picture is drawn after it)
#define MW_PAST_PX 2.0f      // pixels a strip runs past the screen edge
#define MW_MIN_SIDE_PX 0.5f  // a side narrower than this (pixels) is not drawn
#define MW_MIN_WIDTH 8       // a picture narrower than this (texels) gets no ambient side (black stays)

// [Window] MenuSides: the words (1 / 0 read too). Unknown -> Black, *known = 0 (the caller logs it). (v3.63 WS363: the
// default and the unknown word are Black, were Ambient; Ambient is hidden now.)
// v3.63 WA363 (aspect_research REPORT stage 2d, the user 2026-11-29: Wide Art approved): WideArt is the new default and
// the unknown word's value ("wideart", "wide", "2"; a picture without art gets Black's sides); Black and the hidden
// Ambient are unchanged.
#define MW_SIDES_BLACK 0
#define MW_SIDES_AMBIENT 1
#define MW_SIDES_WIDEART 2  // v3.63 WA363
// v3.70.1 P3 (staging/options_layout/v3701/WIDESCREEN_WORDS.md "Menus"; the user, 2026-12-03): Full Width, the new value
// and the new default ("fullwidth", "full width", "full", "3"; a new install, a missing key or an unknown word): the
// title / Options / Button Config backdrop (the wobbling grid, pure art: the rows and text are drawn on their own)
// enlarged to the full width, top and bottom cut (MwFullScale); every other picture keeps Wide Art (MwSidesArt): its
// text, list, labels or map are part of what it shows. A stored value is kept (no one-time move).
#define MW_SIDES_FULLWIDTH 3
static int MwSidesParse(const char *s, int *known)
{
    int i;
    char b[16];
    *known = 1;
    if (!s) s = "";
    while (*s == ' ' || *s == '\t') ++s;
    for (i = 0; i < 15 && s[i] && s[i] != ' ' && s[i] != '\t' && s[i] != ';'; ++i)
        b[i] = (char)(s[i] >= 'A' && s[i] <= 'Z' ? s[i] + 32 : s[i]);
    b[i] = 0;
    if (!b[0]) return MW_SIDES_FULLWIDTH;  // missing: the default (IniStr appends it) (v3.63 WA363: Wide Art; WS363: Black; v3.70.1 P3: Full Width)
    if (!strcmp(b, "ambient") || !strcmp(b, "1")) return MW_SIDES_AMBIENT;
    if (!strcmp(b, "black") || !strcmp(b, "0")) return MW_SIDES_BLACK;
    if (!strcmp(b, "wideart") || !strcmp(b, "wide") || !strcmp(b, "2")) return MW_SIDES_WIDEART;  // v3.63 WA363
    if (!strcmp(b, "fullwidth") || !strcmp(b, "full") || !strcmp(b, "3")) return MW_SIDES_FULLWIDTH;  // v3.70.1 P3 ("Full Width": its first word)
    *known = 0;
    return MW_SIDES_FULLWIDTH;  // v3.63 WA363: the default (WS363: Black; v3.62: Ambient)  // v3.70.1 P3: Full Width
}
static const char *const kMwSidesIni[4] = { "Black", "Ambient", "WideArt", "FullWidth" };  // v3.63 WA363: + WideArt  // v3.70.1 P3: + FullWidth
// v3.70.1 P3: the Menus row's order Wide Art (0) / Black (1) / Full Width (2); the hidden Ambient shows as Black
static int MwSidesRowOf(int sides) { return sides == MW_SIDES_WIDEART ? 0 : sides == MW_SIDES_FULLWIDTH ? 2 : 1; }
static int MwSidesOfRow(int row) { return row == 0 ? MW_SIDES_WIDEART : row == 2 ? MW_SIDES_FULLWIDTH : MW_SIDES_BLACK; }
// v3.70.1 P3: 1 = a picture's Wide Art is wanted (Wide Art; Full Width for every picture it does not enlarge)
static int MwSidesArt(int sides) { return sides == MW_SIDES_WIDEART || sides == MW_SIDES_FULLWIDTH; }

// [Window] MenuBackdrop (hidden): the title / Options / Button Config backdrop. Sides (default): 4:3 with MenuSides' sides;
// Stretch: v3.61's full-width stretch. 1 / 0 read too. Unknown -> Sides.
#define MW_BACK_STRETCH 0
#define MW_BACK_SIDES 1
static int MwBackParse(const char *s, int *known)
{
    int i;
    char b[16];
    *known = 1;
    if (!s) s = "";
    while (*s == ' ' || *s == '\t') ++s;
    for (i = 0; i < 15 && s[i] && s[i] != ' ' && s[i] != '\t' && s[i] != ';'; ++i)
        b[i] = (char)(s[i] >= 'A' && s[i] <= 'Z' ? s[i] + 32 : s[i]);
    b[i] = 0;
    if (!b[0] || !strcmp(b, "sides") || !strcmp(b, "1")) return MW_BACK_SIDES;
    if (!strcmp(b, "stretch") || !strcmp(b, "0")) return MW_BACK_STRETCH;
    *known = 0;
    return MW_BACK_SIDES;
}

// One side strip: its span in canvas units (native set) and its texture coordinates at the strip's left / right edge.
typedef struct {
    float x0, x1;  // x0 < x1
    float uL, uR;  // u at x0 / x1 (texels for a sprite, the batch's own units for a batch)
} MwStrip;

// Where a unit x of the interface set lands under the native set
static float MwNative(float cx, float s, float x) { return cx + (x - cx) / s; }

// The band width for a picture of `width` u units: MW_BAND_PERMILLE of it, at least MW_BAND_MIN, at most half of it.
static float MwBand(float width)
{
    float b = width * (float)MW_BAND_PERMILLE / 1000.0f;
    if (b < (float)MW_BAND_MIN) b = (float)MW_BAND_MIN;
    if (b > width * 0.5f) b = width * 0.5f;
    return b;
}

// The two strips beside a picture drawn 4:3 over [px0, px1] whose u runs pu0 (at px0) .. pu1 (at px1), pu0 < pu1.
// cx / hw: the screen's centre and half width under the native set, wpx its width in pixels, s: the squeeze. Each strip
// mirrors the band next to
// its edge: the u at the picture's edge is the picture's edge texel (half a texel in: `half`, 0.5 for whole-texel
// sprites, 0 for a batch) and runs `band` into the picture toward the screen edge. Returns a bit mask: 1 = left drawn,
// 2 = right drawn; 0 when nothing is to be drawn (4:3, a picture as wide as the screen, implausible input).
static int MwStrips(float cx, float hw, int wpx, float s, float px0, float px1, float pu0, float pu1, float half,
                    MwStrip *left, MwStrip *right)
{
    float n0, n1, band, unit;
    int m = 0;
    if (!(s > 1.001f) || !(s < 16.0f) || !(hw > 0.0f) || wpx < 16 || wpx > 65536 || !(px1 > px0) ||
        !(pu1 - pu0 >= (float)MW_MIN_WIDTH))
        return 0;
    unit = 2.0f * hw / (float)wpx;  // canvas units a pixel
    if (!(px1 - px0 < 1.0e5f) || !(pu1 - pu0 < 1.0e6f)) return 0;  // also catches NaN / infinities
    n0 = MwNative(cx, s, px0);
    n1 = MwNative(cx, s, px1);
    band = MwBand(pu1 - pu0);
    if (n0 - (cx - hw) >= MW_MIN_SIDE_PX * unit) {
        left->x0 = cx - hw - MW_PAST_PX * unit;
        left->x1 = n0 + MW_OVERLAP_PX * unit;
        left->uL = pu0 + band + half;  // the screen edge: the band's inner end (a mirror)
        left->uR = pu0 + half;         // beside the picture: its edge texel
        m |= 1;
    }
    if ((cx + hw) - n1 >= MW_MIN_SIDE_PX * unit) {
        right->x0 = n1 - MW_OVERLAP_PX * unit;
        right->x1 = cx + hw + MW_PAST_PX * unit;
        right->uL = pu1 - half;
        right->uR = pu1 - band - half;
        m |= 2;
    }
    return m;
}

// A sprite's u0 / u1 (whole texels; the game draws u0 + 0.5 at the left vertices and u1 - 0.5 at the right) for a strip
// whose wanted u at its edges is uL / uR (texel centres from MwStrips with half = 0.5).
static int MwRound(float x) { return (int)(x >= 0.0f ? x + 0.5f : x - 0.5f); }
static void MwSpriteU(const MwStrip *st, int *u0, int *u1)
{
    *u0 = MwRound(st->uL - 0.5f);
    *u1 = MwRound(st->uR + 0.5f);
}

// Brightness k (of 256) on an AABBGGRR / AARRGGBB colour: the three colour bytes scaled, alpha kept.
static unsigned int MwScale(unsigned int c, int k)
{
    unsigned int out = c & 0xFF000000u;
    int i;
    if (k < 0) k = 0;
    if (k > 256) k = 256;
    for (i = 0; i < 24; i += 8) out |= ((((c >> i) & 0xFFu) * (unsigned int)k) >> 8) << i;
    return out;
}

// The vertex brightness of a strip: kIn beside the picture, kOut at the screen edge; Black sides use 0 / 0.
static void MwShade(int ambient, int *kIn, int *kOut)
{
    *kIn = ambient ? MW_K_IN : 0;
    *kOut = ambient ? MW_K_OUT : 0;
}

// The picture's extent from a list of vertices (stride `stride` floats; x at +0, u at +5, v at +6, the batch layout
// x y z rhw colour u v): x range, and u at the leftmost / rightmost vertex, v range. 0 when n < 3 or a value is not finite.
typedef struct { float x0, x1, y0, y1, uAtX0, uAtX1, v0, v1; } MwExtent;
static int MwBatchExtent(const float *v, int n, int stride, MwExtent *e)
{
    int i;
    if (!v || n < 3 || stride < 7) return 0;
    e->x0 = e->y0 = e->v0 = 1.0e30f;
    e->x1 = e->y1 = e->v1 = -1.0e30f;
    e->uAtX0 = e->uAtX1 = 0.0f;
    for (i = 0; i < n; ++i, v += stride) {
        const float x = v[0], y = v[1], u = v[5], t = v[6];
        if (!(x > -1.0e6f && x < 1.0e6f) || !(y > -1.0e6f && y < 1.0e6f) || !(u > -1.0e6f && u < 1.0e6f) ||
            !(t > -1.0e6f && t < 1.0e6f))
            return 0;
        if (x < e->x0) e->x0 = x, e->uAtX0 = u;
        if (x > e->x1) e->x1 = x, e->uAtX1 = u;
        if (y < e->y0) e->y0 = y;
        if (y > e->y1) e->y1 = y;
        if (t < e->v0) e->v0 = t;
        if (t > e->v1) e->v1 = t;
    }
    return e->x1 > e->x0 && e->y1 > e->y0;
}

// ---------------------------------------------------------------- v3.63 WS363
// USER_FEEDBACK_v362 QA 3 / QA 6 ("does nothing for the options menu"; the 32:9 shot: the paused Room 302 scene beside the
// 4:3 Options picture) and staging/aspect_research/REPORT.md 0.1 / stage 1 (the user's decision of 2026-11-29: plain
// black sides until a picture has its Wide Art; no run-time Ambient look by default).
// The cause: MwBatchSides measures a batch at the flush's ENTRY (0x564210), but in shader space 0 (and 2) the flush itself
// adds the GS offset later (0x564030: x += 0x800 - 0x55A0C0() / 2 = 1792; 0x55A0C0 is `mov eax, 200h; ret`, stock), so
// the grid's (and the Load Game picture's) vertices are still canvas units 0 .. 512 (centre 256) there. v3.62 took the
// centre from the native constants (-c3.x / c2.x = 2048): every picture lay 1792 units left of where it is, so no left
// strip ("(right only)" for 00553286 / 00570584 at every size in the user's log) and a right strip 1792 units too far
// left that the flush then moved +1792: off the screen. The grid was still made 4:3, so beside it the screen showed what
// lay under it (the paused scene in the pause's Options, the title's black). MwBatchCentre takes the offset out; space 1
// (640 units) gets none from the flush (as v3.62).
#define MW_OFS_X 1792.0f  // 0x564030: the flush's x offset in spaces 0 / 2: 0x800 - 512 / 2 (0x55A0C0 returns 512)

// The canvas centre and half width of a batch's vertices as the flush hook sees them (before 0x564030), from the
// native set: space 0: c2.x = sx / 256, c3.x = -8 sx (the screen is 2048 -+ 256 / sx in GS units, minus the offset the
// flush adds later: 256 -+ 256); space 1: c94.x = 1 / 320, c95.x = -1 (320 -+ 320, no offset). 0 = implausible
// constants, or space 2 / 3 (world batches: MwBatchSides never measures them).
static int MwBatchCentre(int space, float c2x, float c3x, float c94x, float c95x, float *cx, float *hw)
{
    if (space == 0) {
        if (!(c2x > 1.0e-5f && c2x < 1.0f) || !(c3x > -1.0e6f && c3x < 1.0e6f)) return 0;
        *cx = -c3x / c2x - MW_OFS_X;
        *hw = 1.0f / c2x;
        return 1;
    }
    if (space == 1) {
        if (!(c94x > 1.0e-5f && c94x < 1.0f) || !(c95x > -1.0e6f && c95x < 1.0e6f)) return 0;
        *cx = -c95x / c94x;
        *hw = 1.0f / c94x;
        return 1;
    }
    return 0;
}

// v3.63 WS363: the wide sides' default and the one-time move to it. v3.62 wrote MenuSides / CutsceneSides = Ambient
// into every ini by itself (the missing key's default); v3.63's default is Black. While [Window] WideSidesV is below
// 363 an Ambient (or 1) value is the old default: it becomes Black once (the caller writes it and the marker). After
// the marker the value is the user's own: Ambient is honoured (hidden: the row shows Black only).
#define MW_SIDES_MARKER 363
static int MwSidesMigrates(int marker, int sides) { return marker < MW_SIDES_MARKER && sides == MW_SIDES_AMBIENT; }
// v3.63 WA363: where the move goes: MenuSides to the new default WideArt (the row's Wide Art), CutsceneSides to Black
// (cut-scenes are live pictures: never Wide Art, the user's v3.60 rule and REPORT stage 4).
static int MwSidesMigrateTo(int menu) { return menu ? MW_SIDES_WIDEART : MW_SIDES_BLACK; }
// v3.64 WS364 (USER_FEEDBACK_v3633 issue 1): black strips drawn beside the backdrop (MenuSides Black, or WideArt for a
// picture without its art) arm the 4:3 clip for the rest of the frame, as Wide Art does, so the Options page slide does
// not show over them. Ambient (v3.62's hidden look) stays as it was: no clip.
static int MwSidesClipArms(int sides) { return sides == MW_SIDES_BLACK || MwSidesArt(sides); }  // v3.70.1 P3: + Full Width's fallback (Wide Art)

// ---------------------------------------------------------------- v3.70.1 P3: Menus Full Width (the backdrop enlarged)
// The grid's batch is drawn with Menus43's interface set (the canvas 4:3 in the middle: a unit x lands at native
// cx + (x - cx) / s). Full Width scales every vertex about the canvas centre (cx, cy) by k = s x (the canvas width /
// the picture's width, at least 1): the picture's width then spans the screen's (cx -+ hw native) and its height
// k / s times the canvas height, the top and bottom cut by the screen. One k for x and y: no stretch. Refused (0: the
// caller falls back to Wide Art) for 4:3, a bad squeeze, or a picture that is not a centred full-canvas backdrop: its
// width under MW_FULL_MIN_W of the canvas, its centre more than MW_FULL_OFF canvas units off (cx, cy), or k > MW_FULL_MAXK.
#define MW_FULL_MIN_W 0.90f   // the picture covers at least this share of the canvas width
#define MW_FULL_OFF 16.0f     // canvas units its centre may lie off the canvas centre (the grid's wobble)
#define MW_FULL_MAXK 6.0f     // k at most (32:9 is s = 2.37)
static int MwFullScale(float cx, float cy, float hw, float s, const MwExtent *e, float *k)
{
    float w, mx, my;
    if (!e || !k || !(s > 1.001f) || !(s < 16.0f) || !(hw > 0.0f && hw < 1.0e5f) || !(cy > -1.0e5f && cy < 1.0e5f)) return 0;
    w = e->x1 - e->x0;
    if (!(w >= MW_FULL_MIN_W * 2.0f * hw) || !(w < 1.0e5f) || !(e->y1 - e->y0 > 0.0f)) return 0;  // (NaN too)
    mx = 0.5f * (e->x0 + e->x1) - cx;
    my = 0.5f * (e->y0 + e->y1) - cy;
    if (mx > MW_FULL_OFF || mx < -MW_FULL_OFF || my > MW_FULL_OFF || my < -MW_FULL_OFF) return 0;
    *k = s * (w < 2.0f * hw ? 2.0f * hw / w : 1.0f);
    return *k <= MW_FULL_MAXK;
}
// One vertex (x, y) of the batch scaled about (cx, cy) by k
static void MwFullVertex(float cx, float cy, float k, float *x, float *y)
{
    *x = cx + (*x - cx) * k;
    *y = cy + (*y - cy) * k;
}
// The canvas's vertical centre of a batch space (space 0: the 512 x 448 sprite canvas, 224; space 1: 640 x 480, 240)
static float MwCanvasCy(int space) { return space == 1 ? 240.0f : 224.0f; }

#endif
