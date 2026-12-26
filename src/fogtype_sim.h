// fogtype_sim.h - v3.89 FB: the kinds of fog (Fog = Mist .. Black Fog). Pure: no game, no device, no globals. A type is one line of
// kFty below: its colours, its noise, its movement, its layer, its lamps, its wisps and flecks. HOW MUCH it hides is not a type's
// business: that is Fog Density alone (fog_sim.h FogCurveMakeW: 95 % at 25 / 10 / 4.5 / 1.5 m behind her). FogLookType turns a line into
// fog_sim.h's FogLookT, which FogFrame draws and the previews show. Fog = Custom is the fog of the old rows (FogLookCustom).
// The noise is fixed in the world (FogTyTexMake): the camera moves through the banks, the banks do not move with the camera.
#ifndef FOGTYPE_SIM_H
#define FOGTYPE_SIM_H
#include "fog_sim.h"

enum { FTY_OFF, FTY_MIST, FTY_LOW, FTY_ROLL, FTY_SMOG, FTY_ASH, FTY_RUST, FTY_BLACK, FTY_CUSTOM, FTY_N };  // the Fog row ([ScreenEffects] FogType)
static const char *const kFtyName[FTY_N] = { "Off", "Mist", "Low Mist", "Rolling Fog", "Smog", "Ash", "Rust Haze", "Black Fog", "Custom" };
#define FTY_DEF FTY_OFF
static int FogTyOn(int type) { return type > FTY_OFF && type < FTY_CUSTOM; }  // one of the seven (not Off, not Custom)
// Fog Colour's first value (its own key FogTint, so that Custom keeps the colour of the old key); FTT_* - 1 = FOGC_*
enum { FTT_TYPE, FTT_WORLD, FTT_N = FOGC_N + 1 };
static const char *const kFttName[FTT_N] = { "By Type", "World", "Grey", "White", "Black", "Brown", "Green", "Blue", "Red" };

// ---------------------------------------------------------------- THE TABLE
typedef struct {
    unsigned nearRgb, farRgb;        // the colour just behind her and far away (0xFFFFFFFF: the world's own tint)
    float lo, e0, e1, tile;          // the noise: its alpha in a gap, the noise value of a gap / of a bank, the size of one tile (world units); lo 1: even
    float shade; int inv;            // the light on it: a gap's brightness against a bank's (inv: the banks are the dark part)
    float wind[2];                   // it drifts by this many units a second (along the world, up)
    float up;                        // it is this much thicker overhead (1: as thick as beside her)
    float litK, litCap, lampP;       // Scatter: how much lamp light, at most; a lamp's own glow x what the fog leaves of it ^ lampP
    int wisps; float wspA, wspR, wspTone;  // wisps near the camera: WSP_*, their alpha, size, brightness x
    int fleckN; float fleckR, fleckVy; unsigned fleckRgb; float fleckA;  // flakes (falling: Vy < 0) / embers: how many, half size, units a second up, colour, alpha
    float pulse;                     // breath: its depth swells by up to twice this
    unsigned nv, spirit;             // its colour under Night Vision / Night Mono and Spirit Vision
} FogTyT;
#define FTY_WORLD 0xFFFFFFFFu
static const FogTyT kFty[FTY_N] = {
    { 0 },
    /* Mist        */ { FTY_WORLD, FTY_WORLD, 1.00f, 0.00f, 1.00f, 3600.0f, 1.00f, 0, { 0, 0 }, 1.0f, 0.50f, 0.35f, 2.0f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.0f, 0x808080, 0xD0D8E0 },
    /* Low Mist    */ { 0x757B79, 0x757B79, 1.00f, 0.00f, 1.00f, 3400.0f, 1.00f, 0, { 26, 0 }, 1.0f, 0.45f, 0.30f, 2.0f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.0f, 0x808080, 0xD0D8E0 },
    /* Rolling Fog */ { 0x858B8E, 0x767C80, 0.10f, 0.24f, 0.68f, 5000.0f, 0.62f, 0, { 85, 6 }, 1.0f, 0.55f, 0.40f, 2.0f, 2, 1.20f, 1.30f, 1.12f, 0, 0, 0, 0, 0, 0.0f, 0x8C8C8C, 0xD8E0E8 },
    /* Smog        */ { 0x6A5A28, 0x4C3F1C, 0.60f, 0.10f, 0.90f, 5200.0f, 0.84f, 0, { 8, 0 }, 1.25f, 1.10f, 0.62f, 1.4f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.0f, 0x707070, 0xC8D0D0 },
    /* Ash         */ { 0x4E4A46, 0x2E2B29, 0.20f, 0.25f, 0.78f, 4000.0f, 0.50f, 1, { 14, 22 }, 1.35f, 0.25f, 0.22f, 2.4f, 1, 1.50f, 1.20f, 0.80f, 150, 6.6f, -20.0f, 0x141210, 0.95f, 0.0f, 0x606060, 0xB8C0C8 },
    /* Rust Haze   */ { 0x74301A, 0x1E0906, 0.18f, 0.25f, 0.78f, 3800.0f, 0.46f, 0, { 10, 12 }, 1.0f, 0.30f, 0.25f, 2.4f, 1, 1.50f, 1.20f, 0.75f, 110, 3.0f, 34.0f, 0xE07038, 0.90f, 0.06f, 0x505050, 0xB0A0A0 },
    /* Black Fog   */ { 0x060607, 0x030303, 0.35f, 0.20f, 0.80f, 4200.0f, 1.00f, 0, { 12, -6 }, 1.0f, 0.00f, 0.00f, 5.0f, 2, 1.60f, 1.20f, 1.00f, 0, 0, 0, 0, 0, 0.0f, 0x121212, 0x2C333F },
    { 0 },
};
// by Fog Density (FOGW_*): a denser fog closes its gaps (the noise's floor rises by this share) and its near colour goes to the far one
static const float kFtyClose[FOGW_N] = { 0.0f, 0.10f, 0.50f, 0.88f };
static const float kFtyDeep[FOGW_N] = { 0.0f, 0.0f, 0.20f, 0.42f };
// the optical depth x this, so that 95 % is hidden at Density's distance ON AVERAGE over banks and gaps (test\fogtype_sim_test.c measures
// it); Low Mist: the clear air above its layer
static const float kFtyThin[FTY_N][FOGW_N] = {
    { 1, 1, 1, 1 }, { 1, 1, 1, 1 }, { 0.50f, 0.40f, 0.35f, 0.30f }, { 1.15f, 1.18f, 1.0f, 1.0f }, { 1, 1, 1, 1 },
    { 1, 1, 1, 1 }, { 1.04f, 1.05f, 1.0f, 1.0f }, { 1, 1, 1, 1 }, { 1, 1, 1, 1 } };
// v3.90 FOG: Low Mist: the most the clear air above its layer hides (fog_sim.h FogMistPlan: 8, 12, 16, 20 slices of 2 / 255), and where no
// layer can be drawn (a cut-scene, no usable floor): an even light mist (27 slices)
static const float kFtyHaze[FOGW_N] = { 0.060f, 0.089f, 0.117f, 0.144f };
// the layer on her floor (fog_sim.h FogFloorT: hidden at her feet, hidden from reach metres on, reach, its height, in full up to lo)
static const FogFloorT kFtyLow[FOGW_N] = {
    { 0.25f, 0.965f, 24.0f, 110.0f, 27.0f }, { 0.30f, 0.965f, 9.6f, 155.0f, 22.0f }, { 0.36f, 0.965f, 4.3f, 240.0f, 28.0f }, { 0.42f, 0.965f, 1.45f, 300.0f, 60.0f } };  // v3.90 FOG: a softer top
// v3.90 FOG (the user: "More at High and Ultra"): Ash's own by Fog Density, Low and Medium as they were: that many flakes more in a small box round
// her (FTY_ASH_BOX: about twice as many there), the largest a flake gets on the screen (half size in screen heights; it differs from flake
// to flake), and how dark and clear they are against the dense smoke (0: as at Low)
static const int kFtyAshNear[FOGW_N] = { 0, 0, 32, 44 };
static const float kFtyAshMaxR[FOGW_N] = { 0.0f, 0.0f, 0.0135f, 0.0145f }, kFtyAshInk[FOGW_N] = { 0.0f, 0.0f, 0.7f, 1.0f };
static const FogFloorT kFtyPool[2] = { { 0.0f, 0.22f, 8.0f, 300.0f, 40.0f }, { 0.0f, 0.28f, 5.0f, 240.0f, 40.0f } };  // Rolling Fog, Rust Haze: a little thicker low down
#define FTY_FLAT_Y 0.82f             // slices past this share of the top are even: a gap in the banks closes softly before the closing slice
#define FTY_NOISE_W 12000.0f         // ... and past this view depth (the noise would be finer than the screen)
#define FTY_BREATH_S 7.0f            // one breath
// ---------------------------------------------------------------- end of the table

// how far one breath has come: 0 .. 1 (only drawn frames move it: it stands in the pause)
static float FogTyBreath(float ph, float dt)
{
    if (!(dt > 0.0f)) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;
    return FogWrap01(ph + dt / FTY_BREATH_S);
}
static float FogTyPulse(int type, float ph) { return FogTyOn(type) ? 1.0f + kFty[type].pulse * (1.0f + sinf(6.2831853f * ph)) : 1.0f; }  // (never below 1)

static unsigned FogTyMix(unsigned a, unsigned b, float t)
{
    unsigned out = 0;
    int s;
    for (s = 0; s <= 16; s += 8) {
        const float x = (float)(a >> s & 255u), y = (float)(b >> s & 255u);
        out |= (unsigned)(x + (y - x) * t + 0.5f) << s;
    }
    return out;
}
static float FogTyLuma(unsigned c) { return 0.299f * (float)(c >> 16 & 255u) + 0.587f * (float)(c >> 8 & 255u) + 0.114f * (float)(c & 255u); }
static unsigned FogTyScale(unsigned c, float k)  // brighter by k, the hue kept (the largest channel stops at 255)
{
    const unsigned r = c >> 16 & 255u, g = c >> 8 & 255u, b = c & 255u, m = r > g ? (r > b ? r : b) : g > b ? g : b;
    if (!m || !(k > 0.0f)) return k > 0.0f ? c & 0xFFFFFFu : 0u;
    if ((float)m * k > 255.0f) k = 255.0f / (float)m;
    return (unsigned)((float)r * k + 0.5f) << 16 | (unsigned)((float)g * k + 0.5f) << 8 | (unsigned)((float)b * k + 0.5f);
}
// the two colours of a type (tint: FTT_*). A tint colours the near end; the far end keeps the type's own step down in brightness
static void FogTyRgb(int type, int level, int tint, unsigned stage, int spec, unsigned *nearRgb, unsigned *farRgb)
{
    const FogTyT *const t = &kFty[FogTyOn(type) ? type : FTY_MIST];
    unsigned n = t->nearRgb == FTY_WORLD ? FogWorldRgb(stage) : t->nearRgb, f = t->farRgb == FTY_WORLD ? n : t->farRgb;
    if (level < 0 || level >= FOGW_N) level = FOGW_MEDIUM;
    if (spec == FOGX_NV) n = f = t->nv;
    else if (spec == FOGX_SPIRIT) n = f = t->spirit;
    else if (spec > FOGX_NONE && spec < FOGX_N) n = f = kFogSpecRgb[spec];  // Thermal, Infrared: the vision's own
    else {
        if (tint > FTT_TYPE && tint < FTT_N) {
            const float k = FogTyLuma(n) > 0.0f ? FogTyLuma(f) / FogTyLuma(n) : 1.0f;
            float kSpec;
            n = FogColour(tint - 1, stage, FOGX_NONE, &kSpec), f = FogTyScale(n, k);
        }
        n = FogTyMix(n, f, kFtyDeep[level]);
    }
    *nearRgb = n & 0xFFFFFFu, *farRgb = f & 0xFFFFFFu;
}
// the whole look of a type. breath: FogTyBreath's phase; layer 0 .. 1: how much of a floor layer can be drawn this frame
static void FogLookType(int type, int level, int tint, unsigned stage, int spec, float breath, float layer, FogLookT *l)
{
    const FogTyT *const t = &kFty[FogTyOn(type) ? type : FTY_MIST];
    memset(l, 0, sizeof *l);
    l->type = FogTyOn(type) ? type : FTY_MIST;
    l->weight = FogWeightPick(level), level = l->weight.level;
    l->weight.thin = kFtyThin[l->type][level] * FogTyPulse(l->type, breath);
    if (l->type == FTY_LOW) l->weight.haze = kFtyHaze[level] + (FOG_MIST_ALONE - kFtyHaze[level]) * (1.0f - (layer < 0.0f ? 0.0f : layer > 1.0f ? 1.0f : layer));  // v3.90 FOG
    FogTyRgb(l->type, level, tint, stage, spec, &l->nearRgb, &l->farRgb);
    l->ground = l->type == FTY_LOW || l->type == FTY_ROLL || l->type == FTY_RUST ? FOG_GR_LOW : FOG_GR_OFF;
    l->floor = l->type == FTY_LOW ? kFtyLow[level] : l->ground ? kFtyPool[l->type == FTY_RUST] : kFogFloor[FOG_GR_OFF];
    l->wind[0] = l->wind[1] = t->wind[0] > 8.0f ? t->wind[0] / 32.0f : 0.25f;
    l->up = t->up;
    l->noise = t->lo < 1.0f;
    l->litK = spec == FOGX_THERMAL || spec == FOGX_SPIRIT ? 0.0f : t->litK, l->litCap = t->litCap, l->lampP = t->lampP;
    if (spec == FOGX_NV) l->litK *= 0.6f, l->litCap *= 0.8f;
    else if (spec == FOGX_IR) l->litK *= 0.5f;
    l->scatter = l->litK > 0.0f ? FOGS_HIGH : FOGS_OFF;
    l->wisps = spec == FOGX_SPIRIT ? 0 : t->wisps;
    l->flecks = spec == FOGX_THERMAL || spec == FOGX_IR ? 0 : t->fleckN + (t->fleckVy < 0.0f ? kFtyAshNear[level] : 0);  // v3.90 FOG: + near her
}
// ---------------------------------------------------------------- the noise's picture
// One field (fog_sim.h FogNoiseFill's, 16 bits) is made once; a type at a density is a lookup table on it, so changing the row writes one
// 256 x 256 texture and nothing else. The same texture sits in both stages at two sizes; every layer divides the mean out
#define FTY_LUT 1024
typedef struct { unsigned short v[FOG_NOISE_N * FOG_NOISE_N]; unsigned hist[FTY_LUT]; } FogTyBaseT;  // v: 0 .. FTY_LUT - 1
typedef struct { unsigned char a[FTY_LUT], c[FTY_LUT]; float mean, gain; } FogTyLutT;  // alpha, brightness; mean: of the two stages' alpha; gain: colour x this
static int FogTyKey(int type, int level, int spec) { return FogTyOn(type) && kFty[type].lo < 1.0f ? 1 + type * 16 + level * 2 + (spec == FOGX_SPIRIT) : 0; }
static void FogTyBase(const float *work, FogTyBaseT *b)  // work: FogNoiseFill's own field
{
    float lo = 1e9f, hi = -1e9f;
    int i;
    for (i = 0; i < FOG_NOISE_N * FOG_NOISE_N; ++i) lo = work[i] < lo ? work[i] : lo, hi = work[i] > hi ? work[i] : hi;
    memset(b->hist, 0, sizeof b->hist);
    for (i = 0; i < FOG_NOISE_N * FOG_NOISE_N; ++i) {
        int v = hi > lo ? (int)((work[i] - lo) / (hi - lo) * (float)(FTY_LUT - 1) + 0.5f) : 0;
        v = v < 0 ? 0 : v >= FTY_LUT ? FTY_LUT - 1 : v;
        b->v[i] = (unsigned short)v, ++b->hist[v];
    }
}
static void FogTyLut(const unsigned *hist, int type, int level, int spec, FogTyLutT *o)
{
    const FogTyT *const t = &kFty[FogTyOn(type) ? type : FTY_MIST];
    float lo = t->lo + (1.0f - t->lo) * kFtyClose[level < 0 || level >= FOGW_N ? FOGW_MEDIUM : level], sh = sqrtf(t->shade);
    double sa = 0.0, sc = 0.0, n = 0.0;
    int i;
    if (spec == FOGX_SPIRIT) lo = lo > 0.75f ? 0.75f : lo, sh = 1.0f;  // (its edge pass needs the banks, and one pale colour)
    for (i = 0; i < FTY_LUT; ++i) {
        const float q = FogEaseT(((float)i / (float)(FTY_LUT - 1) - t->e0) / (t->e1 - t->e0));
        o->a[i] = (unsigned char)(255.0f * (lo + (1.0f - lo) * q) + 0.5f);
        o->c[i] = (unsigned char)(255.0f * (sh + (1.0f - sh) * (t->inv ? 1.0f - q : q)) + 0.5f);
        n += hist[i], sa += (double)hist[i] * o->a[i] / 255.0, sc += (double)hist[i] * o->a[i] / 255.0 * o->c[i] / 255.0;
    }
    if (!(n > 0.0) || !(sa > 0.0)) n = sa = sc = 1.0;
    o->mean = (float)(sa / n * sa / n), o->gain = (float)(sa / sc * sa / sc);
}
// a wisp's middle (yf, a share of the view's height; hy: its half height) so that it stands on her floor instead of being cut by it in a straight
// line; xf, w: where it is. A wisp that lies wholly above the floor stays where it is
static float FogTyLift(const FogGroundT *g, float w, float xf, float yf, float hy)
{
    const float h0 = FogGroundHeight(g, w, xf, 0.0f), h1 = FogGroundHeight(g, w, xf, 1.0f), d = h0 - h1;
    float fl;
    if (!(d > 1e-3f) || !FogFin(h0)) return yf;  // (no floor below this view)
    fl = h0 / d;                                 // the screen height of the floor at this depth
    return yf + 0.9f * hy > fl ? fl - 0.9f * hy : yf;
}
// ---------------------------------------------------------------- the noise fixed in the world
// Texture coordinates of the two stages = a straight map of the world's x, height and z. Any such map is constant along one direction; the two
// stages' directions lie 90 degrees apart, both at 45 degrees to the rooms' walls, so no view along a corridor shows streaks
static const float kFtyMap[2][2][3] = { { { 0.75f, 0.15f, -0.66f }, { 0.25f, 1.60f, 0.30f } }, { { 0.66f, -0.20f, 0.75f }, { -0.30f, 1.60f, 0.25f } } };
#define FTY_TILE1 2.3f               // stage 1's tile is this much smaller
#define FTY_WIND1 1.4f               // ... and drifts this much faster
typedef struct { float o[2][2], x[2][2], y[2][2], z[2][2]; } FogTyTexT;  // stage, u / v: at view depth w on the ray (xr, yr): o + w (xr x + yr y + z)
static void FogTyWind(float ph[2][2], int type, int spec, float dt)
{
    int st, ax;
    if (!FogTyOn(type)) return;
    if (!(dt > 0.0f)) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;
    if (spec < 0 || spec >= FOGX_N) spec = FOGX_NONE;
    for (st = 0; st < 2; ++st)
        for (ax = 0; ax < 2; ++ax) {
            const float *const m = kFtyMap[st][ax], *const v = kFty[type].wind;
            ph[st][ax] = FogWrap01(ph[st][ax] - (m[0] * v[0] + m[1] * v[1] + m[2] * 0.6f * v[0]) * (st ? FTY_WIND1 * FTY_TILE1 : 1.0f) / kFty[type].tile *
                                                    kFogCplxSpeed[spec] * dt);
        }
}
static void FogTyTexMake(const FogWaveT *wv, int type, const float ph[2][2], FogTyTexT *t)
{
    const float k = FOG_METRE / kFty[type].tile;
    int st, ax;
    for (st = 0; st < 2; ++st)
        for (ax = 0; ax < 2; ++ax) {
            const float *const m = kFtyMap[st][ax], s = st ? k * FTY_TILE1 : k;  // (height = - world y)
            t->o[st][ax] = FogWrap01((m[0] * wv->e[0] - m[1] * wv->e[1] + m[2] * wv->e[2]) * s + ph[st][ax]);
            t->x[st][ax] = (m[0] * wv->m[0][0] - m[1] * wv->m[0][1] + m[2] * wv->m[0][2]) * s;
            t->y[st][ax] = (m[0] * wv->m[1][0] - m[1] * wv->m[1][1] + m[2] * wv->m[1][2]) * s;
            t->z[st][ax] = (m[0] * wv->m[2][0] - m[1] * wv->m[2][1] + m[2] * wv->m[2][2]) * s;
        }
}
// ---------------------------------------------------------------- flakes and embers
// Each fleck has a fixed place in a box of the world that repeats in every direction; the box lies round the camera's view, so walking
// brings new ones in at its faded edges. Nothing is stored but how far they have fallen
#define FTY_FLECK_MAX 320
#define FTY_BOX_X 1500.0f            // the box, world units (8 x 5 x 8 m) ...
#define FTY_BOX_Y 940.0f
#define FTY_BOX_AHEAD 560.0f         // ... its middle this far before the camera
#define FTY_FLECK_W0 190.0f          // none nearer to the camera than this, all from W1 on
#define FTY_FLECK_W1 330.0f
#define FTY_FLECK_MAXR 0.009f        // at most this half size (screen heights)
typedef struct { float fall, side, sway; } FogFleckMoveT;  // units (within the box), radians
typedef struct { float x, y, w, r, a, tw, cs, sn, tone; } FogFleckT;  // screen place (0 .. 1), view depth, half size in screen heights, alpha; v3.90 FOG: its width x this, how it lies (cos, sin), its brightness x this
// v3.90 FOG (the user: "Ash looks like snow"; the choice: dark flakes only): Ash's flakes (a kind whose flecks fall: Vy < 0) are few, thin and
// dark: each turns over (its width comes and goes), drifts sideways, flutters, and one in eight rises. Whole multiples of the three moving
// numbers only: they wrap without a jump. Rust Haze's embers (Vy > 0) are as they were
#define FTY_ASH_SIDE 2.6f            // how fast the flakes drift with the wind (embers: 0.8)
static void FogFleckCorner(const FogFleckT *f, float r, int kx, int ky, float *x, float *y)  // a corner of its quad from its middle, pixels; r: its half size there
{
    const float w = f->tw < 1.0f && r * f->tw < 0.6f ? 0.6f : r * f->tw, h = kx ? w : -w, v = ky ? r : -r;  // (a turned flake: never thinner than a pixel)
    *x = h * f->cs - v * f->sn, *y = h * f->sn + v * f->cs;
}
#define FTY_ASH_BOX (0.5f * FTY_BOX_X)  // the box of the flakes near her (a whole part of the great one: they wrap without a jump)
#define FTY_ASH_THIN 0.20f           // a flake seen from its edge
static const signed char kFtyAshFall[8] = { 1, 1, 0, 2, 1, -1, 1, 0 };  // falls, hangs in the air, falls faster, rises
static unsigned FogFleckHash(unsigned a)
{
    a ^= a >> 16, a *= 0x7FEB352Du, a ^= a >> 15, a *= 0x846CA68Bu, a ^= a >> 16;
    return a;
}
static float FogFleckRnd(int i, int k) { return (float)(FogFleckHash((unsigned)i * 0x9E3779B1u ^ ((unsigned)k * 0x85EBCA77u + 77u)) & 0xFFFFFF) / 16777216.0f; }
static float FogFleckMod(float v, float n) { return v - n * floorf(v / n); }
static unsigned FogTyFleckRgb(int type, int spec)  // Spirit Vision: the type's pale colour, a little lighter
{
    return !FogTyOn(type) ? 0u : spec == FOGX_SPIRIT ? FogTyScale(kFty[type].spirit, kFty[type].fleckVy < 0.0f ? 0.55f : 1.15f) : kFty[type].fleckRgb;  // v3.90 FOG: (Ash: darker than its fog there too)
}
static void FogFleckStep(FogFleckMoveT *m, int type, float dt)
{
    if (!FogTyOn(type) || !kFty[type].fleckN) return;
    if (!(dt > 0.0f)) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;
    m->fall = FogFleckMod(m->fall + kFty[type].fleckVy * dt, FTY_BOX_Y);
    m->side = FogFleckMod(m->side + (kFty[type].fleckVy < 0.0f ? FTY_ASH_SIDE : 0.8f) * kFty[type].wind[0] * dt, 5.0f * FTY_BOX_X);  // (5: 0.6 of it, the way along z, is a whole number of boxes too)
    m->sway = FogFleckMod(m->sway + 0.9f * dt, 6.2831853f);
}
// fleck i: 1 = on the screen. wv: this frame's camera (fog_sim.h FogWaveT: the eye and the axes in metres of the world); p0, p5: FogGroundT's
// level: FOGW_* (v3.90 FOG)
static int FogFleckAt(const FogWaveT *wv, float p0, float p5, int type, int level, const FogFleckMoveT *mv, int i, FogFleckT *f)
{
    const FogTyT *const t = &kFty[type];
    const float ink = t->fleckVy < 0.0f ? kFtyAshInk[level] : 0.0f, bx = i < t->fleckN ? FTY_BOX_X : FTY_ASH_BOX;  // v3.90 FOG
    float rm = FTY_FLECK_MAXR;
    const float ph = 6.2831853f * FogFleckRnd(i, 3), n = (float)(1 + i % 3), r = t->fleckR * (0.65f + 0.7f * FogFleckRnd(i, 4));
    const float len = sqrtf(wv->m[2][0] * wv->m[2][0] + wv->m[2][1] * wv->m[2][1] + wv->m[2][2] * wv->m[2][2]);
    float d[3], v[3], a, q;
    int k;
    if (!(len > 0.0f)) return 0;
    f->tw = f->cs = f->tone = 1.0f, f->sn = 0.0f;
    if (t->fleckVy < 0.0f) {  // v3.90 FOG: Ash
        const float ks = (float)(1 + (i % 5 == 0)), sw = 64.0f / n;
        d[0] = FTY_BOX_X * FogFleckRnd(i, 0) + ks * mv->side + sw * sinf(n * mv->sway + ph);
        d[1] = FTY_BOX_Y * FogFleckRnd(i, 1) - (float)kFtyAshFall[i & 7] * mv->fall + 20.0f * sinf((float)(1 + i % 2) * mv->sway + 2.0f * ph);
        d[2] = FTY_BOX_X * FogFleckRnd(i, 2) + 0.6f * ks * mv->side + sw * cosf(n * mv->sway + ph);
        a = (float)(1 + i % 4) * mv->sway + 9.0f * FogFleckRnd(i, 5);                              // it turns over ...
        f->tw = FTY_ASH_THIN + (0.40f + 0.35f * FogFleckRnd(i, 6) - FTY_ASH_THIN) * fabsf(cosf(a));
        a = 6.2831853f * FogFleckRnd(i, 7) + 0.8f * sinf((float)(1 + i % 3) * mv->sway + 5.0f * ph);  // ... and rocks
        f->cs = cosf(a), f->sn = sinf(a), f->tone = 0.6f + (1.3f - 0.9f * ink) * FogFleckRnd(i, 8) * FogFleckRnd(i, 9);
        if (kFtyAshMaxR[level] > 0.0f) rm = kFtyAshMaxR[level] * (0.65f + 0.35f * FogFleckRnd(i, 4));
    } else {
        d[0] = FTY_BOX_X * FogFleckRnd(i, 0) + mv->side + 26.0f * sinf(n * mv->sway + ph);
        d[1] = FTY_BOX_Y * FogFleckRnd(i, 1) - mv->fall + 9.0f * sinf((float)(1 + i % 2) * mv->sway + 2.0f * ph);  // (world y grows downward: up is less)
        d[2] = FTY_BOX_X * FogFleckRnd(i, 2) + 0.6f * mv->side + 26.0f * cosf(n * mv->sway + ph);
    }
    a = 1.0f;
    for (k = 0; k < 3; ++k) {
        const float box = k == 1 ? FTY_BOX_Y : bx, c = wv->e[k] * FOG_METRE + wv->m[2][k] / len * FTY_BOX_AHEAD;
        d[k] = FogFleckMod(d[k] - c + 0.5f * box, box) - 0.5f * box;  // the place in the box round c
        a *= FogEaseT((0.5f * box - fabsf(d[k])) / (0.18f * box));
        d[k] += wv->m[2][k] / len * FTY_BOX_AHEAD;                   // from the eye
    }
    if (!(a > 0.004f)) return 0;
    for (k = 0; k < 3; ++k) v[k] = (d[0] * wv->m[k][0] + d[1] * wv->m[k][1] + d[2] * wv->m[k][2]) / (FOG_METRE * len * len);  // the view place (the axes: a rotation x one scale)
    f->w = v[2];
    if (!(f->w > FTY_FLECK_W0)) return 0;
    f->x = 0.5f + 0.5f * p0 * v[0] / v[2], f->y = 0.5f - 0.5f * p5 * v[1] / v[2];
    q = 0.5f * fabsf(p5) * r / f->w;
    f->r = q < rm ? q : rm;
    if (f->x < -0.02f || f->x > 1.02f || f->y < -0.02f || f->y > 1.02f) return 0;
    a *= FogEaseT((f->w - FTY_FLECK_W0) / (FTY_FLECK_W1 - FTY_FLECK_W0)) * t->fleckA;
    if (t->fleckVy < 0.0f) a *= 0.40f + 0.35f * ink + (0.60f - 0.35f * ink) * FogFleckRnd(i, 10);  // v3.90 FOG: some can hardly be seen
    if (t->fleckVy > 0.0f) a *= 0.72f + 0.28f * sinf((float)(3 + i % 4) * mv->sway * 2.0f + 5.0f * ph);  // embers glow up and down
    f->a = a;
    return a > 0.004f;
}
// ---------------------------------------------------------------- the rows of v3.88 and earlier (once, when FogType is not in the ini yet)
typedef struct { int type, level, ceil; } FogRowsNewT;  // FTY_*, FOGW_*, 0 or the kept ceiling in percent
static FogRowsNewT FogRowsFrom(int fog, int density, int cplx)
{
    const FogWeightT w = FogWeightOld(cplx, fog, density);
    FogRowsNewT r;
    r.type = fog > FOG_OFF && fog < FOG_N ? FTY_CUSTOM : FTY_OFF;
    r.level = w.level, r.ceil = r.type == FTY_CUSTOM && w.ceil < 1.0f ? (int)(w.ceil * 100.0f + 0.5f) : 0;
    return r;
}
#endif
