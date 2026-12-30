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
    { 7, 0, "Gum Head" },
    { 8, 0, "Twin Victim" },
    { 8, 1, "Bottom" },
    { 10, 0, "Sniffer Dog" },
    { 10, 1, "Tough Sniffer Dog" },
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

// ---------------------------------------------------------------- refusals
enum { NTH_OK, NTH_BIG, NTH_ZERO, NTH_LINES, NTH_CUT, NTH_CR, NTH_HEAD, NTH_ID, NTH_BLANK, NTH_WORD, NTH_FORM, NTH_NUMBER, NTH_WORLD,
       NTH_VISIT, NTH_SLOT, NTH_ROOM, NTH_KIND, NTH_ITEMNO, NTH_PLACE, NTH_TURN, NTH_CLOSED, NTH_TWICE, NTH_ORDER, NTH_MANY,
       NTH_ENDLINE, NTH_COUNT, NTH_SUM, NTH_BEHIND, NTH_SORT, NTH_SPACE, NTH_NEWER, NTH_N };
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
    "it was made by a newer version of SH4 Refined" };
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
