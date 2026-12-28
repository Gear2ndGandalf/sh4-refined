// dark_body_sim.h - v3.91 BODY: people and monsters in the Darkness, pure rules (test\dark_body_test.c). No Windows, no device, no address.
//
// A figure has no baked light: the game lights it by an ambient colour, up to three directions (one of them turns with the camera), the
// four strongest point lights of the room, a highlight and, on a few parts, a plain white (parts that are lit by nothing: "self-lit").
//   ambient, directions, camera light  x f       f = DsBody at the figure's middle: black as the room, lit by a pool it stands in
//   highlight, self-lit parts          x shine   f, or how much of her own light (lantern, candle) falls on the figure, if that is more
//   the room's point lights            x 1 - pitch   (these ARE the lamps: they stay at Low .. Ultra)
//   the Torch, stun gun, shots         as they are: they are in the game's own list
//   a placed candle                    at Low .. Ultra it gives the figure its light back (f = 1); at Pitch Black there is none to give back:
//                                      a point light instead
//   the carried light                  a point light at every step; 55 % on the player and what is in the hand (she stands beside the flame)
//   v3.91.3 FILL: what floor and walls throw back of the player's own lights: a little ambient light in their colour (DrbFillOf, DrbAmbient)
#ifndef DARK_BODY_SIM_H
#define DARK_BODY_SIM_H
#include "dark_sim.h"

#define DRB_MID 80.0f        // from a figure's place (its feet; y points down) to its middle
#define DRB_SELF 0.62f       // the carried light on who carries it (v3.91.2: the lantern's strength fell with its longer reach (kLanGain); her own body stays as bright as in v3.91.1; was .55)
#define DRB_NEAR 0.35f       // a point light is full to this share of its reach: the game's a / d + b is then nearest to (1 - d^2 / r^2)^2
#define DRB_FILL 0.60f       // v3.91.3 FILL: this share of the own light on who carries it comes back from the room, on all sides alike
#define DRB_FILL_OTHER 0.5f  // ... and so much of that on another figure in the same light
#define DRB_CANDLES 3        // at most so many candles light one figure (the game takes four point lights: one is left for the lantern)
typedef struct { float p[3], rgb[3], n, r; } DrbLight;       // place, colour x strength, full to, gone at

static float DrbDist(const float *a, const float *b)
{
    const float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];
    return sqrtf(x * x + y * y + z * z);
}
static int DrbSane(const float *p) { return fabsf(p[0]) < 1.0e6f && fabsf(p[1]) < 1.0e6f && fabsf(p[2]) < 1.0e6f; }  // (not a number: 0)
// f: with pitch 0 DsBody to the bit; the share that the player's own lights give back goes with 1 - pitch
static float DrbFactor(const DsLook *l, const DsLamp *lamp, int n, const float *p)
{
    const float a = DsBody(l, lamp, n, p);
    DsLook w = *l;
    float h = 0.0f;
    int i;
    if (!(l->pitch > 0.0f)) return a;
    for (i = 0; i < n; ++i)
        if (!lamp[i].own) {
            const float q = DsPool(&lamp[i], p);
            h = q > h ? q : h;
        }
    w.own = DsFactor(&w, h, 0.0f);  // (without her own light)
    return a + (w.own - a) * DsSat(l->pitch);
}
static float DrbGameFade(const DrbLight *l, float d)  // the game's own fade of a point light (its shader: 1 / d x a + b, 0 .. 1)
{
    if (d <= l->n) return 1.0f;
    return d < l->r ? DsSat(l->n * (l->r / d - 1.0f) / (l->r - l->n)) : 0.0f;
}
// a point light whose strength at the figure's middle is pool x rgb, whatever the game's fade makes of it there. 0 = none
static int DrbAim(const float *at, float r, const float *rgb, float pool, const float *p, DrbLight *o)
{
    float k, g;
    int i;
    if (!(r > 1.0f && r < 1.0e5f) || !(pool > 0.0f) || !DrbSane(at)) return 0;
    memcpy(o->p, at, 12);
    o->n = r * DRB_NEAR, o->r = r;
    g = DrbGameFade(o, DrbDist(at, p));
    if (!(g > 0.0f)) return 0;
    k = pool / g;
    if (!(k < 1.25f)) k = 1.25f;
    for (i = 0; i < 3; ++i) {
        o->rgb[i] = rgb[i] * k;
        if (!(o->rgb[i] >= 0.0f && o->rgb[i] < 100.0f)) return 0;
    }
    return 1;
}
static float DrbCarryPool(const DsCarry *c, const float *p)  // (1 - d^2 / r^2)^2, the rule of the rooms
{
    float d, q;
    if (!c->on || !(c->r > 1.0f && c->r < 1.0e5f) || !DrbSane(c->p)) return 0.0f;
    d = DrbDist(c->p, p) / c->r, q = 1.0f - d * d;
    return q > 0.0f ? q * q : 0.0f;
}
typedef struct { float f, shine; int n; DrbLight l[1 + DRB_CANDLES]; float fill[3]; } DrbFigure;  // v3.91.3 FILL: + fill
// v3.91.3 FILL: the light that comes back from the room at p. The lantern at every step (lit: it lights this figure), candle and Torch as far as Pitch
// Black goes (before it they give the figure its own light back, f). The brightest of each colour counts, so two flames are not twice as bright
static void DrbFillOf(const DsLook *l, const DsLamp *lamp, int n, const DsCarry *c, int lit, const float *p, int self, float *fill)
{
    const float share = DRB_FILL * DRB_SELF * (self ? 1.0f : DRB_FILL_OTHER), pitch = DsSat(l->pitch), q = lit ? DrbCarryPool(c, p) : 0.0f;
    int i, k;
    for (k = 0; k < 3; ++k) fill[k] = q > 0.0f ? share * q * c->rgb[k] : 0.0f;
    for (i = 0; pitch > 0.0f && i < n; ++i) {
        const float s = lamp[i].own && lamp[i].s > 0.0f ? share * pitch * DsPool(&lamp[i], p) / lamp[i].s : 0.0f;
        for (k = 0; s > 0.0f && k < 3; ++k) if (s * lamp[i].rgb[k] > fill[k]) fill[k] = s * lamp[i].rgb[k];
    }
}
// v3.91.3 FILL: a figure's ambient light: the game's x f, and at least the fill: what is there already is not added to. The fill does not ask how much light
// the game gives in this room: it is the player's own light that comes back, and she has to be seen in every room
static void DrbAmbient(const float *game, float f, const float *fill, float *out)
{
    int k;
    for (k = 0; k < 3; ++k) {
        out[k] = game[k] * f;
        if (fill[k] > out[k]) out[k] = fill[k];
    }
}
// all for one figure. own candles: lamp[first .. first + count - 1]; self: the player's own model or what is in the hand
static void DrbFigureOf(const DsLook *l, const DsLamp *lamp, int n, int first, int count, const DsCarry *c, const float *feet, int self, DrbFigure *o)
{
    const float pitch = DsSat(l->pitch);
    float p[3], k, best[DRB_CANDLES], sum = 0.0f, lit = 0.0f;
    int idx[DRB_CANDLES], m = 0, i, j;
    p[0] = feet[0], p[1] = feet[1] - DRB_MID, p[2] = feet[2];
    o->n = 0;
    o->f = DrbFactor(l, lamp, n, p);
    k = DrbCarryPool(c, p) * (self ? c->her > 0.0f ? c->her : DRB_SELF : 1.0f);  // v3.95.1 FRONT: + her
    if (DrbAim(c->p, c->r, c->rgb, k, p, &o->l[0])) o->n = 1, lit = k * DsMax3(c->rgb[0], c->rgb[1], c->rgb[2]);
    DrbFillOf(l, lamp, n, c, o->n, p, self, o->fill);  // v3.91.3 FILL
    for (i = first; pitch > 0.0f && i < first + count && i < n; ++i) {
        const float q = DsPool(&lamp[i], p);
        if (!lamp[i].own || !(q > 0.0f)) continue;
        for (j = m; j > 0 && best[j - 1] < q; --j)
            if (j < DRB_CANDLES) best[j] = best[j - 1], idx[j] = idx[j - 1];
        if (j < DRB_CANDLES) best[j] = q, idx[j] = i;
        if (m < DRB_CANDLES) ++m;
    }
    for (i = 0; i < m; ++i) sum += best[i];
    for (i = 0; i < m; ++i)  // several candles together are not brighter than one at hand
        if (DrbAim(lamp[idx[i]].p, lamp[idx[i]].r, kDsCandleRgb, best[i] * pitch / (sum > 1.0f ? sum : 1.0f), p, &o->l[o->n])) ++o->n;
    if (m) lit += (sum > 1.0f ? 1.0f : sum) * pitch * kDsCandleRgb[0];
    lit = DsSat(lit);
    o->shine = o->f > lit ? o->f : lit;
}
// A self-lit part: on people, monsters and what they hold as dark as the highlights (shine); on an object (a haunted television, a clock) as
// the world's lamps, DsGlow. An object: a model of few bones (the game's 30 with such parts have 1 .. 11, the one person has 55)
#define DRB_OBJ_BONES 11
static float DrbSelfLit(const DsLook *l, int bones, int self, float shine) { return !self && bones > 0 && bones <= DRB_OBJ_BONES ? DsGlow(l, 0) : shine; }
static int DrbNothing(const DsLook *l, const DrbFigure *o) { return o->f == 1.0f && o->shine == 1.0f && !o->n && !(l->pitch > 0.0f); }  // the game's own picture
#endif
