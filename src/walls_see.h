// v3.91.1 SEE, v3.91.2 GROUP: See Through Walls: the room's triangles and the lines through them (the pure part; test\walls_see_test.c). No game memory, no device.
// This file: our copy of the room in a tree, the things in it, the view, "does she see this place". walls_group.h: which triangles are one group.
// walls_show.h: which groups go. walls.inc draws. (v3.91.1 cut the room by planes in the cells of a grid: whatever a cell's edge or a plane met was cut
// in rectangles. That is gone.)
#ifndef WALLS_SEE_H
#define WALLS_SEE_H
#include <math.h>
#include <string.h>
#include <xmmintrin.h>

typedef struct { float a[3], u[3], v[3]; int id; } SeeTri;          // a corner and the two sides from it; its place in the lists (the tree moves it)
typedef struct { float lo[3]; int at; float hi[3]; int n; } SeeNode;  // n > 0: triangles at .. at + n - 1; n = 0: the nodes at and at + 1
enum { SEE_LEAF = 6, SEE_STACK = 64 };
typedef struct {
    SeeTri *tri;
    SeeNode *node;
    int nt, nn, maxNode, todo[SEE_STACK], top;  // top: nodes that are still to be split (-1: not begun)
} SeeMesh;

static void SeeTriSet(SeeTri *t, const float *a, const float *b, const float *c) { int k; for (k = 0; k < 3; ++k) t->a[k] = a[k], t->u[k] = b[k] - a[k], t->v[k] = c[k] - a[k]; }
static void SeeBox(SeeMesh *m, SeeNode *d)
{
    int i, k;
    for (k = 0; k < 3; ++k) d->lo[k] = 1e30f, d->hi[k] = -1e30f;
    for (i = d->at; i < d->at + d->n; ++i)
        for (k = 0; k < 3; ++k) {
            const SeeTri *const t = &m->tri[i];
            const float p = t->a[k], q = p + t->u[k], r = p + t->v[k];
            const float lo = p < q ? p < r ? p : r : q < r ? q : r, hi = p > q ? p > r ? p : r : q > r ? q : r;
            if (lo < d->lo[k]) d->lo[k] = lo;
            if (hi > d->hi[k]) d->hi[k] = hi;
        }
}
static void SeeBegin(SeeMesh *m)  // tri / nt / node / maxNode are set (maxNode >= 2 * nt is always enough)
{
    m->nn = m->top = 0;
    if (m->nt < 1 || m->maxNode < 1) return;
    m->node[0].at = 0, m->node[0].n = m->nt, m->nn = 1;
    SeeBox(m, &m->node[0]);
    m->todo[m->top++] = 0;
}
static int SeeSplit(SeeMesh *m)  // one node; the triangles it looked at (0: all done)
{
    SeeNode *d, *l, *r;
    float lo[3], hi[3], cut;
    int i, j, k, ax = 0, n;
    if (m->top <= 0) return 0;
    d = &m->node[m->todo[--m->top]], n = d->n;
    if (n <= SEE_LEAF || m->nn + 2 > m->maxNode || m->top + 2 > SEE_STACK) return n > 0 ? n : 1;
    for (k = 0; k < 3; ++k) lo[k] = 1e30f, hi[k] = -1e30f;
    for (i = d->at; i < d->at + n; ++i)
        for (k = 0; k < 3; ++k) {
            const SeeTri *const t = &m->tri[i];
            const float c = t->a[k] + (t->u[k] + t->v[k]) / 3.0f;
            if (c < lo[k]) lo[k] = c;
            if (c > hi[k]) hi[k] = c;
        }
    for (k = 1; k < 3; ++k) if (hi[k] - lo[k] > hi[ax] - lo[ax]) ax = k;
    cut = 0.5f * (lo[ax] + hi[ax]);
    for (i = d->at, j = d->at + n - 1; i <= j;) {
        const SeeTri t = m->tri[i];
        if (t.a[ax] + (t.u[ax] + t.v[ax]) / 3.0f < cut) ++i;
        else m->tri[i] = m->tri[j], m->tri[j--] = t;
    }
    if (i == d->at || i == d->at + n) i = d->at + n / 2;  // (all in one place)
    l = &m->node[m->nn], r = l + 1;
    l->at = d->at, l->n = i - d->at, r->at = i, r->n = d->at + n - i;
    SeeBox(m, l), SeeBox(m, r);
    d->at = m->nn, d->n = 0, m->nn += 2;
    // the larger part first off the pile: the pile stays short
    m->todo[m->top++] = l->n < r->n ? d->at + 1 : d->at, m->todo[m->top++] = l->n < r->n ? d->at : d->at + 1;
    return n;
}
// v3.95.1 WALL2: a triangle's box, four numbers at once (the walls that are a figure move in every picture); the fourth means nothing
static void SeeTriBox(const SeeTri *t, __m128 *lo, __m128 *hi)
{
    const __m128 a = _mm_setr_ps(t->a[0], t->a[1], t->a[2], 0.0f), b = _mm_add_ps(a, _mm_setr_ps(t->u[0], t->u[1], t->u[2], 0.0f)), c = _mm_add_ps(a, _mm_setr_ps(t->v[0], t->v[1], t->v[2], 0.0f));
    *lo = _mm_min_ps(*lo, _mm_min_ps(a, _mm_min_ps(b, c))), *hi = _mm_max_ps(*hi, _mm_max_ps(a, _mm_max_ps(b, c)));
}
static void SeeTake3(float *o, __m128 v) { _mm_store_ss(o, v), _mm_store_ss(o + 1, _mm_shuffle_ps(v, v, 1)), _mm_store_ss(o + 2, _mm_shuffle_ps(v, v, 2)); }
static void SeeRefit(SeeMesh *m)  // the triangles have moved a little: the same tree, its boxes anew (a node's two parts always come behind it)
{
    int i, j;
    for (i = m->nn - 1; i >= 0; --i) {
        SeeNode *const d = &m->node[i];
        __m128 lo = _mm_set1_ps(1e30f), hi = _mm_set1_ps(-1e30f);
        if (d->n) for (j = d->at; j < d->at + d->n; ++j) SeeTriBox(&m->tri[j], &lo, &hi);
        else {
            const SeeNode *const l = &m->node[d->at];
            lo = _mm_min_ps(_mm_setr_ps(l[0].lo[0], l[0].lo[1], l[0].lo[2], 0.0f), _mm_setr_ps(l[1].lo[0], l[1].lo[1], l[1].lo[2], 0.0f));
            hi = _mm_max_ps(_mm_setr_ps(l[0].hi[0], l[0].hi[1], l[0].hi[2], 0.0f), _mm_setr_ps(l[1].hi[0], l[1].hi[1], l[1].hi[2], 0.0f));
        }
        SeeTake3(d->lo, lo), SeeTake3(d->hi, hi);
    }
}
enum { SEE_BAG = 32 };
typedef struct { int n; unsigned short id[SEE_BAG]; } SeeBag;  // the groups on a line, each once
static void SeePut(SeeBag *b, int id) { int i; for (i = 0; i < b->n; ++i) if (b->id[i] == id) return; if (b->n < SEE_BAG) b->id[b->n++] = (unsigned short)id; }
// the nearest triangle on p + t d with t0 < t < t1 (any = 1: the first one found). -1 = none; *t. With a bag: every one on the way, by its group
// (of: the group of each triangle, NULL: all are group one)
static int SeeRayBag(const SeeMesh *m, const float *p, const float *d, float t0, float t1, int any, float *t, SeeBag *bag, const unsigned short *of, int one)
{
    static const __declspec(align(16)) unsigned kThree[4] = { ~0u, ~0u, ~0u, 0 };
    const __m128 three = _mm_load_ps((const float *)kThree), at4 = _mm_setr_ps(p[0], p[1], p[2], 0.0f);
    __m128 inv;
    int stack[SEE_STACK], top = 0, k, hit = -1;
    if (m->nn < 1) return -1;
    inv = _mm_setr_ps(1.0f / (fabsf(d[0]) > 1e-12f ? d[0] : 1e-12f), 1.0f / (fabsf(d[1]) > 1e-12f ? d[1] : 1e-12f), 1.0f / (fabsf(d[2]) > 1e-12f ? d[2] : 1e-12f), 0.0f);
    stack[top++] = 0;
    while (top) {
        const SeeNode *const n = &m->node[stack[--top]];
        // (v3.95.1 WALL2: the three axes at once, the same sums; the whole numbers behind lo and hi are taken out first)
        const __m128 x = _mm_mul_ps(_mm_sub_ps(_mm_and_ps(_mm_loadu_ps(n->lo), three), at4), inv), y = _mm_mul_ps(_mm_sub_ps(_mm_and_ps(_mm_loadu_ps(n->hi), three), at4), inv);
        const __m128 lo = _mm_min_ps(x, y), hi = _mm_max_ps(x, y);
        const float a = _mm_cvtss_f32(_mm_max_ss(_mm_max_ss(lo, _mm_shuffle_ps(lo, lo, 1)), _mm_max_ss(_mm_shuffle_ps(lo, lo, 2), _mm_set_ss(t0))));
        const float b = _mm_cvtss_f32(_mm_min_ss(_mm_min_ss(hi, _mm_shuffle_ps(hi, hi, 1)), _mm_min_ss(_mm_shuffle_ps(hi, hi, 2), _mm_set_ss(t1))));
        if (a > b * 1.00001f + 1e-4f) continue;
        if (n->n) {
            int i;
            for (i = n->at; i < n->at + n->n; ++i) {
                const SeeTri *const q = &m->tri[i];
                const float hx = d[1] * q->v[2] - d[2] * q->v[1], hy = d[2] * q->v[0] - d[0] * q->v[2], hz = d[0] * q->v[1] - d[1] * q->v[0];
                const float det = q->u[0] * hx + q->u[1] * hy + q->u[2] * hz;
                float f, sx, sy, sz, u, qx, qy, qz, v, w;
                if (det > -1e-9f && det < 1e-9f) continue;
                f = 1.0f / det, sx = p[0] - q->a[0], sy = p[1] - q->a[1], sz = p[2] - q->a[2];
                u = f * (sx * hx + sy * hy + sz * hz);
                if (u < -1e-5f || u > 1.00001f) continue;
                qx = sy * q->u[2] - sz * q->u[1], qy = sz * q->u[0] - sx * q->u[2], qz = sx * q->u[1] - sy * q->u[0];
                v = f * (d[0] * qx + d[1] * qy + d[2] * qz);
                if (v < -1e-5f || u + v > 1.00001f) continue;
                w = f * (q->v[0] * qx + q->v[1] * qy + q->v[2] * qz);
                if (w > t0 && w < t1) {
                    if (bag) { SeePut(bag, of ? of[q->id] : one), hit = i; continue; }
                    t1 = w, hit = i;
                    if (any) { *t = w; return i; }
                }
            }
        } else if (top + 2 <= SEE_STACK) {
            const SeeNode *const l = &m->node[n->at];
            float s = 0.0f;
            for (k = 0; k < 3; ++k) s += (l[1].lo[k] + l[1].hi[k] - l[0].lo[k] - l[0].hi[k]) * d[k];
            stack[top++] = s > 0.0f ? n->at + 1 : n->at, stack[top++] = s > 0.0f ? n->at : n->at + 1;  // (the nearer one first)
        }
    }
    *t = t1;
    return hit;
}
static int SeeRay(const SeeMesh *m, const float *p, const float *d, float t0, float t1, int any, float *t) { return SeeRayBag(m, p, d, t0, t1, any, t, NULL, NULL, 0); }

// ---------------------------------------------------------------- the room and the things in it
// A thing that is drawn with a matrix of its own (a door, a crate, a train) is a mesh in its own space.
enum { SEE_INST = 48 };
typedef struct { const SeeMesh *m; float lo[3], hi[3], in[12]; int id; } SeeInst;  // its box in the world; in: from the world to its own space (three rows of four); id: its group
typedef struct { SeeMesh room; SeeInst inst[SEE_INST]; int ni; const unsigned short *of; const SeeMesh *fig; const unsigned short *figOf; } SeeWorld;  // of: the group of each of the room's triangles (NULL: 0); v3.95.1 WALL2: fig: walls that are a figure (walls_fig.h; NULL: none)
static void SeeInto(const float *in, const float *p, float w, float *o) { int k; for (k = 0; k < 3; ++k) o[k] = in[4 * k] * p[0] + in[4 * k + 1] * p[1] + in[4 * k + 2] * p[2] + in[4 * k + 3] * w; }
static void SeeNormal(const SeeTri *q, float *n) { n[0] = q->u[1] * q->v[2] - q->u[2] * q->v[1], n[1] = q->u[2] * q->v[0] - q->u[0] * q->v[2], n[2] = q->u[0] * q->v[1] - q->u[1] * q->v[0]; }
// the nearest surface on p + t d, t0 < t < t1 (any = 1: some surface). *t, and its group if id is there. 0 = none
static int SeeCast(const SeeWorld *w, const float *p, const float *d, float t0, float t1, int any, float *t, int *id)
{
    int i, k, got = 0, tri;
    if (any && w->fig && SeeRay(w->fig, p, d, t0, t1, 1, t) >= 0 && !id) return 1;  // (v3.95.1 WALL2: where walls are a figure, they are what stands in the way)
    tri = SeeRay(&w->room, p, d, t0, t1, any, t);
    if (tri >= 0) {
        got = 1, t1 = *t;
        if (id) *id = w->of ? w->of[w->room.tri[tri].id] : 0;
        if (any) return 1;
    }
    if (w->fig && !(any && !id)) {
        float at;
        if ((tri = SeeRay(w->fig, p, d, t0, t1, any, &at)) >= 0) {
            got = 1, *t = t1 = at;
            if (id) *id = w->figOf[w->fig->tri[tri].id];
            if (any) return 1;
        }
    }
    for (i = 0; i < w->ni; ++i) {
        const SeeInst *const o = &w->inst[i];
        float a = t0, b = t1, q[3], e[3], at;
        for (k = 0; k < 3; ++k) {
            const float inv = 1.0f / (fabsf(d[k]) > 1e-12f ? d[k] : 1e-12f), x = (o->lo[k] - p[k]) * inv, y = (o->hi[k] - p[k]) * inv;
            if ((x < y ? x : y) > a) a = x < y ? x : y;
            if ((x < y ? y : x) < b) b = x < y ? y : x;
        }
        if (a > b + 1e-3f) continue;
        SeeInto(o->in, p, 1.0f, q), SeeInto(o->in, d, 0.0f, e);
        if ((tri = SeeRay(o->m, q, e, t0, t1, any, &at)) < 0) continue;
        got = 1, *t = t1 = at;
        if (id) *id = o->id;
        if (any) return 1;
    }
    return got;
}
static void SeeAll(const SeeWorld *w, const float *p, const float *d, float t0, float t1, SeeBag *bag)  // the groups of everything on the way
{
    int i, k;
    float at;
    SeeRayBag(&w->room, p, d, t0, t1, 0, &at, bag, w->of, 0);
    if (w->fig) SeeRayBag(w->fig, p, d, t0, t1, 0, &at, bag, w->figOf, 0);
    for (i = 0; i < w->ni; ++i) {
        const SeeInst *const o = &w->inst[i];
        float a = t0, b = t1, q[3], e[3];
        for (k = 0; k < 3; ++k) {
            const float inv = 1.0f / (fabsf(d[k]) > 1e-12f ? d[k] : 1e-12f), x = (o->lo[k] - p[k]) * inv, y = (o->hi[k] - p[k]) * inv;
            if ((x < y ? x : y) > a) a = x < y ? x : y;
            if ((x < y ? y : x) < b) b = x < y ? y : x;
        }
        if (a > b + 1e-3f) continue;
        SeeInto(o->in, p, 1.0f, q), SeeInto(o->in, d, 0.0f, e);
        SeeRayBag(o->m, q, e, t0, t1, 0, &at, bag, NULL, o->id);
    }
}

// ---------------------------------------------------------------- the view
enum { SEE_NX = 21, SEE_NY = 13, SEE_N = SEE_NX * SEE_NY, SEE_LAYERS = 7 };
#define SEE_SKIN 3.0f     // a place counts as before (behind) a surface when it is this far before (behind) it
#define SEE_EDGE 1.02f    // the grid ends a little outside the picture
#define SEE_BODY 40.0f    // she: half as wide as this figure ...
#define SEE_BODY_K 0.17f  // ... or this share of her height
typedef struct {
    float eye[3], right[3], down[3], fwd[3], kx, ky;  // the camera; kx / ky: how far the picture's edge lies to the side at depth 1
    float feet[3], high, depth;                       // her place; how deep her middle lies
    float x, y, rx, ry;                               // the place round her in the picture (-1 .. 1, y up)
    float x0, y0, dx, dy;                             // the grid: the part of it that lies in the picture; its first point and its steps
} SeeView;

static float SeeDot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
// the place round her: an oval round her middle, wide times her own width; the same way up and down past her. The camera, feet and high are set. 0 = none
static int SeeAimAt(SeeView *v, float wide)
{
    const float mid[3] = { v->feet[0] - v->eye[0], v->feet[1] - 0.5f * v->high - v->eye[1], v->feet[2] - v->eye[2] };
    const float level = sqrtf(mid[0] * mid[0] + mid[2] * mid[2]), way = sqrtf(SeeDot(mid, mid)), w = SeeDot(mid, v->fwd);
    float a, b, e, f;
    if (!(way > 90.0f) || !(level > 1.0f) || !(w > 40.0f) || !(v->kx > 0.0f) || !(v->ky > 0.0f)) return 0;
    v->depth = w;
    v->x = SeeDot(mid, v->right) / (w * v->kx), v->y = -SeeDot(mid, v->down) / (w * v->ky);
    v->rx = 0.36f * v->high * wide / (w * v->kx), v->ry = (0.8f + 0.35f * (wide - 1.0f)) * v->high / (w * v->ky);
    a = v->x - v->rx > -SEE_EDGE ? v->x - v->rx : -SEE_EDGE, b = v->x + v->rx < SEE_EDGE ? v->x + v->rx : SEE_EDGE;
    e = v->y - v->ry > -SEE_EDGE ? v->y - v->ry : -SEE_EDGE, f = v->y + v->ry < SEE_EDGE ? v->y + v->ry : SEE_EDGE;
    if (!(b > a) || !(f > e)) return 0;
    v->x0 = a, v->dx = (b - a) / (SEE_NX - 1), v->y0 = e, v->dy = (f - e) / (SEE_NY - 1);
    return 1;
}
static int SeeSeen(const SeeWorld *m, const SeeView *v, const float *x, int *from, int *rays)  // does she see this place: from her head, her chest or her hips
{
    static const float kAt[3] = { 0.88f, 0.6f, 0.3f };
    int i, k;
    for (i = 0; i < 3; ++i) {
        const int at = (*from + i) % 3;
        const float p[3] = { v->feet[0], v->feet[1] - kAt[at] * v->high, v->feet[2] };
        float d[3], t;
        for (k = 0; k < 3; ++k) d[k] = x[k] - p[k];
        ++*rays;
        if (!SeeCast(m, p, d, 0.0f, 0.9998f, 1, &t, NULL)) { *from = at; return 1; }
    }
    return 0;
}
static int SeeAtGrid(const SeeView *v, int at, float *sx, float *sy, float *r)
{
    float gx, gy;
    *sx = v->x0 + v->dx * (at % SEE_NX), *sy = v->y0 + v->dy * (at / SEE_NX);
    gx = (*sx - v->x) / v->rx, gy = (*sy - v->y) / v->ry, *r = sqrtf(gx * gx + gy * gy);
    return *r <= 1.0f;
}
#endif
