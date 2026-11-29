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

// [Window] MenuSides: the words (1 / 0 read too). Unknown -> Ambient, *known = 0 (the caller logs it).
#define MW_SIDES_BLACK 0
#define MW_SIDES_AMBIENT 1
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
    if (!b[0]) return MW_SIDES_AMBIENT;  // missing: the default (IniStr appends it)
    if (!strcmp(b, "ambient") || !strcmp(b, "1")) return MW_SIDES_AMBIENT;
    if (!strcmp(b, "black") || !strcmp(b, "0")) return MW_SIDES_BLACK;
    *known = 0;
    return MW_SIDES_AMBIENT;
}
static const char *const kMwSidesIni[2] = { "Black", "Ambient" };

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

#endif
