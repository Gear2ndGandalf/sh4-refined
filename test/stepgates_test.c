// v3.96.0 GATES: native test of the stick gates (src\stepgates.inc) through the frame-rate table's own entries T60FinalInstall /
// T60FinalRate (src\true60_final.inc), test\build_stepgates_test.cmd. The stock exe (SH4Decomp orig\sh4.exe, read only) is laid
// out at its own addresses, as test\gumguard_test.c does. Each scene starts from the stock bytes.
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#pragma bss_seg(".zgame")
__declspec(align(4096)) static BYTE g_arena[0x1400000];
#pragma bss_seg()
#define EXE "sh4.exe"
#define D(a) (*(volatile DWORD *)(ULONG_PTR)(a))
#define F(a) (*(volatile float *)(ULONG_PTR)(a))

static int g_bad, g_n;
static char g_log[8192];
static void Log(const char *f, ...)
{
    const size_t n = strlen(g_log);
    va_list a;
    va_start(a, f), _vsnprintf_s(g_log + n, sizeof g_log - n, _TRUNCATE, f, a), va_end(a);
}
#define LogV Log
static void LogAnomaly(const char *w, const char *f, ...) { (void)w, (void)f; }
#define T(c, ...) do { ++g_n; if (!(c)) { ++g_bad; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// ---- what the mod gives true60_final.inc
typedef struct { DWORD va; BYTE stock[32]; int len; const char *md5; } Site;
static int SiteOk(const Site *s) { (void)s; return 0; }  // the hooks of its neighbours stay out
static int g_pokes, g_failAt;
static int Poke(DWORD va, const void *bytes, int len)
{
    if (++g_pokes == g_failAt) return 0;
    memcpy((void *)(ULONG_PTR)va, bytes, len);
    return 1;
}
static int PokeBranch(DWORD va, BYTE op, const void *to, int len) { (void)va, (void)op, (void)to, (void)len; return 0; }
static int LogQuota(volatile LONG *q, LONG max) { return InterlockedIncrement(q) <= max; }
static char g_iniPath[] = "x.ini";
static const struct { DWORD va; } kTail[] = { { 0x530CA2 } };
#define NTAIL 1
static BYTE g_tailOk[NTAIL];  // the stairs site stays out
static int g_ds, g_pe;        // dsound.dll in the process; it is Playable Eileen's
static HMODULE T_Module(const char *n) { return g_ds && !strcmp(n, "dsound.dll") ? (HMODULE)0x10000000 : NULL; }
static int HasExport(HMODULE m, const char *n) { return m == (HMODULE)0x10000000 && !strcmp(n, "SH4PE_Patches") && g_pe; }
#define GetModuleHandleA T_Module
#include "../src/true60_final.inc"

static const DWORD kVa[4] = { 0x53462E, 0x53CA17, 0x53D126, 0x537B87 };
static BYTE g_stock[4][6], g_stock5[6];
static void Reset(void)
{
    int i;
    for (i = 0; i < 4; ++i) memcpy((void *)(ULONG_PTR)kVa[i], g_stock[i], 6);
    for (i = 0; i < NT60F; ++i) memcpy((void *)(ULONG_PTR)kT60Final[i].va, kT60Final[i].orig, 6);
    g_log[0] = 0, g_pokes = g_failAt = 0, g_ds = 1, g_pe = 0;
    T60FinalRate(-1);
}
static int Stock(void)  // how many of the four hold the exe's bytes
{
    int i, n = 0;
    for (i = 0; i < 4; ++i) n += !memcmp((void *)(ULONG_PTR)kVa[i], g_stock[i], 6);
    return n;
}
static DWORD Bits(DWORD va) { return D(D(va + 2)); }
static int Load(void)
{
    static BYTE file[0x600000];
    FILE *f = fopen(EXE, "rb");
    IMAGE_NT_HEADERS *nt;
    IMAGE_SECTION_HEADER *s;
    int i;
    if (!f) return 0;
    fread(file, 1, sizeof file, f), fclose(f);
    nt = (IMAGE_NT_HEADERS *)(file + ((IMAGE_DOS_HEADER *)file)->e_lfanew);
    s = IMAGE_FIRST_SECTION(nt);
    if (nt->OptionalHeader.ImageBase != 0x400000 || (ULONG_PTR)g_arena > 0x400000 || (ULONG_PTR)g_arena + sizeof g_arena < 0x700000) return 0;
    for (i = 0; i < nt->FileHeader.NumberOfSections; ++i)
        if (s[i].PointerToRawData + s[i].SizeOfRawData <= sizeof file)
            memcpy((void *)(ULONG_PTR)(0x400000 + s[i].VirtualAddress), file + s[i].PointerToRawData, s[i].SizeOfRawData);
    return 1;
}

int main(void)
{
    static const int kRate[] = { 60, 120, 180 };
    DWORD s09, s02;
    int i, r;
    if (!Load()) { printf("the stock exe could not be laid out (arena at %p)\n", (void *)g_arena); return 2; }
    for (i = 0; i < 4; ++i) memcpy(g_stock[i], (void *)(ULONG_PTR)kVa[i], 6);
    memcpy(g_stock5, (void *)0x531C86, 6);
    s09 = D(0x5B7520), s02 = D(0x5B7460);
    T(D(0x534630) == 0x5B7520 && D(0x537B89) == 0x5B7460 && s09 == 0x3F666666 && s02 == 0x3E4CCCCD, "the exe's gates are 0.9 and 0.2");

    Reset(), T60FinalInstall();  // without her (Windows' own dsound.dll)
    T(Stock() == 0, "without Playable Eileen the four gates are written (%d stock)", Stock());
    T(D(0x5B7520) == s09 && D(0x5B7460) == s02 && !memcmp((void *)0x531C86, g_stock5, 6), "the shared constants and 0x531C86 stay");
    T(Bits(kVa[0]) == s09 && Bits(kVa[1]) == s09 && Bits(kVa[2]) == s09 && Bits(kVa[3]) == s02, "before the first rate: the stock bits");
    for (i = 0; i < 7; ++i) {  // 60, 120, 180, 30, 180, 60, 120: each change at once, each way
        static const int kRi[7] = { 0, 1, 2, -1, 2, 0, 1 };
        const int ri = kRi[i], rate = ri < 0 ? 30 : kRate[ri];
        const float k = 30.0f / (float)rate, full = (1.0f / (float)rate) * 30.0f;
        T60FinalRate(ri);
        for (r = 0; r < 4; ++r) {
            const float g = F(D(kVa[r] + 2)), want = (r == 3 ? 0.2f : 0.9f) * k;
            T(fabsf(g - want) <= want * 1e-6f, "%08lX at %d: %.7f, wanted %.7f", kVa[r], rate, g, want);
            T(full > g, "%08lX at %d: a full push (%.4f) passes %.4f", kVa[r], rate, full, g);
            if (ri < 0) T(Bits(kVa[r]) == (r == 3 ? s02 : s09), "%08lX at 30: the stock bits", kVa[r]);
        }
    }
    T(strstr(g_log, "4/4 stick gates") != NULL, "the log says so");

    Reset(), g_pe = 1, T60FinalInstall();  // her dll is there, her patches not (yet) in: still hers
    T(Stock() == 4, "Playable Eileen loaded: nothing written (%d stock)", Stock());
    T(strstr(g_log, "Playable Eileen's") != NULL, "the log says whose they are");
    Reset(), g_ds = 0, T60FinalInstall();
    T(Stock() == 0, "no dsound.dll at all: written");

    for (i = 0; i < 4; ++i) {  // one foreign site: none
        Reset(), D(kVa[i] + 2) = 0x5B7464, T60FinalInstall();
        T(Stock() == 3 && D(kVa[i] + 2) == 0x5B7464, "%08lX foreign: none written, the foreign one kept (%d stock)", kVa[i], Stock());
        T(strstr(g_log, "is not stock: none of the 4") != NULL, "%08lX foreign: one log line", kVa[i]);
    }
    for (i = 1; i <= 4; ++i) {  // a failed write: all back
        Reset(), g_failAt = i, T60FinalInstall();
        T(Stock() == 4, "write %d fails: all put back (%d stock)", i, Stock());
    }
    printf("stepgates_test: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
