// ================================================================ v3.49 RZ349: the Randomizer's Monsters (Option 5 > Randomizer)
// Plan: staging/v349_feedback/w3_monsters/PLAN.md (research: staging/research_randomizer/REPORT.md sections 1, 2, 6, 7; the
// user's answers: a mix per enemy, any strength). Included by sh4windowmod.c after hitpool.inc / recevict.inc (it uses
// enemies.inc's file loader, spot test and records, hitpool.inc's pool size); randomizer.inc owns the setting
// ([Randomizer] Monsters, RZS_MON), declares the entry points and calls RmBeforeScript / RmAfterScript from its
// RzBeforeScript / RzAfterScript (enemies.inc EnmWrap: right around the stock room script runner 0x52CA00, the restore
// in the __finally).
//
// At a room load of stages 2..8 every source placement of the room's script (rzmon_sim.h RmIsSource: Whitestool, Hummer,
// Gum Head, Twin Victim, Tremer, Sniffer Dog in spawn mode 0, upright, no id override, no story flag; never a story,
// boss or event spawn, never a ghost, Walter, mm, Wall Man, Wheelchair or the Patient) rolls its own type (seeded like
// Items: the seed, the stage and half, the room, the object number and, with Change Each Visit, the room's visit count):
//   This Room:  among the targets whose files are resident in this room now (EnmLoadedHere);
//   This World: also among the targets this world places (both halves' scripts, any mode), their missing files loaded at this room
//               load by Enemies Follow's loader (EnmEnsureFiles: 16 extra files a room, 30 MB of the arena kept free).
// Targets: Whitestool, Hummer, Twin Victim (2 variants), Tremer, Sniffer Dog (2), and Gum Head (2) only while the crash
// guard of the Gum Head's group call is in (0x49B70A and 0x45C3C0: Playable Eileen's or Refined's own, gumguard.inc; else out).  // v3.90 GUM
// The placement's command-7 type word, its mode word (another type: spawn mode 0, upright, its variant) and, for a walker
// at a Hummer's spot, its y (the floor under it, EnmSpotTest) are written before the runner and restored right after (the
// patch stack, as the Items' words). Budgets: bones (the room never needs more than max(the pool's free part, the stock
// room's estimate)), tasks / actors / the enemy list (EnmRoomForOne, else the room stays as placed), the hit-shape pool
// (the stock 100 shapes: Monsters stays off), files (above). A monster made as another type writes a record of that type
// when its room is left: while that record lives the placement is made as that type again (the type's restore reads it);
// a record whose type cannot be made here is deleted (that monster comes back fresh); with Change Each Visit On a record
// in this room keeps no type: the room's monsters roll again (one rolled to another type comes back fresh, at its
// placement). The save's copy of the records
// (0x465468, the `call 42BBB0` of EnemyManagerSave) is cleaned of every such record: a save never holds a randomized
// monster (it loads as the stock game would place it). Rebuilt placements (Enemy Copies, Follow, the wanderers) take the
// type they live as (RmDescFix, called by enemies.inc EnmWalkC). With the cheat table's Enemy Randomizer (entry 7700:
// 0x52CAA9 / 0x52CB2B not stock) Refined's Monsters stay off (logged at each change).
// v3.50 RM350 (staging/v350_feedback/w2_monsters/PLAN.md): a save-based game rolls too: the game's own record of a stock
// monster in its room (every room a save visited holds them) is adopted (rolled; deleted when the roll gives another type)
// instead of keeping the room stock (the user's v3.49 QA: 1 of 15 placements changed); All Worlds (any target in any world,
// files as This World); the room line counts why each placement kept its stock type.
// v3.51 SN351 (staging/v351_feedback/w4_sniffers/PLAN.md; the user's v3.50 QA item 4): the Subway's first Sniffer Dogs (room
// 2:2's event dogs, spawn mode 7 / 6 / 6) roll too once story flag 0x130 is set (their cut-scene is over), else they stay as
// placed; a roll that gives the placement's own type rolls once more (hidden [Randomizer] MonsterRollAgain=0: v3.50's roll).
// v3.58 RZ358 (staging/v358_feedback/w3_rando/PLAN.md; the user's v3.57 QA): (1) a reroll never brings the dead back:
// a body lying in its room keeps the type it died as and its record, a kill bit keeps the stock words (rzmon_sim.h
// RMW_DEAD / RMW_KILLED); a body that cannot be made as its type here (its files, a word, Enemies Off or a full room)
// keeps its record and its placement stays empty for the room's script run (a kill bit for the run, enemies.inc's
// g_enmHide); a save keeps a randomized body dead as a kill bit (RmSaveKeepDead). Enemies Return alone brings the dead
// back (enemies.inc ErAtRoomLoad, before this plan). (2) Extra Enemies' copies of a randomized room draw their own types
// (RmCopyPlan: the placements' rules and seed, salted by the copy; their files loaded here, before the room's script;
// Spawn Site gives each its own site), read by enemies.inc EnmMakeOne / EnmCopyDescFor (RmCopyPick / RmCopyRetype).
#include "rzmon_sim.h"

static int g_rmFail;                 // faulted: off for this session
static int g_rmSelfN = -1, g_rmSelfK, g_rmSelfBad, g_rmScripts;  // the start's scan: sources / kind-2 / non-stock scripts
static RmScan g_rmScan[2];           // the stage in hand, both halves' scripts
static int g_rmScanStage = -1, g_rmScanHas1, g_rmVisitOk[2], g_rmBadSaid[RZ_STAGES][2];
static unsigned g_rmTypes;           // bit t: type t is placed by this stage's scripts (the silent-type note)
static unsigned char g_rmCurT[2][RM_VMAX], g_rmCurV[2][RM_VMAX];  // the ledger: what each source was last made as here
                                                                  // (this world visit; type 0 = its stock type)
static RmPatchStack g_rmStack;       // the words of each (nested) room-script run
static int g_rmGum = -1;             // Gum Heads may be targets (the crash guard, hers or Refined's: gumguard.inc; -1 = not asked yet)
static int g_rmCt = -1;              // the cheat table's Enemy Randomizer was on at the last room load (-1 = not seen)
static int g_rmHitSaid, g_rmSaveSite, g_rmSaveIni = 1, g_rmFirstSaid;
static unsigned g_rmSilent[RZ_STAGES];  // the types already logged as "not of this world" (per stage)
static int g_rmLoads, g_rmRooms, g_rmChanged, g_rmSticky, g_rmDrops, g_rmFileTypes, g_rmFileKb, g_rmKeptBones, g_rmKeptFiles,
           g_rmKeptFloor, g_rmLeft, g_rmSaves, g_rmSaveCleaned, g_rmOffDrops, g_rmCtLoads;
static volatile LONG g_rmQuotaRoom, g_rmQuotaAnom, g_rmQuotaFiles;
static RmProv g_rmProv;              // v3.49 fix2 RZ349-SAVE-001: what Refined made each placement as (rzmon_sim.h RmProv)
static int g_rmOther;                // v3.49 fix2: placements left as placed for a record Refined did not make (another writer)
static volatile LONG g_rmQuotaOther;
static int g_rmAdopted, g_rmAdoptChanged, g_rmRollStock, g_rmSame, g_rmAway, g_rmNone;  // v3.50 RM350: the reasons, the session
static int g_rmRollAgain = 1;        // v3.51 SN351: [Randomizer] MonsterRollAgain (hidden, ini only; 0 = v3.50's roll)
static int g_rmSelfEv = -1;          // v3.51 SN351: event dogs among the start's sources
static int g_rmAgain, g_rmEvPlanned, g_rmEvAsleep;  // v3.51 SN351: the session: rolled again, event dogs planned / kept asleep
// v3.75 R2 (U-1 / U-4, the user's trial: "Try to randomize event enemies and enemies that hang too"): hidden [Randomizer]
// EventDogs (1: Subway room 2:2's event dogs roll before story flag 0x130 too; 0 = v3.74) and Hanging (1: Hummers and Tremers on
// a wall or ceiling are sources, rzmon_sim.h RmHangMode; 0 = v3.74), read at the start; the session's early event dogs
static int g_rmEventDogs = 1, g_rmHanging = 1, g_rmEvEarly, g_rmSelfHang;
static unsigned g_rmStorySaid[RZ_STAGES];  // v3.56 RE356: the story rule's line said (bit: which flags were set)
// v3.58 RZ358: the dead kept dead (the session): bodies kept as they died, kill bits kept, bodies whose placement stayed
// empty for a run (their type could not be made / Enemies Off), bodies lost (no kill index), bodies kept dead in saves
static int g_rmDeadKept, g_rmKilledKept, g_rmDeadHidden, g_rmDeadLost, g_rmSaveDead, g_rmSaveDeadLost;
static volatile LONG g_rmQuotaDead;
// v3.58 RZ358: the copies' types (this stage's ledger, per half's slot and copy k - 1; type 0 = no draw: the original's)
typedef struct { unsigned char type, variant, drawn, files; } RmCopyE;
static RmCopyE g_rmCopyT[2][RM_VMAX][RM_COPY_K];
static int g_rmCopyStage = -1, g_rmCopyRoom = -1, g_rmCopyVis = -1;  // the room load whose plan holds the sites below
static int g_rmCopyIdx[RM_ROOM_MAX], g_rmCopyM;                     // its slots (scan indexes)
static float g_rmCopySite[RM_ROOM_MAX][RM_COPY_K][3];
static unsigned char g_rmCopySited[RM_ROOM_MAX][RM_COPY_K];
static int g_rmCopyPer;                                              // copies per original planned (1..3; 0 = none)
static int g_rmCpDrawn, g_rmCpFiles, g_rmCpSited, g_rmCpMade, g_rmCpNot, g_rmCpByType[0x13];  // this room load
static int g_rmCpRooms, g_rmCpDrawnAll, g_rmCpMadeAll, g_rmCpFilesAll, g_rmCpSitedAll, g_rmCpRetyped;  // the session
static int g_rmCpPinKept, g_rmCpPinKeptAll;  // v3.60 EN360: pinned copies that kept the type they were pinned as (this room load / session)
static volatile LONG g_rmQuotaCopy;
static int g_rmWalterStage = -1, g_rmWalterRoom = -1;  // v3.65 RZ365C G-W5: this room load drew a Walter (GcPlan stands down too)

// ---------------------------------------------------------------- texts (MSG_RZ0 + 28 .. + 29, MSG_RZ1 + 0 .. 15)
// v3.50 RM350: All Worlds' value and description appended (RZ1 + 5 / + 6: the v3.49 ids stay as they were)
// v3.56 RE356: the row Enemies, three values Off / Same World / All Worlds (row index = kRmRowMode's): the label, Same World,
// the descriptions of Off and Same World, the cheat table's line, All Worlds and its description (the same ids, fewer used)
enum { RMT_LABEL, RMT_WORLD, RMT_D0, RMT_DWORLD, RMT_CT, RMT_ALL, RMT_DALL, RMT_N };
static int RmDescText(int mode) { return mode == RMM_ALL ? RMT_DALL : mode == RMM_OFF ? RMT_D0 : RMT_DWORLD; }  // v3.50 RM350  // v3.56 RE356
static BYTE g_txtRm[RMT_N][64];
static DWORD g_rmIdsMon[RM_ROW_N];  // v3.56 RE356: by row index (was by mode)
static int RmTextId(int k) { return k < 2 ? MSG_RZ0 + 28 + k : MSG_RZ1 + k - 2; }
typedef char RmTextsFit[RMT_N - 2 <= 16 && MSG_RZ0 + 30 <= MSG_RZ1 && MSG_RZ1 + 16 <= MSG_V50 ? 1 : -1];  // v3.50 MERGE: MSG_V50 (was MSG_END)
static const BYTE *RmText(int id)
{
    const int k = id >= MSG_RZ0 + 28 && id < MSG_RZ0 + 30 ? id - (MSG_RZ0 + 28) : id >= MSG_RZ1 && id < MSG_RZ1 + 16 ? id - MSG_RZ1 + 2 : -1;
    return k >= 0 && k < RMT_N ? g_txtRm[k] : g_txtRz[RZM_NA];
}
static void RmTexts(void)
{
    // v3.56 RE356: the row Enemies (was Monsters); its words without the "Next room." tag (the user's improvement 11)
    Encode(g_txtRm[RMT_LABEL], 64, OLW_RANDO_ENEMIES_L);
    Encode(g_txtRm[RMT_WORLD], 64, OLW_RANDO_ENEMIES_V_SAME_WORLD);
    Encode(g_txtRm[RMT_D0], 64, OLW_RANDO_ENEMIES_VD_OFF);
    Encode(g_txtRm[RMT_DWORLD], 64, OLW_RANDO_ENEMIES_VD_SAME_WORLD);
    Encode(g_txtRm[RMT_CT], 64, OLW_RANDO_CT);
    Encode(g_txtRm[RMT_ALL], 64, OLW_RANDO_ENEMIES_V_ALL_WORLDS);
    Encode(g_txtRm[RMT_DALL], 64, OLW_RANDO_ENEMIES_VD_ALL_WORLDS);
    g_rmIdsMon[0] = MSG_RZ0 + RZM_VK0;  // randomizer.inc's "Off"
    g_rmIdsMon[1] = (DWORD)RmTextId(RMT_WORLD);
    g_rmIdsMon[2] = (DWORD)RmTextId(RMT_ALL);
}

// ---------------------------------------------------------------- the row (randomizer.inc RzBuildPage)
static int RmAvail(void) { return g_enmInstalled && !g_rmFail && g_rmSelfN >= 0; }
static int RmCtOn(void)  // the cheat table's Enemy Randomizer (7700) has the runner's two create calls
{
    return memcmp((const void *)0x52CAA9, "\xE8\x52\xFE\xFF\xFF", 5) != 0 || memcmp((const void *)0x52CB2B, "\xE8\xD0\xFD\xFF\xFF", 5) != 0;
}
static int __cdecl RmInMon(BYTE *cfg, int count)
{
    int v;
    (void)cfg;
    (void)count;
    if (!RmAvail()) {
        if (((Fn2)0x4F84A0)(0, 0x11) || (((Fn1)0x5542C0)(0) & 0x0C)) ((Fn1)0x56CC40)(0x9C44);
        return 0;
    }
    GpLock();
    v = StepValue(RmRowOfMode((int)g_rzMon), RM_ROW_N);  // v3.56 RE356: by row index (Off / Same World / All Worlds)
    if (v >= 0 && v < RM_ROW_N) RzSetLocked(RZS_MON, kRmRowMode[v], "");
    GpUnlock();
    return 0;
}
static int RmMode(void) { return (int)g_rzMon >= 0 && g_rzMon < RMM_N ? (int)g_rzMon : 0; }  // v3.56 RE356
static int __cdecl RmGetMon(void) { return RmRowOfMode(RmMode()); }  // v3.56 RE356: the row index (was the mode)
static int __cdecl RmDescMon(void)
{
    if (!RmAvail()) return MSG_RZ0 + RZM_NA;
    if (g_rmCt > 0 && RmMode() != RMM_OFF) return RmTextId(RMT_CT);
    return RmTextId(RmDescText(RmMode()));  // v3.50 RM350 (All Worlds' description sits after the cheat table's)
}
static void RmRow(DWORD *r) { FillRow(r, RmInMon, RmGetMon, g_rmIdsMon, RM_ROW_N, RmTextId(RMT_LABEL), RmDescMon); }  // v3.56 RE356: 3 values

// ---------------------------------------------------------------- the scan of the stage in hand
static void RmScanStage(int stage)  // (no word of ours is in the scripts now: RmAfterScript restored them)
{
    const unsigned p0 = RzScript(stage, 0), p1 = RzScript(stage, 1);
    int v;
    g_rmScanStage = stage;
    g_rmScanHas1 = p1 != p0;
    g_rmTypes = 0;
    memset(g_rmCurT, 0, sizeof g_rmCurT), memset(g_rmCurV, 0, sizeof g_rmCurV);  // (a new world visit's ledger)
    memset(g_rmCopyT, 0, sizeof g_rmCopyT), g_rmCopyRoom = -1;                   // v3.58 RZ358: and the copies'
    for (v = 0; v < 1 + g_rmScanHas1; ++v) {
        int m;
        RmScanScript2(RzWindow(), v ? p1 : p0, stage, g_rmHanging, &g_rmScan[v]);  // v3.75 R2: + Hanging
        m = RmStockMatch(stage, v, v ? p1 : p0, &g_rmScan[v]);
        g_rmVisitOk[v] = m == 1 || (m < 0 && !g_rmScan[v].n && !g_rmScan[v].bad);
        g_rmTypes |= g_rmScan[v].types;
        if (!g_rmVisitOk[v] && !g_rmBadSaid[stage][v]++)
            LogAnomaly("randomizer", "monsters: stage %d visit %d: the script at %08X is not the stock one (%d source placement(s) of "
                       "%d%s): its monsters are left alone", stage, v, v ? p1 : p0, g_rmScan[v].n, g_rmScan[v].kind2,
                       g_rmScan[v].bad ? ", unreadable" : g_rmScan[v].overflow ? ", too many" : "");
    }
    if (!g_rmScanHas1) g_rmVisitOk[1] = 0, memset(&g_rmScan[1], 0, sizeof g_rmScan[1]);
}
// v3.105.0 PLACES: a pack's place list was written or taken back (places.inc, a frame end): the places of the scan in hand
// again (else RmPosWords takes the pack's word for another mod's and leaves the slot); its ledgers stay
static void RmPlacesAgain(void)
{
    int v, i;
    for (v = 0; v < 2; ++v)
        for (i = 0; i < g_rmScan[v].n; ++i)
            if (g_rmScan[v].s[i].yVa) memcpy(g_rmScan[v].s[i].pos, (const void *)(ULONG_PTR)(g_rmScan[v].s[i].yVa - 4u), 12);
}
// v3.110.0 EDITOR E1: the room's source placements (idx, in script order) without the ones a pack took out (*out counts them):
// the game never makes those, so there is nothing to retype, to move or to copy
static int RmRoomIdx(int vis, int room, int *idx, int *out)
{
    int i, m = 0;
    *out = 0;
    for (i = 0; i < g_rmScan[vis].n && m < RM_ROOM_MAX; ++i) {
        const RmSlot *s = &g_rmScan[vis].s[i];
        if (s->room != room) continue;
        if (s->diffVa && PlcOut(s->diffVa)) ++*out;
        else idx[m++] = i;  // (script order: the scan walks a room's objects in order)
    }
    return m;
}
static int RmVisOf(int room, unsigned start)  // which half's scan the room's script start belongs to (-1 = neither)
{
    if (room <= 0 || room >= RZ_ROOMS || !start) return -1;
    if (g_rmScan[0].roomStart[room] == start) return 0;
    if (g_rmScanHas1 && g_rmScan[1].roomStart[room] == start) return 1;
    return -1;
}

// ---------------------------------------------------------------- Playable Eileen's Gum Head guard
static int RmPeHook(DWORD va)  // a jmp into Playable Eileen's dsound.dll, listed in its SH4PE_Patches
{
    const BYTE *p = (const BYTE *)(ULONG_PTR)va;
    const HMODULE ds = GetModuleHandleA("dsound.dll");
    const CamPeList *L;
    DWORD lo = 0, hi = 0, to, i, n;
    if (!ds || p[0] != 0xE9 || !HasExport(ds, "SH4PE_Patches")) return 0;
    CamModRange(ds, &lo, &hi);
    to = va + 5 + *(const DWORD *)(p + 1);
    if (to < lo || to >= hi) return 0;
    L = (const CamPeList *)GetProcAddress(ds, "SH4PE_Patches");
    if (!L || L->magic != 0x45504853) return 0;
    n = L->count > 512 ? 512 : L->count;
    for (i = 0; i < n; ++i)
        if (L->item[i].va <= va && va < L->item[i].va + L->item[i].len) return 1;
    return 0;
}
// Gum Heads as targets: the stock game crashes at 0x45C3C4 when a Gum Head follows a group call whose caller is gone (KB
// "Gum Head null-partner crash"). With both places guarded Gum Heads are in, else out: by Playable Eileen v0.78+ or, v3.90
// GUM, by Refined itself (gumguard.inc). Kept once decided (by the first frame, long before the first room load).
static int GgState(void);  // v3.90 GUM: gumguard.inc
static int g_ggIn;         // v3.90 GUM: Refined's own hooks are in (gumguard.inc)
static int RmGumGuard(void)
{
    if (g_rmGum < 0) {
        int a = 0, b = 0;
        const int in = GgState();  // v3.90 GUM
        if (in < 0) return 0;      // v3.90 GUM: not decided yet (Playable Eileen may still patch): asked again
        __try {
            a = RmPeHook(0x49B70A), b = RmPeHook(0x45C3C0);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            a = b = 0;
        }
        g_rmGum = in;
        Log("randomizer: monsters: Gum Heads %s (%s crash guard of the Gum Head's group call: 0049B70A %s, "
            "0045C3C0 %s)", g_rmGum ? "may be rolled" : "are never rolled", g_ggIn ? "Refined's" : "Playable Eileen's",
            a || g_ggIn ? "in" : "not in", b || g_ggIn ? "in" : "not in");  // v3.90 GUM: whose
    }
    return g_rmGum;
}

// ---------------------------------------------------------------- the room load (randomizer.inc RzBeforeScript)
static BYTE *RmRecLive(unsigned id)  // the game's record of id (state != 0), NULL = none
{
    return (BYTE *)RmRecFind(ENM_RECORDS, RM_REC_N, id);
}
// v3.49 fix2 RZ349-SAVE-001: the provenance of a placement Refined just built as (type, variant): kept as it is while a
// record of Refined's lives in another room (a follower, a wanderer: that record stays Refined's)
static void RmProvAfterBuild(int stage, int half, int room, const RmSlot *s, int type, int variant)
{
    const unsigned id = EnmScriptId(stage, half, room, s->n);
    const BYTE *r = RmRecLive(id);
    if (r && RmProvOurs(&g_rmProv, r) && RmRecRoom(r) != room) return;
    RmProvPut(&g_rmProv, id, type, variant, s->type, s->variant);
}
// a room's records that Refined did not make and that hold another type than the stock one: left alone, logged (quota)
static void RmOtherSay(int stage, int room, int n)
{
    g_rmOther += n;
    if (n && LogQuota(&g_rmQuotaOther, 50))
        Log("randomizer: monsters: room %d:%d: %d record(s) of another type that Refined did not make (another writer): those "
            "placements stay as placed, the records are kept", stage, room, n);
}
// v3.58 RZ358: placement `id` (kill index k) stays empty for this room's script run: its kill bit is set now and cleared
// right after the runner (enemies.inc's g_enmHide, EnmHideRestore in EnmWrap: the gate's 3, as Follow keeps a follower's
// home empty). 1 = empty for the run (or dead for good already: its own bit)
static int RmHideRun(int stage, int k, unsigned id)
{
    int w;
    unsigned m;
    if (!EnmKillBit(stage, k, &w, &m)) return 0;
    if (ENM_KILLBITS[w] & m) return 1;
    if (g_enmHideN >= (int)(sizeof g_enmHide / sizeof g_enmHide[0])) return 0;
    ENM_KILLBITS[w] |= m;
    g_enmHide[g_enmHideN].word = w, g_enmHide[g_enmHideN].mask = m, g_enmHide[g_enmHideN].id = id;
    ++g_enmHideN;
    return 1;
}
// v3.58 RZ358: is the kill bit of (stage, k) one that enemies.inc set for this room's script run only (g_enmHide: a
// follower's home placement, a released event dog made awake after the script)? 1 = yes
static int RmHeldForRun(int stage, int k)
{
    int w, i;
    unsigned m;
    if (!EnmKillBit(stage, k, &w, &m)) return 0;
    for (i = 0; i < g_enmHideN && i < (int)(sizeof g_enmHide / sizeof g_enmHide[0]); ++i)
        if (g_enmHide[i].word == w && (g_enmHide[i].mask & m)) return 1;
    return 0;
}
// v3.58 RZ358: a body of Refined's in this room that cannot be made as the type it died as now: kept dead (1: its record
// stays, the placement empty for this run) or, without a kill index, lost (0: the caller deletes its record as before)
static int RmKeepDeadRun(int stage, int room, const RmSlot *s, unsigned id, const char *why)
{
    if (RmDeadFallback(s) == RMD_HIDE && RmHideRun(stage, s->kill, id)) {
        ++g_rmDeadHidden;
        if (LogQuota(&g_rmQuotaDead, 200))
            LogV("randomizer: monsters: room %d:%d: n%d lies dead here as another type (%s): its body record stays and its "
                 "placement stays empty for this room's build (kill index %d)", stage, room, s->n, why, s->kill);
        return 1;
    }
    ++g_rmDeadLost;
    if (LogQuota(&g_rmQuotaDead, 200))
        Log("randomizer: monsters: room %d:%d: n%d lies dead here as another type (%s) and has no kill index: its body record "
            "is deleted (it stands again)", stage, room, s->n, why);
    return 0;
}
// Monsters Off (or a room left as placed): a record in this room that Refined made as another type (an earlier randomized
// visit, still exactly that type) is deleted, so the stock create never restores Refined's record of another type; any
// other record is left alone (v3.49 fix2 RZ349-SAVE-001: provenance, rzmon_sim.h RmOffDrops). v3.58 RZ358: a body of
// such a record (state 0x0B) stays dead: its record is kept and the placement stays empty for this run (RmKeepDeadRun);
// its provenance stays Refined's (the record is still that type)
static int RmDropForeign(int stage, int half, int room, const int *idx, int m, int vis)
{
    int k, n = 0, others = 0;
    for (k = 0; k < m; ++k) {
        const RmSlot *s = &g_rmScan[vis].s[idx[k]];
        BYTE *r = RmRecLive(EnmScriptId(stage, half, room, s->n));
        if (RmOffDrops(&g_rmProv, r, stage, room)) {
            if (RmRecState(r) == 0x0B &&  // v3.58 RZ358
                RmKeepDeadRun(stage, room, s, EnmScriptId(stage, half, room, s->n), "Enemies Off or the room left as placed")) {
                g_rmCurT[vis][idx[k]] = (unsigned char)RmRecType(r), g_rmCurV[vis][idx[k]] = (unsigned char)RmRecVariant(r);
                continue;
            }
            ENM_RECDEL(r);
            ++n;
        } else if (r && RmRecRoom(r) == room && !RmProvOurs(&g_rmProv, r) && !(RmRecType(r) == s->type && RmRecVariant(r) == s->variant)) {
            ++others;
        }
        RmProvAfterBuild(stage, half, room, s, s->type, s->variant);
        g_rmCurT[vis][idx[k]] = 0, g_rmCurV[vis][idx[k]] = 0;
    }
    RmOtherSay(stage, room, others);
    return n;
}
// v3.56 RE356: a placement's position words (command 8: x at yVa - 4, y at yVa, z at yVa + 4) set to want (float bits) on
// this run's level d; 1 = every differing word written (none = 1 too)
static int RmPosWords(int d, const RmSlot *s, const float *want)
{
    int a;
    for (a = 0; a < 3; ++a) {
        unsigned u0, u1;
        memcpy(&u0, &s->pos[a], 4), memcpy(&u1, &want[a], 4);
        if (u0 != u1 && !RmStackAdd(&g_rmStack, d, (unsigned *)(ULONG_PTR)(s->yVa + 4u * (unsigned)a - 4u), u0, u1)) return 0;
    }
    return 1;
}
// v3.56 RE356: Spawn Site with Enemies Off (or a room left as placed but a boss room): each source at its site as its stock
// type (spawnsite.inc SsMonSite), its words and its standing record here moved (SsMonRecMove)
static void RmSitesStock(int stage, int half, int room, int d, int vis, const int *idx, int m)
{
    int k, left = 0, held = 0;  // v3.105.0 PLACES: + held
    for (k = 0; k < m; ++k) {
        const RmSlot *s = &g_rmScan[vis].s[idx[k]];
        float site[3], hover = 0.0f;
        int keep, n0;
        if (PlcHolds(s->yVa)) {  // v3.105.0 PLACES: a pack placed it: it stays there
            ++held;
            continue;
        }
        if (RmIsFlyer(s->type)) {  // a Hummer keeps its own height above its floor
            float base[3], cand[3];
            memcpy(base, s->pos, 12), memcpy(cand, s->pos, 12);
            if (EnmFinite3(base) && EnmSpotTest(base, cand, 0, 0.0f) == ENM_SPOT_OK && _finite(cand[1])) hover = cand[1] - s->pos[1];
        }
        {
            const BYTE *r = RmRecLive(EnmScriptId(stage, half, room, s->n));  // (recorded in another room: not made here)
            if (!SsMonSite(stage, half, room, s, s->type, 0, ENM_DOGS_AWAKE, r && RmRecStage(r) == stage && RmRecRoom(r) != room, hover,
                           site, &keep))
                continue;
        }
        n0 = d >= 0 && d < RZ_DEPTH ? g_rmStack.n[d] : 0;
        if (!RmPosWords(d, s, site)) {
            RmStackTrim(&g_rmStack, d, n0);
            ++left;
            --g_ssRmMoved, ++g_ssRmKept;  // (its site's count back)
            continue;
        }
        SsMonRecMove(EnmScriptId(stage, half, room, s->n), stage, room, s->type, s->variant, site);
    }
    g_rmLeft += left;
    if (left && LogQuota(&g_rmQuotaAnom, 20))
        LogAnomaly("randomizer", "spawn site: room %d:%d: %d placement word(s) did not hold the stock value (another mod?): left as found",
                   stage, room, left);
    PlcKeptSay(stage, room, held);  // v3.105.0 PLACES
    SsMonRoomSay(stage, room);
}
// v3.58 RZ358: a dead pick (RMW_DEAD of another type than the stock one) that cannot be made as the type it died as here:
// kept dead with its placement empty for this run (*hid; the pick back to the stock words, its record and provenance kept),
// or, without a kill index, back to the stock type with its record deleted (RmPickBack: it stands again; logged)
static void RmDeadOut(int stage, int half, int room, const RmSlot *s, RmPick *p, const RmRec *r, RmPlanStat *st,
                      unsigned char *hid, int *hidN, int *lostN, const char *why)
{
    if (RmKeepDeadRun(stage, room, s, EnmScriptId(stage, half, room, s->n), why)) {
        if (p->type != s->type || p->variant != s->variant) --st->changed;
        p->type = s->type, p->variant = s->variant;  // (no word: the gate never reads them this run)
        *hid = 1, ++*hidN;
        return;
    }
    RmPickBack(p, s, r, st, RMW_FILES);
    --st->dead, ++*lostN;
}
// v3.58 RZ358: Extra Enemies' copies of this room's originals (RmBeforeScriptC, after the placements' words: their picks are
// final). Each copy k = 1..per of an original whose plan lets it (rzmon_sim.h RmCopiesDrawn) draws its own type
// (RmCopyDraw); a drawn type whose files are not resident is loaded now (EnmEnsureFiles: only before the room's script),
// else that copy keeps its original's type (logged, bounded); with Spawn Site each drawn copy gets a site of its own
// (spawnsite.inc SsCopySite). The ledger (g_rmCopyT) holds the types for this world visit (a copy that follows you is
// rebuilt as its type: RmCopyRetype); the sites hold for this room load only.
static void RmCopyPlan(int stage, int half, int room, int vis, const int *idx, int m, const RmPlanIn *in, const RmPick *pick)
{
    const int per = EnmCopiesLive() ? (int)g_enmCopies : 0;
    unsigned ok = 0, bad = 0;
    int k, c;
    g_rmCopyStage = stage, g_rmCopyRoom = room, g_rmCopyVis = vis, g_rmCopyM = m, g_rmCopyPer = per;
    memcpy(g_rmCopyIdx, idx, sizeof idx[0] * (size_t)m);
    memset(g_rmCopySited, 0, sizeof g_rmCopySited);
    for (k = 0; k < m; ++k) {
        const RmSlot *s = &g_rmScan[vis].s[idx[k]];
        RmCopyE *e = g_rmCopyT[vis][idx[k]];
        memset(e, 0, sizeof g_rmCopyT[0][0]);
        if (per <= 0 || !RmCopiesDrawn(pick[k].type, pick[k].why)) continue;
        for (c = 1; c <= per && c <= RM_COPY_K; ++c) {
            int t = RmCopyDraw(in, s, c);  // v3.60 EN360: (was const: a pinned copy keeps its type below)
            RmCopyE *x = &e[c - 1];
            {   // v3.60 EN360: a copy whose kept state lies pinned here with its Sword keeps the type it was pinned as (Reroll By
                // Room would draw another: the store's record would no longer fit it, a fresh copy would stand by a lone Sword)
                int pt, pv, i;
                if (EnmPinnedCopyType(stage, half, room, s->n, c, &pt, &pv)) {
                    if (pt == pick[k].type && pv == pick[k].variant) {
                        ++g_rmCpPinKept;
                        continue;  // (its original's type: no draw; RmCopyPick makes it as its original)
                    }
                    for (i = 0; i < RM_TARGET_N && !(kRmTargets[i].type == pt && kRmTargets[i].variant == pv); ++i) {}
                    if (i < RM_TARGET_N) {
                        t = i, ++g_rmCpPinKept;
                    } else if (LogQuota(&g_rmQuotaCopy, 200)) {
                        Log("randomizer: monsters: copies: room %d:%d: copy %d of placement %d lies pinned as type %02X v%d, which is "
                            "no copy target now: it is made as drawn (its Sword stays)", stage, room, c, s->n, pt, pv);
                    }
                }
            }
            if (t < 0) continue;
            x->type = kRmTargets[t].type, x->variant = kRmTargets[t].variant, x->drawn = 1;
            if ((x->type != pick[k].type || x->variant != pick[k].variant) && !(ok >> t & 1u)) {
                int kbi = 0;
                if (!(bad >> t & 1u) && (EnmLoadedHere(x->type, x->variant) || EnmEnsureFiles(x->type, x->variant, &kbi))) {
                    ok |= 1u << t;
                } else {
                    if (!(bad >> t & 1u) && LogQuota(&g_rmQuotaCopy, 200))
                        Log("randomizer: monsters: copies: room %d:%d: %s's files could not be loaded (%s): those copies keep "
                            "their original's type", stage, room, kRmTargets[t].name, g_enmFilesWhy ? g_enmFilesWhy : "");
                    bad |= 1u << t;
                    x->type = pick[k].type, x->variant = pick[k].variant, x->drawn = 0, x->files = 1;
                    ++g_rmCpFiles;
                    continue;
                }
            }
            ++g_rmCpDrawn;
            if (SsOn() && !g_ssFail && SsCopySite(stage, half, room, s, c, x->type, g_rmCopySite[k][c - 1]))
                g_rmCopySited[k][c - 1] = 1, ++g_rmCpSited;
        }
    }
}
// ---------------------------------------------------------------- v3.62 EN362: the copies of ghost originals draw (Issue 7)
// ghostcopy_sim.h has the rules and the log's case. Before the room's script (RmBeforeScript, after the sources' plan): the
// room's ghost placements whose copies Enemy Copies makes (a victim or a story ghost: enemies_sim.h EnmCopyEligible3, the
// story rooms of EnmStoryCopyRoom excluded) are found by the copies' own walk (EnmWalk); each copy k = 1..x draws a type
// of the plan's pool (GcDraw: the same seed and Reroll salt as the placements); a drawn type whose files are not resident is
// loaded now (EnmEnsureFiles), else that copy keeps its original's type; a copy that lies pinned here keeps the type it was
// pinned as (EnmPinnedCopyType). The originals are never touched. The draws stay in the ledger for the world visit: a late
// copy (EnmLateCopies, beside the victim in another room) and a copy rebuilt where it followed you take the same type while
// its files are resident there (GcPick / GcRetype). [Randomizer] GhostCopies=0 (hidden): v3.61, their original's type.
#include "ghostcopy_sim.h"
static void RmFillIn(RmPlanIn *in, int stage, int half, int room, int mode, unsigned deadM, unsigned killedM);  // (below)
static const unsigned *RmRowFor(int type, int variant);  // v3.70 P4 (below): the row a descriptor made as (type, variant) takes
static int g_gcIni = 1;
static GcLedger g_gcL = { { { 0 } }, -1, 0 };
static int g_gcRoom = -1, g_gcStage = -1, g_gcHalf;  // the room load whose plan holds the draws (its own copies)
static int g_gcRooms, g_gcDrawn, g_gcFiles, g_gcPinKept, g_gcLateUsed, g_gcRetyped, g_gcFullSaid;  // the session
static volatile LONG g_gcQuota;
static volatile LONG g_gcQuotaNo;  // v3.64 CP364: the room loads without a plan
#define GC_SCAN_N 16  // ghost placements of one room (the stock scripts: at most 4)
typedef struct { int n[GC_SCAN_N], type[GC_SCAN_N], variant[GC_SCAN_N], m, stage, room, over; unsigned clearOver; } GcScan;
static int GcScanCb(void *c, int n, const BYTE *desc)
{
    GcScan *x = (GcScan *)c;
    const unsigned mw = *(const unsigned *)(desc + 0x24);
    const int type = *(const int *)desc == 2 ? EnmTypeOfDesc(desc) : -1, variant = (int)(mw >> 8 & 0xF);
    if (type < 0 || !GcOriginalDraws(type, variant) || n < 0 || n >= ENM_COPY_NS) return 0;
    if (!EnmCopyEligible3(type, variant, mw, *(const unsigned *)(desc + 0x2C), x->clearOver, g_enmStoryOn, g_enmCopyDogs)) return 0;
    if (EnmStoryCopyRoom(type, x->stage, x->room, ENM_FLAG_2DC) != ENM_STORY_OK) return 0;
    if (x->m >= GC_SCAN_N) {
        x->over = 1;
        return 0;
    }
    x->n[x->m] = n, x->type[x->m] = type, x->variant[x->m] = variant, ++x->m;
    return 0;
}
// v3.64 CP364 (QA 20): one line for a room load without a plan (ghostcopy_sim.h GcNoPlanSay: the switches once per change, a
// room's reason once per room and world visit)
static int g_gcSaidLast;                        // the last switch reason said (GC_NP_*)
static unsigned char g_gcRoomSaid[RZ_ROOMS];    // the reason said last for each room of this world visit (0 = none)
static int g_gcNoPlan[GC_NP_N];                 // this session: room loads without a plan, by reason
static void GcNoPlanLog(int stage, int room, int why)
{
    const int inRoom = room > 0 && room < RZ_ROOMS;
    if (why <= GC_NP_NONE || why >= GC_NP_N) return;
    ++g_gcNoPlan[why];
    if (!GcNoPlanSay(why, g_gcSaidLast, inRoom ? g_gcRoomSaid[room] : 0)) return;
    if (why < GC_NP_ROOM_FIRST) g_gcSaidLast = why;
    else if (inRoom) g_gcRoomSaid[room] = (unsigned char)why;
    if (LogQuota(&g_gcQuotaNo, 600))
        LogV("randomizer: monsters: ghost copies: room %d:%d: no plan: %s (their copies keep their original's type)", stage, room,
             kGcNoPlanWhy[why]);
}
// v3.64 FIX1 R4 (ghostcopy_sim.h GcReserve): a type's whole files not resident here (*files, *bytes as EnmEnsureFiles counts
// them); 0 = unknown (no model, a file id outside the table: EnmEnsureFiles refuses it anyway, so nothing to keep)
// v3.83 FIX1 JF-RESERVE-002: the keys are EnmMakeKeys' (EnmEnsureFiles' own list: + Jasper's flame file F000F0BF when his
// pictures are missing and loadable; -1 = he is refused before any read, so nothing to keep)
static int GcFilesMissing(int type, int variant, int *files, unsigned *bytes)
{
    unsigned keys[ENM_TYPE_KEYS];
    int jfBefore, jfCodeOk;
    const int n = EnmMakeKeys(type, variant, keys, &jfBefore, &jfCodeOk);
    int i;
    *files = 0, *bytes = 0;
    if (n <= 0) return 0;
    for (i = 0; i < n; ++i)
        if (!EnmResident(keys[i])) {
            const BYTE *ent = ((const BYTE *(__cdecl *)(unsigned))0x573440)(keys[i]);  // FileGetTableEntry
            if (!ent) return 0;
            *bytes += EnmFileBlock(*(const int *)(ent + 4));
            ++*files;
        }
    return 1;
}
static int g_gcResKept, g_gcResRooms;  // v3.64 FIX1 R4: the session: copies kept their original's type for the followers
// v3.64 FIX1 R4: the followers this room load still makes after the script, whose files are not resident: the wanderers'
// records here (EnmReplayWanderers), the copies that followed you here (the copies' ledger: EnmReplayCopyWanderers) and the
// pinned copies of this room in the store (PcpOrphansAtLoad); on the safe side (a follower the later tests leave out counts)
static void GcFollowerReserve(int room, int stage, int half, GcReserve *res, int *who)
{
    const BYTE *r = ENM_RECORDS;
    int i, f;
    unsigned b;
    GcReserveClear(res);
    *who = 0;
    if (!EnmFollowLive()) return;
    for (i = 0; i < 64; ++i, r += 0x50) {
        const unsigned id = *(const unsigned *)(r + 0x20);
        const int type = *(const short *)(r + 0x24), variant = *(const signed char *)(r + 0x33);
        if (*(const short *)(r + 0x26) == 0 || *(const signed char *)(r + 0x37) != room ||
            !EnmIsWanderer(id, type, *(const signed char *)(r + 0x36), room, stage, half))
            continue;
        ++*who;
        if (GcFilesMissing(type, variant, &f, &b)) GcReserveAdd(res, type, variant, f, b);
    }
    if (g_enmFollowCopies && EnmCopiesLive())
        for (i = 0; i < ENM_CW_N; ++i) {
            const EnmCw *e = &g_enmCw.e[i];
            if (!e->used || e->room != room || (int)(e->key >> 17 & 0x1F) != stage || (int)(e->key >> 16 & 1) != half) continue;
            ++*who;
            if (GcFilesMissing(e->type, e->variant, &f, &b)) GcReserveAdd(res, e->type, e->variant, f, b);
        }
    if (g_pcpOn && g_enmSnapAny && EnmCopiesLive())
        for (i = 0; i < ENM_SNAP_N; ++i) {
            const EnmSnap *e = &g_enmSnap.s[i];
            const int type = PcpRecType(e->rec), variant = (signed char)e->rec[0x33];
            if (!e->used || e->room != room || PcpKeyStage(e->key) != stage || (int)(e->key >> 16 & 1) != half) continue;
            ++*who;
            if (GcFilesMissing(type, variant, &f, &b)) GcReserveAdd(res, type, variant, f, b);
        }
}
static void GcPlan(int room)
{
    const int stage = ENM_STAGE, half = ENM_HALF() ? 1 : 0, mode = (int)g_rzMon;
    const int per = EnmCopiesLive() ? (int)g_enmCopies : 0;
    unsigned ok = 0, bad = 0, start;
    int i, k, vis, drawn = 0, files = 0, pinKept = 0, o = 0;
    int resWho = 0, resKept = 0, resSaid = 0;  // v3.64 FIX1 R4
    unsigned resBad = 0;                       // v3.64 FIX1 R4: the drawn types left unread for the followers
    char list[600];
    GcScan x;
    RmPlanIn in;
    GcReserve res;  // v3.64 FIX1 R4
    g_gcRoom = -1;
    if (g_gcL.stage != stage) GcLedgerClear(&g_gcL, stage), memset(g_gcRoomSaid, 0, sizeof g_gcRoomSaid);  // (another world: its draws are gone)  // v3.64 CP364: + the rooms' reasons said
    // v3.64 CP364 (QA 20): each early return named (ghostcopy_sim.h GcNoPlanWhy, in v3.62's order); the enemy manager's test is
    // gone (it is never on before the script: no plan was ever made). (Enemies Off: every copy is its original's type, as v3.61)
    i = GcNoPlanWhy(g_gcIni, g_rmFail, per, RM_COPY_K, stage, room, RZ_ROOMS, mode, RmCtOn(), HpTotal(), HP_STOCK_N);
    if (i != GC_NP_NONE) {
        GcNoPlanLog(stage, room, i);
        return;
    }
    if (stage != g_rmScanStage) RmScanStage(stage);
    start = ((const DWORD *)0x10A0A78)[room];
    vis = RmVisOf(room, start);
    if (vis < 0 || !g_rmVisitOk[vis] || g_rmScan[vis].roomBoss[room]) {
        GcNoPlanLog(stage, room, vis >= 0 && g_rmVisitOk[vis] ? GC_NP_BOSS : GC_NP_VISIT);  // v3.64 CP364
        return;
    }
    if (g_rmWalterStage == stage && g_rmWalterRoom == room) {  // v3.65 RZ365C G-W5: this room load drew a Walter: as a boss room
        GcNoPlanLog(stage, room, GC_NP_BOSS);
        return;
    }
    memset(&x, 0, sizeof x);
    x.stage = stage, x.room = room, x.clearOver = *(const unsigned *)0x10A0EAC;
    k = EnmWalk(room, GcScanCb, &x);
    if (k < 0 || !x.m) {
        GcNoPlanLog(stage, room, k < 0 ? GC_NP_WALK : GC_NP_NOGHOST);  // v3.64 CP364
        return;
    }
    RmFillIn(&in, stage, half, room, mode, 0, 0);
    GcFollowerReserve(room, stage, half, &res, &resWho);  // v3.64 FIX1 R4: what the followers still read after the script
    list[0] = 0;
    for (i = 0; i < x.m; ++i) {
        GcEntry *e = GcLedgerPut(&g_gcL, stage, half, room, x.n[i]);
        if (!e) {
            if (!g_gcFullSaid++)
                Log("randomizer: monsters: ghost copies: the ledger is full (%d placements this world visit): the copies of the "
                    "others keep their original's type", GC_LEDGER_N);
            continue;
        }
        for (k = 1; k <= per; ++k) {
            int t, pt, pv, ty, va, kbi = 0;
            e->type[k - 1] = 0, e->variant[k - 1] = 0, e->files[k - 1] = 0;
            if (EnmPinnedCopyType(stage, half, room, x.n[i], k, &pt, &pv)) {  // (its Sword's copy keeps what it was pinned as)
                ++pinKept;
                if (pt != x.type[i] || pv != x.variant[i]) e->type[k - 1] = (unsigned char)pt, e->variant[k - 1] = (unsigned char)pv;
                continue;
            }
            if ((t = GcDraw(&in, room, x.n[i], k)) < 0) continue;
            ty = kRmTargets[t].type, va = kRmTargets[t].variant;
            if (ty == x.type[i] && va == x.variant[i]) continue;  // (it drew its original's own type)
            if (!(ok >> t & 1u)) {
                if ((resBad >> t & 1u) || (!(bad >> t & 1u) && (res.n || res.overFiles) && !EnmLoadedHere(ty, va))) {  // v3.64 FIX1 R4
                    int m, rm, fit = (resBad >> t & 1u) ? GC_FIT_FILES : GC_FIT_OK;
                    unsigned need, rn;
                    GcReserveSum(&res, ty, va, &rm, &rn);
                    if (fit == GC_FIT_OK && rm && GcFilesMissing(ty, va, &m, &need)) {
                        const BYTE *const arena = (const BYTE *)0x11B6000;  // gArena: base, cur, end (as EnmEnsureFiles)
                        const unsigned freeB = (unsigned)(*(BYTE *const *)(arena + 8) - *(BYTE *const *)(arena + 4));
                        const int extraN = g_enmExtraStage == stage && g_enmExtraRoom == ENM_ROOM ? g_enmExtraN : 0;
                        fit = GcFilesFit(extraN, m, rm, ENM_EXTRA_MAX, freeB, need, rn, ENM_ARENA_KEEP);
                        if (fit != GC_FIT_OK && !resSaid++ && LogQuota(&g_gcQuota, 200))
                            Log("randomizer: monsters: ghost copies: room %d:%d: %s's files are not read: the room's %d follower(s) still "
                                "need %d file(s) / %u KB after the script (%s: %d extra files read here, %u KB free, 30 MB kept): "
                                "those copies keep their original's type", stage, room, kRmTargets[t].name, resWho, rm, rn >> 10,
                                fit == GC_FIT_FILES ? "16 extra files a room" : "file memory", extraN, freeB >> 10);
                    }
                    if (fit != GC_FIT_OK) {
                        bad |= 1u << t, resBad |= 1u << t;
                        e->files[k - 1] = 1, ++files, ++resKept;
                        continue;
                    }
                }
                if (!(bad >> t & 1u) && (EnmLoadedHere(ty, va) || EnmEnsureFiles(ty, va, &kbi))) {
                    ok |= 1u << t;
                } else {
                    if (!(bad >> t & 1u) && LogQuota(&g_gcQuota, 200))
                        Log("randomizer: monsters: ghost copies: room %d:%d: %s's files could not be loaded (%s): those copies keep "
                            "their original's type", stage, room, kRmTargets[t].name, g_enmFilesWhy ? g_enmFilesWhy : "");
                    bad |= 1u << t;
                    e->files[k - 1] = 1, ++files;
                    continue;
                }
            }
            e->type[k - 1] = (unsigned char)ty, e->variant[k - 1] = (unsigned char)va, ++drawn;
            if (o < (int)sizeof list - 80) {
                const int w = _snprintf_s(list + o, sizeof list - o, _TRUNCATE, "%sn%d copy %d %s -> %s", o ? "; " : "", x.n[i], k,
                                          RmTypeName(x.type[i]), kRmTargets[t].name);
                o = w < 0 ? (int)sizeof list - 1 : o + w;
            }
        }
    }
    g_gcRoom = room, g_gcStage = stage, g_gcHalf = half;
    ++g_gcRooms, g_gcDrawn += drawn, g_gcFiles += files, g_gcPinKept += pinKept;
    g_gcResKept += resKept, g_gcResRooms += resKept > 0;  // v3.64 FIX1 R4
    if (LogQuota(&g_gcQuota, 2000))
        Log("randomizer: monsters: ghost copies: room %d:%d: %d ghost original(s) (victims / story ghosts: they stay themselves), %d "
            "cop%s drawn another type, %d kept their original's type (files), %d kept the type %s pinned as%s", stage, room, x.m,
            drawn, drawn == 1 ? "y" : "ies", files, pinKept, pinKept == 1 ? "it was" : "they were", x.over ? "; more than 16 ghost "
            "placements: the rest keep their type" : "");
    if (o) LogV("randomizer: monsters: ghost copies: room %d:%d: %s", stage, room, list);
}
// RmCopyPick: copy k of ghost placement n of room `home`, made in `room`: 1 = *type / *variant are its draw. In its own
// room: this room load's plan; elsewhere (a late copy): the ledger's draw while that type's files are resident here
static int GcPick(int home, int room, int n, int k, int *type, int *variant)
{
    const int stage = ENM_STAGE, half = ENM_HALF() ? 1 : 0;
    int t, v;
    if (!g_gcIni || g_rmFail || (g_rzMon != RMM_WORLD && g_rzMon != RMM_ALL) || g_gcL.stage != stage ||
        !GcLedgerType(&g_gcL, stage, half, home, n, k, &t, &v))
        return 0;  // (Enemies Off since the plan, or another world: its original's type)
    if (home == room) {
        if (g_gcRoom != room || g_gcStage != stage || g_gcHalf != half) return 0;  // (no plan of this room load: its own type)
    } else {
        if (!EnmLoadedHere(t, v)) return 0;  // (a late copy is made in play: no file is loaded then)
        ++g_gcLateUsed;
    }
    *type = t, *variant = v;
    return 1;
}
// RmCopyRetype for a placement that is no source: a ghost placement's copy made as (type, variant), its variant from the
// ledger when the caller has none. 1 = d is the copy's
static int GcRetype(int room, int n, int k, int type, int variant, BYTE *d)
{
    int t, v;
    if (!g_gcIni || !d || *(const int *)d != 2) return 0;
    if (variant < 0) {
        if (!GcLedgerType(&g_gcL, ENM_STAGE, ENM_HALF() ? 1 : 0, room, n, k, &t, &v) || t != type) return 0;
        variant = v;
    }
    if (!GcFixDesc(d, EnmTypeOfDesc(d), type, variant, RmRowFor(type, variant) /* v3.70 P4 */)) return 0;
    ++g_gcRetyped;
    return 1;
}
// v3.58 RZ358 (enemies.inc EnmMakeOne): copy k of original n of room `home`, made in `room`: 1 = this room load's plan has
// its type (*type / *variant: drawn, or its original's when the drawn type's files could not be loaded) and *sited = 1
// with *site = its own site (Spawn Site); 0 = no plan (a copy of its original's type, as v3.57)
static int GcPick(int home, int room, int n, int k, int *type, int *variant);  // v3.62 EN362 (below)
static int RmCopyPick(int home, int room, int n, int k, int *type, int *variant, float *site, int *sited)
{
    int j;
    *sited = 0;
    if (GcPick(home, room, n, k, type, variant)) return 1;  // v3.62 EN362: a ghost original's copy (its draw; no site of its own)
    if (g_rmFail || home != room || g_rmCopyRoom != home || g_rmCopyStage != ENM_STAGE || g_rmCopyVis < 0 || g_rmCopyPer <= 0 ||
        k < 1 || k > RM_COPY_K)
        return 0;
    for (j = 0; j < g_rmCopyM; ++j) {
        const int i = g_rmCopyIdx[j];
        const RmCopyE *e = &g_rmCopyT[g_rmCopyVis][i][k - 1];
        if (g_rmScan[g_rmCopyVis].s[i].n != n || g_rmScan[g_rmCopyVis].s[i].room != room) continue;
        if (!e->drawn && !e->files) return 0;
        *type = e->type, *variant = e->variant;
        if (g_rmCopySited[j][k - 1]) memcpy(site, g_rmCopySite[j][k - 1], 12), *sited = 1;
        return 1;
    }
    return 0;
}
// v3.58 RZ358 (enemies.inc EnmMakeOne, EnmCopyDescFor): copy cid's descriptor (its original's placement, rebuilt from
// its room's script) made as (type, variant): a copy that drew its own type, made in its room or rebuilt away from it (it
// followed you, a wanderer: variant = its record's). Only a copy target (rzmon_sim.h RM_COPY_TARGETS) of a source
// placement of this stage's scan; variant < 0 = the variant this world visit's draw gave that type (the ledger).
// 1 = made so (d is the copy's); 0 = not (the caller refuses, as v3.57)
static int GcRetype(int room, int n, int k, int type, int variant, BYTE *d);  // v3.62 EN362 (below)
static int RmCopyRetype(unsigned cid, int type, int variant, BYTE *d)
{
    const int room = EnmCopyRoomOf(cid), n = EnmCopyNOf(cid), k = EnmCopyKOf(cid);
    int r = 0;
    if (g_rmFail || g_rmScanStage < 0 || ENM_STAGE != g_rmScanStage || room <= 0 || room >= RZ_ROOMS || k < 1 || k > RM_COPY_K ||
        type <= 0 || type >= RM_TYPE_MAX)
        return 0;
    __try {
        const int vis = RmVisOf(room, ((const DWORD *)0x10A0A78)[room]);
        const int i = vis >= 0 && g_rmVisitOk[vis] ? RmSlotOf(&g_rmScan[vis], room, n) : -1;
        const RmCopyE *e = i >= 0 ? &g_rmCopyT[vis][i][k - 1] : NULL;
        int t;
        if (e && variant < 0 && e->drawn && e->type == type) variant = e->variant;
        t = variant >= 0 ? RmTargetIndex(type, variant) : -1;
        if (e && t >= 0 && (RM_COPY_TARGETS >> t & 1u)) {
            RmFixDescTo(d, &g_rmScan[vis].s[i], type, variant, RmRowFor(type, variant) /* v3.70 P4 */);
            ++g_rmCpRetyped;
            r = 1;
        } else if (!e) {  // v3.62 EN362: no source slot: a ghost placement's copy made as its draw (ghostcopy_sim.h GcFixDesc)
            r = GcRetype(room, n, k, type, variant, d);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r = 0;
    }
    return r;
}
// v3.58 RZ358 (enemies.inc EnmMakeOne): what became of a planned copy (made = it stands now, as `type`)
static void RmCopyResult(int type, int made)
{
    if (!made) {
        ++g_rmCpNot;
        return;
    }
    ++g_rmCpMade;
    if (type >= 0 && type < 0x13) ++g_rmCpByType[type];
}
// v3.58 RZ358 (enemies.inc EnmMakeCopies, after the room's copies): one line per randomized room with copies
static void RmCopiesSay(int stage, int room)
{
    char by[300];
    int t, b = 0;
    if (g_rmCpPinKept && g_rmCopyRoom == room && g_rmCopyStage == stage) {  // v3.60 EN360
        g_rmCpPinKeptAll += g_rmCpPinKept;
        Log("randomizer: monsters: copies: room %d:%d: %d pinned cop%s kept the type %s pinned as (its Sword stays with it)",
            stage, room, g_rmCpPinKept, g_rmCpPinKept == 1 ? "y" : "ies", g_rmCpPinKept == 1 ? "it was" : "they were");
        g_rmCpPinKept = 0;
    }
    if (g_rmCopyRoom != room || g_rmCopyStage != stage || g_rmCopyPer <= 0 || g_rmCpDrawn + g_rmCpFiles + g_rmCpMade + g_rmCpNot == 0)
        return;
    by[0] = 0;
    for (t = 0; t < 0x13; ++t)
        if (g_rmCpByType[t]) b += sprintf_s(by + b, sizeof by - b, "%s%s %d", b ? ", " : "", RmTypeName(t), g_rmCpByType[t]);
    ++g_rmCpRooms, g_rmCpDrawnAll += g_rmCpDrawn, g_rmCpMadeAll += g_rmCpMade, g_rmCpFilesAll += g_rmCpFiles, g_rmCpSitedAll += g_rmCpSited;
    if (LogQuota(&g_rmQuotaCopy, 4000))
        Log("randomizer: monsters: copies x%d: room %d:%d: %d made, types %s; %d drawn by the seed (%d at a site of their own), %d kept "
            "their original's type (files), %d not made (the copies' line says why)", g_rmCopyPer + 1, stage, room, g_rmCpMade,
            b ? by : "none", g_rmCpDrawn, g_rmCpSited, g_rmCpFiles, g_rmCpNot);
    g_rmCopyRoom = -1;  // (said once: later copies of this room load are its originals' own type)
}
// ---------------------------------------------------------------- v3.65 RZ365C: Enemy Types (DESIGN 2 / 4; W-C)
// The shares (W-R's WtPlanShares over the pool, rerolled By World / By Room, the legacy flag), the guards of the six new
// targets (rzmon_sim.h RmGuardAllowed) and their inputs: the story flags, Walter's nav file (RmNavRoom over the .rdata
// table), the hidden WheelchairSubway, the live enemies of the room. Session counts for RmSessionLine.
static volatile LONG g_rmWheelSub = -1;  // [Randomizer] WheelchairSubway (hidden, Q8; default 0 = Subway rooms 0 / 1 out)
static int RmWheelSubway(void)
{
    if (g_rmWheelSub < 0)
        InterlockedExchange(&g_rmWheelSub, g_iniFallback ? 0 : GetPrivateProfileIntA("Randomizer", "WheelchairSubway", 0, g_iniPath) == 1);
    return g_rmWheelSub == 1;
}
static volatile LONG g_rmMenuWorld = -1;  // the last room load's Same World set for the menu: stage << 24 | world targets
static int g_rmLegacyRooms, g_rmWeightedRooms, g_rmEmptyRooms;  // room plans by their draw (the session)
static int g_rmNewDrawn[RM_TARGET_N], g_rmRolled[RM_TARGET_N];   // the session: new targets made; every roll's target
static double g_rmRollExp[RM_TARGET_N];                         // the session: each roll's expected share (the shares of its pool)
static int g_rmGuardOut[RMG_N];                                 // the session: room plans a guard kept a new target out of, by rule
static int g_rmWalterRooms, g_rmNavBad;                         // G-W5 rooms; RmNavRoom found no stock table
static volatile LONG g_rmQuotaDraw, g_rmQuotaNew;
// ---------------------------------------------------------------- v3.70 P4: Story Ghosts > Ghosts Appear (R1_STORY_GHOSTS.md)
// [Randomizer] StoryGhosts 1 = Any Time (randomizer.inc g_rzGhosts) lifts G-JA 236, G-RI 38F and (v3.70 fix 2: G-CY 130 stays a guard) and, only with the
// wrapper below, G-CY 13E (rzmon_sim.h RmGuardAllowed). Cynthia's create (0x4B58C0) ends itself while story flag 13E is
// clear (en_4b2cb0.c:1564: test byte [13D80C7], 40h at 0x4B59B1). A placement Refined makes Cynthia (0C v0) in Any Time
// gets a PRIVATE descriptor row: its script words command 7 / type become command 6 / &g_rmCynRow for the length of the
// room script (RmStackAdd, restored in RmAfterScript's __finally like every other word), so the game's script runner copies
// update / RmCynCreate / destroy / late from this row. RmCynCreate sets bit 6 of 13D80C7 around her own create only
// (__finally puts it back; left alone when it was set). No exe byte is written: stock Cynthias keep the stock row 0x615408.
// The three stock sites are byte-checked once at the start (all or nothing: else no wrapper and 13E stays a guard).
#define RM_CYN_ROW 0x00615408u      // gEnemyTypeDescriptors[0x0C] (en_46ff50.c:181)
#define RM_CYN_CREATE 0x004B58C0u   // func_004B58C0, Cynthia's create (cdecl, one Task *)
#define RM_CYN_FLAG_VA 0x013D80C7u  // story flag 0x13E: gStoryFlags 0x13D80A0 + 0x27, bit 6
#define RM_CYN_FLAG_BIT 0x40u
static unsigned g_rmCynRow[4];      // update, RmCynCreate, destroy, late (the stock row's words but the create)
static int g_rmCynWrap;             // 1 = installed (RmCynInstall)
static const char *g_rmCynWhy = "not checked";
static int g_rmCynCalls, g_rmCynSet, g_rmCynBad, g_rmCynFault;  // the session: wrapped creates, 13E set by the wrapper, byte not as before after, faults
static volatile LONG g_rmCynQuota;
static int g_rmAtMade[RM_TARGET_N];  // the session: made past a guard only Any Time lifts, by target
static int g_rmAtWords;              // the session: Cynthia placements put back (a command / type word was not stock)
static int g_rmAtRooms;              // the session: room plans in Any Time
static void __cdecl RmCynCreate(void *task)
{
    volatile unsigned char *const b = (volatile unsigned char *)(ULONG_PTR)RM_CYN_FLAG_VA;
    const unsigned char before = *b;
    const unsigned char old = RmFlagWrapBegin(b, RM_CYN_FLAG_BIT);
    unsigned char after;
    ++g_rmCynCalls;
    if (!old) ++g_rmCynSet;
    __try {
        ((void(__cdecl *)(void *))(ULONG_PTR)RM_CYN_CREATE)(task);
    } __finally {
        RmFlagWrapEnd(b, RM_CYN_FLAG_BIT, old);
        if (AbnormalTermination()) ++g_rmCynFault;
    }
    after = *b;
    if (after != before) ++g_rmCynBad;
    if (LogQuota(&g_rmCynQuota, 40))
        Log("randomizer: monsters: Cynthia's create (Any Time wrapper): story byte 13D80C7 %02X before, %02X after (flag 13E %s "
            "for her create only)%s", before, after, old ? "already set: left" : "set", after != before ? ": NOT AS BEFORE" : "");
}
static void RmCynInstall(void)  // RmInit (once, before any room load)
{
    static const Site kRow = { RM_CYN_ROW, { 0x00, 0x87, 0x4B, 0x00, 0xC0, 0x58, 0x4B, 0x00, 0x60, 0x5D, 0x4B, 0x00, 0xE0, 0x2C, 0x4B,
                                             0x00 }, 16 };  // 004B8700 004B58C0 004B5D60 004B2CE0
    static const Site kHead = { RM_CYN_CREATE, { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0x53, 0x56, 0x8B, 0x75, 0x08, 0x57, 0x6A, 0x0C,
                                                 0x56, 0xE8 }, 16 };  // push ebp .. push 0Ch; push esi; call EnemyAllocWorkStruct
    static const Site kGate = { 0x4B59B1, { 0xF6, 0x05, 0xC7, 0x80, 0x3D, 0x01, 0x40, 0x75, 0x0E }, 9 };  // test byte [13D80C7], 40h; jnz
    g_rmCynWrap = 0, g_rmCynRowVa = 0, g_rmCynCreateVa = 0;
    __try {
        if (!SiteOk(&kRow)) g_rmCynWhy = "the type row 00615408 is not the stock one";
        else if (!SiteOk(&kHead)) g_rmCynWhy = "Cynthia's create 004B58C0 is not the stock code (another hook?)";
        else if (!SiteOk(&kGate)) g_rmCynWhy = "her story gate at 004B59B1 is not the stock test of 13D80C7 bit 6";
        else {
            memcpy(g_rmCynRow, (const void *)(ULONG_PTR)RM_CYN_ROW, sizeof g_rmCynRow);
            g_rmCynRow[1] = (unsigned)(ULONG_PTR)RmCynCreate;
            g_rmCynCreateVa = g_rmCynRow[1], g_rmCynRowVa = (unsigned)(ULONG_PTR)g_rmCynRow;
            g_rmCynWrap = 1, g_rmCynWhy = "installed";
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_rmCynWrap = 0, g_rmCynRowVa = 0, g_rmCynCreateVa = 0, g_rmCynWhy = "faulted reading the stock bytes";
    }
}
// ---------------------------------------------------------------- v3.81 R1: Andrew included (NOTES_R1.md)
// A private type row (as Cynthia's) is NOT enough for him: ghosts that follow Henry (0x4852B0) and pinned ghosts met again
// (0x4853A0) are made from the STOCK row 0x615428 (func_00470050), and his stock create with 665 / 2E4 clear frees its task
// and goes on writing into it (rzmon_sim.h RmAndGateKills); the 30 Hz gate and smoothing know a monster by its update
// pointer 0x47DBA0 (sh4windowmod.c kGateFn). So the three functions get an entry jump instead (all or nothing, byte-checked):
// create 0x47B4E0 (RmAndCreate: an Andrew the stock gate would end is registered and created with the clear bits set),
// update 0x47DBA0 (RmAndUpdate: a registered Andrew updates with them set; any other runs the stock gate exactly), hit
// receiver 0x47AEA0 (RmAndHit: a registered Andrew's hits with 665 set, so he goes down at HP 0). The bits are put back
// after each call (__finally; a bit that was set is left alone). The task pointer stays 0x47DBA0, so nothing else changes.
#define RM_AN_CREATE 0x0047B4E0u
#define RM_AN_UPDATE 0x0047DBA0u
#define RM_AN_UPDATE_BODY 0x0047DBADu  // past its gate (test [13D80FC], 10h; jz ret): push ebx; mov ebx, [esp + 8]
#define RM_AN_HIT 0x0047AEA0u
#define RM_AN_ROOM_VA 0x00FD5A94u      // the room (0x46F530: mov eax, [0FD5A94h]; ret)
static RmAndReg g_rmAnReg;
static int g_rmAnWrap;             // 1 = the three jumps are in (RmAndInstall); Any Time then lifts both G-AN rules
static int g_rmAnLive;             // 1 = the jumps are in the exe (stays 1 even if a fault turned g_rmAnWrap off)
static const char *g_rmAnWhy = "not checked";
static BYTE *g_rmAnStub;           // the moved first instructions of create / hit + a jump back (VirtualAlloc, executable)
static int g_rmAnCreates, g_rmAnRegd, g_rmAnUpd, g_rmAnHits, g_rmAnBad, g_rmAnFault, g_rmAn2dcSaid;
static volatile LONG g_rmAnQuota;
static void RmAndFault(const char *where)
{
    ++g_rmAnFault;
    if (g_rmAnWrap) {
        g_rmAnWrap = 0;  // no new random Andrew this session (the registered ones keep their wrapper: safer than the stock gate)
        LogAnomaly("randomizer", "monsters: Andrew's %s faulted: no new random Andrew this session (G-AN guards back)", where);
    }
}
// v3.81 REV381B AND-REG-001: before a new entry, forget every registered task that is no longer an Andrew (its update
// pointer [task + 0x404] is not his): the round robin of a full registry then cannot push out a live one for a dead one.
static void RmAndRegSweep(void)
{
    int i;
    for (i = 0; i < RM_AN_REG_N; ++i) {
        const BYTE *t = (const BYTE *)g_rmAnReg.t[i];
        if (!t) continue;
        __try {
            if (*(const DWORD *)(t + 0x404) != RM_AN_UPDATE && !PaIsMe(t)) g_rmAnReg.t[i] = NULL;  // v3.102.0 PLAYAS: + the played Andrew: his update is the block's for a while
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            g_rmAnReg.t[i] = NULL;
        }
    }
}
static void __cdecl RmAndCreate(void *task)
{
    volatile unsigned char *const a = (volatile unsigned char *)(ULONG_PTR)RM_AN_665_VA;
    volatile unsigned char *const b = (volatile unsigned char *)(ULONG_PTR)RM_AN_2E4_VA;
    const unsigned char a0 = *a, b0 = *b;
    const int room = *(volatile const int *)(ULONG_PTR)RM_AN_ROOM_VA;
    const int wrap = RmAndGateKills(a0, b0, room);
    unsigned char oa = RM_AN_665_BIT, ob = RM_AN_2E4_BIT;
    ++g_rmAnCreates;
    RmAndRegDrop(&g_rmAnReg, task);
    if (wrap) {
        oa = RmFlagWrapBegin(a, RM_AN_665_BIT), ob = RmFlagWrapBegin(b, RM_AN_2E4_BIT);
        RmAndRegSweep();
        RmAndRegAdd(&g_rmAnReg, task);  // (before the call: his record restore inside the create already counts as his)
        ++g_rmAnRegd;
    }
    __try {
        ((void(__cdecl *)(void *))(void *)g_rmAnStub)(task);
    } __finally {
        if (wrap) RmFlagWrapEnd(b, RM_AN_2E4_BIT, ob), RmFlagWrapEnd(a, RM_AN_665_BIT, oa);
        if (AbnormalTermination()) RmAndFault("create");
    }
    if (wrap && ((*a ^ a0) & RM_AN_665_BIT || (*b ^ b0) & RM_AN_2E4_BIT)) ++g_rmAnBad;
    if (wrap && LogQuota(&g_rmAnQuota, 40))
        Log("randomizer: monsters: Andrew's create (Any Time wrapper): room %d, story bytes 13D816C %02X / 13D80FC %02X before, "
            "%02X / %02X after (flags 665 / 2E4 set for his create, update and hits only)%s", room, a0, b0, *a, *b,
            ((*a ^ a0) & RM_AN_665_BIT || (*b ^ b0) & RM_AN_2E4_BIT) ? ": NOT AS BEFORE" : "");
}
static void __cdecl RmAndUpdate(void *task)
{
    volatile unsigned char *const a = (volatile unsigned char *)(ULONG_PTR)RM_AN_665_VA;
    volatile unsigned char *const b = (volatile unsigned char *)(ULONG_PTR)RM_AN_2E4_VA;
    unsigned char oa, ob;
    if (!RmAndRegHas(&g_rmAnReg, task)) {  // the stock gate, exactly
        if (*b & RM_AN_2E4_BIT) ((void(__cdecl *)(void *))(ULONG_PTR)RM_AN_UPDATE_BODY)(task);
        return;
    }
    ++g_rmAnUpd;
    oa = RmFlagWrapBegin(a, RM_AN_665_BIT), ob = RmFlagWrapBegin(b, RM_AN_2E4_BIT);
    __try {
        ((void(__cdecl *)(void *))(ULONG_PTR)RM_AN_UPDATE_BODY)(task);
    } __finally {
        RmFlagWrapEnd(b, RM_AN_2E4_BIT, ob), RmFlagWrapEnd(a, RM_AN_665_BIT, oa);
        if (AbnormalTermination()) RmAndFault("update");
    }
}
static void __cdecl RmAndHit(void *task, int result)  // a deferred action: action(data = his task, result)
{
    volatile unsigned char *const a = (volatile unsigned char *)(ULONG_PTR)RM_AN_665_VA;
    unsigned char oa;
    if (!RmAndRegHas(&g_rmAnReg, task)) {
        ((void(__cdecl *)(void *, int))(void *)(g_rmAnStub + 16))(task, result);
        return;
    }
    ++g_rmAnHits;
    oa = RmFlagWrapBegin(a, RM_AN_665_BIT);
    __try {
        ((void(__cdecl *)(void *, int))(void *)(g_rmAnStub + 16))(task, result);
    } __finally {
        RmFlagWrapEnd(a, RM_AN_665_BIT, oa);
        if (AbnormalTermination()) RmAndFault("hit receiver");
    }
}
static void RmAndStubAt(BYTE *s, const BYTE *moved, int n, DWORD back)  // moved bytes + jmp back
{
    const DWORD rel = back - ((DWORD)(ULONG_PTR)s + (DWORD)n + 5u);
    memcpy(s, moved, n);
    s[n] = 0xE9;
    memcpy(s + n + 1, &rel, 4);
}
static void RmAndInstall(void)  // RmInit (once, before any room load); fail closed: no jump -> the G-AN guards stay
{
    static const Site kRow = { 0x615428, { 0xA0, 0xDB, 0x47, 0x00, 0xE0, 0xB4, 0x47, 0x00, 0xA0, 0xB7, 0x47, 0x00, 0x80, 0xD2, 0x4A,
                                           0x00 }, 16 };  // 0047DBA0 0047B4E0 0047B7A0 004AD280
    static const Site kCreate = { RM_AN_CREATE, { 0x55, 0x8B, 0xEC, 0x51, 0x53, 0x56, 0x8B, 0x75, 0x08, 0x57, 0x6A, 0x0E }, 12 };
    static const Site kGate = { 0x47B517, { 0xF6, 0x05, 0x6C, 0x81, 0x3D, 0x01, 0x20, 0x74, 0x13, 0xF6, 0x05, 0xFC, 0x80, 0x3D, 0x01,
                                            0x10, 0x75, 0x13 }, 18 };  // test [13D816C], 20h; jz; test [13D80FC], 10h; jnz
    static const Site kUpdate = { RM_AN_UPDATE, { 0xF6, 0x05, 0xFC, 0x80, 0x3D, 0x01, 0x10, 0x0F, 0x84, 0x87, 0x00, 0x00, 0x00, 0x53,
                                                  0x8B, 0x5C }, 16 };  // test [13D80FC], 10h; jz 47DC34; push ebx; mov ebx, [esp+8]
    static const Site kHit = { RM_AN_HIT, { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x83, 0xEC, 0x64, 0x53, 0x56, 0x57 }, 12 };
    static const Site kHit665 = { 0x47AFF5, { 0xF6, 0x05, 0x6C, 0x81, 0x3D, 0x01, 0x20 }, 7 };  // (and 0x47B124)
    static const Site kRoom = { 0x46F530, { 0xA1, 0x94, 0x5A, 0xFD, 0x00, 0xC3 }, 6 };
    g_rmAnWrap = 0;
    __try {
        if (!SiteOk(&kRow)) g_rmAnWhy = "the type row 00615428 is not the stock one";
        else if (!SiteOk(&kCreate)) g_rmAnWhy = "Andrew's create 0047B4E0 is not the stock code (another hook?)";
        else if (!SiteOk(&kGate)) g_rmAnWhy = "his create gate at 0047B517 is not the stock test of 665 / 2E4";
        else if (!SiteOk(&kUpdate)) g_rmAnWhy = "his update 0047DBA0 is not the stock code (another hook?)";
        else if (!SiteOk(&kHit) || !SiteOk(&kHit665)) g_rmAnWhy = "his hit receiver 0047AEA0 is not the stock code";
        else if (!SiteOk(&kRoom)) g_rmAnWhy = "the room getter 0046F530 is not the stock code";
        else if ((g_rmAnStub = (BYTE *)VirtualAlloc(NULL, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE)) == NULL)
            g_rmAnWhy = "no executable memory for the moved instructions";
        else {
            RmAndStubAt(g_rmAnStub, kCreate.stock, 6, RM_AN_CREATE + 6);  // push ebp; mov ebp, esp; push ecx; push ebx; push esi
            RmAndStubAt(g_rmAnStub + 16, kHit.stock, 6, RM_AN_HIT + 6);  // push ebp; mov ebp, esp; and esp, -16
            FlushInstructionCache(GetCurrentProcess(), g_rmAnStub, 64);
            // the hit receiver and the update first (both pass through until a create registers someone), the create last
            if (!PokeBranch(RM_AN_HIT, 0xE9, (const void *)RmAndHit, 6)) g_rmAnWhy = "the jump into his hit receiver was not written";
            else if (g_rmAnLive = 1, !PokeBranch(RM_AN_UPDATE, 0xE9, (const void *)RmAndUpdate, 7))
                g_rmAnWhy = "the jump into his update was not written (his hit receiver's passes through)";
            else if (!PokeBranch(RM_AN_CREATE, 0xE9, (const void *)RmAndCreate, 6))
                g_rmAnWhy = "the jump into his create was not written (update / hits pass through)";
            else g_rmAnWrap = 1, g_rmAnWhy = "installed";
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_rmAnWrap = 0, g_rmAnWhy = "faulted reading the stock bytes";
    }
}
// the row a rebuilt / copied descriptor made as (type, variant) takes: Cynthia's private row in Any Time, else the stock row
static const unsigned *RmRowFor(int type, int variant)
{
    if (type == RM_CYN_TYPE && variant == 0 && g_rmCynWrap && RzGhostsAnyTime()) return g_rmCynRow;
    return (const unsigned *)(ULONG_PTR)(RM_TYPE_TAB + 16u * (unsigned)type);
}
// Cynthia's two script words for slot s at run level d (command 7 -> 6 first, then type -> &row; 1 = both written; the
// caller trims both back on 0)
static int RmCynWords(int d, const RmSlot *s)
{
    if (!g_rmCynWrap || s->typeVa < 4u) return 0;
    if (!RmStackAdd(&g_rmStack, d, (unsigned *)(ULONG_PTR)(s->typeVa - 4u), RM_CMD7_WORD, RM_CMD6_WORD)) return 0;
    return RmStackAdd(&g_rmStack, d, (unsigned *)(ULONG_PTR)s->typeVa, s->type, g_rmCynRowVa);
}
static const BYTE g_rmSgBlank[4] = { 0, 0x80, 0xFF, 0xFF };
static BYTE g_rmSgTxt[RM_SG_N][64];
static void RmSgTexts(void)  // the row's words (ol_words.h: DRAFT, the Options Layout session's words replace them)
{
    Encode(g_rmSgTxt[0], 64, OLW_ENEMYSPAWNS_GHOSTS_APPEAR_V_STORY);
    Encode(g_rmSgTxt[1], 64, OLW_ENEMYSPAWNS_GHOSTS_APPEAR_V_ANY_TIME);
    Encode(g_rmSgTxt[2], 64, OLW_ENEMYSPAWNS_GHOSTS_APPEAR_VD_STORY);
    Encode(g_rmSgTxt[3], 64, OLW_ENEMYSPAWNS_GHOSTS_APPEAR_VD_ANY_TIME);
    Encode(g_rmSgTxt[4], 64, OLW_ENEMYSPAWNS_GHOSTS_APPEAR_VD_ANY_TIME_NOCYN);  // v3.70 fix 2 (audit D8)
    g_rzIdsGhosts[0] = RM_SG_ID0, g_rzIdsGhosts[1] = RM_SG_ID0 + 1;
}
static const BYTE *RmSgText(int id)  // MsgText: MSG_V66 + 128 .. 131
{
    const int i = id - RM_SG_ID0;
    return (i >= 0 && i < RM_SG_N && (g_rmSgTxt[i][0] || g_rmSgTxt[i][1])) ? g_rmSgTxt[i] : g_rmSgBlank;
}
// the story flags and the room facts RmGuardAllowed reads (rzmon_sim.h RMF_*)
static unsigned RmGuardFlags(int stage, int room)
{
    static const struct { unsigned bit; int flag; } kF[] = { { RMF_2D3, 0x2D3 }, { RMF_23B, 0x23B }, { RMF_130, 0x130 },
        { RMF_13E, 0x13E }, { RMF_665, 0x665 }, { RMF_2E4, 0x2E4 }, { RMF_2DC, 0x2DC }, { RMF_3BF, 0x3BF }, { RMF_51E, 0x51E },
        { RMF_236, 0x236 }, { RMF_38F, 0x38F } };  // v3.65 FIX1 R2: + Jasper's Ghost, Building World Completed
    unsigned f = 0;
    int i, nav;
    RzWin w;
    for (i = 0; i < (int)(sizeof kF / sizeof kF[0]); ++i)
        if (ENM_FLAG(kF[i].flag)) f |= kF[i].bit;  // (0x13D80A0 + flag / 8, bit flag & 7)
    w.base = (const unsigned char *)(ULONG_PTR)RM_NAV_LO, w.lo = RM_NAV_LO, w.hi = RM_NAV_HI;
    nav = RmNavRoom(&w, stage, room);
    if (nav < 0 && !g_rmNavBad++)
        LogAnomaly("randomizer", "monsters: the room point-file table at %08X is not the stock one: Walter is never drawn (G-W)", RM_NAV_TAB);
    if (nav > 0) f |= RMF_NAV;
    if (RmWheelSubway()) f |= RMF_WHEELSUB;
    if (RzGhostsAnyTime()) f |= RMF_ANYTIME;  // v3.70 P4
    if (g_rmCynWrap) f |= RMF_CYWRAP;         // v3.70 P4
    if (g_rmAnWrap) f |= RMF_ANWRAP;          // v3.81 R1: Andrew's jumps are in
    return f;
}
// the targets with a live enemy in the room now (the enemy list; 06 / 0E / 0F / 10 at any variant count as their target)
static unsigned RmLiveTargets(void)
{
    const BYTE *t = NULL;
    unsigned m = 0;
    int n = 0;
    while ((t = ENM_NEXT(t)) != NULL && n++ < 96) {
        const BYTE *w = EnmWork(t);
        const unsigned mw = EnmModeWord(t);
        int type, ti;
        if (!w) continue;
        type = *(const int *)(w + 0x20);
        ti = RmTargetIndex(type, type == 0x06 || type == 0x0E || type == 0x0F || type == 0x10 || mw == 0xFFFFFFFFu ? 0 : (int)(mw >> 8 & 0xF));
        if (ti >= 0) m |= 1u << ti;
    }
    return m;
}
// what the stage's scripts place in this room, over both halves (RmGuardAllowed's roomTypes, roomPlaced, roomBoss)
static void RmRoomFacts(int room, unsigned *types, unsigned *placed, int *boss)  // v3.121.0 NAMED: (was in RmFillIn)
{
    const int r = room > 0 && room < RZ_ROOMS ? room : 0;
    *types = g_rmScan[0].roomTypes[r] | (g_rmScanHas1 ? g_rmScan[1].roomTypes[r] : 0u);
    *placed = g_rmScan[0].roomPlaced[r] | (g_rmScanHas1 ? g_rmScan[1].roomPlaced[r] : 0u);
    *boss = g_rmScan[0].roomBoss[r] || (g_rmScanHas1 && g_rmScan[1].roomBoss[r]);
}
// v3.121.0 NAMED: may a pack's new Cynthia (0C v0), Jasper (0D v0), Richard (0F) or Andrew (0E) be made in this room now (newthings.inc)? The guards above,
// also with Enemies off. v3.122.0 ANYGHOST: in Any Time whatever Ghosts Appear says, and without the two waits Any Time keeps (they are the Randomizer's): Cynthia's
// 130 (what counts is whether she herself is near: RmCynthiaNear) and Richard's 3BF outside 5:3 (his clock 0x4BFCB0 runs in 5:3 only). 13E is lifted only with
// her sites checked (g_rmCynWrap; newthings.inc sets it for her create), 665 / 2E4 only with Andrew's three jumps in: they are, whatever the settings say (RmInit).
// after 0: before the room's script: who is in the room is not asked yet (the last room's may still be there). RMG_OK, or the rule that keeps it out;
// RMG_LIVING; RMG_N = the stage's scripts cannot be read (fail closed)
#define RM_CYN_MODE (*(volatile const int *)(ULONG_PTR)0xFD5BC8)            // gGame.cynthiaMode
#define RM_CYN_AT (*(volatile const unsigned char *)(ULONG_PTR)0xFCE81A)  // the companion's record: her room
static int RmStoryGuard(int type, int look, int stage, int room, int after)
{
    unsigned char why[RM_TARGET_N];
    const int t = RmStoryTargetOf(type, look);
    unsigned types, placed;
    int boss;
    if (t < 0) return RMG_N;
    __try {
        if (stage < 2 || stage > 8) return RMG_STAGE;
        if (stage != g_rmScanStage) RmScanStage(stage);  // (as RmBeforeScriptC does a moment later: no word of ours is in the scripts)
        if (g_rmScan[0].bad || (g_rmScanHas1 && g_rmScan[1].bad)) return RMG_N;
        RmRoomFacts(room, &types, &placed, &boss);
        RmGuardAllowed(stage, room, RmGuardFlags(stage, room) | RMF_ANYTIME | RMF_130 | RMF_3BF | RMF_2DC, ENM_DIFFICULTY(), types, placed, boss, after ? RmLiveTargets() : 0u, why);
        if (why[t] != RMG_OK) return why[t];
        if (t == 16 && RmCynthiaNear(stage, ENM_HALF() ? 1 : 0, room, RM_CYN_MODE, RM_CYN_AT, ENM_FLAG(0x130) != 0, ENM_FLAG(0x137) != 0, ENM_FLAG(0x14A) != 0, ENM_FLAG(0x14B) != 0)) return RMG_LIVING;
        if (t == 18 && stage == 4 && !ENM_FLAG(0x2DC) && !NtPinQuiet()) return RMG_AN_2DC;
        return RMG_OK;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_rmScanStage = -1;  // (a scan that broke off is no scan)
        return RMG_N;
    }
}
// v3.65 RZ365C (W-D's G-S6, enemies.inc G-S4, enemies_sim.h G-S3): RmProv shows this record id retyped by Refined: its
// provenance holds another type than its stock one, and the live record of that id (if any) still holds exactly what
// Refined made it as (another writer's change: 0)
static int RmIsRetypedId(unsigned id)
{
    int r = 0;
    __try {
        const RmProvE *e = RmProvFind(&g_rmProv, id);
        if (e && !(e->type == e->stockType && e->variant == e->stockVariant)) {
            const BYTE *rec = RmRecLive(id);
            r = !rec || RmProvOurs(&g_rmProv, rec);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r = 0;
    }
    return r;
}
// v3.65 RZ365C (W-R's WtGreyWhy): the Enemy Types rows' eligible set now (why[WT_N_MAX]: WTW_* per excluded entry). The Gum
// crash guard (both Gum rows), the Wheelchair while WheelchairSubway = 0 (its path rooms 5:0x11 / 7:0x20 hold no source:
// test/rzmon_sim_test.c pins it on the stock exe; a non-stock script is left alone), Same World: in a monster world, the
// targets the last room load's world does not place (resident extras are a room-level difference, logged). The room
// guards are logged, not shown. Options thread: reads only this file's flags and the packed world set.
static void RmMenuEnemyMask(WtMask *E, unsigned char *why)
{
    *E = WT_ALL(WT_N_ENEMIES);
    if (why) memset(why, 0, WT_N_MAX);
    __try {
        const LONG wpk = g_rmMenuWorld;
        if (!RmGumGuard()) WtMaskOut(E, why, WT_N_ENEMIES, WT_BIT(WT_ENTRY_GUMHEAD) | WT_BIT(WT_ENTRY_GUMHEAD2), WTW_CRASH_GUARD);
        if (!RmWheelSubway()) WtMaskOut(E, why, WT_N_ENEMIES, WT_BIT(WT_ENTRY_WHEELCHAIR), WTW_NO_ROOM);
        if (RmMode() == RMM_WORLD && wpk >= 0 && (int)((unsigned)wpk >> 24) == ENM_STAGE && ENM_STAGE >= 2 && ENM_STAGE <= 8)
            WtMaskOut(E, why, WT_N_ENEMIES, WT_ALL(WT_N_ENEMIES) & ~WtEnemyMaskOfTargets((unsigned)wpk & RM_ALL_TARGETS), WTW_WORLD);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
// v3.62 EN362: the plan's pool inputs of this room load (moved here from RmBeforeScriptC unchanged; GcPlan uses them too)
// v3.65 RZ365C: + the guards (RmGuardAllowed replaces RmStoryAllowed) and the shares q / legacy of the pool (WtPlanShares)
static void RmFillIn(RmPlanIn *in, int stage, int half, int room, int mode, unsigned deadM, unsigned killedM)
{
    int i, fl;
    unsigned e[WT_N_MAX];
    memset(in, 0, sizeof *in);
    in->mode = mode, in->seed = (unsigned)g_rzSeed, in->stage = stage, in->half = half, in->room = room;
    in->dead = deadM, in->killed = killedM;  // v3.58 RZ358: the dead stay dead (rzmon_sim.h RMW_DEAD / RMW_KILLED)
    in->visit = RzVisitSalt(stage, room);  // v3.56 RI356: By Room = the room's entries, By World = the world visit (worldvisit.inc)
    in->reroll = RZ_PERVISIT_ON();  // Change Each Visit: the monsters left in this room roll again too  // v3.56 RI356: By Room (By World: a record keeps its type, as v3.55's Off)
    in->allowed = RM_ALL_TARGETS & (RmGumGuard() ? RM_ALL_TARGETS : ~RM_GUM_TARGETS);
    {  // v3.65 RZ365C: the guards (rzmon_sim.h RmGuardAllowed; v3.56's story rule for 0B / 0D v1 is its first two rows)
        const unsigned flags = RmGuardFlags(stage, room);
        const unsigned live = RmLiveTargets();  // v3.70 P4: once (RmAnyTimeLifted reads it too)
        unsigned types, placed, allowed;
        int boss;
        RmRoomFacts(room, &types, &placed, &boss);  // v3.121.0 NAMED
        allowed = RmGuardAllowed(stage, room, flags, ENM_DIFFICULTY(), types, placed, boss, live, in->why);
        const int f2D3 = (flags & RMF_2D3) != 0, f23B = (flags & RMF_23B) != 0;
        if ((~allowed & ~RM_NEW_TARGETS & RM_ALL_TARGETS) && !(g_rmStorySaid[stage] >> (f2D3 | f23B << 1) & 1u)) {  // v3.56 RE356's line
            g_rmStorySaid[stage] |= 1u << (f2D3 | f23B << 1);
            Log("randomizer: monsters: story rule in stage %d: %s%s%s (their create sets that flag; in the pool once it is set)", stage,
                stage == 4 && !f2D3 ? "no male victim ghost (0B) before story flag 2D3" : "",
                stage == 4 && !f2D3 && !f23B ? "; " : "", !f23B ? "no old man's ghost (0D v1) before story flag 23B" : "");
        }
        in->guarded = in->allowed & ~allowed;
        in->allowed &= allowed;
        in->flags = flags;  // v3.70 P4
        in->lifted = RmAnyTimeLifted(stage, room, flags, ENM_DIFFICULTY(), types, placed, boss, live) & in->allowed;  // v3.70 P4
    }
    in->world = g_rmScan[0].placed | (g_rmScanHas1 ? g_rmScan[1].placed : 0u);
    InterlockedExchange(&g_rmMenuWorld, (LONG)((unsigned)(stage & 0x7F) << 24 | (in->world & RM_ALL_TARGETS)));  // v3.65 RZ365C (the menu)
    for (i = 0; i < RM_TARGET_N; ++i)
        if (EnmLoadedHere(kRmTargets[i].type, kRmTargets[i].variant) && !NtBrought(kRmTargets[i].type, kRmTargets[i].variant)) in->resident |= 1u << i;  // v3.113.0: not for a pack's new enemy alone
    in->freeBones = *(volatile const int *)0xED73E4, in->totalBones = *(volatile const int *)0xED73EC;
    in->released = ENM_DOGS_AWAKE, in->rollAgain = g_rmRollAgain;  // v3.51 SN351 (story flag 0x130: enemies.inc)
    in->eventRoll = g_rmEventDogs;  // v3.75 R2 (U-1)
    // v3.65 RZ365C: the shares of the pool (effective over the pool's entries, rerolled By World / By Room: W-R), by target
    fl = WtPlanShares(WT_ENEMIES, WtEnemyMaskOfTargets(RmPool(in)),
                      WtRerollK(RzRerollNow() == RZR_ROOM, stage, room, RzVisitSalt(stage, room)), e);
    WtEnemyQ(e, in->q);
    in->legacy = (fl & WTP_LEGACY) != 0;
}
// v3.65 RZ365C (DESIGN 9): the room's draw (legacy / weighted, the pool's shares), the guards that kept a new target out,
// each new target made (Log: they are the round's game checks) and the session's counts (RmSessionLine)
static void RmDrawSay(int stage, int room, const RmPlanIn *in, const RmScan *sc, const int *idx, int m, const RmPick *pick)
{
    const unsigned pool = RmPool(in) & RmQMask(in->q);
    unsigned sum = 0;
    char qs[700], gs[500];
    int t, k, oq = 0, og = 0;
    static int s_said;
    qs[0] = 0, gs[0] = 0;
    if (!s_said++)
        Log("randomizer: monsters: Enemy Types: %d targets (v3.64's 15 + Wheelchair, Cynthia, Jasper, Andrew, Richard, Walter); the six "
            "new ones only past their guards (G-N1..G-N6, G-CY flags 130 + 13E, G-AN 665 + 2E4 (stage 4: 2DC), G-RI 3BF / never 5:3, "
            "G-W stages 2 / 3 / 4 / 8 with a nav file, G-WH 5:11 / 7:20 / Subway 2:0-1 with WheelchairSubway=1, now %d), one of "
            "each a room load, never as a copy; random story ghosts stay in their room (G-S4) and never pursue; this room's draw: %s",
            RM_TARGET_N, RmWheelSubway(), in->legacy ? "legacy (v3.64's)" : "weighted");
    for (t = 0; t < RM_TARGET_N; ++t)
        if (pool >> t & 1u) sum += in->q[t];
    if (!pool) ++g_rmEmptyRooms;
    else if (in->legacy) ++g_rmLegacyRooms;
    else ++g_rmWeightedRooms;
    for (t = 0; t < RM_TARGET_N; ++t) {
        if ((pool >> t & 1u) && oq < (int)sizeof qs - 40) {
            const int w = _snprintf_s(qs + oq, sizeof qs - oq, _TRUNCATE, "%s%s %.1f", oq ? ", " : "", kRmTargets[t].name,
                                      sum ? 100.0 * in->q[t] / sum : 0.0);
            oq = w < 0 ? (int)sizeof qs - 1 : oq + w;
        }
        if ((in->guarded >> t & 1u) && (RM_NEW_TARGETS >> t & 1u) && in->why[t] > RMG_OK && in->why[t] < RMG_N) {
            ++g_rmGuardOut[in->why[t]];
            if (og < (int)sizeof gs - 80) {
                const int w = _snprintf_s(gs + og, sizeof gs - og, _TRUNCATE, "%s%s (%s)", og ? "; " : "", kRmTargets[t].name,
                                          kRmGuardWhy[in->why[t]]);
                og = w < 0 ? (int)sizeof gs - 1 : og + w;
            }
        }
    }
    for (k = 0; k < m; ++k) {
        const RmSlot *s = &sc->s[idx[k]];
        const int ti = RmTargetIndex(pick[k].type, pick[k].variant);
        if (pick[k].why == RMW_ROLL) {  // the session's histogram: drawn vs the pool's shares
            if (ti >= 0) ++g_rmRolled[ti];
            for (t = 0; t < RM_TARGET_N && sum; ++t)
                if (pool >> t & 1u) g_rmRollExp[t] += (double)in->q[t] / sum;
        }
        if (ti >= 0 && (RM_NEW_TARGETS >> ti & 1u) && (pick[k].type != s->type || pick[k].variant != s->variant)) {
            ++g_rmNewDrawn[ti];
            if (in->lifted >> ti & 1u) {  // v3.70 P4: a guard only Any Time lifts (its rule in the line)
                ++g_rmAtMade[ti];
                if (ti == 16 && !(in->flags & RMF_13E) && !(in->flags & RMF_CYWRAP))
                    LogAnomaly("randomizer", "monsters: room %d:%d: Cynthia made in Any Time with flag 13E clear and no create wrapper", stage, room);
                if (ti == 18 && stage == 4 && !(in->flags & RMF_2DC) && !g_rmAn2dcSaid++)  // v3.81 R1: the accepted story risk, said once
                    Log("randomizer: monsters: room %d:%d: a random Andrew in Water Prison before flag 2DC: pinning him with a Sword plays "
                        "the 'Andrew pinned' story event (0x4CE050) and sets 2DC (accepted; no guard)", stage, room);
                if (LogQuota(&g_rmQuotaNew, 500))
                    Log("randomizer: monsters: room %d:%d: n%d %s v%d is made %s (Any Time: %s; the other guards passed)", stage, room,
                        s->n, RmTypeName(s->type), s->variant, kRmTargets[ti].name, RmAnyTimeWhy(ti, in->flags));
            } else if (LogQuota(&g_rmQuotaNew, 500))
                Log("randomizer: monsters: room %d:%d: n%d %s v%d is made %s (a new Enemy Types target; its guards passed: %s)", stage,
                    room, s->n, RmTypeName(s->type), s->variant, kRmTargets[ti].name,
                    ti == 20 ? "G-N, G-W stages 2 / 3 / 4 / 8 with a nav file" : ti == 15 ? "G-N, G-WH its path table" :
                    ti == 16 ? "G-N, G-CY flags 130 + 13E" : ti == 18 ? "G-N, G-AN flags 665 + 2E4 (stage 4: 2DC)" :
                    ti == 19 ? "G-N, G-RI flag 3BF / not 5:3" : "G-N");
        }
    }
    if (LogQuota(&g_rmQuotaDraw, 4000))
        LogV("randomizer: monsters: room %d:%d: draw %s; the pool's shares: %s%s%s", stage, room,
             !pool ? "none (no target with a share: as placed)" : in->legacy ? "legacy (v3.64's)" : "weighted", oq ? qs : "none",
             og ? "; kept out: " : "", gs);
}
// v3.75 R2 (U-4): the floor under a hanging spot (a wall or a ceiling): EnmSpotTest's walker recipe (free point 0x46F700,
// EnemyFloorRayCheck 0x459490, the floor's room test 0x458F00, the line of sight 0x454000) from a point RM_HANG_UNDER under the
// spot (a ceiling's own point lies in it, and EnmSpotTest's chest-height sight line starts above it), a floor at most
// RM_HANG_DROP below (EnmSpotTest's 400 is a copy's step; a tree or a ceiling is higher). 1 = *y is the floor's height
#define RM_HANG_UNDER 30.0f
#define RM_HANG_DROP 1500.0f
static int RmHangFloor(const float *pos, float *y)
{
    __declspec(align(16)) float p[4], b[4];
    __declspec(align(16)) EnmFloorHit hit;
    memset(&hit, 0, sizeof hit);
    p[0] = pos[0], p[1] = pos[1] + RM_HANG_UNDER, p[2] = pos[2], p[3] = 1.0f;  // (y grows downward)
    if (!EnmFinite3(p) || !((int(__cdecl *)(float *))0x46F700)(p)) return 0;  // inside geometry
    if (((int(__cdecl *)(EnmFloorHit *, float *))0x459490)(&hit, p) != 1) return 0;
    if (!_finite(hit.pos[1]) || hit.pos[1] < p[1] - 1.0f || hit.pos[1] > p[1] + RM_HANG_DROP) return 0;
    if (((int(__cdecl *)(float *, float *, float, float))0x458F00)(hit.pos, hit.normal, 60.0f, 1.0f) != 2) return 0;
    b[0] = hit.pos[0], b[1] = hit.pos[1] - 100.0f, b[2] = hit.pos[2], b[3] = 1.0f;
    if (((int(__cdecl *)(void *, float *, float *))0x454000)(NULL, p, b) != 0) return 0;  // a wall between
    *y = hit.pos[1];
    return 1;
}
static void RmBeforeScriptC(int room, int d)
{
    const int stage = ENM_STAGE, half = ENM_HALF() ? 1 : 0, mode = (int)g_rzMon;
    int idx[RM_ROOM_MAX], m = 0, vis, i, k, ct, why = 0, kb = 0, loaded = 0, other = 0, drops;
    unsigned start;
    RmRec rec[RM_ROOM_MAX];
    unsigned char floorOk[RM_ROOM_MAX];
    float floorY[RM_ROOM_MAX];
    RmPick pick[RM_ROOM_MAX];
    RmPlanStat st;
    RmPlanIn in;
    float site[RM_ROOM_MAX][3];          // v3.56 RE356: Spawn Site
    unsigned char sited[RM_ROOM_MAX];    // v3.56 RE356
    unsigned char hid[RM_ROOM_MAX];      // v3.58 RZ358: a body kept dead with its placement empty for this run
    int hidN = 0, lostN = 0;             // v3.58 RZ358
    unsigned deadM = 0, killedM = 0;     // v3.58 RZ358: RmPlanIn.dead / .killed
    char list[900];
    int o = 0;
    g_enmRetypedFn = RmIsRetypedId;            // v3.65 RZ365C G-S3: enemies_sim.h EnmStoryNoGhostId asks the provenance
    g_rmWalterStage = g_rmWalterRoom = -1;     // v3.65 RZ365C G-W5: this room load's own answer (below)
    ++g_rmLoads;
    memset(sited, 0, sizeof sited);  // v3.56 RE356
    memset(hid, 0, sizeof hid);      // v3.58 RZ358
    g_rmCopyRoom = -1, g_rmCopyPer = 0, g_rmCopyM = 0;  // v3.58 RZ358: no copy plan until this room's below
    g_rmCpDrawn = g_rmCpFiles = g_rmCpSited = g_rmCpMade = g_rmCpNot = 0, memset(g_rmCpByType, 0, sizeof g_rmCpByType);
    g_rmCpPinKept = 0;  // v3.60 EN360
    if (stage < 2 || stage > 8 || room <= 0 || room >= RZ_ROOMS) return;  // (only the monster worlds)
    if (stage != g_rmScanStage) RmScanStage(stage);
    start = ((const DWORD *)0x10A0A78)[room];
    vis = RmVisOf(room, start);
    if (vis < 0) {
        if (start && LogQuota(&g_rmQuotaAnom, 20))
            LogAnomaly("randomizer", "monsters: room %d:%d: its script (%08X) is in neither half's scan: its monsters are left alone",
                       stage, room, start);
        return;
    }
    if (!g_rmVisitOk[vis]) return;
    m = RmRoomIdx(vis, room, idx, &i);  // v3.110.0 EDITOR E1: (was the loop itself)
    PlcOutSay(stage, room, i);
    if (!m) {  // v3.75 R2 (U-4): a room with enemy placements but no source says why they stay (was silent)
        char why[200];
        const int n = RmLeftSay(&g_rmScan[vis], room, why, sizeof why);
        if (n && LogQuota(&g_rmQuotaRoom, 4000))
            Log("randomizer: monsters: room %d:%d (script half %d): no placement to randomize: %d enemy placement(s) left as placed (%s; "
                "Hanging %d, EventDogs %d)", stage, room, vis, n, why, g_rmHanging, g_rmEventDogs);
        return;
    }
    ct = RmCtOn();
    if (ct != g_rmCt) {
        if (ct || g_rmCt > 0)
            Log("randomizer: monsters: the cheat table's Enemy Randomizer (entry 7700: 0052CAA9 / 0052CB2B) is %s: Refined's "
                "Monsters %s", ct ? "on" : "off again", ct ? "stay off while it is (it retypes the placements itself)" : "apply again");
        g_rmCt = ct;
    }
    if (ct) {  // (touch nothing: no word, no record; the ledger forgets this room)
        ++g_rmCtLoads;
        for (k = 0; k < m; ++k) g_rmCurT[vis][idx[k]] = 0, g_rmCurV[vis][idx[k]] = 0;
        return;
    }
    if (mode > RMM_OFF && mode < RMM_N) {
        if (HpTotal() <= HP_STOCK_N) why = 1;
        else if (g_rmScan[vis].roomBoss[room]) why = 2;
        else if (!EnmRoomForOne()) why = 3;
        if (why == 1 && !g_rmHitSaid++)
            Log("randomizer: monsters: the hit-shape pool is the stock 100 ([Gameplay] HitPool): Monsters stay as placed (a new type "
                "may need more shapes than the room's own)");
    }
    if (mode <= RMM_OFF || mode >= RMM_N || why) {
        const int n = RmDropForeign(stage, half, room, idx, m, vis);
        g_rmOffDrops += n;
        if (n) Log("randomizer: monsters: room %d:%d: %d record(s) of monsters made as another type before are deleted (they come "
                   "back as placed)", stage, room, n);
        if (why == 2 || why == 3)
            LogV("randomizer: monsters: room %d:%d left as placed (%s)", stage, room,
                 why == 2 ? "a boss room" : "the enemy list / task / actor pools are nearly full");
        if (SsOn() && why != 2 && !g_rmScan[vis].roomBoss[room]) RmSitesStock(stage, half, room, d, vis, idx, m);  // v3.56 RE356
        return;
    }
    if (!g_rmFirstSaid++)
        Log("randomizer: monsters: the first room with source placements (stage %d room %d): Enemies %s", stage, room,
            kRmMonName[mode]);  // v3.56 RE356: Enemies (was Monsters)
    // the plan's inputs: the records, the floors under the Hummers, the pool
    for (k = 0; k < m; ++k) {
        const RmSlot *s = &g_rmScan[vis].s[idx[k]];
        const BYTE *r = RmRecLive(EnmScriptId(stage, half, room, s->n));
        rec[k].type = r && RmRecStage(r) == stage ? RmRecType(r) : -1;
        rec[k].variant = r ? RmRecVariant(r) : 0;
        rec[k].here = r && RmRecRoom(r) == room;
        rec[k].ours = RmProvOurs(&g_rmProv, r);  // v3.49 fix2: only Refined's own records are kept, followed or deleted
        if (r && RmRecState(r) == 0x0B && RmRecStage(r) == stage && RmRecRoom(r) == room) deadM |= 1u << k;  // v3.58 RZ358: a body here
        // v3.58 RZ358: its kill bit (the gate's 3), not one set for this run only (a follower's home, an event dog made
        // awake after the script: planned as v3.57)
        if (EnmKillTest(stage, s->kill) && !RmHeldForRun(stage, s->kill)) killedM |= 1u << k;
        floorOk[k] = 0, floorY[k] = s->pos[1];
        if (s->hang) {  // v3.75 R2 (U-4): a hanging spot: the floor under it (RmHangFloor), else a walker keeps it as placed
            float y;
            if (RmHangFloor(s->pos, &y)) floorOk[k] = 1, floorY[k] = y;
        } else if (RmIsFlyer(s->type)) {
            float base[3], cand[3];
            memcpy(base, s->pos, 12), memcpy(cand, s->pos, 12);
            if (EnmFinite3(base) && EnmSpotTest(base, cand, 0, 0.0f) == ENM_SPOT_OK && _finite(cand[1])) floorOk[k] = 1, floorY[k] = cand[1];
        }
    }
    RmFillIn(&in, stage, half, room, mode, deadM, killedM);  // v3.62 EN362: (the lines moved into RmFillIn, shared with GcPlan)
    if (in.flags & RMF_ANYTIME) ++g_rmAtRooms;  // v3.70 P4
    RmPlanRoom(&in, &g_rmScan[vis], idx, m, rec, floorOk, pick, &st);
    // This World: the files of each target not resident here (EnmEnsureFiles; a failure puts its placements back)
    for (i = 0; i < RM_TARGET_N; ++i) {
        int need = 0, kbi = 0;
        if (in.resident >> i & 1u) continue;
        for (k = 0; k < m; ++k) need |= pick[k].type == kRmTargets[i].type && pick[k].variant == kRmTargets[i].variant;
        if (!need) continue;
        if (EnmEnsureFiles(kRmTargets[i].type, kRmTargets[i].variant, &kbi)) {
            ++loaded, kb += kbi;
            continue;
        }
        if (LogQuota(&g_rmQuotaFiles, 200))
            Log("randomizer: monsters: room %d:%d: %s's files could not be loaded (%s): its placements stay as placed", stage, room,
                kRmTargets[i].name, g_enmFilesWhy);
        for (k = 0; k < m; ++k)
            if (pick[k].type == kRmTargets[i].type && pick[k].variant == kRmTargets[i].variant) {
                if (pick[k].why == RMW_DEAD)  // v3.58 RZ358: a body stays dead (never "as placed": that would bring it back)
                    RmDeadOut(stage, half, room, &g_rmScan[vis].s[idx[k]], &pick[k], &rec[k], &st, &hid[k], &hidN, &lostN,
                              "its files could not be loaded");
                else
                    RmRevertPick(&pick[k], &g_rmScan[vis].s[idx[k]], &rec[k], &st);
            }
    }
    // the words (a slot's mode and y words first, its type word last: a word that is not the stock value puts the slot back)
    list[0] = 0;
    // v3.56 RE356: Spawn Site: each placement's site for the type it is made as (spawnsite.inc SsMonSite), before any word
    if (SsOn()) {
        int held = 0;  // v3.105.0 PLACES
        for (k = 0; k < m; ++k) {
            const RmSlot *s = &g_rmScan[vis].s[idx[k]];
            const float hover = RmIsFlyer(s->type) && RmIsFlyer(pick[k].type) && floorOk[k] ? floorY[k] - s->pos[1] : 0.0f;
            int keep;
            if (pick[k].why == RMW_DEAD || pick[k].why == RMW_KILLED) continue;  // v3.58 RZ358: the dead lie where they died
            if (pick[k].type == 0x06) continue;  // v3.65 RZ365C G-WH: a Wheelchair keeps its placement (its path is the room's table)
            if (PlcHolds(s->yVa)) {  // v3.105.0 PLACES: a pack placed it: whoever stands there now, no site
                ++held;
                continue;
            }
            sited[k] = (unsigned char)SsMonSite(stage, half, room, s, pick[k].type, g_rmScan[vis].roomBoss[room], in.released,
                                                rec[k].type >= 0 && !rec[k].here && !pick[k].drop && !RmIsGhostTarget(pick[k].type),
                                                hover, site[k], &keep);  // (a ghost's record elsewhere: 0x482590 drops it half the time)
        }
        PlcKeptSay(stage, room, held);  // v3.105.0 PLACES
    }
    for (k = 0; k < m; ++k) {
        const RmSlot *s = &g_rmScan[vis].s[idx[k]];
        RmPick *p = &pick[k];
        const int ch = p->type != s->type || p->variant != s->variant;  // v3.56 RE356
        if (ch || sited[k]) {  // v3.56 RE356: + a site of its own (its x / y / z words)
            const int n0 = d >= 0 && d < RZ_DEPTH ? g_rmStack.n[d] : 0;
            const unsigned mw = RmModeWord(s->type, s->mw, p->type, p->variant);
            float want[3];
            int ok = 1;
            memcpy(want, sited[k] ? site[k] : s->pos, 12);
            if (!sited[k] && ch && p->type != s->type && RmHighSpot(s->type, s->mw) && !RmIsFlyer(p->type))
                want[1] = floorY[k];  // a walker at a Hummer's spot  // v3.75 R2: or a hanging one's (the same type keeps its turn)
            if (ch && mw != s->mw) ok = RmStackAdd(&g_rmStack, d, (unsigned *)(ULONG_PTR)s->modeVa, s->mw, mw);
            if (ok) ok = RmPosWords(d, s, want);
            if (ok && ch) {
                // v3.70 P4: Cynthia (0C v0) in Any Time: command 6 + her private row (RmCynWords), else the type word
                const int cyn = p->type == RM_CYN_TYPE && p->variant == 0 && (in.flags & RMF_ANYTIME) && g_rmCynWrap;
                ok = cyn ? RmCynWords(d, s) : RmStackAdd(&g_rmStack, d, (unsigned *)(ULONG_PTR)s->typeVa, s->type, p->type);
                if (!ok && cyn) ++g_rmAtWords;
            }
            if (!ok) {
                RmStackTrim(&g_rmStack, d, n0);
                ++other;
                if (sited[k]) --g_ssRmMoved, ++g_ssRmKept;  // v3.56 RE356 (its site's count back)
                sited[k] = 0;
                if (ch && p->why == RMW_DEAD)  // v3.58 RZ358: a body stays dead
                    RmDeadOut(stage, half, room, s, p, &rec[k], &st, &hid[k], &hidN, &lostN, "a word was not the stock value");
                else if (ch) RmPickBack(p, s, &rec[k], &st, RMW_WORDS);  // v3.50 RM350: the shared rule (an adopted record stays)
            }
        }
        if (p->drop) {  // (a record of another type than the one it is made as now: that monster comes back fresh)
            BYTE *r = RmRecLive(EnmScriptId(stage, half, room, s->n));
            if (r && RmRecRoom(r) == room) ENM_RECDEL(r);
        }
        if (sited[k] && !p->drop)  // v3.56 RE356: its standing record here goes to the site too (else the game puts it back)
            SsMonRecMove(EnmScriptId(stage, half, room, s->n), stage, room, p->type, p->variant, site[k]);
        // v3.51 SN351: an event dog left asleep is not "built" by Refined: its record stays the game's own, so the first visit
        // after its release adopts and rolls it (else Change Each Visit Off would keep Refined's stock record: a dog for good)
        if (hid[k]) {  // v3.58 RZ358: its body record stays Refined's, of the type it died as (the ledger says so too)
            g_rmCurT[vis][idx[k]] = (unsigned char)rec[k].type, g_rmCurV[vis][idx[k]] = (unsigned char)rec[k].variant;
        } else if (p->why == RMW_KILLED) {  // v3.58 RZ358: never made this run: its provenance and the ledger stay as they were
        } else {
            if (p->why != RMW_EVENT) RmProvAfterBuild(stage, half, room, s, p->type, p->variant);  // v3.49 fix2 RZ349-SAVE-001
            g_rmCurT[vis][idx[k]] = p->type != s->type || p->variant != s->variant ? p->type : 0;
            g_rmCurV[vis][idx[k]] = p->variant;
        }
        if ((p->type != s->type) && !(g_rmTypes >> p->type & 1u) && !(g_rmSilent[stage] >> p->type & 1u)) {
            g_rmSilent[stage] |= 1u << p->type;
            Log("randomizer: monsters: %s is no monster of stage %d's scripts: its sounds may be missing there (allowed)",
                RmTypeName(p->type), stage);
        }
        if (o < (int)sizeof list - 100) {  // v3.50 RM350: every kept placement says why; an adopted one says so
            const int ch = p->type != s->type || p->variant != s->variant;
            const char *why = p->why == RMW_STICKY ? "its record" : p->why == RMW_BONES ? "bones" : p->why == RMW_FILES ? "files"
                              : p->why == RMW_FLOOR ? "no floor" : p->why == RMW_AWAY ? "recorded elsewhere"
                              : p->why == RMW_OTHER ? "another writer's record" : p->why == RMW_NONE ? "no target" : p->why == RMW_WORDS ? "words not stock"
                              : p->why == RMW_EVENT ? "asleep for its event"  // v3.51 SN351: + the event dogs, the second roll
                              : p->why == RMW_DEAD ? (hid[k] ? "killed: its body stays, its placement empty here"
                                                              : "killed: its body stays")  // v3.58 RZ358
                              : p->why == RMW_KILLED ? "killed: its kill bit"  // v3.58 RZ358
                              : p->why == RMW_ROLL ? (ch ? (p->again ? "rolled again" : "") : (p->again ? "rolled it twice" : "rolled"))
                              : "its stock record";
            const int w = _snprintf_s(list + o, sizeof list - o, _TRUNCATE, "%sn%d %s v%d%s%s v%d%s%s%s%s%s", o ? "; " : "", s->n,
                                      RmTypeName(s->type), s->variant, ch ? " -> " : " kept as ", RmTypeName(p->type), p->variant,
                                      *why ? " (" : "", why, *why ? ")" : "", p->adopt ? (p->drop ? " [the game's record, adopted and "
                                      "deleted]" : " [the game's record, adopted]") : "",
                                      sited[k] ? " at a new site" : "");  // v3.56 RE356
            o = w < 0 ? (int)sizeof list - 1 : o + w;  // (_TRUNCATE: a full list ends there, never the invalid-parameter handler)
        }
    }
    if (SsOn()) SsMonRoomSay(stage, room);  // v3.56 RE356
    RmDrawSay(stage, room, &in, &g_rmScan[vis], idx, m, pick);  // v3.65 RZ365C: the draw, the guards, the new types
    for (k = 0; k < m && pick[k].type != 0x10; ++k) {}
    if (k < m) {  // v3.65 RZ365C G-W5: a room that drew a Walter plans no copies (as a boss room; EnmIsBoss stands them down too)
        g_rmWalterStage = stage, g_rmWalterRoom = room, ++g_rmWalterRooms;
        LogV("randomizer: monsters: room %d:%d: copies stand down: Walter (G-W5: no copies planned, as in his own rooms)", stage, room);
    } else {
        RmCopyPlan(stage, half, room, vis, idx, m, &in, pick);  // v3.58 RZ358: the copies' types (and files, sites) before the script
    }
    for (k = 0, drops = 0; k < m; ++k) drops += pick[k].drop;
    RmOtherSay(stage, room, st.other);  // v3.49 fix2
    ++g_rmRooms;
    g_rmChanged += st.changed, g_rmSticky += st.sticky, g_rmKeptBones += st.bones, g_rmKeptFiles += st.files;
    g_rmKeptFloor += st.floor, g_rmFileTypes += loaded, g_rmFileKb += kb, g_rmLeft += other, g_rmDrops += drops;
    g_rmAdopted += st.adopted, g_rmAdoptChanged += st.adoptChanged, g_rmRollStock += st.rollStock, g_rmSame += st.same;  // v3.50 RM350
    g_rmAway += st.away, g_rmNone += st.none;
    g_rmAgain += st.again, g_rmEvPlanned += in.released ? st.eventPlanned : 0, g_rmEvAsleep += st.event;  // v3.51 SN351
    g_rmEvEarly += in.released ? 0 : st.eventPlanned;  // v3.75 R2: EventDogs 1, before their cut-scene
    g_rmDeadKept += st.dead, g_rmKilledKept += st.killed;  // v3.58 RZ358 (RmKeepDeadRun counts the empty / lost ones)
    if (LogQuota(&g_rmQuotaRoom, 4000)) {
        char by[300], tail[260];  // v3.51 SN351: + tail (only when a placement rolled again or the room has event dogs)  // v3.58 RZ358: 260 (+ the dead)
        int b = 0, t, e = 0;
        by[0] = 0, tail[0] = 0;
        if (st.again) e += sprintf_s(tail + e, sizeof tail - e, "; rolled again for their own type: %d", st.again);
        if (st.event + st.eventPlanned)
            e += sprintf_s(tail + e, sizeof tail - e, "; event dogs: %d, story flag 130 %s", st.event + st.eventPlanned,
                           in.released ? "set (rolled as the others)" : in.eventRoll ? "clear (rolled before their cut-scene: "
                           "EventDogs 1)" : "clear (kept as placed for their event)");  // v3.75 R2
        if (st.dead + st.killed + lostN)  // v3.58 RZ358: the reroll never brings the dead back (Enemies Return decides)
            e += sprintf_s(tail + e, sizeof tail - e, "; the dead stay dead: %d bod%s as %s died (%d empty here), %d by a kill "
                           "bit%s", st.dead, st.dead == 1 ? "y" : "ies", st.dead == 1 ? "it" : "they", hidN, st.killed,
                           lostN ? ", SOME BACK: no kill index" : "");
        for (t = 0; t < 0x13; ++t) {
            int c = 0;
            for (k = 0; k < m; ++k) c += pick[k].type == t;
            if (c) b += sprintf_s(by + b, sizeof by - b, "%s%s %d", b ? ", " : "", RmTypeName(t), c);
        }
        Log("randomizer: monsters: room %d:%d (script half %d, #%u): %d of %d placement(s) changed (%s): %s; %d kept their record's type, "
            "%d record(s) deleted; kept as placed: %d for the bone budget, %d for files, %d without a floor%s; files loaded for %d "
            "type(s) (%d KB); the game's own records: %d adopted (%d made as another type); stock type kept: %d rolled it, %d by a "
            "stock record, %d recorded elsewhere, %d for another writer's record, %d with no target%s", stage, room, vis, in.visit,
            st.changed, m, kRmMonName[mode], by, st.sticky, drops, st.bones, st.files, st.floor,
            other ? "; some words were not the stock value: left as found" : "", loaded, kb, st.adopted, st.adoptChanged,
            st.rollStock, st.same, st.away, st.other, st.none, tail);  // v3.50 RM350: + the adopted records and the reasons  // v3.51 SN351: + tail
    }
    if (other && LogQuota(&g_rmQuotaAnom, 20))
        LogAnomaly("randomizer", "monsters: room %d:%d: %d placement word(s) did not hold the stock value (another mod?): left as found",
                   stage, room, other);
    LogV("randomizer: monsters: room %d:%d: %s", stage, room, list);
}
// v3.48 fix1 RZ-002's rule for these words too: one word list per room-script run (its own level), restored in the
// __finally after the runner (randomizer.inc RzAfterScript -> RmAfterScript), the deepest first
static void GcPlan(int room);  // v3.62 EN362 (below)
static void __cdecl RmBeforeScript(int room)
{
    const int d = RmStackPush(&g_rmStack);
    __try {  // v3.56 RE356: Spawn Site's room state for this run (its own fault flag)
        SsLoadBegin();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        SsFault(GetExceptionCode());
    }
    g_rmCopyRoom = -1;  // v3.58 RZ358: no copy plan unless this run makes one (RmBeforeScriptC)
    g_gcRoom = -1;      // v3.62 EN362: and no ghost copies' plan (GcPlan)
    if (d >= RZ_DEPTH || g_rmFail) return;
    __try {
        RmBeforeScriptC(room, d);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        int left = 0;
        __try {
            left = RmStackTrim(&g_rmStack, d, 0);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        g_rmFail = 1;
        g_ssFail = 1;  // v3.56 RE356: (its monster sites run in here: both off, fail closed)
        LogAnomaly("randomizer", "monsters: faulted at a room load (code %08lX; %d word(s) not restored): Enemies and Spawn Site's "
                   "monster sites are off for this session", GetExceptionCode(), left);
    }
    if (g_rmFail) return;
    __try {  // v3.62 EN362: the copies of this room's ghost originals draw their types (Issue 7; its own fault flag)
        GcPlan(room);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_gcIni = 0, g_gcRoom = -1;
        LogAnomaly("randomizer", "monsters: the ghost copies' plan faulted at a room load (code %08lX): the copies of ghost originals "
                   "keep their type for this session", GetExceptionCode());
    }
}
static void __cdecl RmAfterScript(void)
{
    const int d = g_rmStack.depth - 1;
    int other = 0;
    __try {
        other = RmStackPop(&g_rmStack, d);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_rmStack.depth = d < 0 ? 0 : d;
        g_rmFail = 1;
        LogAnomaly("randomizer", "monsters: faulted restoring the placement words (code %08lX): Monsters are off for this session",
                   GetExceptionCode());
    }
    g_rmLeft += other;
    if (other && LogQuota(&g_rmQuotaAnom, 20))
        LogAnomaly("randomizer", "monsters: %d placement word(s) changed while the room was built (another writer): left as found", other);
}

// ---------------------------------------------------------------- rebuilt placements (enemies.inc EnmWalkC)
// Enemy Copies (this room, right after the runner), Enemies Follow's and the wanderers' replays and Revive Enemies rebuild a
// placement from its script (EnmWalk: 0x52C530 over the stock words): it gets the type it lives as. Its record's type when
// the game holds a record of it that Refined made (a follower, a wanderer, a monster left in its room), else this world
// visit's ledger (the type it was last made as; a copy of a retyped original is the same new type). v3.49 fix2: a record
// Refined did not make leaves the placement as the script says.
static void RmDescFix(int room, int n, BYTE *desc)
{
    if (g_rmFail || g_rmScanStage < 0 || ENM_STAGE != g_rmScanStage || room <= 0 || room >= RZ_ROOMS) return;
    __try {
        const int stage = ENM_STAGE, half = ENM_HALF() ? 1 : 0;
        const int vis = RmVisOf(room, ((const DWORD *)0x10A0A78)[room]);
        const RmSlot *s;
        const BYTE *r;
        int i, type, variant;
        if (vis < 0 || !g_rmVisitOk[vis] || *(const int *)desc != 2 || (i = RmSlotOf(&g_rmScan[vis], room, n)) < 0) return;
        s = &g_rmScan[vis].s[i];
        r = RmRecLive(EnmScriptId(stage, half, room, n));
        if (r && !RmProvOurs(&g_rmProv, r)) return;  // v3.49 fix2: another writer's record: as placed
        if (r && RmTargetIndex(RmRecType(r), RmRecVariant(r)) >= 0) type = RmRecType(r), variant = RmRecVariant(r);
        else if (g_rmCurT[vis][i]) type = g_rmCurT[vis][i], variant = g_rmCurV[vis][i];
        else return;
        RmFixDesc(desc, s, type, variant, RmRowFor(type, variant) /* v3.70 P4: Cynthia in Any Time: her private row */);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_rmFail = 1;
        LogAnomaly("randomizer", "monsters: faulted rebuilding a placement (code %08lX): Monsters are off for this session",
                   GetExceptionCode());
    }
}

// ---------------------------------------------------------------- the save filter (0x465468)
// EnemyManagerSave 0x465410 writes a record for every enemy of the list, copies the 0x1B90 bytes of gEnemyManager from
// its kill bits 0xFCF010 into the save (`call 42BBB0` at 0x465468) and deletes those records again. The re-aimed call
// makes the same copy, then clears in the COPY every record of a monster Refined randomized and that still holds exactly
// the type Refined made it as (v3.49 fix2 RZ349-SAVE-001: rzmon_sim.h RmProvRetyped; was every record whose type was not
// the stock one): a save (also the death-continue snapshot, Quick Save) never holds a monster Refined randomized; it comes
// back fresh as its placement says. Every other record stays (another writer's too). Live records stay. While Refined has
// randomized nothing this session (Monsters Off from the start) the copy is the game's, byte for byte. v3.50 RM350: an
// adopted record (the game's own stock one) is Refined's after its room's plan (RmProvAfterBuild): kept stock it stays in
// saves (it is the stock monster); rolled another type it was deleted, and the new type's record is left out as above.
// v3.59 EN359: the records this save leaves out, with what Refined made them as (enmfollow.inc EfOnSnapshot keeps the
// followers' among them in the side file, right after the stock EnemyManagerSave returns); g_rmStashDst = the copy they
// were taken from (the save's enemy block), NULL = none this save
typedef struct { unsigned char rec[RM_REC_SIZE]; unsigned char type, variant, stockType, stockVariant; } RmStashE;
static RmStashE g_rmStash[RM_REC_N];
static int g_rmStashN;
static const void *g_rmStashDst;
static void RmStashTake(const BYTE *recs)
{
    int i;
    for (i = 0; i < RM_REC_N; ++i, recs += RM_REC_SIZE) {
        const RmProvE *e;
        if (!RmProvRetyped(&g_rmProv, recs) || (e = RmProvFind(&g_rmProv, RmRecId(recs))) == NULL || g_rmStashN >= RM_REC_N) continue;
        memcpy(g_rmStash[g_rmStashN].rec, recs, RM_REC_SIZE);
        g_rmStash[g_rmStashN].type = e->type, g_rmStash[g_rmStashN].variant = e->variant;
        g_rmStash[g_rmStashN].stockType = e->stockType, g_rmStash[g_rmStashN].stockVariant = e->stockVariant;
        ++g_rmStashN;
    }
}
static void __cdecl RmSaveCopy(void *dst, const void *src, unsigned size)
{
    g_rmStashN = 0, g_rmStashDst = NULL;  // v3.59 EN359
    ((void(__cdecl *)(void *, const void *, unsigned))0x42BBB0)(dst, src, size);
    __try {
        BYTE *r = (BYTE *)dst + RM_SAVE_RECS;
        int i, n = 0;
        if (size != 0x1B90 || src != (const void *)0xFCF010 || RmCtOn()) return;  // (the cheat table's 7700 on: Monsters are off)
        ++g_rmSaves;
        for (i = 0; i < RM_REC_N; ++i, r += RM_REC_SIZE)
            if (RmProvRetyped(&g_rmProv, r) && LogQuota(&g_rmQuotaAnom, 40))
                LogV("randomizer: monsters: a save: %08X (made as %s v%d, placed as another type) is left out of it", RmRecId(r),
                     RmTypeName(RmRecType(r)), RmRecVariant(r));
        {  // v3.58 RZ358: a randomized monster lying dead stays dead in the save (its kill bit in the save's copy)
            int lost = 0;
            const int dead = RmSaveKeepDead((BYTE *)dst, (const BYTE *)dst + RM_SAVE_RECS, &g_rmProv, &lost);
            g_rmSaveDead += dead, g_rmSaveDeadLost += lost;
            if (dead + lost && LogQuota(&g_rmQuotaDead, 200))
                Log("randomizer: monsters: a save: %d randomized monster(s) lying dead are kept dead in it as kill bits (their records "
                    "are left out: after a load they stay dead whatever they are made as; Enemies Return brings them back)%s", dead,
                    lost ? ", SOME without a kill index come back after a load" : "");
        }
        RmStashTake((const BYTE *)dst + RM_SAVE_RECS), g_rmStashDst = dst;  // v3.59 EN359: before they are cleared
        n = RmSaveClean((BYTE *)dst + RM_SAVE_RECS, &g_rmProv);
        g_rmSaveCleaned += n;
        if (n) Log("randomizer: monsters: a save: %d record(s) of monsters made as another type are left out of it (they come back "
                   "as placed after a load)", n);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (LogQuota(&g_rmQuotaAnom, 20))
            LogAnomaly("randomizer", "monsters: faulted cleaning a save's records (code %08lX): that save is as the game made it",
                       GetExceptionCode());
    }
}

// v3.59 EN359 (enmfollow.inc EfOnSnapshot): the record of id this save (its enemy block dst) left out, NULL = none
static int RmStashGet(const void *dst, unsigned id, EfKrS *out)
{
    int i;
    if (!dst || dst != g_rmStashDst) return 0;
    for (i = 0; i < g_rmStashN; ++i)
        if (RmRecId(g_rmStash[i].rec) == id) {
            memcpy(out->rec, g_rmStash[i].rec, EF_REC);
            out->type = g_rmStash[i].type, out->variant = g_rmStash[i].variant;
            out->stockType = g_rmStash[i].stockType, out->stockVariant = g_rmStash[i].stockVariant;
            return 1;
        }
    return 0;
}
// v3.59 EN359 (enmfollow.inc EfOnApply): a follower's record the save left out goes back into a free slot of the game's
// table with its provenance (the Randomizer then rebuilds it as the type it was made as). 1 = back; 0 = not (*why)
static int RmKeptBack(const unsigned char *rec, int type, int variant, int stockType, int stockVariant, const char **why)
{
    int slot;
    *why = "";
    if (g_rmFail || RmCtOn()) return *why = "the Randomizer is off for this session or the cheat table's is on", 0;
    if (RmRecType(rec) != type || RmRecVariant(rec) != variant || type <= 0 || type >= RM_TYPE_MAX)
        return *why = "its record is not of the type it was made as", 0;
    if ((slot = EfKrSlot(ENM_RECORDS, RM_REC_N, rec)) == -1) return *why = "the save holds its record", 0;
    if (slot < 0) return *why = "no free record slot", 0;
    RmProvPut(&g_rmProv, RmRecId(rec), type, variant, stockType, stockVariant);
    if (!RmProvOurs(&g_rmProv, rec)) return *why = "the provenance table is full", 0;  // (never left without it)
    memcpy(ENM_RECORDS + RM_REC_SIZE * slot, rec, RM_REC_SIZE);
    return 1;
}

// ---------------------------------------------------------------- start and end
static void RmInit(void)  // randomizer.inc RzInit (GameplayInstall: before the Options tables; after RzReadIni)
{
    // EnemyManagerSave: mov eax,[ebp+8] .. push 1B90h; push 0FCF010h; push eax; call 42BBB0
    static const Site kSave = { 0x46545D, { 0x68, 0x90, 0x1B, 0x00, 0x00, 0x68, 0x10, 0xF0, 0xFC, 0x00, 0x50, 0xE8, 0x43, 0x67, 0xFC,
                                            0xFF }, 16 };
    int stage, v, scripts = 0, total = 0, kind2 = 0, i;
    unsigned seen[RZ_STAGES * 2];
    static RmScan s_sc;
    RmTexts();
    RmSgTexts();     // v3.70 P4: Ghosts Appear's words
    RmCynInstall();  // v3.70 P4: Cynthia's create wrapper (byte checks; no exe byte written)
    RmAndInstall();  // v3.81 R1: Andrew's create / update / hit jumps (byte checks; all or nothing)
    if (!g_iniFallback) g_rmSaveIni = GetPrivateProfileIntA("Randomizer", "MonsterSaveFilter", 1, g_iniPath) != 0;  // (hidden)
    if (!g_iniFallback) g_rmRollAgain = GetPrivateProfileIntA("Randomizer", "MonsterRollAgain", 1, g_iniPath) != 0;  // v3.51 SN351 (hidden)
    if (!g_iniFallback) g_gcIni = GetPrivateProfileIntA("Randomizer", "GhostCopies", 1, g_iniPath) != 0;  // v3.62 EN362 (hidden)
    if (!g_iniFallback) g_rmEventDogs = GetPrivateProfileIntA("Randomizer", "EventDogs", 1, g_iniPath) != 0;  // v3.75 R2 (hidden)
    if (!g_iniFallback) g_rmHanging = GetPrivateProfileIntA("Randomizer", "Hanging", 1, g_iniPath) != 0;      // v3.75 R2 (hidden)
    g_rmSelfEv = 0;  // v3.51 SN351
    __try {
        for (stage = 0; stage < RZ_STAGES; ++stage)
            for (v = 0; v < 2; ++v) {
                const unsigned p = RzScript(stage, v);
                int k, dup = 0, m;
                for (k = 0; k < scripts; ++k) dup |= seen[k] == p;
                if (dup) continue;
                seen[scripts++] = p;
                RmScanScript2(RzWindow(), p, stage, g_rmHanging, &s_sc);  // v3.75 R2: + Hanging (counted apart)
                total += s_sc.n - s_sc.hangs, kind2 += s_sc.kind2;
                g_rmSelfEv += s_sc.events, g_rmSelfHang += s_sc.hangs;  // v3.51 SN351  // v3.75 R2
                m = RmStockMatch(stage, v, p, &s_sc);
                if (m == 0 || (m < 0 && (s_sc.n || s_sc.bad))) ++g_rmSelfBad;
            }
        g_rmSelfN = total, g_rmSelfK = kind2, g_rmScripts = scripts;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_rmSelfN = -1;
        g_rmFail = 1;
    }
    if (g_rmSelfN >= 0 && g_rmSaveIni && SiteOk(&kSave)) {
        GpPatch p;
        GpBranch(&p, 0x465468, 0xE8, RmSaveCopy, 5);
        g_rmSaveSite = GpApplyAll(&p, 1, "randomizer (monsters' save filter)");
    }
    {
        char t[400];  // v3.56 RE356: 15 targets (was 200)
        int o = 0;
        for (i = 0; i < RM_TARGET_N; ++i)
            o += sprintf_s(t + o, sizeof t - o, "%s%s", i ? ", " : "", kRmTargets[i].name);
        Log("randomizer: [Randomizer] Enemies %s; self-check: %d source placement(s) of %d enemy placement(s) in %d script(s) "
            "(stock %d / %d)%s; targets %s (Gum Heads only with a crash guard; victims' ghosts by the story rule); applied at each room load through 004F0AF8 "
            "(patch-and-restore of the type / mode / position words); save filter 00465468 %s", kRmMonName[g_rzMon >= 0 && g_rzMon < RMM_N ?
            g_rzMon : 0], g_rmSelfN, g_rmSelfK, g_rmScripts, RM_STOCK_TOTAL, RM_STOCK_KIND2,
            g_rmFail ? ": the scan FAULTED, Monsters are off" : g_rmSelfBad ? ": some scripts are not the stock ones (their monsters "
            "are left alone)" : ": the stock scripts", t, g_rmSaveSite ? "in" : !g_rmSaveIni ? "off ([Randomizer] MonsterSaveFilter=0)"
            : "NOT in (unexpected bytes: a save may hold randomized monsters)");
    }
    if (g_rmSelfN >= 0) {  // v3.51 SN351  // v3.75 R2: + EventDogs, + the Hanging line
        Log("randomizer: monsters: %d of the source placements are event Sniffer Dogs (spawn mode 6 / 7, stock: Subway room 2:2's "
            "%d): %s; a roll of the placement's own type rolls once more: %s ([Randomizer] MonsterRollAgain)", g_rmSelfEv,
            RM_STOCK_EVENTS, g_rmEventDogs ? "rolled at every room load, before their cut-scene too ([Randomizer] EventDogs 1: a "
            "Sniffer Dog drawn sleeps until story flag 130 as placed, another type is awake)" : "rolled once story flag 130 is set "
            "(their cut-scene is over), else as placed", g_rmRollAgain ? "On" : "Off");
        if (g_rmHanging)
            Log("randomizer: monsters: [Randomizer] Hanging 1: %d Hummers and Tremers on a wall or ceiling are source placements too "
                "(stock %d, not in the count above): one drawn as its own type keeps its spot, a flyer keeps the spot, any other "
                "stands on the floor under it or stays as placed when there is none", g_rmSelfHang, RM_STOCK_HANGS);
        else
            Log("randomizer: monsters: [Randomizer] Hanging 0: Hummers and Tremers on a wall or ceiling stay as placed");
    }
    // v3.70 P4: the mode at the start (tools: "Story Ghosts appear")
    Log("randomizer: monsters: Story Ghosts appear: %s ([Randomizer] StoryGhosts %d); Any Time lifts only G-JA 236, "
        "G-RI 38F and G-CY 13E through Cynthia's create wrapper, G-CY flag 130 stays (wrapper %s%s%08X; byte-checked 00615408 / 004B58C0 / 004B59B1, "
        "no exe byte written); every crash, event, stock, Richard 5:3 / stage-5 3BF, 0B / 0D v1 guard stays",
        RzGhostsAnyTime() ? "Any Time" : "Story (the default)", RzGhostsAnyTime() ? 1 : 0, g_rmCynWhy,
        g_rmCynWrap ? ": private row at " : ": 13E stays a guard; row ", g_rmCynRowVa);
    // v3.81 R1 (its own line: the one above is anchored by tools/logcheck.py and keeps its v3.70 words)
    Log("randomizer: monsters: Andrew in Any Time: %s (jumps into his create 0047B4E0, update 0047DBA0 and hit receiver 0047AEA0, "
        "byte-checked with his row 00615428 and gate 0047B517); %s", g_rmAnWhy, g_rmAnWrap ? "Any Time lifts G-AN 665 / 2E4 and G-AN 2DC "
        "(a pinned random Andrew in Water Prison before 2DC plays his story event: accepted)" : "the G-AN guards stay in every mode");
}
static void RmSessionLine(void)  // randomizer.inc RzSessionLine
{
    // v3.70 P4: Story Ghosts' counts (the mode now, the lifted guards used, the wrapper's creates)
    Log("randomizer: monsters session: Story Ghosts appear %s; %d room plan(s) in Any Time; made past a guard only Any Time lifts: "
        "Cynthia %d, Jasper %d, Richard %d; Cynthia's wrapper %s: %d create(s), flag 13E set for %d, story byte not as before after %d, "
        "%d faulted; %d Cynthia placement(s) put back (a script word was not stock)", RzGhostsAnyTime() ? "Any Time" : "Story",
        g_rmAtRooms, g_rmAtMade[16], g_rmAtMade[17], g_rmAtMade[19], g_rmCynWrap ? "in" : "NOT in", g_rmCynCalls, g_rmCynSet,
        g_rmCynBad, g_rmCynFault, g_rmAtWords);
    if (g_rmCynBad || g_rmCynFault)
        LogAnomaly("randomizer", "monsters: Cynthia's create wrapper: %d create(s) left story byte 13D80C7 changed, %d faulted",
                   g_rmCynBad, g_rmCynFault);
    Log("randomizer: monsters session: Andrew in Any Time: %d made past the G-AN guards; his wrapper %s: %d create(s), %d "
        "registered (665 / 2E4 set for them), %d wrapped update(s), %d wrapped hit(s), story bytes not as before after %d, %d faulted",
        g_rmAtMade[18], g_rmAnWrap ? "in" : g_rmAnLive ? "OFF (a fault)" : "NOT in", g_rmAnCreates, g_rmAnRegd, g_rmAnUpd, g_rmAnHits,
        g_rmAnBad, g_rmAnFault);
    if (g_rmAnBad || g_rmAnFault)
        LogAnomaly("randomizer", "monsters: Andrew's wrapper: %d create(s) left story bytes 13D816C / 13D80FC changed, %d faulted",
                   g_rmAnBad, g_rmAnFault);
    // v3.82.1 JF3821 (enemies.inc EnmJfHere; its own line: the lines above keep their words for tools/logcheck.py)
    // v3.83 JF383: + the reads of his flame file into a room (EnmEnsureFiles), appended at the end
    Log("randomizer: monsters session: Jasper's flame textures: %ld make(s) of Jasper refused where they are not loaded "
        "(placements kept as placed, copies and ghosts kept out); getters %s; flame file loaded into %ld room(s) for his makes "
        "(%ld KB)", g_enmJfOut, g_enmJfCode == 1 ? "stock" : g_enmJfCode < 0 ? "NOT stock (no Jasper made)" : "not asked yet",
        g_enmJfLoads, g_enmJfLoadKb);
    Log("randomizer: monsters session: %s (seed %lu, Reroll %s): %d room load(s), %d with source placements randomized, "
        "%d placement(s) changed, %d kept their record's type, %d record(s) deleted (+%d with Monsters off); kept as placed: %d for "
        "the bone budget, %d for files, %d without a floor; files loaded %d time(s) (%d KB); %d room load(s) with the cheat "
        "table's Enemy Randomizer on; %d save(s), %d record(s) left out; %d word(s) left as found%s",
        kRmMonName[g_rzMon >= 0 && g_rzMon < RMM_N ? g_rzMon : 0], (unsigned long)(unsigned)g_rzSeed, kRzRerollName[RzRerollNow()] /* v3.75 R1: Reroll's own name (was "Change Each Visit Off" for By World) */,
        g_rmLoads, g_rmRooms, g_rmChanged, g_rmSticky, g_rmDrops, g_rmOffDrops, g_rmKeptBones, g_rmKeptFiles, g_rmKeptFloor,
        g_rmFileTypes, g_rmFileKb, g_rmCtLoads, g_rmSaves, g_rmSaveCleaned, g_rmLeft,
        g_rmFail ? "; FAULTED (off)" : !g_enmInstalled ? "; no room-load hook (off)" : "");
    if (g_rmRooms)  // v3.50 RM350
        Log("randomizer: monsters session: the game's own records: %d adopted (%d made as another type); stock type kept: %d rolled "
            "it, %d by a stock record, %d recorded elsewhere, %d with no target", g_rmAdopted, g_rmAdoptChanged, g_rmRollStock, g_rmSame,
            g_rmAway, g_rmNone);
    if (g_rmRooms)  // v3.51 SN351
        Log("randomizer: monsters session: %d placement(s) rolled again for their own type (MonsterRollAgain %s); event dogs: %d "
            "planned with story flag 130 set, %d kept as placed for their event (flag clear)", g_rmAgain, g_rmRollAgain ? "On" : "Off",
            g_rmEvPlanned, g_rmEvAsleep);  // v3.75 R2: the early ones on a line of their own (below)
    if (g_rmRooms && g_rmEvEarly)  // v3.75 R2
        Log("randomizer: monsters session: event dogs: %d planned before their cut-scene (story flag 130 clear; [Randomizer] EventDogs 1)",
            g_rmEvEarly);
    if (g_rmRooms || g_rmSaveDead || g_rmDeadHidden)  // v3.58 RZ358
        Log("randomizer: monsters session: the dead stay dead: %d bod%s kept as they died, %d kept by a kill bit, %d kept with "
            "their placement empty for a room's build (type not makeable / Enemies Off), %d lost (no kill index); saves: %d "
            "randomized bod%s kept dead as kill bits, %d lost", g_rmDeadKept, g_rmDeadKept == 1 ? "y" : "ies", g_rmKilledKept,
            g_rmDeadHidden, g_rmDeadLost, g_rmSaveDead, g_rmSaveDead == 1 ? "y" : "ies", g_rmSaveDeadLost);
    if (g_rmCpRooms || g_rmCpRetyped)  // v3.58 RZ358
        Log("randomizer: monsters session: copies: %d room load(s) with copies drawn: %d drawn by the seed (%d at a site of their "
            "own), %d made, %d kept their original's type (files); %d descriptor(s) made as a drawn type (in their room or away)",
            g_rmCpRooms, g_rmCpDrawnAll, g_rmCpSitedAll, g_rmCpMadeAll, g_rmCpFilesAll, g_rmCpRetyped);
    if (g_gcIni && g_gcRooms)  // v3.62 EN362
        Log("randomizer: monsters session: ghost originals' copies: %d room load(s) planned, %d cop(ies) drawn another type, %d kept "
            "their original's type (files), %d kept the type they were pinned as, %d made away from their room as their draw, %d "
            "descriptor(s) made as a draw", g_gcRooms, g_gcDrawn, g_gcFiles, g_gcPinKept, g_gcLateUsed, g_gcRetyped);
    if (g_gcResKept)  // v3.64 FIX1 R4
        Log("randomizer: monsters session: ghost originals' copies: %d of those kept their original's type in %d room load(s) to "
            "leave the room's followers their files (16 extra files / 30 MB a room)", g_gcResKept, g_gcResRooms);
    {   // v3.64 CP364 (QA 20): the room loads without a plan, by reason
        char by[400];
        int w, b = 0, any = 0;
        by[0] = 0;
        for (w = GC_NP_NONE + 1; w < GC_NP_N; ++w)
            if (g_gcNoPlan[w] && b < (int)sizeof by - 40) {
                b += sprintf_s(by + b, sizeof by - b, "%s%s %d", b ? ", " : "", kGcNoPlanKey[w], g_gcNoPlan[w]);
                any += g_gcNoPlan[w];
            }
        if (any)
            Log("randomizer: monsters session: ghost originals' copies: %d room load(s) without a plan (%s)", any, by);
    }
    if (g_rmRooms) {  // v3.65 RZ365C: Enemy Types (DESIGN 9): the draws, drawn vs the pools' shares, the new targets, the guards
        char h[900], nw[300], gd[700];
        int t, a = 0, b = 0, c = 0;
        h[0] = 0, nw[0] = 0, gd[0] = 0;
        for (t = 0; t < RM_TARGET_N; ++t) {
            if ((g_rmRolled[t] || g_rmRollExp[t] >= 0.05) && a < (int)sizeof h - 60) {
                const int w = _snprintf_s(h + a, sizeof h - a, _TRUNCATE, "%s%s %d (%.1f)", a ? ", " : "", kRmTargets[t].name, g_rmRolled[t],
                                          g_rmRollExp[t]);
                a = w < 0 ? (int)sizeof h - 1 : a + w;
            }
            if ((RM_NEW_TARGETS >> t & 1u) && b < (int)sizeof nw - 40) {
                const int w = _snprintf_s(nw + b, sizeof nw - b, _TRUNCATE, "%s%s %d", b ? ", " : "", kRmTargets[t].name, g_rmNewDrawn[t]);
                b = w < 0 ? (int)sizeof nw - 1 : b + w;
            }
        }
        for (t = RMG_OK + 1; t < RMG_N; ++t)
            if (g_rmGuardOut[t] && c < (int)sizeof gd - 100) {
                const int w = _snprintf_s(gd + c, sizeof gd - c, _TRUNCATE, "%s%s %d", c ? "; " : "", kRmGuardWhy[t], g_rmGuardOut[t]);
                c = w < 0 ? (int)sizeof gd - 1 : c + w;
            }
        Log("randomizer: monsters session: Enemy Types: %d room plan(s) on the legacy draw (v3.64's), %d weighted, %d with no target "
            "with a share; rolls by target, drawn (expected by the pools' shares): %s", g_rmLegacyRooms, g_rmWeightedRooms,
            g_rmEmptyRooms, a ? h : "none");
        Log("randomizer: monsters session: Enemy Types: new targets made: %s; kept out of a room plan by: %s; random story ghosts "
            "kept in their room: %ld (G-S4); %d room(s) drew a Walter (copies stood down, G-W5)%s; WheelchairSubway %d",
            nw, c ? gd : "nothing", g_enmStoryStay, g_rmWalterRooms, g_rmNavBad ? "; the point-file table was NOT the stock one "
            "(no Walter)" : "", RmWheelSubway());
    }
    PcpSessionLine();  // v3.62 EN362: the pinned copies (enemies.inc pincopy.inc)
    if (g_rmOther || g_rmProv.full)  // v3.49 fix2 RZ349-SAVE-001
        Log("randomizer: monsters session: %d placement(s) left as placed for a record Refined did not make (another writer); %d "
            "placement(s) of Refined's (%d full)", g_rmOther, g_rmProv.n, g_rmProv.full);
}
