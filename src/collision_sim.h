// v3.66 CO366: collision_sim.h: the pure part of the player <-> companion collision at 60 / 120 / 180
// (staging\v365_next\collision\DESIGN.md r1, cause A and group C). No Windows, no game memory: the dll (collision.inc)
// and test\collision_sim_test.c share it.
//
// Cause A: Eileen's knock-down state 8 (0x448150) starts the shove when the player moved more than 15 units in ONE
// tick (0x448221 `fcomp [5B7EE0]`, 15.0), and its speed ramps add a per-tick delta (`fadd [esi+194h]` at 0x4482E4 /
// 0x448378 / 0x4483ED / 0x4484C8, Cynthia's back-off 0x4ECB42). Both are 30 Hz numbers: the threshold becomes
// 15 x 30 / R (R = the player's logic rate in force), the add becomes delta x g_cs (30 / N; 1 at 30 and inside a 30 Hz
// gated update).
// Group C: with CompanionGate=1 her push-apart (0x4498B0 / Cynthia 0x4ECEB0 -> 0x5307B0, the player's push
// accumulator 0x10A19C0) runs on 30 Hz ticks only, while the player's builder clamps a push to 25 x 30 / N per tick:
// the rest was lost. The carry keeps her 30 Hz push (clamped to 25, the 30 Hz clamp) and feeds it in equal shares
// over the next round(R / 30) player ticks. v3.66 FIX1 CO366-001: a share is fed only while her task is still the
// running companion (CoTaskActive) and the frame is one a carry lives in (CoCarryLife); else the carry is dropped.
#ifndef COLLISION_SIM_H
#define COLLISION_SIM_H
#include <math.h>
#include <float.h>
#include <string.h>

#define CO_THR30 15.0f     // [0x5B7EE0]: the shove threshold, units the player moved in one 30 Hz tick
#define CO_PUSH30 25.0f    // 0x52F260: the player's push clamp per 30 Hz tick (5 while P+0x228; the builder keeps that)
#define CO_MAXSHARES 34    // round(1000 / 30): the most shares a carry can have (rates above 1000 are not scaled)

// the shove threshold for the player's logic rate in force (bit-exact 15.0 at 30, in menus / cut-scenes, FrameMode 1)
static float CoShoveThr(int rate)
{
    return rate > 30 && rate <= 1000 ? CO_THR30 * 30.0f / (float)rate : CO_THR30;
}

// the ramp the caves compute: prev + delta x cs (cs = 1: the stock prev + delta)
static float CoRampStep(float prev, float delta, float cs)
{
    return prev + delta * cs;
}

// how many player ticks a 30 Hz push is spread over at this rate (0 = no carry: the stock call)
static int CoCarryShares(int rate)
{
    int n;
    if (rate <= 30 || rate > 1000) return 0;
    n = (rate + 15) / 30;
    return n < 1 ? 1 : n > CO_MAXSHARES ? CO_MAXSHARES : n;
}

// which companion pointer a carry's task was taken as (SH4Decomp src/eileen: gEileenTask 0xFCE6B4, set by EileenSpawn /
// EileenTaskInit, cleared by EileenTaskDestroy 0x449A10 and 0x445BC0; gCynthiaTask 0xFD5A50, set by CynthiaTaskEnsure /
// CynthiaScriptedTask, cleared by CynthiaTaskDestroy 0x4EB920 and 0x4EB7B0). A freed slot is zeroed (SystemTaskFree
// 0x553AA0: update +0x404 = 0), a parked one changes group (+0x42E: 0x44A0F0 sets Eileen's to 0x20) or is skipped by
// the task loop (+0x42C bit 0, SystemTaskRunGroup 0x553850).
#define CO_EILEEN 0
#define CO_CYNTHIA 1
#define CO_TASK_FN 0x404     // Task.update (0 = a free slot)
#define CO_TASK_FLAGS 0x42C  // Task.flags (bit 0: the task loop skips it)
#define CO_TASK_GROUP 0x42E  // Task.group
#define CO_EILEEN_TASK 0xFCE6B4UL   // gEileenTask
#define CO_CYNTHIA_TASK 0xFD5A50UL  // gCynthiaTask
static const unsigned long kCoTaskAt[2] = { CO_EILEEN_TASK, CO_CYNTHIA_TASK };
// her updates (the CompanionGate rows of sh4windowmod.c kGateFn): Eileen 0x44ADE0 EileenTaskUpdate, 0x44B110 the final
// boss walk, 0x44B3D0 idle in a room; Cynthia 0x4ED000 CynthiaTaskUpdate, 0x4ED4F0 her scripted variant
#define CO_NFN_E 3
#define CO_NFN_C 2
static const unsigned long kCoFnE[CO_NFN_E] = { 0x44ADE0, 0x44B110, 0x44B3D0 };
static const unsigned long kCoFnC[CO_NFN_C] = { 0x4ED000, 0x4ED4F0 };

// fn is one of companion who's updates
static int CoIsCompanionFn(int who, unsigned long fn)
{
    const unsigned long *const fns = who == CO_EILEEN ? kCoFnE : who == CO_CYNTHIA ? kCoFnC : 0;
    const int n = who == CO_EILEEN ? CO_NFN_E : who == CO_CYNTHIA ? CO_NFN_C : 0;
    int k;
    for (k = 0; k < n; ++k)
        if (fns[k] == fn) return 1;
    return 0;
}

// v3.66 FIX1 CO366-001: task = what companion who's pointer holds now, slotOk = it is a slot of the task pool (the dll's
// TaskSlotOk): the task while it runs one of her updates and the task loop does not skip it, else NULL; its group in
// *group (-1 when NULL). The dll's CoCarryActive reads the pointer and calls this; the test runs it on its own slots.
static const void *CoTaskActive(const unsigned char *task, int slotOk, int who, int *group)
{
    unsigned long fn;
    *group = -1;
    if (!task || !slotOk) return 0;
    memcpy(&fn, task + CO_TASK_FN, 4);
    if (!CoIsCompanionFn(who, fn) || *(const short *)(task + CO_TASK_FLAGS) & 1) return 0;
    *group = *(const short *)(task + CO_TASK_GROUP);
    return task;
}

// one carry slot (Eileen and Cynthia never exist together; the dll logs if both push in one 30 Hz tick)
typedef struct {
    float v[3];        // her 30 Hz push, clamped to CO_PUSH30
    int n, left;       // shares in all / still to feed
    int rate;          // the rate in force when it was taken (a switch drops it)
    unsigned room;     // stage << 16 | room when it was taken (a room change drops it)
    const void *task;  // whose push it is (her next 30 Hz tick without contact drops it)
    int who;           // CO_EILEEN / CO_CYNTHIA: the companion pointer that named the task when it was taken
    int group;         // the task's group when it was taken (a change: she was parked)
} CoCarry;

static void CoCarryDrop(CoCarry *c)
{
    c->n = c->left = 0;
    c->task = 0;
    c->who = -1;
}

// takes her push v (x, y, z) at a 30 Hz gated tick: 1 = carried (do not call 0x5307B0), 0 = call it as stock
// (rate <= 30, a rate above 1000, a push that is not a finite number, or a task that is not the running companion
// named by gEileenTask / gCynthiaTask: who < 0)
static int CoCarryTake(CoCarry *c, const float *v, int rate, unsigned room, const void *task, int who, int group)
{
    const int n = CoCarryShares(rate);
    float len, k = 1.0f;
    if (!n || !task || (who != CO_EILEEN && who != CO_CYNTHIA) || !_finite(v[0]) || !_finite(v[1]) || !_finite(v[2]))
        return 0;
    len = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (len > CO_PUSH30) k = CO_PUSH30 / len;
    c->v[0] = v[0] * k;
    c->v[1] = v[1] * k;
    c->v[2] = v[2] * k;
    c->n = c->left = n;
    c->rate = rate;
    c->room = room;
    c->task = task;
    c->who = who;
    c->group = group;
    return 1;
}

// v3.66 FIX1 CO366-001: the frame's state lets a carry go on: gameplay (mode 6, phase 0), no movie ([0xECB1B4]), no save
// load running ([0xFD5A74]: the load menu and Refined's Quick Load, until the world start applied the image), no stage /
// room change pending ([0xFD5AA0] / [0xFD5AA4]), and the player alive (Henry's HP [0x10A0F28] as float bits > 0: a
// positive number; 0, -0, a negative value or a NaN with the sign set stop it). v3.66 FIX1 audit R11: also no door in
// use (door: gGame.exit [0xFD5C3C], set by 0x4F06D0 the frame the player takes an exit, before the room change starts),
// no screen fade (fading: gScreenFadeLevel / gScreenFadeTarget [0x137F98C] / [0x137F990], a door's or a scene's start)
// and no script holding the player's update (held: [0x10A1E98], a scripted move / warp). The same gates Ghost Teleport's
// GtCanGo refuses a warp on (teleport.inc).
static int CoCarryLife(int gameplay, int movie, int loading, int pending, int hpBits, int door, int fading, int held)
{
    return gameplay && !movie && !loading && !pending && hpBits > 0 && !door && !fading && !held;
}

// the next share at a frame end: 1 = out holds it (feed it to 0x5307B0), 0 = nothing to feed, -1 = dropped now (a rate
// switch, a room change, a frame CoCarryLife refuses, or her task is no longer the running companion: active = the task
// the carry's companion pointer (c->who) names now while it runs one of her updates and is not skipped, NULL if none;
// group = that task's group). v3.66 FIX1 CO366-001: a death / despawn (the slot freed, the pointer cleared), a task
// replaced in the same room (Eileen <-> Cynthia, a re-created task: another pointer, or the same slot under the other
// pointer) or a parked one (group, skip bit) stop the push at once, not at her next 30 Hz tick.
static int CoCarryNext(CoCarry *c, float *out, int rate, unsigned room, int live, const void *active, int group)
{
    float k;
    if (c->left <= 0) return 0;
    if (!live || rate != c->rate || room != c->room || !active || active != c->task || group != c->group) {
        CoCarryDrop(c);
        return -1;
    }
    k = 1.0f / (float)c->n;
    out[0] = c->v[0] * k;
    out[1] = c->v[1] * k;
    out[2] = c->v[2] * k;
    if (--c->left <= 0) CoCarryDrop(c);
    return 1;
}

// her gated update ended: no push from the task whose carry this is = no contact on this 30 Hz tick (as at 30)
static int CoCarryGateExit(CoCarry *c, const void *task, int pushed)
{
    if (pushed || c->left <= 0 || c->task != task) return 0;
    CoCarryDrop(c);
    return 1;
}

// the x87 cave of the five ramp sites (`fadd dword ptr [esi+194h]` -> `call hkShoveRamp; nop`): st0 = st0 + delta x g_cs.
// One more x87 slot for one instruction (each site has only prev_speed on the stack: `fld [esi+1D0h]` before it).
// The test runs this same text against `fadd` (bit-exact at g_cs = 1).
#define CO_RAMP_CAVE(csvar) \
    __asm fld dword ptr [esi + 194h] \
    __asm fmul dword ptr [csvar] \
    __asm faddp st(1), st \
    __asm ret

// the sites (VA, bytes checked, what) for the install and the test's check against the stock exe
#define CO_NSITE_A 6
#define CO_NSITE_C 2
typedef struct { unsigned long va; int len; unsigned char stock[6]; const char *what; } CoSite;
static const CoSite kCoSiteA[CO_NSITE_A] = {
    { 0x448221, 6, { 0xD8, 0x1D, 0xE0, 0x7E, 0x5B, 0x00 }, "Eileen's shove threshold (fcomp [5B7EE0], 15.0)" },
    { 0x4482E4, 6, { 0xD8, 0x86, 0x94, 0x01, 0x00, 0x00 }, "Eileen's gentle step back ramp" },
    { 0x448378, 6, { 0xD8, 0x86, 0x94, 0x01, 0x00, 0x00 }, "Eileen's shove forward ramp" },
    { 0x4483ED, 6, { 0xD8, 0x86, 0x94, 0x01, 0x00, 0x00 }, "Eileen's gentle step forward ramp" },
    { 0x4484C8, 6, { 0xD8, 0x86, 0x94, 0x01, 0x00, 0x00 }, "Eileen's shove back ramp" },
    { 0x4ECB42, 6, { 0xD8, 0x86, 0x94, 0x01, 0x00, 0x00 }, "Cynthia's back-off ramp" },
};
static const CoSite kCoSiteC[CO_NSITE_C] = {
    { 0x4499F4, 5, { 0xE8, 0xB7, 0x6D, 0x0E, 0x00 }, "Eileen's push-apart (call 5307B0)" },
    { 0x4ECFE6, 5, { 0xE8, 0xC5, 0x37, 0x04, 0x00 }, "Cynthia's push-apart (call 5307B0)" },
};
#define CO_PUSH_FN 0x5307B0UL      // void __cdecl (Vec4 *move): adds move to the player's push 0x10A19C0
#define CO_THR_CONST 0x5B7EE0UL    // the shared 15.0 (40 users: never changed; only 0x448221's operand is repointed)

#endif
