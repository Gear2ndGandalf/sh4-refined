// v3.94.0 CAM: the eyes of Eileen's first-person body in Room 302, the pure parts (ebody_cam.inc calls the game): the eye
// over her neck, the way of her head, the wall in front of her, the camera feel, her footfalls, the cameras handed on and
// the head fold. A port of Playable Eileen v1.41.0 with its numbers (FPBODY_CONTRACT.md 2.8 and 2.9: C1 .. C9 below are its
// lines). Native test: test\ebody_cam_test.c (test\build_ebody_cam_test.cmd). y points down, z ahead, x to her right.
#ifndef EBODY_CAM_SIM_H
#define EBODY_CAM_SIM_H
#include "hbody_sim.h"

// ---------------------------------------------------------------- her numbers
#define ECS_HEAD_JOINT 307.3f   // her head joint above the floor at rest (bone 11, all bodies; Henry's 317.1)
#define ECS_NECK_REST 6.0f      // ... ahead of the root, standing (Henry's -7.0)
#define ECS_EYE_REST 322.0f     // her eyes above the floor
#define ECS_EYE_FWD 17.0f       // ... ahead of the head joint
#define ECS_BODY_BACK (ECS_NECK_REST + ECS_EYE_FWD)  // her root behind the point the eye was made from (C1: 23)
#define ECS_NECK_ARM 19.2f      // her eyes above the point her neck turns about (C2)
#define ECS_NECK_SHARE 0.65f    // the neck's share of the look up and down; her eyes do the rest
#define ECS_LOW_AHEAD 0.8f      // an eye set lower than her own goes ahead of her chest when she looks down
#define ECS_MEAN_TAU 0.6f       // the slow mean of her head's way (the lean of a walk), s (C3)
#define ECS_AT_TAU 0.05f        // the eye takes it, and the wall guard, eased by this, s
#define ECS_WALL_REACH 200.0f   // the line ahead of her that looks for a wall (C6)
#define ECS_LEAN_TURN 9.0f      // roll: degrees per rad of the tick's turn (2.9)
#define ECS_LEAN_STRAFE 0.08f   // ... per unit of the tick's side step
#define ECS_ROLL_TAU 0.12f
#define ECS_ROLL_MAX 2.0f       // degrees, the nod too
#define ECS_NOD_HZ 1.6f
#define ECS_NOD_ZETA 0.65f
#define ECS_NOD_K 0.45f
#define ECS_LAG_K 0.9f
#define ECS_ACC_MAX 6.0f
#define ECS_TOE_DOWN 10.5f      // a toe lower than this above the floor: a footfall (the game's rule has 9; her injured
#define ECS_TOE_UP 17.0f        // toes reach 8.9); it counts again once it was above this
#define ECS_STEP_PHASE 3.1415827f  // the step sound's phase just under pi: the game plays the sound on its next move
#define ECS_CAP_DOWN 0.3f       // the head folds this share of the way to bone 10 ... (C7)
#define ECS_CAP_BACK 8.0f       // ... and this far back: what is left of her neck closes as one smooth cap
#define ECS_NECK_BONE 10

typedef struct { float eyeH, ahead, follow, feel, nearc; } EcsSet;  // her rows' values in force
typedef struct {
    float mean[3], at[3];        // her head joint from its place standing (right, up, ahead): slow mean; what the eye takes
    float wall[4];               // the wall ahead as a plane, its normal toward her
    int wallOn;
    float guard;                 // she and the view stand this far back from the player's point: a wall
    float roll, nod, nodV, lag;  // the camera feel of this tick (degrees, units)
    float vPrev;                 // the last tick's travel ahead
    int toeDown[2];
    unsigned steps;              // footfalls (the log)
} EcsState;

// ---------------------------------------------------------------- the eye (C1, C2, C6)
// the level facing of a view's forward row; straight up or down: her body's (lastX, lastZ)
static void EcsFacing(const float *fwd, float lastX, float lastZ, float *hx, float *hz)
{
    const float c = sqrtf(fwd[0] * fwd[0] + fwd[2] * fwd[2]);
    *hx = c > 1e-4f ? fwd[0] / c : lastX;
    *hz = c > 1e-4f ? fwd[2] / c : lastZ;
}
// the eye from its rest place (Eye Height above the player's point): right, down, ahead
static void EcsEyeOffset(const EcsState *e, const EcsSet *s, const float *fwd, float *o)
{
    const float dn = fwd[1], pitch = atan2f(dn, sqrtf(fwd[0] * fwd[0] + fwd[2] * fwd[2]));  // + = down
    const float a = ECS_NECK_SHARE * pitch, sa = sinf(a), ca = cosf(a);
    const float low = s->eyeH < ECS_EYE_REST ? ECS_EYE_REST - s->eyeH : 0.0f;
    o[0] = e->at[0];
    o[1] = ECS_EYE_FWD * sa + ECS_NECK_ARM * (1.0f - ca) - e->at[1];
    o[2] = e->at[2] + ECS_EYE_FWD * (ca - 1.0f) + ECS_NECK_ARM * sa + (dn > 0.0f ? ECS_LOW_AHEAD * low * dn : 0.0f) + s->ahead;
    if (!HyFinite(o[0] + o[1] + o[2])) o[0] = o[1] = o[2] = 0.0f;
}
// how far she and the view stand back so that an eye `ahead` of the player's point keeps the picture's near corners in
// front of the wall (2.5 x the near plane away, at most 40)
static float EcsGuard(const EcsState *e, float nearc, float x, float z, float hx, float hz, float ahead)
{
    const float *w = e->wall;
    float c, d, m, room;
    if (!e->wallOn) return 0.0f;
    c = -(w[0] * hx + w[2] * hz), d = w[0] * x + w[2] * z + w[3];
    if (!(c > 0.05f)) return 0.0f;
    m = 2.5f * (nearc > 0.0f ? nearc : 50.0f) + 2.0f;
    room = (d - (m < 40.0f ? m : 40.0f)) / c;
    if (!(room > 0.0f)) room = 0.0f;
    return ahead > room ? ahead - room : 0.0f;
}
// The eye of this camera (Eye Height > 0). p = the player's point (x, P+0x44, z); built: her body stands. y is always
// given; returns 1 when x and z are too, base = the player's point less the wall guard (P': her body goes behind it).
static int EcsEye(EcsState *e, const EcsSet *s, int built, const float *fwd, const float *p, float lastX, float lastZ, float dt,
                  float *xyz, float *base)
{
    const float floorY = p[1] + HY_FLOOR;
    float o[3], hx, hz, x, z;
    xyz[1] = -s->eyeH;  // (a floor that cannot be read: absolute, as the game's own eye)
    if (!HyFinite(floorY) || floorY < -400.0f || floorY > 400.0f) return 0;
    xyz[1] = floorY - s->eyeH;
    if (!built) return 0;
    EcsFacing(fwd, lastX, lastZ, &hx, &hz);
    EcsEyeOffset(e, s, fwd, o);
    e->guard += (1.0f - expf(-dt / ECS_AT_TAU)) * (EcsGuard(e, s->nearc, p[0], p[2], hx, hz, o[2]) - e->guard);
    base[0] = p[0] - hx * e->guard;
    base[1] = p[2] - hz * e->guard;
    x = base[0] + hx * o[2] + hz * o[0];
    z = base[1] + hz * o[2] - hx * o[0];
    xyz[1] += o[1];
    if (!HyFinite(x) || !HyFinite(z)) return 0;
    xyz[0] = x, xyz[2] = z;
    return 1;
}

// ---------------------------------------------------------------- the wall ahead (C6)
static void EcsWallLine(const float *p, float eyeH, float hx, float hz, float *line)  // two points x, y, z, 1 at eye height
{
    const float y = p[1] + HY_FLOOR - eyeH;
    line[0] = p[0], line[1] = y, line[2] = p[2], line[3] = 1.0f;
    line[4] = p[0] + hx * ECS_WALL_REACH, line[5] = y, line[6] = p[2] + hz * ECS_WALL_REACH, line[7] = 1.0f;
}
// plane: of the polygon that stopped the line (n . point + w = 0), or NULL. A floor or a slope is no wall.
static void EcsWallSet(EcsState *e, const float *p, float y, const float *plane)
{
    float w3, n, k;
    e->wallOn = 0;
    if (!plane) return;
    w3 = plane[3] + plane[1] * y;  // the plane along the floor, at eye height
    n = sqrtf(plane[0] * plane[0] + plane[2] * plane[2]);
    if (!HyFinite(n + w3) || n < 0.5f) return;
    k = (plane[0] * p[0] + plane[2] * p[2] + w3 < 0.0f ? -1.0f : 1.0f) / n;
    e->wall[0] = plane[0] * k, e->wall[1] = 0.0f, e->wall[2] = plane[2] * k, e->wall[3] = w3 * k;
    e->wallOn = 1;
}

// ---------------------------------------------------------------- the way of her head (C3)
// h: from its place standing (right, up, ahead). The slow mean in full, the motion of the steps by Head Follow x Camera Feel.
static void EcsFollow(EcsState *e, const EcsSet *s, const float *h, float dt)
{
    static const float kLo[3] = { -14.0f, -30.0f, -14.0f }, kHi[3] = { 14.0f, 8.0f, 40.0f };
    float share = s->follow * s->feel;
    int k;
    share = share > 1.0f ? 1.0f : share;
    if (!HyFinite(h[0] + h[1] + h[2])) return;
    for (k = 0; k < 3; ++k) {
        const float v = h[k] < kLo[k] ? kLo[k] : (h[k] > kHi[k] ? kHi[k] : h[k]);
        e->mean[k] += (1.0f - expf(-dt / ECS_MEAN_TAU)) * (v - e->mean[k]);
        e->at[k] += (1.0f - expf(-dt / ECS_AT_TAU)) * (e->mean[k] + share * (v - e->mean[k]) - e->at[k]);
    }
}
// head: her head joint in the world, root: where her body stands, f: her body's facing
static void EcsHeadWay(const float *head, const float *root, float fx, float fz, float *h)
{
    const float x = head[0] - root[0], z = head[2] - root[2];
    h[0] = x * fz + z * -fx;
    h[1] = root[1] - head[1] - ECS_HEAD_JOINT;
    h[2] = x * fx + z * fz - ECS_NECK_REST;
}

// ---------------------------------------------------------------- the camera feel and the footfalls (2.9)
// a toe h above the floor: 1 = it came down on this tick while she walks
static int EcsToe(EcsState *e, int s, float h, int walks)
{
    if (!e->toeDown[s] && h < ECS_TOE_DOWN) {
        e->toeDown[s] = 1;
        return walks;
    }
    if (e->toeDown[s] && h > ECS_TOE_UP) e->toeDown[s] = 0;
    return 0;
}
static float EcsLim(float v, float m) { return v < -m ? -m : (v > m ? m : v); }
static void EcsFeelRest(EcsState *e) { e->roll = e->nod = e->nodV = e->lag = 0.0f; }
// roll from the view's turn and side steps, a nod spring from starts and stops (feel > 0). Turn and travel are those of the
// tick. v3.96.0 FEEL: times k60 (fps / 60, exactly 1 at 60; fps = [0x5d5248]) lean and nod are as strong at every rate, as
// in Playable Eileen v1.44.0; the nod takes a change per tick, so k60 twice, and its limit goes along.
static void EcsFeel(EcsState *e, float feel, float yawRate, float fx, float fz, float dx, float dz, float dt, int fps)  // v3.96.0 FEEL: fps
{
    const float k60 = (fps >= 10 && fps <= 240 ? (float)fps : 30.0f) / 60.0f;  // v3.96.0 FEEL: the rate of HyDt
    const float side = dx * fz + dz * -fx, fwd = dx * fx + dz * fz;
    const float rollT = (ECS_LEAN_TURN * yawRate + ECS_LEAN_STRAFE * side) * k60 * feel;  // v3.96.0 FEEL
    const float w0 = 6.2831853f * ECS_NOD_HZ;
    float acc;
    e->roll = EcsLim(e->roll + (1.0f - expf(-dt / ECS_ROLL_TAU)) * (rollT - e->roll), ECS_ROLL_MAX);
    acc = EcsLim((fwd - e->vPrev) * k60 * k60, ECS_ACC_MAX * k60);  // v3.96.0 FEEL
    e->vPrev = fwd;
    e->nodV += ((-w0 * w0 * e->nod - 2.0f * ECS_NOD_ZETA * w0 * e->nodV) - ECS_NOD_K * feel * acc * w0 * w0) * dt;
    e->nod = EcsLim(e->nod + e->nodV * dt, ECS_ROLL_MAX);
    e->lag = -ECS_LAG_K * e->nod;
    if (!HyFinite(e->roll + e->nod + e->nodV)) EcsFeelRest(e);
}
// the view m (rows right, down, forward, eye) with lag, nod and roll into c (c = m when the result is not all numbers)
static void EcsFeelView(const EcsState *e, const float *m, float *c)
{
    const float *R = m, *U = m + 4, *F = m + 8;
    const float nu = e->nod * 0.017453293f, rho = e->roll * 0.017453293f;
    const float cn = cosf(nu), sn = sinf(nu), cr = cosf(rho), sr = sinf(rho);
    float off[3], F1[3], U1[3], R2[3], U2[3];
    int k;
    for (k = 0; k < 3; ++k) {
        off[k] = F[k] * e->lag;
        F1[k] = F[k] * cn + U[k] * sn;  // nod: + = the view tips down
        U1[k] = U[k] * cn - F[k] * sn;
    }
    for (k = 0; k < 3; ++k) {
        R2[k] = R[k] * cr + U1[k] * sr;  // roll: + = her right side down
        U2[k] = U1[k] * cr - R[k] * sr;
    }
    memcpy(c, m, 64);
    if (!HyFinite(off[0] + off[1] + off[2] + R2[0] + R2[1] + R2[2] + U2[0] + U2[1] + U2[2] + F1[0] + F1[1] + F1[2])) return;
    for (k = 0; k < 3; ++k) c[k] = R2[k], c[4 + k] = U2[k], c[8 + k] = F1[k], c[12 + k] += off[k];
}

// ---------------------------------------------------------------- the cameras handed on (C8)
// The drawn camera is one push old: the last four are kept, each with the player's point its eye was made from and the
// view without the feel, so her body can stand behind the point of the picture that is drawn.
#define ECS_PUSH_N 4
typedef struct { float eye[3], base[2], clean[16]; } EcsPush;
typedef struct { EcsPush p[ECS_PUSH_N]; unsigned n; } EcsRing;
static void EcsPushAdd(EcsRing *r, const float *c, const float *base, const float *clean)
{
    EcsPush *e = &r->p[r->n++ % ECS_PUSH_N];
    e->eye[0] = c[12], e->eye[1] = c[13], e->eye[2] = c[14];
    e->base[0] = base[0], e->base[1] = base[1];
    memcpy(e->clean, clean, 64);
}
static const EcsPush *EcsPushOf(const EcsRing *r, const float *cam)  // the newest first; NULL = a camera the game set itself
{
    unsigned i;
    for (i = 1; i <= ECS_PUSH_N && i <= r->n; ++i) {
        const EcsPush *e = &r->p[(r->n - i) % ECS_PUSH_N];
        if (fabsf(e->eye[0] - cam[12]) < 0.01f && fabsf(e->eye[1] - cam[13]) < 0.01f && fabsf(e->eye[2] - cam[14]) < 0.01f) return e;
    }
    return NULL;
}

// ---------------------------------------------------------------- the head fold (C7)
// Matrices only, after the shift (HyFoldDraw with hide 0 does that) and her held arms: the head bones onto one point a
// little inside her neck, axes x 0.001, each saved first (HyUnfold puts them back). f: her body's facing. Returns the bones
// folded; 0 = nothing touched.
static int EcsFold(float *mats, unsigned n, float fx, float fz, float saved[HY_FOLD_N][16])
{
    const float *hd, *nk;
    float x, y, z;
    int k, j, folded = 0;
    if (!mats || n <= HY_HEAD_BONE || n > 128) return 0;
    hd = mats + HY_HEAD_BONE * 16 + 12, nk = mats + ECS_NECK_BONE * 16 + 12;
    x = hd[0] + ECS_CAP_DOWN * (nk[0] - hd[0]) - ECS_CAP_BACK * fx;
    y = hd[1] + ECS_CAP_DOWN * (nk[1] - hd[1]);
    z = hd[2] + ECS_CAP_DOWN * (nk[2] - hd[2]) - ECS_CAP_BACK * fz;
    if (!HyFinite(x) || !HyFinite(y) || !HyFinite(z)) return 0;
    for (k = 0; k < HY_FOLD_N; ++k) {
        float *m;
        if ((unsigned)kHyFoldBones[k] >= n) continue;
        m = mats + kHyFoldBones[k] * 16;
        memcpy(saved[k], m, 64);
        for (j = 0; j < 12; ++j) m[j] *= 0.001f;
        m[12] = x, m[13] = y, m[14] = z;
        ++folded;
    }
    return folded;
}
#endif
