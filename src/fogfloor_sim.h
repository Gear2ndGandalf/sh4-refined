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
// v3.91.2 MISTW: FflStep now only says what is overhead of her (and stands in where a room's floors are not known). The mist itself lies in
// the world: FfdBuild makes a map of the room once (every level floor, every landing, the ground), and nothing of it follows her.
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

#define FFL_SOIL 0x80
typedef struct { float y; int next; short zone; unsigned char flat, sl; } FflEnt;  // v3.91.2 MISTW: + sl: its slope, degrees, and FFL_SOIL: earth or grass
typedef struct { float y[FFL_LAYERS]; int n, even; float held; } FflZone;  // y: from the lowest up (world y grows downward); even: one floor and nothing else
typedef struct {
    int ok, nx, nz, nEnt, nZone, polys, dropped;  // ok 0: nothing known about this room's floor
    float x0, z0, cell;
    int head[FFL_SIDE * FFL_SIDE];
    FflEnt e[FFL_ENT];
    FflZone zone[FFL_ZONES];
} FflRoom;

static int FflFin(float x) { return x == x && fabsf(x) < 1e6f; }
// v3.91.2 MISTW: the walls (pass 2 of FflWalk): their lines on the plan, from y0 (the top) to y1: a floor ends there, it does not end at an edge
#define FFL_WALLS 6000
#define FFL_WALL_H 200.0f     // lower: a railing
typedef struct { float a[2], b[2], y0, y1; } FflWall;
static FflWall g_fflWall[FFL_WALLS];  // (game thread only)
static int g_fflWalls;
static void FflWallPut(const float *v, int k)
{
    FflWall *w = &g_fflWall[g_fflWalls];
    float far_ = -1.0f;
    int i, j;
    if (g_fflWalls >= FFL_WALLS) return;
    w->y0 = 1e9f, w->y1 = -1e9f;
    for (i = 0; i < k; ++i) {
        w->y0 = v[4 * i + 1] < w->y0 ? v[4 * i + 1] : w->y0, w->y1 = v[4 * i + 1] > w->y1 ? v[4 * i + 1] : w->y1;
        for (j = 0; j < i; ++j) {
            const float dx = v[4 * i] - v[4 * j], dz = v[4 * i + 2] - v[4 * j + 2];
            if (dx * dx + dz * dz > far_) far_ = dx * dx + dz * dz, w->a[0] = v[4 * i], w->a[1] = v[4 * i + 2], w->b[0] = v[4 * j], w->b[1] = v[4 * j + 2];
        }
    }
    if (w->y1 - w->y0 >= FFL_WALL_H) ++g_fflWalls;
}
// one polygon (corners of 4 floats; the reversed bit as the game's CollPolyGetPlane reads it). pass 0: the room's extent; 1: into the grid
static void FflPoly(FflRoom *r, const float *v, int k, int rev, int pass, float ext[4])
{
    const int soil = (((const unsigned short *)(v + 4 * k))[-1] & 15) == 2 || (((const unsigned short *)(v + 4 * k))[-1] & 15) == 3;  // v3.91.2 MISTW: the surface's number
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
    if (pass == 2) {  // v3.91.2 MISTW
        if (fabsf(n[1]) < 0.3f) FflWallPut(v, k);
        return;
    }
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
            r->e[r->nEnt].y = y, r->e[r->nEnt].zone = -1, r->e[r->nEnt].flat = n[1] < -0.98f, r->e[r->nEnt].sl = (unsigned char)((int)(57.2958f * acosf(n[1] > -1.0f ? -n[1] : 1.0f) + 0.5f) | (soil ? FFL_SOIL : 0)), r->e[r->nEnt].next = *h, *h = r->nEnt++;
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
// ---------------------------------------------------------------- v3.91.2 MISTW: where in the room the mist lies
// The user: "Low Mist climbs to the top of the stairs. Try to have Low Mist exists on the floors of the worlds instead of following our player."
// FfdBuild turns FflBuild's cells into layers, once a room. A layer is a level height (a storey, a landing, a roof) or the ground (one height for
// every place), each with a map of how much mist lies there, 0 .. 255, soft at its edges. What a cell is, measured over all room files
// (staging\v3912in\NOTES_MISTW.md has the table):
//   sloped (3 degrees and up), one connected run: earth or grass (surface 2, 3): ground. Else a stair if it climbs FFD_CLIMB or more and is steep
//   (FFD_STEEP on average), or passes over itself (the Water Prison's spiral), or climbs FFD_LONG; else a large gentle ramp: ground.
//   level: a floor from 7 square metres, or any place 110 units wide both ways that she can walk to (a landing); treads that climb FFD_FLIGHT: a stair.
//   Furniture is nothing: the mist of the floor it stands on goes on round it.
#define FFD_SIDE 128             // the map's cells a side (at least FFL_CELL each), with FFD_END round the room
#define FFD_LAYERS 32
#define FFD_POOL 0x80000         // bytes for all maps of a room
#define FFD_CLIMB 60.0f
#define FFD_STEEP 13.0f          // the stairs without treads: 14 .. 55 degrees; the Forest's ground, a run's mean: 6 .. 14.3 and always earth or grass
#define FFD_LONG 500.0f          // (mz32: a ramp of 5 degrees that climbs 650: a piece of the same spiral)
#define FFD_OVER 0.3f            // this share of the run lies over itself (the spirals 0.88 .. 1.0, all others 0)
#define FFD_FLIGHT 90.0f
#define FFD_WIDE 110.0f
#define FFD_NARROW 200.0f        // the top of a wall, a ledge: no floor, however long (unless a stair leads to its zone or it belongs to 28 square metres)
#define FFD_TREAD 80.0f          // v3.95.1 MIST: a stair's tread is this deep at most (the game: 60 to 80)
#define FFD_LOW 150.0f           // a stair this high over a floor lies over its mist, not in it
#define FFD_SOFT 80.0f           // an edge is soft over about twice this, all of it on the floor's side: over a railing and on a stair there is nothing
#define FFD_BESIDE 120.0f
#define FFD_LITTLE 120000.0f      // a floor with less mist than this (3.4 square metres) has none ...
#define FFD_LITTLEUP 530000.0f    // ... nor a platform of 15 less than 1.6 m up
#define FFD_LITTLE1 35000.0f     // v3.95.1 MIST: ... the same two where no mist past the floor's edge and behind its walls is counted
#define FFD_LITTLEUP1 250000.0f
#define FFD_BED 520.0f           // v3.95.1 MIST: the lowest floor: so far down there is still something under its mist (the Subway's track bed)
#define FFD_KEEP 240.0f          // past the last floor she can walk on the mist goes on this far (furniture, a wall) ...
#define FFD_KEEPO 0.0f            // v3.91.2 JOIN (FflField.out): in front of a void the mist ends with the floor itself; let it go on past the wall
#define FFD_ENDO 90.0f            // as in the room, and it hangs over the void as a band. The room's own things keep the long end: furniture stands in it
#define FFD_KEEPS 60.0f           // under the open sky a far house or the water shows past the walls beside the sky: one short end for things and sky
#define FFD_ENDS 200.0f           // alike, or the one has mist and the other none: an edge at the horizon
#define FFD_END 700.0f           // ... and has ended here: a roof's mist does not reach the houses round it
enum { FFK_NONE, FFK_FLOOR, FFK_GROUND, FFK_STAIR, FFK_LOOSE };
// v3.93.1 MIST: what is DRAWN there. The collision file alone does not know a floor from the lid of an invisible cage (5:01: a red band in the black sky),
// nor that the floor she sees goes on between a parked car and the wall, where she cannot walk (no mist there, with a hard edge). So the room's
// own model is laid over the map's grid once a room: every surface that is level or nearly so, its height in each cell
#define FFV_WALL 128.0f
#define FFV_ENT 65000            // (the most in the game: 50846)
#define FFV_LEVEL 0.90f          // cosine: up to 25 degrees (the Forest's ground)
#define FFV_BANK 0.50f           // v3.109.0 MIST: ... and up to 60 in a room of uneven ground: the banks beside its paths (FfdGround alone asks for those)
typedef struct {
    int ok, n, tris, nx, nz;     // ok 0: no model, or one that cannot be read: the collision file alone, as v3.93.0
    float x0, z0, cell;
    unsigned short head[FFD_SIDE * FFD_SIDE], next[FFV_ENT];  // 1 ..: an entry; 0: none
    short y[FFV_ENT];
    int banks;                   // v3.109.0 MIST: 1: the steeper surfaces are in it too ...
    unsigned char bank[FFV_ENT]; // ... marked 1: FfvAt does not see them
    unsigned wall[FFD_SIDE * FFD_SIDE];  // v4.8.0 EDGE: a drawn upright surface there: one bit for every FFV_WALL units of height
} FfvGrid;
typedef struct { float y, lo, hi; int ground, ends, at, unseen; float bx[4], bb[4]; } FfdLayer;  // v3.123.0 MIST: bb: the box of FflField.bed (FfdOff). v3.93.1 MIST: unseen: nothing of it is drawn (the tower's storeys); bx: where it has mist or a floor, x0 z0 x1 z1  // y: its height; ground: gy has it, from lo (the highest) to hi; ends: past FFD_END nothing; at: its map in m
typedef struct {
    int out;  // v3.91.2 JOIN: set by the caller BEFORE FfdBuild: 0 a room, 1 one under the open sky, 2 the second map of a room in a void, for the void (fog_sim.h kFogSky)
    const FfvGrid *vis;  // v3.93.1 MIST: set by the caller too: what is drawn there (NULL: not known)
    int ok, n, nx, nz, stairs, open, plain;  // ok 0: nothing known: her floor, as FflStep says; n 0: a stair and nothing else: no mist; open: she can walk down into another layer
    float x0, z0, cell;
    FfdLayer L[FFD_LAYERS];      // the lowest first
    float gy[FFD_SIDE * FFD_SIDE];
    unsigned char m[FFD_POOL], solid[FFD_POOL / 8];  // solid: a bit a cell: the floor itself is there (a ray ends on it, mist or not)
    unsigned char bed[FFD_POOL / 8];  // v3.95.1 MIST: ... or anything drawn that the layer lies over (the rails beside a platform): where the room ends (FogFieldLeave)
    unsigned char off[FFD_POOL];  // v3.123.0 MIST: how far a cell's middle is from the nearest one of those, 1/16 cell (255: that or more): the soft end over the void (FogFieldBeside)
} FflField;
typedef struct { int n, soil, over, big; float lo, hi, sum; double y; int bins; } FfdRun;

// the connected cells of one sort from entry `from` on (what: 0 sloped, 1 level within 8 units, 2 all that is left of a flight). q: the list; 0 .. n - 1
static int FfdFlood(const FflRoom *r, const unsigned short *at, unsigned char *k, unsigned char *seen, unsigned short *q, int from, int what, FfdRun *o)
{
    const float a = FFL_STEP * r->cell / FFL_CELL, step = what == 1 ? 8.0f : a < 100.0f ? a : 100.0f;
    int n = 0, i;
    memset(o, 0, sizeof *o), o->lo = 1e9f, o->hi = -1e9f;
    q[n++] = (unsigned short)from, seen[from] = 1;
    for (i = 0; i < n; ++i) {
        const FflEnt *e = &r->e[q[i]];
        const int c = at[q[i]], x = c % r->nx, z = c / r->nx, b = (int)((e->y - r->e[from].y) / 16.0f + 16.0f);
        int d, h;
        o->lo = e->y < o->lo ? e->y : o->lo, o->hi = e->y > o->hi ? e->y : o->hi, o->sum += (float)(e->sl & 127), o->soil += (e->sl & FFL_SOIL) != 0, o->y += e->y;
        o->bins |= 1 << (b < 0 ? 0 : b > 31 ? 31 : b), o->big |= k[q[i]] == FFK_STAIR;
        for (h = r->head[c]; h >= 0; h = r->e[h].next) o->over += h != q[i] && seen[h] == 1 && fabsf(r->e[h].y - e->y) > 100.0f;
        for (d = 0; d < (what == 1 ? 4 : 8); ++d) {
            static const signed char kD[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 } };
            const int x2 = x + kD[d][0], z2 = z + kD[d][1];
            if (x2 < 0 || z2 < 0 || x2 >= r->nx || z2 >= r->nz) continue;
            for (h = r->head[z2 * r->nx + x2]; h >= 0; h = r->e[h].next)
                if (!seen[h] && fabsf(r->e[h].y - e->y) <= step && (what == 2 ? k[h] == FFK_NONE || k[h] == FFK_STAIR : ((r->e[h].sl & 127) >= 3) == !what)) seen[h] = 1, q[n++] = (unsigned short)h;
        }
    }
    for (i = 0; i < n; ++i) seen[q[i]] = 2;
    return o->n = n;
}
static float FfdEnd(float d, int open, int out) { return 1.0f - FflEase(open ? (d - 10.0f) / 80.0f : out == 2 ? (d - FFD_KEEPO) / (FFD_ENDO - FFD_KEEPO) : out ? (d - FFD_KEEPS) / (FFD_ENDS - FFD_KEEPS) : (d - FFD_KEEP) / (FFD_END - FFD_KEEP)); }  // open: past the edge of an upper floor
// every cell without a value (st 0) takes the nearest one's; d: how far that is, cells
static void FfdFill(int nx, int nz, unsigned char *st, float *d, float *y)
{
    int pass, i, j, a, s;
    for (i = 0; i < nx * nz; ++i) d[i] = st[i] ? 0.0f : 1e9f;
    for (pass = 0; pass < 2; ++pass)
        for (s = pass ? -1 : 1, j = pass ? nz - 1 : 0; j >= 0 && j < nz; j += s)
            for (a = 0; a < 2; ++a)
                for (i = a ? nx - 1 : 0; i >= 0 && i < nx; i += a ? -1 : 1) {
                    const int t = a ? 1 : -1, to[4][2] = { { i + t, j }, { i, j - s }, { i - 1, j - s }, { i + 1, j - s } };
                    int o, c = j * nx + i;
                    for (o = 0; o < 4; ++o) {
                        const int x = to[o][0], z = to[o][1], c2 = z * nx + x;
                        const float w = o < 2 ? 1.0f : 1.4142f;
                        if (x >= 0 && z >= 0 && x < nx && z < nz && d[c2] + w < d[c]) {
                            d[c] = d[c2] + w, st[c] = st[c2];
                            if (y) y[c] = y[c2];
                        }
                    }
                }
}
// v3.123.0 MIST: FflField.off of one layer, from its bed: there and back once
static void FfdOff(FflField *f, FfdLayer *l)
{
    unsigned char *const o = f->off + l->at;
    const int nx = f->nx, n = f->nx * f->nz;
    int i, k, pass, x0 = nx, x1 = -1, z0 = f->nz, z1 = -1;
    for (i = 0; i < n; ++i) {
        const int x = i % nx, z = i / nx;
        o[i] = f->bed[(l->at + i) >> 3] >> ((l->at + i) & 7) & 1 ? 0 : 255;
        if (!o[i]) x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1, z0 = z < z0 ? z : z0, z1 = z;
    }
    l->bb[0] = f->x0 + (float)x0 * f->cell, l->bb[1] = f->z0 + (float)z0 * f->cell, l->bb[2] = f->x0 + (float)(x1 + 1) * f->cell, l->bb[3] = f->z0 + (float)(z1 + 1) * f->cell;
    for (pass = 0; pass < 2; ++pass)
        for (k = 0; k < n; ++k) {
            const int c = pass ? n - 1 - k : k, s = pass ? 1 : -1, x = c % nx, e = pass ? x < nx - 1 : x > 0, w = pass ? x > 0 : x < nx - 1, r = c + s * nx;
            int d = o[c];
            if (!d) continue;
            if (e && o[c + s] + 16 < d) d = o[c + s] + 16;
            if (r >= 0 && r < n) {
                if (o[r] + 16 < d) d = o[r] + 16;
                if (e && o[r + s] + 23 < d) d = o[r + s] + 23;
                if (w && o[r - s] + 23 < d) d = o[r - s] + 23;
            }
            o[c] = (unsigned char)d;
        }
}
static void FfdBlur(int nx, int nz, float *a, float *t, int rad)  // a box, both ways, twice
{
    int pass, i, j, k;
    for (pass = 0; pass < 4; ++pass) {
        const int v = pass & 1, n = v ? nz : nx, m = v ? nx : nz, s = v ? nx : 1, u = v ? 1 : nx;
        for (j = 0; j < m; ++j) {
            float sum = 0.0f, *p = a + j * u;
            for (k = -rad; k <= rad; ++k) sum += p[(k < 0 ? 0 : k >= n ? n - 1 : k) * s];
            for (i = 0; i < n; ++i) {
                t[i] = sum / (float)(2 * rad + 1);
                sum += p[(i + rad + 1 < n ? i + rad + 1 : n - 1) * s] - p[(i - rad > 0 ? i - rad : 0) * s];
            }
            for (i = 0; i < n; ++i) p[i * s] = t[i];
        }
    }
}
// what lies open beside layer l's floor: up to FFD_BESIDE from its own cells (st 1) with no wall between that rises from it. o: 1 a wall, 2 open, 3 its outer rim
static void FfdOpen(const FflField *f, const FfdLayer *l, const unsigned char *st, unsigned char *o, unsigned short *q, int far_)
{
    const int ring = far_ ? 1 << 20 : (int)(FFD_BESIDE / f->cell) + 2;  // far_: all that lies open
    int i, k, rim, n = 0;
    memset(o, 0, (size_t)(f->nx * f->nz));
    for (i = 0; i < g_fflWalls; ++i) {
        const FflWall *w = &g_fflWall[i];
        const float dx = w->b[0] - w->a[0], dz = w->b[1] - w->a[1];
        const int m = (int)(2.5f * sqrtf(dx * dx + dz * dz) / f->cell) + 1;
        if (w->y0 > l->y - FFL_WALL_H || w->y1 < l->y - 60.0f) continue;
        for (k = 0; k <= m; ++k) {
            const int x = (int)((w->a[0] + dx * (float)k / (float)m - f->x0) / f->cell), z = (int)((w->a[1] + dz * (float)k / (float)m - f->z0) / f->cell);
            if (x >= 0 && z >= 0 && x < f->nx && z < f->nz) o[z * f->nx + x] = 1;
        }
    }
    for (i = 0; i < f->nx * f->nz; ++i) {
        const int x = i % f->nx, z = i / f->nx;
        int by = 0;
        if (st[i] != 1 || o[i]) continue;
        for (k = 0; k < 9 && far_; ++k) {  // (a cell the floor's edge just touches may lie outside its wall: no start from there)
            const int a = x + k % 3 - 1, b = z + k / 3 - 1;
            by |= a >= 0 && b >= 0 && a < f->nx && b < f->nz && o[b * f->nx + a] == 1;
        }
        if (!by) o[i] = 2, q[n++] = (unsigned short)i;
    }
    for (i = 0, k = n, rim = 2; i < n; ++i) {
        const int x = q[i] % f->nx, z = q[i] / f->nx;
        if (i == k && (k = n, ++rim > ring)) break;
        if (x > 0 && !o[q[i] - 1]) o[q[i] - 1] = 2, q[n++] = (unsigned short)(q[i] - 1);
        if (x < f->nx - 1 && !o[q[i] + 1]) o[q[i] + 1] = 2, q[n++] = (unsigned short)(q[i] + 1);
        if (z > 0 && !o[q[i] - f->nx]) o[q[i] - f->nx] = 2, q[n++] = (unsigned short)(q[i] - f->nx);
        if (z < f->nz - 1 && !o[q[i] + f->nx]) o[q[i] + f->nx] = 2, q[n++] = (unsigned short)(q[i] + f->nx);
    }
    for (; i < n; ++i) o[q[i]] = 3;
}
// v3.93.1 MIST: the map's grid: the room's, with FFD_END round it
static void FfdGrid(const FflRoom *r, float *x0, float *z0, float *cell, int *nx, int *nz)
{
    const float w = (float)(r->nx > r->nz ? r->nx : r->nz) * r->cell + 2.0f * FFD_END;
    *cell = w / (float)(FFD_SIDE - 1) > FFL_CELL ? w / (float)(FFD_SIDE - 1) : FFL_CELL, *x0 = r->x0 - FFD_END, *z0 = r->z0 - FFD_END;
    *nx = (int)(((float)r->nx * r->cell + 2.0f * FFD_END) / *cell) + 1, *nz = (int)(((float)r->nz * r->cell + 2.0f * FFD_END) / *cell) + 1;
}
static __forceinline unsigned FfvWallBit(float y) { return 1u << ((int)floorf(y / FFV_WALL) & 31); }
static void FfvWallPut(FfvGrid *v, const float *a, const float *b, const float *c)
{
    const float *const p[4] = { a, b, c, a };
    float lo = a[1] < b[1] ? a[1] : b[1], hi = a[1] > b[1] ? a[1] : b[1];
    unsigned m = 0;
    int e, k;
    lo = c[1] < lo ? c[1] : lo, hi = c[1] > hi ? c[1] : hi;
    if (!(hi - lo < 31.0f * FFV_WALL)) return;
    for (m = FfvWallBit(hi); lo < hi; lo += FFV_WALL) m |= FfvWallBit(lo);
    for (e = 0; e < 3; ++e) {
        const float dx = p[e + 1][0] - p[e][0], dz = p[e + 1][2] - p[e][2], n = 2.5f * sqrtf(dx * dx + dz * dz) / v->cell + 1.0f;
        for (k = 0; (float)k <= n && n < 4096.0f; ++k) {
            const float x = (p[e][0] + dx * (float)k / n - v->x0) / v->cell, z = (p[e][2] + dz * (float)k / n - v->z0) / v->cell;
            if (x >= 0.0f && z >= 0.0f && x < (float)v->nx && z < (float)v->nz) v->wall[(int)z * v->nx + (int)x] |= m;
        }
    }
}
// is a wall drawn on the way from cell a to cell b that rises from a floor at y to well over its mist (a rail, a parapet, a kerb: no)
static int FfvWalled(const FfvGrid *v, int a, int b, float y)
{
    const unsigned m = FfvWallBit(y - 0.95f * FFV_WALL) | FfvWallBit(y - 1.95f * FFV_WALL);
    const int x = a % v->nx, z = a / v->nx, dx = b % v->nx - x, dz = b / v->nx - z, n = abs(dx) > abs(dz) ? abs(dx) : abs(dz);
    int k;
    for (k = 0; k <= n; ++k)
        if ((v->wall[(z + (2 * dz * k + n) / (2 * n + !n)) * v->nx + x + (2 * dx * k + n) / (2 * n + !n)] & m) == m) return 1;
    return 0;
}
static void FfvTri(FfvGrid *v, const float *a, const float *b, const float *c)
{
    const float ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2], vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
    const float nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
    float x0, x1, z0, z1, gx, gz, k;
    const int bank = !(ny * ny > FFV_LEVEL * FFV_LEVEL * (nx * nx + ny * ny + nz * nz));  // v3.109.0 MIST
    int i, j, i0, i1, j0, j1;
    if (ny * ny < 0.09f * (nx * nx + ny * ny + nz * nz)) FfvWallPut(v, a, b, c);  // v4.8.0 EDGE
    if ((bank && (!v->banks || !(ny * ny > FFV_BANK * FFV_BANK * (nx * nx + ny * ny + nz * nz)))) || !(ny * ny > 1.0f)) return;  // (a wall; NaN too)
    x0 = a[0] < b[0] ? a[0] : b[0], x0 = c[0] < x0 ? c[0] : x0, x1 = a[0] > b[0] ? a[0] : b[0], x1 = c[0] > x1 ? c[0] : x1;
    z0 = a[2] < b[2] ? a[2] : b[2], z0 = c[2] < z0 ? c[2] : z0, z1 = a[2] > b[2] ? a[2] : b[2], z1 = c[2] > z1 ? c[2] : z1;
    x0 = (x0 - v->x0) / v->cell - 0.5f, x1 = (x1 - v->x0) / v->cell - 0.5f, z0 = (z0 - v->z0) / v->cell - 0.5f, z1 = (z1 - v->z0) / v->cell - 0.5f;
    if (!(x1 >= 0.0f) || !(z1 >= 0.0f) || !(x0 < (float)v->nx) || !(z0 < (float)v->nz)) return;
    i0 = x0 > 0.0f ? (int)ceilf(x0) : 0, i1 = x1 < (float)(v->nx - 1) ? (int)x1 : v->nx - 1, j0 = z0 > 0.0f ? (int)ceilf(z0) : 0, j1 = z1 < (float)(v->nz - 1) ? (int)z1 : v->nz - 1;
    ++v->tris, k = 1.0f / ny;
    gx = nx * k, gz = nz * k;
    for (j = j0; j <= j1; ++j)
        for (i = i0; i <= i1; ++i) {
            const float x = v->x0 + ((float)i + 0.5f) * v->cell - a[0], z = v->z0 + ((float)j + 0.5f) * v->cell - a[2];
            const float s = (z * vx - x * vz) * k, t = (x * uz - z * ux) * k;
            const float y = a[1] - gx * x - gz * z;
            unsigned short *const h = &v->head[j * v->nx + i];
            int o;
            if (s < -1e-4f || t < -1e-4f || s + t > 1.0001f) continue;
            for (o = *h; o; o = v->next[o])
                if (v->bank[o] <= bank && fabsf((float)v->y[o] - y) < 4.0f) break;
            if (o || !(fabsf(y) < 32000.0f)) continue;
            if (++v->n >= FFV_ENT) { v->ok = -1; return; }
            v->y[v->n] = (short)y, v->bank[v->n] = (unsigned char)bank, v->next[v->n] = *h, *h = (unsigned short)v->n;
        }
}
// model: 0xFC030001, the room's own and its extra one (dark_sim.h DsScan has the form); the caller guards the reads. Lists 0 and 1: the third is glass and water
static void FfvModel(FfvGrid *v, const unsigned char *m)
{
#define FFV_I(p) (*(const int *)(p))
    int li, parts = 0;
    if (!m || *(const unsigned *)m != 0xFC030001u) return;
    for (li = 0; li < 2; ++li) {
        const int o = FFV_I(m + 8 + 4 * li);
        const unsigned char *p;
        int left;
        if (!o || (left = FFV_I(m + o)) <= 0) continue;
        for (p = m + o + FFV_I(m + o + 4); left > 0 && parts < 8192; --left, ++parts) {
            const unsigned char *const r = p + FFV_I(p + 8), *vx;
            const int ni = FFV_I(r + 0x20), nv = FFV_I(r + 0x24), next = FFV_I(p);
            const unsigned short *ix;
            int i;
            if (FFV_I(r + 0x68) == 24 && nv >= 3 && nv <= 65536 && ni >= 3 && ni <= 1 << 20)
                for (ix = (const unsigned short *)(r + FFV_I(r + 0x74)), vx = r + 0x28 + FFV_I(r + 0x78), i = 0; i + 2 < ni; ++i) {
                    if (ix[i] == ix[i + 1] || ix[i + 1] == ix[i + 2] || ix[i] == ix[i + 2]) continue;
                    if (ix[i] >= nv || ix[i + 1] >= nv || ix[i + 2] >= nv) break;
                    FfvTri(v, (const float *)(vx + 24 * ix[i]), (const float *)(vx + 24 * ix[i + 1]), (const float *)(vx + 24 * ix[i + 2]));
                    if (v->ok < 0) return;
                }
            if (!next) break;
            p += next;
        }
    }
    v->ok = 1;
#undef FFV_I
}
static int FfvBuild(FfvGrid *v, const FflRoom *r, const unsigned char *model, const unsigned char *extra)
{
    int i, soil = 0;
    v->ok = v->n = v->tris = 0;
    if (!r->ok) return 0;
    for (i = 0; i < r->nEnt; ++i) soil += (r->e[i].sl & FFL_SOIL) && (r->e[i].sl & 127) >= 3;
    v->banks = (float)soil * r->cell * r->cell >= FFL_BIG;  // v3.109.0 MIST
    FfdGrid(r, &v->x0, &v->z0, &v->cell, &v->nx, &v->nz);
    if (v->nx > FFD_SIDE || v->nz > FFD_SIDE) return 0;
    for (i = 0; i < v->nx * v->nz; ++i) v->head[i] = 0, v->wall[i] = 0;
    FfvModel(v, model);
    if (v->ok >= 0) FfvModel(v, extra);
    return v->ok = v->ok > 0 && v->n > 0;
}
// is something drawn at this place between y - up and y + down (the world's y grows downward)
static __forceinline int FfvAt(const FfvGrid *v, int c, float y, float up, float down)
{
    int o;
    for (o = v->head[c]; o; o = v->next[o])
        if ((float)v->y[o] >= y - up && (float)v->y[o] <= y + down && !v->bank[o]) return 1;
    return 0;
}
static __forceinline int FfvCell(const FfvGrid *v, float x, float z)  // -1: outside
{
    const int i = (int)((x - v->x0) / v->cell), j = (int)((z - v->z0) / v->cell);
    return x > v->x0 && z > v->z0 && i < v->nx && j < v->nz ? j * v->nx + i : -1;
}
// v4.8.0 EDGE: an upper floor that ends in a rail or in nothing she can see (the tiled ledges of 3:03: the collision file has a wall there, as high as the room) with a lower
// floor behind it: up to there its mist was full, and from the lower floor it stood over the edge and came through the ledge's face, in bands. Now it thins
// out over FFD_MARGIN before the edge (FflEase: no rim), and there is none past it. Where a wall is drawn between the two it goes on nearly up to that wall
#define FFD_MARGIN 120.0f
#define FFD_MARGIN_W 90.0f          // ... before a drawn wall
// low, q: room for the map's cells
static void FfdMargin(FflField *f, int n, unsigned char *low, unsigned short *q)
{
    const FfdLayer *const l = &f->L[n];
    const int nc = f->nx * f->nz, ring = (int)(FFD_MARGIN * 1.42f / f->cell) + 2;
    int i, j, k, m = 0;
    if (!f->vis || !f->vis->ok) return;  // (not known what is drawn: the walls of the collision file, as ever)
    memset(low, 0, (size_t)nc);
    for (i = 0; i < nc; ++i) {
        if ((f->bed[(l->at + i) >> 3] >> ((l->at + i) & 7) & 1) || f->m[l->at + i] > 128) continue;  // (bed: its floor, walked on or drawn; m: a gap the mist closes)
        for (j = 0; j < f->n; ++j)
            if (j != n && (f->L[j].ground ? f->gy[i] : f->L[j].y) > l->y + FFL_KERB && (f->solid[(f->L[j].at + i) >> 3] >> ((f->L[j].at + i) & 7) & 1)) break;
        if (j < f->n) low[i] = 1, q[m++] = (unsigned short)i;
    }
    for (k = 0; k < m; ++k) {  // each of those: the floor's cells round it
        const int x = q[k] % f->nx, z = q[k] / f->nx, x0 = x > ring ? x - ring : 0, x1 = x + ring < f->nx ? x + ring : f->nx - 1, z1 = z + ring < f->nz ? z + ring : f->nz - 1;
        int a, b;
        if (!((x > 0 && !low[q[k] - 1]) || (x + 1 < f->nx && !low[q[k] + 1]) || (z > 0 && !low[q[k] - f->nx]) || (z + 1 < f->nz && !low[q[k] + f->nx]))) continue;
        for (b = z > ring ? z - ring : 0; b <= z1; ++b)
            for (a = x0; a <= x1; ++a) {
                unsigned char *const v = &f->m[l->at + b * f->nx + a];
                const float d = sqrtf((float)((a - x) * (a - x) + (b - z) * (b - z))) - 1.0f;
                const int in = low[b * f->nx + a];
                float e = in ? 0.0f : 255.0f * FflEase(d * f->cell / FFD_MARGIN);
                if (!((float)*v > e)) continue;
                if (!in && FfvWalled(f->vis, b * f->nx + a, q[k], l->y)) e = 255.0f * FflEase((d + 1.0f) * f->cell / FFD_MARGIN_W);
                if ((float)*v > e) *v = (unsigned char)(e + 0.5f);
            }
    }
}
// v3.93.1 MIST: which level patches of the collision file are no floor with mist (no[p] = 1). Measured over the 508 patches of all 234 rooms with a model
// (NOTES_MIST.md): a floor is drawn at its height (30 units) in half of its cells or more, nearly always in all; the lid of a cage, a hedge or a shelf, and
// the top of a machine that has fans, pipes or a slope, in 0 to 46 %. An undrawn floor counts all the same when it hangs on a drawn one by a stair and
// stands on nothing near (the Building's endless tower: only the lower and the top storeys are in the file). A thing with a flat top (a crate, a counter): an island nothing leads to, small, 1 to 5 m over what stands round it.
// 0: too little of this room is drawn to say anything (the file's own shapes alone, as v3.93.0)
#define FFV_NEAR 30.0f
#define FFV_THING_LO 100.0f
#define FFV_THING_HI 500.0f
// v3.109.0 MIST: ground: some of the uneven ground is drawn: then the room is known, though every level patch of it is a lid (the Forest)
static int FfdDrawn(const FfvGrid *v, const FflRoom *r, const unsigned char *k, const unsigned short *patch, const unsigned short *at, int np, unsigned char *no, int ground)
{
    static struct { int n, flat, hit, near_, rim, step, drop, zone; } s_t[512];  // (game thread only)
    int all[FFL_ZONES] = { 0 }, stair[FFL_ZONES] = { 0 }, some[FFL_ZONES] = { 0 }, i, p, q, left = 0;
    const float a1 = r->cell * r->cell;
    memset(s_t, 0, sizeof s_t), memset(no, 0, 512);
    for (i = 0; i < r->nEnt; ++i) {
        const int cx = at[i] % r->nx, cz = at[i] / r->nx, zone = r->e[i].zone, c = FfvCell(v, r->x0 + ((float)cx + 0.5f) * r->cell, r->z0 + ((float)cz + 0.5f) * r->cell);
        const float y = r->e[i].y;
        const int seen = c >= 0 && FfvAt(v, c, y, FFV_NEAR, FFV_NEAR);
        if (zone >= 0) ++all[zone], stair[zone] |= k[i] == FFK_STAIR;
        if (!(p = patch[i]) || p >= 512) continue;
        ++s_t[p].n, s_t[p].hit += seen, s_t[p].flat += seen && FfvAt(v, c, y, 12.0f, 12.0f), s_t[p].near_ += seen || (c >= 0 && FfvAt(v, c, y, FFL_KERB, FFL_KERB)), s_t[p].zone = zone;
        for (q = 0; q < 4; ++q) {  // what lies beyond its rim, one or two cells out: a step, or how far down
            const int dx = (q == 0) - (q == 1), dz = (q == 2) - (q == 3);
            float best = 1e9f;
            int s, h, in = 0;
            for (s = 1; s < 3 && !in; ++s) {
                const int a = cx + s * dx, b = cz + s * dz;
                if (a < 0 || b < 0 || a >= r->nx || b >= r->nz) continue;
                for (h = r->head[b * r->nx + a]; h >= 0; h = r->e[h].next) {
                    const float d = r->e[h].y - y;
                    if (patch[h] == p) in = 1;
                    else if (fabsf(d) <= FFL_STEP) best = 0.0f;
                    else if (d > 0.0f && d < best) best = d;
                }
            }
            if (!in) ++s_t[p].rim, s_t[p].step += best == 0.0f, s_t[p].drop += best >= FFV_THING_LO && best < FFV_THING_HI;
        }
    }
    for (i = 0; i < 2; ++i)
        for (p = 1; p <= np && p < 512; ++p) {
            const int z = s_t[p].zone, n = s_t[p].n, big = z >= 0 && (float)all[z] * a1 >= FFL_LARGE;
            const int is = 2 * s_t[p].hit >= n || 20 * s_t[p].near_ >= 13 * n || 3 * s_t[p].flat >= n || ((float)s_t[p].hit * a1 >= FFL_LARGE && 10 * s_t[p].hit >= 3 * n);
            const int hung = big && stair[z] && some[z] && 10 * s_t[p].drop < s_t[p].rim;
            const int thing = !big && !(z >= 0 && stair[z]) && 10 * s_t[p].step < s_t[p].rim && 4 * s_t[p].drop >= s_t[p].rim;
            if (!n) continue;
            if (!i) { if (z >= 0) some[z] |= is; continue; }
            no[p] = (!is && !hung) || thing, left += !no[p];
        }
    return left > 0 || !np || ground;
}
// v3.93.1 MIST: the floor as it is drawn: from the cells of the collision file (st 1) on over every cell with the same floor in it, and under the things that stand
// on it (something drawn up to FFV_TALL over it): there is no collision floor under a parked car or behind it. A cell with nothing drawn at all is none
#define FFV_TALL 450.0f
#define FFV_UNDER 600.0f         // so far in under a thing
// v3.95.1 MIST: up: an upper floor of a closed room: what stands beside a lower place (st 2) is its rail or a stair's side boards, no thing on the floor
static int FfdSpread(const FfvGrid *v, float y, unsigned char *st, unsigned char *far_, unsigned short *q, int up)
{
    const int deep = (int)(FFV_UNDER / v->cell) < 250 ? (int)(FFV_UNDER / v->cell) : 250;
    int i, d, n = 0, some = 0;
    for (i = 0; i < v->nx * v->nz; ++i)
        if (st[i] == 1) {
            const int on = FfvAt(v, i, y, FFL_KERB, FFL_KERB);
            if (!on && !FfvAt(v, i, y, FFV_TALL, 0.0f)) { st[i] = 5; continue; }
            some = 1, far_[i] = 0, q[n++] = (unsigned short)i;
        }
    for (i = 0; i < n; ++i) {
        const int x = q[i] % v->nx, z = q[i] / v->nx;
        for (d = 0; d < 4; ++d) {
            const int a = x + (d == 0) - (d == 1), b = z + (d == 2) - (d == 3), c = b * v->nx + a;
            if (a < 0 || b < 0 || a >= v->nx || b >= v->nz || st[c]) continue;
            if (FfvAt(v, c, y, 24.0f, 24.0f)) far_[c] = 0;
            else if (up && ((a > 0 && st[c - 1] == 2) || (a + 1 < v->nx && st[c + 1] == 2) || (b > 0 && st[c - v->nx] == 2) || (b + 1 < v->nz && st[c + v->nx] == 2))) continue;
            else if (far_[q[i]] < deep && FfvAt(v, c, y, FFV_TALL, 0.0f)) far_[c] = (unsigned char)(far_[q[i]] + 1);
            else continue;
            st[c] = 4, q[n++] = (unsigned short)c;  // (4: no start for FfdOpen: it may lie outside the room's walls)
        }
    }
    for (i = 0; i < v->nx * v->nz; ++i)
        if (st[i] == 5) st[i] = some ? 0 : 1;  // (none of it is drawn, and yet it counts: the tower's storeys)
    return !some;
}
// v3.95.1 MIST: what only lies at an upper floor's height (st 6: a ledge, a lamp's or a machine's top) is part of that floor where it touches it. Elsewhere it is
// none: the tops along the tiled wall of 2:8 carried a red band over the whole wall, at the height of a stair 2000 units away
static void FfdJoin(int nx, int nz, unsigned char *st, unsigned short *q)
{
    int i, k, n = 0;
    for (i = 0; i < nx * nz; ++i) if (st[i] == 1) q[n++] = (unsigned short)i;
    for (i = 0; i < n; ++i)
        for (k = 0; k < 4; ++k) {
            const int x = q[i] % nx + (k == 0) - (k == 1), z = q[i] / nx + (k == 2) - (k == 3), c = z * nx + x;
            if (x >= 0 && z >= 0 && x < nx && z < nz && st[c] == 6) st[c] = 1, q[n++] = (unsigned short)c;
        }
    for (i = 0; i < nx * nz; ++i) if (st[i] == 6) st[i] = 0;
}
// v3.109.0 MIST: is a run of ground (q, n of cells) drawn? The Forest's real ground 91 to 99 % of it, the lids over it (soil too, 700 to 1800 up) 0 to 4 %
static int FfdRunSeen(const FfvGrid *v, const FflRoom *r, const unsigned short *at, const unsigned short *q, int n)
{
    int i, hit = 0;
    for (i = 0; i < n; ++i) {
        const int c = at[q[i]], o = FfvCell(v, r->x0 + ((float)(c % r->nx) + 0.5f) * r->cell, r->z0 + ((float)(c / r->nx) + 0.5f) * r->cell);
        hit += o >= 0 && FfvAt(v, o, r->e[q[i]].y, FFL_KERB, FFL_KERB);
    }
    return 2 * hit >= n;
}
// v3.109.0 MIST: the ground's heights (gy; st 1: from the collision file) as they are drawn: there, and from there on over the hills beside the paths, cell by
// cell, as far as the drawn ground goes (st 4). The LOWEST surface within a step: the ground goes on under a rock or a stump. What it does not reach keeps st 0.
// Until now the nearest walkable height was held there: the banks cut through the mist in a line, and it hung in the air over a dip
#define FFD_GROUND_ON 45.0f
#define FFD_GROUND_STEP 1.2f     // (50 degrees)
static void FfdGround(const FfvGrid *v, unsigned char *st, float *gy, unsigned short *q)
{
    const float step = FFD_GROUND_STEP * v->cell;
    int i, d, o, n = 0;
    for (i = 0; i < v->nx * v->nz; ++i)
        if (st[i] == 1) {
            float best = FFD_GROUND_ON, y = gy[i];
            for (o = v->head[i]; o; o = v->next[o])
                if (fabsf((float)v->y[o] - gy[i]) < best) best = fabsf((float)v->y[o] - gy[i]), y = (float)v->y[o];
            gy[i] = y, q[n++] = (unsigned short)i;
        }
    for (i = 0; i < n; ++i)
        for (d = 0; d < 4; ++d) {
            const int x = q[i] % v->nx + (d == 0) - (d == 1), z = q[i] / v->nx + (d == 2) - (d == 3), c = z * v->nx + x;
            float y = -1e9f;
            if (x < 0 || z < 0 || x >= v->nx || z >= v->nz || st[c]) continue;
            for (o = v->head[c]; o; o = v->next[o])
                if (fabsf((float)v->y[o] - gy[q[i]]) <= step && (float)v->y[o] > y) y = (float)v->y[o];
            if (y > -1e8f) st[c] = 4, gy[c] = y, q[n++] = (unsigned short)c;
        }
}
static int FfdBuild(FflField *f, const FflRoom *r, const unsigned char *file, unsigned size)
{
    static unsigned short s_at[FFL_ENT], s_q[FFL_ENT], s_patch[FFL_ENT];  // (game thread only)
    static unsigned char s_k[FFL_ENT], s_seen[FFL_ENT], s_st[FFD_SIDE * FFD_SIDE], s_o[FFD_SIDE * FFD_SIDE];
    static float s_d[FFD_SIDE * FFD_SIDE], s_a[FFD_SIDE * FFD_SIDE], s_b[FFD_SIDE * FFD_SIDE];
    static struct { float y, a, soil; int L, zone, thin; } s_p[512];
    static unsigned char s_no[512];  // v3.93.1 MIST: FfdDrawn
    float za[FFL_ZONES] = { 0 };
    unsigned char walk[FFL_ZONES] = { 0 }, stair[FFL_ZONES] = { 0 };
    const float a1 = r->cell * r->cell;
    const int b = (int)ceilf(FFD_WIDE / r->cell - 0.01f) > 2 ? (int)ceilf(FFD_WIDE / r->cell - 0.01f) : 2;
    int i, j, h, n, np = 0, ground = 0, rad, pass, drawn = 0;
    float all, hill = 0.0f, flat = 0.0f;  // v3.109.0 MIST: hill, flat: the ground's area, the level floors'
    int known = 0, few;
    FfdRun u;
    f->ok = f->n = f->stairs = f->open = f->plain = 0;
    if (!r->ok || !r->nEnt) return 0;
    g_fflWalls = 0, FflWalk(NULL, file, size, 2, NULL);
    for (i = 0; i < r->nx * r->nz; ++i)
        for (h = r->head[i]; h >= 0; h = r->e[h].next) s_at[h] = (unsigned short)i;
    memset(s_k, 0, sizeof s_k), memset(s_seen, 0, sizeof s_seen), memset(s_patch, 0, sizeof s_patch);
    if (f->vis && f->vis->ok) {  // v3.109.0 MIST: does the model say anything about this room (a tenth of all that is in the file)
        for (i = 0; i < r->nEnt; ++i) s_q[i] = (unsigned short)i;
        for (i = n = 0; i < r->nEnt; i += 16) n += FfdRunSeen(f->vis, r, s_at, s_q + i, 1);
        known = 160 * n >= r->nEnt;
    }
    for (i = 0; i < r->nEnt; ++i) {  // 1. the sloped runs
        int k;
        if (s_seen[i] || (r->e[i].sl & 127) < 3) continue;
        n = FfdFlood(r, s_at, s_k, s_seen, s_q, i, 0, &u);
        if (2 * u.soil > n) k = (float)n * a1 >= FFL_BIG ? FFK_GROUND : FFK_LOOSE;
        else if (u.hi - u.lo < FFD_CLIMB) k = FFK_LOOSE;
        else if (u.sum >= FFD_STEEP * (float)n || (float)u.over >= 0.5f * FFD_OVER * (float)n || u.hi - u.lo >= FFD_LONG) k = FFK_STAIR;
        else k = (float)n * a1 >= FFL_BIG ? FFK_GROUND : FFK_LOOSE;
        if (k == FFK_GROUND && known && !FfdRunSeen(f->vis, r, s_at, s_q, n)) k = FFK_LOOSE;  // v3.109.0 MIST: (a lid)
        for (j = 0; j < n; ++j) s_k[s_q[j]] = (unsigned char)k;
        ground |= k == FFK_GROUND, hill += k == FFK_GROUND ? (float)n * a1 : 0.0f;
        if (k == FFK_STAIR && r->e[i].zone >= 0 && u.hi - u.lo >= FFL_STOREY) walk[r->e[i].zone] = 1;
    }
    for (pass = 0; pass < 2; ++pass) {  // 2. the level places: the large ones, then those she can walk to
        memset(s_seen, 0, sizeof s_seen);
        for (i = 0; i < r->nEnt; ++i) {
            int wide = 0, broad = 0, touch = 0, tread = 0, x, z;
            if (s_seen[i] || (r->e[i].sl & 127) >= 3 || s_k[i] != FFK_NONE) continue;
            n = FfdFlood(r, s_at, s_k, s_seen, s_q, i, 1, &u);
            if (!pass != (float)n * a1 >= FFL_BIG) continue;
            for (j = 0; j < n; ++j) s_patch[s_q[j]] = 0xFFFF;
            for (j = 0; j < n; ++j) {
                const int c = s_at[s_q[j]], cx = c % r->nx, cz = c / r->nx;
                int all = !wide && cx + b <= r->nx && cz + b <= r->nz;
                for (x = -1; x <= b && (all || x < 2); ++x)
                    for (z = -1; z <= b; ++z) {
                        const int in = x >= 0 && z >= 0 && x < b && z < b, next = (x < 2 && z < 2) && (!x || !z);
                        int hit = 0;
                        if ((!in && !next) || cx + x < 0 || cz + z < 0 || cx + x >= r->nx || cz + z >= r->nz) continue;
                        for (h = r->head[(cz + z) * r->nx + cx + x]; h >= 0; h = r->e[h].next) {
                            hit |= s_patch[h] == 0xFFFF;
                            touch += next && s_k[h] == FFK_GROUND && fabsf(r->e[h].y - r->e[s_q[j]].y) <= 24.0f;
                        }
                        if (in && !hit) all = 0;
                    }
                wide |= all;
            }
            for (j = 0; j < n && !broad; ++j) {  // a run of FFD_NARROW both ways through one cell
                const int c = s_at[s_q[j]], cx = c % r->nx, cz = c / r->nx, need = (int)ceilf(FFD_NARROW / r->cell - 0.01f);
                int len[2] = { 1, 1 };
                for (x = 0; x < 4; ++x)
                    for (z = 1; z < need; ++z) {
                        const int px = cx + (x == 0 ? z : x == 1 ? -z : 0), pz = cz + (x == 2 ? z : x == 3 ? -z : 0);
                        int hit = 0;
                        if (px < 0 || pz < 0 || px >= r->nx || pz >= r->nz) break;
                        for (h = r->head[pz * r->nx + px]; h >= 0; h = r->e[h].next) hit |= s_patch[h] == 0xFFFF;
                        if (!hit) break;
                        ++len[x >> 1];
                    }
                broad = len[0] >= need && len[1] >= need;
            }
            // v3.95.1 MIST: in a long room the cells are larger than FFL_CELL, and b of them fit on one tread: 2:8's stair up was no stair but four landings, and
            // one of those got a mist of its own, at its height in the whole room. So there: no landing what is that shallow between a step up and a step down
            for (x = 0; x < 2 && pass && wide && !touch && !f->out && (float)(b - 1) * r->cell < FFD_TREAD; ++x) {
                int lo = 1 << 20, hi = -1, up[2] = { 0, 0 }, dn[2] = { 0, 0 }, rim[2] = { 0, 0 };
                for (j = 0; j < n; ++j) {
                    const int c = s_at[s_q[j]], cx = c % r->nx, cz = c / r->nx, at = x ? cz : cx;
                    lo = at < lo ? at : lo, hi = at > hi ? at : hi;
                    for (z = 0; z < 2; ++z) {
                        const int px = cx + (x ? 0 : z ? 1 : -1), pz = cz + (x ? z ? 1 : -1 : 0);
                        int in = 0, u1 = 0, d1 = 0;
                        if (px < 0 || pz < 0 || px >= r->nx || pz >= r->nz) { ++rim[z]; continue; }
                        for (h = r->head[pz * r->nx + px]; h >= 0; h = r->e[h].next) {
                            const float d = r->e[h].y - r->e[s_q[j]].y;
                            in |= s_patch[h] == 0xFFFF, u1 |= d < -8.0f && d > -FFD_TREAD - 24.0f, d1 |= d > 8.0f && d < FFD_TREAD + 24.0f;
                        }
                        if (!in) ++rim[z], up[z] += u1, dn[z] += d1;
                    }
                }
                tread |= (hi - lo) < b && ((2 * up[0] > rim[0] && 2 * dn[1] > rim[1]) || (2 * up[1] > rim[1] && 2 * dn[0] > rim[0]));
            }
            for (j = 0; j < n; ++j) s_patch[s_q[j]] = 0;
            if (tread) continue;
            if ((pass && !(wide && r->e[i].zone >= 0 && walk[r->e[i].zone])) || (!touch && np >= 511)) continue;
            if (!pass && r->e[i].zone >= 0) walk[r->e[i].zone] = 1;
            if (!touch) ++np, s_p[np].y = (float)(u.y / n), s_p[np].a = (float)n * a1, s_p[np].soil = (float)u.soil / (float)n, s_p[np].L = -1, s_p[np].zone = r->e[i].zone, s_p[np].thin = !broad;
            if (!touch && r->e[i].zone >= 0) za[r->e[i].zone] += (float)n * a1;
            for (j = 0; j < n; ++j) s_k[s_q[j]] = (unsigned char)(touch ? FFK_GROUND : FFK_FLOOR), s_patch[s_q[j]] = (unsigned short)(touch ? 0 : np);
        }
    }
    memset(s_seen, 0, sizeof s_seen);
    for (i = 0; i < r->nEnt; ++i) {  // 3. what is left: the treads of a stair, or furniture and kerbs
        int k, m;
        if (s_seen[i] || (s_k[i] != FFK_NONE && s_k[i] != FFK_STAIR)) continue;
        n = FfdFlood(r, s_at, s_k, s_seen, s_q, i, 2, &u);
        for (m = u.bins, k = 0; m; m &= m - 1) ++k;
        k = u.big || (r->e[i].zone >= 0 && walk[r->e[i].zone] && k >= 3 && u.hi - u.lo >= FFD_FLIGHT) ? FFK_STAIR : FFK_LOOSE;
        for (j = 0; j < n; ++j) s_k[s_q[j]] = (unsigned char)k;
        if (k == FFK_STAIR) f->stairs += n, stair[r->e[i].zone >= 0 ? r->e[i].zone : FFL_ZONES - 1] = 1;
    }
    if (f->vis && f->vis->ok) drawn = FfdDrawn(f->vis, r, s_k, s_patch, s_at, np, s_no, ground);  // v3.93.1 MIST
#ifdef FFD_SAY
    FFD_SAY(f, r, s_k, s_patch, s_at, np);
#endif
    // 4. the heights: from the lowest up; what is a kerb apart is one, at the height most of it has
    for (i = 1, j = 1; i <= np; ++i) j = s_p[i].a > s_p[j].a ? i : j;
    for (i = 1; i <= np; ++i)
        if (drawn && s_no[i]) s_p[i].L = -2;  // v3.93.1 MIST: (an invisible lid, the top of a thing)
        else if (i != j && s_p[i].thin && !(s_p[i].zone >= 0 && (stair[s_p[i].zone] || za[s_p[i].zone] >= FFL_LARGE))) s_p[i].L = -2;
    for (;;) {
        FfdLayer *l;
        float best = 0.0f, all = 0.0f, soil = 0.0f;
        int lo = 0, way = 0;
        for (i = 1; i <= np; ++i)
            if (s_p[i].L == -1 && (!lo || s_p[i].y > s_p[lo].y)) lo = i;
        if (!lo) break;
        if (f->n >= FFD_LAYERS - 1) return 0;
        for (i = 1; i <= np; ++i)
            if (s_p[i].L == -1 && s_p[lo].y - s_p[i].y <= FFL_KERB && s_p[i].a > best) best = s_p[i].a, j = i;
        l = &f->L[f->n], l->y = s_p[j].y, l->ground = l->unseen = 0;
        for (i = 1; i <= np; ++i)
            // v3.109.0 MIST: or a kerb over the height it gets: 5:18's floors at 320, 285 and 256 were two mists, with a jagged edge where they met
            if (s_p[i].L == -1 && (s_p[lo].y - s_p[i].y <= FFL_KERB || l->y - s_p[i].y <= FFL_KERB)) s_p[i].L = f->n, all += s_p[i].a, soil += s_p[i].a * s_p[i].soil, way |= s_p[i].zone >= 0 && stair[s_p[i].zone];
        if (f->n && ((all < FFL_BIG && f->L[f->n - 1].y - l->y < FFL_LARGE_H) || (all < FFL_LARGE && !way && f->L[f->n - 1].y - l->y < FFL_STOREY + 40.0f))) {  // (a step's platform; a large piece of furniture: no height of its own)
            for (i = 1; i <= np; ++i)
                if (s_p[i].L == f->n) s_p[i].L = -2;
            continue;
        }
        l->lo = l->hi = l->y, l->ends = f->out || f->n > 0 || !(2.0f * soil > all), ++f->n;
    }
    if (ground) {
        FfdLayer *l = &f->L[f->n++];
        for (i = 1; i <= np; ++i) flat += s_p[i].L >= 0 ? s_p[i].a : 0.0f;
        few = known && hill < flat;  // v3.109.0 MIST: a few ramps between level floors (3:17): theirs alone, no second mist over the whole room at the ramps' heights
        l->ground = 1, l->ends = few, l->unseen = 0, l->y = l->hi = -1e9f, l->lo = 1e9f;
        for (i = 0; i < f->n - 1 && !few; ++i) f->L[i].ends = 1;
        for (i = 0; i < r->nEnt; ++i)
            if (s_k[i] == FFK_GROUND) l->lo = r->e[i].y < l->lo ? r->e[i].y : l->lo, l->hi = r->e[i].y > l->hi ? r->e[i].y : l->hi;
        l->y = l->hi;
    }
    f->open = f->n > 1 && f->stairs;
    if (!f->n) return f->ok = f->stairs * 2 > r->nEnt;  // (nothing but a stair)
    // 5. the maps
    FfdGrid(r, &f->x0, &f->z0, &f->cell, &f->nx, &f->nz);
    if (f->nx > FFD_SIDE || f->nz > FFD_SIDE || f->nx * f->nz * f->n > FFD_POOL) return 0;
    memset(f->solid, 0, sizeof f->solid), memset(f->bed, 0, sizeof f->bed);
    rad = (int)(FFD_SOFT / f->cell + 0.5f), rad = rad < 1 ? 1 : rad;
    for (n = 0; n < f->n; ++n) {
        FfdLayer *l = &f->L[n];
        int tight;  // v3.95.1 MIST: an upper floor that is drawn: its mist ends at its walls (under the open sky FFD_ENDS is short enough)
        l->at = n * f->nx * f->nz;
        for (pass = 0; pass < (l->ground ? 2 : 1); ++pass) {  // (the ground: its heights first, then what is no ground there)
            for (j = 0; j < f->nz; ++j)
                for (i = 0; i < f->nx; ++i) {
                    const int c = j * f->nx + i, x = (int)floorf((f->x0 + ((float)i + 0.5f) * f->cell - r->x0) / r->cell), z = (int)floorf((f->z0 + ((float)j + 0.5f) * f->cell - r->z0) / r->cell);
                    int one = 0, no = 0, own = 0;
                    if (!pass || !l->ground) s_st[c] = 0;
                    if (x < 0 || z < 0 || x >= r->nx || z >= r->nz) continue;
                    for (h = r->head[z * r->nx + x]; h >= 0; h = r->e[h].next) {
                        const int k = s_k[h];
                        const float t = (l->ground ? f->gy[c] : l->y) - r->e[h].y;  // so high over the layer's floor
                        if (l->ground && !pass) {
                            if (k == FFK_GROUND && (!one || r->e[h].y > f->gy[c])) f->gy[c] = r->e[h].y, one = 1;
                        } else if (k == FFK_STAIR && t > FFL_KERB && t < FFD_LOW) no = 2;  // (the lower treads, also over a floor that goes on under them)
                        else if (l->ground ? k == FFK_GROUND : k == FFK_FLOOR && s_p[s_patch[h]].L == n) one = own = 1;
                        else if (l->ground && l->ends) no = 1;  // v3.109.0 MIST
                        else if (fabsf(t) <= FFL_KERB) one |= k != FFK_STAIR;  // (a tread: as the nearest place beside it: the first one still has mist)
                        else if (t < FFD_LOW && k != FFK_LOOSE && !(k == FFK_FLOOR && s_p[s_patch[h]].L < 0)) no = 1;
                    }
                    if (one && no < 2) s_st[c] = own || !n || l->ground || f->out == 2 ? 1 : 6;  // (6: only at its height: FfdJoin; v3.109.0 MIST: under the open sky too)
                    else if (no) s_st[c] = 2;
                }
            if (l->ground && !pass) {
                if (known && !l->ends) FfdGround(f->vis, s_st, f->gy, s_q);  // v3.109.0 MIST
                FfdFill(f->nx, f->nz, s_st, s_d, f->gy);
                memcpy(s_b, f->gy, sizeof s_b), FfdBlur(f->nx, f->nz, f->gy, s_a, 1);
                for (i = 0; i < f->nx * f->nz; ++i)
                    if (s_d[i] == 0.0f && known) f->gy[i] = s_b[i];  // v3.109.0 MIST: (known heights are the drawn ones: only what was filled in is smoothed)
                for (i = 0; i < f->nx * f->nz; ++i) l->lo = f->gy[i] < l->lo ? f->gy[i] : l->lo, l->hi = f->gy[i] > l->hi ? f->gy[i] : l->hi;
                l->y = l->hi;
                for (i = 0; i < f->nx * f->nz; ++i) s_st[i] = s_d[i] == 0.0f;
            }
        }
        if (n > 0 && !l->ground && f->out != 2) FfdJoin(f->nx, f->nz, s_st, s_q);  // v3.95.1 MIST; v3.109.0 MIST: + under the open sky (4:21: flecks on the ledge of the round wall)
        if (drawn && !l->ground) l->unseen = FfdSpread(f->vis, l->y, s_st, s_o, s_q, n > 0 && !f->out);  // v3.93.1 MIST
        tight = drawn && !l->ground && !l->unseen && !f->out;
        for (i = 0; i < f->nx * f->nz; ++i)
            if (s_st[i] == 1 || s_st[i] == 4) f->solid[(l->at + i) >> 3] |= 1 << ((l->at + i) & 7), f->bed[(l->at + i) >> 3] |= 1 << ((l->at + i) & 7);
            else if (drawn && FfvAt(f->vis, i, l->ground ? f->gy[i] : l->y, FFL_KERB, n ? FFL_KERB : FFD_BED)) f->bed[(l->at + i) >> 3] |= 1 << ((l->at + i) & 7);
        if (l->ground) memset(s_o, 0, sizeof s_o);
        else {
            FfdOpen(f, l, s_st, s_o, s_q, f->n == 1);
            for (i = 0; i < f->nx * f->nz; ++i)
                if (s_st[i] == 4) s_st[i] = 1;
                else if (!s_st[i] && s_o[i] == 3 && n > 0) s_st[i] = 2;  // (nothing there: past an upper floor's edge)
                else if (s_st[i] == 2 && s_o[i] < 2) s_st[i] = s_o[i] ? 0 : 3, s_o[i] = s_o[i] ? 4 : 0;  // (a wall: the mist goes on up to it, and not into the stairwell behind it)
                // v3.95.1 MIST: nor over anything else that lies behind an upper floor's walls. FFD_KEEP is for furniture, and FfdSpread knows what stands
                // on the floor: the mist of 9:2's platform hung in the air 500 units past its rail
                else if (!s_st[i] && s_o[i] < 2 && n > 0 && tight) s_st[i] = s_o[i] ? 0 : 3, s_o[i] = s_o[i] ? 4 : 0;
        }
        FfdFill(f->nx, f->nz, s_st, s_d, NULL);
        for (i = 0; i < f->nx * f->nz && !l->ends; ++i)
            if (s_st[i] == 2 && s_d[i] * f->cell > FFD_BESIDE) s_st[i] = 1;  // (a stair takes nothing away from the ground far beside it)
        for (i = 0; i < f->nx * f->nz; ++i) s_d[i] = s_st[i] != 1 ? 0.0f : f->n == 1 && s_o[i] < 2 && !l->ground && !f->out ? 1.0f : l->ends ? FfdEnd(s_d[i] * f->cell, (n > 0 || f->out == 2) && (s_o[i] == 2 || s_o[i] == 3), f->out) : 1.0f;
        for (i = pass = 0; i < f->nx * f->nz; ++i) s_b[i] = s_st[i] != 3 ? 1.0f : 0.0f, pass |= s_st[i] == 3;
        FfdBlur(f->nx, f->nz, s_d, s_a, rad);
        if (pass) FfdBlur(f->nx, f->nz, s_b, s_a, rad);  // (what is behind a wall takes nothing away)
        l->bx[0] = l->bx[1] = 1e9f, l->bx[2] = l->bx[3] = -1e9f;
        for (i = 0, all = 0.0f; i < f->nx * f->nz; ++i) {
            const float v = s_st[i] == 3 ? 0.0f : 2.0f * s_d[i] / (s_b[i] > 0.01f ? s_b[i] : 0.01f) - 1.0f, u = v > 0.0f ? v < 0.9999f ? v : 1.0f : 0.0f;
            f->m[l->at + i] = (unsigned char)(255.0f * (s_o[i] == 4 ? 0.4f * u : u) + 0.5f), all += u;
            if (u > 0.0f || (f->solid[(l->at + i) >> 3] >> ((l->at + i) & 7) & 1)) {
                const float x = f->x0 + ((float)(i % f->nx) + 0.5f) * f->cell, z = f->z0 + ((float)(i / f->nx) + 0.5f) * f->cell;
                l->bx[0] = x < l->bx[0] ? x : l->bx[0], l->bx[1] = z < l->bx[1] ? z : l->bx[1], l->bx[2] = x > l->bx[2] ? x : l->bx[2], l->bx[3] = z > l->bx[3] ? z : l->bx[3];
            }  // (4: the wall's own cell, half of it is the other side)
        }
        if (all > (float)(f->nx * f->nz) - 0.5f) l->ends = 0, f->plain = f->n == 1 && !l->ground;  // (one level floor with walls all round it: a plane, as ever)
        if (n > 0 && all * f->cell * f->cell < (f->L[n - 1].y - l->y < 300.0f && !l->ground ? tight ? FFD_LITTLEUP1 : FFD_LITTLEUP : tight ? FFD_LITTLE1 : FFD_LITTLE)) {  // so little of it: a white blob on a step: none
            for (i = l->at; i < l->at + f->nx * f->nz; ++i) f->solid[i >> 3] &= ~(1 << (i & 7)), f->bed[i >> 3] &= ~(1 << (i & 7));
            for (i = 0; i < 512; ++i) s_p[i].L = s_p[i].L == n ? -1 : s_p[i].L > n ? s_p[i].L - 1 : s_p[i].L;
            for (--f->n, i = n--; i < f->n; ++i) f->L[i] = f->L[i + 1];
        }
    }
    for (n = 1; n < f->n && !f->out; ++n)
        if (!f->L[n].ground) FfdMargin(f, n, s_o, s_q);  // v4.8.0 EDGE
    for (n = 0; n < f->n; ++n) FfdOff(f, &f->L[n]);  // v3.123.0 MIST
    return f->ok = 1;
}
#define FFD_BEDK 0.42f
// v3.95.1 MIST: + half a cell round it (a cell counts by its middle). v3.109.0 MIST: the line half way between the cells' middles, not the cells' own corners:
// beside the round walls of the Water Prison the mist stood out over the void in steps
static __forceinline int FfdBed(const FflField *f, const FfdLayer *l, float x, float z)
{
    const float u = (x - f->x0) / f->cell - 0.5f, v = (z - f->z0) / f->cell - 0.5f, fu = u - floorf(u), fv = v - floorf(v);
    float sum = 0.0f;
    int k;
    for (k = 0; k < 4; ++k) {
        const int i = (int)floorf(u) + (k & 1), j = (int)floorf(v) + (k >> 1), c = l->at + j * f->nx + i;
        if (i >= 0 && j >= 0 && i < f->nx && j < f->nz && (f->bed[c >> 3] >> (c & 7) & 1)) sum += (k & 1 ? fu : 1.0f - fu) * (k >> 1 ? fv : 1.0f - fv);
    }
    return sum >= FFD_BEDK;
}
// v3.123.0 MIST: how far (x, z) is from that line, units; 0: inside it. (No new limit: FfdBed still says where the mist stands before the void as before a wall)
static __forceinline float FfdBeside(const FflField *f, const FfdLayer *l, float x, float z)
{
    float u = (x - f->x0) / f->cell - 0.5f, v = (z - f->z0) / f->cell - 0.5f, a = u, b = v, d;
    const unsigned char *m;
    int i, j;
    u = !(u > 0.0f) ? 0.0f : u < (float)f->nx - 1.001f ? u : (float)f->nx - 1.001f, v = !(v > 0.0f) ? 0.0f : v < (float)f->nz - 1.001f ? v : (float)f->nz - 1.001f;
    a = fabsf(a - u), b = fabsf(b - v), i = (int)u, j = (int)v, u -= (float)i, v -= (float)j, m = f->off + l->at + j * f->nx + i;
    d = (((float)m[0] + (float)(m[1] - m[0]) * u) * (1.0f - v) + ((float)m[f->nx] + (float)(m[f->nx + 1] - m[f->nx]) * u) * v) * (1.0f / 16.0f) - (1.0f - FFD_BEDK);
    return ((d > 0.0f ? d : 0.0f) + (a > b ? a : b)) * f->cell;  // (past the map: at least so much farther)
}
static __forceinline int FfdSolid(const FflField *f, const FfdLayer *l, float x, float z)
{
    const int i = (int)((x - f->x0) / f->cell), j = (int)((z - f->z0) / f->cell), c = l->at + j * f->nx + i;
    return x > f->x0 && z > f->z0 && i < f->nx && j < f->nz && (f->solid[c >> 3] >> (c & 7) & 1);
}
// how much mist of layer l lies over (x, z), 0 .. 1; y (may be NULL): the layer's floor there
static __forceinline float FfdAt(const FflField *f, const FfdLayer *l, float x, float z, float *y)
{
    float fx = (x - f->x0) / f->cell - 0.5f, fz = (z - f->z0) / f->cell - 0.5f;
    const unsigned char *m;
    int i, j, c;
    fx = !(fx > 0.0f) ? 0.0f : fx < (float)f->nx - 1.001f ? fx : (float)f->nx - 1.001f, fz = !(fz > 0.0f) ? 0.0f : fz < (float)f->nz - 1.001f ? fz : (float)f->nz - 1.001f;
    i = (int)fx, j = (int)fz, fx -= (float)i, fz -= (float)j, c = j * f->nx + i, m = f->m + l->at + c;
    if (y) {
        const float *g = f->gy + c;
        *y = !l->ground ? l->y : (g[0] + (g[1] - g[0]) * fx) * (1.0f - fz) + (g[f->nx] + (g[f->nx + 1] - g[f->nx]) * fx) * fz;
    }
    if (m[0] == m[1] && m[0] == m[f->nx] && m[0] == m[f->nx + 1]) return (float)m[0] * (1.0f / 255.0f);
    return (((float)m[0] + (float)(m[1] - m[0]) * fx) * (1.0f - fz) + ((float)m[f->nx] + (float)(m[f->nx + 1] - m[f->nx]) * fx) * fz) * (1.0f / 255.0f);
}
#endif
