// ================================================================ v3.113.0 NEW THINGS: a pack's own new enemies and pickups (custom\<pack>\places\new.things.txt)
// The file, the rooms, the ids and the save bits: newthings_sim.h. What others call: newthings_fwd.h. Test: test\newthings_host_test.c.
// - When the packs are read again (custom.inc, a frame end) the file is read. A refused one = no new things, one line; the pack's other files still work.
// - At a room load (enemies.inc EnmWrap): before the game's room script the files of the room's new kinds are read as for followers; right after the script, before
//   followers and Copies, each thing is judged at its place and made with the game's own calls. The game's descriptor is put back before the thing is made.
// - A new enemy has an id that EnmIsCopyId knows (its last digit 0 is no copy's): in no save, no record, no kill count. Follow, Copies' dead
//   ring and the copies' ledger leave it out (NthIsOurId). It stands at its place with full health whenever the room is entered.
// - Killed: NtTick sets its bit in the save's "taken" bits. A pickup is one of the room's fixed ones: the game asks and sets its bit itself.
// - v3.120.0 GHOST: a victim's ghost never dies (NtKilled). Under a Sword of Obedience it lies there at every return, as long as the game's table of Swords
//   (in every save) has its Sword here: NtMakeHeld lets the game's own create take it from its record. The record is kept in g_ntKept, over a save in
//   save\SH4Refined_pins.dat (pincopy.inc), whatever Enemy Copies says; without one it lies at its Sword. Only NtAfterC makes one of ours, never pincopy.inc.
// - Its own fault guard: a fault switches new things off for the session and touches neither Copies nor Follow.
// - No list: an int test at a room load, at a tick and at a re-read an empty folder listing.
#ifndef NT_TEST  // (test\newthings_host_test.c has its own game)
#define NT_BLOCK ((unsigned char *)(ULONG_PTR)NTH_BLOCK_VA)       // the "taken" bits
#define NT_DESC ((BYTE *)0x10A09E0)                               // the game's object descriptor, its cleared one, command 26's word
#define NT_CLEAR ((const BYTE *)0x10A0E80)
#define NT_TTYPE ((volatile short *)0x10A0E7C)
#define NT_OBJS (*(const BYTE *const volatile *)0x13D8200)        // the event objects: +4 task, +0x0C next, +0x22 item, +0x24 its bit
#define NT_LOADING() (*(volatile int *)0xFD5A74 != 0 || g_qsLoading)
#define NT_CHAIRSGONE() ((*(volatile const BYTE *)0x13D8143 & 0x40) != 0)  // v3.115.0 X3: story flag 0x51E: from then on world 7 has no Wheelchairs (0x4CC430)
#define NT_PINS ENM_PINS                                          // v3.120.0 GHOST: the game's Swords (newthings_sim.h NthPinAt)
#define NT_FLAG(n) ENM_FLAG(n)                                    // a story flag
#define NT_GAME() (g_exe == (HMODULE)0x400000)
// v3.115.0 X3: the stain a Wall Man draws on his wall is in this room (as EnmJfHere: the game's own getter, reads only). His draw reads it without
// a look, and a room without it is a crash (0x4C5570). Other bytes there than the game's own, or a fault: no Wall Man
static int NtWallPic(void)
{
    static const Site kPic[] = {
        { 0x4C53D0, { 0x83, 0xEC, 0x08, 0x53, 0x57, 0x8D, 0x5C, 0x24, 0x08, 0x8D, 0x7C, 0x24, 0x0C, 0xE8, 0x7E, 0xFF, 0xFF, 0xFF }, 18 },
        { 0x4C5500, { 0x8B, 0x44, 0x24, 0x04, 0x50, 0xE8, 0xC6, 0xE1, 0x0A, 0x00, 0x83, 0xC4, 0x04, 0x85, 0xC0, 0x75, 0x01, 0xC3 }, 18 } };
    __try {
        return SiteOk(&kPic[0]) && SiteOk(&kPic[1]) && ((void *(__cdecl *)(void))0x4C53D0)() != NULL;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
static int NtHitFree(void)  // the free hit shapes now (g_enmHitFree is not known at a room load: hitpool.inc counts at the ticks)
{
    return g_hpTickOff ? -1 : HpCountFree(*(const BYTE *const *)(ULONG_PTR)HP_STOCK_HEAD, HP_STOCK_BASE, HP_STOCK_N, (size_t)(ULONG_PTR)g_hpBlk, g_hpExtra);
}
#endif
#define NT_DESC_N 0x94
#define NT_NEAR 150.0f                                            // of the player's arrival: no enemy is made there
enum { NT_FROM_NONE, NT_FROM_PACK, NT_FROM_TRIAL };
typedef struct {
    NthThing t;
    unsigned id;               // of an enemy
    const unsigned char *task;
    int made, dead, pin;       // pin: v3.120.0 GHOST: its Sword stands here
    int lay;                   // v3.122.0 ANYGHOST: how it lies is kept (NtLayTick), since layAt
    float layAt;
    char why[120];             // "" = it was made
} NtOne;
static NthList g_ntPack, g_ntTrial, g_ntNone;
static int g_ntTrialOn, g_ntOff;
static NtOne g_ntRoom[2 * NTH_SLOTS];                             // the loaded room's entries
static int g_ntRoomN, g_ntRoomStage = -1, g_ntRoomNo = -1, g_ntRoomFrom, g_ntAlive;
static unsigned g_ntRoomId;                                       // the id of the list the room was built from
static unsigned g_ntKeys[ENM_EXTRA_MAX];                          // the whole files read for this room's new enemies
static int g_ntKeysN;
static PlcU64 g_ntKey;                                            // the files of the last reading (0 = none, or read again next time)
static volatile LONG g_ntLogQ, g_ntLogV;
static NthKept g_ntKept[NTH_PINS];                                // v3.120.0 GHOST: how ours lay under their Swords
static DWORD g_ntFaultCode;
static void *g_ntFaultAt;

static int NtFaultNote(EXCEPTION_POINTERS *e)
{
    g_ntFaultCode = e->ExceptionRecord->ExceptionCode, g_ntFaultAt = e->ExceptionRecord->ExceptionAddress;
    return EXCEPTION_EXECUTE_HANDLER;
}
static void NtFault(const char *where)
{
    if (g_ntOff) return;
    g_ntOff = 1, g_ntAlive = 0;
    LogAnomaly("new things", "%s faulted (code %08lX at %p): a pack's new enemies and pickups are off for this session", where, g_ntFaultCode, g_ntFaultAt);
}

// ---------------------------------------------------------------- the list in use
static int NtOff(void) { return g_ntOff || !g_enmInstalled; }
static const NthList *NtList(void) { return NtOff() ? &g_ntNone : g_ntTrialOn ? &g_ntTrial : &g_ntPack; }
static int NtTrialSet(const NthList *l)
{
    if (NtOff() || !l || l->n < 0 || l->n > NTH_MAX) return 0;
    g_ntTrial = *l;
    g_ntTrialOn = 1;
    return 1;
}
static void NtTrialEnd(void) { g_ntTrialOn = 0; }
static int NtWantsPool(void)
{
    const NthList *const l = NtList();
    int i;
    for (i = 0; i < l->n; ++i)
        if (l->t[i].sort == NTH_ENEMY) return 1;
    return 0;
}
static int NtBitNow(unsigned id, int sort, int world, int room, int slot)
{
    return NthMarkIs(NT_BLOCK, NTH_BLOCK_BYTES, id) && NthBitTest(NT_BLOCK, NTH_BLOCK_BYTES, sort, world, room, slot);
}
static int NtBit(const NthThing *t)  // for the room that is being built: before NthBlockSync another pack's bits count as clear
{
    return g_ntRoomFrom == NT_FROM_TRIAL ? NthBitTest(NT_BLOCK, NTH_BLOCK_BYTES, t->sort, t->world, t->room, t->slot)
                                         : NtBitNow(g_ntRoomId, t->sort, t->world, t->room, t->slot);
}
static const char *NtName(const NthThing *t)
{
    const int k = t->sort == NTH_ENEMY ? NthKindFind(t->type, t->look) : -1;
    const char *const s = t->sort == NTH_ENEMY ? (k < 0 ? NULL : kNthKinds[k].name) : NthItemText(t->item);
    return s ? s : "?";
}

// ---------------------------------------------------------------- v3.120.0 GHOST: under a Sword
// v3.121.0 NAMED: where Cynthia, Jasper, Richard and Andrew may be: the Randomizer's own guards decide (rzmon.inc RmStoryGuard), here are only the words.
// v3.122.0 ANYGHOST: no ghost waits for the story any more. The first line is for a game whose code for her or him is not the one we know
static const char *NtNamedWhy(const NthThing *t, int after)
{
    static char s[120];
    const char *f;
    switch (RmStoryGuard(t->type, t->look, t->world, t->room, after)) {
    case RMG_OK: return NULL;
    case RMG_CY_FLAG: case RMG_AN_FLAG: case RMG_AN_2DC: f = "another mod has changed the game here: %s has to wait for the story"; break;
    case RMG_LIVING: f = "%s is alive and with you, or in this room"; break;
    case RMG_STOCK: f = "the game has a place of its own for %s in this room"; break;
    case RMG_EVENT: f = "the story shows the real %s in this room"; break;
    case RMG_LIVE: f = "%s is in the room already"; break;
    case RMG_BOSS: f = "this is the room of a boss: no %s here"; break;
    case RMG_PRISON: f = "on Easy the game keeps ghosts out of this room: no %s"; break;
    case RMG_CY_ROOM: case RMG_RI_ROOM: f = "the story needs this room without another %s"; break;
    default: f = "the game's list of this world cannot be read: no %s"; break;
    }
    _snprintf_s(s, sizeof s, _TRUNCATE, f, NtName(t));
    return s;
}
// after: 0 = before the game's script (are its files wanted?), 1 = right after it: who is in the room counts too
static const char *NtStoryWhy(const NthThing *t, int after)  // NULL = the story has nothing against it
{
    return t->sort == NTH_ENEMY && NthNamedKind(t->type, t->look) ? NtNamedWhy(t, after) : NULL;
}
// v3.122.0 ANYGHOST: every make of ours. The create of one of ours leaves the story flags as they were (NthFlagOf). The game itself never makes ours again
// (0x4852B0, 0x4853A0 need a record of it in the game's table): EnmPurgeCopyRecords takes those out at each room load and each tick, and only a room's end
// (before a load) and a save (it stands there still) write one
static BYTE *NtCreate(const NthThing *t, BYTE *d, int room, unsigned id)
{
    const int f = t->sort == NTH_ENEMY ? NthFlagOf(t->type, t->look, t->world) : 0;
    const int was = f ? NthFlagHold(NT_FLAGS, f, NthFlagAsked(f)) : 1;
    BYTE *task = NULL;
    __try {
        task = ENM_CREATE(d, room, id);
    } __finally {
        if (f) NthFlagBack(NT_FLAGS, f, was);
    }
    if (!was && LogQuota(&g_ntLogV, 300)) LogV("new things: room %d:%d: the make of %s left story flag %X as it was: %s", t->world, room, NtName(t), f, NT_FLAG(f) ? "SET, it was clear" : "clear");
    return task;
}
// v3.122.0 ANYGHOST: a Sword into Andrew in world 4 before story flag 2DC plays the scene "Andrew pinned" (0x4CE050: flag 2DC, item 0x64). The game asks for it once, at
// the end of the Sword's move (0x543797: is the word 0x13D67E0, whom it was used on, 14?), and wrote that word at the move's beginning, a second or more before.
// For ours the word is made 0 in between; nothing else reads it. No code is changed; if that place is not the game's own, Andrew keeps to the story there
#ifndef NT_TEST
#define NT_SWORD_TYPE (*(volatile int *)(ULONG_PTR)0x13D67E0)            // gSwordGhostType
#define NT_SWORD_TASK (*(const BYTE *const volatile *)(ULONG_PTR)0x10A4EE0)  // sSwordTarget
static int NtPinQuiet(void)
{
    static const Site kAsk = { 0x543797, { 0x83, 0x3D, 0xE0, 0x67, 0x3D, 0x01, 0x0E, 0x75, 0x05, 0xE8, 0xAB, 0xA8, 0xF8, 0xFF, 0x89, 0x35, 0xE0, 0x4E, 0x0A, 0x01 }, 20 };
    return SiteOk(&kAsk);
}
#endif
static void NtSwordTick(void)
{
    const BYTE *t;
    if (NT_SWORD_TYPE != 14 || ENM_STAGE != 4 || NT_FLAG(0x2DC) || (t = NT_SWORD_TASK) == NULL || !NthIsOurId(ENM_ID(t))) return;
    NT_SWORD_TYPE = 0;
    if (LogQuota(&g_ntLogQ, 400)) Log("new things: room %d:%d: a Sword of Obedience into a pack's Andrew: the story's scene of him is not played", ENM_STAGE, ENM_ROOM);
}
static void NtRecordGone(const unsigned char *r)  // the game's record of one of ours is about to be deleted
{
    if (!NthGhostKind(NthRecShort(r, 0x24)) || NthKeptPut(g_ntKept, NT_PINS, r, g_enmClock) || NthRecShort(r, 0x26) != NTH_PINNED) return;
    if (LogQuota(&g_ntLogQ, 400)) Log("new things: room %d:%d: ghost %08X lay under a Sword that is not there any more, or never got a place (the game has 18): it stands when you come back", r[0x36], r[0x37], NthRecId(r));
}
static void NtKeptClear(void) { memset(g_ntKept, 0, sizeof g_ntKept); }
static void NtKeptBack(const unsigned char *r) { NthKeptPut(g_ntKept, NT_PINS, r, g_enmClock); }
static int NtKeptRec(unsigned id, int world, unsigned char *r)
{
    const int k = NthKeptFind(g_ntKept, id, world);
    return k < 0 ? 0 : (memcpy(r, g_ntKept[k].rec, NTH_REC), 1);
}
static int NtSwordAt(int room, int slot)
{
    const unsigned id = NthEnemyId(room, slot);
    int w, r;
    for (w = 2; id && w <= 8; ++w)
        for (r = 1; r < NTH_ROOMS; ++r)  // (also one that the story has put into another room)
            if (NthPinAt(NT_PINS, id, w, r) >= 0) return 1;
    return 0;
}

// ---------------------------------------------------------------- the file
static void NtReadFile(const char *path, DWORD size)
{
    static NthList l;
    NthResult r = { NTH_BIG, 0 };
    DWORD got = 0;
    BYTE *b = size <= NTH_FILE_MAX ? (BYTE *)malloc(size + 1u) : NULL;
    int good = 0;
    if (size <= NTH_FILE_MAX) {
        if (!b || CheReadFile(path, (char *)b, size, &got) != 1 || got != size) {
            Log("new things: %s: refused: the file cannot be read now", CuRel(path));
            g_ntKey = 0;  // (tried again at the next Options exit)
            free(b);
            return;
        }
        good = NthRead(b, got, &l, &r);
    }
    free(b);
    if (good) {
        int i, e = 0;
        for (i = 0; i < l.n; ++i) e += l.t[i].sort == NTH_ENEMY;
        g_ntPack = l;
        Log("new things: %s: taken: %d new enemy(ies), %d new pickup(s) (pack id %08X); seen at the next entry into their rooms", CuRel(path), e, l.n - e, l.id);
    } else if (r.line) {
        Log("new things: %s: refused, nothing of it is made: line %d: %s", CuRel(path), r.line, kNthWhy[r.why]);
    } else {
        Log("new things: %s: refused, nothing of it is made: %s", CuRel(path), kNthWhy[r.why]);
    }
}
static void NtReloadC(const char *why)
{
    static char s_path[MAX_PATH];
    DWORD size = 0;
    PlcU64 key = 0;
    int k, i, more = 0;
    if (g_cuEnabled)
        for (k = 1; k < g_cuLayerN; ++k) {  // the packs in use (never the loose files), the first with such a file
            char dir[MAX_PATH];
            CuDirEnt *v = NULL;
            int nv;
            if (!CuJoin(dir, sizeof dir, g_cuLayer[k].dir, "places")) continue;
            nv = CuDirList(dir, "new.things.txt", 0, &v);
            for (i = 0; i < nv; ++i) {
                if (_stricmp(v[i].name, "new.things.txt")) continue;
                if (key) {
                    ++more;
                    continue;
                }
                if (!CuJoin(s_path, sizeof s_path, dir, v[i].name)) continue;
                size = v[i].fd.nFileSizeHigh ? 0xFFFFFFFFu : v[i].fd.nFileSizeLow;
                key = PlcFnv(PLC_FNV0, (const BYTE *)s_path, (unsigned)strlen(s_path) + 1u);
                key = PlcFnv(key, (const BYTE *)&size, 4);
                key = PlcFnv(key, (const BYTE *)&v[i].fd.ftLastWriteTime, sizeof v[i].fd.ftLastWriteTime);
            }
            free(v);
        }
    if (key == g_ntKey && (key || !g_ntPack.id)) return;
    g_ntKey = key;
    if (g_ntPack.id) Log("new things: let go (%s): %d thing(s); those in this room stay until you leave it", why, g_ntPack.n);
    memset(&g_ntPack, 0, sizeof g_ntPack);
    if (key) NtReadFile(s_path, size);
    if (more) Log("new things: %d more pack(s) have new things: only the first pack's are made", more);
}
static void NtReload(const char *why)
{
    if (!NT_GAME() || g_ntOff) return;
    if (g_rzStack.depth > 0) {  // (a room is being built, as PlcReload)
        InterlockedCompareExchange(&g_cuRescanAsk, 1, 0);
        return;
    }
    __try {
        NtReloadC(why);
    } __except (NtFaultNote(GetExceptionInformation())) {
        NtFault("reading the pack");
    }
}

// ---------------------------------------------------------------- the room load, before the game's script: who is of this room, and their files
static void NtWhyPut(NtOne *o, const char *why) { _snprintf_s(o->why, sizeof o->why, _TRUNCATE, "%s", why && why[0] ? why : "?"); }
static int NtVisit(int stage) { return stage >= 2 && stage <= 5 && ENM_HALF() ? 2 : 1; }
static void NtBeforeC(int room)
{
    const NthList *const l = NtList();
    const int stage = ENM_STAGE;
    int i, k, visit;
    g_ntRoomN = g_ntAlive = g_ntKeysN = 0;
    g_ntRoomStage = stage, g_ntRoomNo = room, g_ntRoomId = l->id;
    g_ntRoomFrom = NtOff() ? NT_FROM_NONE : g_ntTrialOn ? NT_FROM_TRIAL : l->id ? NT_FROM_PACK : NT_FROM_NONE;
    if (stage < 2 || stage > 8 || room <= 0) g_ntRoomFrom = NT_FROM_NONE;
    if (g_ntRoomFrom == NT_FROM_NONE) return;
    visit = NtVisit(stage);
    for (i = 0; i < l->n && g_ntRoomN < 2 * NTH_SLOTS; ++i) {
        const NthThing *const t = &l->t[i];
        NtOne *const o = &g_ntRoom[g_ntRoomN];
        if (t->world != stage || t->room != room || (t->visit && t->visit != visit)) continue;
        memset(o, 0, sizeof *o);
        o->t = *t;
        o->id = t->sort == NTH_ENEMY ? NthEnemyId(room, t->slot) : 0;
        ++g_ntRoomN;
    }
    for (i = 0; i < g_ntRoomN; ++i) {  // each kind once
        NtOne *const o = &g_ntRoom[i];
        int kb = 0, n0, v[10];
        if (o->t.sort != NTH_ENEMY || NtBit(&o->t)) continue;
        NthValues(&o->t, v);
        if (NthJudge(NTH_ENEMY, v) || (o->t.type == 7 && !RmGumGuard()) || NtStoryWhy(&o->t, 0)) continue;  // (NtJudge says it)
        for (k = 0; k < i; ++k)
            if (g_ntRoom[k].t.sort == NTH_ENEMY && g_ntRoom[k].made < 0 && g_ntRoom[k].t.type == o->t.type && g_ntRoom[k].t.look == o->t.look) break;
        o->made = -1;  // (its files were asked for; NtAfterC takes it back)
        if (k < i) {
            strcpy_s(o->why, sizeof o->why, g_ntRoom[k].why);
            continue;
        }
        n0 = g_enmExtraStage == stage && g_enmExtraRoom == room ? g_enmExtraN : 0;
        if (!EnmEnsureFiles(o->t.type, o->t.look, &kb)) {
            _snprintf_s(o->why, sizeof o->why, _TRUNCATE, "its files cannot be read here: %s", g_enmFilesWhy ? g_enmFilesWhy : "?");
            continue;
        }
        for (; n0 < g_enmExtraN && g_ntKeysN < ENM_EXTRA_MAX; ++n0) g_ntKeys[g_ntKeysN++] = g_enmExtra[n0];
        if (kb && LogQuota(&g_ntLogV, 300)) LogV("new things: room %d:%d: the files of the %s were read into the room (%d KB)", stage, room, NtName(&o->t), kb);
    }
}
static void NtBeforeScript(int room, int inBlock)
{
    static int s_done;
    const int again = !inBlock && s_done;
    s_done = inBlock;
    if (again) return;
    __try {
        NtBeforeC(room);
    } __except (NtFaultNote(GetExceptionInformation())) {
        NtFault("the room load (before the script)");
    }
}
static int NtBrought(int type, int look)
{
    unsigned keys[ENM_TYPE_KEYS];
    int i, k, n;
    if (!g_ntKeysN) return 0;
    n = EnmTypeKeys(type, look, keys, ENM_TYPE_KEYS);
    for (i = 0; i < n; ++i)
        for (k = 0; k < g_ntKeysN; ++k)
            if (keys[i] == g_ntKeys[k]) return 1;
    return 0;
}

// ---------------------------------------------------------------- after the script: judged, then made
static int NtFloorNear(const float *p, float *y)  // under it, or a little over it (the editor's rule: editor.inc EdeFloorNear)
{
    return NwFloor(NULL, p[0], p[1] - 60.0f, p[1] + 400.0f, p[2], y) || NwFloor(NULL, p[0], p[1] - 200.0f, p[1] - 60.0f, p[2], y);
}
static float NtTurn(int deg) { return (float)(deg > 180 ? deg - 360 : deg) * 0.01745329252f; }
static const char *NtPlaceWhy(const NthThing *t)  // NULL = it may stand there
{
    float p[3], pp[3], y;
    const int wall = t->sort == NTH_ENEMY && NthWallKind(t->type);  // v3.115.0 X3
    p[0] = (float)t->x, p[1] = (float)t->y, p[2] = (float)t->z;
    if (!g_gtWorldOk || !NwHasTree2()) return "the room's walls and floor cannot be asked";
    if (wall) {  // his place is on the wall: the floor before it counts
        const float a = NtTurn(t->turn);
        if (!NthWallAt(NwRay, NULL, p, a)) return "there is no wall right behind it";
        p[0] += sinf(a) * NTH_WALL_OUT, p[1] += NTH_WALL_HIGH, p[2] += cosf(a) * NTH_WALL_OUT;
    }
    if (!NtFloorNear(p, &y)) return "there is no floor at its place";
    if (t->sort == NTH_ITEM) return NwSolid(NULL, p[0], y - 8.0f, p[2]) == 1 ? "its place is inside a wall" : NULL;
    if (!SsFnsOk()) return "the room's walls and floor cannot be asked";
    p[1] = y;
    if (!wall) switch (SsMonTest(NULL, p)) {  // (a tight corner or somebody who stands there: the game's own places are like that too)
    case SSW_WALL: return "its place is inside a wall";
    case SSW_FLOOR: return "there is no floor at its place";
    }
    EnmPlayerPos(pp, 1);
    if (((float)t->x - pp[0]) * ((float)t->x - pp[0]) + ((float)t->z - pp[2]) * ((float)t->z - pp[2]) < NT_NEAR * NT_NEAR) return "you arrive too near to its place";
    return NULL;
}
static const char *NtSpaceWhy(int type)
{
    static char s_why[120];
    const LONG was = g_enmHitFree;
    int r;
    InterlockedExchange(&g_enmHitFree, NtHitFree());
    g_enmSpaceTick = 0;  // (the last one took some)
    r = EnmSpaceFor(type, 0);
    g_enmSpaceTick = 0;
    InterlockedExchange(&g_enmHitFree, was);
    if (r == ENM_SPACE_OK) return EvKeepsAll() || EnmCopyRecOk() ? NULL : "there is no space: the enemy records are full";
    _snprintf_s(s_why, sizeof s_why, _TRUNCATE, "there is no space: %s", kEnmSpaceWhy[r]);
    return s_why;
}
static BYTE *NtFreeRecord(void)
{
    BYTE *r = ENM_RECORDS;
    int i;
    for (i = 0; i < 64; ++i, r += NTH_REC)
        if (!*(const short *)(r + 0x26)) return r;
    return NULL;
}
static const char *NtJudge(const NtOne *o, int mgr, int boss)  // NULL = make it
{
    const NthThing *const t = &o->t;
    int v[10], r;
    if (NtBit(t)) return t->sort == NTH_ENEMY ? "it was killed" : "it was taken";
    NthValues(t, v);
    if ((r = NthJudge(t->sort, v)) != NTH_OK) return kNthWhy[r];  // (a trial's list; the file's was judged when it was read)
    if (t->sort == NTH_ITEM) {
        if (!DropModelResident(t->item)) return "its model is not in this room";
        if (!TpGateFreeAll(EnmFreeTasks(), g_tpN, ENM_FREE_TASKS, EnmTaskAll()) || EnmFreeActors() < ENM_FREE_ACTORS) return "the room is full";
        return NtPlaceWhy(t);
    }
    if (!g_enmSaveSite) return "a save could not be kept without it";
    if (!mgr) return "the game keeps enemies out of this room now";
    if (boss) return "a boss is in the room";
    if (t->type == 7 && !RmGumGuard()) return "Gum Heads need the crash guard, which is not in";
    {
        const char *const s = NtStoryWhy(t, 1);  // v3.120.0 GHOST
        if (s) return s;
    }
    if (o->why[0]) return o->why;  // (its files: NtBeforeC)
    if (!EnmLoadedHere(t->type, t->look)) return "its files are not in this room";
    if (t->type == 5 && !NtWallPic()) return "the picture for its wall is not in this room";  // v3.115.0 X3
    if (t->type == 6 && t->world == 7 && NT_CHAIRSGONE()) return "the story has taken the Wheelchairs away";
    if (ENM_FIND(o->id)) return "it stands there already";
    {
        const char *const s = NtSpaceWhy(t->type);
        if (s) return s;
    }
    if (o->pin) return NtFreeRecord() ? NULL : "there is no space: the enemy records are full";  // v3.120.0 GHOST: it lies where its Sword is, also when you arrive on top of it
    return NtPlaceWhy(t);
}
static void NtCmd1(int tag, DWORD a) { EnmCmd(tag, &a); }
static void NtDescribe(const NthThing *t, BYTE *d)  // the commands a room script would have for it; the game's descriptor is as before then, also after a fault
{
    BYTE save[NT_DESC_N];
    const short type = *NT_TTYPE;
    DWORD a[3];
    float f[3];
    memcpy(save, NT_DESC, NT_DESC_N);
    __try {
        memcpy(NT_DESC, NT_CLEAR, NT_DESC_N);
        *NT_TTYPE = 0;
        NtCmd1(1, t->sort == NTH_ENEMY ? 2u : 4u);
        if (t->sort == NTH_ENEMY) NtCmd1(7, t->type);
        f[0] = (float)t->x, f[1] = (float)t->y, f[2] = (float)t->z;
        memcpy(a, f, 12);
        EnmCmd(8, a);
        f[0] = NtTurn(t->turn);
        memcpy(a, f, 4);
        EnmCmd(9, a);
        if (t->sort == NTH_ENEMY) {
            NtCmd1(11, (DWORD)t->look << 8);
            NtCmd1(12, 0x1Fu);
        } else {
            NtCmd1(15, t->item);
            NtCmd1(18, 1u);
            NtCmd1(19, 5u);
            f[0] = 150.0f, f[1] = 100.0f;
            memcpy(a, f, 8);
            EnmCmd(20, a);
            NtCmd1(27, 30u + t->slot);  // (NthBit)
        }
        memcpy(d, NT_DESC, NT_DESC_N);
    } __finally {
        memcpy(NT_DESC, save, NT_DESC_N);
        *NT_TTYPE = type;
    }
}
static const BYTE *NtObject(const unsigned char *task, const NthThing *t)  // the pickup's event object while it lies there
{
    const BYTE *o = NT_OBJS;
    int guard = 0;
    for (; (ULONG_PTR)o >= 0x10000 && guard < 512; o = *(const BYTE *const *)(o + 0x0C), ++guard)
        if (*(const unsigned char *const *)(o + 4) == task) return *(const short *)(o + 0x22) == t->item && *(const short *)(o + 0x24) == 30 + t->slot ? o : NULL;
    return NULL;
}
// v3.120.0 GHOST: its Sword stands here: its record stands in the game's table while the game makes it, so the create lays it down by itself (gate 4: 0x464F20;
// EnmGatePin lets it in where the game's rule for ghosts and rooms says no). As enemies.inc EnmCopyFromStore does it for copies
static int NtMakeHeld(NtOne *o, int room)
{
    __declspec(align(16)) BYTE d[NT_DESC_N];
    __declspec(align(16)) float in[4], at[4];
    const int k = NthKeptFind(g_ntKept, o->id, o->t.world), p = NthPinAt(NT_PINS, o->id, o->t.world, room);
    const int kept = k >= 0 && NthRecShort(g_ntKept[k].rec, 0x24) == o->t.type && g_ntKept[k].rec[0x33] == o->t.look;
    const short type = *NT_TTYPE;
    BYTE rec[NTH_REC], *const slot = NtFreeRecord(), *r, *task;
    int i, state;
    if (!slot || p < 0) return 0;
    if (kept) {
        float cd, hp, mx = ENM_MAXHP(o->t.type, o->t.look);
        memcpy(rec, g_ntKept[k].rec, sizeof rec);
        memcpy(&hp, rec + 0x28, 4), memcpy(&cd, rec + 0x3C, 4);
        if (_finite(hp) && _finite(cd) && _finite(mx)) EnmGhostDecay(&cd, &hp, mx, ENM_DIFFICULTY(), g_enmClock - g_ntKept[k].clock);  // (as the game's own lie in its table)
        else hp = cd = 0.0f;
        memcpy(rec + 0x28, &hp, 4), memcpy(rec + 0x3C, &cd, 4), memset(rec + 0x38, 0, 4);
        memcpy(in, rec, 16);
        ENM_FROM_REC(at, in);
    } else {
        float y;
        memcpy(at, NT_PINS + NTH_PIN_SIZE * (unsigned)p + 0x10, 12), at[3] = 0.0f;
        if (!g_gtWorldOk || !NwHasTree2() || !_finite(at[0]) || !_finite(at[1]) || !_finite(at[2]) || !NtFloorNear(at, &y)) {
            NtWhyPut(o, "there is no floor under its Sword");
            return 0;
        }
        at[1] = y;
        ENM_TO_REC(in, at);
        NthLie(rec, &o->t, o->id, in, NtTurn(o->t.turn));
    }
    if (!_finite(at[0]) || !_finite(at[1]) || !_finite(at[2])) return 0;
    NtDescribe(&o->t, d);
    memcpy(d + 0x14, at, 12);
    __try {
        *NT_TTYPE = 0;
        memcpy(slot, rec, sizeof rec);
        NtCreate(&o->t, d, room, o->id);
    } __finally {
        *NT_TTYPE = type;
        for (i = 0, r = ENM_RECORDS; i < 64; ++i, r += NTH_REC)
            if (*(const short *)(r + 0x26) && NthRecId(r) == o->id) memset(r, 0, NTH_REC);  // (the create has deleted it already)
    }
    task = ENM_FIND(o->id);
    if (!task || !EnmWork(task) || (state = *(const int *)(EnmWork(task) + 0x3C)) == 0x10) return 0;
    if (k >= 0) g_ntKept[k].used = 0;  // (the game writes a new one when you leave)
    ++g_ntAlive, o->task = task;
    if (LogQuota(&g_ntLogQ, 400))
        Log("new things: room %d:%d: enemy %d, %s, is under its Sword of Obedience: made %s%s", o->t.world, room, o->t.slot, NtName(&o->t),
            kept ? "as it lay" : "at the Sword (how it lay is not known)", state == NTH_PINNED ? "" : ", but it does not lie there");
    return 1;
}
static int NtMake(NtOne *o, int room)
{
    __declspec(align(16)) BYTE d[NT_DESC_N];
    const short type = *NT_TTYPE;
    BYTE *task;
    if (o->pin) return NtMakeHeld(o, room);
    NtDescribe(&o->t, d);
    __try {
        *NT_TTYPE = 0;  // (0x52C900 gives it to a pickup's task; the stock ones have 0)
        task = NtCreate(&o->t, d, room, o->id);
    } __finally {
        *NT_TTYPE = type;
    }
    if (!task) return 0;
    if (o->t.sort == NTH_ITEM) {
        if (!NtObject(task, &o->t)) return 0;
    } else {
        task = ENM_FIND(o->id);
        if (!task || !EnmWork(task) || ENM_DEAD(task)) return 0;
        ++g_ntAlive;
    }
    o->task = task;
    return 1;
}
static void NtAfterC(int room)
{
    int i, mgr, boss = 0, made = 0;
    if (g_ntRoomFrom == NT_FROM_NONE || room != g_ntRoomNo || ENM_STAGE != g_ntRoomStage) return;
    if (g_ntRoomFrom == NT_FROM_PACK && NthBlockSync(NT_BLOCK, NTH_BLOCK_BYTES, g_ntRoomId) && LogQuota(&g_ntLogQ, 400))
        Log("new things: the pack %08X is new to this game: all its enemies and pickups are there", g_ntRoomId);
    if (!g_ntRoomN) return;
    mgr = ENM_MGR_ON() != 0;
    EnmListCount(&boss);
    for (i = 0; i < g_ntRoomN; ++i) {
        NtOne *const o = &g_ntRoom[i];
        const char *why;
        o->made = 0;
        o->pin = NthIsGhost(&o->t) && NthPinAt(NT_PINS, o->id, o->t.world, room) >= 0;  // v3.120.0 GHOST
        why = NtJudge(o, mgr, boss);
        if (!why && !NtMake(o, room)) why = o->why[0] ? o->why : "the game did not make it";
        if (why != o->why && why) NtWhyPut(o, why);
        if (!why) o->made = 1, o->why[0] = 0, ++made;
        if (LogQuota(&g_ntLogQ, 400))
            Log("new things: room %d:%d: %s %d, %s, at %d %d %d: %s%s", g_ntRoomStage, room, o->t.sort == NTH_ENEMY ? "enemy" : "pickup", o->t.slot, NtName(&o->t),
                o->t.x, o->t.y, o->t.z, why ? "not made: " : "made", why ? o->why : "");
    }
    LogV("new things: room %d:%d: %d of %d made%s", g_ntRoomStage, room, made, g_ntRoomN, g_ntRoomFrom == NT_FROM_TRIAL ? " (the editor's trial)" : "");
}
static void NtAfterScript(int room)
{
    if (NtOff()) return;
    __try {
        NtAfterC(room);
    } __except (NtFaultNote(GetExceptionInformation())) {
        NtFault("the room load (after the script)");
    }
}

// ---------------------------------------------------------------- the room that is loaded
static NtOne *NtFind(int sort, int world, int room, int slot)
{
    int i;
    if (world != g_ntRoomStage || room != g_ntRoomNo || ENM_STAGE != world || ENM_ROOM != room) return NULL;
    for (i = 0; i < g_ntRoomN; ++i)
        if (g_ntRoom[i].t.sort == sort && g_ntRoom[i].t.slot == slot) return &g_ntRoom[i];
    return NULL;
}
static const unsigned char *NtOwn(int sort, int world, int room, int slot)
{
    const NtOne *const o = NtFind(sort, world, room, slot);
    if (!o || o->made != 1 || o->dead) return NULL;
    __try {
        if (sort == NTH_ITEM) return NtObject(o->task, &o->t) ? o->task : NULL;
        {
            const BYTE *const t = ENM_FIND(o->id), *const w = t ? EnmWork(t) : NULL;
            return w && !EnmCopyKilled(*(const int *)(w + 0x20), *(const int *)(w + 0x3C)) ? t : NULL;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return NULL;
    }
}
static int NtNamedHere(int type, int look)  // v3.121.0 NAMED
{
    int i;
    if (!g_ntRoomN || g_ntOff || !NthNamedKind(type, look) || ENM_STAGE != g_ntRoomStage || ENM_ROOM != g_ntRoomNo) return 0;
    for (i = 0; i < g_ntRoomN; ++i) {
        const NtOne *const o = &g_ntRoom[i];
        if (o->t.sort == NTH_ENEMY && o->t.type == type && o->t.look == look && o->made == 1 && ENM_FIND(o->id)) return 1;
    }
    return 0;
}
static const char *NtWhy(int sort, int world, int room, int slot)
{
    const NtOne *const o = NtFind(sort, world, room, slot);
    return !o ? NULL : o->made == 1 ? "" : o->why[0] ? o->why : "new things are off";
}
// killed: as the game's own EnemyIsDead 0x45BB90 has it (but for a hidden one): down for good (0x0B), or lying with no health left (10). A Gum
// Head (7), a Twin Victim (8) and a dog (10) with no health left die whatever they do just then (none of them gets health back from 0, and the
// game counts them as killed when the room is left): it takes them a second, and a Quick Save in that second must hold the bit. A Hummer (3) gets
// health back while it flies, a Whitestool (2) never loses any: these two only by their state. v3.115.0 X3: and a Wall Man (5), a Wheelchair (6),
// a Tremer (9): the first two get health back too, and all three are in the state 0x0B as soon as they are down for good
static int NtKilled(const BYTE *w)
{
    const int type = *(const int *)(w + 0x20), cls = *(const int *)(w + 0x3C);
    return EnmCopyKilled(type, cls) || ((cls == 10 || type == 7 || type == 8 || type == 10) && !EnmGhostType(type) && EnmHpFromBlock(*(const float *const *)(w + 0x34), 1.0f) <= 0.0f);
}
// v3.122.0 ANYGHOST: Jasper before story flag 236 and Victim 04 before 23B: the game writes no record of them when you leave (0x47DFD0), and how ours lies under its
// Sword would be forgotten: it is kept while it lies there, once a second, by the same writer (pincopy.inc PcpLiveRecord)
static void NtLayTick(NtOne *o)
{
    const int f = o->t.sort == NTH_ENEMY && o->made == 1 ? NthFlagRec(o->t.type, o->t.look) : 0;
    const BYTE *t, *w;
    BYTE rec[NTH_REC];
    if (!f || NT_FLAG(f)) return;
    if ((t = ENM_FIND(o->id)) == NULL || (w = EnmWork(t)) == NULL || *(const int *)(w + 0x3C) != NTH_PINNED || NthPinAt(NT_PINS, o->id, o->t.world, o->t.room) < 0) {
        o->lay = 0;
        return;
    }
    if (o->lay && g_enmClock - o->layAt < 1.0f) return;
    if (PcpLiveRecord(t, o->id, o->t.type, rec) && NthKeptPut(g_ntKept, NT_PINS, rec, g_enmClock)) o->lay = 1, o->layAt = g_enmClock;
}
static void NtTickC(void)
{
    const BYTE *t = NULL;
    int i, n = 0;
    if (NT_LOADING() || ENM_STAGE != g_ntRoomStage || ENM_ROOM != g_ntRoomNo) return;
    if (g_ntRoomFrom == NT_FROM_TRIAL ? !g_ntTrialOn : !NthMarkIs(NT_BLOCK, NTH_BLOCK_BYTES, g_ntRoomId)) return;  // (the trial has ended here; another game's bits)
    for (i = 0; i < g_ntRoomN; ++i) NtLayTick(&g_ntRoom[i]);  // v3.122.0 ANYGHOST
    while ((t = ENM_NEXT(t)) != NULL && n++ < 96) {
        const BYTE *const w = EnmWork(t);
        unsigned id;
        if (PaIsMe(t) || !w || !NtKilled(w) || !NthIsOurId(id = ENM_ID(t))) continue;
        for (i = 0; i < g_ntRoomN; ++i) {
            NtOne *const o = &g_ntRoom[i];
            if (o->id != id || o->made != 1 || o->dead) continue;
            o->dead = 1, --g_ntAlive;
            NthBitSet(NT_BLOCK, NTH_BLOCK_BYTES, NTH_ENEMY, o->t.world, o->t.room, o->t.slot);
            if (LogQuota(&g_ntLogQ, 400)) Log("new things: room %d:%d: enemy %d, %s, was killed: it stays dead in this game", o->t.world, o->t.room, o->t.slot, NtName(&o->t));
        }
    }
}
static void NtTick(void)
{
    __try {
        NtSwordTick();  // v3.122.0 ANYGHOST: also after a fault elsewhere: ours may still stand there
    } __except (NtFaultNote(GetExceptionInformation())) {
        NtFault("the tick (the Sword)");
    }
    if (!g_ntAlive || g_ntOff) return;
    __try {
        NtTickC();
    } __except (NtFaultNote(GetExceptionInformation())) {
        NtFault("the tick");
    }
}
static int NtReturnC(int room)
{
    const NthList *const l = NtList();
    const int stage = ENM_STAGE;
    int r, s, n = 0;
    if (stage < 2 || stage > 8 || (g_ntTrialOn ? !room : !NthMarkIs(NT_BLOCK, NTH_BLOCK_BYTES, l->id))) return 0;
    for (r = room ? room : 1; r < NTH_ROOMS && (!room || r == room); ++r)
        for (s = 1; s <= NTH_SLOTS; ++s) {
            unsigned off;
            unsigned char mask;
            if (!NthBit(NTH_ENEMY, stage, r, s, &off, &mask) || !(NT_BLOCK[off] & mask)) continue;
            NT_BLOCK[off] &= (unsigned char)~mask;
            ++n;
        }
    if (n && LogQuota(&g_ntLogQ, 400)) Log("new things: Enemies Return: %d killed new enemy(ies) of %s %d stand again", n, room ? "room" : "world", room ? room : stage);
    return n;
}
static int NtReturn(int room)
{
    if (NtOff()) return 0;
    __try {
        return NtReturnC(room);
    } __except (NtFaultNote(GetExceptionInformation())) {
        NtFault("Enemies Return");
        return 0;
    }
}
