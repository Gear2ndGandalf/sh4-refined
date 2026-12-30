// v3.114.0 SIX: native test of src\sixreq.inc (test\build_sixreq_test.cmd). The stock exe (SH4Decomp orig\sh4.exe, read only) is laid
// out at its own addresses in this program and its OWN request pass 0x4F7370 runs, over its own queue (0xFD1A40; count 0x4D0D00, class
// 0x4D0D10, clear 0x4D0CB0). Stood in for: the start of an event (0x4D0D40, the numbers are kept), the running-event flags
// (0x4CFAB0) and what the player's death ends (0x4F8B80, 0x4F8DA0, 0x4EFAE0, 0x4CFA70).
// Without the guard six events must end the game as seen (a jump to address 5); with it every queue must start what the rules say, come
// back with the stack and the registers as they were, and be the stock game's own answer wherever that one survives.
// Usage: sixreq_test.exe [stock]   (stock = without the guard, the deaths count as failures: v3.113.0's behaviour)
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#pragma bss_seg(".zgame")
__declspec(align(4096)) static BYTE g_arena[0x1400000];
#pragma bss_seg()
#define EXE "sh4.exe"
#define D(a) (*(volatile DWORD *)(ULONG_PTR)(a))
#define B(a) ((BYTE *)(ULONG_PTR)(a))

static int g_bad, g_n, g_logs, g_anoms;
static char g_last[700];
static void Say(const char *f, va_list a) { _vsnprintf_s(g_last, sizeof g_last, _TRUNCATE, f, a); }
static void Log(const char *f, ...) { va_list a; ++g_logs; va_start(a, f), Say(f, a), va_end(a); }
static void LogAnomaly(const char *w, const char *f, ...) { va_list a; (void)w; ++g_anoms; va_start(a, f), Say(f, a), va_end(a); }
static void Chk(int ok, int line, const char *f, ...)
{
    va_list a;
    ++g_n;
    if (ok || ++g_bad >= 12) return;
    printf("FAIL line %d: ", line);
    va_start(a, f), vprintf(f, a), va_end(a), printf("   (last log: %s)\n", g_last);
}
#define T(c, ...) Chk((c) != 0, __LINE__, __VA_ARGS__)

// ---- what the mod gives sixreq.inc
#include "../src/stockhash_sim.h"
typedef struct { DWORD va; BYTE stock[32]; int len; const char *md5; } Site;
static int SiteOk(const Site *s)
{
    return s->md5 ? StockHashOk((const void *)(ULONG_PTR)s->va, s->len, s->md5) : !memcmp(B(s->va), s->stock, s->len);
}
static int g_pokes, g_failAt;  // the failAt-th write fails (0 = none)
static int Poke(DWORD va, const void *bytes, int len)
{
    if (++g_pokes == g_failAt) return 0;
    memcpy(B(va), bytes, len);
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
static char g_iniPath[] = "x.ini";
static int g_iniOn = 1;
static UINT T_Ini(const char *sec, const char *key, INT def, const char *path)
{
    (void)path;
    T(!strcmp(sec, "Fixes") && !strcmp(key, "EventListGuard") && def == 1, "the hidden key is [Fixes] EventListGuard, default 1");
    return (UINT)g_iniOn;
}
#define GetPrivateProfileIntA T_Ini
static int g_locked, g_vp;  // the code cannot be made writable; calls
static BOOL TestProtect(void *p, SIZE_T n, DWORD to, DWORD *old) { ++g_vp; return !g_locked && VirtualProtect(p, n, to, old); }
#define VirtualProtect TestProtect
#include "../src/sixreq.inc"
#undef VirtualProtect

// ---- the game at its own addresses
static BYTE *g_file;
static BYTE g_flags[0x20];       // what 0x4CFAB0 answers: +14h = an object's event runs, +15h = a file event runs
static int g_ids[64], g_idN;     // what was started
static BYTE *__cdecl FkSys(void) { return g_flags; }
static void *__cdecl FkStart(int id) { if (g_idN < 64) g_ids[g_idN] = id; ++g_idN; return NULL; }
static void __cdecl FkNothing(void) {}
static void Jump(DWORD va, const void *to) { *B(va) = 0xE9, D(va + 1) = (DWORD)(ULONG_PTR)to - (va + 5); }
static __declspec(naked) void FkExit(void)  // as earm.inc's at 0x4F7452 (Playable Eileen's hand, or ours, is there in the user's game)
{
    __asm {
        push ecx
        push edx
        pop edx
        pop ecx
        xor eax, eax
        ret
    }
}
static void GameFresh(int hand)
{
    const IMAGE_NT_HEADERS32 *nt = (const IMAGE_NT_HEADERS32 *)(g_file + *(DWORD *)(g_file + 0x3C));
    const IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    int i;
    memset((void *)0x400000, 0, nt->OptionalHeader.SizeOfImage);
    for (i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        const DWORD n = s[i].SizeOfRawData < s[i].Misc.VirtualSize ? s[i].SizeOfRawData : s[i].Misc.VirtualSize;
        memcpy(B(0x400000 + s[i].VirtualAddress), g_file + s[i].PointerToRawData, n);
    }
    Jump(0x4CFAB0, FkSys), Jump(0x4D0D40, FkStart);
    Jump(0x4F8B80, FkNothing), Jump(0x4F8DA0, FkNothing), Jump(0x4EFAE0, FkNothing), Jump(0x4CFA70, FkNothing);  // (what the player's death ends)
    if (hand) *B(0x4F7452) = 0xE8, D(0x4F7453) = (DWORD)(ULONG_PTR)FkExit - 0x4F7457;
    g_sixIn = 0, g_sixMost = g_sixFull = 0, g_pokes = g_failAt = 0, g_logs = g_anoms = 0, g_last[0] = 0, g_iniOn = 1;
}
static void Fresh(void) { FlushInstructionCache(GetCurrentProcess(), B(0x4CF000), 0x30000); }

// ---- the queue
typedef struct Req { int one, cls; void *rec, *obj; int type, id; struct Req *next; } Req;
static Req g_req[64];
static void Queue(const int *cls, int n)
{
    int i;
    memset(g_req, 0, sizeof g_req);
    for (i = 0; i < n; ++i) g_req[i].one = 1, g_req[i].cls = cls[i], g_req[i].id = i, g_req[i].next = i + 1 < n ? &g_req[i + 1] : NULL;
    D(0xFD1A40) = n ? (DWORD)(ULONG_PTR)g_req : 0, D(0xFD1A44) = n ? (DWORD)(ULONG_PTR)&g_req[n - 1] : 0, D(0xFD1A48) = n;
}
// The game's own pass, with marks in the registers it must give back and a look at the stack behind it
static volatile DWORD g_out[6];
static __declspec(naked) void Call(void)
{
    __asm {
        push ebp
        push ebx
        push esi
        push edi
        mov dword ptr [g_out + 16], esp
        sub esp, 200h                       // the overrun writes over what the caller has there
        mov ebx, 11111111h
        mov esi, 22222222h
        mov edi, 33333333h
        mov ebp, 44444444h
        mov eax, 4F7370h
        call eax
        mov dword ptr [g_out], ebx
        mov dword ptr [g_out + 4], esi
        mov dword ptr [g_out + 8], edi
        mov dword ptr [g_out + 12], ebp
        add esp, 200h
        mov dword ptr [g_out + 20], esp
        mov esp, dword ptr [g_out + 16]
        pop edi
        pop esi
        pop ebx
        pop ebp
        ret
    }
}
static volatile DWORD g_diedAt;
static __declspec(naked) void Died(void)  // back out of Call, from the stack pointer it kept
{
    __asm {
        mov esp, dword ptr [g_out + 16]
        pop edi
        pop esi
        pop ebx
        pop ebp
        ret
    }
}
static LONG CALLBACK OnFault(EXCEPTION_POINTERS *e)
{
    if (e->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || !g_out[4] || g_diedAt) return EXCEPTION_CONTINUE_SEARCH;
    g_diedAt = e->ContextRecord->Eip | 0x80000000;  // (0 = alive)
    e->ContextRecord->Eip = (DWORD)(ULONG_PTR)Died;
    return EXCEPTION_CONTINUE_EXECUTION;
}
static int Run(const int *cls, int n, int action, int obj, int file)  // 1 = came back
{
    Queue(cls, n);
    memset(g_flags, 0, sizeof g_flags), g_flags[0x14] = (BYTE)obj, g_flags[0x15] = (BYTE)file;
    D(0x10A1C34) = action, D(0xFD5C3C) = 0, D(0xFD5A90) = 1;
    g_idN = 0, g_diedAt = 0;
    g_out[4] = g_out[5] = 0;
    Call();
    if (g_diedAt) return 0;
    T(g_out[0] == 0x11111111 && g_out[1] == 0x22222222 && g_out[2] == 0x33333333 && g_out[3] == 0x44444444, "the registers come back");
    T(g_out[4] == g_out[5], "the stack comes back (%08lX, %08lX; %d requests, action %d)", g_out[4], g_out[5], n, action);
    if (action != 10) T(D(0xFD1A40) == 0 && D(0xFD1A48) == 0, "the queue is cleared");  // (the game keeps it while the player dies)
    return 1;
}
// The rules of the pass, from its comment in the decompilation, with a list of `room` places
static int Rules(const int *cls, int n, int action, int obj, int file, int room, int *want)
{
    int id[64], c[64], k = 0, i, w = 0, b3 = 0, b12 = 0, b4 = 0;
    const int first = n > 5 ? 5 : n;
    if (action == 10) return 0;
    for (i = 0; i < first; ++i)
        if (cls[i]) id[k] = i, c[k++] = cls[i];
    for (i = 0; i < k; ++i) {
        if (c[i] == 1 || c[i] == 2) { if (action == 6) c[i] = 0; else b4 = b3 = 1; }
        else if (c[i] == 4) b12 = b3 = 1;
    }
    if (obj) b4 = 1;
    if (file) b12 = b3 = 1;
    for (i = first; i < n && k < room; ++i)
        if (cls[i]) id[k] = i, c[k++] = cls[i];
    for (i = 0; i < k; ++i)
        if (!((c[i] == 1 || c[i] == 2) && b12) && !(c[i] == 3 && b3) && !(c[i] == 4 && b4)) want[w++] = id[i];
    return w;
}
static DWORD g_seed = 82;
static DWORD Rnd(DWORD n) { g_seed = g_seed * 1103515245 + 12345; return (g_seed >> 12) % n; }

int main(int argc, char **argv)
{
    const int stock = argc > 1 && !strcmp(argv[1], "stock");
    FILE *f = fopen(EXE, "rb");
    long len;
    int i, r, n, hand, want[64], w, long6 = 0, full = 0;
    static const int kSix[6] = { 5, 5, 5, 5, 5, 5 };
    DWORD old;
    (void)g_arena;
    if (!f) { printf("no %s\n", EXE); return 2; }
    fseek(f, 0, SEEK_END), len = ftell(f), fseek(f, 0, SEEK_SET);
    g_file = (BYTE *)malloc(len), fread(g_file, 1, len, f), fclose(f);
    if ((ULONG_PTR)g_arena > 0x400000 || !VirtualProtect((void *)0x400000, 0x1000000, PAGE_EXECUTE_READWRITE, &old)) { printf("the block is not over 0x400000 (%p)\n", (void *)g_arena); return 2; }

    if (!AddVectoredExceptionHandler(1, OnFault)) return 2;

    // the stock game: five are fine, six are the death that was seen
    GameFresh(0), Fresh();
    T(Run(kSix, 5, 0, 0, 0) && g_idN == 5, "stock: five start");
    r = Run(kSix, 6, 0, 0, 0);
    T(!r && g_diedAt == 0x80000005, "stock: six jump to address 5 (came back %d, at %08lX)", r, g_diedAt);
    if (stock) T(r, "six events in one tick end the game");

    for (hand = 0; hand < 2; ++hand) {  // 1 = with the reaching hand's place in the same function
        GameFresh(hand), SixInstall(), Fresh();
        T(g_sixIn && !g_anoms && g_logs == 1 && g_pokes == 4, "the guard is in (%d writes)", g_pokes);
        T(Run(kSix, 6, 0, 0, 0) && g_idN == 6 && g_ids[5] == 5, "six start (%d)", g_idN);
        T(g_sixMost == 6 && !g_sixFull, "the longest list is known (%lu)", g_sixMost);
        SixFrameTick(), SixFrameTick();
        T(g_logs == (hand ? 1 : 2), "one line, once in a session (%d)", g_logs);
        SixSessionLine();
        T(g_logs == (hand ? 2 : 3), "the session's line");
        for (i = 0; i < 40000; ++i) {
            int cls[40], act = Rnd(8) ? 0 : Rnd(2) ? 6 : 10, o = !Rnd(6), fl = !Rnd(6), k = 0, j;
            n = Rnd(4) ? Rnd(17) : Rnd(40);
            for (j = 0; j < n; ++j) cls[j] = Rnd(3) ? 5 : Rnd(6), k += cls[j] != 0;
            w = Rules(cls, n, act, o, fl, SIX_ROOM, want);
            r = Run(cls, n, act, o, fl);
            T(r, "round %d: %d requests (%d with a class), action %d: it comes back (died at %08lX)", i, n, k, act, g_diedAt);
            if (act != 10) T(g_idN == w && !memcmp(g_ids, want, w * sizeof(int)), "round %d: %d requests: %d start, not %d", i, n, w, g_idN);
            long6 += k > 5, full += k > SIX_ROOM;
        }
        T(g_sixMost == SIX_ROOM && g_sixFull, "the full list was met");
    }
    // the same queues in the stock game wherever it lives: the same answer
    for (i = 0; i < 4000; ++i) {
        int cls[12], a[64], an, act = Rnd(8) ? 0 : 6, o = !Rnd(6), fl = !Rnd(6), k = 0, j;
        n = Rnd(12);
        for (j = 0; j < n; ++j) cls[j] = Rnd(2) ? 1 + Rnd(5) : 0, k += cls[j] != 0;
        if (k > 5) continue;
        if (i % 50 == 0) GameFresh(0);
        else for (j = 0; j < 3; ++j) *B(j == 0 ? 0x4F7372 : j == 1 ? 0x4F73B4 : 0x4F753B) = 0x38;
        if (*B(0x4F74BC) == 0xE8) D(0x4F74BD) = 0x4D0D00 - 0x4F74C1;
        Fresh();
        T(Run(cls, n, act, o, fl), "stock lives with %d", k);
        an = g_idN, memcpy(a, g_ids, sizeof a);
        SixInstall(), Fresh();
        T(g_sixIn && Run(cls, n, act, o, fl) && g_idN == an && !memcmp(a, g_ids, an * sizeof(int)), "the same as the stock game (%d of %d)", an, n);
    }
    // another mod's bytes, Off, a failed write: nothing or all
    for (i = 0; i < 4; ++i) {
        static const DWORD kAt[4] = { 0x4F7372, 0x4F73B4, 0x4F753B, 0x4F74B3 };
        GameFresh(0), *B(kAt[i]) ^= 0x40, SixInstall();
        T(!g_sixIn && !g_pokes && g_logs == 1 && !g_anoms, "foreign bytes at %08lX: nothing written", kAt[i]);
    }
    GameFresh(0), g_iniOn = 0, SixInstall();
    T(!g_sixIn && !g_pokes && g_logs == 1, "Off: nothing written");
    for (i = 1; i <= 4; ++i) {
        GameFresh(0), g_failAt = i, SixInstall();
        T(!g_sixIn && g_anoms == 1 && *B(0x4F7372) == 0x38 && *B(0x4F73B4) == 0x38 && *B(0x4F753B) == 0x38, "write %d fails: the frame is as it was", i);
    }
    GameFresh(0), g_locked = 1, SixInstall(), g_locked = 0;
    T(!g_sixIn && !g_pokes && g_anoms == 1, "locked code: nothing written");
    GameFresh(0), g_vp = 0, SixInstall();
    T(g_sixIn && g_pokes == 4 && g_vp == 2, "opened once, closed once");
    printf("sixreq_test: %d checks, %d failed (%d queues with more than five, %d with more than %d)\n", g_n, g_bad, long6, full, SIX_ROOM);
    return g_bad != 0;
}
