// v3.60 EF360 (staging/v360_feedback/w10_follow/PLAN.md; the user's v3.59 Issue 1: "the further away from me enemies are,
// the longer it takes for them to fade into the next room"): the door chase by distance, the pure rules. Included by
// enemies.inc after pursuit_sim.h; native test: test/chase_sim_test.c (test/build_chase_test.cmd).
//
// The chase distance of an enemy at the moment you leave its room (the last normal-play tick's list, nearest first) is
// its distance across the floor plus its height difference counted EC_HEIGHT_DEFAULT (2) times: D = dxz + w * |dy|.
// - Sense range (hidden [Gameplay] FollowSenseRange, default 2500; 0 = off, v3.59): a monster's EnemySense sighting
//   counts as "it saw you" only within the range (chase distance) and on its own floor (|dy| within the type's vertical
//   rule: 400, a Hummer 1100). A sighting from farther away or from another floor marks nothing and refreshes no memory.
// - At the door: a monster (or monster copy) beyond the range, or on another floor, does not follow. A ghost (victim,
//   story ghost or ghost copy) has its own range (FollowSenseRangeGhosts, default 3750 = 1.5 x; 0 = every ghost in the
//   room, as v3.38 - v3.59) and no floor rule (ghosts pass through floors; their height still counts in D).
//   A pursuer that is beyond its range loses track (Normal / Forgetful); under Relentless a pursuer never does.
// - Enemy Pursuit scales the ranges: Relentless x1.6 (4000), Normal x1 (2500), Forgetful x0.72 (1800).
// - Delay: a follower comes through the door FollowDelay (3) s + 1.5 s x its rank after you (v3.38) plus
//   FollowDelayPer1000 (1.5) s per 1000 units of its chase distance, at most FollowDelayCap (9) s more. A pursuer away
//   (another room, or still on its way) counts as at the edge of its range. A ghost's admission waits as long.
#ifndef CHASE_SIM_H
#define CHASE_SIM_H
#include <math.h>

#define EC_RANGE_DEFAULT 2500.0f          // FollowSenseRange (monsters, Normal)
#define EC_RANGE_GHOSTS_DEFAULT 3750.0f   // FollowSenseRangeGhosts (ghosts, Normal)
#define EC_RANGE_MIN 500.0f
#define EC_RANGE_MAX 20000.0f
#define EC_PER1000_DEFAULT 1.5f           // FollowDelayPer1000 (s)
#define EC_PER1000_MAX 10.0f
#define EC_CAP_DEFAULT 9.0f               // FollowDelayCap (s)
#define EC_CAP_MAX 30.0f
#define EC_HEIGHT_DEFAULT 2.0f            // FollowHeightWeight
#define EC_HEIGHT_MAX 10.0f
#define EC_FAR_D 1.0e7f                   // a distance that is not a number reads as far away

typedef struct { float range, rangeGhosts, per1000, cap, height; } EcCfg;
static void EcCfgDefault(EcCfg *c)
{
    c->range = EC_RANGE_DEFAULT, c->rangeGhosts = EC_RANGE_GHOSTS_DEFAULT;
    c->per1000 = EC_PER1000_DEFAULT, c->cap = EC_CAP_DEFAULT, c->height = EC_HEIGHT_DEFAULT;
}

// Enemy Pursuit's scale (pursuit_sim.h: 0 Relentless, 1 Normal, 2 Forgetful; anything else = Normal)
static float EcScale(int pmode) { return pmode == 0 ? 1.6f : pmode == 2 ? 0.72f : 1.0f; }
// the range in force (0 = no range: everyone that would follow in v3.59 follows)
static float EcRangeOf(const EcCfg *c, int pmode, int ghost)
{
    const float r = ghost ? c->rangeGhosts : c->range;
    return r > 0.0f ? r * EcScale(pmode) : 0.0f;
}
static float EcChaseDist(float dxz, float dy, float w)
{
    float d;
    if (!(dxz >= 0.0f) || !(dxz < EC_FAR_D) || !(dy == dy) || !(w >= 0.0f)) return EC_FAR_D;
    d = dxz + w * (dy < 0.0f ? -dy : dy);
    return d < EC_FAR_D ? d : EC_FAR_D;
}
// another floor: a walker / Hummer whose height differs by more than its type's vertical rule (never a ghost)
static int EcOtherFloor(float dy, float floorDy, int ghost)
{
    const float a = dy < 0.0f ? -dy : dy;
    if (ghost) return 0;
    if (!(a == a)) return 1;
    return a > (floorDy > 0.0f ? floorDy : 400.0f);
}
// a monster's sighting (its EnemySense record found you) counts: on its floor and within the range (range off: always)
static int EcSawCounts(const EcCfg *c, int pmode, float dxz, float dy, float floorDy)
{
    const float r = EcRangeOf(c, pmode, 0);
    if (r <= 0.0f) return 1;
    if (EcOtherFloor(dy, floorDy, 0)) return 0;
    return EcChaseDist(dxz, dy, c->height) <= r;
}
enum { EC_FOLLOWS, EC_FAR, EC_FLOOR, EC_N };
static const char *const kEcWhy[EC_N] = { "follows", "beyond the sense range", "on another floor" };
// at the door (the last tick's list): does it follow? pursuer = it pursues you already (a Relentless pursuer always follows)
static int EcVerdict(const EcCfg *c, int pmode, int ghost, int pursuer, float dxz, float dy, float floorDy)
{
    const float r = EcRangeOf(c, pmode, ghost);
    if (r <= 0.0f) return EC_FOLLOWS;
    if (EcOtherFloor(dy, floorDy, ghost)) return EC_FLOOR;  // v3.60 V360-001: before Relentless' pursuer rule (it lifts the range, never the floor)
    if (pursuer && pmode == 0) return EC_FOLLOWS;
    return EcChaseDist(dxz, dy, c->height) <= r ? EC_FOLLOWS : EC_FAR;
}
// the seconds a follower comes later for its chase distance (d < 0: none)
static float EcExtraDelay(const EcCfg *c, float d)
{
    float s;
    if (!(c->per1000 > 0.0f) || !(c->cap > 0.0f) || !(d >= 0.0f)) return 0.0f;
    s = d * c->per1000 / 1000.0f;
    return s < c->cap ? s : c->cap;
}
// the chase distance of a pursuer away (another room or on its way): the edge of its range (range off: the default's)
static float EcAwayDist(const EcCfg *c, int pmode, int ghost)
{
    const float r = EcRangeOf(c, pmode, ghost);
    return r > 0.0f ? r : (ghost ? EC_RANGE_GHOSTS_DEFAULT : EC_RANGE_DEFAULT) * EcScale(pmode);
}
// a ghost tagged at the door is let in once its delay ran (since = seconds since the door)
static int EcTagReady(float since, float due) { return !(due > 0.0f) || since >= due; }

// the ini (hidden keys): a range < 0 or not a number = the default, 0 = off, else 500..20000; the seconds 0..max; the weight 0..10
static float EcRangeIni(double v, float def)
{
    if (!(v == v) || v < 0.0) return def;
    if (v == 0.0) return 0.0f;
    return (float)(v < EC_RANGE_MIN ? EC_RANGE_MIN : v > EC_RANGE_MAX ? EC_RANGE_MAX : v);
}
static float EcClampIni(double v, float def, float hi)
{
    if (!(v == v) || v < 0.0) return def;
    return (float)(v > hi ? hi : v);
}
#endif
