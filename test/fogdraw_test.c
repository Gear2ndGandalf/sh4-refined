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
        al = (CH(v0, 24) * s + CH(v1, 24) * u + CH(v2, 24) * v) / 255.0;
        sh = 1.0;
        if (tex4 && g_tex[0] && g_op[0] == 4) {  // v3.89 FB: with perspective (rhw); a type's brightness beside its alpha
            const double w = 1.0 / (a[3] * s + b[3] * u + c[3] * v);
            for (k = 0; k < 2; ++k) {
                const float tu = (float)((a[5 + 2 * k] * a[3] * s + b[5 + 2 * k] * b[3] * u + c[5 + 2 * k] * c[3] * v) * w), tv = (float)((a[6 + 2 * k] * a[3] * s + b[6 + 2 * k] * b[3] * u + c[6 + 2 * k] * c[3] * v) * w);
                al *= Smp((const unsigned char *)g_tex[k], tu, tv);
                if (g_cop[k] == 4) sh *= Smp(g_noiseTC, tu, tv);
            }
        }
        for (k = 0; k < 3; ++k) g_fb[y][x][k] = (int)(g_fb[y][x][k] * (1 - al) + (CH(v0, 8 * k) * s + CH(v1, 8 * k) * u + CH(v2, 8 * k) * v) * sh * al + 0.5);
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
static void FogWispDraw(void *d, float w, float h, float pw) { (void)d, (void)w, (void)h, (void)pw; }
typedef HRESULT(STDMETHODCALLTYPE *TRs_t)(void *, DWORD, DWORD);
static void DofRs(void *dev, DWORD s, DWORD v) { ((TRs_t)VT(dev, 50))(dev, s, v); }
static void DofFlatStates(void *d);
#include "out/fogdraw_slice.h"
static void DofFlatStates(void *d) { (void)d, g_vs = 0x144, g_tex[0] = g_tex[1] = NULL, g_op[0] = 2, g_op[1] = 1, g_cop[0] = 2, g_cop[1] = 1, g_rs[52] = 0; }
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
int main(void)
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
    TestFloorPicture(p22, p32);
    TestTypes(p22, p32);  // v3.89 FB
    TestWalls(p22, p32);  // v3.90 FOG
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
