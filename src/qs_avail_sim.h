// v3.33 MENU333: the pure logic behind the Extra Menu's Quick Save / Quick Load rows (extramenu.inc EmQsRows) and the
// quick-save guard's file test (quicksave.inc QsFilesLoading). No game memory: test\qs_avail_test.c
// (test\build_qs_avail_test.cmd).
//
// v3.32 drew both rows from a test made every frame that also asked "is the game's read queue empty" (0x573370(1)).
// The music / ambience streams refill through that same queue (SndVoice 0x40B..., 0x96000-byte reads from bgm.sh4 /
// se.sh4, also while the pause is up), so the rows went grey for the few frames of every refill ("flash greyed out at
// random intervals") and stayed grey where the streams refill back to back. Now: sound-pack reads do not count, the
// passing states (a fade, a data file loading, a message) do not grey a row (the confirm waits for them instead), and
// what is left is held for QS_HOLD_MS before the row changes its look.
#ifndef QS_AVAIL_SIM_H
#define QS_AVAIL_SIM_H

#define QS_HOLD_MS 300       // a row changes its look only after the new state held this long
#define QS_FLAP_WIN_MS 1000  // the window the raw changes are counted in
#define QS_FLAP_MAX 4        // more raw changes than this in one window: an anomaly (logged once a window)
#define QS_WAIT_MS 2000      // a confirm waits this long for a passing state (fade, data file, message) to end

typedef struct {
    int shown;               // what the row shows: 1 available, 0 grey
    int raw;                 // the last raw test
    unsigned rawSince;       // when raw last changed (ms, GetTickCount)
    unsigned winStart;       // the flap window's start
    int flips;               // raw changes in this window
    int flagged;             // this window has been reported
} QsAvail;

// The sub-list opens: the row shows the state of this moment at once.
static void QsAvailOpen(QsAvail *a, int raw, unsigned now)
{
    a->shown = a->raw = raw ? 1 : 0;
    a->rawSince = a->winStart = now;
    a->flips = 0;
    a->flagged = 0;
}

// One evaluation, at any rate (every drawn frame). Returns bit 0: the shown state changed; bit 1: the raw state changed
// more than QS_FLAP_MAX times inside the current window (once per window). Times are unsigned ms: wrap-safe.
static int QsAvailStep(QsAvail *a, int raw, unsigned now)
{
    int r = 0;
    raw = raw ? 1 : 0;
    if (now - a->winStart >= QS_FLAP_WIN_MS) {
        a->winStart = now;
        a->flips = 0;
        a->flagged = 0;
    }
    if (raw != a->raw) {
        a->raw = raw;
        a->rawSince = now;
        if (++a->flips > QS_FLAP_MAX && !a->flagged) {
            a->flagged = 1;
            r |= 2;
        }
    }
    if (a->shown != a->raw && now - a->rawSince >= QS_HOLD_MS) {
        a->shown = a->raw;
        r |= 1;
    }
    return r;
}

// A read-queue entry's path names a sound pack ("*.sh4": bgm.sh4, se.sh4, bd.sh4 ... the streams, sound banks and
// cutscene voices). The game's data files are "*.bin" (file.c gFileTable); a sound read never touches a save image.
static int QsIsSoundPath(const char *p, unsigned max)
{
    unsigned n = 0;
    while (n < max && p[n]) ++n;
    if (n < 4) return 0;
    return p[n - 4] == '.' && (p[n - 3] | 0x20) == 's' && (p[n - 2] | 0x20) == 'h' && p[n - 1] == '4';
}

// v3.66 WP366 (QS365): "a message is showing" = the message script's overlay really runs: gMsgScript (0x108CE70)
// `started` (+0x1C, 0x108CE8C: the overlay callback is registered) and not `ended` (+0x28, 0x108CE98: EventOverlayLeave
// succeeded) [decomp include/msgscript.h; msgscript_509e10.c MsgScriptIsEnded / MsgScriptStart's memset]. v3.33 .. v3.65
// read `answer` (+0x08, 0x108CE78) instead: the last question page's answer, which stays 1 / 2 after a Yes / No page
// until the NEXT script starts, so every Quick Save after a question (the Water Prison peep, a door "use the key?")
// waited 2 s and was refused. The answer word is no part of the test.
// v3.66 FIX1B R5 (MODES_CUTSCENES_AUDIT_366 R5): + cb = the sub-mode callback now ([0x107BF5C], gSubModeCallback, decomp
// menu_4f8a30.c). The script's overlay runs exactly while that callback is MsgScriptUpdate 0x50A5A0: MsgScriptIsEnded /
// MsgScriptIsEndedKeepOverlay register it in the frame they set `started` (msgscript_509e10.c:651-653 / 668-670; the
// request leaves the state at -1, so 0x4F8E40 takes it), it stays through the request frame (state 0, request 1) and the
// overlay, and only SubModeReset clears it: the LEAVING step after EventOverlayLeave (when `ended` is set too), or
// MenuSubModeReset 0x4F8B80 / the pause's own reopen (extramenu.inc pm_reopen, EmToPause) tearing the overlay down without
// the script's end. In that last case `started` 1 / `ended` 0 stayed until the next MsgScriptStart and refused Quick Save /
// Quick Load (and sent the pause's Quick Load the close-first way) for as long: now it does not count once the callback is
// gone. The question itself still counts (callback set); its sub-mode 1 is also refused by QsGuardHard's 0x107BF54 test.
// The same test is the screen-effects' "the message overlay runs" (post.inc / screenfx.inc: overlay 1 with 0x50A5A0).
#define QS_MSG_CB 0x50A5A0u  // MsgScriptUpdate (msgscript_509e10.c, FUNCTION 0x0050a5a0)
static int QsMsgUpOf(int started, int ended, unsigned cb)
{
    return started != 0 && ended == 0 && cb == QS_MSG_CB;  // v3.66 FIX1B R5: + cb
}

#endif
