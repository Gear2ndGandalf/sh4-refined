// v3.83 RZ (R1): native test of src\holdrep_sim.h (test\build_holdrep_test.cmd): the one hold-to-repeat clock of the value rows.
// Replays press / hold / pause / resume sequences at 30 and 60 fps on every row kind (Fine Tune 0.01 %, Enemy Drops 0.05 %,
// a weight tenth 0.1 %, a share 0.5 %, a 100-entry list 1 %) and asserts: one tap = one step; no single frame moves more
// than the cap (1 %); never faster than 25 % a second; after a 300 ms pause the ramp starts from the slow speed (with the
// release seen, and with no call at all in the gap); a new press / the other direction restarts it; a hitch never jumps far;
// holding into a clamp stops once (one buzzer) and reversing works at once; a refused big step is retried as one step.
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include "../src/holdrep_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

typedef struct { long v, lo, hi; int stepMilli, refuseBig, lastN; } Row;  // v in thousandths of a percent
static int Apply(void *ctx, int steps)  // the row: clamps; refuseBig = a share-rounding model (only a single step fits)
{
    Row *r = (Row *)ctx;
    long nv;
    if (r->refuseBig && steps != 1 && steps != -1) return 0;
    nv = r->v + (long)steps * r->stepMilli;
    if (nv < r->lo) nv = r->lo;
    if (nv > r->hi) nv = r->hi;
    if (nv == r->v) return 0;
    r->lastN = (int)((nv - r->v) / r->stepMilli);
    r->v = nv;
    return 1;
}
typedef struct { HrHold h; Row r; unsigned now; int fps, frames, buzzes; long maxFrame; } Sim;
static void Init(Sim *s, int stepMilli, int fps, long start)
{
    memset(s, 0, sizeof *s);
    s->r.stepMilli = stepMilli, s->r.lo = -100000000L, s->r.hi = 100000000L, s->r.v = start;
    s->now = 10000, s->fps = fps;
}
// one frame: held / press, then time moves on (1000 / fps ms, the 30 / 60 fps frame lengths a game gives: 33 / 16 ms)
static long Frame(Sim *s, int held, int press)
{
    const long before = s->r.v;
    const int res = HrFrame(&s->h, held, press, s->now, s->r.stepMilli, Apply, &s->r);
    long d;
    if (res == HR_ENDED) ++s->buzzes;
    d = s->r.v - before;
    if ((d < 0 ? -d : d) > s->maxFrame) s->maxFrame = d < 0 ? -d : d;
    s->now += s->fps == 30 ? 33u : s->fps == 60 ? 16u : 1000u / (unsigned)s->fps;
    ++s->frames;
    return d / s->r.stepMilli;
}
// a hold of ms (the first frame is the press), returns the steps it moved
static long Hold(Sim *s, int dir, unsigned ms, int press)
{
    long n = 0;
    const unsigned t0 = s->now;
    int first = 1;
    while (s->now - t0 < ms) {
        n += Frame(s, dir, first ? press : 0);
        first = 0;
    }
    return n;
}
static long Idle(Sim *s, unsigned ms, int calls)  // the key up for ms: the frames call with held 0, or (calls = 0) nobody calls
{
    const unsigned t0 = s->now;
    if (!calls) {
        s->now += ms;
        return 0;
    }
    while (s->now - t0 < ms) Frame(s, 0, 0);
    return 0;
}

static const int kStep[] = { 10, 50, 100, 500, 1000 };

static void TestTap(void)
{
    int k, f, d;
    for (k = 0; k < 5; ++k)
        for (f = 0; f < 2; ++f)
            for (d = -1; d <= 1; d += 2) {
                Sim s;
                long n;
                Init(&s, kStep[k], f ? 60 : 30, 0);
                n = Frame(&s, d, d);  // press and held in the same frame, then the key is up
                n += Frame(&s, 0, 0);
                CHECK(n == d && s.buzzes == 0, "tap step %d fps %d dir %d: moved %ld", kStep[k], f ? 60 : 30, d, n);
                Init(&s, kStep[k], f ? 60 : 30, 0);
                n = Frame(&s, 0, d);  // a click seen without a held state
                CHECK(n == d, "tap without held, step %d: %ld", kStep[k], n);
                Init(&s, kStep[k], f ? 60 : 30, 0);
                n = Hold(&s, d, 390, d);  // held for 390 ms, then let go: still one step
                n += Frame(&s, 0, 0);
                CHECK(n == d, "a 390 ms hold is one step (step %d, %d fps): %ld", kStep[k], f ? 60 : 30, n);
            }
}

static void TestSpeed(void)
{
    int k, f;
    for (k = 0; k < 5; ++k)
        for (f = 0; f < 2; ++f) {
            Sim s;
            unsigned t;
            long n, nAt1000 = 0, win[512], lastWin = 0, maxWin = 0, steps = 0;
            int i = 0;
            const long capMilli = (long)HrCap(kStep[k]) * kStep[k];
            Init(&s, kStep[k], f ? 60 : 30, 0);
            memset(win, 0, sizeof win);
            n = 0;
            for (t = 0; t < 12000; ) {
                const unsigned t0 = s.now;
                n = Frame(&s, 1, t == 0);
                t += s.now - t0;
                steps += n;
                CHECK(n * kStep[k] <= capMilli, "step %d fps %d: a frame moved %ld milli (cap %ld)", kStep[k], f ? 60 : 30, n * kStep[k], capMilli);
                if (t >= 1000 && !nAt1000) nAt1000 = steps;
                if (i < 512) win[i++] = s.r.v;
            }
            CHECK(nAt1000 >= 2 && nAt1000 <= 9, "step %d: after 1 s %ld steps (slow start)", kStep[k], nAt1000);
            // any 1 s window <= 25 % + one step + one frame's quantum; the end speed is within 10 % of the top
            {
                const int per = f ? 60 : 30, a = per;  // frames in ~1 s
                int j;
                for (j = a; j < i; ++j) {
                    const long w = win[j] - win[j - a];
                    if (w > maxWin) maxWin = w;
                    lastWin = w;
                }
                CHECK(maxWin <= 25000L * 105 / 100 + kStep[k], "step %d fps %d: fastest second %ld milli (top 25000)", kStep[k], per, maxWin);
                CHECK(lastWin >= 20000L, "step %d fps %d: the top speed is reached: %ld milli a second", kStep[k], per, lastWin);
            }
        }
}

// the walk after T ms is a function of time: 30 and 60 fps agree within a few steps
static void TestFps(void)
{
    int k;
    for (k = 0; k < 5; ++k) {
        Sim a, b;
        long na, nb;
        Init(&a, kStep[k], 30, 0), Init(&b, kStep[k], 60, 0);
        na = Hold(&a, 1, 3000, 1);
        nb = Hold(&b, 1, 3000, 1);
        CHECK(na - nb <= 4 + na / 20 && nb - na <= 4 + na / 20, "step %d: 3 s walked %ld at 30 fps, %ld at 60 fps", kStep[k], na, nb);
    }
}

static void TestPause(void)
{
    int k, f;
    for (k = 0; k < 5; ++k)
        for (f = 0; f < 2; ++f) {
            Sim s;
            long n, w;
            int mode;
            for (mode = 0; mode < 4; ++mode) {
                Init(&s, kStep[k], f ? 60 : 30, 0);
                Hold(&s, 1, 4000, 1);  // up to speed
                if (mode == 0) {       // the release is seen for 300 ms, then a new press
                    Idle(&s, 300, 1);
                    n = Hold(&s, 1, 399, 1);
                } else if (mode == 1) {  // nobody calls for 300 ms, the key is still down afterwards (no press seen)
                    Idle(&s, 300, 0);
                    n = Hold(&s, 1, 399, 0);
                } else if (mode == 2) {  // a new press while held (another key, a click): restart
                    n = Hold(&s, 1, 399, 1);
                } else {  // the other direction
                    n = -Hold(&s, -1, 399, -1);
                }
                CHECK(n == 1, "step %d fps %d mode %d: the first 399 ms after the pause moved %ld steps (want 1)", kStep[k], f ? 60 : 30, mode, n);
                w = Hold(&s, mode == 3 ? -1 : 1, 600, 0);  // and 600 ms more: slow (the first repeats), far below the top
                CHECK((w < 0 ? -w : w) <= 8, "step %d fps %d mode %d: 600 ms further moved %ld steps", kStep[k], f ? 60 : 30, mode, w);
            }
            // a hitch of 500 ms inside a hold: one frame never moves more than the cap, the hold starts again
            Init(&s, kStep[k], f ? 60 : 30, 0);
            Hold(&s, 1, 4000, 1);
            s.maxFrame = 0;
            s.now += 200;  // (under the gap: the clock goes on, the cap holds)
            Frame(&s, 1, 0);
            CHECK(s.maxFrame <= (long)HrCap(kStep[k]) * kStep[k], "step %d: a 200 ms hitch moved %ld milli (cap %ld)", kStep[k], s.maxFrame, (long)HrCap(kStep[k]) * kStep[k]);
            s.maxFrame = 0;
            s.now += 500;
            n = Frame(&s, 1, 0);
            CHECK(n == 1 && s.maxFrame <= (long)HrCap(kStep[k]) * kStep[k], "step %d: a 500 ms hitch: one step (%ld)", kStep[k], n);
            // a key repeat (a press edge within 90 ms of the last) does not restart a hold that is going
            Init(&s, kStep[k], f ? 60 : 30, 0);
            Hold(&s, 1, 1500, 1);
            n = 0;
            {
                const long before = s.r.v;
                int j;
                for (j = 0; j < 60; ++j) Frame(&s, 1, 1);  // a press every frame for ~1 s: a repeating key
                n = (s.r.v - before) / kStep[k];
                CHECK(n >= 3, "step %d: a key that repeats its press every frame still walks (%ld steps in 1 s)", kStep[k], n);
            }
        }
}

static void TestClamp(void)
{
    int k, f;
    for (k = 0; k < 5; ++k)
        for (f = 0; f < 2; ++f) {
            Sim s;
            long n, v0;
            Init(&s, kStep[k], f ? 60 : 30, 0);
            s.r.lo = 0, s.r.hi = 100000, s.r.v = 98000;
            Hold(&s, 1, 8000, 1);  // into the 100 % end and on
            CHECK(s.r.v == 100000, "step %d: stopped at %ld", kStep[k], s.r.v);
            CHECK(s.buzzes == 1, "step %d fps %d: one buzzer at the end, got %d", kStep[k], f ? 60 : 30, s.buzzes);
            v0 = s.r.v;
            n = Frame(&s, -1, -1);  // reversing works at once
            CHECK(n == -1 && s.r.v == v0 - kStep[k], "step %d: the reverse press moved %ld", kStep[k], n);
            n = Hold(&s, -1, 1000, 0);
            CHECK(n <= -1 && s.buzzes == 1, "step %d: the reverse hold walks (%ld)", kStep[k], n);
            // let go, press the end again: buzzes once more, a tap is a step or a buzzer, never a wrap
            Frame(&s, 0, 0);
            s.r.v = 100000;
            n = Frame(&s, 1, 1);
            CHECK(n == 0 && s.buzzes == 2 && s.r.v == 100000, "step %d: a tap at the end buzzes (%d)", kStep[k], s.buzzes);
            // a refused big step (share rounding) must not kill the repeat: only single steps fit
            Init(&s, kStep[k], f ? 60 : 30, 0);
            s.r.refuseBig = 1;
            n = Hold(&s, 1, 5000, 1);
            CHECK(s.buzzes == 0 && n > 20, "step %d fps %d: refused big steps: %ld steps, %d buzzers", kStep[k], f ? 60 : 30, n, s.buzzes);
        }
}

static void TestUnits(void)
{
    // the table in each row's own unit: the start is single steps, the top is 25 % a second whatever the step
    int k;
    for (k = 0; k < 5; ++k) {
        const int st = kStep[k];
        CHECK(HrDue(0, st) == 1 && HrDue(399, st) == 1 && HrDue(400, st) == 2, "step %d: the first repeat at 400 ms", st);
        CHECK(HrDue(1000, st) <= 8u, "step %d: 1 s -> %u steps", st, HrDue(1000, st));
        {
            const double top = (double)(HrDue(20000, st) - HrDue(10000, st)) * st / 10.0;  // milli per second
            CHECK(top > 24900.0 && top < 25100.0, "step %d: the top speed %g milli a second", st, top);
        }
        CHECK(HrCap(st) * st <= HR_CAP_MILLI || st > HR_CAP_MILLI, "step %d: the cap", st);
    }
    CHECK(HrCap(10) == 100 && HrCap(50) == 20 && HrCap(100) == 10 && HrCap(500) == 2 && HrCap(1000) == 1 && HrCap(100000) == 1, "caps");
}

int main(void)
{
    TestUnits();
    TestTap();
    TestSpeed();
    TestFps();
    TestPause();
    TestClamp();
    printf("holdrep_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
