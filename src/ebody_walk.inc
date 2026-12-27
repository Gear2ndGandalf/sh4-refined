// v3.94.0 WALK: Eileen's first-person body in Room 302: standing, the start of the walk, the walk, steps back and aside,
// the held arms. A port of Playable Eileen v1.41's FpWalk / FpStepSet / FpSideStep / FpOutArm (FPBODY_CONTRACT.md 2.3) on
// the numbers of ebody_walk_sim.h. Included after hbody.inc (its player block, call types, g_hy: ebody.inc keeps
// g_hy.still / g_hy.speed as its pose does for Henry).
//   EwReset   every build and end of her body
//   EwTick    once per tick after the counters, before the clips move (0x52E980): f = facing, d = travel of the tick
//   EwOutArm  in the bone build, after the shift to the drawn camera, before Playable Eileen's hand and the head fold
#include "ebody_walk_sim.h"
#define EW_ROW(s) ((BYTE *)(ULONG_PTR)(0x694C08 + (s) * 16))  // the general table: {clip key, speed, blend, class} a state
static struct {
    float w, cadence;       // run weight; clip frames per 30 Hz tick
    int dir;                // EWD_*: where she steps, relative to her facing
    int back;               // backwards without a back clip: the walk's time runs back
    int start;              // the start clip plays, driven by the ground
    float startTravel;      // ... the ground since its start
    float sidePh;           // her wide side step: the frame inside its half
    int sideDir;            // ... EWD_LEFT / EWD_RIGHT while it plays, else 0
    float armW;             // the share of the held arms
    int armBoth;            // both (healthy) or the right one (injured: the left one is in the sling)
    int stall;              // ticks with the input held and no travel (for the log)
} g_ew;
static const BYTE *g_ewSideSaid = (const BYTE *)1;  // the side-step clip last logged
static volatile LONG g_ewLogSide, g_ewLogStall;
static void EwReset(void) { memset(&g_ew, 0, sizeof g_ew); }

// [p, p + n) can be read (written): asked of Windows, never tried, as Playable Eileen does: a clip or node that is being
// changed makes her stand or walk plainly for a tick instead of ending her body
static int EwMem(const void *p, size_t n, int write)
{
    ULONG_PTR a = (ULONG_PTR)p;
    const ULONG_PTR end = a + n;
    const DWORD rw = PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    const DWORD ok = write ? rw : rw | PAGE_READONLY | PAGE_EXECUTE_READ;
    if (!p || end < a) return 0;
    while (a < end) {
        MEMORY_BASIC_INFORMATION mi;
        ULONG_PTR next;
        if (!VirtualQuery((const void *)a, &mi, sizeof mi) || mi.State != MEM_COMMIT || (mi.Protect & PAGE_GUARD) || !(mi.Protect & ok)) return 0;
        next = (ULONG_PTR)mi.BaseAddress + mi.RegionSize;
        if (next <= a) return 0;
        a = next;
    }
    return 1;
}
static int EwCtrls(HyCtrls *c)  // the walk / run node of the state that plays (HyBlendCtrls with every pointer checked)
{
    BYTE *set = *(BYTE **)(HY_P + 0x3C0), *node;
    const int idx = *(const int *)(HY_P + 0x3C4);
    if (!set || idx < 0 || idx >= 20 || !EwMem(set, 0x94 + 20 * 4, 0)) return 0;
    node = *(BYTE **)(set + 0x94 + idx * 4);
    if (!node || !EwMem(node, 0x84, 0) || !(*(const DWORD *)(node + 0x68) & 0x20)) return 0;
    c->a = *(BYTE **)(node + 0x48 + 4), c->b = *(BYTE **)(node + 0x48 + 8);
    return c->a && c->b && EwMem(c->a, 0x3C, 0) && EwMem(c->b, 0x3C, 0);
}
static const short *EwHead(const BYTE *ctrl)  // the head of a controller's clip ([2] frames, [3] 1 = a loop), NULL = none
{
    const BYTE *clip = *(const BYTE *const *)ctrl;
    return clip && EwMem(clip, 8, 0) ? (const short *)clip : NULL;
}
static const BYTE *EwClip(int slot) { return (const BYTE *)HyResolve(HY_KEY_BANK | ((unsigned)slot << 16)); }
static int EwIsLoop(const BYTE *c) { return *(const DWORD *)c == 0xFF010001u && (*(const WORD *)(c + 6) & 1); }

// ---------------------------------------------------------------- steps back and aside
static const BYTE *EwSideClip(void)  // her own wide side step, NULL = this bank has none, or the row is Off
{
    const int on = EyVal(EYK_SIDESTEP) != 0.0f;
    const BYTE *c = NULL;
    if (on && g_eb.slots > EW_SIDE_SLOT) {
        c = EwClip(EW_SIDE_SLOT);
        if (c && (!EwMem(c, 8, 0) || !EwIsLoop(c) || *(const short *)(c + 4) != 2 * EW_SIDE_N + 1)) c = NULL;
    }
    if (c != g_ewSideSaid) {
        g_ewSideSaid = c;
        if (LogQuota(&g_ewLogSide, 20))
            Log("eileen's body: steps to the side: %s", c ? "her own wide step (slot 223)" : on ? "the stance's (no 49-frame loop in slot 223 of this bank)"
                                                                                               : "the stance's (the row is Off)");
    }
    return c;
}
static int EwSideStep(int dir, float speed, int st)
{
    const BYTE *clip = dir == EWD_LEFT || dir == EWD_RIGHT ? EwSideClip() : NULL;
    const int state = dir == EWD_LEFT ? 6 : 13;
    BYTE *anim;
    int ours;
    float c;
    if (!clip) return 0;
    anim = *(BYTE **)(HY_P + 0x1B8);
    ours = st == state && anim && EwMem(anim, 0x3C, 0) && *(const BYTE *const *)anim == clip;
    if (st == state && !ours) return 0;  // the state plays the stance's clip (the row changed in mid-step): until it ends
    if (!ours) {
        const float ph = g_ew.sideDir && g_ew.sideDir != dir && (st == 6 || st == 13) ? EwSideTurn(g_ew.sidePh) : EW_SIDE_ENTRY;
        DWORD *row = (DWORD *)EW_ROW(state), save;
        if (!EwMem(row, 4, 1)) return 0;
        save = row[0];
        row[0] = HY_KEY_BANK | ((DWORD)EW_SIDE_SLOT << 16);  // the state's clip is slot 223 for this one call
        ((HyFnIPI)0x52E740)(HY_P, state);
        row[0] = save;
        anim = *(BYTE **)(HY_P + 0x1B8);
        if (*(const int *)(HY_P + 0x3B8) != state || !anim || !EwMem(anim, 0x3C, 1) || *(const BYTE *const *)anim != clip) {
            g_ew.sideDir = 0;
            return 0;  // not taken: the stance's steps
        }
        HyBlend(0.25f);
        g_ew.sidePh = ph;
        g_ew.sideDir = dir;
    } else if (!EwMem(anim, 0x3C, 1)) {
        return 0;
    }
    c = EwCadence(EyVal(EYK_PLAYBACK), speed, EW_SIDE_STRIDE);
    g_ew.sidePh = EwSideNext(g_ew.sidePh, c * g_eb.k30);
    *(int *)(anim + 0x34) = EwSideTime(dir, g_ew.sidePh);  // we set the clip's time and the game adds nearly nothing, so it
    *(float *)(HY_P + 0x3D0) = 0.001f;                     // never leaves its half
    g_ew.cadence = c;
    g_ew.start = 0;
    return 1;
}
static int EwStanceSteps(void)  // healthy: the slots 3 / 6 / 26 hold her strafe loops (an injured bank has one-shots there)
{
    static const int kSlot[3] = { 3, 6, 26 };
    int i;
    if (g_eb.injured || g_eb.slots < 191) return 0;
    for (i = 0; i < 3; ++i) {
        const BYTE *c = EwClip(kSlot[i]);
        if (!c || !EwIsLoop(c)) return 0;
    }
    return 1;
}
static int EwLegLayers(void)  // injured: the leg layers 21 .. 23 are loops
{
    int s;
    for (s = 21; s <= 23; ++s) {
        const BYTE *c = EwClip(s);
        if (!c || !EwMem(c, 8, 0) || !EwIsLoop(c)) return 0;
    }
    return 1;
}
static int EwStep(int dir, float speed, int st)  // 1 = she steps back or aside; 0 = this bank has no clip for it: the walk
{
    const int k = dir == EWD_BACK ? 0 : (dir == EWD_LEFT ? 1 : 2);
    int state = 0, layers;
    float tab, c;
    if (EwSideStep(dir, speed, st)) return 1;
    g_ew.sideDir = 0;
    layers = !EwStanceSteps();
    if (!layers) {
        state = kEwStepState[k];
        if (st != state) ((HyFnIPI)0x52E740)(HY_P, state), HyBlend(0.25f);
    } else if (g_eb.injured && EwLegLayers()) {
        if (st != 0 || *(const int *)(HY_P + 0x3BC) != kEwStepVar[k]) ((HyFnIPII)0x52E770)(HY_P, 0, kEwStepVar[k]), HyBlend(0.25f);
    } else {
        return 0;
    }
    tab = *(const float *)(EW_ROW(state) + 4);
    c = EwCadence(EyVal(EYK_PLAYBACK), speed, kEwStepStride[layers][k]);
    *(float *)(HY_P + 0x3D0) = c / (tab > 0.0f ? tab : 1.0f);  // read and cleared once by 0x52E980
    g_ew.cadence = c;
    g_ew.start = 0;
    return 1;
}

// ---------------------------------------------------------------- the tick
static void EwStand(int st, int sv)
{
    g_ew.start = g_ew.back = g_ew.sideDir = 0;
    g_ew.dir = EWD_FWD;  // a new walk picks its direction afresh
    g_ew.cadence = 0.0f;
    if (st != 0) {
        ((HyFnIPI)0x52E740)(HY_P, 0);
        if (st == 3 || st == 6 || st == 13) HyBlend(0.25f);  // (the game's own stop from those takes 0.66 s)
    } else if (sv != 0) {
        ((HyFnIPII)0x52E770)(HY_P, 0, 0), HyBlend(0.25f);    // the injured leg layers off
    }
}
static void EwTick(float fx, float fz, float dx, float dz, float d)
{
    const int st = *(const int *)(HY_P + 0x3B8), sv = *(const int *)(HY_P + 0x3BC);
    const float rk = g_eb.k30, play = EyVal(EYK_PLAYBACK), perTick = g_eb.dt * 30.0f;  // a full stick is 1 at 30 fps
    // where she steps comes from the input: sliding along a wall she would otherwise seem to step back. The travel decides
    // only on a tick without input.
    const float inF = g_eb.inOk ? g_eb.inF : 0.0f, inS = g_eb.inOk ? g_eb.inS : 0.0f, inM = sqrtf(inF * inF + inS * inS);
    const int held = inM > EW_INPUT_MIN * perTick, moving = g_hy.still < 3 || held;
    // the arms come out over a step back or aside that plays already (dir is still the last tick's)
    const int strafeSt = st == 3 || st == 6 || st == 13, layerSt = st == 0 && sv >= 8 && sv <= 10;
    const int armOut = moving && g_ew.dir != EWD_FWD && (strafeSt || layerSt);
    float sp30, speed, w, fwd, tab1, tab2, c;
    int back;
    HyCtrls k;
    const short *ha;
    if (held && inM > 0.3f * perTick && d < 0.3f) {
        if (++g_ew.stall == 12 && LogQuota(&g_ewLogStall, 20))
            Log("eileen's body: the input is held (ahead %.2f, right %.2f) and she has not moved for 12 ticks: state %d variant %d, "
                "P+0x214 %d, P+0x220 %lu, at (%.0f, %.0f)", inF, inS, st, sv, *(const int *)(HY_P + 0x214), *(const DWORD *)(HY_P + 0x220),
                *(const float *)(HY_P + 0x40), *(const float *)(HY_P + 0x48));
    } else {
        g_ew.stall = 0;
    }
    if (armOut) g_ew.armBoth = strafeSt && !g_eb.injured;
    g_ew.armW = EwArmEase(g_ew.armW, armOut, g_eb.dt);
    if (!moving) {
        EwStand(st, sv);
        return;
    }
    ++g_hyV.walkTicks;
    sp30 = g_hy.speed / rk;  // the strides are per 30 Hz tick
    speed = sp30 > 1.0f ? sp30 : 1.0f;
    w = EwMixFor(g_eb.injured, speed);
    fwd = dx * fx + dz * fz;
    back = held ? inF < -0.3f * inM : (d > 0.5f ? fwd < -0.3f * d : g_ew.back);
    g_ew.w = w;
    g_ew.back = back;
    g_ew.dir = held ? EwDirOf(inF, inS, 1.0f, g_ew.dir) : EwDirOf(fwd, dx * fz - dz * fx, d, g_ew.dir);  // her right is (fz, -fx)
    if (g_ew.dir != EWD_FWD && EwStep(g_ew.dir, speed, st)) return;
    g_ew.sideDir = 0;
    tab1 = *(const float *)(EW_ROW(1) + 4), tab2 = *(const float *)(EW_ROW(2) + 4);
    if (st != 1 && st != 2) {
        // from standing, ahead: the start clip when it is a one-shot (an injured bank has the walk itself there)
        const short *c2 = (const short *)HyResolve(*(const DWORD *)EW_ROW(2));
        if (c2 && EwMem(c2, 8, 0) && c2[2] > 0 && c2[3] == 0 && !back && fwd > 0.5f * d && st == 0 && sv == 0) {
            ((HyFnIPIIF)0x52E7A0)(HY_P, 2, 5, w);  // (its own blend from the table, 0.1 s)
            g_ew.start = 1;
            g_ew.startTravel = 0.0f;
        } else {
            ((HyFnIPIIF)0x52E7A0)(HY_P, 1, 4, w);  // from a state <= 2 it cuts: crossfade ourselves
            HyBlend(st == 0 && sv == 0 ? 0.15f : 0.25f);
            g_ew.start = 0;
        }
    } else if (st == 2 && (!g_ew.start || back)) {
        ((HyFnIPIIF)0x52E7A0)(HY_P, 1, 4, w);
        g_ew.start = 0;
    }
    if (*(const int *)(HY_P + 0x3B8) == 2 && g_ew.start && EwCtrls(&k) && (ha = EwHead(k.a)) != NULL && ha[2] > 0) {
        float len, cur, adv;
        ((HyFnIPIIF)0x52E7A0)(HY_P, 2, 5, w);  // the same state and variant: only the weight
        len = (float)ha[2], cur = (float)*(const int *)(k.a + 0x34) / 256.0f;
        g_ew.startTravel += d;
        adv = EwStartStep(g_ew.startTravel / EwStride(g_eb.injured, 0.0f), len, cur, rk);
        g_ew.cadence = adv;
        if (cur + adv >= len - 0.001f) {  // its end is frame 0 of the walk: the walk goes on where it stopped
            const float over = cur + adv - len;
            ((HyFnIPIIF)0x52E7A0)(HY_P, 1, 4, w);  // (from state 2 a cut, as meant)
            g_ew.start = 0;
            if (EwCtrls(&k) && (ha = EwHead(k.a)) != NULL && ha[2] > 0) *(int *)(k.a + 0x34) = (int)(over * 256.0f) % (ha[2] << 8);
            *(float *)(HY_P + 0x3D0) = 0.001f;
        } else {
            *(float *)(HY_P + 0x3D0) = adv / rk / (tab2 > 0.0f ? tab2 : EW_WALK_TABLE);
        }
        return;
    }
    if (*(const int *)(HY_P + 0x3B8) != 1) return;
    ((HyFnIPIIF)0x52E7A0)(HY_P, 1, 4, w);  // only the weight: it follows the speed
    c = EwCadence(play, speed, EwStride(g_eb.injured, w));
    g_ew.cadence = c;
    if (back && EwCtrls(&k) && (ha = EwHead(k.a)) != NULL && ha[2] > 0 && ha[3] != 0) {
        *(int *)(k.a + 0x34) = EwBackTime(*(const int *)(k.a + 0x34), c * rk, ha[2]);  // (the run clip follows its phase)
        *(float *)(HY_P + 0x3D0) = 0.001f;
    } else {
        *(float *)(HY_P + 0x3D0) = c / (tab1 > 0.0f ? tab1 : EW_WALK_TABLE);
    }
}

// the held arms on the matrices of this draw (n bones)
static void EwOutArm(const BYTE *mdl, float *mats, unsigned n)
{
    const float w = g_ew.armW;
    const float *bind;
    if (!(w > 0.001f) || n <= 21) return;
    bind = (const float *)(mdl + *(const DWORD *)(mdl + 8));
    EwHoldArm(bind, mats, 0, w);
    if (g_ew.armBoth) EwHoldArm(bind, mats, 1, w);
}
