// v3.113.0 NEW THINGS: the pure rules of a pack's new enemies and pickups (test\newthings_test.c). No Windows calls, no
// malloc, no globals. The list, its file, the kinds, the rooms, the ids of new enemies and the save bits.
//
// The file, places\new.things.txt ('\n' line ends, nothing behind the end line):
//   sh4things 1                                       (a further word or kind of thing = a higher number: older readers then say so)
//   id <8 hex, not 0>
//   # anything                                        (between id and end, any number)
//   enemy <world> <room> <slot> <visit> <type> <look> <x> <y> <z> <turn>
//   item <world> <room> <slot> <visit> <item> <x> <y> <z> <turn>
//   end <number of the lines before it> <fnv1a64 of everything before it, 16 hex>
// Whole decimal numbers (no '+', no leading zero, no "-0"), one blank between words. Lines of things rise by
// (enemy before item, world, room, slot). Places are the game's units (188 = about 1 m), y grows downward. Turn: degrees, 0 looks along
// +z, 90 along +x (measured in the running game with three kinds, 2026-12-30). The file is foreign: every number is checked, one bad line refuses all of it.
#ifndef NEWTHINGS_SIM_H
#define NEWTHINGS_SIM_H
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "places_sim.h"          // PlcItemOk, PlcFnv
#include "newrooms_table.inc"    // tools\gen_newrooms.py

#define NTH_FILE_MAX 65536u      // bytes of a file
#define NTH_LINE_MAX 512         // lines of a file, the end line included
#define NTH_MAX 256              // things of a pack
#define NTH_SLOTS 8              // of each sort in a room
#define NTH_PLACE_MAX 100000

enum { NTH_ENEMY, NTH_ITEM };
typedef struct {
    unsigned char sort, world, room, slot, visit;  // visit: 0 both, 1 first, 2 second
    unsigned char type, look;                      // of an enemy; an item: 0
    unsigned char item;                            // of an item; an enemy: 0
    int x, y, z, turn;                             // turn: degrees
} NthThing;
typedef struct { unsigned id; int n; NthThing t[NTH_MAX]; } NthList;

// ---------------------------------------------------------------- kinds (a further one is one more line)
typedef struct { unsigned char type, look; const char *name; } NthKind;
static const NthKind kNthKinds[] = {
    { 2, 0, "Whitestool" },
    { 3, 0, "Hummer" },
    { 5, 0, "Wall Man" },        // v3.115.0 X3: this one, Wheelchair, Thief Gum Head, Tremer
    { 6, 0, "Wheelchair" },
    { 7, 0, "Gum Head" },
    { 7, 1, "Thief Gum Head" },
    { 8, 0, "Twin Victim" },
    { 8, 1, "Bottom" },
    { 9, 0, "Tremer" },
    { 10, 0, "Sniffer Dog" },
    { 10, 1, "Tough Sniffer Dog" },
    { 11, 0, "Victim 01" },      // v3.120.0 GHOST: the victims' ghosts: they never die, a Sword of Obedience holds them
    { 11, 1, "Victim 12" },
    { 11, 2, "Victim 10" },
    { 11, 3, "Victim 14" },
    { 12, 1, "Victim 13" },
    { 13, 1, "Victim 04" },
    { 12, 0, "Cynthia" },        // v3.121.0 NAMED: one person each: NthNamedKind. Where and when: rzmon.inc RmStoryGuard
    { 13, 0, "Jasper" },
    { 15, 0, "Richard" },
    { 14, 0, "Andrew" },         // v3.122.0 ANYGHOST
};
#define NTH_KINDS ((int)(sizeof kNthKinds / sizeof *kNthKinds))
typedef struct { unsigned char item; const char *name; } NthItemName_;
static const NthItemName_ kNthItems[] = {
    { 1, "Pistol Bullets" },
    { 2, "Revolver Bullets" },
    { 3, "Silver Bullets" },
    { 4, "Holy Candle" },
    { 5, "Sword of Obedience" },
    { 8, "Saint Medallion" },
    { 9, "Nutrition Drink" },
    { 10, "Ampoule" },
    { 11, "Portable Medical Kit" },
};
#define NTH_ITEMS ((int)(sizeof kNthItems / sizeof *kNthItems))
static int NthKindFind(int type, int look)  // the index in kNthKinds, -1 = no such choice
{
    int i;
    for (i = 0; i < NTH_KINDS; ++i)
        if (kNthKinds[i].type == type && kNthKinds[i].look == look) return i;
    return -1;
}
static int NthGhostKind(int type) { return type >= 11 && type <= 15; }  // v3.120.0 GHOST: the game's own list (0x5430E0): whom a Sword of Obedience can hold
// v3.121.0 NAMED: Cynthia, Jasper, Richard (v3.122.0 ANYGHOST: and Andrew): a room holds one of each at most, whatever the visits (two would share one hair, one set of flames)
static int NthNamedKind(int type, int look) { return ((type == 12 || type == 13) && !look) || type == 14 || type == 15; }
// v3.122.0 ANYGHOST: the story flag that the create of one of ours would set (it must stay as it was), or that it asks for (NthFlagAsked: Cynthia's); 0 = none.
// 0x4AFA90 in world 4: event key 0xC19, whose one effect is 0x2D3; 0x47FB50 with look 1: 0x23B; 0x4B58C0 with look 0 ends itself without 0x13E
static int NthFlagOf(int type, int look, int world) { return type == 11 && world == 4 ? 0x2D3 : type == 13 && look == 1 ? 0x23B : type == 12 && !look ? 0x13E : 0; }
static int NthFlagAsked(int flag) { return flag == 0x13E; }
// the flag the game asks for before it writes the record of one of ours (0x47DFD0): 0 = none
static int NthFlagRec(int type, int look) { return type != 13 ? 0 : look ? 0x23B : 0x236; }
// a flag borrowed for one call: Hold gives back whether it was set and sets it when on; Back clears it again only if it was clear (the other bits are not touched)
static int NthFlagHold(volatile unsigned char *flags, int flag, int on)
{
    volatile unsigned char *const b = flags + flag / 8;
    const unsigned char m = (unsigned char)(1 << (flag & 7));
    const int was = (*b & m) != 0;
    if (on && !was) *b = (unsigned char)(*b | m);
    return was;
}
static void NthFlagBack(volatile unsigned char *flags, int flag, int was)
{
    if (!was) flags[flag / 8] = (unsigned char)(flags[flag / 8] & ~(1 << (flag & 7)));
}
static int NthItemOk(int item) { return item >= 0 && PlcItemOk((unsigned)item); }
static const char *NthItemText(int item)  // NULL = no such item
{
    int i;
    for (i = 0; i < NTH_ITEMS; ++i)
        if (kNthItems[i].item == item) return kNthItems[i].name;
    return NULL;
}

// ---------------------------------------------------------------- rooms
static int NthRoomOk(int world, int room, int visit)  // the stock script has this room on this visit (0: on both)
{
    const NthRoomRow *w;
    unsigned long long m;
    if (world < 2 || world > 8 || room < 0 || room > 63 || visit < 0 || visit > 2) return 0;
    if (world >= 6 && visit) return 0;  // (one list)
    w = &kNthRooms[world - 2];
    m = visit == 1 ? w->first : visit == 2 ? w->second : w->first & w->second;
    return (int)(m >> room & 1u);
}
static int NthEnemyRoomOk(int world, int room, int visit)
{
    return NthRoomOk(world, room, visit) && !(kNthRooms[world - 2].closed >> room & 1u);
}

// v3.115.0 X3: some kinds not in every room. A Wheelchair rolls along a way that the game has for a few rooms only and crashes without one
// (0x4C99C0; the Subway's rooms 0 and 1 have one too, and take no new enemies); the game makes no Tremer in 2:3 while you stand in its one half;
// a Wall Man's stain in 8:10 is no stain but a piece of skin: the game asks for that picture and never draws it, its own there have none (seen live)
// v3.120.0 GHOST: nor a ghost of type 12 in 2:3 while you stand in that half (PickgirlCreate 0x4B58C0, before it looks which of the two she is)
static int NthKindRoomOk(int type, int world, int room)
{
    if (type == 6) return (world == 5 && room == 17) || (world == 7 && room == 32);
    return !((type == 9 || type == 12) && world == 2 && room == 3) && !(type == 5 && world == 8 && room == 10);
}

// ---------------------------------------------------------------- v3.115.0 X3: a Wall Man's place
// He hangs on a wall: his place is on it, NTH_WALL_HIGH over the floor before it, and he looks straight away from it (the game's own: at most
// 5.4 units and 1.7 degrees off, measured in 4:26, 4:40, 8:10, 8:17, 8:23). His stain on the wall is some 200 wide and 420 high.
#define NTH_WALL_HIGH 200.0f
#define NTH_WALL_OUT 60.0f       // the tries begin this far before the wall
static int NthWallKind(int type) { return type == 5; }
// the first solid thing on the way from a to b: its place, and its direction out of the solid (length 1). 1 = one, 0 = none, -1 = a is in it already
typedef int (*NthRay)(void *ctx, const float *a, const float *b, float *hit, float *n);
static int NthWallHit(NthRay ray, void *ctx, const float *h, const float *n, float side, float down, float off, float lean)  // the wall is at h + side, down
{
    const float x = h[0] + n[2] * side, y = h[1] + down, z = h[2] - n[0] * side;
    const float a[3] = { x + n[0] * NTH_WALL_OUT, y, z + n[2] * NTH_WALL_OUT }, b[3] = { x - n[0] * (off + 1.0f), y, z - n[2] * (off + 1.0f) };
    float hit[3], m[3], d;
    if (ray(ctx, a, b, hit, m) != 1 || fabsf(m[1]) > 0.2f || m[0] * n[0] + m[2] * n[2] < lean) return 0;
    d = (hit[0] - x) * n[0] + (hit[2] - z) * n[2];
    return d <= off && d >= -off;
}
static int NthWallFlat(NthRay ray, void *ctx, const float *h, const float *n)  // free and flat where he and his stain are (a wide round wall is good too: he hangs on one in 4:26, 7.2 off at the sides)
{
    return NthWallHit(ray, ctx, h, n, 0, 0, 6, 0.97f) && NthWallHit(ray, ctx, h, n, -80, 40, 10, 0.95f) && NthWallHit(ray, ctx, h, n, 80, 40, 10, 0.95f) &&
           NthWallHit(ray, ctx, h, n, -80, -280, 10, 0.95f) && NthWallHit(ray, ctx, h, n, 80, -280, 10, 0.95f);
}
static int NthWallAt(NthRay ray, void *ctx, const float *place, float turn)  // a wall is there and he looks away from it (as strict as whole units and degrees allow, and a little more)
{
    const float n[3] = { sinf(turn), 0.0f, cosf(turn) };
    return NthWallHit(ray, ctx, place, n, 0, 0, 12, 0.96f);
}
// the nearest flat wall for him around a point on the floor, at most reach away. 1 = place and turn (radians)
static int NthWallNear(NthRay ray, void *ctx, const float *foot, float reach, float *place, float *turn)
{
    static const float kSide[7] = { 0, 40, -40, 80, -80, 120, -120 };
    const float q[3] = { foot[0], foot[1] - NTH_WALL_HIGH, foot[2] };
    float c[24][3];  // how far, its direction x and z
    int n = 0, k, i;
    for (k = 0; k < 24; ++k) {
        const float a = (float)k * 0.2617994f, b[3] = { q[0] + sinf(a) * reach * 1.01f, q[1], q[2] + cosf(a) * reach * 1.01f };
        float hit[3], m[3], l, d;
        const int r = ray(ctx, q, b, hit, m);
        if (r < 0) return 0;
        if (!r || fabsf(m[1]) > 0.2f || (l = sqrtf(m[0] * m[0] + m[2] * m[2])) < 0.5f) continue;
        d = ((q[0] - hit[0]) * m[0] + (q[2] - hit[2]) * m[2]) / l;
        for (i = 0; i < n && (fabsf(c[i][0] - d) > 1.0f || c[i][1] * m[0] + c[i][2] * m[2] < 0.999f * l); ++i) {}  // (the same wall again)
        if (i == n && d >= 0.0f && d <= reach) c[n][0] = d, c[n][1] = m[0] / l, c[n][2] = m[2] / l, ++n;
    }
    for (; n > 0; --n) {
        for (k = 0, i = 1; i < n; ++i)
            if (c[i][0] < c[k][0]) k = i;
        for (i = 0; i < 7; ++i) {
            const float m[3] = { c[k][1], 0.0f, c[k][2] };
            const float h[3] = { q[0] - m[0] * c[k][0] + m[2] * kSide[i], q[1], q[2] - m[2] * c[k][0] - m[0] * kSide[i] };
            const float before[3] = { h[0] + m[0] * NTH_WALL_OUT, h[1], h[2] + m[2] * NTH_WALL_OUT };
            float hit[3], o[3];
            if (!NthWallFlat(ray, ctx, h, m) || ray(ctx, q, before, hit, o)) continue;  // (nothing between: not the other side of a thin wall)
            memcpy(place, h, sizeof h), *turn = atan2f(m[0], m[2]);
            return 1;
        }
        memmove(c[k], c[n - 1], sizeof c[0]);
    }
    return 0;
}

// ---------------------------------------------------------------- refusals
enum { NTH_OK, NTH_BIG, NTH_ZERO, NTH_LINES, NTH_CUT, NTH_CR, NTH_HEAD, NTH_ID, NTH_BLANK, NTH_WORD, NTH_FORM, NTH_NUMBER, NTH_WORLD,
       NTH_VISIT, NTH_SLOT, NTH_ROOM, NTH_KIND, NTH_ITEMNO, NTH_PLACE, NTH_TURN, NTH_CLOSED, NTH_TWICE, NTH_ORDER, NTH_MANY,
       NTH_ENDLINE, NTH_COUNT, NTH_SUM, NTH_BEHIND, NTH_SORT, NTH_SPACE, NTH_NEWER, NTH_KINDROOM, NTH_TWIN, NTH_NAMED, NTH_N };
static const char *const kNthWhy[NTH_N] = {
    "", "the file is over 64 KB", "there is a zero byte in it", "it has over 512 lines", "the file is cut short",
    "the line ends must be line feeds only", "it does not begin with \"sh4things 1\"", "the second line must be \"id\" and 8 hex digits, not 0",
    "there is an extra blank", "unknown word", "too few or too many numbers", "this is not a whole number",
    "the world must be 2 to 8", "the visit must be 0, 1 or 2 (worlds 6 to 8: only 0)", "the slot must be 1 to 8",
    "this world has no such room on that visit", "there is no such kind of enemy", "this item may not be added",
    "the place lies outside the game's world", "the turn must be 0 to 359", "no new enemies may be put in this room",
    "this slot of the room is used twice", "the lines are not in rising order", "there are over 256 things",
    "the end line cannot be read", "the end line names another number of lines",
    "the end line's sum does not fit: the file was changed or is damaged", "there is something behind the end line",
    "this is neither an enemy nor an item", "the text does not fit",
    "it was made by a newer version of SH4 Refined", "this kind of enemy cannot be in this room",
    "a ghost of another world has the same room number and slot",  // v3.120.0 GHOST
    "Cynthia, Jasper, Richard and Andrew can each be in a room only once" };  // v3.121.0 NAMED, v3.122.0 ANYGHOST
typedef struct { int why, line; } NthResult;  // why NTH_*; line: of the file (0 = the whole file), NthWrite: the thing's number
static int NthNo(NthResult *r, int why, int line) { r->why = why, r->line = line; return 0; }

// v: world, room, slot, visit, type or item, look, x, y, z, turn
static int NthJudge(int sort, const int *v)
{
    int i;
    if (sort != NTH_ENEMY && sort != NTH_ITEM) return NTH_SORT;
    if (v[0] < 2 || v[0] > 8) return NTH_WORLD;
    if (v[3] < 0 || v[3] > 2 || (v[0] >= 6 && v[3])) return NTH_VISIT;
    if (v[2] < 1 || v[2] > NTH_SLOTS) return NTH_SLOT;
    if (!NthRoomOk(v[0], v[1], v[3])) return NTH_ROOM;
    if (sort == NTH_ENEMY && NthKindFind(v[4], v[5]) < 0) return NTH_KIND;
    if (sort == NTH_ITEM && (!NthItemOk(v[4]) || v[5])) return NTH_ITEMNO;
    for (i = 6; i < 9; ++i)
        if (v[i] < -NTH_PLACE_MAX || v[i] > NTH_PLACE_MAX) return NTH_PLACE;
    if (v[9] < 0 || v[9] > 359) return NTH_TURN;
    if (sort == NTH_ENEMY && !NthEnemyRoomOk(v[0], v[1], v[3])) return NTH_CLOSED;
    if (sort == NTH_ENEMY && !NthKindRoomOk(v[4], v[0], v[1])) return NTH_KINDROOM;
    return NTH_OK;
}
static void NthValues(const NthThing *t, int *v)
{
    v[0] = t->world, v[1] = t->room, v[2] = t->slot, v[3] = t->visit;
    v[4] = t->sort == NTH_ITEM ? t->item : t->type;
    v[5] = t->sort == NTH_ITEM ? 0 : t->look;
    v[6] = t->x, v[7] = t->y, v[8] = t->z, v[9] = t->turn;
}
static int NthCompare(const NthThing *a, const NthThing *b)  // the order of the file; 0 = the same slot
{
    if (a->sort != b->sort) return a->sort < b->sort ? -1 : 1;
    if (a->world != b->world) return a->world < b->world ? -1 : 1;
    if (a->room != b->room) return a->room < b->room ? -1 : 1;
    if (a->slot != b->slot) return a->slot < b->slot ? -1 : 1;
    return 0;
}

// v3.120.0 GHOST: a new enemy's id holds room and slot, not the world, and the game takes the FIRST Sword with an id out of its table, whatever world it is of
// (PlayerPinRemove 0x543200): two ghosts with one id, and the wrong one would get up. So no two of a list have the same room number and slot in two worlds.
// The place in t[0 .. n) of a ghost of another world with this room number and slot, -1 = none
static int NthGhostTwin(const NthThing *t, int n, int world, int room, int slot)
{
    int i;
    for (i = 0; i < n; ++i)
        if (t[i].sort == NTH_ENEMY && NthGhostKind(t[i].type) && t[i].world != world && t[i].room == room && t[i].slot == slot) return i;
    return -1;
}
static int NthIsGhost(const NthThing *t) { return t->sort == NTH_ENEMY && NthGhostKind(t->type); }
// v3.121.0 NAMED: the place in t[0 .. n) of the same named ghost in another slot of q's room, -1 = none (or q is none of them)
static int NthNamedTwin(const NthThing *t, int n, const NthThing *q)
{
    int i;
    if (q->sort != NTH_ENEMY || !NthNamedKind(q->type, q->look)) return -1;
    for (i = 0; i < n; ++i)
        if (t[i].sort == NTH_ENEMY && t[i].type == q->type && t[i].look == q->look && t[i].world == q->world && t[i].room == q->room && t[i].slot != q->slot) return i;
    return -1;
}

// ---------------------------------------------------------------- the reader
static int NthHex(const unsigned char *p, int n, unsigned long long *v)  // exactly n hex digits
{
    int i;
    for (*v = 0, i = 0; i < n; ++i) {
        const int c = p[i], d = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
        if (d < 0) return 0;
        *v = *v << 4 | (unsigned)d;
    }
    return 1;
}
// one number from p[*i .. end), ending at a blank or at end
static int NthDec(const unsigned char *p, unsigned *i, unsigned end, int *v)
{
    unsigned at = *i;
    int neg = 0, n = 0, x = 0;
    if (at < end && p[at] == '-') neg = 1, ++at;
    for (; at < end && p[at] >= '0' && p[at] <= '9'; ++at, ++n) {
        if (n >= 7 || (n == 1 && !x)) return 0;  // (too long for any limit; a leading zero)
        x = x * 10 + (p[at] - '0');
    }
    if (!n || (neg && !x) || (at < end && p[at] != ' ')) return 0;
    *v = neg ? -x : x, *i = at;
    return 1;
}
// a line of a thing (no '#', not the end line), p[0 .. len)
static int NthLine(const unsigned char *p, unsigned len, NthThing *t)
{
    int sort, v[10], k, want, why;
    unsigned i, j;
    if (len && (p[0] == ' ' || p[len - 1] == ' ')) return NTH_BLANK;
    for (j = 1; j < len; ++j)
        if (p[j] == ' ' && p[j - 1] == ' ') return NTH_BLANK;
    if (len >= 6 && !memcmp(p, "enemy ", 6)) sort = NTH_ENEMY, i = 6, want = 10;
    else if (len >= 5 && !memcmp(p, "item ", 5)) sort = NTH_ITEM, i = 5, want = 9;
    else return NTH_WORD;
    for (k = 0; k < want; ++k) {
        if (k) {
            if (i >= len) return NTH_FORM;
            ++i;  // (the blank)
        }
        if (!NthDec(p, &i, len, &v[k])) return NTH_NUMBER;
    }
    if (i != len) return NTH_FORM;
    if (sort == NTH_ITEM) {  // make room for the look an item has not
        for (k = 9; k > 5; --k) v[k] = v[k - 1];
        v[5] = 0;
    }
    why = NthJudge(sort, v);
    if (why) return why;
    memset(t, 0, sizeof *t);
    t->sort = (unsigned char)sort, t->world = (unsigned char)v[0], t->room = (unsigned char)v[1], t->slot = (unsigned char)v[2];
    t->visit = (unsigned char)v[3];
    if (sort == NTH_ITEM) t->item = (unsigned char)v[4];
    else t->type = (unsigned char)v[4], t->look = (unsigned char)v[5];
    t->x = v[6], t->y = v[7], t->z = v[8], t->turn = v[9];
    return NTH_OK;
}
static int NthReadInto(const unsigned char *b, unsigned len, NthList *out, NthResult *r)
{
    unsigned at = 0, i;
    int line = 0;
    if (len > NTH_FILE_MAX) return NthNo(r, NTH_BIG, 0);
    for (i = 0; i < len; ++i) {
        if (!b[i]) return NthNo(r, NTH_ZERO, line + 1);
        line += b[i] == '\n';
    }
    if (!len) return NthNo(r, NTH_HEAD, 1);
    for (line = 1; at < len; ++line) {
        const unsigned char *p = b + at, *q = (const unsigned char *)memchr(p, '\n', len - at);
        unsigned n;
        unsigned long long v;
        if (line > NTH_LINE_MAX) return NthNo(r, NTH_LINES, line);
        if (!q) return NthNo(r, NTH_CUT, line);
        n = (unsigned)(q - p);
        if (memchr(p, '\r', n)) return NthNo(r, NTH_CR, line);
        if (line == 1) {
            if (n != 11 || memcmp(p, "sh4things 1", 11)) {
                unsigned j = 10;
                int ver;
                return NthNo(r, n > 10 && !memcmp(p, "sh4things ", 10) && NthDec(p, &j, n, &ver) && j == n && ver > 1 ? NTH_NEWER : NTH_HEAD, line);
            }
        } else if (line == 2) {
            if (n != 11 || memcmp(p, "id ", 3) || !NthHex(p + 3, 8, &v) || !v) return NthNo(r, NTH_ID, line);
            out->id = (unsigned)v;
        } else if (n && p[0] == '#') {
            // a comment
        } else if (n >= 4 && !memcmp(p, "end ", 4)) {
            unsigned j = 4;
            int count;
            if (!NthDec(p, &j, n, &count) || n != j + 17u || p[j] != ' ' || !NthHex(p + j + 1, 16, &v)) return NthNo(r, NTH_ENDLINE, line);
            if (count != line - 1) return NthNo(r, NTH_COUNT, line);
            if (v != PlcFnv(PLC_FNV0, b, at)) return NthNo(r, NTH_SUM, line);
            if (at + n + 1u != len) return NthNo(r, NTH_BEHIND, line + 1);
            return 1;
        } else {
            NthThing t;
            const int why = NthLine(p, n, &t);
            if (why) return NthNo(r, why, line);
            if (out->n) {
                const int c = NthCompare(&out->t[out->n - 1], &t);
                if (!c) return NthNo(r, NTH_TWICE, line);
                if (c > 0) return NthNo(r, NTH_ORDER, line);
            }
            if (NthIsGhost(&t) && NthGhostTwin(out->t, out->n, t.world, t.room, t.slot) >= 0) return NthNo(r, NTH_TWIN, line);  // v3.120.0 GHOST
            if (NthNamedTwin(out->t, out->n, &t) >= 0) return NthNo(r, NTH_NAMED, line);  // v3.121.0 NAMED
            if (out->n >= NTH_MAX) return NthNo(r, NTH_MANY, line);
            out->t[out->n++] = t;
        }
        at += n + 1u;
    }
    return NthNo(r, NTH_CUT, line);  // (no end line)
}
// 1 = good. 0 = refused (r: why and the line), and out is empty
static int NthRead(const unsigned char *b, unsigned len, NthList *out, NthResult *r)
{
    memset(out, 0, sizeof *out);
    r->why = NTH_OK, r->line = 0;
    if (NthReadInto(b, len, out, r)) return 1;
    memset(out, 0, sizeof *out);
    return 0;
}

// ---------------------------------------------------------------- the writer
static int NthAdd(unsigned char *out, unsigned cap, unsigned *len, const char *s)
{
    const unsigned n = (unsigned)strlen(s);
    if (cap - *len < n) return 0;
    memcpy(out + *len, s, n);
    *len += n;
    return 1;
}
// the list as the text NthRead takes, sorted, each enemy under a comment with its name while the 512 lines allow.
// Returns the length (no zero byte behind it), 0 = refused (r)
static unsigned NthWrite(const NthList *l, unsigned char *out, unsigned cap, NthResult *r)
{
    short order[NTH_MAX];
    int seen[NTH_KINDS], i, k, lines = 2, comments;
    unsigned len = 0;
    char s[128];
    r->why = NTH_OK, r->line = 0;
    if (!l->id) return (unsigned)NthNo(r, NTH_ID, 0);
    if (l->n < 0 || l->n > NTH_MAX) return (unsigned)NthNo(r, NTH_MANY, 0);
    for (i = 0; i < l->n; ++i) {
        int v[10], why, c = 1;
        NthValues(&l->t[i], v);
        why = NthJudge(l->t[i].sort, v);
        if (why) return (unsigned)NthNo(r, why, i + 1);
        if (NthIsGhost(&l->t[i]) && NthGhostTwin(l->t, i, v[0], v[1], v[2]) >= 0) return (unsigned)NthNo(r, NTH_TWIN, i + 1);  // v3.120.0 GHOST
        if (NthNamedTwin(l->t, i, &l->t[i]) >= 0) return (unsigned)NthNo(r, NTH_NAMED, i + 1);  // v3.121.0 NAMED
        for (k = i; k > 0; --k) {  // insert in order
            c = NthCompare(&l->t[order[k - 1]], &l->t[i]);
            if (c <= 0) break;
            order[k] = order[k - 1];
        }
        if (k > 0 && !c) return (unsigned)NthNo(r, NTH_TWICE, i + 1);
        order[k] = (short)i;
    }
    comments = NTH_LINE_MAX - 3 - l->n;  // (head, id, end line)
    memset(seen, 0, sizeof seen);
    snprintf(s, sizeof s, "sh4things 1\nid %08X\n", l->id);
    if (!NthAdd(out, cap, &len, s)) return (unsigned)NthNo(r, NTH_SPACE, 0);
    for (i = 0; i < l->n; ++i) {
        const NthThing *t = &l->t[order[i]];
        if (t->sort == NTH_ENEMY) {
            if (comments > 0) {
                k = NthKindFind(t->type, t->look);
                snprintf(s, sizeof s, "# %s %d\n", kNthKinds[k].name, ++seen[k]);
                if (!NthAdd(out, cap, &len, s)) return (unsigned)NthNo(r, NTH_SPACE, 0);
                --comments, ++lines;
            }
            snprintf(s, sizeof s, "enemy %d %d %d %d %d %d %d %d %d %d\n", t->world, t->room, t->slot, t->visit, t->type, t->look,
                     t->x, t->y, t->z, t->turn);
        } else {
            snprintf(s, sizeof s, "item %d %d %d %d %d %d %d %d %d\n", t->world, t->room, t->slot, t->visit, t->item,
                     t->x, t->y, t->z, t->turn);
        }
        if (!NthAdd(out, cap, &len, s)) return (unsigned)NthNo(r, NTH_SPACE, 0);
        ++lines;
    }
    snprintf(s, sizeof s, "end %d %016llX\n", lines, PlcFnv(PLC_FNV0, out, len));
    if (!NthAdd(out, cap, &len, s)) return (unsigned)NthNo(r, NTH_SPACE, 0);
    return len;
}

// ---------------------------------------------------------------- ids of new enemies
// 0x1E000000 | room << 10 | (240 + slot) << 2 | 0. The last digit 0 is no copy's (1 to 3); 240 and up is no stock object
#define NTH_ID_TAG 0x1E000000u
#define NTH_ID_BASE 240
#define NTH_ROOMS 50     // rooms of a world in the game's block
static unsigned NthEnemyId(int room, int slot)  // 0 = no such room or slot
{
    if (room < 1 || room >= NTH_ROOMS || slot < 1 || slot > NTH_SLOTS) return 0;
    return NTH_ID_TAG | (unsigned)room << 10 | (unsigned)(NTH_ID_BASE + slot) << 2;
}
static int NthIdParts(unsigned id, int *room, int *slot)  // 1 = one of ours, with its room and slot
{
    const int m = (int)(id >> 10 & 0x3Fu), s = (int)(id >> 2 & 0xFFu) - NTH_ID_BASE;
    if (!NthEnemyId(m, s) || NthEnemyId(m, s) != id) return 0;  // (tag, the empty bits and the last digit)
    *room = m, *slot = s;
    return 1;
}
static int NthIsOurId(unsigned id)
{
    int room, slot;
    return NthIdParts(id, &room, &slot);
}

// ---------------------------------------------------------------- v3.120.0 GHOST: a ghost that a Sword holds
// The game's table of Swords 0x10A4A60 (gPlayerPins, in every save): 18 x 0x40: +0 world, +4 room (0 = free), +0x10 place in the room (floats), +0x30 the
// ghost's id. As long as ours stands there, our ghost lies there. How it lay is in the record that the game writes of it when the room is left (0x50 bytes:
// +0 place in the world, +0x10 turn as a quaternion, +0x20 id, +0x24 type, +0x26 state, +0x28 health, +0x33 look, +0x34 its body's way, +0x35 the animation,
// +0x36 world, +0x37 room, +0x3C seconds until it gets up): Refined keeps that one, for the game's own table of records never holds one of ours.
#define NTH_PINS 18
#define NTH_PIN_SIZE 0x40u
#define NTH_REC 0x50
#define NTH_PINNED 0x0B  // a ghost's state under its Sword
static int NthPinAt(const unsigned char *pins, unsigned id, int world, int room)  // the Sword that holds it there, -1 = none
{
    int i, p[2];
    unsigned who;
    for (i = 0; i < NTH_PINS; ++i) {
        memcpy(p, pins + NTH_PIN_SIZE * (unsigned)i, 8), memcpy(&who, pins + NTH_PIN_SIZE * (unsigned)i + 0x30, 4);
        if (p[1] && who == id && p[0] == world && p[1] == room) return i;
    }
    return -1;
}
typedef struct { int used; float clock; unsigned char rec[NTH_REC]; } NthKept;  // clock: when it was kept
static unsigned NthRecId(const unsigned char *r) { unsigned v; memcpy(&v, r + 0x20, 4); return v; }
static int NthRecShort(const unsigned char *r, int at) { short v; memcpy(&v, r + at, 2); return v; }
static int NthRecGood(const unsigned char *r)  // the record of one of ours under its Sword, in the room its id names
{
    float f[8];
    int room, slot, i;
    memcpy(f, r, sizeof f);
    for (i = 0; i < 8; ++i)
        if (!(fabsf(f[i]) < 1.0e7f)) return 0;
    return NthIdParts(NthRecId(r), &room, &slot) && NthGhostKind(NthRecShort(r, 0x24)) && NthRecShort(r, 0x26) == NTH_PINNED &&
           r[0x36] >= 2 && r[0x36] <= 8 && r[0x37] == room;
}
static int NthKeptFind(const NthKept *k, unsigned id, int world)
{
    int i;
    for (i = 0; i < NTH_PINS; ++i)
        if (k[i].used && NthRecId(k[i].rec) == id && k[i].rec[0x36] == world) return i;
    return -1;
}
// a record of one of ours that the game has just written: what was kept of it goes; under a Sword (pins) it is kept anew. 1 = kept.
// There is always a place: no more than 18 Swords stand, and one whose Sword is gone gives its place up
static int NthKeptPut(NthKept *k, const unsigned char *pins, const unsigned char *r, float clock)
{
    int i = NthKeptFind(k, NthRecId(r), r[0x36]);
    if (i >= 0) k[i].used = 0;
    if (!NthRecGood(r) || NthPinAt(pins, NthRecId(r), r[0x36], r[0x37]) < 0) return 0;
    for (i = 0; i < NTH_PINS && k[i].used && NthPinAt(pins, NthRecId(k[i].rec), k[i].rec[0x36], k[i].rec[0x37]) >= 0; ++i) {}
    if (i == NTH_PINS) return 0;
    k[i].used = 1, k[i].clock = clock, memcpy(k[i].rec, r, NTH_REC);
    return 1;
}
// no record was kept (another world's after a load, another kind in this slot now): one as the game writes it, lying on its back at p (in the world, on the
// floor), turned as the thing is. Way and animation as in the user's own records of pinned ghosts (save\SH4Refined_pins.dat: types 11 and 13; 12 of Cynthia,
// whose Sword routine 0x4B4450 is Victim 13's too). v3.121.0 NAMED: Jasper has Victim 04's (0x481DB0); Richard's 0x4BA980 lies in 0x1C and keeps the way
// he had when he fell, 4 (read, no record of his was at hand). v3.122.0 ANYGHOST: Andrew's 0x47A760 lies in 0x17, way 8 from 0x47BD60 (read too)
static void NthLie(unsigned char *r, const NthThing *t, unsigned id, const float *p, float turn)
{
    const float f[8] = { p[0], p[1], p[2], 0.0f, 0.0f, sinf(turn * 0.5f), 0.0f, cosf(turn * 0.5f) };
    const short type = t->type, state = NTH_PINNED;
    memset(r, 0, NTH_REC);
    memcpy(r, f, sizeof f), memcpy(r + 0x20, &id, 4), memcpy(r + 0x24, &type, 2), memcpy(r + 0x26, &state, 2);
    r[0x33] = t->look, r[0x34] = type == 14 ? 8 : type == 15 ? 4 : type == 13 ? 5 : 2, r[0x35] = type == 15 ? 0x1C : type == 13 || type == 14 ? 0x17 : type == 12 ? 0x20 : 0x19;
    r[0x36] = t->world, r[0x37] = t->room;
}

// ---------------------------------------------------------------- the save bits
// The game's "taken" bits at 0x1078618: 13 worlds x 50 rooms x 8 bytes, bit b of a room = byte b / 8, mask 1 << b % 8.
// Pickup slot 1..8 = bit 31..38 (the game sets it), enemy slot 1..8 = bit 42..49 (dead). The last 8 bytes (world 12,
// room 49: no such room) hold our mark and the pack's id. block: a copy of the block or the block itself
#define NTH_BLOCK_VA 0x1078618u
#define NTH_BLOCK_BYTES (13u * NTH_ROOMS * 8u)
#define NTH_MARK_AT (NTH_BLOCK_BYTES - 8u)
#define NTH_MARK 0x3157544Eu  // "NTW1"
static int NthBit(int sort, int world, int room, int slot, unsigned *off, unsigned char *mask)
{
    int bit;
    if ((sort != NTH_ENEMY && sort != NTH_ITEM) || world < 2 || world > 8 || room < 1 || room >= NTH_ROOMS || slot < 1 || slot > NTH_SLOTS)
        return 0;
    bit = (sort == NTH_ITEM ? 30 : 41) + slot;
    *off = (unsigned)(world * NTH_ROOMS + room) * 8u + (unsigned)bit / 8u;
    *mask = (unsigned char)(1u << (bit % 8));
    return 1;
}
static int NthBitTest(const unsigned char *block, unsigned len, int sort, int world, int room, int slot)  // 1 = set
{
    unsigned off;
    unsigned char mask;
    if (len < NTH_BLOCK_BYTES || !NthBit(sort, world, room, slot, &off, &mask)) return 0;
    return (block[off] & mask) != 0;
}
static int NthBitSet(unsigned char *block, unsigned len, int sort, int world, int room, int slot)  // 0 = no such bit
{
    unsigned off;
    unsigned char mask;
    if (len < NTH_BLOCK_BYTES || !NthBit(sort, world, room, slot, &off, &mask)) return 0;
    block[off] |= mask;
    return 1;
}
static int NthClearOurs(unsigned char *block, unsigned len)  // all our bits of all rooms; the mark stays
{
    int sort, world, room, slot;
    if (len < NTH_BLOCK_BYTES) return 0;
    for (sort = NTH_ENEMY; sort <= NTH_ITEM; ++sort)
        for (world = 2; world <= 8; ++world)
            for (room = 1; room < NTH_ROOMS; ++room)
                for (slot = 1; slot <= NTH_SLOTS; ++slot) {
                    unsigned off;
                    unsigned char mask;
                    if (NthBit(sort, world, room, slot, &off, &mask)) block[off] &= (unsigned char)~mask;
                }
    return 1;
}
static int NthMarkIs(const unsigned char *block, unsigned len, unsigned id)  // the bits are this pack's
{
    unsigned m[2];
    if (len < NTH_BLOCK_BYTES || !id) return 0;
    memcpy(m, block + NTH_MARK_AT, 8);
    return m[0] == NTH_MARK && m[1] == id;
}
static int NthMarkPut(unsigned char *block, unsigned len, unsigned id)
{
    unsigned m[2];
    if (len < NTH_BLOCK_BYTES || !id) return 0;
    m[0] = NTH_MARK, m[1] = id;
    memcpy(block + NTH_MARK_AT, m, 8);
    return 1;
}
// at a room load: another pack's (or no) mark = all our bits are cleared, then the mark is this pack's. 1 = that was done
static int NthBlockSync(unsigned char *block, unsigned len, unsigned id)
{
    if (len < NTH_BLOCK_BYTES || !id || NthMarkIs(block, len, id)) return 0;
    NthClearOurs(block, len);
    NthMarkPut(block, len, id);
    return 1;
}
#endif
