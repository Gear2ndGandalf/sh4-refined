// v3.116.0 STICK: native test of src\stickfix.inc (test\build_stickfix_test.cmd). The stock exe (SH4Decomp orig\sh4.exe, read only) is laid out at
// its own addresses in this program and its OWN AxisEvent 0x406F50 and PadEvent 0x406C50 run, with and without the repair.
// The truth is a rule of its own: a stick past 300 to a side holds that side's bit and no other. Playable Eileen's PadAxis (v1.58.0, written off
// from her source) must give the same events in the same order. Usage: stickfix_test.exe [stock] (stock = without the repair: it must fail).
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

// ---- what the mod gives stickfix.inc
typedef struct { DWORD va; BYTE stock[32]; int len; const char *md5; } Site;
typedef struct { DWORD offer; } R3Export;
static R3Export SH4R_Room302;
static HMODULE g_r3Pe;
static DWORD g_r3PeVer;
static int g_lists;  // Playable Eileen's patch list has the place
static int R3PeLists(DWORD va, DWORD len) { T(va == 0x406F50 && len == 5, "asked for the place itself"); return g_lists; }
static int g_pokes, g_fail;
static int PokeBranch(DWORD va, BYTE op, const void *to, int len)
{
    ++g_pokes;
    if (g_fail) return 0;
    *B(va) = op, D(va + 1) = (DWORD)(ULONG_PTR)to - (va + 5);
    T(op == 0xE9 && len == 5, "a jump of five bytes");
    return 1;
}
static char g_iniPath[] = "x.ini";
static int g_iniOn = 1;
static UINT T_Ini(const char *sec, const char *key, INT def, const char *path)
{
    (void)path;
    T(!strcmp(sec, "Fixes") && !strcmp(key, "StickFlick") && def == 1, "the hidden key is [Fixes] StickFlick, default 1");
    return (UINT)g_iniOn;
}
#define GetPrivateProfileIntA T_Ini
#include "../src/stickfix.inc"

// ---- the game at its own addresses
static BYTE *g_file;
static void Fresh(void)
{
    const IMAGE_NT_HEADERS32 *nt = (const IMAGE_NT_HEADERS32 *)(g_file + *(DWORD *)(g_file + 0x3C));
    const IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    int i;
    for (i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        const DWORD n = s[i].SizeOfRawData < s[i].Misc.VirtualSize ? s[i].SizeOfRawData : s[i].Misc.VirtualSize;
        memcpy(B(0x400000 + s[i].VirtualAddress), g_file + s[i].PointerToRawData, n);
    }
    FlushInstructionCache(GetCurrentProcess(), B(0x406000), 0x3000);
    g_sfState = SF_NO, memset((void *)g_sfFlicks, 0, sizeof g_sfFlicks), g_pokes = g_fail = g_logs = g_anoms = 0, g_last[0] = 0, g_iniOn = 1;
    g_r3Pe = NULL, g_r3PeVer = 0, g_lists = 0, SH4R_Room302.offer = 63 | 64;  // v3.117.0: offered since the dll was loaded
}
typedef struct { BYTE b[0x2A4]; } Input;
static const DWORD kId[4] = { 0, 4, 8, 0x14 };  // lX, lY, lRy, lRx, as the poll asks them
static volatile DWORD g_regs[5];
static void *g_cIn;
static long g_cV, *g_cLast;
static DWORD g_cId;
static __declspec(naked) void CallAxis(void)  // the poll's own call, with marks in the registers the function must give back
{
    __asm {
        push ebp
        push ebx
        push esi
        push edi
        mov dword ptr [g_regs + 16], esp
        push g_cId
        push g_cLast
        push g_cV
        mov ecx, g_cIn
        mov ebx, 11111111h
        mov esi, 22222222h
        mov edi, 33333333h
        mov ebp, 44444444h
        mov eax, 406F50h
        call eax
        mov dword ptr [g_regs], ebx
        mov dword ptr [g_regs + 4], esi
        mov dword ptr [g_regs + 8], edi
        mov dword ptr [g_regs + 12], ebp
        sub dword ptr [g_regs + 16], esp
        add esp, dword ptr [g_regs + 16]
        pop edi
        pop esi
        pop ebx
        pop ebp
        ret
    }
}
static void Axis(Input *in, long v, long *last, int a)
{
    g_cIn = in, g_cV = v, g_cLast = last, g_cId = kId[a];
    CallAxis();
    T(g_regs[0] == 0x11111111 && g_regs[1] == 0x22222222 && g_regs[2] == 0x33333333 && g_regs[3] == 0x44444444 && !g_regs[4],
      "registers and stack as they were (stack off by %d)", (int)g_regs[4]);
}
#define STICK(in) (*(DWORD *)((in)->b + 0x38))

// the bits of the stock table 0x5FF3AC that a side of an axis holds; 0 = the axis is no stick
static DWORD Bits(int a, int side)
{
    const DWORD code = kId[a] << 8 | (side < 0 ? 1 : 3);
    DWORD r = 0;
    int i;
    for (i = 0; i < 8; ++i)
        if ((D(0x5FF3AC + 4 * i) & 0xFFFF) == code) r |= 1u << i;
    return r;
}
static int Side(long v) { return v > 300 ? 1 : v < -300 ? -1 : 0; }

// ---- the events, for the comparison with hers
static DWORD g_ev[64];
static int g_evN;
static void __fastcall FkPadEvent(void *in, void *edx, DWORD code, DWORD up)
{
    (void)in, (void)edx;
    if (g_evN < 64) g_ev[g_evN] = (code & 0xFFFF) | up << 16;
    ++g_evN;
}
static int Hers(long v, long *last, DWORD id, DWORD *ev)  // her PadAxis (SH4EileenWeapons.cpp 24714), as a list of events
{
    long nv = v;
    DWORD dir = 0;
    const DWORD code = (id & 0xff) << 8;
    int n = 0;
    if (v > -300 && v < 300) nv = 0;
    else if (v < -300) dir = 1;
    else if (v > 300) dir = 3;
    if (*last == nv) return 0;
    if (dir) {
        if (*last != 0 && (*last < 0) != (nv < 0)) ev[n++] = code | 1 | 1 << 16, ev[n++] = code | 3 | 1 << 16;
        ev[n++] = code | dir, *last = nv;
    } else if (*last != 0) *last = 0, ev[n++] = code | 1 | 1 << 16, ev[n++] = code | 3 | 1 << 16;
    return n;
}
static unsigned g_seed = 12345;
static unsigned Rnd(void) { return (g_seed = g_seed * 1103515245u + 12345u) >> 8; }
static long Value(void)
{
    static const long kEdge[] = { 0, 1, -1, 299, 300, 301, -299, -300, -301, 1000, -1000, 999, -999 };
    return Rnd() % 3 ? kEdge[Rnd() % 13] : (long)(Rnd() % 2001) - 1000;
}

int main(int argc, char **argv)
{
    const int stock = argc > 1 && !strcmp(argv[1], "stock");
    FILE *f = fopen(EXE, "rb");
    long len;
    int i, k, a, crossed = 0;
    DWORD old;
    if (!f) { printf("no %s\n", EXE); return 2; }
    fseek(f, 0, SEEK_END), len = ftell(f), fseek(f, 0, SEEK_SET);
    g_file = (BYTE *)malloc(len), fread(g_file, 1, len, f), fclose(f);
    g_arena[0] = 0;
    if ((ULONG_PTR)g_arena > 0x400000 || !VirtualProtect((void *)0x400000, 0x1000000, PAGE_EXECUTE_READWRITE, &old)) { printf("the block is not over 0x400000\n"); return 2; }

    // the table is the stock one: every side of every axis moves one stick bit
    Fresh();
    for (a = 0; a < 4; ++a) T(Bits(a, -1) && Bits(a, 1) && Bits(a, -1) != Bits(a, 1), "axis %d has two bits", a);

    // the flick that froze: right, left with no poll between; the game's own floats' source reads 0 without the repair
    Fresh();
    if (!stock) SfDecide(0);
    T(stock || (g_sfState == SF_IN && SH4R_Room302.offer == (63 | 64) && g_logs == 1 && !g_anoms), "in at start: bit 64 is offered, one line");
    for (a = 0; a < 4; ++a) {
        Input in;
        long last = 0;
        memset(&in, 0, sizeof in);
        Axis(&in, 900, &last, a), T(STICK(&in) == Bits(a, 1), "axis %d to one side", a);
        Axis(&in, -900, &last, a), T(STICK(&in) == Bits(a, -1) && last == -900, "axis %d flicked: only the new side is held (%08lX)", a, STICK(&in));
        Axis(&in, -900, &last, a), T(STICK(&in) == Bits(a, -1), "axis %d held there", a);
        Axis(&in, 900, &last, a), T(STICK(&in) == Bits(a, 1) && last == 900, "axis %d flicked back", a);
        Axis(&in, 10, &last, a), T(!STICK(&in) && !last, "axis %d let go", a);
    }
    if (!stock) T(g_sfFlicks[0] == 2 && g_sfFlicks[1] == 2 && g_sfFlicks[2] == 2 && g_sfFlicks[3] == 2, "each flick is counted for its axis");

    // 4000 random runs of 40 polls of all four axes, with buttons and keys' bits of others in the input: always the truth; without a crossing the
    // whole object is the stock game's, byte for byte
    for (i = 0; i < 4000; ++i) {
        static long v[40][4];
        static BYTE want[40][sizeof(Input)];
        Input in;
        long last[4] = { 0 }, l0[4] = { 0 };
        int cross = 0, bad = -1;
        long p[4] = { 0 };
        for (k = 0; k < 40; ++k)
            for (a = 0; a < 4; ++a) {
                v[k][a] = Value();
                if (i & 1 && Side(p[a]) * Side(v[k][a]) < 0) v[k][a] = 0;  // half of the runs: never across
                if (Side(p[a]) * Side(v[k][a]) < 0) cross = 1;
                p[a] = v[k][a];
            }
        crossed += cross;
        Fresh();
        memset(&in, 0, sizeof in), *(DWORD *)(in.b + 0x10) = Rnd() & 0x1FFFFF;
        for (k = 0; k < 40; ++k) {
            for (a = 0; a < 4; ++a) Axis(&in, v[k][a], &l0[a], a);
            memcpy(want[k], &in, sizeof in);
        }
        if (!stock) SfDecide(0);
        {
            const DWORD but = *(DWORD *)(want[0] + 0x10);  // (no stock button has a stick's code: they stay)
            memset(&in, 0, sizeof in), *(DWORD *)(in.b + 0x10) = but;
        }
        for (k = 0; k < 40 && bad < 0; ++k) {
            DWORD truth = 0;
            for (a = 0; a < 4; ++a) Axis(&in, v[k][a], &last[a], a), truth |= Side(v[k][a]) ? Bits(a, Side(v[k][a])) : 0;
            if (STICK(&in) != truth || (!cross && memcmp(&in, want[k], sizeof in))) bad = k;
        }
        T(bad < 0, "run %d, poll %d: the bits are the sticks' own sides (%08lX)", i, bad, STICK(&in));
        if (!cross && !stock) T(!(g_sfFlicks[0] | g_sfFlicks[1] | g_sfFlicks[2] | g_sfFlicks[3]) && !memcmp(last, l0, sizeof last), "run %d: nothing to mend", i);
    }

    // the same events in the same order as hers
    if (!stock) {
        long l1[4] = { 0 }, l2[4] = { 0 };
        int bad = 0;
        Fresh(), SfDecide(0);
        *B(0x406C50) = 0xE9, D(0x406C51) = (DWORD)(ULONG_PTR)FkPadEvent - 0x406C55;
        for (i = 0; i < 200000; ++i) {
            DWORD ev[8];
            Input in;
            const int ax = Rnd() & 3;
            const long v = Value();
            const int n = Hers(v, &l2[ax], kId[ax], ev);
            g_evN = 0, Axis(&in, v, &l1[ax], ax);
            bad += g_evN != n || memcmp(g_ev, ev, n * sizeof *ev) || l1[ax] != l2[ax];
        }
        T(!bad, "Playable Eileen's PadAxis: the same events (%d of 200000 differ)", bad);
    }

    // v3.117.0: her Init (dsound.dll) runs before ours, seen live: the bit must stand in the dll as it is loaded, not only from SfDecide on
    {
        static char src[200000];
        FILE *s = fopen("..\\src\\room302.inc", "rb");
        const char *a, *e, *m;
        src[s ? fread(src, 1, sizeof src - 1, s) : 0] = 0;
        if (s) fclose(s);
        a = strstr(src, "R3Export SH4R_Room302 = {"), e = a ? strstr(a, "};") : NULL, m = a ? strstr(a, "| R3_STICK") : NULL;
        T(a && e && m && m < e, "the bit stands in SH4R_Room302's own initial value");
    }

    // who does it
    T(SfDecideRule(1, 0, 0) == SF_IN && SfDecideRule(0, 0, 0) == SF_NO, "without her: at the start");
    T(SfDecideRule(1, 1, 0) == SF_WAIT && SfDecideRule(0, 1, 0) == SF_WAIT && SfDecideRule(0, 1, 1) == SF_NO && SfDecideRule(1, 1, 1) == SF_IN,
      "with her: hers stays; if she left the place alone, ours goes in on the first tick");
    Fresh(), g_r3Pe = (HMODULE)1, g_r3PeVer = 1 << 16 | 58, SfDecide(0);
    T(g_sfState == SF_WAIT && !g_pokes && SH4R_Room302.offer == 127 && !g_logs, "beside her nothing is written at the start, the bit is offered");
    *B(0x406F50) = 0xE9, g_lists = 1, SfDecide(1);
    T(g_sfState == SF_NO && !g_pokes && SH4R_Room302.offer == 63 && !g_anoms && strstr(g_last, "Playable Eileen's (v1.58)"), "hers is in: ours stays out");
    Fresh(), g_r3Pe = (HMODULE)1, g_r3PeVer = 1 << 16 | 58, SfDecide(0), SfDecide(1);
    T(g_sfState == SF_IN && g_pokes == 1 && SH4R_Room302.offer == 127 && strstr(g_last, "first game tick"), "switched off in her ini: ours, on the first tick");
    Fresh(), g_r3Pe = (HMODULE)1, g_r3PeVer = 1 << 16 | 59, *B(0x406F50) = 0xE9, g_lists = 1, SfDecide(0);  // v1.59.0 started first, as seen live
    T(g_sfState == SF_WAIT && !g_pokes && SH4R_Room302.offer == 63, "her hook is in already: nothing offered");
    SfDecide(1);
    T(g_sfState == SF_NO && !g_pokes && SH4R_Room302.offer == 63 && strstr(g_last, "Playable Eileen's (v1.59)"), "v1.59.0: hers stays");
    Fresh(), g_r3Pe = (HMODULE)1, g_r3PeVer = 1 << 16 | 60, SfDecide(0), *B(0x406F54) = 0x90, SfDecide(1);
    T(g_sfState == SF_NO && !g_pokes && SH4R_Room302.offer == 63 && strstr(g_last, "another mod"), "another mod came in between: the bit is taken back");
    Fresh(), g_r3Pe = (HMODULE)1, g_r3PeVer = 1 << 16 | 60, g_iniOn = 0, SfDecide(0);
    T(g_sfState == SF_NO && !g_pokes && SH4R_Room302.offer == 63, "StickFlick=0 beside her: not offered from our start on");
    Fresh(), g_r3Pe = (HMODULE)1, g_fail = 1, SfDecide(0), SfDecide(1);
    T(g_sfState == SF_NO && g_anoms == 1 && SH4R_Room302.offer == 63, "beside her, a failed write: the bit is taken back");
    Fresh(), *B(0x406F54) = 0x90, SfDecide(0);
    T(g_sfState == SF_NO && !g_pokes && SH4R_Room302.offer == 63 && !g_anoms && strstr(g_last, "another mod"), "foreign bytes: nothing written");
    Fresh(), g_iniOn = 0, SfDecide(0);
    T(g_sfState == SF_NO && !g_pokes && SH4R_Room302.offer == 63 && g_logs == 1, "Off: nothing written");
    Fresh(), g_fail = 1, SfDecide(0);
    T(g_sfState == SF_NO && g_anoms == 1 && SH4R_Room302.offer == 63 && *B(0x406F50) == 0x8B, "a failed write: not offered");
    Fresh(), SfDecide(0), g_logs = 0, SfSessionLine();
    T(!g_logs, "no flick, no line at the end");
    g_sfFlicks[2] = 5, SfSessionLine();
    T(g_logs == 1 && strstr(g_last, "right stick 5"), "the session line");
    printf("stickfix_test: %d checks, %d failed (%d of 4000 runs with a flick)\n", g_n, g_bad, crossed);
    return g_bad != 0;
}
