// v3.62 AI362 (staging/v362_feedback/w7_ai/PLAN.md; the user's v3.61 Improvement 1: "every wandering enemy ... like this
// gum head tend to run in circles or into walls constantly"): the pure parts of the wander watch and of AI362's per-tick
// rows. Pure C (no game memory): included by wander.inc and by the native test test/wander_test.c
// (test/build_wander_test.cmd). GOG v7 VAs; every byte string read from the stock exe (SH4Decomp orig/sh4.exe, md5 15a85581).
#ifndef WANDER_SIM_H
#define WANDER_SIM_H
#include <float.h>
#include <math.h>
#include <string.h>

// ---------------------------------------------------------------- the per-tick rolls the v3.0 tail missed
// Each row is a `fcomp dword ptr ds:[c]` (D8 1D c32) that compares a MathRand01() roll (0x4215D0) made EVERY TICK with a
// 30 Hz chance. Refined's fps tail (fps_tail_table.h, generated) converts the first threshold of two of these cascades but
// not these: at 180 fps the roll is made six times as often, so an unconverted branch fires up to seven times as often per second, and in the
// victims' ghost cascade the thresholds fall out of order (0.001 and 0.002 converted, 0.0015 and 0.005 not: the 0.002
// branch can never fire). Each row gets the tail's own rule for a per-tick chance: p(N) = 1 - (1 - p30)^(30 / N), applied
// to the cumulative threshold, so a cascade keeps its order and each branch its 30 Hz rate per second.
typedef struct {
    unsigned va;               // the fcomp
    unsigned char orig[6];     // its stock bytes (D8 1D + the constant's address)
    float p30;                 // the constant's stock value (a chance per 30 Hz tick)
    const char *what;
} WaRateRow;
static const WaRateRow kWaRate[] = {
    // Gum Head state 3 (0x49A940, standing idle) step 2: r < 0.0001 (tail row 0x49AA90) -> walk off (state 9), else
    // r < 0.0005 -> the fidget (anim 0x44, then state 3 again): the same roll, the second threshold unconverted
    { 0x49AAC1, { 0xD8, 0x1D, 0x64, 0x74, 0x5B, 0x00 }, 0.0005f, "Gum Head standing idle: its fidget (state 3)" },
    // a victim's ghost approaching (0x4B04D0 state 2, step 1, each tick it sees you after its timer): r < 0.001 (tail
    // 0x4B08D8) / 0.0015 / 0.002 (tail 0x4B09A5) / 0.005 -> its three looks and its arm reach (anim 4, arm mode 2)
    { 0x4B093F, { 0xD8, 0x1D, 0xBC, 0xB4, 0x5B, 0x00 }, 0.0015f, "victim's ghost approach: its second look (state 2)" },
    { 0x4B0A1F, { 0xD8, 0x1D, 0x7C, 0x74, 0x5B, 0x00 }, 0.005f, "victim's ghost approach: its arm reach (state 2)" },
    // the Wheelchair's idle (0x4CAC70, called each tick from its roam, state 1 0x4CB260, and its state 5 0x4CAE30): r < 0.002 / 0.004 in
    // anim 0 -> its rock anims 1 / 2
    { 0x4CACF3, { 0xD8, 0x1D, 0x90, 0xAA, 0x5B, 0x00 }, 0.002f, "Wheelchair idle: its first rock" },
    { 0x4CAD3A, { 0xD8, 0x1D, 0xA4, 0xB7, 0x5B, 0x00 }, 0.004f, "Wheelchair idle: its second rock" },
};
#define WA_NRATE ((int)(sizeof kWaRate / sizeof kWaRate[0]))
// the chance at N ticks a second of a per-tick chance p30 at 30 (the tail's rule; N <= 30 or a bad p: p30 itself)
static double WaRateP(double p30, int n)
{
    if (n <= 30 || !(p30 > 0.0) || !(p30 < 1.0)) return p30;
    return 1.0 - pow(1.0 - p30, 30.0 / (double)n);
}

// ---------------------------------------------------------------- the wander watch
// Which wanders are watched (the decomp's matched code):
//   Gum Head 07 (variants 0 / 1; not the event kinds 6 / 7): state 9 (0x49AF50, crawling wander) step 2: its goal
//     (GumHeadWork +0x00) 600 ahead, reached within 300 (90000 = 300^2); state 3 (0x49A940, standing idle) step 2: the
//     goal 400 ahead, reached within 200. Both turn at 60 deg/s toward it (x3 in contact with the world) and pick the next
//     goal at step 1 (from their facing; 0x455050 turns it off a wall ahead in 30 deg steps).
//   Twin Victim 08 (not the event kind 6): state 1 (0x4C63C0) walks forward every tick and turns only while its path
//     (0x46D070 / 0x46D420 over the room's route points) gives a next point: a path that fails leaves it at step 1 at the
//     end of every tick (step 1 picks a point, steps on, step 2 fails and steps back) and it walks straight on.
// An episode: in a watched wander with the same goal for WA_WINDOW s of play time, its distance to the goal never got
// WA_GAIN nearer than its best (no headway) -> classified by what it did meanwhile: WALL (it touched the world on at least
// half the samples), ORBIT (else its path turned 90 deg or more: it circles its goal; turning at the game's 60 deg/s, a
// crawl of 550 u/s has a 525 u turning circle: a goal 600 away at 90 deg lies inside it, never within 300), else SLOW. A Twin Victim at
// step 1 for WA_PATHT s in a row: PATH (its path fails: it walks on unsteered).
enum { WA_FAM_NONE, WA_FAM_GUMHEAD, WA_FAM_TWIN };
enum { WA_OK, WA_ORBIT, WA_WALL, WA_SLOW, WA_PATH, WA_KIND_N };
static const char *const kWaKind[WA_KIND_N] = { "-", "circling its goal", "pressing into the world", "no headway",
                                                "its path fails (it walks on unsteered)" };
#define WA_WINDOW 2.5f    // s of play without headway = an episode
#define WA_GAIN   60.0f   // units nearer than its best = headway
#define WA_SAMPLE 0.1f    // s between the samples of its path (its turn, its contact): the same at every tick rate
#define WA_STEP0  5.0f    // a sample that moved less than this does not turn
#define WA_GOALMOVE 5.0f  // its goal moved more than this: a new goal (the window starts again)
#define WA_PATHT  1.0f    // s at step 1 in a row: its path fails
#define WA_TWOPI  6.2831853f
#define WA_ORBITTURN 1.5707964f  // its path turned 90 deg or more in a window without headway: it circles (60 deg/s x 2.5 s = 150)
#define WA_N 96           // = the enemy list walk's guard

static int WaFamily(int type, int variant, int kind)
{
    if (type == 0x07) return variant >= 2 || kind == 6 || kind == 7 ? WA_FAM_NONE : WA_FAM_GUMHEAD;
    if (type == 0x08) return kind == 6 ? WA_FAM_NONE : WA_FAM_TWIN;
    return WA_FAM_NONE;
}
// 1 = a watched wander that moves toward its goal now; *reach = its goal's reach (units)
static int WaMoving(int fam, int st, int step, float *reach)
{
    if (fam == WA_FAM_GUMHEAD && step == 2 && (st == 9 || st == 3)) {
        *reach = st == 9 ? 300.0f : 200.0f;
        return 1;
    }
    if (fam == WA_FAM_TWIN && st == 1 && step == 2) {
        *reach = 400.0f;
        return 1;
    }
    return 0;
}
// the step a Gum Head goes to for a new goal (its own step 1); -1 = no action for this family / state
static int WaUnstickStep(int fam, int st) { return fam == WA_FAM_GUMHEAD && (st == 9 || st == 3) ? 1 : -1; }

typedef struct {
    unsigned id;
    int fam, st, step;
    float gx, gz;          // its goal now
    float t0, best;        // the window's start; its best distance to the goal in it
    float sx, sz, st0;     // the last path sample (position, time)
    float hd, turn;        // the last sample's heading (radians; < -9 none), the turn summed in the window
    int samples, touch;    // samples in the window, of them in contact with the world
    float pf0;             // Twin: at step 1 since (< 0: not)
    int episodes, unstuck; // this room visit
    float epTurn, epDist;  // the last episode's window: its turn (radians), its distance to the goal at the end
    int epTouch, epSamples;
} WaE;
typedef struct {
    int serial, n, full;
    int ep[WA_KIND_N], epFam[3], unstuck, watched;
    WaE e[WA_N];
} WaRoom;
static void WaRoomReset(WaRoom *r, int serial)
{
    memset(r, 0, sizeof *r);
    r->serial = serial;
}
static WaE *WaFind(WaRoom *r, unsigned id, int fam)
{
    int i;
    WaE *e;
    for (i = 0; i < r->n; ++i)
        if (r->e[i].id == id) return &r->e[i];
    if (r->n >= WA_N) {
        r->full = 1;
        return 0;
    }
    e = &r->e[r->n++];
    memset(e, 0, sizeof *e);
    e->id = id, e->fam = fam, e->st = -1, e->step = -1, e->hd = -10.0f, e->pf0 = -1.0f;
    ++r->watched;
    return e;
}
static float WaWrap(float a)
{
    while (a > 3.14159265f) a -= WA_TWOPI;
    while (a < -3.14159265f) a += WA_TWOPI;
    return a;
}
static void WaRestart(WaE *e, float now, float dist, float px, float pz)
{
    e->t0 = now, e->best = dist, e->turn = 0.0f, e->samples = 0, e->touch = 0;
    e->sx = px, e->sz = pz, e->st0 = now, e->hd = -10.0f;
}
// one tick's look. moving / reach: WaMoving; goal, pos: x / z; contact: the mover's world contact (flags bit 0) now.
// Returns WA_OK or the kind of an episode that ended now (the window starts again after it).
static int WaStep(WaE *e, float now, int st, int step, int moving, float reach, const float *goal, const float *pos,
                  int contact)
{
    float dx, dz, dist;
    const int newState = st != e->st || step != e->step;
    if (e->fam == WA_FAM_TWIN) {  // its path failing: step 1 at every look for WA_PATHT s
        if (st == 1 && step == 1) {
            if (e->pf0 < 0.0f || now < e->pf0) e->pf0 = now;
            else if (now - e->pf0 >= WA_PATHT) {
                e->pf0 = now;  // (the next one after another WA_PATHT s)
                e->st = st, e->step = step;
                return WA_PATH;
            }
        } else {
            e->pf0 = -1.0f;
        }
    }
    e->st = st, e->step = step;
    if (!moving || !goal || !pos || !_finite(goal[0]) || !_finite(goal[1]) || !_finite(pos[0]) || !_finite(pos[1])) {
        e->t0 = -1.0f;
        return WA_OK;
    }
    dx = goal[0] - pos[0], dz = goal[1] - pos[1];
    dist = sqrtf(dx * dx + dz * dz);
    if (newState || e->t0 < 0.0f || now < e->t0 || fabsf(goal[0] - e->gx) > WA_GOALMOVE || fabsf(goal[1] - e->gz) > WA_GOALMOVE) {
        e->gx = goal[0], e->gz = goal[1];
        WaRestart(e, now, dist, pos[0], pos[1]);
        return WA_OK;
    }
    if (dist <= reach) {  // there: the game picks its next goal
        WaRestart(e, now, dist, pos[0], pos[1]);
        return WA_OK;
    }
    if (now - e->st0 >= WA_SAMPLE) {  // a path sample: its turn and its contact
        const float mx = pos[0] - e->sx, mz = pos[1] - e->sz, m = sqrtf(mx * mx + mz * mz);
        ++e->samples, e->touch += contact != 0;
        if (m >= WA_STEP0) {
            const float h = atan2f(mx, mz);
            if (e->hd > -9.0f) e->turn += fabsf(WaWrap(h - e->hd));
            e->hd = h;
        }
        e->sx = pos[0], e->sz = pos[1], e->st0 = now;
    }
    if (dist < e->best - WA_GAIN) {  // headway: a new window from here
        WaRestart(e, now, dist, pos[0], pos[1]);
        return WA_OK;
    }
    if (now - e->t0 < WA_WINDOW) return WA_OK;
    {
        const int kind = e->samples > 0 && 2 * e->touch >= e->samples ? WA_WALL : e->turn >= WA_ORBITTURN ? WA_ORBIT : WA_SLOW;
        e->epTurn = e->turn, e->epDist = dist, e->epTouch = e->touch, e->epSamples = e->samples;
        WaRestart(e, now, dist, pos[0], pos[1]);
        return kind;
    }
}
static void WaCount(WaRoom *r, WaE *e, int kind)
{
    if (kind <= WA_OK || kind >= WA_KIND_N) return;
    ++r->ep[kind], ++e->episodes;
    if (e->fam > 0 && e->fam < 3) ++r->epFam[e->fam];
}

// ---------------------------------------------------------------- a follower faces you as it comes in
// The yaw the game's own facing call gives (0x421FC0: atan2(x, z) of the direction; 0x494050 faces a Gum Head at its
// target the same way): from its spot to you, in the floor plane. 0 = you on its spot (keep its own facing).
static int WaFaceYaw(const float *from, const float *to, float *yaw)
{
    const float dx = to[0] - from[0], dz = to[2] - from[2];
    if (!_finite(dx) || !_finite(dz) || dx * dx + dz * dz < 1.0f) return 0;
    *yaw = atan2f(dx, dz);
    return 1;
}
// the families that turn to you (Enemy Pursuit's: Hummer 03, Gum Head 07 v0 / v1, Sniffer Dog 0A, Twin Victim 08; never a
// Wall Man, a Tremer, a ghost, a boss or an event kind)
static int WaFaceFamily(int type, int variant, int kind)
{
    switch (type) {
    case 0x03: return 1;
    case 0x07: return variant < 2 && kind != 6 && kind != 7;
    case 0x08: return kind != 6;
    case 0x0A: return kind != 6 && kind != 7;
    }
    return 0;
}
#endif
