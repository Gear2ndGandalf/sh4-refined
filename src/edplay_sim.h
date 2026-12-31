// v3.111.0 EDITOR E5: "Play it": the pure rules (src\edplay.inc; test\edplay_test.c). No Windows calls, no globals of the mod.
// 1. EdyMerge: the numbers of the mods that are on and the trial's as one list, as they will stand after a save (v3.117.0 PACKS).
// 2. The enemy manager's block that a save holds (0xFCF010, 0x1B90 bytes: EnemyManagerSave 0x465410): what leaves it for a
//    trial (EdyOut) and how it goes back (EdyBack), at the room's end or for a save that is made meanwhile.
// Rules of the block (en_persist.c, matched; read, not measured):
// - A room's enemies have records only while nobody is in the room: its exit writes them, its build takes them. So the
//   records can only be changed between the two: before SceneRoomScriptRun 0x52CA00 (enemies.inc EnmWrap).
// - Out: the records of this stage and room and the kill bits of the room's enemies. What the game may wait for stays as it
//   is when it is down: a ghost under its Sword, an enemy places_sim.h PlcWaits names.
// - Back: those records and bits to the byte. Records of other rooms are the game's own; only one that came here in the
//   trial goes home. A ghost (or an awaited enemy) that went down or got up in the trial stays so: its Sword is where the player
//   left it (the pin table is no part of this block).
// - An item a Gum Head stole in the trial goes to the game's own list of lost items (0x463300), never away.
// 3. v3.113.0 new things (newthings_sim.h): EdyCut takes their invented words out of the editor's list, EdyThings judges the trial's list of
//    them, EdyTook* keep, clear and put back their 16 bits of the trial's room in the game's block of "taken" bits.
// - The other 48 bits of the room's 8 bytes are the game's, the mark and the other rooms' bits the pack's: never written.
// - From the start of the trial's room until the next room is loaded the bits in the block are the trial's or, once it was ended, whatever
//   its leftovers do; a save in between has those of before.
#ifndef EDPLAY_SIM_H
#define EDPLAY_SIM_H
#include <string.h>
#include "places_sim.h"
#include "edsave_sim.h"
#include "newthings_sim.h"

// ---------------------------------------------------------------- the list
static int EdyKindOf(unsigned plk)  // PLK_* -> EDS_*
{
    return plk == PLK_PLACE ? EDS_PLACE : plk == PLK_TURN ? EDS_TURN : plk == PLK_THERE ? EDS_GONE : plk == PLK_ITEM ? EDS_ITEM : plk == PLK_LOCK ? EDS_LOCK : EDS_STAT;
}
// v3.117.0 PACKS: the trial is what a save will give: the editor's list is the first mod, the others follow in their order, and the first one that says
// something about a THING (places_sim.h PlcHolder: an enemy or another object, a pickup in both halves, one kind's numbers, a doorway) has all of it.
// w, lost: the words in force and those that a mod above keeps out (any order). own = the number of the mod the list is of, -1 = none is on: its old words
// are out, and what only it kept out comes in. m: a copy of the map, no word of it held; it is marked here.
// out (room for nw + nl + n): the others' words, then the list's own; a change that is none is left out but has its thing all the same
static int EdyMerge(PlcMap *m, const PlcWord *w, int nw, const PlcWord *lost, int nl, int own, const EdsChange *c, int n, EdsChange *out)
{
    int i, j, mod, first, last = -1, k = 0;
    for (i = 0; i < n; ++i)
        if (PlcField(m, c[i].va & ~3u)) PlcMark(m, c[i].va & ~3u, PLC_NOMOD);
    for (i = 0; i < nw + nl; ++i) {
        const int of = i < nw ? w[i].mod : lost[i - nw].mod;
        if (of > last) last = of;
    }
    for (mod = 0; mod <= last; ++mod) {
        if (mod == own) continue;
        for (first = k, i = 0; i < nw + nl; ++i) {
            const PlcWord *const x = i < nw ? &w[i] : &lost[i - nw];
            EdsChange *const o = &out[k];
            if (x->mod != mod || PlcHolder(m, x->va)) continue;
            for (j = nw; j < i && !(lost[j - nw].mod == mod && lost[j - nw].va == x->va); ++j) {}
            if (j < i) continue;  // (two files of one mod may both name a number while neither is in force)
            memset(o, 0, sizeof *o);
            o->va = x->va, o->len = 4, o->kind = (unsigned char)EdyKindOf(PLK_OF(PlcField(m, x->va)));
            memcpy(o->now, &x->now, 4), memcpy(o->old, &x->was, 4);
            ++k;
        }
        for (i = first; i < k; ++i) PlcMark(m, out[i].va, mod);  // (as a file: judged whole, then in force)
    }
    for (i = 0; i < n; ++i)
        if (c[i].len < 1 || c[i].len > 4 || memcmp(c[i].now, c[i].old, c[i].len)) out[k++] = c[i];  // (a bad length: EdsBuild refuses it)
    return k;
}

// ---------------------------------------------------------------- v3.113.0: new things
// the list without the invented words of new things (out: room for n); returns how many are left. They are no words of the game: EdyMerge and
// EdsBuild may not see them
static int EdyCut(const EdsChange *c, int n, EdsChange *out)
{
    int i, k = 0;
    for (i = 0; i < n; ++i)
        if (!EDN_IN(c[i].va)) out[k++] = c[i];
    return k;
}
// 1 = the trial's new things can be made; 0 = one of them is bad or twice there. v3.117.0 PACKS: they are one mod's (the editor's page chooses whose): nothing is laid over them
static int EdyThings(const NthList *l)
{
    int i, k, v[10];
    if (l->n < 0 || l->n > NTH_MAX) return 0;
    for (i = 0; i < l->n; ++i) {
        NthValues(&l->t[i], v);
        if (NthJudge(l->t[i].sort, v)) return 0;
        for (k = 0; k < i; ++k)
            if (!NthCompare(&l->t[k], &l->t[i])) return 0;
        if (NthIsGhost(&l->t[i]) && NthGhostTwin(l->t, i, l->t[i].world, l->t[i].room, l->t[i].slot) >= 0) return 0;  // v3.120.0 GHOST
        if (NthNamedTwin(l->t, i, &l->t[i]) >= 0) return 0;  // v3.121.0 NAMED
    }
    return 1;
}
// v3.120.0 GHOST: the Swords that stood in ghosts of ours before the trial (the game's table: newthings_sim.h NthPinAt). A new one is the trial's, wherever
// the game has put it since: of ours only the trial's room had any, and nobody can stand under two
typedef struct { int n; unsigned id[NTH_PINS]; } EdyPins;
static unsigned EdyPinId(const unsigned char *pins, int i)  // whose Sword entry i is, 0 = none of ours
{
    int room;
    unsigned id;
    memcpy(&room, pins + NTH_PIN_SIZE * (unsigned)i + 4, 4), memcpy(&id, pins + NTH_PIN_SIZE * (unsigned)i + 0x30, 4);
    return room && NthIsOurId(id) ? id : 0;
}
static void EdyPinsIn(EdyPins *k, const unsigned char *pins)
{
    int i;
    for (k->n = i = 0; i < NTH_PINS; ++i)
        if (EdyPinId(pins, i)) k->id[k->n++] = EdyPinId(pins, i);
}
static unsigned EdyPinNew(const EdyPins *k, const unsigned char *pins, int i)  // its ghost's id, 0 = not the trial's
{
    const unsigned id = EdyPinId(pins, i);
    int j;
    for (j = 0; id && j < k->n; ++j)
        if (k->id[j] == id) return 0;
    return id;
}
static int EdyThingsSame(const NthList *a, const NthList *b) { return a->n == b->n && !memcmp(a->t, b->t, (size_t)a->n * sizeof a->t[0]); }
typedef struct {
    int on, out;                       // on: was is this room's; out: a save is being made, was stands in the block
    unsigned at;                       // the room's 8 bytes in the block
    unsigned char mask[8], was[8], live[8];
} EdyTook;
static void EdyTookPut(unsigned char *block, const EdyTook *k, const unsigned char *v)
{
    int i;
    for (i = 0; i < 8; ++i) block[k->at + i] = (unsigned char)((block[k->at + i] & ~k->mask[i]) | (v[i] & k->mask[i]));
}
static void EdyTookIn(unsigned char *block, EdyTook *k, int world, int room)  // the trial's room is about to be built: kept, then none is killed or taken
{
    static const unsigned char none[8];
    int sort, slot;
    memset(k, 0, sizeof *k);
    for (sort = NTH_ENEMY; sort <= NTH_ITEM; ++sort)
        for (slot = 1; slot <= NTH_SLOTS; ++slot) {
            unsigned off;
            unsigned char mask;
            if (!NthBit(sort, world, room, slot, &off, &mask)) return;  // (no new things in such a room)
            k->at = off & ~7u, k->mask[off & 7u] |= mask;
        }
    memcpy(k->was, block + k->at, 8);
    k->on = 1;
    EdyTookPut(block, k, none);
}
static void EdyTookBack(unsigned char *block, EdyTook *k)  // as before the trial. It stays on: the room's leftovers may set them again
{
    if (k->on) EdyTookPut(block, k, k->was), k->out = 0;
}
static void EdyTookAgain(unsigned char *block, EdyTook *k)  // the save has its copy: the bits of now again, and what was set meanwhile
{
    int i;
    if (!k->on || !k->out) return;
    for (i = 0; i < 8; ++i) k->live[i] |= block[k->at + i] & ~k->was[i];
    k->out = 0;
    EdyTookPut(block, k, k->live);
}
static void EdyTookSave(unsigned char *block, EdyTook *k)  // a save is about to copy the block
{
    if (!k->on) return;
    EdyTookAgain(block, k);  // (the save before was not finished)
    memcpy(k->live, block + k->at, 8);
    k->out = 1;
    EdyTookPut(block, k, k->was);
}

// ---------------------------------------------------------------- a room's enemies, from its script
#define EDY_OBJ_MAX 256
typedef struct { unsigned char enemy, waits, type, param; short kill; } EdyObj;
typedef struct { int stage, room, n; EdyObj o[EDY_OBJ_MAX]; } EdyRoomT;  // index = the low half of the object's id
static void EdyObjEnd(EdyRoomT *r, const PlcObj *o, unsigned kill)
{
    EdyObj *e;
    if (r->n < 1) return;
    e = &r->o[r->n - 1];
    e->enemy = o->kind == 2, e->waits = o->kind == 2 && PlcWaits(o, r->stage), e->type = (unsigned char)o->type;
    e->param = (unsigned char)(o->mode >> 12 & 15u), e->kill = (short)(kill <= 0x3FFu ? kill : 0);
}
static int EdyRoomWalk(const unsigned char *mem, unsigned start, int stage, int room, EdyRoomT *r)  // 1 = found and read to its end
{
    unsigned i, w, kill = 0;
    int in = 0, found = 0;
    PlcObj o;
    memset(r, 0, sizeof *r), memset(&o, 0, sizeof o);
    r->stage = stage, r->room = room;
    if (start < PLC_LO || start >= PLC_HI || (start & 3u)) return 0;
    for (i = (start - PLC_LO) / 4u;; i += (w >> 16) + 1u) {
        unsigned tag, num, a, d;
        if (i >= (unsigned)PLC_WORDS) return 0;
        w = PlcRead(mem, PLC_LO + 4u * i), tag = w & 0xFFFFu, num = w >> 16;
        if (w == 0xF0F0F0F0u) break;
        if (i + num >= (unsigned)PLC_WORDS) return 0;
        a = num ? PlcRead(mem, PLC_LO + 4u * i + 4u) : 0;
        d = num >= 4u ? PlcRead(mem, PLC_LO + 4u * i + 16u) : 0;
        if (tag <= 1u) {
            if (in) EdyObjEnd(r, &o, kill);
            memset(&o, 0, sizeof o), kill = 0;
            if (!tag) {
                in = (int)(a & 0x7FFFu) == room;
                if (in) found = 1, r->n = 0, memset(r->o, 0, sizeof r->o);
            } else if (in) {
                if (++r->n > EDY_OBJ_MAX) return 0;
                o.kind = (int)a;
            }
        }
        if (!in || !num) continue;
        if (tag == 7u) o.type = (int)a;
        if (tag == 10u || tag == 11u || tag == 13u || tag == 0x24u) o.mode = a;
        if ((tag == 0x19u || tag == 0x26u) && a) o.story = 1;
        if (tag == 0x29u) o.shared = 1;
        if (tag == 0x10u || tag == 0x2Au) kill = a;
        if (tag == 10u && num >= 4u) kill = d;
    }
    if (in) EdyObjEnd(r, &o, kill);
    return found;
}

// ---------------------------------------------------------------- the block (b = its first byte: the kill bits)
#define EDY_PART 0x1B84u       // kill bits, records, floor decals, stolen items, the Tremers' size; behind it Refined's own word (drops.inc)
#define EDY_REC_AT 0x80u
#define EDY_REC 0x50u
#define EDY_DECAL_AT 0x1480u
#define EDY_DECAL 0x14u
#define EDY_HELD_AT 0x1980u    // 32 x item, id of the thief
#define EDY_LOST_AT 0x1A80u    // 64 x item
enum { EDY_DOWN = 0x0B };      // a record's state: down
static unsigned char *EdyRec(unsigned char *b, int i) { return b + EDY_REC_AT + EDY_REC * (unsigned)i; }
static int EdyS16(const unsigned char *p) { short v; memcpy(&v, p, 2); return v; }
static unsigned EdyU32(const unsigned char *p) { unsigned v; memcpy(&v, p, 4); return v; }
static unsigned EdyRecId(const unsigned char *r) { return EdyU32(r + 0x20); }
static int EdyRecState(const unsigned char *r) { return EdyS16(r + 0x26); }
static int EdyRecHere(const unsigned char *r, const EdyRoomT *t)
{
    return EdyRecState(r) && (signed char)r[0x36] == t->stage && (signed char)r[0x37] == t->room;
}
static const EdyObj *EdyObjOf(const EdyRoomT *t, unsigned id)  // the room's own object with this id, NULL = none of its script
{
    const int n = (int)(id & 0xFFFFu);
    return (int)(id >> 24 & 0x1Fu) == t->stage && (int)(id >> 16 & 0xFFu) == t->room && n < t->n ? &t->o[n] : NULL;
}
static int EdyMay(const EdyRoomT *t, unsigned id, int type)  // 1 = the game may ask how it stands with this one
{
    const EdyObj *o = EdyObjOf(t, id);
    return (type >= 0x0B && type <= 0x0F) || (o && o->waits);
}
static unsigned char *EdyFind(unsigned char *b, unsigned id)
{
    int i;
    for (i = 0; i < 64; ++i)
        if (EdyRecState(EdyRec(b, i)) && EdyRecId(EdyRec(b, i)) == id) return EdyRec(b, i);
    return NULL;
}
static int EdyBit(int stage, int kill)  // EnemyKillBitStageBase 0x4639C0; -1 = none
{
    static const short base[9] = { 0, 0, 0x80, 0x100, 0x180, 0x300, 0x20, 0x3C0, 0x2C0 };
    const int bit = (stage >= 0 && stage <= 8 ? base[stage] : 0) + kill;
    return kill > 0 && bit < 1024 ? bit : -1;
}
static void EdyBitsBack(unsigned char *b, const unsigned char *was, const EdyRoomT *t)
{
    int i;
    for (i = 0; i < t->n; ++i) {
        const int bit = t->o[i].enemy && !t->o[i].waits ? EdyBit(t->stage, t->o[i].kill) : -1;  // (an awaited one's was never taken)
        if (bit >= 0) b[bit / 8] = (unsigned char)((b[bit / 8] & ~(1 << (bit & 7))) | (was[bit / 8] & 1 << (bit & 7)));
    }
}
// for the trial: the room as if nobody had been there. *raised = kill bits lifted; returns the records taken out
static int EdyOut(unsigned char *b, const EdyRoomT *t, int *raised)
{
    int i, n = 0;
    for (*raised = 0, i = 0; i < 64; ++i) {
        unsigned char *r = EdyRec(b, i);
        if (!EdyRecHere(r, t) || (EdyRecState(r) == EDY_DOWN && EdyMay(t, EdyRecId(r), EdyS16(r + 0x24)))) continue;
        memset(r, 0, EDY_REC), ++n;
    }
    for (i = 0; i < t->n; ++i) {
        const int bit = t->o[i].enemy && !t->o[i].waits ? EdyBit(t->stage, t->o[i].kill) : -1;
        if (bit >= 0 && b[bit / 8] & 1 << (bit & 7)) b[bit / 8] &= ~(1 << (bit & 7)), ++*raised;
    }
    return n;
}
static int EdyGift(const EdyRoomT *t, unsigned id, unsigned item)  // the game itself put this into the Gum Head's hand (GumHeadInit)
{
    static const unsigned char gift[6] = { 0, 0x19, 0x21, 0x23, 0x27, 0x29 };
    const EdyObj *o = EdyObjOf(t, id);
    return o && o->type == 7 && o->param >= 1 && o->param <= 5 && gift[o->param] == item;
}
// was = the block before EdyOut. save 1 = for a save while the trial's enemies live (they have no records then): also a record
// of another room that is gone goes back, for its enemy may stand here. Returns the records that found no place (0)
static int EdyBack(unsigned char *b, const unsigned char *was, const EdyRoomT *t, int save)
{
    unsigned char kept[64][EDY_REC];  // of this room, as the trial left them: down or up again
    unsigned came[64];
    int i, k, nCame = 0, nKept = 0, lost = 0;
    unsigned char *s0 = (unsigned char *)was;  // (read only)
    EdyBitsBack(b, was, t);
    for (i = 0; i < 64; ++i) {
        unsigned char *r = EdyRec(b, i), *s;
        if (!EdyRecHere(r, t)) continue;
        s = EdyFind(s0, EdyRecId(r));
        if (EdyMay(t, EdyRecId(r), EdyS16(r + 0x24)) && (EdyRecState(r) == EDY_DOWN || (s && EdyRecState(s) == EDY_DOWN))) memcpy(kept[nKept++], r, EDY_REC);
        else came[nCame++] = EdyRecId(r);
        memset(r, 0, EDY_REC);
    }
    for (i = 0; i < 64 + nKept; ++i) {  // the records of before, then the kept ones that had none
        const unsigned char *s = i < 64 ? EdyRec(s0, i) : kept[i - 64];
        unsigned char *r;
        if (!EdyRecState(s)) continue;
        r = EdyFind(b, EdyRecId(s));
        if (i >= 64) {
            if (r) continue;
        } else if (EdyRecHere(s, t)) {
            if (r && EdyMay(t, EdyRecId(s), EdyS16(s + 0x24)) && EdyRecState(r) == EDY_DOWN) continue;
            if (r) memset(r, 0, EDY_REC);  // (it went to another room in the trial)
            for (k = 0; k < nKept && EdyRecId(kept[k]) != EdyRecId(s); ++k) {}
            if (k < nKept) s = kept[k];    // (in its old slot)
        } else {
            for (k = 0; k < nCame && came[k] != EdyRecId(s); ++k) {}
            if (r || (k == nCame && !save)) continue;  // (the game's own)
        }
        r = EdyRec(b, i & 63);
        for (k = 0; EdyRecState(r) && k < 64; ++k) r = EdyRec(b, k);
        if (EdyRecState(r)) ++lost;
        else memcpy(r, s, EDY_REC);
    }
    for (i = 0; i < 64; ++i)  // the free ones, to the byte too
        if (!EdyRecState(EdyRec(b, i)) && !EdyRecState(EdyRec(s0, i))) memcpy(EdyRec(b, i), EdyRec(s0, i), EDY_REC);
    for (i = 0; i < 64; ++i) {  // the blood on this room's floor
        unsigned char *d = b + EDY_DECAL_AT + EDY_DECAL * (unsigned)i;
        const unsigned char *s = was + EDY_DECAL_AT + EDY_DECAL * (unsigned)i;
        if (((signed char)d[0x10] == t->stage && (signed char)d[0x11] == t->room) || ((signed char)s[0x10] == t->stage && (signed char)s[0x11] == t->room))
            memcpy(d, s, EDY_DECAL);
    }
    for (i = 0; i < 32; ++i) {  // what a thief of the trial holds
        unsigned char *h = b + EDY_HELD_AT + 8u * (unsigned)i;
        const unsigned item = EdyU32(h), id = EdyU32(h + 4);
        if (!item) continue;
        for (k = 0; k < 32 && (EdyU32(was + EDY_HELD_AT + 8u * (unsigned)k) != item || EdyU32(was + EDY_HELD_AT + 8u * (unsigned)k + 4) != id); ++k) {}
        if (k < 32) continue;
        if (!EdyGift(t, id, item)) {
            for (k = 0; k < 64 && EdyU32(b + EDY_LOST_AT + 4u * (unsigned)k); ++k) {}
            if (k == 64) continue;  // (EnemyStealTableHasRoom 0x462F50 keeps half of the list free)
            memcpy(b + EDY_LOST_AT + 4u * (unsigned)k, &item, 4);
        }
        memset(h, 0, 8);
    }
    return lost;
}
// a save while the trial runs: 1 = this living one gets no record (the one from before the trial stands in the save)
static int EdySkip(const unsigned char *was, const EdyRoomT *t, unsigned id, int type, int state)
{
    const unsigned char *s = EdyFind((unsigned char *)was, id);
    return !EdyMay(t, id, type) || (state != EDY_DOWN && !(s && EdyRecState(s) == EDY_DOWN));
}
#endif
