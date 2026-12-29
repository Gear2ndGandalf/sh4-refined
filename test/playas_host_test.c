// playas_host_test.c: v3.92 PASA: Play As's host half (src\playas.inc) as it is built into the mod: the whole mod source is compiled in, the stock exe's
// sections lie at 0x400000 (read from the disk, nothing of the game runs or is touched) and a stand-in playas.dat (test\playas_standin.c) is loaded.
// The program starts itself a second time, suspended, to get the addresses 0x400000..0x1400000 before anything else takes them.
#define WIN32_LEAN_AND_MEAN
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
static DWORD g_now = 100000;  // the clock of the test: every wait of the mod goes by it
static DWORD WINAPI TestTicks(void) { return g_now; }
#define GetTickCount TestTicks
static int TFilesHere(int kind, int look), TFilesLoad(int kind, int look, int *kb), g_filesCan, g_filesNone = -1;  // v3.92 MAKE: the room's files are the test's
#define PA_FILES_HERE TFilesHere
#define PA_FILES_LOAD TFilesLoad
#define PA_FILES_CAN g_filesCan
#define PA_FILES_KNOWN(kind, look) (g_filesNone != (kind))  // v3.104.0 PLAYASFIX
static unsigned long g_putFail, g_putThen;  // a place that cannot be written; another one that cannot from then on
static int g_putHit;
#define PA_PUT_FAILS(va) ((va) == g_putFail ? (g_putHit = 1) : (va) == g_putThen && g_putHit)
#include "../src/sh4windowmod.c"
#undef GetTickCount

static int g_bad, g_n;
static void Ck(int ok, int line, const char *fmt, ...)
{
    va_list a;
    ++g_n;
    if (ok || ++g_bad >= 60) return;
    printf("BAD line %d: ", line);
    va_start(a, fmt), vprintf(fmt, a), va_end(a);
    printf("\n");
}
#define CK(c, ...) Ck((c) != 0, __LINE__, __VA_ARGS__)
#define G(a) (*(volatile int *)(a))
#define GF(a) (*(volatile float *)(a))
enum { C_FRAMES, C_UPDATES, C_INPUTS, C_HOOKS, C_ABORTS, C_STEPS, C_STEP, C_FAULT, C_FAULTSTEPS, C_HOLD, C_LASTWHY, C_IDLES, C_GONES, C_NOTAKE };
#define BL ((volatile int *)(g_paMem + g_paFile.at[PAE_FADE]))
typedef struct { DWORD magic, version, count; struct { DWORD va, len; } item[512]; } List;
typedef struct { int on, want, who, seq, taken, done, status, why, wantNew, gate, locked, noBank, varStatus, switches, gateWhy, inputs, exits, calls; const volatile LONG *busy; } Ctl;
static BYTE g_stock[3][8];
static char g_dir[MAX_PATH];
static const char *g_exeFile;

// ---- the game's leaves
static int g_inputs, g_exits, g_updates, g_noteFault, g_withHer, g_saved, g_foreign, g_useHook;
static DWORD __cdecl StubInput(void) { ++g_inputs; return 0x10A0000; }
static void __cdecl StubExit(void) { ++g_exits; }
static void __cdecl StubNote(void) { *(volatile int *)8 = 1; }                          // a game function that faults below the being
static int __cdecl StubHer(void) { return g_withHer; }
static void __cdecl StubSave(void *task, int type) { (void)task, (void)type, ++g_saved; }
static int __cdecl StubNothing(void) { return 0; }
static void Jump(DWORD va, const void *to) { *(BYTE *)va = 0xE9; *(DWORD *)(va + 1) = (DWORD)(ULONG_PTR)to - va - 5; }
static void Call(DWORD va) { CK(*(BYTE *)va == 0xE8, "%08lX is no call", va); ((void(__cdecl *)(void))(va + 5 + *(DWORD *)(va + 1)))(); }

// ---- the room: enemies in real task slots, linked as the game links them
#define FOES 6
static BYTE g_work[FOES][0x400], g_place[FOES][0x100], g_mover[FOES][0x100], g_model[2][0x200], *g_foe[FOES];
static float g_hp[FOES][4];
static void __cdecl FoeUpdate(void *task)
{
    (void)task, ++g_updates;
    if (g_foreign) *(volatile int *)12 = 1;                                             // a fault that is not the block's
    if (g_useHook && PaInBlock(0x4DEA98 + *(DWORD *)0x4DEA94)) Call(0x4DEA93);                         // another enemy runs over a borrowed place
}
static void Room(void)
{
    static const int kType[FOES] = { 10, 12, 10, 3, 10, 7 };
    int i;
    for (i = 0; i < FOES; ++i) {
        BYTE *const t = g_foe[i] = TaskSlotAt(20 + 3 * i), *const w = g_work[i];
        memset(t, 0, TP_REC), memset(w, 0, sizeof g_work[i]), memset(g_place[i], 0, 0x100), memset(g_mover[i], 0, 0x100);
        *(DWORD *)(t + 0x404) = (DWORD)(ULONG_PTR)FoeUpdate, *(BYTE **)(t + 0x408) = w, *(BYTE **)(t + 0x41C) = g_place[i], *(short *)(t + 0x414) = (short)kType[i]; *(short *)(t + 0x410) = kType[i] == 7 ? 4 : 1, *(BYTE **)(w + 0x24) = *(BYTE **)(w + 0x28) = w;  // v3.104.0 PLAYASFIX (F9)
        *(DWORD *)(g_place[i] + 0x2C) = 0x1000 + i;
        ((float *)w)[0] = 100.0f * (float)(i + 1), ((float *)w)[2] = 50.0f;
        *(int *)(w + 0x20) = kType[i], *(int *)(w + 0x3C) = 1, *(int *)(w + 0x40) = 0;
        *(BYTE **)(w + 0x38) = g_mover[i];
        g_hp[i][0] = g_hp[i][1] = 50.0f, *(float **)(w + 0x34) = g_hp[i];
        *(BYTE **)(w + 0x2C) = i + 1 < FOES ? TaskSlotAt(20 + 3 * (i + 1)) : NULL;
    }
    G(0xFCEFC0) = (int)(ULONG_PTR)g_foe[0];
}
static void InPlay(void)  // Henry walks about in 4:2
{
    G(0x1236D4C) = 6, GF(0x10A0F28) = 100.0f, GF(0x10A0F4C) = 100.0f, G(0x10A1C34) = 0;
    G(0xFD5A90) = 4, G(0xFD5A94) = 2, G(0xFD5BA0) = 0x10000, G(0xFD5BA4) = 1, G(0x107BF50) = 1, *(BYTE *)0x1079C30 = 1, *(BYTE *)0x13D815B |= 0x20;
    G(0xFD5A74) = G(0xFD5AA0) = G(0xFD5AA4) = G(0xFD5BB0) = G(0xFD5BB4) = G(0xFD5BB8) = G(0xFD5C20) = 0;
    G(0x10A0F44) = 3, G(0x10A1144) = 0, GF(0x10A0F60) = 0, GF(0x10A0F64) = 0, GF(0x10A0F68) = 0;
    G(0x10A10D0) = (int)(ULONG_PTR)g_model[0], G(0x10A1260) = (int)(ULONG_PTR)g_model[1];
    *(WORD *)(g_model[0] + 0xE4) = 0x11, *(WORD *)(g_model[1] + 0xE4) = 0x21;
    G(0x5D5248) = 30;
}

// ---- everything that must be equal afterwards
#define LO 0x401000u
#define HI 0x13DF000u
static BYTE *t_snap, t_snap2[sizeof g_work + sizeof g_place + sizeof g_mover + sizeof g_model + sizeof g_hp];
static void Own(BYTE *o)
{
    memcpy(o, g_work, sizeof g_work), o += sizeof g_work, memcpy(o, g_place, sizeof g_place), o += sizeof g_place;
    memcpy(o, g_mover, sizeof g_mover), o += sizeof g_mover, memcpy(o, g_model, sizeof g_model), o += sizeof g_model, memcpy(o, g_hp, sizeof g_hp);
}
static void Snap(void)
{
    if (!t_snap) t_snap = (BYTE *)VirtualAlloc(NULL, HI - LO, MEM_COMMIT, PAGE_READWRITE);
    memcpy(t_snap, (void *)LO, HI - LO), Own(t_snap2);
}
static int Same(void)
{
    static BYTE now[sizeof t_snap2];
    DWORD i;
    Own(now);
    if (memcmp(now, t_snap2, sizeof now)) { for (i = 0; now[i] == t_snap2[i]; ++i) {} printf("  the enemies differ at %lX\n", i); return 0; }
    if (!memcmp(t_snap, (void *)LO, HI - LO)) return 1;
    for (i = 0; t_snap[i] == ((BYTE *)LO)[i]; ++i) {}
    printf("  the game differs at %08lX: %02X, was %02X\n", LO + i, ((BYTE *)LO)[i], t_snap[i]);
    return 0;
}

// ---- one frame as the game runs it
static Ctl *g_her;
static int g_escaped;
static void Frame(void)
{
    int i;
    g_now += 33;
    PaTick();
    if (g_her) ((void(__cdecl *)(void))(void *)GetProcAddress(GetModuleHandleA("dsound.dll"), "T_Tick"))();
    if (G(0x1236D4C) != 6) return;
    {   // whoever stood there is called exactly once in EVERY call: played, after a fault, while giving back
        const int n = g_inputs, h = g_her ? g_her->inputs : 0;
        Call(0x534B2E);
        CK(g_inputs == n + 1 && (!g_her || g_her->inputs == h + 1), "the input: %d calls of the game's, %d of hers (state %d, fault %d)", g_inputs - n, g_her ? g_her->inputs - h : 1, g_paSt, g_paMem ? BL[C_FAULT] : 0);
    }
    for (i = 0; i < g_tpN; ++i) {
        const DWORD fn = *(DWORD *)(TaskSlotAt(i) + 0x404);
        if (!fn) continue;
        __try { TaskRun(TaskSlotAt(i), (TaskFn)(ULONG_PTR)fn); }
        __except (EXCEPTION_EXECUTE_HANDLER) { ++g_escaped; }                           // what the mod did not swallow
    }
    Call(0x4F0CD3);
}
static void Frames(int n) { while (n-- > 0) Frame(); }
static int Index(int foe)  // its line in the page's list
{
    int i;
    PaHereBuild();
    for (i = 0; i < g_paBodies; ++i) if (g_paBody[i].task == g_foe[foe]) return i;
    return -1;
}
static int Take(int foe)
{
    const int i = Index(foe);
    if (i < 0 || !PaAct(PAA_TAKE_HERE, i)) return 0;
    Frame();
    return g_paSt == PAS_PLAY;
}
static void Lay(void);
static void Fresh(void)  // another session: the block as loaded, no fault behind it
{
    PaLoadInto(&g_paFile, g_paMem, (unsigned)(ULONG_PTR)g_paMem);
    g_paRideBad = g_paCancel = g_paDead = g_paFaults = g_paSick = g_paOwed = g_paRet = g_paLater = g_paWishOn = 0, g_paSt = PAS_OFF, g_paPlay = NULL, g_mhSay[0] = 0, g_escaped = 0;
    BL[C_STEPS] = 16;
}
static void Off(const char *what)
{
    int i;
    for (i = 0; i < 400 && (g_paSt != PAS_OFF || SH4R_PlayAs.busy); ++i) Frame();
    CK(g_paSt == PAS_OFF && !SH4R_PlayAs.busy && !g_paPlay && !g_paSites, "%s: over (state %d, busy %ld)", what, g_paSt, SH4R_PlayAs.busy);
    CK(Same(), "%s: all memory as before", what);
}
static int Texts(const char *s) { const char *p = s; if (!s) return 1; for (; *p; ++p) if (*p < 32 || *p > 126) return 0; return p - s <= 40; }

// ---------------------------------------------------------------- 1. no file, a damaged file: as if the feature were not there
static void TestNoFile(void)
{
    char p[MAX_PATH];
    FILE *f;
    int i;
    sprintf(p, "%s\\none.dat", g_dir);
    CK(PaLoad(p, g_exeFile) == -1, "no file");
    sprintf(p, "%s\\playas.dat", g_dir), DeleteFileA(p);
    sprintf_s(g_own, sizeof g_own, "%s\\", g_dir);
    g_log = fopen("NUL", "w"), g_logLevel = 1, g_logBytes = 0;
    PaInstall(), CK(!g_logBytes, "no file: not a word in the normal log");  // v3.92 MAKE (F9)
    CK(!g_paOn && !g_paMem && !PaThere() && !PaKindCount() && !PaHereBuild() && !PaSaveWhy() && !PaPlaying() && !PaMeNow(), "hidden without the file");
    f = fopen(p, "wb"), fwrite("SHPA, but no more", 1, 17, f), fclose(f);
    PaInstall();
    CK(!g_paOn && !g_paMem && g_logBytes > 0, "hidden with a broken file, and said so"), fclose(g_log), g_log = NULL;
    sprintf(p, "%s\\standin.dat", g_dir);
    CK(PaLoad(p, p) == PAF_EXE && !g_paMem, "another exe");
    for (i = 0; i < 30; ++i) { PaAct(i % 4, i), Frame(); }
    PaLeave(PAB_TITLE);
    CK(Same() && !SH4R_PlayAs.busy && PaWhy(PAA_TAKE_HERE, 0), "nothing happens at all");
    sprintf(p, "%s\\playas.dat", g_dir), DeleteFileA(p);
}

// ---------------------------------------------------------------- 2. one being, there and back
static void TestFix3104(void)  // v3.104.0 PLAYASFIX
{
    volatile int *const c = (volatile int *)(g_paMem + g_paFile.at[PAE_PADCELLS]);
    const float *const hy = (const float *)0x10A0F64; float up = -1.0f, *w, was[2]; int i, k; CamCfg cfg; const CamCfg *r;
    PaHereBuild();
    // F8: RB + B, at once and while running; not for A, not in the menu
    for (k = 0; k < 3; ++k) {
        CK(Take(0), "taken"), Frames(5), c[1] = 1, c[5] = 1, c[4] = k == 1 ? 128 : 0, Frames(3), CK(g_paSt == PAS_PLAY, "still it");
        if (k == 2) c[4] = 16 | 1, Frames(2), c[4] = 16, Frames(2), CK(g_paSt == PAS_PLAY, "RB + A is another wish");
        if (k == 1) c[4] = 128 | 16, Frames(1), CK(g_paSt == PAS_PLAY, "running, RB comes"), c[4] = 16, Frames(1);
        c[4] = 16, Frames(1), c[4] = 16 | 128, Frames(1), CK(g_paSt != PAS_PLAY, "RB + B, way %d: state %d", k, g_paSt);
        c[4] = c[5] = c[1] = 0, Off("RB + B");
    }
    // F9: not ready = grey with a word, nothing is taken
    i = Index(0); *(short *)(g_foe[0] + 0x410) = 0; k = *(int *)(*(BYTE **)(g_foe[0] + 0x408) + 0x3C); *(int *)(*(BYTE **)(g_foe[0] + 0x408) + 0x3C) = 6;
    CK(PaWhy(PAA_TAKE_HERE, i) && strlen(PaWhy(PAA_TAKE_HERE, i)) <= 40 && !PaAct(PAA_TAKE_HERE, i) && g_paSt == PAS_OFF, "not ready: %s", PaWhy(PAA_TAKE_HERE, i) ? PaWhy(PAA_TAKE_HERE, i) : "-");
    *(short *)(g_foe[0] + 0x410) = g_paBody[i].type == 7 ? 4 : 1, *(int *)(*(BYTE **)(g_foe[0] + 0x408) + 0x3C) = k, CK(!PaWhy(PAA_TAKE_HERE, i), "ready again");
    // F5: the camera goes up with a being in the air, and is the very same without one
    memset(&cfg, 0, sizeof cfg), cfg.dist = 800, cfg.height = 330;
    for (i = 0; i < 400; ++i) r = PaPCam(&cfg, &up), g_now += 8; CK(up == 0.0f && r == &cfg, "Henry: nothing added (%g)", up);
    CK(Take(0), "taken"), Frames(5), PA_I(PF_TAKEN) = 1, w = *(float **)(g_foe[0] + 0x408), was[0] = w[1], was[1] = w[0x64 / 4], w[0x64 / 4] = 20.0f, w[1] = *hy - 456.0f;
    for (i = 0; i < 300; ++i) PaPCam(&cfg, &up), g_now += 8; CK(up > 430.0f && up < 440.0f, "in the air: %g", up);
    w[1] = *hy - 20.0f; for (i = 0; i < 300; ++i) PaPCam(&cfg, &up), g_now += 8; CK(up == 0.0f, "down again: %g", up), w[1] = was[0], w[0x64 / 4] = was[1];
    PaAct(PAA_BACK, 0), Off("F5");
    // 7.4: the end, and the game's menu at once: the room stands still, so the clock does too; the places come out in play, not after 60 s
    CK(Take(0), "taken"), Frames(5), PaAct(PAA_BACK, 0);
    for (i = 0; i < 60 && g_paSt != PAS_COOL; ++i) Frame();
    CK(g_paSt == PAS_COOL || g_paSt == PAS_OFF, "the end begins: %d", g_paSt);
    if (g_paSt == PAS_COOL) {
        k = BL[C_HOLD], BL[C_HOLD] = 1;  // (the block still has something to end)
        for (i = 0; i < 11000; ++i) g_now += 16, PaTick();  // 3 minutes of menu
        CK(g_paSt == PAS_COOL && g_paSites, "its places stay in while the menu is open (state %d, places %d)", g_paSt, g_paSites);
        BL[C_HOLD] = k;
    }
    Off("the menu is closed again");
    CK(Take(0), "taken"), Frames(5), PaAct(PAA_BACK, 0); for (i = 0; i < 60 && g_paSt != PAS_COOL; ++i) Frame();
    if (g_paSt == PAS_COOL) for (i = 0; i < 6000 && g_paSt == PAS_COOL; ++i) BL[C_HOLD] = 1, Frame(), g_now += 16;  // in play the 60 s hold as before
    CK(g_paSt == PAS_OFF, "in play it is never longer than 60 s (state %d)", g_paSt), BL[C_HOLD] = 0, Off("the 60 s");
}
static void TestTake(void)
{
    int i, n, foe;
    TestFix3104();
    CK(PaHereBuild() == 5, "five of the six are beings of the file: %d", g_paBodies);
    for (i = 1; i < g_paBodies; ++i) CK(g_paBody[i].dist >= g_paBody[i - 1].dist, "nearest first");
    for (foe = 0; foe < FOES; foe += 1) {
        if (Index(foe) < 0) continue;
        n = g_exits;
        CK(Take(foe), "taken (%s)", PaWhy(PAA_TAKE_HERE, 0) ? PaWhy(PAA_TAKE_HERE, 0) : "-");
        CK(PaIsMe(g_foe[foe]) && !PaIsMe(g_foe[(foe + 1) % FOES]) && !PaIsMade(g_foe[foe]) && SH4R_PlayAs.busy == 1 && SH4R_PlayAs.kind == g_paNow.type, "this one is me");
        Frames(5);
        CK(BL[C_FRAMES] >= 5 && BL[C_UPDATES] >= 4 && BL[C_INPUTS] >= 5 && g_exits > n, "it runs: frames %d, updates %d, inputs %d", BL[C_FRAMES], BL[C_UPDATES], BL[C_INPUTS]);
        CK(PaHealth() == 100.0f && !strcmp(PaYou(), PaLookName(g_paNow.kindIndex, g_paNow.look)), "what the page shows");
        CK((*(WORD *)(g_model[0] + 0xE4) & 6) == 6, "Henry is hidden");
        n = g_exits, g_paNoDoors = 1, Frames(3);
        CK(g_exits == n, "no door is looked for");
        g_paNoDoors = 0;
        CK(PaAct(PAA_BACK, 0), "back");
        BL[C_HOLD] = 1, Frames(400);
        CK(g_paSt == PAS_COOL && g_paSites > 20 && PaSaveWhy(), "a button is still down: the places stay");
        BL[C_HOLD] = 0;
        Off("asked back");
        Fresh();
    }
    CK(g_paFaults == 0 && !g_paDead, "no fault");
}

// ---------------------------------------------------------------- 3. saves
static void TestSaves(void)
{
    CK(!PaSaveWhy() && !QsGuardHard(0, 0, 0), "Henry may save (%s)", QsGuardHard(0, 0, 0) ? QsGuardHard(0, 0, 0) : "-");
    CK(Take(0), "taken");
    CK(QsGuardHard(0, 0, 0) == kPaSave && QsGuardHard(0, 1, 1) == kPaSave && !QsGuardHard(1, 0, 0), "quick save refused, quick load not");
    CK(sa_soft_save() == 2 && pm_why_soft_save() == kPaSave && !pm_can_save(), "the menu's save too");
    CK(PaWhy(PAA_TAKE_HERE, 0) && PaWhy(PAA_TAKE_KIND, 0) && !PaWhy(PAA_BACK, 0), "one at a time");
    CK(McWhyC(MC_STAND) && McWhyC(MC_INVISIBLE), "Stand Still and Invisible Body are grey");
    PaLeave(PAB_LOADING);
    CK(PaSaveWhy() && BL[C_LASTWHY] == PAB_LOADING && G(0x10A0F44) == 3, "given back at once by a load; saving waits for the places");
    Off("a load");
    CK(!PaSaveWhy(), "Henry may save again");
    Fresh();
}

// ---------------------------------------------------------------- 4. who holds a place
static void TestPlaces(void)
{
    static const DWORD kAt[] = { 0x43ED75, 0x534B2E, 0x4F0CD3, 0x56C9B0, 0x615574 + 0x0 };
    int i;
    for (i = 0; i < 4; ++i) {
        BYTE was[5];
        memcpy(was, (void *)kAt[i], 5), Jump(kAt[i], StubNothing);
        Snap();
        CK(PaPlacesWhy(0, 1) && Texts(PaPlacesWhy(0, 1)), "somebody stands at %08lX", kAt[i]);
        CK(!Take(0) && Same(), "all or none: nothing was written");
        memcpy((void *)kAt[i], was, 5);
        Snap();
        Fresh();
    }
    ++*(DWORD *)0x615574;  // a data place of the being of type 3 only
    CK(PaPlacesWhy(2, 1) && !PaPlacesWhy(0, 1), "only the being that needs it is refused");
    --*(DWORD *)0x615574;
    SH4WM_Patches.item[SH4WM_Patches.count].va = 0x43ED73, SH4WM_Patches.item[SH4WM_Patches.count].len = 5, ++SH4WM_Patches.count;
    CK(PaPlacesWhy(0, 1), "a place that another part of Refined writes");
    --SH4WM_Patches.count;
    CK(!PaPlacesWhy(0, 1) && !PaPlacesWhy(2, 1), "free again");
    CK(Take(0), "taken");
    { BYTE was[5]; memcpy(was, (void *)0x4DEA93, 5), Jump(0x4DEA93, StubNothing); PaAct(PAA_BACK, 0); Frames(20);
      CK(g_paDead && *(BYTE *)0x4DEA93 == 0xE9 && g_paSt == PAS_OFF, "written over meanwhile: theirs stays, off for the session");
      memcpy((void *)0x4DEA93, t_snap + 0x4DEA93 - LO, 5); (void)was; }
    CK(Same(), "all other places are back");
    Fresh();
}

// ---------------------------------------------------------------- 5. faults
static void TestFaults(void)
{
    static const char *const kW[] = { "", "PlayFrame", "the being's update", "a game function below it", "a place in another enemy", "PlayIdle", "numbers on the FPU", "RideInput, before", "RideInput, after" };
    int f, s, rate;
    BYTE *st;
    for (rate = 30; rate <= 60; rate += 30)
        for (f = 1; f <= 8; ++f) {
            WORD cw, cw2, sw;
            G(0x5D5248) = rate, Snap();
            CK(Take(0), "%s: taken", kW[f]);
            Frames(4);
            __asm fnstcw cw
            BL[C_FAULT] = f, g_useHook = f == 4;
            if (f == 5) PaAct(PAA_BACK, 0);
            Frames(3), s = BL[C_UPDATES], Frames(3);
            __asm fnstcw cw2
            __asm fnstsw sw
            CK(cw == cw2 && !(sw & 0x3800), "%s: the FPU is clean", kW[f]);
            CK(s == BL[C_UPDATES] && !g_escaped, "%s: nothing of the being runs on (%d escaped)", kW[f], g_escaped);
            g_useHook = 0;
            Off(kW[f]);
            CK(g_paDead && PaWhy(PAA_TAKE_HERE, 0) == kPaStop, "%s: off for the session", kW[f]);
            CK(f == 5 || BL[C_LASTWHY] == PAB_FAULT, "%s: PlayAbort(3)", kW[f]);
            Fresh();
        }
    G(0x5D5248) = 30, Snap();
    for (f = 9; f <= 10; ++f) { CK(Take(0), "%d", f), BL[C_FAULT] = f, Frames(5); CK(g_paSt == PAS_PLAY && !g_paDead, "its pointer called twice or never: still once"); BL[C_FAULT] = 0, PaAct(PAA_BACK, 0), Off("pointer"), Fresh(); }
    // the being's end has come by itself and its last update faults; an update that stays in the block keeps the places in
    CK(Take(0), "taken"), Frames(3), BL[C_FAULT] = 2, PA_I(PF_MODE) = 0;
    Frame(), CK(g_paSites > 0, "a task still runs in the block: the places stay"), Off("a fault after the end"), CK(g_paDead, "noted"), Fresh();
    CK(Take(0), "taken"), Frames(3), PA_I(PF_MODE) = 0, Frames(20);
    CK(g_paSt == PAS_COOL && g_paSites > 0, "as long as its task is there"), *(DWORD *)(g_foe[0] + 0x404) = g_paTaskFn, *(int *)(g_mover[0] + 0x98) = 0;
    G(0x10A0F44) = 3, G(0x10A1144) = 0, *(WORD *)(g_model[0] + 0xE4) = 0x11, *(WORD *)(g_model[1] + 0xE4) = 0x21;
    Off("its task went"), Fresh();
    // another enemy whose update is held to 30 steps a second runs over a borrowed place that faults
    G(0x5D5248) = 60, *(DWORD *)(g_foe[2] + 0x404) = kGateFn[0].fn, g_gateIni = 1, Jump(kGateFn[0].fn, FoeUpdate);
    for (s = 1; s < FOES; ++s) if (s != 2) *(DWORD *)(g_foe[s] + 0x404) = 0;
    Snap();
    CK(GateKind(kGateFn[0].fn) != GK_NONE && Take(0), "taken"), Frames(3), BL[C_FAULT] = 4, g_useHook = 1, g_gateTick = 1;
    Frames(2), CK(!g_escaped && g_paDead, "caught in a held update too"), g_useHook = 0;
    Off("a held update"), Fresh(), Lay(), Room(), InPlay(), g_gateIni = 0, Snap();
    // never idle: out all the same, busy goes to 0
    CK(Take(0), "taken"), Frames(3), BL[C_HOLD] = 1, BL[C_FAULT] = 1, Frames(100), CK(SH4R_PlayAs.busy, "waits"), Off("never idle after a fault"), Fresh();
    CK(Take(0), "taken"), Frames(3), BL[C_HOLD] = 1, PaAct(PAA_BACK, 0), Frames(1700), CK(SH4R_PlayAs.busy, "56 s"), Off("a button down for a minute"), Fresh();
    // a fault of Refined's own step while a being is taken, and three of them while it is played
    CK(Index(0) >= 0 && PaAct(PAA_TAKE_HERE, Index(0)), "asked"), st = g_paState, g_paState = NULL, Frame(), g_paState = st;
    CK(g_paDead && !SH4R_PlayAs.busy && Same(), "a fault while it is taken: busy is 0"), Fresh();
    CK(Take(0), "taken"), Frames(2), PaForce(PAB_FAULT), g_paFaults = 3, Frame(), CK(!SH4R_PlayAs.busy && !g_paSites && Same(), "three faults of the step: all out, busy 0"), Fresh();
    // what is not the block's goes on
    CK(Take(0), "taken"), Frames(2);
    g_foreign = 1, Frame(), g_foreign = 0;
    CK(g_escaped > 0 && !g_paDead && g_paSt == PAS_PLAY, "another enemy's own fault is not swallowed (%d)", g_escaped);
    PaAct(PAA_BACK, 0), Off("after a foreign fault"), Fresh();
    // PlayAbort: a fault at each single step, at all, with other counts of steps
    for (s = 1; s <= 17; ++s) {
        CK(Take(1), "step %d: taken", s), Frames(3);
        BL[C_FAULTSTEPS] = s == 17 ? 0x1FFFE : 1 << s;
        PaLeave(PAB_TITLE);
        CK(!PaIsMe(g_foe[1]) && !BL[C_STEP], "step %d: it came to its end", s);
        CK(BL[C_ABORTS] == (s == 17 ? 17 : 2) && !g_paDead, "step %d: %d calls", s, BL[C_ABORTS]);
        Off("a step of PlayAbort"), Fresh();
    }
    BL[C_STEPS] = 7, CK(Take(0), "7 steps"), Frames(3), PaLeave(PAB_OTHER), Off("a PlayAbort of 7 steps"), Fresh();
    BL[C_STEPS] = 30, CK(Take(0), "30 steps"), Frames(3), BL[C_FAULTSTEPS] = 0x7FFFFFFE, PaLeave(PAB_OTHER);
    CK(g_paDead && BL[C_ABORTS] == PA_ABORT_CALLS, "it never comes back: %d calls, then off", BL[C_ABORTS]);
    Off("a PlayAbort that never comes back"), Fresh();
}

// ---------------------------------------------------------------- 6. the ways out
static void TestLeave(void)
{
    static const struct { DWORD at; int v; int why; const char *what; } k[] = {
        { 0x1236D4C, 2, PAB_TITLE, "the title" }, { 0xFD5AA0, 1, PAB_LOADING, "another room" }, { 0xFD5A90, 1, PAB_LOADING, "Room 302" }, { 0xFD5BB0, 1, PAB_OTHER, "a death" },
        { 0xFD5C20, 1, PAB_OTHER, "a scene" }, { 0x10A1C34, 0x0A, PAB_OTHER, "he dies" },
    };
    int i;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) {
        const int was = G(k[i].at);
        CK(Take(0), "%s: taken", k[i].what), Frames(3);
        G(k[i].at) = k[i].v, Frame();
        CK(g_paSt >= PAS_COOL || g_paSt == PAS_OFF, "%s: at once", k[i].what);
        CK(BL[C_LASTWHY] == k[i].why, "%s: reason %d", k[i].what, BL[C_LASTWHY]);
        G(k[i].at) = was;
        Off(k[i].what), Fresh();
    }
    g_ncSet = 1, CK(PaWhyWorld() && Texts(PaWhyWorld()), "No Clip"), g_ncSet = 0;
    G(0xFD5A90) = 9, CK(PaWhyWorld() != NULL, "stage 9"), G(0xFD5A90) = 1, CK(PaWhyWorld() != NULL, "302"), G(0xFD5A90) = 4;
    g_gateHooks = 0, CK(PaWhyWorld() != NULL, "no guard, no being"), g_gateHooks = 1;
    CK(!PaWhyWorld(), "and free again (%s)", PaWhyWorld() ? PaWhyWorld() : "-");
}

// ---------------------------------------------------------------- 7. "this enemy is me", where one call shows it (the walks: playas_me_scan.py)
static void TestMe(void)
{
    BYTE *w; float *hp, own; int ty, pd, i, a, b; DWORD d; const float two = 2.0f;
    int before[8], after[8], *o, r;
    memcpy(&d, &two, 4);
    CK(Take(0), "taken"), Frames(2);
    for (r = 0; r < 2; ++r) {  // the player, then another one of the same type
        BYTE *const t = g_foe[r ? 2 : 0];
        o = r ? before : after;
        o[0] = EnmIsCopyTask(t) != 0;
        o[1] = EchoHittable(t, &w, &hp, &ty);
        g_pcDialDeal = 3.0f, o[2] = PcHitDamage(t, g_hp[r ? 2 : 0], d, NULL) == d, g_pcDialDeal = 1.0f;
    }
    CK(after[0] == 1 && before[0] == 0, "its end is no kill of yours");
    CK(after[1] == 0 && before[1] == 1, "no echo strikes it");
    CK(after[2] == 1 && before[2] == 0, "no dial on what it takes");
    {   // the same task, once as the player and once as an enemy
        BYTE *const t = g_foe[0]; unsigned char *const me = g_paPlay; const DWORD fn = *(DWORD *)(t + 0x404); const int no = FiSee(t, &pd, &own) == NULL;
        *(BYTE **)(g_place[0] + 0x14) = g_model[1], *(WORD *)(g_model[1] + 0xE4) = 0;
        a = FiSee(t, &pd, &own) != NULL, g_paPlay = NULL, b = FiSee(t, &pd, &own) != NULL, g_paPlay = me;
        CK(no && !a && b, "it never fades in: %d %d", a, b);
        g_obRead = g_obOn = 1, *(DWORD *)(t + 0x404) = 0x486030, *(short *)(t + 0x414) = 12, *(int *)(g_work[0] + 0x20) = 12;
        a = ObHides(t), g_paPlay = NULL, b = ObHides(t), g_paPlay = me;
        CK(!a && b, "it is never obscured: %d %d", a, b);
        g_obOn = 0, *(DWORD *)(t + 0x404) = fn, *(short *)(t + 0x414) = 10, *(int *)(g_work[0] + 0x20) = 10;
    }
    g_saved = 0, *(DWORD *)(g_place[0] + 0x1C) = g_paGoneFn, EnmSaveRecord(g_foe[0], 10), CK(PaIsMade(g_foe[0]) && !g_saved, "a made being is in no save");  // v3.92 MAKE: known by its end function
    *(DWORD *)(g_place[0] + 0x1C) = 0, EnmSaveRecord(g_foe[0], 10), EnmSaveRecord(g_foe[2], 10), CK(g_saved == 2, "one of the room is, and so are the others");
    i = McaList(), a = McaTargets(i, 1);
    for (b = 0; b < a; ++b) CK(g_mcaF[b].task != g_foe[0], "Defeat All leaves it");
    g_mcaFN = 1, g_mcaF[0].task = g_foe[0], g_mcaF[0].work = g_work[0], g_mcaF[0].done = 0, g_mcaFStage = 4, g_mcaFRoom = 2, McaDefeatTick(i, g_now);
    CK(!g_mcaFN && g_hp[0][0] == 50.0f, "noted before it became the player: left alone");
    g_mcaV[MCA_ESIZE] = 150.0f, McaSizes(i);
    for (b = 0; b < g_mcaSzN; ++b) CK(g_mcaSz[b].task != g_foe[0], "Enemy Size leaves it");
    CK(g_mcaSzN > 0, "and takes the others");
    g_mcaV[MCA_ESIZE] = 100.0f, McaSizes(i);
    CK(McaWhy(MCA_HITEACH) && Texts(McaWhy(MCA_HITEACH)), "Hit Each Other rests");
    PaAct(PAA_BACK, 0);
    for (i = 0; i < 100 && g_paSt; ++i) Frame();
    CK(!PaIsMe(g_foe[0]) && !EnmIsCopyTask(g_foe[0]), "and is an enemy again");
    Room(), InPlay(), Snap(), Fresh();
}

// ---------------------------------------------------------------- 8. Playable Eileen (a stand-in dsound.dll)
static HMODULE Her(const char *kind)
{
    char p[MAX_PATH];
    HMODULE h;
    List *L;
    static const struct { DWORD va; const char *fn; int len, call; } k[] = { { 0x534B2E, "T_Input", 5, 1 }, { 0x4F0CD3, "T_Exit", 5, 1 }, { 0x53ED20, "T_Any", 6, 0 } };
    int i;
    sprintf(p, "%s\\%s\\dsound.dll", g_dir, kind);
    h = LoadLibraryA(p);
    if (!h) { CK(0, "no %s", p); return NULL; }
    CK(GetModuleHandleA("dsound.dll") == h, "the stand-in is the dsound.dll");
    g_her = (Ctl *)(void *)GetProcAddress(h, "T_Ctl"), L = (List *)(void *)GetProcAddress(h, "SH4PE_Patches");
    g_her->on = g_her->want = g_her->gate = 1, g_her->busy = &SH4R_PlayAs.busy;
    for (i = 0; i < 3; ++i) {
        Jump(k[i].va, (void *)GetProcAddress(h, k[i].fn));
        if (k[i].call) *(BYTE *)k[i].va = 0xE8; else *(BYTE *)(k[i].va + 5) = 0x90;
        L->item[L->count].va = k[i].va, L->item[L->count++].len = (DWORD)k[i].len;
    }
    Snap();
    return h;
}
static void HerGone(HMODULE h) { memcpy((void *)0x534B2E, g_stock[0], 5), memcpy((void *)0x4F0CD3, g_stock[1], 5), memcpy((void *)0x53ED20, g_stock[2], 6); g_her = NULL; FreeLibrary(h); Snap(); }
static void TestHer(void)
{
    HMODULE h = Her("old");
    int i, n;
    if (!h) return;
    CK(PaHereBuild() == 5 && !strcmp(PaWhy(PAA_TAKE_HERE, 0), "Switch to Henry first.") && !Take(0) && Same(), "an older version, On: grey, nothing asked");
    g_her->on = g_her->want = 0;
    CK(Take(0), "an older version, Off: free (%s)", g_mhSay), Frames(3);
    PaAct(PAA_BACK, 0), Off("older, Off"), Fresh();
    HerGone(h);
    if ((h = Her("new")) == NULL) return;
    // the good way: she goes, the being comes, she comes back
    CK(Index(0) >= 0 && !PaWhy(PAA_TAKE_HERE, 0) && PaAct(PAA_TAKE_HERE, Index(0)), "On: it can be asked for");
    Frame(), CK(g_paSt == PAS_HER && !SH4R_PlayAs.busy, "she is asked first, not yet busy");
    Frames(3), CK(g_paSt == PAS_PLAY && !g_her->on && g_her->switches == 1, "then it is taken");
    n = g_her->inputs, i = g_her->exits, Frames(5);
    CK(g_her->inputs == n + 5 && g_her->exits == i + 5 && BL[C_INPUTS] >= 5, "her frame work and her place at the exits go on in the chain");
    PaAct(PAA_BACK, 0), Off("with her"), Frames(5);
    CK(g_her->on && g_her->switches == 2 && !g_paRet && !g_paOwed, "she is back"), CK(Same(), "her places as they were");
    // "stay Henry"
    CK(PaAct(PAA_TAKE_HERE, Index(0)), "again"), Frames(4), PaAct(PAA_HENRY, 0), Off("stay Henry"), Frames(5);
    CK(!g_her->on, "she stays away"), g_her->on = g_her->want = 1, g_her->who = 2, Fresh();
    // busy: 10 s, then the wish is taken back
    g_her->gate = 0, CK(PaAct(PAA_TAKE_HERE, Index(0)), "busy"), Frames(100), CK(g_paSt == PAS_HER, "waits"), Frames(250);
    CK(g_paSt == PAS_OFF && g_her->want == 1 && !strcmp(g_mhSay, kPaHerBusy) && Same(), "10 s, then she stays: %s", g_mhSay), g_her->gate = 1, Fresh();
    // a fit, a collapse, a grab: up to 30 s with a notice; the player may cancel
    for (i = 4; i <= 5; ++i) {
        g_her->gate = 0, g_her->gateWhy = i, CK(PaAct(PAA_TAKE_HERE, Index(0)), "a fit"), Frames(3), CK(!strcmp(g_mhSay, "Eileen is busy, one moment") && PaWaiting(), "the notice: %s", g_mhSay);
        Frames(600), CK(g_paSt == PAS_HER && !SH4R_PlayAs.busy, "20 s: still waited for");
        if (i == 4) { g_her->gate = 1, Frames(4), CK(g_paSt == PAS_PLAY, "and then taken"), PaAct(PAA_BACK, 0), Off("after a grab"), Frames(5); }
        else { Frames(330), CK(g_paSt == PAS_OFF && g_her->want == 1 && !strcmp(g_mhSay, kPaHerBusy) && Same(), "30 s: she stays: %s", g_mhSay); }
        CK(g_her->on, "On"), g_her->gate = 1, Fresh();
    }
    CK(PaAct(PAA_TAKE_HERE, Index(0)), "a fit"), g_her->gate = 0, Frames(50), CK(!PaWhy(PAA_BACK, 0) && PaAct(PAA_BACK, 0), "cancel"), Frames(3);
    CK(g_paSt == PAS_OFF && g_her->on && g_her->want == 1 && !SH4R_PlayAs.busy && Same(), "she stays, nothing was written: %s", g_mhSay), g_her->gate = 1, g_her->gateWhy = 0, Frames(5), CK(g_her->on && !g_paWishOn, "for good"), Fresh();
    // every way out with her there: busy 0, she is back
    for (i = 1; i <= 14; ++i) {
        CK(PaAct(PAA_TAKE_HERE, Index(0)), "way %d", i), Frames(4), CK(g_paSt == PAS_PLAY, "way %d: played", i);
        if (i <= 8) { BL[C_FAULT] = i, g_useHook = i == 4; if (i == 5) PaAct(PAA_BACK, 0); }
        else if (i == 9) G(0x1236D4C) = 2;
        else if (i == 10) G(0xFD5AA0) = 1;
        else if (i == 11) PaLeave(PAB_LOADING);
        else if (i == 12) BL[C_STEPS] = 30, BL[C_FAULTSTEPS] = 0x7FFFFFFE, PaLeave(PAB_OTHER);
        else if (i == 13) G(0xFD5BB0) = 1;
        else PaAct(PAA_BACK, 0);
        Frames(3), g_useHook = 0, G(0x1236D4C) = 6, G(0xFD5AA0) = G(0xFD5BB0) = 0;
        Off("a way out with her"), Frames(5), CK(!SH4R_PlayAs.busy && g_her->on, "way %d: busy %ld, she is %s", i, SH4R_PlayAs.busy, g_her->on ? "back" : "away"), CK(Same(), "way %d", i), Fresh();
    }
    // the bank of Henry's is missing: at once
    g_her->noBank = 1, CK(PaAct(PAA_TAKE_HERE, Index(0)), "no bank"), Frames(4), CK(g_paSt == PAS_OFF && !strcmp(g_mhSay, kPaHerNo) && Same(), "at once: %s", g_mhSay), g_her->noBank = 0, g_her->status = g_her->why = 0, Fresh();
    // the last boss room, both ways
    g_her->locked = 1, CK(PaAct(PAA_TAKE_HERE, Index(0)), "locked"), Frames(4);
    CK(g_paSt == PAS_OFF && g_her->on && g_her->want == 1 && !strcmp(g_mhSay, kPaHerLocked) && Same(), "she cannot go: said at once, all as it was: %s", g_mhSay);
    g_her->locked = 0, g_her->status = g_her->why = 0, Fresh();
    G(0xFD5A90) = 9, G(0xFD5A94) = 2, n = g_her->calls;
    CK(PaWhy(PAA_TAKE_HERE, 0) == kPaHerLocked && !Take(0) && g_her->calls == n, "in 9:2 she is not even asked"), G(0xFD5A90) = 4;
    CK(PaAct(PAA_TAKE_HERE, Index(0)), "a being"), Frames(4), CK(g_paSt == PAS_PLAY, "is played");
    G(0xFD5AA0) = 1, Frame(), CK(g_paSt != PAS_PLAY && BL[C_LASTWHY] == PAB_LOADING, "and is given back on the way into 9:2");
    g_her->locked = 1, G(0xFD5A90) = 9, G(0xFD5AA0) = 0, Frames(30);
    CK(g_paSt == PAS_OFF && !SH4R_PlayAs.busy && !g_her->on && g_paLater, "Henry stands there, her switch waits: %s", g_mhSay);
    CK(!memcmp((void *)0x534B2E, t_snap + 0x534B2E - LO, 5), "the places are hers again");
    g_her->locked = 0, G(0xFD5A90) = 4, Frames(5), CK(g_her->on, "in another room she comes"), Off("9:2"), Fresh();
    // she comes while a being is played
    g_her->on = g_her->want = 0, g_her->who = 1, CK(Take(0), "Off by herself"), Frames(3), g_her->on = 1, Frame(), CK(BL[C_LASTWHY] == PAB_EILEEN, "her model comes: given back"), Off("she comes"), CK(!g_paRet, "and is not asked for"), Fresh();
    // a place taken off the list
    g_her->on = g_her->want = 0, g_paHers[2].open = 0;
    CK(!strcmp(PaPlacesWhy(0, 1), "Playable Eileen uses these places.") && !Take(0) && Same(), "0x53ED20 not lent: refused as a whole");
    g_paHers[2].open = 1, CK(!PaPlacesWhy(0, 1), "lent again");
    HerGone(h);
}

// ---------------------------------------------------------------- 9. a thousand orders at random
static unsigned g_seed = 77;
static int Rnd(int n) { g_seed = g_seed * 1664525 + 1013904223; return (int)((g_seed >> 8) % (unsigned)n); }
static void TestRandom(int with)
{
    HMODULE h = with ? Her("new") : NULL;
    int i, takes = 0, seen[6] = { 0 };
    for (i = 0; i < 1000; ++i) {
        const int before = g_paSt;
        switch (Rnd(14)) {
        case 0: case 1: case 2: case 3: PaHereBuild(); if (g_paBodies) PaAct(PAA_TAKE_HERE, Rnd(g_paBodies)); break;
        case 4: case 5: PaAct(PAA_BACK, 0); break;
        case 6: PaAct(PAA_HENRY, 0); break;
        case 7: BL[C_HOLD] = !BL[C_HOLD]; break;
        case 8: G(0xFD5AA0) = !G(0xFD5AA0); break;
        case 9: G(0x1236D4C) = G(0x1236D4C) == 6 ? 2 : 6; break;
        case 10: G(0xFD5C20) = !G(0xFD5C20); break;
        case 11: BL[C_FAULTSTEPS] = 1 << (1 + Rnd(16)); break;
        case 12: G(0x5D5248) = Rnd(2) ? 30 : 60; break;
        case 13: PaLeave(1 + Rnd(5)); break;
        }
        if (h && !Rnd(20)) g_her->gate = !g_her->gate;
        if (h && !Rnd(60)) g_her->want = !g_her->want, g_her->who = 2;
        Frames(1 + Rnd(6));
        takes += g_paSt == PAS_PLAY && before != PAS_PLAY, ++seen[g_paSt];
        if (!Rnd(6)) G(0xFD5AA0) = G(0xFD5C20) = 0, G(0x1236D4C) = 6;
        if (i % 25 == 24) {  // home, and everything compared
            G(0xFD5AA0) = G(0xFD5C20) = 0, G(0x1236D4C) = 6, G(0x5D5248) = 30, BL[C_HOLD] = BL[C_FAULTSTEPS] = 0;
            if (h) g_her->gate = 1;
            g_paWishOn = 0;
            if (g_paSt == PAS_PLAY) PaAct(PAA_BACK, 0);
            if (g_paSt == PAS_HER) PaLeave(PAB_OTHER);
            Off("a random order");
            if (h) Frames(5);
        }
    }
    CK(takes > 60 && !g_paDead && !g_paFaults && !g_escaped, "%d takes, dead %d, faults %d", takes, g_paDead, g_paFaults);
    CK(SH4WM_Patches.count < 60, "the list of our own places does not grow: %lu", SH4WM_Patches.count);
    printf("  1000 orders%s: %d beings taken; states seen %d %d %d %d %d\n", h ? " with Eileen" : "", takes, seen[0], seen[1], seen[2], seen[3], seen[4]);
    Fresh();
    if (h) HerGone(h);
}

static void Lay(void)  // the exe's sections, as the loader lays them
{
    DWORD n, i;
    BYTE *const e = PaReadWhole(g_exeFile, 0x4000000, &n);
    const IMAGE_NT_HEADERS32 *nt;
    const IMAGE_SECTION_HEADER *s;
    if (!e) printf("cannot read %s\n", g_exeFile), exit(3);
    nt = (const IMAGE_NT_HEADERS32 *)(e + *(DWORD *)(e + 0x3C)), s = IMAGE_FIRST_SECTION(nt);
    for (i = 0; i < nt->FileHeader.NumberOfSections; ++i)
        if (s[i].VirtualAddress + s[i].SizeOfRawData < 0x1000000) memcpy((BYTE *)0x400000 + s[i].VirtualAddress, e + s[i].PointerToRawData, s[i].SizeOfRawData);
    HeapFree(GetProcessHeap(), 0, e);
    Jump(0x52F260, StubInput), Jump(0x4F06D0, StubExit), Jump(0x4F84A0, StubNote), Jump(0x449DD0, StubHer), Jump(0x4638E0, StubSave);
}
// ---------------------------------------------------------------- 10. v3.92 MAKE: a being made for the player
// The game's leaves here: 0x45C280 makes a task as the game does (slot, actor record, create, the enemy list), 0x52B020 ends one, a door throws the room away.
static BYTE g_andWas[3][24];
enum { MK_OK, MK_NULL, MK_FAULT, MK_FAULT_LATE, MK_WRONG, MK_NO_BODY, MK_OTHER };
static BYTE g_mWork[TP_MAX_N][0x100], g_mRec[TP_MAX_N][0x100], g_mMove[TP_MAX_N][0x100];
static float g_mHp[TP_MAX_N][4];
static struct { int n, id, unused, bits; float pos[4], yaw; DWORD update, create, destroy, draw; int aligned; float depth; } g_mk;
static int g_mkMode, g_ended, g_andNow, g_andUpd, g_andReg;
static void MCount(void) { int n = 0; BYTE *t; for (t = *(BYTE **)0xFCEFC0; t && n < 99; t = *(BYTE **)(*(BYTE **)(t + 0x408) + 0x2C)) ++n; G(0xFCEFC8) = n; }
static void MUnlink(BYTE *t)
{
    BYTE **p = (BYTE **)0xFCEFC0;
    while (*p && *p != t) p = (BYTE **)(*(BYTE **)(*p + 0x408) + 0x2C);
    if (*p) *p = *(BYTE **)(*(BYTE **)(t + 0x408) + 0x2C);
    MCount();
}
static void __cdecl StubEnd(BYTE *t)  // ActorDestroy
{
    BYTE *const rec = *(BYTE **)(t + 0x41C);
    const DWORD fn = rec ? *(DWORD *)(rec + 0x1C) : 0;
    if (fn) ((void(__cdecl *)(void *))(ULONG_PTR)fn)(t);
    MUnlink(t), memset(t, 0, TP_REC), ++g_ended;
}
static void __cdecl StubAbort(BYTE *t) { MUnlink(t), memset(t, 0, TP_REC), ++g_ended; }
static void __cdecl StubRecDel(BYTE *r) { memset(r, 0, 0x50); }
static BYTE *__cdecl StubMake(int id, int unused, const float *pos, float yaw, int bits, DWORD update, DWORD create, DWORD destroy, DWORD draw)
{
    int i;
    BYTE *t, *w, **p;
    ++g_mk.n, g_mk.id = id, g_mk.unused = unused, g_mk.bits = bits, g_mk.yaw = yaw, g_mk.update = update, g_mk.create = create, g_mk.destroy = destroy, g_mk.draw = draw;
    memcpy(g_mk.pos, pos, 16), g_mk.aligned = !((DWORD)(ULONG_PTR)pos & 15), g_mk.depth = GF(0x10A1B78);
    *(BYTE *)0x13D80C7 ^= 0xFF, *(BYTE *)0x13D80E7 ^= 0xFF, *(BYTE *)0x13D80FA ^= 0xFF, *(BYTE *)0x13D8143 ^= 0xFF;  // as some kinds do
    if (g_mkMode == MK_OTHER) {  // it does not come, but in the same call somebody else does
        *(short *)(ENM_RECORDS + 0x50 * 62 + 0x26) = 1, *(int *)(ENM_RECORDS + 0x50 * 62 + 0x20) = 0x77;
        t = TaskSlotAt(150), *(DWORD *)(t + 0x404) = (DWORD)(ULONG_PTR)FoeUpdate, *(BYTE **)(t + 0x408) = g_mWork[150], *(BYTE **)(t + 0x41C) = g_mRec[150], *(int *)(g_mRec[150] + 0x2C) = 0x77;
    }
    if (g_mkMode == MK_NULL || g_mkMode == MK_OTHER) { *(short *)(ENM_RECORDS + 0x50 * 63 + 0x26) = 1, *(int *)(ENM_RECORDS + 0x50 * 63 + 0x20) = 9; return NULL; }
    for (i = 60; *(DWORD *)(TaskSlotAt(i) + 0x404); ++i) {}
    t = TaskSlotAt(i), w = g_mWork[i], memset(t, 0, TP_REC), memset(w, 0, 0x100), memset(g_mRec[i], 0, 0x100), memset(g_mMove[i], 0, 0x100);
    *(DWORD *)(t + 0x404) = update, *(BYTE **)(t + 0x41C) = g_mRec[i], *(DWORD *)(g_mRec[i] + 0x1C) = destroy, *(int *)(g_mRec[i] + 0x2C) = 7;
    if (g_mkMode == MK_FAULT) G(0xFD5A94) = 99, *(volatile int *)16 = 1;
    *(BYTE **)(t + 0x408) = w, *(BYTE **)(w + 0x38) = g_mMove[i], *(float **)(w + 0x34) = g_mHp[i], g_mHp[i][0] = g_mHp[i][1] = 80.0f;
    *(int *)(w + 0x3C) = 1, *(int *)(w + 0x40) = bits >> 8, *(int *)(w + 0x20) = g_mkMode == MK_WRONG ? 4 : g_paNow.type, *(short *)(t + 0x414) = (short)g_paNow.type;
    memcpy(w, pos, 12);
    for (p = (BYTE **)0xFCEFC0; *p; p = (BYTE **)(*(BYTE **)(*p + 0x408) + 0x2C)) {}
    *p = t, MCount();
    if (g_andNow) ((void(__cdecl *)(void *))(ULONG_PTR)create)(t);
    if (g_mkMode == MK_FAULT_LATE) *(volatile int *)16 = 1;
    return t;
}
static signed char g_fHere[32]; static int g_fSlots, g_fReads, g_fRefuse, g_fAt;  // the room's files by kind; the extra places in use
static int TFilesHere(int kind, int look) { (void)look; return g_fHere[kind & 31]; }
static int TFilesLoad(int kind, int look, int *kb)
{
    (void)look, *kb = 0, g_fAt = g_paSt;
    CK(!*(DWORD *)0xFCEFC0, "files are read only while the room is empty");
    if (g_fHere[kind]) return 1;
    if (g_fRefuse || g_fSlots >= 16) { g_enmFilesWhy = "16 extra files in this room already"; return 0; }
    g_fHere[kind] = 1, ++g_fSlots, ++g_fReads, *kb = 100;
    return 1;
}
static BYTE *g_oldSlot;
static void MRoom(int foes)  // enemies of the new room; the first one gets the very slot the old being had
{
    int i;
    BYTE **p = (BYTE **)0xFCEFC0;
    *p = NULL;
    for (i = 0; i < foes; ++i) {
        BYTE *const t = !i && g_oldSlot ? g_oldSlot : TaskSlotAt(100 + i); const int s = (int)((DWORD)(ULONG_PTR)t - TP_BASE) / TP_REC; BYTE *const w = g_mWork[s];
        memset(t, 0, TP_REC), memset(w, 0, 0x100), memset(g_mRec[s], 0, 0x100), memset(g_mMove[s], 0, 0x100);
        *(DWORD *)(t + 0x404) = (DWORD)(ULONG_PTR)FoeUpdate, *(BYTE **)(t + 0x408) = w, *(BYTE **)(t + 0x41C) = g_mRec[s], *(int *)(g_mRec[s] + 0x2C) = 0x2000 + i;
        *(short *)(t + 0x410) = 1, *(BYTE **)(w + 0x24) = w, *(int *)(w + 0x20) = 10, *(int *)(w + 0x3C) = 1, *(BYTE **)(w + 0x38) = g_mMove[s], *(float **)(w + 0x34) = g_mHp[s], g_mHp[s][0] = g_mHp[s][1] = 50.0f, ((float *)w)[0] = 900.0f + i;
        *p = t, p = (BYTE **)(w + 0x2C);
    }
    MCount();
}
static void Gone(void) { int i; for (i = 0; i < g_tpN; ++i) if (*(DWORD *)(TaskSlotAt(i) + 0x404)) { if (PaIsMade(TaskSlotAt(i))) g_oldSlot = TaskSlotAt(i); StubEnd(TaskSlotAt(i)); } }
static void Door(int stage, int room, int files, int foes)
{
    g_oldSlot = NULL;
    G(0xFD5AA4) = room, Frame(), Frame();
    Gone(), G(0xFCEFC0) = 0, MCount();
    memset(g_fHere, 0, sizeof g_fHere), g_fSlots = files;
    G(0xFD5A90) = stage, G(0xFD5A94) = room;
    PaRoomLoad(room, 1), PaRoomLoad(room, 0);
    MRoom(foes), G(0xFD5AA4) = 0;
}
static int MLive(void) { int i, n = 0; for (i = 0; i < g_tpN; ++i) n += PaIsMade(TaskSlotAt(i)) && *(DWORD *)(TaskSlotAt(i) + 0x404) != PA_GONE_STEP && g_mHp[i][0] > 0.0f; return n; }
static int MBodies(void) { int i, n = 0; for (i = 0; i < g_tpN; ++i) n += PaIsMade(TaskSlotAt(i)); return n; }
static int Stock(DWORD a, DWORD b)
{
    for (; a < b; ++a) if (*(BYTE *)a != t_snap[a - LO]) { printf("  %08lX: %02X, was %02X\n", a, *(BYTE *)a, t_snap[a - LO]); return 0; }
    return 1;
}
static void MClean(const char *what)  // Henry again, and nothing of it anywhere
{
    int i, rec = 0;
    for (i = 0; i < 400 && (g_paSt != PAS_OFF || SH4R_PlayAs.busy); ++i) Frame();
    Frame();
    CK(g_paSt == PAS_OFF && !SH4R_PlayAs.busy && !g_paPlay && !PaSaveWhy(), "%s: over, saves are open (state %d, busy %ld)", what, g_paSt, SH4R_PlayAs.busy);
    CK(!MLive(), "%s: nobody left behind: %d", what, MLive());
    CK(MBodies() || (!g_paSites && !g_paHeld), "%s: no place left taken: %d", what, g_paSites);
    if (!g_paSites) CK(Stock(0x401000, 0x5B7000) && Stock(0x615340, 0x617000), "%s: the game's code as it was", what);
    for (i = 0; i < 64; ++i) rec += *(short *)(ENM_RECORDS + 0x50 * i + 0x26) != 0;
    CK(!rec, "%s: %d record(s) left", what, rec);
    CK(G(0x10A0F44) == 3 && !G(0x10A1144) && !(*(WORD *)(g_model[0] + 0xE4) & 6) && !(*(WORD *)(g_model[1] + 0xE4) & 6) && !g_paNoDoors, "%s: Henry stands there as before", what);
    CK(Stock(0x13D80A0, 0x13D8170), "%s: the story bytes", what);
}
static void MFresh(void)
{
    Fresh(), PaNextOff(), g_mkMode = MK_OK, g_fRefuse = 0, g_paStayHenry = 0, g_paHp = 0;
    memset((void *)TP_BASE, 0, TP_REC * g_tpN), memset(g_fHere, 1, sizeof g_fHere), g_fSlots = 0, g_oldSlot = NULL;
    g_paSites ? PaPlacesBack() : (void)0, PaFree(), InPlay(), MRoom(2);
    G(0xED73E4) = 1408, G(0xED73EC) = 1408, G(0x5D5248) = 30, G(0xFD5BA4) = 1, G(0x10A1138) = G(0x10A1148) = 0, ++g_paLoadN, Snap();
}
static int MTake(int kind) { if (!PaAct(PAA_TAKE_KIND, PA_ARG(PaKindOf(kind), 0))) return 0; Frames(4); return g_paSt == PAS_PLAY && PA_I(PF_TASK) != 0; }
#define ME ((BYTE *)(ULONG_PTR)PA_I(PF_TASK))
#define MEHP (g_mHp[((DWORD)(ULONG_PTR)ME - TP_BASE) / TP_REC])

static void TestMake(void)
{
    static const int kK[6] = { 10, 14, 7, 5, 2, 6 }, kEntry[6] = { 0, PAE_ANDREW, 0, PAE_WALLMAN, PAE_STOOL, PAE_WHEELCHAIR };
    int i, k, n;
    BYTE *t;
    for (i = 0; i < 6; ++i) {  // each kind: what the game is handed, who it is from the first moment
        const DWORD *const row = PA_ROW(kK[i]);
        MFresh(), n = g_mk.n;
        CK(!PaWhy(PAA_TAKE_KIND, PA_ARG(PaKindOf(kK[i]), 0)), "kind %d: %s", kK[i], PaWhy(PAA_TAKE_KIND, PA_ARG(PaKindOf(kK[i]), 0)));
        GF(0x10A0F60) = 11, GF(0x10A0F64) = 22, GF(0x10A0F68) = 33;
        CK(MTake(kK[i]) && g_mk.n == n + 1, "kind %d: made once (%s)", kK[i], g_mhSay);
        CK(g_mk.id == 0 && !g_mk.unused && g_mk.bits == 0 && g_mk.yaw == 0.5f && g_mk.pos[0] == 11 && g_mk.pos[1] == 22 && g_mk.pos[2] == 33 && g_mk.pos[3] == 1 && g_mk.aligned, "kind %d: the arguments", kK[i]);
        CK(g_mk.update == row[0] && g_mk.draw == row[3] && g_mk.create == (kEntry[i] ? (DWORD)(ULONG_PTR)g_paMem + g_paFile.at[kEntry[i]] : row[1]), "kind %d: its four functions", kK[i]);
        CK(g_mk.destroy == (DWORD)(ULONG_PTR)g_paMem + g_paFile.at[PAE_GONE], "kind %d: it always ends through SpawnGone", kK[i]);
        CK(Stock(0x13D80A0, 0x13D8170), "kind %d: the story bytes are put back", kK[i]);
        t = ME, CK(PaIsMe(t) && PaIsMade(t) && EnmIsCopyTask(t) && !strcmp(PaYou(), PaLookName(PaKindOf(kK[i]), 0)) && PaSaveWhy(), "kind %d: it is me", kK[i]);
        g_saved = 0, EnmSaveRecord(t, kK[i]), EnmSaveRecord(*(BYTE **)0xFCEFC0, 10), CK(g_saved == 1, "kind %d: in no save; the room's own is", kK[i]);
        k = BL[C_UPDATES], Frames(5), CK(BL[C_UPDATES] >= k + 4, "it lives"), k = BL[C_GONES];
        PaAct(PAA_BACK, 0), MClean("back"), CK(BL[C_GONES] == k + 1 && !MBodies(), "kind %d: it ended through SpawnGone: %d", kK[i], BL[C_GONES]);
    }
    {   // the looks; the depth that is lent in 2:3
        MFresh(), PaAct(PAA_TAKE_KIND, PA_ARG(PaKindOf(10), 1)), Frames(3), CK(g_mk.bits == 0x100 && !strcmp(PaYou(), "Made 10B"), "its second look: %X", g_mk.bits), PaAct(PAA_BACK, 0), MClean("look");
        for (i = 0; i < 4; ++i) { PaKind q; float at[4] = { 1, 2, 3, 1 }; static const int kD[4] = { 12, 9, 10, 12 };
            memset(&q, 0, sizeof q), q.kind = kD[i], G(0xFD5A90) = 2, G(0xFD5A94) = i == 3 ? 4 : 3, GF(0x10A1B78) = 5.0f, g_paNow.type = kD[i];
            t = PaMake(&q, 0, at, 0), CK(g_mk.depth == (i == 0 ? 200.0f : i == 1 ? 100.0f : 5.0f) && GF(0x10A1B78) == 5.0f, "kind %d: the depth %g, then %g", kD[i], g_mk.depth, GF(0x10A1B78)), StubEnd(t); }
        CK(PaPend(30) == 90 && PaPend(60) == 90 && PaPend(120) == 180 && PaPend(180) == 270, "1.5 s at every rate");
    }
    for (i = 30; i <= 180; i += i == 30 ? 30 : 60) { MFresh(), G(0x5D5248) = i, PaAct(PAA_TAKE_KIND, PA_ARG(0, 0)), PaTick(), CK(g_paSt == PAS_PLAY && PA_I(PF_PEND) == PaPend(i), "%d a second: %d frames unseen", i, PA_I(PF_PEND)), PaAct(PAA_BACK, 0), MClean("rate"); }
    // it falls: the body stays, saves are open, its places stay until it is gone
    for (i = 0; i < 3; ++i) {
        static const int kF[3] = { 7, 14, 10 }, kLeft[3] = { 1, 9, 0 };
        MFresh(), CK(MTake(kF[i]), "taken"), t = ME, MEHP[0] = 0;
        if (i == 2) *(DWORD *)(t + 0x404) = (DWORD)(ULONG_PTR)g_paMem + g_paFile.at[PAE_GONE];  // (the block had an update of its own on it)
        Frames(3), CK(PaIsMe(t), "falling, it is still me"), Frames(110);
        CK(g_paSt == PAS_OFF && !PaSaveWhy() && !SH4R_PlayAs.busy && !g_paNextOn, "kind %d fell: Henry, and saves are open (state %d)", kF[i], g_paSt);
        CK(g_paSites == kLeft[i] && g_paHeld == kLeft[i] && MBodies() == 1, "kind %d: %d places stay for its body", kF[i], g_paSites);
        CK(!PaIsMe(t) && PaIsMade(t) && EnmIsCopyTask(t) && *(DWORD *)(t + 0x404) == PA_ROW(kF[i])[0], "kind %d: an ordinary body with an update of the game's", kF[i]);
        g_saved = 0, EnmSaveRecord(t, kF[i]), CK(!g_saved, "and in no save");
        if (kLeft[i]) {  // another being meanwhile, one of the same kind, and back
            CK(!PaPlacesWhyM(PaKindOf(kF[i]), 1, 1) && MTake(kF[i]) && g_paSites > 20, "a second one beside the body (%s)", g_mhSay), PaAct(PAA_BACK, 0), MClean("a second one"), CK(g_paSites == kLeft[i], "the body's places stay on: %d", g_paSites);
            CK(MTake(10), "another kind"), PaAct(PAA_BACK, 0), MClean("another kind"), CK(g_paSites == kLeft[i], "still: %d", g_paSites);
        }
        if (i == 0) { Door(4, 3, 0, 2), Frames(2); }
        else { StubEnd(t), Frames(2); }
        CK(!g_paSites && !g_paHeld, "gone: all places are back"), MClean("the body went");
    }
    MFresh(), CK(MTake(10), "taken"), PaForce(PAB_OTHER), CK(!MLive(), "nobody lives on");
    for (n = i = 0; i < g_tpN; ++i) n += *(DWORD *)(TaskSlotAt(i) + 0x404) == PA_GONE_STEP;
    PaTick(), PaTick(), PaTick(), CK(n == 1 && g_paSites && SH4R_PlayAs.busy, "one is just ending: its places wait for it: %d, %d", n, g_paSites), MClean("ended");
    {   // one of a borrowed helper place faults below another enemy while only the body lies there
        MFresh(), CK(MTake(7), "taken"), MEHP[0] = 0, Frames(120), CK(PaGuarded() && !PaMeNow(), "the guard stays with the places");
        g_paSick = 1, g_paDead = 1, Frames(3), CK(!g_paSick, "a fault of it is looked after"), g_paDead = 0, Door(4, 4, 0, 1), MClean("a fault beside a body");
    }
}
static void TestLimits(void)
{
    static const struct { DWORD at; int v; const char *say; } k[] = { { 0xFCEFC8, 20, "Too many enemies are here." }, { 0xED73E4, 639, "There is no room for one more here." }, { 0xFD5A90, 9, "Not in this world." }, { 0xFD5A90, 1, "Not in Room 302." },
        { 0xFD5A90, 12, "It cannot be in this world." }, { 0x10A1148, 1, "Not while he is held." }, { 0x10A1138, 1, "Not during a scene." } };
    int i, n;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) {
        const char *w;
        MFresh(), n = g_mk.n, G(k[i].at) = k[i].v, w = PaWhy(PAA_TAKE_KIND, 0);
        CK(w && !strcmp(w, k[i].say) && Texts(w), "limit %d: %s", i, w ? w : "-");
        CK(!PaAct(PAA_TAKE_KIND, 0), "refused"), Frames(3), CK(g_mk.n == n && !g_paWishOn && !g_paNextOn, "nothing is made");
        InPlay(), MCount();
    }
    MFresh(), G(0xED73E4) = 640, CK(!PaWhy(PAA_TAKE_KIND, 0), "640 free bones are enough for 100"), G(0xFCEFC8) = 19, CK(!PaWhy(PAA_TAKE_KIND, 0), "19 enemies too");
    MFresh(), CK(!strcmp(PaWhy(PAA_TAKE_KIND, PA_ARG(PaKindOf(20), 0)), "She is not with you.") && !PaAct(PAA_TAKE_KIND, PA_ARG(PaKindOf(20), 0)), "Eileen is never made");
    g_withHer = 1, G(0xFCE6B4) = (int)(ULONG_PTR)TaskSlotAt(100), CK(PaWhy(PAA_TAKE_KIND, PA_ARG(PaKindOf(20), 0)) != NULL, "not even when she is here"), g_withHer = 0;
    MFresh(), g_fHere[10] = 0, ++g_paLoadN, g_filesCan = 0, CK(!strcmp(PaWhy(PAA_TAKE_KIND, 0), "It cannot be brought into this room."), "no loader"), g_filesCan = 1, CK(!PaWhy(PAA_TAKE_KIND, 0), "behind the next door");
}
static void MNotHere(const char *what, int notice)
{
    CK(g_paSt == PAS_OFF || g_paSt == PAS_COOL, "%s: Henry at once (state %d)", what, g_paSt);
    CK(!(*(WORD *)(g_model[0] + 0xE4) & 6), "%s: he is seen", what), Frames(4);
    if (notice) CK(!strcmp(g_mhSay, kPaNotHere) && Texts(g_mhSay), "%s: the notice: %s", what, g_mhSay);
    MClean(what), CK(g_paNextOn && PaNextDoor() && !PaWhy(PAA_BACK, 0), "%s: it is wished for", what);
}
static void TestDoors(void)
{
    int i, n;
    float hp;
    MFresh(), g_fHere[10] = 0, ++g_paLoadN, n = g_mk.n;  // its files are not here
    CK(PaAct(PAA_TAKE_KIND, 0) && !strcmp(g_mhSay, kPaDoor) && !strcmp(PaNextDoor(), "Made 10A"), "behind the next door: %s", g_mhSay);
    Frames(60), CK(g_paSt == PAS_OFF && !SH4R_PlayAs.busy && !g_paSites && !PaSaveWhy() && g_mk.n == n && Stock(0x401000, 0x5B7000), "until then nothing is taken, saves are open");
    i = g_fReads, Door(4, 3, 0, 2), CK(g_fReads == i + 1, "its files come with the room"), Frames(6), CK(g_paSt == PAS_PLAY && PaIsMe(ME) && g_mk.n == n + 1 && !g_paNextOn, "and it is there (state %d)", g_paSt);
    // through doors with it: the same health, one body, never the new room's enemy in its old slot
    MEHP[0] = 32.0f, Frames(3), hp = PaHealth(), CK(hp > 39.0f && hp < 41.0f, "40 %%: %g", hp);
    for (i = 0; i < 5; ++i) {
        BYTE *const old = ME;
        Door(4 + (i == 3), 5 + i, i, 3);
        CK(g_paSt == PAS_PLAY && SH4R_PlayAs.busy && !PaIsMe(old) && !PaIsMe(*(BYTE **)0xFCEFC0) && !PaIsMe(g_oldSlot), "door %d: nobody of the new room is me", i);
        Frames(6), CK(g_paSt == PAS_PLAY && PA_I(PF_TASK) && PaIsMe(ME) && MBodies() == 1 && fabsf(PaHealth() - 40.0f) < 1.0f, "door %d: the same again, %g %%", i, PaHealth());
        CK(*(DWORD *)(g_oldSlot + 0x404) == (DWORD)(ULONG_PTR)FoeUpdate, "door %d: the enemy in its old slot was not touched", i);
    }
    // it cannot be in the next room: the loader, the world, too many, no bones, 302
    for (i = 0; i < 6; ++i) {
        n = g_mk.n;
        if (i == 0) Door(4, 11, 16, 2);
        else if (i == 1) Door(12, 1, 0, 2);
        else if (i == 2) Door(4, 12, 0, 20);
        else if (i == 3) { G(0xED73E4) = 500; Door(4, 13, 0, 2); }
        else if (i == 4) Door(1, 1, 0, 0);
        else { g_fRefuse = 1; Door(4, 15, 0, 2); }
        if (i == 2 || i == 3) Frames(2);  // (known only once the room's enemies stand)
        MNotHere(i == 0 ? "16 files" : i == 1 ? "world 12" : i == 2 ? "20 enemies" : i == 3 ? "no bones" : i == 4 ? "Room 302" : "the loader", 1);
        CK(g_mk.n == n, "nothing was made");
        g_mhSay[0] = 0, Door(4, 20, 16, 2), Frames(5), CK(!g_mhSay[0] && g_paNextOn, "%d: a second room where it cannot be: no second notice: %s", i, g_mhSay);
        G(0xED73E4) = 1408, g_fRefuse = 0, Door(4, 21 + i, 0, 2), Frames(8), CK(g_paSt == PAS_PLAY && PaIsMe(ME) && fabsf(PaHealth() - 40.0f) < 1.0f, "%d: behind a good door it is there again, %g %%", i, PaHealth());
    }
    // v3.104.0 PLAYASFIX (F3): wished for, and no room will have it: said once, the page says it, after three rooms the wish is over
    PaAct(PAA_BACK, 0), Frames(8), MFresh(), g_fHere[10] = 0, ++g_paLoadN, CK(PaAct(PAA_TAKE_KIND, 0) && g_paNextOn && !PaMissed(), "wished for");
    for (i = 0; i < 3; ++i) {
        g_mhSay[0] = 0, g_fHere[10] = 0, g_fRefuse = 1, Door(4, 40 + i, 0, 2), Frames(5);
        CK(i == 2 ? !g_paNextOn && !PaNextDoor() && !strcmp(g_mhSay, kPaNever) : g_paNextOn && PaMissed() == i + 1 && !strcmp(g_mhSay, i ? "" : kPaNotHere), "room %d without it: %s", i, g_mhSay);
    }
    g_fRefuse = 0, Door(4, 44, 0, 2), Frames(8), CK(g_paSt == PAS_OFF, "nobody comes any more");
    MFresh(), g_filesNone = 10, CK(!strcmp(PaWhy(PAA_TAKE_KIND, 0), "This game has no files for it.") && !PaAct(PAA_TAKE_KIND, 0) && !g_paNextOn, "no such model: grey"), g_filesNone = -1;
    MFresh(), CK(MTake(10), "made again"), MEHP[0] = 32.0f, Frames(3);
    // a second door before the one who was wished for has come
    for (i = 0; i < 6; ++i) {
        MFresh(), g_fHere[10] = 0, ++g_paLoadN, CK(PaAct(PAA_TAKE_KIND, 0) && g_paNextOn, "wished for"), Door(4, 3, 0, 2);
        if (i) Frames(i);
        Door(4, 4, 0, 2), Frames(12), CK(g_paSt == PAS_PLAY && PaIsMe(ME) && MBodies() == 1 && SH4R_PlayAs.busy && PaSaveWhy(), "a second door %d pictures after the first: there, once (state %d, %d)", i, g_paSt, MBodies());
        PaAct(PAA_BACK, 0), MClean("a second door"), CK(!PaSaveWhy(), "saves open");
    }
    // the way back right at a door, cancel, another wish
    PaAct(PAA_BACK, 0), Door(4, 30, 0, 2), Frames(8), MClean("back at a door"), CK(!g_paNextOn, "and not wished for");
    MFresh(), g_fHere[10] = 0, ++g_paLoadN, PaAct(PAA_TAKE_KIND, 0), Frames(3), CK(PaAct(PAA_BACK, 0) && !PaNextDoor(), "cancelled"), Door(4, 3, 0, 2), Frames(9), CK(g_paSt == PAS_OFF && !g_fHere[10], "nobody comes, no file is read");
    MFresh(), g_fHere[10] = 0, ++g_paLoadN, PaAct(PAA_TAKE_KIND, 0), CK(PaAct(PAA_TAKE_KIND, PA_ARG(PaKindOf(7), 0)) && !g_paNextOn, "another one that is here"), Frames(4), CK(g_paNow.type == 7, "is taken"), PaAct(PAA_BACK, 0), MClean("another");
    // five tries, a being that the block does not take, one that never comes
    MFresh(), g_mkMode = MK_NULL, n = g_mk.n, PaAct(PAA_TAKE_KIND, 0), Frames(100), CK(g_mk.n == n + 5, "five tries: %d", g_mk.n - n), MNotHere("five tries", 1);
    g_mhSay[0] = 0, n = g_mk.n, Door(4, 23, 0, 2), Frames(110), CK(g_mk.n == n + 5 && !strstr(g_mhSay, kPaNotHere) && g_paNextOn, "five tries behind the next door too: no second notice: %s", g_mhSay), MClean("ten tries");
    MFresh(), g_mkMode = MK_WRONG, PaAct(PAA_TAKE_KIND, 0), Frames(100), MNotHere("something else was made", 1);
    MFresh(), BL[C_NOTAKE] = 1, PaAct(PAA_TAKE_KIND, 0), Frames(2), CK(g_paBorn && PaIsMe((void *)g_paBorn), "made, not yet noted: it is me already"), Frames(3), CK(MLive() == 1, "one"), Frames(120), MNotHere("not taken", 1);
    // Enemies has failed for the session: no file is read
    MFresh(), CK(MTake(10), "taken"), Gone(), G(0xFCEFC0) = 0, G(0xFD5A94) = 9, PaRoomLoad(9, 0), MRoom(2), Frames(3), MClean("no loader at the door"), CK(g_paNextOn, "wished for");
    // the same room again
    MFresh(), CK(MTake(10), "taken"), Door(4, 2, 0, 2), Frames(120), CK(g_paSt == PAS_PLAY && MBodies() == 1 && PaIsMe(ME), "the same room loaded anew: there again (state %d, %s)", g_paSt, g_mhSay), PaAct(PAA_BACK, 0), MClean("the same room");
}
static void TestMakeFaults(void)
{
    int i, j, k;
    for (i = MK_FAULT; i <= MK_FAULT_LATE; ++i) {
        MFresh(), g_mkMode = i, k = BL[C_GONES], PaAct(PAA_TAKE_KIND, 0), Frame(), Frame();
        CK(!MBodies() && BL[C_GONES] == k, "half made: broken off at once, as the game does, not ended as a whole one: %d, %d", MBodies(), BL[C_GONES] - k), Frame();
        CK(g_paDead && !g_escaped && G(0xFD5A94) == 2, "a fault while it is made: caught, off for the session"), MClean("a fault while it is made"), CK(!MBodies() && !g_paNextOn, "nobody lies there: %d", MBodies());
    }
    for (i = 1; i <= 8; ++i) { MFresh(), CK(MTake(10), "taken"), BL[C_FAULT] = i, g_useHook = i == 4; if (i == 5) PaAct(PAA_BACK, 0); Frames(4), g_useHook = 0, BL[C_FAULT] = 0, MClean("a fault of a made one"), CK(g_paDead && !MBodies(), "fault %d: it is gone", i); }
    for (i = 1; i <= 17; ++i) { MFresh(), CK(MTake(10), "taken"), Frames(2), BL[C_FAULTSTEPS] = i == 17 ? 0x1FFFE : 1 << i, PaLeave(PAB_OTHER), MClean("a step of PlayAbort, a made one"); }
    // each way out in each state: wished for, being made, played, given back, lying there
    for (i = 0; i < 5; ++i) for (j = 0; j < 5; ++j) {
        static const char *const kS[5] = { "wished for", "being made", "played", "given back", "lying there" }, *const kW[5] = { "a load", "the title", "a death", "a scene", "a loaded game" };
        char s[80];
        sprintf(s, "%s, %s", kS[i], kW[j]), MFresh();
        if (i == 0) g_fHere[10] = 0, ++g_paLoadN, PaAct(PAA_TAKE_KIND, 0), Frames(2);
        else if (i == 1) g_mkMode = MK_NULL, PaAct(PAA_TAKE_KIND, 0), Frames(5);
        else { CK(MTake(i == 4 ? 7 : 10), "%s", s); if (i == 3) BL[C_HOLD] = 1, PaAct(PAA_BACK, 0), Frames(4); if (i == 4) MEHP[0] = 0, Frames(110); }
        CK(g_paSt == (i == 0 || i == 4 ? PAS_OFF : i == 3 ? PAS_COOL : PAS_PLAY), "%s: the state %d", s, g_paSt);
        if (j == 0) PaLeave(PAB_LOADING);
        else if (j == 1) G(0x1236D4C) = 2;
        else if (j == 2) G(0x10A1C34) = 0x0A;
        else if (j == 3) G(0xFD5C20) = 1;
        else G(0xFD5A74) = 1;
        Frames(3), CK(g_paSt != PAS_PLAY && g_paSt != PAS_STOP, "%s: at once", s), CK(!(*(WORD *)(g_model[0] + 0xE4) & 6), "%s: Henry is seen", s);
        if (j != 3) { CK(!g_paNextOn && !g_paWishOn, "%s: the wish is over", s); }
        BL[C_HOLD] = 0, g_mkMode = MK_OK, G(0x1236D4C) = 6, G(0x10A1C34) = G(0xFD5C20) = G(0xFD5A74) = 0;
        if (j == 3 && (i == 1 || i == 2)) { for (k = 0; k < 60 && !(g_paSt == PAS_PLAY && PA_I(PF_TASK)); ++k) Frame(); CK(g_paSt == PAS_PLAY && PaIsMe(ME), "%s: after it the same again (%s)", s, g_mhSay), PaAct(PAA_BACK, 0); }
        MClean(s), CK(g_paNextOn == (i == 0 && j == 3), "%s: wished for %d", s, g_paNextOn);
    }
}

// ---- Andrew beside the Randomizer's own three jumps
static void __cdecl AndCreate(void *t) { ++g_andReg; CK((*(BYTE *)0x13D816C & 0x20) && (*(BYTE *)0x13D80FC & 0x10), "his create sees his story as told"); (void)t; }
static void __cdecl AndUpdate(void *t) { (void)t, ++g_andUpd; }
static void TestAndrew(void)
{
    static const DWORD kSix[7] = { 0x478758, 0x47A3F1, 0x47AB09, 0x47AB39, 0x47AFF5, 0x47B124, 0x5437A0 };
    BYTE *t, b[2];
    int i, n, reg;
    MFresh(), CK(!PaAndrewOurs() && MTake(14), "without our jumps"), CK(*(BYTE *)0x47DBA0 != t_snap[0x47DBA0 - LO] && *(BYTE *)0x56B240 != t_snap[0x56B240 - LO], "the whole of group 30, and SpawnAndrew"), PaAct(PAA_BACK, 0), MClean("no jumps");
    RmAndInstall(), CK(g_rmAnWrap && PaAndrewOurs(), "the Randomizer's jumps are in: %s", g_rmAnWhy);
    Jump(0x47DBAD, AndUpdate), Jump(0x47B4E6, AndCreate), memcpy(g_rmAnStub, "\x90\x90\x90\x90\x90\x90", 6);
    b[0] = *(BYTE *)0x13D816C, b[1] = *(BYTE *)0x13D80FC, *(BYTE *)0x13D816C &= ~0x20, *(BYTE *)0x13D80FC &= ~0x10, g_andNow = 1;
    MFresh(), memset(&g_rmAnReg, 0, sizeof g_rmAnReg);
    CK(!PaPlacesWhyM(PaKindOf(14), 1, 1), "he can be made: %s", PaPlacesWhyM(PaKindOf(14), 1, 1)), n = g_andReg;
    CK(MTake(14) && g_andReg == n + 1, "made by the game's own create"), t = ME;
    CK(g_mk.create == RM_AN_CREATE && Stock(0x47DBA0, 0x47DBA7) && Stock(0x56B240, 0x56B245) && Stock(0x47B4E0, 0x47B4E6), "through our jump, which nobody wrote over");
    for (i = 0; i < 7; ++i) CK(memcmp((void *)kSix[i], t_snap + kSix[i] - LO, 5), "%08lX is borrowed", kSix[i]);
    for (reg = i = 0; i < RM_AN_REG_N; ++i) reg += g_rmAnReg.t[i] == t;
    CK(reg == 1, "registered once: %d", reg);
    CK(!(*(BYTE *)0x13D816C & 0x20) && !(*(BYTE *)0x13D80FC & 0x10), "the story bytes are back");
    Frames(2), RmAndRegSweep(), CK(PaInBlock(*(DWORD *)(t + 0x404)) && RmAndRegHas(&g_rmAnReg, t), "another Andrew is made: the played one stays registered");
    n = g_andUpd, RmAndUpdate(t), CK(g_andUpd == n + 1, "his update runs without the story"), RmAndUpdate(TaskSlotAt(100)), CK(g_andUpd == n + 1, "nobody else's does");
    MEHP[0] = 0, Frames(120), CK(g_paSt == PAS_OFF && g_paSites == 7, "he fell: his seven places stay: %d", g_paSites);
    n = g_andUpd, Frames(3), CK(g_andUpd == n + 3 && *(DWORD *)(t + 0x404) == RM_AN_UPDATE, "and he is updated on, by the game's task loop: %d", g_andUpd - n);
    Door(4, 3, 0, 1), MClean("Andrew"), g_andNow = 0;
    *(BYTE *)0x47B4E0 = 0xCC, CK(PaPlacesWhyM(PaKindOf(14), 1, 1) != NULL, "a half of the jumps: refused"), *(BYTE *)0x47B4E0 = 0xE9;
    *(BYTE *)0x13D816C = b[0], *(BYTE *)0x13D80FC = b[1];
    memcpy((void *)0x47B4E0, g_andWas[0], 16), memcpy((void *)0x47DBA0, g_andWas[1], 24), memcpy((void *)0x47AEA0, g_andWas[2], 8), g_rmAnWrap = 0;
}
static void TestMakeHer(void)
{
    HMODULE h;
    int i;
    MFresh();
    if ((h = Her("new")) == NULL) return;
    CK(PaAct(PAA_TAKE_KIND, 0), "On: it can be asked for"), Frames(6), CK(g_paSt == PAS_PLAY && PaIsMe(ME) && !g_her->on, "she goes, it comes");
    for (i = 0; i < 3; ++i) Door(4, 5 + i, 0, 2), Frames(6), CK(g_paSt == PAS_PLAY && PA_I(PF_TASK) && !g_her->on && !g_her->want, "door %d: she is not called in the middle of it", i);
    Door(4, 9, 16, 2), Frames(30), CK(g_paSt == PAS_OFF && g_her->on && g_paNextOn, "not here: she is back meanwhile");
    Door(4, 10, 0, 2), Frames(12), CK(g_paSt == PAS_PLAY && PA_I(PF_TASK) && !g_her->on, "and goes again behind the next door (%s)", g_mhSay);
    G(0xFD5C20) = 1, Frames(12), CK(g_paSt == PAS_OFF && g_her->on, "a scene: she is there"), G(0xFD5C20) = 0, Frames(12), CK(g_paSt == PAS_PLAY && !g_her->on, "after it the being again");
    PaAct(PAA_BACK, 0), MClean("with her"), Frames(6), CK(g_her->on && !g_paOwed && !g_paRet, "and she is back");
    g_her->gate = 0, CK(PaAct(PAA_TAKE_KIND, 0), "she is busy"), Frames(20), CK(g_paSt == PAS_HER, "waited for"), Door(4, 11, 0, 2), Frames(3), CK(g_paNextOn || g_paSt == PAS_HER, "a door meanwhile: still wished for"), g_her->gate = 1, Frames(15);
    CK(g_paSt == PAS_PLAY && PA_I(PF_TASK), "then it comes (state %d, %s)", g_paSt, g_mhSay), g_paLater = 1, g_paLaterKey = 0, PaAct(PAA_BACK, 0), g_paLater = 0, MClean("she was busy"), Frames(6), CK(g_her->on, "she is back");
    // she was to come later, and a being is taken before
    g_her->on = g_her->want = 0, g_her->who = 0, g_paLater = 1, g_paLaterKey = 4 << 16 | 11, CK(MTake(10), "taken"), Door(4, 12, 0, 2), Frames(6), CK(g_paSt == PAS_PLAY && !g_her->want, "she does not come in the middle of it"), PaAct(PAA_BACK, 0), MClean("later"), Frames(6), CK(g_her->on, "but after it");
    HerGone(h);
}
// ---- the review's findings and the holes of the state table
static void TestPairDoor(void)
{
    // review of v3.104.0 (F1): RB + B held over a door, the cells empty on the way: nothing happens in the new room before a new press
    volatile int *c = (volatile int *)(g_paMem + g_paFile.at[PAE_PADCELLS]);
    int k;
    MFresh(), CK(MTake(10), "taken for the door");
    c[1] = c[5] = 1, c[4] = 16, Frames(3), G(0xFD5AA4) = 9, Frames(1), c[4] = 16 | 128, Frames(2), c[4] = c[5] = 0, Frames(2);
    G(0xFD5AA4) = 0, c[5] = 1, c[4] = 16 | 128, Frames(1), CK(g_paSt == PAS_PLAY, "held over a door: state %d", g_paSt);
    for (k = 0; k < 90; ++k) Frames(1);
    CK(g_paSt == PAS_PLAY, "still held, later: state %d", g_paSt), c[4] = 16, Frames(2), c[4] = 16 | 128, Frames(1), CK(g_paSt != PAS_PLAY, "a new press: state %d", g_paSt);
    c[4] = c[5] = c[1] = 0, Frames(5), MClean("a new press after the door");
}
static void TestRepairs(void)
{
    HMODULE h;
    BYTE *t;
    int i, n;
    // F2: a place that cannot be written
    MFresh(), CK(MTake(10), "taken"), g_putFail = 0x450A70, PaAct(PAA_BACK, 0), Frames(12);
    CK(g_paSt == PAS_OFF && !PaSaveWhy() && g_paSites == 1 && g_paHeld == 1 && g_paDead && PaGuarded(), "one place stays: Henry, saves open, off for the session (state %d, %d)", g_paSt, g_paSites);
    Frames(20), CK(g_paSites == 1, "still"), g_putFail = 0, Frame(), CK(!g_paSites && !g_paHeld && Stock(0x401000, 0x5B7000), "tried again until it is back");
    for (i = 0; i < 3; ++i) {  // one of hers
        MFresh();
        if ((h = Her("new")) == NULL) return;
        CK(PaAct(PAA_TAKE_KIND, 0), "On"), Frames(8), CK(g_paSt == PAS_PLAY && !g_her->on, "she goes"), g_putFail = 0x4F0CD3;
        if (i == 1) PaLeave(PAB_LOADING); else PaAct(PAA_BACK, 0);
        Frames(60), CK(g_paSt == PAS_COOL && PaSaveWhy() && !g_her->want && g_paSites == 1, "her place is not back: she is not asked yet (state %d, %d)", g_paSt, g_paSites);
        if (i < 2) g_putFail = 0, Frames(8), CK(g_paSt == PAS_OFF && !PaSaveWhy() && g_her->on && !g_paSites, "it is: she comes (state %d)", g_paSt);
        else {
            for (n = 60; n < 2200 && g_paSt == PAS_COOL; ++n) Frame();
            CK(n > 1700 && n < 1900 && g_paSt == PAS_OFF && !PaSaveWhy(), "after a minute saves open all the same (%d)", n), Frames(20), CK(!g_her->want && g_paOwed, "she is still not asked");
            CK(SH4R_PlayAs.busy == 1 && !PaSaveWhy() && !PaPlaying(), "and she is still told to hold still: her place is ours yet (busy %ld)", SH4R_PlayAs.busy);
            g_putFail = 0, Frames(8), CK(g_her->on && !g_paOwed && !g_paSites && !SH4R_PlayAs.busy, "but as soon as it is back");
        }
        HerGone(h);
    }
    MFresh();  // it fails while the places are taken: her place was written already, another one was not
    if ((h = Her("new")) == NULL) return;
    g_putFail = 0x4F0CD3, PaAct(PAA_TAKE_KIND, 0), Frames(12), CK(g_paSt == PAS_OFF && g_her->on && !g_paSites, "not taken: all is back (state %d)", g_paSt);
    MFresh(), g_putHit = 0, g_putThen = 0x534B2E, PaAct(PAA_TAKE_KIND, 0), Frames(12), CK(g_paSt == PAS_COOL && PaSaveWhy() && !g_her->want && g_paSites == 1, "not taken, and one of hers will not go back: she waits (state %d, %d)", g_paSt, g_paSites);
    g_putFail = g_putThen = 0, Frames(8), CK(g_paSt == PAS_OFF && g_her->on && !g_paSites && !PaSaveWhy(), "then she comes (state %d)", g_paSt);
    MFresh(), PaPlacesTake(&(PaKind){ 0 }, 0), CK(g_paSites > 0, "taken by hand"), g_putFail = 0x4F0CD3, PaPlacesOut(0), CK(PaHersStuck() && g_paSites == 1, "hers is stuck");
    g_her->on = g_her->want = 0, g_paOwed = 1, PaFree(), g_paFaults = 3, Frames(5), CK(SH4R_PlayAs.busy == 1 && !PaSaveWhy() && !g_her->want && g_paSites == 1, "three faults of the tick and her place still ours: saves open, she holds still (busy %ld)", SH4R_PlayAs.busy);
    g_putFail = 0, g_her->on = g_her->want = 0, Frame(), CK(!g_paSites && !g_paOwed && g_her->want && !SH4R_PlayAs.busy, "even after three faults of the tick: the place comes back, and she"), g_paFaults = 0, HerGone(h);
    // F4: somebody else came in the same call
    MFresh(), g_mkMode = MK_OTHER, PaAct(PAA_TAKE_KIND, 0), Frames(4);
    CK(*(short *)(ENM_RECORDS + 0x50 * 62 + 0x26) == 1 && !*(short *)(ENM_RECORDS + 0x50 * 63 + 0x26), "his record stays, that of the one who did not come goes");
    PaLeave(PAB_OTHER), *(short *)(ENM_RECORDS + 0x50 * 62 + 0x26) = 0, memset(TaskSlotAt(150), 0, TP_REC), MClean("another one's record");
    // F5: the address is no proof
    MFresh(), CK(MTake(10), "taken"), t = ME, i = *(int *)(g_mRec[60] + 0x1C), *(int *)(g_mRec[60] + 0x1C) = 0, CK(!PaIsMe(t), "a made one: its slot has another one"), *(int *)(g_mRec[60] + 0x1C) = i, CK(PaIsMe(t), "itself"), PaAct(PAA_BACK, 0), MClean("F5");
    MFresh(), PaHereBuild(), CK(PaAct(PAA_TAKE_HERE, 0), "one of the room"), Frames(3), t = ME, i = ((int)(ULONG_PTR)t - TP_BASE) / TP_REC, CK(g_paSt == PAS_PLAY && PaIsMe(t), "it is me");
    ++*(int *)(g_mRec[i] + 0x2C), CK(!PaIsMe(t), "another id: another one"), --*(int *)(g_mRec[i] + 0x2C), *(BYTE **)(t + 0x408) = g_mWork[0], CK(!PaIsMe(t), "another body"), *(BYTE **)(t + 0x408) = g_mWork[i], CK(PaIsMe(t), "itself"), PaAct(PAA_BACK, 0), MClean("F5, found");
    // a task that never leaves the block: saving comes back after a minute
    MFresh(), CK(MTake(10), "taken"), PaAct(PAA_BACK, 0), t = TaskSlotAt(101), Frame(), *(DWORD *)(t + 0x404) = (DWORD)(ULONG_PTR)g_paMem + g_paFile.at[PAE_GONE];
    for (n = 0; n < 2200 && SH4R_PlayAs.busy; ++n) Frame();
    CK(n > 1700 && n < 1900 && !PaSaveWhy() && *(DWORD *)(t + 0x404) == PA_ROW(10)[0], "after a minute it has the game's own update, saves are open (%d)", n), MClean("one that never leaves");
    // a wish, and before the menu's last frames are over another game
    for (i = 0; i < 4; ++i) {
        MFresh(), n = g_mk.n, PaHereBuild(), G(0x10A1148) = 1, g_paWishOn = 0, G(0x10A1148) = 0;
        CK(PaAct(i & 1 ? PAA_TAKE_HERE : PAA_TAKE_KIND, 0), "wished: %s", PaWhy(i & 1 ? PAA_TAKE_HERE : PAA_TAKE_KIND, 0));
        if (i & 2) G(0xFD5A74) = 1; else G(0x1236D4C) = 2;
        Frame(), G(0xFD5A74) = 0, G(0x1236D4C) = 6, Frames(5), CK(g_paSt == PAS_OFF && !g_paWishOn && g_mk.n == n, "the wish does not go into another game (%d)", i);
        MClean("a wish and another game");
    }
}
static void TestMakeRandom(int with)
{
    HMODULE h;
    int i, takes = 0, waits = 0, again = 0, bodies = 0;
    MFresh(), h = with ? Her("new") : NULL;
    for (i = 0; i < 3000; ++i) {
        const int was = g_paSt, next = g_paNextOn;
        switch (Rnd(16)) {
        case 0: case 1: case 2: { const int k = Rnd(6); memset(g_fHere, Rnd(3) != 0, sizeof g_fHere), ++g_paLoadN; PaAct(PAA_TAKE_KIND, PA_ARG(k, 0)); break; }
        case 3: case 4: Door(Rnd(9) ? 4 : Rnd(2) ? 12 : 5, 1 + Rnd(40), Rnd(4) ? 0 : 16, Rnd(8) ? 2 : 20); break;   // the Randomizer has taken all files | a full room
        case 6: PaAct(PAA_BACK, 0); break;
        case 7: PaLeave(PAB_LOADING), G(0xFD5A74) = 1; break;
        case 8: G(0x1236D4C) = 2; break;
        case 9: G(0x10A1C34) = 0x0A; break;
        case 10: G(0xFD5C20) = 1; break;
        case 11: BL[C_FAULTSTEPS] = 1 << (1 + Rnd(16)); break;
        case 12: g_mkMode = Rnd(2) ? MK_NULL : MK_WRONG; break;
        case 5: case 13: if (PA_I(PF_MODE) && PA_I(PF_TASK) && !g_paAway && PaIsMade(ME)) MEHP[0] = 0, Frames(110); break;
        case 14: BL[C_HOLD] = !BL[C_HOLD]; break;
        case 15: BL[C_NOTAKE] = !Rnd(3); break;
        }
        if (h && !Rnd(20)) g_her->gate = !g_her->gate;
        Frames(1 + Rnd(12) * (Rnd(9) ? 1 : 12));
        CK(MLive() <= 1 && (MLive() == 0 || g_paSt != PAS_OFF), "order %d: %d live, state %d", i, MLive(), g_paSt);
        CK(g_paSt != PAS_OFF || SH4R_PlayAs.busy == 0, "order %d: saves", i);
        takes += g_paSt == PAS_PLAY && was != PAS_PLAY, waits += g_paNextOn && !next, again += next && g_paSt == PAS_PLAY, bodies += g_paHeld > 0 && g_paSt == PAS_OFF;
        if (Rnd(3)) G(0xFD5C20) = G(0xFD5A74) = G(0x10A1C34) = 0, G(0x1236D4C) = 6, g_mkMode = MK_OK, BL[C_HOLD] = 0, BL[C_NOTAKE] = 0;
        if (i % 20 == 19) {
            G(0xFD5C20) = G(0xFD5A74) = G(0x10A1C34) = 0, G(0x1236D4C) = 6, g_mkMode = MK_OK, BL[C_HOLD] = BL[C_FAULTSTEPS] = BL[C_NOTAKE] = 0;
            if (h) g_her->gate = 1;
            PaLeave(PAB_OTHER), MClean("a random order"), CK(!g_paDead && !g_paFaults && !g_escaped, "order %d: no fault (%d %d %d)", i, g_paDead, g_paFaults, g_escaped);
            if (g_bad > 20) break;
            Door(4, 1 + Rnd(40), 0, 2), Frames(3), CK(!g_paSites, "order %d: a new room: every place is back", i);
            if (h) Frames(8);
        }
    }
    CK(takes > (with ? 120 : 200) && waits > 60 && again > 40 && bodies > 10, "enough of each: %d %d %d %d", takes, waits, again, bodies);
    printf("  3000 orders%s: %d times played, %d times wished for, %d times it came behind a door, %d steps with only a body there\n", h ? " with Eileen" : "", takes, waits, again, bodies);
    if (h) HerGone(h);
}
static void MStubs(void) { Jump(0x45C280, StubMake), Jump(0x52B020, StubEnd), Jump(0x45CD50, StubAbort), Jump(0x464380, StubRecDel), g_enmInstalled = 1, g_filesCan = 1, memset(ENM_RECORDS, 0, 64 * 0x50); }
static void TestMaking(void)
{
    char p[MAX_PATH];
    sprintf(p, "%s\\standinM.dat", g_dir);
    CK(PaLoad(p, g_exeFile) == PAF_OK && PaKindCount() == 7, "the stand-in that makes beings");
    Lay(), MStubs();
    { static const int kR[5] = { 10, 7, 5, 2, 6 }; int i; for (i = 0; i < 5; ++i) Jump(PA_ROW(kR[i])[0], FoeUpdate); }  // (a body that lies there is updated by the game)
    memcpy(g_andWas[0], (void *)0x47B4E0, 16), memcpy(g_andWas[1], (void *)0x47DBA0, 24), memcpy(g_andWas[2], (void *)0x47AEA0, 8);
    printf("making\n"), TestMake();
    printf("limits\n"), TestLimits();
    printf("doors\n"), TestDoors();
    printf("faults of a made one\n"), TestMakeFaults();
    printf("Andrew\n"), TestAndrew();
    printf("Eileen and a made one\n"), TestMakeHer();
    printf("repairs\n"), TestRepairs(), TestPairDoor();
    printf("random doors\n"), TestMakeRandom(0), TestMakeRandom(1);
    g_enmInstalled = 0;
}

int main(int argc, char **argv)
{
    char p[MAX_PATH];
    int k;
    if (argc < 4) {
        int tries;
        for (tries = 0; argc == 3 && tries < 20; ++tries) {
            char exe[MAX_PATH], cmd[3 * MAX_PATH];
            STARTUPINFOA si = { sizeof si };
            PROCESS_INFORMATION pi;
            DWORD rc = 1;
            GetModuleFileNameA(NULL, exe, sizeof exe);
            sprintf_s(cmd, sizeof cmd, "\"%s\" \"%s\" \"%s\" child", exe, argv[1], argv[2]);
            if (!CreateProcessA(exe, cmd, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi)) return printf("cannot start myself\n"), 1;
            if (!VirtualAllocEx(pi.hProcess, (void *)0x400000, 0x1000000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)) { TerminateProcess(pi.hProcess, 9); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); continue; }
            ResumeThread(pi.hThread);
            WaitForSingleObject(pi.hProcess, 300000);
            GetExitCodeProcess(pi.hProcess, &rc);
            CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
            return (int)rc;
        }
        return printf("usage: <folder> <sh4.exe>, or the block at 0x400000 is not free\n"), 1;
    }
    setvbuf(stdout, NULL, _IONBF, 0);
    GetFullPathNameA(argv[1], sizeof g_dir, g_dir, NULL);
    g_exeFile = argv[2];
    g_exe = (HMODULE)0x400000, g_gateHooks = 1, g_mhOn = 1;
    strcpy_s(g_iniPath, sizeof g_iniPath, "X:\\none\\SH4Refined.ini");
    Lay(), Room(), InPlay(), Snap();
    memcpy(g_stock[0], (void *)0x534B2E, 5), memcpy(g_stock[1], (void *)0x4F0CD3, 5), memcpy(g_stock[2], (void *)0x53ED20, 6);
    printf("no file\n"), TestNoFile();
    sprintf(p, "%s\\standin0.dat", g_dir);
    CK(PaLoad(p, g_exeFile) == PAF_OK, "a file without beings"), g_paOn = 1;
    CK(PaThere() && !PaKindCount() && !PaHereBuild() && Texts(PaWhy(PAA_TAKE_KIND, 0)) && !strcmp(PaWhy(PAA_TAKE_KIND, 0), "This file holds no beings yet."), "is there, empty, with one grey sentence");
    Frames(3), CK(Same(), "and does nothing");
    sprintf(p, "%s\\standin.dat", g_dir);
    CK(PaLoad(p, g_exeFile) == PAF_OK, "the stand-in"), g_paOn = 1;
    CK(PaKindCount() == 4 && !strcmp(PaLookName(0, 1), "Test Dog Two") && !strcmp(PaWayName(0, 1), "trot") && !PaLookName(0, 2) && !PaLookName(9, 0), "its beings");
    Fresh();
    printf("there and back\n"), TestTake();
    printf("saves\n"), TestSaves();
    printf("places\n"), TestPlaces();
    printf("faults\n"), TestFaults();
    printf("ways out\n"), TestLeave();
    printf("me\n"), TestMe();
    printf("Eileen\n"), TestHer();
    printf("random\n"), TestRandom(0), TestRandom(1);
    for (k = 0; k < 4; ++k) CK(Texts(PaNotYet(k)), "refusal %d", k);
    TestMaking();  // v3.92 MAKE
    printf("%s: %d checks, %d bad\n", g_bad ? "FAIL" : "OK", g_n, g_bad);
    return g_bad != 0;
}
