// steprep_sim.h - v3.81 G2: the pure part of the held-key repeat of the Options number rows (test\steprep_test.c).
// User (v3.81): "When adjusting for percentages always allow us to quick scroll continuously while held down."
// Until v3.80 every row stepped by StepValue (sh4windowmod.c) took new presses only and WRAPPED at the ends. The rows whose
// words are numbers or percentages (tools\gen_reprows.py -> steprep_rows.h kRepRows: World FOV, Stereo Width, Shadow Darkness,
// ...) now walk their list while Left / Right is held, with the timing of every value row (v3.83: holdrep_sim.h; a function of the time
// held alone, so 30 .. 180 fps give the same walk) and STOP at both ends (no wrap, one buzzer, then nothing until the key is let go). Named lists and toggles
// keep StepValue's wrap: repeating a wrapping list would only cycle through it.
// The game-facing part (the key reads, the cursor row test, the sounds) is steprep.inc.
#ifndef STEPREP_SIM_H
#define STEPREP_SIM_H
#include "layout_sim.h"   // OLS_* (the rows' identity)
#include "holdrep_sim.h"  // v3.83 RZ: the one hold clock (HrFrame)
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

// v3.83 RZ (R1): the timing is holdrep_sim.h's (one clock for every value row): the first repeat at 400 ms, a slow walk that
// eases up to 25 % of the list a second (count / 4 steps a second: a 100-entry list takes 4 s end to end, a 12-entry list
// 3 steps a second at most), a gap or a new press starting again, a cap of 1 % of the list a call. The step in thousandths
// of a percent of the list is 100000 / count.
typedef struct { HrHold hr; int key; } SrHold;  // key = the row (page * 256 + row); hr.stop = the direction a held key ended on
static void SrReset(SrHold *h) { HrReset(&h->hr), h->hr.stop = 0; }
static int SrStepMilli(int count) { return count > 1 ? (100000 / count > 0 ? 100000 / count : 1) : 100000; }

typedef struct { int v, count, nv; } SrApplyCtx;
static int SrApply(void *ctx, int steps)  // the row's apply: the value clamped to the list (no wrap); 1 = it moved
{
    SrApplyCtx *c = (SrApplyCtx *)ctx;
    int nv = c->v + steps;
    if (nv < 0) nv = 0;
    if (nv > c->count - 1) nv = c->count - 1;
    c->nv = nv;
    return nv != c->v;
}

// One frame of one row. v = the shown value 0 .. count - 1; held / press: -1, 0, +1 (WtHeldDir / WtPressDir, or a confirm);
// key = which row (a different key starts a new hold). Returns the new value (clamped), or -1 = nothing changed;
// *buzz = 1 when this frame ran into an end (the caller plays the buzzer once; the hold then waits for the key to be let go).
static int SrStep(SrHold *h, int key, int v, int count, int held, int press, unsigned nowMs, int *buzz)
{
    SrApplyCtx c;
    int r;
    *buzz = 0;
    if (count < 2) return -1;
    if (key != h->key) {
        SrReset(h);
        h->key = key;
    }
    if (v < 0) v = 0;
    if (v > count - 1) v = count - 1;
    c.v = v, c.count = count, c.nv = v;
    r = HrFrame(&h->hr, held, press, nowMs, SrStepMilli(count), SrApply, &c);
    if (r == HR_ENDED) {  // at the end already: the buzzer, once per press / hold
        *buzz = 1;
        return -1;
    }
    return r == HR_MOVED ? c.nv : -1;
}
#endif
