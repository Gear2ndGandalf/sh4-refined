// foglit_sim.h - v3.84 GRID: the game's light grid under Refined's fog (pure; test\foglit_sim_test.c).
// The light grid 0x433F00 (called at 0x4EFBDC, AFTER the fog's hook 0x4EFBCA): 17 x 12 screen points (cells 0xFCA130, records
// *0x6122F0, 0x30 bytes each, index = column x 12 + row) each sum the lamps along their view ray into two byte colours
// (0x433910: rgb1 = the 1200-range sum, rgb0 = the 4000-range sum), which 0x433C70 adds over the screen as 16 strips, unfogged.
// Part 1 (always, wherever the fog draws): both byte colours x FogGridDim (1 - the fog's top alpha x k): no lamp glow through
// thick fog. Part 2 (Scatter Low / High): the fog's slices become 17 x 12 vertex-coloured grids whose colour = the fog colour +
// k x the cell's lamp light (last frame's bytes, copied by the hook before they are dimmed): the fog itself glows round lamps.
// The cell's light DEPTH is not known (the grid sums lamps along the whole ray, with no depth stored): every slice gets the same
// lamp term, so the fog in front of a lamp is lit as much as the fog behind it (each slice weighted by its own alpha).
#ifndef FOGLIT_SIM_H
#define FOGLIT_SIM_H
#include "fog_sim.h"

// ---------------------------------------------------------------- the tuning table (the user tunes from live screenshots)
#define FOG_GRID_K_NEAR 1.0f      // the grid's near sum (rgb1) x (1 - aTop x this): 1 = Thick (0.96) leaves 4 % of the glow
#define FOG_GRID_K_FAR 1.0f       // the grid's far sum (rgb0) likewise
static const float kFogLitK[FOGS_N] = { 0.0f, 0.35f, 0.85f };            // Scatter Off / Low / High: the lamp term's strength
static const float kFogLitSpecK[FOGX_N] = { 1.0f, 0.6f, 0.0f, 0.0f, 0.5f };  // none, NV / Mono 0.6, Thermal 0, Spirit 0, IR 0.5
#define FOG_LIT_W_NEAR 1.0f       // the cell's light = near bytes x this + far bytes x FOG_LIT_W_FAR (then clamped to 1)
#define FOG_LIT_W_FAR 0.6f
#define FOG_LIT_GAIN 1.6f         // the light (0..1 of the grid's bytes, which stop at 230) x this before the screen add
#define FOG_LIT_AGE_MAX 2u        // the copied bytes are used up to this many frames old (else no lamp term: flat fog)
// v3.84.1 CORE (PLAN_3841 Revision 1 F6): the lamp term's cap per Scatter level (Off 0: no light shows through) and per filter
// (lit = fog + (white - fog) x min(lamp x k x gain, cap)): lit fog never passes 0.85 of the way to white at High, 0.6 at Low;
// Night Vision / Mono at most 0.5 (the phosphor gain comes later), Infrared 0.5, Thermal / Spirit 0 (their k is 0 already)
static const float kFogLitCap[FOGS_N] = { 0.0f, 0.60f, 0.85f };
static const float kFogLitSpecCap[FOGX_N] = { 1.0f, 0.50f, 0.0f, 0.0f, 0.50f };

// the grid's geometry (0x433220 and 0x433C70): canvas 512 x 448, column i at x = 32 i, row j at y = 224 - 266.67 +
// (j +- 0.25) x 48.48 (odd columns -0.25, even +0.25): the rows reach about 43 px past the top and the bottom
#define FOG_GRID_COLS 17
#define FOG_GRID_ROWS 12
#define FOG_GRID_N (FOG_GRID_COLS * FOG_GRID_ROWS)
#define FOG_GRID_REC 0x30         // EffectLightGridVtx: acc1 (0x00), acc0 (0x10), rgb1[4] (0x20), rgb0[4] (0x24)
#define FOG_GRID_RGB1 0x20
#define FOG_GRID_RGB0 0x24
#define FOG_GRID_STOCK_PTR 0x006A7D90u  // the word at 0x6122F0 in the stock exe

typedef struct {
    unsigned char near_[FOG_GRID_N][3];   // rgb1 (the 1200-range sum), r g b
    unsigned char far_[FOG_GRID_N][3];    // rgb0 (the 4000-range sum)
} FogGridCopyT;

// the records' base read from 0x6122F0. v3.84 FIX1 (F6, AUDIT1 L6): only the stock base 0x6A7D90 (a static block in .data):
// the exe's four references to 0x6122F0 (0x433391, 0x43381B, 0x433917, 0x433CC2) only READ it (mov eax / edi / esi, [6122F0]),
// so the word never changes in a stock game; any other value means another mod moved it, and nothing is written there
static int FogGridPtrOk(unsigned long p)
{
    return p == FOG_GRID_STOCK_PTR;
}

// ---------------------------------------------------------------- part 1: the grid dimmed by the fog
// aTop: the fog's stacked alpha beyond its last slice this frame (eased, x the filter's k); near: 1 = rgb1, 0 = rgb0
static float FogGridDim(float aTop, int near_)
{
    const float k = near_ ? FOG_GRID_K_NEAR : FOG_GRID_K_FAR;
    float m;
    if (!(aTop > 0.0f)) return 1.0f;
    m = 1.0f - aTop * k;
    return m < 0.0f ? 0.0f : m > 1.0f ? 1.0f : m;
}
// v3.84.1 CORE (Revision 1 F6): the grid's two sums dimmed by the fog AT DEPTH: the near sum (rgb1, the 1200-range lamps round
// her) x (1 - a(pw)) = 1 - veil, the far sum (rgb0) x (1 - a(pw + B + 2 L)). lampNear / lampFar: Infrared Vision's black lamp
// plan at the same two depths (0: none); the larger alpha counts. c NULL or off and no lamp: 1, the game's grid
static void FogGridFactors(const FogCurveT *c, float lampNear, float lampFar, float *mNear, float *mFar)
{
    float aN = 0.0f, aF = 0.0f;
    if (c && c->on) {
        aN = FogCurveAt(c, c->pw + c->wOff);
        aF = FogCurveAt(c, c->pw + c->wOff + c->B + 2.0f * c->L);
    }
    if (lampNear > aN) aN = lampNear;
    if (lampFar > aF) aF = lampFar;
    *mNear = FogGridDim(aN, 1), *mFar = FogGridDim(aF, 0);
}
static unsigned char FogGridScaleByte(unsigned char b, float m)
{
    float v;
    if (m >= 1.0f) return b;  // (exactly the game's byte)
    if (!(m > 0.0f)) return 0;
    v = (float)b * m + 0.5f;
    return (unsigned char)(v > 255.0f ? 255.0f : v);
}

// ---------------------------------------------------------------- part 2: the lamp light at one vertex of the fog's grid
// vertex (c, r): c 0..16 across the screen (x = c / 16 of the width = the grid's column c), r 0..11 down (y = r / 11 of the
// height); the light is the grid's column c, interpolated between its two rows round that height (clamped at the ends)
static float FogGridRowAt(int c, int r)
{
    const float y = (float)r * (448.0f / (float)(FOG_GRID_ROWS - 1));
    const float off = (c & 1) ? -0.25f : 0.25f;
    float jf = (y - 224.0f + 266.66667f) / 48.484848f - off;
    if (jf < 0.0f) jf = 0.0f;
    if (jf > (float)(FOG_GRID_ROWS - 1)) jf = (float)(FOG_GRID_ROWS - 1);
    return jf;
}
static void FogLitSample(const FogGridCopyT *g, int c, int r, float out[3])
{
    int ch, j0, j1;
    float jf, t;
    if (c < 0) c = 0;
    if (c >= FOG_GRID_COLS) c = FOG_GRID_COLS - 1;
    jf = FogGridRowAt(c, r);
    j0 = (int)jf, j1 = j0 + 1 < FOG_GRID_ROWS ? j0 + 1 : j0, t = jf - (float)j0;
    for (ch = 0; ch < 3; ++ch) {
        const int a = c * FOG_GRID_ROWS + j0, b = c * FOG_GRID_ROWS + j1;
        const float n0 = (float)g->near_[a][ch], n1 = (float)g->near_[b][ch];
        const float f0 = (float)g->far_[a][ch], f1 = (float)g->far_[b][ch];
        float v = (FOG_LIT_W_NEAR * (n0 + (n1 - n0) * t) + FOG_LIT_W_FAR * (f0 + (f1 - f0) * t)) / 255.0f;
        out[ch] = v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
    }
}

// the lamp term's strength for Scatter scat under filter spec (0: flat fog); FogDebug gives 0 (plain hues)
static float FogLitK(int scat, int spec, int dbg)
{
    if (dbg || scat <= FOGS_OFF || scat >= FOGS_N) return 0.0f;
    return kFogLitK[scat] * (spec >= 0 && spec < FOGX_N ? kFogLitSpecK[spec] : 1.0f);
}
// the vertex colour: base (the fog's 0xRRGGBB) + the lamp light L (0..1 a channel) as a SCREEN add, out = base + (1 - base) x
// k x gain x L (a white fog cannot get brighter, a black fog glows; never clips). Night Vision / Mono: the light's luma in the
// fog's own colour (its hue, at full brightness: the phosphor grade tints it later). k 0 (Off, Thermal, Spirit, FogDebug):
// base exactly
static unsigned FogLitColour(unsigned base, const float L[3], int scat, int spec, int dbg)
{
    const float k = FogLitK(scat, spec, dbg) * FOG_LIT_GAIN;
    const float capS = scat > FOGS_OFF && scat < FOGS_N ? kFogLitCap[scat] : 0.0f;
    const float capX = spec >= 0 && spec < FOGX_N ? kFogLitSpecCap[spec] : 1.0f;
    const float cap = capS < capX ? capS : capX;  // v3.84.1 CORE (F6)
    float t[3], hue[3], mx;
    unsigned out = 0;
    int ch;
    if (!(k > 0.0f) || !(cap > 0.0f)) return base & 0xFFFFFFu;
    for (ch = 0; ch < 3; ++ch) hue[ch] = (float)(base >> (16 - 8 * ch) & 255u);
    if (spec == FOGX_NV) {
        const float y = 0.299f * L[0] + 0.587f * L[1] + 0.114f * L[2];
        mx = hue[0] > hue[1] ? hue[0] : hue[1];
        if (hue[2] > mx) mx = hue[2];
        for (ch = 0; ch < 3; ++ch) t[ch] = y * (mx > 0.0f ? hue[ch] / mx : 1.0f);
    } else {
        for (ch = 0; ch < 3; ++ch) t[ch] = L[ch];
    }
    for (ch = 0; ch < 3; ++ch) {
        float s = k * t[ch], v;
        if (s > cap) s = cap;  // v3.84.1 CORE (F6: was 1)
        if (s < 0.0f) s = 0.0f;
        v = hue[ch] + (255.0f - hue[ch]) * s + 0.5f;
        if (v > 255.0f) v = 255.0f;
        out |= (unsigned)v << (16 - 8 * ch);
    }
    return out;
}
// the copy is fresh enough (stamp = the frame the hook copied it, now = this frame; unsigned wrap safe)
static int FogLitFresh(int have, unsigned stamp, unsigned now)
{
    return have && now - stamp <= FOG_LIT_AGE_MAX;
}
// v3.84 FIX1 (F4): why Scatter's lamp term is not drawn this frame (0 = drawn): 1 the debug view, 2 no lamp term (this filter,
// or Scatter Off: k 0), 3 the light grid not hooked, 4 the copied cells too old, 6 no fog slices. Complex Fog's strips are lit
// too since FIX1 (fog.inc FogCplxLitGrid: the strip on the grid's 17 x 12 vertices), so the old reason 5 ("Complex Fog's strips
// stay flat") is never given
#define FOG_LITW_N 7
static int FogLitWhy(int dbg, float k, int gridOk, int fresh, int slices)
{
    return dbg ? 1 : !(k > 0.0f) ? 2 : !gridOk ? 3 : !fresh ? 4 : slices <= 0 ? 6 : 0;
}
// v3.84 FIX1 (F8): the light grid's dimming is armed for ONE call of 0x433F00, in the pass of 0x4EFBC0 whose fog drew (0x4EFBCA,
// FogFrame) before it (0x4EFBDC; 0x433F00's only caller). FogArmVisit at every entry of the 0x4EFBCA hook (before the fog, even
// when the fog does not run); FogArmSet when the fog drew (not in FogDebug); FogArmTake in the grid's hook: 1 once, then disarmed.
// The frame stamp (g_fxFrame) must match too, so a pass whose 0x4EFBDC was skipped never dims a later frame's grid
typedef struct { long frame; } FogGridArmT;  // -1: not armed
static void FogArmVisit(FogGridArmT *a) { a->frame = -1; }
static void FogArmSet(FogGridArmT *a, long now) { a->frame = now; }
static int FogArmTake(FogGridArmT *a, long now)
{
    const int on = a->frame != -1 && a->frame == now;
    a->frame = -1;
    return on;
}
#endif
