// v3.81 V1: native test of src\veil_sim.h (test\build_veil_test.cmd): the lens veil's pure part. The target's hysteresis
// (no chatter in 1100 .. 1300, monotone, 1 at 450, bounds, NaN far), the ease (in 0.8 s, out 1.5 s, 0.2 s within 250, the same
// at 30 / 60 / 144 fps, no overshoot, a hitch capped), the flicker (bounded, steady at 0.8 and above, at most 6 changes a
// second, deterministic, per ghost), the composition with Fade In's FiTransparency (opaque shares multiply), the draw modes
// (skip / stock / see-through, a FOREIGN look on / off at half, 0x45C880's 1/128 step) and the veiled types.
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>
#include "../src/fadein_sim.h"
#include "../src/veil_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static float Ease(float from, float target, float d, double fps, double *took)  // seconds until it reaches target
{
    float v = from;
    double t = 0.0;
    const float dt = (float)(1.0 / fps);
    while (v != target && t < 10.0) v = LvStep(v, target, dt, d), t += dt;
    *took = t;
    return v;
}

int main(void)
{
    int in = 0, i, k;
    float d, prev, v;
    double took;
    const double fpsList[3] = { 30.0, 60.0, 144.0 };

    // ---- the target: hysteresis and shape
    CHECK(LvTarget(1500.0f, &in) == 0.0f && !in, "far: unseen");
    CHECK(LvTarget(1150.0f, &in) == 0.0f && !in, "1150 from outside: not yet");
    CHECK(LvTarget(1099.0f, &in) > 0.0f && in, "1099: the reveal starts");
    for (k = 0; k < 20; ++k) {  // back and forth inside the band: no chatter
        LvTarget(1290.0f, &in);
        CHECK(in, "1290 after the reveal: still inside (%d)", k);
        LvTarget(1110.0f, &in);
        CHECK(in, "1110: inside (%d)", k);
    }
    CHECK(LvTarget(1301.0f, &in) == 0.0f && !in, "1301: hidden again");
    for (k = 0; k < 20; ++k) {
        LvTarget(1110.0f + 180.0f * (k & 1), &in);
        CHECK(!in, "outside, wandering 1110 .. 1290: stays hidden (%d)", k);
    }
    in = 1, prev = 2.0f;
    for (d = 0.0f; d <= 1300.0f; d += 5.0f) {  // monotone, bounded, 1 at <= 450
        v = LvTarget(d, &in);
        CHECK(v >= 0.0f && v <= 1.0f, "bounds at %.0f: %f", d, v);
        CHECK(v <= prev + 1e-6f, "monotone at %.0f: %f > %f", d, v, prev);
        if (d <= LV_FULL) CHECK(v == 1.0f, "full at %.0f: %f", d, v);
        prev = v;
    }
    in = 0;
    CHECK(LvTarget(1099.0f, &in) < 0.2f, "the first reveal step is small: %f", LvTarget(1099.0f, &in));
    in = 1;
    CHECK(LvTarget(sqrtf(-1.0f), &in) == 0.0f && !in, "NaN distance: far");

    // ---- the ease
    for (i = 0; i < 3; ++i) {
        v = Ease(0.0f, 1.0f, 800.0f, fpsList[i], &took);
        CHECK(v == 1.0f && fabs(took - LV_IN_S) <= 1.0 / fpsList[i] + 1e-4, "in at %.0f fps: %.3f s", fpsList[i], took);
        v = Ease(1.0f, 0.0f, 1500.0f, fpsList[i], &took);
        CHECK(v == 0.0f && fabs(took - LV_OUT_S) <= 1.0 / fpsList[i] + 1e-4, "out at %.0f fps: %.3f s", fpsList[i], took);
        v = Ease(0.0f, 1.0f, 200.0f, fpsList[i], &took);
        CHECK(v == 1.0f && fabs(took - LV_NEAR_S) <= 1.0 / fpsList[i] + 1e-4, "near at %.0f fps: %.3f s", fpsList[i], took);
    }
    CHECK(LvStep(0.5f, 0.6f, 1.0f / 60.0f, 800.0f) <= 0.6f && LvStep(0.5f, 0.4f, 1.0f, 800.0f) == 0.4f, "no overshoot");
    CHECK(LvStep(0.0f, 1.0f, 5.0f, 800.0f) <= 0.25f / LV_IN_S + 1e-6f, "a hitch moves at most a quarter second");
    CHECK(LvStep(0.3f, 1.0f, 0.0f, 800.0f) == 0.3f && LvStep(0.3f, 1.0f, -1.0f, 800.0f) == 0.3f, "dt <= 0: no step (pause)");
    CHECK(LvStep(-1.0f, 2.0f, 0.01f, 800.0f) >= 0.0f && LvStep(3.0f, 2.0f, 0.01f, 800.0f) <= 1.0f, "bounds of the step");

    // ---- the flicker
    {
        const float bases[6] = { 0.0f, 0.05f, 0.3f, 0.6f, 0.8f, 1.0f };
        int b, dims;
        for (b = 0; b < 6; ++b) {
            float last = -1.0f;
            int changes = 0, maxPerSec = 0, inSec = 0, sec = 0;
            dims = 0;
            for (k = 0; k < 2400; ++k) {  // 10 s at 240 fps
                const double t = k / 240.0;
                const float f = LvFlicker(0x1234u, t, bases[b]);
                CHECK(f >= 0.0f && f <= bases[b] + 1e-6f, "flicker bounds %f at base %f", f, bases[b]);
                if (f < bases[b]) ++dims;
                if ((int)t != sec) { if (inSec > maxPerSec) maxPerSec = inSec; inSec = 0, sec = (int)t; }
                if (last >= 0.0f && f != last) ++changes, ++inSec;
                last = f;
                CHECK(f == LvFlicker(0x1234u, t, bases[b]), "deterministic");
            }
            if (inSec > maxPerSec) maxPerSec = inSec;
            CHECK(maxPerSec <= (int)LV_FLICK_HZ, "at most %.0f changes a second at base %f: %d", LV_FLICK_HZ, bases[b], maxPerSec);
            if (bases[b] <= 0.0f || bases[b] >= LV_STEADY) CHECK(changes == 0 && dims == 0, "steady at base %f", bases[b]);
            if (bases[b] == 0.3f) CHECK(dims > 100 && dims < 1600, "base 0.3 flickers: %d dim frames of 2400", dims);
        }
        dims = 0;
        for (k = 0; k < 60; ++k) dims += LvFlicker(1u, k / 6.0, 0.3f) != LvFlicker(2u, k / 6.0, 0.3f);
        CHECK(dims > 5, "two ghosts flicker apart: %d slots differ", dims);
        CHECK(LvFlicker(5u, -3.0, 0.5f) >= 0.0f && LvFlicker(5u, 1e7, 0.5f) <= 0.5f, "odd clocks stay bounded");
    }

    // ---- the composition with Fade In (opaque shares multiply)
    for (i = 0; i <= 10; ++i)
        for (k = 0; k <= 10; ++k) {
            const float frac = i / 10.0f, vis = k / 10.0f, own = 0.3f;
            const float t = LvCompose(FiTransparency(frac, own), vis);
            CHECK(fabsf((1.0f - t) - (1.0f - own) * frac * vis) < 1e-5f, "composed share at frac %.1f vis %.1f: %f", frac, vis, t);
            CHECK(t >= 0.0f && t <= 1.0f, "composed bounds");
        }
    CHECK(LvCompose(0.4f, 1.0f) == 0.4f && LvCompose(0.4f, 0.0f) == 1.0f, "vis 1 = Fade In alone (v3.80); vis 0 = nothing");

    // ---- the draw modes
    {
        float t;
        CHECK(LvDrawMode(0.0f, FI_PD_PLAIN, 0.0f, &t) == LV_D_SKIP, "vis 0: skip");
        CHECK(LvDrawMode(1.0f, FI_PD_PLAIN, 0.0f, &t) == LV_D_STOCK, "vis 1: the game's draw");
        CHECK(LvDrawMode(0.4f, FI_PD_PLAIN, 0.0f, &t) == LV_D_SEE && fabsf(t - 0.6f) < 1e-6f, "vis 0.4: see-through 0.6 (%f)", t);
        CHECK(LvDrawMode(0.5f, FI_PD_OWNFADE, 0.5f, &t) == LV_D_SEE && fabsf(t - 0.75f) < 1e-6f, "own fade x veil: %f", t);
        CHECK(LvDrawMode(1.0f, FI_PD_OWNFADE, 0.5f, &t) == LV_D_STOCK, "vis 1 with own fade: the game's own fade");
        CHECK(LvDrawMode(0.5f, FI_PD_OWNFADE, 1.0f, &t) == LV_D_SKIP, "fully in its wall: nothing");
        CHECK(LvDrawMode(0.49f, FI_PD_FOREIGN, 0.0f, &t) == LV_D_SKIP && LvDrawMode(0.5f, FI_PD_FOREIGN, 0.0f, &t) == LV_D_STOCK,
              "a FOREIGN look: on / off at half");
        CHECK(LvDrawMode(0.999f, FI_PD_PLAIN, 0.0f, &t) == LV_D_STOCK, "below 0x45C880's step: the plain draw");
        for (k = 1; k < 1000; ++k) {
            const int m = LvDrawMode(k / 1000.0f, FI_PD_PLAIN, 0.0f, &t);
            CHECK(m != LV_D_SEE || (t > 0.0f && t < 1.0f), "see-through t in (0, 1) at %d: %f", k, t);
        }
        CHECK(LvHalfShown(0.5f) && !LvHalfShown(0.49f), "shadow / flames at half");
    }

    // ---- the veiled types
    for (k = 0; k <= 0x12; ++k) CHECK(LvVeiledType(k) == (k >= 0x0B && k <= 0x0F), "type %02X", k);
    CHECK(FI_PD_PLAIN == 0 && FI_PD_OWNFADE == 1 && FI_PD_FOREIGN == 2, "veil_sim.h's pd numbers are fadein_sim.h's");

    printf("veil_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
