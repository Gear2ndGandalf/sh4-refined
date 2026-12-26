// menulive_sim.h: v3.87 M2: the floating menu's living picture, the pure part (no Windows, no game address; test\menulive_test.c).
// The menu is the game's own overlay (sub-mode 1, phase 2). Over the photo the world is not drawn. For the living picture the paused
// step list gets one more step that runs play's nine DRAW steps, and the parts that ask "is this play?" are shown other words while
// they draw:
//   window A  round the nine draw steps          phase 0
//   window B  the light grid's place .. Item Shine .. the filters   phase 0, world runs 1
//   the glow  round the one call that draws it   sub-mode 0 (inside window B)
// Outside the windows everybody reads the true words: phase 2 = a pause. Nothing that ticks runs in a window; three of the game's draw
// callbacks count time themselves (menulive.inc MfNineSteps holds their count).
#ifndef MENULIVE_SIM_H
#define MENULIVE_SIM_H

// OUT: photo or no menu. ARMED: the picture was asked for, this frame still shows the photo. IN: living. LEAVING: asked to go, this
// tick still draws the world (no black frame). LAST: the pointer is back, the game's own phase is still 2 for the next tick's first
// half. HOLD: a device reset took the pointer back, the next tick goes on.
enum { ML_OUT, ML_ARMED, ML_IN, ML_LEAVING, ML_LAST, ML_HOLD, ML_STATES };
enum { ML_PHOTO_NONE, ML_PHOTO_TAKE, ML_PHOTO_SHOW, ML_PHOTO_END };  // [0x12E3E2C]
enum { MLA_PTR_BACK = 1, MLA_PTR_SET = 2, MLA_PHOTO = 4, MLA_LOST = 8 };  // what the caller has to do (LOST: say why)
#define ML_PAUSE 2     // [0xFD5C20]: a pause / overlay
#define ML_SUB_UP 1    // [0x107BF54]: an overlay is up
#define ML_SUB_GO 8    // ... and is leaving (0x4F8E60 wrote it; the next tick's 0x4F9110 ends the phase)
#define ML_ARM_MAX 4   // ticks the photo may take to go

// ---------------------------------------------------------------- v3.88 M: the camera's rows: the view runs until it stands
// It ran for one second, but the camera eases outwards for longer (Side 0 -> 150 stood at 84 %). Now: at least ML_CAM_MIN after the last change, on
// until nothing moved for ML_CAM_STILL, at most ML_CAM_MAX. A length of time, not a step a frame: at 180 fps every step of an easing is small.
#define ML_CAM_MIN 1000u
#define ML_CAM_STILL 250u
#define ML_CAM_MAX 20000u  // (only a hand-set ZoomOut or Smoothing of 0.01 takes that long)
#define ML_CAM_EPS 0.1f    // the eye, in the game's units (188 are about a metre)
#define ML_CAM_TURN 1e-4f  // the view's three axes
typedef struct { int run; unsigned t0, moved; float m[16]; } MlCam;
static void MlCamStart(MlCam *c, unsigned now) { c->run = 1, c->t0 = c->moved = now, c->m[15] = -1.0f; }  // (-1: no view seen yet)
static int MlCamGo(MlCam *c, unsigned now)  // 1 = the rig runs in this frame too
{
    if (c->run && now - c->t0 >= ML_CAM_MIN && (now - c->moved >= ML_CAM_STILL || now - c->t0 >= ML_CAM_MAX)) c->run = 0;
    return c->run;
}
static void MlCamSeen(MlCam *c, const float *m, unsigned now)  // the view this frame shows: rows right, down, forward, the eye
{
    int k, go = c->m[15] < 0.0f;
    for (k = 0; k < 15 && !go; ++k) {
        const float d = m[k] - c->m[k];
        go = (k & 3) != 3 && !(d <= (k < 12 ? ML_CAM_TURN : ML_CAM_EPS) && d >= (k < 12 ? -ML_CAM_TURN : -ML_CAM_EPS));
    }
    if (!go) return;
    for (k = 0; k < 15; ++k) c->m[k] = m[k];
    c->m[15] = 1.0f, c->moved = now;
}

// ---------------------------------------------------------------- may it be used at all? (every opening asks)
enum { MLW_OK, MLW_KEY, MLW_FAULT, MLW_INIT, MLW_TICK, MLW_DOF, MLW_HUD, MLW_PTR, MLW_PLAY, MLW_PAUSED, MLW_CODE, MLW_LOAD, MLW_MODE, MLW_HAUNT, MLW_N };
static const char *const kMlWhy[MLW_N] = {
    "it can be used",
    "[Menu] LivePicture=0",
    "it had a fault earlier in this session",
    "SH4 Refined did not start completely",
    "the tick hook 004EF982 is not in place (Quick Save and the Extra Menu are off?)",
    "the frame hook 004EFBCA is not in place",
    "the HUD hook 004EFBFD is not in place",
    "the game's pause list pointer 0062BD08 is not stock (another mod?)",
    "the game's play list 0062BC78 is not stock (another mod?)",
    "the game's pause list 0062BCF0 is not stock (another mod?)",
    "the frozen picture's function 0055A160 is not stock (another mod?)",
    "a load runs",
    "the game is not in play",
    "Room 302's hauntings would go on while they are drawn (their three places 0054A6E6, 00549978, 005499A5 are not SH4 Refined's: "
        "[Window] HauntRate=0, FrameMode=1 or another mod)",
};
typedef struct {
    int key, faulted, initOk, tickOn, dofOn, hudOn, ptrOk, playOk, pausedOk, codeOk, loading, mode, hauntOk;
} MlGate;
static int MlWhyNot(const MlGate *g)
{
    if (!g->key) return MLW_KEY;
    if (g->faulted) return MLW_FAULT;
    if (!g->initOk) return MLW_INIT;
    if (!g->tickOn) return MLW_TICK;
    if (!g->dofOn) return MLW_DOF;
    if (!g->hudOn) return MLW_HUD;
    if (!g->ptrOk) return MLW_PTR;
    if (!g->playOk) return MLW_PLAY;
    if (!g->pausedOk) return MLW_PAUSED;
    if (!g->codeOk) return MLW_CODE;
    if (g->loading) return MLW_LOAD;
    if (g->mode != 6) return MLW_MODE;
    if (!g->hauntOk) return MLW_HAUNT;
    return MLW_OK;
}

// ---------------------------------------------------------------- the two step lists
// play's list 0x62BC78; draw 1 = one of the nine draw steps. Not run: 4EF870 (the room's tick), 4EF640 (events), 4EF880 (tasks),
// 4EF660 (hits), 4F81B0 (enemies): they move the world; 4EF940: the look-at icon (play only).
static const struct { unsigned va; int draw; } kMlPlay[16] = {
    { 0x4EF7C0u, 1 }, { 0x4EF870u, 0 }, { 0x4F0990u, 1 }, { 0x4EF640u, 0 }, { 0x4EF880u, 0 }, { 0x4EF660u, 0 }, { 0x4F81B0u, 0 },
    { 0x4EF670u, 1 }, { 0x4EF900u, 1 }, { 0x4EF6D0u, 1 }, { 0x4EF6F0u, 1 }, { 0x52AF60u, 1 }, { 0x4EF760u, 1 }, { 0x4F09E0u, 1 },
    { 0x4EF940u, 0 }, { 0u, 0 },
};
#define ML_NDRAW 9
#define ML_I_WORLD 7    // 4EF670: EntityGate's PhaseDrawBegin may stand here
#define ML_I_ACTORS 8   // 4EF900: fadein.inc's FiPhaseDraw may stand here
#define ML_S_WORLD 2    // 4EF670's place among the nine draw steps
#define ML_S_ACTORS 3   // 4EF900's
#define ML_I_ICON 14    // 4EF940: EntityGate's PhaseDrawEnd may stand here
static const unsigned kMlPaused[4] = { 0x4EF640u, 0x4EF8F0u, 0x4EF660u, 0u };
// list = the 16 entries in force; own7 / own8 / own14 = Refined's own wrappers. Fills the nine draw entries; 0 = a foreign entry
static int MlPlayOk(const volatile unsigned *list, unsigned own7, unsigned own8, unsigned own14, unsigned *step)
{
    int i, n = 0;
    for (i = 0; i < 16; ++i) {
        const unsigned v = list[i], own = i == ML_I_WORLD ? own7 : i == ML_I_ACTORS ? own8 : i == ML_I_ICON ? own14 : 0u;
        if (v != kMlPlay[i].va && !(own && v == own)) return 0;
        if (kMlPlay[i].draw) step[n++] = v;
    }
    return n == ML_NDRAW;
}
static int MlPausedOk(const volatile unsigned *list)
{
    int i;
    for (i = 0; i < 4; ++i)
        if (list[i] != kMlPaused[i]) return 0;
    return 1;
}

// ---------------------------------------------------------------- the words
typedef struct { volatile int *w; int old, put, open; } MlWord;
static void MlShow(MlWord *k, volatile int *w, int put)
{
    k->w = w, k->old = *w, k->put = put, k->open = 1;
    *w = put;
}
// back to what it was; a word somebody else wrote meanwhile stays theirs (1 = that happened)
static int MlBack(MlWord *k)
{
    int other = 0;
    if (!k->open) return 0;
    k->open = 0;
    if (*k->w == k->put) *k->w = k->old;
    else other = 1;
    return other;
}
typedef struct {
    int state, ran, arm;  // ran = window A ran in this frame without a fault
    int other;            // v3.87 THREADS: somebody else wrote a shown word while its window was open
    MlWord a, bPhase, bWorld, glow;
} MlLens;
static int MlDraws(int state) { return state == ML_IN || state == ML_LEAVING; }
// photo SHOW: this frame began with the photo; it stays the picture
static int MlWantA(int state, int phase, int photo) { return MlDraws(state) && phase == ML_PAUSE && photo != ML_PHOTO_SHOW; }
static int MlWantB(int state, int phase, int ran) { return MlDraws(state) && phase == ML_PAUSE && ran; }
static int MlWantGlow(int bOpen, int sub, int siteOk) { return bOpen && siteOk && (sub == ML_SUB_UP || sub == ML_SUB_GO); }
static int MlRepairWords(MlLens *l)  // the inner ones first; returns how many were still open
{
    const int n = l->glow.open + l->bPhase.open + l->bWorld.open + l->a.open;
    l->other |= MlBack(&l->glow) | MlBack(&l->bPhase) | MlBack(&l->bWorld) | MlBack(&l->a);
    return n;
}
static int MlAIn(MlLens *l, volatile int *phase, int photo)
{
    MlRepairWords(l);  // a missing Out (never expected here)
    l->ran = 0;
    if (!MlWantA(l->state, *phase, photo)) return 0;
    MlShow(&l->a, phase, 0);
    return 1;
}
static void MlAOut(MlLens *l, int ok)
{
    l->other |= MlBack(&l->a);
    l->ran = ok;
}
static int MlBIn(MlLens *l, volatile int *phase, volatile int *world)
{
    MlRepairWords(l);  // a missing Out, or a window opened twice: the true words first
    if (!MlWantB(l->state, *phase, l->ran)) return 0;
    MlShow(&l->bPhase, phase, 0);
    MlShow(&l->bWorld, world, 1);
    return 1;
}
static int MlGlowIn(MlLens *l, volatile int *sub, int siteOk)
{
    l->other |= MlBack(&l->glow);
    if (!MlWantGlow(l->bPhase.open, *sub, siteOk)) return 0;
    MlShow(&l->glow, sub, 0);
    return 1;
}
static void MlGlowOut(MlLens *l) { l->other |= MlBack(&l->glow); }
static int MlTruePhase(const MlLens *l, int now) { return l->bPhase.open ? l->bPhase.old : l->a.open ? l->a.old : now; }
static int MlIsLive(const MlLens *l, int now) { return MlDraws(l->state) && MlTruePhase(l, now) == ML_PAUSE; }
static int MlIsStanding(const MlLens *l, int now) { return l->state != ML_OUT && MlTruePhase(l, now) == ML_PAUSE; }

// ---------------------------------------------------------------- the states
// what has to happen when the living picture goes away and the menu may still be up: its photo again
static int MlGone(int phase, int sub) { return phase == ML_PAUSE && sub == ML_SUB_UP ? MLA_PHOTO : 0; }
// window B's end (every frame): the leaving frame is drawn, the pointer goes back
static int MlBOut(MlLens *l, volatile int *phase, int sub)
{
    int act = 0;
    MlRepairWords(l);
    l->ran = 0;
    if (l->state == ML_LEAVING) {
        l->state = ML_LAST;
        act = MLA_PTR_BACK | MlGone(*phase, sub);
    }
    return act;
}
// valid: still our overlay, the same room, no load, the pointer ours and the lists as they were
typedef struct { int valid, phase, sub, photo; } MlNow;
static int MlTick(MlLens *l, const MlNow *n)  // the start of every tick, after MlRepairWords
{
    l->ran = 0;
    switch (l->state) {
    case ML_ARMED:
    case ML_IN:
        if (!n->valid || n->phase != ML_PAUSE || n->sub != ML_SUB_UP) {
            const int going = n->phase == ML_PAUSE && n->sub == ML_SUB_GO;  // closed without our leave: the last half tick
            l->state = going ? ML_LAST : ML_OUT;
            return MLA_PTR_BACK | MlGone(n->phase, n->sub) | (going ? 0 : MLA_LOST);
        }
        if (l->state == ML_IN) return 0;
        if (n->photo == ML_PHOTO_NONE) {
            l->state = ML_IN;
            return 0;
        }
        if (++l->arm > ML_ARM_MAX) {
            l->state = ML_OUT;
            return MLA_PTR_BACK | MLA_PHOTO | MLA_LOST;
        }
        return 0;
    case ML_LEAVING:  // (no window B in that frame)
        l->state = n->phase == ML_PAUSE && n->sub == ML_SUB_GO ? ML_LAST : ML_OUT;
        return MLA_PTR_BACK | MlGone(n->phase, n->sub);
    case ML_LAST:
        if (n->phase != ML_PAUSE || n->sub != ML_SUB_GO) l->state = ML_OUT;
        return 0;
    case ML_HOLD:
        if (n->valid && n->phase == ML_PAUSE && n->sub == ML_SUB_UP && n->photo == ML_PHOTO_NONE) {
            l->state = ML_IN;
            return MLA_PTR_SET;
        }
        l->state = ML_OUT;
        return MlGone(n->phase, n->sub) | MLA_LOST;
    }
    return 0;
}
static int MlLeave(MlLens *l, int phase, int sub)  // asked to go (the callback or the tick)
{
    switch (l->state) {
    case ML_IN:
        if (MlTruePhase(l, phase) == ML_PAUSE) {
            l->state = ML_LEAVING;  // this tick's list still draws the world; MlBOut / MlTick give the pointer back
            return 0;
        }
        l->state = ML_OUT;
        return MLA_PTR_BACK;
    case ML_ARMED:  // the photo is on the screen
        l->state = ML_LAST;
        return MLA_PTR_BACK | MlGone(phase, sub);
    case ML_HOLD:
        l->state = ML_LAST;
        return MlGone(phase, sub);
    }
    return 0;  // OUT, LEAVING, LAST: nothing more to do
}
static int MlReset(MlLens *l)  // the device is about to be reset (no tick runs until it is back)
{
    MlRepairWords(l);
    l->ran = 0;
    switch (l->state) {
    case ML_ARMED:
    case ML_IN: l->state = ML_HOLD; return MLA_PTR_BACK;
    case ML_LEAVING: l->state = ML_LAST; return MLA_PTR_BACK;
    }
    return 0;
}
static int MlDrop(MlLens *l, int phase, int sub)  // a fault, the dll goes: at once
{
    const int had = l->state != ML_OUT;
    MlRepairWords(l);
    l->ran = 0, l->state = ML_OUT;
    return had ? MLA_PTR_BACK | MlGone(phase, sub) : 0;
}

// ---------------------------------------------------------------- the light glow's place
#include "stockhash_sim.h"
// 0x433F00 (the light grid) starts with "a menu is up: leave"; its last jump 0x433F2E may be fog.inc's
// (v3.64 HS364's rule: a long stretch is checked by length + MD5, so neither the source nor the dll carries the exe's bytes)
#define ML_GRID_TAIL 46  // the last jump's place in it; its target (+47 .. +50) is asked on its own
#define ML_GRID_LEN (ML_GRID_TAIL + 1)                      // 0x433F00 .. 0x433F2E: to the jump's first byte
#define ML_GRID_MD5 "3e70e09baba8b46454ddc9f71b875ea5"      // MD5 of those 47 stock bytes (GOG v7)
static const unsigned char kMlAsk[14] = { 0x8B, 0x0D, 0x54, 0xBF, 0x07, 0x01, 0x33, 0xC0, 0x85, 0xC9, 0x0F, 0x9F, 0xC0, 0xC3 };  // 0x4F8DB0
static const unsigned char kMlDrop[40] = {  // 0x55A160: 0 = the frozen picture goes at the frame's end
    0x8B, 0x44, 0x24, 0x04, 0x85, 0xC0, 0x74, 0x14, 0xA1, 0x2C, 0x3E, 0x2E, 0x01, 0x85, 0xC0, 0x75, 0x15, 0xC7, 0x05, 0x2C, 0x3E, 0x2E, 0x01,
    0x01, 0x00, 0x00, 0x00, 0xC3, 0xC7, 0x05, 0x2C, 0x3E, 0x2E, 0x01, 0x03, 0x00, 0x00, 0x00, 0xC3, 0x90 };
static const unsigned char kMlTarget[26] = {  // 0x403780: the back buffer is the render target again
    0x8B, 0x15, 0x9C, 0x7D, 0x6E, 0x00, 0xA1, 0x94, 0x7D, 0x6E, 0x00, 0x8B, 0x08, 0x52, 0x8B, 0x15, 0x98, 0x7D, 0x6E, 0x00, 0x52, 0x50, 0xFF,
    0x51, 0x7C, 0xC3 };
static int MlSame(const volatile unsigned char *p, const unsigned char *q, int n)
{
    int i;
    for (i = 0; i < n; ++i)
        if (p[i] != q[i]) return 0;
    return 1;
}
static unsigned MlRel32(const volatile unsigned char *p, unsigned va)  // the target of the E8 / E9 at va (its bytes at p)
{
    return va + 5u + ((unsigned)p[1] | (unsigned)p[2] << 8 | (unsigned)p[3] << 16 | (unsigned)p[4] << 24);
}
// call = the bytes at 0x4EFBDC, grid = at 0x433F00, ask = at 0x4F8DB0; own = our function at the call, fog = fog.inc's at the jump
static int MlGlowSite(const volatile unsigned char *call, const volatile unsigned char *grid, const volatile unsigned char *ask,
                      unsigned own, unsigned fog)
{
    unsigned to;
    if (call[0] != 0xE8 || MlRel32(call, 0x4EFBDCu) != own) return 0;
    if (!StockHashOk((const void *)grid, ML_GRID_LEN, ML_GRID_MD5) || grid[51] != 0x5E || grid[52] != 0xC3) return 0;
    to = MlRel32(grid + ML_GRID_TAIL, 0x433F2Eu);
    if (to != 0x433C70u && !(fog && to == fog)) return 0;
    return MlSame(ask, kMlAsk, 14);
}
#endif
