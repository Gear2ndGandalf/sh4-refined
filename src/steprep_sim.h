// steprep_sim.h - v3.81 G2: the pure part of the held-key repeat of the Options number rows (test\steprep_test.c).
// User (v3.81): "When adjusting for percentages always allow us to quick scroll continuously while held down."
// Until v3.80 every row stepped by StepValue (sh4windowmod.c) took new presses only and WRAPPED at the ends. The rows whose
// words are numbers or percentages (tools\gen_reprows.py -> steprep_rows.h kRepRows: World FOV, Stereo Width, Shadow Darkness,
// ...) now walk their list while Left / Right is held, with the timing of the Chances / weight rows (weights_sim.h WtRepStep:
// the first repeat at 400 ms, then 8 steps a second, 16 from 1.2 s; a function of the time held alone, so 30 .. 180 fps give
// the same walk) and STOP at both ends (no wrap, one buzzer, then nothing until the key is let go). Named lists and toggles
// keep StepValue's wrap: repeating a wrapping list would only cycle through it.
// The game-facing part (the key reads, the cursor row test, the sounds) is steprep.inc.
#ifndef STEPREP_SIM_H
#define STEPREP_SIM_H
#include "layout_sim.h"   // OLS_* (the rows' identity)
#include "weights_sim.h"  // WT_REP_FRAME_MAX (the cap of a frame's steps)
#include "steprep_rows.h" // GEN: kRepRows[] (OLS_* of every repeat row)

// the two calls StepValue (sh4windowmod.c) makes first: 1 = the row under the cursor repeats; its value from the keys
static int StepRepWants(void);
static int StepRepValue(int v, int count);

static int SrIsRepSrc(int src)
{
    int i;
    for (i = 0; i < REP_ROWS_N; ++i)
        if (kRepRows[i] == src) return 1;
    return 0;
}

// steps due after ms held (1 at 0 ms): weights_sim.h WtRepTenths' first two phases (0.1 steps at 8 / s from 400 ms, 16 / s
// from 1.2 s), and the 16 / s walk goes on (a list has no 1 % or 5 % phases: the sixteenth step a second is the fastest)
static unsigned SrSteps(unsigned ms)
{
    const unsigned q = (ms > 0xFFFFFFu ? 0xFFFFFFu : ms) * 4u;  // quarter milliseconds (4.6 hours: q stays in 32 bits)
    unsigned t = 1;
    if (ms >= 400u) t += q < 4800u ? (q - 1600u) / 500u + 1u : 7u;
    if (ms >= 1200u) t += (q - 4800u) / 250u + 1u;
    return t;
}

typedef struct { WtRep rep; int key, stop; unsigned lastMs; } SrHold;  // key = the row (page * 256 + row), stop = the direction a held key ended on
#define SR_GAP_MS 250u  // a gap this long between two calls = the cursor was elsewhere: the hold starts again
static void SrReset(SrHold *h) { WtRepReset(&h->rep); h->stop = 0; }

// The steps this frame, signed: a held direction by the clock, else a new press (+-1). Same shape as weights_sim.h WtRepStep.
static int SrRepSteps(WtRep *r, int held, int press, unsigned nowMs)
{
    unsigned p, dlt;
    if (!held) {
        WtRepReset(r);
        return press;
    }
    if (held != r->dir) {
        r->dir = held, r->t0 = nowMs, r->given = 1;
        return held;
    }
    p = SrSteps(nowMs - r->t0);
    dlt = p > r->given ? p - r->given : 0;
    if (dlt > 8u) dlt = 8u;  // (a hitch never jumps far)
    r->given = p;
    return held * (int)dlt;
}

// One frame of one row. v = the shown value 0 .. count - 1; held / press: -1, 0, +1 (WtHeldDir / WtPressDir, or a confirm);
// key = which row (a different key starts a new hold). Returns the new value (clamped), or -1 = nothing changed;
// *buzz = 1 when this frame ran into an end (the caller plays the buzzer once; the hold then waits for the key to be let go).
static int SrStep(SrHold *h, int key, int v, int count, int held, int press, unsigned nowMs, int *buzz)
{
    int steps, nv;
    *buzz = 0;
    if (count < 2) return -1;
    if (key != h->key || nowMs - h->lastMs > SR_GAP_MS) {
        SrReset(h);
        h->key = key;
    }
    h->lastMs = nowMs;
    if (held != h->stop) h->stop = 0;
    if (h->stop) return -1;
    steps = SrRepSteps(&h->rep, held, press, nowMs);
    if (!steps) return -1;
    if (v < 0) v = 0;
    if (v > count - 1) v = count - 1;
    nv = v + steps;
    if (nv < 0) nv = 0;
    if (nv > count - 1) nv = count - 1;
    if (nv == v) {  // at the end already: the buzzer, once per press / hold
        *buzz = 1;
        h->stop = held;
        WtRepReset(&h->rep);
        return -1;
    }
    return nv;
}
#endif
