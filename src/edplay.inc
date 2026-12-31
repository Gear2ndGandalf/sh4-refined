// ================================================================ v3.111.0 EDITOR E5: "Play it": the editor's changes in the running game, for one visit
// The rules are in edplay_sim.h (what leaves the enemy manager's block and how it goes back) and places_sim.h (what a list
// may change). This file: when, and the game's own calls. After menucheat.inc and playas.inc (their guards and helpers).
// - The way in: EdyStart judges on a copy of the game's tables (EdsBuild's text through PlcParse, as a pack's files), so a
//   refusal has changed nothing. Then the pack's numbers go back and the pack's and the trial's stand as one list in
//   (v3.117.0 PACKS: "the pack" = all mods that are on; g_plcMod and g_plcLost stay as they are, the trial's words have PLC_NOMOD)
//   places.inc's own g_plcW / g_plcMap: the Randomizer, Supply Drops and PlcEnd see the trial as a pack. The pack's list waits
//   in g_edyPack, never freed: the way back needs no memory and no file.
// - v3.114.0 B1: Room 302 too: its own rooms change by the same request, the start of a visit (GameRoom302Step0Start) does not run again.
// - The room again: EdyTick asks for it once the menu has gone and nothing else runs (0x449E40, 0x4F7220: menucheat.inc McGo).
//   EdyRoomLoad (EnmWrap) stands between the old room's exit, which writes its enemies' records, and the new one's build.
// - The way out, whichever comes first: any room load (also the same room), EdyStop, another pack (places.inc g_plcTrial), a
//   load, death, the title, a new game, the dll's end. Tables and kill bits go back at once; the records at the next room load,
//   for the enemies that stand here write theirs only then (g_edyRec stays 1 until it came).
// - A save meanwhile (also the game's own checkpoint at a room's entry) is made over the block as it would be without the
//   trial (EdySaveBegin / EdySaveEnd). Without those hooks no trial starts.
// - No trial: one int test at a room load, a save, a load and where E3 calls EdyTick.
// - v3.113.0 New things: the trial's list stands in newthings.inc from EdyStartNew to the end of the trial (NtTrialSet / NtTrialEnd). The 16 save
//   bits of its room (edplay_sim.h EdyTook) go and come with the enemies' records: kept and cleared in EdyRoomLoad, put back at the end, and once
//   more at the next room load, for what was made for the trial stands here until then. The game loads its "taken" bits BEFORE the enemies'
//   block (save_record.c SaveSnapshotApply): in EdyLoad they are the loaded game's already and are not touched. A save copies them after the
//   enemies' block: out in EdySaveBegin, back in EdySaveTaken (pickpool.inc PpSave) or at the next tick.
// - v3.120.0 GHOST: a Sword of Obedience that the trial put into a ghost of ours goes with it: at the next room load the game's table of Swords and its
//   pickups lose it and the belt gets it, in one go (EdyPinsBack): the game makes its own save at a room's entry. Is the belt full, it stays in the floor and can be pulled out by
//   hand. One that stood there before the trial stays, as with the game's own ghosts. A save during the trial has the Sword in the floor: nothing is lost.
//   No new things in the editor's list and in the pack's: nothing of this runs.
#include "edplay_sim.h"
#define EDY_MGR ((unsigned char *)0xFCF010)              // gEnemyManager.kill_bits
#define EDY_MGR_STAGE (*(volatile int *)0xFD0BA4)        // -1 after a session's reset 0x463950, -2 after a load 0x464740, else the last room's stage
#define EDY_I(va) (*(volatile int *)(va))
#ifndef EDY_TOOK
#define EDY_TOOK ((unsigned char *)(ULONG_PTR)NTH_BLOCK_VA)  // gPickupTaken
#endif
#define EDY_WAIT_MS 5000                                 // for the moment the room may be asked for
#define EDY_COME_MS 30000                                // for the room
#ifndef EDY_TEST  // (test\edplay_test.c has its own game)
static int EdyHalf(void) { return ((int(__cdecl *)(void))0x4FC830)() != 0; }
static int EdyHooksIn(void) { return g_enmInstalled && g_enmSaveSite && g_efSiteOn; }
static int EdyHard(void) { return QsGuardHard(1, 0, 1) != NULL; }  // (closing 1: the menu may be open)
static unsigned EdyTaskId(const unsigned char *task) { return ENM_ID(task); }
static int EdyTaskState(const unsigned char *task) { return ((int(__cdecl *)(const BYTE *))0x45B840)(task); }
static int EdyNow(void)  // 1 = the room may be asked for on this tick (menucheat.inc McReady's tests for a journey)
{
    return !QsGuardHard(1, 0, 0) && !QsGuardPassing() && InvIdle() && !InvPending() &&
           McHenryFree(MC_I(0x10A1134), MC_I(0x10A1140), MC_I(0x10A1148), MC_I(0x10A12D0), MC_I(0x10A1E84)) && !MC_W(0xFD19A0) && !MC_I(0xFD5C3C) &&
           !g_qsLoading && !MC_I(0xFD5A74);
}
static void EdyAsk(int room)
{
    ((void(__cdecl *)(void))0x449E40)();               // Eileen comes along (nothing without her)
    ((void(__cdecl *)(int, int))0x4F7220)(room, 0);
    ((void(__cdecl *)(void))0x52CF60)();               // PlayerNoDamageOn, as McGo: a death in between clears the room asked for
}
static void EdyStay(const McPlace *p)  // v3.114.0 B1: Room 302: the new room puts him there itself, eyes and body together (as McGo's journey to a kept place)
{
    static __declspec(align(16)) float pos[4];
    pos[0] = p->x, pos[1] = p->y, pos[2] = p->z, pos[3] = 1.0f;
    ((void(__cdecl *)(float *, float))0x52CEE0)(pos, p->yaw);  // after 0x4F7220
}
#define EDY_PINS ENM_PINS                                // v3.120.0 GHOST: the game's Swords
static int EdySwordGive(void)  // one Sword into the belt, as data only, for a room is being built: 1 = it is there, 0 = no place
{
    int i;
    for (i = 0; g_invStOn && i < 10; ++i) {  // (Stackable Items: on a stack that has room)
        InvEnt *const e = &INV_BLOCK->e[i];
        if (e->id == 5 && e->count > 0 && e->count < INV_ST_MAX) return ++e->count, 1;
    }
    return !((int(__cdecl *)(int))0x4F5900)(5);
}
static int EdySwordFree(void) { return McSetState(MP_SWORD) != MCP_STOCK; }  // Endless Swords (ours or another's): none is used up, so none is owed
static void EdyBeltShow(void) { ((void(__cdecl *)(void))0x514A90)(); }  // (as McGive)
static void EdyPinOut(const unsigned char *pin, unsigned id)  // the Sword's pickup goes (the room has not made it yet: 0x4F40B0 runs after the script), then the Sword
{
    BYTE *r = (BYTE *)(ULONG_PTR)DROP_REC_VA;
    int i;
    for (i = 0; i < DROP_REC_N; ++i, r += PP_REC_SIZE)
        if (r[0] == 1 && r[1] && r[2] && *(const short *)(r + 6) == *(const int *)pin && *(const short *)(r + 8) == *(const int *)(pin + 4) &&
            *(const short *)(r + 0x38) == 5 && *(const unsigned *)(r + 0x70) == id) {
            r[0] = r[2] = 0;  // PickupRecordClear 0x4F3D10
            break;
        }
    ((int(__cdecl *)(int))0x543200)((int)id);  // PlayerPinRemove: its body in this room too
}
static int EdyAsleep(void) { return McAsleep(1, McFlag); }  // v3.114.0 B1: the opening nightmare and the waking up
static int EdyView302(void) { return HyViewTaken(); }
static void EdyPut(const McPlace *p)
{
    static __declspec(align(16)) float pos[4];
    pos[0] = p->x, pos[1] = p->y, pos[2] = p->z, pos[3] = 1.0f;
    ((void(__cdecl *)(float *, int))0x52CDA0)(pos, 0);
    ((void(__cdecl *)(float, int))0x52CDF0)(p->yaw, 0);
}
#endif
enum { EDY_NONE, EDY_ASKED, EDY_IN };                    // g_edyTab: no trial; its numbers are in, the room is still to come; the room stands
static int g_edyTab, g_edyRec;                           // g_edyRec 1 = g_edyWas holds this room's records and bits
static int g_edyLate;                                    // the numbers should go but a room is being built: EdyTick
static int g_edyStage, g_edyRoom, g_edyGo, g_edyHere, g_edyPut, g_edyN;
static unsigned long g_edyT0;
static McPlace g_edyAt;
static struct { PlcMap *map; PlcWord *w; int n; } g_edyPack;
static EdyRoomT g_edyObj;                                // the room's script
static unsigned char g_edyWas[EDY_PART], g_edyLive[EDY_PART];
static NthList g_edyNew;                                 // the trial's new things, before NtTrialSet takes them
static int g_edyNt;                                      // 1 = this trial has a word about new things: their bits come and go with its room
static EdyTook g_edyTook;
static EdyPins g_edyPins;                                // v3.120.0 GHOST: the Swords in ghosts of ours before the trial
static int g_edyPinOn, g_edyShow;                        // 1 = g_edyPins counts until the next room load; the belt has got a Sword and shall show itself
static volatile LONG g_edyLogQ;
#define EDY_LOG(...) do { if (LogQuota(&g_edyLogQ, 200)) Log(__VA_ARGS__); } while (0)

enum { EDW_ONE, EDW_302, EDW_PLAYAS, EDW_MOMENT, EDW_EMPTY, EDW_GUARD, EDW_MEM, EDW_REFUSED, EDW_WRITE, EDW_LISTS, EDW_COPY, EDW_NEWOFF };
static const char *const kEdyWhy[] = {
    "Your changes are in the game already.", "Not before Henry wakes up.", "Not while you play as an enemy.", "Not here, or not at this moment.",
    "There is nothing to try yet.", "Not in this game: a save could not be kept clean.", "There is not enough memory.", "The game would not take one of these changes.",
    "The changes could not be written.", "Not with this game file: its room lists are different.", "Your save could not be copied first.",
    "New enemies and pickups are off after an error." };
static const char kEdyIn[] = "Your changes are in. What you pick up now stays picked up.", kEdyNo[] = "Not right now";
static const char *g_edyWhy;
static const char *EdyWhy(void) { return g_edyWhy ? g_edyWhy : ""; }  // why the last EdyStart was not started

static int EdyOn(void) { return g_edyTab != EDY_NONE; }
static int EdyWhyNot(const char **why)
{
    int w = -1;
    if (g_edyTab || g_edyLate) w = EDW_ONE;
    else if (EDY_I(0x1236D4C) != 6) w = EDW_MOMENT;
    else if (EDY_I(0xFD5A90) == 1 && EdyAsleep()) w = EDW_302;     // v3.114.0 B1: (was: never there)
    else if (EDY_I(0xFD5A90) == 1 && EdyView302()) w = EDW_MOMENT;
    else if (PaPlaying()) w = EDW_PLAYAS;
    else if (!EdyHooksIn() || g_plcOff) w = EDW_GUARD;
    else if (EDY_I(0xFD5A94) <= 0 || EdyHard() || g_rzStack.depth > 0 || EDY_MGR_STAGE < 0) w = EDW_MOMENT;
    if (why) *why = w < 0 ? "" : kEdyWhy[w];
    return w >= 0;
}

// ---------------------------------------------------------------- the numbers
static int EdyTrialPack(const char *why, int same);
static void EdyAgain(void)
{
    g_rzWas = g_plcN ? PlcWas : NULL;
    RmPlacesAgain(), DropStatsAgain();
}
static void EdyFlag(void) { g_edy = g_edyTab || g_edyRec || g_edyLate || g_edyPinOn || g_edyShow; }
static int EdyPutCopy(unsigned char *at, unsigned va, unsigned v) { (void)va; memcpy(at, &v, 4); return 1; }
typedef struct { PlcMap *map; PlcWord *w; int n, things; } EdyNew;
static int EdyJudge(const EdsChange *c, int n, int own, EdyNew *o)  // -1 = good (o is the caller's), else EDW_*
{
    static const struct { unsigned lo, hi; } kPart[3] = { { PLC_STAT_LO, PLC_STAT_HI }, { PLC_LOCK_LO, PLC_LOCKS + 56u }, { PLC_LO, PLC_HI } };
    unsigned char *img = (unsigned char *)malloc(PLC_HI - PLC_STAT_LO), *mem = img ? img + (PLC_LO - PLC_STAT_LO) : NULL;
    EdsChange *m = (EdsChange *)malloc((n + g_plcN + g_plcLostN + 1) * sizeof *m);
    PlcMap *held = (PlcMap *)malloc(sizeof *held);  // v3.117.0 PACKS: EdyMerge's own
    unsigned start[PLC_STARTS], size;
    PlcU64 mark;
    EdsPack p;
    PlcResult r;
    int i, k, ret = EDW_MEM;
    memset(&p, 0, sizeof p), memset(o, 0, sizeof *o);
    o->map = (PlcMap *)malloc(sizeof *o->map);
    if (img && m && held && o->map) {
        for (i = 0; i < 3; ++i) memcpy(img + (kPart[i].lo - PLC_STAT_LO), (const void *)(ULONG_PTR)kPart[i].lo, kPart[i].hi - kPart[i].lo);
        for (i = 0; i < PLC_STARTS; ++i) start[i] = RzScript(i % 13, i / 13);
        PlcBack(mem, g_plcW, g_plcN, EdyPutCopy);
        if (!PlcExe(&size, &mark) || !PlcMapMake(o->map, mem, start, PLC_STARTS)) ret = EDW_LISTS;
        else if ((o->w = (PlcWord *)malloc(o->map->words * sizeof *o->w)) != NULL) {
            *held = *o->map;
            k = EdyMerge(held, g_plcW, g_plcN, g_plcLost, g_plcLostN, own, c, n, m);
            ret = EdsBuild(&p, m, k, size, mark, "trial", "", "");
            if (ret) EDY_LOG("places: the editor's changes were not tried: %s", kEdsWhy[ret]);
            ret = ret == EDS_MEMORY ? EDW_MEM : ret ? EDW_REFUSED : -1;
            for (i = EDS_F_PLACES1; i <= EDS_F_PLACES2 && ret < 0; ++i) {
                if (!p.f[i].len) continue;
                if (PlcParse(p.f[i].b, p.f[i].len, size, mark, mem, o->map, o->w + o->n, o->map->words - o->n, &r)) o->n += r.n, o->things += r.things;
                else {
                    EDY_LOG("places: the editor's changes were not tried, nothing is changed: address %08X: %s", r.at, kPlcWhy[r.why]);
                    ret = EDW_REFUSED;
                }
            }
        }
    }
    EdsFree(&p);
    free(m), free(held), free(img);
    if (ret >= 0) free(o->w), free(o->map);
    return ret;
}
static void EdyTablesOut(void)  // the trial's numbers go, the active pack's stand again
{
    int i, other = 0;
    if (g_plcN) other = PlcBack(PLC_MEM, g_plcW, g_plcN, PlcPutGame);
    g_plcN = 0;
    free(g_plcW), free(g_plcMap);
    g_plcMap = g_edyPack.map, g_plcW = g_edyPack.w;
    if (g_edyPack.n) PlcBack(PLC_MEM, g_plcW, g_edyPack.n, PlcPutGame);  // (only where one of them could not be taken back at the start)
    for (i = 0; i < g_edyPack.n && PlcRead(PLC_MEM, g_plcW[i].va) == g_plcW[i].was; ++i) {}
    if (i == g_edyPack.n && (!i || PlcWrite(PLC_MEM, g_plcMap, g_plcW, i, PlcPutGame))) g_plcN = i;
    else {
        LogAnomaly("places", "the pack's numbers could not be put back after a trial: its lists are read again");
        free(g_plcW), free(g_plcMap), g_plcW = NULL, g_plcMap = NULL;
        g_plcKey = 0, InterlockedCompareExchange(&g_cuRescanAsk, 1, 0);
    }
    memset(&g_edyPack, 0, sizeof g_edyPack);
    g_plcTrial = NULL, g_edyLate = 0;
    EdyAgain();
    if (other) EDY_LOG("places: %d number(s) of the trial were changed by another writer and are left", other);
}
static int EdyTablesIn(EdyNew *o)
{
    g_edyPack.map = g_plcMap, g_edyPack.w = g_plcW, g_edyPack.n = g_plcN;
    g_plcMap = o->map, g_plcW = o->w, g_plcN = 0;  // (first: a fault from here on finds the pack's list where EdyTablesOut looks)
    g_plcTrial = EdyTrialPack;
    if (g_edyPack.n) PlcBack(PLC_MEM, g_edyPack.w, g_edyPack.n, PlcPutGame);
    g_plcN = o->n;
    if (!PlcWrite(PLC_MEM, g_plcMap, g_plcW, g_plcN, PlcPutGame)) {
        g_plcN = 0;  // (nothing of it stands)
        EdyTablesOut();
        return 0;
    }
    EdyAgain();
    return 1;
}
static void EdyTabEnd(const char *why)
{
    if (!g_edyTab) return;
    g_edyTab = EDY_NONE;
    if (g_edyNt) g_edyNt = 0, NtTrialEnd();
    if (g_rzStack.depth > 0) g_edyLate = 1;  // (the Randomizer's words stand over them: the next tick)
    else EdyTablesOut();
    EDY_LOG("places: the trial has ended (%s): %s", why, g_edyLate ? "its numbers go when the room is built" : g_plcN ? "the pack's numbers stand again" : "the game's own numbers stand again");
}

// ---------------------------------------------------------------- the way out
static void EdyStopC(const char *why)
{
    EdyTabEnd(why);
    if (EDY_MGR_STAGE < 0) g_edyRec = g_edyTook.on = g_edyPinOn = g_edyShow = 0;  // another game's blocks: nothing of ours is in them
    if (g_edyTook.on) EdyTookBack(EDY_TOOK, &g_edyTook);
    if (g_edyRec) EdyBitsBack(EDY_MGR, g_edyWas, &g_edyObj);         // (the records: at the next room load)
}
static void EdyFault(const char *where, unsigned long code)  // what is ours goes back piece by piece, then no trial any more
{
    LogAnomaly("places", "the editor's trial faulted (%s, code %08lX): it ends", where, code);
    if (g_edyNt) g_edyNt = 0, NtTrialEnd();
    __try {
        if (EDY_MGR_STAGE < 0) g_edyTook.on = 0;
        if (g_edyTook.on) EdyTookBack(EDY_TOOK, &g_edyTook);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_edyTook.on = 0;
    }
    __try {
        if (g_edyTab || g_edyLate) g_edyTab = EDY_NONE, EdyTablesOut();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_plcN = 0, g_rzWas = NULL, g_plcTrial = NULL, g_edyLate = 0;
    }
    __try {
        if (g_edyRec && EDY_MGR_STAGE >= 0) EdyBitsBack(EDY_MGR, g_edyWas, &g_edyObj);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_edyRec = 0;
    }
    EdyFlag();
}
static void EdyStop(const char *why)
{
    if (!g_edyTab) return;
    __try {
        EdyStopC(why && why[0] ? why : "the editor");
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        EdyFault("stop", GetExceptionCode());
    }
    EdyFlag();
}
static int EdyTrialPack(const char *why, int same)  // places.inc PlcReloadC (g_plcTrial): same 1 = the pack and its files are as before
{
    if (same) return 1;  // the trial stays
    EdyStop(why);
    return 0;
}
static void EdyPinsBack(void)  // v3.120.0 GHOST: the trial's room is left: its Swords go
{
    int i, gone = 0, stay = 0;
    const int none = EdySwordFree();
    g_edyPinOn = 0;
    for (i = 0; i < NTH_PINS; ++i) {
        const unsigned id = EdyPinNew(&g_edyPins, EDY_PINS, i);
        if (!id) continue;
        if (!none && !EdySwordGive()) {
            ++stay;
            continue;
        }
        g_edyShow = !none, ++gone;  // (the belt first: a fault in between may leave one too many, never one too few)
        EdyPinOut(EDY_PINS + NTH_PIN_SIZE * (unsigned)i, id);
    }
    if (gone && none) EDY_LOG("places: %d Sword(s) of Obedience of the trial's ghosts are gone from the floor (Endless Swords: none was used up)", gone);
    else if (gone || stay) EDY_LOG("places: %d Sword(s) of Obedience of the trial's ghosts are back in the belt, %d stay(s) in the floor (the belt is full)", gone, stay);
}
static void EdyRoomLoadC(int room)
{
    const int stage = EDY_I(0xFD5A90);
    int raised = 0, n, lost;
    if (EDY_MGR_STAGE < 0) {  // a new game or a load since: the block is not the one we took from
        g_edyRec = g_edyTook.on = g_edyPinOn = g_edyShow = 0;
        EdyTabEnd("another game");
        return;
    }
    if (g_edyTook.on) EdyTookBack(EDY_TOOK, &g_edyTook), g_edyTook.on = 0;  // (first: before newthings.inc and the room's script ask them)
    if (g_edyPinOn) EdyPinsBack();
    if (g_edyRec) {
        g_edyRec = 0;
        lost = EdyBack(EDY_MGR, g_edyWas, &g_edyObj, 0);
        EDY_LOG("places: room %d:%d: its enemies are as before the trial%s", g_edyObj.stage, g_edyObj.room, lost ? " (some records found no place)" : "");
    }
    if (g_edyTab != EDY_ASKED || stage != g_edyStage || room != g_edyRoom || g_rzStack.depth > 0) {
        EdyTabEnd(room == g_edyRoom && stage == g_edyStage ? "the room was loaded again" : "another room");
        return;
    }
    if (!EdyRoomWalk(PLC_MEM, RzScript(stage, EdyHalf()), stage, room, &g_edyObj)) {
        EdyTabEnd("this room's list could not be read");
        return;
    }
    memcpy(g_edyWas, EDY_MGR, EDY_PART);
    g_edyRec = 1, g_edyTab = EDY_IN, g_edyPut = 0;
    n = EdyOut(EDY_MGR, &g_edyObj, &raised);
    if (g_edyNt) EdyTookIn(EDY_TOOK, &g_edyTook, stage, room), EdyPinsIn(&g_edyPins, EDY_PINS), g_edyPinOn = 1;
    EDY_LOG("places: room %d:%d is built for the trial: %d enemy record(s) set aside, %d killed enemy(ies) stand up for it", stage, room, n, raised);
}
static void EdyRoomLoad(int room)
{
    __try {
        EdyRoomLoadC(room);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        EdyFault("room load", GetExceptionCode());
        g_edyTook.on = 0;  // (put back; the room is built without the trial: what is set from here on is the game's)
    }
    EdyFlag();
}
static void EdyLoad(void)  // a save is about to replace the whole block; the "taken" bits are the save's already
{
    g_edyRec = g_edyTook.on = g_edyPinOn = g_edyShow = 0;
    EdyStop("a game is loaded");
    EdyFlag();
}
static void EdyEnd(void)
{
    __try {
        if (g_edyTook.on && EDY_MGR_STAGE >= 0) EdyTookBack(EDY_TOOK, &g_edyTook);
        if (g_edyRec && EDY_MGR_STAGE >= 0) EdyBack(EDY_MGR, g_edyWas, &g_edyObj, 1);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    g_edyRec = g_edyTook.on = 0;  // (the numbers: PlcEnd takes the list in force back to the game's own)
}

// ---------------------------------------------------------------- a save
static int g_edySaving;
static int EdySaveBegin(void)
{
    if (!g_edyRec || EDY_MGR_STAGE < 0) return 0;
    if (g_edyTook.on) EdyTookSave(EDY_TOOK, &g_edyTook);
    memcpy(g_edyLive, EDY_MGR, EDY_PART);
    g_edySaving = 1;
    EdyBack(EDY_MGR, g_edyWas, &g_edyObj, 1);
    return 1;
}
static void EdySaveEnd(void)
{
    g_edySaving = 0;
    memcpy(EDY_MGR, g_edyLive, EDY_PART);
    EDY_LOG("places: a save during the trial: it holds room %d:%d as before the trial", g_edyObj.stage, g_edyObj.room);
}
static void EdySaveTaken(void)
{
    if (g_edyTook.on && EDY_MGR_STAGE >= 0) EdyTookAgain(EDY_TOOK, &g_edyTook);
}
static int EdySaveSkip(const unsigned char *task, int type)
{
    return g_edySaving && task && EdySkip(g_edyWas, &g_edyObj, EdyTaskId(task), type, EdyTaskState(task));
}

// ---------------------------------------------------------------- the way in
// own: the number of the mod the list is of, -1 = none that is on. c: no invented words are in it. nt 1 = g_edyNew is the trial's list of new things
static int EdyGo(const EdsChange *c, int n, int own, int nt, int stage, int room)
{
    EdyNew o;
    int w, pack;
    if (!McSaveCopyOnce()) return g_edyWhy = kEdyWhy[EDW_COPY], 0;
    __try {
        w = EdyJudge(c, n, own, &o);
        if (w < 0) {
            pack = g_plcN;
            g_edyHere = McHerePlace(&g_edyAt), g_edyStage = stage, g_edyRoom = room, g_edyN = n;
            g_edyTab = EDY_ASKED;
            if (!EdyTablesIn(&o)) g_edyTab = EDY_NONE, w = EDW_WRITE;
            else {
                g_edyNt = nt && NtTrialSet(&g_edyNew);
                g_edyGo = 0, g_edyT0 = GetTickCount();
                EDY_LOG("places: the editor's trial in room %d:%d: %d change(s) before what the mods say of other things (%d number(s) stood%s%s%s), as one list: "
                        "%d number(s) of %d thing(s); the room is loaded again", stage, room, n, pack, own >= 0 ? "; the list is all of \"" : "",
                        own >= 0 ? g_plcMod[own] : "", own >= 0 ? "\"" : "", o.n, o.things);
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        EdyFault("start", GetExceptionCode());
        w = EDW_WRITE;
    }
    EdyFlag();
    if (w >= 0) g_edyWhy = kEdyWhy[w];
    return w < 0;
}
// see edplay_fwd.h
static int EdyHasWords(int mod)  // v3.117.0 PACKS: that mod has numbers, in force or not
{
    int i;
    for (i = 0; i < g_plcN + g_plcLostN; ++i)
        if ((i < g_plcN ? g_plcW[i].mod : g_plcLost[i - g_plcN].mod) == mod) return 1;
    return 0;
}
static int EdyStartNew(const EdsChange *c, int n, const char *own, const NthList *things, int stage, int room)
{
    const NthList *const pack = NtList();  // (EdyWhyNot: no trial runs, so it is the pack's)
    const int mod = own && own[0] ? PlcModOf(own) : -1;
    const char *no;
    EdsChange *m;
    int k, nt, w = -1, ok = 0, was = 0;
    g_edyWhy = NULL;
    if (EdyWhyNot(&no)) return g_edyWhy = no, 0;
    if (stage != EDY_I(0xFD5A90) || room != EDY_I(0xFD5A94)) return g_edyWhy = kEdyWhy[EDW_MOMENT], 0;
    if (!c || n < 0) return g_edyWhy = kEdyWhy[EDW_EMPTY], 0;
    if ((m = (EdsChange *)malloc((n + 1) * sizeof *m)) == NULL) return g_edyWhy = kEdyWhy[EDW_MEM], 0;
    k = EdyCut(c, n, m);
    was = mod >= 0 && EdyHasWords(mod);
    nt = things && (things->n || pack->n);
    if (k < n && !(things && things->n)) {
        EDY_LOG("places: the editor's changes were not tried: %d word(s) of new things came without their list", n - k);
        w = EDW_REFUSED;
    } else if (nt && !EdyThings(things)) {
        EDY_LOG("places: the editor's changes were not tried: one of the new things is not good, or two have the same slot");
        w = EDW_REFUSED;
    } else if (!k && !was && !(nt && (own || !EdyThingsSame(things, pack)))) w = EDW_EMPTY;
    else if (nt && NtOff()) {
        if (!k && !was) w = EDW_NEWOFF;
        else EDY_LOG("places: new things are off for this session: the trial has none");  // (the other changes can be tried all the same)
        nt = 0;
    }
    if (nt && w < 0) g_edyNew = *things, g_edyNew.id = things->id ? things->id : pack->id;
    if (w >= 0) g_edyWhy = kEdyWhy[w];
    else ok = EdyGo(m, k, mod, nt, stage, room);
    free(m);
    if (ok && nt) EDY_LOG("places: the trial's list has %d new thing(s)%s", g_edyNew.n, pack->n && !EdyThingsSame(things, pack) ? " (those of the mods that are on are not there)" : "");
    return ok;
}
static int EdyStart(const EdsChange *c, int n, const char *own, int stage, int room) { return EdyStartNew(c, n, own, NULL, stage, room); }
static void EdyTickC(void)
{
    const unsigned long now = GetTickCount();
    const int mode = EDY_I(0x1236D4C);
    if (g_edyTook.on) EdySaveTaken();  // (a save without PpSave: the game's own pool)
    if (g_edyLate && !(g_rzStack.depth > 0)) EdyTablesOut();
    if (g_edyShow && mode == 6 && EdyNow()) g_edyShow = 0, EdyBeltShow();  // v3.120.0 GHOST
    if (!g_edyTab) return;
    if (mode >= 1 && mode <= 3) { EdyStopC("the title"); return; }
    if (!(*(volatile float *)0x10A0F28 > 0.0f) || EDY_I(0xFD5BB0) || EDY_I(0x10A1C34) == 0x0A) { EdyStopC("death"); return; }
    if (g_edyTab == EDY_ASKED && !g_edyGo) {
        if (MfOpen()) { g_edyT0 = now; return; }  // (its clock stands)
        if (EDY_I(0xFD5A90) != g_edyStage || EDY_I(0xFD5A94) != g_edyRoom) EdyStopC("another room");
        else if (EdyNow() && !(g_edyStage == 1 && EdyView302())) {
            EdyAsk(g_edyRoom), g_edyGo = 1, g_edyT0 = now;
            if (g_edyStage == 1 && g_edyHere) EdyStay(&g_edyAt);
        }
        else if (now - g_edyT0 > EDY_WAIT_MS) EdyStopC("the room could not be loaded again now"), MfSay(kEdyNo);
        return;
    }
    if (g_edyTab == EDY_ASKED) {
        if (now - g_edyT0 > EDY_COME_MS) EdyStopC("the room did not come"), MfSay(kEdyNo);
        return;
    }
    if (!g_edyPut && mode == 6 && !EDY_I(0xFD5C20) && !EDY_I(0xFD5AA0) && !EDY_I(0xFD5AA4)) {
        g_edyPut = 1;
        if (g_edyHere && g_edyStage != 1) EdyPut(&g_edyAt);
        MfSay(kEdyIn);
    }
}
static void EdyTick(void)
{
    if (!g_edy) return;
    __try {
        EdyTickC();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        EdyFault("tick", GetExceptionCode());
    }
    EdyFlag();
}
