// v3.77.0: tests src\oldfilm_sim.h (Old Film's slow brightness drift): range, per-tick step, sign changes, determinism, Ultra bound.
// Build: test\build_oldfilm_test.cmd
#include <stdio.h>
#include <math.h>
#include "..\src\oldfilm_sim.h"
static int fails, checks;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

// the same hash as screenfx.inc's FxHash / FxRnd (a copy: the test must not include the 1 MB translation unit)
static unsigned long Hash(unsigned long a)
{
    a ^= a >> 16; a *= 0x7feb352dul; a ^= a >> 15; a *= 0x846ca68bul; a ^= a >> 16;
    return a & 0xFFFFFFFFul;
}
static float Rnd(unsigned long a) { return (float)(Hash(a) & 0xFFFFFF) / 16777216.0f; }

int main(void)
{
    const float hz = 1.2f, amp = 0.006f;
    unsigned long t, n = 30ul * 600ul;   // 10 minutes of ticks
    float mn = 9, mx = -9, maxStep = 0, prev = OfDrift(0, hz, Rnd), v;
    int signs = 0, signsMax = 0;
    for (t = 1; t <= n; ++t) {
        v = OfDrift(t, hz, Rnd);
        if (v < mn) mn = v;
        if (v > mx) mx = v;
        if (fabsf(v - prev) > maxStep) maxStep = fabsf(v - prev);
        if ((v < 0) != (prev < 0)) ++signs;
        if (t % 30 == 0) { if (signs > signsMax) signsMax = signs; signs = 0; }   // sign changes per second
        prev = v;
    }
    CHECK(mn >= -1.0f && mx <= 1.0f);
    CHECK(mx - mn > 0.5f);                    // it does move
    CHECK(maxStep < 0.12f);                   // per tick, in -1..1 (smoothstep slope <= 1.5 x 2 x hz / 30 = 0.12)
    CHECK(maxStep * amp < 0.001f);            // absolute: below 0.001 (0.25 level of 255) per tick at High
    CHECK(signsMax <= 3);                     // a few sign changes a second at most, never a 30 Hz flip
    CHECK(OfDrift(12345, hz, Rnd) == OfDrift(12345, hz, Rnd));   // deterministic: a pure function of the tick
    CHECK(amp * 1.35f * 2.0f < 0.02f);        // Ultra (x1.35) peak to peak stays under 2 %
    printf("oldfilm: %d checks, %d fails (range %.3f..%.3f, max step %.4f, max sign changes/s %d)\n", checks, fails, mn, mx, maxStep, signsMax);
    return fails ? 1 : 0;
}
