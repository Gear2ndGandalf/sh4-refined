// v3.89 W, made anew in v3.91 WALLS: See Through Walls, the pure rules (test\walls_sim_test.c). No game memory and no device here: walls.inc
// runs them in the game, camera_sim.h CamEye asks StwBoom. The user, 2026-12-26: make it behave 1 to 1 as in their Cheat Table: no part of the
// map that comes and goes, no dark ground, no whole-picture opening.
//
//   * The eye (StwBoom): an upright wall pushes it in only to 0.55 x the set distance. Floors, slopes, the CeilingLimit: as ever.
//   * The opening (StwLookMake): an oval round her place and height. As wide as she is while she stands in plain sight; it opens wide (Wide 3.2,
//     Small 1.6) when the first wall is nearer to her than the camera, or a thing stands whole before her body (StwInWay).
//   * What opens: only what is nearer than the cut: a plane along the wall that blocks, 10 behind her middle, or else across the view before her.
//     Its pixels go in a fine ordered pattern: most of the middle (235 of 255), none at the edge. Everything else is drawn as ever.
//   * World: y grows DOWNWARD. Matrices: row vectors, clip = (p, 1) x M; x right, y up, w = the view depth, z / w from 1 (near) to 0 (far).
#ifndef WALLS_SIM_H
#define WALLS_SIM_H
#include <math.h>
#include <string.h>

enum { STW_OFF, STW_SMALL, STW_WIDE, STW_MODES };
static const char *const kStwName[STW_MODES] = { "Off", "Small", "Wide" };  // [Camera] SeeThrough
static const float kStwWide[STW_MODES] = { 1.0f, 1.6f, 3.2f };  // the opening at its widest, times her own width

#define STW_KEEP_K 0.55f    // an upright wall leaves the eye this share of the set distance
#define STW_HALF 0.36f      // the oval's half width, times her height
#define STW_ABOVE 0.3f      // it reaches this far above her head (times her height) ...
#define STW_ABOVE_W 0.35f   // ... and this much more for each time it is wider
#define STW_REACH 1.6f      // at most this far up and down (the picture: -1 .. 1)
#define STW_NEAREST 90.0f   // no opening when the eye is nearer to her middle than this
#define STW_FRONT 0.4f      // a free view: the cut lies this share of her height before her middle (at most half the way to the eye)
#define STW_BEHIND 10.0f    // a wall blocks: the cut lies this far behind her middle, along the wall ...
#define STW_ASIDE 40.0f     // ... unless the eye is nearer than this to that plane
#define STW_FULL 0.7f       // the open middle, share of the radius; from there to the edge it closes
#define STW_SHARE 235       // of 255: how much of the middle goes (a few dots stay)
#define STW_EASE 0.2f       // the size goes this share of the way in 1/30 s
#define STW_CHEST 190.0f    // the sight tests' line
#define STW_CORNERS 24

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
static int StwPoint(const float *m, float x, float y, float z, float *o)  // o = its place in the picture (-1 .. 1, y up) and its depth; 0 = not before the eye
{
    const float p[3] = { x, y, z };
    float c[4];
    int k;
    StwXf(m, p, c);
    if (!(c[3] >= 1.0f)) return 0;
    for (k = 0; k < 3; ++k) o[k] = c[k] / c[3];
    return StwFin(o[0]) && StwFin(o[1]) && StwFin(o[2]);
}

// ---------------------------------------------------------------- how wide
typedef struct { float open; int thing; } StwSize;  // 0 = she is in plain sight .. 1 = as wide as it gets; a thing stood before her in the picture before
static void StwSizeStep(StwSize *s, int blocked, float dt)  // once a picture, by real time: the same at 30 and 180 pictures a second
{
    const float to = s->thing || blocked ? 1.0f : 0.0f;
    if (!(dt > 0.0f)) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;
    s->open += (to - s->open) * (1.0f - powf(1.0f - STW_EASE, dt * 30.0f));
    if (!(fabsf(to - s->open) >= 0.01f)) s->open = to;
    s->thing = 0;
}
static float StwWideNow(int mode, const StwSize *s) { return 1.0f + (kStwWide[mode] - 1.0f) * s->open; }

// ---------------------------------------------------------------- one picture
typedef struct { float x, y, rx, ry; } StwOval;  // in the picture's -1 .. 1, y up
typedef struct {
    StwOval o;
    float wide;
    float cut[4];  // in clip space: more than 0 is nearer than she is
} StwView;
// The cut along the wall that blocks: upright, through a point a little behind her middle. 0 = the eye looks along it.
static int StwCutWall(const float *m, const float *eye, const float *mid, const float *wall, float *cut)
{
    const float l = sqrtf(wall[0] * wall[0] + wall[2] * wall[2]);
    float pl[4] = { 0.0f, 0.0f, 0.0f, 0.0f }, away;
    double inv[16];
    if (!(l > 0.001f)) return 0;
    pl[0] = wall[0] / l, pl[2] = wall[2] / l;
    away = pl[0] * (eye[0] - mid[0]) + pl[2] * (eye[2] - mid[2]);
    if (away < 0.0f) pl[0] = -pl[0], pl[2] = -pl[2], away = -away;  // it looks at the eye
    if (!(away >= STW_ASIDE)) return 0;
    pl[3] = STW_BEHIND - pl[0] * mid[0] - pl[2] * mid[2];
    return StwInvert(m, inv) && StwClipPlane(inv, pl, cut);
}
// m = world -> clip of the camera, feet = her place, high = her height, wall = the plane that blocks (NULL: nothing does). 0 = no opening.
static int StwLookMake(const float *m, const float *eye, const float *feet, float high, float wide, const float *wall, StwView *v)
{
    const float mid[3] = { feet[0], feet[1] - 0.5f * high, feet[2] };
    const float d[3] = { eye[0] - mid[0], eye[1] - mid[1], eye[2] - mid[2] };
    const float level = sqrtf(d[0] * d[0] + d[2] * d[2]), way = sqrtf(level * level + d[1] * d[1]);
    const float up = (STW_ABOVE + STW_ABOVE_W * ((wide < 3.2f ? wide : 3.2f) - 1.0f)) * high;
    float foot[3], head[3], side[3], tip[3], front[3], s, top, bottom, least;
    if (!(way > STW_NEAREST) || !(level >= 1.0f)) return 0;
    s = STW_HALF * high * wide / level;
    if (!StwPoint(m, feet[0], feet[1], feet[2], foot) || !StwPoint(m, feet[0], feet[1] - high, feet[2], head) ||
        !StwPoint(m, mid[0] + d[2] * s, mid[1], mid[2] - d[0] * s, side)) return 0;
    v->wide = wide;
    v->o.x = 0.5f * (foot[0] + head[0]);
    v->o.rx = fabsf(side[0] - v->o.x);
    // from her feet (nearer than they are is only the floor) to above her head; seen from high above that point lies behind the eye
    bottom = foot[1];
    least = head[1] + 0.3f * (head[1] - bottom);
    top = StwPoint(m, feet[0], feet[1] - high - up, feet[2], tip) && tip[1] >= least ? tip[1] : least;
    if (top > STW_REACH) top = STW_REACH;
    if (bottom < -STW_REACH) bottom = -STW_REACH;
    v->o.y = 0.5f * (top + bottom), v->o.ry = 0.5f * fabsf(top - bottom);
    if (wall && StwCutWall(m, eye, mid, wall, v->cut)) return 1;
    s = STW_FRONT * high;
    s = (s < 0.5f * way ? s : 0.5f * way) / way;
    if (!StwPoint(m, mid[0] + d[0] * s, mid[1] + d[1] * s, mid[2] + d[2] * s, front)) return 0;
    v->cut[0] = v->cut[1] = 0.0f, v->cut[2] = 1.0f, v->cut[3] = -front[2];  // across the view: all of one depth
    return 1;
}

// ---------------------------------------------------------------- one part
// Of its box (lo xyz ., hi xyz .; m = the matrix it is drawn with) only the piece counts that lies before the eye and nearer than the cut:
// 1 = that piece reaches into the oval, the part is drawn in two halves. NULL (no box): 1. *thing is set when it stands whole before her body:
// not round the eye, not on past her, not much deeper than wide (most parts of a room reach through all of it: their boxes say nothing).
static int StwInWay(const StwView *v, const float *m, const float *box, int *thing)
{
    float c[8][4], ahead[8], near_[8], x0 = 9.0f, x1 = -9.0f, y0 = 9.0f, y1 = -9.0f, l = 1e9f, r = -1e9f, w0 = 1e9f, w1 = -1e9f, body;
    int i, bit, whole = 1;
    if (!box) return 1;
    for (i = 0; i < 8; ++i) {
        const float p[3] = { box[i & 1 ? 4 : 0], box[i & 2 ? 5 : 1], box[i & 4 ? 6 : 2] };
        StwXf(m, p, c[i]);
        ahead[i] = c[i][3] - 1.0f;
        near_[i] = v->cut[0] * c[i][0] + v->cut[1] * c[i][1] + v->cut[2] * c[i][2] + v->cut[3] * c[i][3];
        if (ahead[i] < 0.0f || near_[i] < 0.0f) whole = 0;
        l = c[i][0] < l ? c[i][0] : l, r = c[i][0] > r ? c[i][0] : r;
        w0 = c[i][3] < w0 ? c[i][3] : w0, w1 = c[i][3] > w1 ? c[i][3] : w1;
    }
    if (w1 - w0 > 1.5f * (r - l)) whole = 0;
    for (i = 0; i < 8; ++i)
        for (bit = 1; bit < 8; bit <<= 1) {  // the twelve edges, each cut to the piece that counts
            const int j = i | bit;
            const float *const side[2] = { ahead, near_ };
            float t[2] = { 0.0f, 1.0f };
            int k, gone = 0;
            if (i & bit) continue;
            for (k = 0; k < 2; ++k) {
                const float a = side[k][i], b = side[k][j];
                if (a < 0.0f && b < 0.0f) gone = 1;
                else if (a < 0.0f) { if (a / (a - b) > t[0]) t[0] = a / (a - b); }
                else if (b < 0.0f && a / (a - b) < t[1]) t[1] = a / (a - b);
            }
            if (gone || t[0] > t[1]) continue;
            for (k = 0; k < 2; ++k) {
                const float w = c[i][3] + (c[j][3] - c[i][3]) * t[k];
                const float x = (c[i][0] + (c[j][0] - c[i][0]) * t[k]) / w, y = (c[i][1] + (c[j][1] - c[i][1]) * t[k]) / w;
                x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1, y0 = y < y0 ? y : y0, y1 = y > y1 ? y : y1;
            }
        }
    if (y0 > v->o.y + v->o.ry || y1 < v->o.y - v->o.ry) return 0;
    body = 0.5f * v->o.rx / v->wide;
    if (whole && x0 < v->o.x + body && x1 > v->o.x - body && y0 < v->o.y && y1 > v->o.y) *thing = 1;
    return x0 < v->o.x + v->o.rx && x1 > v->o.x - v->o.rx;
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
