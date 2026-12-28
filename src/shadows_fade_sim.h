// queued S1: a figure's shadow changes its light softly, the pure logic (no Windows, no game memory; test\shadows_fade_test.c).
// The game throws one shadow per figure, away from one light it picks anew in every picture (0x55D0D0), so the shadow jumps when the pick
// changes. Here: while a change runs the figure has two volumes, the old light's at 1 - w and the new one's at w; w goes 0 -> 1 in 0.4 s of
// real time (smoothstep over the time since the picture that first showed the new pick, so the picture at a given moment is the same at any rate).
// The rules:
//   the same light                : nothing (the game's own draw, untouched)
//   another light, or none / one  : a change starts at w = 0 (that picture still shows the old shadow whole)
//   back to the old one meanwhile : the change turns round from where it is
//   a third light meanwhile       : the running change ends first, then the next one starts (never more than two volumes, never a jump);
//                                   only the latest pick counts, one that came and went in between is never seen
//   a new room, play <-> cutscene, a camera cut, a figure that was not drawn in the last picture, moved at once or has another mesh, a room
//   light <-> a light of ours (the lantern: it fades by itself, lantern_sim.h LanInside) : at once, no change runs on
//   a pause: the clock stands, the change goes on after it
#ifndef SHADOWS_FADE_SIM_H
#define SHADOWS_FADE_SIM_H
#include <math.h>
#include <string.h>
#define SHF_MS_DEF   400      // hidden [Shadows] LightFade (ms; 0 = off)
#define SHF_MS_MAX   2000
#define SHF_DT_MAX   0.1f     // a hitch counts as this much (s)
#define SHF_FIGS     48       // figures remembered
#define SHF_BOTH     8        // figures whose light changes at the same time (one more: at once)
#define SHF_BONES    95       // as the game's own limit (its work buffer)
#define SHF_MOVE     300.0f   // a figure further than this from its place in the last picture was put there (game units)
#define SHF_LMOVE    150.0f   // a light further than this from its place in the last picture is another one (its slot was used again)
#define SHF_LTURN    0.94f    // ... or one with a direction turned by more than 20 degrees
#define SHF_CUTMOVE  400.0f   // a camera cut: the eye moved further than this in one picture ...
#define SHF_CUTTURN  0.766f   // ... or turned by more than 40 degrees

// v3.95.1 VANISH: the gaps of the game's lamp list: where no lamp's reach holds the figure and nothing shines from above, its nearest shadow lamp serves
#define SHF_REACH    1.5f     // the game's own: a lamp reaches 1.5 x its range
#ifndef SHF_GAP_DEG
#define SHF_GAP_DEG  40.0f    // so far away the light would lie flat or come from below: it stands at least this high over the figure (degrees) ...
#endif
#define SHF_GAP_SOFT 600.0f   // ... from this far beyond the reach on; at the reach's end it is the lamp itself, so nothing jumps there

typedef struct { const void *src; int own, gap; float len; union { unsigned char b[0x50]; float f[20]; int i[20]; } r; } ShfLight;  // src NULL: none; own: not in the room's list; r: the game's light record
#define SHF_LDIR 4            // r.f: direction +10, place +20; r.i: type +30
#define SHF_LPOS 8
#define SHF_LTYPE 12
typedef struct {
    const void *who, *mesh;   // who NULL: free
    unsigned tick;            // the picture it was last drawn in
    float at[3], t;           // t: the change's share 0 .. 1 (time)
    int run;
    ShfLight a, b;            // the old light (while a change runs), the one now
} ShfFig;
typedef struct { ShfFig f[SHF_FIGS]; } ShfTab;
enum { SHF_AS_IS, SHF_TWO };  // the game's own draw; two volumes: a at 1 - w, b at w
enum { SHF_EV_NONE, SHF_EV_START, SHF_EV_BACK, SHF_EV_NEXT, SHF_EV_END, SHF_EV_SNAP };

static float ShfEase(float t) { return t <= 0.0f ? 0.0f : t >= 1.0f ? 1.0f : t * t * (3.0f - 2.0f * t); }
static float ShfDist2(const float *a, const float *b)
{
    const float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];
    return x * x + y * y + z * z;
}
static int ShfSame(const ShfLight *a, const ShfLight *b)  // the same light one picture later
{
    if (a->src != b->src) return 0;
    if (!a->src) return 1;
    if (a->gap || b->gap) return 1;  // v3.95.1 VANISH: the same lamp, lifted a little more or less
    if (a->r.i[SHF_LTYPE] != b->r.i[SHF_LTYPE]) return 0;
    if (a->r.i[SHF_LTYPE] == 3) return ShfDist2(a->r.f + SHF_LPOS, b->r.f + SHF_LPOS) <= SHF_LMOVE * SHF_LMOVE;
    return a->r.f[SHF_LDIR] * b->r.f[SHF_LDIR] + a->r.f[SHF_LDIR + 1] * b->r.f[SHF_LDIR + 1] + a->r.f[SHF_LDIR + 2] * b->r.f[SHF_LDIR + 2] >= SHF_LTURN;
}
static int ShfOwnTurn(const ShfLight *a, const ShfLight *b) { return a->src && b->src && a->own != b->own; }  // a room light <-> the lantern
static int ShfIsCut(const float *v, const float *w)  // two views (the game's 4 x 4, point x matrix): v the last picture's
{
    float e[2][3], q[2][3], tr = 0.0f;
    int k, i;
    for (k = 0; k < 2; ++k) {
        const float *const m = k ? w : v;
        for (i = 0; i < 3; ++i) {
            q[k][i] = m[4 * i] * m[4 * i] + m[4 * i + 1] * m[4 * i + 1] + m[4 * i + 2] * m[4 * i + 2];  // (a scaled view counts the same)
            if (!(q[k][i] > 1e-12f)) return 1;
            e[k][i] = -(m[12] * m[4 * i] + m[13] * m[4 * i + 1] + m[14] * m[4 * i + 2]) / q[k][i];
        }
    }
    for (i = 0; i < 3; ++i) tr += (v[4 * i] * w[4 * i] + v[4 * i + 1] * w[4 * i + 1] + v[4 * i + 2] * w[4 * i + 2]) / sqrtf(q[0][i] * q[1][i]);
    return !(ShfDist2(e[0], e[1]) <= SHF_CUTMOVE * SHF_CUTMOVE) || !((tr - 1.0f) * 0.5f >= SHF_CUTTURN);
}
// v3.95.1 VANISH: where a lamp `beyond` its reach by so much stands for a figure at `at` (y points down). -> how far it was turned up, degrees
static float ShfGapLift(const float at[3], const float lamp[3], float beyond, float out[3])
{
    const float x = lamp[0] - at[0], up = at[1] - lamp[1], z = lamp[2] - at[2], h = sqrtf(x * x + z * z), d = sqrtf(h * h + up * up);
    const float e = atan2f(up, h), low = SHF_GAP_DEG * 0.01745329f;
    float to = e;
    memcpy(out, lamp, 12);
    if (e < low) to = e + (low - e) * ShfEase(beyond / SHF_GAP_SOFT);
    if (to <= e) return 0.0f;
    out[0] = at[0] + (h > 0.01f ? x / h : 1.0f) * d * cosf(to), out[1] = at[1] - d * sinf(to), out[2] = at[2] + (h > 0.01f ? z / h : 0.0f) * d * cosf(to);
    return (to - e) * 57.29578f;
}
static ShfFig *ShfFind(ShfTab *t, const void *who)  // its place, or a free one, or the one not drawn for the longest
{
    ShfFig *old = NULL;
    int i;
    for (i = 0; i < SHF_FIGS; ++i) if (t->f[i].who == who) return &t->f[i];
    for (i = 0; i < SHF_FIGS; ++i) {
        if (!t->f[i].who) { old = &t->f[i]; break; }
        if (!old || (int)(t->f[i].tick - old->tick) < 0) old = &t->f[i];
    }
    memset(old, 0, sizeof *old);
    return old;
}
// one figure in one picture. dt: seconds since the last picture (0 for the second draw in one picture, or while the world stands), dur: the
// change's length, cut: everything starts anew. -> SHF_AS_IS or SHF_TWO (f->a, f->b, *w); ev: what happened
static int ShfStep(ShfFig *f, const void *who, const void *mesh, const float at[3], unsigned tick, const ShfLight *now, float dt, float dur, int cut, float *w, int *ev)
{
    const int known = f->who == who && f->mesh == mesh && tick - f->tick <= 1u && ShfDist2(at, f->at) <= SHF_MOVE * SHF_MOVE;
    int same;
    *ev = SHF_EV_NONE, *w = 1.0f;
    f->who = who, f->mesh = mesh, f->tick = tick, memcpy(f->at, at, 12);
    if (!known || cut || !(dur > 0.0f) || ShfOwnTurn(&f->b, now) || (f->run && ShfOwnTurn(&f->a, now))) {
        if (known && (f->run || !ShfSame(&f->b, now))) *ev = SHF_EV_SNAP;
        f->run = 0, f->t = 0.0f, f->b = *now;
        return SHF_AS_IS;
    }
    same = ShfSame(&f->b, now);
    if (same) f->b = *now;
    if (!f->run) {
        if (same) return SHF_AS_IS;
        f->a = f->b, f->b = *now, f->run = 1, f->t = 0.0f, *w = 0.0f, *ev = SHF_EV_START;
        return SHF_TWO;
    }
    if (!same && ShfSame(&f->a, now)) f->a = f->b, f->b = *now, f->t = 1.0f - f->t, same = 1, *ev = SHF_EV_BACK;
    f->t += (dt > 0.0f ? dt : 0.0f) / dur;
    if (f->t >= 0.9999f) {  // (0.4 s in thirtieths add up to a hair less)
        if (same) {
            f->run = 0, f->t = 0.0f, *ev = SHF_EV_END;
            return SHF_AS_IS;
        }
        f->a = f->b, f->b = *now, f->t = f->t > 1.0f ? f->t - 1.0f : 0.0f, *ev = SHF_EV_NEXT;  // the one that waited; what is left of this picture's time counts
        if (f->t > 0.5f) f->t = 0.5f;
    }
    *w = ShfEase(f->t);
    return SHF_TWO;
}
// the mask's alpha for a share k of the shadow's darkness, so that the darkness on the screen (not the mask) is k of the whole:
// Soft puts the coverage T through core(T) = T (2 - T); the game's edge lays the mask down twice, 1 - (1 - a)^2. k = 1: tfA itself
static unsigned ShfAlpha(unsigned tfA, float k, int soft)
{
    const float a = (float)tfA / 255.0f;
    float x;
    if (k <= 0.0f || !tfA) return 0;
    if (k >= 1.0f) return tfA;
    if (soft) x = (float)tfA * (1.0f - sqrtf(1.0f - k));
    else x = 255.0f * (1.0f - sqrtf(1.0f - k * (1.0f - (1.0f - a) * (1.0f - a))));
    x += 0.5f;
    return x >= (float)tfA ? tfA : (unsigned)x;
}
#endif
