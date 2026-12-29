// ================================================================ v3.62 AI362: the wander watch, followers face you, per-tick rolls
// Plan: staging/v362_feedback/w7_ai/PLAN.md (the user's v3.61 Improvement 1: "find out why every wondering enemy in the
// game like this gum head tend to run in circles or into walls constantly"). Included at the end of enemies.inc (after
// pursuit_room.inc: its EpBlock, FiHolds and the enemy helpers). The pure rules are wander_sim.h (test/wander_test.c).
// GOG v7 VAs, checked against the stock exe.
//
// 1. The wander watch ([Gameplay] WanderWatch=1, hidden): every normal-play tick (EnmTickC, beside Enemy Pursuit's tick)
//    the Gum Heads' and Twin Victims' wanders are looked at (wander_sim.h: their goal, their distance to it, their path's
//    turn and their contact with the world, in play seconds). An episode (no headway to its goal for 2.5 s: circling it,
//    pressing into the world, or slow; a Twin Victim whose path fails) is logged (LogV, quota'd), and the room visit's
//    counts go into one line at its end. Read only, but for:
// 2. WanderUnstick ([Gameplay] WanderUnstick=1, hidden): a Gum Head in such an episode is sent to its own step 1 (the step
//    its state 9 / 3 goes back to when it reaches its goal or bumps another body: it picks a new goal from its facing, the
//    game's ray test 0x455050 turning it off a wall ahead). Nothing else of its state is written; a Twin Victim is only logged.
// 3. The trace ([Gameplay] WanderTrace=1, hidden): up to 2 watched monsters a room visit, every 0.5 s of play for 15 s
//    while they wander (the log check's ask: state, step, place, goal, heading, contact), LogV, 300 lines a session.
// 4. Followers face you ([Gameplay] FollowFace=1, hidden): a monster follower (Hummer, Gum Head v0 / v1, Sniffer Dog,
//    Twin Victim) that comes through the door after you is turned to face you at once, with the game's own calls
//    (0x421FC0 the yaw, 0x421B30 the turn about (0, 1, 0) 0x6112D0, 0x45DB60 EnemySetModelRotation: as 0x494050 faces a
//    Gum Head at its target). It came in in its own idle or wander state (state 0's choice) facing the way its record
//    had it in the last room: often away from you, so its own senses (cones of 60 to 90 deg) missed you and it wandered.
//    Its senses decide the rest.
// 5. Per-tick rolls ([Window] RateRolls=1, hidden; FrameMode 0): five `fcomp` thresholds of rolls made every tick that
//    the tail missed (wander_sim.h kWaRate), redirected to this dll's floats like the tail's RT_PTR rows (all or none,
//    byte-checked, listed by Poke), written with the tail at every rate switch and set back to stock inside the entity
//    gate's 30 Hz updates (TailWrite).
#include "wander_sim.h"

static int g_waIni = 1, g_waUnstickIni = 1, g_waTraceIni = 1, g_waFaceIni = 1, g_waRateIni = 1;
static int g_waFaceFns;                 // 1 = the three facing calls are stock
static WaRoom g_waRoom;
static float g_waClockSeen = -1.0f;
static int g_waRoomStage = -1, g_waRoomNo = -1;
static int g_waEpAll[WA_KIND_N], g_waUnstuckAll, g_waFacedAll;
static volatile LONG g_waQuotaEp, g_waQuotaRoom, g_waQuotaTrace, g_waQuotaFace;
static unsigned g_waTraceId;            // the monster traced now (0: none)
static float g_waTraceNext, g_waTraceEnd;
static int g_waTraceN;                  // traced this room visit (at most 2)
static const char *const kWaFamName[3] = { "-", "Gum Head", "Twin Victim" };
#define WA_TRACE_EVERY 0.5f
#define WA_TRACE_FOR   15.0f
#define WA_TRACE_ROOM  2

// ---------------------------------------------------------------- 5. the per-tick rolls (TailInstall / TailWrite)
static float g_waSlot[WA_NRATE], g_waSlot30[WA_NRATE], g_waV[WA_NRATE][3];
static int g_waRateOk;
static void AiRateWrite(int ri)  // ri = RateIndex (0 / 1 / 2 = 60 / 120 / 180; -1 = the stock values)
{
    int i;
    if (!g_waRateOk) return;
    for (i = 0; i < WA_NRATE; ++i) g_waSlot[i] = ri < 0 || ri > 2 ? g_waSlot30[i] : g_waV[i][ri];
}
static void AiRateInstall(void)
{
    static const int kN[3] = { 60, 120, 180 };
    int i, k, done = 0, bad = -1;
    if (!g_iniFallback) g_waRateIni = GetPrivateProfileIntA("Window", "RateRolls", 1, g_iniPath) != 0;
    if (!g_waRateIni) {
        Log("frame rate: AI362's %d per-tick rolls stay 30 Hz ones (hidden [Window] RateRolls=0)", WA_NRATE);
        return;
    }
    for (i = 0; i < WA_NRATE; ++i)
        if (memcmp((const void *)(ULONG_PTR)kWaRate[i].va, kWaRate[i].orig, 6) ||
            **(const float *const *)(ULONG_PTR)(kWaRate[i].va + 2) != kWaRate[i].p30) {
            bad = i;
            break;
        }
    if (bad >= 0) {
        Log("frame rate: AI362's per-tick roll %08X (%s) is not stock: none of the %d is converted (they stay 30 Hz ones)",
            kWaRate[bad].va, kWaRate[bad].what, WA_NRATE);
        return;
    }
    for (i = 0; i < WA_NRATE; ++i) {
        const DWORD to = (DWORD)(ULONG_PTR)&g_waSlot[i];
        g_waSlot30[i] = g_waSlot[i] = kWaRate[i].p30;
        for (k = 0; k < 3; ++k) g_waV[i][k] = (float)WaRateP(kWaRate[i].p30, kN[k]);
        if (!Poke(kWaRate[i].va + 2, &to, 4)) break;
        ++done;
    }
    if (done < WA_NRATE) {  // all or none: the written ones back to their stock bytes
        for (i = 0; i < done; ++i) RateWrite(kWaRate[i].va, kWaRate[i].orig, 6);
        Log("frame rate: AI362's per-tick roll %08X could not be written: all %d put back (they stay 30 Hz ones)",
            kWaRate[done].va, WA_NRATE);
        return;
    }
    g_waRateOk = 1;
    Log("frame rate: AI362: %d per-tick rolls follow the rate (Gum Head 0049AAC1, victims' ghosts 004B093F / 004B0A1F, "
        "Wheelchair 004CACF3 / 004CAD3A: 1 - (1 - p)^(30 / N), the tail's rule; 30 Hz inside the entity gate's updates)", WA_NRATE);
}

// ---------------------------------------------------------------- 4. a follower faces you
// enemies.inc EnmFollowArrivals: a follower that came in now (its task made this tick); pp = your position
static void WaFaceYou(unsigned id, const float *pp)
{
    __declspec(align(16)) float dir[4], q[4];
    BYTE *t, *w;
    unsigned mw;
    float yaw;
    int type;
    if (!g_waFaceIni || g_waFaceFns <= 0 || !pp || !EnmFinite3(pp)) return;
    if ((t = ENM_FIND(id)) == NULL || (w = EnmWork(t)) == NULL || !EnmFinite3((const float *)w)) return;
    type = *(const int *)(w + 0x20);
    mw = EnmModeWord(t);
    if (!WaFaceFamily(type, (int)(mw >> 8 & 0xF), (int)(mw & 0xF)) || EnmIsBoss(t, w)) return;
    if (!WaFaceYaw((const float *)w, pp, &yaw)) return;  // (you on its spot: its own facing)
    dir[0] = pp[0] - ((const float *)w)[0], dir[1] = 0.0f, dir[2] = pp[2] - ((const float *)w)[2], dir[3] = 0.0f;
    __try {
        yaw = ((float(__cdecl *)(const float *))0x421FC0)(dir);                              // atan2(x, z)
        ((void(__cdecl *)(float *, const float *, float))0x421B30)(q, (const float *)0x6112D0, yaw);  // about (0, 1, 0)
        ((void(__cdecl *)(BYTE *, float *))0x45DB60)(t, q);                                  // EnemySetModelRotation
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_waFaceFns = -1;
        LogAnomaly("enemies", "a follower's facing call faulted (%08X, type %02X): followers keep their own facing for this "
                   "session", id, type);
        return;
    }
    ++g_waFacedAll;
    SnFaceYaw(w, type, yaw);  // v3.64 SN364: a dog sets its model from its own yaw (sniffer.inc)
    if (LogQuota(&g_waQuotaFace, 200))
        LogV("enemies: follower %08X (type %02X) faces you as it comes in (%.0f deg; you %.0f u away): its own senses take it "
             "from there", id, type, yaw * 57.29578f,
             sqrtf(dir[0] * dir[0] + dir[2] * dir[2]));
}

// ---------------------------------------------------------------- 1..3. the wander watch
static void WaRoomEnd(const char *why)
{
    WaRoom *r = &g_waRoom;
    if (r->watched && g_waRoomStage >= 0 && LogQuota(&g_waQuotaRoom, 600))
        LogV("wander watch: room %d:%d (%s): %d wanderer(s) watched (Gum Head / Twin Victim); episodes: circling %d, into the world "
             "%d, no headway %d, path fails %d (Gum Head %d, Twin Victim %d); %d Gum Head(s) sent on to a new goal (WanderUnstick "
             "%d)%s", g_waRoomStage, g_waRoomNo, why, r->watched, r->ep[WA_ORBIT], r->ep[WA_WALL], r->ep[WA_SLOW], r->ep[WA_PATH],
             r->epFam[WA_FAM_GUMHEAD], r->epFam[WA_FAM_TWIN], r->unstuck, g_waUnstickIni, r->full ? "; the table was full" : "");
    WaRoomReset(r, 0);
    g_waRoomStage = g_waRoomNo = -1;
    g_waTraceId = 0, g_waTraceN = 0;
}
static void WaTrace(const BYTE *t, const WaE *e, const float *goal, const float *pos, int contact, const float *pp)
{
    const float dx = goal ? goal[0] - pos[0] : 0.0f, dz = goal ? goal[1] - pos[1] : 0.0f;
    const float yx = pp[0] - pos[0], yz = pp[2] - pos[1];
    if (!LogQuota(&g_waQuotaTrace, 300)) return;
    LogV("wander trace: %s %08X in room %d:%d +%.1f s: AI state %02X step %d, at %.0f %.0f, goal %.0f %.0f (%.0f u), heading %s%.0f "
         "deg, turned %.0f deg in its window, contact %d, HP %.0f, you %.0f u away", kWaFamName[e->fam], e->id, ENM_STAGE, ENM_ROOM,
         WA_TRACE_FOR - (g_waTraceEnd - g_enmClock), e->st, e->step, pos[0], pos[1], goal ? goal[0] : 0.0f, goal ? goal[1] : 0.0f,
         sqrtf(dx * dx + dz * dz), e->hd > -9.0f ? "" : "(none) ", e->hd > -9.0f ? e->hd * 57.29578f : 0.0f, e->turn * 57.29578f,
         contact, ENM_HPSAFE(t, -1.0f), sqrtf(yx * yx + yz * yz));
}
static void WaOne(BYTE *t, const float *pp)
{
    BYTE *w = EnmWork(t), *blk, *mover;
    unsigned mw, id;
    int type, fam, st, step, moving, contact = 0, kind;
    float reach = 0.0f, goal[2], pos[2];
    const float *g = NULL, *p;
    WaE *e;
    if (!w) return;
    type = *(const int *)(w + 0x20);
    if (type != 0x07 && type != 0x08) return;
    mw = EnmModeWord(t);
    fam = WaFamily(type, (int)(mw >> 8 & 0xF), (int)(mw & 0xF));
    if (fam == WA_FAM_NONE || EnmIsBoss(t, w) || ENM_DEAD(t)) return;
    id = ENM_ID(t);
    if (FiHolds(t, id)) return;  // (Fade In's tar-portal hold: not judged)
    st = *(const WORD *)(t + 0x410), step = *(const WORD *)(t + 0x412);
    blk = EpBlock(w);  // GumHeadWork / TwinWork (0x45B690): +0x00 its goal
    p = fam == WA_FAM_GUMHEAD ? (const float *)(w + 0x10) : (const float *)w;  // the point its wander measures (pos2 / pos)
    if (!EnmFinite3(p)) return;
    pos[0] = p[0], pos[1] = p[2];
    if (blk && EnmFinite3((const float *)blk)) goal[0] = ((const float *)blk)[0], goal[1] = ((const float *)blk)[2], g = goal;
    mover = *(BYTE *const *)(w + 0x38);  // its mover (0x45B7D0): +0x90 the contact flags of its last step (bit 0: the world)
    if ((ULONG_PTR)mover >= 0x10000) contact = *(const int *)(mover + 0x90) & 1;
    moving = WaMoving(fam, st, step, &reach);
    if ((e = WaFind(&g_waRoom, id, fam)) == NULL) return;
    kind = WaStep(e, g_enmClock, st, step, moving && g, reach, g, pos, contact);
    if (g_waTraceIni) {  // the trace: the first two that wander in this room visit
        if (!g_waTraceId && g_waTraceN < WA_TRACE_ROOM && moving && g) {
            g_waTraceId = id, ++g_waTraceN;
            g_waTraceNext = g_enmClock, g_waTraceEnd = g_enmClock + WA_TRACE_FOR;
        }
        if (g_waTraceId == id) {
            if (g_enmClock >= g_waTraceEnd || g_enmClock + WA_TRACE_FOR < g_waTraceEnd) g_waTraceId = 0;  // (over, or the clock went back)
            else if (g_enmClock >= g_waTraceNext) {
                g_waTraceNext = g_enmClock + WA_TRACE_EVERY;
                WaTrace(t, e, g, pos, contact, pp);
            }
        }
    }
    if (kind == WA_OK) return;
    WaCount(&g_waRoom, e, kind);
    ++g_waEpAll[kind];
    {
        const int to = kind != WA_PATH && step == 2 ? WaUnstickStep(fam, st) : -1;
        const int act = g_waUnstickIni && to >= 0;
        const float dx = g ? g[0] - pos[0] : 0.0f, dz = g ? g[1] - pos[1] : 0.0f;
        if (act) {
            *(WORD *)(t + 0x412) = (WORD)to;  // its own step 1 (EnemySetAiStep: task+0x412): a new goal at its next update
            ++e->unstuck, ++g_waRoom.unstuck, ++g_waUnstuckAll;
        }
        if (LogQuota(&g_waQuotaEp, 200))
            LogV("wander watch: %s %08X (%stype %02X v%d) in room %d:%d: %s for %.1f s (AI state %02X step %d; %.0f u from its "
                 "goal; its path turned %.0f deg, the world touched on %d of %d samples): %s", kWaFamName[fam], id,
                 EnmIsCopyId(id) ? "a copy, " : "", type, (int)(mw >> 8 & 0xF), ENM_STAGE, ENM_ROOM, kWaKind[kind],
                 kind == WA_PATH ? WA_PATHT : WA_WINDOW, st, step, kind == WA_PATH ? sqrtf(dx * dx + dz * dz) : e->epDist,
                 kind == WA_PATH ? 0.0f : e->epTurn * 57.29578f, kind == WA_PATH ? 0 : e->epTouch, kind == WA_PATH ? 0 : e->epSamples,
                 act ? "sent on to a new goal (its own step 1)" : to >= 0 ? "left to the game (WanderUnstick 0)" : "logged only");
    }
}
// the tick (EnmTickC, normal play, any Enemies Follow value)
static void WaTick(const float *pp)
{
    const BYTE *t = NULL;
    int guard = 0;
    if (!g_waIni || g_enmFail) {
        if (g_waRoom.watched) WaRoomEnd("the watch is off");
        return;
    }
    if (g_waRoom.serial != g_enmDoorSerial) {  // a new room visit (EnmDoorPass ended the last one)
        if (g_waRoom.watched) WaRoomEnd("a room change");
        WaRoomReset(&g_waRoom, g_enmDoorSerial);
        g_waRoomStage = ENM_STAGE, g_waRoomNo = ENM_ROOM, g_waTraceId = 0, g_waTraceN = 0;
    }
    if (g_enmClock == g_waClockSeen) return;  // (no play time passed: a pause, a menu)
    g_waClockSeen = g_enmClock;
    if (g_waTraceId && (g_enmClock >= g_waTraceEnd || g_enmClock + WA_TRACE_FOR < g_waTraceEnd))
        g_waTraceId = 0;  // (its time is over, or it is gone: killed, or the clock went back)
    while ((t = ENM_NEXT(t)) != NULL && guard++ < WA_N)
        if (!PaIsMe(t)) WaOne((BYTE *)t, pp);  // v3.102.0 PLAYAS
}
// install (EnemiesInstall, after EpInstall): the ini and the facing calls (never patched)
static void WaInstall(void)
{
    static const Site kFns[] = {
        { 0x421FC0, { 0x83, 0xEC, 0x08, 0x8B, 0x44, 0x24, 0x0C, 0x8B, 0x48, 0x08 }, 10 },  // the yaw of a direction
        { 0x421B30, { 0xD9, 0x44, 0x24, 0x0C, 0x83, 0xEC, 0x08, 0xD8, 0x0D }, 9 },        // MathQuatFromAxisAngle
        { 0x45DB60, { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x83, 0xEC, 0x1C }, 9 },        // EnemySetModelRotation
    };
    int i;
    WaRoomReset(&g_waRoom, 0);
    if (!g_iniFallback) {
        g_waIni = GetPrivateProfileIntA("Gameplay", "WanderWatch", 1, g_iniPath) != 0;
        g_waUnstickIni = GetPrivateProfileIntA("Gameplay", "WanderUnstick", 1, g_iniPath) != 0;
        g_waTraceIni = GetPrivateProfileIntA("Gameplay", "WanderTrace", 1, g_iniPath) != 0;
        g_waFaceIni = GetPrivateProfileIntA("Gameplay", "FollowFace", 1, g_iniPath) != 0;
    }
    if (!g_waIni) g_waUnstickIni = g_waTraceIni = 0;  // (both ride on the watch)
    g_waFaceFns = 1;
    for (i = 0; i < (int)(sizeof kFns / sizeof kFns[0]); ++i)
        if (!SiteOk(&kFns[i])) {
            g_waFaceFns = 0;
            Log("enemies: followers facing you NOT in (%08lX is not the stock function: another mod?)", kFns[i].va);
            break;
        }
    Log("enemies: wander watch %s (Gum Heads' and Twin Victims' wanders: no headway to their goal for %.1f s, a failing path "
        "for %.1f s; hidden [Gameplay] WanderWatch), WanderUnstick %d (a Gum Head sent to its own step 1 for a new goal), "
        "WanderTrace %d; followers face you as they come in %s (FollowFace %d)", g_waIni ? "on" : "off", WA_WINDOW, WA_PATHT,
        g_waUnstickIni, g_waTraceIni, g_waFaceIni && g_waFaceFns > 0 ? "on" : "off", g_waFaceIni);
}
