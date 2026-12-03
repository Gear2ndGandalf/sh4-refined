// v3.61 CT361: controller hot-plug, the pure rules (padwatch.inc; test\padwatch_sim_test.c).
// Plan: staging/v361_feedback/w6_controls/PLAN.md (the user, 2026-11-28: "After starting gameplay around 5:12PM CST I
// connected my Xbox controller and noticed the game will not accept it unless I restart it. Fix controls functions so that
// one controller at a time can seamlessly connect.").
//
// The game opens one pad, once: InputDI::Create 0x406980 takes the first device of EnumDevices(DI8DEVCLASS_GAMECTRL,
// DIEDFL_ATTACHEDONLY) and never looks again. GOG's dinput8.dll (md5 47f41841) answers that call from the real DirectInput's
// list when it holds a game controller, and otherwise (goginput.ini hotplug = TRUE) with its own "Virtual Gamepad" (fixed
// GUID, VID/PID 0). A pad that arrives later reaches the game only through that stand-in, which did not pick up the user's
// Xbox pad at 17:12; the same pad worked after a restart (then the game opens the real device). Refined now reads the
// list again when a pad comes or goes and opens a new pad as Create does.
#ifndef PADWATCH_SIM_H
#define PADWATCH_SIM_H

#include <string.h>

#define PW_MAX_CAND 8      // devices of one list read (more are ignored)
#define PW_MAX_SWAP 8      // pad switches a session (each keeps the old device object: never released)
#define PW_POLL_MS 500     // the Raw Input pad list is compared this often
#define PW_TRIES 3         // DirectInput's list is read this many times after a change (the driver may be late)
static const unsigned long kPwTryMs[PW_TRIES] = { 300, 1200, 3500 };  // after the change was seen

// [Input] PadHotPlug: "0" / "Off" = off, "1" / "On" / empty = on (the default); anything else = on with *known = 0.
static int PwParse(const char *s, int *known)
{
    char w[8];
    int n = 0;
    if (known) *known = 1;
    if (!s) return 1;
    while (*s == ' ' || *s == '\t') ++s;
    while (*s && *s != ' ' && *s != '\t' && *s != '\r' && *s != '\n') {
        if (n >= (int)sizeof w - 1) { n = -1; break; }
        w[n++] = (char)(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s);
        ++s;
    }
    if (n == 0) return 1;
    if (n > 0) {
        w[n] = 0;
        while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') ++s;
        if (!*s && (!strcmp(w, "0") || !strcmp(w, "off"))) return 0;
        if (!*s && (!strcmp(w, "1") || !strcmp(w, "on"))) return 1;
    }
    if (known) *known = 0;
    return 1;
}

// The Raw Input pad signature: the HID game pads' handles (usage page 1, usage 4 joystick / 5 game pad) mixed in order of
// the list; a pad plugged in, switched on, unplugged or switched off changes it.
static unsigned long PwSigStart(void) { return 2166136261ul; }
static unsigned long PwSigMix(unsigned long sig, unsigned long v)
{
    int i;
    for (i = 0; i < 4; ++i) sig = (sig ^ ((v >> (8 * i)) & 0xFF)) * 16777619ul;
    return sig;
}
static int PwIsPadUsage(unsigned page, unsigned usage) { return page == 1 && (usage == 4 || usage == 5); }

// One device of DirectInput's game-controller list, and the game's own pad.
enum { PWK_NONE, PWK_REAL, PWK_VIRTUAL };  // VIRTUAL: GOG's "Virtual Gamepad" stand-in
typedef struct { int kind; int same; } PwCand;  // same: the game's pad (the same instance GUID)
typedef struct { int kind; int reads; } PwCur;  // reads: 1 reads, 0 fails to read in front (after an Acquire), -1 unknown
enum { PWA_KEEP, PWA_SWITCH, PWA_REOPEN, PWA_WAIT };
enum { PWW_KEPT, PWW_FIRST, PWW_FROM_VIRTUAL, PWW_GONE_OTHER, PWW_DEAD, PWW_GONE_WAIT, PWW_NONE };
typedef struct { int act; int idx; int why; } PwAct;
// The rule: the pad in use keeps control while it is listed and reads; a pad is opened when the game has none, when it
// reads only GOG's stand-in, or when the one in use is gone; a listed pad that stopped reading (in front) is opened again;
// a pad that is gone with no other one is waited for (the game reads nothing from it; keyboard and mouse go on).
static PwAct PwDecide(const PwCand *c, int n, PwCur cur)
{
    PwAct a;
    int i, self = -1, real = -1, virt = -1;
    a.act = PWA_KEEP, a.idx = -1, a.why = PWW_KEPT;
    if (n > PW_MAX_CAND) n = PW_MAX_CAND;
    for (i = 0; i < n; ++i) {
        if (c[i].same) {
            if (self < 0) self = i;
        } else if (c[i].kind == PWK_REAL) {
            if (real < 0) real = i;
        } else if (c[i].kind == PWK_VIRTUAL) {
            if (virt < 0) virt = i;
        }
    }
    if (cur.kind == PWK_NONE) {
        if (real >= 0) a.act = PWA_SWITCH, a.idx = real, a.why = PWW_FIRST;
        else if (virt >= 0) a.act = PWA_SWITCH, a.idx = virt, a.why = PWW_FIRST;
        else a.act = PWA_WAIT, a.why = PWW_NONE;
        return a;
    }
    if (cur.kind == PWK_VIRTUAL) {
        if (real >= 0) a.act = PWA_SWITCH, a.idx = real, a.why = PWW_FROM_VIRTUAL;
        return a;
    }
    if (self >= 0) {
        if (cur.reads == 0) a.act = PWA_REOPEN, a.idx = self, a.why = PWW_DEAD;
        return a;
    }
    if (real >= 0) a.act = PWA_SWITCH, a.idx = real, a.why = PWW_GONE_OTHER;
    else a.act = PWA_WAIT, a.why = PWW_GONE_WAIT;
    return a;
}

// When to read DirectInput's list: kPwTryMs after a change of the Raw Input signature (or the first look); a new change
// starts the tries again; a pad opened ends them.
typedef struct { unsigned long t0; int next; } PwSched;  // next = the next try (PW_TRIES: none)
static void PwSchedInit(PwSched *s) { s->t0 = 0, s->next = PW_TRIES; }
static void PwSchedArm(PwSched *s, unsigned long now) { s->t0 = now, s->next = 0; }
static void PwSchedEnd(PwSched *s) { s->next = PW_TRIES; }
static int PwSchedDue(PwSched *s, unsigned long now)  // 1 = read the list now (that try is used up)
{
    if (s->next >= PW_TRIES) return 0;
    if ((long)(now - s->t0) < (long)kPwTryMs[s->next]) return 0;
    while (s->next < PW_TRIES && (long)(now - s->t0) >= (long)kPwTryMs[s->next]) ++s->next;  // a late frame: one read
    return 1;
}
// The Raw Input poll: due every PW_POLL_MS, or at once after a WM_DEVICECHANGE hint.
static int PwPollDue(unsigned long last, unsigned long now, int hint) { return hint || (long)(now - last) >= PW_POLL_MS; }

// v3.70 P5 (R2_PACING.md section 4: the Room 302 freezes of 383 ms were DirectInput's EnumDevices on the game thread while a
// Bluetooth LE pad dropped out; each read took 214 - 450 ms): the list is read on a worker thread. The handoff is one job
// slot that belongs to one side at a time; the result (the list copy, its count and time) is written only by the worker
// while the slot is RUNNING and read only by the game thread while it is DONE, so the two never touch it at once:
//   game:   IDLE -> ASKED (PwJobAsk: the request's generation first, then the state)
//   worker: ASKED -> RUNNING (PwJobStart), reads the list, RUNNING -> DONE (PwJobFinish: a full barrier publishes it)
//   game:   DONE -> IDLE (PwJobTake: the result copied first, then the slot freed); a result asked for before the latest
//           change (an older generation) is dropped: that change's own tries read the list again.
#include <intrin.h>
#pragma intrinsic(_InterlockedCompareExchange, _InterlockedExchange)
enum { PWJ_IDLE, PWJ_ASKED, PWJ_RUNNING, PWJ_DONE };
enum { PWJT_NONE, PWJT_OK, PWJT_STALE };  // PwJobTake: nothing finished / a result for this generation / an older one
typedef struct {
    volatile long state;
    unsigned long askGen, askT;  // written by the game thread before ASKED
    unsigned long gen;           // the result's generation (the worker copies askGen)
    int n;                       // the result: how many devices, the read's time and HRESULT
    double ms;
    long hr;
} PwJob;
static long PwJobState(PwJob *j) { return _InterlockedCompareExchange(&j->state, 0, 0x7FFFFFFF); }  // a read with a barrier
static int PwJobAsk(PwJob *j, unsigned long gen, unsigned long now)  // game thread: 1 = asked; 0 = the slot is busy
{
    if (PwJobState(j) != PWJ_IDLE) return 0;
    j->askGen = gen, j->askT = now;
    return _InterlockedCompareExchange(&j->state, PWJ_ASKED, PWJ_IDLE) == PWJ_IDLE;
}
static int PwJobStart(PwJob *j)  // worker: 1 = this request is ours to run
{
    if (_InterlockedCompareExchange(&j->state, PWJ_RUNNING, PWJ_ASKED) != PWJ_ASKED) return 0;
    j->gen = j->askGen;
    return 1;
}
static void PwJobFinish(PwJob *j, int n, double ms, long hr)  // worker: the list is in the result buffer
{
    j->n = n, j->ms = ms, j->hr = hr;
    _InterlockedExchange(&j->state, PWJ_DONE);
}
// game thread: a finished result (its header in *out; the caller copies its list BEFORE PwJobRelease)
static int PwJobPeek(PwJob *j, unsigned long curGen, PwJob *out)
{
    if (PwJobState(j) != PWJ_DONE) return PWJT_NONE;
    *out = *j;
    return out->gen == curGen ? PWJT_OK : PWJT_STALE;
}
static void PwJobRelease(PwJob *j) { _InterlockedExchange(&j->state, PWJ_IDLE); }  // game thread, after the copy
// game thread, only once the worker is known gone: an ask nobody will start is taken back (1 = it was; run it on the game thread)
static int PwJobReclaim(PwJob *j) { return _InterlockedCompareExchange(&j->state, PWJ_IDLE, PWJ_ASKED) == PWJ_ASKED; }
// how long the slot has been out (ms; 0 = idle or done): a worker stuck in a driver shows here, the game never waits for it
static unsigned long PwJobBusyMs(PwJob *j, unsigned long now)
{
    const long s = PwJobState(j);
    return s == PWJ_ASKED || s == PWJ_RUNNING ? now - j->askT : 0;
}

#endif
