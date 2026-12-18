// v3.80 E2: Red Remains and Infrared Film (staging\v377\PROPOSAL_FILTERS.md P1 / P2): their ps.1.1 shaders, constants
// and a float model of each (pure; screenfx.inc includes it after post_sim.h; test\fxorder_test.c lints and samples it;
// tools\filter_mockup.py is the same maths in numpy for the stills).
// Both are one full-screen pass over t0 = the frame (kFxPsTex 1), proven forms only (tex; dp3, add / add_sat, mul /
// mul_x2, mad, lrp; one constant each; at most 8). Filter Strength: Low / Medium are the shared plain-picture mix
// (preview.inc PvFsMix), High the constants below (k 1), Ultra the same constants built with k 1.35 (PvFsConstsApply).
#ifndef FXLOOK_SIM_H
#define FXLOOK_SIM_H
#include <math.h>  // v3.80 E3: sqrt (the stain's blood spots)

// ---------------------------------------------------------------- Red Remains
// The world turns grey; only reds keep their colour. m = sat(16 (r - g x G - b x B)): r - g - 0.4 b is above 0 only where
// red clearly leads (SH4's reds are dark and dull: a book 0.30 / 0.19 / 0.14 gives 0.055, a brown wall 0.24 / 0.21 / 0.19
// -0.05, skin in shade 0.15 / 0.12 / 0.10 -0.01), x 16 (dp3_x2, then three add_sat doublings). out = sat(2 gain lrp(m b,
// t0, L)): gain a touch above 1 and colder in blue (a grey photograph); b the kept red's saturation (High 1).
// Ultra (v3.80 E3): the same mask, the kept reds' saturation x 1.35 (b: lrp past the picture, away from the grey) and the
// gain's lift x 1.35. (E2's Ultra divided the green / blue weights instead: orange-reds kept their colour and Ultra drew
// CLOSER to the game's picture than High: the user's stills. E3 freed an instruction for b by folding the first doubling
// into the dp3 as _x2.) c0 luma, c1 (1, -G, -B), c2 gain / 2, c3 b / 2.
#define RR_WG 1.0f
#define RR_WB 0.4f
#define RR_GAIN_R 0.525f   // halves: x 2 in the shader (1.05, 1.06, 1.09)
#define RR_GAIN_G 0.530f
#define RR_GAIN_B 0.545f
static const PsTok kPsRedRem[] = { PS_VER, PS_TEX(0),
    I_DP3, D_R(1), S_T(0), S_C(0),                 // r1 = L
    I_DP3, D_R(0) | D_X2, S_T(0), S_C(1),          // r0 = 2 (r - G g - B b)
    I_ADD, D_R(0) | D_SAT, S_R(0), S_R(0),         // x 4 (negatives -> 0)
    I_ADD, D_R(0) | D_SAT, S_R(0), S_R(0),         // x 8
    I_ADD, D_R(0) | D_SAT, S_R(0), S_R(0),         // x 16: the red mask m
    I_MUL, D_R(0) | D_X2, S_R(0), S_C(3),          // m b (v3.80 E3: Ultra's saturation)
    I_LRP, D_R(0), S_R(0), S_T(0), S_R(1),         // colour where red, grey elsewhere
    I_MUL, D_R(0) | D_X2, S_R(0), S_C(2),          // x gain (cold)
    PS_END };
static void FxRrConsts(float k, float c[][4])
{
    int r, i;
    for (r = 0; r < 8; ++r)
        for (i = 0; i < 4; ++i) c[r][i] = 0.0f;
    c[0][0] = 0.299f, c[0][1] = 0.587f, c[0][2] = 0.114f;
    c[1][0] = 1.0f, c[1][1] = -RR_WG, c[1][2] = -RR_WB;  // v3.80 E3: the same mask at every strength (E2: (1, -G / k, -B / k))
    c[2][0] = 0.5f + (RR_GAIN_R - 0.5f) * k, c[2][1] = 0.5f + (RR_GAIN_G - 0.5f) * k, c[2][2] = 0.5f + (RR_GAIN_B - 0.5f) * k;
    c[3][0] = c[3][1] = c[3][2] = 0.5f * k;  // v3.80 E3: b / 2 (High 0.5 = b 1, Ultra 0.675)
}

// ---------------------------------------------------------------- Infrared Film
// An old infrared stock: green and bright turn pale pink-white, skies and water go dark, reds cream, shadows teal. A 3 x 3
// colour matrix plus an offset (least-squares fit to those target colours, rows summing to 1.00 / 0.91 / 0.89, so nothing
// gets brighter than the game's white). The matrix goes in halves (constants stay in -1 .. 1), the last add_sat doubles.
// Ultra: the matrix x 1.35 away from identity and the offset x 1.35 (clamped to -1 .. 1). c0..c2 rows / 2, c3..c5 the
// channel masks, c6 offset / 2.
static const float kIrM[3][4] = {  // out channel: r, g, b weights, offset
    { 0.781f, 1.498f, -1.282f, 0.004f },
    { 0.680f, 1.104f, -0.869f, 0.029f },
    { 0.453f, 1.177f, -0.739f, 0.034f } };
static const PsTok kPsIrFilm[] = { PS_VER, PS_TEX(0),
    I_DP3, D_R(1), S_T(0), S_C(0),                 // red row
    I_MUL, D_R(0), S_R(1), S_C(3),                 // into red
    I_DP3, D_R(1), S_T(0), S_C(1),                 // green row
    I_MAD, D_R(0), S_R(1), S_C(4), S_R(0),         // into green
    I_DP3, D_R(1), S_T(0), S_C(2),                 // blue row
    I_MAD, D_R(0), S_R(1), S_C(5), S_R(0),         // into blue
    I_ADD, D_R(0), S_R(0), S_C(6),                 // + offset (teal shadows)
    I_ADD, D_R(0) | D_SAT, S_R(0), S_R(0),         // x 2
    PS_END };
static float FxIrClamp(float x) { return x < -1.0f ? -1.0f : x > 1.0f ? 1.0f : x; }
static void FxIrConsts(float k, float c[][4])
{
    int r, i;
    for (r = 0; r < 8; ++r)
        for (i = 0; i < 4; ++i) c[r][i] = 0.0f;
    for (r = 0; r < 3; ++r) {
        for (i = 0; i < 3; ++i) {
            const float id = r == i ? 1.0f : 0.0f;
            c[r][i] = FxIrClamp((id + (kIrM[r][i] - id) * k) * 0.5f);
        }
        c[3 + r][r] = 1.0f;
        c[6][r] = FxIrClamp(kIrM[r][3] * k * 0.5f);
    }
}

// ---------------------------------------------------------------- v3.80 E3: Otherworld Rust (PROPOSAL_FILTERS P3)
// A stained pane: rust and dried blood gather where the picture is dark and toward its edges; the lit centre stays clean.
// t0 = the frame, t1 = the stain (FxRuTexel, 256 x 256, WRAP, tiled over the screen in screen space: RU_TILES tiles down
// the height, square texels), t2 = the vignette texture (FXX_VIG: 0.5 in the middle, 0 in the corners).
// The stain texel holds C = d x hue / 2 (d the stain's density 0..1, hue.r = 1: C.r = d / 2 exactly), so one dp3 finds d.
// w = sat(a (1 - L) - v) (a dark-weighted, edge-weighted reach); out = sat(t0 + w x 2 c3 x (C - d t0)): at full reach a
// stained texel replaces the picture by the stain's own colour (rust brown, blood red), a clean texel (d 0) leaves it.
// High: a 1, c3 0.5. Ultra: a x 1.35 (further into the mid tones), c3 x 1.35 (the stain's contrast: darker, redder).
// c0 -a luma / 2, c1 a / 2 (doubled by add_x2), c2 (1, 0, 0), c3 the stain's gain / 2.
#define RU_TILES 2.0f    // stain tiles down the screen's height
#define RU_REACH 1.0f    // a: the darkness reach at High
#define RU_GAIN  0.35f   // c3 at High (x 2 in the shader: 70 % of the way to the stain's own colour at full reach)
static const PsTok kPsRust[] = { PS_VER, PS_TEX(0), PS_TEX(1), PS_TEX(2),
    I_DP3, D_R(1), S_T(0), S_C(0),                 // r1 = -a L / 2
    I_ADD, D_R(1) | D_X2, S_R(1), S_C(1),          // r1 = a (1 - L)
    I_SUB, D_R(1) | D_SAT, S_R(1), S_T(2),         // w = sat(a (1 - L) - v): the edges weigh more
    I_DP3, D_R(0), S_T(1), S_C(2),                 // r0 = d / 2
    I_MUL, D_R(0) | D_X2, S_R(0), S_T(0),          // r0 = d t0
    I_SUB, D_R(0), S_T(1), S_R(0),                 // r0 = C - d t0
    I_MUL, D_R(0) | D_X2, S_R(0), S_C(3),          // x the stain's gain
    I_MAD, D_R(0) | D_SAT, S_R(0), S_R(1), S_T(0), // t0 + w (...)
    PS_END };
static float FxLkClamp(float x) { return x < -1.0f ? -1.0f : x > 1.0f ? 1.0f : x; }
static void FxRuConsts(float k, float c[][4])
{
    const float a = RU_REACH * k, g = FxLkClamp(RU_GAIN * k);
    int r, i;
    for (r = 0; r < 8; ++r)
        for (i = 0; i < 4; ++i) c[r][i] = 0.0f;
    c[0][0] = -0.5f * a * 0.299f, c[0][1] = -0.5f * a * 0.587f, c[0][2] = -0.5f * a * 0.114f;
    c[1][0] = c[1][1] = c[1][2] = FxLkClamp(0.5f * a);
    c[2][0] = 1.0f;
    c[3][0] = g, c[3][1] = g * 0.97f, c[3][2] = g * 0.94f;  // a touch warmer than the stain's own hue
}

// The stain: seeded, tileable (every noise is periodic in 256), made once on the CPU (no art file). Rust blotches (fbm),
// streaks running down, a few round dried-blood spots. Pure integer hash + float maths (tools\filter_mockup.py repeats it).
static unsigned int FlHash(unsigned int a)
{
    a ^= a >> 16;
    a *= 0x7FEB352Du;
    a ^= a >> 15;
    a *= 0x846CA68Bu;
    a ^= a >> 16;
    return a;
}
static float FlRnd(unsigned int a) { return (float)(FlHash(a) & 0xFFFFFFu) / 16777216.0f; }
static float FlSmooth(float e0, float e1, float x)
{
    float t = (x - e0) / (e1 - e0);
    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    return t * t * (3.0f - 2.0f * t);
}
// value noise on a px x py cell grid over the 256 x 256 tile (wraps at the tile's edge); u, v in 0..1
static float FlPNoise(float u, float v, int px, int py, unsigned int seed)
{
    const float x = u * (float)px, y = v * (float)py;
    const int ix = (int)x, iy = (int)y;
    const float fx = x - (float)ix, fy = y - (float)iy;
    const float sx = fx * fx * (3.0f - 2.0f * fx), sy = fy * fy * (3.0f - 2.0f * fy);
    const unsigned int x0 = (unsigned int)(ix % px) * 73856093u, x1 = (unsigned int)((ix + 1) % px) * 73856093u;
    const unsigned int y0 = (unsigned int)(iy % py) * 19349663u, y1 = (unsigned int)((iy + 1) % py) * 19349663u;
    const float a = FlRnd(seed ^ x0 ^ y0), b = FlRnd(seed ^ x1 ^ y0), c = FlRnd(seed ^ x0 ^ y1), d = FlRnd(seed ^ x1 ^ y1);
    const float top = a + (b - a) * sx, bot = c + (d - c) * sx;
    return top + (bot - top) * sy;
}
static unsigned int FlByte(float f) { return (unsigned int)((f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f) * 255.0f + 0.5f); }
#define RU_SPOTS 7
static void FxRuStain(int x, int y, float *dens, float hue[3])
{
    const float u = ((float)x + 0.5f) / 256.0f, v = ((float)y + 0.5f) / 256.0f;
    const float n = 0.50f * FlPNoise(u, v, 4, 4, 0x52A1u) + 0.30f * FlPNoise(u, v, 8, 8, 0x52A2u) +
                    0.20f * FlPNoise(u, v, 16, 16, 0x52A3u);
    const float pit = FlPNoise(u, v, 64, 64, 0x52A4u), tone = FlPNoise(u, v, 8, 8, 0x52A5u);
    const float blotch = FlSmooth(0.56f, 0.80f, n) * (0.70f + 0.30f * pit);
    // streaks: narrow vertical bands (48 across, 3 down), each fading in from a blotch above and thinning out below
    const float band = FlSmooth(0.64f, 0.86f, FlPNoise(u, v, 48, 3, 0x52A6u));
    const float run = FlSmooth(0.35f, 0.70f, FlPNoise(u, v, 4, 8, 0x52A7u));
    const float streak = band * run * (0.75f + 0.25f * pit);
    float spot = 0.0f, d, sh;
    int s;
    for (s = 0; s < RU_SPOTS; ++s) {  // dried blood: round, a ragged rim (the distance wraps with the tile)
        const float cx = FlRnd(0x5B00u + (unsigned int)s * 3u), cy = FlRnd(0x5B01u + (unsigned int)s * 3u);
        const float r = 0.012f + 0.022f * FlRnd(0x5B02u + (unsigned int)s * 3u);
        float dx = u - cx, dy = v - cy, dd;
        dx -= (float)(int)(dx + (dx < 0.0f ? -0.5f : 0.5f));
        dy -= (float)(int)(dy + (dy < 0.0f ? -0.5f : 0.5f));
        dd = (float)sqrt(dx * dx + dy * dy) * (0.85f + 0.30f * pit);
        if (1.0f - FlSmooth(0.55f * r, r, dd) > spot) spot = 1.0f - FlSmooth(0.55f * r, r, dd);
    }
    d = 0.85f * blotch;
    if (0.55f * streak > d) d = 0.55f * streak;
    if (0.90f * spot > d) d = 0.90f * spot;
    sh = d > 0.0f ? 0.90f * spot / d : 0.0f;  // the blood's share of this texel
    sh = sh > 1.0f ? 1.0f : sh;
    *dens = d;
    hue[0] = 1.0f;
    hue[1] = (0.36f + 0.20f * tone) * (1.0f - sh) + 0.10f * sh;  // rust orange-brown .. dark brown; blood red
    hue[2] = (0.14f + 0.10f * tone) * (1.0f - sh) + 0.08f * sh;
}
static unsigned long FxRuTexel(int x, int y)  // A8R8G8B8: C = d x hue / 2
{
    float d, h[3];
    FxRuStain(x, y, &d, h);
    return 0xFF000000ul | (unsigned long)FlByte(0.5f * d * h[0]) << 16 | (unsigned long)FlByte(0.5f * d * h[1]) << 8 |
           (unsigned long)FlByte(0.5f * d * h[2]);
}

// ---------------------------------------------------------------- v3.80 E3: Memo Sketch (PROPOSAL_FILTERS P4)
// Ink on old paper. Spirit Vision's three edge passes (FXT_GVLIFT / GVEDGE / GVGRADE, its own constants; the grade's line
// colour white, so the result is the line mask M) on the frame, then one compose pass: t0 = a copy of M, t1 = the plain
// frame (preview.inc's plain copy, taken before the first pass), t2 = the paper (FxMsTexel, 256 x 256, WRAP, MS_TILES
// tiles down the height). s = 1 - D + D L (D the wash's depth: darks become a grey-brown wash, highlights the bare paper);
// out = paper x s x (1 - M ink). The paper is a mid beige (at most MS_PAPER_MAX), so nothing is brighter than about 65 %.
// High: fully sketched; Low / Medium: the plain picture laid back (colour shows through, preview.inc PvFsMix); Ultra: the
// ink and the wash's depth x 1.35. c0 D luma, c1 1 - D, c2 ink (how much a line darkens, per channel: brown ink).
#define MS_TILES 2.0f
#define MS_WASH  0.50f   // D at High
#define MS_INK_R 0.72f   // a full line keeps 28 / 20 / 16 % of the paper: a dark brown ink
#define MS_INK_G 0.80f
#define MS_INK_B 0.84f
#define MS_PAPER_MAX 0.66f
static const PsTok kPsSketch[] = { PS_VER, PS_TEX(0), PS_TEX(1), PS_TEX(2),
    I_DP3, D_R(1), S_T(1), S_C(0),                 // r1 = D L
    I_ADD, D_R(1), S_R(1), S_C(1),                 // s = 1 - D + D L
    I_MUL, D_R(1), S_R(1), S_T(2),                 // paper x s
    I_MUL, D_R(0), S_T(0), S_C(2),                 // M x ink
    I_MUL, D_R(0), S_R(0), S_R(1),                 // paper s M ink
    I_SUB, D_R(0) | D_SAT, S_R(1), S_R(0),         // paper s (1 - M ink)
    PS_END };
static void FxMsConsts(float k, float c[][4])
{
    const float D = FxLkClamp(MS_WASH * k);
    int r, i;
    for (r = 0; r < 8; ++r)
        for (i = 0; i < 4; ++i) c[r][i] = 0.0f;
    c[0][0] = D * 0.299f, c[0][1] = D * 0.587f, c[0][2] = D * 0.114f;
    c[1][0] = c[1][1] = c[1][2] = 1.0f - D;
    c[2][0] = FxLkClamp(MS_INK_R * k), c[2][1] = FxLkClamp(MS_INK_G * k), c[2][2] = FxLkClamp(MS_INK_B * k);
}
// The paper: aged beige, faint fibres (thin, mostly level strokes), a few soft foxing blotches, a fine grain. Tileable.
static void FxMsPaper(int x, int y, float p[3])
{
    const float u = ((float)x + 0.5f) / 256.0f, v = ((float)y + 0.5f) / 256.0f;
    const float blot = FlSmooth(0.55f, 0.85f, 0.6f * FlPNoise(u, v, 4, 4, 0x3A01u) + 0.4f * FlPNoise(u, v, 8, 8, 0x3A02u));
    const float fib = FlSmooth(0.70f, 0.95f, FlPNoise(u, v, 16, 96, 0x3A03u)) * FlSmooth(0.4f, 0.8f, FlPNoise(u, v, 8, 8, 0x3A04u));
    const float grain = FlRnd((unsigned int)(y * 4099 + x * 7 + 0x3A05));
    const float g = 1.0f - 0.05f * blot - 0.06f * fib + 0.03f * (grain - 0.5f);
    p[0] = MS_PAPER_MAX * 0.985f * g;
    p[1] = MS_PAPER_MAX * 0.90f * g * (1.0f - 0.05f * blot);  // foxing yellows a little
    p[2] = MS_PAPER_MAX * 0.74f * g * (1.0f - 0.10f * blot);
}
static unsigned long FxMsTexel(int x, int y)
{
    float p[3];
    FxMsPaper(x, y, p);
    return 0xFF000000ul | (unsigned long)FlByte(p[0]) << 16 | (unsigned long)FlByte(p[1]) << 8 | (unsigned long)FlByte(p[2]);
}

// ---------------------------------------------------------------- float models (the shaders' maths, for tests)
static float FxSat1(float x) { return x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x; }
static void FxRrPixel(const float in[3], float k, float out[3])
{
    float c[8][4], L, m;
    int i;
    FxRrConsts(k, c);
    L = in[0] * c[0][0] + in[1] * c[0][1] + in[2] * c[0][2];
    m = in[0] * c[1][0] + in[1] * c[1][1] + in[2] * c[1][2];
    for (i = 0; i < 4; ++i) m = FxSat1(m + m);
    m *= 2.0f * c[3][0];  // v3.80 E3: the kept reds' saturation
    for (i = 0; i < 3; ++i) out[i] = FxSat1(2.0f * (m * in[i] + (1.0f - m) * L) * c[2][i]);
}
static void FxIrPixel(const float in[3], float k, float out[3])
{
    float c[8][4];
    int i;
    FxIrConsts(k, c);
    for (i = 0; i < 3; ++i) {
        const float d = in[0] * c[i][0] + in[1] * c[i][1] + in[2] * c[i][2];
        out[i] = FxSat1(2.0f * (d + c[6][i]));
    }
}

// v3.80 E3: Rust: in = the picture, C = the stain texel (0..1 per channel), v = the vignette texel (0.5 middle .. 0 corner)
static void FxRuPixel(const float in[3], const float C[3], float v, float k, float out[3])
{
    float c[8][4], w, d;
    int i;
    FxRuConsts(k, c);
    w = 2.0f * (in[0] * c[0][0] + in[1] * c[0][1] + in[2] * c[0][2] + c[1][0]);
    w = FxSat1(w - v);
    d = C[0] * c[2][0] + C[1] * c[2][1] + C[2] * c[2][2];
    for (i = 0; i < 3; ++i) out[i] = FxSat1(in[i] + 2.0f * (C[i] - 2.0f * d * in[i]) * c[3][i] * w);
}
// v3.80 E3: Memo Sketch's compose: M = the line mask (0..1), sc = the plain picture, pp = the paper texel
static void FxMsPixel(float M, const float sc[3], const float pp[3], float k, float out[3])
{
    float c[8][4], s;
    int i;
    FxMsConsts(k, c);
    s = sc[0] * c[0][0] + sc[1] * c[0][1] + sc[2] * c[0][2] + c[1][0];
    for (i = 0; i < 3; ++i) out[i] = FxSat1(pp[i] * s - M * c[2][i] * pp[i] * s);
}

#endif
