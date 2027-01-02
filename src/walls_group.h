// v3.91.2 GROUP: See Through Walls: the room's triangles in groups that come and go as one (the pure part; test\walls_group_test.c). No game memory, no device.
//
// The user: "Blocky parts of the wall still appear instead of all grouped objects fading as one like they should." So the unit of everything is a group:
//   * a thing: triangles that hang together by their edges and do not reach far (a pillar, a crate, a pipe, a railing, a flight of stairs), with what
//     stands in it, on it or under it (the legs of a table are pieces of their own in the game's mesh);
//   * a wall: upright triangles of one plane, from corner to corner, with the skins, ledges and frames that lie close to that plane. A plane is seen
//     from one side only: when it stands before her none of it can be a far wall of the place she is in. A round wall is cut where it has turned by a good part;
//   * what stands round the room or round her (a curtain, a fence, a cage) is cut into its sides, like a round wall;
//   * a floor or a ceiling: level triangles that hang together;
//   * v4.7.0 FOOT: a place to step on (level, and the game's own collision has a floor there: a storey's floor, a stair's treads, the floor of a train driver's cabin; no
//     table, no locker, no ceiling) is marked (.foot): seen from above it stays (walls_show.h). Is it only a part of a thing or a wall, it is a group of its own with that one as its .base;
//   * posters, lamps, doors and trim on a wall have that wall as their parent: they go with it (it does not go with them).
// Made once a room, in slices (GrpStep). Triangles are named by their place in the room's lists (SeeTri.id); the answer: the group of each.
#ifndef WALLS_GROUP_H
#define WALLS_GROUP_H
#include <math.h>
#include <string.h>
#include "walls_see.h"

enum { GRP_NONE, GRP_THING, GRP_WALL, GRP_FLOOR };
enum { GRP_TOUCH = 21 };             // up to here GrpStep needs the triangles in order, from here on the tree
enum { GRP_MOST = 16000 };          // groups in a room (the rest: group 0, which never goes)
#define GRP_THING_SIZE 700.0f       // so wide at most: a thing, however it is made
#define GRP_JOIN_SIZE 900.0f        // ... and with what stands in and on it
#define GRP_WALL_LONG 400.0f        // a surface so long and so high is a wall of its own; what is less belongs to a thing
#define GRP_WALL_HIGH 200.0f
#define GRP_FLOOR_WIDE 260.0f       // the same for a level one, both ways
#define GRP_NEAR 50.0f              // so close to a wall's plane: part of it
#define GRP_GAP 40.0f               // two pieces of one wall: so far apart at most
#define GRP_DEEP 140.0f             // ... and what fills a niche in it, or stands out of it
#define GRP_HANG 75.0f              // so close to it: hangs on it
#define GRP_POST 90.0f              // so thin: a post, a clamp: belongs to what it touches
#define GRP_LONG 2000.0f            // so long at most: a thing with what stands in it and touches it (a car)
#define GRP_TURN 0.82f              // cos 35: a wall bends so much at most
typedef struct { float lo[3], hi[3], mid[3], n[3], d, d0, d1, u0, u1, area, level; int kind, parent, tris, next, base, foot; float in[4]; } Group;  // n, d: its plane; d0 .. d1: along n; u0 .. u1: along the level line in it; level: area that faces up or down; base, foot: v4.7.0 FOOT
typedef struct {
    const SeeTri *tri; int nt;      // in the order of their ids
    const SeeMesh *mesh;            // the same in their tree: set before the phase GRP_TOUCH
    Group *g; int maxG;             // the answer: g[0] = the group that never goes ...
    int ng;
    unsigned short *of;             // ... and the group of each triangle
    // working space (GrpBytes), only while the groups are made
    int *vert, *hash, *pair, *uf, *own; int hashN, pairN, maxPair;
    float *acc, *ext; unsigned char *cls;
    int phase, i, turn, changed;
    int (*ray)(void *ctx, const float *seg, float *plane); void *ctx;  // v4.7.0 FOOT: the game's collision (0x561CD0; camera_sim.h CamRayFn), set behind GrpBegin; NULL: no place to step on is known
} GrpJob;

static size_t GrpHashN(int nt) { size_t h = 8192; while (h < (size_t)nt * 3) h *= 2; return h; }
static size_t GrpBytes(int nt) { return (size_t)nt * (12 + 16 + 4 + 4 + 16 + 16 + 1) + GrpHashN(nt) * 4 + 64; }
static void GrpBegin(GrpJob *j, const SeeTri *tri, int nt, Group *g, int maxG, unsigned short *of, void *mem)
{
    char *p = (char *)mem;
    memset(j, 0, sizeof *j);
    j->tri = tri, j->nt = nt, j->g = g, j->maxG = maxG < nt ? maxG : nt, j->of = of, j->hashN = (int)GrpHashN(nt), j->maxPair = 2 * nt;
    j->acc = (float *)p, p += 16 * (size_t)nt, j->ext = (float *)p, p += 16 * (size_t)nt;
    j->vert = (int *)p, p += 12 * (size_t)nt, j->pair = (int *)p, p += 16 * (size_t)nt, j->uf = (int *)p, p += 4 * (size_t)nt, j->own = (int *)p, p += 4 * (size_t)nt;
    j->hash = (int *)p, p += 4 * (size_t)j->hashN, j->cls = (unsigned char *)p;
    memset(j->hash, -1, 4 * (size_t)j->hashN);
}
// v3.109.0 WALLS: the walls and the floor of a small room, each a flat piece of its own by its edges, were things (nothing of them reaches GRP_THING_SIZE), and
// what stands on a thing is one with it: floor, walls, ceiling and furniture went as one group when the eye stood behind one of the walls, with the lantern's
// light and her shadow on it (7:11, 7:1A, 7:21: her own floor away in 63 to 78 % of the pictures). A flat piece as long and as high as a wall is a wall, one as wide both ways is a floor
#define GRP_SLAB 60.0f         // so thin at most
#define GRP_SLAB_HIGH 400.0f   // so high at least: higher than she is, no cupboard's back
#define GRP_SLAB_WIDE 450.0f   // a floor: both ways
static int GrpSlab(const Group *g)  // its n, d0 .. d1, u0 .. u1, area and level are known
{
    const float x = g->hi[0] - g->lo[0], y = g->hi[1] - g->lo[1], z = g->hi[2] - g->lo[2];
    if (g->kind != GRP_THING) return g->kind;
    if (y < GRP_SLAB && x > GRP_SLAB_WIDE && z > GRP_SLAB_WIDE && g->level > 0.6f * x * z && g->level > 0.7f * g->area) return GRP_FLOOR;
    if (y > GRP_SLAB_HIGH && fabsf(g->n[1]) < 0.1f && g->d1 - g->d0 < GRP_SLAB && g->u1 - g->u0 > GRP_WALL_LONG && g->area - g->level > 0.6f * y * (g->u1 - g->u0)) return GRP_WALL;
    return GRP_THING;
}
static int GrpRoot(int *uf, int a) { while (uf[a] != a) a = uf[a] = uf[uf[a]]; return a; }
static void GrpCorner(const SeeTri *t, int k, float *p) { int q; for (q = 0; q < 3; ++q) p[q] = t->a[q] + (k == 1 ? t->u[q] : k == 2 ? t->v[q] : 0.0f); }
static int GrpPlace(const float *p, int *q) { int k; for (k = 0; k < 3; ++k) q[k] = (int)floorf(p[k] * 4.0f + 0.5f); return (int)((unsigned)q[0] * 73856093u ^ (unsigned)q[1] * 19349663u ^ (unsigned)q[2] * 83492791u); }
static unsigned GrpMix(unsigned h) { h ^= h >> 15, h *= 0x2C1B3C6Du, h ^= h >> 12; return h; }
static void GrpWeld(GrpJob *j, int c)  // the first corner at the same place
{
    float p[3], r[3];
    int q[3], s[3];
    unsigned h;
    GrpCorner(&j->tri[c / 3], c % 3, p);
    h = GrpMix((unsigned)GrpPlace(p, q)) & (unsigned)(j->hashN - 1);
    for (; j->hash[h] >= 0; h = (h + 1) & (unsigned)(j->hashN - 1)) {
        GrpCorner(&j->tri[j->hash[h] / 3], j->hash[h] % 3, r), GrpPlace(r, s);
        if (s[0] == q[0] && s[1] == q[1] && s[2] == q[2]) { j->vert[c] = j->hash[h]; return; }
    }
    j->hash[h] = c, j->vert[c] = c;
}
static void GrpEdge(GrpJob *j, int c)  // the other triangle at this side of it
{
    int a = j->vert[c], b = j->vert[c % 3 == 2 ? c - 2 : c + 1];
    unsigned h;
    if (a == b) return;
    if (a > b) { const int t = a; a = b, b = t; }
    h = GrpMix((unsigned)a * 2654435761u ^ (unsigned)b * 40503u) & (unsigned)(j->hashN - 1);
    for (; j->hash[h] >= 0; h = (h + 1) & (unsigned)(j->hashN - 1)) {
        const int o = j->hash[h], x = j->vert[o], y = j->vert[o % 3 == 2 ? o - 2 : o + 1];
        if ((x == a && y == b) || (x == b && y == a)) {
            if (o / 3 != c / 3 && j->pairN < j->maxPair) j->pair[2 * j->pairN] = o / 3, j->pair[2 * j->pairN + 1] = c / 3, ++j->pairN;
            return;
        }
    }
    j->hash[h] = c;
}
static void GrpUp(GrpJob *j, int t, float *n, float *area)  // its own normal, one way round (the game's triangles are drawn from both sides)
{
    const SeeTri *const q = &j->tri[t];
    float l;
    int k;
    SeeNormal(q, n), l = sqrtf(SeeDot(n, n)), *area = 0.5f * l;
    for (k = 0; k < 3; ++k) n[k] = l > 1e-6f ? n[k] / l : 0.0f;
}
static int GrpJoin(GrpJob *j, int a, int b, float least)  // two surfaces with nearly the same direction become one
{
    float *x, *y, l, m, d;
    int k;
    a = GrpRoot(j->uf, a), b = GrpRoot(j->uf, b);
    if (a == b) return 0;
    x = j->acc + 4 * a, y = j->acc + 4 * b;
    l = sqrtf(SeeDot(x, x)), m = sqrtf(SeeDot(y, y)), d = SeeDot(x, y);
    if (l > 1e-6f && m > 1e-6f && fabsf(d) < least * l * m) return 0;
    if (x[3] < y[3]) { float *const t = x; const int s = a; x = y, y = t, a = b, b = s; }
    for (k = 0; k < 3; ++k) x[k] += d < 0.0f ? -y[k] : y[k];
    x[3] += y[3], j->uf[b] = a;
    return 1;
}
static void GrpBox(float *e, float x, float y) { if (x < e[0]) e[0] = x; if (x > e[1]) e[1] = x; if (y < e[2]) e[2] = y; if (y > e[3]) e[3] = y; }
static void GrpAlong(const float *n, float *u) { const float l = sqrtf(n[0] * n[0] + n[2] * n[2]); u[0] = l > 1e-6f ? -n[2] / l : 1.0f, u[1] = l > 1e-6f ? n[0] / l : 0.0f; }  // the level line in a wall
static int GrpHugs(const GrpJob *j, int t, int root)  // this triangle lies close to that surface's plane
{
    const float *const a = j->acc + 4 * root;
    const float l = sqrtf(SeeDot(a, a));
    int k;
    if (!(l > 1e-6f)) return 0;
    for (k = 0; k < 3; ++k) {
        float p[3], r[3];
        GrpCorner(&j->tri[t], k, p), GrpCorner(&j->tri[root], 0, r);
        if (!(fabsf(a[0] * (p[0] - r[0]) + a[1] * (p[1] - r[1]) + a[2] * (p[2] - r[2])) < GRP_NEAR * l)) return 0;
    }
    return 1;
}
static void GrpLink(Group *g, int a, int b)  // b becomes a's (kind GRP_NONE, parent a)
{
    int k;
    for (k = 0; k < 3; ++k) g[a].lo[k] = g[b].lo[k] < g[a].lo[k] ? g[b].lo[k] : g[a].lo[k], g[a].hi[k] = g[b].hi[k] > g[a].hi[k] ? g[b].hi[k] : g[a].hi[k];
    g[a].area += g[b].area, g[a].level += g[b].level, g[a].tris += g[b].tris, g[b].kind = GRP_NONE, g[b].parent = a;
}
static int GrpNow(Group *g, int a)  // the group it is a piece of now
{
    int r = a;
    while (g[r].kind == GRP_NONE && g[r].parent) r = g[r].parent;
    while (a != r) { const int up = g[a].parent; g[a].parent = r, a = up; }
    return r;
}
static float GrpOver(float a, float b, float c, float d) { return (b < d ? b : d) - (a > c ? a : c); }  // how far a .. b and c .. d lie over each other (less than 0: apart)
static float GrpAt(const Group *g, const float *p) { return SeeDot(g->n, p); }
static void GrpSpan(const Group *g, const float *n, float *a, float *b)  // the box of g along n
{
    float m = 0.0f, h = 0.0f;
    int k;
    for (k = 0; k < 3; ++k) m += 0.5f * (g->lo[k] + g->hi[k]) * n[k], h += 0.5f * (g->hi[k] - g->lo[k]) * fabsf(n[k]);
    *a = m - h, *b = m + h;
}
// two surfaces are pieces of one wall: the same plane, more or less, and side by side or over each other
static int GrpSameWall(const Group *a, const Group *b)
{
    const float c = SeeDot(a->n, b->n), s = c < 0.0f ? -1.0f : 1.0f;
    const Group *const m = a->area < b->area ? a : b;
    const float mid[3] = { 0.5f * (m->lo[0] + m->hi[0]), 0.5f * (m->lo[1] + m->hi[1]), 0.5f * (m->lo[2] + m->hi[2]) };
    float u[2], q0, q1, off, w, h;
    if (fabsf(c) < 0.985f) return 0;
    off = fabsf((a->d - GrpAt(a, mid)) - s * (b->d - GrpAt(b, mid)));  // (a slight turn: at the middle of the smaller one)
    if (off > GRP_DEEP) return 0;
    GrpAlong(a->n, u);
    {
        const float n[3] = { u[0], 0.0f, u[1] };
        GrpSpan(b, n, &q0, &q1);
        if (fabsf(c) > 0.9999f) q0 = s > 0.0f ? b->u0 : -b->u1, q1 = s > 0.0f ? b->u1 : -b->u0;
    }
    w = GrpOver(a->u0, a->u1, q0, q1), h = GrpOver(a->lo[1], a->hi[1], b->lo[1], b->hi[1]);
    if (off <= GRP_NEAR) return w > -GRP_GAP && h > -GRP_GAP;
    return w > 0.7f * (q1 - q0 < a->u1 - a->u0 ? q1 - q0 : a->u1 - a->u0) && h > 0.7f * (m->hi[1] - m->lo[1]);
}
static int GrpOnWall(const Group *w, const Group *b)  // b hangs on this wall (or lies on this floor)
{
    const float c = SeeDot(w->n, b->n), s = c < 0.0f ? -1.0f : 1.0f;
    float x0, x1, n[3] = { 0 }, u[2];
    if (!(b->area < 0.5f * w->area)) return 0;
    if (fabsf(c) > 0.98f) x0 = s > 0.0f ? b->d0 : -b->d1, x1 = s > 0.0f ? b->d1 : -b->d0;
    else GrpSpan(b, w->n, &x0, &x1);
    {
        const float far_ = x1 - x0 < 40.0f ? GRP_DEEP : GRP_HANG;  // (a flat thing: also over the niches of a wall that has some)
        if (x0 < w->d - far_ || x1 > w->d + far_) return 0;
    }
    if (w->kind == GRP_FLOOR) return x1 - x0 < 30.0f && x0 > w->d - 30.0f && x1 < w->d + 30.0f && GrpOver(w->lo[0], w->hi[0], b->lo[0], b->hi[0]) > 0.0f && GrpOver(w->lo[2], w->hi[2], b->lo[2], b->hi[2]) > 0.0f;
    if (GrpOver(w->lo[1] - GRP_GAP, w->hi[1] + GRP_GAP, b->lo[1], b->hi[1]) < 0.9f * (b->hi[1] - b->lo[1])) return 0;
    GrpAlong(w->n, u), n[0] = u[0], n[2] = u[1], GrpSpan(b, n, &x0, &x1);
    return GrpOver(w->u0 - GRP_GAP, w->u1 + GRP_GAP, x0, x1) >= 0.7f * (x1 - x0);
}
static int GrpLevel(const Group *g) { return g->hi[1] - g->lo[1] < 90.0f && g->level > 0.55f * g->area && g->hi[0] - g->lo[0] > 60.0f && g->hi[2] - g->lo[2] > 60.0f; }  // a tread, a plank, a grate
static int GrpFlight(const Group *a, const Group *b)  // two treads of one stair
{
    const float ax = a->hi[0] - a->lo[0], az = a->hi[2] - a->lo[2], bx = b->hi[0] - b->lo[0], bz = b->hi[2] - b->lo[2], y = a->hi[1] - b->hi[1];
    if (!GrpLevel(a) || !GrpLevel(b) || fabsf(ax - bx) > 0.3f * (ax + bx) || fabsf(az - bz) > 0.3f * (az + bz) || fabsf(y) < 4.0f || fabsf(y) > 80.0f) return 0;
    return GrpOver(a->lo[0], a->hi[0], b->lo[0], b->hi[0]) > -30.0f && GrpOver(a->lo[2], a->hi[2], b->lo[2], b->hi[2]) > -30.0f;
}
static int GrpInside(const Group *a, const Group *b, float most)  // the smaller one stands in, on or under the larger one; so large at most
{
    const float ax = a->hi[0] - a->lo[0], az = a->hi[2] - a->lo[2], bx = b->hi[0] - b->lo[0], bz = b->hi[2] - b->lo[2];
    const Group *const s = ax * az < bx * bz ? a : b, *const l = s == a ? b : a;
    const float w = s->hi[0] - s->lo[0] + 1.0f, d = s->hi[2] - s->lo[2] + 1.0f;
    float x, z;
    int k;
    for (k = 0; k < 3; k += 2)
        if ((a->hi[k] > b->hi[k] ? a->hi[k] : b->hi[k]) - (a->lo[k] < b->lo[k] ? a->lo[k] : b->lo[k]) > most) return 0;
    if (GrpOver(a->lo[1], a->hi[1], b->lo[1], b->hi[1]) < -8.0f) return 0;
    x = GrpOver(l->lo[0] - 8.0f, l->hi[0] + 8.0f, s->lo[0], s->hi[0]) + 1.0f, z = GrpOver(l->lo[2] - 8.0f, l->hi[2] + 8.0f, s->lo[2], s->hi[2]) + 1.0f;
    return x > 0.0f && z > 0.0f && x * z > 0.75f * w * d;
}
// does a triangle reach into a box (the thirteen directions)
static int GrpTriBox(const SeeTri *t, const float *lo, const float *hi)
{
    float v[3][3], h[3], n[3], r, d;
    int i, k, q;
    for (k = 0; k < 3; ++k) {
        const float m = 0.5f * (lo[k] + hi[k]);
        h[k] = 0.5f * (hi[k] - lo[k]), v[0][k] = t->a[k] - m, v[1][k] = v[0][k] + t->u[k], v[2][k] = v[0][k] + t->v[k];
        if ((v[0][k] > h[k] && v[1][k] > h[k] && v[2][k] > h[k]) || (v[0][k] < -h[k] && v[1][k] < -h[k] && v[2][k] < -h[k])) return 0;
    }
    SeeNormal(t, n), d = SeeDot(n, v[0]), r = h[0] * fabsf(n[0]) + h[1] * fabsf(n[1]) + h[2] * fabsf(n[2]);
    if (fabsf(d) > r) return 0;
    for (i = 0; i < 3; ++i)
        for (k = 0; k < 3; ++k) {
            const float *const a = v[i], *const b = v[(i + 1) % 3];
            const int x = (k + 1) % 3, y = (k + 2) % 3;
            const float ex = b[x] - a[x], ey = b[y] - a[y];
            float p0 = 1e30f, p1 = -1e30f;
            for (q = 0; q < 3; ++q) { const float p = ex * v[q][y] - ey * v[q][x]; p0 = p < p0 ? p : p0, p1 = p > p1 ? p : p1; }
            r = h[y] * fabsf(ex) + h[x] * fabsf(ey);
            if (p0 > r || p1 < -r) return 0;
        }
    return 1;
}
// a thing takes in what it touches: a post, a clamp; or what stands in it
static int GrpTouch(GrpJob *j, const SeeMesh *m, int g0)
{
    int stack[SEE_STACK], top = 0, k, a = GrpNow(j->g, g0), looked = 1;
    const Group *const s = &j->g[a];
    float lo[3], hi[3];
    int thin;
    if (s->kind != GRP_THING || s->parent || m->nn < 1) return 1;
    thin = s->hi[0] - s->lo[0] < GRP_POST && s->hi[2] - s->lo[2] < GRP_POST;
    if (s->hi[0] - s->lo[0] > GRP_JOIN_SIZE || s->hi[2] - s->lo[2] > GRP_JOIN_SIZE || GrpLevel(s)) return 1;
    for (k = 0; k < 3; ++k) lo[k] = s->lo[k] - 6.0f, hi[k] = s->hi[k] + 6.0f;
    stack[top++] = 0;
    while (top && looked < 3000) {
        const SeeNode *const n = &m->node[stack[--top]];
        int i;
        ++looked;
        if (n->lo[0] > hi[0] || n->hi[0] < lo[0] || n->lo[1] > hi[1] || n->hi[1] < lo[1] || n->lo[2] > hi[2] || n->hi[2] < lo[2]) continue;
        if (!n->n) { if (top + 2 <= SEE_STACK) stack[top++] = n->at, stack[top++] = n->at + 1; continue; }
        for (i = n->at; i < n->at + n->n; ++i) {
            int b = GrpNow(j->g, j->of[m->tri[i].id]);
            const Group *const o = &j->g[b];
            if (b == a || o->kind != GRP_THING || o->parent || GrpLevel(o)) continue;
            looked += 2;
            if (!thin && !GrpInside(&j->g[a], o, GRP_LONG)) continue;
            if (!GrpTriBox(&m->tri[i], lo, hi)) continue;
            GrpLink(j->g, b, a), a = b;
        }
    }
    return looked;
}
// ---- what stands round the room, or round her
// A curtain, a fence, a cage: one object by its edges, but it has a far side. An upright thing so wide that one can stand in it, open in the middle (no lid,
// no floor of its own: a car, a crate, a platform have one) and with something on opposite sides is cut into its sides, where it has turned by about 35
// degrees (in plan, over the pleats). Group.next leads round its sides; Group.in is the place inside. walls_show.h: from outside it is one object still.
#define GRP_RING_WIDE 450.0f  // (v3.109.0 WALLS: 500 until then: the room 7:21 is 499 wide)
#define GRP_RING_HIGH 200.0f
enum { GRP_CELLS = 16, GRP_CELLN = GRP_CELLS * GRP_CELLS, GRP_SIDES = 12, GRP_RINGMOST = 48 };
typedef struct { float cell[GRP_CELLN][6]; float all, near_[4], middle; int g; } GrpRing;  // cell: the upright area there and its moments (a, x, z, xx, xz, zz); all; by the sides x0 x1 z0 z1; level area in the middle
static int GrpRingN(const GrpJob *j) { const int n = (int)((size_t)j->hashN * 4 / sizeof(GrpRing)); return n < GRP_RINGMOST ? n : GRP_RINGMOST; }  // (they lie where the hash was)
static int GrpCell(const Group *g, const float *p)
{
    int x = (int)((p[0] - g->lo[0]) / (g->hi[0] - g->lo[0] + 0.1f) * GRP_CELLS), z = (int)((p[2] - g->lo[2]) / (g->hi[2] - g->lo[2] + 0.1f) * GRP_CELLS);
    x = x < 0 ? 0 : x < GRP_CELLS ? x : GRP_CELLS - 1, z = z < 0 ? 0 : z < GRP_CELLS ? z : GRP_CELLS - 1;
    return z * GRP_CELLS + x;
}
static void GrpMid(const SeeTri *t, float *p) { int k; for (k = 0; k < 3; ++k) p[k] = t->a[k] + (t->u[k] + t->v[k]) / 3.0f; }
static int GrpRingAdd(const Group *g, GrpRing *r, const SeeTri *t)  // one triangle, by points spread over it; how many
{
    const float sx = (g->hi[0] - g->lo[0]) / GRP_CELLS, sz = (g->hi[2] - g->lo[2]) / GRP_CELLS, step = sx < sz ? sx : sz;
    float n[3], w[3], l, a;
    int i, k, m, q;
    for (k = 0; k < 3; ++k) w[k] = t->v[k] - t->u[k];
    SeeNormal(t, n), a = sqrtf(SeeDot(n, n));
    if (!(a > 1e-6f)) return 1;
    l = SeeDot(t->u, t->u), l = l > SeeDot(t->v, t->v) ? l : SeeDot(t->v, t->v), l = sqrtf(l > SeeDot(w, w) ? l : SeeDot(w, w));
    m = 1 + (int)(l / step), m = m > 12 ? 12 : m;
    q = fabsf(n[1]) > 0.7f * a, a *= 0.5f / (float)(m * m);
    for (i = 0; i < m; ++i)
        for (k = 0; k < 2 * (m - i) - 1; ++k) {  // (the middles of m x m equal pieces)
            const float e = ((float)i + (k & 1 ? 2.0f : 1.0f) / 3.0f) / (float)m, f = ((float)(k >> 1) + (k & 1 ? 2.0f : 1.0f) / 3.0f) / (float)m;
            const float p[3] = { t->a[0] + t->u[0] * e + t->v[0] * f, 0.0f, t->a[2] + t->u[2] * e + t->v[2] * f };
            const float x = p[0] - g->lo[0], z = p[2] - g->lo[2], fx = x / (g->hi[0] - g->lo[0]), fz = z / (g->hi[2] - g->lo[2]);
            if (q) { if (fx > 0.25f && fx < 0.75f && fz > 0.25f && fz < 0.75f) r->middle += a; continue; }
            {
                float *const c = r->cell[GrpCell(g, p)];
                c[0] += a, c[1] += a * x, c[2] += a * z, c[3] += a * x * x, c[4] += a * x * z, c[5] += a * z * z;
            }
            r->all += a;
            if (fx < 0.15f) r->near_[0] += a;
            if (fx > 0.85f) r->near_[1] += a;
            if (fz < 0.15f) r->near_[2] += a;
            if (fz > 0.85f) r->near_[3] += a;
        }
    return m * m;
}
static int GrpRingIs(const Group *g, const GrpRing *r)
{
    const float x = g->hi[0] - g->lo[0], z = g->hi[2] - g->lo[2], most = 0.08f * r->all;
    float edge = 0.0f;
    int i;
    if (!(r->all > 0.0f) || r->middle > 0.15f * 0.25f * x * z) return 0;
    if (!(r->near_[0] > most && r->near_[1] > most) && !(r->near_[2] > most && r->near_[3] > most)) return 0;
    for (i = 0; i < GRP_CELLN; ++i) {  // little in the middle
        const int a = i % GRP_CELLS, b = i / GRP_CELLS;
        if (a >= 4 && a < 12 && b >= 4 && b < 12) edge += r->cell[i][0];
    }
    return edge < 0.15f * r->all;
}
// The sides: side[] by cell (-1: nothing there); how many
static int GrpRingCut(const GrpRing *r, signed char *side)
{
    float dir[GRP_CELLN][3], sum[GRP_CELLN][3];  // cos 2a, sin 2a of the line that the neighbourhood makes, and how much of a line it is
    short of[GRP_CELLN], stack[GRP_CELLN], name[GRP_CELLN];
    int i, k, n = 0, left;
    for (i = 0; i < GRP_CELLN; ++i) {
        float m[6] = { 0 }, xx, xz, zz, l;
        int a, b;
        of[i] = -1;
        if (!(r->cell[i][0] > 1e-4f * r->all)) { of[i] = -2; continue; }
        for (b = i / GRP_CELLS - 1; b <= i / GRP_CELLS + 1; ++b) for (a = i % GRP_CELLS - 1; a <= i % GRP_CELLS + 1; ++a)
            if (a >= 0 && b >= 0 && a < GRP_CELLS && b < GRP_CELLS) for (k = 0; k < 6; ++k) m[k] += r->cell[b * GRP_CELLS + a][k];
        xx = m[3] / m[0] - m[1] / m[0] * (m[1] / m[0]), xz = m[4] / m[0] - m[1] / m[0] * (m[2] / m[0]), zz = m[5] / m[0] - m[2] / m[0] * (m[2] / m[0]);
        l = sqrtf((xx - zz) * (xx - zz) + 4.0f * xz * xz);
        dir[i][0] = l > 1e-6f ? (xx - zz) / l : 1.0f, dir[i][1] = l > 1e-6f ? 2.0f * xz / l : 0.0f, dir[i][2] = floorf(16.0f * l / (xx + zz + 1e-6f) + 0.5f);
    }
    for (;;) {
        int top = 0, best = -1;
        for (i = 0; i < GRP_CELLN; ++i) if (of[i] == -1 && (best < 0 || dir[i][2] > dir[best][2])) best = i;
        if (best < 0) break;
        sum[n][0] = dir[best][0] * r->cell[best][0], sum[n][1] = dir[best][1] * r->cell[best][0], sum[n][2] = r->cell[best][0], of[best] = (short)n, stack[top++] = (short)best;
        while (top) {
            const int c = stack[--top];
            int a, b;
            for (b = c / GRP_CELLS - 1; b <= c / GRP_CELLS + 1; ++b) for (a = c % GRP_CELLS - 1; a <= c % GRP_CELLS + 1; ++a) {
                const int o = b * GRP_CELLS + a;
                float l;
                if (a < 0 || b < 0 || a >= GRP_CELLS || b >= GRP_CELLS || of[o] != -1) continue;
                l = sqrtf(sum[n][0] * sum[n][0] + sum[n][1] * sum[n][1]);
                if (dir[o][0] * sum[n][0] + dir[o][1] * sum[n][1] < 0.342f * l) continue;  // (cos of twice 35 degrees)
                of[o] = (short)n, stack[top++] = (short)o;
                sum[n][0] += dir[o][0] * r->cell[o][0], sum[n][1] += dir[o][1] * r->cell[o][0], sum[n][2] += r->cell[o][0];
            }
        }
        ++n;
    }
    for (left = n; left > 1;) {  // a small one goes to the one beside it (else to the nearest)
        int s = -1, to = -1;
        float d = 1e30f;
        for (i = 0; i < n; ++i) if (sum[i][2] > 0.0f && (s < 0 || sum[i][2] < sum[s][2])) s = i;
        if (sum[s][2] > 0.06f * r->all && left <= GRP_SIDES) break;
        for (i = 0; i < GRP_CELLN; ++i) if (of[i] == s) for (k = 0; k < GRP_CELLN; ++k) if (of[k] >= 0 && of[k] != s) {
            const float x = (float)(i % GRP_CELLS - k % GRP_CELLS), z = (float)(i / GRP_CELLS - k / GRP_CELLS), q = x * x + z * z - sum[of[k]][2] / r->all;
            if (q < d) d = q, to = of[k];
        }
        if (to < 0) break;
        for (i = 0; i < GRP_CELLN; ++i) if (of[i] == s) of[i] = (short)to;
        sum[to][2] += sum[s][2], sum[s][2] = 0.0f, --left;
    }
    for (i = k = 0; i < n; ++i) name[i] = sum[i][2] > 0.0f ? (short)k++ : -1;
    for (i = 0; i < GRP_CELLN; ++i) side[i] = of[i] < 0 ? -1 : (signed char)name[of[i]];
    for (i = 0; i < GRP_CELLN; ++i) if (of[i] < 0) {  // (what is level only: with the nearest)
        int d = 1 << 30;
        for (k = 0; k < GRP_CELLN; ++k) if (of[k] >= 0) { const int x = i % GRP_CELLS - k % GRP_CELLS, z = i / GRP_CELLS - k / GRP_CELLS; if (x * x + z * z < d) d = x * x + z * z, side[i] = (signed char)name[of[k]]; }
    }
    return left;
}
static void GrpRingMake(GrpJob *j, GrpRing *r)  // its sides get groups of their own; r->cell[0 ..] holds them by cell from now on, r->g 0: it stays whole
{
    signed char side[GRP_CELLN];
    int id[GRP_SIDES], i, k, n;
    Group *const g = &j->g[r->g];
    if (!GrpRingIs(g, r) || (n = GrpRingCut(r, side)) < 2 || n > GRP_SIDES || j->ng + n > j->maxG) { r->g = 0; return; }
    g->in[0] = g->lo[0], g->in[1] = g->lo[2], g->in[2] = g->hi[0], g->in[3] = g->hi[2];
    for (i = 0; i < n; ++i) {
        id[i] = i ? j->ng++ : r->g;
        if (i) j->g[id[i]] = *g;
        j->g[id[i]].tris = 0;
    }
    for (i = 0; i < n; ++i) j->g[id[i]].next = id[(i + 1) % n];
    r->all = g->lo[0], r->middle = g->lo[2], r->near_[0] = g->hi[0], r->near_[1] = g->hi[2];  // (its box, for the cells)
    for (i = 0; i < GRP_CELLN; ++i) r->cell[i][0] = (float)id[side[i]];
    for (i = 0; i < n; ++i) for (k = 0; k < 3; ++k) j->g[id[i]].lo[k] = 1e30f, j->g[id[i]].hi[k] = -1e30f;
}
static void GrpRingGive(GrpJob *j, const GrpRing *r, const SeeTri *t)
{
    Group box;
    float p[3];
    int k, q;
    box.lo[0] = r->all, box.lo[2] = r->middle, box.hi[0] = r->near_[0], box.hi[2] = r->near_[1];
    GrpMid(t, p);
    {
        const int id = (int)r->cell[GrpCell(&box, p)][0];
        Group *const g = &j->g[id];
        j->of[t->id] = (unsigned short)id, ++g->tris;
        for (q = 0; q < 3; ++q) for (GrpCorner(t, q, p), k = 0; k < 3; ++k) g->lo[k] = p[k] < g->lo[k] ? p[k] : g->lo[k], g->hi[k] = p[k] > g->hi[k] ? p[k] : g->hi[k];
    }
}
// v4.7.0 FOOT: the places to step on
#define GRP_FOOT_NEAR 25.0f     // so close to it lies the game's floor
#define GRP_FOOT_FLAT 0.7f      // ... and so level it is (the slope that she walks on a stair)
#define GRP_FOOT_SHARE 0.3f     // so much of a group: all of it is one (a flight of steps with its risers) ...
#define GRP_FOOT_AREA 9000.0f   // ... less: so much of it, within one storey, is a group of its own
#define GRP_FOOT_STOREY 150.0f
#define GRP_FOOT_UNDER 130.0f   // the same thing so close over it: the underside of a flat box that lies there
enum { GRP_RAYS = 1500 };       // lines asked in one step
typedef struct { int g, to, y; float area; } GrpPlate;  // (they lie where the hash was)
static int GrpFootAt(const GrpJob *j, const float *p)
{
    const float s[8] = { p[0], p[1] - 30.0f, p[2], 1.0f, p[0], p[1] + 30.0f, p[2], 1.0f };
    float q[4] = { 0 };
    return j->ray(j->ctx, s, q) && fabsf(q[1]) >= GRP_FOOT_FLAT && fabsf(q[0] * p[0] + q[1] * p[1] + q[2] * p[2] + q[3]) < GRP_FOOT_NEAR * fabsf(q[1]);
}
static float GrpFoot(const GrpJob *j, const SeeTri *t, float *area, int *rays)  // how much of this triangle is a place to step on: 0 .. 1
{
    static const float kAt[4][3] = { { 0.334f, 0.333f, 0.333f }, { 0.8f, 0.1f, 0.1f }, { 0.1f, 0.8f, 0.1f }, { 0.1f, 0.1f, 0.8f } };
    float n[3], c[3][3], p[3], l;
    int i, k, hit = 0;
    SeeNormal(t, n), l = sqrtf(SeeDot(n, n)), *area = 0.5f * l;
    if (!(l > 1e-6f) || fabsf(n[1]) < 0.9f * l) return 0.0f;
    for (k = 0; k < 3; ++k) GrpCorner(t, k, c[k]);
    for (i = 0; i < 4; ++i) {
        for (k = 0; k < 3; ++k) p[k] = kAt[i][0] * c[0][k] + kAt[i][1] * c[1][k] + kAt[i][2] * c[2][k];
        ++*rays;
        if (GrpFootAt(j, p)) {
            static const float kUp[3] = { 0.0f, -1.0f, 0.0f };
            float at;
            const int o = SeeRay(j->mesh, p, kUp, 3.0f, GRP_FOOT_UNDER, 0, &at);
            hit += o < 0 || j->of[j->mesh->tri[o].id] != j->of[t->id];
        }
    }
    return 0.25f * (float)hit;
}
static GrpPlate *GrpPlateOf(GrpJob *j, const SeeTri *t, int make)  // this triangle's place; NULL: none of its own
{
    GrpPlate *const q = (GrpPlate *)j->hash;
    const int n = (int)((size_t)j->hashN * 4 / sizeof *q), g = j->of[t->id];
    float m[3];
    int h, y;
    if (!g || !j->cls[t->id] || j->g[g].base || j->g[g].foot) return NULL;
    GrpMid(t, m), y = (int)floorf(m[1] / GRP_FOOT_STOREY);
    for (h = (int)(GrpMix((unsigned)g * 73856093u ^ (unsigned)y * 19349663u) % (unsigned)n); q[h].g; h = h + 1 < n ? h + 1 : 0) if (q[h].g == g && q[h].y == y) return &q[h];
    if (!make || j->turn >= n - n / 4) return NULL;
    q[h].g = g, q[h].y = y, ++j->turn;
    return &q[h];
}
static void GrpPlateGroup(GrpJob *j, GrpPlate *q)
{
    Group *g;
    int k;
    if (!q->g || q->area < GRP_FOOT_AREA || j->ng >= j->maxG) return;
    g = &j->g[q->to = j->ng++], memset(g, 0, sizeof *g);
    g->kind = GRP_FLOOR, g->foot = 1, g->base = q->g, g->parent = j->g[q->g].parent ? j->g[q->g].parent : q->g;  // (.parent: what it is drawn beside)
    g->n[1] = 1.0f, g->area = g->level = q->area;
    for (k = 0; k < 3; ++k) g->lo[k] = 1e30f, g->hi[k] = -1e30f;
}
static void GrpPlateGive(GrpJob *j, const SeeTri *t)
{
    const GrpPlate *const q = GrpPlateOf(j, t, 0);
    Group *g;
    float p[3];
    int k, c;
    if (!q || !q->to) return;
    g = &j->g[q->to], --j->g[q->g].tris, ++g->tris, j->of[t->id] = (unsigned short)q->to;
    for (c = 0; c < 3; ++c) for (GrpCorner(t, c, p), k = 0; k < 3; ++k) g->lo[k] = p[k] < g->lo[k] ? p[k] : g->lo[k], g->hi[k] = p[k] > g->hi[k] ? p[k] : g->hi[k];
    g->d = g->d0 = g->d1 = 0.5f * (g->lo[1] + g->hi[1]);
}
// A slice of the work. 0 = done: g[1 .. ng - 1] and of[] hold
static int GrpStep(GrpJob *j)
{
    enum { SLICE = 2048 };
    int from = j->i;
    int i, k, end;
#define GRP_LOOP(total) for (end = from + SLICE < (total) ? from + SLICE : (total), i = from; i < end; ++i)
#define GRP_NEXT(total) { j->i = end; if (end >= (total)) j->i = 0, ++j->phase; return 1; }
    switch (j->phase) {
    case 0:
        GRP_LOOP(3 * j->nt) GrpWeld(j, i);
        GRP_NEXT(3 * j->nt)
    case 1:
        if (!from) memset(j->hash, -1, 4 * (size_t)j->hashN);
        GRP_LOOP(3 * j->nt) GrpEdge(j, i);
        GRP_NEXT(3 * j->nt)
    case 2:
        GRP_LOOP(j->nt) {
            float n[3], *const a = j->acc + 4 * i, *const e = j->ext + 4 * i, ar;
            GrpUp(j, i, n, &ar), j->uf[i] = i;
            j->cls[i] = fabsf(n[1]) > 0.7f ? 1 : 0;  // (1: level)
            for (k = 0; k < 3; ++k) a[k] = n[k] * ar;
            a[3] = ar, e[0] = e[2] = 1e30f, e[1] = e[3] = -1e30f;
            for (k = 0; k < 3; ++k) { float p[3]; GrpCorner(&j->tri[i], k, p), GrpBox(e, p[0], p[2]); }
        }
        GRP_NEXT(j->nt)
    case 3:  // what hangs together at all
        GRP_LOOP(j->pairN) {
            const int a = GrpRoot(j->uf, j->pair[2 * i]), b = GrpRoot(j->uf, j->pair[2 * i + 1]);
            if (a != b) j->uf[b] = a, GrpBox(j->ext + 4 * a, j->ext[4 * b], j->ext[4 * b + 2]), GrpBox(j->ext + 4 * a, j->ext[4 * b + 1], j->ext[4 * b + 3]);
        }
        GRP_NEXT(j->pairN)
    case 4:  // small as a whole: a thing (cls bit 2)
        GRP_LOOP(j->nt) {
            const float *const e = j->ext + 4 * (j->own[i] = GrpRoot(j->uf, i));
            if (e[1] - e[0] <= GRP_THING_SIZE && e[3] - e[2] <= GRP_THING_SIZE) j->cls[i] |= 2;
        }
        GRP_NEXT(j->nt)
    case 5:
        GRP_LOOP(j->nt) {
            j->uf[i] = j->cls[i] & 2 ? j->own[i] : i;
            j->ext[4 * i] = j->ext[4 * i + 2] = 1e30f, j->ext[4 * i + 1] = j->ext[4 * i + 3] = -1e30f;
        }
        GRP_NEXT(j->nt)
    case 6: case 7:  // the surfaces of the rest: first what is flat, then what bends a little
        GRP_LOOP(j->pairN) {
            const int a = j->pair[2 * i], b = j->pair[2 * i + 1];
            if (!(j->cls[a] & 2) && j->cls[a] == j->cls[b]) {
                float n[3], m[3], q;
                GrpUp(j, a, n, &q), GrpUp(j, b, m, &q);
                if (fabsf(SeeDot(n, m)) > (j->phase == 6 ? 0.99f : 0.85f)) GrpJoin(j, a, b, j->phase == 6 ? 0.97f : j->cls[a] & 1 ? 0.7f : GRP_TURN);
            }
        }
        GRP_NEXT(j->pairN)
    case 8:
        GRP_LOOP(j->nt) if (!(j->cls[i] & 2)) {
            const int r = j->own[i] = GrpRoot(j->uf, i);
            float u[2], p[3];
            GrpAlong(j->acc + 4 * r, u);
            for (k = 0; k < 3; ++k) {
                GrpCorner(&j->tri[i], k, p);
                if (j->cls[i] & 1) GrpBox(j->ext + 4 * r, p[0], p[2]);
                else GrpBox(j->ext + 4 * r, p[0] * u[0] + p[2] * u[1], p[1]);
            }
        }
        GRP_NEXT(j->nt)
    case 9:  // large enough for a wall or a floor of its own (cls bit 4)
        GRP_LOOP(j->nt) if (!(j->cls[i] & 2)) {
            const float *const e = j->ext + 4 * j->own[i], w = e[1] - e[0], h = e[3] - e[2], ar = j->acc[4 * j->own[i] + 3];
            if (j->cls[i] & 1 ? w > GRP_FLOOR_WIDE && h > GRP_FLOOR_WIDE && ar > 0.25f * w * h : w > GRP_WALL_LONG && h > GRP_WALL_HIGH && ar > 0.2f * w * h) j->cls[i] |= 4;
        }
        GRP_NEXT(j->nt)
    case 10:
        GRP_LOOP(j->nt) if (!(j->cls[i] & 6)) j->own[i] = -1;
        j->turn = 0;
        GRP_NEXT(j->nt)
    case 11:  // ledges, frames and reveals close to a surface join it, from its edges on
        if (!from) j->changed = 0;
        GRP_LOOP(j->pairN) {
            int a = j->pair[2 * i], b = j->pair[2 * i + 1];
            if ((j->own[a] < 0) == (j->own[b] < 0)) continue;
            if (j->own[a] < 0) k = a, a = b, b = k;
            if (!(j->cls[a] & 2) && GrpHugs(j, b, j->own[a])) j->own[b] = j->own[a], ++j->changed;
        }
        if (end >= j->pairN && j->changed && ++j->turn < 12) { j->i = 0; return 1; }
        GRP_NEXT(j->pairN)
    case 12:
        GRP_LOOP(j->nt) j->uf[i] = j->own[i] < 0 ? i : j->own[i];
        GRP_NEXT(j->nt)
    case 13:  // what is left hangs together as things
        GRP_LOOP(j->pairN) {
            const int a = j->pair[2 * i], b = j->pair[2 * i + 1];
            if (j->own[a] < 0 && j->own[b] < 0) {
                const int x = GrpRoot(j->uf, a), y = GrpRoot(j->uf, b);
                if (x != y) j->uf[y] = x;
            }
        }
        GRP_NEXT(j->pairN)
    case 14:  // numbered
        if (!from) memset(&j->g[0], 0, sizeof j->g[0]), j->ng = 1, memset(j->own, 0, 4 * (size_t)j->nt);
        GRP_LOOP(j->nt) {
            const int r = GrpRoot(j->uf, i);
            if (!j->own[r]) {
                if (j->ng >= j->maxG) { j->of[i] = 0; continue; }
                {
                    Group *const g = &j->g[j->own[r] = j->ng++];
                    memset(g, 0, sizeof *g), g->kind = j->cls[r] & 4 ? j->cls[r] & 1 ? GRP_FLOOR : GRP_WALL : GRP_THING;
                    for (k = 0; k < 3; ++k) g->lo[k] = 1e30f, g->hi[k] = -1e30f;
                }
            }
            {
                Group *const g = &j->g[j->of[i] = (unsigned short)j->own[r]];
                float n[3], ar, p[3];
                int q;
                GrpUp(j, i, n, &ar);
                for (q = 0; q < 3; ++q) for (GrpCorner(&j->tri[i], q, p), k = 0; k < 3; ++k) g->lo[k] = p[k] < g->lo[k] ? p[k] : g->lo[k], g->hi[k] = p[k] > g->hi[k] ? p[k] : g->hi[k];
                if (SeeDot(n, g->n) < 0.0f) ar = -ar;
                for (k = 0; k < 3; ++k) g->n[k] += ar * n[k];
                g->area += fabsf(ar), ++g->tris;
                if (j->cls[i] & 1) g->level += fabsf(ar);
                for (k = 0; k < 3; ++k) p[k] = j->tri[i].a[k] + (j->tri[i].u[k] + j->tri[i].v[k]) / 3.0f;
                g->mid[0] += fabsf(ar) * p[0], g->mid[1] += fabsf(ar) * p[1], g->mid[2] += fabsf(ar) * p[2];
            }
        }
        GRP_NEXT(j->nt)
    case 15:
        GRP_LOOP(j->ng) {
            Group *const g = &j->g[i];
            const float l = sqrtf(SeeDot(g->n, g->n));
            for (k = 0; k < 3; ++k) g->n[k] = l > 1e-6f ? g->n[k] / l : k == 1 ? 1.0f : 0.0f;
            for (k = 0; k < 3; ++k) g->mid[k] /= g->area > 1e-6f ? g->area : 1.0f;
            g->d = SeeDot(g->n, g->mid), g->d0 = g->u0 = 1e30f, g->d1 = g->u1 = -1e30f;
        }
        GRP_NEXT(j->ng)
    case 16:
        GRP_LOOP(j->nt) if (j->of[i]) {
            Group *const g = &j->g[j->of[i]];
            float u[2], p[3], d;
            GrpAlong(g->n, u);
            for (k = 0; k < 3; ++k) {
                GrpCorner(&j->tri[i], k, p), d = SeeDot(g->n, p);
                if (d < g->d0) g->d0 = d;
                if (d > g->d1) g->d1 = d;
                d = p[0] * u[0] + p[2] * u[1];
                if (d < g->u0) g->u0 = d;
                if (d > g->u1) g->u1 = d;
            }
        }
        for (i = end < j->nt ? j->ng : 1; i < j->ng; ++i) j->g[i].kind = GrpSlab(&j->g[i]);  // v3.109.0 WALLS
        for (i = from ? j->ng : 1; i < j->ng; ++i) j->uf[i] = i;  // (the groups by their place in x: sorted in the next step)
        GRP_NEXT(j->nt)
    case 17: {  // a shell sort, one gap a slice
        int gap = 1;
        if (!j->turn || !from) { for (j->turn = 1; j->turn < j->ng / 3; j->turn = 3 * j->turn + 1) {} }
        gap = j->turn;
        for (i = gap + 1; i < j->ng; ++i) {
            const int v = j->uf[i];
            const float x = j->g[v].lo[0];
            for (k = i; k > gap && j->g[j->uf[k - gap]].lo[0] > x; k -= gap) j->uf[k] = j->uf[k - gap];
            j->uf[k] = v;
        }
        j->i = 1, j->turn = gap / 3;
        if (!j->turn) j->i = 1, ++j->phase;
        return 1;
    }
    case 18: case 19: case 20: {  // pieces of one wall; what hangs on a wall; pieces of one thing
        int work = 0;
        for (i = from < 1 ? 1 : from; i < j->ng && work < 4 * SLICE; ++i) {
            const int a0 = j->uf[i];
            int m;
            for (m = i + 1; m < j->ng && j->g[j->uf[m]].lo[0] <= j->g[a0].hi[0] + GRP_GAP; ++m, ++work) {
                int a = GrpNow(j->g, a0), b = GrpNow(j->g, j->uf[m]);
                Group *x = &j->g[a], *y = &j->g[b];
                if (a == b || GrpOver(x->lo[2], x->hi[2], y->lo[2], y->hi[2]) < -GRP_GAP) continue;
                if (j->phase == 18) {
                    if (x->kind != GRP_WALL || y->kind != GRP_WALL || !GrpSameWall(x, y)) continue;
                    if (x->area < y->area) { Group *const t = x; x = y, y = t, k = a, a = b, b = k; }
                    {
                        const float s = SeeDot(x->n, y->n) < 0.0f ? -1.0f : 1.0f, p = s > 0.0f ? y->u0 : -y->u1, q = s > 0.0f ? y->u1 : -y->u0;
                        const float d0 = s > 0.0f ? y->d0 : -y->d1, d1 = s > 0.0f ? y->d1 : -y->d0;
                        if (fabsf(SeeDot(x->n, y->n)) > 0.9999f) x->u0 = p < x->u0 ? p : x->u0, x->u1 = q > x->u1 ? q : x->u1, x->d0 = d0 < x->d0 ? d0 : x->d0, x->d1 = d1 > x->d1 ? d1 : x->d1;
                    }
                    GrpLink(j->g, a, b);
                } else if (j->phase == 19) {
                    if (x->kind == GRP_THING) { Group *const t = x; x = y, y = t, k = a, a = b, b = k; }
                    if (y->kind != GRP_THING || x->kind == GRP_THING || (y->parent && j->g[y->parent].kind == GRP_WALL) || !GrpOnWall(x, y)) continue;
                    y->parent = a;
                } else {
                    if (x->kind != GRP_THING || y->kind != GRP_THING || x->parent || y->parent || !(GrpInside(x, y, GRP_JOIN_SIZE) || GrpFlight(x, y))) continue;
                    if (x->area < y->area) k = a, a = b, b = k;
                    GrpLink(j->g, a, b);
                }
            }
        }
        j->i = i;
        if (i >= j->ng) j->i = 1, ++j->phase;
        return 1;
    }
    case GRP_TOUCH:  // (the tree is there now: j->mesh; the triangles have moved, j->tri is no more)
        for (k = 0, end = from; end < j->ng && k < 4 * SLICE; ++end) k += GrpTouch(j, j->mesh, end);
        GRP_NEXT(j->ng)
    case 22:
        if (!from) from = j->i = 1;
        if (from == 1) for (i = 1; i < j->ng; ++i) if (j->g[i].kind != GRP_NONE && j->g[i].parent) j->g[i].parent = GrpNow(j->g, j->g[i].parent);
        for (end = from + SLICE < j->nt + 1 ? from + SLICE : j->nt + 1, i = from; i < end; ++i) j->of[i - 1] = (unsigned short)GrpNow(j->g, j->of[i - 1]);
        GRP_NEXT(j->nt + 1)
    case 23: {  // what may stand round something
        GrpRing *const r = (GrpRing *)j->hash;
        int n = 0;
        memset(j->own, 0, 4 * (size_t)j->nt);
        for (i = 1; i < j->ng && n < GrpRingN(j); ++i) {
            const Group *const g = &j->g[i];
            if (g->kind != GRP_THING || g->parent || g->hi[0] - g->lo[0] < GRP_RING_WIDE || g->hi[2] - g->lo[2] < GRP_RING_WIDE || g->hi[1] - g->lo[1] < GRP_RING_HIGH) continue;
            memset(&r[n], 0, sizeof *r), r[n].g = i, j->own[i] = ++n;
        }
        j->turn = n, j->i = 0, j->phase = n ? 24 : 27;
        return 1;
    }
    case 24:
        for (k = 0, end = from; end < j->nt && k < 4 * SLICE; ++end) {
            const SeeTri *const t = &j->mesh->tri[end];
            const int g = j->of[t->id];
            k += j->own[g] ? 1 + 4 * GrpRingAdd(&j->g[g], (GrpRing *)j->hash + j->own[g] - 1, t) : 1;
        }
        GRP_NEXT(j->nt)
    case 25:
        GrpRingMake(j, (GrpRing *)j->hash + from);
        end = from + 1;
        GRP_NEXT(j->turn)
    case 26:
        GRP_LOOP(j->nt) { const SeeTri *const t = &j->mesh->tri[i]; const int g = j->of[t->id]; if (g < j->nt && j->own[g] && ((GrpRing *)j->hash)[j->own[g] - 1].g) GrpRingGive(j, (GrpRing *)j->hash + j->own[g] - 1, t); }
        GRP_NEXT(j->nt)
    case 27:  // v4.7.0 FOOT: what can she step on? (cls: this triangle; acc: a group's area, and so much of it)
        if (!j->ray) return 0;
        if (!from) memset(j->acc, 0, 16 * (size_t)j->nt), memset(j->cls, 0, (size_t)j->nt);
        for (k = 0, end = from; end < j->nt && k < GRP_RAYS && end < from + 4 * SLICE; ++end) {
            const SeeTri *const t = &j->mesh->tri[end];
            float *const a = j->acc + 4 * j->of[t->id], ar, s = GrpFoot(j, t, &ar, &k);
            a[0] += ar, a[1] += ar * s, j->cls[t->id] = s > 0.0f;
        }
        GRP_NEXT(j->nt)
    case 28:
        if (!from) from = j->i = 1, memset(j->hash, 0, 4 * (size_t)j->hashN), j->turn = 0;
        GRP_LOOP(j->ng) if (i < j->nt && j->g[i].kind != GRP_NONE && j->acc[4 * i + 1] >= GRP_FOOT_AREA && j->acc[4 * i + 1] >= GRP_FOOT_SHARE * j->acc[4 * i]) j->g[i].foot = 1;
        GRP_NEXT(j->ng)
    case 29:
        GRP_LOOP(j->nt) {
            const SeeTri *const t = &j->mesh->tri[i];
            GrpPlate *const q = GrpPlateOf(j, t, 1);
            float n[3];
            if (q) SeeNormal(t, n), q->area += 0.5f * sqrtf(SeeDot(n, n));
        }
        GRP_NEXT(j->nt)
    case 30: {
        const int n = (int)((size_t)j->hashN * 4 / sizeof(GrpPlate));
        GRP_LOOP(n) GrpPlateGroup(j, (GrpPlate *)j->hash + i);
        GRP_NEXT(n)
    }
    case 31:
        GRP_LOOP(j->nt) GrpPlateGive(j, &j->mesh->tri[i]);
        GRP_NEXT(j->nt)
    }
#undef GRP_LOOP
#undef GRP_NEXT
    return 0;
}
#endif
