// v3.94.0 WALK: Eileen's first-person body in Room 302, the pure parts of her walk: strides, run mix, step direction, the
// start clip, the wide side step, the held arms. Native test: test\ebody_walk_test.c (test\build_ebody_walk_test.cmd). A
// port of Playable Eileen v1.41's walk with her numbers (FPBODY_CONTRACT.md 2.3); compared with it call by call and float
// by float in staging (parity_WALK). All speeds are per 30 Hz tick unless a name says otherwise.
#ifndef EBODY_WALK_SIM_H
#define EBODY_WALK_SIM_H
#include <math.h>
#include "ebody_env.h"

// ---------------------------------------------------------------- strides and mix
// ground per walk-clip frame of the walk 1 + run 4 mix at w 0, .25, .5, .75, 1 [healthy, injured]: measured on her clips;
// they go stale when slot 1 or 4 of a bank changes
static const float kEwStride[2][5] = { { 11.00f, 12.98f, 14.84f, 16.69f, 18.50f }, { 7.94f, 9.54f, 10.53f, 11.98f, 13.6f } };
#define EW_CAD_MAX 0.9f     // walk clip frames per tick before the run is mixed in
#define EW_WALK_TABLE 1.15f // the speed of states 1 and 2 in the general table when it holds none
static float EwStride(int injured, float w)
{
    const float *t = kEwStride[injured ? 1 : 0];
    int i;
    float u;
    w = w < 0.0f ? 0.0f : (w > 1.0f ? 1.0f : w);
    i = (int)(w * 4.0f);
    if (i > 3) i = 3;
    u = w * 4.0f - (float)i;
    return t[i] + u * (t[i + 1] - t[i]);
}
// the smallest run weight that keeps the walk at or below EW_CAD_MAX clip frames per tick at this ground speed
static float EwMixFor(int injured, float speed)
{
    const float *t = kEwStride[injured ? 1 : 0];
    const float need = speed / EW_CAD_MAX;
    int i;
    if (need <= t[0]) return 0.0f;
    for (i = 0; i < 4; ++i)
        if (need <= t[i + 1]) return ((float)i + (need - t[i]) / (t[i + 1] - t[i])) / 4.0f;
    return 1.0f;
}
// clip frames per tick for planted feet: Walk Playback x speed / stride, 0.05 .. 3
static float EwCadence(float play, float speed, float stride)
{
    const float c = play * speed / stride;
    return c < 0.05f ? 0.05f : (c > 3.0f ? 3.0f : c);
}

// ---------------------------------------------------------------- the direction of a step
enum { EWD_FWD, EWD_BACK, EWD_LEFT, EWD_RIGHT };
#define EW_INPUT_MIN 0.05f  // the input counts as held above this share of a full stick
// Four sectors of 90 degrees relative to her facing; the one in force is 10 degrees wider on each side, so a stick near a
// diagonal does not flicker between two clips. d under 0.5: too little to tell, the direction stays.
static int EwDirOf(float fwd, float side, float d, int cur)
{
    const float m = 10.0f;
    float a, aa;
    if (d < 0.5f) return cur;
    a = atan2f(side, fwd) * 57.29578f, aa = fabsf(a);
    if (cur == EWD_FWD && aa < 45.0f + m) return EWD_FWD;
    if (cur == EWD_BACK && aa > 135.0f - m) return EWD_BACK;
    if (cur == EWD_LEFT && a < -(45.0f - m) && a > -(135.0f + m)) return EWD_LEFT;
    if (cur == EWD_RIGHT && a > 45.0f - m && a < 135.0f + m) return EWD_RIGHT;
    return aa <= 45.0f ? EWD_FWD : (aa >= 135.0f ? EWD_BACK : (a < 0.0f ? EWD_LEFT : EWD_RIGHT));
}

// ---------------------------------------------------------------- the start of the walk (healthy: slot 2, a one-shot)
// how far she has gone at each frame of the clip, in frames of the plain walk; the clip goes where her travel puts it
static const float kEwStart[25] = {
    0.000f, 0.018f, 0.071f, 0.165f, 0.325f, 0.541f, 0.793f, 1.068f, 1.359f, 1.643f, 1.936f, 2.258f, 2.625f, 3.121f,
    3.742f, 4.419f, 5.004f, 5.483f, 6.160f, 7.035f, 7.991f, 8.982f, 9.988f, 10.702f, 11.375f };
#define EW_START_MAX 3.0f   // clip frames per tick at most
static float EwStartFrame(float walked)  // walked = ground so far / stride of the plain walk; returns the clip frame 0 .. 24
{
    int i;
    for (i = 1; i < 25; ++i)
        if (kEwStart[i] >= walked) {
            const float lo = kEwStart[i - 1], hi = kEwStart[i];
            return (float)(i - 1) + (walked > lo && hi > lo ? (walked - lo) / (hi - lo) : 0.0f);
        }
    return 24.0f;
}
// clip frames this game tick: from cur to the frame of the travel in a clip of len frames; k30 = 30 / frame rate
static float EwStartStep(float walked, float len, float cur, float k30)
{
    const float adv = EwStartFrame(walked) * len / 24.0f - cur;
    return adv < 0.05f * k30 ? 0.05f * k30 : (adv > EW_START_MAX * k30 ? EW_START_MAX * k30 : adv);
}
// the walk clip run backwards: its time t (1/256 frames, a loop of `frames`) after a game tick of `step` clip frames
static int EwBackTime(int t, float step, int frames)
{
    const int period = frames << 8;
    t = (t - (int)(step * 256.0f)) % period;
    return t < 0 ? t + period : t;
}

// ---------------------------------------------------------------- steps to the side and back
// her own wide side step, slot 223: one loop of 49 frames, 0 .. 24 the left cycle, 25 .. 49 its mirror to the right
#define EW_SIDE_SLOT 223
#define EW_SIDE_N 24
#define EW_SIDE_STRIDE 6.25f  // healthy and injured
#define EW_SIDE_ENTRY 5.0f    // the frame she enters at from another state: the lead foot is already lifting
static float EwSideTurn(float ph)  // the other direction's half: the feet keep their places (frame f there is N - f here)
{
    const float n = (float)EW_SIDE_N;
    ph = n - ph;
    return ph >= n ? ph - n : (ph < 0.0f ? ph + n : ph);
}
static float EwSideNext(float ph, float step)
{
    ph += step;
    while (ph >= (float)EW_SIDE_N) ph -= (float)EW_SIDE_N;
    return ph;
}
static int EwSideTime(int dir, float ph) { return (int)(((float)(dir == EWD_LEFT ? 0 : EW_SIDE_N + 1) + ph) * 256.0f); }
// the steps without it [back, left, right]: healthy the states 3 / 6 / 13 (slots 3 / 6 / 26), injured state 0 with the leg
// layers of the variants 8 / 9 / 10 (slots 21 .. 23)
static const int kEwStepState[3] = { 3, 6, 13 }, kEwStepVar[3] = { 8, 9, 10 };
static const float kEwStepStride[2][3] = { { 8.25f, 4.14f, 4.14f }, { 7.29f, 4.81f, 4.81f } };

// ---------------------------------------------------------------- the held arms
// On side and back steps the clips' own hand targets pull her arms away: the arms are held out and down as in her strafe
// clips. Mean turns of the bones clavicle .. hand, each on its parent: [0] right 12 .. 16, [1] left 17 .. 21.
#define EW_ARM_IN 0.08f     // seconds
#define EW_ARM_OUT 0.15f
#define EW_ARM_SPINE 9
static const int kEwArmBone[2][5] = { { 12, 13, 14, 15, 16 }, { 17, 18, 19, 20, 21 } };
static const int kEwArmParent[2][5] = { { EW_ARM_SPINE, 12, 13, 14, 15 }, { EW_ARM_SPINE, 17, 18, 19, 20 } };
static const float kEwArm[2][5][9] = {
    { { 0.98576f, 0.02764f, 0.16589f, -0.01052f, 0.99461f, -0.10315f, -0.16785f, 0.09994f, 0.98073f },
      { 0.17873f, 0.98260f, 0.05045f, -0.68720f, 0.08797f, 0.72112f, 0.70413f, -0.16355f, 0.69097f },
      { 0.82819f, 0.01394f, 0.56027f, -0.01597f, 0.99987f, -0.00128f, -0.56021f, -0.00788f, 0.82831f },
      { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f },
      { 0.85049f, -0.04154f, -0.52435f, -0.15046f, 0.93601f, -0.31819f, 0.50401f, 0.34951f, 0.78982f } },
    { { 0.97407f, -0.10638f, -0.19966f, 0.07779f, 0.98623f, -0.14597f, 0.21244f, 0.12665f, 0.96893f },
      { 0.25370f, -0.96486f, -0.06841f, 0.64377f, 0.11564f, 0.75643f, -0.72194f, -0.23595f, 0.65049f },
      { 0.82819f, -0.02138f, -0.56004f, 0.02334f, 0.99972f, -0.00366f, 0.55997f, -0.01004f, 0.82845f },
      { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f },
      { 0.99606f, 0.08725f, -0.01569f, -0.08838f, 0.96373f, -0.25182f, -0.00686f, 0.25222f, 0.96765f } } };
static float EwArmEase(float w, int out, float dt)  // the share of the held arms, one game tick on
{
    return w + (1.0f - expf(-dt / (out ? EW_ARM_IN : EW_ARM_OUT))) * ((out ? 1.0f : 0.0f) - w);
}
static float EwDot3(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
// One arm on the draw matrices (16 floats a bone: rows x, y, z, place): toward the held pose on her own spine and her own
// bone lengths (bind = the model's rest matrices), by the share w. The clavicle keeps its place.
static void EwHoldArm(const float *bind, float *mats, int left, float w)
{
    const int *bone = kEwArmBone[left], *par = kEwArmParent[left];
    float ax[6][9], at[6][3];  // the held pose's axes and places: [0] the spine, [i + 1] bone i
    int i, r, c, k;
    for (k = 0; k < 3; ++k) {
        ax[0][k] = mats[EW_ARM_SPINE * 16 + k], ax[0][3 + k] = mats[EW_ARM_SPINE * 16 + 4 + k], ax[0][6 + k] = mats[EW_ARM_SPINE * 16 + 8 + k];
        at[1][k] = mats[bone[0] * 16 + 12 + k];
    }
    for (i = 0; i < 5; ++i) {
        const float *l = kEwArm[left][i], *p = ax[i];
        for (r = 0; r < 3; ++r)
            for (c = 0; c < 3; ++c) ax[i + 1][r * 3 + c] = l[r * 3] * p[c] + l[r * 3 + 1] * p[3 + c] + l[r * 3 + 2] * p[6 + c];
        if (i > 0) {
            const float *b = bind + bone[i] * 16 + 12, *q = bind + par[i] * 16 + 12;
            const float o[3] = { b[0] - q[0], b[1] - q[1], b[2] - q[2] };
            for (c = 0; c < 3; ++c) at[i + 1][c] = at[i][c] + o[0] * p[c] + o[1] * p[3 + c] + o[2] * p[6 + c];
        }
    }
    for (i = 0; i < 5; ++i) {
        float *m = mats + bone[i] * 16, x[3], y[3], z[3], l, xy, xz, yz;
        for (k = 0; k < 3; ++k) {
            x[k] = m[k] + w * (ax[i + 1][k] - m[k]);
            y[k] = m[4 + k] + w * (ax[i + 1][3 + k] - m[4 + k]);
            z[k] = m[8 + k] + w * (ax[i + 1][6 + k] - m[8 + k]);
        }
        // the mixed axes made square again, so they stay a turn (one that cannot be leaves the bone as it is)
        if (!((l = sqrtf(EwDot3(x, x))) > 1e-4f)) continue;
        for (k = 0; k < 3; ++k) x[k] /= l;
        xy = EwDot3(x, y);
        for (k = 0; k < 3; ++k) y[k] -= xy * x[k];
        if (!((l = sqrtf(EwDot3(y, y))) > 1e-4f)) continue;
        for (k = 0; k < 3; ++k) y[k] /= l;
        xz = EwDot3(x, z), yz = EwDot3(y, z);
        for (k = 0; k < 3; ++k) z[k] -= xz * x[k] + yz * y[k];
        if (!((l = sqrtf(EwDot3(z, z))) > 1e-4f)) continue;
        for (k = 0; k < 3; ++k) {
            m[k] = x[k], m[4 + k] = y[k], m[8 + k] = z[k] / l;
            if (i > 0) m[12 + k] += w * (at[i + 1][k] - m[12 + k]);
        }
    }
}
#endif
