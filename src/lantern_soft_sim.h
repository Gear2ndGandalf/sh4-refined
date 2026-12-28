// lantern_soft_sim.h - v3.95.1 SOFT: the soft edge of the lantern's shadows, pure rules (test\lantern_soft_sim_test.c). No Windows, no device.
//
// The pass (lantern_pass.inc) lights only what no shadow volume holds: an edge of one pixel. With Shadow Edge = Soft the light is multiplied by a
// ramp as well: little at the shadow's edge, whole a few pixels away from it. The stencil still decides: what lies in shadow stays wholly dark, so no light
// can bleed over an outline (onto the wall behind her, into a corner), a thin shadow (an arm, hair) keeps its core, and a ramp that fails leaves
// the hard picture, never a wrong one.
//   the light  drawn into a picture of its own over the game's depth and stencil, its alpha 1 but where a wall or floor lies in shadow. A figure is never
//              dark there, whatever its pixels' stencil says (with the flame before her, her back stands in her own shadow): so no dark line runs
//              round her on a lit wall; and on a dark one there is no light to be ramped
//   the blur   of that alpha to half the size (the mean of 4 x 4), three times 4 taps: off, off / 2, off / 4 texels away (eight even steps)
//   the sum    picture + light x sat(2 (T - 0.4)): T, the blurred alpha, is a half just at a straight edge, so the ramp begins there with a fifth of the
//              light. (From a half, 0 at the edge, narrow light between two shadows went out: a bed's bars, the slit between her legs. Looked at.)
#ifndef LANTERN_SOFT_SIM_H
#define LANTERN_SOFT_SIM_H
#include <math.h>
#include <string.h>
#include "post_sim.h"  // the ps.1.1 tokens, PsLint

#define LS_PX_DEF 3.0f       // the ramp's length at 720 lines: from the edge to nine tenths of the light (hidden [ScreenEffects] LanternSoftPx; 0: hard)
#define LS_PX_MAX 12.0f
#define LS_OFF_MAX 4.0f      // farther taps would show their gaps
#define LS_FROM 0.4f         // T where the light begins
#define LS_BLURS 3
static float LsTapAt(float off, int k) { return off / (float)(1 << k); }  // blur k = 0 ..
#define LS_N 128

// the light (t0: colour) with sat(2 (T - LS_FROM)) as its alpha (t1), added SRCALPHA / ONE. c0 (1, 1, 1, LS_FROM): the ramp's colour goes to 0, c1 (1, 1, 1, 0). Proven forms only: no
// .a replicate, _sat and _x2 in two steps
static const PsTok kLsAddPs[] = { PS_VER, PS_TEX(0), PS_TEX(1),
    I_SUB, D_R(1) | D_SAT, S_T(1), S_C(0),
    I_ADD, D_R(1) | D_SAT, S_R(1), S_R(1),
    I_MUL, D_R(0), S_T(0), S_C(1),
    I_ADD, D_R(0), S_R(0), S_R(1),
    PS_END };
static float LsRamp(float t) { const float x = 2.0f * (t - LS_FROM); return x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x; }

static float LsTap(const float *t, int n, float s)  // linear, s in texels from the first one's middle
{
    const int i = (int)floorf(s);
    const float f = s - (float)i;
    return t[i < 0 ? 0 : i > n - 1 ? n - 1 : i] * (1.0f - f) + t[i + 1 < 0 ? 0 : i + 1 > n - 1 ? n - 1 : i + 1] * f;
}
// the ramp of one draw after another over a straight edge at pixel LS_N + phase (dark before it): share[i] at pixel LS_N + i
static void LsProfile(float off, float phase, float *share, int n)
{
    float m[2 * LS_N], a[LS_N], b[LS_N];
    int i, k;
    for (i = 0; i < 2 * LS_N; ++i) { const float c = (float)(i - LS_N) + 1.0f - phase; m[i] = c < 0.0f ? 0.0f : c > 1.0f ? 1.0f : c; }
    for (i = 0; i < LS_N; ++i) a[i] = 0.5f * (LsTap(m, 2 * LS_N, 2.0f * i - 0.5f) + LsTap(m, 2 * LS_N, 2.0f * i + 1.5f));
    for (k = 0; k < LS_BLURS; ++k) {
        const float o = LsTapAt(off, k);
        for (i = 0; i < LS_N; ++i) b[i] = 0.5f * (LsTap(a, LS_N, (float)i - o) + LsTap(a, LS_N, (float)i + o));
        memcpy(a, b, sizeof a);
    }
    for (i = 0; i < n; ++i) share[i] = LsRamp(LsTap(a, LS_N, ((float)(LS_N + i) - 0.5f) * 0.5f));
}
static float LsLength(float off)  // pixels from the edge to nine tenths of the light, the mean over the edge's place in the grid
{
    float s[48], sum = 0.0f;
    int p, i;
    for (p = 0; p < 4; ++p) {
        LsProfile(off, 0.25f * p + 0.125f, s, 48);
        for (i = 0; i < 47 && s[i] < 0.9f; ++i) {}
        sum += (float)i + 0.5f - (0.25f * p + 0.125f) - (i && s[i] > s[i - 1] ? (s[i] - 0.9f) / (s[i] - s[i - 1]) : 0.0f);
    }
    return sum / 4.0f;
}
static float LsOff(float px)  // the taps' distance for a ramp of px pixels (0 .. LS_OFF_MAX: the nearest it can do)
{
    float a = 0.0f, b = LS_OFF_MAX;
    int i;
    if (LsLength(a) >= px) return a;
    if (LsLength(b) <= px) return b;
    for (i = 0; i < 12; ++i) { const float c = 0.5f * (a + b); if (LsLength(c) < px) a = c; else b = c; }
    return 0.5f * (a + b);
}
static float LsPx(float asked) { return asked >= 0.0f ? asked < LS_PX_MAX ? asked : LS_PX_MAX : asked < 0.0f ? 0.0f : LS_PX_DEF; }  // (not a number: as made)
#endif
