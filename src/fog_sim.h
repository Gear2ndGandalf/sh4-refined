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
#include <string.h>  // v3.84 CPLX: memset (FogGroundSetup)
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
#define FOG_SLICES_MAX 36     // v3.84.1 CORE (was 24; v3.84 FIX1 F10 16 -> 24): the curve plan's 32 slices, up to 35 at Thick (FOG_CRV_STEP)
#define FOG_SLICES_M 24       // v3.84 FIX1 F10: slices with her mask at High, Ultra, Thick (16 showed nested steps on corridor walls)
#define FOG_SLICES_M_HALF 15  // ... on the GPU ladder's level 1 .. 2 (24 x 10 / 16, as FOG_SLICES_HALF sheds)
// v3.84 FIX1 F10: the slice count of a plan: 24 when her mask is in and the level is High, Ultra or Thick, else 16 (Low,
// Medium, any unmasked plan = v3.83's); half = the GPU ladder's BGG_HALF or worse (15 / 10)
static int FogSlicesN(int level, int masked, int half)
{
    const int hi = masked && level >= 3 /*FOG_HIGH*/ && level <= 5 /*FOG_THICK*/;
    return hi ? (half ? FOG_SLICES_M_HALF : FOG_SLICES_M) : (half ? FOG_SLICES_HALF : FOG_SLICES);
}
#define FOG_PLAYER_K 1.1f     // the fog begins beyond the player's view depth x 1.1: she is never fogged
#define FOG_ULTRA_K 0.74f     // Ultra: the start x 1 / 1.35 (PROPOSAL P5)
#define FOG_THICK_K 0.6f      // v3.81 F1: Thick: the start x 0.6
// v3.81 F1: with no player depth (she was not found this frame) the fog never begins nearer than this: Thick / Closest start at
// 84, and the player guard (FOG_PLAYER_K) needs her depth. Every v3.80 start is above it (the nearest, Ultra / High, 311): unchanged
#define FOG_START_NOPLAYER 240.0f
#define FOG_EASE_S 0.5f       // the fade when a cut-scene begins and when a Fog row turns it on in play, seconds
#define FOG_UNGUESS_S 0.25f   // v3.88 G: the fade when a new room's depth turns out to be flat (FOGG_UNGUESS)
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
// v3.84 CPLX: Complex ADDS density. The ramp's top is the level's max x FOG_CPLX_GAIN, capped at the next level's max (Thick:
// FOG_CPLX_THICK_CAP, below 100 %), and each noise stage runs FOG_CPLX_NLO .. 1, so the two stages' product (0.56 .. 1) x the
// raised top gives about 0.7 .. 1.3 x the simple fog's alpha: drifting banks, thicker in places (FogCplxTop). The screen band
// is flat now (FOG_CPLX_HIGH_K 1): the height shaping belongs to Ground Fog (FogGround*, both styles), so Ground Fog Off is
// "the same at every height" with Complex too.
#define FOG_CPLX_ROWS 8
#define FOG_CPLX_SPAN_P 0.5f
#define FOG_CPLX_NLO 0.75f          // v3.84 CPLX (was 0.5: thinning only)
#define FOG_CPLX_HIGH_K 1.0f        // v3.84 CPLX (was 0.6: thinner above the horizon)
#define FOG_CPLX_GAIN 1.3f          // v3.84 CPLX: the top x 1.3 ...
#define FOG_CPLX_THICK_CAP 0.98f    // v3.84 CPLX: ... at most the next level's max; Thick's cap
#define FOG_CPLX_BAND_W 0.3f        // the band's soft edge, screen heights either side of the horizon
#define FOG_CPLX_FOV 0.9f           // radians per screen height for the parallax (SH4's view: about 50 degrees)
#define FOG_NOISE_N 256
#define FOG_NOISE_SEED 0x5348344Bu
static const float kFogCplxSpecK[FOGX_N] = { 1.0f, 0.6f, 0.5f, 0.35f, 0.5f };
static const float kFogCplxSpeed[FOGX_N] = { 1.0f, 1.0f, 1.0f, 1.3f, 0.5f };
static const float kFogCplxWind[2][2] = { { 0.030f, 0.008f }, { -0.004f, 0.015f } };  // tiles a second, stage 0 / 1 (v3.84.1 CORE: stage 1 = stage 0
                                                                                      // turned 90 degrees at half speed: two drift layers crossing; was -0.018, 0.020)
static float FogCplxSpecK(int spec) { return spec >= 0 && spec < FOGX_N ? kFogCplxSpecK[spec] : 1.0f; }
// v3.84 CPLX: Complex's top for a level: max x FOG_CPLX_GAIN, at most the next level's max (Thick: FOG_CPLX_THICK_CAP)
static float FogCplxTop(int level)
{
    float t, cap;
    if (level <= FOG_OFF || level >= FOG_N) return 0.0f;
    t = kFogMaxA[level] * FOG_CPLX_GAIN;
    cap = level + 1 < FOG_N ? kFogMaxA[level + 1] : FOG_CPLX_THICK_CAP;
    return t < cap ? t : cap;
}
static int FogCplxPlan(int level, int density, float playerW, float k, int n, FogPlanT *p)
{
    p->n = 0;
    p->start = 0.0f;
    if (level <= FOG_OFF || level >= FOG_N || !(k > 0.0f)) return 0;
    if (k > 1.0f) k = 1.0f;
    if (density < 0 || density >= FOGD_N) density = FOGD_DEF;
    return FogRampPlan(FogCplxTop(level) * k, FogStartW(level, density, playerW), powf(kFogSpan[density], FOG_CPLX_SPAN_P), n, p);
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
// FOGG_ON draws; the soft reason (a cut-scene) fades the fog out over FOG_EASE_S; the hard ones drop it at once
// v3.88 G: + PAUSE (phase 2: a frozen picture that has the fog in it already: nothing is drawn, everything stands), ENTER (a room's
// first frames, before its depth probe answered: drawn at once on the guess FogRoomGuess) and UNGUESS (that guess was wrong: the fog
// thins out over FOG_UNGUESS_S). FogGateStep (the file's end) is the only place that changes the strength; its contract is there.
enum { FOGG_ON, FOGG_OFF, FOGG_NOTPLAY, FOGG_PHASE, FOGG_VIEW, FOGG_R302, FOGG_PROBEWAIT, FOGG_ROOMOFF, FOGG_SHED, FOGG_FAILED,
       FOGG_SPIRIT, FOGG_PAUSE, FOGG_ENTER, FOGG_UNGUESS, FOGG_N };
static const char *const kFogWhy[FOGG_N] = { "drawn", "Off", "not in play", "a cut-scene (eased out)",
    "the room's geometry is not drawn (a peephole or a look-out)", "Room 302's first-person view (D12)",
    "the room's depth probe has not answered yet", "the depth probe turned it off in this room", "the GPU ladder shed it",
    "off for this session", "Spirit Vision (no fog under it)", "a pause or a menu (its picture has the fog; the strength stands)",
    "drawn from the room's first frame (its depth probe has not answered yet)", "the depth probe turned it off (thinning out)" };
// probeState: dof.inc g_dofProbeState (0 pending, 1 on, 2 off in this room); gpuOff: the ladder reached BGG_OFF
static int FogGate(int level, int gameplay, int phase, int roomDrawn, int room302, int probeState, int gpuOff, int failed)
{
    if (level <= FOG_OFF || level >= FOG_N) return FOGG_OFF;
    if (failed) return FOGG_FAILED;
    if (!gameplay) return FOGG_NOTPLAY;
    if (room302) return FOGG_R302;
    if (phase == 2) return FOGG_PAUSE;  // v3.88 G (was FOGG_PHASE: it faded out behind the frozen picture, and over it)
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
static int FogGateDraws(int gate) { return gate == FOGG_ON || gate == FOGG_ENTER || gate == FOGG_UNGUESS || FogGateSoft(gate); }  // v3.88 G: + ENTER, UNGUESS
// v3.88 G: the walls' depth is wanted for the NEXT room draw: while the slices draw, and under every reason after which the fog
// stands in full in the very next frame (FogStartsFull): without it that frame's no-depth walls would stay unfogged
static int FogGateWants(int gate)
{
    return FogGateDraws(gate) || gate == FOGG_PAUSE || gate == FOGG_VIEW || gate == FOGG_SPIRIT || gate == FOGG_NOTPLAY;
}
// the eased strength: towards 1 while on, towards 0 at a soft reason (FOG_EASE_S for the whole way), 0 at once at a hard one.
// dt is clamped (a long frame or a pause does not jump more than 0.1 s)
static float FogEase(float k, int gate, float dt)
{
    float step;
    if (gate == FOGG_PAUSE) return k;  // v3.88 G: held
    if (!FogGateDraws(gate)) return 0.0f;
    if (!(dt > 0.0f)) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;
    step = dt / (gate == FOGG_UNGUESS ? FOG_UNGUESS_S : FOG_EASE_S);
    if (gate == FOGG_ON || gate == FOGG_ENTER) k += step;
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
// v3.84 DBG: the live debug view, hidden [ScreenEffects] FogDebug=1 (0 = off, the default). Each depth slice is drawn in its own
// hue (slice i = kFogDbgHue[i], red near .. magenta far, a 20 degree step) at one fixed alpha, instead of the fog colour and the
// plan's alpha, Simple and Complex alike (Complex's noise strips are drawn flat). The plan itself (FogMakePlan / FogCplxPlan) is
// never changed by the flag: only the colour and alpha each drawn slice gets (FogDbgSlice). A slice the plan draws at alpha 0
// stays undrawn, so the debug view shows exactly the quads the fog draws today, in every filter, and nothing where it draws none.
#define FOG_DBG_N FOG_SLICES_MAX  // v3.84.1 CORE: 36 hues (10 degree steps, red near .. rose far; v3.84 FIX1 F10 had 24)
#define FOG_DBG_ALPHA 0x80    // the fixed alpha (half: the slices below show through, the hues read in order)
static const unsigned kFogDbgHue[FOG_DBG_N] = {
    0xFF0000u, 0xFF2B00u, 0xFF5500u, 0xFF8000u, 0xFFAA00u, 0xFFD500u, 0xFFFF00u, 0xD5FF00u, 0xAAFF00u, 0x80FF00u, 0x55FF00u, 0x2BFF00u,
    0x00FF00u, 0x00FF2Bu, 0x00FF55u, 0x00FF80u, 0x00FFAAu, 0x00FFD5u, 0x00FFFFu, 0x00D5FFu, 0x00AAFFu, 0x0080FFu, 0x0055FFu, 0x002BFFu,
    0x0000FFu, 0x2B00FFu, 0x5500FFu, 0x8000FFu, 0xAA00FFu, 0xD500FFu, 0xFF00FFu, 0xFF00D5u, 0xFF00AAu, 0xFF0080u, 0xFF0055u, 0xFF002Bu };
static unsigned FogDbgHue(int i) { return kFogDbgHue[((i % FOG_DBG_N) + FOG_DBG_N) % FOG_DBG_N]; }  // (24 does not divide 2^32: signed wrap)
// the colour (0xRRGGBB) and alpha a slice is drawn with: on = 0 returns the plan's own (rgb, b8) unchanged
static void FogDbgSlice(int on, int i, unsigned rgb, unsigned char b8, unsigned *outRgb, unsigned char *outB8)
{
    if (!on) {
        *outRgb = rgb, *outB8 = b8;
        return;
    }
    *outRgb = FogDbgHue(i);
    *outB8 = b8 ? (unsigned char)FOG_DBG_ALPHA : 0;
}

// ---------------------------------------------------------------- v3.84 MASK: her stencil mask, the closer start, the holes
// The user (2026-12-20): "Fog is only really close when looking up. It is not dense or close enough on highest settings";
// who stays clear of the fog = "Player only"; looking up = "Same as level view" (INV_FX items 3-5, A and C).
// A. The controlled body (Henry or playable Eileen; never the companion, never an enemy) is marked in depth of field's stencil
//    field (DOF_STENCIL_MASK 0xF0) with code FOG_M_CODE: a screen box round her (bodymask_sim.h BmBoxFrom over the corners
//    below), only the pixels whose scene depth lies inside her depth band [centre - FOG_M_FRONT, centre + FOG_M_BACK] (two
//    depth-tested quads: mark nearer than her back, unmark nearer than her front). The slices nearer than her back test the
//    stencil NOTEQUAL that code, so the fog may begin in front of her while she stays crisp. With the mask the start is the
//    density's own (kFogStart x the level's factor, at least FOG_M_MIN_W) and the top is kFogTopM x the level's factor; with
//    no mask this frame (no 8-bit stencil, her box not found, the camera inside it, a failed mark) the plan is v3.83's exactly
//    (FogMakePlan / FogCplxPlan: her depth x 1.1), so nothing is ever fogged that v3.83 kept clear.
// C. The pixels with no scene depth (open ceiling, sky, void: the hole mark DOF_HF_M1, now made every frame the fog draws on
//    an 8-bit stencil) fog like the room's far wall: the slices up to that depth (dof_sim.h DofHoleWallW, the probe's farthest
//    real band) pass them, the slices beyond it skip them. So looking up gives the far wall's alpha, the same as looking level.
// ---- THE TUNING TABLE (the user tunes from live screenshots after install; one place, nothing else reads these numbers)
#define FOG_M_MIN_W    100.0f  // with her mask: the fog never begins nearer than this view depth (Thick x Closest's 84 -> 100)
#define FOG_M_SPAN_MIN 1.5f    // with her mask: the top at least this x the start
// with her mask: the view depth where the fog reaches its top (level factor 1; x FOG_ULTRA_K / FOG_THICK_K as the start).
// Low = v3.83's 1400 x 4 (Low x Low looks as today); Closest 1700: Thick x Closest = 100 .. 1020, a wall a few steps past her
static const float kFogTopM[FOGD_N] = { 5600.0f, 3600.0f, 2600.0f, 2100.0f, 1700.0f };
#define FOG_M_KEEP_K   0.0f    // slices nearer than her depth x this ignore her mask (0: she is never fogged; 0.5 = a faint veil)
// v3.84 FIX1 (F9, the stills' "clear floor patch" at Thick x Closest): the box now faces the camera (FogMaskCorners: her
// half width across the view, not a world-axis square whose diagonal reached 1.41 x 55 = 78), hugs the broader body (Henry:
// shoulders about 40 either side of his spine at bind scale, his hanging arms 46; playable Eileen about 20 % narrower: the one
// width serves both, bodymask_sim.h keeps no per-build size), and its bottom sits at her ankles or higher (FogMaskBottom: high
// enough that the floor in her depth band behind her is not inside the box); the band's back is her back + her hair only
#define FOG_M_HALF     50.0f   // her mask box: half width across the view (world units; was 55 on the world axes; bodymask's bars box is 80)
#define FOG_M_TOP      360.0f  // its top above her feet (Henry about 330)
#define FOG_M_ANKLE    14.0f   // its bottom at least this above her feet (was 12 BELOW them: the floor round her feet was marked)
#define FOG_M_FOOT     -14.0f  // (read only by tools\dof_fog_preview384.py: the bottom below her feet = -FOG_M_ANKLE; the game uses FogMaskCorners)
#define FOG_M_BOT_MAX  40.0f   // ... and at most this (a camera almost overhead: her shins fog a little, the floor stays fogged)
#define FOG_M_CHEST    165.0f  // her centre above her feet (bodymask_sim.h BM_CHEST)
#define FOG_M_FRONT    60.0f   // her depth band: from her centre - FRONT (view depth along the eye's ray: arms, a weapon held out) ...
#define FOG_M_BACK     26.0f   // ... to her centre + BACK (was 35, bodymask_sim.h BM_BACK: her back 18, her hair 22, + 4)
// ---- end of the tuning table
// v3.84 FIX1 (F9): the box's bottom height above her feet: the floor BACK behind her centre seen from the eye lies on the same
// screen row as the point of her own vertical plane at eyeH x BACK / (dist + BACK) (eyeH: the eye above her feet, dist: the eye's
// horizontal distance to her); the bottom is that or FOG_M_ANKLE, whichever is higher, at most FOG_M_BOT_MAX
static float FogMaskBottom(float eyeH, float dist)
{
    float b = FOG_M_ANKLE;
    if (eyeH > 0.0f && dist >= 0.0f && eyeH < 1e6f && dist < 1e6f) {
        const float f = eyeH * FOG_M_BACK / (dist + FOG_M_BACK);
        if (f > b) b = f;
    }
    return b > FOG_M_BOT_MAX ? FOG_M_BOT_MAX : b;
}
// v3.84 FIX1 (F9): the box's 8 corners (world, y down) round her feet: +-FOG_M_HALF across the view (horizontal, at right angles
// to the eye -> feet direction; the camera straight above her: the world axes), FogMaskBottom .. FOG_M_TOP above her feet.
// (Corners i and i ^ 2 are the same point: the box has no depth of its own, her depth band does that.) 1 = usable
static int FogMaskCorners(const float feet[3], const float eye[3], float c[8][3])
{
    float dx = feet[0] - eye[0], dz = feet[2] - eye[2], dist = sqrtf(dx * dx + dz * dz), rx = 1.0f, rz = 0.0f, bot;
    int i;
    if (!(dist == dist) || !(dist < 1e7f) || !(feet[1] - eye[1] == feet[1] - eye[1])) return 0;
    if (dist > 1.0f) rx = dz / dist, rz = -dx / dist;
    bot = FogMaskBottom(feet[1] - eye[1], dist);  // (y down: the eye above her feet = feet y - eye y)
    for (i = 0; i < 8; ++i) {
        const float sd = (i & 1) ? FOG_M_HALF : -FOG_M_HALF;
        c[i][0] = feet[0] + rx * sd, c[i][2] = feet[2] + rz * sd;
        c[i][1] = feet[1] - ((i & 4) ? FOG_M_TOP : bot);
    }
    return 1;
}
#define FOG_M_CODE 0x2u        // her code in DOF_STENCIL_MASK's field (the holes are DOF_HF_M1 = 1; 0 = neither)
static float FogLevelK(int level) { return level == FOG_ULTRA ? FOG_ULTRA_K : level == FOG_THICK ? FOG_THICK_K : 1.0f; }
// with her mask: the first slice's depth and the top's depth
static float FogStartM(int level, int density)
{
    float s;
    if (density < 0 || density >= FOGD_N) density = FOGD_DEF;
    s = kFogStart[density] * FogLevelK(level);
    return s < FOG_M_MIN_W ? FOG_M_MIN_W : s;
}
static float FogTopM(int level, int density)
{
    const float s = FogStartM(level, density);
    float t;
    if (density < 0 || density >= FOGD_N) density = FOGD_DEF;
    t = kFogTopM[density] * FogLevelK(level);
    return t < s * FOG_M_SPAN_MIN ? s * FOG_M_SPAN_MIN : t;
}
// the plan with (mask 1) or without (0: FogMakePlan / FogCplxPlan, v3.83 byte for byte) her stencil mask; cplx = Complex
static int FogPlanM(int cplx, int level, int density, float playerW, float k, int n, int mask, FogPlanT *p)
{
    float s, span;
    if (!mask) return cplx ? FogCplxPlan(level, density, playerW, k, n, p) : FogMakePlan(level, density, playerW, k, n, p);
    p->n = 0;
    p->start = 0.0f;
    if (level <= FOG_OFF || level >= FOG_N || !(k > 0.0f)) return 0;
    if (k > 1.0f) k = 1.0f;
    s = FogStartM(level, density);
    span = FogTopM(level, density) / s;
    if (cplx) span = powf(span, FOG_CPLX_SPAN_P);  // (Complex's shorter ramp, as FogCplxPlan)
    return FogRampPlan((cplx ? FogCplxTop(level) : kFogMaxA[level]) * k, s, span, n, p);  // v3.84 MERGE: Complex keeps CPLX's higher top
}
// the depths her mask needs (view depth of her centre wc along the eye's ray): back = wc + FOG_M_BACK, front = wc - FOG_M_FRONT.
// 1 = usable (her centre in front of the near clip nearW, the band in order)
static int FogMaskBand(float wc, float nearW, float *front, float *back)
{
    *front = wc - FOG_M_FRONT, *back = wc + FOG_M_BACK;
    if (*front < nearW) *front = nearW;
    return wc == wc && wc > nearW && *back > *front;
}
// a slice's stencil test: which marks it skips. sw = the slice's view depth; mask = her mark is in the stencil this frame,
// backW = her band's back, pw = her view depth; holes = the hole mark is in, holeW = the depth the holes fog to (FogHoleW)
enum { FOGT_NONE, FOGT_PLAYER, FOGT_HOLES, FOGT_BOTH };  // NONE: no test; PLAYER / HOLES: NOTEQUAL that code; BOTH: EQUAL 0
static int FogSliceTest(float sw, int mask, float backW, float pw, int holes, float holeW)
{
    const int pl = mask && sw < backW && !(sw < pw * FOG_M_KEEP_K);
    const int ho = holes && sw > holeW;
    return pl && ho ? FOGT_BOTH : pl ? FOGT_PLAYER : ho ? FOGT_HOLES : FOGT_NONE;
}
// the depth the holes fog to: wallW = the room's far wall (DofHoleWallW; 0 = no estimate); guard = v3.81's closed-room guard
// (DofFogHoleGuard). No estimate: a closed room keeps v3.81's unfogged holes (0: every slice skips them), elsewhere the holes
// pass every slice (as v3.83: 1e30)
#define FOG_HOLE_ALL 1e30f
static float FogHoleW(float wallW, int guard)
{
    if (wallW > 0.0f && wallW == wallW) return wallW;
    return guard ? 0.0f : FOG_HOLE_ALL;
}

// ---------------------------------------------------------------- v3.84 CPLX: Ground Fog ([ScreenEffects] FogGround)
// The fog lies thicker near the floor. Each slice (Simple and Complex) is drawn as one strip of FOG_GR_ROWS rows (still ONE
// draw call a slice; 2 x (rows + 1) vertices instead of 4); a vertex's layer alpha = the plan's b8 x FogGroundK(height), the
// height = the world height above her feet of the point on the view ray through that vertex at the slice's view depth. The
// ray comes from the game's view and projection matrices (0xF4E720 / 0xF4E760, the reads Complex already makes); the floor is
// her feet (0x10A0F60, depth of field's read). At a fixed depth the height is linear across the screen, so the rows carry only
// the smooth fall-off's curve. Off: FogGroundK is exactly 1 and the draw is today's (the plain quad / the Complex strip).
// Fails closed: no usable matrices, or the matrices disagree with depth of field's view depth of her feet or with where her
// feet are drawn (FogGroundSetup): the fog draws as Ground Fog Off that frame.
enum { FOG_GR_OFF, FOG_GR_LOW, FOG_GR_HIGH, FOG_GR_N };
static const char *const kFogGrName[FOG_GR_N] = { "Off", "Low", "High" };
#define FOG_GR_DEF FOG_GR_LOW
// v3.84 FIX1 (F3): Ground Fog's factor applies only outside cut-scenes (phase = 0xFD5C20; 1 = a cut-scene): its floor is the
// controlled body's feet, which a cut-scene may park or hide elsewhere, so in a cut-scene the factor is 1 (Ground Fog Off)
static int FogGroundPhaseOk(int phase) { return phase != 1; }
#define FOG_GR_ROWS 16                // rows a strip with Ground Fog on (far slices span ~2000 units of height on screen)
#define FOG_GR_B8_MAX 245             // a raised layer stays below opaque (0.96)
#define FOG_GR_DEPTH_TOL 0.06f        // her feet's view depth from V vs depth of field's: within 6 % (+ 4 units)
#define FOG_GR_FIG_TOL 0.05f          // her feet's screen height from V / P vs DofPlayer's: within 5 % of the view
#define FOG_GR_HEAD 170.0f            // her figure's height (dof.inc DOF_FIG_H): which world way is up
// per level: the factor at the floor, the factor above, the fall-off height (SH4 units; her figure is 170)
static const float kFogGrFloorK[FOG_GR_N] = { 1.0f, 1.4f, 2.0f };   // Low: "a little thicker at your feet"
static const float kFogGrAboveK[FOG_GR_N] = { 1.0f, 1.0f, 0.6f };   // High: "it pools on the floor; clearer above"
static const float kFogGrFallH[FOG_GR_N] = { 1.0f, 90.0f, 150.0f };  // Low: to her knees; High: to her waist
typedef struct {
    int level;                       // FOG_GR_*
    float d[3];                      // the world's y axis in view space / its length squared (a view offset's world y = o . d)
    float c;                         // the camera's world y
    float floorY;                    // her feet's world y
    float up;                        // +1: world y grows downward (SH4), so height = (floorY - y) x up
    float p0, p5;                    // P[0] / P[11], P[5] / P[11] (FogHorizon's convention: screen y = 0.5 - 0.5 ndc y)
    float vx, vy, vw, vh;            // the game's viewport on the target, pixels (set by the caller)
} FogGroundT;
// the factor for a height above her feet (h <= 0: the floor's); level Off (or a bad level, or NaN): exactly 1
static float FogGroundK(int level, float h)
{
    float t;
    if (level <= FOG_GR_OFF || level >= FOG_GR_N || h != h) return 1.0f;
    t = h > 0.0f ? h / kFogGrFallH[level] : 0.0f;
    return kFogGrAboveK[level] + (kFogGrFloorK[level] - kFogGrAboveK[level]) * (1.0f - FogEaseT(t));
}
// a layer alpha x k: k == 1 returns b8 itself; raised never above FOG_GR_B8_MAX (nor below b8), lowered never below 0
static unsigned char FogGroundA(unsigned char b8, float k)
{
    float v;
    if (k == 1.0f || !b8) return b8;
    if (!(k > 0.0f)) return 0;
    v = (float)b8 * k + 0.5f;
    if (k > 1.0f) return (unsigned char)(v > (float)FOG_GR_B8_MAX ? (b8 > FOG_GR_B8_MAX ? b8 : FOG_GR_B8_MAX) : (int)v);
    return (unsigned char)(v > 255.0f ? 255 : (int)v);
}
static int FogFin(float x) { return x == x && fabsf(x) < 1e30f; }
// the screen height (0 top .. 1 bottom of the view) of view point (vy, vz) under p5
static float FogGroundScrY(float vy, float vz, float p5) { return 0.5f - 0.5f * (vy / vz) * p5; }
// set up from V, P, her feet (world), depth of field's view depth of her feet pw and, figOk, her feet's screen height (0..1 of
// the view) as DofPlayer drew them. 0 = unusable (no usable matrices, or V disagrees with pw: off this frame); 1 = usable,
// her feet not on screen (the caller trusts it only after a 2); 2 = usable and her feet land where DofPlayer has them; 3 = the
// screen mapping disagrees (off)
static int FogGroundSetup(int level, const float V[16], const float P[16], const float feet[3], float pw, int figOk, float figYf,
                          FogGroundT *g)
{
    float s2, vz, vy, vzA, vyA, vzB, vyB;
    int i;
    memset(g, 0, sizeof *g);
    if (level <= FOG_GR_OFF || level >= FOG_GR_N) return 0;
    for (i = 0; i < 16; ++i)
        if (!FogFin(V[i]) || !FogFin(P[i])) return 0;
    if (!FogFin(feet[0] + feet[1] + feet[2]) || !(pw > 1.0f) || !(fabsf(P[11]) > 0.5f) || !(fabsf(P[0]) > 1e-4f) || !(fabsf(P[5]) > 1e-4f))
        return 0;
    s2 = V[4] * V[4] + V[5] * V[5] + V[6] * V[6];
    if (!(s2 > 1e-8f) || !(s2 < 1e8f)) return 0;
    {   // a rotation x one scale: the three rows equally long (within 5 %), or the heights would be wrong
        const float s0 = V[0] * V[0] + V[1] * V[1] + V[2] * V[2], s1 = V[8] * V[8] + V[9] * V[9] + V[10] * V[10];
        if (!(fabsf(s0 - s2) <= 0.1f * s2) || !(fabsf(s1 - s2) <= 0.1f * s2)) return 0;
    }
    g->level = level;
    g->d[0] = V[4] / s2, g->d[1] = V[5] / s2, g->d[2] = V[6] / s2;
    g->c = -(V[12] * V[4] + V[13] * V[5] + V[14] * V[6]) / s2;
    g->floorY = feet[1];
    g->p0 = P[0] / P[11], g->p5 = P[5] / P[11];
    vz = feet[0] * V[2] + feet[1] * V[6] + feet[2] * V[10] + V[14];
    vy = feet[0] * V[1] + feet[1] * V[5] + feet[2] * V[9] + V[13];
    if (!(vz > 1.0f) || !(fabsf(vz * fabsf(P[11]) - pw) <= FOG_GR_DEPTH_TOL * pw + 4.0f)) return 0;  // V's translation / scale checked
    // which world way is up: the head end (feet y -+ 170) that lands higher on the screen
    vzA = vz - FOG_GR_HEAD * V[6], vyA = vy - FOG_GR_HEAD * V[5];
    vzB = vz + FOG_GR_HEAD * V[6], vyB = vy + FOG_GR_HEAD * V[5];
    if (!(vzA > 1.0f) && !(vzB > 1.0f)) return 0;
    g->up = !(vzB > 1.0f) || (vzA > 1.0f && FogGroundScrY(vyA, vzA, g->p5) < FogGroundScrY(vyB, vzB, g->p5)) ? 1.0f : -1.0f;
    if (!figOk) return 1;
    return fabsf(FogGroundScrY(vy, vz, g->p5) - figYf) <= FOG_GR_FIG_TOL ? 2 : 3;
}
// the height above her feet of the point at view depth w on the ray through (xf, yf) of the view (0..1, 0 = left / top)
static float FogGroundHeight(const FogGroundT *g, float w, float xf, float yf)
{
    const float xr = (2.0f * xf - 1.0f) / g->p0, yr = (1.0f - 2.0f * yf) / g->p5;
    const float y = w * (xr * g->d[0] + yr * g->d[1] + g->d[2]) + g->c;
    return (g->floorY - y) * g->up;
}
// a strip vertex's alpha: target pixel (px, py), the slice's view depth w, layer alpha b8; g NULL or level Off: b8 itself
static unsigned char FogGroundVtxA(const FogGroundT *g, unsigned char b8, float w, float px, float py)
{
    if (!g || g->level <= FOG_GR_OFF || g->level >= FOG_GR_N || !(g->vw > 0.0f) || !(g->vh > 0.0f)) return b8;
    return FogGroundA(b8, FogGroundK(g->level, FogGroundHeight(g, w, (px - g->vx) / g->vw, (py - g->vy) / g->vh)));
}

// ---------------------------------------------------------------- v3.84 CPLX: In Cutscenes ([ScreenEffects] FogCutscenes)
// Off (the default): as before, a cut-scene (phase 1) eases the fog out. On: phase 1 is drawn as play (the pause, phase 2,
// still eases out), with the close-up rule so faces stay clean: the fog starts no nearer than FOG_CUT_FLOOR, and no nearer
// than the cut-scene's own focus (the game's depth of field centre 0x137FA04, when it is on) x FOG_CUT_SUBJ_K; its top is
// x FOG_CUT_TOP_K. Both blend in over FOG_EASE_S by t (FogCutEase), so a cut-scene's start does not pop.
#define FOG_CUT_FLOOR 600.0f          // view units: 3.5 x her figure; close-ups sit well inside it
#define FOG_CUT_SUBJ_K 1.5f           // beyond the focused subject x 1.5
#define FOG_CUT_TOP_K 0.75f           // a lighter fog in cut-scenes
// the phase the gate is asked with (FogGate): a cut-scene reads as play when In Cutscenes is On
static int FogCutPhase(int cutOn, int phase) { return cutOn && phase == 1 ? 0 : phase; }
// the cut-scene blend t, 0..1: towards 1 in a cut-scene drawn with fog, towards 0 otherwise (dt clamped as FogEase)
static float FogCutEase(float t, int inCut, float dt)
{
    if (!(dt > 0.0f)) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;
    t += (inCut ? 1.0f : -1.0f) * dt / FOG_EASE_S;
    return t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
}
// the plan's strength factor at blend t (1 .. FOG_CUT_TOP_K)
static float FogCutK(float t)
{
    if (!(t > 0.0f)) return 1.0f;
    if (t > 1.0f) t = 1.0f;
    return 1.0f - (1.0f - FOG_CUT_TOP_K) * t;
}
// the nearest start allowed in a cut-scene: FOG_CUT_FLOOR, or beyond the scene's focus (sceneOn: the game's own focus is on)
static float FogCutMinStart(int sceneOn, float sceneF)
{
    float s = FOG_CUT_FLOOR;
    if (sceneOn && sceneF > 1.0f && sceneF < 1.0e6f && sceneF * FOG_CUT_SUBJ_K > s) s = sceneF * FOG_CUT_SUBJ_K;
    return s;
}
// push the plan's depths out (x one factor: the same ramp, alphas unchanged) so it starts at least at start + (minStart -
// start) x t; t 0 or a start already beyond: unchanged
static void FogCutShift(FogPlanT *p, float minStart, float t)
{
    float target, f;
    int i;
    if (p->n <= 0 || !(p->start > 0.0f) || !(t > 0.0f) || !(minStart > p->start)) return;
    if (t > 1.0f) t = 1.0f;
    target = p->start + (minStart - p->start) * t;
    f = target / p->start;
    for (i = 0; i < p->n; ++i) p->w[i] *= f;
    p->start = target;
}
// ---------------------------------------------------------------- v3.84.1 CORE: one continuous curve anchored on the player
// (staging\v3841in\PLAN_3841.md + its Revision 1 F2 / F3 / F6 / F7). The fog alpha as a function of view depth w, pw = her
// (eased) view depth, F / B = her body's span in front of / behind pw along the view (wider with the camera's pitch):
//     0 < w < pw - F:      a = veil x smooth(w / (pw - F)) ^ 1.5     (a soft rise from the camera)
//     pw - F <= w <= pw + B: a = veil                               (FLAT across her: she and the floor beside her carry the same)
//     w > pw + B:          a = veil + (top - veil) x (1 - exp(-(w - pw - B) / L))   (no distance where it arrives or stops)
// top = the Fog row's ceiling (Simple kFogMaxA, Complex FogCplxTop) x k; veil = min(FOG_CRV_VEIL_MAX, top0 x veilK[density]) x k
// x smooth((pw - F) / FOG_CRV_CLOSE) (a camera at her shoulder: almost none); L = the Density row's length x the level's factor,
// at least (top - veil) / FOG_CRV_SLOPE_MAX. k = the eased strength x the special filter's k x the cut-scene factor: it scales
// top AND veil (F7). No stencil mask: the slices are only depth-tested (v3.83's way, per pixel exact on what writes depth).
// The slices sit at equal steps of the stacked alpha from 0 to a(wFar) (wFar = pw + B + FOG_CRV_FAR_E x L, 99 % of the rise);
// the curve is flat across her span, so no step and no slice lies inside it by construction.
// ---- THE TUNING TABLE (v3.84.1; first values, judged in the preview stills and in the game; nothing else reads these)
#define FOG_CRV_N         32       // slices at full quality
#define FOG_CRV_N_HALF    24       // on the GPU ladder's half level (BGG_HALF or worse; fix round 1 R2: was 20, step gate 0.045)
#define FOG_CRV_STEP_CAP_HALF 0.0449f  // the half level's drawn-step cap (its planned steps are aFar / 24 <= 0.0413)
#define FOG_CRV_STEP      0.028f   // the largest planned step: n goes above FOG_CRV_N (to FOG_SLICES_MAX) only where aFar / 32
                                   // would pass it (Thick: 34 / 35) ...
#define FOG_CRV_STEP_CAP  0.0299f  // ... and no drawn (8-bit) step above this: a rounded-up layer alpha that would pass it is
                                   // taken one lower (the next layers catch the stack up), so the 8-bit steps never pass 0.03
#define FOG_CRV_VEIL_MAX  0.25f    // the most fog on her (the user's card answer 1, 2026-12-20: "Light veil, about 25 %")
static const float kFogVeilK[FOGD_N] = { 0.10f, 0.15f, 0.20f, 0.25f, 0.30f };     // veil = top x this (Low .. Closest; preview stills, 2026-12-20)
static const float kFogCrvL[FOGD_N] = { 2000.0f, 1400.0f, 950.0f, 600.0f, 380.0f };  // the rise length behind her (x FogLevelK; preview stills)
#define FOG_CRV_SLOPE_MAX 0.00285f // the rise never steeper than this per view unit: pw breathing 10 units moves a(w) <= 0.03 (T1: was 0.0019 / 0.02)
#define FOG_CRV_NEAR_P    1.5f     // the near rise's power
#define FOG_CRV_CLOSE     300.0f   // the veil fades in over this much room between the camera and her front
#define FOG_CRV_F0        100.0f   // her span in front: 60 (her body) + 40 (arms, a held weapon) ...
#define FOG_CRV_B0        40.0f    // ... behind: her back and hair
#define FOG_CRV_H         165.0f   // ... both + this x |sin pitch| (half her figure, seen at a slant)
#define FOG_CRV_FAR_E     4.6f     // wFar = pw + B + this x L (99 % of the rise)
#define FOG_PW_FALLBACK   650.0f   // the anchor's target when she is missing, hidden (first person) or a cut-scene shows no one
#define FOG_ANC_MIN       450.0f   // fix round 1 (Codex p1 R1): the curve's ANCHOR depth A = clamp(her depth, these two) ...
#define FOG_ANC_MAX       900.0f
#define FOG_ANC_RATE      60.0f    // ... moving toward its target at no more than this many view units per second (no snap)
#define FOG_CAP_W0        900.0f   // fix round 1c (the user's card "Fog grows with distance"): the fog in front of / on her is
#define FOG_CAP_SPAN      1100.0f  // capped at vCap = v x (1 + smooth((pw - 900) / 1100)): v up to 900, 2 v from 2000 on ...
#define FOG_CAP_TOPK      0.9f     // ... never above 0.9 x top ...
#define FOG_CAP_RATE      0.25f    // ... its extra above v changes at most this much alpha per second (a cut to a far camera)
// ---- end of the tuning table
// Fix round 1 (Codex p1 R1, the "breathing"): the curve no longer slides with her depth. The BASE curve is the v3.84.1 curve
// with the anchor A in place of pw and no flat span: rise to veil0 over [0, A - F], exponential behind A - F. Her real body span
// is then inserted as a plateau (pl = 1): a(w) = base(w) for w < pw - F; base(pw - F) on [pw - F, pw + B]; base(w - F - B)
// beyond. A settled on pw (pw inside [450, 900]) gives exactly the v3.84.1 picture; with pw outside the clamp her veil is the
// base curve's value at her front (less at her shoulder). Fix round 1b (the user's "light veil, about 25 %"): in front of her and
// on her never above the veil v = veil0; with her at or beyond the anchor (pw >= A) the plateau is v and the rise starts behind
// HER: v + (top - v) x (1 - exp(-(w - pw - B) / L)) (a clear bubble that travels with her; the anchor governs near cameras only).
// At pw = A both cases are the same curve. Fix round 1c (the user's card "Fog grows with distance"): with pw >= A the cap is
// vCap (FOG_CAP_*, her real depth, its extra above v rate-limited by FogCapStep): base up to v at A - F, then a linear rise to vCap
// at pw - F, the plateau vCap, behind her vCap + (top - vCap)(1 - exp(-(w - pw - B) / L)); vCap is also kept at or below
// v + FOG_CRV_SLOPE_MAX x (pw - A) so the linear rise is never steeper than the curve's slope limit (continuous at pw = A).
// pl = 0 (she is missing / hidden): a = base.
typedef struct {
    int on;                      // 0: no fog (FogCurveAt gives 0 everywhere)
    float pw, F, B, L;           // her depth this frame (the plateau's place; = A when pl is 0), her span in front / behind, the rise length
    float A;                     // the anchor (FogAnchorStep): the base curve reaches veil0 at A - F
    int pl;                      // 1: her span [pw - F, pw + B] is inserted as a plateau
    int cap;                     // fix round 1b: 1 when pl and pw >= A: in front of / on her capped at veil0, the rise starts behind HER
    float top, veil0, veil;      // the ceiling, the veil v (base level at A - F: veil x filter k x close factor), the fog on her
                                 // (= min(base(pw - F), v); v when pl is 0); x k
    float eT;                    // fix round 1c: the target extra of vCap above v (her real depth; 0 unless cap); veil = v + extra
    float wFar, aFar;            // the last planned depth and its alpha
    float wOff;                  // In Cutscenes: the whole curve moved out by this (FogCurveCutShift; 0 in play)
} FogCurveT;
// the base curve at w (sh = 0) or at w - F - B (sh = 1: beyond her plateau); without wOff
static float FogCurveBase(const FogCurveT *c, float w, int sh)
{
    const float wa = c->A - c->F, u = sh ? w - c->F - c->B : w;
    if (!(u > 0.0f)) return 0.0f;
    if (u < wa) return c->veil0 * powf(FogEaseT(u / wa), FOG_CRV_NEAR_P);
    return c->veil0 + (c->top - c->veil0) * (1.0f - expf(-(sh ? w - c->A - c->B : u - wa) / c->L));
}
// the alpha at view depth w (the continuous curve; the drawn stack follows it within one step)
static float FogCurveAt(const FogCurveT *c, float w)
{
    if (!c || !c->on) return 0.0f;
    w -= c->wOff;
    if (!(w > 0.0f)) return 0.0f;
    if (c->pl && w >= c->pw - c->F) {
        if (w <= c->pw + c->B) return c->veil;
        if (c->cap) return c->veil + (c->top - c->veil) * (1.0f - expf(-(w - c->pw - c->B) / c->L));  // (1b / 1c: behind HER)
        return FogCurveBase(c, w, 1);
    }
    if (c->pl) {  // fix round 1b: in front of her never above the cap (the user's "light veil, about 25 %"; 1c: vCap far away)
        float a;
        if (c->cap && c->veil > c->veil0 && w > c->A - c->F)  // (1c: the gentle rise from v at A - F to vCap at pw - F)
            return c->veil0 + (c->veil - c->veil0) * ((w - (c->A - c->F)) / (c->pw - c->A));
        a = FogCurveBase(c, w, 0);
        return a < c->veil0 ? a : c->veil0;
    }
    return FogCurveBase(c, w, 0);
}
// the depth where the curve reaches alpha y (0 < y <= aFar; without wOff); with the plateau: y <= veil in front of her
// (pw - F at most), y > veil behind her (pw + B at least)
static float FogCurveInv(const FogCurveT *c, float y)
{
    const int sh = c->pl && y > c->veil;
    const float wa = c->A - c->F;
    float r;
    if (c->cap) {  // (1b / 1c) her at or beyond the anchor
        if (y > c->veil) {
            r = c->top > c->veil ? (y - c->veil) / (c->top - c->veil) : 0.0f;
            if (r < 0.0f) r = 0.0f;
            if (r > 0.999999f) r = 0.999999f;
            return c->pw + c->B - c->L * logf(1.0f - r);
        }
        if (y > c->veil0) return wa + (y - c->veil0) / (c->veil - c->veil0) * (c->pw - c->A);  // (1c: the rise to vCap)
        return c->veil0 > 0.0f ? wa * FogEaseInv(powf(y / c->veil0, 1.0f / FOG_CRV_NEAR_P)) : wa;
    }
    if (y <= c->veil0 && c->veil0 > 0.0f)
        return wa * FogEaseInv(powf(y / c->veil0, 1.0f / FOG_CRV_NEAR_P)) + (sh ? c->F + c->B : 0.0f);
    r = c->top > c->veil0 ? (y - c->veil0) / (c->top - c->veil0) : 0.0f;
    if (r < 0.0f) r = 0.0f;
    if (r > 0.999999f) r = 0.999999f;
    return (sh ? c->A + c->B : wa) - c->L * logf(1.0f - r);
}
// fix round 1c: vCap's extra above v moves toward its target at most FOG_CAP_RATE x dt (dt clamped 0 .. 0.1 s); cur < 0: none yet
// (the anchor's init rule: first fog frame, room change, the fog was off): the target at once
static float FogCapStep(float cur, float target, float dt)
{
    float m;
    if (!(target > 0.0f)) target = 0.0f;
    if (!(cur >= 0.0f) || !(cur < 2.0f)) return target;
    if (!(dt > 0.0f)) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;
    m = FOG_CAP_RATE * dt;
    return target > cur + m ? cur + m : target < cur - m ? cur - m : target;
}
// fix round 1c: put vCap = v + extra into curve c (her at or beyond the anchor; no effect otherwise): at most 0.9 x top (never
// below v) and at most v + FOG_CRV_SLOPE_MAX x (pw - A); the fog on her and aFar follow
static void FogCurveApplyCap(FogCurveT *c, float extra)
{
    float vc, lim;
    if (!c->on || !c->cap) return;
    vc = c->veil0 + (extra > 0.0f ? extra : 0.0f);
    lim = FOG_CAP_TOPK * c->top;
    if (vc > lim) vc = lim > c->veil0 ? lim : c->veil0;
    lim = c->veil0 + FOG_CRV_SLOPE_MAX * (c->pw - c->A);
    if (vc > lim) vc = lim;
    c->veil = vc;
    c->aFar = FogCurveAt(c, c->wFar);
}
// the anchor's next value: cur = last frame's (0: none yet: the first fog frame, a room change, the fog was off), target = her
// view depth this frame (0 / not finite: FOG_PW_FALLBACK), clamped to [FOG_ANC_MIN, FOG_ANC_MAX]; moves at most
// FOG_ANC_RATE x dt (dt clamped to 0 .. 0.1 s) toward it, frame-time based, no easing jump and no snap on a camera cut
static float FogAnchorStep(float cur, float target, float dt)
{
    float m;
    if (!(target > 0.0f) || !(target < 1e6f)) target = FOG_PW_FALLBACK;
    if (target < FOG_ANC_MIN) target = FOG_ANC_MIN;
    if (target > FOG_ANC_MAX) target = FOG_ANC_MAX;
    if (!(cur >= FOG_ANC_MIN) || !(cur <= FOG_ANC_MAX)) return target;
    if (!(dt > 0.0f)) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;
    m = FOG_ANC_RATE * dt;
    return target > cur + m ? cur + m : target < cur - m ? cur - m : target;
}
// the curve for this frame: cplx = Complex (its higher top), level / density = the Fog rows, A = the anchor (FogAnchorStep),
// pw = her view depth this frame, pl = 1 when she is found and drawn (her plateau goes in), sinPitch = sin of the camera's
// pitch, k as above. 1 = fog
static int FogCurveMakeA(int cplx, int level, int density, float A, float pw, int pl, float sinPitch, float k, FogCurveT *c)
{
    float top0, v, s, L, Lmin, u99;
    memset(c, 0, sizeof *c);
    if (level <= FOG_OFF || level >= FOG_N || !(k > 0.0f)) return 0;
    if (k > 1.0f) k = 1.0f;
    if (density < 0 || density >= FOGD_N) density = FOGD_DEF;
    top0 = cplx ? FogCplxTop(level) : kFogMaxA[level];
    if (top0 > 0.99f) top0 = 0.99f;
    s = sinPitch == sinPitch ? fabsf(sinPitch) : 0.0f;
    if (s > 1.0f) s = 1.0f;
    c->A = A >= FOG_ANC_MIN && A <= FOG_ANC_MAX ? A : FOG_PW_FALLBACK;
    c->pl = pl && pw > 0.0f && pw < 1e6f;
    c->pw = c->pl ? pw : c->A;
    c->F = FOG_CRV_F0 + FOG_CRV_H * s, c->B = FOG_CRV_B0 + FOG_CRV_H * s;
    c->top = top0 * k;
    v = top0 * kFogVeilK[density];
    if (v > FOG_CRV_VEIL_MAX) v = FOG_CRV_VEIL_MAX;
    c->veil0 = v * k * FogEaseT((c->A - c->F) / FOG_CRV_CLOSE);
    L = kFogCrvL[density] * FogLevelK(level);
    Lmin = (c->top - c->veil0) / FOG_CRV_SLOPE_MAX;
    c->L = L > Lmin ? L : Lmin;
    c->on = 1;
    // fix round 1b: her at or beyond the anchor: the fog in front of and on her capped at the veil, the rise from pw + B
    c->cap = c->pl && c->pw >= c->A;
    c->veil = c->pl && !c->cap ? FogCurveBase(c, c->pw - c->F, 0) : c->veil0;
    if (c->veil > c->veil0) c->veil = c->veil0;
    u99 = c->A - c->F + FOG_CRV_FAR_E * c->L;  // the base curve's 99 % depth (no player); with her: 99 % of the rise behind her
    c->wFar = c->pl ? (c->cap ? c->pw : c->A) + c->B + FOG_CRV_FAR_E * c->L : u99;
    c->aFar = FogCurveAt(c, c->wFar);
    if (c->cap) {  // fix round 1c: vCap's target from her real depth, applied settled (fog.inc rate-limits it: FogCapStep)
        float vc = c->veil0 * (1.0f + FogEaseT((c->pw - FOG_CAP_W0) / FOG_CAP_SPAN));
        const float lim = FOG_CAP_TOPK * c->top;
        if (vc > lim) vc = lim > c->veil0 ? lim : c->veil0;
        c->eT = vc - c->veil0;
        FogCurveApplyCap(c, c->eT);
    }
    return 1;
}
// the settled curve for a fixed depth pw (the anchor on clamp(pw), her plateau at pw; pw 0 / not finite: no player, A 650)
static int FogCurveMake(int cplx, int level, int density, float pw, float sinPitch, float k, FogCurveT *c)
{
    const int ok = pw > 0.0f && pw < 1e6f;
    return FogCurveMakeA(cplx, level, density, FogAnchorStep(0.0f, ok ? pw : 0.0f, 0.0f), pw, ok, sinPitch, k, c);
}
// the slices for curve c: equal steps of the stacked alpha from 0 to aFar (slice i at the depth where the curve reaches
// (i + 0.5) / n of aFar, raising the stack to (i + 1) / n of it), b8 from the transmittance ratio of what the layers before
// really give (as FogRampPlan). half: the GPU ladder's half level. 1 = something to draw
static int FogCurvePlan(const FogCurveT *c, int half, FogPlanT *p)
{
    int i, n;
    float keep = 1.0f;
    const float cap = half ? FOG_CRV_STEP_CAP_HALF : FOG_CRV_STEP_CAP;
    p->n = 0;
    p->start = 0.0f;
    if (!c || !c->on || !(c->aFar > 0.002f)) return 0;
    n = half ? FOG_CRV_N_HALF : FOG_CRV_N;
    if (!half) {
        const int m = (int)ceilf(c->aFar / FOG_CRV_STEP);
        if (m > n) n = m;
    }
    if (n > FOG_SLICES_MAX) n = FOG_SLICES_MAX;
    for (i = 0; i < n; ++i) {
        p->w[i] = FogCurveInv(c, c->aFar * ((float)i + 0.5f) / (float)n) + c->wOff;
        p->a[i] = c->aFar * (float)(i + 1) / (float)n;
    }
    FogLayerAlpha(p->a, n, p->b);
    for (i = 0; i < n; ++i) {
        const float want = keep > 1e-6f ? 1.0f - (1.0f - p->a[i]) / keep : 0.0f;
        const float v = want * 255.0f + 0.5f;
        int b = v < 0.0f ? 0 : v > 255.0f ? 255 : (int)v;
        while (b > 0 && keep * (float)b / 255.0f > cap) --b;  // (FOG_CRV_STEP_CAP / _HALF)
        p->b8[i] = (unsigned char)b;
        keep *= 1.0f - (float)p->b8[i] / 255.0f;
    }
    p->start = p->w[0];
    p->n = n;
    return 1;
}
// In Cutscenes (FOG_CUT_*, the close-up rule): the whole curve and its slices move out so the fog starts no nearer than
// minStart x t (a translation, not a stretch: the curve begins at the camera, so FogCutShift's factor would be huge)
static void FogCurveCutShift(FogCurveT *c, FogPlanT *p, float minStart, float t)
{
    float off;
    int i;
    if (!c->on || p->n <= 0 || !(t > 0.0f) || !(minStart > 0.0f)) return;
    if (t > 1.0f) t = 1.0f;
    off = minStart * t - c->wOff;
    if (!(off > 0.0f)) return;
    c->wOff += off;
    for (i = 0; i < p->n; ++i) p->w[i] += off;
    p->start += off;
}
// Fix round 1 (Codex p1 R4): FogFrame's draw decision as a pure function (fog.inc calls it; test\fog_sim_test.c walks every
// early return with it). k = the eased strength, gpuOff = the GPU ladder's off level. 1 = plan and draw this frame
static int FogFrameDraws(float k, int roomDrawn, int probeState, int gpuOff, int gate)
{
    const int want = gate == FOGG_ENTER ? 0 : gate == FOGG_UNGUESS ? 2 : 1;  // v3.88 G: the probe's state each gate draws with
    return k > 0.0f && roomDrawn && probeState == want && !gpuOff && FogGateDraws(gate);
}

// ---------------------------------------------------------------- v3.88 G: the strength gate (the user: "fog at once", everywhere)
// THE CONTRACT (fog.inc FogFrame calls FogGateStep once a frame, after the gate is known, before anything is planned or drawn):
//  1. k (g_fogK, 0..1) is the only strength; the curve, the lamp plan, the wisps and the lamps' dim take it as a factor.
//  2. FOGG_PAUSE: nothing is drawn and nothing moves (k, cutT, the anchor, the cap, the wind): the frozen picture has the fog.
//  3. The first drawn frame after a pause, a cut-scene, a look-out, Spirit Vision, no play, or in a new room: k = 1 in that frame.
//  4. Only a Fog row turned on in play, the GPU ladder and a room that was not guessed ease in (FOG_EASE_S).
//  5. A cut-scene that begins still eases out (FOGG_PHASE), or its close-up rule cutT blends in (In Cutscenes On).
//  6. m->snap = 1: the camera cut, or the fog starts from nothing: the caller starts its own eased values (anchor, cap) afresh.
//  7. FOGG_ENTER draws as FOGG_ON but knows no hole depth yet; FOGG_UNGUESS keeps the last frame's hole depth while it thins out.
// m: prev = the gate of the last frame, live = the last one that was not a pause, cut = that frame was a cut-scene's
typedef struct { int prev, live, cut, fresh, snap; } FogGateMem;  // fresh: a new room, no frame of it handled yet
#define FOG_GATE_MEM0 { FOGG_NOTPLAY, FOGG_NOTPLAY, 0, 0, 0 }
// no fog is asked for (the row Off, Memo Sketch): why = FOGG_OFF (a row turned on in play eases in) or a reason that starts in full
static void FogGateNone(FogGateMem *m, int why) { m->prev = m->live = why, m->cut = m->fresh = m->snap = 0; }
static int FogStartsFull(int prev, int gate, int fresh)
{
    if ((gate != FOGG_ON && gate != FOGG_ENTER) || prev == FOGG_OFF) return 0;
    return fresh || prev == FOGG_PAUSE || prev == FOGG_PHASE || prev == FOGG_VIEW || prev == FOGG_SPIRIT || prev == FOGG_NOTPLAY ||
           prev == FOGG_R302;
}
// the waiting probe's gate on the guess; the "off in this room" gate while a wrong guess still thins out
static int FogGateGuess(const FogGateMem *m, int gate, int guess, float k)
{
    if (gate == FOGG_PROBEWAIT && guess) return FOGG_ENTER;
    if (gate == FOGG_ROOMOFF && k > 0.0f && (m->prev == FOGG_ENTER || m->prev == FOGG_UNGUESS)) return FOGG_UNGUESS;
    return gate;
}
static void FogGateStep(FogGateMem *m, int gate, int cutOn, int phase, float dt, float *k, float *cutT)
{
    const int cutNow = cutOn && phase == 1 && (gate == FOGG_ON || gate == FOGG_ENTER);
    m->snap = 0;
    if (gate == FOGG_PAUSE) {
        m->prev = gate;
        return;
    }
    if (FogStartsFull(m->prev, gate, m->fresh)) {
        const int same = m->prev == FOGG_PAUSE && !m->fresh && *k > 0.0f && (m->live == FOGG_ON || m->live == FOGG_ENTER);
        *k = 1.0f;
        if (!same) *cutT = cutNow ? 1.0f : 0.0f, m->snap = 1;  // (after a pause over the fog the close-up blend goes on where it stood)
    } else {
        *k = m->fresh && gate == FOGG_PHASE ? 0.0f : FogEase(*k, gate, dt);  // (a room that begins with a cut-scene: no rest of the last room's fog)
    }
    if (!m->snap) {
        if (m->cut && phase == 0) *cutT = 0.0f, m->snap = 1;  // a cut-scene ended: the game puts its own camera back in this frame
        else *cutT = FogCutEase(*cutT, cutNow, dt);
    }
    m->prev = m->live = gate, m->cut = phase == 1, m->fresh = 0;
}
// What each room's depth probe said in this session, so a room known to be flat never gets a guessed fog again, and a known room's
// open walls (no depth) fog right from its first frame. A new room is guessed to have real depth (all but two rooms seen so far
// have it), unless this session has only seen flat ones (a graphics backend without a readable depth).
#define FOG_ROOMS_N 128
typedef struct { unsigned long key; float wallW; int st, closed; } FogRoomT;  // st: 1 real depth, 2 flat / player only
typedef struct { FogRoomT r[FOG_ROOMS_N]; int n, at; unsigned real, flat; } FogRoomsT;
static FogRoomT *FogRoomFind(FogRoomsT *m, unsigned long key)
{
    int i;
    for (i = 0; i < m->n; ++i)
        if (m->r[i].key == key) return &m->r[i];
    return 0;
}
static FogRoomT *FogRoomSay(FogRoomsT *m, unsigned long key, int probeState)  // the probe answered (1 / 2)
{
    FogRoomT *r = FogRoomFind(m, key);
    if (!r) {  // (full: the oldest one goes)
        r = &m->r[m->n < FOG_ROOMS_N ? m->n++ : m->at];
        if (m->n == FOG_ROOMS_N) m->at = (int)(r - m->r + 1) % FOG_ROOMS_N;
        r->key = key, r->wallW = 0.0f, r->closed = 0;
    }
    r->st = probeState;
    if (probeState == 2) ++m->flat;
    else ++m->real;
    return r;
}
static int FogRoomGuess(const FogRoomsT *m, const FogRoomT *r) { return r ? r->st != 2 : m->real || !m->flat; }
#endif
