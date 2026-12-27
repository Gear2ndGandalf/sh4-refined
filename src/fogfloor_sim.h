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
#define FFD_LOW 150.0f           // a stair this high over a floor lies over its mist, not in it
#define FFD_SOFT 80.0f           // an edge is soft over about twice this, all of it on the floor's side: over a railing and on a stair there is nothing
#define FFD_BESIDE 120.0f
#define FFD_LITTLE 120000.0f      // a floor with less mist than this (3.4 square metres) has none ...
#define FFD_LITTLEUP 530000.0f    // ... nor a platform of 15 less than 1.6 m up
#define FFD_KEEP 240.0f          // past the last floor she can walk on the mist goes on this far (furniture, a wall) ...
#define FFD_KEEPO 0.0f            // v3.91.2 JOIN (FflField.out): in front of a void the mist ends with the floor itself; let it go on past the wall
#define FFD_ENDO 90.0f            // as in the room, and it hangs over the void as a band. The room's own things keep the long end: furniture stands in it
#define FFD_KEEPS 60.0f           // under the open sky a far house or the water shows past the walls beside the sky: one short end for things and sky
#define FFD_ENDS 200.0f           // alike, or the one has mist and the other none: an edge at the horizon
#define FFD_END 700.0f           // ... and has ended here: a roof's mist does not reach the houses round it
enum { FFK_NONE, FFK_FLOOR, FFK_GROUND, FFK_STAIR, FFK_LOOSE };
typedef struct { float y, lo, hi; int ground, ends, at; } FfdLayer;  // y: its height; ground: gy has it, from lo (the highest) to hi; ends: past FFD_END nothing; at: its map in m
typedef struct {
    int out;  // v3.91.2 JOIN: set by the caller BEFORE FfdBuild: 0 a room, 1 one under the open sky, 2 the second map of a room in a void, for the void (fog_sim.h kFogSky)
    int ok, n, nx, nz, stairs, open, plain;  // ok 0: nothing known: her floor, as FflStep says; n 0: a stair and nothing else: no mist; open: she can walk down into another layer
    float x0, z0, cell;
    FfdLayer L[FFD_LAYERS];      // the lowest first
    float gy[FFD_SIDE * FFD_SIDE];
    unsigned char m[FFD_POOL], solid[FFD_POOL / 8];  // solid: a bit a cell: the floor itself is there (a ray ends on it, mist or not)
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
static int FfdBuild(FflField *f, const FflRoom *r, const unsigned char *file, unsigned size)
{
    static unsigned short s_at[FFL_ENT], s_q[FFL_ENT], s_patch[FFL_ENT];  // (game thread only)
    static unsigned char s_k[FFL_ENT], s_seen[FFL_ENT], s_st[FFD_SIDE * FFD_SIDE], s_o[FFD_SIDE * FFD_SIDE];
    static float s_d[FFD_SIDE * FFD_SIDE], s_a[FFD_SIDE * FFD_SIDE], s_b[FFD_SIDE * FFD_SIDE];
    static struct { float y, a, soil; int L, zone, thin; } s_p[512];
    float za[FFL_ZONES] = { 0 };
    unsigned char walk[FFL_ZONES] = { 0 }, stair[FFL_ZONES] = { 0 };
    const float a1 = r->cell * r->cell;
    const int b = (int)ceilf(FFD_WIDE / r->cell - 0.01f) > 2 ? (int)ceilf(FFD_WIDE / r->cell - 0.01f) : 2;
    int i, j, h, n, np = 0, ground = 0, rad, pass;
    float w, all;
    FfdRun u;
    f->ok = f->n = f->stairs = f->open = f->plain = 0;
    if (!r->ok || !r->nEnt) return 0;
    g_fflWalls = 0, FflWalk(NULL, file, size, 2, NULL);
    for (i = 0; i < r->nx * r->nz; ++i)
        for (h = r->head[i]; h >= 0; h = r->e[h].next) s_at[h] = (unsigned short)i;
    memset(s_k, 0, sizeof s_k), memset(s_seen, 0, sizeof s_seen), memset(s_patch, 0, sizeof s_patch);
    for (i = 0; i < r->nEnt; ++i) {  // 1. the sloped runs
        int k;
        if (s_seen[i] || (r->e[i].sl & 127) < 3) continue;
        n = FfdFlood(r, s_at, s_k, s_seen, s_q, i, 0, &u);
        if (2 * u.soil > n) k = (float)n * a1 >= FFL_BIG ? FFK_GROUND : FFK_LOOSE;
        else if (u.hi - u.lo < FFD_CLIMB) k = FFK_LOOSE;
        else if (u.sum >= FFD_STEEP * (float)n || (float)u.over >= 0.5f * FFD_OVER * (float)n || u.hi - u.lo >= FFD_LONG) k = FFK_STAIR;
        else k = (float)n * a1 >= FFL_BIG ? FFK_GROUND : FFK_LOOSE;
        for (j = 0; j < n; ++j) s_k[s_q[j]] = (unsigned char)k;
        ground |= k == FFK_GROUND;
        if (k == FFK_STAIR && r->e[i].zone >= 0 && u.hi - u.lo >= FFL_STOREY) walk[r->e[i].zone] = 1;
    }
    for (pass = 0; pass < 2; ++pass) {  // 2. the level places: the large ones, then those she can walk to
        memset(s_seen, 0, sizeof s_seen);
        for (i = 0; i < r->nEnt; ++i) {
            int wide = 0, broad = 0, touch = 0, x, z;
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
            for (j = 0; j < n; ++j) s_patch[s_q[j]] = 0;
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
    // 4. the heights: from the lowest up; what is a kerb apart is one, at the height most of it has
    for (i = 1, j = 1; i <= np; ++i) j = s_p[i].a > s_p[j].a ? i : j;
    for (i = 1; i <= np; ++i)
        if (i != j && s_p[i].thin && !(s_p[i].zone >= 0 && (stair[s_p[i].zone] || za[s_p[i].zone] >= FFL_LARGE))) s_p[i].L = -2;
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
        l = &f->L[f->n], l->y = s_p[j].y, l->ground = 0;
        for (i = 1; i <= np; ++i)
            if (s_p[i].L == -1 && s_p[lo].y - s_p[i].y <= FFL_KERB) s_p[i].L = f->n, all += s_p[i].a, soil += s_p[i].a * s_p[i].soil, way |= s_p[i].zone >= 0 && stair[s_p[i].zone];
        if (f->n && ((all < FFL_BIG && f->L[f->n - 1].y - l->y < FFL_LARGE_H) || (all < FFL_LARGE && !way && f->L[f->n - 1].y - l->y < FFL_STOREY + 40.0f))) {  // (a step's platform; a large piece of furniture: no height of its own)
            for (i = 1; i <= np; ++i)
                if (s_p[i].L == f->n) s_p[i].L = -2;
            continue;
        }
        l->lo = l->hi = l->y, l->ends = f->out || f->n > 0 || !(2.0f * soil > all), ++f->n;
    }
    if (ground) {
        FfdLayer *l = &f->L[f->n++];
        l->ground = 1, l->ends = 0, l->y = l->hi = -1e9f, l->lo = 1e9f;
        for (i = 0; i < f->n - 1; ++i) f->L[i].ends = 1;
        for (i = 0; i < r->nEnt; ++i)
            if (s_k[i] == FFK_GROUND) l->lo = r->e[i].y < l->lo ? r->e[i].y : l->lo, l->hi = r->e[i].y > l->hi ? r->e[i].y : l->hi;
        l->y = l->hi;
    }
    f->open = f->n > 1 && f->stairs;
    if (!f->n) return f->ok = f->stairs * 2 > r->nEnt;  // (nothing but a stair)
    // 5. the maps
    w = (float)(r->nx > r->nz ? r->nx : r->nz) * r->cell + 2.0f * FFD_END;
    f->cell = w / (float)(FFD_SIDE - 1) > FFL_CELL ? w / (float)(FFD_SIDE - 1) : FFL_CELL, f->x0 = r->x0 - FFD_END, f->z0 = r->z0 - FFD_END;
    f->nx = (int)(((float)r->nx * r->cell + 2.0f * FFD_END) / f->cell) + 1, f->nz = (int)(((float)r->nz * r->cell + 2.0f * FFD_END) / f->cell) + 1;
    if (f->nx > FFD_SIDE || f->nz > FFD_SIDE || f->nx * f->nz * f->n > FFD_POOL) return 0;
    memset(f->solid, 0, sizeof f->solid);
    rad = (int)(FFD_SOFT / f->cell + 0.5f), rad = rad < 1 ? 1 : rad;
    for (n = 0; n < f->n; ++n) {
        FfdLayer *l = &f->L[n];
        l->at = n * f->nx * f->nz;
        for (pass = 0; pass < (l->ground ? 2 : 1); ++pass) {  // (the ground: its heights first, then what is no ground there)
            for (j = 0; j < f->nz; ++j)
                for (i = 0; i < f->nx; ++i) {
                    const int c = j * f->nx + i, x = (int)floorf((f->x0 + ((float)i + 0.5f) * f->cell - r->x0) / r->cell), z = (int)floorf((f->z0 + ((float)j + 0.5f) * f->cell - r->z0) / r->cell);
                    int one = 0, no = 0;
                    if (!pass || !l->ground) s_st[c] = 0;
                    if (x < 0 || z < 0 || x >= r->nx || z >= r->nz) continue;
                    for (h = r->head[z * r->nx + x]; h >= 0; h = r->e[h].next) {
                        const int k = s_k[h];
                        const float t = (l->ground ? f->gy[c] : l->y) - r->e[h].y;  // so high over the layer's floor
                        if (l->ground && !pass) {
                            if (k == FFK_GROUND && (!one || r->e[h].y > f->gy[c])) f->gy[c] = r->e[h].y, one = 1;
                        } else if (k == FFK_STAIR && t > FFL_KERB && t < FFD_LOW) no = 2;  // (the lower treads, also over a floor that goes on under them)
                        else if (l->ground ? k == FFK_GROUND : k == FFK_FLOOR && s_p[s_patch[h]].L == n) one = 1;
                        else if (fabsf(t) <= FFL_KERB) one |= k != FFK_STAIR;  // (a tread: as the nearest place beside it: the first one still has mist)
                        else if (t < FFD_LOW && k != FFK_LOOSE && !(k == FFK_FLOOR && s_p[s_patch[h]].L < 0)) no = 1;
                    }
                    if (one && no < 2) s_st[c] = 1;
                    else if (no) s_st[c] = 2;
                }
            if (l->ground && !pass) {
                FfdFill(f->nx, f->nz, s_st, s_d, f->gy), FfdBlur(f->nx, f->nz, f->gy, s_a, 1);
                for (i = 0; i < f->nx * f->nz; ++i) s_st[i] = s_d[i] == 0.0f;
            }
        }
        for (i = 0; i < f->nx * f->nz; ++i)
            if (s_st[i] == 1) f->solid[(l->at + i) >> 3] |= 1 << ((l->at + i) & 7);
        if (l->ground) memset(s_o, 0, sizeof s_o);
        else {
            FfdOpen(f, l, s_st, s_o, s_q, f->n == 1);
            for (i = 0; i < f->nx * f->nz; ++i)
                if (!s_st[i] && s_o[i] == 3 && n > 0) s_st[i] = 2;  // (nothing there: past an upper floor's edge)
                else if (s_st[i] == 2 && s_o[i] < 2) s_st[i] = s_o[i] ? 0 : 3, s_o[i] = s_o[i] ? 4 : 0;  // (a wall: the mist goes on up to it, and not into the stairwell behind it)
        }
        FfdFill(f->nx, f->nz, s_st, s_d, NULL);
        for (i = 0; i < f->nx * f->nz && !l->ends; ++i)
            if (s_st[i] == 2 && s_d[i] * f->cell > FFD_BESIDE) s_st[i] = 1;  // (a stair takes nothing away from the ground far beside it)
        for (i = 0; i < f->nx * f->nz; ++i) s_d[i] = s_st[i] != 1 ? 0.0f : f->n == 1 && s_o[i] < 2 && !l->ground && !f->out ? 1.0f : l->ends ? FfdEnd(s_d[i] * f->cell, (n > 0 || f->out == 2) && (s_o[i] == 2 || s_o[i] == 3), f->out) : 1.0f;
        for (i = pass = 0; i < f->nx * f->nz; ++i) s_b[i] = s_st[i] != 3 ? 1.0f : 0.0f, pass |= s_st[i] == 3;
        FfdBlur(f->nx, f->nz, s_d, s_a, rad);
        if (pass) FfdBlur(f->nx, f->nz, s_b, s_a, rad);  // (what is behind a wall takes nothing away)
        for (i = 0, all = 0.0f; i < f->nx * f->nz; ++i) {
            const float v = s_st[i] == 3 ? 0.0f : 2.0f * s_d[i] / (s_b[i] > 0.01f ? s_b[i] : 0.01f) - 1.0f, u = v > 0.0f ? v < 0.9999f ? v : 1.0f : 0.0f;
            f->m[l->at + i] = (unsigned char)(255.0f * (s_o[i] == 4 ? 0.4f * u : u) + 0.5f), all += u;  // (4: the wall's own cell, half of it is the other side)
        }
        if (all > (float)(f->nx * f->nz) - 0.5f) l->ends = 0, f->plain = f->n == 1 && !l->ground;  // (one level floor with walls all round it: a plane, as ever)
        if (n > 0 && all * f->cell * f->cell < (f->L[n - 1].y - l->y < 300.0f && !l->ground ? FFD_LITTLEUP : FFD_LITTLE)) {  // so little of it: a white blob on a step: none
            for (i = l->at; i < l->at + f->nx * f->nz; ++i) f->solid[i >> 3] &= ~(1 << (i & 7));
            for (i = 0; i < 512; ++i) s_p[i].L = s_p[i].L == n ? -1 : s_p[i].L > n ? s_p[i].L - 1 : s_p[i].L;
            for (--f->n, i = n--; i < f->n; ++i) f->L[i] = f->L[i + 1];
        }
    }
    return f->ok = 1;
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
