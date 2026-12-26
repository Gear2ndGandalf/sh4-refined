// v3.91 GLOW: FogDraw, the wisps and the flecks as they ship, on a device that records every draw. At DrkFog() = 1 (and Off) the
// vertices and states are b3's, hash for hash (kGold, taken from b3's sources); below 1 the colour sinks and nothing else changes.
// argv "gold": print the table
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/fog_sim.h"
#include "../src/foglit_sim.h"
#include "../src/fogsprite_sim.h"
#include "../src/fogwisp_sim.h"
#include "../src/fogtype_sim.h"  // v3.89 FB
static int g_n, g_fail;
#define CHECK(c, ...) do { static int s_said; ++g_n; if (!(c)) { ++g_fail; if (s_said++ < 3) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)
enum { W = 320, H = 180, DOF_HF_M1_ = 1 };
#define VT(o, i) ((*(void ***)(o))[i])
typedef struct { DWORD x, y, w, h; float minZ, maxZ; } Viewport8;
typedef struct { DWORD fmt, type, usage, pool, size, ms; DWORD w, h; } FxSurfDesc8;
typedef HRESULT(STDMETHODCALLTYPE *FxGetDesc_t)(void *, FxSurfDesc8 *);
static HRESULT STDMETHODCALLTYPE SDesc(void *s, FxSurfDesc8 *d) { (void)s, memset(d, 0, sizeof *d), d->w = W, d->h = H, d->fmt = 75; return 0; }
static void *g_svt[12] = { 0, 0, 0, 0, 0, 0, 0, 0, (void *)SDesc }, **g_surf = g_svt;
static struct { void *rt, *ds; struct { Viewport8 vp; } sv; } g_dofCtx = { &g_surf, &g_surf };
static float g_proj_[16];
#define g_proj ((ULONG_PTR)g_proj_)
static LONG g_fxFrame = 7;
static int g_fogDbg;
static unsigned char g_noiseA[FOG_NOISE_N * FOG_NOISE_N];
static void *g_fogNoise = g_noiseA;
static unsigned char g_noiseTA[FOG_NOISE_N * FOG_NOISE_N], g_noiseTC[FOG_NOISE_N * FOG_NOISE_N];  // v3.89 FB: a type's texture: alpha, brightness
static void *g_fogTyNoise = g_noiseTA;
static FogGridCopyT g_fogGridCopy;
static int g_fb[H][W][3], g_hole[H][W], g_cover[H][W];
static float g_z[H][W];
static DWORD g_rs[256], g_vs, g_op[2], g_cop[2];
static void *g_tex[2];
static int g_draws, g_badCover, g_firstA, g_nan;
static float g_lastZ[64];
static int g_mist;  // v3.90 FOG: Low Mist: a slice is not drawn where it is clear: at most once a pixel
static double g_blend;  // v3.90 FOG: pixels blended
static float g_view[16];
static void *g_vt[128], **g_dev = g_vt;
static int g_dofProbeState = 1;
static void Log(const char *f, ...) { (void)f; }
static int LogQuota(volatile LONG *n, LONG m) { return InterlockedIncrement(n) <= m; }
static void LogAnomaly(const char *t, const char *f, ...) { (void)t, (void)f; ++g_fail; printf("FAIL: an anomaly was logged\n"); }
static int DofCtxSave(void *d, void *c, int x) { (void)d, (void)c, (void)x; return 1; }
static void DofCtxRestore(void *d) { (void)d; memset(g_rs, 0, sizeof g_rs); }
static float DofDepthAt(float w, float p22, float p32) { return w > 0.0f ? p22 + p32 / w : 0.0f; }
#define DOF_HOLE_W 30000.0f
#define DOF_HF_M1 DOF_HF_M1_
#define DOF_STENCIL_SHIFT 4
#define DOF_STENCIL_MASK 0xF0u
static int DofStencil8(DWORD f) { return f == 75; }
static void DofStArm(void *vp, float w, float h, float a, float b) { (void)vp, (void)w, (void)h, (void)a, (void)b; }
static int DofStencilClean(void *d, float w, float h, float a, float b) { (void)d, (void)w, (void)h, (void)a, (void)b; memset(g_hole, 0, sizeof g_hole); return 1; }
static int DofHfMarkQuad(void *d, float w, float h, float z, int f, int c, int p, int zf)
{
    int x, y;
    (void)d, (void)w, (void)h, (void)f, (void)c, (void)p, (void)zf;
    for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) g_hole[y][x] = !(g_z[y][x] >= z);
    return 1;
}
static void DofStDisarm(void *d) { (void)d; }
typedef HRESULT(STDMETHODCALLTYPE *TRs_t)(void *, DWORD, DWORD);
static void DofRs(void *dev, DWORD s, DWORD v) { ((TRs_t)VT(dev, 50))(dev, s, v); }
static void DofFlatStates(void *d);
enum { BGG_HALF = 2, FXX_SMOKE = 1 };
static int BgGpuLevel(void) { return 0; }
static void *FxTexture(void *d, int id) { (void)d, (void)id; return (void *)0x5555; }
static void FxSampler(void *d, void *t, int a, int b) { (void)d, (void)a, (void)b, g_tex[0] = t; }
static float FogFrameAlphaAt(float w) { (void)w; return 0.2f; }
#include "out/dark_fog_slice.h"
static void DofFlatStates(void *d) { (void)d, g_vs = 0x144, g_tex[0] = g_tex[1] = NULL, g_op[0] = 2, g_op[1] = 1, g_cop[0] = 2, g_cop[1] = 1, g_rs[52] = 0; }
typedef struct { unsigned long long full, shape; double rgb, wrgb; int draws, wdraws, wisps, flecks; } Rec;
static Rec g_r;
static unsigned long long Fnv(unsigned long long h, const void *p, size_t n)
{
    const BYTE *b = (const BYTE *)p;
    while (n--) h = (h ^ *b++) * 1099511628211ull;
    return h;
}
static HRESULT STDMETHODCALLTYPE RDraw(void *d, DWORD type, UINT n, const void *q, UINT stride)
{
    const UINT nv = type == 4 ? n * 3 : n + 2;
    const int isW = g_tex[0] == (void *)0x5555;
    UINT i;
    DWORD st[6];
    (void)d;
    st[0] = type, st[1] = n, st[2] = stride, st[3] = g_vs, st[4] = g_tex[0] != NULL, st[5] = g_tex[1] != NULL;
#define BOTH(p, len) g_r.full = Fnv(g_r.full, p, len), g_r.shape = Fnv(g_r.shape, p, len)
    BOTH(st, sizeof st), BOTH(g_rs, sizeof g_rs), BOTH(g_op, sizeof g_op), BOTH(g_cop, sizeof g_cop);
    for (i = 0; i < nv; ++i) {
        BYTE v[96];
        DWORD c, a;
        memcpy(v, (const BYTE *)q + (size_t)i * stride, stride);
        memcpy(&c, v + 16, 4);
        g_r.full = Fnv(g_r.full, v, stride);
        a = c & 0xFF000000u, memcpy(v + 16, &a, 4);
        g_r.shape = Fnv(g_r.shape, v, stride);
        *(isW ? &g_r.wrgb : &g_r.rgb) += (c >> 16 & 255) + (c >> 8 & 255) + (c & 255);
    }
    ++*(isW ? &g_r.wdraws : &g_r.draws);
    return 0;
}
static HRESULT STDMETHODCALLTYPE RSetRS(void *d, DWORD s, DWORD v) { (void)d, g_rs[s & 255] = v; return 0; }
static HRESULT STDMETHODCALLTYPE RSetVS(void *d, DWORD v) { (void)d, g_vs = v; return 0; }
static HRESULT STDMETHODCALLTYPE RSetTex(void *d, DWORD s, void *t) { (void)d; if (s < 2) g_tex[s] = t; return 0; }
static HRESULT STDMETHODCALLTYPE RSetTSS(void *d, DWORD s, DWORD t, DWORD v) { (void)d; if (s < 2 && t == 4) g_op[s] = v; if (s < 2 && t == 1) g_cop[s] = v; return 0; }
// one kind of fog: ty 1..7, or 0 = Custom with Ground Fog; lit = Scatter
static void Scene(int ty, int lit, float k)
{
    static FogCurveT c;
    static FogPlanT p;
    static FogGroundT g;
    static FogCplxFrameT cf;
    static FogTyTexT tt;
    static FogLitT lt;
    static FogFleckMoveT mv;
    const float kW[2][2] = { { 0.13f, -0.07f }, { -0.05f, 0.11f } }, kPh[3] = { 1.0f, 2.0f, 3.0f };
    const FogWeightT wt = FogWeightPick(1);
    const Viewport8 vp = { 0, 0, W, H, 0, 1 };
    float V[16], P[16], feet[3], fig[2][2] = { { 150, 60 }, { 170, 140 } };
    FogLookT lk;
    int quads, lq, wsp = 0, frame;
    if (ty) FogLookType(ty, 1, 0, 3, FOGX_NONE, 0.25f, 1.0f, &lk);
    else FogLookCustom(&wt, 1, 0xC0B0A0, FOG_GR_LOW, lit ? 2 : 0, 2, &lk);
    Cam(668.0f, 0.466f, (float)W / H, 0.257f, 437.0f, V, P, feet);
    P[10] = g_proj_[10], P[14] = g_proj_[14];
    memcpy(g_proj_, P, sizeof g_proj_), memcpy(g_view, V, sizeof g_view);
    FogCurveMakeW(&lk.weight, 668.0f, 1, sinf(0.257f), 1.0f, &c), FogCurvePlan(&c, 0, &p);
    CHECK(FogGroundSetup(FOG_GR_LOW, V, P, feet, 668.0f, 0, 0, &g) == 1, "floor");
    if (lk.ground) FogGroundFloor(&g, &lk.floor); else FogGroundFloor(&g, &kFogFloor[0]), g.level = 0;
    g.vx = g.vy = 0, g.vw = W, g.vh = H, g.upK = lk.up, g.upW = c.b + c.L;
    CHECK(FogWaveSetup(V, P, feet, &c, 1, kPh, &g.wv), "a front");
    FogTyTexMake(&g.wv, ty ? ty : FTY_MIST, kW, &tt);
    memset(&cf, 0, sizeof cf), cf.yh = 0.4f, cf.gs = 1, cf.ty = ty ? &tt : NULL, cf.gain = 1.0f;
#ifdef HAS_DRK
    g_fogDrkK = k;
#else
    (void)k;
#endif
    memset(&g_wspSt, 0, sizeof g_wspSt), g_wspVOk = 0, g_wspFailed = 0, g_fogFleckN = 0;
    for (frame = 0; frame < 30; ++frame) wsp = FogWispPrep(&g_dev, 2, &lk, FOGX_NONE, 1.0f, 668.0f, fig, &vp, &g, 0.1f, 0);
    g_r.wisps = wsp ? g_wspOut.n : 0;
    memset(&mv, 0, sizeof mv);
    if (ty && lk.flecks) wsp |= FogFleckPrep(&g_dev, &lk, &g, &mv, 1.0f, FOGX_NONE);
    g_r.flecks = g_fogFleckN;
    if (lit) FogLitBuild(&lt, lk.nearRgb, FOGS_LOW, FOGX_NONE), lt.k = ty ? lk.litK : 0.0f, lt.cap = ty ? lk.litCap : 0.0f;
    CHECK(FogDraw(&g_dev, &p, &c, &lk, lit ? &lt : NULL, NULL, FOG_HOLE_ALL, 668.0f, lk.noise || !ty ? &cf : NULL, &g, wsp, &quads, &lq), "drawn");
}
static Rec Run(int ty, int lit, float k)
{
    memset(&g_r, 0, sizeof g_r), g_r.full = g_r.shape = 14695981039346656037ull;
    Scene(ty, lit, k);
    return g_r;
}
#include "dark_fog_gold.h"
int main(int argc, char **argv)
{
    int ty, lit, i, k, wisps = 0, flecks = 0, n = 0;
    const int gold = argc > 1 && !strcmp(argv[1], "gold");
    g_vt[SPV_DRAWUP] = (void *)RDraw, g_vt[SPV_SETVS] = (void *)RSetVS, g_vt[SPV_SETTEX] = (void *)RSetTex, g_vt[SPV_SETTSS] = (void *)RSetTSS;
    g_vt[50] = (void *)RSetRS;
    g_proj_[10] = -1.0f / 30000.0f * 3.0f, g_proj_[14] = 3.0f;
    for (i = 0; i < FOG_GRID_N; ++i) for (k = 0; k < 3; ++k) g_fogGridCopy.near_[i][k] = (unsigned char)((i * 7 + k * 40) % 90), g_fogGridCopy.far_[i][k] = (unsigned char)((i * 3) % 60);
    for (ty = 0; ty <= FTY_BLACK; ++ty) for (lit = 0; lit < 2; ++lit, ++n) {
        const Rec a = Run(ty, lit, 1.0f), h = Run(ty, lit, 0.5f), z = Run(ty, lit, 0.0f), a2 = Run(ty, lit, 1.0f);
        const char *const name = ty ? kFtyName[ty] : "Custom + Ground Fog";
        if (gold) { printf("    0x%016llXull,\n", a.full); continue; }
        CHECK(a.draws > 0 && a.full == a2.full, "%s %d: repeatable", name, lit);
        CHECK(a.full == kGold[n], "%s %d: strength 0 draws b3's bytes (%016llX)", name, lit, a.full);
        CHECK(h.shape == a.shape && z.shape == a.shape && h.draws == a.draws && h.wdraws == a.wdraws, "%s %d: alpha, places and states identical", name, lit);
        CHECK(a.rgb == 0 || (h.rgb < a.rgb * (lit ? 0.95 : 0.6) && z.rgb < h.rgb), "%s %d: the colour sinks (%.0f, %.0f, %.0f)", name, lit, a.rgb, h.rgb, z.rgb);
        if (!lit) CHECK(z.rgb == 0, "%s: black at 0 (%.0f)", name, z.rgb);
        CHECK(!a.wdraws || (h.wrgb < a.wrgb * 0.6 && z.wrgb == 0), "%s %d: wisps and flecks sink (%.0f, %.0f, %.0f)", name, lit, a.wrgb, h.wrgb, z.wrgb);
        wisps += a.wisps, flecks += a.flecks;
    }
    if (gold) return 0;
    CHECK(wisps > 0 && flecks > 0, "wisps (%d) and flecks (%d) were drawn", wisps, flecks);
    printf("dark_fog_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
