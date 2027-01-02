// v3.91 BODY: the pure rules of figures in the Darkness (src\dark_body_sim.h; test\build_dark_body_test.cmd)
#define _CRT_SECURE_NO_WARNINGS
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include "../src/dark_body_sim.h"
static int bad, n;
static int Chk(int ok, int line, const char *what, const char *f, ...) { va_list a; ++n; if (ok || ++bad >= 30) return ok; printf("FAIL line %d: %s: ", line, what), va_start(a, f), vprintf(f, a), va_end(a), printf("\n"); return 0; }
#define T(c, ...) Chk((c) != 0, __LINE__, #c, __VA_ARGS__)
static float R(float a, float z) { return a + (z - a) * (float)rand() / RAND_MAX; }
static DsLamp L(float x, float y, float z, float r, float s, int own) { DsLamp l = { 0 }; memcpy(l.rgb, kDsCandleRgb, 12), l.p[0] = x, l.p[1] = y, l.p[2] = z, l.r = r, l.s = s, l.own = own; return l; }
int main(void)
{
    static const DsCarry none = { 0 };
    DsLamp lamp[8];
    DrbFigure w, v;
    int i, k, s;
    float p[3], f;
    srand(7);
    // Low .. Ultra: DsBody to the bit; Pitch Black: 0 wherever, also in a candle's pool (that light is added, not given back)
    for (i = 0; i < 20000; ++i) {
        for (k = 0; k < 8; ++k) lamp[k] = L(R(-900, 900), R(-400, 0), R(-900, 900), R(100, 900), R(0, 1), k > 5);
        for (k = 0; k < 3; ++k) p[k] = R(-900, 900);
        for (s = DS_LOW; s <= DS_ULTRA; ++s) f = DrbFactor(&kDsLook[s], lamp, 8, p), T(f == DsBody(&kDsLook[s], lamp, 8, p) && f >= kDsLook[s].b && f <= 1, "step %d: %f", s, f);
        T(DrbFactor(&kDsLook[DS_PITCH], lamp, 8, p) == 0, "Pitch Black: %f", DrbFactor(&kDsLook[DS_PITCH], lamp, 8, p));
    }
    // Off, no lantern: nothing to do
    p[0] = p[1] = p[2] = 0;
    lamp[0] = L(100, -100, 0, 400, 1, 1), lamp[1] = L(-100, -100, 0, 400, 1, 1);
    DrbFigureOf(&kDsLook[DS_OFF], lamp, 2, 0, 2, &none, p, 0, &w), T(DrbNothing(&kDsLook[DS_OFF], &w), "Off");
    // walking 2000 units past lamps and candles, 3 units a step (faster than anyone runs in one picture): no jump, at any step or on the way between two
    lamp[0] = L(0, -300, 0, 585, 1, 0), lamp[1] = L(500, -300, 100, 400, .7f, 0), lamp[2] = L(200, -5, 50, 400, 1, 1), lamp[3] = L(420, -5, -60, 300, 1, 1);
    for (s = 0; s < 6; ++s) {
        DsCarry c = { 1, { 300, -90, 0 }, 450, { .8f, .6f, .5f } };
        DsLook l = kDsLook[DS_WAS * (1 + s % 5)];
        float was[4] = { 0 };
        if (s == 5) l = DsMix(&kDsLook[DS_ULTRA], &kDsLook[DS_PITCH], .5f);
        for (i = 0; i <= 700; ++i) {
            float now[4] = { 0 };
            p[0] = -1000 + 3.0f * i, p[2] = 20;
            DrbFigureOf(&l, lamp, 4, 2, 2, &c, p, 0, &w), now[0] = w.f, now[1] = w.shine, now[3] = w.fill[0];  // v3.91.3 FILL: + fill
            for (k = 0; k < w.n; ++k) { const float at[3] = { p[0], p[1] - DRB_MID, p[2] }; now[2] += w.l[k].rgb[0] * DrbGameFade(&w.l[k], DrbDist(w.l[k].p, at)); }
            for (k = 0; i && k < 4; ++k) T(fabsf(now[k] - was[k]) < .04f, "look %d, place %f, value %d: %f after %f", s, p[0], k, now[k], was[k]);
            memcpy(was, now, sizeof was);
        }
    }
    // the carried light: the rule of the rooms at the figure's middle; 55 % on who carries it; gone at its reach; nonsense gives none
    p[2] = 0;
    for (i = 0; i < 100; ++i) {
        DsCarry c = { 1, { 0, -DRB_MID, 0 }, 700, { .8f, .6f, .5f } };
        const float d = 8.0f * i, q = 1 - d * d / 490000, want = q > 0 ? q * q * .8f : 0, at[3] = { d, -DRB_MID, 0 };
        p[0] = d;
        DrbFigureOf(&kDsLook[DS_PITCH], lamp, 0, 0, 0, &c, p, 0, &w), DrbFigureOf(&kDsLook[DS_PITCH], lamp, 0, 0, 0, &c, p, 1, &v);
        f = w.n ? w.l[0].rgb[0] * DrbGameFade(&w.l[0], DrbDist(c.p, at)) : 0;
        T(fabsf(f - want) < 1e-3f && w.n == (want > 0) && fabsf(w.shine - want) < 1e-3f && w.f == 0, "at %f: %f, the rule %f", d, f, want);
        if (w.n) T(fabsf(v.l[0].rgb[0] / w.l[0].rgb[0] - DRB_SELF) < 1e-4f, "her own %f", v.l[0].rgb[0] / w.l[0].rgb[0]);
    }
    {
        DsCarry c = { 1, { 0, 0, 0 }, 700, { .8f, .6f, .5f } };
        const float nan_ = (float)sqrt(-1.0 * (rand() >= 0));
        p[0] = 0;
        c.r = 0, DrbFigureOf(&kDsLook[DS_PITCH], lamp, 0, 0, 0, &c, p, 0, &w), T(!w.n, "no reach");
        c.r = 700, c.p[1] = nan_, DrbFigureOf(&kDsLook[DS_PITCH], lamp, 0, 0, 0, &c, p, 0, &w), T(!w.n && w.shine == 0, "no place");
        c.p[1] = 0, c.rgb[1] = nan_, DrbFigureOf(&kDsLook[DS_PITCH], lamp, 0, 0, 0, &c, p, 0, &w), T(!w.n, "no colour");
    }
    // v3.91.3 FILL: what the room throws back: a share of the light on her, in its colour, at every step; half on others, fading with the distance; none without light
    {
        DsCarry c = { 1, { 0, -DRB_MID, 0 }, 1300, { .8f, .6f, .5f } };
        const float game[3] = { .3f, .28f, .35f }, dim[3] = { 0, .02f, .04f };
        float o[3], z[3], last = 9;
        p[0] = p[1] = p[2] = 0;
        for (s = DS_LOW; s <= DS_PITCH; ++s) {
            DrbFigureOf(&kDsLook[s], lamp, 0, 0, 0, &c, p, 1, &w), DrbFigureOf(&kDsLook[s], lamp, 0, 0, 0, &c, p, 0, &v);
            for (k = 0; k < 3; ++k) T(fabsf(w.fill[k] - DRB_FILL * DRB_SELF * c.rgb[k]) < 1e-5f && fabsf(v.fill[k] - DRB_FILL_OTHER * w.fill[k]) < 1e-5f, "step %d: %f, others %f", s, w.fill[k], v.fill[k]);
        }
        for (i = 0; i <= 20; ++i) {
            p[0] = 80.0f * i, DrbFigureOf(&kDsLook[DS_PITCH], lamp, 0, 0, 0, &c, p, 0, &v);
            T(v.fill[0] <= last && (v.fill[0] > 0) == (p[0] < 1300), "at %f: %f after %f", p[0], v.fill[0], last), last = v.fill[0];
        }
        p[0] = 0, c.on = 0, DrbFigureOf(&kDsLook[DS_PITCH], lamp, 0, 0, 0, &c, p, 1, &v), T(!v.fill[0] && !v.fill[1] && !v.fill[2], "no light, no fill"), c.on = 1;
        c.rgb[1] = (float)sqrt(-1.0 * (rand() >= 0)), DrbFigureOf(&kDsLook[DS_PITCH], lamp, 0, 0, 0, &c, p, 1, &v), T(v.fill[0] == 0 && v.fill[1] == 0, "a colour that is none"), c.rgb[1] = .6f;
        // a Torch or candle at hand: at Pitch Black only (before it f gives the light back); two of them, and the lantern with them, are no brighter than the brightest
        for (k = 0; k < 2; ++k) lamp[k] = L(20, -DRB_MID, 0, 400, 1, 1), memcpy(lamp[k].rgb, kDsCandleRgb, 12);
        DrbFigureOf(&kDsLook[DS_PITCH], lamp, 1, 0, 0, &none, p, 1, &v), T(fabsf(v.fill[0] - DRB_FILL * DRB_SELF * kDsCandleRgb[0]) < 1e-5f, "the Torch: %f", v.fill[0]);
        f = v.fill[0], DrbFigureOf(&kDsLook[DS_PITCH], lamp, 2, 0, 2, &none, p, 1, &v), T(v.fill[0] == f, "two flames: %f, one %f", v.fill[0], f);
        DrbFigureOf(&kDsLook[DS_PITCH], lamp, 2, 0, 2, &c, p, 1, &v), T(fabsf(v.fill[0] - w.fill[0]) < 1e-5f, "with the lantern: %f", v.fill[0]);
        DrbFigureOf(&kDsLook[DS_ULTRA], lamp, 2, 0, 2, &none, p, 1, &v), T(!v.fill[0] && v.f == 1, "Ultra: f does it");
        lamp[0].own = 0, DrbFigureOf(&kDsLook[DS_PITCH], lamp, 1, 0, 0, &none, p, 1, &v), T(!v.fill[0], "a lamp of the room: none");
        // the ambient: without fill the game's x f to the bit; a lower step never darker than a higher one; at Pitch Black the fill itself, however dark the room is
        memset(z, 0, sizeof z);
        for (s = DS_LOW; s <= DS_PITCH; ++s) { DrbAmbient(game, kDsLook[s].b, z, o); for (k = 0; k < 3; ++k) T(o[k] == game[k] * kDsLook[s].b, "no fill: %f", o[k]); }
        for (i = 0; i < 3; ++i) {
            const float *const g = i == 2 ? z : i ? dim : game;
            float up[3] = { 0 };
            for (s = DS_PITCH; s >= DS_LOW; --s) for (DrbAmbient(g, kDsLook[s].b, w.fill, o), k = 0; k < 3; ++k) T(o[k] >= up[k] && o[k] >= w.fill[k], "room %d, step %d, colour %d: %f after %f", i, s, k, o[k], up[k]), up[k] = o[k];
            DrbAmbient(g, 0, w.fill, o), T(!memcmp(o, w.fill, 12), "room %d: %f %f %f", i, o[0], o[1], o[2]);
        }
    }
    // self-lit parts: people as their highlights, objects as the world's lamps, whatever light is near
    for (s = DS_OFF; s <= DS_PITCH; ++s) {
        static const float kOld[7] = { 1, .88f, .68f, .48f, .30f, 0, 0 };  // v4.7.0 BARS: between two old steps the way from one to the next
        const float want = kOld[s / DS_WAS] + .25f * (s % DS_WAS) * (kOld[s / DS_WAS + 1] - kOld[s / DS_WAS]);
        T(fabsf(DrbSelfLit(&kDsLook[s], 2, 0, .77f) - want) < 1e-6f && DrbSelfLit(&kDsLook[s], 11, 0, 1) == DsGlow(&kDsLook[s], 0), "step %d: an object %f", s, DrbSelfLit(&kDsLook[s], 2, 0, .77f));
        T(DrbSelfLit(&kDsLook[s], 55, 0, .77f) == .77f && DrbSelfLit(&kDsLook[s], 12, 0, .77f) == .77f && DrbSelfLit(&kDsLook[s], 1, 1, .77f) == .77f && DrbSelfLit(&kDsLook[s], 0, 0, .77f) == .77f, "step %d: people and what they hold", s);
    }
    // candles: none before Pitch Black, three at most, together no brighter than one at hand
    for (k = 0; k < 6; ++k) lamp[k] = L(60.0f * k - 150, -5, 80, 400, 1, 1);
    DrbFigureOf(&kDsLook[DS_ULTRA], lamp, 6, 0, 6, &none, p, 0, &w), T(!w.n && w.f == 1, "Ultra: the candles give the light back (%f)", w.f);
    DrbFigureOf(&kDsLook[DS_PITCH], lamp, 6, 0, 6, &none, p, 0, &w), T(w.n == 3 && w.f == 0 && w.shine > .7f && w.shine <= .8001f, "Pitch Black: %d candles, highlights %f", w.n, w.shine);
    for (f = 0, k = 0; k < w.n; ++k) { const float at[3] = { 0, -DRB_MID, 0 }; f += w.l[k].rgb[0] * DrbGameFade(&w.l[k], DrbDist(w.l[k].p, at)); }
    T(f <= .8001f && f > .7f, "together %f", f);
    printf("%s: %d checks, %d failed\n", bad ? "FAIL" : "OK", n, bad);
    return bad != 0;
}
