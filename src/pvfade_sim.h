// v3.72 PVF (the user: "Effects page: fade the Stock and Live previews in and out of transparency"): the pure rule of the
// Effects page's picture fade (screenfx.inc FxBackdropC / FxBackdropLate; test\pvfade_sim_test.c). The picture shown (a
// PVB_* kind: the pause's, the stock one, PreviewImage) has an alpha a (0 .. 1) that moves by real time (dt seconds a
// frame, independent of the frame rate) toward 1 while the page wants that picture and toward 0 otherwise; a new picture
// (Stock <-> Live, the page left, Preview Off) waits until the old one has faded out (out, then in). dur <= 0: v3.71's pop.
#ifndef PVFADE_SIM_H
#define PVFADE_SIM_H

#define PVF_NONE (-1)      // no picture (Off, the scene, the hallway, the page not shown)
#define PVF_DT_MAX 0.1f    // a longer frame counts as this (a hitch does not jump the fade)
#define PVF_GAP 0.25f      // a gap this long between two calls: Options closed or the hook did not run (a fresh start)
#define PVF_OVER_A 0.98f   // the layers over the picture (its ghosts, shadows, DoF, bloom) draw from this alpha on

typedef struct {
    float a;      // the shown picture's alpha
    int shown;    // the picture shown (PVF_NONE: none)
    int mode;     // the Preview value it was picked with (the fade-out picks the old picture again by it)
    int lastMode; // v3.77 SW377: the Preview value of the last frame the page was shown (-1: a fresh page visit)
} PvFade;

static void PvFadeReset(PvFade *f)
{
    f->a = 0.0f;
    f->shown = PVF_NONE;
    f->mode = 0;
    f->lastMode = -1;
}
// one frame: want = the picture the page asks for now (PVF_NONE: none), picked with Preview value wantMode
static void PvFadeStep(PvFade *f, int want, int wantMode, float dt, float dur)
{
    float step;
    if (want < 0) want = PVF_NONE;
    if (dur <= 0.0f) {  // v3.71: the picture pops
        f->shown = want;
        f->mode = wantMode;
        f->a = want >= 0 ? 1.0f : 0.0f;
        return;
    }
    if (!(dt > 0.0f)) dt = 0.0f;
    if (dt > PVF_DT_MAX) dt = PVF_DT_MAX;
    step = dt / dur;
    if (f->shown >= 0 && want != f->shown) {  // another picture or none: the old one fades out first
        f->a -= step;
        if (f->a > 0.0f) return;
        f->a = 0.0f;
        f->shown = PVF_NONE;
        if (want < 0) return;
        step = 0.0f;  // the new one starts at 0 (in from the next frame)
    }
    if (want < 0) {
        f->a = 0.0f;
        f->shown = PVF_NONE;
        return;
    }
    if (f->shown < 0) {
        f->shown = want;
        f->a = 0.0f;
    }
    f->mode = wantMode;  // (the same picture by another value, e.g. Live without a pause = Stock's picture: no fade)
    f->a += step;
    if (f->a > 1.0f) f->a = 1.0f;
}
// v3.77 SW377 (the user: switching between the Preview values should be instant; leaving the page still fades): called each
// frame the page is shown, before PvFadeStep, with the picture the page asks for now (want) and its Preview value. A frame whose
// value differs from the last frame's shows the new picture (or none) at once; the same value with another picture (a pause
// starting or ending under Live), a fresh page visit (lastMode -1: the fade-in from 0) and the page left (not called) keep
// the v3.72 fades. Returns 1 when it switched.
static int PvFadeValueSwitch(PvFade *f, int want, int wantMode)
{
    const int sw = f->lastMode >= 0 && f->lastMode != wantMode;
    f->lastMode = wantMode;
    if (!sw) return 0;
    if (want < 0) want = PVF_NONE;
    f->shown = want;
    f->mode = wantMode;
    f->a = want >= 0 ? 1.0f : 0.0f;
    return 1;
}
// the picture is drawn opaque, as v3.71 (the hallway skipped, the layers over it)
static int PvFadeFull(const PvFade *f, int want) { return f->shown >= 0 && f->shown == want && f->a >= 1.0f; }
// the vertex diffuse of the blended picture: white, alpha a
static unsigned long PvFadeDiffuse(float a)
{
    int v;
    if (!(a > 0.0f)) a = 0.0f;
    if (a > 1.0f) a = 1.0f;
    v = (int)(a * 255.0f + 0.5f);
    return (unsigned long)v << 24 | 0xFFFFFFul;
}
// [ScreenEffects] PreviewFade (ms): 0 = off (v3.71's pop), negative = the default, at most 2 s
static float PvFadeDur(int ms)
{
    if (ms < 0) ms = 250;
    if (ms > 2000) ms = 2000;
    return (float)ms / 1000.0f;
}

#endif
