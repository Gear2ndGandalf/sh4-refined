// v3.89 W: See Through Walls, the pure rules (test\walls_sim_test.c). No game memory and no device here: walls.inc runs them in the game,
// camera_sim.h CamEye asks StwBoom. Written from the behaviour notes staging\v388in\notes\INV_E.md point 4 and Refined's own source only.
//
// What it does: while the over-the-shoulder camera is shown, room parts between the eye and the player get a soft-edged oval opening, so
// she stays visible, and the eye may stay behind an upright wall (up to about 300 units from her shoulder) instead of being pushed in.
//   * The eye (StwBoom): an upright wall of the room no longer stops the boom before min(300, 0.55 x its length), at most 250 past the wall.
//     Floors, slopes, doors and loose things (they are never opened) hold it as before.
//   * The opening: an oval round her drawn body, larger when a wall blocks the view (Wide), larger still while the eye has only just passed
//     the wall (else the wall would fill the picture round a small hole).
//   * What opens: only what lies OUTSIDE the "keep" half-spaces: the blocking walls' planes moved a little towards her, or, with a free
//     view, a plane across the view just in front of her; and only above her feet, so a floor never opens.
//   * World: y grows DOWNWARD. Matrices: row vectors, clip = (p, 1) x M; D3D clip space, x right, y up, w = the view depth.
#ifndef WALLS_SIM_H
#define WALLS_SIM_H
#include <math.h>
#include <string.h>

enum { STW_OFF, STW_SMALL, STW_WIDE, STW_MODES };
static const char *const kStwName[STW_MODES] = { "Off", "Small", "Wide" };  // [Camera] SeeThrough

#define STW_KEEP 300.0f       // the boom an upright wall leaves at least ...
#define STW_KEEP_K 0.55f      // ... but no more than this share of the wanted boom
#define STW_PAST 250.0f       // ... and never further than this past the wall
#define STW_PRE 40.0f         // the rays go this far past the eye: a wall just behind it is known before the eye passes it
#define STW_FLOOR 22.0f       // nothing opens lower than this above her feet
#define STW_FRONT 55.0f       // free view: things nearer than this in front of her body's middle open
#define STW_INSET 60.0f       // a blocking wall's plane moves at most this far towards her (shelves, frames, skirting boards) ...
#define STW_BACK 35.0f        // ... and never nearer to her middle than this
#define STW_MID 150.0f        // her body's middle above the feet
#define STW_CHEST 190.0f
#define STW_HEAD 300.0f
#define STW_HIP 90.0f
#define STW_SIDE 95.0f        // the two side rays start this far beside her
#define STW_SKIN 28.0f        // bones to skin
#define STW_MARGIN 22.0f      // skin to the oval
#define STW_F_IN 1.7f         // Wide: something in the room blocks the view (a pillar)
#define STW_F_OUT 3.0f        // Wide: the eye stands outside the room
#define STW_F_FULL 12.0f      // the whole picture: the eye has only just passed the wall
#define STW_TAU_OPEN 0.085f   // seconds: 95 % open after about 0.25 s
#define STW_TAU_CLOSE 0.135f  // 95 % closed after about 0.4 s
#define STW_TAU_BODY 0.10f    // her outline follows her pose without shaking with each step
#define STW_PLANES 3

static int StwFin(float v) { return v == v && v - v == 0.0f; }

// the ini's text: Off / Small / Wide, also 0 / 1 / 2; empty or anything else = Wide (*known 0 for anything else)
static int StwModeOfText(const char *s, int *known)
{
    int i, k;
    *known = 1;
    if (!s || !s[0]) return STW_WIDE;
    for (i = 0; i < STW_MODES; ++i) {
        const char *w = kStwName[i];
        for (k = 0; w[k] && (s[k] | 32) == (w[k] | 32); ++k) {}
        if (!w[k] && !s[k]) return i;
        if (s[0] == '0' + i && !s[1]) return i;
    }
    *known = 0;
    return STW_WIDE;
}

// ---------------------------------------------------------------- the eye
static int StwUpright(const float *pl) { return pl[1] * pl[1] < pl[0] * pl[0] + pl[2] * pl[2]; }  // (NaN: 0)
// 1 = the plane was met at `cross` on something that never opens (a door, a loose thing): the eye may not pass it
typedef int (*StwThingFn)(void *ctx, const float *cross, const float *plane);
enum { STWB_NONE, STWB_PAST, STWB_THING, STWB_SLOPE };
// From S along the unit direction D (wanted length wl, the ray's length wlm), `plane` the first plane met. *res / *hit are CamRay's
// answers (how far the eye may go; how far it may stand at once): an upright wall of the room lets both grow.
static int StwBoom(const float *S, const float *D, float wl, float wlm, const float *plane, StwThingFn thing, void *ctx, float *res, float *hit)
{
    float a = plane[0] * S[0] + plane[1] * S[1] + plane[2] * S[2] + plane[3];
    float v = plane[0] * D[0] + plane[1] * D[1] + plane[2] * D[2], at, keep, cross[3];
    int k;
    if (a < 0.0f) a = -a, v = -v;
    if (!(v < 0.0f) || !(a + v * wlm < 0.0f)) return STWB_NONE;  // the ray never crosses that plane (or NaN)
    at = a / -v;
    if (!StwUpright(plane)) return STWB_SLOPE;
    for (k = 0; k < 3; ++k) cross[k] = S[k] + D[k] * at;
    if (thing && thing(ctx, cross, plane)) return STWB_THING;
    keep = STW_KEEP_K * wl < STW_KEEP ? STW_KEEP_K * wl : STW_KEEP;
    if (keep > at + STW_PAST) keep = at + STW_PAST;
    if (keep > wl) keep = wl;
    if (!(keep > *res)) return STWB_NONE;  // the wall is further away than that: CamRay's answer stands
    *res = keep;
    if (*hit < keep) *hit = keep;
    return STWB_PAST;
}
// horizontal distance of point p to the line (x0, z0) - (x1, z1): the doors' lines
static float StwLineDist(const float *p, float x0, float z0, float x1, float z1)
{
    const float dx = x1 - x0, dz = z1 - z0, l2 = dx * dx + dz * dz;
    float t = l2 > 1e-6f ? ((p[0] - x0) * dx + (p[2] - z0) * dz) / l2 : 0.0f, ex, ez;
    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    ex = p[0] - (x0 + dx * t), ez = p[2] - (z0 + dz * t);
    return sqrtf(ex * ex + ez * ez);
}

// ---------------------------------------------------------------- matrices
static int StwInvert(const float *m, double *o)  // Gauss-Jordan with row pivots; 0 = singular
{
    double a[4][8];
    int i, j, k;
    for (i = 0; i < 4; ++i)
        for (j = 0; j < 4; ++j) a[i][j] = m[4 * i + j], a[i][4 + j] = i == j;
    for (i = 0; i < 4; ++i) {
        int p = i;
        double d;
        for (k = i + 1; k < 4; ++k)
            if (fabs(a[k][i]) > fabs(a[p][i])) p = k;
        if (!(fabs(a[p][i]) > 1e-14)) return 0;
        for (j = 0; j < 8; ++j) d = a[i][j], a[i][j] = a[p][j], a[p][j] = d;
        d = 1.0 / a[i][i];
        for (j = 0; j < 8; ++j) a[i][j] *= d;
        for (k = 0; k < 4; ++k) {
            if (k == i) continue;
            d = a[k][i];
            for (j = 0; j < 8; ++j) a[k][j] -= d * a[i][j];
        }
    }
    for (i = 0; i < 4; ++i)
        for (j = 0; j < 4; ++j) o[4 * i + j] = a[i][4 + j];
    return 1;
}
static void StwXf(const float *m, const float *p, float *c)
{
    int j;
    for (j = 0; j < 4; ++j) c[j] = p[0] * m[j] + p[1] * m[4 + j] + p[2] * m[8 + j] + m[12 + j];
}
// 1 = M shows the world as the drawn camera sees it (cam: rows right, down, forward, eye): the eye has no depth, a point ahead lies in the
// middle, right is right, down is down. Anything else (another camera, a matrix that is something else) = nothing opens.
static int StwMatOk(const float *m, const float *cam)
{
    float e[4], f[4], r[4], d[4], p[3];
    int k;
    StwXf(m, cam + 12, e);
    for (k = 0; k < 3; ++k) p[k] = cam[12 + k] + cam[8 + k] * 500.0f;
    StwXf(m, p, f);
    for (k = 0; k < 3; ++k) p[k] += cam[k] * 100.0f;
    StwXf(m, p, r);
    for (k = 0; k < 3; ++k) p[k] += (cam[4 + k] - cam[k]) * 100.0f;
    StwXf(m, p, d);
    if (!(f[3] > 0.0f) || !(r[3] > 0.0f) || !(d[3] > 0.0f)) return 0;
    if (!(fabsf(e[3]) < 0.02f * f[3]) || !(fabsf(e[0]) < 0.05f * f[3]) || !(fabsf(e[1]) < 0.05f * f[3])) return 0;
    if (!(fabsf(f[0] / f[3]) < 0.2f) || !(fabsf(f[1] / f[3]) < 0.2f)) return 0;
    return r[0] / r[3] > f[0] / f[3] + 0.02f && d[1] / d[3] < f[1] / f[3] - 0.02f;
}
// the clip-space plane of a world plane (keeps the side where n.p + d >= 0): row-vector clip c = p M, so plane.p = c . (M^-1 plane)
static int StwClipPlane(const double *inv, const float *pl, float *out)
{
    double v[4], m = 0.0;
    int i, j;
    for (i = 0; i < 4; ++i) {
        v[i] = 0.0;
        for (j = 0; j < 4; ++j) v[i] += inv[4 * i + j] * pl[j];
        if (fabs(v[i]) > m) m = fabs(v[i]);
    }
    if (!(m > 1e-30) || !(m < 1e30)) return 0;
    for (i = 0; i < 4; ++i) out[i] = (float)(v[i] / m);
    return 1;
}
static int StwScreen(const float *m, const float *vp, const float *p, float *x, float *y, float *w)  // vp = x y w h; 0 = behind the eye
{
    float c[4];
    StwXf(m, p, c);
    *w = c[3];
    if (!(c[3] > 1.0f)) return 0;
    *x = vp[0] + (c[0] / c[3] + 1.0f) * 0.5f * vp[2];
    *y = vp[1] + (1.0f - c[1] / c[3]) * 0.5f * vp[3];
    return StwFin(*x) && StwFin(*y);
}

// ---------------------------------------------------------------- which planes block
typedef struct {
    float keep[STW_PLANES + 1][4];  // unit normals; n.p + d >= 0 is kept, the rest may open
    int n;                         // how many
    int blocked;                   // 0 a free view (keep[0] = the plane across the view), 1 a wall or a ceiling
    int outside;                   // the eye stands outside the room (in solid space, or above a ceiling)
    float past;                    // how far the eye is past the nearest blocking plane (negative: still before it)
    float wall[4];                 // the wall the chest ray met, not moved, her side positive (StwOpening)
} StwPlanes;
// A plane met by a ray that started at her side. Taken when it is upright, she stands clearly inside of it and the eye does not (a pillar's
// flank, which she stands beside, is refused: it would open the wall behind her too).
static int StwAddPlane(StwPlanes *w, const float *pl, const float *mid, const float *eye)
{
    const float l = sqrtf(pl[0] * pl[0] + pl[1] * pl[1] + pl[2] * pl[2]);
    float n[4], her, him, in;
    int i, k;
    if (!(l > 1e-6f) || !StwUpright(pl)) return 0;
    for (k = 0; k < 4; ++k) n[k] = pl[k] / l;
    her = n[0] * mid[0] + n[1] * mid[1] + n[2] * mid[2] + n[3];
    if (her < 0.0f) {
        for (k = 0; k < 4; ++k) n[k] = -n[k];
        her = -her;
    }
    him = n[0] * eye[0] + n[1] * eye[1] + n[2] * eye[2] + n[3];
    if (!(her > 5.0f) || !(him < STW_PRE)) return 0;
    if (!w->blocked) memcpy(w->wall, n, sizeof n), w->past = -him, w->n = 0;
    else if (-him < w->past) w->past = -him;
    w->blocked = 1;
    in = her - STW_BACK;
    in = in < 0.0f ? 0.0f : in > STW_INSET ? STW_INSET : in;
    n[3] -= in;
    for (i = 0; i < w->n; ++i)
        if (w->keep[i][0] * n[0] + w->keep[i][1] * n[1] + w->keep[i][2] * n[2] > 0.999f && fabsf(w->keep[i][3] - n[3]) < 6.0f) return 1;
    if (w->n >= STW_PLANES) return 1;
    memcpy(w->keep[w->n++], n, sizeof n);
    return 1;
}
// A flat, level room part between the eye and her (the collision has no ceilings): the line eye - chest passes through its box, the box is
// thin and lies above her head and below the eye. It keeps what is below it.
static int StwCeiling(const float *lo, const float *hi, const float *eye, const float *chest, float headY)
{
    float t, x, z;
    if (!(hi[1] - lo[1] < 60.0f) || !(hi[1] < headY) || !(lo[1] > eye[1])) return 0;
    t = (hi[1] - eye[1]) / (chest[1] - eye[1]);
    x = eye[0] + (chest[0] - eye[0]) * t, z = eye[2] + (chest[2] - eye[2]) * t;
    return x >= lo[0] && x <= hi[0] && z >= lo[2] && z <= hi[2];
}
static void StwAddCeiling(StwPlanes *w, float y, const float *eye)  // y = the part's lower face
{
    if (!w->blocked) w->n = 0, w->past = y - eye[1];
    w->blocked = 1, w->outside = 1;
    if (w->n >= STW_PLANES) return;
    w->keep[w->n][0] = w->keep[w->n][2] = 0.0f, w->keep[w->n][1] = 1.0f, w->keep[w->n][3] = -(y + 6.0f);
    ++w->n;
}
static void StwFreeView(StwPlanes *w, const float *mid, const float *eye)  // nothing blocks: the plane across the view, just in front of her
{
    float f[3], l;
    int k;
    for (k = 0; k < 3; ++k) f[k] = mid[k] - eye[k];
    l = sqrtf(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
    if (!(l > 1.0f)) l = 1.0f;
    for (k = 0; k < 3; ++k) w->keep[0][k] = f[k] / l;
    w->keep[0][3] = -(w->keep[0][0] * mid[0] + w->keep[0][1] * mid[1] + w->keep[0][2] * mid[2]) + STW_FRONT;
    w->n = 1, w->blocked = w->outside = 0, w->past = -1e9f;
}
// where the line her chest - the eye goes through the blocking wall, a little on her side: sight tests start there while the eye is past it
static int StwOpening(const StwPlanes *w, const float *chest, const float *eye, float *out)
{
    const float a = w->wall[0] * chest[0] + w->wall[1] * chest[1] + w->wall[2] * chest[2] + w->wall[3];
    const float b = w->wall[0] * eye[0] + w->wall[1] * eye[1] + w->wall[2] * eye[2] + w->wall[3];
    float t;
    int k;
    if (!w->blocked || !(a > 0.0f) || !(b < 0.0f)) return 0;
    t = (a - 5.0f) / (a - b);
    if (!(t > 0.0f)) t = 0.0f;
    for (k = 0; k < 3; ++k) out[k] = chest[k] + (eye[k] - chest[k]) * t;
    return 1;
}

// ---------------------------------------------------------------- how large
static float StwTarget(int mode, const StwPlanes *w)  // times her outline
{
    float f = 1.0f, g;
    if (mode == STW_WIDE && w->blocked && w->past > -STW_PRE) f = w->outside ? STW_F_OUT : STW_F_IN;
    if (w->blocked && w->outside) {  // only just past the wall: the whole picture, shrinking until 150 past it (no step as the eye passes)
        g = 1.0f - (w->past - 20.0f) / 130.0f;
        g = g < 0.0f ? 0.0f : g > 1.0f ? 1.0f : g;
        g = g * g * (3.0f - 2.0f * g);
        f += (STW_F_FULL - f) * g;
    }
    return f;
}
// exponential, so the same after the same time at any frame rate; dt is cut at 0.1 s
static float StwEase(float x, float to, float dt, float tau)
{
    if (!StwFin(x) || !StwFin(to)) return to == to ? to : 1.0f;
    dt = !(dt > 0.0f) ? 0.0f : dt > 0.1f ? 0.1f : dt;
    x += (to - x) * (1.0f - expf(-dt / tau));
    return fabsf(to - x) < 1e-3f ? to : x;
}
static float StwEaseOpen(float x, float to, float dt) { return StwEase(x, to, dt, to > x ? STW_TAU_OPEN : STW_TAU_CLOSE); }
// one step of the size. While the eye stands just past the wall (or about to) that wall fills the picture: it opens at once there, which
// is the smooth way: the picture before the wall came in between goes on. Further out, and by a pillar, it grows and shrinks in time.
static float StwStep(float x, float to, float dt, const StwPlanes *w)
{
    if (w->blocked && w->outside && w->past < 150.0f && to > x) return to;
    return StwEaseOpen(x, to, dt);
}

// her outline: how far she reaches left, right, up, down of her middle, in world units on the screen (from this frame's bones)
typedef struct { float l, r, t, b; } StwBody;
static const StwBody kStwStand = { 45.0f, 45.0f, 180.0f, 150.0f };  // no bones: a standing person
typedef struct { float cx, cy, rx, ry; } StwOval;  // pixels
// pixels a world unit at view depth w (kx, ky)
static void StwScale(const float *m, const float *vp, float w, float *kx, float *ky)
{
    *kx = sqrtf(m[0] * m[0] + m[4] * m[4] + m[8] * m[8]) * 0.5f * vp[2] / w;
    *ky = sqrtf(m[1] * m[1] + m[5] * m[5] + m[9] * m[9]) * 0.5f * vp[3] / w;
}
static int StwBodyFit(const float *m, const float *vp, const float *mid, const float (*bone)[3], int n, StwBody *o)  // 1 = from the bones
{
    float ax, ay, w, kx, ky, x, y, bw;
    int i, got = 0;
    *o = kStwStand;
    if (!StwScreen(m, vp, mid, &ax, &ay, &w)) return 0;
    StwScale(m, vp, w, &kx, &ky);
    if (!(kx > 0.0f) || !(ky > 0.0f)) return 0;
    for (i = 0; i < n; ++i) {
        float l, r, t, b;
        if (!StwScreen(m, vp, bone[i], &x, &y, &bw)) return 0;
        l = (ax - x) / kx, r = -l, t = (ay - y) / ky, b = -t;
        if (!got) o->l = l, o->r = r, o->t = t, o->b = b;
        if (l > o->l) o->l = l;
        if (r > o->r) o->r = r;
        if (t > o->t) o->t = t;
        if (b > o->b) o->b = b;
        got = 1;
    }
    if (n < 4 || !(o->l + o->r < 600.0f) || !(o->t + o->b < 700.0f)) {
        *o = kStwStand;
        return 0;
    }
    return 1;
}
static void StwBodyEase(StwBody *b, const StwBody *to, float dt)
{
    b->l = StwEase(b->l, to->l, dt, STW_TAU_BODY), b->r = StwEase(b->r, to->r, dt, STW_TAU_BODY);
    b->t = StwEase(b->t, to->t, dt, STW_TAU_BODY), b->b = StwEase(b->b, to->b, dt, STW_TAU_BODY);
}
// f = StwTarget's factor (eased), rim = the soft rim's share of the radius: her outline stays inside the open middle
static int StwMakeOval(const float *m, const float *vp, const float *mid, const StwBody *b, float f, float rim, StwOval *o)
{
    const float g = 1.0f / (1.0f - 0.5f * rim), fy = 1.0f + (f - 1.0f) * 0.6f;  // (wider rather than taller: a room is wide)
    float ax, ay, w, kx, ky, lim;
    if (!StwScreen(m, vp, mid, &ax, &ay, &w)) return 0;
    StwScale(m, vp, w, &kx, &ky);
    o->cx = ax + 0.5f * (b->r - b->l) * kx, o->cy = ay + 0.5f * (b->b - b->t) * ky;
    o->rx = (0.5f * (b->l + b->r) + STW_SKIN + STW_MARGIN) * f * g * kx;
    o->ry = (0.5f * (b->t + b->b) + STW_SKIN + STW_MARGIN) * fy * g * ky;
    lim = 4.0f * (vp[2] > vp[3] ? vp[2] : vp[3]);
    if (o->rx > lim) o->rx = lim;
    if (o->ry > lim) o->ry = lim;
    return o->rx >= 2.0f && o->ry >= 2.0f && StwFin(o->cx) && StwFin(o->cy);
}

// ---------------------------------------------------------------- one room part
enum { STWP_PLAIN, STWP_CUT, STWP_CUT_FLOOR };  // CUT_FLOOR: it also reaches below the floor level: a third piece
// lo / hi: its box (world); NULL = not known: always cut (the pieces are right whatever its place). Drawn as ever when nothing of it can
// open: all of it kept, all below the floor level, or off the oval on the screen.
static int StwPart(const float *m, const float *vp, const StwPlanes *w, float floorY, const StwOval *o, const float *lo, const float *hi)
{
    float x0 = 1e30f, x1 = -1e30f, y0 = 1e30f, y1 = -1e30f;
    int i, k, whole = 1, off = 1;
    if (!lo || !hi) return STWP_CUT_FLOOR;
    if (!(lo[1] < floorY)) return STWP_PLAIN;
    for (k = 0; k < w->n; ++k)
        for (i = 0; i < 8 && whole; ++i) {
            const float px = i & 1 ? hi[0] : lo[0], py = i & 2 ? hi[1] : lo[1], pz = i & 4 ? hi[2] : lo[2];
            if (!(w->keep[k][0] * px + w->keep[k][1] * py + w->keep[k][2] * pz + w->keep[k][3] >= 0.0f)) whole = 0;
        }
    if (whole) return STWP_PLAIN;
    for (i = 0; i < 8 && off; ++i) {
        const float p[3] = { i & 1 ? hi[0] : lo[0], i & 2 ? hi[1] : lo[1], i & 4 ? hi[2] : lo[2] };
        float x, y, d;
        if (!StwScreen(m, vp, p, &x, &y, &d)) off = 0;  // a corner behind the eye: its place on the screen is not known
        else {
            if (x < x0) x0 = x;
            if (x > x1) x1 = x;
            if (y < y0) y0 = y;
            if (y > y1) y1 = y;
        }
    }
    if (off && (x1 < o->cx - o->rx || x0 > o->cx + o->rx || y1 < o->cy - o->ry || y0 > o->cy + o->ry)) return STWP_PLAIN;
    return hi[1] > floorY ? STWP_CUT_FLOOR : STWP_CUT;
}
// 1 = a point (world) of a room part is taken away: the rule the device's planes and marks carry out (tests and stills)
static int StwOpens(const StwPlanes *w, float floorY, const float *p)
{
    int k;
    if (!(p[1] < floorY)) return 0;
    for (k = 0; k < w->n; ++k)
        if (w->keep[k][0] * p[0] + w->keep[k][1] * p[1] + w->keep[k][2] * p[2] + w->keep[k][3] < 0.0f) return 1;
    return 0;
}

// ---------------------------------------------------------------- the rim, for each look
enum { STWL_PLAIN, STWL_THERMAL, STWL_NV, STWL_MONO, STWL_HARD, STWL_DOF, STWL_N };
enum { STWX_DOTS, STWX_LINES, STWX_N };
typedef struct { float rim; int tex, cell; } StwRim;  // rim = share of the radius (0 = one clean line); cell = pixels a dot at 1080 lines
static const StwRim kStwRim[STWL_N] = {
    { 0.30f, STWX_DOTS, 1 },   // the plain picture: a fine dotted rim
    { 0.12f, STWX_DOTS, 3 },   // Thermal Vision: coarse blocks, as the sensor's pixels
    { 0.15f, STWX_LINES, 2 },  // Night Vision: the tube's lines run out into the opening
    { 0.10f, STWX_DOTS, 1 },   // Night Mono, Infrared: a narrow grain (the dots are bright there)
    { 0.0f, STWX_DOTS, 1 },    // Spirit Vision, Memo Sketch: they draw lines at the picture's edges: dots would be a cloud of lines
    { 0.12f, STWX_DOTS, 1 },   // Depth of Field on: narrow (its blur goes by each pixel's depth)
};
static int StwCell(int cell, float h) { const int k = (int)(h / 1080.0f + 0.5f); return cell * (k < 1 ? 1 : k); }
// an 8 x 8 tile of thresholds 0 .. 63/64 (x 255): a pixel is open when cover + threshold reaches 1, so a share `cover` of them is
static unsigned char StwThreshold(int tex, int x, int y)
{
    int v = 0, b;
    x &= 7, y &= 7;
    if (tex == STWX_LINES) v = (((y & 1) << 2 | (y & 2) | (y >> 2 & 1)) * 8) + ((x * 5 + y * 3) & 7);  // line after line, a little frayed
    else
        for (b = 0; b < 3; ++b) v = v << 2 | ((((x ^ y) >> b) & 1) << 1 | ((y >> b) & 1));  // ordered dots (Bayer)
    return (unsigned char)(v * 255 / 64);
}
static float StwCover(const StwOval *o, float rim, float x, float y)  // 0 closed .. 1 open
{
    const float dx = (x - o->cx) / o->rx, dy = (y - o->cy) / o->ry, r = sqrtf(dx * dx + dy * dy);
    if (rim <= 0.0f) return r <= 1.0f ? 1.0f : 0.0f;
    return r <= 1.0f - rim ? 1.0f : r >= 1.0f ? 0.0f : (1.0f - r) / rim;
}
#endif
