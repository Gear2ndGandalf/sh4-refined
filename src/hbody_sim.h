// v3.62 HY362: Henry's first-person body in Room 302 (hbody.inc), the pure parts. Native test: test\hbody_sim_test.c
// (test\build_hbody_test.cmd). The contract with Playable Eileen v1.26+: SH4PlayableEileen\staging\s66_hbody\
// HBODY_CONTRACT.md (SH4R_Room302Body, 'R3HB' v1, 52 bytes; SH4PE_Room302Yield v2, 36 bytes; offer bit R3_HBODY = 4);
// what PE does for Eileen, site by site: FP_BODY_DATA.md beside it. Henry's numbers: tools\hy362_measure.py on the vanilla
// bank (henry01.bin md5 bdf537ca, 173 entries, 30 bones); its output is staging\v362_feedback\w12_henry\measure\.
#ifndef HBODY_SIM_H
#define HBODY_SIM_H
#include <math.h>
#include <float.h>
#include <stddef.h>
#include <string.h>
#include "wake_flags.h"  // v3.88 MERGE

// ---------------------------------------------------------------- the contract
#define HY_TABLE_MAGIC 0x42483352u  // 'R3HB' in memory
#define HY_TABLE_VERSION 1u
#define R3_HBODY 4u                 // SH4R_Room302's offer bit (and SH4PE_Room302Yield's yield bit): Henry's body is Refined's
#define R3_EBODY 8u                 // v3.94.0 CORE: ... Eileen's body too (SH4R_Room302Eileen, ebody.inc)
typedef void(__cdecl *HyStageListFn)(int stage);
typedef void(__cdecl *HyVoidFn)(void);
typedef void(__cdecl *HyBuildMatsFn)(unsigned char *obj, float *mats);
typedef int(__cdecl *HyCamPushFn)(const float *m, float *out);
typedef void(__cdecl *HyReleaseFn)(int why);
// SH4R_Room302Body (winmm.dll, DATA, by name): filled statically (valid before any DllMain), pointers never change; read
// and called on the game thread only. Grows by appending; Playable Eileen checks size >= 52 and reads the first 52 bytes.
typedef struct {
    unsigned magic;               // +0  HY_TABLE_MAGIC
    unsigned version;             // +4  1
    unsigned size;                // +8  sizeof (52)
    HyStageListFn stageList;      // +12 0x4F34A6, after Henry's bank was made resident (stage 1, Off)
    HyVoidFn afterUpdate;         // +16 0x52E098, every Room 302 tick while Off (after 0x532990 and PE's Off work)
    HyVoidFn destroy;             // +20 0x52D530, Room 302's player destroy (before the jmp 0x535DD0)
    HyBuildMatsFn buildMats;      // +24 0x55C794, after call 0x418440, the player's model object only
    HyCamPushFn camPush;          // +28 0x4FFBB3, the view 0x10834D0 in stage 1: 1 = push *out
    HyReleaseFn release;          // +32 1 = an On switch in Room 302, 2 = another bank swap while Off, 3 = left without destroy
    volatile float eyeY;          // +36 0x500A29's [esp+14h] (stock -300.0)
    volatile float eyeSub;        // +40 0x500A53 / 0x500A6B's fsub operand (stock 300.0)
    volatile float bobMul;        // +44 0x500A4D / 0x500A65's fmul operand (stock 3.0)
    unsigned reserved;            // +48 0
} HyTable;
typedef char HyTableSize[sizeof(HyTable) == 52 && offsetof(HyTable, stageList) == 12 && offsetof(HyTable, release) == 32 &&
                         offsetof(HyTable, eyeY) == 36 && offsetof(HyTable, bobMul) == 44 && offsetof(HyTable, reserved) == 48
                             ? 1 : -1];
#define HY_STOCK_EYEY (-300.0f)   // the immediate at 0x500A29
#define HY_STOCK_EYESUB 300.0f    // [0x5B8064]
#define HY_STOCK_BOBMUL 3.0f      // [0x5B79E4]

// SH4PE_Room302Yield v2 (dsound.dll, DATA): v1's 20 bytes, then these (no size field: v1 = 20 bytes, v2 = 36)
typedef struct {
    unsigned magic, version;
    volatile long decided, yield;
    unsigned peVersion;
    volatile long henryBody;      // +20 1 = while Off the Room 302 sites call SH4R_Room302Body this session
    volatile long headHidden;     // +24 1 while her first-person body is built and HideHead is on
    const void *volatile henryBank;  // +28 the henry01 table the player plays now, 0 = none resident
    volatile long bankSerial;     // +32 +1 at every bank load, map or unmap (also at the same address)
} HyPeYield2;
typedef char HyPeYield2Size[sizeof(HyPeYield2) == 36 && offsetof(HyPeYield2, henryBody) == 20 &&
                            offsetof(HyPeYield2, headHidden) == 24 && offsetof(HyPeYield2, henryBank) == 28 &&
                            offsetof(HyPeYield2, bankSerial) == 32 ? 1 : -1];

// ---------------------------------------------------------------- who draws Henry's body (the host)
enum {
    HY_HOST_WAIT,     // Playable Eileen is loaded and has not decided yet (its DllMain runs after ours): decide on a tick
    HY_HOST_NATIVE,   // no Playable Eileen: Refined patches the body sites itself
    HY_HOST_PE,       // Playable Eileen v1.26+ calls SH4R_Room302Body from its sites while Off
    HY_HOST_OLD_PE,   // an older Playable Eileen (no SH4PE_Room302Yield v2): its sites, no body (rows grey)
    HY_HOST_PE_NO,    // v1.26+ that does not yield the body ([Room302] HandOver=0, or its sites failed): rows grey
    HY_HOST_NONE      // no host: the native sites failed their byte check, the table was refused, a fault
};
static const char *const kHyHostName[6] = { "waiting for Playable Eileen", "SH4 Refined's own sites (no Playable Eileen)",
                                            "Playable Eileen's sites (v1.26+ calls SH4 Refined)", "none (Playable Eileen older than 1.26)",
                                            "none (Playable Eileen 1.26+ keeps it: [Room302] HandOver=0 or its sites failed)",
                                            "none (see the lines above)" };
typedef struct {
    int peMapped;          // dsound.dll with SH4PE_Patches is in the process
    int yieldExp;          // ... with SH4PE_Room302Yield, magic 'R302'
    unsigned yieldVersion; // its version (v2 = the body fields)
    int decided;           // its decided field
    unsigned yieldMask;    // its yield field
    long henryBody;        // its henryBody (v2)
    int atTick;            // the first game tick (every DllMain has run)
    int nativeOk;          // without PE: Refined's sites went in (or would: the check is the caller's)
} HyHostIn;
static int HyDecideHost(const HyHostIn *in)
{
    if (!in->peMapped) return in->nativeOk ? HY_HOST_NATIVE : HY_HOST_NONE;
    if (!in->yieldExp || in->yieldVersion < 2u) return HY_HOST_OLD_PE;
    if (!in->decided) return in->atTick ? HY_HOST_PE_NO : HY_HOST_WAIT;  // (its Init never decided: it keeps everything)
    return (in->yieldMask & R3_HBODY) && in->henryBody == 1 ? HY_HOST_PE : HY_HOST_PE_NO;
}

// ---------------------------------------------------------------- the rows (Controls > Room 302 > Henry's Body)
enum { HYK_BODY, HYK_HEAD, HYK_EYE, HYK_BACK, HYK_DOWN, HYK_NEAR,
       HYK_HAND,  // v3.100.0 HENRY: his reaching hand (earm.inc)
       HYK_N };
#define HY_EYE_N 6
#define HY_BACK_N 7
#define HY_DOWN_N 6
#define HY_NEAR_N 6
static const float kHyEye[HY_EYE_N] = { 0.0f, 312.0f, 322.0f, 332.0f, 342.0f, 352.0f };  // 0 = Game (the absolute -300)
static const float kHyBack[HY_BACK_N] = { 0.0f, 5.0f, 10.0f, 15.0f, 20.0f, 30.0f, 40.0f };
static const float kHyDown[HY_DOWN_N] = { -10.0f, -5.0f, 0.0f, 5.0f, 10.0f, 20.0f };
static const float kHyNear[HY_NEAR_N] = { 0.0f, 4.0f, 8.0f, 12.0f, 20.0f, 30.0f };  // 0 = Game (Room 302's own 50)
static const int kHyCount[HYK_N] = { 2, 2, HY_EYE_N, HY_BACK_N, HY_DOWN_N, HY_NEAR_N, 2 /* v3.100.0 HENRY */ };
static const int kHyDefault[HYK_N] = { 1, 1, 3, 0, 2, 3, 0 /* v3.100.0 HENRY: Off */ };  // On, On, 332, 0, 0, 12
static const char *const kHyKey[HYK_N] = { "HenryBody", "HenryHideHead", "HenryEyeHeight", "HenryBodyBack", "HenryBodyDown",
                                           "HenryNearClip", "HenryReach" /* v3.100.0 HENRY */ };
static float HyVal(int k, int i)
{
    if (k < 0 || k >= HYK_N) return 0.0f;
    if (i < 0 || i >= kHyCount[k]) i = kHyDefault[k];
    switch (k) {
    case HYK_EYE: return kHyEye[i];
    case HYK_BACK: return kHyBack[i];
    case HYK_DOWN: return kHyDown[i];
    case HYK_NEAR: return kHyNear[i];
    }
    return (float)i;  // the switches: 0 / 1
}
// The row index of an ini number (switches: 0 = Off, anything else On; Game rows: <= 0 = Game; else the nearest value, the
// lower on a tie). *exact = it is one of the row's values.
static int HyIndexOf(int k, float v, int *exact)
{
    int i, best = 0;
    float bd = 1e9f;
    if (exact) *exact = 1;
    if (k < 0 || k >= HYK_N || !(v == v)) {
        if (exact) *exact = 0;
        return k >= 0 && k < HYK_N ? kHyDefault[k] : 0;
    }
    if (k == HYK_BODY || k == HYK_HEAD || k == HYK_HAND) {  // v3.100.0 HENRY
        if (exact) *exact = v == 0.0f || v == 1.0f;
        return v != 0.0f;
    }
    if ((k == HYK_EYE || k == HYK_NEAR) && v <= 0.0f) {
        if (exact) *exact = v == 0.0f;
        return 0;
    }
    for (i = 0; i < kHyCount[k]; ++i) {
        const float d = fabsf(HyVal(k, i) - v);
        if (d < bd - 1e-4f) bd = d, best = i;
    }
    if (exact) *exact = bd < 1e-3f;
    return best;
}

// ---------------------------------------------------------------- Henry's measured numbers (tools\hy362_measure.py)
// bind: head joint (bone 11) 317.1 above the floor, 7.0 BEHIND the root (hers 307.3, 6.1 ahead); head tip 320.9, neck 303.3.
// idle (slot 0, 129 frames, loop): the head joint -8.0 .. -5.9 ahead of the root (mean -7.0); walk (slot 1, 30 frames):
// 4.1 .. 7.4; the walk / run mix leans far into the run: w 0.25 16.9, w 0.5 26.4 (the stump follows w, HyStump).
#define HY_HEAD_JOINT 317.1f   // FpPivot's FP_HEAD_JOINT (hers 307.3)
#define HY_NECK_REST (-7.0f)   // FP_NECK_REST: the head joint ahead of the root standing (hers 6.0)
#define HY_PIVOT_DROP 4.5f     // FP_PIVOT_DROP: kept (the pivot below the head joint; checked on Henry's renders, PLAN.md 4)
#define HY_EYE_STOCK 300.0f    // the game's eye above the floor (absolute -300)
#define HY_FLOOR 15.0f         // P+0x44 = the floor - 15 in Room 302 (its init 0x52DABF; PE FP_FLOOR)
// FpEyeClear's front profile for Henry: per 2-unit band from 230 above the floor, the farthest a torso / neck / leg vertex
// (or the head joint + 3) reaches ahead of the root over idle, walk, walk start and the walk / run mix at 0.5 (the tool's
// kHyClear); -20 = nothing of him there.
#define HY_CLEAR_H0 230.0f
#define HY_CLEAR_STEP 2.0f
#define HY_CLEAR_N 56
static const float kHyClear[HY_CLEAR_N] = {
    25.8f, 26.3f, 25.9f, 25.3f, 25.1f, 26.1f, 27.1f, 27.0f, 26.8f, 27.4f, 27.3f, 27.1f, 28.5f, 30.0f,
    29.7f, 28.6f, 28.6f, 27.9f, 29.9f, 28.8f, 28.5f, 28.2f, 28.5f, 27.8f, 27.7f, 30.6f, 29.6f, 30.3f,
    33.4f, 30.6f, 31.3f, 28.8f, 30.0f, 29.4f, 26.4f, 29.4f, 25.1f, 29.4f, 25.1f, 26.9f, 13.6f, 25.6f,
    11.7f, 10.2f, -2.9f, -4.6f, -4.6f, -20.0f, -20.0f, -20.0f, -20.0f, -20.0f, -20.0f, -20.0f, -20.0f, -20.0f };
#define HY_CLEAR_MARGIN 2.0f
#define HY_CLEAR_FADE 1.5f
#define HY_CLEAR_MARGIN0 (-10.0f)
#define HY_CLEAR_P0 0.2618f    // 15 degrees down
#define HY_CLEAR_P1 0.9599f    // 55 degrees down
#define HY_STUMP_H 300.9f      // his head-weighted vertices reach down to 300.9 above the floor (hers: 288)
static const float kHyLeanW[3] = { 7.4f, 16.9f, 26.4f };  // the head joint's lean max at run-mix weight 0, 0.25, 0.5
#define HY_LEAN_IDLE (-5.9f)
// The stump: the folded head gathers at his head joint, as far ahead of the root as his lean: standing his idle's, walking
// his walk's at the run-mix weight w (0.5 and up: 0.5's). move = how much he walks, 0 (standing) .. 1, eased by the caller
// so the eye glides forward as he leans into a walk (an instant switch would jump the eye by 13). +3 (the tool's rule).
static float HyStump(float move, float w)
{
    float l;
    move = !(move > 0.0f) ? 0.0f : (move > 1.0f ? 1.0f : move);
    w = !(w > 0.0f) ? 0.0f : (w > 0.5f ? 0.5f : w);
    l = w <= 0.25f ? kHyLeanW[0] + (kHyLeanW[1] - kHyLeanW[0]) * (w / 0.25f) : kHyLeanW[1] + (kHyLeanW[2] - kHyLeanW[1]) * ((w - 0.25f) / 0.25f);
    return HY_LEAN_IDLE + move * (l - HY_LEAN_IDLE) + 3.0f;
}
static int HyFinite(float v) { return v == v && v < FLT_MAX && v > -FLT_MAX; }
// FpEyeClear with Henry's tables: the least distance the eye must be ahead of the root at height h above the floor and
// pitch atan2(s, c) down; stump = HyStump(..).
static float HyEyeClear(float h, float s, float c, float stump)
{
    const float pitch = atan2f(s, c);
    const float edge = pitch + 0.41888f - 1.5707963f;  // the view's lower edge past straight down (24 degrees half height)
    const float bt = edge > 0.0f ? tanf(edge) : 0.0f;
    const float lo = h - (4.0f + 12.0f * (s > 0.0f ? s : 0.0f)), hi = h + 2.0f + 10.0f * (c > 0.0f ? c : 0.0f);
    float u = (pitch - HY_CLEAR_P0) / (HY_CLEAR_P1 - HY_CLEAR_P0), marg, need = -1e9f, st;
    int i;
    u = u < 0.0f ? 0.0f : (u > 1.0f ? 1.0f : u);
    marg = HY_CLEAR_MARGIN0 + (HY_CLEAR_MARGIN - HY_CLEAR_MARGIN0) * u * u * (3.0f - 2.0f * u);
    for (i = 0; i < HY_CLEAR_N; ++i) {
        const float hb = HY_CLEAR_H0 + ((float)i + 0.5f) * HY_CLEAR_STEP;
        const float out = (lo > hb ? lo - hb : 0.0f) + (hb > hi ? hb - hi : 0.0f);
        const float n = kHyClear[i] + marg + (h > hb ? h - hb : 0.0f) * bt - HY_CLEAR_FADE * out;
        if (n > need) need = n;
    }
    st = stump + HY_CLEAR_MARGIN + (h > HY_STUMP_H ? h - HY_STUMP_H : 0.0f) * bt;
    return st > need ? st : need;
}
// FpPivot for Henry: the eye's offset from its rest spot (straight above the root, back + HY_NECK_REST ahead of it) for a
// view forward row fwd (y down). back = Camera Ahead, eyeH = Eye Height (0 = the game's 300), down = Body Down. *push =
// how far the clearance moved the eye forward. Returns 0 (off = 0) when the row cannot be read.
static int HyPivot(const float *fwd, float back, float eyeH, float down, float stump, float *off, float *push)
{
    const float pa = back > 0.0f ? back : 0.0f;
    float h = (eyeH > 0.0f ? eyeH : HY_EYE_STOCK) - HY_HEAD_JOINT, pb, s, c, hx, hz, along, dn, eh, ahead, need;
    off[0] = off[1] = off[2] = 0.0f;
    if (push) *push = 0.0f;
    if (!fwd) return 0;
    h = h < 0.0f ? 0.0f : (h > 25.0f ? 25.0f : h);
    pb = h + HY_PIVOT_DROP;
    s = fwd[1];
    s = s > 0.9998f ? 0.9998f : (s < -0.9998f ? -0.9998f : s);
    c = sqrtf(fwd[0] * fwd[0] + fwd[2] * fwd[2]);
    if (!HyFinite(s) || !HyFinite(c) || c < 1e-4f) return 0;
    hx = fwd[0] / c, hz = fwd[2] / c;
    along = pa * c + pb * s - pa;
    dn = pa * s - pb * c + pb;
    eh = (eyeH > 0.0f ? eyeH : HY_EYE_STOCK) - dn + down;
    ahead = back + HY_NECK_REST + along;
    need = HyEyeClear(eh, s, c, stump);
    if (HyFinite(need) && need > ahead) {
        along += need - ahead;
        if (push) *push = need - ahead;
    }
    off[0] = hx * along, off[1] = dn, off[2] = hz * along;
    return HyFinite(off[0]) && HyFinite(off[1]) && HyFinite(off[2]);
}

// ---------------------------------------------------------------- the eye and bob values (the table's three floats)
// body: the First Person Body row; eyeH: Eye Height (0 = Game); floorY = P+0x44 + HY_FLOOR (y down). With the body row
// Off or Eye Height Game: the game's three (the contract). Else floor-relative: eye y = floor - eyeH (absolute -eyeH when
// the floor is not a number or outside -400..400), eyeSub = -eyeY, the stock bob kept.
static void HyEyeValues(int body, float eyeH, float floorY, float *eyeY, float *eyeSub, float *bobMul)
{
    *eyeY = HY_STOCK_EYEY, *eyeSub = HY_STOCK_EYESUB, *bobMul = HY_STOCK_BOBMUL;
    if (!body || !(eyeH > 0.0f)) return;
    *eyeY = HyFinite(floorY) && floorY >= -400.0f && floorY <= 400.0f ? floorY - eyeH : -eyeH;
    *eyeSub = -*eyeY;
}

// ---------------------------------------------------------------- the walk (Henry's strides, sh4animcheck skate)
// ground units per walk-clip frame of the walk 1 + run 4 mix at w 0, .25, .5, .75, 1 (hers healthy 9.94 .. 20.8)
static const float kHyStride[5] = { 9.29f, 11.02f, 14.57f, 16.73f, 18.96f };
#define HY_CAD_MAX 0.9f        // walk clip frames per 30 Hz tick before the run is mixed in (PE FP_CAD_MAX)
#define HY_WALK_TABLE 1.15f    // the general table's speed of state 1 ([0x694C1C]) when it cannot be read
static float HyStride(float w)
{
    int i;
    float u;
    w = w < 0.0f ? 0.0f : (w > 1.0f ? 1.0f : w);
    i = (int)(w * 4.0f);
    if (i > 3) i = 3;
    u = w * 4.0f - (float)i;
    return kHyStride[i] + u * (kHyStride[i + 1] - kHyStride[i]);
}
// the run-mix weight that keeps the walk at or below HY_CAD_MAX clip frames per 30 Hz tick at this ground speed
static float HyMixFor(float speed30)
{
    const float need = speed30 / HY_CAD_MAX;
    int i;
    if (!(need > kHyStride[0])) return 0.0f;
    for (i = 0; i < 4; ++i)
        if (need <= kHyStride[i + 1]) return ((float)i + (need - kHyStride[i]) / (kHyStride[i + 1] - kHyStride[i])) / 4.0f;
    return 1.0f;
}
// walk clip frames per 30 Hz tick for this speed (clamped as PE: 0.05 .. 3)
static float HyCadence(float speed30, float w)
{
    float c = speed30 / HyStride(w);
    return !(c == c) ? 0.05f : c < 0.05f ? 0.05f : (c > 3.0f ? 3.0f : c);
}
// the tick's per-30 Hz scale (the game's clip step per tick is 7680 / rate): fps = [0x5D5248]
static float HyRateK(int fps) { return fps >= 10 && fps <= 240 && fps != 30 ? 30.0f / (float)fps : 1.0f; }
static float HyDt(int fps) { return fps >= 10 && fps <= 240 ? 1.0f / (float)fps : 1.0f / 30.0f; }

// ---------------------------------------------------------------- show / hide (PE FpLate's reasons, first that holds)
enum { HYH_SHOW, HYH_CUTSCENE, HYH_STATE, HYH_SCRIPT, HYH_SCENECAM, HYH_AWAY, HYH_N };
static const char *const kHyHideName[HYH_N] = { "shown", "a cut-scene", "the player's state (an event)", "scripted control",
                                                "a scene camera (peephole, door viewer, event shot)", "the camera away from him" };
typedef struct {
    int cutscene;         // [0xFD5C20] != 0
    int pstate;           // [P+0x214]
    int scripted;         // [P+0x218] != 0
    int peep;             // v3.112.0 PEEP: [0xFD5BE8] != 0: a look through the front door's peephole or the hole in the wall. The plain look runs in play, with
                          // the player's own camera handed on: nothing else here tells it, and the hand that pressed stood before the glass
    float rc[3], dc[3];   // the render camera's eye 0x12E3E30 [12..14], the drawn camera's 0xFD5AC0 [12..14]
    float px, pz;         // P+0x40, P+0x48
} HyHideIn;
static int HyHideWhyFar(const HyHideIn *in, float dist)  // v3.94.0 CORE: + dist (hers reaches further ahead)
{
    float ex, ez;
    if (in->cutscene) return HYH_CUTSCENE;
    if (in->pstate >= 100) return HYH_STATE;
    if (in->scripted) return HYH_SCRIPT;
    if (in->peep) return HYH_SCENECAM;
    if (!(fabsf(in->rc[0] - in->dc[0]) <= 1.0f && fabsf(in->rc[1] - in->dc[1]) <= 1.0f && fabsf(in->rc[2] - in->dc[2]) <= 1.0f))
        return HYH_SCENECAM;  // (a NaN counts as another camera)
    ex = in->dc[0] - in->px, ez = in->dc[2] - in->pz;
    if (!(ex * ex + ez * ez <= dist * dist)) return HYH_AWAY;
    return HYH_SHOW;
}
static int HyHideWhy(const HyHideIn *in) { return HyHideWhyFar(in, 64.0f); }

// ---------------------------------------------------------------- v3.63 HB363: the cameras camPush handed on
// The frame (0x4EF980, list 0x62BC78): 0x4EF7C0 first copies the pushed camera 0xFD5B00 to the drawn camera 0xFD5AC0;
// then 0x4EF880 runs the task groups 4, 8, 0x10, 2, 0x40. The Room 302 camera task is group 4 (room init 0x4F0AC0:
// SystemTaskSetGroup(task, 4); 0x4FF900 -> 0x500C10 -> 0x4FFB90, whose 0x4FFBB3 is camPush), the player kind 1 group 8
// (ActorRecordAlloc), so afterUpdate (0x52E098) runs after this frame's push and sees the drawn camera of the push
// before it. v3.62 compared the drawn eye with the newest push only: every frame he moved (or the bob or a turn moved the
// eye) by more than 1 unit, the body hid as "a scene camera" (and the near plane went back to 50): the flicker of his
// body and of Room 302 (the user's 2026-11-29 QA 1). Now the drawn eye may be any of the last HY_PUSH_N pushes (as
// Playable Eileen's FpCleanCamera ring: "FpPose runs a tick after the push it draws").
#define HY_PUSH_N 4
typedef struct {
    float eye[HY_PUSH_N][3];  // the eyes handed on, newest at (n - 1) % HY_PUSH_N
    unsigned n;               // pushes recorded since the build
} HyPushRing;
static void HyPushAdd(HyPushRing *r, const float *eye)
{
    float *e = r->eye[r->n % HY_PUSH_N];
    e[0] = eye[0], e[1] = eye[1], e[2] = eye[2];
    ++r->n;
}
// How many pushes back the eye is (0 = the newest, 1 = the one before, ...), -1 = none of the recorded ones within tol
// on each axis (a NaN never matches)
static int HyPushAge(const HyPushRing *r, const float *eye, float tol)
{
    unsigned k;
    for (k = 0; k < HY_PUSH_N && k < r->n; ++k) {
        const float *e = r->eye[(r->n - 1u - k) % HY_PUSH_N];
        if (fabsf(eye[0] - e[0]) <= tol && fabsf(eye[1] - e[1]) <= tol && fabsf(eye[2] - e[2]) <= tol) return (int)k;
    }
    return -1;
}

// ---------------------------------------------------------------- the near plane (PE FpNearApply / FpNearRestore)
// The rule: set ours while the body shows; restore the saved value only if the current one is still ours (a scene that
// set its own keeps it), and never save our own older value as the one to restore.
typedef struct { int ours; float set, saved; } HyNear;
// v3.100.0 HENRY: at a door his hand is nearer than the game's 50 (seen in the game: with Near Clip Game it was cut away whole). While it is out,
// nothing beyond HY_NEAR_HAND is cut, whatever the row says; the row's own value is back with the hand at rest
#define HY_NEAR_HAND 12.0f
static float HyNearWant(float row, int handOut) { return handOut && (row <= 0.0f || row > HY_NEAR_HAND) ? HY_NEAR_HAND : row; }
// returns 1 and *to = the value to set now (cur = the value now, want = the row's)
static int HyNearApply(HyNear *n, float cur, float want, float *to)
{
    int r = 0;
    if (cur != want) {
        if (!(n->ours && cur == n->set)) n->saved = cur;
        *to = want;
        r = 1;
    }
    n->set = want;
    n->ours = 1;
    return r;
}
static int HyNearRestore(HyNear *n, float cur, float *to)
{
    if (!n->ours) return 0;
    n->ours = 0;
    if (cur == n->set && n->saved > 0.0f) {
        *to = n->saved;
        return 1;
    }
    return 0;
}

// ---------------------------------------------------------------- the body's life (one owner, one end per body)
// Events that end a built body, and what each may touch: the draw task only while it is still ours, the channel and the
// model only while the bank they came from is still the one in play; release(3) (Room 302 left without its destroy: the
// room teardown already freed the draw task, the world's player init owns the object) touches nothing.
enum { HYE_DESTROY, HYE_RELEASE1, HYE_RELEASE2, HYE_RELEASE3, HYE_LOST, HYE_BANK, HYE_ROW_OFF, HYE_STAGE, HYE_FAULT, HYE_JOSEPH, HYE_OTHER, HYE_N };
static const char *const kHyEndName[HYE_N] = { "Room 302's player destroy", "release(1): the switch On in Room 302",
                                               "release(2): another bank of his in Room 302",
                                               "release(3): Room 302 left without its destroy", "lost (draw task, channel or body changed)",
                                               "the bank changed", "the row turned Off", "not Room 302 any more", "a fault",
                                               "the opening nightmare: the player is Joseph",
                                               "the other one is played now" };  // v3.94.0 CORE
#define HYF_TASK 1u   // free the draw task (0x52B020)
#define HYF_CHAN 2u   // free the animation channel (0x55B220)
#define HYF_BODY 4u   // free the model's binding (0x55C2D0)
#define HYF_NEAR 8u   // restore the near plane (HyNearRestore)
// taskOurs / chanOurs / bodyOurs: the liveness checks (PE FpTaskOurs / FpChanOurs / FpBodyOurs); resident: the bank the
// body was built from is still the one in play
static unsigned HyEndPlan(int ev, int taskOurs, int chanOurs, int bodyOurs, int resident)
{
    unsigned f = HYF_NEAR;
    if (ev == HYE_RELEASE3 || ev == HYE_STAGE) return 0;  // v3.62 V362-002 (Codex HY362-001): forget: touch nothing of the game's, not even the near plane (the next scene's camera)
    if (ev == HYE_FAULT) return HYF_NEAR;  // (a fault inside Room 302: only the near plane back, if it is still ours)
    if (taskOurs) f |= HYF_TASK;
    if (chanOurs && resident) f |= HYF_CHAN;
    if (bodyOurs && resident) f |= HYF_BODY;
    return f;
}
// ---- v3.88 J: the opening nightmare. The user (2026-12-25): no first-person body "ONLY in the opening nightmare Room 302
// scene where the player is actually not either Henry or Eileen" (Joseph Schreiber). The mark is the version of the room the
// game loaded (gGame.roomVariant 0xFD5AB0, written by RoomSetVariant 0x4F6FE0 at every room load, behind the black screen;
// its tables 0x62FDF0 .. 0x62FEE0): in stage 1 the bedroom (room 2) is version 30 and the living room (room 1) version 26
// only while no story flag of their lists is set, first of all 0x5E0 (set when the cut-scene that ends the nightmare has
// played); no other row of the seven tables gives 26 or 30. After the film behind that cut-scene the game loads the bedroom
// again (version 2), where Henry wakes up: the switch falls in that load. The other rooms are locked until 0x5E0.
// The flag itself would switch in the living room, before the film: it is not the mark.
// The safe side is a body: a version we do not know, no flags to read, or any flag of a later time (Henry woke up, the hole,
// a world or the hospital done; the game sets none of them in the nightmare, a cheat's journey can leave 0x5E0 clear
// behind it) means Henry.
#define HY_VAR_NIGHT_LIVING 26
#define HY_VAR_NIGHT_BED 30
static int HyJoseph(int stage, int variant, const unsigned char *flags)  // flags: gStoryFlags 0x13D80A0 (0x140 bytes)
{
    int i;
    if (stage != 1 || (variant != HY_VAR_NIGHT_LIVING && variant != HY_VAR_NIGHT_BED) || !flags) return 0;
    for (i = 0; i < WAKE_FLAG_N; ++i)
        if (flags[kWakeFlag[i] / 8] >> (kWakeFlag[i] & 7) & 1) return 0;
    return 1;
}
// One Room 302 tick (afterUpdate): what to do with the body. A built body ends on a fault, the row Off or the host gone,
// a changed bank (Playable Eileen's henryBank / bankSerial, or the resolver's body pointer) or a lost part (the draw task,
// the channel or the model not ours any more), in that order; else it is posed. With none built, one is built when the
// row is On and the host active, but never in the opening nightmare (v3.88 J). (A body ended this tick is built again on the next one, never in the same tick.)
enum { HYA_NONE, HYA_BUILD, HYA_POSE, HYA_END };
typedef struct { int stage1, built, rowOn, hostActive, bankSame, live, fault, joseph; } HyTickIn;  // v3.88 J: + joseph
static int HyTickPlan(const HyTickIn *in, int *endEv)
{
    *endEv = -1;
    if (!in->stage1) return HYA_NONE;  // (stage 0x0A, the crawl, and the worlds: the tick of R3Tick ends a body there)
    if (in->built) {
        if (in->fault) *endEv = HYE_FAULT;
        else if (!in->rowOn || !in->hostActive) *endEv = HYE_ROW_OFF;
        else if (in->joseph) *endEv = HYE_JOSEPH;  // v3.88 J
        else if (!in->bankSame) *endEv = HYE_BANK;
        else if (!in->live) *endEv = HYE_LOST;
        return *endEv >= 0 ? HYA_END : HYA_POSE;
    }
    return in->rowOn && in->hostActive && !in->fault && !in->joseph ? HYA_BUILD : HYA_NONE;
}

// ---------------------------------------------------------------- the head fold (PE FpCollapseHead's plain path)
#define HY_HEAD_BONE 11
#define HY_FOLD_N 6
static const int kHyFoldBones[HY_FOLD_N] = { 11, 23, 32, 33, 34, 35 };  // Henry has 30 bones: 11 and 23 fold
// mats (n bones, 16 floats each): moves every bone's translation by (sx, 0, sz) when 0 < |s| < 40 (the camera drawn this
// frame is newer than the one the pose was placed under); then, when hide, folds the head bones (< n) onto bone 11's
// (shifted) translation, axes x 0.001, saving each first into saved (HY_FOLD_N x 16). Returns the bones folded; *shifted.
static int HyFoldDraw(float *mats, unsigned n, float sx, float sz, int hide, float saved[HY_FOLD_N][16], int *shifted)
{
    unsigned b;
    int k, folded = 0;
    float hx, hy, hz;
    if (shifted) *shifted = 0;
    if (!mats || n <= HY_HEAD_BONE || n > 128) return 0;
    if (HyFinite(sx) && HyFinite(sz) && (sx != 0.0f || sz != 0.0f) && sx * sx + sz * sz < 40.0f * 40.0f) {
        for (b = 0; b < n; ++b) mats[b * 16 + 12] += sx, mats[b * 16 + 14] += sz;
        if (shifted) *shifted = 1;
    }
    if (!hide) return 0;
    hx = mats[HY_HEAD_BONE * 16 + 12], hy = mats[HY_HEAD_BONE * 16 + 13], hz = mats[HY_HEAD_BONE * 16 + 14];
    if (!HyFinite(hx) || !HyFinite(hy) || !HyFinite(hz)) return 0;
    for (k = 0; k < HY_FOLD_N; ++k) {
        float *m;
        int j;
        if ((unsigned)kHyFoldBones[k] >= n) continue;
        m = mats + kHyFoldBones[k] * 16;
        memcpy(saved[k], m, 64);
        for (j = 0; j < 12; ++j) m[j] *= 0.001f;
        m[12] = hx, m[13] = hy, m[14] = hz;
        ++folded;
    }
    return folded;
}
// the post-draw: the saved head bones back (the shadow pass and Refined's redraws then see the whole body)
static void HyUnfold(float *mats, unsigned n, float saved[HY_FOLD_N][16])
{
    int k;
    if (!mats || n <= HY_HEAD_BONE || n > 128) return;
    for (k = 0; k < HY_FOLD_N; ++k)
        if ((unsigned)kHyFoldBones[k] < n) memcpy(mats + kHyFoldBones[k] * 16, saved[k], 64);
}
// the body yaw from the drawn camera's right row (right = (cos, 0, -sin)); fallback when it cannot be read
static float HyYaw(const float *cam, float fallback)
{
    const float y = atan2f(-cam[2], cam[0]);
    return HyFinite(y) && (cam[0] != 0.0f || cam[2] != 0.0f) ? y : fallback;
}
#endif
