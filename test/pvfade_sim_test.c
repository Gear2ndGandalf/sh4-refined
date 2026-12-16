// v3.72 PVF: native test of src\pvfade_sim.h (the Effects page's picture fade: screenfx.inc FxBackdropC / FxBackdropLate).
// Build and run: build_pvfade_test.cmd
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <math.h>
#include "../src/pvfade_sim.h"

static int g_n, g_fail;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// frames of dt seconds until the fade settles (a at 0 or 1 with shown == want, or none); -1 = never in 1000
static int Run(PvFade *f, int want, int mode, float dt, float dur, float *maxStep)
{
    int k;
    float last = f->a;
    if (maxStep) *maxStep = 0.0f;
    for (k = 1; k <= 1000; ++k) {
        PvFadeStep(f, want, mode, dt, dur);
        if (maxStep && f->shown >= 0 && fabsf(f->a - last) > *maxStep) *maxStep = fabsf(f->a - last);
        last = f->a;
        if (want >= 0 ? (f->shown == want && f->a >= 1.0f) : (f->shown < 0 && f->a <= 0.0f)) return k;
    }
    return -1;
}

int main(void)
{
    PvFade f;
    float ms;
    int n60, n180, n30, k;
    // the fade-in takes the same real time at any frame rate (0.25 s: 15 frames at 60, 45 at 180, 8 at 30)
    PvFadeReset(&f);
    n60 = Run(&f, 4, 1, 1.0f / 60.0f, 0.25f, &ms);
    CHECK(n60 >= 15 && n60 <= 16 && ms <= 1.0f / 15.0f + 1e-4f, "in at 60 fps: %d frames, step %.3f", n60, ms);
    PvFadeReset(&f);
    n180 = Run(&f, 4, 1, 1.0f / 180.0f, 0.25f, NULL);
    CHECK(n180 >= 45 && n180 <= 46, "in at 180 fps: %d frames", n180);
    PvFadeReset(&f);
    n30 = Run(&f, 4, 1, 1.0f / 30.0f, 0.25f, NULL);
    CHECK(n30 >= 8 && n30 <= 9, "in at 30 fps: %d frames", n30);
    CHECK(PvFadeFull(&f, 4) && !PvFadeFull(&f, 0), "full: the picture asked for, at 1");
    // the first frame of a fade-in is transparent: never a pop
    PvFadeReset(&f);
    PvFadeStep(&f, 4, 1, 1.0f / 60.0f, 0.25f);
    CHECK(f.shown == 4 && f.a > 0.0f && f.a < 0.1f && !PvFadeFull(&f, 4), "in: the first frame %.3f", f.a);
    // out (the page left): it fades from 1 to 0 and then shows nothing
    PvFadeReset(&f);
    Run(&f, 4, 1, 1.0f / 60.0f, 0.25f, NULL);
    PvFadeStep(&f, PVF_NONE, 1, 1.0f / 60.0f, 0.25f);
    CHECK(f.shown == 4 && f.a < 1.0f && f.a > 0.9f, "out: the old picture still shown, fading (%.3f)", f.a);
    k = Run(&f, PVF_NONE, 1, 1.0f / 60.0f, 0.25f, NULL);
    CHECK(k >= 14 && k <= 15 && f.shown == PVF_NONE && f.a == 0.0f, "out: %d frames", k);
    // Stock -> Live: out, then in, the old picture kept (with its mode) while it fades
    PvFadeReset(&f);
    Run(&f, 4, 1, 1.0f / 60.0f, 0.25f, NULL);
    for (k = 0; k < 5; ++k) {
        PvFadeStep(&f, 0, 2, 1.0f / 60.0f, 0.25f);
        CHECK(f.shown == 4 && f.mode == 1 && f.a < 1.0f, "Stock -> Live: frame %d still Stock's picture (mode %d, a %.3f)", k, f.mode, f.a);
    }
    k = Run(&f, 0, 2, 1.0f / 60.0f, 0.25f, NULL);
    CHECK(k >= 20 && k <= 28 && f.shown == 0 && f.mode == 2 && f.a == 1.0f, "Stock -> Live: then Live's picture in (%d frames)", k);
    // a change back halfway: the old picture fades on out, then the new one in (never two at once, never a jump up)
    PvFadeReset(&f);
    Run(&f, 4, 1, 1.0f / 60.0f, 0.25f, NULL);
    for (k = 0; k < 6; ++k) PvFadeStep(&f, PVF_NONE, 3, 1.0f / 60.0f, 0.25f);
    {
        const float before = f.a;
        PvFadeStep(&f, 4, 1, 1.0f / 60.0f, 0.25f);
        CHECK(f.shown == 4 && f.a > before, "back to the same picture halfway: it fades in again from %.3f (%.3f)", before, f.a);
    }
    // the same picture by another Preview value: no fade (Live without a pause shows the stock picture)
    PvFadeReset(&f);
    Run(&f, 4, 1, 1.0f / 60.0f, 0.25f, NULL);
    PvFadeStep(&f, 4, 2, 1.0f / 60.0f, 0.25f);
    CHECK(f.shown == 4 && f.a == 1.0f && f.mode == 2, "same picture, another value: no fade");
    // a hitch counts as PVF_DT_MAX
    PvFadeReset(&f);
    PvFadeStep(&f, 4, 1, 5.0f, 0.25f);
    CHECK(f.a > 0.39f && f.a < 0.41f, "a 5 s hitch: %.3f (0.1 s)", f.a);
    PvFadeStep(&f, 4, 1, -1.0f, 0.25f);
    CHECK(f.a > 0.39f && f.a < 0.41f, "a negative dt: nothing");
    // PreviewFade 0: v3.71's pop (in and out at once)
    PvFadeReset(&f);
    PvFadeStep(&f, 4, 1, 1.0f / 60.0f, 0.0f);
    CHECK(PvFadeFull(&f, 4), "PreviewFade 0: in at once");
    PvFadeStep(&f, PVF_NONE, 1, 1.0f / 60.0f, 0.0f);
    CHECK(f.shown == PVF_NONE && f.a == 0.0f, "PreviewFade 0: out at once");
    PvFadeStep(&f, 0, 2, 1.0f / 60.0f, 0.0f);
    PvFadeStep(&f, 4, 1, 1.0f / 60.0f, 0.0f);
    CHECK(PvFadeFull(&f, 4), "PreviewFade 0: a change at once");
    // nothing asked, nothing shown
    PvFadeReset(&f);
    PvFadeStep(&f, PVF_NONE, 0, 1.0f / 60.0f, 0.25f);
    CHECK(f.shown == PVF_NONE && f.a == 0.0f, "none: none");
    // v3.77 SW377: a Preview value switch is instant; a fresh visit fades in; the same value with another picture fades; leaving fades
    PvFadeReset(&f);
    CHECK(f.lastMode == -1 && !PvFadeValueSwitch(&f, 4, 1) && f.shown == PVF_NONE, "switch: a fresh page visit is no switch (the fade-in from 0)");
    Run(&f, 4, 1, 1.0f / 60.0f, 0.25f, NULL);
    CHECK(PvFadeFull(&f, 4) && !PvFadeValueSwitch(&f, 4, 1), "switch: the same value, same picture: nothing");
    CHECK(!PvFadeValueSwitch(&f, 0, 1) && f.shown == 4, "switch: the same value, another picture (a pause under Live): no pop, v3.72 fade");
    PvFadeStep(&f, 0, 1, 1.0f / 60.0f, 0.25f);
    CHECK(f.shown == 4 && f.a < 1.0f, "switch: that picture still fades out first");
    PvFadeReset(&f);
    PvFadeValueSwitch(&f, 4, 1);
    Run(&f, 4, 1, 1.0f / 60.0f, 0.25f, NULL);
    CHECK(PvFadeValueSwitch(&f, 0, 2) && f.shown == 0 && f.mode == 2 && f.a == 1.0f && PvFadeFull(&f, 0), "switch: Stock -> Live: the new picture at once");
    CHECK(PvFadeValueSwitch(&f, PVF_NONE, 0) && f.shown == PVF_NONE && f.a == 0.0f, "switch: picture -> Off: none at once");
    CHECK(PvFadeValueSwitch(&f, 4, 1) && PvFadeFull(&f, 4), "switch: Off -> picture: in at once (no fade-in from 0)");
    PvFadeValueSwitch(&f, 4, 1);
    PvFadeStep(&f, 4, 1, 1.0f / 60.0f, 0.25f);
    PvFadeStep(&f, PVF_NONE, 1, 1.0f / 60.0f, 0.25f);
    CHECK(f.shown == 4 && f.a < 1.0f && f.a > 0.9f, "switch: leaving the page after a switch still fades out (%.3f)", f.a);
    PvFadeValueSwitch(&f, 4, 1);  // (a switched picture was caught mid-fade: the new one is full at once)
    f.a = 0.4f;
    CHECK(PvFadeValueSwitch(&f, 0, 2) && f.a == 1.0f, "switch: a half-faded picture is replaced at full alpha");
    PvFadeReset(&f);
    PvFadeValueSwitch(&f, 4, 1);
    PvFadeStep(&f, 4, 1, 1.0f / 60.0f, 0.0f);
    CHECK(PvFadeValueSwitch(&f, 0, 2) && PvFadeFull(&f, 0), "switch: PreviewFade 0 too");
    // the diffuse and the ini value
    CHECK(PvFadeDiffuse(1.0f) == 0xFFFFFFFFul && PvFadeDiffuse(0.0f) == 0x00FFFFFFul && PvFadeDiffuse(0.5f) == 0x80FFFFFFul &&
          PvFadeDiffuse(-3.0f) == 0x00FFFFFFul && PvFadeDiffuse(7.0f) == 0xFFFFFFFFul, "diffuse");
    CHECK(PvFadeDur(250) == 0.25f && PvFadeDur(0) == 0.0f && PvFadeDur(-1) == 0.25f && PvFadeDur(99999) == 2.0f, "PreviewFade ms");
    printf("pvfade_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
