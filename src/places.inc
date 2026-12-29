// ================================================================ v3.105.0 PLACES: a pack's place lists (custom\<pack>\places\*.patch.txt)
// A pack may move the enemies and things of the rooms: SH4 Unreal's editor writes the list, this file reads it. The pure
// rules (the file, the words it may touch, write and take back) are in places_sim.h.
// - When: CuRescanNow (custom.inc: a frame end, the game thread, never inside a room's build): the first frame, every
//   Options exit, every change of the pack. The same files (name, size, time) as before: nothing is read or written.
// - What: only the x / y / z words of command 8 and the turn of command 9 in the room scripts, over the old bytes only, a
//   file whole or not at all. They stay in the scripts; the game reads them at the next entry into the room.
// - Back: before anything else is written, when the pack or its files are gone or changed, and at the dll's end; a word
//   that another writer changed since is left.
// - The Randomizer (its words stand in the scripts only while a room is built, over the pack's): Spawn Site leaves an
//   object with a number of a pack alone (PlcHolds: rzmon.inc, rzlooks.inc), Enemies may change who stands there; the
//   places its scan of the stage holds are read again after a change (rzmon.inc RmPlacesAgain).
// - No such file: one empty folder listing at a re-read, an int test at a room load, nothing per frame.
#include "places_sim.h"
#ifndef PLC_MEM  // (test\places_test.c: the same addresses in its own image)
#define PLC_MEM ((BYTE *)(ULONG_PTR)PLC_LO)
#endif
#define PLC_FILES 8  // files of all packs in use
static PlcMap *g_plcMap;     // while a list is in force
static PlcWord *g_plcW;      // the words in force, in the order written
static int g_plcN, g_plcOff;  // g_plcOff: faulted, off for the session
static PlcU64 g_plcKey;      // the files of the last reading (0 = none, or read again next time)
static volatile LONG g_plcLogQ;
static void RmPlacesAgain(void);  // rzmon.inc

static int PlcHolds(unsigned va) { return g_plcN && PlcMapHeld(g_plcMap, va); }  // va = the x, y or z word of a placement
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
    const int other = n ? PlcBack(PLC_MEM, g_plcW, n) : 0;
    g_plcN = 0;
    free(g_plcW), g_plcW = NULL;
    free(g_plcMap), g_plcMap = NULL;
    return other;
}
static int PlcName(const char *s)  // (FindFirstFile's "*.patch.txt" also finds longer endings by the short name)
{
    const size_t n = strlen(s);
    return n > 10 && !_stricmp(s + n - 10, ".patch.txt");
}
typedef struct { char path[MAX_PATH]; DWORD size; } PlcFile;
static void PlcOne(const PlcFile *f, int cap)  // one file: read, judged, written or refused, one line
{
    unsigned size;
    PlcU64 mark;
    PlcResult r;
    DWORD got = 0;
    BYTE *b = f->size <= PLC_FILE_MAX ? (BYTE *)malloc(f->size + 1u) : NULL;
    memset(&r, 0, sizeof r);
    if (f->size > PLC_FILE_MAX) r.why = PLC_BIG;
    else if (!b || CheReadFile(f->path, (char *)b, f->size, &got) != 1 || got != f->size || !PlcExe(&size, &mark)) {
        Log("places: %s: refused: the file or this exe's own file cannot be read now", CuRel(f->path));
        g_plcKey = 0;  // (tried again at the next Options exit)
        free(b);
        return;
    } else if (PlcParse(b, got, size, mark, PLC_MEM, g_plcMap, g_plcW + g_plcN, cap - g_plcN, &r)) {
        const int n0 = g_plcN;
        g_plcN += r.n;  // (first: a fault while writing takes back what stands there)
        PlcWrite(PLC_MEM, g_plcMap, g_plcW + n0, r.n);
        Log("places: %s: taken: %d number(s) of %d thing(s) changed; seen at the next entry into their rooms", CuRel(f->path), r.n, r.things);
    }
    free(b);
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
    int k, i, n = 0, more = 0, was;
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
                s_f[n].size = v[i].fd.nFileSizeHigh ? 0xFFFFFFFFu : v[i].fd.nFileSizeLow;
                key = PlcFnv(key, (const BYTE *)s_f[n].path, (unsigned)strlen(s_f[n].path) + 1u);
                key = PlcFnv(key, (const BYTE *)&s_f[n].size, 4);
                key = PlcFnv(key, (const BYTE *)&v[i].fd.ftLastWriteTime, sizeof v[i].fd.ftLastWriteTime);
                ++n;
            }
            free(v);
        }
    if (!n) key = 0;
    if (key == g_plcKey && (n || !g_plcN)) return;
    was = g_plcN;
    g_plcKey = key;
    if (was) {
        const int other = PlcTakeBack();
        Log("places: taken back (%s): %d number(s)%s", why, was - other, other ? "; some were changed by another writer since and are left" : "");
    }
    if (n) {
        unsigned start[PLC_STARTS];
        for (k = 0; k < PLC_STARTS; ++k) start[k] = RzScript(k % 13, k / 13);
        g_plcMap = (PlcMap *)malloc(sizeof *g_plcMap);
        if (g_plcMap && PlcMapMake(g_plcMap, PLC_MEM, start, PLC_STARTS)) {
            const int cap = 3 * g_plcMap->places + g_plcMap->turns;
            g_plcW = (PlcWord *)malloc(cap * sizeof *g_plcW);
            for (i = 0; i < n && g_plcW; ++i) PlcOne(&s_f[i], cap);
        }
        if (!g_plcW) Log("places: the room tables are not the game's own (or no memory): %d place list(s) not read", n);
        if (more) Log("places: %d more place list(s) not read: %d at most", more, PLC_FILES);
        if (!g_plcN) PlcTakeBack();  // (nothing in force: the memory goes)
    }
    if (was || g_plcN) RmPlacesAgain();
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
            RmPlacesAgain();
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            g_plcN = 0;
        }
    }
}
static void PlcEnd(void)  // the dll's end (no log: at a process end its lock may be held)
{
    __try {
        if (g_plcN) PlcBack(PLC_MEM, g_plcW, g_plcN);
        g_plcN = 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
