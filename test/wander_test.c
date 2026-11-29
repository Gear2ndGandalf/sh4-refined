// v3.62 AI362: native test of src\wander_sim.h (test\build_wander_test.cmd): the per-tick rolls the tail missed (their
// rule, the cascades' order, each branch's rate per second at 60 / 120 / 180 against 30), the wander watch (straight
// walks, a goal circled by the game's own steering at 60 deg/s, a wall, slow headway, a failing Twin path, goal / state
// changes, a clock that goes back) at every tick rate, the families, and a follower's facing.
#include <stdio.h>
#include <stdlib.h>
#include "../src/wander_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static const int kRates[4] = { 30, 60, 120, 180 };

// ---------------------------------------------------------------- the rolls
static void TestRule(void)
{
    int i, k;
    for (i = 0; i < WA_NRATE; ++i) {
        const double p = kWaRate[i].p30;
        const unsigned addr = kWaRate[i].orig[2] | kWaRate[i].orig[3] << 8 | kWaRate[i].orig[4] << 16 | (unsigned)kWaRate[i].orig[5] << 24;
        CHECK(kWaRate[i].orig[0] == 0xD8 && kWaRate[i].orig[1] == 0x1D, "%08X is a fcomp m32", kWaRate[i].va);
        CHECK(addr >= 0x5B7000 && addr < 0x5BC000, "%08X reads .rdata (%08X)", kWaRate[i].va, addr);
        CHECK(WaRateP(p, 30) == p, "30 Hz is stock");
        for (k = 1; k < 4; ++k) {
            const int n = kRates[k];
            const double q = WaRateP(p, n);
            // the chance it fires within one 30 Hz tick's time (n / 30 ticks) is p30, as the tail's rule says
            const double inTick = 1.0 - pow(1.0 - q, n / 30.0);
            CHECK(fabs(inTick - p) < 1e-12, "%08X at %d: %g a 30 Hz tick (want %g)", kWaRate[i].va, n, inTick, p);
            CHECK(q < p && q > p * 30.0 / n * 0.999, "%08X at %d: %g near p x 30 / N", kWaRate[i].va, n, q);
        }
    }
    CHECK(WaRateP(0.5, 20) == 0.5 && WaRateP(0.0, 60) == 0.0 && WaRateP(1.0, 60) == 1.0, "edges");
}
// the tail's own rows of the same cascades (fps_tail_table.h 0x49AA90, 0x4B08D8, 0x4B09A5): their values are this rule's
static void TestTailAgrees(void)
{
    static const float kT49AA90[3] = { 5.00012501e-05f, 2.50009376e-05f, 1.66673612e-05f };
    static const float kT4B08D8[3] = { 0.000500125063f, 0.000250093805f, 0.000166736154f };
    static const float kT4B09A5[3] = { 0.0010005005f, 0.000500375438f, 0.000333611451f };
    int k;
    for (k = 0; k < 3; ++k) {
        const int n = kRates[k + 1];
        CHECK(fabs((float)WaRateP(0.0001, n) - kT49AA90[k]) < 1e-9, "the tail's 0x49AA90 at %d", n);
        CHECK(fabs((float)WaRateP(0.001, n) - kT4B08D8[k]) < 1e-9, "the tail's 0x4B08D8 at %d", n);
        CHECK(fabs((float)WaRateP(0.002, n) - kT4B09A5[k]) < 1e-9, "the tail's 0x4B09A5 at %d", n);
    }
}
// a cascade r < t1 / r < t2 / ...: each branch's chance per second at N (thresholds tN) against 30
static void BranchRates(const double *t, int m, int n, double *perSec)
{
    int b;
    double lo = 0.0;
    for (b = 0; b < m; ++b) {
        const double w = t[b] > lo ? t[b] - lo : 0.0;
        perSec[b] = w * n;
        if (t[b] > lo) lo = t[b];
    }
}
static void TestCascades(void)
{
    static const double kGhost30[4] = { 0.001, 0.0015, 0.002, 0.005 }, kGum30[2] = { 0.0001, 0.0005 };
    double r30[4], rN[4], t[4], told[4];
    int k, b;
    BranchRates(kGhost30, 4, 30, r30);
    for (k = 1; k < 4; ++k) {
        const int n = kRates[k];
        for (b = 0; b < 4; ++b) t[b] = WaRateP(kGhost30[b], n);
        CHECK(t[0] < t[1] && t[1] < t[2] && t[2] < t[3], "the ghost cascade keeps its order at %d", n);
        BranchRates(t, 4, n, rN);
        for (b = 0; b < 4; ++b)
            CHECK(fabs(rN[b] - r30[b]) < r30[b] * 0.01, "ghost branch %d at %d: %g / s (30 Hz %g)", b, n, rN[b], r30[b]);
        // before AI362: 0.001 / 0.002 converted, 0.0015 / 0.005 not: branch 2 dead, branch 3 far too often
        told[0] = WaRateP(0.001, n), told[1] = 0.0015, told[2] = WaRateP(0.002, n), told[3] = 0.005;
        BranchRates(told, 4, n, rN);
        CHECK(rN[2] == 0.0, "v3.61 at %d: the 0.002 branch never fires", n);
        CHECK(rN[3] > r30[3] * 1.5, "v3.61 at %d: the arm reach %.2f x its 30 Hz rate", n, rN[3] / r30[3]);
    }
    BranchRates(kGum30, 2, 30, r30);
    for (k = 1; k < 4; ++k) {
        const int n = kRates[k];
        t[0] = WaRateP(kGum30[0], n), t[1] = WaRateP(kGum30[1], n);
        BranchRates(t, 2, n, rN);
        CHECK(fabs(rN[1] - r30[1]) < r30[1] * 0.01, "Gum Head fidget at %d: %g / s (30 Hz %g)", n, rN[1], r30[1]);
        told[0] = t[0], told[1] = 0.0005;
        BranchRates(told, 2, n, rN);
        CHECK(rN[1] > r30[1] * (n / 30.0) * 0.9, "v3.61 at %d: the fidget %.1f x as often", n, rN[1] / r30[1]);
    }
}

// ---------------------------------------------------------------- the watch
typedef struct { float x, z, h; } Body;
// the game's own steering of state 9: turn toward the goal at most rate x dt, then move speed x dt along the facing
static void Steer(Body *b, const float *goal, float speed, float rate, float dt)
{
    const float want = atan2f(goal[0] - b->x, goal[1] - b->z);
    float d = WaWrap(want - b->h);
    if (d > rate * dt) d = rate * dt;
    if (d < -rate * dt) d = -rate * dt;
    b->h = WaWrap(b->h + d);
    b->x += sinf(b->h) * speed * dt, b->z += cosf(b->h) * speed * dt;
}
// runs a Gum Head in state 9 step 2 for secs at n ticks a second; returns the first episode's kind (*at = its time)
static int RunGum(int n, Body b, const float *goal, float speed, float secs, int blocked, int contact, float *at)
{
    WaE e;
    int i, kind;
    const float dt = 1.0f / n;
    memset(&e, 0, sizeof e);
    e.id = 1, e.fam = WA_FAM_GUMHEAD, e.st = -1, e.step = -1, e.hd = -10.0f, e.pf0 = -1.0f;
    for (i = 0; i <= (int)(secs * n); ++i) {
        const float now = 10.0f + i * dt, pos[2] = { b.x, b.z };
        kind = WaStep(&e, now, 9, 2, 1, 300.0f, goal, pos, contact);
        if (kind != WA_OK) {
            *at = now - 10.0f;
            return kind;
        }
        if (sqrtf((goal[0] - b.x) * (goal[0] - b.x) + (goal[1] - b.z) * (goal[1] - b.z)) <= 300.0f) break;  // (there: its next goal)
        if (!blocked) Steer(&b, goal, speed, 1.0471976f, dt);
    }
    *at = -1.0f;
    return WA_OK;
}
static void TestGum(void)
{
    int k;
    float orbit30 = -1.0f;
    for (k = 0; k < 4; ++k) {
        const int n = kRates[k];
        float at;
        Body b = { 0.0f, 0.0f, 0.0f };
        const float ahead[2] = { 0.0f, 600.0f }, side[2] = { 600.0f, 0.0f }, wall[2] = { 0.0f, 900.0f };
        // a goal 600 ahead: reached, never an episode
        CHECK(RunGum(n, b, ahead, 450.0f, 6.0f, 0, 0, &at) == WA_OK, "a straight walk at %d is not an episode", n);
        // a goal at 90 deg, crawling at 550 u/s with 60 deg/s: inside its turning circle (r 525 > 300 + 75): it circles it
        // (its distance falls for the first ~2 s of the circle, then holds: the episode WA_WINDOW s after its best)
        CHECK(RunGum(n, b, side, 550.0f, 8.0f, 0, 0, &at) == WA_ORBIT && at >= WA_WINDOW && at < 2.0f * WA_WINDOW,
              "a circled goal at %d is an orbit after %.2f s", n, at);
        if (k == 0) orbit30 = at;
        else CHECK(fabsf(at - orbit30) < 0.15f, "the orbit is found at %d as at 30 (%.2f / %.2f s)", n, at, orbit30);
        // the same goal at 300 u/s: r 286: it gets there
        CHECK(RunGum(n, b, side, 300.0f, 6.0f, 0, 0, &at) == WA_OK, "a slower crawl at %d reaches its goal", n);
        // blocked by a wall in front, touching it: into the world
        CHECK(RunGum(n, b, wall, 450.0f, 6.0f, 1, 1, &at) == WA_WALL && fabsf(at - WA_WINDOW) < 0.05f,
              "pressing a wall at %d: %.2f s", n, at);
        // blocked, no contact: no headway
        CHECK(RunGum(n, b, wall, 450.0f, 6.0f, 1, 0, &at) == WA_SLOW, "stuck without contact at %d", n);
    }
}
static void TestRestarts(void)
{
    WaE e;
    const float g1[2] = { 0.0f, 1000.0f }, g2[2] = { 500.0f, 1000.0f }, p[2] = { 0.0f, 0.0f };
    float t;
    int kind = WA_OK;
    memset(&e, 0, sizeof e);
    e.fam = WA_FAM_GUMHEAD, e.st = -1, e.hd = -10.0f, e.pf0 = -1.0f;
    for (t = 0.0f; t < 2.0f; t += 0.01f) kind |= WaStep(&e, t, 9, 2, 1, 300.0f, g1, p, 1);
    kind |= WaStep(&e, 2.0f, 9, 2, 1, 300.0f, g2, p, 1);  // a new goal: the window starts again
    for (t = 2.01f; t < 4.4f; t += 0.01f) kind |= WaStep(&e, t, 9, 2, 1, 300.0f, g2, p, 1);
    CHECK(kind == WA_OK, "a new goal restarts the window");
    kind = WaStep(&e, 4.6f, 9, 2, 1, 300.0f, g2, p, 1);
    CHECK(kind == WA_WALL, "... and 2.5 s after it, an episode (%d)", kind);
    kind = WaStep(&e, 4.7f, 9, 1, 0, 300.0f, g2, p, 1);  // its own step 1 (not moving): no window
    for (t = 4.71f; t < 6.0f; t += 0.01f) kind |= WaStep(&e, t, 9, 2, 1, 300.0f, g2, p, 1);
    CHECK(kind == WA_OK, "a step change restarts it");
    kind = WaStep(&e, 1.0f, 9, 2, 1, 300.0f, g2, p, 1);  // the clock went back (a load): no negative age
    for (t = 1.01f; t < 3.4f; t += 0.01f) kind |= WaStep(&e, t, 9, 2, 1, 300.0f, g2, p, 1);
    CHECK(kind == WA_OK, "a clock that goes back restarts it");
    kind = WaStep(&e, 3.6f, 3, 2, 1, 200.0f, g2, p, 1);  // another state: restart
    CHECK(kind == WA_OK, "a state change restarts it");
    kind = WaStep(&e, 3.7f, 9, 2, 1, 300.0f, NULL, p, 1);
    CHECK(kind == WA_OK && e.t0 < 0.0f, "no goal: nothing judged");
    {   // headway of more than WA_GAIN restarts it
        float z = 0.0f;
        kind = WA_OK;
        for (t = 10.0f; t < 20.0f; t += 0.01f, z += 0.3f) {  // 30 u/s toward a goal 3000 away: 60 u every 2 s
            const float q[2] = { 0.0f, z };
            const float far[2] = { 0.0f, 5000.0f };
            kind |= WaStep(&e, t, 9, 2, 1, 300.0f, far, q, 0);
        }
        CHECK(kind == WA_OK, "slow but steady headway is not an episode");
    }
}
static void TestTwin(void)
{
    int k;
    for (k = 0; k < 4; ++k) {
        const int n = kRates[k];
        const float dt = 1.0f / n, g[2] = { 0.0f, 2000.0f }, p[2] = { 0.0f, 0.0f };
        WaE e;
        int i, kind = WA_OK, paths = 0;
        float first = -1.0f;
        memset(&e, 0, sizeof e);
        e.fam = WA_FAM_TWIN, e.st = -1, e.hd = -10.0f, e.pf0 = -1.0f;
        for (i = 0; i < 3 * n; ++i) {  // a path that works: step 1 for one tick per pick
            const int step = i % (n / 2) == 0 ? 1 : 2;
            kind |= WaStep(&e, i * dt, 1, step, step == 2, 400.0f, g, p, 0) == WA_PATH;
        }
        CHECK(!kind, "a working path at %d is not a failing one", n);
        for (i = 0; i < 3 * n; ++i)  // a failing path: step 1 at every look
            if (WaStep(&e, 10.0f + i * dt, 1, 1, 0, 400.0f, g, p, 0) == WA_PATH) {
                ++paths;
                if (first < 0.0f) first = i * dt;
            }
        CHECK(paths == 2 && fabsf(first - WA_PATHT) < 2.0f * dt, "a failing path at %d: %d episodes in 3 s, first at %.2f s", n,
              paths, first);
    }
}
static void TestFamilies(void)
{
    float r = 0.0f, yaw = 0.0f;
    const float o[3] = { 0.0f, 0.0f, 0.0f }, px[3] = { 100.0f, 0.0f, 0.0f }, pz[3] = { 0.0f, -50.0f, 100.0f };
    WaRoom R;
    int i;
    CHECK(WaFamily(0x07, 0, 0) == WA_FAM_GUMHEAD && WaFamily(0x07, 1, 0) == WA_FAM_GUMHEAD, "Gum Heads v0 / v1");
    CHECK(WaFamily(0x07, 2, 0) == WA_FAM_NONE && WaFamily(0x07, 0, 6) == WA_FAM_NONE && WaFamily(0x07, 0, 7) == WA_FAM_NONE,
          "not the perch or the event kinds");
    CHECK(WaFamily(0x08, 1, 0) == WA_FAM_TWIN && WaFamily(0x08, 0, 6) == WA_FAM_NONE && WaFamily(0x0A, 0, 0) == WA_FAM_NONE,
          "Twin Victims, not the event Twin, not dogs");
    CHECK(WaMoving(WA_FAM_GUMHEAD, 9, 2, &r) && r == 300.0f && WaMoving(WA_FAM_GUMHEAD, 3, 2, &r) && r == 200.0f, "reaches");
    CHECK(!WaMoving(WA_FAM_GUMHEAD, 9, 1, &r) && !WaMoving(WA_FAM_GUMHEAD, 0x0B, 2, &r) && !WaMoving(WA_FAM_GUMHEAD, 4, 2, &r),
          "never a chase or another step");
    CHECK(WaMoving(WA_FAM_TWIN, 1, 2, &r) && r == 400.0f && !WaMoving(WA_FAM_TWIN, 4, 2, &r), "the Twin's wander only");
    CHECK(WaUnstickStep(WA_FAM_GUMHEAD, 9) == 1 && WaUnstickStep(WA_FAM_GUMHEAD, 3) == 1 && WaUnstickStep(WA_FAM_GUMHEAD, 0xB) < 0 &&
          WaUnstickStep(WA_FAM_TWIN, 1) < 0, "only a wandering Gum Head is sent on");
    CHECK(WaFaceYaw(o, px, &yaw) && fabsf(yaw - 1.5707964f) < 1e-5f, "you at +x: 90 deg (atan2(x, z) as 0x421FC0)");
    CHECK(WaFaceYaw(o, pz, &yaw) && fabsf(yaw) < 1e-5f, "you at +z: 0 deg (the height ignored)");
    CHECK(!WaFaceYaw(o, o, &yaw), "you on its spot: its own facing");
    CHECK(WaFaceFamily(0x03, 0, 0) && WaFaceFamily(0x07, 1, 0) && WaFaceFamily(0x08, 0, 0) && WaFaceFamily(0x0A, 0, 0), "walkers turn");
    CHECK(!WaFaceFamily(0x05, 0, 0) && !WaFaceFamily(0x09, 0, 0) && !WaFaceFamily(0x0B, 0, 0) && !WaFaceFamily(0x07, 2, 0) &&
          !WaFaceFamily(0x0A, 0, 7) && !WaFaceFamily(0x08, 0, 6), "never a Wall Man, Tremer, ghost, perch or event kind");
    WaRoomReset(&R, 7);
    for (i = 0; i < WA_N + 3; ++i) WaFind(&R, 100u + i, WA_FAM_GUMHEAD);
    CHECK(R.n == WA_N && R.full && R.watched == WA_N && R.serial == 7, "the room table is bounded");
    CHECK(WaFind(&R, 100u, WA_FAM_GUMHEAD) == &R.e[0] && R.watched == WA_N, "a known id is found again");
    WaCount(&R, &R.e[0], WA_ORBIT);
    WaCount(&R, &R.e[0], WA_OK);
    WaCount(&R, &R.e[0], WA_KIND_N);
    CHECK(R.ep[WA_ORBIT] == 1 && R.epFam[WA_FAM_GUMHEAD] == 1 && R.e[0].episodes == 1, "counts");
}

int main(void)
{
    TestRule();
    TestTailAgrees();
    TestCascades();
    TestGum();
    TestRestarts();
    TestTwin();
    TestFamilies();
    printf("wander_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
