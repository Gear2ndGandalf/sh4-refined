// ================================================================ v3.105.0 PLACES: a pack's place lists (custom\<pack>\places\*.patch.txt)
// A pack may move the enemies and things of the rooms: SH4 Unreal's editor writes the list, this file reads it. The pure
// rules (the file, the words it may touch, write and take back) are in places_sim.h. v3.110.0 EDITOR E1: a list may also take
// an enemy out, change what a plain pickup holds, an enemy kind's health / speeds / damages, and lock or open doors.
// - When: CuRescanNow (custom.inc: a frame end, the game thread, never inside a room's build): the first frame, every
//   Options exit, every change of the pack. The same files (name, size, time) as before: nothing is read or written.
// - What: only the words places_sim.h names, over the old bytes only, a file whole or not at all. The room scripts' stay
//   there; the game reads them at the next entry into the room. v3.110.0 EDITOR E1: the enemy table (.rdata: Poke) is read at a
//   birth (health) or at each use (speed, damage), a lock at each use of the door.
// - Back: before anything else is written, when the pack or its files are gone or changed, and at the dll's end; a word
//   that another writer changed since is left.
// - The Randomizer (its words stand in the scripts only while a room is built, over the pack's): Spawn Site leaves an
//   object with a number of a pack alone (PlcHolds: rzmon.inc, rzlooks.inc), Enemies may change who stands there; the
//   places its scan of the stage holds are read again after a change (rzmon.inc RmPlacesAgain).
//   v3.110.0 EDITOR E1: its scans compare a world with the stock counts, so they get the game's own number for an enemy taken
//   out and for a changed pickup (g_rzWas); then an enemy taken out is no source (PlcOut), a changed pickup is out of the
//   draw, and nothing promised is laid on a pickup that a pack holds in any way (randomizer.inc RzHeldMarks).
// - v3.110.0 EDITOR E1: Supply Drops' tiers come from the enemy table: made again after a change (drops.inc DropStatsAgain).
// - No such file: one empty folder listing at a re-read, an int test at a room load, nothing per frame.
#include "places_sim.h"
#ifndef PLC_MEM  // (test\places_test.c: the same addresses in its own image)
#define PLC_MEM ((BYTE *)(ULONG_PTR)PLC_LO)
#endif
#define PLC_FILES 64  // files of all packs in use (v3.117.0 PACKS: was 8)
static PlcMap *g_plcMap;     // while a list is in force
static PlcWord *g_plcW;      // the words in force, in the order written
// v3.117.0 PACKS: several mods at once. The mods with a place list, the first one wins for each thing (places_sim.h PlcHolder); PlcWord.mod = its number here
static char g_plcMod[CU_LAYER_MAX][CU_NAME_MAX];
static int g_plcModN;
static PlcWord *g_plcLost;   // the words of the lists that are not in force: a mod above holds their things (the editor must not lose them)
static int g_plcLostN;
static int g_plcN, g_plcOff;  // g_plcOff: faulted, off for the session
static PlcU64 g_plcKey;      // the files of the last reading (0 = none, or read again next time)
static volatile LONG g_plcLogQ;
static void RmPlacesAgain(void);  // rzmon.inc
static int (*g_plcTrial)(const char *why, int same);  // v3.111.0 EDITOR E5: set while the editor's trial stands in g_plcW (edplay.inc); returns 1 = it stays
static void DropStatsAgain(void);  // v3.110.0 EDITOR E1: drops.inc

static int PlcModOf(const char *name)  // v3.117.0 PACKS: its number, -1 = it has no place list in the last reading
{
    int i;
    for (i = 0; i < g_plcModN; ++i)
        if (!CuStrICmp(g_plcMod[i], name)) return i;
    return -1;
}
static int __cdecl PlcByVa(const void *a, const void *b)
{
    const unsigned x = ((const PlcWord *)a)->va, y = ((const PlcWord *)b)->va;
    return x < y ? -1 : x > y;
}
// v3.117.0 PACKS: every word of one mod's lists, in force or not (PlcWord.out), in address order; -1 = more than cap. Not while a trial stands in g_plcW
static int PlcWordsOf(int mod, PlcWord *out, int cap)
{
    int i, k, n = 0;
    for (k = 0; k < 2; ++k) {
        const PlcWord *const w = k ? g_plcLost : g_plcW;
        const int all = k ? g_plcLostN : g_plcN;
        for (i = 0; i < all; ++i) {
            if (w[i].mod != mod) continue;
            if (n >= cap) return -1;
            out[n++] = w[i];
        }
    }
    qsort(out, n, sizeof *out, PlcByVa);
    return n;
}
static int PlcHolds(unsigned va) { return g_plcN && PlcMapHeld(g_plcMap, va); }  // va = any word of an object
// v3.110.0 EDITOR E1: the word at va is a pack's number of this kind (PLK_*)
static int PlcIsOf(unsigned va, unsigned kind)
{
    const unsigned f = g_plcN ? PlcField(g_plcMap, va) : 0;
    return (f & PLC_FORCE) && PLK_OF(f) == kind;
}
static int PlcOut(unsigned va) { return PlcIsOf(va, PLK_THERE); }        // va = an enemy's level word: a pack took it out
static int PlcItemHeld(unsigned va) { return PlcIsOf(va, PLK_ITEM); }    // va = a pickup's item word: a pack chose the item
static int PlcWas(unsigned va, unsigned *v)  // rando_sim.h g_rzWas: the game's own number where a pack's stands (never for places)
{
    int i;
    if (PlcOut(va)) return *v = 0x1Fu, 1;  // (PlcMapMake: a level word is a field only with this number)
    if (PlcItemHeld(va))
        for (i = 0; i < g_plcN; ++i)
            if (g_plcW[i].va == va) return *v = g_plcW[i].was, 1;
    return 0;
}
static int PlcPutGame(unsigned char *at, unsigned va, unsigned v)  // .data plainly, the enemy table (.rdata) through Poke
{
    if (va < PLC_STAT_HI) return Poke(va, &v, 4);
    *(volatile unsigned *)at = v;
    return 1;
}
static int PlcStatsIn(void)  // numbers of the enemy table in force
{
    int i, n = 0;
    for (i = 0; i < g_plcN; ++i) n += g_plcW[i].va < PLC_STAT_HI;
    return n;
}
static void PlcOutSay(int stage, int room, int n)
{
    if (n && LogQuota(&g_plcLogQ, 200)) Log("places: room %d:%d: %d enemy(ies) taken out by a pack: Enemies, Spawn Site and Copies leave the spot alone", stage, room, n);
}
static void PlcKeptSay(int stage, int room, int n)
{
    if (n && LogQuota(&g_plcLogQ, 200)) Log("places: room %d:%d: %d enemy(ies) placed by a pack: Spawn Site leaves them there", stage, room, n);
}
static int PlcExe(unsigned *size, PlcU64 *mark)  // this exe's file, read once
{
    static unsigned s_size;
    static PlcU64 s_mark;
    if (!s_size) {
        WCHAR p[MAX_PATH];
        BYTE *buf = (BYTE *)malloc(65536);
        PlcU64 h = PLC_FNV0;
        DWORD n, all = 0;
        HANDLE f = INVALID_HANDLE_VALUE;
        const DWORD l = GetModuleFileNameW(g_exe, p, MAX_PATH);
#ifdef PLC_TEST_EXE
        MultiByteToWideChar(CP_ACP, 0, PLC_TEST_EXE, -1, p, MAX_PATH);
#endif
        if (buf && l && l < MAX_PATH) f = CreateFileW(p, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
        if (f != INVALID_HANDLE_VALUE) {
            const DWORD want = GetFileSize(f, NULL);
            while (ReadFile(f, buf, 65536, &n, NULL) && n) h = PlcFnv(h, buf, n), all += n;
            CloseHandle(f);
            if (all == want) s_size = all, s_mark = h;
        }
        free(buf);
    }
    *size = s_size, *mark = s_mark;
    return s_size != 0;
}
static int PlcTakeBack(void)  // returns the words left to another writer
{
    const int n = g_plcN;
    const int other = n ? PlcBack(PLC_MEM, g_plcW, n, PlcPutGame) : 0;
    g_plcN = 0;
    g_rzWas = NULL;  // v3.110.0 EDITOR E1
    free(g_plcW), g_plcW = NULL;
    free(g_plcMap), g_plcMap = NULL;
    free(g_plcLost), g_plcLost = NULL, g_plcLostN = 0;  // v3.117.0 PACKS
    return other;
}
static int PlcName(const char *s)  // (FindFirstFile's "*.patch.txt" also finds longer endings by the short name)
{
    const size_t n = strlen(s);
    return n > 10 && !_stricmp(s + n - 10, ".patch.txt");
}
typedef struct { char path[MAX_PATH]; DWORD size; int mod; } PlcFile;
static int PlcTakeIn(const PlcFile *f, PlcWord *w, PlcResult *r, int cap)  // v3.117.0 PACKS: a judged file: what a mod above holds is kept aside, the rest written
{
    const int n0 = g_plcN;
    int n, i, k;
    if (r->out) {
        for (i = 0; i < r->n; ++i)  // (two files of one mod for one number: the second is refused, as when nothing stands above the mod)
            for (k = 0; w[i].out && k < g_plcLostN; ++k)
                if (g_plcLost[k].va == w[i].va && g_plcLost[k].mod == w[i].mod) return r->why = PLC_TAKEN, r->line = w[i].line, r->at = w[i].va, 0;
        PlcWord *const l = (PlcWord *)realloc(g_plcLost, (g_plcLostN + r->out) * sizeof *l);
        if (!l) return r->why = PLC_ROOM, 0;
        g_plcLost = l;
    }
    n = PlcSplit(w, r->n, g_plcLost, &g_plcLostN);
    if (n > cap - n0) return r->why = PLC_ROOM, g_plcLostN -= r->out, 0;
    memcpy(g_plcW + n0, w, n * sizeof *w);
    g_plcN += n;  // (first: a fault while writing takes back what stands there)
    if (!PlcWrite(PLC_MEM, g_plcMap, g_plcW + n0, n, PlcPutGame)) return g_plcN = n0, g_plcLostN -= r->out, r->why = PLC_PAGE, 0;  // v3.110.0 EDITOR E1: (what was written is back)
    (void)f;
    return r->n = n, 1;
}
static void PlcOne(const PlcFile *f, int cap)  // one file: read, judged, written or refused, one line
{
    unsigned size;
    PlcU64 mark;
    PlcResult r;
    DWORD got = 0;
    BYTE *b = f->size <= PLC_FILE_MAX ? (BYTE *)malloc(f->size + 1u) : NULL;
    PlcWord *w = b ? (PlcWord *)malloc(cap * sizeof *w) : NULL;  // v3.117.0 PACKS
    memset(&r, 0, sizeof r);
    if (f->size > PLC_FILE_MAX) r.why = PLC_BIG;
    else if (!w || CheReadFile(f->path, (char *)b, f->size, &got) != 1 || got != f->size || !PlcExe(&size, &mark)) {
        Log("places: %s: refused: the file or this exe's own file cannot be read now", CuRel(f->path));
        g_plcKey = 0;  // (tried again at the next Options exit)
        free(b), free(w);
        return;
    } else if (PlcParseMod(b, got, size, mark, PLC_MEM, g_plcMap, w, cap, &r, f->mod, g_plcW, g_plcN)) {
        if (PlcTakeIn(f, w, &r, cap)) {
            Log("places: %s: taken: %d number(s) of %d thing(s) changed (places %d, turns %d, enemies taken out %d, pickups %d, enemy kinds' numbers %d, "
                "door locks %d); seen at the next entry into their rooms%s", CuRel(f->path), r.n, r.things, r.num[PLK_PLACE], r.num[PLK_TURN],
                r.num[PLK_THERE], r.num[PLK_ITEM], r.num[PLK_STAT], r.num[PLK_LOCK], r.num[PLK_STAT] + r.num[PLK_LOCK] ? ", locks, speed and damage at once" : "");
            if (r.out) Log("places: %s: %d number(s) of it are not in force: a mod above it in the list has changed the same things", CuRel(f->path), r.out);
        }
    }
    free(b), free(w);
    if (r.why) {
        char at[60];
        at[0] = 0;
        if (r.at) sprintf_s(at, sizeof at, "line %d, address %08X: ", r.line, r.at);
        else if (r.line) sprintf_s(at, sizeof at, "line %d: ", r.line);
        Log("places: %s: refused, nothing of it is written: %s%s", CuRel(f->path), at, kPlcWhy[r.why]);
    }
}
static void PlcReloadC(const char *why)
{
    static PlcFile s_f[PLC_FILES];
    PlcU64 key = PLC_FNV0;
    int k, i, n = 0, more = 0, was, stats;
    if (g_cuEnabled)
        for (k = 1; k < g_cuLayerN; ++k) {  // the packs in use (never the loose files)
            char dir[MAX_PATH];
            CuDirEnt *v = NULL;
            int nv;
            if (!CuJoin(dir, sizeof dir, g_cuLayer[k].dir, "places")) continue;
            nv = CuDirList(dir, "*.patch.txt", 0, &v);
            for (i = 0; i < nv; ++i) {
                if (!PlcName(v[i].name)) continue;
                if (n >= PLC_FILES) {
                    ++more;
                    continue;
                }
                if (!CuJoin(s_f[n].path, sizeof s_f[n].path, dir, v[i].name)) continue;
                s_f[n].mod = k - 1;  // v3.117.0 PACKS
                s_f[n].size = v[i].fd.nFileSizeHigh ? 0xFFFFFFFFu : v[i].fd.nFileSizeLow;
                key = PlcFnv(key, (const BYTE *)s_f[n].path, (unsigned)strlen(s_f[n].path) + 1u);
                key = PlcFnv(key, (const BYTE *)&s_f[n].size, 4);
                key = PlcFnv(key, (const BYTE *)&v[i].fd.ftLastWriteTime, sizeof v[i].fd.ftLastWriteTime);
                ++n;
            }
            free(v);
        }
    if (!n) key = 0;
    if (g_plcTrial && g_plcTrial(why, key == g_plcKey)) return;  // v3.111.0 EDITOR E5: another pack: the trial has ended, the old pack's numbers stand
    if (key == g_plcKey && (n || !g_plcN)) return;
    was = g_plcN, stats = PlcStatsIn();
    g_plcKey = key;
    if (was) {
        const int other = PlcTakeBack();
        Log("places: taken back (%s): %d number(s)%s", why, was - other, other ? "; some were changed by another writer since and are left" : "");
    }
    g_plcModN = 0;  // v3.117.0 PACKS: the mods by their place in the list
    if (n)
        for (k = 1; k < g_cuLayerN; ++k) strcpy_s(g_plcMod[g_plcModN++], CU_NAME_MAX, g_cuLayer[k].name);
    if (n) {
        unsigned start[PLC_STARTS];
        for (k = 0; k < PLC_STARTS; ++k) start[k] = RzScript(k % 13, k / 13);
        g_plcMap = (PlcMap *)malloc(sizeof *g_plcMap);
        if (g_plcMap && PlcMapMake(g_plcMap, PLC_MEM, start, PLC_STARTS)) {
            const int cap = g_plcMap->words;
            g_plcW = (PlcWord *)malloc(cap * sizeof *g_plcW);
            for (i = 0; i < n && g_plcW; ++i) PlcOne(&s_f[i], cap);
        }
        if (!g_plcW) Log("places: the room tables are not the game's own (or no memory): %d place list(s) not read", n);
        if (more) Log("places: %d more place list(s) not read: %d at most", more, PLC_FILES);
        if (!g_plcN) PlcTakeBack();  // (nothing in force: the memory goes)
        else g_rzWas = PlcWas;  // v3.110.0 EDITOR E1
    }
    if (was || g_plcN) RmPlacesAgain();
    if (stats || PlcStatsIn()) DropStatsAgain();  // v3.110.0 EDITOR E1
}
static void PlcReload(const char *why)  // custom.inc CuRescanNow
{
    if (g_exe != (HMODULE)0x400000 || g_plcOff) return;
    if (g_rzStack.depth > 0) {  // (a room is being built: the Randomizer's words stand there; not seen at a frame end)
        InterlockedCompareExchange(&g_cuRescanAsk, 1, 0);
        return;
    }
    __try {
        PlcReloadC(why);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_plcOff = 1;
        LogAnomaly("places", "faulted (code %08lX): place lists are off for this session", GetExceptionCode());
        __try {
            PlcTakeBack();
            RmPlacesAgain(), DropStatsAgain();
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            g_plcN = 0, g_rzWas = NULL;
        }
    }
}
static void PlcEnd(void)  // the dll's end (no log: at a process end its lock may be held)
{
    __try {
        if (g_plcN) PlcBack(PLC_MEM, g_plcW, g_plcN, PlcPutGame);
        g_plcN = 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
