// fog_sim.h - v3.80 E4 (BUILD_PLAN section 4.1, decisions D9 .. D13): the pure plan of the distance fog drawn in Depth of
// Field's frame hook (dof.inc FogFrame). No device, no game memory: test\fog_sim_test.c and tools\dof_fog_preview.py read it.
//
// The fog is measured from the CAMERA (view depth w), not from Depth of Field's focus (GAPS G10): FOG_SLICES depth-tested
// screen quads at fixed view depths, near to far, each drawn with ZFUNC GREATER (SH4's depth runs backwards: a quad passes
// where the scene lies beyond it), SRCALPHA / INVSRCALPHA, the fog colour. A pixel beyond slices 1..k is covered by k layers
// of the same colour; layer i's alpha b[i] is chosen so the stack gives exactly the planned cumulative alpha A[i]:
//     1 - prod(1 - b[j], j <= i) = A[i]   <=>   b[i] = 1 - (1 - A[i]) / (1 - A[i - 1])
// So no stencil bit is used (Depth of Field's four bits stay its own: nothing to share, nothing to clean), and nothing is
// made on the device (no target, no texture: a device reset has nothing of the fog's to lose).
#ifndef FOG_SIM_H
#define FOG_SIM_H
#include <math.h>
#include "post_sim.h"  // v3.81 F2: the ps.1.1 tokens (kPsFogScat, linted by test\fog_sim_test.c)

// v3.81 F1: new words go at the END of each list (an existing ini word keeps its number): Fog + Thick, FogDensity + Very High,
// Closest
enum { FOG_OFF, FOG_LOW, FOG_MEDIUM, FOG_HIGH, FOG_ULTRA, FOG_THICK, FOG_N };       // [ScreenEffects] Fog
enum { FOGD_LOW, FOGD_MEDIUM, FOGD_HIGH, FOGD_VHIGH, FOGD_CLOSEST, FOGD_N };          // [ScreenEffects] FogDensity
enum { FOGC_WORLD, FOGC_GREY, FOGC_WHITE, FOGC_BLACK, FOGC_BROWN, FOGC_GREEN, FOGC_BLUE, FOGC_RED, FOGC_N };  // FogColour
enum { FOGS_OFF, FOGS_LOW, FOGS_HIGH, FOGS_N };                                      // [ScreenEffects] FogScatter
static const char *const kFogName[FOG_N] = { "Off", "Low", "Medium", "High", "Ultra", "Thick" };
static const char *const kFogDenName[FOGD_N] = { "Low", "Medium", "High", "Very High", "Closest" };
static const char *const kFogColName[FOGC_N] = { "World", "Grey", "White", "Black", "Brown", "Green", "Blue", "Red" };
static const char *const kFogScatName[FOGS_N] = { "Off", "Low", "High" };
#define FOG_DEF FOG_OFF
#define FOGD_DEF FOGD_MEDIUM
#define FOGC_DEF FOGC_WORLD
#define FOGS_DEF FOGS_OFF

// a value by its ini word (case-insensitive ASCII); -1 = not a value
static int FogParseWord(const char *s, const char *const *names, int n)
{
    int i, k;
    if (!s) return -1;
    for (i = 0; i < n; ++i) {
        const char *a = s, *b = names[i];
        for (k = 0; a[k] && b[k]; ++k) {
            char x = a[k], y = b[k];
            if (x >= 'A' && x <= 'Z') x = (char)(x - 'A' + 'a');
            if (y >= 'A' && y <= 'Z') y = (char)(y - 'A' + 'a');
            if (x != y) break;
        }
        if (!a[k] && !b[k]) return i;
    }
    return -1;
}

// ---------------------------------------------------------------- the ramp
#define FOG_SLICES 16         // slices at full quality (the plan said 6 .. 8: 8 showed rings on walls in the stills; 16 halves each step)
#define FOG_SLICES_HALF 10    // the GPU ladder's level 1 .. 2 (budget_gpu_sim.h BGG_HALF / BGG_FAR)
#define FOG_SLICES_MAX 16
#define FOG_PLAYER_K 1.1f     // the fog begins beyond the player's view depth x 1.1: she is never fogged
#define FOG_ULTRA_K 0.74f     // Ultra: the start x 1 / 1.35 (PROPOSAL P5)
#define FOG_THICK_K 0.6f      // v3.81 F1: Thick: the start x 0.6
// v3.81 F1: with no player depth (she was not found this frame) the fog never begins nearer than this: Thick / Closest start at
// 84, and the player guard (FOG_PLAYER_K) needs her depth. Every v3.80 start is above it (the nearest, Ultra / High, 311): unchanged
#define FOG_START_NOPLAYER 240.0f
#define FOG_EASE_S 0.5f       // the fade at phase changes (cut-scene in / out, pause), seconds
// the most the fog hides, per level (LAYOUT_380 3.9: about 25, 50, 75 and 90 %; v3.81 F1 Thick 96 %)
static const float kFogMaxA[FOG_N] = { 0.0f, 0.25f, 0.50f, 0.75f, 0.90f, 0.96f };
// per density: the view depth where the fog begins and the span (last slice / first slice). SH4's view units: her figure is
// 170 high (dof.inc DOF_FIG_H), a room is about 1500 .. 6000 deep. v3.81 F1: + Very High (240, 5.5), Closest (140, 6)
static const float kFogStart[FOGD_N] = { 1400.0f, 800.0f, 420.0f, 240.0f, 140.0f };
static const float kFogSpan[FOGD_N] = { 4.0f, 4.5f, 5.0f, 5.5f, 6.0f };

typedef struct {
    int n;                       // slices (0: nothing to draw)
    float w[FOG_SLICES_MAX];     // each slice's view depth, rising
    float a[FOG_SLICES_MAX];     // the cumulative alpha beyond slice i (rising, the last = max x k)
    float b[FOG_SLICES_MAX];     // the layer alpha drawn at slice i (FogLayerAlpha)
    unsigned char b8[FOG_SLICES_MAX];  // b as the quad's diffuse alpha (0 .. 255)
    float start;                 // the first slice's depth (after the player guard)
} FogPlanT;

// the smooth rise of the ramp, t in 0..1 -> 0..1 (smoothstep: a soft start and a soft top, so no band edge stands out)
static float FogEaseT(float t)
{
    if (!(t > 0.0f)) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    return t * t * (3.0f - 2.0f * t);
}
// the first slice's depth: the density's start (Ultra x 0.74), pushed beyond the player (playerW > 0: her view depth x 1.1)
static float FogStartW(int level, int density, float playerW)
{
    float s;
    if (density < 0 || density >= FOGD_N) density = FOGD_DEF;
    s = kFogStart[density] * (level == FOG_ULTRA ? FOG_ULTRA_K : level == FOG_THICK ? FOG_THICK_K : 1.0f);
    if (playerW > 0.0f && playerW == playerW) {
        if (playerW * FOG_PLAYER_K > s) s = playerW * FOG_PLAYER_K;
    } else if (s < FOG_START_NOPLAYER) {
        s = FOG_START_NOPLAYER;  // v3.81 F1
    }
    return s;
}
// layer alphas from cumulative ones (see the header): b[i] = 1 - (1 - A[i]) / (1 - A[i - 1]); A below 1 always (max 0.96)
static void FogLayerAlpha(const float *A, int n, float *b)
{
    int i;
    float prev = 0.0f;
    for (i = 0; i < n; ++i) {
        const float d = 1.0f - prev;
        float v = d > 1e-6f ? 1.0f - (1.0f - A[i]) / d : 0.0f;
        b[i] = v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
        prev = A[i];
    }
}
// the inverse of FogEaseT on 0..1 (smoothstep: t = 1/2 - sin(asin(1 - 2y) / 3))
static float FogEaseInv(float y)
{
    if (!(y > 0.0f)) return 0.0f;
    if (y >= 1.0f) return 1.0f;
    return 0.5f - sinf(asinf(1.0f - 2.0f * y) / 3.0f);
}
// the plan: level (FOG_*), density (FOGD_*), the player's view depth (0: none), k = the eased strength 0..1 x the special
// filter's factor, n = slices (FOG_SLICES or FOG_SLICES_HALF). 1 = something to draw
// v3.80 E4b (banding): the ramp is the same smooth rise over the same depths (maxA x FogEaseT(t), t = log_span(w / start)), but
// its n steps are EQUAL in alpha: slice i sits where the smooth ramp reaches (i + 0.5) / n of the top and raises the fog to
// (i + 1) / n of it. So every step on a wall is maxA / n (the least 16 flat quads can give) instead of up to 1.5 x that where
// the smoothstep rose fastest (E4 placed the slices evenly in log depth). Slices crowd where the ramp is steep, spread where flat.
// v3.81 F1: the ramp itself (top maxA, from start over span), shared by the fog and the Infrared Vision lamp (FogIrLampPlan)
static int FogRampPlan(float maxA, float start, float span, int n, FogPlanT *p)
{
    int i;
    p->n = 0;
    p->start = start;
    if (!(maxA > 0.0f) || !(start > 0.0f) || !(span > 1.0f)) return 0;
    if (maxA > 0.99f) maxA = 0.99f;
    if (n < 2) n = 2;
    if (n > FOG_SLICES_MAX) n = FOG_SLICES_MAX;
    for (i = 0; i < n; ++i) {
        const float t = FogEaseInv(((float)i + 0.5f) / (float)n);
        p->w[i] = p->start * powf(span, t);
        p->a[i] = maxA * (float)(i + 1) / (float)n;
    }
    FogLayerAlpha(p->a, n, p->b);
    {   // E4b: each 8-bit layer alpha aims at the planned cumulative alpha from what the layers before it really give (the
        // rounding does not pile up, so the steps stay even)
        float keep = 1.0f;
        for (i = 0; i < n; ++i) {
            const float want = keep > 1e-6f ? 1.0f - (1.0f - p->a[i]) / keep : 0.0f;
            const float v = want * 255.0f + 0.5f;
            p->b8[i] = (unsigned char)(v < 0.0f ? 0 : v > 255.0f ? 255 : (int)v);
            keep *= 1.0f - (float)p->b8[i] / 255.0f;
        }
    }
    p->n = n;
    return 1;
}
static int FogMakePlan(int level, int density, float playerW, float k, int n, FogPlanT *p)
{
    p->n = 0;
    p->start = 0.0f;
    if (level <= FOG_OFF || level >= FOG_N || !(k > 0.0f)) return 0;
    if (k > 1.0f) k = 1.0f;
    if (density < 0 || density >= FOGD_N) density = FOGD_DEF;
    return FogRampPlan(kFogMaxA[level] * k, FogStartW(level, density, playerW), kFogSpan[density], n, p);
}
// v3.81 F1: the Infrared Vision lamp (BUILD_PLAN F1): an IR viewer lights only what is near; beyond FOG_IR_START the picture
// falls into black over a short span. A second slice plan in black, drawn after the fog's own (whatever the Fog row says: it is
// the vision's look), the same player guard (she stays lit). k = the eased strength (FogEase)
#define FOG_IR_START 300.0f
#define FOG_IR_SPAN 2.5f
#define FOG_IR_MAXA 0.92f
#define FOG_IR_RGB 0x000000u
static int FogIrLampPlan(float playerW, float k, int n, FogPlanT *p)
{
    float s = FOG_IR_START;
    p->n = 0;
    p->start = 0.0f;
    if (!(k > 0.0f)) return 0;
    if (k > 1.0f) k = 1.0f;
    if (playerW > 0.0f && playerW == playerW && playerW * FOG_PLAYER_K > s) s = playerW * FOG_PLAYER_K;
    return FogRampPlan(FOG_IR_MAXA * k, s, FOG_IR_SPAN, n, p);
}
// the cumulative fog alpha at view depth w under plan p (what the stack of quads gives; the 8-bit alphas as drawn)
static float FogAlphaAt(const FogPlanT *p, float w)
{
    int i;
    float keep = 1.0f;
    for (i = 0; i < p->n; ++i)
        if (w > p->w[i]) keep *= 1.0f - (float)p->b8[i] / 255.0f;
    return 1.0f - keep;
}
// v3.80 E4b: the largest step of the drawn (8-bit) stack between two neighbouring slices, in alpha. A wall's brightness jumps
// by this x |fog colour - wall| at a slice's line (FogStepLuma)
static float FogStepMax(const FogPlanT *p)
{
    int i;
    float keep = 1.0f, prev = 0.0f, m = 0.0f;
    for (i = 0; i < p->n; ++i) {
        float a;
        keep *= 1.0f - (float)p->b8[i] / 255.0f;
        a = 1.0f - keep;
        if (a - prev > m) m = a - prev;
        prev = a;
    }
    return m;
}
static float FogLuma(unsigned rgb)
{
    return (0.299f * (float)(rgb >> 16 & 255) + 0.587f * (float)(rgb >> 8 & 255) + 0.114f * (float)(rgb & 255)) / 255.0f;
}
// the brightness jump (0..1 of full) at the worst slice line on a wall of brightness wall under fog colour rgb
static float FogStepLuma(const FogPlanT *p, unsigned rgb, float wall)
{
    const float c = FogLuma(rgb) - wall;
    return FogStepMax(p) * (c < 0.0f ? -c : c);
}

// ---------------------------------------------------------------- the colour
// the world tints (PROPOSAL P5): by gGame.stage [0xFD5A90]. 1 / 0x0A are Room 302 (no fog in its first-person play, D12:
// the tint is never drawn there; kept for completeness), 2 Subway, 3 Forest, 4 Water Prison, 5 Building, 6 Apartment,
// 7 Hospital; any other stage (8 and up: not mapped yet) neutral grey.
static unsigned FogWorldRgb(unsigned stage)
{
    switch (stage) {
    case 1: case 0x0A: return 0x6E6E6Eu;  // Room 302: almost none (never drawn: D12)
    case 2: return 0x5A4A38u;             // Subway: dirty brown
    case 3: return 0x8A9686u;             // Forest: pale grey-green
    case 4: return 0x6E7A70u;             // Water Prison: grey-green
    case 5: return 0x6A7484u;             // Building: cold blue-grey
    case 6: return 0x7A7A7Au;             // Apartment: grey
    case 7: return 0x8E8A6Au;             // Hospital: sickly yellow-grey
    }
    return 0x787878u;
}
static const unsigned kFogColRgb[FOGC_N] = { 0, 0x808080u, 0xD8D8D8u, 0x0A0A0Au, 0x5E4A34u, 0x4E664Au, 0x485A7Au, 0x6A2420u };
// the special filters (D10; v3.80 E4b: none under Spirit Vision): what the fog looks like under them (screenfx.inc FXF_* passed as plain flags so this file needs
// no screenfx enum). spec: 0 none, 1 Night Vision / Night Mono, 2 Thermal Vision, 3 Spirit Vision, 4 Infrared Vision (v3.81 F1)
enum { FOGX_NONE, FOGX_NV, FOGX_THERMAL, FOGX_SPIRIT, FOGX_IR, FOGX_N };
static const char *const kFogSpecName[FOGX_N] = { "no special filter", "Night Vision", "Thermal Vision", "Spirit Vision",
                                                  "Infrared Vision" };
// v3.80 E4b: Spirit Vision 0 = no fog (its edge pass turned the fog's depth steps into lines; depth of field stays out too)
// v3.81 F1: Infrared Vision: k 0.5, dark grey, no Scatter (its lamp: FogIrLampPlan)
static const float kFogSpecK[FOGX_N] = { 1.0f, 0.6f, 0.5f, 0.0f, 0.5f };
static const unsigned kFogSpecRgb[FOGX_N] = { 0, 0x808080u, 0x10141Cu, 0xD0D8E0u, 0x2A2A2Au };  // NV: neutral grey; Thermal: cold near-black; Spirit: pale; IR: dark grey
// the fog's 0xRRGGBB and its alpha factor
static unsigned FogColour(int col, unsigned stage, int spec, float *kOut)
{
    if (spec > FOGX_NONE && spec < FOGX_N) {
        if (kOut) *kOut = kFogSpecK[spec];
        return kFogSpecRgb[spec];
    }
    if (kOut) *kOut = 1.0f;
    if (col <= FOGC_WORLD || col >= FOGC_N) return FogWorldRgb(stage);
    return kFogColRgb[col];
}

// ---------------------------------------------------------------- v3.80 E4b / v3.81 F2: Fog Scatter (lights glow into the fog)
// dof.inc FogScatterDraw: depth of field's blur chain (its quarter-size step of the eighth: the widest blur) of the FOGGED picture.
// v3.81 F2 (NOTES_B 2: "I did not notice fog scatter changes"): E4b added (blur x d)^2 = d^2 x blur^2, so an LDR lamp averaged
// by the eighth (0.1 .. 0.3) gave +1 .. +7 / 255 and only beyond the first slice (behind her). Now a BRIGHT PASS on the blur,
// B = sat((blur - FOG_SCAT_TH) x FOG_SCAT_GAIN) (a ps.1.1 shader, kPsFogScat below: dim walls give 0, no grey veil), tinted
// toward the fog colour, composited as a SCREEN blend (ONE / INVSRCCOLOR: out = dst + glow x (1 - dst), never clips). The
// weight W(w) = S x (floor + (1 - floor) x a(w) / aTop): a whole-screen quad first (the floor: lamps near her glow too), then
// the same depth-tested slices add the depth part (far lamps glow more). High also spreads the four taps over 2 texels of
// the eighth (about the 1/16 level: a wider halo). S = the filter's factor x min(1, 0.35 + aTop) (the thicker the fog, the
// stronger; it eases with the fog).
#define FOG_SCAT_TH 0.45f
#define FOG_SCAT_GAIN 3.0f
#define FOG_SCAT_K 2.0f      // the glow's overall strength (a blurred LDR lamp's halo is about 0.5: x 0.15 after the pass; x 2 shows)
static const float kFogScatFloor[FOGS_N] = { 0.0f, 0.25f, 0.45f };   // Off, Low, High
static const float kFogScatSpread[FOGS_N] = { 0.0f, 0.5f, 2.0f };    // the 4 taps' offset, texels of the eighth (High ~ 1/16)
static const float kFogScatSpecK[FOGX_N] = { 1.0f, 0.5f, 0.0f, 0.0f, 0.0f };  // none, Night Vision / Mono 0.5, Thermal 0, Spirit 0, IR 0
typedef struct {
    int n;                            // = the fog plan's slices (0: nothing to draw)
    float g[FOG_SLICES_MAX];          // the slices' weights (the depth part)
    float base;                       // the whole-screen quad's weight
    float top;                        // the planned weight beyond the last slice (= S)
    float tint[3];                    // the glow's colour (FogScatTint)
    float th;                         // the bright pass's luma threshold (FogScatThreshold)
    float spread;                     // the taps' offset in texels of the blur level
} FogScatT;
static float FogScatFactor(int scat, int spec)
{
    if (scat <= FOGS_OFF || scat >= FOGS_N) return 0.0f;
    if (spec < 0 || spec >= FOGX_N) spec = FOGX_NONE;
    return kFogScatSpecK[spec];
}
// the bright pass on the blur's LUMA (the shader's maths; ps.1.1 clamps the same way; a luma pass: a lit red coat does not glow,
// the glow's colour is the tint); th: the threshold (FogScatThreshold)
static float FogScatBrightT(float blur, float th)
{
    const float v = (blur - th) * FOG_SCAT_GAIN;
    return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
}
// (S = FOG_SCAT_K x the filter's factor x min(1, 0.35 + aTop): up to 2; the shader takes weight / 2 in c3 and doubles it)
// the bright pass's luma threshold: at least FOG_SCAT_TH, and above what the fog itself gives at its top (fog luma x aTop + 0.1),
// so a thick pale fog never glows by itself (no veil: v3.81 F2 stills, Forest Thick)
static float FogScatThreshold(unsigned rgb, float aTop)
{
    const float t = FogLuma(rgb) * aTop + 0.1f;
    return t > FOG_SCAT_TH ? (t < 0.9f ? t : 0.9f) : FOG_SCAT_TH;
}
static float FogScatBright(float blur) { return FogScatBrightT(blur, FOG_SCAT_TH); }
// the glow's colour: halfway from white toward the fog colour at full brightness (lights seen through that air)
static void FogScatTint(unsigned rgb, float t[3])
{
    const float c[3] = { (float)(rgb >> 16 & 255), (float)(rgb >> 8 & 255), (float)(rgb & 255) };
    const float m = c[0] > c[1] ? (c[0] > c[2] ? c[0] : c[2]) : (c[1] > c[2] ? c[1] : c[2]);
    int i;
    for (i = 0; i < 3; ++i) t[i] = m > 0.0f ? 0.55f + 0.45f * c[i] / m : 1.0f;
}
// v3.81 F2: Fog Scatter's bright pass (FogScatBrightT): the 4-tap mean of the blur (c0 = 0.5), its luma (c4), - c1 (the
// threshold), x c2 x 2 (gain / 4), + itself saturated (x 2: the gain, clamped 0..1), x c3 x 2 saturated (the tint x the draw's
// weight / 2). 8 arithmetic instructions, proven forms only (PsLint)
static const PsTok kPsFogScat[] = { PS_VER, PS_TEX(0), PS_TEX(1), PS_TEX(2), PS_TEX(3),
    I_LRP, D_R(0), S_C(0), S_T(0), S_T(1),
    I_LRP, D_R(1), S_C(0), S_T(2), S_T(3),
    I_LRP, D_R(0), S_C(0), S_R(0), S_R(1),         // the mean
    I_DP3, D_R(0), S_R(0), S_C(4),                 // its luma (c4 = 0.299, 0.587, 0.114), in every channel
    I_SUB, D_R(0), S_R(0), S_C(1),                 // - th
    I_MUL, D_R(0) | D_X2, S_R(0), S_C(2),          // x gain / 2
    I_ADD, D_R(0) | D_SAT, S_R(0), S_R(0),         // x 2, saturated
    I_MUL, D_R(0) | D_X2 | D_SAT, S_R(0), S_C(3),  // x the tint and weight (c3 = tint x weight / 2), clamped
    PS_END };
// 1 = something to draw
static int FogScatPlan(const FogPlanT *p, int scat, int spec, unsigned rgb, FogScatT *s)
{
    const float f = FogScatFactor(scat, spec);
    float prev = 0.0f, aTop, S;
    int i;
    s->n = 0, s->top = s->base = s->spread = 0.0f;
    s->tint[0] = s->tint[1] = s->tint[2] = 1.0f;
    s->th = FOG_SCAT_TH;
    if (!(f > 0.0f) || p->n <= 0 || !(p->a[p->n - 1] > 0.0f)) return 0;
    aTop = p->a[p->n - 1];
    S = FOG_SCAT_K * f * (0.35f + aTop < 1.0f ? 0.35f + aTop : 1.0f);
    s->base = S * kFogScatFloor[scat];
    for (i = 0; i < p->n; ++i) {
        s->g[i] = S * (1.0f - kFogScatFloor[scat]) * (p->a[i] - prev) / aTop;
        prev = p->a[i];
    }
    s->n = p->n, s->top = S, s->spread = kFogScatSpread[scat];
    FogScatTint(rgb, s->tint);
    s->th = FogScatThreshold(rgb, aTop);
    return 1;
}
// the glow weight at view depth w as drawn (the floor plus the slices passed; small weights: the screen blends add up)
static float FogScatAt(const FogPlanT *p, const FogScatT *s, float w)
{
    int i;
    float g = s->n > 0 ? s->base : 0.0f;
    for (i = 0; i < s->n && i < p->n; ++i)
        if (w > p->w[i]) g += s->g[i];
    return g;
}
// one channel as drawn: the screen blend of the glow over the fogged picture (dst, blur 0..1)
static float FogScatPixel(float dst, float blur, float weight, float tint)
{
    float g = FogScatBright(blur) * weight * tint;
    if (g > 1.0f) g = 1.0f;  // (the shader's _sat)
    return dst + g * (1.0f - dst);
}

// ---------------------------------------------------------------- v3.81 F2: Complex Fog ([ScreenEffects] FogStyle Complex)
// "complex fog on top of our simple fog, like Silent Hill 2": the SAME depth-tested slices (same depths, density, distance,
// colour, player guard, hole guard, GPU ladder: 16 / 10 slices), each drawn as one strip of FOG_CPLX_ROWS rows (still ONE
// draw call a slice: no draw call is added) whose alpha = the vertex alpha x two noise textures (fixed-function stages 0 and
// 1, MODULATE: no new shader; one seeded 256 x 256 MANAGED texture, made once a device, made again after a reset):
// - the ramp reaches its top over span^FOG_CPLX_SPAN_P (thicker sooner) and the noise (each stage FOG_CPLX_NLO .. 1) thins it
//   unevenly, so the whole never exceeds the simple fog's top (every layer alpha <= its planned b8: FogCplxBound);
// - each slice's noise drifts with a slow wind (near slices faster) and shifts with the camera's yaw / pitch (parallax: near
//   slices move more; a full turn moves a whole number of tiles, so the wrap never jumps);
// - bands: the vertex alpha is FOG_CPLX_HIGH_K above the horizon and 1 below it (thick low), the horizon taken from the
//   game's view and projection matrices each frame (FogHorizon; none found: one flat factor).
// Under the special visions (BUILD_PLAN section 3): the layers x the same FOGX k (Night Vision / Mono 0.6, Thermal cold 0.5),
// Infrared Vision k 0.5 and half the drift, Spirit Vision 0.35 with its pale tint and a faster drift (Simple keeps no fog there).
#define FOG_CPLX_ROWS 8
#define FOG_CPLX_SPAN_P 0.5f
#define FOG_CPLX_NLO 0.5f
#define FOG_CPLX_HIGH_K 0.6f
#define FOG_CPLX_BAND_W 0.3f        // the band's soft edge, screen heights either side of the horizon
#define FOG_CPLX_FOV 0.9f           // radians per screen height for the parallax (SH4's view: about 50 degrees)
#define FOG_NOISE_N 256
#define FOG_NOISE_SEED 0x5348344Bu
static const float kFogCplxSpecK[FOGX_N] = { 1.0f, 0.6f, 0.5f, 0.35f, 0.5f };
static const float kFogCplxSpeed[FOGX_N] = { 1.0f, 1.0f, 1.0f, 1.3f, 0.5f };
static const float kFogCplxWind[2][2] = { { 0.030f, 0.008f }, { -0.018f, 0.020f } };  // tiles a second, stage 0 / 1
static float FogCplxSpecK(int spec) { return spec >= 0 && spec < FOGX_N ? kFogCplxSpecK[spec] : 1.0f; }
static int FogCplxPlan(int level, int density, float playerW, float k, int n, FogPlanT *p)
{
    p->n = 0;
    p->start = 0.0f;
    if (level <= FOG_OFF || level >= FOG_N || !(k > 0.0f)) return 0;
    if (k > 1.0f) k = 1.0f;
    if (density < 0 || density >= FOGD_N) density = FOGD_DEF;
    return FogRampPlan(kFogMaxA[level] * k, FogStartW(level, density, playerW), powf(kFogSpan[density], FOG_CPLX_SPAN_P), n, p);
}
// the cumulative alpha at w when every layer is modulated by m (0..1): m = 1 is the most a pixel can get
static float FogCplxAlphaAt(const FogPlanT *p, float w, float m)
{
    int i;
    float keep = 1.0f;
    if (m < 0.0f) m = 0.0f;
    if (m > 1.0f) m = 1.0f;
    for (i = 0; i < p->n; ++i)
        if (w > p->w[i]) keep *= 1.0f - (float)p->b8[i] / 255.0f * m;
    return 1.0f - keep;
}
// the band factor at screen height yf (0 top .. 1 bottom), horizon yh, gs = +1 ground below / -1 above / 0 unknown
static float FogCplxBand(float yf, float yh, int gs)
{
    const float s = gs ? (yf - yh) * (float)gs : 0.0f;
    return FOG_CPLX_HIGH_K + (1.0f - FOG_CPLX_HIGH_K) * FogEaseT((s + FOG_CPLX_BAND_W) / (2.0f * FOG_CPLX_BAND_W));
}
// a vertex's alpha: never above the slice's planned b8
static unsigned char FogCplxVtxA(unsigned char b8, float band)
{
    const float v = (float)b8 * (band < 0.0f ? 0.0f : band > 1.0f ? 1.0f : band) + 0.5f;
    return (unsigned char)(v > (float)b8 ? b8 : (int)v);
}
// the camera from the view matrix V (row vectors, world -> view; SH4's world has Y down): yaw (radians, atan2 of the forward
// x / z), pitch (positive = looking down) and yawSign (+1: a rising yaw turns toward the screen's right). 0 = no usable matrix
static int FogCamAngles(const float V[16], float *yaw, float *pitch, int *yawSign)
{
    const float fx = V[2], fy = V[6], fz = V[10], rx = V[0], rz = V[8];
    const float fl = sqrtf(fx * fx + fy * fy + fz * fz), fh = sqrtf(fx * fx + fz * fz);
    float s;
    *yaw = *pitch = 0.0f, *yawSign = 1;
    if (!(fl > 1e-6f) || !(fh > 1e-4f * fl) || !(fl < 1e6f)) return 0;
    *yaw = atan2f(fx, fz);
    s = fy / fl;
    *pitch = asinf(s < -1.0f ? -1.0f : s > 1.0f ? 1.0f : s);
    *yawSign = fz * rx - fx * rz >= 0.0f ? 1 : -1;
    return 1;
}
// the horizon's screen height at the screen's centre: V the view matrix, P the projection (row vectors, the clip y as D3D's:
// screen y = 0.5 - 0.5 ndc y). *yh 0 top .. 1 bottom (kept within -0.5 .. 1.5), *gs the side the ground is on (+1 below).
// 0 = none (looking straight up / down, or no usable matrix): a flat band
static int FogHorizon(const float V[16], const float P[16], float *yh, int *gs)
{
    const float dy = V[5], dz = V[6];  // the world's down (0, 1, 0) in view space: V's row 1 (its y and z)
    float yv, ndc, dsy, p511;
    *yh = 0.5f, *gs = 0;
    if (!(fabsf(dy) > 0.05f) || !(fabsf(P[5]) > 1e-4f) || !(fabsf(P[11]) > 1e-4f) || !(fabsf(dz) < 1e6f)) return 0;
    p511 = P[5] / (fabsf(P[11]) > 1e-4f ? P[11] : 1e-4f);  // (the guards above hold; written so no path can divide by 0)
    yv = -dz / (fabsf(dy) > 0.05f ? dy : 0.05f);          // the view direction (0, yv, 1) is level
    ndc = yv * p511;
    *yh = 0.5f - 0.5f * ndc;
    if (!(*yh == *yh)) { *yh = 0.5f, *gs = 0; return 0; }
    if (*yh < -0.5f) *yh = -0.5f;
    if (*yh > 1.5f) *yh = 1.5f;
    dsy = -0.5f * p511 * (dy > 0.0f ? 1.0f : -1.0f);  // a step toward the ground in view y, in screen y
    *gs = dsy > 0.0f ? 1 : -1;
    return 1;
}
static float FogWrap01(float x) { return x - floorf(x); }
// slice i of n: its noise repeats (tiles a screen height) and parallax for stage st (near slices: bigger features, more motion)
static float FogCplxRep(int i, int n, int st)
{
    const float f = n > 1 ? (float)i / (float)(n - 1) : 0.0f;
    return (1.3f + 1.7f * f) * (st ? 2.3f : 1.0f);
}
static float FogCplxPar(int i, int n) { return 1.6f - 0.8f * (n > 1 ? (float)i / (float)(n - 1) : 0.0f); }
// the tiles a full turn moves for slice i, stage st: a whole number (the wrap at +-pi never jumps)
static float FogCplxTurnTiles(int i, int n, int st)
{
    const float t = floorf(6.2831853f * FogCplxRep(i, n, st) * FogCplxPar(i, n) / FOG_CPLX_FOV + 0.5f);
    return t < 1.0f ? 1.0f : t;
}
// the wind phase of slice i (stage st, axis ax) after dt seconds, kept in 0..1
static float FogCplxWindStep(float ph, int i, int n, int st, int ax, int spec, float dt)
{
    const float f = n > 1 ? (float)i / (float)(n - 1) : 0.0f;
    if (spec < 0 || spec >= FOGX_N) spec = FOGX_NONE;
    if (!(dt > 0.0f)) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;
    return FogWrap01(ph + kFogCplxWind[st][ax] * (1.5f - 0.9f * f) * kFogCplxSpeed[spec] * dt);
}
// the texture offset of slice i, stage st: wind phase + the camera's parallax (yaw x yawSign: turning right moves the fog left)
static void FogCplxOffset(int i, int n, int st, const float wind[2], float yaw, float pitch, int yawSign, float *u, float *v)
{
    *u = FogWrap01(wind[0] + yaw * (float)yawSign * FogCplxTurnTiles(i, n, st) / 6.2831853f);
    *v = FogWrap01(wind[1] + pitch * FogCplxRep(i, n, st) * FogCplxPar(i, n) / FOG_CPLX_FOV);
}
// the noise texture: tileable value noise (4 octaves, lattice 8 .. 64 over 256, smooth), seeded; out[N x N] = the texel
// alphas FOG_CPLX_NLO .. 1 (x 255), stretched to the full range
static unsigned FogNoiseHash(unsigned seed, unsigned x, unsigned y)
{
    unsigned h = seed ^ (x * 0x8DA6B343u) ^ (y * 0xD8163841u);
    h ^= h >> 13, h *= 0x5BD1E995u, h ^= h >> 15;
    return h;
}
static void FogNoiseFill(unsigned seed, unsigned char *out, float *work)
{
    static const int kCells[4] = { 8, 16, 32, 64 };
    static const float kAmp[4] = { 0.5f, 0.27f, 0.15f, 0.08f };
    float lo = 1e9f, hi = -1e9f;
    int x, y, o;
    for (y = 0; y < FOG_NOISE_N; ++y)
        for (x = 0; x < FOG_NOISE_N; ++x) {
            float v = 0.0f;
            for (o = 0; o < 4; ++o) {
                const int c = kCells[o], cs = FOG_NOISE_N / c;
                const int x0 = x / cs, y0 = y / cs, x1 = (x0 + 1) % c, y1 = (y0 + 1) % c;
                const float tx = FogEaseT((float)(x % cs) / (float)cs), ty = FogEaseT((float)(y % cs) / (float)cs);
                const unsigned s = seed + (unsigned)o * 0x9E3779B9u;
                const float a = (float)(FogNoiseHash(s, x0, y0) & 0xFFFF), b = (float)(FogNoiseHash(s, x1, y0) & 0xFFFF);
                const float cc = (float)(FogNoiseHash(s, x0, y1) & 0xFFFF), d = (float)(FogNoiseHash(s, x1, y1) & 0xFFFF);
                v += kAmp[o] * ((a + (b - a) * tx) * (1.0f - ty) + (cc + (d - cc) * tx) * ty) / 65535.0f;
            }
            work[x + y * FOG_NOISE_N] = v;
            if (v < lo) lo = v;
            if (v > hi) hi = v;
        }
    for (x = 0; x < FOG_NOISE_N * FOG_NOISE_N; ++x) {
        const float n = hi > lo ? (work[x] - lo) / (hi - lo) : 0.5f;
        const float a = (FOG_CPLX_NLO + (1.0f - FOG_CPLX_NLO) * n) * 255.0f + 0.5f;
        out[x] = (unsigned char)(a > 255.0f ? 255 : (int)a);
    }
}

// ---------------------------------------------------------------- the gate and the ease
// FOGG_ON draws; the soft reasons (a cut-scene, the pause) fade the fog out over FOG_EASE_S; the hard ones drop it at once
enum { FOGG_ON, FOGG_OFF, FOGG_NOTPLAY, FOGG_PHASE, FOGG_VIEW, FOGG_R302, FOGG_PROBEWAIT, FOGG_ROOMOFF, FOGG_SHED, FOGG_FAILED,
       FOGG_SPIRIT, FOGG_N };
static const char *const kFogWhy[FOGG_N] = { "drawn", "Off", "not in play", "a cut-scene or the pause (eased out)",
    "the room's geometry is not drawn (a peephole or a look-out)", "Room 302's first-person view (D12)",
    "the room's depth probe has not answered yet", "the depth probe turned it off in this room", "the GPU ladder shed it",
    "off for this session", "Spirit Vision (no fog under it)" };
// probeState: dof.inc g_dofProbeState (0 pending, 1 on, 2 off in this room); gpuOff: the ladder reached BGG_OFF
static int FogGate(int level, int gameplay, int phase, int roomDrawn, int room302, int probeState, int gpuOff, int failed)
{
    if (level <= FOG_OFF || level >= FOG_N) return FOGG_OFF;
    if (failed) return FOGG_FAILED;
    if (!gameplay) return FOGG_NOTPLAY;
    if (room302) return FOGG_R302;
    if (phase != 0) return FOGG_PHASE;
    if (!roomDrawn) return FOGG_VIEW;
    if (probeState == 0) return FOGG_PROBEWAIT;
    if (probeState == 2) return FOGG_ROOMOFF;
    if (gpuOff) return FOGG_SHED;
    return FOGG_ON;
}
static int FogGateSoft(int gate) { return gate == FOGG_PHASE; }
// v3.80 E4b: under Spirit Vision no fog (a hard reason: dropped at once, as the filter switches at once); the reasons that
// would draw or wait for the probe become FOGG_SPIRIT, the others stay
static int FogGateSpirit(int gate, int spirit)
{
    return spirit && (gate == FOGG_ON || gate == FOGG_PROBEWAIT || FogGateSoft(gate)) ? FOGG_SPIRIT : gate;
}
// v3.81 F1: the level the gate is asked with: Infrared Vision's lamp draws with the Fog row Off too (it is the vision's look);
// any other filter with Fog Off: Off (nothing read, nothing drawn: v3.80)
static int FogGateLevel(int level, int spec)
{
    if (level > FOG_OFF && level < FOG_N) return level;
    return spec == FOGX_IR ? FOG_LOW : FOG_OFF;
}
// v3.81 F1: this gate draws (or eases out) the slices: the walls' depth fill must run before them (dof.inc FogFrame / DofFrame)
static int FogGateDraws(int gate) { return gate == FOGG_ON || FogGateSoft(gate); }
// the eased strength: towards 1 while on, towards 0 at a soft reason (FOG_EASE_S for the whole way), 0 at once at a hard one.
// dt is clamped (a long frame or a pause does not jump more than 0.1 s)
static float FogEase(float k, int gate, float dt)
{
    float step;
    if (gate != FOGG_ON && !FogGateSoft(gate)) return 0.0f;
    if (!(dt > 0.0f)) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;
    step = dt / FOG_EASE_S;
    if (gate == FOGG_ON) k += step;
    else k -= step;
    return k < 0.0f ? 0.0f : k > 1.0f ? 1.0f : k;
}
// the quad's depth for view depth w (dof_sim.h DofDepthAt: z = P22 + P32 / w); 1 = inside (0, 1): drawable
static int FogQuadZ(float w, float p22, float p32, float *z)
{
    const float v = w > 0.0f ? p22 + p32 / w : 0.0f;
    *z = v;
    return v > 0.0f && v < 1.0f && v == v;
}
#endif
