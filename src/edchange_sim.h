// v3.111.0 EDITOR E4: what the in-game editor has changed, with undo (test\edchange_test.c; staging\editor\COMMON_ED2.md)
// Pure rules: no Windows calls, no heap, no globals of the mod. `rd` reads the game's OWN words. The whole state is one
// EdcList (about 2.2 MB: give it static storage). It holds a copy of the game's numbers and the pack reader's map of them
// (places_sim.h), and every change is judged by the reader's own rules before it is kept: what is in the list, a pack can hold.
#ifndef EDCHANGE_SIM_H
#define EDCHANGE_SIM_H
#include <math.h>
#include "edlist_sim.h"
#include "edsave_sim.h"

#define EDC_WORDS 4096          // changed words
#define EDC_STEPS 256           // undo steps
#define EDC_POOL  8192          // words of all steps together (at least EDC_WORDS)
#define EDC_PI    3.14159265358979f
#define EDC_FAR_SMALL 300.0f    // ED_F_WALL, ED_F_CAREFUL
#define EDC_FAR_MOST  3000.0f
#define EDC_IMG_LO PLC_STAT_LO

// 0 = done; 1 .. ED_W_N - 1 are the list's own reasons (kEdWhy); then:
enum { EDC_OK = 0, EDC_FAR = ED_W_N, EDC_NUMBER, EDC_ITEM, EDC_PERCENT, EDC_STATE, EDC_FULL, EDC_READER, EDC_BROKEN,
       EDC_NEW,                                    // v3.113.0: from here ednew_sim.h's reasons, EDN_302 on
       EDC_N = EDC_NEW + EDN_W_N - 1 };
#define EDC_OF_EDN(why) ((why) ? EDC_NEW + (why) - 1 : EDC_OK)
extern const char *const kEdcWhy[];
const char *const kEdcWhy[EDC_N] = {
    "",
    "The doors of Room 302 stay as they are",
    "This belongs to the story, so it stays",
    "Notes and spots to look at come later",
    "This thing has no place of its own",
    "This thing has no direction of its own",
    "A door cannot be moved or turned",
    "Only a monster can be taken away",
    "Only a pickup holds an item",
    "Only a door can be locked or opened",
    "Ghosts and Walter stay as the game has them",
    "Only ordinary monsters can be changed so far",
    "The story may wait for this one to die",
    "This one has no switch for being there",
    "This spot has a story of its own, so it stays",
    "Weapons and story items stay where they are",
    "Some need the Sword of Obedience, so it stays",
    "Only healing items, ammo and charms can change",
    "There is no room behind this door",
    "This door has no lock to change yet",
    "The game never lets this door open",
    "This door is locked for good already",
    "The story swaps this door, it can only be locked",
    "The story swaps this door, so it stays",
    "The story uses this thing, so it stays",
    "Story fights keep their health for now",
    "Changing speed does nothing for this monster",
    "Its damage is set by each attack, not here",
    "This one has no numbers to change",
    "Walter keeps his own health for now",
    "This belongs to the pack in use",
    // the editor's own
    "That is too far from where the game has it",           // EDC_FAR
    "That is outside the game's world",                     // EDC_NUMBER
    "That item cannot lie there",                           // EDC_ITEM
    "That is more or less than can be chosen",              // EDC_PERCENT
    "That is not a choice for a door",                      // EDC_STATE
    "There are too many changes. Save them as a pack",      // EDC_FULL
    "The game cannot take this change",                     // EDC_READER
    "This game file cannot be edited",                      // EDC_BROKEN
    EDN_S_302, EDN_S_WORLD, EDN_S_ROOM, EDN_S_CLOSED, EDN_S_FULL8E, EDN_S_FULL8I, EDN_S_FULL, EDN_S_SPENT, EDN_S_KIND, EDN_S_VISIT,
    EDN_S_GONE, EDN_S_KINDROOM, EDN_S_TWIN, EDN_S_NAMED,    // EDC_NEW on: as kEdnWhy
};

typedef struct {
    unsigned va, now, stock, thing;     // thing: whose change it is (a lock's mates and a twin share it)
    unsigned char kind, stage, room[2]; // kind EDS_*
    char name[28];
} EdcWord;
typedef struct { EdcWord w; unsigned before, after; } EdcEnt;
typedef struct { int first, n; } EdcStep;
typedef struct {
    int n, nSteps, at, nEnt, nProp, mapped;
    int level;                          // the panel's "For": 0 all, 1..3
    unsigned long long open;            // the step a drag may join, 0 = none
    EdcWord w[EDC_WORDS];               // ascending by va
    EdcStep s[EDC_STEPS];
    EdcEnt e[EDC_POOL];
    EdcEnt prop[EDC_WORDS];
    PlcWord pw[EDC_WORDS];
    EdThing other[ED_ROOM_MAX];         // the other visit's list
    EdThing all[ED_ROOM_MAX];           // EdcTakeIn: the room being looked through
    PlcMap map;
    unsigned char img[PLC_HI - EDC_IMG_LO];
} EdcList;
#define EDC_MEM(l) ((l)->img + (PLC_LO - EDC_IMG_LO))

static void EdcReset(EdcList *l)
{
    l->n = l->nSteps = l->at = l->nEnt = l->nProp = l->mapped = l->level = 0;
    l->open = 0;
}
static int EdcMap(EdcList *l, EdRead rd, void *ctx)  // the game's numbers and the reader's map, once
{
    unsigned start[PLC_STARTS], va, v;
    int k;
    if (l->mapped) return l->mapped > 0;
    l->mapped = -1;
    memset(l->img, 0, sizeof l->img);
    for (va = EDC_IMG_LO; va < PLC_HI; va += 4u) {
        if (va == PLC_STAT_HI) va = PLC_LOCK_LO;           // only the three parts the map is made of
        if (va == PLC_LOCKS + 4u * 14u) va = PLC_LO;
        if (!rd(ctx, va, &v, 4)) v = 0;
        memcpy(l->img + (va - EDC_IMG_LO), &v, 4);
    }
    for (k = 0; k < PLC_STARTS; ++k)
        if (!EdU32(rd, ctx, (k >= 13 ? ED_SCRIPTS_2 : ED_SCRIPTS_1) + 4u * (unsigned)(k % 13), &start[k])) return 0;
    if (!PlcMapMake(&l->map, EDC_MEM(l), start, PLC_STARTS)) return 0;
    l->mapped = 1;
    return 1;
}
static unsigned EdcStock(const EdcList *l, unsigned va) { return EDN_IN(va) ? 0u : PlcRead(EDC_MEM(l), va); }  // (a new thing: not there)
static int EdcWhere(const EdcList *l, unsigned va)  // the first word at or behind va
{
    int a = 0, b = l->n;
    while (a < b) {
        const int c = (a + b) / 2;
        if (l->w[c].va < va) a = c + 1;
        else b = c;
    }
    return a;
}
static const EdcWord *EdcHas(const EdcList *l, unsigned va)
{
    const int i = EdcWhere(l, va);
    return i < l->n && l->w[i].va == va ? &l->w[i] : NULL;
}
static int EdcNow(const EdcList *l, unsigned va, unsigned *word)
{
    const EdcWord *w = EdcHas(l, va);
    if (w && word) *word = w->now;
    return w != NULL;
}

// ---------------------------------------------------------------- one step: proposed, judged, kept
static void EdcSet(EdcList *l, const EdcEnt *e, unsigned v)  // the word e->w.va holds v now (the game's own: it leaves the list)
{
    const int i = EdcWhere(l, e->w.va), there = i < l->n && l->w[i].va == e->w.va;
    if (v == e->w.stock) {
        if (there) memmove(&l->w[i], &l->w[i + 1], (size_t)(--l->n - i) * sizeof l->w[0]);
        return;
    }
    if (!there) memmove(&l->w[i + 1], &l->w[i], (size_t)(l->n++ - i) * sizeof l->w[0]), l->w[i] = e->w;
    l->w[i].now = v;
}
static void EdcPlay(EdcList *l, const EdcEnt *e, int n, int after)  // the ones that leave first: there is always room
{
    int pass, i;
    for (pass = 0; pass < 2; ++pass)
        for (i = 0; i < n; ++i) {
            const unsigned v = after ? e[i].after : e[i].before;
            if ((v == e[i].w.stock) == !pass) EdcSet(l, &e[i], v);
        }
}
static void EdcGet(const void *src, int i, unsigned *va, unsigned *v)
{
    const EdcWord *w = (const EdcWord *)src + i;
    *va = w->va, *v = w->now;
}
// the whole list's new things, in the file's order; out->id = id. 1 = good
static int EdnNthList(const EdcList *l, unsigned id, NthList *out)
{
    const int m = EdcWhere(l, EDN_LO);  // (the invented addresses are above the game's: they stand at the end)
    out->id = id;
    return EdnFrom(EdcGet, l->w + m, l->n - m, out);
}
// the whole list: the game's words by the reader's rules (places_sim.h), the new things by theirs (newthings_sim.h).
// 1 = a pack can hold it
static int EdcJudge(EdcList *l)
{
    const int m = EdcWhere(l, EDN_LO);
    NthList things;
    int i;
    for (i = 0; i < m; ++i) l->pw[i].va = l->w[i].va, l->pw[i].was = l->w[i].stock, l->pw[i].now = l->w[i].now, l->pw[i].line = 0, l->pw[i].mod = PLC_NOMOD, l->pw[i].out = 0;  // (v3.117.0 PACKS)
    for (i = 0; i < m; ++i)
        if (!PlcField(&l->map, l->pw[i].va) || PlcWordJudge(l->pw, m, i, EDC_MEM(l), &l->map)) return 0;
    return EdnNthList(l, 0, &things);
}
static void EdcBegin(EdcList *l) { l->nProp = 0; }
// one word of the step being made: va shall hold v
static void EdcPropose(EdcList *l, unsigned va, unsigned v, int kind, unsigned thing, int stage, const unsigned char *room, const char *name)
{
    const EdcWord *have;
    EdcEnt *e;
    int i;
    for (i = 0; i < l->nProp && l->prop[i].w.va != va; ++i) {}
    if (i >= EDC_WORDS) return;
    e = &l->prop[i];
    if (i == l->nProp) ++l->nProp;
    memset(e, 0, sizeof *e);
    have = EdcHas(l, va);
    if (have) e->w = *have;  // (it stays whose it was)
    else {
        e->w.va = va, e->w.stock = EdcStock(l, va), e->w.thing = thing, e->w.kind = (unsigned char)kind, e->w.stage = (unsigned char)stage;
        e->w.room[0] = room ? room[0] : 0, e->w.room[1] = room ? room[1] : 0;
        _snprintf(e->w.name, sizeof e->w.name - 1, "%s", name ? name : "");
    }
    e->before = have ? have->now : e->w.stock, e->after = v;
}
static void EdcDrop(EdcList *l, int need, int steps)  // the oldest steps fall out (their changes stay) until a new one fits
{
    while (l->nSteps && (l->nSteps >= steps || l->nEnt + need > EDC_POOL)) {
        const int gone = l->s[0].n;
        int i;
        memmove(l->e, l->e + gone, (size_t)(l->nEnt - gone) * sizeof l->e[0]);
        memmove(l->s, l->s + 1, (size_t)(l->nSteps - 1) * sizeof l->s[0]);
        --l->nSteps, l->nEnt -= gone, --l->at;
        for (i = 0; i < l->nSteps; ++i) l->s[i].first -= gone;
    }
}
static int EdcCommit(EdcList *l, unsigned long long key, int hold)
{
    int i, k, m = 0, more = 0, join;
    if (!hold) l->open = 0;
    for (i = 0; i < l->nProp; ++i) {
        const EdcEnt *e = &l->prop[i];
        if (e->before == e->after) continue;
        more += (e->before == e->w.stock) - (e->after == e->w.stock);
        l->prop[m++] = *e;
    }
    if (!m) return EDC_OK;
    if (l->n + more > EDC_WORDS) return EDC_FULL;
    EdcPlay(l, l->prop, m, 1);
    if (!EdcJudge(l)) {
        EdcPlay(l, l->prop, m, 0);
        return EDC_READER;
    }
    join = hold && key && l->open == key && l->at == l->nSteps && l->nSteps;
    if (!join) {  // a new step: the "again" steps are cut off
        l->nSteps = l->at;
        l->nEnt = l->at ? l->s[l->at - 1].first + l->s[l->at - 1].n : 0;
        EdcDrop(l, m, EDC_STEPS);
        l->s[l->nSteps].first = l->nEnt, l->s[l->nSteps].n = m;
        memcpy(l->e + l->nEnt, l->prop, (size_t)m * sizeof l->e[0]);
        l->nEnt += m, l->at = ++l->nSteps;
    } else {
        EdcDrop(l, m, EDC_STEPS + 1);  // (the step being dragged is the last: it stays)
        for (i = 0; i < m; ++i) {
            EdcStep *s = &l->s[l->nSteps - 1];
            for (k = s->first; k < s->first + s->n && l->e[k].w.va != l->prop[i].w.va; ++k) {}
            if (k < s->first + s->n) l->e[k].after = l->prop[i].after;
            else l->e[l->nEnt++] = l->prop[i], ++s->n;
        }
        {
            const EdcStep *s = &l->s[l->nSteps - 1];
            for (k = s->first; k < s->first + s->n && l->e[k].before == l->e[k].after; ++k) {}
            if (k == s->first + s->n) {  // dragged back to where it began: no step
                l->nEnt = s->first, l->at = --l->nSteps, l->open = 0;
                return EDC_OK;
            }
        }
    }
    l->open = key;
    return EDC_OK;
}
static int EdcUndo(EdcList *l)
{
    l->open = 0;
    if (l->at <= 0) return 0;
    --l->at;
    EdcPlay(l, l->e + l->s[l->at].first, l->s[l->at].n, 0);
    return 1;
}
static int EdcAgain(EdcList *l)  // (only behind an undo, which has closed the drag)
{
    if (l->at >= l->nSteps) return 0;
    EdcPlay(l, l->e + l->s[l->at].first, l->s[l->at].n, 1);
    ++l->at;
    return 1;
}

// ---------------------------------------------------------------- whose
static unsigned EdcThingId(int stage, int room, int half, const EdThing *t)
{
    if (t->kind == ED_K_DOOR) return 0x40000000u | (unsigned)stage << 16 | t->n;
    return (unsigned)stage << 24 | (unsigned)room << 16 | (unsigned)(half != 0) << 15 | (unsigned)(t->n & 0x7FFF);
}
// the same thing on the other visit: same kind, type, item and the same stock place. NULL = it is not there
static const EdThing *EdcTwin(EdcList *l, EdRead rd, void *ctx, int stage, int room, int half, const EdThing *t)
{
    const EdThing *found = NULL;
    int i, n;
    if (t->kind == ED_K_DOOR || !(t->flags & ED_F_PLACED)) return NULL;
    n = EdListRoom(rd, ctx, stage, room, !half, l->other, ED_ROOM_MAX, NULL);
    for (i = 0; i < n; ++i) {
        const EdThing *o = &l->other[i];
        if (o->kind != t->kind || o->type != t->type || o->item != t->item || !(o->flags & ED_F_PLACED) || memcmp(o->place, t->place, 12)) continue;
        if (!found || o->n == t->n) found = o;
    }
    return found;
}
// whose a change is: what the list holds of this thing (or its twin) already, else id
static unsigned EdcOwner(const EdcList *l, const EdThing *t, const EdThing *o, unsigned id)
{
    const EdThing *x[2];
    int i;
    x[0] = t, x[1] = o;
    for (i = 0; i < 2 && x[i]; ++i) {
        const unsigned va[4] = { x[i]->placeVa, x[i]->turnVa, x[i]->thereVa, x[i]->itemVa };
        int k;
        for (k = 0; k < 4; ++k) {
            const EdcWord *w = va[k] ? EdcHas(l, va[k]) : NULL;
            if (w) return w->thing;
        }
    }
    return id;
}
// the pickup's spot in the reader's map, or -1
static int EdcSpot(const EdcList *l, unsigned va)
{
    int i;
    for (i = 0; i < l->map.spots; ++i)
        if (l->map.spot[i].va == va) return i;
    return -1;
}
// 1 = a change of this thing reaches this visit only, though the two visits have lists of their own
static int EdcOnlyHere(EdcList *l, EdRead rd, void *ctx, int stage, int room, int half, const EdThing *t)
{
    unsigned a, b;
    int i;
    if (t->kind == ED_K_DOOR) return 0;
    if (!EdU32(rd, ctx, ED_SCRIPTS_1 + 4u * (unsigned)stage, &a) || !EdU32(rd, ctx, ED_SCRIPTS_2 + 4u * (unsigned)stage, &b) || a == b) return 0;
    if (!t->why[ED_CH_ITEM] && EdcMap(l, rd, ctx) && (i = EdcSpot(l, t->itemVa)) >= 0 && l->map.spot[i].twin < 0) return 1;
    if (t->why[ED_CH_MOVE] && t->why[ED_CH_TURN] && t->why[ED_CH_AWAY]) return 0;
    {
        const EdThing *o = EdcTwin(l, rd, ctx, stage, room, half, t);
        if (!o) return 1;
        for (i = ED_CH_MOVE; i <= ED_CH_AWAY; ++i)
            if (!t->why[i] && o->why[i]) return 1;
    }
    return 0;
}

// ---------------------------------------------------------------- the changes of a thing
static void EdcRooms(int room, unsigned char r[2]) { r[0] = (unsigned char)room, r[1] = 0; }
static float EdcWrap(float a)
{
    a = (float)fmod(a, 2 * EDC_PI);
    if (a > EDC_PI) a -= 2 * EDC_PI;
    if (a < -EDC_PI) a += 2 * EDC_PI;
    return a;
}
static int EdcFinite(float x)
{
    unsigned u;
    memcpy(&u, &x, 4);
    return (u >> 23 & 0xFFu) != 0xFFu;
}
static unsigned long long EdcKey(int op, unsigned thing) { return (unsigned long long)op << 32 | thing; }

// ---------------------------------------------------------------- v3.113.0: new enemies and pickups (words: ednew_sim.h)
// Every change is a step of the list as any other (undo, again). stage is the world; (sort, slot) names a thing of a room
static unsigned EdnThingId(int sort, int stage, int room, int slot)  // (no script thing, door or number has such an id)
{
    return 0x10000000u | (unsigned)stage << 16 | (unsigned)room << 8 | (unsigned)sort << 4 | (unsigned)slot;
}
static int EdnRead(const EdcList *l, int stage, int room, int sort, int slot, NthThing *t)  // 1 = there
{
    unsigned v;
    int num, got;
    if (!EdnParts(EdnVa(sort, stage, room, slot, EDN_WHAT), t, &num) || !EdcNow(l, EdnVa(sort, stage, room, slot, EDN_WHAT), &v)) return 0;
    for (num = 0; num < EDN_NUMS; ++num) {
        got = EdcNow(l, EdnVa(sort, stage, room, slot, num), &v);
        EdnSet(t, num, got ? v : 0u);
    }
    return 1;
}
// all new things of a room (stage 0: of all rooms), in the file's order; gives how many
static int EdnRoom(const EdcList *l, int stage, int room, NthThing *out, int cap)
{
    NthList all;
    int i, n = 0;
    if (!EdnNthList(l, 0, &all)) return 0;
    for (i = 0; i < all.n && n < cap; ++i)
        if (!stage || (all.t[i].world == stage && all.t[i].room == room)) out[n++] = all.t[i];
    return n;
}
// the words of one thing become those of want (NULL: of nothing), as one step
static int EdnPut(EdcList *l, const NthThing *want, int sort, int stage, int room, int slot, unsigned long long key, int hold)
{
    const unsigned id = EdnThingId(sort, stage, room, slot);
    unsigned char r[2];
    char name[28];
    int num;
    const char *kind = want ? EdnKindName(sort, EdnValue(want, EDN_WHAT)) : NULL;
    _snprintf(name, sizeof name - 1, "New %s", kind ? kind : "thing"), name[sizeof name - 1] = 0;
    EdcRooms(room, r);
    EdcBegin(l);
    for (num = 0; num < EDN_NUMS; ++num)
        EdcPropose(l, EdnVa(sort, stage, room, slot, num), want ? EdnValue(want, num) : 0u, EDS_NEW, id, stage, r, name);
    return EdcCommit(l, key, hold);
}
// a thing as it shall be: judged, then kept
static int EdnKeep(EdcList *l, const NthThing *t, unsigned long long key, int hold)
{
    int v[10];
    NthValues(t, v);
    switch (NthJudge(t->sort, v)) {
    case NTH_OK: break;
    case NTH_KIND: case NTH_ITEMNO: return EDC_OF_EDN(EDN_KIND);
    case NTH_ROOM: case NTH_VISIT: return EDC_OF_EDN(EDN_BADVISIT);
    case NTH_CLOSED: return EDC_OF_EDN(EDN_CLOSED);
    case NTH_KINDROOM: return EDC_OF_EDN(EDN_KINDROOM);
    default: return EDC_NUMBER;
    }
    if (NthIsGhost(t)) {  // v3.120.0 GHOST
        NthList all;
        if (!EdnNthList(l, 0, &all)) return EDC_READER;
        if (NthGhostTwin(all.t, all.n, t->world, t->room, t->slot) >= 0) return EDC_OF_EDN(EDN_TWIN);
        if (NthNamedTwin(all.t, all.n, t) >= 0) return EDC_OF_EDN(EDN_NAMED);  // v3.121.0 NAMED
    }
    return EdnPut(l, t, t->sort, t->world, t->room, t->slot, key, hold);
}
static int EdnSetWhat(NthThing *t, int what)  // 0 = no such kind
{
    return what >= 0 && EdnKindName(t->sort, (unsigned)what) && EdnSet(t, EDN_WHAT, (unsigned)what);
}
static int EdnSetPlace(NthThing *t, const float place[3])  // to whole units; 0 = outside
{
    int i, v[3];
    for (i = 0; i < 3; ++i) {
        if (!EdcFinite(place[i]) || place[i] > (float)NTH_PLACE_MAX || place[i] < -(float)NTH_PLACE_MAX) return 0;
        v[i] = EdRound(place[i]);
    }
    t->x = v[0], t->y = v[1], t->z = v[2];
    return 1;
}
static int EdnDegrees(float radians) { return (EdRound(EdcWrap(radians) * 180.0f / EDC_PI) % 360 + 360) % 360; }
// A new thing in this room, in the lowest slot that is free here and whose bit is clear (bit: EdnCanAdd, may be NULL).
// what: EDN_WHAT_OF(type, look) or the item. *slot (may be NULL): its slot. Its first drag (EdnPlace hold 1) is one step with it
static int EdnAdd(EdcList *l, int stage, int room, int sort, int what, const float place[3], float turn, EdnBit bit, void *ctx, int *slot)
{
    NthList all;
    NthThing t;
    int why, s = 0;
    if (slot) *slot = 0;
    if (sort != NTH_ENEMY && sort != NTH_ITEM) return EDC_OF_EDN(EDN_KIND);
    if (!EdnNthList(l, 0, &all)) return EDC_READER;
    why = EdnCanAdd(stage, room, sort, all.t, all.n, bit, ctx, &s);
    if (why) return EDC_OF_EDN(why);
    memset(&t, 0, sizeof t);
    t.sort = (unsigned char)sort, t.world = (unsigned char)stage, t.room = (unsigned char)room, t.slot = (unsigned char)s;
    if (!EdnSetWhat(&t, what)) return EDC_OF_EDN(EDN_KIND);
    if (!EdnSetPlace(&t, place) || !EdcFinite(turn)) return EDC_NUMBER;
    t.turn = EdnDegrees(turn);
    why = EdnKeep(l, &t, EdcKey(1, EdnThingId(sort, stage, room, s)), 0);
    if (!why && slot) *slot = s;
    return why;
}
// v3.115.0 X3: place and turn (radians) in one: a Wall Man's turn is his wall's. what >= 0: and another kind, a step of its own; -1: as it is, one step with the others of its hold
static int EdnStand(EdcList *l, int stage, int room, int sort, int slot, int what, const float place[3], float turn, int hold)
{
    NthThing t;
    if (!EdnRead(l, stage, room, sort, slot, &t)) return EDC_OF_EDN(EDN_GONE);
    if (what >= 0 && !EdnSetWhat(&t, what)) return EDC_OF_EDN(EDN_KIND);
    if (!EdnSetPlace(&t, place) || !EdcFinite(turn)) return EDC_NUMBER;
    t.turn = EdnDegrees(turn);
    return EdnKeep(l, &t, what >= 0 ? 0 : EdcKey(1, EdnThingId(sort, stage, room, slot)), what >= 0 ? 0 : hold);
}
static int EdnAway(EdcList *l, int stage, int room, int sort, int slot)
{
    NthThing t;
    if (!EdnRead(l, stage, room, sort, slot, &t)) return EDC_OF_EDN(EDN_GONE);
    return EdnPut(l, NULL, sort, stage, room, slot, 0, 0);
}
// the thing was added and is in the hand, and is not wanted after all: the step goes and cannot be done again. When the last
// step is not its adding, it is taken away as by EdnAway
static int EdnCancel(EdcList *l, int stage, int room, int sort, int slot)
{
    const unsigned va = EdnVa(sort, stage, room, slot, EDN_WHAT);
    int k;
    if (l->at == l->nSteps && l->nSteps) {
        const EdcStep *s = &l->s[l->at - 1];
        for (k = s->first; k < s->first + s->n; ++k)
            if (l->e[k].w.va == va && !l->e[k].before) {
                EdcUndo(l);
                l->nSteps = l->at, l->nEnt = l->at ? l->s[l->at - 1].first + l->s[l->at - 1].n : 0;
                return EDC_OK;
            }
    }
    return EdnAway(l, stage, room, sort, slot);
}
static int EdnKind(EdcList *l, int stage, int room, int sort, int slot, int what)
{
    NthThing t;
    if (!EdnRead(l, stage, room, sort, slot, &t)) return EDC_OF_EDN(EDN_GONE);
    if (!EdnSetWhat(&t, what)) return EDC_OF_EDN(EDN_KIND);
    return EdnKeep(l, &t, 0, 0);
}
static int EdnVisit(EdcList *l, int stage, int room, int sort, int slot, int visit)  // 0 both, 1 first, 2 second
{
    NthThing t;
    if (!EdnRead(l, stage, room, sort, slot, &t)) return EDC_OF_EDN(EDN_GONE);
    if (visit < 0 || visit > 2) return EDC_OF_EDN(EDN_BADVISIT);
    t.visit = (unsigned char)visit;
    return EdnKeep(l, &t, 0, 0);
}
static int EdnPlace(EdcList *l, int stage, int room, int sort, int slot, const float place[3], int hold)
{
    NthThing t;
    if (!EdnRead(l, stage, room, sort, slot, &t)) return EDC_OF_EDN(EDN_GONE);
    if (!EdnSetPlace(&t, place)) return EDC_NUMBER;
    return EdnKeep(l, &t, EdcKey(1, EdnThingId(sort, stage, room, slot)), hold);
}
static int EdnTurn(EdcList *l, int stage, int room, int sort, int slot, int degrees, int hold)
{
    NthThing t;
    if (!EdnRead(l, stage, room, sort, slot, &t)) return EDC_OF_EDN(EDN_GONE);
    t.turn = (degrees % 360 + 360) % 360;
    return EdnKeep(l, &t, EdcKey(2, EdnThingId(sort, stage, room, slot)), hold);
}
static int EdcMove(EdcList *l, EdRead rd, void *ctx, int stage, int room, int half, const EdThing *t, const float place[3], int hold)
{
    const EdThing *o;
    unsigned char r[2];
    unsigned id = EdcThingId(stage, room, half, t), v;
    float lim, d = 0;
    int i, back = 1;
    if (t->why[ED_CH_MOVE]) return t->why[ED_CH_MOVE];
    if (t->flags & ED_F_NEW) return EdnPlace(l, stage, room, EdnSortOf(t), EdnSlotOf(t), place, hold);
    if (!EdcMap(l, rd, ctx)) return EDC_BROKEN;
    for (i = 0; i < 3; ++i)
        if (!EdcFinite(place[i]) || place[i] > PLC_PLACE_MAX || place[i] < -PLC_PLACE_MAX) return EDC_NUMBER;
    o = EdcTwin(l, rd, ctx, stage, room, half, t);
    if (o && (o->why[ED_CH_MOVE] || !o->placeVa)) o = NULL;
    lim = (t->flags | (o ? o->flags : 0)) & (ED_F_WALL | ED_F_CAREFUL) ? EDC_FAR_SMALL : EDC_FAR_MOST;
    for (i = 0; i < 3; ++i) {
        const float x = place[i] - t->place[i];
        d += x * x;
        if (x > 0.01f || x < -0.01f) back = 0;
    }
    if (d > (lim + 0.01f) * (lim + 0.01f)) return EDC_FAR;
    id = EdcOwner(l, t, o, id);
    EdcRooms(room, r);
    EdcBegin(l);
    for (i = 0; i < 3; ++i) {
        const unsigned va = t->placeVa + 4u * (unsigned)i;
        memcpy(&v, &place[i], 4);
        EdcPropose(l, va, back ? EdcStock(l, va) : v, EDS_PLACE, id, stage, r, t->name);
        if (o) {
            const unsigned va2 = o->placeVa + 4u * (unsigned)i;
            EdcPropose(l, va2, back ? EdcStock(l, va2) : v, EDS_PLACE, id, stage, r, t->name);
        }
    }
    return EdcCommit(l, EdcKey(1, id), hold);
}
static int EdcTurn(EdcList *l, EdRead rd, void *ctx, int stage, int room, int half, const EdThing *t, float turn, int hold)
{
    const EdThing *o;
    unsigned char r[2];
    unsigned id = EdcThingId(stage, room, half, t), v;
    float w, d;
    int back;
    if (t->why[ED_CH_TURN]) return t->why[ED_CH_TURN];
    if (t->flags & ED_F_NEW) return EdcFinite(turn) ? EdnTurn(l, stage, room, EdnSortOf(t), EdnSlotOf(t), EdnDegrees(turn), hold) : EDC_NUMBER;
    if (!EdcMap(l, rd, ctx)) return EDC_BROKEN;
    if (!EdcFinite(turn)) return EDC_NUMBER;
    w = EdcWrap(turn);
    d = EdcWrap(w - t->turn);
    back = d < 1e-4f && d > -1e-4f;
    memcpy(&v, &w, 4);
    o = EdcTwin(l, rd, ctx, stage, room, half, t);
    if (o && (o->why[ED_CH_TURN] || !o->turnVa)) o = NULL;
    id = EdcOwner(l, t, o, id);
    EdcRooms(room, r);
    EdcBegin(l);
    EdcPropose(l, t->turnVa, back ? EdcStock(l, t->turnVa) : v, EDS_TURN, id, stage, r, t->name);
    if (o) EdcPropose(l, o->turnVa, back ? EdcStock(l, o->turnVa) : v, EDS_TURN, id, stage, r, t->name);
    return EdcCommit(l, EdcKey(2, id), hold);
}
static int EdcAway(EdcList *l, EdRead rd, void *ctx, int stage, int room, int half, const EdThing *t, int away)
{
    const EdThing *o;
    unsigned char r[2];
    unsigned id = EdcThingId(stage, room, half, t);
    if (t->why[ED_CH_AWAY]) return t->why[ED_CH_AWAY];
    if (t->flags & ED_F_NEW) return away ? EdnAway(l, stage, room, EdnSortOf(t), EdnSlotOf(t)) : EDC_OK;  // (no bringing back: undo)
    if (!EdcMap(l, rd, ctx)) return EDC_BROKEN;
    o = EdcTwin(l, rd, ctx, stage, room, half, t);
    if (o && (o->why[ED_CH_AWAY] || !o->thereVa)) o = NULL;
    id = EdcOwner(l, t, o, id);
    EdcRooms(room, r);
    EdcBegin(l);
    EdcPropose(l, t->thereVa, away ? 0 : EdcStock(l, t->thereVa), EDS_GONE, id, stage, r, t->name);
    if (o) EdcPropose(l, o->thereVa, away ? 0 : EdcStock(l, o->thereVa), EDS_GONE, id, stage, r, t->name);
    return EdcCommit(l, EdcKey(3, id), 0);
}
static int EdcItem(EdcList *l, EdRead rd, void *ctx, int stage, int room, int half, const EdThing *t, int item)
{
    unsigned char r[2];
    unsigned id = EdcThingId(stage, room, half, t), twin;
    int i, back;
    if (t->why[ED_CH_ITEM]) return t->why[ED_CH_ITEM];
    if (!PlcItemOk((unsigned)item)) return EDC_ITEM;
    if (t->flags & ED_F_NEW) return EdnKind(l, stage, room, NTH_ITEM, EdnSlotOf(t), item);
    if (!EdcMap(l, rd, ctx)) return EDC_BROKEN;
    if ((i = EdcSpot(l, t->itemVa)) < 0) return EDC_READER;
    back = (unsigned)item == EdcStock(l, t->itemVa);
    id = EdcOwner(l, t, NULL, id);
    EdcRooms(room, r);
    EdcBegin(l);
    EdcPropose(l, t->itemVa, (unsigned)item, EDS_ITEM, id, stage, r, t->name);
    if (l->map.spot[i].twin >= 0) {  // the reader's twin: both or none
        twin = l->map.spot[l->map.spot[i].twin].va;
        EdcPropose(l, twin, back ? EdcStock(l, twin) : (unsigned)item, EDS_ITEM, id, stage, r, t->name);
    }
    return EdcCommit(l, EdcKey(4, id), 0);
}
// state 0 as in the game, 1 locked for good, 2 always open
static int EdcLock(EdcList *l, EdRead rd, void *ctx, int stage, int room, int half, const EdThing *t, int state)
{
    static const unsigned kRow[2][7] = { { 4u, PLC_MSG_SHUT, 0, 0, 0, 0, 0 }, { 5u, 0, 0, 0, 0, 0, 0 } };
    const unsigned id = EdcThingId(stage, room, half, t);
    EdExitHead h;
    int d, i, k, rows;
    (void)half;
    if (t->kind != ED_K_DOOR) return ED_W_ONLYDOOR;
    if (state < 0 || state > 2) return EDC_STATE;
    if (state == 1 && t->why[ED_CH_LOCK]) return t->why[ED_CH_LOCK];
    if (state == 2 && t->why[ED_CH_OPEN]) return t->why[ED_CH_OPEN];
    if (!EdcMap(l, rd, ctx) || !EdHead(rd, ctx, stage, &h)) return EDC_BROKEN;
    EdcBegin(l);
    for (d = -1; d < (state == 2 ? 0 : (int)t->nMates); ++d) {  // the door, then the ones that share its line
        const int door = d < 0 ? (int)t->n : (int)t->mate[d];
        unsigned va[2] = { 0, 0 };
        unsigned char type[2], r[2] = { 0, 0 };
        if ((rows = EdLocks(rd, ctx, stage, door, va, type)) < 0 || !EdPair(rd, ctx, &h, door, r)) return EDC_BROKEN;
        for (i = 0; i < rows && i < 2; ++i)
            for (k = 0; k < 7; ++k) {
                const unsigned at = va[i] + 4u + 4u * (unsigned)k;
                EdcPropose(l, at, state ? kRow[state - 1][k] : EdcStock(l, at), EDS_LOCK, id, stage, r, t->name);
            }
    }
    return EdcCommit(l, EdcKey(5, id), 0);
}
// which 0 health 1 speed 2 damage; level 0 all, 1..3; percent of the game's own
static int EdcNumber(EdcList *l, EdRead rd, void *ctx, int type, int variant, int which, int level, int percent)
{
    static const unsigned char kAt[ED_NUMS][3] = { { 0, 0, 0 }, { 12, 16, 16 }, { 20, 24, 28 } };
    static const unsigned char kCols[ED_NUMS] = { 1, 2, 3 };
    EdNumbers num;
    unsigned id, v;
    int lv, k;
    if (which < 0 || which >= ED_NUMS || level < 0 || level > 3 || type < 0 || type >= ED_TYPES) return ED_W_NUMNONE;
    EdNumbersOf(type, variant, &num);
    if (num.why[which]) return num.why[which];
    if (percent < (which ? 0 : 10) || percent > (which ? 500 : 1000)) return EDC_PERCENT;
    if (!EdcMap(l, rd, ctx)) return EDC_BROKEN;
    id = 0x80000000u | (unsigned)type << 8 | (unsigned)EdStatVariant(type, variant);
    EdcBegin(l);
    for (lv = 1; lv <= 3; ++lv) {
        if (level && lv != level) continue;
        for (k = 0; k < kCols[which]; ++k) {
            const unsigned va = num.levelVa[lv - 1] + kAt[which][k], stock = EdcStock(l, va);
            float x;
            memcpy(&x, &stock, 4);
            x = x * (float)percent / 100.0f;
            if (!which && x < 1.0f) x = 1.0f;
            if (!EdcFinite(x)) return EDC_NUMBER;
            memcpy(&v, &x, 4);
            EdcPropose(l, va, percent == 100 ? stock : v, EDS_STAT, id, 0, NULL, EdEnemyName(type, EdStatVariant(type, variant)));
        }
    }
    return EdcCommit(l, 0, 0);
}

// ---------------------------------------------------------------- back to the original
static int EdcInRoom(const EdcWord *w, int stage, int room) { return w->stage == stage && (w->room[0] == room || w->room[1] == room); }
static int EdcBackWords(EdcList *l, const unsigned *id, int n)  // every word of these things, one step
{
    int i, k;
    EdcBegin(l);
    for (i = 0; i < l->n; ++i)
        for (k = 0; k < n; ++k)
            if (l->w[i].thing == id[k]) {
                EdcEnt *e = &l->prop[l->nProp++];  // (the list holds each address once)
                e->w = l->w[i], e->before = l->w[i].now, e->after = l->w[i].stock;
                break;
            }
    return EdcCommit(l, 0, 0);
}
static int EdcBack(EdcList *l, EdRead rd, void *ctx, int stage, int room, int half, const EdThing *t)
{
    unsigned va[24], id[24];
    int i, k, n = 0, m = 0;
    (void)rd, (void)ctx, (void)stage, (void)room, (void)half;
    if (t->flags & ED_F_NEW) return EDC_OK;  // (a new thing has no original)
    if (t->kind == ED_K_DOOR) {
        for (i = 0; i < 2; ++i)
            for (k = 1; k < 8 && t->rowVa[i]; ++k) va[n++] = t->rowVa[i] + 4u * (unsigned)k;
    } else {
        for (k = 0; k < 3 && t->placeVa; ++k) va[n++] = t->placeVa + 4u * (unsigned)k;
        if (t->turnVa) va[n++] = t->turnVa;
        if (t->thereVa) va[n++] = t->thereVa;
        if (t->itemVa) va[n++] = t->itemVa;
    }
    for (i = 0; i < n; ++i) {
        const EdcWord *w = EdcHas(l, va[i]);
        if (w) id[m++] = w->thing;
    }
    return EdcBackWords(l, id, m);
}
static int EdcRoomBack(EdcList *l, int stage, int room)
{
    unsigned id[512];  // (things: far more than a room has)
    int i, k, n = 0;
    for (i = 0; i < l->n; ++i) {
        if (!EdcInRoom(&l->w[i], stage, room)) continue;
        for (k = 0; k < n && id[k] != l->w[i].thing; ++k) {}
        if (k == n && n < 512) id[n++] = l->w[i].thing;
    }
    return EdcBackWords(l, id, n);
}
static int EdcCount(const EdcList *l, int stage, int room)
{
    unsigned seen[2 * EDC_WORDS];  // (ids are never 0: a script thing's stage is not 0)
    int i, n = 0;
    memset(seen, 0, sizeof seen);
    for (i = 0; i < l->n; ++i) {
        unsigned k;
        if (stage && !EdcInRoom(&l->w[i], stage, room)) continue;
        for (k = l->w[i].thing * 2654435761u >> 19; seen[k] && seen[k] != l->w[i].thing; k = (k + 1) % (2 * EDC_WORDS)) {}
        if (!seen[k]) seen[k] = l->w[i].thing, ++n;
    }
    return n;
}
// ---------------------------------------------------------------- a pack's numbers as the list: the editor goes on where a save ended
static unsigned long long EdcSumOne(unsigned va, unsigned now)
{
    unsigned long long x = (unsigned long long)va << 32 | now;
    x = (x ^ x >> 30) * 0xBF58476D1CE4E5B9ull, x = (x ^ x >> 27) * 0x94D049BB133111EBull;
    return x ^ x >> 31;
}
static unsigned long long EdcSum(const EdcList *l)  // the same for the same words, whatever their order (0 = none)
{
    unsigned long long s = 0;
    int i;
    for (i = 0; i < l->n; ++i) s += EdcSumOne(l->w[i].va, l->w[i].now);
    return s;
}
static unsigned long long EdcSumOf(const PlcWord *w, int n)
{
    unsigned long long s = 0;
    int i;
    for (i = 0; i < n; ++i)
        if (w[i].now != w[i].was) s += EdcSumOne(w[i].va, w[i].now);
    return s;
}
static void EdcWhose(EdcList *l, const unsigned *va, int n, unsigned id, int stage, const unsigned char *room, const char *name)  // the words nobody owns yet
{
    int i, k;
    for (i = 0; i < n; ++i) {
        const int at = va[i] ? EdcWhere(l, va[i]) : l->n;
        EdcWord *w = &l->w[at];
        if (at >= l->n || w->va != va[i] || w->thing) continue;
        w->thing = id, w->stage = (unsigned char)stage;
        for (k = 0; k < 2; ++k) w->room[k] = room ? room[k] : 0;
        _snprintf(w->name, sizeof w->name - 1, "%s", name);
    }
}
static int EdcVas(const EdThing *t, unsigned *va)  // every word of a thing (a door: of its own rows); at most 16
{
    int i, k, n = 0;
    for (k = 0; k < 3 && t->placeVa; ++k) va[n++] = t->placeVa + 4u * (unsigned)k;
    if (t->turnVa) va[n++] = t->turnVa;
    if (t->thereVa) va[n++] = t->thereVa;
    if (t->itemVa) va[n++] = t->itemVa;
    if (t->kind == ED_K_DOOR)
        for (i = 0, n = 0; i < 2 && i < t->rows; ++i)
            for (k = 1; k < 8 && t->rowVa[i]; ++k) va[n++] = t->rowVa[i] + 4u * (unsigned)k;
    return n;
}
static unsigned EdcOwnerOf(const EdcList *l, const unsigned *va, int n, int *some)
{
    unsigned id = 0;
    int i;
    for (i = 0; i < n; ++i) {
        const EdcWord *w = va[i] ? EdcHas(l, va[i]) : NULL;
        if (w) *some = 1, id = id ? id : w->thing;
    }
    return id;
}
// The list becomes these numbers, with nothing to undo. Whose each one is, is found by looking through every room once (some
// ten milliseconds). 0 = the game cannot take them: the list is empty then
static int EdcTakeIn(EdcList *l, EdRead rd, void *ctx, const PlcWord *w, int n)
{
    unsigned va[16 + 14 * (ED_MATE_MAX + 1)];
    int i, k, m, stage, room, half;
    EdcReset(l);
    if (n > EDC_WORDS || !EdcMap(l, rd, ctx)) return 0;
    for (i = 0; i < n; ++i) {
        EdcEnt e;
        const unsigned plk = PLK_OF(PlcField(&l->map, w[i].va));
        memset(&e, 0, sizeof e);
        e.w.va = w[i].va, e.w.stock = EdcStock(l, w[i].va);
        e.w.kind = (unsigned char)(plk == PLK_PLACE ? EDS_PLACE : plk == PLK_TURN ? EDS_TURN : plk == PLK_THERE ? EDS_GONE : plk == PLK_ITEM ? EDS_ITEM : plk == PLK_LOCK ? EDS_LOCK : EDS_STAT);
        EdcSet(l, &e, w[i].now);
    }
    if (!EdcJudge(l)) {
        EdcReset(l), l->mapped = 1;  // (the game's numbers are read already)
        return 0;
    }
    l->mapped = 1;
    for (stage = 1; stage < ED_STAGES && l->n; ++stage) {
        EdExitHead h;
        const int doors = EdHead(rd, ctx, stage, &h) && h.head;
        for (room = 1; room < 256; ++room)
            for (half = 0; half < 2; ++half) {
                const int things = EdListRoom(rd, ctx, stage, room, half, l->all, ED_ROOM_MAX, NULL);
                for (i = 0; i < things; ++i) {
                    const EdThing *t = &l->all[i], *o;
                    unsigned char r[2] = { (unsigned char)room, 0 }, type[2];
                    unsigned id;
                    int some = 0;
                    m = EdcVas(t, va), id = EdcOwnerOf(l, va, m, &some);
                    if (!some) continue;
                    if (t->kind == ED_K_DOOR && doors) {
                        EdPair(rd, ctx, &h, t->n, r);
                        for (k = 0; k < t->nMates && k < ED_MATE_MAX; ++k) {  // the doors that share its line: one change
                            unsigned row[2] = { 0, 0 }, mate[14];
                            const int rows = EdLocks(rd, ctx, stage, t->mate[k], row, type);
                            int a, b, mn = 0, any = 0;
                            for (a = 0; a < rows && a < 2; ++a)
                                for (b = 1; b < 8; ++b) mate[mn++] = row[a] + 4u * (unsigned)b;
                            b = (int)EdcOwnerOf(l, mate, mn, &any);
                            id = id ? id : (unsigned)b;
                        }
                    } else if ((o = EdcTwin(l, rd, ctx, stage, room, half, t)) != NULL) {
                        unsigned two[16];
                        int any = 0;
                        const unsigned his = EdcOwnerOf(l, two, EdcVas(o, two), &any);
                        id = id ? id : his;
                    }
                    EdcWhose(l, va, m, id ? id : EdcThingId(stage, room, half, t), stage, r, t->name);
                }
            }
    }
    for (i = 0; i < ED_TYPES; ++i)
        for (k = 0; k < kEdVariants[i]; ++k) {
            static const unsigned char kAt[6] = { 0, 12, 16, 20, 24, 28 };
            EdNumbers num;
            int lv, a;
            EdNumbersOf(i, k, &num);
            for (lv = 0, m = 0; lv < 3; ++lv)
                for (a = 0; a < 6 && num.levelVa[lv]; ++a) va[m++] = num.levelVa[lv] + kAt[a];
            EdcWhose(l, va, m, 0x80000000u | (unsigned)i << 8 | (unsigned)k, 0, NULL, EdEnemyName(i, k));
        }
    for (i = 0; i < l->n; ++i)  // (none in the game's own lists: a thing of its own then)
        if (!l->w[i].thing) l->w[i].thing = 0x20000000u | (l->w[i].va & 0xFFFFFFu), _snprintf(l->w[i].name, sizeof l->w[i].name - 1, "A thing");
    return 1;
}
// ---------------------------------------------------------------- a pack's new things as the list
static unsigned long long EdnSumOf(const NthList *things)  // as EdcSum counts their words
{
    unsigned long long s = 0;
    int i, num;
    for (i = 0; i < things->n; ++i) {
        const NthThing *t = &things->t[i];
        for (num = 0; num < EDN_NUMS; ++num) {
            const unsigned v = EdnValue(t, num);
            if (v) s += EdcSumOne(EdnVa(t->sort, t->world, t->room, t->slot, num), v);
        }
    }
    return s;
}
// The list's new things become these (after EdcReset or EdcTakeIn: there is nothing to undo afterwards). 0 = they cannot
// be held (not all good, or too many numbers): the list has no new things then
static int EdnTakeIn(EdcList *l, const NthList *things)
{
    int i, num;
    l->n = EdcWhere(l, EDN_LO);
    l->nSteps = l->at = l->nEnt = 0, l->open = 0;
    if (things->n < 0 || things->n > NTH_MAX || l->n + EDN_NUMS * things->n > EDC_WORDS) return 0;
    for (i = 0; i < things->n; ++i) {
        const NthThing *t = &things->t[i];
        const char *kind = EdnKindName(t->sort, EdnValue(t, EDN_WHAT));
        EdcEnt e;
        int v[10];
        NthValues(t, v);
        if (NthJudge(t->sort, v) || !kind) break;
        for (num = 0; num < EDN_NUMS; ++num) {
            memset(&e, 0, sizeof e);
            e.w.va = EdnVa(t->sort, t->world, t->room, t->slot, num);
            e.w.kind = EDS_NEW, e.w.stage = t->world, e.w.room[0] = t->room;
            e.w.thing = EdnThingId(t->sort, t->world, t->room, t->slot);
            _snprintf(e.w.name, sizeof e.w.name - 1, "New %s", kind);
            EdcSet(l, &e, EdnValue(t, num));
        }
    }
    if (i < things->n) {
        l->n = EdcWhere(l, EDN_LO);
        return 0;
    }
    return 1;
}
// the words for edsave_sim.h; -1 = they do not fit (never a part of them)
static int EdcOut(const EdcList *l, EdsChange *out, int cap)
{
    int i;
    if (l->n > cap) return -1;
    for (i = 0; i < l->n; ++i) {
        const EdcWord *w = &l->w[i];
        EdsChange *c = &out[i];
        memset(c, 0, sizeof *c);
        c->va = w->va, c->len = 4, c->kind = w->kind;
        memcpy(c->now, &w->now, 4), memcpy(c->old, &w->stock, 4);
        _snprintf(c->what, sizeof c->what - 1, "%s: %s", w->name, kEdsWords[w->kind]);
        if (EDN_IN(w->va)) {  // a new thing is named after what it is now (w->name: what it began as)
            NthThing key;
            unsigned what = 0;
            const char *kind;
            int num;
            if (EdnParts(w->va, &key, &num)) EdcNow(l, EdnVa(key.sort, key.world, key.room, key.slot, EDN_WHAT), &what);
            kind = EdnKindName(key.sort, what);
            memset(c->what, 0, sizeof c->what);
            _snprintf(c->what, sizeof c->what - 1, "New %s: %s", kind ? kind : "thing", kEdsWords[w->kind]);
        }
    }
    return l->n;
}
#endif
