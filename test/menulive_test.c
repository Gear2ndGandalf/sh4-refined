// menulive_test.c: v3.87 M2: the native test of src\menulive.inc and src\menulive_sim.h (the floating menu's living picture).
// The shipping code runs here as it is: its addresses are mapped into a block that holds the stock exe's sections (bytes and lists
// checked on the way), its game calls into a small model of the game's frame (order from SH4Decomp: 0x4EF980, 0x4F9110, 0x4EFBC0,
// 0x55AE20, 0x55ABF0). Never touches a running game.
// Usage: out\menulive_test.exe [path of the stock sh4.exe] (default SH4Decomp orig\sh4.exe)
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>

static int g_n, g_bad;
static char g_ctx[200];
static void Bad(int line, const char *what) { if (++g_bad <= 40) printf("BAD line %d [%s]: %s\n", line, g_ctx, what); }
#define CHECK(c) (++g_n, (c) ? (void)0 : Bad(__LINE__, #c))

// ---------------------------------------------------------------- the mod's side, as stubs
typedef struct { float dist, side; int on; } CamCfg;
static CamCfg g_cam;
static int g_camHooked = 1, g_camFault, g_dofOn = 1, g_qsTickOn = 1, g_spInstalled = 1, g_qsLoading, g_initFaulted, g_thGridHook = 1, g_fogGridOn = -1;
static const float *g_camLastM = (const float *)0x10843B0;
static float g_camLastFov = 0.7f;
enum { CAMF_SIDE = 16, CAMF_BOOM = 32 };  // camera_sim.h (v3.88 M)
static int g_camHeld, g_stubHeld, g_heldLog, g_says; static float g_camMat[16], g_camGoal, g_camEase; static char g_said[64];
static void CamHeldLog(int h) { g_heldLog = g_heldLog * 100 + h; }
static void MfSay(const char *t) { ++g_says; strcpy_s(g_said, sizeof g_said, t); }
static char g_iniPath[8] = "none";
static volatile int g_gateTick = 1;
static int g_hauntCaves = 1, g_logVs;
static int g_logs, g_anoms, g_camFov, g_smoothBack, g_onBB = 1, g_target, g_stubOpen, g_pokeFail, g_pokes;
static DWORD g_stubCb;
static void Log(const char *f, ...) { (void)f; ++g_logs; }
static void LogV(const char *f, ...) { (void)f; ++g_logVs; }
static void LogAnomaly(const char *a, const char *f, ...) { (void)a; (void)f; ++g_anoms; }
static int LogQuota(volatile LONG *n, LONG m) { return InterlockedIncrement(n) <= m; }
static void CamFovC(float f) { (void)f; ++g_camFov; }
static volatile int g_who;  // (different bodies: the linker folds equal functions into one address)
static void __cdecl PhaseDrawBegin(void) { g_who = 1; }
static void __cdecl PhaseDrawEnd(void) { g_who = 2; }
static void __cdecl FiPhaseDraw(void) { g_who = 3; }
static void __cdecl hkThGrid(void) { g_who = 4; }
static void __cdecl hkFogGrid(void) { g_who = 5; }
static void SmoothRestore(void) { ++g_smoothBack; }
static int FxOnBackBuffer(void *d) { (void)d; return g_onBB; }
#define DEV ((void *)1)
static int MfOpen(void) { return g_stubOpen; }
static DWORD MfCbAddr(void) { return g_stubCb; }

static BYTE *g_mem;
#define MEM_LO 0x400000u
#define MEM_SIZE 0xFE0000u
#define ML_VA(a) ((ULONG_PTR)(g_mem + ((DWORD)(a) - MEM_LO)))
static void RunAt(DWORD a);
static void RunAt1(DWORD a, DWORD x);
static int PokeAt(DWORD a, const DWORD *p)
{
    ++g_pokes;
    if (g_pokeFail) return 0;
    *(DWORD *)ML_VA(a) = *p;
    return 1;
}
static double g_clk; static int g_clkOn;  // v3.88 M: a clock of the test's own, for the view that settles
static DWORD TestTick(void) { return g_clkOn ? (DWORD)g_clk : GetTickCount(); }
#define GetTickCount TestTick
#define ML_RUN0(a) RunAt(a)
#define ML_RUN1(a, x) RunAt1((a), (DWORD)(x))
#define ML_POKE(a, p) PokeAt((a), (p))
#define ML_GATE (&g_gateTick)
#define ML_CAVES g_hauntCaves
#include "..\src\menulive.inc"
#include <float.h>                 // (_finite)
#include "..\src\thermal_sim.h"  // v3.88 G: ThCopyDrawnNow ...
#include "..\src\post_sim.h"     // ... PpSceneOn, LnHolds: the scene pass in each frame of the model
#include "..\src\fog_sim.h"      // ... and the fog's gate and strength

// ---------------------------------------------------------------- the game's side: one frame
#define CB_OURS 0x71000000u
static int sPhase, sWorld, sSub;      // what the game itself wrote last (the truth outside the windows)
static int gStart, gClose, gCloseLate, gOpenTick, gLiveSaid = -1, gFirstCb;
static int gFault, gFaultGlow, gNoOut, gTwiceIn, gForeignPhase, gCount[16], gCam, gDrops;
static int gPicFade, gPicState, gPicSound, gSofaFade, gSofaState, gFpuLeft;  // the two hauntings that count in their draw callbacks
static int gPic, gBlack, gWorldFrames, gPhotoFrames, gClock, gGlow, gLiveFrames, gStandsLast;
enum { P_NONE, P_PHOTO, P_WORLD };
// v3.88 G: the fog (fog.inc FogFrame at 0x4EFBCA, after window B opened) and the scene pass (0x4EFBFD, before it closes) as they see a frame
static FogGateMem gFogM = FOG_GATE_MEM0;
static float gFogK, gFogCut;
static int gFogDrawn, gPostDrawn, gFogOverPhoto, gPostOverPhoto, gFogWorld, gFogThin, gPostWorld;
static long gFrameNo, gBackFrame = -1;
static void FogFrameHere(void)
{
    const int gate = FogGate(FOG_THICK, 1, *ML_PHASE, 1, 0, 1, 0, 0);
    FogGateStep(&gFogM, gate, 0, *ML_PHASE, 1.0f / 60.0f, &gFogK, &gFogCut);
    gFogDrawn = FogFrameDraws(gFogK, 1, 1, 0, gate);
    CHECK(FogGateWants(gate));
}
static void PostFrameHere(void)
{
    gPostDrawn = PpSceneOn(*ML_PHASE, 0, ThCopyDrawnNow(*ML_PHOTO, gBackFrame, gFrameNo),
                           *ML_SUB == 1 && g_stubOpen && *ML_CB == MfCbAddr());
}
static void SetPhase(int v) { *ML_PHASE = sPhase = v; }
static void SetWorld(int v) { *ML_WORLD = sWorld = v; }
static void SetSub(int v) { *ML_SUB = sSub = v; }
static int Truth(void) { return *ML_PHASE == sPhase && *ML_WORLD == sWorld && *ML_SUB == sSub; }
static int StepIndex(DWORD a)
{
    int i, n = 0;
    for (i = 0; i < 16; ++i) {
        if (!kMlPlay[i].draw) continue;
        if (kMlPlay[i].va == a) return n;
        ++n;
    }
    if (a == (DWORD)(ULONG_PTR)PhaseDrawBegin) return ML_S_WORLD;
    return a == (DWORD)(ULONG_PTR)FiPhaseDraw ? ML_S_ACTORS : -1;
}
// 0x549910 / 0x54A6B0 behind Refined's three places (hkHauntPicInc, hkHauntPicDec, hkHauntSofa): the roll always hits here
static void HauntDraw(void)
{
    if (gPicState == 2) {
        gPicFade += g_gateTick;
        if (gPicFade >= 0x40) gPicState = 3;
    } else if (gPicState == 3) {
        gPicFade -= g_gateTick;
        if (gPicFade <= 0) ++gPicSound, gPicState = 2;
    }
    if (gSofaState == 1 && (gSofaFade += g_gateTick) >= 0x80) gSofaState = 2;
}
static WORD FpuTags(void)  // FFFF = the x87 stack is empty
{
    DWORD env[7];
    __asm {
        fnstenv env
        fldenv env
    }
    return (WORD)env[2];
}
static void RunAt(DWORD a)
{
    const int k = StepIndex(a);
    if (a == 0x403780) { ++g_target; return; }
    if (k >= 0) {
        CHECK(*ML_PHASE == 0);                                  // every draw step sees play
        CHECK(*ML_WORLD == sWorld && *ML_SUB == sSub);          // ... and nothing else is changed
        CHECK(MfPhase() == sPhase);
        ++gCount[k];
        CHECK(g_gateTick == (sPhase == 0));                     // while the world stands nothing that draws may count time
        if (k == ML_S_ACTORS) HauntDraw();
        if (gFault == k + 1) {
            if (gFpuLeft) __asm {                               // float code cut off half way: three values stay on the x87 stack
                fld1
                fld1
                fld1
            }
            RaiseException(0xE0000001, 0, 0, NULL);
        }
        if (k == ML_NDRAW - 1) gPic = P_WORLD;
        return;
    }
    CHECK(Truth());                                             // a step that ticks sees the truth
    CHECK(g_gateTick == 1);
    if (a == 0x4EF870) SetWorld(1);
}
static float gCamK = 1.0f;
static void RunAt1(DWORD a, DWORD x)
{
    if (a == 0x55A160) {
        if (gFault == 100) RaiseException(0xE0000001, 0, 0, NULL);
        if (x == 0) *ML_PHOTO = 3, ++gDrops;
        else if (*ML_PHOTO == 0) *ML_PHOTO = 1;
    } else if (a == 0x4F7080) {
        CHECK(*ML_PHASE == 0 && x == 0x10843B0);
        ++gCam;
        g_camEase += (g_camGoal - g_camEase) * gCamK, g_camMat[14] = g_camEase, g_camHeld = g_stubHeld;  // the rig eases towards what was asked
        if (gFault == 101) RaiseException(0xE0000001, 0, 0, NULL);
    } else CHECK(!"an unknown call");
}
static void GameClose(void) { SetSub(8), *ML_PHOTO = 3; }       // 0x4F8E60
static void CloseNow(void)
{
    if (gCloseLate) GameClose(), MfLiveLeave();
    else MfLiveLeave(), GameClose();
    MfLiveLeave();  // twice is allowed
    g_stubOpen = 0;
}
static void SubTick(void)  // 0x4F9110
{
    if (gStart == 1) { *ML_PHOTO = 1, gStart = 2; return; }
    if (gStart == 2) { SetSub(1), SetPhase(2), *ML_CB = CB_OURS, gStart = 0, gFirstCb = 1; }
    if (sSub == 8) { SetPhase(0), SetSub(0), *ML_CB = 0; return; }
    if (sSub == 1 && *ML_CB == CB_OURS) {
        if (gFirstCb) gFirstCb = 0, gLiveSaid = MfLiveEnter();
        if (gClose == 1) gClose = 0, CloseNow();
    }
}
static void Glow(void)  // screenfx.inc hkThGrid
{
    __try {
        __try {
            MfGlowIn();
            if (*ML_SUB == 0) ++gGlow;
            if (gFaultGlow) RaiseException(0xE0000001, 0, 0, NULL);
        } __finally {
            MfGlowOut();
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
static void Frame(int reset)
{
    DWORD *list;
    int i, faultedBefore = g_mfLiveFault, wantB;
    if (reset) {
        MfDeviceReset();
        CHECK(*ML_PTR == ML_STOCK_LIST || *ML_PTR != MfOwnList());
        CHECK(Truth());
    }
    gPic = P_NONE;
    if (*ML_PHOTO == 1) *ML_PHOTO = 2;                           // 0x55AE20
    if (*ML_PHOTO == 2) gPic = P_PHOTO;
    ++gFrameNo, gFogDrawn = gPostDrawn = 0;
    if (gPic == P_PHOTO) gBackFrame = gFrameNo;                  // screenfx.inc FxBackdropFrame
    SetWorld(0);                                                 // 0x4EFB80 clears FD5C30..3F
    if (*ML_MODE == 6) {
        MfRepair();                                              // QsTick's first line
        CHECK(Truth());                                          // whatever happened before: the game's words
        CHECK(MfPhase() == sPhase);
        if (sPhase != 2) CHECK(!MfStands() && !MfLive());
        if (sPhase == 2 && sSub == 8 && gStandsLast) CHECK(MfStands() && !MfLive());  // the last half tick still stands
        if (gClose == 2 && sSub == 1) gClose = 0, CloseNow();    // M1's MfTick
        SubTick();
        CHECK(Truth());
        if (sPhase == 2) CHECK(*ML_PTR == ML_STOCK_LIST || *ML_PTR == MfOwnList());
        if (sPhase == 0) list = (DWORD *)ML_VA(0x62BC78);
        else list = *ML_PTR == MfOwnList() ? (DWORD *)g_mfList : (DWORD *)ML_VA(*ML_PTR);
        for (i = 0; list[i]; ++i) {
            if (list[i] == (DWORD)(ULONG_PTR)MfLivingStep) MfLivingStep();
            else RunAt(list[i]);
            CHECK(Truth());
        }
        if (*ML_WORLD) ++gClock;                                 // the play clock
        // 0x4EFBC0: the overlays
        wantB = sPhase == 2 && gPic == P_WORLD;
        MfOverlaysIn();
        if (gTwiceIn) MfOverlaysIn();
        CHECK(MfPhase() == sPhase && MfLive() == (sPhase == 2 && MlDraws(g_mfL.state)));
        if (wantB) CHECK(*ML_PHASE == 0 && *ML_WORLD == 1 && MfStands() && MfLive());
        else CHECK(Truth());
        CHECK(*ML_SUB == sSub);
        FogFrameHere();
        Glow();
        CHECK(*ML_SUB == sSub);                                  // the glow's word is back at once
        if (wantB) ++gLiveFrames;
        if (gForeignPhase) *ML_PHASE = 1, sPhase = 1, gForeignPhase = 0;
        PostFrameHere();
        if (gPic == P_PHOTO) gFogOverPhoto += gFogDrawn, gPostOverPhoto += gPostDrawn;
        if (gPic == P_WORLD) gFogWorld += gFogDrawn, gFogThin += gFogK < 1.0f, gPostWorld += gPostDrawn;
        gStandsLast = MfStands();
        if (!gNoOut) {
            MfOverlaysOut();
            CHECK(Truth());                                      // the HUD, the text and later: the truth
            MfOverlaysOut();                                     // an Out without an In
            CHECK(Truth());
            CHECK((*ML_PTR == MfOwnList()) == (g_mfL.state == ML_ARMED || g_mfL.state == ML_IN));
        }
    }
    if (gPic == P_WORLD) ++gWorldFrames;
    if (gPic == P_PHOTO) ++gPhotoFrames;
    if (gPic == P_NONE && *ML_MODE == 6 && faultedBefore == g_mfLiveFault) ++gBlack;
    if (*ML_PHOTO == 3) *ML_PHOTO = 0;                           // 0x55ABF0
}
static void Frames(int n) { while (n-- > 0) Frame(0); }
static void Fresh(void)
{
    memset(&g_mfL, 0, sizeof g_mfL);
    g_mfThreadSaid = g_mfOtherSaid = 0, g_logVs = 0, g_hauntCaves = 1, g_gateTick = 1;
    gPicFade = gPicState = gPicSound = gSofaFade = gSofaState = gFpuLeft = 0;
    g_mfKey = 1, g_mfLiveFault = g_mfFaultSaid = g_mfGlowSaid = 0, g_mfWhySaid = 0, g_mfQLive = 0;
    g_logs = g_anoms = g_smoothBack = g_target = g_pokeFail = g_pokes = g_camFov = 0, g_onBB = 1, g_qsLoading = 0;
    gStart = gClose = gCloseLate = gFirstCb = gFault = gFaultGlow = gNoOut = gTwiceIn = gForeignPhase = gCam = gDrops = 0;
    gBlack = gWorldFrames = gPhotoFrames = gClock = gGlow = gLiveFrames = gStandsLast = 0, gLiveSaid = -1;
    memset(gCount, 0, sizeof gCount);
    g_stubCb = CB_OURS, g_stubOpen = 0;
    SetPhase(0), SetWorld(0), SetSub(0);
    *ML_CB = 0, *ML_PHOTO = 0, *ML_MODE = 6, *ML_PTR = ML_STOCK_LIST, *ML_STAGE = 2, *ML_ROOM = 5;
    Frames(2);
    gClock = gWorldFrames = 0;
}
static void Open(void) { gStart = 1, g_stubOpen = 1; Frame(0); }  // T: the world still runs, the photo is taken at its end
static void Closed(void)
{
    CHECK(Truth() && *ML_PTR == ML_STOCK_LIST && g_mfL.state == ML_OUT);
    CHECK(!MfLive() && !MfStands() && MfPhase() == *ML_PHASE);
}

// ---------------------------------------------------------------- the tests
// v3.88 G: opened and closed in every way: nothing over the photo, the full fog and one scene pass in every picture of the world
static void TestOverPhoto(void)
{
    int living, late, n, round;
    strcpy_s(g_ctx, sizeof g_ctx, "nothing twice over the photo");
    for (living = 0; living < 2; ++living)
        for (late = 0; late < 2; ++late)
            for (n = 0; n < 40; n += 1 + n / 2) {
                Fresh();
                if (!living) g_hauntCaves = 0, *ML_STAGE = 1;  // (the photo kept)
                gFogOverPhoto = gPostOverPhoto = gFogWorld = gFogThin = gPostWorld = gWorldFrames = gPhotoFrames = 0;
                for (round = 0; round < 3; ++round) {
                    Open();
                    Frames(1 + n);
                    gCloseLate = late, gClose = 1;
                    Frames(4);
                }
                CHECK(gLiveSaid == living && gPhotoFrames >= 3 && gWorldFrames >= 6);
                CHECK(gFogOverPhoto == 0);
                CHECK(gPostOverPhoto == 0);
                CHECK(gFogThin == 0 && gFogWorld == gWorldFrames && gPostWorld == gWorldFrames);
                Closed();
            }
}
static void TestExe(void)
{
    unsigned step[ML_NDRAW];
    int i, n = 0;
    BYTE b[53];
    DWORD rel;
    BYTE grid[53];
    strcpy_s(g_ctx, sizeof g_ctx, "the stock exe");
    CHECK(*(DWORD *)ML_VA(0x62BD00) == 0x62BC78 && *(DWORD *)ML_VA(0x62BD08) == ML_STOCK_LIST && *(DWORD *)ML_VA(0x62BD0C) == 0);
    CHECK(MlPausedOk((unsigned *)ML_VA(0x62BCF0)));
    CHECK(MlPlayOk((unsigned *)ML_VA(0x62BC78), 0, 0, 0, step));
    for (i = 0; i < 16; ++i)
        if (kMlPlay[i].draw) CHECK(step[n++] == kMlPlay[i].va);
    CHECK(n == ML_NDRAW);
    CHECK(MlSame((BYTE *)ML_VA(0x55A160), kMlDrop, sizeof kMlDrop) && MlSame((BYTE *)ML_VA(0x403780), kMlTarget, sizeof kMlTarget));
    memcpy(grid, (void *)ML_VA(0x433F00), 53);                      // (the stock bytes come from the exe, not from the source)
    CHECK(StockHashOk(grid, ML_GRID_LEN, ML_GRID_MD5) && grid[ML_GRID_TAIL] == 0xE9 && !memcmp((void *)ML_VA(0x4F8DB0), kMlAsk, 14));
    CHECK(MlRel32((BYTE *)ML_VA(0x4EFBDC), 0x4EFBDC) == 0x433F00 && MlRel32((BYTE *)ML_VA(0x433F2E), 0x433F2E) == 0x433C70);
    CHECK(MlRel32((BYTE *)ML_VA(0x433F00), 0x433F00) == 0x4F8DB0);  // the grid's first question is "is a menu up?"
    for (i = 0, n = 0; i < 0x1B5290; ++i)  // the pointer's table has one reader, in the game frame, after QsTick's place
        if (*(DWORD *)(g_mem + 0x1000 + i) == 0x62BD00) ++n, CHECK(MEM_LO + 0x1000 + i > 0x4EF98C && MEM_LO + 0x1000 + i < 0x4EF9B0);
    CHECK(n == 1);
    for (i = 0, n = 0; i < 0x1B5290; ++i) n += *(DWORD *)(g_mem + 0x1000 + i) == 0x62BD08;
    CHECK(n == 0);
    // the glow's place: ours at the call; stock, ours or a foreign jump inside
    rel = (DWORD)(ULONG_PTR)hkThGrid - (0x4EFBDC + 5);
    b[0] = 0xE8, memcpy(b + 1, &rel, 4);
#define SITE(c, g, a, fog) MlGlowSite((c), (g), (a), (DWORD)(ULONG_PTR)hkThGrid, (fog))
    CHECK(!SITE((BYTE *)ML_VA(0x4EFBDC), grid, kMlAsk, 0));      // not our call: no glow
    memcpy((void *)ML_VA(0x4EFBDC), b, 5);
    CHECK(SITE((BYTE *)ML_VA(0x4EFBDC), grid, kMlAsk, 0));
    for (i = 0; i < 53; ++i) {                                      // any other byte changed: no glow
        memcpy(b, grid, 53), b[i] ^= 0x40;
        CHECK(!SITE((BYTE *)ML_VA(0x4EFBDC), b, kMlAsk, 0));
    }
    for (i = 0; i < 14; ++i) {
        memcpy(b, kMlAsk, 14), b[i] ^= 1;
        CHECK(!SITE((BYTE *)ML_VA(0x4EFBDC), grid, b, 0));
    }
    memcpy(b, grid, 53);
    rel = (DWORD)(ULONG_PTR)hkFogGrid - (0x433F2E + 5), memcpy(b + 47, &rel, 4);
    CHECK(SITE((BYTE *)ML_VA(0x4EFBDC), b, kMlAsk, (DWORD)(ULONG_PTR)hkFogGrid) && !SITE((BYTE *)ML_VA(0x4EFBDC), b, kMlAsk, 0));
}
static void TestGate(void)
{
    MlGate g, k = { 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 6, 1 };
    unsigned list[16], step[ML_NDRAW];
    int i, *f = (int *)&g;
    strcpy_s(g_ctx, sizeof g_ctx, "the opening's conditions");
    CHECK(MlWhyNot(&k) == MLW_OK);
    for (i = 0; i < (int)(sizeof g / sizeof(int)); ++i) {  // each one alone refuses, with its own reason
        g = k, f[i] = i == 11 ? 5 : !f[i];
        CHECK(MlWhyNot(&g) == i + 1 && kMlWhy[i + 1][0]);
    }
    CHECK(i + 1 == MLW_N);
    for (i = 0; i < 16; ++i) {
        memcpy(list, (void *)ML_VA(0x62BC78), 64), list[i] ^= 0x10;
        CHECK(!MlPlayOk(list, 7, 8, 14, step));
    }
    memcpy(list, (void *)ML_VA(0x62BC78), 64);
    list[7] = 0x1007, list[8] = 0x1008, list[14] = 0x1014;
    CHECK(MlPlayOk(list, 0x1007, 0x1008, 0x1014, step) && step[ML_S_WORLD] == 0x1007 && step[ML_S_ACTORS] == 0x1008 && step[8] == 0x4F09E0);
    CHECK(!MlPlayOk(list, 0, 0x1008, 0x1014, step) && !MlPlayOk(list, 0x1008, 0x1007, 0x1014, step));
    list[7] = 0x1008;
    CHECK(!MlPlayOk(list, 0x1007, 0x1008, 0x1014, step));  // ours in the wrong place
}
static void TestWords(void)  // every state x phase x photo x ran x sub-mode: what each window shows
{
    int st, ph, pic, ran, sub, site;
    strcpy_s(g_ctx, sizeof g_ctx, "the words");
    for (st = 0; st < ML_STATES; ++st)
        for (ph = 0; ph < 4; ++ph)
            for (pic = 0; pic < 4; ++pic)
                for (ran = 0; ran < 2; ++ran)
                    for (sub = -1; sub < 10; ++sub)
                        for (site = 0; site < 2; ++site) {
                            MlLens l;
                            volatile int phase = ph, world = 0, s = sub;
                            const int draws = (st == ML_IN || st == ML_LEAVING) && ph == 2;
                            memset(&l, 0, sizeof l);
                            l.state = st;
                            CHECK(MlAIn(&l, &phase, pic) == (draws && pic != 2));
                            CHECK(phase == (draws && pic != 2 ? 0 : ph) && world == 0 && s == sub && MlTruePhase(&l, phase) == ph);
                            CHECK(MlIsStanding(&l, phase) == (st != ML_OUT && ph == 2) && MlIsLive(&l, phase) == draws);
                            MlAOut(&l, ran);
                            CHECK(phase == ph && l.ran == ran);
                            CHECK(MlBIn(&l, &phase, &world) == (draws && ran));
                            CHECK(phase == (draws && ran ? 0 : ph) && world == (draws && ran) && s == sub && MlTruePhase(&l, phase) == ph);
                            MlGlowIn(&l, &s, site);
                            CHECK(s == (draws && ran && site && (sub == 1 || sub == 8) ? 0 : sub));
                            MlGlowOut(&l);
                            CHECK(s == sub);
                            if (site) MlGlowIn(&l, &s, 1);  // left open: the repair and the end put all three back
                            if (sub & 1) MlBOut(&l, &phase, s);
                            else MlRepairWords(&l);
                            CHECK(phase == ph && world == 0 && s == sub && MlRepairWords(&l) == 0);
                        }
}
static void TestClosed(void)  // the menu never opened: nothing is read differently, nothing is written
{
    BYTE *copy = (BYTE *)malloc(MEM_SIZE);
    int ph, i;
    Fresh();
    strcpy_s(g_ctx, sizeof g_ctx, "the menu closed");
    for (ph = -1; ph < 5; ++ph) {
        *ML_PHASE = ph, *ML_WORLD = ph & 1, *ML_SUB = ph;
        memcpy(copy, g_mem, MEM_SIZE);
        for (i = 0; i < 3; ++i) {
            CHECK(MfPhase() == ph && !MfLive() && !MfStands() && !MfKeepRate());
            MfRepair(), MfOverlaysIn();
            CHECK(MfPhase() == ph && *ML_PHASE == ph && !MfLive() && !MfStands());
            MfGlowIn(), MfGlowOut(), MfOverlaysOut(), MfLiveLeave(), MfDeviceReset(), MfLivingStep(), MfLiveGone();
        }
        CHECK(!memcmp(copy, g_mem, MEM_SIZE));
    }
    CHECK(g_logs == 0 && g_anoms == 0 && g_pokes == 0);
    free(copy);
}
static void TestPlain(void)  // open, stay, close: from the callback and from the tick, leave before and after the game's close
{
    int how, late, stay, thermal, again;
    for (how = 1; how <= 2; ++how)
        for (late = 0; late < 2; ++late)
            for (thermal = 0; thermal < 2; ++thermal)
                for (stay = 0; stay < 6; ++stay) {
                    Fresh();
                    g_thGridHook = thermal;
                    for (again = 0; again < 3; ++again) {
                        int c0;
                        sprintf_s(g_ctx, sizeof g_ctx, "plain how %d late %d thermal %d stay %d again %d", how, late, thermal, stay, again);
                        gBlack = gWorldFrames = gPhotoFrames = gLiveFrames = gGlow = 0;
                        Open();
                        c0 = gClock;
                        CHECK(gWorldFrames == 1 && *ML_PHOTO == 1 && *ML_PTR == ML_STOCK_LIST);
                        gCloseLate = late;
                        if (stay == 0 && how == 1) gClose = 1;  // closed in its very first callback
                        Frame(0);
                        CHECK(gLiveSaid == 1 && gPhotoFrames == 1);
                        CHECK(MfKeepRate() == !(stay == 0 && how == 1));
                        Frames(stay);
                        if (!(stay == 0 && how == 1)) {
                            CHECK(g_mfL.state == (stay ? ML_IN : ML_ARMED) && gLiveFrames == stay && MfStands() && MfLive() == (stay > 0));
                            CHECK(gClock == c0);
                            gClose = how;
                            Frame(0);
                        }
                        CHECK(gClose == 0 && *ML_PTR == ML_STOCK_LIST);
                        CHECK(gClock == c0 + (how == 2));  // closed from the tick: that tick is play again
                        if (thermal) CHECK(gGlow >= gLiveFrames);
                        Frame(0);
                        CHECK(gClock > c0 && sPhase == 0 && Truth() && *ML_PTR == ML_STOCK_LIST && !MfLive() && !MfStands());
                        Frames(3);
                        CHECK(gBlack == 0 && g_mfLiveFault == 0 && g_anoms == 0);
                        Closed();
                    }
                }
    g_thGridHook = 1;
}
static void TestFaults(void)  // a fault at every point: the photo is back, the words and the pointer too, and it stays the photo
{
    int at, when;
    for (at = 1; at <= ML_NDRAW + 3; ++at)
        for (when = 0; when < 3; ++when) {
            const int f = at <= ML_NDRAW ? at : at == ML_NDRAW + 1 ? 100 : at == ML_NDRAW + 2 ? 101 : -1;
            int c0;
            Fresh();
            sprintf_s(g_ctx, sizeof g_ctx, "fault at %d, frame %d", f, when);
            g_onBB = when != 1, gFpuLeft = 1;
            if (f == 100) gFault = 100;
            Open();
            c0 = gClock;
            Frame(0);
            if (f == 100) CHECK(gLiveSaid == 0 && g_mfLiveFault);
            else {
                Frames(when);
                gFault = f;
                if (f == 101) g_cam.dist += 1.0f;  // a camera row: its call faults
                if (f == -1) gFaultGlow = 1;       // the light grid itself faults: its word is back, the living goes on
                Frame(0);
            }
            CHECK(g_mfL.state == (f == -1 ? ML_IN : ML_OUT) && g_mfLiveFault == (f != -1) && g_anoms == (f != -1));
            CHECK(Truth() && g_gateTick == 1 && FpuTags() == 0xFFFF);
            if (f != -1) {
                CHECK(*ML_PTR == ML_STOCK_LIST && *ML_PHOTO == 2 && !MfLive() && !MfStands() && !MfKeepRate() && MfOpen());
                CHECK(g_target == (when == 1 && f != 100));
            }
            gFault = gFaultGlow = 0;
            gBlack = 0, gPhotoFrames = 0;
            Frames(3);
            CHECK(gBlack == 0 && gClock == c0 && (f == -1 || gPhotoFrames == 3));  // the menu goes on over the photo
            gClose = 1 + (when & 1);
            Frames(3);
            Closed();
            CHECK(gBlack == 0 && gClock > c0);
            if (f != -1) {
                Open(), Frames(3);
                CHECK(gLiveSaid == 0 && g_mfL.state == ML_OUT && *ML_PTR == ML_STOCK_LIST && MfLiveWhyNot() == MLW_FAULT && gPic == P_PHOTO);
                gClose = 1;
                Frames(3);
                Closed();
                CHECK(g_anoms == 1);
            }
        }
}
enum { X_NOOUT, X_TWICE, X_RESET, X_ROOM, X_LOAD, X_MODE, X_GONE, X_CB, X_PTR, X_PLAYLIST, X_PHASE, X_GAMECLOSE, X_POKE, X_STUCK, X_KEY, X_DOUBLE, X_N };
static void TestEvents(void)  // everything that can happen to it from outside, in each state
{
    static const char *const kX[X_N] = { "a missing Out", "In twice", "device reset", "room change", "load", "left play", "dll goes", "another overlay",
                                         "another mod's pointer", "another mod's play list", "a foreign write in the window", "the game closed it",
                                         "a refused write", "a photo that stays", "LivePicture=0", "two resets" };
    int x, stay;
    for (x = 0; x < X_N; ++x)
        for (stay = 0; stay < 4; ++stay) {
            const DWORD own8 = *(DWORD *)ML_VA(0x62BC98);
            const int living = stay > 0;
            Fresh();
            sprintf_s(g_ctx, sizeof g_ctx, "%s, after %d frame(s)", kX[x], stay);
            if (x == X_KEY) g_mfKey = 0;
            if (x == X_POKE) g_pokeFail = 1;
            Open();
            Frame(0);
            if (x == X_KEY || x == X_POKE) {
                CHECK(gLiveSaid == 0 && g_mfL.state == ML_OUT && *ML_PTR == ML_STOCK_LIST && *ML_PHOTO == 2);
                Frames(3);
                CHECK(gBlack == 0 && gLiveFrames == 0 && gPic == P_PHOTO && !MfStands());
                gClose = 1;
                Frames(3);
                Closed();
                continue;
            }
            Frames(stay);
            CHECK(g_mfL.state == (living ? ML_IN : ML_ARMED));
            switch (x) {
            case X_NOOUT:
                gNoOut = 1;
                Frame(0);
                gNoOut = 0;
                Frame(0);
                CHECK(g_mfL.state == ML_IN && g_anoms == (stay == 0) && gPic == P_WORLD);
                break;
            case X_TWICE:
                gTwiceIn = 1;
                Frames(2);
                gTwiceIn = 0;
                CHECK(g_mfL.state == ML_IN && g_anoms == 0);
                break;
            case X_RESET:
                Frame(1);
                CHECK(*ML_PHOTO == 0 && g_mfL.state == ML_IN && gPic == P_WORLD && *ML_PTR == MfOwnList());
                break;
            case X_DOUBLE:
                MfDeviceReset();
                CHECK(g_mfL.state == ML_HOLD && *ML_PTR == ML_STOCK_LIST && MfStands() && !MfLive());
                Frame(1);
                Frame(1);
                CHECK(g_mfL.state == ML_IN);
                break;
            case X_ROOM:
            case X_LOAD:
            case X_CB:
                if (x == X_ROOM) *ML_ROOM = 6;
                if (x == X_LOAD) g_qsLoading = 1;
                if (x == X_CB) *ML_CB = 0x50A5A0;
                Frame(0);
                CHECK(*ML_PTR == ML_STOCK_LIST);
                CHECK(g_mfL.state == ML_OUT && !MfStands() && gBlack == 1);  // (one frame has neither: the photo is asked for again in it)
                gBlack = 0;
                Frame(0);
                CHECK(gPic == P_PHOTO);
                if (x == X_CB) *ML_CB = CB_OURS;
                g_qsLoading = 0;
                break;
            case X_MODE:  // quit to title: the game closes the overlay, no tick of the game frame runs; then a new game
                *ML_MODE = 3;
                GameClose(), SetPhase(0);
                Frames(4);
                SetSub(0), *ML_CB = 0, *ML_ROOM = 9, *ML_MODE = 6;
                Frame(0);
                CHECK(gPic == P_WORLD && g_mfL.state == ML_OUT);
                break;
            case X_GONE:
                { const int l0 = g_logs, v0 = g_logVs;
                MfLiveGone();
                CHECK(g_logs == l0 && g_logVs == v0 && g_anoms == 0); }  // (the log's lock may have died with its thread)
                CHECK(*ML_PTR == ML_STOCK_LIST && g_mfL.state == ML_OUT && Truth());
                *ML_PHOTO = 2;  // (nothing runs after it; so the model goes on)
                break;
            case X_PTR:
                *ML_PTR = 0x62BCB8;  // not ours: left as it is
                MfRepair();
                CHECK(g_mfL.state == ML_OUT && *ML_PTR == 0x62BCB8 && MfLiveWhyNot() == MLW_PTR);
                *ML_PTR = ML_STOCK_LIST;
                break;
            case X_PLAYLIST:
                *(DWORD *)ML_VA(0x62BC98) = 0x401000;
                MfRepair();
                CHECK(g_mfL.state == ML_OUT && *ML_PTR == ML_STOCK_LIST && MfLiveWhyNot() == MLW_PLAY);
                *(DWORD *)ML_VA(0x62BC98) = own8;
                break;
            case X_PHASE:  // somebody writes the phase inside window B: theirs stays
                if (!living) break;
                gForeignPhase = 1;
                gNoOut = 1;
                Frame(0);
                gNoOut = 0;
                MfOverlaysOut();
                CHECK(*ML_PHASE == 1 && *ML_WORLD == 0);
                SetPhase(2);
                MfRepair();
                CHECK(g_anoms == 1 && !g_mfL.other && *ML_PHASE == 2);  // ... and the log says so, once
                break;
            case X_GAMECLOSE:  // closed without our leave
                GameClose();
                MfRepair();
                CHECK(g_mfL.state == ML_LAST && *ML_PTR == ML_STOCK_LIST && MfStands() && !MfLive());
                Frame(0);
                CHECK(sPhase == 0 && gPic == P_WORLD);
                break;
            case X_STUCK:
                if (living) break;
                { int i; for (i = 0; i < 8; ++i) *ML_PHOTO = 3, Frame(0); }
                *ML_PHOTO = 2;
                CHECK(g_mfL.state == ML_OUT && *ML_PTR == ML_STOCK_LIST);
                gBlack = 0;
                break;
            }
            Frames(2);
            CHECK(Truth());
            gStandsLast = 0;
            if (sPhase == 2) gClose = 1;
            Frames(4);
            Closed();
            CHECK(gBlack == 0 && g_mfLiveFault == 0 && sPhase == 0);
            *ML_ROOM = 5;
            Open(), Frames(3);  // and it opens again
            CHECK(g_mfL.state == ML_IN);
            gClose = 2;
            Frames(3);
            Closed();
        }
}
static void TestWraps(void)  // Refined's own list entries, the camera, the write of a photo
{
    const DWORD o7 = *(DWORD *)ML_VA(0x62BC94), o8 = *(DWORD *)ML_VA(0x62BC98), o14 = *(DWORD *)ML_VA(0x62BCB0);
    Fresh();
    strcpy_s(g_ctx, sizeof g_ctx, "own wrappers, camera");
    *(DWORD *)ML_VA(0x62BC94) = (DWORD)(ULONG_PTR)PhaseDrawBegin, *(DWORD *)ML_VA(0x62BC98) = (DWORD)(ULONG_PTR)FiPhaseDraw;
    *(DWORD *)ML_VA(0x62BCB0) = (DWORD)(ULONG_PTR)PhaseDrawEnd;
    Open(), Frames(1);
    CHECK(gLiveSaid == 1);
    memset(gCount, 0, sizeof gCount), g_smoothBack = 0;
    Frames(5);
    CHECK(gCount[0] == 5 && gCount[ML_S_WORLD] == 5 && gCount[ML_S_ACTORS] == 5 && gCount[4] == 5 && gCount[8] == 5 && g_smoothBack == 5 && gCam == 0);
    g_cam.side += 2.0f;
    Frames(4);
    CHECK(gCam == 4 && g_camFov == 4);
    *ML_STAGE = 2, g_mfCamRun.t0 -= ML_CAM_MAX, g_mfCamRun.moved -= ML_CAM_MAX;
    Frames(2);
    CHECK(gCam == 4 && !g_mfCamRun.run);
    g_camLastM = (const float *)0x1234, g_cam.side += 1.0f;  // a scripted view: never
    Frames(2);
    CHECK(gCam == 4);
    g_camLastM = (const float *)0x10843B0;
    gClose = 1;
    Frames(3);
    Closed();
    CHECK(gBlack == 0);
    *(DWORD *)ML_VA(0x62BC94) = o7, *(DWORD *)ML_VA(0x62BC98) = o8, *(DWORD *)ML_VA(0x62BCB0) = o14;
}
// v3.88 M: the view settles completely at every rate (it stopped after 1 s, at 84 %), then the rig stands; a wall that cuts the change short is said once
static void TestSettle(void)
{
    static const int kFps[4] = { 30, 60, 120, 180 };
    int h, i, n;
    for (h = 0; h < 4; ++h) {
        Fresh();
        sprintf_s(g_ctx, sizeof g_ctx, "the view settles at %d fps", kFps[h]);
        g_clkOn = 1, g_clk = 5000000.0, gCamK = 1.0f - powf(0.94f, 30.0f / (float)kFps[h]);
        g_says = g_heldLog = g_stubHeld = 0, g_camGoal = g_camEase = 100.0f;
        Open(), Frames(3);
        g_cam.dist += 200.0f, g_camGoal = 700.0f, gCam = 0;
        for (i = 0; i < 6 * kFps[h]; ++i) g_clk += 1000.0 / kFps[h], Frames(1);
        printf("  %3d fps: a change of 600 u stands at %.1f %% after %d frames of the rig\n", kFps[h], (g_camEase - 100.0f) / 6.0f, gCam);
        CHECK(g_camEase > 100.0f + 0.995f * 600.0f && gCam < 6 * kFps[h] && !g_says && !g_heldLog);
        n = gCam;
        for (i = 0; i < kFps[h]; ++i) g_clk += 1000.0 / kFps[h], Frames(1);
        CHECK(gCam == n);                                       // it stands: the rig is not run any more
        // a wall beside: Side is cut short, Distance is not
        g_stubHeld = CAMF_SIDE, g_cam.dist += 10.0f; g_clk += 16, Frames(1); CHECK(!g_says);
        g_cam.side += 25.0f; g_clk += 16, Frames(1); CHECK(g_says == 1 && !strcmp(g_said, "A wall is in the way here"));
        for (i = 0; i < 6 * kFps[h]; ++i) g_clk += 1000.0 / kFps[h], Frames(1);
        CHECK(g_says == 1 && g_heldLog == CAMF_SIDE);           // one notice, one line, however long it stays held
        g_heldLog = 0, g_stubHeld = CAMF_BOOM, g_cam.dist += 10.0f; g_clk += 16, Frames(1); CHECK(g_says == 2);
        gClose = 1;
        Frames(3);
        Closed();
        CHECK(g_heldLog == CAMF_BOOM);                          // closed before the view stood: the line is still written
        g_stubHeld = 0, g_clkOn = 0, gCamK = 1.0f;
    }
}
// v3.87 THREADS: the hauntings of Room 302 that count in their draw callbacks; without Refined's places there: the photo
static void TestHaunts(void)
{
    int fade, st;
    strcpy_s(g_ctx, sizeof g_ctx, "the hauntings' places");
    CHECK(!memcmp((void *)ML_VA(0x54A6E6), "\x8B\x0D\x58\x57\x0A\x01\x41", 7));                   // mov ecx,[sofa's fade]; inc ecx
    CHECK(!memcmp((void *)ML_VA(0x549978), "\x7D\x03\xFF\x47\x20", 5) && !memcmp((void *)ML_VA(0x5499A5), "\x7D\x03\xFF\x4F\x20", 5));
    CHECK(MlRel32((BYTE *)ML_VA(0x5499BD), 0x5499BD) == 0x547130);                                   // the picture's sound, in its draw callback
    for (st = 2; st <= 3; ++st)
        for (fade = 1; fade < 0x40; ++fade) {
            sprintf_s(g_ctx, sizeof g_ctx, "a haunting, state %d fade %d", st, fade);
            Fresh();
            *ML_STAGE = 1;
            Open(), Frames(1);
            gPicState = st, gPicFade = fade, gSofaState = 1, gSofaFade = fade;
            Frames(200);
            CHECK(gLiveFrames >= 200 && gPicState == st && gPicFade == fade && !gPicSound && gSofaState == 1 && gSofaFade == fade);
            gClose = 1 + (fade & 1);
            Frames(1);
            CHECK((!gPicSound || (fade & 1)) && g_gateTick == 1);  // (closed from the tick: that tick is play again)
            Frames(80);
            Closed();
            CHECK(gPicState != st || gPicFade != fade);  // and in play it goes on
        }
    for (st = 0; st < 12; ++st) {
        sprintf_s(g_ctx, sizeof g_ctx, "no places, stage %d", st);
        Fresh();
        g_hauntCaves = 0, *ML_STAGE = st;
        Open(), Frames(3);
        CHECK(gLiveSaid == !(st == 1 || st == 0x0A) && MfLiveWhyNot() == (gLiveSaid ? MLW_OK : MLW_HAUNT));
        CHECK(gBlack == 0 && gPic == (gLiveSaid ? P_WORLD : P_PHOTO) && g_pokes == gLiveSaid);
        gClose = 1;
        Frames(3);
        Closed();
    }
}
static DWORD WINAPI OtherThread(void *p)  // another thread runs the game's step and the overlays' first call
{
    (void)p;
    MfLivingStep();
    if (*ML_PHASE != 2 || *ML_WORLD != sWorld || MfLive() != 1) return 1;
    g_mfL.ran = 1;  // (as between the draw steps and the overlays)
    MfOverlaysIn();
    g_mfL.ran = 0;
    return *ML_PHASE != 2 || *ML_WORLD != sWorld;
}
static void TestThread(void)
{
    HANDLE h;
    DWORD id, rc = 9;
    int n;
    Fresh();
    strcpy_s(g_ctx, sizeof g_ctx, "another thread");
    Open(), Frames(3);
    n = gCount[0];
    for (id = 0; id < 2; ++id) {
        DWORD tid;
        h = CreateThread(NULL, 0, OtherThread, NULL, 0, &tid);
        CHECK(h != NULL);
        if (!h) return;
        WaitForSingleObject(h, INFINITE), GetExitCodeThread(h, &rc), CloseHandle(h);
        CHECK(rc == 0 && gCount[0] == n && g_anoms == 1 && Truth() && g_gateTick == 1);
    }
    Frames(2);
    CHECK(gCount[0] == n + 2 && g_mfL.state == ML_IN && g_anoms == 1);  // the game's own thread goes on
    gClose = 1;
    Frames(3);
    Closed();
}
static int LoadExe(const char *path)
{
    FILE *f = NULL;
    IMAGE_DOS_HEADER d;
    IMAGE_NT_HEADERS32 h;
    IMAGE_SECTION_HEADER s;
    int i;
    if (fopen_s(&f, path, "rb") || !f) return 0;
    fread(&d, sizeof d, 1, f), fseek(f, d.e_lfanew, SEEK_SET), fread(&h, sizeof h, 1, f);
    for (i = 0; i < h.FileHeader.NumberOfSections; ++i) {
        fseek(f, d.e_lfanew + 24 + h.FileHeader.SizeOfOptionalHeader + i * 40, SEEK_SET);
        fread(&s, sizeof s, 1, f);
        if (s.VirtualAddress + s.SizeOfRawData > MEM_SIZE) continue;
        fseek(f, s.PointerToRawData, SEEK_SET), fread(g_mem + s.VirtualAddress, 1, s.SizeOfRawData, f);
    }
    fclose(f);
    return 1;
}
int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "sh4.exe";
    g_mem = (BYTE *)VirtualAlloc(NULL, MEM_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!g_mem || !LoadExe(path)) {
        printf("menulive_test: cannot read %s\n", path);
        return 2;
    }
    TestExe();  // (first: it also writes our call into the block's copy of 0x4EFBDC, as the mod does)
    TestGate(), TestWords(), TestClosed(), TestPlain(), TestFaults(), TestEvents(), TestWraps(), TestSettle(), TestHaunts(), TestThread(), TestOverPhoto();
    printf("menulive_test: %d checks, %d bad\n", g_n, g_bad);
    return g_bad != 0;
}
