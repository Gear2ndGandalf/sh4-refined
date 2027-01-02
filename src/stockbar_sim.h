// stockbar_sim.h: v4.7.0 HDBAR: the game's own health gauge drawn by us, sharp at any size, with colours and charge effects. Pure: a HstBatch, a
// HstLook and the values in; no game memory, no clock, no device. hud.inc draws it in play and on the Options pages, menupv_menu.inc in the
// floating menu's box. Test: test\stockbar_test.c (numbers), test\stockbar_dump.c (pictures).
//
// No atlas: the gauge is line art, so it is made of triangles with soft rims (hudstyle_sim.h section 3) at the size it is shown: nothing to
// bake, no texture, as sharp at 4K as at 720p, and there from the first frame. Lines lie on whole pixels.
//
// THE PLACE. The game's numbers, in units of its 512 x 448 canvas: the frame's picture 200 x 48 at 22, 22 (one texel a unit), the fill 134 x 5 at
// 41, 44, the charge dial's middle 206, 47 with radius 8; all of them move with the hit shake. Below everything is in texels of the frame's
// picture (canvas minus 22): the drawing in it was measured: the outline's upper and lower line at y 20.5 and 27.5, its tip at x 9.4, the bar
// behind the tip at 16.8, the right end's outermost point at 152.6; the faint second line 3 further out; 16 marks at 23.5 + 8 i; the dial's
// ring round 183.5, 24 with radius 9.5 rows, its faint ring at 12.4. A canvas unit is 7 / 6 as wide as high on the screen: the ends stay round.
#ifndef STOCKBAR_SIM_H
#define STOCKBAR_SIM_H
#include "hudplus_sim.h"

#define STB_X0 22.0f            // the frame's picture on the canvas
#define STB_Y0 22.0f
#define STB_MID 24.0f           // the bar's and the dial's middle line
#define STB_HALF 3.5f           // from there to the outline
#define STB_TIP 9.4f
#define STB_NECK 16.8f
#define STB_END 152.6f
#define STB_FILL0 19.0f         // the fill: 134 wide
#define STB_FILLW 134.0f
#define STB_DIAL 183.5f
#define STB_DIALR 9.5f
enum { STB_TICKS = 16 };
enum { STBF_OFF, STBF_FRAME, STBF_MARKS, STBF_SURGE, STBF_HEAT, STBF_N };   // = HUDR_SFX's values
enum { STBC_OWN, STBC_N = 7 };                                             // Original, then the plus's six

typedef struct {
    float x, y, kx, ky;         // the pixel of the picture's corner (canvas 22, 22, shake included); pixels a texel
    float a;                    // 0 .. 1: the game's fade (its rest = 1)
    float hp, lost, gain;       // 0 .. 1 of the bar: the fill; the piece a hit has just taken (after the fill); what a heal has just brought (its end)
    float beat;                 // the fill's pulse now, -64 .. 64 (StbBeat)
    int col, line, ring;        // STBC_*
    float charge, vis;          // 0 .. 1; how much of the effect is there (a release: 1 -> 0)
    float flash, dial, regen;   // 1 -> 0 as the charge becomes full; the dial is there; the regen glow
    int fx;                     // STBF_*
    float t, run;               // a running clock in seconds; Surge's way (StbRun)
} StbIn;

// the game's pulse, in steps of its colour: slow when full, faster under a half, hard under 0.3. pulse = its counter (30 a second)
static float StbBeat(float r, int full, int pulse)
{
    const float p = (float)pulse;
    return full ? 16.0f * sinf(p * 0.09817477f) : r < 0.3f ? 64.0f * sinf(p * 0.3926991f) : r < 0.5f ? 48.0f * sinf(p * 0.2617994f) : 0.0f;
}
static unsigned StbOwnRgb(float r, int full, float beat)     // the game's fill colour by its level, 0xRRGGBB as it is seen (0x80 = full)
{
    static const float kFull[3][3] = { { 80, 32, 0 }, { 32, 80, 32 }, { 32, 32, 80 } }, kNone[3][3] = { { 80, 32, 0 }, { 80, 32, 0 }, { 32, 80, 32 } };
    const int k = r < 0.3f && !full ? 0 : r < 0.5f && !full ? 1 : 2;
    unsigned o = 0;
    int i;
    for (i = 0; i < 3; ++i) o = o << 8 | (unsigned)HplClamp(2.0f * (kNone[k][i] + (kFull[k][i] - kNone[k][i]) * (k ? HplSat(r) : 0.0f) + beat), 0.0f, 255.0f);
    return o;
}
static const unsigned kStbRgb[STBC_N] = { 0xD6D6DAu, 0xEC78AAu, 0x60CEE2u, 0xE8B854u, 0xD63A32u, 0x70C478u, 0xC8CED6u };  // (the mock-up's, 2027-01-01)
static int StbCol(int c) { return c > 0 && c < STBC_N ? c : 0; }

// ---------------------------------------------------------------- strokes and glows
enum { STB_PTS = 48 };
typedef struct { int n; float x[STB_PTS], y[STB_PTS]; } StbPath;
typedef struct { float yc, d, w, xc, r; float kx, ky, x; } StbGeo;          // the middle line; the outline's inner edge, its width; the right end's circle
static float StbX(const StbGeo *g, float tx) { return g->x + tx * g->kx; }
static void StbGeoMake(StbGeo *g, const StbIn *in)
{
    g->kx = in->kx, g->ky = in->ky, g->x = in->x;
    g->yc = HstRound(in->y + STB_MID * in->ky);
    g->w = HplMax(1.0f, HstRound(0.85f * in->ky));
    g->d = HplMax(2.0f, HstRound(STB_HALF * in->ky - 0.5f * g->w));
    g->r = g->d + 0.5f * g->w;
    g->xc = StbX(g, STB_END) - g->r;
}
static void StbOutline(StbPath *p, const StbGeo *g, float o)                 // the closed outline, o pixels outside the drawn one
{
    enum { ARC = 20 };
    const float r = g->r + o, nx = StbX(g, STB_NECK) - 0.9f * o;
    int i;
    p->n = 0;
    p->x[p->n] = StbX(g, STB_TIP) - 1.37f * o, p->y[p->n++] = g->yc;
    p->x[p->n] = nx, p->y[p->n++] = g->yc - r;
    for (i = 0; i <= ARC; ++i) {
        const float a = HST_PI * (float)i / (float)ARC;
        p->x[p->n] = g->xc + r * sinf(a), p->y[p->n++] = g->yc - r * cosf(a);
    }
    p->x[p->n] = nx, p->y[p->n++] = g->yc + r;
}
// a closed path drawn with a cross section: m places (pixels to the outer side) and their colours; blunt = how far a corner may reach (small: far)
static void StbStroke(HstBatch *b, const StbPath *p, int m, const float *off, const HstCol *c, float blunt)
{
    float ox[STB_PTS], oy[STB_PTS];
    int i, j;
    for (i = 0; i < p->n; ++i) {
        const int q = (i + p->n - 1) % p->n, s = (i + 1) % p->n;
        const float ax = p->x[i] - p->x[q], ay = p->y[i] - p->y[q], bx = p->x[s] - p->x[i], by = p->y[s] - p->y[i];
        const float la = HplMax(sqrtf(ax * ax + ay * ay), 1e-4f), lb = HplMax(sqrtf(bx * bx + by * by), 1e-4f);
        const float n0x = ay / la, n0y = -ax / la, n1x = by / lb, n1y = -bx / lb, k = 1.0f / HplMax(1.0f + n0x * n1x + n0y * n1y, blunt);
        ox[i] = (n0x + n1x) * k, oy[i] = (n0y + n1y) * k;                     // (clockwise on the screen: outwards)
    }
    for (i = 0; i < p->n; ++i) {
        const int s = (i + 1) % p->n;
        for (j = 0; j + 1 < m; ++j)
            HstQ(b, p->x[i] + ox[i] * off[j], p->y[i] + oy[i] * off[j], c[j], p->x[i] + ox[i] * off[j + 1], p->y[i] + oy[i] * off[j + 1], c[j + 1],
                 p->x[s] + ox[s] * off[j], p->y[s] + oy[s] * off[j], c[j], p->x[s] + ox[s] * off[j + 1], p->y[s] + oy[s] * off[j + 1], c[j + 1]);
    }
}
static void StbLine(HstBatch *b, const StbPath *p, float w, HstCol c)         // a line w wide with half a pixel of soft rim
{
    float o[4];
    HstCol k[4];
    w = HplMax(w, 1.0f);
    o[0] = -0.5f * w - 0.5f, o[1] = -0.5f * w + 0.5f, o[2] = 0.5f * w - 0.5f, o[3] = 0.5f * w + 0.5f, k[0] = k[3] = 0, k[1] = k[2] = c;
    StbStroke(b, p, 4, o, k, 0.25f);
}
static void StbHalo(HstBatch *b, const StbPath *p, float w, float in, HstCol c)   // light round a line: w pixels to the outside, in to the inside
{
    const float o[6] = { -in, -0.40f * in, 0.0f, 0.22f * w, 0.55f * w, w };
    HstCol k[6];
    k[0] = k[5] = 0, k[1] = HstColScale(c, 0.40f), k[4] = HstColScale(c, 0.16f), k[3] = HstColScale(c, 0.62f), k[2] = c;
    StbStroke(b, p, 6, o, k, 1.1f);
}
static void StbSpot(HstBatch *b, float cx, float cy, float rx, float ry, HstCol c, int n)  // a soft spot
{
    static const float kR[4] = { 0.0f, 0.25f, 0.58f, 1.0f }, kK[4] = { 1.0f, 0.62f, 0.16f, 0.0f };
    HstCol k[4];
    int i, j;
    float s0 = 0.0f, c0 = 1.0f;
    if (!(rx > 0.0f) || !(ry > 0.0f)) return;
    for (j = 0; j < 4; ++j) k[j] = HstColScale(c, kK[j]);
    for (i = 1; i <= n; ++i) {
        const float a = 2.0f * HST_PI * (float)i / (float)n, s1 = sinf(a), c1 = cosf(a);
        for (j = 0; j < 3; ++j) {
            float x[3], y[3];
            HstCol q[3];
            if (j) {
                HstQ(b, cx + rx * kR[j] * s0, cy + ry * kR[j] * c0, k[j], cx + rx * kR[j + 1] * s0, cy + ry * kR[j + 1] * c0, k[j + 1],
                     cx + rx * kR[j] * s1, cy + ry * kR[j] * c1, k[j], cx + rx * kR[j + 1] * s1, cy + ry * kR[j + 1] * c1, k[j + 1]);
                continue;
            }
            x[0] = cx, y[0] = cy, q[0] = k[0], x[1] = cx + rx * kR[1] * s0, y[1] = cy + ry * kR[1] * c0, x[2] = cx + rx * kR[1] * s1, y[2] = cy + ry * kR[1] * c1, q[1] = q[2] = k[1];
            HstTri(b, x, y, q);
        }
        s0 = s1, c0 = c1;
    }
}

// ---------------------------------------------------------------- the liquid
static float StbFillHalf(const StbGeo *g, float ky, float x)                  // how high the fill may stand at x: a hair inside the outline, round at the end
{
    const float lim = HplMax(g->d - HplMax(1.0f, HstRound(0.35f * ky)), 1.0f), h = HplMin(HplMax(HstRound(2.5f * ky), 1.0f), lim), e = x - g->xc;
    return e <= 0.0f ? h : e >= lim ? 0.0f : HplMin(h, sqrtf(lim * lim - e * e));
}
// the part x0 .. x1 of the liquid, lit from above; a0, a1 = its strength at the two ends; flat = one colour (light on it)
static void StbLiquid(HstBatch *b, const HstLook *l, const StbGeo *g, float x0, float x1, unsigned rgb, float a0, float a1, int light)
{
    static const float kY[6] = { -1.0f, -0.52f, -0.30f, 0.38f, 0.62f, 1.0f };
    const unsigned hi = HplMul(rgb, 1.0f, 0.16f), lo = HplMul(rgb, 0.70f, 0.0f);
    const unsigned row[6] = { hi, HplMul(rgb, 1.0f, 0.13f), rgb, rgb, lo, HplMul(rgb, 0.64f, 0.0f) };
    const float end = g->xc + g->d;
    float px = x0;
    int i, n, k, seg;
    HstCol pc[6], qc[6];
    x1 = HplMin(x1, end);
    if (!(x1 - x0 > 0.05f) || (a0 <= 0.0f && a1 <= 0.0f)) return;
    n = x1 > g->xc ? 10 : 1;
    for (k = 0; k < 6; ++k) pc[k] = light ? HstAdd(l, rgb, a0) : HstC(l, row[k], a0);
    for (i = x0 < g->xc ? 0 : 1; i <= n; ++i) {                              // one piece to the round end, then thin ones
        const float s = HplMax(x0, g->xc), x = n == 1 ? x1 : i == 0 ? g->xc : s + (x1 - s) * sinf(0.5f * HST_PI * (float)i / (float)n), t = (x - x0) / (x1 - x0), a = a0 + (a1 - a0) * t;
        float h0 = StbFillHalf(g, g->ky, px), h1 = StbFillHalf(g, g->ky, x);
        if (n == 1 && i == 0) continue;
        for (k = 0; k < 6; ++k) qc[k] = light ? HstAdd(l, rgb, a) : HstC(l, row[k], a);
        for (seg = 0; seg < 5; ++seg) {
            const float y0 = kY[seg], y1 = kY[seg + 1];
            HstQ(b, px, g->yc + y0 * h0, pc[seg], x, g->yc + y0 * h1, qc[seg], px, g->yc + y1 * h0, pc[seg + 1], x, g->yc + y1 * h1, qc[seg + 1]);
        }
        px = x, memcpy(pc, qc, sizeof pc);
    }
}
static void StbBand(HstBatch *b, const HstLook *l, const StbGeo *g, float cx, float half, float x0, float x1, unsigned rgb, float k)  // a wave of light in it, cut at x0 .. x1
{
    static const float kA[7] = { 0.0f, 0.20f, 0.58f, 1.0f, 0.58f, 0.20f, 0.0f };
    int i;
    for (i = 0; i < 6; ++i) {
        float a = cx + half * ((float)i / 3.0f - 1.0f), e = a + half / 3.0f, ka = kA[i], ke = kA[i + 1];
        const float w = e - a, s = ke - ka;
        if (e <= x0 || a >= x1) continue;
        if (a < x0) ka += s * (x0 - a) / w, a = x0;
        if (e > x1) ke -= s * (e - x1) / w, e = x1;
        StbLiquid(b, l, g, a, e, rgb, k * ka, k * ke, 1);
    }
}

// ---------------------------------------------------------------- the effects' colours and motion
static unsigned StbWarm(const HstLook *l, unsigned rgb) { return HstMap(l, rgb, HSR_FILL); }  // (under a filter: its own ramp)
#define STB_HOT 0xFFECC4u
#define STB_GLOW 0xFFBE5Au
static float StbFull(const StbIn *in) { return in->charge >= 0.999f ? 1.0f : 0.0f; }
static float StbPower(const StbIn *in)                                       // full: one flash, then a slow pulse; 0 .. 1.6 (charging: 0.75)
{
    const float s = 0.5f + 0.5f * sinf(in->t * 5.0f);                        // (0.8 a second)
    return StbFull(in) > 0.0f ? (0.62f + 0.38f * s) * (1.0f - in->flash) + 1.6f * in->flash : 0.62f;
}
static float StbGap(float q) { return 46.0f - 30.0f * HplSat(q); }           // Surge: texels from wave to wave
static void StbRun(float *run, float q, float dt) { *run = fmodf(*run + dt * (22.0f + 78.0f * HplSat(q)) / StbGap(q), 1.0f); }  // in waves

static void StbFxFrame(HstBatch *b, const HstLook *l, const StbIn *in, const StbGeo *g, const StbPath *p)   // the outline lights up from the tip to the end
{
    const float x0 = b->cx0, y0 = b->cy0, x1 = b->cx1, y1 = b->cy1, q = HplSat(in->charge), xe = StbX(g, STB_TIP + (STB_END - STB_TIP) * q), pw = StbPower(in);
    const float a = HplSat(in->a * in->vis), full = StbFull(in);
    const unsigned hot = StbWarm(l, STB_HOT), glow = StbWarm(l, STB_GLOW);
    if (full <= 0.0f) HstClip(b, x0, y0, HplMin(x1, HstRound(xe)), y1);
    StbHalo(b, p, (5.0f + 2.2f * full * pw) * g->ky, 2.0f * g->ky, HstAdd(l, glow, a * HplMin(0.62f * pw + 0.10f * full, 1.0f)));
    StbLine(b, p, g->w + 0.3f * g->ky * full, HstC(l, hot, a));
    HstClip(b, x0, y0, x1, y1);
    if (full > 0.0f) {
        const float xs = StbX(g, STB_FILL0);
        const float xf = HplMax(xs, StbX(g, STB_FILL0 + STB_FILLW * HplSat(in->hp)));
        StbLiquid(b, l, g, xs, xf, glow, a * (0.04f * pw + 0.30f * in->flash), a * (0.04f * pw + 0.30f * in->flash), 1);   // the glass fills with light,
        StbLiquid(b, l, g, xf, g->xc + g->d, glow, a * 0.36f * pw, a * 0.36f * pw, 1);                                      // the colour stays the colour
        return;
    }
    if (xe > StbX(g, STB_TIP) + g->ky) {                                     // the two running ends
        const float half = xe < StbX(g, STB_NECK) ? g->r * (xe - StbX(g, STB_TIP)) / (StbX(g, STB_NECK) - StbX(g, STB_TIP)) : xe <= g->xc ? g->r : sqrtf(HplMax(g->r * g->r - (xe - g->xc) * (xe - g->xc), 0.0f));
        const HstCol c = HstAdd(l, StbWarm(l, 0xFFDC96u), 0.95f * a);
        StbSpot(b, xe, g->yc - half, 4.2f * g->ky, 3.4f * g->ky, c, 20), StbSpot(b, xe, g->yc + half, 4.2f * g->ky, 3.4f * g->ky, c, 20);
    }
}
static void StbTick(HstBatch *b, const StbGeo *g, int i, float w, float h, HstCol c)   // mark i: w, h in pixels, on whole ones
{
    const float x = HstRound(StbX(g, 23.5f + 8.0f * (float)i) - 0.5f * w);
    HstRect(b, x, g->yc - h, x + w, g->yc + h, c, c);
}
static void StbFxMarks(HstBatch *b, const HstLook *l, const StbIn *in, const StbGeo *g)  // the marks light up one after the other
{
    const float a = HplSat(in->a * in->vis), pw = StbPower(in), full = StbFull(in), w = HplMax(1.0f, HstRound(0.95f * g->ky));
    const unsigned hot = StbWarm(l, 0xFFF6E0u), glow = StbWarm(l, 0xFFCE78u);
    int i;
    for (i = 0; i < STB_TICKS; ++i) {
        const float on = HplSat(HplSat(in->charge) * (float)STB_TICKS - (float)i), x = StbX(g, 23.5f + 8.0f * (float)i);
        const float run = full * 0.5f * (1.0f + sinf(in->t * 5.0f - (float)i * 0.55f)), h = HplMax(1.0f, HstRound(StbFillHalf(g, g->ky, x)));
        if (on <= 0.0f) break;
        StbSpot(b, x, g->yc, (3.0f + 1.6f * full * pw) * g->ky, (5.4f + 1.6f * full * pw) * g->ky, HstAdd(l, glow, a * on * HplMin(0.50f + 0.35f * run + 0.5f * in->flash, 1.0f)), 14);
        StbTick(b, g, i, w, h, HstC(l, hot, a * on));
    }
}
static void StbFxSurge(HstBatch *b, const HstLook *l, const StbIn *in, const StbGeo *g, float x0, float x1)   // waves of light run through the colour
{
    const float q = HplSat(in->charge), gap = StbGap(q) * g->kx, a = HplSat(in->a * in->vis) * HplSat(q * 8.0f), pw = StbPower(in), full = StbFull(in), half = 4.6f * g->kx;
    const unsigned c = StbWarm(l, 0xFFFAECu), glow = StbWarm(l, 0xFFE2AAu);
    int i;
    if (!(x1 > x0) || !(gap > 1.0f)) return;
    for (i = -1; i < 12; ++i) {
        const float x = x0 + ((float)i + in->run) * gap;
        if (x - half > x1) break;
        StbBand(b, l, g, x, half, x0, x1, c, a * HplMin(0.50f + 0.26f * full * pw, 1.0f));
        if (x > x0 && x < x1) StbSpot(b, x, g->yc, 3.6f * g->ky, (5.0f + 1.5f * full) * g->ky, HstAdd(l, glow, a * HplMin(0.14f + 0.20f * full * pw, 0.5f)), 14);
    }
    if (full > 0.0f) StbLiquid(b, l, g, x0, x1, c, a * 0.34f * in->flash, a * 0.34f * in->flash, 1);
}
static void StbFxHeat(HstBatch *b, const HstLook *l, const StbIn *in, const StbGeo *g, const StbPath *p)   // the frame glows like hot metal, embers rise
{
    const float v = HplSat(in->charge), a = HplSat(in->a * in->vis), pw = StbPower(in), full = StbFull(in);
    const unsigned metal = 0xFF0000u | (unsigned)(70.0f + 130.0f * v) << 8 | (unsigned)(30.0f + 70.0f * v), hc = StbWarm(l, metal);
    const int n = (int)(5.0f + 18.0f * v + 11.0f * full);
    int i;
    StbHalo(b, p, (4.2f + 2.6f * full * pw) * g->ky, 1.9f * g->ky, HstAdd(l, hc, a * HplMin(v * (0.50f + 0.45f * full * pw), 1.0f)));
    StbLine(b, p, g->w, HstC(l, hc, a * (0.35f + 0.65f * v)));
    if (full > 0.0f) {
        const float xs = StbX(g, STB_FILL0), xf = HplMax(xs, StbX(g, STB_FILL0 + STB_FILLW * HplSat(in->hp)));
        StbLiquid(b, l, g, xs, xf, hc, a * (0.03f * pw + 0.26f * in->flash), a * (0.03f * pw + 0.26f * in->flash), 1);
        StbLiquid(b, l, g, xf, g->xc + g->d, hc, a * 0.28f * pw, a * 0.28f * pw, 1);
    }
    for (i = 0; i < n; ++i) {                                                // each has its own life; a new place in every round
        const float per = 0.9f + 0.8f * HplHash2(i, 1, 9u), u = in->t / per + HplHash2(i, 2, 9u), ph = u - floorf(u);
        const int round = (int)floorf(u) & 1023;
        const float h0 = HplHash2(i, round, 11u), h1 = HplHash2(i, round, 12u), h2 = HplHash2(i, round, 13u);
        const float x = StbX(g, 14.0f + 136.0f * h0) + (sinf(in->t * 3.0f + 6.3f * h1) * 0.9f + 2.0f * ph * (h2 - 0.5f)) * g->ky;
        const float y = g->yc - (4.0f + ph * (4.5f + 8.0f * v) * (0.5f + 0.8f * h1)) * g->ky, r = HplMax((0.28f + 0.34f * h2) * g->ky, 0.55f);
        const float k = a * (1.0f - ph) * HplSat(ph * 8.0f) * HplSat(v * 4.0f);
        StbSpot(b, x, y, 3.2f * r, 3.2f * r, HstAdd(l, StbWarm(l, 0xFF7828u), 0.55f * k), 6);
        HstRect(b, x - r, y - r, x + r, y + r, HstC(l, StbWarm(l, 0xFFBE64u), k), HstC(l, StbWarm(l, 0xFFBE64u), k));
    }
}

// ---------------------------------------------------------------- all of it
static void StbDraw(HstBatch *b, const HstLook *l, const StbIn *in)
{
    const int vis = l->vision != HBT_STOCK, col = StbCol(in->col), lin = StbCol(in->line), rin = StbCol(in->ring);
    const float hp = HplSat(in->hp), q = HplSat(in->charge), a = HplSat(in->a), ky = in->ky;
    unsigned fill, line, faint, dial, lost, gain;
    float x0, xf, w1, o, k;
    StbGeo g;
    StbPath p, far_;
    int i;
    if (!b || !(in->kx > 0.05f) || !(ky > 0.05f) || !HstFin(in->x) || !HstFin(in->y) || !(a > 0.002f)) return;
    // the colours. Under a filter they are its own ramp, whatever was chosen: the level stays readable by its lightness there
    fill = vis ? HstValueRgb(l, hp) : col ? kStbRgb[col] : StbOwnRgb(hp, hp >= 0.995f, 0.0f);
    fill = HplMul(fill, 1.0f + in->beat / 200.0f, vis || col ? 0.0f : in->beat / 128.0f * 0.8f);
    lost = vis ? HstMix(l->low, l->beat, 0.5f) : col ? HplMul(fill, 0.42f, 0.0f) : 0x901410u;
    gain = vis ? l->heal : col ? HstMix(fill, 0xFFFFFFu, 0.55f) : 0x4A6CFFu;
    line = vis ? l->outline : lin ? HstMix(kStbRgb[lin], 0xFFFFFFu, 0.22f) : kStbRgb[0];
    faint = vis ? l->line : lin ? HplMul(kStbRgb[lin], 0.72f, 0.0f) : 0x96969Au;
    dial = vis ? l->ringFill : rin ? kStbRgb[rin] : 0xECD696u;
    StbGeoMake(&g, in);
    StbOutline(&p, &g, 0.0f);
    w1 = HplMax(1.0f, HstRound(0.42f * ky)), o = HstRound(3.0f * ky) + 0.5f * (w1 - g.w);
    StbOutline(&far_, &g, o);
    x0 = HstRound(StbX(&g, STB_FILL0)), xf = hp > 0.0f ? HplMax(StbX(&g, STB_FILL0 + STB_FILLW * hp), x0 + 1.0f) : x0;
    {                                                                        // the dark band between the two lines: the bar is readable on any wall
        const float d0 = 0.35f * g.w, d1 = o, off[5] = { -d1 * 0.55f, d0 - 0.5f * d1, d0, d1 * 0.82f, d1 };
        const HstCol c = HstC(l, vis ? l->panel1 : 0x121214u, 0.46f * a), e[5] = { 0, HstColScale(c, 0.45f), c, c, 0 };
        StbStroke(b, &p, 5, off, e, 0.5f);
    }
    StbLine(b, &far_, w1, HstC(l, faint, 0.42f * a));
    StbLiquid(b, l, &g, x0, xf, fill, 0.84f * a, 0.84f * a, 0);
    if (in->lost > 0.0f) StbLiquid(b, l, &g, xf, StbX(&g, STB_FILL0 + STB_FILLW * HplMin(hp + in->lost, 1.0f)), lost, 0.84f * a, 0.84f * a, 0);
    if (in->gain > 0.0f && hp > 0.0f) StbLiquid(b, l, &g, HplMax(x0, StbX(&g, STB_FILL0 + STB_FILLW * HplMax(hp - in->gain, 0.0f))), xf, gain, 0.84f * a, 0.84f * a, 0);
    if (in->regen > 0.0f && xf > x0) {                                       // healing: a soft light runs to the end of the colour
        const float len = xf - x0 + 24.0f * g.kx, at = fmodf(in->t * 0.55f, 1.0f);
        const unsigned c = vis ? l->heal : HstMix(fill, 0xFFFFFFu, 0.60f);
        StbBand(b, l, &g, x0 - 12.0f * g.kx + len * at, 12.0f * g.kx, x0, xf, c, 0.60f * in->regen * a);
        StbSpot(b, xf, g.yc, 4.0f * ky, 5.0f * ky, HstAdd(l, c, (0.26f + 0.14f * sinf(in->t * 3.5f)) * in->regen * a), 16);
    }
    if (in->fx == STBF_SURGE && in->vis > 0.0f && q > 0.0f) StbFxSurge(b, l, in, &g, x0, xf);
    for (i = 0; i < STB_TICKS; ++i) StbTick(b, &g, i, HplMax(1.0f, HstRound(0.5f * ky)), HplMax(1.0f, HstRound(0.95f * ky)), HstC(l, vis ? l->text : 0xE2E2E6u, 0.80f * a));
    if (in->fx == STBF_MARKS && in->vis > 0.0f && q > 0.0f) StbFxMarks(b, l, in, &g);
    StbLine(b, &p, g.w, HstC(l, line, 0.92f * a));
    k = HstRound(StbX(&g, STB_NECK) - 0.5f * g.w);
    HstRect(b, k, g.yc - g.d, k + g.w, g.yc + g.d, HstC(l, line, 0.92f * a), HstC(l, line, 0.92f * a));
    if (in->fx == STBF_FRAME && in->vis > 0.0f && q > 0.0f) StbFxFrame(b, l, in, &g, &p);
    if (in->fx == STBF_HEAT && in->vis > 0.0f && q > 0.0f) StbFxHeat(b, l, in, &g, &p);
    if (in->dial > 0.0f) {                                                   // the charge dial: from the hand at three o'clock upwards, against the clock: as the game's fan runs (0x50EA60)
        const float cx = HstRound(StbX(&g, STB_DIAL)), r = HstRound(STB_DIALR * ky), h = 0.5f * g.w, da = a * HplSat(in->dial);
        const HstCol lc = HstC(l, line, 0.92f * da), hc = vis ? HstC(l, l->text, da) : lc;   // (Night Mono: the hand is seen on the full dial)
        HstRing(b, cx, g.yc, h, 12.4f * ky, 0.0f, 2.0f * HST_PI, HstC(l, vis ? l->panel1 : 0x121214u, 0.30f * da), HstC(l, vis ? l->panel1 : 0x121214u, 0.30f * da));
        if (q > 0.0f) {
            const float puls = StbFull(in) > 0.0f ? 0.92f + 0.08f * sinf(in->t * 31.415927f) : 0.72f + 0.28f * q;   // (full: the game's five a second)
            const HstCol c = HstC(l, HplMul(dial, puls, 0.0f), 0.88f * da * HplSat(in->vis));
            HstRing(b, cx, g.yc, 0.0f, r - h, (0.5f - 2.0f * q) * HST_PI, 0.5f * HST_PI, c, c);
        }
        HstRing(b, cx, g.yc, 12.4f * ky - 0.5f * w1, 12.4f * ky + 0.5f * w1, 0.0f, 2.0f * HST_PI, HstC(l, faint, 0.40f * da), HstC(l, faint, 0.40f * da));
        HstRing(b, cx, g.yc, r - h, r + h, 0.0f, 2.0f * HST_PI, lc, lc);
        k = g.yc - floorf(0.5f * g.w);
        HstRect(b, cx, k, cx + r, k + g.w, hc, hc);
        HstDisc(b, cx, g.yc, 2.2f * ky, hc, hc);
    }
}
// the place on a W x H screen: the canvas in the 4:3 middle (S = the squeeze), a side piece moved out by shift units; size grows from the
// picture's upper left corner
static void StbPlace(StbIn *in, float W, float H, float S, float shift, float dx, float dy, float size)
{
    const float s = S > 1.001f && S <= 16.0f ? S : 1.0f, sx = W / (512.0f * s), sy = H / 448.0f;
    in->x = 0.5f * W + (STB_X0 + dx - shift - 256.0f) * sx, in->y = (STB_Y0 + dy) * sy;
    in->kx = sx * size, in->ky = sy * size;
}
#endif
