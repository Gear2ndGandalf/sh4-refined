// v3.89 W: native test of src\walls.inc (test\build_walls_host_test.cmd): the real file, its two stubs and its device code run against
//   * a stand-in for the map drawer 0x424830 with the real bytes at its entry and at both calls, the part in ebx, and the room's part lists;
//   * a software Direct3D 8 device (colour, depth, 8 stencil bits, clip planes in clip space, alpha test) that keeps every state.
// So the pictures are compared pixel by pixel: outside the opening = the game's own, she is visible, nothing else is opened, every state is back.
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
typedef struct { float x, y, z, rhw; DWORD c; float u, v; } SpVtx;
#include "../src/dof_sim.h"
#include "../src/hbtheme_sim.h"
#include "../src/ol_words.h"
#include "../src/camera_sim.h"
typedef struct { DWORD va; BYTE stock[32]; int len; const char *md5; } Site;
static int SiteOk(const Site *s) { return !memcmp((const void *)(ULONG_PTR)s->va, s->stock, s->len); }
static int g_pokeFail, g_pokes;
static int Poke(DWORD va, const void *b, int len) { if (g_pokeFail) return 0; ++g_pokes; memcpy((void *)(ULONG_PTR)va, b, len); FlushInstructionCache(GetCurrentProcess(), (void *)(ULONG_PTR)va, len); return 1; }
static int PokeBranch(DWORD va, BYTE op, const void *to, int len) { BYTE b[5]; const DWORD rel = (DWORD)(ULONG_PTR)to - (va + 5); (void)len; b[0] = op, memcpy(b + 1, &rel, 4); return Poke(va, b, 5); }
static volatile LONG g_fxFrame = 5;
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
#define GetPrivateProfileStringA IniGet
#define WritePrivateProfileStringA IniPut
static __int64 g_clock = 1000000;
static BOOL Qpc(LARGE_INTEGER *t) { t->QuadPart = g_clock; return 1; }
static BOOL Qpf(LARGE_INTEGER *t) { t->QuadPart = 1000000; return 1; }
#define QueryPerformanceCounter Qpc
#define QueryPerformanceFrequency Qpf
#include "../src/walls.inc"

// ---------------------------------------------------------------- the software device
static int W = 320, H = 180;
#define PIX (960 * 540)
static float (*g_col)[3], *g_z;  // (allocated: static arrays of this size would lie over the game's addresses)
static BYTE *g_st;
static DWORD g_rs[256], g_tss[8][32], g_vs = 77, g_ps = 5, g_dsFmt = 75, g_planes = 6;
static float g_clip[6][4], g_mat[16];
static int g_failDraw, g_lost, g_texN, g_texFail, g_draws, g_vbRef = 1, g_oldTexRef = 1, g_strideNow = 32;
static struct Tex { void **vt; int ref; DWORD px[64]; } g_tex[16], g_oldTex;
static struct { void **vt; } g_vb, g_ds;
static void *g_curTex = &g_oldTex, *g_curVb = &g_vb;
static void *g_devVt[100], *g_texVt[20], *g_vbVt[4], *g_dsVt[12];
static struct { void **vt; } g_devObj;
static HRESULT __stdcall DCoop(void *d) { (void)d; return g_lost ? 0x88760868 : 0; }
static HRESULT __stdcall DCaps(void *d, DWORD *c) { (void)d; memset(c, 0, 212); c[41] = g_planes; return 0; }
static HRESULT __stdcall DCreateTex(void *d, UINT w, UINT h, UINT l, DWORD u, DWORD f, DWORD p, void **o)
{
    (void)d, (void)u;
    if (g_texFail) return E_FAIL;
    T(w == 8 && h == 8 && l == 1 && f == 21 && p == 1 && g_texN < 16, "the pattern texture");
    g_tex[g_texN].vt = g_texVt, g_tex[g_texN].ref = 1, *o = &g_tex[g_texN++];
    return 0;
}
static HRESULT __stdcall DGetDs(void *d, void **o) { (void)d; *o = &g_ds; return 0; }
static HRESULT __stdcall DsDesc(void *d, FxSurfDesc8 *o) { (void)d; memset(o, 0, sizeof *o); o->fmt = g_dsFmt; return 0; }
static ULONG __stdcall NoRel(void *d) { (void)d; return 1; }
static HRESULT __stdcall DGetVp(void *d, Viewport8 *v) { (void)d; v->x = v->y = 0, v->w = W, v->h = H, v->minZ = 0, v->maxZ = 1; return 0; }
static HRESULT __stdcall DSetClip(void *d, DWORD i, float *p) { (void)d; T(i < 6, "plane"); memcpy(g_clip[i], p, 16); return 0; }
static HRESULT __stdcall DGetClip(void *d, DWORD i, float *p) { (void)d; T(i < 6, "plane"); memcpy(p, g_clip[i], 16); return 0; }
static HRESULT __stdcall DSetRs(void *d, DWORD s, DWORD v) { (void)d; g_rs[s & 255] = v; return 0; }
static HRESULT __stdcall DGetRs(void *d, DWORD s, DWORD *v) { (void)d; *v = g_rs[s & 255]; return 0; }
static HRESULT __stdcall DGetTex(void *d, DWORD s, void **o) { (void)d, (void)s; *o = g_curTex; if (g_curTex) ++((struct Tex *)g_curTex)->ref; return 0; }
static HRESULT __stdcall DSetTex(void *d, DWORD s, void *t) { (void)d, (void)s; g_curTex = t; return 0; }
static HRESULT __stdcall DGetTss(void *d, DWORD s, DWORD t, DWORD *v) { (void)d; *v = g_tss[s][t]; return 0; }
static HRESULT __stdcall DSetTss(void *d, DWORD s, DWORD t, DWORD v) { (void)d; g_tss[s][t] = v; return 0; }
static HRESULT __stdcall DSetVs(void *d, DWORD v) { (void)d; g_vs = v; return 0; }
static HRESULT __stdcall DGetVs(void *d, DWORD *v) { (void)d; *v = g_vs; return 0; }
static HRESULT __stdcall DSetPs(void *d, DWORD v) { (void)d; g_ps = v; return 0; }
static HRESULT __stdcall DGetPs(void *d, DWORD *v) { (void)d; *v = g_ps; return 0; }
static HRESULT __stdcall DSetStream(void *d, UINT i, void *b, UINT s) { (void)d, (void)i; g_curVb = b, g_strideNow = s; return 0; }
static HRESULT __stdcall DGetStream(void *d, UINT i, void **b, UINT *s) { (void)d, (void)i; *b = g_curVb, *s = g_strideNow; if (g_curVb) ++g_vbRef; return 0; }
static ULONG __stdcall TexRel(void *t) { return --((struct Tex *)t)->ref; }
static ULONG __stdcall VbRel(void *t) { (void)t; return --g_vbRef; }
static HRESULT __stdcall TexLock(void *t, UINT l, void *o, const RECT *r, DWORD f) { struct { int pitch; void *bits; } *lr = o; (void)l, (void)r, (void)f; lr->pitch = 32, lr->bits = ((struct Tex *)t)->px; return 0; }
static HRESULT __stdcall TexUnlock(void *t, UINT l) { (void)t, (void)l; return 0; }
static int Cmp(DWORD f, float a, float b) { switch (f) { case 1: return 0; case 2: return a < b; case 3: return a == b; case 4: return a <= b; case 5: return a > b; case 6: return a != b; case 7: return a >= b; } return 1; }
typedef struct { float c[4], rgba[4], u, v, rhw; } V;  // clip space (or screen, rhw set)
static void StOp(BYTE *s, DWORD op) { const BYTE m = (BYTE)g_rs[59]; BYTE v = *s; if (op == 2) v = 0; else if (op == 3) v = (BYTE)g_rs[57]; *s = (BYTE)((*s & ~m) | (v & m)); }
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
            if (pre && g_curTex && g_tss[0][4] == 7) al += (((struct Tex *)g_curTex)->px[((int)floorf(vv * 8 + 1e-3f) & 7) * 8 + ((int)floorf(u * 8 + 1e-3f) & 7)] >> 24) / 255.0f;
            if (al > 1) al = 1;
            if (g_rs[15] && !Cmp(g_rs[25], floorf(al * 255 + 0.5f), (float)g_rs[24])) continue;
            if (g_rs[52] && !Cmp(g_rs[56], (float)(g_rs[57] & g_rs[58]), (float)(g_st[at] & g_rs[58]))) { StOp(&g_st[at], g_rs[53]); continue; }
            if (g_rs[7] && !Cmp(g_rs[23], zz, g_z[at])) { if (g_rs[52]) StOp(&g_st[at], g_rs[54]); continue; }
            if (g_rs[52]) StOp(&g_st[at], g_rs[55]);
            if (g_rs[7] && g_rs[14]) g_z[at] = zz;
            if (g_rs[168]) for (k = 0; k < 3; ++k) g_col[at][k] = g_rs[27] ? g_col[at][k] * (1 - al) + rgba[k] * al : rgba[k];
        }
}
static HRESULT __stdcall DDrawUp(void *d, DWORD type, UINT cnt, const void *data, UINT stride)
{
    const SpVtx *v = data;
    UINT i;
    (void)d;
    ++g_draws, g_curVb = NULL, g_strideNow = 0;  // (Direct3D 8 leaves stream 0 empty)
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
enum { MAXP = 40 };
typedef struct { float p[4][3], rgb[3], alpha; int tile; } Quad;
static struct { Quad q[8]; int n, lit, li, off; } g_partQ[MAXP];
static int g_partCount, g_modelParts;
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
                v[c].rgba[3] = q->alpha, v[c].u = v[c].v = 0, v[c].rhw = 1;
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
static int g_calls[2], g_badRegs, g_passN, g_badStates;
static const BYTE *g_passPart;
static DWORD g_seenEbx, g_seenEdi, g_seenEsi, g_seenArg;
static float g_xmmSeen;
static void __cdecl DrawPart(int lit)
{
    const BYTE *part = (const BYTE *)(ULONG_PTR)g_seenEbx;
    int i, k;
    ++g_calls[lit];
    if (g_seenEsi != 0x12345678 || (lit && g_seenArg != 0x77777777) || (!lit && g_seenEdi != g_seenEbx)) ++g_badRegs;
    if (part == g_passPart) ++g_passN; else g_passPart = part, g_passN = 1;
    for (i = 0; i < g_partCount && PartAt(i) != part; ++i) {}
    T(i < g_partCount, "a known part");
    if (i >= g_partCount) return;
    if (g_vs != 77 || g_ps != 5 || g_curTex != &g_oldTex || !g_rs[168] || g_rs[23] != 7 || g_rs[15]) ++g_badStates;  // the game's own states at its own function
    for (k = 0; k < g_partQ[i].n; ++k) DrawQuad(&g_partQ[i].q[k]);
}
static __declspec(naked) void Target0(void)
{
    __asm {
        mov g_seenEbx, ebx
        mov g_seenEdi, edi
        mov g_seenEsi, esi
        push 0
        call DrawPart
        add esp, 4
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
        call DrawPart
        add esp, 4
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
static float g_doorRec[12] = { 200, 0, -120, 0, 320, 0, -120 };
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
static int NewPart(int li, int lit, int nq) { g_partQ[g_partCount].li = li, g_partQ[g_partCount].lit = lit, g_partQ[g_partCount].n = nq; return g_partCount++; }
enum { P_BACK, P_LEFT, P_RIGHT, P_FAR, P_FLOOR, P_PILLAR, P_DECAL, P_DOOR, P_ITEM };
static void Scene(int pillar)
{
    int i, k, c, at = 0x100, li;
    Quad *q;
    g_partCount = 0;
    // the back wall with its skirting board and the strip of floor before it in one part; a room 1300 x 1300, 420 high; she at 0,0
    i = NewPart(0, 0, 4), q = g_partQ[i].q;
    Wall(q, -600, -420, -100, 600, 0, -100, 0.55f, 0.47f, 0.38f, 14), Wall(q + 1, -600, -40, -94, 600, 0, -94, 0.30f, 0.22f, 0.17f, 10);
    Flat(q + 2, -600, -100, 600, -20, 0, 0.36f, 0.34f, 0.31f, 12), Wall(q + 3, 600, -420, -112, -600, 0, -112, 0.12f, 0.11f, 0.1f, 8);
    i = NewPart(0, 1, 1), Wall(g_partQ[i].q, -600, -420, 1100, -600, 0, -100, 0.42f, 0.44f, 0.36f, 14);
    i = NewPart(0, 0, 1), Wall(g_partQ[i].q, 600, -420, -100, 600, 0, 1100, 0.42f, 0.44f, 0.36f, 14);
    i = NewPart(0, 1, 1), Wall(g_partQ[i].q, -600, -420, 1100, 600, 0, 1100, 0.5f, 0.42f, 0.36f, 14);
    i = NewPart(0, 0, 1), Flat(g_partQ[i].q, -600, -20, 600, 1100, 0, 0.36f, 0.34f, 0.31f, 16);
    i = NewPart(0, 0, 2), q = g_partQ[i].q;
    if (pillar) Wall(q, -45, -420, -170, 45, 0, -170, 0.6f, 0.6f, 0.55f, 6), Wall(q + 1, -45, -420, -110, 45, 0, -110, 0.6f, 0.6f, 0.55f, 6);
    else Wall(q, 380, -420, 500, 470, 0, 500, 0.6f, 0.6f, 0.55f, 6), Wall(q + 1, 380, -420, 590, 470, 0, 590, 0.6f, 0.6f, 0.55f, 6);
    i = NewPart(1, 0, 1), Wall(g_partQ[i].q, -140, -330, -99, 60, -130, -99, 0.45f, 0.06f, 0.05f, 4), g_partQ[i].q[0].alpha = 0.7f;  // a stain on the back wall
    g_modelParts = g_partCount;
    i = NewPart(-1, 1, 1), Wall(g_partQ[i].q, 90, -300, -92, 190, 0, -92, 0.25f, 0.35f, 0.62f, 4);  // a door on the back wall: drawn by the same drawer, not in the lists
    i = NewPart(-1, 0, 1), Wall(g_partQ[i].q, -110, -50, 150, -60, 0, 150, 0.9f, 0.8f, 0.2f, 1);   // an item on the floor beside her, behind the wall for the eye
    memset(g_data, 0, 0x4000);
    *(DWORD *)g_data = 0xFC030001;
    for (li = 0; li < 2; ++li) {
        int head = at, cnt = 0, prev = -1;
        *(int *)(g_data + 8 + 4 * li) = head, at += 0x10;
        for (i = 0; i < g_modelParts; ++i)
            if (g_partQ[i].li == li) {
                float *b;
                if (prev < 0) *(int *)(g_data + head + 4) = at - head; else *(int *)(g_data + prev) = at - prev;
                g_partQ[i].off = prev = at, ++cnt;
                *(int *)(g_data + at + 0x14) = 0x20;
                b = (float *)(g_data + at + 0x20);
                for (k = 0; k < 3; ++k) b[k] = 1e9f, b[4 + k] = -1e9f;
                for (c = 0; c < 4 * g_partQ[i].n; ++c)
                    for (k = 0; k < 3; ++k) { const float v = g_partQ[i].q[c / 4].p[c % 4][k]; if (v < b[k]) b[k] = v; if (v > b[4 + k]) b[4 + k] = v; }
                at += 0x40;
            }
        *(int *)(g_data + head) = cnt;
    }
    at = 0x3000;
    for (i = g_modelParts; i < g_partCount; ++i, at += 0x40) g_partQ[i].off = at;
    g_boxN = 0;
    { const Box b = { { -3000, -2000, -900 }, { 3000, 300, -100 } }, p = { { -45, -420, -170 }, { 45, 300, -110 } }; if (pillar) g_box[g_boxN++] = p; else g_box[g_boxN++] = b; }
}
static const float kBone[14][3] = { { 0, -318, 0 }, { 0, -285, 0 }, { -38, -262, 0 }, { 38, -262, 0 }, { -52, -205, 6 }, { 52, -205, -4 }, { -56, -150, 14 }, { 56, -150, 10 }, { 0, -215, 0 }, { 0, -165, 0 },
                                    { -18, -85, 4 }, { 18, -85, -4 }, { -20, -8, 10 }, { 20, -8, -8 } };
static __declspec(align(16)) float g_bones[25][16];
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
    P[0][0] = h / aspect, P[1][1] = -h, P[2][2] = -10.0f / 59990.0f, P[2][3] = 1, P[3][2] = 600000.0f / 59990.0f;
    MF(0x12E3ED0)[10] = P[2][2], MF(0x12E3ED0)[14] = P[3][2];
    for (i = 0; i < 4; ++i) for (j = 0; j < 4; ++j) for (g_mat[4 * i + j] = 0, k = 0; k < 4; ++k) g_mat[4 * i + j] += v[4 * i + k] * P[k][j];
    memcpy(MF(0xED8510), g_mat, 64);
    StwNoteEye(cam + 12);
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
static void Frame(void)  // a picture as the game draws it: cleared, the lists, the props, her
{
    int i, bits = 0;
    for (i = 0; i < W * H; ++i) g_col[i][0] = 0.55f, g_col[i][1] = 0.62f, g_col[i][2] = 0.75f, g_z[i] = 0, g_st[i] = 0;  // (a bright clear: a hole would show)
    memset(g_rs, 0, sizeof g_rs), memset(g_tss, 0, sizeof g_tss);
    g_rs[7] = 1, g_rs[14] = 1, g_rs[23] = 7, g_rs[168] = 7, g_rs[22] = 2, g_rs[28] = 1, g_rs[9] = 2, g_rs[137] = 0, g_rs[53] = g_rs[54] = g_rs[55] = 1, g_rs[56] = 8, g_rs[58] = g_rs[59] = 0xFFFFFFFF;
    g_tss[0][1] = 4, g_tss[0][2] = 2, g_tss[0][4] = 4, g_tss[0][16] = 2, g_tss[1][1] = 1;
    g_calls[0] = g_calls[1] = g_badRegs = g_passN = g_badStates = 0, g_passPart = NULL;
    for (i = 0; i < g_partCount; ++i) {
        g_rs[14] = g_partQ[i].li != 1, g_rs[27] = g_partQ[i].li == 1;
        memcpy(g_rs0, g_rs, sizeof g_rs), memcpy(g_tss0, g_tss, sizeof g_tss);
        g_curTex = &g_oldTex, g_curVb = &g_vb, g_strideNow = 32, g_oldTex.ref = 1, g_vbRef = 1;
        DrawMap(PartAt(i), g_partQ[i].lit);
        T(!memcmp(g_rs0, g_rs, sizeof g_rs) && !memcmp(g_tss0, g_tss, sizeof g_tss), "part %d: every state is back", i);
        T(g_curTex == &g_oldTex && g_curVb == &g_vb && g_strideNow == 32 && g_oldTex.ref == 1 && g_vbRef == 1 && g_vs == 77 && g_ps == 5, "part %d: texture, stream, shaders, references", i);
        T(g_retA == (g_partQ[i].lit ? 0xAAAA0001u : 0xAAAA0000u) && !g_espDiff, "part %d: what the function leaves (%lX, stack %ld)", i, g_retA, g_espDiff);
    }
    g_rs[14] = 1, g_rs[27] = 0;
    Her();
    for (i = 0; i < W * H; ++i) bits |= g_st[i];
    T(!bits, "the stencil is as the game left it");
    T(!g_badRegs && !g_badStates, "registers %d, states at the game's function %d", g_badRegs, g_badStates);
    ++g_fxFrame, g_clock += 16667;
}
static float (*g_ref)[3], *g_refZ;
static void HerAlone(void) { int i; for (i = 0; i < W * H; ++i) g_z[i] = 0, g_col[i][0] = -1; memset(g_rs, 0, sizeof g_rs); g_rs[7] = g_rs[14] = 1, g_rs[23] = 7, g_rs[168] = 7; Her(); for (i = 0; i < W * H; ++i) g_her[i] = g_col[i][0] >= 0; }
static int Eq(const float *a, const float *b) { return a[0] == b[0] && a[1] == b[1] && a[2] == b[2]; }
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

static LONG WINAPI Boom(EXCEPTION_POINTERS *e)
{
    printf("CRASH %08lX at %p (data %08lX), ebx %08lX esp %08lX, last log: %s\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress,
           (DWORD)e->ExceptionRecord->ExceptionInformation[1], e->ContextRecord->Ebx, e->ContextRecord->Esp, g_last);
    fflush(stdout);
    ExitProcess(3);
}
int main(int argc, char **argv)
{
    static const float at[3] = { 0, -230, 60 }, eyeOut[3] = { 40, -330, -330 }, eyeIn[3] = { 40, -330, -300 };
    static const BYTE kDraw[9] = { 0x55, 0x8B, 0xEC, 0x53, 0x8B, 0x5D, 0x08, 0x56, 0x57 };
    DWORD old;
    int i, k;
    SetUnhandledExceptionFilter(Boom);
    g_col = malloc(PIX * 12), g_ref = malloc(PIX * 12), g_z = malloc(PIX * 4), g_refZ = malloc(PIX * 4), g_st = malloc(PIX), g_her = malloc(PIX);
    if (!g_col || !g_ref || !g_z || !g_refZ || !g_st || !g_her || (ULONG_PTR)g_arena > 0x400000 || (ULONG_PTR)g_arena + sizeof g_arena < 0x139A000) {
        printf("the stand-in's memory is not where the game's is (%p)\n", (void *)g_arena);
        return 2;
    }
    VirtualProtect((void *)0x400000, 0x1000000, PAGE_EXECUTE_READWRITE, &old);
    g_data = (BYTE *)(ULONG_PTR)0x1390000;
    // the drawer: push ebp / mov ebp, esp / push ebx / mov ebx, [ebp+8] / push esi / push edi / mov esi, mark / mov edi, ebx / cmp [ebp+C], 0 / jne lit / jmp 42490E
    {
        static const BYTE body[] = { 0xBE, 0x78, 0x56, 0x34, 0x12, 0x8B, 0xFB, 0x83, 0x7D, 0x0C, 0x00 }, lit[] = { 0x68, 0x77, 0x77, 0x77, 0x77, 0xEB, 0x0E },
                          skip[] = { 0xEB, 0x05 }, end[] = { 0x5F, 0x5E, 0x5B, 0x5D, 0xC3 };
        BYTE b[6] = { 0x0F, 0x85 };
        DWORD r = 0x424900 - (0x424844 + 6);
        Put(0x424830, kDraw, 9), Put(0x424839, body, sizeof body), memcpy(b + 2, &r, 4), Put(0x424844, b, 6), Jmp(0x42484A, (void *)0x42490E);
        Put(0x424900, lit, sizeof lit), Put(0x42490E, kStwSite[0].b, 5), Put(0x424913, skip, 2), Put(0x424915, kStwSite[1].b, 5), Put(0x42491A, end, 5);
        Jmp(0x424580, Target0), Jmp(0x4246D0, Target1);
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
    g_texVt[2] = TexRel, g_texVt[16] = TexLock, g_texVt[17] = TexUnlock, g_vbVt[2] = VbRel, g_dsVt[2] = NoRel, g_dsVt[8] = DsDesc;
    g_devObj.vt = g_devVt, g_dev = &g_devObj, g_oldTex.vt = g_texVt, g_vb.vt = g_vbVt, g_ds.vt = g_dsVt;
    // her place and bones, the room
    M(0xFD5A90) = 2, M(0xFD5A94) = 5, M(0xFD6C5C) = (DWORD)(ULONG_PTR)g_data, M(0xFD6C70) = 0;
    MF(0x10A0F60)[0] = MF(0x10A0F60)[1] = MF(0x10A0F60)[2] = 0;
    for (i = 0; i < 25; ++i) memcpy(&g_bones[i][12], kBone[i % 14], 12);
    M(0x10A0F20 + 0x1B0) = 0x1398000, M(0x1398000 + 0xC0) = (DWORD)(ULONG_PTR)g_bones, M(0x1398000 + 0xE0) = 0x1399000, M(0x1399000 + 0x14) = 25;
    g_cam.on = 1;

    // ---- the start value: a new key, Wide for everybody, one log line says so
    StwReadIni(1);
    T(g_stwMode == STW_WIDE && strstr(g_all, "See Through Walls is new and starts at Wide for everybody"), "the start value and its line");
    g_all[0] = 0, StwReadIni(1);
    T(!g_all[0], "said once: the key is there now");
    strcpy(g_ini, "off"), StwReadIni(0);
    T(g_stwMode == STW_OFF, "an outside edit is read again");

    if (argc > 2 && !strcmp(argv[1], "still")) {  // the pictures for the stills
        static const char *const kL[4] = { "off", "small", "wide", "widepillar" };
        static const struct { const char *name; int look, dof; } kV[6] = { { "plain", HBT_STOCK, 0 }, { "thermal", HBT_THERMAL, 0 }, { "spirit", HBT_SPIRIT, 0 }, { "nv", HBT_NV, 0 }, { "mono", HBT_MONO, 0 }, { "dof", HBT_STOCK, 1 } };
        char s[64];
        W = 960, H = 540;
        for (k = 0; k < 4; ++k)
            for (i = 0; i < 6; ++i) {
                float e[3] = { 40, -330, -72 };  // Off: the eye where the old rule puts it: 30 before the wall
                Scene(k == 3), g_look = kV[i].look, g_dofPlay = kV[i].dof, g_stwMode = k > 2 ? 2 : k, StwApply();
                if (k) memcpy(e, k == 3 ? eyeIn : eyeOut, 12);
                Eye(e, at, 16 / 9.0f), Eye(e, at, 16 / 9.0f), Settle();
                sprintf(s, "%s_%s", kL[k], kV[i].name), Shot(argv[2], s);
            }
        for (i = 0; i < 9; ++i) {  // the eye goes back through the wall
            const float e[3] = { 40, -330, -60.0f - 30 * i };
            Scene(0), g_look = 0, g_dofPlay = 0, g_stwMode = 2, StwApply(), Eye(e, at, 16 / 9.0f), Eye(e, at, 16 / 9.0f), Settle();
            sprintf(s, "walk_%d", i), Shot(argv[2], s);
        }
        printf("stills written, %d failed\n", bad);
        return bad != 0;
    }

    // ---- Off: the game's bytes, the game's picture
    Scene(0), Eye(eyeOut, at, 16 / 9.0f), Eye(eyeOut, at, 16 / 9.0f), HerAlone();
    StwTick();
    T(!g_stwIn && StwSiteStock(0) && StwSiteStock(1) && !g_pokes, "Off writes nothing");
    T(StwCamMode() == STW_OFF, "Off: the old camera rule");
    g_draws = 0, Frame();
    memcpy(g_ref, g_col, PIX * 12), memcpy(g_refZ, g_z, PIX * 4);
    T(!g_draws && g_calls[0] + g_calls[1] == g_partCount, "Off: one draw a part");
    for (i = k = 0; i < W * H; ++i) k += g_her[i] && !Eq(g_col[i], g_ref[i]);
    // ---- Wide, the eye behind the wall
    for (k = STW_SMALL; k <= STW_WIDE; ++k) {
        int seen = 0, her = 0, out = 0, diff = 0, bright = 0, doorDiff = 0, itemSeen = 0, x, y, look;
        for (look = 0; look < HBT_N; ++look) {
            g_look = look, g_stwMode = k, StwTick();
            T(g_stwIn && StwSiteOurs(0) && StwSiteOurs(1), "our calls are in");
            T(StwCamMode() == STW_OFF || look || k == STW_WIDE, "the eye keeps the old rule until a picture has shown that it works");
            Settle();
            T(StwCamMode() == k && g_stwF.act && g_stwF.pl.outside, "it acts");
            T(g_texN == 2, "two small textures, once: %d", g_texN);
            T(g_calls[0] + g_calls[1] > g_partCount && g_calls[0] + g_calls[1] <= g_partCount + 9, "%d draws", g_calls[0] + g_calls[1]);
            for (y = 0; y < H; ++y)
                for (x = 0; x < W; ++x) {
                    const int p = y * W + x;
                    const float c = StwCover(&g_stwF.oval, kStwRim[g_stwF.look].rim, (float)x + 0.5f, (float)y + 0.5f), dx = ((float)x + 0.5f - g_stwF.oval.cx) / (g_stwF.oval.rx + 2), dy = ((float)y + 0.5f - g_stwF.oval.cy) / (g_stwF.oval.ry + 2);
                    if (dx * dx + dy * dy > 1 && g_refZ[p] > 0) out++, diff += !Eq(g_col[p], g_ref[p]);
                    if (g_her[p]) ++her, seen += c >= 1 && !Eq(g_col[p], g_ref[p]);
                    if (g_col[p][2] > 0.74f && g_col[p][0] < 0.56f && g_col[p][0] > 0.54f) ++bright;
                    if (g_ref[p][2] > 0.45f && g_ref[p][0] < 0.27f && g_ref[p][2] < 0.7f) doorDiff += !Eq(g_col[p], g_ref[p]);  // the door's blue
                    if (g_col[p][0] > 0.7f && g_col[p][2] < 0.25f) ++itemSeen;
                }
        }
        T(out > 100 && !diff, "mode %d: %d of %d pixels outside the opening differ from the game's own", k, diff, out);
        T(seen > her * 85 / 100, "mode %d: she is seen: %d of %d", k, seen, her);
        T(!bright, "mode %d: %d pixels of the bright clear show", k, bright);
        T(!doorDiff, "mode %d: the door changed in %d pixels", k, doorDiff);
        T(itemSeen > 50, "mode %d: the item is there: %d", k, itemSeen);
    }
    // ---- the fog's colour outside
    g_look = 0;
    for (i = 0; i < 3; ++i) StwFogNote(0x808890), Frame();
    for (i = k = 0; i < W * H; ++i) k += fabsf(g_col[i][0] - 0x80 / 255.0f) < 0.004f && fabsf(g_col[i][2] - 0x90 / 255.0f) < 0.004f;
    T(k > 100, "the outside takes the fog's colour: %d pixels", k);
    // ---- sight tests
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
    // ---- the eye passes the wall: no picture is filled by the wall round a small hole
    Eye(eyeIn, at, 16 / 9.0f);
    {
        int worst = 0, z;
        const float e0[3] = { 30, -320, -70 };
        Eye(e0, at, 16 / 9.0f), Eye(e0, at, 16 / 9.0f), Settle();
        for (z = 70; z < 330; z += 12) {  // a fast camera: 12 units a picture
            const float e[3] = { 30, -320, (float)-z };
            int wall = 0;
            Eye(e, at, 16 / 9.0f), Frame();
            for (i = 0; i < W * H; ++i) wall += g_col[i][0] < 0.125f && g_col[i][0] > 0.06f;  // the wall's outer face
            if (z < 180 && wall > worst) worst = wall;
        }
        T(worst < W * H / 3, "the wall's outer face fills at most %d of %d pixels just past it", worst, W * H);
    }
    // ---- a pillar in the room
    Scene(1), Eye(eyeIn, at, 16 / 9.0f), Eye(eyeIn, at, 16 / 9.0f);
    { const float e[3] = { 0, -300, -300 }; Eye(e, at, 16 / 9.0f), Eye(e, at, 16 / 9.0f), HerAlone(), Settle(); }
    for (i = k = 0; i < W * H; ++i) k += g_her[i] && fabsf(g_col[i][0] - g_col[i][1]) < 0.02f && g_col[i][0] > 0.45f && g_col[i][2] < 0.56f;
    T(g_stwF.pl.blocked && !g_stwF.pl.outside && k < 6, "a pillar before her opens (%d of its pixels left on her)", k);
    // ---- not our picture: another camera, first person, the walls' depth redraw, another matrix
    StwNoteEye(NULL), StwNoteEye(NULL), Frame();
    T(!g_stwF.act && g_calls[0] + g_calls[1] == g_partCount, "another camera is shown: nothing opens");
    Scene(0), Eye(eyeOut, at, 16 / 9.0f), Eye(eyeOut, at, 16 / 9.0f), g_dofHfGameHeld = 1, Frame(), g_dofHfGameHeld = 0;
    T(g_calls[0] + g_calls[1] == g_partCount, "the walls' depth is drawn from whole parts");
    g_draws = 0, MF(0xED8510)[0] = -MF(0xED8510)[0], Frame(), T(!g_draws, "a mirrored matrix: nothing opens"), MF(0xED8510)[0] = -MF(0xED8510)[0];
    // ---- the stencil or clip planes in use at a part: it is drawn whole
    for (i = 0; i < 24; ++i) g_clip[i / 4][i % 4] = (float)(100 + i);  // somebody's planes, none of them on
    Settle(), i = g_calls[0] + g_calls[1], T(i > g_partCount, "opens");
    for (i = k = 0; i < 24; ++i) k += g_clip[i / 4][i % 4] != (float)(100 + i);
    T(!k && !g_rs[152], "the clip planes stand as before (%d numbers do not)", k);
    g_rs[152] = 1, g_calls[0] = g_calls[1] = 0, DrawMap(PartAt(P_BACK), 0), T(g_calls[0] == 1 && g_rs[152] == 1, "clip planes in use: whole");
    g_rs[152] = 0, g_rs[52] = 1, g_calls[0] = 0, DrawMap(PartAt(P_BACK), 0), T(g_calls[0] == 1 && g_rs[52] == 1, "the stencil in use: whole"), g_rs[52] = 0;
    // ---- a lost device costs nothing, a device that fails switches it off
    g_lost = 1, Frame(), Frame(), Frame(), Frame(), g_lost = 0;
    T(!g_stwFault, "a lost device is not our fault");
    Settle(), T(g_stwF.act && !g_stwFault, "and it goes on");
    StwTick(), T(g_stwIn, "in");
    g_failDraw = 1, g_anoms = 0;
    for (i = 0; i < 6; ++i) Frame(), StwTick();
    g_failDraw = 0;
    T(g_stwFault && g_anoms == 1 && StwCamMode() == STW_OFF && !g_stwIn && StwSiteStock(0) && StwSiteStock(1), "failed draws: off, the game's bytes, one line (%d)", g_anoms);
    Frame();
    T(StwDead() && !strcmp(Txt(StwDesc()), OLW_OFF_SESSION), "the row says so");
    // ---- fewer stencil bits, fewer planes: off before anything is opened
    g_stwFault = g_stwFails = 0, g_dsFmt = 80, StwTick(), Frame(), StwTick();
    T(g_stwFault && StwSiteStock(0) && strstr(g_last, "back at"), "D16: off");
    g_dsFmt = 75, g_stwFault = 0, g_stwDev = NULL, g_planes = 0, StwTick(), Frame(), StwTick();
    T(g_stwFault && StwSiteStock(1), "no clip planes: off");
    g_planes = 6, g_stwFault = 0, g_stwDev = NULL, g_texN = 0, StwTick(), Frame();
    T(g_stwF.act && !g_stwFault, "a new device: on again");
    {   // ---- a new device: the older one's patterns are given back once; one that is gone already is forgotten, not a fault of ours
        struct Tex *was[STWX_N];
        for (i = k = 0; i < STWX_N; ++i) was[i] = (struct Tex *)g_stwTex[i], k += was[i] && was[i]->ref == 1;
        T(k == STWX_N, "each pattern is held once (%d of %d)", k, STWX_N);
        g_stwDev = NULL, StwTick(), Frame();
        for (i = k = 0; i < STWX_N; ++i) k += was[i]->ref == 0 && g_stwTex[i] && g_stwTex[i] != (void *)was[i];
        T(k == STWX_N && g_stwF.act && !g_stwFault, "a new device: given back and made again (%d of %d)", k, STWX_N);
        g_stwTex[0] = (void *)8, g_stwDev = NULL, StwTick(), Frame();
        T(g_stwTex[0] && g_stwTex[0] != (void *)8 && g_stwF.act && !g_stwFault, "a pattern that is gone: forgotten");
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
    // ---- a door holds the eye, a wall does not, something loose holds it
    {
        const float pl[4] = { 0, 0, 1, 100 }, door[3] = { 260, -200, -100 }, wall[3] = { -200, -200, -100 }, loose[3] = { -200, -200, 300 }, lp[4] = { 0, 0, 1, -300 };
        T(StwThing(NULL, door, pl) == 1 && StwThing(NULL, wall, pl) == 0 && StwThing(NULL, loose, lp) == 1, "door / wall / loose");
    }
    // ---- other bytes: nothing is written, one line, off
    StwSet(STW_OFF, "test");
    ((BYTE *)0x424915)[1] = 0x11, g_pokes = g_anoms = 0, g_all[0] = 0, StwSet(STW_WIDE, "test"), StwTick(), StwTick();
    T(g_stwRefused && !g_stwIn && !g_pokes && g_anoms == 1 && StwSiteStock(0) && strstr(g_all, "00424915") && StwCamMode() == STW_OFF, "other bytes: off, one line (%d writes, %d lines)", g_pokes, g_anoms);
    Put(0x424915, kStwSite[1].b, 5), g_stwRefused = 0;
    Jmp(0x42490E, (void *)0x5000000), *(BYTE *)0x42490E = 0xE8, g_camPe = (HMODULE)0x4F00000, g_camPeLo = 0x4F00000, g_camPeHi = 0x5100000, g_pokes = 0, StwTick();
    T(g_stwRefused && !g_pokes && strstr(g_last, "Playable Eileen's hook"), "Playable Eileen's hook is named, and stays");
    Put(0x42490E, kStwSite[0].b, 5), g_stwRefused = 0;
    g_pokeFail = 1, StwTick(), g_pokeFail = 0, T(g_stwRefused && !g_stwIn && StwSiteStock(0) && StwSiteStock(1), "a write that fails: off");
    printf("walls_host_test: %d checks, %d failed: %s\n", n, bad, bad ? "FAILED" : "PASSED");
    return bad != 0;
}
