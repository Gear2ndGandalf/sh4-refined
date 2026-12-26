// v3.90 GUM: native test of src\gumguard.inc + gumguard_sim.h (test\build_gumguard_test.cmd). The stock exe (SH4Decomp orig\sh4.exe,
// read only) is laid out at its own addresses in this program and its OWN code runs: the Gum Head's "follow the call" state
// 0x49B650, its look code 0x4945F0, the call list 0x45E2C0 / 0x45E460 / 0x45E5E0, the task removal 0x553AA0, the position getter
// 0x45C3C0. Only leaves that need a model, the path map or the heap are stood in for (kFake). Every scene runs
//   * without the hooks: the stock crash, with its address (so the scenes are real), and
//   * with the hooks GgInstall writes: no crash, the state's own way out, every register and the FPU stack as the game expects.
// Then who guards the two places (Playable Eileen, another mod, the ini switch), both or none, and the log.
// Usage: gumguard_test.exe [stock]   (stock = the scenes without the hooks count as failures: v3.89's behaviour)
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <float.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#pragma bss_seg(".zgame")
__declspec(align(4096)) static BYTE g_arena[0x1400000];
#pragma bss_seg()
#define EXE "sh4.exe"
#define D(a) (*(volatile DWORD *)(ULONG_PTR)(a))
#define W(a) (*(volatile WORD *)(ULONG_PTR)(a))
#define F(a) (*(volatile float *)(ULONG_PTR)(a))
#define B(a) ((BYTE *)(ULONG_PTR)(a))

static int g_bad, g_n, g_logs, g_anoms;
static char g_last[700];
static void Say(const char *f, va_list a) { _vsnprintf_s(g_last, sizeof g_last, _TRUNCATE, f, a); }
static void Log(const char *f, ...) { va_list a; ++g_logs; va_start(a, f), Say(f, a), va_end(a); }
static void LogAnomaly(const char *w, const char *f, ...) { va_list a; (void)w; ++g_anoms; va_start(a, f), Say(f, a), va_end(a); }
static int LogQuota(volatile LONG *q, LONG max) { return InterlockedIncrement(q) <= max; }
static void Chk(int ok, int line, const char *f, ...)
{
    va_list a;
    ++g_n;
    if (ok || ++g_bad >= 40) return;
    printf("FAIL line %d: ", line);
    va_start(a, f), vprintf(f, a), va_end(a), printf("   (last log: %s)\n", g_last);
}
#define T(c, ...) Chk((c) != 0, __LINE__, __VA_ARGS__)

// ---- what the mod gives gumguard.inc
#include "../src/stockhash_sim.h"
typedef struct { DWORD va; BYTE stock[32]; int len; const char *md5; } Site;
static int SiteOk(const Site *s) { return StockHashOk((const void *)(ULONG_PTR)s->va, s->len, s->md5); }
static int g_pokes, g_failAt;  // the failAt-th write fails (0 = none)
static int Poke(DWORD va, const void *bytes, int len)
{
    if (++g_pokes == g_failAt) return 0;
    memcpy((void *)(ULONG_PTR)va, bytes, len);
    return 1;
}
static int PokeBranch(DWORD va, BYTE op, const void *to, int len)
{
    BYTE b[32];
    const DWORD rel = (DWORD)(ULONG_PTR)to - (va + 5);
    memset(b, 0x90, sizeof b);
    b[0] = op;
    memcpy(b + 1, &rel, 4);
    return Poke(va, b, len);
}
static LONG g_initJournalOn;
static char g_iniPath[] = "x.ini";
static int g_iniOn, g_pe, g_hers[2];
static UINT T_Ini(const char *sec, const char *key, INT def, const char *path)
{
    (void)path;
    T(!strcmp(sec, "Fixes") && !strcmp(key, "GumHeadGuard") && def == 1, "the hidden key is [Fixes] GumHeadGuard, default 1");
    return (UINT)g_iniOn;
}
static HMODULE T_Module(const char *n) { return !strcmp(n, "dsound.dll") ? (HMODULE)0x10000000 : NULL; }  // (Windows' own without her)
static int HasExport(HMODULE m, const char *n) { return m == (HMODULE)0x10000000 && !strcmp(n, "SH4PE_Patches") && g_pe; }
static int RmPeHook(DWORD va) { return g_pe && *B(va) == 0xE9 && g_hers[va == 0x45C3C0]; }
static DWORD g_now = 1000;
static DWORD T_Tick(void) { return g_now; }
#define GetPrivateProfileIntA T_Ini
#define GetModuleHandleA T_Module
#define GetTickCount T_Tick
#include "../src/gumguard.inc"
#undef GetTickCount

// ---- the game at its own addresses
static BYTE *g_file;
static DWORD g_fileN, g_textVa, g_textN;
static float g_fakeDist;   // 0x46C160: the Gum Head's distance to its target
static int g_fakePath;     // 0x493FA0: a next point on the path
static BYTE g_node[8][64];
static int g_nodeN;
static void __cdecl FkVoid(void) {}
static int __cdecl FkZero(void) { return 0; }
static float __cdecl FkDist(void) { return g_fakeDist; }
static int __cdecl FkPath(void) { return g_fakePath; }
static void *__cdecl FkAlloc(int n) { return n <= 64 && g_nodeN < 8 ? memset(g_node[g_nodeN++], 0, 64) : NULL; }
static const struct { DWORD va; void *fn; } kFake[] = {
    { 0x45CE50, FkVoid },   // the Gum Head's own matrix (a model)
    { 0x46F4E0, FkVoid },   // its voice
    { 0x466B70, FkVoid }, { 0x45DB60, FkVoid },  // the turn towards the path point (a model)
    { 0x451B90, FkZero }, { 0x44E300, FkZero },  // the clip's flags / end
    { 0x46C160, FkDist }, { 0x493FA0, FkPath }, { 0x551E90, FkAlloc }, { 0x551F00, FkVoid },  // the distance, the path map, the heap
};
static void Jump(DWORD va, const void *to) { *B(va) = 0xE9, D(va + 1) = (DWORD)(ULONG_PTR)to - (va + 5); }
static void GameFresh(int fakes)
{
    const IMAGE_NT_HEADERS32 *nt = (const IMAGE_NT_HEADERS32 *)(g_file + *(DWORD *)(g_file + 0x3C));
    const IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    int i;
    memset((void *)0x400000, 0, nt->OptionalHeader.SizeOfImage);
    for (i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        const DWORD n = s[i].SizeOfRawData < s[i].Misc.VirtualSize ? s[i].SizeOfRawData : s[i].Misc.VirtualSize;
        memcpy(B(0x400000 + s[i].VirtualAddress), g_file + s[i].PointerToRawData, n);
        if (!memcmp(s[i].Name, ".text", 6)) g_textVa = 0x400000 + s[i].VirtualAddress, g_textN = n;
    }
    for (i = 0; fakes && i < (int)(sizeof kFake / sizeof kFake[0]); ++i) Jump(kFake[i].va, kFake[i].fn);
    FlushInstructionCache(GetCurrentProcess(), (void *)0x400000, g_textN + 0x1000);
    g_nodeN = 0, g_fakeDist = 5000.0f, g_fakePath = 0;
}
static void GuardFresh(void)  // the module as the dll starts
{
    g_ggDecision = GGD_WAIT, g_ggIn = 0, g_ggHit[0] = g_ggHit[1] = 0;
    g_pokes = g_failAt = 0, g_logs = g_anoms = 0, g_last[0] = 0;
    g_iniOn = 1, g_pe = g_hers[0] = g_hers[1] = 0, g_initJournalOn = 1;
}

// ---- one call into the game: the registers around it, the FPU stack, a fault's address
#define EBX0 0x11111111u
#define ESI0 0x22222222u
#define EDI0 0x33333333u
#define EBP0 0x44444444u
#define ECX0 0x55555555u
#define EDX0 0x66666666u
static DWORD c_fn, c_arg, c_ebx, c_esp0, c_esp1, c_eax, c_ecx, c_edx, c_rbx, c_rsi, c_rdi, c_rbp;
static WORD c_env[14];
static __declspec(naked) void CallGame(void)
{
    __asm {
        pushad
        mov c_esp0, esp
        fninit
        mov ebx, c_ebx
        mov esi, ESI0
        mov edi, EDI0
        mov ebp, EBP0
        mov ecx, ECX0
        mov edx, EDX0
        push c_arg
        call dword ptr [c_fn]
        mov c_eax, eax
        mov c_ecx, ecx
        mov c_edx, edx
        mov c_rbx, ebx
        mov c_rsi, esi
        mov c_rdi, edi
        mov c_rbp, ebp
        add esp, 4
        mov c_esp1, esp
        fnstenv c_env
        mov esp, c_esp0
        popad
        ret
    }
}
static DWORD g_eip, g_at;
static int Seen(EXCEPTION_POINTERS *e)
{
    g_eip = (DWORD)(ULONG_PTR)e->ExceptionRecord->ExceptionAddress;
    g_at = e->ExceptionRecord->NumberParameters >= 2 ? (DWORD)e->ExceptionRecord->ExceptionInformation[1] : 0;
    return EXCEPTION_EXECUTE_HANDLER;
}
static int Call(DWORD fn, DWORD arg, DWORD ebx)  // 1 = came back, 0 = crashed (g_eip, g_at)
{
    int ok = 1;
    c_fn = fn, c_arg = arg, c_ebx = ebx, g_eip = g_at = 0;
    __try {
        CallGame();
    } __except (Seen(GetExceptionInformation())) {
        ok = 0;
    }
    _fpreset();
    if (ok)
        T(c_esp0 == c_esp1 && c_rbx == ebx && c_rsi == ESI0 && c_rdi == EDI0 && c_rbp == EBP0 && c_env[4] == 0xFFFF,
          "%08lX: the stack, ebx / esi / edi / ebp and the empty FPU stack are kept (esp %+ld, tags %04X)", fn, (long)(c_esp1 - c_esp0), c_env[4]);
    return ok;
}

// ---- the actors: G the Gum Head, P the monster that calls
#define TASK(i) (0x11B6020u + (i) * 0x430u)
static BYTE g_work[2][0xA0], g_gum[0x100], g_rec[2][0xB0];
#define G TASK(3)
#define P TASK(4)
#define GUM(o) (*(DWORD *)(g_gum + (o)))
static void Actors(float px, float pz, float hx, float hz)  // the caller's place, the player's
{
    int i;
    memset(g_work, 0, sizeof g_work), memset(g_gum, 0, sizeof g_gum), memset(g_rec, 0, sizeof g_rec);
    for (i = 0; i < 2; ++i) {
        D(TASK(3 + i) + 0x404) = 0x49BAE0, D(TASK(3 + i) + 0x408) = (DWORD)(ULONG_PTR)g_work[i];
        W(TASK(3 + i) + 0x414) = 7, D(TASK(3 + i) + 0x41C) = (DWORD)(ULONG_PTR)g_rec[i];
        g_rec[i][0xC] = 1;                                  // the actor is enabled
        *(DWORD *)(g_work[i] + 0x24) = (DWORD)(ULONG_PTR)g_gum;
        *(DWORD *)(g_work[i] + 0x3C) = 2, *(DWORD *)(g_work[i] + 0x44) = 1;
        *(float *)(g_work[i] + 0x1C) = 1.0f;
    }
    *(float *)(g_work[1] + 0x10) = px, *(float *)(g_work[1] + 0x18) = pz;
    F(0x10A1B70) = hx, F(0x10A1B78) = hz, F(0x10A1B7C) = 1.0f;
    W(G + 0x410) = 0x0D, W(G + 0x412) = 0;                  // the state that follows a call, its first step
    *(float *)(g_gum + 0x90) = 3.0f;
}
static int State(void) { return W(G + 0x410); }
static int Step(void) { return W(G + 0x412); }
static int Handler(void) { return Call(0x49B650, G, EBX0); }
static int Look(void) { return Call(0x4945F0, 0, G); }      // ebx = the actor
static void Token(DWORD who)
{
    static float at[4] = { 100.0f, 0.0f, 100.0f, 1.0f };
    ((void(__cdecl *)(int))0x45E210)(0);
    ((int(__cdecl *)(DWORD, int, int, const float *, float, float))0x45E2C0)(who, 7, 5, at, 2000.0f, 10.0f);
}

enum { SC_ALIVE, SC_GONE, SC_REMOVED, SC_NOCALLER, SC_HEARD, SC_N };
static const char *const kSc[SC_N] = { "the caller lives", "the caller was removed during an earlier step",
                                       "the caller is removed during the last step", "a call without a caller", "a call heard" };
// 1 = the game went on. near = the player stands beside the Gum Head (else far away)
static int Scene(int sc, int nearHim)
{
    int ok = 1;
    Actors(9000.0f, 0.0f, nearHim ? 50.0f : 20000.0f, 0.0f);
    g_fakeDist = nearHim ? 100.0f : 20000.0f;
    if (sc == SC_NOCALLER || sc == SC_HEARD) {
        Token(sc == SC_HEARD ? P : 0);
        GUM(0x84) = 1;                                      // (the look code has the head already: no bone is read here)
        ok = Handler();                                     // step 0: hears the call
        GUM(0x84) = 0;
        return ok;
    }
    GUM(0xA4) = P, GUM(0x80) = 3, W(G + 0x412) = 3;         // step 3: on its way to the caller
    if (sc == SC_GONE || sc == SC_REMOVED)
        T(Call(0x553AA0, P, EBX0) && !D(P + 0x408), "the task removal zeroes the slot");
    if (sc == SC_GONE) {                                    // ... and the look code ran since
        ok = Look();
        T(ok && !GUM(0xA4) && !GUM(0x80), "the look code drops a removed caller itself (pointer %08lX, look %lu)", GUM(0xA4), GUM(0x80));
    }
    return ok && Handler();
}

static void TestStockCrash(int asFailure)
{
    int sc, nearHim;
    GameFresh(1);
    for (sc = 0; sc < SC_N; ++sc)
        for (nearHim = 0; nearHim < 2; ++nearHim) {
            const int ok = Scene(sc, nearHim);
            const DWORD eip = g_eip, at = g_at;
            if (!ok) printf("  stock code, %s: crash at %08lX reading %08lX\n", kSc[sc], eip, at);
            if (asFailure) T(ok, "v3.89: %s: the game crashes at %08lX (reads %08lX)", kSc[sc], eip, at);
            else if (sc == SC_GONE) T(!ok && eip == 0x45C3C4 && at == 0x408, "the known crash (0045C3C4)");
            else if (sc == SC_REMOVED) T(!ok && eip == 0x466278 && at == 0x10, "the second crash (00466278 reads 10)");
            else T(ok, "%s: the stock game goes on", kSc[sc]);
        }
}
static void TestHooked(void)
{
    int nearHim;
    GameFresh(1), GuardFresh();
    GgInstall(0);
    T(GgState() == 1 && g_ggIn && *B(0x49B70A) == 0xE9 && *B(0x45C3C0) == 0xE9, "both hooks are in");
    for (nearHim = 0; nearHim < 2; ++nearHim) {
        // a living caller: as in the stock game (its place counts: 9000 away, so no attack even with the player beside)
        g_ggHit[0] = g_ggHit[1] = 0;
        T(Scene(SC_ALIVE, nearHim) && State() == 9 && !g_ggHit[1], "a living caller: its own place is used (state %d)", State());
        T(Scene(SC_HEARD, nearHim) && GUM(0xA4) == P && GUM(0x80) == 3 && State() == 0x0D && Step() == 2 && !g_ggHit[0],
          "a call heard: the caller is kept, the next step (pointer %08lX, look %lu, state %d step %d)", GUM(0xA4), GUM(0x80), State(), Step());
        // the caller is gone: the player's place, so the Gum Head attacks when the player is beside it, else it wanders off
        T(Scene(SC_GONE, nearHim) && State() == (nearHim ? 0x0B : 9) && g_ggHit[1] == 1, "removed earlier: the player's place (state %d)", State());
        T(Scene(SC_REMOVED, nearHim) && State() == (nearHim ? 0x0B : 9) && g_ggHit[1] == 2, "removed in the last step: the same (state %d)", State());
        T(Look() && !GUM(0xA4), "and the look code drops it");
        T(Scene(SC_NOCALLER, nearHim) && !GUM(0xA4) && State() == 9 && !Step() && g_ggHit[0] == 1,
          "a call without a caller: the state's own way out (state %d step %d)", State(), Step());
        T(Look() && !GUM(0x80), "and the look code looks ahead again");
    }
}
// the getter itself, register by register, against the stock code
static void TestGetter(void)
{
    DWORD eax[2];
    int i;
    for (i = 0; i < 2; ++i) {
        GameFresh(1), GuardFresh();
        if (i) GgInstall(0);
        Actors(1.0f, 2.0f, 3.0f, 4.0f);
        T(Call(0x45C3C0, P, EBX0) && c_ecx == ECX0 && c_edx == EDX0, "a living actor: ecx and edx stay (%s)", i ? "hooked" : "stock");
        eax[i] = c_eax;
    }
    T(eax[0] == eax[1] && eax[0] == (DWORD)(ULONG_PTR)g_work[1] + 0x10, "a living actor: the same answer");
    T(Call(0x45C3C0, 0, EBX0) && c_eax == 0x10A1B70 && c_ecx == ECX0 && c_edx == EDX0, "no actor: the player's place, ecx and edx stay");
    D(P + 0x408) = 0;
    T(Call(0x45C3C0, P, EBX0) && c_eax == 0x10A1B70 && c_ecx == ECX0 && c_edx == EDX0, "an actor without work: the same");
    T(Call(0x46B1D0, 0, EBX0) && c_eax == 0x10A1B70, "0x10A1B70 is where the game's monsters see the player (0x46B1D0 of target 0)");
}
// nothing in the exe jumps into the middle of the overwritten bytes
static void TestNoEntry(void)
{
    static const DWORD r[2][2] = { { 0x49B70B, 0x49B70F }, { 0x45C3C1, 0x45C3C9 } };
    DWORD i, k, hits = 0, abs = 0;
    GameFresh(0);
    for (i = 0; i + 6 < g_textN; ++i) {
        const BYTE *p = B(g_textVa + i);
        const DWORD va = g_textVa + i;
        DWORD to = 0;
        if (*p == 0xE8 || *p == 0xE9) to = va + 5 + *(const DWORD *)(p + 1);
        else if (*p == 0x0F && (p[1] & 0xF0) == 0x80) to = va + 6 + *(const DWORD *)(p + 2);
        for (k = 0; k < 2; ++k) hits += to >= r[k][0] && to <= r[k][1];
        if ((*p & 0xF0) == 0x70 || *p == 0xEB) to = va + 2 + (DWORD)(int)(signed char)p[1];
        else to = 0;
        // short jumps: only from code outside the bytes themselves
        for (k = 0; k < 2; ++k) hits += to >= r[k][0] && to <= r[k][1] && !(va >= r[k][0] - 1 && va <= r[k][1] + 4);
    }
    for (i = 0x401000; i < 0x680000; ++i)
        for (k = 0; k < 2; ++k) abs += D(i) >= r[k][0] && D(i) <= r[k][1];
    T(!hits && !abs, "no jump, call or table points into the overwritten bytes (%lu, %lu)", hits, abs);
}

// ---- who guards
static BYTE g_was[2][16];
static void Remember(void) { memcpy(g_was[0], B(0x49B703), 16), memcpy(g_was[1], B(0x45C3C0), 14); }
static int Untouched(void) { return !memcmp(g_was[0], B(0x49B703), 16) && !memcmp(g_was[1], B(0x45C3C0), 14); }
static void Hers(int i) { g_hers[i] = 1; PokeBranch(i ? 0x45C3C0 : 0x49B70A, 0xE9, FkVoid, i ? 10 : 6); }
static void Fresh(void) { GameFresh(0), GuardFresh(); }
static void TestOwner(void)
{
    int i, w;
    Fresh(), GgInstall(0);
    T(g_ggDecision == GGD_OURS && GgState() == 1 && *B(0x49B70F) == 0x90 && *B(0x49B710) == 0xE8 && *B(0x45C3C9) == 0x90 && *B(0x45C3CA) == 0x83,
      "without her: both ours, 6 and 10 bytes");
    Fresh(), g_pe = 1, Hers(0), Hers(1), Remember(), g_pokes = 0, GgInstall(0);
    T(g_ggDecision == GGD_HERS && GgState() == 1 && Untouched() && !g_pokes && !g_ggIn, "she guards both: nothing written, Gum Heads may be rolled");
    Fresh(), g_pe = 1, Remember(), GgInstall(0);
    T(g_ggDecision == GGD_WAIT && Untouched() && GgState() == -1 && Untouched(), "she is loaded, not patched yet: wait, also when asked during Init");
    Hers(0), Hers(1), Remember(), g_initJournalOn = 0, g_pokes = 0, GgFrameTick();
    T(g_ggDecision == GGD_HERS && GgState() == 1 && Untouched() && !g_pokes, "... she patched after us: hers");
    Fresh(), g_pe = 1, GgInstall(0), g_initJournalOn = 0, GgFrameTick();
    T(g_ggDecision == GGD_OURS && GgState() == 1 && *B(0x49B70A) == 0xE9, "an old version of hers without the guard: ours at the first frame");
    Fresh(), g_pe = 1, GgInstall(0), g_initJournalOn = 0;
    T(GgState() == 1 && g_ggDecision == GGD_OURS, "no frame-end hook: decided when the Randomizer first asks");
    for (i = 0; i < 2; ++i) {
        Fresh(), g_pe = 1, Hers(i), GgInstall(0);
        T(g_ggDecision == GGD_WAIT, "one of hers: wait");
        g_initJournalOn = 0, w = D(i ? 0x45C3C1 : 0x49B70B), g_pokes = 0, GgFrameTick();
        T(g_ggDecision == GGD_OURS && GgState() == 1 && g_pokes == 1 && w == (int)D(i ? 0x45C3C1 : 0x49B70B) && *B(i ? 0x49B70A : 0x45C3C0) == 0xE9,
          "only place %d is hers: Refined guards the other one, hers stays", i);
        Fresh(), *B(i ? 0x45C3C5 : 0x49B70C) ^= 1, Remember(), GgInstall(0);
        T(g_ggDecision == GGD_FOREIGN && !GgState() && Untouched() && !g_pokes && g_logs == 1 && !g_anoms, "another mod's byte at place %d: nothing written, one line", i);
        Fresh(), g_failAt = i + 1, Remember(), GgInstall(0);
        T(!g_ggIn && !GgState() && Untouched() && g_anoms == 1, "write %d fails: both as before", i + 1);
    }
    Fresh(), *B(0x49B6DB) = 8, Remember(), GgInstall(0);
    T(g_ggDecision == GGD_FOREIGN && Untouched(), "the way out is not the stock one: nothing written");
    Fresh(), g_iniOn = 0, Remember(), GgInstall(0);
    T(g_ggDecision == GGD_OFF && !GgState() && Untouched() && g_logs == 1, "GumHeadGuard=0: nothing written, no Gum Heads (v3.89)");
    Fresh(), g_iniOn = 0, g_pe = 1, Hers(0), Hers(1), Remember(), GgInstall(0);
    T(g_ggDecision == GGD_HERS && GgState() == 1 && Untouched(), "GumHeadGuard=0 with hers: hers counts (v3.89)");
    Fresh(), g_iniOn = 0, g_pe = 1, Hers(1), Remember(), GgInstall(0), g_initJournalOn = 0, GgFrameTick();
    T(g_ggDecision == GGD_OFF && !GgState() && Untouched(), "GumHeadGuard=0 with one of hers: out (v3.89)");
}
static void TestSay(void)
{
    int i, lines;
    Fresh(), GgInstall(0), g_initJournalOn = 0;
    g_logs = 0, GgFrameTick();
    T(!g_logs, "nothing caught: no line");
    g_ggHit[1] = 1, GgFrameTick();
    T(g_logs == 1 && strstr(g_last, "0 call(s) without a caller, 1 position(s)"), "the first one: its line at once");
    for (i = 0, lines = g_logs; i < 600; ++i) ++g_ggHit[1], g_now += 16, GgFrameTick();
    T(g_logs == lines, "9.6 s of it: no more lines");
    for (i = 0; i < 100; ++i) ++g_ggHit[1], g_now += 16, GgFrameTick();
    T(g_logs == lines + 1, "after 10 s: one line");
}

int main(int argc, char **argv)
{
    const int stock = argc > 1 && !strcmp(argv[1], "stock");
    FILE *f = fopen(EXE, "rb");
    DWORD old;
    if (!f) { printf("FAIL: cannot read %s\n", EXE); return 1; }
    fseek(f, 0, SEEK_END), g_fileN = (DWORD)ftell(f), fseek(f, 0, SEEK_SET);
    g_file = (BYTE *)VirtualAlloc(NULL, g_fileN, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!g_file || fread(g_file, 1, g_fileN, f) != g_fileN || !StockHashOk(g_file, (int)g_fileN, "15a85581eca3d0664089c440b0acada1")) {
        printf("FAIL: %s is not the GOG v7 exe\n", EXE);
        return 1;
    }
    fclose(f);
    if ((ULONG_PTR)g_arena > 0x400000 || (ULONG_PTR)g_arena + sizeof g_arena < 0x13E3000 ||
        !VirtualProtect((void *)0x400000, 0xFE3000, PAGE_EXECUTE_READWRITE, &old)) {
        printf("FAIL: the stand-in's memory is not where the game's is (%p)\n", (void *)g_arena);
        return 1;
    }
    GuardFresh();
    TestStockCrash(stock);
    if (!stock) {
        TestHooked();
        TestGetter();
        TestNoEntry();
        TestOwner();
        TestSay();
    }
    printf("gumguard_test%s: %s: %d checks, %d failed\n", stock ? " (the stock code)" : "", g_bad ? "FAILED" : "OK", g_n, g_bad);
    return g_bad != 0;
}
