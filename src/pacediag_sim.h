// v3.69 DF369 (R4 F1 diagnostic): how many display refreshes each picture got. Pure part: the refresh index of a QPC time from
// DWM's timing (qpcVBlank = a vblank's time, refresh = its index, period in QPC ticks), the histogram of refreshes per picture
// and its line. No game address. Test: test\pacediag_test.c. Nothing here changes a present.
#ifndef PACEDIAG_SIM_H
#define PACEDIAG_SIM_H
#include <string.h>
#include <stdio.h>

#define PD_BINS 7  // 0 .. 5 refreshes, 6 = 6 or more
typedef struct { unsigned n[PD_BINS]; unsigned pics; double sum; } PdHist;
static void PdHistReset(PdHist *h) { memset(h, 0, sizeof *h); }
// the vblank index at QPC time t (0 = the timing is unusable)
static long long PdRefreshAt(long long t, long long qpcVBlank, long long period, long long refreshAtVBlank)
{
    long long d;
    if (period <= 0 || refreshAtVBlank <= 0) return 0;
    d = t - qpcVBlank;
    return refreshAtVBlank + (d >= 0 ? d / period : -((-d + period - 1) / period));
}
// one picture: the refreshes since the last one (>= 1000 or < 0: a gap, not counted)
static int PdHistAdd(PdHist *h, long long delta)
{
    if (delta < 0 || delta > 60) return 0;
    ++h->n[delta >= PD_BINS - 1 ? PD_BINS - 1 : (int)delta], ++h->pics, h->sum += (double)delta;
    return 1;
}
// "N pictures, refreshes each 0:a 1:b 2:c 3:d 4:e 5:f 6+:g, mean m.mm; even = share of the commonest count"
static void PdHistText(const PdHist *h, char *out, size_t n)
{
    int k, best = 0, o;
    if (!h->pics) {
        _snprintf_s(out, n, _TRUNCATE, "no pictures");
        return;
    }
    for (k = 1; k < PD_BINS; ++k)
        if (h->n[k] > h->n[best]) best = k;
    o = _snprintf_s(out, n, _TRUNCATE, "%u pictures, refreshes each", h->pics);
    for (k = 0; k < PD_BINS && o > 0 && (size_t)o < n; ++k)
        if (h->n[k]) o += _snprintf_s(out + o, n - (size_t)o, _TRUNCATE, " %d%s:%u", k, k == PD_BINS - 1 ? "+" : "", h->n[k]);
    if (o > 0 && (size_t)o < n)
        _snprintf_s(out + o, n - (size_t)o, _TRUNCATE, ", mean %.2f, %.0f %% on %d", h->sum / h->pics, 100.0 * h->n[best] / h->pics, best);
}
#endif
