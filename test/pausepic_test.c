// v3.62 DS362: native test of src\pausepic_sim.h (test\build_pausepic_test.cmd): the shape test, the fill UVs (the same
// formula as screenfx.inc FxDrawPic), the decision, and the user's 2026-11-28 sequence (a 16:9 pause, 32:9 chosen in its
// Options, the captures inside that pause, the 21:9 round trip).
#include <stdio.h>
#include <math.h>
#include "../src/pausepic_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static int Near(float a, float b) { return fabs(a - b) < 1e-4; }

int main(void)
{
    float u0, v0, u1, v1;
    int pw = 0, ph = 0;
    CHECK(PpicSameShape(1024, 768, 2048, 1536) && PpicSameShape(1280, 960, 640, 480), "4:3 sizes");
    CHECK(PpicSameShape(2560, 1440, 1920, 1080) && !PpicSameShape(2560, 1440, 5120, 1440), "16:9 vs 32:9");
    CHECK(!PpicSameShape(3840, 1600, 5120, 1440) && !PpicSameShape(2560, 1600, 2560, 1440), "21:9 / 16:10 vs others");
    CHECK(PpicSameShape(2560, 1080, 3440, 1440) == 0 && PpicSameShape(3840, 1600, 2560, 1067), "2560x1080 (2.37) vs 3440x1440 (2.39): 0.8 %% apart");
    CHECK(PpicSameShape(0, 0, 5120, 1440) && PpicSameShape(5120, 1440, 0, 0), "unknown: alike (the game's draw)");
    PpicFillUV(5120, 1440, 2560, 1440, &u0, &v0, &u1, &v1);
    CHECK(Near(u0, 0) && Near(u1, 1) && Near(v0, 0.25f) && Near(v1, 0.75f), "16:9 on 32:9: the middle half of its height (%g %g)", v0, v1);
    PpicFillUV(2560, 1440, 5120, 1440, &u0, &v0, &u1, &v1);
    CHECK(Near(u0, 0.25f) && Near(u1, 0.75f) && Near(v0, 0) && Near(v1, 1), "32:9 on 16:9: the middle half of its width");
    PpicFillUV(3840, 1600, 2048, 1536, &u0, &v0, &u1, &v1);
    CHECK(Near(u0, 0) && Near(v0, 0.5f - 0.5f * (4.0f / 3.0f) / 2.4f), "4:3 on 21:9");
    CHECK(PpicDecide(1, 2560, 1440, 5120, 1440) == PPIC_FILL && PpicDecide(0, 2560, 1440, 5120, 1440) == PPIC_STOCK, "on / off");
    CHECK(PpicDecide(1, 0, 0, 5120, 1440) == PPIC_STOCK && PpicDecide(1, 2560, 1440, 1920, 1080) == PPIC_STOCK, "unknown / alike");
    // the evening: a pause at 16:9; 32:9 from its Options (reset: the old picture restored); back in the pause: the frame
    // starts with the picture (filled), the capture there takes the frame (32:9): from then on the game's draw is right
    PpicOnCapture(2560, 1440, &pw, &ph);
    CHECK(PpicDecide(1, pw, ph, 5120, 1440) == PPIC_FILL, "after the reset: drawn again in its shape");
    PpicOnCapture(5120, 1440, &pw, &ph);
    CHECK(pw == 5120 && ph == 1440 && PpicDecide(1, pw, ph, 5120, 1440) == PPIC_STOCK, "the capture inside the pause: 32:9 now");
    CHECK(PpicDecide(1, pw, ph, 3840, 1600) == PPIC_FILL, "21:9 next: filled again");
    PpicOnCapture(0, 0, &pw, &ph);
    CHECK(pw == 5120, "a bad size keeps the shape");
    printf("pausepic_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
