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

enum { FOG_OFF, FOG_LOW, FOG_MEDIUM, FOG_HIGH, FOG_ULTRA, FOG_N };                  // [ScreenEffects] Fog
enum { FOGD_LOW, FOGD_MEDIUM, FOGD_HIGH, FOGD_N };                                   // [ScreenEffects] FogDensity
enum { FOGC_WORLD, FOGC_GREY, FOGC_WHITE, FOGC_BLACK, FOGC_BROWN, FOGC_GREEN, FOGC_BLUE, FOGC_RED, FOGC_N };  // FogColour
enum { FOGS_OFF, FOGS_LOW, FOGS_HIGH, FOGS_N };                                      // [ScreenEffects] FogScatter
static const char *const kFogName[FOG_N] = { "Off", "Low", "Medium", "High", "Ultra" };
static const char *const kFogDenName[FOGD_N] = { "Low", "Medium", "High" };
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
#define FOG_EASE_S 0.5f       // the fade at phase changes (cut-scene in / out, pause), seconds
// the most the fog hides, per level (LAYOUT_380 3.9: about 25, 50, 75 and 90 %)
static const float kFogMaxA[FOG_N] = { 0.0f, 0.25f, 0.50f, 0.75f, 0.90f };
// per density: the view depth where the fog begins and the span (last slice / first slice). SH4's view units: her figure is
// 170 high (dof.inc DOF_FIG_H), a room is about 1500 .. 6000 deep.
static const float kFogStart[FOGD_N] = { 1400.0f, 800.0f, 420.0f };
static const float kFogSpan[FOGD_N] = { 4.0f, 4.5f, 5.0f };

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
    s = kFogStart[density] * (level == FOG_ULTRA ? FOG_ULTRA_K : 1.0f);
    if (playerW > 0.0f && playerW == playerW && playerW * FOG_PLAYER_K > s) s = playerW * FOG_PLAYER_K;
    return s;
}
// layer alphas from cumulative ones (see the header): b[i] = 1 - (1 - A[i]) / (1 - A[i - 1]); A below 1 always (max 0.9)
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
static int FogMakePlan(int level, int density, float playerW, float k, int n, FogPlanT *p)
{
    int i;
    float maxA, span;
    p->n = 0;
    p->start = 0.0f;
    if (level <= FOG_OFF || level >= FOG_N || !(k > 0.0f)) return 0;
    if (k > 1.0f) k = 1.0f;
    if (n < 2) n = 2;
    if (n > FOG_SLICES_MAX) n = FOG_SLICES_MAX;
    if (density < 0 || density >= FOGD_N) density = FOGD_DEF;
    maxA = kFogMaxA[level] * k;
    span = kFogSpan[density];
    p->start = FogStartW(level, density, playerW);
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
// no screenfx enum). spec: 0 none, 1 Night Vision / Night Mono, 2 Thermal Vision, 3 Spirit Vision
enum { FOGX_NONE, FOGX_NV, FOGX_THERMAL, FOGX_SPIRIT, FOGX_N };
static const char *const kFogSpecName[FOGX_N] = { "no special filter", "Night Vision", "Thermal Vision", "Spirit Vision" };
// v3.80 E4b: Spirit Vision 0 = no fog (its edge pass turned the fog's depth steps into lines; depth of field stays out too)
static const float kFogSpecK[FOGX_N] = { 1.0f, 0.6f, 0.5f, 0.0f };
static const unsigned kFogSpecRgb[FOGX_N] = { 0, 0x808080u, 0x10141Cu, 0xD0D8E0u };  // NV: neutral grey; Thermal: cold near-black; Spirit: pale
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

// ---------------------------------------------------------------- v3.80 E4b: Fog Scatter (lights glow into the fog)
// dof.inc FogScatter: depth of field's blur chain (its quarter-size step of the eighth: the widest blur) of the FOGGED picture
// is added back over the fogged region with the same depth-tested slice quads, ZFUNC GREATER, blend SRCCOLOR / ONE and the
// quad's colour = blur x d: each layer adds (blur x d)^2 = d^2 x blur^2, so bright lamps glow and dim walls gain almost
// nothing. The glow beyond slice i follows the fog there: G[i] = FOG_SCAT_TOP x Low / High x the filter's factor x a[i]; the
// layer weight g[i] = G[i] - G[i - 1], drawn as d = sqrt(g). Before the first slice (her, and everything near) none.
#define FOG_SCAT_TOP 0.6f  // High: the glow's weight per unit of fog alpha (Ultra's 0.9 -> 0.54 x blur^2)
static const float kFogScatK[FOGS_N] = { 0.0f, 0.5f, 1.0f };  // Off, Low (half of High), High
static const float kFogScatSpecK[FOGX_N] = { 1.0f, 0.5f, 0.0f, 0.0f };  // none, Night Vision / Mono 0.5, Thermal 0, Spirit 0 (no fog)
typedef struct {
    int n;                            // = the fog plan's slices (0: nothing to draw)
    float g[FOG_SLICES_MAX];          // the layer weights
    unsigned char d8[FOG_SLICES_MAX]; // sqrt(g) as the quad's grey (0 .. 255)
    float top;                        // the planned glow weight beyond the last slice
} FogScatT;
static float FogScatFactor(int scat, int spec)
{
    if (scat <= FOGS_OFF || scat >= FOGS_N) return 0.0f;
    if (spec < 0 || spec >= FOGX_N) spec = FOGX_NONE;
    return FOG_SCAT_TOP * kFogScatK[scat] * kFogScatSpecK[spec];
}
// 1 = something to draw
static int FogScatPlan(const FogPlanT *p, int scat, int spec, FogScatT *s)
{
    const float f = FogScatFactor(scat, spec);
    float prev = 0.0f;
    int i, any = 0;
    s->n = 0, s->top = 0.0f;
    if (!(f > 0.0f) || p->n <= 0) return 0;
    for (i = 0; i < p->n; ++i) {
        const float G = f * p->a[i];
        const float g = G > prev ? G - prev : 0.0f;
        const float v = sqrtf(g) * 255.0f + 0.5f;
        s->g[i] = g;
        s->d8[i] = (unsigned char)(v > 255.0f ? 255 : (int)v);
        any |= s->d8[i] != 0;
        prev = G > prev ? G : prev;
    }
    s->n = p->n, s->top = prev;
    return any;
}
// the glow weight at view depth w as drawn (the 8-bit greys squared, summed over the slices passed)
static float FogScatAt(const FogPlanT *p, const FogScatT *s, float w)
{
    int i;
    float g = 0.0f;
    for (i = 0; i < s->n && i < p->n; ++i)
        if (w > p->w[i]) g += ((float)s->d8[i] / 255.0f) * ((float)s->d8[i] / 255.0f);
    return g;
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
