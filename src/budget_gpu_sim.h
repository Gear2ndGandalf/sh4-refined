// v3.69 DF369 (R4 F2, the user's QA 2026-12-02: the rate guard dropped 180 -> 120 -> 60 with "effects 0.00 ms", level 0, while
// depth of field and the Otherworld lens cost GPU time the ledger cannot see): the GPU ladder. A second, small governor beside
// budget_sim.h's BgGov. At a high rate, when the effect budget has nothing left to shed and frames still miss (BgGov's yieldT),
// it takes one GPU-side level at a time through a blind step, judged like BgGov's: kept when the frames get 3 % shorter within
// 1.5 s, else taken back and not tried for 20 s (doubling to 120 s). The rate guard waits while a level is untried or pending
// (GpuGovExhausted). Levels: 1 depth of field in half steps (v3.70.1 DF3701: every other quarter step, still blended; v3.69 drew
// whole levels here, hard band edges), 2 depth of field's far side only (in half steps too),
// 3 depth of field off, 4 the Otherworld lens off (fix 2, audit R5: with depth of field already off, or never drawing, this step turns the lens off
// alone: a step goes to the next level that changes something drawn now, so an Otherworld room without depth of field tries level 4 at once).
// Below a high rate it is always 0 (60 fps frames are pinned already).
// Pure code: test\budget_gpu_test.c. No game address in here.
#ifndef BUDGET_GPU_SIM_H
#define BUDGET_GPU_SIM_H
#include <string.h>

enum { BGG_FULL, BGG_HALF, BGG_FAR, BGG_OFF, BGG_LENS, BGG_N };  // BGG_OFF = depth of field off; BGG_LENS = the Otherworld lens off as well (fix 2)
#define BGG_MAX (BGG_N - 1)
static const char *const kBggText[BGG_N] = { "GPU settings full", "depth of field in half steps (every other eased step)",
                                              "depth of field: the far side only", "depth of field off", "the Otherworld lens off (depth of field off too)" };
#define BGG_NEED_S    0.25f   // BgGov's yieldT (late with nothing to shed) this long: a GPU step may be tried
#define BGG_HOLD_S    1.00f   // between two steps
#define BGG_POST0_S   0.50f   // the verdict's frames start this long after a step
#define BGG_SETTLE_S  1.50f   // the verdict
#define BGG_GAIN      0.03f   // the frames must get this much shorter (share) to keep a step
#define BGG_RETRY_S   20.0f   // no new try after a take-back; doubles to BGG_RETRY_MAX
#define BGG_RETRY_MAX 120.0f
#define BGG_UP_S      6.0f    // calm this long (BgGov's late share under BG_HR_CALM): one level back; doubles (to BGG_UP_MAX) when
#define BGG_UP_MAX    60.0f   // a step up is followed by a step down within BGG_REBOUND_S
#define BGG_REBOUND_S 10.0f

typedef struct {
    int level, pend, base;
    float holdT, calmT, backoff, retryHold, retry, atFrame, sinceUp;
    double postSum, postW;
    int steps, kept, back, ups, verdict;  // verdict: this frame 1 kept, 2 taken back
} GpuGov;
static void GpuGovReset(GpuGov *g)
{
    memset(g, 0, sizeof *g);
    g->backoff = BGG_UP_S;
    g->retry = BGG_RETRY_S;
    g->holdT = g->sinceUp = 1.0e6f;
}
static void GpuGovRoomNew(GpuGov *g)  // a new scene: a try may come at once again
{
    g->retryHold = 0.0f;
    g->retry = BGG_RETRY_S;
}
// useful: bit L = level L changes something now (DoF draws / the lens shows). 1 = nothing left for the guard to wait for.
// fix 2 (audit R5): the next level is the first one above the current that is useful (a lens-only room has only level 4); 0 = none
static int GpuGovNext(const GpuGov *g, unsigned useful)
{
    int l;
    for (l = g->level + 1; l <= BGG_MAX; ++l)
        if (useful >> l & 1u) return l;
    return 0;
}
static int GpuGovExhausted(const GpuGov *g, unsigned useful, int hr)
{
    if (!hr || g->pend) return !hr;
    return g->level >= BGG_MAX || !GpuGovNext(g, useful) || g->retryHold > 0.0f;
}
// One play frame. need = BgGov's yieldT >= BGG_NEED_S; calm = its late share is calm; frameE = its smoothed frame (ms).
// Returns +1 a level down (more shed), -1 a level back (a take-back or calm), 0 none.
static int GpuGovStep(GpuGov *g, float dtS, float frameMs, float frameE, int need, int calm, unsigned useful, int hr, int skip)
{
    g->verdict = 0;
    if (!hr) {
        const int had = g->level > 0;
        g->level = g->pend = 0;
        g->calmT = 0.0f;
        return had ? -1 : 0;
    }
    if (skip || !(dtS > 0.0f) || dtS > 0.5f || !(frameMs > 0.0f) || frameMs >= 100.0f) return 0;
    g->holdT += dtS, g->sinceUp += dtS;
    if (g->retryHold > 0.0f) g->retryHold -= dtS;
    if (g->pend && g->holdT >= BGG_POST0_S) g->postSum += (double)frameMs * frameMs, g->postW += frameMs;
    if (g->pend && g->holdT >= BGG_SETTLE_S) {
        const float post = g->postW > 0.0 ? (float)(g->postSum / g->postW) : frameE;
        const float gain = g->atFrame > 0.0f ? (g->atFrame - post) / g->atFrame : 0.0f;
        g->pend = 0;
        if (gain >= BGG_GAIN) {
            g->verdict = 1, ++g->kept;
        } else {
            g->verdict = 2, ++g->back;
            g->level = g->base;
            g->holdT = 0.0f, g->calmT = 0.0f;
            g->retryHold = g->retry;
            g->retry = g->retry * 2.0f > BGG_RETRY_MAX ? BGG_RETRY_MAX : g->retry * 2.0f;
            return -1;
        }
    }
    if (need && !g->pend && g->holdT >= BGG_HOLD_S && g->retryHold <= 0.0f && g->level < BGG_MAX && GpuGovNext(g, useful)) {
        if (g->sinceUp < BGG_REBOUND_S) g->backoff = g->backoff * 2.0f > BGG_UP_MAX ? BGG_UP_MAX : g->backoff * 2.0f;
        g->base = g->level;
        g->atFrame = frameE;
        g->postSum = g->postW = 0.0;
        g->level = GpuGovNext(g, useful), ++g->steps;
        g->pend = 1;
        g->holdT = g->calmT = 0.0f;
        return 1;
    }
    g->calmT = calm && !need ? g->calmT + dtS : 0.0f;
    if (g->level > 0 && !g->pend && g->calmT >= g->backoff && g->holdT >= 2.0f) {
        --g->level;
        ++g->ups;
        g->holdT = g->sinceUp = g->calmT = 0.0f;
        return -1;
    }
    return 0;
}
#endif
