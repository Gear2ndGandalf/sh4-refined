// v3.98.0 ARM: her right hand reaches for a door or a thing in Room 302, and the door waits for it: the pure part (no memory of the game is read
// here; earm.inc reads and applies). Taken over from Playable Eileen (bit 16 of SH4R_Room302.offer / SH4PE_Room302Yield.yield): spec
// SH4PlayableEileen\staging\s88_remake\k2\STEP2_SPEC.md, the section numbers below are its own. Units: game units, y grows downwards, seconds.
// The numbers and the order of every step are hers, so that she looks and times as before. Tests: test\earm_test.c, staging\v398in\parity_ARM.
#ifndef EARM_SIM_H
#define EARM_SIM_H
#include <float.h>
#include <math.h>
#include <string.h>

#define R3_EARM 16u                 // the offer / yield / taken bit
#define EA_PALM 14.0f               // wrist to the middle of the palm (hers)
#define EA_REACH 0.94f              // never fully straight
#define EA_FWD_MIN 22.0f            // the wrist's goal against the shoulder
#define EA_LEFT_MAX 35.0f
#define EA_UP_MAX 70.0f
#define EA_CLAV 0.12f               // the collarbone's share of the angle, at most 10 degrees
#define EA_CLAV_MAX 0.17453f
#define EA_BULGE 10.0f              // the hand's path swings this far ahead halfway
#define EA_TWIST_FORE 0.5f          // the forearm's share of the hand's twist
#define EA_FING_UP 0.6f
#define EA_NEAR_DROP 120.0f         // the near test measures from this far below the eye (hers)
#define EA_HOVER 2.5f               // seconds the hand stays up at the same thing without a press
#define EA_RISE 8.5f                // the weight's spring: out, back, out for a door or a thing that takes the view
#define EA_FALL 7.0f
#define EA_RISE_HOLD 12.0f
#define EA_POINT 14.0f              // the point's spring
#define EA_DWELL 0.1f               // the wait is over when the hand was out (eased weight EA_FULL) this long
#define EA_FULL 0.95f
// v3.100.0 HENRY: what differs between the two bodies (spec section 8, measured); everything else here serves both. The order is ebody_env.h's HY_WHO_*.
typedef struct {
    float palm;                     // wrist to the middle of the palm: his bent fingers go 17 deep on the palm side, hers 5
    float right, up, below;         // the right shoulder: to the right of the root, above it; a door is touched this far below the shoulder
    float nearDrop;                 // the near test measures from this far below the eye
} EaBody;
static const EaBody kEaBody[2] = { { 18.0f, 34.0f, 284.0f, 22.0f, 130.0f },                      // Henry: a door at root - 306, 26 under his eye
                                   { EA_PALM, 30.0f, 286.0f, 10.0f, EA_NEAR_DROP } };           // Eileen: root - 296, 26 under hers
#define EA_DOORS 64
#define EA_EVENTS 64

// ---------------------------------------------------------------- vectors, turns (v' = Q v; bone matrices are the game's rows)
static float EaDot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static float EaLen(const float *a) { return sqrtf(EaDot(a, a)); }
static void EaSet(float *o, float x, float y, float z) { o[0] = x, o[1] = y, o[2] = z; }
static void EaSub(float *o, const float *a, const float *b) { EaSet(o, a[0] - b[0], a[1] - b[1], a[2] - b[2]); }
static void EaMad(float *o, const float *a, const float *b, float s) { EaSet(o, a[0] + b[0] * s, a[1] + b[1] * s, a[2] + b[2] * s); }
static void EaCross(float *o, const float *a, const float *b)
{
    EaSet(o, a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]);  // (o is never a or b)
}
static float EaUnit(float *a)  // its length before
{
    const float n = EaLen(a);
    if (n > 1e-6f) a[0] /= n, a[1] /= n, a[2] /= n;
    else a[0] = a[1] = a[2] = 0.0f;
    return n;
}
static int EaFin3(const float *a) { const float s = a[0] + a[1] + a[2]; return s - s == 0.0f; }
static float EaUnitClamp(float c) { return c < -1.0f ? -1.0f : c > 1.0f ? 1.0f : c; }
static void EaAxisAngle(float Q[3][3], const float *k, float a)
{
    const float c = cosf(a), s = sinf(a), t = 1.0f - c, x = k[0], y = k[1], z = k[2];
    Q[0][0] = t * x * x + c, Q[0][1] = t * x * y - s * z, Q[0][2] = t * x * z + s * y;
    Q[1][0] = t * x * y + s * z, Q[1][1] = t * y * y + c, Q[1][2] = t * y * z - s * x;
    Q[2][0] = t * x * z - s * y, Q[2][1] = t * y * z + s * x, Q[2][2] = t * z * z + c;
}
static int EaBetween(float Q[3][3], const float *u0, const float *v0)  // the turn u0 -> v0; 0 = none needed, or none defined
{
    float u[3], v[3], k[3], s;
    memcpy(u, u0, 12), memcpy(v, v0, 12);
    if (EaUnit(u) == 0.0f || EaUnit(v) == 0.0f) return 0;
    EaCross(k, u, v);
    s = EaUnit(k);
    if (s < 1e-7f) return 0;
    EaAxisAngle(Q, k, atan2f(s, EaUnitClamp(EaDot(u, v))));  // (atan2: acos is blind near 0)
    return 1;
}
static void EaMul(float *o, const float Q[3][3], const float *v)
{
    float t[3];
    int i;
    for (i = 0; i < 3; ++i) t[i] = Q[i][0] * v[0] + Q[i][1] * v[1] + Q[i][2] * v[2];
    memcpy(o, t, 12);
}
static void EaRotate(float *mats, unsigned n, const unsigned *mask, const float Q[3][3], const float *p0)  // the bones of a mask about a point
{
    unsigned b;
    float p[3], d[3];
    int i;
    memcpy(p, p0, 12);
    for (b = 0; b < n; ++b) {
        float *m = mats + b * 16;
        if (!(mask[b >> 5] & (1u << (b & 31)))) continue;
        for (i = 0; i < 3; ++i) EaMul(m + i * 4, Q, m + i * 4);
        EaSub(d, m + 12, p);
        EaMul(d, Q, d);
        m[12] = p[0] + d[0], m[13] = p[1] + d[1], m[14] = p[2] + d[2];
    }
}
static void EaRowsToQ(const float R[3][3], float *q)  // rows <-> quaternion (x, y, z, w) of the column matrix
{
    float m[3][3], s, n;
    int i, j;
    for (i = 0; i < 3; ++i)
        for (j = 0; j < 3; ++j) m[i][j] = R[j][i];
    if (m[0][0] + m[1][1] + m[2][2] > 0.0f) {
        s = sqrtf(m[0][0] + m[1][1] + m[2][2] + 1.0f) * 2.0f;
        q[0] = (m[2][1] - m[1][2]) / s, q[1] = (m[0][2] - m[2][0]) / s, q[2] = (m[1][0] - m[0][1]) / s, q[3] = 0.25f * s;
    } else if (m[0][0] > m[1][1] && m[0][0] > m[2][2]) {
        s = sqrtf(1.0f + m[0][0] - m[1][1] - m[2][2]) * 2.0f;
        q[0] = 0.25f * s, q[1] = (m[0][1] + m[1][0]) / s, q[2] = (m[0][2] + m[2][0]) / s, q[3] = (m[2][1] - m[1][2]) / s;
    } else if (m[1][1] > m[2][2]) {
        s = sqrtf(1.0f + m[1][1] - m[0][0] - m[2][2]) * 2.0f;
        q[0] = (m[0][1] + m[1][0]) / s, q[1] = 0.25f * s, q[2] = (m[1][2] + m[2][1]) / s, q[3] = (m[0][2] - m[2][0]) / s;
    } else {
        s = sqrtf(1.0f + m[2][2] - m[0][0] - m[1][1]) * 2.0f;
        q[0] = (m[0][2] + m[2][0]) / s, q[1] = (m[1][2] + m[2][1]) / s, q[2] = 0.25f * s, q[3] = (m[1][0] - m[0][1]) / s;
    }
    n = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
    for (i = 0; i < 4; ++i) q[i] /= n;
}
static void EaQToRows(const float *q, float R[3][3])
{
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    R[0][0] = 1 - 2 * (y * y + z * z), R[1][0] = 2 * (x * y - z * w), R[2][0] = 2 * (x * z + y * w);
    R[0][1] = 2 * (x * y + z * w), R[1][1] = 1 - 2 * (x * x + z * z), R[2][1] = 2 * (y * z - x * w);
    R[0][2] = 2 * (x * z - y * w), R[1][2] = 2 * (y * z + x * w), R[2][2] = 1 - 2 * (x * x + y * y);
}
static void EaSlerp(const float *a, const float *b, float w, float *o)
{
    float d = a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3], sg = 1.0f, s0 = 1.0f - w, s1 = w, n = 0.0f;
    int i;
    if (d < 0.0f) d = -d, sg = -1.0f;
    if (d < 0.9995f) {
        const float th = acosf(d), s = sinf(th);
        s0 = sinf((1.0f - w) * th) / s, s1 = sinf(w * th) / s;
    }
    for (i = 0; i < 4; ++i) o[i] = s0 * a[i] + s1 * sg * b[i], n += o[i] * o[i];
    n = sqrtf(n);
    for (i = 0; i < 4; ++i) o[i] /= n;
}

// ---------------------------------------------------------------- the body (section 5): its arm chain, the branches below each joint
typedef struct {
    int ok;
    unsigned n;
    unsigned sub[4][4];   // the bones below and with 12, 13, 14, 15 (finger tip 25 and the twist bones go along)
    float bind16[16];     // the hand's bind matrix: fingers +x, palm +y, thumb +z
} EaModel;
static int EaModelMake(EaModel *m, const unsigned char *par, unsigned n, const float *bind16)
{
    unsigned b;
    int k;
    memset(m, 0, sizeof *m);
    if (n < 17 || n > 128 || par[13] != 12 || par[14] != 13 || par[15] != 14 || par[16] != 15) return 0;
    for (k = 0; k < 4; ++k)
        for (b = 0; b < n; ++b) {
            unsigned p = b, hops = 0;
            while (p != 12u + (unsigned)k && p != 255 && hops++ < 64) p = par[p] < n ? par[p] : 255;
            if (p == 12u + (unsigned)k) m->sub[k][b >> 5] |= 1u << (b & 31);
        }
    memcpy(m->bind16, bind16, 64);
    m->n = n;
    return m->ok = 1;
}
typedef struct { float wristErr, elbowDeg, twistDeg, goalGap; } EaSolved;  // for the log and the tests
// The arm on the matrices of one draw: T = the point, w0 = the eased weight, (fx, fz) = her facing, palm = the palm's normal or NULL (toward the
// point), off = wrist to palm (hers EA_PALM). 0 = nothing changed, or stopped where the numbers do not fit.
static int EaSolve(const EaModel *md, float *mats, const float *T, float w0, float fx, float fz, const float *palm, float off, EaSolved *out)
{
    static const float d[3] = { 0.0f, 1.0f, 0.0f };
    const float w = w0 > 1.0f ? 1.0f : w0;
    const unsigned n = md->n;
    float f[3], r[3], S[3], E[3], W[3], C[3], t1[3], t2[3], L1, L2;
    float dirT[3], G[3], rel[3], a, b, c, maxd, rl, Gw[3], bulge;
    float Q[3][3], v0[3], v1[3], k[3];
    float AT[3], u[3], ma[3], mp[3], pole[3], m[3], E2[3], T2[3], dist, dmin, dmax, ca, sa;
    float ax[3], D[3], fg[3], th[3], Ht[3][3], H0[3][3], Hw[3][3], Hc[3][3], q0[4], qt[4], qw[4], dq[4], tw;
    int i, j;
    if (!(w > 0.001f) || !md->ok) return 0;
    EaSet(f, fx, 0.0f, fz);
    if (EaUnit(f) == 0.0f) return 0;
    EaSet(r, f[2], 0.0f, -f[0]);
    memcpy(S, mats + 13 * 16 + 12, 12), memcpy(E, mats + 14 * 16 + 12, 12), memcpy(W, mats + 15 * 16 + 12, 12), memcpy(C, mats + 12 * 16 + 12, 12);
    EaSub(t1, E, S), EaSub(t2, W, E);
    L1 = EaLen(t1), L2 = EaLen(t2);  // (from the pose, never constants)
    if (!(L1 > 5.0f && L2 > 5.0f && L1 < 400.0f && L2 < 400.0f) || !EaFin3(T)) return 0;
    // 1. the wrist's goal: the palm on the point, in front of her, not across her body, within reach
    EaSub(dirT, T, S);
    EaUnit(dirT);
    EaMad(G, T, dirT, -off);
    EaSub(rel, G, S);
    a = EaDot(rel, f), b = EaDot(rel, r), c = EaDot(rel, d);
    if (a < EA_FWD_MIN) a = EA_FWD_MIN;
    if (b < -EA_LEFT_MAX) b = -EA_LEFT_MAX;
    if (c < -EA_UP_MAX) c = -EA_UP_MAX;
    for (i = 0; i < 3; ++i) rel[i] = f[i] * a + r[i] * b + d[i] * c;
    maxd = EA_REACH * (L1 + L2), rl = EaLen(rel);
    if (rl > maxd)
        for (i = 0; i < 3; ++i) rel[i] *= maxd / rl;
    for (i = 0; i < 3; ++i) G[i] = S[i] + rel[i];
    // 2. on the way there from the animated wrist, a little ahead halfway
    bulge = EA_BULGE * sinf(3.14159265f * w);
    for (i = 0; i < 3; ++i) Gw[i] = W[i] + (G[i] - W[i]) * w + f[i] * bulge;
    // 3. the collarbone follows a little
    EaSub(v0, S, C), EaSub(v1, Gw, C);
    EaCross(k, v0, v1);
    if (EaLen(v0) > 1e-3f && EaUnit(k) > 1e-6f) {
        float ang;
        EaUnit(v0), EaUnit(v1);
        ang = EA_CLAV * acosf(EaUnitClamp(EaDot(v0, v1)));
        if (ang > EA_CLAV_MAX) ang = EA_CLAV_MAX;
        EaAxisAngle(Q, k, ang * w);
        EaRotate(mats, n, md->sub[0], Q, C);
        memcpy(S, mats + 13 * 16 + 12, 12), memcpy(E, mats + 14 * 16 + 12, 12);
    }
    // 4. two bones; the elbow's side goes from the animation's to the pole's
    EaSub(AT, Gw, S);
    dist = EaLen(AT), dmin = fabsf(L1 - L2) + 0.5f, dmax = L1 + L2 - 0.5f;
    dist = dist < dmin ? dmin : dist > dmax ? dmax : dist;
    memcpy(u, AT, 12);
    if (EaUnit(u) == 0.0f) return 0;
    EaSub(t1, E, S);
    EaMad(ma, t1, u, -EaDot(t1, u));
    for (i = 0; i < 3; ++i) pole[i] = r[i] * 0.5f + d[i] * 0.8f + f[i] * -0.25f;  // right, down, a little back
    EaMad(mp, pole, u, -EaDot(pole, u));
    EaUnit(mp);
    if (EaLen(ma) > 1e-3f * L1) EaUnit(ma);
    else memcpy(ma, mp, 12);  // (a straight arm has no elbow side)
    for (i = 0; i < 3; ++i) m[i] = ma[i] * (1.0f - w) + mp[i] * w;
    if (EaUnit(m) < 0.5f) memcpy(m, mp, 12);
    ca = EaUnitClamp((L1 * L1 + dist * dist - L2 * L2) / (2.0f * L1 * dist));
    sa = sqrtf(1.0f - ca * ca);
    for (i = 0; i < 3; ++i) E2[i] = S[i] + (u[i] * ca + m[i] * sa) * L1;
    EaSub(t2, E2, S);
    if (EaBetween(Q, t1, t2)) EaRotate(mats, n, md->sub[1], Q, S);
    memcpy(E2, mats + 14 * 16 + 12, 12);
    EaMad(T2, S, u, dist);
    EaSub(t1, mats + 15 * 16 + 12, E2), EaSub(t2, T2, E2);
    if (EaBetween(Q, t1, t2)) EaRotate(mats, n, md->sub[2], Q, E2);
    // 5. the hand: from where the arm carried it toward a palm laid on the thing; the forearm takes half of the twist
    memcpy(W, mats + 15 * 16 + 12, 12);
    EaSub(ax, W, E2);
    EaUnit(ax);
    if (palm) memcpy(D, palm, 12);
    else {
        EaSub(D, T, W);
        EaUnit(D);
        D[1] += 0.5f;
    }
    if (EaUnit(D) == 0.0f) return 0;
    EaMad(fg, ax, d, -EA_FING_UP);
    EaMad(fg, fg, D, -EaDot(fg, D));
    if (EaLen(fg) < 0.2f) EaSet(fg, D[0] * D[1], -1.0f + D[1] * D[1], D[2] * D[1]);  // up, off the palm's normal
    EaUnit(fg);
    EaCross(th, fg, D);
    for (i = 0; i < 3; ++i)
        for (j = 0; j < 3; ++j) Ht[i][j] = md->bind16[i * 4] * fg[j] + md->bind16[i * 4 + 1] * D[j] + md->bind16[i * 4 + 2] * th[j];
    for (i = 0; i < 3; ++i) memcpy(H0[i], mats + 16 * 16 + i * 4, 12);
    EaRowsToQ(H0, q0), EaRowsToQ(Ht, qt);
    EaSlerp(q0, qt, w, qw);
    EaQToRows(qw, Hw);
    dq[0] = qw[3] * -q0[0] + qw[0] * q0[3] + qw[1] * -q0[2] - qw[2] * -q0[1];  // qw * conj(q0)
    dq[1] = qw[3] * -q0[1] - qw[0] * -q0[2] + qw[1] * q0[3] + qw[2] * -q0[0];
    dq[2] = qw[3] * -q0[2] + qw[0] * -q0[1] - qw[1] * -q0[0] + qw[2] * q0[3];
    dq[3] = qw[3] * q0[3] - qw[0] * -q0[0] - qw[1] * -q0[1] - qw[2] * -q0[2];
    tw = 2.0f * atan2f(dq[0] * ax[0] + dq[1] * ax[1] + dq[2] * ax[2], dq[3]);
    if (tw > 3.14159265f) tw -= 6.2831853f;
    if (tw < -3.14159265f) tw += 6.2831853f;
    EaAxisAngle(Q, ax, tw * EA_TWIST_FORE);
    EaRotate(mats, n, md->sub[2], Q, E2);
    for (i = 0; i < 3; ++i) memcpy(Hc[i], mats + 16 * 16 + i * 4, 12);
    for (i = 0; i < 3; ++i)
        for (j = 0; j < 3; ++j) Q[i][j] = Hw[0][i] * Hc[0][j] + Hw[1][i] * Hc[1][j] + Hw[2][i] * Hc[2][j];
    EaRotate(mats, n, md->sub[3], Q, W);
    if (out) {
        float e[3], ua[3], fa[3];
        EaSub(e, mats + 15 * 16 + 12, Gw), EaSub(ua, S, E2), EaSub(fa, mats + 15 * 16 + 12, E2);
        EaUnit(ua), EaUnit(fa);
        out->wristErr = EaLen(e);
        out->elbowDeg = acosf(EaUnitClamp(EaDot(ua, fa))) * 57.29578f;
        out->twistDeg = tw * 57.29578f;
        EaSub(e, G, T);
        out->goalGap = EaLen(e);
    }
    return 1;
}

// ---------------------------------------------------------------- doors (section 4)
typedef struct { unsigned at; float ax, az, bx, bz; int id; } EaDoor;  // an exit of the room: its address, its door's line, its door's number
static void EaDoorPoint(const EaBody *bd, const EaDoor *e, float fx, float fz, const float *pos, const float *eye, float *p, float *nrm)  // v3.100.0 HENRY: + bd
{
    const float abx = e->bx - e->ax, abz = e->bz - e->az, l2 = abx * abx + abz * abz;
    const float sx = pos[0] + fz * bd->right, sz = pos[2] + -fx * bd->right, sy = pos[1] - bd->up;  // the right shoulder, about
    float t = l2 > 1.0f ? ((sx - e->ax) * abx + (sz - e->az) * abz) / l2 : 0.5f;
    t = t < 0.15f ? 0.15f : t > 0.85f ? 0.85f : t;
    EaSet(p, e->ax + abx * t, sy - bd->below, e->az + abz * t);
    EaSet(nrm, abz, 0.0f, -abx);
    EaUnit(nrm);
    if ((p[0] - eye[0]) * nrm[0] + (p[2] - eye[2]) * nrm[2] < 0.0f) EaSet(nrm, -nrm[0], 0.0f, -nrm[2]);
}
static int EaDoorAhead(const EaDoor *d, int n, float ox, float oz, float fx, float fz, float *dist)  // the door ahead of her within 300, or -1
{
    int i, best = -1;
    float bs = 300.0f;
    for (i = 0; i < n; ++i) {
        const float abx = d[i].bx - d[i].ax, abz = d[i].bz - d[i].az, den = fx * abz - fz * abx, wx = d[i].ax - ox, wz = d[i].az - oz;
        float s, t;
        if (fabsf(den) < 1e-4f) continue;
        s = (wx * abz - wz * abx) / den, t = (wx * fz - wz * fx) / den;
        if (t >= 0.0f && t <= 1.0f && s >= 0.0f && s < bs) bs = s, best = i;
    }
    *dist = bs;
    return best;
}

// ---------------------------------------------------------------- the tick (section 4)
typedef struct { unsigned inst, obj; int hasPt, button; float pt[3]; } EaEvent;  // a running event: its instance, the object that started it
typedef struct {
    const EaBody *bd;            // v3.100.0 HENRY: whose hand
    double now;
    int on;                      // [Room302] ArmReach
    float nearShare;             // ... ArmReachNear
    long body;                   // the body's number
    unsigned room;
    float k30, speed;            // 30 / frame rate; her speed, units a tick
    int latch;                   // a press on a thing is on its way ([0x13D7B14] / [0x13D7B18])
    unsigned look;               // the thing looked at, or 0
    int lookKind;
    float lookPt[3];
    float px, pz;                // the player's point
    float fx, fz, pos[3];        // her facing, her root
    float eye[3];                // the drawn eye
    const EaDoor *door; int doors;
    const EaEvent *ev; int evs;
} EaIn;
typedef struct {
    long body; unsigned room;
    int phase;                   // 0 free, 1 a press on a thing, 2 a press on a door
    unsigned obj; int door;
    float pt[3], palm[3]; int palmSet;
    float tgt[3], tv[3], w, wv, goal;
    double t0, last;
    int sawEvent, fastRise, prevLatch, drawnSaid;
    unsigned nearObj; int nearDoor; float nearStill;
    unsigned doneObj; int doneDoor;
    unsigned btnInst;
} EaArm;
enum { EA_SAID_BUTTON = 1, EA_SAID_EVENT = 2, EA_SAID_DONE = 4, EA_SAID_DOOR = 8, EA_SAID_PRESS = 16 };  // what a tick did, for the log

static void EaSpring(float *x, float *v, float x1, float om, float dt)  // critically damped toward x1, exact for any dt
{
    const float c1 = *x - x1, c2 = *v + om * c1, e = expf(-om * dt);
    *x = x1 + (c1 + c2 * dt) * e;
    *v = (c2 - om * (c1 + c2 * dt)) * e;
}
static float EaSmooth(float x, float farAt, float nearAt)
{
    float t = (farAt - x) / (farAt - nearAt);
    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    return t * t * (3.0f - 2.0f * t);
}
static float EaEased(float w)
{
    w = w < 0.0f ? 0.0f : w > 1.0f ? 1.0f : w;
    return w * w * (3.0f - 2.0f * w);
}
static void EaPressDoor(EaArm *a, const EaBody *bd, const EaDoor *d, float fx, float fz, const float *pos, const float *eye, double now)
{
    a->phase = 2, a->door = d->id;
    EaDoorPoint(bd, d, fx, fz, pos, eye, a->pt, a->palm);
    a->palmSet = 1, a->t0 = now, a->fastRise = 1, a->drawnSaid = 0;
}
static void EaPressThing(EaArm *a, unsigned obj, const float *pt, int kind, double now)
{
    a->phase = 1, a->obj = obj;
    memcpy(a->pt, pt, 12);
    a->palmSet = 0, a->t0 = now, a->sawEvent = 0, a->drawnSaid = 0;
    a->fastRise = kind == 9;  // the save book, the chest, the window, the holes: their events take the view
}
static int EaEventOf(const EaIn *in, unsigned obj, const float *pt)  // started by this object, or by its twin at the same point (chest, save book)
{
    int i;
    for (i = 0; i < in->evs; ++i) {
        const EaEvent *e = &in->ev[i];
        if (e->obj == obj) return 1;
        if (e->hasPt && fabsf(e->pt[0] - pt[0]) < 2.0f && fabsf(e->pt[1] - pt[1]) < 2.0f && fabsf(e->pt[2] - pt[2]) < 2.0f) return 1;
    }
    return 0;
}
static float EaDt(double now, double last)  // a tick's seconds: 0 .. 0.1 (a clock that ran back: one 30 Hz tick)
{
    const float dt = (float)(now - last);
    return dt >= 0.0f && dt <= 0.1f ? dt : dt > 0.1f ? 0.1f : 1.0f / 30.0f;
}
static int EaTickSim(EaArm *a, const EaIn *in)
{
    const int moving = in->speed > 2.0f * in->k30;
    int said = 0, i, edge;
    float dt;
    if (!in->on || a->body != in->body || a->room != in->room) {  // another body, another room: at rest (rule 9)
        memset(a, 0, sizeof *a);
        a->body = in->body, a->room = in->room, a->last = in->now;
        a->door = a->nearDoor = a->doneDoor = -1;
        if (!in->on) return 0;
    }
    dt = EaDt(in->now, a->last);
    a->last = in->now;
    edge = in->latch && !a->prevLatch;
    a->prevLatch = in->latch;
    if (a->phase != 1 && in->look && edge) EaPressThing(a, in->look, in->lookPt, in->lookKind, in->now), said |= EA_SAID_PRESS;
    if (a->phase == 0)  // a button zone outside the look-at list: the front door's chains, the stereo
        for (i = 0; i < in->evs; ++i) {
            const EaEvent *e = &in->ev[i];
            const float dx = e->pt[0] - in->px, dz = e->pt[2] - in->pz;
            const int fast = a->fastRise;
            if (!e->button || !e->hasPt || e->inst == a->btnInst || dx * dx + dz * dz > 350.0f * 350.0f) continue;
            EaPressThing(a, e->obj, e->pt, 0, in->now);
            a->fastRise = fast;  // (as hers: the speed of the last press stays)
            a->btnInst = e->inst, said |= EA_SAID_BUTTON;
            break;
        }
    if (a->phase == 1) {
        const int running = EaEventOf(in, a->obj, a->pt);
        const float el = (float)(in->now - a->t0);
        if (running && !a->sawEvent) a->sawEvent = 1, said |= EA_SAID_EVENT;
        if ((a->sawEvent && !running && el > 0.45f) || (!a->sawEvent && !in->latch && el > 1.0f)) {
            a->phase = 0, a->btnInst = 0;
            a->doneObj = a->nearObj = a->obj, a->doneDoor = a->nearDoor = -1;  // it stays down for the thing just used
            said |= EA_SAID_DONE;
        } else {
            a->goal = 1.0f;
        }
    } else if (a->phase == 2) {
        a->goal = 1.0f;
        if (in->now - a->t0 > 1.5) {
            a->phase = 0;
            a->doneObj = a->nearObj = 0, a->doneDoor = a->nearDoor = a->door;
            said |= EA_SAID_DOOR;
        }
    }
    if (a->phase == 0) {  // before a press: up a little toward what is near
        float gl = 0.0f, s = 0.0f;
        unsigned nobj = 0;
        int ndoor = -1, di, used;
        if (in->look) {
            float dv[3];
            EaSub(dv, in->lookPt, in->eye);
            dv[1] -= in->bd->nearDrop;
            gl = EaSmooth(EaLen(dv), 260.0f, 150.0f);
            if (gl > 0.0f) memcpy(a->pt, in->lookPt, 12), a->palmSet = 0, nobj = in->look;
        }
        di = EaDoorAhead(in->door, in->doors, in->px, in->pz, in->fx, in->fz, &s);
        if (di >= 0) {
            const float gd = EaSmooth(s, 230.0f, 120.0f);
            if (gd > gl) {
                gl = gd;
                EaDoorPoint(in->bd, &in->door[di], in->fx, in->fz, in->pos, in->eye, a->pt, a->palm);
                a->palmSet = 1, nobj = 0, ndoor = in->door[di].id;
            }
        }
        if (gl <= 0.0f) nobj = 0, ndoor = -1;
        if (nobj != a->nearObj || ndoor != a->nearDoor) {
            a->nearObj = nobj, a->nearDoor = ndoor, a->nearStill = 0.0f;
            if ((nobj || ndoor >= 0) && (nobj != a->doneObj || ndoor != a->doneDoor)) a->doneObj = 0, a->doneDoor = -1;
        }
        used = (nobj && nobj == a->doneObj) || (ndoor >= 0 && ndoor == a->doneDoor);
        if (!moving) a->nearStill += dt;
        if (used || a->nearStill > EA_HOVER) gl = 0.0f;
        a->goal = gl * (in->nearShare * (moving ? 0.4f : 1.0f));
    }
    for (i = 0; i < 3; ++i) {
        const float x = a->tgt[i];
        if (a->w < 0.02f || !(x - x == 0.0f)) a->tgt[i] = a->pt[i], a->tv[i] = 0.0f;
        else EaSpring(&a->tgt[i], &a->tv[i], a->pt[i], EA_POINT, dt);
    }
    EaSpring(&a->w, &a->wv, a->goal, a->goal > a->w ? (a->fastRise && a->phase ? EA_RISE_HOLD : EA_RISE) : EA_FALL, dt);
    if (a->w < 0.0f) a->w = 0.0f, a->wv = 0.0f;
    if (a->w > 1.0f) a->w = 1.0f, a->wv = 0.0f;
    return said;
}

// ---------------------------------------------------------------- the wait (section 4 "The wait", rules 1 to 8)
enum { EAH_NONE, EAH_DOOR, EAH_THING };
typedef struct {
    int kind;                    // EAH_*
    unsigned exit, obj;          // the door's exit (handed back every frame), the thing whose event waits
    float held, full;            // seconds waited; seconds with the hand out
    double last;
    int locked;                  // the player lock was set by us
    unsigned lastExit; double lastExitT;
    unsigned doneObj;            // the thing just let go: its test passes until the press is over
    unsigned go, goRoom; double goT;  // a door whose wait another body's coming ended: it goes in this frame
} EaHold;
static void EaHoldStart(EaHold *h, int kind, unsigned what, double now)
{
    h->kind = kind, h->held = h->full = 0.0f, h->last = now, h->locked = 0;
    if (kind == EAH_DOOR) h->exit = what;
    else h->obj = what;
}
// one frame of a wait, counted here and not in the arm's tick (rule 1); 1 = it is over. A paused game does not count (0.1 s a frame at most).
static int EaHoldStep(EaHold *h, float eased, double now, float delay)
{
    float dt = (float)(now - h->last);
    h->last = now;
    dt = dt >= 0.0f && dt <= 0.1f ? dt : dt > 0.1f ? 0.1f : 0.0f;
    h->held += dt;
    if (eased >= EA_FULL) h->full += dt;
    return h->full >= EA_DWELL || h->held >= delay;
}
static int EaPressAgain(const EaHold *h, unsigned exit, double now) { return exit == h->lastExit && now - h->lastExitT < 0.3; }  // rule 8
#endif
