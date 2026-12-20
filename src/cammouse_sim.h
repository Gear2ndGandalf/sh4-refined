// v3.84 MC: the Mouse Camera's pure code ([Camera] MouseCamera / MouseSensitivity; camera.inc runs it in the game,
// test/cammouse_sim_test.c checks it). The source is the game's own DirectInput mouse: gInputMouse (0x5FF268) .dx / .dy
// (0x5FF270 / 0x5FF274), int counts of ONE poll (InputDI::Poll 0x4074C0 zeroes the struct and stores DIMOUSESTATE2 lX / lY,
// relative), polled once per main-loop frame (InputPollPad 0x554390). Refined sums every poll (OmniSticks, right after the
// poll) and CamFrame takes the sum once per camera frame, so a count turns the same angle at any frame rate or pacing.
// The turn is counts x k (radians per count), added to the target AND the eased angle (1:1, no Smoothing lag), never scaled
// by the tick length. Off = nothing here runs: the camera is exactly CamLook's.
#ifndef CAMMOUSE_SIM_H
#define CAMMOUSE_SIM_H
#include "camera_sim.h"

#define CM_SENS_MIN 1
#define CM_SENS_MAX 20
#define CM_SENS_DEF 6
#define CM_DEG_PER_LEVEL 0.011f  // degrees per count per Sensitivity step (6 = 0.066 deg a count, ~53 deg an inch at 800 DPI)
#define CM_POLL_MAX 10000L       // one poll's |count| above this: not a mouse movement (dropped; 16000 DPI at 18 in/s at 30 fps)
#define CM_SUM_MAX 20000L        // the sum between two camera frames is held to this
#define CM_GAP_MS 150u           // the camera not shown for longer: the first counts after it are dropped (no jump)

static int CamMouseLevel(int level) { return level >= CM_SENS_MIN && level <= CM_SENS_MAX ? level : CM_SENS_DEF; }
static float CamMouseK(int level) { return (float)CamMouseLevel(level) * CM_DEG_PER_LEVEL * CAM_DEG; }  // radians per count

typedef struct {
    long dx, dy;        // counts since the last take
    unsigned polls;     // polls summed since the last take
    unsigned dropped;   // polls dropped (out of range or inconsistent), ever
} CamMouseSum;

// One poll's counts into the sum; 0 = dropped (absurd, or the struct's own flags disagree with the counts).
// flagsOk: the caller's check that (dx != 0) == (flags & 1) and (dy != 0) == (flags & 2).
static int CamMouseAdd(CamMouseSum *a, long dx, long dy, int flagsOk)
{
    if (!flagsOk || dx < -CM_POLL_MAX || dx > CM_POLL_MAX || dy < -CM_POLL_MAX || dy > CM_POLL_MAX) {
        ++a->dropped;
        return 0;
    }
    a->dx += dx;
    a->dy += dy;
    if (a->dx > CM_SUM_MAX) a->dx = CM_SUM_MAX;
    if (a->dx < -CM_SUM_MAX) a->dx = -CM_SUM_MAX;
    if (a->dy > CM_SUM_MAX) a->dy = CM_SUM_MAX;
    if (a->dy < -CM_SUM_MAX) a->dy = -CM_SUM_MAX;
    ++a->polls;
    return 1;
}
static void CamMouseTake(CamMouseSum *a, long *dx, long *dy)
{
    *dx = a->dx;
    *dy = a->dy;
    a->dx = a->dy = 0;
    a->polls = 0;
}

// 1 = this camera frame's counts turn the camera: the row On, the window in front, the state was running before this
// frame (not restarting behind the player) and the camera was shown at most CM_GAP_MS ago (else the counts are dropped).
static int CamMouseGate(int on, int inFront, int wasInit, unsigned msSinceShown)
{
    return on && inFront && wasInit && msSinceShown <= CM_GAP_MS;
}

// v3.84 FIX2 (MC-STALE-INPUT-001): 1 = the mouse counts are wanted NOW, judged on the current state at every poll and
// every camera frame: the row On, no fault, the window in front, the last frame shown was the player camera's own frame
// (CamFilter ran CamFrame: not another camera's matrix, not Room 302's first person, not Camera Off) and it was shown at
// most CM_GAP_MS ago (a pause, a menu or a cut-scene that stops it: not live). 0 = the caller empties the sum, so counts
// gathered while not live never turn the camera when it comes back.
static int CamMouseLive(int on, int fault, int inFront, int playerCam, unsigned msSinceShown)
{
    return on && !fault && inFront && playerCam && msSinceShown <= CM_GAP_MS;
}
static void CamMouseClear(CamMouseSum *a)
{
    a->dx = a->dy = 0;
    a->polls = 0;
}
// One poll by the current state: live = its counts join the sum (as CamMouseAdd); not live = the sum is emptied (returns 0)
static int CamMousePoll(CamMouseSum *a, int live, long dx, long dy, int flagsOk)
{
    if (!live) {
        CamMouseClear(a);
        return 0;
    }
    return CamMouseAdd(a, dx, dy, flagsOk);
}

// After CamLook: the counts turn the target and the eased angle alike. Sign: dx > 0 (right) as the stick's lx > 0, dy > 0
// (towards you) as the stick's ly > 0, so Invert Turn / Invert Tilt mean the same for both. Pitch held to +-CAM_PITCH_MAX.
// Returns 1 turned, 0 nothing to do, -1 the angles went non-finite (the state restarts behind the player, as CamLook).
static int CamMouse(CamState *s, const CamCfg *c, long dx, long dy, float k)
{
    float yd, pd;
    if (!dx && !dy) return 0;
    if (!(k > 0.0f) || !CamFinite(k)) return 0;
    yd = (float)dx * k;
    if (c->invX) yd = -yd;
    pd = (float)dy * k;
    if (!c->invY) pd = -pd;  // off: the game's way (as CamLook)
    if (c->follow) s->yawOfs += yd;
    else s->yaw += yd;
    s->cur += yd;
    s->pitch += pd;
    s->curP += pd;
    if (!(fabsf(s->pitch) <= CAM_PITCH_MAX)) s->pitch = s->pitch < 0.0f ? -CAM_PITCH_MAX : CAM_PITCH_MAX;
    if (!(fabsf(s->curP) <= CAM_PITCH_MAX)) s->curP = s->curP < 0.0f ? -CAM_PITCH_MAX : CAM_PITCH_MAX;
    if (!CamFinite(s->cur + s->curP + s->yaw + s->yawOfs)) {
        s->init = 0;
        return -1;
    }
    return 1;
}

// [Camera] MouseCamera: Off / On (also 0 / 1, No / Yes); empty or unknown = the default On (*known 0 for unknown text)
static int CamMouseOnOfText(const char *t, int *known)
{
    static const char *const kOff[3] = { "Off", "0", "No" }, *const kOn[3] = { "On", "1", "Yes" };
    int i;
    *known = 1;
    for (i = 0; i < 3; ++i) {
        if (!_stricmp(t, kOff[i])) return 0;
        if (!_stricmp(t, kOn[i])) return 1;
    }
    *known = t[0] == 0;
    return 1;
}
// [Camera] MouseSensitivity: 1..20; anything else = 6 (*known 0 for a non-empty bad text)
static int CamMouseSensOfText(const char *t, int *known)
{
    int v = 0, n = 0;
    *known = 1;
    while (t[n] >= '0' && t[n] <= '9' && n < 3) v = v * 10 + (t[n++] - '0');
    if (n > 0 && t[n] == 0 && v >= CM_SENS_MIN && v <= CM_SENS_MAX) return v;
    *known = t[0] == 0;
    return CM_SENS_DEF;
}

#endif
