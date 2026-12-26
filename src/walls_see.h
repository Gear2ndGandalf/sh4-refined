// v3.91.1 SEE: See Through Walls: what really stands between the camera and her (the pure part; test\walls_see_test.c). No game memory, no device.
//
// The rule of v3.91.0 cut the room along one endless plane through her: things before her on its far side stayed solid, and walls far away on
// its near side went. Now the room's own triangles are asked. A grid of points lies over the opening; through each goes a line from the eye:
//   * a surface that she sees from the same side as the eye belongs to the place she is in: it stays, always (a side wall, the floor, a far wall);
//   * else it hides that place: it goes, and those behind it, up to the first one behind which she sees; what then comes is hers again and stays.
//     Over her own body everything before her goes;
//   * a surface that hides nothing she sees stays: nobody looks out of the map. So does what is farther than she is.
// All that only while she is hidden, or a wall takes a good part of the picture (SeeWanted): in plain sight nothing is touched.
// What goes and what stays is parted by at most four planes (kept from picture to picture while they serve), and a fifth one right before her that
// holds over her body; each cell of the grid knows which of them hold in it. How far a point is open moves with real time (SeeStep), so nothing jumps. walls.inc draws by the cells.
#ifndef WALLS_SEE_H
#define WALLS_SEE_H
#include <math.h>
#include <string.h>

typedef struct { float a[3], u[3], v[3]; } SeeTri;                  // a corner and the two sides from it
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
// the nearest triangle on p + t d with t0 < t < t1 (any = 1: the first one found). -1 = none; *t
static int SeeRay(const SeeMesh *m, const float *p, const float *d, float t0, float t1, int any, float *t)
{
    float inv[3];
    int stack[SEE_STACK], top = 0, k, hit = -1;
    if (m->nn < 1) return -1;
    for (k = 0; k < 3; ++k) inv[k] = 1.0f / (fabsf(d[k]) > 1e-12f ? d[k] : 1e-12f);
    stack[top++] = 0;
    while (top) {
        const SeeNode *const n = &m->node[stack[--top]];
        float a = t0, b = t1;
        for (k = 0; k < 3; ++k) {
            const float x = (n->lo[k] - p[k]) * inv[k], y = (n->hi[k] - p[k]) * inv[k], lo = x < y ? x : y, hi = x < y ? y : x;
            if (lo > a) a = lo;
            if (hi < b) b = hi;
        }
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

// ---------------------------------------------------------------- the room and the things in it
// A thing that is drawn with a matrix of its own (a door, a crate, a train) is a mesh in its own space.
enum { SEE_INST = 48 };
typedef struct { const SeeMesh *m; float lo[3], hi[3], in[12]; } SeeInst;  // its box in the world; in: from the world to its own space (three rows of four)
typedef struct { SeeMesh room; SeeInst inst[SEE_INST]; int ni; } SeeWorld;
static void SeeInto(const float *in, const float *p, float w, float *o) { int k; for (k = 0; k < 3; ++k) o[k] = in[4 * k] * p[0] + in[4 * k + 1] * p[1] + in[4 * k + 2] * p[2] + in[4 * k + 3] * w; }
static void SeeNormal(const SeeTri *q, float *n) { n[0] = q->u[1] * q->v[2] - q->u[2] * q->v[1], n[1] = q->u[2] * q->v[0] - q->u[0] * q->v[2], n[2] = q->u[0] * q->v[1] - q->u[1] * q->v[0]; }
// the nearest surface on p + t d, t0 < t < t1 (any = 1: some surface). *t, and its normal (not of length 1) if n is there. 0 = none
static int SeeCast(const SeeWorld *w, const float *p, const float *d, float t0, float t1, int any, float *t, float *n)
{
    int i, k, got = 0, tri = SeeRay(&w->room, p, d, t0, t1, any, t);
    if (tri >= 0) {
        got = 1, t1 = *t;
        if (n) SeeNormal(&w->room.tri[tri], n);
        if (any) return 1;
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
        if (n) {
            float s[3];
            SeeNormal(&o->m->tri[tri], s);
            for (k = 0; k < 3; ++k) n[k] = o->in[k] * s[0] + o->in[4 + k] * s[1] + o->in[8 + k] * s[2];
        }
        if (any) return 1;
    }
    return got;
}

// ---------------------------------------------------------------- the grid
enum { SEE_NX = 21, SEE_NY = 13, SEE_N = SEE_NX * SEE_NY, SEE_CELLS = (SEE_NX - 1) * (SEE_NY - 1), SEE_PLANES = 5, SEE_LAYERS = 7 };
#define SEE_SKIN 3.0f     // a place counts as before (behind) a surface when it is this far before (behind) it
#define SEE_EDGE 1.02f    // the grid ends a little outside the picture
#define SEE_RIM 0.75f     // the opening closes from this share of its radius on
#define SEE_BODY 40.0f    // she: half as wide as this figure ...
#define SEE_BODY_K 0.17f  // ... or this share of her height
#define SEE_NEAR 90.0f    // so far behind what goes a thing still belongs to it, more or less
#define SEE_SLIP 30.0f    // ... and so far on the wrong side of a plane
#define SEE_CLOSE 0.30f   // the middle of the opening (share of its radius): hidden there = she is hidden
#define SEE_MUCH 0.40f    // so much of the opening hidden: open, too ...
#define SEE_LITTLE 0.25f  // ... and until it is less than this
#define SEE_OPEN_S 0.10f  // from shut to open, seconds
#define SEE_SHUT_S 0.20f  // and back
#define SEE_RAYS 1100     // lines asked in one picture (the first one of an opening: twice as many)
typedef struct {
    float eye[3], right[3], down[3], fwd[3], kx, ky;  // the camera; kx / ky: how far the picture's edge lies to the side at depth 1
    float feet[3], high, depth;                       // her place; how deep her middle lies
    float x, y, rx, ry;                               // the opening in the picture (-1 .. 1, y up)
    float x0, y0, dx, dy;                             // the grid: the part of it that lies in the picture; its first point and its steps
} SeeView;
typedef struct { float go[3], stay[3], n[3]; signed char state; } SeePoint;  // state 1 opens, 0 shut, -1 not in the opening; go: the last that goes; stay: the first that stays
typedef struct {
    SeePoint pt[SEE_N];
    unsigned char want[SEE_N];                        // this point opens (or stays open)
    float share[SEE_N];                               // how far it is open now: 0 .. 1
    float cut[SEE_PLANES][4];                         // world planes: more than 0 goes
    signed char plane[SEE_N];                         // the one that serves this point (-1: none)
    unsigned char cell[SEE_CELLS];                    // which of them hold in this cell: a bit each (0: the cell stays whole)
    int most;                                         // planes at once in a cell (0: as many as there are)
    int nv;                                           // the first nv planes are voted by the points; the last one (np = nv + 1) stands right before her
    unsigned char body[SEE_N];                        // the line through this point meets her body
    int np, on, next, from, rays;                     // planes; the opening is wanted; the point asked next; which of her places saw last; lines asked
    float off;                                        // seconds since it was wanted
} SeeCut;

static float SeeDot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
// the opening: an oval round her middle, wide times her own width; the same way up and down past her. The camera, feet and high are set. 0 = none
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
static int SeeSeen(const SeeWorld *m, const SeeView *v, const float *x, SeeCut *c)  // does she see this place: from her head, her chest or her hips
{
    static const float kAt[3] = { 0.88f, 0.6f, 0.3f };
    int i, k;
    for (i = 0; i < 3; ++i) {
        const int at = (c->from + i) % 3;
        const float p[3] = { v->feet[0], v->feet[1] - kAt[at] * v->high, v->feet[2] };
        float d[3], t;
        for (k = 0; k < 3; ++k) d[k] = x[k] - p[k];
        ++c->rays;
        if (!SeeCast(m, p, d, 0.0f, 0.9998f, 1, &t, NULL)) { c->from = at; return 1; }
    }
    return 0;
}
static float SeeHer(const SeeView *v, const float *d)  // how deep the line meets her body (an upright round figure); 0 = past her
{
    const float ox = v->eye[0] - v->feet[0], oz = v->eye[2] - v->feet[2], r = SEE_BODY > SEE_BODY_K * v->high ? SEE_BODY : SEE_BODY_K * v->high;
    const float a = d[0] * d[0] + d[2] * d[2], b = ox * d[0] + oz * d[2], c = ox * ox + oz * oz - r * r, q = b * b - a * c;
    float t, y;
    if (!(a > 1e-9f) || !(q > 0.0f) || !(c > 0.0f)) return 0.0f;
    t = (-b - sqrtf(q)) / a;
    if (!(t > 0.0f)) return 0.0f;
    y = v->eye[1] + d[1] * t;
    return y < v->feet[1] && y > v->feet[1] - v->high ? t : 0.0f;
}
static void SeeOne(const SeeWorld *m, const SeeView *v, float px, float py, SeePoint *o, SeeCut *c)  // the line through this place of the picture
{
    float d[3], x[3], n[3], nn[3] = { 0 }, len, her, at = 0.0f, t = 0.0f, last = 0.0f, l;
    int i, k, found = 0, clear = 0, shut = 0;
    for (k = 0; k < 3; ++k) d[k] = v->fwd[k] + v->right[k] * px * v->kx - v->down[k] * py * v->ky;  // (a step of 1 is a depth of 1)
    len = sqrtf(SeeDot(d, d)), her = SeeHer(v, d);
    o->state = 0;
    for (k = 0; k < 3; ++k) o->go[k] = v->eye[k], o->stay[k] = v->eye[k] + d[k] * 60000.0f;
    if (her > 0.0f) {  // over her body all before her goes: the last of it, asked from her side
        const float p[3] = { v->eye[0] + d[0] * her, v->eye[1] + d[1] * her, v->eye[2] + d[2] * her }, b[3] = { -d[0], -d[1], -d[2] };
        ++c->rays;
        found = SeeCast(m, p, b, 0.0f, her, 0, &t, nn);
        last = her - t, at = her;
        if (!found) {
            memcpy(o->stay, p, sizeof o->stay);
            return;
        }
    }
    for (i = 0; i < SEE_LAYERS && !(her > 0.0f); ++i) {
        int more;
        ++c->rays;
        more = SeeCast(m, v->eye, d, t, 60000.0f, 0, &at, n);
        if (found && !clear) {                                  // hidden close behind the last one (a corner of it): halfway to the next, or to where she stands?
            const float e = more && at < v->depth ? at : v->depth;
            if (e > last + 4.0f * SEE_SKIN / len) {
                for (k = 0; k < 3; ++k) x[k] = v->eye[k] + d[k] * 0.5f * (last + e);
                clear = SeeSeen(m, v, x, c);
            }
        }
        if (!more) {
            if (!clear) return;                                 // nothing she sees comes behind it: what came last stays, too
            at = 60000.0f;
            break;
        }
        if (!shut && (!i || at > last + 2.0f * SEE_SKIN / len)) {  // (shut: the first surface stays, or the one behind it if there is one)
            for (k = 0; k < 3; ++k) o->stay[k] = v->eye[k] + d[k] * at;
            shut = i > 0;
        }
        if (at >= v->depth) { if (!clear) return; break; }      // farther than she is: it stays
        if (clear && at > last + 2.0f * SEE_SKIN / len) break;  // the space before it is hers (a wall may have a second skin close behind the first)
        for (k = 0; k < 3; ++k) x[k] = v->eye[k] + d[k] * (at - SEE_SKIN / len);
        if (SeeSeen(m, v, x, c)) break;
        for (k = 0; k < 3; ++k) x[k] = v->eye[k] + d[k] * (at + SEE_SKIN / len);
        clear = SeeSeen(m, v, x, c);
        last = at, found = 1, t = at + 0.5f / len, memcpy(nn, n, sizeof nn);
    }
    l = sqrtf(SeeDot(nn, nn));
    if (!found || i == SEE_LAYERS || !(l > 0.0f)) return;
    if (SeeDot(nn, d) > 0.0f) l = -l;                           // it looks at the eye
    for (k = 0; k < 3; ++k) o->go[k] = v->eye[k] + d[k] * last, o->stay[k] = v->eye[k] + d[k] * at, o->n[k] = nn[k] / l;
    o->state = 1;
}
static float SeeOver(const float *cut, const float *x) { return SeeDot(cut, x) + cut[3]; }
static int SeeParts(const float *cut, const SeePoint *p) { return SeeOver(cut, p->go) > 0.2f && SeeOver(cut, p->stay) < -0.2f; }  // this plane lies between what goes and what stays
static int SeeAtGrid(const SeeView *v, int at, float *sx, float *sy, float *r)
{
    float gx, gy;
    *sx = v->x0 + v->dx * (at % SEE_NX), *sy = v->y0 + v->dy * (at / SEE_NX);
    gx = (*sx - v->x) / v->rx, gy = (*sy - v->y) / v->ry, *r = sqrtf(gx * gx + gy * gy);
    return *r <= 1.0f;
}
static float SeeRim(float r) { return r <= SEE_RIM ? 1.0f : r < 1.0f ? (1.0f - r) / (1.0f - SEE_RIM) : 0.0f; }  // how much of the opening is left at this share of its radius
static void SeeAsk(const SeeWorld *m, const SeeView *v, SeeCut *c, int i, float sx, float sy)  // a point anew; one that closes keeps what it cut
{
    SeePoint p;
    SeeOne(m, v, sx, sy, &p, c);
    c->want[i] = p.state == 1;
    if (p.state == 1 || !(c->share[i] > 0.0f) || c->pt[i].state != 1) c->pt[i] = p;
}
static int SeeWanted(const SeeWorld *m, const SeeView *v, SeeCut *c)  // is she hidden, or a good part of the view: a few points
{
    int i, all = 0, shut = 0, close = 0;
    for (i = 0; i < SEE_N; ++i) {
        const int x = i % SEE_NX, y = i / SEE_NX;
        float sx, sy, r;
        if (!SeeAtGrid(v, i, &sx, &sy, &r) || (r > SEE_CLOSE && ((x & 3) != 2 || (y % 3) != 0))) continue;
        SeeAsk(m, v, c, i, sx, sy);
        if (r <= SEE_CLOSE) close += c->want[i];
        else ++all, shut += c->want[i];
    }
    return close > (c->on ? 0 : 1) || (all && (float)shut > (c->on ? SEE_LITTLE : SEE_MUCH) * (float)all);
}
static int SeeGrow(const SeeCut *c, const signed char *from, int i, int least)  // a plane of the points round about that spares what stays here (or no plane parts what must go here)
{
    const int x = i % SEE_NX, y = i / SEE_NX;
    int u, w, n[SEE_PLANES] = { 0 }, k, best = -1, all = 0;
    for (w = y - 1; w <= y + 1; ++w)
        for (u = x - 1; u <= x + 1; ++u)
            if (u >= 0 && w >= 0 && u < SEE_NX && w < SEE_NY && from[w * SEE_NX + u] >= 0) ++n[from[w * SEE_NX + u]], ++all;
    if (all < least) return -1;
    for (k = 0; k < c->np; ++k)
        if (n[k] && (best < 0 || n[k] > n[best]) && (c->pt[i].state != 0 || SeeOver(c->cut[k], c->pt[i].stay) < 0.0f)) best = k;
    return best;
}
static void SeePlanes(const SeeView *v, SeeCut *c)
{
    const float back[3] = { -v->fwd[0], -v->fwd[1], -v->fwd[2] };
    float was[SEE_PLANES][4];
    signed char from[SEE_N];
    const int had = c->nv;
    int i, j, k, left = 0, turn;
    memcpy(was, c->cut, sizeof was);
    c->np = c->nv = 0;
    for (i = 0; i < SEE_N; ++i) c->plane[i] = -1, left += c->pt[i].state == 1;
    while (left > 0 && c->np < SEE_PLANES - 1) {
        float best[4] = { 0 };
        int most = 0, seen = 0;
        const int step = left / 12 + 1;
        for (i = 0; i < had; ++i) {  // the planes of the picture before come first: another one must be clearly better
            int got = 0;
            for (j = 0; j < SEE_N; ++j) got += c->pt[j].state == 1 && c->plane[j] < 0 && SeeParts(was[i], &c->pt[j]);
            if (got && got + got / 4 + 2 > most) most = got + got / 4 + 2, memcpy(best, was[i], sizeof best);
        }
        for (i = 0; i < SEE_N; ++i) {
            const SeePoint *const p = &c->pt[i];
            int way;
            if (p->state != 1 || c->plane[i] >= 0 || seen++ % step) continue;
            for (way = 0; way < 4; ++way) {  // along the surface that goes (a little behind it, or more for a rough one), or across the view
                static const float kOn[4] = { 2.0f, 14.0f, 40.0f, 4.0f };
                const float *const n = way == 3 ? back : p->n;
                const float gap = SeeDot(n, p->go) - SeeDot(n, p->stay);
                float cut[4];
                int got = 0;
                for (k = 0; k < 3; ++k) cut[k] = n[k];
                cut[3] = -SeeDot(n, p->go) + (gap < 2.0f * kOn[way] ? 0.5f * gap : kOn[way]);
                for (j = 0; j < SEE_N; ++j) got += c->pt[j].state == 1 && c->plane[j] < 0 && SeeParts(cut, &c->pt[j]);
                if (got > most) most = got, memcpy(best, cut, sizeof best);
            }
        }
        if (!most) break;
        memcpy(c->cut[c->np], best, sizeof best);
        for (j = 0; j < SEE_N; ++j)
            if (c->pt[j].state == 1 && c->plane[j] < 0 && SeeParts(best, &c->pt[j])) c->plane[j] = (signed char)c->np, --left;
        ++c->np;
    }
    // The edge of what goes lies between two points, and a thin thing slips through: one point more round about, then the holes.
    for (turn = 0; turn < 2; ++turn) {
        memcpy(from, c->plane, sizeof from);
        for (i = 0; i < SEE_N; ++i)
            if (from[i] < 0) c->plane[i] = (signed char)SeeGrow(c, from, i, turn || c->pt[i].state == 1 ? 4 : 1);
    }
    c->nv = c->np;
    if (c->on || c->nv) {  // over her body all before her goes, also what is thinner than a cell: an upright plane that faces the eye, just before her
        const float to[3] = { v->eye[0] - v->feet[0], 0.0f, v->eye[2] - v->feet[2] }, l = sqrtf(SeeDot(to, to)), half = SEE_BODY > SEE_BODY_K * v->high ? SEE_BODY : SEE_BODY_K * v->high;
        if (l > 1.0f) {
            float *const cut = c->cut[c->np++];
            for (k = 0; k < 3; ++k) cut[k] = to[k] / l;
            cut[3] = -SeeDot(cut, v->feet) - half - SEE_SKIN;
            for (i = 0; i < SEE_N; ++i)
                if (c->plane[i] < 0 && c->body[i]) c->plane[i] = (signed char)c->nv;
        }
    }
}
static int SeeCount(int bits) { int n = 0; for (; bits; bits &= bits - 1) ++n; return n; }
// The planes that hold in a cell: those that serve one of its corners. None that takes something far behind from another open corner; what lies close
// behind the surface that goes (a rail, a ledge) is outvoted, so a wall does not fall into patches.
static void SeeCellsMake(SeeCut *c)
{
    int x, y, k, q;
    for (y = 0; y < SEE_NY - 1; ++y)
        for (x = 0; x < SEE_NX - 1; ++x) {
            const int at = y * SEE_NX + x, co[4] = { at, at + 1, at + SEE_NX, at + SEE_NX + 1 };
            int bits = 0, best = -1, most = 0;
            for (k = 0; k < c->nv; ++k) {
                int mine = 0, near_ = 0, far_ = 0;
                for (q = 0; q < 4; ++q) {
                    const SeePoint *const p = &c->pt[co[q]];
                    if (c->plane[co[q]] == k) ++mine;
                    else if (c->plane[co[q]] >= 0 && p->state >= 0 && SeeOver(c->cut[k], p->stay) >= 0.0f) {
                        const float d[3] = { p->stay[0] - p->go[0], p->stay[1] - p->go[1], p->stay[2] - p->go[2] };
                        if ((p->state == 1 && SeeDot(d, d) < SEE_NEAR * SEE_NEAR) || SeeOver(c->cut[k], p->stay) < SEE_SLIP) ++near_;
                        else ++far_;
                    }
                }
                if (mine && !far_ && mine > near_ && (!c->most || SeeCount(bits) < c->most)) bits |= 1 << k;
                if (mine > most) most = mine, best = k;
            }
            if (!bits && best >= 0) bits = 1 << best;
            if (c->np > c->nv) {  // (a cell at her edge: too, unless something that stays there stands before her: the floor at her feet)
                int hers = 0, held = 0;
                for (q = 0; q < 4; ++q) hers += c->body[co[q]], held += !c->body[co[q]] && c->pt[co[q]].state >= 0 && SeeOver(c->cut[c->nv], c->pt[co[q]].stay) >= 0.0f;
                if (hers && !held) bits = c->most && SeeCount(bits) >= c->most ? 1 << c->nv : bits | 1 << c->nv;
            }
            c->cell[y * (SEE_NX - 1) + x] = (unsigned char)bits;
        }
}
static void SeeForget(SeeCut *c) { const int most = c->most; memset(c, 0, sizeof *c), memset(c->plane, -1, sizeof c->plane), c->most = most; }  // another room, another camera
// Once a picture; dt: real seconds since the one before. 1 = something is open
static int SeeStep(const SeeWorld *m, const SeeView *v, SeeCut *c, float dt)
{
    int i, n, any = 0, want, first;
    if (!(dt > 0.0f)) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;
    c->rays = 0;
    for (i = 0; i < SEE_N; ++i) {
        float sx, sy, r;
        c->body[i] = 0;
        if (!SeeAtGrid(v, i, &sx, &sy, &r)) c->pt[i].state = -1, c->want[i] = 0, c->share[i] = 0.0f;
        else if (c->pt[i].state < 0) c->pt[i].state = 0, memcpy(c->pt[i].stay, v->eye, sizeof v->eye);
        if (c->pt[i].state >= 0) {
            float d[3];
            int k;
            for (k = 0; k < 3; ++k) d[k] = v->fwd[k] + v->right[k] * sx * v->kx - v->down[k] * sy * v->ky;
            c->body[i] = SeeHer(v, d) > 0.0f;
        }
    }
    want = SeeWanted(m, v, c), first = want && !c->on;
    c->off = want ? 0.0f : c->off + dt;
    c->on = want || (c->on && c->off < 0.15f);
    if (c->on)
        for (n = 0; n < SEE_N && c->rays < (first ? 2 * SEE_RAYS : SEE_RAYS); ++n) {
            float sx, sy, r;
            i = c->next, c->next = (c->next + 8) % SEE_N;  // (8 and 273 have no common part: every point comes, scattered)
            if (SeeAtGrid(v, i, &sx, &sy, &r)) SeeAsk(m, v, c, i, sx, sy);
        }
    for (i = 0; i < SEE_N; ++i) {
        if (!c->on) c->want[i] = 0;
        if (!c->want[i] && c->pt[i].state == 1 && !(c->share[i] > 0.0f)) c->pt[i].state = 0;
    }
    SeePlanes(v, c);
    for (i = 0; i < SEE_N; ++i) {
        const int open = c->plane[i] >= 0 && c->on && (c->want[i] || c->pt[i].state != 1);
        if (open) c->share[i] += dt / SEE_OPEN_S;
        else c->share[i] -= dt / SEE_SHUT_S;
        if (!(c->share[i] > 0.0f) || c->plane[i] < 0) c->share[i] = 0.0f;
        else if (c->share[i] > 1.0f) c->share[i] = 1.0f;
        any |= c->share[i] > 0.0f;
    }
    SeeCellsMake(c);
    return any;
}

// ---------------------------------------------------------------- one part of the room, or a thing
// Does it reach into the place in (x0, y0, x1, y1) of the picture on the side that goes? box: lo xyz ., hi xyz . in its own space (NULL: yes); m: from
// there to clip space; cut: the planes in clip space, bits: which of them. 0 no, 1 yes, 2 all of it lies on the side that goes
static int SeeReach(const float *box, const float *m, const float (*cut)[4], int bits, const float *in)
{
    float c[8][4];
    int i, j, k, bit, got = 0;
    if (!box) return 1;
    for (i = 0; i < 8; ++i) {
        const float p[3] = { box[i & 1 ? 4 : 0], box[i & 2 ? 5 : 1], box[i & 4 ? 6 : 2] };
        for (j = 0; j < 4; ++j) c[i][j] = p[0] * m[j] + p[1] * m[4 + j] + p[2] * m[8 + j] + m[12 + j];
    }
    for (k = 0; k < SEE_PLANES; ++k) {
        float over[8], x0 = 9.0f, x1 = -9.0f, y0 = 9.0f, y1 = -9.0f;
        int whole = 1;
        if (!(bits >> k & 1)) continue;
        for (i = 0; i < 8; ++i) {
            over[i] = cut[k][0] * c[i][0] + cut[k][1] * c[i][1] + cut[k][2] * c[i][2] + cut[k][3] * c[i][3];
            if (!(over[i] > 0.0f)) whole = 0;
        }
        for (i = 0; i < 8; ++i)
            for (bit = 1; bit < 8; bit <<= 1) {  // the twelve edges, each cut to the piece that lies before the eye and goes
                float t0 = 0.0f, t1 = 1.0f, a[2], b[2];
                int s, gone = 0;
                if (i & bit) continue;
                j = i | bit;
                a[0] = c[i][3] - 1.0f, b[0] = c[j][3] - 1.0f, a[1] = over[i], b[1] = over[j];
                for (s = 0; s < 2; ++s) {
                    if (a[s] < 0.0f && b[s] < 0.0f) gone = 1;
                    else if (a[s] < 0.0f) { if (a[s] / (a[s] - b[s]) > t0) t0 = a[s] / (a[s] - b[s]); }
                    else if (b[s] < 0.0f && a[s] / (a[s] - b[s]) < t1) t1 = a[s] / (a[s] - b[s]);
                }
                if (gone || t0 > t1) continue;
                for (s = 0; s < 2; ++s) {
                    const float t = s ? t1 : t0, w = c[i][3] + (c[j][3] - c[i][3]) * t;
                    const float x = (c[i][0] + (c[j][0] - c[i][0]) * t) / w, y = (c[i][1] + (c[j][1] - c[i][1]) * t) / w;
                    x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1, y0 = y < y0 ? y : y0, y1 = y > y1 ? y : y1;
                }
            }
        if (x0 > in[2] || x1 < in[0] || y0 > in[3] || y1 < in[1]) continue;
        if (whole) return 2;
        got = 1;
    }
    return got;
}
#endif
