// v3.95.1 WALL2: See Through Walls: walls that are a figure (the pure part; test\walls_fig_test.c). No device; the model's file and its bones are handed in.
// The living red walls of 2:C are no part of the map: they are one skinned model (type 0xFFFF0003), drawn by the figures' drawer. This file: its triangles
// as they stand with the bones the game has for it, in a tree of their own beside the room's (SeeWorld.fig), and their groups behind the room's own.
//   the file   +0C bones, +14 pairs, +18 a pair's two bones, +1C its matrix, +20 / +24 the solid parts, +28 / +2C the see-through ones
//   a part     +00 its size, +1C / +20 its bones, +24 / +28 its pairs, +3C its pieces (count at +10 there, from +1C on, 5C each)
//   a piece    +40 indices, +44 corners, +48 40h, +50 / +54 / +58 where the indices, the corners and its twenty matrix places lie. One draw each
//   a corner   its place, normal, u v, four matrix places (constant numbers: 34 + 3 n), four weights
#ifndef WALLS_FIG_H
#define WALLS_FIG_H
#include "walls_group.h"

enum { FIG_TRIS = 12000, FIG_CORNERS = 30000, FIG_SUBS = 400, FIG_MATS = 1024, FIG_NEAR = 64 };
typedef struct { float p[3], w[4]; short m[4]; } FigVtx;
typedef struct { const unsigned char *part; int k, first, nt, ni, nv, v0, run, runs; } FigSub;  // piece k of this part: its triangles' ids from first on, its corners from v0 on; its groups
typedef struct {
    int nt, nv, nb, np, subs, g0, ng;     // g0 .. g0 + ng - 1: its groups among the room's
    SeeMesh m;
    FigVtx *v;
    int *ix;                              // three corners a triangle, by id, the way round they are drawn
    float *at, *mat;                      // where the corners stand; the bones and the pairs
    unsigned short *of;                   // the group of each triangle
    FigSub *sub;
} Fig;

static int FigI(const unsigned char *p) { int v; memcpy(&v, p, 4); return v; }
static int FigIn(int o) { return o > 0 && o < 0x4000000; }
static const unsigned char *FigList(const unsigned char *f, int l, int *n) { const int o = FigI(f + 0x24 + 8 * l); *n = FigI(f + 0x20 + 8 * l); return *n > 0 && *n <= FIG_SUBS && FigIn(o) ? f + o : (*n = 0, f); }
static const unsigned char *FigPieces(const unsigned char *part, int *n) { const int o = FigI(part + 0x3C); *n = FigIn(o) ? FigI(part + o + 0x10) : 0; if (*n < 0 || *n > 64) *n = 0; return part + o + 0x1C; }
// How large it is. 0 = not a file that we can read
static int FigCount(const unsigned char *f, Fig *g)
{
    int l, n, i, k, s;
    memset(g, 0, sizeof *g);
    if ((unsigned)FigI(f) != 0xFFFF0003u) return 0;
    g->nb = FigI(f + 0x0C), g->np = FigI(f + 0x14);
    if (g->nb < 1 || g->nb > FIG_MATS || g->np < 0 || g->np > FIG_MATS - g->nb || (g->np && (!FigIn(FigI(f + 0x18)) || !FigIn(FigI(f + 0x1C))))) return 0;
    for (l = 0; l < 2; ++l) {
        const unsigned char *p = FigList(f, l, &n);
        for (i = 0; i < n; ++i, p += FigI(p)) {
            const unsigned char *q = FigPieces(p, &s);
            for (k = 0; k < s; ++k, q += 0x5C) {
                const int ni = FigI(q + 0x40), nv = FigI(q + 0x44);
                if (ni < 0 || ni > 0x10000 || nv < 0 || nv > 0x10000 || FigI(q + 0x48) != 0x40 || !FigIn(FigI(q + 0x50)) || !FigIn(FigI(q + 0x54)) || !FigIn(FigI(q + 0x58))) return 0;
                g->nt += ni > 2 ? ni - 2 : 0, g->nv += nv, ++g->subs;
                if (g->nt > FIG_TRIS || g->nv > FIG_CORNERS || g->subs > FIG_SUBS) return 0;
            }
            if (!FigIn(FigI(p))) return 0;
        }
    }
    return g->nt > 0 && g->nv > 0;
}
static size_t FigBytes(const Fig *g) { return (size_t)g->nt * (sizeof(SeeTri) + sizeof(SeeNode) + 12 + 2) + 8 * sizeof(SeeNode) + (size_t)g->nv * (sizeof(FigVtx) + 12) + (size_t)(g->nb + g->np) * 64 + (size_t)g->subs * sizeof(FigSub) + 64; }
static void FigLoad(const unsigned char *f, Fig *g, void *mem)  // behind FigCount: mem has FigBytes
{
    char *p = (char *)mem;
    int l, n, i, k, s, j, c;
    const int nt = g->nt, nv = g->nv;
    g->m.tri = (SeeTri *)p, p += nt * sizeof(SeeTri), g->m.node = (SeeNode *)p, g->m.maxNode = nt + 8, p += (nt + 8) * sizeof(SeeNode);
    g->v = (FigVtx *)p, p += nv * sizeof(FigVtx), g->ix = (int *)p, p += 12 * nt, g->at = (float *)p, p += 12 * nv, g->mat = (float *)p, p += 64 * (g->nb + g->np);
    g->sub = (FigSub *)p, p += g->subs * sizeof(FigSub), g->of = (unsigned short *)p;
    g->nt = g->nv = g->subs = 0;
    for (l = 0; l < 2; ++l) {
        const unsigned char *o = FigList(f, l, &n);
        for (i = 0; i < n; ++i, o += FigI(o)) {
            const int nA = FigI(o + 0x1C), nB = FigI(o + 0x24);
            const unsigned char *const a = o + FigI(o + 0x20), *const b = o + FigI(o + 0x28), *q = FigPieces(o, &s);
            for (k = 0; k < s; ++k, q += 0x5C) {
                const unsigned short *const ix = (const unsigned short *)(q + FigI(q + 0x50));
                const float *const v = (const float *)(q + FigI(q + 0x54) + 0x20);
                const int *const place = (const int *)(q + FigI(q + 0x58));
                FigSub *const e = &g->sub[g->subs++];
                e->part = o, e->k = k, e->first = g->nt, e->ni = FigI(q + 0x40), e->nv = FigI(q + 0x44), e->v0 = g->nv, e->run = e->runs = 0;
                for (j = 0; j < e->nv; ++j) {
                    FigVtx *const x = &g->v[g->nv++];
                    memcpy(x->p, v + 16 * j, 12);
                    for (c = 0; c < 4; ++c) {
                        const int at = (int)(v[16 * j + 8 + c] - 33.5f) / 3, m = at >= 0 && at < 20 ? place[at] : -1;  // (its place in the part's own row: bones, then pairs)
                        const int w = m < 0 ? -1 : m < nA ? ((const unsigned short *)a)[m] : m < nA + nB ? g->nb + ((const unsigned short *)b)[m - nA] : -1;
                        x->m[c] = (short)(w >= 0 && w < g->nb + g->np ? w : 0), x->w[c] = w >= 0 && w < g->nb + g->np && v[16 * j + 12 + c] > 0.0f ? v[16 * j + 12 + c] : 0.0f;
                    }
                }
                for (j = 0; j + 2 < e->ni; ++j) {
                    const int x = ix[j + (j & 1)], y = ix[j + 1 - (j & 1)], z = ix[j + 2];
                    int *const t = g->ix + 3 * g->nt;
                    if (x == y || y == z || x == z || x >= e->nv || y >= e->nv || z >= e->nv) continue;
                    t[0] = e->v0 + x, t[1] = e->v0 + y, t[2] = e->v0 + z, ++g->nt;
                }
                e->nt = g->nt - e->first;
            }
        }
    }
    g->m.nt = g->nt;
    for (i = 0; i < g->nt; ++i) g->m.tri[i].id = i;
}
static void FigStand(const unsigned char *f, Fig *g, const float *bone)  // the corners with these bones (4 x 4, in rows); then the triangles, in whatever order the tree has them
{
    const unsigned char *const pair = f + FigI(f + 0x18);
    const float *const own = (const float *)(f + FigI(f + 0x1C));
    int i, a, b;
    memcpy(g->mat, bone, 64 * (size_t)g->nb);
    for (i = 0; i < g->np; ++i) {
        const int up = pair[2 * i + 1];
        const float *const s = own + 16 * i, *const w = g->mat + 16 * (up < g->nb ? up : 0);
        float *const o = g->mat + 16 * (g->nb + i);
        for (a = 0; a < 4; ++a) for (b = 0; b < 4; ++b) o[4 * a + b] = s[4 * a] * w[b] + s[4 * a + 1] * w[4 + b] + s[4 * a + 2] * w[8 + b] + s[4 * a + 3] * w[12 + b];
    }
    for (i = 0; i < g->nv; ++i) {
        const FigVtx *const v = &g->v[i];
        const __m128 px = _mm_set1_ps(v->p[0]), py = _mm_set1_ps(v->p[1]), pz = _mm_set1_ps(v->p[2]);
        __m128 at = _mm_setzero_ps();
        for (a = 0; a < 4; ++a) {
            const float w = v->w[a], *const m = g->mat + 16 * v->m[a];
            if (!(w > 0.0f)) continue;
            at = _mm_add_ps(at, _mm_mul_ps(_mm_set1_ps(w), _mm_add_ps(_mm_add_ps(_mm_mul_ps(px, _mm_loadu_ps(m)), _mm_mul_ps(py, _mm_loadu_ps(m + 4))), _mm_add_ps(_mm_mul_ps(pz, _mm_loadu_ps(m + 8)), _mm_loadu_ps(m + 12)))));
        }
        SeeTake3(g->at + 3 * i, at);
    }
    for (i = 0; i < g->nt; ++i) {
        SeeTri *const t = &g->m.tri[i];
        const int *const c = g->ix + 3 * t->id;
        SeeTriSet(t, g->at + 3 * c[0], g->at + 3 * c[1], g->at + 3 * c[2]);
    }
}
static void FigMoved(Fig *g, Group *grp)  // the walls have moved: the tree's boxes and the groups' (which triangle belongs to which group stays)
{
    __m128 lo[FIG_NEAR], hi[FIG_NEAR];
    int i, k;
    SeeRefit(&g->m);
    for (k = 0; k < g->ng; k += FIG_NEAR) {  // (some 20 groups: one round)
        for (i = 0; i < FIG_NEAR; ++i) lo[i] = _mm_set1_ps(1e30f), hi[i] = _mm_set1_ps(-1e30f);
        for (i = 0; i < g->nt; ++i) {
            const int q = g->of[g->m.tri[i].id] - g->g0 - k;
            if (q >= 0 && q < FIG_NEAR) SeeTriBox(&g->m.tri[i], &lo[q], &hi[q]);
        }
        for (i = 0; i < FIG_NEAR && k + i < g->ng; ++i) SeeTake3(grp[g->g0 + k + i].lo, lo[i]), SeeTake3(grp[g->g0 + k + i].hi, hi[i]);
    }
}
// Its groups, made as the room's (walls_group.h), go behind the room's own: grp[ng ..]. What hangs on one of its walls in the map goes with that, and the other way
// round. The new number of groups; 0 = no room for them. space: GrpBytes(nt); own: nt + 1 groups
static int FigGroups(Fig *g, Group *grp, int ng, int maxG, void *space, Group *own)
{
    GrpJob j;
    int i, k, by;
    GrpBegin(&j, g->m.tri, g->nt, own, g->nt + 1, g->of, space);
    while (GrpStep(&j) && j.phase != GRP_TOUCH) {}
    SeeBegin(&g->m);
    while (SeeSplit(&g->m) > 0) {}
    j.mesh = &g->m;
    while (GrpStep(&j)) {}
    if (ng < 1 || ng + j.ng - 1 > maxG) return 0;
    by = ng - 1, g->g0 = ng, g->ng = j.ng - 1;
    for (i = 1; i < j.ng; ++i) {
        Group *const q = &grp[by + i];
        *q = own[i];
        if (q->parent) q->parent += by;
        if (q->next) q->next += by;
        if (q->base) q->base += by;  // v4.7.0 FOOT (none: no collision is asked here)
    }
    for (i = 0; i < g->nt; ++i) if (g->of[i]) g->of[i] = (unsigned short)(g->of[i] + by);
    for (i = g->g0; i < g->g0 + g->ng; ++i)
        for (k = 1; k < ng; ++k) {
            const int wall = grp[i].kind == GRP_WALL ? i : k, on = wall == i ? k : i;
            if (grp[wall].kind != GRP_WALL || grp[on].kind != GRP_THING || grp[on].parent || grp[on].next || !GrpOnWall(&grp[wall], &grp[on])) continue;
            grp[on].parent = wall;
        }
    return ng + g->ng;
}
#endif
