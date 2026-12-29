// lantern_pass_sim.h - v3.92 L6: the lantern's own light pass, pure rules (test\lantern_pass_test.c). No Windows, no device, no game address.
//
// The pass adds the lantern's light to the finished rooms, pixel by pixel, where no shadow of the lantern lies. The shadows are volumes in the
// stencil, as the game's own are (no shadow map: GOG's d3d8 wrapper gives us ps.1.1 without dependent reads, no compare and 8 bits a channel).
// What throws them: the room's own triangles, once a room made into flat pieces ("facets") with their outlines (LpBuild). Once a picture the facets
// in reach are pushed away from the flame (LpVolume): a near cap, a far cap and a side for every outline that is not shared by two facets which
// block the light alike. Every facet counts +1, whichever way round the game wound it (the winding cannot be trusted).
// The far side costs nothing: the whole volume is drawn LP_PUSH farther from the EYE. A surface that the eye sees on the flame's side then stands
// before its own volume (lit), one seen from the other side stands in it (dark), at any angle.
#ifndef LANTERN_PASS_SIM_H
#define LANTERN_PASS_SIM_H
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define LP_PUSH 0.002f       // of the way from the eye: 0.6 units at 300, 2 at 1000 (the depth buffer's own steps are below 0.01 there)
#define LP_FAR 36000.0f      // no corner of a volume farther from the flame than this (the game's far plane: 40000; clipped caps would leave holes)
#define LP_K 128.0f           // ... else this many times its corner's distance: a wall 10 units from the flame still shades all 1300
#define LP_PLANE 0.5f        // corners this near a facet's plane belong to it
#define LP_TRIS 400000

typedef struct { float n[3], d, lo[3], hi[3]; int t0, nt, e0, ne; } LpFacet;  // plane (n p = d), box, its triangles and its outline's edges
typedef struct { int a, b, s0, ns; } LpEdge;                                  // corner numbers; who has it: side[s0 ..]
typedef struct { int f, c; } LpSide;                                          // facet f runs along it a -> b c times (negative: b -> a)
typedef struct {
    float *v;                // corners, 3 floats
    int *tri, *fe;           // triangles by facet (wound so that they face along n), edge numbers by facet
    LpFacet *f;
    LpEdge *e;
    LpSide *s;
    int nv, nt, nf, ne, ns, nfe;
    size_t bytes;
} LpWorld;
static void LpFree(LpWorld *w)
{
    free(w->v), free(w->tri), free(w->fe), free(w->f), free(w->e), free(w->s);
    memset(w, 0, sizeof *w);
}
static void LpSub(const float *a, const float *b, float *o) { o[0] = a[0] - b[0], o[1] = a[1] - b[1], o[2] = a[2] - b[2]; }
static float LpDot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static void LpNormal(const float *a, const float *b, const float *c, float *n)
{
    float u[3], v[3];
    LpSub(b, a, u), LpSub(c, a, v);
    n[0] = u[1] * v[2] - u[2] * v[1], n[1] = u[2] * v[0] - u[0] * v[2], n[2] = u[0] * v[1] - u[1] * v[0];
}
typedef struct { int a, b, t; } LpHalf;  // a side of a triangle, a < b; t: triangle * 2 + (it ran b -> a)
static int LpHalfCmp(const void *p, const void *q)
{
    const LpHalf *const x = (const LpHalf *)p, *const y = (const LpHalf *)q;
    return x->a != y->a ? (x->a < y->a ? -1 : 1) : x->b != y->b ? (x->b < y->b ? -1 : 1) : x->t < y->t ? -1 : x->t > y->t;
}
static int LpRoot(int *up, int i)
{
    while (up[i] != i) up[i] = up[up[i]], i = up[i];
    return i;
}
// tri: 9 floats a triangle. *stop (may be NULL) set by another thread: give up. 1 = made, 0 = nothing to make, no memory or stopped
static int LpBuild(LpWorld *w, const float *in, int n, const volatile long *stop)
{
    int i, j, k, m = 0, nv = 0, cap = 1, ok = 0;
    int *hash = NULL, *t = NULL, *up = NULL, *flip = NULL, *at = NULL;
    float *nrm = NULL;
    LpHalf *h = NULL;
    memset(w, 0, sizeof *w);
    if (n < 1 || n > LP_TRIS) return 0;
    while (cap < 6 * n) cap <<= 1;
    hash = (int *)calloc((size_t)cap, 4), t = (int *)malloc(12 * (size_t)n), w->v = (float *)malloc(36 * (size_t)n), nrm = (float *)malloc(16 * (size_t)n);
    if (!hash || !t || !w->v || !nrm) goto out;
    for (i = 0; i < n; ++i) {
        int c[3];
        float l;
        for (k = 0; k < 3; ++k) {
            const float *const p = in + 9 * i + 3 * k;
            const int x = (int)floorf(p[0] * 16.0f + 0.5f), y = (int)floorf(p[1] * 16.0f + 0.5f), z = (int)floorf(p[2] * 16.0f + 0.5f);
            unsigned q = ((unsigned)x * 73856093u ^ (unsigned)y * 19349663u ^ (unsigned)z * 83492791u) * 2654435761u >> 7 & (unsigned)(cap - 1);
            for (; hash[q]; q = (q + 1) & (unsigned)(cap - 1)) {
                const float *const o = w->v + 3 * (hash[q] - 1);
                if ((int)floorf(o[0] * 16.0f + 0.5f) == x && (int)floorf(o[1] * 16.0f + 0.5f) == y && (int)floorf(o[2] * 16.0f + 0.5f) == z) break;
            }
            if (!hash[q]) memcpy(w->v + 3 * nv, p, 12), hash[q] = ++nv;
            c[k] = hash[q] - 1;
        }
        if (c[0] == c[1] || c[1] == c[2] || c[0] == c[2]) continue;
        LpNormal(w->v + 3 * c[0], w->v + 3 * c[1], w->v + 3 * c[2], nrm + 4 * m);
        l = sqrtf(LpDot(nrm + 4 * m, nrm + 4 * m));
        if (!(l > 1e-3f && l < 1e12f)) continue;
        nrm[4 * m + 3] = l;
        for (k = 0; k < 3; ++k) nrm[4 * m + k] /= l, t[3 * m + k] = c[k];
        ++m;
    }
    free(hash), hash = NULL;
    if (m < 1 || (stop && *stop)) goto out;
    h = (LpHalf *)malloc(3 * (size_t)m * sizeof *h), up = (int *)malloc(4 * (size_t)m), flip = (int *)calloc((size_t)m, 4), at = (int *)malloc(4 * (size_t)m);
    if (!h || !up || !flip || !at) goto out;
    for (i = 0; i < m; ++i)
        for (up[i] = i, k = 0; k < 3; ++k) {
            const int a = t[3 * i + k], b = t[3 * i + (k + 1) % 3];
            LpHalf *const q = &h[3 * i + k];
            q->a = a < b ? a : b, q->b = a < b ? b : a, q->t = 2 * i + (a > b);
        }
    qsort(h, 3 * (size_t)m, sizeof *h, LpHalfCmp);
    if (stop && *stop) goto out;
    for (i = 0; i < 3 * m; i = j) {  // flat neighbours are one facet (each asked against the first triangle of the other's facet, so that a round wall does not creep)
        for (j = i + 1; j < 3 * m && h[j].a == h[i].a && h[j].b == h[i].b; ++j) {
            const int x = LpRoot(up, h[j - 1].t >> 1), y = LpRoot(up, h[j].t >> 1);
            const float *const p = nrm + 4 * x, *const q = nrm + 4 * y;
            if (x == y || fabsf(LpDot(p, q)) < 0.9995f) continue;
            for (k = 0; k < 3; ++k) {
                float d[3], e[3];
                LpSub(w->v + 3 * t[3 * (h[j].t >> 1) + k], w->v + 3 * t[3 * x], d), LpSub(w->v + 3 * t[3 * (h[j - 1].t >> 1) + k], w->v + 3 * t[3 * y], e);
                if (fabsf(LpDot(d, p)) > LP_PLANE || fabsf(LpDot(e, q)) > LP_PLANE) break;
            }
            if (k == 3) { if (p[3] >= q[3]) up[y] = x; else up[x] = y; }
        }
    }
    for (i = 0; i < m; ++i) at[i] = -1;
    for (i = 0; i < m; ++i) { const int r = LpRoot(up, i); if (at[r] < 0) at[r] = w->nf++; }
    w->f = (LpFacet *)calloc((size_t)w->nf, sizeof *w->f), w->tri = (int *)malloc(12 * (size_t)m);
    if (!w->f || !w->tri) goto out;
    for (i = 0; i < m; ++i) ++w->f[at[LpRoot(up, i)]].nt;
    for (i = k = 0; i < w->nf; ++i) w->f[i].t0 = k, k += w->f[i].nt, w->f[i].nt = 0;
    for (i = 0; i < m; ++i) {
        const int r = LpRoot(up, i);
        LpFacet *const f = &w->f[at[r]];
        int *const o = w->tri + 3 * (f->t0 + f->nt);
        flip[i] = LpDot(nrm + 4 * i, nrm + 4 * r) < 0.0f;
        o[0] = t[3 * i], o[1] = t[3 * i + 1 + flip[i]], o[2] = t[3 * i + 2 - flip[i]];
        if (!f->nt++) {
            memcpy(f->n, nrm + 4 * r, 12), f->d = LpDot(f->n, w->v + 3 * t[3 * r]);
            for (k = 0; k < 3; ++k) f->lo[k] = 1e30f, f->hi[k] = -1e30f;
        }
        for (j = 0; j < 3; ++j)
            for (k = 0; k < 3; ++k) {
                const float x = w->v[3 * o[j] + k];
                f->lo[k] = x < f->lo[k] ? x : f->lo[k], f->hi[k] = x > f->hi[k] ? x : f->hi[k];
            }
    }
    if (stop && *stop) goto out;
    w->e = (LpEdge *)malloc(3 * (size_t)m * sizeof *w->e), w->s = (LpSide *)malloc(3 * (size_t)m * sizeof *w->s);
    if (!w->e || !w->s) goto out;
    for (i = 0; i < 3 * m; i = j) {
        LpEdge *const e = &w->e[w->ne];
        e->a = h[i].a, e->b = h[i].b, e->s0 = w->ns;
        for (j = i; j < 3 * m && h[j].a == h[i].a && h[j].b == h[i].b; ++j) {
            const int q = h[j].t >> 1, f = at[LpRoot(up, q)], c = (h[j].t & 1) != flip[q] ? -1 : 1;
            for (k = e->s0; k < w->ns && w->s[k].f != f; ++k) {}
            if (k == w->ns) w->s[k].f = f, w->s[k].c = 0, ++w->ns;
            w->s[k].c += c;
        }
        for (k = e->s0; k < w->ns;) if (!w->s[k].c) w->s[k] = w->s[--w->ns]; else ++k;  // (inside a facet)
        e->ns = w->ns - e->s0;
        if (e->ns) ++w->ne;
    }
    for (i = 0; i < w->ns; ++i) ++w->f[w->s[i].f].ne;
    for (i = k = 0; i < w->nf; ++i) w->f[i].e0 = k, k += w->f[i].ne, w->f[i].ne = 0;
    w->nfe = k, w->fe = (int *)malloc(4 * (size_t)(k ? k : 1));
    if (!w->fe) goto out;
    for (i = 0; i < w->ne; ++i)
        for (k = 0; k < w->e[i].ns; ++k) {
            LpFacet *const f = &w->f[w->s[w->e[i].s0 + k].f];
            w->fe[f->e0 + f->ne++] = i;
        }
    w->nv = nv, w->nt = m, ok = 1;
    {   // the memory that is not needed goes back
        void *p;
        if ((p = realloc(w->v, 12 * (size_t)nv)) != NULL) w->v = (float *)p;
        if ((p = realloc(w->e, (size_t)(w->ne ? w->ne : 1) * sizeof *w->e)) != NULL) w->e = (LpEdge *)p;
        if ((p = realloc(w->s, (size_t)(w->ns ? w->ns : 1) * sizeof *w->s)) != NULL) w->s = (LpSide *)p;
    }
    w->bytes = 12 * (size_t)nv + 12 * (size_t)m + (size_t)w->nf * sizeof *w->f + (size_t)w->ne * sizeof *w->e + (size_t)w->ns * sizeof *w->s + 4 * (size_t)w->nfe;
out:
    free(hash), free(t), free(nrm), free(h), free(up), free(flip), free(at);
    if (!ok) LpFree(w);
    return ok;
}

// ---------------------------------------------------------------- a picture
#define LP_VB 60000          // corners in one piece (16-bit indices) ...
#define LP_IB 180000         // ... and indices
typedef struct { signed char *side; int *corner, *edge, *in; int stamp, cornerStamp, nf, nv, ne; } LpWork;  // per facet: +1 / -1 in the picture, 0 not; per corner: its place; per edge: done
typedef struct { float *v; unsigned short *ix; int nv, ni; float away; } LpOut;  // away: how far from the flame a corner may be pushed (LpFarOf; 0: LP_FAR)
typedef int (*LpFlush)(void *ctx, LpOut *o);   // a full piece: draw it (0 = stop); LpVolume empties it
typedef struct { int facets, tris, sides, corners, pieces; } LpCount;
static void LpWorkFree(LpWork *k) { free(k->side), free(k->corner), free(k->edge), free(k->in), memset(k, 0, sizeof *k); }
static int LpWorkMake(LpWork *k, const LpWorld *w)
{
    LpWorkFree(k);
    k->side = (signed char *)calloc((size_t)w->nf, 1), k->corner = (int *)malloc(4 * (size_t)w->nv), k->edge = (int *)calloc((size_t)(w->ne ? w->ne : 1), 4), k->in = (int *)malloc(4 * (size_t)w->nf);
    if (!k->side || !k->corner || !k->edge || !k->in) return LpWorkFree(k), 0;
    memset(k->corner, 0xFF, 4 * (size_t)w->nv);
    k->nf = w->nf, k->nv = w->nv, k->ne = w->ne;
    return 1;
}
static void LpPush(const float *p, const float *l, float most, float *o)  // a corner away from the flame
{
    float d[3], q, k;
    LpSub(p, l, d), q = sqrtf(LpDot(d, d)), k = q * LP_K < most ? LP_K : most / (q > 1e-3f ? q : 1e-3f);
    if (k < 1.0f) k = 1.0f;
    o[0] = l[0] + d[0] * k, o[1] = l[1] + d[1] * k, o[2] = l[2] + d[2] * k;
}
static int LpReaches(const float *lo, const float *hi, const float *l, float r)
{
    float d = 0.0f;
    int k;
    for (k = 0; k < 3; ++k) {
        const float v = l[k] < lo[k] ? lo[k] - l[k] : l[k] > hi[k] ? l[k] - hi[k] : 0.0f;
        d += v * v;
    }
    return d < r * r;
}
static int LpCorner(const LpWorld *w, LpWork *k, LpOut *o, const float *l, int c)  // the near one's place in this piece; the far one stands behind it
{
    int i = k->corner[c];
    if (i >= 0 && i < o->nv) {  // (left from an older piece or picture: then another corner stands there)
        const float *const q = o->v + 3 * i, *const p = w->v + 3 * c;
        if (!(i & 1) && q[0] == p[0] && q[1] == p[1] && q[2] == p[2]) return i;
    }
    i = o->nv, o->nv += 2, k->corner[c] = i;
    memcpy(o->v + 3 * i, w->v + 3 * c, 12), LpPush(w->v + 3 * c, l, o->away > 0.0f ? o->away : LP_FAR, o->v + 3 * i + 3);
    return i;
}
// plane: np planes (4 floats, inside >= 0) through which the picture is seen: a volume wholly outside one of them is left out
static int LpVolume(const LpWorld *w, LpWork *k, const float *l, float reach, const float *plane, int np, LpOut *o, LpFlush flush, void *ctx, LpCount *n)
{
    int i, j, q, m = 0, ok = 1;
    memset(n, 0, sizeof *n);
    o->nv = o->ni = 0;
    if (++k->stamp <= 0) memset(k->edge, 0, 4 * (size_t)k->ne), k->stamp = 1;
    for (i = 0; i < w->nf; ++i) {
        const LpFacet *const f = &w->f[i];
        const float d = LpDot(f->n, l) - f->d;
        if (!(fabsf(d) > 0.02f && fabsf(d) < reach) || !LpReaches(f->lo, f->hi, l, reach)) continue;
        for (j = 0; j < np; ++j) {  // the box and the box pushed away hold the whole volume
            const float *const p = plane + 4 * j;
            const float a = LpDot(p, l) + p[3];  // the flame's side
            float b = p[3];
            for (q = 0; q < 3; ++q) b += p[q] * (p[q] > 0.0f ? f->hi[q] : f->lo[q]);  // the box's best corner
            if (b < 0.0f && b <= a) break;  // (further away from the flame it only gets worse)
        }
        if (j < np) continue;
        k->side[i] = d > 0.0f ? 1 : -1, k->in[m++] = i;
    }
    n->facets = m;
    for (i = 0; ok && i < m; ++i) {
        const LpFacet *const f = &w->f[k->in[i]];
        const int s = k->side[k->in[i]] > 0;
        for (j = 0; j < f->nt; ++j) {
            const int *const t = w->tri + 3 * (f->t0 + j);
            int a, b, c;
            unsigned short *x;
            if (o->nv + 6 > LP_VB || o->ni + 6 > LP_IB) { ++n->pieces; if (!(ok = flush(ctx, o))) break; o->nv = o->ni = 0; }
            a = LpCorner(w, k, o, l, t[0]), b = LpCorner(w, k, o, l, t[s ? 1 : 2]), c = LpCorner(w, k, o, l, t[s ? 2 : 1]);
            x = o->ix + o->ni, o->ni += 6;
            x[0] = (unsigned short)a, x[1] = (unsigned short)b, x[2] = (unsigned short)c;
            x[3] = (unsigned short)(a + 1), x[4] = (unsigned short)(c + 1), x[5] = (unsigned short)(b + 1);
        }
        n->tris += f->nt;
        for (j = 0; ok && j < f->ne; ++j) {
            const int en = w->fe[f->e0 + j];
            const LpEdge *const e = &w->e[en];
            int c = 0;
            if (k->edge[en] == k->stamp) continue;
            k->edge[en] = k->stamp;
            for (q = 0; q < e->ns; ++q) c += w->s[e->s0 + q].c * k->side[w->s[e->s0 + q].f];
            for (; c; c += c > 0 ? -1 : 1) {
                int a, b;
                unsigned short *x;
                if (o->nv + 4 > LP_VB || o->ni + 6 > LP_IB) { ++n->pieces; if (!(ok = flush(ctx, o))) break; o->nv = o->ni = 0; }
                a = LpCorner(w, k, o, l, c > 0 ? e->a : e->b), b = LpCorner(w, k, o, l, c > 0 ? e->b : e->a);
                x = o->ix + o->ni, o->ni += 6, ++n->sides;
                x[0] = (unsigned short)b, x[1] = (unsigned short)a, x[2] = (unsigned short)(a + 1);
                x[3] = (unsigned short)b, x[4] = (unsigned short)(a + 1), x[5] = (unsigned short)(b + 1);
            }
        }
    }
    for (i = 0; i < m; ++i) k->side[k->in[i]] = 0;
    if (ok && o->ni) ++n->pieces, ok = flush(ctx, o);
    n->corners = o->nv;
    return ok;
}

// ---------------------------------------------------------------- holes: a triangle whose picture is cut out (grass, a fence) throws no shadow
#define LP_GRID 64            // a texture's holes on a grid of so many places a side, one bit each
#define LP_HOLES 0.1f         // from this share of holes on a triangle is left out
static int LpAlpha(unsigned fmt, const unsigned char *bits, int pitch, int x, int y)  // is there something at this texel; 1 also for a format without alpha, -1 not known
{
    const unsigned char *b;
    switch (fmt) {
    case 21: return bits[y * pitch + 4 * x + 3] != 0;                    // A8R8G8B8
    case 22: case 20: case 23: case 24: return 1;                        // X8R8G8B8, R8G8B8, R5G6B5, X1R5G5B5
    case 25: return bits[y * pitch + 2 * x + 1] >> 7;                    // A1R5G5B5
    case 26: return bits[y * pitch + 2 * x + 1] >> 4 != 0;               // A4R4G4B4
    case 0x31545844u: {                                                  // DXT1: colour 3 of a block whose first colour is not the greater
        const unsigned c = (b = bits + y / 4 * pitch + x / 4 * 8, (unsigned)(b[0] | b[1] << 8)), d = (unsigned)(b[2] | b[3] << 8);
        return c > d || (b[4 + (y & 3)] >> 2 * (x & 3) & 3) != 3;
    }
    case 0x33545844u:                                                    // DXT3
        b = bits + y / 4 * pitch + x / 4 * 16;
        return (b[2 * (y & 3) + (x & 3) / 2] >> 4 * (x & 1) & 15) != 0;
    case 0x35545844u: {                                                  // DXT5
        const int i = 3 * (4 * (y & 3) + (x & 3));
        int q;
        b = bits + y / 4 * pitch + x / 4 * 16, q = (b[2 + i / 8] | (i / 8 < 5 ? b[3 + i / 8] << 8 : 0)) >> (i & 7) & 7;
        if (q < 2) return b[q] != 0;
        if (b[0] > b[1]) return 1;
        return q == 6 ? 0 : q == 7 ? 1 : (6 - q) * b[0] + (q - 1) * b[1] >= 5;
    }
    }
    return -1;
}
static float LpHoles(const unsigned char *grid, const float *uv)  // the share of a triangle (3 u v) that is hole, by 21 places
{
    int a, b, n = 0, h = 0;
    for (a = 0; a < 6; ++a)
        for (b = 0; a + b < 6; ++b, ++n) {
            const float p = (a + 1.0f / 3.0f) / 6.0f, q = (b + 1.0f / 3.0f) / 6.0f, r = 1.0f - p - q;
            const float u = p * uv[0] + q * uv[2] + r * uv[4], v = p * uv[1] + q * uv[3] + r * uv[5];
            const int x = (int)((u - floorf(u)) * LP_GRID) & (LP_GRID - 1), y = (int)((v - floorf(v)) * LP_GRID) & (LP_GRID - 1), i = y * LP_GRID + x;
            h += grid[i >> 3] >> (i & 7) & 1;
        }
    return (float)h / (float)n;
}

// ---------------------------------------------------------------- the camera, from the four rows a vertex shader gets (clip = row . (place, 1))
static int LpCamera(const float m[4][4], float eye[3], float plane[20])  // the eye: where x, y and w are 0; the planes of the picture. 0 = no such eye
{
    const float *const a = m[0], *const b = m[1], *const c = m[3];
    const double x[3] = { (double)b[1] * c[2] - (double)b[2] * c[1], (double)b[2] * c[0] - (double)b[0] * c[2], (double)b[0] * c[1] - (double)b[1] * c[0] };
    const double y[3] = { (double)c[1] * a[2] - (double)c[2] * a[1], (double)c[2] * a[0] - (double)c[0] * a[2], (double)c[0] * a[1] - (double)c[1] * a[0] };
    const double z[3] = { (double)a[1] * b[2] - (double)a[2] * b[1], (double)a[2] * b[0] - (double)a[0] * b[2], (double)a[0] * b[1] - (double)a[1] * b[0] };
    const double d = a[0] * x[0] + a[1] * x[1] + a[2] * x[2];
    int k;
    if (!(fabs(d) > 1e-9)) return 0;
    for (k = 0; k < 3; ++k) eye[k] = (float)(-(a[3] * x[k] + b[3] * y[k] + c[3] * z[k]) / d);
    for (k = 0; k < 4; ++k) plane[k] = c[k] + a[k], plane[4 + k] = c[k] - a[k], plane[8 + k] = c[k] + b[k], plane[12 + k] = c[k] - b[k], plane[16 + k] = c[k];
    return 1;
}
static float LpFarOf(const float m[4][4], const float l[3])  // how far from the flame a volume may reach so that its end is not cut off by this camera's far plane (z 0)
{
    const float a = LpDot(m[2], m[3]) / LpDot(m[3], m[3]), b = m[2][3] - a * m[3][3];  // z = a w + b
    const float far_ = a < 0.0f ? -b / a : 1e9f, r = far_ / (1.0f + 2.0f * LP_PUSH) - (LpDot(m[3], l) + m[3][3]);
    return !(r < LP_FAR) ? LP_FAR : r > 1.0f ? r : 1.0f;
}
static void LpAway(const float m[4][4], const float eye[3], float o[4][4])  // the same camera for the volumes: every corner LP_PUSH farther from the eye
{
    int i, k;
    for (i = 0; i < 4; ++i) {
        for (k = 0; k < 3; ++k) o[i][k] = m[i][k] * (1.0f + LP_PUSH);
        o[i][3] = m[i][3] - LP_PUSH * LpDot(m[i], eye);
    }
}

// ---------------------------------------------------------------- the light on a pixel: (1 - d^2 / r^2)^2, as the rooms' shader has it at a corner
// ps.1.1 cannot divide or look a distance up by itself: two pictures hold it, x^2 + z^2 (stage 1) and y^2 (stage 2) over -r .. r
#define LP_MAP 128
static unsigned LpMapTexel(int x, int y)  // place 0 .. LP_MAP - 1: a grey of min(1, u^2 + v^2), alpha 0; the rim is 1: outside there is no light
{
    const float u = ((float)x + 0.5f) * (2.0f / LP_MAP) - 1.0f, v = ((float)y + 0.5f) * (2.0f / LP_MAP) - 1.0f, q = u * u + v * v;
    const unsigned g = !x || !y || x == LP_MAP - 1 || y == LP_MAP - 1 || q >= 1.0f ? 255u : (unsigned)(q * 255.0f + 0.5f);
    return g << 16 | g << 8 | g;
}
static void LpLightRows(const float world[3][4], const float p[3], float r, float o[3][4])  // a part's corner -> its places in the two pictures (0 .. 1)
{
    int i, k;
    for (i = 0; i < 3; ++i) {
        for (k = 0; k < 4; ++k) o[i][k] = world[i][k] * 0.5f / r;
        o[i][3] += 0.5f - p[i] * 0.5f / r;
    }
}

// ---------------------------------------------------------------- v3.102.0 NITE: the lantern on a painted shadow
// The game paints most of a room's shadows into its pictures: Room 302 at the start of the game (rl00g) has half its surface at 24 of 255 or below, under
// a baked light of 195. Light x picture stays black there, however near the flame. So for the lantern's light alone the picture's dark values are lifted:
//   t' = t + g t (1 - t / LP_KNEE)^2 below LP_KNEE, t above it
// Black stays black and what is dark keeps its pattern (there it is t x (1 + g)), from the knee on nothing changes. Level or rising everywhere up to g = 3.
#define LP_KNEE 0.5f
#define LP_LIFT_DEF 1.5f      // g (hidden [ScreenEffects] LanternLift; 0: as before v3.102.0)
#define LP_LIFT_MAX 3.0f
static float LpLiftOf(float asked) { return asked >= 0.0f ? asked < LP_LIFT_MAX ? asked : LP_LIFT_MAX : asked < 0.0f ? 0.0f : LP_LIFT_DEF; }  // (not a number: as made)
// The nightmare at the start of the game (stage 1: living room rl00g = variant 26, bedroom rl01d = variant 30, shown while no story flag is set) is painted so
// dark that the lift of the other rooms leaves half of the picture black, and 3 takes the dirt off ordinary walls (play test 2026-12-28): twice as much there.
static float LpLiftIn(float g, int stage, int variant) { return stage == 1 && (variant == 26 || variant == 30) ? LpLiftOf(2.0f * g) : g; }
static float LpLift(float t, float g) { const float d = t < LP_KNEE ? 1.0f - t / LP_KNEE : 0.0f; return t + g * t * d * d; }
static unsigned LpMapLeft(int x, int y) { return 0xFFFFFFFFu - LpMapTexel(x, y); }  // what the first picture leaves of the light: 1 - it, alpha 1 (saves the shader an instruction)
// the shader's two constants: c0 g / (16 knee^2) (its two _x4 give it back; alpha 0: the part's own alpha stays), c1 the knee
static void LpLiftConsts(float g, float c[2][4])
{
    int i;
    for (i = 0; i < 3; ++i) c[0][i] = g / (16.0f * LP_KNEE * LP_KNEE), c[1][i] = LP_KNEE;
    c[0][3] = c[1][3] = 0.0f;
}
#endif
