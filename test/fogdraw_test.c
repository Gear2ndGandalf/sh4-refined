// v3.89 FA: src\fog.inc FogDraw as it ships (fogdraw_slice.py) on a software Direct3D 8 device with SH4's backwards depth, ZFUNC
// GREATER, the hole mark's stencil and 8-bit blending. Checked: every layer covers every pixel once; far to near with the opaque
// closing slice first; the picture is the fog's own numbers (fog_sim.h FogCurveAt / FogRayAt) at every pixel, with Ground Fog,
// Scatter and Complex Fog, in a letterboxed view too; nothing is left of a lamp or the sky beyond the closing slice; the holes
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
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
#ifndef FD_W  // (v3.91.2 EDGE: fogedge_test.c draws smaller pictures and has a slice file of its own)
#define FD_W 320
#define FD_SLICE "out/fogdraw_slice.h"
#endif
enum { W = FD_W, H = FD_W * 9 / 16, DOF_HF_M1_ = 1 };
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
static DWORD g_shadeIn;  // v3.91.1 SMG: the SHADEMODE the game's last draw left on the device (1 = flat: Eileen's muzzle flash), 0 = as created
static float Smp(const unsigned char *g_noiseA, float u, float v)
{
    const float x = u * FOG_NOISE_N - 0.5f, y = v * FOG_NOISE_N - 0.5f, fx = x - floorf(x), fy = y - floorf(y);
    const int x0 = (int)floorf(x) & 255, y0 = (int)floorf(y) & 255, x1 = (x0 + 1) & 255, y1 = (y0 + 1) & 255;
    return ((g_noiseA[y0 * 256 + x0] * (1 - fx) + g_noiseA[y0 * 256 + x1] * fx) * (1 - fy) + (g_noiseA[y1 * 256 + x0] * (1 - fx) + g_noiseA[y1 * 256 + x1] * fx) * fy) / 255.0f;
}
static void Tri(const BYTE *v0, const BYTE *v1, const BYTE *v2, int tex4)
{
    const float *a = (const float *)v0, *b = (const float *)v1, *c = (const float *)v2;
    const double ar = (double)(b[0] - a[0]) * (c[1] - a[1]) - (double)(c[0] - a[0]) * (b[1] - a[1]);
    const BYTE *const k0 = v0, *const k1 = g_rs[9] == 1 ? v0 : v1, *const k2 = g_rs[9] == 1 ? v0 : v2;  // v3.91.1 SMG: flat: the first corner's colour
    int x, y, x0, x1, y0, y1, k;
    if (ar == 0.0) return;
    x0 = (int)floorf(min(a[0], min(b[0], c[0]))), x1 = (int)ceilf(max(a[0], max(b[0], c[0])));
    y0 = (int)floorf(min(a[1], min(b[1], c[1]))), y1 = (int)ceilf(max(a[1], max(b[1], c[1])));
    x0 = max(x0, 0), y0 = max(y0, 0), x1 = min(x1, W - 1), y1 = min(y1, H - 1);
    for (y = y0; y <= y1; ++y) for (x = x0; x <= x1; ++x) {  // (pixel centres sit on whole numbers: D3D8's half pixel; + a hair: the top-left rule)
        const double px = x + 1.3e-4, py = y + 0.7e-4;
        const double u = ((px - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (py - a[1])) / ar, v = ((b[0] - a[0]) * (py - a[1]) - (px - a[0]) * (b[1] - a[1])) / ar;
        double z, s, al, sh;
        if (u < 0 || v < 0 || u + v >= 1) continue;
        ++g_cover[y][x];
        s = 1 - u - v, z = a[2] * s + b[2] * u + c[2] * v;
        if (!(z == z) || z <= 0 || z >= 1) ++g_nan;
        if (g_rs[7] && !(z > g_z[y][x])) continue;
        if (g_rs[52]) {
            const DWORD st = g_hole[y][x] ? (DWORD)DOF_HF_M1_ << 4 : 0, m = g_rs[58];
            if (g_rs[56] == 6 ? (st & m) == (g_rs[57] & m) : (st & m) != (g_rs[57] & m)) continue;
        }
        ++g_blend;
#define CH(p, sh) ((double)(((const DWORD *)(p))[4] >> (sh) & 255))
        al = (CH(k0, 24) * s + CH(k1, 24) * u + CH(k2, 24) * v) / 255.0;
        sh = 1.0;
        if (tex4 && g_tex[0] && g_op[0] == 4) {  // v3.89 FB: with perspective (rhw); a type's brightness beside its alpha
            const double w = 1.0 / (a[3] * s + b[3] * u + c[3] * v);
            for (k = 0; k < 2; ++k) {
                const float tu = (float)((a[5 + 2 * k] * a[3] * s + b[5 + 2 * k] * b[3] * u + c[5 + 2 * k] * c[3] * v) * w), tv = (float)((a[6 + 2 * k] * a[3] * s + b[6 + 2 * k] * b[3] * u + c[6 + 2 * k] * c[3] * v) * w);
                al *= Smp((const unsigned char *)g_tex[k], tu, tv);
                if (g_cop[k] == 4) sh *= Smp(g_noiseTC, tu, tv);
            }
        }
        if (g_rs[171] == 5 || g_rs[171] == 3) {  // v3.93.1 MIST: MAX; REVSUBTRACT with SRCALPHA, ONE
            for (k = 0; k < 3; ++k) {
                const int v = (int)(CH(k0, 8 * k) * (g_rs[171] == 5 ? 1.0 : al) + 0.5), was = g_fb[y][x][k];
                g_fb[y][x][k] = g_rs[171] == 5 ? max(was, v) : max(was - v, 0);
            }
            continue;
        }
        for (k = 0; k < 3; ++k) g_fb[y][x][k] = (int)(g_fb[y][x][k] * (1 - al) + (CH(k0, 8 * k) * s + CH(k1, 8 * k) * u + CH(k2, 8 * k) * v) * sh * al + 0.5);
    }
}
static HRESULT STDMETHODCALLTYPE DDrawUP(void *d, DWORD type, UINT n, const void *q, UINT stride)
{
    const BYTE *p = (const BYTE *)q;
    UINT i;
    int x, y;
    (void)d;
    memset(g_cover, 0, sizeof g_cover);
    CHECK((stride == 28 && g_vs == 0x144) || (stride == 52 && g_vs == 0x444), "the vertex format fits the vertices (%u, %lX)", stride, g_vs);
    if (!g_draws) g_firstA = (int)(((const DWORD *)p)[4] >> 24);
    if (g_draws < 64) g_lastZ[g_draws] = ((const float *)p)[2];
    ++g_draws;
    for (i = 0; i < n; ++i) {
        const UINT o = type == 5 ? i : 3 * i;
        Tri(p + stride * o, p + stride * (o + 1), p + stride * (o + 2), stride == 52);
    }
    for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) g_badCover += g_mist ? g_cover[y][x] > 1 : g_cover[y][x] != 1;
    return 0;
}
static HRESULT STDMETHODCALLTYPE DSetRS(void *d, DWORD s, DWORD v) { (void)d, g_rs[s & 255] = v; return 0; }
static HRESULT STDMETHODCALLTYPE DSetVS(void *d, DWORD v) { (void)d, g_vs = v; return 0; }
static HRESULT STDMETHODCALLTYPE DSetTex(void *d, DWORD s, void *t) { (void)d; if (s < 2) g_tex[s] = t; return 0; }
static HRESULT STDMETHODCALLTYPE DSetTSS(void *d, DWORD s, DWORD t, DWORD v) { (void)d; if (s < 2 && t == 4) g_op[s] = v; if (s < 2 && t == 1) g_cop[s] = v; return 0; }
static void *g_vt[128], **g_dev = g_vt;
static int LogQuota(volatile LONG *n, LONG m) { return InterlockedIncrement(n) <= m; }
static void LogAnomaly(const char *t, const char *f, ...) { (void)t, (void)f; ++g_fail; printf("FAIL: an anomaly was logged\n"); }
static int DofCtxSave(void *d, void *c, int x) { (void)d, (void)c, (void)x, g_rs[9] = g_shadeIn; return 1; }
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
static void FogWispDraw(void *d, float w, float h, float pw) { (void)d, (void)w, (void)h, (void)pw; }
typedef HRESULT(STDMETHODCALLTYPE *TRs_t)(void *, DWORD, DWORD);
static void DofRs(void *dev, DWORD s, DWORD v) { ((TRs_t)VT(dev, 50))(dev, s, v); }
static void DofFlatStates(void *d);
// v3.91 STAIRS: the game's own words the layer's setup reads, and a clock (TestStairs)
#if __has_include("../src/fogfloor_sim.h")
#include "../src/fogfloor_sim.h"
#endif
#include "coll_make.h"
static float g_mV[16], g_mP[16], g_mFeet[3];
static DWORD g_mStage = 3, g_mRoom = 1, g_mColl;
static int g_mRoomN = 100, g_mPhase;
static LARGE_INTEGER g_dofQf;
static LONGLONG g_clock;
static DWORD g_mModel, g_mModel2;  // v3.93.1 MIST: the room's model and its extra one
static void *Mem(DWORD a)
{
    if (a == 0xFD6C5C || a == 0xFD6C70) return a == 0xFD6C5C ? (void *)&g_mModel : (void *)&g_mModel2;
    return a == 0xF4E720 ? (void *)g_mV : a == 0xF4E760 ? (void *)g_mP : a == 0x10A0F60 ? (void *)g_mFeet : a == 0xFD5A90 ? (void *)&g_mStage : a == 0xFD5A94 ? (void *)&g_mRoom :
           a == 0x12F6D70 ? (void *)&g_mColl : a == 0xFD6C80 ? (void *)&g_mRoomN : (void *)&g_mPhase;
}
static int g_mStands = 1;  // v3.91.1: the room is read in and drawn (dark.inc)
static int DrkRoomStands(void) { return g_mStands; }
static void Log(const char *f, ...) { (void)f; ++g_fail; printf("FAIL: a fault was logged\n"); }
static void LogV(const char *f, ...) { (void)f; }
static float FogFrameAlphaAt(float w) { (void)w; return 0.5f; }
static float FogSpriteFactor(float w) { (void)w; return 1.0f; }
#define QueryPerformanceCounter(t) ((t)->QuadPart = g_clock)
#include FD_SLICE
#undef QueryPerformanceCounter
static void DofFlatStates(void *d)  // v3.91.1 SMG: the render states of the shipped table (screenfx.inc FxBase)
{
    int i;
    for (i = 0; i < (int)(sizeof kFxRs / sizeof kFxRs[0]); ++i) g_rs[kFxRs[i]] = kFxRsSet[i];
    (void)d, g_vs = 0x144, g_tex[0] = g_tex[1] = NULL, g_op[0] = 2, g_op[1] = 1, g_cop[0] = 2, g_cop[1] = 1;
}
static void Cam(float pw, float tanY, float asp, float pitch, float eyeH, float V[16], float P[16], float feet[3])
{
    const float s = sinf(pitch), c = cosf(pitch);
    memset(V, 0, 16 * sizeof(float)), memset(P, 0, 16 * sizeof(float));
    V[0] = 1, V[5] = c, V[6] = s, V[9] = -s, V[10] = c, V[15] = 1, V[13] = eyeH * c, V[14] = eyeH * s;
    P[0] = 1 / (tanY * asp), P[5] = -1 / tanY, P[11] = 1, P[14] = 1;
    feet[0] = 60, feet[1] = 0, feet[2] = (pw - eyeH * s) / c;
}
#ifdef FOG_WAVE_MID
static FogGroundT *Wave(FogGroundT *g, int gl, const float V[16], const float P[16], const float feet[3], const FogCurveT *c, int den, float vy, float vh)
{
    static const float ph[3] = { 1.0f, 2.0f, 3.0f };
    if (!gl) FogGroundSetup(FOG_GR_LOW, V, P, feet, 668.0f, 0, 0, g), g->level = 0, g->fl = kFogFloor[0], g->vx = 0, g->vw = W, g->vy = vy, g->vh = vh;
    CHECK(FogWaveSetup(V, P, feet, c, den, ph, &g->wv), "a front");
    return g;
}
#else  // (v3.89 FA's first version, to see TestFloorPicture fail on it)
#define Wave(g, gl, V, P, feet, c, den, vy, vh) ((gl) ? (g) : NULL)
#define FogRayWave(g, x, y, r) ((void)0)
#endif
// v3.89 FA2: a plain dark floor under a white fog (the picture): the layers' ends may not show as rings or lines, the 8-bit rounding may
// leave no step at the closing slice, and at Ultra the fog may not begin in a straight line
static void TestFloorPicture(float p22, float p32)
{
    int t, x, y;
    for (t = 0; t < 4; ++t) {  // Ultra without, High with Ground Fog High; plain, Complex
        const int den = t & 1 ? FOGW_HIGH : FOGW_ULTRA, gl = t & 1 ? 2 : 0;
        const FogWeightT wt = FogWeightPick(den);
        static FogCurveT c;
        static FogPlanT p;
        static FogGroundT g;
        static FogCplxFrameT cf;
        FogLookT lk;
        float V[16], P[16], feet[3], under = 0.0f;
        int quads, lq, n = 0, lo = H, hi = 0, nu = 0;
        double edge = 0.0;
        FogGroundT *gp;
        FogLookCustom(&wt, t > 1, 0xC0C0C0, gl, 0, 0, &lk);
        Cam(668.0f, 0.466f, (float)W / H, 0.257f, 437.0f, V, P, feet);
        FogCurveMakeW(&wt, 668.0f, 1, sinf(0.257f), 1.0f, &c), FogCurvePlan(&c, 0, &p);
        if (gl) FogGroundSetup(gl, V, P, feet, 668.0f, 0, 0, &g), g.vx = g.vy = 0, g.vw = W, g.vh = H;
        memset(&cf, 0, sizeof cf);
        for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
            const float m = (1 - 2 * (y + 0.5f) / H) * -0.466f * cosf(0.257f) + sinf(0.257f), w = m > 1e-4f ? 437.0f / m : 1e9f;
            g_z[y][x] = w < 20000.0f ? p22 + p32 / w : 0.0f, g_fb[y][x][0] = g_fb[y][x][1] = g_fb[y][x][2] = 0;
        }
        FogDraw(&g_dev, &p, &c, &lk, NULL, NULL, FOG_HOLE_ALL, 668.0f, t > 1 ? &cf : NULL, gp = Wave(&g, gl, V, P, feet, &c, den, 0.0f, (float)H), 0, &quads, &lq);
        for (x = 4; x < W - 4; ++x) {
            float was = 0.0f, awas = 0.0f;
            for (y = 90; y < H; ++y) {  // an edge: the error against the fog's own numbers jumps from one pixel to the next
                const float w = p32 / (g_z[y][x] - p22);
                float a = FogCurveAt(&c, w), e;
                if (gp) {
                    FogRayT r;
                    FogRayMake(gp, (x + 0.5f) / W, (y + 0.5f) / H, &r);
                    FogRayWave(gp, (x + 0.5f) / W, (y + 0.5f) / H, &r);
                    a = FogRayAt(&c, gp, &r, w);
                }
                e = g_fb[y][x][1] - 192.0f * a;
                if (y > 90 && fabsf(a - awas) * 192.0f < 1.5f) edge += (e - was) * (e - was), ++n;  // (where the fog itself changes gently)
                was = e, awas = a;
            }
            for (y = H - 1; y > 0 && g_fb[y][x][1] < 96; --y) ;
            if (y < lo) lo = y;
            if (y > hi) hi = y;
        }
        for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) if (g_z[y][x] > 0.0f) {  // what the rounding leaves undone before the closing slice
            const float w = p32 / (g_z[y][x] - p22), a = FogCurveAt(&c, w);
            if (!gl && a > 0.965f && a < 0.991f) under += 192.0f * a - g_fb[y][x][1], ++nu;
        }
        edge = sqrt(edge / n);
        printf("a plain floor, %s: from pixel to pixel %.2f levels beside the smooth fog; the fog's front between rows %d and %d of %d; before the closing slice %.1f levels short\n",
               t == 0 ? "Ultra" : t == 1 ? "High + Ground Fog High" : t == 2 ? "Ultra, Complex" : "High + Ground Fog High, Complex", edge, lo, hi, H, nu ? under / nu : 0.0f);
        CHECK(edge < 1.0, "the layers' ends show: %.2f levels", edge);
        CHECK(t & 1 || hi - lo >= 9, "Ultra: the fog begins in a straight line (rows %d .. %d)", lo, hi);
        CHECK(!nu || under / nu < 4.0f, "the rounding leaves %.1f levels", under / nu);
    }
}
// v3.89 FB: every kind of fog at every density, plain and lamp-lit, through the shipped FogDraw: one draw a layer, each pixel once, the closing
// slice first and whole; on average as much hidden at every depth as its curve says; the fog behind everything in its far colour; the
// stage states put back; the picture between the layers' ends without a step
static void TestTypes(float p22, float p32)
{
    static FogTyBaseT b;
    static float work[FOG_NOISE_N * FOG_NOISE_N], sw[H][W];
    static unsigned char nb[FOG_NOISE_N * FOG_NOISE_N];
    int ty, den, lit, x, y, i;
    double stepMax = 0;
    FogNoiseFill(FOG_NOISE_SEED, nb, work), FogTyBase(work, &b);
    for (ty = FTY_MIST; ty < FTY_CUSTOM; ++ty) for (den = 0; den < FOGW_N; ++den) for (lit = 0; lit < 2; ++lit) {
        static const float kPh[3] = { 1, 2, 3 }, kW[2][2] = { { 0.2f, 0.1f }, { 0.7f, 0.4f } };
        static FogCurveT c;
        static FogPlanT p;
        static FogGroundT g;
        static FogCplxFrameT cf;
        static FogLitT lt;
        static FogTyLutT lut;
        static FogTyTexT tt;
        FogLookT lk;
        float V[16], P[16], feet[3];
        double got = 0, want = 0, step = 0, col[3] = { 0, 0, 0 };
        int quads, lq, n = 0, nc = 0, noise, ns = 0;
        FogLookType(ty, den, 0, 3, FOGX_NONE, 0.25f, 1.0f, &lk), noise = lk.noise;
        Cam(668.0f, 0.466f, (float)W / H, 0.257f, 437.0f, V, P, feet);
        FogCurveMakeW(&lk.weight, 668.0f, 1, sinf(0.257f), 1.0f, &c);
        if (noise) {
            FogTyLut(b.hist, ty, den, FOGX_NONE, &lut);
            for (i = 0; i < FOG_NOISE_N * FOG_NOISE_N; ++i) g_noiseTA[i] = lut.a[b.v[i]], g_noiseTC[i] = lut.c[b.v[i]];
            FogCurvePlanN(&c, 0, lut.mean, FTY_FLAT_Y, FTY_NOISE_W, &p);
        } else FogCurvePlan(&c, 0, &p);
        CHECK(FogGroundSetup(FOG_GR_LOW, V, P, feet, 668.0f, 0, 0, &g) == 1, "her floor");
        if (lk.ground) FogGroundFloor(&g, &lk.floor); else FogGroundFloor(&g, &kFogFloor[0]), g.level = 0;
        g.vx = g.vy = 0, g.vw = W, g.vh = H, g.upK = lk.up, g.upW = c.b + c.L;
        CHECK(FogWaveSetup(V, P, feet, &c, den, kPh, &g.wv), "a front");
        FogTyTexMake(&g.wv, ty, kW, &tt);
        memset(&cf, 0, sizeof cf), cf.yh = 0.4f, cf.gs = 1, cf.ty = &tt, cf.gain = noise ? lut.gain : 1.0f;
        for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
            const float m = (1 - 2 * (y + 0.5f) / H) * -0.466f * cosf(0.257f) + sinf(0.257f);
            float w = m > 1e-4f ? 437.0f / m : 1e9f;
            if (w > 6000.0f) w = y < 12 ? 0.0f : 6000.0f;
            sw[y][x] = w, g_z[y][x] = w > 0.0f ? p22 + p32 / w : 0.0f, g_fb[y][x][0] = g_fb[y][x][1] = g_fb[y][x][2] = 0;
        }
        g_draws = g_badCover = g_nan = 0, g_mist = ty == FTY_LOW;
        if (lit) FogLitBuild(&lt, lk.nearRgb, FOGS_LOW, FOGX_NONE), lt.k = lk.litK, lt.cap = lk.litCap;
        CHECK(FogDraw(&g_dev, &p, &c, &lk, lit ? &lt : NULL, NULL, FOG_HOLE_ALL, 668.0f, noise ? &cf : NULL, &g, 0, &quads, &lq), "drawn");
        CHECK(quads == p.n && g_draws == p.n && quads <= 36 && !g_badCover && !g_nan, "%s %d: one draw a layer (%d of %d), each pixel once (%d), inside the range (%d)", kFtyName[ty], den, g_draws, p.n, g_badCover, g_nan);
        g_mist = 0;
        if (ty != FTY_LOW) CHECK(g_firstA == p.b8[p.shut] && g_firstA == 255, "%s %d: the closing slice first and whole (%d)", kFtyName[ty], den, g_firstA);
        CHECK(g_op[0] == 2 && g_op[1] == 1 && g_cop[0] == 2 && g_cop[1] == 1, "the stages put back (%lu %lu %lu %lu)", g_op[0], g_op[1], g_cop[0], g_cop[1]);
        if (lit) continue;
        for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
            const float lum = FogTyLuma(lk.farRgb);
            const float have = 0.114f * g_fb[y][x][0] + 0.587f * g_fb[y][x][1] + 0.299f * g_fb[y][x][2];
            if (sw[y][x] == 0.0f) { for (i = 0; i < 3; ++i) col[i] += g_fb[y][x][2 - i]; ++nc; continue; }
            if (ty != FTY_LOW) {
                const float a = FogCurveAt(&c, sw[y][x]);
                got += have, want += a * FogTyLuma(FogTyMix(lk.nearRgb, lk.farRgb, 0.5f * a)), ++n;
            }
            if (y > 60 && y < H - 2 && x < W - 1) {  // side by side on the floor: only the banks differ, softly
                const float o = 0.114f * g_fb[y][x + 1][0] + 0.587f * g_fb[y][x + 1][1] + 0.299f * g_fb[y][x + 1][2];
                if (fabsf(have - o) > step) step = fabsf(have - o);
                ++ns;
            }
        }
        for (i = 0; i < 3; ++i) {  // (the layers go from the near colour to the far one)
            const double cn = lk.nearRgb >> (16 - 8 * i) & 255u, cf_ = lk.farRgb >> (16 - 8 * i) & 255u, cs = col[i] / nc;
            if (ty == FTY_LOW) CHECK(cs > 2.0 && cs < 0.17 * cn, "Low Mist %d: the sky behind it stays clear (%.0f of %.0f)", den, cs, cn);  // v3.90 FOG: (the user: no closing layer above it)
            else CHECK(cs < max(cn, cf_) * 1.1 + 4.0 && cs > min(cn, cf_) * 0.9 - 4.0, "%s %d: behind everything the fog's own colours (%.0f of %.0f, %.0f)", kFtyName[ty], den, cs, cn, cf_);
        }
        if (n && ty != FTY_BLACK) CHECK(got / want > 0.72 && got / want < 1.30, "%s %d: as bright as its colours and its curve (%.2f)", kFtyName[ty], den, got / want);
        if (step > stepMax) stepMax = step;
        CHECK(step < 40.0, "%s %d: a hard edge of %.0f levels on the floor", kFtyName[ty], den, step);
    }
    printf("the kinds of fog: the largest step between two pixels beside each other on the floor: %.0f levels of 255\n", stepMax);
}
// v3.90 FOG: the user's "hard lines along walls and ceiling" and "2D decal overlay": a black room with walls beside the camera, a low ceiling, beams,
// a post, a crate, White: what one layer's end on them is worth. A step = what the picture jumps from one pixel to the next on ONE surface beyond
// what the fog's own numbers do there. Low Mist: at most 2 levels above its layer; inside it (over the lower part of a wall it goes from nothing to all of
// White in 36 layers) no more than its own even share, 9; nothing on it but the smooth fog (no banks); no more is blended than v3.89 did at Ultra
static void TestWalls(float p22, float p32)
{
    static const float kB[13][6] = { { -1e4f, -50, -1e4f, 1e4f, 0, 1e4f }, { -1e4f, 500, -1e4f, 1e4f, 600, 1e4f }, { -1e4f, -50, -1e4f, -270, 600, 1e4f }, { 900, -50, -1e4f, 1e4f, 600, 1e4f },
        { -1e4f, -50, 2300, 1e4f, 600, 1e4f }, { -1e4f, 455, 330, 1e4f, 500, 375 }, { -1e4f, 455, 750, 1e4f, 500, 795 }, { -1e4f, 455, 1170, 1e4f, 500, 1215 }, { -1e4f, 455, 1590, 1e4f, 500, 1635 },
        { -1e4f, 455, 2010, 1e4f, 500, 2055 }, { -270, 0, 900, -225, 500, 945 }, { -245, 0, 560, -90, 105, 700 }, { 560, 0, 1500, 720, 170, 1660 } };
    static FogTyBaseT b;
    static float work[FOG_NOISE_N * FOG_NOISE_N], sw[H][W], want[H][W], ht[H][W];
    static unsigned char nb[FOG_NOISE_N * FOG_NOISE_N], srf[H][W];
    int ty, den, x, y, i, k;
    double blend[FOGW_N] = { 0 };
    FogNoiseFill(FOG_NOISE_SEED, nb, work), FogTyBase(work, &b);
    printf("steps on walls, ceiling and beams with White, levels of 255 (999 of 1000 places / the most; Low Mist: above its layer | in it | off the smooth fog):\n");
    for (ty = FTY_MIST; ty < FTY_CUSTOM; ++ty) for (den = 0; den < FOGW_N; ++den) {
        static const float kPh[3] = { 1, 2, 3 }, kW[2][2] = { { 0.2f, 0.1f }, { 0.7f, 0.4f } };
        static FogCurveT c;
        static FogPlanT p;
        static FogGroundT g;
        static FogCplxFrameT cf;
        static FogTyLutT lut;
        static FogTyTexT tt;
        static int hist[2][4096];
        FogLookT lk;
        float V[16], P[16], feet[3], most[2] = { 0, 0 }, p999[2] = { 0, 0 }, H1;
        int quads, lq, noise, n[2] = { 0, 0 }, far_ = 0;
        double off = 0;
        FogLookType(ty, den, FTT_TYPE + 3, 3, FOGX_NONE, 0.25f, 1.0f, &lk), noise = lk.noise;
        CHECK(lk.nearRgb == 0xD8D8D8 || kFtyDeep[den] > 0 || ty != FTY_LOW, "White");
        Cam(520.0f, 0.466f, (float)W / H, 0.12f, 360.0f, V, P, feet);
        FogCurveMakeW(&lk.weight, 520.0f, 1, sinf(0.12f), 1.0f, &c);
        if (noise) {
            FogTyLut(b.hist, ty, den, FOGX_NONE, &lut);
            for (i = 0; i < FOG_NOISE_N * FOG_NOISE_N; ++i) g_noiseTA[i] = lut.a[b.v[i]], g_noiseTC[i] = lut.c[b.v[i]];
            FogCurvePlanN(&c, 0, lut.mean, FTY_FLAT_Y, FTY_NOISE_W, &p);
        } else FogCurvePlan(&c, 0, &p);
        FogGroundSetup(FOG_GR_LOW, V, P, feet, 520.0f, 0, 0, &g);
        if (lk.ground) FogGroundFloor(&g, &lk.floor); else FogGroundFloor(&g, &kFogFloor[0]), g.level = 0;
        g.vx = g.vy = 0, g.vw = W, g.vh = H, g.upK = lk.up, g.upW = c.b + c.L, H1 = g.fl.H;
        FogWaveSetup(V, P, feet, &c, den, kPh, &g.wv), FogTyTexMake(&g.wv, ty, kW, &tt);
        memset(&cf, 0, sizeof cf), cf.yh = 0.4f, cf.gs = 1, cf.ty = &tt, cf.gain = noise ? lut.gain : 1.0f;
        for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
            const float xf = (x + 0.5f) / W, yf = (y + 0.5f) / H, yr = (1 - 2 * yf) * 0.466f, e[3] = { 0, 360, 0 };
            const float d[3] = { (2 * xf - 1) * 0.466f * W / H, yr * cosf(0.12f) - sinf(0.12f), yr * sinf(0.12f) + cosf(0.12f) };
            float w = 1e9f;
            FogRayT r;
            for (i = 0; i < 13; ++i) {
                float t0 = 1, t1 = 1e9f;
                int ax = 0;
                for (k = 0; k < 3; ++k) {
                    const float u = (kB[i][k] - e[k]) / d[k], v = (kB[i][3 + k] - e[k]) / d[k];
                    if (min(u, v) > t0) t0 = min(u, v), ax = k;
                    t1 = min(t1, max(u, v));
                }
                if (t0 < t1 && t0 > 1 && t0 < w) w = t0, srf[y][x] = (unsigned char)(i * 3 + ax);
            }
            sw[y][x] = w, g_z[y][x] = p22 + p32 / w, g_fb[y][x][0] = g_fb[y][x][1] = g_fb[y][x][2] = 0;
            FogRayMake(&g, xf, yf, &r), FogRayWave(&g, xf, yf, &r), want[y][x] = FogRayAt(&c, &g, &r, w) * (float)(lk.nearRgb & 255), ht[y][x] = r.h0 - r.m * w;
        }
        g_draws = g_badCover = g_nan = 0, g_blend = 0, g_mist = ty == FTY_LOW, memset(hist, 0, sizeof hist);
        CHECK(FogDraw(&g_dev, &p, &c, &lk, NULL, NULL, FOG_HOLE_ALL, 520.0f, noise ? &cf : NULL, &g, 0, &quads, &lq) && quads <= 36 && !g_badCover && !g_nan, "%s %d: drawn (%d, %d, %d)", kFtyName[ty], den, quads, g_badCover, g_nan);
        g_mist = 0;
        for (y = 1; y < H; ++y) for (x = 1; x < W; ++x) {
            const float e = g_fb[y][x][1] - want[y][x];
            const int in = ty == FTY_LOW && ht[y][x] < H1 * 1.1f;
            if (in && ht[y][x] > 5 && ht[y][x] < H1) off += fabsf(e), ++far_;
            for (k = 0; k < 2; ++k) {
                const int oy = y - k, ox = x - !k;
                float s;
                if (srf[oy][ox] != srf[y][x] || ht[y][x] < 5 || (in && ht[oy][ox] >= H1 * 1.1f)) continue;  // (one surface; not the floor)
                s = fabsf(e - (g_fb[oy][ox][1] - want[oy][ox])), ++n[in], ++hist[in][min(4095, (int)(s * 16))];
                if (s > most[in]) most[in] = s;
            }
        }
        for (k = 0; k < 2; ++k) { int left = n[k] / 1000; for (i = 4095; i > 0 && (left -= hist[k][i]) >= 0; --i) ; p999[k] = (i + 1) / 16.0f; }
        if (!den) printf("  %-12s", kFtyName[ty]);
        printf(ty == FTY_LOW ? " %.1f / %.1f | %.1f / %.1f | %.1f ;" : " %.1f / %.1f ;", p999[0], most[0], p999[1], most[1], far_ ? off / far_ : 0.0);
        if (den == FOGW_N - 1) printf("\n");
        if (ty != FTY_LOW) continue;
        CHECK(p999[0] <= 2.1f && most[0] <= 4.0f, "Low Mist, %s: a line of %.1f (most %.1f) levels on a wall, the ceiling or a beam", kFogWName[den], p999[0], most[0]);
        CHECK(p999[1] <= 12.0f, "Low Mist, %s: a line of %.1f levels in its layer", kFogWName[den], p999[1]);
        CHECK(off / far_ < 4.0, "Low Mist, %s: a pattern on the mist: %.1f levels off the smooth fog", kFogWName[den], off / far_);
        CHECK(g_blend / (W * H) < 18.5, "Low Mist, %s: %.1f screens blended (v3.89 at Ultra: 19.0)", kFogWName[den], g_blend / (W * H));
        blend[den] = g_blend / (W * H);
    }
    printf("  Low Mist: screens blended in this room: %.1f %.1f %.1f %.1f\n", blend[0], blend[1], blend[2], blend[3]);
}
// v3.91 GLOW: the Darkness sinks the fog's colour and nothing else: over black the light left is colour x k, over white what is hidden stays
static void TestDarkFog(float p22, float p32)
{
    static const float kK[3] = { 1.0f, 0.5f, 0.0f };
    static int got[2][3];
    const FogWeightT wt = FogWeightPick(1);
    static FogCurveT c;
    static FogPlanT p;
    FogLookT lk;
    int i, bg, x, y, k, quads = 0, lq = 0;
    FogLookCustom(&wt, 0, 0xFFFFFF, 0, 0, 0, &lk);
    FogCurveMakeW(&wt, 668.0f, 1, sinf(0.257f), 1.0f, &c), FogCurvePlan(&c, 0, &p);
    for (bg = 0; bg < 2; ++bg) for (i = 0; i < 3; ++i) {
        for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
            g_z[y][x] = p22 + p32 / 2500.0f;
            for (k = 0; k < 3; ++k) g_fb[y][x][k] = bg ? 255 : 0;
        }
        g_fogDrkK = kK[i];
        FogDraw(&g_dev, &p, &c, &lk, NULL, NULL, FOG_HOLE_ALL, 668.0f, NULL, NULL, 0, &quads, &lq);
        got[bg][i] = g_fb[H / 2][W / 2][0];
    }
    g_fogDrkK = 1.0f;
    CHECK(got[0][0] > 40 && abs(got[0][1] - got[0][0] / 2) <= 12 && got[0][2] == 0, "the fog's colour sinks: %d, %d, %d", got[0][0], got[0][1], got[0][2]);
    CHECK(abs((got[1][2] - got[0][2]) - (got[1][0] - got[0][0])) <= 3, "it hides as much as before (%d / %d)", got[1][2] - got[0][2], got[1][0] - got[0][0]);
}
// v3.91 STAIRS: a hall with a stair to an upper floor (800 up, treads of 32 x 50), her walk up and down it, seen by a camera that stands still, through
// the shipped FogGroundFrame, FogWaveFrame and FogDraw. The mist is white, the room black: what a wall pixel shows is what the fog hides there.
// sheet: also the pictures (out\stairs_*.ppm), shaded
enum { ST_N = 25, ST_BOX = ST_N + 8 };
static float g_stB[ST_BOX][6];
static CollMake g_stC;
static float g_stR[3][3], g_stE[3];     // the camera: rows right, down, forward; the eye
static float g_stW[H][W];               // the room's view depth and colour
static int g_stCol[H][W];
#define ST_TAN 0.50f
static void StRoom(void)
{
    static const float kB[8][6] = { { -900, 0, -1300, 900, 60, 3300 }, { -900, -800, 1650, 900, -760, 3300 }, { -960, -1800, -1300, -900, 60, 3300 }, { 900, -1800, -1300, 960, 60, 3300 },
        { -900, -1800, 3300, 900, 60, 3360 }, { -900, -1860, -1300, 900, -1800, 3300 }, { 500, -260, 100, 700, 0, 300 }, { 560, -1040, 2300, 760, -800, 2500 } };  // floors, walls, ceiling, a crate below and one above
    int i;
    memcpy(g_stB, kB, sizeof kB);
    g_stC.n = 0, CmQuad(&g_stC, -900, -1300, 900, 3300, 0, 0), CmQuad(&g_stC, -900, 1650, 900, 3300, -800, -800);
    for (i = 0; i < ST_N; ++i) {
        const float b[6] = { -200, -32.0f * (i + 1), 400 + 50.0f * i, 200, 0, 450 + 50.0f * i };
        memcpy(g_stB[8 + i], b, sizeof b), CmQuad(&g_stC, -200, b[2], 200, b[5], b[1], b[1]);
    }
    g_mColl = (DWORD)(size_t)CmFile(&g_stC);
}
static float StFeetY(float z) { return z < 400 ? 0.0f : z >= 1650 ? -800.0f : -32.0f * floorf((z - 400) / 50 + 1); }
static void StCam(const float eye[3], const float at[3])
{
    float f[3], r[3], d[3], l;
    int i;
    for (i = 0; i < 3; ++i) f[i] = at[i] - eye[i];
    l = sqrtf(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
    for (i = 0; i < 3; ++i) f[i] /= l, g_stE[i] = eye[i];
    l = sqrtf(f[0] * f[0] + f[2] * f[2]), r[0] = f[2] / l, r[1] = 0, r[2] = -f[0] / l;
    d[0] = f[1] * r[2] - f[2] * r[1], d[1] = f[2] * r[0] - f[0] * r[2], d[2] = f[0] * r[1] - f[1] * r[0];  // down = forward x right (y grows down)
    memset(g_mV, 0, sizeof g_mV), memset(g_mP, 0, sizeof g_mP), g_mV[15] = 1;
    for (i = 0; i < 3; ++i) g_stR[0][i] = r[i], g_stR[1][i] = d[i], g_stR[2][i] = f[i], g_mV[4 * i] = r[i], g_mV[4 * i + 1] = d[i], g_mV[4 * i + 2] = f[i];
    for (i = 0; i < 3; ++i) g_mV[12 + i] = -(eye[0] * g_stR[i][0] + eye[1] * g_stR[i][1] + eye[2] * g_stR[i][2]);
    g_mP[0] = 1 / (ST_TAN * W / H), g_mP[5] = -1 / ST_TAN, g_mP[11] = 1, g_mP[14] = 1;
}
static float StView(const float p[3], int i) { return (p[0] - g_stE[0]) * g_stR[i][0] + (p[1] - g_stE[1]) * g_stR[i][1] + (p[2] - g_stE[2]) * g_stR[i][2]; }
static void StTrace(int her)  // her: a figure 330 high stands at her feet
{
    static const int kC[3] = { 92, 128, 74 };
    int x, y, i, k, n = ST_BOX + (her ? 2 : 0);
    float b[ST_BOX + 2][6];
    memcpy(b, g_stB, sizeof g_stB);
    if (her) {
        const float a[2][6] = { { -34, -270, -34, 34, 0, 34 }, { -20, -330, -20, 20, -274, 20 } };
        for (i = 0; i < 2; ++i) for (k = 0; k < 6; ++k) b[ST_BOX + i][k] = a[i][k] + g_mFeet[k % 3];
    }
    for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
        const float a = (2 * (x + 0.5f) / W - 1) * ST_TAN * W / H, c = (2 * (y + 0.5f) / H - 1) * ST_TAN;
        float d[3], w = 1e9f;
        g_stCol[y][x] = 0;
        for (k = 0; k < 3; ++k) d[k] = a * g_stR[0][k] + c * g_stR[1][k] + g_stR[2][k];
        for (i = 0; i < n; ++i) {
            float t0 = 1, t1 = 1e9f;
            int ax = 0;
            for (k = 0; k < 3; ++k) {
                const float q = fabsf(d[k]) < 1e-6f ? 1e-6f : d[k], u = (b[i][k] - g_stE[k]) / q, v = (b[i][3 + k] - g_stE[k]) / q;
                if (min(u, v) > t0) t0 = min(u, v), ax = k;
                t1 = min(t1, max(u, v));
            }
            if (t0 < t1 && t0 > 1 && t0 < w) w = t0, g_stCol[y][x] = i >= ST_BOX ? 0x100 : kC[ax] * (i >= 8 ? 4 : 3) / 4;
        }
        g_stW[y][x] = w;
    }
}
// one drawn frame with her at z on the stair's line. type FTY_*, or FTY_CUSTOM with Ground Fog High. 1 = the layer is drawn
static FogGroundT g_stG;
static int g_stSkip;  // 1: everything but the drawing itself
static float g_stHoleW = FOG_HOLE_ALL;  // v3.95.1 MIST
static int StFrame(int ty, int den, float x, float z, float dt, int shaded, float p22, float p32)
{
    static FogCurveT c;
    static FogPlanT p;
    static FogGroundT gr;
    const Viewport8 vp = { 0, 0, W, H, 0, 1 };
    const FogWeightT wt = FogWeightPick(den);
    FogLookT lk;
    float fig[2][2], pw;
    int i, k, quads, lq, layer;
    const FogGroundT *gp;
    g_mFeet[0] = x, g_mFeet[1] = StFeetY(z), g_mFeet[2] = z, ++g_fxFrame, g_dofQf.QuadPart = 1000000, g_clock += (LONGLONG)(dt * 1e6f);
    pw = StView(g_mFeet, 2);
    fig[0][0] = (0.5f + 0.5f * StView(g_mFeet, 0) / pw * g_mP[0]) * W, fig[0][1] = (0.5f + 0.5f * StView(g_mFeet, 1) / pw / ST_TAN) * H, fig[1][0] = fig[1][1] = 0;
    if (ty == FTY_CUSTOM) FogLookCustom(&wt, 0, 0xFFFFFF, FOG_GR_HIGH, 0, 0, &lk);
    else FogLookType(ty, den, FTT_TYPE + 3, 3, FOGX_NONE, 0.25f, 1.0f, &lk), lk.noise = 0;
    lk.wind[0] = lk.wind[1] = 0;
    if (!shaded) lk.nearRgb = lk.farRgb = 0xFFFFFF;
    else if (ty == FTY_ROLL) lk.nearRgb = lk.farRgb = 0xC8C8C8;
    layer = lk.ground ? FogGroundFrame(&gr, &lk, pw, 1, (const float (*)[2])fig, 1, &vp) : 0;
    FogCurveMakeW(&lk.weight, pw, 1, g_stR[2][1], 1.0f, &c), FogCurvePlan(&c, 0, &p);
    gp = FogWaveFrame(layer ? &gr : NULL, &gr, &lk, &c, 1, pw, FOGX_NONE, dt, &vp);
    g_stG = gr;
    if (g_stSkip) return layer;
    for (i = 0; i < H; ++i) for (k = 0; k < W; ++k) {
        const int s = shaded ? g_stCol[i][k] : 0;
        g_z[i][k] = p22 + p32 / g_stW[i][k], g_fb[i][k][0] = s & 0x100 ? 40 : s * 7 / 8, g_fb[i][k][1] = s & 0x100 ? 50 : s * 7 / 8, g_fb[i][k][2] = s & 0x100 ? 200 : s;
    }
    g_mist = ty == FTY_LOW, g_draws = 0;
    FogDraw(&g_dev, &p, &c, &lk, NULL, NULL, g_stHoleW, pw, NULL, gp, 0, &quads, &lq);
    g_mist = 0;
    return layer;
}
// the world height (up from the lower floor) where the mist on the left wall at depth z has thinned to half: from the picture
static float StTop(float z)
{
    float h, most = 0, a = 0, was = 0, air = 0, v[5] = { 0 };
    int n;
    int pass;
    for (pass = 0; pass < 2; ++pass)
        for (h = 4, n = 0; h < 1700; h += 4) {
            const float p[3] = { -899.0f, -h, z }, w = StView(p, 2), x = (0.5f + 0.5f * StView(p, 0) / w * g_mP[0]) * W, y = (0.5f + 0.5f * StView(p, 1) / w / ST_TAN) * H;
            if (!(w > 1) || x < 1 || x >= W - 1 || y < 1 || y >= H - 1 || fabsf(g_stW[(int)y][(int)x] - w) > 0.04f * w) continue;
            // v3.93.1 MIST: a mean over 20 units (a row of the picture is about 16): one level more or less moved the height by a whole row, 144 or 160
            v[n++ % 5] = (float)g_fb[(int)y][(int)x][0], was = a, a = n < 5 ? (float)g_fb[(int)y][(int)x][0] : (v[0] + v[1] + v[2] + v[3] + v[4]) / 5;
            if (!pass) most = a > most && h < 60 ? a : most, air = h < 700 ? a : air;  // (air: the distance fog alone, over the layer)
            else if (h > 8 && was >= 0.5f * (most + air) && a < 0.5f * (most + air)) return h - 8;
        }
    return -1;
}
static void StPpm(const char *name)
{
    char s[80];
    FILE *f;
    int x, y;
    sprintf_s(s, sizeof s, "out\\stairs_%s.ppm", name);
    if (fopen_s(&f, s, "wb")) return;
    fprintf(f, "P6 %d %d 255\n", W, H);
    for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) fputc(g_fb[y][x][2], f), fputc(g_fb[y][x][1], f), fputc(g_fb[y][x][0], f);
    fclose(f);
}
static void TestStairs(float p22, float p32, int sheet)
{
    static const float kEye[3] = { 820, -1150, -1150 }, kAt[3] = { -260, -330, 900 };
    static const int kTy[3] = { FTY_LOW, FTY_LOW, FTY_CUSTOM }, kDen[3] = { FOGW_LOW, FOGW_ULTRA, FOGW_LOW };
    static const float kZ[3] = { 300, 1010, 2300 };
    static const char *const kName[2] = { "low", "ultra" };
    int t, i, j;
    StRoom(), StCam(kEye, kAt);
    for (t = 0; t < 2 && sheet; ++t) for (i = 0; i < 3; ++i) {
        char s[40];
        g_mRoomN = 0, StFrame(kTy[t], kDen[t], 0, kZ[i], 0.02f, 1, p22, p32), g_mRoomN = 100;  // (as after a load)
        StTrace(1), StFrame(kTy[t], kDen[t], 0, kZ[i], 0.02f, 1, p22, p32);
        sprintf_s(s, sizeof s, "%s_%d", kName[t], i), StPpm(s);
    }
    StTrace(0);
    for (t = 0; t < 3; ++t) {
        float z, top0, lo = 1e9f, hi = -1e9f, up;
        int drawn = 1, n = 0;
        g_stSkip = 0, g_mRoomN = 0, StFrame(kTy[t], kDen[t], 0, 0, 0.02f, 0, p22, p32), g_mRoomN = 100;
        drawn &= StFrame(kTy[t], kDen[t], 0, 0, 0.02f, 0, p22, p32), top0 = StTop(900);
        CHECK(drawn && top0 > 20, "kind %d: a layer on the lower floor (its half height %g)", t, top0);
        for (z = 0; z < 1600; z += 5.5f) {  // up the stair at 330 units a second
            g_stSkip = ++n % 29 != 0;  // (one picture in 29 is drawn and measured)
            drawn &= StFrame(kTy[t], kDen[t], 0, z, 1 / 60.0f, 0, p22, p32);
            if (g_stSkip) continue;
            up = StTop(900), lo = up < lo ? up : lo, hi = up > hi ? up : hi;
        }
        printf("stairs, %s: on the wall the mist's half height stays between %.0f and %.0f over her walk up (800 up)\n", t == 2 ? "Custom, Ground Fog High" : t ? "Low Mist Ultra" : "Low Mist Low", lo, hi);
        g_stSkip = 1;
        CHECK(drawn, "drawn in every frame (her feet still match depth of field's)");
        CHECK(hi - lo <= 40 && fabsf(lo - top0) <= 40, "kind %d: the layer's height in the world is constant on the stair (%g .. %g)", t, lo, hi);
        for (; z < 2700; z += 5.5f) StFrame(kTy[t], kDen[t], 0, z, 1 / 60.0f, 0, p22, p32);
        for (i = 0; i < 30; ++i) StFrame(kTy[t], kDen[t], 0, z, 1 / 60.0f, 0, p22, p32);
        CHECK(g_stG.floorY == -800, "on the upper floor: its own layer (%g)", g_stG.floorY);
        for (j = 0, up = 0; z > 0; z -= 5.5f) {  // and down: what the fog hides of her own place never comes near solid
            float a;
            FogRayT r;
            StFrame(kTy[t], kDen[t], 0, z, 1 / 60.0f, 0, p22, p32);
            FogRayMake(&g_stG, (0.5f + 0.5f * StView(g_mFeet, 0) / StView(g_mFeet, 2) * g_mP[0]), 0.5f + 0.5f * StView(g_mFeet, 1) / StView(g_mFeet, 2) / ST_TAN, &r);
            a = FogRayHide(&g_stG, &r, StView(g_mFeet, 2)), j += a > 0.6f, up = a > up ? a : up;
            if (g_mFeet[1] > -500) CHECK(g_stG.floorY == 0, "going down: the lower floor's layer (%g at %g)", g_stG.floorY, g_mFeet[1]);
        }
        printf("  walking down, the most the layer hides of her feet: %.2f; over 0.6 in %d frame(s)\n", up, j);
        CHECK(up < 0.8f && j <= 12, "kind %d: walking down she was inside solid mist in %d frames (%.2f)", t, j, up);
    }
    // on one floor the layer is what it was, to the bit (v3.91.2 MISTW: its plane, height and place; the rest is the room's map: TestWorld); the check of her feet stays with her feet
    for (t = 0; t < 3; ++t) for (i = 0; i < 40; ++i) {
        FogGroundT a;
        const float z = 20.0f * i - 500, pw = (StFrame(kTy[t], kDen[t], -500, z < 390 ? z : 390, 1 / 60.0f, 0, p22, p32), StView(g_mFeet, 2));
        FogLookT lk;
        const FogWeightT wt = FogWeightPick(kDen[t]);
        if (t == 2) FogLookCustom(&wt, 0, 0xFFFFFF, FOG_GR_HIGH, 0, 0, &lk);
        else FogLookType(kTy[t], kDen[t], FTT_TYPE + 3, 3, FOGX_NONE, 0.25f, 1.0f, &lk);
        CHECK(FogGroundSetup(lk.ground, g_mV, g_mP, g_mFeet, pw, 0, 0, &a) == 1, "usable");
        FogGroundFloor(&a, &lk.floor), a.vx = g_stG.vx, a.vy = g_stG.vy, a.vw = g_stG.vw, a.vh = g_stG.vh, a.wv = g_stG.wv, a.upK = g_stG.upK, a.upW = g_stG.upW;
#ifdef FOG_FLD_N
        a.fld = g_stG.fld, a.eyeY = g_stG.eyeY, a.eyeK = g_stG.eyeK, a.tol = g_stG.tol, a.cutH = g_stG.cutH, a.fl.open = g_stG.fl.open;
        a.in = g_stG.in, a.bS = g_stG.bS, a.bR = g_stG.bR, a.bN = g_stG.bN, a.wr = g_stG.wr, a.iwc = g_stG.iwc;
#endif
        CHECK(!memcmp(&a, &g_stG, sizeof a), "on the floor the frame is the old one to the bit");
    }
    {   // the matrices put her feet elsewhere: no layer, on the stair too
        const Viewport8 vp = { 0, 0, W, H, 0, 1 };
        float fig[2][2] = { { 0 } };
        FogLookT lk;
        FogGroundT a;
        FogLookType(FTY_LOW, FOGW_LOW, FTT_TYPE, 3, FOGX_NONE, 0.25f, 1.0f, &lk);
        StFrame(FTY_LOW, FOGW_LOW, 0, 1010, 0.02f, 0, p22, p32);
        fig[0][1] = (0.5f + 0.5f * StView(g_mFeet, 1) / StView(g_mFeet, 2) / ST_TAN) * H, ++g_fxFrame;
        CHECK(FogGroundFrame(&a, &lk, StView(g_mFeet, 2), 1, (const float (*)[2])fig, 1, &vp) == 1, "her feet match");
        CHECK(FogGroundFrame(&a, &lk, 1.3f * StView(g_mFeet, 2), 1, (const float (*)[2])fig, 1, &vp) == 0, "her depth does not match");
        fig[0][1] -= 0.2f * H;
        CHECK(FogGroundFrame(&a, &lk, StView(g_mFeet, 2), 1, (const float (*)[2])fig, 1, &vp) == 0, "her place on the screen does not match");
    }
}
// v3.91.2 MISTW: the mist lies in the world. The same hall and stair: what the picture shows at places of the room while she stands on the lower floor,
// on the stair and upstairs. (v3.91.1: one layer, at her feet's floor: the upper floor bare until she is there, then the hall bare)
static float StAt(float x, float y, float z)  // the mist seen at a place of the room, 0 .. 255; -1: not on the screen or hidden
{
    const float p[3] = { x, y, z }, w = StView(p, 2), px = (0.5f + 0.5f * StView(p, 0) / w * g_mP[0]) * W, py = (0.5f + 0.5f * StView(p, 1) / w / ST_TAN) * H;
    if (!(w > 1) || px < 1 || px >= W - 1 || py < 1 || py >= H - 1 || fabsf(g_stW[(int)py][(int)px] - w) > 0.04f * w) return -1;
    return (float)g_fb[(int)py][(int)px][0];
}
static void LeCam(float h, float pitch);
static void LeTrace(int her);
static void TestWorld(float p22, float p32)
{
    static const float kEye[2][3] = { { 820, -1500, -1150 }, { 600, -1250, 2700 } }, kAt[2][3] = { { -200, -500, 1300 }, { -200, -300, 400 } };  // from the hall's end; from upstairs over the edge
    static const float kP[8][3] = { { -700, 0, 600 }, { -500, 0, 1300 }, { 400, -800, 2300 }, { -500, -800, 2700 }, { 0, -224, 725 }, { 0, -576, 1275 }, { -500, 0, -600 }, { -100, 0, -900 } };  // the hall, the upper floor, two treads; the hall for the second eye
    static const char *const kN[8] = { "hall", "hall, far", "upstairs", "upstairs, far", "tread", "tread, high", "hall from upstairs", "hall from upstairs, far" };
    static const int kTy[4] = { FTY_LOW, FTY_LOW, FTY_ROLL, FTY_CUSTOM }, kDen[4] = { FOGW_LOW, FOGW_ULTRA, FOGW_HIGH, FOGW_LOW };
    static const float kZ[7] = { -300, 300, 610, 1010, 1700, 1900, 2100 };
    int t, i, k, n;
    StRoom(), g_stSkip = 0;
    for (t = 0; t < 4; ++t) {
        float lo[2][8], hi[2][8];  // [0] the picture, [1] the layer alone (Rolling Fog and Custom have the fog of the distance too, which goes with her)
        for (k = 0; k < 8; ++k) lo[0][k] = lo[1][k] = 1e9f, hi[0][k] = hi[1][k] = -1e9f;
        for (i = 0; i < 7; ++i) {
            if (i == 0 || i == 4) StCam(kEye[i / 4], kAt[i / 4]), StTrace(0);
            g_mRoomN = 0, StFrame(kTy[t], kDen[t], 0, kZ[i], 0.02f, 0, p22, p32), g_mRoomN = 100, StFrame(kTy[t], kDen[t], 0, kZ[i], 0.02f, 0, p22, p32);
            for (k = i < 4 ? 0 : 6; k < (i < 4 ? 6 : 8); ++k) {
                const float *const p = kP[k], w = StView(p, 2), dx = p[0] - g_mFeet[0], dy = p[1] - g_mFeet[1], dz = p[2] - g_mFeet[2];
                float a[2], near_;
                FogRayT ray;
                CHECK(StAt(p[0], p[1], p[2]) >= 0, "%s is seen", kN[k]);
                FogRayMake(&g_stG, 0.5f + 0.5f * StView(p, 0) / w * g_mP[0], 0.5f + 0.5f * StView(p, 1) / w / ST_TAN, &ray);
                if (w < 1.2f * StView(g_mFeet, 2) && (k < 4 || k > 5)) continue;  // (between the eye and her it thins out, on one level floor too)
                near_ = sqrtf(dx * dx + dy * dy + dz * dz) / (188.0f * g_stG.fl.reachM), near_ = g_stG.fl.at0 + (g_stG.fl.far_ - g_stG.fl.at0) * FogEaseT(near_ < 1 ? near_ : 1);  // (near her it is thinner, on one level floor too: taken out)
                a[0] = StAt(p[0], p[1], p[2]) / (near_ > 0.05f ? near_ : 0.05f), a[1] = 255.0f * FogRayHide(&g_stG, &ray, w * 0.995f) / (near_ > 0.05f ? near_ : 0.05f);
                for (n = 0; n < 2; ++n) lo[n][k] = a[n] < lo[n][k] ? a[n] : lo[n][k], hi[n][k] = a[n] > hi[n][k] ? a[n] : hi[n][k];
            }
        }
        for (n = t < 2 ? 0 : 1; n < 2; ++n) {
            printf("world, kind %d, %s:", t, n ? "layer" : "picture");
            for (k = 0; k < 8; ++k) printf(" %s %.0f..%.0f;", kN[k], lo[n][k], hi[n][k]);
            printf("\n");
            for (k = 0; k < 8; ++k) if (k < 4 || k > 5) CHECK(lo[n][k] > max(hi[n][4], hi[n][5]) + 40, "kind %d: %s has its mist wherever she stands (%g .. %g), the treads have none", t, kN[k], lo[n][k], hi[n][k]);
            for (k = 0; k < 8; ++k) if (k < 4 || k > 5) CHECK(hi[n][k] - lo[n][k] < 30, "kind %d: %s: the same mist wherever she stands (%g .. %g)", t, kN[k], lo[n][k], hi[n][k]);
        }
    }
#ifdef FOG_FLD_N
    {   // a level corridor: the picture is the one without the map (v3.91's own code), to the bit
        static int was[H][W];
        static const float kH[4] = { 430, 200, 80, 30 };
        int x, y, most = 0;
        g_stC.n = 0, CmQuad(&g_stC, -700, -1500, 700, 3000, 0, 0);
        CmWall(&g_stC, -700, -1500, -700, 3000, -800, 0), CmWall(&g_stC, 700, -1500, 700, 3000, -800, 0), CmWall(&g_stC, -700, -1500, 700, -1500, -800, 0), CmWall(&g_stC, -700, 3000, 700, 3000, -800, 0);
        g_mColl = (DWORD)(size_t)CmFile(&g_stC);
        for (t = 0; t < 4; ++t) for (i = 0; i < 4; ++i) {
            LeCam(kH[i], 0.1f), LeTrace(0), g_mRoomN = 0, StFrame(kTy[t], kDen[t], 0, 0, 0.02f, 0, p22, p32), g_mRoomN = 100, g_fogFfd.ok = 0;
            StFrame(kTy[t], kDen[t], 0, 0, 0.0f, 0, p22, p32);
            for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) was[y][x] = g_fb[y][x][0];
            g_fogFfd.ok = 1, StFrame(kTy[t], kDen[t], 0, 0, 0.0f, 0, p22, p32);
            CHECK(g_stG.fld != NULL, "the map is used");
            for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) most = max(most, abs(g_fb[y][x][0] - was[y][x]));
        }
        printf("world: a level corridor with and without the map: %d level(s) apart at most\n", most);
        CHECK(most == 0, "a level floor looks as it did (%d)", most);
    }
#endif
}
// v3.91 MIST: a corridor with a far wall, a wheel and her figure, seen by a shoulder camera that goes down to the floor and tilts up: through the shipped
// FogGroundFrame, FogWaveFrame, FogDraw. White mist, a black room. sheet: also the pictures (out\mist_*.ppm), shaded
#define LE_ZF 3000.0f
static void LeCam(float h, float pitch) { const float e[3] = { -150, -h, -430 }, a[3] = { -120, -h - 1000 * sinf(pitch), -430 + 1000 * cosf(pitch) }; StCam(e, a); }
static void LeTrace(int her)
{
    static const float kB[7][6] = { { -700, 0, -1500, 700, 60, 3000 }, { -700, -800, -1500, 700, -740, 3000 }, { -760, -800, -1500, -700, 0, 3000 }, { 700, -800, -1500, 760, 0, 3000 }, { -700, -800, 3000, 700, 0, 3060 },
        { -34, -270, -34, 34, 0, 34 }, { -20, -330, -20, 20, -274, 20 } };
    static const int kC[3] = { 92, 128, 74 };
    int x, y, i, k;
    for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
        const float a = (2 * (x + 0.5f) / W - 1) * ST_TAN * W / H, c = (2 * (y + 0.5f) / H - 1) * ST_TAN;
        float d[3], w = 1e9f;
        g_stCol[y][x] = 0;
        for (k = 0; k < 3; ++k) d[k] = a * g_stR[0][k] + c * g_stR[1][k] + g_stR[2][k];
        for (i = 0; i < (her ? 7 : 5); ++i) {
            float t0 = 1, t1 = 1e9f;
            int ax = 0;
            for (k = 0; k < 3; ++k) {
                const float q = fabsf(d[k]) < 1e-6f ? 1e-6f : d[k], u = (kB[i][k] - g_stE[k]) / q, v = (kB[i][3 + k] - g_stE[k]) / q;
                if (min(u, v) > t0) t0 = min(u, v), ax = k;
                t1 = min(t1, max(u, v));
            }
            if (t0 < t1 && t0 > 1 && t0 < w) w = t0, g_stCol[y][x] = i > 4 ? 0x100 : kC[ax] * 3 / 4;
        }
        if (her) {  // the wheel: its axle across the corridor, 230 high, at z 800
            const float ey = g_stE[1] + 230, ez = g_stE[2] - 800, A = d[1] * d[1] + d[2] * d[2], B = ey * d[1] + ez * d[2], q = B * B - A * (ey * ey + ez * ez - 230.0f * 230.0f);
            const float s0 = q > 0 ? (-B - sqrtf(q)) / A : 0, sx = fabsf(d[0]) < 1e-6f ? 0 : (-360 - g_stE[0]) / d[0];
            if (s0 > 1 && s0 < w && g_stE[0] + s0 * d[0] > -480 && g_stE[0] + s0 * d[0] < -360) w = s0, g_stCol[y][x] = 60 + (int)(40 * fabsf(sinf(12 * atan2f(ey + s0 * d[1], ez + s0 * d[2]))));
            if (sx > 1 && sx < w && (ey + sx * d[1]) * (ey + sx * d[1]) + (ez + sx * d[2]) * (ez + sx * d[2]) < 230.0f * 230.0f) {
                const float rr = sqrtf((ey + sx * d[1]) * (ey + sx * d[1]) + (ez + sx * d[2]) * (ez + sx * d[2]));
                w = sx, g_stCol[y][x] = rr < 120 ? 120 : 70;
            }
        }
        g_stW[y][x] = w;
    }
}
// the height on a wall (x, z) where the mist is half of what it is near the floor there; -1: not on the screen
static float LeTop(float x0, float z)
{
    float h, most = 0, a = 0, was = 0, air = 0, lo = 1e9f;
    int pass;
    for (pass = 0; pass < 2; ++pass) for (h = 6; h < 780; h += 3) {
        const float p[3] = { x0, -h, z }, w = StView(p, 2), x = (0.5f + 0.5f * StView(p, 0) / w * g_mP[0]) * W - 0.5f, y = (0.5f + 0.5f * StView(p, 1) / w / ST_TAN) * H - 0.5f;
        const int xi = (int)x, yi = (int)floorf(y);
        if (!(w > 1) || xi < 1 || xi >= W - 1 || yi < 1 || yi >= H - 2 || fabsf(g_stW[yi][xi] - w) > 0.06f * w || fabsf(g_stW[yi + 1][xi] - w) > 0.06f * w) continue;
        was = a, a = g_fb[yi][xi][0] + (g_fb[yi + 1][xi][0] - g_fb[yi][xi][0]) * (y - yi);
        if (pass && (lo > 24 || air > most - 60)) return -1;  // (its foot is not on the screen, or no mist on it to speak of)
        if (!pass) most = a > most ? a : most, air = a, lo = min(lo, h);
        else if (was >= 0.5f * (most + air) && a < 0.5f * (most + air)) return h;
    }
    return -1;
}
static void TestLowEye(float p22, float p32, int sheet)
{
    static const int kTy[5] = { FTY_LOW, FTY_LOW, FTY_ROLL, FTY_RUST, FTY_CUSTOM }, kDen[5] = { FOGW_LOW, FOGW_ULTRA, FOGW_LOW, FOGW_LOW, FOGW_LOW };
    static const float kEye[5] = { 330, 150, 80, 40, 15 };
    static int was[H][W];
    int t, i, x, y;
    g_stC.n = 0, CmQuad(&g_stC, -700, -1500, 700, 3000, 0, 0), g_mColl = (DWORD)(size_t)CmFile(&g_stC), g_stSkip = 0;
    for (t = 0; t < 3 && sheet; ++t) for (i = 0; i < 10; ++i) {  // Low Mist Ultra level and tilted, Rolling Fog
        char s[40];
        if (t == 2 && i > 4) break;
        LeCam(kEye[i % 5], t == 2 ? 0.2f : i > 4 ? 0.4363f : 0.0f), g_mRoomN = 0;
        LeTrace(1), StFrame(t == 2 ? FTY_ROLL : FTY_LOW, t ? t == 2 ? FOGW_HIGH : FOGW_LOW : FOGW_ULTRA, 0, 0, 0.02f, 1, p22, p32), g_mRoomN = 100;
        sprintf_s(s, sizeof s, "mist%d_%d", t, i), StPpm(s);
    }
    for (t = 0; t < 5; ++t) {
        float lineMost = 0, jump = 0, sLo = 1e9f, sHi = 0, fLo = 1e9f, fHi = 0, jumpAt = 0, lineAt = 0, over = 0, up = 0;
        int layers = 1;
        const float lkH = kTy[t] == FTY_LOW ? kFtyLow[kDen[t]].H : t == 4 ? kFogFloor[FOG_GR_HIGH].H : kFtyPool[kTy[t] == FTY_RUST].H;  // (the line: for an eye in the layer; near H / 0.6 it is v3.90's frame)
        for (i = 0; i <= 32; ++i) {  // down from 330 to 10, from 20 degrees down to 45 up; each place and one a hair further on
            const float q = i / 32.0f, h = 330 - 320 * q, pitch = 0.01745f * (-20 + 65 * q);
            float a;
            int pass, j = 0;
            g_mRoomN = 0;
            for (pass = 0; pass < 2; ++pass) {
                LeCam(h - 0.25f * pass, pitch), LeTrace(0), g_blend = 0;
                layers &= StFrame(kTy[t], kDen[t], 0, 0, 0.0f, 0, p22, p32), over = (float)(g_blend / (W * H)) > over ? (float)(g_blend / (W * H)) : over;
                for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
                    if (pass) j = max(j, abs(g_fb[y][x][0] - was[y][x]));
                    was[y][x] = g_fb[y][x][0];
                }
            }
            if (j > jump) jump = (float)j, jumpAt = h;
            for (y = 1; y < H && h <= lkH; ++y) for (x = W / 2 - 40; x < W / 2 + 40; ++x)  // the far wall, from row to row
                if (fabsf(g_stE[2] + g_stW[y][x] * (g_stR[2][2] + (2 * (y + 0.5f) / H - 1) * ST_TAN * g_stR[1][2] + (2 * (x + 0.5f) / W - 1) * ST_TAN * W / H * g_stR[0][2]) - LE_ZF) < 2 && fabsf(g_stW[y][x] - g_stW[y - 1][x]) < 40 &&
                    g_stW[y - 1][x] < 1e8f && abs(g_fb[y][x][0] - g_fb[y - 1][x][0]) > lineMost) lineMost = (float)abs(g_fb[y][x][0] - g_fb[y - 1][x][0]), lineAt = h;
            if ((a = LeTop(-699, 700)) > 0) sLo = min(sLo, a), sHi = max(sHi, a);
            if ((a = LeTop(0, 2999)) > 0) fLo = min(fLo, a), fHi = max(fHi, a);
        }
        // straight up out of it: the ceiling
        g_mRoomN = 0, LeCam(40, 1.0f), LeTrace(0), StFrame(kTy[t], kDen[t], 0, 0, 0, 0, p22, p32);
        for (y = 0; y < 20; ++y) for (x = 0; x < W; ++x) up += g_fb[y][x][0] / (20.0f * W);
        printf("low eye, %s %s: a hair's step changes a pixel by at most %.0f (eye %.0f); the steepest step on the far wall, eye in the layer, %.0f (eye %.0f); half height on the side wall %.0f .. %.0f, on the far wall %.0f .. %.0f; "
               "%.1f screens; straight up %.0f of 255\n", t == 4 ? "Custom" : kFtyName[kTy[t]], t == 4 ? "Ground Fog High" : kFogWName[kDen[t]], jump, jumpAt, lineMost, lineAt, sLo, sHi, fLo, fHi, over, up);
        CHECK(layers, "drawn in every picture");
        CHECK(jump <= 24, "low eye, %d: a jump of %.0f levels between two pictures (eye %.0f)", t, jump, jumpAt);
        {   // (the layer's own soft top, smooth from H down to about a quarter of it, is this steep on a wall 3430 away: 17.8 units a row)
            const float own = 1.5f * 235.0f * 17.8f / (0.77f * lkH);
            CHECK(lineMost <= own + 28, "low eye, %d: a line of %.0f levels on the far wall (eye %.0f; the layer's own top: %.0f)", t, lineMost, lineAt, own);
        }
        CHECK((!(sHi > 0) || sHi < 1.35f * sLo) && (!(fHi > 0) || fHi < 1.35f * fLo), "low eye, %d: the mist's height on a wall changes: %.0f .. %.0f, %.0f .. %.0f", t, sLo, sHi, fLo, fHi);
        CHECK(over < 36.5, "low eye, %d: %.1f screens blended", t, over);
        CHECK(up < 64, "low eye, %d: the ceiling straight above is clear (%.0f)", t, up);
        // her figure from an eye in the mist: some of it on her legs, never much, and none that matters on her head
        LeCam(40, 0.2f), LeTrace(1), StFrame(kTy[t], kDen[t], 0, 0, 0, 1, p22, p32);
        {
            const float leg[3] = { 0, -60, 0 };
            const int px = (int)((0.5f + 0.5f * StView(leg, 0) / StView(leg, 2) * g_mP[0]) * W), py = (int)((0.5f + 0.5f * StView(leg, 1) / StView(leg, 2) / ST_TAN) * H);
            const float hid = (g_fb[py][px][1] - 50) / 205.0f;
            printf("    her leg 60 up, eye 40: %.0f %% mist\n", 100 * hid);
            CHECK(g_stCol[py][px] == 0x100 && hid < 0.62f, "low eye, %d: she stays visible (%.2f)", t, hid);
            if (t == 1) CHECK(hid > 0.15f, "low eye, Ultra: mist between the eye and her leg (%.2f)", hid);
        }
    }
    g_mRoomN = 100;
}
// v3.91.1 SMG: the game's flat pictures (the submachine gun's muzzle flash 0x445160: PRIM 0x156, bit 3 clear) leave SHADEMODE flat on the device:
// every kind of fog has to look the same as without them, not in hard triangles
static void TestShade(float p22, float p32)
{
    static const float kEye[3] = { 330, 150, 80 };
    static int was[H][W][3];
    int ty, e, x, y, k;
    g_stC.n = 0, CmQuad(&g_stC, -700, -1500, 700, 3000, 0, 0), g_mColl = (DWORD)(size_t)CmFile(&g_stC), g_stSkip = 0;
    printf("after a flat picture of the game's, pixels of each fog that change:");
    for (ty = 0; ty < FTY_N; ++ty) {
        int n = 0, most = 0, fog = 0;
        for (e = 0; e < 3; ++e) {
            LeCam(kEye[e], 0), g_mRoomN = 0, LeTrace(1);
            g_shadeIn = 2, StFrame(ty, FOGW_ULTRA, 0, 0, 0.0f, 1, p22, p32), memcpy(was, g_fb, sizeof was);
            g_shadeIn = 1, StFrame(ty, FOGW_ULTRA, 0, 0, 0.0f, 1, p22, p32), g_mRoomN = 100;
            for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) for (k = 0; k < 3; ++k) {
                const int d = abs(g_fb[y][x][k] - was[y][x][k]);
                n += d > 0, most = d > most ? d : most, fog += g_fb[y][x][k] != 0;
            }
        }
        g_shadeIn = 0;
        printf(" %d (%d)", n, most);
        CHECK(fog > 1000, "type %d is drawn at all", ty);
        CHECK(!n, "type %d: a flat picture before the fog changes %d values, by up to %d", ty, n, most);
    }
    printf("\n");
}
// v3.91.1: a door while the fog is drawn: the next room's file is there in part (its head is the final one, its polygons are not). Its floors are read
// when it stands, and are then the same as without the door
static void TestDoor(void)
{
#ifdef FOGFLOOR_SIM_H
    static unsigned char file[sizeof g_stC.f];
    static FflRoom want;
    const float feet[3] = { 0, 0, 0 };
    unsigned i;
    StRoom(), g_mRoom = 5, g_mRoomN = 100, g_mStands = 1, g_dofQf.QuadPart = 1000000;
    ++g_fxFrame, FogFloorStep(feet), want = g_fogFlr;
    CHECK(want.ok && want.polys > 10, "the room's floors: %d", want.polys);
    memcpy(file, g_stC.f, sizeof file);
    g_mRoom = 6, g_mStands = 0;
    for (i = 0; i < 40; ++i) ((unsigned *)g_stC.f)[16 + i * 16 + 1] = 0xCDCDCDCDu, *(float *)(g_stC.f + 64 + 64 * i + 20) = -3000.0f;  // (half read)
    for (i = 0; i < 4; ++i) { ++g_fxFrame, FogFloorStep(feet); CHECK(!g_fogFlr.ok, "a room being read in: no floors taken from it"); }
    memcpy(g_stC.f, file, sizeof file), g_mStands = 1;
    ++g_fxFrame, FogFloorStep(feet);
    CHECK(g_fogFlr.ok && g_fogFlr.polys == want.polys && !memcmp(&g_fogFlr, &want, sizeof want), "it stands: its own floors (%d of %d)", g_fogFlr.polys, want.polys);
    g_mRoom = 1;
#endif
}
int main(int argc, char **argv)
{
    static float work[FOG_NOISE_N * FOG_NOISE_N], sw[H][W];
    int den, gl, cx, lit, box, x, y, i, k, wave = 0;
    float worst = 0.0f;
    const float n = 10.0f, f = 60000.0f, p22 = -n / (f - n), p32 = n * f / (f - n);
    g_vt[SPV_DRAWUP] = (void *)DDrawUP, g_vt[SPV_SETVS] = (void *)DSetVS, g_vt[SPV_SETTEX] = (void *)DSetTex, g_vt[SPV_SETTSS] = (void *)DSetTSS;
    g_vt[50] = (void *)DSetRS;
    g_proj_[10] = p22, g_proj_[14] = p32;
    FogNoiseFill(FOG_NOISE_SEED, g_noiseA, work);
    for (i = 0; i < FOG_GRID_N; ++i) for (k = 0; k < 3; ++k) g_fogGridCopy.near_[i][k] = (unsigned char)((i * 7 + k * 40) % 90), g_fogGridCopy.far_[i][k] = (unsigned char)((i * 3) % 60);
    if (argc > 2 && argv[2][0] == 'f') { TestShade(p22, p32), TestDoor(); printf("%d checks, %d failed\n", g_n, g_fail); return g_fail != 0; }
    if (argc > 2 && argv[2][0] == 'w') { TestWorld(p22, p32); printf("%d checks, %d failed\n", g_n, g_fail); return g_fail != 0; }  // v3.91.2 MISTW: x w
    if (argc > 2) { TestLowEye(p22, p32, argv[2][0] == 's'); printf("%d checks, %d failed\n", g_n, g_fail); return g_fail != 0; }  // (out\fogdraw_test x p: this part alone; x s: + its pictures)
    TestFloorPicture(p22, p32);
    TestTypes(p22, p32);  // v3.89 FB
    TestWalls(p22, p32);  // v3.90 FOG
    TestDarkFog(p22, p32);  // v3.91 GLOW
    (void)argv, TestStairs(p22, p32, argc == 2);  // v3.91 STAIRS
    TestWorld(p22, p32);  // v3.91.2 MISTW
    TestLowEye(p22, p32, 0);  // v3.91 MIST
    TestShade(p22, p32);  // v3.91.1 SMG
    TestDoor();
#ifdef FOG_WAVE_MID
    for (wave = 0; wave < 2; ++wave)
#endif
    for (box = 0; box < 2; ++box) for (den = 0; den < FOGW_N; ++den) for (gl = 0; gl < 3; ++gl) for (cx = 0; cx < 2; ++cx) for (lit = 0; lit < 2; ++lit) {
        const FogWeightT wt = FogWeightPick(den);
        const float top = box ? 0.6f : 1.0f;  // (box 1: also a vision's k)
        float V[16], P[16], feet[3], dMean = 0.0f, dMax = 0.0f;
        static FogCurveT c;
        static FogPlanT p;
        static FogGroundT g;
        static FogCplxFrameT cf;
        static FogLitT lt;
        FogLookT lk;
        FogGroundT *gp;
        int quads = 0, litQuads = 0, cnt = 0, sky = 0, rising = 1;
        FogLookCustom(&wt, cx, 0xFFFFFF, gl, lit ? 2 : 0, 0, &lk);
        g.vx = 0, g.vw = W, g.vy = box ? 20.0f : 0.0f, g.vh = box ? H - 40.0f : H;
        Cam(668.0f, 0.466f, (float)W / g.vh, 0.257f, 437.0f, V, P, feet);
        FogCurveMakeW(&wt, 668.0f, 1, sinf(0.257f), top, &c), FogCurvePlan(&c, 0, &p);
        if (gl) {
            const Viewport8 vp = { 0, box ? 20 : 0, W, box ? H - 40 : H, 0, 1 };
            CHECK(FogGroundSetup(gl, V, P, feet, 668.0f, 0, 0, &g) == 1, "ground");
            g.vx = (float)vp.x, g.vy = (float)vp.y, g.vw = (float)vp.w, g.vh = (float)vp.h;
        }
        gp = gl ? &g : NULL;
        if (wave) gp = Wave(&g, gl, V, P, feet, &c, den, box ? 20.0f : 0.0f, box ? H - 40.0f : (float)H);
        memset(&cf, 0, sizeof cf), cf.yh = 0.4f, cf.gs = 1;
        for (i = 0; i < p.n; ++i) for (k = 0; k < 4; ++k) cf.off[i][k >> 1][k & 1] = FogWrap01(0.37f * i + 0.21f * k);
        for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {  // the floor, a wall 900 behind her with a lamp, the sky above it
            const float xf = (x + 0.5f - 0) / W, yf = (y + 0.5f - (box ? 20 : 0)) / (box ? H - 40 : H);
            const float yr = (1 - 2 * yf) * -0.466f, m = yr * cosf(0.257f) + sinf(0.257f);
            float w = m > 1e-4f ? 437.0f / m : 1e9f;
            const float far_ = den == 0 ? 9000.0f : 4200.0f;
            (void)xf;
            if (w > far_) w = far_;
            if (y < 12) w = 0.0f;
            sw[y][x] = w, g_z[y][x] = w > 0.0f ? p22 + p32 / w : 0.0f;
            for (k = 0; k < 3; ++k) g_fb[y][x][k] = w == far_ && den ? 255 * (x > 100 && x < 140) : 0;
        }
        g_draws = g_badCover = g_nan = 0;
        if (lit) FogLitBuild(&lt, 0x404040, 2, FOGX_NONE), lk.nearRgb = lk.farRgb = 0x404040;
        CHECK(FogDraw(&g_dev, &p, &c, &lk, lit ? &lt : NULL, NULL, FOG_HOLE_ALL, 668.0f, cx ? &cf : NULL, gp, 0, &quads, &litQuads), "drawn");
        CHECK(quads == p.n && g_draws == p.n && quads <= 36, "one draw a layer, at most 36 (%d of %d)", g_draws, p.n);
        CHECK(!g_badCover && !g_nan, "each layer covers each pixel once, inside the depth range (%d, %d; den %d gl %d cx %d lit %d box %d)", g_badCover, g_nan, den, gl, cx, lit, box);
        CHECK(g_firstA == p.b8[p.shut] && (box || g_firstA == 255), "the closing slice first (%d)", g_firstA);
        for (i = 1; i < g_draws && !gp; ++i) rising &= g_lastZ[i] >= g_lastZ[i - 1];
        CHECK(rising, "far to near");
        CHECK(litQuads == (lit ? p.n : 0), "Scatter's colours on every layer (%d)", litQuads);
        for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
            const float yf = (y + 0.5f - (box ? 20 : 0)) / (box ? H - 40 : H);
            float a, d;
            if (sw[y][x] == 0.0f) {  // the sky: as beyond the closing slice
                if (!lit) sky += abs(g_fb[y][x][0] - (int)(255 * top + 0.5f)) > (!box ? 0 : cx ? 14 : 4);
                continue;
            }
            if (!lit && den && !box && sw[y][x] >= 4200.0f) CHECK(g_fb[y][x][0] == 255 && g_fb[y][x][1] == 255, "a lamp / a dark wall beyond the closing slice: only fog (%d)", g_fb[y][x][0]);
            if (lit || (den && sw[y][x] >= 4200.0f)) continue;
            a = FogCurveAt(&c, sw[y][x]);
            if (gp) {
                FogRayT r;
                FogRayMake(&g, (x + 0.5f) / W, yf, &r);
                if (wave) FogRayWave(&g, (x + 0.5f) / W, yf, &r);
                a = FogRayAt(&c, &g, &r, sw[y][x]);
            }
            d = g_fb[y][x][0] / 255.0f - a, dMean += d, ++cnt;
            if (fabsf(d) > dMax) dMax = fabsf(d);
        }
        dMean /= (float)cnt;
        CHECK(!sky, "the sky has the whole fog (%d pixels not)", sky);
        CHECK(lit || (fabsf(dMean) < 0.02f && dMax < (cx ? 0.16f : 0.10f)), "the picture is the fog's own numbers: mean off by %.4f, most %.3f (den %d gl %d cx %d box %d)", dMean, dMax, den, gl, cx, box);
        if (!lit && !cx && dMax > worst) worst = dMax;
        if (lit && !box) {  // beyond everything: the lit colour itself, the same with Ground Fog as without
            const float gx = 160.5f / W * 16, gy = 30.5f / H * 11;
            const unsigned u = lt.rgb[(int)(gy + 0.5f)][(int)(gx + 0.5f)];
            if (den) CHECK(abs(g_fb[30][160][0] - (int)(u & 255)) < 12, "the lamps' colour on the fog (%d, the grid point %u)", g_fb[30][160][0], u & 255);
        }
        if (!lit && !gp && den && !cx) {  // the holes: a far wall at 1500: the no-depth pixels fog as it does
            for (y = 0; y < 12; ++y) for (x = 0; x < W; ++x) g_fb[y][x][0] = 0;
            FogDraw(&g_dev, &p, &c, &lk, NULL, NULL, 1500.0f, 668.0f, NULL, NULL, 0, &quads, &litQuads);
            CHECK(fabsf(g_fb[4][50][0] / 255.0f - FogCurveAt(&c, 1500.0f)) < 0.03f, "a hole fogs like the far wall (%.3f, %.3f)", g_fb[4][50][0] / 255.0f, FogCurveAt(&c, 1500.0f));
        }
    }
    printf("the drawn picture against the fog's numbers: worst %.3f\n", worst);
    printf("fogdraw_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
