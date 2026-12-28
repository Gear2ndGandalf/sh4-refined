// ================================================================ v3.59 CT359: the control-direction latch and Lock-On Walk
// Plan: staging/v359_feedback/w9_controls/PLAN.md (the user, 2026-11-27: "In OTS mode and maybe even in vanilla cam we
// sometimes loose control of the player character as if something is trying to take over ... Affects analogue controller
// movement only it seems"; "Allow player to move while locked onto an enemy with all weapons"). Included by omni.inc
// (after its state: g_omMode, g_omReady, g_omFault; camera.inc's CamOtsDriving / g_cam; gameplay.inc's GpPatch set and
// GpLock). Pure rules: omnilatch_sim.h (test\omnilatch_sim_test.c). GOG v7 VAs, checked against the stock exe (md5 15a85581).
//
// L1  0x502794 `E8 A7 F8 FF FF` (CameraWorldUpdate 0x5025D0: `push [cutFrames]; mov edi, gTargetState; mov esi, drawCamera;
//     call 0x502040`, the caller pops) -> call hkLtLatch: the game's CameraControlDirectionTimer runs as it is, with two
//     changes while [Input] OmniLatch=1 (default) and Omni-Directional Movement is On or an over-the-shoulder camera draws
//     the view (omnilatch_sim.h LtActive):
//     - a running latch is let go as soon as the stick's angle moves more than 15 degrees from the latched one, or the stick
//       is pushed from centre / let go to centre (LtRelease): before the call the latched stick (gCamWorld.stickX / Y,
//       0x1083664 / 0x1083668) is set 1.0 away from the current one, so the game's own 0.7 test lets it go through its own
//       release path (the camera's forward, PlayerControlDirSet, the stick copied back at the end): no state of ours stays;
//     - under the over-the-shoulder view the stock rig's look rate (gCamRig.lookRate 0x10844B0, read only through 0x504A50
//       inside this call) reads 0 for the call (saved and put back right after): Refined's view does not turn with the rig
//       the player cannot see. Room starts / cuts and real jumps of the drawn camera (0xFD5AC0: Refined's matrix) still
//       latch as in the game.
//     OmniLatch=0: the game's latch unchanged; the episodes are still logged (the verbose lines below).
// L2  0x534C23 `E8 F8 F9 FF FF` (PlayerRoomTaskUpdate 0x534AE0, mode 2 and not hurt: `lea edx, [esp+20]; mov esi, ebx;
//     call 0x534620`, the ready-stance step; esi = the input block 0x10A1A00, edx = the wanted position) -> call hkLwStep:
//     [Gameplay] LockOnWalk On (default; the Options row Gameplay > Combat > Lock-On Walk): in the ready stance (the weapon
//     raised, locked on or not, every weapon: the step code is one for all of them) any push steps. The game steps only
//     while the move amount (flags+0) passes 0.9 at 0x53462E and picks the step clip by the same 0.9 at 0x53CA17 (Playable
//     Eileen points both at 0.9 x 30 / rate): an analog push below about 0.9, a latch blend (the control vector shorter
//     than 1) or 60+ fps without Playable Eileen gave none: the player only turned to the target. The amount is raised to
//     a full push's for this frame (LwFull: 30 / rate with Playable Eileen's gates, 1.0 with the game's own), so the step
//     and the clip chooser both pass; with the game's own 9.1 step operand (0x534678 / 0x534697, Playable Eileen's holds
//     the rate) the step is scaled by 30 / rate after the call. v3.63.2 LW363: only while 0x5C5BF4 still reads the 30 Hz
//     9.1: the frame-rate table rewrites it for 60 / 120 / 180, and v3.63.1's second scale on the raised frames made
//     Henry's walk (Playable Eileen Off: its gates, the game's operand) flip between 68 and 273 u/s at 120 Hz.
//     Playable Eileen's ready-stance code (StrafeState,
//     NoStanceStep, ReadyStraight, FlagGates) keeps working on the same state: it picks her clips; nothing of it is patched.
// L3  v3.60 CT360 (staging/v360_feedback/w8_controls/PLAN.md): 0x534C2A, the copy want = pos of every mode but the ready
//     stance's step -> jmp hkLwAtk: with Lock-On Walk On (and the hidden [Gameplay] LockOnWalkAttacks=1) a light swing or
//     a shot walks: the ready-stance step moves the body, the game's lower variant 7..10 walks the legs under the attack's
//     clip; charged swings, stomps, dodges, two-clip swings and the attack's own pushes keep their own motion.
//     v3.61 CT361 (staging/v361_feedback/w6_controls/PLAN.md): every attack is judged on its own: L2 counts the ready
//     stance's steps (g_laStepGen), and an attack after one, or one whose first frame is the stance step's clip, starts with
//     a clean memory (omnilatch_sim.h LwaNewAttack); a push already on at its first frame is not its own motion.
// The sites are byte-checked (with their surroundings), each its own all-or-nothing set (GpApplyAll), listed in
// SH4WM_Patches by Poke, free of Playable Eileen's sites and of the cheat table's (ct_conflicts.py --span: none).
#include "omnilatch_sim.h"

static volatile LONG g_ltMode = LT_REFINED;  // [Input] OmniLatch
static int g_ltReady;                        // L1 in
static volatile LONG g_ltFault;              // the latch hook faulted: the game's latch for this session
static volatile LONG g_lwMode = LW_ON;       // [Gameplay] LockOnWalk (the row)
static LONG g_lwSnap;
static int g_lwReady, g_lwUnsaved;           // L2 in; the menu's value could not be written
static volatile LONG g_lwFault;
static DWORD g_lwIds[LW_MODES];
// the latch's current episode (game thread)
typedef struct {
    int on;               // a latch runs (the timer > 0 after the call)
    int trig;             // LTT_* (LTT_NONE: found running)
    float trigVal;        // a jump's angle (degrees), a look rate (deg/s)
    DWORD t0;             // GetTickCount at its start
    int ots, omni, follow, warp, act;
    float lx, ly;         // the stick at the latch
    float maxOff;         // the control frame's largest angle from the drawn camera (degrees)
    DWORD blend;          // frames in its blend (timer < 1)
} LtEp;
static LtEp g_ltEp;
static DWORD g_ltWarpT;                      // GetTickCount of the last frame the player moved > 280 u (a warp)
static int g_ltWarpSeen;
typedef struct {
    DWORD n, trig[LTT_N], why[LTR_N], game, timeout, recut, supp, unlogged;  // why[LTR_HOLD] unused
    DWORD lwFrames, lwLocked, lwFirstItem;   // Lock-On Walk: frames raised, of them with a lock-on target, the first item
    int lwItems[4], lwItemN;
    DWORD laFrames, laLocked, laLegs, laOwn, laStand;  // v3.60 CT360: attack frames walked (locked on), legs changes,
    int laItems[4], laItemN, laStandSt[4], laStandN;   // attacks that kept their own motion, pushed frames in attacks that stand
    DWORD laAtk, laAtkStep, laCarry;   // v3.61 CT361: attacks begun (of them on the stance step), frames of a push from before
} LtRoom;
static LtRoom g_ltRoom;
static int g_ltStage = -1000, g_ltRoomId = -1000;
static volatile LONG g_ltQEp, g_ltQEpAll, g_ltQSum, g_ltQBad;  // LogQuota counters (g_ltQEp: per room)
static int g_ltSuppOn;                       // the last frame's call had the look rate ignored
static DWORD g_ltTraceT;
static int g_lwFirstSaid;
static float g_lwScaleNow = 1.0f;            // L2: this call's step scale (game thread)
// v3.60 CT360 L3: Lock-On Walk while attacking (0x534C2A)
static volatile LONG g_laMode = 1;           // [Gameplay] LockOnWalkAttacks (hidden; 1 = with the attacks)
static int g_laReady;                        // L3 in
static volatile LONG g_laFault;              // the hook faulted: the game's standstill for this session
static LwaMem g_laMem;                       // the current attack (game thread)
static DWORD g_laStepGen, g_laSeenGen;       // v3.61 CT361: + 1 at every ready-stance step (L2); the value the last L3 call saw
static int g_laFirstSaid;
static volatile LONG g_laQBad;               // LogQuota: unknown LockOnWalkAttacks texts
static volatile LONG g_laQOwn;               // v3.61 CT361: LogQuota: the own-motion lines (20 a session)
static const char *const kLtTrigName[LTT_N] = { "a latch already running", "a room start or camera cut",
                                                "a drawn-camera jump", "the stock rig's look rate" };
static const char *const kLtWhyName[LTR_N] = { "", "the stick's angle (15 degrees)", "a push from centre", "the stick let go" };

// ---------------------------------------------------------------- L1: the latch
typedef float(__cdecl *LtStickFn)(int);
static float LtStick(int y) { return ((LtStickFn)(ULONG_PTR)(y ? 0x530630 : 0x530610))(0); }  // the getters 0x502040 reads
// The game's 0x502040 with its register arguments (esi = the drawn camera, edi = gTargetState[0], the cut count pushed).
static __declspec(naked) void __cdecl LtCallStock(int cut, const float *cam, const void *who)
{
    __asm {
        push esi
        push edi
        mov esi, [esp + 0x10]      // cam
        mov edi, [esp + 0x14]      // who
        push dword ptr [esp + 0x0C]  // cut
        mov eax, 0x502040
        call eax
        add esp, 4
        pop edi
        pop esi
        ret
    }
}
static float LtRowDot(const float *a, const float *b) { return a[2] * b[2] + a[1] * b[1] + a[0] * b[0]; }
static float LtDeg(float rad) { return rad * (180.0f / LT_PI); }

// The room's summary (one verbose line when anything happened) and the next room's quotas.
static void LtRoomFlush(void)
{
    LtRoom *const r = &g_ltRoom;
    if ((r->n || r->supp || r->lwFrames || r->laFrames || r->laOwn || r->laStand || r->laAtk) && LogQuota(&g_ltQSum, 300)) {  // v3.60 CT360: + L3  // v3.61 CT361: + laAtk
        if (r->n || r->supp)
            LogV("omni: latch: stage %d room %d: %lu episode(s) (%lu room starts / cuts, %lu camera jumps, %lu rig look rates, %lu "
                 "found running); let go by the stick's angle %lu, a push %lu, the stick let go %lu, the game's 0.7 %lu, its time %lu, "
                 "a new cut %lu; %lu rig look-rate trigger(s) ignored under the Shoulder camera; %lu line(s) over the room's quota; "
                 "OmniLatch %s", g_ltStage, g_ltRoomId, r->n, r->trig[LTT_CUT], r->trig[LTT_JUMP], r->trig[LTT_RATE],
                 r->trig[LTT_NONE], r->why[LTR_ANGLE], r->why[LTR_PUSHED], r->why[LTR_LETGO], r->game, r->timeout, r->recut, r->supp,
                 r->unlogged, kLtModeName[g_ltMode == LT_STOCK ? 0 : 1]);
        if (r->lwFrames) {
            char items[48] = "";
            int i;
            for (i = 0; i < r->lwItemN; ++i) {
                char one[12];
                sprintf_s(one, sizeof one, "%s0x%02X", i ? ", " : "", r->lwItems[i] & 0xFF);
                strcat_s(items, sizeof items, one);
            }
            LogV("omni: lock-on walk: stage %d room %d: %lu frame(s) stepped below a full push (%lu of them locked on), weapons %s",
                 g_ltStage, g_ltRoomId, r->lwFrames, r->lwLocked, items[0] ? items : "none");
        }
        if (r->laFrames || r->laOwn || r->laStand) {  // v3.60 CT360: the attack walk's room line
            char items[48] = "", sts[48] = "";
            int i;
            for (i = 0; i < r->laItemN; ++i) {
                char one[12];
                sprintf_s(one, sizeof one, "%s0x%02X", i ? ", " : "", r->laItems[i] & 0xFF);
                strcat_s(items, sizeof items, one);
            }
            for (i = 0; i < r->laStandN; ++i) {
                char one[12];
                sprintf_s(one, sizeof one, "%s%d", i ? ", " : "", r->laStandSt[i]);
                strcat_s(sts, sizeof sts, one);
            }
            LogV("omni: lock-on walk: stage %d room %d: %lu attack frame(s) walked (%lu locked on), %lu legs change(s), %lu "
                 "attack(s) kept their own motion, %lu frame(s) pushed in attacks that stand (clip states %s); weapons %s",
                 g_ltStage, g_ltRoomId, r->laFrames, r->laLocked, r->laLegs, r->laOwn, r->laStand, sts[0] ? sts : "none",
                 items[0] ? items : "none");
        }
        if (r->laAtk)  // v3.61 CT361: each attack is judged on its own (its own motion never reaches the next one)
            LogV("omni: lock-on walk: stage %d room %d: %lu attack(s) begun (%lu from the ready stance's step), %lu frame(s) with a "
                 "push from before the attack (no walk, not its own motion)", g_ltStage, g_ltRoomId, r->laAtk, r->laAtkStep, r->laCarry);
    }
    memset(r, 0, sizeof *r);
    InterlockedExchange(&g_ltQEp, 0);
}
static void LtRoomTick(void)
{
    const int stage = *(volatile const int *)0xFD5A90, room = *(volatile const int *)0x10835E8;  // gGame.stage, gCamWorld.room
    if (stage == g_ltStage && room == g_ltRoomId) return;
    LtRoomFlush();
    g_ltStage = stage, g_ltRoomId = room;
}
// The end of an episode: one verbose line (12 a room, 600 a session).
static void LtEnd(const char *why, int whyCode, float cx, float cy, DWORD now)
{
    LtEp *const e = &g_ltEp;
    LtRoom *const r = &g_ltRoom;
    char trig[96];
    const float deg = LtStickDeg(e->lx, e->ly, cx, cy), dist = LtStickDist(e->lx, e->ly, cx, cy);
    e->on = 0;
    if (whyCode > 0 && whyCode < LTR_N) ++r->why[whyCode];
    if (e->trig == LTT_JUMP) sprintf_s(trig, sizeof trig, "%s (%.0f deg in a frame)", kLtTrigName[LTT_JUMP], e->trigVal);
    else if (e->trig == LTT_RATE) sprintf_s(trig, sizeof trig, "%s (%.0f deg/s)", kLtTrigName[LTT_RATE], e->trigVal);
    else strcpy_s(trig, sizeof trig, kLtTrigName[e->trig >= 0 && e->trig < LTT_N ? e->trig : 0]);
    if (!LogQuota(&g_ltQEp, 12) || !LogQuota(&g_ltQEpAll, 600)) {
        ++r->unlogged;
        return;
    }
    LogV("omni: latch: %s held the control frame %.2f s (%s, Omni %s%s%s, rule %s): let go by %s; the stick %.0f deg / %.2f from "
         "the latch; the control frame up to %.0f deg from the camera, %lu frame(s) blended", trig, (now - e->t0) / 1000.0f,
         e->ots ? "the Shoulder camera's view" : "the game's camera", e->omni ? "On" : "Off", e->ots && e->follow ? ", Follow on" : "",
         e->warp ? ", a warp of the player in the 2 s before" : "", e->act ? "Refined's" : "the game's", why, deg, dist, e->maxOff,
         e->blend);
}
// After the game's call: the episode's start / end / extent, the warp watch, the room summary, the level-3 trace.
static void LtAfter(int cut, const float *cam, int trig, float trigVal, int supp, int forced, float left, float cx, float cy,
                    int ots, int omni, int act)
{
    LtEp *const e = &g_ltEp;
    LtRoom *const r = &g_ltRoom;
    const DWORD now = GetTickCount();
    const float t1 = *(volatile const float *)0x1083660;
    const float camYaw = LtCamYaw(cam), ctrlYaw = *(volatile const float *)0x10A1918;  // PlayerControlDirSet's reference yaw
    LtRoomTick();
    {   // a warp: the player moved > 280 u since the last frame (the camera's own test; gCamWorld.prevFocus is set after us)
        const float *pos = (const float *)0x10A1B70, *prev = (const float *)0x1083680;
        const float dx = pos[0] - prev[0], dy = pos[1] - prev[1], dz = pos[2] - prev[2];
        if (dx * dx + dy * dy + dz * dz > 280.0f * 280.0f) g_ltWarpT = now, g_ltWarpSeen = 1;
    }
    if (supp && !g_ltSuppOn) ++r->supp;
    g_ltSuppOn = supp;
    if (e->on && cut && e->trig == LTT_CUT && t1 > 0.0f) {  // a room start latches every frame while cutFrames runs: one episode
        e->lx = *(volatile const float *)0x1083664, e->ly = *(volatile const float *)0x1083668;
    } else if (e->on && (cut || !(t1 > 0.0f))) {
        if (cut) {
            ++r->recut;
            LtEnd("a new room start or cut", 0, cx, cy, now);
        } else if (forced) {
            LtEnd(kLtWhyName[forced], forced, cx, cy, now);
        } else if (left > 0.0f) {
            ++r->game;
            LtEnd("the stick moved more than 0.7 (the game's own rule)", 0, cx, cy, now);
        } else {
            ++r->timeout;
            LtEnd("its time ran out", 0, cx, cy, now);
        }
    }
    if (!e->on && t1 > 0.0f) {
        memset(e, 0, sizeof *e);
        e->on = 1;
        e->trig = trig;
        e->trigVal = trigVal;
        e->t0 = now;
        e->ots = ots, e->omni = omni, e->act = act;
        e->follow = ots && g_cam.follow;
        e->warp = g_ltWarpSeen && now - g_ltWarpT <= 2000;
        e->lx = *(volatile const float *)0x1083664, e->ly = *(volatile const float *)0x1083668;
        ++r->n;
        ++r->trig[trig >= 0 && trig < LTT_N ? trig : LTT_NONE];
    }
    if (e->on) {
        const float off = LtDeg(fabsf(LtWrapAngle(ctrlYaw - camYaw)));
        if (off > e->maxOff) e->maxOff = off;
        if (t1 < 1.0f) ++e->blend;
    }
    if (LogDeep() && (cx * cx + cy * cy) >= LT_MIN_PUSH * LT_MIN_PUSH && now - g_ltTraceT >= 100) {  // v3.66 PK366: Level 4 (deep)
        g_ltTraceT = now;
        LogT("omni: latch trace: stick %.3f, %.3f, timer %.2f, facing %.1f, control yaw %.1f, camera yaw %.1f%s", cx, cy, t1,
             LtDeg(*(volatile const float *)0x10A0FC4), LtDeg(ctrlYaw), LtDeg(camYaw), supp ? ", the rig's look rate ignored" : "");
    }
}
static void __cdecl LtWrap(int cut, const float *cam, const void *who)
{
    float *const rate = (float *)0x10844B0;  // gCamRig.lookRate (0x504A50 copies it)
    float saved[4];
    int supp = 0, forced = LTR_HOLD, trig = LTT_NONE, ots = 0, omni = 0, act = 0, pre = 0;
    float left = 0.0f, cx = 0.0f, cy = 0.0f, trigVal = 0.0f;
    if (!g_ltFault) {
        __try {
            const float *ctrl = (const float *)0x1083610;  // gCamWorld.ctrl: the last frame's camera
            const float t0 = *(volatile const float *)0x1083660;
            const float lx = *(volatile const float *)0x1083664, ly = *(volatile const float *)0x1083668;
            const int tick = *(volatile const int *)0x5D5248;
            const float d0 = LtRowDot(ctrl, cam), d1 = LtRowDot(ctrl + 4, cam + 4), d2 = LtRowDot(ctrl + 8, cam + 8);
            const float rl = sqrtf(rate[0] * rate[0] + rate[1] * rate[1] + rate[2] * rate[2]);
            float dmin;
            ots = CamOtsDriving();
            omni = g_omMode == OM_ON && g_omReady && !g_omFault;
            act = LtActive((int)g_ltMode, omni, ots);
            cx = LtStick(0), cy = LtStick(1);
            left = LtTimerLeft(t0, 1.0f / (float)(tick > 0 ? tick : 30));
            trig = LtTrigger(cut, d0, d1, d2, LtRateHold(rl), left);
            dmin = d0 < d1 ? d0 : d1;
            dmin = d2 < dmin ? d2 : dmin;
            trigVal = trig == LTT_JUMP ? LtDeg(acosf(dmin < -1.0f ? -1.0f : dmin > 1.0f ? 1.0f : dmin)) : trig == LTT_RATE ? LtDeg(rl) : 0.0f;
            if (act && ots && trig == LTT_RATE) supp = 1;  // the over-the-shoulder view: the rig's turn is not the player's
            if (act && !cut && (left > 0.0f || trig == LTT_JUMP || (trig == LTT_RATE && !supp)))
                forced = LtRelease(lx, ly, cx, cy, LT_MIN_PUSH, LT_COS_DEF);
            pre = 1;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            InterlockedExchange(&g_ltFault, 1);
            Log("omni: latch: faulted (code %08lX): the game's control-direction latch for this session", GetExceptionCode());
            LogAnomaly("omni", "the latch hook faulted: the game's control-direction latch for this session");
        }
    }
    if (pre && supp) {
        memcpy(saved, rate, sizeof saved);
        rate[0] = rate[1] = rate[2] = 0.0f;
    }
    if (pre && forced) {  // the game's own 0.7 test lets go (its release path, its stick copy at the end)
        *(volatile float *)0x1083664 = cx + 1.0f;
        *(volatile float *)0x1083668 = cy;
    }
    LtCallStock(cut, cam, who);
    if (pre && supp) memcpy(rate, saved, sizeof saved);
    if (pre && !g_ltFault) {
        __try {
            LtAfter(cut, cam, supp ? LTT_NONE : trig, trigVal, supp, forced, left, cx, cy, ots, omni, act);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            InterlockedExchange(&g_ltFault, 1);
            Log("omni: latch: its log faulted (code %08lX): the game's control-direction latch for this session", GetExceptionCode());
        }
    }
}
static __declspec(naked) void hkLtLatch(void)  // call from 0x502794: [esp+4] = the cut count, esi = the drawn camera, edi = who
{
    __asm {
        push edi
        push esi
        push dword ptr [esp + 0x0C]
        call LtWrap
        add esp, 0x0C
        ret
    }
}

// ---------------------------------------------------------------- L2: Lock-On Walk
// v3.63.2 LW363: the step operand of 0x534620 (fmul [disp32] at 0x534678; the game's own = 0x5C5BF4, Playable Eileen's =
// its own float while On) and the scale its step needs at this rate (omnilatch_sim.h LwStepScale: the frame-rate table
// already rewrote 0x5C5BF4 for 60 / 120 / 180, so only a 30 Hz 9.1 left at a higher rate is scaled).
static const float *LwStepOperand(void) { return *(const float *const volatile *)0x53467A; }
static float LwStepScaleNow(int rate)
{
    const float *op = LwStepOperand();
    const int stockStep = op == (const float *)0x5C5BF4;
    return LwStepScale(rate, stockStep, stockStep ? *(volatile const float *)0x5C5BF4 : 0.0f);
}
// The ground speed of one raised step (u/s) for the first-step lines: the operand x the scale x the rate.
static float LwStepSpeed(int rate, float scale)
{
    const float *op = LwStepOperand();
    return op ? *op * scale * (float)(rate >= 30 && rate <= 1000 ? rate : 30) : 0.0f;
}
// v3.96.0 GATES: a ready-stance gate reads the 30 Hz 0.9 now (the game's operand, or ours at 30 / a rate outside the tables)
static int LwStockGate(void)
{
    return LwGateIs30(**(const volatile float *const volatile *)0x534630, **(const volatile float *const volatile *)0x53CA19);
}
static float g_stepGate[2];  // stepgates.inc
static const char *LwGateOwner(void)  // for the first-step lines
{
    const DWORD op = *(volatile const DWORD *)0x534630;
    return op == 0x5B7520 ? "the game's" : op == (DWORD)(ULONG_PTR)&g_stepGate[0] ? "SH4 Refined's" : "Playable Eileen's";
}
static void __cdecl LwBefore(float *in)
{
    ++g_laStepGen;  // v3.61 CT361: a ready-stance frame (the next attack is a new one: LwaIn.fresh)
    g_lwScaleNow = 1.0f;
    if (!g_lwReady || g_lwFault || g_lwMode == LW_OFF) return;
    __try {
        const BYTE *const p = *(const BYTE *volatile *)0xFD5BA0;
        const int rate = *(volatile const int *)0x5D5248;
        const int stockGate = LwStockGate();  // v3.96.0 GATES: by value (was: the game's own operand)
        const float f = in[0], full = LwFull(rate, stockGate);
        float nf;
        if (!p) return;
        nf = LwForward(1, *(const int *)(p + 0x214), *(volatile const int *)0xFD5BA4 != 0, f, full);
        if (nf == f) return;
        in[0] = nf;
        g_lwScaleNow = LwStepScaleNow(rate);  // v3.63.2 LW363: 1 when the operand already holds the rate (was 30 / rate with 0x5C5BF4)
        {
            LtRoom *const r = &g_ltRoom;
            const int item = *(const int *)(p + 0x244), locked = *(const DWORD *)(p + 0x23C) != 0;
            int i;
            ++r->lwFrames;
            r->lwLocked += locked;
            for (i = 0; i < r->lwItemN && r->lwItems[i] != item; ++i) {}
            if (i == r->lwItemN && r->lwItemN < 4) r->lwItems[r->lwItemN++] = item;
            if (!g_lwFirstSaid) {
                const float *op = LwStepOperand();  // v3.63.2 LW363
                g_lwFirstSaid = 1;
                Log("omni: lock-on walk: the first ready-stance step below a full push this session (weapon 0x%02X, %s, move amount "
                    "%.2f raised to %.2f at %d Hz, %s gates, step x%.2f, %s step operand %.3f: %.0f u/s)", item & 0xFF,
                    locked ? "locked on" : "no target", f, nf, rate, LwGateOwner(), g_lwScaleNow,
                    op == (const float *)0x5C5BF4 ? "the game's" : "another's", op ? *op : 0.0f,
                    LwStepSpeed(rate, g_lwScaleNow));  // v3.63.2 LW363: + the operand and the ground speed
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        InterlockedExchange(&g_lwFault, 1);
        g_lwScaleNow = 1.0f;
        Log("omni: lock-on walk: faulted (code %08lX): the game's ready-stance steps for this session", GetExceptionCode());
        LogAnomaly("omni", "the Lock-On Walk hook faulted: the game's ready-stance steps for this session");
    }
}
static void __cdecl LwAfter(float *out)
{
    const float s = g_lwScaleNow;
    const float *p;
    if (s == 1.0f) return;
    g_lwScaleNow = 1.0f;
    p = *(const float *volatile *)0xFD5BA0;  // the player: pos x +0x40, z +0x48 (what 0x534620 added the step to)
    if (!p) return;
    out[0] = p[0x40 / 4] + (out[0] - p[0x40 / 4]) * s;
    out[2] = p[0x48 / 4] + (out[2] - p[0x48 / 4]) * s;
}
static __declspec(naked) void hkLwStep(void)  // call from 0x534C23: esi = the input block, edx = the wanted position
{
    __asm {
        push edx
        push esi
        call LwBefore
        add esp, 4
        mov edx, [esp]
        mov eax, 0x534620
        call eax
        mov edx, [esp]
        push edx
        call LwAfter
        add esp, 4
        pop edx
        ret
    }
}

// ---------------------------------------------------------------- v3.60 CT360 L3: Lock-On Walk while attacking
// Plan: staging/v360_feedback/w8_controls/PLAN.md (the user: "go ahead and make walking while attacking possible in this
// setting"). Site 0x534C2A: the copy want = pos that every mode but the ready stance's step takes (PlayerRoomTaskUpdate:
// `mov edx, [edi+40]; mov [esp+20], edx` ... 28 bytes to 0x534C46) -> jmp hkLwAtk. LwAtkFrame decides (omnilatch_sim.h
// LwaTick): in a light swing or a shot (mode 3, clip 0x23 / 0x24 / 0x71 with no second clip) with Lock-On Walk On and the
// stick pushed, the ready-stance step 0x534620 moves the body (the move amount raised to a full push's, the heading =
// the stick's yaw flags+0x70 for the call; both put back), scaled as L2 and by the clip's playback rate, and the game's
// lower variant 7..10 (0x52E770 -> 0x52E470 SubLower: the step's legs clip under the attack's clip, time carried) walks the
// legs. The attack's own motion (flags+0x20) wins; charged swings, stomps, dodges and two-clip swings are never walked.
typedef void(__cdecl *LwStateVarFn)(void *p, int state, int var);
typedef float(__cdecl *LwStickFn)(int pad);
static __declspec(naked) void __cdecl LwCallStep(float *in, float *want)  // 0x534620 with its register arguments
{
    __asm {
        push esi
        mov esi, [esp + 8]         // in
        mov edx, [esp + 0x0C]      // want
        mov eax, 0x534620
        call eax
        pop esi
        ret
    }
}
static void LaNote(int *list, int *n, int v)  // a short distinct list for the room line
{
    int i;
    for (i = 0; i < *n && list[i] != v; ++i) {}
    if (i == *n && *n < 4) list[(*n)++] = v;
}
// The legs: 7..10 = that lower variant (the game carries the clip time), 0 = the attack's own (the time carried here).
static void LaSetLegs(BYTE *p, int st, int legs)
{
    if (legs == 0) {
        const BYTE *a0 = *(const BYTE *volatile *)(p + 0x1B8);
        const int t = a0 ? *(const int *)(a0 + 0x34) : 0;
        BYTE *a1;
        ((LwStateVarFn)(ULONG_PTR)0x52E770)(p, st, 0);
        a1 = *(BYTE *volatile *)(p + 0x1B8);
        if (a0 && a1 && a1 != a0) *(int *)(a1 + 0x34) = t;
    } else {
        ((LwStateVarFn)(ULONG_PTR)0x52E770)(p, st, legs);
    }
}
static int __cdecl LwAtkFrame(BYTE *p, float *in, float *want)  // 1 = walked (want written), 0 = the game's copy
{
    static const char *const kLegs[11] = { "the attack's own", "", "", "", "", "", "", "forward", "back", "left", "right" };
    int walked = 0;
    if (!g_laReady || g_laFault || !p) return 0;
    __try {
        LwaIn x;
        LwaOut o;
        const int rate = *(volatile const int *)0x5D5248;
        const BYTE *anime = *(const BYTE *volatile *)(p + 0x1B8);
        x.on = g_lwReady && !g_lwFault && g_lwMode != LW_OFF && g_laMode != 0;
        x.mode = *(const int *)(p + 0x214);
        if (x.mode != 3 && !g_laMem.active) return 0;  // the common case: no attack, nothing of ours on
        x.still = *(const int *)(p + 0x220) != 0 || *(const int *)(p + 0x228) != 0 || *(volatile const int *)0xFD5BA4 == 0;
        x.animState = *(const int *)(p + 0x3B8);
        x.animVar = *(const int *)(p + 0x3BC);
        x.animTime = anime ? *(const int *)(anime + 0x34) : 0;
        x.stickYaw = in[0x70 / 4];
        x.facing = *(const float *)(p + 0xA4);
        x.locked = *(const DWORD *)(p + 0x23C) != 0;
        x.pushLen = sqrtf(in[0x20 / 4] * in[0x20 / 4] + in[0x28 / 4] * in[0x28 / 4]);
        x.play = LwaPlayback(anime ? *(const int *)(anime + 0x38) : 0, *(volatile const int *)0xED57DC);
        x.dt = 1.0f / (float)(rate >= 30 && rate <= 1000 ? rate : 30);
        x.fresh = g_laStepGen != g_laSeenGen;  // v3.61 CT361: the ready stance stepped since the last call
        g_laSeenGen = g_laStepGen;
        x.pushed = 0;
        if (x.on && !x.still && x.mode == 3 && *(volatile const int *)0x10A1914 == 0 && *(volatile const int *)0x10A19D0 == 0 &&
            *(volatile const int *)0x10A1A80 == 0 && *(volatile const int *)0xFD5BB0 == 0) {
            const float sx = ((LwStickFn)(ULONG_PTR)0x4F8610)(0), sy = ((LwStickFn)(ULONG_PTR)0x4F8660)(0);
            x.pushed = sx * sx + sy * sy > 0.0f;
        }
        o = LwaTick(&g_laMem, &x);
        if (o.walk || o.legs >= 0 || o.ownNow || o.newAtk || (x.pushed && x.mode == 3 && !LwaClip(x.animState, x.animVar))) LtRoomTick();  // v3.61 CT361: + newAtk
        if (o.newAtk) ++g_ltRoom.laAtk, g_ltRoom.laAtkStep += o.newAtk == 2;  // v3.61 CT361
        if (o.carried) ++g_ltRoom.laCarry;  // v3.61 CT361
        if (x.pushed && x.mode == 3 && !LwaClip(x.animState, x.animVar)) {  // an attack that stands (a two-clip swing, ...)
            ++g_ltRoom.laStand;
            LaNote(g_ltRoom.laStandSt, &g_ltRoom.laStandN, x.animState);
        }
        if (o.ownNow) {
            ++g_ltRoom.laOwn;
            if (LogQuota(&g_laQOwn, 20))  // v3.61 CT361: why an attack stopped walking (the log check of 2026-11-28 asked for it)
                LogV("omni: lock-on walk: an attack's own motion (weapon 0x%02X, clip state %d, a push of %.1f u a frame for 0.1 s: the "
                     "game moves the body, e.g. the wall push 00545160 when the weapon goes into a wall): no walk to its end (the next "
                     "attack walks again)", *(const int *)(p + 0x244) & 0xFF, x.animState, x.pushLen);
        }
        if (o.walk) {
            const int stockGate = LwStockGate();  // v3.96.0 GATES: by value (was: the game's own operand)
            const float f0 = in[0], h0 = in[2], s = LwStepScaleNow(rate) * o.scale;  // v3.63.2 LW363: no second 30 / rate on the table's step
            const float px = *(const float *)(p + 0x40), pz = *(const float *)(p + 0x48);
            in[0] = LwFull(rate, stockGate);
            in[2] = x.stickYaw;
            LwCallStep(in, want);
            in[0] = f0, in[2] = h0;
            want[0] = px + (want[0] - px) * s;
            want[2] = pz + (want[2] - pz) * s;
            walked = 1;
            ++g_ltRoom.laFrames;
            g_ltRoom.laLocked += x.locked;
            LaNote(g_ltRoom.laItems, &g_ltRoom.laItemN, *(const int *)(p + 0x244));
        }
        if (o.legs >= 0) {
            LaSetLegs(p, x.animState, o.legs);
            ++g_ltRoom.laLegs;
        }
        if (walked && !g_laFirstSaid) {
            g_laFirstSaid = 1;
            Log("omni: lock-on walk: the first step in an attack this session (weapon 0x%02X, %s, clip state %d, legs %s, playback "
                "%.2f, %d Hz, %s gates, step x%.2f, %s step operand: %.0f u/s)", *(const int *)(p + 0x244) & 0xFF,
                x.locked ? "locked on" : "no target", x.animState,
                kLegs[o.legs >= 0 && o.legs <= 10 ? o.legs : LwaIsLower(x.animVar) ? x.animVar : 0], x.play, rate,
                LwGateOwner(), LwStepScaleNow(rate) * o.scale,
                LwStepOperand() == (const float *)0x5C5BF4 ? "the game's" : "another's",
                LwStepSpeed(rate, LwStepScaleNow(rate) * o.scale));  // v3.63.2 LW363: + the operand and the ground speed
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        InterlockedExchange(&g_laFault, 1);
        Log("omni: lock-on walk: attacks: faulted (code %08lX): the game's standstill in attacks for this session", GetExceptionCode());
        LogAnomaly("omni", "the attack walk hook faulted: the game's standstill in attacks for this session");
        return 0;  // (want: the game's copy follows; a walk already written is replaced by it)
    }
    return walked;
}
static __declspec(naked) void hkLwAtk(void)  // jmp from 0x534C2A: edi = P, ebx = the flags block, [esp+0x20] = want
{
    __asm {
        lea eax, [esp + 0x20]
        push eax
        push ebx
        push edi
        call LwAtkFrame
        add esp, 0x0C
        test eax, eax
        jnz walked
        mov edx, [edi + 0x40]      // the stock copy's first two instructions (the rest stays at 0x534C31)
        mov [esp + 0x20], edx
        mov eax, 0x534C31
        jmp eax
    walked:
        mov eax, 0x534C46
        jmp eax
    }
}

// ---------------------------------------------------------------- the Lock-On Walk row (Gameplay > Combat) and the ini
enum { LWM_L, LWM_D0, LWM_D1, LWM_NA, LWM_N };
typedef char LwTextsFit[LWM_N <= 16 ? 1 : -1];  // MSG_V59 + 128 .. 143 (BRIEF_COMMON: w9's ids)
static BYTE g_txtLw[LWM_N][64];
static const BYTE *LwText(int id)
{
    const int i = id - (MSG_V59 + 128);
    return g_txtLw[i >= 0 && i < LWM_N ? i : LWM_NA];
}
static void LwTexts(void)
{
    Encode(g_txtLw[LWM_L], sizeof g_txtLw[0], OLW_COMBAT_LOCK_ON_WALK_L);
    Encode(g_txtLw[LWM_D0], sizeof g_txtLw[0], OLW_COMBAT_LOCK_ON_WALK_VD_OFF);
    Encode(g_txtLw[LWM_D1], sizeof g_txtLw[0], OLW_COMBAT_LOCK_ON_WALK_VD_ON);
    Encode(g_txtLw[LWM_NA], sizeof g_txtLw[0], OLW_NA_GAME);
}
static void LwSetLocked(int v, const char *from)  // under GpLock
{
    const int was = (int)g_lwMode;
    if (v < 0 || v >= LW_MODES) return;
    InterlockedExchange(&g_lwMode, v);
    g_lwUnsaved = 0;
    if (!g_iniFallback && !WritePrivateProfileStringA("Gameplay", "LockOnWalk", kLwName[v], g_iniPath)) {
        g_lwUnsaved = 1;
        Log("omni: LockOnWalk %s (was %s; %s) applies now but could not be saved in SH4Refined.ini (error %lu)", kLwName[v],
            kLwName[was == LW_OFF ? 0 : 1], from, GetLastError());
    } else {
        Log("omni: LockOnWalk %s (was %s; %s)%s", kLwName[v], kLwName[was == LW_OFF ? 0 : 1], from,
            g_lwReady ? "" : " (its hook is not in: no effect)");
    }
}
static int __cdecl LwIn(BYTE *cfg, int count)
{
    int v;
    (void)cfg;
    (void)count;
    if (!g_lwReady) {
        return GreyRowBuzz();  // v3.75 Z: once per press, not every frame of a hold  // the buzzer: nothing to change
    }
    GpLock();
    v = StepValue((int)g_lwMode == LW_OFF ? 0 : 1, LW_MODES);
    if (v >= 0) LwSetLocked(v, "Options");
    GpUnlock();
    return 0;
}
static int __cdecl LwGet(void) { return g_lwReady && g_lwMode != LW_OFF ? 1 : 0; }
static int __cdecl LwDesc(void) { return MSG_V59 + 128 + (!g_lwReady ? LWM_NA : g_lwMode != LW_OFF ? LWM_D1 : LWM_D0); }
static void LwFillRow(DWORD *r)  // gameplay.inc GpBuildPlayer: the Player origin page (layout.inc copies it to Gameplay > Combat)
{
    g_lwIds[0] = MSG_GP0 + GPM_V0 + GP_OHK * GP_VMAX + 0;  // Off / On: One-Hit Kill's value texts (as Item Stacks' row)
    g_lwIds[1] = MSG_GP0 + GPM_V0 + GP_OHK * GP_VMAX + 1;
    FillRow(r, LwIn, LwGet, g_lwIds, LW_MODES, MSG_V59 + 128 + LWM_L, LwDesc);
}
static void LwSnapshot(void) { g_lwSnap = g_lwMode; }                          // OmSnapshot (under GpLock)
static int LwChanged(void) { return g_lwMode != g_lwSnap; }                    // gameplay.inc GpChanged
static int LwRowChanged(void) { return g_snapOn && g_lwMode != g_lwSnap; }     // gameplay.inc GpRowChanged (the Player page)
static void LwDiscard(void)                                                    // OmDiscard (under GpLock)
{
    if (g_lwMode != g_lwSnap) LwSetLocked((int)g_lwSnap, "Options: No at the exit");
}
// The ini texts (an unknown text is logged once per text; [Input] OmniLatch is hidden, [Gameplay] LockOnWalk is the row's)
static int LtReadLatch(const char *buf)
{
    static char s_last[32] = "\x01";
    int known;
    const int v = LtParse(buf, &known);
    if (!known && strcmp(buf, s_last) && LogQuota(&g_ltQBad, 8)) Log("omni: [Input] OmniLatch=%s is not 0 or 1: 1 (Refined's latch rule)", buf);
    strcpy_s(s_last, sizeof s_last, buf);
    return v;
}
static int LwReadKey(const char *buf)
{
    static char s_last[32] = "\x01";
    int known;
    const int v = LwParse(buf, &known);
    if (!known && strcmp(buf, s_last) && LogQuota(&g_ltQBad, 8)) Log("omni: [Gameplay] LockOnWalk=%s is not Off or On: On", buf);
    strcpy_s(s_last, sizeof s_last, buf);
    return v;
}
static int LaReadKey(const char *buf)  // v3.60 CT360: [Gameplay] LockOnWalkAttacks (hidden)
{
    static char s_last[32] = "\x01";
    int known;
    const int v = LwaParse(buf, &known);
    if (!known && strcmp(buf, s_last) && LogQuota(&g_laQBad, 8)) Log("omni: [Gameplay] LockOnWalkAttacks=%s is not 0 or 1: 1 (with the attacks)", buf);
    strcpy_s(s_last, sizeof s_last, buf);
    return v;
}
static void LtReadIni(void)  // OmReadIni
{
    char buf[32];
    GetPrivateProfileStringA("Input", "OmniLatch", "", buf, sizeof buf, g_iniPath);  // v3.59 MERGE: hidden, not in kIniKeys (IniStr gave "")
    g_ltMode = LtReadLatch(buf);
    IniStr("Gameplay", "LockOnWalk", buf, sizeof buf);
    g_lwMode = LwReadKey(buf);
    g_lwSnap = g_lwMode;
    GetPrivateProfileStringA("Gameplay", "LockOnWalkAttacks", "", buf, sizeof buf, g_iniPath);  // v3.60 CT360: hidden, not in kIniKeys
    g_laMode = LaReadKey(buf);
}
static void LtIniReread(void)  // OmIniReread (under GpLock)
{
    char buf[32];
    int v;
    if (g_iniFallback) return;
    GetPrivateProfileStringA("Input", "OmniLatch", "", buf, sizeof buf, g_iniPath);
    v = LtReadLatch(buf);
    if (v != (int)g_ltMode) {
        Log("omni: [Input] OmniLatch read again: %s (was %s)", kLtModeName[v], kLtModeName[g_ltMode == LT_STOCK ? 0 : 1]);
        InterlockedExchange(&g_ltMode, v);
    }
    GetPrivateProfileStringA("Gameplay", "LockOnWalkAttacks", "", buf, sizeof buf, g_iniPath);  // v3.60 CT360
    v = LaReadKey(buf);
    if (v != (g_laMode != 0)) {
        Log("omni: [Gameplay] LockOnWalkAttacks read again: %d (was %d)", v, g_laMode != 0);
        InterlockedExchange(&g_laMode, v);
    }
    if (g_lwUnsaved) return;  // the menu's value stands until it is saved or set again
    GetPrivateProfileStringA("Gameplay", "LockOnWalk", kLwName[g_lwMode == LW_OFF ? 0 : 1], buf, sizeof buf, g_iniPath);
    v = LwReadKey(buf);
    if (v == (g_lwMode == LW_OFF ? LW_OFF : LW_ON)) return;
    Log("omni: [Gameplay] LockOnWalk read again: %s (was %s)", kLwName[v], kLwName[g_lwMode == LW_OFF ? 0 : 1]);
    InterlockedExchange(&g_lwMode, v);
    g_lwSnap = v;  // an outside edit is the new snapshot: "No" at the exit never undoes it
}
static void LtInstall(void)  // OmInstall
{
    static const Site kLatch = { 0x502789, { 0x50, 0xBF, 0x70, 0x1B, 0x0A, 0x01, 0xBE, 0xC0, 0x5A, 0xFD, 0x00, 0xE8, 0xA7, 0xF8,
                                             0xFF, 0xFF }, 16 };  // push eax; mov edi, 10A1B70; mov esi, FD5AC0; call 502040
    static const Site kStep = { 0x534C1D, { 0x8D, 0x54, 0x24, 0x20, 0x8B, 0xF3, 0xE8, 0xF8, 0xF9, 0xFF, 0xFF }, 11 };  // lea edx, [esp+20]; mov esi, ebx; call 534620
    GpPatch one;
    LwTexts();
    if (!SiteOk(&kLatch)) {
        Log("omni: latch: 00502794 (call 00502040) is not the stock code (another mod?): the game's control-direction latch");
    } else {
        GpBranch(&one, 0x502794, 0xE8, hkLtLatch, 5);
        g_ltReady = GpApplyAll(&one, 1, "omni: latch");
    }
    Log("omni: latch: %s (00502794: the control-direction latch 00502040); [Input] OmniLatch %s (%s)", g_ltReady ? "in" : "OFF",
        kLtModeName[g_ltMode == LT_STOCK ? 0 : 1], g_ltMode == LT_STOCK ? "the game's latch; its episodes logged"
        : "with Omni-Directional Movement On or the Shoulder camera's view: let go at 15 degrees of the stick, the rig's look rate "
          "ignored under the Shoulder camera");
    if (!SiteOk(&kStep)) {
        Log("omni: lock-on walk: 00534C23 (call 00534620) is not the stock code (another mod?): the game's ready-stance steps");
    } else {
        GpBranch(&one, 0x534C23, 0xE8, hkLwStep, 5);
        g_lwReady = GpApplyAll(&one, 1, "omni: lock-on walk");
    }
    Log("omni: lock-on walk: %s (00534C23: the ready-stance step 00534620); [Gameplay] LockOnWalk %s (gates %s, step operand %s)",
        g_lwReady ? "in" : "OFF", kLwName[g_lwMode == LW_OFF ? 0 : 1],
        *(volatile const DWORD *)0x534630 == 0x5B7520 ? "the game's 0.9" : "another's (Playable Eileen's rate gate)",
        *(volatile const DWORD *)0x53467A == 0x5C5BF4 ? "the game's 9.1" : "another's");
    if (!g_lwReady && g_lwMode != LW_OFF)
        LogAnomaly("omni", "[Gameplay] LockOnWalk is On but its hook is not in: the game's ready-stance steps");
    {   // v3.60 CT360 L3: the attack's standstill copy (its own set; v3.59's L2 stays whatever happens here)
        static const Site kBranch = { 0x534C10, { 0x83, 0xF8, 0x02, 0x75, 0x15, 0x39, 0xB7, 0x20, 0x02, 0x00, 0x00, 0x75, 0x0D, 0x8D,
                                                  0x54, 0x24, 0x20, 0x8B, 0xF3 }, 19 };  // cmp eax, 2; jne; cmp [edi+220], esi; jne; lea; mov esi, ebx
        static const Site kCopy = { 0x534C28, { 0xEB, 0x1C, 0x8B, 0x57, 0x40, 0x89, 0x54, 0x24, 0x20, 0x8B, 0x47, 0x44, 0x89, 0x44,
                                                0x24, 0x24, 0x8B, 0x4F, 0x48, 0x89, 0x4C, 0x24, 0x28, 0x8B, 0x57, 0x4C, 0x89, 0x54,
                                                0x24, 0x2C }, 30 };  // jmp 534C46; want = pos (4 dwords)
        LwaReset(&g_laMem);
        if (!SiteOk(&kBranch) || !SiteOk(&kCopy)) {
            Log("omni: lock-on walk: attacks: 00534C2A (want = pos) is not the stock code (another mod?): the game's standstill in attacks");
        } else {
            GpBranch(&one, 0x534C2A, 0xE9, hkLwAtk, 7);
            g_laReady = GpApplyAll(&one, 1, "omni: lock-on walk: attacks");
        }
        Log("omni: lock-on walk: attacks: %s (00534C2A: the attack's standstill); [Gameplay] LockOnWalkAttacks %d (%s)",
            g_laReady ? "in" : "OFF", g_laMode != 0, g_laMode ? "walk while swinging / shooting with Lock-On Walk On; charged "
            "swings, stomps, dodges and two-clip swings keep their own motion" : "v3.59's Lock-On Walk only");
        if (!g_laReady && g_lwMode != LW_OFF && g_laMode)
            LogAnomaly("omni", "[Gameplay] LockOnWalkAttacks is 1 but its hook is not in: the game's standstill in attacks");
    }
}
