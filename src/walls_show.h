// v3.91.2 GROUP: See Through Walls: which groups go (the pure part; test\walls_show_test.c). No game memory, no device.
//
//   * Small: a group goes when some part of it stands between the eye and her body. All that stand there go, so she is always seen whole.
//   * Wide: also a wall or a thing that hides a good part of the place close round her: a place that she sees (from her head, chest or hips) and the eye does not.
//   * What hides nothing stays. So does what is not nearer than she is, and the floor (the stair, the box) she stands on while the eye is over it. A floor or a ceiling goes only for her body.
//   * v4.7.0 FOOT: a place to step on (Group.foot) that the eye sees from above stays ("should only cull the outside of walls and objects"), also where its edge hides her legs;
//     when hardly anything of her head and chest is to be seen for such places (she is under a storey's floor, the eye over it) it goes by itself, half: she shows through it.
// A group is asked for as a whole and has one share, 0 (there) to 1 (gone), in real time; it holds a while, so nothing flickers while the camera moves.
// The lines ask the whole room, also what is gone already: what is open does not change the answer.
#ifndef WALLS_SHOW_H
#define WALLS_SHOW_H
#include "walls_group.h"

enum { SHOW_THINGS = 96, SHOW_THING0 = GRP_MOST, SHOW_IDS = GRP_MOST + SHOW_THINGS, SHOW_MOST = 128, SHOW_ROWS = 11, SHOW_COLS = 5, SHOW_TURNS = 4, SHOW_AT = 4 };
#define SHOW_OPEN_S 0.12f   // from there to gone, seconds
#define SHOW_SHUT_S 0.25f   // and back
#define SHOW_HOLD_S 0.45f   // so long nothing of it was in the way: it comes back ...
#define SHOW_HOLD_N 10      // ... and so many pictures
#define SHOW_MUCH 0.12f     // so much of the place round her hidden by one group: it goes (Wide) ...
#define SHOW_LITTLE 0.05f   // ... until it is less than this
#define SHOW_STAND 15       // so many of the 55 lines to her body must what she stands on hide before it goes (the eye is under the floor)
#define SHOW_BEFORE 60.0f   // so much nearer than she is, to count there
#define SHOW_BIG 300.0f     // v3.91.3 WALL: a thing so large both ways (its second longest side) is as large as a wall: it stays, very faint
#define SHOW_RAYS 450       // lines asked for the place round her in one picture ...
#define SHOW_FIRST 2400     // ... and in the first one (all points but in the largest rooms)
#define SHOW_UPPER 7        // v4.7.0 FOOT: the lines from this row on go to her chest and head (20 of the 55)
#define SHOW_LOST 12        // so many of them hidden by places to step on that the eye sees from above: these go ...
#define SHOW_FOUND 5        // ... until it is no more than this
#define SHOW_VEIL 0.7f      // ... so far at most: no black hole where a floor is
typedef struct { unsigned short id; int body, want, votes, quiet, top, veil; float share, off, deep; } ShowOne;  // deep: 0 as far as SHOW_VEIL, 1 all the way
typedef struct {
    ShowOne one[SHOW_MOST]; int n;                     // the groups that go, are gone or come back
    unsigned char level[SHOW_IDS];                     // 0 there .. 255 gone, by group (a parent's: ShowLevel)
    signed char state[SEE_N];                          // the grid: 1 a place is hidden there, 0 not, -1 outside
    unsigned short by[SEE_N][SHOW_AT];                 // ... by these groups (0: none)
    int next, from, rays, turn, warm, stand, lost;     // the point asked next; ...; the group she stands on; v4.7.0 FOOT: the lines to her chest and head that places to step on hide
    float eye;                                         // v4.7.0 FOOT: how high the eye is (y grows downwards)
} Show;

static void ShowForget(Show *c) { memset(c, 0, sizeof *c); }  // another room, another camera
static ShowOne *ShowGet(Show *c, int id)
{
    int i;
    if (id <= 0 || id >= SHOW_IDS) return NULL;
    for (i = 0; i < c->n; ++i) if (c->one[i].id == id) return &c->one[i];
    if (c->n >= SHOW_MOST) return NULL;
    memset(&c->one[c->n], 0, sizeof c->one[0]);
    c->one[c->n].id = (unsigned short)id;
    return &c->one[c->n++];
}
static int ShowKind(const Group *g, int ng, int id) { return id >= SHOW_THING0 ? GRP_THING : id > 0 && id < ng ? g[id].kind : GRP_NONE; }
// v4.7.0 FOOT: a place to step on goes with what it is part of, or hangs on, only as far as the eye is under it: 0 .. 1, not from one to the other at once
#define SHOW_FLOOR 20.0f
static float ShowFloor(const Show *c, const Group *q)
{
    const float t = 1.0f - (0.5f * (q->lo[1] + q->hi[1]) - c->eye) / SHOW_FLOOR;
    return !(t > 0.0f) ? 0.0f : t < 1.0f ? t : 1.0f;
}
static int ShowOver(const Group *g, int ng, int id, float dy) { return id > 0 && id < ng && g[id].foot && dy > 0.0f; }  // this line meets it from above
static int ShowWho(const Group *g, int ng, int id) { return id > 0 && id < ng && g[id].base ? g[id].base : id; }         // the group that is asked for where this one is met from below
static void ShowBody(const SeeWorld *m, const SeeView *v, Show *c, const Group *g, int ng, int turn)  // everything before her body, a quarter of the points
{
    const float half = SEE_BODY > SEE_BODY_K * v->high ? SEE_BODY : SEE_BODY_K * v->high;
    int x, y, k;
    for (y = 0; y < SHOW_ROWS; ++y)
        for (x = -1; x <= SHOW_COLS; ++x) {  // (the two outside: past her sides, only for what is open already: it stays open there, so nothing flickers at an edge)
            const float up = (0.03f + 0.94f * ((float)y + (turn & 1 ? 0.75f : 0.25f)) / SHOW_ROWS) * v->high;
            const int past = x < 0 || x == SHOW_COLS;
            const float side = past ? (x < 0 ? -1.4f : 1.4f) * half : (2.0f * ((float)x + (turn & 2 ? 0.75f : 0.25f)) / SHOW_COLS - 1.0f) * half * 1.04f;
            float d[3], l;
            SeeBag bag;
            int was;
            for (k = 0; k < 3; ++k) d[k] = v->feet[k] + v->right[k] * side - v->eye[k];
            d[1] -= up, l = sqrtf(SeeDot(d, d));
            if (!(l > 60.0f) || (past && !c->n)) continue;
            bag.n = 0, ++c->rays;
            SeeAll(m, v->eye, d, 0.0f, 1.0f - 30.0f / l, &bag);
            for (k = was = 0; k < bag.n; ++k)  // v4.7.0 FOOT: places to step on, from above: they hide her chest and head?
                if (ShowOver(g, ng, bag.id[k], d[1])) {
                    ShowOne *const o = past || y < SHOW_UPPER ? NULL : ShowGet(c, bag.id[k]);
                    if (o) ++o->top, was = 1;
                    bag.id[k] = 0;
                }
            c->lost += was;
            for (k = 0; k < bag.n; ++k) {
                ShowOne *o;
                bag.id[k] = (unsigned short)ShowWho(g, ng, bag.id[k]);
                for (was = 0; was < k && bag.id[was] != bag.id[k]; ++was) {}
                if (was < k) continue;  // (a thing and its floor are one)
                if (ShowKind(g, ng, bag.id[k]) == GRP_NONE || (past && !c->level[bag.id[k]])) continue;
                if ((o = ShowGet(c, bag.id[k])) != NULL && (!past || o->share > 0.0f)) ++o->body;
            }
        }
}
// The line through this place of the picture: which groups hide a place that she sees
static void ShowPoint(const SeeWorld *m, const SeeView *v, Show *c, const Group *g, int ng, int at, float px, float py)
{
    float d[3], x[3], len, t = 0.0f, hit = 0.0f, last = 0.0f;
    unsigned short by[SHOW_AT] = { 0 };
    int i, k, n = 0, id = 0, found = 0, clear = 0;
    c->state[at] = 0, memset(c->by[at], 0, sizeof c->by[at]);
    for (k = 0; k < 3; ++k) d[k] = v->fwd[k] + v->right[k] * px * v->kx - v->down[k] * py * v->ky;  // (a step of 1 is a depth of 1)
    len = sqrtf(SeeDot(d, d));
    for (i = 0; i < SEE_LAYERS; ++i) {
        int more;
        ++c->rays;
        more = SeeCast(m, v->eye, d, t, 60000.0f, 0, &hit, &id);
        if (found && !clear) {                                  // hidden close behind the last one (a corner of it): halfway to the next, or to where she stands?
            const float e = more && hit < v->depth ? hit : v->depth;
            if (e > last + 4.0f * SEE_SKIN / len) {
                for (k = 0; k < 3; ++k) x[k] = v->eye[k] + d[k] * 0.5f * (last + e);
                clear = SeeSeen(m, v, x, &c->from, &c->rays);
            }
        }
        if (!more || hit >= v->depth - SHOW_BEFORE) break;      // as far as she is: it stays
        if (clear && hit > last + 2.0f * SEE_SKIN / len) break;  // the space before it is hers (a wall may have a second skin close behind the first)
        for (k = 0; k < 3; ++k) x[k] = v->eye[k] + d[k] * (hit - SEE_SKIN / len);
        if (SeeSeen(m, v, x, &c->from, &c->rays)) break;        // she sees this side of it: it belongs to the place she is in
        for (k = 0; k < 3; ++k) x[k] = v->eye[k] + d[k] * (hit + SEE_SKIN / len);
        clear = SeeSeen(m, v, x, &c->from, &c->rays);
        last = hit, found = 1, t = hit + 0.5f / len;
        if (ShowOver(g, ng, id, d[1])) continue;                // v4.7.0 FOOT: a place to step on, from above: it stays
        id = ShowWho(g, ng, id);
        if (id != c->stand && (ShowKind(g, ng, id) == GRP_WALL || ShowKind(g, ng, id) == GRP_THING)) {
            for (k = 0; k < n && by[k] != id; ++k) {}
            if (k == n && n < SHOW_AT) by[n++] = (unsigned short)id;
        }
    }
    if (!found || !clear || i == SEE_LAYERS) return;
    c->state[at] = 1, memcpy(c->by[at], by, sizeof by);
}
static void ShowRound(const SeeWorld *m, const SeeView *v, Show *c, const Group *g, int ng, int all_)  // the place round her
{
    int i, k, n, all = 0;
    const int most = c->rays + (all_ ? SHOW_FIRST : SHOW_RAYS);
    for (i = 0; i < SEE_N; ++i) {
        float x, y, r;
        if (!SeeAtGrid(v, i, &x, &y, &r)) c->state[i] = -1;
        else if (c->state[i] < 0) c->state[i] = 0;
        all += c->state[i] >= 0;
    }
    for (n = 0; n < SEE_N && c->rays < most; ++n) {
        float x, y, r;
        i = c->next, c->next = (c->next + 8) % SEE_N;  // (8 and 273 have no common part: every point comes, scattered)
        if (SeeAtGrid(v, i, &x, &y, &r)) ShowPoint(m, v, c, g, ng, i, x, y);
    }
    for (i = 0; i < SEE_N; ++i)
        for (k = 0; k < SHOW_AT && c->state[i] == 1; ++k)
            if (c->by[i][k] && c->by[i][k] != c->stand) {
                ShowOne *const o = ShowGet(c, c->by[i][k]);
                if (o) ++o->votes;
            }
    for (i = 0; i < c->n; ++i)
        if ((float)c->one[i].votes > (c->one[i].share > 0.0f ? SHOW_LITTLE : SHOW_MUCH) * (float)all && c->one[i].votes > 1) c->one[i].want = 1;
}
static void ShowDrop(Show *c, int id)  // this thing is no more
{
    int i;
    if (id <= 0 || id >= SHOW_IDS) return;
    for (i = 0; i < SEE_N * SHOW_AT; ++i) if (c->by[0][i] == id) c->by[0][i] = 0;
    for (i = 0; i < c->n; ++i) if (c->one[i].id == id) c->one[i--] = c->one[--c->n];
    c->level[id] = 0;
}
// Once a picture; wide 0: only her body; dt: real seconds since the one before. 1 = something is open. c->level[] holds
static int ShowStep(const SeeWorld *m, const SeeView *v, Show *c, const Group *g, int ng, int wide, float dt)
{
    int i, k, any = 0;
    const int first = !c->warm, stand = first ? SHOW_STAND * SHOW_TURNS : SHOW_STAND;  // (the first picture asks all four quarters)
    if (!(dt > 0.0f)) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;
    c->rays = 0, c->warm = 1, c->lost = 0, c->eye = v->eye[1];
    for (i = 0; i < c->n; ++i) c->one[i].votes = c->one[i].top = 0, c->one[i].body = c->one[i].want = 0;
    {
        const float p[3] = { v->feet[0], v->feet[1] - 60.0f, v->feet[2] }, down[3] = { 0.0f, 1.0f, 0.0f };
        float t;
        int id = 0;
        ++c->rays;
        if (!SeeCast(m, p, down, 0.0f, 140.0f, 0, &t, &id)) id = 0;
        id = ShowWho(g, ng, id);  // (all that she stands on)
        c->stand = ShowKind(g, ng, id) == GRP_WALL ? 0 : id;
    }
    for (i = 0; i < SHOW_TURNS; ++i) if (first || i == c->turn) ShowBody(m, v, c, g, ng, i);
    c->turn = (c->turn + 1) % SHOW_TURNS;
    if (wide) ShowRound(m, v, c, g, ng, first);
    for (i = 0; i < c->n; ++i) {  // what stands round a place: she is in it: only the side that hides something. She is not: it is an object, all of it goes
        const int id = c->one[i].id;
        const Group *const q = id < ng ? &g[id] : NULL;
        int s;
        if (!q || !q->next || (!c->one[i].want && c->one[i].body <= (id == c->stand ? stand : 0))) continue;
        if (v->feet[0] > q->in[0] && v->feet[2] > q->in[1] && v->feet[0] < q->in[2] && v->feet[2] < q->in[3]) continue;
        for (s = q->next, k = 0; s != id && s > 0 && s < ng && k < GRP_SIDES; s = g[s].next, ++k) { ShowOne *const o = s == c->stand ? NULL : ShowGet(c, s); if (o) o->want = 1; }
    }
    for (i = 0; i < c->n; ++i) {  // v4.7.0 FOOT
        ShowOne *const o = &c->one[i];
        if (o->want || o->body > (o->id == c->stand ? stand : 0)) o->veil = 0;
        else if (o->top && c->lost > (o->share > 0.0f ? SHOW_FOUND : SHOW_LOST) * (first ? SHOW_TURNS : 1)) o->want = o->veil = 1;
        if (!(o->share > 0.0f)) o->deep = o->veil ? 0.0f : 1.0f;
        else if (o->veil) o->deep = o->deep > dt / SHOW_SHUT_S ? o->deep - dt / SHOW_SHUT_S : 0.0f;
        else o->deep = o->deep + dt / SHOW_OPEN_S < 1.0f ? o->deep + dt / SHOW_OPEN_S : 1.0f;
    }
    for (i = 0; i < c->n; ++i) {
        ShowOne *const o = &c->one[i];
        if (o->body > (o->id == c->stand ? stand : 0) || o->want) o->off = 0.0f, o->quiet = 0;
        else o->off += dt, ++o->quiet;
        if (!o->quiet || (o->share > 0.0f && (o->off < SHOW_HOLD_S || o->quiet < SHOW_HOLD_N))) o->share += dt / SHOW_OPEN_S;
        else o->share -= dt / SHOW_SHUT_S;
        if (o->share > 1.0f) o->share = 1.0f;
        if (!(o->share > 0.0f)) {
            c->level[o->id] = 0;
            if (o->quiet) c->one[i--] = c->one[--c->n];
            else o->share = 0.0f;
            continue;
        }
        c->level[o->id] = (unsigned char)(1.0f + 254.0f * o->share * (SHOW_VEIL + (1.0f - SHOW_VEIL) * o->deep)), any = 1;
    }
    return any;
}
static int ShowLevel(const Show *c, const Group *g, int id)  // 0 there .. 255 gone; what hangs on a wall goes with it
{
    int own = c->level[id], up;
    if (id >= SHOW_THING0) return own;
    if (!g[id].foot) return g[id].parent && c->level[g[id].parent] > own ? c->level[g[id].parent] : own;
    up = g[id].base ? ShowLevel(c, g, g[id].base) : g[id].parent ? c->level[g[id].parent] : 0;  // v4.7.0 FOOT: what it goes with
    if (up) up = (int)((float)up * ShowFloor(c, &g[id]) + 0.5f);
    return own > up ? own : up;
}
// v3.91.3 WALL: what goes leaves a faint layer: a wall with all that hangs on it, a floor, a ceiling, a thing as large as a wall. What is small goes completely
static int ShowBigBox(const float *lo, const float *hi)
{
    const float x = hi[0] - lo[0], y = hi[1] - lo[1], z = hi[2] - lo[2], a = x > y ? x : y, b = x > y ? y : x;
    return (z >= a ? a : z > b ? z : b) >= SHOW_BIG;
}
static int ShowIsBig(const Group *g) { return g->kind == GRP_WALL || g->kind == GRP_FLOOR || ShowBigBox(g->lo, g->hi); }
static int ShowBig(const Show *c, const Group *g, int id)  // how far the large one is gone that this group is, or hangs on: 0 .. 255
{
    int up = g[id].parent;
    if (ShowIsBig(&g[id])) return ShowLevel(c, g, id);
    up = up && ShowIsBig(&g[up]) ? c->level[up] : 0;
    return up && g[id].foot ? (int)((float)up * ShowFloor(c, &g[id]) + 0.5f) : up;
}
// v3.109.0 WALLS: the faint layer of what the eye stands in or close to: its near end is cut off in front of the eye, so its triangles lay as large panes over the
// picture, now half of it, now all, a quarter of the light each (2:7, a camera that sinks: 31 of 100 pictures jumped by more than 3 %). It thins out with the way to
// the eye: a wall by its own depth, anything else by its box. 0 (nothing of it stays) .. 1 (all of its share)
#ifndef SHOW_NEAR0  // (test\walls_host_test.c sets its own)
#define SHOW_NEAR0 30.0f
#define SHOW_NEAR1 180.0f
#endif
static float ShowNear(float d) { const float t = (d - SHOW_NEAR0) / (SHOW_NEAR1 - SHOW_NEAR0); return !(t > 0.0f) ? 0.0f : t < 1.0f ? t * t * (3.0f - 2.0f * t) : 1.0f; }
static float ShowNearBox(const float *lo, const float *hi, const float *eye)
{
    float s = 0.0f;
    int k;
    for (k = 0; k < 3; ++k) { const float d = eye[k] < lo[k] ? lo[k] - eye[k] : eye[k] > hi[k] ? eye[k] - hi[k] : 0.0f; s += d * d; }
    return ShowNear(sqrtf(s));
}
static float ShowNearOf(const Group *g, int id, const float *eye)  // of the large one that this group is, or hangs on
{
    const Group *const q = !ShowIsBig(&g[id]) && g[id].parent ? &g[g[id].parent] : &g[id];
    const float box = ShowNearBox(q->lo, q->hi, eye);
    if (q->kind == GRP_WALL && box < 1.0f) {
        const float at = SeeDot(q->n, eye), d = at < q->d0 ? q->d0 - at : at > q->d1 ? at - q->d1 : 0.0f, w = ShowNear(d);
        return w > box ? w : box;
    }
    return box;
}
// v3.109.0 WALLS: does the eye see the side of it that a lamp here lights? 0 .. 1 (what looks away from the lantern is black in Pitch Black, dark.inc DrkPane).
// Not from one to the other at once: she walks past the end of a wall, and the lamp comes over the line on which it stands
#define SHOW_LIT 40.0f    // so far on either side of a plane
#define SHOW_LITK 0.25f   // ... and for a box: the cosine between eye and lamp, seen from its middle
static float ShowSoft(float t) { return !(t > -1.0f) ? 0.0f : t < 1.0f ? (t = 0.5f + 0.5f * t, t * t * (3.0f - 2.0f * t)) : 1.0f; }
static float ShowLitBox(const float *lo, const float *hi, const float *eye, const float *lamp)
{
    float s = 0.0f, a = 0.0f, b = 0.0f;
    int k;
    for (k = 0; k < 3; ++k) { const float m = 0.5f * (lo[k] + hi[k]), x = eye[k] - m, y = lamp[k] - m; s += x * y, a += x * x, b += y * y; }
    return a > 0.0f && b > 0.0f ? ShowSoft(s / (sqrtf(a * b) * SHOW_LITK)) : 1.0f;
}
static float ShowLitOf(const Group *g, int id, const float *eye, const float *lamp)
{
    const Group *const q = !ShowIsBig(&g[id]) && g[id].parent ? &g[g[id].parent] : &g[id];
    const float m = 0.5f * (q->lo[1] + q->hi[1]);
    if (q->kind == GRP_WALL) return ShowSoft((SeeDot(q->n, eye) > q->d ? 1.0f : -1.0f) * (SeeDot(q->n, lamp) - q->d) / SHOW_LIT);
    if (q->kind == GRP_FLOOR) return ShowSoft((eye[1] > m ? 1.0f : -1.0f) * (lamp[1] - m) / SHOW_LIT);
    return ShowLitBox(q->lo, q->hi, eye, lamp);
}
// a thing with a matrix of its own (a door): hangs it on a wall that goes? how far that one is gone
static int ShowHung(const Show *c, const Group *g, const float *lo, const float *hi)
{
    Group b;
    int i, k, most = 0;
    memset(&b, 0, sizeof b);
    for (k = 0; k < 3; ++k) b.lo[k] = lo[k], b.hi[k] = hi[k];
    for (i = 0; i < c->n; ++i) {
        const int id = c->one[i].id;
        if (id < SHOW_THING0 && g[id].kind == GRP_WALL && c->level[id] > most && GrpOnWall(&g[id], &b)) most = c->level[id];
    }
    return most;
}
#endif
