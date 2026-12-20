// v3.60 FQ360: native test of src\fq_sim.h (test\build_fq_test.cmd): the end of a session (no filter on the Game Over
// screen, the results and the end save; play, cut-scenes, the pause and the title keep it), the special filters' floor
// (the strength in use, the stored value untouched, the row's arrows: High / Ultra only), Item Shine's see-through marks
// (which items are marked, the depth formula against KB 147's numbers, the mark square, the match).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../src/fq_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void TestEnd(void)
{
    CHECK(!FqEndScreen(6, 2, 1), "play (and the pause, the in-game menus: 6/2/1, the live log's omni lines) keeps the filter");
    CHECK(FqEndScreen(6, 2, 2), "the game state machine's step 2 (0x4EFA30) is the end of a session");
    CHECK(!FqEndScreen(3, 2, 2), "the title menu (mode 3) is not the end screen (whatever the stale steps say)");
    CHECK(!FqEndScreen(6, 1, 2), "mode 6 before it runs (step 1) is not the end screen");
    CHECK(!FqEndScreen(6, 2, 0), "a new session's first step is not the end screen");
    CHECK(FqEndKind(6, 2, 2, 1) == FQE_GAMEOVER, "sub-step 1: the Game Over picture 0x50DB10");
    CHECK(FqEndKind(6, 2, 2, 2) == FQE_RESULTS && FqEndKind(6, 2, 2, 3) == FQE_SAVE, "sub-steps 2 / 3: results, the end save");
    CHECK(FqEndKind(6, 2, 2, 0) == FQE_INIT && FqEndKind(6, 2, 2, 7) == FQE_OTHER, "sub-step 0 and an unknown one");
    CHECK(FqEndKind(6, 2, 1, 1) == FQE_PLAY, "play: no end kind");
    CHECK(!strcmp(kFqEndName[FQE_GAMEOVER], "the Game Over screen"), "the log's name");
}

static void TestFloor(void)
{
    int s, sp, on;
    for (s = 0; s < FQS_N; ++s)
        for (sp = 0; sp < 2; ++sp)
            for (on = 0; on < 2; ++on) {
                const int u = FqFsFloor(s, sp, on);
                if (sp && on) CHECK(u >= FQS_HIGH, "a special filter never below High (stored %d -> %d)", s, u);
                else CHECK(u == s, "no floor: the stored value in use (%d -> %d, special %d, floor %d)", s, u, sp, on);
                if (s >= FQS_HIGH) CHECK(u == s, "High / Ultra stay as stored (%d)", s);
                CHECK(FqFsFloored(s, sp, on) == (u != s), "floored <=> shown differs");
            }
    CHECK(FqFsFloor(FQS_LOW, 1, 1) == FQS_HIGH && FqFsFloor(FQS_MEDIUM, 1, 1) == FQS_HIGH, "Low and Medium act as High");
    CHECK(FqFsFloor(FQS_ULTRA, 1, 1) == FQS_ULTRA, "Ultra stays Ultra");
    CHECK(FqFsFloor(-1, 0, 1) == FQS_HIGH && FqFsFloor(9, 1, 1) == FQS_HIGH, "a bad stored value reads as High");
    // the row's arrows (next = StepValue from the shown value over 4 values)
    CHECK(FqFsPick(FQS_HIGH, FQS_ULTRA, 1, 1) == FQS_ULTRA, "right from High: Ultra");
    CHECK(FqFsPick(FQS_HIGH, FQS_MEDIUM, 1, 1) == FQS_ULTRA, "left from High: Ultra (High / Ultra only)");
    CHECK(FqFsPick(FQS_ULTRA, FQS_LOW, 1, 1) == FQS_HIGH, "right from Ultra (wraps to Low over 4): High");
    CHECK(FqFsPick(FQS_ULTRA, FQS_HIGH, 1, 1) == FQS_HIGH, "left from Ultra: High");
    CHECK(FqFsPick(FQS_HIGH, -1, 1, 1) == -1, "nothing pressed: nothing");
    CHECK(FqFsPick(FQS_HIGH, FQS_HIGH, 1, 1) == -1, "the same value: nothing");
    CHECK(FqFsPick(FQS_HIGH, FQS_MEDIUM, 0, 1) == FQS_MEDIUM, "an ordinary filter: every value");
    CHECK(FqFsPick(FQS_HIGH, FQS_MEDIUM, 1, 0) == FQS_MEDIUM, "the floor off (hidden key): every value");
    {   // ten presses either way under the floor never leave High / Ultra
        int v = FqFsFloor(FQS_LOW, 1, 1), k;
        for (k = 0; k < 10; ++k) {
            const int nx = FqFsPick(v, k & 1 ? (v + 1) % FQS_N : (v + FQS_N - 1) % FQS_N, 1, 1);
            CHECK(nx == FQS_HIGH || nx == FQS_ULTRA, "press %d: %d", k, nx);
            v = nx;
        }
    }
}

static void TestLock(void)  // v3.83 FL (E1): six special filters always Ultra; the stored value untouched
{
    int s, lk, on, nx;
    for (s = 0; s < FQS_N; ++s)
        for (lk = 0; lk < 2; ++lk)
            for (on = 0; on < 2; ++on) {
                const int u = FqFsLock(s, lk, on);
                if (lk && on) CHECK(u == FQS_ULTRA, "a locked filter runs at Ultra (stored %d -> %d)", s, u);
                else CHECK(u == s, "not locked: the stored value in use (%d -> %d, locked %d, key %d)", s, u, lk, on);
                for (nx = -1; nx <= FQS_N; ++nx) {
                    const int p = FqFsLockPick(nx, lk, on);
                    if (lk && on) CHECK(p == -1, "a locked row is inert (next %d -> %d)", nx, p);
                    else CHECK(p == (nx >= 0 && nx < FQS_N ? nx : -1), "an open row takes every value (next %d -> %d)", nx, p);
                }
            }
    CHECK(FqFsLock(-1, 0, 1) == FQS_HIGH && FqFsLock(9, 1, 1) == FQS_ULTRA && FqFsLock(9, 1, 0) == FQS_HIGH, "bad stored values");
    CHECK(FqFsLock(FQS_LOW, 1, 1) == FQS_ULTRA && FqFsLock(FQS_LOW, 0, 1) == FQS_LOW, "Low stored: Ultra under the lock, Low back on a plain filter");
}

static void TestMarks(void)
{
    // the projection of 0x41CB60: n 50, f 40000 (KB 147): P22 = -n / (f - n), P32 = f n / (f - n)
    const float n = 50.0f, f = 40000.0f, p22 = -n / (f - n), p32 = f * n / (f - n);
    float z1, z2, z3;
    z1 = FqDepthZ(100.0f, p22, p32), z2 = FqDepthZ(1000.0f, p22, p32), z3 = FqDepthZ(30000.0f, p22, p32);
    CHECK(z1 > z2 && z2 > z3 && z3 > 0.0f, "reversed depth: nearer is larger (%g %g %g)", z1, z2, z3);
    CHECK(fabsf(FqDepthZ(n, p22, p32) - 0.99999f) < 1e-4f || FqDepthZ(n, p22, p32) <= 1.0f, "the near plane maps to 1");
    CHECK(fabsf(FqDepthZ(f, p22, p32)) < 1e-5f || FqDepthZ(f, p22, p32) == 0.0f, "the far plane maps to 0");
    CHECK(fabsf(z2 - (n / (f - n)) * (f / 1000.0f - 1.0f)) < 1e-6f, "z = n / (f - n) x (f / w - 1) (KB 147)");
    {   // the light grid's depth 0.000596 is a wall at view depth ~27 000 (depthfix.inc): our marks at 1000 are nearer
        const float zg = 10000.0f / 16777216.0f;
        CHECK(z2 > zg, "a mark at 1000 passes over the light grid's depth (why it must come before the grid)");
    }
    CHECK(FqDepthZ(0.5f, p22, p32) == 0.0f, "behind the eye: no mark");
    CHECK(FqDepthZ(1000.0f, 0.0f, p32) == 0.0f && FqDepthZ(1000.0f, p22, 0.0f) == 0.0f, "no usable projection: no mark");
    // which items are marked (ShineEvery 7, ShineFor 2: u = 0 .. 3.5)
    CHECK(FqMarkWanted(0.0, 7.0f, 2.0f, 0.25f) && FqMarkWanted(0.99, 7.0f, 2.0f, 0.25f), "flashing: marked");
    CHECK(!FqMarkWanted(1.0, 7.0f, 2.0f, 0.25f) && !FqMarkWanted(3.0, 7.0f, 2.0f, 0.25f), "between flashes: not marked");
    CHECK(FqMarkWanted(3.4, 7.0f, 2.0f, 0.25f), "0.2 s before its flash: marked (the clock steps before the draw)");
    CHECK(!FqMarkWanted(0.5, 7.0f, 0.0f, 0.25f), "no flash length: nothing");
    CHECK(FqMarkHalf(40.0f) >= 32.0f, "the square holds the glow's largest quad (1.6 x size)");
    CHECK(FqMarkHalf(0.0f) == 0.0f, "no size: no square");
    {   // the floor under the glow (y down): eye 200 above the floor (y -200), the floor y 0, the glow's bottom 23 below it
        const float t = FqFloorT(-200.0f, 23.0f, 0.0f);
        CHECK(t > 0.85f && t < 0.9f, "the ray meets the floor at 200 / 223 of the way (%g)", t);
        CHECK(FqFloorT(-200.0f, -10.0f, 0.0f) == 1.0f, "a bottom point above the floor: no crossing");
        CHECK(FqFloorT(50.0f, 80.0f, 0.0f) == 1.0f, "the eye below the surface: no crossing");
        {   // the bottom edge's depth is then nearer (larger) than the centre's: the floor never cuts the glow
            const float zc = FqDepthZ(1800.0f, p22, p32), zb = FqDepthZ(1800.0f * t, p22, p32);
            CHECK(zb > zc, "the bottom edge nearer than the centre (%g > %g)", zb, zc);
        }
    }
    {
        const float a[3] = { 100.0f, -25.0f, 300.0f }, b[3] = { 100.2f, -25.0f, 300.1f }, c[3] = { 140.0f, -25.0f, 300.0f };
        CHECK(FqMarkSame(a, b) && !FqMarkSame(a, c), "the same item by its point");
    }
    {
        const unsigned v1[4] = { 0, 0, 2560, 1440 }, v2[4] = { 0, 0, 2560, 1440 }, v3[4] = { 320, 0, 1920, 1440 };
        CHECK(FqSameVp(v1, v2) && !FqSameVp(v1, v3), "the viewport must be the marks' one");
    }
}

int main(void)
{
    TestEnd();
    TestFloor();
    TestLock();
    TestMarks();
    printf("fq_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
