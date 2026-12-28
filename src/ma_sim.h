// ma_sim.h - v3.84 MO: the mouse hold on an Options row's left / right arrow, pure (test\mousehold_test.c).
// User (v3.84): "Make sure the mouse is given option to auto-scroll cycle arrows everywhere like the controller on continuous
// holds." Cause (INV_MOUSE): the game's page input 0x525AA0 calls the cursor row's input on a held pad direction every frame
// (0x5542A0 & 0x0C) but on the mouse only on the click edge (0x405490 at 0x525E41), so a held button never reached the hold
// clock (holdrep_sim.h). Fix: the call at 0x525E41 goes to MaPageClick (menuclick.inc), which answers the stock click edge OR
// an armed hold, so the row input runs every held frame as for the pad, and its held direction comes from MaHeldDir.
// The rules (one state, MaHold):
//  - arm: a click edge with the cursor row's left (dir -1) or right (dir +1) arrow flag set, on a hold row, nothing busy,
//    Options open, the site on. The click itself is the stock answer (exactly one step: the clock's new-hold branch).
//  - disarm: button up; the arm's arrow flag off (the cursor left the arrow; coming back with the button down does NOT resume:
//    a new click is needed); another cursor row or page; a slide / fade / page request; Options closed; a click elsewhere;
//    the game's window not in front, or no Options row drawn for MA_DRAW_GAP ms (v3.84 FIX3; no resume either).
//  - a hold row is one whose input runs the hold clock and repeats with a held pad direction: the Chances value rows (not the
//    pickers, not the action rows), the weight rows and the Share rows, the Options number rows (steprep_rows.h). Any other
//    row: no arm (a held click is one step, as the pad's press-only rows).
//  - v3.99.0 SMALL: the volume bars (Music, SFX, Voice Volume) too. Their inputs (0x524C00 / 0x524CD0, SndVoiceIn) step on the click
//    edge alone and never ask the held direction, so MaPageClick makes their held steps itself, on the frames MaBarDue says.
#ifndef MA_SIM_H
#define MA_SIM_H
#include "holdrep_sim.h"  // v3.99.0 SMALL: the one hold clock (HrStep), for the volume bars

typedef struct { int dir, lp, row; } MaHold;  // dir 0 = not armed
typedef struct {
    int on;          // the site is installed and Options is open
    int button;      // 0x5FF28C == 1 (the left button down now)
    int edge;        // 0x405490 (the button went down this frame)
    int flagL, flagR;  // [0x1092214] / [0x1092218]: the cursor row's arrow under the mouse (written by the page input this frame)
    int lp, row;     // the page and cursor row now
    int busy;        // FcBusy(): a slide, a fade, a page request
    int holdRow;     // MaHoldKind of the cursor row
    int front;       // v3.84 FIX3 (MO-FOCUS-001): the game's window is the foreground window (InFront)
    unsigned drawAge;  // v3.84 FIX3: ms since an Options row was last drawn (MaFrameNote's stamp; huge = never / long ago)
} MaIn;

// v3.84 FIX3 (Codex MO-FOCUS-001): a hold lives only while the game is in front and Options is still being drawn. With
// KeepActive the game keeps running (and drawing Options) behind another window with the button still down; the hold must
// not repeat there, and focus coming back with the button still down does not resume it (a new click is needed). Options
// no longer drawn (closed, a load) for longer than MA_DRAW_GAP ends it too. Checked by the page input's click test, the
// row inputs' held direction, the row draw AND the frame end (MaFrameEnd: it runs while unfocused and after Options closed).
#define MA_DRAW_GAP 200u
static int MaLive(int front, unsigned drawAge) { return front && drawAge <= MA_DRAW_GAP; }
static void MaFrameEnd(MaHold *h, int front, unsigned drawAge)
{
    if (h->dir && !MaLive(front, drawAge)) h->dir = 0;
}
// every opening of Options (ResetPages, 523E4B): a hold from before the menu closed never resumes, however short the close
static void MaOptionsOpen(MaHold *h) { h->dir = 0; }

// the row kinds (the caller maps its own OLK_* / CNR_* to these)
enum { MAK_OTHER, MAK_WEIGHT, MAK_SHARE, MAK_CHANCE_VALUE, MAK_CHANCE_PICKER, MAK_CHANCE_ACTION, MAK_NUMBER, MAK_BAR /* v3.99.0 SMALL */ };
static int MaHoldKind(int k) { return k == MAK_WEIGHT || k == MAK_SHARE || k == MAK_CHANCE_VALUE || k == MAK_NUMBER || k == MAK_BAR; }

static int MaStillHeld(const MaHold *h, const MaIn *in)
{
    return h->dir && in->on && MaLive(in->front, in->drawAge) && in->button && !in->busy && in->lp == h->lp && in->row == h->row && (h->dir < 0 ? in->flagL : in->flagR);
}
// once a frame where the page input's flags are seen (the row draw): an armed hold whose arrow, button, row or page is gone ends
static void MaCheck(MaHold *h, const MaIn *in)
{
    if (h->dir && !MaStillHeld(h, in)) h->dir = 0;
}
// the call at 0x525E41 (the page input reaches it only when one of the cursor row's three rect flags is set): 1 = call the
// cursor row's input. stock = what 0x405490 answered (the click edge).
static int MaGate(MaHold *h, const MaIn *in)
{
    MaCheck(h, in);
    if (in->edge) {  // a click: the stock answer; it arms only on an arrow of a hold row
        h->dir = 0;
        if (in->on && MaLive(in->front, in->drawAge) && in->button && !in->busy && in->holdRow && (in->flagL || in->flagR))
            h->dir = in->flagR ? 1 : -1, h->lp = in->lp, h->row = in->row;  // (the right arrow first, as WtHeldDir reads them)
        return 1;
    }
    return h->dir != 0;
}
// the held direction the row inputs read (WtHeldDir's mouse part): the armed direction while it still holds, else 0
static int MaDir(const MaHold *h, const MaIn *in) { return MaStillHeld(h, in) ? h->dir : 0; }
// v3.99.0 SMALL: a volume bar under an armed hold (after MaGate): 1 = this frame makes one held step. The click's own step is the
// stock input's (edge: only the clock starts). other = the pad / keys hold a direction or Enter is new: their step alone, by the
// game's own repeat. The speed is every other row's (holdrep_sim.h): a segment is 10 % of the row, as an Opacity step.
#define MA_BAR_MILLI 10000
static int MaBarDue(HrHold *c, const MaHold *h, int bar, int edge, int other, unsigned nowMs)
{
    if (!h->dir || !bar) {
        HrReset(c);
        return 0;
    }
    if (edge) HrReset(c);
    return HrStep(c, h->dir, edge ? h->dir : 0, nowMs, MA_BAR_MILLI) != 0 && !edge && !other;
}
#endif
