// v3.91 STAIRS: the floor the fog lies on (Low Mist, Ground Fog, the thicker air overhead, the layers' soft ends). Pure: no game, no
// Direct3D; src\fog.inc feeds it, test\fogfloor_sim_test.c tests it. Until v3.91 the layer lay at her feet, so it climbed the stairs with her.
//
// FflBuild reads the room's collision file once (0x12F6D70: magic 0xFF11, a box tree with polygon lists), lays every polygon she could
// stand on over a grid, joins cells she can walk between (a stair's step at most) into zones and finds each zone's REAL floors: level, of
// 7 square metres or more, not a landing or a tread; a storey apart from the one below (FflLayers has the rule). A zone with too little
// level floor (the Forest, a spiral stair) is open ground.
// FflStep, once a drawn frame: the layer lies on the highest real floor at or under her feet and does not move there. It changes to
// another floor by fading out and in (FFL_FADE_S each), never by sliding; after a door, a load, a teleport or a cut it is right at once.
// On open ground, or with nothing known, it follows her feet, calmly.
#ifndef FOGFLOOR_SIM_H
#define FOGFLOOR_SIM_H
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define FFL_CELL 40.0f        // a grid cell, units (188 a metre); a larger room: larger cells, at most ...
#define FFL_SIDE 200          // ... this many a side
#define FFL_ENT 36000         // cells with a floor in them (one for each storey); the largest room has 26 222
#define FFL_ZONES 64
#define FFL_LAYERS 16         // real floors in one zone (the Building's stairwell has 12)
#define FFL_STEP 64.0f        // walkable: neighbour cells at most this far apart in height (stair treads: 32 to 40, two in a cell)
#define FFL_ZONE_MIN 8        // a zone has at least this many cells
#define FFL_BIG 25e4f         // a real floor, square units (7 square metres; the largest landing has 22e4)
#define FFL_LARGE 100e4f      // ... and one that need not be a storey up to have a layer of its own
#define FFL_BOTTOM 3e4f       // the floor at the very foot of a stair may be this small: never a walk down into the mist's inside
#define FFL_KERB 60.0f        // floors no further apart are one floor
#define FFL_LARGE_H 120.0f
#define FFL_STOREY 200.0f
#define FFL_OPEN 0.45f        // less of the zone than this on real floors: open ground (the game: open rooms 0 .. 0.38, the others 0.50 and up)
#define FFL_UP 8.0f           // she has arrived on a floor: her feet this near below it
#define FFL_DOWN 70.0f        // she has left it downwards (two steps)
#define FFL_FADE_S 0.5f       // out, and in again
#define FFL_FADE_DOWN_S 0.25f // out when she has gone down under it: she is in what it hides
#define FFL_CALM_S 1.2f       // open ground: the time the layer takes to follow
#define FFL_CALM_OVER 40.0f   // ... at most this far over her feet, and ...
#define FFL_CALM_UNDER 70.0f  // ... under them
#define FFL_JUMP 150.0f       // she moved this far since the last frame: a teleport
#define FFL_GAP_S 0.5f        // no frame for this long: at once

typedef struct { float y; int next; short zone, flat; } FflEnt;
typedef struct { float y[FFL_LAYERS]; int n, even; float held; } FflZone;  // y: from the lowest up (world y grows downward); even: one floor and nothing else
typedef struct {
    int ok, nx, nz, nEnt, nZone, polys, dropped;  // ok 0: nothing known about this room's floor
    float x0, z0, cell;
    int head[FFL_SIDE * FFL_SIDE];
    FflEnt e[FFL_ENT];
    FflZone zone[FFL_ZONES];
} FflRoom;

static int FflFin(float x) { return x == x && fabsf(x) < 1e6f; }
// one polygon (corners of 4 floats; the reversed bit as the game's CollPolyGetPlane reads it). pass 0: the room's extent; 1: into the grid
static void FflPoly(FflRoom *r, const float *v, int k, int rev, int pass, float ext[4])
{
    float n[3] = { 0, 0, 0 }, l, lo[2] = { 1e9f, 1e9f }, hi[2] = { -1e9f, -1e9f };
    int i, j, a0, a1, b0, b1;
    for (i = 0; i < k; ++i)
        if (!FflFin(v[4 * i]) || !FflFin(v[4 * i + 1]) || !FflFin(v[4 * i + 2])) return;
    for (i = 1; i + 1 < k; ++i) {
        const float *p = v + 4 * i, *q = p + 4, a[3] = { p[0] - v[0], p[1] - v[1], p[2] - v[2] }, b[3] = { q[0] - v[0], q[1] - v[1], q[2] - v[2] };
        n[0] += a[1] * b[2] - a[2] * b[1], n[1] += a[2] * b[0] - a[0] * b[2], n[2] += a[0] * b[1] - a[1] * b[0];
    }
    l = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    if (!(l > 2.0f)) return;
    l = rev ? -1.0f / l : 1.0f / l, n[0] *= l, n[1] *= l, n[2] *= l;
    if (!(n[1] < -0.5f)) return;  // (up is -y: walls, ceilings and undersides are not floor)
    for (i = 0; i < k; ++i)
        for (j = 0; j < 2; ++j) {
            const float c = v[4 * i + 2 * j];
            lo[j] = c < lo[j] ? c : lo[j], hi[j] = c > hi[j] ? c : hi[j];
        }
    if (!pass) {
        for (j = 0; j < 2; ++j) ext[j] = lo[j] < ext[j] ? lo[j] : ext[j], ext[2 + j] = hi[j] > ext[2 + j] ? hi[j] : ext[2 + j];
        ++r->polys;
        return;
    }
    a0 = (int)((lo[0] - r->x0) / r->cell), a1 = (int)((hi[0] - r->x0) / r->cell), b0 = (int)((lo[1] - r->z0) / r->cell), b1 = (int)((hi[1] - r->z0) / r->cell);
    a1 = a1 < r->nx ? a1 : r->nx - 1, b1 = b1 < r->nz ? b1 : r->nz - 1;
    for (i = a0; i <= a1; ++i)
        for (j = b0; j <= b1; ++j) {
            const float x = r->x0 + ((float)i + 0.5f) * r->cell, z = r->z0 + ((float)j + 0.5f) * r->cell;
            int q, s = 0, *h = &r->head[j * r->nx + i], o;
            float y;
            for (q = 0; q < k; ++q) {
                const float *p = v + 4 * q, *t = v + 4 * ((q + 1) % k), c = (t[0] - p[0]) * (z - p[2]) - (t[2] - p[2]) * (x - p[0]);
                if (fabsf(c) < 1e-3f) continue;
                if (!s) s = c > 0.0f ? 1 : -1;
                else if ((c > 0.0f) != (s > 0)) break;
            }
            if (q < k) continue;
            y = n[1] < -0.9999f ? v[1] : v[1] - (n[0] * (x - v[0]) + n[2] * (z - v[2])) / n[1];
            for (o = *h; o >= 0; o = r->e[o].next)
                if (fabsf(r->e[o].y - y) < 1.0f) break;
            if (o >= 0) continue;
            if (r->nEnt >= FFL_ENT) { ++r->dropped; continue; }
            r->e[r->nEnt].y = y, r->e[r->nEnt].zone = -1, r->e[r->nEnt].flat = n[1] < -0.98f, r->e[r->nEnt].next = *h, *h = r->nEnt++;
        }
}
// every polygon of the file. size: how much of it may be read (0: not known, the caller guards the reads). 0 = not a collision file
static int FflWalk(FflRoom *r, const unsigned char *f, unsigned size, int pass, float ext[4])
{
    const unsigned char *st[256];
    const unsigned lim = size ? size : 0x4000000u;
    int n = 0, nodes = 0, polys = 0;
#define FFL_IN(p, k) ((size_t)((p) - f) + (size_t)(k) <= lim)
    if (!f || !FFL_IN(f, 16) || *(const unsigned short *)f != 0xFF11) return 0;
    st[n++] = f + *(const int *)(f + 4);
    while (n > 0) {
        const unsigned char *t = st[--n], *p;
        int c, i;
        if (t < f || !FFL_IN(t, 0x28) || ++nodes > 8192) return 0;
        c = *(const int *)(t + 0x20), p = t + 0x20 + *(const int *)(t + 0x24);
        for (i = 0; i < c; ++i) {
            const int k = p < f || !FFL_IN(p, 16) ? 0 : p[12];
            if (k < 3 || !FFL_IN(p, 16 * k) || ++polys > 60000) return 0;
            FflPoly(r, (const float *)p, k, p[16 * k - 3] & 4, pass, ext), p += 16 * k;
        }
        c = *(const int *)(t + 12);
        if (c < 0 || c > 256 - n || !FFL_IN(t, 0x28 + 4 * c)) return 0;
        for (i = 0; i < c; ++i) st[n++] = t + *(const int *)(t + 0x28 + 4 * i);
    }
#undef FFL_IN
    return 1;
}
static int FflCmp(const void *a, const void *b) { const float x = *(const float *)a, y = *(const float *)b; return x < y ? 1 : x > y ? -1 : 0; }  // the lowest first
// a zone's real floors from its level cells' heights (n of cells; ys sorted from the lowest up, m of them)
static void FflLayers(const float *ys, int m, int cells, float a1, FflZone *z)
{
    struct { float y, a; } F[2 * FFL_LAYERS], t;
    float low = 0.0f, held = 0.0f;
    int i, j, k, nf = 0;
    memset(z, 0, sizeof *z);
    for (i = 0; i < m;) {  // the largest groups of cells within 8 units, each at its commonest height
        int best = i, bn = 0, e = i;
        for (j = i; j < m && ys[i] - ys[j] < 8.0f; ++j) {  // (from here: is there a larger group that begins within this one?)
            while (e < m && ys[j] - ys[e] <= 8.0f) ++e;
            if (e - j > bn) bn = e - j, best = j;
        }
        if (nf < 2 * FFL_LAYERS && ((float)bn * a1 >= FFL_BIG || (nf == 0 && (float)bn * a1 >= FFL_BOTTOM) || 2 * bn >= cells)) {
            float y = ys[best];
            int run = 0, most = 0;
            for (k = best; k < best + bn; ++k) {
                run = k > best && ys[k - 1] - ys[k] < 0.01f ? run + 1 : 1;
                if (run > most) most = run, y = ys[k];
            }
            F[nf].y = y, F[nf++].a = (float)bn * a1;
        }
        i = best + bn > i ? best + bn : i + 1;
    }
    for (i = 0; i < m; ++i) {
        for (j = 0; j < nf && fabsf(ys[i] - F[j].y) > 8.0f; ++j) {}
        held += j < nf ? a1 : 0.0f;
    }
    z->held = held / ((float)cells * a1);
    if (!nf || z->held < FFL_OPEN) return;  // open ground
    // which of them have a layer: a kerb: the larger of the two; then a storey's height, or a large floor FFL_LARGE_H up, or one three times as large
    t = F[0], low = t.y;
    for (i = 1; i <= nf; ++i) {
        const float d = i < nf ? t.y - F[i].y : 1e9f;
        if (i < nf && low - F[i].y <= FFL_KERB) {
            if (F[i].a > t.a) t = F[i];
            continue;
        }
        if (i < nf && !(d >= FFL_STOREY || (d >= FFL_LARGE_H && F[i].a >= FFL_LARGE) || F[i].a >= 3.0f * t.a)) continue;
        if (z->n < FFL_LAYERS) z->y[z->n++] = t.y;
        if (i < nf) t = F[i], low = t.y;
    }
    for (i = j = 0; i < m; ++i) j += z->n == 1 && fabsf(ys[i] - z->y[0]) <= 8.0f;
    z->even = z->n == 1 && (float)j >= 0.97f * (float)cells;
}
static int FflBuild(FflRoom *r, const unsigned char *file, unsigned size)
{
    static int s_q[FFL_ENT];      // (game thread only)
    static float s_y[FFL_ENT];
    float ext[4] = { 1e9f, 1e9f, -1e9f, -1e9f }, w, step;
    int i, pass;
    r->ok = r->nEnt = r->nZone = r->polys = r->dropped = r->nx = r->nz = 0;
    if (!FflWalk(r, file, size, 0, ext) || !r->polys) return 0;
    w = ext[2] - ext[0] > ext[3] - ext[1] ? ext[2] - ext[0] : ext[3] - ext[1];
    r->x0 = ext[0], r->z0 = ext[1], r->cell = w / (float)(FFL_SIDE - 1) > FFL_CELL ? w / (float)(FFL_SIDE - 1) : FFL_CELL;
    r->nx = (int)((ext[2] - ext[0]) / r->cell) + 1, r->nz = (int)((ext[3] - ext[1]) / r->cell) + 1;
    if (r->nx > FFL_SIDE || r->nz > FFL_SIDE) return 0;
    for (i = 0; i < r->nx * r->nz; ++i) r->head[i] = -1;
    if (!FflWalk(r, file, size, 1, ext) || r->dropped) return 0;
    step = FFL_STEP * r->cell / FFL_CELL, step = step < 100.0f ? step : 100.0f;
    for (pass = 0; pass < r->nEnt; ++pass) {  // the zones (s_q: the cells of this one; the cell's place is found again through s_at)
        static int s_at[FFL_ENT];
        int n = 0, k, m = 0;
        if (!pass)
            for (i = 0; i < r->nx * r->nz; ++i)
                for (k = r->head[i]; k >= 0; k = r->e[k].next) s_at[k] = i;
        if (r->e[pass].zone != -1) continue;
        s_q[n++] = pass, r->e[pass].zone = -2;
        for (k = 0; k < n; ++k) {
            const int at = s_at[s_q[k]], x = at % r->nx, z = at / r->nx;
            int d, o;
            for (d = 0; d < 4; ++d) {
                const int x2 = x + (d == 0) - (d == 1), z2 = z + (d == 2) - (d == 3);
                if (x2 < 0 || z2 < 0 || x2 >= r->nx || z2 >= r->nz) continue;
                for (o = r->head[z2 * r->nx + x2]; o >= 0; o = r->e[o].next)
                    if (r->e[o].zone == -1 && fabsf(r->e[o].y - r->e[s_q[k]].y) <= step) r->e[o].zone = -2, s_q[n++] = o;
            }
        }
        if (n < FFL_ZONE_MIN || r->nZone >= FFL_ZONES) continue;
        for (k = 0; k < n; ++k) {
            r->e[s_q[k]].zone = (short)r->nZone;
            if (r->e[s_q[k]].flat) s_y[m++] = r->e[s_q[k]].y;
        }
        qsort(s_y, m, sizeof s_y[0], FflCmp);
        FflLayers(s_y, m, n, r->cell * r->cell, &r->zone[r->nZone++]);
    }
    return r->ok = 1;
}
// the zone she stands in (-1: no floor known there)
static int FflZoneAt(const FflRoom *r, const float p[3])
{
    float best = FFL_STEP * 1.25f;
    int i, j, o, z = -1, ring;
    if (!r->ok) return -1;
    for (ring = 0; ring < 2 && z < 0; ++ring) {
        const int x = (int)floorf((p[0] - r->x0) / r->cell), k = (int)floorf((p[2] - r->z0) / r->cell);
        for (i = x - ring; i <= x + ring; ++i)
            for (j = k - ring; j <= k + ring; ++j) {
                if (i < 0 || j < 0 || i >= r->nx || j >= r->nz) continue;
                for (o = r->head[j * r->nx + i]; o >= 0; o = r->e[o].next)
                    if (r->e[o].zone >= 0 && fabsf(r->e[o].y - p[1]) < best) best = fabsf(r->e[o].y - p[1]), z = r->e[o].zone;
            }
    }
    return z;
}

typedef struct {
    int live;                     // 0: the next step is at once
    int zone, at;                 // where she is; the layer's floor in that zone (-1: her feet, open ground)
    float feet[3], y0;            // her feet at the last step; that floor's own height
    float y;                      // the layer's world height ...
    float k;                      // ... its strength, 0 .. 1 (below 1 only while it changes over) ...
    int above;                    // ... and 1: there is another floor under it (a stairwell: no solid mist down there)
    int cuts, fades;              // counted for the log
} FflState;
static float FflEase(float t) { return !(t > 0.0f) ? 0.0f : t >= 1.0f ? 1.0f : t * t * (3.0f - 2.0f * t); }
// the floor for feet at height y: cur = the present one (-1: none)
static int FflPick(const FflZone *z, float y, int cur)
{
    int i, best = -1;
    for (i = 0; i < z->n; ++i)
        if (y <= z->y[i] + (i == cur ? FFL_DOWN : cur < 0 ? FFL_KERB + 2.0f : i > cur ? FFL_UP : FFL_DOWN)) best = i;
    return best;
}
// the layer's height on floor y0: that floor; to the bit her feet while she stands on it (in a room with nothing else a little further
// off too: Room 302's first person has her position 15 units over it), so there the picture is what it was
static float FflSettle(float y0, float feet, int even)
{
    const float d = feet - y0, a = even ? 20.0f : 1.0f, q = (fabsf(d) - a) / (even ? 20.0f : 2.0f);
    return !(q > 0.0f) ? feet : y0 + d * (1.0f - FflEase(q));
}
// one drawn frame. cut: a new room, a load, a cut-scene: at once. dt: seconds since the last step
static void FflStep(FflState *s, const FflRoom *r, const float feet[3], int cut, float dt)
{
    const float dx = feet[0] - s->feet[0], dy = feet[1] - s->feet[1], dz = feet[2] - s->feet[2];
    int z, to, over;
    if (!(dt >= 0.0f)) dt = 0.0f;
    if (!s->live || cut || dt > FFL_GAP_S || !(dx * dx + dy * dy + dz * dz < FFL_JUMP * FFL_JUMP)) cut = 1, s->zone = -1, s->at = -1, s->k = 1.0f, ++s->cuts;
    memcpy(s->feet, feet, sizeof s->feet), s->live = 1;
    z = FflZoneAt(r, feet), over = z >= 0 && z != s->zone && !cut;
    if (z < 0) z = s->zone;
    to = z >= 0 ? FflPick(&r->zone[z], feet[1], !over ? s->at : -1) : -1;
    if (cut || (z == s->zone && to == s->at) || (to >= 0 && fabsf(r->zone[z].y[to] - s->y) <= 3.0f)) {
        const int fresh = cut || (s->at < 0) != (to < 0);
        s->zone = z, s->at = to;
        if (to >= 0) s->y0 = r->zone[z].y[to], s->above = to > 0, s->y = FflSettle(s->y0, feet[1], r->zone[z].even);
        else if (fresh) s->y = feet[1], s->above = 0;
        s->k += dt / FFL_FADE_S;
    } else if ((s->k -= dt / (s->at >= 0 && feet[1] > s->y0 ? FFL_FADE_DOWN_S : FFL_FADE_S)) <= 0.0f) {  // faded out: over there from the next step on
        s->zone = z, s->at = to, s->k = 0.0f, ++s->fades;
        if (to >= 0) s->y0 = r->zone[z].y[to], s->above = to > 0, s->y = FflSettle(s->y0, feet[1], r->zone[z].even);
        else s->y = feet[1], s->above = 0;
        return;
    }
    s->k = s->k < 0.0f ? 0.0f : s->k > 1.0f ? 1.0f : s->k;
    if (s->at < 0 && !cut) {  // open ground: calmly
        float d = feet[1] - s->y;
        d *= expf(-dt / FFL_CALM_S), d = d > FFL_CALM_OVER ? FFL_CALM_OVER : d < -FFL_CALM_UNDER ? -FFL_CALM_UNDER : d;
        s->y = fabsf(d) < 0.25f ? feet[1] : feet[1] - d;
    }
}
#endif
