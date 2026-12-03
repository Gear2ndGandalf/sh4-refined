// v3.70 P5: native test of src\pacing_sim.h (R2_PACING.md 5.3: the pacing diagnostic and Frame Pacing Even), built by
// test\build_pacing_test.cmd. A simulated panel (scanline, latch at the vblank start) and the game's loop (busy-wait to the
// deadline, deadline += step, re-anchored when behind) stand in for the game.
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../src/pacing_sim.h"

static int g_n, g_fail;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static unsigned g_rng = 12345u;
static double Rnd(void) { g_rng = g_rng * 1664525u + 1013904223u; return (g_rng >> 8) / 16777216.0; }  // [0, 1)

// the panel: a scan-out starts at base + k Pp; lines 0 .. A-1 active, A .. Tt-1 blanking; a picture presented at p (with a
// GPU tail g) is shown from the first vblank start (latch) at or after p + g
typedef struct { double Pp, base; int A, Tt; } Panel;
static void Scan(const Panel *pn, double t, int *inVb, int *s)
{
    double x = fmod(t - pn->base, pn->Pp);
    if (x < 0) x += pn->Pp;
    *s = (int)(x / pn->Pp * pn->Tt);
    if (*s >= pn->Tt) *s = pn->Tt - 1;
    *inVb = *s >= pn->A;
}
static double TrueLatch(const Panel *pn, double p)
{
    const double first = pn->base + (double)pn->A / pn->Tt * pn->Pp;
    return first + ceil((p - first) / pn->Pp - 1e-9) * pn->Pp;
}

typedef struct {
    double H, R, wMean, wJit, tailP, tailMs, gpu;
    int even, frames, lateAt;  // lateAt: one 30 ms frame at this index (-1 none)
} SimCfg;
typedef struct {
    unsigned holdAll[FPC_BINS], holdAfter[FPC_BINS];  // the true holds (all; after 2 s)
    unsigned late, lockFramesAfter, maxNudgeViol, holdViol, backViol, relockAt;
    double maxBack;
    FpcStats st;
} SimRes;
static void Sim(const SimCfg *c, SimRes *r)
{
    Panel pn;
    FpcPacer pc;
    FpcTrack tr;
    double D = 1000.0, step = 1000.0 / c->R, prevLatch = 0.0, prevPresent = 0.0;
    unsigned cls = 0, clsVb = 0;
    int i, lateSeen = -1;
    memset(r, 0, sizeof *r);
    memset(&tr, 0, sizeof tr);
    pn.Pp = 1000.0 / c->H, pn.base = 0.37, pn.A = 1440, pn.Tt = 1500;
    FpcPacerInit(&pc, 3.0, 0.05, 0.25, 1);
    for (i = 0; i < c->frames; ++i) {
        const double start = D > prevPresent ? D : prevPresent;
        double w = c->wMean + (Rnd() * 2.0 - 1.0) * c->wJit, end, present, latch, before = D;
        int inVb, s;
        if (Rnd() < c->tailP) w += c->tailMs;
        if (i == c->lateAt) w = 30.0;
        end = start + w;
        present = end;
        if (c->even) {
            const FpcOut o = FpcPaceFrame(&pc, end, D, step, c->R, pn.Pp, FpcLockOk(cls, clsVb, c->R, c->H) && FpcWhole(c->R, c->H) > 0,
                                        tr.anchorOk, tr.anchor);
            if (o.holdTo > 0.0) {
                present = o.holdTo;
                if (o.holdTo > D + 0.5 * step + 1e-9 || o.holdTo > end + pn.Pp + 1e-9) ++r->holdViol;
            }
            if (fabs(o.nudge) > 0.05 + 1e-12) ++r->maxNudgeViol;
            if (o.late) ++r->late, lateSeen = i;
            if (lateSeen >= 0 && i > lateSeen && i < lateSeen + 30 && (o.nudge != 0.0 || o.holdTo > 0.0)) ++r->holdViol;  // 0.5 s grace
            if (lateSeen >= 0 && !r->relockAt && o.locked && i > lateSeen) r->relockAt = (unsigned)(i - lateSeen);
            if (o.locked && i >= (int)(2.0 * c->R)) ++r->lockFramesAfter;
            D -= o.nudge;
            if (before - D > r->maxBack) r->maxBack = before - D;
        }
        Scan(&pn, present, &inVb, &s);
        ++cls, clsVb += (unsigned)inVb;
        FpcSample(&r->st, &tr, present, step, 1, inVb, s, pn.A, pn.Tt, pn.Pp, 0.5);
        latch = TrueLatch(&pn, present + c->gpu);
        if (prevLatch > 0.0) {
            const int h = (int)floor((latch - prevLatch) / pn.Pp + 0.5);
            ++r->holdAll[h >= FPC_BINS - 1 ? FPC_BINS - 1 : h];
            if (i >= (int)(2.0 * c->R)) ++r->holdAfter[h >= FPC_BINS - 1 ? FPC_BINS - 1 : h];
        }
        prevLatch = latch;
        {  // the loop: deadline += step (the frame's start + step when that is behind); the next frame starts when it passed
            double n = D + step;
            if (n < start) n = start + step;
            D = n;
            prevPresent = present;
        }
        (void)end;
    }
}
static unsigned Sum(const unsigned *h) { unsigned s = 0; int k; for (k = 0; k < FPC_BINS; ++k) s += h[k]; return s; }

int main(void)
{
    char t[512];
    // 1. grid maths
    CHECK(fabs(FpcTimeToLatch(0, 1440, 1500, 5.5) - 1440.0 / 1500 * 5.5) < 1e-9, "time to latch at line 0");
    CHECK(fabs(FpcTimeToLatch(1439, 1440, 1500, 6.0) - 6.0 / 1500) < 1e-9, "time to latch at the last active line");
    CHECK(FpcTimeToLatch(1440, 1440, 1500, 6.0) < 0 && FpcTimeToLatch(0, 0, 1500, 6.0) < 0 && FpcTimeToLatch(0, 1440, 1500, 0.0) < 0, "unusable inputs");
    CHECK(fabs(FpcNextLatch(100.0, 0.0, 100.0, 5.0) - 100.0) < 1e-9, "a latch exactly at t");
    CHECK(fabs(FpcNextLatch(100.001, 0.0, 100.0, 5.0) - 105.0) < 1e-9, "just after a latch: the next one");
    CHECK(fabs(FpcNextLatch(92.6, 0.5, 100.0, 5.0) - 95.0) < 1e-9, "before the anchor (ceil across it)");
    CHECK(fabs(FpcNextLatch(94.6, 0.5, 100.0, 5.0) - 100.0) < 1e-9, "the GPU tail pushes to the next latch");
    CHECK(fabs(FpcWrap(3.0, 5.0) + 2.0) < 1e-9 && fabs(FpcWrap(-2.5, 5.0) - 2.5) < 1e-9 && fabs(FpcWrap(2.5, 5.0) - 2.5) < 1e-9 &&
          fabs(FpcWrap(-7.0, 5.0) + 2.0) < 1e-9, "the wrap to (-P/2, P/2]");
    CHECK(FpcWhole(60, 180) == 3 && FpcWhole(60, 179.94) == 3 && FpcWhole(120, 180) == 0 && FpcWhole(60, 144) == 0 && FpcWhole(180, 180) == 1 &&
          FpcWhole(60, 240) == 4 && FpcWhole(120, 240) == 2 && FpcWhole(0, 60) == 0, "whole ratios within 0.5 %%");
    // 2. a fixed 179.94 Hz panel at 60: Off shows 2 / 4 bursts, Even all 3 after 2 s
    {
        SimCfg c = { 179.94, 60.0, 4.0, 0.7, 0.005, 2.5, 0.5, 0, 3600, -1 };
        SimRes off, even;
        Sim(&c, &off);
        c.even = 1;
        g_rng = 12345u;
        Sim(&c, &even);
        printf("Off : 2:%u 3:%u 4:%u (of %u)\n", off.holdAll[2], off.holdAll[3], off.holdAll[4], Sum(off.holdAll));
        printf("Even: 2:%u 3:%u 4:%u after 2 s (of %u), late %u, locked %u, max back %.4f ms\n", even.holdAfter[2], even.holdAfter[3],
               even.holdAfter[4], Sum(even.holdAfter), even.late, even.lockFramesAfter, even.maxBack);
        CHECK(off.holdAll[2] > 10 && off.holdAll[4] > 10, "Off: the drift shows 2 / 4 holds (2:%u 4:%u)", off.holdAll[2], off.holdAll[4]);
        CHECK(even.holdAfter[3] == Sum(even.holdAfter), "Even: every picture 3 refreshes after 2 s");
        CHECK(even.maxNudgeViol == 0 && even.maxBack <= 0.05 + 1e-9, "Even: |nudge| <= 50 us, the deadline never back more than 50 us");
        CHECK(even.holdViol == 0, "Even: no hold past D + step / 2 or a refresh, none in a grace");
        CHECK(even.lockFramesAfter > 0.8 * Sum(even.holdAfter), "Even: locked (%u of %u; each late frame's 0.5 s grace is not locked)",
              even.lockFramesAfter, Sum(even.holdAfter));
        // the diagnostic's estimate (gpu 0.5 assumed = the real tail) agrees with the true holds
        {
            unsigned diff = 0;
            int k;
            for (k = 0; k < FPC_BINS; ++k) diff += off.st.hold[k] > off.holdAll[k] ? off.st.hold[k] - off.holdAll[k] : off.holdAll[k] - off.st.hold[k];
            CHECK(diff <= 4, "the estimate matches the panel (Off: %u pictures differ; 2:%u/%u 4:%u/%u)", diff, off.st.hold[2], off.holdAll[2],
                  off.st.hold[4], off.holdAll[4]);
        }
    }
    // 3. a late frame (30 ms): no hold, a resync with a 0.5 s grace, locked again within 1 s
    {
        SimCfg c = { 179.94, 60.0, 4.0, 0.7, 0.0, 0.0, 0.5, 1, 1200, 600 };
        SimRes r;
        Sim(&c, &r);
        CHECK(r.late >= 1, "the late frame is seen");
        CHECK(r.holdViol == 0, "no hold on / after the late frame within the grace, never past D + step / 2");
        CHECK(r.relockAt > 0 && r.relockAt <= 60, "locked again within 1 s (%u frames)", r.relockAt);
    }
    {  // a hold never waits longer than a refresh, nor past D + step / 2
        FpcPacer p;
        FpcOut o;
        int i;
        FpcPacerInit(&p, 3.0, 0.05, 0.25, 1);
        for (i = 0; i < 100; ++i) o = FpcPaceFrame(&p, 1000.0 + i * 16.67 + 1.0, 1000.0 + i * 16.67, 16.67, 60.0, 4.0, 0, 0, 0.0);
        p.off.off = 7.0, p.off.init = 1;
        o = FpcPaceFrame(&p, 2700.0 + 1.0, 2700.0, 16.67, 60.0, 4.0, 0, 0, 0.0);
        CHECK(o.holdTo > 0.0 && o.holdTo <= 2701.0 + 4.0 + 1e-9, "the hold is capped at one refresh (%.3f)", o.holdTo - 2701.0);
        o = FpcPaceFrame(&p, 2800.0 + 1.0, 2800.0, 16.67, 60.0, 0.0, 0, 0, 0.0);
        CHECK(o.holdTo == 0.0 && !o.lockActive, "no refresh known: no hold, no lock (fail open)");
    }
    // 4. not whole: 60 on 144 and 120 on 180: no lock, the ideal 2 / 3 and 1 / 2 patterns
    {
        SimCfg c = { 144.0, 60.0, 4.0, 0.3, 0.0, 0.0, 0.5, 1, 1200, -1 };
        SimRes r;
        Sim(&c, &r);
        CHECK(r.lockFramesAfter == 0, "60 on 144: no lock");
        CHECK(r.holdAfter[2] + r.holdAfter[3] == Sum(r.holdAfter) && fabs((2.0 * r.holdAfter[2] + 3.0 * r.holdAfter[3]) / Sum(r.holdAfter) - 2.4) < 0.02,
              "60 on 144: 2 / 3 refreshes, mean 2.4 (2:%u 3:%u)", r.holdAfter[2], r.holdAfter[3]);
        c.H = 180.0, c.R = 120.0, c.wMean = 2.0, c.wJit = 0.2;
        Sim(&c, &r);
        CHECK(r.lockFramesAfter == 0, "120 on 180: no lock");
        CHECK(r.holdAfter[1] + r.holdAfter[2] == Sum(r.holdAfter) && fabs((1.0 * r.holdAfter[1] + 2.0 * r.holdAfter[2]) / Sum(r.holdAfter) - 1.5) < 0.02,
              "120 on 180: 1 / 2 refreshes, mean 1.5 (1:%u 2:%u)", r.holdAfter[1], r.holdAfter[2]);
    }
    // 5. the classifier
    CHECK(FpcClassify(1000, 40, 60, 180) == FPCV_FIXED, "4 %% in vblank: fixed");
    CHECK(FpcClassify(1000, 970, 60, 180) == FPCV_VRR, "97 %%: VRR");
    CHECK(FpcClassify(1000, 400, 60, 180) == FPCV_UNKNOWN, "40 %%: unknown");
    CHECK(FpcClassify(239, 0, 60, 180) == FPCV_UNKNOWN, "< 240 pictures: unknown");
    CHECK(FpcClassify(10, 0, 180, 180) == FPCV_ATMAX && FpcClassify(1000, 0, 150, 180) == FPCV_ATMAX, "R > 0.8 H: at the top");
    CHECK(FpcClassify(1000, 0, 60, 0) == FPCV_UNKNOWN, "no refresh: unknown");
    CHECK(FpcLockOk(30, 4, 60, 180) && !FpcLockOk(29, 0, 60, 180) && !FpcLockOk(100, 50, 60, 180) && FpcLockOk(0, 0, 180, 180), "the early lock rule");
    // v3.70 fix 2 (FP370-003): phase locking only when the per-frame drift is within the nudge cap
    CHECK(!FpcLockDriftOk(60.0, 179.2, 0.05), "60 fps on 179.2 Hz drifts 74 us a frame: past the 50 us cap, no lock");
    CHECK(FpcLockDriftOk(60.0, 179.2, 0.08), "...but a 80 us cap could follow it");
    CHECK(FpcLockDriftOk(60.0, 180.0, 0.05) && FpcLockDriftOk(90.0, 180.0, 0.05) && FpcLockDriftOk(180.0, 180.0, 0.05), "exact ratios lock");
    CHECK(!FpcLockDriftOk(60.0, 170.0, 0.05) && !FpcLockDriftOk(0.0, 180.0, 0.05) && !FpcLockDriftOk(60.0, 0.0, 0.05), "not whole / no rate: no lock");
    // 6. the offset estimator
    {
        FpcOff o;
        double v = 0.0;
        int i;
        FpcOffReset(&o);
        for (i = 0; i < 240; ++i) v = FpcOffUpdate(&o, 4.0, 60.0, 16.67, 0.25);
        CHECK(fabs(v - 4.30) < 0.06, "steady 4 ms: p98 + 0.25 (%.3f)", v);
        for (i = 0; i < 30; ++i) v = FpcOffUpdate(&o, 6.0, 60.0, 16.67, 0.25);
        CHECK(v > 6.0, "rises within 0.5 s (%.3f)", v);
        for (i = 0; i < 60; ++i) v = FpcOffUpdate(&o, 4.0, 60.0, 16.67, 0.25);
        CHECK(v > 5.0, "still high 1 s after (%.3f)", v);
        for (i = 0; i < 300; ++i) v = FpcOffUpdate(&o, 4.0, 60.0, 16.67, 0.25);
        CHECK(fabs(v - 4.30) < 0.3, "decays over about 5 s (%.3f)", v);
        FpcOffReset(&o);
        v = FpcOffUpdate(&o, 0.0, 60.0, 16.67, 0.25);
        CHECK(fabs(v - 0.3) < 1e-9, "clamped up to 0.3 ms");
        FpcOffReset(&o);
        v = FpcOffUpdate(&o, 15.0, 60.0, 16.67, 0.25);
        CHECK(fabs(v - 0.45 * 16.67) < 1e-9, "clamped down to 0.45 x step (%.3f)", v);
        CHECK(o.n == 1 && o.init, "one sample after a reset");
    }
    // 7. the v3.69 unit bug as a regression: 60 on an exact 180 Hz grid must read 3 refreshes a picture, never "1"
    {
        Panel pn = { 1000.0 / 180.0, 0.37, 1440, 1500 };
        FpcStats st;
        FpcTrack tr;
        int i, inVb, s;
        FpcStatsReset(&st);
        memset(&tr, 0, sizeof tr);
        for (i = 0; i < 600; ++i) {
            const double p = 1000.0 + i * 1000.0 / 60.0 + 2.0;
            Scan(&pn, p, &inVb, &s);
            FpcSample(&st, &tr, p, 1000.0 / 60.0, 1, inVb, s, pn.A, pn.Tt, pn.Pp, 0.5);
        }
        FpcStatsText(&st, FPCV_FIXED, 1000.0 / 60.0, t, sizeof t);
        CHECK(st.hold[3] == st.holds && st.holds == 599, "3:all (%u of %u)", st.hold[3], st.holds);
        CHECK(!strstr(t, " 1:") && strstr(t, " 3:599"), "the line: %s", t);
    }
    // 8. the line text
    {
        FpcStats st;
        int k;
        FpcStatsReset(&st);
        char line[600];
        for (k = 2; k < 6; ++k) st.hold[k] = 999999u;  // a long room: four counts of six digits
        st.holds = st.pics = st.scans = st.gaps = 3999996u, st.edge = 123456, st.inVb = 3999996u;
        st.dev[FPC_DEVN - 1] = 3999996u;
        st.evenOn = 3999996u, st.locked = 3999995u, st.late = 999, st.spins = 1, st.spinMs = 99.99;
        FpcStatsText(&st, FPCV_FIXED, 16.67, t, sizeof t);
        _snprintf_s(line, sizeof line, _TRUNCATE, "pacing: stage %lX room %lX at %d fps on %.3f Hz %s: %s", 0xFFFFul, 0xFFFFul, 180, 179.963,
                    kFpcVerdict[FPCV_ATMAX], t);
        CHECK(strlen(line) < 256, "a long room line fits 256 (%u): %s", (unsigned)strlen(line), line);
        CHECK(strstr(t, "(est.)") != NULL, "the estimate is marked");
        FpcStatsText(&st, FPCV_VRR, 16.67, t, sizeof t);
        CHECK(strstr(t, "VRR: no refresh grid") && !strstr(t, "refreshes each"), "VRR leaves the holds out: %s", t);
        FpcStatsReset(&st);
        FpcStatsText(&st, FPCV_FIXED, 16.67, t, sizeof t);
        CHECK(!strcmp(t, "no pictures"), "empty");
    }
    printf("pacing: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
