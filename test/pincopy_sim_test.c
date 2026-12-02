// v3.62 EN362: native test of src\pincopy_sim.h (test\build_pincopy_test.cmd). QA 21: the 2026-11-28 log's room 5:5 case is
// played through a model of Refined's store, the room loads and the pin table: v3.61's rules lose the pinned late copies
// 1E001005 / 1E001006 at the return (and stand them up again at home), v3.62's keep them pinned in 5:5 across leaving,
// a world change and a Quick Save / Quick Load (the side file's round trip). Then the verdicts, the tried set, the blob and
// the file one by one, with damaged input.
#include <stdio.h>
#include <string.h>
#include "../src/pincopy_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// ---------------------------------------------------------------- helpers: a record, a pin table
static void MakeRec(unsigned char *r, unsigned id, int type, int variant, int state, int stage, int room)
{
    short t = (short)type, s = (short)state;
    memset(r, 0, ENM_REC_SIZE);
    memcpy(r + 0x20, &id, 4), memcpy(r + 0x24, &t, 2), memcpy(r + 0x26, &s, 2);
    r[0x33] = (unsigned char)variant, r[0x36] = (unsigned char)stage, r[0x37] = (unsigned char)room;
}
static unsigned char g_pins[PCP_PINS_N * PCP_PIN_SIZE];
static void PinPut(unsigned id, int stage, int room)
{
    int i;
    for (i = 0; i < PCP_PINS_N; ++i) {
        unsigned char *p = g_pins + i * PCP_PIN_SIZE;
        if (PcpRd32(p + 4) == 0) {
            memcpy(p, &stage, 4), memcpy(p + 4, &room, 4), memcpy(p + 0x30, &id, 4);
            return;
        }
    }
}
static void PinPull(unsigned id)
{
    int i;
    for (i = 0; i < PCP_PINS_N; ++i)
        if (PcpRdU(g_pins + i * PCP_PIN_SIZE + 0x30) == id) memset(g_pins + i * PCP_PIN_SIZE, 0, PCP_PIN_SIZE);
}

// ---------------------------------------------------------------- the model (enemies.inc's store and room loads)
static EnmSnapStore g_st;
static PcpTried g_tried;
// a live copy in the room (the game's task list): cid -> made
static unsigned g_live[32];
static int g_liveN;
static int Live(unsigned cid)
{
    int i;
    for (i = 0; i < g_liveN; ++i)
        if (g_live[i] == cid) return 1;
    return 0;
}
// leaving a room: every live ghost copy writes its record; the purge puts it into the store (EnmCopyRecordGone)
static void LeaveRoom(int stage, int room, const int *pinnedState)
{
    int i;
    for (i = 0; i < g_liveN; ++i) {
        unsigned char r[ENM_REC_SIZE];
        MakeRec(r, g_live[i], 0x0D, 1, pinnedState[i], stage, room);
        EnmSnapPut(&g_st, EnmCopyKey(stage, 0, g_live[i]), room, 0.0f, r);
    }
    g_liveN = 0;
}
// EnmMakeOneC for copy cid of an original standing in `room` (on = v3.62); 1 = made (back from the store or fresh)
static int MakeOne(int on, unsigned cid, int stage, int room, int *pinnedBack)
{
    EnmSnap *e = EnmSnapFind(&g_st, EnmCopyKey(stage, 0, cid));
    *pinnedBack = 0;
    if (Live(cid)) return 0;
    if (on && e) {
        const int st = PcpRecState(e->rec);
        const int there = st == 0x0B && PcpPinHeld(g_pins, cid, stage, e->room);
        if (PcpStoreVerdict(1, st, e->room, room, there) == PCP_STORE_AWAY) return 0;
        if (e->room == room) PcpTriedAdd(&g_tried, e->key);
    }
    if (e) {  // EnmCopyFromStore
        if (e->room != room || (PcpRecState(e->rec) == 0x0B && !PcpPinHeld(g_pins, cid, stage, room))) {
            e->used = 0;  // dropped: a fresh one
        } else {
            *pinnedBack = PcpRecState(e->rec) == 0x0B;
            e->used = 0;
        }
    }
    g_live[g_liveN++] = cid;
    return 1;
}
// the orphan pass (PcpOrphansAtLoad); returns how many were made pinned
static int Orphans(int on, int stage, int room)
{
    int i, made = 0;
    for (i = 0; i < ENM_SNAP_N; ++i) {
        EnmSnap *e = &g_st.s[i];
        int v;
        if (!e->used) continue;
        v = PcpOrphanVerdict(on, e->key, e->room, e->rec, stage, 0, room, PcpTriedHas(&g_tried, e->key), Live(PcpRecId(e->rec)), 0,
                             PcpPinHeld(g_pins, PcpRecId(e->rec), stage, room));
        if (v == PCP_OR_NOPIN) e->used = 0;
        if (v == PCP_OR_MAKE) e->used = 0, g_live[g_liveN++] = PcpRecId(e->rec), ++made;
    }
    return made;
}
// the store at a world change: v3.61 empties it; v3.62 keeps the pinned states with their pin
static void WorldChange(int on)
{
    int i;
    for (i = 0; i < ENM_SNAP_N; ++i) {
        EnmSnap *e = &g_st.s[i];
        if (!e->used) continue;
        if (!PcpKeepAtWorldChange(on, e->rec, e->key, PcpPinHeld(g_pins, PcpRecId(e->rec), PcpKeyStage(e->key), e->room))) e->used = 0;
    }
}

// The log: 1E001005 / 1E001006 = copies 1 / 2 of placement 1 of room 4 (FFFF0009, 0D v1), made beside it in room 5 (late
// copies), pinned there; 1E001007 standing. Leave 5 -> 4 -> back to 5 (FFFF0009 not let in: no late copies), then 4 again.
static void TestLogCase(int on, int *back5, int *pinnedAt4, int *afterWorld, int *afterLoad)
{
    const unsigned c5 = EnmCopyId(4, 1, 1), c6 = EnmCopyId(4, 1, 2), c7 = EnmCopyId(4, 1, 3);
    const int states[3] = { 0x0B, 0x0B, 0x0F };
    int i, pb, made4 = 0;
    EnmSnapClear(&g_st);
    memset(g_pins, 0, sizeof g_pins);
    g_liveN = 0;
    PinPut(0xFFFF0001, 5, 7);  // the game's fixed pin of room 5:7
    PinPut(c5, 5, 5), PinPut(c6, 5, 5);
    g_live[g_liveN++] = c5, g_live[g_liveN++] = c6, g_live[g_liveN++] = c7;
    LeaveRoom(5, 5, states);  // 22:05:37: their records into the store (the eviction keeps them the same way)
    // room 5:4 at 22:05:38: FFFF0009 down there (v3.61 log: "no copies: down or dead"); nothing to make. Back in 5:5 (22:05:43):
    PcpTriedReset(&g_tried);
    *back5 = Orphans(on, 5, 5);  // (no original of theirs in 5:5: only the orphan pass can make them)
    {
        int st2[3] = { 0x0B, 0x0B, 0x0B };
        LeaveRoom(5, 5, st2);  // (out again; with v3.61 nothing was live: no record)
    }
    // 22:08:39: room 5:4, FFFF0009 stands there: its three copies are asked for
    PcpTriedReset(&g_tried);
    *pinnedAt4 = 0;
    for (i = 1; i <= 3; ++i) made4 += MakeOne(on, EnmCopyId(4, 1, i), 5, 4, &pb), *pinnedAt4 += pb;
    *pinnedAt4 = made4;  // (how many were made at home: v3.62 makes only the standing 1E001007 there)
    {
        int st3[3] = { 0x0F, 0x0F, 0x0F };
        LeaveRoom(5, 4, st3);
    }
    // through the hole to Room 302 and back: a world change, then room 5:5 again
    WorldChange(on);
    PcpTriedReset(&g_tried);
    g_liveN = 0;
    *afterWorld = Orphans(on, 5, 5);
    // a Quick Save in 5:5 now, then a Quick Load: the save keeps the pinned copies (side file), the load drops the store
    {
        PcpSave sv, back;
        unsigned char blob[PCP_BLOB_MAX];
        int n, k;
        memset(&sv, 0, sizeof sv);
        sv.key.crc = 0xA26891E3u, sv.key.time = 840766, sv.key.stage = 5, sv.key.room = 5;
        for (k = 0; k < g_liveN && on; ++k) {
            PcpRec *r = &sv.r[sv.n++];
            r->key = EnmCopyKey(5, 0, g_live[k]), r->room = 5;
            MakeRec(r->rec, g_live[k], 0x0D, 1, 0x0B, 5, 5);
        }
        n = PcpPack(&sv, blob, sizeof blob);
        EnmSnapClear(&g_st);  // the load (EnmLoadWatch)
        g_liveN = 0;
        if (on && n && PcpUnpack(blob, n, &back))
            for (k = 0; k < back.n; ++k) EnmSnapPut(&g_st, back.r[k].key, back.r[k].room, 0.0f, back.r[k].rec);
        PcpTriedReset(&g_tried);
        *afterLoad = Orphans(on, 5, 5);
    }
    (void)c7;
}

static void TestVerdicts(void)
{
    unsigned char r[ENM_REC_SIZE];
    const unsigned cid = EnmCopyId(4, 1, 1), key = EnmCopyKey(5, 0, cid);
    CHECK(cid == 0x1E001005u, "copy id %08X", cid);
    CHECK(PcpStoreVerdict(1, 0x0B, 5, 4, 1) == PCP_STORE_AWAY, "pinned elsewhere with its pin: away");
    CHECK(PcpStoreVerdict(1, 0x0B, 5, 4, 0) == PCP_STORE_DROP, "pinned elsewhere, pin gone: dropped");
    CHECK(PcpStoreVerdict(0, 0x0B, 5, 4, 1) == PCP_STORE_DROP, "off: v3.61's drop");
    CHECK(PcpStoreVerdict(1, 0x0F, 5, 4, 1) == PCP_STORE_DROP, "standing elsewhere: dropped (as v3.61)");
    CHECK(PcpStoreVerdict(1, 0x0B, 4, 4, 0) == PCP_STORE_USE, "this room: the old rules");
    MakeRec(r, cid, 0x0D, 1, 0x0B, 5, 5);
    CHECK(PcpOrphanVerdict(1, key, 5, r, 5, 0, 5, 0, 0, 0, 1) == PCP_OR_MAKE, "orphan made");
    CHECK(PcpOrphanVerdict(1, key, 5, r, 5, 0, 5, 0, 0, 0, 0) == PCP_OR_NOPIN, "orphan without pin");
    CHECK(PcpOrphanVerdict(0, key, 5, r, 5, 0, 5, 0, 0, 0, 1) == PCP_OR_SKIP, "off");
    CHECK(PcpOrphanVerdict(1, key, 5, r, 5, 0, 4, 0, 0, 0, 1) == PCP_OR_SKIP, "another room");
    CHECK(PcpOrphanVerdict(1, key, 5, r, 5, 1, 5, 0, 0, 0, 1) == PCP_OR_SKIP, "another half");
    CHECK(PcpOrphanVerdict(1, key, 5, r, 6, 0, 5, 0, 0, 0, 1) == PCP_OR_SKIP, "another stage");
    CHECK(PcpOrphanVerdict(1, key, 5, r, 5, 0, 5, 1, 0, 0, 1) == PCP_OR_SKIP, "tried by its original");
    CHECK(PcpOrphanVerdict(1, key, 5, r, 5, 0, 5, 0, 1, 0, 1) == PCP_OR_SKIP, "already made");
    CHECK(PcpOrphanVerdict(1, key, 5, r, 5, 0, 5, 0, 0, 1, 1) == PCP_OR_SKIP, "the ledger's");
    CHECK(PcpOrphanVerdict(1, EnmCopyKey(5, 0, cid + 1), 5, r, 5, 0, 5, 0, 0, 0, 1) == PCP_OR_SKIP, "key and id differ");
    MakeRec(r, cid, 0x0D, 1, 0x0F, 5, 5);
    CHECK(PcpOrphanVerdict(1, key, 5, r, 5, 0, 5, 0, 0, 0, 1) == PCP_OR_SKIP, "standing: not this pass");
    MakeRec(r, cid, 0x08, 0, 0x0B, 5, 5);
    CHECK(PcpOrphanVerdict(1, key, 5, r, 5, 0, 5, 0, 0, 0, 1) == PCP_OR_SKIP, "a monster copy's 0x0B is death");
    MakeRec(r, 0xFFFF0009u, 0x0D, 1, 0x0B, 5, 5);
    CHECK(!PcpRecPinned(r, 5), "a real ghost is no copy");
    MakeRec(r, cid, 0x0D, 1, 0x0B, 5, 5);
    CHECK(PcpKeepAtWorldChange(1, r, key, 1) && !PcpKeepAtWorldChange(1, r, key, 0) && !PcpKeepAtWorldChange(0, r, key, 1),
          "world change keep");
}
static void TestTried(void)
{
    PcpTried t;
    unsigned i;
    PcpTriedReset(&t);
    CHECK(!PcpTriedHas(&t, 7), "empty");
    PcpTriedAdd(&t, 7), PcpTriedAdd(&t, 7);
    CHECK(PcpTriedHas(&t, 7) && t.n == 1, "added once");
    for (i = 0; i < PCP_TRIED_N + 5; ++i) PcpTriedAdd(&t, 100 + i);
    CHECK(t.full && PcpTriedHas(&t, 99999), "full: every key counts as tried (nothing made it cannot tell)");
    PcpTriedReset(&t);
    CHECK(!t.full && !PcpTriedHas(&t, 100), "reset");
}
static void TestPins(void)
{
    int i;
    memset(g_pins, 0, sizeof g_pins);
    CHECK(PcpPinsUsed(g_pins) == 0, "no pins");
    for (i = 0; i < 20; ++i) PinPut(EnmCopyId(4, 1, 1) + (unsigned)i * 4u, 5, 5);
    CHECK(PcpPinsUsed(g_pins) == PCP_PINS_N, "18 at most (0x543430 gives up then)");
    CHECK(PcpPinHeld(g_pins, EnmCopyId(4, 1, 1), 5, 5) && !PcpPinHeld(g_pins, EnmCopyId(4, 1, 1), 5, 4), "held here only");
    PinPull(EnmCopyId(4, 1, 1));
    CHECK(!PcpPinHeld(g_pins, EnmCopyId(4, 1, 1), 5, 5) && PcpPinsUsed(g_pins) == PCP_PINS_N - 1, "pulled");
}
static void TestBlobAndFile(void)
{
    PcpSave s, b;
    unsigned char blob[PCP_BLOB_MAX], file[PCP_FILE_HEAD + 2 * (PCP_ENTRY_HEAD + PCP_BLOB_MAX)];
    const unsigned char *bp;
    int n, i, at, pos, cnt, bn;
    unsigned stamp;
    memset(&s, 0, sizeof s);
    s.key.crc = 0x12345678u, s.key.time = 1000, s.key.stage = 5, s.key.room = 5;
    for (i = 0; i < PCP_MAX; ++i) {
        const unsigned cid = EnmCopyId(4 + i % 3, i, 1 + i % 3);
        s.r[i].key = EnmCopyKey(5, 0, cid), s.r[i].room = 5;
        MakeRec(s.r[i].rec, cid, 0x0B + i % 3, i % 2, 0x0B, 5, 5);
    }
    s.n = PCP_MAX;
    n = PcpPack(&s, blob, sizeof blob);
    CHECK(n == PCP_BLOB_MAX, "full blob %d", n);
    CHECK(PcpUnpack(blob, n, &b) && b.n == PCP_MAX && EfKeySame(&b.key, &s.key) && !memcmp(b.r, s.r, sizeof s.r), "round trip");
    CHECK(!PcpUnpack(blob, n - 1, &b), "short");
    blob[0] = 'X';
    CHECK(!PcpUnpack(blob, n, &b), "magic");
    blob[0] = 'P';
    s.r[3].rec[0x26] = 0x0F;  // (a standing record is no pinned copy)
    n = PcpPack(&s, blob, sizeof blob);
    CHECK(!PcpUnpack(blob, n, &b), "a record that is not pinned");
    s.r[3].rec[0x26] = 0x0B;
    s.r[4].key ^= 0x40000u;  // (another stage in the key)
    n = PcpPack(&s, blob, sizeof blob);
    CHECK(!PcpUnpack(blob, n, &b), "a record of another stage");
    s.r[4].key ^= 0x40000u;
    s.n = PCP_MAX + 1;
    CHECK(PcpPack(&s, blob, sizeof blob) == 0, "more than 18 refused");
    s.n = 2;
    CHECK(PcpPack(&s, blob, 10) == 0, "no room");
    n = PcpPack(&s, blob, sizeof blob);
    at = PcpFilePutHead(file, 2);
    at += PcpFilePutEntry(file + at, blob, n, 7);
    at += PcpFilePutEntry(file + at, blob, n, 9);
    CHECK(PcpFileHeadOk(file, at, &cnt) && cnt == 2, "head");
    pos = PCP_FILE_HEAD;
    CHECK(PcpFileNext(file, at, &pos, &bp, &bn, &stamp) == 1 && bn == n && stamp == 7 && PcpUnpack(bp, bn, &b) && b.n == 2, "entry 1");
    CHECK(PcpFileNext(file, at, &pos, &bp, &bn, &stamp) == 1 && stamp == 9, "entry 2");
    CHECK(PcpFileNext(file, at, &pos, &bp, &bn, &stamp) == 0, "the end");
    file[PCP_FILE_HEAD + PCP_ENTRY_HEAD + 30] ^= 1;  // (a bit flipped in entry 1: its CRC)
    pos = PCP_FILE_HEAD;
    CHECK(PcpFileNext(file, at, &pos, &bp, &bn, &stamp) == -1, "damaged entry");
    CHECK(!PcpFileHeadOk(file, 5, &cnt), "short file");
    cnt = PCP_STORE_N + 1;
    memcpy(file + 8, &cnt, 4);
    CHECK(!PcpFileHeadOk(file, at, &cnt), "too many entries");
}

// ---------------------------------------------------------------- v3.64 CP364 (QA 19): the 08:52 Quick Save / Quick Load
// LOGCHECK_v362 5.1: seven copies of room 5:4 followed you into 5:5 (the copies' ledger: each with the record it came in
// with, state 0F); five of them were pinned there by Swords (1E00100E, 0B, 06, 07, 0A), 1E001005 / 09 stood. The Quick
// Save kept the five pinned records in the pin store's side file and the seven ledger entries in the follow file. The
// Quick Load: the pin store's records go back into the store (PcpRestoreAtLoad), the ledger's entries back into the
// ledger (EfRestoreAtLoad), then EnmReplayCopyWanderers makes each from its ledger record: pinned only from a state 0B.
static EnmCwLedger g_cw;
static void TestLedgerAtLoad(int on, int pullOne, int *pinned, int *standing, int *noPin)
{
    static const unsigned ids[7] = { 0x1E001006u, 0x1E001007u, 0x1E001005u, 0x1E001009u, 0x1E00100Au, 0x1E00100Eu, 0x1E00100Bu };
    static const int types[7] = { 0x0D, 0x0D, 0x0D, 0x0C, 0x0C, 0x0D, 0x0C }, variants[7] = { 1, 1, 1, 0, 0, 1, 0 };
    static const int isPinned[7] = { 1, 1, 0, 0, 1, 1, 1 };
    const int stage = 5, room = 5;
    PcpSave sv, back;
    unsigned char blob[PCP_BLOB_MAX];
    int i, n;
    memset(g_pins, 0, sizeof g_pins);
    EnmSnapClear(&g_st);
    EnmCwClear(&g_cw);
    memset(&sv, 0, sizeof sv);
    for (i = 0; i < 7; ++i) {
        unsigned char r[ENM_REC_SIZE];
        const unsigned key = EnmCopyKey(stage, 0, ids[i]);
        MakeRec(r, ids[i], types[i], variants[i], 0x0F, stage, room);  // (the ledger: the record it came in with)
        EnmCwPut(&g_cw, key, ids[i], room, types[i], variants[i], r);
        if (!isPinned[i]) continue;
        PinPut(ids[i], stage, room);
        sv.r[sv.n].key = key, sv.r[sv.n].room = room;
        MakeRec(sv.r[sv.n].rec, ids[i], types[i], variants[i], 0x0B, stage, room);  // (the type's writer at the save: pinned)
        ++sv.n;
    }
    sv.key.stage = stage, sv.key.room = room, sv.key.crc = 0xCD57244Bu, sv.key.time = 876822u;
    n = PcpPack(&sv, blob, sizeof blob);
    CHECK(n > 0 && PcpUnpack(blob, n, &back) && back.n == 5, "CP364: the save's 5 pinned copies round-trip (%d)", back.n);
    if (pullOne) PinPull(0x1E00100Bu);  // (a load of a save whose Sword for 1E00100B is gone: no pin in the loaded game)
    for (i = 0; i < back.n; ++i) EnmSnapPut(&g_st, back.r[i].key, back.r[i].room, 0.0f, back.r[i].rec);  // PcpRestoreAtLoad
    *pinned = *standing = *noPin = 0;
    for (i = 0; i < ENM_CW_N; ++i) {  // EfRestoreAtLoad's ledger loop (+ CP364), then EnmReplayCopyWanderers
        EnmCw *c = &g_cw.e[i];
        EnmSnap *e;
        int st, gcm, v;
        if (!c->used) continue;
        e = EnmSnapFind(&g_st, c->key);
        v = e ? PcpLedgerPinVerdict(on, c->key, c->cid, c->type, c->room, c->rec, 1, e->key, e->room, e->rec,
                                    PcpPinHeld(g_pins, c->cid, stage, c->room))
              : PCP_LP_NONE;
        if (v == PCP_LP_TAKE) memcpy(c->rec, e->rec, ENM_REC_SIZE);
        if (v == PCP_LP_NOPIN) ++*noPin;
        st = PcpRecState(c->rec);
        if (st == 0x0B && !PcpPinHeld(g_pins, c->cid, stage, room)) {  // (its Sword pin is gone: home)
            ++*standing;
            continue;
        }
        gcm = EnmPinCopyMake(EnmGhostCopyMake(0, 0, st, 0.0f), st, 1, st == 0x0B);  // (room 5's rule keeps ghosts out)
        if (gcm == ENM_GCM_RECORD && st == 0x0B) ++*pinned;
        else if (gcm == ENM_GCM_FRESH) ++*standing;
    }
}
static void TestLedgerVerdicts(void)
{
    unsigned char cw[ENM_REC_SIZE], sn[ENM_REC_SIZE];
    const unsigned cid = 0x1E00100Eu, key = EnmCopyKey(5, 0, cid);
    MakeRec(cw, cid, 0x0D, 1, 0x0F, 5, 5);
    MakeRec(sn, cid, 0x0D, 1, 0x0B, 5, 5);
    CHECK(PcpLedgerPinVerdict(1, key, cid, 0x0D, 5, cw, 1, key, 5, sn, 1) == PCP_LP_TAKE, "CP364: pinned there, its pin held: take");
    CHECK(PcpLedgerPinVerdict(1, key, cid, 0x0D, 5, cw, 1, key, 5, sn, 0) == PCP_LP_NOPIN, "CP364: its pin gone: no");
    CHECK(PcpLedgerPinVerdict(0, key, cid, 0x0D, 5, cw, 1, key, 5, sn, 1) == PCP_LP_NONE, "CP364: PinnedCopiesLoad=0: v3.63.3");
    CHECK(PcpLedgerPinVerdict(1, key, cid, 0x0D, 5, cw, 0, key, 5, sn, 1) == PCP_LP_NONE, "CP364: no store entry");
    CHECK(PcpLedgerPinVerdict(1, key, cid, 0x0D, 4, cw, 1, key, 5, sn, 1) == PCP_LP_NONE, "CP364: the ledger has it in another room");
    CHECK(PcpLedgerPinVerdict(1, key, cid, 0x0D, 5, cw, 1, key + 1, 5, sn, 1) == PCP_LP_NONE, "CP364: another copy's key");
    CHECK(PcpLedgerPinVerdict(1, key, cid + 1, 0x0D, 5, cw, 1, key, 5, sn, 1) == PCP_LP_NONE, "CP364: another copy's record");
    CHECK(PcpLedgerPinVerdict(1, key, cid, 0x0C, 5, cw, 1, key, 5, sn, 1) == PCP_LP_NONE, "CP364: another type (a retyped copy)");
    CHECK(PcpLedgerPinVerdict(1, key, cid, 0x0D, 0, cw, 1, key, 0, sn, 1) == PCP_LP_NONE, "CP364: on its way (room 0)");
    CHECK(PcpLedgerPinVerdict(1, key, cid, 0x0D, 5, sn, 1, key, 5, sn, 1) == PCP_LP_NONE, "CP364: the ledger has it pinned already");
    MakeRec(sn, cid, 0x0D, 1, 0x0A, 5, 5);
    CHECK(PcpLedgerPinVerdict(1, key, cid, 0x0D, 5, cw, 1, key, 5, sn, 1) == PCP_LP_NONE, "CP364: the store has it down, not pinned");
    MakeRec(sn, cid, 0x0D, 1, 0x0B, 4, 5);
    CHECK(PcpLedgerPinVerdict(1, key, cid, 0x0D, 5, cw, 1, key, 5, sn, 1) == PCP_LP_NONE, "CP364: a record of another stage");
    CHECK(PcpLedgerPinVerdict(1, key, cid, 0x0D, 5, NULL, 1, key, 5, NULL, 1) == PCP_LP_NONE, "CP364: no records");
    // the 64 records (PcpPinWaitsForRecord)
    CHECK(PcpPinWaitsForRecord(1, ENM_GCM_RECORD, 0x0B, 0), "CP364: pinned, no free record: not now");
    CHECK(!PcpPinWaitsForRecord(1, ENM_GCM_RECORD, 0x0B, 1), "CP364: pinned, a free record: made");
    CHECK(!PcpPinWaitsForRecord(1, ENM_GCM_FRESH, 0x0F, 0), "CP364: a fresh standing copy needs no record");
    CHECK(!PcpPinWaitsForRecord(1, ENM_GCM_RECORD, 0x0F, 0), "CP364: a standing record: v3.63.3's rule (fresh when none)");
    CHECK(!PcpPinWaitsForRecord(0, ENM_GCM_RECORD, 0x0B, 0), "CP364: PinnedCopiesLoad=0: v3.63.3");
}

int main(void)
{
    int back5, home4, world, load;
    TestVerdicts();
    TestTried();
    TestPins();
    TestBlobAndFile();
    TestLogCase(0, &back5, &home4, &world, &load);
    printf("v3.61 rules: back in 5:5 pinned %d of 2; made at home 5:4 %d of 3; after a world change %d; after a Quick Load %d\n",
           back5, home4, world, load);
    CHECK(back5 == 0 && home4 == 3, "v3.61 reproduces the log (lost at the return, standing again at home)");
    TestLogCase(1, &back5, &home4, &world, &load);
    printf("v3.62 rules: back in 5:5 pinned %d of 2; made at home 5:4 %d of 3; after a world change %d; after a Quick Load %d\n",
           back5, home4, world, load);
    CHECK(back5 == 2, "both pinned late copies made pinned again in 5:5");
    CHECK(home4 == 1, "at home only the standing 1E001007 is made (the pinned two stay in 5:5)");
    CHECK(world == 2, "a world change keeps them pinned");
    CHECK(load == 2, "a Quick Load of a save made with them keeps them pinned");
    {   // v3.64 CP364 (QA 19)
        int p, sd, np;
        TestLedgerVerdicts();
        TestLedgerAtLoad(0, 0, &p, &sd, &np);
        printf("v3.63.3 rules: the 08:52 Quick Load: %d of 7 ledger copies pinned, %d standing\n", p, sd);
        CHECK(p == 0 && sd == 7, "CP364: v3.63.3 reproduces the log (all seven standing: 'put back 5', '0 made pinned')");
        TestLedgerAtLoad(1, 0, &p, &sd, &np);
        printf("v3.64 rules: the 08:52 Quick Load: %d of 7 ledger copies pinned, %d standing\n", p, sd);
        CHECK(p == 5 && sd == 2 && np == 0, "CP364: the five pinned come back pinned, 1E001005 / 09 standing");
        TestLedgerAtLoad(1, 1, &p, &sd, &np);
        CHECK(p == 4 && sd == 3 && np == 1, "CP364: a pin not in the loaded game: that copy stands (said), the four stay pinned");
    }
    printf("%s: %d checks, %d failed\n", g_fail ? "FAIL" : "PASS", g_n, g_fail);
    return g_fail != 0;
}
