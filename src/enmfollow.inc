// ================================================================ v3.50 EF350: Enemy Pursuit's row, the followers' side file
// Plan: staging/v350_feedback/w5_follow/PLAN.md (the user's v3.49 QA C4, C5). Included at the end of enemies.inc (its state
// and helpers). The pure parts are pursuit_sim.h (test/pursuit_sim_test.c). GOG v7 VAs, checked against the stock exe.
//
// Enemy Pursuit (Option 5 > Enemies, under Enemies Follow; [Gameplay] EnemyPursuit = Relentless / Normal / Forgetful,
// default Normal): the lose-track rules of pursuit_sim.h, applied in enemies.inc (EnmTakePursuers marks, EnmDoorPass /
// EnmDoorAway decide at each door). Relentless = v3.38 - v3.49.
//
// The followers' side file (C4: "Saving and Loading bypasses our persistence mod and despawns the enemies that followed
// me"). A save holds the game's enemy records, not Refined's own follower state, and every load dropped that state: the
// victims' ghosts that followed you into the room were not let in again (the room rule says no to them there), the
// copies that followed you went home, the followers on their way through your last door were lost (v3.49's anomaly:
// follower 02040001 came in after the Quick Save, the Quick Load went back before it), and nobody pursued you any more.
//   save: 0x4FC1A4, the `call 465410` (EnemyManagerSave) in SaveSnapshotBuild 0x4FC0E0 (the save list, Quick Save, the
//         death-continue checkpoint). After the stock call (the Randomizer's save filter 0x465468 runs inside it) the
//         image's enemy block (0x107D450, 0x1B90 bytes) is final: its CRC-32 with the image's game time (+0x04), stage
//         (+0x14) and room (+0x18) is the key. Refined's follower state of that moment (pursuit_sim.h EfState: the
//         pursuers, the followers on their way here with the door spot, the ghosts let into this room, the copies'
//         ledger) goes into the store under that key; the store (64 entries, the oldest goes) is written whole to
//         <game>\save\SH4Refined_follow.dat (a temp file, then MoveFileEx WRITE_THROUGH). Nothing is written while
//         nobody pursues you. The game's save format is untouched.
//   load: 0x4FC6ED, the `call 464740` (EnemyManagerLoad) in SaveSnapshotApply 0x4FC5B0 (a Load, a Continue, Quick Load):
//         the key of the image being applied; its entry is staged and put back at that stage / room's room load
//         (EfRestoreAtLoad, EnmWrap after the door pass, before the room's script): the pursuits, the queue, the ghost
//         tags, the copies' ledger, each only when its kind follows now (Enemies Follow's value, Follow Copies, Enemy
//         Copies) and, for a monster or a ghost, while the loaded save holds its record (one the Randomizer's save filter
//         left out comes back as placed: it does not pursue). No entry (another save, a save of v3.49, a damaged file)
//         = v3.49: nothing restored.
// [Gameplay] FollowSaveFile=0 (ini only) leaves both sites stock.

// v3.59 EN359 (the user's v3.58 QA 7: "persistent enemies who follow me to another room disappear when I use quick save
// then quick load"): a follower the Randomizer made as another type has no record in the save (its save filter, RZ349);
// the snapshot keeps that record and its provenance in the side file (pursuit_sim.h EfKrS, an "EFS2" blob) and the load
// puts them back (rzmon.inc RmKeptBack) before the room load, so the restore below finds the follower as on the Load Game
// list path. One line a load: "followers restored N of M".
static int RmStashGet(const void *dst, unsigned id, EfKrS *out);  // rzmon.inc (included after enemies.inc)
static int RmKeptBack(const unsigned char *rec, int type, int variant, int stockType, int stockVariant, const char **why);
static void PcpMgrSave(const void *dst);  // v3.62 EN362: pincopy.inc (included after this file)
static void PcpMgrLoad(const void *src);  // v3.62 EN362
static void PcpLedgerPin(EnmCw *c);  // v3.64 CP364: pincopy.inc (QA 19: a ledger copy pinned at the save comes back pinned)
static int g_efKrBack, g_efKrAll, g_efKrSaid;  // v3.59 EN359: this load's kept records put back / kept; said at the restore
#define MSG_EF0 (MSG_V50 + 16)  // v3.50 EF350: this worker's ids (BRIEF_COMMON: V50 + 16 .. 31)
enum { EFM_L, EFM_V0, EFM_D0 = EFM_V0 + EF_PURSUIT_N, EFM_NA = EFM_D0 + EF_PURSUIT_N, EFM_N };
typedef char EfTextsFit[EFM_N <= 16 ? 1 : -1];
static BYTE g_txtEf[EFM_N][64];
static DWORD g_efIds[EF_PURSUIT_N];
static LONG g_efSnap = EF_PURSUIT_DEFAULT;
static int g_efUnsaved, g_efPursuitRow = -1;

// ---------------------------------------------------------------- the row and [Gameplay] EnemyPursuit
static const BYTE *EfText(int id)
{
    return id >= MSG_EF0 && id < MSG_EF0 + EFM_N ? g_txtEf[id - MSG_EF0] : g_txtEf[EFM_NA];
}
static void EfTexts(void)  // gameplay.inc GpTexts
{
    int v;
    Encode(g_txtEf[EFM_L], 64, OLW_ENEMIES_PURSUIT_L);  // v3.53 OL1: Pursuit (was Enemy Pursuit)
    for (v = 0; v < EF_PURSUIT_N; ++v) Encode(g_txtEf[EFM_V0 + v], 64, kEfPursuitName[v]);
    Encode(g_txtEf[EFM_D0 + EF_PURSUIT_RELENTLESS], 64, OLW_ENEMIES_PURSUIT_VD_RELENTLESS);
    // v3.51 EP351: they give up inside the room too (font 1: 395.2 / 404.0 of 416 px; were "... they lose you.")
    Encode(g_txtEf[EFM_D0 + EF_PURSUIT_NORMAL], 64, OLW_ENEMIES_PURSUIT_VD_NORMAL);  // v3.53 OL1
    Encode(g_txtEf[EFM_D0 + EF_PURSUIT_FORGETFUL], 64, OLW_ENEMIES_PURSUIT_VD_FORGETFUL);
    Encode(g_txtEf[EFM_NA], 64, OLW_NA_GAME);
}
static void EfSetLocked(int v)
{
    if (!EfPursuitOk(v)) return;
    InterlockedExchange(&g_enmPursuit, v);
    g_efUnsaved = 0;
    if (!g_iniFallback && !WritePrivateProfileStringA("Gameplay", "EnemyPursuit", kEfPursuitName[v], g_iniPath)) {
        g_efUnsaved = 1;
        Log("gameplay: EnemyPursuit %s applies now but could not be saved in SH4Refined.ini (error %lu)", kEfPursuitName[v],
            GetLastError());
    } else {
        Log("gameplay: EnemyPursuit %s", kEfPursuitName[v]);
    }
}
static int EfAvail(void) { return g_enmFollowReady && !g_enmFail; }
static int __cdecl EfIn(BYTE *cfg, int count)
{
    int v;
    (void)cfg;
    (void)count;
    if (!EfAvail()) {
        return GreyRowBuzz();  // v3.75 Z: once per press, not every frame of a hold
    }
    GpLock();
    v = StepValue(OfFlip((int)g_enmPursuit, EF_PURSUIT_N), EF_PURSUIT_N);  // v3.91 ORDER: the place
    if (v >= 0) EfSetLocked(OfFlip(v, EF_PURSUIT_N));
    GpUnlock();
    return 0;
}
static int __cdecl EfGet(void) { return EfPursuitOk((int)g_enmPursuit) ? (int)g_enmPursuit : EF_PURSUIT_DEFAULT; }
static int __cdecl EfPlace(void) { return OfFlip(EfGet(), EF_PURSUIT_N); }  // v3.91 ORDER: the Options row: Forgetful, Normal, Relentless
static int __cdecl EfDesc(void) { return MSG_EF0 + (!EfAvail() ? EFM_NA : EFM_D0 + EfGet()); }
static void EfPursuitFillRow(DWORD *r)  // a complete 7-dword row (gameplay.inc GpBuildPages: the Enemies page, under Enemies Follow)
{
    int v;
    for (v = 0; v < EF_PURSUIT_N; ++v) g_efIds[v] = MSG_EF0 + EFM_V0 + OfFlip(v, EF_PURSUIT_N);  // v3.91 ORDER: v = the place
    FillRow(r, EfIn, EfPlace, g_efIds, EF_PURSUIT_N, MSG_EF0 + EFM_L, EfDesc);
}
static void EfReadIni(void)  // gameplay.inc GpReadIni (missing = Normal, added by IniStr; unknown text = Normal)
{
    char buf[32];
    IniStr("Gameplay", "EnemyPursuit", buf, sizeof buf);
    g_enmPursuit = EfPursuitParse(buf);
    g_efSnap = g_enmPursuit;
}
static void EfIniReread(void)  // under GpLock (GpIniReread)
{
    char buf[32];
    int v;
    if (g_iniFallback || g_efUnsaved) return;
    GetPrivateProfileStringA("Gameplay", "EnemyPursuit", kEfPursuitName[EfGet()], buf, sizeof buf, g_iniPath);
    v = EfPursuitParse(buf);
    if (v == (int)g_enmPursuit) return;
    InterlockedExchange(&g_enmPursuit, v);
    g_efSnap = v;
    Log("gameplay: [Gameplay] EnemyPursuit read again: %s", kEfPursuitName[v]);
}
static void EfSnapshot(void) { g_efSnap = g_enmPursuit; }
static int EfChanged(void) { return g_enmPursuit != g_efSnap; }
static int EfRowChanged(void) { return g_snapOn && g_enmPursuit != g_efSnap; }
static void EfDiscard(void)  // under GpLock (GpDiscard)
{
    if (g_enmPursuit != g_efSnap) EfSetLocked((int)g_efSnap);
}

// ---------------------------------------------------------------- the store and its file (game thread only)
typedef struct { EfKey key; unsigned stamp; int n, used; unsigned char *blob; } EfSlot;
static EfSlot g_efStore[EF_STORE_N];
static unsigned g_efStamp;
static int g_efStoreRead, g_efSiteOn, g_efIniOn = 1, g_efFault, g_efWriteFails;
static char g_efPath[MAX_PATH], g_efTmp[MAX_PATH];
static EfState g_efCap, g_efPend;  // the snapshot's state; the one staged by a load (game thread)
static int g_efPendOn, g_efPendTries;
static int g_efSaves, g_efLoadsFound, g_efLoadsNone, g_efRestores;  // this session (the end line)
static volatile LONG g_efQuotaSave, g_efQuotaLoad;
static int EfStoreCount(void)
{
    int i, n = 0;
    for (i = 0; i < EF_STORE_N; ++i) n += g_efStore[i].used;
    return n;
}
static void EfStorePut(const EfKey *k, const unsigned char *blob, int n, unsigned stamp)
{
    EfKey keys[EF_STORE_N];
    unsigned stamps[EF_STORE_N];
    int used[EF_STORE_N], i, s;
    unsigned char *b = (unsigned char *)malloc((size_t)n);
    if (!b) return;
    for (i = 0; i < EF_STORE_N; ++i) keys[i] = g_efStore[i].key, stamps[i] = g_efStore[i].stamp, used[i] = g_efStore[i].used;
    s = EfStoreSlot(keys, stamps, used, EF_STORE_N, k);
    free(g_efStore[s].blob);
    memcpy(b, blob, (size_t)n);
    g_efStore[s].key = *k, g_efStore[s].stamp = stamp, g_efStore[s].n = n, g_efStore[s].blob = b, g_efStore[s].used = 1;
    if (stamp > g_efStamp) g_efStamp = stamp;
}
static EfSlot *EfStoreFind(const EfKey *k)
{
    int i;
    for (i = 0; i < EF_STORE_N; ++i)
        if (g_efStore[i].used && EfKeySame(&g_efStore[i].key, k)) return &g_efStore[i];
    return NULL;
}
// the file into the store, once a session (at the first save or load); a damaged entry ends the read (the rest is dropped
// and the next write leaves it out)
static void EfStoreLoad(void)
{
    HANDLE h;
    DWORD size, got = 0;
    unsigned char *buf;
    int count, pos = EF_FILE_HEAD, r, n, read = 0;
    const unsigned char *blob;
    unsigned stamp;
    static EfState s_st;
    if (g_efStoreRead) return;
    g_efStoreRead = 1;
    h = CreateFileA(g_efPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return;  // (none yet)
    size = GetFileSize(h, NULL);
    if (size == INVALID_FILE_SIZE || size < EF_FILE_HEAD || size > (DWORD)(EF_FILE_HEAD + EF_STORE_N * (EF_ENTRY_HEAD + EF_BLOB_MAX))) {
        CloseHandle(h);
        LogAnomaly("enemies", "the followers' side file %s has a size of %lu bytes: it is not read (rewritten at the next save "
                   "with followers)", g_efPath, size);
        return;
    }
    buf = (unsigned char *)malloc(size);
    if (!buf) {
        CloseHandle(h);
        return;
    }
    if (!ReadFile(h, buf, size, &got, NULL) || got != size || !EfFileHeadOk(buf, (int)size, &count)) {
        CloseHandle(h);
        free(buf);
        LogAnomaly("enemies", "the followers' side file %s could not be read or is not one (it is rewritten at the next save "
                   "with followers)", g_efPath);
        return;
    }
    CloseHandle(h);
    while ((r = EfFileNext(buf, (int)size, &pos, &blob, &n, &stamp)) == 1 && read < count) {
        if (EfUnpack(blob, n, &s_st)) EfStorePut(&s_st.key, blob, n, stamp), ++read;
        else break;
    }
    if (r == -1 || read < count)
        LogAnomaly("enemies", "the followers' side file %s is damaged after %d of %d entr(ies): the rest is dropped", g_efPath,
                   read, count);
    LogV("enemies: follow saves: %d entr(ies) read from %s", read, g_efPath);
    free(buf);
}
static int EfStoreWrite(void)  // 1 = the whole store is in the file
{
    int i, total = EF_FILE_HEAD, at, count = EfStoreCount(), ok;
    unsigned char *buf;
    HANDLE h;
    DWORD wrote = 0, err = 0;
    for (i = 0; i < EF_STORE_N; ++i)
        if (g_efStore[i].used) total += EF_ENTRY_HEAD + g_efStore[i].n;
    if ((buf = (unsigned char *)malloc((size_t)total)) == NULL) return 0;
    at = EfFilePutHead(buf, count);
    for (i = 0; i < EF_STORE_N; ++i)
        if (g_efStore[i].used) at += EfFilePutEntry(buf + at, g_efStore[i].blob, g_efStore[i].n, g_efStore[i].stamp);
    h = CreateFileA(g_efTmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    ok = h != INVALID_HANDLE_VALUE;
    if (ok) {
        ok = WriteFile(h, buf, (DWORD)at, &wrote, NULL) && wrote == (DWORD)at && FlushFileBuffers(h);
        if (!ok) err = GetLastError();
        CloseHandle(h);
    } else {
        err = GetLastError();
    }
    if (ok && !MoveFileExA(g_efTmp, g_efPath, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) err = GetLastError(), ok = 0;
    if (!ok) {
        DeleteFileA(g_efTmp);
        if (g_efWriteFails++ < 5)
            Log("enemies: the followers' side file %s could not be written (error %lu): this session keeps it in memory "
                "(a load in this session still finds it)", g_efPath, err);
    }
    free(buf);
    return ok;
}

// ---------------------------------------------------------------- the snapshot (0x4FC1A4)
static int EfCaptureHere(unsigned id) { return ENM_FIND(id) != NULL; }
// v3.60 EF360 (the user's v3.59 QA 10: "The enemies where still in the room, but they failed to maintain their position"):
// the copies that followed you and stand in the room keep their place AND their facing at a save (the ghost copies too:
// v3.50 - v3.59 kept only the monster copies' place, a ghost copy came back at the spot it came in by after a load). Their
// facing is the model's rotation (0x45CE10 EnemyGetRotationPtr, the vector a record's +0x10 holds; called, checked stock).
static int g_ecRotFn;                                    // 0x45CE10 is the stock function (EfInstall)
static int g_ecCapPlaces, g_ecCapGhosts, g_ecCapFacing;  // this snapshot: copies kept at their places now
static int EcRotOf(const BYTE *t, float *rot)  // 1 = rot holds the enemy's rotation vector (4 finite floats)
{
    const float *r = NULL;
    if (!g_ecRotFn) return 0;
    __try {
        r = ((const float *(__cdecl *)(const BYTE *))0x45CE10)(t);
        if ((ULONG_PTR)r < 0x10000 || !_finite(r[0]) || !_finite(r[1]) || !_finite(r[2]) || !_finite(r[3])) return 0;
        memcpy(rot, r, 16);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
    return 1;
}
// a ghost copy that may be put back at its place: up or lying in the room, not pinned (0x0B: its Sword's own rule) and
// not on its way out (0x10 and above), as EnmTakePursuers reads a ghost's class
static int EcGhostPlaceOk(int cls) { return cls >= 0 && cls != 0x0B && cls < 0x10; }
// Refined's follower state now, for the snapshot being built (inside SaveSnapshotBuild, the game thread)
static void EfCapture(EfState *s)
{
    const int stage = ENM_STAGE, room = ENM_ROOM, half = ENM_HALF() ? 1 : 0;
    int i;
    memset(s, 0, sizeof *s);
    g_ecCapPlaces = g_ecCapGhosts = g_ecCapFacing = 0;  // v3.60 EF360
    if (!EnmFollowLive() || stage < 2 || stage > 8) return;
    for (i = 0; i < ENM_PURSUERS_N && s->nPur < EF_PUR_N; ++i) {
        const EnmPursuer *e = &g_enmPursue.e[i];
        EfPurS *o;
        if (!e->used || e->stage != stage) continue;
        o = &s->pur[s->nPur++];
        o->id = e->id, o->type = (unsigned char)e->type, o->variant = (unsigned char)e->variant;
        o->misses = (unsigned char)(e->misses < 0 ? 0 : e->misses > 255 ? 255 : e->misses);
        o->flags = (unsigned char)((e->copy ? EFP_COPY : 0) | (e->ghost ? EFP_GHOST : 0) | (EfCaptureHere(e->id) ? EFP_HERE : 0) |
                                   (e->standing ? EFP_STANDING : 0));
    }
    if (g_enmQStage == stage && g_enmQRoom == room) {  // the followers on their way into this room
        for (i = 0; i < g_enmQN && i < ENM_FOLLOW_MAX && s->nQ < EF_Q_N; ++i) {
            const EnmFollower *f = &g_enmQ[i];
            EfQS *o;
            if (f->done) continue;
            o = &s->q[s->nQ++];
            o->id = f->id, o->type = (unsigned char)f->type, o->variant = (unsigned char)f->variant;
            o->flags = (unsigned char)((f->copy ? EFP_COPY : 0) | (f->ghost ? EFP_GHOST : 0));
            o->fromRoom = (signed char)f->fromRoom, o->age = g_enmClock - f->clock;
            memcpy(o->rec, f->rec, EF_REC);
        }
        if (s->nQ && g_enmDoorSet) s->doorSet = 1, memcpy(s->door, g_enmDoor, sizeof s->door);
    }
    if (g_enmGhostTagStage == stage)  // the ghosts let into this room
        for (i = 0; i < g_enmGhostTagN && i < ENM_FOLLOW_MAX && s->nTag < EF_TAG_N; ++i)
            if (g_enmGhostTag[i]) s->tag[s->nTag++] = g_enmGhostTag[i];
    for (i = 0; i < ENM_CW_N && s->nCw < EF_CW_N; ++i) {  // the copies that followed you (this world, this half)
        const EnmCw *e = &g_enmCw.e[i];
        EfCwS *o;
        if (!e->used || (int)(e->key >> 17 & 0x1F) != stage || (int)(e->key >> 16 & 1) != half) continue;
        o = &s->cw[s->nCw++];
        o->key = e->key, o->cid = e->cid, o->room = (signed char)e->room, o->type = (unsigned char)e->type;
        o->variant = (unsigned char)e->variant, o->age = g_enmClock - e->clock;
        memcpy(o->rec, e->rec, EF_REC);
        if (e->room == room) {  // a copy here: its place and HP now (v3.60 EF360: + the ghost copies' place, + every copy's facing)
            const int ghost = EnmGhostType(e->type) != 0;  // v3.60 EF360
            const BYTE *t = ENM_FIND(e->cid), *w = t ? EnmWork(t) : NULL;
            if (w && (ghost ? EcGhostPlaceOk(*(const int *)(w + 0x3C)) : EnmStanding(*(const int *)(w + 0x3C)) && !ENM_DEAD(t)) &&
                EnmFinite3((const float *)w)) {
                __declspec(align(16)) float in[4], st[4], rot[4];
                const float hp = ghost ? -1.0f : ENM_HPSAFE(t, -1.0f);  // (a ghost copy's HP and countdown stay its record's)
                in[0] = ((const float *)w)[0], in[1] = ((const float *)w)[1], in[2] = ((const float *)w)[2];
                in[3] = ((const float *)o->rec)[3];
                ENM_TO_REC(st, in);
                if (EnmFinite3(st)) {
                    memcpy(o->rec, st, 16);
                    ++g_ecCapPlaces, g_ecCapGhosts += ghost;                                // v3.60 EF360
                    if (EcRotOf(t, rot)) memcpy(o->rec + 0x10, rot, 16), ++g_ecCapFacing;  // v3.60 EF360: its facing
                }
                if (hp > 0.0f && hp < 1.0e9f) memcpy(o->rec + 0x28, &hp, 4);
            }
        }
    }
}
static void EfKeyOf(EfKey *k, const BYTE *blk)  // the image in 0x107CD70 (gSaveSlot), its enemy block at +0x6E0
{
    k->crc = EfCrc32(blk, 0x1B90, 0);
    k->time = *(const unsigned *)0x107CD74;
    k->stage = *(const int *)0x107CD84;
    k->room = *(const int *)0x107CD88;
}
static void EfOnSnapshot(const BYTE *blk)
{
    static unsigned char s_blob[EF_BLOB_MAX];
    EfKey k;
    int n, here = 0, i, wrote;
    EfCapture(&g_efCap);
    if (EfStateEmpty(&g_efCap)) return;  // (nobody pursues you: a load of this save is v3.49's, and nothing is lost)
    {   // v3.59 EN359: the followers' records the save filter left out (taken from the save's own copy, before it cleared them)
        int j;
        for (j = 0; j < g_efCap.nPur + g_efCap.nQ && g_efCap.nKr < EF_KR_N; ++j) {
            const unsigned id = j < g_efCap.nPur ? g_efCap.pur[j].id : g_efCap.q[j - g_efCap.nPur].id;
            EfKrS *o = &g_efCap.kr[g_efCap.nKr];
            int d, dup = 0;
            for (d = 0; d < g_efCap.nKr; ++d) dup |= *(const unsigned *)(g_efCap.kr[d].rec + 0x20) == id;
            if (!dup && RmStashGet(blk, id, o) && EfKrWanted(&g_efCap, id, *(const short *)(o->rec + 0x26))) ++g_efCap.nKr;
        }
    }
    EfKeyOf(&k, blk);
    g_efCap.key = k;
    EfStoreLoad();
    if ((n = EfPack(&g_efCap, s_blob, sizeof s_blob)) == 0) return;
    EfStorePut(&k, s_blob, n, ++g_efStamp);
    wrote = EfStoreWrite();
    ++g_efSaves;
    for (i = 0; i < g_efCap.nPur; ++i) here += (g_efCap.pur[i].flags & EFP_HERE) != 0;
    if (LogQuota(&g_efQuotaSave, 300))
        Log("enemies: follow save: kept for this save (stage %d room %d, game time %u, key %08X): %d pursuer(s) (%d here, %d "
            "away), %d on their way here, %d ghost(s) let into this room, %d cop(ies) that followed you; side file %d entr(ies)%s%s",
            k.stage, k.room, k.time, k.crc, g_efCap.nPur, here, g_efCap.nPur - here, g_efCap.nQ, g_efCap.nTag, g_efCap.nCw,
            EfStoreCount(), wrote ? "" : " (not written: kept for this session)",
            g_efCap.nKr ? "; the records of randomized followers the save leaves out are kept with them" : "");  // v3.59 EN359
        if (g_ecCapPlaces && LogQuota(&g_efQuotaSave, 300))  // v3.60 EF360
            LogV("enemies: follow save: %d cop(ies) that followed you kept at their places now (%d ghost cop(ies); %d with their "
                 "facing)", g_ecCapPlaces, g_ecCapGhosts, g_ecCapFacing);
        if (g_efCap.nKr && LogQuota(&g_efQuotaSave, 300))
            LogV("enemies: follow save: %d record(s) of followers the Randomizer made as another type kept in the side file (the "
                 "save holds none of them)", g_efCap.nKr);
}
static const DWORD g_efSaveFn = 0x465410, g_efLoadFn = 0x464740;  // EnemyManagerSave / EnemyManagerLoad (stock, checked)
static void __cdecl EfMgrSave(void *dst)
{
    const int trial = g_edy && EdySaveBegin();  // v3.111.0 EDITOR E5: a save never holds what a trial changed
    __try {
        ((void(__cdecl *)(void *))g_efSaveFn)(dst);
    } __finally {
        if (trial) EdySaveEnd();
    }
    PcpMgrSave(dst);  // v3.62 EN362: the pinned copies' side file (pincopy.inc: its own tests and fault flag)
    if (dst == (void *)0x107D450) {  // v3.65 FIX1 R4: the seed in force kept under this image's key (randomizer.inc)
        __try {
            EfKey sk;
            EfKeyOf(&sk, (const BYTE *)dst);
            RzSeedOnSave(sk.crc, sk.time, sk.stage, sk.room);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            LogAnomaly("randomizer", "keeping the save's seed faulted: this save keeps none");
        }
    }
    if (g_efFault || !g_enmInstalled || g_enmFail || dst != (void *)0x107D450) return;
    __try {
        EfOnSnapshot((const BYTE *)dst);
    } __except (EnmFaultNote(GetExceptionInformation())) {
        g_efFault = 1;
        LogAnomaly("enemies", "the followers' side file faulted at a save (code %08lX at %p): off for this session (saves stay the "
                   "game's)", g_enmFaultCode, g_enmFaultAt);
    }
}

// ---------------------------------------------------------------- the load (0x4FC6ED) and the room load after it
static void EfOnApply(const EfKey *k)
{
    EfSlot *e;
    EnmLoadWatch("the save's apply");  // (Refined's state of the abandoned timeline goes, if no tick saw the load yet)
    g_efPendOn = 0, g_efPendTries = 0;
    if (!EnmFollowLive()) return;
    EfStoreLoad();
    if ((e = EfStoreFind(k)) == NULL) {
        ++g_efLoadsNone;
        if (LogQuota(&g_efQuotaLoad, 300))
            LogV("enemies: follow load: no followers kept for this save (stage %d room %d, game time %u, key %08X): nothing to "
                 "restore", k->stage, k->room, k->time, k->crc);
        return;
    }
    if (!EfUnpack(e->blob, e->n, &g_efPend) || !EfKeySame(&g_efPend.key, k)) {
        LogAnomaly("enemies", "the followers kept for this save (key %08X) do not read: nothing restored", k->crc);
        e->used = 0;
        return;
    }
    e->stamp = ++g_efStamp;  // (the newest again: not evicted soon; the file keeps its stamp until the next write)
    g_efKrBack = 0, g_efKrAll = g_efPend.nKr, g_efKrSaid = 0;  // v3.59 EN359: the kept records go back before any room load
    {
        const int monsters = EnmFollowTakesMonsters(g_enmFollow), victims = EnmFollowTakesVictims(g_enmFollow) && g_enmGhostOn;
        int j;
        for (j = 0; j < g_efPend.nKr; ++j) {
            const EfKrS *kr = &g_efPend.kr[j];
            const char *why = "";
            const int ghost = EnmGhostType(*(const short *)(kr->rec + 0x24));
            if (!(ghost ? victims : monsters)) why = "of a kind Enemies Follow takes no longer";
            else if (RmKeptBack(kr->rec, kr->type, kr->variant, kr->stockType, kr->stockVariant, &why)) {
                ++g_efKrBack;
                continue;
            }
            if (LogQuota(&g_efQuotaLoad, 300))
                LogV("enemies: follow load: the kept record of %08X (made as type %02X v%d) is not put back: %s",
                     *(const unsigned *)(kr->rec + 0x20), kr->type, kr->variant, why);
        }
    }
    g_efPendOn = 1;
    ++g_efLoadsFound;
    if (LogQuota(&g_efQuotaLoad, 300))
        Log("enemies: follow load: this save's followers are kept (stage %d room %d, key %08X): %d pursuer(s), %d on their way, "
            "%d ghost(s) let in, %d cop(ies): they come back at its room load", k->stage, k->room, k->crc, g_efPend.nPur,
            g_efPend.nQ, g_efPend.nTag, g_efPend.nCw);
}
static void __cdecl EfMgrLoad(void *src)
{
    EfKey k;
    int have = 0;
    if (!g_efFault && g_enmInstalled && !g_enmFail && src == (void *)0x107D450) {
        __try {
            EfKeyOf(&k, (const BYTE *)src);
            have = 1;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            have = 0;
        }
    }
    if (g_edy) EdyLoad();  // v3.111.0 EDITOR E5: a load ends a trial
    ((void(__cdecl *)(void *))g_efLoadFn)(src);
    PcpMgrLoad(src);  // v3.62 EN362: the pinned copies' side file (pincopy.inc: its own tests and fault flag)
    if (src == (void *)0x107D450) {  // v3.65 FIX1 R4: this save's seed back (randomizer.inc), before its room's plan
        __try {
            EfKey sk;
            EfKeyOf(&sk, (const BYTE *)src);  // (the image: EnemyManagerLoad reads it, never writes it)
            RzSeedOnLoad(sk.crc, sk.time, sk.stage, sk.room, SbSeedLoadWhere(sk.time, sk.stage, sk.room));  // v3.65 FIX2 R365P2A-WR-001: + its slot
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            LogAnomaly("randomizer", "putting a save's seed back faulted: the seed in force stays");
        }
    }
    if (!have) return;
    __try {
        EfOnApply(&k);
    } __except (EnmFaultNote(GetExceptionInformation())) {
        g_efFault = 1, g_efPendOn = 0;
        LogAnomaly("enemies", "the followers' side file faulted at a load (code %08lX at %p): off for this session", g_enmFaultCode,
                   g_enmFaultAt);
    }
}
// EnmWrap (the first __try, after the door pass): the staged followers come back at the saved stage / room's load. The
// world start may load another room first (room 0): the entry waits for up to 4 room loads.
static void EfRestoreAtLoad(int room)
{
    EfState *s = &g_efPend;
    const int stage = ENM_STAGE, half = ENM_HALF() ? 1 : 0;
    const int monsters = EnmFollowTakesMonsters(g_enmFollow), victims = EnmFollowTakesVictims(g_enmFollow) && g_enmGhostOn;
    const int copies = g_enmFollowCopies && EnmCopiesLive();
    int i, nPur = 0, here = 0, nQ = 0, nTag = 0, nCw = 0, noRec = 0, kind = 0;
    if (!g_efPendOn) return;
    if (s->key.stage != stage || s->key.room != room) {
        if (++g_efPendTries >= 4) {
            g_efPendOn = 0;
            Log("enemies: follow restore: the load went on to room %d:%d, not the saved %d:%d: its followers are not restored", stage,
                room, s->key.stage, s->key.room);
            Log("enemies: follow restore: followers restored 0 of %d (the load went to another room)", s->nPur + s->nQ);  // v3.59 EN359
        }
        return;
    }
    g_efPendOn = 0;
    g_efTagFilesKb = g_efTagFilesIn = g_efTagFilesBad = 0;  // v3.61 EF361
    if (!EnmFollowLive()) {
        Log("enemies: follow restore: Enemies Follow is off: this save's followers are not restored");
        Log("enemies: follow restore: followers restored 0 of %d (Enemies Follow is off)", s->nPur + s->nQ);  // v3.59 EN359
        return;
    }
#define EF_TAKES(copy, ghost) (((ghost) ? victims : monsters) && (!(copy) || copies))
    for (i = 0; i < s->nCw; ++i) {  // the copies' ledger first (the pursuers and the queue below find their entries)
        const EfCwS *c = &s->cw[i];
        EnmCw *e;
        if (!EF_TAKES(1, EnmGhostType(c->type))) {
            ++kind;
            continue;
        }
        if ((int)(c->key >> 17 & 0x1F) != stage || (int)(c->key >> 16 & 1) != half || !EnmIsCopyId(c->cid)) {
            ++noRec;
            continue;
        }
        EnmCwPut(&g_enmCw, c->key, c->cid, c->room, c->type, c->variant, c->rec);
        if ((e = EnmCwFind(&g_enmCw, c->key)) != NULL) e->clock = g_enmClock - (_finite(c->age) && c->age > 0.0f ? c->age : 0.0f);
        if (e) PcpLedgerPin(e);  // v3.64 CP364 (QA 19): pinned in its room at the save: the save's pinned record (pincopy.inc)
        if (c->room == room) EcRestoredNote(c->cid);  // v3.60 EF360: here when you saved: made at its record's spot
        ++nCw;
    }
    for (i = 0; i < s->nPur; ++i) {  // the pursuits
        const EfPurS *p = &s->pur[i];
        const int copy = (p->flags & EFP_COPY) != 0, ghost = (p->flags & EFP_GHOST) != 0, isHere = (p->flags & EFP_HERE) != 0;
        EnmPursuer *e;
        if (!EF_TAKES(copy, ghost)) {
            ++kind;
            continue;
        }
        if (!copy) {  // a monster or a ghost: the loaded save holds its record (else it comes back as placed, or is gone)
            const BYTE *r = ENM_RECFIND(p->id);
            if (!r || *(const short *)(r + 0x26) == 0 || *(const signed char *)(r + 0x36) != stage) {
                ++noRec;
                continue;
            }
        } else if (!EnmCwFind(&g_enmCw, EnmCopyKey(stage, half, p->id)) && EnmCopyRoomOf(p->id) != room) {
            ++noRec;  // (a copy away with no ledger entry would only be made at home)
            continue;
        }
        if (EnmPursueAdd2(&g_enmPursue, p->id, p->type, p->variant, stage, isHere ? g_enmDoorSerial : g_enmDoorSerial - 1, copy,
                          ghost) < 0)
            break;  // (the table is full: never with the save's own count)
        if ((e = EnmPursueFind(&g_enmPursue, p->id)) != NULL) {
            e->misses = p->misses, e->standing = (p->flags & EFP_STANDING) != 0, e->door = g_enmDoorSerial;
            if (!isHere) e->seen = 0;  // (not in this room visit)
        }
        ++nPur, here += isHere;
        if (isHere) EcRestoredNote(p->id);  // v3.60 EF360: with you when you saved: at its record's spot
        if (ghost && !copy && isHere && g_enmGhostTagN < ENM_FOLLOW_MAX) {  // with you when you saved: let in again
            int j, dup = 0;
            for (j = 0; j < g_enmGhostTagN; ++j) dup |= g_enmGhostTag[j] == p->id;
            if (!dup && EfTagFilesAtLoad(p->id, p->type, p->variant, stage, room))  // v3.61 EF361: only with its files here (QA 17)
                g_enmGhostTag[g_enmGhostTagN++] = p->id, ++nTag;
        }
    }
    for (i = 0; i < s->nQ; ++i) {  // the followers on their way through the door you came in by
        const EfQS *q = &s->q[i];
        const int copy = (q->flags & EFP_COPY) != 0, ghost = (q->flags & EFP_GHOST) != 0;
        if (!EF_TAKES(copy, ghost)) {
            ++kind;
            continue;
        }
        if (!EnmPursueFind(&g_enmPursue, q->id)) {  // (its pursuit was not restored: it stays where its record is)
            ++noRec;
            continue;
        }
        if (!copy) {
            const BYTE *r = ENM_RECFIND(q->id);
            if (!r || *(const signed char *)(r + 0x36) != stage || *(const signed char *)(r + 0x37) != q->fromRoom ||
                *(const short *)(r + 0x26) == 0 || *(const short *)(r + 0x26) == 0x0B) {
                ++noRec;
                continue;
            }
        }
        if (EnmQueueAdd(q->id, q->type, q->variant, q->fromRoom, copy, ghost, copy ? q->rec : NULL,
                        g_enmClock - (_finite(q->age) && q->age > 0.0f ? q->age : 0.0f)))
            ++nQ;
    }
    if (nQ) {
        g_enmQStage = stage, g_enmQRoom = room;
        if (s->doorSet && EnmFinite3(s->door)) memcpy(g_enmDoor, s->door, sizeof g_enmDoor), g_enmDoorSet = 1;
    }
    if (victims)
        for (i = 0; i < s->nTag && g_enmGhostTagN < ENM_FOLLOW_MAX; ++i) {  // the ghosts let in when you saved, not in yet
            const BYTE *r = ENM_RECFIND(s->tag[i]);
            int j, dup = 0;
            // v3.60 EF360 (LOGCHECK_v359 5): a tag whose pursuit ended before the save (Enemy Pursuit) but whose ghost was in
            // this room comes back too (v3.50 - v3.59 dropped it: the room rule then kept that ghost out)
            if (!r || *(const signed char *)(r + 0x36) != stage ||
                (!EnmPursueFind(&g_enmPursue, s->tag[i]) &&
                 (*(const signed char *)(r + 0x37) != room || *(const short *)(r + 0x26) == 0x0B)))  // (a pinned one: its Sword's rule)
                continue;
            if (*(const signed char *)(r + 0x37) == room) EcRestoredNote(s->tag[i]);  // v3.60 EF360
            for (j = 0; j < g_enmGhostTagN; ++j) dup |= g_enmGhostTag[j] == s->tag[i];
            if (!dup && EfTagFilesAtLoad(s->tag[i], *(const short *)(r + 0x24), *(const signed char *)(r + 0x33), stage, room))  // v3.61 EF361 (QA 17)
                g_enmGhostTag[g_enmGhostTagN++] = s->tag[i], ++nTag;
        }
    if (nTag) g_enmGhostTagStage = stage;
#undef EF_TAKES
    ++g_efRestores;
    Log("enemies: follow restore: room %d:%d after a load: %d pursuer(s) back (%d here with you, %d away), %d on their way here, "
        "%d ghost(s) let in, %d cop(ies) in the ledger; left out: %d without their record (the save filter, or gone), %d of a "
        "kind Enemies Follow %s takes no longer", stage, room, nPur, here, nPur - here, nQ, nTag, nCw, noRec, kind,
        kGpName[GP_FOLLOW][g_enmFollow >= 0 && g_enmFollow < ENM_FOLLOW_N ? g_enmFollow : 0]);
    if (nTag || g_efTagFilesBad)  // v3.61 EF361 (QA 17): the ghosts let in again come with their files
        Log("enemies: follow restore: room %d:%d after a load: %d ghost(s) let in with their files here (%d had theirs read now, %d KB), "
            "%d left out (their files cannot be loaded here)", stage, room, nTag, g_efTagFilesIn, g_efTagFilesKb, g_efTagFilesBad);
    {   // v3.59 EN359: one line a load: the beings (pursuers, and those on their way not pursuing) back of those saved
        int j, m = s->nPur, back = nPur;
        for (j = 0; j < s->nQ; ++j) {
            int d, dup = 0;
            for (d = 0; d < s->nPur; ++d) dup |= s->pur[d].id == s->q[j].id;
            if (!dup) ++m, back += EnmPursueFind(&g_enmPursue, s->q[j].id) != NULL;
        }
        Log("enemies: follow restore: followers restored %d of %d (%d of %d record(s) of randomized followers put back from the side "
            "file)", back > m ? m : back, m, g_efKrBack, g_efKrAll);
        g_efKrSaid = 1;
    }
}

// ---------------------------------------------------------------- install (EnemiesInstall, after the core set)
static void EfInstall(void)
{
    // SaveSnapshotBuild: push 107D450h; mov [107CDA4],6E0h; call 465410 (EnemyManagerSave)
    static const Site kSave = { 0x4FC195, { 0x68, 0x50, 0xD4, 0x07, 0x01, 0xC7, 0x05, 0xA4, 0xCD, 0x07, 0x01, 0xE0, 0x06, 0x00, 0x00,
                                            0xE8, 0x67, 0x92, 0xF6, 0xFF }, 20 };
    // SaveSnapshotApply: mov eax,[107CDA4]; lea ecx,[eax+107CD70h]; push ecx; call 464740 (EnemyManagerLoad)
    static const Site kLoad = { 0x4FC6E1, { 0xA1, 0xA4, 0xCD, 0x07, 0x01, 0x8D, 0x88, 0x70, 0xCD, 0x07, 0x01, 0x51, 0xE8, 0x4E, 0x80,
                                            0xF6, 0xFF }, 17 };
    // the two callees' entries (called, never patched)
    static const Site kFns[2] = {
        { 0x465410, { 0x55, 0x8B, 0xEC, 0x81, 0xEC, 0x00, 0x01, 0x00, 0x00 }, 9 },
        { 0x464740, { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08 }, 6 },
    };
    // v3.60 EF360: EnemyGetRotationPtr (called by EfCapture, never patched): mov eax,[esp+4]; movsx ecx,word [eax+414h]; ...
    static const Site kRot = { 0x45CE10, { 0x8B, 0x44, 0x24, 0x04, 0x0F, 0xBF, 0x88, 0x14, 0x04, 0x00, 0x00, 0x85, 0xC9, 0x7E, 0x17,
                                           0x83, 0xF9, 0x13, 0x7D, 0x12 }, 20 };
    GpPatch set[2];
    const char *why = NULL;
    g_ecRotFn = SiteOk(&kRot);  // v3.60 EF360
    if (!g_ecRotFn)
        Log("enemies: 0045CE10 is not the game's code (another mod?): the copies that followed you keep their place at a save, "
            "not their facing");
    sprintf_s(g_efPath, sizeof g_efPath, "%ssave\\SH4Refined_follow.dat", g_dir);
    sprintf_s(g_efTmp, sizeof g_efTmp, "%ssave\\SH4Refined_follow.tmp", g_dir);
    if (!g_iniFallback) g_efIniOn = GetPrivateProfileIntA("Gameplay", "FollowSaveFile", 1, g_iniPath) != 0;
    if (!g_efIniOn) why = "off ([Gameplay] FollowSaveFile=0)";
    else if (!SiteOk(&kSave) || !SiteOk(&kLoad) || !SiteOk(&kFns[0]) || !SiteOk(&kFns[1]))
        why = "NOT in (004FC1A4 / 004FC6ED or their callees differ from the GOG v7 exe: another mod?)";
    else {
        GpBranch(&set[0], 0x4FC1A4, 0xE8, EfMgrSave, 5);
        GpBranch(&set[1], 0x4FC6ED, 0xE8, EfMgrLoad, 5);
        g_efSiteOn = GpApplyAll(set, 2, "enemies (the followers' side file)");
        if (!g_efSiteOn) why = "NOT in (a write failed: rolled back)";
    }
    Log("enemies: followers across saves %s%s%s; Enemy Pursuit %s (memory %.0f s, doors away %d; Relentless = v3.49)",
        why ? why : "in (snapshot 004FC1A4, load 004FC6ED; side file ", why ? "" : g_efPath, why ? "" : ")",
        EfPursuitNameOf((int)g_enmPursuit), EfMemorySec((int)g_enmPursuit) < 0.0f ? 0.0f : EfMemorySec((int)g_enmPursuit),
        EfMaxMisses((int)g_enmPursuit, g_enmKeepDoors));
    EcInstallSay();  // v3.60 EF360: the door chase by distance
    EfInstallSay361();  // v3.61 EF361: FollowDownWait, the ghosts' files
}
