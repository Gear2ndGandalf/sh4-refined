// v3.91 WALLS: the rule of See Through Walls written once more for the tests, on its own: in world space and doubles, nothing of src\walls_sim.h.
// walls_sim_test.c compares it with the pure rules over random cameras and boxes, walls_host_test.c paints whole pictures by it.
#ifndef WALLS_REF_H
#define WALLS_REF_H
#include <math.h>
typedef struct { double x, y, rx, ry, wide, near4[4]; } RefView;  // the oval (-1 .. 1, y up); near4 . (p, 1) > 0: p is nearer than the cut
typedef struct { double open; int thing; } RefSize;
static const double kRefWide[3] = { 1.0, 1.6, 3.2 };
static double RefDot(const float *m, int col, const double *p) { return p[0] * m[col] + p[1] * m[4 + col] + p[2] * m[8 + col] + m[12 + col]; }
static int RefAt(const float *m, double x, double y, double z, double *sx, double *sy)
{
    const double p[3] = { x, y, z }, w = RefDot(m, 3, p);
    *sx = RefDot(m, 0, p) / w, *sy = RefDot(m, 1, p) / w;
    return w >= 1.0;
}
static double RefWide(RefSize *s, int mode, int blocked, double dt)
{
    const double to = blocked || s->thing;
    if (dt > 0.1) dt = 0.1;
    s->open = to + (s->open - to) * pow(0.8, 30.0 * dt);
    if (fabs(s->open - to) < 0.01) s->open = to;
    s->thing = 0;
    return 1.0 + (kRefWide[mode] - 1.0) * s->open;
}
static int RefMake(const float *m, const float *eye, const float *feet, double high, double wide, const float *wall, RefView *v)
{
    const double my = feet[1] - high / 2, ex = eye[0] - feet[0], ey = eye[1] - my, ez = eye[2] - feet[2], flat = hypot(ex, ez), way = hypot(flat, ey);
    double fx, fy, hx, hy, sx, sy, tx, ty, lim, k;
    int i;
    if (way <= 90 || flat < 1) return 0;
    if (!RefAt(m, feet[0], feet[1], feet[2], &fx, &fy) || !RefAt(m, feet[0], feet[1] - high, feet[2], &hx, &hy)) return 0;
    if (!RefAt(m, feet[0] + ez / flat * 0.36 * high * wide, my, feet[2] - ex / flat * 0.36 * high * wide, &sx, &sy)) return 0;
    v->wide = wide, v->x = (fx + hx) / 2, v->rx = fabs(sx - v->x);
    lim = 1.3 * hy - 0.3 * fy;
    if (!RefAt(m, feet[0], feet[1] - high * (1.3 + 0.35 * ((wide > 3.2 ? 3.2 : wide) - 1)), feet[2], &tx, &ty) || ty < lim) ty = lim;
    if (ty > 1.6) ty = 1.6;
    if (fy < -1.6) fy = -1.6;
    v->y = (ty + fy) / 2, v->ry = fabs(ty - fy) / 2;
    if (wall) {
        const double l = hypot(wall[0], wall[2]);
        if (l > 0.001) {
            double nx = wall[0] / l, nz = wall[2] / l, side = nx * ex + nz * ez;
            if (side < 0) nx = -nx, nz = -nz, side = -side;
            if (side >= 40) {
                v->near4[0] = nx, v->near4[1] = 0, v->near4[2] = nz, v->near4[3] = 10 - nx * feet[0] - nz * feet[2];
                return 1;
            }
        }
    }
    k = (0.4 * high < way / 2 ? 0.4 * high : way / 2) / way;
    {
        const double p[3] = { feet[0] + ex * k, my + ey * k, feet[2] + ez * k }, w = RefDot(m, 3, p);  // everything of less depth than that point
        for (i = 0; i < 4; ++i) v->near4[i] = (i == 3 ? w : 0) - m[4 * i + 3];
        return w >= 1;
    }
}
static double RefNear(const RefView *v, const double *p) { return v->near4[0] * p[0] + v->near4[1] * p[1] + v->near4[2] * p[2] + v->near4[3]; }
// the box as twelve edges; of each only the points nearer than the cut and before the eye. m = the matrix (the world's). *edge = a close call
static int RefPart(const RefView *v, const float *m, const float *lo, const float *hi, int *thing, double *edge)
{
    double x0 = 9, x1 = -9, y0 = 9, y1 = -9, l = 1e9, r = -1e9, d0 = 1e9, d1 = -1e9, b = v->rx / v->wide / 2;
    int a, i, k, part = 0;
    for (i = 0; i < 8; ++i) {
        const double p[3] = { i & 1 ? hi[0] : lo[0], i & 2 ? hi[1] : lo[1], i & 4 ? hi[2] : lo[2] }, w = RefDot(m, 3, p), x = RefDot(m, 0, p);
        part |= w < 1 || RefNear(v, p) < 0;
        l = fmin(l, x), r = fmax(r, x), d0 = fmin(d0, w), d1 = fmax(d1, w);
        for (a = 0; a < 3; ++a) {
            double q[3], t[4] = { 0, 1, 0, 0 }, wq, np = RefNear(v, p), nq;
            int nt = 2;
            if (i >> a & 1) continue;
            for (k = 0; k < 3; ++k) q[k] = k == a ? hi[k] : p[k];
            wq = RefDot(m, 3, q), nq = RefNear(v, q);
            if ((w - 1) * (wq - 1) < 0) t[nt++] = (1 - w) / (wq - w);
            if (np * nq < 0) t[nt++] = np / (np - nq);
            for (k = 0; k < nt; ++k) {  // the ends and the crossings that satisfy both
                const double s = t[k], g[3] = { p[0] + (q[0] - p[0]) * s, p[1] + (q[1] - p[1]) * s, p[2] + (q[2] - p[2]) * s }, gw = RefDot(m, 3, g);
                double sx, sy;
                if (gw < 1 - 1e-7 * (fabs(w) + fabs(wq)) || RefNear(v, g) < -1e-7 * (fabs(np) + fabs(nq))) continue;
                sx = RefDot(m, 0, g) / gw, sy = RefDot(m, 1, g) / gw;
                x0 = fmin(x0, sx), x1 = fmax(x1, sx), y0 = fmin(y0, sy), y1 = fmax(y1, sy);
            }
        }
    }
    part |= d1 - d0 > 1.5 * (r - l);
    *edge = fmin(fmin(fabs(y0 - v->y - v->ry), fabs(y1 - v->y + v->ry)), fmin(fabs(x0 - v->x - v->rx), fabs(x1 - v->x + v->rx)));
    if (y0 > v->y + v->ry || y1 < v->y - v->ry) return 0;
    if (!part && x0 < v->x + b && x1 > v->x - b && y0 < v->y && y1 > v->y) *thing = 1;
    return x0 < v->x + v->rx && x1 > v->x - v->rx;
}
// the share (0 .. 255) that goes at a point of the picture: full to 0.7 of the way to the edge of a figure with 24 corners, then falling to nothing
static double RefShare(const RefView *v, double x, double y, int hard)
{
    const double step = 6.283185307179586 / 24, dx = (x - v->x) / v->rx, dy = (y - v->y) / v->ry, ang = atan2(dx, dy), in = ang - step * floor(ang / step);
    const double s = hypot(dx, dy) * cos(in - step / 2) / cos(step / 2);  // 1 on the figure's edge
    if (s > 1) return 0;
    return hard ? 255 : s <= 0.7 ? 235 : 235 * (1 - s) / 0.3;
}
static int RefTile(int x, int y)  // the 8 x 8 ordered pattern, built by doubling
{
    static const int two[4] = { 0, 2, 3, 1 };  // (0,0) (1,0) (0,1) (1,1)
    int n = 0, k;
    for (k = 0; k < 3; ++k) n = 4 * n + (two[(x >> k & 1) + 2 * (y >> k & 1)]);
    return n * 4 + 1;
}
#endif
