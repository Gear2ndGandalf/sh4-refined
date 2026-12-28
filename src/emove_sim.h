// v3.98.0 MOVE: the movement of the played Eileen in Room 302 (bit 32 of SH4R_Room302 / SH4PE_Room302Yield): the pure part. A port of Playable
// Eileen v1.45.0's PadAnalogMove, FpMoveBefore and FpMoveAfter (STEP2_SPEC.md sections 2 and 6), which ran it up to v3.97.0. The site and the game's
// memory: emove.inc. Test: test\emove_test.c (its own numbers move.csv among them).
//   the flags block of 0x52D710: [0] ahead, [3] to her right, [19] run; the first two already x 30 / frame rate
#ifndef EMOVE_SIM_H
#define EMOVE_SIM_H
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define R3_EMOVE 32u              // SH4R_Room302's offer / taken bit and SH4PE_Room302Yield's yield bit
#define EMV_TAU_UP 0.15f           // s, times Camera Feel: how a step grows
#define EMV_TAU_DOWN 0.08f         // ... and ends
#define EMV_PAD_MS 250u            // an older poll of the pad is no pad
#define EMV_DEAD 0.24f            // of the stick's full push; the rest, 0.76, is stretched to 0 .. 1

typedef struct { float f, s, r, uF, uS; } EmvEase;  // the eased step, the run share, the direction of the last input
typedef struct {
    int lying;                    // Playable Eileen's collapse: no step
    int body;                     // her body stands (without it: the pad only)
    float feel, walk;             // Camera Feel; the walk speed that is not already in the game's own factor
    int fps;
    int pad;                      // the row is On and the last poll is young
    long rawX, rawY;              // the left stick as the game read it, -1000 .. 1000, + = right / down
    int strafe;                   // [0x1091AE7]: X walks aside (else it turns)
} EmvIn;
typedef struct {
    int inOk;                     // inF / inS are this tick's input (for her walk's direction)
    float inF, inS;
    int restore, pad;             // the values below go back into the block after the move; the pad gave them
    float f, s, r;
} EmvOut;

static int EmvFinite(float v) { return v - v == 0.0f; }
static float EmvDt(int fps) { return fps >= 10 && fps <= 240 ? 1.0f / (float)fps : 1.0f / 30.0f; }
static float EmvFeel(float f) { return !(f > 0.0f) ? 0.0f : f < 2.0f ? f : 2.0f; }

static int EmvPad(const EmvIn *in, float *fl)  // the stick's angle and push; 0 = centred: the block stays (keys)
{
    float x = (float)in->rawX / 1000.0f, y = -(float)in->rawY / 1000.0f, m, sc, f, side, k;
    if (!in->pad) return 0;
    m = sqrtf(x * x + y * y);
    if (!(m > EMV_DEAD)) return 0;
    if (m > 1.0f) x /= m, y /= m, m = 1.0f;
    sc = (m - EMV_DEAD) / (0.76f * m);
    f = y * sc, side = x * sc;
    if (f < -0.8f) f = -0.8f;     // as the game: not so fast backward
    k = in->fps > 0 ? 30.0f / (float)in->fps : 1.0f;
    fl[0] = f * k;
    if (in->strafe) fl[3] = 0.8f * side * k;
    if (f <= 0.4f) fl[19] = 0.0f;
    return 1;
}
static void EmvGo(float *x, float t, float dt, float feel)
{
    const int up = fabsf(t) > fabsf(*x) && t * *x >= 0.0f;
    *x += (1.0f - expf(-dt / ((up ? EMV_TAU_UP : EMV_TAU_DOWN) * feel))) * (t - *x);
    if (t == 0.0f && fabsf(*x) < 0.01f) *x = 0.0f;
}
// before 0x52D710. 0 = nothing was touched (a number of the block is none). The caller has asked: Room 302, she is played, no event.
static int EmvBefore(EmvEase *e, const EmvIn *in, float *fl, EmvOut *o)
{
    float tf, ts, tr, mt, feel;
    memset(o, 0, sizeof *o);
    if (!EmvFinite(fl[0]) || !EmvFinite(fl[3]) || !EmvFinite(fl[19])) return 0;
    o->f = fl[0], o->s = fl[3], o->r = fl[19];
    if (in->lying) {
        fl[0] = fl[3] = fl[19] = 0.0f;
        o->restore = 1;
        return 1;
    }
    o->pad = EmvPad(in, fl);
    if (o->pad) o->f = fl[0], o->s = fl[3], o->r = fl[19];  // (the block's other readers see the stick, not the eased step)
    o->inOk = 1, o->inF = fl[0], o->inS = fl[3];
    if (!in->body) {
        o->restore = o->pad;
        return 1;
    }
    tf = fl[0] * in->walk, ts = fl[3] * in->walk, tr = fl[19];
    mt = sqrtf(tf * tf + ts * ts);
    if (mt > 1e-6f) e->uF = tf / mt, e->uS = ts / mt;  // the direction follows the input at once, only the length eases
    feel = EmvFeel(in->feel);
    if (feel <= 0.0f) {
        e->f = tf, e->s = ts, e->r = tr;
    } else {
        const float dt = EmvDt(in->fps);
        float m = sqrtf(e->f * e->f + e->s * e->s);
        EmvGo(&m, mt, dt, feel);
        if (mt > 0.0f && m < 0.05f * mt) m = 0.05f * mt;  // the first tick of a press already moves
        e->f = e->uF * m, e->s = e->uS * m;
        EmvGo(&e->r, tr, dt, feel);
    }
    fl[0] = e->f, fl[3] = e->s, fl[19] = e->r;
    o->restore = 1;
    return 1;
}
static void EmvAfter(const EmvOut *o, float *fl)
{
    if (o->restore) fl[0] = o->f, fl[3] = o->s, fl[19] = o->r;
}
// Walk Speed is one step (STEP2_SPEC section 1 and rule 5). Who multiplies, in the four cases:
//   bit 2 given to us  -> 1 here: the game's own factor carries it (R3WalkK, gameplay.inc's operands), or, when those sites failed, nobody, as before
//   bit 2 kept by her  -> her [Room302] WalkSpeed here: her own hook, which multiplied, is not in with bit 32 given
//   bit 32 kept by her -> this file does not run: hers multiplies by 1 or by her WalkSpeed, as in v3.97.0
static float EmvWalk(int walkGiven, float hers) { return walkGiven ? 1.0f : hers; }
static float EmvWalkParse(const char *text)  // as Playable Eileen reads it: a decimal comma, 0.5 .. 1.5, else 0.65
{
    char b[48], *c;
    float v;
    size_t n = strlen(text);
    if (!n) return 0.65f;
    if (n >= sizeof b) n = sizeof b - 1;
    memcpy(b, text, n), b[n] = 0;
    c = strchr(b, ',');
    if (c && !strchr(b, '.') && !strchr(c + 1, ',')) *c = '.';
    v = (float)atof(b);
    if (!EmvFinite(v)) v = 0.65f;
    return v < 0.5f ? 0.5f : v > 1.5f ? 1.5f : v;
}
#endif
