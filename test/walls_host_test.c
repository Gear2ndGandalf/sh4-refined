// v3.89 W, v3.91 WALLS, v3.91.2 GROUP: native test of src\walls.inc (test\build_walls_host_test.cmd): the real file, its two stubs and its device code run against
//   * a stand-in for the map drawer 0x424830 with the real bytes at its entry, at both calls and at the two draws of a part, and the room's part lists;
//   * a software Direct3D 8 device (colour, depth, 8 stencil bits, alpha test, index buffers) that keeps every state.
// So the pictures are compared pixel by pixel: a group is there or gone as a whole, she is seen, what hides nothing stays, every state is back.
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <float.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#pragma bss_seg(".zgame")
__declspec(align(4096)) static BYTE g_arena[0x1400000];
#pragma bss_seg()
#define M(a) (*(volatile DWORD *)(ULONG_PTR)(a))
#define MF(a) ((float *)(ULONG_PTR)(a))
static int bad, n, g_logs, g_anoms;
static char g_last[600], g_all[20000];
static void Say(const char *f, va_list a) { _vsnprintf_s(g_last, sizeof g_last, _TRUNCATE, f, a); if (strlen(g_all) + strlen(g_last) + 2 < sizeof g_all) strcat(g_all, g_last), strcat(g_all, "\n"); }
static void Log(const char *f, ...) { va_list a; ++g_logs; va_start(a, f), Say(f, a), va_end(a); }
static void LogV(const char *f, ...) { va_list a; va_start(a, f), Say(f, a), va_end(a); }
static void LogAnomaly(const char *w, const char *f, ...) { va_list a; (void)w; ++g_anoms; va_start(a, f), Say(f, a), va_end(a); }
static int LogQuota(volatile LONG *q, LONG max) { return InterlockedIncrement(q) <= max; }
static void Chk(int ok, int line, const char *what, const char *f, ...)
{
    va_list a;
    ++n;
    if (ok || ++bad >= 40) return;
    printf("FAIL line %d: %s: ", line, what);
    va_start(a, f), vprintf(f, a), va_end(a), printf("   (last log: %s)\n", g_last);
}
#define T(c, ...) Chk((c) != 0, __LINE__, #c, __VA_ARGS__)

// ---- what the mod gives walls.inc
#define VT(o, i) ((*(void ***)(o))[i])
static void *g_dev;
#define DEV g_dev
enum { VT_RELEASE = 2, VT_GETVP = 41, DOFVT_GETDS = 33 };
typedef ULONG(STDMETHODCALLTYPE *Release_t)(void *);
typedef HRESULT(STDMETHODCALLTYPE *GetSurf_t)(void *, void **);
typedef struct { DWORD x, y, w, h; float minZ, maxZ; } Viewport8;
typedef HRESULT(STDMETHODCALLTYPE *Viewport_t)(void *, Viewport8 *);
typedef struct { DWORD fmt, type, usage, pool; UINT size; DWORD ms; UINT w, h; } FxSurfDesc8;
typedef HRESULT(STDMETHODCALLTYPE *FxGetDesc_t)(void *, FxSurfDesc8 *);
typedef HRESULT(STDMETHODCALLTYPE *WartClipPlane_t)(void *, DWORD, float *);
typedef HRESULT(STDMETHODCALLTYPE *SpCreateTex_t)(void *, UINT, UINT, UINT, DWORD, DWORD, DWORD, void **);
typedef HRESULT(STDMETHODCALLTYPE *SpLock_t)(void *, UINT, void *, const RECT *, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpUnlock_t)(void *, UINT);
typedef HRESULT(STDMETHODCALLTYPE *SpSetRS_t)(void *, DWORD, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpGetRS_t)(void *, DWORD, DWORD *);
typedef HRESULT(STDMETHODCALLTYPE *SpGetTex_t)(void *, DWORD, void **);
typedef HRESULT(STDMETHODCALLTYPE *SpSetTex_t)(void *, DWORD, void *);
typedef HRESULT(STDMETHODCALLTYPE *SpSetTSS_t)(void *, DWORD, DWORD, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpGetTSS_t)(void *, DWORD, DWORD, DWORD *);
typedef HRESULT(STDMETHODCALLTYPE *SpDrawUP_t)(void *, DWORD, UINT, const void *, UINT);
typedef HRESULT(STDMETHODCALLTYPE *SpSetDW_t)(void *, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpGetDW_t)(void *, DWORD *);
typedef HRESULT(STDMETHODCALLTYPE *SpGetStream_t)(void *, UINT, void **, UINT *);
typedef HRESULT(STDMETHODCALLTYPE *SpSetStream_t)(void *, UINT, void *, UINT);
enum { SPV_CREATETEX = 20, SPV_SETRS = 50, SPV_GETRS = 51, SPV_GETTEX = 60, SPV_SETTEX = 61, SPV_GETTSS = 62, SPV_SETTSS = 63, SPV_DRAWUP = 72, SPV_SETVS = 76,
       SPV_GETVS = 77, SPV_SETSTREAM = 83, SPV_GETSTREAM = 84, SPV_SETPS = 88, SPV_GETPS = 89 };
typedef HRESULT(STDMETHODCALLTYPE *DofSetIdx_t)(void *, void *, UINT);
typedef HRESULT(STDMETHODCALLTYPE *DofGetIdx_t)(void *, void **, UINT *);
typedef struct { float x, y, z, rhw; DWORD c; float u, v; } SpVtx;
#include "../src/dof_sim.h"
#include "../src/hbtheme_sim.h"
#include "../src/ol_words.h"
#include "../src/camera_sim.h"
typedef struct { DWORD va; BYTE stock[32]; int len; const char *md5; } Site;
static int SiteOk(const Site *s) { return !memcmp((const void *)(ULONG_PTR)s->va, s->stock, s->len); }
static int PeHookedCallee(DWORD va, const char *who) { (void)va, (void)who; return 0; }  // v3.95.1: (walls_fig.inc asks it; nobody else's hook here)
static int g_pokeFail, g_pokes;
static int Poke(DWORD va, const void *b, int len) { if (g_pokeFail) return 0; ++g_pokes; memcpy((void *)(ULONG_PTR)va, b, len); FlushInstructionCache(GetCurrentProcess(), (void *)(ULONG_PTR)va, len); return 1; }
static int PokeBranch(DWORD va, BYTE op, const void *to, int len) { BYTE b[16]; const DWORD rel = (DWORD)(ULONG_PTR)to - (va + 5); memset(b, 0x90, sizeof b), b[0] = op, memcpy(b + 1, &rel, 4); return Poke(va, b, len); }
static volatile LONG g_fxFrame = 5;
static int g_fxEndPhase;  // v3.102.0 FLICK
static LONG g_dofPlay;
static int g_dofOn = 1, g_dofFailed, g_dofHfGameHeld, g_look, g_ours = 1, g_frameMode, g_iniFallback, g_snapOn, g_camFault, g_camOpenAir, g_camPitPass, g_rowGrey, g_stepTo = -1;
static CamCfg g_cam;
static HMODULE g_camPe;
static DWORD g_camPeLo, g_camPeHi;
static char g_iniPath[MAX_PATH], g_ini[32];
static int HbThemeLookNow(void) { return g_look; }
static int CamOurs(void) { return g_ours; }
typedef struct { int on; const float *pos; int passed; int pitOn, pitPassed, pitHeld; } CamOaCtx;
static __declspec(align(16)) float g_seg[8], g_pl[4];
static int CamRayGame(void *ctx, const float *seg, float *plane)
{
    int r;
    (void)ctx;
    memcpy(g_seg, seg, 32), r = ((int(__cdecl *)(float *, float *))0x561CD0)(g_seg, g_pl), memcpy(plane, g_pl, 16);
    return r;
}
#include "../src/noclip_sim.h"
#include "../src/noclip_world.h"
enum { LP_MAX = 4, OL_CAM_TURN = 1 };
static DWORD *g_lpTable[LP_MAX];
static int g_lpCount[LP_MAX];
static const char *g_txt[64];
static int g_txtN;
static int Ol4Add(const char *s) { int i; for (i = 0; i < g_txtN; ++i) if (!strcmp(g_txt[i], s)) return 100 + i; g_txt[g_txtN++] = s; return 99 + g_txtN; }
static const char *Txt(int id) { return id >= 100 && id < 100 + g_txtN ? g_txt[id - 100] : "?"; }
static int OlCamGrey(int r) { (void)r; return g_rowGrey; }
static int OlCamDesc(int r) { (void)r; return Ol4Add("grey"); }
static int GreyRowBuzz(void) { return 1; }
static int StepValue(int v, int c) { (void)v, (void)c; return g_stepTo; }
static void FillRow(DWORD *r, const void *in, const void *get, const DWORD *ids, int c, int label, const void *d) { r[0] = (DWORD)(ULONG_PTR)in, r[1] = (DWORD)(ULONG_PTR)get, r[2] = 0, r[3] = (DWORD)(ULONG_PTR)ids, r[4] = c, r[5] = label, r[6] = (DWORD)(ULONG_PTR)d; }
static void IniStr(const char *s, const char *k, char *o, DWORD c) { (void)s, (void)k; strcpy_s(o, c, g_ini[0] ? g_ini : "Wide"); if (!g_ini[0]) strcpy(g_ini, "Wide"); }
static DWORD IniGet(const char *s, const char *k, const char *d, char *o, DWORD c, const char *p) { (void)s, (void)k, (void)p; strcpy_s(o, c, g_ini[0] ? g_ini : d); return (DWORD)strlen(o); }
static BOOL IniPut(const char *s, const char *k, const char *v, const char *p) { (void)p; T(!strcmp(s, "Camera") && !strcmp(k, "SeeThrough"), "%s %s", s, k); strcpy(g_ini, v); return 1; }
#undef GetPrivateProfileStringA
#undef WritePrivateProfileStringA
static int g_faintIni = 25;  // v3.91.3 WALL: [Camera] SeeThroughFaint
static UINT IniInt(const char *s, const char *k, int d, const char *p) { (void)p, (void)d; T(!strcmp(s, "Camera") && !strcmp(k, "SeeThroughFaint") && d == 25, "%s %s", s, k); return (UINT)g_faintIni; }
#undef GetPrivateProfileIntA
#define GetPrivateProfileIntA IniInt
#define GetPrivateProfileStringA IniGet
#define WritePrivateProfileStringA IniPut
static __int64 g_clock = 1000000;
static int g_qpcStep;
static BOOL Qpc(LARGE_INTEGER *t) { t->QuadPart = g_clock += g_qpcStep; return 1; }
static BOOL Qpf(LARGE_INTEGER *t) { t->QuadPart = 1000000; return 1; }
#define QueryPerformanceCounter Qpc
#define QueryPerformanceFrequency Qpf
static int g_pe = 1;
static int TpPeOn(void) { return g_pe; }
static int g_stands = 1;
static int DrkRoomStands(void) { return g_stands; }
static DWORD g_tick = 9000;
#define GetTickCount() g_tick
static float g_near0 = -2, g_near1 = -1;  // v3.109.0 WALLS: the old cases look at a wall from close by: its layer does not thin out there; the case of its own: walls_faint_cases.h
#define SHOW_NEAR0 g_near0
#define SHOW_NEAR1 g_near1
static int CamGameQuery(void *ctx, const float *seg, float *plane) { (void)ctx, (void)seg, (void)plane; return 0; }  // v4.7.0 FOOT: no collision here: no place to step on is known
#include "../src/walls.inc"
#ifndef STW_NOLAYER
static float g_lampAt[3], g_pane[2] = { 1, 1 };
static int g_lampOn;
static const float *DrkLampAt(void) { return g_lampOn ? g_lampAt : NULL; }
static float DrkPane(float lit) { return g_pane[0] + (g_pane[1] - g_pane[0]) * lit; }
#endif
// /DSTW_NOLAYER: against v3.91.2's sources, which have no faint layer: the argument "faint" runs, and must fail there
#ifdef STW_NOLAYER
enum { STL_NC = 96 };
static void StlLate(void) {}
static void StlFree(void) {}
#define BIG
static volatile LONG g_stlFaint = 25;
static LONG g_stlSeen;
static int g_stlOn, g_stlOff, g_stlBad;
static struct { int saved; } g_stlKeep;
static struct { int n; } g_stl;
#else
#define BIG , &big
#endif
// /DSTW_BASE: the same scenes against v3.91.1's walls.inc (its folder holds a copy of this file): only the gates run, they must fail there
#ifdef STW_BASE
#define FORGET() SeeForget(&g_stwCut)
#else
#define FORGET() ShowForget(&g_stwShow)
#endif

// ---------------------------------------------------------------- the software device
static int W = 320, H = 180;
#define PIX (960 * 540)
static float (*g_col)[3], *g_z;  // (allocated: static arrays of this size would lie over the game's addresses)
static BYTE *g_st;
static DWORD g_rs[256], g_tss[8][32], g_vs = 77, g_ps = 5, g_dsFmt = 75, g_planes = 6;
static float g_clip[6][4], g_mat[16];
static int g_clipBlind;  // the device does not tell its clip planes
static struct Ib { void **vt; int ref, locks; WORD *px; UINT size; } g_ib[64], g_partIb;  // the last ones made (they are kept: a use after the end shows)
static void *g_curIb = &g_partIb;
static UINT g_base;
static int g_ibN, g_ibFail, g_vbLocks;
static BYTE *g_vbData;
static UINT g_vbSize;
static int g_failDraw, g_lost, g_texN, g_texFail, g_draws, g_vbRef = 1, g_oldTexRef = 1, g_strideNow = 32;
static struct Tex { void **vt; int ref; DWORD px[64]; } g_tex[16], g_oldTex;
static struct { void **vt; } g_vb, g_ds;
// v3.91.3 WALL: a second target with its own depth buffer, the vertex shader's constants, stage and stream 1
static struct Lay { void **vt; int ref; } g_layTex, g_laySurf, g_layDs, g_main;
static void *g_layVt[20], *g_rtNow = &g_main, *g_dsNow = &g_ds, *g_curTex1, *g_curVb1;
static float (*g_layCol)[3], *g_layZ, *g_layA, *g_al, (*g_mainCol)[3], *g_mainZ;  // g_al: the bound target's alpha (NULL: it has none)
static BYTE *g_laySt, *g_mainSt;
static float g_vsc[96][4];
static int g_late, g_failN, g_calls9, g_layFail, g_layMade, g_clears;  // g_late: the layer is being drawn; g_failN: the n-th call from now fails
static DWORD g_gamePs = 5;
static Viewport8 g_vpNow;
#define FAILN(setter) { if (g_failN && (!(setter) || (g_late && g_stlKeep.saved)) && !--g_failN) return E_FAIL; ++g_calls9; }
static void *g_curTex = &g_oldTex, *g_curVb = &g_vb;
static void *g_devVt[100], *g_texVt[20], *g_vbVt[13], *g_dsVt[12];
static struct { void **vt; } g_devObj;
static HRESULT __stdcall DCoop(void *d) { (void)d; return g_lost ? 0x88760868 : 0; }
static HRESULT __stdcall DCaps(void *d, DWORD *c) { (void)d; memset(c, 0, 212); c[41] = g_planes; return 0; }
static HRESULT __stdcall DCreateTex(void *d, UINT w, UINT h, UINT l, DWORD u, DWORD f, DWORD p, void **o)
{
    (void)d;
    if (u == 1) {
        if (g_layFail == 1) return E_FAIL;
        T(w == (UINT)W && h == (UINT)H && l == 1 && f == 21 && !p && !g_layTex.ref, "the layer's picture (%u x %u, %d there)", w, h, g_layTex.ref);
        g_layTex.vt = g_layVt, g_layTex.ref = 1, *o = &g_layTex, ++g_layMade;
        return 0;
    }
    if (g_texFail) return E_FAIL;
    T(w == 8 && h == 8 && l == 1 && f == 21 && p == 1 && g_texN < 16, "the pattern texture");
    g_tex[g_texN].vt = g_texVt, g_tex[g_texN].ref = 1, *o = &g_tex[g_texN++];
    return 0;
}
static ULONG __stdcall LayAdd(void *o) { return ++((struct Lay *)o)->ref; }
static ULONG __stdcall LayRel(void *o) { T(((struct Lay *)o)->ref > 0, "a reference too many"); return --((struct Lay *)o)->ref; }
static HRESULT __stdcall LaySurf(void *o, UINT l, void **s) { (void)o; if (g_layFail == 2) return E_FAIL; T(!l, "level"); g_laySurf.vt = g_layVt, ++g_laySurf.ref, *s = &g_laySurf; return 0; }
static HRESULT __stdcall DMakeDs(void *d, UINT w, UINT h, DWORD f, DWORD ms, void **o)
{
    (void)d;
    if (g_layFail == 3) return E_FAIL;
    T(w == (UINT)W && h == (UINT)H && f == g_dsFmt && !ms && !g_layDs.ref, "its depth buffer"), g_layDs.vt = g_layVt, g_layDs.ref = 1, *o = &g_layDs;
    return 0;
}
static HRESULT __stdcall DSetRt(void *d, void *rt, void *ds)
{
    (void)d;
    FAILN(1)
    T((rt == &g_main && ds == &g_ds) || (rt == &g_laySurf && ds == &g_layDs && g_laySurf.ref && g_layDs.ref && g_curTex != &g_layTex), "a target with its own depth buffer, and not read at the same time");
    if (g_rtNow == &g_main) g_mainCol = g_col, g_mainZ = g_z, g_mainSt = g_st;
    if (rt == &g_main) g_col = g_mainCol, g_z = g_mainZ, g_st = g_mainSt, g_al = NULL; else g_col = g_layCol, g_z = g_layZ, g_st = g_laySt, g_al = g_layA;
    g_rtNow = rt, g_dsNow = ds, g_vpNow.x = g_vpNow.y = 0, g_vpNow.w = W, g_vpNow.h = H, g_vpNow.minZ = 0, g_vpNow.maxZ = 1;
    return 0;
}
static HRESULT __stdcall DGetRt(void *d, void **o) { (void)d; FAILN(0) *o = g_rtNow, ++((struct Lay *)g_rtNow)->ref; return 0; }
static HRESULT __stdcall DClear(void *d, DWORD n9, const void *r, DWORD what, DWORD c, float z, DWORD st)
{
    int i;
    (void)d, (void)r, (void)st;
    FAILN(1)
    T(!n9 && what == 3 && !c && !z && g_rtNow == &g_laySurf, "only our own picture is cleared"), ++g_clears;
    for (i = 0; i < W * H; ++i) g_col[i][0] = g_col[i][1] = g_col[i][2] = g_al[i] = g_z[i] = 0;
    return 0;
}
static HRESULT __stdcall DSetVp(void *d, const Viewport8 *v) { (void)d; FAILN(1) g_vpNow = *v; return 0; }
static HRESULT __stdcall DSetC(void *d, DWORD at, const void *v, DWORD c) { (void)d; FAILN(1) memcpy(g_vsc[at], v, 16 * c); return 0; }
static HRESULT __stdcall DGetC(void *d, DWORD at, void *v, DWORD c) { (void)d; FAILN(0) memcpy(v, g_vsc[at], 16 * c); return 0; }
static HRESULT __stdcall DGetDs(void *d, void **o) { (void)d; FAILN(0) *o = g_dsNow; if (g_dsNow == &g_layDs) ++g_layDs.ref; return 0; }
static HRESULT __stdcall DsDesc(void *d, FxSurfDesc8 *o) { memset(o, 0, sizeof *o); o->fmt = d == &g_ds ? g_dsFmt : 22, o->w = W, o->h = H; return 0; }
static ULONG __stdcall NoRel(void *d) { (void)d; return 1; }
static HRESULT __stdcall DGetVp(void *d, Viewport8 *v) { (void)d; FAILN(0) if (g_vpNow.w != (DWORD)W && g_rtNow == &g_main && !g_late) g_vpNow.w = W, g_vpNow.h = H, g_vpNow.maxZ = 1; *v = g_vpNow; return 0; }
static HRESULT __stdcall DSetClip(void *d, DWORD i, float *p) { (void)d; T(i < 6, "plane"); memcpy(g_clip[i], p, 16); return 0; }
static HRESULT __stdcall DGetClip(void *d, DWORD i, float *p) { (void)d; T(i < 6, "plane"); if (g_clipBlind) return E_FAIL; memcpy(p, g_clip[i], 16); return 0; }
static HRESULT __stdcall DSetRs(void *d, DWORD s, DWORD v) { ++g_calls9; (void)d; g_rs[s & 255] = v; return 0; }
static int g_chain47 = 1;  // v3.93.1 PASS: GetRenderState(47 ZBIAS): 1 refused (dgVoodoo2), 2 answered with BAADCAFE (Windows' own d3d9), measured
static HRESULT __stdcall DGetRs(void *d, DWORD s, DWORD *v) { (void)d; FAILN(0) if (s == 47 && g_chain47) { *v = 0xBAADCAFE; return g_chain47 == 1 ? (HRESULT)0x8876086C : 0; } *v = g_rs[s & 255]; return 0; }
static HRESULT __stdcall DGetTex(void *d, DWORD s, void **o) { (void)d; FAILN(0) if (s) { *o = g_curTex1; return 0; } *o = g_curTex; if (g_curTex) ++((struct Tex *)g_curTex)->ref; return 0; }
static HRESULT __stdcall DSetTex(void *d, DWORD s, void *t) { (void)d; FAILN(1) if (s) g_curTex1 = t; else g_curTex = t; return 0; }
static HRESULT __stdcall DGetTss(void *d, DWORD s, DWORD t, DWORD *v) { (void)d; FAILN(0) *v = g_tss[s][t]; return 0; }
static HRESULT __stdcall DSetTss(void *d, DWORD s, DWORD t, DWORD v) { ++g_calls9; (void)d; g_tss[s][t] = v; return 0; }
static HRESULT __stdcall DSetVs(void *d, DWORD v) { (void)d; FAILN(1) g_vs = v; return 0; }
static HRESULT __stdcall DGetVs(void *d, DWORD *v) { (void)d; FAILN(0) *v = g_vs; return 0; }
static HRESULT __stdcall DSetPs(void *d, DWORD v) { (void)d; g_ps = v; return 0; }
static HRESULT __stdcall DGetPs(void *d, DWORD *v) { (void)d; FAILN(0) *v = g_ps; return 0; }
static HRESULT __stdcall DSetStream(void *d, UINT i, void *b, UINT s) { (void)d; FAILN(!i) if (i) g_curVb1 = b; else g_curVb = b, g_strideNow = s; return 0; }
static HRESULT __stdcall DGetStream(void *d, UINT i, void **b, UINT *s) { (void)d; FAILN(0) if (i) { *b = g_curVb1, *s = 0; return 0; } *b = g_curVb, *s = g_strideNow; if (g_curVb) ++g_vbRef; return 0; }
static ULONG __stdcall TexRel(void *t) { return --((struct Tex *)t)->ref; }
static ULONG __stdcall VbRel(void *t) { (void)t; return --g_vbRef; }
static HRESULT __stdcall TexLock(void *t, UINT l, void *o, const RECT *r, DWORD f) { struct { int pitch; void *bits; } *lr = o; (void)l, (void)r, (void)f; lr->pitch = 32, lr->bits = ((struct Tex *)t)->px; return 0; }
static HRESULT __stdcall TexUnlock(void *t, UINT l) { (void)t, (void)l; return 0; }
static HRESULT __stdcall DMakeIb(void *d, UINT size, DWORD use, DWORD fmt, DWORD pool, void **o)
{
    struct Ib *b;
    (void)d;
    if (g_ibFail) return E_FAIL;
    T(size && !(size % 6) && !use && fmt == 101 && pool == 1, "an index list: 16 bits, managed");
    b = &g_ib[g_ibN++ % 64];
    T(!b->ref, "an index list that was given back"), free(b->px);
    b->vt = g_partIb.vt, b->ref = 1, b->locks = 0, b->size = size, b->px = malloc(size), *o = b;
    return 0;
}
static ULONG __stdcall IbRel(void *b) { T(((struct Ib *)b)->ref > 0, "a reference too many"); return --((struct Ib *)b)->ref; }
static HRESULT __stdcall IbLock(void *b, UINT at, UINT size, BYTE **o, DWORD f) { struct Ib *q = b; T(!at && size <= q->size && (q != &g_partIb || f == 0x10), "the lock (%u of %u)", size, q->size); ++q->locks, *o = (BYTE *)q->px; return 0; }
static HRESULT __stdcall IbUnlock(void *b) { --((struct Ib *)b)->locks; return 0; }
static HRESULT __stdcall VbLock(void *b, UINT at, UINT size, BYTE **o, DWORD f) { (void)b; T(!at && size <= g_vbSize && f == 0x10, "the vertices are only read"); ++g_vbLocks, *o = g_vbData; return 0; }
static HRESULT __stdcall VbUnlock(void *b) { (void)b, --g_vbLocks; return 0; }
static HRESULT __stdcall DSetIdx(void *d, void *b, UINT base) { (void)d; FAILN(b == &g_partIb) g_curIb = b, g_base = base; return 0; }
static HRESULT __stdcall DGetIdx(void *d, void **b, UINT *base) { (void)d; FAILN(0) *b = g_curIb, *base = g_base; if (g_curIb) ++((struct Ib *)g_curIb)->ref; return 0; }
static int Cmp(DWORD f, float a, float b) { switch (f) { case 1: return 0; case 2: return a < b; case 3: return a == b; case 4: return a <= b; case 5: return a > b; case 6: return a != b; case 7: return a >= b; } return 1; }
typedef struct { float c[4], rgba[4], u, v, rhw; } V;  // clip space (or screen, rhw set)
static void StOp(BYTE *s, DWORD op) { const BYTE m = (BYTE)g_rs[59]; BYTE v = *s; if (op == 2) v = 0; else if (op == 3) v = (BYTE)g_rs[57]; else if (op == 6) v = (BYTE)~v; *s = (BYTE)((*s & ~m) | (v & m)); }
static int g_badTexel;
static void Tri(const V *a, const V *b, const V *c, int pre)
{
    const V *v[3] = { a, b, c };
    float x[3], y[3], z[3], iw[3], area;
    int i, k, px, py, x0, x1, y0, y1, s;
    for (i = 0; i < 3; ++i)
        if (pre) x[i] = v[i]->c[0], y[i] = v[i]->c[1], z[i] = v[i]->c[2], iw[i] = v[i]->rhw;
        else iw[i] = 1 / v[i]->c[3], x[i] = (v[i]->c[0] * iw[i] + 1) * 0.5f * W - 0.5f, y[i] = (1 - v[i]->c[1] * iw[i]) * 0.5f * H - 0.5f, z[i] = v[i]->c[2] * iw[i];
    area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
    if (area == 0) return;
#define MN(a, b, c) (a < b ? a < c ? a : c : b < c ? b : c)
#define MX(a, b, c) (a > b ? a > c ? a : c : b > c ? b : c)
    x0 = (int)ceilf(max(0, MN(x[0], x[1], x[2]))), x1 = (int)floorf(min((float)W - 1, MX(x[0], x[1], x[2])));
    y0 = (int)ceilf(max(0, MN(y[0], y[1], y[2]))), y1 = (int)floorf(min((float)H - 1, MX(y[0], y[1], y[2])));
    s = area > 0 ? 1 : -1;
    for (py = y0; py <= y1; ++py)
        for (px = x0; px <= x1; ++px) {
            const int at = py * W + px;
            float w[3], d, zz = 0, al, rgba[4] = { 0 }, u = 0, vv = 0;
            int skip = 0;
            for (i = 0; i < 3 && !skip; ++i) {
                const int j = (i + 1) % 3, l = (i + 2) % 3;
                w[i] = ((x[l] - x[j]) * (py - y[j]) - (y[l] - y[j]) * (px - x[j])) / area;
                // a shared edge belongs to one triangle
                if (w[i] < 0 || (w[i] == 0 && ((y[l] - y[j]) * s > 0 || (y[l] == y[j] && (x[l] - x[j]) * s < 0)))) skip = 1;
            }
            if (skip) continue;
            d = w[0] * iw[0] + w[1] * iw[1] + w[2] * iw[2];
            for (i = 0; i < 3; ++i) {
                const float q = w[i] * iw[i] / d;
                zz += w[i] * z[i], u += q * v[i]->u, vv += q * v[i]->v;
                for (k = 0; k < 4; ++k) rgba[k] += q * v[i]->rgba[k];
            }
            if (!pre && g_rs[152]) {
                const float ww = 1 / d, c4[4] = { ((px + 0.5f) / W * 2 - 1) * ww, (1 - (py + 0.5f) / H * 2) * ww, zz * ww, ww };
                for (k = 0; k < 6 && !skip; ++k)
                    if (g_rs[152] >> k & 1 && !(c4[0] * g_clip[k][0] + c4[1] * g_clip[k][1] + c4[2] * g_clip[k][2] + c4[3] * g_clip[k][3] >= 0)) skip = 1;
                if (skip) continue;
            }
            al = rgba[3];
            if (pre && g_curTex == &g_layTex) {  // v3.91.3 WALL: our own picture, a texel a pixel
                const int tx = (int)floorf(u * W + 1e-2f), ty = (int)floorf(vv * H + 1e-2f), ta = ty * W + tx;
                if (tx != px || ty != py) ++g_badTexel;
                if (g_tss[0][1] == 2 && g_tss[0][2] == 2) for (k = 0; k < 3; ++k) rgba[k] = g_layCol[ta][k];
                if (g_tss[0][4] == 2 && g_tss[0][5] == 2) al = g_layA[ta];
            }
            if (g_tss[0][4] == 2 && g_tss[0][5] == 3) al = (g_rs[60] >> 24) / 255.0f;
            if (g_tss[1][1] != 1 && g_tss[1][4] == 4 && g_tss[1][5] == 1 && g_tss[1][6] == 3) al *= (g_rs[60] >> 24) / 255.0f;
            if (pre && g_curTex && g_tss[0][4] == 7) al += (((struct Tex *)g_curTex)->px[((int)floorf(vv * 8 + 1e-3f) & 7) * 8 + ((int)floorf(u * 8 + 1e-3f) & 7)] >> 24) / 255.0f;
            if (al > 1) al = 1;
            if (g_rs[15] && !Cmp(g_rs[25], floorf(al * 255 + 0.5f), (float)g_rs[24])) continue;
            if (g_rs[52] && !Cmp(g_rs[56], (float)(g_rs[57] & g_rs[58]), (float)(g_st[at] & g_rs[58]))) { StOp(&g_st[at], g_rs[53]); continue; }
            if (g_rs[7] && !Cmp(g_rs[23], zz, g_z[at])) { if (g_rs[52]) StOp(&g_st[at], g_rs[54]); continue; }
            if (g_rs[52]) StOp(&g_st[at], g_rs[55]);
            if (g_rs[7] && g_rs[14]) g_z[at] = zz;
            if (g_rs[168] & 7) for (k = 0; k < 3; ++k) g_col[at][k] = g_rs[27] ? g_col[at][k] * (g_rs[20] == 2 ? 1 : 1 - al) + rgba[k] * al : rgba[k];
            if (g_rs[168] & 8 && g_al) g_al[at] = al;
        }
}
static int g_raise;  // the device faults in the n-th draw of ours from now
static HRESULT __stdcall DDrawUp(void *d, DWORD type, UINT cnt, const void *data, UINT stride)
{
    const SpVtx *v = data;
    UINT i;
    (void)d;
    ++g_draws, g_curVb = NULL, g_strideNow = 0;  // (Direct3D 8 leaves stream 0 empty)
    if (g_raise && !--g_raise) RaiseException(0xE0000391, 0, 0, NULL);
    FAILN(1)
    if (g_failDraw || g_lost) return E_FAIL;
    T(type == 4 && stride == sizeof(SpVtx) && g_vs == 0x144 && g_ps == 0, "our draws are screen triangles");
    for (i = 0; i < cnt * 3; i += 3) {
        V q[3];
        int k;
        for (k = 0; k < 3; ++k) {
            const SpVtx *s = v + i + k;
            const V one = { { s->x, s->y, s->z, 1 }, { (s->c >> 16 & 255) / 255.0f, (s->c >> 8 & 255) / 255.0f, (s->c & 255) / 255.0f, (s->c >> 24) / 255.0f }, s->u, s->v, s->rhw };
            q[k] = one;
        }
        Tri(&q[0], &q[1], &q[2], 1);
    }
    return 0;
}

// ---------------------------------------------------------------- the scene
enum { MAXP = 90 };
typedef struct { float p[4][3], rgb[3], alpha; int tile, obj; } Quad;  // alpha 2: a texture with holes; obj: the object it belongs to (0: one of its own)
static struct { Quad q[8]; int n, lit, li, off, draws, mesh; } g_partQ[MAXP];
static int g_partCount;
static BYTE *g_data;
static BYTE *PartAt(int i) { return g_data + g_partQ[i].off; }
static void DrawQuad(const Quad *q)  // a grid with a shade a cell: a surface one can read in the stills
{
    const int nu = q->tile, nv = q->tile;
    int i, j, k, c;
    for (j = 0; j < nv; ++j)
        for (i = 0; i < nu; ++i) {
            V v[4];
            const float sh = 0.86f + 0.14f * ((i * 7 + j * 13) % 5) / 4.0f - ((j & 1) ? 0.05f : 0);
            for (c = 0; c < 4; ++c) {
                const float a = (float)(i + (c == 1 || c == 2)) / nu, b = (float)(j + (c >= 2)) / nv;
                float p[3];
                for (k = 0; k < 3; ++k) p[k] = (q->p[0][k] * (1 - a) + q->p[1][k] * a) * (1 - b) + (q->p[3][k] * (1 - a) + q->p[2][k] * a) * b;
                StwXf(g_mat, p, v[c].c);
                for (k = 0; k < 3; ++k) v[c].rgba[k] = q->rgb[k] * sh;
                v[c].rgba[3] = q->alpha <= 1 ? q->alpha : (i * 3 + j) % 4 ? 1.0f : 0.0f, v[c].u = v[c].v = 0, v[c].rhw = 1;
            }
            for (k = 0; k < 2; ++k) {  // the near plane (w 10)
                const V *t[3] = { &v[0], &v[1 + k], &v[2 + k] };
                V o[4];
                int m = 0, e, x;
                for (e = 0; e < 3; ++e) {
                    const V *A = t[e], *B = t[(e + 1) % 3];
                    const float da = A->c[3] - 10, db = B->c[3] - 10;
                    if (da >= 0) o[m++] = *A;
                    if ((da >= 0) != (db >= 0)) {
                        const float f = da / (da - db);
                        for (x = 0; x < (int)(sizeof(V) / 4); ++x) ((float *)&o[m])[x] = ((const float *)A)[x] + (((const float *)B)[x] - ((const float *)A)[x]) * f;
                        ++m;
                    }
                }
                for (e = 2; e < m; ++e) Tri(&o[0], &o[e - 1], &o[e], 0);
            }
        }
}
static int g_calls[2], g_badRegs, g_badStates, g_badTri, g_dips, g_refuse, g_lastWhole;  // g_refuse: this one of the next draws is refused; g_lastWhole: the last one that was not was the game's own strip
static DWORD g_seenEbx, g_seenEdi, g_seenEsi, g_seenArg;
static int g_cur;
static UINT g_nv, g_prims;
static DWORD g_partRs[4096][5];  // v3.91.3 WALL: some states of the game that differ from part to part, as they were at its draw
static int g_lateBad, g_real;
static const int kVary[5] = { 22, 28, 34, 24, 15 };
static HRESULT RealDip(DWORD type, UINT nv, UINT at, UINT prims);
static void LateState(void)  // the part drawn late is known by its constants, and it has the game's states
{
    int k;
    g_cur = (int)g_vsc[20][0], memcpy(g_mat, g_vsc[24], 64);
    if (g_vs != 77 || g_ps || g_curTex != &g_oldTex || g_curVb != &g_vb || g_strideNow != 24 || g_rs[7] != 1 || (g_rs[168] != 8 && g_rs[23] != 7) || (g_rtNow == &g_main && g_rs[14])) ++g_lateBad;
    for (k = 0; k < (g_rtNow == &g_main && g_rs[168] ? 3 : 4) && g_rs[168] != 8; ++k) if (g_rs[kVary[k]] != g_partRs[g_cur][k]) ++g_lateBad;
    if (g_vsc[95][3] != 7 + g_cur) ++g_lateBad;
}
static void Take_(int q, int half, int *cover, int *order, int *n2) { if (!cover[q]) order[(*n2)++] = q; cover[q] |= half; }
// The part at hand from the indices that are set: both triangles of a face come in one draw and the way round the game has them, or it is counted as bad
static HRESULT __stdcall DDip(void *d, DWORD type, UINT low, UINT nv, UINT at, UINT prims)
{
    const struct Ib *const b = g_curIb;
    int cover[8] = { 0 }, order[8], n2 = 0;
    const WORD *px;
    UINT size;
    UINT i;
    (void)d;
    FAILN(1)
    if (g_late) LateState();
    if (g_real) return RealDip(type, nv, at, prims);
    if (g_refuse && !--g_refuse) return g_lastWhole = 0, E_FAIL;
    g_lastWhole = type == 5 && !at && prims == g_prims && b == &g_partIb;
    ++g_dips, ++g_partQ[g_cur].draws;
    if (g_raise && !--g_raise) RaiseException(0xE0000391, 0, 0, NULL);
    if (g_late) ; else if (g_vs != 77 || g_ps != g_gamePs || g_curTex != &g_oldTex || g_curVb != &g_vb || !g_rs[168] || g_rs[23] != 7 || (g_rs[15] != 0 && g_partQ[g_cur].q[0].alpha <= 1) || g_base || low || nv != g_nv) ++g_badStates;  // all but the stencil is the game's
    px = b == &g_partIb ? (const WORD *)(g_data + g_partQ[g_cur].mesh + 0x100) : b ? b->px : NULL, size = b == &g_partIb && *(const UINT *)(g_data + g_partQ[g_cur].mesh + 0x20) ? 2 * *(const UINT *)(g_data + g_partQ[g_cur].mesh + 0x20) : b ? b->size : 0;
    T(b && b->ref > 0 && (type == 5 ? at + prims + 2 : at + 3 * prims) * 2 <= size, "indices %u .. of %u", at, size / 2);
    if (!b) return E_FAIL;
    for (i = 0; i < prims; ++i) {
        const WORD *const w = px + at + (type == 5 ? i : 3 * i);
        int x = w[0], y = w[1], z = w[2];
        if (x == y || y == z || x == z) { g_badTri += type != 5; continue; }
        if (type == 5 && i & 1) { const int t = x; x = y, y = t; }
        if ((UINT)max(x, max(y, z)) >= nv || x / 4 != y / 4 || y / 4 != z / 4 || x / 4 >= g_partQ[g_cur].n) { ++g_badTri; continue; }
        {
            const int q = x / 4, half = x % 4 && y % 4 && z % 4 ? 2 : 1;
            const int e[3] = { x % 4, y % 4, z % 4 }, w1[3] = { 0, 1, 2 }, w2[3] = { 2, 1, 3 }, *const g = half == 1 ? w1 : w2;
            int k;
            for (k = 0; k < 3 && !(e[k] == g[0] && e[(k + 1) % 3] == g[1] && e[(k + 2) % 3] == g[2]); ++k) {}
            if (k == 3 || cover[q] & half) ++g_badTri;
            Take_(q, half, cover, order, &n2);
        }
    }
    for (i = 0; i < (UINT)n2; ++i) if (cover[order[i]] == 3) DrawQuad(&g_partQ[g_cur].q[order[i]]); else ++g_badTri;
    return 0;
}
static void PartConst(void) { int k; g_vsc[20][0] = (float)g_cur, g_vsc[95][3] = 7.0f + g_cur, memcpy(g_vsc[24], g_mat, 64); for (k = 0; k < 5; ++k) g_partRs[g_cur][k] = g_rs[kVary[k]]; }
static int RealBegin(const BYTE *part);
static void __cdecl PartBegin(int lit)
{
    const BYTE *part = (const BYTE *)(ULONG_PTR)g_seenEbx, *r;
    int i;
    ++g_calls[lit];
    if (g_real) { RealBegin(part); PartConst(); return; }
    if (g_seenEsi != 0x12345678 || (lit && g_seenArg != 0x77777777) || (!lit && g_seenEdi != g_seenEbx)) ++g_badRegs;
    for (i = 0; i < g_partCount && PartAt(i) != part; ++i) {}
    T(i < g_partCount, "a known part");
    g_cur = i < g_partCount ? i : 0, r = g_data + g_partQ[g_cur].mesh;
    g_nv = *(const UINT *)(r + 0x24), g_prims = max(*(const int *)(r + 0x20), 2) - 2;
    g_partIb.px = (WORD *)(r + 0x100), g_partIb.size = 2 * (g_prims + 2), g_vbData = (BYTE *)(r + 0x200), g_vbSize = 24 * g_nv;
    g_curVb = &g_vb, g_strideNow = 24, g_curIb = &g_partIb, g_base = 0;
    PartConst();
}
static void __cdecl PartEnd(DWORD part, DWORD esi_) { if (part != g_seenEbx || esi_ != 0x12345678) ++g_badRegs; }
// the two drawers of a part up to their draw (0x4246A2, 0x4247E6: the game's six bytes, or ours), and what comes behind it
static __declspec(naked) void Target0(void)
{
    __asm {
        mov g_seenEbx, ebx
        mov g_seenEdi, edi
        mov g_seenEsi, esi
        push 0
        call PartBegin
        add esp, 4
        push g_prims
        push 0
        push g_nv
        push 0
        push 5
        mov eax, g_dev
        push eax
        mov ecx, [eax]
        mov eax, 0x4246A2
        jmp eax
    }
}
static __declspec(naked) void Tail0(void)
{
    __asm {
        push esi
        push edi
        call PartEnd
        add esp, 8
        mov eax, 0xAAAA0000
        mov ecx, 0xCCCC0000
        mov edx, 0xDDDD0000
        ret
    }
}
static __declspec(naked) void Target1(void)  // takes its argument off the stack itself
{
    __asm {
        mov g_seenEbx, ebx
        mov g_seenEdi, edi
        mov g_seenEsi, esi
        mov eax, [esp + 4]
        mov g_seenArg, eax
        push 1
        call PartBegin
        add esp, 4
        push g_prims
        push 0
        push g_nv
        push 0
        push 5
        mov eax, g_dev
        push eax
        mov edx, [eax]
        mov eax, 0x4247E6
        jmp eax
    }
}
static __declspec(naked) void Tail1(void)
{
    __asm {
        push esi
        push ebx
        call PartEnd
        add esp, 8
        mov eax, 0xAAAA0001
        ret 4
    }
}
static DWORD g_retA, g_espDiff;
static void __declspec(noinline) DrawMap(const BYTE *part, int lit)  // the game: 0x424830
{
    DWORD a, d;
    __asm {
        mov d, esp
        push lit
        push part
        mov eax, 0x424830
        call eax
        add esp, 8
        mov a, eax
        sub d, esp
    }
    g_retA = a, g_espDiff |= d;
}
static void Put(DWORD va, const void *b, int len) { memcpy((void *)(ULONG_PTR)va, b, len); }
static void Jmp(DWORD va, const void *to) { BYTE b[5] = { 0xE9 }; const DWORD r = (DWORD)(ULONG_PTR)to - (va + 5); memcpy(b + 1, &r, 4); Put(va, b, 5); }

// the collision: solid boxes (as walls_sim_test.c)
typedef struct { float lo[3], hi[3]; } Box;
static Box g_box[8];
static int g_boxN;
static int __cdecl FHas(void) { return 1; }
static int __cdecl FSolid(const float *p) { int i; for (i = 0; i < g_boxN; ++i) { const Box *b = &g_box[i]; if (p[0] > b->lo[0] && p[0] < b->hi[0] && p[1] > b->lo[1] && p[1] < b->hi[1] && p[2] > b->lo[2] && p[2] < b->hi[2]) return 1; } return 0; }
static int __cdecl FLine(const float *s, float *pl)
{
    float best = 2;
    int i, k;
    if (((ULONG_PTR)s | (ULONG_PTR)pl) & 15) T(0, "the game's query wants aligned vectors");
    if (FSolid(s)) return 0;
    for (i = 0; i < g_boxN; ++i) {
        float t0 = 0, t1 = 1, sg = 0;
        int ax = -1;
        for (k = 0; k < 3; ++k) {
            const float d = s[4 + k] - s[k];
            float a, b;
            if (fabsf(d) < 1e-6f) { if (s[k] <= g_box[i].lo[k] || s[k] >= g_box[i].hi[k]) t1 = -1; continue; }
            a = (g_box[i].lo[k] - s[k]) / d, b = (g_box[i].hi[k] - s[k]) / d;
            if (a > b) { const float c = a; a = b, b = c; }
            if (a > t0) t0 = a, ax = k, sg = d > 0 ? -1.0f : 1.0f;
            if (b < t1) t1 = b;
        }
        if (ax >= 0 && t0 < t1 && t0 < best) best = t0, pl[0] = pl[1] = pl[2] = 0, pl[ax] = sg, pl[3] = -sg * (sg < 0 ? g_box[i].lo[ax] : g_box[i].hi[ax]);
    }
    return best <= 1;
}
static int __cdecl FDoorN(unsigned r) { (void)r; return 1; }
static float g_doorRec[12] = { 5000, 0, -120, 0, 5100, 0, -120 };
static const float *__cdecl FDoor(unsigned r, unsigned i) { (void)r, (void)i; return g_doorRec; }
static void Wrap(DWORD va, const BYTE *head, int len, const void *fn)  // the real first bytes are asked for, and the stand-in has to run: a copy elsewhere
{
    Put(va, head, len);
    (void)fn;
}

static void Wall(Quad *q, float x0, float y0, float z0, float x1, float y1, float z1, float r, float g, float b, int tile)  // an upright rectangle
{
    const Quad o = { { { x0, y0, z0 }, { x1, y0, z1 }, { x1, y1, z1 }, { x0, y1, z0 } }, { r, g, b }, 1, tile };
    *q = o;
}
static void Flat(Quad *q, float x0, float z0, float x1, float z1, float y, float r, float g, float b, int tile)
{
    const Quad o = { { { x0, y, z0 }, { x1, y, z0 }, { x1, y, z1 }, { x0, y, z1 } }, { r, g, b }, 1, tile };
    *q = o;
}
static void Obj(int i, int from, int to, int id) { for (; from < to; ++from) g_partQ[i].q[from].obj = id; }
static int NewPart(int li, int lit, int nq) { g_partQ[g_partCount].li = li, g_partQ[g_partCount].lit = lit, g_partQ[g_partCount].n = nq; return g_partCount++; }
enum { P_BACK, P_LEFT, P_RIGHT, P_FAR, P_FLOOR, P_PILLAR, P_DECAL, P_DOOR, P_ITEM };
static void Lists(void)  // the parts into the room's lists 0 and 1 (li -1: drawn by the same drawer, but in no list), each with its box
{
    int i, k, c, li, at = 0x100;
    BYTE *mesh = g_data + 0x8000;
    memset(g_data, 0, 0x5000);
    *(DWORD *)g_data = 0xFC030001;
    for (li = -1; li < 2; ++li) {
        int head = at, cnt = 0, prev = -1;
        if (li < 0) at = 0x3000; else *(int *)(g_data + 8 + 4 * li) = head, at += 0x10;
        for (i = 0; i < g_partCount; ++i)
            if (g_partQ[i].li == li) {
                float *b;
                if (li >= 0) { if (prev < 0) *(int *)(g_data + head + 4) = at - head; else *(int *)(g_data + prev) = at - prev; }
                g_partQ[i].off = prev = at, ++cnt;
                *(int *)(g_data + at + 0x14) = 0x20;
                {   // its mesh as the game has it: a strip of the quads, joined by empty triangles
                    WORD *ix = (WORD *)(mesh + 0x100);
                    float *vx = (float *)(mesh + 0x200);
                    int ni = 0;
                    memset(mesh, 0, 0x200), *(int *)(g_data + at + 8) = (int)(mesh - (g_data + at)), g_partQ[i].mesh = (int)(mesh - g_data);
                    for (c = 0; c < g_partQ[i].n; ++c) {
                        static const int kO[4] = { 0, 1, 3, 2 };
                        for (k = 0; k < 4; ++k) {
                            memcpy(vx + 6 * (4 * c + k), g_partQ[i].q[c].p[kO[k]], 12);
                            if (!k && c) ix[ni] = ix[ni - 1], ++ni, ix[ni++] = (WORD)(4 * c);
                            ix[ni++] = (WORD)(4 * c + k);
                        }
                    }
                    *(int *)(mesh + 0x20) = ni, *(int *)(mesh + 0x24) = 4 * g_partQ[i].n, *(int *)(mesh + 0x74) = 0x100, *(int *)(mesh + 0x78) = 0x200 - 0x28;
                    mesh += 0x200 + 4 * 24 * g_partQ[i].n;
                }
                b = (float *)(g_data + at + 0x20);
                for (k = 0; k < 3; ++k) b[k] = 1e9f, b[4 + k] = -1e9f;
                for (c = 0; c < 4 * g_partQ[i].n; ++c)
                    for (k = 0; k < 3; ++k) { const float v = g_partQ[i].q[c / 4].p[c % 4][k]; if (v < b[k]) b[k] = v; if (v > b[4 + k]) b[4 + k] = v; }
                at += 0x40;
            }
        if (li < 0) at = head; else *(int *)(g_data + head) = cnt;
    }
}
static void Solid(float x0, float y0, float z0, float x1, float y1, float z1) { const Box b = { { x0, y0, z0 }, { x1, y1, z1 } }; g_box[g_boxN++] = b; }
static void Scene(int pillar)
{
    int i;
    Quad *q;
    g_partCount = g_boxN = 0;
    // the back wall with its skirting board and the strip of floor before it in one part; a room 1300 x 1300, 420 high; she at 0,0
    i = NewPart(0, 0, 4), q = g_partQ[i].q;
    Wall(q, -600, -420, -100, 600, 0, -100, 0.55f, 0.47f, 0.38f, 14), Wall(q + 1, -600, -40, -94, 600, 0, -94, 0.30f, 0.22f, 0.17f, 10);
    Flat(q + 2, -600, -100, 600, -20, 0, 0.36f, 0.34f, 0.31f, 12), Wall(q + 3, 600, -420, -112, -600, 0, -112, 0.12f, 0.11f, 0.1f, 8);
    Obj(i, 0, 2, 1), Obj(i, 3, 4, 1);  // (the wall with its board and its back)
    i = NewPart(0, 1, 1), Wall(g_partQ[i].q, -600, -420, 1100, -600, 0, -100, 0.42f, 0.44f, 0.36f, 14);
    i = NewPart(0, 0, 1), Wall(g_partQ[i].q, 600, -420, -100, 600, 0, 1100, 0.42f, 0.44f, 0.36f, 14);
    i = NewPart(0, 1, 1), Wall(g_partQ[i].q, -600, -420, 1100, 600, 0, 1100, 0.5f, 0.42f, 0.36f, 14);
    i = NewPart(0, 0, 1), Flat(g_partQ[i].q, -600, -20, 600, 1100, 0, 0.36f, 0.34f, 0.31f, 16);
    i = NewPart(0, 0, 2), q = g_partQ[i].q;
    if (pillar) g_partQ[i].n = 4, Wall(q, -45, -420, -170, 45, 0, -170, 0.6f, 0.6f, 0.55f, 6), Wall(q + 1, -45, -420, -110, 45, 0, -110, 0.6f, 0.6f, 0.55f, 6), Wall(q + 2, -45, -420, -170, -45, 0, -110, 0.5f, 0.5f, 0.45f, 6), Wall(q + 3, 45, -420, -170, 45, 0, -110, 0.5f, 0.5f, 0.45f, 6), Obj(i, 0, 4, 2);
    else Wall(q, 380, -420, 500, 470, 0, 500, 0.6f, 0.6f, 0.55f, 6), Wall(q + 1, 380, -420, 590, 470, 0, 590, 0.6f, 0.6f, 0.55f, 6);
    i = NewPart(1, 0, 1), Wall(g_partQ[i].q, -140, -330, -99, 60, -130, -99, 0.45f, 0.06f, 0.05f, 4), g_partQ[i].q[0].alpha = 0.7f;  // a stain on the back wall
    i = NewPart(-1, 1, 1), Wall(g_partQ[i].q, 90, -300, -92, 190, 0, -92, 0.25f, 0.35f, 0.62f, 4);  // a door on the back wall: drawn by the same drawer, not in the lists
    i = NewPart(-1, 0, 1), Wall(g_partQ[i].q, -110, -50, 150, -60, 0, 150, 0.9f, 0.8f, 0.2f, 1);   // an item on the floor beside her, behind the wall for the eye
    Lists();
    if (pillar) Solid(-45, -420, -170, 45, 300, -110); else Solid(-3000, -2000, -900, 3000, 300, -100);
}
// the user's two pictures: a corridor of the Subway kind, 520 wide; posters and a light strip on its walls are parts of their own (in no list);
// side +1: the eye over her right shoulder close to the right wall, -1: the left one. back: where the wall behind her stands
static void Corridor(int side, float back)
{
    const float s = (float)side, wl = -260 * s, wn = 260 * s;
    int i, k;
    g_partCount = g_boxN = 0;
    i = NewPart(0, 0, 1), Wall(g_partQ[i].q, wn, -420, back, wn, 0, 2600, 0.36f, 0.36f, 0.31f, 14);           // the near side wall
    i = NewPart(0, 1, 1), Wall(g_partQ[i].q, wl, -420, back, wl, 0, 2600, 0.40f, 0.39f, 0.33f, 14);           // the other one
    i = NewPart(0, 0, 1), Flat(g_partQ[i].q, -260, back, 260, 2600, 0, 0.30f, 0.28f, 0.25f, 14);              // floor, ceiling, the far end, the back wall
    i = NewPart(0, 0, 1), Flat(g_partQ[i].q, -260, back, 260, 2600, -420, 0.24f, 0.24f, 0.22f, 14);
    i = NewPart(0, 0, 1), Wall(g_partQ[i].q, -260, -420, 2600, 260, 0, 2600, 0.30f, 0.26f, 0.22f, 8);
    i = NewPart(0, 0, 2), Wall(g_partQ[i].q, -260, -420, back, 260, 0, back, 0.46f, 0.38f, 0.30f, 10), Wall(g_partQ[i].q + 1, 260, -420, back - 12, -260, 0, back - 12, 0.20f, 0.17f, 0.15f, 10), Obj(i, 0, 2, 1);
    i = NewPart(0, 1, 2), Wall(g_partQ[i].q, 130 * s, -420, 700, wn, 0, 700, 0.5f, 0.48f, 0.42f, 8), Wall(g_partQ[i].q + 1, 130 * s, -420, 700, 130 * s, 0, 860, 0.44f, 0.42f, 0.37f, 8);  // a pier
    for (k = 0; k < 3; ++k) i = NewPart(-1, 0, 1), Wall(g_partQ[i].q, wn - 2 * s, -260, 150.0f + 260 * k, wn - 2 * s, -190, 200.0f + 260 * k, 0.85f, 0.83f, 0.75f, 1);  // posters
    i = NewPart(-1, 0, 1), Wall(g_partQ[i].q, wn - 3 * s, -152, back, wn - 3 * s, -140, 2600, 0.95f, 0.93f, 0.75f, 4);                                          // the strip
    Lists();
    Solid(260, -900, -5000, 900, 300, 5000), Solid(-900, -900, -5000, -260, 300, 5000), Solid(-3000, -2000, back - 900, 3000, 300, back);
}
static void Tiles(void)  // 60 parts over the oval: the back wall as 10 x 6 tiles, and the floor
{
    int i, x, y;
    g_partCount = g_boxN = 0;
    for (y = 0; y < 6; ++y) for (x = 0; x < 10; ++x)
        i = NewPart(0, (x + y) & 1, 1), Wall(g_partQ[i].q, -140.0f + 28 * x, -420.0f + 58 * y, -100, -112.0f + 28 * x, -362.0f + 58 * y, -100, 0.4f + 0.02f * x, 0.4f, 0.3f + 0.03f * y, 2);
    i = NewPart(0, 0, 1), Flat(g_partQ[i].q, -600, -20, 600, 1100, 0, 0.36f, 0.34f, 0.31f, 16);
    i = NewPart(0, 0, 1), Wall(g_partQ[i].q, -600, -420, 1100, 600, 0, 1100, 0.5f, 0.42f, 0.36f, 14);
    Lists();
    Solid(-3000, -2000, -900, 3000, 300, -100);
}
static void Things(void)  // objects round her in an open place (sky at the right and ahead): crates, a shelf before her
{
    static const float k[5][6] = { { -170, -120, -190, -70, 0, -110 }, { 75, -150, -170, 165, 0, -90 }, { -300, -260, 60, -180, 0, 160 }, { 170, -200, 40, 270, 0, 150 }, { -30, -350, -210, 50, -120, -170 } };
    int i, j;
    Scene(0), g_partCount = P_RIGHT, g_partQ[P_BACK].q[0].p[0][2] = g_partQ[P_BACK].q[0].p[1][2] = g_partQ[P_BACK].q[0].p[2][2] = g_partQ[P_BACK].q[0].p[3][2] = -900, g_partQ[P_BACK].n = 1;
    i = NewPart(0, 0, 1), Flat(g_partQ[i].q, -600, -900, 600, 1100, 0, 0.36f, 0.34f, 0.31f, 16);
    for (j = 0; j < 5; ++j) {
        const float *b = k[j], c = 0.5f + 0.06f * j;
        i = NewPart(j & 1 ? 0 : -1, 0, 5);
        Wall(g_partQ[i].q, b[0], b[1], b[2], b[3], b[4], b[2], c, c * 0.8f, c * 0.55f, 3), Wall(g_partQ[i].q + 1, b[0], b[1], b[5], b[3], b[4], b[5], c, c * 0.8f, c * 0.55f, 3);
        Wall(g_partQ[i].q + 2, b[0], b[1], b[2], b[0], b[4], b[5], c * 0.85f, c * 0.7f, c * 0.5f, 3), Wall(g_partQ[i].q + 3, b[3], b[1], b[2], b[3], b[4], b[5], c * 0.85f, c * 0.7f, c * 0.5f, 3);
        Flat(g_partQ[i].q + 4, b[0], b[2], b[3], b[5], b[1], c * 1.1f, c * 0.9f, c * 0.65f, 3), Obj(i, 0, 5, 10 + j);
    }
    Lists();
    g_boxN = 0, Solid(-3000, -2000, -1800, 3000, 300, -900), Solid(-300, -500, -460, 300, 300, -240);  // something large that has no picture: the eye stands in it
}
static void Crate(int i, int at, const float *b, float c, int obj)  // four sides and a lid (b: from, to)
{
    Quad *const q = g_partQ[i].q + at;
    Wall(q, b[0], b[1], b[2], b[3], b[4], b[2], c, c * 0.8f, c * 0.55f, 3), Wall(q + 1, b[0], b[1], b[5], b[3], b[4], b[5], c, c * 0.8f, c * 0.55f, 3);
    Wall(q + 2, b[0], b[1], b[2], b[0], b[4], b[5], c * 0.85f, c * 0.7f, c * 0.5f, 3), Wall(q + 3, b[3], b[1], b[2], b[3], b[4], b[5], c * 0.85f, c * 0.7f, c * 0.5f, 3);
    Flat(q + 4, b[0], b[2], b[3], b[5], b[1], c * 1.1f, c * 0.9f, c * 0.65f, 3), Obj(i, at, at + 5, obj);
}
// The user's picture (v3.91.2): outdoors, a wide wooden pillar between the eye and her right side, a rail on it; a crate and a second pillar stand beside
static void Pillar(void)
{
    static const float kP[6] = { 0, -520, -260, 190, 0, -180 }, kR[6] = { -8, -330, -268, 198, -300, -172 }, kC[6] = { -330, -120, -230, -210, 0, -110 }, kO[6] = { 380, -520, 200, 560, 0, 300 };
    int i;
    g_partCount = g_boxN = 0;
    i = NewPart(0, 0, 1), Flat(g_partQ[i].q, -1500, -1500, 1500, 2500, 0, 0.36f, 0.34f, 0.31f, 16);
    i = NewPart(0, 1, 1), Wall(g_partQ[i].q, -1500, -900, 2500, 1500, 0, 2500, 0.5f, 0.42f, 0.36f, 14);
    i = NewPart(0, 0, 5), Crate(i, 0, kP, 0.6f, 1);
    i = NewPart(0, 1, 5), Crate(i, 0, kR, 0.5f, 1);
    i = NewPart(0, 0, 8), Crate(i, 0, kC, 0.55f, 2), g_partQ[i].n = 5;
    i = NewPart(0, 0, 5), Crate(i, 0, kO, 0.65f, 3);
    Lists();
}
static const float kBone[14][3] = { { 0, -318, 0 }, { 0, -285, 0 }, { -38, -262, 0 }, { 38, -262, 0 }, { -52, -205, 6 }, { 52, -205, -4 }, { -56, -150, 14 }, { 56, -150, 10 }, { 0, -215, 0 }, { 0, -165, 0 },
                                    { -18, -85, 4 }, { 18, -85, -4 }, { -20, -8, 10 }, { 20, -8, -8 } };
static __declspec(align(16)) float g_bones[25][16];
static int g_rBlocked;  // the drawn camera, for the checks
static float g_rEye[3], g_rCam[12], g_rTan[2];
static void Eye(const float *eye, const float *at, float aspect)
{
    float f[3], r[3], d[3], v[16], l, h = 1 / tanf(0.45f), P[4][4] = { 0 }, *cam = MF(0xFD5AC0);
    int i, j, k;
    for (k = 0; k < 3; ++k) f[k] = at[k] - eye[k];
    l = sqrtf(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
    for (k = 0; k < 3; ++k) f[k] /= l;
    l = sqrtf(f[0] * f[0] + f[2] * f[2]), r[0] = f[2] / l, r[1] = 0, r[2] = -f[0] / l;
    d[0] = f[1] * r[2] - f[2] * r[1], d[1] = f[2] * r[0] - f[0] * r[2], d[2] = f[0] * r[1] - f[1] * r[0];
    for (k = 0; k < 3; ++k) cam[k] = r[k], cam[4 + k] = d[k], cam[8 + k] = f[k], cam[12 + k] = eye[k], v[4 * k] = r[k], v[4 * k + 1] = d[k], v[4 * k + 2] = f[k], v[4 * k + 3] = 0;
    v[12] = -(eye[0] * r[0] + eye[1] * r[1] + eye[2] * r[2]), v[13] = -(eye[0] * d[0] + eye[1] * d[1] + eye[2] * d[2]), v[14] = -(eye[0] * f[0] + eye[1] * f[1] + eye[2] * f[2]), v[15] = 1;
    g_rTan[0] = aspect / h, g_rTan[1] = 1 / h;
    P[0][0] = h / aspect, P[1][1] = -h, P[2][2] = -10.0f / 59990.0f, P[2][3] = 1, P[3][2] = 600000.0f / 59990.0f;
    MF(0x12E3ED0)[10] = P[2][2], MF(0x12E3ED0)[14] = P[3][2];
    for (i = 0; i < 4; ++i) for (j = 0; j < 4; ++j) for (g_mat[4 * i + j] = 0, k = 0; k < 4; ++k) g_mat[4 * i + j] += v[4 * i + k] * P[k][j];
    memcpy(MF(0xED8510), g_mat, 64);
    {   // what the game's camera holds, and what CamFrame tells: the eye's way from the shoulder, the first wall on it
        static float s_cam[0x290 / 4];
        float s[8] = { 0, -280, 0, 1 }, pl[4] = { 0 }, back = 0, wall;
        int hit;
        memcpy(s_cam, cam, 48), memcpy(s_cam + 12, eye, 12), memcpy(s_cam + 0x240 / 4, g_mat, 64);
        for (k = 1; k < 16; k += 4) s_cam[0x240 / 4 + k] = -s_cam[0x240 / 4 + k];
        M(0xED83D0) = (DWORD)(ULONG_PTR)s_cam;
        for (k = 0; k < 3; ++k) s[4 + k] = eye[k], back += (eye[k] - s[k]) * (eye[k] - s[k]);
        back = sqrtf(back), s[7] = 1;
        for (k = 0; k < 3; ++k) s[4 + k] = s[k] + (eye[k] - s[k]) / back * (back + 60);
        memcpy(g_seg, s, 32), hit = FLine(g_seg, g_pl), memcpy(pl, g_pl, 16), wall = back + 60;
        if (hit) {
            const float a = pl[0] * s[0] + pl[1] * s[1] + pl[2] * s[2] + pl[3], b = pl[0] * s[4] + pl[1] * s[5] + pl[2] * s[6] + pl[3];
            wall = a / (a - b) * (back + 60) - 2;
        }
        g_rBlocked = back > wall + 1, memcpy(g_rEye, eye, 12), memcpy(g_rCam, cam, 48);
        StwNoteEye(cam + 12, back, wall, pl);
    }
}
static BYTE *g_her;
static void Her(void)  // a body of boxes; g_her marks its pixels
{
    static const float part[7][5] = { { 0, -330, 20, 55, 0 }, { 0, -270, 34, 125, 1 }, { -48, -262, 11, 115, 0 }, { 48, -262, 11, 115, 0 }, { -17, -150, 14, 72, 2 }, { 17, -150, 14, 72, 2 }, { 0, -160, 30, 40, 2 } };
    int i, k;
    for (i = 0; i < 7; ++i) {
        const float *p = part[i];
        const float c[3][3] = { { 0.86f, 0.66f, 0.55f }, { 0.86f, 0.87f, 0.85f }, { 0.3f, 0.36f, 0.52f } };
        const int m = (int)p[4];
        Quad q;
        const float y1 = i >= 4 && i < 6 ? 0.0f - 2 : p[1] + p[3];
        for (k = 0; k < 2; ++k) Wall(&q, p[0] - p[2], p[1], k ? 14.0f : -14.0f, p[0] + p[2], y1, k ? 14.0f : -14.0f, c[m][0], c[m][1], c[m][2], 3), DrawQuad(&q);
        Wall(&q, p[0] - p[2], p[1], -14, p[0] - p[2], y1, 14, c[m][0] * 0.7f, c[m][1] * 0.7f, c[m][2] * 0.7f, 3), DrawQuad(&q);
        Wall(&q, p[0] + p[2], p[1], -14, p[0] + p[2], y1, 14, c[m][0] * 0.7f, c[m][1] * 0.7f, c[m][2] * 0.7f, 3), DrawQuad(&q);
    }
}
static DWORD g_rs0[256], g_tss0[8][32];
static int g_faint;  // v3.91.3 WALL: the late call comes, the parts have states of their own
static double Tall(void) { return g_pe == 1 ? 318 : 330; }
static void Clear(void)
{
    int i;
    for (i = 0; i < W * H; ++i) g_col[i][0] = 0.55f, g_col[i][1] = 0.62f, g_col[i][2] = 0.75f, g_z[i] = 0, g_st[i] = 0;  // (a bright clear: a hole shows)
    memset(g_rs, 0, sizeof g_rs), memset(g_tss, 0, sizeof g_tss);
    g_rs[7] = 1, g_rs[14] = 1, g_rs[23] = 7, g_rs[168] = 7, g_rs[22] = 2, g_rs[28] = 1, g_rs[9] = 2, g_rs[137] = 0, g_rs[53] = g_rs[54] = g_rs[55] = 1, g_rs[56] = 8, g_rs[58] = g_rs[59] = 0xFFFFFFFF;
    g_tss[0][1] = 4, g_tss[0][2] = 2, g_tss[0][4] = 4, g_tss[0][16] = 2, g_tss[1][1] = 1;
}
static void Pictures(void)  // as the game draws one: cleared, the lists, the props, her
{
    int i, bits = 0, refs[3], taken;
    Clear();
    g_calls[0] = g_calls[1] = g_badRegs = g_badStates = g_badTri = g_dips = 0;
    for (i = 0; i < g_partCount; ++i) {
        g_rs[14] = g_partQ[i].li != 1, g_rs[27] = g_partQ[i].li == 1, g_partQ[i].draws = 0;
        memcpy(g_rs0, g_rs, sizeof g_rs), memcpy(g_tss0, g_tss, sizeof g_tss);
        if (g_faint) g_rs[22] = 1 + i % 3, g_rs[34] = 0x10203 * i, g_rs[15] = g_partQ[i].q[0].alpha > 1, g_rs[25] = 7, g_rs[24] = 128, g_rs[19] = 5, g_rs[20] = 6, memcpy(g_rs0, g_rs, sizeof g_rs);
        refs[0] = g_faint ? g_oldTex.ref : 1, refs[1] = g_faint ? g_vbRef : 1, refs[2] = g_faint ? g_partIb.ref : 1, taken = g_stl.n;
        g_curTex = &g_oldTex, g_oldTex.ref = refs[0], g_vbRef = refs[1], g_partIb.ref = refs[2];
        DrawMap(PartAt(i), g_partQ[i].lit);
        T(!memcmp(g_rs0, g_rs, sizeof g_rs) && !memcmp(g_tss0, g_tss, sizeof g_tss), "part %d: every state is back", i);
        T(g_curTex == &g_oldTex && g_curVb == &g_vb && g_strideNow == 24 && g_oldTex.ref - g_stl.n == refs[0] - taken && g_vbRef - g_stl.n == refs[1] - taken && g_vs == 77 && g_ps == g_gamePs, "part %d: texture, stream, shaders, references", i);
        T(g_curIb == &g_partIb && !g_base && g_partIb.ref >= min(refs[2], 1) && g_partIb.ref <= refs[2] + max(g_stl.n - taken, 0) && !g_partIb.locks && !g_vbLocks, "part %d: the game's indices are back", i);
        T(g_retA == (g_partQ[i].lit ? 0xAAAA0001u : 0xAAAA0000u) && !g_espDiff, "part %d: what the function leaves (%lX, stack %ld)", i, g_retA, g_espDiff);
    }
    g_rs[14] = 1, g_rs[27] = 0, g_rs[15] = 0;
    Her();
    for (i = 0; i < W * H; ++i) bits |= g_st[i];
    T(!bits, "the stencil is as the game left it");
    T(!g_badRegs && !g_badStates && !g_badTri, "registers %d, states at a draw %d, triangles %d", g_badRegs, g_badStates, g_badTri);
}
static void Frame(void) { Pictures(), ++g_fxFrame, g_clock += 16667; }
static float (*g_ref)[3], *g_refZ;
static void HerAlone(void) { int i; for (i = 0; i < W * H; ++i) g_z[i] = 0, g_col[i][0] = -1; memset(g_rs, 0, sizeof g_rs); g_rs[7] = g_rs[14] = 1, g_rs[23] = 7, g_rs[168] = 7; Her(); for (i = 0; i < W * H; ++i) g_her[i] = g_col[i][0] >= 0; }
static void Own(void)  // the game's own picture of this camera (as dof.inc's redraw: every part passes whole) -> g_ref
{
    g_dofHfGameHeld = 1, Pictures(), g_dofHfGameHeld = 0;
    memcpy(g_ref, g_col, PIX * 12), memcpy(g_refZ, g_z, PIX * 4);
}
static float (*g_new)[3];
static int Eq(const float *a, const float *b) { return a[0] == b[0] && a[1] == b[1] && a[2] == b[2]; }
#ifndef STW_BASE
static int spotFaces, spotGone, spotOff, spotLow, spotThings, spotThingGone;  // v4.1.0 SPOTS
static int LevelOf(int i, int k)  // how far face k of part i is gone, from the groups alone
{
    float lo[3], hi[3];
    const StwPart *const q = StwPartOf(PartAt(i));
    int g, l, j, big = 0;
    if (!g_stwF.act) return 0;
    if (!q) return StwEff(StwThingLevel(PartAt(i), lo, hi BIG));
    g = g_stwWorld.of[q->first + 2 * k], l = StwEff(ShowLevel(&g_stwShow, g_stwWorld.grp, g));
    for (j = 0; j < q->runs && l && l < 255; ++j) { const int m = StwEff(ShowLevel(&g_stwShow, g_stwWorld.grp, q->run[j].group)); if (m >> 4 == l >> 4 && m != 255) return m; }
    return l;
}
static int RefPaint(void)  // the whole picture once more from the groups' levels alone -> g_col; how many faces are neither there nor gone
{
    int i, k, x, y, half = 0;
    Clear();
    for (i = 0; i < g_partCount; ++i) {
        g_rs[14] = g_partQ[i].li != 1, g_rs[27] = g_partQ[i].li == 1;
        for (k = 0; k < g_partQ[i].n; ++k) {
            const int l = LevelOf(i, k);
            if (l == 255) continue;
            if (l) {
                ++half;
                for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) g_st[y * W + x] = l + StwThreshold(x & 7, y & 7) >= 255 ? 0x80 : 0;
                g_rs[52] = 1, g_rs[56] = 6, g_rs[57] = g_rs[58] = 0x80;
            }
            DrawQuad(&g_partQ[i].q[k]);
            g_rs[52] = 0, g_rs[56] = 8, g_rs[57] = 0, g_rs[58] = 0xFFFFFFFF;
        }
    }
    g_rs[14] = 1, g_rs[27] = 0, memset(g_st, 0, W * H);
    Her();
    return half;
}
#endif
// ---- what is true of a pixel, from the scene's surfaces alone: which ones lie on its line, and which of them she sees (from her head, chest or hips)
static double Hit(const Quad *q, const double *p, const double *d)  // how far along p + t d; 0 = past it
{
    double e[3], f[3], n[3], x[3], t, a, b, l, h;
    int k;
    for (k = 0; k < 3; ++k) e[k] = q->p[1][k] - q->p[0][k], f[k] = q->p[3][k] - q->p[0][k];
    n[0] = e[1] * f[2] - e[2] * f[1], n[1] = e[2] * f[0] - e[0] * f[2], n[2] = e[0] * f[1] - e[1] * f[0];
    a = n[0] * d[0] + n[1] * d[1] + n[2] * d[2];
    if (fabs(a) < 1e-9) return 0;
    for (t = 0, k = 0; k < 3; ++k) t += n[k] * (q->p[0][k] - p[k]);
    t /= a;
    for (a = b = l = h = 0, k = 0; k < 3; ++k) x[k] = p[k] + d[k] * t - q->p[0][k], a += x[k] * e[k], b += x[k] * f[k], l += e[k] * e[k], h += f[k] * f[k];
    return a >= 0 && b >= 0 && a <= l && b <= h ? t : 0;
}
static int SheSees(const double *x)
{
    static const double kY[3] = { -280, -190, -95 };
    int i, j, k;
    for (j = 0; j < 3; ++j) {
        const double p[3] = { 0, kY[j], 0 }, d[3] = { x[0], x[1] - kY[j], x[2] };
        int hid = 0;
        for (i = 0; i < g_partCount && !hid; ++i) for (k = 0; k < g_partQ[i].n && !hid; ++k) { const double t = Hit(&g_partQ[i].q[k], p, d); hid = t > 1e-6 && t < 0.9995; }
        if (!hid) return 1;
    }
    return 0;
}
typedef struct { double her, wrong, gone; int partly, left, which; } Truth;  // partly: objects of which a piece is gone and a piece stands; left: the object with the most of both; shares: of her that is seen; of the picture where something is gone that she sees from this side; where nothing is left
static Truth Look(void)  // the picture just drawn (colour and depth), against that
{
    static float z[PIX];
    static int s_there[64], s_gone[64];
    Truth o = { 0 };
    int x, y, i, k, all = 0, her = 0, seen = 0, wrong = 0, gone = 0;
    memcpy(z, g_z, sizeof z), memcpy(g_new, g_col, PIX * 12);
    memset(s_there, 0, sizeof s_there), memset(s_gone, 0, sizeof s_gone);
    HerAlone();
    for (i = 0; i < W * H; ++i) her += g_her[i], seen += g_her[i] && fabsf(g_z[i] - z[i]) < 1e-6f;
    Own();
    for (y = 1; y < H; y += 3) for (x = 1; x < W; x += 3) {
        const double px = (2.0 * x + 1) / W - 1, py = 1 - (2.0 * y + 1) / H;
        double d[3], p[3], t[32], done;
        int ob[32];
        int n2 = 0, at = y * W + x;
        ++all;
        for (k = 0; k < 3; ++k) p[k] = g_rEye[k], d[k] = g_rCam[8 + k] + g_rCam[k] * px * g_rTan[0] - g_rCam[4 + k] * py * g_rTan[1];
        if (g_her[at]) continue;
        for (i = 0; i < g_partCount; ++i) for (k = 0; k < g_partQ[i].n && n2 < 32; ++k) { const double q = Hit(&g_partQ[i].q[k], p, d); if (q > 10) ob[n2] = g_partQ[i].q[k].obj, t[n2++] = q; }
        for (i = 1; i < n2; ++i) for (k = i; k > 0 && t[k] < t[k - 1]; --k) { const double q = t[k]; const int w = ob[k]; t[k] = t[k - 1], t[k - 1] = q, ob[k] = ob[k - 1], ob[k - 1] = w; }
        // the picture's depth here: z / w = (600000 / w - 10) / 59990 (reversed)
        done = z[at] > 0 ? 600000.0 / (59990.0 * z[at] + 10.0) : 1e9;
        if (z[at] <= 0 && n2) ++gone;
        for (i = 0; i < n2 && t[i] < done * 1.0001 + 0.1; ++i) if (p[1] + d[1] * t[i] < -2) ++(t[i] < done * 0.9999 - 0.1 ? s_gone : s_there)[ob[i] & 63];
        for (i = 0; i < n2 && t[i] < done * 0.999 - 1; ++i) {  // these are gone
            double s[3];
            if (i && t[i] - t[i - 1] < 8) continue;
            for (k = 0; k < 3; ++k) s[k] = p[k] + d[k] * (t[i] - 3);
            if (SheSees(s)) { ++wrong; break; }
        }
    }
    o.her = her ? (double)seen / her : 1, o.wrong = (double)wrong / all, o.gone = (double)gone / all;
    for (i = 1; i < 64; ++i) if (min(s_there[i], s_gone[i]) > 2) ++o.partly, o.left = max(o.left, min(s_there[i], s_gone[i])), o.which = i;
    memcpy(g_col, g_new, PIX * 12);
    return o;
}
static void Shot(const char *dir, const char *name)
{
    char p[MAX_PATH];
    FILE *f;
    int i, k;
    sprintf(p, "%s\\%s.raw", dir, name), f = fopen(p, "wb");
    if (!f) { printf("cannot write %s\n", p); return; }
    fwrite(&W, 4, 1, f), fwrite(&H, 4, 1, f);
    for (i = 0; i < W * H; ++i) for (k = 0; k < 3; ++k) fputc((int)(min(1, max(0, g_col[i][k])) * 255 + 0.5f), f);
    fwrite(g_z, 4, W * H, f);
    fclose(f);
}
static void Settle(void) { int i; for (i = 0; i < 12; ++i) g_clock += 90000, Frame(); }  // over a second
static void Take(void) { memcpy(g_new, g_col, PIX * 12), Own(); }  // the picture just drawn against the game's own
static int Changed(void) { int i, k = 0; for (i = 0; i < W * H; ++i) k += !Eq(g_new[i], g_ref[i]); return k; }
static int Dark(void) { int i, k = 0; for (i = 0; i < W * H; ++i) k += g_new[i][0] < 0.07f && g_new[i][1] < 0.07f && g_new[i][2] < 0.07f; return k; }  // nothing in the scenes is that dark
static void Look2(const float *eye, const float *at) { Eye(eye, at, 16 / 9.0f), Eye(eye, at, 16 / 9.0f); }
static void Restart(void) { const int m = g_stwMode; g_stwMode = 0, StwTick(), g_stwMode = m, StwTick(), FORGET(), Pictures(), ++g_fxFrame; }  // (one picture: the room is copied; nothing has opened yet)

// the user's Subway room (v3.91.1): the wall behind her stands slantwise in the picture, a low slab juts out of it at her left, a crate and a pillar stand
// at the side, the far walls lie on both sides of the endless plane that v3.91.0 cut along
static void Subway(int side)
{
    const float s = (float)side;
    int i, k;
    static const float kC[2][6] = { { -330, -70, -230, -40, 0, -90 }, { 60, -150, -260, 150, 0, -110 } };  // the slab; a crate behind the wall line
    g_partCount = g_boxN = 0;
    i = NewPart(0, 0, 2), Wall(g_partQ[i].q, -900, -420, -100, 900, -70, -100, 0.55f, 0.47f, 0.38f, 14), Wall(g_partQ[i].q + 1, -900, -420, -112, 900, 0, -112, 0.40f, 0.35f, 0.3f, 14), Obj(i, 0, 2, 1);
    i = NewPart(0, 1, 1), Wall(g_partQ[i].q, -900, -420, -900, -900, 0, 1500, 0.42f, 0.44f, 0.36f, 14);
    i = NewPart(0, 0, 1), Wall(g_partQ[i].q, 900, -420, -900, 900, 0, 1500, 0.42f, 0.44f, 0.36f, 14);
    i = NewPart(0, 1, 1), Wall(g_partQ[i].q, -900, -420, 1500, 900, 0, 1500, 0.5f, 0.42f, 0.36f, 14);
    i = NewPart(0, 0, 2), Flat(g_partQ[i].q, -900, -900, 900, 1500, 0, 0.36f, 0.34f, 0.31f, 16), Flat(g_partQ[i].q + 1, -900, -900, 900, 1500, -420, 0.26f, 0.26f, 0.24f, 16);
    for (k = 0; k < 2; ++k) {
        const float *const b = kC[k], x0 = b[0] * s, x1 = b[3] * s, c = 0.6f + 0.1f * k;
        i = NewPart(k ? -1 : 0, k, 5);  // (the crate is a thing)
        Wall(g_partQ[i].q, x0, b[1], b[2], x1, b[4], b[2], c, c * 0.8f, c * 0.6f, 3), Wall(g_partQ[i].q + 1, x0, b[1], b[5], x1, b[4], b[5], c, c * 0.8f, c * 0.6f, 3);
        Wall(g_partQ[i].q + 2, x0, b[1], b[2], x0, b[4], b[5], c * 0.9f, c * 0.7f, c * 0.5f, 3), Wall(g_partQ[i].q + 3, x1, b[1], b[2], x1, b[4], b[5], c * 0.9f, c * 0.7f, c * 0.5f, 3);
        Flat(g_partQ[i].q + 4, x0, b[2], x1, b[5], b[1], c, c * 0.9f, c * 0.7f, 3), Obj(i, 0, 5, 10 + k);
    }
    i = NewPart(0, 0, 4), Wall(g_partQ[i].q, 420 * s, -420, 150, 500 * s, 0, 150, 0.6f, 0.6f, 0.55f, 6), Wall(g_partQ[i].q + 1, 420 * s, -420, 230, 500 * s, 0, 230, 0.6f, 0.6f, 0.55f, 6);
    Wall(g_partQ[i].q + 2, 420 * s, -420, 150, 420 * s, 0, 230, 0.55f, 0.55f, 0.5f, 6), Wall(g_partQ[i].q + 3, 500 * s, -420, 150, 500 * s, 0, 230, 0.55f, 0.55f, 0.5f, 6);
    Lists();
    Solid(-3000, -2000, -112, 3000, 300, -100);
}
// the gates of the user's reports; (p), (c), (d), (h) and (i) fail on v3.91.1's walls.inc
static int g_drawn;
static void Gates(void)
{
    static const float at[3] = { 0, -230, 60 };
    int i, k, z, c, worst, dark;
    g_stwMode = STW_WIDE, g_look = 0, g_dofPlay = 0, StwTick();
    // (p) the user's picture: a wide pillar before a part of her. At rest it is gone as a whole, with the rail on it, or there as a whole; the crate and
    // the other pillar beside stand; from every place of a slow walk round it
    {
        int partly = 0, left = 0, others = 0;
        double least = 1;
        Pillar(), Restart();
        for (z = 0; z < 8; ++z) {
            const float e[3] = { -60.0f + 40 * z, -300, -520 }, a2[3] = { 30, -230, 60 };
            Truth o;
            Look2(e, a2), Settle(), o = Look(), partly += o.partly, left = max(left, o.left), least = min(least, o.her);
            for (i = 0; i < W * H; ++i) g_her[i] = 0;
            Take();
            for (i = P_FAR + 1; i < g_partCount; ++i) others += !g_partQ[i].draws;
        }
        T(!partly, "(p) at rest %d times an object is cut in pieces (%d samples of its smaller piece)", partly, left);
        T(least > 0.985, "(p) %.1f%% of her is seen", 100 * least);
        (void)others;
    }
    // (a) 60 parts before her, a slow walk of the camera: she is seen whole in every picture
    {
        double least = 1;
        Tiles(), Restart();
        { const float e[3] = { 0, -330, -330 }; Look2(e, at), Settle(); }
        for (z = 0; z < 40; ++z) {
            const float e[3] = { -30.0f + z, -330, -330 - 0.5f * z };
            Truth o;
            Eye(e, at, 16 / 9.0f), Frame(), o = Look(), least = min(least, o.her);
        }
        T(least > 0.985, "(a) in one of 40 pictures only %.1f%% of her is seen", 100 * least);
    }
    // (b) the eye goes back through the wall: nothing near-black; at rest nothing is in pieces
    // (e) while it is still before the wall, she in plain sight: nothing changes at all
    Scene(0), Restart();
    for (worst = dark = c = 0, z = 60; z < 420; z += 6) {
        const float e[3] = { 30, -320, (float)-z };
        Eye(e, at, 16 / 9.0f), Frame(), Take(), dark = max(dark, Dark());
        if (z < 94) c = max(c, Changed());
        if (!(z % 60)) Settle(), worst += Look().partly;
    }
    T(!worst && !dark, "(b) %d objects in pieces on the way through the wall, %d near-black", worst, dark);
    T(!c, "(e) up to %d pixels changed before the wall was reached", c);
    // (c) the wall is gone from corner to corner, with its board, its back, its stain and its door, and nothing else: the picture is the game's own
    // of the room without them (so no pixel is painted by us)
    {
        const float e[3] = { 40, -330, -330 };
        Scene(0), Restart(), Look2(e, at), Settle(), Take(), k = Changed();
        for (z = 0; z < 4; ++z) for (i = 0; i < 4; ++i) for (c = 0; c < 3; ++c) if (z != 2) g_partQ[P_BACK].q[z].p[i][c] = -9000;
        for (i = 0; i < 4; ++i) for (c = 0; c < 3; ++c) g_partQ[P_DECAL].q[0].p[i][c] = g_partQ[P_DOOR].q[0].p[i][c] = -9000;
        Own();
        T(k > 5000 && !Changed(), "(c) %d pixels opened, %d are not the room without that wall", k, Changed());
    }
    // (d) objects round her, the camera in something solid that has no picture: no dark place, nothing in pieces, what hides nothing stays
    {
        const float e[3] = { 30, -330, -330 };
        Truth o;
        Things(), Restart(), Look2(e, at), Settle(), o = Look(), Take();
        T(!Dark() && !o.partly && o.her > 0.985 && o.wrong < 0.02, "(d) %d near-black pixels, %d objects in pieces, %.1f%% of her, %.1f%% wrongly gone", Dark(), o.partly, 100 * o.her, 100 * o.wrong);
    }
    // (e) a free corridor behind her, the eye from 200 before the back wall up to it, and 13 before a side wall: nothing changes
    for (k = 0; k < 2; ++k) {
        const int side = k ? 1 : -1;
        Corridor(side, -560), Restart();
        for (worst = 0, z = 200; z >= 0; z -= 8) {
            const float e[3] = { 60.0f * side, -330, -547.0f + z }, a2[3] = { 40.0f * side, -260, 300 };
            Eye(e, a2, 16 / 9.0f), Frame(), Take(), worst = max(worst, Changed());
        }
        T(!worst, "(e) %d pixels changed before the back wall", worst);
        for (worst = 0, z = 200; z >= 0; z -= 8) {
            const float e[3] = { (247.0f - z) * side, -330, -330 }, a2[3] = { (247.0f - z) * side * 0.9f, -260, 300 };
            Eye(e, a2, 16 / 9.0f), Frame(), Take(), worst = max(worst, Changed());
        }
        T(!worst, "(e) %d pixels changed before the side wall", worst);
    }
    // (f) the user's two pictures of v3.90, and v3.91.0's fault: every wall stands
    for (k = 0; k < 2; ++k) {
        const int side = k ? -1 : 1;
        const float e[3] = { 243.0f * side, -300, -330 }, a2[3] = { 170.0f * side, -250, 300 };
        Corridor(side, -900), Restart(), Look2(e, a2), Settle(), Take();
        T(!Changed() && !Dark(), "(f) picture %d: %d pixels of the walls are gone, %d are near-black", k + 1, Changed(), Dark());
    }
    // (h) the user's report on v3.91.0: slantwise views in a Subway room, both sides, three ways round: she is seen whole, no wall that she sees from this
    // side is gone; and all that 0.13 s after the wall came between
    for (k = 0; k < 6; ++k) {
        static const float kE[3][3] = { { 250, -330, -330 }, { 60, -300, -420 }, { 340, -300, -200 } };
        const int side = k & 1 ? -1 : 1;
        const float *const q = kE[k / 2], e[3] = { q[0] * side, q[1], q[2] }, a2[3] = { 40.0f * side, -220, 60 }, a3[3] = { 40.0f * side, -220, 0 }, in[3] = { 30.0f * side, -300, -80 };
        Truth o, p;
        Subway(side), Restart(), Look2(in, a3), Settle(), Look2(e, a2);
        for (i = 0; i < 8; ++i) Frame();
        o = Look(), Settle(), p = Look();
        T(o.her > 0.95, "(h) view %d: 0.13 s after the wall came between %.1f%% of her is seen", k, 100 * o.her);
        T(p.her > 0.985, "(h) view %d: %.1f%% of her is seen", k, 100 * p.her);
        T(p.wrong < 0.01 && !p.partly, "(h) view %d: %.1f%% of the picture lacks a surface that she sees, %d objects are in pieces (the last one %d: %d samples)", k, 100 * p.wrong, p.partly, p.which, p.left);
    }
    // (i) a door behind her in the wall, and a crate before her in the open: things with a place of their own hide her, too
    {
        const float e[3] = { 140, -300, -330 }, e2[3] = { 20, -200, -420 }, a2[3] = { 20, -160, 0 };
        Truth o, p;
        Scene(0), Restart(), Look2(e, at), Settle(), o = Look();
        Subway(1), g_partQ[0].n = 0, Lists(), g_boxN = 0;
        for (i = 0; i < 5; ++i) for (c = 0; c < 4; ++c) g_partQ[6].q[i].p[c][0] -= 90, g_partQ[6].q[i].p[c][1] *= 1.6f;
        Lists(), Restart(), Look2(e2, a2), Settle(), g_drawn = g_partQ[6].draws, p = Look();
        T(o.her > 0.985 && p.her > 0.985 && !o.partly && !p.partly, "(i) behind a door %.1f%% of her is seen, behind a crate %.1f%%; %d and %d in pieces (%d: %d; drawn %d times)", 100 * o.her, 100 * p.her, o.partly, p.partly, p.which, p.left, g_drawn);
    }
}
#ifndef STW_BASE
static int Groups(void) { int i, k = 0; for (i = 0; i < g_stwShow.n; ++i) k += g_stwShow.one[i].share > 0; return k; }
static float Share(void) { float s = 0; int i; for (i = 0; i < g_stwShow.n; ++i) s = max(s, g_stwShow.one[i].share); return s; }
static int Same(void) { int i, off = 0; memcpy(g_new, g_col, PIX * 12), RefPaint(); for (i = 0; i < W * H; ++i) off += !Eq(g_col[i], g_new[i]); return off; }  // pixels of the picture just drawn that are not the groups'
// A finer copy of a part's mesh as the Darkness makes one (each triangle in four, a strip): the list from it has every piece in the right group, the right way round
static void Fine(void)
{
    static float vx[400][6];
    static WORD ix[2000];
    StwPart *q;
    StwSplit s;
    const float (*ov)[6];
    int nv = 0, ni = 0, i, k, t, wrong = 0;
    double area[2][8] = { 0 };
    static struct Ib ib;
    Scene(0), Restart(), Settle(), q = StwPartOf(PartAt(P_BACK));
    T(q && q->runs > 1, "the back wall's part has more than one group"); if (!q) return;
    ov = (const float (*)[6])(g_data + g_partQ[P_BACK].mesh + 0x200);
    for (i = 0; i < g_partQ[P_BACK].n; ++i) for (t = 0; t < 2; ++t) {
        static const int kT[2][3] = { { 0, 1, 2 }, { 2, 1, 3 } }, kF[4][3] = { { 0, 3, 5 }, { 3, 1, 4 }, { 5, 4, 2 }, { 3, 4, 5 } };
        const int v = nv;
        for (k = 0; k < 6; ++k, ++nv) { int x; for (x = 0; x < 3; ++x) vx[nv][x] = k < 3 ? ov[4 * i + kT[t][k]][x] : (ov[4 * i + kT[t][k - 3]][x] + ov[4 * i + kT[t][(k - 2) % 3]][x]) / 2; }
        for (k = 0; k < 4; ++k) {
            const int a = v + kF[k][0], b = v + kF[k][1], c = v + kF[k][2];
            if (ni) ix[ni] = ix[ni - 1], ++ni, ix[ni++] = (WORD)a;
            if (ni & 1) ix[ni++] = (WORD)a;
            ix[ni++] = (WORD)a, ix[ni++] = (WORD)b, ix[ni++] = (WORD)c;
        }
    }
    ib = g_partIb, ib.px = ix, ib.size = 2 * ni, ib.ref = 1, g_curIb = &ib, g_curVb = &g_vb, g_strideNow = 24, g_vbData = (BYTE *)vx, g_vbSize = 24 * nv, g_vbRef = 1, g_base = 0, memset(&s, 0, sizeof s);
    T(StwSplitMake(DEV, q, &s, nv, ni) && ib.ref == 1 && !ib.locks && !g_vbLocks && g_vbRef == 1, "a list from the finer copy, everything given back");
    if (s.state == 1) {
        const WORD *const w = ((struct Ib *)s.ib)->px;
        for (t = 0; t < 2; ++t) for (k = 0; k < q->runs && k < 8; ++k) {
            const StwRun *const r = t ? &s.run[k] : &q->s[0].run[k];
            const WORD *const x = t ? w : ((struct Ib *)q->s[0].ib)->px;
            for (i = r->at; i < r->at + r->n; ++i) {
                const float *a = t ? vx[x[3 * i]] : ov[x[3 * i]], *b = t ? vx[x[3 * i + 1]] : ov[x[3 * i + 1]], *c = t ? vx[x[3 * i + 2]] : ov[x[3 * i + 2]];
                SeeTri o; float n1[3];
                SeeTriSet(&o, a, b, c), SeeNormal(&o, n1), area[t][k] += n1[0] + 3 * n1[1] + 5 * n1[2];
            }
        }
        for (k = 0; k < q->runs && k < 8; ++k) wrong += fabs(area[0][k] - area[1][k]) > 1 || s.run[k].group != q->s[0].run[k].group;
        T(!wrong, "%d groups of the finer copy are not the same surface", wrong);
        StwSplitFree(&s);
    }
    vx[7][2] -= 40, T(!StwSplitMake(DEV, q, &s, nv, ni) && !ib.locks && !g_vbLocks && ib.ref == 1, "a mesh that is not a copy of the part: no list"), StwSplitFree(&s), g_curIb = &g_partIb;
}
#endif

#ifndef STW_BASE
#include "walls_faint_cases.h"  // v3.91.3 WALL
#endif
static LONG WINAPI Boom(EXCEPTION_POINTERS *e)
{
    printf("CRASH %08lX at %p (data %08lX), ebx %08lX esp %08lX, last log: %s\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress,
           (DWORD)e->ExceptionRecord->ExceptionInformation[1], e->ContextRecord->Ebx, e->ContextRecord->Esp, g_last);
    fflush(stdout);
    ExitProcess(3);
}
int main(int argc, char **argv)
{
    static const float at[3] = { 0, -230, 60 }, eyeOut[3] = { 40, -330, -330 };
    static const BYTE kDraw[9] = { 0x55, 0x8B, 0xEC, 0x53, 0x8B, 0x5D, 0x08, 0x56, 0x57 };
    static const BYTE kCall0[5] = { 0xE8, 0x6D, 0xFC, 0xFF, 0xFF }, kCall1[5] = { 0xE8, 0xB6, 0xFD, 0xFF, 0xFF }, kDip0[6] = { 0xFF, 0x91, 0x1C, 1 }, kDip1[6] = { 0xFF, 0x92, 0x1C, 1 };
    static void *s_ibVt[13];
    DWORD old;
    int i, k;
    SetUnhandledExceptionFilter(Boom);
    g_col = malloc(PIX * 12), g_ref = malloc(PIX * 12), g_z = malloc(PIX * 4), g_refZ = malloc(PIX * 4), g_st = malloc(PIX), g_her = malloc(PIX), g_new = malloc(PIX * 12);
    if (!g_col || !g_ref || !g_z || !g_refZ || !g_st || !g_her || !g_new || (ULONG_PTR)g_arena > 0x400000 || (ULONG_PTR)g_arena + sizeof g_arena < 0x139A000) {
        printf("the stand-in's memory is not where the game's is (%p)\n", (void *)g_arena);
        return 2;
    }
    VirtualProtect((void *)0x400000, 0x1000000, PAGE_EXECUTE_READWRITE, &old);
    g_data = (BYTE *)(ULONG_PTR)0x1310000;  // (its meshes: 0x1318000 on)
    // the drawer: push ebp / mov ebp, esp / push ebx / mov ebx, [ebp+8] / push esi / push edi / mov esi, mark / mov edi, ebx / cmp [ebp+C], 0 / jne lit / jmp 42490E
    {
        static const BYTE body[] = { 0xBE, 0x78, 0x56, 0x34, 0x12, 0x8B, 0xFB, 0x83, 0x7D, 0x0C, 0x00 }, lit[] = { 0x68, 0x77, 0x77, 0x77, 0x77, 0xEB, 0x0E },
                          skip[] = { 0xEB, 0x05 }, end[] = { 0x5F, 0x5E, 0x5B, 0x5D, 0xC3 };
        BYTE b[6] = { 0x0F, 0x85 };
        DWORD r = 0x424900 - (0x424844 + 6);
        Put(0x424830, kDraw, 9), Put(0x424839, body, sizeof body), memcpy(b + 2, &r, 4), Put(0x424844, b, 6), Jmp(0x42484A, (void *)0x42490E);
        Put(0x424900, lit, sizeof lit), Put(0x42490E, kCall0, 5), Put(0x424913, skip, 2), Put(0x424915, kCall1, 5), Put(0x42491A, end, 5);
        Jmp(0x424580, Target0), Jmp(0x4246D0, Target1), Put(0x4246A2, kDip0, 6), Jmp(0x4246A8, Tail0), Put(0x4247E6, kDip1, 6), Jmp(0x4247EC, Tail1);
    }
    // the collision's three: the real first bytes, then our function (what the bytes did is undone first)
    {
        static const BYTE line[] = { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x83, 0xEC, 0x24, 0x53, 0x56, 0x57, 0x5F, 0x5E, 0x5B, 0x8B, 0xE5, 0x5D };
        static const BYTE in[] = { 0xA1, 0x78, 0x6D, 0x2F, 0x01, 0x85, 0xC0, 0x75, 0x01, 0xC3, 0x8B, 0x4C, 0x24, 0x04 };
        static const BYTE has[] = { 0x8B, 0x0D, 0x78, 0x6D, 0x2F, 0x01, 0x33, 0xC0, 0x85, 0xC9, 0x0F, 0x95, 0xC0, 0xC3 };
        static const BYTE door[] = { 0x55, 0x8B, 0xEC, 0xA1, 0x90, 0x5A, 0xFD, 0x00, 0x5D };
        Wrap(0x561CD0, line, sizeof line, NULL), Jmp(0x561CD0 + sizeof line, (void *)FLine);
        Wrap(0x561CB0, in, sizeof in, NULL), Jmp(0x561CB0 + sizeof in, (void *)FSolid);
        Wrap(0x561CA0, has, sizeof has, NULL), (void)FHas;
        Wrap(0x4FA040, door, sizeof door, NULL), Jmp(0x4FA040 + sizeof door, (void *)FDoorN);
        Wrap(0x4FA070, door, sizeof door, NULL), Jmp(0x4FA070 + sizeof door, (void *)FDoor);
        M(0x12F6D78) = 1, M(0x12F6D74) = 1, M(0x12F6D70) = 0x1234;
    }
    g_devVt[3] = DCoop, g_devVt[7] = DCaps, g_devVt[20] = DCreateTex, g_devVt[33] = DGetDs, g_devVt[41] = DGetVp, g_devVt[48] = DSetClip, g_devVt[49] = DGetClip, g_devVt[50] = DSetRs, g_devVt[51] = DGetRs;
    g_devVt[60] = DGetTex, g_devVt[61] = DSetTex, g_devVt[62] = DGetTss, g_devVt[63] = DSetTss, g_devVt[72] = DDrawUp, g_devVt[76] = DSetVs, g_devVt[77] = DGetVs;
    g_devVt[83] = DSetStream, g_devVt[84] = DGetStream, g_devVt[88] = DSetPs, g_devVt[89] = DGetPs;
    g_texVt[2] = TexRel, g_texVt[16] = TexLock, g_texVt[17] = TexUnlock, g_vbVt[2] = VbRel, g_vbVt[11] = VbLock, g_vbVt[12] = VbUnlock, s_ibVt[2] = IbRel, s_ibVt[11] = IbLock, s_ibVt[12] = IbUnlock, g_partIb.vt = s_ibVt, g_partIb.ref = 1,
    g_devVt[26] = DMakeDs, g_devVt[31] = DSetRt, g_devVt[32] = DGetRt, g_devVt[36] = DClear, g_devVt[40] = DSetVp, g_devVt[79] = DSetC, g_devVt[80] = DGetC;
    g_layVt[1] = LayAdd, g_layVt[2] = LayRel, g_layVt[8] = DsDesc, g_layVt[15] = LaySurf, g_main.vt = g_layVt, g_main.ref = 1;
    g_layCol = malloc(PIX * 12), g_layZ = malloc(PIX * 4), g_layA = malloc(PIX * 4), g_laySt = calloc(PIX, 1);
    g_devVt[24] = DMakeIb, g_devVt[71] = DDip, g_devVt[85] = DSetIdx, g_devVt[86] = DGetIdx, g_dsVt[2] = NoRel, g_dsVt[8] = DsDesc;
    g_devObj.vt = g_devVt, g_dev = &g_devObj, g_oldTex.vt = g_texVt, g_vb.vt = g_vbVt, g_ds.vt = g_dsVt;
    // her place and bones, the room
    M(0xFD5A90) = 2, M(0xFD5A94) = 5, M(0xFD6C5C) = (DWORD)(ULONG_PTR)g_data, M(0xFD6C70) = 0;
    MF(0x10A0F60)[0] = MF(0x10A0F60)[1] = MF(0x10A0F60)[2] = 0;  // (0x10A1B70, where she stands, is 0 too)
    for (i = 0; i < 25; ++i) memcpy(&g_bones[i][12], kBone[i % 14], 12);
    M(0x10A0F20 + 0x1B0) = 0x1398000, M(0x1398000 + 0xC0) = (DWORD)(ULONG_PTR)g_bones, M(0x1398000 + 0xE0) = 0x1399000, M(0x1399000 + 0x14) = 25;
    g_cam.on = 1;

    if (argc > 2 && !strcmp(argv[1], "still")) {  // the pictures of the sheet (built with /DSTW_BASE: v3.90's)
        static const struct { const char *name; int scene; float e[3], at[3]; } kS[9] = {
            { "wall", 0, { 40, -330, -330 }, { 0, -230, 60 } }, { "corridor", 1, { 60, -330, -440 }, { 30, -250, 300 } }, { "things", 2, { 30, -330, -330 }, { 0, -230, 60 } }, { "corner", 0, { 330, -330, -330 }, { 300, -230, 60 } },
            { "user1", 3, { 243, -300, -330 }, { 170, -250, 300 } }, { "user2", 4, { -243, -300, -330 }, { -170, -250, 300 } }, { "before", 0, { 40, -330, -85 }, { 0, -230, 60 } }, { "pillar", 5, { 0, -300, -300 }, { 0, -230, 60 } }, { "wood", 6, { 60, -300, -520 }, { 30, -230, 60 } } };
        static const struct { const char *name; int look, dof; } kV[7] = { { "plain", HBT_STOCK, 0 }, { "thermal", HBT_THERMAL, 0 }, { "spirit", HBT_SPIRIT, 0 }, { "nv", HBT_NV, 0 }, { "mono", HBT_MONO, 0 }, { "sketch", HBT_SKETCH, 0 }, { "dof", HBT_STOCK, 1 } };
        char s[64];
        W = 960, H = 540;
        for (k = 0; k < 9; ++k) {
            const int c = kS[k].scene;
            if (c == 0 || c == 5) Scene(c == 5); else if (c == 1) Corridor(1, -200); else if (c == 2) Things(); else if (c == 6) Pillar(); else Corridor(c == 3 ? 1 : -1, -900);
            g_stwMode = STW_WIDE, g_look = g_dofPlay = 0, Restart(), Look2(kS[k].e, kS[k].at), Settle(), Shot(argv[2], kS[k].name), Take(), sprintf(s, "%s_own", kS[k].name), Shot(argv[2], s);
#ifndef STW_BASE
            RefPaint(), sprintf(s, "%s_rule", kS[k].name), Shot(argv[2], s);
            if (!k) for (g_stwMode = STW_SMALL, Restart(), Settle(), Shot(argv[2], "small"), g_stwMode = STW_WIDE, i = 1; i < 7; ++i) g_look = kV[i].look, g_dofPlay = kV[i].dof, Restart(), Settle(), sprintf(s, "look_%s", kV[i].name), Shot(argv[2], s);
#endif
        }
        printf("stills written, %d failed\n", bad);
        return bad != 0;
    }
#ifndef STW_BASE
    if (argc > 1 && !strcmp(argv[1], "faint")) {
        Faint();
        printf("walls_host_test, the faint layer alone: %d checks, %d failed: %s\n", n, bad, bad ? "FAILED" : "PASSED");
        return bad != 0;
    }
    if (argc > 2 && !strcmp(argv[1], "faintpics")) return FaintPics(argv[2]);
#endif
    if (argc > 1 && !strcmp(argv[1], "gates")) {
        Gates();
        printf("walls_host_test, the gates alone: %d checks, %d failed: %s\n", n, bad, bad ? "FAILED" : "PASSED");
        return bad != 0;
    }
#ifndef STW_BASE
    // ---- the start value: a new key, Wide for everybody, one log line says so
    StwReadIni(1);
    T(g_stwMode == STW_WIDE && strstr(g_all, "See Through Walls is new and starts at Wide for everybody"), "the start value and its line");
    g_all[0] = 0, StwReadIni(1);
    T(!g_all[0], "said once: the key is there now");
    strcpy(g_ini, "off"), StwReadIni(0);
    T(g_stwMode == STW_OFF, "an outside edit is read again");

    // ---- Off: the game's bytes, the game's picture
    Scene(0), Look2(eyeOut, at), HerAlone();
    StwTick();
    T(!g_stwIn && StwSiteStock(0) && StwSiteStock(1) && !g_pokes, "Off writes nothing");
    T(StwCamMode() == STW_OFF, "Off: the old camera rule");
    g_draws = 0, Frame(), memcpy(g_new, g_col, PIX * 12), i = g_dips, Own();
    T(!g_draws && i == g_partCount && !memcmp(g_new, g_ref, W * H * 12), "Off: one draw a part, the game's picture");
    // ---- Small and Wide, the eye behind the wall, under every look, Depth of Field, both bodies: the groups' picture, pixel for pixel
    for (k = STW_SMALL; k <= STW_WIDE; ++k) {
        int look;
        for (look = 0; look < HBT_N + 2; ++look) {
            Truth o;
            int off;
            g_look = look < HBT_N ? look : 0, g_dofPlay = look == HBT_N, g_pe = look == HBT_N + 1 ? 0 : 1, g_stwMode = k, StwTick();
            T(g_stwIn && StwSiteOurs(0) && StwSiteOurs(1) && StwOuterStock(0) && StwOuterStock(1), "our calls are in");
            T(StwCamMode() == STW_OFF || look || k == STW_WIDE, "the eye keeps the old rule until a picture has shown that it works");
            if (look) Frame(), Frame(); else Settle();
            g_draws = 0, Frame();
            T(StwCamMode() == k && g_stwF.act && g_stwF.blocked, "it acts");
            T(!g_texN || g_texN == 1, "one small texture, once: %d", g_texN);
            T(g_partQ[P_BACK].draws == 1 && !g_partQ[P_DECAL].draws && !g_partQ[P_DOOR].draws && !g_draws, "at rest: one draw for what stays of the wall's part, none for the stain and the door, no pattern (%d, %d, %d, %d)", g_partQ[P_BACK].draws, g_partQ[P_DECAL].draws, g_partQ[P_DOOR].draws, g_draws);
            off = Same();
            T(!off, "mode %d look %d: %d pixels are not the groups'", k, look, off);
            Frame(), o = Look();
            T(o.her > 0.985 && !o.partly, "mode %d look %d: %.1f%% of her is seen, %d in pieces", k, look, 100 * o.her, o.partly);
        }
        g_dofPlay = 0, g_pe = 1, g_look = 0;
    }
    // ---- the gates of the user's report
    Gates();
    // ---- Small: only what hides her. The pillar beside her line of sight stands, and a wall beside her
    {
        const float e[3] = { -330, -300, -330 }, a2[3] = { -330, -230, 300 };
        g_stwMode = STW_SMALL, Pillar(), Restart(), Look2(e, a2), Settle(), Take(), T(!Changed(), "Small: %d pixels changed beside her", Changed());
        g_stwMode = STW_WIDE;
    }
    // ---- (g) the eye really past the back wall of the corridor, the pillars, things round her: the groups' picture, also while they come and go
    for (k = 0; k < 7; ++k) {
        static const float kE[7][3] = { { 60, -330, -440 }, { -60, -330, -440 }, { 0, -300, -300 }, { 330, -330, -330 }, { 30, -330, -330 }, { 200, -330, -380 }, { 60, -300, -520 } }, kA[7][3] = { { 30, -250, 300 }, { -30, -250, 300 }, { 0, -230, 60 }, { 300, -230, 60 }, { 0, -230, 60 }, { 150, -250, 300 }, { 30, -230, 60 } };
        int off = 0, half = 0, most = 0, look;
        for (look = 0; look < 2; ++look) {
            g_look = look ? HBT_SPIRIT : 0;
            if (k < 2 || k == 5) Corridor(k == 1 ? -1 : 1, -200); else if (k == 4) Things(); else if (k == 6) Pillar(); else Scene(k == 2);
            { const float in[3] = { 30, -330, -90 }; Look2(in, kA[k]), Restart(), Settle(), Look2(kE[k], kA[k]); }
            for (i = 0; i < 40; ++i) {
                if (i == 14) { const float in[3] = { 30, -330, k == 4 || k == 2 ? -100.0f : -150.0f }; Look2(in, kA[k]); }  // back: they come again
                g_clock += 6000, Frame(), memcpy(g_new, g_col, PIX * 12), most = max(most, Groups());
                {   // v4.1.0 SPOTS: a spot on this face is left out exactly while its group is not whole (LevelOf: what the picture shows)
                    int q, f;
                    --g_fxFrame;  // (asked while the picture is being drawn)
                    for (q = 0; q < g_partCount; ++q) if (StwPartOf(PartAt(q))) for (f = 0; 2 * f + 1 < StwPartOf(PartAt(q))->nt; ++f) {
                        const int two[2] = { 2 * f, 2 * f + 1 }, gone = StwTrisGone(PartAt(q), two, 2), lv = LevelOf(q, f);
                        ++spotFaces, spotGone += gone, spotOff += lv && !gone, spotLow += !lv && gone;  // (LevelOf gives its run's level, up to a step of 16 lower)
                    }
                    for (q = 0; q < g_partCount; ++q) if (!StwPartOf(PartAt(q))) {  // v4.4.0 LOOSE: paint on a thing goes with the thing
                        const int one[1] = { 0 }, gone = StwTrisGone(PartAt(q), one, 1);
                        ++spotThings, spotThingGone += gone, spotOff += gone != (LevelOf(q, 0) != 0);
                    }
                    ++g_fxFrame;
                }
                { const int h = RefPaint(); int j; T(!look || !h, "Spirit Vision: there or gone, no dots (%d)", h); if (!look) half += h; for (j = 0; j < W * H; ++j) off += !Eq(g_col[j], g_new[j]); }
            }
        }
        g_look = 0;
        T(most > 0 && half > 5 && !off, "(g) scene %d: %d pixels in 80 pictures are not the groups' (%d faces half way, at most %d groups)", k, off, half, most);
    }
    printf("  spots: %d of %d faces with a group that goes, %d of them on the first step\n", spotGone, spotFaces, spotLow);
    T(spotThings > 50 && spotThingGone > 5 && spotThingGone < spotThings, "paint on things: %d of %d gone", spotThingGone, spotThings);
    T(spotFaces > 1000 && spotGone > 50 && spotGone < spotFaces && !spotOff && spotLow < spotGone / 10, "StwTrisGone: %d of %d faces, %d wrong, %d on the first step", spotGone, spotFaces, spotOff, spotLow);
    // ---- as far after the same time at 30, 60 and 180 pictures a second; it stands still while nothing moves; it comes back, after a while
    {
        static const int fps[3] = { 30, 60, 180 };
        float w[3];
        int off = 0;
        for (k = 0; k < 3; ++k) {
            const float in[3] = { 30, -300, -90 };
            Scene(0), Look2(in, at), Restart(), Settle(), Look2(eyeOut, at);
            for (i = 0; i < fps[k] / 15; ++i) g_clock += 1000000 / fps[k] - 16667, Frame();
            w[k] = Share(), Settle(), T(Share() == 1, "gone");
        }
        T(w[1] > 0.4f && w[1] < 0.7f && fabsf(w[0] - w[1]) < 0.02f && fabsf(w[2] - w[1]) < 0.02f, "%.2f, %.2f, %.2f gone after a fifteenth of a second", w[0], w[1], w[2]);
        memcpy(g_new, g_col, PIX * 12);
        for (i = 0; i < 40; ++i) { int j; Frame(); for (j = 0; j < W * H; ++j) off += !Eq(g_new[j], g_col[j]); }
        T(!off, "nothing moves for 40 pictures: %d pixels change", off);
        {
            const float in[3] = { 30, -300, -90 };
            Look2(in, at);
            for (i = 0; i < 20; ++i) Frame();
            T(Share() == 1, "0.33 s in plain sight: still gone (no flicker at an edge)");
            Settle(), T(!g_stwShow.n && !g_stwF.act, "then it is there again");
        }
    }
    // ---- the finer copy of the Darkness
    Fine();
    // ---- the room's copy: only while the room stands; another room = another copy; a slice a picture; a room that cannot be read stays whole
    {
        const int triangles = 2 * 11;
        DWORD was;
        int j, held;
        Scene(0), Look2(eyeOut, at), Restart(), Settle();
        for (j = i = 0; i < g_partCount; ++i) if (g_partQ[i].li >= 0) j += 2 * g_partQ[i].n;
        T(g_stwWorld.state == STWW_READY && g_stwWorld.w.room.nt == j && j == triangles, "%d triangles of %d", g_stwWorld.w.room.nt, j);
        T(g_stwWorld.w.ni == 2 && g_stwWorld.mesh[0].m.nt == 2 && !g_stwWorld.space, "%d thing(s): the door and the item; the working space is given back", g_stwWorld.w.ni);
        g_stands = 0, Frame(), T(g_stwWorld.state == STWW_NONE && !g_stwF.act && g_dips == g_partCount && StwCamMode() == STW_WIDE, "a door: the copy is given back, everything is whole, the eye stays");
        for (held = i = 0; i < 64; ++i) held += g_ib[i].ref;
        T(!held, "%d index lists are not given back", held);
        g_stands = 1, Frame(), Settle(), T(g_stwWorld.state == STWW_READY && g_stwF.act, "the next room: again");
        M(0xFD5A94) = 6, Frame(), T(g_stwWorld.room == (2 << 16 | 6) && g_stwWorld.state == STWW_READY, "another number: another copy"), M(0xFD5A94) = 5, Settle();
        g_qpcStep = 2500, Restart(), g_stwWorld.sig ^= 1;  // every look at the clock costs 2.5 ms: a slice a picture
        for (i = 0; i < 90 && (!i || g_stwWorld.state != STWW_READY); ++i) Frame();
        T(i > 4 && i < 90 && g_stwWorld.state == STWW_READY, "made in %d pictures", i), g_qpcStep = 0, Settle(), T(g_stwF.act, "and it opens");
        was = *(DWORD *)g_data, *(DWORD *)g_data = 1, Frame(), Settle();
        T(g_stwWorld.state == STWW_NO && !g_stwF.act && StwCamMode() == STW_OFF && !g_stwFault, "no model there: whole, and the eye keeps in front of walls"), *(DWORD *)g_data = was, Settle(), T(g_stwF.act && StwCamMode() == STW_WIDE, "a model again: on again");
        // a part whose numbers cannot be, and one that points nowhere: left out, or a fault that is taken
        j = *(int *)(PartAt(P_FAR) + 8), *(int *)(PartAt(P_FAR) + 8) = -5, g_stwWorld.sig ^= 1, Settle(), T(g_stwF.act && g_stwWorld.w.room.nt == triangles - 2, "a part with impossible numbers is left out");
        *(int *)(PartAt(P_FAR) + 8) = 0x3F00000, g_stwWorld.sig ^= 1, g_all[0] = 0, Frame(), T(!g_stwF.act && !g_stwFault && g_stwIn && strstr(g_all, "1 of 10"), "a part that points nowhere: a fault, taken");
        for (i = 0; i < 12; ++i) Frame();
        T(g_stwFault && g_stwWorld.state == STWW_NONE, "off at the tenth"), *(int *)(PartAt(P_FAR) + 8) = j, g_stwFault = 0, StwTick(), Settle(), T(g_stwF.act && g_stwIn, "on again");
        // no index list to be had: the part whole, a line says so, nothing breaks
        g_ibFail = 1, g_stwWorld.sig ^= 1, g_all[0] = 0, Settle(), T(g_partQ[P_BACK].draws == 1 && !g_stwFault && g_stwF.act && strstr(g_all, "could not be sorted"), "no list: whole");
        g_ibFail = 0, g_stwWorld.sig ^= 1, Settle();
    }
    // ---- v3.91.3 WALL: the faint layer (above, the late call never came: v3.91.2's way, which stays as the way out)
    T(!g_stlOn && !g_layMade, "without the late call there is no layer");
    Faint();
    // ---- sight tests
    Scene(0), Look2(eyeOut, at), Settle();
    {
        int both;
        float seg[8] = { 0 };
        const float item[4] = { -90, -20, -60, 1 }, *w = StwSightFrom(eyeOut, &both);
        T(w != eyeOut && !both && w[2] > -100, "from the opening, z %.1f", w[2]);
        T(StwSightFrom(w, &both) == w, "its own answer is not moved again");
        memcpy(seg, w, 12), memcpy(seg + 4, item, 12), seg[3] = seg[7] = 1, memcpy(g_seg, seg, 32);
        T(!FLine(g_seg, g_pl), "an item in the room is in sight from there");
        T(StwSightFrom(at, &both) == at, "another place than the drawn eye: as ever");
    }
    // ---- too near: nothing goes, the eye stays free
    { const float e[3] = { 20, -200, -60 }; Scene(0), Look2(e, at), Settle(), T(!g_stwF.act && g_dips == g_partCount && StwCamMode() == STW_WIDE, "nearer than 90: nothing goes"); }
    // ---- not our picture: another camera, first person, the walls' depth redraw, another matrix
    Look2(eyeOut, at), StwNoteEye(NULL, 0, 0, NULL), StwNoteEye(NULL, 0, 0, NULL), Frame();
    T(!g_stwF.act && g_dips == g_partCount, "another camera is shown: nothing goes");
    Look2(eyeOut, at), Settle(), T(g_stwF.act, "ours again"), g_dofHfGameHeld = 1, Pictures(), g_dofHfGameHeld = 0;
    T(g_dips == g_partCount, "the walls' depth is drawn from whole parts");
    { float *const vp = (float *)(ULONG_PTR)(M(0xED83D0) + 0x240); vp[0] = -vp[0], vp[8] = -vp[8], g_draws = 0, Frame(), T(!g_draws && g_dips == g_partCount, "a mirrored matrix: nothing goes"), vp[0] = -vp[0], vp[8] = -vp[8]; }
    // ---- the stencil in use at a part while its groups are on their way: it stands as before
    { const float in[3] = { 30, -300, -90 }; Look2(in, at), Settle(), Settle(), Look2(eyeOut, at), Frame(), Frame(); }
    T(Share() > 0 && Share() < 1 && g_draws, "half way");
    g_rs[52] = 1, g_rs[57] = 3, --g_fxFrame, g_partQ[P_BACK].draws = 0, DrawMap(PartAt(P_BACK), 0), ++g_fxFrame, T(g_partQ[P_BACK].draws >= 2 && g_rs[52] == 1 && g_rs[57] == 3, "the stencil states are back (%d draws)", g_partQ[P_BACK].draws), g_rs[52] = g_rs[57] = 0;
    // ---- a lost device costs nothing, a device that fails switches it off
    g_lost = 1, Frame(), Frame(), Frame(), Frame(), g_lost = 0;
    T(!g_stwFault, "a lost device is not our fault");
    Settle(), T(g_stwF.act && !g_stwFault, "and it goes on");
    { int none = 0;
    // ---- a device that faults inside one of our draws: the part is there, every state is the game's, no mark is left; off for the session
    for (k = 1; !none; ++k) {  // half way: what stays, a mark, what goes beside it, its eraser ... until none is left
        static DWORD rs[256];
        static BYTE tss[sizeof g_tss];
        const float in[3] = { 30, -300, -90 };
        int n1 = 0, m = 0;
        Look2(in, at), Settle(), Settle(), Look2(eyeOut, at), Frame(), Frame(), --g_fxFrame;
        memcpy(rs, g_rs, sizeof rs), memcpy(tss, g_tss, sizeof tss), g_oldTex.ref = g_vbRef = g_partIb.ref = 1;
        g_partQ[P_BACK].draws = 0, g_raise = k, DrawMap(PartAt(P_BACK), 0), ++g_fxFrame;
        for (i = 0; i < 256; ++i) n1 += rs[i] != g_rs[i];
        for (i = 0; i < W * H; ++i) m += (g_st[i] & 0x80) != 0;
        none = g_raise > 0, T(none ? k > 4 && !g_stwFault : !g_raise && g_stwFault && g_partQ[P_BACK].draws >= 1, "fault %d: taken, the part is drawn (%d)", k, g_partQ[P_BACK].draws);
        T(!n1 && !memcmp(tss, g_tss, sizeof tss) && g_vs == 77 && g_ps == 5 && g_curTex == &g_oldTex && g_curIb == &g_partIb && g_curVb == &g_vb && g_oldTex.ref == 1 && g_vbRef == 1 && g_partIb.ref == 1, "fault %d: every state is back (%d render states are not)", k, n1);
        T(!m, "fault %d: no mark is left (%d)", k, m);
        g_raise = 0, g_stwFault = 0, StwTick(), Settle();
        T(g_stwF.act && g_stwIn, "in again");
    } }
    // ---- a device that refuses one of our pieces, the first or a later one: the game's own draw of the whole part comes behind it, no state, no mark is left
    { int none = 0;
    for (k = 1; !none; ++k) {
        static DWORD rs[256];
        const float in[3] = { 30, -300, -90 };
        int n1 = 0, m = 0;
        Look2(in, at), Settle(), Settle(), Look2(eyeOut, at), Frame(), Frame(), --g_fxFrame;
        memcpy(rs, g_rs, sizeof rs), g_oldTex.ref = g_vbRef = g_partIb.ref = 1, g_stwFails = 0;
        g_refuse = k, DrawMap(PartAt(P_BACK), 0), ++g_fxFrame;
        for (i = 0; i < 256; ++i) n1 += rs[i] != g_rs[i];
        for (i = 0; i < W * H; ++i) m += (g_st[i] & 0x80) != 0;
        none = g_refuse > 0, g_refuse = 0;
        T(none ? k > 2 && !g_stwFails && !g_lastWhole : g_stwFails == 1 && g_lastWhole, "refusal %d: the whole part is drawn (%d failed, whole %d)", k, g_stwFails, g_lastWhole);
        T(!n1 && !m && g_curIb == &g_partIb && g_curVb == &g_vb && g_curTex == &g_oldTex && g_partIb.ref == 1 && g_vbRef == 1 && g_oldTex.ref == 1 && !g_stwFault, "refusal %d: all is the game's again (%d states, %d marks)", k, n1, m);
    } }
    StwTick(), T(g_stwIn, "in");
    g_anoms = 0, g_stwFails = 0;
    for (i = 0; i < 12 && !g_stwFault; ++i) { const float in[3] = { 30, -300, -90 }; g_failDraw = 0, Look2(in, at), Settle(), Settle(), Look2(eyeOut, at), g_failDraw = 1, Frame(), StwTick(), Frame(), StwTick(); }
    g_failDraw = 0;
    T(g_stwFault && g_anoms == 1 && StwCamMode() == STW_OFF && !g_stwIn && StwSiteStock(0) && StwSiteStock(1), "failed draws: off, the game's bytes, one line (%d)", g_anoms);
    Frame();
    T(StwDead() && !strcmp(Txt(StwDesc()), OLW_OFF_SESSION), "the row says so");
    // ---- fewer stencil bits: off before anything goes. (Clip planes are not asked for any more)
    g_stwFault = g_stwFails = 0, g_stwDev = NULL, g_dsFmt = 80, StwTick(), Frame(), StwTick();
    T(g_stwFault && StwSiteStock(0) && strstr(g_last, "back at"), "D16: off");
    g_dsFmt = 75, g_stwFault = 0, g_stwDev = NULL, g_planes = 0, g_texN = 0, StwTick(), Frame(), Settle();
    T(g_stwF.act && !g_stwFault, "a new device, no clip planes: on again");
    {   // ---- a new device: the older one's pattern and lists are given back once; what is gone already is forgotten, not a fault of ours
        struct Tex *was;
        const float in[3] = { 30, -300, -90 };
        int held = 0;
        Look2(in, at), Settle(), Settle(), Look2(eyeOut, at), Frame(), Frame(), was = (struct Tex *)g_stwTex;
        T(was && was->ref == 1, "the pattern is held once");
        g_stwDev = NULL, g_ibN = 0, StwTick(), Frame();
        for (i = 0; i < 64; ++i) held += g_ib[i].ref;
        T(was->ref == 0 && g_stwTex && g_stwTex != (void *)was && g_stwF.act && !g_stwFault && held == g_ibN && held > 0, "a new device: given back and made again (%d lists, %d held)", g_ibN, held);
        g_stwTex = (void *)8, StwPartOf(PartAt(P_BACK))->s[0].ib = (void *)8, g_stwDev = NULL, StwTick(), Frame();
        T(g_stwTex != (void *)8 && g_stwF.act && !g_stwFault && StwPartOf(PartAt(P_BACK))->s[0].ib != (void *)8, "what is gone: forgotten");
    }
    // ---- when it may be in
    g_ours = 0, StwTick(), T(!g_stwIn && StwSiteStock(0) && StwSiteStock(1), "another mod's camera: the game's bytes"), g_ours = 1;
    g_cam.on = 0, StwTick(), T(!g_stwIn, "the game's cameras: out"), g_cam.on = 1;
    g_frameMode = 1, StwTick(), T(!g_stwIn && StwDead(), "FrameMode 1: out"), g_frameMode = 0;
    StwTick(), T(g_stwIn, "in again");
    // ---- the rows
    {
        DWORD row[7];
        StwFillRow(row, 9);
        T(row[4] == 3 && !strcmp(Txt(g_stwIds[2]), "Wide") && ((int(__cdecl *)(void))(ULONG_PTR)row[1])() == STW_WIDE, "the Options row");
        T(!strcmp(Txt(((int(__cdecl *)(void))(ULONG_PTR)row[6])()), OLW_STEERING_SEE_THROUGH_WALLS_VD_WIDE), "its line");
        g_snapOn = 1, StwSnapshot(), g_stepTo = 0, ((int(__cdecl *)(BYTE *, int))(ULONG_PTR)row[0])(NULL, 0);
        T(g_stwMode == STW_OFF && !strcmp(g_ini, "Off") && StwRowChanged() && !g_stwIn && StwSiteStock(0) && StwSiteStock(1) && !g_cam.see, "Off from the row: at once, saved, the game's bytes");
        StwDiscard(), T(g_stwMode == STW_WIDE && !StwRowChanged() && g_stwIn, "No at the exit: back"), g_snapOn = 0;
        g_rowGrey = 1, g_stepTo = 1;
        T(((int(__cdecl *)(BYTE *, int))(ULONG_PTR)row[0])(NULL, 0) == 1 && g_stwMode == STW_WIDE, "grey: no step"), g_rowGrey = 0;
    }
    // ---- other bytes: nothing is written, one line, off
    StwSet(STW_OFF, "test");
    ((BYTE *)0x424915)[1] = 0x11, g_pokes = g_anoms = 0, g_all[0] = 0, StwSet(STW_WIDE, "test"), StwTick(), StwTick();
    T(g_stwRefused && !g_stwIn && !g_pokes && g_anoms == 1 && StwSiteStock(0) && strstr(g_all, "00424915") && StwCamMode() == STW_OFF, "other bytes: off, one line (%d writes, %d lines)", g_pokes, g_anoms);
    Put(0x424915, kCall1, 5), g_stwRefused = 0;
    Jmp(0x42490E, (void *)0x5000000), *(BYTE *)0x42490E = 0xE8, g_camPe = (HMODULE)0x4F00000, g_camPeLo = 0x4F00000, g_camPeHi = 0x5100000, g_pokes = 0, StwTick();
    T(g_stwRefused && !g_pokes && strstr(g_last, "Playable Eileen's hook"), "Playable Eileen's hook is named, and stays");
    Put(0x42490E, kCall0, 5), g_stwRefused = 0;
    // v4.1.0 SPOTS: spots.inc's stub at the call is known, and only that
    StwSet(STW_OFF, "test"), StwTick(), Jmp(0x42490E, (void *)0x5000000), *(BYTE *)0x42490E = 0xE8, g_stwOuter[0] = (void *)0x5000000, g_anoms = 0, StwSet(STW_WIDE, "test"), StwTick();
    T(g_stwIn && !g_stwRefused && !g_anoms, "our spots' call is no stranger");
    g_tick += 6000, StwTick(), T(g_stwIn && !g_stwRefused, "... nor at the check while we are in");
    StwSet(STW_OFF, "test"), StwTick(), g_stwOuter[0] = (void *)0x5000010, StwSet(STW_WIDE, "test"), StwTick(), T(g_stwRefused && !g_stwIn, "another call than the one we wrote: off");
    g_stwOuter[0] = NULL, Put(0x42490E, kCall0, 5), g_stwRefused = 0;
    // ... at the draws themselves, too; and one that is written over while ours is in
    ((BYTE *)0x4247E6)[1] = 0x90, g_pokes = g_anoms = 0, g_all[0] = 0, StwTick(), StwTick();
    T(g_stwRefused && !g_stwIn && !g_pokes && g_anoms == 1 && StwSiteStock(0) && strstr(g_all, "004247E6"), "other bytes at the draw: off, one line (%d writes, %d lines)", g_pokes, g_anoms);
    Put(0x4247E6, kDip1, 6), g_stwRefused = 0, StwTick(), T(g_stwIn && *(BYTE *)0x4246A7 == 0x90, "in again, six bytes");
    Put(0x42490E, "\xE9", 1), g_tick += 6000, StwTick(), T(!g_stwIn && g_stwRefused && StwSiteStock(0) && StwSiteStock(1), "somebody else came to the call: off"), Put(0x42490E, kCall0, 5), Put(0x4246A2, kDip0, 6), Put(0x4247E6, kDip1, 6), g_stwIn = g_stwFault = g_stwRefused = 0;

    g_pokeFail = 1, StwTick(), g_pokeFail = 0, T(g_stwRefused && !g_stwIn && StwSiteStock(0) && StwSiteStock(1), "a write that fails: off");
#endif
    printf("walls_host_test: %d checks, %d failed: %s\n", n, bad, bad ? "FAILED" : "PASSED");
    return bad != 0;
}
