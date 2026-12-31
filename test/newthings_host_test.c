// v3.113.0 NEW THINGS: native test of the maker of a pack's new enemies and pickups (src\newthings.inc), with the real room load, dead scan, purge, Follow walk,
// Enemies Return, bone pool and save places of src\enemies.inc and the Randomizer's "is here" (newthings_slice.py). The game is a small one of the test's
// own: a list of beings, event objects, the "taken" bits, the descriptor. build: test\build_newthings_host_test.cmd
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <float.h>
#include "../src/newthings_fwd.h"
#include "../src/enemies_sim.h"
#include "../src/worldvisit_sim.h"
#include "../src/pools_sim.h"
#include "../src/rzmon_sim.h"
#include "../src/pincopy_sim.h"
static int g_fail, g_checks;
static void Chk(int ok, int line, const char *f, ...)  // (a function: CHECK stands in lists of steps)
{
    va_list a;
    ++g_checks;
    if (ok || ++g_fail > 60) return;
    va_start(a, f), printf("FAIL line %d: ", line), vprintf(f, a), printf("\n"), va_end(a);
}
#define CHECK(c, ...) Chk(!!(c), __LINE__, __VA_ARGS__)

// ================================================================ the small game
static char g_log[1 << 16];
static int g_logN, g_anom, g_logLevelT;
static void LogV_(const char *f, va_list a) { char b[1024]; _vsnprintf_s(b, sizeof b, _TRUNCATE, f, a); if (strlen(g_log) + strlen(b) + 2 < sizeof g_log) strcat(g_log, b), strcat(g_log, "\n"); ++g_logN; }
static void Log(const char *f, ...) { va_list a; va_start(a, f); LogV_(f, a); va_end(a); }
static void LogV(const char *f, ...) { va_list a; va_start(a, f); LogV_(f, a); va_end(a); }
static void LogAnomaly(const char *area, const char *f, ...) { va_list a; (void)area; ++g_anom; va_start(a, f); LogV_(f, a); va_end(a); }
static int LogQuota(volatile LONG *n, LONG max) { (void)n, (void)max; return 1; }
static int g_step, g_faultStep;  // each game call is a step; at g_faultStep it faults
static char g_trace[4096];
static void Step(void) { if (++g_step == g_faultStep) *(volatile int *)4 = 0; }
static void Tr(const char *s) { strcat(g_trace, s), strcat(g_trace, " "); }
static int g_stage, g_room, g_half, g_mgr = 1, g_loading;
static unsigned char g_block[NTH_BLOCK_BYTES + 16];
static BYTE g_desc[0x94], g_clear[0x94];
static short g_ttype;
typedef struct { BYTE raw[0x430]; int used; unsigned id; BYTE work[0x100]; int item; BYTE obj[0x50]; unsigned mode; } GTask;
static GTask g_task[96];
static BYTE *EnmWork(const BYTE *t) { return *(BYTE *const *)(t + 0x408); }
static BYTE *GNext(const BYTE *t)
{
    int i = t ? (int)((const GTask *)t - g_task) + 1 : 0;
    Step();
    for (; i < 96; ++i)
        if (g_task[i].used && !g_task[i].item) return g_task[i].raw;
    return NULL;
}
static BYTE *GFind(unsigned id)
{
    int i;
    Step();
    for (i = 0; i < 96; ++i)
        if (g_task[i].used && !g_task[i].item && g_task[i].id == id) return g_task[i].raw;
    return NULL;
}
static unsigned GId(const BYTE *t) { return ((const GTask *)t)->id; }
#define TYPE(t) (*(int *)(EnmWork(t) + 0x20))
#define CLS(t) (*(int *)(EnmWork(t) + 0x3C))
static GTask *GNew(unsigned id, int type)
{
    int i;
    for (i = 0; i < 96 && g_task[i].used; ++i) {}
    if (i == 96) return NULL;
    memset(&g_task[i], 0, sizeof g_task[i]);
    g_task[i].used = 1, g_task[i].id = id;
    *(BYTE **)(g_task[i].raw + 0x408) = g_task[i].work;
    TYPE(g_task[i].raw) = type;
    return &g_task[i];
}
static const BYTE *g_objs;
static void GObjs(void)  // the list of event objects
{
    int i;
    g_objs = NULL;
    for (i = 0; i < 96; ++i)
        if (g_task[i].used && g_task[i].item) {
            BYTE *o = g_task[i].obj;
            *(void **)(o + 4) = g_task[i].raw, *(const void **)(o + 0xC) = g_objs, *(short *)(o + 0x22) = (short)g_task[i].item;
            g_objs = o;
        }
}
#define ENM_STAGE g_stage
#define ENM_ROOM g_room
#define ENM_HALF() g_half
#define ENM_MGR_ON() (Step(), g_mgr)
#define ENM_NEXT(t) GNext(t)
#define ENM_FIND(id) GFind(id)
#define ENM_ID(t) GId(t)
#define ENM_DEAD(t) (CLS(t) == 0x0B)
#define ENM_RECORDS g_recs
#define ENM_RECDEL(r) memset(r, 0, 0x50)
#define ENM_CREATE(d, r, id) GCreate(d, r, id)
static BYTE g_recs[64 * 0x50];
// ---- v3.120.0 GHOST: the game's Swords, story flags, the room's origin
static BYTE g_pins[18 * 0x40];
static BYTE g_flag[512];
#undef NT_FLAGS  // (newthings_fwd.h has the game's)
#define NT_FLAGS ((volatile unsigned char *)g_flag)
static int g_anStock;                  // 1 = Andrew's jumps are not in: his create ends itself
static float g_enmClock;
#define NT_PINS g_pins
#define ENM_PINS ((const BYTE *)g_pins)
#define NT_FLAG(n) (g_flag[(n) >> 3] >> ((n) & 7) & 1)
#define ENM_MAXHP(t, v) (100.0f)
static int g_diff = 1;
#define ENM_DIFFICULTY() (g_diff)
#define ORIGIN 7000.0f
#define ENM_TO_REC(o, i) ((void)memcpy(o, i, 16), (o)[0] += ORIGIN)
#define ENM_FROM_REC(o, i) ((void)memcpy(o, i, 16), (o)[0] -= ORIGIN)
static int g_heldMade;                 // makes that found a record
#define REC(t) (EnmWork(t) + 0x80)     // how a ghost lies (the record it came from, or as Stab laid it)
static BYTE *GRecOf(unsigned id)
{
    int i;
    for (i = 0; i < 64; ++i)
        if (*(short *)(g_recs + 0x50 * i + 0x26) && *(unsigned *)(g_recs + 0x50 * i + 0x20) == id) return g_recs + 0x50 * i;
    return NULL;
}
// ---- commands and makes
typedef struct { int tag, n; DWORD a[4]; } GCmd;
static GCmd g_cmd[64];
static int g_cmdN;
static BYTE g_descWas[0x94];
static short g_ttWas;
static int g_makes, g_refuse, g_objLost;
static GCmd g_mk[32][12];
static int g_mkN[32];
static unsigned g_mkId[32];
static void EnmCmd(int tag, const DWORD *a)
{
    GCmd *const c = &g_cmd[g_cmdN++ & 63];
    const int n = tag == 8 ? 3 : tag == 20 ? 2 : 1;
    Step();
    c->tag = tag, c->n = n, memcpy(c->a, a, 4 * n);
    if (tag == 1) CHECK(!memcmp(g_desc, g_clear, 0x94) && !g_ttype, "the descriptor was not cleared first");
    ((DWORD *)g_desc)[tag] = a[0] ^ 0x80000000u, g_ttype = 77;
    Step();
}
static BYTE *GCreate(BYTE *d, int room, unsigned id)
{
    GTask *t;
    int i, type = 0, item = 0, bit = 0;
    unsigned mode = 0;
    BYTE *const rec = GRecOf(id);
    CHECK(!memcmp(g_desc, g_descWas, 0x94), "make: the game's descriptor is not back");
    CHECK(!g_ttype, "make: command 26's word is not 0");
    CHECK(d != g_desc && !((ULONG_PTR)d & 15) && room == g_room, "make: the copy, the room");
    for (i = 0; i < g_cmdN; ++i) CHECK((rec && i > 0 && i < 3) || ((DWORD *)d)[g_cmd[i].tag] == (g_cmd[i].a[0] ^ 0x80000000u), "make: the copy is not what the commands made");
    memcpy(g_mk[g_makes & 31], g_cmd, sizeof g_mk[0]), g_mkN[g_makes & 31] = g_cmdN, g_mkId[g_makes & 31] = id;
    ++g_makes;
    for (i = 0; i < g_cmdN; ++i) {
        if (g_cmd[i].tag == 7) type = (int)g_cmd[i].a[0];
        if (g_cmd[i].tag == 11) mode = g_cmd[i].a[0];
        if (g_cmd[i].tag == 15) item = (int)g_cmd[i].a[0];
        if (g_cmd[i].tag == 27) bit = (int)g_cmd[i].a[0];
    }
    g_cmdN = 0;
    Step();
    Tr(type ? "ENEMY" : "ITEM");
    if (g_refuse == 1) return NULL;
    if (type == 12 && !(mode >> 8 & 0xF) && !NT_FLAG(0x13E)) return NULL;                      // v3.122.0 ANYGHOST: what the game's creates do with the story flags
    if (type == 14 && g_anStock && (!NT_FLAG(0x665) || !NT_FLAG(0x2E4))) return NULL;
    if (type == 11 && g_stage == 4) g_flag[0x2D3 >> 3] |= 1 << (0x2D3 & 7);
    if (type == 13 && (mode >> 8 & 0xF) == 1) g_flag[0x23B >> 3] |= 1 << (0x23B & 7);
    t = GNew(id, type);
    if (!t) return NULL;
    t->mode = mode;
    if (item) t->item = item, *(short *)(t->obj + 0x24) = (short)bit;
    if (g_refuse == 2) t->used = 0;
    if (g_refuse == 3) CLS(t->raw) = 0x0B;
    if (rec) {                         // the gate's 4: the create takes it from its record
        CHECK(type >= 11 && type <= 15 && *(short *)(rec + 0x24) == type && *(short *)(rec + 0x26) == 0x0B && rec[0x36] == g_stage && rec[0x37] == room, "the record of a held one");
        CHECK(((float *)rec)[0] - ORIGIN == *(float *)(d + 0x14) && ((float *)rec)[2] == *(float *)(d + 0x1C), "its record and its description name one place");
        memcpy(REC(t->raw), rec, 0x50), memset(rec, 0, 0x50), CLS(t->raw) = 0x0B, ++g_heldMade;
    }
    GObjs();
    if (g_objLost) g_objs = NULL;
    return t->raw;
}
// ---- files
static unsigned g_res;                 // types whose files are here (a bit each)
static unsigned g_refuseFiles;
static int g_ensures;
#define ENM_EXTRA_MAX 16
#define ENM_TYPE_KEYS 131
static unsigned g_enmExtra[ENM_EXTRA_MAX];
static int g_enmExtraN, g_enmExtraStage = -1, g_enmExtraRoom = -1, g_enmBrokenN, g_enmBrokenAll;
static const char *g_enmFilesWhy;
static int EnmTypeKeys(int type, int look, unsigned *k, int max) { (void)look, (void)max; k[0] = 0xF0000001u, k[1] = 0xF0000100u + (unsigned)type; return 2; }
static int EnmLoadedHere(int type, int look) { (void)look; Step(); return (int)(g_res >> type & 1u); }
static int EnmEnsureFiles(int type, int look, int *kb)
{
    (void)look;
    Step();
    *kb = 0, ++g_ensures;
    Tr("files");
    if (g_refuseFiles >> type & 1u) return g_enmFilesWhy = "file memory", 0;
    if (g_enmExtraStage != g_stage || g_enmExtraRoom != g_room) g_enmExtraN = 0, g_enmExtraStage = g_stage, g_enmExtraRoom = g_room;
    if (!(g_res >> type & 1u)) *kb = 900, g_res |= 1u << type, g_enmExtra[g_enmExtraN++] = 0xF0000100u + (unsigned)type;
    return 1;
}
// ---- space, the player, the walls
static int g_boss, g_gum = 1, g_model = 0xFFF, g_free = 300, g_actors = 300, g_recOk = 1, g_tpN_ = 300;
static EnmSpace g_space = { 1, 1, 1, 1, 100, 100, 10 };
static volatile LONG g_enmHitFree = -1;
static unsigned g_enmSpaceTick = 5;
#define NT_HITS 77
static int EnmListCount(int *boss) { Step(); if (boss) *boss = g_boss; return 0; }
static int EnmSpaceFor(int type, int needRec)
{
    EnmSpace s = g_space;
    Step();
    CHECK(g_enmHitFree == NT_HITS && !g_enmSpaceTick && !needRec && type, "space: asked with an old count");
    if (s.hitFree == 100) s.hitFree = g_enmHitFree;
    g_enmSpaceTick = 9;
    return EnmSpaceWhy(&s, needRec);
}
static int EnmCopyRecOk(void) { return g_recOk; }
static int g_keepsAll;
static int EvKeepsAll(void) { return g_keepsAll; }  // recevict.inc: a record that ours takes is put back
static int EnmFreeTasks(void) { return g_free; }
static int EnmFreeActors(void) { return g_actors; }
static int EnmTaskAll(void) { return 1; }
#define ENM_FREE_TASKS 40
#define ENM_FREE_ACTORS 20
static int RmGumGuard(void) { return g_gum; }
static int DropModelResident(int item) { Step(); return g_model >> item & 1; }
static float g_arrive[3] = { 5000.0f, 0.0f, 5000.0f };
static void EnmPlayerPos(float *p, int atLoad) { CHECK(atLoad == 1, "the arrival"); memcpy(p, g_arrive, 12); }
static int g_gtWorldOk = 1, g_tree = 1, g_ssOk = 1, g_wall, g_mon;  // the floor lies at y 0 for x < 50000
static int NwHasTree2(void) { return g_tree; }
static int NwFloor(void *c, float x, float a, float b, float z, float *y) { (void)c, (void)z; Step(); if (x >= 50000.0f || a > 0.0f || b < 0.0f) return 0; *y = 0.0f; return 1; }
static int NwSolid(void *c, float x, float y, float z) { (void)c, (void)x, (void)z; CHECK(y == -8.0f, "the wall is asked over the floor"); return g_wall; }
static int SsFnsOk(void) { return g_ssOk; }
static float g_wallAt = -9000.0f;  // v3.115.0 X3: a wall that looks along +x, its picture, the story's Wheelchairs
static int g_pic = 1, g_chairs;
static int NwRay(void *c, const float *a, const float *b, float *hit, float *n)
{
    float k;
    (void)c;
    Step();
    if (a[0] <= g_wallAt) return -1;
    if (b[0] > g_wallAt) return 0;
    k = (a[0] - g_wallAt) / (a[0] - b[0]), hit[0] = g_wallAt, hit[1] = a[1] + (b[1] - a[1]) * k, hit[2] = a[2] + (b[2] - a[2]) * k, n[0] = 1, n[1] = n[2] = 0;
    return 1;
}
static int NtWallPic(void) { Step(); return g_pic; }
#define NT_CHAIRSGONE() g_chairs
enum { SSW_OK, SSW_ENTRY, SSW_DOOR, SSW_OTHER, SSW_GHOST, SSW_BOX, SSW_WALL, SSW_FLOOR, SSW_ROOM, SSW_BODY, SSW_N };
static int SsMonTest(void *c, float *p) { (void)c; Step(); CHECK(p[1] == 0.0f, "an enemy's place is asked on the floor"); return g_mon; }
static int g_enmInstalled = 1, g_enmSaveSite = 1, g_qsLoading;
static int g_played;
static int PaIsMe(const void *t) { return g_played && ((const GTask *)t)->id == (unsigned)g_played; }
// ---- the packs
static int g_cuEnabled = 1, g_cuLayerN = 2;
static volatile LONG g_cuRescanAsk;
static struct { int depth; } g_rzStack;
static struct { char dir[MAX_PATH]; } g_cuLayer[4] = { { "C" }, { "C\\One" }, { "C\\Two" } };
typedef struct { char name[MAX_PATH]; WIN32_FIND_DATAW fd; } CuDirEnt;
static struct { char path[MAX_PATH]; unsigned char b[NTH_FILE_MAX + 100]; DWORD n, time; int there, noRead; } g_file[2] = { { "C\\One\\places\\new.things.txt" }, { "C\\Two\\places\\new.things.txt" } };
static int g_reads;
static int CuJoin(char *o, size_t n, const char *a, const char *b) { return _snprintf_s(o, n, _TRUNCATE, "%s\\%s", a, b) > 0; }
static const char *CuRel(const char *p) { return p; }
static int CuDirList(const char *dir, const char *pat, int folders, CuDirEnt **v)
{
    int i;
    Step();
    CHECK(!strcmp(pat, "new.things.txt") && !folders, "the listing");
    *v = (CuDirEnt *)calloc(2, sizeof **v);
    strcpy((*v)[0].name, "new.things.txt.bak");
    for (i = 0; i < 2; ++i)
        if (g_file[i].there && !strncmp(g_file[i].path, dir, strlen(dir))) {
            strcpy((*v)[1].name, "New.Things.txt");
            (*v)[1].fd.nFileSizeLow = g_file[i].n, (*v)[1].fd.ftLastWriteTime.dwLowDateTime = g_file[i].time;
            return 2;
        }
    return 1;
}
static int CheReadFile(const char *path, char *out, DWORD cap, DWORD *got)
{
    int i;
    ++g_reads, *got = 0;
    for (i = 0; i < 2; ++i)
        if (!_stricmp(g_file[i].path, path) && !g_file[i].noRead) return memcpy(out, g_file[i].b, g_file[i].n < cap ? g_file[i].n : cap), *got = g_file[i].n, 1;
    return 0;
}
// ---- the maker
#define NT_TEST
#define NT_BLOCK g_block
#define NT_DESC g_desc
#define NT_CLEAR g_clear
#define NT_TTYPE ((volatile short *)&g_ttype)
#define NT_OBJS g_objs
#define NT_LOADING() (g_loading || g_qsLoading)
#define NT_GAME() 1
static int NtHitFree(void) { return NT_HITS; }
static int RmStoryGuard(int type, int look, int stage, int room, int after);  // v3.121.0 NAMED: the real one (newthings_slice.py)
static int PcpLiveRecord(const BYTE *t, unsigned cid, int type, BYTE *out);     // v3.122.0 ANYGHOST: the real one too
static int g_swType, g_quiet = 1, g_cynMode, g_cynAt;
static const BYTE *g_swTask;
#define NT_SWORD_TYPE g_swType
#define NT_SWORD_TASK g_swTask
#define RM_CYN_MODE g_cynMode
#define RM_CYN_AT g_cynAt
static int NtPinQuiet(void) { return g_quiet; }
#include "../src/newthings.inc"
// what it reads: the stage's scripts (g_place: what they place), the story flags, the Randomizer's rows
#define ENM_FLAG(n) NT_FLAG(n)
#define RmNavRoom(w, s, r) ((void)(w), 0)
static RmScan g_rmScan[2];
static int g_rmScanStage = -1, g_rmScanHas1, g_rmNavBad, g_rmCynWrap = 1, g_rmAnWrap = 1, g_anyTime, g_scans, g_scanBad, g_scanFault;
static struct { int half, stage, room, type, look, boss; } g_place;
static int RmWheelSubway(void) { return 0; }
static int RzGhostsAnyTime(void) { return g_anyTime; }
static unsigned EnmModeWord(const BYTE *t) { return ((const GTask *)t)->mode; }
static void RmScanStage(int stage)
{
    const int t = RmTargetIndex(g_place.type, g_place.look);
    ++g_scans, g_rmScanStage = stage, g_rmScanHas1 = 1, memset(g_rmScan, 0, sizeof g_rmScan), g_rmScan[1].bad = g_scanBad;
    if (g_scanFault) *(volatile int *)4 = 0;
    if (g_place.stage != stage) return;
    if (g_place.boss) g_rmScan[g_place.half].roomBoss[g_place.room] = 1;
    if (g_place.type) g_rmScan[g_place.half].roomTypes[g_place.room] |= 1u << g_place.type;
    if (t >= 0) g_rmScan[g_place.half].roomPlaced[g_place.room] |= 1u << t;
}

// ================================================================ the rest of the room load (enemies.inc), as marks in g_trace
#define ENM_FOLLOW_OFF 0
static int g_edy, g_enmLogged[16], g_enmFail, g_enmLastStage = -1, g_enmAwakeAwayN, g_enmSnapAny, g_enmHomeN, g_enmHideN, g_enmAwakeQN, g_enmQN, g_enmGhostTagN, g_enmFollowCopies = 1, g_enmPoolSetting = ENM_POOL_AUTO;
static LONG g_enmCopies, g_enmFollow, g_enmRevive;
static EnmRing g_enmDead;
static EnmCwLedger g_enmCw;
static int g_return, g_kept, g_saved;  // g_return: 1 By Room, 2 By World
static void EdyRoomLoad(int r) { (void)r; }
static int EdySaveSkip(const BYTE *t, int ty) { (void)t, (void)ty; return 0; }
static int PaIsMade(const BYTE *t) { (void)t; return 0; }
static void GSaved(BYTE *t) { (void)t; ++g_saved; }
static void TpkRoomLoad(void) {}
static int WvOnRoomLoad(int r) { (void)r; return WV_ROOM; }
static void EnmLoadWatch(const char *w) { (void)w; }
static int PcpWorldChangeKeep(void) { return 0; }
static void EnmPursueDrop(const char *w) { (void)w; }
static int g_pcpOn = 1, g_pcpPendOn, g_pcpPendTries, g_pcpLoadRecs, g_snaps, g_noWriter;
static PcpSave g_pcpPend;
static PcpTried g_pcpTried;
static LONG g_pcpQuota;
static EnmSnapStore g_enmSnap;
#define g_pcpWriterOk 1
#define ENM_RECFIND(id) GRecOf(id)
static int PcpFreeRecord(void) { int i; for (i = 0; i < 64; ++i) if (!*(short *)(g_recs + 0x50 * i + 0x26)) return 1; return 0; }
static int GMayWrite(const BYTE *t) { return TYPE(t) != 13 || ((((const GTask *)t)->mode >> 8 & 0xF) ? NT_FLAG(0x23B) : NT_FLAG(0x236)); }  // 0x47DFD0
static void GWriter(const BYTE *t, int type)
{
    int k = 0;
    CHECK(*(short *)(REC(t) + 0x24) == type && *(unsigned *)(REC(t) + 0x20) == GId(t), "whose");
    if (g_noWriter || !GMayWrite(t)) return;
    while (*(short *)(g_recs + 0x50 * k + 0x26)) ++k;
    memcpy(g_recs + 0x50 * k, REC(t), 0x50);
}
static void EnmMonstersHomeAtLoad(void) {}
static void EnmWheelchairHome(void) {}
static void EnmProbeTable(void) {}
static int EnmFollowLive(void) { return !g_enmFail && g_enmFollow > 0; }
static int EnmCopiesLive(void) { return !g_enmFail && g_enmCopies > 0; }
static void EnmHideAwayHome(int r) { (void)r; }
static void EnmHideRestore(void) {}
static void EnmPinFilesAtLoad(int r) { (void)r; Tr("pin"); }
static int g_preFault;
static void PaRoomLoad(int r, int in) { (void)r; if (in) { Tr("play"); if (g_preFault) *(volatile int *)4 = 0; } }
static void EnmDoorPass(int r) { (void)r; Tr("door"); }
static void EfRestoreAtLoad(int r) { (void)r; }
static int EnmFaultNote(EXCEPTION_POINTERS *e) { (void)e; return EXCEPTION_EXECUTE_HANDLER; }
static void EnmFailNow(const char *w) { (void)w; g_enmFail = 1; }
static int RzBeforeScript(int r) { (void)r; Tr("rz"); return 0; }
static void RzAfterScript(int l) { (void)l; Tr("rzend"); }
static void EnmReviveAwake(int r) { (void)r; }
static void EnmReplayWanderers(int r) { (void)r; Tr("follow"); }
static void EnmReplayCopyWanderers(int r) { (void)r; }
static void EcRestoredSay(int r) { (void)r; }
static void EnmLateAtLoad(int r) { (void)r; }
static void EnmMakeCopies(int r) { (void)r; Tr("copies"); }
static void PcpOrphansAtLoad(int r) { (void)r; }
static void EvAtPurge(int i, const BYTE *r) { (void)i, (void)r; }
static void EvAtPurgeEnd(int n) { (void)n; }
static void EvAfterPurge(int slot) { (void)slot; }
static unsigned g_sees[32];
static int g_seesN;
static void FollowSees(unsigned id, int type) { (void)type; g_sees[g_seesN++ & 31] = id; }
#define ENM_PUR_MAX 64
static void GScript(int r) { (void)r; Tr("script"); }
static void ErAtRoomLoad(int room, int kind);
#include "out/newthings_slice.inc"
static void ErAtRoomLoad(int room, int kind)
{
    (void)kind;
    if (g_return == 2) ErWorldPass(room);
    if (g_return) EnmReviveRoom(room, 0);
}

// ================================================================ the test's hands
static NthThing En(int w, int r, int s, int vis, int type, int look, int x, int z) { NthThing t = { NTH_ENEMY, (BYTE)w, (BYTE)r, (BYTE)s, (BYTE)vis, (BYTE)type, (BYTE)look, 0, x, 0, z, 90 }; return t; }
static NthThing It(int w, int r, int s, int vis, int item, int x, int z) { NthThing t = { NTH_ITEM, (BYTE)w, (BYTE)r, (BYTE)s, (BYTE)vis, 0, 0, (BYTE)item, x, 0, z, 270 }; return t; }
static NthList g_l;
static void L0(unsigned id) { memset(&g_l, 0, sizeof g_l), g_l.id = id; }
static void L1(NthThing t) { g_l.t[g_l.n++] = t; }
static DWORD g_time = 1;
static void Pack(int k)  // g_l becomes the file of pack k
{
    NthResult r;
    g_file[k].n = NthWrite(&g_l, g_file[k].b, NTH_FILE_MAX, &r), g_file[k].there = 1, g_file[k].time = ++g_time;
    CHECK(g_file[k].n, "the test's own pack: %s", kNthWhy[r.why]);
}
static void Reload(void) { NtReload("the test"); }
static void Leave(void) { memset(g_task, 0, sizeof g_task), GObjs(); }
static void Enter(int w, int r)
{
    int i;
    Leave();
    if (w != g_stage || r != g_room) g_res = 1u << 2;  // (Whitestool: in every list)
    g_stage = w, g_room = r, g_cmdN = 0, g_trace[0] = 0, g_makes = 0, g_ensures = 0, g_step = 0;
    for (i = 0; i < 0x94; ++i) g_desc[i] = (BYTE)(i * 7 + w + r);
    g_ttype = 1234, g_ttWas = g_ttype, memcpy(g_descWas, g_desc, 0x94);
    EnmWrap(r);
    CHECK(!memcmp(g_desc, g_descWas, 0x94) && g_ttype == g_ttWas, "room %d:%d: the descriptor after the load", w, r);
}
static void Again(int w, int r) { g_room = -1, Enter(w, r); }
static int Set(int sort, int w, int r, int s) { return NthBitTest(g_block, NTH_BLOCK_BYTES, sort, w, r, s); }
static void Kill(const unsigned char *t) { CLS((BYTE *)t) = 0x0B; }
static void Take(int w, int r, int s)  // the game's own take: the bit, the task goes
{
    const unsigned char *t = NtOwn(NTH_ITEM, w, r, s);
    NthBitSet(g_block, NTH_BLOCK_BYTES, NTH_ITEM, w, r, s);
    if (t) ((GTask *)t)->used = 0, GObjs();
}
#define E_(s) NtOwn(NTH_ENEMY, g_stage, g_room, s)
#define I_(s) NtOwn(NTH_ITEM, g_stage, g_room, s)
static int Why(int sort, int s, const char *part) { const char *w = NtWhy(sort, g_stage, g_room, s); return w && strstr(w, part) && (sort == NTH_ENEMY ? !E_(s) : !I_(s)); }
static void Fresh(void)
{
    g_faultStep = 0, g_ntOff = 0, g_ntTrialOn = 0, memset(&g_ntPack, 0, sizeof g_ntPack), g_ntKey = 0, g_ntRoomN = 0, g_ntAlive = 0, g_ntRoomFrom = 0, g_ntKeysN = 0;
    memset(g_file, 0, 0), g_file[0].there = g_file[1].there = 0, g_file[0].noRead = 0, g_cuLayerN = 2, g_cuEnabled = 1;
    memset(g_block, 0, sizeof g_block), memset(g_recs, 0, sizeof g_recs);
    g_stage = 0, g_room = 0, g_half = 0, g_mgr = 1, g_boss = 0, g_gum = 1, g_enmFail = 0, g_anom = 0, g_log[0] = 0, g_enmCopies = 1, g_enmFollow = 1, g_return = 0, g_refuse = 0, g_objLost = 0, g_loading = 0;
    g_enmPoolSetting = ENM_POOL_AUTO, g_preFault = 0, g_refuseFiles = 0, g_enmDead.n = 0, g_played = 0, g_enmExtraStage = -1;
    Leave();
}
static void Base(void)  // pack 1: room 2:6 a dog, a Hummer, a drink; 3:9 (second visit) a dog
{
    Fresh();
    L0(0x5E1A09C3u);
    L1(En(2, 6, 1, 0, 10, 0, 0, 3480)), L1(En(2, 6, 3, 0, 3, 0, 100, 3000)), L1(It(2, 6, 1, 0, 9, -900, 3100));
    Pack(0), Reload();
}

static void TestOrder(void)
{
    float f;
    int i;
    Base();
    CHECK(NtList()->n == 3 && NtList()->id == 0x5E1A09C3u && NtWantsPool(), "the pack is read");
    Enter(2, 6);
    CHECK(!strcmp(g_trace, "pin play files files door rz script rzend ENEMY ENEMY ITEM follow copies "), "the order: %s", g_trace);
    CHECK(E_(1) && E_(3) && I_(1) && !E_(2) && !*NtWhy(NTH_ENEMY, 2, 6, 1) && !NtWhy(NTH_ENEMY, 2, 6, 2), "made");
    CHECK(g_mkId[0] == NthEnemyId(6, 1) && g_mkId[1] == NthEnemyId(6, 3) && !g_mkId[2], "the ids");
    // the commands of an enemy
    CHECK(g_mkN[0] == 6 && g_mk[0][0].tag == 1 && g_mk[0][0].a[0] == 2 && g_mk[0][1].tag == 7 && g_mk[0][1].a[0] == 10 && g_mk[0][2].tag == 8 && g_mk[0][3].tag == 9 &&
          g_mk[0][4].tag == 11 && !g_mk[0][4].a[0] && g_mk[0][5].tag == 12 && g_mk[0][5].a[0] == 0x1F, "an enemy's commands");
    memcpy(&f, &g_mk[0][2].a[2], 4), CHECK(f == 3480.0f, "z");
    memcpy(&f, &g_mk[1][2].a[0], 4), CHECK(f == 100.0f, "x");
    memcpy(&f, &g_mk[0][3].a[0], 4), CHECK(fabsf(f - 1.5707963f) < 1e-5f, "the turn, %f", f);
    // a pickup's
    CHECK(g_mkN[2] == 8 && g_mk[2][0].a[0] == 4 && g_mk[2][1].tag == 8 && g_mk[2][2].tag == 9 && g_mk[2][3].tag == 15 && g_mk[2][3].a[0] == 9 && g_mk[2][4].tag == 18 &&
          g_mk[2][4].a[0] == 1 && g_mk[2][5].tag == 19 && g_mk[2][5].a[0] == 5 && g_mk[2][6].tag == 20 && g_mk[2][7].tag == 27 && g_mk[2][7].a[0] == 31, "a pickup's commands");
    memcpy(&f, &g_mk[2][6].a[0], 4), CHECK(f == 150.0f, "zone"), memcpy(&f, &g_mk[2][6].a[1], 4), CHECK(f == 100.0f, "zone");
    memcpy(&f, &g_mk[2][2].a[0], 4), CHECK(fabsf(f + 1.5707963f) < 1e-5f, "270 degrees are -90, %f", f);
    CHECK(g_enmHitFree == -1 && !g_enmSpaceTick, "the hit shapes' count is as before");
    // their looks, and a pack with 7 kinds: the files of a type once
    Fresh(), L0(7);
    {
        int s = 0;
        for (i = 0; i < NTH_KINDS; ++i)        // (the four of v3.115.0: TestKinds)
            if (!NthGhostKind(kNthKinds[i].type) && kNthKinds[i].type != 5 && kNthKinds[i].type != 6 && kNthKinds[i].type != 9 && !(kNthKinds[i].type == 7 && kNthKinds[i].look)) L1(En(2, 6, s + 1, 0, kNthKinds[i].type, kNthKinds[i].look, s * 200, 0)), ++s;
    }
    L1(En(2, 6, 8, 0, 10, 1, 1700, 0));
    Pack(0), Reload(), Enter(2, 6);
    CHECK(g_makes == 8 && g_ensures == 7, "all kinds: %d made, %d file asks", g_makes, g_ensures);
    CHECK(g_mk[4][4].a[0] == 0x100 && g_mk[6][4].a[0] == 0x100 && g_mk[7][4].a[0] == 0x100 && !g_mk[5][4].a[0], "the look is a hundred up");
    CHECK(I_(1) == NULL, "no pickup there");
    // not after the followers when those are off after a fault of theirs; the files are asked for all the same
    Base(), g_enmFail = 1, Enter(2, 6);
    CHECK(!strcmp(g_trace, "files files rz script rzend ENEMY ENEMY ITEM "), "Follow and Copies are off: %s", g_trace);
    Base(), g_preFault = 1, Enter(2, 6);
    CHECK(g_enmFail && E_(1) && !g_ntOff && !g_anom, "their fault before the files: ours stand: %s", g_trace);
    // a room without ours: nothing is asked of the game
    Base(), Enter(2, 7);
    CHECK(!strcmp(g_trace, "pin play door rz script rzend follow copies ") && !NtWhy(NTH_ENEMY, 2, 7, 1) && !NtWhy(NTH_ENEMY, 2, 6, 1), "another room: %s", g_trace);
    g_step = 0, NtTick(), CHECK(!g_step, "the tick asks nothing there");
}

static void TestBits(void)
{
    unsigned char was[NTH_BLOCK_BYTES];
    int i;
    Base();
    Enter(2, 6);
    CHECK(NthMarkIs(g_block, NTH_BLOCK_BYTES, 0x5E1A09C3u), "the mark");
    memcpy(was, g_block, sizeof was);
    NtTick();
    CHECK(!memcmp(was, g_block, sizeof was) && g_ntAlive == 2, "nobody is dead");
    CLS((BYTE *)E_(1)) = 0x0A, NtTick();
    CHECK(!Set(NTH_ENEMY, 2, 6, 1) && E_(1), "down is not dead");
    {
        static float hp[4];
        *(float **)(EnmWork(E_(1)) + 0x34) = hp;
        hp[0] = 0.5f, NtTick(), CHECK(!Set(NTH_ENEMY, 2, 6, 1), "nor with some health left");
        hp[0] = 0.0f, CLS((BYTE *)E_(1)) = 9;
        TYPE((BYTE *)E_(1)) = 3, NtTick(), CHECK(!Set(NTH_ENEMY, 2, 6, 1), "nor a Hummer that still flies: it gets health back");
        TYPE((BYTE *)E_(1)) = 2, NtTick(), CHECK(!Set(NTH_ENEMY, 2, 6, 1), "nor a Whitestool that stands");
        TYPE((BYTE *)E_(1)) = 0x0C, CLS((BYTE *)E_(1)) = 0x0A, NtTick(), CHECK(!Set(NTH_ENEMY, 2, 6, 1), "nor a ghost");
        TYPE((BYTE *)E_(1)) = 3, NtTick(), CHECK(Set(NTH_ENEMY, 2, 6, 1) && g_ntAlive == 1, "a Hummer that lies with no health left is dead");
        {
            static const int kAny[3] = { 7, 8, 10 };
            int k, c;
            for (k = 0; k < 3; ++k)
                for (c = 0; c < 0x14; ++c) {
                    Base(), Enter(2, 6);
                    *(float **)(EnmWork(E_(1)) + 0x34) = hp, TYPE((BYTE *)E_(1)) = kAny[k], CLS((BYTE *)E_(1)) = c == 0x0B ? 0x0C : c;
                    hp[0] = 0.01f, NtTick(), CHECK(!Set(NTH_ENEMY, 2, 6, 1), "some health left: alive in every state");
                    hp[0] = 0.0f, NtTick(), CHECK(Set(NTH_ENEMY, 2, 6, 1) && g_ntAlive == 1, "none left: dead at once, whatever it does: a save in that moment holds it");
                }
        }
        Base(), Enter(2, 6);
    }
    g_loading = 1, Kill(E_(1)), NtTick(), CHECK(!Set(NTH_ENEMY, 2, 6, 1), "not while a game is loaded");
    g_loading = 0, g_qsLoading = 1, NtTick(), CHECK(!Set(NTH_ENEMY, 2, 6, 1), "nor a quick load");
    g_qsLoading = 0, g_played = (int)NthEnemyId(6, 1), NtTick(), CHECK(!Set(NTH_ENEMY, 2, 6, 1), "the played one's end is no kill");
    g_played = 0, g_log[0] = 0, NtTick();
    CHECK(Set(NTH_ENEMY, 2, 6, 1) && !Set(NTH_ENEMY, 2, 6, 3) && !E_(1) && E_(3) && g_ntAlive == 1, "dead: its bit");
    CHECK(strstr(g_log, "was killed") != NULL, "said");
    memset(g_block, 0, NTH_MARK_AT), NtTick();
    CHECK(!Set(NTH_ENEMY, 2, 6, 1), "the bit is set once (a loaded save's bits stay)");
    NthBitSet(g_block, NTH_BLOCK_BYTES, NTH_ENEMY, 2, 6, 1);
    // another game's bits under the living ones
    memset(g_block + NTH_MARK_AT, 0, 8), Kill(E_(3)), NtTick(), CHECK(!Set(NTH_ENEMY, 2, 6, 3) && g_ntAlive == 1, "no mark of ours: nothing is written");
    NthMarkPut(g_block, NTH_BLOCK_BYTES, 0x5E1A09C3u);
    CLS((BYTE *)g_ntRoom[1].task) = 0, Take(2, 6, 1);
    CHECK(!I_(1), "taken");
    Again(2, 6);
    CHECK(!E_(1) && E_(3) && !I_(1) && g_makes == 1, "back: the dead one and the taken one are not made");
    CHECK(Why(NTH_ENEMY, 1, "killed") && Why(NTH_ITEM, 1, "taken") && g_ensures == 1, "why; no files for a dead one");
    // the world number matters
    CHECK(NtBitNow(0x5E1A09C3u, NTH_ENEMY, 2, 6, 1) && !NtBitNow(0x5E1A09C3u, NTH_ENEMY, 3, 6, 1) && !NtBitNow(1, NTH_ENEMY, 2, 6, 1) && !NtBitNow(0, NTH_ENEMY, 2, 6, 1), "NtBitNow");
    // the same id, a changed file: the bits stay
    L1(It(2, 6, 2, 0, 10, 900, 0)), Pack(0), Reload(), Again(2, 6);
    CHECK(!E_(1) && !I_(1) && I_(2) && Set(NTH_ENEMY, 2, 6, 1), "the same id keeps the bits");
    // another id: all of ours clear in every room, foreign bits stay
    NthBitSet(g_block, NTH_BLOCK_BYTES, NTH_ITEM, 8, 3, 8), g_block[400 * 2 + 8 * 6] = 0x55;
    g_l.id = 99, Pack(0), Reload();
    CHECK(Set(NTH_ENEMY, 2, 6, 1), "nothing before the room load");
    Again(2, 6);
    CHECK(E_(1) && E_(3) && I_(1) && I_(2) && !Set(NTH_ITEM, 8, 3, 8) && g_block[848] == 0x55 && NthMarkIs(g_block, NTH_BLOCK_BYTES, 99) && g_ensures == 2, "another pack starts fresh");
    // the pack off: not one byte is written, whatever is loaded
    Kill(E_(1)), NtTick(), g_file[0].there = 0, Reload();
    CHECK(!NtList()->n && !NtList()->id && E_(3) && !NtWantsPool(), "off: the list is empty, those here stay");
    memcpy(was, g_block, sizeof was), g_return = 2;
    for (i = 1; i < 9; ++i) Again(i, 6);
    CHECK(!memcmp(was, g_block, sizeof was) && !g_makes && !g_ensures, "the pack off writes nothing");
    g_return = 0, g_file[0].there = 1, Reload(), Again(2, 6);
    CHECK(!E_(1) && E_(3), "on again: as before");
    // an empty list with an id is a pack too
    L0(123), Pack(0), Reload(), Again(2, 6), CHECK(NthMarkIs(g_block, NTH_BLOCK_BYTES, 123) && !g_makes, "an empty list");
}

static void TestFile(void)
{
    int r;
    const int r0 = g_reads;
    Fresh(), Reload(), CHECK(!g_log[0] && g_reads == r0, "no file: no word");
    Base(), r = g_reads;
    CHECK(strstr(g_log, "taken: 2 new enemy(ies), 1 new pickup(s)") != NULL, "said: %s", g_log);
    g_log[0] = 0, Reload(), CHECK(g_reads == r && !g_log[0], "the same file is not read again");
    g_file[0].b[20] ^= 1, g_file[0].time = ++g_time, Reload();
    CHECK(!NtList()->n && strstr(g_log, "refused") && strstr(g_log, "line "), "refused with the line: %s", g_log);
    r = g_reads, Reload(), CHECK(g_reads == r, "a refused file is not read again");
    Enter(2, 6), CHECK(!g_makes, "nothing of it");
    g_file[0].n = NTH_FILE_MAX + 1, g_log[0] = 0, r = g_reads, Reload(), CHECK(strstr(g_log, "over 64 KB") && g_reads == r, "too big: %s", g_log);
    Pack(0), g_file[0].noRead = 1, g_log[0] = 0, Reload(), CHECK(!NtList()->n && strstr(g_log, "cannot be read now"), "locked");
    g_file[0].noRead = 0, Reload(), CHECK(NtList()->n == 3, "and read the next time");
    g_cuEnabled = 0, Reload(), CHECK(!NtList()->n, "custom content off");
    g_cuEnabled = 1, g_cuLayerN = 3, L0(77), L1(It(4, 4, 1, 0, 1, 0, 0)), Pack(1), g_log[0] = 0, Reload();
    CHECK(NtList()->n == 3 && strstr(g_log, "1 more pack(s)"), "two packs: the first");
    g_file[0].there = 0, Reload(), CHECK(NtList()->id == 77, "then the other");
    g_rzStack.depth = 1, g_cuRescanAsk = 0, g_file[1].there = 0, Reload(), CHECK(NtList()->id == 77 && g_cuRescanAsk == 1, "not while a room is built");
    g_rzStack.depth = 0, Reload(), CHECK(!NtList()->id, "but after it");
}

#define ONE(set, unset, sort, slot, part) \
    (Base(), (set), Enter(2, 6), CHECK(Why(sort, slot, part), "%s: %s", part, NtWhy(sort, 2, 6, slot) ? NtWhy(sort, 2, 6, slot) : "(none)"), \
     CHECK(strstr(g_log, part), "%s: not said", part), CHECK(!g_anom && !g_ntOff, "%s: a fault", part), (unset))
static void TestReasons(void)
{
    static const struct { int off; const char *why; } kSp[] = { { 0, "list" }, { 4, "task" }, { 8, "actor" }, { 12, "bone" }, { 16, "hit shapes" }, { 20, "IK" } };
    int i;
    ONE(g_mgr = 0, g_mgr = 1, NTH_ENEMY, 1, "keeps enemies out");
    CHECK(g_makes == 1 && I_(1), "the pickup is there all the same");
    ONE(g_boss = 1, g_boss = 0, NTH_ENEMY, 3, "a boss"), CHECK(I_(1) != NULL, "the pickup with a boss");
    ONE(g_enmSaveSite = 0, g_enmSaveSite = 1, NTH_ENEMY, 1, "a save"), CHECK(I_(1) != NULL, "the pickup without the save place");
    ONE(g_refuseFiles = 1u << 10, g_refuseFiles = 0, NTH_ENEMY, 1, "cannot be read here: file memory"), CHECK(E_(3) && I_(1), "the others stand");
    ONE(g_recOk = 0, g_recOk = 1, NTH_ENEMY, 1, "enemy records");
    Base(), g_recOk = 0, g_keepsAll = 1, Enter(2, 6);  // the table is full, but nothing real is lost: made
    CHECK(NtWhy(NTH_ENEMY, 2, 6, 1) && !NtWhy(NTH_ENEMY, 2, 6, 1)[0], "a full table does not matter when records are put back");
    g_recOk = 1, g_keepsAll = 0;
    ONE(g_model = ~(1 << 9), g_model = 0xFFF, NTH_ITEM, 1, "model"), CHECK(E_(1) && E_(3), "the others stand");
    ONE(g_free = 39, g_free = 300, NTH_ITEM, 1, "full");
    ONE(g_actors = 19, g_actors = 300, NTH_ITEM, 1, "full");
    ONE(g_mon = SSW_WALL, g_mon = 0, NTH_ENEMY, 1, "inside a wall"), CHECK(I_(1) != NULL, "the pickup");
    ONE(g_mon = SSW_FLOOR, g_mon = 0, NTH_ENEMY, 1, "no floor");
    Base(), g_mon = SSW_ROOM, Enter(2, 6), CHECK(E_(1) != NULL, "a tight corner is allowed"), g_mon = SSW_BODY, Again(2, 6), CHECK(E_(1) != NULL, "somebody there too"), g_mon = 0;
    ONE(g_wall = 1, g_wall = 0, NTH_ITEM, 1, "inside a wall"), CHECK(E_(1) != NULL, "the enemy");
    ONE(g_tree = 0, g_tree = 1, NTH_ITEM, 1, "cannot be asked"), CHECK(!g_makes, "no walls: nobody");
    ONE(g_gtWorldOk = 0, g_gtWorldOk = 1, NTH_ENEMY, 1, "cannot be asked");
    ONE(g_ssOk = 0, g_ssOk = 1, NTH_ENEMY, 1, "cannot be asked"), CHECK(I_(1) != NULL, "the pickup needs less");
    ONE((g_arrive[0] = 100.0f, g_arrive[2] = 3340.0f + 149.0f - 9.0f + 0.0f), (void)0, NTH_ENEMY, 1, "arrive");  // (100 beside the dog)
    CHECK(E_(3) && I_(1), "the Hummer 480 away stands");
    g_arrive[0] = 151.0f, Again(2, 6), CHECK(E_(1) != NULL, "151 away is enough");
    g_arrive[0] = -900.0f, g_arrive[2] = 3100.0f, Again(2, 6), CHECK(I_(1) != NULL, "a pickup may lie at the door");
    g_arrive[0] = g_arrive[2] = 5000.0f;
    for (i = 0; i < 6; ++i) {
        const EnmSpace s = g_space;
        ONE(*(int *)((char *)&g_space + kSp[i].off) = 0, g_space = s, NTH_ENEMY, 1, kSp[i].why);
        CHECK(strstr(NtWhy(NTH_ENEMY, 2, 6, 1), "there is no space: ") != NULL, "space");
    }
    ONE(g_refuse = 1, g_refuse = 0, NTH_ENEMY, 1, "did not make it"), CHECK(Why(NTH_ITEM, 1, "did not make it") && !g_ntAlive, "the pickup too");
    ONE(g_refuse = 2, g_refuse = 0, NTH_ENEMY, 1, "did not make it");
    ONE(g_refuse = 3, g_refuse = 0, NTH_ENEMY, 1, "did not make it");
    ONE(g_objLost = 1, g_objLost = 0, NTH_ITEM, 1, "did not make it");
    Fresh(), L0(5), L1(En(2, 6, 1, 0, 7, 0, 0, 0)), L1(En(2, 6, 2, 0, 2, 0, 50000, 0)), L1(It(2, 6, 4, 0, 1, 60000, 0)), Pack(0), Reload(), g_gum = 0, Enter(2, 6);
    CHECK(Why(NTH_ENEMY, 1, "crash guard") && !g_makes && g_ensures == 1, "no Gum Head without the guard, no files for it");
    CHECK(Why(NTH_ENEMY, 2, "no floor") && Why(NTH_ITEM, 4, "no floor"), "no floor under them");
    g_gum = 1, Again(2, 6), CHECK(E_(1) != NULL, "with it");
    // heights: the floor is 0; up to 400 below its place and 200 over it
    for (i = -500; i <= 300; i += 50) {
        Fresh(), L0(5), L1(It(2, 6, 1, 0, 1, 0, 0)), g_l.t[0].y = i, Pack(0), Reload(), Enter(2, 6);
        CHECK((I_(1) != NULL) == (i >= -400 && i <= 200), "a pickup at height %d", i);
    }
    // a wall round a living one: it stands there already
    Base(), Enter(2, 6), NtBeforeC(6), NtAfterC(6), CHECK(!strcmp(NtWhy(NTH_ENEMY, 2, 6, 1), "it stands there already"), "twice: %s", NtWhy(NTH_ENEMY, 2, 6, 1));
}

static void TestRooms(void)
{
    int w;
    Fresh(), L0(3);
    L1(En(3, 9, 1, 1, 10, 0, 0, 0)), L1(En(3, 9, 2, 2, 3, 0, 300, 0)), L1(En(3, 9, 3, 0, 2, 0, 600, 0)), L1(It(6, 2, 1, 0, 1, 0, 0)), L1(It(7, 2, 1, 0, 1, 0, 0));
    if (!NthEnemyRoomOk(3, 9, 0) || !NthRoomOk(6, 2, 0) || !NthRoomOk(7, 2, 0)) CHECK(0, "the test's rooms");
    Pack(0), Reload(), Enter(3, 9);
    CHECK(E_(1) && !E_(2) && E_(3) && !NtWhy(NTH_ENEMY, 3, 9, 2), "the first visit");
    Kill(E_(3)), NtTick(), g_half = 1, Again(3, 9);
    CHECK(!E_(1) && E_(2) && !E_(3) && !NtWhy(NTH_ENEMY, 3, 9, 1) && Why(NTH_ENEMY, 3, "killed"), "the second visit; both = one bit");
    Enter(6, 2), CHECK(I_(1) != NULL, "world 6 in the second half");
    g_half = 0, Enter(6, 2), CHECK(I_(1) != NULL, "and in the first");
    Enter(7, 2), CHECK(I_(1) && !NtOwn(NTH_ITEM, 6, 2, 1), "world 7: its own");
    g_stage = 6, CHECK(!NtOwn(NTH_ITEM, 7, 2, 1) && !NtWhy(NTH_ITEM, 7, 2, 1), "the game is elsewhere already"), g_stage = 7;
    // Room 302 and the worlds outside 2 to 8: not even a trial's list, and no byte written
    for (w = 0; w < 13; ++w) {
        NthList l;
        unsigned char was[NTH_BLOCK_BYTES];
        if (w >= 2 && w <= 8) continue;
        Fresh(), memset(&l, 0, sizeof l), l.id = 4, l.n = 2, l.t[0] = En(w, 1, 1, 0, 10, 0, 0, 0), l.t[1] = It(w, 1, 1, 0, 1, 0, 0);
        g_ntPack = l, memcpy(was, g_block, sizeof was), Enter(w, 1);
        CHECK(!g_makes && !g_ensures && !memcmp(was, g_block, sizeof was) && !NtWhy(NTH_ENEMY, w, 1, 1), "world %d", w);
        NtTrialSet(&l), Enter(w, 1), CHECK(!g_makes, "a trial in world %d", w);
    }
    // the worlds without a second visit: an entry for one visit alone is refused with a word in both halves (a trial's list)
    Fresh(), L0(0), L1(It(6, 2, 1, 1, 1, 0, 0)), NtTrialSet(&g_l), g_half = 1, Enter(6, 2), CHECK(Why(NTH_ITEM, 1, kNthWhy[NTH_VISIT]), "world 6 has one visit");
    // a closed room is judged again (a trial's list was not read from a file)
    Fresh();
    for (w = 1; w < 50 && !(NthRoomOk(2, w, 0) && !NthEnemyRoomOk(2, w, 0)); ++w) {}
    CHECK(w < 50, "a closed room"), L0(0), L1(En(2, w, 1, 0, 10, 0, 0, 0)), L1(It(2, w, 1, 0, 1, 0, 0)), CHECK(NtTrialSet(&g_l), "id 0 is good for a trial"), Enter(2, w);
    CHECK(Why(NTH_ENEMY, 1, kNthWhy[NTH_CLOSED]) && I_(1) && !g_ensures, "a closed room");
}

static void TestTrial(void)
{
    unsigned char was[NTH_BLOCK_BYTES];
    NthList l;
    Base(), Enter(2, 6), Kill(E_(1)), NtTick();
    memset(&l, 0, sizeof l), l.id = 0xABC, l.n = 1, l.t[0] = It(2, 6, 5, 0, 2, 10, 10);
    CHECK(!NtTrialSet(NULL) && !(l.n = NTH_MAX + 1, NtTrialSet(&l)) && !(l.n = -1, NtTrialSet(&l)) && NtList()->n == 3, "not taken"), l.n = 1;
    CHECK(NtTrialSet(&l) && NtList()->id == 0xABC && NtList() != &l, "taken, copied");
    CHECK(E_(3) && I_(1) && !NtWhy(NTH_ITEM, 2, 6, 5), "from the next room entry on");
    Kill(E_(3)), NtTick(), CHECK(Set(NTH_ENEMY, 2, 6, 3), "the pack's own still counts before it");
    memcpy(was, g_block, sizeof was), Again(2, 6);
    CHECK(I_(5) && !I_(1) && !E_(1) && g_makes == 1 && !memcmp(was, g_block, sizeof was), "the trial's list alone; the pack's mark and bits stay");
    l.n = 2, l.t[0] = En(2, 6, 1, 0, 10, 0, 0, 0), l.t[1] = En(2, 6, 2, 0, 10, 0, 300, 0), NtTrialSet(&l), Again(2, 6);
    CHECK(!E_(1) && E_(2), "bits as they stand (the trial clears its room's itself)");
    CHECK(NtWantsPool(), "its enemies want the pool");
    g_block[400 * 2 + 48 + 5] &= ~4, g_return = 2, Again(2, 6);
    CHECK(E_(1) && E_(2) && !Set(NTH_ENEMY, 2, 6, 3), "Enemies Return in a trial: this room");
    NthBitSet(g_block, NTH_BLOCK_BYTES, NTH_ENEMY, 2, 9, 3), Again(2, 6), CHECK(Set(NTH_ENEMY, 2, 9, 3), "not the pack's other rooms"), g_return = 0;
    Kill(E_(1)), NtTick(), CHECK(Set(NTH_ENEMY, 2, 6, 1), "a kill in the trial sets the bit");
    NtTrialEnd();
    CHECK(NtList()->n == 3 && E_(2), "ended: the body stays until the next entry");
    Kill(E_(2)), NtTick(), CHECK(!Set(NTH_ENEMY, 2, 6, 2), "but its death is not noted any more");
    memset(g_block, 0, NTH_MARK_AT), Again(2, 6), CHECK(E_(1) && E_(3) && I_(1) && !E_(2), "the pack's again");
    // without a pack: the mark stays away
    Fresh(), l.id = 0, NtTrialSet(&l), Enter(2, 6);
    CHECK(E_(1) && E_(2), "a trial without a pack"), Kill(E_(1)), NtTick();
    CHECK(Set(NTH_ENEMY, 2, 6, 1) && !*(unsigned *)(g_block + NTH_MARK_AT), "no mark of it");
    // a pack change meanwhile
    Base(), NtTrialSet(&l), g_file[0].there = 0, Reload(), CHECK(NtList()->n == 2, "the trial stands over a pack change"), NtTrialEnd(), CHECK(!NtList()->n, "then none");
}

static void TestOthers(void)
{
    BYTE *r = g_recs;
    unsigned dog;
    GTask *a, *b;
    int k;
    Base(), Enter(2, 6), dog = NthEnemyId(6, 1);
    a = GNew(EnmCopyId(6, 3, 1), 10), b = GNew(0x02060003u, 10);
    // the dead scan of Copies
    Kill(a->raw), Kill(E_(1)), g_enmDead.n = 0, EnmDeadScan();
    CHECK(g_enmDead.n == 1 && EnmRingHas(&g_enmDead, EnmCopyKey(2, 0, EnmCopyId(6, 3, 1))), "Copies' ring: the copy alone (%d)", g_enmDead.n);
    // Follow
    CLS(a->raw) = 0, g_seesN = 0, SlFollowSees();
    CHECK(g_seesN == 2 && g_sees[0] != dog && g_sees[1] != dog, "Follow sees the copy and the placement (%d)", g_seesN);
    // the records
    *(short *)(r + 0x26) = 1, *(unsigned *)(r + 0x20) = dog, r += 0x50, *(short *)(r + 0x26) = 1, *(unsigned *)(r + 0x20) = EnmCopyId(6, 3, 1), r += 0x50, *(short *)(r + 0x26) = 1, *(unsigned *)(r + 0x20) = 0x02060003u;
    g_kept = 0, k = EnmPurgeCopyRecords(), CHECK(k == 2 && g_kept == 1 && *(short *)(r + 0x26) == 1, "the purge: %d, kept %d", k, g_kept);
    // a save
    g_saved = 0, EnmSaveRecord((BYTE *)g_ntRoom[0].task, 10), CHECK(!g_saved, "in no save"), EnmSaveRecord(b->raw, 10), CHECK(g_saved == 1, "the placement is");
    // Enemies Return
    Base(), Enter(2, 6), Kill(E_(1)), Kill(E_(3)), NtTick(), Take(2, 6, 1), NthBitSet(g_block, NTH_BLOCK_BYTES, NTH_ENEMY, 2, 9, 1), NthBitSet(g_block, NTH_BLOCK_BYTES, NTH_ENEMY, 3, 9, 1);
    g_return = 1, Again(2, 6);
    CHECK(E_(1) && E_(3) && !I_(1) && Set(NTH_ENEMY, 2, 9, 1) && Set(NTH_ITEM, 2, 6, 1), "By Room: this room's enemies, no pickup");
    CHECK(strstr(g_log, "2 killed new enemy(ies) of room 6") != NULL, "said");
    Kill(E_(1)), NtTick(), g_return = 2, Enter(2, 7), CHECK(!Set(NTH_ENEMY, 2, 9, 1) && !Set(NTH_ENEMY, 2, 6, 1) && Set(NTH_ENEMY, 3, 9, 1) && Set(NTH_ITEM, 2, 6, 1), "By World: this world's");
    g_return = 0;
    // the bone pool
    g_enmCopies = g_enmFollow = 0, CHECK(SlPoolReset() && SlPoolRoom(1408) == EnmPoolGrowAt(1408, ENM_POOL_AUTO, 1) && SlPoolRoom(1408) > 1408, "the pool grows for them");
    L0(4), L1(It(2, 6, 1, 0, 1, 0, 0)), Pack(0), Reload(), CHECK(!SlPoolReset() && !SlPoolRoom(1408), "not for pickups"), g_enmCopies = 1, CHECK(SlPoolReset() && SlPoolRoom(1408), "Copies as before"), g_enmCopies = 0, g_enmFollow = 1;
    CHECK(SlPoolReset() && SlPoolRoom(1408), "Follow as before");
    // the Randomizer: a kind that is here for a new one alone does not count as here
    Base(), Enter(2, 6);
    {
        unsigned want = 0, all = 0;
        for (k = 0; k < RM_TARGET_N; ++k) {
            const int ty = kRmTargets[k].type;
            if (ty == 2) want |= 1u << k;
            if (ty == 2 || ty == 3 || ty == 10) all |= 1u << k;
        }
        CHECK(SlResident() == want && NtBrought(10, 1) && NtBrought(3, 0) && !NtBrought(2, 0) && !NtBrought(8, 0), "brought: %08X, %08X", SlResident(), want);
        g_room = -1, Leave(), g_stage = 2, g_room = 6, g_res = 1u << 2 | 1u << 3 | 1u << 10, EnmWrap(6), CHECK(SlResident() == all, "here anyway: they count");
        Enter(2, 7), CHECK(!NtBrought(10, 0), "another room");
    }
    // the drop: DropKindOf in test\drops_test.c
}

static void TestFaults(void)
{
    int k, steps, n = 0, seenEnemy = 0, offSaid = 0;
    Base(), Enter(2, 6), steps = g_step, CHECK(steps > 40, "steps %d", steps);
    for (k = 1; k <= steps; ++k) {
        Base(), g_faultStep = k, Enter(2, 6);  // (Enter tests the descriptor)
        g_faultStep = 0;
        if (k > steps - 2) {  // Follow's own two calls after ours (the list's count, the manager): its guard, and ours stand
            CHECK(g_enmFail && !g_ntOff && !g_anom && E_(1) && E_(3) && I_(1), "step %d: Follow's own fault", k);
            continue;
        }
        if (g_enmFail) { CHECK(0, "step %d: Copies and Follow were switched off", k); continue; }
        if (!g_ntOff) { CHECK(0, "step %d: no fault seen", k); continue; }
        ++n;
        CHECK(g_anom == 1, "step %d: %d anomaly lines", k, g_anom);
        CHECK(strstr(g_trace, "door") && strstr(g_trace, "script") && strstr(g_trace, "follow copies "), "step %d: the rest of the load went on: %s", k, g_trace);
        CHECK(!NtList()->n && !NtWantsPool() && !NtTrialSet(&g_l) && NtOff(), "step %d: off", k);
        seenEnemy += g_makes > 0;
        if (!E_(1)) CHECK(!NtWhy(NTH_ENEMY, 2, 6, 1) || *NtWhy(NTH_ENEMY, 2, 6, 1), "step %d: a thing that is not there without a word", k);
        if (!g_makes && NtWhy(NTH_ITEM, 2, 6, 1)) CHECK(!strcmp(NtWhy(NTH_ITEM, 2, 6, 1), "new things are off"), "step %d: %s", k, NtWhy(NTH_ITEM, 2, 6, 1)), ++offSaid;
        NtTick(), Reload(), Again(2, 6);
        CHECK(!g_makes && !g_ensures && g_anom == 1 && !NtReturn(6), "step %d: off for the session", k);
        CHECK(!NtWhy(NTH_ENEMY, 2, 6, 1), "step %d: no entries", k);
    }
    CHECK(n > 40 && seenEnemy > 5 && offSaid > 5, "faults %d, after a make %d, said %d", n, seenEnemy, offSaid);
    Base(), NtFault("once"), NtFault("again"), CHECK(g_anom == 1, "one line a session");
    k = g_reads, g_file[0].time = ++g_time, Reload(), CHECK(g_reads == k, "off: the file is not read any more");
    // the tick, the return, the reading
    Base(), Enter(2, 6), g_step = 0, g_faultStep = 2, NtTick(), g_faultStep = 0, CHECK(g_ntOff && g_anom == 1 && !g_enmFail, "the tick");
    Base(), g_step = 0, g_faultStep = 1, g_file[0].time = ++g_time, Reload(), g_faultStep = 0, CHECK(g_ntOff && g_anom == 1, "the reading");
    Base(), Enter(2, 6), g_step = 0, g_faultStep = 1, CHECK(!E_(1) && !g_ntOff, "a question of the menu that faults: no"), g_faultStep = 0;
    // the hook not in
    Base(), g_enmInstalled = 0, Enter(2, 6), CHECK(!g_makes && NtOff() && !NtTrialSet(&g_l), "without the room hook"), g_enmInstalled = 1;
}

// v3.115.0 X3: Wall Man, Wheelchair, Thief Gum Head, Tremer
static void Four(void)
{
    NthThing t = En(2, 6, 1, 0, 5, 0, 500, 0);
    Fresh(), g_mon = g_wall = 0, g_pic = 1, g_chairs = 0, g_wallAt = 500.0f, g_arrive[0] = 5000.0f, g_arrive[2] = 5000.0f;
    t.y = -200;
    L0(9), L1(t), L1(En(2, 6, 2, 0, 7, 1, 1000, 0)), L1(En(2, 6, 3, 0, 9, 0, 1400, 0)), L1(En(5, 17, 1, 0, 6, 0, 1000, 0)), L1(En(7, 32, 1, 0, 6, 0, 1000, 0));
    Pack(0), Reload();
}
#define WHY(w, r, s, text) CHECK(strstr(NtWhy(NTH_ENEMY, w, r, s), text) != NULL, "%d:%d %d: %s", w, r, s, NtWhy(NTH_ENEMY, w, r, s))
static void TestKinds(void)
{
    static const int kState[3][3] = { { 2, 6, 5 }, { 5, 17, 6 }, { 2, 6, 9 } };
    float hp[4] = { 0 };
    int k, c;
    Four(), Enter(2, 6);
    CHECK(E_(1) && E_(2) && E_(3) && g_makes == 3 && g_ensures == 3, "three of them: %d made", g_makes);
    CHECK(g_mk[0][0].a[0] == 2 && g_mk[0][1].a[0] == 5 && !g_mk[0][4].a[0] && g_mk[1][1].a[0] == 7 && g_mk[1][4].a[0] == 0x100 && g_mk[2][1].a[0] == 9 && !g_mk[2][4].a[0], "their type and look");
    memcpy(&hp[1], &g_mk[0][2].a[0], 4), memcpy(&hp[2], &g_mk[0][2].a[1], 4); CHECK(hp[1] == 500.0f && hp[2] == -200.0f, "he hangs on the wall: %f %f", hp[1], hp[2]);
    Four(), g_mon = SSW_WALL, Enter(2, 6); CHECK(E_(1) && !E_(2) && !E_(3), "in a wall: he alone may");
    Four(), g_pic = 0, Enter(2, 6); CHECK(!E_(1) && E_(2) && E_(3), "no picture for his wall: no Wall Man");
    WHY(2, 6, 1, "picture for its wall");
    Four(), g_wallAt = 460.0f, Enter(2, 6); CHECK(!E_(1) && E_(2), "no wall behind him");
    WHY(2, 6, 1, "no wall right behind it");
    Four(), g_arrive[0] = 620.0f, g_arrive[2] = 0.0f, Enter(2, 6); CHECK(!E_(1) && E_(2), "you arrive there");
    WHY(2, 6, 1, "too near");
    Four(), g_l.t[0].x = 49990, g_wallAt = 49990.0f, Pack(0), Reload(), Enter(2, 6); CHECK(!E_(1), "no floor before the wall");
    WHY(2, 6, 1, "no floor");
    Four(), g_l.t[0].x = 49930, g_wallAt = 49930.0f, Pack(0), Reload(), Enter(2, 6); CHECK(E_(1) != NULL, "a floor before it");
    Four(), g_l.t[0].y = 300, Pack(0), Reload(), Enter(2, 6); CHECK(!E_(1), "far under the floor");
    Four(), g_gum = 0, Enter(2, 6); CHECK(E_(1) && !E_(2) && E_(3), "a thief needs the guard a Gum Head needs");
    Four(), Enter(5, 17); CHECK(E_(1) && g_mk[0][1].a[0] == 6 && !g_mk[0][4].a[0], "a Wheelchair");
    Four(), g_chairs = 1, Enter(5, 17); CHECK(E_(1) != NULL, "the story's end of them is world 7's");
    Four(), Enter(7, 32); CHECK(E_(1) != NULL, "and there");
    Four(), g_chairs = 1, Enter(7, 32); CHECK(!E_(1), "until the story takes them away");
    WHY(7, 32, 1, "taken the Wheelchairs away");
    for (k = 0; k < 3; ++k)                    // dead by their state only: the first two get health back while they lie
        for (c = 0; c < 0x0C; ++c) {
            const int w = kState[k][0], r = kState[k][1], s = kState[k][2] == 9 ? 3 : 1;
            Four(), Enter(w, r), hp[0] = 0.0f, *(float **)(EnmWork(E_(s)) + 0x34) = hp, CLS((BYTE *)E_(s)) = c, NtTick();
            CHECK(Set(NTH_ENEMY, w, r, s) == (c >= 0x0A), "type %d without health in state %X", kState[k][2], c);
            Again(w, r); CHECK((E_(s) == NULL) == (c >= 0x0A), "and it stays dead");
        }
    Four(), g_wallAt = -9000.0f, g_l.t[0].slot = 1, g_arrive[0] = 5000.0f, g_arrive[2] = 5000.0f;
}

// v3.120.0 GHOST: the victims' ghosts and their Swords
static void Ghosts(void)  // 2:6 Victim 01 (1), Victim 13 (2), a dog (3); 4:8 Victim 10; 5:8 Victim 04 (4); 3:9 Victim 12 (5)
{
    Fresh(), g_mon = g_wall = 0, g_arrive[0] = 5000.0f, g_arrive[2] = 5000.0f, memset(g_pins, 0, sizeof g_pins), memset(g_flag, 0xFF, sizeof g_flag);
    NtKeptClear(), g_enmClock = 0.0f, g_heldMade = 0, g_pcpOn = 1, g_pcpPendOn = g_pcpPendTries = 0, g_noWriter = 0, memset(&g_enmSnap, 0, sizeof g_enmSnap);
    L0(21), L1(En(2, 6, 1, 0, 11, 0, 500, 0)), L1(En(2, 6, 2, 0, 12, 1, 1000, 0)), L1(En(2, 6, 3, 0, 10, 0, 1500, 0)), L1(En(3, 9, 5, 0, 11, 1, 100, 0));
    L1(En(4, 8, 6, 0, 11, 2, 500, 0)), L1(En(5, 8, 4, 0, 13, 1, 500, 0));
    Pack(0), Reload();
}
static BYTE *PinOf(unsigned id) { int i; for (i = 0; i < 18; ++i) if (*(int *)(g_pins + 0x40 * i + 4) && *(unsigned *)(g_pins + 0x40 * i + 0x30) == id) return g_pins + 0x40 * i; return NULL; }
static int Stab(int slot)  // the player: PlayerPinAdd 0x543430; 0 = all 18 are used (it lies there all the same)
{
    BYTE *const t = (BYTE *)E_(slot), *r = REC(t);
    const NthThing *e = &g_l.t[0];
    int i;
    for (i = 0; i < g_l.n && !(e = &g_l.t[i], e->sort == NTH_ENEMY && e->world == g_stage && e->room == g_room && e->slot == slot); ++i) {}
    memset(r, 0, 0x50), CLS(t) = 0x0B;
    ((float *)r)[0] = e->x + 33.0f + ORIGIN, ((float *)r)[2] = e->z + 7.0f, ((float *)r)[5] = 0.6f, ((float *)r)[7] = 0.8f;
    *(unsigned *)(r + 0x20) = GId(t), *(short *)(r + 0x24) = e->type, *(short *)(r + 0x26) = 0x0B, *(float *)(r + 0x3C) = 20.0f;
    r[0x33] = e->look, r[0x34] = 2, r[0x35] = 0x1A, r[0x36] = (BYTE)g_stage, r[0x37] = (BYTE)g_room, r[0x40] = 1;
    for (i = 0; i < 18; ++i)
        if (!*(int *)(g_pins + 0x40 * i + 4)) {
            BYTE *const p = g_pins + 0x40 * i;
            *(int *)p = g_stage, *(int *)(p + 4) = g_room, *(unsigned *)(p + 0x30) = GId(t);
            ((float *)p)[4] = e->x + 40.0f, ((float *)p)[5] = -3.0f, ((float *)p)[6] = e->z + 11.0f;
            return 1;
        }
    return 0;
}
static void Pull(int slot) { BYTE *p = PinOf(NthEnemyId(g_room, slot)); if (p) memset(p, 0, 0x40); CLS((BYTE *)E_(slot)) = 1; }
static void Walk(int w, int r)  // through a door: those that lie write their records
{
    int i, k = 0;
    for (i = 0; i < 96; ++i)
        if (g_task[i].used && !g_task[i].item && CLS(g_task[i].raw) == 0x0B && TYPE(g_task[i].raw) >= 11 && TYPE(g_task[i].raw) <= 15 && GMayWrite(g_task[i].raw)) {
            for (; k < 63 && *(short *)(g_recs + 0x50 * k + 0x26); ++k) {}
            memcpy(g_recs + 0x50 * k, REC(g_task[i].raw), 0x50);
        }
    g_heldMade = 0, Again(w, r);
}
static int Lies(int slot, int x, int anim)  // 1 = it lies there, as it was laid
{
    const BYTE *t = E_(slot);
    return t && CLS(t) == 0x0B && ((float *)REC(t))[0] == x + ORIGIN && ((float *)REC(t))[1] == 0.0f && REC(t)[0x35] == anim && !GRecOf(NthEnemyId(g_room, slot));
}
static int Kept(void) { int i, n = 0; for (i = 0; i < NTH_PINS; ++i) n += g_ntKept[i].used; return n; }
static void SaveLoad(int copies)  // a save here, a load: the store is the file's
{
    PcpSave s;
    int miss, w = g_stage, r = g_room;
    g_enmCopies = copies, PcpCapture(&s, &miss), CHECK(!miss, "a save: one could not be kept");
    Leave(), NtKeptClear(), memset(g_recs, 0, sizeof g_recs), g_pcpPend = s, g_pcpPendOn = 1, g_heldMade = 0;
    g_pcpPend.key.stage = w, Again(w, r);
    CHECK(!g_pcpPendOn, "the file's are taken once");
}
static void TestGhosts(void)
{
    int k, i, n;
    // each kind is made, stands, and never counts as killed
    Ghosts(), Enter(2, 6);
    CHECK(E_(1) && E_(2) && E_(3) && !g_heldMade && g_mk[0][1].a[0] == 11 && g_mk[1][1].a[0] == 12 && g_mk[1][4].a[0] == 0x100, "they stand there");
    CHECK(Stab(1) && Stab(2), "two Swords"), NtTick(), CHECK(!Set(NTH_ENEMY, 2, 6, 1) && !Set(NTH_ENEMY, 2, 6, 2), "a ghost is never killed");
    // the door, twice over; another room and another world in between
    for (k = 0; k < 2; ++k) {
        Walk(2, 7), CHECK(Kept() == 2 && !GRecOf(NthEnemyId(6, 1)), "kept: %d", Kept());
        Walk(3, 9), CHECK(E_(5) && CLS(E_(5)) != 0x0B && Kept() == 2, "another world: one of its own stands, ours are kept");
        g_enmClock += 5.0f, Walk(2, 6);
        CHECK(g_heldMade == 2 && Lies(1, 533, 0x1A) && Lies(2, 1033, 0x1A) && REC(E_(1))[0x40] == 1 && ((float *)REC(E_(1)))[5] == 0.6f, "they lie as they lay");
        CHECK(E_(3) && CLS(E_(3)) != 0x0B && !*NtWhy(NTH_ENEMY, 2, 6, 1) && !Kept(), "the dog; nothing is kept while they are here");
    }
    g_arrive[0] = 520.0f, g_arrive[2] = 0.0f, Walk(2, 6), CHECK(Lies(1, 533, 0x1A), "you arrive on top of it: it lies there");
    // the second visit
    g_half = 1, Walk(2, 6), CHECK(Lies(1, 533, 0x1A), "the second visit"), g_half = 0;
    // pulled out
    g_arrive[0] = 5000.0f, Pull(1), Walk(2, 7), CHECK(Kept() == 1, "its record goes with the Sword"), Walk(2, 6);
    CHECK(E_(1) && CLS(E_(1)) != 0x0B && Lies(2, 1033, 0x1A), "pulled out: it stands; the other lies");
    // the Sword went while you were away
    CHECK(Stab(1), "again"), Walk(2, 7), memset(PinOf(NthEnemyId(6, 1)), 0, 0x40), Walk(2, 6), CHECK(E_(1) && CLS(E_(1)) != 0x0B, "no Sword: it stands");
    // full table: the game takes the Sword and gives it no place (its own flaw)
    Ghosts(), Enter(2, 6);
    for (i = 0; i < 18; ++i) *(int *)(g_pins + 0x40 * i) = 7, *(int *)(g_pins + 0x40 * i + 4) = 3, *(unsigned *)(g_pins + 0x40 * i + 0x30) = 0x07030000u + i;
    g_log[0] = 0, CHECK(!Stab(1), "no place"), Walk(2, 7), CHECK(!Kept() && strstr(g_log, "never got a place"), "not kept: %s", g_log);
    Walk(2, 6), CHECK(E_(1) && CLS(E_(1)) != 0x0B, "it stands again");
    // two worlds, both held; 18 of ours at once
    Ghosts(), Enter(2, 6), Stab(1), Walk(3, 9), Stab(5), Walk(5, 8), Stab(4), Walk(2, 6);
    CHECK(Lies(1, 533, 0x1A) && Kept() == 2, "world 2"), Walk(3, 9), CHECK(Lies(5, 133, 0x1A), "world 3"), Walk(5, 8), CHECK(Lies(4, 533, 0x1A) && Kept() == 2, "world 5");
    Fresh(), memset(g_pins, 0, sizeof g_pins), NtKeptClear(), L0(3);
    for (i = 0; i < 18; ++i) L1(En(2, 6 + i / 8, 1 + i % 8, 0, 11, i % 4, 500 * (i % 8), 0));
    g_arrive[0] = -5000.0f, Pack(0), Reload();
    for (k = 0; k < 3; ++k) for (Walk(2, 6 + k), i = 1; i <= 8; ++i) if (E_(i)) n = Stab(i), CHECK(n, "18 places"), Walk(2, 6 + k);
    Walk(2, 30), CHECK(Kept() == 18, "18 kept: %d", Kept());
    for (k = n = 0; k < 3; ++k) for (Walk(2, 6 + k), i = 1; i <= 8; ++i) n += E_(i) && Lies(i, 500 * (i - 1) + 33, 0x1A);
    CHECK(n == 18, "18 lie: %d", n);
    // no free record: not made, nothing lost, and the next time it is
    Ghosts(), Enter(2, 6), Stab(1), Walk(2, 7);
    for (i = 0; i < 64; ++i) *(short *)(g_recs + 0x50 * i + 0x26) = 1, *(unsigned *)(g_recs + 0x50 * i + 0x20) = 0x02050000u + i;
    Again(2, 6), CHECK(Why(NTH_ENEMY, 1, "records are full") && Kept() == 1 && PinOf(NthEnemyId(6, 1)) && E_(3), "no record is free: %s", NtWhy(NTH_ENEMY, 2, 6, 1));
    for (i = 0; i < 64; ++i) CHECK(*(unsigned *)(g_recs + 0x50 * i + 0x20) == 0x02050000u + i, "the game's records are as they were");
    memset(g_recs, 0, sizeof g_recs), Walk(2, 6), CHECK(Lies(1, 533, 0x1A), "then it lies again");
    // no record was kept: at the Sword, on the floor
    Ghosts(), Enter(2, 6), Stab(1), Stab(2), Walk(2, 7), NtKeptClear(), Walk(2, 6);
    CHECK(Lies(1, 540, 0x19) && Lies(2, 1040, 0x20) && ((float *)REC(E_(1)))[2] == 11.0f && fabsf(((float *)REC(E_(1)))[5] - 0.70710678f) < 1e-5f && REC(E_(2))[0x34] == 2, "at the Sword, turned as in the list");
    Ghosts(), Enter(5, 8), Stab(4), Walk(5, 9), NtKeptClear(), Walk(5, 8), CHECK(Lies(4, 540, 0x17) && REC(E_(4))[0x34] == 5, "Victim 04 at its Sword");
    Ghosts(), Enter(2, 6), Stab(1), Walk(2, 7), ((float *)PinOf(NthEnemyId(6, 1)))[4] = 60000.0f, NtKeptClear(), Walk(2, 6);
    CHECK(Why(NTH_ENEMY, 1, "no floor under its Sword"), "no floor: %s", NtWhy(NTH_ENEMY, 2, 6, 1));
    // another kind in its slot since
    Ghosts(), Enter(2, 6), Stab(1), Walk(2, 7), g_l.t[0].look = 3, Pack(0), Reload(), Walk(2, 6);
    CHECK(Lies(1, 540, 0x19) && REC(E_(1))[0x33] == 3, "another ghost: at the Sword too");
    g_l.t[0].type = 10, g_l.t[0].look = 0, Pack(0), Reload(), Walk(2, 6), CHECK(E_(1) && CLS(E_(1)) != 0x0B, "a dog does not lie under a Sword");
    // a save and a load, Enemy Copies on and off, in this room and with one in another room of this world
    for (k = 0; k < 2; ++k) {
        Ghosts(), Enter(2, 6), Stab(1), SaveLoad(k), CHECK(Lies(1, 533, 0x1A), "a load, Enemy Copies %d", k);
        Walk(2, 7), SaveLoad(k), CHECK(Kept() == 1, "a load in another room"), Walk(2, 6), CHECK(Lies(1, 533, 0x1A), "and it lies there");
        CHECK(!g_enmSnapAny, "Enemy Copies' store has none of ours");
    }
    {   // a copy's own beside it goes the old way
        PcpSave s;
        int miss;
        Ghosts(), Enter(2, 6), Stab(1), PcpCapture(&s, &miss), CHECK(s.n == 1 && !miss, "one");
        s.r[1] = s.r[0], *(unsigned *)(s.r[1].rec + 0x20) = 0x1E000011u, s.r[1].key = EnmCopyKey(2, 0, 0x1E000011u), s.n = 2, s.key.stage = 2;
        CHECK(!NthIsOurId(0x1E000011u) && PcpRecOk(&s.r[1]), "a copy's id");
        Leave(), NtKeptClear(), g_pcpPend = s, g_pcpPendOn = 1, Again(2, 6);
        CHECK(Lies(1, 533, 0x1A) && g_enmSnapAny && g_pcpLoadRecs == 1 && EnmSnapFind(&g_enmSnap, s.r[1].key), "each its own way"), g_enmSnapAny = 0;
        Ghosts(), g_enmCopies = 0, Leave(), g_pcpPend = s, g_pcpPendOn = 1, Again(2, 6), CHECK(!g_enmSnapAny && strstr(g_log, "Enemy Copies is off"), "copies off: the copy's stays out, as before");
        Ghosts(), Enter(2, 6), Stab(1), g_noWriter = 1, PcpCapture(&s, &miss), CHECK(!s.n && miss == 1, "the game's writer finds no place");
    }
    // v3.122.0 ANYGHOST: nobody waits for the story, and the story does not notice: every flag is as it was, whatever was set
    for (k = 0; k < 8; ++k) {
        BYTE was[sizeof g_flag];
        Ghosts(), memset(g_flag, k & 1 ? 0xFF : 0, sizeof g_flag);
        if (k & 2) g_flag[0x2D3 >> 3] ^= 1 << (0x2D3 & 7);
        if (k & 4) g_flag[0x23B >> 3] ^= 1 << (0x23B & 7);
        memcpy(was, g_flag, sizeof was);
        Enter(4, 8), CHECK(E_(6) && !memcmp(was, g_flag, sizeof was), "world 4 before its own ghosts, %d: %s", k, NtWhy(NTH_ENEMY, 4, 8, 6));
        Stab(6), NtTick(), Walk(4, 9), CHECK(Kept() == 1, "kept"), Walk(4, 8), CHECK(Lies(6, 533, 0x1A) && !memcmp(was, g_flag, sizeof was), "made lying, %d", k);
        Enter(5, 8), CHECK(E_(4) && !memcmp(was, g_flag, sizeof was), "Victim 04 before his own, %d", k);
        // his record: the game writes none before 23B; ours is kept all the same, over a door, a save and a load
        Stab(4), NtTick(), Walk(5, 9), CHECK(Kept() == 1, "Victim 04 is kept, %d: %d", k, Kept()), Walk(5, 8), CHECK(Lies(4, 533, 0x1A), "as he lay, %d", k);
        for (i = 0; i < 2; ++i) SaveLoad(i), CHECK(Lies(4, 533, 0x1A), "a save and a load, %d", k);
        CHECK(!memcmp(was, g_flag, sizeof was), "all the while, %d", k);
        Pull(4), NtTick(), Walk(5, 9), Walk(5, 8), CHECK(E_(4) && CLS(E_(4)) != 0x0B && !memcmp(was, g_flag, sizeof was), "pulled out, %d", k);
        Again(2, 6), CHECK(E_(1) && E_(2), "the others never wait");
    }
    // the game's own go on: only the makes of ours are held (the slice asserts it), and a fault in the make puts the flag back
    for (k = 1, n = 0; k < 400; ++k) {
        Ghosts(), memset(g_flag, 0, sizeof g_flag), Leave(), g_stage = 4, g_room = 8, g_res = 1u << 2, g_cmdN = 0, g_trace[0] = 0, g_makes = 0, g_ttype = 1234, memcpy(g_descWas, g_desc, 0x94);
        g_faultStep = k, g_step = 0, EnmWrap(8), g_faultStep = 0;
        for (i = 0; i < (int)sizeof g_flag; ++i) CHECK(!g_flag[i], "step %d: flag byte %X", k, i);
        if (g_step < k) break;
        n += g_ntOff;
    }
    CHECK(n > 5 && k < 400, "faults: %d of %d", n, k);
    Ghosts(), Enter(2, 6);
    CHECK(NtSwordAt(6, 1) == 0, "no Sword"), Stab(1), CHECK(NtSwordAt(6, 1) && !NtSwordAt(6, 2) && !NtSwordAt(7, 1), "a Sword's slot");
    // the game does not make it: its records are left as they were
    Ghosts(), Enter(2, 6), Stab(1), Walk(2, 7), g_refuse = 1, Walk(2, 6), CHECK(Why(NTH_ENEMY, 1, "did not make it") && !GRecOf(NthEnemyId(6, 1)) && Kept() == 1, "refused"), g_refuse = 0;
    Walk(2, 6), CHECK(Lies(1, 533, 0x1A), "the next time it does");
    // faults at every step: none of our records stays in the game's table
    for (k = 1, n = 0; k < 400; ++k) {
        Ghosts(), Enter(2, 6), Stab(1), Stab(2), Walk(2, 7);
        memcpy(g_recs, &g_ntKept[0].rec, 0), g_stage = 2, Leave();
        g_faultStep = 0, g_step = 0;
        {
            const int w = 2, r = 6;
            g_room = -1, Leave(), g_res = 1u << 2, g_stage = w, g_room = r, g_cmdN = 0, g_trace[0] = 0, g_makes = 0, memset(g_desc, 5, sizeof g_desc), g_ttype = 1234, g_ttWas = 1234, memcpy(g_descWas, g_desc, 0x94);
            g_faultStep = k, g_step = 0, EnmWrap(r), g_faultStep = 0;
            if (g_step < k) break;
        }
        n += g_ntOff, CHECK(!GRecOf(NthEnemyId(6, 1)) && !GRecOf(NthEnemyId(6, 2)) && g_ttype == 1234, "step %d: what is ours is out of the game's table", k);
    }
    CHECK(n > 20 && k < 400, "faults: %d of %d", n, k);
    Ghosts(), memset(g_pins, 0, sizeof g_pins);
}

// v3.121.0 NAMED: Cynthia (1), Jasper (2), Richard (3), a dog (4) in one room; the guards are the Randomizer's own
static void NFlag(int f, int on) { if (on) g_flag[f >> 3] |= 1 << (f & 7); else g_flag[f >> 3] &= ~(1 << (f & 7)); }
static void NPlace(int half, int stage, int room, int type, int look, int boss) { g_place.half = half, g_place.stage = stage, g_place.room = room, g_place.type = type, g_place.look = look, g_place.boss = boss, g_rmScanStage = -1; }
static void Named(int w, int r)
{
    Fresh(), g_mon = g_wall = 0, g_arrive[0] = 5000.0f, g_arrive[2] = 5000.0f, memset(g_pins, 0, sizeof g_pins), memset(g_flag, 0xFF, sizeof g_flag);
    NtKeptClear(), g_enmClock = 0.0f, g_heldMade = 0, g_pcpOn = 1, g_pcpPendOn = g_pcpPendTries = 0, g_noWriter = 0, memset(&g_enmSnap, 0, sizeof g_enmSnap);
    g_diff = 2, g_anyTime = g_scanBad = g_scanFault = 0, NPlace(0, 0, 0, 0, 0, 0), L0(33);
    if (NthKindRoomOk(12, w, r)) L1(En(w, r, 1, 0, 12, 0, 500, 0));
    L1(En(w, r, 2, 0, 13, 0, 1000, 0)), L1(En(w, r, 3, 0, 15, 0, 1500, 0)), L1(En(w, r, 4, 0, 10, 0, 2000, 0));
    Pack(0), Reload();
}
static int NWho(void) { return (E_(1) != NULL) | (E_(2) != NULL) << 1 | (E_(3) != NULL) << 2 | (E_(4) != NULL) << 3; }
static GTask *g_guest;  // one of the game's, the Randomizer's or Enemy Copies' that the script (or what stands there already) brings
static int NGuest(int type, int look, unsigned id)  // the room with him in it: who of ours is made
{
    int i;
    Leave(), g_room = 6, g_stage = 2, g_res = 1u << 2, g_cmdN = 0, g_trace[0] = 0, g_makes = 0, g_ensures = 0, g_ttype = 1234, memcpy(g_descWas, g_desc, 0x94);
    g_guest = GNew(id, type), g_guest->mode = (unsigned)look << 8;
    EnmWrap(6), i = NWho();
    return i;
}
static void TestNamed(void)
{
    static const int kF[] = { 0x130, 0x13E, 0x236, 0x38F, 0x3BF };
    static const struct { int mode, at, half, f130, f137, f14A, f14B, by; const char *say; } kC[] = {
        { 0, 6, 0, 0, 0, 0, 0, 0, "before she joins" }, { 1, 4, 0, 0, 0, 0, 0, 1, "with him" }, { 2, 6, 0, 0, 0, 0, 0, 1, "she stays in this room" }, { 2, 7, 0, 0, 0, 0, 0, 0, "in another room" },
        { 1, 6, 0, 1, 0, 0, 0, 0, "after 130 she is gone" }, { 1, 4, 0, 1, 1, 1, 0, 1, "she has joined again" }, { 2, 7, 0, 1, 1, 1, 0, 0, "again, in another room" }, { 1, 6, 0, 1, 1, 1, 1, 0, "after her end" },
        { 1, 6, 1, 0, 0, 0, 0, 0, "the second visit" } };
    int k, i, w, r, n, made = 0, kept = 0;
    // after their time in the story: they stand, they never die, and each has its files read
    Named(2, 6), Enter(2, 6);
    CHECK(NWho() == 15 && g_ensures == 4 && g_mk[0][1].a[0] == 12 && !g_mk[0][4].a[0] && g_mk[1][1].a[0] == 13 && !g_mk[1][4].a[0] && g_mk[2][1].a[0] == 15, "all three: %d, %d files", NWho(), g_ensures);
    CHECK(NtNamedHere(12, 0) && NtNamedHere(13, 0) && NtNamedHere(15, 0) && !NtNamedHere(12, 1) && !NtNamedHere(13, 1) && !NtNamedHere(14, 0) && !NtNamedHere(10, 0), "who is here");
    for (i = 1; i <= 3; ++i) Stab(i);
    NtTick(), CHECK(!Set(NTH_ENEMY, 2, 6, 1) && !Set(NTH_ENEMY, 2, 6, 2) && !Set(NTH_ENEMY, 2, 6, 3), "never killed");
    CHECK(!NtReturn(0), "Enemies Return has nothing to do"), Kill(E_(4)), NtTick(), CHECK(Set(NTH_ENEMY, 2, 6, 4) && NtReturn(0) == 1, "the dog is");
    // under a Sword: a door, a save with Copies on and off, no record, pulled out
    Walk(2, 7), CHECK(Kept() == 3 && !NtNamedHere(12, 0), "kept: %d", Kept()), Walk(2, 6);
    CHECK(Lies(1, 533, 0x1A) && Lies(2, 1033, 0x1A) && Lies(3, 1533, 0x1A) && NtNamedHere(15, 0), "they lie as they lay");
    for (k = 0; k < 2; ++k) SaveLoad(k), CHECK(Lies(1, 533, 0x1A) && Lies(2, 1033, 0x1A) && Lies(3, 1533, 0x1A), "a save and a load, copies %d", k);
    Walk(2, 7), NtKeptClear(), Walk(2, 6);
    CHECK(Lies(1, 540, 0x20) && REC(E_(1))[0x34] == 2 && Lies(2, 1040, 0x17) && REC(E_(2))[0x34] == 5 && Lies(3, 1540, 0x1C) && REC(E_(3))[0x34] == 4, "at their Swords");
    Pull(3), Walk(2, 7), Walk(2, 6), CHECK(E_(3) && CLS(E_(3)) != 0x0B && Lies(1, 540, 0x20), "Richard's is pulled out");
    // v3.122.0 ANYGHOST: no story flag keeps any of them out, whatever Ghosts Appear says, and each flag is as it was
    for (k = 0; k < 6; ++k)
        for (i = 0; i < 2; ++i) {
            BYTE was[sizeof g_flag];
            Named(2, 6), g_anyTime = i;
            if (k < 5) NFlag(kF[k], 0); else memset(g_flag, 0, sizeof g_flag);
            memcpy(was, g_flag, sizeof was), Enter(2, 6), CHECK(NWho() == 15 && g_ensures == 4 && !memcmp(was, g_flag, sizeof was), "flag %d, any time %d: %d", k, i, NWho());
            Stab(1), Stab(2), Stab(3), NtTick(), Walk(2, 7), CHECK(Kept() == 3, "kept, flag %d: %d", k, Kept()), Walk(2, 6), CHECK(Lies(1, 533, 0x1A) && Lies(2, 1033, 0x1A) && Lies(3, 1533, 0x1A), "flag %d", k);
            SaveLoad(i), CHECK(Lies(1, 533, 0x1A) && Lies(2, 1033, 0x1A) && Lies(3, 1533, 0x1A) && !memcmp(was, g_flag, sizeof was), "a save and a load, flag %d", k);
        }
    // Jasper's Sword is pulled out and put in again elsewhere before 236: the new place counts
    Named(2, 6), NFlag(0x236, 0), Enter(2, 6), Stab(2), NtTick(), Pull(2), NtTick(), Stab(2), ((float *)REC(E_(2)))[0] += 50.0f, NtTick(), Walk(2, 7), Walk(2, 6), CHECK(Lies(2, 1083, 0x1A), "the second time");
    // her create is not the one we know: she waits for 13E, the others do not
    Named(2, 6), NFlag(0x13E, 0), g_rmCynWrap = 0, Enter(2, 6), CHECK(NWho() == 14 && Why(NTH_ENEMY, 1, "another mod") && g_ensures == 3, "no wrapper: %d", NWho()), NFlag(0x13E, 1), Again(2, 6), CHECK(NWho() == 15, "and after"), g_rmCynWrap = 1;
    // the living Cynthia: with him or in this room
    for (k = 0; k < (int)(sizeof kC / sizeof kC[0]); ++k) {
        Named(2, 6), memset(g_flag, 0, sizeof g_flag), NFlag(0x130, kC[k].f130), NFlag(0x137, kC[k].f137), NFlag(0x14A, kC[k].f14A), NFlag(0x14B, kC[k].f14B);
        g_cynMode = kC[k].mode, g_cynAt = kC[k].at, g_half = kC[k].half, Enter(2, 6);
        CHECK(NWho() == (kC[k].by ? 14 : 15) && (!kC[k].by || Why(NTH_ENEMY, 1, "is alive and with you")), "%s: %d", kC[k].say, NWho()), g_half = 0;
        CHECK(!RmStoryGuard(12, 0, 3, 6, 0) && !RmStoryGuard(13, 0, 2, 6, 0), "another world, another ghost: %s", kC[k].say);
    }
    g_cynMode = g_cynAt = 0;
    // the game's own in this room, on either visit; a boss's room; Victim 13 and 04 are others
    for (k = 0; k < 2; ++k) {
        Named(2, 6), NPlace(k, 2, 6, 12, 0, 0), Enter(2, 6), CHECK(NWho() == 14 && Why(NTH_ENEMY, 1, "a place of its own for Cynthia") && g_ensures == 3, "the game's Cynthia: %d", NWho());
        NPlace(k, 2, 6, 13, 0, 0), Again(2, 6), CHECK(NWho() == 13 && Why(NTH_ENEMY, 2, "for Jasper"), "the game's Jasper: %d", NWho());
        NPlace(k, 2, 6, 15, 0, 0), Again(2, 6), CHECK(NWho() == 11 && Why(NTH_ENEMY, 3, "for Richard"), "the game's Richard: %d", NWho());
        NPlace(k, 2, 7, 15, 0, 0), Again(2, 6), CHECK(NWho() == 15, "in the next room: %d", NWho());
        NPlace(k, 2, 6, 12, 1, 0), Again(2, 6), CHECK(NWho() == 15, "Victim 13: %d", NWho()), NPlace(k, 2, 6, 13, 1, 0), Again(2, 6), CHECK(NWho() == 15, "Victim 04: %d", NWho());
        NPlace(k, 2, 6, 0, 0, 1), Again(2, 6), CHECK(NWho() == 8 && Why(NTH_ENEMY, 2, "room of a boss"), "a boss: %d", NWho());
    }
    // one is there already: the Randomizer's (a script's id), a copy, the story's own that came along
    Named(2, 6), Enter(2, 6);
    CHECK(NGuest(12, 0, 0x02060007u) == 14 && Why(NTH_ENEMY, 1, "Cynthia is in the room already") && !NtNamedHere(12, 0), "the Randomizer's Cynthia");
    CHECK(NGuest(13, 0, 0x1E000011u) == 13 && Why(NTH_ENEMY, 2, "Jasper is in the room already"), "a copy of Jasper"), CHECK(NGuest(15, 0, 0xFFFF0005u) == 11, "the story's Richard");
    CHECK(NGuest(12, 1, 0x02060007u) == 15 && NGuest(13, 1, 0x02060007u) == 15 && NGuest(11, 0, 0x02060007u) == 15, "others do not count");
    // a held one gives way too, and its Sword stays for the next time
    Named(2, 6), Enter(2, 6), Stab(1), Walk(2, 7), CHECK(NGuest(12, 0, 0x02060007u) == 14 && PinOf(NthEnemyId(6, 1)) && Kept() == 1, "held, and one is there"), Walk(2, 6), CHECK(Lies(1, 533, 0x1A), "then it lies there");
    // the scan: of the stage in hand once; unreadable or broken off: none of the three, and the rest goes on
    Named(2, 6), g_scans = 0, Enter(2, 6), Again(2, 6), CHECK(g_scans == 1, "one scan a stage: %d", g_scans);
    Named(2, 6), g_scanBad = 1, Enter(2, 6), CHECK(NWho() == 8 && Why(NTH_ENEMY, 3, "cannot be read"), "unreadable: %d", NWho());
    Named(2, 6), g_scanFault = 1, Enter(2, 6), CHECK(NWho() == 8 && g_rmScanStage == -1 && !g_ntOff, "a fault there: %d", NWho()), g_scanFault = 0, Again(2, 6), CHECK(NWho() == 15, "and later: %d", NWho());
    // single rooms: the real person, the Water Prison on Easy, Cynthia's 14, Richard's 5:3 and world 5
#define G(t, w, r) RmStoryGuard(t, 0, w, r, 0)
    Named(2, 6);
    CHECK(G(12, 2, 1) == RMG_EVENT && G(12, 2, 24) == RMG_EVENT && G(12, 2, 3) == RMG_CY_ROOM && G(12, 3, 20) == RMG_CY_ROOM && G(12, 7, 20) == RMG_CY_ROOM && !G(12, 3, 6) && !G(12, 5, 3), "Cynthia's rooms");
    CHECK(G(13, 3, 6) == RMG_EVENT && G(13, 3, 21) == RMG_EVENT && !G(13, 2, 1) && !G(13, 5, 3) && G(15, 5, 12) == RMG_EVENT && G(15, 5, 3) == RMG_RI_ROOM && !G(15, 5, 6) && !G(15, 2, 1), "Jasper's and Richard's");
    NFlag(0x3BF, 0), CHECK(!G(15, 5, 6) && G(15, 5, 3) == RMG_RI_ROOM && !G(15, 4, 6) && !G(13, 5, 6), "world 5 before 3BF: only 5:3");
    for (g_diff = 0; g_diff < 5; ++g_diff) for (k = 12; k <= 15; k += k == 13 ? 2 : 1) CHECK((G(k, 4, 13) == RMG_PRISON) == (g_diff < 2) && !G(k, 4, 14), "4:13, difficulty %d", g_diff);
    CHECK(RmStoryGuard(14, 0, 2, 6, 0) == RMG_OK && RmStoryGuard(12, 1, 2, 6, 0) != RMG_OK, "a victim is not asked here");
    // every room that takes new enemies: made where the guards let them, else with a reason in words that names the one
    for (w = 2; w <= 8; ++w)
        for (r = 1; r < NTH_ROOMS; ++r) {
            if (!NthEnemyRoomOk(w, r, 0)) continue;
            Named(w, r), Enter(w, r);
            for (i = 0; i < 3; ++i) {
                const int ty = i == 0 ? 12 : i == 1 ? 13 : 15;
                const char *const who = i == 0 ? "Cynthia" : i == 1 ? "Jasper" : "Richard";
                if (!NthKindRoomOk(ty, w, r)) { CHECK(ty == 12 && w == 2 && r == 3, "the file keeps it out"); continue; }
                n = G(ty, w, r), CHECK((E_(i + 1) != NULL) == !n, "%s in %d:%d, guard %d", who, w, r, n);
                if (n) ++kept, CHECK(Why(NTH_ENEMY, i + 1, who), "%s in %d:%d: %s", who, w, r, NtWhy(NTH_ENEMY, w, r, i + 1)); else ++made;
            }
            CHECK(E_(4) != NULL, "the dog in %d:%d", w, r);
        }
    printf("named: made in %d places, kept out of %d\n", made, kept), CHECK(made > 300 && kept > 0, "%d, %d", made, kept);
    // a trial's list with two of one: only the first is made
    Named(2, 6), g_l.t[3].type = 12, g_l.t[3].look = 0, CHECK(NtTrialSet(&g_l), "a trial"), Enter(2, 6), CHECK(NWho() == 7 && Why(NTH_ENEMY, 4, "already"), "never two: %d", NWho()), NtTrialEnd();
#undef G
    memset(g_pins, 0, sizeof g_pins), g_diff = 1;
}

// v3.122.0 ANYGHOST: Andrew (1) and a dog (2)
static void Andrew(int w, int r, int flags)
{
    Named(w, r), L0(34), L1(En(w, r, 1, 0, 14, 0, 500, 0)), L1(En(w, r, 2, 0, 10, 0, 2000, 0)), Pack(0), Reload();
    memset(g_flag, flags, sizeof g_flag), g_swType = 0, g_swTask = NULL, g_quiet = g_rmAnWrap = 1, g_anStock = 0;
}
static void TestAndrew(void)
{
    BYTE was[sizeof g_flag];
    int k, i, w, r, n, made = 0, kept = 0;
    for (k = 0; k < 4; ++k) {  // worlds 4 and 2, no flag and every flag
        const int st = k & 1 ? 2 : 4, rm = k & 1 ? 6 : 8, fl = k & 2 ? 0xFF : 0;
        Andrew(st, rm, fl), memcpy(was, g_flag, sizeof was), Enter(st, rm);
        CHECK(E_(1) && E_(2) && g_mk[0][1].a[0] == 14 && !g_mk[0][4].a[0] && g_ensures == 2 && NtNamedHere(14, 0) && !NtNamedHere(15, 0), "Andrew, %d: %s", k, NtWhy(NTH_ENEMY, st, rm, 1));
        Stab(1), NtTick(), CHECK(!Set(NTH_ENEMY, st, rm, 1), "never killed"), Walk(st, 9), CHECK(Kept() == 1 && !NtNamedHere(14, 0), "kept"), Walk(st, rm), CHECK(Lies(1, 533, 0x1A), "a door");
        for (i = 0; i < 2; ++i) SaveLoad(i), CHECK(Lies(1, 533, 0x1A), "a save and a load");
        Walk(st, 9), NtKeptClear(), Walk(st, rm), CHECK(Lies(1, 540, 0x17) && REC(E_(1))[0x34] == 8, "at his Sword");
        Pull(1), Walk(st, 9), Walk(st, rm), CHECK(E_(1) && CLS(E_(1)) != 0x0B && !memcmp(was, g_flag, sizeof was), "pulled out; the flags, %d", k);
    }
    // the Sword into ours in world 4 before 2DC: the game does not ask for the scene; into its own, or anywhere else, all is as ever
    Andrew(4, 8, 0), Enter(4, 8), g_swTask = E_(1), g_swType = 14, NtTick(), CHECK(!g_swType && strstr(g_log, "is not played"), "quiet");
    for (i = 0; i < (int)sizeof g_flag; ++i) CHECK(!g_flag[i], "no flag, %X", i);
    g_swType = 11, NtTick(), CHECK(g_swType == 11, "a victim"), g_swType = 14, g_swTask = NULL, NtTick(), CHECK(g_swType == 14, "nobody");
    g_guest = GNew(0x04080007u, 14), g_swTask = g_guest->raw, NtTick(), CHECK(g_swType == 14, "the game's own Andrew");
    g_guest->id = 0x1E000011u, NtTick(), CHECK(g_swType == 14, "a copy of him");
    g_swTask = E_(1), NFlag(0x2DC, 1), NtTick(), CHECK(g_swType == 14, "after 2DC the game asks for nothing"), NFlag(0x2DC, 0);
    g_ntOff = 1, NtTick(), CHECK(!g_swType, "also when new things are off after a fault"), g_ntOff = 0;
    g_swType = 14, g_swTask = (const BYTE *)4, NtTick(), CHECK(g_ntOff, "a fault there is held"), g_ntOff = 0;
    Andrew(2, 6, 0), Enter(2, 6), g_swTask = E_(1), g_swType = 14, NtTick(), CHECK(g_swType == 14, "the scene is world 4's");
    // what we need of the game is not there: he keeps to the story
    Andrew(4, 8, 0), g_quiet = 0, Enter(4, 8), CHECK(!E_(1) && E_(2) && Why(NTH_ENEMY, 1, "another mod") && g_ensures == 1, "not quiet"), NFlag(0x2DC, 1), Again(4, 8), CHECK(E_(1) != NULL, "after 2DC");
    Andrew(2, 6, 0), g_quiet = 0, Enter(2, 6), CHECK(E_(1) != NULL, "another world");
    Andrew(2, 6, 0), g_rmAnWrap = 0, g_anStock = 1, Enter(2, 6), CHECK(!E_(1) && Why(NTH_ENEMY, 1, "another mod"), "no jumps"), NFlag(0x665, 1), NFlag(0x2E4, 1), Again(2, 6), CHECK(E_(1) != NULL, "after 665 and 2E4");
    // the rooms: the real one, the game's own, one is there, a boss
    Andrew(4, 8, 0), NPlace(1, 4, 8, 14, 0, 0), Enter(4, 8), CHECK(!E_(1) && Why(NTH_ENEMY, 1, "a place of its own for Andrew"), "the game's own"), NPlace(0, 4, 8, 0, 0, 1), Again(4, 8), CHECK(!E_(1) && Why(NTH_ENEMY, 1, "room of a boss"), "a boss");
    Andrew(2, 6, 0xFF), Enter(2, 6), NGuest(14, 0, 0x02060007u), CHECK(!E_(1) && Why(NTH_ENEMY, 1, "Andrew is in the room already"), "the Randomizer's");
    for (w = 2; w <= 8; ++w)
        for (r = 1; r < NTH_ROOMS; ++r) {
            if (!NthEnemyRoomOk(w, r, 0) || !NthKindRoomOk(14, w, r)) continue;
            Andrew(w, r, 0), Enter(w, r), n = RmStoryGuard(14, 0, w, r, 0), CHECK((E_(1) != NULL) == !n && E_(2), "Andrew in %d:%d, guard %d", w, r, n);
            if (n) ++kept, CHECK(Why(NTH_ENEMY, 1, "Andrew") && w == 4 && n == RMG_EVENT, "%d:%d: %s", w, r, NtWhy(NTH_ENEMY, w, r, 1)); else ++made;
        }
    printf("Andrew: made in %d places, kept out of %d\n", made, kept), CHECK(made > 100 && RmStoryGuard(14, 0, 4, 3, 0) == RMG_EVENT && RmStoryGuard(14, 0, 4, 35, 0) == RMG_EVENT, "%d, %d", made, kept);
    g_swTask = NULL, g_swType = 0, g_anStock = 0, memset(g_pins, 0, sizeof g_pins), g_diff = 1;
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    TestOrder(), TestKinds(), TestBits(), TestFile(), TestReasons(), TestRooms(), TestTrial(), TestOthers(), TestFaults(), TestGhosts(), TestNamed(), TestAndrew();
    printf("newthings_host_test: %d checks, %d failed\n", g_checks, g_fail);
    return g_fail != 0;
}
