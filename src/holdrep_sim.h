// holdrep_sim.h - v3.83 RZ (R1): the ONE hold-to-repeat clock of the Options value rows, pure (test\holdrep_test.c).
// User (v3.83): "In multiple submenus the left/right percentage cycle continuous scroll feature is not handled correctly.
// Sometimes it sticks and also jumps very far after pausing the press and continuing making it challenging to place an exact
// number."
// What was wrong (INV_MENU R1): the speed table (weights_sim.h WtRepTenths) counts TENTHS of a percent, but the Enemy Drops
// and Fine Tune rows step 0.05 % / 0.01 %, so a long hold ran at 80 .. 400 %/s (Fine Tune's x25 ramp came after the per-call
// cap); a hold was forgotten only on a call that saw the key up, so a pause the input did not see resumed the OLD clock; a new
// press did not restart the clock; a refused step ended the repeat.
// The rules here (every hold state: Chances rows, weight rows, Options number rows):
//  - the speed is a function of the time held since the LAST press / direction change, in the ROW'S OWN step: stepMilli =
//    the step in thousandths of a percent (Fine Tune 10, Enemy Drops 50, a weight tenth 100, a share 500, a list row 100000 /
//    count). The first step is the press; the first repeat at 400 ms; then a slow walk of HR_V0 steps a second that
//    eases up (rate grows with the cube of the time) to the top, 25 % a second (HR_TOP_MILLI), reached HR_RAMP_MS later
//    and never passed, whatever the step size: a row with a big step has a low top rate in steps, so the top is the same
//    in percent. A row whose top rate is below HR_V0 never goes faster than its top.
//  - a call more than HR_GAP_MS after the last one = the key was let go unseen: the hold starts again (SrStep's rule).
//  - a new press (or the other direction) restarts the clock; a press 'edge' within HR_PRESS_MIN_MS of the last one in the
//    same direction is taken as the system's key repeat and does not restart (INFERRED guard, see NOTES_RZ.md).
//  - the per-frame cap is applied to the final count: at most HR_CAP_MILLI (1 %) of the row a call, whatever a hitch or a
//    slow frame rate asks for (the steps beyond it are dropped, as a hitch never jumps far).
//  - a refused step is retried as ONE step (a big step can be refused by clamp / share rounding where a single one fits);
//    only when the single step is refused too is it the end: one buzzer, then nothing until the key is let go or reversed.
#ifndef HOLDREP_SIM_H
#define HOLDREP_SIM_H

#define HR_GAP_MS 250u          // a longer gap between two calls = the hold ended unseen
#define HR_FIRST_MS 400u        // the first repeat after the press
#define HR_RAMP_MS 3500u        // from the first repeat to the top rate
#define HR_V0 6.0               // the slow walk's steps a second
#define HR_TOP_MILLI 25000.0    // the top speed: 25 % a second (thousandths of a percent)
#define HR_CAP_MILLI 1000       // the most a call moves: 1 % of the row
#define HR_PRESS_MIN_MS 90u     // presses closer than this in one direction are a key repeat, not a new press

typedef struct { int dir, stop; unsigned t0, last, lastPress, given, stopMs; } HrHold;  // dir = the held direction of the clock; stop = the direction a refusal ended on; stopMs = the last call that saw it (v3.84 MO)
static void HrReset(HrHold *h) { h->dir = 0, h->t0 = 0, h->last = 0, h->lastPress = 0, h->given = 0; }  // (stop is cleared by HrFrame when the key is let go)

static int HrCap(int stepMilli)  // the most steps a call gives
{
    const int c = stepMilli > 0 ? HR_CAP_MILLI / stepMilli : 1;
    return c < 1 ? 1 : c;
}

// the steps due after ms held (2 at 400 ms: the press and the first repeat; 1 before)
static unsigned HrDue(unsigned ms, int stepMilli)
{
    double vtop, v0, s, c;
    const double T = (double)HR_RAMP_MS / 1000.0;
    if (ms < HR_FIRST_MS) return 1;
    if (ms > 0xFFFFFFu) ms = 0xFFFFFFu;
    vtop = HR_TOP_MILLI / (double)(stepMilli > 0 ? stepMilli : 1);
    v0 = HR_V0 < vtop ? HR_V0 : vtop;
    s = (double)(ms - HR_FIRST_MS) / 1000.0;
    // the rate eases up with the CUBE of the time since the first repeat: v = v0 + (vtop - v0) (s / T)^3, so the first seconds stay
    // single steps and the speed comes late; its integral is the steps due
    if (s <= T) c = v0 * s + (vtop - v0) * s * s * s * s / (4.0 * T * T * T);
    else c = v0 * T + (vtop - v0) * T / 4.0 + vtop * (s - T);
    return 2u + (unsigned)c;
}

// The signed steps this call (held: the direction held now, press: a new press this frame, both -1 / 0 / +1). Updates the clock.
static int HrStep(HrHold *h, int held, int press, unsigned nowMs, int stepMilli)
{
    unsigned p, dlt;
    const int cap = HrCap(stepMilli);
    if (h->dir && nowMs - h->last > HR_GAP_MS) HrReset(h);  // the hold ended unseen
    h->last = nowMs;
    if (!held) {  // a tap (or nothing): one step
        h->dir = 0, h->t0 = 0, h->given = 0;
        if (press) h->lastPress = nowMs;
        return press;
    }
    if (held != h->dir) {  // a new hold, or the other way: the clock starts
        h->dir = held, h->t0 = nowMs, h->given = 1;
        h->lastPress = nowMs;
        return held;
    }
    if (press) {
        const int quick = nowMs - h->lastPress < HR_PRESS_MIN_MS && press == held;
        h->lastPress = nowMs;
        if (!quick) {  // a new press while the key is down (another key, a click): the clock starts again
            h->t0 = nowMs, h->given = 1;
            return held;
        }
    }
    p = HrDue(nowMs - h->t0, stepMilli);
    dlt = p > h->given ? p - h->given : 0;
    if (dlt > (unsigned)cap) dlt = (unsigned)cap;
    h->given = p;
    return held * (int)dlt;
}

// what a row's apply does with n signed steps: 1 = it moved, 0 = refused (the clamp, the end, share rounding)
typedef int (*HrApply)(void *ctx, int steps);
enum { HR_NONE, HR_MOVED, HR_ENDED };  // HR_ENDED: refused even as one step; the caller plays the buzzer once
// One frame of one row's hold: a refusal stops the hold only when a single step is refused too (until the key is let go or reversed)
static int HrFrame(HrHold *h, int held, int press, unsigned nowMs, int stepMilli, HrApply fn, void *ctx)
{
    int n, one;
    // v3.84 MO: a release no call saw (the mouse: no row-input call after the button goes up; the pad the same) clears the stop
    // after HR_GAP_MS, so a new click / press on the same arrow at the end buzzes again instead of doing nothing (INV_MOUSE 3.5)
    if (h->stop && nowMs - h->stopMs > HR_GAP_MS) h->stop = 0;
    if (held != h->stop) h->stop = 0;
    if (h->stop) {
        h->stopMs = nowMs;
        return HR_NONE;
    }
    n = HrStep(h, held, press, nowMs, stepMilli);
    if (!n) return HR_NONE;
    if (fn(ctx, n)) return HR_MOVED;
    one = n < 0 ? -1 : 1;
    if (n != one && fn(ctx, one)) return HR_MOVED;
    h->stop = held, h->stopMs = nowMs;
    HrReset(h);
    return HR_ENDED;
}
#endif
