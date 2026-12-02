// v3.64 SN364: native test of src\sniffer_sim.h (test\build_sniffer_test.cmd): the Sniffer Dog's rate rows (their stock
// bytes, the scale), its blocked test modelled at 30 / 60 / 120 / 180 with the stock limit (the cause: every run "blocked"
// at 120 and 180) and with the converted one (the same decision as at 30 at every rate, a wall still a wall), its turn and
// its circling offset per second at every rate, and the dog watch (a spin on the spot, the stock hunt, a run, a clock
// going back, bad numbers). v3.64 FIX1 R1: its bark / growl rolls (the stock `mov ecx, m`, m x N / 30, the same mean wait
// and chance a second, the game's own rand sequence).
#include <stdio.h>
#include <stdlib.h>
#include "../src/sniffer_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static const int kRates[4] = { 30, 60, 120, 180 };

// ---------------------------------------------------------------- the rows
static void TestRows(void)
{
    // the call bytes read from the stock exe (SH4Decomp orig/sh4.exe) at each call of 0x48D560
    static const unsigned char kStock[SN_NTURN][5] = {
        { 0xE8, 0x88, 0xE6, 0xFF, 0xFF }, { 0xE8, 0xAB, 0xD3, 0xFF, 0xFF }, { 0xE8, 0x3F, 0xB1, 0xFF, 0xFF } };
    int i;
    unsigned char b[5];
    for (i = 0; i < SN_NRATE; ++i) {
        const unsigned addr = kSnRate[i].orig[2] | kSnRate[i].orig[3] << 8 | kSnRate[i].orig[4] << 16 | (unsigned)kSnRate[i].orig[5] << 24;
        CHECK(kSnRate[i].dbl ? kSnRate[i].orig[0] == 0xDC && kSnRate[i].orig[1] == 0x1D
                             : kSnRate[i].orig[0] == 0xD9 && kSnRate[i].orig[1] == 0x05, "%08X: its opcode", kSnRate[i].va);
        CHECK(addr >= 0x5B7000 && addr < 0x5BC000, "%08X reads .rdata (%08X)", kSnRate[i].va, addr);
        CHECK(kSnRate[i].v30 > 0.0, "%08X: a positive stock value", kSnRate[i].va);
    }
    for (i = 0; i < SN_NTURN; ++i) {
        SnCallBytes(kSnTurn[i].va, SN_TURN_FN, b);
        CHECK(!memcmp(b, kStock[i], 5), "%08X: the stock call of 0x48D560", kSnTurn[i].va);
    }
    CHECK(SnScale(30) == 1.0 && SnScale(60) == 0.5 && SnScale(120) == 0.25 && fabs(SnScale(180) - 1.0 / 6.0) < 1e-15 &&
          SnScale(90) == 1.0 && SnScale(0) == 1.0, "the scale: 30 / N in the tables, else stock");
}

// ---------------------------------------------------------------- the run and the blocked test
static void TestRun(void)
{
    int k, f, t;
    for (k = 0; k < 4; ++k) {  // its run covers the same ground a second at every rate (the tail's row)
        const int n = kRates[k];
        double d = 0.0;
        for (t = 0; t < n; ++t) d += SnRunStep((int)(t * 30.0 / n) % SN_RUN_FRAMES, n);
        CHECK(fabs(d - 2192.0) < 0.5, "%d: its run %.1f u a second (want 2192)", n, d);
    }
    for (f = 0; f < SN_RUN_FRAMES; ++f) {
        const float s30 = SnRunStep(f, 30), s180 = SnRunStep(f, 180), s120 = SnRunStep(f, 120);
        CHECK(s30 >= 64.0f && s30 <= 80.0f, "frame %d: %.1f u a tick at 30", f, s30);
        CHECK(s180 < 20.0f, "frame %d: %.2f u a tick at 180 is under the stock 20 (the cause)", f, s180);
        CHECK(s120 <= 20.0f, "frame %d: %.2f u a tick at 120", f, s120);
    }
}
static void TestBlocked(void)
{
    static const double kFrac[] = { 0.0, 0.1, 0.2, 0.25, 0.27, 0.3, 0.5, 1.0 };
    int k, j;
    const int ticks = 10;  // seconds
    // stock limit: never on open ground at 30 / 60; always after a quarter second at 120 / 180 (the cause)
    CHECK(SnBlockedAt(30, 20.0, 1.0, 30 * ticks) == 0, "30: an open run is never blocked");
    CHECK(SnBlockedAt(60, 20.0, 1.0, 60 * ticks) == 0, "60: an open run is never blocked");
    {
        const int a120 = SnBlockedAt(120, 20.0, 1.0, 120 * ticks), a180 = SnBlockedAt(180, 20.0, 1.0, 180 * ticks);
        CHECK(a120 > 0 && a120 <= 120, "120: the stock limit blocks an open run within 1 s (tick %d)", a120);
        CHECK(a180 == 45, "180: the stock limit blocks an open run at tick 45 = fps / 4 (tick %d)", a180);
    }
    // the converted limit: the same decision at the same time as at 30 at every rate
    for (j = 0; j < (int)(sizeof kFrac / sizeof kFrac[0]); ++j) {
        const int a30 = SnBlockedAt(30, 20.0, kFrac[j], 30 * ticks);
        for (k = 1; k < 4; ++k) {
            const int n = kRates[k];
            const int an = SnBlockedAt(n, 20.0 * SnScale(n), kFrac[j], n * ticks);
            CHECK((a30 == 0) == (an == 0), "frac %.2f at %d: blocked %d vs 30's %d", kFrac[j], n, an, a30);
            if (a30 && an) CHECK(fabs(an / (double)n - a30 / 30.0) <= 1.0 / 30.0 + 1e-9, "frac %.2f at %d: at %.3f s vs %.3f s",
                                 kFrac[j], n, an / (double)n, a30 / 30.0);
        }
    }
    for (k = 0; k < 4; ++k)  // a wall: blocked after fps / 4 ticks at every rate, both ways
        CHECK(SnBlockedAt(kRates[k], 20.0 * SnScale(kRates[k]), 0.0, kRates[k]) == kRates[k] / 4, "%d: a wall", kRates[k]);
}

// ---------------------------------------------------------------- its turn and its circling offset, per second
// SnifferDogTurnToHome's rule in one line: toward the heading by step, snapped once it would pass it
static int TurnTicks(double from, double to, double step)
{
    int t = 0;
    double a = from;
    while (fabs(a - to) > 1e-9 && t < 100000) {
        a = a < to ? (a + step > to ? to : a + step) : (a - step < to ? to : a - step);
        ++t;
    }
    return t;
}
static int CircleTicks(double speed, double limit)  // one full swing -limit -> +limit -> -limit (0x48D3E0)
{
    double x = -limit;
    int dir = 1, t = 0, flips = 0;
    while (flips < 2 && t < 100000) {
        if (dir) { x += speed; if (x >= limit) dir = 0, ++flips; }
        else { x -= speed; if (x <= -limit) dir = 1, ++flips; }
        ++t;
    }
    return t;
}
static void TestPerSecond(void)
{
    int i, k;
    for (i = 0; i < SN_NTURN; ++i) {
        const double s30 = TurnTicks(0.0, 3.14159265, kSnTurn[i].step30) / 30.0;
        for (k = 1; k < 4; ++k) {
            const int n = kRates[k];
            const double stock = TurnTicks(0.0, 3.14159265, kSnTurn[i].step30) / (double)n;
            const double conv = TurnTicks(0.0, 3.14159265, kSnTurn[i].step30 * SnScale(n)) / (double)n;
            CHECK(fabs(conv - s30) <= 1.0 / 30.0, "%08X at %d: a half turn in %.3f s (30: %.3f)", kSnTurn[i].va, n, conv, s30);
            CHECK(stock < s30 * 0.6, "%08X at %d: the stock step turns too fast (%.3f s vs %.3f)", kSnTurn[i].va, n, stock, s30);
        }
    }
    for (i = 1; i < SN_NRATE; ++i) {  // the circling rows (20 running within 300, 4 walking within 250)
        const double lim = i == 1 ? 300.0 : 250.0;
        const double s30 = CircleTicks(kSnRate[i].v30, lim) / 30.0;
        for (k = 1; k < 4; ++k) {
            const int n = kRates[k];
            const double conv = CircleTicks(kSnRate[i].v30 * SnScale(n), lim) / (double)n;
            CHECK(fabs(conv - s30) <= 1.0 / 30.0, "%08X at %d: a swing in %.3f s (30: %.3f)", kSnRate[i].va, n, conv, s30);
        }
    }
}

// ---------------------------------------------------------------- v3.64 FIX1 R1: the bark / growl rolls
// the game's rand (the MSVC CRT's LCG, 0x5771A6): one call a roll, DogRand built from it (SnDogRand)
static unsigned g_seed = 1;
static unsigned MsRand(void) { g_seed = g_seed * 214013u + 2531011u; return g_seed >> 16 & 0x7FFF; }
// the mean wait in seconds for the first roll that hits, at N ticks a second with modulus m (trials of the LCG)
static double MeanWait(int n, int m, unsigned seed, int trials)
{
    double sum = 0.0;
    int i;
    g_seed = seed;
    for (i = 0; i < trials; ++i) {
        int t = 1;
        while (SnDogRand(MsRand()) % m != 0 && t < 1000000) ++t;
        sum += t / (double)n;
    }
    return sum / trials;
}
static void TestRolls(void)
{
    int i, k;
    for (i = 0; i < SN_NROLL; ++i) {  // `mov ecx, m` (B9 imm32) as in the stock exe (SH4Decomp orig/sh4.exe)
        const SnRollRow *r = &kSnRoll[i];
        const int imm = r->orig[1] | r->orig[2] << 8 | r->orig[3] << 16 | r->orig[4] << 24;
        CHECK(r->orig[0] == 0xB9 && imm == r->m30, "%08X: mov ecx, %d (want %d)", r->va, imm, r->m30);
        CHECK(r->va > 0x48D3E0 && r->va < 0x4901C0, "%08X: inside the dog's code", r->va);
        CHECK(SnRollMod(r, 30) == r->m30 && SnRollMod(r, 90) == r->m30 && SnRollMod(r, 0) == r->m30 && SnRollMod(r, 60) == r->mod[0] &&
              SnRollMod(r, 120) == r->mod[1] && SnRollMod(r, 180) == r->mod[2], "%08X: its table at 60 / 120 / 180, else stock", r->va);
    }
    // DogRand is not uniform modulo m (the stock moduli's real chances; m x N / 30 would be far off at 180)
    CHECK(fabs(SnRollP(10) - 0.1) < 1e-3 && fabs(SnRollP(15) - 0.1) < 1e-3 && fabs(SnRollP(45) - 1 / 30.0) < 1e-3 &&
          fabs(SnRollP(30) - 0.05) < 1e-3, "DogRand: %% 10 / 15 / 45 / 30 hit %.4f %.4f %.4f %.4f (1 in 10, 10, 30, 20)", SnRollP(10),
          SnRollP(15), SnRollP(45), SnRollP(30));
    CHECK(fabs(SnRollP(60) - 0.025) < 1e-3, "DogRand: %% 60 hits %.4f (1 in 40, not 60: why the moduli are a table)", SnRollP(60));
    for (i = 0; i < SN_NROLL; ++i) {
        const SnRollRow *r = &kSnRoll[i];
        const double p = SnRollP(r->m30);
        const double w30 = MeanWait(30, r->m30, 4242u + (unsigned)i, 20000);
        for (k = 1; k < 4; ++k) {
            const int n = kRates[k], mn = SnRollMod(r, n);
            const double want = 1.0 - pow(1.0 - p, 30.0 / n), got = SnRollP(mn);
            const double wn = MeanWait(n, mn, 999u + (unsigned)(i * 4 + k), 20000), ws = MeanWait(n, r->m30, 77u + (unsigned)k, 20000);
            CHECK(fabs(got - want) / want < 0.03, "%08X at %d: %% %d hits %.5f a tick (the same chance a second as 30: %.5f)", r->va,
                  n, mn, got, want);
            CHECK(fabs(pow(1.0 - got, n) - pow(1.0 - p, 30.0)) < 0.01, "%08X at %d: no roll in a second %.4f (30: %.4f)", r->va, n,
                  pow(1.0 - got, n), pow(1.0 - p, 30.0));
            CHECK(fabs(wn - w30) < 0.06 * w30 + 1.0 / 30.0, "%08X at %d: the game's rand: the first hit after %.3f s (30: %.3f s)",
                  r->va, n, wn, w30);
            CHECK(ws < w30 * 0.6, "%08X at %d: the stock %% %d: after %.3f s (30: %.3f s: the cause)", r->va, n, r->m30, ws, w30);
        }
    }
}

// ---------------------------------------------------------------- the dog watch
// a dog over `secs` s at N: turning `degps` deg/s, moving `ups` u/s straight on (its heading kept apart from its yaw)
static int Watch(SnE *e, int n, double secs, double degps, double ups, int st, double t0)
{
    int t, eps = 0;
    for (t = 0; t < (int)(secs * n); ++t) {
        const double now = t0 + t / (double)n;
        const float yaw = SnWrap((float)(degps * 0.0174533 * (now - t0)));
        eps += SnStep(e, (float)now, yaw, (float)(ups * (now - t0)), 0.0f, st);
    }
    return eps;
}
static void TestWatch(void)
{
    SnRoom r;
    SnE *e;
    int k;
    SnRoomReset(&r, 7);
    CHECK(r.serial == 7 && r.n == 0, "reset");
    for (k = 0; k < 4; ++k) {
        const int n = kRates[k];
        SnRoomReset(&r, 1);
        e = SnFind(&r, 0x1E001005);
        CHECK(Watch(e, n, 3.0, 540.0, 0.0, 4, 10.0) == 1, "%d: a spin on the spot (540 deg/s) is one episode in 3 s", n);
        CHECK(e->epTurn * 57.29578f > 1300.0f && e->epMove < 1.0f && (e->epStates & 1u << 4), "%d: its turn %.0f, move %.0f",
              n, e->epTurn * 57.29578f, e->epMove);
        e = SnFind(&r, 0x02020002);
        CHECK(Watch(e, n, 10.0, 90.0, 180.0, 4, 10.0) == 0, "%d: the stock hunt (90 deg/s walking) is none", n);
        e = SnFind(&r, 0x02020003);
        CHECK(Watch(e, n, 10.0, 180.0, 0.0, 2, 10.0) == 0, "%d: 180 deg/s on the spot (450 in a window) is none", n);
        e = SnFind(&r, 0x1E00080A);
        CHECK(Watch(e, n, 10.0, 0.0, 2192.0, 4, 10.0) == 0, "%d: a run is none", n);
        CHECK(r.watched == 4 && r.n == 4, "%d: four watched", n);
    }
    SnRoomReset(&r, 1);
    e = SnFind(&r, 1);
    CHECK(Watch(e, 180, 2.0, 540.0, 0.0, 4, 50.0) == 0, "2 s of a spin: no episode yet");
    CHECK(Watch(e, 180, 2.0, 540.0, 0.0, 4, 10.0) == 0, "the clock went back: a new window");
    CHECK(Watch(e, 180, 3.0, 540.0, 0.0, 4, 30.0) == 1, "a gap of play time: a new window, then the episode");
    CHECK(SnStep(e, 40.0f, NAN, 0.0f, 0.0f, 4) == 0 && e->t0 < 0.0f, "a bad yaw: not judged");
    CHECK(SnStep(e, 40.0f, 1e9f, 0.0f, 0.0f, 4) == 0 && e->t0 < 0.0f, "a huge yaw: not judged");
    {
        int i;
        SnRoomReset(&r, 2);
        for (i = 0; i < SN_N; ++i) CHECK(SnFind(&r, 100 + i) != NULL, "slot %d", i);
        CHECK(SnFind(&r, 99999) == NULL && r.full, "the table full");
    }
}

int main(void)
{
    TestRows();
    TestRun();
    TestBlocked();
    TestPerSecond();
    TestRolls();  // v3.64 FIX1 R1
    TestWatch();
    printf("sniffer_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
