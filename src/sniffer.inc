// ================================================================ v3.64 SN364: the Sniffer Dog at the high rates
// Plan: staging/v364_feedback/w6_sniffer/PLAN.md (the user's v3.63.3 issue 3: "At 10:26 PM CST there is a sniffer stuck
// spinning", room 2:4 at 180 fps). Included at the end of enemies.inc (after wander.inc: EpBlock, FiHolds and the enemy
// helpers). The pure rules and the cause are in sniffer_sim.h (test/sniffer_test.c). GOG v7 VAs, checked against the stock exe.
//
// 1. DogRate ([Window] DogRate=1, hidden; FrameMode 0): the dog's blocked test, its turn step and its circling offset's
//    step follow the rate (x 30 / N at 60 / 120 / 180) the way the tail's RT_PTR rows do: two `fld` and one `fcomp qword`
//    repointed to this dll's slots, the three calls of its turn 0x48D560 through hkSnTurn (the pushed step x 30 / N). All
//    or none, byte-checked, listed by Poke; the slots are set with the tail at every rate switch and set back to the
//    stock values inside the entity gate's 30 Hz updates (TailWrite / TailApply -> SnRateWrite).
// 2. The dog watch ([Gameplay] DogWatch=1, hidden; log only): a Sniffer Dog that turns 540 deg or more within 2.5 s of
//    play while it moves less than 300 u is logged (LogV, quota'd), the room visit's counts in one line at its end.
// 3. Followers face you, the dog's own yaw ([Gameplay] FollowFaceDog=1, hidden): AI362's facing call sets the model's
//    rotation, but a dog sets its model from its own yaw (SnifferDog +0x44) every update (0x48CCE0), so a dog follower
//    turned back at once; its yaw and its look-about heading (+0x2C) are set to you too.
#include "sniffer_sim.h"

static int g_snRateIni = 1, g_snWatchIni = 1, g_snFaceIni = 1;
static int g_snRateOk;
static double g_snSlotD;                  // the blocked test's limit (0x48DA6D reads it as a qword)
static float g_snSlotF[SN_NRATE];         // the circling steps (0x48D3FA, 0x48D40A)
static float g_snTurnK = 1.0f;            // the turn step's scale (hkSnTurn)
static const DWORD g_snTurnFn = SN_TURN_FN;
static SnRoom g_snRoom;
static float g_snClockSeen = -1.0f;
static int g_snRoomStage = -1, g_snRoomNo = -1, g_snSpinAll, g_snFacedAll;
static volatile LONG g_snQuotaEp, g_snQuotaRoom;

// ---------------------------------------------------------------- 1. the rate (TailInstall / TailWrite / TailApply)
// SnifferDogTurnToHome(task in eax, float step): the step pushed by its caller x g_snTurnK, then the stock function
static __declspec(naked) void hkSnTurn(void)
{
    __asm {
        fld dword ptr [esp + 4]
        fmul dword ptr [g_snTurnK]
        fstp dword ptr [esp + 4]
        jmp dword ptr [g_snTurnFn]
    }
}
static void SnRateWrite(int ri)  // ri = RateIndex (0 / 1 / 2 = 60 / 120 / 180; -1 = the stock values)
{
    static const int kN[3] = { 60, 120, 180 };
    const double k = ri < 0 || ri > 2 ? 1.0 : SnScale(kN[ri]);
    int i;
    if (!g_snRateOk) return;
    for (i = 0; i < SN_NRATE; ++i)
        if (kSnRate[i].dbl) g_snSlotD = kSnRate[i].v30 * k;
        else g_snSlotF[i] = (float)(kSnRate[i].v30 * k);
    g_snTurnK = (float)k;
    for (i = 0; i < SN_NROLL; ++i) {  // v3.64 FIX1 R1: the rolls' moduli (imm32 at +1; the page stays writable, as the tail's)
        const int m = SnRollMod(&kSnRoll[i], ri < 0 || ri > 2 ? 30 : kN[ri]);
        memcpy((void *)(ULONG_PTR)(kSnRoll[i].va + 1), &m, 4);
    }
}
static int SnRateRowOk(int i)  // its stock bytes and the stock value they read
{
    const SnRateRow *r = &kSnRate[i];
    const void *c;
    if (memcmp((const void *)(ULONG_PTR)r->va, r->orig, 6)) return 0;
    c = *(const void *const *)(ULONG_PTR)(r->va + 2);
    return r->dbl ? *(const double *)c == r->v30 : *(const float *)c == (float)r->v30;
}
static void SnRateUndo(int rows, int calls, int rolls)  // the written ones back to their stock bytes  // v3.64 FIX1 R1: + rolls
{
    int i;
    BYTE b[5];
    for (i = 0; i < rows; ++i) RateWrite(kSnRate[i].va, kSnRate[i].orig, 6);
    for (i = 0; i < calls; ++i) {
        SnCallBytes(kSnTurn[i].va, SN_TURN_FN, b);
        RateWrite(kSnTurn[i].va, b, 5);
    }
    for (i = 0; i < rolls; ++i) RateWrite(kSnRoll[i].va, kSnRoll[i].orig, 5);  // v3.64 FIX1 R1 (still stock: never written yet)
}
static void SnRateInstall(void)
{
    static const Site kTurnFn = { SN_TURN_FN, { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x83, 0xEC, 0x2C }, 9 };
    int i, rows = 0, calls = 0, rolls = 0;  // v3.64 FIX1 R1: + rolls
    BYTE b[5];
    const char *bad = NULL;
    DWORD badVa = 0, old;
    if (!g_iniFallback) g_snRateIni = GetPrivateProfileIntA("Window", "DogRate", 1, g_iniPath) != 0;
    if (!g_snRateIni) {
        Log("frame rate: SN364: the Sniffer Dog's blocked test, turn, circling and bark / growl rolls stay 30 Hz ones (hidden "
            "[Window] DogRate=0)");  // v3.64 FIX1 R1: + the rolls
        return;
    }
    for (i = 0; i < SN_NRATE && !bad; ++i)
        if (!SnRateRowOk(i)) bad = kSnRate[i].what, badVa = kSnRate[i].va;
    if (!bad && !SiteOk(&kTurnFn)) bad = "its turn function", badVa = SN_TURN_FN;
    for (i = 0; i < SN_NTURN && !bad; ++i) {
        SnCallBytes(kSnTurn[i].va, SN_TURN_FN, b);
        if (memcmp((const void *)(ULONG_PTR)kSnTurn[i].va, b, 5)) bad = kSnTurn[i].what, badVa = kSnTurn[i].va;
    }
    for (i = 0; i < SN_NROLL && !bad; ++i)  // v3.64 FIX1 R1: the rolls' `mov ecx, m`
        if (memcmp((const void *)(ULONG_PTR)kSnRoll[i].va, kSnRoll[i].orig, 5)) bad = kSnRoll[i].what, badVa = kSnRoll[i].va;
    if (bad) {
        Log("frame rate: SN364: the Sniffer Dog's site %08lX (%s) is not stock: none of its %d is converted (they stay 30 Hz "
            "ones)", badVa, bad, SN_NRATE + SN_NTURN + SN_NROLL);  // v3.64 FIX1 R1: 10 (was 6)
        return;
    }
    for (i = 0; i < SN_NRATE; ++i) {  // its slots hold the stock values until the first rate write
        const DWORD to = kSnRate[i].dbl ? (DWORD)(ULONG_PTR)&g_snSlotD : (DWORD)(ULONG_PTR)&g_snSlotF[i];
        if (kSnRate[i].dbl) g_snSlotD = kSnRate[i].v30;
        else g_snSlotF[i] = (float)kSnRate[i].v30;
        if (!Poke(kSnRate[i].va + 2, &to, 4)) break;
        ++rows;
    }
    for (i = 0; rows == SN_NRATE && i < SN_NTURN; ++i) {
        if (!PokeBranch(kSnTurn[i].va, 0xE8, hkSnTurn, 5)) break;
        ++calls;
    }
    // v3.64 FIX1 R1: the rolls' moduli are written again at every rate switch (SnRateWrite): their imm32 stays writable, as
    // the tail's RT_I32 rows (TailInstall), listed once; they hold the stock m until the first write
    for (i = 0; calls == SN_NTURN && i < SN_NROLL; ++i) {
        if (!VirtualProtect((void *)(ULONG_PTR)(kSnRoll[i].va + 1), 4, PAGE_EXECUTE_READWRITE, &old)
            || !PatchGate((void *)(ULONG_PTR)(kSnRoll[i].va + 1), 4)) break;  // v3.72 FIX (R372-001): recorded whole before its first re-write
        ListPatch(kSnRoll[i].va + 1, 4);
        ++rolls;
    }
    if (rows < SN_NRATE || calls < SN_NTURN || rolls < SN_NROLL) {
        SnRateUndo(rows, calls, rolls);
        Log("frame rate: SN364: a Sniffer Dog site could not be written: all put back (they stay 30 Hz ones)");
        return;
    }
    g_snRateOk = 1;
    Log("frame rate: SN364: the Sniffer Dog's blocked test (0048DA6D: under 20 u a tick), its turn (0048D560 from 0048EED3 / "
        "004901B0 / 0049241C) and its circling offset (0048D3FA / 0048D40A) follow the rate: x 30 / N, the tail's rule; 30 Hz "
        "inside the entity gate's updates (hidden [Window] DogRate)");
    Log("frame rate: SN364 (v3.64 FIX1): the Sniffer Dog's per-tick rolls follow the rate too: its bark rolls % 10 / 15 / 45 "
        "(0048DE3A / 0048DEA3 / 0048DEE0) and state 13's % 30 (0048FE31) get the modulus with the same chance a second at "
        "60 / 120 / 180 (a bark still only on Normal / Hard)");  // v3.64 FIX1 R1
}

// ---------------------------------------------------------------- 3. a dog follower's own yaw (wander.inc WaFaceYou)
static void SnFaceYaw(BYTE *w, int type, float yaw)
{
    BYTE *blk;
    if (!g_snFaceIni || type != 0x0A || !_finite(yaw) || (blk = EpBlock(w)) == NULL) return;
    *(float *)(blk + 0x44) = yaw;  // SnifferDog.rot.y: 0x48CCE0 sets its model from it every update
    *(float *)(blk + 0x2C) = yaw;  // SnifferDog.home_yaw: state 2 turns about from it
    ++g_snFacedAll;
}

// ---------------------------------------------------------------- 2. the dog watch
static void SnStates(unsigned m, char *out, int cap)  // "02 04 13" (hex, as the AI state lines)
{
    int s, n = 0;
    out[0] = 0;
    for (s = 0; s < 32 && n + 4 < cap; ++s)
        if (m >> s & 1) n += wsprintfA(out + n, n ? " %02X" : "%02X", s);
}
static const char *SnTargetName(int kind)
{
    return kind == 0 || kind == 1 ? "you" : kind == 100 ? "a scent" : kind == 200 ? "an object" : kind < 0 ? "none" : "?";
}
static void SnRoomEnd(const char *why)
{
    SnRoom *r = &g_snRoom;
    if (r->watched && g_snRoomStage >= 0 && LogQuota(&g_snQuotaRoom, 600))
        LogV("dog watch: room %d:%d (%s): %d Sniffer Dog(s) watched; %d spin episode(s) (DogRate %d)%s", g_snRoomStage, g_snRoomNo,
             why, r->watched, r->episodes, g_snRateOk, r->full ? "; the table was full" : "");
    SnRoomReset(r, 0);
    g_snRoomStage = g_snRoomNo = -1;
}
static void SnOne(const BYTE *t, const float *pp)
{
    const BYTE *w = EnmWork(t), *blk;
    unsigned mw, id;
    int st, step, kind;
    float yaw;
    SnE *e;
    if (!w || *(const int *)(w + 0x20) != 0x0A || ENM_DEAD(t) || EnmIsBoss(t, w)) return;
    mw = EnmModeWord(t);
    if (((mw & 0xF) == 6 || (mw & 0xF) == 7) && !ENM_DOGS_AWAKE) return;  // (an event dog not released: no update runs)
    id = ENM_ID(t);
    if (FiHolds(t, id) || (blk = EpBlock((BYTE *)w)) == NULL || !EnmFinite3((const float *)w)) return;
    yaw = *(const float *)(blk + 0x44);  // SnifferDog.rot.y
    st = *(const WORD *)(t + 0x410), step = *(const WORD *)(t + 0x412);
    if ((e = SnFind(&g_snRoom, id)) == NULL) return;
    if (!SnStep(e, g_enmClock, yaw, ((const float *)w)[0], ((const float *)w)[2], st)) return;
    ++g_snRoom.episodes, ++g_snSpinAll;
    kind = *(const int *)(blk + 0x24);
    if (LogQuota(&g_snQuotaEp, 200)) {
        char states[100];
        const float yx = pp[0] - ((const float *)w)[0], yz = pp[2] - ((const float *)w)[2];
        SnStates(e->epStates, states, sizeof states);
        LogV("dog watch: Sniffer Dog %08X (%stype 0A v%d) in room %d:%d: spinning on the spot for %.1f s (turned %.0f deg, moved "
             "%.0f u; AI states %s); now AI state %02X step %d, target %s, running %d, blocked count %d, you %.0f u away "
             "(DogRate %d): logged only", id, EnmIsCopyId(id) ? "a copy, " : "", (int)(mw >> 8 & 0xF), ENM_STAGE, ENM_ROOM,
             SN_WINDOW, e->epTurn * 57.29578f, e->epMove, states, st, step, SnTargetName(kind), *(const char *)(blk + 0x50) != 0,
             *(const int *)(blk + 0x16C), sqrtf(yx * yx + yz * yz), g_snRateOk);
    }
}
// the tick (EnmTickC, beside the wander watch: normal play, any Enemies Follow value)
static void SnTick(const float *pp)
{
    const BYTE *t = NULL;
    int guard = 0;
    if (!g_snWatchIni || g_enmFail) {
        if (g_snRoom.watched) SnRoomEnd("the watch is off");
        return;
    }
    if (g_snRoom.serial != g_enmDoorSerial) {  // a new room visit (EnmDoorPass ended the last one)
        if (g_snRoom.watched) SnRoomEnd("a room change");
        SnRoomReset(&g_snRoom, g_enmDoorSerial);
        g_snRoomStage = ENM_STAGE, g_snRoomNo = ENM_ROOM;
    }
    if (g_enmClock == g_snClockSeen) return;  // (no play time passed: a pause, a menu)
    g_snClockSeen = g_enmClock;
    while ((t = ENM_NEXT(t)) != NULL && guard++ < SN_N)
        if (!PaIsMe(t)) SnOne(t, pp);  // v3.102.0 PLAYAS
}
// install (EnemiesInstall, after WaInstall): the ini (no exe byte: the rate rows are SnRateInstall's)
static void SnInstall(void)
{
    SnRoomReset(&g_snRoom, 0);
    if (!g_iniFallback) {
        g_snWatchIni = GetPrivateProfileIntA("Gameplay", "DogWatch", 1, g_iniPath) != 0;
        g_snFaceIni = GetPrivateProfileIntA("Gameplay", "FollowFaceDog", 1, g_iniPath) != 0;
    }
    Log("enemies: dog watch %s (a Sniffer Dog turning %.0f deg or more within %.1f s while it moves under %.0f u is logged; "
        "hidden [Gameplay] DogWatch); a dog follower turns its own yaw to you %s (hidden FollowFaceDog, with FollowFace)",
        g_snWatchIni ? "on" : "off", SN_SPINTURN * 57.29578f, SN_WINDOW, SN_SPINMOVE, g_snFaceIni ? "on" : "off");
}
