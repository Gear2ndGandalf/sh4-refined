// menulive.inc: v3.87 M2: the floating menu's living picture (menulive_sim.h has the rules, menu_fwd.h the contract).
// While the menu is up the game is in its own overlay (sub-mode 1, phase 2): its paused step list 0x62BCF0 runs, the world stands and
// is not drawn. Living: 0x62BD08 (the phase table's third entry, data; its one reader is 0x4EF99F in the game frame 0x4EF980) points
// to g_mfList: the same three paused steps, then MfLivingStep = play's nine draw steps. The photo is dropped once (0x55A160).
//   first callback  MfLiveEnter: the pointer, the photo asked to go (this frame still shows it)
//   next tick on    window A round the nine steps, window B from hkDofGrid (dof.inc) to hkHudSparkle (items.inc)
//   the end         MfLiveLeave: that tick still draws, then the pointer goes back
// Every way out gives the pointer and the words back: close, a fault, a device reset, a room change, a load, the dll going. After one
// fault the photo is used until the game is started again. Everything here runs on the game thread, and no other thread of the process
// reads the pointer or the three shown words (NOTES_THREADS387.md: the proof, thread by thread; MfOtherThread and MlLens.other would
// notice the opposite). No code byte is written. No allocation; no file work but the one ini key, once.
#include "menulive_sim.h"

#ifndef ML_VA  // (the test maps the addresses into its own memory)
#define ML_VA(a) ((ULONG_PTR)(a))
#define ML_RUN0(a) ((void(__cdecl *)(void))(ULONG_PTR)(a))()
#define ML_RUN1(a, x) ((void(__cdecl *)(int))(ULONG_PTR)(a))(x)
#define ML_POKE(a, p) Poke((a), (p), 4)
#define ML_GATE (&g_gateTick)   // what Refined's three places in the game's draw callbacks add per draw (sh4windowmod.c hkHauntSofa, ...)
#define ML_CAVES g_hauntCaves   // ... the two of Room 302's hauntings are in
#endif
#ifndef ML_GATE  // (a test that has no 30 Hz gate)
static volatile int g_mlNoGate = 1;
#define ML_GATE (&g_mlNoGate)
#define ML_CAVES 1
#endif
#define ML_PHASE ((volatile int *)ML_VA(0xFD5C20))
#define ML_WORLD ((volatile int *)ML_VA(0xFD5C34))   // the world runs in this frame (the overlays' filter queue and grain)
#define ML_SUB ((volatile int *)ML_VA(0x107BF54))
#define ML_CB ((volatile DWORD *)ML_VA(0x107BF5C))
#define ML_PHOTO ((volatile int *)ML_VA(0x12E3E2C))
#define ML_MODE ((volatile int *)ML_VA(0x1236D4C))
#define ML_PTR ((volatile DWORD *)ML_VA(0x62BD08))   // phase 2's step list
#define ML_STAGE ((volatile DWORD *)ML_VA(0xFD5A90))
#define ML_ROOM ((volatile DWORD *)ML_VA(0xFD5A94))
#define ML_STOCK_LIST 0x62BCF0u

static void __cdecl MfLivingStep(void);
static const DWORD g_mfList[5] = { 0x4EF640u, 0x4EF8F0u, 0x4EF660u, (DWORD)(ULONG_PTR)MfLivingStep, 0u };
static MlLens g_mfL;
static unsigned g_mfStep[ML_NDRAW];           // the nine draw entries as they stood at the opening (Refined's own wrappers included)
static int g_mfKey = -1;                      // [Menu] LivePicture (hidden; 0 = always the photo); -1 = not read yet
static int g_mfLiveFault, g_mfFaultSaid;      // one fault = the photo until the next start
static int g_mfGlowSite, g_mfGlowSaid;
static DWORD g_mfRoomKey, g_mfWhySaid;        // g_mfWhySaid: a bit per reason already in the log
static DWORD g_mfFaultCode;
static void *g_mfFaultAt;
static CamCfg g_mfCam;                        // the camera's settings as last shown
static MlCam g_mfCamRun;                      // v3.88 M: the view runs until it stands
static int g_mfCamHeld;                       // v3.88 M: the CAMF_* a wall cut the last change short with (one log line when the view stands)
static LONGLONG g_mfCost, g_mfCostMax;        // the world's draw in this opening (QueryPerformanceCounter units)
static unsigned g_mfFrames;
static volatile LONG g_mfQLive;
static DWORD g_mfThread;                      // the thread that opened the living picture: the game's
static int g_mfThreadSaid, g_mfOtherSaid;

static int MfFaultNote(EXCEPTION_POINTERS *e)
{
    g_mfFaultCode = e->ExceptionRecord->ExceptionCode;
    g_mfFaultAt = e->ExceptionRecord->ExceptionAddress;
    return EXCEPTION_EXECUTE_HANDLER;
}
// v3.87 THREADS: the guard of the proof: a window opens only on the thread that opened the menu (a TEB read, no lock)
static int MfOtherThread(void)
{
    const DWORD me = GetCurrentThreadId();
    if (me == g_mfThread) return 0;
    if (!InterlockedExchange((volatile LONG *)&g_mfThreadSaid, 1))
        LogAnomaly("floating menu", "thread %lu runs the game's frame, the menu was opened by thread %lu: nothing is shown to it", me, g_mfThread);
    return 1;
}
static DWORD MfRoomKey(void) { return *ML_STAGE << 16 | (*ML_ROOM & 0xFFFF); }
static DWORD MfOwnList(void) { return (DWORD)(ULONG_PTR)g_mfList; }
static int MfListsOk(unsigned *step)
{
    return MlPlayOk((const volatile unsigned *)ML_VA(0x62BC78), (DWORD)(ULONG_PTR)PhaseDrawBegin, (DWORD)(ULONG_PTR)FiPhaseDraw,
                    (DWORD)(ULONG_PTR)PhaseDrawEnd, step);
}
// the pointer: only the value we expect is replaced, and the write is read back
static int MfPtrSet(void)
{
    const DWORD to = MfOwnList();
    if (*ML_PTR == to) return 1;
    return *ML_PTR == ML_STOCK_LIST && ML_POKE(0x62BD08, &to) && *ML_PTR == to;
}
static void MfPtrBack(void)
{
    const DWORD st = ML_STOCK_LIST;
    if (*ML_PTR != MfOwnList()) return;  // not ours (any more): left alone
    if (!ML_POKE(0x62BD08, &st) || *ML_PTR != st) *ML_PTR = st;  // (.data: writable in every start of the game)
}
static void MfDo(int act, const char *why)
{
    if (act & MLA_PTR_BACK) MfPtrBack();
    if (act & MLA_PHOTO) *ML_PHOTO = ML_PHOTO_SHOW;  // the photo of this opening is still in its texture (kept over a device reset too)
    if ((act & MLA_LOST) && LogQuota(&g_mfQLive, 40)) Log("floating menu: the living picture ended early (%s): the photo", why);
    if ((act & MLA_PTR_BACK) && g_mfFrames) {
        LARGE_INTEGER f;
        if (QueryPerformanceFrequency(&f) && f.QuadPart && LogQuota(&g_mfQLive, 40))
            LogV("floating menu: living picture: %u frames, the world's draw %.2f ms on average, %.2f ms at most", g_mfFrames,
                 (double)g_mfCost * 1000.0 / (double)f.QuadPart / g_mfFrames, (double)g_mfCostMax * 1000.0 / (double)f.QuadPart);
        g_mfFrames = 0, g_mfCost = g_mfCostMax = 0;
    }
}
static void MfLiveFault(const char *where)
{
    g_mfLiveFault = 1;
    MfDo(MlDrop(&g_mfL, *ML_PHASE, *ML_SUB), "a fault");
    if (g_mfFaultSaid) return;
    g_mfFaultSaid = 1;
    LogAnomaly("floating menu", "the living picture faulted in %s (code %08lX at %p): the menu shows the photo until the game is started again",
               where, g_mfFaultCode, g_mfFaultAt);
}

// ---------------------------------------------------------------- the contract: may it, in, out
static int MfWhyNow(void)
{
    MlGate g;
    if (g_mfKey < 0) g_mfKey = GetPrivateProfileIntA("Menu", "LivePicture", 1, g_iniPath) != 0;
    memset(&g, 0, sizeof g);
    __try {
        g.key = g_mfKey, g.faulted = g_mfLiveFault, g.initOk = !g_initFaulted;
        g.tickOn = g_qsTickOn, g.dofOn = g_dofOn, g.hudOn = g_spInstalled;
        g.ptrOk = *ML_PTR == ML_STOCK_LIST || (g_mfL.state != ML_OUT && *ML_PTR == MfOwnList());
        g.playOk = MfListsOk(g_mfStep);
        g.pausedOk = MlPausedOk((const volatile unsigned *)ML_VA(ML_STOCK_LIST));
        g.codeOk = MlSame((const volatile unsigned char *)ML_VA(0x55A160), kMlDrop, sizeof kMlDrop);
        g.loading = g_qsLoading != 0, g.mode = *ML_MODE;
        g.hauntOk = ML_CAVES || (*ML_STAGE != 1 && *ML_STAGE != 0x0A);  // (Room 302, as MfCamRefresh)
    } __except (MfFaultNote(GetExceptionInformation())) {
        g.codeOk = 0;
    }
    return MlWhyNot(&g);
}
static int MfLiveWhyNot(void)
{
    const int w = MfWhyNow();
    if (w && !(g_mfWhySaid & 1u << w)) {
        g_mfWhySaid |= 1u << w;
        Log("floating menu: the photo instead of the living picture: %s", kMlWhy[w]);
    }
    return w;
}
static int MfLiveEnter(void)
{
    static int s_ptrSaid;
    if (g_mfL.state == ML_ARMED || g_mfL.state == ML_IN || g_mfL.state == ML_HOLD) return 1;
    if (g_mfL.state != ML_OUT) return 0;  // (still leaving)
    if (MfLiveWhyNot()) return 0;
    if (*ML_PHASE != ML_PAUSE || *ML_SUB != ML_SUB_UP || *ML_PHOTO != ML_PHOTO_SHOW || (MfCbAddr() && *ML_CB != MfCbAddr())) {
        if (LogQuota(&g_mfQLive, 40))
            Log("floating menu: the photo instead of the living picture: the overlay is not up yet (phase %d, sub-mode %d, photo %d)",
                *ML_PHASE, *ML_SUB, *ML_PHOTO);
        return 0;
    }
    __try {
        if (!MfPtrSet()) {
            MfPtrBack();
            if (!s_ptrSaid++) Log("floating menu: the photo instead of the living picture: 0062BD08 could not be written");
            return 0;
        }
        memset(&g_mfL, 0, sizeof g_mfL);
        g_mfL.state = ML_ARMED;
        g_mfRoomKey = MfRoomKey();
        g_mfThread = GetCurrentThreadId();
        g_mfCam = g_cam, g_mfCamRun.run = 0, g_mfCamHeld = 0;
        g_mfFrames = 0, g_mfCost = g_mfCostMax = 0;
        g_mfGlowSite = g_thGridHook && MlGlowSite((const volatile unsigned char *)ML_VA(0x4EFBDC), (const volatile unsigned char *)ML_VA(0x433F00),
                                                  (const volatile unsigned char *)ML_VA(0x4F8DB0), (DWORD)(ULONG_PTR)hkThGrid,
                                                  g_fogGridOn == 1 ? (DWORD)(ULONG_PTR)hkFogGrid : 0u);
        if (!g_mfGlowSite && !g_mfGlowSaid) {
            g_mfGlowSaid = 1;
            Log("floating menu: the living picture has no light glow (%s)", !g_thGridHook ? "the light grid's call 004EFBDC is not SH4 Refined's: "
                "[ScreenEffects] ThermalTrueDepth=0 or another mod" : "the light grid 00433F00 is not stock: another mod?");
        }
        ML_RUN1(0x55A160, 0);  // the photo goes at this frame's end
    } __except (MfFaultNote(GetExceptionInformation())) {
        MfLiveFault("the opening");
        return 0;
    }
    return 1;
}
static void MfCamHeldLog(void)  // v3.88 M: one line a change (or a drag): when the view stands, or the menu closes before
{
    static volatile LONG s_q;
    if (!g_mfCamHeld) return;
    if (LogQuota(&s_q, 60)) CamHeldLog(g_mfCamHeld);
    g_mfCamHeld = 0;
}
static void MfLiveLeave(void)
{
    MfCamHeldLog();
    if (g_mfL.state == ML_OUT) return;
    MfDo(MlLeave(&g_mfL, *ML_PHASE, *ML_SUB), "closed");
}
static void MfLiveDrop(void)  // v3.91.2 MTEXT: the menu goes, the overlay (the game's text) stays: MlGone gives its photo back
{
    MfCamHeldLog();
    if (g_mfL.state != ML_OUT) MfDo(MlDrop(&g_mfL, *ML_PHASE, *ML_SUB), "closed over the game's text");
}
static void MfLiveGone(void)  // DllMain's DLL_PROCESS_DETACH: the game must not keep a pointer into this dll
{
    __try {
        g_mfFrames = 0;  // no log line here: at process exit another thread may have died with the log's lock
        MfDo(MlDrop(&g_mfL, *ML_PHASE, *ML_SUB) & ~MLA_PHOTO, "the dll goes");
        MfPtrBack();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
static void MfDeviceReset(void)  // dof.inc DofBeforeReset: no tick runs until the device is back; the next one goes on
{
    if (g_mfL.state != ML_OUT) MfDo(MlReset(&g_mfL), "a device reset");
}
static int MfLive(void) { return g_mfL.state != ML_OUT && MlIsLive(&g_mfL, *ML_PHASE); }
static int MfStands(void) { return g_mfL.state != ML_OUT && MlIsStanding(&g_mfL, *ML_PHASE); }
static int MfPhase(void) { return MlTruePhase(&g_mfL, *ML_PHASE); }
static int MfKeepRate(void) { return MfOpen() && !g_mfLiveFault; }

static void MfRepair(void)  // the first line of QsTick (0x4EF982, before the game reads the step list)
{
    unsigned step[ML_NDRAW];
    MlNow n;
    const char *why = "the menu is not up any more";
    if (MlRepairWords(&g_mfL)) {
        static int s_said;
        if (!s_said++) LogAnomaly("floating menu", "a window of the living picture was still open at the next tick: the game's words are back (logged once)");
        g_mfL.other = 0;  // (the game has gone on since: a word it wrote itself is no news)
    }
    if (g_mfL.other) {  // kept as they wrote it (MlBack)
        g_mfL.other = 0;
        if (!g_mfOtherSaid++) LogAnomaly("floating menu", "somebody else wrote a word of the game that was being shown changed: theirs stays (logged once)");
    }
    if (g_mfL.state == ML_OUT) return;
    n.phase = *ML_PHASE, n.sub = *ML_SUB, n.photo = *ML_PHOTO;
    n.valid = 1;
    if (*ML_MODE != 6 || g_qsLoading) n.valid = 0, why = "a load, or the game left play";
    else if (MfRoomKey() != g_mfRoomKey) n.valid = 0, why = "the room changed";
    else if (MfCbAddr() && *ML_CB != MfCbAddr()) n.valid = 0, why = "another overlay is up";
    else if (*ML_PTR != (g_mfL.state == ML_HOLD || g_mfL.state == ML_LAST ? ML_STOCK_LIST : MfOwnList())) n.valid = 0, why = "0062BD08 was changed: another mod?";
    else if (!MfListsOk(step) || memcmp(step, g_mfStep, sizeof step)) n.valid = 0, why = "the game's play list was changed: another mod?";
    {
        const int act = MlTick(&g_mfL, &n);
        MfDo(act, why);
        if ((act & MLA_PTR_SET) && !MfPtrSet()) MfDo(MlDrop(&g_mfL, n.phase, n.sub) | MLA_LOST, "0062BD08 could not be written after a device reset");
    }
}

// ---------------------------------------------------------------- the camera's rows: the view follows while the world stands
// The rig's last matrix goes through 0x4F7080 again (camera.inc CamFilter works the view out), step 4EF7C0 shows it in this
// frame. After a change until the view stands (menulive_sim.h MlCam; v3.88 M: it was one second), never in Room 302 or a scripted view.
// v3.88 M: a new Side or Distance that a wall cuts short is said once a change; the row goes on showing the setting.
static void MfCamRefresh(void)
{
    const DWORD now = GetTickCount(), stage = *ML_STAGE;
    int asked = 0;
#ifdef EDE_HOOKS
    if (g_edeOn) {                             // v3.111.0 EDITOR E3: the free camera
        EdeView();
        return;
    }
#endif
    if (memcmp(&g_mfCam, &g_cam, sizeof g_cam)) {
        asked = (g_mfCam.side != g_cam.side ? CAMF_SIDE : 0) | (g_mfCam.dist != g_cam.dist ? CAMF_BOOM : 0);
        g_mfCam = g_cam, MlCamStart(&g_mfCamRun, now);
    }
    if (!g_mfCamRun.run) return;
    if (!MlCamGo(&g_mfCamRun, now)) {
        MfCamHeldLog();
        return;
    }
    if (!g_camHooked || g_camFault || g_camLastM != (const float *)0x10843B0 || stage == 1 || stage == 0x0A) return;
    if (g_camLastFov > 0.0f) CamFovC(g_camLastFov);
    g_camHeld = 0;
    ML_RUN1(0x4F7080, 0x10843B0);
    MlCamSeen(&g_mfCamRun, g_camMat, now);
    if (asked) {
        g_mfCamHeld = g_camHeld & asked;
        if (g_mfCamHeld) MfSay("A wall is in the way here");
    }
}

// ---------------------------------------------------------------- window A: the fourth step of our paused list
// Three draw callbacks of the game count time while they draw, which no pause ever does: the picture haunting 0x549910 (its fade, by
// a random roll; at the end its state changes and sound C360 plays), the bloody sofa 0x54A6B0 (its fade, then its state) and a placed
// candle's flame 0x53FCDA. Refined's places there add g_gateTick: 0 while the world stands. Its other readers run in the tick.
static void MfNineSteps(void)
{
    const int gate = *ML_GATE;
    int i;
    *ML_GATE = 0;
    __try {
        MfCamRefresh();
        for (i = 0; i < ML_NDRAW; ++i) ML_RUN0(g_mfStep[i]);
    } __finally {
        *ML_GATE = gate;
        if (g_mfStep[ML_S_WORLD] == (DWORD)(ULONG_PTR)PhaseDrawBegin) SmoothRestore();  // [Window] EntityGate: PhaseDrawEnd's half
    }
}
static void __cdecl MfLivingStep(void)
{
    LARGE_INTEGER a, b;
    int ok = 0;
    if (g_mfL.state == ML_OUT || MfOtherThread()) return;
    if (!MlAIn(&g_mfL, ML_PHASE, *ML_PHOTO)) return;  // (the photo's frame, or a list left behind: the three paused steps as stock)
    QueryPerformanceCounter(&a);
    __try {
        __try {
            MfNineSteps();
            ok = 1;
        } __finally {
            MlAOut(&g_mfL, ok);
        }
    } __except (MfFaultNote(GetExceptionInformation())) {
        ok = 0;
    }
    if (!ok) {
        WORD cw;
        __asm {  // the game's float code may have been cut off with values on the x87 stack: empty again, the game's own control word stays
            fnstcw cw
            fninit
            fldcw cw
        }
        MfLiveFault("the world's draw");
        __try {  // a draw step may have left another render target: the menu's frame needs the back buffer
            void *dev = DEV;
            if (dev && !FxOnBackBuffer(dev) && MlSame((const volatile unsigned char *)ML_VA(0x403780), kMlTarget, sizeof kMlTarget))
                ML_RUN0(0x403780);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        return;
    }
    QueryPerformanceCounter(&b);
    b.QuadPart -= a.QuadPart;
    ++g_mfFrames, g_mfCost += b.QuadPart;
    if (b.QuadPart > g_mfCostMax) g_mfCostMax = b.QuadPart;
}

// ---------------------------------------------------------------- window B and the glow
static void __cdecl MfOverlaysIn(void)  // dof.inc hkDofGrid (0x4EFBCA), its first call
{
    if (g_mfL.state == ML_OUT || MfOtherThread()) return;
    MlBIn(&g_mfL, ML_PHASE, ML_WORLD);
}
static void __cdecl MfOverlaysOut(void)  // items.inc hkHudSparkle (0x4EFBFD), right after SparkleFrame
{
    if (g_mfL.state == ML_OUT) return;
    MfDo(MlBOut(&g_mfL, ML_PHASE, *ML_SUB), "closed");
}
static void MfGlowIn(void)  // screenfx.inc hkThGrid, right before the light grid 0x433F00
{
    if (g_mfL.state != ML_OUT) MlGlowIn(&g_mfL, ML_SUB, g_mfGlowSite);
}
static void MfGlowOut(void) { MlGlowOut(&g_mfL); }
