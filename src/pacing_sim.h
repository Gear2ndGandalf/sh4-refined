// v3.70 P5 (R2_PACING.md section 5): the pacing diagnostic and Frame Pacing Even, the pure part. Replaces v3.69's
// pacediag_sim.h, whose refresh index added DWM's composition counter (one per presented picture) to whole refresh periods
// (two units: at 60 on 180 Hz it read "1" where 3 is true; R2 1.2). Here every hold is counted in ONE unit, the refresh of
// the game's own monitor, from the scanline at each Present (D3DKMTGetScanLine; the live part is pacediag.inc). No game
// address; times are milliseconds (double) on one clock (QPC). Test: test\pacing_test.c.
#ifndef FPC_PACING_SIM_H
#define FPC_PACING_SIM_H
#include <string.h>
#include <stdio.h>
#include <math.h>

// ---------------------------------------------------------------- the refresh grid
// Time to the next latch (the start of the next vertical blank) from a scanline s in the active area: (active - s) / total
// of a period. -1 = not usable (s in the blanking lines or bad geometry).
static double FpcTimeToLatch(int s, int active, int total, double P)
{
    if (total <= 0 || active <= 0 || active > total || P <= 0.0 || s < 0 || s >= active) return -1.0;
    return (double)(active - s) / (double)total * P;
}
// The first grid point (anchor + m P) at or after t + gpu: the latch a picture presented at t can make (gpu = the assumed
// GPU tail; an estimate: the line says "est.").
static double FpcNextLatch(double t, double gpu, double anchor, double P)
{
    const double m = ceil((t + gpu - anchor) / P - 1e-9);
    return anchor + m * P;
}
// A phase error wrapped to (-P/2, P/2]
static double FpcWrap(double e, double P)
{
    if (P <= 0.0) return 0.0;
    e = fmod(e, P);
    if (e <= -P / 2) e += P;
    if (e > P / 2) e -= P;
    return e;
}
// H / R whole within 0.5 %: n refreshes a picture (0 = not whole)
static int FpcWhole(double R, double H)
{
    double q;
    int n;
    if (R <= 0.0 || H <= 0.0) return 0;
    q = H / R;
    n = (int)floor(q + 0.5);
    return n >= 1 && fabs(q - n) / n <= 0.005 ? n : 0;
}

// ---------------------------------------------------------------- the verdict: VRR, fixed or unknown
// At a Present a VRR panel with R <= 0.8 H waits in its stretched vblank almost always; a fixed panel is in vblank only for
// its blanking lines (about 3 - 6 % of the time). R > 0.8 H: the panel runs at (about) its top: behaves as fixed n = 1.
enum { FPCV_UNKNOWN, FPCV_FIXED, FPCV_VRR, FPCV_ATMAX };
static const char *const kFpcVerdict[] = { "unknown", "fixed", "VRR", "at its top rate" };
#define FPC_CLS_MIN 240
static int FpcClassify(unsigned samples, unsigned inVb, double R, double H)
{
    double share;
    if (R <= 0.0 || H <= 0.0) return FPCV_UNKNOWN;
    if (R > 0.8 * H) return FPCV_ATMAX;
    if (samples < FPC_CLS_MIN) return FPCV_UNKNOWN;
    share = (double)inVb / (double)samples;
    return share >= 0.60 ? FPCV_VRR : share <= 0.15 ? FPCV_FIXED : FPCV_UNKNOWN;
}
// May Even lock the phase? At the top rate, or once 30 pictures look fixed (in vblank at <= 15 %): the strict verdict needs
// 240 (4 s at 60), the lock may start earlier; a wrong "fixed" under VRR only holds a phase that does not matter (R2 5.4).
static int FpcLockOk(unsigned samples, unsigned inVb, double R, double H)
{
    if (R <= 0.0 || H <= 0.0) return 0;
    if (R > 0.8 * H) return 1;
    return samples >= 30 && (double)inVb <= 0.15 * (double)samples;
}

// ---------------------------------------------------------------- the statistics of a room / a second
#define FPC_BINS 7    // refreshes a picture 0 .. 5, 6 = 6 or more
#define FPC_GAPB 5    // present gap minus the step: < 0.25, < 0.5, < 1, < 2, >= 2 ms
#define FPC_DEVN 201  // the same in 0.05 ms bins (0 .. 10 ms; the last = more), for p50 / p99
typedef struct {
    unsigned hold[FPC_BINS], holds;    // refreshes each picture stayed (est.)
    unsigned pics, scans, inVb, edge; // pictures; with a scanline; in vblank at Present; under 1 ms before a latch
    unsigned gap[FPC_GAPB], gaps, dev[FPC_DEVN];
    unsigned evenOn, locked, late, spins; // Frame Pacing Even: pictures it held, locked ones, late frames, spins
    double spinMs;
} FpcStats;
typedef struct { double prevT, prevLatch, anchor; int anchorOk; } FpcTrack;  // the last picture and the grid anchor
static void FpcStatsReset(FpcStats *s) { memset(s, 0, sizeof *s); }
static void FpcTrackReset(FpcTrack *k, int keepAnchor)
{
    const double a = k->anchor;
    const int ok = k->anchorOk;
    memset(k, 0, sizeof *k);
    if (keepAnchor) k->anchor = a, k->anchorOk = ok;
}
// One picture at t (its Present, after any hold): the gap to the last one, and with a scanline (scanOk) its phase.
static void FpcSample(FpcStats *st, FpcTrack *k, double t, double stepMs, int scanOk, int inVb, int s, int active, int total,
                     double P, double gpu)
{
    ++st->pics;
    if (k->prevT > 0.0 && stepMs > 0.0) {
        const double d = fabs(t - k->prevT - stepMs);
        int b = (int)(d / 0.05);
        ++st->gaps;
        ++st->gap[d < 0.25 ? 0 : d < 0.5 ? 1 : d < 1.0 ? 2 : d < 2.0 ? 3 : 4];
        ++st->dev[b < FPC_DEVN - 1 ? b : FPC_DEVN - 1];
    }
    k->prevT = t;
    if (scanOk) {
        ++st->scans;
        if (inVb) ++st->inVb;
        else {
            const double tl = FpcTimeToLatch(s, active, total, P);
            if (tl >= 0.0) {
                k->anchor = t + tl, k->anchorOk = 1;  // refreshed every picture: no drift
                if (tl < 1.0) ++st->edge;
            }
        }
    }
    if (k->anchorOk && P > 0.0) {
        const double L = FpcNextLatch(t, gpu, k->anchor, P);
        if (k->prevLatch > 0.0) {
            const double h = floor((L - k->prevLatch) / P + 0.5);
            if (h >= 0.0) ++st->hold[h >= FPC_BINS - 1 ? FPC_BINS - 1 : (int)h], ++st->holds;
        }
        k->prevLatch = L;
    } else
        k->prevLatch = 0.0;
}
// the q-th share (0 .. 1) of the gap deviations, ms (the bin's middle)
static double FpcDevPct(const FpcStats *st, double q)
{
    unsigned want, c = 0;
    int b;
    if (!st->gaps) return 0.0;
    want = (unsigned)ceil(q * st->gaps);
    if (want < 1) want = 1;
    for (b = 0; b < FPC_DEVN; ++b)
        if ((c += st->dev[b]) >= want) return (b + 0.5) * 0.05;
    return FPC_DEVN * 0.05;
}
// "N pictures, refreshes each (est.) 2:12 3:7960 4:23, edge 0.6 %, vblank 4 %; gaps vs 16.67 ms p50 0.03 p99 1.93; Even locked
// 99 %, late 2, hold 0.84 ms" (edge = under 1 ms before a latch at Present; vblank = in the vertical blank at Present; gaps =
// |present gap - step| in ms; VRR: "VRR: no refresh grid" in place of the holds; no scanline: "no scanline")
static void FpcStatsText(const FpcStats *st, int verdict, double stepMs, char *out, size_t n)
{
    int o, k;
    if (!st->pics) {
        _snprintf_s(out, n, _TRUNCATE, "no pictures");
        return;
    }
    o = _snprintf_s(out, n, _TRUNCATE, "%u pictures", st->pics);
    if (verdict == FPCV_VRR)
        o += _snprintf_s(out + o, n - (size_t)o, _TRUNCATE, ", VRR: no refresh grid");
    else if (st->holds) {
        o += _snprintf_s(out + o, n - (size_t)o, _TRUNCATE, ", refreshes each (est.)");
        for (k = 0; k < FPC_BINS && o > 0 && (size_t)o < n; ++k)
            if (st->hold[k]) o += _snprintf_s(out + o, n - (size_t)o, _TRUNCATE, " %d%s:%u", k, k == FPC_BINS - 1 ? "+" : "", st->hold[k]);
    } else
        o += _snprintf_s(out + o, n - (size_t)o, _TRUNCATE, ", no scanline");
    if (o > 0 && (size_t)o < n && st->scans)
        o += _snprintf_s(out + o, n - (size_t)o, _TRUNCATE, ", edge %.1f %%, vblank %.0f %%", 100.0 * st->edge / st->scans,
                         100.0 * st->inVb / st->scans);
    if (o > 0 && (size_t)o < n && st->gaps)
        o += _snprintf_s(out + o, n - (size_t)o, _TRUNCATE, "; gaps vs %.2f ms p50 %.2f p99 %.2f", stepMs,
                         FpcDevPct(st, 0.50), FpcDevPct(st, 0.99));
    if (o > 0 && (size_t)o < n && st->evenOn)
        _snprintf_s(out + o, n - (size_t)o, _TRUNCATE, "; Even locked %.0f %%, late %u, hold %.2f ms", 100.0 * st->locked / st->evenOn,
                    st->late, st->spins ? st->spinMs / st->spins : 0.0);
}

// ---------------------------------------------------------------- the offset: rolling p98 of the frame's work
// w = the time from the frame's deadline D to its end (FxAfterPost). O = p98 over about 2 s + the margin, clamped to
// [0.3 ms, 0.45 x step]; rises within about 0.5 s (time constant 0.1 s), decays over about 5 s (1.5 s).
#define FPC_OFF_N 512
#define FPC_OFF_BINS 401  // 0.05 ms bins 0 .. 20 ms, the last = more
typedef struct {
    float ring[FPC_OFF_N];
    unsigned short h[FPC_OFF_BINS];
    int head, n;
    double off;
    int init;
} FpcOff;
static void FpcOffReset(FpcOff *o) { memset(o, 0, sizeof *o); }
static int FpcOffBin(double w)
{
    int b = w <= 0.0 ? 0 : (int)(w / 0.05);
    return b < FPC_OFF_BINS - 1 ? b : FPC_OFF_BINS - 1;
}
static double FpcOffP98(const FpcOff *o)
{
    unsigned c = 0, want;
    int b;
    if (!o->n) return 0.0;
    want = (unsigned)ceil(0.02 * o->n);
    if (want < 1) want = 1;
    for (b = FPC_OFF_BINS - 1; b >= 0; --b)
        if ((c += o->h[b]) >= want) return (b + 1) * 0.05;  // the bin's top edge
    return 0.0;
}
static double FpcOffUpdate(FpcOff *o, double w, double R, double stepMs, double marginMs)
{
    int win = (int)(2.0 * (R > 0.0 ? R : 60.0));
    double target, lo = 0.3, hi = 0.45 * stepMs, dt = R > 0.0 ? 1.0 / R : 1.0 / 60.0;
    if (win < 32) win = 32;
    if (win > FPC_OFF_N) win = FPC_OFF_N;
    while (o->n >= win) {  // drop the oldest
        const int old = (o->head - o->n + FPC_OFF_N) % FPC_OFF_N;
        --o->h[FpcOffBin(o->ring[old])];
        --o->n;
    }
    o->ring[o->head] = (float)w;
    ++o->h[FpcOffBin(w)];
    o->head = (o->head + 1) % FPC_OFF_N;
    ++o->n;
    target = FpcOffP98(o) + marginMs;
    if (hi < lo) hi = lo;
    if (target < lo) target = lo;
    if (target > hi) target = hi;
    if (!o->init) o->off = target, o->init = 1;
    else if (target > o->off) o->off += (target - o->off) * (dt / 0.1 > 1.0 ? 1.0 : dt / 0.1);
    else o->off += (target - o->off) * (dt / 1.5);
    return o->off;
}

// v3.70 fix 2 (Codex FP370-003): a whole ratio within 0.5 % can still drift more per frame than the lock may correct: the game's step
// is 1000 / R ms, n refreshes are n x 1000 / H; the lock moves the deadline by at most nudgeMs a frame, so it can only follow a drift
// up to that (60 fps on 179.2 Hz drifts 74 us a frame: past the 50 us cap, no lock, offset-only pacing). 1 = the lock can follow.
static int FpcLockDriftOk(double R, double H, double nudgeMs)
{
    const int n = FpcWhole(R, H);
    if (n < 1 || R <= 0.0 || H <= 0.0) return 0;
    return fabs(1000.0 / R - (double)n * 1000.0 / H) <= nudgeMs + 1e-9;
}

// ---------------------------------------------------------------- Frame Pacing Even
// Each frame (at its end, FxAfterPost, before EndScene / Present): T = D + O; a frame already past T + margin is late (no
// hold, a resync: 0.5 s with no hold and no nudge); else hold until T, never past D + 0.5 x step and never longer than one
// refresh from now (fail open). The lock (a fixed grid with a whole ratio and a scanline anchor): the slack from T to the
// next latch is kept at S = max(phase, 0.5 P) (at most 0.9 P) by moving the game's next deadline by
// clamp(0.1 x e, +-nudge) a frame (e = S - slack, wrapped).
typedef struct {
    double phaseMs, nudgeMs, marginMs;  // [Window] PacingPhaseMs (3.0), PacingNudgeUs (50) / 1000, PacingMarginUs (250) / 1000
    int lockOn;                         // [Window] PacingLock (1)
    FpcOff off;
    double graceUntil;
    int resyncs;
} FpcPacer;
typedef struct {
    double holdTo;  // > 0: hold until this time (ms)
    double nudge;   // ms to take off the game's deadline (positive = earlier)
    double e, O;    // the phase error, the offset
    int late, grace, lockActive, locked;
} FpcOut;
static void FpcPacerInit(FpcPacer *p, double phaseMs, double nudgeMs, double marginMs, int lockOn)
{
    memset(p, 0, sizeof *p);
    p->phaseMs = phaseMs, p->nudgeMs = nudgeMs, p->marginMs = marginMs, p->lockOn = lockOn;
}
// a room / rate / monitor change, a return to the front, a reset: the offset and the lock start again after 0.5 s
static void FpcPacerResync(FpcPacer *p, double now)
{
    FpcOffReset(&p->off);
    p->graceUntil = now + 500.0;
    ++p->resyncs;
}
static double FpcSlackTarget(double phaseMs, double P)
{
    double S = phaseMs > 0.5 * P ? phaseMs : 0.5 * P;
    return S > 0.9 * P ? 0.9 * P : S;
}
// lockOk: the verdict is fixed / at the top, the ratio is whole and the scanline works (the caller decides)
static FpcOut FpcPaceFrame(FpcPacer *p, double now, double D, double stepMs, double R, double P, int lockOk, int anchorOk, double anchor)
{
    FpcOut r;
    double T, cap;
    memset(&r, 0, sizeof r);
    r.O = FpcOffUpdate(&p->off, now - D, R, stepMs, p->marginMs);
    if (now < p->graceUntil) {
        r.grace = 1;
        return r;
    }
    T = D + r.O;
    if (now >= T + p->marginMs) {  // late: present at once; resync
        r.late = 1;
        p->graceUntil = now + 500.0;
        return r;
    }
    cap = D + 0.5 * stepMs;
    if (P > 0.0 && now + P < cap) cap = now + P;  // never longer than a refresh
    if (P <= 0.0) cap = now;  // no refresh known (the measurement failed): no hold (fail open)
    if (T > cap) T = cap;
    if (T > now) r.holdTo = T;
    if (p->lockOn && lockOk && anchorOk && P > 0.0) {
        const double S = FpcSlackTarget(p->phaseMs, P);
        const double slack = FpcNextLatch(T, 0.0, anchor, P) - T;  // [0, P)
        double nd;
        r.lockActive = 1;
        r.e = FpcWrap(S - slack, P);
        nd = 0.1 * r.e;
        if (nd > p->nudgeMs) nd = p->nudgeMs;
        if (nd < -p->nudgeMs) nd = -p->nudgeMs;
        r.nudge = nd;
        r.locked = fabs(r.e) < 0.3;
    }
    return r;
}
#endif
