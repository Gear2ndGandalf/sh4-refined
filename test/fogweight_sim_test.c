// fogweight_sim_test.c: v3.89 FA, the fog's weight (src\fog_sim.h): how much is hidden at which distance, that no far lamp shines
// through, the floor under Ground Fog, the player, the old rows' translation, the visions, the cost. Groups 1 .. 3 (the rows' own
// functions only) also compile against v3.88's headers and fail there: build with /DBASE and /I to that tree's src.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>
#ifdef BASE
#include <fog_sim.h>
#include <foglit_sim.h>
#define M_ 188.0f
#else
#include "../src/fog_sim.h"
#include "../src/foglit_sim.h"
#include "../src/fogsprite_sim.h"
#define M_ FOG_METRE
#endif
static int g_n, g_fail;
#define CHECK(c, ...) do { static int s_said; ++g_n; if (!(c)) { ++g_fail; if (s_said++ < 3) { \
    printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)
static float Absf(float x) { return x < 0.0f ? -x : x; }
static unsigned char g_nz[FOG_NOISE_N * FOG_NOISE_N];
static float g_wk[FOG_NOISE_N * FOG_NOISE_N];
static float Nz(float u, float v) { return g_nz[((int)(v * FOG_NOISE_N) & 255) * FOG_NOISE_N + ((int)(u * FOG_NOISE_N) & 255)] / 255.0f; }
// a pixel (0 .. 255 levels) of colour px at view depth w under the fog's slices, fog colour fg: the draw's order, 8 bits a blend.
// noise: 0 none, 1 the texture at (u, v), 2 the thinnest place it can have in every layer
static int Pixel(const FogPlanT *p, int px, int fg, float w, int noise, float u, float v)
{
    int j, d = px;
    for (j = 0; j < p->n; ++j) {
        float a, m = 1.0f;
#ifdef BASE
        const int i = j;
        a = p->b8[i] / 255.0f;
#else
        const int i = p->n - 1 - j, nz = noise && i != p->shut, fgi = (int)(FogSrcRgb((unsigned)fg, i, nz ? p->n8[i] : p->b8[i]) & 255u);  // (FA2: the layer's rounding offset)
        a = (nz ? p->n8[i] : p->b8[i]) / 255.0f;
        if (!nz) m = 1.0f; else
#endif
        if (noise == 2) m = FOG_CPLX_NLO * FOG_CPLX_NLO;
        else if (noise) m = Nz(u * FogCplxRep(i, p->n, 0) + 0.37f * i, v * FogCplxRep(i, p->n, 0)) * Nz(u * FogCplxRep(i, p->n, 1) + 0.11f * i, v * FogCplxRep(i, p->n, 1));
#ifdef BASE
        if (w > p->w[i]) d = (int)((float)d * (1.0f - a * m) + (float)fg * a * m + 0.5f);
#else
        if (w > p->w[i]) d = (int)((float)d * (1.0f - a * m) + (float)fgi * a * m + 0.5f);
#endif
    }
    return d;
}
// the user's picture settings: Bleach (kPpGrade), Vivid 65 %, contrast 144 / 128 (brightness: + 1 level), as one curve of a grey level
static float Look(float g)
{
    float v = g / 255.0f;
    v = v * 1.22f - 0.05f, v = v < 0 ? 0 : v > 1 ? 1 : v;
    v = (v - 0.5f) * (1.0f + 0.15f * 0.65f) + 0.5f, v = v < 0 ? 0 : v > 1 ? 1 : v;
    v = (v - 0.5f) * 144.0f / 128.0f + 0.5f + 1.0f / 255.0f;
    return 255.0f * (v < 0 ? 0 : v > 1 ? 1 : v);
}
// 1. The user's own rows (Fog Thick, Density Closest, Complex, colour Black 0x0A) in their room: lamps at view depth 2100 .. 6499, her
// at 668. A white lamp may not show against the dark wall beside it, whatever the filter, and its glow through the light grid is gone
static void TestLamps(void)
{
    static const float kW[6] = { 2100.0f, 2900.0f, 3650.0f, 4950.0f, 5800.0f, 6499.0f };
    int i, q, st;
    float worst = 0.0f, glow = 0.0f;
    for (st = 0; st < 2; ++st) {
        FogCurveT c;
        FogPlanT p;
        CHECK(FogCurveMake(st, FOG_THICK, FOGD_CLOSEST, 668.0f, 0.254f, 1.0f, &c) && FogCurvePlan(&c, 0, &p), "a fog");
        for (i = 0; i < 6; ++i) {
            for (q = 0; q < 60; ++q) {
                const int noise = st ? (q ? 1 : 2) : 0;
                const float u = 0.017f * q, v = 0.61f - 0.009f * q;
                const float d = Look((float)Pixel(&p, 255, 10, kW[i], noise, u, v)) - Look((float)Pixel(&p, 0, 10, kW[i], noise, u, v));
                if (d > worst) worst = d;
            }
            CHECK(worst <= 1.0f, "a white lamp at view depth %.0f shows by %.1f levels through Thick + Closest (style %d)", kW[i], worst, st);
            glow = FogLampK(FogLampT(&c, NULL, FogLampW(kW[i], kW[i] * 1.2f)));
            CHECK(glow == 0.0f, "the glow of a lamp at view depth %.0f: x %.4f is left (style %d)", kW[i], glow, st);
        }
    }
    printf("lamps, the user's rows and filter: the worst one shows by %.1f levels of 255\n", worst);
}
// 2. The noise may not thin the fog: the mean of what Complex hides on a wall = what the rows' curve says
static void TestNoiseMean(void)
{
    static const float kW[5] = { 900.0f, 1100.0f, 1400.0f, 2000.0f, 3500.0f };
    double s = 0.0;
    int i, x, y;
    FogCurveT c;
    FogPlanT p;
    for (y = 0; y < 256; ++y) for (x = 0; x < 256; ++x) s += Nz(x / 256.0f, y / 256.0f) * Nz(x / 256.0f * 2.3f + 0.31f, y / 256.0f * 2.3f + 0.7f);
    s /= 65536.0;
#ifndef BASE
    CHECK(Absf((float)s - FOG_NOISE_MEAN) < 0.01f, "FOG_NOISE_MEAN %.3f, measured %.3f", FOG_NOISE_MEAN, s);
#endif
    FogCurveMake(1, FOG_THICK, FOGD_CLOSEST, 668.0f, 0.254f, 1.0f, &c), FogCurvePlan(&c, 0, &p);
    for (i = 0; i < 5; ++i) {
        double d = 0.0;
        for (y = 0; y < 64; ++y) for (x = 0; x < 64; ++x) d += Pixel(&p, 0, 255, kW[i], 1, x / 41.0f, y / 47.0f);
        d /= 4096.0 * 255.0;
        CHECK(Absf((float)d - FogCurveAt(&c, kW[i])) < 0.02f, "Complex hides %.3f of a wall at view depth %.0f, the curve says %.3f", d, kW[i], FogCurveAt(&c, kW[i]));
    }
}
// a camera eyeH above her floor, pitched down, her feet at view depth pw and fx to the side
static void Cam(float pw, float tanY, float asp, float pitch, float eyeH, float fx, float V[16], float P[16], float feet[3])
{
    const float s = sinf(pitch), c = cosf(pitch);
    memset(V, 0, 16 * sizeof(float)), memset(P, 0, 16 * sizeof(float));
    V[0] = 1, V[5] = c, V[6] = s, V[9] = -s, V[10] = c, V[15] = 1, V[13] = eyeH * c, V[14] = eyeH * s;
    P[0] = 1 / (tanY * asp), P[5] = -1 / tanY, P[11] = 1, P[14] = 1;
    feet[0] = fx, feet[1] = 0, feet[2] = (pw - eyeH * s) / c;
}
// usual, 32:9 (118 degrees wide), 4:3, over the shoulder, high above, low, far with a long lens, 120 degrees at 16:9
#define CAMS 8
static const float kCam[CAMS][6] = { { 668, .466f, 1.778f, .257f, 437, 0 }, { 668, .466f, 3.556f, .257f, 437, 0 }, { 668, .466f, 1.333f, .257f, 437, 60 },
    { 188, .466f, 3.556f, .12f, 330, 40 }, { 1297, .466f, 1.778f, .9f, 1100, 300 }, { 700, .466f, 1.778f, .05f, 170, 0 }, { 1800, .3f, 3.556f, .4f, 900, -500 },
    { 668, .974f, 1.778f, .257f, 437, 0 } };
#ifdef BASE
typedef int FogSheetT;
static float Stack(const FogPlanT *p, const FogSheetT *s, const FogGroundT *g, float xf, float yf, float w)
{
    float keep = 1.0f;
    int i;
    (void)s;
    for (i = 0; i < p->n; ++i)
        if (w > p->w[i]) keep *= 1.0f - (g ? FogGroundA(p->b8[i], FogGroundK(g->level, FogGroundHeight(g, p->w[i], xf, yf))) : p->b8[i]) / 255.0f;
    return 1.0f - keep;
}
#else
// what the drawn, bent slices hide at view depth w behind the screen point (their triangles, their 8-bit alphas)
static float Stack(const FogPlanT *p, const FogSheetT *s, const FogGroundT *g, float xf, float yf, float w)
{
    int i, r = 0, q = 0;
    float keep = 1.0f, u, v;
    if (g) {
        while (r < s->nr - 2 && yf >= s->yf[r + 1]) ++r;
        while (q < s->nc - 2 && xf >= s->xf[q + 1]) ++q;
        u = (xf - s->xf[q]) / (s->xf[q + 1] - s->xf[q]), v = (yf - s->yf[r]) / (s->yf[r + 1] - s->yf[r]);
    }
    for (i = 0; i < p->n; ++i) {
        float iw = 1.0f / p->w[i], k = 1.0f;
        if (g && r >= s->r0[i]) {
            const float (*G)[FOG_SH_C] = s->iw[i], (*K)[FOG_SH_C] = s->k[i];
            iw = u + v < 1.0f ? G[r][q] + (G[r][q + 1] - G[r][q]) * u + (G[r + 1][q] - G[r][q]) * v
                              : G[r + 1][q + 1] + (G[r + 1][q] - G[r + 1][q + 1]) * (1.0f - u) + (G[r][q + 1] - G[r + 1][q + 1]) * (1.0f - v);
            k = u + v < 1.0f ? K[r][q] + (K[r][q + 1] - K[r][q]) * u + (K[r + 1][q] - K[r][q]) * v
                             : K[r + 1][q + 1] + (K[r + 1][q] - K[r + 1][q + 1]) * (1.0f - u) + (K[r][q + 1] - K[r + 1][q + 1]) * (1.0f - v);
        }
        if (w * iw > 1.0f) keep *= 1.0f - p->b8[i] / 255.0f * k;
    }
    return 1.0f - keep;
}
#endif
// 3. Ground Fog: 95 % of the floor hidden from 2 m of her (High), 5 m (Low), in every fog the rows can ask for, from every camera; it
// only ever adds; her feet stay; no stripe or hard edge on the floor, a stair (level, 60 up), a ramp or a wall
static void TestFloor(void)
{
    static const int kRow[4][2] = { { FOG_THICK, FOGD_LOW }, { FOG_ULTRA, FOGD_MEDIUM }, { FOG_THICK, FOGD_HIGH }, { FOG_THICK, FOGD_CLOSEST } };
    int ci, gl, r4, x, y, wv = 0;
    float least[3] = { 1, 1, 1 }, step = 0.0f, feetMax = 0.0f, less = 0.0f, lessK[2][4] = { { 0 } }, stepK[2][4] = { { 0 } };
#ifndef BASE
    for (wv = 0; wv < 2; ++wv)  // (FA2: 1: with the wavering front and the soft ends, as play draws it)
#endif
    for (ci = 0; ci < CAMS; ++ci) for (gl = 1; gl < 3; ++gl) for (r4 = 0; r4 < 4; ++r4) {
        const float *K = kCam[ci];
        static FogSheetT sh;
        float V[16], P[16], feet[3];
        FogGroundT g;
        FogCurveT c;
        FogPlanT p;
        Cam(K[0], K[1], K[2], K[3], K[4], K[5], V, P, feet);
        CHECK(FogGroundSetup(gl, V, P, feet, K[0], 0, 0.0f, &g) == 1, "camera %d: usable", ci);
        FogCurveMake(0, kRow[r4][0], kRow[r4][1], K[0], sinf(K[3]), 1.0f, &c), FogCurvePlan(&c, 0, &p);
#ifndef BASE
        if (wv) {
            static const float ph[3] = { 0.4f, 2.0f, 5.0f };
            CHECK(FogWaveSetup(V, P, feet, &c, FogWeightOld(0, kRow[r4][0], kRow[r4][1]).level, ph, &g.wv), "a front");
        }
        FogSheetMake(&c, &g, &p, 0.0f, 0.0f, 1.0f, 1.0f, 0, &sh);
#endif
        for (x = 0; x < 48; ++x) {
            const float xf = (x + 0.5f) / 48.0f;
            float was[4] = { -1, -1, -1, -1 };
            for (y = 0; y < 720; ++y) {  // down the screen, a pixel at a time
                const float yf = (y + 0.5f) / 720.0f, xr = (2.0f * xf - 1.0f) / g.p0, yr = (1.0f - 2.0f * yf) / g.p5;
                const float h0 = K[4], m = (xr * g.d[0] + yr * g.d[1] + g.d[2]) * g.up;
                int k;
                for (k = 0; k < 4; ++k) {  // the floor, a stair 60 up, a ramp rising 0.3 from her on, a wall 700 behind her
                    float w = 0.0f, a, a0, dx, dy, dz, dist;
                    if (k < 2) w = m > 1e-4f ? (h0 - 60.0f * k) / m : 0.0f;
                    else if (k == 2) {  // height = 0.3 (world z - her z): h0 - m w = 0.3 (cz w - fz), cz = the ray's level way
                        const float cz = cosf(K[3]) - yr * -sinf(K[3]) * -1.0f;
                        w = m + 0.3f * cz > 1e-4f ? (h0 + 0.3f * feet[2]) / (m + 0.3f * cz) : 0.0f;
                    } else w = K[0] + 700.0f;
                    if (!(w > 60.0f) || w > 12000.0f) { was[k] = -1; continue; }
                    a = Stack(&p, &sh, &g, xf, yf, w), a0 = Stack(&p, &sh, NULL, xf, yf, w);
#ifndef BASE
                    if (wv) {  // (the fog's own numbers without Ground Fog on this ray)
                        FogRayT r;
                        FogRayMake(&g, xf, yf, &r), FogRayWave(&g, xf, yf, &r), a0 = FogCurveAt(&c, FogWaveIn(&g, &c, &r, w));
                    }
#endif
                    if (a0 - a > less) less = a0 - a;
                    if (a0 - a > lessK[wv][k]) lessK[wv][k] = a0 - a;
                    CHECK(a >= a0 - (wv ? 0.06f : 0.031f), "Ground Fog %d may only add: %.3f with it, %.3f without (camera %d, rows %d, at %.2f %.2f w %.0f)", gl, a, a0, ci, r4, xf, yf, w);
                    if (k < 2) {
                        dx = w * xr - feet[0], dy = w * yr - (feet[2] * V[9] + V[13]), dz = w - (feet[2] * V[10] + V[14]);
                        dist = sqrtf(dx * dx + dy * dy + dz * dz) / M_;
                        if (!k && dist >= (gl == 2 ? 2.1f : 5.2f)) {
                            if (a < least[gl]) least[gl] = a;
                            CHECK(a >= 0.92f, "Ground Fog %d: the floor %.1f m from her is hidden by %.3f (camera %d, rows %d)", gl, dist, a, ci, r4);
                        }
                        if (!k && dist < 0.15f && a - a0 > feetMax) feetMax = a - a0;
                    }
                    if (was[k] >= 0.0f && (ci < 3 || ci == 7)) {
                        const float d = Absf(a - was[k]);
                        if (d > step) step = d;
                        if (d > stepK[wv][k]) stepK[wv][k] = d;
                        CHECK(d <= 0.09f, "a hard edge of %.3f on %s (Ground Fog %d, camera %d, rows %d, at %.2f %.3f)", d, k == 0 ? "the floor" : k == 1 ? "a stair" : k == 2 ? "a ramp" : "a wall", gl, ci, r4, xf, yf);
                    }
                    was[k] = a;
                }
            }
        }
    }
    for (wv = 0; wv < 2; ++wv) printf("  front %d: takes at most (floor, stair, ramp, wall) %.3f %.3f %.3f %.3f; largest step %.3f %.3f %.3f %.3f\n", wv, lessK[wv][0], lessK[wv][1], lessK[wv][2], lessK[wv][3], stepK[wv][0], stepK[wv][1], stepK[wv][2], stepK[wv][3]);
    CHECK(feetMax <= 0.45f, "her feet: Ground Fog hides %.2f more of them", feetMax);
    printf("floor: at least %.3f hidden from 2.1 m (High), %.3f from 5.2 m (Low); her feet at most %.2f more; it takes at most %.3f away; the largest step between two lines of 720: %.3f\n",
           least[2], least[1], feetMax, less, step);
}
#ifndef BASE
// ... at High and Ultra, for every camera distance: beyond the closing slice the picture is the SAME 8-bit number with a white lamp, a
// black shadow or a plain wall behind the fog, so no filter, grading, brightness or contrast of a pixel can bring it back
static void TestLampsAny(void)
{
    int l, i, k, q, cx;
    for (l = FOGW_LOW; l < FOGW_N; ++l) {
        const FogWeightT wt = FogWeightPick(l);
        float last = 0.0f, shut = 0.0f;
        int at95 = 0;
        for (i = 0; i < 40; ++i) for (cx = 0; cx < 2; ++cx) {
            const float pw = 60.0f + 60.0f * i;
            FogCurveT c;
            FogPlanT p;
            FogCurveMakeW(&wt, pw, 1, 0.1f, 1.0f, &c), FogCurvePlan(&c, 0, &p);
            if ((c.wFar - pw) / M_ > shut) shut = (c.wFar - pw) / M_;
            for (k = 0; k < 360; ++k) {
                const float w = pw + 0.125f * M_ * (k + 1);
                for (q = 0; q < (cx ? 12 : 1); ++q) {
                    const int noise = cx ? (q ? 1 : 2) : 0, a = Pixel(&p, 255, 10, w, noise, 0.083f * q, 0.71f - 0.05f * q);
                    const int b = Pixel(&p, 0, 10, w, noise, 0.083f * q, 0.71f - 0.05f * q);
                    if (a != b && (w - pw) / M_ > last) last = (w - pw) / M_;
                    if (!cx && Absf((w - pw) / M_ - kFogW95[l]) < 0.07f && a - b > at95) at95 = a - b;
                    if (w > c.wFar) CHECK(a == b && a == 10, "%s: beyond the closing slice only the fog's colour (%d, %d; pw %.0f, %.1f m behind her)", kFogWName[l], a, b, pw, (w - pw) / M_);
                }
            }
        }
        printf("a white lamp, %-6s: %3d of 255 at %.1f m behind her, its last trace at %.1f m, the closing slice by %.1f m\n", kFogWName[l], at95, kFogW95[l], last, shut);
    }
}
// ... the drawn sheets are the fog's own product at every ray (FogRayAt), also while a cut-scene's rule still moves the curve out
static void TestSheet(void)
{
    int ci, l, cut, x, y, k, wv;
    for (wv = 0; wv < 3; ++wv) for (ci = 0; ci < CAMS; ++ci) for (l = 0; l < FOGW_N; ++l) for (cut = 0; cut < 2; ++cut) {  // wv 1: the front wavers; 2: Ground Fog Off
        const float *K = kCam[ci];
        const FogWeightT wt = FogWeightPick(l);
        static FogSheetT sh;
        float V[16], P[16], feet[3], mean = 0.0f;
        int n = 0, off = 0;
        FogGroundT g;
        FogCurveT c;
        FogPlanT p;
        Cam(K[0], K[1], K[2], K[3], K[4], K[5], V, P, feet);
        FogGroundSetup(1 + (l & 1), V, P, feet, K[0], 0, 0.0f, &g);
        FogCurveMakeW(&wt, K[0], 1, sinf(K[3]), 1.0f, &c), FogCurvePlan(&c, 0, &p);
        if (cut) FogCurveCutShift(&c, &p, 600.0f, 0.7f);
        if (wv) {
            static const float ph[3] = { 1.0f, 3.0f, 0.2f };
            CHECK(FogWaveSetup(V, P, feet, &c, l, ph, &g.wv), "a front");
            if (wv == 2) g.fl = kFogFloor[FOG_GR_OFF];
        }
        FogSheetMake(&c, &g, &p, 0.0f, 0.0f, 1.0f, 1.0f, 0, &sh);
        for (y = 0; y < 90; ++y) for (x = 0; x < 64; ++x) for (k = 0; k < 24; ++k) {
            const float xf = (x + 0.5f) / 64.0f, yf = (y + 0.5f) / 90.0f, w = 80.0f * powf(1.22f, (float)k);
            FogRayT r;
            float d;
            FogRayMake(&g, xf, yf, &r), FogRayWave(&g, xf, yf, &r);
            if (r.h0 - r.m * w < -40.0f) continue;  // (under the floor)
            d = Stack(&p, &sh, &g, xf, yf, w) - FogRayAt(&c, &g, &r, w), mean += d, ++n, off += Absf(d) > 0.06f;
        }
        CHECK(Absf(mean / n) < (wv ? 0.016f : 0.01f) && off < n / 100, "the sheets are the fog's numbers: mean off by %.4f, %d of %d points by more than 0.06 (camera %d, %s, cut %d, front %d)", mean / n, off, n, ci, kFogWName[l], cut, wv);
    }
}
// ... v3.89 FA2: the front wavers by the user's third of a metre at Ultra and less at the others; the mean of it is nothing; the 95 %
// distance stays at every point; it never comes onto her or, in first person, onto her hands; the same at every frame rate
static void TestWave(void)
{
    static const int kFps[5] = { 30, 48, 60, 120, 180 };
    static const float one[2] = { 1.0f, 1.0f };
    float was = 0.0f, base[3] = { 0, 0, 0 };
    int l, i, k, q, sp;
    for (q = 0; q < 5; ++q) {  // ten seconds
        float ph[3] = { 0, 0, 0 }, pz[3];
        for (i = 0; i < 10 * kFps[q]; ++i) FogWaveStep(ph, one, FOGX_NONE, 1.0f / kFps[q]);
        if (!q) memcpy(base, ph, sizeof ph);
        for (i = 0; i < 3; ++i) CHECK(Absf(sinf(ph[i]) - sinf(base[i])) < 0.002f && Absf(cosf(ph[i]) - cosf(base[i])) < 0.002f, "%d fps: the same drift (%.4f, %.4f)", kFps[q], ph[i], base[i]);
        memcpy(pz, ph, sizeof ph), FogWaveStep(ph, one, FOGX_NONE, 0.0f);
        for (i = 0; i < 3; ++i) CHECK(Absf(sinf(ph[i]) - sinf(pz[i])) < 1e-4f, "no time: no drift");
    }
    for (l = 0; l < FOGW_N; ++l) for (sp = 0; sp < 3; ++sp) {  // third person, her eyes, nobody there
        const FogWeightT wt = FogWeightPick(l);
        const float pw = sp == 1 ? 1.0f : 668.0f, amp = kFogWWave[l] * M_;
        double sum = 0.0;
        float most = 0.0f, lo = 1e9f, hi = 0.0f;
        int n = 0;
        FogCurveT c;
        FogCurveMakeW(&wt, pw, sp != 2, 0.257f, 1.0f, &c);
        for (i = 0; i < 400; ++i) {
            float V[16], P[16], feet[3], ph[3];
            FogGroundT g;
            Cam(668.0f, 0.466f, 1.778f, 0.257f, 437.0f, 0.0f, V, P, feet);
            for (k = 0; k < 3; ++k) ph[k] = 6.2831853f * FogWrap01(0.7549f * i * (k + 1) + 0.13f * k);
            FogGroundSetup(FOG_GR_LOW, V, P, feet, 668.0f, 0, 0, &g), g.fl = kFogFloor[FOG_GR_OFF];
            CHECK(FogWaveSetup(V, P, feet, &c, l, ph, &g.wv), "a front");
            for (k = 0; k < 9; ++k) {
                const float xf = 0.02f + 0.12f * k, side = k == 4 ? 0.0f : 1.0f;
                float u, prev = -1.0f;
                FogRayT r;
                FogRayMake(&g, xf, 0.6f, &r), FogRayWave(&g, xf, 0.6f, &r);
                if (sp != 1 && (k < 2 || k > 6)) sum += r.s0 + c.b - pw, ++n;  // (beside her the ramp begins at her depth)
                if (sp != 1 && (k < 2 || k > 6) && Absf(r.s0 + c.b - pw) > most) most = Absf(r.s0 + c.b - pw);
                for (u = 5.0f; u < c.wFar + 300.0f; u *= 1.07f) {
                    const float w = FogWaveOut(&g, &c, &r, u), back = FogWaveIn(&g, &c, &r, w);
                    if (u > pw - c.F && u < c.b) continue;  // (flat across her: no layer lies there)
                    CHECK(w > prev, "the layers stay in order (%s, %.1f after %.1f)", kFogWName[l], w, prev);
                    CHECK(Absf(FogCurveAt(&c, back) - FogCurveAt(&c, u)) < 2e-3f, "there and back: %.1f, %.1f (%s)", u, back, kFogWName[l]);
                    prev = w;
                }
                CHECK(FogRayAt(&c, &g, &r, pw + kFogW95[l] * M_) >= 0.9499f && FogRayAt(&c, &g, &r, c.wFar) == c.top, "%s: 95 %% at the user's distance on every ray (%.4f)", kFogWName[l], FogRayAt(&c, &g, &r, pw + kFogW95[l] * M_));
                if (sp == 1) CHECK(FogRayAt(&c, &g, &r, 120.0f) == 0.0f, "her hands stay clear (%.3f)", FogRayAt(&c, &g, &r, 120.0f));
                if (sp == 0 && k == 4) CHECK(FogRayAt(&c, &g, &r, pw + FOG_CRV_B0 - 0.5f) <= c.veil + 1e-4f, "her back: no more than her veil (%.3f, %.3f)", FogRayAt(&c, &g, &r, pw + FOG_CRV_B0 - 0.5f), c.veil);
                if (sp == 0 && (k < 3 || k > 5)) {  // where half is hidden
                    for (u = pw - 300.0f; u < c.wFar && FogRayAt(&c, &g, &r, u) < 0.5f; u += 2.0f) ;
                    if (u < lo) lo = u;
                    if (u > hi) hi = u;
                }
            }
        }
        if (n) CHECK(Absf((float)(sum / n)) < 0.04f * M_, "%s: the mean of the waver is nothing (%.3f m)", kFogWName[l], sum / n / M_);
        if (sp != 1) CHECK(most <= amp + 0.01f && most > 0.9f * amp, "%s: up to %.2f m (%.2f)", kFogWName[l], kFogWWave[l], most / M_);
        if (!sp) {
            CHECK(kFogWWave[l] > was, "less at the lighter fogs");
            was = kFogWWave[l];
            printf("the front, %-6s: moves up to %.2f m; half is hidden from %.2f to %.2f m behind her\n", kFogWName[l], most / M_, (lo - pw) / M_, (hi - pw) / M_);
            CHECK(l != FOGW_ULTRA || hi - lo > 0.45f * M_, "Ultra: no straight line (%.2f m)", (hi - lo) / M_);
        }
    }
    for (i = 0; i < 256; ++i) for (k = 0; k < 36; ++k) for (q = 5; q < 40; q += 3) {  // the rounding offsets never move a finished pixel
        const int s = (int)(FogSrcRgb((unsigned)i, k, (unsigned char)q) & 255u);
        CHECK((int)((float)i * (1.0f - q / 255.0f) + (float)s * q / 255.0f + 0.5f) == i, "the fog's own colour %d stays (offset %d, alpha %d)", i, s - i, q);
    }
}
// 4. The four distances, the same at every aspect and view angle (the curve is by view depth), every frame rate, at the drawn 8 bits
static void TestDistance(void)
{
    int l, i, q;
    static const float kPw[6] = { 1.0f, 188.0f, 450.0f, 668.0f, 1200.0f, 2000.0f }, kSp[4] = { 0.0f, 0.254f, 0.6f, 0.95f };
    printf("hidden behind her, metres:   0.5    1  1.5    2    3  4.5    7   10   15   25   40\n");
    for (l = 0; l < FOGW_N; ++l) {
        static const float kD[11] = { 0.5f, 1, 1.5f, 2, 3, 4.5f, 7, 10, 15, 25, 40 };
        const FogWeightT wt = FogWeightPick(l);
        FogCurveT c;
        FogPlanT p;
        printf("%-6s                  ", kFogWName[l]);
        FogCurveMakeW(&wt, 668.0f, 1, 0.254f, 1.0f, &c);
        for (i = 0; i < 11; ++i) printf("%5.0f", 100.0f * FogCurveAt(&c, 668.0f + kD[i] * M_));
        printf(" %%\n");
        for (i = 0; i < 6; ++i) for (q = 0; q < 4; ++q) {
            const float w95 = kPw[i] + kFogW95[l] * M_;
            float w, prev = 0.0f;
            int h;
            CHECK(FogCurveMakeW(&wt, kPw[i], 1, kSp[q], 1.0f, &c), "a curve");
            CHECK(Absf(FogCurveAt(&c, w95) - 0.95f) < 0.002f, "%s: %.3f hidden at %.1f m (pw %.0f, pitch %.2f)", kFogWName[l], FogCurveAt(&c, w95), kFogW95[l], kPw[i], kSp[q]);
            CHECK(FogCurveAt(&c, c.wFar) == 1.0f && c.wFar < kPw[i] + 1.75f * kFogW95[l] * M_, "%s: nothing left from %.0f on (pw %.0f)", kFogWName[l], c.wFar, kPw[i]);
            for (w = 1.0f; w < 1.2f * c.wFar; w += c.wFar / 700.0f) {
                CHECK(FogCurveAt(&c, w) >= prev - 1e-6f, "never less farther away");
                CHECK(FogCurveAt(&c, FogCurveInv(&c, FogCurveAt(&c, w))) <= FogCurveAt(&c, w) + 1e-3f, "the inverse");
                prev = FogCurveAt(&c, w);
            }
            for (h = 0; h < 2; ++h) {
                CHECK(FogCurvePlan(&c, h, &p) && p.n <= FOG_SLICES_MAX && p.shut == p.n - 1 && p.b8[p.shut] == 255 && p.n8[p.shut] == 255, "the closing slice's own slot, opaque (%d of %d)", p.shut, p.n);
                CHECK(FogAlphaAt(&p, c.wFar + 1.0f) == 1.0f && FogCplxAlphaAt(&p, c.wFar + 1.0f, 0.5f) == 1.0f, "drawn: nothing left beyond it, in the thinnest noise too");
                CHECK(Absf(FogAlphaAt(&p, w95) - 0.95f) < (h ? 0.045f : 0.03f) && Absf(FogCplxAlphaAt(&p, w95, FOG_NOISE_MEAN) - 0.95f) < (h ? 0.045f : 0.03f), "drawn at the 95 %% distance: %.3f / noise %.3f",
                      FogAlphaAt(&p, w95), FogCplxAlphaAt(&p, w95, FOG_NOISE_MEAN));
                CHECK(FogStepMax(&p) <= (h ? 0.0451f : 0.0301f), "drawn steps %.4f (half %d, %s, pw %.0f)", FogStepMax(&p), h, kFogWName[l], kPw[i]);
            }
        }
    }
    {   // the frame rate: the stand-in depth and the drift of the noise after the same second
        static const int kFps[4] = { 30, 60, 144, 180 };
        for (q = 0; q < 4; ++q) {
            float a = 1200.0f, ph = 0.0f;
            for (i = 0; i < kFps[q]; ++i) a = FogWhereStep(a, FOGP_NONE, 0.0f, 1.0f / kFps[q]), ph = FogCplxWindStep(ph, 10, 36, 0, 0, FOGX_NONE, 1.0f / kFps[q]);
            CHECK(Absf(a - 1140.0f) < 0.1f && Absf(ph - FogCplxWindStep(0, 10, 36, 0, 0, FOGX_NONE, 0.1f) * 10.0f) < 1e-3f, "%d fps: the same second (%.1f, %.4f)", kFps[q], a, ph);
        }
    }
}
// 5. The player: what is left of her
static void TestPlayer(void)
{
    static const float kMin[FOGW_N] = { 0.93f, 0.88f, 0.80f, 0.74f };
    int l, i;
    float w;
    for (l = 0; l < FOGW_N; ++l) {
        const FogWeightT wt = FogWeightPick(l);
        FogCurveT c;
        for (i = 0; i < 40; ++i) {  // every camera distance: at the wall, over the shoulder, usual, a far fixed camera
            const float pw = 20.0f + 90.0f * i, sp = 0.02f * i;
            FogPlanT p;
            FogCurveMakeW(&wt, pw, 1, sp, 1.0f, &c), FogCurvePlan(&c, 0, &p);
            for (w = pw - c.F > 1.0f ? pw - c.F : 1.0f; w <= pw + c.B; w += 7.0f)
                CHECK(1.0f - FogAlphaAt(&p, w) >= (pw > 900.0f ? 0.72f : kMin[l]) - 0.03f, "%s: %.2f of her is left at %.0f (her depth %.0f)", kFogWName[l], 1.0f - FogAlphaAt(&p, w), w, pw);
            if (pw < 250.0f) CHECK(c.veil < 0.07f, "a camera at her shoulder: almost no veil on her (%.3f)", c.veil);
        }
        // first person: her hands clear, 95 % at the same distance from the eyes; looking down at her own feet: they are clear too
        FogCurveMakeW(&wt, FogWhereStep(700.0f, FogFromWho(1, -20.0f, 0, 12.0f, 300.0f), -20.0f, 0.016f), 1, 0.0f, 1.0f, &c);
        CHECK(FogCurveAt(&c, 120.0f) == 0.0f && Absf(FogCurveAt(&c, 1.0f + kFogW95[l] * M_) - 0.95f) < 0.002f, "first person, %s: %.3f at 120, %.3f at %.1f m", kFogWName[l], FogCurveAt(&c, 120.0f),
              FogCurveAt(&c, kFogW95[l] * M_), kFogW95[l]);
        FogCurveMakeW(&wt, FogWhereStep(700.0f, FogFromWho(1, 280.0f, 1, 12.0f, 300.0f), 280.0f, 0.016f), 1, 0.93f, 1.0f, &c);
        CHECK(FogCurveAt(&c, 280.0f) < 0.02f, "first person looking down: her feet clear (%.3f)", FogCurveAt(&c, 280.0f));
    }
    CHECK(FogFromWho(1, 668.0f, 1, 500.0f, 437.0f) == FOGP_HER && FogFromWho(1, 668.0f, 0, 500.0f, 437.0f) == FOGP_NONE && FogFromWho(0, 0.0f, 1, 900.0f, 100.0f) == FOGP_NONE &&
          FogFromWho(0, 0.0f, 0, 20.0f, 300.0f) == FOGP_SELF && FogFromWho(1, 90.0f, 1, 20.0f, 1500.0f) == FOGP_HER, "whom the fog counts from");
    CHECK(FogWhereStep(0.0f, FOGP_NONE, 0.0f, 0.1f) == FOG_PW_FALLBACK && FogWhereStep(900.0f, FOGP_HER, 700.0f, 0.0f) == 700.0f && FogWhereStep(652.0f, FOGP_NONE, 0.0f, 0.1f) == 650.0f, "where it counts from");
    {
        float V[16], P[16], feet[3], d, h;
        Cam(668.0f, 0.466f, 1.778f, 0.257f, 437.0f, 30.0f, V, P, feet);
        CHECK(FogEyeFrom(V, feet, &d, &h) && Absf(h - 437.0f) < 0.1f && Absf(d - sqrtf(feet[2] * feet[2] + 900.0f)) < 0.1f, "the eye from the view matrix: %.1f away, %.1f up", d, h);
        memset(V, 0, sizeof V);
        CHECK(!FogEyeFrom(V, feet, &d, &h) && d < 0.0f, "no matrix: no eye");
    }
}
// 6. v3.87's 50 pairs of rows -> the new weight: by the nearest curve of the four over 0 .. 25 m behind her, their own ceiling kept
static float Old387(int cplx, int lv, int den, float d)  // v3.87's curve d units behind her (her at 668, pitch 0.257), its constants as shipped
{
    static const float kMax[6] = { 0, .25f, .5f, .75f, .9f, .96f }, kL[5] = { 2000, 1400, 950, 600, 380 }, kV[5] = { .1f, .15f, .2f, .25f, .3f };
    float t = kMax[lv], v, L, m, a;
    if (cplx) t = t * 1.3f < (lv < 5 ? kMax[lv + 1] : .98f) ? t * 1.3f : lv < 5 ? kMax[lv + 1] : .98f;
    v = t * kV[den] < .25f ? t * kV[den] : .25f, L = kL[den] * (lv == 4 ? .74f : lv == 5 ? .6f : 1.0f), m = (t - v) / .00285f;
    if (L < m) L = m;
    d -= 82.0f;
    a = d <= 0 ? v : v + (t - v) * (1 - expf(-d / L));
    return cplx ? 1.0f - powf(1.0f - a, 0.766f) : a;  // (its noise thinned every layer)
}
static void TestOldRows(void)
{
    int cx, lv, d, l, i, near_ = 0;
    for (cx = 0; cx < 2; ++cx) for (lv = FOG_LOW; lv < FOG_N; ++lv) for (d = 0; d < FOGD_N; ++d) {
        const FogWeightT w = FogWeightOld(cx, lv, d);
        float e[FOGW_N], best = 1e9f;
        CHECK(w.level >= 0 && w.level < FOGW_ULTRA && w.thin == 1.0f, "a weight; Ultra is only ever chosen by the player");
        CHECK(w.ceil == (lv == FOG_LOW ? 0.25f : lv == FOG_MEDIUM ? 0.5f : lv == FOG_HIGH ? 0.75f : 1.0f), "%s keeps its ceiling (%.2f)", kFogName[lv], w.ceil);
        if (d) CHECK(FogWeightOld(cx, lv, d - 1).level <= w.level, "a denser row is never thinner");
        for (l = 0; l < FOGW_N; ++l) {
            FogWeightT t = w;
            FogCurveT c;
            t.level = l, e[l] = 0.0f;
            FogCurveMakeW(&t, 668.0f, 1, 0.254f, 1.0f, &c);
            for (i = 0; i < 100; ++i) { const float x = FogCurveAt(&c, 668.0f + 47.0f * i) - Old387(cx, lv, d, 47.0f * i); e[l] += x * x / 100.0f; }
            if (sqrtf(e[l]) < best) best = sqrtf(e[l]);
        }
        near_ += sqrtf(e[w.level]) <= best + 0.03f;
        if (lv >= FOG_ULTRA) CHECK(sqrtf(e[w.level]) <= best + 0.08f, "style %d %s %s: %s is %.3f off v3.87's look, the nearest %.3f", cx, kFogName[lv], kFogDenName[d], kFogWName[w.level], sqrtf(e[w.level]), best);
    }
    printf("translation: %d of 50 pairs get the nearest of the four curves (within 3 %%)\n", near_);
    CHECK(FogWeightOld(0, FOG_THICK, FOGD_CLOSEST).level == FOGW_HIGH && FogWeightOld(1, FOG_THICK, FOGD_CLOSEST).level == FOGW_HIGH && FogWeightOld(1, FOG_THICK, FOGD_CLOSEST).ceil == 1.0f, "Thick + Closest = High");
    CHECK(FogWeightOld(1, FOG_OFF, 77).ceil == 1.0f && FogWeightOld(0, FOG_OFF, FOGD_LOW).level == FOGW_LOW, "Off: no ceiling");
    CHECK(FogCeilFrom(25) == 0.25f && FogCeilFrom(75) == 0.75f && FogCeilFrom(0) == 1.0f && FogCeilFrom(60) == 1.0f && FogCeilFrom(-3) == 1.0f, "the hidden ceiling's words");
    CHECK(FogWeightPick(FOGW_LOW).ceil == 1.0f && FogWeightPick(9).level == FOGW_ULTRA && FogWeightPick(-1).level == FOGW_LOW, "a new choice: no ceiling");
}
// 7. The visions, an eased frame, a cut-scene's lighter top, a kept ceiling: the closing slice adds only the rest, never a wall
static void TestVisions(void)
{
    static const float kK[8] = { 0.6f, 0.5f, 0.35f, 0.75f, 0.25f, 0.1f, 0.03f, 1.0f };
    int l, i, h;
    for (l = 0; l < FOGW_N; ++l) for (i = 0; i < 8; ++i) for (h = 0; h < 2; ++h) {
        const FogWeightT wt = FogWeightPick(l);
        FogCurveT c;
        FogPlanT p;
        FogCurveMakeW(&wt, 668.0f, 1, 0.254f, kK[i], &c), FogCurvePlan(&c, h, &p);
        CHECK(Absf(FogAlphaAt(&p, 1e7f) - kK[i]) < 0.006f && Absf(FogCplxAlphaAt(&p, 1e7f, FOG_NOISE_MEAN) - kK[i]) < 0.006f, "%s x %.2f: the far wall ends at %.3f / %.3f", kFogWName[l], kK[i],
              FogAlphaAt(&p, 1e7f), FogCplxAlphaAt(&p, 1e7f, FOG_NOISE_MEAN));
        CHECK(FogStepMax(&p) <= (h ? 0.0451f : 0.0301f), "%s x %.2f: steps %.4f", kFogWName[l], kK[i], FogStepMax(&p));
        CHECK(c.veil <= 0.25f * kK[i] + 1e-6f, "the veil on her scales along");
    }
}
// 8. The cost: layers planned and, on a wall d metres behind her, how many of them really blend (overdraw in screens)
static void TestCost(void)
{
    int l, i, dear = 0, most = 0;
    printf("layers (full / half level), and blended on a wall 1, 3, 10, 30 m behind her:\n");
    for (l = 0; l < FOGW_N; ++l) {
        const FogWeightT wt = FogWeightPick(l);
        FogCurveT c;
        FogPlanT p, q;
        int k, n[4];
        FogCurveMakeW(&wt, 668.0f, 1, 0.254f, 1.0f, &c), FogCurvePlan(&c, 0, &p), FogCurvePlan(&c, 1, &q);
        for (k = 0; k < 4; ++k) for (n[k] = i = 0; i < p.n; ++i) n[k] += p.w[i] < 668.0f + M_ * (k == 0 ? 1.0f : k == 1 ? 3.0f : k == 2 ? 10.0f : 30.0f);
        if (n[1] > most) most = n[1], dear = l;
        printf("  %-6s %d / %d   %2d %2d %2d %2d\n", kFogWName[l], p.n, q.n, n[0], n[1], n[2], n[3]);
        CHECK(p.n <= 36 && q.n <= 24, "at most v3.87's 36 layers");
    }
    CHECK(dear == FOGW_ULTRA, "Ultra is the dearest");
}
static void TestDepths(void)  // the sky and the holes
{
    const float p22 = -10.0f / 29990.0f, p32 = 10.0f * 30000.0f / 29990.0f;
    CHECK(FogSliceZ(1.0f / 60000.0f, p22, p32) == FOG_Z_SKY && FOG_Z_SKY > 0.0f, "a slice beyond the far plane still covers the sky (depth 0)");
    CHECK(Absf(FogSliceZ(1.0f / 700.0f, p22, p32) - (p22 + p32 / 700.0f)) < 1e-7f && FogSliceZ(1.0f, p22, p32) < 1.0f, "the usual depth; never past the near plane");
    CHECK(FogHoleW(1800.0f, 1, 668.0f) == 1800.0f && FogHoleW(0.0f, 1, 668.0f) == 668.0f + FOG_HOLE_GUESS && FogHoleW(0.0f, 0, 668.0f) == FOG_HOLE_ALL, "the no-depth pixels");
    CHECK(FogCurveCover(NULL) == 0.0f && FogShineFactorA(0.0f, 0.0f) == 1.0f, "no fog: Item Shine as it is");
}
#endif
int main(void)
{
    FogNoiseFill(FOG_NOISE_SEED, g_nz, g_wk);
    TestLamps();
    TestNoiseMean();
    TestFloor();
#ifndef BASE
    TestLampsAny();
    TestSheet();
    TestWave();
    TestDistance();
    TestPlayer();
    TestOldRows();
    TestVisions();
    TestCost();
    TestDepths();
#endif
    printf("fogweight_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
