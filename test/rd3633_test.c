// v3.63.3 RD3633: native test of src\streamclock_sim.h (the stream clock that Room 302's radio is timed by),
// test\build_rd3633_test.cmd.
// 1. At 30 (and for a rate out of range) RdClockStep is the stock `inc` bit for bit: 200000 ticks of random kind states
//    (1 plays, 0 none, 2 paused), the level and the remainder compared with the stock count every tick.
// 2. At 60 / 120 / 180 the level counts 30 Hz ticks of real time: 10 s of play give exactly 300 (the stock: 600 / 1200 /
//    1800), pauses hold it, a stop zeroes the remainder, rate switches (the rate guard's 180 -> 120 -> 60, an overlay at
//    30) keep it exact.
// 3. The radio's broadcasts (the eight sequences of decomp src/event/ev_4d9770.c, their line times): EventVoiceSeek
//    0x4D2040 fed with the getter's time (0x40D390: level x 100 / 30, x 0.01) every tick. v3.63.2 ends each after
//    30 / N of its length; v3.63.3 within a 30 Hz tick of its length at every rate, as the stock game at 30.
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../src/streamclock_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// the stock count of one tick (SndMgr::FrameUpdate 0x410930..0x410941)
static int StockTick(int level, int state)
{
    if (state == 1) return level + 1;
    if (state == 0) return 0;
    return level;
}
// the patched tick as the cave runs it: RdClockTick (state 1: RdClockStep) then the stock zero / hold for the others
static int FixedTick(int level, int *acc, int state, int rate)
{
    if (state == 1) return RdClockStep(level, acc, rate);
    RdClockIdle(acc, state);
    return StockTick(level, state);
}

static void TestStockAt30(void)
{
    static const int rates[] = { 30, 0, -5, 29, 1001, 100000 };
    int r;
    for (r = 0; r < (int)(sizeof rates / sizeof rates[0]); ++r) {
        int i, stock = 0, fixed = 0, acc = 0, bad = 0;
        srand(1234 + r);
        for (i = 0; i < 200000; ++i) {
            const int x = rand() % 100, state = x < 80 ? 1 : x < 90 ? 2 : 0;
            stock = StockTick(stock, state);
            fixed = FixedTick(fixed, &acc, state, rates[r]);
            if (stock != fixed || acc != 0) ++bad;
        }
        CHECK(bad == 0, "rate %d: %d tick(s) differ from the stock count (the last %d against %d)", rates[r], bad, fixed, stock);
    }
}

// n ticks at rate with state
static int Run(int level, int *acc, int state, int rate, int n)
{
    int i;
    for (i = 0; i < n; ++i) level = FixedTick(level, acc, state, rate);
    return level;
}
static void TestRates(void)
{
    static const int rates[] = { 60, 120, 180 };
    int r;
    for (r = 0; r < 3; ++r) {
        const int N = rates[r];
        int acc = 0, level = Run(0, &acc, 1, N, 10 * N), stock = 0, i;
        for (i = 0; i < 10 * N; ++i) stock = StockTick(stock, 1);
        CHECK(level == 300 && acc == 0, "%d: 10 s of play count %d 30 Hz ticks (remainder %d), want 300", N, level, acc);
        CHECK(stock == 10 * N, "%d: the stock count %d (the bug: %d x the 30 Hz count)", N, stock, N / 30);
        level = Run(level, &acc, 1, N, 1);  // a part of a tick: the remainder holds it
        CHECK(level == 300 && acc == RD_UNIT * 30 / N, "%d: one tick more is 30 / %d of a 30 Hz tick (level %d, remainder %d)", N,
              N, level, acc);
        level = Run(level, &acc, 2, N, 5 * N);  // paused: level and remainder held
        CHECK(level == 300 && acc == RD_UNIT * 30 / N, "%d: a pause holds the level and the remainder (%d, %d)", N, level, acc);
        level = Run(level, &acc, 1, N, N / 30 - 1);  // the rest of that 30 Hz tick
        CHECK(level == 301 && acc == 0, "%d: the paused part completes a tick after the pause (%d, %d)", N, level, acc);
        level = Run(level, &acc, 1, N, 1);
        level = Run(level, &acc, 0, N, 1);  // the stream gone: the game zeroes the level, the remainder starts anew
        CHECK(level == 0 && acc == 0, "%d: a stop zeroes both (%d, %d)", N, level, acc);
    }
    {  // the rate guard's steps and an overlay at 30, with parts of a tick across each switch
        int acc = 0, level = 0;
        level = Run(level, &acc, 1, 180, 2 * 180 + 3);  // 2 s + 3 ticks (1 / 2 of a tick)
        level = Run(level, &acc, 1, 120, 3 * 120 + 1);  // 3 s + 1 tick (1 / 4)
        level = Run(level, &acc, 1, 60, 60 + 1);        // 1 s + 1 tick (1 / 2): 1 / 2 + 1 / 4 + 1 / 2 = 1 1/4
        CHECK(level == 30 * 6 + 1, "rate switches: 6 s and 1 1/4 tick count %d (want %d)", level, 30 * 6 + 1);
        CHECK(acc == RD_UNIT / 4, "rate switches: the part of a tick across them kept (%d, want %d)", acc, RD_UNIT / 4);
        level = Run(level, &acc, 1, 30, 30);  // an overlay at 30: one a tick, the quarter tick kept
        CHECK(level == 30 * 7 + 1 && acc == RD_UNIT / 4, "an overlay at 30 after them: %d, remainder %d", level, acc);
        level = Run(level, &acc, 1, 180, 180 + 5);  // 1 s + 5 / 6 of a tick: with the quarter, 1 1/12 ticks
        CHECK(level == 30 * 8 + 2 && acc == RD_UNIT / 12, "back at 180: %d (want %d), remainder %d", level, 30 * 8 + 2, acc);
    }
    {  // rates that do not divide 151200 (not game rates): within half a part a tick (the rounding of RdClockParts)
        static const int odd[] = { 59, 61, 143, 165, 997 };
        int i;
        for (i = 0; i < 5; ++i) {
            const int acc0 = 0, ticks = 60 * odd[i];
            int acc = acc0, level = Run(0, &acc, 1, odd[i], ticks);
            const double most = 1.0 + 0.5 * ticks / RD_UNIT;
            CHECK(fabs(level - 1800.0) <= most, "%d: a minute of play counts %d 30 Hz ticks (want 1800 +- %.1f)", odd[i], level, most);
        }
    }
}

// ---------------------------------------------------------------- 3. the radio's broadcasts
typedef struct { float t[9]; int n; const char *what; } Seq;
static const Seq kSeq[] = {
    { { 5.75f, 5.0f, 4.5f, 3.5f, 4.0f }, 5, "0x61B95C (sound 0x2742)" },
    { { 7.25f, 6.75f }, 2, "0x61B98C (sound 0x2741)" },
    { { 5.25f, 3.75f }, 2, "0x61B9A4 (sound 0x2745)" },
    { { 5.5f, 8.0f }, 2, "0x61B9BC (sound 0x2743)" },
    { { 6.0f, 5.25f, 6.0f }, 3, "0x61B9D4 (sound 0x273F)" },
    { { 2.75f, 7.5f }, 2, "0x61B9F4 (sound 0x2740)" },
    { { 3.5f, 3.5f, 5.5f, 2.0f, 2.0f, 2.0f }, 6, "0x61BA60 (record 0x13, sound 0x274C)" },
    { { 0.5f, 2.5f, 6.0f, 3.7f, 3.5f, 5.0f, 3.0f, 4.0f }, 8, "0x61BAC8 (record 0x26, sound 0x274D)" },
};
// EventVoiceSeek 0x4D2040: 1 = a line holds this time, 0 = past the last line (the sequence ends, its stream fades out)
static int Seek(const Seq *s, float time)
{
    float left = time;
    int i;
    for (i = 0; i < s->n; ++i) {
        const float rest = left - s->t[i];
        if (rest < 0.0f) return 1;
        left = rest;
    }
    return 0;
}
// real seconds until the sequence ends at rate N (fixed = the v3.63.3 count; 0 = v3.63.2's tick count)
static double EndsAfter(const Seq *s, int N, int fixed)
{
    int level = 0, acc = 0, tick;
    for (tick = 1; tick < 1000 * N; ++tick) {
        level = fixed ? FixedTick(level, &acc, 1, N) : StockTick(level, 1);
        if (!Seek(s, RdClockSeconds(level))) return (double)tick / N;
    }
    return -1.0;
}
static void TestRadio(void)
{
    static const int rates[] = { 30, 60, 120, 180 };
    int q, r, i;
    for (q = 0; q < (int)(sizeof kSeq / sizeof kSeq[0]); ++q) {
        const Seq *s = &kSeq[q];
        double len = 0.0, at30;
        for (i = 0; i < s->n; ++i) len += s->t[i];
        at30 = EndsAfter(s, 30, 0);
        CHECK(at30 >= len - 1e-6 && at30 <= len + 1.0 / 30 + 1e-6, "%s: the stock game at 30 ends it after %.3f s (lines %.2f s)",
              s->what, at30, len);
        for (r = 0; r < 4; ++r) {
            const int N = rates[r];
            const double old = EndsAfter(s, N, 0), now = EndsAfter(s, N, 1);
            CHECK(fabs(now - at30) <= 1.0 / 30 + 1e-6, "%s at %d: v3.63.3 ends it after %.3f s, the stock 30 after %.3f s",
                  s->what, N, now, at30);
            if (N > 30)
                CHECK(fabs(old - at30 * 30.0 / N) <= 1.0 / 30 + 1e-6, "%s at %d: v3.63.2 ended it after %.3f s (30 / N of %.3f)",
                      s->what, N, old, at30);
            if (q == 7 && N == 180)
                printf("  %s at 180: v3.63.2 stops it after %.2f s, v3.63.3 after %.2f s (the stock 30: %.2f s)\n", s->what, old,
                       now, at30);
        }
    }
}

int main(void)
{
    TestStockAt30();
    TestRates();
    TestRadio();
    printf("%s: %d check(s), %d failed\n", g_fail ? "FAIL" : "PASS", g_n, g_fail);
    return g_fail ? 1 : 0;
}
