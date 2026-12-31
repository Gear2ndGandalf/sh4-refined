// ================================================================ v3.62 EN362: Sword-pinned ghost copies stay pinned (QA 21)
// Plan: staging/v362_feedback/w8_enemies/PLAN.md. The pure rules and the log's case: pincopy_sim.h (test/pincopy_sim_test.c).
// Included at the end of enemies.inc, after enmfollow.inc (its save key EfKeyOf and the same two save sites). GOG v7 VAs,
// checked against the stock exe (SH4Decomp orig/sh4.exe, md5 15a85581).
//
// Before v3.62 a pinned ghost copy (its record's state 0x0B, its Sword's pin in gPlayerPins 0x10A4A60) came back pinned only
// when its own original stood in its own room at the room load (EnmMakeCopies), or when it had followed you (the copies'
// ledger). Every other one was lost while its Sword stayed: a copy made beside a victim that came into another room (late
// copies), a copy whose original was away from home, every pinned copy at a world change (the store was emptied), and
// every pinned copy away from the room you saved in at a load (the store is dropped at a load; copies are never in saves).
// Now, with [Gameplay] PinnedCopiesStay=1 (hidden, default; 0 = v3.61):
//  - home room (EnmMakeOneC): a copy whose kept state lies pinned in another room, its Sword's pin there, is not made here;
//  - the orphan pass (PcpOrphansAtLoad, after the room's copies): every pinned kept state of this room whose copy nobody
//    made is made pinned from its record (its files loaded first; the pin gate EnmGatePin lets it in, gate 4 = the type's
//    restore lays it pinned as it was); one that does not fit now (files, the room's limits, the bone budget, no free
//    record slot) is kept for a later visit; one whose pin is gone is dropped (it comes back fresh at home);
//  - a world change keeps the pinned kept states whose pin is still in the game's table (PcpWorldChangeKeep);
//  - a save (0x4FC1A4, after the followers' snapshot) keeps the pinned copies of this stage (the live ones in this room
//    through the type's own record writer 0x4638E0, the others from the store) in save\SH4Refined_pins.dat under the
//    save's key; its load (0x4FC6ED) stages them and the next room load of that stage puts them into the store.
// Every copy that stays lost says why in one line (bounded): its pin gone (and whether the game's 18 pins were all in use),
// its kept state another type, the store full, the side file's limits.
static int g_pcpWriterOk;                    // 0x4638E0 and the ghost types' writers are the stock ones (PcpInstall)
static LONG g_pcpQuota, g_pcpQuotaV;          // the per-copy lines (bounded)
static int g_pcpMade, g_pcpKept, g_pcpDropped, g_pcpWorldKept, g_pcpWorldDropped;  // the session (the end line; g_pcpAway: enemies.inc)
static int g_pcpSaves, g_pcpSavedRecs, g_pcpSaveMiss, g_pcpLoads, g_pcpLoadRecs, g_pcpLoadNone;
// the side file (game thread only)
typedef struct { EfKey key; unsigned stamp; int n, used; unsigned char *blob; } PcpSlot;
static PcpSlot g_pcpStore[PCP_STORE_N];
static unsigned g_pcpStamp;
static int g_pcpFileRead, g_pcpWriteFails, g_pcpFault;
static char g_pcpPath[MAX_PATH], g_pcpTmp[MAX_PATH];
static PcpSave g_pcpPend;                     // a load's pinned copies, waiting for that stage's room load
static int g_pcpPendOn, g_pcpPendTries;

static const char *PcpNoPinWhy(void)
{
    return PcpPinsUsed(ENM_PINS) >= PCP_PINS_N ? "its Sword's pin is not in the game's table: all 18 pins are in use (the game "
                                               "placed no pin for it)"
                                             : "its Sword's pin is gone (pulled out, or a load of a save without it)";
}
// one line for a pinned copy that is not kept (bounded)
static void PcpDropSay(unsigned cid, int type, int variant, int stage, int room, const char *why)
{
    ++g_pcpDropped;
    if (LogQuota(&g_pcpQuota, 300))
        Log("enemies: pinned copies: ghost copy %08X (type %02X v%d) in room %d:%d is not kept pinned: %s; it comes back standing in "
            "its own room %d", cid, type, variant, stage, room, why, EnmCopyRoomOf(cid));
}

// ---------------------------------------------------------------- a world change (EnmWrap; the store had something)
static int PcpWorldChangeKeep(void)
{
    int i, kept = 0, dropped = 0, pinned = 0;
    for (i = 0; i < ENM_SNAP_N; ++i) {
        EnmSnap *e = &g_enmSnap.s[i];
        const int ks = PcpKeyStage(e->key);
        const unsigned cid = PcpRecId(e->rec);
        if (!e->used) continue;
        if (PcpRecPinned(e->rec, ks)) ++pinned;
        if (PcpKeepAtWorldChange(g_pcpOn, e->rec, e->key, PcpRecPinned(e->rec, ks) && EnmPinHeld(cid, ks, e->room))) {
            ++kept;
            continue;
        }
        if (g_pcpOn && PcpRecPinned(e->rec, ks))
            PcpDropSay(cid, PcpRecType(e->rec), (signed char)e->rec[0x33], ks, e->room, PcpNoPinWhy());
        e->used = 0, ++dropped;
    }
    g_pcpWorldKept += kept, g_pcpWorldDropped += dropped;
    if (pinned || kept)
        Log("enemies: pinned copies: you left the world: %d pinned ghost cop%s kept (%s), %d other kept state(s) dropped (those "
            "copies start afresh)", kept, kept == 1 ? "y" : "ies", kept == 1 ? "its Sword stays" : "their Swords stay", dropped);
    return kept > 0;
}

// ---------------------------------------------------------------- the room load (EnmWrap, before the script)
// the tried set starts afresh; a load's staged pinned copies go into the store at the saved stage's room load
static void PcpRestoreAtLoad(int room)
{
    const int stage = ENM_STAGE;
    int i, k, put = 0, bad = 0, ours = 0;
    PcpTriedReset(&g_pcpTried);
    if (!g_pcpPendOn) return;
    if (g_pcpPend.key.stage != stage) {
        if (++g_pcpPendTries >= 4) {
            g_pcpPendOn = 0;
            Log("enemies: pinned copies: the load went on to stage %d, not the saved stage %d: its %d pinned cop%s %s not put back",
                stage, g_pcpPend.key.stage, g_pcpPend.n, g_pcpPend.n == 1 ? "y" : "ies", g_pcpPend.n == 1 ? "is" : "are");
        }
        return;
    }
    g_pcpPendOn = 0;
    for (i = k = 0; i < g_pcpPend.n; ++i) {  // v3.120.0 GHOST: a pack's new ghosts are newthings.inc's, also with Enemy Copies off; the store never sees them
        const PcpRec *const r = &g_pcpPend.r[i];
        if (NthIsOurId(PcpRecId(r->rec))) NtKeptBack(r->rec), ++ours;
        else if (k++ != i) g_pcpPend.r[k - 1] = *r;
    }
    if (ours) {
        g_pcpPend.n = k;
        Log("enemies: pinned copies: room %d:%d after a load: %d of this save's pinned ghosts are a pack's new ones (newthings.inc makes them)", stage, room, ours);
        if (!k) return;
    }
    if (!g_pcpOn || !EnmCopiesLive()) {
        Log("enemies: pinned copies: %s: this save's %d pinned cop%s %s not put back", !g_pcpOn ? "PinnedCopiesStay=0" :
            "Enemy Copies is off", g_pcpPend.n, g_pcpPend.n == 1 ? "y" : "ies", g_pcpPend.n == 1 ? "is" : "are");
        return;
    }
    for (i = 0; i < g_pcpPend.n; ++i) {
        const PcpRec *r = &g_pcpPend.r[i];
        if (!PcpRecOk(r) || PcpKeyStage(r->key) != stage) {
            ++bad;
            continue;
        }
        if (EnmSnapPut(&g_enmSnap, r->key, r->room, g_enmClock, r->rec) && LogQuota(&g_pcpQuota, 300))
            Log("enemies: the ghost-copy store is full (%d): the oldest copy's state was dropped for a pinned copy of the save",
                ENM_SNAP_N);
        g_enmSnapAny = 1, ++put;
    }
    g_pcpLoadRecs += put;
    Log("enemies: pinned copies: room %d:%d after a load: %d pinned cop%s of this save put back (each comes pinned at its room's "
        "load while its Sword's pin is in the save)%s", stage, room, put, put == 1 ? "y" : "ies",
        bad ? "; some kept records did not read (left out)" : "");
    (void)room;
}

// ---------------------------------------------------------------- the orphan pass (EnmWrap, after the room's copies)
static int PcpFreeRecord(void)
{
    const BYTE *r = ENM_RECORDS;
    int i;
    for (i = 0; i < 64; ++i, r += 0x50)
        if (*(const short *)(r + 0x26) == 0) return 1;
    return 0;
}
static void PcpOrphansAtLoad(int room)
{
    const int stage = ENM_STAGE, half = ENM_HALF() ? 1 : 0;
    const int ledger = EnmFollowLive() && g_enmFollowCopies;
    int i, boss = 0, made = 0, kept = 0, dropped = 0;
    if (!g_pcpOn || !g_enmSnapAny || stage < 2 || stage > 8 || !ENM_MGR_ON()) return;
    EnmListCount(&boss);
    if (boss) return;
    for (i = 0; i < ENM_SNAP_N; ++i) {
        EnmSnap *e = &g_enmSnap.s[i];
        const unsigned cid = PcpRecId(e->rec);
        const int type = PcpRecType(e->rec), variant = (signed char)e->rec[0x33];
        const char *why = NULL;
        int v, kb = 0, story = 0;
        BYTE out[0x50];
        if (!e->used) continue;
        v = PcpOrphanVerdict(1, e->key, e->room, e->rec, stage, half, room, PcpTriedHas(&g_pcpTried, e->key), ENM_FIND(cid) != NULL,
                            ledger && EnmCwFind(&g_enmCw, e->key) != NULL, EnmPinHeld(cid, stage, room));
        if (v == PCP_OR_SKIP) continue;
        if (v == PCP_OR_NOPIN) {
            PcpDropSay(cid, type, variant, stage, room, PcpNoPinWhy());
            e->used = 0, ++dropped;
            continue;
        }
        if (!EnmEnsureFiles(type, variant, &kb)) why = g_enmFilesWhy && g_enmFilesWhy[0] ? g_enmFilesWhy : "its files";
        else if (!EnmRoomForOne()) why = "the room's enemy / task limit";
        else if (!EnmBudgetFits(type, 0, EnmHeadroom(), NULL)) why = "the bone budget";
        else if (!PcpFreeRecord()) why = "no free enemy record";
        if (why) {
            ++kept;
            if (LogQuota(&g_pcpQuota, 300))
                Log("enemies: pinned copies: ghost copy %08X (type %02X v%d) in room %d:%d does not fit now (%s): it is not made "
                    "this visit (its kept state and its Sword stay for a later visit)", cid, type, variant, stage, room, why);
            continue;
        }
        if (EnmCopyReplay(cid, type, room, NULL, e->rec, out, 0, &story)) {
            e->used = 0, ++made;  // (taken: the copy writes a new record when you leave)
            Log("enemies: pinned copies: ghost copy %08X (type %02X v%d, of room %d) is made pinned again in room %d:%d from its "
                "kept state, with its Sword (its original does not make it here)%s", cid, type, variant, EnmCopyRoomOf(cid), stage,
                room, kb ? "; its files were loaded for it" : "");
        } else {
            ++kept;
            if (LogQuota(&g_pcpQuota, 300))
                Log("enemies: pinned copies: ghost copy %08X (type %02X v%d) could not be made in room %d:%d%s: its kept state and "
                    "its Sword stay for a later visit", cid, type, variant, stage, room,
                    story ? " (the story flags of its placement keep it out now: the game's rule)" : "");
        }
    }
    g_pcpMade += made, g_pcpKept += kept;
    if ((made || kept || dropped) && LogQuota(&g_pcpQuotaV, 400))
        LogV("enemies: pinned copies: room %d:%d: %d made pinned from their kept state, %d kept for a later visit, %d dropped (no "
             "pin)", stage, room, made, kept, dropped);
}

// ---------------------------------------------------------------- v3.64 CP364 (QA 19): the copies that followed you, at a load
// (pincopy_sim.h (5)) enmfollow.inc EfRestoreAtLoad, right after a ledger entry is put back (PcpRestoreAtLoad ran earlier in
// the same room load: the store holds the save's pinned records): a copy of the ledger that lay pinned in its room at the save
// takes that pinned record, so EnmReplayCopyWanderers makes it pinned (it made it standing from the record it came in with)
static int g_cpTook, g_cpNoPin, g_cpNoRec;  // this session: ledger copies given their pinned record / left without a pin / not made (records)
static void PcpLedgerPin(EnmCw *c)
{
    const int stage = ENM_STAGE;
    EnmSnap *e;
    int v;
    if (!c || !g_pcpOn || !g_cpLoadOn || !g_enmSnapAny) return;
    e = EnmSnapFind(&g_enmSnap, c->key);
    if (!e) return;
    v = PcpLedgerPinVerdict(1, c->key, c->cid, c->type, c->room, c->rec, 1, e->key, e->room, e->rec, EnmPinHeld(c->cid, stage, c->room));
    if (v == PCP_LP_TAKE) {
        memcpy(c->rec, e->rec, ENM_REC_SIZE);
        c->clock = e->clock;  // (the record is the save's: it has aged since the load only)
        ++g_cpTook;
        if (LogQuota(&g_pcpQuota, 300))
            Log("enemies: pinned copies: copy %08X (type %02X v%d, of room %d) that followed you lay pinned by its Sword in room %d:%d "
                "at the save: it comes back pinned there (its pinned record from the save's pin store, not the follow ledger's "
                "standing one)", c->cid, c->type, (signed char)e->rec[0x33], EnmCopyRoomOf(c->cid), stage, c->room);
    } else if (v == PCP_LP_NOPIN) {
        ++g_cpNoPin;
        if (LogQuota(&g_pcpQuota, 300))
            Log("enemies: pinned copies: copy %08X (type %02X v%d) that followed you lay pinned in room %d:%d at the save, but %s: it "
                "comes back standing there", c->cid, c->type, (signed char)e->rec[0x33], stage, c->room, PcpNoPinWhy());
    }
}
// enemies.inc EnmReplayCopyWanderers: a pinned copy of the ledger with no free record slot for its restore (pincopy_sim.h
// PcpPinWaitsForRecord): not made now (it would stand at full HP beside its Sword). 1 = not now (said, bounded)
static int PcpWaitsHere(int gcm, int st, unsigned cid, int type, int variant, int stage, int room)
{
    if (!PcpPinWaitsForRecord(g_pcpOn && g_cpLoadOn, gcm, st, PcpFreeRecord())) return 0;
    ++g_cpNoRec;
    if (LogQuota(&g_pcpQuota, 300))
        Log("enemies: pinned copies: ghost copy %08X (type %02X v%d) is not made in room %d:%d now: all 64 enemy records are in use "
            "(the game's limit; its pinned restore needs one for a moment): it stays in the ledger with its Sword for a later "
            "visit", cid, type, variant, stage, room);
    return 1;
}

// ---------------------------------------------------------------- the side file (game thread only)
static int PcpStoreCount(void)
{
    int i, n = 0;
    for (i = 0; i < PCP_STORE_N; ++i) n += g_pcpStore[i].used;
    return n;
}
static void PcpStorePut(const EfKey *k, const unsigned char *blob, int n, unsigned stamp)
{
    EfKey keys[PCP_STORE_N];
    unsigned stamps[PCP_STORE_N];
    int used[PCP_STORE_N], i, s;
    unsigned char *b = (unsigned char *)malloc((size_t)n);
    if (!b) return;
    for (i = 0; i < PCP_STORE_N; ++i) keys[i] = g_pcpStore[i].key, stamps[i] = g_pcpStore[i].stamp, used[i] = g_pcpStore[i].used;
    s = EfStoreSlot(keys, stamps, used, PCP_STORE_N, k);
    free(g_pcpStore[s].blob);
    memcpy(b, blob, (size_t)n);
    g_pcpStore[s].key = *k, g_pcpStore[s].stamp = stamp, g_pcpStore[s].n = n, g_pcpStore[s].blob = b, g_pcpStore[s].used = 1;
    if (stamp > g_pcpStamp) g_pcpStamp = stamp;
}
static PcpSlot *PcpStoreFind(const EfKey *k)
{
    int i;
    for (i = 0; i < PCP_STORE_N; ++i)
        if (g_pcpStore[i].used && EfKeySame(&g_pcpStore[i].key, k)) return &g_pcpStore[i];
    return NULL;
}
static void PcpFileLoad(void)  // once a session (the first save or load); a damaged entry ends the read
{
    HANDLE h;
    DWORD size, got = 0;
    unsigned char *buf;
    int count, pos = PCP_FILE_HEAD, r, n, read = 0;
    const unsigned char *blob;
    unsigned stamp;
    static PcpSave s_sv;
    if (g_pcpFileRead) return;
    g_pcpFileRead = 1;
    h = CreateFileA(g_pcpPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return;  // (none yet)
    size = GetFileSize(h, NULL);
    if (size == INVALID_FILE_SIZE || size < PCP_FILE_HEAD || size > (DWORD)(PCP_FILE_HEAD + PCP_STORE_N * (PCP_ENTRY_HEAD + PCP_BLOB_MAX))) {
        CloseHandle(h);
        LogAnomaly("enemies", "the pinned copies' side file %s has a size of %lu bytes: it is not read (rewritten at the next save "
                   "with pinned copies)", g_pcpPath, size);
        return;
    }
    if ((buf = (unsigned char *)malloc(size)) == NULL) {
        CloseHandle(h);
        return;
    }
    if (!ReadFile(h, buf, size, &got, NULL) || got != size || !PcpFileHeadOk(buf, (int)size, &count)) {
        CloseHandle(h);
        free(buf);
        LogAnomaly("enemies", "the pinned copies' side file %s could not be read or is not one (rewritten at the next save with "
                   "pinned copies)", g_pcpPath);
        return;
    }
    CloseHandle(h);
    while (read < count && (r = PcpFileNext(buf, (int)size, &pos, &blob, &n, &stamp)) == 1) {
        if (!PcpUnpack(blob, n, &s_sv)) {
            r = -1;
            break;
        }
        PcpStorePut(&s_sv.key, blob, n, stamp), ++read;
    }
    if (read < count)
        LogAnomaly("enemies", "the pinned copies' side file %s is damaged after %d of %d entr(ies): the rest is dropped", g_pcpPath,
                   read, count);
    LogV("enemies: pinned copies: %d save entr(ies) read from %s", read, g_pcpPath);
    free(buf);
}
static int PcpFileWrite(void)  // 1 = the whole store is in the file (a temp file, then MoveFileEx WRITE_THROUGH)
{
    int i, total = PCP_FILE_HEAD, at, ok;
    unsigned char *buf;
    HANDLE h;
    DWORD wrote = 0, err = 0;
    for (i = 0; i < PCP_STORE_N; ++i)
        if (g_pcpStore[i].used) total += PCP_ENTRY_HEAD + g_pcpStore[i].n;
    if ((buf = (unsigned char *)malloc((size_t)total)) == NULL) return 0;
    at = PcpFilePutHead(buf, PcpStoreCount());
    for (i = 0; i < PCP_STORE_N; ++i)
        if (g_pcpStore[i].used) at += PcpFilePutEntry(buf + at, g_pcpStore[i].blob, g_pcpStore[i].n, g_pcpStore[i].stamp);
    h = CreateFileA(g_pcpTmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    ok = h != INVALID_HANDLE_VALUE;
    if (ok) {
        ok = WriteFile(h, buf, (DWORD)at, &wrote, NULL) && wrote == (DWORD)at && FlushFileBuffers(h);
        if (!ok) err = GetLastError();
        CloseHandle(h);
    } else {
        err = GetLastError();
    }
    if (ok && !MoveFileExA(g_pcpTmp, g_pcpPath, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) err = GetLastError(), ok = 0;
    if (!ok) {
        DeleteFileA(g_pcpTmp);
        if (g_pcpWriteFails++ < 5)
            Log("enemies: the pinned copies' side file %s could not be written (error %lu): this session keeps it in memory (a "
                "load in this session still finds it)", g_pcpPath, err);
    }
    free(buf);
    return ok;
}

// ---------------------------------------------------------------- the save (enmfollow.inc EfMgrSave, after the stock call)
// a live pinned copy's record as the game writes it: the type's own writer (0x4638E0 -> the table 0x615128) into a free slot
// of the table, copied and deleted at once (copies keep no record in the game's table). Every record's age (+0x38) is put
// back: the writer's EnemyRecordAlloc 0x464060 ages them all by one. 1 = out holds it
static int PcpLiveRecord(const BYTE *t, unsigned cid, int type, BYTE *out)
{
    int ages[64], i, ok = 0, was = 1;
    const int need = NthIsOurId(cid) ? NthFlagRec(type, (int)(EnmModeWord(t) >> 8 & 0xF)) : 0;  // v3.122.0 ANYGHOST: Jasper's and Victim 04's writer 0x47DFD0 writes nothing before the story has come to them: one of ours is written all the same
    BYTE *r;
    if (!g_pcpWriterOk || type < 0x0B || type > 0x0F || !PcpFreeRecord() || ENM_RECFIND(cid)) return 0;
    for (i = 0; i < 64; ++i) ages[i] = *(const int *)(ENM_RECORDS + 0x50 * i + 0x38);
    if (need) was = NthFlagHold(NT_FLAGS, need, 1);
    __try {
        ((void(__cdecl *)(const BYTE *, int))0x4638E0)(t, type);
    } __finally {
        if (need) NthFlagBack(NT_FLAGS, need, was);
        if (!AbnormalTermination() && (r = ENM_RECFIND(cid)) != NULL) {
            memcpy(out, r, 0x50);
            ok = 1;
        }
        for (i = 0; i < 64 && (r = ENM_RECFIND(cid)) != NULL; ++i) ENM_RECDEL(r);  // v3.122.0: also when the writer faulted: no half record stays, no age is changed
        for (i = 0; i < 64; ++i)
            if (*(const short *)(ENM_RECORDS + 0x50 * i + 0x26) != 0) *(int *)(ENM_RECORDS + 0x50 * i + 0x38) = ages[i];
    }
    return ok;
}
// the pinned copies of this stage now: one per pin of a copy id in the game's table
static void PcpCapture(PcpSave *s, int *miss)
{
    const int stage = ENM_STAGE, room = ENM_ROOM, half = ENM_HALF() ? 1 : 0;
    const BYTE *p = ENM_PINS;
    const int copies = EnmCopiesLive();
    int i;
    memset(s, 0, sizeof *s);
    *miss = 0;
    if (!g_pcpOn || stage < 2 || stage > 8) return;
    for (i = 0; i < PCP_PINS_N; ++i, p += PCP_PIN_SIZE) {
        const unsigned cid = *(const unsigned *)(p + 0x30);
        const int pst = *(const int *)p, proom = *(const int *)(p + 4);
        const unsigned key = EnmCopyKey(stage, half, cid);
        const BYTE *t, *w;
        PcpRec *o = &s->r[s->n];
        const EnmSnap *e;
        if (pst != stage || proom <= 0 || proom >= ENM_COPY_ROOMS || !EnmIsCopyId(cid) || s->n >= PCP_MAX) continue;
        if (!copies && !NthIsOurId(cid)) continue;  // v3.120.0 GHOST: a pack's new ghosts have nothing to do with Enemy Copies
        o->key = key, o->room = proom;
        t = proom == room ? ENM_FIND(cid) : NULL;
        w = t ? EnmWork(t) : NULL;
        if (w && *(const int *)(w + 0x3C) == 0x0B && EnmGhostType(*(const int *)(w + 0x20))) {
            if (PcpLiveRecord(t, cid, *(const int *)(w + 0x20), o->rec) && PcpRecOk(o)) ++s->n;
            else ++*miss;
            continue;
        }
        if (NthIsOurId(cid)) {  // v3.120.0 GHOST: in another room, or it was not made here now
            if (!t && NtKeptRec(cid, stage, o->rec) && PcpRecOk(o)) ++s->n;
            continue;
        }
        if (t) continue;  // (in this room and not pinned now: its Sword was pulled, the pin goes with the game's own rule)
        if ((e = EnmSnapFind(&g_enmSnap, key)) != NULL && e->room == proom) {
            memcpy(o->rec, e->rec, ENM_REC_SIZE);
            if (PcpRecOk(o)) ++s->n;
            else if (PcpRecState(e->rec) == 0x0B) ++*miss;
        }
    }
}
static void PcpOnSnapshot(const BYTE *blk)
{
    static unsigned char s_blob[PCP_BLOB_MAX];
    static PcpSave s_sv;
    EfKey k;
    int n, miss = 0, wrote;
    if (g_pcpFault) return;
    PcpCapture(&s_sv, &miss);
    if (miss && LogQuota(&g_pcpQuota, 300))
        Log("enemies: pinned copies: a save: %d pinned cop%s could not be kept with it (no free enemy record for the game's "
            "writer, or its record did not read): %s come%s back standing after a load of this save", miss, miss == 1 ? "y" : "ies",
            miss == 1 ? "it" : "they", miss == 1 ? "s" : "");
    g_pcpSaveMiss += miss;
    EfKeyOf(&k, blk);
    if (!s_sv.n) {  // no pinned copy: a load of this save restores none
        // v3.62 V362-001 (Codex EN362-001) / V362-005 (Codex V362-D-001): an older entry under the same key would bring back
        // copies no longer pinned: replace it with an explicit empty entry (0 copies), kept in the store so that a failed
        // write is repaired by the next successful one (every write holds the whole store), and logged as an ANOMALY
        PcpFileLoad();
        if (PcpStoreFind(&k) != NULL) {
            s_sv.key = k;  // (s_sv.n is 0)
            if ((n = PcpPack(&s_sv, s_blob, sizeof s_blob)) > 0) PcpStorePut(&k, s_blob, n, ++g_pcpStamp);
            wrote = PcpFileWrite();
            if (!wrote)
                LogAnomaly("enemies", "pinned copies: the side file could not be rewritten after a save without pinned copies (key %08X): "
                           "its older entry stays on disk until the next save writes the file", k.crc);
            else if (LogQuota(&g_pcpQuotaV, 400))
                Log("enemies: pinned copies: a save without pinned copies (key %08X) replaces an older entry of the same key with an "
                    "empty one; side file %d entr(ies)", k.crc, PcpStoreCount());
        }
        return;
    }
    s_sv.key = k;
    PcpFileLoad();
    if ((n = PcpPack(&s_sv, s_blob, sizeof s_blob)) == 0) return;
    PcpStorePut(&k, s_blob, n, ++g_pcpStamp);
    wrote = PcpFileWrite();
    ++g_pcpSaves, g_pcpSavedRecs += s_sv.n;
    if (LogQuota(&g_pcpQuotaV, 400))
        Log("enemies: pinned copies: kept for this save (stage %d room %d, game time %u, key %08X): %d pinned ghost cop%s; side file "
            "%d entr(ies)%s", k.stage, k.room, k.time, k.crc, s_sv.n, s_sv.n == 1 ? "y" : "ies", PcpStoreCount(),
            wrote ? "" : " (not written: kept for this session)");
}
// ---------------------------------------------------------------- the load (enmfollow.inc EfMgrLoad, after the stock call)
static void PcpOnApply(const EfKey *k)
{
    PcpSlot *e;
    g_pcpPendOn = 0, g_pcpPendTries = 0;
    if (g_pcpFault || !g_pcpOn) return;
    PcpFileLoad();
    if ((e = PcpStoreFind(k)) == NULL) {
        ++g_pcpLoadNone;
        return;  // (a save without pinned copies, or of v3.61: none come back pinned)
    }
    if (!PcpUnpack(e->blob, e->n, &g_pcpPend) || !EfKeySame(&g_pcpPend.key, k)) {
        LogAnomaly("enemies", "the pinned copies kept for this save (key %08X) do not read: none restored", k->crc);
        e->used = 0;
        return;
    }
    e->stamp = ++g_pcpStamp;  // (the newest again: not evicted soon)
    if (g_pcpPend.n == 0) {  // v3.62 V362-005: the explicit empty entry of a save made without pinned copies: none come back
        ++g_pcpLoadNone;
        return;
    }
    g_pcpPendOn = 1, ++g_pcpLoads;
    Log("enemies: pinned copies: this save keeps %d pinned ghost cop%s (stage %d room %d, key %08X): back at that stage's room load",
        g_pcpPend.n, g_pcpPend.n == 1 ? "y" : "ies", k->stage, k->room, k->crc);
}
static void PcpFaultSay(const char *where)
{
    g_pcpFault = 1, g_pcpPendOn = 0;
    LogAnomaly("enemies", "the pinned copies' side file faulted at %s (code %08lX at %p): off for this session", where, g_enmFaultCode,
               g_enmFaultAt);
}

// the two save sites (enmfollow.inc EfMgrSave / EfMgrLoad, right after the stock EnemyManagerSave / EnemyManagerLoad)
static void PcpMgrSave(const void *dst)
{
    if (g_pcpFault || !g_pcpOn || !g_enmInstalled || g_enmFail || dst != (const void *)0x107D450) return;
    __try {
        PcpOnSnapshot((const BYTE *)dst);
    } __except (EnmFaultNote(GetExceptionInformation())) {
        PcpFaultSay("a save");
    }
}
static void PcpMgrLoad(const void *src)
{
    EfKey k;
    if (g_pcpFault || !g_pcpOn || !g_enmInstalled || g_enmFail || src != (const void *)0x107D450) return;
    __try {
        EfKeyOf(&k, (const BYTE *)src);  // (the image: EnemyManagerLoad reads it, never writes it)
        PcpOnApply(&k);
    } __except (EnmFaultNote(GetExceptionInformation())) {
        PcpFaultSay("a load");
    }
}

// ---------------------------------------------------------------- install (EnemiesInstall, after EfInstall) and the end line
static void PcpInstall(void)
{
    // ActorRecordSave 0x4638E0: mov ecx,[esp+4]; test ecx,ecx; je; mov eax,[esp+8]; cmp eax,12h; jg; mov eax,[eax*4+615128h] ..
    static const Site kWriter = { 0x4638E0, { 0x8B, 0x4C, 0x24, 0x04, 0x85, 0xC9, 0x74, 0x18, 0x8B, 0x44, 0x24, 0x08, 0x83, 0xF8,
                                              0x12, 0x7F, 0x0F, 0x8B, 0x04, 0x85, 0x28, 0x51, 0x61, 0x00 }, 24 };
    // the table's ghost rows 0B..0F (0x615154): 004AD2A0 004B2D10 0047DFD0 00478670 004B9A10
    static const DWORD kRows[5] = { 0x4AD2A0, 0x4B2D10, 0x47DFD0, 0x478670, 0x4B9A10 };
    int i;
    if (!g_iniFallback) g_pcpOn = GetPrivateProfileIntA("Gameplay", "PinnedCopiesStay", 1, g_iniPath) != 0;  // (hidden)
    if (!g_iniFallback) g_cpLoadOn = GetPrivateProfileIntA("Gameplay", "PinnedCopiesLoad", 1, g_iniPath) != 0;  // v3.64 CP364 (hidden)
    sprintf_s(g_pcpPath, sizeof g_pcpPath, "%ssave\\SH4Refined_pins.dat", g_dir);
    sprintf_s(g_pcpTmp, sizeof g_pcpTmp, "%ssave\\SH4Refined_pins.tmp", g_dir);
    g_pcpWriterOk = SiteOk(&kWriter);
    for (i = 0; i < 5 && g_pcpWriterOk; ++i) g_pcpWriterOk = *(const DWORD *)(0x615154 + 4 * i) == kRows[i];
    if (!g_pcpOn) {
        Log("enemies: pinned copies: off ([Gameplay] PinnedCopiesStay=0): a pinned ghost copy comes back pinned only beside its "
            "original or as a copy that followed you (v3.61)");
        return;
    }
    Log("enemies: pinned copies stay (v3.62): a Sword-pinned ghost copy comes back pinned in its room at every room load, also "
        "without its original, across a world change and a save's load (side file %s%s; [Gameplay] PinnedCopiesStay=1)",
        g_efSiteOn ? g_pcpPath : "NONE: the save sites are not in", g_pcpWriterOk ? "" : "; 004638E0 differs from the GOG v7 exe: the "
        "copies pinned in the room you save in are not kept with the save");
    Log("enemies: pinned copies (v3.64): %s", g_cpLoadOn  // v3.64 CP364
        ? "a copy that followed you and lay pinned at a save comes back pinned after its load (the save's pinned record on its "
          "ledger entry); a pinned copy is not made standing while all 64 enemy records are in use ([Gameplay] PinnedCopiesLoad=1)"
        : "off ([Gameplay] PinnedCopiesLoad=0): a copy that followed you comes back from the ledger's record after a load (v3.63.3)");
}
static void PcpSessionLine(void)  // the enemies' session end line
{
    if (!g_pcpOn) return;
    Log("enemies: pinned copies session: %d made pinned from their kept state, %d kept for a later visit, %d not kept (each "
        "said why), %d not made at home (pinned elsewhere); world changes: %d kept, %d dropped; saves: %d kept %d pinned cop(ies), "
        "%d could not be kept; loads: %d put back %d, %d without an entry", g_pcpMade, g_pcpKept, g_pcpDropped, g_pcpAway, g_pcpWorldKept,
        g_pcpWorldDropped, g_pcpSaves, g_pcpSavedRecs, g_pcpSaveMiss, g_pcpLoads, g_pcpLoadRecs, g_pcpLoadNone);
    if (g_cpLoadOn)  // v3.64 CP364
        Log("enemies: pinned copies session (v3.64): copies that followed you: %d given their pinned record at a load, %d left "
            "standing (their Sword's pin not in the loaded game); %d not made while all 64 enemy records were in use", g_cpTook,
            g_cpNoPin, g_cpNoRec);
}
