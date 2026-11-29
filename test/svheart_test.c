// v3.61 GX361: the native test of the hauntings' filled heart (src/svheart_sim.h; svveins.inc SvvCore / SvvHeartFilled).
// Build and run: test\build_svheart_test.cmd. Also:
//   out\svheart_test.exe --dump look now beat gulp fd   (tools\heart_preview.py: the heart's rings for one frame, both
//   looks: "L layer K" then K lines "r red green blue a [m]" per angle row; look 1 = filled, 0 = v3.60)
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../src/svheart_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// svveins.inc kSvvPal[0] (crimson) and [1] (bile): body, rim, core, halo
static const float kBody[2][3] = { { 0.035f, 0.002f, 0.012f }, { 0.025f, 0.028f, 0.003f } };
static const float kRim[2][3] = { { 0.57f, 0.030f, 0.090f }, { 0.09f, 0.11f, 0.012f } };
static const float kCore[2][3] = { { 1.00f, 0.05f, 0.06f }, { 0.48f, 0.58f, 0.04f } };
static const float kHalo[2][3] = { { 0.30f, 0.012f, 0.035f }, { 0.10f, 0.12f, 0.010f } };

// v3.60's heart at share rn (SvvCore's layers 3 / 4 with fd 1, no beat): the black disc's opacity and the rim light's red
static void OldAt(float rn, float *red, float *alpha, float *rimRed)
{
    static const float kA[4] = { 1.0f, 1.0f, 0.92f, 0.0f };
    float c0 = 0.0f, c1, t;
    int m = 0;
    while (m < 2 && rn > kSvhOldR[m + 1]) ++m;
    t = SvhSat((rn - kSvhOldR[m]) / (kSvhOldR[m + 1] - kSvhOldR[m]));
    c0 = m == 0 ? 0.0f : kBody[0][0] + (m >= 2 ? 0.30f * kRim[0][0] : 0.0f);
    c1 = m + 1 == 1 ? kBody[0][0] : kBody[0][0] + 0.30f * kRim[0][0];
    *red = (c0 * kA[m] + (c1 * kA[m + 1] - c0 * kA[m]) * t);
    *alpha = kA[m] + (kA[m + 1] - kA[m]) * t;
    {
        static const float kR[4] = { 0.0f, 0.30f, 0.9f, 0.0f };  // the rim light's rings (beat 0): 0, rim x 0.30, rim x 0.9, 0
        int q = 0;
        float u;
        if (rn < kSvhOldRimR[0] || rn > kSvhOldRimR[3]) {
            *rimRed = 0.0f;
            return;
        }
        while (q < 2 && rn > kSvhOldRimR[q + 1]) ++q;
        u = SvhSat((rn - kSvhOldRimR[q]) / (kSvhOldRimR[q + 1] - kSvhOldRimR[q]));
        *rimRed = (kR[q] + (kR[q + 1] - kR[q]) * u) * kRim[0][0];
    }
}

static int Dump(int argc, char **argv)
{
    const int look = argc > 2 ? atoi(argv[2]) : 1;
    const float now = argc > 3 ? (float)atof(argv[3]) : 10.0f, beat = argc > 4 ? (float)atof(argv[4]) : 0.0f;
    const float gulp = argc > 5 ? (float)atof(argv[5]) : 0.0f, fd = argc > 6 ? (float)atof(argv[6]) : 1.0f;
    const float ph = 1.3f, ph2 = 4.1f, fo = SvhSat(2.5f * fd);
    float q[4];
    int j, m;
    // the corona (layer 2, additive, both looks): kRc 0 / 1 / 2.1, halo x (1.6 + 2.2 beat + 1.2 gulp), 0.6 fd / fd / 0
    printf("L 2 3\n");
    for (m = 0; m < 3; ++m) {
        static const float kR[3] = { 0.0f, 1.0f, 2.1f }, kA[3] = { 0.6f, 1.0f, 0.0f };
        const float g = 1.6f + 2.2f * beat + 1.2f * gulp;
        printf("%g %g %g %g %g\n", kR[m], kHalo[0][0] * g, kHalo[0][1] * g, kHalo[0][2] * g, kA[m] * fd);
    }
    if (look) {
        printf("L 3 %d 24\n", SVH_FILL_K);  // the fill: per angle row (premultiplied: colour, opacity)
        for (j = 0; j < 24; ++j)
            for (m = 0; m < SVH_FILL_K; ++m) {
                SvhFillAt(m, 6.2831853f * (float)j / 24.0f, now, ph, ph2, kBody[0], kRim[0], fo, q);
                printf("%g %g %g %g %g\n", kSvhFillR[m], q[0], q[1], q[2], q[3]);
            }
        printf("L 4 %d\n", SVH_GLOW_K);
        for (m = 0; m < SVH_GLOW_K; ++m) {
            SvhGlowAt(m, beat, gulp, kRim[0], kCore[0], fd, q);
            printf("%g %g %g %g %g\n", kSvhGlowR[m], q[0], q[1], q[2], q[3]);
        }
    } else {
        printf("L 3 4\n");  // v3.60's black disc
        for (m = 0; m < 4; ++m) {
            static const float kA[4] = { 1.0f, 1.0f, 0.92f, 0.0f };
            const float add = m >= 2 ? 0.30f : 0.0f;
            printf("%g %g %g %g %g\n", kSvhOldR[m], m ? kBody[0][0] + add * kRim[0][0] : 0.0f, m ? kBody[0][1] + add * kRim[0][1] : 0.0f,
                   m ? kBody[0][2] + add * kRim[0][2] : 0.0f, kA[m] * fo);
        }
        printf("L 4 4\n");  // v3.60's rim light
        for (m = 0; m < 4; ++m) {
            const float k = m == 1 ? 0.30f + 0.5f * beat : m == 2 ? 0.9f + 1.0f * beat + 0.6f * gulp : 0.0f;
            printf("%g %g %g %g %g\n", kSvhOldRimR[m], kRim[0][0] * k + (m == 2 ? kCore[0][0] * 0.12f * beat : 0.0f),
                   kRim[0][1] * k, kRim[0][2] * k, (m == 1 || m == 2) ? fd : 0.0f);
        }
    }
    return 0;
}

static void TestFilled(void)
{
    float red, a, prev = 1e9f, red0, a0, rimRed, q[4], minRed = 9.0f, minA = 9.0f;
    int i, ok, mono, p, pal;
    // 1. v3.60: a hole: the centre black (no red at all), the red only in a thin rim ring
    OldAt(0.0f, &red0, &a0, &rimRed);
    CHECK(red0 == 0.0f && a0 == 1.0f, "v3.60: the heart's middle is opaque black (red %.3f): the hole the user sees", red0);
    OldAt(0.92f, &red, &a, &rimRed);
    CHECK(rimRed > 0.3f, "v3.60: a lit rim ring at 0.92 (red %.3f)", rimRed);
    // 2. filled: opaque out to SVH_SOLID, its red never below a floor anywhere inside (no hole), never brighter outward
    //    (no ring), over many clocks and both palettes' crimson
    for (p = 0, ok = 1, mono = 1; p < 40; ++p) {
        const float now = 0.37f * (float)p * 17.0f, ph = 0.4f * (float)p, ph2 = 1.7f + 0.3f * (float)p;
        prev = 1e9f;
        for (i = 0; i <= 88; ++i) {
            const float rn = (float)i / 100.0f;
            SvhFillMean(rn, now, ph, ph2, kBody[0], kRim[0], 1.0f, &red, &a);
            ok &= (rn > 0.65f || a >= 0.98f) && a >= 0.90f && red >= 0.17f;
            if (red < minRed) minRed = red;
            if (a < minA) minA = a;
            mono &= red <= prev + 1e-4f;
            prev = red;
        }
    }
    SvhFillMean(0.0f, 5.0f, 1.0f, 2.0f, kBody[0], kRim[0], 1.0f, &red0, &a0);
    printf("  (filled: the middle's red %.3f, opacity %.2f; v3.60's 0; inside 0.88 at least red %.3f, opacity %.2f)\n", red0, a0,
           minRed, minA);
    CHECK(ok, "filled: no hole: opaque (>= 0.98 inside 0.65, >= 0.90 to 0.88) and dark red (>= 0.17) everywhere, 40 clocks");
    CHECK(mono, "filled: no ring: never brighter toward the edge (the mean over the veins)");
    // 3. red / black: the veins darken the fill (down to 40 %) but never blacken it; the centre point itself never mottles
    for (i = 0, ok = 1; i < 360; ++i) {
        const float m = SvhMottle(1 + i % 4, 6.2831853f * (float)i / 360.0f, 0.1f * (float)i, 0.3f, 1.1f);
        ok &= m >= 0.40f - 1e-5f && m <= 1.0f + 1e-5f;
    }
    CHECK(ok && SvhMottle(0, 1.0f, 2.0f, 0.3f, 0.4f) == 1.0f, "filled: the black veins 0.40 .. 1 (the centre 1)");
    for (i = 0, ok = 0; i < 360; ++i) ok |= SvhMottle(2, 6.2831853f * (float)i / 360.0f, 3.0f, 0.3f, 1.1f) < 0.6f;
    CHECK(ok, "filled: some veins are dark (below 0.6): red and black, not a flat red");
    // 4. the edge feathers into the corona: opacity 0 at 1.0, its colour there near the corona's (no dark band)
    SvhFillAt(SVH_FILL_K - 1, 0.5f, 3.0f, 0.1f, 0.2f, kBody[0], kRim[0], 1.0f, q);
    CHECK(q[3] == 0.0f, "filled: the edge feathers to nothing at the radius");
    SvhFillMean(0.88f, 3.0f, 0.1f, 0.2f, kBody[0], kRim[0], 1.0f, &red, &a);
    CHECK(red >= 0.5f * kHalo[0][0] * 1.6f, "filled: the edge's red %.3f near the corona's %.3f (no black band before it)", red,
          kHalo[0][0] * 1.6f);
    // 5. it fades with the heart: half strength = 1.25 x opacity saturating (v3.29.1's rule), nothing at 0
    SvhFillAt(1, 0.0f, 1.0f, 0.0f, 0.0f, kBody[0], kRim[0], SvhSat(2.5f * 0.2f), q);
    CHECK(fabsf(q[3] - 0.5f) < 1e-5f, "filled: at 20 %% strength the fill is half opaque (%.2f)", q[3]);
    SvhFillAt(1, 0.0f, 1.0f, 0.0f, 0.0f, kBody[0], kRim[0], 0.0f, q);
    CHECK(q[3] == 0.0f, "filled: no strength, nothing");
    // 6. the beating glow: brighter at the beat and the gulp, 0 at its outer ring, colours in range; the bile palette too
    {
        float g0[4], g1[4], g2[4], ge[4];
        SvhGlowAt(0, 0.0f, 0.0f, kRim[0], kCore[0], 1.0f, g0);
        SvhGlowAt(0, 1.0f, 0.0f, kRim[0], kCore[0], 1.0f, g1);
        SvhGlowAt(0, 1.0f, 1.0f, kRim[0], kCore[0], 1.0f, g2);
        SvhGlowAt(SVH_GLOW_K - 1, 1.0f, 1.0f, kRim[0], kCore[0], 1.0f, ge);
        CHECK(g1[0] > g0[0] && g2[0] >= g1[0] && ge[3] == 0.0f && g2[0] <= 1.0f, "filled: the glow beats (%.2f -> %.2f -> %.2f), 0 at "
              "its edge", g0[0], g1[0], g2[0]);
    }
    for (pal = 0, ok = 1; pal < 2; ++pal)
        for (i = 0; i < SVH_FILL_K; ++i) {
            SvhFillAt(i, 1.0f, 2.0f, 0.5f, 0.6f, kBody[pal], kRim[pal], 1.0f, q);
            ok &= q[0] >= 0.0f && q[0] <= 1.0f && q[1] >= 0.0f && q[1] <= 1.0f && q[2] >= 0.0f && q[2] <= 1.0f && q[3] >= 0.0f && q[3] <= 1.0f;
        }
    CHECK(ok, "filled: every colour and opacity 0 .. 1 (crimson and bile)");
    // 7. bad input: the clock wraps, NaN angles stay in range
    SvhFillAt(2, NAN, 1e9f, 0.0f, 0.0f, kBody[0], kRim[0], 1.0f, q);
    CHECK(!(q[0] > 1.0f) && !(q[3] > 1.0f), "filled: a bad angle or clock stays in range");
    // 8. the key: missing = 1, 0 = v3.60, any other number 1
    CHECK(SvhFillKey(0, 0) == 1 && SvhFillKey(1, 0) == 0 && SvhFillKey(1, 1) == 1 && SvhFillKey(1, 9) == 1, "[ScreenEffects] SpiritHeartFill");
}

int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "--dump")) return Dump(argc, argv);
    TestFilled();
    printf("%s: %d checks, %d failed\n", g_fail ? "FAIL" : "ok", g_n, g_fail);
    return g_fail ? 1 : 0;
}
