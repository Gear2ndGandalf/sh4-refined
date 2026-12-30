// v3.89 W, made anew in v3.91 WALLS: See Through Walls, the pure rules (test\walls_sim_test.c). No game memory and no device here: walls.inc
// runs them in the game, camera_sim.h CamEye asks StwBoom.
//
//   * The eye (StwBoom): an upright wall pushes it in only to 0.55 x the set distance. Floors, slopes, the CeilingLimit: as ever.
//   * What opens, and how far: walls_see.h (v3.91.1 SEE; until v3.91.0 it was everything before one plane through her, inside an oval).
//   * Its pixels go in a fine ordered pattern while it opens and closes, and at its rim. Everything else is drawn as ever.
//   * World: y grows DOWNWARD. Matrices: row vectors, clip = (p, 1) x M; x right, y up, w = the view depth, z / w from 1 (near) to 0 (far).
#ifndef WALLS_SIM_H
#define WALLS_SIM_H
#include <math.h>
#include <string.h>

enum { STW_OFF, STW_SMALL, STW_WIDE, STW_MODES };
static const char *const kStwName[STW_MODES] = { "Off", "Small", "Wide" };  // [Camera] SeeThrough
static const float kStwWide[STW_MODES] = { 1.0f, 1.6f, 3.2f };  // the opening at its widest, times her own width

#define STW_KEEP_K 0.55f    // an upright wall leaves the eye this share of the set distance
#define STW_CHEST 190.0f    // the sight tests' line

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
static int StwUpright(const float *pl)  // a wall: one level part of the normal is larger than the vertical one (NaN: 0)
{
    const float v = fabsf(pl[1]);
    return v < fabsf(pl[0]) || v < fabsf(pl[2]);
}
// dist = the set distance, wl = the boom's length, plane = the first plane its ray met. *res / *hit are CamRay's answers (how far the eye may
// go; how far it may stand at once): a wall lets both grow. 1 = it did.
static int StwBoom(float dist, float wl, const float *plane, float *res, float *hit)
{
    float keep = STW_KEEP_K * dist;
    if (!StwUpright(plane)) return 0;
    if (keep > wl) keep = wl;
    if (*hit < keep) *hit = keep;
    if (!(*res < keep)) return 0;
    *res = keep;
    return 1;
}
// v3.109.0 WALLS: behind a wall the collision knows no floor any more: an eye that looks up sank under the ground there (6 % of the pictures of a camera that
// goes round in all rooms; the floor then went, with its light and shadows, and came back). It stays this far over her feet, as a floor on this side of the wall
// would keep it. down: how much of a step along the boom goes downwards (D[1]); high: the boom's start over her feet; own: how far the eye may go without us.
#define STW_GROUND 30.0f
static float StwGround(float res, float own, float down, float high)
{
    float lim;
    if (!(down > 1e-4f)) return res;
    lim = (high - STW_GROUND) / down;
    if (!(lim > own)) lim = own;
    return res > lim ? lim : res;
}
// the camera stands farther back than the first wall on its way (back, wall: from the shoulder)
static int StwBlocked(float back, float wall) { return back > wall + 1.0f; }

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
// ---------------------------------------------------------------- the pattern
// an 8 x 8 tile of ordered thresholds 1 .. 253: a pixel goes when its share (0 .. 255) + threshold reaches 255
static unsigned char StwThreshold(int x, int y)
{
    int v = 0, b;
    for (b = 0; b < 3; ++b) v = v << 2 | (((x ^ y) >> b & 1) << 1 | (y >> b & 1));
    return (unsigned char)(v * 4 + 1);
}

// ---------------------------------------------------------------- "is it in sight" tests
// where the line her chest - the eye goes through the wall that blocks, a little on her side: those tests start there while the eye is past it
static int StwOpening(const float *wall, const float *chest, const float *eye, float *out)
{
    const float n = sqrtf(wall[0] * wall[0] + wall[1] * wall[1] + wall[2] * wall[2]);
    float a = wall[0] * chest[0] + wall[1] * chest[1] + wall[2] * chest[2] + wall[3];
    float b = wall[0] * eye[0] + wall[1] * eye[1] + wall[2] * eye[2] + wall[3], t;
    int k;
    if (a < 0.0f) a = -a, b = -b;
    if (!(n > 1e-6f) || !(a > 0.0f) || !(b < 0.0f)) return 0;
    t = (a - 5.0f * n) / (a - b);
    if (!(t > 0.0f)) t = 0.0f;
    for (k = 0; k < 3; ++k) out[k] = chest[k] + (eye[k] - chest[k]) * t;
    return 1;
}
#endif
