// v3.61 SD361: Background Mute follows the sound device (staging/v361_feedback/w10_sound/PLAN.md; USER_FEEDBACK_v360.md
// QA 1). The pure rules of the device watch thread's session mute, no Windows audio calls: test\sndmute_test.c.
// The fault it answers (the 1638 log, 17:02:33 and 17:06:00): Refined muted the game's session on a headset, the headset went
// away while the game was behind other windows, and at the return to the front the unmute went to the old device's session
// (hr 88890004, AUDCLNT_E_DEVICE_INVALIDATED). Windows keeps a session's mute per application and output device, so when the
// headset came back the game's new session on it was muted again, and nothing unmuted it (the Volume Mixer had to).
// - At the return to the front: the sessions Refined holds are unmuted by their own interface (as v3.58), then every session of
//   the game's process on every active output device is looked at (SdmFrontAct): a muted one is unmuted when it is Refined's
//   (named: an unmute that failed earlier, or an SH4Refined.muted entry), or, with the hidden [Sound] FrontUnmuteAll=1
//   (default), any muted session of the game; never one the user muted again in the Volume Mixer while Refined held it.
// - An unmute that cannot be done (its device is gone) stays named (SH4Refined.muted, "muted") and is tried again: in a burst
//   of quick passes after every device change and every move of the game's sound (SdmArm / SdmDueRetry), at the return to the
//   front, and at the exit; whatever is still left is the next start's (v3.58's marker rule).
// - Behind other windows, a device change keeps the game muted: after the move the session on the new device is muted in a
//   burst of quick passes (the session appears when the first buffer plays there), then every 2 s as before (SdmDueMute: by
//   time, not by a wait's timeout, so a stream of device events can no longer hold the re-sweep off).
#ifndef SNDMUTE_SIM_H
#define SNDMUTE_SIM_H

#include <windows.h>

#define SDM_RESWEEP_MS 2000u   // behind other windows: the sessions are looked at again this often (a session opened meanwhile)
#define SDM_POLL_MS 250u       // a burst's passes (after a device change, a move, the return to the front, the start)
#define SDM_POLL_LEN 4000u     // a burst lasts this long (a Bluetooth headset's new session appears within a second or two)

typedef struct {
    DWORD lastMute;   // the last mute pass behind other windows
    DWORD lastRetry;  // the last retry pass in front
    DWORD until;      // the burst ends (valid while burst)
    int burst;        // a burst of quick passes is on
} SdmState;

// a burst from now (a device change, a move of the game's sound, the return to the front, the start); a running one is extended
static void SdmArm(SdmState *s, DWORD now)
{
    s->burst = 1;
    s->until = now + SDM_POLL_LEN;
}
static int SdmInBurst(SdmState *s, DWORD now)
{
    if (s->burst && (LONG)(now - s->until) >= 0) s->burst = 0;
    return s->burst;
}
// behind other windows: 1 = a mute pass is due (every 2 s; every 0.25 s in a burst)
static int SdmDueMute(SdmState *s, DWORD now, int wantMute)
{
    const DWORD every = SdmInBurst(s, now) ? SDM_POLL_MS : SDM_RESWEEP_MS;
    if (!wantMute) return 0;
    return now - s->lastMute >= every;
}
// in front: 1 = a retry pass is due (something is still to unmute, in a burst, every 0.25 s)
static int SdmDueRetry(SdmState *s, DWORD now, int wantMute, int toUnmute)
{
    if (wantMute || toUnmute <= 0 || !SdmInBurst(s, now)) return 0;
    return now - s->lastRetry >= SDM_POLL_MS;
}
// the watch thread's wait (ms): until the next due pass; INFINITE when nothing is due (a device event or a request wakes it)
static DWORD SdmWaitMs(SdmState *s, DWORD now, int wantMute, int toUnmute)
{
    DWORD every, since, last;
    const int burst = SdmInBurst(s, now);
    if (wantMute) {
        every = burst ? SDM_POLL_MS : SDM_RESWEEP_MS, last = s->lastMute;
    } else if (toUnmute > 0 && burst) {
        every = SDM_POLL_MS, last = s->lastRetry;
    } else {
        return INFINITE;
    }
    since = now - last;
    return since >= every ? 1 : every - since;
}

// one session of the game's process at the return to the front: 1 = unmute it. named = Refined's own mute (an unmute that
// failed earlier, an SH4Refined.muted entry, "muted"); all = [Sound] FrontUnmuteAll; userSet = the user muted it again in the
// Volume Mixer while Refined held it (left as they set it)
static int SdmFrontAct(int mutedNow, int named, int all, int userSet)
{
    return mutedNow && !userSet && (named || all);
}
// one session in a retry pass (in front, after a device change or a move): 1 = unmute it (Refined's own mute only)
static int SdmRetryAct(int mutedNow, int named, int behind)
{
    return !behind && mutedNow && named;
}
// the exit (WM_CLOSE): 1 = ask the watch thread first (behind: unmute what Refined holds; in front: the unmutes still to do)
static int SdmExitAsk(int watchAlive, int muteWanted, int toUnmute)
{
    return watchAlive && (muteWanted || toUnmute > 0);
}
// the requests to the watch thread (g_sndMuteReq)
enum { SDM_REQ_NONE = -1, SDM_REQ_UNMUTE = 0, SDM_REQ_MUTE = 1, SDM_REQ_RETRY = 2 };

#endif
