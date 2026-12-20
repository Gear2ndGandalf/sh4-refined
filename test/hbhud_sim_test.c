// v3.83 HB: test of src\hbhud_sim.h (Health Bars > Opacity, Placement HUD): build_hbh_test.cmd
#include <stdio.h>
#include <string.h>
#include "../src/hbhud_sim.h"
#include "../src/hudbox_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void TestOpacity(void)
{
    int v, ok;
    float a;
    CHECK(HboPct(0) == 100 && HboPct(9) == 10 && HboPct(4) == 60 && HboPct(-1) == 100 && HboPct(10) == 100, "the ten values");
    for (v = 0; v < HBO_N; ++v) CHECK(HboFromPct(HboPct(v), &ok) == v && ok, "round trip %d", v);
    CHECK(HboFromPct(0, &ok) == HBO_DEF && !ok && HboFromPct(9, &ok) == HBO_DEF && !ok && HboFromPct(110, &ok) == HBO_DEF && !ok &&
              HboFromPct(101, &ok) == HBO_DEF && !ok && HboFromPct(-50, &ok) == HBO_DEF && !ok, "bad numbers: 100 %%");
    // v3.83 FIX1 A1-2: every integer the preset whitelist passes (10 .. 100) is a value: the nearest step, half up
    CHECK(HboPct(HboFromPct(55, &ok)) == 60 && ok && HboPct(HboFromPct(54, &ok)) == 50 && ok && HboPct(HboFromPct(10, &ok)) == 10 && ok &&
              HboPct(HboFromPct(14, &ok)) == 10 && ok && HboPct(HboFromPct(15, &ok)) == 20 && ok && HboPct(HboFromPct(94, &ok)) == 90 && ok,
          "between the steps: the nearest 10");
    CHECK(HboFromPct(100, &ok) == 0 && ok && HboFromPct(95, &ok) == 0 && ok, "100 (and 95 .. 99) is row 0: no multiply");
    for (v = 10; v <= 100; ++v) {
        const int r = HboFromPct(v, &ok);
        CHECK(ok && r >= 0 && r < HBO_N && HboPct(r) - v <= 5 && v - HboPct(r) < 5, "whitelist %d -> %d %%", v, HboPct(r));
    }
    for (a = 0.0f; a <= 1.0f; a += 0.0137f) {
        const float b = HboApply(a, 0);
        CHECK(memcmp(&a, &b, sizeof a) == 0, "100 %% leaves the alpha bit for bit (%g)", a);
        CHECK(HboApply(a, 99) == a && HboApply(a, -3) == a, "a broken value leaves it");
        for (v = 1; v < HBO_N; ++v) {
            const float c = HboApply(a, v), want = a * (float)(100 - 10 * v) / 100.0f;
            CHECK(c >= want - 1e-6f && c <= want + 1e-6f && c <= a, "linear: %g at %d %% = %g", a, HboPct(v), c);
        }
    }
}

static void TestPick(void)
{
    float d[8] = { 500, 100, 300, 50, 700, 200, 50, 900 };
    int lk[8] = { 0 }, o[8], m;
    m = HbhPick(d, lk, 8, o);
    CHECK(m == 4 && o[0] == 3 && o[1] == 6 && o[2] == 1 && o[3] == 5, "no lock: the 4 nearest, ties by index (%d: %d %d %d %d)", m, o[0], o[1], o[2], o[3]);
    lk[7] = 1;
    m = HbhPick(d, lk, 8, o);
    CHECK(m == 4 && o[0] == 7 && o[1] == 3 && o[2] == 6 && o[3] == 1, "the locked target first, even far");
    lk[3] = 1;
    m = HbhPick(d, lk, 8, o);
    CHECK(m == 4 && o[0] == 3 && o[1] == 6, "two marked locked: the first one leads, no repeats");
    {
        const float d2[2] = { 100, 400 };
        const int lk2[2] = { 0, 1 };
        m = HbhPick(d2, lk2, 2, o);
    }
    CHECK(m == 2 && o[0] == 1 && o[1] == 0,"Target mode's one or two bars: both, the locked first (%d %d)", o[0], o[1]);
    CHECK(HbhPick(d, lk, 0, o) == 0 && HbhPick(NULL, lk, 3, o) == 0, "nothing in, nothing out");
}

// the measured rectangles (pixels): see NOTES_HB.md
static void TestLayout(void)
{
    static const int kWH[][2] = { { 640, 480 }, { 1024, 768 }, { 1600, 1200 }, { 1280, 720 }, { 1920, 1080 }, { 2560, 1440 },
                                  { 1920, 1200 }, { 2560, 1080 }, { 3440, 1440 }, { 3840, 1080 }, { 5120, 1440 }, { 3840, 2160 } };
    int k, mode, pil, i, boss;
    for (k = 0; k < (int)(sizeof kWH / sizeof kWH[0]); ++k)
        for (pil = 0; pil < 2; ++pil)        // the 3D view: the whole screen, or a 4:3 view in its middle
            for (mode = 0; mode < HW_N; ++mode) {
                const float W = (float)kWH[k][0], H = (float)kWH[k][1], S = HwSqueeze(kWH[k][0], kWH[k][1]);
                const float vw = pil ? (W < H * 4.0f / 3.0f ? W : H * 4.0f / 3.0f) : W, vx = 0.5f * (W - vw), vy = 0.0f, vh = H;
                const float sy = H / 448.0f;
                const float ringBottom = 100.0f * sy;                         // canvas y 100: both rings and their labels
                const float leftEnd = HwPxX(256.0f, 0.0f, 0.0f, W, S);         // the screen's middle: every left HUD piece is left of it
                const float lowTop = 0.55f * H;                               // the lower band (belt, subtitles, message box)
                const float ringL = HwRingPx(414.0f - 10.5f - 14.0f, W, S, mode), ringR = HwRingPx(452.0f + 17.0f + 2.0f, W, S, mode);
                float prev = -1.0f;
                for (i = 0; i < HBH_MAX; ++i)
                    for (boss = 1; boss >= 0; --boss) {
                        float r[4];
                        HbhSlotRect(i, boss, vx, vy, vw, vh, H, r);
                        CHECK(r[0] >= vx && r[2] <= vx + vw, "%dx%d mode %d pil %d slot %d: inside the view (%.0f .. %.0f)", kWH[k][0], kWH[k][1], mode, pil, i, r[0], r[2]);
                        CHECK(r[1] > ringBottom, "%dx%d slot %d: below the curse rings (%.0f > %.0f)", kWH[k][0], kWH[k][1], i, r[1], ringBottom);
                        CHECK(r[0] > leftEnd, "%dx%d slot %d: right of every left HUD piece (%.0f > %.0f)", kWH[k][0], kWH[k][1], i, r[0], leftEnd);
                        CHECK(r[3] < lowTop, "%dx%d slot %d: above the lower band (%.0f < %.0f)", kWH[k][0], kWH[k][1], i, r[3], lowTop);
                        CHECK(!(r[1] < ringBottom && r[2] > ringL && r[0] < ringR), "ring box");
                        if (boss) {
                            CHECK(r[1] > prev, "%dx%d slot %d: no overlap with the slot above (%.1f > %.1f)", kWH[k][0], kWH[k][1], i, r[1], prev);
                            prev = r[3];
                        }
                        if (k == 4 && mode == 0 && pil == 0 && boss == 1)
                            printf("1920x1080 slot %d (boss): x %.0f .. %.0f, y %.0f .. %.0f\n", i, r[0], r[2], r[1], r[3]);
                    }
            }
}

int main(void)
{
    TestOpacity();
    TestPick();
    TestLayout();
    printf("hbhud_sim: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
