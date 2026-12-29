// v3.86 PV: src\pvfog.inc (the page's fog) run as it ships on a stand-in Direct3D 8 device: a software one that keeps every state,
// counts references and draws the fixed-function stages into a small picture. Checked: what is drawn against the live fog functions,
// every device state put back, no texture leaked, the page's life (open, rows, leave, F7), a new device, another screen size,
// a missing / damaged / foreign .depth, a failed texture and a failed draw. argv: <the shipped set without extension> <scratch folder>
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/fog_sim.h"
#include "../src/fogtype_sim.h"  // v3.89 FB
#include "../src/foglit_sim.h"
#include "../src/fogwisp_sim.h"
#include "../src/preview_sim.h"
#include "../src/pvlayer_sim.h"
#include "../src/pvmine_sim.h"
#include "../src/dof_sim.h"      // v3.86 PV2: pvlive.inc
#include "../src/shadows_sim.h"
#include "../src/post_sim.h"
static int g_n, g_fail;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// ---------------------------------------------------------------- the stand-in device
enum { MAXW = 1280, MAXH = 720 };
typedef struct Tex { void **vt; int ref, w, h; BYTE *px; } Tex;
typedef struct { void **vt; DWORD rs[256], tss[8][32], vs, ps; Tex *tex[8]; void *vb; UINT stride; float vp[6]; } Dev;
static float g_fb[MAXH][MAXW][3];
static int g_glowOk;  // v3.86 PV2: the lamp glow's near pass is added
static int g_texAlive, g_draws, g_failTex, g_failDraw, g_nan;
static void *g_devPtr;
#define DEV g_devPtr
#define VT(o, i) ((*(void ***)(o))[i])
enum { VT_RELEASE = 2 };
typedef ULONG(STDMETHODCALLTYPE *Release_t)(void *);
typedef struct { DWORD x, y, w, h; float minZ, maxZ; } Viewport8;
typedef HRESULT(STDMETHODCALLTYPE *Viewport_t)(void *, Viewport8 *);
static int g_sw = 640, g_sh = 360;
static float FxW(void) { return (float)g_sw; }
static float FxH(void) { return (float)g_sh; }
// logging
static char g_log[64][400];
static int g_nlog, g_anom;
static void LogPut(const char *f, va_list a) { if (g_nlog < 64) _vsnprintf(g_log[g_nlog++], 399, f, a); }
static void Log(const char *f, ...) { va_list a; va_start(a, f); LogPut(f, a); va_end(a); }
static void LogV(const char *f, ...) { va_list a; va_start(a, f); LogPut(f, a); va_end(a); }
static void LogAnomaly(const char *t, const char *f, ...) { va_list a; (void)t; ++g_anom; va_start(a, f); LogPut(f, a); va_end(a); }
static int LogQuota(volatile LONG *n, LONG max) { return InterlockedIncrement(n) <= max; }
static int Said(const char *s) { int i, k = 0; for (i = 0; i < g_nlog; ++i) k += strstr(g_log[i], s) != NULL; return k; }

static ULONG STDMETHODCALLTYPE TRelease(void *t)
{
    Tex *x = (Tex *)t;
    if (--x->ref == 0) { free(x->px), free(x), --g_texAlive; return 0; }
    return (ULONG)x->ref;
}
static HRESULT STDMETHODCALLTYPE TLock(void *t, UINT l, void *lr, const RECT *r, DWORD f)
{
    struct { int pitch; BYTE *bits; } *o = lr;
    (void)l, (void)r, (void)f;
    o->pitch = ((Tex *)t)->w * 4, o->bits = ((Tex *)t)->px;
    return 0;
}
static HRESULT STDMETHODCALLTYPE TUnlock(void *t, UINT l) { (void)t, (void)l; return 0; }
static void *g_tvt[24];
static Tex *TexNew(int w, int h)
{
    Tex *t = (Tex *)calloc(1, sizeof *t);
    t->vt = g_tvt, t->ref = 1, t->w = w, t->h = h, t->px = (BYTE *)calloc((size_t)w * h, 4), ++g_texAlive;
    return t;
}
static HRESULT STDMETHODCALLTYPE DCreateTex(void *d, UINT w, UINT h, UINT lv, DWORD u, DWORD fmt, DWORD pool, void **out)
{
    (void)d, (void)lv, (void)u;
    CHECK(fmt == 21 && pool == 1, "the maps are MANAGED A8R8G8B8 (%lu, %lu)", fmt, pool);
    if (g_failTex) return E_FAIL;
    *out = TexNew((int)w, (int)h);
    return 0;
}
static HRESULT STDMETHODCALLTYPE DSetRS(void *d, DWORD s, DWORD v) { ((Dev *)d)->rs[s & 255] = v; return 0; }
static HRESULT STDMETHODCALLTYPE DGetRS(void *d, DWORD s, DWORD *v) { *v = ((Dev *)d)->rs[s & 255]; return 0; }
static HRESULT STDMETHODCALLTYPE DSetTSS(void *d, DWORD s, DWORD t, DWORD v) { ((Dev *)d)->tss[s & 7][t & 31] = v; return 0; }
static HRESULT STDMETHODCALLTYPE DGetTSS(void *d, DWORD s, DWORD t, DWORD *v) { *v = ((Dev *)d)->tss[s & 7][t & 31]; return 0; }
static HRESULT STDMETHODCALLTYPE DGetTex(void *d, DWORD s, void **o) { Tex *t = ((Dev *)d)->tex[s & 7]; if (t) ++t->ref; *o = t; return 0; }
static HRESULT STDMETHODCALLTYPE DSetTex(void *d, DWORD s, void *o)
{
    Dev *v = (Dev *)d;
    if (o) ++((Tex *)o)->ref;
    if (v->tex[s & 7]) TRelease(v->tex[s & 7]);
    v->tex[s & 7] = (Tex *)o;
    return 0;
}
static HRESULT STDMETHODCALLTYPE DSetVS(void *d, DWORD v) { ((Dev *)d)->vs = v; return 0; }
static HRESULT STDMETHODCALLTYPE DGetVS(void *d, DWORD *v) { *v = ((Dev *)d)->vs; return 0; }
static HRESULT STDMETHODCALLTYPE DSetPS(void *d, DWORD v) { ((Dev *)d)->ps = v; return 0; }
static HRESULT STDMETHODCALLTYPE DGetPS(void *d, DWORD *v) { *v = ((Dev *)d)->ps; return 0; }
static HRESULT STDMETHODCALLTYPE DSetStream(void *d, UINT i, void *b, UINT s) { (void)i; ((Dev *)d)->vb = b, ((Dev *)d)->stride = s; return 0; }
static HRESULT __stdcall DSetIx(void *d, void *b, UINT n) { (void)d, (void)b, (void)n; return 0; }
static HRESULT __stdcall DGetIx(void *d, void **b, UINT *n) { (void)d; *b = NULL, *n = 0; return 0; }
static HRESULT STDMETHODCALLTYPE DGetStream(void *d, UINT i, void **b, UINT *s) { (void)i; *b = ((Dev *)d)->vb, *s = ((Dev *)d)->stride; return 0; }
static HRESULT STDMETHODCALLTYPE DVp(void *d, Viewport8 *v) { memcpy(((Dev *)d)->vp, v, sizeof *v); return 0; }
static HRESULT STDMETHODCALLTYPE DGetVp(void *d, Viewport8 *v) { memcpy(v, ((Dev *)d)->vp, sizeof *v); return 0; }
static HRESULT STDMETHODCALLTYPE DPsc(void *d, DWORD r, void *p, DWORD n) { (void)d, (void)r, (void)p, (void)n; return 0; }
static void Sample(const Dev *d, int st, float u, float v, float o[4])  // bilinear, WRAP or CLAMP; b g r a 0 .. 1
{
    const Tex *t = d->tex[st];
    float fx = u * t->w - 0.5f, fy = v * t->h - 0.5f;
    int x0 = (int)floorf(fx), y0 = (int)floorf(fy), i, j, c;
    fx -= x0, fy -= y0;
    o[0] = o[1] = o[2] = o[3] = 0.0f;
    for (j = 0; j < 2; ++j)
        for (i = 0; i < 2; ++i) {
            int x = x0 + i, y = y0 + j;
            const float w = (i ? fx : 1 - fx) * (j ? fy : 1 - fy);
            if (d->tss[st][13] == 1) x = ((x % t->w) + t->w) % t->w; else x = x < 0 ? 0 : x >= t->w ? t->w - 1 : x;
            if (d->tss[st][14] == 1) y = ((y % t->h) + t->h) % t->h; else y = y < 0 ? 0 : y >= t->h ? t->h - 1 : y;
            for (c = 0; c < 4; ++c) o[c] += w * t->px[(y * t->w + x) * 4 + c] / 255.0f;
        }
}
static float Arg(DWORD a, float diff, float cur, float tex) { return a == 0 ? diff : a == 1 ? cur : a == 2 ? tex : -99.0f; }
static float Op(DWORD op, float a, float b) { return op == 2 ? a : op == 3 ? b : op == 4 ? a * b : op == 7 && a >= 0 && b >= 0 ? min(1.0f, a + b) : -99.0f; }
static HRESULT STDMETHODCALLTYPE DDrawUP(void *dd, DWORD prim, UINT n, const void *vtx, UINT stride)  // TRIANGLELIST, XYZRHW
{
    Dev *d = (Dev *)dd;
    const int ntc = (int)(d->vs >> 8 & 15);
    const BYTE *p = (const BYTE *)vtx;
    UINT t;
    ++g_draws;
    d->vb = NULL, d->stride = 0;  // (as Direct3D 8 does)
    if (g_failDraw) return E_FAIL;
    CHECK(prim == 4 && d->ps == 0 && (d->vs & 0xFF) == 0x44 && stride == 20u + 8u * ntc, "a draw's vertex layout (%lX, %u)", d->vs, stride);
    CHECK(d->rs[27] == 1 && d->rs[19] == 5 && (d->rs[20] == 6 || (g_glowOk && d->rs[20] == 2)) && !d->rs[7] && !d->rs[14] && !d->rs[28] && d->rs[168] == 7, "blended, no depth, no alpha write");
    for (t = 0; t < n; ++t) {
        const float *v[3];
        float area, x0, x1, y0, y1;
        int x, y, i;
        for (i = 0; i < 3; ++i) v[i] = (const float *)(p + (t * 3 + i) * stride);
        for (i = 0; i < 3; ++i) if (!_finite(v[i][0]) || !_finite(v[i][1]) || v[i][3] != 1.0f) ++g_nan;
        area = (v[1][0] - v[0][0]) * (v[2][1] - v[0][1]) - (v[2][0] - v[0][0]) * (v[1][1] - v[0][1]);
        if (fabsf(area) < 1e-6f) continue;
        x0 = min(v[0][0], min(v[1][0], v[2][0])), x1 = max(v[0][0], max(v[1][0], v[2][0]));
        y0 = min(v[0][1], min(v[1][1], v[2][1])), y1 = max(v[0][1], max(v[1][1], v[2][1]));
        for (y = max(0, (int)ceilf(y0)); y < g_sh && y <= y1; ++y)
            for (x = max(0, (int)ceilf(x0)); x < g_sw && x <= x1; ++x) {
                const float l1 = ((x - v[0][0]) * (v[2][1] - v[0][1]) - (v[2][0] - v[0][0]) * (y - v[0][1])) / area;
                const float l2 = ((v[1][0] - v[0][0]) * (y - v[0][1]) - (x - v[0][0]) * (v[1][1] - v[0][1])) / area, l0 = 1 - l1 - l2;
                float df[4], cur[4], tx[4], uv[2];
                int st, c;
                if (l0 < 0 || l1 < 0 || l2 < 0 || (l0 == 0 && area < 0) || ((l1 == 0 || l2 == 0) && area < 0)) continue;  // (an edge: one side)
                for (c = 0; c < 4; ++c) {
                    const float k[3] = { (float)((const BYTE *)&v[0][4])[c], (float)((const BYTE *)&v[1][4])[c], (float)((const BYTE *)&v[2][4])[c] };
                    cur[c] = df[c] = (l0 * k[0] + l1 * k[1] + l2 * k[2]) / 255.0f;
                }
                for (st = 0; st < 3 && d->tss[st][1] != 1; ++st) {
                    const int tc = (int)d->tss[st][11];
                    if (tc >= ntc) { ++g_nan; break; }
                    for (c = 0; c < 2; ++c) uv[c] = l0 * v[0][5 + tc * 2 + c] + l1 * v[1][5 + tc * 2 + c] + l2 * v[2][5 + tc * 2 + c];
                    if (d->tex[st]) Sample(d, st, uv[0], uv[1], tx); else tx[0] = tx[1] = tx[2] = tx[3] = 1.0f;
                    for (c = 0; c < 4; ++c) {
                        const int a = c == 3 ? 3 : 0;
                        cur[c] = Op(d->tss[st][1 + a], Arg(d->tss[st][2 + a], df[c], cur[c], tx[c]), Arg(d->tss[st][3 + a], df[c], cur[c], tx[c]));
                        if (cur[c] < -1.0f) ++g_nan, cur[c] = 0;
                    }
                }
                for (c = 0; c < 3; ++c) g_fb[y][x][c] = d->rs[20] == 2 ? min(1.0f, cur[c] * cur[3] + g_fb[y][x][c]) : cur[c] * cur[3] + g_fb[y][x][c] * (1 - cur[3]);
            }
    }
    return 0;
}
static void *g_dvt[100];
static void DevInit(Dev *d)
{
    int i, j;
    memset(d, 0, sizeof *d);
    for (i = 0; i < 256; ++i) d->rs[i] = 1000u + i;  // (values of its own: a state not put back shows)
    for (i = 0; i < 8; ++i) for (j = 0; j < 32; ++j) d->tss[i][j] = 5000u + i * 100 + j;
    d->vt = g_dvt, d->vs = 77, d->ps = 78, d->stride = 44;
    d->vp[0] = 0;
    { Viewport8 v = { 3, 4, 50, 60, 0.0f, 1.0f }; memcpy(d->vp, &v, sizeof v); }
}

static void Tables(void)
{
    g_tvt[2] = (void *)TRelease, g_tvt[16] = (void *)TLock, g_tvt[17] = (void *)TUnlock;
    g_dvt[20] = (void *)DCreateTex, g_dvt[40] = (void *)DVp, g_dvt[41] = (void *)DGetVp, g_dvt[50] = (void *)DSetRS, g_dvt[51] = (void *)DGetRS;
    g_dvt[60] = (void *)DGetTex, g_dvt[61] = (void *)DSetTex, g_dvt[62] = (void *)DGetTSS, g_dvt[63] = (void *)DSetTSS, g_dvt[72] = (void *)DDrawUP;
    g_dvt[85] = (void *)DSetIx, g_dvt[86] = (void *)DGetIx;  // v3.93.1 PASS: FxRestore names the indices again
    g_dvt[76] = (void *)DSetVS, g_dvt[77] = (void *)DGetVS, g_dvt[83] = (void *)DSetStream, g_dvt[84] = (void *)DGetStream, g_dvt[88] = (void *)DSetPS;
    g_dvt[89] = (void *)DGetPS, g_dvt[91] = (void *)DPsc, g_dvt[92] = (void *)DPsc;
}

// ---------------------------------------------------------------- what pvfog.inc stands on
#include "out/pvfog_slice.h"
enum { FXF_NV = 5, FXF_NVMONO = 6, FXF_THERMAL = 7, FXF_GHOST = 8, FXF_IRFILM = 11, FXF_SKETCH = 12, FXX_SMOKE = 1, FXR_STYLE_COMPLEX = 1 };
static struct { int shown; } g_pvFade;
static int g_pvLayLast[2][PVL_SET_N], g_pvStockKind = PVK_SHIPPED, g_pvBack = PVB_STOCKPIC, g_fxFading, g_fogFailed, g_fogCplxOff;
static volatile LONG g_fxFrame = 100, g_pvBackFrame = 100, g_pvQLay;
static LONG g_fogGround, g_fogWisps;
static char g_fxPrevPath[MAX_PATH], g_pvStockPath[MAX_PATH], g_pvShipPath[MAX_PATH];
static UINT g_fxPrevW, g_fxPrevH, g_pvStockW, g_pvStockH;
static void *g_fogNoise, *g_smoke;
static int g_style, g_shown = 1, g_filter, g_envPage, g_noNoise, g_devChecks;
static float g_secs = 10.0f;
// v3.89 FB: the four rows as dof.inc keeps them; Rows() below still speaks v3.88's words (they become Custom, as FogMigrate does)
static volatile LONG g_fogRow[4], g_fogCol, g_fogCeil;
static int g_fogCutscenes;  // (pvlive_host.h)
static int FogR302Now(int room302, int phase) { return FogR302Step(0, room302, phase, g_fogCutscenes, 0); }  // v3.102.0 SC302 (fog.inc: a camera from outside)
static void *g_fogTyNoise;
static int g_fogTyKey, g_fogTyBad;
static void Log(const char *f, ...);
static int FogRowGet(int r) { return r == 2 && g_fogRow[0] == FTY_CUSTOM ? (int)g_fogCol + 1 : (int)g_fogRow[r]; }
static int FxrFogStyle(void);
#include "out/pvlook_slice.h"
static int FxrFogStyle(void) { return g_style; }
static int FxPageShown(void) { return g_shown; }
static int PvPageFilter(void) { return g_filter; }
static int PvLeaveFilter(void) { return g_filter; }
static int PvPageEnv(void) { return g_envPage; }
static int FxOnBackBuffer(void *d) { (void)d; return 1; }
static void FxDeviceCheck(void *d) { (void)d; ++g_devChecks; }
static void DofDevCheck(void *d) { (void)d; }
static int FogNoiseTex(void *d) { (void)d; return !g_noNoise; }
static void *FxTexture(void *d, int id) { (void)d, (void)id; return g_smoke; }
static float FxSecs(void) { return g_secs; }
static const char *PvBackName(int b) { return b == PVB_STOCKPIC ? "the stock picture" : b == PVB_PICTURE ? "the preview picture" : "?"; }
static int g_picN;         // v3.86 MERGE1: post.inc PpFogPicture (unit BL): what Bloom is told of the fog on the picture
static unsigned g_picRgb;
static float g_picTop;
static void PpFogPictureReal(unsigned rgb, float top);
static void PpFogPicture(unsigned rgb, float top) { ++g_picN, g_picRgb = rgb, g_picTop = top, PpFogPictureReal(rgb, top); }
#include "../src/pvfog.inc"
#include "pvlive_host.h"  // v3.86 PV2: a stand-in game frame, pvlive.inc itself, its checks (LiveTests) and its stills (LiveStill)

// ---------------------------------------------------------------- the checks
static Dev g_d, g_d2;
static void Frame(float a)  // one page frame over a mid-grey picture
{
    int x, y, c;
    for (y = 0; y < g_sh; ++y) for (x = 0; x < g_sw; ++x) for (c = 0; c < 3; ++c) g_fb[y][x][c] = 0.25f;
    ++g_fxFrame, g_pvBackFrame = g_fxFrame, g_secs += 1.0f / 30.0f, g_draws = 0, g_picN = 0;
    PvFogOver(a);
    PvFogFrameEnd(g_shown);
}
static void Same(const Dev *was, const char *what)  // every state as before the draw
{
    Dev *d = (Dev *)DEV;
    int i, j, bad = 0;
    for (i = 0; i < 256; ++i) if (d->rs[i] != was->rs[i]) ++bad, printf("  render state %d: %lu, was %lu\n", i, d->rs[i], was->rs[i]);
    for (i = 0; i < 8; ++i) for (j = 0; j < 32; ++j) if (d->tss[i][j] != was->tss[i][j]) ++bad, printf("  stage %d state %d: %lu, was %lu\n", i, j, d->tss[i][j], was->tss[i][j]);
    for (i = 0; i < 8; ++i) if (d->tex[i] != was->tex[i]) ++bad, printf("  texture %d\n", i);
    if (d->vs != was->vs || d->ps != was->ps || d->stride != was->stride || memcmp(d->vp, was->vp, sizeof d->vp)) ++bad, printf("  shader, stream or viewport\n");
    CHECK(!bad, "%s: %d device state(s) not put back", what, bad);
}
static float Lum(int x, int y) { return (g_fb[y][x][0] + g_fb[y][x][1] + g_fb[y][x][2]) / 3.0f; }
static float Mean(void)
{
    double s = 0;
    int x, y;
    for (y = 0; y < g_sh; ++y) for (x = 0; x < g_sw; ++x) s += Lum(x, y);
    return (float)(s / (g_sw * g_sh));
}
static void Rows(int lv, int den, int col, int sc, int cplx, int gr, int wi, int f)
{
    const FogRowsNewT n = FogRowsFrom(lv, den, cplx);
    g_fogRow[0] = n.type, g_fogRow[1] = n.level, g_fogCeil = n.ceil, g_fogCol = col, g_fogRow[3] = sc, g_style = cplx, g_fogGround = gr, g_fogWisps = wi, g_filter = f;
}
static void Type(int ty, int level, int tint, int f) { g_fogRow[0] = ty, g_fogRow[1] = level, g_fogRow[2] = tint, g_fogCeil = 0, g_filter = f; }  // v3.89 FB
static void Reopen(void)  // the page closed and opened again
{
    int i;
    g_shown = 0;
    for (i = 0; i < 4; ++i) ++g_fxFrame, PvFogFrameEnd(0);
    CHECK(!g_pvf.code && !g_pvf.tex && !g_pvf.lampTex && !g_pvf.tried, "a closed page keeps nothing");
    g_shown = 1, g_nlog = 0;
    memset(g_pvLayLast, 0, sizeof g_pvLayLast);
}
static int Copy(const char *a, const char *b, int cutTo, long xorAt)
{
    FILE *f = fopen(a, "rb"), *o;
    static BYTE buf[4 << 20];
    size_t n;
    if (!f) return 0;
    n = fread(buf, 1, sizeof buf, f), fclose(f);
    if (cutTo > 0 && n > (size_t)cutTo) n = (size_t)cutTo;
    if (xorAt >= 0 && (size_t)xorAt < n) buf[xorAt] ^= 0x5A;
    if ((o = fopen(b, "wb")) == NULL) return 0;
    fwrite(buf, 1, n, o), fclose(o);
    return 1;
}
int main(int argc, char **argv)
{
    char dds[MAX_PATH], dep[MAX_PATH], mdds[MAX_PATH], mdep[MAX_PATH];
    Dev was;
    int i, x, y, alive0, lv, bad;
    float m[8], worst;
    setvbuf(stdout, NULL, _IONBF, 0);
    if (argc > 3 && !strcmp(argv[1], "still")) return LiveStill(argc, argv);  // v3.86 PV2
    if (argc < 3) return printf("pvfog_test <set> <scratch folder>\n"), 1;
    Tables();
    DevInit(&g_d), DevInit(&g_d2), DEV = &g_d;
    g_fogNoise = TexNew(256, 256), g_smoke = TexNew(64, 32);
    for (i = 0; i < 256 * 256; ++i) memset(((Tex *)g_fogNoise)->px + i * 4, 223, 4);  // (flat: 0.875 x 0.875 = the two stages' mean 0.766)
    for (i = 0; i < 64 * 32; ++i) memset(((Tex *)g_smoke)->px + i * 4, 200, 4);
    alive0 = g_texAlive;
    sprintf(dds, "%s.dds", argv[1]), sprintf(dep, "%s.depth", argv[1]);
    sprintf(mdds, "%s\\pvfog_mine.dds", argv[2]), sprintf(mdep, "%s\\pvfog_mine.depth", argv[2]);
    strcpy(g_pvStockPath, dds), strcpy(g_pvShipPath, dds), g_pvStockW = 1280, g_pvStockH = 360;
    was = g_d;

    // 1. the levels: Off draws nothing and reads nothing; each level is thicker; the pixels are the live curve's
    Rows(0, 1, 2, 0, 0, 0, 0, 0), Frame(1.0f);
    CHECK(g_draws == 0 && !g_pvf.tried && Mean() == 0.25f, "Fog Off: nothing drawn, nothing read");
    CHECK(g_picN == 0, "Fog Off: Bloom is told of no fog");
    for (lv = 1; lv < FOG_N; ++lv) {
        Rows(lv, 1, 2, 0, 0, 0, 0, 0), Frame(1.0f), m[lv] = Mean();
        CHECK(g_draws == 1 && !g_nan, "Simple Fog: one draw (%d, %d bad)", g_draws, g_nan);
        CHECK(lv == 1 ? m[lv] > 0.25f : m[lv] > m[lv - 1], "level %d is thicker than the one below (%.3f)", lv, m[lv]);
        Same(&was, "Simple Fog");
    }
    CHECK(Said("picture's depth layer") == 1 && Said(": used (1280x360") == 1 && Said("draws the Fog rows over the stock picture") == 1, "one line each");
    {   // White, Scatter Off: pixel = grey x (1 - a) + colour x a, a = the live curve at the pixel's depth (at spots without an edge)
        const unsigned rgb = FogColour(2, g_pvf.in.stage, FOGX_NONE, NULL);
        const float col = (float)(rgb & 255) / 255.0f;
        int seen = 0;
        worst = 0.0f;
        for (y = 8; y < g_sh - 8; y += 7)
            for (x = 8; x < g_sw - 8; x += 7) {
                const int px = 320 + x, d = g_pvf.code[y * 1280 + px];  // (16:9: the middle 640 of the picture's 1280)
                const float a = FogCurveAt(&g_pvf.L.c, PvdCodeW(d)), e = fabsf(0.25f * (1 - a) + col * a - g_fb[y][x][0]);
                if (g_pvf.code[y * 1280 + px - 2] != d || g_pvf.code[y * 1280 + px + 2] != d) continue;
                ++seen, worst = e > worst ? e : worst;
            }
        CHECK(seen > 200 && worst < 0.012f, "the page's fog is the live curve at the picture's depths (%d spots, worst %.4f)", seen, worst);
    }
    // 2. the fade, and each look through the same states
    Rows(5, 1, 2, 0, 0, 0, 0, 0), Frame(1.0f), m[0] = Mean(), Frame(0.5f), m[1] = Mean();
    CHECK(g_picN == 1 && g_picRgb == FogColour(2, g_pvf.in.stage, FOGX_NONE, NULL) && g_pvf.L.c.top > 0.0f && fabsf(g_picTop - g_pvf.L.c.top * 0.5f) < 1e-6f,
          "Bloom is told the fog's colour and its top x the fade, once a frame (%d, %06X, %.3f)", g_picN, g_picRgb, g_picTop);
    CHECK(fabsf((m[1] - 0.25f) - (m[0] - 0.25f) * 0.5f) < 0.01f, "half faded = half the fog (%.3f, %.3f)", m[0], m[1]);
    Frame(0.0f);
    CHECK(g_draws == 0 && g_picN == 0, "faded out: nothing drawn");
    Rows(4, 1, 2, 0, 1, 0, 0, 0), Frame(1.0f), m[1] = Mean();
    CHECK(g_draws == PVD_CPLX_PASSES && !g_nan, "Complex Fog: its passes (%d)", g_draws);
    Same(&was, "Complex Fog");
    Rows(4, 1, 2, 0, 0, 0, 0, 0), Frame(1.0f), m[2] = Mean();
    CHECK(fabsf(m[1] - m[2]) < 0.03f, "Complex Fog with a flat noise is near Simple (%.3f, %.3f)", m[1], m[2]);
    g_noNoise = 1, Rows(4, 1, 2, 0, 1, 0, 0, 0), Frame(1.0f);
    CHECK(g_draws == 1, "no noise texture: one flat pass"); g_noNoise = 0;
    Rows(3, 1, 2, 2, 0, 3, 2, 0);
    for (i = 0, x = 0; i < 60; ++i) Frame(1.0f), x += g_draws - 1;
    CHECK(x > 0 && !g_nan, "Wisps High: sprites drawn over 60 frames (%d draws)", x);
    Same(&was, "Wisps, Ground Fog, Scatter");
    // 3. the special filters
    Rows(0, 1, 2, 0, 0, 0, 0, FXF_IRFILM), Frame(1.0f), m[3] = Mean();
    CHECK(g_picN == 0, "Infrared Vision, Fog Off: a lamp, no fog for Bloom");
    CHECK(g_draws >= 1 && m[3] < 0.2f, "Infrared Vision, Fog Off: its lamp darkens the distance (%.3f)", m[3]);
    Same(&was, "Infrared Vision");
    Rows(3, 1, 2, 0, 0, 0, 0, FXF_GHOST), Frame(1.0f);
    CHECK(g_draws == 0, "Spirit Vision has no Simple Fog");
    Rows(3, 1, 2, 0, 1, 0, 0, FXF_GHOST), Frame(1.0f);
    CHECK(g_draws == PVD_CPLX_PASSES, "Spirit Vision has Complex Fog (%d)", g_draws);
    Rows(3, 1, 2, 0, 0, 0, 0, FXF_THERMAL), Frame(1.0f), m[4] = Mean();
    Rows(3, 1, 2, 0, 0, 0, 0, FXF_NV), Frame(1.0f), m[5] = Mean();
    CHECK(m[4] > 0.0f && m[4] != m[2] && m[5] != m[4], "Thermal and Night Vision have their own fog (%.3f, %.3f)", m[4], m[5]);
    Rows(3, 1, 2, 0, 0, 0, 0, FXF_SKETCH), Frame(1.0f);
    CHECK(g_draws == 0, "Memo Sketch: none");
    {   // 3b. v3.89 FB: the kinds of fog: the row's change shows at once; each level is thicker; banks, flakes, embers; every filter
        int ty, l;
        static float was_[360][640];
        for (ty = FTY_MIST; ty < FTY_CUSTOM; ++ty) {
            float h[4];
            for (l = 0; l < FOGW_N; ++l) {
                const FogLookT *lk;
                static FogLookT s;
                double hid = 0;
                int q = 0;
                Type(ty, l, FTT_TYPE, 0), Frame(1.0f), FogLookNow(g_pvf.in.stage, 0, 0.25f, 1.0f, &s), lk = &s;
                CHECK(g_draws >= (lk->noise ? PVD_CPLX_PASSES : 1) && g_draws <= PVD_CPLX_PASSES + 41 && !g_nan, "%s: its passes, its wisps (one draw each) and one batch of flecks at most (%d draws, %d bad)", kFtyName[ty], g_draws, g_nan);
                CHECK(g_picN == 1 && g_picRgb == FogTyMean(lk), "Bloom is told its colour");
                for (y = 8; y < g_sh - 8; y += 7) for (x = 8; x < g_sw - 8; x += 7) hid += FogCurveAt(&g_pvf.L.c, PvdCodeW(g_pvf.code[y * 1280 + 320 + x])), ++q;
                h[l] = (float)(hid / q);
                CHECK(!l || h[l] > h[l - 1] + 0.01f, "%s: %s hides more than the level below (%.3f)", kFtyName[ty], kFogWName[l], h[l]);
                {   // the picture's own light, dimmed by the fog, + the fog's colours: inside what those two can give
                    const float hi = max(FogTyLuma(lk->nearRgb), FogTyLuma(lk->farRgb)) / 255.0f, mm = Mean();
                    CHECK(mm < max(0.25f, hi * 1.15f) + 0.02f && mm > 0.0f, "%s %s: %.3f", kFtyName[ty], kFogWName[l], mm);
                }
            }
            Type(ty, 2, FTT_TYPE, 0), Frame(1.0f), m[8] = 0;
            for (y = 0; y < 360; ++y) for (x = 0; x < 640; ++x) m[8] += fabsf(g_fb[y][x][0] - was_[y][x]) / (640 * 360), was_[y][x] = g_fb[y][x][0];
            CHECK(m[8] > 0.004f, "%s looks unlike the fog before it at once (%.4f of 1 a pixel)", kFtyName[ty], m[8]);
            Same(&was, kFtyName[ty]);
            Type(ty, 3, FTT_TYPE, FXF_GHOST), Frame(1.0f);
            CHECK(g_draws >= 1 && !g_nan, "%s draws under Spirit Vision", kFtyName[ty]);
            Type(ty, 3, FTT_TYPE, FXF_THERMAL), Frame(1.0f);
            CHECK(g_draws >= 1 && !g_nan, "%s draws under Thermal Vision", kFtyName[ty]);
            Type(ty, 3, FTT_TYPE, FXF_SKETCH), Frame(1.0f);
            CHECK(g_draws == 0, "%s: none under Memo Sketch", kFtyName[ty]);
        }
        for (ty = 0; ty < 4; ++ty) {  // v3.90 FOG: Low Mist is smooth in the previews too (the user: the cloud pattern looked like a decal): one plain pass, no banks; the air above it clear
            static FogLookT s;
            float mx = 0.0f;
            Type(FTY_LOW, ty, FTT_TYPE, 0), Frame(1.0f), FogLookNow(g_pvf.in.stage, 0, 0.25f, 1.0f, &s);
            CHECK(!s.noise && g_draws == 1, "Low Mist %s: one smooth pass (%d draws)", kFogWName[ty], g_draws);
            for (x = 0; x < PVD_CODES; ++x) { const float a = FogCurveAt(&g_pvf.L.c, PvdCodeW(x)); if (a > mx) mx = a; }
            CHECK(mx > 0.03f && mx < 0.20f, "Low Mist %s: the air above its layer hides %.3f at most", kFogWName[ty], mx);
        }
        Type(FTY_MIST, 2, FTT_N - 1, 0), Frame(1.0f), m[8] = g_fb[100][100][0] - g_fb[100][100][2], Type(FTY_MIST, 2, FTT_TYPE, 0), Frame(1.0f);
        CHECK(fabsf(m[8] - (g_fb[100][100][0] - g_fb[100][100][2])) > 0.02f, "Fog Colour Red tints a kind of fog at once");
        TRelease(g_fogTyNoise), g_failTex = 1, g_fogTyNoise = NULL, g_fogTyKey = 0, Type(FTY_ROLL, 1, FTT_TYPE, 0), Frame(1.0f), g_failTex = 0;
        CHECK(!g_nan && !g_anom && g_fogTyBad && Said("draw without banks"), "no texture for the banks: the kind of fog draws even, one line");
        g_fogTyBad = 0;
        Rows(4, 1, 2, 0, 0, 0, 0, 0), Frame(1.0f);
    }
    // 4. another screen size: the same fog on the same part of the picture, no file read
    Rows(4, 1, 2, 0, 0, 0, 0, 0), Frame(1.0f), m[6] = Lum(320, 180), g_nlog = 0;
    g_sw = 320, g_sh = 180, Frame(1.0f), m[7] = Lum(160, 90);
    CHECK(fabsf(m[6] - m[7]) < 0.02f && !Said("picture's depth layer"), "a new resolution: the same place, the same fog (%.3f, %.3f)", m[6], m[7]);
    g_sw = 640, g_sh = 180, Frame(1.0f), bad = g_nan;
    CHECK(!bad && g_draws == 1, "the whole 32:9 picture");
    g_sw = 480, g_sh = 360, Frame(1.0f);
    CHECK(!g_nan && g_draws == 1, "a 4:3 screen");
    for (y = 0, bad = 0; y < g_sh; ++y) bad += Lum(0, y) == 0.25f || Lum(g_sw - 1, y) == 0.25f;
    CHECK(bad < g_sh / 10, "the fog reaches the screen's edges (%d rows do not)", bad);
    g_sw = 640, g_sh = 360;
    // 5. leaving: the fog goes with the picture, nothing is read while leaving, everything is freed after it
    Frame(1.0f), g_shown = 0, g_fxFading = 1, g_pvFade.shown = PVB_STOCKPIC;
    Frame(0.4f);
    CHECK(g_draws == 1 && g_pvf.code, "the leaving picture keeps its fog");
    g_fxFading = 0, Reopen();
    CHECK(g_texAlive == alive0, "no texture leaked (%d, %d)", g_texAlive, alive0);
    g_shown = 0, g_fxFading = 1, Frame(0.4f);
    CHECK(g_draws == 0 && !g_pvf.tried, "leaving without a depth: nothing is read");
    g_fxFading = 0, g_shown = 1;
    // 6. a new device: the old textures are not touched, the maps are made again
    Frame(1.0f), x = g_texAlive, DEV = &g_d2, Frame(1.0f);
    CHECK(g_draws == 1 && g_texAlive == x + 1 && g_pvf.dev == &g_d2, "a new device: made again (%d, %d)", g_texAlive, x);
    was = g_d2, Frame(1.0f), Same(&was, "the new device");
    g_texAlive = x, DEV = &g_d2, alive0 = g_texAlive - 1;
    // 7. the .depth: yours without one takes the shipped set's (the same shot); missing, cut, damaged, another shot's: no fog, one line
    CHECK(Copy(dds, mdds, 0, -1), "a copy of the picture"); DeleteFileA(mdep);
    strcpy(g_pvStockPath, mdds), g_pvStockKind = PVK_MINE, Reopen(), Frame(1.0f), Frame(1.0f);
    CHECK(g_draws == 1 && Said("the shipped set's: your picture is the same shot") == 1, "your own copy of the shot: the shipped depth");
    for (i = 0; i < 4; ++i) {
        static const char *const kWhat[4] = { "missing", "cut short", "its runs damaged", "not a depth file" };
        strcpy(g_pvStockPath, mdds), g_pvStockKind = PVK_SHIPPED, Copy(dds, mdds, 0, -1), DeleteFileA(mdep);
        if (i == 1) Copy(dep, mdep, 5000, -1);
        if (i == 2) Copy(dep, mdep, 0, 1321);
        if (i == 3) Copy(dds, mdep, 40000, -1);
        Reopen(), Frame(1.0f), Frame(1.0f), Frame(1.0f);
        CHECK(g_draws == 0 && Said("picture's depth layer") == 1 && Said("draws no fog over") == 1 && !g_anom, "%s: no fog, one line (%d draws, %d, %d)",
              kWhat[i], g_draws, Said("picture's depth layer"), Said("draws no fog over"));
    }
    strcpy(g_fxPrevPath, dds), g_fxPrevW = 1280, g_fxPrevH = 360, g_pvBack = PVB_PICTURE, Reopen(), Frame(1.0f);
    CHECK(g_draws == 1 && g_pvf.pic == 1, "PreviewImage with a .depth of its own");
    // 8. Preview Live: one honest line, on the Environment pages only; the hallway: nothing
    g_pvBack = PVB_PAUSE, Reopen(), Frame(1.0f), i = Said("the fog it had when the pause began"), g_envPage = 1, Frame(1.0f), Frame(1.0f);
    CHECK(g_draws == 0 && i == 0 && Said("the fog it had when the pause began") == 1, "a paused scene: one line, no fog");
    g_pvBack = PVB_STOCK, Frame(1.0f);
    CHECK(g_draws == 0, "the hallway: none");
    LiveTests(argv[2]);  // 8b. v3.86 PV2: a pause's frame kept before its fog
    // 9. a failed draw, a failed texture: off for the session, the states put back, freed, one anomaly
    strcpy(g_pvStockPath, dds), g_pvBack = PVB_STOCKPIC, Reopen(), Frame(1.0f), was = g_d2;
    g_failDraw = 1, Frame(1.0f), g_failDraw = 0, Same(&was, "a failed draw");
    CHECK(g_pvfOff && g_anom == 1 && g_texAlive == alive0, "a failed draw: off, freed (%d, %d, %d)", g_anom, g_texAlive, alive0);
    Frame(1.0f), Frame(1.0f);
    CHECK(g_draws == 0 && g_anom == 1, "off for the session, said once");
    g_pvfOff = 0, g_anom = 0, g_failTex = 1, Frame(1.0f), g_failTex = 0;
    CHECK(g_pvfOff && g_anom == 1 && g_draws == 0 && g_texAlive == alive0, "no texture: off");
    CHECK(!g_nan, "%d bad vertex or stage value(s)", g_nan);
    DeleteFileA(mdds), DeleteFileA(mdep);
    printf("%s: %d checks, %d failed\n", g_fail ? "FAILED" : "PASS", g_n, g_fail);
    return g_fail != 0;
}
