// veil_sim.h - v3.81 V1: the pure part of the lens veil ("Unseen Victims"; staging\v381\NOTES_C.md 5, BUILD_PLAN V1).
// While the Otherworld Lens is On, every ghost (victims, the four story ghosts, pinned ones, their Enemy Copies, the arriving
// placeholder) is unseen outside the lens' range and fades / flickers in when the player is near. No row, no ini key.
// vis = the ghost's opaque share (0 unseen .. 1 as the game draws it). Game side: veil.inc / veil_draw.inc.
// test\veil_sim_test.c (test\build_veil_test.cmd): hysteresis, bounds, the ease times, the flicker rate, the composition.
#ifndef VEIL_SIM_H
#define VEIL_SIM_H

#define LV_IN        1100.0f   // xz units: the reveal starts nearer than this ...
#define LV_OUT       1300.0f   // ... and ends only farther than this (no chatter in between)
#define LV_FULL       450.0f   // the target is 1 nearer than this (smoothstep LV_OUT -> LV_FULL while revealed)
#define LV_IN_S         0.8f   // ease in (s, 0 -> 1)
#define LV_OUT_S        1.5f   // ease out (s, 1 -> 0)
#define LV_NEAR       250.0f   // nearer than this the ease in takes LV_NEAR_S (a charging ghost is solid before it touches)
#define LV_NEAR_S       0.2f
#define LV_FLICK_HZ     6.0f   // the flicker's slots a second (it can change at most this often)
#define LV_STEADY       0.8f   // at or above this the body is steady
#define LV_DIM          0.25f  // a flicker's dim slot: vis x this
#define LV_UNSEEN_S     2.0f   // an entry not drawn for this long starts again from unseen
#define LV_HALF         0.5f   // shadow, Jasper's flames, a FOREIGN pre-draw: on / off here
#define LV_T_MIN   (1.0f / 256.0f)  // 0x45C880 quantises (1 - t) to 1/128: a transparency below this is the plain draw

static float LvClamp01(float x) { return !(x > 0.0f) ? 0.0f : x > 1.0f ? 1.0f : x; }

// the target vis at xz distance d; *inside = the reveal state (hysteresis LV_IN / LV_OUT), updated here
static float LvTarget(float d, int *inside)
{
    float s;
    if (!(d == d)) d = 1.0e9f;                      // NaN: far
    if (*inside) { if (d > LV_OUT) *inside = 0; }
    else if (d < LV_IN) *inside = 1;
    if (!*inside) return 0.0f;
    if (d <= LV_FULL) return 1.0f;
    s = LvClamp01((LV_OUT - d) / (LV_OUT - LV_FULL));
    return s * s * (3.0f - 2.0f * s);
}
// one step of the ease toward target (dt seconds, d the distance now)
static float LvStep(float vis, float target, float dt, float d)
{
    float r;
    vis = LvClamp01(vis), target = LvClamp01(target);
    if (!(dt > 0.0f)) return vis;
    if (dt > 0.25f) dt = 0.25f;                      // a hitch moves it at most a quarter second
    if (target > vis) {
        r = dt / (d < LV_NEAR ? LV_NEAR_S : LV_IN_S);
        return vis + r >= target ? target : vis + r;
    }
    r = dt / LV_OUT_S;
    return vis - r <= target ? target : vis - r;
}
// a deterministic hash of (seed, slot) -> [0, 1)
static float LvHash(unsigned seed, unsigned slot)
{
    unsigned h = seed * 0x9E3779B1u ^ slot * 0x85EBCA77u;
    h ^= h >> 15, h *= 0x2C1B3C6Du, h ^= h >> 12, h *= 0x297A2D39u, h ^= h >> 15;
    return (float)(h >> 8) * (1.0f / 16777216.0f);
}
// the drawn vis: base with the flicker (per ghost seed = its spawn id, t = the veil clock in s). base <= 0 -> 0; base >=
// LV_STEADY -> base; between, each 1/LV_FLICK_HZ slot is dim (base x LV_DIM) with a chance falling from 0.5 to 0 as base rises.
static float LvFlicker(unsigned seed, double t, float base)
{
    unsigned slot;
    float p;
    base = LvClamp01(base);
    if (base <= 0.0f || base >= LV_STEADY) return base;
    if (!(t >= 0.0)) t = 0.0;
    slot = (unsigned)(t * LV_FLICK_HZ);
    p = 0.5f * (1.0f - base / LV_STEADY);
    return LvHash(seed, slot) < p ? base * LV_DIM : base;
}
// 0x45C880's transparency with the veil folded in: opaque share = (1 - t) x vis
static float LvCompose(float t, float vis)
{
    if (vis >= 1.0f) return LvClamp01(t);  // no veil: Fade In's value exactly (the v3.80 draw)
    return LvClamp01(1.0f - (1.0f - LvClamp01(t)) * LvClamp01(vis));
}
// what the model draw does for a veiled ghost: LV_D_SKIP (not drawn), LV_D_STOCK (the game's own draw), LV_D_SEE (0x45C880
// with *t). pd = fadein_sim.h FI_PD_* (0 plain, 1 own fade with own = work +0x80, 2 foreign: on / off at LV_HALF)
enum { LV_D_SKIP, LV_D_STOCK, LV_D_SEE };
static int LvDrawMode(float vis, int pd, float own, float *t)
{
    vis = LvClamp01(vis);
    *t = 0.0f;
    if (pd == 2) return vis >= LV_HALF ? LV_D_STOCK : LV_D_SKIP;
    if (vis <= 0.0f) return LV_D_SKIP;
    if (vis >= 1.0f) return LV_D_STOCK;
    *t = LvCompose(pd == 1 ? own : 0.0f, vis);
    if (*t >= 1.0f) return LV_D_SKIP;
    if (*t < LV_T_MIN) return LV_D_STOCK;
    return LV_D_SEE;
}
static int LvHalfShown(float vis) { return vis >= LV_HALF; }  // shadow, Jasper's flames
// a veiled kind: an enemy actor of type 0x0B..0x0F (victims, Cynthia, Jasper, Andrew, Richard; copies, pinned ones) or the
// arriving placeholder (task update 0x486030); never Walter 0x10, the wall portals or Room 302 hauntings (the caller's class)
static int LvVeiledType(int type) { return type >= 0x0B && type <= 0x0F; }
#endif
