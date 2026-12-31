// v3.113.0 NEW THINGS: what the editor's four pure files share about new enemies and pickups (test\edchange_test.c,
// edlist_test.c, edsave_test.c). No Windows calls, no globals of the mod. What changes the editor's list is in edchange_sim.h.
//
// A new thing stands in the editor's list of changes as EDN_NUMS words at invented addresses (the game has nothing there; "the
// game's own" value is 0 = not there, so a word that would be 0 is not in the list):
//   0xE0000000 | world << 20 | room << 12 | sort << 9 | slot << 5 | number << 2
// The numbers: what (enemy: type << 8 | look; pickup: the item), visit, x, y, z (whole), turn (degrees 0..359). "what" is
// never 0: a thing is there as long as it has this word.
#ifndef EDNEW_SIM_H
#define EDNEW_SIM_H
#include "newthings_sim.h"

#define EDN_LO 0xE0000000u
#define EDN_IN(va) ((unsigned)(va) >> 24 == 0xE0u)   // the one test of "is an invented address"
enum { EDN_WHAT, EDN_VISIT, EDN_X, EDN_Y, EDN_Z, EDN_TURN, EDN_NUMS };
#define EDN_WHAT_OF(type, look) ((type) << 8 | (look))
#define EDN_DEF_ENEMY EDN_WHAT_OF(10, 0)             // what "New enemy" puts down first: a Sniffer Dog
#define EDN_DEF_ITEM 9                               // "New pickup": a Nutrition Drink

static unsigned EdnVa(int sort, int world, int room, int slot, int num)
{
    return EDN_LO | (unsigned)world << 20 | (unsigned)room << 12 | (unsigned)sort << 9 | (unsigned)slot << 5 | (unsigned)num << 2;
}
// 1 = an address of a new thing's number: key gets sort, world, room, slot (the rest 0)
static int EdnParts(unsigned va, NthThing *key, int *num)
{
    const int world = (int)(va >> 20 & 15u), room = (int)(va >> 12 & 63u), sort = (int)(va >> 9 & 1u);
    const int slot = (int)(va >> 5 & 15u), n = (int)(va >> 2 & 7u);
    if (world < 2 || world > 8 || slot < 1 || slot > NTH_SLOTS || n >= EDN_NUMS || EdnVa(sort, world, room, slot, n) != va) return 0;
    memset(key, 0, sizeof *key);
    key->sort = (unsigned char)sort, key->world = (unsigned char)world, key->room = (unsigned char)room, key->slot = (unsigned char)slot;
    *num = n;
    return 1;
}
static unsigned EdnValue(const NthThing *t, int num)
{
    switch (num) {
    case EDN_WHAT: return t->sort == NTH_ITEM ? t->item : (unsigned)EDN_WHAT_OF(t->type, t->look);
    case EDN_VISIT: return t->visit;
    case EDN_X: return (unsigned)t->x;
    case EDN_Y: return (unsigned)t->y;
    case EDN_Z: return (unsigned)t->z;
    default: return (unsigned)t->turn;
    }
}
static int EdnSet(NthThing *t, int num, unsigned v)  // 0 = the number does not fit its field
{
    switch (num) {
    case EDN_WHAT:
        if (v > (t->sort == NTH_ITEM ? 0xFFu : 0xFFFFu)) return 0;
        if (t->sort == NTH_ITEM) t->item = (unsigned char)v;
        else t->type = (unsigned char)(v >> 8), t->look = (unsigned char)v;
        return 1;
    case EDN_VISIT:
        if (v > 0xFFu) return 0;
        t->visit = (unsigned char)v;
        return 1;
    case EDN_X: t->x = (int)v; return 1;
    case EDN_Y: t->y = (int)v; return 1;
    case EDN_Z: t->z = (int)v; return 1;
    default: t->turn = (int)v; return 1;
    }
}
// the new things among n words (get: the address and value of word i; other addresses are passed over), in the file's order.
// out->id stays. 1 = every one is whole and good (NthJudge), 0 = not: then out is not to be used
typedef void (*EdnGet)(const void *src, int i, unsigned *va, unsigned *v);
static int EdnFrom(EdnGet get, const void *src, int n, NthList *out)
{
    int i, k;
    out->n = 0;
    for (i = 0; i < n; ++i) {
        unsigned va, v;
        NthThing key;
        int num, c = 1;
        get(src, i, &va, &v);
        if (!EDN_IN(va)) continue;
        if (!EdnParts(va, &key, &num)) return 0;
        for (k = out->n; k > 0; --k)
            if ((c = NthCompare(&out->t[k - 1], &key)) <= 0) break;
        if (k > 0 && !c) --k;
        else {
            if (out->n >= NTH_MAX) return 0;
            memmove(&out->t[k + 1], &out->t[k], (size_t)(out->n++ - k) * sizeof out->t[0]);
            out->t[k] = key;
        }
        if (!EdnSet(&out->t[k], num, v)) return 0;
    }
    for (i = 0; i < out->n; ++i) {
        int v[10];
        NthValues(&out->t[i], v);
        if (NthJudge(out->t[i].sort, v)) return 0;
    }
    return 1;
}
static const char *EdnKindName(int sort, unsigned what)  // "Sniffer Dog", "Nutrition Drink"; NULL = no such kind
{
    int k;
    if (sort == NTH_ITEM) return what < 256u ? NthItemText((int)what) : NULL;
    k = what < 0x10000u ? NthKindFind((int)(what >> 8), (int)(what & 255u)) : -1;
    return k < 0 ? NULL : kNthKinds[k].name;
}

// ---------------------------------------------------------------- why not, one sentence each
#define EDN_S_302    "Nothing new can be put in Room 302"
#define EDN_S_WORLD  "Nothing new can be put in this place"
#define EDN_S_ROOM   "Nothing new can be put in this room"
#define EDN_S_CLOSED "No new enemies here: the story needs this room"
#define EDN_S_FULL8E "This room has 8 new enemies already"
#define EDN_S_FULL8I "This room has 8 new pickups already"
#define EDN_S_FULL   "A pack holds 256 new things at most"
#define EDN_S_SPENT  "This save game has used up the new ones here"
#define EDN_S_KIND   "That cannot be added"
#define EDN_S_VISIT  "This room is not there on that visit"
#define EDN_S_GONE   "It is not there any more"
#define EDN_S_KINDROOM "This kind of enemy cannot be in this room"  // v3.115.0 X3
#define EDN_S_TWIN   "This one cannot be a ghost: add a new enemy for it"  // v3.120.0 GHOST: NthGhostTwin; a new enemy gets a slot of its own
#define EDN_S_NAMED  "Only one of this ghost can be in a room"  // v3.121.0 NAMED: NthNamedTwin
enum { EDN_OK, EDN_302, EDN_WORLD, EDN_ROOM, EDN_CLOSED, EDN_FULL8E, EDN_FULL8I, EDN_FULL, EDN_SPENT, EDN_KIND, EDN_BADVISIT, EDN_GONE, EDN_KINDROOM, EDN_TWIN, EDN_NAMED, EDN_W_N };
static const char *const kEdnWhy[EDN_W_N] = { "", EDN_S_302, EDN_S_WORLD, EDN_S_ROOM, EDN_S_CLOSED, EDN_S_FULL8E, EDN_S_FULL8I,
                                              EDN_S_FULL, EDN_S_SPENT, EDN_S_KIND, EDN_S_VISIT, EDN_S_GONE, EDN_S_KINDROOM, EDN_S_TWIN, EDN_S_NAMED };

// ---------------------------------------------------------------- where one may be added
// the caller's answer to "is the game's bit of this slot set in the running save" (1 = killed or taken already)
typedef int (*EdnBit)(void *ctx, int sort, int world, int room, int slot);
// (every room of the stock game is there on both visits: a new thing begins with "both", and all three can be chosen)
static int EdnRoomWhy(int stage, int room, int sort)  // EDN_OK = this room takes new ones of this sort
{
    if (stage == 1 || stage == 10) return EDN_302;
    if (stage < 2 || stage > 8) return EDN_WORLD;
    if (room < 1 || room >= NTH_ROOMS || !NthRoomOk(stage, room, 0)) return EDN_ROOM;
    return sort == NTH_ENEMY && !NthEnemyRoomOk(stage, room, 0) ? EDN_CLOSED : EDN_OK;
}
// may one be added? have[0 .. n): all new things of the list. *slot (may be NULL): the lowest that is free in the list and
// whose bit is clear (bit NULL: none is set). v3.120.0 GHOST: for an enemy first one whose number no ghost of another world has (NthGhostTwin): then it can be a ghost
static int EdnCanAdd(int stage, int room, int sort, const NthThing *have, int n, EdnBit bit, void *ctx, int *slot)
{
    unsigned used = 0;
    int i, here = 0, s, twin = 0;
    const int why = EdnRoomWhy(stage, room, sort);
    if (slot) *slot = 0;
    if (why) return why;
    for (i = 0; i < n; ++i)
        if (have[i].sort == sort && have[i].world == stage && have[i].room == room) used |= 1u << have[i].slot, ++here;
    if (here >= NTH_SLOTS) return sort == NTH_ENEMY ? EDN_FULL8E : EDN_FULL8I;
    if (n >= NTH_MAX) return EDN_FULL;
    for (s = 1; s <= NTH_SLOTS; ++s)
        if (!(used >> s & 1u) && !(bit && bit(ctx, sort, stage, room, s))) {
            if (sort == NTH_ENEMY && NthGhostTwin(have, n, stage, room, s) >= 0) {
                if (!twin) twin = s;
                continue;
            }
            if (slot) *slot = s;
            return EDN_OK;
        }
    if (slot) *slot = twin;
    return twin ? EDN_OK : EDN_SPENT;
}

// ---------------------------------------------------------------- the pack's id
// have: the id the pack has already (0 = none yet). Else drawn from the caller's random numbers: never 0
static unsigned EdnId(unsigned have, unsigned (*rnd)(void *ctx), void *ctx)
{
    int i;
    for (i = 0; !have && i < 64; ++i) have = rnd(ctx);
    return have ? have : 1u;
}
static unsigned EdnIdOfFile(const unsigned char *b, unsigned len)  // the id of a new.things.txt that reads; 0 = none
{
    NthList l;
    NthResult r;
    return NthRead(b, len, &l, &r) ? l.id : 0;
}
#endif
