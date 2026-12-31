// v3.105.0 PLACES: the pure rules of a pack's place list (src\places.inc; test\places_sim_test.c)
// The file is SH4 Unreal's patch.txt (SH4Unreal book/cpp/mods.cpp, trials/T5_hands/CONTRACT_S2B.md "patch.txt"):
//   sh4patch 1
//   exe <size, decimal> <fnv1a64 of the exe file, 16 hex digits>
//   # anything                                     (between exe and end, any number)
//   <address, 8 hex> <length, hex> <new bytes> <old bytes>     addresses ascending, none twice
//   end <number of the lines before it> <fnv1a64 of everything before it>
// Lines end with one line feed, nothing follows the end line. The file is foreign: every number is checked, and one bad
// line refuses all of it. It is judged by its result: the whole file is laid over the numbers first (PlcParse), nothing is
// written before every line passed. What it may change (everything else refuses it):
//   the room scripts (0x52C4C0 / 0x52CA00 / 0x52C530's rules: a word tag | count << 16, then the arguments; F0F0F0F0 ends a
//   stage): command 8 (place: x y z), command 9 (turn); v3.110.0 EDITOR E1: command 12 of an enemy (the levels it stands
//   there at: only 0 = never, and not of one the game may wait for: PlcWaits), command 15 of a plain pickup (its item: a consumable, the same in both halves of a world)
//   v3.110.0 EDITOR E1: the enemy table 0x5B8D80 (health, the two speeds, the three damages of Easy / Normal / Hard)
//   v3.110.0 EDITOR E1: the door locks (0x634188[stage]): a row that ends as "locked for good" or as "always open"
#ifndef PLACES_SIM_H
#define PLACES_SIM_H
#include <string.h>
#define PLC_LO 0x00655420u            // the room scripts (.data): stage 0's start ..
#define PLC_HI 0x00694B78u            // .. behind the last one
#define PLC_WORDS ((int)((PLC_HI - PLC_LO) / 4u))
#define PLC_STARTS 26                 // 0x6553A4[13] and 0x6553D8[13]
#define PLC_FILE_MAX (2u << 20)       // bytes of a file
#define PLC_LINE_MAX 40000            // lines of a file
#define PLC_PLACE_MAX 100000.0f       // a place: the game's world
#define PLC_TURN_MAX 100.0f           // a turn, in radians
#define PLC_OBJ_MAX 16384
// v3.110.0 EDITOR E1
#define PLC_STAT_LO 0x005B8D80u       // the enemy table (.rdata): 34 rows (kind and look) of 5 levels of 10 numbers
#define PLC_STAT_ROWS 34
#define PLC_STAT_HI (PLC_STAT_LO + 200u * PLC_STAT_ROWS)
#define PLC_HEALTH_MAX 100000.0f      // health: 1 to this
#define PLC_STAT_TIMES 10.001f        // speed and damage: 0 to 10 times the game's own (and a rounding)
#define PLC_LOCKS 0x00634188u         // the lock tables by stage [14] (.data); a row: door, type, six arguments; door -1 ends
#define PLC_LOCK_LO 0x00632000u
#define PLC_LOCK_MAX 256              // rows (stock: 186)
#define PLC_SPOT_MAX 256              // plain pickups (stock: 137)
#define PLC_MSG_SHUT 0x00618B40u      // the message of the stock rows of type 4 ("never opens")
#define PLC_MSG_SHUT3 0x00618B28u     // and of type 3
typedef unsigned long long PlcU64;

enum { PLC_OK, PLC_BIG, PLC_HEAD, PLC_EXELINE, PLC_EXE, PLC_CUT, PLC_ZERO, PLC_LINES, PLC_BEHIND, PLC_ENDLINE, PLC_COUNT, PLC_SUM, PLC_FORM,
       PLC_ORDER, PLC_FIELD, PLC_TAKEN, PLC_OLD, PLC_NUMBER, PLC_FAR, PLC_ROOM,
       PLC_LEVELS, PLC_ITEM, PLC_HALF, PLC_STAT, PLC_LOCK, PLC_SHUT, PLC_STORY, PLC_PAGE, PLC_WAITS, PLC_N };
static const char *const kPlcWhy[PLC_N] = {
    "", "the file is over 2 MB", "it does not begin with \"sh4patch 1\"", "the line with the size and the mark of the exe cannot be read",
    "it was made for another exe", "the file is cut short", "there is a zero byte in it", "it has over 40000 lines",
    "there is something behind the end line", "the end line cannot be read", "the end line names another number of lines",
    "the end line's sum does not fit: the file was changed after it was written, or is damaged",
    "this is no change (address, length, new bytes, old bytes)", "the address is not behind the line before",
    "a list may not change this (only places, turns, an enemy's being there, the item of a plain pickup, an enemy kind's health, speed and "
    "damage, and door locks)", "another file has changed this already",
    "the old bytes do not stand there (another mod?)", "the new number is not finite", "the new number lies outside the game's world",
    "too many numbers",
    // v3.110.0 EDITOR E1
    "an enemy can only be taken out (0)", "this item may not lie there (only the consumables 1 to 5 and 8 to 11)",
    "the same pickup in the other half of this world would hold another item: change both",
    "health must be 1 to 100000, speed and damage 0 to 10 times the game's own",
    "the lock must end as \"locked for good\" (type 4 with the message 00618B40) or as \"always open\" (type 5 without a flag)",
    "this door never opens in the game: it cannot be made open",
    "this doorway has several doors, one for each part of the story: they can only be locked, and only all together",
    "the memory could not be written",
    "the game may wait for this enemy (Walter, One Truth, the helper, Andrew's ghost in the prison, or one with a story flag, a shared "
    "number or an event mode): it cannot be taken out" };

static PlcU64 PlcFnv(PlcU64 h, const unsigned char *b, unsigned n)
{
    while (n--) h = (h ^ *b++) * 0x100000001B3ull;
    return h;
}
#define PLC_FNV0 0xCBF29CE484222325ull

// ---------------------------------------------------------------- which words may change, and whose they are
// mem, here and below: where the byte of PLC_LO lies in an image of the game's data that reaches from PLC_STAT_LO to PLC_HI
// (the game itself: its own address)
static const unsigned char *PlcPtr(const unsigned char *mem, unsigned va) { return mem + (int)(va - PLC_LO); }
static unsigned PlcRead(const unsigned char *mem, unsigned va) { unsigned x; memcpy(&x, PlcPtr(mem, va), 4); return x; }
enum { PLK_NONE, PLK_PLACE, PLK_TURN, PLK_THERE, PLK_ITEM, PLK_STAT, PLK_LOCK, PLK_WAITS, PLK_N };  // v3.110.0 EDITOR E1: a word's kind;
// PLK_WAITS = the level word of an enemy that must stay (every change refuses the file, with its own reason)
#define PLK_OF(f) ((f) & 7u)
#define PLC_FORCE 8u           // a pack's number stands there
#define PLC_NOMOD 200         // v3.117.0 PACKS: PlcWord.mod of words that are no mod's (a trial of the editor; a file judged by itself)
#define PLC_THING(f) ((f) >> 4)  // the object (rooms), 0x10000 + row (enemy table), 0x20000 + row (locks)
typedef struct { unsigned va; short stage, room, taken, twin; } PlcSpot;  // v3.110.0 EDITOR E1: a plain pickup; twin = the same one in the other half, -1
typedef struct { unsigned va; short stage, door; } PlcRow;                // v3.110.0 EDITOR E1: a lock row
typedef struct {
    unsigned f[(PLC_HI - PLC_LO) / 4u];        // object << 4 | PLC_FORCE | PLK_* (0: a word no list may change)
    unsigned char held[PLC_OBJ_MAX];           // a number of this object is in force: v3.117.0 PACKS: its mod + 1 (was 1); 0 = none
    int objects, places, turns;
    int enemies, waits, spots, locks, words;   // v3.110.0 EDITOR E1: waits = of the enemies, those that must stay; words = all fields
    unsigned char statF[PLC_STAT_ROWS * 50], lockF[PLC_LOCK_MAX];  // v3.117.0 PACKS: lockF = its mod + 1
    unsigned char statMod[PLC_STAT_ROWS];      // v3.117.0 PACKS: the mod + 1 whose numbers this row has
    PlcSpot spot[PLC_SPOT_MAX];
    PlcRow lock[PLC_LOCK_MAX];
} PlcMap;
// v3.110.0 EDITOR E1: the doorways with a door for each part of the story (type 5 rows choose which): stage, its doors.
// Counted in the exit tables (test\places_test.c counts them again)
static const unsigned char kPlcStory[22][4] = {
    { 2, 4, 50, 62 }, { 2, 5, 51, 63 }, { 2, 6, 54, 66 }, { 2, 7, 67, 69 }, { 2, 9, 55 }, { 2, 11, 57 }, { 2, 12, 58 }, { 2, 19, 59 },
    { 2, 32, 56 }, { 2, 34, 60 }, { 2, 37, 52, 64 }, { 2, 38, 53, 65 }, { 2, 43, 61 }, { 2, 44, 68 }, { 3, 8, 22 }, { 3, 9, 23 },
    { 3, 15, 24 }, { 3, 16, 25 }, { 4, 14, 42 }, { 5, 10, 35 }, { 5, 11, 36 }, { 5, 30, 32 } };
static const unsigned char *PlcStory(int stage, int door)  // its doorway, NULL = an ordinary door
{
    int i, k;
    for (i = 0; i < 22; ++i)
        for (k = 1; k < 4 && kPlcStory[i][0] == stage; ++k)
            if (kPlcStory[i][k] == door && door > 0) return kPlcStory[i];
    return NULL;
}
static int PlcItemOk(unsigned item) { return item >= 1u && item <= 11u && item != 6u && item != 7u; }  // rando_sim.h RzIsConsumable
// v3.110.0 EDITOR E1: what one object's commands said (rando_sim.h RzIsPlain / rzmon_sim.h RmIsSource2 read the same ones)
typedef struct { int kind, special, items, levels, taken, type, story, shared; unsigned mode, itemVa, levelVa; } PlcObj;
// an enemy that the game may wait for: no list takes it out, or a save could not be finished. Read in the decomp: One Truth is the
// Wall Man with spawn mode 8 (en_wallboss.c). The victims' ghosts (0x0B to 0x0F) cannot die and may go, whatever flag or number they
// have, but for one: Andrew's (0x0E) in stage 4, which gives the Generator Room Key when it is pinned (EventGhostPinnedQueue 0x4CE050)
static int PlcWaits(const PlcObj *o, int stage)
{
    if (o->type < 1 || o->type == 0x10 || o->type > 0x11) return 1;  // Walter; the helper (0x12); no kind at all
    if (o->type >= 0x0B && o->type <= 0x0F) return o->type == 0x0E && stage == 4;
    return o->story || o->shared || (o->mode & 0xFu);
}
static int PlcObjEnd(PlcMap *m, const unsigned char *mem, const PlcObj *o, int stage, int room)
{
    if (o->kind == 2 && o->levels == 1 && o->levelVa && PlcRead(mem, o->levelVa) == 0x1Fu) {
        const int waits = PlcWaits(o, stage);
        m->f[(o->levelVa - PLC_LO) / 4u] |= waits ? PLK_WAITS : PLK_THERE;
        ++m->enemies, m->waits += waits;
    }
    if (o->kind == 4 && !o->special && o->items == 1 && o->itemVa && PlcItemOk(PlcRead(mem, o->itemVa))) {
        PlcSpot *p = &m->spot[m->spots];
        if (m->spots >= PLC_SPOT_MAX) return 0;
        m->f[(o->itemVa - PLC_LO) / 4u] |= PLK_ITEM;
        p->va = o->itemVa, p->stage = (short)stage, p->room = (short)room, p->taken = (short)o->taken, p->twin = -1;
        ++m->spots;
    }
    return 1;
}
// 1 = every script was walked to its end. start[s] = the script of stage s % 13, half s / 13
static int PlcMapMake(PlcMap *m, const unsigned char *mem, const unsigned *start, int nStart)
{
    int s, k;
    memset(m, 0, sizeof *m);
    for (s = 0; s < nStart; ++s) {
        unsigned i, w;
        PlcObj o;
        int room = 0;
        for (k = 0; k < s && start[k] != start[s]; ++k) {}
        if (k < s) continue;  // (a script both halves share)
        if (start[s] < PLC_LO || start[s] >= PLC_HI || (start[s] & 3u)) return 0;
        memset(&o, 0, sizeof o);
        for (i = (start[s] - PLC_LO) / 4u;; i += (w >> 16) + 1u) {
            unsigned tag, num, a, va;
            if (i >= (unsigned)PLC_WORDS) return 0;  // (no end)
            va = PLC_LO + 4u * i, w = PlcRead(mem, va), tag = w & 0xFFFFu, num = w >> 16;
            if (w == 0xF0F0F0F0u) break;
            if (i + num >= (unsigned)PLC_WORDS) return 0;
            a = num ? PlcRead(mem, va + 4u) : 0;
            if (tag <= 1u) {  // a room begins (0) or its next object (1)
                if (++m->objects >= PLC_OBJ_MAX || !PlcObjEnd(m, mem, &o, s % 13, room)) return 0;
                memset(&o, 0, sizeof o);
                if (tag) o.kind = (int)a;
                else room = (int)(a & 0x7FFFu);
            }
            for (k = 0; k <= (int)num; ++k) m->f[i + k] = (unsigned)m->objects << 4;
            if (w == 0x00040008u) {
                for (k = 1; k <= 3; ++k) m->f[i + k] |= PLK_PLACE;  // (the fourth word, 1.0, is read by nobody)
                ++m->places;
            } else if (w == 0x00010009u) {
                m->f[i + 1] |= PLK_TURN;
                ++m->turns;
            } else if (num) {  // v3.110.0 EDITOR E1
                if (tag == 12u) o.levelVa = va + 4u;
                if (tag == 10u || tag == 12u || tag == 14u) ++o.levels;
                if (tag == 15u) o.itemVa = va + 4u;
                if (tag == 7u) o.type = (int)a;
                if (tag == 11u || tag == 13u || tag == 0x24u) o.mode = a;
                if ((tag == 0x19u || tag == 0x26u) && a) o.story = 1;  // the flag it needs, the flag that keeps it away
                if (tag == 0x29u) o.shared = 1;                      // a number of its own, one for all its rooms
                if (tag == 10u || tag == 15u || tag == 0x29u) ++o.items;
                if (tag == 0x1Bu || tag == 0x25u) o.taken = (int)(a & 0x7FFFu);
                // functions of its own; a model or a picture of its own; an event record
                if ((tag >= 2u && tag <= 7u) || tag == 10u) o.special = 1;
                if ((tag == 11u || tag == 12u || tag == 13u || tag == 14u || tag == 0x24u || tag == 0x18u || tag == 0x20u) && a) o.special = 1;
            }
        }
        if (!PlcObjEnd(m, mem, &o, s % 13, room)) return 0;
    }
    // v3.110.0 EDITOR E1: the pickup of the other half with the same "taken" bit is the same pickup, later in the game
    for (s = 0; s < m->spots; ++s)
        for (k = 0; k < m->spots; ++k)
            if (k != s && m->spot[k].stage == m->spot[s].stage && m->spot[k].room == m->spot[s].room && m->spot[k].taken == m->spot[s].taken)
                m->spot[s].twin = (short)k;
    for (s = 0; s < 14; ++s) {  // the lock tables; one of another mod's has no field
        unsigned va = PlcRead(mem, PLC_LOCKS + 4u * (unsigned)s);
        for (; va >= PLC_LOCK_LO && va + 32u <= PLC_LOCKS && !(va & 3u) && m->locks < PLC_LOCK_MAX && PlcRead(mem, va) != 0xFFFFFFFFu; va += 32u)
            m->lock[m->locks].va = va, m->lock[m->locks].stage = (short)s, m->lock[m->locks++].door = (short)PlcRead(mem, va);
    }
    m->words = 3 * m->places + m->turns + m->enemies + m->spots + 7 * m->locks + 18 * PLC_STAT_ROWS;
    return m->places > 0;
}
static unsigned PlcField(const PlcMap *m, unsigned va)  // what may change at va: thing << 4 | PLC_FORCE | PLK_*, 0 = nothing
{
    if (va & 3u) return 0;
    if (va >= PLC_LO && va < PLC_HI) {
        const unsigned f = m->f[(va - PLC_LO) / 4u];
        return PLK_OF(f) ? f : 0;
    }
    if (va >= PLC_STAT_LO && va < PLC_STAT_HI) {  // health +0, speeds +12 +16, damages +20 +24 +28 of the levels 1 to 3
        const unsigned at = (va - PLC_STAT_LO) / 4u, level = at % 50u / 10u, col = at % 10u;
        if (level < 1u || level > 3u || (col && col < 3u) || col > 7u) return 0;
        return (0x10000u + at / 50u) << 4 | (m->statF[at] ? PLC_FORCE : 0) | PLK_STAT;
    }
    if (va >= PLC_LOCK_LO && va < PLC_LOCKS) {
        int i;
        for (i = 0; i < m->locks; ++i)  // (the door's number, word 0, is no field)
            if (va >= m->lock[i].va + 4u && va < m->lock[i].va + 32u) return (0x20000u + (unsigned)i) << 4 | (m->lockF[i] ? PLC_FORCE : 0) | PLK_LOCK;
    }
    return 0;
}
static int PlcMapHeld(const PlcMap *m, unsigned va)  // the object of a room's list that owns the word at va has a number of a pack in force
{
    return va >= PLC_LO && va < PLC_HI && !(va & 3u) && m->held[PLC_THING(m->f[(va - PLC_LO) / 4u])];
}
// v3.117.0 PACKS: which mod holds the THING the word at va (a field) belongs to: its number + 1, 0 = none. A thing is an enemy or another object
// of a room, a pickup in both halves of its world, one kind's numbers at every level, or a doorway with all its doors: a list below that
// mod changes nothing of it, not even a number the mod leaves alone
static int PlcHolder(const PlcMap *m, unsigned va)
{
    const unsigned t = PLC_THING(PlcField(m, va));
    int i, k;
    if (va >= PLC_LO) {
        if (m->held[t]) return m->held[t];
        for (i = 0; i < m->spots; ++i)
            if (PLC_THING(PlcField(m, m->spot[i].va)) == t && m->spot[i].twin >= 0 &&
                (k = m->held[PLC_THING(PlcField(m, m->spot[m->spot[i].twin].va))]) != 0) return k;
        return 0;
    }
    if (va < PLC_STAT_HI) return m->statMod[t - 0x10000u];
    {
        const PlcRow *const l = &m->lock[t - 0x20000u];
        const unsigned char *const g = PlcStory(l->stage, l->door);
        for (i = 0; i < m->locks; ++i) {
            if (!m->lockF[i] || m->lock[i].stage != l->stage) continue;
            if (m->lock[i].door == l->door) return m->lockF[i];
            for (k = 1; g && k < 4 && g[k]; ++k)
                if (m->lock[i].door == g[k]) return m->lockF[i];
        }
    }
    return 0;
}
static void PlcMark(PlcMap *m, unsigned va, int mod)  // the word at va (a field) is a pack's now
{
    if (va >= PLC_LO) {
        unsigned *f = &m->f[(va - PLC_LO) / 4u];
        *f |= PLC_FORCE, m->held[PLC_THING(*f)] = (unsigned char)(mod + 1);
    } else if (va < PLC_STAT_HI) {
        m->statF[(va - PLC_STAT_LO) / 4u] = 1, m->statMod[(va - PLC_STAT_LO) / 200u] = (unsigned char)(mod + 1);
    } else {
        m->lockF[PLC_THING(PlcField(m, va)) - 0x20000u] = (unsigned char)(mod + 1);  // (the whole row: its numbers belong together)
    }
}

// ---------------------------------------------------------------- a file
typedef struct { unsigned va, was, now; int line; short mod, out; } PlcWord;  // v3.117.0 PACKS: mod = whose (PLC_NOMOD = no mod's); out = a mod above holds the thing: not written; was = the game's own number
typedef struct { int why, line, n, things; unsigned at; int num[PLK_N], out; } PlcResult;  // v3.117.0 PACKS: out = of n, those with PlcWord.out (not in things and num)
//  // why PLC_*; n = numbers changed; num[PLK_*] = of each kind (locks: rows)
typedef struct { const unsigned char *b; unsigned i, end; } PlcCur;
static int PlcHex(PlcCur *c, int lo, int hi, PlcU64 *v)  // lo..hi hex digits
{
    int n = 0;
    for (*v = 0; c->i < c->end && n < hi; ++c->i, ++n) {
        const int x = c->b[c->i], d = x >= '0' && x <= '9' ? x - '0' : x >= 'A' && x <= 'F' ? x - 'A' + 10 : x >= 'a' && x <= 'f' ? x - 'a' + 10 : -1;
        if (d < 0) break;
        *v = *v << 4 | (unsigned)d;
    }
    return n >= lo;
}
static int PlcDec(PlcCur *c, unsigned *v)
{
    int n = 0;
    for (*v = 0; c->i < c->end && n < 9 && c->b[c->i] >= '0' && c->b[c->i] <= '9'; ++c->i, ++n) *v = *v * 10u + (c->b[c->i] - '0');
    return n > 0;
}
static int PlcIs(PlcCur *c, const char *s)
{
    const unsigned n = (unsigned)strlen(s);
    if (c->end - c->i < n || memcmp(c->b + c->i, s, n)) return 0;
    c->i += n;
    return 1;
}
static int PlcNo(PlcResult *r, int why, int line, unsigned at) { return r->why = why, r->line = line, r->at = at, r->n = 0, 0; }
// v3.110.0 EDITOR E1: the number at va as it will be with the file (w[0 .. n) ascending)
static unsigned PlcAfter(const PlcWord *w, int n, const unsigned char *mem, unsigned va)
{
    int a = 0, b = n;
    while (a < b) {
        const int c = (a + b) / 2;
        if (w[c].va < va) a = c + 1;
        else b = c;
    }
    return a < n && w[a].va == va && !w[a].out ? w[a].now : PlcRead(mem, va);
}
enum { PLS_OTHER, PLS_SHUT, PLS_OPEN };
// a finished lock row. The first argument is a story flag for the types 0, 1, 2, 5 and 6 but a message for 3 and 4
// (DoorLockEvaluate 0x4FDDD0): only the stock messages may stand there, or the game follows a small number as an address (stage 2
// door 1 with only its type changed: the unchanged exe reads 0x846 at 0x50AD2B and is gone)
static int PlcLockState(const PlcWord *w, int n, const unsigned char *mem, unsigned row)
{
    unsigned v[8];
    int k;
    for (k = 0; k < 8; ++k) v[k] = PlcAfter(w, n, mem, row + 4u * (unsigned)k);
    if ((v[1] == 4u && v[2] == PLC_MSG_SHUT) || (v[1] == 3u && (v[2] == PLC_MSG_SHUT || v[2] == PLC_MSG_SHUT3))) return PLS_SHUT;
    return v[1] == 5u && !v[2] && !v[4] && !v[6] ? PLS_OPEN : PLS_OTHER;  // 0x4FDCB0: no flag is asked = open
}
static int PlcLockJudge(const PlcWord *w, int n, const unsigned char *mem, const PlcMap *m, int row)  // PLC_OK or why not
{
    const PlcRow *l = &m->lock[row];
    const int state = PlcLockState(w, n, mem, l->va);
    const unsigned stock = PlcRead(mem, l->va + 4u);
    const unsigned char *g = PlcStory(l->stage, l->door);
    int k, i;
    for (k = 1; k < 8 && PlcAfter(w, n, mem, l->va + 4u * (unsigned)k) == PlcRead(mem, l->va + 4u * (unsigned)k); ++k) {}
    if (k == 8) return PLC_OK;  // (the row as it is)
    if (state == PLS_OTHER) return PLC_LOCK;
    for (k = 3; k < 8; ++k) {  // the arguments nobody reads now: as they were, or 0
        const unsigned va = l->va + 4u * (unsigned)k, x = PlcAfter(w, n, mem, va);
        if (x && x != PlcRead(mem, va)) return PLC_LOCK;
    }
    if (state == PLS_OPEN && (stock == 3u || stock == 4u)) return PLC_SHUT;  // (many have no room behind them)
    if (!g) return PLC_OK;
    if (state == PLS_OPEN) return PLC_STORY;
    for (k = 1; k < 4 && g[k]; ++k) {
        int shut = 0;
        for (i = 0; i < m->locks; ++i)
            if (m->lock[i].stage == l->stage && m->lock[i].door == g[k]) shut |= PlcLockState(w, n, mem, m->lock[i].va) == PLS_SHUT;
        if (!shut) return PLC_STORY;
    }
    return PLC_OK;
}
static int PlcWordJudge(const PlcWord *w, int n, int k, const unsigned char *mem, const PlcMap *m)  // the finished number w[k]: PLC_OK or why not
{
    const unsigned f = PlcField(m, w[k].va), now = w[k].now;
    float x, was;
    int i;
    memcpy(&x, &now, 4), memcpy(&was, &w[k].was, 4);
    switch (PLK_OF(f)) {
    case PLK_WAITS: return PLC_WAITS;
    case PLK_THERE: return now ? PLC_LEVELS : PLC_OK;
    case PLK_ITEM:
        if (!PlcItemOk(now)) return PLC_ITEM;
        for (i = 0; i < m->spots && m->spot[i].va != w[k].va; ++i) {}
        return i < m->spots && m->spot[i].twin >= 0 && PlcAfter(w, n, mem, m->spot[m->spot[i].twin].va) != now ? PLC_HALF : PLC_OK;
    case PLK_LOCK: return PlcLockJudge(w, n, mem, m, (int)(PLC_THING(f) - 0x20000u));
    }
    if ((now >> 23 & 0xFFu) == 0xFFu) return PLC_NUMBER;
    if (PLK_OF(f) == PLK_STAT) {
        if ((w[k].va - PLC_STAT_LO) % 40u == 0) return x >= 1.0f && x <= PLC_HEALTH_MAX ? PLC_OK : PLC_STAT;
        return x >= 0.0f && x <= was * PLC_STAT_TIMES ? PLC_OK : PLC_STAT;
    }
    return x >= -(PLK_OF(f) == PLK_TURN ? PLC_TURN_MAX : PLC_PLACE_MAX) && x <= (PLK_OF(f) == PLK_TURN ? PLC_TURN_MAX : PLC_PLACE_MAX) ? PLC_OK : PLC_FAR;
}
// The whole file judged against the exe (size, mark), the memory at PLC_LO and the map. Nothing is written. 1 = good:
// w[0 .. r->n) = the words to write, in address order. cap = room in w
// v3.117.0 PACKS: for the mod number `mod`; in[0 .. nIn) = the words in force. What belongs to a thing another mod holds is read and compared
// with the game's own numbers but comes out with `out` set, and the rest is judged without it. mod PLC_NOMOD: any such word refuses the file
static unsigned PlcGames(const PlcWord *in, int nIn, const unsigned char *mem, unsigned va)  // the game's own number at va
{
    int i;
    for (i = 0; i < nIn; ++i)
        if (in[i].va == va) return in[i].was;
    return PlcRead(mem, va);
}
static int PlcParseMod(const unsigned char *b, unsigned len, unsigned exeSize, PlcU64 exeMark, const unsigned char *mem, const PlcMap *m,
                       PlcWord *w, int cap, PlcResult *r, int mod, const PlcWord *in, int nIn)
{
    unsigned i, size, count, last = 0, first = 0, obj = 0;
    int line = 0, end = 0, pass, n = 0, k;
    PlcU64 v, sum;
    memset(r, 0, sizeof *r);
    if (len > PLC_FILE_MAX) return PlcNo(r, PLC_BIG, 0, 0);
    if (len < 11 || memcmp(b, "sh4patch 1\n", 11)) return PlcNo(r, PLC_HEAD, 1, 0);
    if (memchr(b, 0, len)) return PlcNo(r, PLC_ZERO, 0, 0);
    for (pass = 0; pass < 2; ++pass)  // 0: the frame (head, exe, end line); 1: the changes
        for (i = 0, line = 0; i < len; i = first) {
            PlcCur c;
            const unsigned char *q = (const unsigned char *)memchr(b + i, '\n', len - i);
            ++line;
            if (!q) return PlcNo(r, PLC_CUT, line, 0);
            c.b = b, c.i = i, c.end = (unsigned)(q - b), first = c.end + 1u;
            if (!pass) {
                if (line > PLC_LINE_MAX) return PlcNo(r, PLC_LINES, line, 0);
                if (end) return PlcNo(r, PLC_BEHIND, line, 0);
                if (line == 2) {
                    if (!PlcIs(&c, "exe ") || !PlcDec(&c, &size) || !PlcIs(&c, " ") || !PlcHex(&c, 16, 16, &v) || c.i != c.end)
                        return PlcNo(r, PLC_EXELINE, line, 0);
                    if (size != exeSize || v != exeMark) return PlcNo(r, PLC_EXE, line, 0);
                } else if (line > 2 && PlcIs(&c, "end")) {
                    if (!PlcIs(&c, " ") || !PlcDec(&c, &count) || !PlcIs(&c, " ") || !PlcHex(&c, 16, 16, &sum) || c.i != c.end)
                        return PlcNo(r, PLC_ENDLINE, line, 0);
                    if (count != (unsigned)line - 1u) return PlcNo(r, PLC_COUNT, line, 0);
                    if (sum != PlcFnv(PLC_FNV0, b, i)) return PlcNo(r, PLC_SUM, line, 0);
                    end = 1;
                }
            } else if (line > 2 && b[i] != '#' && first < len) {
                PlcU64 at, l, x;
                PlcCur o;
                unsigned a;
                if (!PlcHex(&c, 8, 8, &at) || !PlcIs(&c, " ") || !PlcHex(&c, 1, 4, &l) || !PlcIs(&c, " ") || l < 1 || l > 0x1000 ||
                    c.end - c.i != 4u * (unsigned)l + 1u || b[c.i + 2u * (unsigned)l] != ' ')
                    return PlcNo(r, PLC_FORM, line, 0);
                a = (unsigned)at;
                if (a < last) return PlcNo(r, PLC_ORDER, line, a);
                o = c, o.i += 2u * (unsigned)l + 1u;
                for (k = 0; k < (int)l; ++k, ++a) {
                    const unsigned word = a & ~3u;
                    if (!n || w[n - 1].va != word) {
                        const unsigned f = PlcField(m, word);
                        const int by = f && mod != PLC_NOMOD ? PlcHolder(m, word) : 0, out = by && by != mod + 1;  // v3.117.0 PACKS
                        if (!f) return PlcNo(r, PLC_FIELD, line, a);
                        if ((f & PLC_FORCE) && !out) return PlcNo(r, PLC_TAKEN, line, a);
                        if (n >= cap) return PlcNo(r, PLC_ROOM, line, a);
                        w[n].va = word, w[n].line = line, w[n].mod = (short)mod, w[n].out = (short)out;
                        w[n].was = out && (f & PLC_FORCE) ? PlcGames(in, nIn, mem, word) : PlcRead(mem, word);
                        w[n].now = w[n].was, ++n;
                    }
                    if (!PlcHex(&c, 2, 2, &v) || !PlcHex(&o, 2, 2, &x)) return PlcNo(r, PLC_FORM, line, a);
                    if (((const unsigned char *)&w[n - 1].was)[a & 3u] != (unsigned char)x) return PlcNo(r, PLC_OLD, line, a);
                    ((unsigned char *)&w[n - 1].now)[a & 3u] = (unsigned char)v;
                }
                last = a;
            }
            if (first >= len && !end) return PlcNo(r, PLC_CUT, line, 0);  // (pass 0's last line is no end line)
        }
    for (k = 0; k < n; ++k) {  // the result: every number, and what belongs together
        const unsigned f = PlcField(m, w[k].va);
        const int why = w[k].out ? PLC_OK : PlcWordJudge(w, n, k, mem, m);
        if (why) return PlcNo(r, why, w[k].line, w[k].va);
        if (w[k].out) {
            ++r->out;
            continue;
        }
        r->num[PLK_OF(f)] += PLK_OF(f) != PLK_LOCK || PLC_THING(f) != obj;
        if (PLC_THING(f) != obj) obj = PLC_THING(f), ++r->things;
    }
    r->n = n;
    return 1;
}
static int PlcParse(const unsigned char *b, unsigned len, unsigned exeSize, PlcU64 exeMark, const unsigned char *mem, const PlcMap *m,
                    PlcWord *w, int cap, PlcResult *r)  // one file by itself: no word of it may be another's
{
    return PlcParseMod(b, len, exeSize, exeMark, mem, m, w, cap, r, PLC_NOMOD, NULL, 0);
}
static int PlcSplit(PlcWord *w, int n, PlcWord *lost, int *nLost)  // v3.117.0 PACKS: the words with `out` go to the end of lost; returns how many stay in w
{
    int i, k = 0;
    for (i = 0; i < n; ++i)
        if (w[i].out) lost[(*nLost)++] = w[i];
        else w[k++] = w[i];
    return k;
}

// ---------------------------------------------------------------- write and take back (w: checked by PlcParse just before)
typedef int (*PlcPut)(unsigned char *at, unsigned va, unsigned v);  // v3.110.0 EDITOR E1: writes one number; 0 = could not
static int PlcBack(unsigned char *mem, const PlcWord *w, int n, PlcPut put)  // the last first; returns how many are another writer's now (left)
{
    int i, other = 0;
    for (i = n - 1; i >= 0; --i) {
        if (PlcRead(mem, w[i].va) != w[i].now || !put((unsigned char *)PlcPtr(mem, w[i].va), w[i].va, w[i].was)) ++other;
    }
    return other;
}
static int PlcWrite(unsigned char *mem, PlcMap *m, const PlcWord *w, int n, PlcPut put)  // 1 = all of it, 0 = nothing of it
{
    int i;
    for (i = 0; i < n; ++i)
        if (!put((unsigned char *)PlcPtr(mem, w[i].va), w[i].va, w[i].now)) return PlcBack(mem, w, i, put), 0;
    for (i = 0; i < n; ++i) PlcMark(m, w[i].va, w[i].mod);
    return 1;
}
#endif
