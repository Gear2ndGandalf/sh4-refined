// dark_mesh_sim.h - v3.91 MESH: a finer copy of a room part, pure rules (test\dark_mesh_test.c). No Windows, no device, no game address.
//
// The Darkness lights the corners of triangles (dark_sim.h). A floor triangle whose corners all lie outside a light's reach stays black in its
// middle, at the player's feet. So a part with long edges is drawn from a copy of its own mesh in which every edge longer than DM_EDGE is cut in
// the middle, again and again, until no piece is longer.
//   * Whether and where an edge is cut depends on nothing but the places of its own two ends. Two triangles, or two parts, that share an edge
//     therefore cut it at the same places, to the bit: no crack opens.
//   * A triangle is cut at its longest long edge first (equal lengths: by the places of the ends), so two triangles that lie on each other (a
//     stain part over a floor part) are cut alike as well.
//   * Everything of a new corner (place, baked colour, texture place, normal) is the mean of the two ends: with a shader that is even over the
//     triangle nothing changes. The colour is carried as a fraction and rounded once at the end.
//   * Triangles keep their order (parts that are blended) and their winding (parts with the cull flag).
// An edge is only cut where a light of the player's can come: near the floors she can walk on (DmReach, from the room's collision file, the same
// for all parts of the room, so the rule above still holds). A Forest room is mostly hills and trees nobody gets near.
#ifndef DARK_MESH_SIM_H
#define DARK_MESH_SIM_H
#include "dark_sim.h"
#include "fogfloor_sim.h"      // FflWalk: the polygons of a collision file

#ifndef DM_EDGE
#define DM_EDGE 250.0f
#endif
#define DM_REACH 650.0f        // so near a place where she can be at hip height (made for a reach of 700; v3.91.2 LANT2: measured at 750 and 1300, it is enough: test\dark_mesh_test.c)
#define DM_HIP 185.0f
#define DM_FAR 12000.0f        // a backdrop, never cut
#define DM_INNER 0.29f         // a point inside a triangle is at most this share of its longest side away from a side
#define DM_VMAX 65535          // vertices of one part (16-bit indices)
#define DM_IMAX 655360         // indices of one part
#define DM_HASH 0x20000        // places for cut edges (a power of two, twice DM_VMAX)
#define DM_STACK 128
#define DM_DEEP 14.0f          // a corner this deep makes no more cuts: beside a long side that is not cut (out of reach) the pieces would never end

static float DmF(const unsigned char *p) { float v; memcpy(&v, p, 4); return v; }
static float DmLen2(const float *a, const float *b)  // the same for (a, b) and (b, a)
{
    const float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];
    return x * x + y * y + z * z;
}
// ---------------------------------------------------------------- where she can be
#define DM_SIDE 128            // cells a side, the largest cell that takes the room in, at least DM_CELL
#define DM_CELL 80.0f
#define DM_FINE 60.0f          // the grid the polygons are laid over first (the fog's is 40; a stair is found by some of its treads)
typedef struct {
    int ok, nx, nz;            // ok 0: no floor she can walk on (a picture room of a cut-scene, a title): nothing is cut
    float x0, z0, cell;
    float lo[DM_SIDE * DM_SIDE], hi[DM_SIDE * DM_SIDE];      // the floors' heights near the nearest floor cell
    short sx[DM_SIDE * DM_SIDE], sz[DM_SIDE * DM_SIDE];      // that cell (sx -1: none)
} DmReach;
static void DmNear(DmReach *r, int i, int j, int i2, int j2)  // does the neighbour know a nearer floor cell
{
    const int a = j * r->nx + i, b = j2 * r->nx + i2;
    int x, z, x2, z2;
    if (i2 < 0 || j2 < 0 || i2 >= r->nx || j2 >= r->nz || r->sx[b] < 0) return;
    x2 = r->sx[b] - i, z2 = r->sz[b] - j;
    if (r->sx[a] >= 0) {
        x = r->sx[a] - i, z = r->sz[a] - j;
        if (x * x + z * z <= x2 * x2 + z2 * z2) return;
    }
    r->sx[a] = r->sx[b], r->sz[a] = r->sz[b];
}
// from the collision file in three steps (0, 1, 2: one a picture); tmp: working space for steps 0 and 1. 0 = nothing known
static int DmReachStep(DmReach *r, FflRoom *tmp, const unsigned char *file, unsigned size, int step, float ext[4])
{
    int i, j, k;
    if (step == 0) {
        float w;
        r->ok = 0;
        ext[0] = ext[1] = 1e9f, ext[2] = ext[3] = -1e9f;
        tmp->ok = tmp->nEnt = tmp->nZone = tmp->polys = tmp->dropped = 0;
        if (!FflWalk(tmp, file, size, 0, ext) || !tmp->polys) return 0;
        w = ext[2] - ext[0] > ext[3] - ext[1] ? ext[2] - ext[0] : ext[3] - ext[1];
        tmp->x0 = ext[0], tmp->z0 = ext[1], tmp->cell = w / (float)(FFL_SIDE - 1) > DM_FINE ? w / (float)(FFL_SIDE - 1) : DM_FINE;
        tmp->nx = (int)((ext[2] - ext[0]) / tmp->cell) + 1, tmp->nz = (int)((ext[3] - ext[1]) / tmp->cell) + 1;
        if (tmp->nx > FFL_SIDE || tmp->nz > FFL_SIDE) return 0;
        for (i = 0; i < tmp->nx * tmp->nz; ++i) tmp->head[i] = -1;
        r->cell = w / (float)(DM_SIDE - 1) > DM_CELL ? w / (float)(DM_SIDE - 1) : DM_CELL;
        r->x0 = ext[0], r->z0 = ext[1], r->nx = (int)((ext[2] - ext[0]) / r->cell) + 1, r->nz = (int)((ext[3] - ext[1]) / r->cell) + 1;
        return 1;
    }
    if (step == 1) return FflWalk(tmp, file, size, 1, ext) && tmp->nEnt > 0;  // (a full list, dropped: the floors it has stand close enough)
    for (i = 0; i < r->nx * r->nz; ++i) r->sx[i] = r->sz[i] = -1, r->lo[i] = 1e9f, r->hi[i] = -1e9f;
    for (j = 0; j < tmp->nz; ++j)
        for (i = 0; i < tmp->nx; ++i)
            for (k = tmp->head[j * tmp->nx + i]; k >= 0; k = tmp->e[k].next) {
                int a = (int)(((float)i + .5f) * tmp->cell / r->cell), b = (int)(((float)j + .5f) * tmp->cell / r->cell), o;
                a = a < r->nx ? a : r->nx - 1, b = b < r->nz ? b : r->nz - 1, o = b * r->nx + a;
                r->sx[o] = (short)a, r->sz[o] = (short)b;
                if (tmp->e[k].y < r->lo[o]) r->lo[o] = tmp->e[k].y;
                if (tmp->e[k].y > r->hi[o]) r->hi[o] = tmp->e[k].y;
            }
    for (j = 0; j < r->nz; ++j) {  // the nearest floor cell of every cell: down, then up
        for (i = 0; i < r->nx; ++i) DmNear(r, i, j, i - 1, j), DmNear(r, i, j, i - 1, j - 1), DmNear(r, i, j, i, j - 1), DmNear(r, i, j, i + 1, j - 1);
        for (i = r->nx - 1; i >= 0; --i) DmNear(r, i, j, i + 1, j);
    }
    for (j = r->nz - 1; j >= 0; --j) {
        for (i = r->nx - 1; i >= 0; --i) DmNear(r, i, j, i + 1, j), DmNear(r, i, j, i + 1, j + 1), DmNear(r, i, j, i, j + 1), DmNear(r, i, j, i - 1, j + 1);
        for (i = 0; i < r->nx; ++i) DmNear(r, i, j, i - 1, j);
    }
    return r->ok = 1;
}
static float DmAway2(const DmReach *r, const float *p)  // how far (squared) a place is from where a light of hers can be
{
    const float fx = (p[0] - r->x0) / r->cell, fz = (p[2] - r->z0) / r->cell;
    int i = fx > 0.0f ? fx < (float)r->nx ? (int)fx : r->nx - 1 : 0, j = fz > 0.0f ? fz < (float)r->nz ? (int)fz : r->nz - 1 : 0, o = j * r->nx + i;
    float x, z, y;
    if (r->sx[o] < 0) return 1e12f;
    x = fabsf(fx - (float)r->sx[o] - .5f) - .5f, z = fabsf(fz - (float)r->sz[o] - .5f) - .5f;
    x = x > 0.0f ? x * r->cell : 0.0f, z = z > 0.0f ? z * r->cell : 0.0f;
    o = r->sz[o] * r->nx + r->sx[o];
    y = p[1] < r->lo[o] - DM_HIP ? r->lo[o] - DM_HIP - p[1] : p[1] > r->hi[o] - DM_HIP ? p[1] - r->hi[o] + DM_HIP : 0.0f;
    return x * x + y * y + z * z;
}

static int DmLess(const float *a, const float *b)
{
    int i;
    for (i = 0; i < 3; ++i) if (a[i] != b[i]) return a[i] < b[i];
    return 0;
}
// ---------------------------------------------------------------- a part
typedef struct { float p[3], c[4], t[2], n[3], deep; } DmV;     // c: blue, green, red, alpha, 0 .. 255; deep: how many cuts made it (the game's own corners: 0)
typedef struct { unsigned key; unsigned short mid, gen; } DmE;
enum { DMS_SCAN, DMS_COPY, DMS_CUT, DMS_DONE, DMS_PLAIN, DMS_BAD };  // DmStep: at work (3), ready, no long edge, not one we can read
typedef struct {
    int state, why;                // DMS_* (DM_COPY is a word of wingdi.h)
    const DmReach *reach;          // set by the caller (NULL: every place counts)
    const unsigned char *vtx, *nrm;
    const unsigned short *idx;
    int nv0, ni0, at;              // the game's; how far
    int nv, ni;                    // the copy's
    int sp;
    unsigned gen;
    unsigned short st[DM_STACK][3];
    DmE e[DM_HASH];
    DmV v[DM_VMAX];
    unsigned short ix[DM_IMAX];
} DmJob;                           // about 5.8 MB, only while a room is being cut

// is a side cut: by its own two ends alone. d: its length, squared
static int DmLong(const DmReach *r, const float *a, const float *b, float d)
{
    float l, w;
    int i, n;
    if (!(d > DM_EDGE * DM_EDGE && d < DM_FAR * DM_FAR)) return 0;  // (not a number: no)
    if (!r) return 1;
    if (!r->ok) return 0;
    if (DmLess(b, a)) { const float *const h = a; a = b, b = h; }  // (the same places for both triangles of a side)
    l = sqrtf(d), w = DM_REACH + DM_INNER * l, n = (int)(l / 200.0f) + 1;
    for (i = 0; i <= n; ++i) {
        const float t = (float)i / (float)n, p[3] = { a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t };
        if (DmAway2(r, p) < w * w) return 1;
    }
    return 0;
}
// which side of a triangle is cut: 0 = p0 p1, 1 = p1 p2, 2 = p2 p0; -1 = none
static int DmSide(const DmReach *r, const float *p0, const float *p1, const float *p2, const float *deep)  // deep: the three corners' (NULL: 0)
{
    const float *const p[4] = { p0, p1, p2, p0 };
    int i, best = -1;
    float bd = 0.0f;
    for (i = 0; i < 3; ++i) {
        const float d = DmLen2(p[i], p[i + 1]);
        if (d < bd || (deep && (deep[i] >= DM_DEEP || deep[(i + 1) % 3] >= DM_DEEP)) || !DmLong(r, p[i], p[i + 1], d)) continue;
        if (best >= 0 && d == bd) {  // as long as the best: the one with the smaller ends
            const float *a = p[i], *b = p[i + 1], *s = p[best], *t = p[best + 1], *h;
            if (DmLess(b, a)) h = a, a = b, b = h;
            if (DmLess(t, s)) h = s, s = t, t = h;
            if (!(DmLess(a, s) || (!DmLess(s, a) && DmLess(b, t)))) continue;
        }
        best = i, bd = d;
    }
    return best;
}
static void DmStart(DmJob *j, const unsigned char *part)
{
    const unsigned char *const r = part + DsI(part + 8);
    DsMesh m;
    const int no = DsI(r + 0x7C);
    j->state = DMS_BAD, j->why = 1, j->at = j->nv = j->ni = j->sp = 0;
    if (!DsMeshOf(part, &m) || (no && DsI(r + 0x6C) != 12) || no < 0) return;
    j->vtx = m.vtx, j->idx = m.idx, j->nv0 = m.nv, j->ni0 = m.ni, j->nrm = no ? r + 0x48 + no : NULL;
    if (m.nv > DM_VMAX) return;
    j->gen = (j->gen + 1) & 0xFFFF;
    if (!j->gen) memset(j->e, 0, sizeof j->e), j->gen = 1;
    j->state = DMS_SCAN;
}
static int DmStop(DmJob *j, int why) { return j->why = why, j->state = DMS_BAD; }
static void DmPut(DmJob *j, int a) { j->ix[j->ni++] = (unsigned short)a; }
static void DmTri(DmJob *j, int a, int b, int c)  // one more triangle for the strip (room for 5 indices is there)
{
    const int n = j->ni, odd = n & 1, p = n ? j->ix[n - 2] : -1, q = n ? j->ix[n - 1] : -1;
    const int t[5] = { a, b, c, a, b };
    int i;
    for (i = 0; n && i < 3; ++i)      // it hangs on the last side
        if (odd ? t[i] == q && t[i + 1] == p : t[i] == p && t[i + 1] == q) { DmPut(j, t[i + 2]); return; }
    for (i = 0; n && i < 3; ++i)      // on the last corner
        if (t[i + odd] == q) { DmPut(j, q), DmPut(j, t[i + 1 - odd]), DmPut(j, odd ? t[(i + 2) % 3] : t[i + 2]); return; }
    if (n) DmPut(j, q), DmPut(j, odd ? b : a);
    DmPut(j, odd ? b : a), DmPut(j, odd ? a : b), DmPut(j, c);
}
static int DmMid(DmJob *j, int a, int b)  // the corner in the middle of a side; -1: too many
{
    const unsigned lo = (unsigned)(a < b ? a : b), hi = (unsigned)(a < b ? b : a), key = hi << 16 | lo;
    unsigned h = key * 2654435761u >> 15;
    const float *x, *y;
    float *z;
    int i;
    for (; j->e[h].gen == j->gen; h = (h + 1) & (DM_HASH - 1)) if (j->e[h].key == key) return j->e[h].mid;
    if (j->nv >= DM_VMAX) return -1;
    j->e[h].key = key, j->e[h].gen = (unsigned short)j->gen, j->e[h].mid = (unsigned short)j->nv;
    x = j->v[a].p, y = j->v[b].p, z = j->v[j->nv].p;
    for (i = 0; i < (int)(sizeof(DmV) / 4); ++i) z[i] = (x[i] + y[i]) * 0.5f;
    j->v[j->nv].deep = (j->v[a].deep > j->v[b].deep ? j->v[a].deep : j->v[b].deep) + 1.0f;
    return j->nv++;
}
// go on for about `work` small pieces of work (a triangle each); returns the state
static int DmStep(DmJob *j, int work)
{
    int i, k;
    for (; work > 0; --work) {
        if (j->state == DMS_SCAN) {  // is there a long side at all
            const unsigned short *const t = j->idx + j->at;
            if (j->at + 2 >= j->ni0) return j->state = DMS_PLAIN;
            if (t[0] >= j->nv0 || t[1] >= j->nv0 || t[2] >= j->nv0) return DmStop(j, 2);
            if (t[0] != t[1] && t[1] != t[2] && t[0] != t[2]) {
                float p[3][3];
                for (k = 0; k < 3; ++k) memcpy(p[k], j->vtx + 24 * t[k], 12);
                if (DmSide(j->reach, p[0], p[1], p[2], NULL) >= 0) { j->state = DMS_COPY, j->at = 0; continue; }
            }
            ++j->at;
        } else if (j->state == DMS_COPY) {
            const unsigned char *const s = j->vtx + 24 * j->at;
            DmV *const o = &j->v[j->at];
            for (i = 0; i < 3; ++i) {
                o->p[i] = DmF(s + 4 * i), o->n[i] = j->nrm ? DmF(j->nrm + 12 * j->at + 4 * i) : 0.0f;
                if (!(fabsf(o->p[i]) < 1.0e6f)) return DmStop(j, 3);
            }
            for (i = 0; i < 4; ++i) o->c[i] = (float)s[12 + i];
            o->t[0] = DmF(s + 16), o->t[1] = DmF(s + 20), o->deep = 0.0f;
            if (++j->at == j->nv0) j->nv = j->nv0, j->at = 0, j->state = DMS_CUT;
        } else if (j->state == DMS_CUT) {
            unsigned short *t;
            if (!j->sp) {
                const unsigned short *s;
                if (j->at + 2 >= j->ni0) return j->state = j->ni ? DMS_DONE : DMS_PLAIN;
                s = j->idx + j->at;
                if (s[0] >= j->nv0 || s[1] >= j->nv0 || s[2] >= j->nv0) return DmStop(j, 2);
                if (s[0] != s[1] && s[1] != s[2] && s[0] != s[2])
                    j->st[0][0] = s[j->at & 1], j->st[0][1] = s[~j->at & 1], j->st[0][2] = s[2], j->sp = 1;
                ++j->at;
                if (!j->sp) continue;
            }
            t = j->st[j->sp - 1];
            {
                const float deep[3] = { j->v[t[0]].deep, j->v[t[1]].deep, j->v[t[2]].deep };
                i = DmSide(j->reach, j->v[t[0]].p, j->v[t[1]].p, j->v[t[2]].p, deep);
            }
            if (i < 0) {
                if (j->ni + 5 > DM_IMAX) return DmStop(j, 4);
                DmTri(j, t[0], t[1], t[2]), --j->sp;
            } else {
                const int a = t[i], b = t[(i + 1) % 3], c = t[(i + 2) % 3], m = DmMid(j, a, b);
                if (m < 0 || j->sp >= DM_STACK) return DmStop(j, 4);
                t[0] = (unsigned short)m, t[1] = (unsigned short)b, t[2] = (unsigned short)c;
                t = j->st[j->sp++];
                t[0] = (unsigned short)a, t[1] = (unsigned short)m, t[2] = (unsigned short)c;
            }
        } else return j->state;
    }
    return j->state;
}
// the finished copy in the game's own two vertex layouts
static void DmOut(const DmJob *j, int from, int n, unsigned char *vtx, unsigned char *nrm)
{
    int i, k;
    for (i = from; i < from + n; ++i) {
        const DmV *const v = &j->v[i];
        if (vtx) {
            if (i < j->nv0) memcpy(vtx, j->vtx + 24 * i, 24);  // the game's own corners: its bytes
            else {
                memcpy(vtx, v->p, 12), memcpy(vtx + 16, v->t, 8);
                for (k = 0; k < 4; ++k) vtx[12 + k] = (unsigned char)(v->c[k] + 0.5f);
            }
            vtx += 24;
        }
        if (nrm) memcpy(nrm, v->n, 12), nrm += 12;
    }
}
#endif
