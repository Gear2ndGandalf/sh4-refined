// v3.61 SD361: native test of src\sndmute_sim.h (test\build_sndmute_test.cmd): Background Mute follows the sound device. The
// watch thread's passes (a burst after a device change, the 2 s re-sweep behind other windows by time, the retries in front),
// the per-session rules in front again and in a retry pass, the exit's request, and a model of Windows' session mute (kept per
// application and output device, restored when the game's sound comes back to that device) that replays the user's two
// sequences of 2026-11-28 (the 1638 log, 17:02 and 17:05): v3.60's rules leave the game muted, v3.61's bring the sound back.
#include <stdio.h>
#include <string.h>
#include "../src/sound_sim.h"
#include "../src/sndmute_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void TestPasses(void)
{
    SdmState s;
    DWORD t = 1000000;
    memset(&s, 0, sizeof s);
    // in front, nothing to do: the thread sleeps until an event or a request
    CHECK(SdmWaitMs(&s, t, 0, 0) == INFINITE, "in front, nothing to do: no timeout");
    CHECK(SdmWaitMs(&s, t, 0, 2) == INFINITE, "unmutes to do but no burst: no timeout (a device change starts one)");
    // behind other windows: every 2 s, by time
    s.lastMute = t;
    CHECK(SdmWaitMs(&s, t + 500, 1, 0) == 1500, "behind: the next re-sweep in 1.5 s");
    CHECK(!SdmDueMute(&s, t + 1999, 1) && SdmDueMute(&s, t + 2000, 1), "behind: due at 2 s");
    CHECK(SdmDueMute(&s, t + 7000, 1), "behind: a stream of device events cannot hold it off (due by time)");
    CHECK(!SdmDueMute(&s, t + 7000, 0), "in front: never a mute pass");
    // a device change behind: quick passes for 4 s, then every 2 s again
    SdmArm(&s, t + 3000);
    s.lastMute = t + 3000;
    CHECK(SdmWaitMs(&s, t + 3100, 1, 0) == 150, "a burst: the next pass in 0.15 s");
    CHECK(!SdmDueMute(&s, t + 3249, 1) && SdmDueMute(&s, t + 3250, 1), "a burst: every 0.25 s");
    s.lastMute = t + 6900;
    CHECK(SdmInBurst(&s, t + 6999) && !SdmInBurst(&s, t + 7000), "the burst lasts 4 s");
    CHECK(!SdmDueMute(&s, t + 7100, 1) && SdmDueMute(&s, t + 8900, 1), "after the burst: 2 s again");
    // in front with unmutes still to do: the burst's retries
    memset(&s, 0, sizeof s);
    SdmArm(&s, t);
    s.lastRetry = t;
    CHECK(SdmWaitMs(&s, t + 100, 0, 1) == 150 && !SdmDueRetry(&s, t + 249, 0, 1) && SdmDueRetry(&s, t + 250, 0, 1), "retries every 0.25 s");
    CHECK(!SdmDueRetry(&s, t + 250, 0, 0), "nothing to do: no retry");
    CHECK(!SdmDueRetry(&s, t + 250, 1, 1), "behind: no retry (it stays muted until the game is in front)");
    CHECK(!SdmDueRetry(&s, t + 4000, 0, 1) && SdmWaitMs(&s, t + 4000, 0, 1) == INFINITE, "the burst over: wait for the next device change");
    SdmArm(&s, t + 3000);
    CHECK(SdmInBurst(&s, t + 6999), "a new event extends the burst");
    // the tick counter wraps (49.7 days): the burst still ends
    memset(&s, 0, sizeof s);
    SdmArm(&s, 0xFFFFFF00u);  // ends at 0x00000EA0
    CHECK(SdmInBurst(&s, 0xFFFFFFF0u) && SdmInBurst(&s, 0x00000100u) && !SdmInBurst(&s, 0x00000EA0u), "across the wrap");
}

static void TestRules(void)
{
    // in front again: Refined's own (named) always; others with FrontUnmuteAll; never the user's mixer mute; never an unmuted one
    CHECK(SdmFrontAct(1, 1, 0, 0) && SdmFrontAct(1, 1, 1, 0), "named and muted: unmuted");
    CHECK(SdmFrontAct(1, 0, 1, 0) && !SdmFrontAct(1, 0, 0, 0), "muted, not named: with FrontUnmuteAll only");
    CHECK(!SdmFrontAct(1, 1, 1, 1) && !SdmFrontAct(1, 0, 1, 1), "muted again by the user in the Volume Mixer: left");
    CHECK(!SdmFrontAct(0, 1, 1, 0), "not muted: nothing");
    // a retry pass: Refined's own only, and in front only
    CHECK(SdmRetryAct(1, 1, 0) && !SdmRetryAct(1, 0, 0) && !SdmRetryAct(1, 1, 1) && !SdmRetryAct(0, 1, 0), "retry: named, muted, in front");
    // the exit
    CHECK(SdmExitAsk(1, 1, 0) && SdmExitAsk(1, 0, 2) && !SdmExitAsk(1, 0, 0) && !SdmExitAsk(0, 1, 3), "the exit asks when needed");
    CHECK(SDM_REQ_MUTE == 1 && SDM_REQ_UNMUTE == 0 && SDM_REQ_NONE == -1, "the requests keep v3.58's values (SndBgTick sends want)");
}

// ---------------------------------------------------------------- a model of Windows' session mute and the watch thread
enum { EP_N = 3 };
typedef struct {
    int active[EP_N];   // the output device is connected
    int mute[EP_N];     // Windows' mute of the game's session on that device (kept while the device is away)
    int cur;            // the device the game's DirectSound plays on
    int behind;         // another window is in front (Background Mute)
    int held[EP_N], heldOk[EP_N];  // Refined holds the session's interface; it still reaches the session
    int named[EP_N];    // g_sdKeep: an unmute still to do (Refined's confirmed mute)
    int v361;           // the v3.61 rules (0 = v3.60)
    int all;            // [Sound] FrontUnmuteAll
    int failed;         // unmutes that failed (hr 88890004)
} Win;
// a live session of the game on e: its DirectSound plays there (a session it left expires; the sweep skips expired ones)
static int Has(const Win *w, int e) { return w->active[e] && w->cur == e; }
static void MutePass(Win *w)  // SdMuteReq: every session of the game on every active device
{
    int e;
    for (e = 0; e < EP_N; ++e)
        if (Has(w, e) && SndSessMuteAct(w->mute[e], w->held[e])) w->mute[e] = 1, w->held[e] = 1, w->heldOk[e] = 1;
}
static void Pass(Win *w, int front)  // v3.61 SD361: SdPass (SD_SW_FRONT / SD_SW_RETRY)
{
    int e;
    for (e = 0; e < EP_N; ++e) {
        int act;
        if (!Has(w, e)) continue;
        act = front ? SdmFrontAct(w->mute[e], w->named[e], w->all, 0) : SdmRetryAct(w->mute[e], w->named[e], w->behind);
        if (w->named[e] && !w->mute[e]) w->named[e] = 0;
        if (act) w->mute[e] = 0, w->named[e] = 0;
    }
}
static void GoBehind(Win *w) { w->behind = 1, MutePass(w); }
static void GoFront(Win *w)  // SdUnmuteReq
{
    int e;
    w->behind = 0;
    for (e = 0; e < EP_N; ++e) {
        if (!w->held[e]) continue;
        if (w->heldOk[e] && w->active[e]) w->mute[e] = 0;
        else ++w->failed, w->named[e] = 1;  // AUDCLNT_E_DEVICE_INVALIDATED: still named
        w->held[e] = 0;
    }
    if (w->v361) Pass(w, 1);
}
static void Unplug(Win *w, int e) { w->active[e] = 0, w->heldOk[e] = 0; }  // its session's interfaces are dead from now on
static void Plug(Win *w, int e)
{
    w->active[e] = 1;
    if (w->v361 && !w->behind) Pass(w, 0);  // the burst's retries (the game's sound is not there yet)
}
static void Move(Win *w, int e)  // the follow: DirectSound on e; Windows restores the session's kept mute
{
    w->cur = e;
    if (w->behind) MutePass(w);              // SdfMuteAgain: muted at once (and the burst's passes)
    else if (w->v361) Pass(w, 0);            // the burst's retries
}
static int Audible(const Win *w) { return !w->behind && w->active[w->cur] && !w->mute[w->cur]; }
static void Start(Win *w, int v361)
{
    memset(w, 0, sizeof *w);
    w->active[0] = w->active[1] = w->active[2] = 1;
    w->cur = 0;  // 0 = the headset, 1 = the sound bar, 2 = the monitor
    w->v361 = v361, w->all = 1;
}

static void TestUser1705(int v361)  // 17:05:54 - 17:06:11 in the 1638 log
{
    Win w;
    Start(&w, v361);
    GoBehind(&w);          // 17:05:54 muted on the headset
    Unplug(&w, 0);         // 17:05:56 the headset off
    Move(&w, 1);           // 17:05:58 the sound bar (behind: muted there too)
    CHECK(w.mute[1] && !Audible(&w), "v%d 17:05:58: behind, the sound bar muted at once", v361 ? 361 : 360);
    GoFront(&w);           // 17:06:00 front: the headset's unmute fails (88890004)
    CHECK(w.failed == 1 && Audible(&w), "v%d 17:06:00: in front on the sound bar", v361 ? 361 : 360);
    GoBehind(&w);          // 17:06:02
    Plug(&w, 0);           // 17:06:08 the headset back
    GoFront(&w);           // 17:06:10
    Move(&w, 0);           // 17:06:11 the sound on the headset again: Windows restores its mute
    if (v361)
        CHECK(Audible(&w) && !w.named[0], "v361 17:06:11: the headset's session unmuted by the retry (the sound is back)");
    else
        CHECK(!Audible(&w) && w.mute[0], "v360 17:06:11: the game stays muted on the headset (the user's report)");
}
static void TestUser1702(int v361)  // 17:02:30 - 17:02:53 in the 1638 log
{
    Win w;
    Start(&w, v361);
    GoBehind(&w);          // 17:02:30
    Unplug(&w, 0);         // 17:02:31
    GoFront(&w);           // 17:02:33 the unmute fails
    Move(&w, 1);           // 17:02:34 the sound bar (in front)
    CHECK(Audible(&w), "v%d 17:02:34: the sound bar plays", v361 ? 361 : 360);
    GoBehind(&w);          // 17:02:38
    GoFront(&w);           // 17:02:41
    GoBehind(&w);          // 17:02:42
    Plug(&w, 0);           // 17:02:49
    Move(&w, 0);           // 17:02:52 behind: the headset's session comes back muted ("2 already muted, left alone")
    CHECK(!Audible(&w), "v%d 17:02:52: behind, still muted on the headset", v361 ? 361 : 360);
    GoFront(&w);           // 17:02:53
    if (v361)
        CHECK(Audible(&w) && !w.mute[0], "v361 17:02:53: in front, the headset's session unmuted (named)");
    else
        CHECK(!Audible(&w), "v360 17:02:53: silent: only the sound bar's session was unmuted");
}
static void TestMore(void)
{
    Win w;
    // a muted session the user's mixer left (not Refined's): FrontUnmuteAll=1 unmutes it at the return, 0 leaves it (v3.60)
    Start(&w, 1);
    w.mute[0] = 1;  // muted in the Volume Mixer before the game went behind
    GoBehind(&w);
    GoFront(&w);
    CHECK(Audible(&w), "FrontUnmuteAll=1: every muted session of the game unmuted in front again");
    Start(&w, 1);
    w.all = 0;
    w.mute[0] = 1;
    GoBehind(&w);
    GoFront(&w);
    CHECK(!Audible(&w), "FrontUnmuteAll=0: the user's own mute left (v3.60's rule)");
    // the device back while in front, the game's sound not moved there (a chosen Audio Device elsewhere): nothing changes, the
    // entry waits; when the sound goes there later the retry unmutes it
    Start(&w, 1);
    GoBehind(&w);
    Unplug(&w, 0);
    Move(&w, 1);
    GoFront(&w);
    Plug(&w, 0);
    CHECK(w.named[0] && Audible(&w), "back but not played on: still named");
    Move(&w, 0);
    CHECK(Audible(&w) && !w.named[0], "played on later: unmuted then");
    // a change while behind keeps the game muted until it is in front
    Start(&w, 1);
    GoBehind(&w);
    Unplug(&w, 0);
    Move(&w, 1);
    Plug(&w, 0);
    Move(&w, 0);
    CHECK(!Audible(&w) && w.mute[0], "two device changes behind: still muted");
    GoFront(&w);
    CHECK(Audible(&w) && !w.mute[0] && !w.mute[1], "in front: every session unmuted");
}

int main(void)
{
    TestPasses();
    TestRules();
    TestUser1705(0);
    TestUser1705(1);
    TestUser1702(0);
    TestUser1702(1);
    TestMore();
    printf("sndmute_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
