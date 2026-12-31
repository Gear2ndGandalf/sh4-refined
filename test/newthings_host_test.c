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
typedef struct { BYTE raw[0x430]; int used; unsigned id; BYTE work[0x100]; int item; BYTE obj[0x50]; } GTask;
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
    CHECK(!memcmp(g_desc, g_descWas, 0x94), "make: the game's descriptor is not back");
    CHECK(!g_ttype, "make: command 26's word is not 0");
    CHECK(d != g_desc && !((ULONG_PTR)d & 15) && room == g_room, "make: the copy, the room");
    for (i = 0; i < g_cmdN; ++i) CHECK(((DWORD *)d)[g_cmd[i].tag] == (g_cmd[i].a[0] ^ 0x80000000u), "make: the copy is not what the commands made");
    memcpy(g_mk[g_makes & 31], g_cmd, sizeof g_mk[0]), g_mkN[g_makes & 31] = g_cmdN, g_mkId[g_makes & 31] = id;
    ++g_makes;
    for (i = 0; i < g_cmdN; ++i) {
        if (g_cmd[i].tag == 7) type = (int)g_cmd[i].a[0];
        if (g_cmd[i].tag == 15) item = (int)g_cmd[i].a[0];
        if (g_cmd[i].tag == 27) bit = (int)g_cmd[i].a[0];
    }
    g_cmdN = 0;
    Step();
    Tr(type ? "ENEMY" : "ITEM");
    if (g_refuse == 1) return NULL;
    t = GNew(id, type);
    if (!t) return NULL;
    if (item) t->item = item, *(short *)(t->obj + 0x24) = (short)bit;
    if (g_refuse == 2) t->used = 0;
    if (g_refuse == 3) CLS(t->raw) = 0x0B;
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
#include "../src/newthings.inc"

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
static void PcpRestoreAtLoad(int r) { (void)r; }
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
            if (kNthKinds[i].type != 5 && kNthKinds[i].type != 6 && kNthKinds[i].type != 9 && !(kNthKinds[i].type == 7 && kNthKinds[i].look)) L1(En(2, 6, s + 1, 0, kNthKinds[i].type, kNthKinds[i].look, s * 200, 0)), ++s;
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

int main(void)
{
    TestOrder(), TestKinds(), TestBits(), TestFile(), TestReasons(), TestRooms(), TestTrial(), TestOthers(), TestFaults();
    printf("newthings_host_test: %d checks, %d failed\n", g_checks, g_fail);
    return g_fail != 0;
}
