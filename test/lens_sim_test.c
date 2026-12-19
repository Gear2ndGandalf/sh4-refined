// v3.80 E5: tests the Otherworld Lens' pure code in src\post_sim.h (Ln*): the strength curve from the nearest ghost's
// distance and its ease, the projection of the ghost's point (behind the camera, off screen, NaN / infinite), the mesh warp
// (every sample inside the frame at full strength, monotone, the centre fixed), the vignette, the special filters' factors
// (D14), the Effects preview's curve = the in-game curve, the room tally.
// `lens_sim_test render in.rgb W H out.rgb s pu pv filter` renders one still the way the dll draws it (the 40 x 24 mesh
// as two triangles a cell, bilinear CLAMP sampling of the frame per channel, the FXX_VIG overlay's 8-bit texture and
// 2x modulate): tools\lens_stills.py calls it. pu / pv: the ghost's raw frame point (may be off screen; LnProject slides it).
// Build: test\build_lens_test.cmd
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../src/post_sim.h"

static int fails, checks;
#define CHECK(c, ...) do { ++checks; if (!(c)) { ++fails; printf("FAIL %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// a map where GS = clip (sx 1, sy -1) over a full-frame viewport: the raw point (pu, pv) as a homogeneous point at depth w
static const LnMap kMap = { 1.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1280.0f, 720.0f, 1280.0f, 720.0f };
static void Hom(float pu, float pv, float w, float h[4])
{
    h[0] = (2.0f * pu - 1.0f) * w, h[1] = (2.0f * pv - 1.0f) * w, h[2] = 0.5f * w, h[3] = w;
}

static void TestCurve(void)
{
    volatile float zero = 0.0f;
    const float nan = zero / zero, inf = 1.0f / zero;
    float d, prev = 2.0f, s, t;
    int i, mono = 1, strict = 1;
    CHECK(LnCurve(0.0f) == 1.0f && LnCurve(LN_NEAR) == 1.0f && LnCurve(LN_NEAR * 0.5f) == 1.0f, "inside near: 1");
    CHECK(LnCurve(LN_FAR) == 0.0f && LnCurve(LN_FAR + 1.0f) == 0.0f && LnCurve(1e9f) == 0.0f, "from far on: 0");
    CHECK(LnCurve(nan) == 0.0f && LnCurve(inf) == 0.0f && LnCurve(-inf) == 0.0f && LnCurve(-5.0f) == 0.0f, "NaN / inf / negative: no ghost");
    for (i = 0; i <= 4000; ++i) {
        d = 2000.0f * (float)i / 4000.0f;
        s = LnCurve(d);
        if (!(s <= prev + 1e-6f) || s < 0.0f || s > 1.0f) mono = 0;
        if (d > LN_NEAR + 1.0f && d < LN_FAR - 1.0f && !(s < prev)) strict = 0;
        prev = s;
    }
    CHECK(mono, "monotone: nearer is never weaker");
    CHECK(strict, "strictly between near and far");
    CHECK(fabsf(LnCurve(0.5f * (LN_NEAR + LN_FAR)) - 0.5f) < 1e-5f, "smoothstep: half way = 0.5");
    CHECK(1.0f - LnCurve(LN_NEAR + 12.0f) < 0.001f && LnCurve(LN_FAR - 12.0f) < 0.001f, "eased at both ends (no kink)");
    CHECK(LN_FAR > LN_NEAR && LN_NEAR > 0.0f && LN_FAR <= 3000.0f, "near < far (%.0f, %.0f)", LN_NEAR, LN_FAR);
    // the target: play only; LensAlways full in play
    CHECK(LnTarget(0, 1, 100.0f, 0) == 0.0f && LnTarget(0, 1, 100.0f, 1) == 0.0f, "not in play (cut-scene, pause, menu): 0");
    CHECK(LnTarget(1, 0, 100.0f, 0) == 0.0f && LnTarget(1, 0, -1.0f, 1) == 1.0f, "no ghost: 0; LensAlways: 1");
    CHECK(LnTarget(1, 1, 100.0f, 0) == 1.0f && LnTarget(1, 1, LN_FAR, 0) == 0.0f && LnTarget(1, 1, nan, 0) == 0.0f, "a ghost: the curve");
    // eased by the existing step: a ghost appearing at full -> full after PP_LENS_IN_S; a cut-scene at full -> 0 after OUT_S
    for (s = 0.0f, t = 0.0f, i = 0; i < 400 && s < 1.0f; ++i, t += 1.0f / 60.0f) s = PpLensStep(s, LnTarget(1, 1, 100.0f, 0), 1.0f / 60.0f);
    CHECK(fabsf(t - PP_LENS_IN_S) < 0.05f, "in over %.1f s (%.2f)", PP_LENS_IN_S, t);
    for (t = 0.0f, i = 0; i < 400 && s > 0.0f; ++i, t += 1.0f / 60.0f) s = PpLensStep(s, LnTarget(0, 1, 100.0f, 0), 1.0f / 60.0f);
    CHECK(fabsf(t - PP_LENS_OUT_S) < 0.05f && s == 0.0f, "a cut-scene at full: out over %.1f s (%.2f)", PP_LENS_OUT_S, t);
    // the breath: slow and small
    for (i = 0, mono = 1; i < 600; ++i) {
        const float b = LnBreath(i * 0.05f);
        if (b < 1.0f - LN_BREATH - 1e-5f || b > 1.0f + LN_BREATH + 1e-5f) mono = 0;
    }
    CHECK(mono && LN_BREATH <= 0.15f && LN_BREATH_S >= 4.0f, "the breath: +-%.0f %% over %.0f s", LN_BREATH * 100.0f, LN_BREATH_S);
    CHECK(fabsf(LnBreath(0.0f) - LnBreath(LN_BREATH_S)) < 1e-4f && LnBreath(nan) == 1.0f, "periodic; NaN time: 1");
}

static void TestProject(void)
{
    volatile float zero = 0.0f;
    const float nan = zero / zero, inf = 1.0f / zero;
    float h[4], u, v, k;
    int i, ok = 1;
    LnMap fb = { 1.0f / 256.0f, -2048.0f / 256.0f, -1.0f / 224.0f, 2048.0f / 224.0f, 0, 0, 1920, 1080, 1920, 1080 };  // GvScreen's fallback
    Hom(0.5f, 0.5f, 300.0f, h);
    CHECK(LnProject(h, &kMap, &u, &v, &k) && fabsf(u - 0.5f) < 1e-5f && fabsf(v - 0.5f) < 1e-5f && k == 1.0f, "on screen: its point, k 1");
    Hom(0.2f, 0.8f, 300.0f, h);
    CHECK(LnProject(h, &kMap, &u, &v, &k) && fabsf(u - 0.2f) < 1e-5f && fabsf(v - 0.8f) < 1e-5f && k == 1.0f, "on screen (%.3f %.3f)", u, v);
    Hom(0.01f, 0.99f, 300.0f, h);
    CHECK(LnProject(h, &kMap, &u, &v, &k) && fabsf(u - 0.01f) < 1e-5f && fabsf(v - 0.99f) < 1e-5f, "at the edge: unchanged");
    {   // GvScreen's fallback mapping: GS (2048, 2048) is the middle
        float g[4] = { 2048.0f * 50.0f, 2048.0f * 50.0f, 0.0f, 50.0f };
        CHECK(LnProject(g, &fb, &u, &v, &k) && fabsf(u - 0.5f) < 1e-4f && fabsf(v - 0.5f) < 1e-4f, "fallback mapping: GS 2048 = the middle");
        g[0] = (2048.0f + 256.0f) * 50.0f, g[1] = (2048.0f - 224.0f) * 50.0f;
        CHECK(LnProject(g, &fb, &u, &v, &k) && fabsf(u - 1.0f) < 1e-4f && fabsf(v - 0.0f) < 1e-4f, "fallback mapping: +256 / -224 = the top right");
    }
    // off screen: the nearest edge point, sliding to the middle
    Hom(-0.05f, 0.3f, 300.0f, h);
    CHECK(LnProject(h, &kMap, &u, &v, &k) && u > 0.0f && u < 0.06f && v > 0.3f && v < 0.33f && k < 1.0f && k > 0.95f,
          "just off the left: near the left edge (%.3f %.3f k %.2f)", u, v, k);
    Hom(-0.20f, 0.3f, 300.0f, h);
    CHECK(LnProject(h, &kMap, &u, &v, &k) && u > 0.06f && u < 0.5f && k > LN_OFF_K && k < 0.95f, "further off: sliding in (%.3f k %.2f)", u, k);
    Hom(-0.5f, 0.3f, 300.0f, h);
    CHECK(LnProject(h, &kMap, &u, &v, &k) && u == 0.5f && v == 0.5f && fabsf(k - LN_OFF_K) < 1e-6f, "far off: the middle, k %.2f", LN_OFF_K);
    Hom(1.3f, 1.9f, 300.0f, h);
    CHECK(LnProject(h, &kMap, &u, &v, &k) && u == 0.5f && v == 0.5f, "far off bottom right: the middle");
    {   // continuity across the edge: a point walking off the right side moves the centre smoothly
        float pu, lastU = -1.0f, jump = 0.0f;
        for (pu = 0.8f; pu < 1.6f; pu += 0.001f) {
            Hom(pu, 0.5f, 300.0f, h);
            LnProject(h, &kMap, &u, &v, &k);
            if (lastU >= 0.0f && fabsf(u - lastU) > jump) jump = fabsf(u - lastU);
            lastU = u;
        }
        CHECK(jump < 0.01f, "walking off the edge: no jump (largest step %.4f)", jump);
    }
    // behind the camera / on it: the middle
    h[0] = 100.0f, h[1] = 50.0f, h[2] = 0.0f, h[3] = 0.0f;
    CHECK(LnProject(h, &kMap, &u, &v, &k) && u == 0.5f && v == 0.5f && fabsf(k - LN_OFF_K) < 1e-6f, "w = 0: the middle");
    h[3] = -300.0f;
    CHECK(LnProject(h, &kMap, &u, &v, &k) && u == 0.5f && v == 0.5f, "w < 0 (behind): the middle");
    h[3] = LN_NEAR_W * 0.5f;
    CHECK(LnProject(h, &kMap, &u, &v, &k) && u == 0.5f && v == 0.5f, "w below the near plane: the middle");
    // not numbers: no ghost
    Hom(0.5f, 0.5f, 300.0f, h); h[0] = nan;
    CHECK(!LnProject(h, &kMap, &u, &v, &k), "NaN x: none");
    Hom(0.5f, 0.5f, 300.0f, h); h[3] = nan;
    CHECK(!LnProject(h, &kMap, &u, &v, &k), "NaN w: none");
    Hom(0.5f, 0.5f, 300.0f, h); h[1] = inf;
    CHECK(!LnProject(h, &kMap, &u, &v, &k), "infinite y: none");
    Hom(0.5f, 0.5f, 300.0f, h); h[3] = -inf;
    CHECK(!LnProject(h, &kMap, &u, &v, &k), "infinite w: none");
    Hom(0.5f, 0.5f, 300.0f, h); h[0] = 3e38f, h[3] = LN_NEAR_W;
    CHECK(LnProject(h, &kMap, &u, &v, &k) && u == 0.5f && v == 0.5f, "huge but finite (overflows): far off, the middle (%.3f)", u);
    {
        LnMap bad = kMap;
        bad.fw = 0.0f;
        Hom(0.5f, 0.5f, 300.0f, h);
        CHECK(!LnProject(h, &bad, &u, &v, &k), "no frame size: none");
    }
    for (i = 0; i < 200000; ++i) {  // anything finite: a centre inside the frame, k in LN_OFF_K..1
        int m;
        for (m = 0; m < 4; ++m) h[m] = ((float)rand() / RAND_MAX - 0.5f) * (m == 3 ? 4000.0f : 20000.0f);
        if (!LnProject(h, &kMap, &u, &v, &k) || !(u >= 0.0f && u <= 1.0f && v >= 0.0f && v <= 1.0f && k >= LN_OFF_K - 1e-6f && k <= 1.0f))
            ok = 0;
    }
    CHECK(ok, "200000 random points: the centre always inside, k in range");
    // the centre's ease
    u = 0.0f;
    for (i = 0; i < 60; ++i) u = LnEase(u, 1.0f, 1.0f / 60.0f);
    CHECK(u > 0.99f && u <= 1.0f, "the centre follows in about half a second (%.3f after 1 s)", u);
    CHECK(LnEase(nan, 0.3f, 0.016f) == 0.3f && LnEase(0.2f, 0.8f, 0.0f) == 0.2f && LnEase(0.2f, 0.8f, 5.0f) < 0.8f, "NaN: the target; no time: holds; a hitch: no jump");
}

static void TestWarp(void)
{
    const float asp[3] = { 4.0f / 3.0f, 16.0f / 9.0f, 32.0f / 9.0f };
    const float cen[6][2] = { { 0.5f, 0.5f }, { 0.0f, 0.0f }, { 1.0f, 1.0f }, { 0.95f, 0.5f }, { 0.5f, 0.02f }, { 0.3f, 0.7f } };
    int a, c, f, ch, i, j, inside = 1, fixed = 1, mono = 1, ident = 1, unclamped = 1;
    float worst = 0.0f;
    for (f = 0; f < PP_FILTERS; ++f)
        for (a = 0; a < 3; ++a)
            for (c = 0; c < 6; ++c) {
                const LnAmt am = LnAmounts(1.0f, 1.5f, 1.0f, LnLookFor(f));  // s = 1 at the breath's top
                for (ch = 0; ch < 3; ++ch) {
                    float ou, ov;
                    LnWarp(cen[c][0], cen[c][1], cen[c][0], cen[c][1], asp[a], am.bulge, am.split, ch, &ou, &ov);
                    if (fabsf(ou - cen[c][0]) > 1e-6f || fabsf(ov - cen[c][1]) > 1e-6f) fixed = 0;
                    for (j = 0; j <= LN_GY; ++j)
                        for (i = 0; i <= LN_GX; ++i) {
                            const float u = (float)i / LN_GX, v = (float)j / LN_GY;
                            const float dx = (u - cen[c][0]) * asp[a], dy = v - cen[c][1], x2 = (dx * dx + dy * dy) / (LN_RADIUS * LN_RADIUS);
                            float fr = x2 < 1.0f ? 1.0f - am.bulge * (1.0f - x2) * (1.0f - x2) : 1.0f, ru, rv;
                            fr *= 1.0f - am.split * (ch == 0 ? 1.0f : ch == 1 ? 0.5f : 0.0f);
                            ru = cen[c][0] + (u - cen[c][0]) * fr, rv = cen[c][1] + (v - cen[c][1]) * fr;  // before the clamp
                            if (!(ru >= -1e-6f && ru <= 1.0f + 1e-6f && rv >= -1e-6f && rv <= 1.0f + 1e-6f)) unclamped = 0;
                            LnWarp(u, v, cen[c][0], cen[c][1], asp[a], am.bulge, am.split, ch, &ou, &ov);
                            if (!(ou >= 0.0f && ou <= 1.0f && ov >= 0.0f && ov <= 1.0f)) inside = 0;
                            if (fabsf(ou - u) > worst) worst = fabsf(ou - u);
                            if (fabsf(ov - v) > worst) worst = fabsf(ov - v);
                        }
                }
            }
    CHECK(inside, "every mesh sample inside 0..1 at s = 1 (every filter, aspect, centre)");
    CHECK(unclamped, "inside even before the clamp (each sample between the point and the centre)");
    CHECK(fixed, "the centre stays");
    CHECK(worst < 0.25f, "the displacement is bounded (largest %.3f of the frame)", worst);
    // monotone along a ray (no fold), and outside the radius with no split: the frame as it is
    for (a = 0; a < 3; ++a) {
        const LnAmt am = LnAmounts(1.0f, 1.5f, 1.0f, LnLookFor(0));
        float last = -1.0f, r, ou, ov;
        for (r = 0.0f; r < 0.5f; r += 0.0005f) {
            LnWarp(0.5f + r / asp[a], 0.5f, 0.5f, 0.5f, asp[a], am.bulge, 0.0f, 1, &ou, &ov);
            if (!(ou > last)) mono = 0;
            last = ou;
        }
        LnWarp(0.5f + 1.2f * LN_RADIUS / asp[a], 0.5f, 0.5f, 0.5f, asp[a], am.bulge, 0.0f, 1, &ou, &ov);
        if (fabsf(ou - (0.5f + 1.2f * LN_RADIUS / asp[a])) > 1e-6f) ident = 0;
    }
    CHECK(mono, "monotone along a ray: no fold at the strongest bulge");
    CHECK(ident, "outside the radius (no split): unchanged");
    {   // the bulge magnifies the ghost: a point near the centre samples nearer still; the split: red in, blue out
        const LnAmt am = LnAmounts(1.0f, 0.0f, 1.0f, LnLookFor(0));
        float ru, rv, bu, bv;
        LnWarp(0.6f, 0.5f, 0.5f, 0.5f, 16.0f / 9.0f, am.bulge, am.split, 0, &ru, &rv);
        LnWarp(0.6f, 0.5f, 0.5f, 0.5f, 16.0f / 9.0f, am.bulge, am.split, 2, &bu, &bv);
        CHECK(ru < bu && bu < 0.6f, "magnified, red nearer the centre than blue (%.4f %.4f)", ru, bu);
        CHECK((1.0f / (1.0f - am.bulge)) > 1.3f, "at least 1.3x at the centre at full strength (%.2fx)", 1.0f / (1.0f - am.bulge));
    }
    {   // no lens at strength 0: identity everywhere
        const LnAmt am = LnAmounts(0.0f, 0.0f, 1.0f, LnLookFor(0));
        float ou, ov;
        LnWarp(0.13f, 0.77f, 0.4f, 0.6f, 16.0f / 9.0f, am.bulge, am.split, 0, &ou, &ov);
        CHECK(am.bulge == 0.0f && am.split == 0.0f && am.vigA == 0.0f && fabsf(ou - 0.13f) < 1e-6f && fabsf(ov - 0.77f) < 1e-6f, "s = 0: nothing");
    }
    {   // the amounts grow with s, are capped, and NaN inputs give nothing
        volatile float zero = 0.0f;
        const LnLook L = LnLookFor(0);
        LnAmt q = LnAmounts(0.25f, 0.0f, 1.0f, L), r = LnAmounts(0.5f, 0.0f, 1.0f, L), t = LnAmounts(1.0f, 0.0f, 1.0f, L), n;
        CHECK(q.bulge < r.bulge && r.bulge < t.bulge && q.split < r.split && r.split < t.split && q.vigA < r.vigA && r.vigA < t.vigA &&
              q.vigM < r.vigM && r.vigM < t.vigM, "0.25 < 0.5 < 1: bulge, split, vignette all grow");
        t = LnAmounts(50.0f, 1.5f, 9.0f, L);
        CHECK(t.bulge <= LN_BULGE_CAP && t.split <= LN_SPLIT && t.vigA <= LN_VIG_A, "capped");
        n = LnAmounts(zero / zero, 0.0f, zero / zero, L);
        CHECK(n.bulge == 0.0f && n.split == 0.0f && n.vigA == 0.0f, "NaN: nothing");
        r = LnAmounts(1.0f, 0.0f, LN_OFF_K, L);
        CHECK(fabsf(r.bulge - LN_OFF_K * LnAmounts(1.0f, 0.0f, 1.0f, L).bulge) < 1e-6f && r.split == LN_SPLIT, "off screen: less bulge, the split stays");
    }
}

static void TestLooks(void)
{
    int f;
    LnLook L;
    for (f = 0; f < PP_FILTERS; ++f) {
        L = LnLookFor(f);
        if (f == LN_F_NV || f == LN_F_NVMONO || f == LN_F_IR)  // v3.81 E1: Infrared Vision = Night Vision's split
            CHECK(L.bulge == 1.0f && L.split == 0.5f && L.vig == 1.0f, "Night Vision / Mono / Infrared (%d): bulge + vignette, half the split", f);
        else if (f == LN_F_THERMAL)
            CHECK(L.bulge == 1.0f && L.split == 0.0f && L.vig == 1.0f, "Thermal: bulge + vignette, no split");
        else if (f == LN_F_GHOST)
            CHECK(L.bulge == 1.0f && L.split == 0.0f && L.vig == 0.0f, "Spirit Vision: the bulge only");
        else
            CHECK(L.bulge == 1.0f && L.split == 1.0f && L.vig == 1.0f, "filter %d: the whole lens", f);
        CHECK(PpWith(kPpLensWith, f), "D14: the lens under every filter (%d), Spirit Vision included", f);
    }
    L = LnLookFor(-1);
    CHECK(L.bulge == 1.0f && L.split == 1.0f, "an unknown filter: the plain lens");
    // the vignette: none at s = 0, the middle untouched, tighter and darker with s
    {
        const LnLook N = LnLookFor(0);
        float s, lastC = 2.0f, lastR = 2.0f;
        int tight = 1;
        CHECK(LnVigAt(0.02f, 0.02f, LnAmounts(0.0f, 0.0f, 1.0f, N).vigA, LnAmounts(0.0f, 0.0f, 1.0f, N).vigM) == 1.0f, "s = 0: no vignette");
        for (s = 0.25f; s <= 1.0f; s += 0.25f) {
            const LnAmt a = LnAmounts(s, 0.0f, 1.0f, N);
            const float mid = LnVigAt(0.5f, 0.5f, a.vigA, a.vigM), corner = LnVigAt(0.03f, 0.03f, a.vigA, a.vigM),
                        ring = LnVigAt(0.5f, 0.12f, a.vigA, a.vigM);
            if (!(mid == 1.0f && corner < lastC && ring <= lastR)) tight = 0;
            lastC = corner, lastR = ring;
        }
        CHECK(tight, "the vignette tightens and darkens with s, the middle stays");
        CHECK(lastC < 0.4f && lastR < 0.95f, "at full: dark corners (%.2f), the ring reaches in (%.2f)", lastC, lastR);
        CHECK(LnVigAt(0.03f, 0.03f, LnAmounts(1.0f, 0.0f, 1.0f, LnLookFor(LN_F_GHOST)).vigA, 1.2f) == 1.0f, "Spirit Vision: no vignette");
    }
}

static void TestPreview(void)
{
    float t, smin = 2.0f, smax = -1.0f;
    int same = 1, i;
    for (i = 0; i <= 1600; ++i) {
        t = (float)i * 0.01f;
        if (LnPreviewS(t) != LnCurve(LnPreviewDist(t))) same = 0;
        if (LnPreviewS(t) < smin) smin = LnPreviewS(t);
        if (LnPreviewS(t) > smax) smax = LnPreviewS(t);
    }
    CHECK(same, "the preview's strength is the in-game curve of its distance");
    CHECK(smin == 0.0f && smax == 1.0f, "the cycle runs none .. full (%.2f .. %.2f)", smin, smax);
    CHECK(LnPreviewDist(0.0f) >= LN_FAR && LnPreviewDist(0.5f * LN_PV_S) <= LN_NEAR && fabsf(LnPreviewDist(LN_PV_S) - LnPreviewDist(0.0f)) < 1.0f,
          "far -> near -> far over %.0f s", LN_PV_S);
    CHECK(LN_PV_U > 0.0f && LN_PV_U < 1.0f && LN_PV_V > 0.0f && LN_PV_V < 1.0f, "the preview's centre inside the picture");
}

static void TestRoom(void)
{
    LnRoom r;
    memset(&r, 0, sizeof r);
    LnRoomAdd(&r, 0.2f, 0.0f, 0.0f, -1.0f);
    CHECK(r.minD < 0.0f && r.ghostS == 0.0f && r.shown == 0.0f, "no ghost: the nearest stays none");
    LnRoomAdd(&r, 0.2f, 0.7f, 0.3f, 900.0f);
    LnRoomAdd(&r, 0.2f, 1.0f, 0.8f, 250.0f);
    LnRoomAdd(&r, 0.2f, 0.2f, 0.6f, 1300.0f);
    CHECK(r.minD == 250.0f && fabsf(r.ghostS - 0.6f) < 1e-5f && fabsf(r.maxS - 0.8f) < 1e-6f && fabsf(r.shown - 0.6f) < 1e-5f &&
          fabsf(r.secs - 0.8f) < 1e-5f, "the tally: nearest 250, a ghost 0.6 s, at most 80 %%");
    LnRoomAdd(&r, 9.0f, 0.0f, 0.0f, -1.0f);
    CHECK(fabsf(r.secs - 1.05f) < 1e-5f, "a hitch counts at most 0.25 s");
}

// ---------------------------------------------------------------- the still renderer (tools\lens_stills.py)
static unsigned char *g_img;
static int g_w, g_h;
static float Fetch(int x, int y, int c)
{
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= g_w) x = g_w - 1;
    if (y >= g_h) y = g_h - 1;
    return g_img[(y * g_w + x) * 3 + c] / 255.0f;
}
static float Bilinear(float u, float v, int c)  // D3D: texel k's centre at (k + 0.5) / n, CLAMP
{
    const float x = u * g_w - 0.5f, y = v * g_h - 0.5f;
    const int x0 = (int)floorf(x), y0 = (int)floorf(y);
    const float fx = x - x0, fy = y - y0;
    return (Fetch(x0, y0, c) * (1 - fx) + Fetch(x0 + 1, y0, c) * fx) * (1 - fy) + (Fetch(x0, y0 + 1, c) * (1 - fx) + Fetch(x0 + 1, y0 + 1, c) * fx) * fy;
}
static unsigned char g_vig[256 * 256];
static float VigSample(float u, float v)  // the FXX_VIG texture as FxTexel / FxGrey store it (byte = sat(f / 2) x 255), bilinear CLAMP
{
    const float x = u * 256.0f - 0.5f, y = v * 256.0f - 0.5f;
    int x0 = (int)floorf(x), y0 = (int)floorf(y), xi[2], yi[2], k;
    const float fx = x - x0, fy = y - y0;
    for (k = 0; k < 2; ++k) {
        xi[k] = x0 + k < 0 ? 0 : x0 + k > 255 ? 255 : x0 + k;
        yi[k] = y0 + k < 0 ? 0 : y0 + k > 255 ? 255 : y0 + k;
    }
    return ((g_vig[yi[0] * 256 + xi[0]] * (1 - fx) + g_vig[yi[0] * 256 + xi[1]] * fx) * (1 - fy) +
            (g_vig[yi[1] * 256 + xi[0]] * (1 - fx) + g_vig[yi[1] * 256 + xi[1]] * fx) * fy) / 255.0f;
}
static int Render(int argc, char **argv)
{
    static float vu[LN_GY + 1][LN_GX + 1][3][2];
    FILE *fi, *fo;
    unsigned char *out;
    float s, pu, pv, h[4], cu, cv, koff, aspect;
    int filter, x, y, i, j, c;
    LnAmt am;
    if (argc < 10) return 2;
    g_w = atoi(argv[3]), g_h = atoi(argv[4]);
    s = (float)atof(argv[6]), pu = (float)atof(argv[7]), pv = (float)atof(argv[8]), filter = atoi(argv[9]);
    if (g_w < 16 || g_h < 16 || g_w > 8192 || g_h > 8192) return 2;
    g_img = (unsigned char *)malloc((size_t)g_w * g_h * 3), out = (unsigned char *)malloc((size_t)g_w * g_h * 3);
    if (!g_img || !out || !(fi = fopen(argv[2], "rb"))) return 3;
    if (fread(g_img, 3, (size_t)g_w * g_h, fi) != (size_t)g_w * g_h) return 3;
    fclose(fi);
    Hom(pu, pv, 300.0f, h);
    if (!LnProject(h, &kMap, &cu, &cv, &koff)) cu = cv = 0.5f, koff = LN_OFF_K;
    aspect = (float)g_w / (float)g_h;
    am = LnAmounts(s, 0.0f, koff, LnLookFor(filter));  // t = 0: the breath's middle
    for (y = 0; y < 256; ++y)
        for (x = 0; x < 256; ++x) {
            const float a = (x + 0.5f) / 128.0f - 1.0f, b = (y + 0.5f) / 128.0f - 1.0f;
            const float f = LnVigTex(sqrtf(a * a + b * b));
            g_vig[y * 256 + x] = (unsigned char)(PpSat(f * 0.5f) * 255.0f + 0.5f);
        }
    for (j = 0; j <= LN_GY; ++j)
        for (i = 0; i <= LN_GX; ++i)
            for (c = 0; c < 3; ++c) LnWarp((float)i / LN_GX, (float)j / LN_GY, cu, cv, aspect, am.bulge, am.split, c, &vu[j][i][c][0], &vu[j][i][c][1]);
    {
        const float al = (float)(int)(PpSat(am.vigA) * 255.0f + 0.5f) / 255.0f, lo = 0.5f - 0.5f * am.vigM;
        for (y = 0; y < g_h; ++y)
            for (x = 0; x < g_w; ++x) {
                const float u = (x + 0.5f) / g_w, v = (y + 0.5f) / g_h, gu = u * LN_GX, gv = v * LN_GY;
                int ci = (int)gu, cj = (int)gv;
                float a, b, vg;
                if (ci >= LN_GX) ci = LN_GX - 1;
                if (cj >= LN_GY) cj = LN_GY - 1;
                a = gu - ci, b = gv - cj;
                vg = am.vigA >= 0.004f ? 2.0f * (VigSample(lo + u * am.vigM, lo + v * am.vigM) * al + 0.5f * (1.0f - al)) : 1.0f;
                for (c = 0; c < 3; ++c) {
                    float su, sv, r;
                    int k;
                    for (k = 0; k < 2; ++k) {  // the strip's two triangles: (i,j) (i,j+1) (i+1,j) | (i,j+1) (i+1,j) (i+1,j+1)
                        const float v0 = vu[cj][ci][c][k], v1 = vu[cj + 1][ci][c][k], v2 = vu[cj][ci + 1][c][k], v3 = vu[cj + 1][ci + 1][c][k];
                        const float t = a + b <= 1.0f ? v0 + a * (v2 - v0) + b * (v1 - v0) : v3 + (1 - a) * (v1 - v3) + (1 - b) * (v2 - v3);
                        if (k == 0) su = t; else sv = t;
                    }
                    r = Bilinear(su, sv, c);
                    r = (float)(int)(PpSat(r) * 255.0f + 0.5f) / 255.0f;  // the lens' 8-bit target, then the overlay
                    out[(y * g_w + x) * 3 + c] = (unsigned char)(PpSat(r * vg) * 255.0f + 0.5f);
                }
            }
    }
    if (!(fo = fopen(argv[5], "wb"))) return 3;
    fwrite(out, 3, (size_t)g_w * g_h, fo);
    fclose(fo);
    printf("rendered s %.2f centre %.3f %.3f (raw %.3f %.3f) k %.2f filter %d: bulge %.3f split %.4f vignette %.2f x %.2f\n", s, cu, cv, pu, pv,
           koff, filter, am.bulge, am.split, am.vigA, am.vigM);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "render")) return Render(argc, argv);
    TestCurve();
    TestProject();
    TestWarp();
    TestLooks();
    TestPreview();
    TestRoom();
    printf("lens_sim_test: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
