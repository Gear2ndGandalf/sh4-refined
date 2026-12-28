// ================================================================ v3.66 CO366: the player <-> companion collision at 60+ fps
// Design: staging\v365_next\collision\DESIGN.md r1 (the user: "When playing at 60fps or above, the player is clipping
// through Eileen and she cannot be pushed anymore"). Refined builds cause A and group C; cause B (Playable Eileen's
// player body is category 4) is the Playable Eileen session's. Included in sh4windowmod.c before CompanionInstall (after
// g_cs, g_gateSavedRate, TaskRun's gate, the GateDec hooks). The pure rules: collision_sim.h (test\collision_sim_test.c).
//
// Group A ([Window] CompanionShoveRate, hidden, 1 = on; all or none with rollback, 6 sites):
//   0x448221 `fcomp [5B7EE0]` (15.0, the player's move in ONE tick that makes state 8 a shove) reads g_coShoveThr instead
//   = 15 x 30 / R, R = the player's logic rate in force (set in ApplyRate: every switch; the 30 Hz gated update keeps it,
//   because the player still moves at R between her ticks). The shared 15.0 itself is never changed (40 users).
//   0x4482E4 / 0x448378 / 0x4483ED / 0x4484C8 (Eileen's knock-down ramps) and 0x4ECB42 (Cynthia's back-off ramp):
//   `fadd [esi+194h]` -> `call hkShoveRamp; nop`: prev_speed + speed_delta x g_cs. The table rows 0x44839F / 0x4484EF
//   (the delta's own decrement x 30 / N) stay as they are: with the add scaled both are exact per 1/30 s.
//   At 30 g_cs = 1 and the threshold is 15.0: the stock result bit for bit. Inside a 30 Hz gated update (CompanionGate=1
//   above 30) g_cs = 1 too (her ramps add the stock 30 Hz step), but the threshold stays 15 x 30 / R (Gate30 does not
//   call ApplyRate: the player's move it measures is still one tick at R; DESIGN 157-159).
// Group C ([Window] CompanionPushCarry, hidden, 1 = on; all or none with rollback, 2 sites; acts only with
//   CompanionGate=1 above 30 fps): 0x4499F4 (Eileen's push-apart) / 0x4ECFE6 (Cynthia's) `call 5307B0` -> call
//   hkPushCarry. Inside her 30 Hz gated update the push is kept (clamped to 25) and fed at each frame end as one share of
//   round(R / 30) through 0x5307B0 itself; anywhere else hkPushCarry calls 0x5307B0 with the same argument (stock).
//   Dropped: her next 30 Hz tick without a push (no contact, as at 30), a room change, a rate switch, not gameplay;
//   v3.66 FIX1 CO366-001: also at the first frame end where her task is no longer the running companion (freed, the
//   pointer cleared or naming another task, parked: group / skip bit), a movie, a save load / Quick Load, a stage /
//   room change pending or the player dead (CoLife); audit R11: a door in use (gGame.exit), a screen fade, a script
//   holding the player. A push is carried only from the companion those pointers name.
// Log: one install line per group; verbose (LogV, quota'd) one line per room with contact: contact frames, shoves,
//   gentle steps (Cynthia: back-offs), carry shares fed / dropped, the nearest centre distance during contact.
#include "collision_sim.h"

static int g_coShoveIni = 1, g_coCarryIni = 1;  // the hidden keys (read directly, never written)
static int g_coShoveIn, g_coCarryIn;            // the groups are in
static float g_coShoveThr = CO_THR30;           // 0x448221's operand: the shove threshold for the rate in force
static CoCarry g_coCarry;
static int g_coInGate, g_coGateRate, g_coPushed;  // inside a companion's 30 Hz gated update, its rate, a push taken there
static const void *g_coTask;                    // that update's task
static const DWORD g_coPushFn = CO_PUSH_FN;
typedef struct {
    unsigned room;
    int contact, shoves, gentle, backoffs, taken, fed, dropped, both;
    float dmin;
    int wasShove, wasGentle, wasBack;
} CoRoomStats;
static CoRoomStats g_coSt;
static volatile LONG g_coQuotaRoom, g_coQuotaBoth;

static unsigned CoRoomKey(void)
{
    return *(volatile DWORD *)0xFD5A90 << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF);  // stage << 16 | room
}
static int CoGameplay(void)  // the game's gameplay phase (mode 6, phase 0): no menu, cut-scene or front end
{
    return *(volatile int *)0x1236D4C == 6 && *(volatile int *)0xFD5C20 == 0;
}
// v3.66 FIX1 CO366-001: a carry may be taken / fed this frame (CoCarryLife: gameplay, no movie, no save load or Quick
// Load running, no stage / room change pending, the player alive)
static int CoLife(void)
{
    return CoCarryLife(CoGameplay(), *(volatile int *)0xECB1B4, *(volatile int *)0xFD5A74,
                       *(volatile int *)0xFD5AA0 || *(volatile int *)0xFD5AA4, *(volatile int *)0x10A0F28,
                       *(void *volatile *)0xFD5C3C != NULL, *(volatile int *)0x137F98C || *(volatile int *)0x137F990,
                       *(volatile int *)0x10A1E98);  // audit R11: a door start, a fade, a script holding the player
}
// the task companion pointer w (CO_EILEEN [0xFCE6B4] / CO_CYNTHIA [0xFD5A50]) names while it is a used pool slot running
// one of her updates, else NULL
static BYTE *CoCompanionAt(int w)
{
    BYTE *task;
    if (w != CO_EILEEN && w != CO_CYNTHIA) return NULL;
    task = *(BYTE *const volatile *)(ULONG_PTR)kCoTaskAt[w];
    if (!task || !TaskSlotOk(task)) return NULL;
    return CoIsCompanionFn(w, *(const volatile DWORD *)(task + CO_TASK_FN)) ? task : NULL;
}
// v3.100.1 SPIRIT: which companion a task is now (CO_EILEEN / CO_CYNTHIA), -1 = none. Never compare a task with the bare
// pointer: [0xFD5A50] outlives its task. The figure that waits in the subway (CynthiaScriptedTask 0x4ED4F0) writes herself
// there, and her destroy function 0x4ED4C0 leaves the pointer as it is; only the start of stage 2 (0x4FA790), a new join or
// a kill clears it. Until then it names a freed slot, and the next task in that slot (a Sniffer Dog in 6:1) was "Cynthia".
static int CoWhich(const void *task)
{
    if (!task) return -1;
    return task == CoCompanionAt(CO_EILEEN) ? CO_EILEEN : task == CoCompanionAt(CO_CYNTHIA) ? CO_CYNTHIA : -1;
}
// v3.66 FIX1 CO366-001: the carry's companion now: the task companion pointer who names, while it is a pool slot running
// one of her updates and the task loop does not skip it (flags bit 0); its group in *group (-1 when none)
static const void *CoCarryActive(int who, int *group)
{
    const BYTE *const task = who == CO_EILEEN || who == CO_CYNTHIA ? *(BYTE *const volatile *)(ULONG_PTR)kCoTaskAt[who] : NULL;
    return CoTaskActive(task, task && TaskSlotOk(task), who, group);
}

// ---------------------------------------------------------------- group A
// ApplyRate (every rate switch; Gate30 does not call it): the threshold for the rate the player now moves at
static void CoShoveRate(int rate)
{
    g_coShoveThr = CoShoveThr(rate);
}
static __declspec(naked) void hkShoveRamp(void)  // 4482E4 / 448378 / 4483ED / 4484C8 / 4ECB42: was `fadd dword ptr [esi+194h]`
{
    CO_RAMP_CAVE(g_cs)
}

// ---------------------------------------------------------------- group C
typedef void (__cdecl *CoPushFn)(float *move);
static void __cdecl CoPushCarryC(float *v)
{
    if (g_coInGate && g_coCarryIn) {
        // v3.66 FIX1 CO366-001: only the running companion's own push, in a frame a carry may live in, is carried (who
        // and group as CoFrameEnd checks them); anything else is the stock call (30 / N of it reaches the player)
        int who, group = -1;
        const void *active = NULL;
        for (who = CO_EILEEN; who <= CO_CYNTHIA && (active = CoCarryActive(who, &group)) != g_coTask; ++who) {}
        if (active != g_coTask || !CoLife()) who = -1;
        if (g_coCarry.left > 0 && g_coCarry.left == g_coCarry.n && g_coCarry.task != g_coTask) {  // another's, taken this tick
            ++g_coSt.both;
            if (LogQuota(&g_coQuotaBoth, 3))
                LogAnomaly("companions", "CO366: two companions pushed the player in one 30 Hz tick: the last one is carried");
        }
        if (CoCarryTake(&g_coCarry, v, g_coGateRate, CoRoomKey(), g_coTask, who, group)) {
            g_coPushed = 1;
            ++g_coSt.taken;
            return;
        }
    }
    ((CoPushFn)g_coPushFn)(v);
}
static __declspec(naked) void hkPushCarry(void)  // 4499F4 / 4ECFE6: was `call 5307B0` (cdecl, the caller pops its argument)
{
    __asm {
        push ecx
        push edx
        push dword ptr [esp + 0Ch]
        call CoPushCarryC
        add esp, 4
        pop edx
        pop ecx
        ret
    }
}
// TaskRun, around a companion's gated (30 Hz) update; rate = the rate in force outside the gate
static void CoGateEnter(const void *task, int rate)
{
    g_coInGate = 1;
    g_coGateRate = rate;
    g_coTask = task;
    g_coPushed = 0;
}
static void CoGateExit(const void *task)
{
    if (CoCarryGateExit(&g_coCarry, task, g_coPushed)) ++g_coSt.dropped;
    g_coInGate = 0;
    g_coTask = NULL;
}

// ---------------------------------------------------------------- the frame end (FrameEndC, after GateAdvance)
static BYTE *CoCompanion(int *cynthia)  // her task while it runs one of the companion updates, else NULL
{
    int w;
    for (w = CO_EILEEN; w <= CO_CYNTHIA; ++w) {
        BYTE *const task = CoCompanionAt(w);
        if (task) {
            *cynthia = w;
            return task;
        }
    }
    return NULL;
}
static void CoRoomLine(void)
{
    const CoRoomStats *s = &g_coSt;
    if (s->contact && LogQuota(&g_coQuotaRoom, 300))
        LogV("companions: CO366 room %d:%d: contact %d frame(s), shoves %d, gentle steps %d, back-offs %d; push carry %d "
             "taken, %d share(s) fed, %d dropped; nearest %.0f u between centres (shove threshold %.2f)",
             (int)(s->room >> 16), (int)(s->room & 0xFFFF), s->contact, s->shoves, s->gentle, s->backoffs, s->taken, s->fed,
             s->dropped, s->dmin, g_coShoveThr);
}
static void CoSample(void)  // verbose counts: read only, at most one companion
{
    int cyn = 0, contact = 0, shove, gentle, back;
    unsigned short state = 0, step = 0;
    float d = -1.0f;
    BYTE *const task = CoCompanion(&cyn);
    if (!task) return;
    __try {
        const BYTE *const work = *(const BYTE *const *)(task + 0x408);
        const float *pos, *hp;
        if ((ULONG_PTR)work < 0x10000) return;
        contact = *(const int *)(work + 0xB4);         // 4 = the player (category 1 shape)
        pos = *(const float *const *)(work + 0x20);    // her position
        hp = (const float *)(work + 0x60);             // henry_pos, as her push-apart reads it
        state = *(const unsigned short *)(task + 0x410);
        step = *(const unsigned short *)(task + 0x412);
        if (contact == 4 && (ULONG_PTR)pos >= 0x10000 && _finite(pos[0]) && _finite(pos[2]) && _finite(hp[0]) && _finite(hp[2]))
            d = sqrtf((pos[0] - hp[0]) * (pos[0] - hp[0]) + (pos[2] - hp[2]) * (pos[2] - hp[2]));
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return;
    }
    shove = !cyn && state == 8 && (step == 3 || step == 4 || step == 7 || step == 8);
    gentle = !cyn && state == 8 && (step == 1 || step == 2 || step == 5 || step == 6);
    back = cyn && state == 5;
    if (contact == 4) {
        ++g_coSt.contact;
        if (d >= 0.0f && (g_coSt.dmin < 0.0f || d < g_coSt.dmin)) g_coSt.dmin = d;
    }
    if (shove && !g_coSt.wasShove) ++g_coSt.shoves;
    if (gentle && !g_coSt.wasGentle) ++g_coSt.gentle;
    if (back && !g_coSt.wasBack) ++g_coSt.backoffs;
    g_coSt.wasShove = shove, g_coSt.wasGentle = gentle, g_coSt.wasBack = back;
}
static void CoFrameEnd(void)
{
    const int gameplay = CoGameplay();
    const unsigned room = CoRoomKey();
    __declspec(align(16)) float share[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    int r;
    if (!g_coShoveIn && !g_coCarryIn) return;
    if (room != g_coSt.room) {
        CoRoomLine();
        memset(&g_coSt, 0, sizeof g_coSt);
        g_coSt.room = room;
        g_coSt.dmin = -1.0f;
    }
    if (g_coCarry.left > 0) {  // v3.66 FIX1 CO366-001: her task still the running companion, the frame one a carry lives in
        int group;
        const void *const active = CoCarryActive(g_coCarry.who, &group);
        r = CoCarryNext(&g_coCarry, share, *(volatile int *)0x5D5248, room, g_coCarryIn && CoLife(), active, group);
    } else {
        r = 0;
    }
    if (r > 0) {
        ((CoPushFn)g_coPushFn)(share);
        ++g_coSt.fed;
    } else if (r < 0) {
        ++g_coSt.dropped;
    }
    if (gameplay && g_logLevel >= 2) CoSample();
}

// ---------------------------------------------------------------- install (CompanionInstall, DllMain)
typedef struct { DWORD va; int len; BYTE b[8]; } CoPatch;
static int CoApplySet(const CoSite *site, const CoPatch *p, int n, const char *what)
{
    int i, j;
    for (i = 0; i < n; ++i)
        if (memcmp((const void *)(ULONG_PTR)site[i].va, site[i].stock, site[i].len)) {
            const BYTE *q = (const BYTE *)(ULONG_PTR)site[i].va;
            Log("companions: CO366 %s: %08lX (%s) is not stock (%02X %02X %02X %02X ...; another mod?): none of its %d sites", what,
                site[i].va, site[i].what, q[0], q[1], q[2], q[3], n);
            return 0;
        }
    for (i = 0; i < n; ++i)
        if (!Poke(p[i].va, p[i].b, p[i].len) || memcmp((const void *)(ULONG_PTR)p[i].va, p[i].b, p[i].len)) {
            for (j = i; j >= 0; --j) Poke(site[j].va, site[j].stock, site[j].len);
            LogAnomaly("companions", "CO366 %s: %08lX could not be written: the set is rolled back", what, p[i].va);
            return 0;
        }
    return 1;
}
static void CoBranch(CoPatch *p, DWORD va, const void *to, int len)  // call rel32, nops to len
{
    const DWORD rel = (DWORD)(ULONG_PTR)to - (va + 5);
    p->va = va, p->len = len;
    memset(p->b, 0x90, sizeof p->b);
    p->b[0] = 0xE8;
    memcpy(p->b + 1, &rel, 4);
}
static void CoInstall(void)
{
    CoPatch a[CO_NSITE_A], c[CO_NSITE_C];
    int i;
    if (!g_iniFallback) {
        g_coShoveIni = GetPrivateProfileIntA("Window", "CompanionShoveRate", 1, g_iniPath) != 0;
        g_coCarryIni = GetPrivateProfileIntA("Window", "CompanionPushCarry", 1, g_iniPath) != 0;
    }
    if (!g_coShoveIni) {
        Log("companions: CO366 shove rate: off (hidden [Window] CompanionShoveRate=0): Eileen's shove keeps the 30 Hz threshold "
            "(15 u a tick) and her / Cynthia's speed ramps their 30 Hz step");
    } else {
        const DWORD thr = (DWORD)(ULONG_PTR)&g_coShoveThr;
        a[0].va = kCoSiteA[0].va, a[0].len = kCoSiteA[0].len;  // fcomp: the opcode bytes kept, the operand -> g_coShoveThr
        memcpy(a[0].b, kCoSiteA[0].stock, kCoSiteA[0].len);
        memcpy(a[0].b + 2, &thr, 4);
        for (i = 1; i < CO_NSITE_A; ++i) CoBranch(&a[i], kCoSiteA[i].va, hkShoveRamp, kCoSiteA[i].len);
        g_coShoveIn = CoApplySet(kCoSiteA, a, CO_NSITE_A, "shove rate");
        if (g_coShoveIn)
            Log("companions: CO366 shove rate: 6/6 sites: Eileen's shove threshold (00448221: 15 x 30 / N u a tick), her knock-down "
                "ramps (004482E4 / 00448378 / 004483ED / 004484C8) and Cynthia's back-off ramp (004ECB42) x 30 / N; the stock "
                "values at 30 and in 30 Hz gated updates (hidden [Window] CompanionShoveRate)");
    }
    if (!g_coCarryIni) {
        Log("companions: CO366 push carry: off (hidden [Window] CompanionPushCarry=0): with CompanionGate=1 the player's clamp "
            "keeps 30 / N of a companion's push");
    } else {
        for (i = 0; i < CO_NSITE_C; ++i) CoBranch(&c[i], kCoSiteC[i].va, hkPushCarry, kCoSiteC[i].len);
        g_coCarryIn = CoApplySet(kCoSiteC, c, CO_NSITE_C, "push carry");
        if (g_coCarryIn)
            Log("companions: CO366 push carry: 2/2 sites (Eileen 004499F4, Cynthia 004ECFE6): %s (hidden [Window] CompanionPushCarry)",
                g_compGateIni && g_gateHooks ? "a companion's 30 Hz push is fed over the player's ticks until her next one (CompanionGate=1)"
                                             : "idle (CompanionGate=0: her push runs every tick, the stock call)");
    }
}
