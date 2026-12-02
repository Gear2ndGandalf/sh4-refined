// v3.33 MENU333: native test of src\qs_avail_sim.h (test\build_qs_avail_test.cmd): the Extra Menu's Quick Save / Quick
// Load row look (hold, first frame, flap anomaly) at 30 / 60 / 120 / 180 fps, the sound-path test, and a model of the
// v3.32 QA report: the read queue pulses for every music / ambience refill (sound reads) and the v3.32 rows, which asked
// "queue empty" every frame, flashed grey; where the refills come back to back they stayed grey.
#include <stdio.h>
#include <string.h>
#include "../src/qs_avail_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static const int kFps[4] = { 30, 60, 120, 180 };

// frame k's time in ms at fps, from t0 (unsigned: wraps like GetTickCount)
static unsigned T(unsigned t0, int k, int fps) { return t0 + (unsigned)((double)k * 1000.0 / fps); }

static void TestOpenAndHold(unsigned t0)
{
    int f;
    for (f = 0; f < 4; ++f) {
        const int fps = kFps[f];
        QsAvail a;
        int k, changedAt = -1, r;
        QsAvailOpen(&a, 0, T(t0, 0, fps));
        CHECK(a.shown == 0, "open grey shows grey at once (%d fps)", fps);
        QsAvailOpen(&a, 1, T(t0, 0, fps));
        CHECK(a.shown == 1, "open available shows available at once (%d fps)", fps);
        // a sustained change to grey at frame 10: the look follows QS_HOLD_MS later (within one frame)
        for (k = 1; k < 10 * fps; ++k) {
            r = QsAvailStep(&a, k < 10, T(t0, k, fps));
            if ((r & 1) && changedAt < 0) changedAt = k;
            CHECK(!(r & 2), "no anomaly for one change (%d fps, frame %d)", fps, k);
        }
        {
            const double ms = (double)(changedAt - 10) * 1000.0 / fps;
            CHECK(changedAt > 0 && ms >= QS_HOLD_MS - 0.01 && ms < QS_HOLD_MS + 1000.0 / fps + 1.0,
                  "grey after %.1f ms of grey (hold %d, %d fps)", ms, QS_HOLD_MS, fps);
        }
        CHECK(a.shown == 0, "ends grey (%d fps)", fps);
    }
}

// pulses shorter than the hold never change the look; a 10 Hz flap is reported once a window, the look held
static void TestPulsesAndFlap(unsigned t0)
{
    int f;
    for (f = 0; f < 4; ++f) {
        const int fps = kFps[f];
        QsAvail a;
        int k, changes = 0, anomalies = 0;
        QsAvailOpen(&a, 1, T(t0, 0, fps));
        for (k = 1; k < 20 * fps; ++k) {  // 20 s: a 150 ms grey pulse every 2 s
            const unsigned ms = T(t0, k, fps) - t0;
            const int raw = (ms % 2000u) >= 150u;
            const int r = QsAvailStep(&a, raw, T(t0, k, fps));
            changes += r & 1;
            anomalies += (r >> 1) & 1;
        }
        CHECK(changes == 0 && anomalies == 0, "150 ms pulses every 2 s: %d look changes, %d anomalies (%d fps)", changes,
              anomalies, fps);
        QsAvailOpen(&a, 1, T(t0, 0, fps));
        changes = anomalies = 0;
        for (k = 1; k < 5 * fps; ++k) {  // 5 s of a 10 Hz flap (50 ms grey / 50 ms clear)
            const unsigned ms = T(t0, k, fps) - t0;
            const int r = QsAvailStep(&a, (ms / 50u) % 2u == 0, T(t0, k, fps));
            changes += r & 1;
            anomalies += (r >> 1) & 1;
        }
        CHECK(changes == 0, "10 Hz flap: the look held (%d changes, %d fps)", changes, fps);
        CHECK(anomalies >= 4 && anomalies <= 6, "10 Hz flap for 5 s: %d anomaly lines (one a window, %d fps)", anomalies, fps);
    }
}

static void TestSoundPath(void)
{
    CHECK(QsIsSoundPath("data\\sound\\bgm.sh4", 0x200), "bgm.sh4 is sound");
    CHECK(QsIsSoundPath("C:\\GAME\\DATA\\SE.SH4", 0x200), "SE.SH4 is sound (case)");
    CHECK(QsIsSoundPath("bd.sh4", 0x200), "bd.sh4 is sound");
    CHECK(!QsIsSoundPath("data\\tw00.bin", 0x200), "tw00.bin is data");
    CHECK(!QsIsSoundPath("data\\x.sh4x", 0x200), ".sh4x is data");
    CHECK(!QsIsSoundPath("sh4", 0x200), "short name is data");
    CHECK(!QsIsSoundPath("", 0x200), "empty is data");
    {
        char p[8] = { 'a', 'b', '.', 's', 'h', '4', 'x', 'x' };  // no terminator within max 6: "ab.sh4"
        CHECK(QsIsSoundPath(p, 6), "bounded scan stops at max");
    }
}

// The v3.32 QA model. raw332 = the hard state && queue empty (sound refills count), raw333 = the hard state (sound reads
// never count; a data-file load is a passing state and does not grey). Count the frames each look shows grey.
static void TestQaModel(unsigned t0)
{
    int f;
    for (f = 0; f < 4; ++f) {
        const int fps = kFps[f];
        int k, grey332 = 0, flashes332 = 0, prev332 = 1, grey333 = 0, grey332s = 0, grey333s = 0;
        QsAvail a, b;
        QsAvailOpen(&a, 1, T(t0, 0, fps));
        QsAvailOpen(&b, 1, T(t0, 0, fps));
        for (k = 1; k < 30 * fps; ++k) {
            const unsigned ms = T(t0, k, fps) - t0;
            const int soundRead = (ms % 2500u) < 120u;        // a refill every 2.5 s, 120 ms in the queue
            const int soundBusy = (ms % 400u) < 330u;         // "Subway": streams refilling back to back
            const int raw332 = !soundRead;
            const int raw332s = !soundBusy;
            int s;
            grey332 += !raw332;
            grey332s += !raw332s;
            if (prev332 && !raw332) ++flashes332;
            prev332 = raw332;
            QsAvailStep(&a, 1, T(t0, k, fps));               // v3.33: sound reads are not a guard at all
            s = QsAvailStep(&b, 1, T(t0, k, fps));
            (void)s;
            grey333 += !a.shown;
            grey333s += !b.shown;
        }
        CHECK(flashes332 >= 11 && grey332 > 0, "v3.32 model flashes grey %d times in 30 s (%d fps)", flashes332, fps);
        CHECK(grey332s > 30 * fps * 7 / 10, "v3.32 model grey %d of %d frames in the busy room (%d fps)", grey332s, 30 * fps, fps);
        CHECK(grey333 == 0 && grey333s == 0, "v3.33: no grey frame (%d / %d, %d fps)", grey333, grey333s, fps);
    }
}

// v3.66 WP366 (QS365): the message test reads started / ended, never the answer word. A model of gMsgScript's three words
// through the user's Water Prison log: idle, the peep's question (started, answer 0), Yes picked (answer 1), the overlay
// left (ended), then nothing for a minute: v3.65's test (answer != 0) said "a message is showing" all that minute.
// v3.66 FIX1B R5: + the sub-mode callback [0x107BF5C]: an overlay torn down without the script's end no longer counts.
static void TestMsgUp(void)
{
    typedef struct { int started, ended, answer; unsigned cb; int up; const char *what; } St;
    static const St kSeq[] = {
        { 0, 0, 0, 0, 0, "start of game: no script ever ran" },
        { 0, 0, 0, 0, 0, "MsgScriptStart (memset), not registered yet" },
        { 1, 0, 0, QS_MSG_CB, 1, "the question page shows" },
        { 1, 0, 1, QS_MSG_CB, 1, "Yes picked, the overlay not left yet" },
        { 1, 1, 1, QS_MSG_CB, 0, "the overlay left (LEAVING step, callback not cleared yet): answer 1 stays" },
        { 1, 1, 1, 0, 0, "the overlay left: answer 1 stays" },
        { 1, 1, 2, 0, 0, "after a No: answer 2 stays" },
        { 1, 0, 2, 0, 0, "an aborted overlay (started, never ended, callback cleared by a reset): not up (R5)" },
        { 1, 0, 0, 0x4F9000u, 0, "a stale script under another overlay's callback: not up (QsGuardHard refuses the overlay)" },
        { 0, 1, 0, 0, 0, "ended without started (skip path): not up" },
        { 0, 0, 0, QS_MSG_CB, 0, "the callback without a started script (never seen): not up" },
    };
    int i;
    for (i = 0; i < (int)(sizeof kSeq / sizeof kSeq[0]); ++i) {
        const St *s = &kSeq[i];
        CHECK(QsMsgUpOf(s->started, s->ended, s->cb) == s->up, "%s: started %d ended %d answer %d cb %08X -> up %d", s->what,
              s->started, s->ended, s->answer, s->cb, s->up);
    }
    CHECK(QsMsgUpOf(7, 0, QS_MSG_CB) == 1 && QsMsgUpOf(1, -1, QS_MSG_CB) == 0, "any non-zero word counts");
    {  // every combination: the answer word never changes the result; the callback must be MsgScriptUpdate
        static const unsigned kCb[3] = { 0, QS_MSG_CB, 0x12345678u };
        int st, en, an, c;
        for (st = 0; st < 2; ++st)
            for (en = 0; en < 2; ++en)
                for (c = 0; c < 3; ++c)
                    for (an = 0; an < 3; ++an)
                        CHECK(QsMsgUpOf(st, en, kCb[c]) == (st && !en && kCb[c] == QS_MSG_CB), "s %d e %d cb %08X a %d", st, en, kCb[c], an);
    }
}

// v3.66 FIX1B R5: a model of the game's sub-mode manager (menu_4f8a30.c: SubModeRequest, MenuOverlaySetCallback,
// MenuSubModeUpdate's STARTING / LEAVING steps, SubModeReset) and of the message script's words (msgscript_509e10.c:
// MsgScriptStart's memset, MsgScriptIsEnded's registration, MsgScriptUpdate's end through EventOverlayLeave), frame by
// frame, with the quick-save guard's two parts that read them: QsGuardHard's "a menu or overlay is open" (outside the
// pause: state or request != 0) and QsGuardPassing's message test. v3.66's first rule (started && !ended) is kept to show R5.
typedef struct { int state, request; unsigned cb; int started, ended, answer, endReq; } QmGame;
static void QmMsgStart(QmGame *g) { g->started = g->ended = g->answer = g->endReq = 0; }  // MsgScriptStart (memset)
static void QmIsEnded(QmGame *g)  // MsgScriptIsEnded 0x50AB20 (the event's wait, each tick until it says 1)
{
    if (g->ended || g->started) return;
    if (g->state == 0 && g->request == 0) {           // EventOverlayRequestSubmode1: SubModeIsFree
        g->state = -1, g->request = 1, g->cb = 0;     // SubModeRequest(SUBMODE_OVERLAY)
        if (g->state != 0) g->cb = QS_MSG_CB;         // EventOverlayRegisterCallback(MsgScriptUpdate): 0x4F8E40
        g->started = 1;
    }
}
static void QmUpdate(QmGame *g)  // MenuSubModeUpdate 0x4F9110, once a tick
{
    if (g->request != 0 && g->state != -1 && g->state != g->request) g->state = g->request, g->request = 0;
    if (g->state == -1) g->state = 0;                                  // STARTING -> NONE (the request stays)
    else if (g->state == 8) g->state = g->request = 0, g->cb = 0;      // LEAVING: SubModeReset
    if (g->state > 0 && g->cb == QS_MSG_CB && g->endReq) g->state = 8, g->ended = 1;  // MsgScriptUpdate: EventOverlayLeave
}
static void QmReset(QmGame *g) { g->state = g->request = 0, g->cb = 0; }  // MenuSubModeReset 0x4F8B80 (no script end)
static int QmUp(const QmGame *g) { return QsMsgUpOf(g->started, g->ended, g->cb); }
static int QmUpV366(const QmGame *g) { return g->started && !g->ended; }
static int QmRefused(const QmGame *g) { return g->state != 0 || g->request != 0 || QmUp(g); }  // F5 outside the pause

static void TestMsgModel(void)
{
    QmGame g;
    int k, frames;
    memset(&g, 0, sizeof g);
    CHECK(!QmUp(&g) && !QmRefused(&g), "model: idle: no message, Quick Save allowed");
    // a question: from the request frame to the overlay's end every frame refuses, and the message test says so too
    QmMsgStart(&g);
    CHECK(!QmUp(&g), "model: MsgScriptStart: not registered yet");
    QmIsEnded(&g);
    CHECK(QmUp(&g) && QmRefused(&g) && g.state == -1, "model: the request frame (state -1): up, refused");
    QmUpdate(&g);
    CHECK(QmUp(&g) && QmRefused(&g) && g.state == 0 && g.request == 1, "model: STARTING -> NONE with the request pending: up, refused");
    for (k = 0; k < 90; ++k) {
        QmUpdate(&g);
        QmIsEnded(&g);
        CHECK(QmUp(&g) && QmRefused(&g) && g.state == 1, "model: the question shows (frame %d): up, refused", k);
    }
    g.answer = 1, g.endReq = 1;  // Yes: the script ends
    QmUpdate(&g);
    CHECK(!QmUp(&g) && g.ended && g.state == 8 && QmRefused(&g), "model: EventOverlayLeave: not up, the LEAVING step still refused");
    QmUpdate(&g);
    CHECK(!QmUp(&g) && !QmRefused(&g) && g.answer == 1 && !g.cb, "model: the overlay gone, answer 1 kept: allowed");
    // the next question, torn down mid-page by a reset (no EventOverlayLeave): R5
    QmMsgStart(&g);
    QmIsEnded(&g);
    QmUpdate(&g);
    QmUpdate(&g);
    CHECK(QmUp(&g) && QmRefused(&g) && g.state == 1, "model: second question up");
    QmReset(&g);
    CHECK(g.started && !g.ended, "model: the reset leaves started 1 / ended 0");
    CHECK(QmUpV366(&g), "model: v3.66's first rule still says a message is showing (the audit's R5)");
    CHECK(!QmUp(&g) && !QmRefused(&g), "model: now: no message (the callback is gone), Quick Save allowed");
    for (frames = 0, k = 0; k < 30 * 120; ++k) {  // two minutes without another script
        QmUpdate(&g);
        frames += QmRefused(&g);
    }
    CHECK(frames == 0, "model: the refusal never outlives the question (%d refused frames in 2 min)", frames);
    // another overlay (the Discard box, an examine page of ours) over the stale script: refused by the overlay test, not the word
    g.state = 1, g.cb = 0x4F9000u;
    CHECK(!QmUp(&g) && QmRefused(&g), "model: another overlay over a stale script: refused (overlay open)");
    QmReset(&g);
    // the pause's own reopen (pm_reopen: state -1, request 2, callback 0) over a stale script: no message
    g.state = -1, g.request = 2, g.cb = 0;
    CHECK(!QmUp(&g), "model: the pause reopened over a stale script: no message (the pause's Quick Load is not sent the close-first way)");
    QmReset(&g);
    // the next script starts: the stale words are cleared and its own question counts again
    QmMsgStart(&g);
    QmIsEnded(&g);
    CHECK(QmUp(&g) && QmRefused(&g), "model: the next script's question counts again");
}

int main(void)
{
    TestMsgUp();  // v3.66 WP366
    TestMsgModel();  // v3.66 FIX1B R5
    TestOpenAndHold(1000);
    TestOpenAndHold(0xFFFFFF00u);  // GetTickCount wraps during the test
    TestPulsesAndFlap(5000);
    TestPulsesAndFlap(0xFFFFF000u);
    TestSoundPath();
    TestQaModel(0);
    printf("qs_avail_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
