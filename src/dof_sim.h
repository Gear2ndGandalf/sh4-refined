// v3.43 DF343: depth of field by depth slices, the pure logic (no Windows, no game memory; test\dof_sim_test.c).
// dof.inc does the device work. staging/v343_feedback/w4_dof/PLAN.md.
//
// The idea (USER_FEEDBACK_v342 / v341: "Refined native depth slices"): right after the 3D scene and the game's own
// cut-scene depth of field (0x566AE0) and before the light grid (0x433F00 at 0x4EFBDC) writes its 2D depth over the
// screen, the stored depth is still the scene's: z = P22 + P32 / w (reversed: near 1, far 0; P = cam+0xA0 = 0x12E3ED0,
// w = the view depth). Full-screen quads at the z of chosen view depths (the slices), depth-tested, colour off, write a
// code into the top four stencil bits where the scene is farther (far slices, ZFUNC GREATER, drawn near to far: the
// farthest passed slice wins) or nearer (near slices, ZFUNC LESS, drawn far to near). Then a blurred copy of the scene
// (half / quarter / eighth size) is drawn where each code is (stencil EQUAL): more blur farther from the focus.
// The focus F is the player's view depth (cut-scenes: the scene's own focus distance when its camera track has one, else
// the player); the slices sit at F x a ratio, so the fall-off follows the focus.
// v3.47 DF347: the blur eases in: thin slices a quarter level apart, the next level blended over the one below (below,
// "slices and codes"); far and near are marked and composed one after the other. staging/v347_feedback/w2_dof/PLAN.md.
#ifndef DOF_SIM_H
#define DOF_SIM_H
#include <math.h>
#include <string.h>
#include <stdlib.h>  // v3.71 DF371: abs (DofFeatherWidth)

// ---------------------------------------------------------------- settings
enum { DOF_OFF, DOF_CUT, DOF_ALWAYS, DOF_MODE_N };
static const char *const kDofModeName[DOF_MODE_N] = { "Off", "Cut-scenes", "Always" };
// v3.45 QS345: Low is new and gentler; Medium = v3.43 / v3.44's Low (the same levels); High unchanged
// v3.59 DF359 (USER_FEEDBACK_v358: "Weaken Depth of Field Medium and High a bit. Add an Ultra parameter."): Medium and High
// are a bit gentler (kDofRamp below); Ultra is new and exactly v3.45 .. v3.58's High. The ini words stay: "High" is the
// new High (no migration: the user asked for weaker), "Ultra" (or 3) is the new word.
enum { DOFS_LOW, DOFS_MEDIUM, DOFS_HIGH, DOFS_ULTRA, DOFS_N };  // v3.59 DF359: + Ultra
static const char *const kDofStrName[DOFS_N] = { "Low", "Medium", "High", "Ultra" };  // v3.59 DF359
#define DOF_STR_VER 345  // v3.45 QS345: the hidden [ScreenEffects] DofStrengthV marker (absent / lower: a v3.43 / v3.44 value)
// v3.59 DF359: the marker written from now on. 345 .. 358 on disk: a value v3.45 .. v3.58 wrote (their Medium / High were
// stronger): read as it says (no migration), the change logged once, the marker raised to 359. DOF_STR_VER stays the
// legacy threshold (below 345: v3.43 / v3.44's Low / 1).
#define DOF_STR_MARK 359
#define DOF_STR_MARK_S "359"

static int DofEqI(const char *a, const char *b)
{
    for (; *a && *b; ++a, ++b) {
        char x = *a, y = *b;
        if (x >= 'A' && x <= 'Z') x = (char)(x - 'A' + 'a');
        if (y >= 'A' && y <= 'Z') y = (char)(y - 'A' + 'a');
        if (x != y) return 0;
    }
    return *a == *b;
}
// [ScreenEffects] DepthOfField: Off / Cut-scenes / Always (also 0 / 1 / 2, "Cutscenes", "Cut scenes", "On" = Always);
// -1 = not a value (the caller keeps Off and logs it)
static int DofParseMode(const char *s)
{
    if (!s || !s[0]) return -1;
    if (DofEqI(s, "Off") || DofEqI(s, "0") || DofEqI(s, "None")) return DOF_OFF;
    if (DofEqI(s, "Cut-scenes") || DofEqI(s, "Cutscenes") || DofEqI(s, "Cut scenes") || DofEqI(s, "1")) return DOF_CUT;
    if (DofEqI(s, "Always") || DofEqI(s, "On") || DofEqI(s, "2")) return DOF_ALWAYS;
    return -1;
}
// [ScreenEffects] DofStrength: Low / Medium / High (0 / 1 / 2). v3.45 QS345: legacy = 1 (no DofStrengthV marker: a
// value v3.43 / v3.44 wrote, when there were only Low / High = 0 / 1): their Low (0) is v3.45's Medium, their 1 High.
static int DofParseStrength(const char *s, int legacy)
{
    if (!s || !s[0]) return -1;
    if (DofEqI(s, "Low") || DofEqI(s, "0")) return legacy ? DOFS_MEDIUM : DOFS_LOW;
    if (DofEqI(s, "Medium") || DofEqI(s, "Med")) return DOFS_MEDIUM;
    if (DofEqI(s, "1")) return legacy ? DOFS_HIGH : DOFS_MEDIUM;
    if (DofEqI(s, "High") || DofEqI(s, "2")) return DOFS_HIGH;
    if (DofEqI(s, "Ultra") || DofEqI(s, "3")) return DOFS_ULTRA;  // v3.59 DF359 (no legacy meaning: v3.43 .. v3.58 had none)
    return -1;
}
// v3.59 DF359: the start's one-time note. marker = DofStrengthV on disk (0 absent), v = the strength read, had = a value
// was in the ini. Returns 1 when the marker must be raised to DOF_STR_MARK (anything older on disk; never under the
// fallback: the caller passes 0 for it); *note = 1 when the user's stored Medium / High now looks a bit gentler (log it).
static int DofStrNotice(int marker, int v, int had, int *note)
{
    *note = had && marker < DOF_STR_MARK && (v == DOFS_MEDIUM || v == DOFS_HIGH);
    return marker < DOF_STR_MARK;
}
// v3.45 QS345: the one-time migration. s = the ini text, marker = [ScreenEffects] DofStrengthV (0 = absent). Returns the
// strength (-1 = not a value) and *rewrite = 1 when the line must be written as kDofStrName[result] (a legacy value whose
// text is not already that name: "Low", "0" -> "Medium", "1" -> "High"), *mark = 1 when the marker must be written.
// v3.45 QS345-03 (Codex inspection 3): how a chosen strength is written. Medium and High read the same with or without
// the DofStrengthV marker; only "Low" differs (legacy = Medium, v3.45 = the new Low). DOFW_VALUE: the marker is on disk,
// write the value only. DOFW_VALUE_MARK: an unambiguous value first, then the marker (a failure of either leaves a valid,
// same-meaning ini). DOFW_MARK_VALUE: a new Low, the marker first, then the value; if the value fails the marker is taken
// back, so the value still on disk keeps the meaning it had.
enum { DOFW_VALUE, DOFW_VALUE_MARK, DOFW_MARK_VALUE };
static int DofStrWriteOrder(int v, int markedOnDisk)
{
    return markedOnDisk ? DOFW_VALUE : v == DOFS_LOW ? DOFW_MARK_VALUE : DOFW_VALUE_MARK;
}
static int DofStrMigrate(const char *s, int marker, int *rewrite, int *mark)
{
    const int legacy = marker < DOF_STR_VER, v = DofParseStrength(s, legacy);
    *rewrite = legacy && v >= 0 && !DofEqI(s, kDofStrName[v]);
    *mark = legacy;
    return v;
}

// ---------------------------------------------------------------- slices and codes (v3.47 DF347: the blur eases in)
// v3.43 .. v3.46 gave each stencil code a whole blur level, so the blur began with an edge where the first blurred slice
// lay (Medium: sharp to half size at once at F x 1.6) and stepped again at each next level. v3.47 DF347 (USER_FEEDBACK_v346
// 2: "the DoF should be eased into, but currently has a hard starting point"): every level is reached through four thin
// slices a quarter level apart; the composite draws the level below opaque and blends the next one over it at 25 / 50 /
// 75 % (bloom's proven up-step shader kPsPpUp, SRCALPHA blend), so no step anywhere is more than a quarter level, near
// and far, at Low / Medium / High. Each ramp is centred (in log distance) on v3.46's step: about the same blur, eased in.
// The distances lie on a grid of 1/24 octave: a slice at grid g sits at the view depth F x 2^(g / 24) (far g > 0, near
// g < 0). The far side and the near side are marked and composed one after the other (each up to 15 codes in the top
// four stencil bits, cleared in between). Code c (1..n) of a side: the pixel lies beyond that side's c-th slice (far:
// farther, near: nearer) and not beyond the next; its blur is c quarter levels. Code 0: in focus (no slice passed). The
// game's own low stencil bits (shadow volumes) are never touched.
#define DOF_GRID 24              // grid steps an octave
#define DOF_Q 4                  // codes a level (quarter levels)
#define DOF_SIDE_N 15            // codes a side (the top four stencil bits: 1..15)
#define DOF_LEVELS 3             // 1 half size, 2 quarter size, 3 eighth size (drawn back up from a quarter-size step)
#define DOF_STENCIL_SHIFT 4
#define DOF_STENCIL_MASK 0xF0u
enum { DOF_FAR, DOF_NEAR, DOF_SIDES };
static const char *const kDofSideName[DOF_SIDES] = { "far", "near" };
typedef struct { int n; signed char g[DOF_SIDE_N]; } DofRampT;  // a side's slices (grid units), from the focus outwards
// v3.59 DF359: Medium and High a bit gentler, Ultra = v3.58's High slice for slice. Measured as the blur's width (the
// level's radius: half size 1, quarter 2, eighth 4; a quarter step lerps) summed over the view (far F .. 4 F, near F ..
// F / 2, test\dof_sim_test.c TestStrength): Medium 76 % of v3.58's (-24 %), High 80 % (-20 %). Medium: the far blur starts
// a little later (F x 1.59, was 1.41) and tops out at 1.5 levels (was 2), its near side is Low's (as before: Low never
// blurs more than Medium). High: the far blur starts at F x 1.22 (was 1.12) and tops out at 2.75 levels (was 3), the near
// side at F x 0.73 (was 0.79) up to 1.75 levels (was 2). Every slice is one of v3.58's grid steps (none new: the pause's
// depth map has 25 of v3.58's 30 band steps, DOF_BAND_MAX 31). A ramp may end between two levels now (Medium 6 far codes, High
// 11 / 7): the composite blends its last code over the level below, as every other quarter step.
static const DofRampT kDofRamp[DOFS_N][DOF_SIDES] = {
    /* Low, half size only (v3.46: at once at F x 2.2 far, 0.5 near) */
    { { 4, { 22, 25, 28, 31 } }, { 4, { -20, -23, -26, -29 } } },
    /* Medium (v3.59 DF359: was { 12, 15, 18, 21, 35, 38, 41, 44 }: half then quarter size) */
    { { 6, { 16, 20, 22, 25, 41, 44 } }, { 4, { -20, -23, -26, -29 } } },
    /* High (v3.59 DF359: was v3.58's High, now Ultra; v3.79 E4: half way between Medium and Ultra, was { 7 10 13 16 18 20 22 24 28 30 31 } / { -11 -14 .. -29 }: 80 % of Ultra's width, now about half way) */
    { { 10, { 13, 16, 18, 20, 22, 24, 26, 28, 30, 31 } }, { 6, { -14, -17, -20, -23, -26, -29 } } },
    /* Ultra (v3.59 DF359) = v3.45 .. v3.58's High, up to an eighth (v3.46: 1.25, 1.6, 2.2 far; 0.7, 0.5 near) */
    { { 12, { 4, 7, 10, 13, 14, 16, 18, 20, 24, 26, 28, 30 } }, { 8, { -8, -11, -14, -17, -20, -23, -26, -29 } } },
};
static float DofGridR(int g) { return powf(2.0f, (float)g / (float)DOF_GRID); }  // the ratio w / F of grid g (v3.70's rule)
// v3.70.1 DF3701 (the Wall Boss room, stage 0x0B room 7: a fixed high camera, the focus F ~ 2200 = the player's view depth,
// right; staging/v3701/research/R3_WALLBOSS_DOF.md): the band was a fixed ratio of F at every focus, so under the game's far,
// high fixed cameras the room itself (the near walls, the pit, the wall above her) fell outside it, and the four quarter
// steps of a ramp (a depth ratio of 1.30) landed within a few pixels on the grazing pit wall: hard lines. A real lens focused
// far keeps a deep range sharp (hyperfocal behaviour); ours now does too, above DOF_F_DEEP: with k = F / DOF_F_DEEP the far
// slices move out by k and the near slices in by k (the near limit holds at its F = DOF_F_DEEP place: a near room stays
// sharp), and the grid is stretched around the focus by s = sqrt(k) (at most 1.5), so each ramp's steps spread over s times
// the depth (a softer transition where the depth runs fast per pixel). DOF_F_DEEP 1500: above the close third-person and the
// Shoulder cameras (F about 150 .. 1500; the tester's first frames 285 and 1074), below the far fixed shots (the Wall Boss
// room 2202). F <= DOF_F_DEEP: every slice exactly as v3.70 (k = s = 1: the same float operations, test\dof_sim_test.c
// TestDeep). The pause's depth map (DofMakeBandList) takes the same rule. Hidden [ScreenEffects] DofDeepFocus=0: v3.70's.
#define DOF_F_DEEP 1500.0f
#define DOF_DEEP_SMAX 1.5f
static int g_dofDeep = 1;  // hidden [ScreenEffects] DofDeepFocus (0: v3.70's rule, the band a fixed ratio of F at every focus)
static float DofDeepK(float F) { return g_dofDeep && F > DOF_F_DEEP ? F / DOF_F_DEEP : 1.0f; }
static float DofDeepS(float F)
{
    const float k = DofDeepK(F);
    return k >= DOF_DEEP_SMAX * DOF_DEEP_SMAX ? DOF_DEEP_SMAX : k > 1.0f ? sqrtf(k) : 1.0f;
}
// the view depth of grid g for focus F (far g > 0, near g < 0)
static float DofGridW(float F, int g)
{
    const float k = DofDeepK(F), s = DofDeepS(F), r = powf(2.0f, (float)g * s / (float)DOF_GRID);
    return g > 0 ? F * k * r : g < 0 ? F * r / k : F;
}
static int DofRampN(int strength, int side)
{
    return strength >= 0 && strength < DOFS_N && side >= 0 && side < DOF_SIDES ? kDofRamp[strength][side].n : 0;
}
// a code's blur in quarter levels (0: in focus, or not a code of that side)
static int DofCodeQ(int strength, int side, int code) { return code >= 1 && code <= DofRampN(strength, side) ? code : 0; }
// the whole level drawn opaque under a blur of q quarters: blend 1 = the level below (the next one is blended over it);
// blend 0 (the blend shader could not be made) = the nearest whole level (v3.46-like steps, centred on the ramps)
static int DofLevelLo(int q, int blend)
{
    const int L = q <= 0 ? 0 : blend ? q / DOF_Q : (q + DOF_Q / 2) / DOF_Q;
    return L > DOF_LEVELS ? DOF_LEVELS : L;
}
// the view depth of a side's code (0 = not a code)
static float DofSliceW(float F, int strength, int side, int code)
{
    if (!(F > 0.0f) || !DofCodeQ(strength, side, code)) return 0.0f;
    return DofGridW(F, kDofRamp[strength][side].g[code - 1]);  // v3.70.1 DF3701 (was F * DofGridR(g))
}
// the stored depth of view depth w (KB 147: z = P22 + P32 / w)
static float DofDepthAt(float w, float p22, float p32) { return w > 0.0f ? p22 + p32 / w : 0.0f; }
// the projection's z column is usable (0x41CB60: P22 = -n / (f - n) < 0, P32 = f n / (f - n) > 0)
static int DofProjOk(float p22, float p32)
{
    return p22 == p22 && p32 == p32 && p22 < 0.0f && p22 > -1.0f && p32 > 0.0f && p32 < 1.0e6f;
}

typedef struct { int code, g; float w, z; } DofSlice;
typedef struct {
    int n;                       // slices to mark, in drawing order (from the focus outwards: the last one passed wins)
    DofSlice s[DOF_SIDE_N];
    unsigned codes;              // bit c: code c can be in the stencil after the marking (bit 0: code 0)
    int maxQ;                    // the largest blur (quarters) a kept code has
} DofSideT;
typedef struct {
    DofSideT side[DOF_SIDES];    // far, then near
    int n;                       // slices of both sides
    int maxLevel;                // the deepest level drawn (1..3)
    unsigned levels;             // bit L: level L is drawn (opaque or blended)
} DofPlanT;
static void DofPlanSum(int strength, DofPlanT *pl)
{
    int sd, c;
    pl->n = pl->maxLevel = 0, pl->levels = 0;
    for (sd = 0; sd < DOF_SIDES; ++sd) {
        DofSideT *s = &pl->side[sd];
        s->maxQ = 0;
        pl->n += s->n;
        for (c = 1; c <= DOF_SIDE_N; ++c)
            if (s->codes >> c & 1u) {
                const int q = DofCodeQ(strength, sd, c), lo = DofLevelLo(q, 1), hi = q % DOF_Q && lo < DOF_LEVELS ? lo + 1 : lo;
                if (q > s->maxQ) s->maxQ = q;
                if (lo) pl->levels |= 1u << lo;
                if (hi) pl->levels |= 1u << hi;
                if (hi > pl->maxLevel) pl->maxLevel = hi;
            }
    }
}
// The slices for focus F (view units), strength, the projection's z column. A slice is kept only when its z lies strictly
// inside (0, 1) (between the far and the near plane: one past the far plane has nothing behind it, one in front of the
// near plane nothing in front of it). 0 = no plan (nothing to mark).
static int DofMakePlan(float F, float p22, float p32, int strength, DofPlanT *pl)
{
    int sd, c;
    memset(pl, 0, sizeof *pl);
    if (!(F > 0.0f) || !DofProjOk(p22, p32) || strength < 0 || strength >= DOFS_N) return 0;
    for (sd = 0; sd < DOF_SIDES; ++sd) {
        DofSideT *s = &pl->side[sd];
        s->codes = 1u;  // code 0 (nothing marked)
        for (c = 1; c <= DofRampN(strength, sd); ++c) {
            const float w = DofSliceW(F, strength, sd, c), z = DofDepthAt(w, p22, p32);
            if (z > 0.0f && z < 1.0f) {
                DofSlice *t = &s->s[s->n++];
                t->code = c, t->g = kDofRamp[strength][sd].g[c - 1], t->w = w, t->z = z;
                s->codes |= 1u << c;
            }
        }
    }
    DofPlanSum(strength, pl);
    return pl->n > 0;
}
// Every code of a strength, no depths (the page's preview: the depth map already holds the depths, DofBandTest).
static void DofPlanCodes(int strength, DofPlanT *pl)
{
    int sd, c;
    memset(pl, 0, sizeof *pl);
    if (strength < 0 || strength >= DOFS_N) return;
    for (sd = 0; sd < DOF_SIDES; ++sd) {
        DofSideT *s = &pl->side[sd];
        s->codes = 1u;
        for (c = 1; c <= DofRampN(strength, sd); ++c) {
            DofSlice *t = &s->s[s->n++];
            t->code = c, t->g = kDofRamp[strength][sd].g[c - 1];
            s->codes |= 1u << c;
        }
    }
    DofPlanSum(strength, pl);
}
// The code a pixel ends with after one side's marking (the emulation of the stencil, for the test): its slices in order
// (far: ZFUNC GREATER, slice z > stored z = the scene is farther; near: ZFUNC LESS), REPLACE: the last one passed.
static int DofEmulateCode(const DofSideT *s, int side, float storedZ)
{
    int i, c = 0;
    for (i = 0; i < s->n; ++i)
        if (side == DOF_FAR ? s->s[i].z > storedZ : s->s[i].z < storedZ) c = s->s[i].code;
    return c;
}

// The composite of one side, as draws (dof.inc DofCompose runs them in order): each whole level L opaque over every code
// from the first one whose blur reaches it (stencil LESSEQUAL: ref <= stored; the codes rise with the blur), then, for
// each code between two levels, the next level blended over at the code's fraction (stencil EQUAL). A pixel of blur q
// quarters ends as lerp(level q / 4, level q / 4 + 1, (q % 4) / 4), level 0 = the sharp scene. blend 0: the opaque draws
// only, each at the nearest whole level.
enum { DOFC_EQUAL, DOFC_FROM };
typedef struct { int level, func, code; float a; } DofOp;  // a: the blend weight (1 = opaque, no blend)
#define DOF_OPS_MAX (DOF_LEVELS + DOF_SIDE_N)
static int DofComposeOps(const DofSideT *s, int strength, int side, int blend, DofOp *op)
{
    int n = 0, L, c;
    for (L = 1; L <= DOF_LEVELS; ++L) {
        for (c = 1; c <= DOF_SIDE_N; ++c)
            if ((s->codes >> c & 1u) && DofLevelLo(DofCodeQ(strength, side, c), blend) >= L) break;
        if (c <= DOF_SIDE_N) op[n].level = L, op[n].func = DOFC_FROM, op[n].code = c, op[n].a = 1.0f, ++n;
    }
    if (blend)
        for (c = 1; c <= DOF_SIDE_N; ++c) {
            const int q = DofCodeQ(strength, side, c);
            if (!(s->codes >> c & 1u) || !(q % DOF_Q) || q / DOF_Q >= DOF_LEVELS) continue;
            op[n].level = q / DOF_Q + 1, op[n].func = DOFC_EQUAL, op[n].code = c, op[n].a = (float)(q % DOF_Q) / (float)DOF_Q, ++n;
        }
    return n;
}
// A frame's draws for a plan (after the copy and the blur chain's 4 passes): the stencil clears (one at the start, one
// between the sides, one at the end), the slices, the composite's draws. *comp = the composite's draws.
static int DofFrameDraws(const DofPlanT *pl, int strength, int blend, int *comp)
{
    DofOp op[DOF_OPS_MAX];
    int sd, n = 1, c = 0, sides = 0;
    for (sd = 0; sd < DOF_SIDES; ++sd)
        if (pl->side[sd].n) {
            n += pl->side[sd].n + (sides++ ? 1 : 0);
            c += DofComposeOps(&pl->side[sd], strength, sd, blend, op);
        }
    if (comp) *comp = c;
    return n + c + 1;
}

// ---------------------------------------------------------------- the depth map (the page's preview, v3.47 DF347)
// The pause's depth map holds, as alpha, a depth index independent of the strength: the count of the band grid's slices
// (every strength's slices, near and far, sorted) the scene is farther than, x 8. Any strength's code is then marked from
// it by an alpha test (far slice u: alpha >= (u + 1) x 8; near slice u: alpha <= u x 8), drawn in the side's order, so a
// strength changed on the page while paused still shows right.
#define DOF_BAND_MAX 31          // band slices the map can hold (alpha up to 248)
#define DOF_BAND_UNIT 8u
static int DofBandGrid(int *g)   // the sorted, distinct grid of every strength's slices (both sides); its count
{
    int s, sd, c, n = 0, i, j;
    for (s = 0; s < DOFS_N; ++s)
        for (sd = 0; sd < DOF_SIDES; ++sd)
            for (c = 0; c < kDofRamp[s][sd].n; ++c) {
                const int v = kDofRamp[s][sd].g[c];
                for (i = 0; i < n && g[i] < v; ++i) {}
                if (i < n && g[i] == v) continue;
                if (n >= DOF_BAND_MAX) return -1;  // (the test keeps this from happening)
                for (j = n; j > i; --j) g[j] = g[j - 1];
                g[i] = v, ++n;
            }
    return n;
}
static int DofBandIndex(int g)   // a slice's place in the band grid (-1: not in it)
{
    int b[DOF_BAND_MAX], n = DofBandGrid(b), i;
    for (i = 0; i < n; ++i)
        if (b[i] == g) return i;
    return -1;
}
static unsigned DofBandAlpha(int k) { return k <= 0 ? 0u : (unsigned)k * DOF_BAND_UNIT; }  // k slices passed
typedef struct { int n; DofSlice s[DOF_BAND_MAX]; } DofSliceList;
// The band grid's slices for focus F, near to far, each drawn (ZFUNC GREATER) with alpha (u + 1) x 8: the farthest one
// the scene lies behind wins. One past the far plane: not drawn (nothing is farther, as DofMakePlan drops it); one in
// front of the near plane: drawn at z 1 (everything is farther, as DofMakePlan's near side never marks in front of it).
static int DofMakeBandList(float F, float p22, float p32, DofSliceList *bl)
{
    int b[DOF_BAND_MAX], n, u;
    memset(bl, 0, sizeof *bl);
    n = DofBandGrid(b);
    if (!(F > 0.0f) || !DofProjOk(p22, p32) || n <= 0) return 0;
    for (u = 0; u < n; ++u) {
        const float w = DofGridW(F, b[u]);  // v3.70.1 DF3701: the far-focus rule, as DofSliceW (was F * DofGridR(g))
        float z = DofDepthAt(w, p22, p32);
        if (!(z > 0.0f)) continue;
        if (z > 1.0f) z = 1.0f;
        bl->s[bl->n].code = u + 1, bl->s[bl->n].g = b[u], bl->s[bl->n].w = w, bl->s[bl->n].z = z;
        ++bl->n;
    }
    return bl->n > 0;
}
// the alpha test marking a slice of `side` from the map: D3DCMP 7 GREATEREQUAL (far) or 4 LESSEQUAL (near), *ref. The
// map's alphas are multiples of 8: the reference sits half-way between two of them (far (u + 1) x 8 - 4, near u x 8 + 4),
// so a backend that rounds the sampled alpha by a few levels still marks the same pixels.
enum { DOFA_LESSEQUAL = 4, DOFA_GREATEREQUAL = 7 };
static int DofBandTest(int side, int g, unsigned *ref)
{
    const int u = DofBandIndex(g);
    if (u < 0) return *ref = 0, 0;
    if (side == DOF_FAR) return *ref = DofBandAlpha(u + 1) - DOF_BAND_UNIT / 2u, DOFA_GREATEREQUAL;
    return *ref = DofBandAlpha(u) + DOF_BAND_UNIT / 2u, DOFA_LESSEQUAL;
}
// v3.72 DH372: the focus's index in the map (the grid slices nearer than the focus: g < 0). A pixel with this alpha gets
// code 0 on both sides (sharp): the pause's map gives it to the pixels with no scene depth when the room's rule says so.
static int DofBandFocusIdx(void)
{
    int b[DOF_BAND_MAX], n = DofBandGrid(b), i, k = 0;
    for (i = 0; i < n; ++i) k += b[i] < 0;
    return k;
}
static int DofBandEmulate(const DofSideT *s, int side, unsigned alpha)  // the code the map marks (the test)
{
    int i, c = 0;
    for (i = 0; i < s->n; ++i) {
        unsigned ref;
        const int f = DofBandTest(side, s->s[i].g, &ref);
        if ((f == DOFA_GREATEREQUAL && alpha >= ref) || (f == DOFA_LESSEQUAL && alpha <= ref)) c = s->s[i].code;
    }
    return c;
}
// the card's sample depth (preview.dds: the floor plane, far at the top, the focus in the lower middle, near at the
// bottom): the grid g at a height y / h (0 top .. 1 bottom), and the map's index there
static float DofCardG(float y)
{
    static const float kY[4] = { 0.0f, 0.52f, 0.70f, 1.0f }, kG[4] = { 52.0f, 2.0f, -3.0f, -34.0f };
    int i;
    if (!(y > 0.0f)) return kG[0];
    for (i = 1; i < 4; ++i)
        if (y <= kY[i]) return kG[i - 1] + (kG[i] - kG[i - 1]) * (y - kY[i - 1]) / (kY[i] - kY[i - 1]);
    return kG[3];
}
static int DofCardBand(float y)
{
    int b[DOF_BAND_MAX], n = DofBandGrid(b), i, k = 0;
    const float g = DofCardG(y);
    for (i = 0; i < n; ++i) k += (float)b[i] < g;
    return k;
}

// ---------------------------------------------------------------- the stencil guard (DF343-001)
// Once the first stencil write of a frame (or of the preview) may have happened, our top bits must be cleared on every
// exit: a failed mark / composite and a fault included (restoring the device state does not restore stencil contents).
// Begin before the first write; End says whether the cleanup must run now (once: a second End, or one after a fault in
// the cleanup itself, does nothing).
typedef struct { int dirty, begun, cleaned; } DofStGuard;
static void DofStBegin(DofStGuard *g) { g->dirty = 1, ++g->begun; }
static int DofStEnd(DofStGuard *g)
{
    if (!g->dirty) return 0;
    g->dirty = 0;
    ++g->cleaned;
    return 1;
}

// ---------------------------------------------------------------- the restore plan (DF343-001b)
// A path that changed the render target, viewport or device states puts them back on every exit, a structured exception
// included, exactly once, in this order: the saved target (and its depth-stencil) set back; on it our stencil top bits
// cleared if a write may have happened; the saved states (FxRestore + the stencil / alpha-test states); the saved
// viewport; the target references released. The flags are cleared by the plan: a second call does nothing.
enum { DOFR_TARGET, DOFR_CLEAN, DOFR_STATE, DOFR_VIEWPORT, DOFR_RELEASE, DOFR_N };
typedef struct { int saved, rsSaved, held, dirty; } DofRestoreIn;  // held = a target reference is kept
static int DofRestorePlan(DofRestoreIn *f, int steps[DOFR_N])
{
    int n = 0;
    if (f->held) steps[n++] = DOFR_TARGET;
    if (f->held && f->dirty) steps[n++] = DOFR_CLEAN;
    if (f->saved || f->rsSaved) steps[n++] = DOFR_STATE;
    if (f->saved) steps[n++] = DOFR_VIEWPORT;
    if (f->held) steps[n++] = DOFR_RELEASE;
    f->saved = f->rsSaved = f->held = f->dirty = 0;
    return n;
}

// ---------------------------------------------------------------- the focus
#define DOF_F_MIN 200.0f        // the focus is never nearer (the slices would crowd the camera)
#define DOF_F_MAX 20000.0f
// v3.43 .. v3.51: the player nearer than DOF_F_NOFOCUS was taken for a first-person view: no focus, no blur. v3.52 FX352
// (USER_FEEDBACK_v351 D3: 10639 frames of "nearer than 150" were close third-person cameras, e.g. the Subway World's,
// the companion Eileen filling the frame): first person is the game's own state only (the gate: Room 302's camera
// CameraFp, stages 1 / 0x0A by the camera dispatch 0x4FF900; a view of another place: the room's geometry off). A close
// player (0 < w <= DOF_F_NOFOCUS) is DOFF_CLOSE: the focus on her (DofFocusStep clamps it to DOF_F_MIN), the far side
// only (nothing between her and the near plane 50 is blurred: DofPlanFarOnly). A cut-scene's own focus still needs
// more than DOF_F_NOFOCUS (its small values are not proven to be distances).
#define DOF_F_NOFOCUS 150.0f    // v3.52 FX352: the player nearer than this: close to the camera (DOFF_CLOSE), not first person
#define DOF_F_TAU 0.25f         // s: the focus follows in log space (no pumping on a camera cut: a 3x jump snaps)
static float DofClampF(float f) { return f < DOF_F_MIN ? DOF_F_MIN : f > DOF_F_MAX ? DOF_F_MAX : f; }
static float DofFocusStep(float cur, float target, float dt, int snap)
{
    float a;
    target = DofClampF(target);
    if (snap || !(cur > 0.0f) || !(dt >= 0.0f) || target > 3.0f * cur || cur > 3.0f * target) return target;
    if (dt > 1.0f) dt = 1.0f;
    a = 1.0f - expf(-dt / DOF_F_TAU);
    if (!(a > 0.0f)) return cur;
    return expf(logf(cur) + (logf(target) - logf(cur)) * a);
}

// ---------------------------------------------------------------- the gate
enum { DOFG_ON, DOFG_OFF, DOFG_NOTPLAY, DOFG_PHASE, DOFG_GAMEPLAY, DOFG_VIEW, DOFG_FP, DOFG_SPIRIT, DOFG_N };  // v3.59 DF359: + SPIRIT
static const char *const kDofGateWhy[DOFG_N] = {
    "on", "Off", "not in play (menus, FMV, loading)", "paused or an overlay (phase 2+)",
    "this phase's row is Off (In Play / In Cutscenes)", "a view of another place (peephole, window: the room's geometry is off)",  // v3.71 DF371 (was "in play (DepthOfField = Cut-scenes)")
    "Room 302's first-person view (no focus)", "Spirit Vision draws this frame (its spirit world from the sharp scene)" };
// v3.59 DF359 (USER_FEEDBACK_v358: "Depth of Field affects Spirit Vision."): Spirit Vision builds its whole world from the
// frame at the scene pass 0x4EFBFD (three edge passes: lift, gradient, grade), after this hook's blur; a blurred frame
// gave soft, faded lines far away and false contour lines at every blur step. In a frame Spirit Vision draws its edge
// world (spirit = screenfx.inc's own test, as GvNoiseOff), depth of field keeps out of it: nothing is blurred, so the
// edge world, the ghosts, auras, veins and soul fires drawn after it are all sharp. keep = the hidden [ScreenEffects]
// DofSpirit=1 (v3.58's order: the blur first). The capture frame still takes the pause's copies (the page may switch
// the filter while paused).
static int DofGateSpirit(int gate, int spirit, int keep)
{
    return gate == DOFG_ON && spirit && !keep ? DOFG_SPIRIT : gate;
}
// mode, the running game (engine mode 6 / sub-mode 2), the game phase [0xFD5C20] (0 play, 1 cut-scene, 2 paused),
// the room's geometry drawn ([0xFD6C78]), Room 302 (stages 1 / 0x0A: its play is first person, the player is the camera)
// v3.52 FX352: these are the game's only first-person states in play: the camera task 0x4FF900 (and the start 0x4FF8D0)
// runs CameraFpUpdate 0x500C10 exactly when gGame.stage is 1 or 10, CameraWorldUpdate 0x5025D0 otherwise; the peepholes,
// the door scope, the wall hole and the window look-outs turn the room's geometry off (DOFG_VIEW).
static int DofIsRoom302(unsigned stage) { return stage == 1u || stage == 0x0Au; }
static int DofGate(int mode, int gameplay, int phase, int roomDrawn, int room302)
{
    if (mode <= DOF_OFF || mode >= DOF_MODE_N) return DOFG_OFF;
    if (!gameplay) return DOFG_NOTPLAY;
    if (phase != 0 && phase != 1) return DOFG_PHASE;
    if (phase == 0 && mode == DOF_CUT) return DOFG_GAMEPLAY;
    if (!roomDrawn) return DOFG_VIEW;
    if (phase == 0 && room302) return DOFG_FP;
    return DOFG_ON;
}
// the focus source in this frame (v3.52 FX352: + DOFF_CLOSE)
enum { DOFF_NONE, DOFF_PLAYER, DOFF_SCENE, DOFF_CLOSE, DOFF_N };
static const char *const kDofFocusName[DOFF_N] = { "none", "the player", "the cut-scene's own focus",
                                                   "the player close to the camera" };
// cut-scene: the scene's own focus distance (0x566A10's centre, [0x137FA04], when its camera track turns the game's
// depth of field on: [0x137FA1C] sides and [0x137FA10] planes both set), else the player; play: the player. *F out.
// v3.52 FX352: a player in front of the camera but nearer than DOF_F_NOFOCUS is DOFF_CLOSE (was DOFF_NONE: no blur).
static int DofPickFocus(int phase, int sceneOn, float sceneF, int playerOk, float playerW, float *F)
{
    if (phase == 1 && sceneOn && sceneF > DOF_F_NOFOCUS && sceneF == sceneF && sceneF < 1.0e6f) {
        *F = sceneF;
        return DOFF_SCENE;
    }
    if (playerOk && playerW > DOF_F_NOFOCUS && playerW == playerW && playerW < 1.0e6f) {
        *F = playerW;
        return DOFF_PLAYER;
    }
    if (playerOk && playerW > 0.0f && playerW <= DOF_F_NOFOCUS) {  // v3.52 FX352 (NaN fails both tests)
        *F = playerW;
        return DOFF_CLOSE;
    }
    *F = 0.0f;
    return DOFF_NONE;
}
// v3.52 FX352: the same subject (the player, at any distance): no snap of the focus and no "focus" log line between
// DOFF_PLAYER and DOFF_CLOSE (a camera that swings close and back would otherwise snap and fill the log)
static int DofSameSubject(int a, int b)
{
    return a == b || (a == DOFF_PLAYER && b == DOFF_CLOSE) || (a == DOFF_CLOSE && b == DOFF_PLAYER);
}
// v3.52 FX352: a close player's plan: the far side only (the near side's slices lie between her and the near plane, or
// on her; DofMakePlan's near side would blur her). 1 = something is left to draw.
static int DofPlanFarOnly(DofPlanT *pl, int strength)
{
    memset(&pl->side[DOF_NEAR], 0, sizeof pl->side[DOF_NEAR]);
    pl->side[DOF_NEAR].codes = 1u;  // code 0 only (nothing marked)
    DofPlanSum(strength, pl);
    return pl->n > 0;
}

// v3.70.1 DF3701: the GPU ladder's level 1 (budget_gpu_sim.h BGG_HALF; v3.69 drew whole levels there, so every band edge
// was a hard line, also in front of the Shoulder camera): every other quarter step. Each side keeps its odd codes (the first
// blur stays a quarter level at the same place) and its last one (the deepest blur stays), so no step is more than half a
// level and every one is still blended. It saves about half the slices and half the blended draws (TestHalf counts them).
static int DofPlanHalf(DofPlanT *pl, int strength)
{
    int sd, i, m;
    for (sd = 0; sd < DOF_SIDES; ++sd) {
        DofSideT *s = &pl->side[sd];
        for (i = m = 0; i < s->n; ++i)
            if ((s->s[i].code & 1) || i == s->n - 1) s->s[m++] = s->s[i];
        s->n = m;
        s->codes = 1u;
        for (i = 0; i < m; ++i) s->codes |= 1u << s->s[i].code;
    }
    DofPlanSum(strength, pl);
    return pl->n > 0;
}

// ---------------------------------------------------------------- v3.71 DF371: the depth feather (QA 3 of v3.70.1)
// The user (the Wall Boss room, the Game camera, High, focus 2284): "I can see the hard starting blur line ... The Game's
// camera reveals it clearly above the player." Every slice was one stencil quad at one depth, so the first quarter step
// began on one pixel row of a wall whose depth runs smoothly up the screen. Now each slice is D sub-quads spread over the
// step's depth gap, each alpha-tested against a tiled 4 x 4 ordered dither (Bayer rank r, alpha r x 16 + 8): sub-quad j
// (0 .. D-1, from the focus outwards) writes the code only where alpha < (j + 1) x 256 / D (the last one everywhere: no
// alpha test), a nested set, so a pixel between sub-depth j and j + 1 carries the code with coverage about (j + 1) / D:
// the code fades in as a fine dither over depth instead of starting on one row. The sub-depths, in grid units, are
// g + o x width x ((j + 0.5) / D - 0.5) (o = +1 far, -1 near: outwards), centred on the slice's own g (their mean is g: the
// band's mean edges stay where they were), width = the smaller gap to the side's previous / next drawn slice (the first:
// the gap to the next; the last: to the previous; a single slice: DOF_FEATHER_1W), so no sub-zone reaches a neighbour's
// (each spans (D - 1) / D of half the gap on either side). Through DofGridWf (the far-focus rule as DofGridW) and
// DofDepthAt. A slice whose zone reaches past the far (or near) plane keeps its one hard quad (its own z, untested: a dropped
// sub-quad would leave the sky and the far plane with only a part of its code). D = 1: every slice so (v3.70.1 exactly).
// The composite reads codes and is unchanged (a dithered code boundary = a dithered quarter blend step). Hidden
// [ScreenEffects] DofFeather = D (1 .. 8, default 4). test\dof_sim_test.c TestFeather.
#define DOF_FEATHER_MAX 8
#define DOF_FEATHER_DEF 4
#define DOF_FEATHER_1W 3.0f      // a side's only slice: its feather's width (grid steps)
static int DofFeatherClamp(int d) { return d < 1 ? 1 : d > DOF_FEATHER_MAX ? DOF_FEATHER_MAX : d; }
// the GPU ladder's levels 1 and 2 (budget_gpu_sim.h BGG_HALF / BGG_FAR: half steps) draw at most 2 sub-quads a slice: D 4
// there would cost more draws than v3.70.1's full plan (High F 1000: 56 against 39; TestFeather prints the counts)
#define DOF_FEATHER_LADDER 2
static int DofFeatherLadder(int d, int halfSteps)
{
    d = DofFeatherClamp(d);
    return halfSteps && d > DOF_FEATHER_LADDER ? DOF_FEATHER_LADDER : d;
}
static const unsigned char kDofBayer4[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };  // rank of texel (x + 4 y)
static unsigned DofBayerAlpha(int rank) { return (unsigned)rank * 16u + 8u; }  // the dither texture's alpha
// sub-quad j's ALPHAREF under ALPHAFUNC LESS (alpha < ref passes); 0 = no alpha test (the last sub-quad: every pixel)
static unsigned DofFeatherRef(int j, int D) { return j >= D - 1 ? 0u : (unsigned)((j + 1) * 256 / D); }
static int DofFeatherPass(int rank, int j, int D)
{
    const unsigned r = DofFeatherRef(j, D);
    return !r || DofBayerAlpha(rank) < r;
}
// the view depth of a (fractional) grid g on a side, the far-focus rule as DofGridW
static float DofGridWf(float F, float g, int side)
{
    const float k = DofDeepK(F), s = DofDeepS(F), r = powf(2.0f, g * s / (float)DOF_GRID);
    return side == DOF_FAR ? F * k * r : F * r / k;
}
typedef struct { int m; float z[DOF_FEATHER_MAX]; float g[DOF_FEATHER_MAX]; unsigned char j[DOF_FEATHER_MAX]; } DofFeatherSl;
typedef struct { int D; DofFeatherSl s[DOF_SIDES][DOF_SIDE_N]; } DofFeatherT;  // per side, per drawn slice (DofSideT's order)
// the feather's width of slice i of a side (grid steps)
static float DofFeatherWidth(const DofSideT *sd, int i)
{
    int a, b;
    if (sd->n <= 1) return DOF_FEATHER_1W;
    a = i > 0 ? abs(sd->s[i].g - sd->s[i - 1].g) : 0;
    b = i < sd->n - 1 ? abs(sd->s[i + 1].g - sd->s[i].g) : 0;
    return (float)(i == 0 ? b : i == sd->n - 1 ? a : a < b ? a : b);
}
// the sub-quads of one side's drawn slices (after DofPlanFarOnly / DofPlanHalf); the count of sub-quads
static int DofFeatherSide(const DofSideT *sd, int side, float F, float p22, float p32, int D, DofFeatherSl *out)
{
    int i, j, total = 0;
    D = DofFeatherClamp(D);
    for (i = 0; i < sd->n; ++i) {
        DofFeatherSl *o = &out[i];
        const float width = DofFeatherWidth(sd, i), o1 = side == DOF_FAR ? 1.0f : -1.0f;
        o->m = 0;
        if (D == 1) {  // v3.70.1's slice, untouched
            o->z[0] = sd->s[i].z, o->g[0] = (float)sd->s[i].g, o->j[0] = 0, o->m = 1, ++total;
            continue;
        }
        for (j = 0; j < D; ++j) {
            const float g = (float)sd->s[i].g + o1 * width * (((float)j + 0.5f) / (float)D - 0.5f);
            const float z = DofDepthAt(DofGridWf(F, g, side), p22, p32);
            if (z > 0.0f && z < 1.0f) o->z[o->m] = z, o->g[o->m] = g, o->j[o->m] = (unsigned char)j, ++o->m;
        }
        if (o->m < D)  // a zone across the far (or near) plane: that slice keeps its hard step (else the sky, at the far plane,
            o->z[0] = sd->s[i].z, o->g[0] = (float)sd->s[i].g, o->j[0] = (unsigned char)(D - 1), o->m = 1;  // would get a part)
        total += o->m;
    }
    return total;
}
static int DofFeatherPlan(const DofPlanT *pl, float F, float p22, float p32, int D, DofFeatherT *ft)
{
    int sd, total = 0;
    memset(ft, 0, sizeof *ft);
    ft->D = DofFeatherClamp(D);
    for (sd = 0; sd < DOF_SIDES; ++sd) total += DofFeatherSide(&pl->side[sd], sd, F, p22, p32, ft->D, ft->s[sd]);
    return total;
}
// the code a pixel of dither rank `rank` ends with after one side's feathered marking (the stencil's emulation, for the test)
static int DofEmulateFeather(const DofSideT *s, const DofFeatherSl *fs, int D, int side, float storedZ, int rank)
{
    int i, k, c = 0;
    for (i = 0; i < s->n; ++i)
        for (k = 0; k < fs[i].m; ++k)
            if ((side == DOF_FAR ? fs[i].z[k] > storedZ : fs[i].z[k] < storedZ) && DofFeatherPass(rank, fs[i].j[k], D)) c = s->s[i].code;
    return c;
}
// a frame's draws with the feather (DofFrameDraws' slices replaced by the sub-quads)
static int DofFrameDrawsF(const DofPlanT *pl, const DofFeatherT *ft, int strength, int blend, int *comp)
{
    int sd, i, sub = 0;
    for (sd = 0; sd < DOF_SIDES; ++sd)
        for (i = 0; i < pl->side[sd].n; ++i) sub += ft->s[sd][i].m;
    return DofFrameDraws(pl, strength, blend, comp) - pl->n + sub;
}

// ---------------------------------------------------------------- v3.71 DF371: In Play / In Cutscenes (Codex Sol I04)
// Two rows replace Depth of Field (Off / Cut-scenes / Always) + Strength: In Play and In Cutscenes, each Off / Low / Medium
// / High / Ultra ([ScreenEffects] DofPlay / DofCutscene). A row value v: 0 Off, else the strength v - 1 (DOFS_*).
// Migration once (the ini has neither key): DepthOfField Off -> both Off; Cut-scenes -> In Cutscenes = DofStrength, In Play
// Off; Always -> both = DofStrength. The old keys are kept in step for a rollback (DofRowsLegacy): DepthOfField = Always
// if In Play is on, Cut-scenes if only In Cutscenes is, else Off; DofStrength = In Play's strength if on, else In
// Cutscenes', else unchanged.
#define DOF_ROW_N (DOFS_N + 1)
static const char *const kDofRowName[DOF_ROW_N] = { "Off", "Low", "Medium", "High", "Ultra" };
static int DofRowOk(int v) { return v >= 0 && v < DOF_ROW_N; }
static int DofParseRow(const char *s)  // -1 = not a value
{
    int v;
    if (!s || !s[0]) return -1;
    for (v = 0; v < DOF_ROW_N; ++v)
        if (DofEqI(s, kDofRowName[v])) return v;
    if (s[0] >= '0' && s[0] <= '4' && !s[1]) return s[0] - '0';
    return -1;
}
static void DofRowsMigrate(int mode, int strength, int *play, int *cut)
{
    const int v = strength >= 0 && strength < DOFS_N ? strength + 1 : DOFS_MEDIUM + 1;
    *play = mode == DOF_ALWAYS ? v : 0;
    *cut = mode == DOF_ALWAYS || mode == DOF_CUT ? v : 0;
}
static void DofRowsLegacy(int play, int cut, int strWas, int *mode, int *strength)
{
    *mode = play > 0 ? DOF_ALWAYS : cut > 0 ? DOF_CUT : DOF_OFF;
    *strength = play > 0 ? play - 1 : cut > 0 ? cut - 1 : strWas >= 0 && strWas < DOFS_N ? strWas : DOFS_MEDIUM;
}
// the row of a game phase (1 = a cut-scene: In Cutscenes; else In Play)
static int DofPhaseRow(int play, int cut, int phase) { return phase == 1 ? cut : play; }
// the strength a frame draws with: its phase's row when on, else the other's, else Medium (the pause's copy needs one)
static int DofPhaseStr(int play, int cut, int phase)
{
    const int v = DofPhaseRow(play, cut, phase), o = phase == 1 ? play : cut;
    return v > 0 && v < DOF_ROW_N ? v - 1 : o > 0 && o < DOF_ROW_N ? o - 1 : DOFS_MEDIUM;
}
// the gate from the two rows: DofGate's order, its DOFG_GAMEPLAY now "this phase's row is Off" (play or a cut-scene)
static int DofGateRows(int play, int cut, int gameplay, int phase, int roomDrawn, int room302)
{
    const int on = DofRowOk(play) && DofRowOk(cut) && (play > 0 || cut > 0);
    int g;
    if (!on) return DOFG_OFF;
    g = DofGate(DOF_ALWAYS, gameplay, phase, roomDrawn, room302);
    if ((g == DOFG_ON || g == DOFG_VIEW || g == DOFG_FP) && !(DofPhaseRow(play, cut, phase) > 0)) return DOFG_GAMEPLAY;
    return g;
}
// the Effects preview's row value (0 = no blur): on Effects > Depth of Field with the cursor on In Cutscenes (row 1), In
// Cutscenes' (the user sees the row it changes); else In Play's (a still of play). cutDemo (hidden DofCutDemo=1): on that
// page with In Play Off, In Cutscenes' whatever the cursor.
static int DofPrevRow(int play, int cut, int dofPage, int cursorRow, int cutDemo)
{
    if (!DofRowOk(play) || !DofRowOk(cut)) return 0;
    if (dofPage && (cursorRow == 1 || (cutDemo && !play))) return cut;
    return play;
}

// ---------------------------------------------------------------- v3.44 DF344: why a frame was not drawn
// v3.43 drew in 0 of 16593 asked frames and said why only once ("focus none"): every frame the effect is asked for now
// gets one reason, counted per room (the room line lists them), and the first of each kind in a room is logged. The
// gate's by-design skips (paused, Cut-scenes in play, a view of another place, Room 302) are counted apart.
// v3.52 FX352: DOFN_NEAR ("the player is nearer than 150 (a first-person view)") is gone: a close player is a focus now
enum { DOFN_DRAWN, DOFN_PHASE, DOFN_CUTMODE, DOFN_VIEW, DOFN_FP, DOFN_SPIRIT, DOFN_FAILED, DOFN_NOTBACK, DOFN_NOVP, DOFN_READ,
       DOFN_BEHIND, DOFN_OFFSCREEN, DOFN_PROBEWAIT, DOFN_PROBEOFF, DOFN_NOPLAN, DOFN_NOSTATE, DOFN_NODS, DOFN_NORT, DOFN_SHED, DOFN_N };  // v3.69 DF369: + SHED (the budget's GPU ladder, level 3)
#define DOFN_DESIGN_END DOFN_SPIRIT  // DOFN_PHASE .. DOFN_SPIRIT: by design (the gate); after it: a refusal (v3.59 DF359: + SPIRIT)
static const char *const kDofWhyNot[DOFN_N] = {
    "drawn", "paused or an overlay", "this phase's row is Off (In Play / In Cutscenes)", "a view of another place (peephole or window)",  // v3.71 DF371
    "Room 302's first-person view", "Spirit Vision (its world stays sharp)",  // v3.59 DF359
    "off this session", "not drawing to the back buffer", "no viewport",
    "the player's position could not be projected", "the player is behind the camera or too far",
    "the player is off screen (a cut-scene without its own focus)",
    "the room's depth probe is pending", "the room's depth probe turned it off", "no slice between the near and far planes",
    "a device state could not be read", "no depth-stencil surface", "our render targets are not ready",
    "shed by the effect budget's GPU ladder (the frame rate guard waits for it)" };
// the gate's verdict as a reason (-1: Off or not in play: not counted)
static int DofGateWhyNot(int gate)
{
    switch (gate) {
    case DOFG_ON: return DOFN_DRAWN;
    case DOFG_PHASE: return DOFN_PHASE;
    case DOFG_GAMEPLAY: return DOFN_CUTMODE;
    case DOFG_VIEW: return DOFN_VIEW;
    case DOFG_FP: return DOFN_FP;
    case DOFG_SPIRIT: return DOFN_SPIRIT;  // v3.59 DF359
    default: return -1;
    }
}
// no focus this frame: why (DofPlayer read ok, the player's view depth w, on screen, the phase)
static int DofNoFocusWhy(int readOk, float w, int figOk, int phase)
{
    if (!readOk) return DOFN_READ;
    if (!(w > 0.0f) || !(w < 1.0e6f)) return DOFN_BEHIND;  // (NaN too)
    if (phase == 1 && !figOk) return DOFN_OFFSCREEN;  // v3.52 FX352: also a close player (no first-person guess)
    return DOFN_BEHIND;
}
typedef struct { unsigned n[DOFN_N]; } DofTally;
// one frame's reason into the room's tally: 1 = the first of its kind in this room (not for DOFN_DRAWN)
static int DofTallyAdd(DofTally *t, int why)
{
    if (why < 0 || why >= DOFN_N) return 0;
    return t->n[why]++ == 0 && why != DOFN_DRAWN;
}
static unsigned DofTallyAsked(const DofTally *t)  // the frames the effect was asked for (the gate said on)
{
    unsigned s = t->n[DOFN_DRAWN];
    int k;
    for (k = DOFN_DESIGN_END + 1; k < DOFN_N; ++k) s += t->n[k];
    return s;
}
static unsigned DofTallyDesign(const DofTally *t)
{
    unsigned s = 0;
    int k;
    for (k = DOFN_PHASE; k <= DOFN_DESIGN_END; ++k) s += t->n[k];
    return s;
}
// "reason n, reason n" for the refusals (design 0) or the by-design skips (design 1), in enum order; "none" when empty
static void DofTallyText(const DofTally *t, int design, char *buf, int cap)
{
    const int k0 = design ? DOFN_PHASE : DOFN_DESIGN_END + 1, k1 = design ? DOFN_DESIGN_END : DOFN_N - 1;
    int k, o = 0;
    if (cap <= 0) return;
    buf[0] = 0;
    for (k = k0; k <= k1; ++k) {
        const char *s = kDofWhyNot[k];
        char num[16];
        int i = 0, d = 0;
        unsigned v = t->n[k];
        if (!v) continue;
        do num[d++] = (char)('0' + v % 10), v /= 10; while (v && d < 15);
        if (o && o + 2 < cap) buf[o++] = ',', buf[o++] = ' ';
        while (s[i] && o + 1 < cap) buf[o++] = s[i++];
        if (o + 1 < cap) buf[o++] = ' ';
        while (d > 0 && o + 1 < cap) buf[o++] = num[--d];
        buf[o < cap ? o : cap - 1] = 0;
    }
    if (!o) {
        const char *s = "none";
        int i = 0;
        while (s[i] && o + 1 < cap) buf[o++] = s[i++];
        buf[o] = 0;
    }
}

// ---------------------------------------------------------------- the depth probe (once per room)
// "Rooms whose depth is not the scene's": a map of the depth against fixed view depths (code = how many of them the
// scene is farther than), read back once per room on a sample grid and along the player's figure. Flat = one code
// holds almost every sample (a cleared or overwritten depth: no slice could find anything); her figure farther than her
// own depth everywhere = her body is not in the depth buffer.
#define DOF_PROBE_N 8
static const float kDofProbeW[DOF_PROBE_N] = { 150.0f, 400.0f, 900.0f, 1800.0f, 3500.0f, 7000.0f, 14000.0f, 30000.0f };
#define DOF_PROBE_GX 32
#define DOF_PROBE_GY 18
#define DOF_PROBE_FIG 9          // samples along her figure
#define DOF_PROBE_FLAT 0.97f     // share of one code that counts as flat
#define DOF_PROBE_MIN 64u        // fewer grid samples: no verdict (OK)
#define DOF_PROBE_AFTER 10       // eligible frames in a room before the probe (the room's load settles)
#define DOF_PROBE_TRIES 3        // v3.45 RB345-01: tries a room gets while the read back is not yet given up
static int DofProbeCodeOf(float w)  // the code a scene depth w gets in the probe map
{
    int j, c = 0;
    for (j = 0; j < DOF_PROBE_N; ++j)
        if (w > kDofProbeW[j]) c = j + 1;
    return c;
}
enum { DOFP_OK, DOFP_FLAT, DOFP_PLAYER, DOFP_FEW, DOFP_NONE, DOFP_NOREAD, DOFP_BADREAD, DOFP_N };  // v3.45 RB345: + NOREAD  // v3.61 DF361: + BADREAD
// v3.45 RB345-01 (Codex inspection 1): 1 = the room's probe stays pending and is tried again: nothing was read (NOREAD)
// but the session's read back is not off (a path that may still work failed this time) and the room has tries left. The
// terminal "no read back on this backend" (rbOff) and every other verdict end the room's probe as before.
static int DofProbeRetry(int verdict, int rbOff, int triesDone)
{
    return verdict == DOFP_NOREAD && !rbOff && triesDone < DOF_PROBE_TRIES;
}
static const char *const kDofProbeName[DOFP_N] = {
    "the scene's depth: on", "flat (one depth almost everywhere: cleared or overwritten): off in this room",
    "her figure is not in the depth (only farther things where she stands): off in this room",
    "too few samples: on (no verdict)", "not probed: on",
    "not probed: no read back: on",  // v3.45 RB345: nothing could be read back (post.inc RbBegin): drawn unprobed
    "not probed: the read back gave wrong pixels: on" };  // v3.61 DF361: the test patches did not read back as drawn
// v3.61 DF361 (USER_FEEDBACK_v360 issue 11: "Depth of Field does not work on all GPU's apparently", an RTX 5080 tester): his
// log (dgVoodoo2 2.87.6 Direct3D 11, 3840x2160) shows the read back (a lockable render target: CopyRects, then LockRect)
// returning zeros: the shadows' pixel check read 00000000 in every cell it had filled, and the depth probe read code 0 at
// all 576 samples, so every room it probed was "flat: off in this room" and depth of field was never drawn. A probe now
// trusts its read back only when DOF_CAL_N test patches drawn into the same map, in the same pass, read back as drawn: each
// DOF_CAL_PX x DOF_CAL_PX texels in the map's top-left corner, a known code that changes with the try (a stale copy of an
// earlier map fails too). Wrong pixels: DOFP_BADREAD (on, unprobed) and no room is probed again this session.
#define DOF_CAL_N 4
#define DOF_CAL_PX 2
static int DofCalCode(int k, int tries)
{
    static const int kC[2][DOF_CAL_N] = { { 5, 1, 7, 3 }, { 2, 6, 4, 8 } };
    return k >= 0 && k < DOF_CAL_N ? kC[tries & 1][k] : 0;
}
static int DofCalX(int k) { return k * DOF_CAL_PX; }  // the patch's left texel (its top row is 0)
// the patches lie outside every grid sample: the grid's first column is at w / 64, its first row at h / 36
static int DofCalFits(int w, int h)
{
    return (int)(0.5f * (float)w / DOF_PROBE_GX) >= DofCalX(DOF_CAL_N) && (int)(0.5f * (float)h / DOF_PROBE_GY) >= DOF_CAL_PX;
}
// the codes read at the patches' centres (alpha / 16): 1 = every one as drawn
static int DofCalOk(const int read[DOF_CAL_N], int tries)
{
    int k;
    for (k = 0; k < DOF_CAL_N; ++k)
        if (read[k] != DofCalCode(k, tries)) return 0;
    return 1;
}
// v3.61 DF361: the tester's log counted 80 of 81 frames of a Room 302 cut-scene (stage A room 6) as "the player is behind
// the camera or too far", a refusal: there the camera is the player's eyes (her view depth 0 .. 25). A cut-scene in Room
// 302 (stages 1 / 0x0A) with no focus and the player nearer than DOF_F_NOFOCUS (or behind) is Room 302's first-person
// view: by design, as in play (DOFG_FP), not a refusal.
static int DofGateFpCut(int gate, int src, int room302, int phase, float pw)
{
    return gate == DOFG_ON && src == DOFF_NONE && room302 && phase == 1 && !(pw > DOF_F_NOFOCUS) ? DOFG_FP : gate;
}
// v3.61 DF361: the surfaces depth of field works on (dof.inc DofSurfaces logs them once a device). The back buffer: a
// colour format our scene copy can take (CopyRects keeps the format; the blur levels are A8R8G8B8): the 32-bit ones and
// the 16-bit ones (v3.43 .. v3.60 took 32-bit only and turned the effect off for the session otherwise). The
// depth-stencil: our codes live in the top four of 8 stencil bits (DOF_STENCIL_MASK): D24S8 (75) and D24FS8 (83, Direct3D
// 9) have them; D16 / D32 / D24X8 / D15S1 / D24X4S4 / the lockable ones do not (1 = 8 bits, 0 = fewer, -1 = not known: tried).
static int DofBackFmtOk(unsigned fmt) { return fmt >= 21u && fmt <= 25u; }  // A8R8G8B8, X8R8G8B8, R5G6B5, X1R5G5B5, A1R5G5B5
static int DofStencil8(unsigned fmt)
{
    switch (fmt) {
    case 75u: case 83u: return 1;                                            // D24S8, D24FS8
    case 70u: case 71u: case 73u: case 77u: case 79u: case 80u: case 82u: return 0;  // D16_LOCKABLE, D32, D15S1, D24X8, D24X4S4, D16, D32F_LOCKABLE
    default: return -1;
    }
}
static const char *DofFmtName(unsigned fmt)
{
    switch (fmt) {
    case 21u: return "A8R8G8B8"; case 22u: return "X8R8G8B8"; case 23u: return "R5G6B5"; case 24u: return "X1R5G5B5";
    case 25u: return "A1R5G5B5"; case 70u: return "D16_LOCKABLE"; case 71u: return "D32"; case 73u: return "D15S1";
    case 75u: return "D24S8"; case 77u: return "D24X8"; case 79u: return "D24X4S4"; case 80u: return "D16"; case 82u: return "D32F_LOCKABLE";
    case 83u: return "D24FS8";
    default: return "?";
    }
}
typedef struct {
    unsigned hist[DOF_PROBE_N + 1];  // grid samples per code
    unsigned n;
    int figMin;                      // the nearest code along her figure (-1: no figure samples)
    int figN;
} DofProbeIn;
static int DofProbeVerdict(const DofProbeIn *in, float F, float *share)
{
    unsigned best = 0;
    int c, exp, at = 0;
    *share = 0.0f;
    if (in->n < DOF_PROBE_MIN) return DOFP_FEW;
    for (c = 0; c <= DOF_PROBE_N; ++c)
        if (in->hist[c] > best) best = in->hist[c], at = c;
    *share = (float)best / (float)in->n;
    exp = DofProbeCodeOf(F);
    // v3.109.0 MIST: a cleared or overwritten depth is the nearest or the farthest there is (code 0 or 8; the light grid's 7). One code between them, with her figure where she stands,
    // is a room seen from close by: every wall 400 to 900 away. Six rooms and more had no fog and no depth of field for that (2:17, 4:13, 4:1D, 4:2B, 5:06, 5:0A),
    // as the door she came through had it
    if (*share >= DOF_PROBE_FLAT && (at == 0 || at >= DOF_PROBE_N - 1 || in->figN <= 0 || in->figMin < exp - 1 || in->figMin > exp + 1 || !(F > 0.0f))) return DOFP_FLAT;
    if (in->figN > 0 && in->figMin >= 0 && F > 0.0f && in->figMin > exp + 1) return DOFP_PLAYER;
    return DOFP_OK;
}
// v3.72 DH372 (the Wall Boss DoF line): pixels with no scene depth (drawn with Z-write off, like the wall above the Wall
// Boss's drapes: the probe's code 8, behind its 30000 slice) were marked by the far side as "behind every slice" = the
// strongest blur, so the blur ended hard on the silhouette of whatever wrote depth in front of them. The rule per room,
// from the probe's histogram: holes and no real depth beyond 7000 (codes 6 and 7 empty) = a closed room: the holes are
// walls: sharp (dof.inc DofMark's last quad gives them code 0). Real depth beyond 7000 = open air: the holes are sky:
// blurred as v3.71. Unprobed (probe off / no read back / a bad read): sharp. mode = hidden [ScreenEffects] DofHoles:
// 0 = never sharp (v3.71), 1 = Auto (default), 2 = always sharp. v3.72.1 DH3721: in a closed room Auto gives the holes the walls' depth (DofHoleWallW below),
// no longer code 0.
#define DOF_HOLE_W 30000.0f      // the hole quad's view depth: the probe's last slice (kDofProbeW[DOF_PROBE_N - 1])
#define DOF_HOLES_DEF 1
enum { DOFH_OFF, DOFH_ON, DOFH_UNPROBED, DOFH_WALL, DOFH_SKY, DOFH_NONE, DOFH_N };
static const char *const kDofHolesWhy[DOFH_N] = {
    "blurred (DofHoles=0, v3.71)", "sharp (DofHoles=2)", "sharp (the room was not probed)", "as the room's walls (a closed room; v3.72.1)",
    "blurred (open air)", "none"
};
#define DOF_SKY_SHARE 2u  // % of all samples (v3.72.2 DH3722)
static int DofHolesWhy(const unsigned hist[DOF_PROBE_N + 1], int probed, int mode)
{
    if (mode <= 0) return DOFH_OFF;
    if (mode >= 2) return DOFH_ON;
    if (!probed || !hist) return DOFH_UNPROBED;
    // v3.72.2 DH3722: open air needs real depth beyond 7000 in DOF_SKY_SHARE % of the samples. v3.72.0's "any sample" called
    // the Wall Boss room open air on one live entry (codes 17 31 122 145 84 2 1 1 173: 2 of 576 in codes 6 / 7, the multisampled
    // edge between a wall and a no-depth pixel resolving to a code in between), so the holes fell back to v3.71's strongest blur
    {
        unsigned n = 0;
        int c;
        for (c = 0; c <= DOF_PROBE_N; ++c) n += hist[c];
        if (hist[6] + hist[7] > 0 && (hist[6] + hist[7]) * 100u >= n * DOF_SKY_SHARE) return DOFH_SKY;
    }
    return hist[DOF_PROBE_N] > 0 ? DOFH_WALL : DOFH_NONE;  // (no holes: the quad passes nowhere real; drawn all the same)
}
static int DofHolesSharp(const unsigned hist[DOF_PROBE_N + 1], int probed, int mode)
{
    const int w = DofHolesWhy(hist, probed, mode);
    return w == DOFH_ON || w == DOFH_UNPROBED || w == DOFH_WALL || w == DOFH_NONE;
}
static int DofHolesMode(int v) { return v < 0 ? 0 : v > 2 ? 2 : v; }
// v3.72.1 DH3721 (the tester's over-the-shoulder and game-camera shots of the Wall Boss room): v3.72.0 gave the holes of a
// closed room code 0 (sharp). Seen over the shoulder the real drapes round them are far and blurred, so the hard line came back
// inverted; from the game's high camera the holes stayed sharp among blurred drapes ("no depth of field in parts of the room").
// The holes are walls, so in Auto (DOFH_WALL) they now take the depth of the room's walls: the probe's farthest real band (the
// farthest code 1..7 holding at least DOF_HOLE_SHARE % of the real samples; else the farthest one with any), at the geometric
// middle of its two slices, moved by the change of the focus since the probe (Fp, the focus then; F, now: the camera's distance
// to the player, over the shoulder or the game's camera). Clamped to [half the band's near slice, 0.9 x DOF_HOLE_W].
// 0 = no estimate (no real sample beyond 150 view units): the holes stay sharp, as v3.72.0.
#define DOF_HOLE_SHARE 2u  // %
static float DofHoleWallW(const unsigned hist[DOF_PROBE_N + 1], float Fp, float F)
{
    unsigned real = 0;
    int c, cmax = 0, cany = 0;
    float lo, hi, w;
    if (!hist) return 0.0f;
    for (c = 0; c < DOF_PROBE_N; ++c) real += hist[c];
    for (c = 1; c < DOF_PROBE_N; ++c) {
        if (!hist[c]) continue;
        cany = c;
        if (hist[c] * 100u >= real * DOF_HOLE_SHARE) cmax = c;
    }
    if (!cmax) cmax = cany;
    if (!cmax) return 0.0f;
    lo = kDofProbeW[cmax - 1], hi = kDofProbeW[cmax];
    w = sqrtf(lo * hi);
    if (Fp > 0.0f && F > 0.0f) w += F - Fp;
    if (w < 0.5f * lo) w = 0.5f * lo;
    if (w > 0.9f * DOF_HOLE_W) w = 0.9f * DOF_HOLE_W;
    return w;
}
// v3.72.1 DH3721: the far side's code for a pixel at view depth wallW (the last slice, from the focus outwards, it lies behind;
// 0 = in the sharp band or no estimate): DofMark's hole quad writes it
static int DofHoleCode(const DofSideT *fs, float wallW)  // (fs: "far" is a windows.h macro)
{
    int i, c = 0;
    if (!fs || !(wallW > 0.0f)) return 0;
    for (i = 0; i < fs->n; ++i)
        if (fs->s[i].w < wallW) c = fs->s[i].code;
    return c;
}
// v3.72.1 DH3721: the pause map's alpha for the holes: the band grid's slices a pixel at wallW lies behind, never fewer than the
// focus's index (a wall nearer than the focus is sharp, never the near side's blur); wallW 0 = the focus's index (sharp)
static unsigned DofBandHoleAlpha(float F, float wallW)
{
    int b[DOF_BAND_MAX], n = DofBandGrid(b), u, k = DofBandFocusIdx();
    if (wallW > 0.0f && F > 0.0f)
        for (u = 0; u < n; ++u)
            if (u + 1 > k && DofGridW(F, b[u]) < wallW) k = u + 1;
    return DofBandAlpha(k);
}

// v3.72.2 DH3722 (the QA of v3.72.1: the Wall Boss room's walls above the drapes still sharp beside blurred drapes; one scalar
// cannot stand for walls from 300 to 2700 units): the walls get their own depth. The room / extra models' list 1 (drawn by the
// game with ZWRITEENABLE 0) is captured at 0x422CF0 and drawn again depth-only at 0x4EFBCA, before the marking, only over the
// pixels that have no scene depth (dof.inc DofHfRun). These are its pure rules.
// The fill runs when: [ScreenEffects] DofHoleFill is 1 (Auto: the room's rule is "a closed room", DOFH_WALL) or 2 (every probed
// room with holes); the site is in; no fault this session; the room's FIRST probe is done (it must see the room unfilled);
// depth of field draws this frame; and the capture is from this frame and this room (fresh).
#define DOF_HF_DEF 1         // hidden [ScreenEffects] DofHoleFill: 0 off (v3.72.1), 1 Auto, 2 every probed room with holes
#define DOF_HF_REF_DEF 64    // hidden [ScreenEffects] DofHoleFillRef: the redraw's alpha test (GREATEREQUAL), 1 .. 255
enum { DOFHF_FILL, DOFHF_OFF, DOFHF_NOSITE, DOFHF_FAULT, DOFHF_UNPROBED, DOFHF_RULE, DOFHF_NOHOLES, DOFHF_NODRAW, DOFHF_STALE, DOFHF_N };
static const char *const kDofHfWhy[DOFHF_N] = {
    "on", "off (DofHoleFill=0)", "off (the site 00422CF0 is not ours)", "off (it faulted this session)",
    "off (the room's first probe is not done)", "off (not a closed room)", "off (the room has no holes)",
    "off (depth of field does not draw this frame)", "off (no capture from this frame and room)"
};
static int DofHoleFillMode(int v) { return v < 0 ? 0 : v > 2 ? 2 : v; }
static int DofHoleFillRef(int v) { return v < 1 ? 1 : v > 255 ? 255 : v; }
// v3.77 DU377 (staging\v377\NOTES_D_BUILD.md; the NVIDIA laptop's log: dgVoodoo2 Direct3D 11, its read back returns zeros, so
// every room is drawn unprobed (v3.61 DF361) and the fill below, which waits for the room's first probe, never ran in the Wall
// Boss room: its no-depth walls fell back to v3.72.0's "sharp (not probed)"). When the session's read back is not trusted (none,
// or wrong pixels) the fill runs WITHOUT a probe, but only in a room the working path is known to fill as a closed room: the list
// below (stage 0x0B room 7, the Wall Boss / "One Truth" room: filled as a closed room in every AMD log, 5 % .. 40 % no-depth
// pixels -> 0 %). A probed room, or a session whose read back works, keeps the rule above exactly. Hidden [ScreenEffects]
// DofHoleFillUnprobed: 1 (default) on, 0 = v3.76's rule (no fill without a probe).
#define DOF_HF_UNPROBED_DEF 1
static int DofHfKnownClosed(unsigned long room)  // room = stage << 16 | room (dof.inc's room key)
{
    static const unsigned long kRoom[] = { 0xB0007ul };  // the Wall Boss room (v3.72.2's room)
    int i;
    for (i = 0; i < (int)(sizeof kRoom / sizeof kRoom[0]); ++i)
        if (room == kRoom[i]) return 1;
    return 0;
}
// key = DofHoleFillUnprobed; rbUntrusted = the probe is on and the session's read back is off or gave wrong pixels
static int DofHfUnprobedOk(int key, int rbUntrusted, unsigned long room)
{
    return key && rbUntrusted && DofHfKnownClosed(room);
}
// holesWhy = DofHolesWhy of the room's first probe; holes = its no-depth samples (hist[DOF_PROBE_N])
// v3.77 DU377: unprobedOk = DofHfUnprobedOk (0: v3.76's rule exactly)
static int DofHoleFillWhy(int mode, int site, int faulted, int probed, int holesWhy, unsigned holes, int willDraw, int fresh,
                          int unprobedOk)
{
    if (mode <= 0) return DOFHF_OFF;
    if (!site) return DOFHF_NOSITE;
    if (faulted) return DOFHF_FAULT;
    if (!probed) {
        if (!unprobedOk) return DOFHF_UNPROBED;  // (the first probe must see the room unfilled)
        // v3.77 DU377: no probe will come (the read back is not trusted) and the room is a known closed room: its rule is known
    } else {
        // (a closed room whose entry view showed no hole is filled too: its no-depth walls can come into view at the next turn; the
        // first live runs entered the Wall Boss room with 7 % .. 35 % of the view without depth, so 0 % is one camera angle away)
        if (mode == 1 && holesWhy != DOFH_WALL && holesWhy != DOFH_NONE) return DOFHF_RULE;
        if (mode >= 2 && !holes) return DOFHF_NOHOLES;
    }
    if (!willDraw) return DOFHF_NODRAW;
    if (!fresh) return DOFHF_STALE;
    return DOFHF_FILL;
}
// v3.81 F1 (the One Truth room's hard line, NOTES_B 1): the fog draws BEFORE depth of field and reads the same depth, so the
// fill's "willDraw" counts the fog too (dof.inc FogFrame runs DofHfRun before its slices; DofFrame then skips its own call)
static int DofHfWillDraw(int dofDraws, int cap, int fogDraws) { return dofDraws || cap || fogDraws; }
// ... and the next room draw keeps its list 1 for the fill while depth of field OR the fog is asked for (one frame late)
static int DofHfWantCap(int site, int mode, int faulted, int dofFailed, int dofGateOn, int cap, int fogWants)
{
    return site && mode && !faulted && !dofFailed && (dofGateOn || cap || fogWants);
}
// the fog's fallback: in a closed room whose fill did not draw this frame (off, faulted, stale, no parts) the pixels with no
// scene depth are left unfogged (a stencil test NOTEQUAL the hole mark) instead of one flat sheet of fog at full alpha. Open
// air keeps its fogged sky (closed = 0). 1 = mark the holes and test the slices against the mark
static int DofFogHoleGuard(int closed, int hfWhy, int parts) { return closed && !(hfWhy == DOFHF_FILL && parts > 0); }
// a capture is fresh when it was taken after the last frame hook (the same sequence number: the hook and a device reset step
// it), in this room, of a list that has parts. An in-between picture without the room's draw, a room change or a reset = stale.
static int DofHfFresh(long capSeq, long nowSeq, unsigned long capRoom, unsigned long room, const void *first)
{
    return first != 0 && capSeq == nowSeq && capRoom == room;
}
// the stencil markers of the fill pass, in depth of field's own bits (DOF_STENCIL_MASK; cleared before the marking, which
// starts from zero): M1 = no scene depth before the fill; the check after it inverts our bits where the fill wrote depth
// (STENCILZFAIL INVERT), so M2 = M1 ^ 0xF
#define DOF_HF_M1 0x1u
#define DOF_HF_M2 (DOF_HF_M1 ^ 0xFu)
// hidden [ScreenEffects] DofView (a test aid, off by default): 1 = each stencil code after the marking as a flat colour, 2 =
// the no-depth pixels before the fill (magenta where they stay without depth, cyan where the fill wrote depth)
static int DofViewMode(int v) { return v < 0 ? 0 : v > 2 ? 2 : v; }
#define DOF_VIEW_A 0xA0000000u        // the tints' alpha (blended over the scene)
#define DOF_VIEW_HOLE 0xA0FF00FFu     // DofView 2: no depth, before and after the fill
#define DOF_VIEW_FILLED 0xA000FFFFu   // DofView 2: no depth before the fill, written by it
// DofView 1: code 0 untinted (0); far codes blue (the weakest) -> red (the strongest, maxCode); near codes green, brighter
// the stronger
static unsigned long DofViewColor(int side, int code, int maxCode)
{
    unsigned t;
    if (code <= 0) return 0;
    if (maxCode < code) maxCode = code;
    t = (unsigned)(255 * code / maxCode);
    if (side == DOF_NEAR) return DOF_VIEW_A | (64u + t * 191u / 255u) << 8;
    return DOF_VIEW_A | t << 16 | (255u - t);
}

// ---------------------------------------------------------------- the page's preview
// The split view: left of the line the scene as it is, right of it with the chosen depth of field. From a gameplay pause:
// the paused scene and its depth map (taken in the frame whose copy became the pause picture); from the title, or
// without a depth map: preview.dds with a sample depth (the floor plane: far at the top, near at the bottom).
enum { DOFV_NONE, DOFV_SCENE, DOFV_CARD };
enum { DOFW_OFF, DOFW_NOHOOK, DOFW_FAILED, DOFW_SCENE, DOFW_NOPAUSE, DOFW_NOCOPY, DOFW_NODEPTH, DOFW_SPIRIT, DOFW_N };  // v3.59 DF359: + SPIRIT
static const char *const kDofWhy[DOFW_N] = {
    "the preview is off ([ScreenEffects] DofPreview=0)", "no page backdrop hook", "depth of field is off this session",
    // v3.61 DF361: a picture backdrop gets its own depth (dof.inc DofPicBand: its bodies sharp), the game's hallway the sample depth
    "the paused scene", "not a gameplay pause: the backdrop's own depth (else a sample depth)",
    "no copy of this pause: the backdrop's own depth (else a sample depth)",
    "the paused scene had no depth map: the backdrop's own depth (else a sample depth)",
    "the page's Filter is Spirit Vision: its world stays sharp, as in play" };  // v3.59 DF359
// v3.59 DF359: spirit = the page's Filter is Spirit Vision and its edge passes can draw (and not [ScreenEffects]
// DofSpirit=1): no depth of field on the preview either, as in play (DofGateSpirit)
typedef struct { int previewOn, hook, failed, pausedGame, haveCopy, haveDepth, spirit; } DofPrevIn;
static int DofPreviewMode(const DofPrevIn *in, int *why)
{
    int w;
    if (!in->previewOn) w = DOFW_OFF;
    else if (!in->hook) w = DOFW_NOHOOK;
    else if (in->failed) w = DOFW_FAILED;
    else if (in->spirit) w = DOFW_SPIRIT;  // v3.59 DF359
    else if (!in->pausedGame) w = DOFW_NOPAUSE;
    else if (!in->haveCopy) w = DOFW_NOCOPY;
    else if (!in->haveDepth) w = DOFW_NODEPTH;
    else w = DOFW_SCENE;
    *why = w;
    return w == DOFW_OFF || w == DOFW_NOHOOK || w == DOFW_FAILED || w == DOFW_SPIRIT ? DOFV_NONE : w == DOFW_SCENE ? DOFV_SCENE : DOFV_CARD;
}
// a probe code as the probe map's alpha (exact 8-bit steps, point-sampled back; v3.47 DF347: the probe's only)
static unsigned DofCodeAlpha(int code) { return (unsigned)(code < 0 ? 0 : code) * 16u; }

// ---------------------------------------------------------------- the chain's sizes
// level L (1..3) is the screen / 2^L (at least 8 x 8); the eighth level is drawn back up into a quarter-size target
static int DofLevelDim(int full, int level)
{
    int v = full;
    while (level-- > 0) v = (v + 1) / 2;
    return v < 8 ? 8 : v;
}
static unsigned DofChainBytes(int w, int h)  // full copy + half + quarter + eighth + the eighth's quarter-size step
{
    return 4u * ((unsigned)w * (unsigned)h + (unsigned)DofLevelDim(w, 1) * (unsigned)DofLevelDim(h, 1) +
                 2u * (unsigned)DofLevelDim(w, 2) * (unsigned)DofLevelDim(h, 2) + (unsigned)DofLevelDim(w, 3) * (unsigned)DofLevelDim(h, 3));
}

// ---------------------------------------------------------------- v3.74 FR374: "Around Player" focus radius (hidden prototype)
// The user (the Wall Boss room from the game's camera): a far camera puts the focus far (1714), the sharp band is a wide
// band of camera depth, so nearly the whole room is sharp and a wall far from her but at her camera depth can never blur.
// The radius rule blurs by the distance from HER in the 3D scene instead: sharp inside an inner radius round her body, then
// one code per step out to an outer radius (the far side's own steps: as many, spaced as its ramp, blended the same way by
// the composite), the far side's deepest blur beyond. Hidden [ScreenEffects] DofRadius=1, DofRadiusInner / DofRadiusOuter
// (0 = the Normal preset). It applies with a far camera only: the weight t (0..1) rises over DOF_RAD_F0 .. DOF_RAD_F1 of the
// focus (centred on DOF_F_DEEP, the wide band's own threshold) and follows that in time (DOF_RAD_TAU), so a camera cut that
// snaps the focus fades the rule in or out instead of popping; near cameras and the Shoulder camera keep the depth rule.
// A pixel's code is max(the depth rule's code, round(t x the radius code)): t = 0 is today's rule exactly, t = 1 the radius
// rule (the depth rule then only adds blur beyond its own wide band, where the pixel is far from her anyway), every step
// in between blurs at least as much as the depth rule alone (no dip while it fades). Both sides' depth codes are quarter
// levels on one scale (DofCodeQ), so the radius frame marks the near side, the far side and the radius into one stencil
// and composes once with the far side's ops (every near code is also a far code: DofRampN near <= far at every strength).
// The marking (dof.inc DofRadMark): nested spheres round her body's centre, each drawn whole (front and back faces, one
// draw) with ZFUNC GREATER and STENCILPASS INVERT under a write mask. SH4's depth runs BACKWARDS: z = P22 + P32 / w with
// P22 < 0, near = 1, far towards 0, so ZFUNC GREATER passes where the sphere's surface is NEARER than the scene. A scene
// point between a sphere's front and back faces has exactly one of the two surfaces in front of it (one INVERT); a point in
// front of the sphere none, behind it both (two INVERTs: unchanged). Starting from the outermost code everywhere, sphere k
// inverts the bits (code outside k) ^ (code inside k), so a pixel inside spheres K..n ends with the code of the smallest one
// it is in (the XOR telescopes: DofRadEmulate). No temporary code, no order between the spheres, the game's low stencil bits
// never written (the write mask). (The parity itself would come out the same with LESS: it counts the surfaces on one side of
// the scene point and an inside point has one on each side; TestRadius checks it. The direction matters for the vertices'
// z, which must be DofDepthAt's, and for the raised slices: far ZFUNC GREATER = the scene beyond the slice.)
#define DOF_RAD_F0 1350.0f       // the focus where the radius rule starts to fade in
#define DOF_RAD_F1 1650.0f       // ... and where it is whole
#define DOF_RAD_TAU 0.25f        // s: the weight follows its target (as the focus: DOF_F_TAU)
#define DOF_RAD_MIN 50.0f        // the smallest radius an ini value may give
#define DOF_RAD_MAX 6000.0f      // the largest
#define DOF_RAD_GAP 50.0f        // the outer radius is at least this beyond the inner
#define DOF_RAD_BODY 170.0f      // her figure's height (dof.inc DOF_FIG_H): every preset's inner radius covers it from her centre
enum { DOFRP_NARROW, DOFRP_NORMAL, DOFRP_WIDE, DOFRP_N };
static const char *const kDofRadPresetName[DOFRP_N] = { "Narrow", "Normal", "Wide" };
// (inner, outer) in world units from her body's centre (half her height above her feet); Normal is the estimate the live
// shots replace: sharp about 1.8 body heights round her, the deepest blur 6 heights out (the Wall Boss room's walkway and the
// pit wall next to her soft, the far walls and the wall by the camera fully blurred)
static const float kDofRadPreset[DOFRP_N][2] = { { 150.0f, 300.0f }, { 130.0f, 420.0f }, { 250.0f, 900.0f } };  // v3.100.0 TWEAK
// v3.100.0 TWEAK: Narrow's inner radius is above Normal's: below 130 .. 150 with a short fall-off her head blurs (4:1F, 5:1); narrow by its outer radius and fall-off
//  // v3.74 FR374b: the user, live 2026-12-05 at 300 / 1000: "a lot more narrow"
// the radii from the two ini values (0 or less: the Normal preset's); clamped to [DOF_RAD_MIN, DOF_RAD_MAX], outer >= inner + gap
static void DofRadPick(int inner, int outer, float *ri, float *ro)
{
    float a = inner > 0 ? (float)inner : kDofRadPreset[DOFRP_NORMAL][0], b = outer > 0 ? (float)outer : kDofRadPreset[DOFRP_NORMAL][1];
    a = a < DOF_RAD_MIN ? DOF_RAD_MIN : a > DOF_RAD_MAX - DOF_RAD_GAP ? DOF_RAD_MAX - DOF_RAD_GAP : a;
    b = b > DOF_RAD_MAX ? DOF_RAD_MAX : b;
    if (b < a + DOF_RAD_GAP) b = a + DOF_RAD_GAP;
    *ri = a, *ro = b;
}
// v3.100.0 FOCUS: the row "Focus Radius" (DOFRP_*) with the two hidden keys: a key above 0 wins over the row's number, each by itself
static void DofRadPickRow(int row, int inner, int outer, float *ri, float *ro)
{
    if (row < 0 || row >= DOFRP_N) row = DOFRP_NORMAL;
    DofRadPick(inner > 0 ? inner : (int)kDofRadPreset[row][0], outer > 0 ? outer : (int)kDofRadPreset[row][1], ri, ro);
}
// v3.100.0 FOCUS: one radius one frame on, at the weight's own pace (DOF_RAD_TAU); within half a unit it lands (snap: at once)
static float DofRadStep(float cur, float target, float dt, int snap)
{
    float v;
    if (snap || !(cur >= 0.0f && cur <= DOF_RAD_MAX) || !(dt >= 0.0f)) return target;
    if (dt > 1.0f) dt = 1.0f;
    v = cur + (target - cur) * (1.0f - expf(-dt / DOF_RAD_TAU));
    return fabsf(v - target) < 0.5f ? target : v;
}
// the weight's target for focus F: 0 up to DOF_RAD_F0, 1 from DOF_RAD_F1, a smoothstep between (NaN: 0)
static float DofRadWeight(float F)
{
    float x;
    if (!(F > DOF_RAD_F0)) return 0.0f;
    if (F >= DOF_RAD_F1) return 1.0f;
    x = (F - DOF_RAD_F0) / (DOF_RAD_F1 - DOF_RAD_F0);
    return x * x * (3.0f - 2.0f * x);
}
// the weight one frame on (dt s): snap = a new room (the focus snaps too) or the first frame; within 0.002 it lands
static float DofRadEase(float cur, float target, float dt, int snap)
{
    float a, v;
    target = target > 1.0f ? 1.0f : target > 0.0f ? target : 0.0f;
    if (snap || !(cur >= 0.0f && cur <= 1.0f) || !(dt >= 0.0f)) return target;
    if (dt > 1.0f) dt = 1.0f;
    a = 1.0f - expf(-dt / DOF_RAD_TAU);
    v = cur + (target - cur) * a;
    return fabsf(v - target) < 0.002f ? target : v;
}
// sphere k's radius (k = 1 .. the far side's code count n at this strength): inner at k = 1, outer at k = n, between them
// spaced as the far ramp's grid steps (the same steps in the same proportions as the depth rule's slices)
static float DofRadR(float ri, float ro, int strength, int k)
{
    const int n = DofRampN(strength, DOF_FAR);
    int g0, gn;
    if (n < 1 || k < 1) return ri;
    if (k > n) k = n;
    g0 = kDofRamp[strength][DOF_FAR].g[0], gn = kDofRamp[strength][DOF_FAR].g[n - 1];
    return gn > g0 ? ri + (ro - ri) * (float)(kDofRamp[strength][DOF_FAR].g[k - 1] - g0) / (float)(gn - g0) : ri;
}
// code k (quarter levels) at weight t: round(t x k)
static int DofRadCodeT(float t, int k)
{
    const int c = (int)(t * (float)k + 0.5f);
    return k <= 0 || !(t > 0.0f) ? 0 : c > k ? k : c;
}
// the radius code of a point at distance d from her centre (the reference DofRadEmulate must reach): the spheres it is not
// inside (d >= r), at weight t
static int DofRadCodeAt(float d, float t, float ri, float ro, int strength)
{
    int k, m = 0;
    for (k = 1; k <= DofRampN(strength, DOF_FAR); ++k)
        if (d >= DofRadR(ri, ro, strength, k)) m = k;
    return DofRadCodeT(t, m);
}
// a frame's spheres, outermost first: sphere i of radius r[i] inverts the code bits mask[i] (its outside code out[i] XOR its
// inside code); top = the outermost code (written everywhere first); codes = bit c set for every code the marking can leave
typedef struct { int n, top; unsigned codes; float r[DOF_SIDE_N]; unsigned char out[DOF_SIDE_N], mask[DOF_SIDE_N]; } DofRadT;
// 1 = something to mark (t > 0 and the top code > 0); spheres whose two codes are equal at this t are left out
static int DofRadPlan(float t, int strength, float ri, float ro, DofRadT *rt)
{
    int k;
    const int n = DofRampN(strength, DOF_FAR);
    memset(rt, 0, sizeof *rt);
    rt->codes = 1u;
    if (!(t > 0.0f) || n < 1) return 0;
    if (t > 1.0f) t = 1.0f;
    rt->top = DofRadCodeT(t, n);
    for (k = n; k >= 1; --k) {
        const int out = DofRadCodeT(t, k), in = DofRadCodeT(t, k - 1);
        if (out == in) continue;
        rt->r[rt->n] = DofRadR(ri, ro, strength, k);
        rt->out[rt->n] = (unsigned char)out, rt->mask[rt->n] = (unsigned char)(out ^ in);
        rt->codes |= 1u << out;
        ++rt->n;
    }
    return rt->top > 0;
}
// the stencil emulation of DofRadMark for one pixel (for the test): the top code, then each sphere the pixel's ray hits
// (hit[i]) with its front / back depths fz[i] / bz[i] at that pixel: ZFUNC GREATER (SH4's backwards depth: the sphere's
// surface nearer than the scene) per face, INVERT under mask[i] per pass
static int DofRadEmulate(const DofRadT *rt, float storedZ, const float *fz, const float *bz, const int *hit)
{
    int i, c = rt->top;
    for (i = 0; i < rt->n; ++i)
        if (hit[i] && (((fz[i] > storedZ) + (bz[i] > storedZ)) & 1)) c ^= rt->mask[i];
    return c;
}
// one side's depth slices in the radius frame (dof.inc DofMark, raise): STENCILFUNC GREATER (ref > stored, our bits only),
// REPLACE: each passed slice only raises the code (far ZFUNC GREATER, near LESS, as DofEmulateCode)
static int DofEmulateRaise(const DofSideT *s, int side, float storedZ, int c)
{
    int i;
    for (i = 0; i < s->n; ++i)
        if ((side == DOF_FAR ? s->s[i].z > storedZ : s->s[i].z < storedZ) && s->s[i].code > c) c = s->s[i].code;
    return c;
}
// the radius frame's one composite: the far side's slices with every near code and every radius code added (the far side's
// ops: DofComposeOps(out, strength, DOF_FAR, ...)); the slices are the far side's (the hole code reads them)
static void DofRadSide(const DofPlanT *pl, const DofRadT *rt, DofSideT *out)
{
    *out = pl->side[DOF_FAR];
    out->codes |= pl->side[DOF_NEAR].codes | rt->codes;
}
#endif
