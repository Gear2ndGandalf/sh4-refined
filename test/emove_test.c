// v3.98.0 MOVE: src\emove_sim.h and src\emove.inc: her movement in Room 302 (bit 32). The site 0x52DF2C, the player block and the game's words are
// memory of this process at the game's own addresses; Playable Eileen is played by a few variables. Build and run: test\build_emove_test.cmd
// "emove_test.exe move.csv" also compares Playable Eileen's own numbers (SH4PlayableEileen\staging\s88_remake\k2\spec_data\move.csv).
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <float.h>
#include "../src/r302_sim.h"
#include "../src/ebody_env.h"

#define MI(a) (*(volatile int *)(ULONG_PTR)(a))
#define MB(a) ((BYTE *)(ULONG_PTR)(a))
static int g_n, g_fail, g_anom, g_logs, g_noWrite;
static void Chk(int ok, int line, const char *what) { ++g_n; if (!ok) ++g_fail, printf("FAIL %d: %s\n", line, what); }
#define T(c) Chk(!!(c), __LINE__, #c)
static char g_last[512];
static void Log(const char *f, ...) { va_list a; va_start(a, f), _vsnprintf_s(g_last, sizeof g_last, _TRUNCATE, f, a), va_end(a), ++g_logs; }
static void LogAnomaly(const char *w, const char *f, ...) { (void)w, (void)f, ++g_anom; }
static int LogQuota(volatile LONG *q, LONG m) { return InterlockedIncrement(q) <= m; }
typedef struct { DWORD va; BYTE stock[8]; int len; } Site;
typedef struct { DWORD va; int len; BYTE b[8]; } GpPatch;
static void GpBranch(GpPatch *p, DWORD va, BYTE op, const void *to, int len) { const DWORD rel = (DWORD)(ULONG_PTR)to - (va + 5); p->va = va, p->len = len, p->b[0] = op, memcpy(p->b + 1, &rel, 4); }
static int GpApplyAll(const GpPatch *p, int n, const char *w) { (void)n, (void)w; if (g_noWrite) return 0; memcpy(MB(p->va), p->b, p->len); return 1; }
#define HY_P ((BYTE *)(ULONG_PTR)0x10A0F20)
#define HY_STAGE (*(volatile const DWORD *)(ULONG_PTR)0xFD5A90)
typedef struct { volatile long built, shown; volatile float feel; } EbTable;
static EbTable SH4R_Room302Eileen;
static struct { volatile long collapse; } g_pe0, *g_ebPe = &g_pe0;
enum { EYK_PAD };
static float g_row = 1;
static float EyVal(int k) { (void)k; return g_row; }
static volatile long g_omCapX, g_omCapY; static LONG g_omCapSeen; static DWORD g_omCapTick; static int g_omReady = 1;
static R3Export SH4R_Room302;
static HMODULE g_r3Pe; static const R3PeYield *g_r3Yield; static R3PeYield g_y; static char g_r3PeIni[MAX_PATH]; static int g_lists;
static int R3PeLists(DWORD va, DWORD len) { return g_lists && va == 0x52DF2C && len == 5; }
static int g_on = 1, g_boom, g_noExport;
static int __cdecl PeOn(void) { if (g_boom) *(volatile int *)4 = 1; return g_on; }
static int HasExport(HMODULE m, const char *n) { (void)m; return !g_noExport && !strcmp(n, "SH4PE_Enabled"); }
static void *Proc(HMODULE m, const char *n) { (void)m, (void)n; return (void *)PeOn; }
#define GetProcAddress Proc
#include "../src/emove.inc"

static float g_got[20]; static int g_calls, g_same;
static int __cdecl Move(float *fl) { memcpy(g_got, fl, sizeof g_got), ++g_calls; return 0x4321; }  // 0x52D710
static int __declspec(naked) __cdecl Call(float *fl)  // the caller: edi holds its output and must survive
{
    __asm {
        push edi
        push ebx
        mov edi, 0x13579
        mov ebx, 0x24680
        push dword ptr [esp + 12]
        mov eax, 0x52DF20
        call eax
        add esp, 4
        mov ecx, 0
        cmp edi, 0x13579
        jne bad
        cmp ebx, 0x24680
        jne bad
        mov ecx, 1
    bad:
        mov g_same, ecx
        pop ebx
        pop edi
        ret
    }
}
#pragma bss_seg(".zgame")
__declspec(align(4096)) static BYTE g_arena[0x1200000];  // the game's addresses: linked at 0x200000, a block behind the code (as ebody_host_test.c)
#pragma bss_seg()
static const BYTE kStock[5] = { 0xE8, 0xDF, 0xF7, 0xFF, 0xFF }, kHers[5] = { 0xE8, 1, 2, 3, 4 };
static void Fresh(int yieldExp, int decided, long yield, const BYTE *site)
{
    memcpy(MB(0x52DF2C), site, 5);
    g_y.decided = decided, g_y.yield = yield, g_r3Yield = yieldExp ? &g_y : NULL, g_r3Pe = (HMODULE)1;
    SH4R_Room302.offer = 47, g_evOwn = R3_OWN_NONE, g_evFault = 0, g_evWalk = 1, g_evBody = 0, g_evPeOn = NULL;
    memset(&g_ebMove, 0, sizeof g_ebMove), memset(&g_evEase, 0, sizeof g_evEase), memset(&g_evOut, 0, sizeof g_evOut);
    g_anom = g_lists = g_noWrite = g_boom = g_noExport = 0, g_omReady = g_on = 1, g_row = 1;
    MI(0xFD5A90) = 1, MI(0x10A0F20 + 0x410) = 0, MI(0x5D5248) = 60, *MB(0x1091AE7) = 1, g_pe0.collapse = 0;
    SH4R_Room302Eileen.built = 7, SH4R_Room302Eileen.feel = 1, g_omCapSeen = 0;
}
static int Site_(const BYTE *b) { return !memcmp(MB(0x52DF2C), b, 5); }
static float g_fl[20];
static void Step(float f, float s, float r) { memset(g_fl, 0, sizeof g_fl), g_fl[0] = f, g_fl[2] = 5, g_fl[3] = s, g_fl[19] = r; g_calls = 0; T(Call(g_fl) == 0x4321 && g_same && g_calls == 1); }
static int Got(float f, float s, float r) { return fabsf(g_got[0] - f) < 2e-6f && fabsf(g_got[3] - s) < 2e-6f && fabsf(g_got[19] - r) < 2e-6f && g_got[2] == 5; }
static int Back(float f, float s, float r) { return g_fl[0] == f && g_fl[3] == s && g_fl[19] == r; }

static void Csv(const char *path)
{
    FILE *f = fopen(path, "r"); char l[512], c[64]; int n = 0, bad = 0; float worst = 0; EmvEase e;
    if (!f) { printf("no %s\n", path), ++g_fail; return; }
    fgets(l, sizeof l, f), memset(&e, 0, sizeof e);
    while (fgets(l, sizeof l, f)) {
        float feel, walk, in[3], mv[3], af[3], fl[20]; int fps, body, down, ev, pad, rx, ry, st, t, k; EmvIn i; EmvOut o;
        if (sscanf(l, "%63[^,],%d,%f,%f,%d,%d,%d,%d,%d,%d,%d,%d,%f,%f,%f,%f,%f,%f,%f,%f,%f", c, &fps, &feel, &walk, &body, &down, &ev, &pad, &rx, &ry, &st, &t, in, in + 1, in + 2,
                   mv, mv + 1, mv + 2, af, af + 1, af + 2) != 21) { ++bad; continue; }
        if (!t) memset(&e, 0, sizeof e);
        memset(fl, 0, sizeof fl), fl[0] = in[0], fl[3] = in[1], fl[19] = in[2], memset(&o, 0, sizeof o);
        i.lying = down, i.body = body, i.feel = feel, i.walk = walk, i.fps = fps, i.pad = pad == 1, i.rawX = rx, i.rawY = ry, i.strafe = st;
        if (!ev) EmvBefore(&e, &i, fl, &o);
        for (k = 0; k < 3; ++k) { const float d = fabsf(fl[k == 0 ? 0 : k == 1 ? 3 : 19] - mv[k]); if (d > worst) worst = d; if (!(d < 2e-6f)) ++bad; }
        EmvAfter(&o, fl);
        for (k = 0; k < 3; ++k) if (!(fabsf(fl[k == 0 ? 0 : k == 1 ? 3 : 19] - af[k]) < 2e-6f)) ++bad;
        ++n;
    }
    fclose(f), printf("move.csv: %d ticks, %d numbers off, largest difference %g\n", n, bad, worst);
    T(n == 864 && !bad);
}
int main(int argc, char **argv)
{
    int i; const float nan = (float)(HUGE_VAL - HUGE_VAL);
    DWORD old;
    if ((ULONG_PTR)g_arena > 0x400000 || (ULONG_PTR)g_arena + sizeof g_arena < 0x13E0000 || !VirtualProtect(g_arena, sizeof g_arena, PAGE_EXECUTE_READWRITE, &old)) return printf("the block does not cover the game (%p)\n", g_arena), 2;
    {
        // 0x52DF20: push [esp + 4]; jmp 0x52DF2C -- 0x52DF2C: the site's call -- 0x52DF31: add esp, 4; ret. 0x52D710: jmp Move
        const int rel = (int)((BYTE *)Move - MB(0x52D715));
        *MB(0x52D710) = 0xE9, memcpy(MB(0x52D711), &rel, 4);
        memcpy(MB(0x52DF20), "\xFF\x74\x24\x04\xEB\x06", 6), memcpy(MB(0x52DF31), "\x83\xC4\x04\xC3", 4);
    }
    // ---- whose it is
    Fresh(1, 1, 47, kStock), g_r3Pe = NULL, EvDecide(0, "t"); T(!EvTaken() && Site_(kStock) && SH4R_Room302.offer == 47 && !g_ebMove.mine);  // no Playable Eileen
    Fresh(0, 0, 0, kHers), EvDecide(0, "t"), EvDecide(1, "t"); T(!EvTaken() && Site_(kHers) && !g_anom && SH4R_Room302.offer == 47);      // one without the hand-over
    Fresh(1, 1, 15, kHers), EvDecide(0, "t"), EvDecide(1, "t"); T(!EvTaken() && Site_(kHers) && !g_anom && g_evOwn == R3_OWN_PE);          // v1.44: hers, her jump in place
    Fresh(1, 1, 15, kStock), EvDecide(0, "t"); T(!EvTaken() && Site_(kStock) && !g_ebMove.mine);
    Fresh(1, 1, 47, kStock), EvDecide(0, "t"); T(EvTaken() == 32 && EvSiteState() == R3S_OURS && g_ebMove.mine && !g_anom && g_evWalk == 1);  // she gives it
    EvDecide(1, "t"); T(EvTaken() == 32 && EvSiteState() == R3S_OURS);
    Fresh(1, 0, 0, kStock), EvDecide(0, "t"); T(!EvTaken() && Site_(kStock) && SH4R_Room302.offer == 47 && g_evOwn == R3_OWN_WAIT);         // our Init first
    g_y.decided = 1, g_y.yield = 47, EvDecide(1, "t"); T(EvTaken() == 32 && EvSiteState() == R3S_OURS);
    Fresh(1, 0, 0, kHers), EvDecide(0, "t"); T(SH4R_Room302.offer == 15 && !EvTaken());                                                  // another module's site: not offered, so she keeps it
    g_y.decided = 1, g_y.yield = 15, EvDecide(1, "t"); T(!EvTaken() && Site_(kHers) && !g_anom);
    Fresh(1, 0, 0, kStock), g_omReady = 0, EvDecide(0, "t"); T(SH4R_Room302.offer == 15);                                                // no stick of ours: not offered
    Fresh(1, 1, 47, kHers), EvDecide(0, "t"); T(!EvTaken() && Site_(kHers) && g_anom == 1 && !g_ebMove.mine);                             // given, another module's bytes
    Fresh(1, 1, 47, kStock), g_lists = 1, EvDecide(0, "t"); T(!EvTaken() && Site_(kStock) && g_anom == 1);
    Fresh(1, 1, 47, kStock), g_noWrite = 1, EvDecide(0, "t"); T(!EvTaken() && !g_ebMove.mine);
    // ---- Walk Speed: one step, one factor
    GetFullPathNameA("out\\emove_test.ini", sizeof g_r3PeIni, g_r3PeIni, NULL), DeleteFileA(g_r3PeIni);
    Fresh(1, 1, 45, kStock), EvDecide(0, "t"); T(EvTaken() == 32 && g_evWalk == 0.65f);
    WritePrivateProfileStringA("Room302", "WalkSpeed", "0,8", g_r3PeIni);
    Fresh(1, 1, 45, kStock), EvDecide(0, "t"); T(g_evWalk == 0.8f);
    SH4R_Room302Eileen.feel = 0, Step(0.5f, 0, 0); T(Got(0.4f, 0, 0) && Back(0.5f, 0, 0));
    Fresh(1, 1, 47, kStock), EvDecide(0, "t"); T(g_evWalk == 1); SH4R_Room302Eileen.feel = 0, Step(0.5f, 0, 0); T(Got(0.5f, 0, 0));
    DeleteFileA(g_r3PeIni);
    T(EmvWalkParse("") == 0.65f && EmvWalkParse("0.2") == 0.5f && EmvWalkParse("9") == 1.5f && EmvWalkParse("nan") == 0.65f && EmvWalkParse("1") == 1 && EmvWalk(1, 0.7f) == 1 && EmvWalk(0, 0.7f) == 0.7f);
    // ---- the site
    Fresh(1, 1, 47, kStock), EvDecide(0, "t");
    Step(0.5f, 0, 0), T(Got(0.052580f, 0, 0) && Back(0.5f, 0, 0) && g_ebMove.inOk == 1 && g_ebMove.inF == 0.5f && g_ebMove.inS == 0);      // Playable Eileen's own numbers
    Step(0.5f, 0, 0), T(Got(0.099631f, 0, 0)); Step(0.5f, 0, 0), T(Got(0.141734f, 0, 0));
    Step(0, 0.4f, 1), T(g_got[0] == 0 && g_got[3] > 0.14f && Back(0, 0.4f, 1) && g_ebMove.inS == 0.4f && g_got[19] > 0 && g_got[19] < 0.2f);   // the direction at once, the run share softly
    SH4R_Room302Eileen.built = 8, Step(0.5f, 0, 0), T(Got(0.052580f, 0, 0));                                                              // another body starts at rest
    g_ebMove.inOk = 0, g_pe0.collapse = 1, Step(0.5f, 0.3f, 1), T(Got(0, 0, 0) && Back(0.5f, 0.3f, 1) && !g_ebMove.inOk);                  // she lies
    g_pe0.collapse = 0;
    g_on = 0, Step(0.5f, 0.3f, 1), T(Got(0.5f, 0.3f, 1) && Back(0.5f, 0.3f, 1) && !g_ebMove.inOk), g_on = 1;                               // Henry: the stock call
    MI(0xFD5A90) = 0x12, Step(0.5f, 0.3f, 1), T(Got(0.5f, 0.3f, 1) && !g_ebMove.inOk), MI(0xFD5A90) = 1;
    MI(0x10A0F20 + 0x410) = 1, Step(0.5f, 0.3f, 1), T(Got(0.5f, 0.3f, 1) && !g_ebMove.inOk), MI(0x10A0F20 + 0x410) = 0;                    // an event
    for (i = 0; i < 3; ++i) { const EmvEase was = g_evEase; Step(i == 0 ? nan : 0.5f, i == 1 ? nan : 0, i == 2 ? nan : 0); T(!memcmp(&was, &g_evEase, sizeof was) && !g_ebMove.inOk && (i == 0 ? g_got[3] == 0 : g_got[0] == 0.5f)); }
    SH4R_Room302Eileen.built = 0, Step(0.5f, 0, 0), T(Got(0.5f, 0, 0) && g_ebMove.inOk);                                                 // no body: the game's step
    // ---- the stick
    g_omCapX = 0, g_omCapY = -1000, g_omCapSeen = 1, g_omCapTick = GetTickCount();
    Step(0, 0, 1), T(Got(0.5f, 0, 1) && Back(0.5f, 0, 1));
    g_omCapY = -620, Step(0, 0, 1), T(Got(0.25f, 0, 1)); g_omCapY = -500, Step(0, 0, 1), T(fabsf(g_got[0] - 0.5f * 0.26f / 0.76f) < 1e-6f && g_got[19] == 0);
    g_omCapY = 1000, Step(0, 0, 0), T(Got(-0.4f, 0, 0)); g_omCapY = 0, g_omCapX = 1000, Step(0, 0, 0), T(Got(0, 0.4f, 0));
    *MB(0x1091AE7) = 0, Step(0, 0.1f, 0), T(Got(0, 0.1f, 0)), *MB(0x1091AE7) = 1;
    g_omCapX = 230, Step(0.5f, 0, 0), T(Got(0.5f, 0, 0));                                                                                // the dead band: the keys stay
    g_omCapX = 1000, g_omCapTick = GetTickCount() - 400, Step(0.5f, 0, 0), T(Got(0.5f, 0, 0));                                             // an old poll
    g_omCapTick = GetTickCount(), g_row = 0, Step(0.5f, 0, 0), T(Got(0.5f, 0, 0)), g_row = 1;                                              // the row Off
    // ---- a fault: the game's own movement for the session
    SH4R_Room302Eileen.built = 9, g_boom = 1, Step(0.5f, 0, 0), T(Got(0.5f, 0, 0) && g_evFault && g_anom == 1), g_boom = 0, Step(0.5f, 0, 0), T(Got(0.5f, 0, 0) && g_anom == 1);
    // ---- the same second at every rate: the eased step after 0.3 s
    for (i = 0; i < 4; ++i) {
        static const int kFps[4] = { 30, 60, 120, 180 }; EmvEase e; EmvIn in; EmvOut o; int k; float fl[20];
        memset(&e, 0, sizeof e), memset(&in, 0, sizeof in), in.body = 1, in.feel = in.walk = 1, in.fps = kFps[i];
        for (k = 0; k < kFps[i] * 3 / 10; ++k) memset(fl, 0, sizeof fl), fl[0] = 30.0f / (float)kFps[i], EmvBefore(&e, &in, fl, &o);
        T(fabsf(fl[0] * (float)kFps[i] / 30.0f - (1 - expf(-2.0f))) < 3e-3f);  // (180: the first tick's 5 % is more than its share, as in Playable Eileen)
    }
    if (argc > 1) Csv(argv[1]);
    printf("emove: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
