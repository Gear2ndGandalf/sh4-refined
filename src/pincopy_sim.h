// v3.62 EN362 (staging/v362_feedback/w8_enemies/PLAN.md; the user's v3.61 QA 21: "Some of them despawn, but I had the enemies
// turned up to x4 so I do not expect the game to keep it all saved. If it is possible to do so that would be nice!"): the
// pure rules that keep Sword-pinned ghost copies pinned. Included by enemies.inc (after enemies_sim.h and pursuit_sim.h);
// native test: test/pincopy_sim_test.c (test/build_pincopy_test.cmd).
//
// What the 2026-11-28 log showed (22:02 - 22:08, room 5:5, Enemy Copies x4): 1E001005 and 1E001006 (and most likely
// 1E001007), copies of the old man's ghost FFFF0009 (0D v1, placement room 4 object 1) made beside it in room 5:5 after the
// room load ("late copies"), were pinned there with Swords. Their records went into Refined's store with room 5
// (22:05:37.946, state 0B). At the return to 5:5 (22:05:43) nothing made them: Enemy Copies makes a copy only beside its
// original at the room load, and FFFF0009 lay in room 5:5 as a follower the room rule keeps out (not pinned: not let in).
// Their Swords stood alone (the stack count rose twice by 22:06:20 and the pin count fell 7 -> 5 by the 22:07:27 Quick
// Save: most likely two lone Swords pulled out). At 22:08:39 room 5:4 made 1E001005 / 06 / 07 again standing beside
// FFFF0009: EnmCopyFromStore dropped their pinned states for the room (5 is not 4). The copies that followed you
// (1E001009 / 1E00100A, the copies' ledger) stayed pinned through every visit and the Quick Load: their path was right.
// The fix (enemies.inc): (1) a pinned kept state in another room is kept, and the copy is not made at home
// (PcpStoreVerdict: PCP_STORE_AWAY); (2) after the room's copies, every pinned kept state of THIS room whose copy was not
// made is made pinned from it (the orphan pass: PcpOrphanVerdict); (3) leaving the world keeps pinned states whose Sword's
// pin is still in the game's table (PcpKeepAtWorldChange; the game's own pinned ghosts stay pinned across worlds too); (4)
// a save keeps the pinned copies' states in save\SH4Refined_pins.dat (keyed as the followers' side file: the CRC of the
// save's enemy block, its game time, stage and room), and its load puts them back into the store (the blob below).
// Copies are never in the game's saves (0x465438); the Swords' pins are (gPlayerPins 0x10A4A60, 0x542CF0 / 0x542D10).
#ifndef PINCOPY_SIM_H
#define PINCOPY_SIM_H
#include <string.h>
#include "enemies_sim.h"
#include "pursuit_sim.h"

// ---------------------------------------------------------------- the game's pin table and a record's fields
// gPlayerPins 0x10A4A60: 18 x 0x40 (+0 stage, +4 room, 0 = free, +0x30 id); 0x543430 adds a pin in the first entry whose
// room is 0 and gives up (no pin, no Sword in the room) when all 18 are in use: no more copies can lie pinned than that
#define PCP_PINS_N 18
#define PCP_PIN_SIZE 0x40
#define PCP_MAX PCP_PINS_N
static int PcpRd32(const unsigned char *p) { int v; memcpy(&v, p, 4); return v; }
static unsigned PcpRdU(const unsigned char *p) { unsigned v; memcpy(&v, p, 4); return v; }
static int PcpRd16(const unsigned char *p) { short v; memcpy(&v, p, 2); return v; }
static int PcpPinsUsed(const unsigned char *pins)
{
    int i, n = 0;
    for (i = 0; i < PCP_PINS_N; ++i) n += PcpRd32(pins + i * PCP_PIN_SIZE + 4) != 0;
    return n;
}
static int PcpPinHeld(const unsigned char *pins, unsigned id, int stage, int room)  // = enemies.inc EnmPinHeld
{
    int i;
    for (i = 0; i < PCP_PINS_N; ++i) {
        const unsigned char *p = pins + i * PCP_PIN_SIZE;
        if (PcpRdU(p + 0x30) == id && PcpRd32(p) == stage && PcpRd32(p + 4) == room) return 1;
    }
    return 0;
}
// a record (0x50 bytes): +0x20 id, +0x24 type (short), +0x26 state (short), +0x33 variant, +0x36 stage, +0x37 room
static unsigned PcpRecId(const unsigned char *r) { return PcpRdU(r + 0x20); }
static int PcpRecType(const unsigned char *r) { return PcpRd16(r + 0x24); }
static int PcpRecState(const unsigned char *r) { return PcpRd16(r + 0x26); }
static int PcpRecStage(const unsigned char *r) { return (signed char)r[0x36]; }
static int PcpRecRoom(const unsigned char *r) { return (signed char)r[0x37]; }
// a pinned ghost copy's record of `stage`: state 0x0B (a ghost's 0x0B is the Sword's pin, never death), a ghost type, a copy id
static int PcpRecPinned(const unsigned char *r, int stage)
{
    return PcpRecState(r) == 0x0B && EnmGhostType(PcpRecType(r)) && EnmIsCopyId(PcpRecId(r)) && PcpRecStage(r) == stage;
}
static int PcpKeyStage(unsigned key) { return (int)(key >> 17 & 0x1F); }  // EnmCopyKey's parts
static int PcpKeyHalf(unsigned key) { return (int)(key >> 16 & 1); }

// ---------------------------------------------------------------- (1) the store at a copy's make (EnmCopyFromStore)
// the kept state of copy cid is asked for in `room` (its original's room load, or a late copy beside it): PCP_STORE_AWAY =
// it lies pinned in another room with its Sword's pin there: kept, and the copy is not made here (it is made there);
// PCP_STORE_USE = this room's (the old rules go on); PCP_STORE_DROP = another room's and not pinned: v3.61's drop (a fresh one)
enum { PCP_STORE_USE, PCP_STORE_DROP, PCP_STORE_AWAY };
static int PcpStoreVerdict(int on, int recState, int snapRoom, int room, int pinHeldThere)
{
    if (snapRoom == room) return PCP_STORE_USE;
    if (on && recState == 0x0B && pinHeldThere) return PCP_STORE_AWAY;
    return PCP_STORE_DROP;
}

// ---------------------------------------------------------------- (2) the orphan pass (after the room's copies)
// A pinned kept state of this room (its key's stage and half, its room) whose copy was not made by its original's room
// load or by the copies' ledger: PCP_OR_MAKE = make it pinned from its record; PCP_OR_NOPIN = its Sword's pin is gone (pulled
// out, or a load of a save without it): dropped, it comes back fresh at home; PCP_OR_SKIP = not one of this pass (another
// room / stage / half, not pinned, already made, tried by its original's room load, or the ledger's)
enum { PCP_OR_SKIP, PCP_OR_MAKE, PCP_OR_NOPIN };
static int PcpOrphanVerdict(int on, unsigned key, int snapRoom, const unsigned char *rec, int stage, int half, int room, int tried,
                           int exists, int ledger, int pinHeld)
{
    if (!on || PcpKeyStage(key) != stage || PcpKeyHalf(key) != half || snapRoom != room) return PCP_OR_SKIP;
    if (!PcpRecPinned(rec, stage) || (PcpRecId(rec) & 0xFFFFu) != (key & 0xFFFFu)) return PCP_OR_SKIP;
    if (tried || exists || ledger) return PCP_OR_SKIP;
    return pinHeld ? PCP_OR_MAKE : PCP_OR_NOPIN;
}
// the copies whose kept state the room load's own copies looked at (EnmMakeOneC): the orphan pass leaves them alone
#define PCP_TRIED_N 128  // 40 originals x 3 copies
typedef struct { unsigned key[PCP_TRIED_N]; int n, full; } PcpTried;
static void PcpTriedReset(PcpTried *t) { t->n = 0, t->full = 0; }
static void PcpTriedAdd(PcpTried *t, unsigned key)
{
    int i;
    for (i = 0; i < t->n; ++i)
        if (t->key[i] == key) return;
    if (t->n < PCP_TRIED_N) t->key[t->n++] = key;
    else t->full = 1;
}
static int PcpTriedHas(const PcpTried *t, unsigned key)
{
    int i;
    if (t->full) return 1;  // (full: the pass makes nothing it cannot tell apart; never with the stock 40 originals)
    for (i = 0; i < t->n; ++i)
        if (t->key[i] == key) return 1;
    return 0;
}

// ---------------------------------------------------------------- (3) leaving the world
// v3.31 - v3.61 emptied the store at a world change ("ghost copies start afresh"). A pinned copy's state stays while its
// Sword's pin is in the game's table (pins are never emptied by a world change: the game's own pinned ghosts stay pinned)
static int PcpKeepAtWorldChange(int on, const unsigned char *rec, unsigned key, int pinHeld)
{
    return on && PcpRecPinned(rec, PcpKeyStage(key)) && pinHeld;
}

// ---------------------------------------------------------------- (4) the side file save\SH4Refined_pins.dat
// One entry per save that held pinned copies: "PCS1", the key (pursuit_sim.h EfKey: 16 bytes), n, then n x (the copy's
// store key, its room, its record). The file: "SH4RPIN1", the entry count, then each entry as its length, its CRC-32 and
// stamp, the blob. A damaged entry ends the read (the rest is dropped).
typedef struct { unsigned key; int room; unsigned char rec[ENM_REC_SIZE]; } PcpRec;
typedef struct { EfKey key; int n; PcpRec r[PCP_MAX]; } PcpSave;
#define PCP_REC_BYTES (8 + ENM_REC_SIZE)
#define PCP_BLOB_HEAD (4 + 16 + 4)
#define PCP_BLOB_MAX (PCP_BLOB_HEAD + PCP_MAX * PCP_REC_BYTES)
#define PCP_FILE_MAGIC "SH4RPIN1"
#define PCP_FILE_HEAD 12
#define PCP_ENTRY_HEAD 12
#define PCP_STORE_N 64
// one kept record is sound: a pinned ghost copy of its key's stage, in a room of the copy ids, its id the key's
static int PcpRecOk(const PcpRec *r)
{
    const int stage = PcpKeyStage(r->key);
    return stage >= 2 && stage <= 8 && r->room > 0 && r->room < ENM_COPY_ROOMS && PcpRecPinned(r->rec, stage) &&
           PcpRecRoom(r->rec) == r->room && (PcpRecId(r->rec) & 0xFFFFu) == (r->key & 0xFFFFu);
}
static int PcpPack(const PcpSave *s, unsigned char *out, int cap)
{
    int at = 0, i;
    if (!s || s->n < 0 || s->n > PCP_MAX || cap < PCP_BLOB_HEAD + s->n * PCP_REC_BYTES) return 0;
    memcpy(out, "PCS1", 4), at = 4;
    memcpy(out + at, &s->key, 16), at += 16;
    memcpy(out + at, &s->n, 4), at += 4;
    for (i = 0; i < s->n; ++i) {
        memcpy(out + at, &s->r[i].key, 4), memcpy(out + at + 4, &s->r[i].room, 4);
        memcpy(out + at + 8, s->r[i].rec, ENM_REC_SIZE);
        at += PCP_REC_BYTES;
    }
    return at;
}
// 1 = a sound entry (every record PcpRecOk); 0 = not one (s is left in an undefined state)
static int PcpUnpack(const unsigned char *in, int n, PcpSave *s)
{
    int at = PCP_BLOB_HEAD, i;
    if (!in || !s || n < PCP_BLOB_HEAD || n > PCP_BLOB_MAX || memcmp(in, "PCS1", 4)) return 0;
    memcpy(&s->key, in + 4, 16);
    memcpy(&s->n, in + 20, 4);
    if (s->n < 0 || s->n > PCP_MAX || n != PCP_BLOB_HEAD + s->n * PCP_REC_BYTES) return 0;
    for (i = 0; i < s->n; ++i, at += PCP_REC_BYTES) {
        memcpy(&s->r[i].key, in + at, 4), memcpy(&s->r[i].room, in + at + 4, 4);
        memcpy(s->r[i].rec, in + at + 8, ENM_REC_SIZE);
        if (!PcpRecOk(&s->r[i]) || PcpKeyStage(s->r[i].key) != s->key.stage) return 0;
    }
    return 1;
}
static int PcpFilePutHead(unsigned char *out, int count)
{
    memcpy(out, PCP_FILE_MAGIC, 8);
    memcpy(out + 8, &count, 4);
    return PCP_FILE_HEAD;
}
static int PcpFilePutEntry(unsigned char *out, const unsigned char *blob, int n, unsigned stamp)
{
    const unsigned crc = EfCrc32(blob, (unsigned)n, 0);
    memcpy(out, &n, 4), memcpy(out + 4, &crc, 4), memcpy(out + 8, &stamp, 4);
    memcpy(out + PCP_ENTRY_HEAD, blob, (size_t)n);
    return PCP_ENTRY_HEAD + n;
}
static int PcpFileHeadOk(const unsigned char *buf, int size, int *count)
{
    int c;
    if (!buf || size < PCP_FILE_HEAD || memcmp(buf, PCP_FILE_MAGIC, 8)) return 0;
    memcpy(&c, buf + 8, 4);
    if (c < 0 || c > PCP_STORE_N) return 0;
    *count = c;
    return 1;
}
// the entry at *pos: 1 = one (*blob, *n, *stamp; *pos moves on), 0 = the end, -1 = damaged
static int PcpFileNext(const unsigned char *buf, int size, int *pos, const unsigned char **blob, int *n, unsigned *stamp)
{
    int len;
    unsigned crc;
    if (*pos == size) return 0;
    if (*pos < PCP_FILE_HEAD || *pos > size || size - *pos < PCP_ENTRY_HEAD) return -1;
    memcpy(&len, buf + *pos, 4), memcpy(&crc, buf + *pos + 4, 4), memcpy(stamp, buf + *pos + 8, 4);
    if (len < PCP_BLOB_HEAD || len > PCP_BLOB_MAX || len > size - *pos - PCP_ENTRY_HEAD) return -1;
    if (EfCrc32(buf + *pos + PCP_ENTRY_HEAD, (unsigned)len, 0) != crc) return -1;
    *blob = buf + *pos + PCP_ENTRY_HEAD;
    *n = len;
    *pos += PCP_ENTRY_HEAD + len;
    return 1;
}

// ---------------------------------------------------------------- (5) v3.64 CP364: a copy that followed you, pinned at a save
// The user's v3.63 QA 19 (LOGCHECK_v362 5.1, 08:52): five copies of room 5:4 that had followed you into 5:5 (the copies'
// ledger) lay pinned there by Swords when you Quick Saved in 5:5. The pin store kept their pinned records (5 of 5) and the
// load put them back into the store, but the follow restore rebuilt all seven ledger copies from the ledger's own record,
// which is the one each copy came in with (state 0F: the ledger takes a new record only when the copy leaves a room,
// EnmCopyRecordSeen; the follow save keeps no pinned copy's place, EcGhostPlaceOk): they stood up and walked, and the
// orphan pass left them alone (made already). Now the restore lays the pin store's pinned record of the same copy and room
// on its ledger entry (PCP_LP_TAKE): EnmReplayCopyWanderers then makes it pinned (v3.60's EnmPinCopyMake). A pinned record
// whose Sword's pin is not in the loaded game is left out (PCP_LP_NOPIN: it comes back standing, as the game's own ghosts).
// [Gameplay] PinnedCopiesLoad=0 (hidden) = v3.63.3.
enum { PCP_LP_NONE, PCP_LP_TAKE, PCP_LP_NOPIN };
static int PcpLedgerPinVerdict(int on, unsigned cwKey, unsigned cid, int cwType, int cwRoom, const unsigned char *cwRec, int snapUsed,
                               unsigned snapKey, int snapRoom, const unsigned char *snapRec, int pinHeld)
{
    const int stage = PcpKeyStage(cwKey);
    if (!on || !snapUsed || !cwRec || !snapRec || snapKey != cwKey || snapRoom != cwRoom || cwRoom <= 0) return PCP_LP_NONE;
    if (!PcpRecPinned(snapRec, stage) || PcpRecId(snapRec) != cid || PcpRecType(snapRec) != cwType) return PCP_LP_NONE;
    if (PcpRecState(cwRec) == 0x0B) return PCP_LP_NONE;  // (the ledger has it pinned already: it left that room pinned)
    return pinHeld ? PCP_LP_TAKE : PCP_LP_NOPIN;
}
// A pinned copy is made from its record (the type's restore, gate 4) only while the game's table has a free record slot
// for it (EnmCopyReplay; the record is deleted again at once). With all 64 in use v3.60 - v3.63.3 made it standing at full
// HP beside its Sword; now it is not made this visit (the user: "make them disappear only when the 64 enemy limit is
// reached"), logged, and stays in the ledger with its Sword for a later visit. 1 = not now
static int PcpPinWaitsForRecord(int on, int gcm, int state, int freeRec)
{
    return on && gcm == ENM_GCM_RECORD && state == 0x0B && !freeRec;
}
#endif
