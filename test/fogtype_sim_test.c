// v3.89 FB: src\fogtype_sim.h: the kinds of fog. The stack of layers as FogDraw draws it (the plan's 8-bit alphas, the sheets' depths,
// the noise texture sampled at the world's coordinates) along rays of a camera standing at many places of the world. No game, no device.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/fog_sim.h"
#include "../src/foglit_sim.h"
#include "../src/fogsprite_sim.h"
#include "../src/fogwisp_sim.h"
#include "../src/fogtype_sim.h"
#include "../src/fogpreset_sim.h"
static int g_n, g_fail;
#define CHECK(c, ...) do { static int s_said; ++g_n; if (!(c)) { ++g_fail; if (s_said++ < 4) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)
static FogTyBaseT g_base;
static FogTyLutT g_lut;
static unsigned g_seed = 12345u;
static float Rnd(void) { g_seed = g_seed * 1664525u + 1013904223u; return (float)(g_seed >> 8) / 16777216.0f; }
typedef struct { float x, y, z, yaw, pitch, tanY, asp; float V[16], P[16], feet[3], pw; } CamT;  // the eye's place, world units (y down)
static void Cam(CamT *c, float ex, float ez, float eyeH, float floorY, float yaw, float pitch, float pw, float asp)
{
    const float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch);
    const float r[3] = { cy, 0, -sy }, f[3] = { sy * cp, sp, cy * cp }, d[3] = { -sy * sp, cp, -cy * sp };  // right, forward, down
    const float e[3] = { ex, floorY - eyeH, ez };
    int i;
    memset(c, 0, sizeof *c);
    c->tanY = 0.466f, c->asp = asp, c->pw = pw;
    for (i = 0; i < 3; ++i) c->V[4 * i] = r[i], c->V[4 * i + 1] = d[i], c->V[4 * i + 2] = f[i];
    for (i = 0; i < 3; ++i) c->V[12 + i] = -(e[0] * c->V[i] + e[1] * c->V[4 + i] + e[2] * c->V[8 + i]);
    c->V[15] = 1, c->P[0] = 1 / (c->tanY * asp), c->P[5] = -1 / c->tanY, c->P[11] = 1, c->P[14] = 1;
    {   // her feet: on the floor, at view depth pw straight before the camera
        const float t = (pw - eyeH * sp) / cp;
        c->feet[0] = ex + sy * t, c->feet[1] = floorY, c->feet[2] = ez + cy * t;
    }
}
typedef struct { FogLookT lk; FogCurveT c; FogPlanT p; FogGroundT g; FogTyTexT t; int spec, level; } FogNowT;
static void Fog(FogNowT *n, const CamT *c, int type, int level, int tint, int spec, float breath, int layer)
{
    static const float ph0[3] = { 1, 2, 3 };
    static const float ph[2][2] = { { 0.1f, 0.2f }, { 0.3f, 0.4f } };
    FogWaveT wv;
    n->spec = spec, n->level = level;
    FogLookType(type, level, tint, 3, spec, breath, (float)layer, &n->lk);
    FogTyLut(g_base.hist, type, level, spec, &g_lut);
    CHECK(FogCurveMakeW(&n->lk.weight, c->pw, 1, c->V[6], FogVisionK(spec, level), &n->c), "a curve");
    if (n->lk.noise) FogCurvePlanN(&n->c, 0, g_lut.mean, FTY_FLAT_Y, FTY_NOISE_W, &n->p);
    else FogCurvePlan(&n->c, 0, &n->p);
    CHECK(FogGroundSetup(FOG_GR_LOW, c->V, c->P, c->feet, c->pw, 0, 0, &n->g) == 1, "her floor");
    FogGroundFloor(&n->g, layer && n->lk.ground ? &n->lk.floor : &kFogFloor[0]);
    n->g.vw = 1600, n->g.vh = 900;
    CHECK(FogWaveSetup(c->V, c->P, c->feet, &n->c, level, ph0, &wv), "a front");
    n->g.wv = wv, n->g.upK = n->lk.up, n->g.upW = n->c.b + n->c.L + n->c.wOff;
    FogTyTexMake(&wv, n->lk.type, ph, &n->t);
}
static float Tex(const unsigned char *lut, float u, float v)
{
    const float x = FogWrap01(u) * FOG_NOISE_N - 0.5f, y = FogWrap01(v) * FOG_NOISE_N - 0.5f, fx = x - floorf(x), fy = y - floorf(y);
    const int x0 = (int)floorf(x) & 255, y0 = (int)floorf(y) & 255, x1 = (x0 + 1) & 255, y1 = (y0 + 1) & 255;
#define T_(a, b) (float)lut[g_base.v[(b) * 256 + (a)]]
    return ((T_(x0, y0) * (1 - fx) + T_(x1, y0) * fx) * (1 - fy) + (T_(x0, y1) * (1 - fx) + T_(x1, y1) * fx) * fy) / 255.0f;
}
// what the layers hide of a point at view depth w on the ray through (xf, yf); rgb (NULL: none): their colour x alpha, summed
static float Stack(const FogNowT *n, float xf, float yf, const float *w, int nw, float *a, float (*rgb)[3])
{
    float iw[FOG_SLICES_MAX], k[FOG_SLICES_MAX];
    const float xr = (2 * xf - 1) / n->g.p0, yr = (1 - 2 * yf) / n->g.p5;
    FogRayT r;
    int i, j, s;
    FogRayMake(&n->g, xf, yf, &r), FogRayWave(&n->g, xf, yf, &r);
#ifdef FOG_MIST_N  // v3.90 FOG: Low Mist's slices: k = the alpha itself
    if (n->p.nh > 0.0f) FogMistRay(&n->c, &n->g, &r, &n->p, iw, k);
    else
#endif
    FogRayDepths(&n->c, &n->g, &r, &n->p, iw, k);
    for (j = 0; j < nw; ++j) {
        float keep = 1.0f;
        if (rgb) rgb[j][0] = rgb[j][1] = rgb[j][2] = 0;
        for (i = 0; i < n->p.n; ++i) {  // near to far (the order does not matter for alpha; colour: front to back)
            const float wi = 1.0f / iw[i];
            const int noisy = n->lk.noise && i >= n->p.nz0 && i < n->p.nz1;
            float al = (float)(noisy ? n->p.n8[i] : n->p.b8[i]) * k[i] / 255.0f, sh = 1.0f;
#ifdef FOG_MIST_N
            if (n->p.nh > 0.0f) al = k[i] / 255.0f;
#endif
            unsigned c = FogLookRgb(&n->lk, i, n->p.n);
            if (!(wi < w[j])) continue;
            if (noisy) {
                float uv[2][2];
                int st, ax;
                for (st = 0; st < 2; ++st) for (ax = 0; ax < 2; ++ax) uv[st][ax] = n->t.o[st][ax] + wi * (xr * n->t.x[st][ax] + yr * n->t.y[st][ax] + n->t.z[st][ax]);
                al *= Tex(g_lut.a, uv[0][0], uv[0][1]) * Tex(g_lut.a, uv[1][0], uv[1][1]);
                sh = Tex(g_lut.c, uv[0][0], uv[0][1]) * Tex(g_lut.c, uv[1][0], uv[1][1]);
                c = FogTyScale(c, g_lut.gain);
            }
            if (rgb) for (s = 0; s < 3; ++s) rgb[j][s] += keep * al * sh * (float)(c >> (16 - 8 * s) & 255u);
            keep *= 1.0f - al;
        }
        a[j] = 1.0f - keep;
    }
    return a[0];
}
// ---- the user's distances for every type, on average over the world and the views; the closing slice; the banks' contrast
static void TestDensity(void)
{
    int type, level, j;
    printf("hidden on average at Density's distance (25 / 10 / 4.5 / 1.5 m behind her) | half way | in 90 %% of the places at least | beyond the end at least\n");
    for (type = FTY_MIST; type < FTY_CUSTOM; ++type) {
        printf("  %-12s", kFtyName[type]);
        for (level = 0; level < FOGW_N; ++level) {
            double s95 = 0, s50 = 0;
            float all[600], worst = 1.0f;
            int k, n = 0;
            for (k = 0; k < 600; ++k) {
                CamT c;
                static FogNowT f;
                float w[3], a[3], xf = 0.1f + 0.8f * Rnd(), yf = 0.15f + 0.4f * Rnd();
                Cam(&c, 40000 * Rnd() - 20000, 40000 * Rnd() - 20000, 437, 3000 * Rnd() - 1500, 6.2831853f * Rnd(), 0.2f, 668, 16 / 9.0f);
                Fog(&f, &c, type, level, 0, FOGX_NONE, Rnd(), 1);
                if (type == FTY_LOW) {  // inside its layer: a point 30 units over the floor
                    const float yr = (1 - 2 * yf) / f.g.p5;
                    const float m = f.g.d[1] * yr + f.g.d[2] + (2 * xf - 1) / f.g.p0 * f.g.d[0], wf = 668 + kFogW95[level] * FOG_METRE;
                    (void)m;
                    yf = 0.5f - 0.5f * f.g.p5 * ((407.0f / wf - f.g.d[2]) / f.g.d[1]);
                    xf = 0.35f + 0.3f * Rnd();
                }
                w[0] = 668 + kFogW95[level] * FOG_METRE, w[1] = 0.5f * (f.c.b + w[0]), w[2] = 1e9f;
                Stack(&f, xf, yf, w, 3, a, NULL);
                s95 += a[0], s50 += a[1], all[n++] = a[0];
                if (a[2] < worst) worst = a[2];
            }
            for (j = 1; j < n; ++j) { float v = all[j]; int q = j; while (q && all[q - 1] > v) all[q] = all[q - 1], --q; all[q] = v; }
            printf(" | %.3f %.2f %.2f %.4f", s95 / n, s50 / n, all[n / 10], worst);
            CHECK(s95 / n > 0.938 && s95 / n < 0.992, "%s, %s: %.3f at its distance", kFtyName[type], kFogWName[level], s95 / n);
            CHECK(worst >= (type == FTY_LOW ? 0.95f : 0.9999f), "%s, %s: something is left beyond the closing slice (%.4f)", kFtyName[type], kFogWName[level], worst);  // v3.90 FOG: (Low Mist: rays down to the floor; it has no closing slice)
        }
        printf("\n");
    }
}
// ---- every filter: the four densities differ clearly, each stops at its own share, the closing slice last; colours in their bounds, grey
// under the green, heat and film pictures; Off, Custom and Memo Sketch are no kind of fog's business
static void TestVisions(void)
{
    static const int kS[5] = { FOGX_NONE, FOGX_NV, FOGX_THERMAL, FOGX_SPIRIT, FOGX_IR };
    int s, ty, l, tint, stage, i;
    printf("hidden at most (Low, Medium, High, Ultra) under each filter:");
    for (s = 0; s < 5; ++s) {
        printf(" | %d:", kS[s]);
        for (l = 0; l < 4; ++l) {
            printf(" %.2f", FogVisionK(kS[s], l));
            CHECK(!l || kS[s] == FOGX_NONE || kS[s] == FOGX_IR || FogVisionK(kS[s], l) >= FogVisionK(kS[s], l - 1) + 0.059f, "filter %d: density %d differs from the one below", kS[s], l);
        }
    }
    printf("\n");
    for (s = 0; s < 5; ++s) for (ty = FTY_MIST; ty < FTY_CUSTOM; ++ty) for (l = 0; l < 4; ++l) {
        double was = 0;
        for (i = 0; i < 40; ++i) {
            CamT c;
            static FogNowT f;
            const float asp = i % 4 == 0 ? 4 / 3.0f : i % 4 == 1 ? 16 / 9.0f : i % 4 == 2 ? 21 / 9.0f : 32 / 9.0f, big = 1e9f, top = FogVisionK(kS[s], l);
            float a, rgb[1][3], lo[3], hi[3];
            int k;
            Cam(&c, 40000 * Rnd() - 20000, 40000 * Rnd() - 20000, 437, 3000 * Rnd() - 1500, 6.2831853f * Rnd(), 0.2f, 668, asp);
            Fog(&f, &c, ty, l, 0, kS[s], Rnd(), 1);
            CHECK(f.p.n >= 1 && f.p.n <= 36, "%d layers", f.p.n);
            Stack(&f, 0.02f + 0.96f * Rnd(), 0.05f + 0.5f * Rnd(), &big, 1, &a, rgb), was += a;
            CHECK(a <= top + (f.lk.noise ? 0.27f : 0.012f), "%s, filter %d, density %d: %.3f of at most %.3f", kFtyName[ty], kS[s], l, a, top);
            if (kS[s] == FOGX_NONE && ty != FTY_LOW) CHECK(a > 0.9999f, "%s, density %d, %.2f:1: nothing shows behind the closing slice (%.4f)", kFtyName[ty], l, asp, a);
            for (k = 0; k < 3; ++k) {
                const float n_ = (float)(f.lk.nearRgb >> (16 - 8 * k) & 255u), f_ = (float)(f.lk.farRgb >> (16 - 8 * k) & 255u);
                lo[k] = n_ < f_ ? n_ : f_, hi[k] = n_ < f_ ? f_ : n_;
                CHECK(rgb[0][k] <= a * hi[k] * 1.25f + 6 && rgb[0][k] >= a * lo[k] * 0.55f - 6, "%s, filter %d, density %d: colour %d is %.0f of %.0f .. %.0f", kFtyName[ty], kS[s], l, k, rgb[0][k] / a, lo[k], hi[k]);
            }
        }
        CHECK(was / 40 < FogVisionK(kS[s], l) + 0.05, "%s, filter %d, density %d: not more than its share on average (%.3f)", kFtyName[ty], kS[s], l, was / 40);
        if (ty != FTY_LOW) CHECK(was / 40 > FogVisionK(kS[s], l) - (kFty[ty].lo < 1.0f ? 0.07 : 0.02), "%s, filter %d, density %d: all of its share far off (%.3f)", kFtyName[ty], kS[s], l, was / 40);
    }
    for (ty = FTY_MIST; ty < FTY_CUSTOM; ++ty) for (l = 0; l < 4; ++l) for (tint = 0; tint < FTT_N; ++tint) for (stage = 0; stage < 25; ++stage) for (s = 0; s < 5; ++s) {
        unsigned a, b;
        FogLookT k;
        FogTyRgb(ty, l, tint, (unsigned)stage, kS[s], &a, &b);
        CHECK(!((a | b) >> 24), "a colour is 24 bits");
        if (kS[s] == FOGX_THERMAL) CHECK(FogTyLuma(a) < 40 && FogTyLuma(b) < 40, "%s, Thermal Vision: cold (%06X %06X)", kFtyName[ty], a, b);
        if (kS[s] == FOGX_NV) CHECK((a & 255) == (a >> 8 & 255) && (a & 255) == (a >> 16) && (b & 255) == (b >> 8 & 255) && (b & 255) == (b >> 16), "%s, filter %d: grey (%06X %06X)", kFtyName[ty], kS[s], a, b);
        FogLookType(ty, l, tint, (unsigned)stage, kS[s], 0.3f, 1.0f, &k);
        CHECK(k.type == ty && k.weight.level == l && k.weight.ceil == 1.0f && k.flecks >= 0 && k.flecks <= FTY_FLECK_MAX && k.nearRgb == a && k.farRgb == b, "the look");
    }
    CHECK(!FogTyOn(FTY_OFF) && !FogTyOn(FTY_CUSTOM) && !FogTyKey(FTY_CUSTOM, 0, 0) && !FogTyKey(FTY_MIST, 0, 0), "Off, Custom and the even Mist need no texture");
}
// ---- Low Mist: thick on the floor, clear overhead, on the stairs too (the layer lies on her floor), at Ultra still clearer above the chest
static void TestLow(void)
{
    static const float kH[5] = { 20, 100, 220, 330, 520 };  // over the floor she stands on (the body: 330)
    int l, i, h, st;
    printf("Low Mist: hidden at Density's distance (25 / 10 / 4.5 / 1.5 m) at 0.1, 0.5, 1.2, 1.8, 2.8 m over the floor\n");
    for (l = 0; l < 4; ++l) for (st = 0; st < 3; ++st) {  // flat, a storey up, a storey down: the same picture
        double s[5] = { 0 };
        for (h = 0; h < 5; ++h) {
            g_seed = 77u;
            for (i = 0; i < 200; ++i) {
                CamT c;
                static FogNowT f;
                const float w = 668 + kFogW95[l] * FOG_METRE;
                float a, yf, xf = 0.35f + 0.3f * Rnd();
                Cam(&c, 40000 * Rnd() - 20000, 40000 * Rnd() - 20000, 437, st == 0 ? 0.0f : st == 1 ? -700.0f : 700.0f, 6.2831853f * Rnd(), 0.2f, 668, 16 / 9.0f);
                Fog(&f, &c, FTY_LOW, l, 0, FOGX_NONE, 0, 1);
                yf = 0.5f - 0.5f * f.g.p5 * (((437.0f - kH[h]) / w - f.g.d[2]) / f.g.d[1]);
                s[h] += Stack(&f, xf, yf, &w, 1, &a, NULL) / 200;
            }
            CHECK(!h || s[h] < s[h - 1] + 0.015, "%s: thinner higher up (%.3f after %.3f)", kFogWName[l], s[h], s[h - 1]);
        }
        if (!st) printf("  %-7s %.2f %.2f %.2f %.2f %.2f\n", kFogWName[l], s[0], s[1], s[2], s[3], s[4]);
        CHECK(s[0] > s[3] + 0.25, "%s: clearer above the head than on the floor (%.3f, %.3f)", kFogWName[l], s[0], s[3]);
    }
    for (l = 0; l < 4; ++l) {  // where she stands: her chest and face stay readable
        CamT c;
        static FogNowT f;
        const float w = 668;
        float a;
        Cam(&c, 100, 200, 437, 0, 1, 0.2f, 668, 16 / 9.0f), Fog(&f, &c, FTY_LOW, l, 0, FOGX_NONE, 0, 1);
        CHECK(Stack(&f, 0.5f, 0.5f - 0.5f * f.g.p5 * (((437.0f - 90) / w - f.g.d[2]) / f.g.d[1]), &w, 1, &a, NULL) < 0.56f, "%s: her shins are not lost in what lies behind them (%.3f)", kFogWName[l], a);
        CHECK(Stack(&f, 0.5f, 0.5f - 0.5f * f.g.p5 * (((437.0f - 260) / w - f.g.d[2]) / f.g.d[1]), &w, 1, &a, NULL) < 0.12f, "%s: her chest reads through it (%.3f)", kFogWName[l], a);
    }
}
// ---- v3.90 FOG: Low Mist's air above the layer stays clear however far one sees (no closing slice), under every filter by its share; its
// slices there are 2 / 255 each at most, so none is a line on a wall; those of the layer are even and stand in their order; no banks
static void TestMist(void)
{
    static const int kS[5] = { FOGX_NONE, FOGX_NV, FOGX_THERMAL, FOGX_SPIRIT, FOGX_IR };
    static const float kAsp[4] = { 4 / 3.0f, 16 / 9.0f, 21 / 9.0f, 32 / 9.0f };
    int l, s, i, j, half, layer;
    printf("Low Mist: the most its air above the layer hides, with no filter:");
    for (l = 0; l < 4; ++l) for (s = 0; s < 5; ++s) for (layer = 0; layer < 2; ++layer) {
        double most = 0;
        for (i = 0; i < 60; ++i) {
            CamT c;
            static FogNowT f;
            float a, big = 1e9f, yf = 0.02f + 0.2f * Rnd();
            Cam(&c, 40000 * Rnd() - 20000, 40000 * Rnd() - 20000, 437, 0, 6.2831853f * Rnd(), 0.05f, 668, kAsp[i & 3]), Fog(&f, &c, FTY_LOW, l, 0, kS[s], 0, layer);
            CHECK(!f.lk.noise, "Low Mist carries no banks");
            Stack(&f, Rnd(), yf, &big, 1, &a, NULL);
            if (a > most) most = a;
        }
        if (!s && layer) printf(" %.3f", most);
        CHECK(most < 0.21 * FogVisionK(kS[s], l) && most > 0.04 * FogVisionK(kS[s], l), "%s, filter %d, layer %d: the air above hides %.3f", kFogWName[l], kS[s], layer, most);
    }
    printf("\n");
#ifdef FOG_MIST_N
    for (l = 0; l < 4; ++l) for (s = 0; s < 5; ++s) for (half = 0; half < 2; ++half) for (i = 0; i < 400; ++i) {
        CamT c;
        static FogNowT f;
        FogRayT r;
        float iw[FOG_SLICES_MAX], al[FOG_SLICES_MAX], keep = 1, want, wf, xf = Rnd(), yf = Rnd(), big = 0;
        const float eye = 60 + 500 * Rnd();
        Cam(&c, 40000 * Rnd() - 20000, 40000 * Rnd() - 20000, eye, 900 * Rnd() - 450, 6.2831853f * Rnd(), 0.5f * Rnd() - 0.1f, 300 + 600 * Rnd(), kAsp[i & 3]), Fog(&f, &c, FTY_LOW, l, 0, kS[s], 0, 1);
        if (half) FogCurvePlan(&f.c, 1, &f.p);
        CHECK(f.p.n == (half ? 24 : 36) && f.p.shut < 0, "%d slices", f.p.n);
        FogRayMake(&f.g, xf, yf, &r), FogRayWave(&f.g, xf, yf, &r), FogMistRay(&f.c, &f.g, &r, &f.p, iw, al);
        for (j = 0; j < f.p.n; ++j) {
            CHECK(iw[j] > 0 && iw[j] <= 0.0501f && al[j] >= 0 && al[j] <= 255 && al[j] == floorf(al[j]), "a slice's place and strength (%g, %g)", iw[j], al[j]);
            if (j && al[j] > 0) CHECK(1 / iw[j] > 0.80f / iw[j - 1] - 40, "in their order (%.0f after %.0f)", 1 / iw[j], 1 / iw[j - 1]);
            if (al[j] > big) big = al[j];
            keep *= 1 - al[j] / 255;
        }
        if (f.g.in) {  // v3.91 MIST: the eye is in the layer: haze and layer in one, up to where the slices are shared out; equal steps, none larger than the ray needs
            const float a1 = FogRayAt(&f.c, &f.g, &r, r.m > 1e-6f && r.h0 > 0 && r.h0 / r.m * f.g.iwc < 1 ? r.h0 / r.m : 1 / f.g.iwc), dA = max(a1 / f.p.n, half ? 3 / 255.0f : 2 / 255.0f);
            float k2 = 1;
            for (j = 0; j < f.p.n; ++j) {
                CHECK(k2 * al[j] / 255 < dA + 1.6f / 255, "an eye in the layer: a slice takes %.4f of the picture (%.4f)", k2 * al[j] / 255, dA);
                k2 *= 1 - al[j] / 255;
            }
            want = a1;
        } else if (!(r.m > 1e-6f) || !(r.h0 > 0) || (r.h0 - f.g.fl.H) / r.m > FOG_MIST_W1) {
            CHECK(big <= (half ? 3 : 2), "above the layer a slice of %.0f / 255", big);
            want = f.c.top;
        } else wf = r.h0 / r.m, wf = wf * f.g.iwc > 1 ? 1 / f.g.iwc : wf, want = FogRayAt(&f.c, &f.g, &r, wf);
        CHECK(fabsf(1 - keep - want) < 0.012f, "all of them together: the fog on her floor, or the haze (%.3f, %.3f)", 1 - keep, want);
    }
#endif
}
#ifdef FTY_ASH_BOX  // v3.90 FOG: the flakes know the Density
#define FleckAt FogFleckAt
#else
#define FleckAt(wv, p0, p5, type, level, mv, i, f) FogFleckAt(wv, p0, p5, type, mv, i, f)
#endif
// ---- v3.90 FOG (the user: "More at High and Ultra"): Ash at Low and Medium is the one the user saw (kWas: read from that state's code); at High
// and Ultra about twice as many flakes near her, larger, of different sizes, and dark enough against the denser smoke under every filter
static void TestAshDense(void)
{
    static const double kWas[7] = { 1756.000, 881.834, 875.789, 1256.966, 761.407, 748.311, 1670.419 };
    static const float ph0[3] = { 0, 0, 0 };
    static const int kS[5] = { FOGX_NONE, FOGX_NV, FOGX_SPIRIT, FOGX_THERMAL, FOGX_IR };
    int l, i, q, s;
    double size0 = 0;
    for (l = 0; l < FOGW_N; ++l) {
        FogFleckMoveT m = { 0 };
        FogWaveT wv;
        FogNowT f;
        CamT c;
        double sum[7] = { 0 }, size = 0, lo = 1, hi = 0, dark = 0;
        int near_[2] = { 0, 0 }, big = 0;
        Cam(&c, 500, -900, 437, 0, 0.7f, 0.12f, 560, 16 / 9.0f), Fog(&f, &c, FTY_ASH, l, 0, FOGX_NONE, 0, 1), FogWaveSetup(c.V, c.P, c.feet, &f.c, 1, ph0, &wv);
        CHECK(f.lk.flecks == (l < 2 ? 150 : l == 2 ? 182 : 194), "%s: %d flakes", kFogWName[l], f.lk.flecks);
        for (i = 0; i < 600; ++i) {
            FogFleckStep(&m, FTY_ASH, 1 / 30.0f);
            if (i % 20 == 19) for (q = 0; q < f.lk.flecks; ++q) {
                FogFleckT e;
                if (!FleckAt(&wv, c.P[0], c.P[5], FTY_ASH, l, &m, q, &e)) continue;
                sum[0] += 1, sum[1] += e.x, sum[2] += e.y, sum[3] += 100 * e.r, sum[4] += e.a, sum[5] += e.tw + e.cs * e.sn, sum[6] += e.tone;
                if (e.tone > dark) dark = e.tone;
                if (e.w < 190 || e.w > 930 || fabsf(2 * e.x - 1) * e.w > 370 * fabsf(c.P[0])) continue;  // (near her: 560 before the camera)
                ++near_[q >= 150], size += e.r, ++big;
                if (e.r < lo) lo = e.r;
                if (e.r > hi) hi = e.r;
            }
        }
        size /= big;
        printf("Ash, %s: %d flakes; near her %.1f a picture (%.1f of them added), mean half size %.2f of 100 of the height (%.2f .. %.2f)", kFogWName[l], f.lk.flecks, (near_[0] + near_[1]) / 30.0, near_[1] / 30.0, 100 * size, 100 * lo, 100 * hi);
        if (l < 2) {
            printf(" | %.3f, %.3f, %.3f, %.3f, %.3f, %.3f, %.3f", sum[0], sum[1], sum[2], sum[3], sum[4], sum[5], sum[6]);
            for (i = 0; i < 7; ++i) CHECK(fabs(sum[i] - kWas[i]) < 1e-3 * (1 + fabs(kWas[i])), "%s: the flakes the user saw (%d: %.3f, was %.3f)", kFogWName[l], i, sum[i], kWas[i]);
            size0 = size;
        } else {
            const double more = (double)(near_[0] + near_[1]) / (near_[0] ? near_[0] : 1);
            CHECK(more > 1.6 && more < 2.6, "%s: about twice as many near her (%.2f)", kFogWName[l], more);
            CHECK(size > 1.08 * size0 && size < 1.6 * size0 && hi > 1.3 * lo, "%s: a little larger there, not all alike (%.4f, was %.4f)", kFogWName[l], size, size0);
        }
        printf("\n");
        for (s = 0; s < 5; ++s) {
            FogLookT k;
            FogLookType(FTY_ASH, l, 0, 3, kS[s], 0, 1, &k);
            CHECK(s < 3 ? k.flecks == f.lk.flecks : !k.flecks, "%s, filter %d: %d flakes", kFogWName[l], kS[s], k.flecks);
            if (l > 1 && s < 3) CHECK(dark * FogTyLuma(FogTyFleckRgb(FTY_ASH, kS[s])) < (kS[s] == FOGX_SPIRIT ? 0.72f : 0.62f) * FogTyLuma(k.farRgb), "%s, filter %d: the palest flake is darker than the darkest smoke (%.0f, %.0f)", kFogWName[l], kS[s], dark * FogTyLuma(FogTyFleckRgb(FTY_ASH, kS[s])), FogTyLuma(k.farRgb));
        }
    }
}
// ---- v3.90 FOG: Ash is no snow: few flakes, all darker than the smoke at every density, thin, turning over, drifting sideways, some rising;
// Rust Haze's embers as they were
static void TestAsh(void)
{
    int l;
    CHECK(kFty[FTY_ASH].fleckN <= 160, "few flakes (%d)", kFty[FTY_ASH].fleckN);
    for (l = 0; l < 4; ++l) {
        FogLookT k;
        FogLookType(FTY_ASH, l, 0, 3, FOGX_NONE, 0, 1, &k);
        CHECK(FogTyLuma(FogTyFleckRgb(FTY_ASH, FOGX_NONE)) < 0.7f * FogTyLuma(k.farRgb), "%s: a flake is darker than the smoke (%.0f, %.0f)", kFogWName[l], FogTyLuma(FogTyFleckRgb(FTY_ASH, FOGX_NONE)), FogTyLuma(k.farRgb));
        FogLookType(FTY_ASH, l, 0, 3, FOGX_SPIRIT, 0, 1, &k);
        CHECK(FogTyLuma(FogTyFleckRgb(FTY_ASH, FOGX_SPIRIT)) < 0.7f * FogTyLuma(k.farRgb), "Spirit Vision: darker than its fog too");
    }
#ifdef FTY_ASH_THIN
    {
        static const float ph0[3] = { 0, 0, 0 };
        static float lo[FTY_FLECK_MAX], hi[FTY_FLECK_MAX], y0[FTY_FLECK_MAX], x0[FTY_FLECK_MAX];
        static int seen[FTY_FLECK_MAX];
        FogFleckMoveT m = { 0 };
        FogWaveT wv;
        FogNowT f;
        CamT c;
        int i, q, up = 0, down = 0, turn = 0, n = 0, faint = 0, clear = 0;
        double side = 0;
        Cam(&c, 500, -900, 437, 0, 0.0f, 0.0f, 668, 16 / 9.0f), Fog(&f, &c, FTY_ASH, 1, 0, FOGX_NONE, 0, 1), FogWaveSetup(c.V, c.P, c.feet, &f.c, 1, ph0, &wv);
        for (i = 0; i < 90; ++i) {
            FogFleckStep(&m, FTY_ASH, 1 / 30.0f);
            for (q = 0; q < kFty[FTY_ASH].fleckN; ++q) {
                FogFleckT e;
                if (!FleckAt(&wv, c.P[0], c.P[5], FTY_ASH, 1, &m, q, &e)) { seen[q] = seen[q] == 90 ? 90 : 0; continue; }
                CHECK(e.tw >= 0.19f && e.tw <= 0.76f && fabsf(e.cs * e.cs + e.sn * e.sn - 1) < 1e-4f && e.tone * FogTyLuma(kFty[FTY_ASH].fleckRgb) < 46, "a flake is thin, whole and dark (%.2f, %.2f)", e.tw, e.tone);
                if (!seen[q]) lo[q] = hi[q] = e.tw, y0[q] = e.y * e.w, x0[q] = e.x * e.w;
                if (e.tw < lo[q]) lo[q] = e.tw;
                if (e.tw > hi[q]) hi[q] = e.tw;
                if (++seen[q] == 90) ++n, turn += hi[q] > 1.6f * lo[q], up += e.y * e.w < y0[q] - 10, down += e.y * e.w > y0[q] + 10, side += fabsf(e.x * e.w - x0[q]);
                faint += e.a < 0.4f, clear += e.a > 0.6f;
            }
        }
        printf("Ash: of %d flakes seen for 3 seconds %d turned over, %d sank, %d rose, %.0f units sideways on average\n", n, turn, down, up, side / n * 2 / fabsf(c.P[0]));
        CHECK(n > 15 && turn > n * 2 / 3 && down > up && up > 0 && faint > 0 && clear > 0, "they tumble, sink and rise (%d: %d, %d, %d)", n, turn, down, up);

        for (q = 0; q < kFty[FTY_RUST].fleckN; ++q) {
            FogFleckT e;
            float x, y;
            if (!FleckAt(&wv, c.P[0], c.P[5], FTY_RUST, 3, &m, q, &e)) continue;
            FogFleckCorner(&e, 0.3f, 1, 0, &x, &y);
            CHECK(e.tw == 1 && e.cs == 1 && e.sn == 0 && e.tone == 1 && x == 0.3f && y == -0.3f, "an ember is the small round spark it was");
        }
    }
#endif
}
// ---- the same second at every rate; the flecks stay small, on the screen's inside and never jump while they show
static void TestRates(void)
{
    static const int kFps[5] = { 30, 60, 120, 144, 180 };
    float ref[8] = { 0 };
    int k, i, ty, s, lv;
    for (ty = FTY_MIST; ty < FTY_CUSTOM; ++ty) for (s = 0; s < 2; ++s) for (k = 0; k < 5; ++k) {
        float ph[2][2] = { { 0 } }, b = 0;
        FogFleckMoveT m = { 0 };
        for (i = 0; i < 20 * kFps[k]; ++i) b = FogTyBreath(b, 1.0f / kFps[k]), FogTyWind(ph, ty, s ? FOGX_SPIRIT : 0, 1.0f / kFps[k]), FogFleckStep(&m, ty, 1.0f / kFps[k]);
        {
            const float v[8] = { FogTyPulse(ty, b), ph[0][0], ph[0][1], ph[1][0], ph[1][1], m.fall / FTY_BOX_Y, m.side / FTY_BOX_X, sinf(m.sway) };
            for (i = 0; i < 8; ++i) {
                float d = fabsf(v[i] - ref[i]);
                if (i > 0 && i < 7 && d > 0.5f) d = fabsf(1.0f - d);  // (a wrap)
                CHECK(k == 0 || d < 0.004f, "%s: value %d at %d fps: %.4f, at 30 fps %.4f", kFtyName[ty], i, kFps[k], v[i], ref[i]);
                if (!k) ref[i] = v[i];
            }
        }
    }
    CHECK(FogTyPulse(FTY_RUST, 0.25f) > 1.05f && FogTyPulse(FTY_RUST, 0.75f) >= 1.0f && FogTyPulse(FTY_MIST, 0.25f) == 1.0f, "only Rust Haze breathes, never thinner than its Density");
    for (ty = FTY_ASH; ty <= FTY_RUST; ++ty) for (lv = 1; lv < 4; lv += 2) for (k = 0; k < 5; k += 4) {  // v3.90 FOG: + Ultra
        static FogFleckT was[FTY_FLECK_MAX];
        static int on[FTY_FLECK_MAX];
        static const float ph0[3] = { 0, 0, 0 };
        FogFleckMoveT m = { 0 };
        FogWaveT wv;
        FogNowT f;
        CamT c;
        int shown = 0, frames = 6 * kFps[k];
        float far_ = 0, big = 0;
        memset(on, 0, sizeof on);
        Cam(&c, 500, -900, 437, 0, 0.7f, 0.2f, 668, 16 / 9.0f), Fog(&f, &c, ty, lv, 0, FOGX_NONE, 0, 1);
        FogWaveSetup(c.V, c.P, c.feet, &f.c, 1, ph0, &wv);
        for (i = 0; i < frames; ++i) {
            int q;
            FogFleckStep(&m, ty, 1.0f / kFps[k]);
            for (q = 0; q < f.lk.flecks; ++q) {
                FogFleckT e;
                const int now = FleckAt(&wv, c.P[0], c.P[5], ty, lv, &m, q, &e);
                if (now) {
                    const float px = (e.r > 0.0005f ? e.r : 0.0005f);
                    ++shown;
                    CHECK(e.r > 0 && e.r <= (ty == FTY_ASH && lv == 3 ? 0.0146f : FTY_FLECK_MAXR) && e.a > 0 && e.a <= 1 && e.w >= FTY_FLECK_W0, "a fleck's size and strength (%.4f, %.2f, %.0f)", e.r, e.a, e.w);
                    if (px > big) big = px;
                    if (on[q]) { const float d = hypotf((e.x - was[q].x) * c.asp, e.y - was[q].y) * kFps[k]; if (d > far_ && e.a > 0.1f && was[q].a > 0.1f) far_ = d; }
                    was[q] = e;
                }
                on[q] = now;
            }
        }
        printf("%s, %s, at %d fps: %.0f of %d flecks on the screen, the largest %.1f pixels of 1080, the fastest %.2f of the height a second\n", kFtyName[ty], kFogWName[lv], kFps[k], (float)shown / frames, f.lk.flecks, big * 2160, far_);
        CHECK(shown / frames > 20 && far_ < 1.2f, "%s: some to see, none jumps (%.2f)", kFtyName[ty], far_);
    }
}
// ---- a wisp stands on her floor: its lower edge never below the floor's line at its depth; one clear of the floor stays
static void TestLift(void)
{
    int i;
    for (i = 0; i < 4000; ++i) {
        CamT c;
        static FogNowT f;
        const float w = 200 + 3000 * Rnd(), xf = Rnd(), yf = Rnd(), hy = 0.05f + 0.25f * Rnd();
        float y;
        Cam(&c, 100, 200, 437, 300, 6.28f * Rnd(), 0.6f * Rnd() - 0.1f, 668, 16 / 9.0f), Fog(&f, &c, FTY_ROLL, 1, 0, FOGX_NONE, 0, 1);
        y = FogTyLift(&f.g, w, xf, yf, hy);
        CHECK(y <= yf && FogGroundHeight(&f.g, w, xf, y + 0.9f * hy) > -1.0f, "a wisp through the floor (%.1f)", FogGroundHeight(&f.g, w, xf, y + 0.9f * hy));
        if (FogGroundHeight(&f.g, w, xf, yf + 0.9f * hy) > 1.0f) CHECK(y == yf, "a wisp in the air moved");
    }
}
// ---- the player's old rows: every combination of v3.88 (6 levels x 5 densities x Simple / Complex) and the same in a preset
static void Put(PsFile *f, const char *key, const char *v) { PsFogPut(f, -1, key, v); }
static const char *Val(const PsFile *f, const char *key) { const int i = PsFogAt(f, key); return i < 0 ? "-" : f->e[i].value; }
static void TestMigrate(void)
{
    int fog, den, cx, i;
    static PsFile f;
    for (cx = 0; cx < 2; ++cx) for (den = 0; den < FOGD_N; ++den) for (fog = 0; fog < FOG_N; ++fog) {
        const FogRowsNewT n = FogRowsFrom(fog, den, cx);
        const FogWeightT o = FogWeightOld(cx, fog, den);
        FogWeightT w = FogWeightPick(n.level);
        char c[8];
        if (fog == FOG_OFF) { CHECK(n.type == FTY_OFF && !n.ceil, "Off stays Off"); }
        else CHECK(n.type == FTY_CUSTOM, "every other fog becomes Custom");
        w.ceil = n.ceil ? FogCeilFrom(n.ceil) : 1.0f;
        if (fog) CHECK(w.level == o.level && fabsf(w.ceil - o.ceil) < 0.006f, "Fog %d Density %d cx %d: the same fog as unit FA gives (%d %.2f, %d %.2f)", fog, den, cx, w.level, w.ceil, o.level, o.ceil);
        CHECK(!n.ceil || n.ceil == 25 || n.ceil == 50 || n.ceil == 75, "a ceiling the presets know (%d)", n.ceil);
        sprintf_s(c, sizeof c, "%d", n.ceil);
        f.n = 0, Put(&f, "FogStyle", cx ? "Complex" : "Simple"), Put(&f, "Fog", kFogName[fog]), Put(&f, "FogDensity", kFogDenName[den]), Put(&f, "FogColour", "Red");
        CHECK(PsFogOld(&f, !cx) && !strcmp(Val(&f, "FogType"), kFtyName[n.type]) && !strcmp(Val(&f, "FogWeight"), kFogWName[n.level]) && !strcmp(Val(&f, "FogCeiling"), c) &&
              PsFogAt(&f, "Fog") < 0 && PsFogAt(&f, "FogDensity") < 0 && !strcmp(Val(&f, "FogColour"), "Red") && !strcmp(Val(&f, "FogStyle"), cx ? "Complex" : "Simple") && f.n == 5,
              "a preset with the old rows: %s %s %s", Val(&f, "FogType"), Val(&f, "FogWeight"), Val(&f, "FogCeiling"));
        for (i = 0; i < f.n; ++i) CHECK(PsValueOk(&kPkKeys[f.e[i].pk], f.e[i].value), "a value the key takes: %s=%s", kPkKeys[f.e[i].pk].key, f.e[i].value);
        CHECK(!PsFogOld(&f, cx), "once");
    }
    f.n = 0, Put(&f, "FogDensity", "High"), PsFogOld(&f, 0);
    CHECK(PsFogAt(&f, "FogType") < 0 && PsFogAt(&f, "FogWeight") >= 0, "only a Density: the kind of fog is left alone");
    f.n = 0, Put(&f, "Fog", "Off"), PsFogOld(&f, 0);
    CHECK(f.n == 1 && !strcmp(Val(&f, "FogType"), "Off"), "only Fog=Off: only the fog goes");
    f.n = 0, Put(&f, "Fog", "High"), Put(&f, "FogType", "Ash"), Put(&f, "FogWeight", "Low"), PsFogOld(&f, 0);
    CHECK(f.n == 2 && !strcmp(Val(&f, "FogType"), "Ash") && !strcmp(Val(&f, "FogWeight"), "Low"), "a file with both: today's keys");
    f.n = 0, Put(&f, "FogType", "Smog");
    CHECK(!PsFogOld(&f, 0) && f.n == 1, "a new file is left alone");
    for (i = 0; i < FTY_N; ++i) { const int k = PsFogAt(&f, "FogType"); CHECK(PsValueOk(&kPkKeys[f.e[k].pk], kFtyName[i]), "a preset may hold %s", kFtyName[i]); }
}
// ---- her legs and the wall beside her: no sheet with a bank on it stands in front of her (a bank makes one layer up to 1 / mean times as
// strong: where such a sheet bent round her shins it drew a hard line). Low Mist's layer lies about her by design
static void TestNear(void)
{
    static const float kView[4][2] = { { 590, 0.28f }, { 668, 0.2f }, { 668, 0.35f }, { 480, 0.25f } };  // her view depth, the camera's pitch
    float nearest = 1e9f;
    int type, level, spec, v, i, r, q;
    for (type = FTY_ROLL; type < FTY_CUSTOM; ++type) for (level = 0; level < FOGW_N; ++level) for (spec = FOGX_NONE; spec <= FOGX_SPIRIT; ++spec) for (v = 0; v < 4; ++v) {
        static FogNowT f;
        static FogSheetT s;
        CamT c;
        float lo = 1e9f;
        Cam(&c, 40000 * Rnd() - 20000, 40000 * Rnd() - 20000, 437, 3000 * Rnd() - 1500, 6.2831853f * Rnd(), kView[v][1], kView[v][0], 16 / 9.0f);
        Fog(&f, &c, type, level, 0, spec, Rnd(), 1);
        FogSheetMake(&f.c, &f.g, &f.p, 0, 0, 1, 1, 1, &s);
        for (i = f.p.nz0; i < f.p.nz1; ++i) for (r = 0; r < s.nr; ++r) for (q = 0; q < s.nc; ++q)
            if (s.k[i][r][q] > 0.25f && 1.0f / s.iw[i][r][q] < lo) lo = 1.0f / s.iw[i][r][q];
        lo /= kView[v][0];
        if (1.0f / g_lut.mean < 1.25f) continue;  // (Ultra: the gaps are closed, a bank is as good as an even sheet: no line)
        nearest = lo < nearest ? lo : nearest;
        CHECK(lo >= 0.90f, "%s %s spec %d view %d: a sheet with a bank on it at %.2f of her depth", kFtyName[type], kFogWName[level], spec, v, lo);
        CHECK(f.p.nz1 - f.p.nz0 >= 12, "%s %s: %d sheets carry the banks", kFtyName[type], kFogWName[level], f.p.nz1 - f.p.nz0);
    }
    printf("the nearest sheet with a bank on it (at least 1.25 x as strong as an even one): %.2f of her depth\n", nearest);
}
int main(void)
{
    static unsigned char nb[FOG_NOISE_N * FOG_NOISE_N];
    static float work[FOG_NOISE_N * FOG_NOISE_N];
    int t, l;
    {   // what a kind of fog costs outside the draw: once a session, then at each change of the kind, the density or the filter
        LARGE_INTEGER q[4], f;
        QueryPerformanceFrequency(&f), QueryPerformanceCounter(&q[0]), FogNoiseFill(FOG_NOISE_SEED, nb, work), FogTyBase(work, &g_base), QueryPerformanceCounter(&q[1]);
        {
            static unsigned tex[FOG_NOISE_N * FOG_NOISE_N];
            QueryPerformanceCounter(&q[2]), FogTyLut(g_base.hist, FTY_ROLL, 1, 0, &g_lut);
            for (t = 0; t < FOG_NOISE_N * FOG_NOISE_N; ++t) tex[t] = (unsigned)g_lut.a[g_base.v[t]] << 24 | g_lut.c[g_base.v[t]] * 0x10101u;
            QueryPerformanceCounter(&q[3]), g_seed += tex[77] & 1;
        }
        printf("the noise's field: %.2f ms once a session; the texture for a kind and density: %.2f ms\n", 1e3 * (double)(q[1].QuadPart - q[0].QuadPart) / f.QuadPart, 1e3 * (double)(q[3].QuadPart - q[2].QuadPart) / f.QuadPart);
    }
    for (t = FTY_LOW; t < FTY_CUSTOM; ++t) {
        printf("%-12s mean / gain:", kFtyName[t]);
        for (l = 0; l < 4; ++l) FogTyLut(g_base.hist, t, l, 0, &g_lut), printf("  %.3f %.3f", g_lut.mean, g_lut.gain);
        printf("\n");
    }
    TestDensity(), TestNear(), TestVisions(), TestLow(), TestMist(), TestAsh(), TestAshDense(), TestRates(), TestLift(), TestMigrate();
    printf("fogtype_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
