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
#include "../src/ma_sim.h"      // v3.84 MO: the mouse hold on a cycle arrow (TestMouse)
#include "../src/volbar_sim.h"  // v3.99.0 SMALL: the volume bars' step (TestBars)
#include "../src/steprep_sim.h" // v3.84 MO: Opacity's flipped step (TestOpacity)
#include "../src/hbhud_sim.h"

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

// ---------------------------------------------------------------- v3.84 MO: the mouse holds a cycle arrow (INV_MOUSE section 3)
// One game frame: the page input (not during a slide) reaches 0x525E41 only when one of the cursor row's three rect flags is set
// (MaGate = MaPageClick's answer), then calls the row input when that answers 1 or the pad holds Left / Right; the row input reads
// press = flag && click edge (WtPressDir; a pad press first) and held = the pad's 0x5542A0, else MaDir (WtHeldDir); a hold row
// runs HrFrame, any other row steps on a press only. Then the row draw's MaCheck.
typedef struct { Sim s; MaHold m; int lp, row, wasDown, gates, stockDiff, calls, unfocus, noDraw, wasOl; unsigned lastDraw; } MSim;  // v3.84 FIX3: + focus, draw
enum { ON_NONE = 0, ON_LEFT = -1, ON_RIGHT = 1, ON_VALUE = 2 };
static void MInit(MSim *x, int stepMilli, int fps)
{
    memset(x, 0, sizeof *x);
    Init(&x->s, stepMilli, fps, 0);
    x->lp = 23, x->row = 4;
    x->lastDraw = x->s.now, x->wasOl = 1;  // (Options drawn: an open page)
}
static void Tick(Sim *s) { s->now += s->fps == 30 ? 33u : 16u, ++s->frames; }
static long MFrame(MSim *x, int button, int on, int holdRow, int busy, int ol, int pad)
{
    const int edge = button && !x->wasDown;
    MaIn in;
    int called = 0, gate;
    long n = 0;
    x->wasDown = button;
    if (ol && !x->wasOl) MaOptionsOpen(&x->m);  // v3.84 FIX3: Options opened again (ResetPages)
    x->wasOl = ol;
    in.on = ol, in.button = button, in.edge = edge, in.flagL = on == ON_LEFT, in.flagR = on == ON_RIGHT;
    in.lp = x->lp, in.row = x->row, in.busy = busy, in.holdRow = edge ? holdRow : 0;
    in.front = !x->unfocus, in.drawAge = x->s.now - x->lastDraw;  // v3.84 FIX3: the age at the page input (the last frame's draw)
    if (!busy && ol) {
        if (on != ON_NONE) {
            gate = MaGate(&x->m, &in);
            ++x->gates;
            if (!!gate != !!edge) ++x->stockDiff;  // where the answer differs from the stock click edge
            called = gate;
        }
        if (pad) called = 1;  // 0x525E4E: the held pad directions
    }
    if (called) {
        const int press = (in.flagR && edge) - (in.flagL && edge);
        const int held = pad ? pad : MaDir(&x->m, &in);
        ++x->calls;
        if (holdRow) n = Frame(&x->s, held, press);
        else {
            if (press) Apply(&x->s.r, press), n = press;
            Tick(&x->s);
        }
    } else Tick(&x->s);
    if (ol && !x->noDraw) {  // the row draw (FcFrameNote): the stamp, then the check
        x->lastDraw = x->s.now, in.drawAge = 0;
        MaCheck(&x->m, &in);
    }
    MaFrameEnd(&x->m, !x->unfocus, x->s.now - x->lastDraw);  // v3.84 FIX3: FrameEndC -> MaFrameTick, every frame
    return n;
}
// the button held on one place for ms (the first frame is the click when it was up), returns the steps
static long MHold(MSim *x, int on, unsigned ms, int holdRow)
{
    long n = 0;
    const unsigned t0 = x->s.now;
    while (x->s.now - t0 < ms) n += MFrame(x, 1, on, holdRow, 0, 1, 0);
    return n;
}
static void MUp(MSim *x, unsigned ms, int on)  // the button up for ms (frames run, the page input sees no click)
{
    const unsigned t0 = x->s.now;
    while (x->s.now - t0 < ms) MFrame(x, 0, on, 1, 0, 1, 0);
}
static void TestMouse(void)
{
    int k, f, d;
    for (k = 0; k < 5; ++k)
        for (f = 0; f < 2; ++f) {
            const int fps = f ? 60 : 30, st = kStep[k];
            MSim x, y;
            long n, m;
            // 1. click + release in one frame = 1 step; a 390 ms hold = 1 step; the first repeat at 400 ms; 1 s held = 2..8
            for (d = -1; d <= 1; d += 2) {
                MInit(&x, st, fps);
                n = MFrame(&x, 1, d, 1, 0, 1, 0);
                MUp(&x, 300, d);
                CHECK(n == d && x.s.r.v == d * st, "M1 step %d fps %d: a click = one step (%ld)", st, fps, n);
                MInit(&x, st, fps);
                n = MHold(&x, d, 390, 1);
                CHECK(n == d, "M1 step %d fps %d: a 390 ms hold = 1 step (%ld)", st, fps, n);
                n += MHold(&x, d, 60, 1);  // (a 33 ms frame: the 400 ms frame falls in 390 .. 450)
                CHECK(n == 2 * d, "M1 step %d fps %d: the first repeat by 450 ms (%ld)", st, fps, n);
                MInit(&x, st, fps);
                n = MHold(&x, d, 1000, 1) * d;
                CHECK(n >= 2 && n <= 8, "M1 step %d fps %d: 1 s held = %ld steps", st, fps, n);
            }
            // 2. the same count as the pad for the same hold, no call over the cap, no second over 25 % (+5 %)
            MInit(&x, st, fps);
            Init(&y.s, st, fps, 0);
            n = MHold(&x, ON_RIGHT, 6000, 1);
            m = Hold(&y.s, 1, 6000, 1);
            CHECK(n == m, "M2 step %d fps %d: mouse %ld steps, pad %ld", st, fps, n, m);
            CHECK(x.s.maxFrame <= (long)HrCap(st) * st, "M2 step %d fps %d: a frame moved %ld milli", st, fps, x.s.maxFrame);
            {
                long v0, win = 0;
                unsigned t0;
                MInit(&x, st, fps);
                MHold(&x, ON_RIGHT, 5000, 1);
                v0 = x.s.r.v, t0 = x.s.now;
                MHold(&x, ON_RIGHT, 1000, 1);
                win = x.s.r.v - v0;
                CHECK(win <= 25000L * 105 / 100 + st, "M2 step %d fps %d: a held second moved %ld milli (%u ms)", st, fps, win, x.s.now - t0);
            }
            // 3. the cursor off the arrow for one frame = disarm; back on it with the button down = nothing until a new click
            MInit(&x, st, fps);
            MHold(&x, ON_RIGHT, 1500, 1);
            m = x.s.r.v;
            MFrame(&x, 1, ON_NONE, 1, 0, 1, 0);
            n = MHold(&x, ON_RIGHT, 2000, 1);
            CHECK(n == 0 && x.s.r.v == m, "M3 step %d fps %d: back on the arrow without a click moved %ld", st, fps, n);
            MFrame(&x, 1, ON_VALUE, 1, 0, 1, 0);  // (onto the value rect: the site runs, the arm's flag is off)
            n = MHold(&x, ON_RIGHT, 500, 1);
            CHECK(n == 0, "M3 step %d fps %d: via the value rect moved %ld", st, fps, n);
            MUp(&x, 300, ON_RIGHT);
            n = MHold(&x, ON_RIGHT, 390, 1);
            CHECK(n == 1, "M3 step %d fps %d: a new click = 1 step (%ld)", st, fps, n);
            // 4. a drag onto an arrow with the button down = 0; a click on the value rect then a drag onto an arrow = 0
            MInit(&x, st, fps);
            MFrame(&x, 1, ON_NONE, 1, 0, 1, 0);
            n = MHold(&x, ON_LEFT, 2000, 1);
            CHECK(n == 0, "M4 step %d fps %d: a drag onto the arrow moved %ld", st, fps, n);
            MInit(&x, st, fps);
            n = MHold(&x, ON_VALUE, 200, 1);
            n += MHold(&x, ON_RIGHT, 2000, 1);
            CHECK(n == 0, "M4 step %d fps %d: value rect click then a drag moved %ld", st, fps, n);
            // 5. another row / page, a slide, Options closed while held: disarm, 0 steps; the next click = 1 step, slow start
            {
                int c;
                for (c = 0; c < 4; ++c) {
                    MInit(&x, st, fps);
                    MHold(&x, ON_RIGHT, 1200, 1);
                    m = x.s.r.v;
                    if (c == 0) x.row = 5;
                    if (c == 1) x.lp = 24;
                    if (c == 2) MFrame(&x, 1, ON_RIGHT, 1, 1, 1, 0);  // a frame of a slide (busy)
                    if (c == 3) MFrame(&x, 1, ON_RIGHT, 1, 0, 0, 0);  // Options closed
                    n = MHold(&x, ON_RIGHT, 1500, 1);
                    CHECK(n == 0 && x.s.r.v == m, "M5.%d step %d fps %d: held on moved %ld", c, st, fps, n);
                    MUp(&x, 300, ON_RIGHT);
                    n = MHold(&x, ON_RIGHT, 390, 1);
                    CHECK(n == 1, "M5.%d step %d fps %d: the next click = %ld steps (want 1)", c, st, fps, n);
                }
            }
            // 6. release 300 ms, click again: the first 399 ms = 1 step (no jump); release 100 ms, click: a restart, 1 step
            {
                int g;
                const unsigned gap[2] = { 300, 100 };
                for (g = 0; g < 2; ++g) {
                    MInit(&x, st, fps);
                    MHold(&x, ON_RIGHT, 3000, 1);
                    MUp(&x, gap[g], ON_RIGHT);
                    n = MHold(&x, ON_RIGHT, 399, 1);
                    CHECK(n == 1, "M6 step %d fps %d gap %u: the first 399 ms after the pause = %ld steps", st, fps, gap[g], n);
                    n = MHold(&x, ON_RIGHT, 600, 1);
                    CHECK(n <= 8, "M6 step %d fps %d gap %u: 600 ms further = %ld steps (slow)", st, fps, gap[g], n);
                }
            }
            // 7. into the end: 1 buzzer; up 300 ms; click the same arrow: 1 buzzer (stopMs); the other arrow walks at once
            MInit(&x, st, fps);
            x.s.r.lo = 0, x.s.r.hi = 100000, x.s.r.v = 98000;
            MHold(&x, ON_RIGHT, 8000, 1);
            CHECK(x.s.r.v == 100000 && x.s.buzzes == 1, "M7 step %d fps %d: at %ld, %d buzzers (want 1)", st, fps, x.s.r.v, x.s.buzzes);
            MUp(&x, 300, ON_RIGHT);
            MHold(&x, ON_RIGHT, 1000, 1);
            CHECK(x.s.buzzes == 2 && x.s.r.v == 100000, "M7 step %d fps %d: a new click at the end: %d buzzers (want 2)", st, fps, x.s.buzzes);
            MUp(&x, 100, ON_LEFT);
            n = MFrame(&x, 1, ON_LEFT, 1, 0, 1, 0);
            CHECK(n == -1 && x.s.buzzes == 2, "M7 step %d fps %d: the other arrow walks at once (%ld)", st, fps, n);
            // 8. a row that does not repeat: a held click = 1 step; the site's answer = the stock click edge on every frame
            MInit(&x, st, fps);
            n = MHold(&x, ON_RIGHT, 4000, 0);
            MUp(&x, 300, ON_RIGHT);
            n += MHold(&x, ON_LEFT, 2500, 0);
            CHECK(n == 0 && x.s.r.v == 0 && x.stockDiff == 0 && x.gates > 100, "M8 step %d fps %d: %ld, %d answers off the stock",
                  st, fps, n, x.stockDiff);
            // 9. the pad held and the mouse held: the pad's direction, one row-input call a frame, never over the cap
            MInit(&x, st, fps);
            MFrame(&x, 1, ON_RIGHT, 1, 0, 1, 0);
            {
                const unsigned t0 = x.s.now;
                const int calls0 = x.calls, fr0 = x.s.frames;
                n = 0;
                while (x.s.now - t0 < 3000) n += MFrame(&x, 1, ON_RIGHT, 1, 0, 1, -1);
                CHECK(n < 0 && x.calls - calls0 == x.s.frames - fr0 && x.s.maxFrame <= (long)HrCap(st) * st,
                      "M9 step %d fps %d: pad Left + mouse Right moved %ld", st, fps, n);
            }
        }
    {  // v3.84 FIX3 (Codex MO-FOCUS-001): focus loss / Options no longer drawn end a hold; no resume without a new click
        int k2, f2;
        for (k2 = 0; k2 < 5; ++k2)
            for (f2 = 0; f2 < 2; ++f2) {
                const int fps = f2 ? 60 : 30, st = kStep[k2];
                MSim x;
                long n, m;
                // F1. KeepActive: the game behind another window keeps drawing Options, the button stays down on the arrow
                MInit(&x, st, fps);
                MHold(&x, ON_RIGHT, 1200, 1);
                CHECK(x.m.dir == 1, "F1 step %d fps %d: armed before the focus loss", st, fps);
                m = x.s.r.v;
                x.unfocus = 1;
                n = MHold(&x, ON_RIGHT, 2000, 1);
                CHECK(n == 0 && x.s.r.v == m && x.m.dir == 0, "F1 step %d fps %d: unfocused held moved %ld", st, fps, n);
                x.unfocus = 0;  // focus back, the button still down: no resume
                n = MHold(&x, ON_RIGHT, 1500, 1);
                CHECK(n == 0 && x.s.r.v == m, "F1 step %d fps %d: focus back, still held, moved %ld", st, fps, n);
                MUp(&x, 300, ON_RIGHT);
                n = MHold(&x, ON_RIGHT, 390, 1);
                CHECK(n == 1, "F1 step %d fps %d: the next click = %ld steps (want 1)", st, fps, n);
                // F2. a click while unfocused: the stock answer (one step), no arm
                MInit(&x, st, fps);
                x.unfocus = 1;
                n = MHold(&x, ON_RIGHT, 2000, 1);
                CHECK(n == 1 && x.m.dir == 0 && x.stockDiff == 0, "F2 step %d fps %d: an unfocused click held = %ld (want 1), armed %d",
                      st, fps, n, x.m.dir);
                // F3. Options stops being drawn while the page input still asks (the hold must not live on the input alone)
                MInit(&x, st, fps);
                MHold(&x, ON_RIGHT, 1200, 1);
                m = x.s.r.v;
                x.noDraw = 1;
                {  // the hold ends within MA_DRAW_GAP (+ two frames) of the last draw
                    const unsigned t0 = x.s.now;
                    while (x.m.dir && x.s.now - t0 < 2000) MFrame(&x, 1, ON_RIGHT, 1, 0, 1, 0);
                    CHECK(x.m.dir == 0 && x.s.now - t0 <= MA_DRAW_GAP + 2 * 33u, "F3 step %d fps %d: undrawn, armed %d after %u ms",
                          st, fps, x.m.dir, x.s.now - t0);
                }
                x.noDraw = 0, m = x.s.r.v;
                n = MHold(&x, ON_RIGHT, 1500, 1);
                CHECK(n == 0 && x.s.r.v == m, "F3 step %d fps %d: drawn again, still held, moved %ld", st, fps, n);
                // F4. Options closed (no page input, no draw: only the frame end runs), reopened with the button down: no resume
                MInit(&x, st, fps);
                MHold(&x, ON_RIGHT, 1200, 1);
                m = x.s.r.v;
                {
                    const unsigned t0 = x.s.now;
                    while (x.s.now - t0 < 300) {
                        Tick(&x.s);
                        MaFrameEnd(&x.m, 1, x.s.now - x.lastDraw);
                    }
                }
                CHECK(x.m.dir == 0, "F4 step %d fps %d: the frame end kept the hold after Options closed", st, fps);
                x.lastDraw = x.s.now;
                n = MHold(&x, ON_RIGHT, 1500, 1);
                CHECK(n == 0 && x.s.r.v == m, "F4 step %d fps %d: reopened, still held, moved %ld", st, fps, n);
            }
        {  // F5. the rule itself (the frame end and MaLive's edges)
            MaHold h;
            h.dir = 1, h.lp = 23, h.row = 4;
            MaFrameEnd(&h, 1, 0);
            CHECK(h.dir == 1, "F5 in front, drawn now: kept");
            MaFrameEnd(&h, 1, MA_DRAW_GAP);
            CHECK(h.dir == 1, "F5 drawn %u ms ago: kept", MA_DRAW_GAP);
            MaFrameEnd(&h, 1, MA_DRAW_GAP + 1);
            CHECK(h.dir == 0, "F5 not drawn for %u ms: ended", MA_DRAW_GAP + 1);
            h.dir = -1;
            MaFrameEnd(&h, 0, 0);
            CHECK(h.dir == 0, "F5 not in front: ended");
            h.dir = 1;
            MaFrameEnd(&h, 1, 0xFFFFFFFFu);
            CHECK(h.dir == 0, "F5 never drawn: ended");
            CHECK(!MaLive(0, 0) && !MaLive(1, MA_DRAW_GAP + 1) && MaLive(1, 0), "F5 MaLive");
        }
    }
    {  // the hold kinds: the rows whose input runs the clock and repeats with the pad
        CHECK(MaHoldKind(MAK_WEIGHT) && MaHoldKind(MAK_SHARE) && MaHoldKind(MAK_CHANCE_VALUE) && MaHoldKind(MAK_NUMBER), "hold kinds");
        CHECK(!MaHoldKind(MAK_OTHER) && !MaHoldKind(MAK_CHANCE_PICKER) && !MaHoldKind(MAK_CHANCE_ACTION), "no-hold kinds");
    }
}

// ---------------------------------------------------------------- v3.99.0 SMALL: the volume bars under a held arrow
// one frame of MaPageClick on a bar row (0x525E41) and the bar's input: the click edge steps by the stock input, a due frame by ours
typedef struct { MaHold m; HrHold c; int seg, was, sounds; unsigned now; } BSim;
static int BFrame(BSim *b, int button, int on, int bar, int padHeld, int ms)
{
    const int edge = button && !b->was, seg0 = b->seg;
    int due = 0, s;
    MaIn in;
    b->was = button, b->now += (unsigned)ms;
    in.on = 1, in.button = button, in.edge = edge, in.flagL = on == ON_LEFT, in.flagR = on == ON_RIGHT, in.lp = 7, in.row = 1, in.busy = 0;
    in.holdRow = edge ? MaHoldKind(bar ? MAK_BAR : MAK_OTHER) : 0, in.front = 1, in.drawAge = 0;
    if (on != ON_NONE) {
        MaGate(&b->m, &in);
        due = MaBarDue(&b->c, &b->m, bar, edge, padHeld, b->now);
    }
    if (on != ON_NONE && ((edge && on != ON_VALUE) || due)) {
        s = VbSegStep(b->seg, on == ON_LEFT);
        if (s >= 0) b->seg = s, ++b->sounds;
    }
    MaCheck(&b->m, &in);
    return b->seg - seg0;
}
static int BHold(BSim *b, int on, int bar, int padHeld, int total, int ms)
{
    int n = 0, t;
    for (t = 0; t < total; t += ms) n += BFrame(b, 1, on, bar, padHeld, ms);
    return n;
}
static void TestBars(void)
{
    static const int kMs[4] = { 33, 16, 8, 5 };
    int f, d;
    for (f = 0; f < 4; ++f)
        for (d = -1; d <= 1; d += 2) {
            const int ms = kMs[f], from = d > 0 ? 0 : VB_SEGS, end = VB_SEGS - from;
            BSim b;
            Sim o;
            int n;
            long m;
            memset(&b, 0, sizeof b);
            b.seg = from, b.now = 1000;
            n = BHold(&b, d, 1, 0, 380, ms);
            CHECK(n == d, "B1 %d ms: a click = one step (%d)", ms, n);
            n += BHold(&b, d, 1, 0, 100, ms);
            CHECK(n == 2 * d, "B1 %d ms: the first repeat after 400 ms (%d)", ms, n);
            BHold(&b, d, 1, 0, 6000, ms);
            CHECK(b.seg == end && b.sounds == VB_SEGS, "B2 %d ms: stops at the end (%d, %d sounds)", ms, b.seg, b.sounds);
            // the other rows' speed: a 10 % step row with the pad, 2 s
            memset(&b, 0, sizeof b);
            b.seg = from, b.now = 1000;
            n = BHold(&b, d, 1, 0, 2000, ms);
            Init(&o, MA_BAR_MILLI, ms == 33 ? 30 : 60, 0);
            m = Hold(&o, 1, 2000, 1);
            CHECK(n * d >= m - 1 && n * d <= m + 1 && n * d >= 4, "B3 %d ms: %d steps in 2 s, the other rows %ld", ms, n * d, m);
            // off the arrow: nothing, and no resume; released: a new click is one step again
            BFrame(&b, 1, ON_NONE, 1, 0, ms);
            n = BHold(&b, d, 1, 0, 2000, ms);
            CHECK(n == 0, "B4 %d ms: back on the arrow without a click: %d", ms, n);
            b.seg = 5;
            BFrame(&b, 0, d, 1, 0, ms);
            n = BHold(&b, d, 1, 0, 380, ms);
            CHECK(n == d, "B5 %d ms: a new click = one step (%d)", ms, n);
            BFrame(&b, 0, d, 1, 0, ms);
            CHECK(b.m.dir == 0 && BFrame(&b, 0, d, 1, 0, 2000) == 0, "B5 %d ms: released", ms);
            // the pad held as well: its own repeat only; another row: one step a click
            b.seg = 5;
            n = BHold(&b, d, 1, 1, 1500, ms);
            CHECK(n == d, "B6 %d ms: the pad held too: %d of ours (want the click)", ms, n);
            BFrame(&b, 0, d, 1, 0, ms), b.seg = 5;
            n = BHold(&b, d, 0, 0, 1500, ms);
            CHECK(n == d, "B7 %d ms: no bar row: %d", ms, n);
        }
}

// v3.84 MO: Opacity (hudbars.inc HbxRowIn): the step runs on the flipped index n - 1 - v, so Right raises the percentage
static int OpStep(SrHold *h, int v, int dir, unsigned now, int *buzz)  // HbxRowIn's formula on SrStep (StepRepValue's core)
{
    const int n = HBO_N;
    const int nv = SrStep(h, 77, n - 1 - v, n, 0, dir, now, buzz);
    return nv >= 0 ? n - 1 - nv : v;
}
static void TestOpacity(void)
{
    SrHold h;
    int v, buzz, ok;
    unsigned now = 5000;
    memset(&h, 0, sizeof h);
    v = HboFromPct(50, &ok);
    v = OpStep(&h, v, 1, now += 300, &buzz);
    CHECK(HboPct(v) == 60 && !buzz, "Opacity: Right from 50 %% -> %d %%", HboPct(v));
    v = OpStep(&h, v, -1, now += 300, &buzz);
    v = OpStep(&h, v, -1, now += 300, &buzz);
    CHECK(HboPct(v) == 40, "Opacity: Left twice from 60 %% -> %d %%", HboPct(v));
    v = HBO_DEF;
    CHECK(HboPct(v) == 100, "Opacity: the default is 100 %% (value 0, unchanged)");
    v = OpStep(&h, v, 1, now += 300, &buzz);
    CHECK(HboPct(v) == 100 && buzz, "Opacity: Right at 100 %% buzzes (%d %%)", HboPct(v));
    v = HboFromPct(10, &ok);
    CHECK(v == HBO_N - 1, "Opacity: 10 %% is still value 9 (the stored word unchanged)");
    v = OpStep(&h, v, -1, now += 300, &buzz);
    CHECK(HboPct(v) == 10 && buzz, "Opacity: Left at 10 %% buzzes");
    v = OpStep(&h, v, 1, now += 300, &buzz);
    CHECK(HboPct(v) == 20, "Opacity: Right from 10 %% -> %d %%", HboPct(v));
}

int main(void)
{
    TestUnits();
    TestTap();
    TestSpeed();
    TestFps();
    TestPause();
    TestClamp();
    TestMouse();
    TestBars();  // v3.99.0 SMALL
    TestOpacity();
    printf("holdrep_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
