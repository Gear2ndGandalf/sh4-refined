// v3.69 DF369: native test of src\budget_gpu_sim.h (the GPU ladder) with budget_sim.h's governor feeding it, test\build_budget_gpu_test.cmd
#include <stdio.h>
#include "../src/budget_sim.h"
#include "../src/budget_gpu_sim.h"
static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define U_ALL (1u | 1u << BGG_WHOLE | 1u << BGG_FAR | 1u << BGG_OFF | 1u << BGG_LENS)
#define U_DOF (1u | 1u << BGG_WHOLE | 1u << BGG_FAR | 1u << BGG_OFF)  // depth of field draws, no lens
#define U_LENS (1u | 1u << BGG_LENS)                                    // an Otherworld room with depth of field off: only the lens draws

// a 180 fps scene: frameMs per level (the frames get shorter as levels are taken); runs `secs`, feeds need from the first second
static float Scene(const float *byLevel, int level) { return byLevel[level]; }
static void Run(GpuGov *g, const float *byLevel, float secs, int need, int calm, unsigned useful, int *steps, int *backs)
{
    float t = 0.0f;
    float fe = Scene(byLevel, g->level);
    while (t < secs) {
        const float ms = Scene(byLevel, g->level);
        const int s = GpuGovStep(g, ms / 1000.0f, ms, fe, need, calm, useful, 1, 0);
        fe += (ms - fe) * 0.05f;
        if (s > 0) ++*steps;
        if (s < 0) ++*backs;
        t += ms / 1000.0f;
    }
}
static void TestKeep(void)
{
    GpuGov g;
    static const float f[BGG_N] = { 7.4f, 6.8f, 6.1f, 5.4f, 4.8f };  // each level makes the frames 8 - 11 % shorter
    int st = 0, bk = 0;
    GpuGovReset(&g);
    Run(&g, f, 16.0f, 1, 0, U_ALL, &st, &bk);
    CHECK(g.level == BGG_LENS && st == 4 && g.kept == 4 && g.back == 0, "every level helps: all four kept (level %d, %d steps, %d kept)", g.level, st, g.kept);
    CHECK(GpuGovExhausted(&g, U_ALL, 1), "the deepest level: nothing left to wait for");
}
static void TestTakeBack(void)
{
    GpuGov g;
    static const float f[BGG_N] = { 7.4f, 7.4f, 7.4f, 7.4f, 7.4f };  // nothing helps
    int st = 0, bk = 0;
    GpuGovReset(&g);
    Run(&g, f, 1.2f, 1, 0, U_ALL, &st, &bk);
    CHECK(g.level == 1 && g.pend && !GpuGovExhausted(&g, U_ALL, 1), "a step is pending: the rate guard waits (level %d)", g.level);
    Run(&g, f, 2.0f, 1, 0, U_ALL, &st, &bk);
    CHECK(g.level == 0 && g.back == 1 && g.retryHold > 15.0f, "no gain: taken back, no try for 20 s (level %d, hold %.1f)", g.level, g.retryHold);
    CHECK(GpuGovExhausted(&g, U_ALL, 1), "after a take-back the guard may go on (the hold-off)");
    Run(&g, f, 18.0f, 1, 0, U_ALL, &st, &bk);
    CHECK(st == 1, "no new try inside the hold-off (%d steps)", st);
    Run(&g, f, 6.0f, 1, 0, U_ALL, &st, &bk);
    CHECK(st == 2 && g.retry >= 80.0f - 0.01f, "then a new try, the next hold-off doubled (%d steps, retry %.0f)", st, g.retry);
    GpuGovRoomNew(&g);
    CHECK(g.retryHold == 0.0f && g.retry == BGG_RETRY_S, "a new room: a try at once again");
}
static void TestGating(void)
{
    GpuGov g;
    static const float f[BGG_N] = { 7.4f, 6.0f, 5.0f, 4.0f, 3.0f };
    int st = 0, bk = 0;
    GpuGovReset(&g);
    Run(&g, f, 5.0f, 0, 0, U_ALL, &st, &bk);
    CHECK(st == 0 && g.level == 0, "no need (the governor still sheds, or frames are on time): no step");
    Run(&g, f, 5.0f, 1, 0, 1u, &st, &bk);
    CHECK(st == 0 && GpuGovExhausted(&g, 1u, 1), "no GPU setting in use (nothing useful): no step, nothing to wait for");
    // fix 2 (audit R5): the lens has its own level; a step goes to the next level that changes something drawn now
    Run(&g, f, 1.2f, 1, 0, U_LENS, &st, &bk);
    CHECK(g.level == BGG_LENS && st == 1 && g.pend && !GpuGovExhausted(&g, U_LENS, 1), "only the lens draws: the first step is level 4 (lens off alone), pending (level %d, %d step(s))", g.level, st);
    Run(&g, f, 3.0f, 1, 0, U_LENS, &st, &bk);
    CHECK(g.level == BGG_LENS && g.kept == 1 && g.back == 0 && GpuGovExhausted(&g, U_LENS, 1), "the lens-only step is kept when the frames get shorter, nothing left (level %d, kept %d)", g.level, g.kept);
    GpuGovReset(&g);
    st = 0;
    GpuGovStep(&g, 0.0055f, 5.5f, 5.5f, 1, 0, U_ALL, 0, 0);
    CHECK(g.level == 0 && GpuGovExhausted(&g, U_ALL, 0), "below a high rate: always 0, never waits");
}
static void TestLensOrder(void)
{
    GpuGov g;
    static const float f[BGG_N] = { 7.4f, 6.8f, 6.1f, 5.4f, 4.8f };
    int st = 0, bk = 0, k;
    // depth of field only (no lens): the three DoF levels, then nothing (level 4 changes nothing: not useful)
    GpuGovReset(&g);
    Run(&g, f, 14.0f, 1, 0, U_DOF, &st, &bk);
    CHECK(g.level == BGG_OFF && st == 3 && GpuGovExhausted(&g, U_DOF, 1), "depth of field only: levels 1, 2, 3, no lens step (level %d, %d steps)", g.level, st);
    // both: 1, 2, 3 in order, the lens last
    GpuGovReset(&g);
    st = bk = 0;
    {
        int seq[8], n = 0, prev = 0;
        float t = 0.0f, fe = f[0];
        while (t < 16.0f) {
            const float ms = f[g.level];
            GpuGovStep(&g, ms / 1000.0f, ms, fe, 1, 0, U_ALL, 1, 0);
            fe += (ms - fe) * 0.05f;
            if (g.level != prev && n < 8) seq[n++] = g.level, prev = g.level;
            t += ms / 1000.0f;
        }
        CHECK(n == 4 && seq[0] == 1 && seq[1] == 2 && seq[2] == 3 && seq[3] == 4, "depth of field and the lens: the levels come in order 1, 2, 3, 4 (%d steps, last %d)", n, n ? seq[n - 1] : -1);
    }
    // the lens only, then depth of field starts drawing (a new room): the ladder goes on from the current level to the next useful one
    GpuGovReset(&g);
    g.level = 3;
    g.holdT = 5.0f;
    st = bk = 0;
    Run(&g, f, 4.0f, 1, 0, U_ALL, &st, &bk);
    CHECK(g.level == BGG_LENS, "from level 3 the next useful level is the lens (level %d)", g.level);
    // the useful mask has no bit above the level: exhausted; a bit above: not
    GpuGovReset(&g);
    for (k = 0; k < BGG_N; ++k) {
        g.level = k;
        CHECK(GpuGovExhausted(&g, 1u, 1), "level %d: nothing useful above bit 0: exhausted", k);
    }
    g.level = BGG_WHOLE;
    CHECK(!GpuGovExhausted(&g, U_LENS, 1) && GpuGovNext(&g, U_LENS) == BGG_LENS && GpuGovNext(&g, U_DOF) == BGG_FAR, "the next useful level above the current");
    g.level = BGG_LENS;
    CHECK(GpuGovExhausted(&g, U_ALL, 1) && GpuGovNext(&g, U_ALL) == 0, "the deepest level: exhausted, no next");
    CHECK(BGG_MAX == BGG_LENS && BGG_N == 5, "five levels, the lens the deepest");
}
static void TestBack(void)
{
    GpuGov g;
    static const float f[BGG_N] = { 7.4f, 6.0f, 5.5f, 5.0f, 4.5f };
    int st = 0, bk = 0;
    GpuGovReset(&g);
    Run(&g, f, 4.0f, 1, 0, U_ALL, &st, &bk);
    CHECK(g.level >= 1, "stepped (level %d)", g.level);
    Run(&g, f, 30.0f, 0, 1, U_ALL, &st, &bk);
    CHECK(g.level == 0 && g.ups >= 1, "calm for long enough: every level back (level %d)", g.level);
    // below a high rate the level falls to 0 at once
    GpuGovReset(&g);
    g.level = 2;
    CHECK(GpuGovStep(&g, 0.0167f, 16.7f, 16.7f, 0, 1, U_ALL, 0, 0) == -1 && g.level == 0, "the rate fell: back to full");
}
static void TestRebound(void)
{
    GpuGov g;
    static const float f[BGG_N] = { 7.4f, 6.0f, 5.5f, 5.0f, 4.5f };
    int st = 0, bk = 0;
    GpuGovReset(&g);
    Run(&g, f, 3.0f, 1, 0, U_ALL, &st, &bk);
    g.sinceUp = 2.0f;  // a step up was just taken: a step down now doubles the back-off
    g.level = 0, g.holdT = 5.0f;
    Run(&g, f, 2.0f, 1, 0, U_ALL, &st, &bk);
    CHECK(g.backoff > BGG_UP_S, "a rebound doubles the back-off (%.0f)", g.backoff);
}
int main(void)
{
    TestKeep();
    TestLensOrder();
    TestTakeBack();
    TestGating();
    TestBack();
    TestRebound();
    printf("budget_gpu: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
