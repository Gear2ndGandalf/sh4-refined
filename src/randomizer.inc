// ================================================================ v3.48 RZ348: the Randomizer (Option 5 > Randomizer)
// Plan: staging/v348_feedback/w3_rando/PLAN.md (the research: staging/research_randomizer/REPORT.md sections 1, 4, 7;
// round 2: weapons, the look, Change Each Visit). Included by sh4windowmod.c after regen.inc (it needs gameplay.inc's lock,
// rows and texts); enemies.inc's EnmWrap (the re-aimed `call 52CA00` at 0x4F0AF8, the room load) calls RzBeforeScript /
// RzAfterScript right around the stock room script runner 0x52CA00 (v3.48 fix1: in a __try / __finally, a word list per
// run). No exe code is patched: before the runner reads this
// room's script, the item word of each pickup in the pool (rando_sim.h: the 137 plain consumable pickups and the 27
// weapon spots) is written with the chosen item, and a weapon spot's record word with the record that offers and gives
// that item (0 = the default record and the item's own pickup script); right after the runner every word gets its stock
// value back (nothing of ours is left in .data after the room's build). The pickup objects keep what they were built
// with: the model follows the item word, the prompt and the GIVE the record / default script (rando_sim.h, the facts).
// The taken bit stays the slot's (stage, room, bit): saves are untouched, a taken slot stays taken.
// Change Each Visit On (default): Random draws anew at every room visit (a per-room visit count, in memory only), Shuffle
// at every world visit (a world-visit count): a room keeps its Shuffle items while you stay in the world. Off: v1's fixed
// items (a pure function of the seed, the stage, the settings and the stock scripts).
// [Randomizer] Items Off / Shuffle / Random, KeepSpecials On / Off, Room302 In / Out, PerVisit On / Off, Seed (decimal;
// missing or 0 = rolled once and written). Later rounds (the folder has room for their rows): Monsters, Ghosts, Looks.
// v3.56 RI356 (the user's QA of v3.55, improvements 11, 12, 13, 16, 17, 18; staging/v356_feedback/w2_rando_items/PLAN.md):
//   - Specials Off / On (was Keep Specials, turned round: Off = Candles, Medallions and Swords stay where the game puts
//     them, On = they are drawn too; key items never move); [Randomizer] Specials, v3.55's KeepSpecials migrated once.
//   - Room 302 Items Off / Shuffle / Random, its own mode for stages 1 / 10 (was Out / In = drawn like Items); [Randomizer]
//     Room302 keeps its key, v3.55's In / Out migrated once (In -> the Items value in force).
//   - Reroll Visits By Room / By World ([Randomizer] Reroll; v3.55's PerVisit On -> By Room, Off -> By World, migrated
//     once). The visits are worldvisit.inc's (one rule with Enemies Return): a load is never a room or a world entry.
//     By Room: Random draws anew at each room entry; By World: once per world visit. Shuffle swaps a world's items: one
//     draw per world visit with both values.
//   - No Seed row and no New Seed row: the seed is drawn small under the page's description (RzSeedDraw, descfit.inc);
//     [Randomizer] Seed stays (missing or 0: rolled once and written).
//   - No "Next room." in the page's lines.
// v3.65 RZ365R (W-R of round 1; staging\v365_rando\DESIGN.md r4 sections 1, 2, 5, 6, 9, 12; V365_LAYOUT.md L365-1/2/4):
//   - The page: Item Types > (layout), Items Off / Same World / All Worlds, Include Room Off / On, Enemy Types >
//     (layout), Enemies, Spawn Site, Eileen Outfit, Reroll Off / By World / By Room, Roll Now, Back. Its origin table
//     (OP_RANDO, built here) also holds the rows the layout places on the weight pages: One Weapon Mode (Item Types and
//     Supply Weights: one row, two sources) (v3.77.1: the two Roll Weights rows were removed).
//   - [Randomizer] Items Off / Same World / All Worlds (v3.64's Shuffle -> Same World, Random -> All Worlds, rewritten
//     once); IncludeRoom Off / On (v3.64's Room302 read once: Off -> Off, Shuffle / Random -> On; the key removed);
//     Specials / KeepSpecials retired (read once, logged, removed); Reroll + Off (By Room stays the default); new
//     OneWeaponWeapons Off / On; hidden RerollSpread (3), WeaponSpotShare (50), Trace (0), NewGameSeed (1).
//   - Roll Now: a new base seed at once (ini, log, the seed line), drawn from at the next room load. A New Game rolls a
//     fresh seed at its first room load (RzNewGameSeed; never a load); the seed line "Seed n, new each New Game".
//     v3.75 R1: Roll Now (and a Seed set by hand while the game runs) pins the seed (hidden SeedPinned 1): a load keeps it
//     until a New Game's fresh seed (SeedPinned 0); unpinned, a load brings back the save's seed (RzSeedOnLoad).
//   - The weights (Item Types, Enemy Types, Supply Weights): wtstore.inc (included below).
//   - Getters for the other workers: RzRerollNow, RzVisitSalt (Off -> 0), RzGameMode, RzWeaponsOut, RzNewGameSeed,
//     RzItemsMode, RzIncludeRoom, RzRerollSpread, RzWeaponSpotShare, RzTrace (v365_iface.h has the frozen ones).
#include "rando_sim.h"
typedef char RzVisitFits[WV_ROOMS == RZ_ROOMS && WV_STAGES >= RZ_STAGES ? 1 : -1];  // v3.56 RI356: worldvisit.inc's counts
#include "rzmon_sim.h"  // v3.49 RZ349: the Monsters' pure part (rzmon.inc, included after enemies.inc / hitpool.inc)
// v3.49 RZ349L: the looks rows Eileen Outfit and Ghosts (rzlooks.inc, included after enemies.inc: it needs the outfit
// engine of eileenoutfit.inc and enemies.inc's spot test)
static void RzlTexts(void);
static void RzlReadIni(void);
static void RzlIniReread(void);
static void RzlSnapshot(void);
static int RzlChanged(void);
static void RzlDiscard(void);
static int RzlBuildRows(DWORD *t, int n);
static int RzlRowChanged(int row);
static void RzlGhostsBefore(int room, int d);
static void RzlOutfitWorld(void);
static void RzlOutfitRoom(void);
static void RzlSessionLine(void);

static int g_enmInstalled;  // enemies.inc (a tentative definition: the same object): its room-load hook 0x4F0AF8 is in
// the settings (g_rzSet, g_rzSnap)  // v3.49 RZ349: + RZS_MON  // v3.56 RI356: KEEP -> SPECIALS, PERVISIT -> REROLL
// v3.65 RZ365R: RZS_SPECIALS retired, RZS_R302 -> RZS_INCL (Include Room Off / On), + RZS_ONEWPN (One Weapon Mode)
enum { RZS_ITEMS, RZS_INCL, RZS_SEED, RZS_REROLL, RZS_MON, RZS_ONEWPN, RZS_LIMITS, RZS_GHOSTS, RZS_N };  // v3.70 P4: + RZS_GHOSTS (Story Ghosts' Ghosts Appear)  // v3.69 P4: + RZS_LIMITS (Weapon Limits)
static volatile LONG g_rzItems = RZ_ITEMS_DEFAULT;  // RZI_OFF / RZI_WORLD / RZI_ALL  // v3.65 RZ365R
static volatile LONG g_rzIncl = RZ_INCL_DEFAULT;    // v3.65 RZ365R: Include Room 0 / 1 (was g_rzR302, a mode 0..2)
static volatile LONG g_rzSeed;  // (an unsigned seed; never 0 once read)
static volatile LONG g_rzReroll = RZ_REROLL_DEFAULT;  // round 2: Change Each Visit  // v3.56 RI356: Reroll By Room / By World (was g_rzPerVisit)  // v3.65 RZ365R: + Off
static volatile LONG g_rzOneWpn = RZ_ONEWPN_DEFAULT;  // v3.65 RZ365R: [Randomizer] OneWeaponWeapons (One Weapon Mode)
static volatile LONG g_rzLimits = RZ_LIMITS_DEFAULT;   // v3.69 P4: [Randomizer] WeaponLimits Safe (0) / Off (1)
static int RzLimitsOff(void) { return g_rzLimits ? 1 : 0; }
static volatile LONG g_rzGhosts = RZ_GHOSTS_DEFAULT;  // v3.70 P4: [Randomizer] StoryGhosts 0 Story / 1 Any Time (rzmon.inc RmGuardFlags)
static int RzGhostsAnyTime(void) { return g_rzGhosts == 1; }
// v3.65 RZ365R: the hidden [Randomizer] keys (read at the start and by the poll; never written): RerollSpread (DESIGN 5:
// the reroll's spread, 1 = the identity, at most WT_SPREAD_MAX), WeaponSpotShare (DESIGN 3: % of the draws at a weapon
// spot kept to weapons; W-B), Trace (DESIGN 9: per-draw lines at Log level 2), NewGameSeed (0 = a New Game keeps the seed)
static unsigned g_rzSpread = WT_SPREAD_DEFAULT;
static RzHersForce g_rzhForceIni;  // v3.105.0 EILEEN WPN: hidden EileenWeaponTest
static int g_rzSpotShare = 50, g_rzTrace, g_rzNgSeed = 1;
static long long g_rzNgLast = -1;  // v3.65 RZ365R: the room load (worldvisit.inc's counter) whose New Game seed was rolled
static int g_rzNgRolls, g_rzRollNows;
// v3.75 R1 (U-2): hidden [Randomizer] SeedPinned (0 / 1, written with the seed; rando_sim.h RzSeedPinAfter): 1 = a load keeps
// the seed in force (Roll Now or a Seed set by hand in the ini while the game runs); a New Game's fresh seed writes 0
static volatile LONG g_rzSeedPin;
static volatile LONG g_rzQuotaMode;
// v3.56 RI356: the visit salt of a room's draw for the other randomizer rows (rzmon.inc, rzlooks.inc): By Room = the room's
// entries, By World = the world visit (worldvisit.inc; 0 = the seed's own)
// v3.65 RZ365R: Off = 0 (v1's fixed draw: the weights exactly, the same draw at every visit); "per visit" stays By Room
#define RZ_PERVISIT_ON() RzRerollPerVisit((int)g_rzReroll)
static unsigned RzVisitSalt(int stage, int room) { return RzVisitSaltOf((int)g_rzReroll, WvRoomCount(stage, room), WvWorld()); }
// ---------------------------------------------------------------- v3.65 RZ365R: the getters (v365_iface.h + these)
static int RzItemsMode(void) { const int v = (int)g_rzItems; return v >= RZI_OFF && v < RZI_N ? v : RZI_OFF; }
static int RzIncludeRoom(void) { return g_rzIncl ? 1 : 0; }  // Include Room On (Room 302 then draws with RzItemsMode())
static int RzRerollNow(void) { const int v = (int)g_rzReroll; return v >= 0 && v < RZR_N ? v : RZ_REROLL_DEFAULT; }
static unsigned RzRerollSpread(void) { return g_rzSpread; }
static int RzWeaponSpotShare(void) { return g_rzSpotShare; }  // 0..100 (DESIGN 3's weapon spot rule; W-B)
// v3.65 RZ365R: W-B's two getters (v365_iface.h): Include Room in force (Off while Items is Off: DESIGN 1 "Items Off:
// grey, acts Off, value kept") and the weapon spot share (RzReadHidden clamps it to 0..100 on read)
static int RzIncludeRoomNow(void) { return g_rzIncl && RzItemsMode() != RZI_OFF ? 1 : 0; }
static unsigned RzSpotShareNow(void) { const int v = g_rzSpotShare; return v < 0 ? 0u : v > 100 ? 100u : (unsigned)v; }
static int RzTrace(void) { return g_rzTrace || g_logLevel >= LOG_LEVEL_TRACE; }  // [Randomizer] Trace=1: the per-draw lines (LogV)  // v3.66 PK366: [Log] Level 3+ too
// v3.65 MERGE: the round's one "in a game" predicate (MERGE_BRIEF 4): the engine's top mode [0x1236D4C] is 6 (3 the title,
// 5 its Options). RzGameMode (W-R), RzInGameNow (W-B: Item Types' menu mask) and DropInGame (W-D: Supply Weights') ask it
static int RzInGame(void) { return *(volatile const int *)0x1236D4C == RZ_TOP_GAME; }
static int RzGameMode(void)  // the game mode of the game in play (0x13D1AA0, SaveGetMode 0x56F4F0); 0 outside a game
{
    int bad;
    const int top = RzInGame() ? RZ_TOP_GAME : 0;  // v3.65 MERGE: the one "in a game" rule (RzInGame; 6 = a game)
    const int m = RzGameModeOf(top, *(volatile const DWORD *)0x13D1AA0, &bad);
    if (bad && LogQuota(&g_rzQuotaMode, 3))
        LogAnomaly("randomizer", "the game mode at 013D1AA0 is %lu (not 0, 1 or 2): read as 0", *(volatile const DWORD *)0x13D1AA0);
    return m;
}
static int RzWeaponsOut(void) { return RzWeaponsOutOf(RzGameMode(), g_rzOneWpn != 0); }
// v3.67 WP367: story flag 0x5EB is set (Room 302's bathroom pipe taken; 0x4F7A90 sets it in One Weapon games): the Steel
// Pipe guard of Item Types and Supply Weights (gStoryFlags 0x13D80A0; read in a game only)
static int RzPipeOk(void) { return WtStoryFlag((const unsigned char *)(ULONG_PTR)0x13D80A0u, WT_FLAG_PIPE); }
// v3.65 MERGE: W-R's COMPAT names for v3.64's plan code and layout (RzR302Mode, g_rzSpecials, g_rzR302, RzGetR302, RzGetPerVisit, RzInKeep) are deleted: W-B's plan code and W-A's layout (no OLS_RZ_KEEP) name none of them
// v3.49 RZ349: [Randomizer] Monsters (rzmon.inc)
static volatile LONG g_rzMon = RM_MON_DEFAULT;
// v3.49 RZ349: the Monsters (rzmon.inc, included later): the row, the room load, rebuilt placements, start and end
static void RmRow(DWORD *r);
static const BYTE *RmText(int id);
static void __cdecl RmBeforeScript(int room);
static void __cdecl RmAfterScript(void);
static void RmDescFix(int room, int n, BYTE *desc);  // (enemies.inc EnmWalkC)
static void RmInit(void);
static void RmSessionLine(void);
static LONG g_rzSnap[RZS_N];    // as Options opened
static int g_rzUnsaved;         // the menu's value could not be written (the poll leaves the file's value alone)
static int g_rzFail;            // faulted: off for this session
static int g_rzSelfN = -1, g_rzSelfW;  // the start's scan: plain pickups / weapon spots found (-1 = not scanned)
static int g_rzSelfBad;         // world visits whose scripts are not the stock ones (left alone)
static int g_rzBadSaid[RZ_STAGES][2];
static int g_rzNoModelsSaid[RZ_STAGES];  // v3.58 MN358: the "not both in the world's file list" line, once per stage a session
static void RzRefinedHookNow(void);  // v3.69 P4 (below)
static RzWeapons g_rzWt;        // round 2: the weapons a spot may take (built at the start from every script)
static int g_rzWtOn;            // the weapon table is built (else the weapon spots stay, no weapon is drawn)
static int g_rzOwnedOk;         // ItemIsObtained 0x4F69C0 is the stock code (its byte array 0x13D7FF8 is read)
// v3.73 P2: the answered weapons for the Weapon Limits masks (weights_sim.h WtHookBitsL: Safe counts the Torch only while its net runs)
static unsigned long long PsHookBitsL(int off) { return WtHookBitsL(off, PsHookBits(), g_rzOwnedOk); }
// the stage in hand: its scans, its plan
static RzScan g_rzScan[2];
static int g_rzScanStage = -1, g_rzScanHas1, g_rzVisitOk[2];
static int g_rzBathPlanOk;  // v3.69 fix 3 (WL-P3-001): the scan in hand was made after the last restart (New Game / load), so its bathroom plan is this game's
static unsigned char g_rzOut[2][RZ_VMAX], g_rzPool[2][RZ_VMAX];
static unsigned g_rzRec[2][RZ_VMAX];
static RzPlanStat g_rzStat[2];
static unsigned g_rzPlanKey;
static int g_rzPlanSaid;
// round 2: the visit counts (memory only, never saved)  // v3.56 RI356: now worldvisit.inc's (g_wv: room entries, world visits)
// the words written for the room being built (an item word and a record word a pickup at most)
static RzPatchStack g_rzStack;  // v3.48 fix1 RZ-002: one word list per (nested) room-script run (rando_sim.h)
static int g_rzTakenOk;         // v3.48 fix1 RZ-001: PickupTakenGetBits 0x4F3B90 is the stock code (gPickupTaken 0x1078618)
// the session's counts (the session summary)
static int g_rzLoads, g_rzRoomsPooled, g_rzChanged, g_rzWeapons, g_rzPlans, g_rzLeft, g_rzFirstSaid;
static volatile LONG g_rzQuotaAnom, g_rzQuotaRoom;
static void RzSetLocked(int which, LONG v, const char *why);
static unsigned RzNewSeed(unsigned prev);

// ---------------------------------------------------------------- texts (the MSG_RZ0 block, 32 ids)
// v3.65 RZ365R: Special Items' five ids gone, Room 302 Items -> Include Room (two values), Reroll three values: 23 ids
enum { RZM_T, RZM_R, RZM_DF, RZM_LI, RZM_VI0, RZM_DI0 = RZM_VI0 + RZI_N, RZM_LR = RZM_DI0 + RZI_N, RZM_VR0, RZM_DR0 = RZM_VR0 + 2,
       RZM_NA = RZM_DR0 + 2, RZM_LP, RZM_VP0, RZM_DP0 = RZM_VP0 + RZR_N, RZM_N = RZM_DP0 + RZR_N,
       RZM_VK0 = RZM_VR0 };  // round 2: + Change Each Visit's label and its two lines  // v3.56 RI356: Room 302 three values, Reroll's own two values; the Seed / New Seed texts gone (28 ids)  // v3.65 RZ365R: 23 ids; RZM_VK0 (the "Off" value rzmon.inc's Enemies and rzlooks.inc's rows share; was Special Items') = Include Room's "Off"
typedef char RzTextsFit[RZM_N <= 28 && RZM_N <= MSG_RZ1 - MSG_RZ0 ? 1 : -1];  // the MSG_RZ0 block (32 ids; 28 used)  // v3.49 MERGE: bounded by the next block MSG_RZ1 (was MSG_END) and below RZ349's RZ0 + 28 .. 29
// v3.65 RZ365R: the new rows' texts take W-R's ids of the v3.65 block, MSG_V65 + 32 .. 79 (DESIGN 8; 12 used). W-A
// defines MSG_V65 = MSG_V64 + 112 in sh4windowmod.c's id enum and routes MSG_V65 + 32 .. 79 to RzText in MsgText; this
// sandbox names the block's start itself (For the merge: RZ_V65 -> MSG_V65 once W-A's enum line is in).
#define RZ_V65 MSG_V65  // v3.65 MERGE: W-A's enum line is in (the same value, MSG_V64 + 112)
#define RZ_V65_BASE (RZ_V65 + 32)
enum { RZV_OW_L, RZV_OW_D, RZV_OW_V0, RZV_OW_D0 = RZV_OW_V0 + 2, RZV_RN_L = RZV_OW_D0 + 2, RZV_RN_D, RZV_N };
typedef char RzV65Fits[RZV_N <= 48 ? 1 : -1];  // W-R's 48 ids (V65 + 32 .. 79)
// v3.65 MERGE: W-R's fallbacks of the v3.65 layout's words are deleted: the regenerated ol_words.h defines every one (the same words, checked)
#define RZ_SEED_LINE_NG "Seed %lu, new each New Game"  // v3.65 RZ365R: DESIGN 1 (Q2); without the hidden NewGameSeed: "Seed %lu"
static BYTE g_txtRz[RZM_N][64];
static BYTE g_txtRzV[RZV_N][64];  // v3.65 RZ365R: MSG_V65 + 32 + k
static DWORD g_rzIdsItems[RZI_N], g_rzIdsIncl[2], g_rzIdsReroll[RZR_N], g_rzIdsOneWpn[2];  // v3.56 RI356: Room 302 3, + Reroll  // v3.65 RZ365R: Include Room 2, Reroll 3 (row order), One Weapon Mode 2
static BYTE g_rzSeedTxt[64];  // v3.56 RI356: "Seed 1234567", drawn under the page's description (RzSeedDraw)  // v3.65 RZ365R: 40 -> 64 (", new each New Game")
static const BYTE *RzText(int id)
{
    if (id >= RZ_V65_BASE && id < RZ_V65_BASE + RZV_N) return g_txtRzV[id - RZ_V65_BASE];  // v3.65 RZ365R
    if (id >= RZ_V65_BASE && id < RZ_V65_BASE + 48) return g_txtRz[RZM_NA];                 // v3.65 RZ365R: W-R's spare ids
    if ((id >= MSG_RZ0 + 28 && id < MSG_RZ0 + 30) || (id >= MSG_RZ1 && id < MSG_RZ1 + 16)) return RmText(id);  // v3.49 RZ349
    return id >= MSG_RZ0 && id < MSG_RZ0 + RZM_N ? g_txtRz[id - MSG_RZ0] : g_txtRz[RZM_NA];
}
static void RzSeedLabel(void)
{
    char s[48];
    sprintf_s(s, sizeof s, g_rzNgSeed ? RZ_SEED_LINE_NG : "Seed %lu", (unsigned long)(unsigned)g_rzSeed);  // v3.65 RZ365R
    Encode(g_rzSeedTxt, sizeof g_rzSeedTxt, s);  // v3.56 RI356: the small line (was the Seed row's label)
}
static void RzTexts(void)
{
    int k;
    // v3.53 OL1: the plan's words; every setting's line ends "Next room." (was "Next door.")
    // v3.56 RI356: no "Next room." on this page any more (the user, improvement 11): the plain lines (_VD / _D)
    Encode(g_txtRz[RZM_T], 64, OLW_T_RANDO);
    Encode(g_txtRz[RZM_R], 64, OLW_GAMEPLAY_RANDOMIZER_L);
    Encode(g_txtRz[RZM_DF], 64, OLW_GAMEPLAY_RANDOMIZER_D);  // v3.49 RZ349: + monsters
    Encode(g_txtRz[RZM_LI], 64, OLW_RANDO_ITEMS_L);
    for (k = 0; k < RZI_N; ++k) {
        Encode(g_txtRz[RZM_VI0 + k], 64, kRzItemsName[k]);  // v3.65 RZ365R: Off / Same World / All Worlds (the ini words)
        g_rzIdsItems[k] = MSG_RZ0 + RZM_VI0 + k;
    }
    Encode(g_txtRz[RZM_DI0 + RZI_OFF], 64, OLW_RANDO_ITEMS_VD_OFF);
    Encode(g_txtRz[RZM_DI0 + RZI_WORLD], 64, OLW_RANDO_ITEMS_VD_SAME_WORLD);  // v3.65 RZ365R (was Shuffle)
    Encode(g_txtRz[RZM_DI0 + RZI_ALL], 64, OLW_RANDO_ITEMS_VD_ALL_WORLDS);    // v3.65 RZ365R (was Random)
    Encode(g_txtRz[RZM_LR], 64, OLW_RANDO_INCLUDE_ROOM_L);  // v3.53 OL1: Room 302 Items (was Room 302)  // v3.65 RZ365R: Include Room
    for (k = 0; k < 2; ++k) {  // v3.65 RZ365R: Off / On
        Encode(g_txtRz[RZM_VR0 + k], 64, kRzKeepName[k]);
        g_rzIdsIncl[k] = MSG_RZ0 + RZM_VR0 + k;
    }
    Encode(g_txtRz[RZM_DR0], 64, OLW_RANDO_INCLUDE_ROOM_VD_OFF);  // v3.65 RZ365R
    Encode(g_txtRz[RZM_DR0 + 1], 64, OLW_RANDO_INCLUDE_ROOM_VD_ON);
    RzSeedLabel();
    Encode(g_txtRz[RZM_NA], 64, OLW_NA_GAME);
    Encode(g_txtRz[RZM_LP], 64, OLW_RANDO_REROLL_L);  // v3.53 OL1: Reroll Visits (was Change Each Visit)  // v3.57 OLP1: Reroll
    for (k = 0; k < RZR_N; ++k) {  // v3.56 RI356: By Room / By World  // v3.65 RZ365R: the row's order Off / By World / By Room
        Encode(g_txtRz[RZM_VP0 + k], 64, kRzRerollName[kRzRerollRow[k]]);
        g_rzIdsReroll[k] = MSG_RZ0 + RZM_VP0 + k;
    }
    Encode(g_txtRz[RZM_DP0 + 0], 64, OLW_RANDO_REROLL_VD_OFF);       // v3.65 RZ365R: Off (row 0)
    Encode(g_txtRz[RZM_DP0 + 1], 64, OLW_RANDO_REROLL_VD_BY_WORLD);  // v3.49 RZ349: items and monsters  // v3.57 OLP1: the id
    Encode(g_txtRz[RZM_DP0 + 2], 64, OLW_RANDO_REROLL_VD_BY_ROOM);   // v3.57 OLP1: the id (was _REROLL_VISITS_)
    // v3.65 RZ365R: One Weapon Mode, Roll Now (MSG_V65 + 32 ..; v3.77.1: no Roll Weights texts)
    Encode(g_txtRzV[RZV_OW_L], 64, OLW_CHANCES_ONE_WEAPON_MODE_L);
    Encode(g_txtRzV[RZV_OW_D], 64, OLW_CHANCES_ONE_WEAPON_MODE_D);
    for (k = 0; k < 2; ++k) {
        Encode(g_txtRzV[RZV_OW_V0 + k], 64, kRzKeepName[k]);
        g_rzIdsOneWpn[k] = RZ_V65_BASE + RZV_OW_V0 + k;
    }
    Encode(g_txtRzV[RZV_OW_D0], 64, OLW_CHANCES_ONE_WEAPON_MODE_VD_OFF);
    Encode(g_txtRzV[RZV_OW_D0 + 1], 64, OLW_CHANCES_ONE_WEAPON_MODE_VD_ON);
    Encode(g_txtRzV[RZV_RN_L], 64, OLW_RANDO_ROLL_NOW_L);
    Encode(g_txtRzV[RZV_RN_D], 64, OLW_RANDO_ROLL_NOW_D);
    RzlTexts();  // v3.49 RZ349L
}

#include "wtstore.inc"  // v3.65 RZ365R: the weight store (after the settings and getters above; RzReadIni and the rows call it)

// ---------------------------------------------------------------- [Randomizer]
static int RzAvail(void) { return g_enmInstalled && !g_rzFail; }
static volatile LONG *RzSetting(int which)
{
    switch (which) {
    case RZS_ITEMS: return &g_rzItems;
    case RZS_INCL: return &g_rzIncl;  // v3.65 RZ365R (was RZS_R302)
    case RZS_SEED: return &g_rzSeed;
    case RZS_MON: return &g_rzMon;  // v3.49 RZ349
    case RZS_ONEWPN: return &g_rzOneWpn;  // v3.65 RZ365R
    case RZS_LIMITS: return &g_rzLimits;  // v3.69 P4
    case RZS_GHOSTS: return &g_rzGhosts;  // v3.70 P4
    }
    return &g_rzReroll;  // v3.56 RI356 (was g_rzPerVisit)
}
// v3.49 RZ349: + Monsters  // v3.56 RI356: Specials, Reroll (were KeepSpecials, PerVisit)  // v3.56 RE356: Monsters -> Enemies (RzReadKeyMig reads the old key once)
// v3.65 RZ365R: Specials retired, Room302 -> IncludeRoom, + OneWeaponWeapons (RZS_* order)
static const char *const kRzKey[RZS_N] = { "Items", "IncludeRoom", "Seed", "Reroll", "Enemies", "OneWeaponWeapons", "WeaponLimits", "StoryGhosts" };  // v3.70 P4: + StoryGhosts
static const char *RzSeedStr(unsigned s, char *b, size_t n)
{
    sprintf_s(b, n, "%lu", (unsigned long)s);
    return b;
}
static const char *RzValName(int which, LONG v, char *b, size_t n)
{
    if (which == RZS_ITEMS) return v >= 0 && v < RZI_N ? kRzItemsName[v] : "?";
    if (which == RZS_REROLL) return v >= 0 && v < RZR_N ? kRzRerollName[v] : "?";  // v3.56 RI356
    if (which == RZS_SEED) return RzSeedStr((unsigned)v, b, n);
    if (which == RZS_MON) return v >= 0 && v < RMM_N ? kRmMonName[v] : "?";  // v3.49 RZ349
    if (which == RZS_LIMITS) return kRzLimitsName[v ? 1 : 0];  // v3.69 P4
    if (which == RZS_GHOSTS) return kRzGhostsIni[v == 1 ? 1 : 0];  // v3.70 P4: 0 / 1
    return kRzKeepName[v ? 1 : 0];  // v3.65 RZ365R: Include Room, One Weapon Mode
}
static int RzWrite(const char *key, const char *val)  // 1 = written
{
    if (g_iniFallback) return 0;
    if (WritePrivateProfileStringA("Randomizer", key, val, g_iniPath)) return 1;
    Log("randomizer: [Randomizer] %s %s applies now but could not be saved in SH4Refined.ini (error %lu)", key, val, GetLastError());
    return 0;
}
static void RzSeedPinSet(int event)  // v3.75 R1: RZ_PIN_* (GpLock held); written next to the seed
{
    const LONG v = (LONG)RzSeedPinAfter((int)g_rzSeedPin, event);
    InterlockedExchange(&g_rzSeedPin, v);
    if (v && g_rzUnsaved) {  // v3.75 (SH4-375-001): the seed itself was not saved: a saved pin would pin the OLD seed after a restart
        Log("randomizer: the seed is pinned for this session only (its number could not be saved in SH4Refined.ini)");
        return;
    }
    RzWrite("SeedPinned", v ? "1" : "0");  // (a failed write is logged by RzWrite; the pin then holds for this session)
}
static unsigned RzNewSeed(unsigned prev)
{
    LARGE_INTEGER q;
    unsigned s;
    QueryPerformanceCounter(&q);
    s = RzSeedRoll(prev ^ GetTickCount(), q.LowPart ^ (unsigned)q.HighPart, GetCurrentProcessId() ^ GetCurrentThreadId());
    return s == prev ? RzSeedRoll(s, 1, 2) : s;
}
// one key's text -> value (def when missing or unknown; unknown is logged)
static int RzReadKey(const char *key, int (*parse)(const char *), int def, const char *const *names, const char *what)
{
    char b[64];
    int v;
    IniStr("Randomizer", key, b, sizeof b);
    v = parse(b);
    if (v < 0) {
        Log("randomizer: [Randomizer] %s \"%s\" is not %s: %s (the default)", key, b, what, names[def]);
        return def;
    }
    return v;
}
// v3.56 RI356: a key of v3.55 read once into its new key (written; the old key removed); 1 = the old key was there
// v3.65 RZ365R: + ver (the version whose value it was: "v3.55", "v3.64")
static int RzMigrate(const char *oldKey, const char *newKey, const char *oldText, const char *newText, const char *ver,
                     const char *why)
{
    int ok;
    if (g_iniFallback) {
        Log("randomizer: [Randomizer] %s=%s (%s) is %s=%s now (%s): for this session (the ini cannot be written)", oldKey,
            oldText, ver, newKey, newText, why);
        return 1;
    }
    ok = WritePrivateProfileStringA("Randomizer", newKey, newText, g_iniPath) != 0;
    if (ok && strcmp(oldKey, newKey)) WritePrivateProfileStringA("Randomizer", oldKey, NULL, g_iniPath);
    Log("randomizer: [Randomizer] %s=%s (%s) is %s=%s now (%s)%s", oldKey, oldText, ver, newKey, newText, why,
        ok ? ": migrated once" : ": NOT written (applies for this session; read again at the next start)");
    return 1;
}
// v3.56 RI356: a new key missing from the file: its v3.55 key read once (-1 = neither: the new key's default is added)
static int RzReadOld(const char *newKey, const char *oldKey, int (*parse)(const char *), char *b, int n)
{
    if (g_iniFallback) return -1;
    GetPrivateProfileStringA("Randomizer", newKey, "\x01", b, (DWORD)n, g_iniPath);
    if (strcmp(b, "\x01")) return -1;  // the new key is there
    GetPrivateProfileStringA("Randomizer", oldKey, "\x01", b, (DWORD)n, g_iniPath);
    if (!strcmp(b, "\x01")) return -1;  // neither
    return parse(b) < 0 ? -2 : parse(b);
}
// v3.65 RZ365R: a key read raw (not in kIniKeys, or read before IniStr would add it): 1 = there (b = its text)
static int RzReadRaw(const char *key, char *b, int n)
{
    b[0] = 0;
    if (g_iniFallback) return 0;
    GetPrivateProfileStringA("Randomizer", key, "\x01", b, (DWORD)n, g_iniPath);
    if (!strcmp(b, "\x01")) {
        b[0] = 0;
        return 0;
    }
    return 1;
}
// v3.56 RE356: a renamed key (rzmon_sim.h RzKeyPick): the new key's text; missing, the old key's, once: written as the new
// key, the old key removed, one line. Read raw: IniStr would add a missing new key with its default before the old one is
// read. With the settings file not writable (g_iniFallback): the values CreateIni found, nothing written.
static int RzReadKeyMig(const char *key, const char *oldKey, int (*parse)(const char *), int def, const char *const *names,
                        const char *what)
{
    char b[64], o[64];
    int v, how, w;
    o[0] = 0;
    if (g_iniFallback) {
        IniStr("Randomizer", key, b, sizeof b);
    } else {
        GetPrivateProfileStringA("Randomizer", key, "\x01", b, sizeof b, g_iniPath);
        if (!strcmp(b, "\x01")) b[0] = 0;
        if (!b[0]) GetPrivateProfileStringA("Randomizer", oldKey, "", o, sizeof o, g_iniPath);
    }
    how = RzKeyPick(b, o, parse, def, &v);
    if (how == RZK_BAD) Log("randomizer: [Randomizer] %s \"%s\" is not %s: %s (the default)", key, b, what, names[def]);
    if (how == RZK_NONE && !g_iniFallback && RzWrite(key, names[def]))
        Log("settings: [Randomizer] %s was missing, added as \"%s\"", key, names[def]);
    if (how == RZK_OLD || how == RZK_OLDBAD) {
        w = RzWrite(key, names[v]);
        if (w) WritePrivateProfileStringA("Randomizer", oldKey, NULL, g_iniPath);
        Log("randomizer: [Randomizer] %s \"%s\" is now %s %s (v3.56: the row was renamed%s; %s)", oldKey, o, key, names[v],
            how == RZK_OLDBAD ? "; not one of its values: the default" : "", w ? "written, the old key removed" :
            "NOT written: the old key is read again at the next start");
    }
    return v;
}
// v3.65 RZ365R: Items (Off / Same World / All Worlds); v3.64's Shuffle / Random rewritten once
static void RzReadItems(void)
{
    char b[64];
    IniStr("Randomizer", "Items", b, sizeof b);  // (added with its default, Same World, when missing)
    g_rzItems = RzItemsOfText(b);
    if (g_rzItems < 0) {
        Log("randomizer: [Randomizer] Items \"%s\" is not Off / Same World / All Worlds: %s (the default)", b,
            kRzItemsName[RZ_ITEMS_DEFAULT]);
        g_rzItems = RZ_ITEMS_DEFAULT;
    } else if (RzItemsOld(b)) {
        RzMigrate("Items", "Items", b, kRzItemsName[g_rzItems], "v3.64", g_rzItems == RZI_WORLD ?
                  "Shuffle gave this world's items: Same World draws them by the Item Types weights" :
                  "Random = All Worlds, drawn by the Item Types weights");
    }
}
// v3.65 RZ365R: Include Room (Off / On); missing: v3.64's Room302 read once (Off -> Off; Shuffle / Random / In / On -> On)
static void RzReadIncl(void)
{
    char b[64], o[64];
    int v;
    if (RzReadRaw("IncludeRoom", b, sizeof b) || g_iniFallback) {
        if (g_iniFallback) IniStr("Randomizer", "IncludeRoom", b, sizeof b);
        v = RzOnOffOfText(b);
        if (v < 0) {
            Log("randomizer: [Randomizer] IncludeRoom \"%s\" is not Off / On: %s (the default)", b, kRzKeepName[RZ_INCL_DEFAULT]);
            v = RZ_INCL_DEFAULT;
        }
    } else if (RzReadRaw("Room302", o, sizeof o)) {
        v = RzInclOfRoom302(o);
        RzMigrate("Room302", "IncludeRoom", o, kRzKeepName[v < 0 ? RZ_INCL_DEFAULT : v], "v3.64", v < 0 ?
                  "not one of its values: the default" : v ? "Room 302's pickups are drawn with the Items value" :
                  "Room 302 keeps the game's pickups");
        if (v > 0 && g_rzItems == RZI_OFF)
            Log("randomizer: note: with Items Off, v3.64's Room 302 Items %s no longer randomizes Room 302 (Include Room needs "
                "Items on)", o);
        if (v < 0) v = RZ_INCL_DEFAULT;
    } else {
        IniStr("Randomizer", "IncludeRoom", b, sizeof b);  // (neither: added with its default, On)
        v = RzOnOffOfText(b) < 0 ? RZ_INCL_DEFAULT : RzOnOffOfText(b);
    }
    g_rzIncl = v;
}
// v3.65 RZ365R: Special Items retired (DESIGN 1): Specials (v3.56) and KeepSpecials (v3.55) read once, logged, removed
static void RzRetireSpecials(void)
{
    static const char *const kOld[2] = { "Specials", "KeepSpecials" };
    char b[64];
    int k;
    for (k = 0; k < 2; ++k) {
        if (!RzReadRaw(kOld[k], b, sizeof b)) continue;
        {
            const int ok = WritePrivateProfileStringA("Randomizer", kOld[k], NULL, g_iniPath) != 0;
            Log("randomizer: [Randomizer] %s=%s is retired (v3.65: Holy Candles, Saint Medallions and Swords of Obedience are "
                "Item Types weights now; 0 %% keeps one out of the draw)%s", kOld[k], b, ok ? ": the key removed once" :
                ": NOT removed (said again at the next start)");
        }
    }
}
// v3.65 RZ365R: the hidden keys (never written; read at the start and by the poll)  // v3.75 R1: + SeedPinned (the dll writes it with the seed)
static void CnLeave(void);    // chances.inc (v3.78 CH378)
static void RzReadHidden(int start)
{
    char b[64];
    int bad, v;
    v = RzReadRaw("RerollSpread", b, sizeof b) ? RzIntOfText(b, 1, (int)WT_SPREAD_MAX, (int)WT_SPREAD_DEFAULT, &bad) : (bad = 0, (int)WT_SPREAD_DEFAULT);
    if (bad && start) Log("randomizer: [Randomizer] RerollSpread \"%s\" is not 1 to %u: %u (the default)", b, WT_SPREAD_MAX, WT_SPREAD_DEFAULT);
    if ((unsigned)v != g_rzSpread && !start) Log("randomizer: [Randomizer] RerollSpread read again: %d", v);
    g_rzSpread = (unsigned)v;
    v = RzReadRaw("WeaponSpotShare", b, sizeof b) ? RzIntOfText(b, 0, 100, 50, &bad) : (bad = 0, 50);
    if (bad && start) Log("randomizer: [Randomizer] WeaponSpotShare \"%s\" is not 0 to 100: 50 (the default)", b);
    g_rzSpotShare = v;
    if (!RzReadRaw("EileenWeaponTest", b, sizeof b)) b[0] = 0;  // v3.105.0 EILEEN WPN: the test key (rzhers_sim.h RzhForceParse)
    if (!RzhForceParse(b, &g_rzhForceIni) && start) Log("randomizer: [Randomizer] EileenWeaponTest \"%s\" is not item@stage:room:bit: ignored", b);
    v = RzReadRaw("Trace", b, sizeof b) ? RzIntOfText(b, 0, 1, 0, &bad) : (bad = 0, 0);
    if (bad && start) Log("randomizer: [Randomizer] Trace \"%s\" is not 0 or 1: 0", b);
    g_rzTrace = v;
    v = RzReadRaw("NewGameSeed", b, sizeof b) ? RzIntOfText(b, 0, 1, 1, &bad) : (bad = 0, 1);
    if (bad && start) Log("randomizer: [Randomizer] NewGameSeed \"%s\" is not 0 or 1: 1 (a New Game rolls a seed)", b);
    if (v != g_rzNgSeed) {
        g_rzNgSeed = v;
        RzSeedLabel();
    }
    v = RzReadRaw("SeedPinned", b, sizeof b) ? RzIntOfText(b, 0, 1, 0, &bad) : (bad = 0, 0);  // v3.75 R1 (written by the dll too)
    if (bad && start) Log("randomizer: [Randomizer] SeedPinned \"%s\" is not 0 or 1: 0 (a load brings back the save's seed)", b);
    if (v != (int)g_rzSeedPin && !start) Log("randomizer: [Randomizer] SeedPinned read again: %d", v);
    InterlockedExchange(&g_rzSeedPin, (LONG)v);
}
static void RzReadIni(void)
{
    char b[64], s[16];
    unsigned seed;
    int v;
    RzReadItems();  // v3.65 RZ365R: Off / Same World / All Worlds (v3.64's Shuffle / Random rewritten once)
    RzRetireSpecials();  // v3.65 RZ365R (was: Specials, v3.55's KeepSpecials migrated)
    RzReadIncl();  // v3.65 RZ365R: IncludeRoom (v3.64's Room302 read once)
    v = RzReadOld("Reroll", "PerVisit", RzOnOffOfText, b, sizeof b);
    if (v >= 0) {
        g_rzReroll = RzRerollOfPerVisit(v);
        RzMigrate("PerVisit", "Reroll", b, kRzRerollName[g_rzReroll], "v3.55", v ? "On = every room visit" :
                  "Off = one fixed draw a seed, folded into By World: one draw a world visit");
    } else {
        if (v == -2) Log("randomizer: [Randomizer] PerVisit \"%s\" (v3.55) is not On / Off: Reroll %s (the default)", b,
                         kRzRerollName[RZ_REROLL_DEFAULT]);
        g_rzReroll = RzReadKey("Reroll", RzRerollOfText, RZ_REROLL_DEFAULT, kRzRerollName, "Off / By World / By Room");  // v3.65 RZ365R: + Off
    }
    g_rzMon = RzReadKeyMig("Enemies", "Monsters", RmMonOfText, RM_MON_DEFAULT, kRmMonName, "Off / Same World / All Worlds");  // v3.49 RZ349  // v3.50 RM350: + All Worlds  // v3.56 RE356: the key Enemies (Monsters read once)
    g_rzOneWpn = RzReadKey("OneWeaponWeapons", RzOnOffOfText, RZ_ONEWPN_DEFAULT, kRzKeepName, "Off / On");  // v3.65 RZ365R (Q6)
    g_rzLimits = RzReadKey("WeaponLimits", RzLimitsOfText, RZ_LIMITS_DEFAULT, kRzLimitsName, "Safe / Off");  // v3.69 P4
    g_rzGhosts = RzReadKey("StoryGhosts", RzGhostsOfText, RZ_GHOSTS_DEFAULT, kRzGhostsIni, "0 (Story) / 1 (Any Time)");  // v3.70 P4
    RzReadHidden(1);  // v3.65 RZ365R
    IniStr("Randomizer", "Seed", b, sizeof b);
    seed = RzSeedOfText(b);
    if (!seed) {
        seed = RzNewSeed(0);
        if (RzWrite("Seed", RzSeedStr(seed, s, sizeof s)))
            Log("randomizer: [Randomizer] Seed was \"%s\" (missing, 0 or not a number): rolled %s and written", b, s);
        else
            Log("randomizer: [Randomizer] Seed was \"%s\": rolled %s for this session (not written)", b, s);
    }
    g_rzSeed = (LONG)seed;
    RzSeedLabel();
    WtReadIni(RzItemsMode(), RzRerollOn(RzRerollNow()), g_rzSpread);  // v3.65 RZ365R: the three weight lists (wtstore.inc)
    RzlReadIni();  // v3.49 RZ349L: EileenOutfit, Ghosts
}
static void RzSetLocked(int which, LONG v, const char *why)  // which: RZS_* (GpLock held)
{
    char s[16], w[16];
    volatile LONG *const t = RzSetting(which);
    const LONG was = *t;
    const char *val = RzValName(which, v, s, sizeof s);
    InterlockedExchange(t, v);
    if (which == RZS_SEED) RzSeedLabel();
    g_rzUnsaved = !RzWrite(kRzKey[which], val) && !g_iniFallback;
    if (which == RZS_SEED)
        Log("randomizer: %s %s (was %s; %s; applies at the next room load)", why, val, RzSeedStr((unsigned)was, w, sizeof w),
            g_rzUnsaved ? "NOT saved" : "saved");
    else
        Log("randomizer: %s %s (was %s; applies at the next room load%s)", kRzKey[which], val, RzValName(which, was, w, sizeof w),
            which == RZS_ONEWPN ? " and the next drop; only a One Weapon game reads it" : which == RZS_LIMITS ? " and the next drop (Off, the default: any weapon anywhere; it may crash)"  /* v3.91 ROWS */ :
            which == RZS_GHOSTS ? (v == 1 ? "; Any Time: Cynthia, Jasper and Richard before their deaths" : "; Story: each story ghost only after its death") : "");  // v3.70 P4  // v3.65 RZ365R  // v3.69 P4
}
// v3.65 RZ365R: a New Game's fresh seed (Q2; DESIGN 1): W-B's RzBeforeScriptC calls this at its top, on the game thread,
// after worldvisit.inc's WvOnRoomLoad has classified the room load. Only the first room load after a reset (WV_FIRST:
// gEnemyManager.stage -1, no save image applied, worldvisit_sim.h's proof) rolls; every load (title Load, Load Game list,
// Continue, Quick Load: -2 = WV_LOAD) keeps the seed. Once for that room load (a nested build reads the same counter).
// Hidden [Randomizer] NewGameSeed=0 keeps the ini's seed. 1 = rolled now.
static int RzNewGameSeed(void)
{
    const long long n = (long long)g_wvVis.entries + g_wvVis.loads + g_wvVis.ignored;  // (one of them counts every room load)
    unsigned was, seed;
    if (!RzNewGameDue(g_wvOn && WvKind() == WV_FIRST, g_rzNgSeed, n, &g_rzNgLast)) return 0;
    GpLock();
    was = (unsigned)g_rzSeed;
    seed = RzNewSeed(was);
    InterlockedExchange(&g_rzSeed, (LONG)seed);
    RzSeedLabel();
    {
        char s[16];
        const int ok = RzWrite("Seed", RzSeedStr(seed, s, sizeof s));
        if (ok) g_rzUnsaved = 0;
        RzSeedPinSet(RZ_PIN_NEW_GAME);  // v3.75 R1 (U-2): a New Game's seed is not pinned (SeedPinned=0)
        ++g_rzNgRolls;
        Log("randomizer: New Game: a fresh seed %lu (was %lu; %s): this game's draws come from it (stage %d room %d)",
            (unsigned long)seed, (unsigned long)was, ok ? "saved" : g_iniFallback ? "for this session" : "NOT saved",
            (int)*(volatile DWORD *)0xFD5A90, (int)*(volatile DWORD *)0xFD5A94);
    }
    GpUnlock();
    return 1;
}
// ---------------------------------------------------------------- v3.65 FIX1 R4: the seed of each save
// A save (the save list, Quick Save, the death-continue checkpoint: enmfollow.inc's snapshot site 0x4FC1A4) keeps the seed
// in force under the image's key in save\SH4Refined_seeds.dat (rando_sim.h RzSd*); a Load / Continue / Quick Load of that
// image (0x4FC6ED) puts that seed back (and in the ini, as a New Game's roll does) before the loaded room's plan, so an
// older playthrough's save draws from its own seed. No entry (a save of v3.64 or older, one made with the followers' sites
// out or [Gameplay] FollowSaveFile=0) = today's behaviour: the seed in force stays (logged). Only while NewGameSeed is On
// (with NewGameSeed=0 the ini's seed is the player's: never replaced). Hidden [Randomizer] SaveSeed=0: neither kept nor put
// back. Game thread only (both sites run inside the game's save / load).
// v3.65 FIX2 R365P2A-WR-001: + the save slot (rando_sim.h RzSdKey.where). The snapshot keeps its entry (where 0) and is
// remembered (g_rzSdLast); the game's save list then binds it to its slot (savebanks.inc sb_catwr_c, at the catalog write
// of a save: Save Banks' bank and the catalog's last slot), Quick Save to its qs file (quicksave.inc QsSaveEx, after the
// write): RzSeedOnSlotSave. A load asks for its slot's entry first (enmfollow.inc EfMgrLoad -> savebanks.inc
// SbSeedLoadWhere: the save list's slot 0x13D1A0C checked against the catalog, Quick Load's slot from QsRestart), then the
// snapshot entry, so two slots saved from the same state keep their own seeds.
static RzSdStore g_rzSd;
static int g_rzSdRead, g_rzSdFails, g_rzSdOff = -1;  // (-1: SaveSeed not read yet)
static char g_rzSdPath[MAX_PATH], g_rzSdTmp[MAX_PATH];
static LONG g_rzSdSaves, g_rzSdBack, g_rzSdSame, g_rzSdNone;
static LONG g_rzSdPinned;  // v3.75 R1 (U-2): loads that kept a pinned seed
static LONG g_rzSdSlots, g_rzSdFell;  // v3.65 FIX2 R365P2A-WR-001: binds to a slot; loads the snapshot entry answered
static volatile LONG g_rzSdQuota;
static RzSdKey g_rzSdLast;            // v3.65 FIX2 R365P2A-WR-001: the last snapshot's key (where 0)
static int g_rzSdLastOn;
static unsigned g_rzSdQuick, g_rzSdQTime;  // v3.65 FIX2 R365P2A-WR-001: Quick Load's slot (RZ_SD_QUICK) until the load
static int g_rzSdQStage, g_rzSdQRoom;
static int RzSdOn(void)
{
    if (g_rzSdOff < 0) {
        char b[16];
        int bad;
        const int v = RzReadRaw("SaveSeed", b, sizeof b) ? RzIntOfText(b, 0, 1, 1, &bad) : (bad = 0, 1);
        g_rzSdOff = !v;
        if (bad) Log("randomizer: [Randomizer] SaveSeed \"%s\" is not 0 or 1: 1 (each save keeps its seed)", b);
        if (!v) Log("randomizer: [Randomizer] SaveSeed=0: saves keep no seed (a load keeps the seed in force)");
    }
    return !g_rzSdOff;
}
static void RzSdFileRead(void)  // once a session, at the first save or load
{
    HANDLE h;
    DWORD size, got = 0;
    unsigned char *buf;
    int n;
    if (g_rzSdRead) return;
    g_rzSdRead = 1;
    sprintf_s(g_rzSdPath, sizeof g_rzSdPath, "%ssave\\SH4Refined_seeds.dat", g_dir);
    sprintf_s(g_rzSdTmp, sizeof g_rzSdTmp, "%ssave\\SH4Refined_seeds.tmp", g_dir);
    h = CreateFileA(g_rzSdPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return;  // (none yet)
    size = GetFileSize(h, NULL);
    if (size == INVALID_FILE_SIZE || size > (DWORD)(RZ_SD_HEAD + RZ_SD_N * RZ_SD_ENT) || (buf = (unsigned char *)malloc(size + 1)) == NULL) {
        CloseHandle(h);
        LogAnomaly("randomizer", "the saves' seed file %s has a size of %lu bytes: it is not read (rewritten at the next save)", g_rzSdPath, size);
        return;
    }
    n = ReadFile(h, buf, size, &got, NULL) && got == size ? RzSdUnpack(&g_rzSd, buf, (int)size) : -1;
    CloseHandle(h);
    free(buf);
    if (n < 0) {
        memset(&g_rzSd, 0, sizeof g_rzSd);
        LogAnomaly("randomizer", "the saves' seed file %s is not one: it is not read (rewritten at the next save)", g_rzSdPath);
        return;
    }
    LogV("randomizer: the saves' seeds: %d entr(ies) read from %s", n, g_rzSdPath);
}
static int RzSdFileWrite(void)  // 1 = the whole store is in the file (a temp file, then MoveFileEx WRITE_THROUGH)
{
    static unsigned char s_buf[RZ_SD_HEAD + RZ_SD_N * RZ_SD_ENT];
    const int n = RzSdPack(&g_rzSd, s_buf, sizeof s_buf);
    HANDLE h;
    DWORD wrote = 0, err = 0;
    int ok;
    if (!n) return 0;
    h = CreateFileA(g_rzSdTmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    ok = h != INVALID_HANDLE_VALUE;
    if (ok) {
        ok = WriteFile(h, s_buf, (DWORD)n, &wrote, NULL) && wrote == (DWORD)n && FlushFileBuffers(h);
        if (!ok) err = GetLastError();
        CloseHandle(h);
    } else {
        err = GetLastError();
    }
    if (ok && !MoveFileExA(g_rzSdTmp, g_rzSdPath, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) err = GetLastError(), ok = 0;
    if (!ok) {
        DeleteFileA(g_rzSdTmp);
        if (g_rzSdFails++ < 5)
            LogAnomaly("randomizer", "the saves' seed file %s was not written (error %lu): this session keeps the seeds in memory", g_rzSdPath, err);
    }
    return ok;
}
// v3.65 FIX4 R365-F23-001: a save of the list waits for its image write before its slot keeps the seed (rando_sim.h RzSdPend)
static RzSdPend g_rzSdPend;
static char g_rzSdPendW[40];
static LONG g_rzSdPendFailed;
static void RzSdSlotLine(unsigned where, unsigned seed, const RzSdKey *k)
{
    char w[40];
    if (LogQuota(&g_rzSdQuota, 300))
        LogV("randomizer: a save to %s keeps its seed %lu (stage %d room %d, game time %u, key %08X)", RzSdWhereName(where, w, sizeof w),
             (unsigned long)seed, k->stage, k->room, k->time, k->crc);
}
// the waiting bind: written (the game's result word 0x13D1A80 >= 0) = kept, failed (< 0) = dropped, else it waits. Called at
// every save / load / catalog read or write and every tick (quicksave.inc QsTick); game thread only.
static void RzSeedSlotPoll(void)
{
    RzSdPend p;
    int st, r;
    if (!g_rzSdPend.on) return;
    __try {
        r = *(volatile const int *)0x13D1A80;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r = -1;
    }
    p = g_rzSdPend;
    RzSdFileRead();
    st = RzSdPendApply(&g_rzSd, &g_rzSdPend, r);
    if (!st) return;
    if (st > 0) {
        RzSdFileWrite();
        InterlockedIncrement(&g_rzSdSlots);
        RzSdSlotLine(p.key.where, p.seed, &p.key);
        return;
    }
    InterlockedIncrement(&g_rzSdPendFailed);
    if (LogQuota(&g_rzSdQuota, 300))
        Log("randomizer: a save to %s did not write its image (the game's result %d): its seed %lu is not kept for the slot (the "
            "slot keeps the seed of the save still in it)", g_rzSdPendW, r, (unsigned long)p.seed);
}
// enmfollow.inc EfMgrSave (0x4FC1A4, after the stock save): the image's key; the seed in force is kept under it
static void RzSeedOnSave(unsigned crc, unsigned time, int stage, int room)
{
    RzSdKey k;
    const unsigned seed = (unsigned)g_rzSeed;
    RzSeedSlotPoll();  // v3.65 FIX4 R365-F23-001: an earlier save's bind first
    k.crc = crc, k.time = time, k.stage = stage, k.room = room, k.where = 0;
    g_rzSdLast = k, g_rzSdLastOn = 1;  // v3.65 FIX2 R365P2A-WR-001: the save list / Quick Save bind it to their slot next
    if (!RzSdOn() || !seed) return;
    RzSdFileRead();
    if (RzSdPut(&g_rzSd, &k, seed, 0) < 0) return;
    RzSdFileWrite();
    InterlockedIncrement(&g_rzSdSaves);
    if (LogQuota(&g_rzSdQuota, 300))
        LogV("randomizer: a save keeps its seed %lu (stage %d room %d, game time %u, key %08X)", (unsigned long)seed, stage, room, time, crc);
}
// v3.65 FIX2 R365P2A-WR-001: the snapshot just built was written to a save slot (savebanks.inc sb_catwr_c: the save list's
// catalog write of a save; quicksave.inc QsSaveEx: the qs file written). time / stage / room = that image's: the last
// snapshot must be it. The seed in force is kept under the image's key and the slot (the slot's older entry goes).
// v3.65 FIX4 R365-F23-001: wait = 1 (the save list: its image is written after the catalog write) stages the bind until the
// game's result word says the image was written (RzSeedSlotPoll); wait = 0 (Quick Save: called only after its file is
// written, flushed and moved into place) keeps it at once.
static void RzSeedOnSlotSave(unsigned where, unsigned time, int stage, int room, int wait)
{
    RzSdKey k;
    char w[40];
    const unsigned seed = (unsigned)g_rzSeed;
    RzSeedSlotPoll();  // v3.65 FIX4 R365-F23-001: an earlier save's bind first
    if (!RzSdOn() || !seed || !where) return;
    RzSdWhereName(where, w, sizeof w);
    if (!g_rzSdLastOn || g_rzSdLast.time != time || g_rzSdLast.stage != stage || g_rzSdLast.room != room) {
        if (LogQuota(&g_rzSdQuota, 300))
            LogV("randomizer: a save to %s: no snapshot of this image seen (stage %d room %d, game time %u): its seed is kept only under "
                 "the image", w, stage, room, time);
        return;
    }
    k = g_rzSdLast, k.where = where;
    if (!RzSdWhereOk(where)) return;
    if (wait) {  // v3.65 FIX4 R365-F23-001
        g_rzSdPend.on = 1, g_rzSdPend.key = k, g_rzSdPend.seed = seed;
        strcpy_s(g_rzSdPendW, sizeof g_rzSdPendW, w);
        *(volatile int *)0x13D1A80 = RZ_SD_WRITING;  // the game stores the write's result here (never 1) before it reads it
        return;
    }
    RzSdFileRead();
    if (RzSdPut(&g_rzSd, &k, seed, 0) < 0) return;
    RzSdFileWrite();
    InterlockedIncrement(&g_rzSdSlots);
    RzSdSlotLine(where, seed, &k);
}
// v3.65 FIX2 R365P2A-WR-001: quicksave.inc QsRestart: Quick Load's slot k (-1 = not a Quick Load: forget) and its image's
// time / stage / room, taken by the load (RzSdQuickTake) when its image is that one
static void RzSeedQuickPending(int k, unsigned time, int stage, int room)
{
    g_rzSdQuick = k >= 0 && k < RZ_SD_QSLOTS ? RZ_SD_QUICK(k) : 0;
    g_rzSdQTime = time, g_rzSdQStage = stage, g_rzSdQRoom = room;
}
static unsigned RzSdQuickTake(unsigned time, int stage, int room)
{
    const unsigned q = g_rzSdQuick && g_rzSdQTime == time && g_rzSdQStage == stage && g_rzSdQRoom == room ? g_rzSdQuick : 0;
    g_rzSdQuick = 0;
    return q;
}
// enmfollow.inc EfMgrLoad (0x4FC6ED, after the stock load: a Load, a Continue, Quick Load): that save's seed back
// v3.65 FIX2 R365P2A-WR-001: + where, the slot the image came from (savebanks.inc SbSeedLoadWhere; 0 = none known)
static void RzSeedOnLoad(unsigned crc, unsigned time, int stage, int room, unsigned where)
{
    RzSdKey k;
    int i, fell = 0;
    unsigned was, seed;
    char w[40], from[96];
    RzSeedSlotPoll();  // v3.65 FIX4 R365-F23-001: the last save's bind before a load looks
    if (!RzSdOn()) return;
    if (!g_rzNgSeed) return;  // (NewGameSeed=0: the ini's seed is the player's)
    k.crc = crc, k.time = time, k.stage = stage, k.room = room, k.where = RzSdWhereOk(where) ? where : 0;
    RzSdWhereName(k.where, w, sizeof w);
    RzSdFileRead();
    if ((i = RzSdFindLoad(&g_rzSd, &k, &fell)) < 0) {
        InterlockedIncrement(&g_rzSdNone);
        if (LogQuota(&g_rzSdQuota, 300))
            Log("randomizer: a load: no seed kept for this save (stage %d room %d, key %08X, %s; a save of v3.64 or older): the seed %lu "
                "stays", stage, room, crc, w, (unsigned long)(unsigned)g_rzSeed);
        return;
    }
    if (fell) InterlockedIncrement(&g_rzSdFell);
    sprintf_s(from, sizeof from, "%s%s", k.where ? w : "the game's snapshot", fell ? ": none kept for the slot, the image's" : "");
    g_rzSd.e[i].stamp = ++g_rzSd.stamp;  // (the newest again in memory)
    was = (unsigned)g_rzSeed;
    seed = RzSeedOfLoad(was, g_rzSd.e[i].seed, (int)g_rzSeedPin);  // v3.75 R1 (U-2): pinned = the seed in force stays
    if (seed == was && g_rzSd.e[i].seed != was) {  // (pinned: the ini is not rewritten; RzSeedOnSave keeps g_rzSeed at the next save)
        InterlockedIncrement(&g_rzSdPinned);
        Log("randomizer: a load: seed %lu kept (pinned by Roll Now or a Seed set by hand; this save had %lu; it takes %lu at its next "
            "save) (stage %d room %d; %s)", (unsigned long)was, (unsigned long)g_rzSd.e[i].seed, (unsigned long)was, stage, room, from);
        return;
    }
    if (seed == was) {
        InterlockedIncrement(&g_rzSdSame);
        if (LogQuota(&g_rzSdQuota, 300)) LogV("randomizer: a load: this save's seed %lu is the seed in force", (unsigned long)seed);
        return;
    }
    GpLock();
    InterlockedExchange(&g_rzSeed, (LONG)seed);
    g_rzSnap[RZS_SEED] = (LONG)seed;
    RzSeedLabel();
    {
        char s[16];
        const int ok = RzWrite("Seed", RzSeedStr(seed, s, sizeof s));
        if (ok) g_rzUnsaved = 0;
        InterlockedIncrement(&g_rzSdBack);
        Log("randomizer: a load: this save's seed %lu back (was %lu; %s): its draws come from it (stage %d room %d; %s)", (unsigned long)seed,
            (unsigned long)was, ok ? "saved" : g_iniFallback ? "for this session" : "NOT saved", stage, room, from);
    }
    GpUnlock();
}
static void RzIniReread(void)  // under GpLock (gameplay.inc GpIniReread)
{
    // v3.49 RZ349: + RZS_MON  // v3.56 RI356: Specials, Reroll  // v3.65 RZ365R: Include Room, One Weapon Mode (Specials gone)
    static const int kWhich[7] = { RZS_ITEMS, RZS_INCL, RZS_REROLL, RZS_MON, RZS_ONEWPN, RZS_LIMITS, RZS_GHOSTS };  // v3.69 P4: + Weapon Limits  // v3.70 P4: + StoryGhosts
    int (*const parse[7])(const char *) = { RzItemsOfText, RzOnOffOfText, RzRerollOfText, RmMonOfText, RzOnOffOfText, RzLimitsOfText, RzGhostsOfText };
    char b[64], s[16];
    int k, v;
    unsigned seed;
    RzlIniReread();  // v3.49 RZ349L (its own unsaved flag)
    if (g_iniFallback) return;
    WtIniReread();  // v3.65 RZ365R: the weight lists (their own unsaved / waiting flags)
    RzReadHidden(0);  // v3.65 RZ365R
    if (g_rzUnsaved) return;
    for (k = 0; k < 7; ++k) {  // v3.49 RZ349: 4 -> 5  // v3.69 P4: 6  // v3.70 P4: 7
        volatile LONG *const t = RzSetting(kWhich[k]);
        GetPrivateProfileStringA("Randomizer", kRzKey[kWhich[k]], "", b, sizeof b, g_iniPath);
        v = parse[k](b);
        if (v < 0 || v == (int)*t) continue;  // (missing or unknown text: the value in force stays)
        InterlockedExchange(t, v);
        g_rzSnap[kWhich[k]] = v;
        Log("randomizer: [Randomizer] %s read again: %s (applies at the next room load)", kRzKey[kWhich[k]],
            RzValName(kWhich[k], v, s, sizeof s));
    }
    GetPrivateProfileStringA("Randomizer", "Seed", "", b, sizeof b, g_iniPath);
    seed = RzSeedOfText(b);
    (void)s;
    if (seed && seed != (unsigned)g_rzSeed) {
        InterlockedExchange(&g_rzSeed, (LONG)seed);
        g_rzSnap[RZS_SEED] = (LONG)seed;
        RzSeedLabel();
        // v3.75 R1 (U-2): a Seed set by hand while the game runs pins it like Roll Now (the seed in force is what the dll last
        // wrote, so a difference is the player's own; an edit made while the game is closed cannot be told apart: SeedPinned=1 by hand)
        RzSeedPinSet(RZ_PIN_HAND_SEED);
        Log("randomizer: [Randomizer] Seed read again: %lu (applies at the next room load; pinned: a load keeps it until a New Game)",
            (unsigned long)seed);
    }
}
static void RzSnapshot(void)
{
    int k;
    for (k = 0; k < RZS_N; ++k) g_rzSnap[k] = *RzSetting(k);
    WtSnapshot();  // v3.65 RZ365R: the weights
    RzlSnapshot();  // v3.49 RZ349L
}
static int RzChanged(void)
{
    int k;
    CnLeave();  // v3.78 CH378: Options is closing (the exit scan): the Chances graph goes off, the hold is forgotten
    for (k = 0; k < RZS_N; ++k)
        if (*RzSetting(k) != g_rzSnap[k]) return 1;
    if (WtChanged()) return 1;  // v3.65 RZ365R
    return RzlChanged();  // v3.49 RZ349L (was 0)
}
static void RzDiscard(void)  // under GpLock (gameplay.inc GpDiscard): "No" at the exit puts the snapshot back
{
    int k;
    for (k = 0; k < RZS_N; ++k)
        if (*RzSetting(k) != g_rzSnap[k]) RzSetLocked(k, g_rzSnap[k], "Seed back to");
    WtDiscard();  // v3.65 RZ365R
    RzlDiscard();  // v3.49 RZ349L
}

// ---------------------------------------------------------------- the page (OP_RANDO)
// v3.49 RZ349: 6 entries  // v3.56 RI356: no New Seed row (g_rzRowNew gone); RZS_SEED has no row
// v3.65 RZ365R: RZS_SEED = the Roll Now row (yellow when the seed changed); (v3.77.1: the Roll Weights rows are removed)
static int g_rzRow[RZS_N] = { -1, -1, -1, -1, -1, -1, -1, -1 },  /* v3.70 P4: + RZS_GHOSTS */ g_rzRowsN;
static void RzBuzz(void) { ((Fn1)0x56CC40)(0x9C44); }  // the stock "no" sound
static int RzStep(int which, int count)
{
    int v;
    if (which != RZS_ONEWPN && which != RZS_LIMITS && !RzAvail()) {  // v3.65 RZ365R: One Weapon Mode also rules the drops (no room-load hook needed)
        if (((Fn2)0x4F84A0)(0, 0x11) || (((Fn1)0x5542C0)(0) & 0x0C)) RzBuzz();
        return 0;
    }
    GpLock();
    v = (int)*RzSetting(which);
    v = StepValue(which == RZS_LIMITS ? OfFlip(v, 2) : v, count);  // v3.91 ORDER: Weapon Limits reads Off, Safe
    if (v >= 0) RzSetLocked(which, which == RZS_LIMITS ? OfFlip(v, 2) : v, "");
    GpUnlock();
    return 0;
}
static int __cdecl RzInItems(BYTE *cfg, int count) { (void)cfg; (void)count; return RzStep(RZS_ITEMS, RZI_N); }
// v3.56 RI356: RzInKeep = the Specials row, RzInPerVisit = the Reroll Visits row (the names layout.inc finds them by)
// v3.65 RZ365R: RzInR302 = the Include Room row (Off / On; layout.inc's OLS_RZ_R302 finds it by this name); RzInKeep gone
static int __cdecl RzInR302(BYTE *cfg, int count) { (void)cfg; (void)count; return RzStep(RZS_INCL, 2); }
static int __cdecl RzInPerVisit(BYTE *cfg, int count)  // round 2  // v3.56 RI356: By Room / By World  // v3.65 RZ365R: by row index
{
    int v;
    (void)cfg;
    (void)count;
    if (!RzAvail()) {
        if (((Fn2)0x4F84A0)(0, 0x11) || (((Fn1)0x5542C0)(0) & 0x0C)) RzBuzz();
        return 0;
    }
    GpLock();
    v = StepValue(RzRerollRowOf(RzRerollNow()), RZR_N);  // the row lists Off / By World / By Room
    if (v >= 0 && v < RZR_N) RzSetLocked(RZS_REROLL, kRzRerollRow[v], "");
    GpUnlock();
    return 0;
}
static int __cdecl RzInOneWpn(BYTE *cfg, int count) { (void)cfg; (void)count; return RzStep(RZS_ONEWPN, 2); }  // v3.65 RZ365R
static int __cdecl RzInLimits(BYTE *cfg, int count) { (void)cfg; (void)count; return RzStep(RZS_LIMITS, 2); }  // v3.69 P4 (no origin page row: layout.inc builds it)
static int __cdecl RzGetLimits(void) { return OfFlip(RzLimitsOff(), 2); }  // v3.91 ORDER: the place (0 Off / 1 Safe)
static int __cdecl RzDescLimits(void) { return PS_WL_ID0 + 2 + RzLimitsOff(); }
// v3.70 P4: Enemy Types > Story Ghosts > Ghosts Appear (no origin page row: layout.inc OlSrcNew builds it; rzmon.inc RmSgText).
// Texts MSG_V66 + 128 .. 132 (X-PK's reserved 128 .. 159, never used: 128 Story, 129 Any Time, 130 / 131 their lines)
#define RM_SG_ID0 (MSG_V66 + 128)
#define RM_SG_N 5  // v3.70 fix 2 (audit D8): 132 = the Any Time line while Cynthia's wrapper is out
static DWORD g_rzIdsGhosts[2];  // its two value ids (rzmon.inc RmSgTexts fills them)
static int __cdecl RzInGhosts(BYTE *cfg, int count) { (void)cfg; (void)count; return RzStep(RZS_GHOSTS, 2); }
static int __cdecl RzGetGhosts(void) { return RzGhostsAnyTime(); }
static int g_rmCynWrap;  // rzmon.inc (tentative: read here for the Any Time line)
static int __cdecl RzDescGhosts(void) { return !RzAvail() ? MSG_RZ0 + RZM_NA : RzGhostsAnyTime() && !g_rmCynWrap ? RM_SG_ID0 + 4 : RM_SG_ID0 + 2 + RzGhostsAnyTime(); }  // v3.70 fix 2 (audit D8): + the line without Cynthia  // v3.70 Codex GH370-003: the row says so when RzStep would refuse the change
// v3.56 RI356: RzInSeed / RzInNew are gone with their rows (the seed is drawn under the description; [Randomizer] Seed)
static int __cdecl RzGetItems(void) { return RzItemsMode(); }
static int __cdecl RzGetIncl(void) { return RzIncludeRoom(); }  // v3.65 RZ365R (was RzGetR302: 0..2)
static int __cdecl RzGetReroll(void) { return RzRerollRowOf(RzRerollNow()); }  // v3.65 RZ365R: the row index (was RzGetPerVisit)
static int __cdecl RzGetOneWpn(void) { return g_rzOneWpn ? 1 : 0; }  // v3.65 RZ365R
static int __cdecl RzDescItems(void) { return MSG_RZ0 + (!RzAvail() ? RZM_NA : RZM_DI0 + RzGetItems()); }
static int __cdecl RzDescIncl(void) { return MSG_RZ0 + (!RzAvail() ? RZM_NA : RZM_DR0 + RzGetIncl()); }
static int __cdecl RzDescReroll(void) { return MSG_RZ0 + (!RzAvail() ? RZM_NA : RZM_DP0 + RzGetReroll()); }
static int __cdecl RzDescOneWpn(void) { return RZ_V65_BASE + RZV_OW_D0 + RzGetOneWpn(); }  // v3.65 RZ365R (never "not available")
static int __cdecl RzDescFolder(void) { return MSG_RZ0 + RZM_DF; }
static int __cdecl RzDescRollNow(void) { return RzAvail() ? RZ_V65_BASE + RZV_RN_D : MSG_RZ0 + RZM_NA; }  // v3.65 RZ365R
// v3.65 RZ365R: the action row (value-less; Enter or a click, as a folder row): Roll Now (v3.77.1: the two Roll Weights rows are gone)
static int __cdecl RzInRollNow(BYTE *cfg, int count)
{
    (void)cfg;
    (void)count;
    if (!FcClickOk()) return 0;
    if (!RzAvail()) {
        RzBuzz();
        return 0;
    }
    GpLock();
    RzSetLocked(RZS_SEED, (LONG)RzNewSeed((unsigned)g_rzSeed), "Roll Now: seed");  // (the number, the ini and the log at once)
    RzSeedPinSet(RZ_PIN_ROLL_NOW);  // v3.75 R1 (U-2): a load keeps it until a New Game
    ++g_rzRollNows;
    GpUnlock();
    ((Fn1)0x56CC40)(0x9C43);  // the stock "value changed" sound
    return 0;
}
static int __cdecl RzFolderIn(BYTE *cfg, int count) { (void)cfg; (void)count; return GpOpen(LP_RANDO); }  // v3.54 OL34: the new id
// Option 5's folder row (gameplay.inc GpBuildPages, under Special) and the page: Items, Keep Specials, Room 302, Change
// Each Visit, (v3.49 MERGE: Monsters, Eileen Outfit, Ghosts,) Seed, New Seed, Back. bcRow = Option 2's Button Config record (value-less rows: the Seed shows its number in
// the label). v3.56 RI356: Items, Specials, Room 302 Items, Reroll Visits, Monsters, Eileen Outfit, Ghosts, Back (no Seed,
// no New Seed; layout.inc places them in the plan's order).
// v3.65 RZ365R: Items, Include Room, Enemies, Spawn Site, Eileen Outfit, Reroll, Roll Now, One Weapon Mode, Back: 8 rows +
// Back since v3.77.1 (10 before the two Roll Weights rows went), the page maximum (layout.inc places each where the
// layout says: the last two on Item Types / Supply Weights; the action row is Button Config's
// value-less record, as a folder row)
#define RZ_ROWS_MAX 8
typedef char RzRowsFit[(RZ_ROWS_MAX + 1) * 7 + 1 <= sizeof g_rowsRando / sizeof g_rowsRando[0] && RZ_ROWS_MAX + 1 <= OL_MAX_ROWS ? 1 : -1];  // v3.65 RZ365R
static void RzFolderRow(DWORD *r, const DWORD *bcRow) { GpFolderRow(r, bcRow, RzFolderIn, MSG_RZ0 + RZM_R, RzDescFolder); }
static void RzBuildPage(const DWORD *stockRows, const DWORD *bcRow, DWORD *t, int parentRow)
{
    int n = 0;
    g_rzRow[RZS_ITEMS] = n;
    FillRow(t + 7 * n++, RzInItems, RzGetItems, g_rzIdsItems, RZI_N, MSG_RZ0 + RZM_LI, RzDescItems);
    g_rzRow[RZS_INCL] = n;  // v3.65 RZ365R: Include Room (Off / On; was Room 302 Items)
    FillRow(t + 7 * n++, RzInR302, RzGetIncl, g_rzIdsIncl, 2, MSG_RZ0 + RZM_LR, RzDescIncl);
    g_rzRow[RZS_MON] = n;  // v3.49 RZ349: Monsters (rzmon.inc), under the Items' rows and Change Each Visit
    RmRow(t + 7 * n++);
    n = RzlBuildRows(t, n);  // v3.49 RZ349L: Eileen Outfit, Ghosts (v3.49 MERGE: moved here, right after w3's Monsters row)
    g_rzRow[RZS_REROLL] = n;  // round 2  // v3.56 RI356: By Room / By World  // v3.65 RZ365R: Off / By World / By Room
    FillRow(t + 7 * n++, RzInPerVisit, RzGetReroll, g_rzIdsReroll, RZR_N, MSG_RZ0 + RZM_LP, RzDescReroll);
    g_rzRow[RZS_SEED] = n;  // v3.65 RZ365R: Roll Now (v3.56 RI356: no Seed / New Seed rows)
    GpFolderRow(t + 7 * n++, bcRow, RzInRollNow, RZ_V65_BASE + RZV_RN_L, RzDescRollNow);
    g_rzRow[RZS_ONEWPN] = n;  // v3.65 RZ365R: One Weapon Mode (the layout shows it on Item Types and on Supply Weights)
    FillRow(t + 7 * n++, RzInOneWpn, RzGetOneWpn, g_rzIdsOneWpn, 2, RZ_V65_BASE + RZV_OW_L, RzDescOneWpn);
    if (n > RZ_ROWS_MAX) LogAnomaly("randomizer", "the Randomizer's origin page has %d rows (at most %d)", n, RZ_ROWS_MAX);
    g_rzRowsN = n;
    GpBackRow(t, n, stockRows);
    g_opTable[OP_RANDO] = t;
    g_opCount[OP_RANDO] = n + 1;
    g_opTitle[OP_RANDO] = MSG_RZ0 + RZM_T;
    g_opParent[OP_RANDO] = 4;
    g_opParentRow[OP_RANDO] = parentRow;
}
static int RzRowChanged(int row)  // the yellow mark (gameplay.inc GpRowChanged, OP_RANDO)
{
    int k;
    if (!g_snapOn || row < 0) return 0;
    for (k = 0; k < RZS_N; ++k)
        if (row == g_rzRow[k]) return *RzSetting(k) != g_rzSnap[k];
    return RzlRowChanged(row);  // v3.49 RZ349L (was 0)
}

// ---------------------------------------------------------------- v3.56 RI356: the seed under the description
// The user (improvements 17, 18): the seed takes no row; it is drawn in a smaller font under the Randomizer page's
// description line, only on that page and only while a randomizer row is on. descfit.inc DescText calls RzSeedDraw right
// after the description's text (its bottom and x); the line is font 1 at RZ_SEED_SCALE through subtitles.inc's glyph-pass
// range (SubSmallText: the same D hooks that size the subtitles; without them it is drawn at full size). Its glyphs are in
// the queue count LkGlyphNote measures right after, and in look.inc's page estimate (RzSeedGlyphs).
// v3.65 RZ365R: the line says "Seed n, new each New Game" (DESIGN 1)
#define RZ_SEED_SCALE 0.72f
#define RZ_SEED_COL 0x606060  // a dim grey (0x80 = full)
static int RzlAnyOn(void);                                            // rzlooks.inc: Eileen Outfit / Ghosts on
static int SubSmallText(int n0, int n1, float x, float y, float s);  // subtitles.inc (v3.56 RI356)
static int RzAnyOn(void)
{
    return g_rzItems != RZI_OFF || g_rzMon != RMM_OFF || RzlAnyOn();  // v3.65 RZ365R: Include Room needs Items on
}
static int RzSeedShown(int lp) { return lp == LP_RANDO && RzAvail() && RzAnyOn() && g_rzSeedTxt[0] == 0x00 && g_rzSeedTxt[1] == 0x80; }
static int RzSeedGlyphs(int lp)  // the characters of the line (each drawn twice: shadow and text), 0 = not shown
{
    const BYTE *const t = WdBytes(g_rzSeedTxt);  // v3.95.0 TEXTS: as drawn
    int i, n = 0;
    if (!RzSeedShown(lp)) return 0;
    for (i = 2; i < 200 && !(t[i] == 0xFF && t[i + 1] == 0xFF); ++i) ++n;
    return n;
}
static void RzSeedDraw(int x, float bottom)
{
    typedef int(__cdecl *RzTextFn)(int, int, int, int, int, int);
    const DWORD c00 = *(volatile DWORD *)0x1261C00, c14 = *(volatile DWORD *)0x1261C14, c18 = *(volatile DWORD *)0x1261C18;
    const int glyphs = RzSeedGlyphs(g_lpage);
    const int y = (int)(bottom + 2.0f);
    int n0, n1;
    static int s_said;
    if (!glyphs) return;
    n0 = *(volatile int *)0x1261BF4;
    if (n0 < 0 || n0 + 2 * glyphs > 790) return;  // the text queue holds 800: the line never takes the last places
    ((Fn1)0x556A40)(1);
    ((Fn1)0x556A50)(8);
    ((RzTextFn)0x50B5B0)(-1, (int)(ULONG_PTR)WdBytes(g_rzSeedTxt), x + 2, y + 2, 0, 0);
    ((Fn1)0x556A90)(RZ_SEED_COL);
    ((RzTextFn)0x50B5B0)(-1, (int)(ULONG_PTR)WdBytes(g_rzSeedTxt), x, y, 0, 0);
    n1 = *(volatile int *)0x1261BF4;
    {
        const int small = SubSmallText(n0, n1, (float)x, (float)y, RZ_SEED_SCALE);
        if (!s_said++)
            Log("randomizer: the seed %lu is drawn under the page's description (x %d, y %d, %d glyph(s), %s)",
                (unsigned long)(unsigned)g_rzSeed, x, y, n1 - n0, small ? "the smaller size" :
                "full size: the subtitle hooks are not in");
    }
    *(volatile DWORD *)0x1261C00 = c00;
    *(volatile DWORD *)0x1261C14 = c14;
    *(volatile DWORD *)0x1261C18 = c18;
}

// ---------------------------------------------------------------- the scan and the plan (game thread, the room load)
static const RzWin *RzWindow(void)  // .data from the pickup records / scripts / item tables to the end of the room scripts
{
    static RzWin w;
    w.base = (const unsigned char *)(ULONG_PTR)RZ_DATA_LO, w.lo = RZ_DATA_LO, w.hi = RZ_SCRIPT_HI;
    return &w;
}
static unsigned RzScript(int stage, int visit)
{
    return *(const DWORD *)(ULONG_PTR)((visit ? 0x6553D8u : 0x6553A4u) + 4u * (unsigned)stage);
}
// v3.65 RZ365B: the stage in hand's Same World set (RzWorldMaskOf over its scans; 0 = no slot), for the plan and the menu
static WtMask g_rzScanMask;
static void RzScanStage(int stage)  // (no word of ours is in the scripts now: RzAfterScript restored them)
{
    const unsigned p0 = RzScript(stage, 0), p1 = RzScript(stage, 1);
    int v;
    g_rzScanStage = stage;
    g_rzBathPlanOk = 1;  // v3.69 fix 3
    g_rzScanHas1 = p1 != p0;
    for (v = 0; v < 1 + g_rzScanHas1; ++v) {
        const unsigned p = v ? p1 : p0;
        int m;
        g_rzScanKeyed = 1;  // v3.69 P4: the keyed weapon spots too (pooled only in Weapon Limits Off)
        g_rzScanHers = 1;  // v3.105.0 EILEEN WPN: her spots too (pooled only while hers are in)
        RzScanScript(RzWindow(), p, &g_rzScan[v]);
        g_rzScanKeyed = 0, g_rzScanHers = 0;
        m = RzStockMatch(stage, v, p, &g_rzScan[v]);
        g_rzVisitOk[v] = m == 1 || (m < 0 && !(g_rzScan[v].n - g_rzScan[v].nKeyed - g_rzScan[v].nHers) && !g_rzScan[v].bad);  // (not in the table: fine without pickups)
        if (!g_rzVisitOk[v] && !g_rzBadSaid[stage][v]++)
            LogAnomaly("randomizer", "stage %d visit %d: the script at %08X is not the stock one (%d plain pickup(s), %d weapon "
                       "spot(s)%s): its pickups are left alone", stage, v, p, g_rzScan[v].nPlain, g_rzScan[v].nWeapon,
                       g_rzScan[v].bad ? ", unreadable" : "");
    }
    if (!g_rzScanHas1) g_rzVisitOk[1] = 0;
    // v3.65 RZ365B: Same World's set = the stock items of the visits that are the stock scripts (RzWorldMaskOf)
    g_rzScanMask = RzWorldMaskOf(g_rzVisitOk[0] ? &g_rzScan[0] : NULL, g_rzVisitOk[1] ? &g_rzScan[1] : NULL);
}
// v3.110.0 EDITOR E1: which pickups of the scans a pack's list holds now (places.inc); before every plan, for a pack may come and
// go while the stage is loaded
static int PlcHolds(unsigned va);
static int PlcItemHeld(unsigned va);
static void RzHeldMarks(void)
{
    int v, i;
    for (v = 0; v < 2; ++v)
        for (i = 0; i < g_rzScan[v].n && i < RZ_VMAX; ++i) {
            RzSlot *s = &g_rzScan[v].s[i];
            s->held = (unsigned char)((PlcItemHeld(s->va) ? RZ_HELD_ITEM : 0) | (PlcHolds(s->va) ? RZ_HELD_ANY : 0));
        }
}
// v3.65 RZ365B: the plan's Item Types state (game thread; RzPlanNow writes, RzBeforeScriptC / RzMenuItemMask read)
static unsigned g_rzShares[WT_N_ITEMS];  // the shares of every room (Reroll Off / By World / By Room without a reroll)
static int g_rzSharesOn;                 // 0 = nothing eligible is on (WTP_EMPTY)
static int g_rzPlanFlags;                // WtPlanShares' WTP_* of the plan in force
static int g_rzLegacyNow;                // the plan in force is the legacy draw (v3.64's Random loop)
typedef struct { WtMask E; int byRoom; } RzRoomCtx;
static RzRoomCtx g_rzRoomCtx;            // By Room with a reroll: each room's own shares (RzRoomShares)
static int g_rzByRoomShares;
static const char *RzModeName(int mode) { return mode >= 0 && mode < RZI_N ? kRzItemsName[mode] : "?"; }
static const char *RzRerollName(int r) { return r == RZR_ROOM ? "By Room" : r == RZR_WORLD ? "By World" : "Off"; }
// v3.65 MERGE: RzIncludeRoomNow / RzSpotShareNow are W-R's (randomizer.inc; prototypes in v365_iface.h): W-B's stubs and its duplicate prototypes are deleted
static int RzInGameNow(void) { return RzInGame(); }  // engine mode 6 = a game (else the front end)  // v3.65 MERGE: the one rule (RzInGame)
// the reroll key K of a room (PHASE0: WtRerollK(By Room, stage, room, RzVisitSalt(stage, room)); By World ignores the room)
static unsigned RzRoomK(int byRoom, int stage, int room)
{
    return WtRerollK(byRoom, stage, room, RzVisitSalt(stage, room));
}
#include "rzhers.inc"  // v3.105.0 EILEEN WPN: Playable Eileen's five weapons (the exports, the models, their part of the plan)
static int RzRoomShares(void *ctx, int stage, int room, unsigned *out)  // RzRoomSharesFn: 1 = out holds the room's shares
{
    const RzRoomCtx *c = (const RzRoomCtx *)ctx;
    return !(RzhPlanShares(c->E, RzRoomK(c->byRoom, stage, room), out) & WTP_EMPTY) || RzhAny(out);  // v3.105.0 EILEEN WPN: (was WtPlanShares)
}
// the shares a room drew with (the room line, the session's histogram): NULL = nothing on
static const unsigned *RzSharesOfRoom(int stage, int room, unsigned *buf)
{
    if (g_rzByRoomShares) return RzRoomShares(&g_rzRoomCtx, stage, room, buf) ? buf : NULL;
    return g_rzSharesOn ? g_rzShares : NULL;
}
static void RzPlanLog(int stage, int v, int mode, int reroll)  // v3.56 RI356: reroll = RZR_* (was perVisit)
{
    const RzPlanStat *s = &g_rzStat[v];
    char sp[200];
    int o = 0, k;
    static const int kSp[3] = { RZ_ITEM_CANDLE, RZ_ITEM_MEDALLION, RZ_ITEM_SWORD };
    if (!s->pooled && !s->oneChoice && !s->spotsStock && !s->refill) return;  // v3.65 FIX1 R1: + refill
    for (k = 0; k < 3; ++k)
        o += sprintf_s(sp + o, sizeof sp - o, "%s%s %d (stock %d)", k ? ", " : "", RzItemName(kSp[k]), s->cnt[kSp[k]], s->stock[kSp[k]]);
    // v3.65 RZ365B: the draw (legacy = v3.64's Random loop / weighted by Item Types), Include Room, Reroll Off / By World /
    // By Room, the game mode, the slots kept out (the Subway's one-choice row, weapon spots in One Weapon) and kept stock
    // (nothing eligible fitted); no Specials, no Room 302 Items, no Shuffle
    Log("randomizer: stage %d visit %d: %s (%s), %d of %d pickup(s) in the pool (%d weapon spot(s)), %d changed (seed %lu, "
        "Include Room %s, Reroll %s, world visit %u, game mode %d%s); %s, weapons %d (stock %d)%s%s", stage, v,
        RzModeName(mode), g_rzLegacyNow ? "legacy" : "weighted", s->pooled, g_rzScan[v].n, g_rzScan[v].nWeapon, s->changed,
        (unsigned long)(unsigned)g_rzSeed, RzIncludeRoomNow() ? "On" : "Off", RzRerollName(reroll), WvWorld(), RzGameMode(),
        RzWeaponsOut() ? ", weapons out" : "", sp, s->weapons, s->weaponsStock,
        s->cnt[RZ_ITEM_SWORD] < s->stock[RZ_ITEM_SWORD] ? "; fewer Swords of Obedience than the stock (no guarantee)" : "",
        s->empty ? "; SOME SLOTS KEPT THEIR ITEM (nothing eligible fitted)" : "");
    if (s->oneChoice || s->spotsStock)
        Log("randomizer: stage %d visit %d: kept out of the pool: %d of the Subway's one-choice row (game mode %d), %d weapon "
            "spot(s) (One Weapon: OneWeaponWeapons Off)", stage, v, s->oneChoice, RzGameMode(), s->spotsStock);  // v3.65 FIX1 R1: mode 1 / 2
    if (s->refill)  // v3.65 FIX1 R1
        Log("randomizer: stage %d visit %d: kept out of the pool: %d of Room 302's All Weapons refills (game mode 2)", stage, v, s->refill);
}
static const unsigned char *RzTakenBits(int stage)  // v3.48 fix1 RZ-001: gPickupTaken[stage] (50 rooms x 8 bytes), NULL = unknown
{
    return g_rzTakenOk && stage >= 0 && stage < RZ_STAGES ?
           (const unsigned char *)(ULONG_PTR)(0x1078618u + (unsigned)stage * (RZ_TAKEN_ROOMS * RZ_TAKEN_SLOTS / 8)) : NULL;
}
static int RzSlotTakenAt(int stage, const RzSlot *s)
{
    RzPlanIn t;
    memset(&t, 0, sizeof t);
    t.taken = RzTakenBits(stage);
    return RzSlotTaken(&t, s);
}
static unsigned long long RzOwned(void)  // bit (item - 0x10): the weapon was obtained (ItemIsObtained's array 0x13D7FF8)
{
    unsigned long long m = 0;
    int i;
    if (!g_rzOwnedOk) return 0;
    for (i = 0x10; i <= 0x35; ++i)
        if (*(volatile const BYTE *)(ULONG_PTR)(0x13D7FF8u + (unsigned)i)) m |= 1ull << (i - 0x10);
    return m;
}
// the plan for this room load (v3.56 RI356: By Room = the room's entries, By World = the world visit for every room; mode =
// the stage's: Room 302 with Include Room). v3.65 RZ365B: Item Types. The eligible set E (never placeable, Same World,
// owned in both modes, One Weapon), the shares from W-R (WtPlanShares: effective over E, rerolled By World / By Room,
// WTP_LEGACY when the stored set is L_items + All Worlds + no reroll scaling + weapons not out), the slot keys as v3.64
// (Reroll Off = NULL / 0: v1's fixed draw). By Room with a reroll asks each room's shares (RzRoomShares).
static void RzPlanNow(int stage, int mode)
{
    const int reroll = RzRerollNow(), byRoom = reroll == RZR_ROOM, byWorld = reroll == RZR_WORLD;
    const unsigned seed = (unsigned)g_rzSeed;
    RzPlanIn in;
    WtMask E;
    unsigned key, eh = 0;
    int v, flags, i;
    if (stage != g_rzScanStage) RzScanStage(stage);
    RzHeldMarks();  // v3.110.0 EDITOR E1
    memset(&in, 0, sizeof in);
    in.mode = mode, in.seed = seed;
    in.roomSalt = byRoom && stage >= 0 && stage < WV_STAGES ? g_wvVis.room[stage] : NULL;  // v3.56 MERGE: part 2 of the one rule
    in.roomAll = byWorld ? WvWorld() : 0;  // v3.65 RZ365B: Reroll Off = 0 (v1's fixed draw)
    in.owned = RzOwned();                  // v3.65 RZ365B: both modes (an owned weapon never shows)
    in.taken = RzTakenBits(stage);  // v3.48 fix1 RZ-001 (v3.65 RZ365B: one helper with the room line's histogram)
    in.wt = g_rzWtOn ? &g_rzWt : NULL;
    in.gameMode = RzGameMode();
    in.weaponsOut = RzWeaponsOut();
    in.spotShare = RzSpotShareNow();
    in.limitsOff = RzLimitsOff(), in.pipeClear = !RzPipeOk();  // v3.69 P4
    RzRefinedHookNow();
    RzItemMaskWhyL(&E, NULL, 1, mode == RZP_WORLD && g_rzScanMask != 0, g_rzScanMask, in.owned, in.weaponsOut, RzPipeOk(), in.limitsOff, PsHookBitsL(in.limitsOff));  // v3.67 WP367: + the Steel Pipe guard  // v3.69 P4: + Weapon Limits
    in.E = E;
    RzhPlanIn(&in, stage, mode), E = in.E;  // v3.105.0 EILEEN WPN: hers, when they are in
    flags = RzhPlanShares(E, RzRoomK(byRoom, stage, 0), g_rzShares);
    in.hersE = g_rzShares;
    g_rzPlanFlags = flags;
    g_rzSharesOn = !(flags & WTP_EMPTY);
    in.e = g_rzSharesOn ? g_rzShares : NULL;
    in.legacy = g_rzLegacyNow = (flags & WTP_LEGACY) && mode == RZP_ALL && !in.limitsOff;  // v3.69 P4: Off draws weighted
    g_rzByRoomShares = byRoom && (flags & WTP_REROLLED) && !in.legacy;
    g_rzRoomCtx.E = E, g_rzRoomCtx.byRoom = byRoom;
    if (g_rzByRoomShares) in.roomShares = RzRoomShares, in.ctx = &g_rzRoomCtx;
    RzPlanStage(&in, stage, &g_rzScan[0], g_rzScanHas1 ? &g_rzScan[1] : NULL, g_rzOut[0], g_rzPool[0], g_rzRec[0], &g_rzStat[0],
                g_rzOut[1], g_rzPool[1], g_rzRec[1], &g_rzStat[1]);
    ++g_rzPlans;
    // one plan line per world visit / settings change (not per room: By Room plans every room load). v3.65 RZ365B: + the
    // draw, the eligible set, the shares, the game mode and One Weapon in the key (was Specials / Room 302)
    for (i = 0; i < WT_N_ITEMS; ++i) eh = RzHash4(eh, g_rzShares[i], (unsigned)i, 0);
    key = RzHash4(seed, (unsigned)stage, (unsigned)mode | (unsigned)reroll << 4 | (unsigned)in.legacy << 6 |
                  (unsigned)in.weaponsOut << 7 | (unsigned)in.gameMode << 8 | (unsigned)g_rzSharesOn << 12 |
                  (unsigned)RzIncludeRoomNow() << 13 | (unsigned)in.limitsOff << 14 | (unsigned)in.pipeClear << 15, WvWorld() ^ 0x504C414Eu);
    key = RzHash4(key, (unsigned)E, (unsigned)(E >> 32), eh ^ in.spotShare);
    if (g_rzPlanSaid && key == g_rzPlanKey) return;
    g_rzPlanKey = key, g_rzPlanSaid = 1;
    for (v = 0; v < 1 + g_rzScanHas1; ++v)
        if (g_rzVisitOk[v]) RzPlanLog(stage, v, mode, reroll), RzhPlanLog(stage, v, &g_rzScan[v], &g_rzStat[v]);  // v3.105.0 EILEEN WPN
}
// v3.65 RZ365B: the Item Types rows' eligible mask now (v365_iface.h; W-R's WtGreyWhy asks it on the Options thread, which
// is the game's own menu loop: no room is being built meanwhile). At the title (engine mode != 6): never placeable only. In a
// game: + One Weapon (RzWeaponsOut), owned (the obtained bytes), and with Items Same World the set of the stage in hand
// (g_rzScanStage: the last stage the plan drew in; none yet or a stage without pickups = no world grey).
static void RzMenuItemMask(WtMask *E, unsigned char *why)
{
    const int inGame = RzInGameNow();
    const int worldOn = inGame && RzGetItems() == RZP_WORLD && g_rzScanStage >= 0 && g_rzScanMask != 0;
    RzItemMaskWhyL(E, why, inGame, worldOn, g_rzScanMask, inGame ? RzOwned() : 0, inGame && RzWeaponsOut(), !inGame || RzPipeOk(), RzLimitsOff(), PsHookBitsL(RzLimitsOff()));  // v3.67 WP367  // v3.69 P4
    RzhMenuMask(E, why, inGame, g_rzScanStage, worldOn);  // v3.105.0 EILEEN WPN
}

// every item's pickup model must be resident: item_model.bin (0xF000F003; items 1-4, 8-0x0B) and wp_model.bin
// (0xF000F057; the Sword's 0xF04CF057 and every weapon that moves) are in the world list (index 0) of stages 1..8, both
// halves (tools/rz_scan.py checked the stock exe: stages 9..11 lack item_model.bin, 10 both; they have no pickups here)
static int RzModelsListed(int stage)
{
    const DWORD *const *tab;
    const DWORD *l;
    int k, i, a = 0, b = 0;
    if (stage < 0 || stage >= RZ_STAGES) return 0;
    k = stage + ((*(const BYTE *)0x13D812D & 4) ? 13 : 0);  // (enemies.inc EnmResident's rule)
    tab = *(const DWORD *const *const *)(ULONG_PTR)(0x62D514 + 4 * k);
    if (!tab || !(l = tab[0])) return 0;
    for (i = 0; i < 80 && l[i] != 0x0FFFFFFF; ++i) a |= l[i] == 0xF000F003u, b |= l[i] == 0xF000F057u;
    return a && b;
}
// ---------------------------------------------------------------- v3.69 P4: Weapon Limits Off (W1.md sections 4 .. 6)
static int EnmResident(DWORD h);                                         // enemies.inc
static int EnmEnsureFileKeys(const unsigned *keys, int n, int *loadedKb);  // enemies.inc: the follower-file loader (room load only)
static const char *g_enmFilesWhy;  // enemies.inc (the same object)
static int DropWeaponWanted(int item);                                   // drops.inc: Supply share > 0, Supply Drops on
static int g_wlForced[RZ_ITEM_N], g_wlRefused, g_wlNetPipe, g_wlNetTorch, g_wlKbLoaded, g_wlKeyedRecs;
static volatile LONG g_wlQuota;
static int g_rzBathItem;  // the weapon the bathroom's slot holds now (RzBeforeScriptC; 0x12 = the stock pipe); v3.69 fix 2: 0 = unknown (a New Game / load clears it; the plan or the bathroom's script fills it)
// Refined's Pistol / Torch scripts answer only while the message hook is Refined's (their texts come from it)
static void RzRefinedHookNow(void)
{
    const int live = PsMsgHookLive() && g_psReady;
    g_rzWt.hook[0x10] = (unsigned char)(live && g_psScript[0x10] != 0);
    g_rzWt.hook[0x34] = (unsigned char)(live && g_psScript[0x34] != 0);
}
// the model and texture files of a weapon's pickup made resident for this room: NULL = resident (kb = KB read now), else why not
static const char *RzLoadWeaponFiles(int item, int *kb)
{
    unsigned keys[2];
    *kb = 0;
    if (!g_enmInstalled || *(const BYTE *)0x4F4710 != 0x8B || *(const BYTE *)0x4F4750 != 0x8B) return "the file lookups are not the stock code";
    __try {
        keys[0] = ((unsigned(__cdecl *)(int))0x4F4710)(item);  // ItemGetModelFile
        keys[1] = ((unsigned(__cdecl *)(int))0x4F4750)(item);  // ItemGetTextureFile
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return "its file lookup faulted";
    }
    if ((keys[0] & 0xF000F000u) != 0xF000F000u || (keys[1] & 0xF000F000u) != 0xF000F000u) return "the item has no model file";
    __try {
        if (EnmEnsureFileKeys(keys, 2, kb)) return NULL;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return "the file loader faulted";
    }
    return g_enmFilesWhy ? g_enmFilesWhy : "the file loader refused";
}
// the keyed copies: a stock keyed record with only its script word changed (the story key, condition and functions kept), kept in
// the dll; one per (record, script). 0 = none could be made
static RzKeyedCp g_rzKcp[RZ_KCP_N];  // v3.69 fix 2 (WL-P2-001): rando_sim.h (512 entries, was 24)
static int g_rzKcpN, g_rzKcpFullSaid;
static unsigned RzKeyedCopyFor(unsigned stockRec, unsigned script, int hers)  // v3.105.0 EILEEN WPN: hers = one of her spots (no condition)
{
    int i;
    unsigned a;
    if (!script || !(script & 0x4FFFFFFFu)) return 0;
    i = RzKcpFind(g_rzKcp, g_rzKcpN, stockRec, script);
    if (i >= 0) return (unsigned)(ULONG_PTR)g_rzKcp[i].w;
    if (g_rzKcpN >= RZ_KCP_N) {  // v3.69 fix 2 (WL-P2-001): never overwritten (a room record may point at a copy); refused and said once
        if (!g_rzKcpFullSaid++)
            Log("weapon limits: the keyed record copy table is full (%d entries): further keyed spots keep their stock item", RZ_KCP_N);
        return 0;
    }
    if (stockRec < RZ_DATA_LO || stockRec >= RZ_SCRIPT_HI) return 0;
    __try {
        if (hers) RzHersCopyWords((const unsigned *)(ULONG_PTR)stockRec, script, g_rzKcp[g_rzKcpN].w);  // v3.105.0 EILEEN WPN
        else RzKeyedCopyWords((const unsigned *)(ULONG_PTR)stockRec, script, g_rzKcp[g_rzKcpN].w);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
    g_rzKcp[g_rzKcpN].stock = stockRec, g_rzKcp[g_rzKcpN].script = script;
    a = (unsigned)(ULONG_PTR)g_rzKcp[g_rzKcpN].w;
    if (!(a & 0x4FFFFFFFu)) return 0;
    ++g_wlKeyedRecs;
    return (unsigned)(ULONG_PTR)g_rzKcp[g_rzKcpN++].w;
}
// Supply Drops' share for Steel Pipe / Knife / Stun Gun / Spade: their model files resident for the room (the drop's residency
// test then passes room long); once per room load, before the room's script (RzBeforeScript)
static void RzSupplyPreload(void)
{
    static const unsigned char kItems[4] = { 0x12, 0x13, 0x32, 0x2F };
    const int stage = (int)*(volatile DWORD *)0xFD5A90;
    const unsigned long long owned = RzOwned();
    int k, kb;
    if (!RzLimitsOff() || !RzInGame() || RzWeaponsOut() || !RzModelsListed(stage)) return;
    for (k = 0; k < 4; ++k) {
        const int it = kItems[k];
        const char *why;
        if ((owned >> (it - 0x10) & 1u) || !DropWeaponWanted(it)) continue;
        why = RzLoadWeaponFiles(it, &kb);
        if (why) {
            if (LogQuota(&g_wlQuota, 300)) Log("weapon limits: %s not loaded for Supply Drops in %d:%02d: %s", RzItemName(it), stage, (int)*(volatile DWORD *)0xFD5A94, why);
        } else if (kb) {
            g_wlKbLoaded += kb;
            if (LogQuota(&g_wlQuota, 300)) Log("weapon limits: %s model loaded for Supply Drops in %d:%02d (%d KB)", RzItemName(it), stage, (int)*(volatile DWORD *)0xFD5A94, kb);
        }
    }
}
// the two story nets (rando_sim.h RzStoryNetDecide), on a gameplay tick. v3.69 fix 2 (WL-P2-002 / audit D3): RzOwnTick runs them from the 0x4EF982
// dispatcher (quicksave.inc) whatever Supply Drops does (was drops.inc DropTickC: a failed Supply Drops install or a fault switched both off), and in
// Weapon Limits Safe as well as Off (a switch Off -> Safe mid game keeps the nets; in Safe the state is unreachable, so they never fire)
#include "restart_sim.h"  // v3.69 fix 2: the game-restart watch (test\restart_sim_test.c)
static int g_qsLoading;  // quicksave.inc (a tentative definition: the same object)
static volatile LONG g_rsWorldReset;  // set by enemies.inc's world-reset hook (0x419830: New Game, the title's Load)
static RsWatch g_rsWatch;
static int g_rsGen;      // +1 at the first gameplay tick after every New Game / Load Game / Quick Load / Continue (cheats.inc re-arms its values on it)
static int g_rsFault;
static void RsWorldReset(void) { InterlockedExchange(&g_rsWorldReset, 1); }
static void RzSetStoryFlag(int n) { *(volatile BYTE *)(ULONG_PTR)(0x13D80A0u + (unsigned)n / 8u) |= (BYTE)(1u << (n & 7)); }
// what the bathroom's slot holds in this game, from the plan in hand (Room 302 first half's scan): the planned weapon when the slot is pooled
// and not taken, else its stock pipe; 0 = no plan for Room 302 yet (the bathroom's room script sets g_rzBathItem when it runs)
static int RzBathFromPlan(void)
{
    int v, i;
    if (g_rzScanStage != RZ_BATH_STAGE || !g_rzBathPlanOk) return 0;  // v3.69 fix 3: never a plan from before the last restart
    for (v = 0; v < 1 + g_rzScanHas1; ++v) {
        if (!g_rzVisitOk[v]) continue;
        for (i = 0; i < g_rzScan[v].n; ++i) {
            const RzSlot *s = &g_rzScan[v].s[i];
            if (!RzIsBathSlot(RZ_BATH_STAGE, s)) continue;
            return RzBathWeapon(s, g_rzPool[v][i], RzSlotTakenAt(RZ_BATH_STAGE, s), g_rzOut[v][i]);
        }
    }
    return 0;
}
static void RzNetsTick(int playing, int stage, int room)
{
    static unsigned s_n;
    RzNetIn n;
    const unsigned char *const f = (const unsigned char *)(ULONG_PTR)0x13D80A0u;
    int r;
    if (!playing || !g_rzOwnedOk || (++s_n & 7u) || !RzInGame()) return;
    n.gameMode = RzGameMode(), n.stage = stage, n.room = room, n.secondHalf = (*(const BYTE *)0x13D812D & 4) != 0;
    n.f5E9 = WtStoryFlag(f, 0x5E9), n.f5EB = WtStoryFlag(f, WT_FLAG_PIPE), n.f20B = WtStoryFlag(f, 0x20B), n.f21D = WtStoryFlag(f, 0x21D);
    n.bathItem = g_rzBathItem, n.owned = RzOwned();
    r = RzStoryNetDecide(&n);
    if (r & RZ_NET_PIPE) {
        RzSetStoryFlag(WT_FLAG_PIPE), ++g_wlNetPipe;
        Log("weapon limits: the bathroom's %s is already yours: story flag 0x5EB set (the hole opens as after the pipe)", RzItemName(g_rzBathItem));
    }
    if (r & RZ_NET_TORCH) {
        RzSetStoryFlag(0x21D), ++g_wlNetTorch;
        Log("weapon limits: the Torch is already yours: story flag 0x21D set (Walter's ambushes as after the Forest torch)");
    }
}
// the dispatcher tick (quicksave.inc, after Supply Drops, before the cheats): the restart watch, the bathroom's item, the two nets. Its own __try.
static void RzOwnTick(void)
{
    const int rate = *(volatile int *)0x5D5248;
    const int stage = *(volatile int *)0xFD5A90, room = *(volatile int *)0xFD5A94 & 0xFFFF;
    const int playing = *(volatile int *)0xFD5C20 == 0 && *(volatile int *)0xECB1B4 == 0 && *(volatile int *)0xFD5A74 == 0 &&
                        *(volatile int *)0xFD5AA0 == 0 && !g_qsLoading && rate >= 1 && rate <= 240 && *(void *volatile *)0xFD5BA0;
    if (g_rsFault) return;
    __try {
        if (RsStep(&g_rsWatch, *(volatile int *)0xFD5BD0, g_qsLoading || *(volatile int *)0xFD5A74 != 0, InterlockedExchange(&g_rsWorldReset, 0) != 0, playing)) {
            ++g_rsGen;
            g_rzBathItem = 0;  // v3.69 fix 2 (audit D3): the old game's bathroom weapon is not this game's
            g_rzBathPlanOk = 0;  // v3.69 fix 3 (WL-P3-001): nor its plan: unknown until the next scan or the bathroom's script
            LogV("restart: a New Game / load / quick load / continue: generation %d (the bathroom's weapon is re-read; value cheats are written again)", g_rsGen);
        }
        if (playing && !g_rzBathItem) g_rzBathItem = RzBathFromPlan();
        RzNetsTick(playing, stage, room);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_rsFault = 1;
        Log("restart watch / story nets: faulted (code %08lX): off for this session", (unsigned long)GetExceptionCode());
    }
}
static void RzLimitsSessionLine(void)
{
    char h[300];
    int i, o = 0;
    if (!RzLimitsOff() && !g_wlRefused && !g_wlNetPipe && !g_wlNetTorch) return;  // (fix 2: the nets also run in Safe; the line shows when one fired)
    h[0] = 0;
    for (i = 0x10; i < RZ_ITEM_N; ++i)
        if (g_wlForced[i] && o < (int)sizeof h - 40) o += sprintf_s(h + o, sizeof h - o, "%s%s %d", o ? ", " : "", RzItemName(i), g_wlForced[i]);
    Log("weapon limits: session: Weapon Limits %s; forced placements by weapon: %s; refused %d; keyed record copies %d; model files loaded %d KB; "
        "nets: bathroom pipe %d, Torch %d", RzLimitsOff() ? "Off" : "Safe", o ? h : "none", g_wlRefused, g_wlKeyedRecs, g_wlKbLoaded,
        g_wlNetPipe, g_wlNetTorch);
}
// ---------------------------------------------------------------- the room load (enemies.inc EnmWrap)
// v3.48 fix1 RZ-002: the words of this run go into its own level d of the patch stack
static int RzAddPatch(int d, unsigned va, unsigned stock, unsigned now)  // 1 = written
{
    return RzStackAdd(&g_rzStack, d, (unsigned *)(ULONG_PTR)va, stock, now);
}
// v3.65 RZ365B: the session's Item Types histogram (RzSessionLine): per entry the pooled slots it was drawn for at room
// loads and the sum of the room's shares at each such slot (their mean = what the weights asked for)
static unsigned g_rzHistDrawn[WT_N_ITEMS], g_rzHistSlots, g_rzHistLegacy, g_rzHistEmpty;
static unsigned long long g_rzHistShare[WT_N_ITEMS];
static volatile LONG g_rzQuotaW;
// v3.65 RZ365B: one room's Item Types line: the draw, the reroll key, how many entries are eligible, why the others that are
// on are out (Same World, owned, One Weapon, never placeable; "fit" = eligible weapons no pooled slot of this room can take),
// the top 5 shares
static void RzItemsRoomLine(int stage, int room, unsigned rk, int mode, const unsigned *e, const int *fitAny)
{
    unsigned all[WT_N_MAX];
    unsigned char why[WT_N_MAX], picked[WT_N_ITEMS];
    WtMask E;
    char t[160], f[16];
    int i, o = 0, on = 0, nWorld = 0, nOwned = 0, nOne = 0, nNever = 0, nFit = 0, ti[5], nt = 0;
    const unsigned long long owned = RzOwned();
    memset(picked, 0, sizeof picked);
    RzItemMaskWhyL(&E, why, 1, mode == RZP_WORLD && g_rzScanMask != 0, g_rzScanMask, owned, RzWeaponsOut(), RzPipeOk(), RzLimitsOff(), PsHookBitsL(RzLimitsOff()));  // v3.67 WP367  // v3.69 P4
    WtGetEffective(WT_ITEMS, WT_ALL(WT_N_ITEMS), all);  // the user's set (every entry eligible): which are on
    for (i = 0; i < WT_N_ITEMS; ++i) {
        if (!all[i]) continue;
        nWorld += why[i] == WTW_WORLD, nOwned += why[i] == WTW_OWNED, nOne += why[i] == WTW_ONE_WEAPON;
        nNever += why[i] == WTW_NEVER_LOOSE || why[i] == WTW_NO_TEXT || why[i] == WTW_PIPE;  // v3.67 WP367: + no text, the pipe guard
    }
    for (i = 0; e && i < WT_N_ITEMS; ++i) {
        if (!e[i]) continue;
        ++on;
        if ((kWtItems[i].flags & WTF_WEAPON) && !fitAny[i]) ++nFit;
    }
    for (nt = 0; e && nt < 5; ++nt) {  // the top 5, largest first (ties: the lower entry)
        int b = -1;
        for (i = 0; i < WT_N_ITEMS; ++i)
            if (e[i] && !picked[i] && (b < 0 || e[i] > e[b])) b = i;
        if (b < 0) break;
        picked[b] = 1, ti[nt] = b;
    }
    t[0] = 0;
    for (i = 0; i < nt; ++i) {
        WtFormatShown((int)((e[ti[i]] + 5u) / 10u), f, sizeof f);
        o += sprintf_s(t + o, sizeof t - o, "%s%s %s", i ? ", " : "", kWtItems[ti[i]].key, f);
    }
    Log("randomizer: item types: room %d:%d (#%u): %s, weights K %08X%s, eligible %d, excluded world %d / owned %d / fit %d / "
        "One Weapon %d / never placeable %d; top: %s", stage, room, rk, g_rzLegacyNow ? "legacy (v3.64's draw)" : "weighted",
        RzRoomK(RzRerollNow() == RZR_ROOM, stage, room), (g_rzPlanFlags & WTP_REROLLED) ? " rerolled" : "", on, nWorld, nOwned,
        nFit, nOne, nNever, nt ? t : "none (every pooled slot keeps its item)");
}
static void RzBeforeScriptC(int room, int d)
{
    const int stage = (int)*(volatile DWORD *)0xFD5A90;
    unsigned start, rk = 0, ebuf[WT_N_ITEMS];
    const unsigned *e;
    int visit, i, mode, pooled = 0, changed = 0, other = 0, weapons = 0, oneChoice = 0, spotsKept = 0, packs = 0, fitAny[WT_N_ITEMS];
    char list[900];
    int o = 0;
    // v3.65 FIX1: RzNewGameSeed moved to RzBeforeScript's top (it also runs when the items faulted or the build is nested)
    mode = RzStageMode(stage, RzGetItems(), RzIncludeRoomNow());  // v3.65 RZ365B: Room 302 by Include Room
    ++g_rzLoads;
    if (!g_rzFirstSaid++)
        Log("randomizer: the first room load through 004F0AF8 (stage %d room %d): Items %s", stage, room, RzModeName(mode));
    RzhRoom(mode > RZI_OFF && mode < RZI_N && stage >= 0 && stage < RZ_STAGES && RzModelsListed(stage), &g_rzhNow);  // v3.105.0 EILEEN WPN
    if (stage < 0 || stage >= RZ_STAGES || room <= 0 || room >= RZ_ROOMS) return;
    rk = WvRoomCount(stage, room);  // v3.56 RI356: worldvisit.inc counted this room load (EnmWrap, first): never a load
    if (mode <= RZI_OFF || mode >= RZI_N) return;
    RzPlanNow(stage, mode);
    start = ((const DWORD *)0x10A0A78)[room];
    visit = RzVisitOfRoom(&g_rzScan[0], g_rzScanHas1 ? &g_rzScan[1] : NULL, room, start);
    if (visit < 0) {
        if (start && LogQuota(&g_rzQuotaAnom, 20))
            LogAnomaly("randomizer", "room %d:%d: its script (%08X) is in neither half's scan: its pickups are left alone",
                       stage, room, start);
        return;
    }
    if (!g_rzVisitOk[visit]) return;
    if (!RzModelsListed(stage)) {
        // v3.58 MN358: by design (a story interlude such as stage 11 loads no pickup models: nothing to draw a new item with),
        // so a plain line, once per stage a session (was an ANOMALY once per stage and half; tools\logcheck.py reads both)
        if (!g_rzNoModelsSaid[stage]++)
            Log("randomizer: stage %d: item_model.bin / wp_model.bin are not both in the world's file list: its pickups are "
                "left alone (by design: this stage loads no pickup models)", stage);
        return;
    }
    e = RzSharesOfRoom(stage, room, ebuf);  // v3.65 RZ365B: the shares this room drew with (logs, histogram)
    memset(fitAny, 0, sizeof fitAny);
    list[0] = 0;
    for (i = 0; i < g_rzScan[visit].n; ++i) {
        const RzSlot *s = &g_rzScan[visit].s[i];
        int now = g_rzOut[visit][i];
        int k;
        unsigned keyedRec = 0;  // v3.69 P4: the copy of a keyed slot's record
        if (s->room != room) continue;
        if (RzIsBathSlot(stage, s)) g_rzBathItem = 0x12;  // (fix 2: set again below from what the slot really holds)
        if (!g_rzPool[visit][i]) {  // v3.65 RZ365B: kept out of the pool (counted for the room's lines)
            if (s->held & RZ_HELD_ITEM) ++packs;  // v3.110.0 EDITOR E1
            else if (RzOneChoiceSlot(RzGameMode(), stage, s)) ++oneChoice;
            else if (s->kind == RZK_WEAPON && RzWeaponsOut()) ++spotsKept;
            continue;
        }
        ++pooled;
        if (RzLimitsOff() && now != s->item && RzIsHenryWeapon(now) && !RzSlotTakenAt(stage, s)) {  // v3.69 P4: Weapon Limits Off
            int kb = 0;
            const char *why = g_rzWt.m57[now] ? NULL : RzLoadWeaponFiles(now, &kb);
            if (!why && s->kind == RZK_KEYED && !(keyedRec = RzKeyedCopyFor(s->rec, g_rzRec[visit][i], 0))) why = "no record copy could be made";
            if (why) {  // refused: the slot keeps its stock item and record
                ++g_wlRefused;
                if (LogQuota(&g_wlQuota, 300))
                    Log("weapon limits: %s not placed in %d:%02d bit %d: %s", RzItemName(now), stage, room, s->taken, why);
                now = g_rzOut[visit][i] = s->item, g_rzRec[visit][i] = s->kind == RZK_KEYED ? 0 : s->rec;
                keyedRec = 0;
            } else {
                ++g_wlForced[now], g_wlKbLoaded += kb;
                if (LogQuota(&g_wlQuota, 300)) {
                    char how[64];
                    if (g_rzWt.m57[now]) how[0] = 0;
                    else if (kb) sprintf_s(how, sizeof how, ", model loaded (%d KB)", kb);
                    else sprintf_s(how, sizeof how, ", model resident");
                    Log("weapon limits: %s at %d:%02d bit %d (stock %s): %s%s", RzItemName(now), stage, room, s->taken, RzItemName(s->item),
                        s->kind == RZK_KEYED ? "keyed spot, record copy keeps its story key" : s->kind == RZK_WEAPON ? "weapon spot" : "plain spot", how);
                }
            }
        }
        if (s->kind == RZK_HERS && g_rzRec[visit][i] && !RzSlotTakenAt(stage, s) &&  // v3.105.0 EILEEN WPN: one of her spots: its record copy
            !(keyedRec = RzKeyedCopyFor(s->rec, g_rzRec[visit][i], 1))) {
            ++g_rzhRefused;
            if (LogQuota(&g_rzhQuota, 200)) Log("eileen's weapons: %d:%02d bit %d keeps %s: no record copy could be made", stage, room, s->taken, RzItemName(s->item));
            now = g_rzOut[visit][i] = s->item, g_rzRec[visit][i] = 0;
        }
        if (WtIsHers(now) && (s->kind != RZK_HERS || keyedRec) && !RzSlotTakenAt(stage, s)) {  // v3.105.0 EILEEN WPN: (the model is resident: RzhRoom)
            ++g_rzhPlaced[now - 0x80];
            if (LogQuota(&g_rzhQuota, 200)) Log("eileen's weapons: %s lies at %d:%02d bit %d (stock %s)", RzItemName(now), stage, room, s->taken, RzItemName(s->item));
        }
        // v3.69 fix 2 (audit D1): a keyed slot without a record copy keeps its stock item and record (a plan word that is no weapon, or a refused
        // copy); it is "kept", not another mod's word (no false ANOMALY), and the bathroom's item below is the stock pipe
        if (s->kind == RZK_KEYED && now != s->item && !keyedRec) now = g_rzOut[visit][i] = s->item, g_rzRec[visit][i] = 0;
        if (RzIsBathSlot(stage, s) && !RzSlotTakenAt(stage, s)) g_rzBathItem = now;
        weapons += RzIsHenryWeapon(now) || WtIsHers(now);  // v3.105.0 EILEEN WPN
        for (k = 0; k < WT_N_ITEMS; ++k)  // v3.65 RZ365B: the eligible weapons some pooled slot here can take ("fit")
            fitAny[k] |= (kWtItems[k].flags & WTF_WEAPON) && g_rzWtOn &&
                         (RzWeaponFits(&g_rzWt, kWtItems[k].item, s->kind == RZK_HERS ? 3 : s->kind == RZK_WEAPON) || RzhFits(&g_rzWt, kWtItems[k].item, s->kind));  // v3.105.0
        if (!RzSlotTakenAt(stage, s)) {  // v3.65 RZ365B: the histogram (a taken slot draws nothing)
            ++g_rzHistSlots;
            g_rzHistLegacy += g_rzLegacyNow;
            if ((k = WtItemIndex(now)) >= 0 && (g_rzLegacyNow || now != s->item || (e && e[k]))) ++g_rzHistDrawn[k];
            else ++g_rzHistEmpty;
            for (k = 0; e && k < WT_N_ITEMS; ++k) g_rzHistShare[k] += e[k];
        }
        if (now != s->item || keyedRec) {  // v3.105.0 EILEEN WPN: (hers back at her own spot: the record copy alone changes)
            const int n0 = d >= 0 && d < RZ_DEPTH ? g_rzStack.n[d] : 0;
            // a weapon spot: its record word first (the item word only with it), so a pickup never offers one thing and
            // shows another; a plain spot has no record word (its item's default script follows the item word)
            if (s->kind == RZK_WEAPON && g_rzRec[visit][i] != s->rec && !RzAddPatch(d, s->recVa, s->rec, g_rzRec[visit][i])) {
                ++other;
            } else if ((s->kind == RZK_KEYED || s->kind == RZK_HERS) && !RzAddPatch(d, s->recVa, s->rec, keyedRec)) {  // v3.69 P4 (fix 2: keyedRec is set here)
                ++other;
                if (RzIsBathSlot(stage, s) && !RzSlotTakenAt(stage, s)) g_rzBathItem = s->item;  // v3.69 fix 2: the slot kept its stock pipe
            } else if (!RzAddPatch(d, s->va, s->item, (unsigned)now)) {
                RzStackTrim(&g_rzStack, d, n0);  // (the record word back too)
                ++other;
                if (RzIsBathSlot(stage, s) && !RzSlotTakenAt(stage, s)) g_rzBathItem = s->item;  // v3.69 fix 2: the slot kept its stock pipe
            } else {
                ++changed;
            }
        }
        if (o < (int)sizeof list - 110) {
            char f[16];
            const int k2 = WtItemIndex(now);
            f[0] = 0;
            if (e && k2 >= 0 && !g_rzLegacyNow) WtFormatShown((int)((e[k2] + 5u) / 10u), f, sizeof f);  // the drawn entry's share
            o += sprintf_s(list + o, sizeof list - o, "%sbit %d %s%s%s%s%s%s", o ? "; " : "", s->taken, RzItemName(s->item),
                           now != s->item ? " -> " : " (kept)", now != s->item ? RzItemName(now) : "", f[0] ? " (" : "", f,
                           f[0] ? ")" : "");
        }
    }
    // v3.65 RZ365B: the slots of this room kept out of the pool (game mode 1's Subway row; weapon spots in One Weapon)
    if (oneChoice && LogQuota(&g_rzQuotaW, 4000))
        Log("randomizer: room %d:%d (#%u): game mode %d: the Subway's one-choice row kept out of the pool (%d pickup(s) keep "
            "their items)", stage, room, rk, RzGameMode(), oneChoice);  // v3.65 FIX1 R1: mode 1 / 2
    if (spotsKept && LogQuota(&g_rzQuotaW, 4000))
        Log("randomizer: room %d:%d (#%u): %d weapon spot(s) kept stock (One Weapon: OneWeaponWeapons Off)", stage, room, rk,
            spotsKept);
    if (packs && LogQuota(&g_rzQuotaW, 4000))  // v3.110.0 EDITOR E1
        Log("randomizer: room %d:%d (#%u): %d pickup(s) hold what a pack chose: kept out of the pool", stage, room, rk, packs);
    if (!pooled) return;
    ++g_rzRoomsPooled;
    g_rzChanged += changed;
    g_rzWeapons += weapons;
    g_rzLeft += other;
    if (LogQuota(&g_rzQuotaRoom, 4000))
        Log("randomizer: room %d:%d (visit %d, #%u): %d of %d pickup(s) changed, %d weapon(s) (Items %s)%s", stage, room, visit, rk,
            changed, pooled, weapons, RzModeName(mode), other ? "; some words were not the stock value: left as found" : "");
    if (LogQuota(&g_rzQuotaW, 4000)) RzItemsRoomLine(stage, room, rk, mode, e, fitAny);  // v3.65 RZ365B
    if (other && LogQuota(&g_rzQuotaAnom, 20))
        LogAnomaly("randomizer", "room %d:%d: %d pickup word(s) did not hold the stock value (another mod?): left as found", stage,
                   room, other);
    LogV("randomizer: room %d:%d: %s", stage, room, list);
}
// v3.48 fix1 RZ-002: RzBeforeScript returns this run's level; enemies.inc EnmWrap runs the stock runner in a __try and
// RzAfterScript(level) in its __finally, so the words go back even when the runner's fault is handled further out, and a
// run inside a run (a room built during another room's build) keeps the outer run's list (its own level)
static int __cdecl RzBeforeScript(int room)
{
    const int d = RzStackPush(&g_rzStack);
    // v3.65 FIX1 (MERGE_NOTES' edge case): a New Game's first room load rolls its seed before every early return below (the
    // item randomizer faulted, g_rzFail, or a build nested past RZ_DEPTH), so the monsters' plan (RmBeforeScript) and the
    // later rooms never draw from the old game's seed. Once a room load (RzNewGameDue); a fault here changes nothing else.
    __try {
        RzNewGameSeed();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        LogAnomaly("randomizer", "the New Game seed faulted (code %08lX): the seed in force stays", GetExceptionCode());
    }
    __try {
        RzSupplyPreload();  // v3.69 P4: Weapon Limits Off: the four weapons' model files for Supply Drops
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        LogAnomaly("randomizer", "the Supply pre-load of Weapon Limits faulted (code %08lX)", GetExceptionCode());
    }
    if (d >= RZ_DEPTH) {
        if (LogQuota(&g_rzQuotaAnom, 20))
            LogAnomaly("randomizer", "room %d: a room build %d deep inside other room builds: nothing randomized in it", room, d + 1);
        RmBeforeScript(room);  // v3.49 RZ349: (its level too: RmAfterScript pops it; nothing written that deep)
        return d;
    }
    if (d > 0 && LogQuota(&g_rzQuotaAnom, 20))
        LogAnomaly("randomizer", "room %d: a room build inside another room build (level %d): its own word list", room, d + 1);
    if (g_rzFail) {
        RmBeforeScript(room);  // v3.49 RZ349: the monsters' words (rzmon.inc: their own list, their own fault flag)
        return d;
    }
    __try {
        RzBeforeScriptC(room, d);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        int left = 0;
        __try {
            left = RzStackTrim(&g_rzStack, d, 0);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        g_rzFail = 1;
        LogAnomaly("randomizer", "faulted at a room load (code %08lX; %d word(s) not restored): off for this session",
                   GetExceptionCode(), left);
    }
    RmBeforeScript(room);  // v3.49 RZ349: after the Items (the room's visit count is counted there)
    RzlGhostsBefore(room, d);  // v3.49 RZ349L: Ghosts Spots (rzlooks.inc; its own __try, this run's level d)
    return d;
}
static void __cdecl RzAfterScript(int d)
{
    int other = 0;
    RmAfterScript();  // v3.49 RZ349: the monsters' words of this run first (pushed last)
    __try {
        other = RzStackPop(&g_rzStack, d);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_rzStack.depth = d < 0 ? 0 : d;
        g_rzFail = 1;
        LogAnomaly("randomizer", "faulted restoring the pickup words (code %08lX): off for this session", GetExceptionCode());
    }
    if (other && LogQuota(&g_rzQuotaAnom, 20))
        LogAnomaly("randomizer", "%d pickup word(s) changed while the room was built (another writer): left as found", other);
}

// ---------------------------------------------------------------- start and end
static void RzInit(void)  // gameplay.inc GameplayInstall (before the Options tables)
{
    static const BYTE kObtained[26] = { 0x8B, 0x4C, 0x24, 0x04, 0x33, 0xC0, 0x85, 0xC9, 0x7E, 0x0F, 0x81, 0xF9, 0x88, 0x00, 0x00,
                                        0x00, 0x7D, 0x07, 0x0F, 0xB6, 0x81, 0xF8, 0x7F, 0x3D, 0x01, 0xC3 };  // ItemIsObtained 0x4F69C0
    static const BYTE kTakenBits[6] = { 0xB8, 0x18, 0x86, 0x07, 0x01, 0xC3 };  // v3.48 fix1 RZ-001: PickupTakenGetBits 0x4F3B90
    int stage, v, total = 0, wtotal = 0, scripts = 0, wn = 0, i;
    unsigned seen[RZ_STAGES * 2];
    RzTexts();
    RzReadIni();
    __try {
        RzWeaponsInit(RzWindow(), &g_rzWt);
        RzWeaponsSetHook(&g_rzWt, g_psReady ? g_psScript : NULL);  // v3.67 WP367: the hook's answers (pickscript.inc): plain spots take them
        for (stage = 0; stage < RZ_STAGES; ++stage)
            for (v = 0; v < 2; ++v) {
                const unsigned p = RzScript(stage, v);
                int k, dup = 0, m;
                for (k = 0; k < scripts; ++k) dup |= seen[k] == p;
                if (dup) continue;
                seen[scripts++] = p;
                RzScanScript(RzWindow(), p, &g_rzScan[0]);
                total += g_rzScan[0].nPlain;
                wtotal += g_rzScan[0].nWeapon;
                m = RzStockMatch(stage, v, p, &g_rzScan[0]);
                if (m == 0 || (m < 0 && (g_rzScan[0].n || g_rzScan[0].bad))) ++g_rzSelfBad;
                RzWeaponsAdd(&g_rzWt, &g_rzScan[0]);
            }
        g_rzSelfN = total, g_rzSelfW = wtotal;
        g_rzWtOn = 1;
        g_rzOwnedOk = !memcmp((const void *)0x4F69C0, kObtained, sizeof kObtained);
        g_rzTakenOk = !memcmp((const void *)0x4F3B90, kTakenBits, sizeof kTakenBits);  // v3.48 fix1 RZ-001
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_rzSelfN = -1;
        g_rzFail = 1;
        g_rzWtOn = 0;
    }
    for (i = 0x10; i <= 0x35; ++i) wn += g_rzWtOn && (RzWeaponFits(&g_rzWt, i, 0) || RzWeaponFits(&g_rzWt, i, 1));
    g_rzScanStage = -1;  // (the scans above were only the check)
    Log("weapon limits: %s%s", RzLimitsOff() ? "Off (testing): Pistol / Torch Refined scripts " : "Safe (the default: only the weapons proven to work)",
        RzLimitsOff() ? (g_psRefined && g_psReady ? "in, model loading for Steel Pipe / Knife / Stun Gun / Spade, keyed spots pooled, nets for 0x5EB / 0x21D" : "OUT (the hook or the shape check failed: no Pistol / Torch), model loading for Steel Pipe / Knife / Stun Gun / Spade, keyed spots pooled, nets for 0x5EB / 0x21D") : "");
    // v3.65 RZ365R: Items Off / Same World / All Worlds, IncludeRoom, Reroll + Off, OneWeaponWeapons (Specials retired);
    // the hidden keys on a line of their own (tools\logcheck.py RZ_IN365, RZ_HIDDEN)
    Log("randomizer: [Randomizer] Items %s, IncludeRoom %s, Reroll %s, OneWeaponWeapons %s, Seed %lu; self-check: %d plain "
        "pickup(s) and %d weapon spot(s) in %d script(s) (stock %d / %d)%s; %d weapons may move%s; applied at each room load "
        "through 004F0AF8 (patch-and-restore of the item and record words, no exe patch)",
        kRzItemsName[RzItemsMode()], kRzKeepName[RzIncludeRoom()], kRzRerollName[RzRerollNow()], kRzKeepName[g_rzOneWpn ? 1 : 0],
        (unsigned long)(unsigned)g_rzSeed, g_rzSelfN, g_rzSelfW, scripts, RZ_STOCK_TOTAL, RZ_STOCK_WEAPON,
        g_rzFail ? ": the scan FAULTED, the Randomizer is off" :
        g_rzSelfBad ? ": some scripts are not the stock ones (their pickups are left alone)" : ": the stock scripts", wn,
        g_rzOwnedOk ? "" : " (ItemIsObtained 004F69C0 is not the stock code: Random may draw weapons you own; they do not show)");
    Log("randomizer: hidden keys: RerollSpread %u, WeaponSpotShare %d, Trace %d, NewGameSeed %d (a New Game %s); the game "
        "mode is read in a game only (0x13D1AA0 while 0x1236D4C is 6; One Weapon games keep weapons out while "
        "OneWeaponWeapons is Off); SeedPinned %d (%s)", g_rzSpread, g_rzSpotShare, g_rzTrace, g_rzNgSeed,
        g_rzNgSeed ? "rolls a fresh seed at its first room load; a load never does" : "keeps the seed",  // v3.65 RZ365R
        (int)g_rzSeedPin, g_rzSeedPin ? "a load keeps the seed in force until a New Game" : "a load brings back the save's seed");  // v3.75 R1
    RmInit();  // v3.49 RZ349: the Monsters' texts, self-check and save filter
}
static void RzSessionLine(void)  // loghealth.inc LhSessionEndC (the session summary)
{
    RzLimitsSessionLine();  // v3.69 P4
    RzhSessionLine();  // v3.105.0 EILEEN WPN
    char h[900], a[16], b[16];
    unsigned long long sum = 0;
    unsigned char picked[WT_N_ITEMS];
    int i, n, o = 0;
    WvSessionLine();  // v3.56 RI356: the world-visit rule's counts
    PsSessionLine();  // v3.67 WP367: the pickup-script hook's answers
    // v3.65 RZ365B: Include Room and Reroll Off / By World / By Room (no Specials, no Room 302 Items)
    Log("randomizer: session: Items %s (seed %lu, Include Room %s, Reroll %s): %d room load(s), %d with pickups in the pool, "
        "%d pickup(s) changed, %d weapon(s) placed, %d plan(s), %d word(s) left as found%s", RzModeName(RzGetItems()),
        (unsigned long)(unsigned)g_rzSeed, RzIncludeRoomNow() ? "On" : "Off", RzRerollName(RzRerollNow()), g_rzLoads,
        g_rzRoomsPooled, g_rzChanged, g_rzWeapons, g_rzPlans, g_rzLeft, g_rzFail ? "; FAULTED (off)" :
        !g_enmInstalled ? "; no room-load hook (off)" : "");
    // v3.65 RZ365B: Item Types drawn vs the mean share the weights asked for, the 10 most drawn / asked entries
    memset(picked, 0, sizeof picked);
    h[0] = 0;
    for (n = 0; n < 10; ++n) {
        int best = -1;
        for (i = 0; i < WT_N_ITEMS; ++i)
            if (!picked[i] && (g_rzHistDrawn[i] || g_rzHistShare[i]) &&
                (best < 0 || g_rzHistDrawn[i] > g_rzHistDrawn[best] ||
                 (g_rzHistDrawn[i] == g_rzHistDrawn[best] && g_rzHistShare[i] > g_rzHistShare[best])))
                best = i;
        if (best < 0) break;
        picked[best] = 1;
        WtFormatShown(g_rzHistSlots ? (int)((g_rzHistDrawn[best] * 1000ull + g_rzHistSlots / 2) / g_rzHistSlots) : 0, a, sizeof a);
        WtFormatShown(g_rzHistSlots ? (int)((g_rzHistShare[best] / 10ull + g_rzHistSlots / 2) / g_rzHistSlots) : 0, b, sizeof b);
        o += sprintf_s(h + o, sizeof h - o, "%s%s %u (%s, asked %s)", n ? ", " : "", kWtItems[best].key, g_rzHistDrawn[best], a, b);
    }
    for (i = 0; i < WT_N_ITEMS; ++i) sum += g_rzHistDrawn[i];
    if (g_rzHistSlots)
        Log("randomizer: item types session: %u slot(s) at room loads (%u by the legacy draw), %llu drawn, %u kept their item "
            "(nothing eligible); drawn vs asked: %s", g_rzHistSlots, g_rzHistLegacy, sum, g_rzHistEmpty, h[0] ? h : "none");
    WtSessionLine();  // v3.65 MERGE: the weight lists' session lines (wtstore.inc; W-R's notes 4)
    RmSessionLine();  // v3.49 RZ349
    RzlSessionLine();  // v3.49 RZ349L
}
