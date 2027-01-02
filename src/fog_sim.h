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
#include "fogfloor_sim.h"  // v3.91.2 MISTW: FflField, the room's floors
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
#define FOG_SLICES_MAX 36     // v3.84.1 CORE (was 24; v3.84 FIX1 F10 16 -> 24); v3.89 FA: the curve plan's 32 .. 35 slices + the closing slice's own slot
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
    unsigned char n8[FOG_SLICES_MAX];  // v3.89 FA: ... of a noise fog (its mean divided out: FogCurvePlan)
    float jc[FOG_SLICES_MAX], js[FOG_SLICES_MAX];        // v3.89 FA2: slice i's own share of the two small bends (FogRayJit)
    float y[FOG_SLICES_MAX];     // v3.89 FA: the curve's alpha where slice i stands
    int shut;                    // v3.89 FA: the closing slice (-1: none)
    float start;                 // the first slice's depth (after the player guard)
    int nz0, nz1;                // v3.89 FB: slices nz0 .. nz1 - 1 carry the noise of a noise fog, the others are even (FogCurvePlanN)
    float nh, q;                 // v3.90 FOG: Low Mist's plan (FogMistPlan): how many layers its thin haze takes, what one of them lets through; nh 0: not that plan
} FogPlanT;

// the smooth rise of the ramp, t in 0..1 -> 0..1 (smoothstep: a soft start and a soft top, so no band edge stands out)
static __forceinline float FogEaseT(float t)  // (v3.89 FA2: + __forceinline: the sheets ask it for every layer at every vertex)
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
            p->b8[i] = p->n8[i] = (unsigned char)(v < 0.0f ? 0 : v > 255.0f ? 255 : (int)v), p->y[i] = p->a[i];
            keep *= 1.0f - (float)p->b8[i] / 255.0f;
        }
    }
    p->n = n, p->shut = -1;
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
// the world tints (PROPOSAL P5): by gGame.stage [0xFD5A90]. 1 / 0x0A are Room 302 (no fog in its first-person play, D12; v3.102.0 SC302: its cutscenes with In Cutscenes On:
// the tint is never drawn there; kept for completeness), 2 Subway, 3 Forest, 4 Water Prison, 5 Building, 6 Apartment,
// 7 Hospital; any other stage (8 and up: not mapped yet) neutral grey.
static unsigned FogWorldRgb(unsigned stage)
{
    switch (stage) {
    case 1: case 0x0A: return 0x6E6E6Eu;  // Room 302: almost none (its cutscenes only: D12, v3.102.0 SC302)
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
#define FOG_NOISE_MEAN 0.766f        // v3.89 FA: the mean of the two stages' product (FogNoiseFill; the test measures it): divided out of every layer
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
        if (w > p->w[i]) keep *= 1.0f - (float)p->n8[i] / 255.0f * (i == p->shut ? 1.0f : m);  // v3.89 FA: n8; the closing slice is flat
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
// v3.89 FA: a slice of the fog (iw = 1 / its view depth). One beyond the far plane still covers what has no depth at all (the sky, the
// void: 0 in SH4's reversed depth), or they would shine through; one before the near plane covers everything
#define FOG_Z_SKY 2e-5f
// v3.91.2 EDGE: the end of the drawn world, in the rooms under the open sky (kFogSky; the Forest has a painted
// backdrop all round, every room not listed is closed: nothing changes there). The sky is no thing: it is the colour the game clears the
// picture to, and it is the room's own fog colour. So that what lies far off comes out as the sky beside it, whatever the fog:
//  1. the sky takes every slice (it stood at "the room's far wall", which the entry's one probe had measured on the near walls);
//  2. slices from w0 on are drawn nearer, the farthest at w1 (FogEndIw): what lies beyond w1 has all of the fog too;
//  3. under our fog things fade to the sky's colour from w0 to w1 (FOG_END_N layers): the game's own fog leaves 27 % of them and more.
#define FOG_END_N 16
typedef struct { unsigned char stage, room; float w0, w1; } FogSkyT;
static const FogSkyT kFogSky[] = {
    { 4, 0x1F, 4500.0f, 9000.0f },                                     // the Water Prison's outside: the water ends about 14000 off
    { 4, 0x21, 2500.0f, 5000.0f }, { 4, 0x28, 2500.0f, 5000.0f },      // its roof, the foot of the outer stairs
    { 5, 0x01, 2500.0f, 5000.0f }, { 5, 0x02, 2500.0f, 5000.0f }, { 5, 0x03, 2500.0f, 5000.0f }, { 5, 0x04, 2500.0f, 5000.0f },  // the Building World
    { 5, 0x05, 2500.0f, 5000.0f }, { 5, 0x06, 2500.0f, 5000.0f }, { 5, 0x0A, 2500.0f, 5000.0f }, { 5, 0x12, 2500.0f, 5000.0f },
    { 5, 0x13, 2500.0f, 5000.0f }, { 5, 0x14, 2500.0f, 5000.0f }, { 5, 0x15, 2500.0f, 5000.0f },
    // rooms with walls that stand in a black void (no ceiling, no far side): 1 alone. w0 = w1 = no wall, floor or stair fades: it is the longest
    // line of sight to any of them, measured from 1200 places a room (NOTES_EDGE.md), rounded up
    // v3.100.0 TWEAK: nine rows of stage 3 stood here, meant for the Subway (stage 2): a wrong number; no effect in the Forest, worse in the Subway
    { 7, 0x20, 13000.0f, 13000.0f }, { 11, 0x03, 5000.0f, 5000.0f },                                // the Hospital's corridor, the spiral stairs
    { 6, 0x05, 2200.0f, 2200.0f }, { 6, 0x06, 3200.0f, 3200.0f }, { 6, 0x0A, 3200.0f, 3200.0f }, { 6, 0x16, 3200.0f, 3200.0f },  // no ceiling drawn
    { 8, 0x06, 3200.0f, 3200.0f }, { 8, 0x0A, 3200.0f, 3200.0f }, { 8, 0x0F, 3200.0f, 3200.0f } };
// this frame's: w1 0 = none (a closed room, the fog Off); rgb: the sky as it is cleared, dark: the Darkness's share of a fog's colour (1:
// none), k: how much of it is there (the fog's own coming and going)
static struct { float w0, w1, k, dark; unsigned rgb; int sunk; float air; int hole; } g_fogEnd;  // v3.91.3 SKY: sunk: the sky has the Darkness's share already (dark_sky.inc)
// v3.95.1 MIST: hole: a closed room whose walls all have their depth: a pixel without is a gap with nothing behind it (FogRayVoid; w1 may be 0)
// v3.93.1 MIST: air: 0 .. 1, the game's drifting motes and its veil (0x437D40) are taken off the sky. They are drawn before our fog, over near, far and sky alike;
// what goes over to the sky's colour far off loses them, the sky kept them, and so the water of 4:1F ended in a line, 4 to 9 levels from a mottled sky. So a few
// levels are taken off the sky (no more: a lamp's glow and sparks lie there too, and stay) and its own colour is the least there: what differs from it by less
// than that is the sky's colour again, bright or black, by day and in the Darkness
#define FOG_END_AIR 6
static const FogSkyT *FogSkyOf(unsigned stage, unsigned room)
{
    int i;
    for (i = 0; i < (int)(sizeof kFogSky / sizeof kFogSky[0]); ++i)
        if (kFogSky[i].stage == stage && kFogSky[i].room == room) return &kFogSky[i];
    return NULL;
}
static __forceinline float FogEndIw(float iw)
{
    const float d = g_fogEnd.w1 - g_fogEnd.w0;
    float x;
    if (!(d > 0.0f) || iw * g_fogEnd.w0 >= 1.0f) return iw;
    if (!(iw > 1e-9f)) return 1.0f / g_fogEnd.w1;
    x = (1.0f / iw - g_fogEnd.w0) / d;
    return 1.0f / (g_fogEnd.w0 + d * x / (1.0f + x));
}
// layer i's view depth and alpha (0 .. 255): together an even S from nothing before w0 to all (x k) at w1
static float FogEndLayer(int i, unsigned char *b8)
{
    const float t = (float)(i + 1) / (float)FOG_END_N, s = (float)i / (float)FOG_END_N, k = g_fogEnd.k < 1.0f ? g_fogEnd.k : 1.0f;
    const float a = k * t * t * (3.0f - 2.0f * t), b = k * s * s * (3.0f - 2.0f * s);
    *b8 = (unsigned char)(b < 1.0f ? 255.0f * (a - b) / (1.0f - b) + 0.5f : 255.0f);
    return g_fogEnd.w0 + (g_fogEnd.w1 - g_fogEnd.w0) * t;
}
// 4. Low Mist's layer: with the sky behind it, it would end in a hard line at the horizon and lie on the far end of the ground alone. What a
// ray finds of it where it enters the layer (view depth d, the eye h above the layer): all of it well before w1, none from w1 on; softly:
// over FOG_END_SLOPE of the ray's slope (a tenth of the picture's height and more). 1 where there is no sky
#define FOG_END_SLOPE 0.10f
static float FogEndMist(float d, float h)
{
    float t;
    if (!(g_fogEnd.w1 > g_fogEnd.w0) || !(d > 1.0f)) return 1.0f;
    t = (1.0f / d - 1.0f / g_fogEnd.w1) * h / FOG_END_SLOPE, t = t < 0.0f ? 0.0f : t < 1.0f ? t : 1.0f;
    return 1.0f + g_fogEnd.k * (t * t * (3.0f - 2.0f * t) - 1.0f);
}
static float FogSliceZ(float iw, float p22, float p32)
{
    const float z = p22 + p32 * FogEndIw(iw);  // v3.91.2 EDGE
    return z > FOG_Z_SKY ? (z < 0.9999f ? z : 0.9999f) : FOG_Z_SKY;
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
enum { FOGT_NONE, FOGT_PLAYER, FOGT_HOLES, FOGT_BOTH, FOGT_VOID };  // (v3.91.2 JOIN: VOID: EQUAL the holes' code: the sky or the void alone)
     // NONE: no test; PLAYER / HOLES: NOTEQUAL that code; BOTH: EQUAL 0
static int FogSliceTest(float sw, int mask, float backW, float pw, int holes, float holeW)
{
    const int pl = mask && sw < backW && !(sw < pw * FOG_M_KEEP_K);
    const int ho = holes && sw > holeW;
    return pl && ho ? FOGT_BOTH : pl ? FOGT_PLAYER : ho ? FOGT_HOLES : FOGT_NONE;
}
// the depth the holes fog to: wallW = the room's far wall (DofHoleWallW; 0 = no estimate); guard = v3.81's closed-room guard
// (DofFogHoleGuard). No estimate: a closed room keeps v3.81's unfogged holes (0: every slice skips them), elsewhere the holes
// pass every slice (as v3.83: 1e30)
// v3.89 FA: a closed room with no estimate: its no-depth walls are taken to stand FOG_HOLE_GUESS behind her (were left unfogged: a bright
// hole in a heavy fog)
#define FOG_HOLE_ALL 1e30f
#define FOG_HOLE_GUESS 1400.0f
#define FOG_PW_FALLBACK 650.0f
static float FogHoleW(float wallW, int guard, float pw)
{
    if (wallW > 0.0f && wallW == wallW) return wallW;
    return guard ? (pw > 0.0f && pw < 1e6f ? pw : FOG_PW_FALLBACK) + FOG_HOLE_GUESS : FOG_HOLE_ALL;
}

// ---------------------------------------------------------------- v3.84 CPLX / v3.89 FA: Ground Fog ([ScreenEffects] FogGround)
// The fog lies on the floor round her. v3.84 multiplied each slice's alpha by its height (floor x 2, above x 0.6): it thinned the fog
// above, and hid the floor only where the slices were heavy already. v3.89 (the user: "I can easily see the ground"): a layer of fog
// of its own that only ever ADDS: at0 of the floor hidden at her feet, far_ from reachM metres of her on, at any Density, thinning
// out smoothly up to the height H (no line on a wall, a stair or a ramp). It costs no layer: the SAME slices are bent (FogSheetMake):
// each one is a surface behind which the ray has the slice's share of distance fog AND floor fog together, so the steps stay equal
// and small everywhere: upright planes above the layer, level sheets over the floor inside it. The rays come from the game's view and
// projection matrices (0xF4E720 / 0xF4E760, the reads Complex already makes); the floor is her feet (0x10A0F60).
// Fails closed: no usable matrices, or the matrices disagree with depth of field's view depth of her feet or with where her
// feet are drawn (FogGroundSetup): the fog draws as Ground Fog Off that frame.
enum { FOG_GR_OFF, FOG_GR_LOW, FOG_GR_HIGH, FOG_GR_N };
static const char *const kFogGrName[FOG_GR_N] = { "Off", "Low", "High" };
#define FOG_GR_DEF FOG_GR_LOW
// v3.84 FIX1 (F3): Ground Fog's factor applies only outside cut-scenes (phase = 0xFD5C20; 1 = a cut-scene): its floor is the
// controlled body's feet, which a cut-scene may park or hide elsewhere, so in a cut-scene the factor is 1 (Ground Fog Off)
static int FogGroundPhaseOk(int phase) { return phase != 1; }
#define FOG_METRE 188.0f              // v3.89 FA: view units a metre (Henry 330 = 1.75 m)
#define FOG_GR_DEPTH_TOL 0.06f        // her feet's view depth from V vs depth of field's: within 6 % (+ 4 units)
#define FOG_GR_FIG_TOL 0.05f          // her feet's screen height from V / P vs DofPlayer's: within 5 % of the view
#define FOG_GR_HEAD 170.0f            // her figure's height (dof.inc DOF_FIG_H): which world way is up
#define FOG_GR_PIT 200.0f             // v3.89 FA: below her floor (stairs down, a pit) what is left falls by 63 % every this many units
typedef struct { float at0, far_, reachM, H, lo, open; } FogFloorT;  // (v3.91 STAIRS: open: under the floor nothing more is hidden than on it by this share: 0 a pit, 1 a stairwell)  // hidden at her feet, hidden from reachM metres on, the layer's height; v3.89 FB: in full up to lo
static const FogFloorT kFogFloor[FOG_GR_N] = { { 0.0f, 0.0f, 1.0f, 1.0f, 0.0f }, { 0.15f, 0.97f, 5.0f, 90.0f, 0.0f }, { 0.35f, 0.97f, 2.0f, 150.0f, 0.0f } };  // (0.97: at least 95 % behind the drawn steps)
// v3.89 FA2: the fog's front wavers (FogWaveSetup, FogRayWave)
typedef struct {
    int on;                          // 0: the front is a plane, as FogCurveAt says
    float e[3], m[3][3];             // the eye, and what one unit of view x, y, z is, in metres of the world
    float amp, r0, back;             // how far the front moves; the share of it straight behind her; her span behind (0 beside her)
    float b, w95;                    // the front, and the depth from which nothing moves (the 95 % distance)
    float hx, pw;                    // her screen direction x / z, her depth (0: nobody to spare)
    int self;                        // the camera is her eyes: the front stays where it is, only the ramp behind it moves
    float ph[3];                     // the drift's phases
} FogWaveT;
typedef struct {
    int level;                       // FOG_GR_*
    float d[3];                      // the world's y axis in view space / its length squared (a view offset's world y = o . d)
    float c;                         // the camera's world y
    float floorY;                    // her feet's world y
    float up;                        // +1: world y grows downward (SH4), so height = (floorY - y) x up
    float p0, p5;                    // P[0] / P[11], P[5] / P[11] (FogHorizon's convention: screen y = 0.5 - 0.5 ndc y)
    float vx, vy, vw, vh;            // the game's viewport on the target, pixels (set by the caller)
    FogFloorT fl;                    // v3.89 FA: the layer (FogGroundFloor: kFogFloor[level]; a fog type puts its own after the setup)
    float f[3], s;                   // v3.89 FA: her feet in view space, view units a world unit
    FogWaveT wv;                     // v3.89 FA2 (set by the caller after the setup)
    float upK, upW;                  // v3.89 FB: x this much thicker overhead (0 / 1: not), judged where the ray is at this view depth (set by the caller)
    // v3.91 MIST: a low eye (FogGroundFloor). in: the eye is inside the layer; bS, bR, bN: 0 .. 1, how much of the three rules below holds; wr: FOG_LOW_RAMP's depth
    int in;
    float bS, bR, bN, wr;
    float iwc;                       // ... and 1 / the depth up to which the slices are shared out (0: as far as the ray goes)
    // v3.91.2 MISTW (fogfield_sim.h FogGroundField): the room's own layers (NULL: one plane, as above); ex, dx: the eye's world x, z and what a view offset adds;
    // eyeY, eyeK: the floor under the eye, how much mist lies there; tol: a floor this near floorY is hers
    const FflField *fld, *fldV;  // (JOIN: fldV: the map in front of the sky or the void, NULL: none there; sky: 1 = this is the sheet for those pixels)
    int sky;
    float voidW;                     // v3.95.1 MIST: > 0: pixels with nothing behind them: the haze as for a wall this far off (FogRayVoid)
    float ex[2], dx[2][3], eyeY, eyeK, tol, feetY;
    float cutH;  // > 0: she is on an upper floor, this far under the eye: Low Mist's slices are shared out over it and under it apart (FogFieldShare)
    float fd, open;                  // v3.91 STAIRS (FogGroundPlace): faded out by this (0: all there); the layer has another floor under it (FogFloorT.open)
} FogGroundT;
static int FogFin(float x) { return x == x && fabsf(x) < 1e30f; }
// the share of what lies at height h that the layer hides where the floor below it is hidden by tot
static __forceinline float FogFloorHide(const FogFloorT *fl, float tot, float h)
{
    if (!(tot > 0.0f) || h != h || h >= fl->H) return 0.0f;
    if (h >= 0.0f) return tot * (1.0f - FogEaseT((h - fl->lo) / (fl->H - fl->lo)));  // v3.89 FB: + lo
    if (fl->open > 0.0f) return tot + (1.0f - fl->open) * (1.0f - tot) * (1.0f - expf(h / FOG_GR_PIT));  // v3.91 STAIRS
    return 1.0f - (1.0f - tot) * expf(h / FOG_GR_PIT);
}
// v3.89 FA: puts a layer into g.
// v3.91 MIST: until now the eye had to stay above the layer: a low camera pressed it down to 0.6 of the eye's height, near the floor to a flat bright
// sheet with a hard edge. The layer keeps its height now, and the eye may go down into it. On a ray that leads down nothing else is new: a point is
// hidden by its height and its distance. On a ray that leads up and out again the fog it has passed stays in front of what lies behind
// (FogRayHide: the most there was on the way). Three rules make a body of it, none of them holds for an eye at or above the old limit:
// bS the fog gathers over a longer way behind her on rays that do not end on the floor soon (thicker with distance, and the height of the mist on
// walls up to FOG_LOW_SPAN behind her is its real one); bR it begins softly at the eye; bN Ground Fog too leaves her clear (FogFloorNear).
#define FOG_GR_EYE_K 0.6f             // the old limit: the eye this much ...
#define FOG_GR_EYE_H 120.0f           // ... and at least this high over the floor: the frame of v3.90, to the bit
#define FOG_LOW_SPAN 1200.0f          // bS: the way behind her, units
#define FOG_LOW_RAMP 0.8f             // bR: up to this share of her own depth
#define FOG_LOW_FAR 6000.0f           // the slices are shared out up to here: just under the horizon a ray goes on for ever, the one over it leaves the layer at once
#define FOG_LOW_OUT 700.0f            // a ray that leaves the layer upward after less way than this has less of it: the ceiling stays clear
#define FOG_LOW_ROW 1500.0f           // the grid's rows stand closest where the floor is farther off than this
#define FOG_LOW_LONG 3000.0f          // an eye not far above the layer: a ray whose floor is farther off than this takes FogRayTab's finer steps
#define FOG_LOW_UNDER 80.0f           // an eye under the floor: gone this far down
static void FogGroundFloor(FogGroundT *g, const FogFloorT *fl)
{
    const float h0 = ((g->fld ? g->eyeY : g->floorY) - g->c) * g->up;  // v3.91.2 MISTW: the floor under the eye
    g->fl = *fl, g->in = 0, g->bS = g->bR = g->bN = g->iwc = 0.0f, g->wr = 1.0f;
    if (!(fl->far_ > 0.0f)) {  // (no layer: as it was)
        const float k = FogEaseT(h0 / FOG_GR_EYE_H);
        g->fl.at0 *= k;
        if (!(g->fl.H < FOG_GR_EYE_K * h0)) g->fl.H = h0 > 0.0f ? FOG_GR_EYE_K * h0 + 0.01f : 0.01f, g->fl.lo *= g->fl.H / fl->H;  // v3.89 FB: + lo
    } else if (!(fl->H < FOG_GR_EYE_K * h0) || h0 < FOG_GR_EYE_H) {  // v3.91 MIST
        const float H = fl->H, lim = H / FOG_GR_EYE_K > FOG_GR_EYE_H ? H / FOG_GR_EYE_K : FOG_GR_EYE_H;
        g->in = h0 < H;
        g->bS = 1.0f - FogEaseT((h0 - 0.5f * H) / (0.4f * H));
        g->bR = 1.0f - FogEaseT((h0 - 0.7f * H) / (0.3f * H));
        g->bN = 1.0f - FogEaseT((h0 - 0.5f * H) / (0.5f * H));
        g->iwc = (1.0f - FogEaseT((h0 - H) / (lim - H))) / (FOG_LOW_FAR * g->s);
        g->wr = FOG_LOW_RAMP * g->f[2] > 100.0f * g->s ? FOG_LOW_RAMP * g->f[2] : 100.0f * g->s;
        if (h0 < 0.0f) g->fl.at0 *= FogEaseT(1.0f + h0 / FOG_LOW_UNDER), g->fl.far_ *= FogEaseT(1.0f + h0 / FOG_LOW_UNDER);
    }
    if (g->fld) {  // v3.91.2 MISTW: it lies where it lies: no change from floor to floor
        g->in = g->in && g->eyeK > 0.02f, g->bS *= g->eyeK, g->bR *= g->eyeK, g->bN *= g->eyeK, g->fl.open = g->fld->open ? 1.0f : 0.0f;
        return;
    }
    if (g->fd > 0.0f) g->fl.at0 *= 1.0f - g->fd, g->fl.far_ *= 1.0f - g->fd;  // v3.91 STAIRS
    g->fl.open = g->fd > g->open ? g->fd : g->open;
}
// v3.91 STAIRS: the layer onto its own floor (world height y, fogfloor_sim.h), after FogGroundSetup has checked the matrices with her feet.
// k: its strength while it changes from one floor to another; open: there is another floor under it. y = her feet, k 1, open 0: nothing changes
static void FogGroundPlace(FogGroundT *g, float y, float k, int open)
{
    const FogFloorT fl = kFogFloor[g->level > FOG_GR_OFF && g->level < FOG_GR_N ? g->level : FOG_GR_OFF];
    if (!FogFin(y)) return;
    g->floorY = y, g->fd = k >= 1.0f ? 0.0f : k > 0.0f ? 1.0f - k : 1.0f, g->open = open ? 1.0f : 0.0f;
    FogGroundFloor(g, &fl);
}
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
    for (i = 0; i < 2; ++i) {  // v3.91.2 MISTW
        const float *const a = V + 8 * i;
        g->dx[i][0] = a[0] / s2, g->dx[i][1] = a[1] / s2, g->dx[i][2] = a[2] / s2, g->ex[i] = -(V[12] * a[0] + V[13] * a[1] + V[14] * a[2]) / s2;
    }
    g->floorY = g->feetY = feet[1];
    g->p0 = P[0] / P[11], g->p5 = P[5] / P[11];
    g->s = sqrtf(s2);  // v3.89 FA
    vz = feet[0] * V[2] + feet[1] * V[6] + feet[2] * V[10] + V[14];
    vy = feet[0] * V[1] + feet[1] * V[5] + feet[2] * V[9] + V[13];
    g->f[0] = feet[0] * V[0] + feet[1] * V[4] + feet[2] * V[8] + V[12], g->f[1] = vy, g->f[2] = vz;  // v3.89 FA
    if (!(vz > 1.0f) || !(fabsf(vz * fabsf(P[11]) - pw) <= FOG_GR_DEPTH_TOL * pw + 4.0f)) return 0;  // V's translation / scale checked
    // which world way is up: the head end (feet y -+ 170) that lands higher on the screen
    vzA = vz - FOG_GR_HEAD * V[6], vyA = vy - FOG_GR_HEAD * V[5];
    vzB = vz + FOG_GR_HEAD * V[6], vyB = vy + FOG_GR_HEAD * V[5];
    if (!(vzA > 1.0f) && !(vzB > 1.0f)) return 0;
    g->up = !(vzB > 1.0f) || (vzA > 1.0f && FogGroundScrY(vyA, vzA, g->p5) < FogGroundScrY(vyB, vzB, g->p5)) ? 1.0f : -1.0f;
    FogGroundFloor(g, &kFogFloor[level]);  // v3.89 FA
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
#define FOG_UP_H0 60.0f               // v3.89 FB: the thicker air overhead (a fog type's) begins this high over her floor ...
#define FOG_UP_H1 330.0f              // ... and is full here
// v3.89 FA: the ray through (xf, yf) of the view: at view depth w it is h0 - m w above her floor; tot = what the layer hides of the
// floor point it would meet (by that point's distance from her)
#define FOG_FLD_N 64
typedef struct { float h0, m, tot; float s0, s1, j0, j1, af, kz, fd, S, w1, p1, w2, sh; int fn, pit; float wf, fw[FOG_FLD_N], fa[FOG_FLD_N]; } FogRayT;  // (v3.91.2 MISTW: fn > 0: what the room's layers hide, by depth; wf: the floor it meets; pit: the lowest one)
  // (v3.89 FA2: s0 .. j1: FogRayWave; 0 = an even front; af: FogRayDepths; FB: kz: the fog behind her is this much thicker on this ray)
static void FogRayPeaks(const FogGroundT *g, FogRayT *r);  // v3.91 MIST
static void FogFieldRay(const FogGroundT *g, float xr, float yr, FogRayT *r);  // v3.91.2 MISTW
#define FOG_GR_NEAR 300.0f
static __forceinline float FogNearSpan(const FogGroundT *g)
{
    const float far_ = 0.8f * g->fl.reachM * FOG_METRE;
    return (far_ < FOG_GR_NEAR ? far_ : FOG_GR_NEAR) * g->s;
}
// v3.91 MIST: the way behind her over which the fog gathers for a low eye (FOG_LOW_SPAN), and what a ray that leads out of the layer keeps (m: its slope)
static __forceinline float FogLowSpan(const FogGroundT *g)
{
    const float S = FogNearSpan(g), L = FOG_LOW_SPAN * g->s;
    return g->bS > 0.0f && L > S ? S + g->bS * (L - S) : S;
}
static __forceinline float FogLowOut(const FogGroundT *g, float h0, float m)
{
    return g->in && m < -1e-6f ? FogEaseT((g->fl.H - h0) / (-m * FOG_LOW_OUT * g->s)) : 1.0f;
}
static void FogRayMake(const FogGroundT *g, float xf, float yf, FogRayT *r)
{
    const float xr = (2.0f * xf - 1.0f) / g->p0, yr = (1.0f - 2.0f * yf) / g->p5;
    float t = 1.0f;
    r->s0 = r->s1 = r->j0 = r->j1 = 0.0f, r->af = -1.0f, r->fd = g->fd;  // (v3.91 STAIRS: + fd)
    r->h0 = (g->floorY - g->c) * g->up, r->m = (xr * g->d[0] + yr * g->d[1] + g->d[2]) * g->up;
    if (r->h0 > 0.0f && r->m > 1e-6f) {
        const float w = r->h0 / r->m, x = w * xr - g->f[0], y = w * yr - g->f[1], z = w - g->f[2];
        t = sqrtf(x * x + y * y + z * z) / (g->s * g->fl.reachM * FOG_METRE);
        if (!(t < 1.0f)) t = 1.0f;  // (NaN: far)
    }
    r->tot = g->fl.at0 + (g->fl.far_ - g->fl.at0) * FogEaseT(t);
    r->S = FogLowSpan(g), r->w1 = r->w2 = r->p1 = 0.0f, r->sh = FogLowOut(g, r->h0, r->m);  // v3.91 MIST
    r->fn = 0;
    if (g->fld && g->fl.far_ > 0.0f) FogFieldRay(g, xr, yr, r);  // v3.91.2 MISTW
    if (!r->fn && g->in && !(r->m > 1e-6f)) FogRayPeaks(g, r);
    r->kz = g->upK > 1.0f ? 1.0f + (g->upK - 1.0f) * FogEaseT((r->h0 - r->m * g->upW - FOG_UP_H0) / (FOG_UP_H1 - FOG_UP_H0)) : 1.0f;  // v3.89 FB
}
// v3.89 FB: a kind of fog's layer (lo > 0) gathers behind her: up to her own depth nothing is hidden more than her feet are, so her legs never
// vanish in what lies beyond them; in full FOG_GR_NEAR units (at most 0.8 of its reach) further on
static __forceinline float FogFloorNearS(const FogGroundT *g, float tot, float w, float span)  // (v3.91 MIST: + span)
{
    const float nk = g->fl.open > g->bN ? g->fl.open : g->bN;
    if (!(g->fl.lo > 0.0f) && nk > 0.0f && tot > g->fl.at0)  // v3.91 STAIRS: Ground Fog over a stairwell: she never walks down behind it; MIST: + a low eye
        return tot - (tot - g->fl.at0) * (1.0f - FogEaseT((w - g->f[2]) / span)) * nk;
    return g->fl.lo > 0.0f && tot > g->fl.at0 ? g->fl.at0 + (tot - g->fl.at0) * FogEaseT((w - g->f[2]) / span) : tot;
}
static __forceinline float FogFloorNear(const FogGroundT *g, float tot, float w) { return FogFloorNearS(g, tot, w, FogNearSpan(g)); }
#include "fogfield_sim.h"  // v3.91.2 MISTW
// what the layer hides of a point at view depth w by its height and distance alone
static __forceinline float FogRayPoint(const FogGroundT *g, const FogRayT *r, float w)
{
    float h = r->h0 - r->m * w, a;
    if (g->in && h < 0.0f && !(r->h0 > 0.0f)) h = 0.0f;  // (an eye under the floor: no pit in front of it)
    a = FogFloorHide(&g->fl, FogFloorNearS(g, r->tot, w, r->S), h) * r->sh;
    return g->bR > 0.0f ? a * (1.0f - g->bR * (1.0f - FogEaseT(w / g->wr))) : a;
}
// v3.91 MIST: a ray that leads up out of the layer: where the fog on it is thickest: before her depth (w1, p1) and behind it (w2)
static void FogRayPeaks(const FogGroundT *g, FogRayT *r)
{
    const float wx = r->m < -1e-6f ? (g->fl.H - r->h0) / -r->m : 1e9f;
    int k, i;
    for (k = 0; k < 2; ++k) {
        float a = k ? g->f[2] : 0.0f, b = k ? g->f[2] + r->S : g->f[2], best = 0.0f, bw = a, st;
        b = b < wx ? b : wx;
        if (!(b > a)) { if (k) r->w2 = r->w1; continue; }
        st = (b - a) / 6.0f;
        for (i = 0; i <= 6; ++i) {
            const float w = a + st * (float)i, y = FogRayPoint(g, r, w);
            if (y > best) best = y, bw = w;
        }
        for (i = 0; i < 5; ++i) {  // closer: halve the step round the best one
            float y;
            st *= 0.5f;
            if (bw - st >= a && (y = FogRayPoint(g, r, bw - st)) > best) best = y, bw -= st;
            else if (bw + st <= b && (y = FogRayPoint(g, r, bw + st)) > best) best = y, bw += st;
        }
        if (k) r->w2 = bw;
        else r->w1 = bw, r->p1 = best;
    }
}
// what the layer hides of the point at view depth w on the ray
static __forceinline float FogRayHide(const FogGroundT *g, const FogRayT *r, float w)
{
    if (r->fn) return FogFieldHide(g, r, w);  // v3.91.2 MISTW
    if (g->in && !(r->m > 1e-6f)) {  // v3.91 MIST: the most there was on the way
        float a;
        if (w <= r->w1) return FogRayPoint(g, r, w);
        if (!(w > g->f[2]) || !(r->w2 > r->w1)) return r->p1;
        a = FogRayPoint(g, r, w < r->w2 ? w : r->w2);
        return a > r->p1 ? a : r->p1;
    }
    return FogRayPoint(g, r, w);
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
// v3.102.0 SC302: Room 302 has no fog in its first-person view (D12), but that rule also took its cutscenes, whatever In Cutscenes said. A shot from
// outside follows In Cutscenes now as in every room. Still first person: a camera the game sets itself (the way to a peephole, codeCam) and one
// at the player's place, at: a head's width beside it (level distance; the player is 170 tall). A place that is no number counts as first person
#define FOG_EYES_R 60.0f
static int FogEyesShot(int codeCam, const float eye[3], const float at[3])
{
    const float x = eye[0] - at[0], z = eye[2] - at[2];
    return codeCam || !(x * x + z * z > FOG_EYES_R * FOG_EYES_R);
}
// FogGate's room302; was: the last picture's, kept while an overlay stands (phase 2: the fog of the scene behind it stands too)
static int FogR302Step(int was, int room302, int phase, int cutOn, int eyes)
{
    if (!room302) return 0;
    if (phase == 2) return was;
    return !(phase == 1 && cutOn && !eyes);
}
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
// ---------------------------------------------------------------- v3.89 FA: THE FOG'S WEIGHT, one owner
// The user (v3.88's notes, points 6 .. 8): Fog Density alone says how much the fog hides, lights and far shadows never shine through a
// heavy fog, and "you cannot see past a meter or two" at Ultra. Everything that asks "how much is left at view depth w" asks FogCurveAt:
// the slices (FogCurvePlan), the lamps' glow, Item Shine, the scene sprites, the wisps, the previews. pw = her view depth, so the
// distances are counted from HER, whatever the camera does:
//     0 < w < pw - F:  a = veil x (1 - (1 - w / (pw - F)) ^ 1.4)   (from the camera on: the floor before her is hazy already)
//     .. b:            a = veil                                (flat across her: b = pw + B, her back and hair)
//     w > b:           a = top - (top - veil) x exp(-(w - b) / L)   95 % of the top at pw + kFogW95 metres
//     w >= wFar:       a = top                                  (FOG_SHUT: the closing slice: beyond it nothing is left)
// top = the ceiling x k (1 in play: nothing is left; a vision, an eased strength and In Cutscenes scale it and the veil alike).
// In first person pw is about 0 (looking down at her own legs: their depth): no veil, clear up to FOG_CRV_CLEAR (her hands), then the
// same rise from the camera. A camera at her shoulder has almost no veil (FOG_CRV_CLOSE).
// ---- THE TUNING TABLE
enum { FOGW_LOW, FOGW_MEDIUM, FOGW_HIGH, FOGW_ULTRA, FOGW_N };
static const char *const kFogWName[FOGW_N] = { "Low", "Medium", "High", "Ultra" };
static const float kFogW95[FOGW_N] = { 25.0f, 10.0f, 4.5f, 1.5f };    // metres beyond her where 95 % is hidden (the user's cards)
static const float kFogWVeil[FOGW_N] = { 0.05f, 0.10f, 0.17f, 0.25f };  // the fog on her: at Ultra three quarters of her are left
#define FOG_VEIL_MAX      0.25f    // ... it doubles from 900 to 2000 units away (the user's card "Fog grows with distance"), never past this
#define FOG_VEIL_W0       900.0f
#define FOG_VEIL_SPAN     1100.0f
#define FOG_SHUT          0.992f   // the curve's share of the top where the closing slice stands (a step of 0.8 %)
#define FOG_CRV_N         32       // ordinary slices at full quality, at least; with a heavy fog up to FOG_SLICES_MAX - 1 (FOG_CRV_STEP)
#define FOG_CRV_N_HALF    23       // on the GPU ladder's half level (BGG_HALF or worse)
#define FOG_CRV_STEP      0.0285f  // the largest planned step at full quality
#define FOG_CRV_STEP_CAP  0.0299f  // no drawn (8-bit) step above this: a layer alpha rounded up past it is taken one lower
#define FOG_CRV_STEP_CAP_HALF 0.0449f
#define FOG_CRV_NEAR_P    1.4f     // the near rise's power (v3.89 FA2: 62 % of her veil half way to her; was a late, smooth rise: 35 %)
#ifndef FOG_JIT_F
#define FOG_JIT_F         2.5f     // v3.89 FA2: the layers' own small bends (FogRayJit): how fine, and how far in layers
#define FOG_JIT_A         0.42f
#define FOG_SOFT          2.5f     // ... a layer fades out over this many layers' distance before it meets her floor (beyond it: half of that)
#endif
#define FOG_CRV_CLOSE     300.0f   // the veil fades in over this much room between the camera and her front
#define FOG_CRV_CLEAR     130.0f   // first person: clear up to here (her arms, a held weapon)
#define FOG_CRV_F0        100.0f   // her span in front: 60 (her body) + 40 (arms, a held weapon) ...
#define FOG_CRV_B0        40.0f    // ... behind: her back and hair
#define FOG_CRV_H         165.0f   // ... both + this x |sin pitch| (half her figure, seen at a slant)
#define FOG_CRV_BMAX      0.4f     // ... behind: at most this share of the 95 % distance (Ultra from high above)
// (FOG_PW_FALLBACK 650, above FogHoleW: she is not found (missing, hidden, a cut-scene that shows no one): she is taken to stand there ...
#define FOG_ANC_RATE      60.0f    // ... , reached from her last place at this many units a second
#define FOG_SELF_R        130.0f   // the camera is her eyes: within this of her, level, ...
#define FOG_SELF_H0       120.0f   // ... and this high above her feet
#define FOG_SELF_H1       420.0f
// ---- end of the tuning table
// The weight a fog asks for: level = FOGW_*; ceil = the most it hides (1; below 1 only a light fog of v3.87 and earlier that was kept,
// FogWeightOld); thin = its optical depth x this (1; a fog type that is clear above its layer: less)
// v3.90 FOG: haze (0: none) = Low Mist: the most the air above the layer on her floor hides; the layer itself goes up to ceil
typedef struct { int level; float ceil, thin, haze; } FogWeightT;
// What Fog and Fog Density of v3.87 and earlier become (cplx: Fog Style Complex). By the nearest curve over the first 25 m behind her
// (test\fogweight_sim_test.c TestOldRows). Low, Medium and High hid 25, 50, 75 % at most: they keep that in the hidden ceiling. Fog Off
// gets the level its Density asks for and no ceiling: a fog turned on later is a new one
static FogWeightT FogWeightOld(int cplx, int level, int density)
{
    static const unsigned char kLight[FOGD_N] = { FOGW_LOW, FOGW_LOW, FOGW_MEDIUM, FOGW_MEDIUM, FOGW_HIGH };
    static const unsigned char kUltra[2][FOGD_N] = { { FOGW_LOW, FOGW_LOW, FOGW_MEDIUM, FOGW_MEDIUM, FOGW_HIGH },
                                                     { FOGW_LOW, FOGW_LOW, FOGW_MEDIUM, FOGW_MEDIUM, FOGW_MEDIUM } };
    static const unsigned char kThick[2][FOGD_N] = { { FOGW_LOW, FOGW_MEDIUM, FOGW_MEDIUM, FOGW_HIGH, FOGW_HIGH },
                                                     { FOGW_LOW, FOGW_LOW, FOGW_MEDIUM, FOGW_MEDIUM, FOGW_HIGH } };
    FogWeightT w;
    if (density < 0 || density >= FOGD_N) density = FOGD_DEF;
    w.level = level == FOG_ULTRA ? kUltra[cplx != 0][density] : level == FOG_THICK ? kThick[cplx != 0][density] : kLight[density];
    w.ceil = level == FOG_LOW ? 0.25f : level == FOG_MEDIUM ? 0.50f : level == FOG_HIGH ? 0.75f : 1.0f;
    w.thin = 1.0f, w.haze = 0.0f;
    return w;
}
// the player changed Fog Density: the kept ceiling goes
static FogWeightT FogWeightPick(int level)
{
    FogWeightT w;
    w.level = level < 0 ? 0 : level >= FOGW_N ? FOGW_N - 1 : level, w.ceil = w.thin = 1.0f, w.haze = 0.0f;
    return w;
}
// the hidden ini value FogCeiling: a whole number of percent; anything but 25, 50 or 75: none (1)
static float FogCeilFrom(int pct) { return pct == 25 || pct == 50 || pct == 75 ? (float)pct / 100.0f : 1.0f; }
// v3.89 FB: the special filters' share of the fog by its weight, so that the four densities look different there too (was one number a
// filter, kFogSpecK / kFogCplxSpecK: 0.6, 0.5, 0.35). Infrared Vision keeps its 0.5. Spirit Vision draws only a fog with banks
static const float kFogVisK[FOGX_N][FOGW_N] = {
    { 1.0f, 1.0f, 1.0f, 1.0f }, { 0.40f, 0.60f, 0.78f, 0.92f }, { 0.35f, 0.42f, 0.50f, 0.58f }, { 0.22f, 0.28f, 0.35f, 0.42f }, { 0.5f, 0.5f, 0.5f, 0.5f } };
static float FogVisionK(int spec, int level) { return kFogVisK[spec >= 0 && spec < FOGX_N ? spec : 0][level >= 0 && level < FOGW_N ? level : FOGW_MEDIUM]; }

typedef struct {
    int on;                      // 0: no fog (FogCurveAt gives 0 everywhere)
    float pw, F, B, L;           // her depth (0: the camera is her eyes), her span in front / behind, the rise length
    int pl;                      // 1: she is there; 0: pw is the stand-in depth
    float top, veil;             // the ceiling x k, the fog on her x k
    float b;                     // the rise begins here
    float wFar, aFar;            // the closing slice's depth, and the curve just before it (FOG_SHUT x top)
    float wOff;                  // In Cutscenes: the whole curve moved out by this (FogCurveCutShift; 0 in play)
    float cap;                   // v3.90 FOG: Low Mist: the most the layer on her floor hides (top is then only the haze's); 0: top
} FogCurveT;
static __forceinline float FogCurveCap(const FogCurveT *c) { return c->cap > 0.0f ? c->cap : c->top; }  // v3.90 FOG
// the alpha at view depth w (the continuous curve; the drawn stack follows it within one step)
static __forceinline float FogCurveAt(const FogCurveT *c, float w)
{
    float f;
    if (!c || !c->on) return 0.0f;
    w -= c->wOff;
    if (!(w > 0.0f)) return 0.0f;
    if (w >= c->wFar) return c->top;
    f = c->pw - c->F;
    if (w < f) return c->veil * (1.0f - powf(1.0f - w / f, FOG_CRV_NEAR_P));
    if (w <= c->b) return c->veil;
    return c->top - (c->top - c->veil) * expf(-(w - c->b) / c->L);
}
// the depth where the curve reaches alpha y (without wOff): in front of her up to the veil, behind her beyond it
static float FogCurveInv(const FogCurveT *c, float y)
{
    float r;
    if (y <= c->veil) {
        const float f = c->pw - c->F;
        return f > 0.0f && c->veil > 0.0f ? f * (1.0f - powf(1.0f - (y < c->veil ? y / c->veil : 1.0f), 1.0f / FOG_CRV_NEAR_P)) : c->b;
    }
    if (y >= c->aFar) return c->wFar;
    r = (c->top - y) / (c->top - c->veil);
    return c->b - c->L * logf(r > 1e-6f ? r : 1e-6f);
}
// where the curve counts from this frame. FOGP_HER: her depth. FOGP_SELF: the camera is her eyes (the body hidden or not): her depth
// too, never behind the camera. FOGP_NONE: nobody to count from: from her last place (cur, 0: none) towards the stand-in depth
enum { FOGP_HER, FOGP_SELF, FOGP_NONE };
static int FogFromWho(int playerOk, float pw, int shown, float eyeDist, float eyeH)
{
    if (eyeDist >= 0.0f && eyeDist < FOG_SELF_R && eyeH > FOG_SELF_H0 && eyeH < FOG_SELF_H1) return FOGP_SELF;
    return playerOk && pw > 0.0f && pw < 1e6f && shown ? FOGP_HER : FOGP_NONE;
}
static float FogWhereStep(float cur, int who, float pw, float dt)
{
    float m;
    if (who == FOGP_HER) return pw;
    if (who == FOGP_SELF) return pw > 1.0f && pw < 1e6f ? pw : 1.0f;
    if (!(cur > 0.0f) || !(cur < 1e6f)) return FOG_PW_FALLBACK;
    m = FOG_ANC_RATE * (!(dt > 0.0f) ? 0.0f : dt > 0.1f ? 0.1f : dt);
    return FOG_PW_FALLBACK > cur + m ? cur + m : FOG_PW_FALLBACK < cur - m ? cur - m : FOG_PW_FALLBACK;
}
// the eye from the view matrix (row vectors, a rotation x one scale + translation): its level distance from her feet and its height
// above them (world y down). 0 = no usable matrix
static int FogEyeFrom(const float V[16], const float feet[3], float *dist, float *h)
{
    const float s2 = V[4] * V[4] + V[5] * V[5] + V[6] * V[6];
    float e[3];
    int i;
    *dist = -1.0f, *h = 0.0f;
    if (!(s2 > 1e-8f) || !(s2 < 1e8f)) return 0;
    for (i = 0; i < 3; ++i) e[i] = -(V[12] * V[4 * i] + V[13] * V[4 * i + 1] + V[14] * V[4 * i + 2]) / s2 - feet[i];
    if (!(fabsf(e[0]) + fabsf(e[1]) + fabsf(e[2]) < 1e7f)) return 0;
    *dist = sqrtf(e[0] * e[0] + e[2] * e[2]), *h = -e[1];
    return 1;
}
// the curve for this frame: pw = FogWhereStep's depth, pl = 1 when she is there, sinPitch = sin of the camera's pitch, k as above. 1 = fog
static int FogCurveMakeW(const FogWeightT *wt, float pw, int pl, float sinPitch, float k, FogCurveT *c)
{
    float D, v, v2, s, L;
    memset(c, 0, sizeof *c);
    if (!wt || wt->level < 0 || wt->level >= FOGW_N || !(wt->ceil > 0.0f) || !(wt->thin > 0.0f) || !(k > 0.0f)) return 0;
    if (k > 1.0f) k = 1.0f;
    s = sinPitch == sinPitch ? fabsf(sinPitch) : 0.0f;
    if (s > 1.0f) s = 1.0f;
    D = kFogW95[wt->level] * FOG_METRE;
    c->pl = pl, c->pw = pw > 0.0f && pw < 1e6f ? pw : 0.0f;
    c->F = FOG_CRV_F0 + FOG_CRV_H * s, c->B = FOG_CRV_B0 + FOG_CRV_H * s;
    if (c->B > FOG_CRV_BMAX * D) c->B = FOG_CRV_BMAX * D;
    v = kFogWVeil[wt->level], v2 = 2.0f * v < FOG_VEIL_MAX ? 2.0f * v : FOG_VEIL_MAX;
    v = (v + (v2 - v) * FogEaseT((c->pw - FOG_VEIL_W0) / FOG_VEIL_SPAN)) * FogEaseT((c->pw - c->F) / FOG_CRV_CLOSE);
    c->b = c->pw + c->B > FOG_CRV_CLEAR ? c->pw + c->B : FOG_CRV_CLEAR;
    L = (c->pw + D - c->b) / logf((1.0f - v) / 0.05f);
    v = wt->thin >= 1.0f ? v : 1.0f - powf(1.0f - v, wt->thin), c->L = L / wt->thin;  // v3.89 FB: (above 1: thicker behind her, never on her)
    c->top = (wt->ceil < 1.0f ? wt->ceil : 1.0f) * k;
    if (wt->haze > 0.0f) c->cap = c->top, c->top *= wt->haze < 1.0f ? wt->haze : 1.0f;  // v3.90 FOG
    c->veil = v * c->top;
    c->wFar = c->b + c->L * logf((1.0f - v) / (1.0f - FOG_SHUT)), c->aFar = FOG_SHUT * c->top;
    c->on = 1;
    return 1;
}
// the curve of v3.87's two rows (FogWeightOld) for a settled depth (0 / not finite: nobody, the stand-in depth)
static int FogCurveMake(int cplx, int level, int density, float pw, float sinPitch, float k, FogCurveT *c)
{
    const int ok = pw > 0.0f && pw < 1e6f;
    const FogWeightT w = FogWeightOld(cplx, level, density);
    if (level <= FOG_OFF || level >= FOG_N) {
        memset(c, 0, sizeof *c);
        return 0;
    }
    return FogCurveMakeW(&w, ok ? pw : FOG_PW_FALLBACK, ok, sinPitch, k, c);
}
// how much of a room the fog takes, one number: what it hides 5 m behind her (Item Shine's own mute)
static float FogCurveCover(const FogCurveT *c) { return c && c->on ? FogCurveAt(c, c->wOff + c->pw + 5.0f * FOG_METRE) : 0.0f; }
// the slices for curve c, near to far: equal steps of the stacked alpha from 0 to aFar (slice i at the depth where the curve reaches
// (i + 0.5) / m of aFar, raising the stack to (i + 1) / m of it), then the CLOSING slice at wFar in the slot kept for it: it adds only
// the rest up to the top (opaque when the top is 1, so nothing at all is left; in a vision or an eased frame the stack ends at the top
// exactly). b8: the alphas of a flat fog. n8: those of a noise fog: each stage of the noise only thins a layer, so its mean
// (FOG_NOISE_MEAN) is divided out and the mean stack is the same curve; the closing slice is never noisy. half: the GPU ladder's half
// level. 1 = something to draw
// v3.89 FB: mean = the noise's own (a fog type's; FOG_NOISE_MEAN: Complex Fog's). flatY, noiseW: slices up to her back, past this share of the
// top or past this view depth stay even (1, 0: every slice but the closing one carries the noise)
// (the first FOG_NZ_PAST slices behind her veil bend round in front of her low in the picture: a bank on one of them, up to 1 / mean times
// as strong, was a hard line across her shins and the wall beside her)
#define FOG_NZ_PAST 2.0f
static int FogMistPlan(const FogCurveT *c, int half, FogPlanT *p);  // v3.90 FOG: below
static int FogCurvePlanN(const FogCurveT *c, int half, float nMean, float flatY, float noiseW, FogPlanT *p)
{
    int i, m, q;
    const float cap = half ? FOG_CRV_STEP_CAP_HALF : FOG_CRV_STEP_CAP;
    p->n = 0, p->shut = -1;
    p->start = 0.0f;
    p->nh = 0.0f;
    if (!c || !c->on || !(c->aFar > 0.002f)) return 0;
    if (c->cap > 0.0f) return FogMistPlan(c, half, p);  // v3.90 FOG
    m = half ? FOG_CRV_N_HALF : FOG_CRV_N;
    if (!half && (int)ceilf(c->aFar / FOG_CRV_STEP) > m) m = (int)ceilf(c->aFar / FOG_CRV_STEP);
    if (m > FOG_SLICES_MAX - 1) m = FOG_SLICES_MAX - 1;
    for (i = 0; i < m; ++i) {
        p->y[i] = c->aFar * ((float)i + 0.5f) / (float)m;
        p->w[i] = FogCurveInv(c, p->y[i]) + c->wOff;
        p->a[i] = c->aFar * (float)(i + 1) / (float)m;
    }
    p->y[m] = c->aFar, p->w[m] = c->wFar + c->wOff, p->a[m] = c->top;
    p->nz0 = 0, p->nz1 = m;
    if (noiseW > 0.0f) {  // v3.89 FB
        while (p->nz0 < m && p->y[p->nz0] <= c->veil + FOG_NZ_PAST * c->aFar / (float)m) ++p->nz0;
        while (p->nz1 > p->nz0 && (p->y[p->nz1 - 1] > flatY * c->top || p->w[p->nz1 - 1] > noiseW)) --p->nz1;
    }
    FogLayerAlpha(p->a, m + 1, p->b);
    for (q = 0; q < 2; ++q) {  // each 8-bit alpha aims at the planned stack from what the layers before it really give
        float keep = 1.0f;
        for (i = 0; i <= m; ++i) {
            const float mean = q && i >= p->nz0 && i < p->nz1 ? nMean : 1.0f;
            const float want = keep > 1e-6f ? (1.0f - (1.0f - p->a[i]) / keep) / mean : 0.0f, v = want * 255.0f + 0.5f;
            int b = v < 0.0f ? 0 : v > 255.0f ? 255 : (int)v;
            while (!q && b > 0 && keep * (float)b / 255.0f > cap) --b;  // (FOG_CRV_STEP_CAP / _HALF)
            (q ? p->n8 : p->b8)[i] = (unsigned char)b;
            keep *= 1.0f - (float)b / 255.0f * mean;
        }
    }
    for (i = 0; i <= m; ++i) p->jc[i] = FOG_JIT_A * 0.7071f * cosf(2.4f * (float)i), p->js[i] = FOG_JIT_A * 0.7071f * sinf(2.4f * (float)i);  // v3.89 FA2
    p->start = p->w[0];
    p->n = m + 1, p->shut = m;
    return 1;
}
static int FogCurvePlan(const FogCurveT *c, int half, FogPlanT *p) { return FogCurvePlanN(c, half, FOG_NOISE_MEAN, 1.0f, 0.0f, p); }  // v3.89 FB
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
// ---------------------------------------------------------------- v3.89 FA2: the front of the fog wavers
// At Ultra the ramp from her veil to 95 % is 1.5 m long: as a plane it met the floor in one straight line at her feet. So for every
// vertex of the sheets the ramp's BEGINNING moves by a slow field of the world (three waves of 2.6 .. 5.3 m, drifting with the fog),
// less and less towards the 95 % distance, where nothing moves any more: the user's distances and the closing slice stay as they are.
// Straight behind her it may only come as near as her back; beside her the ramp begins at her depth instead of behind her.
// The mean over the field is the curve itself. No time in it but the drift's phases: they stand in the pause (FogFrame stops there).
static const float kFogWWave[FOGW_N] = { 0.15f, 0.20f, 0.28f, 0.35f };  // metres
#define FOG_WAVE_MID 0.5f            // where the front may not move: the middle of the ramp moves by this share instead
#define FOG_WAVE_FOOT 56.0f         // the ramp begins softly: its middle lies up to this much farther back (at Ultra 0.17 of its length)
#define FOG_WAVE_L0 100.0f           // her half width with her arms (view units at her depth) ...
#define FOG_WAVE_L1 320.0f           // ... and from here on nothing of her
static const float kFogWaveK[3][3] = { { 1.95f, 0.55f, 1.42f }, { -1.05f, 0.80f, 1.33f }, { 1.02f, -0.45f, -0.60f } };  // radians a metre
static const float kFogWaveA[3] = { 0.40f, 0.35f, 0.25f };
static const float kFogWaveV[3] = { 0.17f, 0.0f, 0.09f };  // metres a second
static void FogWaveStep(float ph[3], const float wind[2], int spec, float dt)
{
    int j;
    if (spec < 0 || spec >= FOGX_N) spec = FOGX_NONE;
    if (!(dt > 0.0f)) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;
    for (j = 0; j < 3; ++j)
        ph[j] = 6.2831853f * FogWrap01(ph[j] / 6.2831853f - (kFogWaveK[j][0] * kFogWaveV[0] * wind[0] + kFogWaveK[j][2] * kFogWaveV[2] * wind[1]) *
                                       kFogCplxSpeed[spec] * dt / 6.2831853f);
}
// feet: hers in the world (NULL: nobody to spare). 0 = unusable matrices: an even front
static int FogWaveSetup(const float V[16], const float P[16], const float *feet, const FogCurveT *c, int level, const float ph[3], FogWaveT *wv)
{
    const float s2 = V[4] * V[4] + V[5] * V[5] + V[6] * V[6];
    int i, k;
    memset(wv, 0, sizeof *wv);
    if (!c->on || level < 0 || level >= FOGW_N) return 0;
    for (i = 0; i < 16; ++i) if (!FogFin(V[i]) || !FogFin(P[i])) return 0;
    if (!(s2 > 1e-8f) || !(s2 < 1e8f) || !(fabsf(P[11]) > 0.5f) || !(fabsf(P[0]) > 1e-4f) || !(fabsf(P[5]) > 1e-4f)) return 0;
    for (i = 0; i < 3; ++i) {
        for (k = 0; k < 3; ++k) wv->m[k][i] = V[4 * i + k] / s2 / FOG_METRE;
        wv->e[i] = -(V[12] * wv->m[0][i] + V[13] * wv->m[1][i] + V[14] * wv->m[2][i]);
        wv->ph[i] = ph[i];
    }
    wv->amp = kFogWWave[level] * FOG_METRE, wv->b = c->b, wv->w95 = c->pw + kFogW95[level] * FOG_METRE;
    if (!(wv->w95 - wv->b > wv->amp)) return 0;
    wv->self = c->pl && c->b > c->pw + c->B + 0.5f, wv->pw = c->pl ? c->pw : 0.0f, wv->back = c->b - c->pw;
    wv->r0 = wv->self ? 0.0f : (c->B - FOG_CRV_B0) / wv->amp, wv->r0 = wv->r0 < 0.0f ? 0.0f : wv->r0 > 1.0f ? 1.0f : wv->r0;
    if (feet && c->pl) {
        const float x = feet[0] * V[0] + feet[1] * V[4] + feet[2] * V[8] + V[12], z = feet[0] * V[2] + feet[1] * V[6] + feet[2] * V[10] + V[14];
        if (z > 1.0f && FogFin(x)) wv->hx = x / z;
    }
    return wv->on = 1;
}
// a frame with no floor: the screen's mapping alone (hx: where the columns stand closer)
static void FogGroundNone(FogGroundT *g, const float P[16], float hx)
{
    memset(g, 0, sizeof *g);
    g->p0 = P[0] / P[11], g->p5 = P[5] / P[11], g->up = g->s = 1.0f, g->fl = kFogFloor[FOG_GR_OFF], g->f[0] = hx * 1.001f, g->f[2] = 1.001f;
}
// this ray's front: s0 = how far the ramp's beginning moves, s1 = its middle; j0, j1: two fields of the DIRECTION for FogRayJit
static void FogRayWave(const FogGroundT *g, float xf, float yf, FogRayT *r)
{
    const FogWaveT *wv = &g->wv;
    const float xr = (2.0f * xf - 1.0f) / g->p0, yr = (1.0f - 2.0f * yf) / g->p5;
    float d[3], a = 0.0f, side = 1.0f, q, n, W, l;
    int i;
    if (!wv->on) return;
    for (i = 0; i < 3; ++i) d[i] = xr * wv->m[0][i] + yr * wv->m[1][i] + wv->m[2][i];
    for (i = 0; i < 3; ++i)
        a += kFogWaveA[i] * sinf(kFogWaveK[i][0] * (wv->e[0] + wv->b * d[0]) + kFogWaveK[i][1] * (wv->e[1] + wv->b * d[1]) +
                                 kFogWaveK[i][2] * (wv->e[2] + wv->b * d[2]) + wv->ph[i]);
    n = sinf(1.6f * a);  // -1 .. 1, its mean 0
    if (wv->self) side = 0.0f;
    else if (wv->pw > 0.0f) side = FogEaseT((fabsf(xr - wv->hx) * wv->pw - FOG_WAVE_L0) / (FOG_WAVE_L1 - FOG_WAVE_L0));
    q = wv->r0 + (1.0f - wv->r0) * side, W = wv->w95 - wv->b;
    r->s0 = n * wv->amp * q - (wv->self ? 0.0f : side * wv->back);
    l = 0.17f * (W - r->s0), l = l < FOG_WAVE_FOOT ? l : FOG_WAVE_FOOT;
    r->s1 = l + n * wv->amp * FOG_WAVE_MID * (1.0f - q), l = 0.21f * (W - r->s0);
    r->s1 = r->s1 > l ? l : r->s1 < -l ? -l : r->s1;  // (the ramp stays in order: FogWaveOut rises everywhere)
    l = 1.0f / sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    l *= FOG_JIT_F;
    r->j0 = sinf((17.0f * d[0] + 6.0f * d[1] - 9.0f * d[2]) * l), r->j1 = sinf((-8.0f * d[0] + 13.0f * d[1] + 15.0f * d[2]) * l + 1.0f);
}
// the even curve's depth u (with wOff) -> this ray's, and back
static __forceinline float FogWaveOut(const FogGroundT *g, const FogCurveT *c, const FogRayT *r, float u)
{
    const float t = (u - c->wOff - g->wv.b) / (g->wv.w95 - g->wv.b);
    if (!(!g->wv.on || !(t >= 0.0f) || t >= 1.0f)) u += r->s0 * (1.0f - t) + r->s1 * 4.0f * t * (1.0f - t);
    return r->kz > 1.0f && u > c->wOff + c->b ? c->wOff + c->b + (u - c->wOff - c->b) / r->kz : u;  // v3.89 FB: thicker overhead
}
static __forceinline float FogWaveIn(const FogGroundT *g, const FogCurveT *c, const FogRayT *r, float w0)
{
    const float w = r->kz > 1.0f && w0 > c->wOff + c->b ? c->wOff + c->b + (w0 - c->wOff - c->b) * r->kz : w0;  // v3.89 FB
    const float x = w - c->wOff - g->wv.b, W = g->wv.w95 - g->wv.b, B = W - r->s0 + 4.0f * r->s1, C = r->s0 - x;
    float q, t;
    if (!g->wv.on || x >= W) return w;
    if (C >= 0.0f) return x < 0.0f ? w : c->wOff + g->wv.b;  // before this ray's front: her veil
    q = B * B + 16.0f * r->s1 * C, t = -2.0f * C / (B + sqrtf(q > 0.0f ? q : 0.0f));
    return c->wOff + g->wv.b + W * (t > 1.0f ? 1.0f : t);
}
// 8-bit blending: a layer of alpha 0.03 cannot move a pixel that is within half a level / 0.03 = 17 levels of the fog's colour, so near
// the end of the ramp everything stayed up to 7 levels too clear and jumped at the closing slice (the rectangular steps in the far
// fog). Each layer's own fixed colour offset (at most 0.45 of a level after its alpha, their mean 0) shares the rounding out over the
// layers. A pixel that has the fog's colour keeps it exactly: 0.45 rounds to nothing
static int FogSrcOff(int i, unsigned char b8)
{
    return !b8 || b8 > 127 ? 0 : (int)((2.0f * FogWrap01(0.618034f * (float)i + 0.5f) - 1.0f) * 0.45f * 255.0f / (float)b8);
}
static unsigned FogSrcAdd(unsigned rgb, int off)
{
    unsigned out = 0;
    int s;
    for (s = 0; s <= 16; s += 8) {
        const int v = (int)(rgb >> s & 255u);
        int m = off < 0 ? -off : off;  // (as far down as up, or a black fog would grow lighter)
        m = m > v ? v : m, m = m > 255 - v ? 255 - v : m;
        out |= (unsigned)(off < 0 ? v - m : v + m) << s;
    }
    return out;
}
static unsigned FogSrcRgb(unsigned rgb, int i, unsigned char b8) { return FogSrcAdd(rgb, FogSrcOff(i, b8)); }
// ---------------------------------------------------------------- v3.89 FA: Ground Fog: the slices bent over the floor
// On the ray through a screen point the fog up to depth w is A(w) = top x (1 - (1 - curve) x (1 - the floor layer)) (FogRayAt); slice i
// stands where A = p->y[i], for every vertex of one screen grid. 1 / w is straight across the screen for any plane, so an upright
// slice and a level sheet are both exact between the vertices; only the bend itself is rounded off by a grid cell.
#define FOG_SH_C 25                  // columns: closer together round her
#define FOG_SH_R 38                  // rows: the first ones above the layer (Scatter's colours and the wavering front need them), the rest from where it begins
#define FOG_SH_UP 9                  // v3.89 FA2: ... that many above it (without a layer on the screen: FOG_SH_ALL in all)
#define FOG_SH_ALL 15
#define FOG_RAY_J 10                 // samples inside the layer
#define FOG_RAY_K 6                  // ... and below her floor
typedef struct {
    int nc, nr;
    float xf[FOG_SH_C], yf[FOG_SH_R];                     // the grid, fractions of the view
    int r0[FOG_SLICES_MAX];                               // slice i is an upright plane down to this row
    float iw[FOG_SLICES_MAX][FOG_SH_R][FOG_SH_C];         // 1 / view depth of slice i
    float k[FOG_SLICES_MAX][FOG_SH_R][FOG_SH_C];          // v3.89 FA2: its alpha x this (0 where it meets her floor, else 1)
    int mist;                                             // v3.90 FOG: k is the alpha itself, 0 .. 255 (FogMistRay) ...
    unsigned char amax[FOG_SLICES_MAX];                   // ... and this its largest on slice i (0: nothing to draw)
    float vd[FOG_SH_R][FOG_SH_C];                         // v3.95.1 MIST (g->voidW): what is left of a pixel with nothing behind it
} FogSheetT;
static __forceinline float FogRayAt(const FogCurveT *c, const FogGroundT *g, const FogRayT *r, float w)
{
    const float top = FogCurveCap(c);  // v3.90 FOG (was c->top: the same for every fog but Low Mist)
    return top - (top - FogCurveAt(c, FogWaveIn(g, c, r, w))) * (1.0f - FogRayHide(g, r, w));
}
// v3.89 FA2: where slice i lies on this ray before the front's waver (y: its alpha there), and its strength k.
// 1. up to 0.42 of the way to its neighbours, by the ray's direction alone, each slice its own way: no even lines on a wall any more.
// 2. Her floor is a known plane (r->af: the fog on it at this ray), so there a layer need not end in a step: it fades out over FOG_SOFT
// layers before it (and in again beyond, for a pit), and the layers near it stand half of that nearer, so the mean on the floor is
// the curve as before (things just above the floor get up to a layer more, a pit up to two less). That took the rings round her feet away. The closing slice stays as it is
static __forceinline float FogRayJit(const FogPlanT *p, const FogCurveT *c, const FogRayT *r, int i, float *y, float *k)
{
    const float st = p->y[1] - p->y[0];
    float f, s, e;
    int o;
    *k = 1.0f;
    if (y) *y = p->y[i];
    if (i >= p->shut || p->shut < 3 || (r->j0 == 0.0f && r->j1 == 0.0f)) return p->w[i];
    f = r->j0 * p->jc[i] + r->j1 * p->js[i];
    if (r->af >= 0.0f) {
        s = (r->af - p->y[i]) / st;
        f -= 0.5f * FOG_SOFT * (1.0f - FogEaseT((fabsf(s) - 2.0f) / 4.0f)) * (1.0f - r->fd);  // (v3.91 STAIRS: the soft ends go with the layer: x 1 but while it changes floors)
        s = (s - f) / FOG_SOFT, s = s < 0.0f ? -2.0f * s : s, *k = s < 1.0f ? s : 1.0f;
        if (r->fd > 0.0f) *k = 1.0f - (1.0f - *k) * (1.0f - r->fd);
    }
    if (y) *y = p->y[i] + f * st;
    e = (float)i + f, o = (int)e;
    if (e < 0.0f) return c->wOff + (p->w[0] - c->wOff) * (e > -0.45f ? 1.0f + 2.0f * e : 0.1f);  // (alpha 0 lies half a step before the first slice: at the camera)
    if (o > p->shut - 2) o = p->shut - 2;
    return p->w[o] + (e - (float)o) * (p->w[o + 1] - p->w[o]);
}
// v3.91 MIST: a low eye: the fog A along the ray at depths tw (rising), ta (never falling): where the layer changes, and where every
// second slice of the even plan stands. up: 1 = the ray leads to no floor
#define FOG_RAY_L 90  // (v3.91.2 MISTW: was 48)
static int FogRayTab(const FogCurveT *c, const FogGroundT *g, const FogRayT *r, const FogPlanT *p, int nw, float *tw, float *ta)
{
    static const float kN[4] = { 0.25f, 0.5f, 0.75f, 1.0f }, kS[7] = { 0.12f, 0.25f, 0.4f, 0.55f, 0.7f, 0.85f, 1.0f };
    const int up = !(r->m > 1e-6f) || !(r->h0 > 0.0f);
    const float wx = up ? (r->m < -1e-6f ? (g->fl.H - r->h0) / -r->m : 1e9f) : r->h0 / r->m * g->iwc > 1.0f ? 1.0f / g->iwc : r->h0 / r->m, end = up ? 1e9f : wx;
    const float we = up && !(p->nh > 0.0f) ? (r->w2 > r->w1 ? r->w2 : r->w1) : 1e9f;  // (Low Mist's haze is in the table; any other fog's curve goes on exactly from here: FogRayDepths)
    const float wa = !up && r->h0 > g->fl.H ? (r->h0 - g->fl.H) / r->m : 1.0f;  // (an eye above the layer: from where the ray enters it)
    int n = 0, i, j;
    if (r->fn) {  // v3.91.2 MISTW: the room's layers (fw), the even plan's depths from where they begin to the floor
        const float a = g->in ? 1.0f : r->fw[0] > 1.0f ? r->fw[0] : 1.0f, b = r->wf < 1e8f ? r->fw[r->fn - 1] : 1e9f;
        for (i = 0; i < r->fn; ++i)
            if (r->fw[i] > a) tw[++n] = r->fw[i];
        for (tw[0] = a, ++n, i = 0; i <= nw; i += 2) {
            const float v = nw > 0 ? p->w[i < nw ? i : nw - 1] : 0.0f;
            if (!(v > a) || !(v < b)) continue;
            for (j = n++; tw[j - 1] > v; --j) tw[j] = tw[j - 1];
            tw[j] = v;
        }
        for (i = 0; i < n; ++i) {
            ta[i] = FogRayAt(c, g, r, tw[i]);
            if (i && ta[i] < ta[i - 1]) ta[i] = ta[i - 1];
        }
        return n;
    }
#define FOG_TAB(x) do { const float v = (x); if (v > wa && v < end && v <= we) { for (j = n++; j > 0 && tw[j - 1] > v; --j) tw[j] = tw[j - 1]; tw[j] = v; } } while (0)
    for (i = 0; i < 4; ++i) FOG_TAB(g->f[2] * kN[i]);
    for (i = 0; i < 7; ++i) FOG_TAB(g->f[2] + r->S * kS[i]);
    if (up) { FOG_TAB(r->w1); FOG_TAB(r->w2); }
    else for (i = 1; i < FOG_RAY_J; ++i) FOG_TAB(wa + (wx - wa) * (float)i / (float)FOG_RAY_J);
    for (i = 0; i < nw; i += 2) FOG_TAB(p->w[i]);
    if (nw > 0) FOG_TAB(p->w[nw - 1]);
#undef FOG_TAB
    if (!up) tw[n++] = wx;
    for (i = n; i > 0; --i) tw[i] = tw[i - 1];
    tw[0] = wa, ++n;
    for (i = 0; i < n; ++i) {
        ta[i] = FogRayAt(c, g, r, tw[i]);
        if (i && ta[i] < ta[i - 1]) ta[i] = ta[i - 1];
    }
    return n;
}
static void FogRayDepths(const FogCurveT *c, const FogGroundT *g, FogRayT *r, const FogPlanT *p, float *iw, float *k)
{
    const float he = r->m > 0.0f && r->h0 * g->iwc > r->m ? r->h0 - r->m / g->iwc : 0.0f;  // v3.91 MIST (0: down to the floor, as it was)
    static const float kPit[FOG_RAY_K] = { 20.0f, 50.0f, 100.0f, 200.0f, 400.0f, 800.0f };
    float tw[FOG_RAY_L + FOG_RAY_K], ta[FOG_RAY_L + FOG_RAY_K], h1, left;
    int i, j, n = 0;
    r->af = g->wv.on && r->h0 > 0.0f && r->m > 1e-6f ? FogRayAt(c, g, r, r->h0 / r->m) : -1.0f;  // v3.89 FA2: the fog on her floor here
    h1 = r->h0 < g->fl.H ? r->h0 : g->fl.H;
    if (g->fld) r->af = g->wv.on && r->wf < 1e8f ? FogRayAt(c, g, r, r->wf) : r->fn || !(r->tot > 0.0f) ? -1.0f : r->af;  // v3.91.2 MISTW
    if (r->fn) {
        n = FogRayTab(c, g, r, p, p->n, tw, ta);
        for (j = 0; j < FOG_RAY_K && r->pit; ++j, ++n) tw[n] = r->wf + kPit[j] / r->m, ta[n] = FogRayAt(c, g, r, tw[n]), ta[n] = ta[n] < ta[n - 1] ? ta[n - 1] : ta[n];
    }
    else if (r->tot > 0.0f && (g->in ? r->m > 1e-6f || r->w2 > 0.0f || r->w1 > 0.0f : g->iwc > 0.0f && r->m > 1e-6f && r->h0 > r->m * FOG_LOW_LONG * g->s && he < h1 && (r->h0 - h1) / r->m < c->wFar + c->wOff)) {  // v3.91 MIST (+ an eye not far above it: ten samples were too few for a ray that enters far off)
        n = FogRayTab(c, g, r, p, p->n, tw, ta);
        for (j = 0; j < FOG_RAY_K && r->m > 1e-6f && r->h0 > 0.0f && !(he > 0.0f) && ta[n - 1] <= p->y[p->n - 1] + 0.02f; ++j, ++n)
            tw[n] = (r->h0 + kPit[j]) / r->m, ta[n] = FogRayAt(c, g, r, tw[n]), ta[n] = ta[n] < ta[n - 1] ? ta[n - 1] : ta[n];
    } else if (!(r->m > 1e-6f) || !(r->h0 > 0.0f) || !(r->tot > 0.0f) || (r->h0 - h1) / r->m >= c->wFar + c->wOff || he >= h1) {  // it never gets into the layer
        for (i = 0; i < p->n; ++i) iw[i] = 1.0f / FogWaveOut(g, c, r, FogRayJit(p, c, r, i, NULL, &k[i]));
        return;
    }
    for (j = n ? FOG_RAY_L : 0; j < FOG_RAY_J + FOG_RAY_K + 1; ++j) {
        const float h = j <= FOG_RAY_J ? he + (h1 - he) * (1.0f - (float)j / (float)FOG_RAY_J) : -kPit[j - FOG_RAY_J - 1];
        if (j > FOG_RAY_J && he > 0.0f) break;
        tw[n] = (r->h0 - h) / r->m, ta[n] = FogRayAt(c, g, r, tw[n]);
        if (n && ta[n] < ta[n - 1]) ta[n] = ta[n - 1];
        if (ta[n++] > p->y[p->n - 1] + 0.02f) break;  // v3.89 FA2: (every slice lies before here)
    }
    left = 1.0f - FogRayHide(g, r, tw[n - 1]);
    for (i = j = 0; i < p->n; ++i) {
        float w, y, wj = FogRayJit(p, c, r, i, &y, &k[i]);  // v3.89 FA2
        while (j > 0 && ta[j - 1] >= y) --j;  // v3.89 FA2: (two layers may change places here and there)
        while (j < n && ta[j] < y) ++j;
        if (!j) w = FogWaveOut(g, c, r, wj);                                          // before the layer: the upright sheet
        else if (j < n) w = tw[j - 1] + (tw[j] - tw[j - 1]) * (y - ta[j - 1]) / (ta[j] - ta[j - 1]);
        else w = FogCurveInv(c, c->top - (c->top - y) / (left > 1e-4f ? left : 1e-4f)) + c->wOff, w = FogWaveOut(g, c, r, w), w = w > tw[n - 1] ? w : tw[n - 1];
        iw[i] = 1.0f / (w > 1.0f ? w : 1.0f);
    }
}
// ---------------------------------------------------------------- v3.90 FOG: Low Mist
// The user: "hard lines along walls and ceiling". v3.89 gave the clear air above the layer the whole curve, 0 to 99 % over ten metres and
// more, so in a room it was a few slices of 3 to 4 % each, uneven by the banks (up to 7 %): with White 6 to 14 levels of 255 at once, a
// line wherever a slice met a wall, the ceiling or a beam. The haze now ends at a small share (FogWeightT.haze) in steps of 2 / 255,
// the smallest the picture can still show evenly (under 2 levels with White). No slice closes the view behind it: the air above IS clear.
// All other slices go into the layer: each RAY shares them out between its way through the haze (as many as it has crossed there) and
// its way from the layer's top to her floor (all that are left, in equal steps), so no step is larger than that ray needs. The alpha is each
// vertex's own (whole 255ths; what is rounded off goes to the next slice), and every slice of the layer ends above her floor: no rings there.
#define FOG_MIST_N FOG_SLICES_MAX    // slices (24 at the GPU ladder's half level, with steps of 3 / 255)
#define FOG_MIST_N_HALF 24
#define FOG_MIST_ALONE 0.19f         // FogWeightT.haze where there is no layer on her floor: an even light mist
#define FOG_MIST_JIT 0.20f           // the slices' own small bends (FOG_JIT_A): less, or two of them would lie on each other: a double step
#define FOG_MIST_W0 7500.0f          // a ray that enters the layer this far off (just under the horizon) finds less of it ...
#define FOG_MIST_W1 30000.0f         // ... and from here on none: no edge at the horizon where nothing is behind it
static int FogMistPlan(const FogCurveT *c, int half, FogPlanT *p)
{
    const int n = half ? FOG_MIST_N_HALF : FOG_MIST_N;
    float keep = 1.0f;
    int i;
    p->q = 1.0f - (half ? 3.0f : 2.0f) / 255.0f;
    p->nh = ceilf(logf(1.0f - (c->top / c->cap < 0.9f ? c->top / c->cap : 0.9f)) / logf(p->q) - 0.02f);
    p->nh = p->nh < 1.0f ? 1.0f : p->nh > (float)n ? (float)n : p->nh;
    for (i = 0; i < n; ++i) {  // (y, w, b8: the haze alone, where no sheet can be made; the layer's slices then draw nothing)
        const float e = (float)i + 0.5f < p->nh ? (float)i + 0.5f : p->nh, a = (float)(i + 1) < p->nh ? (float)(i + 1) : p->nh;
        const float all = 1.0f - powf(p->q, p->nh);
        float want;
        p->y[i] = c->top * (1.0f - powf(p->q, e)) / all, p->a[i] = c->top * (1.0f - powf(p->q, a)) / all;
        p->w[i] = FogCurveInv(c, p->y[i] < c->aFar ? p->y[i] : c->aFar) + c->wOff;
        want = (1.0f - (1.0f - p->a[i]) / keep) * 255.0f + 0.5f;
        p->b8[i] = p->n8[i] = (unsigned char)(want > 0.0f ? want : 0.0f), p->b[i] = (float)p->b8[i] / 255.0f, keep *= 1.0f - p->b[i];
        p->jc[i] = FOG_MIST_JIT * 0.7071f * cosf(2.4f * (float)i), p->js[i] = FOG_MIST_JIT * 0.7071f * sinf(2.4f * (float)i);
    }
    p->start = p->w[0], p->nz0 = p->nz1 = 0, p->shut = -1, p->n = n;
    return 1;
}
// v3.91 MIST: the same for an eye inside the layer: the haze and the layer in one: N equal steps (N: no step under the haze's own, at most all slices)
static void FogMistIn(const FogCurveT *c, const FogGroundT *g, const FogRayT *r, const FogPlanT *p, float *iw, float *al)
{
    float tw[FOG_RAY_L + FOG_RAY_K], ta[FOG_RAY_L + FOG_RAY_K], keep = 1.0f, N, a1;
    const int n = FogRayTab(c, g, r, p, (int)p->nh, tw, ta);
    int i, j;
    a1 = ta[n - 1], N = logf(1.0f - (a1 < 0.99f ? a1 : 0.99f)) / logf(p->q), N = N < 1.0f ? 1.0f : N > (float)p->n ? (float)p->n : N;
    for (i = j = 0; i < p->n; ++i) {
        const float f = r->j0 * p->jc[i] + r->j1 * p->js[i];
        float y = a1 * ((float)i + 0.5f + f) / N, a = a1 * (float)(i + 1) / N, b, w;
        if ((float)i >= N) { iw[i] = 1.0f / FOG_MIST_W1, al[i] = 0.0f; continue; }  // (not needed here: behind everything, or between two rows it would come forward)
        y = y < a1 ? y : a1, a = a < a1 ? a : a1;
        while (j > 0 && ta[j - 1] >= y) --j;
        while (j < n - 1 && ta[j] < y) ++j;
        w = !j ? tw[0] : ta[j] > ta[j - 1] ? tw[j - 1] + (tw[j] - tw[j - 1]) * (y - ta[j - 1]) / (ta[j] - ta[j - 1]) : tw[j];
        iw[i] = 1.0f / (w > 20.0f ? w : 20.0f);
        b = (1.0f - (1.0f - a) / keep) * 255.0f + 0.5f, b = b > 0.0f ? (float)(int)b : 0.0f, b = b < 255.0f ? b : 255.0f;
        al[i] = b, keep *= 1.0f - b * (1.0f / 255.0f);
        if (keep < 1e-4f) keep = 1e-4f;
    }
}
// v3.91.2 MISTW: she is on an upper floor and may look down into the hall. Were the slices shared out over a ray's whole way, one that meets this floor
// and its neighbour that goes past the edge would have the same slice in quite different places: a bright line along every edge. So the first
// FOG_CUT_N of them stay over the height of this floor on every ray and the others under it: between two rays none of them crosses the floor
#define FOG_CUT_N(n) ((n) * 5 / 8)
static void FogFieldShare(const FogCurveT *c, const FogGroundT *g, FogRayT *r, const FogPlanT *p, float *iw, float *al)
{
    float tw[FOG_RAY_L + FOG_RAY_K + 1], ta[FOG_RAY_L + FOG_RAY_K + 1], keep = 1.0f;
    const float ws = r->m > 1e-6f && g->cutH / r->m < FOG_MIST_W1 ? g->cutH / r->m : FOG_MIST_W1;
    const int n1 = FOG_CUT_N(p->n);
    int n, i, j, k, part;
    if (r->fn) n = FogRayTab(c, g, r, p, (int)p->nh, tw, ta);
    else  // (nothing but the haze)
        for (tw[0] = 1.0f, ta[0] = 0.0f, n = 1, i = 0; i < (int)p->nh; i += 2) tw[n] = p->w[i] > tw[n - 1] ? p->w[i] : tw[n - 1] + 1.0f, ta[n] = FogRayAt(c, g, r, tw[n]), ta[n] = ta[n] > ta[n - 1] ? ta[n] : ta[n - 1], ++n;
    if (ws > tw[0] && ws < tw[n - 1]) {  // a place in the table at the floor's height
        for (j = n++; tw[j - 1] > ws; --j) tw[j] = tw[j - 1], ta[j] = ta[j - 1];
        tw[j] = ws, ta[j] = FogRayAt(c, g, r, ws);
        for (; j < n; ++j) if (j && ta[j] < ta[j - 1]) ta[j] = ta[j - 1];
    }
    for (part = i = 0; part < 2; ++part) {
        const int i0 = i, m = part ? p->n - n1 : n1;
        float a0 = 0.0f, a1 = 0.0f;
        for (j = 0; j < n; ++j)
            if (tw[j] <= ws + 0.01f) a0 = ta[j];
        if (!part) a1 = a0, a0 = 0.0f;
        else a1 = ta[n - 1];
        for (j = 0; i < i0 + m; ++i) {
            const float f = r->j0 * p->jc[i] + r->j1 * p->js[i];
            float y = a0 + (a1 - a0) * ((float)(i - i0) + 0.5f + f) / (float)m, a = a0 + (a1 - a0) * (float)(i - i0 + 1) / (float)m, w, b;
            y = y < a0 ? a0 : y > a1 ? a1 : y;
            while (j > 0 && ta[j - 1] >= y) --j;
            while (j < n - 1 && (ta[j] < y || (part && tw[j] < ws))) ++j;
            k = j > 0 && ta[j] > ta[j - 1];
            w = k ? tw[j - 1] + (tw[j] - tw[j - 1]) * (y - ta[j - 1]) / (ta[j] - ta[j - 1]) : tw[j];
            if (part) w = w > ws * 1.02f ? w : ws * 1.02f;
            else w = w < ws ? w : ws;
            iw[i] = 1.0f / (w > 20.0f ? w : 20.0f);
            b = (1.0f - (1.0f - a) / keep) * 255.0f + 0.5f, b = b > 0.0f ? (float)(int)b : 0.0f, b = b < 255.0f ? b : 255.0f;
            al[i] = b, keep *= 1.0f - b * (1.0f / 255.0f);
            if (keep < 1e-4f) keep = 1e-4f;
        }
    }
}
// one ray: every slice's 1 / view depth and its alpha in 255ths. Slice i stands where j = i + 0.5 slices' share of the ray's fog is reached
static void FogMistRay(const FogCurveT *c, const FogGroundT *g, FogRayT *r, const FogPlanT *p, float *iw, float *al)
{
    float tw[FOG_RAY_L + FOG_RAY_K], ta[FOG_RAY_L + FOG_RAY_K], tj = p->nh, a0 = c->top, a1 = c->top, keep = 1.0f;
    const float all = 1.0f - powf(p->q, p->nh), h1 = r->h0 < g->fl.H ? r->h0 : g->fl.H, lq = 1.0f / logf(p->q);
    const float he = r->m > 0.0f && r->h0 * g->iwc > r->m ? r->h0 - r->m / g->iwc : 0.0f;  // v3.91 MIST (0: down to the floor, as it was)
    float dy;
    int i, j, in = 0, nt = FOG_RAY_J;
    if (g->fld && g->cutH > 0.0f) {  // v3.91.2 MISTW
        FogFieldShare(c, g, r, p, iw, al);
        return;
    }
    if (g->in && (r->tot > 0.0f || (g->fld && r->fn))) {  // v3.91 MIST: the eye is in it: equal steps from the eye on, as many as the ray's fog needs
        FogMistIn(c, g, r, p, iw, al);
        return;
    }
    if (r->fn) {  // v3.91.2 MISTW
        nt = FogRayTab(c, g, r, p, (int)p->nh, tw, ta) - 1;
        in = 1, a0 = ta[0] < c->top ? ta[0] : c->top, a1 = ta[nt] > a0 ? ta[nt] : a0;
        tj = logf(1.0f - a0 / c->top * all) * lq, tj = tj < 0.0f ? 0.0f : tj < p->nh ? tj : p->nh;
    } else if (r->m > 1e-6f && r->h0 > 0.0f && r->tot > 0.0f && (r->h0 - h1) / r->m < FOG_MIST_W1 && he < h1) {
        r->tot *= 1.0f - FogEaseT(((r->h0 - h1) / r->m - FOG_MIST_W0) / (FOG_MIST_W1 - FOG_MIST_W0));
        if (g_fogEnd.w1 > 0.0f) r->tot *= FogEndMist((r->h0 - h1) / r->m, r->h0 - h1);  // v3.91.2 EDGE
        for (j = 0; j <= FOG_RAY_J; ++j) {
            const float h = he + (h1 - he) * (1.0f - (float)j / (float)FOG_RAY_J);
            tw[j] = (r->h0 - h) / r->m, ta[j] = FogRayAt(c, g, r, tw[j]);
            if (j && ta[j] < ta[j - 1]) ta[j] = ta[j - 1];
        }
        in = 1, a0 = ta[0] < c->top ? ta[0] : c->top, a1 = ta[FOG_RAY_J] > a0 ? ta[FOG_RAY_J] : a0;
        tj = logf(1.0f - a0 / c->top * all) * lq, tj = tj < 0.0f ? 0.0f : tj < p->nh ? tj : p->nh;
    }
    dy = in ? (a1 - a0) / ((float)p->n - tj) : 0.0f;
    for (i = j = 0; i < p->n; ++i) {
        const float f = r->j0 * p->jc[i] + r->j1 * p->js[i], e = (float)i + 0.5f + f, last = (float)(i + 1);
        float a, y, w, b;
        if (e <= tj) {  // in the haze (p->w[i]: its depth at j = i + 0.5)
            const float x = e - 0.5f;
            const int o = (int)x;
            w = x < 0.0f ? c->wOff + (p->w[0] - c->wOff) * (1.0f + x) : o + 1 < p->n ? p->w[o] + (x - (float)o) * (p->w[o + 1] - p->w[o]) : p->w[p->n - 1];
            w = FogWaveOut(g, c, r, w), w = in && w > tw[0] ? tw[0] : w;
        } else if (!in) w = FOG_MIST_W1;
        else {
            y = a0 + dy * (e - tj);
            while (j > 0 && ta[j - 1] >= y) --j;  // (two slices may change places)
            while (j < nt && ta[j] < y) ++j;
            w = !j ? tw[0] : ta[j] > ta[j - 1] ? tw[j - 1] + (tw[j] - tw[j - 1]) * (y - ta[j - 1]) / (ta[j] - ta[j - 1]) : tw[j];
        }
        iw[i] = 1.0f / (w > 20.0f ? w : 20.0f);
        if (last <= tj) {  // (all of it haze: as the plan has it)
            al[i] = (float)p->b8[i], keep *= 1.0f - p->b[i];
            continue;
        }
        if (!in) {  // (nothing after the haze)
            al[i] = 0.0f;
            continue;
        }
        a = a0 + dy * (last - tj);
        b = (1.0f - (1.0f - a) / keep) * 255.0f + 0.5f, b = b > 0.0f ? (float)(int)b : 0.0f, b = b < 255.0f ? b : 255.0f;
        al[i] = b, keep *= 1.0f - b * (1.0f / 255.0f);
        if (keep < 1e-4f) keep = 1e-4f;
    }
}
// v3.91.2 MISTW: where one ray meets a landing's mist and the next one passes it, slice i lies on the landing here and somewhere near the eye there, with next to
// nothing in it: between the two it would hang in the air before a nearer wall (a bright rim). The emptier one takes the fuller one's place
static void FogFieldEven(FogSheetT *s, int n)
{
    float was[FOG_SH_R + 2][FOG_SH_C], top[FOG_SH_R + 2];
    int i, r, q, a, b;
    for (i = 0; i < n; ++i) {
        if (s->amax[i] < 4) continue;
        memcpy(was, s->iw[i], (size_t)s->nr * sizeof was[0]);
        for (top[0] = top[s->nr + 1] = 0.0f, r = 0; r < s->nr; ++r)  // (rows of this slice that hold nothing give nothing)
            for (top[r + 1] = 0.0f, q = 0; q < s->nc; ++q) top[r + 1] = s->k[i][r][q] > top[r + 1] ? s->k[i][r][q] : top[r + 1];
        for (r = 0; r < s->nr; ++r)
            for (q = 0; q < s->nc; ++q) {
                const float k = s->k[i][r][q], w0 = was[r][q];
                float w = w0;
                if (3.0f * k >= (float)s->amax[i] || (top[r] < 4.0f && top[r + 1] < 4.0f && top[r + 2] < 4.0f)) continue;
                for (a = r > 0 ? r - 1 : 0; a <= r + 1 && a < s->nr; ++a)
                    for (b = q > 0 ? q - 1 : 0; b <= q + 1 && b < s->nc; ++b) {
                        const float kn = s->k[i][a][b], t = kn >= 4.0f && was[a][b] < w0 ? 1.0f - 3.0f * k / kn : 0.0f, v = w0 + (was[a][b] - w0) * t;
                        if (t > 0.0f && v < w) w = v;
                    }
                s->iw[i][r][q] = w;
            }
    }
}
// v3.91.2 JOIN: the sky or the void lies behind every slice, so there only the sum counts. Shared out over all of them a slice has an alpha of
// 1 or 2, and 8-bit blending drops that on black: dark lines at the horizon, a dark rim round a roof's mist. So one slice in FOG_VOID_1 takes it
#define FOG_VOID_1 6
static void FogVoidPut(int n, float left, float *al)  // (v3.95.1 MIST: apart from FogVoidShare)
{
    const int N = (n + FOG_VOID_1 - 1) / FOG_VOID_1;
    float keep = 1.0f;
    int i;
    for (i = 0; i < n; ++i) {
        float b;
        if (i % FOG_VOID_1) { al[i] = 0.0f; continue; }
        b = (1.0f - powf(left > 1e-4f ? left : 1e-4f, (float)(i / FOG_VOID_1 + 1) / (float)N) / keep) * 255.0f + 0.5f;
        al[i] = b > 0.0f ? b < 255.0f ? (float)(int)b : 255.0f : 0.0f, keep *= 1.0f - al[i] * (1.0f / 255.0f), keep = keep > 1e-4f ? keep : 1e-4f;
    }
}
static void FogVoidShare(int n, float *al)
{
    float left = 1.0f;
    int i;
    for (i = 0; i < n; ++i) left *= 1.0f - al[i] * (1.0f / 255.0f);
    FogVoidPut(n, left, al);
}
// v3.95.1 MIST: what is left (1: all) of a pixel with nothing behind it in a closed room: it is hidden like a wall that stands where the ray leaves the floor
static float FogRayVoid(const FogCurveT *c, const FogGroundT *g, const FogRayT *r, float xf, float yf)
{
    const float w = FogFieldLeave(g, (2.0f * xf - 1.0f) / g->p0, (1.0f - 2.0f * yf) / g->p5, r), top = FogCurveCap(c), a = FogCurveAt(c, g->voidW);
    const float hide = FogFieldBeside(g, (2.0f * xf - 1.0f) / g->p0, (1.0f - 2.0f * yf) / g->p5, r, w, w > 0.0f ? FogRayHide(g, r, w) : 0.0f);  // v3.123.0 MIST: + beside it
    return 1.0f - top + (top - (a < top ? a : top)) * (1.0f - hide);
}
static void FogSheetVoid(FogSheetT *s, int n, int own)  // FogVoidShare for a sheet that is made (no second grid); own: + s->vd, else all of the ray (the open sky)
{
    float al[FOG_SLICES_MAX];
    int i, r, q;
    for (i = 0; i < n; ++i) s->amax[i] = 0, s->r0[i] = 0;  // (r0: the slice may have had nothing in the upper rows)
    for (r = 0; r < s->nr; ++r)
        for (q = 0; q < s->nc; ++q) {
            for (i = 0; i < n; ++i) al[i] = s->k[i][r][q];
            if (own) FogVoidPut(n, s->vd[r][q], al);
            else FogVoidShare(n, al);
            for (i = 0; i < n; ++i) if ((s->k[i][r][q] = al[i]) > (float)s->amax[i]) s->amax[i] = (unsigned char)al[i];
        }
}
// v4.8.0 EDGE: where the room's layers shape the mist every ray of the view has the same steps: slice i raises the fog from Y(i) to Y(i + 1), and a ray that ends before that
// gives it only what is left. Shared out over each ray's own sum (FogMistRay, FogMistIn, FogFieldShare) a slice had another alpha and another place on every vertex: rounded to 255ths
// each, and quite apart beside a hill or a ledge, between two vertices they came to several levels too much or too little, in patches as wide as a column of the grid, which
// stands still on the screen while the world moves under it: the mist flickered as the camera turned. The first step is the haze's own (p->q: the air over the mist, and
// the mist before her feet, show no lines), and each is a little larger than the one before it, up to Y(n) = the most this view can have
static void FogFieldSteps(const FogCurveT *c, const FogGroundT *g, const FogPlanT *p, float *Y)
{
    const float cap = FogCurveCap(c), top = cap - (cap - (c->aFar < cap ? c->aFar : cap)) * (1.0f - g->fl.far_), n = (float)p->n, s = top < n * (1.0f - p->q) ? top / n : 1.0f - p->q;
    int i;
    for (i = 0; i <= p->n; ++i) Y[i] = (float)i * s + (top - n * s) * (float)(i * i) / (n * n);
}
static void FogFieldSlices(const FogCurveT *c, const FogGroundT *g, const FogRayT *r, const FogPlanT *p, const float *Y, float *iw, float *al)
{
    float tw[FOG_RAY_L + FOG_RAY_K], ta[FOG_RAY_L + FOG_RAY_K], keep = 1.0f;
    const int n = FogRayTab(c, g, r, p, (int)p->nh, tw, ta);
    const float a1 = ta[n - 1];
    int i, j;
    for (i = j = 0; i < p->n; ++i) {
        const float a = Y[i + 1] < a1 ? Y[i + 1] : a1, a0 = Y[i] < a1 ? Y[i] : a1;
        float y = a0 + (a - a0) * (0.5f + r->j0 * p->jc[i] + r->j1 * p->js[i]), b, w;
        y = y < a1 ? y : a1;
        while (j > 0 && ta[j - 1] >= y) --j;
        while (j < n - 1 && ta[j] < y) ++j;
        if (!j) {  // (over the layers: the haze)
            w = FogWaveOut(g, c, r, FogCurveInv(c, y < c->aFar ? y : c->aFar) + c->wOff);
            w = w < tw[0] ? w : tw[0];
        } else w = ta[j] > ta[j - 1] ? tw[j - 1] + (tw[j] - tw[j - 1]) * (y - ta[j - 1]) / (ta[j] - ta[j - 1]) : tw[j];
        iw[i] = 1.0f / (w > 20.0f ? w : 20.0f);
        b = (1.0f - (1.0f - a) / keep) * 255.0f + 0.5f, b = b > 0.0f ? (float)(int)b : 0.0f, b = b < 255.0f ? b : 255.0f;
        al[i] = b, keep *= 1.0f - b * (1.0f / 255.0f);
        if (keep < 1e-4f) keep = 1e-4f;
    }
}
// ... and where a ray ends before slice i begins, the slice has nothing in it: it lies there as far off as on the vertices beside it that have it. At that ray's own end
// it would stand before or behind what those show, and between the two lie over an edge that hides it, or under a ground it should cover
static void FogFieldFill(FogSheetT *s, int n)
{
    int i, r, q, a, b;
    for (i = 0; i < n; ++i)
        for (r = s->r0[i]; r < s->nr; ++r)  // (r0: the row over the first that has it)
            for (q = 0; q < s->nc; ++q) {
                float sum = 0.0f, w = 0.0f;
                if (s->k[i][r][q] > 0.0f) continue;
                for (a = r > 0 ? r - 1 : 0; a <= r + 1 && a < s->nr; ++a)
                    for (b = q > 0 ? q - 1 : 0; b <= q + 1 && b < s->nc; ++b) sum += s->k[i][a][b], w += s->k[i][a][b] * s->iw[i][a][b];
                if (sum > 0.0f) s->iw[i][r][q] = w / sum;
            }
}
// the grid and every slice's depth on it; the area x0 .. x1, y0 .. y1 is given in fractions of the view; lit: rows above the layer too
static void FogSheetMake(const FogCurveT *c, const FogGroundT *g, const FogPlanT *p, float x0, float y0, float x1, float y1, int lit,
                         FogSheetT *s)
{
    const float h0 = (g->floorY - g->c) * g->up, mIn = h0 > g->fl.H ? (h0 - g->fl.H) / (p->nh > 0.0f ? FOG_MIST_W1 : c->wFar + c->wOff) : 0.0f;  // v3.90 FOG: + Low Mist
    const int more = g->fld && (g->fld->n > 1 || FogFieldFar(g->fld) || (g->fld->n && FogFieldY(g, &g->fld->L[0]) != g->floorY));  // (v3.93.1 MIST: + one floor alone that is not hers)
     // v3.91.2 MISTW: other floors, a far house front: a little over the horizon too
    const float mTop = more ? mIn < -FOG_FLD_K ? mIn : -FOG_FLD_K : mIn;
    float hx = g->f[2] > 1.0f ? 0.5f + 0.5f * g->p0 * g->f[0] / g->f[2] : 0.5f, yt = y1;
    float Y[FOG_SLICES_MAX + 1];
    int i, r, q, up = g->wv.on ? FOG_SH_UP : lit ? 5 : 1, world = 0, steps;
    hx = !(hx > x0 + 0.1f * (x1 - x0)) ? x0 + 0.1f * (x1 - x0) : hx > x1 - 0.1f * (x1 - x0) ? x1 - 0.1f * (x1 - x0) : hx;
    s->nc = FOG_SH_C;
    for (q = 0; q < FOG_SH_C; ++q) {
        const float u = 2.0f * (float)q / (float)(FOG_SH_C - 1) - 1.0f, t = fabsf(u), e = 0.35f * t + 0.65f * t * t;
        s->xf[q] = u < 0.0f ? hx - (hx - x0) * e : hx + (x1 - hx) * e;
    }
    for (q = 0; q < FOG_SH_C; q += FOG_SH_C - 1) {  // where the layer begins on the screen (its height is straight across it: the two sides)
        FogRayT a, b;
        FogRayMake(g, s->xf[q], y0, &a), FogRayMake(g, s->xf[q], y1, &b);
        if (a.m >= mTop) yt = y0;
        else if (b.m > mTop && y0 + (y1 - y0) * (mTop - a.m) / (b.m - a.m) < yt) yt = y0 + (y1 - y0) * (mTop - a.m) / (b.m - a.m);
    }
    s->nr = 0;
    if (g->in && g->fl.far_ > 0.0f) {  // v3.91 MIST: the eye is in it: the rows stand closest round the horizon, above it too
        FogRayT a, b;
        int nu;
        float dm;
        FogRayMake(g, hx, y0, &a), FogRayMake(g, hx, y1, &b);
        yt = b.m > a.m ? y0 + (y1 - y0) * (0.0f - a.m) / (b.m - a.m) : y0, yt = yt < y0 ? y0 : yt > y1 ? y1 : yt;
        nu = yt <= y0 + 1e-4f ? 0 : yt >= y1 - 1e-4f ? FOG_SH_R - 1 : 15;
        dm = b.m > a.m ? (h0 > 6.0f * g->s ? h0 : 6.0f * g->s) / (FOG_LOW_ROW * g->s) * (y1 - y0) / (b.m - a.m) : 1.0f;
        if (more && FogFieldRows(g, y0, yt, nu, 1.5f, s->yf)) s->nr = nu;  // v3.93.1 MIST
        else for (r = 0; r < nu; ++r) s->yf[s->nr++] = r ? yt - (yt - y0) * powf(1.0f - (float)r / (float)nu, 1.5f) : y0;
        for (q = FOG_SH_R - s->nr, r = 0; r < q; ++r) s->yf[s->nr++] = r == q - 1 ? y1 : yt + dm * (powf(1.0f + (y1 - yt) / dm, (float)r / (float)(q - 1)) - 1.0f);  // (even in the logarithm of the floor's distance)
        goto rows;
    }
    if (g->wv.on && yt >= y1 - 1e-4f) up = FOG_SH_ALL - 1;  // v3.89 FA2
    if (more && FogFieldUp(g)) up = yt >= y1 - 1e-4f ? FOG_SH_R - 1 : FOG_SH_ALL + 2;  // v3.91.2 MISTW: a floor over the eye
    if (yt > y0 + 1e-4f && more && FogFieldRows(g, y0, yt, up, 1.0f, s->yf)) s->nr = up;  // v3.93.1 MIST
    else if (yt > y0 + 1e-4f)
        for (r = 0; r < up; ++r) s->yf[s->nr++] = y0 + (yt - y0) * (float)r / (float)up;
    if (yt >= y1 - 1e-4f) s->yf[s->nr++] = y1;
    else
        for (q = FOG_SH_R - s->nr, r = 0; r < q; ++r) s->yf[s->nr++] = r == q - 1 ? y1 : yt + (y1 - yt) * powf((float)r / (float)(q - 1), 1.3f);
rows:
    s->mist = p->nh > 0.0f, memset(s->amax, 0, sizeof s->amax);  // v3.90 FOG
    for (i = 0; i < p->n; ++i) s->r0[i] = s->nr - 1;
    steps = s->mist && more && !g->sky;
    if (steps) FogFieldSteps(c, g, p, Y);
    for (r = 0; r < s->nr; ++r)
        for (q = 0; q < s->nc; ++q) {
            float iw[FOG_SLICES_MAX], k[FOG_SLICES_MAX];
            FogRayT ray;
            FogRayMake(g, s->xf[q], s->yf[r], &ray), world |= ray.fn;
            if (s->mist && g->voidW > 0.0f) s->vd[r][q] = FogRayVoid(c, g, &ray, s->xf[q], s->yf[r]);  // v3.95.1 MIST
            FogRayWave(g, s->xf[q], s->yf[r], &ray);  // v3.89 FA2
            if (steps) {  // v4.8.0 EDGE
                if (!ray.fn && !g->in && ray.h0 > g->fl.H && ray.m > 1e-6f) {  // (as in FogMistRay)
                    ray.tot *= 1.0f - FogEaseT(((ray.h0 - g->fl.H) / ray.m - FOG_MIST_W0) / (FOG_MIST_W1 - FOG_MIST_W0));
                    if (g_fogEnd.w1 > 0.0f) ray.tot *= FogEndMist((ray.h0 - g->fl.H) / ray.m, ray.h0 - g->fl.H);
                }
                FogFieldSlices(c, g, &ray, p, Y, iw, k);
            } else if (s->mist) FogMistRay(c, g, &ray, p, iw, k);  // v3.90 FOG
            if (s->mist && g->sky) FogVoidShare(p->n, k);  // v3.91.2 JOIN
            if (!s->mist) FogRayDepths(c, g, &ray, p, iw, k);
            for (i = 0; i < p->n; ++i) {
                if (s->mist && k[i] > (float)s->amax[i]) s->amax[i] = (unsigned char)k[i];
                if (s->mist && k[i] > 0.0f && s->r0[i] >= r) s->r0[i] = r > 0 ? r - 1 : 0;  // (nothing of this slice higher up: not drawn there; v3.91 MIST: >=: a slice in the last row alone was a draw of no triangles, count -2)
                s->iw[i][r][q] = iw[i], s->k[i][r][q] = k[i];
                if (!s->mist && (k[i] != 1.0f || fabsf(iw[i] * p->w[i] - 1.0f) > 1e-4f) && r - 1 < s->r0[i]) s->r0[i] = r > 0 ? r - 1 : 0;
            }
        }
    if (steps) FogFieldFill(s, p->n);  // v4.8.0 EDGE
    else if (s->mist && world) FogFieldEven(s, p->n);  // v3.91.2 MISTW
}
// ---------------------------------------------------------------- v3.89 FA: one fog, everything it is made of (the contract: NOTES_FA.md)
// FogFrame fills one FogLookT a frame and draws only from it. FogLookCustom: the fog of v3.87's rows. A fog type fills its own.
typedef struct {
    FogWeightT weight;               // how much (FogCurveMakeW): the only thing that decides what is hidden
    unsigned nearRgb, farRgb;        // the colour of the nearest and the farthest slice (FogLookRgb)
    int ground;                      // height profile: FOG_GR_*, 0 none ...
    FogFloorT floor;                 // ... and its layer
    float wind[2];                   // movement: the noise's drift x these (across, up); 1 = as v3.87
    int scatter;                     // FOGS_*: lit by the lamps round it
    int noise;                       // texture: 1 = the slices carry the two noise stages (their mean divided out)
    int wisps, flecks;               // WSP_*; flakes / embers: how many
    // v3.89 FB: only a fog type (fogtype_sim.h FogLookType) fills these; 0 = the Custom fog
    int type;                        // FTY_*
    float up;                        // thicker overhead by this
    float litK, litCap, lampP;       // Scatter's strength and its most; a lamp's own glow x what the fog leaves of it ^ lampP (0: 2)
} FogLookT;
static unsigned FogLookRgb(const FogLookT *l, int i, int n)
{
    unsigned out = 0;
    int s;
    if (l->nearRgb == l->farRgb || n < 2) return l->nearRgb & 0xFFFFFFu;
    for (s = 0; s <= 16; s += 8) {
        const float a = (float)(l->nearRgb >> s & 255u), b = (float)(l->farRgb >> s & 255u);
        out |= (unsigned)(a + (b - a) * (float)i / (float)(n - 1) + 0.5f) << s;
    }
    return out;
}
static void FogLookCustom(const FogWeightT *w, int cplx, unsigned rgb, int ground, int scatter, int wisps, FogLookT *l)
{
    memset(l, 0, sizeof *l);
    l->weight = *w, l->nearRgb = l->farRgb = rgb & 0xFFFFFFu;
    l->ground = ground > FOG_GR_OFF && ground < FOG_GR_N ? ground : FOG_GR_OFF, l->floor = kFogFloor[l->ground];
    l->wind[0] = l->wind[1] = 1.0f;
    l->scatter = scatter, l->noise = cplx != 0, l->wisps = wisps;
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
