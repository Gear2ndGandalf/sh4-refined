// hudbelt_test.c: v3.86 U5: the rules of src\hudbelt_sim.h and the device part src\hudbelt.inc on a fake Direct3D 8 device.
// Build and run: test\build_hudbelt_test.cmd. Arguments: "ramps" prints every look's ramps, "hand <aspect> <file>" writes the
// hand's alpha (128 x 128 bytes) for the picture sheet. The exe's image starts at 0x400000 and is 24 MB long (g_game), so the
// game's fixed addresses are plain memory here. The byte checks read SH4Decomp's sh4.exe (read only; skipped when it is absent).
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#if __has_include("../src/hudstyle_sim.h")
#include "../src/hudstyle_sim.h"
#else                                          // before the merge: U1's module in its own sandbox
#include "../../sbU1/src/hudstyle_sim.h"
#endif
static unsigned char g_game[0x1800000];
static int g_fails, g_checks;
static void OkF(int c, int line, const char *f, ...)
{
    va_list a;
    ++g_checks;
    if (c || ++g_fails >= 40) return;
    printf("FAIL %d: ", line);
    va_start(a, f), vprintf(f, a), va_end(a);
    printf("\n");
}
#define OK(c, ...) OkF(!!(c), __LINE__, __VA_ARGS__)

// ---------------------------------------------------------------- the pieces of the other files hudbelt.inc uses
#define DEV (*(void ***)0x6E7D94)
#define VT(dev, i) ((*(void ***)(dev))[i])
#define BATCH_SLOTS 2
#define BATCH_USED(b) (*(DWORD *)(0x12F6DC4 + (b) * 12))
#define BATCH_COUNT(b) (*(DWORD *)(0x12F6DC8 + (b) * 12))
#define BATCH_VERTS(b) ((const float *)(0x12F6DE0 + (b) * 280000))
typedef struct { int a0, a1, a2, a3, a4, a5, a6; void *tex; int a8, a9; void *tex2; int a11, a12, mode; } MwFlushArgs;
typedef struct { DWORD va; BYTE stock[32]; int len; const char *md5; } Site;
typedef HRESULT(STDMETHODCALLTYPE *SpSetDW_t)(void *, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpGetDW_t)(void *, DWORD *);
typedef HRESULT(STDMETHODCALLTYPE *SpCreateTex_t)(void *, UINT, UINT, UINT, DWORD, DWORD, DWORD, void **);
typedef HRESULT(STDMETHODCALLTYPE *SpLock_t)(void *, UINT, void *, const void *, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpUnlock_t)(void *, UINT);
typedef HRESULT(STDMETHODCALLTYPE *FxCreatePs_t)(void *, const DWORD *, DWORD *);
typedef HRESULT(STDMETHODCALLTYPE *FxPsc_t)(void *, DWORD, void *, DWORD);
enum { SPV_CREATETEX = 20, SPV_SETPS = 88, SPV_GETPS = 89, FXV_CREATEPS = 87, FXV_SETPSC = 91, FXV_GETPSC = 92 };
enum { FX_FILTER = 0, FXF_NONE = 0, FXF_THERMAL = 3, FXF_GHOST, FXF_NV, FXF_NVMONO, FXF_IRFILM, FXF_SKETCH, FXF_REDREM, FXF_RUST, FXF_VIVID, FXF_N };
static volatile LONG g_fx[4], g_hwIn, g_fxOn = 1;
static int g_ftOn = 1, g_fxPsFailed[FXF_N], g_fxCopyLook = -1, g_fxBackLook = -1, g_edges = 1;
static LONG g_fxBackFrame = -1, g_fxFrame = 10;
static const struct { int tech; } kFxLook[FXF_N] = { { 0 }, { 1 }, { 2 }, { 3 }, { 4 }, { 5 }, { 6 }, { 7 }, { 8 }, { 9 }, { 10 }, { 11 } };
static const float kPvFsK[4] = { 0.35f, 0.65f, 1.0f, 1.35f };
static int PvFsNow(void) { return 2; }
static int GvEdgesOk(void) { return g_edges; }
static int ThCopyDrawnNow(int step, LONG back, LONG frame) { return step == 2 || back == frame; }
static int g_gameplay = 1, g_ended, g_cutOff, g_peOn = -1;
static int FxGameplay(void) { return g_gameplay; }
static int FxEndScreen(void) { return g_ended; }
static DWORD DcAskFrameAddr(void) { return 0x10001234; }
static int FxSceneGate(void)                   // screenfx.inc's rule
{
    const int phase = *(volatile int *)0xFD5C20;
    if (!g_gameplay || g_ended || (phase == 1 && g_cutOff)) return 0;
    if (phase == 0 || phase == 1) return 1;
    if (*(volatile int *)0x107BF54 == 1 && *(volatile DWORD *)0x107BF5C == 0x10005678) return 1;  // (v3.87: the floating menu's own overlay)
    if (ThCopyDrawnNow(*(volatile int *)0x12E3E2C, g_fxBackFrame, g_fxFrame) && g_fxCopyLook >= 0) return 0;
    return *(volatile int *)0x107BF54 == 1 && (*(volatile DWORD *)0x107BF5C == 0x50A5A0 || *(volatile DWORD *)0x107BF5C == DcAskFrameAddr());
}
static int g_mfLive;  // v3.87 M2B: menulive.inc: the floating menu's living picture is drawn in this frame
static int MfLive(void) { return g_mfLive; }
static DWORD MfCbAddr(void) { return 0x10005678; }  // v3.88 P: menu.inc
static int TpPeOn(void) { return g_peOn; }
static int g_owns = 15;  // v3.86 U4: hud.inc: who draws a piece (HudOwns)
static int HudOwns(int bit) { return (g_owns & bit) != 0; }
static float HwS(void) { return 1.0f; }
static int g_logs;
static char g_lastLog[600];
static void Log(const char *f, ...) { va_list a; va_start(a, f); _vsnprintf_s(g_lastLog, sizeof g_lastLog, _TRUNCATE, f, a); va_end(a); ++g_logs; }
static void LogV(const char *f, ...) { (void)f; }
static int LogQuota(volatile LONG *n, LONG max) { return InterlockedIncrement(n) <= max; }
static int g_pe;  // v3.98.0 HUD: hud.inc: HudPe (HUDP_*; 3 = a Playable Eileen that leaves pieces to us)
static int HudPe(void) { return g_pe; }
static int g_siteOk = 1, g_pokes;
#ifdef HUDHERS_TEST                             // v3.98.0 HUD: test\hudhers_test.c runs the exe's own code: real sites, real branches
static int SiteOk(const Site *s) { return !memcmp((const void *)(ULONG_PTR)s->va, s->stock, s->len); }
static int g_pokeFail;                         // the n-th branch cannot be written
static int PokeBranch(DWORD va, BYTE op, const void *to, int len)
{
    if (++g_pokes == g_pokeFail) return 0;
    memset((void *)(ULONG_PTR)va, 0x90, len), *(BYTE *)(ULONG_PTR)va = op, *(DWORD *)(ULONG_PTR)(va + 1) = (DWORD)(ULONG_PTR)to - (va + 5);
    return 1;
}
static void *InlineHook(DWORD va, int n, void *hook)
{
    static BYTE t[32];
    memcpy(t, (void *)(ULONG_PTR)va, n), t[n] = 0xE9, *(DWORD *)(t + n + 1) = va + n - ((DWORD)(ULONG_PTR)t + n + 5);
    { DWORD was; VirtualProtect(t, sizeof t, PAGE_EXECUTE_READWRITE, &was); }
    PokeBranch(va, 0xE9, hook, n);
    return t;
}
#else
static int SiteOk(const Site *s) { (void)s; return g_siteOk; }
static int PokeBranch(DWORD va, BYTE op, const void *to, int len) { (void)va; (void)op; (void)to; (void)len; ++g_pokes; return 1; }
static DWORD __cdecl SelStock(DWORD c) { return *(volatile DWORD *)0x108D940 = c; }
static void *InlineHook(DWORD va, int n, void *hook) { (void)va; (void)n; (void)hook; ++g_pokes; return (void *)SelStock; }
#endif
typedef int(__cdecl *SprDraw_t)(void *, int);
typedef void(__cdecl *Flush_t)(int, int, int, int, int, int, int, void *, int, int, void *, int, int, int);
static SprDraw_t g_spr40Tramp;
static Flush_t g_flushTramp;
enum { HB_RO_BACK, HB_RO_LINE, HB_RO_FILL, HB_RO_TEXT, HB_RO_ALERT, HB_RO_STAGE = 8 };
static int g_hbRingMap, g_hbRole;
static int HbltLookOfFilter(int f);
static int HstVisionNow(float *fsK) { if (fsK) *fsK = 1.0f; return g_ftOn && g_fxOn && FxSceneGate() ? HbltLookOfFilter((int)g_fx[FX_FILTER]) : HBT_STOCK; }
#include "../src/hudset_fwd.h"
static int g_row[HUDR_N];
static HudHidden g_hid = { 0, 0, 0.70f, 1, 0, 0, 1.0f, 0xFFFFFF, 0x3C8CFF, 1 };
static int HudRowGet(int r) { return g_row[r]; }
static const HudHidden *HudHiddenNow(void) { return &g_hid; }
static unsigned HudCursorRgb(int item) { return item ? g_hid.itemRgb : g_hid.weaponRgb; }  // v3.91 LOOK
#include "../src/hudbelt.inc"

// ---------------------------------------------------------------- the fake device
typedef struct { DWORD ps, vs; float c[8][4]; DWORD rs[200], tss[8][32]; void *tex[4]; } DevState;
static struct { void **vt; DevState s; } g_dev;
static void *g_vt[100], *g_texVt[20];
static struct { void **vt; DWORD px[8][128 * 128]; int locks; } g_tex;
static int g_calls, g_draws, g_failPs, g_faultAt, g_creates;
static DevState g_atDraw;                      // the states during the draw
static DWORD g_drawCol, g_drawTex;             // the colour and texture the draw saw
static HRESULT STDMETHODCALLTYPE D_SetPS(void *d, DWORD h) { (void)d; ++g_calls; if (g_faultAt == 1) { g_faultAt = 0; RaiseException(0xC0000005, 0, 0, NULL); } g_dev.s.ps = h; return 0; }
static HRESULT STDMETHODCALLTYPE D_GetPS(void *d, DWORD *h) { (void)d; ++g_calls; *h = g_dev.s.ps; return 0; }
static HRESULT STDMETHODCALLTYPE D_CreatePS(void *d, const DWORD *code, DWORD *h)
{
    int i;
    (void)d; ++g_calls;
    if (g_failPs) return E_FAIL;
    ++g_creates;
    for (i = 0; i < HBLV_N; ++i) if (code == (const DWORD *)kHbltPs[i]) *h = 0x100 + i;
    return 0;
}
static HRESULT STDMETHODCALLTYPE D_SetPSC(void *d, DWORD r, void *p, DWORD n) { (void)d; ++g_calls; memcpy(g_dev.s.c[r], p, n * 16); return 0; }
static HRESULT STDMETHODCALLTYPE D_GetPSC(void *d, DWORD r, void *p, DWORD n) { (void)d; ++g_calls; memcpy(p, g_dev.s.c[r], n * 16); return 0; }
static HRESULT STDMETHODCALLTYPE D_CreateTex(void *d, UINT w, UINT h, UINT lv, DWORD u, DWORD f, DWORD pool, void **out)
{ (void)d; (void)u; ++g_calls; OK(w == 128 && h == 128 && lv == 0 && f == 21 && pool == 1, "hand texture"); *out = &g_tex; return 0; }
static HRESULT STDMETHODCALLTYPE T_Lock(void *t, UINT lv, void *lr, const void *rc, DWORD f)
{ (void)t; (void)rc; (void)f; ++g_tex.locks; ((int *)lr)[0] = (128 >> lv) * 4; ((void **)lr)[1] = g_tex.px[lv]; return 0; }
static HRESULT STDMETHODCALLTYPE T_Unlock(void *t, UINT lv) { (void)t; (void)lv; return 0; }
static HRESULT STDMETHODCALLTYPE D_Other(void *d) { (void)d; OK(0, "an unexpected device method"); return 0; }
static void DevReset(void)
{
    int i, k;
    for (i = 0; i < 100; ++i) g_vt[i] = (void *)D_Other;
    g_vt[SPV_SETPS] = (void *)D_SetPS, g_vt[SPV_GETPS] = (void *)D_GetPS, g_vt[FXV_CREATEPS] = (void *)D_CreatePS;
    g_vt[FXV_SETPSC] = (void *)D_SetPSC, g_vt[FXV_GETPSC] = (void *)D_GetPSC, g_vt[SPV_CREATETEX] = (void *)D_CreateTex;
    g_texVt[16] = (void *)T_Lock, g_texVt[17] = (void *)T_Unlock;
    g_dev.vt = g_vt, g_tex.vt = g_texVt;
    for (i = 0; i < 8; ++i) for (k = 0; k < 4; ++k) g_dev.s.c[i][k] = (float)(i * 4 + k) * 0.01f + 0.005f;
    for (i = 0; i < 200; ++i) g_dev.s.rs[i] = 1000 + i;
    for (i = 0; i < 8; ++i) for (k = 0; k < 32; ++k) g_dev.s.tss[i][k] = 2000 + 32 * i + k;
    g_dev.s.ps = 0, g_dev.s.vs = 0x144;
    DEV = (void **)&g_dev;
}
static int g_gameFault;
static int __cdecl FakeSprite(void *o, int type)   // 0x565840: never sets a pixel shader
{
    (void)type;
    g_atDraw = g_dev.s, g_drawCol = *(DWORD *)((BYTE *)o + 0x50), g_drawTex = *(DWORD *)((BYTE *)o + 0x18), ++g_draws;
    if (g_gameFault) RaiseException(0xC0000005, 0, 0, NULL);
    return 7;
}
static int __cdecl FakeRenderPs(int kind) { *(volatile int *)0x5D5640 = kind; if (kind == 8) g_dev.s.ps = 0; return 0x1234; }   // 0x404B80
static void __cdecl FakeFlush(int a0, int a1, int a2, int a3, int a4, int a5, int a6, void *tex, int a8, int a9, void *tex2, int a11, int a12, int mode)
{
    (void)a1; (void)a2; (void)a3; (void)a4; (void)a5; (void)a6; (void)a8; (void)a9; (void)tex2; (void)a11; (void)a12;
    OK(a0 == 0x44 && mode == 1, "the flush's arguments pass");
    OK((g_hbltIn ? hkHbltPs(8) : FakeRenderPs(8)) == 0x1234, "the hook keeps the call's answer");
    g_atDraw = g_dev.s, g_drawCol = ((const DWORD *)BATCH_VERTS(0))[4], g_drawTex = (DWORD)(ULONG_PTR)tex, ++g_draws;
    if (g_gameFault) RaiseException(0xC0000005, 0, 0, NULL);
}
static BYTE g_spr[0x78];
static void Sprite(void *tex, int tcc, DWORD col)
{
    int i;
    memset(g_spr, 0, sizeof g_spr);
    *(void **)(g_spr + 0x18) = tex, g_spr[0x1C] = (BYTE)tcc, *(DWORD *)(g_spr + 0x20) = 0x5555;
    ((int *)(g_spr + 0x40))[0] = 208, ((int *)(g_spr + 0x40))[2] = 248, ((int *)(g_spr + 0x40))[3] = 48;
    for (i = 0; i < 4; ++i) ((DWORD *)(g_spr + 0x50))[i] = col;
}
static void Batch(DWORD col)
{
    int i;
    BATCH_USED(0) = 1, BATCH_COUNT(0) = 6, BATCH_USED(1) = 0;
    for (i = 0; i < 6; ++i) ((DWORD *)BATCH_VERTS(0))[i * 7 + 4] = col;
}
static void DoFlush(DWORD site, void *tex, void *tex2)     // Flush's two lines
{
    const MwFlushArgs fa = { 0x44, 0, 0x15E, 0, 0x21000, 0, 0, tex, 0, 0, tex2, 0, 1, 1 };
    if (HbltFlushArm(site, tex, tex2)) HbltFlushDraw(&fa);
    else g_flushTramp(fa.a0, fa.a1, fa.a2, fa.a3, fa.a4, fa.a5, fa.a6, fa.tex, fa.a8, fa.a9, fa.tex2, fa.a11, fa.a12, fa.mode);
}
static void Scene(int phase, int kind, DWORD cb, int movie, int loading, int msg)
{
    *(int *)0xFD5C20 = phase, *(int *)0x107BF54 = kind, *(DWORD *)0x107BF5C = cb, *(BYTE *)0x12A1DA6 = (BYTE)movie;
    *(DWORD *)0xFC7040 = (DWORD)loading, *(int *)0x108CE70 = msg;
}

// ---------------------------------------------------------------- a ps.1.1 interpreter (only what the three programs use)
static int g_arith, g_maxConst;
static void PsRun(const unsigned *t, const float tex[4], const float v0[4], const float c[16], float out[4])
{
    float r[2][4] = { 0 }, t0[4] = { 0 };
    int i;
    g_arith = 0, g_maxConst = 0;
    OK(*t++ == 0xFFFF0101u, "ps.1.1");
    while (*t != 0x0000FFFFu) {
        const unsigned op = *t & 0xFFFF, dst = t[1], mask = dst >> 16 & 15, shift = dst >> 24 & 15, sat = dst >> 20 & 15;
        const int nsrc = op == 0x42 ? 0 : op == 1 ? 1 : op == 4 ? 3 : 2;
        float s[3][4], res[4];
        int k, nc = 0;
        if (op == 0x42) { memcpy(t0, tex, sizeof t0); t += 2; continue; }
        ++g_arith;
        for (k = 0; k < nsrc; ++k) {
            const unsigned a = t[2 + k], file = a >> 28 & 7, n = a & 0x7FF, sw = a >> 16 & 0xFF, mod = a >> 24 & 15;
            const float *p = file == 0 ? r[n] : file == 1 ? v0 : file == 2 ? c + 4 * n : t0;
            if (file == 2) ++nc;
            for (i = 0; i < 4; ++i) { s[k][i] = p[sw >> (2 * i) & 3]; if (mod == 2) s[k][i] -= 0.5f; }
        }
        if (nc > g_maxConst) g_maxConst = nc;
        for (i = 0; i < 4; ++i)
            res[i] = op == 1 ? s[0][i] : op == 4 ? s[0][i] * s[1][i] + s[2][i] : op == 5 ? s[0][i] * s[1][i]
                   : s[0][0] * s[1][0] + s[0][1] * s[1][1] + s[0][2] * s[1][2];
        OK(op == 1 || op == 4 || op == 5 || op == 8, "an unknown instruction %u", op);
        for (i = 0; i < 4; ++i)
            if (mask >> i & 1) {
                float x = res[i] * (shift == 1 ? 2.0f : 1.0f);
                if (sat) x = HbltSat(x);
                r[dst & 0x7FF][i] = x < -1.0f ? -1.0f : x > 1.0f ? 1.0f : x;
            }
        t += 2 + nsrc;
    }
    for (i = 0; i < 4; ++i) out[i] = HbltSat(r[0][i]);
}

// ---------------------------------------------------------------- the exe
static BYTE *g_exe;
static DWORD g_exeLen;
static const BYTE *ExeAt(DWORD va)
{
    const IMAGE_NT_HEADERS32 *nt = (const IMAGE_NT_HEADERS32 *)(g_exe + ((IMAGE_DOS_HEADER *)g_exe)->e_lfanew);
    const IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    int i;
    for (i = 0; i < nt->FileHeader.NumberOfSections; ++i)
        if (va - 0x400000 >= s[i].VirtualAddress && va - 0x400000 < s[i].VirtualAddress + s[i].SizeOfRawData)
            return g_exe + s[i].PointerToRawData + (va - 0x400000 - s[i].VirtualAddress);
    return NULL;
}
static int Calls(DWORD target, DWORD *ret, int max)
{
    const BYTE *t = ExeAt(0x401000);
    DWORD i;
    int n = 0;
    for (i = 0; i < 0x1B0000; ++i)
        if (t[i] == 0xE8 && 0x401000 + i + 5 + *(const DWORD *)(t + i + 1) == target && n < max) ret[n++] = 0x401000 + i + 5;
    return n;
}
static void ExeChecks(void)
{
    static const struct { DWORD va; int n; BYTE b[12]; } kB[] = {
        { 0x56439B, 7, { 0x6A, 0x08, 0xE8, 0xDE, 0x07, 0xEA, 0xFF } }, { 0x50D110, 10, { 0x8B, 0x44, 0x24, 0x04, 0xA3, 0x40, 0xD9, 0x08, 0x01, 0xC3 } },
        { 0x565840, 7, { 0x8B, 0x44, 0x24, 0x08, 0x83, 0xF8, 0x03 } }, { 0x564210, 5, { 0xA1, 0xD4, 0x6D, 0x2F, 0x01 } },
        { 0x404B80, 7, { 0x8B, 0x44, 0x24, 0x04, 0x83, 0xF8, 0x08 } }, { 0x42AE20, 7, { 0x8B, 0x44, 0x24, 0x04, 0x0F, 0xB7, 0x08 } },
        { 0x42AAC7, 4, { 0x53, 0x8B, 0x58, 0x0C } }, { 0x42AAD3, 5, { 0x03, 0xD8, 0x8B, 0x43, 0x1C } } };
    static const DWORD kNever[] = { 0x4053CB, 0x412E5D, 0x431DEB, 0x431FFF, 0x50C762, 0x50C979, 0x50CA14, 0x50CB6F, 0x50CDC3, 0x51D6D7, 0x521904,
                                    0x5292D2, 0x529707, 0x52A669, 0x55372E, 0x56622D, 0x56FB71, 0x570584 };   // menus, loading, movie, title, fade, saves
    static DWORD ret[400];
    FILE *f = fopen("sh4.exe", "rb");
    int i, n, hit;
    if (!f) { printf("  (sh4.exe is not here: byte checks skipped)\n"); return; }
    fseek(f, 0, SEEK_END), g_exeLen = ftell(f), fseek(f, 0, SEEK_SET);
    g_exe = malloc(g_exeLen);
    OK(fread(g_exe, 1, g_exeLen, f) == g_exeLen, "read");
    fclose(f);
    for (i = 0; i < (int)(sizeof kB / sizeof kB[0]); ++i) OK(!memcmp(ExeAt(kB[i].va), kB[i].b, kB[i].n), "bytes at %08lX", kB[i].va);
    n = Calls(0x564210, ret, 400);
    for (i = hit = 0; i < n; ++i) hit += HbltFlushSite(ret[i]) != NULL;
    printf("  exe: %d flush calls, %d of them in the whitelist\n", n, hit);
    OK(n == 98 && hit == HBLT_NFLUSH, "flush callers %d hit %d", n, hit);
    n = Calls(0x565840, ret, 400);
    for (i = hit = 0; i < n; ++i) hit += HbltSpriteSite(ret[i]) != NULL;
    printf("  exe: %d sprite calls, %d of them in the whitelist\n", n, hit);
    OK(hit == HBLT_NSPRITE, "sprite callers %d hit %d", n, hit);
    for (i = 0; i < (int)(sizeof kNever / sizeof kNever[0]); ++i) OK(!HbltFlushSite(kNever[i]) && !HbltSpriteSite(kNever[i]), "never %08lX", kNever[i]);
    OK(!HbltSpriteSite(0x4F49BF) && !HbltSpriteSite(0x4F49D7), "cinema bars");
    n = Calls(0x50D110, ret, 400);
    OK(n == 7, "the colour setter has 7 calls (+ 1 jmp): %d", n);
    n = Calls(0x404B80, ret, 400);
    for (i = hit = 0; i < n; ++i) hit += ret[i] == 0x5643A2;
    OK(hit == 1, "0x56439D calls 0x404B80");
}
static char *Slurp(const char *name)
{
    FILE *f = fopen(name, "rb");
    long n;
    char *b;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
    b = calloc(n + 1, 1);
    fread(b, 1, n, f), fclose(f);
    return b;
}
static void Cases(const char *src, const char *from, char out[8][160], int *n)   // the "case FXF_..: return ...;" lines after `from`
{
    const char *p = src ? strstr(src, from) : NULL, *e;
    *n = 0;
    if (!p) return;
    e = strstr(p, "default:");
    while ((p = strstr(p, "case FXF_")) != NULL && p < e && *n < 8) {
        const char *q = strchr(p, ';');
        if (strncmp(p, "case FXF_RUST", 13)) sprintf_s(out[(*n)++], 160, "%.*s", (int)(q - p), p);
        p = q;
    }
}

// ---------------------------------------------------------------- the tests
static const int kVis[6] = { HBT_THERMAL, HBT_SPIRIT, HBT_NV, HBT_MONO, HBT_IR, HBT_SKETCH };
static void LookOf(HstLook *l, int v) { static const HstPick p = { HSS_GLASS, 0, 0, 0, 1.0f, 1.0f }; HstLookMake(l, &p, v, 1.0f); }
static void ShaderTests(void)
{
    static const unsigned kTex[5] = { 0x000000, 0x404040, 0xC83018, 0x2050F0, 0xFFFFFF };
    HstLook l;
    HbltRamp r;
    float c[16], worst = 0;
    int v, k, var, a, b, i;
    for (v = 0; v < 6; ++v)
        for (k = 0; k < HBLR_N; ++k) {
            LookOf(&l, kVis[v]);
            HbltRampMake(&r, &l, k, 0x336699);
            HbltConsts(c, &r);
            for (i = 0; i < 16; ++i) OK(c[i] >= -1.0f && c[i] <= 1.0f, "constant range");
            for (var = 0; var < HBLV_N; ++var)
                for (a = 0; a < 5; ++a)
                    for (b = 0; b < 5; ++b) {
                        float t[4], d[4], o[4], L = 0;
                        unsigned want;
                        for (i = 0; i < 3; ++i) t[i] = (float)(kTex[a] >> (16 - 8 * i) & 0xFF) / 255.0f, d[i] = (float)(kTex[b] >> (16 - 8 * i) & 0xFF) / 255.0f;
                        t[3] = 0.6f, d[3] = 0.5f;
                        PsRun(kHbltPs[var], t, d, c, o);
                        for (i = 0; i < 3; ++i) L += r.w[i] * (var == HBLV_PLAIN ? d[i] : t[i] * d[i]);
                        want = HbltRampAt(&r, L);
                        for (i = 0; i < 3; ++i) { const float e = fabsf(o[i] - (float)(want >> (16 - 8 * i) & 0xFF) / 255.0f); if (e > worst) worst = e; }
                        OK(fabsf(o[3] - (var == HBLV_TEX ? 0.3f : 0.5f)) < 1e-5f, "alpha: variant %d", var);
                        OK(g_arith <= 8 && g_maxConst <= 1, "limits: %d arithmetic, %d constants", g_arith, g_maxConst);
                    }
        }
    OK(worst < 1.2f / 255.0f, "shader and ramp differ by %.4f", worst);
    // the open question: MODULATE, not MODULATE2X. A neutral ramp gives the stock picture of a grey texture x grey colour
    memset(&r, 0, sizeof r);
    r.lo = 0x000000, r.mid = 0x808080, r.hi = 0xFFFFFF, r.w[0] = 0.36f, r.w[1] = 0.44f, r.w[2] = 0.20f;
    HbltConsts(c, &r);
    for (a = 0, worst = 0; a <= 16; ++a)
        for (b = 0; b <= 16; ++b) {
            const float t[4] = { a / 16.0f, a / 16.0f, a / 16.0f, 1 }, d[4] = { b / 16.0f, b / 16.0f, b / 16.0f, 1 };
            float o[4], e;
            PsRun(kHbltPsTex, t, d, c, o);
            e = fabsf(o[0] - t[0] * d[0]);
            if (e > worst) worst = e;
            if (a == 8 && b == 8) OK(fabsf(o[0] - 0.25f) < 0.01f, "0.5 x 0.5 is 0.25 (MODULATE), not 0.5 (MODULATE2X): %.3f", o[0]);
        }
    OK(worst < 1.1f / 255.0f, "neutral ramp: off by %.4f", worst);
    printf("  shaders: 3 programs = the ramp; neutral ramp = the stock MODULATE picture (worst %.2f / 255)\n", worst * 255.0f);
}
static void GateTests(void)
{
    // what is on screen, the game's words, which draw, coloured under a vision?
    static const struct { const char *name; int spr; DWORD site; int hud, game, ended, phase, kind; DWORD cb; int movie, loading, msg, baked, want; } k[] = {
        { "belt icon in play", 1, 0x5148F4, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { "belt count in play", 1, 0x51401D, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1 },
        { "cursor arms", 1, 0x50D77D, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { "cursor trail", 0, 0x50D5C4, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1 },
        { "the gauge's pie", 0, 0x50EBC0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { "an icon outside the HUD call", 1, 0x5148F4, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { "subtitle in play", 0, 0x559D8C, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1 }, { "subtitle in a cut-scene", 0, 0x559D8C, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 1 },
        { "subtitle in a movie", 0, 0x559D8C, 0, 1, 0, 1, 0, 0, 1, 0, 0, 0, 0 }, { "prompt over the frozen picture", 0, 0x559D8C, 0, 1, 0, 2, 1, 0x50A5A0, 0, 0, 2, 1, 1 },
        { "the answer's box", 1, 0x558DF1, 0, 1, 0, 2, 1, 0x50A5A0, 0, 0, 2, 1, 1 }, { "Discard Broken's box", 0, 0x559D8C, 0, 1, 0, 2, 1, 0x10001234, 0, 0, 0, 1, 1 },
        { "message text on a memo picture", 0, 0x559D8C, 0, 1, 0, 2, 1, 0x50A5A0, 0, 0, 5, 1, 0 }, { "the pause menu's text", 0, 0x559D8C, 0, 1, 0, 2, 2, 0x4F9110, 0, 0, 0, 1, 0 },
        { "the map's text", 0, 0x559D8C, 0, 1, 0, 2, 1, 0x51E000, 0, 0, 0, 1, 0 }, { "the item ring's box", 0, 0x50CB6F, 0, 1, 0, 2, 1, 0x50A5A0, 0, 0, 0, 1, 0 },
        { "text while loading", 0, 0x559D8C, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0 }, { "the loading picture", 0, 0x431DEB, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0 },
        { "the movie's frame", 0, 0x412E5D, 0, 1, 0, 1, 0, 0, 1, 0, 0, 0, 0 }, { "a fade", 0, 0x56622D, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { "a cinema bar", 1, 0x4F49BF, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0 }, { "the title's text", 0, 0x559D8C, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { "Game Over's text", 0, 0x559D8C, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0 } };
    int i, on, f;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i)
        for (on = 0; on < 2; ++on)
            for (f = FXF_THERMAL; f <= (on ? FXF_REDREM : FXF_THERMAL); ++f) {
                DevState before;
                int calls;
                DevReset();
                g_dev.s.ps = 0;
                Scene(k[i].phase, k[i].kind, k[i].cb, k[i].movie, k[i].loading, k[i].msg);
                *(int *)0x12E3E2C = k[i].baked ? 2 : 0, g_fxCopyLook = k[i].baked && on ? f : -1;
                g_hwIn = k[i].hud, g_gameplay = k[i].game, g_ended = k[i].ended, g_fx[FX_FILTER] = on ? f : 0;
                *(DWORD *)0x108D940 = HBLT_STOCK_WEAPON;
                before = g_dev.s, calls = g_calls;
                if (k[i].spr) Sprite((void *)0x700000, 1, 0x80808080), OK(HbltSpriteDraw(g_spr, 2, k[i].site) == 7, "the sprite's answer");
                else Batch(0xFFFFFFFF), DoFlush(k[i].site, (void *)0x700000, NULL);
                OK((g_atDraw.ps != 0) == (on && f != FXF_REDREM && k[i].want), "%s (filter %d): shader %lX", k[i].name, on ? f : 0, g_atDraw.ps);
                // (v3.90 HUD, the user, 2026-12-25: Red Remains is no special filter: the belt and texts keep the game's colours)
                OK(!memcmp(&before, &g_dev.s, sizeof before), "%s: the states after are the states before", k[i].name);
                if (!on || f == FXF_REDREM || !k[i].want) OK(g_calls == calls, "%s: %d device calls of ours", k[i].name, g_calls - calls);
            }
    // v3.91 LOOK: both cursors in one colour: a vision still tells a weapon from an item; and a colour that is no cursor's stays off
    {
        const HudHidden keep = g_hid;
        const HbltSite *s = NULL;
        int c, seen = 0;
        for (i = 0; i < (int)(sizeof kHbltSprite / sizeof kHbltSprite[0]); ++i) if (kHbltSprite[i].ramp == HBLR_CURSOR) s = &kHbltSprite[i];
        for (i = 0; s && i < (int)(sizeof k / sizeof k[0]); ++i) for (f = FXF_THERMAL; f <= FXF_NVMONO; ++f) for (c = 0; c < 3; ++c) {
            unsigned w, t, o;
            const HbltRamp *r;
            if (!k[i].want || k[i].baked) continue;
            Scene(k[i].phase, k[i].kind, k[i].cb, k[i].movie, k[i].loading, k[i].msg), *(int *)0x12E3E2C = 0, g_fxCopyLook = -1;
            g_hwIn = k[i].hud, g_gameplay = k[i].game, g_ended = k[i].ended, g_fx[FX_FILTER] = f, g_row[HUDR_BELT] = 1;
            g_hid.weaponRgb = c == 2 ? 0x112233 : 0xDC2D37, g_hid.itemRgb = c == 0 ? 0x3C8CFF : g_hid.weaponRgb;
            hkHbltSel(HBLT_STOCK_WEAPON); if ((r = HbltRampNow(s)) == NULL) continue; w = r->mid;
            hkHbltSel(HBLT_STOCK_ITEM), r = HbltRampNow(s), t = r ? r->mid : 0, hkHbltSel(0x80505050), r = HbltRampNow(s), o = r ? r->mid : 0;
            OK(w == HbltSelRgb(&g_hbltC.l, HBLS_WEAPON) && t == HbltSelRgb(&g_hbltC.l, HBLS_ITEM) && o == HbltSelRgb(&g_hbltC.l, HBLS_OFF) && w != t, "filter %d, cursors %d: weapon %06X, item %06X, off %06X", f, c, w, t, o), ++seen;
        }
        OK(seen >= 12, "%d cursor looks seen", seen);
        g_hid = keep, g_row[HUDR_BELT] = 0;
    }
    // v3.87 M2B: the floating menu is up (phase 2, its own callback): in the living picture a standing subtitle keeps the vision's colours; over
    // the photo too (v3.88 P: the menu's subtitle sample stands there; before, the game's own colours); the menu never opens the HUD's gate
    for (i = 0; i < 3; ++i) for (f = FXF_THERMAL; f <= FXF_NVMONO; ++f) {
        DevReset(), g_dev.s.ps = 0;
        Scene(2, 1, 0x10005678, 0, 0, 0), *(int *)0x12E3E2C = i == 1 ? 2 : 0, g_mfLive = i != 1, g_hwIn = i == 2, g_gameplay = 1, g_ended = 0, g_fxCopyLook = -1, g_fx[FX_FILTER] = f;
        Batch(0xFFFFFFFF), DoFlush(0x559D8C, (void *)0x700000, NULL);
        OK(g_atDraw.ps != 0, "a subtitle under the floating menu, case %d, filter %d: shader %lX", i, f, g_atDraw.ps);
    }
    // v3.88 P: over the photo only our own menu's overlay opens that gate, no other one, and no HUD
    for (f = FXF_THERMAL; f <= FXF_NVMONO; ++f) {
        DevReset(), g_dev.s.ps = 0, g_mfLive = 0, g_hwIn = 0, g_fx[FX_FILTER] = f;
        Scene(2, 1, 0x10005679, 0, 0, 0), *(int *)0x12E3E2C = 2, Batch(0xFFFFFFFF), DoFlush(0x559D8C, (void *)0x700000, NULL);
        OK(!g_atDraw.ps, "another overlay's text, filter %d", f);
        Scene(2, 2, 0x10005678, 0, 0, 0), *(int *)0x12E3E2C = 2, Batch(0xFFFFFFFF), DoFlush(0x559D8C, (void *)0x700000, NULL);
        OK(!g_atDraw.ps, "not in that sub-mode, filter %d", f);
    }
    g_mfLive = 0, g_hwIn = 0;
    // a filter without a look (Rust, Vivid), the looks off, a failed filter: stock, no call
    Scene(0, 0, 0, 0, 0, 0), g_hwIn = 1, g_gameplay = 1, g_ended = 0, *(int *)0x12E3E2C = 0, g_fxCopyLook = -1;
    for (i = 0; i < 4; ++i) {
        const int calls = g_calls;
        g_fx[FX_FILTER] = i == 0 ? FXF_RUST : i == 1 ? FXF_VIVID : FXF_THERMAL, g_ftOn = i != 2, g_fxPsFailed[3] = i == 3;
        Sprite((void *)0x700000, 1, 0x80808080), HbltSpriteDraw(g_spr, 2, 0x5148F4);
        OK(g_calls == calls && !g_atDraw.ps, "no look, case %d", i);
    }
    g_ftOn = 1, g_fxPsFailed[3] = 0;
    g_cutOff = 1, Scene(1, 0, 0, 0, 0, 0), g_fx[FX_FILTER] = FXF_NV, Batch(0xFFFFFFFF), DoFlush(0x559D8C, (void *)0x700000, NULL);
    OK(!g_atDraw.ps, "Cut-scenes Off: a clean cut-scene has clean subtitles"), g_cutOff = 0;
    printf("  gates: %d situations, each without and with every vision\n", (int)(sizeof k / sizeof k[0]));
}
static void DeviceTests(void)
{
    static const struct { const char *name; int spr; DWORD site; int tex, tcc; } k[5] = { { "textured sprite", 1, 0x5148F4, 1, 1 }, { "sprite, vertex alpha", 1, 0x5148F4, 1, 0 },
        { "plain sprite", 1, 0x558DF1, 0, 1 }, { "textured batch", 0, 0x559D8C, 1, 1 }, { "plain batch", 0, 0x50D5C4, 0, 1 } };
    int i, m;
    Scene(0, 0, 0, 0, 0, 0), g_hwIn = 1, g_fx[FX_FILTER] = FXF_NV, *(int *)0x699FE4 = 1;
    for (m = 0; m < 5; ++m)                     // 0 plain run, 1 the game's draw faults, 2 a device that makes no shader, 3 the same with a fault, 4 our own fault
        for (i = 0; i < 5; ++i) {
            DevState before;
            BYTE spr[0x78];
            static BYTE verts[6 * 28];
            const DWORD col = k[i].spr ? 0x60402010 : 0x80FFFFFF;
            int threw = 0, logs, var = k[i].tex ? (k[i].tcc ? HBLV_TEX : HBLV_TEXV) : HBLV_PLAIN;
            DevReset();
            if (m >= 2) g_hbltDev = NULL;      // a new device
            g_failPs = m == 2 || m == 3, g_gameFault = m == 1 || m == 3, g_hbltOff = 0;
            g_dev.s.ps = k[i].spr ? 0x77 : 0;   // (whatever stood before a sprite comes back; a batch runs with none)
            if (g_failPs) HbltShader(&g_dev, 0);
            before = g_dev.s, logs = g_logs;
            Sprite(k[i].tex ? (void *)0x700000 : NULL, k[i].tcc, col), memcpy(spr, g_spr, sizeof spr);
            Batch(col), memcpy(verts, BATCH_VERTS(0), sizeof verts);
            if (m == 4) g_faultAt = 1;
            __try {
                if (k[i].spr) HbltSpriteDraw(g_spr, 2, k[i].site);
                else DoFlush(k[i].site, k[i].tex ? (void *)0x700000 : NULL, NULL);
            } __except (EXCEPTION_EXECUTE_HANDLER) { threw = 1; }
            OK(threw == g_gameFault, "%s, mode %d: the game's fault passes, ours does not", k[i].name, m);
            OK(!memcmp(&before, &g_dev.s, sizeof before), "%s, mode %d: states", k[i].name, m);
            OK(!memcmp(spr, g_spr, sizeof spr) && !memcmp(verts, BATCH_VERTS(0), sizeof verts), "%s, mode %d: the game's data", k[i].name, m);
            if (m < 2) OK(g_atDraw.ps == 0x100u + var && g_drawCol == col, "%s: shader %lX", k[i].name, g_atDraw.ps);
            else if (m < 4) OK(g_atDraw.ps == before.ps && g_drawCol != col && (g_drawCol & 0xFF000000) == (col & 0xFF000000), "%s: vertex colour %08lX", k[i].name, g_drawCol);
            else OK(g_atDraw.ps == before.ps && g_drawCol == col && g_hbltOff == 1 && g_logs == logs + 1, "%s: our fault = the stock draw, off, one line", k[i].name);
            if (m == 4) { const int c0 = g_calls; HbltSpriteDraw(g_spr, 2, 0x5148F4); OK(g_calls == c0 && !strstr(g_lastLog, "%"), "off for the session"); }
            g_hbltF.on = 0;
        }
    g_failPs = g_gameFault = g_faultAt = g_hbltOff = 0, g_hbltDev = NULL, g_hbltQPs = 0;
    {   // one log line for a device without shaders, however many draws; handles are made once a device
        int logs = g_logs, c;
        DevReset(), g_failPs = 1;
        for (i = 0; i < 50; ++i) Sprite((void *)0x700000, 1, 0x80808080), HbltSpriteDraw(g_spr, 2, 0x5148F4);
        OK(g_logs == logs + 1, "one line: %d", g_logs - logs);
        g_failPs = 0, g_hbltDev = NULL, c = g_creates;
        for (i = 0; i < 50; ++i) Sprite((void *)0x700000, 1, 0x80808080), HbltSpriteDraw(g_spr, 2, 0x5148F4), Batch(~0u), DoFlush(0x559D8C, (void *)0x700000, NULL);
        OK(g_creates == c + 1, "one shader, kept");
    }
    printf("  device: 5 kinds of draw x 5 ways (plain, the game faults, no shaders, both, our fault): states and data as before\n");
}
static void BeltTests(void)
{
    HstLook l;
    int v;
    OK(HbltSelMap(HBLT_STOCK_WEAPON, 0, 0xFFFFFF, 0x3C8CFF) == HBLT_STOCK_WEAPON, "Stock passes");
    OK(HbltSelMap(HBLT_STOCK_WEAPON, 1, 0xFFFFFF, 0x3C8CFF) == 0x80808080, "weapon by type");
    OK(HbltSelMap(HBLT_STOCK_ITEM, 1, 0xFFFFFF, 0x3C8CFF) == 0x8080461E, "item by type = Playable Eileen's value: %08X", HbltSelMap(HBLT_STOCK_ITEM, 1, 0xFFFFFF, 0x3C8CFF));
    OK(HbltSelMap(0x80505050, 1, 0xFFFFFF, 0x3C8CFF) == 0x80505050 && HbltSelMap(0x80FF0000, 1, 0xFFFFFF, 0x3C8CFF) == 0x80FF0000, "every other colour passes");
    g_row[HUDR_BELT] = 1, hkHbltSel(HBLT_STOCK_ITEM);
    OK(*(DWORD *)0x108D940 == 0x8080461E, "the hook writes it");
    g_row[HUDR_BELT] = 0, hkHbltSel(HBLT_STOCK_ITEM);
    OK(*(DWORD *)0x108D940 == HBLT_STOCK_ITEM, "Belt Stock");
    OK(HbltSelKind(HBLT_STOCK_WEAPON, 0xFFFFFF, 0x3C8CFF) == HBLS_WEAPON && HbltSelKind(0x80808080, 0x112233, 0x3C8CFF) == HBLS_WEAPON &&
       HbltSelKind(0x8080461E, 0xFFFFFF, 0x102030) == HBLS_ITEM && HbltSelKind(HBLT_STOCK_ITEM, 0, 0) == HBLS_ITEM && HbltSelKind(0x80505050, 0xFFFFFF, 0x3C8CFF) == HBLS_OFF, "kinds");
    for (v = 0; v < 6; ++v) {
        HbltRamp t, b, p;
        unsigned w, i, o;
        float cT, cB, cS;
        int s;
        LookOf(&l, kVis[v]);
        w = HbltSelRgb(&l, HBLS_WEAPON), i = HbltSelRgb(&l, HBLS_ITEM), o = HbltSelRgb(&l, HBLS_OFF);
        HbltRampMake(&t, &l, HBLR_TEXT, 0), HbltRampMake(&b, &l, HBLR_BOX, 0), HbltRampMake(&p, &l, HBLR_PICTURE, 0);
        cT = HstContrast(t.hi, t.lo), cB = HstContrast(t.hi, HbltRampAt(&b, HbltLum(&b, 0x0000FF))), cS = HstContrast(w, i);
        printf("  %-12s weapon %06X item %06X greyed %06X (contrast %.2f); text on its shadow %.1f, on the answer box %.1f\n", kHbtName[kVis[v]], w, i, o, cS, cT, cB);
        OK(cT >= 7.0f, "text contrast"), OK(cB >= 4.0f, "answer box contrast %.2f", cB), OK(cS >= 1.4f, "weapon and item differ: %.2f", cS);
        for (s = 0; s < 3; ++s) {
            const unsigned a = HbltRingRgb(&l, 0xFF5060, HBLT_STAGE + s, 0), n = HbltRingRgb(&l, 0xFF5060, HBLT_STAGE + s + 1, 0);
            OK(HstContrast(a, n) > 1.12f, "%s: ring stage %d %06X and %d %06X look alike", kHbtName[kVis[v]], s, a, s + 1, n);
        }
        OK(HstContrast(HbltRingRgb(&l, 0xFF5060, HBLT_STAGE, 0), HbltRingRgb(&l, 0x3A2630, HSR_BACK, 0)) > 1.5f, "%s: the first stage on its track", kHbtName[kVis[v]]);
        OK(HbltRingRgb(&l, 0xFF5060, HBLT_STAGE + 3, 1.0f) == HstMap(&l, 0xFF5060, HSR_LINE), "a locked ring is neutral");
    }
    Scene(0, 0, 0, 0, 0, 0), g_gameplay = 1;
    g_fx[FX_FILTER] = 0, g_hbRingMap = 0, HbltRingBegin();
    OK(!g_hbRingMap, "no vision: the rings keep their stock colours");
    g_fx[FX_FILTER] = FXF_GHOST, HbltRingBegin();
    OK(g_hbRingMap && g_hbltRingL.vision == HBT_SPIRIT, "a vision maps the rings"), g_hbRingMap = 0;
}
static void HandTests(void)
{
    LARGE_INTEGER a, b, q;
    DevState before;
    BYTE spr[0x78];
    int i, x, y, on = 0, calls;
    float ms;
    static const DWORD kEye[3] = { 0x4F4D16, 0x4F4EE1, 0x4F4F67 };
    OK(HbltHandWanted(1, -1, 0) && HbltHandWanted(1, 0, 0) && !HbltHandWanted(1, 1, 0) && HbltHandWanted(1, 1, 1) && !HbltHandWanted(0, 0, 0), "who draws it");
    *(int *)0x5D524C = 1920, *(int *)0x5D5250 = 1440;
    DevReset(), g_fx[FX_FILTER] = 0, g_row[HUDR_EYE] = 1, g_peOn = -1;
    QueryPerformanceFrequency(&q), QueryPerformanceCounter(&a);
    for (i = 0; i < 3; ++i) {
        Sprite((void *)0x700000, 1, 0x40808080), memcpy(spr, g_spr, sizeof spr), before = g_dev.s;
        HbltSpriteDraw(g_spr, 2, kEye[i]);
        if (!i) QueryPerformanceCounter(&b);
        OK(g_drawTex == (DWORD)(ULONG_PTR)g_hbltRec && !memcmp(spr, g_spr, sizeof spr), "eye %d: our record for the draw, the game's sprite after it", i);
        OK(!memcmp(&before, &g_dev.s, sizeof before) && !g_atDraw.ps, "no state");
    }
    ms = 1000.0f * (float)(b.QuadPart - a.QuadPart) / (float)q.QuadPart;
    OK(((WORD *)g_hbltRec)[0] == 128 && ((WORD *)g_hbltRec)[2] == 128 && *(void **)((BYTE *)g_hbltRec + g_hbltRec[3] + 0x1C) == &g_tex, "the record as 0x42AE20 / 0x42AAC0 read it");
    OK(g_tex.locks == 8, "8 levels once: %d", g_tex.locks);
    for (y = 0; y < 128; ++y) for (x = 0; x < 128; ++x) { on += g_tex.px[0][y * 128 + x] >> 24 > 128; if (!x || !y || x == 127 || y == 127) OK(!(g_tex.px[0][y * 128 + x] >> 24), "border"); }
    OK(on > 1000 && on < 6000, "the hand covers %d texels", on);
    OK((g_tex.px[7][0] & 0xFFFFFF) == 0xFFFFFF && g_tex.px[7][0] >> 24 > 10, "the last level");
    calls = g_calls, g_row[HUDR_EYE] = 0, HbltSpriteDraw(g_spr, 2, kEye[0]);
    OK(g_drawTex == 0x700000 && g_calls == calls, "Eye = the game's eye, no device call");
    g_row[HUDR_EYE] = 1, g_peOn = 1, g_owns = 1, HbltSpriteDraw(g_spr, 2, kEye[0]);
    OK(g_drawTex == 0x700000, "Playable Eileen On draws her own"), g_peOn = 0, g_owns = 15, HbltSpriteDraw(g_spr, 2, kEye[0]);
    OK(g_drawTex != 0x700000, "Playable Eileen Off: ours"), g_peOn = -1;
    g_gameFault = 1;
    __try { HbltSpriteDraw(g_spr, 2, kEye[0]); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    OK(!memcmp(spr, g_spr, sizeof spr), "a fault leaves the game's sprite whole"), g_gameFault = 0;
    printf("  hand: %d of 16384 texels, made in %.1f ms (once a session and after a change of the window's shape)\n", on, ms);
}
static void InstallTests(void)
{
    int logs = g_logs;
    g_spr40Tramp = NULL, g_flushTramp = NULL, HbltInstall();
    OK(!g_hbltIn && g_logs == logs + 1, "without Menus43: off, one line");
    g_spr40Tramp = FakeSprite, g_flushTramp = FakeFlush, g_siteOk = 0, g_pokes = 0, HbltInstall();
    OK(!g_hbltIn && !g_pokes, "foreign bytes: nothing written");
    g_siteOk = 1, HbltInstall();
    OK(g_hbltIn && g_hbltSelAll && g_pokes == 5, "installed: %d", g_pokes);  // v3.98.0 HUD: + the item box's two mixtures, the bracket's seed
    g_hbltPsOrig = FakeRenderPs;
}
int main(int argc, char **argv)
{
    static const char *const kKind[HBLR_N] = { "picture", "text", "box", "cursor" };
    int v, k;
    if (argc > 1 && !strcmp(argv[1], "ramps")) {
        for (v = 0; v < 6; ++v) for (k = 0; k < 3; ++k) {
            HstLook l; HbltRamp r;
            LookOf(&l, kVis[v]), HbltRampMake(&r, &l, k, 0);
            printf("%d %s %06X %06X %06X %.3f %.3f %.3f %06X %06X\n", kVis[v], kKind[k], r.lo, r.mid, r.hi, r.w[0], r.w[1], r.w[2], HbltSelRgb(&l, HBLS_WEAPON), HbltSelRgb(&l, HBLS_ITEM));
        }
        return 0;
    }
    if (argc > 3 && !strcmp(argv[1], "hand")) {
        FILE *f = fopen(argv[3], "wb");
        for (v = 0; v < 128; ++v) for (k = 0; k < 128; ++k) fputc((int)(HbltHandAlpha(k, v, (float)atof(argv[2])) * 255.0f + 0.5f), f);
        fclose(f);
        return 0;
    }
    if ((DWORD)(ULONG_PTR)g_game > 0x500000 || (DWORD)(ULONG_PTR)g_game + sizeof g_game < 0x1400000) { printf("FAIL: the game's memory is not covered (%p)\n", (void *)g_game); return 1; }
    ExeChecks();
    InstallTests();
    DevReset();
    ShaderTests();
    GateTests();
    DeviceTests();
    BeltTests();
    HandTests();
    {   // the filter -> look table is hudbars.inc's
        static char a[8][160], b[8][160];
        int na, nb, i;
        Cases(Slurp("../src/hudbars.inc"), "static int HbThemeLookNow", a, &na), Cases(Slurp("../src/hudbelt.inc"), "static int HbltLookOfFilter", b, &nb);
        OK(na == 7 && nb == 7, "cases %d %d", na, nb);
        for (i = 0; i < na && i < nb; ++i) OK(!strcmp(a[i], b[i]), "case differs: %s | %s", a[i], b[i]);
    }
    printf("hudbelt_test: %d checks, %d failed\n", g_checks, g_fails);
    return g_fails != 0;
}
