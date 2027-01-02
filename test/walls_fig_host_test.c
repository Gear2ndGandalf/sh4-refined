// v3.95.1 WALL2: native test of src\walls_fig.inc (test\build_walls_fig_host_test.cmd): the living red walls of 2:C. The stock exe's sections at their own
// addresses make the wall model from the game's sb12.bin (ModelCreate), move it (SgAnimePlay) and draw it (0x4ED860, ModelDraw, the part lists, the shaders);
// our calls stand in that draw as dark_body.inc and screenfx.inc set them; the map of 2:C comes through walls.inc StwDip. The device is a small software one
// (colour, depth, stencil, targets) that runs the game's vertex shaders. The cameras: walls_fig_cases.h.
// The same file against v3.95.0's sources is red: she stays behind the walls.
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

// ---- what the mod gives the three files
#define VT(o, i) ((*(void ***)(o))[i])
#define DEV (*(void **)0x6E7D94)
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
#include "../src/post_sim.h"
#include "../src/fq_sim.h"
#include "../src/dof_sim.h"
#include "../src/hbtheme_sim.h"
#include "../src/ol_words.h"
#include "../src/camera_sim.h"
typedef struct { DWORD va; BYTE stock[32]; int len; const char *md5; } Site;
static int SiteOk(const Site *s) { return !memcmp((const void *)(ULONG_PTR)s->va, s->stock, s->len); }
static int g_peHook, g_peAsked;  // Playable Eileen's hook of 0x5736D0 (camera.inc PeHookedCallee accepts it by her dll's own list)
static int PeHookedCallee(DWORD va, const char *who) { (void)who, ++g_peAsked; return g_peHook && *(const BYTE *)(ULONG_PTR)va == 0xE9; }
static int g_pokeFail, g_pokes;
static int Poke(DWORD va, const void *b, int len) { if (g_pokeFail) return 0; ++g_pokes; memcpy((void *)(ULONG_PTR)va, b, len); FlushInstructionCache(GetCurrentProcess(), (void *)(ULONG_PTR)va, len); return 1; }
static int PokeBranch(DWORD va, BYTE op, const void *to, int len) { BYTE b[16]; const DWORD rel = (DWORD)(ULONG_PTR)to - (va + 5); memset(b, 0x90, sizeof b), b[0] = op, memcpy(b + 1, &rel, 4); return Poke(va, b, len); }
static volatile LONG g_fxFrame = 5, g_gvGlow, g_thMode;
static void(__cdecl *volatile g_fxDipOvr)(void *dev);
static const BYTE *volatile g_thPart;
static void __cdecl GvOverride(void) { void *const dev = DEV; if (g_fxDipOvr) g_fxDipOvr(dev); }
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
static char g_dark[32];
static DWORD IniGet(const char *s, const char *k, const char *d, char *o, DWORD c, const char *p) { (void)s, (void)k, (void)p; strcpy_s(o, c, !strcmp(k, "DarkLevel") ? g_dark : strcmp(k, "SeeThrough") ? "" : g_ini[0] ? g_ini : d); return (DWORD)strlen(o); }
static BOOL IniPut(const char *s, const char *k, const char *v, const char *p) { (void)p; T(!strcmp(s, "Camera") && !strcmp(k, "SeeThrough"), "%s %s", s, k); strcpy(g_ini, v); return 1; }
static int g_play = 1, g_filter, g_cutOff, g_mfOpen, g_ppResetHook = 1, g_ppOn = 1;
static float g_secs = 10.0f;
static int FxGameplay(void) { return g_play; }
static int FxCutOff(void) { return g_cutOff; }
static int PpFilterNow(void) { return g_filter; }
static int MfOpen(void) { return g_mfOpen; }
static DWORD MfCbAddr(void) { return 0x1234; }
static DWORD DcAskFrameAddr(void) { return 0x5678; }
static float FxSecs(void) { return g_secs; }
static void FxrDarkShow(int v) { (void)v; }
#undef GetPrivateProfileStringA
#undef WritePrivateProfileStringA
static int g_faintIni = 25;  // v3.91.3 WALL: [Camera] SeeThroughFaint
static UINT IniInt(const char *s, const char *k, int d, const char *p) { (void)p, (void)d; return !strcmp(k, "SeeThroughFaint") ? (UINT)g_faintIni : (UINT)d; }
#undef GetPrivateProfileIntA
#define GetPrivateProfileIntA IniInt
#define GetPrivateProfileStringA IniGet
#define WritePrivateProfileStringA IniPut
static __int64 g_clock = 1000000;
static int g_realClock;
static BOOL Qpc(LARGE_INTEGER *t) { if (g_realClock) return QueryPerformanceCounter(t); t->QuadPart = g_clock; return 1; }
static BOOL Qpf(LARGE_INTEGER *t) { if (g_realClock) return QueryPerformanceFrequency(t); t->QuadPart = 1000000; return 1; }
#define QueryPerformanceCounter Qpc
#define QueryPerformanceFrequency Qpf
static int g_pe = 1;
static int TpPeOn(void) { return g_pe; }
static HRESULT(__stdcall *g_stwFigDip)(const BYTE *part, void *dev, DWORD type, UINT low, UINT nv, UINT at, UINT prims);
#include "../src/dark.inc"
static int CamGameQuery(void *ctx, const float *seg, float *plane) { (void)ctx, (void)seg, (void)plane; return 0; }  // v4.7.0 FOOT: no collision here: no place to step on is known
#include "../src/walls.inc"
#include "out/gvdip.inc"
#include "../src/dark_body.inc"
static DsCarry g_lantern;
static int LanWho(const BYTE *m) { (void)m; return 0; }
static void LanMark(int spared) { (void)spared; }
static void LanMarkEnd(void) {}
static void LanMarkShade(const BYTE *m) { (void)m; }  // v3.99.0 SHADE2
static void LanSeen(const BYTE *m) { (void)m; }  // v3.95.1 FRONT
static void LanFrame(void) { g_drkCarry = g_lantern; }
#include "walls_fig_host_dev.h"
static const float kCase[32][21] = {
#include "walls_fig_cases.h"
};
static BYTE *Load(const char *f, unsigned *len)
{
    FILE *h = fopen(f, "rb");
    BYTE *p;
    long l;
    if (!h) return NULL;
    fseek(h, 0, SEEK_END), l = ftell(h), fseek(h, 0, SEEK_SET), p = (BYTE *)_aligned_malloc((size_t)l + 64, 64);
    if (fread(p, 1, (size_t)l, h) != (size_t)l) l = 0;
    fclose(h), *len = (unsigned)l;
    return p;
}
static LONG WINAPI Crash(EXCEPTION_POINTERS *e)
{
    const CONTEXT *c = e->ContextRecord;
    printf("FAIL: fault %08lX at %08lX (eax %08lX ecx %08lX edx %08lX esi %08lX edi %08lX)\n", e->ExceptionRecord->ExceptionCode, c->Eip, c->Eax, c->Ecx, c->Edx, c->Esi, c->Edi);
    fflush(stdout);
    ExitProcess(3);
}
static BYTE *g_bin, *g_map, *g_wall;                       // sb12.bin, its map model, the wall model's file
static __declspec(align(16)) BYTE g_model[0x100], g_task[0x430];
static struct { const BYTE *part; Obj *vb, *ib; int ni, nv, li; } g_mp[1024];
static int g_mps, g_wallOff;
static DWORD g_entry[8];                                   // the file cache's entry of sb12.bin: +4 the file, +C still being read
static __declspec(naked) void CacheFind(void)              // 0x572DB0: the file's id in edi
{
    __asm {
        xor eax, eax
        cmp edi, 0F000F080h
        jne no
        lea eax, g_entry
    no: ret
    }
}
static void Jmp(DWORD va, const void *to) { PokeBranch(va, 0xE9, to, 5); }
static int g_peCalls;
static __declspec(naked) void PeLook(void)                 // as her dll does it: its own first, then the six stock bytes and on
{
    __asm {
        inc dword ptr [g_peCalls]
        push esi
        push edi
        mov edi, [esp + 12]
        push 5736D6h
        ret
    }
}
static void MapParts(void)
{
    int li;
    for (li = 0; li < 2; ++li) {
        const int o = DsI(g_map + 8 + 4 * li);
        const BYTE *q = o ? g_map + o + DsI(g_map + o + 4) : NULL;
        int left = o ? DsI(g_map + o) : 0;
        for (; left > 0; --left, q += DsI(q)) {
            const BYTE *r = q + DsI(q + 8);
            const int ni = DsI(r + 0x20), nv = DsI(r + 0x24);
            if (*(const short *)(q + 0x18)) continue;
            g_mp[g_mps].part = q, g_mp[g_mps].ni = ni, g_mp[g_mps].nv = nv, g_mp[g_mps].li = li;
            g_mp[g_mps].vb = New(1, 24 * nv), memcpy(g_mp[g_mps].vb->p, r + 0x28 + DsI(r + 0x78), 24 * nv);
            g_mp[g_mps].ib = New(2, 2 * ni), memcpy(g_mp[g_mps].ib->p, r + DsI(r + 0x74), 2 * ni), ++g_mps;
        }
    }
}
static void WallMake(void)  // as 0x4ED7C0 makes it
{
    memset(g_model, 0, sizeof g_model), memset(g_task, 0, sizeof g_task);
    ((void(__cdecl *)(void *, void *, void *))0x55CA00)(g_model, g_wall, g_bin + ((DWORD *)g_bin)[8]);
    ((void(__cdecl *)(void *, void *))0x418D10)(((void *(__cdecl *)(void *))0x55C3B0)(g_model), g_bin + ((DWORD *)g_bin)[7]);
    ((void(__cdecl *)(void *, float))0x4180A0)(((void *(__cdecl *)(void *))0x55C3B0)(g_model), 2.0f);
    *(void **)(g_task + 0x408) = g_model;
}
static void WallMove(int ticks) { while (ticks-- > 0) ((void(__cdecl *)(void *))0x4192A0)(((void *(__cdecl *)(void *))0x55C3B0)(g_model)); }
static void View(const float *c)
{
    static float s_cam[0x290 / 4];
    const float hy = 1 / 0.407f, hx = hy * 9 / 16, *const eye = c + 3, *const r = c + 6, *const d = c + 9, *const f = c + 12;
    int k;
    for (k = 0; k < 3; ++k) g_mat[4 * k] = r[k] * hx, g_mat[4 * k + 1] = -d[k] * hy, g_mat[4 * k + 2] = -f[k] * 10.0f / 59990.0f, g_mat[4 * k + 3] = f[k];
    for (k = 0; k < 4; ++k) g_mat[12 + k] = -(eye[0] * g_mat[k] + eye[1] * g_mat[4 + k] + eye[2] * g_mat[8 + k]);
    g_mat[14] += 600000.0f / 59990.0f;
    memcpy(MF(0xED8510), g_mat, 64), memset(s_cam, 0, sizeof s_cam);
    memcpy(s_cam, r, 12), memcpy(s_cam + 4, d, 12), memcpy(s_cam + 8, f, 12), memcpy(s_cam + 12, eye, 12), memcpy(s_cam + 0x90, g_mat, 64);
    for (k = 1; k < 16; k += 4) s_cam[0x90 + k] = -s_cam[0x90 + k];
    memcpy(MF(0xFD5AC0), s_cam, 64);
    M(0xED83D0) = (DWORD)(ULONG_PTR)s_cam, memcpy(MF(0x10A1B70), c, 12);
    StwNoteEye(eye, c[15], c[16], c + 17);
}
static int g_hers, g_hersSeen;
static void Her(int count)  // a body of boxes; how much of it stands before everything that has a depth
{
    static const float b[][6] = { { -30, 0, -14, -6, 160, 14 }, { 6, 0, -14, 30, 160, 14 }, { -36, 150, -17, 36, 262, 17 }, { -17, 262, -17, 17, 318, 17 }, { -56, 130, -11, -38, 255, 11 }, { 38, 130, -11, 56, 255, 11 } };
    static const int q[12][3] = { { 0, 1, 3 }, { 0, 3, 2 }, { 4, 7, 5 }, { 4, 6, 7 }, { 0, 5, 1 }, { 0, 4, 5 }, { 2, 3, 7 }, { 2, 7, 6 }, { 0, 2, 6 }, { 0, 6, 4 }, { 1, 7, 3 }, { 1, 5, 7 } };
    const float *const her = MF(0x10A1B70);
    int i, k, pass;
    static float *s_z;
    DWORD keep[256];
    if (g_blank) return;
    if (!s_z) s_z = malloc(4 * 1280 * 720);
    memcpy(keep, g_s.rs, sizeof keep), memset(g_s.rs, 0, sizeof g_s.rs), g_s.rs[7] = g_s.rs[14] = 1, g_s.rs[23] = 7, g_s.rs[168] = 7;
    for (pass = count ? 0 : 1; pass < 2; ++pass) {
        if (!pass) memcpy(s_z, g_t[0].z, 4 * W * H), memset(g_t[0].z, 0, 4 * W * H), g_s.rs[168] = 0;
        for (i = 0; i < 6; ++i) {
            V v[8];
            for (k = 0; k < 8; ++k) {
                const float x = b[i][k & 1 ? 3 : 0], y = b[i][k & 2 ? 4 : 1], z = b[i][k & 4 ? 5 : 2], p[3] = { her[0] + x * .76f + z * .64f, her[1] - y, her[2] - x * .64f + z * .76f };
                memset(&v[k], 0, sizeof v[k]), Clip(p, v[k].c), v[k].rgba[0] = .3f + .1f * (k & 1), v[k].rgba[1] = .55f + .2f * (k & 1), v[k].rgba[2] = .9f, v[k].rgba[3] = 1;
            }
            for (k = 0; k < 12; ++k) Clipped(&v[q[k][0]], &v[q[k][1]], &v[q[k][2]]);
        }
        if (!pass) {
            for (i = g_hers = g_hersSeen = 0; i < W * H; ++i) if (g_t[0].z[i] > 0) ++g_hers, g_hersSeen += g_t[0].z[i] >= s_z[i];
            memcpy(g_t[0].z, s_z, 4 * W * H), g_s.rs[168] = 7;
        }
    }
    memcpy(g_s.rs, keep, sizeof keep);
}
static int Less(const void *a, const void *b) { const double x = *(const double *)a, y = *(const double *)b; return x < y ? -1 : x > y; }
static double g_wallMs;
static int g_wallDips, g_stateBad;
static void Picture(void)  // as the game draws one: the map, the walls, she; then dof.inc's late call
{
    int i, k;
    LARGE_INTEGER a, b, f;
    ++g_fxFrame, g_clock += 16667, g_secs += 1.0f / 60;
    if (!g_blank) for (i = 0; i < W * H; ++i) g_t[0].c[i][0] = .10f, g_t[0].c[i][1] = .12f, g_t[0].c[i][2] = .16f, g_t[0].z[i] = 0, g_t[0].s[i] = 0;
    for (i = 0; i < g_mps; ++i) {
        const DWORD set[][2] = { { 7, 1 }, { 14, g_mp[i].li != 1 }, { 23, 7 }, { 27, g_mp[i].li == 1 }, { 19, 5 }, { 20, 6 }, { 22, 1 }, { 168, 7 }, { 15, 0 }, { 52, 0 }, { 9, 2 }, { 171, 1 }, { 152, 0 } };
        for (k = 0; k < sizeof set / sizeof set[0]; ++k) g_s.rs[set[k][0]] = set[k][1];
        g_s.ts[0][1] = 4, g_s.ts[0][2] = 2, g_s.ts[0][3] = 1, g_s.ts[0][4] = 2, g_s.ts[0][5] = 2, g_s.ts[1][1] = g_s.ts[1][4] = 1;
        g_s.vs = 77, g_s.ps = 0, g_s.tex[0] = &g_pat, g_s.vb[0] = g_mp[i].vb, g_s.st[0] = 24, g_s.vb[1] = NULL, g_s.ib = g_mp[i].ib, g_s.base = 0;
        (void)StwDip(g_mp[i].part, DEV, 5, 0, (UINT)g_mp[i].nv, 0, (UINT)g_mp[i].ni - 2);
    }
    g_s.tex[0] = NULL;
    k = g_dips, i = g_realClock, g_realClock = 1, Qpc(&a);
    g_realClock = i;
    if (!g_wallOff) M(0x12E4170) = *(DWORD *)(g_model + 0xB8), ((void(__cdecl *)(void *))0x4ED860)(g_task);
    i = g_realClock, g_realClock = 1, Qpc(&b), Qpf(&f), g_realClock = i;
    g_wallMs = 1000.0 * (b.QuadPart - a.QuadPart) / f.QuadPart, g_wallDips = g_dips - k;
    Her(1);
    {
        static struct { DWORD rs[256], ts[8][32], vs, ps; void *p[14]; } was, now;
        memcpy(&was, &g_s, sizeof was), StlLate(), memcpy(&now, &g_s, sizeof now);
        was.rs[47] = now.rs[47] = 0;
        if (memcmp(&was, &now, sizeof was)) ++g_stateBad;
    }
}
static void Rest(int pictures) { const int b = g_blank; g_blank = 1; while (pictures-- > 1) Picture(); g_blank = b, Picture(); }
static void __cdecl Redraw(void *dev) { (void)dev; }
static float (*g_keep)[4];
static void Keep(void) { if (!g_keep) g_keep = malloc(16 * 1280 * 720); memcpy(g_keep, g_t[0].c, 16 * W * H); }
static int Differ(void) { int i, k = 0; for (i = 0; i < W * H; ++i) k += fabsf(g_keep[i][0] - g_t[0].c[i][0]) + fabsf(g_keep[i][1] - g_t[0].c[i][1]) + fabsf(g_keep[i][2] - g_t[0].c[i][2]) > 1e-5f; return k; }
static int Marks(void) { int i, k = 0; for (i = 0; i < W * H; ++i) k += g_t[0].s[i] != 0; return k; }
static float Seen(void) { return g_hers ? (float)g_hersSeen / g_hers : 1; }
static void Shot(unsigned char *rgb, int w2, int x0, int y0) { int i, k; for (i = 0; i < W * H; ++i) for (k = 0; k < 3; ++k) { const float v = g_t[0].c[i][k]; rgb[3 * ((y0 + i / W) * w2 + x0 + i % W) + k] = (BYTE)(255 * (v < 0 ? 0 : v > 1 ? 1 : v)); } }
static void Away(void) { M(0xFD6C78) = 0, g_blank = 1, Picture(), M(0xFD6C78) = 1, g_blank = 0; }  // the room is read in again
static float Cases(int from, int to, const char *what, int line)  // the least that is seen of her
{
    float least = 1;
    int i, few = 0;
    for (i = from; i < to; ++i) {
        View(kCase[i]), Rest(24);
        if (Seen() < least) least = Seen();
        few += Seen() < .9f;
        Chk(!Marks(), line, what, "case %d: %d stencil marks are left", i, Marks());
    }
    printf("  %s: cameras in which less than nine tenths of her is seen: %d of %d; the least %.2f\n", what, few, to - from, least);
    return least;
}
#define CASES(a, b, w) Cases(a, b, w, __LINE__)
int main(int argc, char **argv)
{
    unsigned len, i;
    int k, base;
    BYTE *exe = Load("sh4.exe", &len);
    if ((ULONG_PTR)g_arena > 0x400000 || (ULONG_PTR)g_arena + sizeof g_arena < 0x13E0000) { printf("FAIL: the block for the game lies at %p\n", (void *)g_arena); return 1; }
    g_arena[0] = 1;
    SetUnhandledExceptionFilter(Crash);
    if (!exe) { printf("FAIL: the stock exe is not there\n"); return 1; }
    {
        const unsigned pe = *(unsigned *)(exe + 0x3C), ns = *(unsigned short *)(exe + pe + 6), oh = *(unsigned short *)(exe + pe + 20);
        for (i = 0; i < ns; ++i) {
            const unsigned *s = (const unsigned *)(exe + pe + 24 + oh + 40 * i + 8);
            memcpy((void *)(ULONG_PTR)(0x400000 + s[1]), exe + s[3], s[2] < s[0] || !s[0] ? s[2] : s[0]);
        }
    }
    memcpy((void *)0x416B80, "\xC2\x08\x00", 3);           // the game's book of its buffers (a C++ map)
    *(BYTE *)0x428430 = 0xC3, *(BYTE *)0x42B1D0 = 0xC3;    // the choice of textures (they need a whole running game)
    Jmp(0x577560, (const void *)_aligned_malloc), Jmp(0x57754B, (const void *)_aligned_free);  // the game's memory
    Jmp(0x572DB0, (const void *)CacheFind);                // the file cache: sb12.bin is there
    M(0xF935F8) = M(0xF935FC) = 0xF935F8;                  // the textures in use: none (0x42AE40)
    ((void(__cdecl *)(void))0x402400)(), ((void(__cdecl *)(void))0x575B40)(), ((void(__cdecl *)(void))0x418C90)();
    ((void(__cdecl *)(void *, unsigned))0x419840)(calloc(1, 200000), 200000), ((void(__cdecl *)(void *, unsigned))0x419A30)(calloc(1, 20000), 20000);
    DevMake();
    ((void(__cdecl *)(void))0x4050D0)();                   // the game makes its shaders
    ((void(__cdecl *)(void))0x429800)(), ((void(__cdecl *)(void))0x427DF0)(), ((void(__cdecl *)(void))0x4287D0)(), ((void(__cdecl *)(void))0x42A240)();
    for (i = 0; i < 4; ++i) MF(0xF8D590)[5 * i] = 1, MF(0xF8D510)[5 * i] = 1;  // the camera: none (the shader gives the world's places; ours comes after it)
    g_c[1][0] = g_c[1][1] = g_c[1][2] = g_c[1][3] = 1;
    ((void(__cdecl *)(void))0x55CCB0)(), ((void(__cdecl *)(void))0x55C0E0)();
    for (i = 0; i < 32; ++i) M(0x12E7430 + 4 * i) = i;
    for (i = 0; i < 3; ++i) T(((int(__cdecl *)(void *))0x42A280)((void *)(ULONG_PTR)(0x12E4180u + 0x50u * i)) == (int)i, "the fixed lights");
    M(0x12E7390) = 0xFF;
    MF(0x13D6224)[0] = MF(0x13D6224)[1] = MF(0x13D6224)[2] = .35f, MF(0x13D6224)[3] = 1;
    g_bin = Load("data\\sb12.bin", &len);
    if (!g_bin) { printf("FAIL: the game's sb12.bin is not there\n"); return 1; }
    g_entry[1] = (DWORD)(ULONG_PTR)g_bin;
    g_map = g_bin + ((DWORD *)g_bin)[1], g_wall = g_bin + ((DWORD *)g_bin)[6];
    T(M(g_map) == 0xFC030001 && M(g_wall) == 0xFFFF0003, "the map and the walls");
    T(((BYTE *(__cdecl *)(DWORD))0x5736D0)(0xF005F080) == g_wall, "the game's own look-up of its file");
    M(0xFD5A90) = 2, M(0xFD5A94) = 0xC, M(0xFD5C20) = 0, M(0xFD6C78) = 1, M(0xFD6C5C) = (DWORD)(ULONG_PTR)g_map, M(0xFD6C70) = 0;
    MapParts(), WallMake();
    g_pat.vt = g_objVt, g_pat.ref = 1, g_pat.p = calloc(4, 64);
    View(kCase[0]), base = 1;
    // the game's own draw: where its shader puts the corners
    g_seen = malloc(12 * 40000), g_corners = 0, g_blank = 1, ((void(__cdecl *)(void *))0x4ED860)(g_task), g_blank = 0;
    printf("  the game draws the walls: %d draws, %d corners; map parts %d\n", g_dips, g_corners, g_mps);
    T(g_dips == 100 && g_corners == 5461, "the walls are drawn");
    {   // which way up
        float lo = 1e9f, hi = -1e9f;
        for (k = 0; k < g_corners; ++k) lo = min(lo, g_seen[k][1]), hi = max(hi, g_seen[k][1]);
        if (hi > 500) g_up = -1;
    }
    DrbInstall(), DrkInstall(), T(g_drbIn, "dark_body.inc is in: %s", g_last);
    T(PokeBranch(0x429338, 0xE8, (const void *)hkGvDip, 6), "screenfx.inc's stub");  // (GvInstall)
    g_cam.on = 1, StwReadIni(1), StwApply(), T(g_stwIn, "walls.inc is in: %s", g_last);
    if (argc > 3 && !strcmp(argv[1], "still")) {  // still <file> <case> ...
        unsigned char *rgb;
        FILE *f;
        W = 640, H = 360, g_s.vp.w = W, g_s.vp.h = H, rgb = calloc(3, W * H * (argc - 3)), free(g_seen), g_seen = NULL;
        for (k = 3; k < argc; ++k) { const int c = atoi(argv[k]); if (c >= 100) WallMove(c / 100 * 5); View(kCase[c % 100]), Rest(24), Shot(rgb, W, 0, (k - 3) * H), printf("  case %d: %.2f of her\n", c % 100, Seen()); }
        f = fopen(argv[2], "wb"), fprintf(f, "P6 %d %d 255\n", W, H * (argc - 3)), fwrite(rgb, 3, W * H * (argc - 3), f), fclose(f);
        return 0;
    }
#ifdef WALLS_FIG_H
    // 1. our copy stands where the game's shader puts the walls; also in the middle of their movement
    View(kCase[24]);  // (nothing of them open: the draws are the game's)
    for (k = 0; k < 3; ++k) {
        float worst = 0;
        int j;
        WallMove(k * 13), g_corners = 0, g_blank = 1, Picture(), Picture();
        T(g_stwFig.state == 1, "the copy is there: %s", g_last);
        g_corners = g_seens = 0, Picture();
        for (j = i = 0; (int)i < g_seens && g_stwFig.state == 1; j += g_seenNv[i++]) {
            // (the game draws by texture slot, ours lies in the file's order: the piece of as many corners that fits best)
            float best = 1e30f;
            int q, m;
            for (q = 0; q < g_stwFig.f.subs; ++q) {
                float d = 0;
                if (g_stwFig.f.sub[q].nv != g_seenNv[i]) continue;
                for (m = 0; m < 3 * g_seenNv[i] && d < best; ++m) d = max(d, fabsf(g_stwFig.f.at[3 * g_stwFig.f.sub[q].v0 + m] - g_seen[j + m / 3][m % 3]));
                best = min(best, d);
            }
            worst = max(worst, best);
        }
        printf("  after %d ticks of their movement: our copy is off by %.4f at most (%d corners)\n", k * 13, worst, g_corners);
        T(worst < .05f && g_corners == 5461 && g_seens == 100, "the copy: off by %f, %d corners", worst, g_corners);
    }
    g_blank = 0, printf("  %s\n", g_all + (strlen(g_all) > 300 ? strlen(g_all) - 300 : 0));
#endif
    free(g_seen), g_seen = NULL;
    WallMake(), Away();
    // 2. she is seen, whatever wall stands before her
    strcpy(g_dark, "Off"), DrkReadIni(0), T(!DrkPicture(), "the Darkness is Off");
    T(CASES(0, 24, "the walls stand still") > .75f, "she is seen");
    // 3. nothing hides her: the game's own picture, call by call
    CASES(24, 32, "nothing hides her");
    for (k = 24; k < 32; ++k) {
        int own;
        View(kCase[k]), Rest(12), Keep(), own = g_wallDips;
        g_stwMode = STW_OFF, StwApply(), Rest(2), g_stwMode = STW_WIDE, StwApply();
        T(g_wallDips == 100, "the game's own draws: %d", g_wallDips);
        if (own == 100 && !g_stwFigDip) base += !Differ();
    }
    printf("  of these 8 cameras %d show the game's own picture to the pixel\n", base - 1), T(base > 1, "an untouched picture");
    // 4. while they move: a tick every second picture
    for (i = 0; i < 24; i += 3) {
        float least = 1;
        View(kCase[i]), Rest(24);
        for (k = 0; k < 50; ++k) { g_blank = k % 5 != 0; if (k & 1) WallMove(1); Picture(); if (!g_blank && Seen() < least) least = Seen(); }
        g_blank = 0, T(least > .75f, "case %u: they move, and she is hidden: %.2f", i, least);
    }
    T(!g_stateBad, "states behind the late call: %d", g_stateBad);
#ifdef WALLS_FIG_H
    // 5. the faint layer: a quarter of the wall over what lies behind it, and nothing of it in the depth
    WallMake(), Away(), View(kCase[2]), Rest(24), Keep(), T(g_stl.n == 0 && g_layMade && g_stlOn, "the layer is drawn: %d %d %d", g_stl.n, g_layMade, g_stlOn);
    g_stlFaint = 0, Rest(24), i = Differ(), T((int)i > W * H / 3, "the faint layer covers %d pixels", i), T(Seen() > .9f, "she without it: %.2f", Seen()), T(!Marks(), "no marks");
    {
        double red = 0, was = 0; int c = 0;
        static float (*without)[4];
        without = malloc(16 * W * H), memcpy(without, g_t[0].c, 16 * W * H), g_stlFaint = 60, Rest(24);
        for (k = 0; k < W * H; ++k) if (fabsf(g_keep[k][0] - without[k][0]) > 1e-4f) red += (g_keep[k][0] - without[k][0]) / (g_t[0].c[k][0] - without[k][0] + 1e-9f), ++c;
        was = red / max(c, 1), printf("  the layer at 25 is %.3f of the layer at 60\n", was), T(fabs(was - 25.0 / 60) < .02, "shares %f", was), free(without), g_stlFaint = 25;
    }
    // 6. on its way without the layer: the pattern, and no marks behind it
    g_stlFaint = 0, Away(), Rest(4), T(!Marks(), "the pattern's marks"), T(Seen() > .02f && Seen() < .98f, "half way: %.2f", Seen()), Rest(20), T(Seen() > .9f, "then gone: %.2f", Seen());
    g_stlFaint = 25;
    // 7. Spirit Vision, Memo Sketch: at once and completely. Thermal and the others are laid over the finished picture
    g_look = HBT_SPIRIT, Rest(24), Keep(), T(!g_stlOn && Seen() > .9f, "Spirit Vision: no layer, she %.2f", Seen()), g_look = 0;
    // 8. the darkness on: the same opening; the rest of the walls dark
    strcpy(g_dark, "High"), DrkReadIni(0); for (k = 0; k < 3; ++k) g_secs += .6f, ++g_fxFrame, DrkPicture();
    Rest(24), T(Seen() > .9f, "in the Darkness: %.2f", Seen()), Keep(), T(DrkPicture(), "the Darkness is on"), strcpy(g_dark, "Off"), DrkReadIni(0);
    for (k = 0; k < 3; ++k) g_secs += .6f, ++g_fxFrame, DrkPicture();
    Rest(24), T(Differ() > 100, "... and dark"), T(!DrkPicture() && Seen() > .9f, "Off again, and open: %.2f", Seen());
    // 9. a refused draw: the wall is whole, in that picture only
    g_refuse = 0, Rest(2), k = g_stwFails;
    { const int before = g_dips; Picture(), i = (unsigned)(g_dips - before); }
    T(i > 0 && k == g_stwFails, "draws %u", i);
    // 10. redraws of Refined's own go past us
    { const int was = g_stl.n; g_fxDipOvr = Redraw, g_wallDips = 0, Rest(1), T(g_wallDips == 100 && was == g_stl.n, "a redraw is whole: %d", g_wallDips), g_fxDipOvr = NULL; }
    // 11. another room with the same figure: nothing; the room goes: nothing of ours is left
    M(0xFD5A94) = 0xD, Rest(24), T(g_wallDips == 100 && !g_stwFig.state, "another room: %d draws", g_wallDips), M(0xFD5A94) = 0xC, Rest(24), T(Seen() > .9f, "back in it");
    M(0xFD6C78) = 0, Rest(1), T(!g_stwFig.mem && !g_stwFig.ib && !g_stwFig.run && !g_stwWorld.w.fig, "the room goes: all of it given back"), M(0xFD6C78) = 1;
    k = g_live, Rest(24), Away(), T(g_live <= k + 1, "buffers: %d, then %d", k, g_live);
    // 12. it is drawn no more: it hides nothing (nothing is asked of it)
    Rest(24), g_wallOff = 1, Rest(30), T(!g_stwWorld.w.fig && Seen() > .9f, "the walls are gone"), g_wallOff = 0;
    // 12b. with Playable Eileen: 0x5736D0 begins with a jmp into her dll. It is called through it; anybody else's change of it: the walls stay solid
    {
        BYTE stock[6];
        int j;
        memcpy(stock, (const void *)0x5736D0, 6);
        for (j = 1; j >= 0; --j) {
            Jmp(0x5736D0, PeLook), g_peHook = j, g_peCalls = g_peAsked = 0;
#ifdef STWFIG_LOOK
            g_stwFigLook = 0;
#endif
            View(kCase[2]), Away(), Rest(24);
            T(j ? Seen() > .9f && g_peCalls > 20 : g_wallDips == 100 && !g_stwFig.state && !g_peCalls, "%s: %.2f of her, %d draws, %d calls", j ? "with her hook" : "a foreign hook", Seen(), g_wallDips, g_peCalls);
            T(g_peAsked == 1, "asked once, not in every picture: %d", g_peAsked);
        }
        Poke(0x5736D0, stock, 6);
#ifdef STWFIG_LOOK
        g_stwFigLook = 0;
#endif
        Away(), Rest(24), T(Seen() > .9f, "the stock function again: %.2f", Seen());
    }
    // 13. the cost of a picture (real clock, the painting left out): the four in turn, twenty rounds, so that they share whatever else runs here
    {
        static const char *const kWhat[4] = { "the walls solid as in v3.95.0", "opened, standing", "opened, moving", "nothing of them open" };
        static double all[4][400], t[4];
        LARGE_INTEGER a, b, f;
        int j, c, round;
        for (round = 0; round < 20; ++round)
            for (j = 0; j < 4; ++j) {
                g_stwFigFault = j ? 0 : 3, Away(), View(kCase[j == 3 ? 24 : 2]), Rest(24), g_blank = 1;
                for (c = 0; c < 20; ++c) {
                    if (j == 2) WallMove(1);
                    g_realClock = 1, Qpc(&a), g_realClock = 0, Picture(), g_realClock = 1, Qpc(&b), Qpf(&f), g_realClock = 0;
                    all[j][20 * round + c] = 1000.0 * (b.QuadPart - a.QuadPart) / f.QuadPart;
                }
                g_blank = 0;
            }
        for (j = 0; j < 4; ++j) qsort(all[j], 400, sizeof all[0][0], Less), t[j] = all[j][200], printf("  a whole picture without the painting, %s: %.3f ms (of 400: least %.3f, 95 of 100 under %.3f)\n", kWhat[j], t[j], all[j][0], all[j][380]);
        T(t[1] - t[0] < .3 && t[2] - t[0] < .3, "the cost: %.3f, %.3f", t[1] - t[0], t[2] - t[0]);
    }
    // 14. a fault while its bones are read: the picture goes on; the third: solid for the session
    View(kCase[2]), WallMake(), Away(), Rest(24), T(Seen() > .9f, "whole again");
    for (k = 0; k < 3; ++k) { const DWORD m = M(g_model + 0xC0); StwFigFail("in the test"), T(M(g_model + 0xC0) == m, "x"), Rest(24); T((Seen() > .9f) == (k < 2), "fault %d: %.2f", k + 1, Seen()); }
    T(g_anoms == 1, "said once: %d", g_anoms);
#endif
    printf("walls_fig_host_test: %d checks, %d failed: %s\n", n, bad, bad ? "FAILED" : "PASSED");
    return bad != 0;
}
