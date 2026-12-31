// v3.49 RZ349: the Randomizer's Monsters, the pure part (no game memory): the [Randomizer] Monsters texts, the source /
// target rules, the room-script scan of the enemy placements (0x52C4C0 / 0x52CA00 / 0x52C530's rules over a window of
// memory, as rando_sim.h does for the pickups), the stock table, the per-enemy roll, the bone estimate, the record rule,
// the descriptor transform, the save filter and a word stack for patch-and-restore. src/rzmon.inc runs it on the game's
// .data; test/rzmon_sim_test.c runs it on the stock exe (SH4Decomp orig/sh4.exe) and on made-up scripts.
// Plan: staging/v349_feedback/w3_monsters/PLAN.md; research: staging/research_randomizer/REPORT.md sections 1, 2, 6, 7.
// v3.50 RM350 (staging/v350_feedback/w2_monsters/PLAN.md): the game's own records of stock monsters are adopted (a save-based
// game rolls), All Worlds, the reasons counted.
// v3.51 SN351 (staging/v351_feedback/w4_sniffers/PLAN.md; the user's v3.50 QA item 4: "the first sniffers I encounter do not
// randomize"): the Subway's first Sniffer Dogs (room 2:2, spawn mode 7 / 6 / 6: hidden and asleep until story flag 0x130, set
// by the room's cut-scene event 00A) were no source; they are now (RmEventDogMode), rolled only once that flag is set (their
// events are over: no event reads them then), else kept as placed (RMW_EVENT). A roll that gives the placement's own type
// rolls once more while another type is in the pool (RmPlanIn.rollAgain; hidden [Randomizer] MonsterRollAgain=0: v3.50).
//
// Facts (checked against the stock exe by tools/rzmon_scan.py and the native test, 2026-11-25):
// - An enemy placement is a kind-2 object of a room script. Its type is command 7's argument (the type index: 0x52C530
//   case 7 takes the 4 functions update / create / destroy / late from the row 0x615348 + 16 * type through 0x470050);
//   command 6 names a row directly (no source uses it). Its mode word ObjInfo +0x14 (desc+0x24; commands 0x0B / 0x0D /
//   0x24, or 0x0A arg 0): bits 0-3 the spawn mode (3 / 6 / 7 / 8 = events and bosses), bits 4-7 the body's turn
//   (0x45DBC0: 0x20..0x60 = on a wall or a ceiling; 0 / 0x10 upright), bits 8-11 the variant (0x45B520), bits 12-15 the
//   type's own (0x45B550: the Tremer's room box for its clamp 0x488DE0, 0 = no clamp; the Gum Head's carried item, a golf
//   club, EnemyGumHeadCreate 0x49A3D0). Position: command 8 (desc+0x14). Id override +0x1C (0x0F / 0x29 / 0x0A arg 2),
//   kill index +0x20 (0x10 / 0x2A), story flags +0x44 / +0x48 (0x19 / 0x26), difficulty mask +0x18 (0x0C / 0x0E: 0x1F).
// - 783 kind-2 placements in the 14 scripts that hold any; 235 sources (RmIsSource): Whitestool 02 v0 x100, Hummer 03
//   v0 x22, Gum Head 07 v0 x14 / v1 x4, Twin Victim 08 v0 x19 / v1 x5, Tremer 09 v0 x12 / v1 x8 / v2 x3, Sniffer Dog 0A
//   v0 x29 / v1 x19; at most 20 in one room. Not sources: other types (224), on a wall or ceiling (192), event spawn
//   modes (39), variants past the type's stat rows (37: Hummer v2 / v3, Whitestool v1, Twin Victim v2), id overrides
//   (28), story flags (23), Gum Heads with an item (5).
//   v3.51 SN351: + the 3 event dogs of Subway room 2:2 (0A v0, modes 7 / 6 / 6, kill indexes 2 / 3 / 4): 238 sources, 36
//   event spawn modes left (Water Prison room 0x23's 15 Whitestools in mode 7, Building room 0x12's 5 Gum Heads in mode 6,
//   stage 6's 8 dogs in mode 3 in rooms 1 / 0x18 (no kill index: a retyped Tremer or Twin Victim would share kill bit 0),
//   stage 7 room 4's 8 Hummers in mode 1 (a forbid flag)).
// - The event dogs (decomp en_48bdb0.c, checked in the stock exe): SnifferDogTask 0x492C00 does nothing while the whole
//   mode word is 6 or 7 and story byte 0x13D80C6 bit 0 (flag 0x130) is clear (`test byte [13D80C6h], 1` at 0x492C5D);
//   SnifferDogCreate 0x48E690 gives mode 3 / 7 AI 0x11 (lies at a body), mode 6 AI 0x15 (waits). Flag 0x130 is set by room
//   2:2's cut-scene event 00A (KB 208); its events 00A / 04A run only while it is clear, and no event reads the dogs then.
//   No other path makes a Sniffer Dog: the room-script runner 0x52CA00 has one caller (the room load 0x4F0AF8, Refined's
//   EnmWrap); the other enemy creates (EnemySpawnObject 0x4623A0: objects 0x13..0x17, the mm, the Hummer nest, the wall
//   boss parts, ghost placeholders) make no dog.
// - gEnemyVariantCounts 0x5B8BA0: 02:1 03:1 07:2 08:2 09:1 0A:2 (the stat rows; the Tremer's variants 1 / 2 are sizes
//   of its one model and share row 0).
// - The game's enemy records (gEnemyManager 0xFCF010: kill bits 0x80 bytes, then 64 records x 0x50 at 0xFCF090; the
//   save copies 0x1B90 bytes from 0xFCF010 at 0x465468): +0x20 id, +0x24 type (short), +0x26 state (short, 0 = free),
//   +0x33 variant, +0x36 stage, +0x37 room. A record is written when a monster's room is left (its destroy) and read by
//   the next create of that id (the spawn gate's 4 = the type's restore): so a retyped monster's record holds its new
//   type, and the placement must be made as that type again while the record lives (RmPlanRoom's record rule).
// v3.58 RZ358 (staging/v358_feedback/w3_rando/PLAN.md; the user's v3.57 QA: "Randomizer Reroll ignores Enemies Return
// setting and forces killed enemies to always respawn on room change when set to By Room"): a reroll redraws WHAT stands
// where, never WHETHER the dead are back. A placement whose body lies in its room (its record, state 0x0B) keeps the
// type it died as (RMW_DEAD: no roll, no drop: before v3.58 a reroll to another type deleted the body record and the
// monster stood again); one whose kill bit is set stays as placed (RMW_KILLED: the gate never makes it). Enemies Return
// alone brings them back (enemies.inc, before the plan). The slot keeps its kill index (commands 0x10 / 0x2A), and a
// save keeps a randomized body dead as a kill bit (RmSaveKeepDead). Extra Enemies' copies draw their own types
// (RmCopyDraw, rzmon.inc RmCopyPlan).
// v3.65 RZ365C (staging/v365_rando/DESIGN.md sections 2 and 4, AUDIT_STORY_GHOSTS.md; W-C): Enemy Types. 21 targets (v3.64's
// 15 + the Wheelchair 06 v0, Cynthia 0C v0, Jasper 0D v0, Andrew 0E, Richard 0F, Walter 10 v0, appended as bits 15..20 so
// every v3.64 bit and draw stays); each weight entry is one target (weights_sim.h kWtEnemies, WtEnemyQ). The draw is
// RmDrawTarget: the legacy draw (v3.64's RmNthBit(pool, key % cnt) over the pool minus the zero shares) when the stored
// shares are L_enemy or all-on-equal without a reroll's scale (WtLegacyEnemies), else WtPick over the shares q. The six new
// targets pass RmGuardAllowed (G-N1..G-N6, G-CY, G-AN, G-RI, G-W, G-WH: fail closed), at most one each a room load, never
// as a copy; Walter only where the room has a nav file (RmNavRoom).
#ifndef RZMON_SIM_H
#define RZMON_SIM_H
#include <stdio.h>  // v3.75 R2: _snprintf_s (RmLeftSay)
#include "rando_sim.h"
#include "enemies_sim.h"
#include "weights_sim.h"  // v3.65 RZ365C: WtPick, WtEnemyQ, kWtEnemies (the entry -> target map), kWtLEnemy
#include "stockhash_sim.h"  // v3.65 FIX1 W-C-002: RmNavRoom's length + MD5 check

// ---------------------------------------------------------------- the setting
enum { RMM_OFF, RMM_ROOM, RMM_WORLD, RMM_ALL, RMM_N };  // v3.50 RM350: + RMM_ALL (All Worlds)
// the host's default (the user's answers, 2026-11-25: a mix per enemy, any strength): This World
// v3.56 RE356: the row is Enemies, Off / Same World / All Worlds (the user's v3.55 improvement 14: "This Room" goes). RMM_ROOM
// stays only inside the planner (its tests); no row value and no ini text reaches it: an old "This Room" reads as Same World.
#define RM_MON_DEFAULT RMM_OFF  // v3.79 E1: Off for a new install (was Same World)
static const char *const kRmMonName[RMM_N] = { "Off", "This Room", "Same World", "All Worlds" };  // v3.50 RM350: + All Worlds  // v3.56 RE356: This World -> Same World
#define RM_ROW_N 3  // v3.56 RE356: the row's values: Off / Same World / All Worlds
static const int kRmRowMode[RM_ROW_N] = { RMM_OFF, RMM_WORLD, RMM_ALL };
static int RmRowOfMode(int mode) { return mode == RMM_ALL ? 2 : mode == RMM_ROOM || mode == RMM_WORLD ? 1 : 0; }  // v3.56 RE356
// Enemies (v3.56 RE356; [Randomizer] Monsters before): Off / Same World / All Worlds (also World / All, 0 / 2 / 3); the old
// values This Room / This World / Room / 1 read as Same World; -1 = anything else (the default, logged once)
static int RmMonOfText(const char *s)
{
    int v;
    if (RzTextIs(s, "This Room") || RzTextIs(s, "Room") || RzTextIs(s, "1")) return RMM_WORLD;  // v3.56 RE356: This Room is gone
    if (RzTextIs(s, "This World")) return RMM_WORLD;                                              // v3.56 RE356: the old name
    for (v = 0; v < RMM_N; ++v)
        if (v != RMM_ROOM && RzTextIs(s, kRmMonName[v])) return v;
    if (RzTextIs(s, "World") || RzTextIs(s, "2")) return RMM_WORLD;
    if (RzTextIs(s, "All") || RzTextIs(s, "3")) return RMM_ALL;  // v3.50 RM350
    if (RzTextIs(s, "0")) return RMM_OFF;
    return -1;
}
// v3.56 RE356: a renamed ini key ([Randomizer] Monsters -> Enemies, Ghosts -> SpawnSite): which text decides. The new key's
// text when it holds one (RZK_NEW, or RZK_BAD: not a value, the default); else the old key's (RZK_OLD: migrated once: the
// caller writes the new key and removes the old one; RZK_OLDBAD: not a value, the default, migrated too); else nothing
// (RZK_NONE: the default). *v = the value in force.
enum { RZK_NONE, RZK_NEW, RZK_BAD, RZK_OLD, RZK_OLDBAD };
static int RzKeyPick(const char *newText, const char *oldText, int (*parse)(const char *), int def, int *v)
{
    int x;
    *v = def;
    if (newText && newText[0]) {
        x = parse(newText);
        if (x < 0) return RZK_BAD;
        *v = x;
        return RZK_NEW;
    }
    if (oldText && oldText[0]) {
        x = parse(oldText);
        if (x < 0) return RZK_OLDBAD;
        *v = x;
        return RZK_OLD;
    }
    return RZK_NONE;
}

// ---------------------------------------------------------------- types
#define RM_TYPE_TAB 0x00615348u  // gEnemyTypeDescriptors: 16 bytes a type (update, create, destroy, late)
#define RM_TYPE_MAX 0x17
static int RmIsSourceType(int t) { return t == 0x02 || t == 0x03 || t == 0x07 || t == 0x08 || t == 0x09 || t == 0x0A; }
static int RmIsFlyer(int t) { return t == 0x03; }  // the Hummer: a walker at its spot needs a floor (RmPlanRoom)
// the variants a source may have (gEnemyVariantCounts 0x5B8BA0), the Tremer's three sizes too
static int RmSourceVariantOk(int t, int v)
{
    static const signed char kN[RM_TYPE_MAX] = { 0, 1, 1, 1, 1, 3, 2, 2, 2, 1, 2, 4, 2, 2, 1, 2, 2, 1, 1, 0, 0, 0, 0 };
    if (t == 0x09) return v >= 0 && v <= 2;
    return t >= 0 && t < RM_TYPE_MAX && v >= 0 && v < kN[t];
}
// the targets (a type and variant a placement may become): the source types at variants below their stat rows. Gum Heads
// only with a crash guard (RmPlanIn.allowed: rzmon.inc RmGumGuard), the Tremer at its first size.
typedef struct { unsigned char type, variant; const char *name; } RmTarget;
// v3.56 RE356 (the user's improvement 14: "include all victims and monsters from the whole game"; PLAN.md 2.1): + the
// victims' ghosts: 0B v0..v3 (the male victims), 0C v1, 0D v1 (the old man). Never the story ghosts (Cynthia 0C v0, Jasper
// 0D v0, Andrew 0E, Richard 0F), the Patient 11, Walter 10, Wall Men 05, Wheelchairs 06, mm 04. Two creates write a story
// flag: 0B in stage 4 (EventKeyApplyEffect(0xC19): flag 0x2D3, Water Prison's "Secret Number Memo 1") and every 0D v1
// (flag 0x23B, the Forest's "Forest Ghost"): RmStoryAllowed keeps them out while their flag is clear (the write a no-op then).
static const RmTarget kRmTargets[] = {
    { 0x02, 0, "Whitestool" }, { 0x03, 0, "Hummer" }, { 0x07, 0, "Gum Head" }, { 0x07, 1, "Gum Head (v1)" },
    { 0x08, 0, "Twin Victim" }, { 0x08, 1, "Twin Victim (v1)" }, { 0x09, 0, "Tremer" }, { 0x0A, 0, "Sniffer Dog" },
    { 0x0A, 1, "Sniffer Dog (v1)" },
    { 0x0B, 0, "Victim 0B v0" }, { 0x0B, 1, "Victim 0B v1" }, { 0x0B, 2, "Victim 0B v2" }, { 0x0B, 3, "Victim 0B v3" },  // v3.56 RE356
    { 0x0C, 1, "Victim 0C v1" }, { 0x0D, 1, "Victim 0D v1" },                                                            // v3.56 RE356
    // v3.65 RZ365C: the six risky types (DESIGN 4; bits 15..20 = weights_sim.h kWtEnemies' targets; the native test checks
    // the order). Each passes RmGuardAllowed; never a copy (RM_COPY_TARGETS); at most one of each a room load.
    { 0x06, 0, "Wheelchair" }, { 0x0C, 0, "Cynthia" }, { 0x0D, 0, "Jasper" }, { 0x0E, 0, "Andrew" }, { 0x0F, 0, "Richard" },
    { 0x10, 0, "Walter" },
};
#define RM_TARGET_N ((int)(sizeof kRmTargets / sizeof kRmTargets[0]))
#define RM_ALL_TARGETS ((1u << RM_TARGET_N) - 1u)
#define RM_GUM_TARGETS ((1u << 2) | (1u << 3))
#define RM_MON_TARGETS 0x81FFu      // v3.56 RE356: the nine monster targets (bits 0-8)  // v3.65 RZ365C: + the Wheelchair (15)
#define RM_GHOST_TARGETS 0xF7E00u   // v3.56 RE356: the six victim ghosts (bits 9-14)  // v3.65 RZ365C: + the four story ghosts (16-19)
#define RM_G0B_TARGETS 0x1E00u      // v3.56 RE356: 0B v0..v3
#define RM_G0D1_TARGET 0x4000u      // v3.56 RE356: 0D v1
#define RM_WHEEL_TARGET 0x8000u     // v3.65 RZ365C: 06 v0
#define RM_CYNTHIA_TARGET 0x10000u  // v3.65 RZ365C: 0C v0
#define RM_JASPER_TARGET 0x20000u   // v3.65 RZ365C: 0D v0
#define RM_ANDREW_TARGET 0x40000u   // v3.65 RZ365C: 0E v0
#define RM_RICHARD_TARGET 0x80000u  // v3.65 RZ365C: 0F v0
#define RM_WALTER_TARGET 0x100000u  // v3.65 RZ365C: 10 v0
#define RM_STORY_TARGETS 0x1F0000u  // v3.65 RZ365C: the Story Ghosts page (16-20: the four story ghosts and Walter)
#define RM_NEW_TARGETS 0x1F8000u    // v3.65 RZ365C: the six new targets (15-20) = weights_sim.h WT_ENEMY_TARGETS_NEW
typedef char RmTargetsFit[RM_TARGET_N == 21 && RM_TARGET_N == WT_N_ENEMIES && (RM_MON_TARGETS | RM_GHOST_TARGETS | RM_WALTER_TARGET) ==
                          RM_ALL_TARGETS && !(RM_MON_TARGETS & RM_GHOST_TARGETS) && RM_NEW_TARGETS == WT_ENEMY_TARGETS_NEW &&
                          (RM_ALL_TARGETS & ~RM_NEW_TARGETS) == WT_ENEMY_TARGETS_V364 && (RM_STORY_TARGETS & RM_NEW_TARGETS) == RM_STORY_TARGETS ? 1 : -1];
// a target's type is a ghost's (its site and its "away" rule: spawnsite.inc, rzmon.inc). v3.65 RZ365C G-S5: 0B..0F (was
// 0B..0D: Andrew 0E and Richard 0F now get a ghost's site too)
static int RmIsGhostTarget(int type) { return type >= 0x0B && type <= 0x0F; }  // v3.56 RE356 (a target's type)
// ---------------------------------------------------------------- v3.65 RZ365C: the guards (DESIGN 4, AUDIT_STORY_GHOSTS.md)
// RmGuardAllowed replaces v3.56's RmStoryAllowed (its two rules are kept: no 0B in stage 4 before 0x2D3, no 0D v1 before
// 0x23B: their creates write those flags). The six new targets pass every G-N rule and their own row; anything the code
// cannot prove keeps the target out (fail closed).
// flags: the story flags (set = 1) and two room facts the caller reads (gStoryFlags 0x13D80A0 + flag / 8, bit flag & 7)
enum {
    RMF_2D3 = 1 << 0,       // Water Prison's "Secret Number Memo 1": 0B's create in stage 4 sets it (v3.56)
    RMF_23B = 1 << 1,       // "Forest Ghost": every 0D v1 create sets it (en_47dc40.c:1357-1359) (v3.56)
    RMF_130 = 1 << 2,       // G-CY: Cynthia the companion has ended (her hair would compete: KB 10644)
    RMF_13E = 1 << 3,       // G-CY: "Cynthia's Ghost": her create ends itself before it (en_4b2cb0.c:1564-1566)
    RMF_665 = 1 << 4,       // G-AN: Andrew's create ends itself before it (en_478670.c:1558-1560) ...
    RMF_2E4 = 1 << 5,       // G-AN: ... and before this one, unless the room is 0x28 (any stage; v3.65 FIX1 W-C-001)
    RMF_2DC = 1 << 6,       // G-AN: "Andrew pinned" (0x4CE050: any 0E pinned in stage 4 before it plays the story and sets it)
    RMF_3BF = 1 << 7,       // G-RI: Richard's 5:3 routine is over (any 0F there 30 s sets it: en_4b9810.c:2764-2768)
    RMF_51E = 1 << 8,       // G-WH: stage 7's Wheelchair end (the init sets its slot's kill bit and ends: en_4c99c0.c:1454-1460)
    RMF_236 = 1 << 9,       // v3.65 FIX1 R2 G-JA: "Jasper's Ghost" (FD80E6 bit 6; his ghost record is saved only once it is set,
                            // en_47dc40.c:350-352): no random Jasper before he has died
    RMF_38F = 1 << 10,      // v3.65 FIX1 R2 G-RI: "Building World Completed" (FD8111 bit 7): no random Richard before his death
    RMF_NAV = 1 << 12,      // G-W: the room has a nav file0 (RmNavRoom: Walter's generic path, room_4f0d60.c:318-372)
    RMF_WHEELSUB = 1 << 13, // G-WH: [Randomizer] WheelchairSubway=1 (hidden, Q8: Subway rooms 0 / 1 allowed; default 0)
    // v3.70 P4 (R1_STORY_GHOSTS.md 5): [Randomizer] StoryGhosts = 1 Any Time lifts ONLY G-JA 236, G-RI 38F (lore
    // rules) and G-CY 13E when RMF_CYWRAP (v3.70 fix 2, audit D2: G-CY 130 is kept: Cynthia only after event 00A, before 13E) (Cynthia's create wrapper is installed: rzmon.inc RmCynCreate sets 13E for the length
    // of her own create). Every crash / event / stock rule, Andrew, Richard's 5:3 and stage-5 3BF, 0B / 0D v1 stay.
    RMF_ANYTIME = 1 << 14,
    RMF_CYWRAP = 1 << 15,
    // v3.81 R1: Andrew's three detours are in (rzmon.inc RmAndInstall: create, update, hit receiver run with 665 / 2E4 set for
    // an Andrew the stock create would end). Any Time + this lifts G-AN 665 / 2E4 AND G-AN 2DC (the user's accepted story risk)
    RMF_ANWRAP = 1 << 16
};
#define RMF_LIFTS (RMF_ANYTIME | RMF_CYWRAP | RMF_ANWRAP)  // v3.70 P4: the mode bits (no story flag); v3.81 R1: + RMF_ANWRAP
// why a target is out of a room (the first rule that refused it; the room line names it)
enum { RMG_OK, RMG_STORY, RMG_STAGE, RMG_STOCK, RMG_LIVE, RMG_BOSS, RMG_PRISON, RMG_CY_FLAG, RMG_CY_ROOM, RMG_AN_FLAG, RMG_AN_2DC,
       RMG_RI_3BF, RMG_RI_ROOM, RMG_W_STAGE, RMG_W_NAV, RMG_WH_PATH, RMG_WH_51E, RMG_WH_SUBWAY,
       RMG_EVENT,  // v3.65 FIX1 R2: G-EV
       RMG_JA_FLAG, RMG_RI_DEAD,  // v3.65 FIX1 R2: G-JA 236, G-RI 38F
       RMG_N };
static const char *const kRmGuardWhy[RMG_N] = {
    "allowed", "story flag 2D3 / 23B clear (its create writes it)", "G-N1 not a world stage 2..8",
    "G-N2 the room's stock script places it", "G-N4 one is in the room already", "G-N5 a boss room",
    "G-N6 the Water Prison ghost gate (4:3 / 13 / 23 below Normal)", "G-CY flag 130 / 13E clear", "G-CY room 14 / 2:3",
    "G-AN flag 665 / 2E4 clear", "G-AN stage 4 before flag 2DC", "G-RI stage 5 before flag 3BF", "G-RI room 5:3",
    "G-W not one of his worlds (2 / 3 / 4 / 8)", "G-W no nav file", "G-WH no path table", "G-WH stage 7 after flag 51E",
    "G-WH Subway rooms 0 / 1 need WheelchairSubway=1",
    "G-EV the room's events show the real one",  // v3.65 FIX1 R2
    "G-JA flag 236 clear (Jasper's ghost)", "G-RI flag 38F clear (before his death)",  // v3.65 FIX1 R2
};
// v3.65 FIX1 R2 (G-EV): the rooms where the game shows the real character as an event actor (not an enemy placement):
// a cut-scene whose stream lists the character (demo\*.sh4 object ids >= 300, CutsceneObjectsBuild 0x4F1EE0; the
// character ids by the file table: 301 / 316 Cynthia, 308 / 309 Jasper, 306 / 319 Andrew, 313 Richard, 318 / 315 / 407
// Walter, 303 Walter Jr) played by an event record placed in the room (the cut-scene table 0x650640 and the records'
// placements), or a kind-3 / 6 / 9 scene object that builds the character's model (the trapped Cynthia 0x62A6FC, Jasper's
// ambient records and walker, Andrew in his cell and through the peepholes 4:3 / 13 / 23, the fading Walter 6:17).
// Research: staging\v365_rando\merge365_tools\fix1\actors\actors.tsv (from the stock exe, the decomp and the game's demo
// files, read only). Fail closed: both halves, whatever the story flags (a scene that already played changes nothing);
// Walter also where Walter Jr is shown. Cynthia's follow rooms are not listed: G-CY needs flag 130 (the companion ended).
// Room 302 (stage 1) and stages 5 .. 9 for Walter are out by G-N1 / G-W already; listed anyway (the table is the facts).
typedef struct { unsigned char target, stage, room; } RmEventRoom;
static const RmEventRoom kRmEventRooms[] = {
    { 16, 2, 1 }, { 16, 2, 2 }, { 16, 2, 9 }, { 16, 2, 20 }, { 16, 2, 21 }, { 16, 2, 24 },               // Cynthia
    { 17, 3, 6 }, { 17, 3, 9 }, { 17, 3, 19 }, { 17, 3, 20 }, { 17, 3, 21 },                           // Jasper
    { 18, 4, 1 }, { 18, 4, 3 }, { 18, 4, 13 }, { 18, 4, 23 }, { 18, 4, 35 }, { 18, 4, 39 },             // Andrew
    { 19, 1, 1 }, { 19, 5, 1 }, { 19, 5, 12 }, { 19, 5, 15 },                                         // Richard
    { 20, 1, 1 }, { 20, 1, 5 }, { 20, 5, 4 }, { 20, 6, 1 }, { 20, 6, 17 }, { 20, 6, 24 }, { 20, 7, 1 }, { 20, 9, 2 },  // Walter
    { 20, 3, 16 }, { 20, 3, 19 }, { 20, 4, 35 }, { 20, 5, 12 }, { 20, 5, 15 }, { 20, 6, 20 }, { 20, 8, 24 },  // Walter Jr's
};
#define RM_EVENT_ROOMS ((int)(sizeof kRmEventRooms / sizeof kRmEventRooms[0]))
static int RmEventHas(int t, int stage, int room)  // 1 = target t's real character is an event actor in stage:room
{
    int i;
    for (i = 0; i < RM_EVENT_ROOMS; ++i)
        if (kRmEventRooms[i].target == t && kRmEventRooms[i].stage == stage && kRmEventRooms[i].room == room) return 1;
    return 0;
}
// v3.65 FIX1 R3 (G-S7): a story ghost record's target (0C v0 Cynthia, 0D v0 Jasper, 0E Andrew, 0F Richard at any variant,
// as G-N2 / RmLiveTargets count them); -1 = not a story ghost
static int RmStoryTargetOf(int type, int variant)
{
    if (type == 0x0C && variant == 0) return 16;
    if (type == 0x0D && variant == 0) return 17;
    if (type == 0x0E) return 18;
    if (type == 0x0F) return 19;
    return -1;
}
// a room's stock placements of a new target (G-N2): types 06 / 0E / 0F / 10 at any variant (fail closed: 0F v1 counts as
// Richard everywhere in src, AUDIT 1), Cynthia and Jasper as their target (0C v1 / 0D v1 are victims of their own)
static int RmStockHas(int t, unsigned roomTypes, unsigned roomPlaced)
{
    if (t < 15 || t > 20) return 0;  // (only the six new targets)
    if (t == 16 || t == 17) return (roomPlaced >> t & 1u) != 0;  // Cynthia 0C v0, Jasper 0D v0
    return (roomTypes >> (t == 15 ? 0x06 : t == 18 ? 0x0E : t == 19 ? 0x0F : 0x10) & 1u) != 0;
}
// the targets allowed in (stage, room): flags RMF_*, difficulty 0..4 (DifficultyGet), roomTypes / roomPlaced (the room's
// stock placements over both halves' scans: bit = type / target), roomBoss (a stock boss placement there), live (targets
// with a live enemy in the room now). why[RM_TARGET_N] (or NULL): RMG_* per target (RMG_OK when allowed)
static unsigned RmGuardAllowed(int stage, int room, unsigned flags, int difficulty, unsigned roomTypes, unsigned roomPlaced,
                               int roomBoss, unsigned live, unsigned char *why)
{
    unsigned m = RM_ALL_TARGETS;
    const int any = (flags & RMF_ANYTIME) != 0;                        // v3.70 P4: Any Time
    const int cyWrap = any && (flags & RMF_CYWRAP) != 0;              // v3.70 P4: 13E lifted only through the wrapper
    const int anWrap = any && (flags & RMF_ANWRAP) != 0;              // v3.81 R1: both G-AN rules lifted only through the detours
    int t;
    for (t = 0; t < RM_TARGET_N; ++t) {
        const unsigned b = 1u << t;
        int w = RMG_OK;
        if ((RM_G0B_TARGETS & b) && stage == 4 && !(flags & RMF_2D3)) w = RMG_STORY;       // v3.56 RE356 (kept)
        else if ((RM_G0D1_TARGET & b) && !(flags & RMF_23B)) w = RMG_STORY;                // v3.56 RE356 (kept)
        else if (RM_NEW_TARGETS & b) {
            if (stage < 2 || stage > 8) w = RMG_STAGE;                                      // G-N1
            else if (RmStockHas(t, roomTypes, roomPlaced)) w = RMG_STOCK;                    // G-N2
            else if (RmEventHas(t, stage, room)) w = RMG_EVENT;                             // G-EV (v3.65 FIX1 R2)
            else if (live & b) w = RMG_LIVE;                                                // G-N4
            else if (roomBoss) w = RMG_BOSS;                                                // G-N5
            else if ((RM_GHOST_TARGETS & b) && stage == 4 && (room == 3 || room == 13 || room == 23) && difficulty < 2)
                w = RMG_PRISON;                                                             // G-N6 (KB 10015)
            else if (b == RM_CYNTHIA_TARGET) {                                              // G-CY
                if (!(flags & RMF_130) || (!(flags & RMF_13E) && !cyWrap)) w = RMG_CY_FLAG;  // v3.70 P4: Any Time lifts 13E only (wrapper); v3.70 fix 2 (audit D2): 130 stays her guard
                else if (room == 0x14 || (stage == 2 && room == 3)) w = RMG_CY_ROOM;
            } else if (b == RM_ANDREW_TARGET && !anWrap) {                                  // G-AN (v3.81 R1: none with the detours in Any Time)
                if (!(flags & RMF_665) || (!(flags & RMF_2E4) && room != 0x28)) w = RMG_AN_FLAG;  // v3.65 FIX1 W-C-001: the create gate (en_478670.c:1558)
                else if (stage == 4 && !(flags & RMF_2DC)) w = RMG_AN_2DC;
            } else if (b == RM_RICHARD_TARGET) {                                            // G-RI
                if (!(flags & RMF_38F) && !any) w = RMG_RI_DEAD;                            // v3.65 FIX1 R2  // v3.70 P4: Any Time lifts it
                else if (stage == 5 && room == 3) w = RMG_RI_ROOM;
                else if (stage == 5 && !(flags & RMF_3BF)) w = RMG_RI_3BF;
            } else if (b == RM_WALTER_TARGET) {                                             // G-W
                if (stage != 2 && stage != 3 && stage != 4 && stage != 8) w = RMG_W_STAGE;
                else if (!(flags & RMF_NAV)) w = RMG_W_NAV;
            } else if (b == RM_WHEEL_TARGET) {                                              // G-WH (Q8)
                if (stage == 5 && room == 0x11) w = RMG_OK;
                else if (stage == 7 && room == 0x20) w = (flags & RMF_51E) ? RMG_WH_51E : RMG_OK;
                else if (stage == 2 && (room == 0 || room == 1)) w = (flags & RMF_WHEELSUB) ? RMG_OK : RMG_WH_SUBWAY;
                else w = RMG_WH_PATH;
            } else if (b == RM_JASPER_TARGET) {                                             // G-JA (v3.65 FIX1 R2: was G-N only)
                if (!(flags & RMF_236) && !any) w = RMG_JA_FLAG;                            // v3.70 P4: Any Time lifts it
            }
        }
        if (w != RMG_OK) m &= ~b;
        if (why) why[t] = (unsigned char)w;
    }
    return m;
}
// v3.122.0 ANYGHOST: is the living Cynthia with you, or in this room (for a pack's Cynthia: RmStoryGuard)? As the game decides it at a room's entry: 0x4FA7A0
// (first visit of world 2 only: room 21 with 137 set and 14A clear: she joins there and then), 0x4ED490 (mode 1 = with Henry; 2 = she stays in the room of
// her record; 0 = not there), 0x4ED000 (she ends with 14B, and with 130 until 14A). Her other places are event rooms (kRmEventRooms: also the two where she first joins)
static int RmCynthiaNear(int stage, int half, int room, int mode, int recRoom, int f130, int f137, int f14A, int f14B)
{
    if (stage != 2 || half) return 0;
    if (room == 21 && f137 && !f14A) return 1;
    if (f14B || (f130 && !f14A)) return 0;
    return mode == 1 || (mode != 0 && recRoom == room);
}
#define RMG_LIVING (RMG_N + 1)  // RmStoryGuard only: she is near
// v3.70 P4: the targets Any Time lets into (stage, room) that Story would keep out (the same inputs; 0 in Story), and the
// words of the lifted rule a target passed by (for the "is made" line)
static unsigned RmAnyTimeLifted(int stage, int room, unsigned flags, int difficulty, unsigned roomTypes, unsigned roomPlaced,
                                int roomBoss, unsigned live)
{
    if (!(flags & RMF_ANYTIME)) return 0;
    return RmGuardAllowed(stage, room, flags, difficulty, roomTypes, roomPlaced, roomBoss, live, NULL) &
           ~RmGuardAllowed(stage, room, flags & ~RMF_LIFTS, difficulty, roomTypes, roomPlaced, roomBoss, live, NULL);
}
static const char *RmAnyTimeWhy(int t, unsigned flags)
{
    if (t == 16) return "story flag 13E clear; her create runs with 13E set";  // v3.70 fix 2 (audit D2): 130 stays a guard, only 13E is lifted
    if (t == 17) return "story flag 236 clear (before his death)";
    if (t == 19) return "story flag 38F clear (before his death)";
    if (t == 18) return "story flag 665 / 2E4 clear or stage 4 before 2DC; his create, update and hits run with 665 / 2E4 set";  // v3.81 R1
    return "?";
}
// v3.70 P4 (R1 3 C): Cynthia's private descriptor row (16 bytes in the dll: stock update, RmCynCreate, stock destroy, stock
// late). The room-script word pair of a placement Refined makes Cynthia (0C v0) in Any Time: command 7 -> 6 and its argument
// type -> &row. 0 = not installed. Set once at the start (rzmon.inc RmCynInstall), before any room load.
#define RM_CMD7_WORD 0x00010007u  // command 7, one argument (tag low 16, count high 16)
#define RM_CMD6_WORD 0x00010006u
#define RM_CYN_TYPE 0x0C
static unsigned g_rmCynRowVa, g_rmCynCreateVa;
// a descriptor's create word -> the type (tab = the 0x17 rows of 0x615348; -1 = none): enemies.inc EnmTypeOfDesc's rule,
// + Cynthia's wrapper (v3.70 P4)
static int RmTypeOfCreate(unsigned create, const unsigned *tab)
{
    int t;
    if (create && create == g_rmCynCreateVa) return RM_CYN_TYPE;
    for (t = 1; t < 0x17; ++t)
        if (tab[4 * t + 1] == create) return t;
    return -1;
}
// the wrapper's flag rule (on any byte): Begin sets mask if it was clear and returns the old bits of mask; End clears mask
// again only if Begin set it (other bits untouched; a game write of other bits during the call is kept)
static unsigned char RmFlagWrapBegin(volatile unsigned char *b, unsigned char mask)
{
    const unsigned char old = (unsigned char)(*b & mask);
    if (old != mask) *b = (unsigned char)(*b | mask);
    return old;
}
static void RmFlagWrapEnd(volatile unsigned char *b, unsigned char mask, unsigned char old)
{
    if (old != mask) *b = (unsigned char)(*b & ~(mask & ~old));
}
// v3.81 R1: Andrew (type 0E). His create 0x47B4E0 frees its own task (0x45CD50 = ActorDestroy, no return: en_478670.c:1560)
// and goes on writing into it while story flag 665 (gStoryFlags 0xCC bit 5) is clear, or 2E4 (0x5C bit 4) is clear outside
// room 0x28; his update 0x47DBA0 runs only with 2E4; at HP 0 he goes down only with 665 (the update's states and his hit
// receiver 0x47AEA0, a deferred action that runs after all updates). An Andrew whose create the stock gate would end is
// REGISTERED (his task pointer) and his create, update and hit receiver run with the clear bits set (rzmon.inc RmAnd*).
#define RM_AN_665_VA 0x013D816Cu  // gStoryFlags + 0xCC, bit 5 (flag 665)
#define RM_AN_665_BIT 0x20u
#define RM_AN_2E4_VA 0x013D80FCu  // gStoryFlags + 0x5C, bit 4 (flag 2E4)
#define RM_AN_2E4_BIT 0x10u
#define RM_AN_ROOM 0x28           // 2E4 is not needed in room 0x28 (the create's own exception)
static int RmAndGateKills(unsigned char b665, unsigned char b2E4, int room)  // 1 = the stock create gate ends this Andrew
{
    return !(b665 & RM_AN_665_BIT) || (!(b2E4 & RM_AN_2E4_BIT) && room != RM_AN_ROOM);
}
#define RM_AN_REG_N 16
typedef struct { const void *t[RM_AN_REG_N]; int next; } RmAndReg;
static int RmAndRegHas(const RmAndReg *r, const void *task)
{
    int i;
    if (!task) return 0;
    for (i = 0; i < RM_AN_REG_N; ++i)
        if (r->t[i] == task) return 1;
    return 0;
}
static void RmAndRegDrop(RmAndReg *r, const void *task)  // (every create first drops its task: a reused pointer is never stale)
{
    int i;
    for (i = 0; i < RM_AN_REG_N; ++i)
        if (r->t[i] == task) r->t[i] = NULL;
}
static void RmAndRegAdd(RmAndReg *r, const void *task)  // a free entry, else the oldest one (round robin)
{
    int i;
    if (!task || RmAndRegHas(r, task)) return;
    for (i = 0; i < RM_AN_REG_N; ++i)
        if (!r->t[i]) { r->t[i] = task; return; }
    r->t[r->next] = task;
    r->next = (r->next + 1) % RM_AN_REG_N;
}
// ---------------------------------------------------------------- v3.65 RZ365C: Walter's nav file (G-W)
// The room's point files: D_005BE668 = RoomPointList[15] {RoomPointFiles *rooms, int count} in .rdata, RoomPointFiles =
// {file0, ?, file2, file3} (16 bytes; room_4f0d60.c:35-45, 318-372: 0x4F0EA0 hands file0 to 0x554420, the point table
// D_01236D34 every kind-1 EnemyPath routes over, Walter's work+0xA4 = func_0046DE50(1), en_4a0550.c:1021). Stage 1 uses
// the room variant (no Walter there). The stock exe (md5 15a85581): every stage's {rooms, count} below; no file0 in room 0
// of each stage, 2:6, 2:24, 3:21, 6:21, 8:22 (test/rzmon_sim_test.c pins the list). Read only after the 15 header pairs
// are the stock ones, else -1 (the caller keeps Walter out: fail closed). v3.65 FIX1 W-C-002: the stock pairs are no longer
// copied here (120 bytes of the exe's .rdata, which the release leak check found in the dll): the table's length + MD5
// (stockhash_sim.h, HS364's form) is checked, then the stage's {rooms, count} is read from the exe itself.
#define RM_NAV_TAB 0x005BE668u
#define RM_NAV_LO 0x005BD860u  // the lowest room array (stages 0 / 1 / 10 / 12 / 13 share it)
#define RM_NAV_HI 0x005BE6E0u  // the table's end (15 x 8)
#define RM_NAV_LEN 120         // v3.65 FIX1 W-C-002: 15 x {rooms*, count}
#define RM_NAV_MD5 "417de76b2e6c896abd662898ba7cbd38"  // v3.65 FIX1 W-C-002: the stock exe's 120 bytes (md5 15a85581)
// 1 = the room has a file0, 0 = none (or no such room), -1 = the table is not the stock one / unreadable
static int RmNavRoom(const RzWin *w, int stage, int room)
{
    unsigned p, c, f;
    if (!w || !w->base || RM_NAV_TAB < w->lo || w->hi < w->lo || w->hi - w->lo < RM_NAV_LEN ||
        RM_NAV_TAB - w->lo > w->hi - w->lo - RM_NAV_LEN)
        return -1;  // v3.65 FIX1 W-C-002: the window must hold the whole table
    if (!StockHashOk(w->base + (RM_NAV_TAB - w->lo), RM_NAV_LEN, RM_NAV_MD5)) return -1;  // v3.65 FIX1 W-C-002
    if (stage < 0 || stage >= 15 || room < 0) return 0;
    if (!RzRd(w, RM_NAV_TAB + 8u * (unsigned)stage, &p) || !RzRd(w, RM_NAV_TAB + 8u * (unsigned)stage + 4u, &c)) return -1;  // v3.65 FIX1 W-C-002
    if ((unsigned)room >= c || !p) return 0;
    if (!RzRd(w, p + 16u * (unsigned)room, &f)) return -1;
    return f != 0;
}
static int RmTargetIndex(int type, int variant)
{
    int i;
    for (i = 0; i < RM_TARGET_N; ++i)
        if (kRmTargets[i].type == type && kRmTargets[i].variant == variant) return i;
    return -1;
}
static const char *RmTypeName(int t)
{
    static const char *const kN[0x13] = { "type 00", "type 01", "Whitestool", "Hummer", "mm", "Wall Man", "Wheelchair",
                                          "Gum Head", "Twin Victim", "Tremer", "Sniffer Dog", "victim ghost", "ghost 0C",
                                          "ghost 0D", "Andrew", "Richard", "Walter", "the Patient", "type 12" };
    return t >= 0 && t < 0x13 ? kN[t] : "?";
}
static int RmBitCount(unsigned m)
{
    int n = 0;
    for (; m; m &= m - 1u) ++n;
    return n;
}
static int RmNthBit(unsigned m, int k)  // the index of the k-th set bit (0-based); -1 = none
{
    int i;
    for (i = 0; i < 32; ++i)
        if ((m >> i & 1u) && !k--) return i;
    return -1;
}
// a placement's bone estimate: its cost and its blends' headroom (enemies_sim.h EnmTypeCost / EnmHead with no bone count)
static int RmPlaceCost(int type) { return EnmTypeCost(type) + EnmHead(type, 0); }

// ---------------------------------------------------------------- the mode word
// a source's mode word: spawn mode 0, upright (bits 4-7 0 or 1), bits 12-15 only the Tremer's room box
static int RmModeOk(int type, unsigned mw)
{
    if (mw > 0xFFFFu || (mw & 0xFu)) return 0;
    if ((mw & 0xF0u) > 0x10u) return 0;
    if ((mw >> 12) & 0xFu) return type == 0x09;
    return 1;
}
// v3.51 SN351: an event dog's mode word: a Sniffer Dog asleep until story flag 0x130 (spawn mode 6 waits, 7 lies at a body
// and waits), upright, no bits 12-15. Mode 3 alone (stage 6's dogs: no kill index) stays out
static int RmEventDogMode(int type, unsigned mw)
{
    if (type != 0x0A || mw > 0xFFFFu || ((mw & 0xFu) != 6 && (mw & 0xFu) != 7)) return 0;
    return (mw & 0xF0u) <= 0x10u && !((mw >> 12) & 0xFu);
}
// v3.75 R2 (U-4): a hanging placement ([Randomizer] Hanging=1: RmScan.hangOk): a Hummer or a Tremer turned onto a wall or a
// ceiling (bits 4-7 0x20..0x60, the turns of 0x45DBC0; the Hummer's create 0x4742F0 gives them AI 2 / 1, the Tremer's
// 0x48B940 turns its body by them), spawn mode 0, bits 12-15 only the Tremer's room box. Another type gets the plain mode
// word (RmModeWord) and stands on the floor under the spot (RmHighSpot, RMW_FLOOR); a Hummer or Tremer drawn for its own
// type keeps its whole word. Left out: the Gum Heads' 0x70 (no turn of 0x45DBC0: a behaviour of the type's own, unproven
// for another type) and the Hummers past their stat rows (v1: RmSourceVariantOk, as every source)
static int RmHangMode(int type, unsigned mw)
{
    const unsigned turn = mw & 0xF0u;
    if ((type != 0x03 && type != 0x09) || mw > 0xFFFFu || (mw & 0xFu) || turn < 0x20u || turn > 0x60u) return 0;
    return type == 0x09 || !((mw >> 12) & 0xFu);
}
// v3.75 R2: a spot above the floor: a Hummer's (it flies) or a hanging one's; a walker drawn there needs the floor under it
static int RmHighSpot(int type, unsigned mw) { return RmIsFlyer(type) || (mw & 0xF0u) > 0x10u; }
// the mode word a placement gets: the same type keeps its own bits (another variant only); another type gets spawn mode 0,
// upright, its variant and nothing of the old type's own bits (the twin's Enemy Randomizer does the same)
static unsigned RmModeWord(int stockType, unsigned stockMw, int type, int variant)
{
    if (type == stockType) return (stockMw & ~0xF00u) | ((unsigned)variant & 0xFu) << 8;
    return ((unsigned)variant & 0xFu) << 8;
}

// ---------------------------------------------------------------- the scan
#define RM_VMAX 128      // source placements of one script (stock: 71 at most)
#define RM_ROOM_MAX 32   // source placements of one room (stock: 20 at most)
typedef struct {
    unsigned typeVa, modeVa, yVa;  // the script words: command 7's type, the mode word, command 8's y
    unsigned mw;                   // the stock mode word
    float pos[3];                  // the stock position
    unsigned short room, n;        // the room and the object number (the low word of the script id)
    unsigned char type, variant;   // the stock type and variant
    unsigned char event;           // v3.51 SN351: an event dog (RmEventDogMode): rolled only once story flag 0x130 is set
    short kill;                    // v3.58 RZ358: its kill index (commands 0x10 / 0x2A, ObjInfo +0x20; 0 = none)
    unsigned char hang;            // v3.75 R2: a hanging placement (RmHangMode), a source only with RmScan.hangOk
    unsigned diffVa;               // v3.110.0 EDITOR E1: its level word (command 12), 0 = none: places.inc PlcOut asks it
} RmSlot;
// v3.75 R2: why a room's enemy placement is no source (RmWhyNot; the room line of a room without one): a type never changed,
// an event / boss spawn mode, on a wall or ceiling, a story flag or id override, a variant past the stat rows, the rest
enum { RML_SRC, RML_TYPE, RML_EVENT, RML_HANG, RML_STORY, RML_VARIANT, RML_OTHER, RML_N };
static const char *const kRmLeftWhy[RML_N] = { "", "not a type that changes", "an event or boss spawn", "on a wall or ceiling",
                                               "a story flag or id", "a variant past the stat rows", "other" };
typedef struct {
    int n, kind2, overflow, bad, rooms, roomMax;
    int events;                           // v3.51 SN351: source placements that are event dogs (RmSlot.event)
    int hangOk;                           // v3.75 R2: input ([Randomizer] Hanging): hanging placements are sources (kept by RmScanScript)
    int hangs;                            // v3.75 R2: source placements that hang (RmSlot.hang; not in the stock table's counts)
    unsigned char roomLeft[RZ_ROOMS][RML_N];  // v3.75 R2: the room's enemy placements that are no source, by RmWhyNot
    unsigned roomStart[RZ_ROOMS];         // gRoomScripts' value for the room (0 = none)
    int roomCost[RZ_ROOMS];               // the stock bone estimate of the room's kind-2 placements (RmPlaceCost)
    unsigned char roomBoss[RZ_ROOMS];     // a boss placement: Walter 0x10, the Wall Man boss (type 5, spawn mode 8)
    unsigned char roomN[RZ_ROOMS];        // source placements of the room
    unsigned placed;                      // bit i: target i is placed by the script (any mode: "this world's types")
    unsigned types;                       // bit t: type t is placed by the script (any kind-2 object)
    unsigned roomTypes[RZ_ROOMS];         // v3.65 RZ365C G-N2: bit t: type t is placed in the room (any kind-2 object, any mode)
    unsigned roomPlaced[RZ_ROOMS];        // v3.65 RZ365C G-N2: bit i: target i is placed in the room (any mode)
    RmSlot s[RM_VMAX];
} RmScan;
typedef struct {
    int kind, tcmds, cmd6, cmd0a, funcs, modes, overs, flags, diffs, posN, type;
    unsigned typeVa, mw, modeVa, diff, yVa, pos[3], diffVa;  // v3.110.0 EDITOR E1: + diffVa
    unsigned kill;  // v3.58 RZ358: the kill index (0x52C530 cases 0x10 / 0x2A: the last one written)
} RmObj;
static int RmTypeOfRow(unsigned p)  // command 6's row pointer -> the type (-1 = not a row of the table)
{
    if (p && p == g_rmCynRowVa) return RM_CYN_TYPE;  // v3.70 P4: Cynthia's private row (a placement Refined made her)
    if (p < RM_TYPE_TAB || (p - RM_TYPE_TAB) % 16u || (p - RM_TYPE_TAB) / 16u >= RM_TYPE_MAX) return -1;
    return (int)((p - RM_TYPE_TAB) / 16u);
}
// a source placement (tools/rzmon_scan.py why_not ''): kind 2; one command 7 and no 2-6 / 0x0A; a source type at a source
// variant; one mode word with RmModeOk (a Gum Head with an item excluded); no id override; no story flag; difficulty mask
// 0x1F or none; one position; stage 2..8. v3.51 SN351: + an event dog's mode word (RmEventDogMode)
// v3.75 R2: hang = [Randomizer] Hanging: + a hanging placement's mode word (RmHangMode)
static int RmIsSource2(const RmObj *o, int stage, int hang)
{
    const int v = (int)(o->mw >> 8 & 0xFu);
    if (o->kind != 2 || o->tcmds != 1 || o->cmd6 || o->cmd0a || o->funcs) return 0;
    if (!RmIsSourceType(o->type) || stage < 2 || stage > 8) return 0;
    if (o->modes != 1 || !(RmModeOk(o->type, o->mw) || RmEventDogMode(o->type, o->mw) || (hang && RmHangMode(o->type, o->mw))) ||
        !RmSourceVariantOk(o->type, v))
        return 0;
    if (o->overs || o->flags || o->posN != 1) return 0;
    return o->diffs == 0 || (o->diffs == 1 && o->diff == 0x1Fu);
}
static int RmIsSource(const RmObj *o, int stage) { return RmIsSource2(o, stage, 0); }
// v3.75 R2: why a kind-2 object is no source (tools/rzmon_scan.py why_not's order, its reasons grouped: RML_*); RML_SRC = a source
static int RmWhyNot(const RmObj *o, int stage, int hang)
{
    const unsigned mw = o->mw;
    if (RmIsSource2(o, stage, hang)) return RML_SRC;
    if (o->tcmds != 1 || o->cmd6 || o->funcs || o->cmd0a || !RmIsSourceType(o->type) || stage < 2 || stage > 8) return RML_TYPE;
    if (o->modes != 1) return RML_OTHER;
    if (((mw & 0xFu) || mw > 0xFFFFu) && !RmEventDogMode(o->type, mw)) return RML_EVENT;
    if ((mw & 0xF0u) > 0x10u && !(hang && RmHangMode(o->type, mw))) return RML_HANG;
    if (o->overs || o->flags) return RML_STORY;
    if (!RmSourceVariantOk(o->type, (int)(mw >> 8 & 0xFu))) return RML_VARIANT;
    return RML_OTHER;
}
static void RmObjFlush(const RmObj *o, int stage, int room, int n, RmScan *out)
{
    int t;
    if (o->kind != 2) return;
    ++out->kind2;
    out->roomCost[room] += RmPlaceCost(o->type >= 0 ? o->type : 0x1F);
    if (o->type == 0x10 || (o->type == 0x05 && (o->mw & 0xFu) == 8)) out->roomBoss[room] = 1;
    if (o->type >= 0 && o->type < 32) out->types |= 1u << o->type, out->roomTypes[room] |= 1u << o->type;  // v3.65 RZ365C: + the room's
    if ((t = RmTargetIndex(o->type, (int)(o->mw >> 8 & 0xFu))) >= 0) out->placed |= 1u << t, out->roomPlaced[room] |= 1u << t;  // v3.65 RZ365C: + the room's
    if (!RmIsSource2(o, stage, out->hangOk)) {  // v3.75 R2: + Hanging; the room's left-alone counts
        const int w = RmWhyNot(o, stage, out->hangOk);
        if (out->roomLeft[room][w] < 255) ++out->roomLeft[room][w];
        return;
    }
    if (out->n >= RM_VMAX || out->roomN[room] >= RM_ROOM_MAX) {
        out->overflow = 1;
        return;
    }
    {
        RmSlot *s = &out->s[out->n++];
        s->typeVa = o->typeVa, s->modeVa = o->modeVa, s->yVa = o->yVa, s->mw = o->mw;
        memcpy(s->pos, o->pos, sizeof s->pos);
        s->room = (unsigned short)room, s->n = (unsigned short)n, s->diffVa = o->diffVa;
        s->type = (unsigned char)o->type, s->variant = (unsigned char)(o->mw >> 8 & 0xFu);
        s->event = (unsigned char)RmEventDogMode(o->type, o->mw);  // v3.51 SN351
        s->kill = (short)(o->kill <= 0x7FFFu ? o->kill : 0);      // v3.58 RZ358
        s->hang = (unsigned char)(!s->event && !RmModeOk(o->type, o->mw) && RmHangMode(o->type, o->mw));  // v3.75 R2
        out->events += s->event, out->hangs += s->hang;
        if (++out->roomN[room] > out->roomMax) out->roomMax = out->roomN[room];
    }
}
// one room: the runner's rule from the room's start (rando_sim.h RzScanRoom's walk)
static void RmScanRoom(const RzWin *w, unsigned p, int stage, int room, RmScan *out)
{
    unsigned wd, a;
    int first = 1, guard = 0, n = 0;
    RmObj o;
    memset(&o, 0, sizeof o);
    o.type = -1;
    for (;;) {
        unsigned tag, num;
        if (++guard > RZ_GUARD || !RzRd(w, p, &wd)) {
            out->bad = 1;
            return;
        }
        tag = wd & 0xFFFFu, num = wd >> 16;
        if (!first && (wd == 0xF0F0F0F0u || tag == 0)) break;
        if (tag == 1 && !first) {
            RmObjFlush(&o, stage, room, n, out);
            ++n;
            memset(&o, 0, sizeof o);
            o.type = -1;
        }
        switch (tag) {
        case 1: if (num >= 1 && RzRd(w, p + 4, &a)) o.kind = (int)a; break;
        case 2: case 3: case 4: case 5: ++o.funcs; break;
        case 6:
            if (num >= 1 && RzRd(w, p + 4, &a)) o.type = RmTypeOfRow(a), o.typeVa = p + 4;
            ++o.cmd6, ++o.tcmds;
            break;
        case 7:
            if (num >= 1 && RzRd(w, p + 4, &a)) o.type = a < 256u ? (int)a : -1, o.typeVa = p + 4;
            ++o.tcmds;
            break;
        case 8:
            if (num >= 3 && RzRd(w, p + 4, &o.pos[0]) && RzRd(w, p + 8, &o.pos[1]) && RzRd(w, p + 12, &o.pos[2])) o.yVa = p + 8;
            ++o.posN;
            break;
        case 0x0A:
            ++o.cmd0a;
            if (num >= 1 && RzRd(w, p + 4, &o.mw)) o.modeVa = p + 4, ++o.modes;
            ++o.overs, ++o.diffs, o.diff = 0;
            break;
        case 0x0B: case 0x0D: case 0x24:
            if (num >= 1 && RzRd(w, p + 4, &o.mw)) o.modeVa = p + 4;
            ++o.modes;
            break;
        case 0x0C: case 0x0E:
            if (num >= 1 && RzRd(w, p + 4, &o.diff)) ++o.diffs, o.diffVa = p + 4;
            break;
        case 0x0F: case 0x29: ++o.overs; break;
        case 0x19: case 0x26: if (num >= 1 && RzRd(w, p + 4, &a) && a) o.flags = 1; break;
        case 0x10: case 0x2A: if (num >= 1 && RzRd(w, p + 4, &a)) o.kill = a; break;  // v3.58 RZ358: the kill index
        }
        first = 0;
        p += 4u * (num + 1u);
    }
    RmObjFlush(&o, stage, room, n, out);
}
// a stage's script from its start (0x6553A4[stage] / 0x6553D8[stage]). 1 = read. v3.75 R2: hang = [Randomizer] Hanging
// (RmScan.hangOk: hanging placements are sources too); RmScanScript = without them (v3.74)
static int RmScanScript2(const RzWin *w, unsigned script, int stage, int hang, RmScan *out)
{
    unsigned p = script, wd, room;
    int guard = 0, r;
    memset(out, 0, sizeof *out);
    out->hangOk = hang != 0;
    for (;;) {
        if (++guard > RZ_GUARD || !RzRd(w, p, &wd)) return out->bad = 1, 0;
        if (wd == 0xF0F0F0F0u) break;
        if ((wd & 0xFFFFu) == 0) {
            if (!RzRd(w, p + 4, &room) || room >= RZ_ROOMS) return out->bad = 1, 0;
            if (!out->roomStart[room]) ++out->rooms;
            out->roomStart[room] = p + 8;
        }
        p += 4u * ((wd >> 16) + 1u);
    }
    for (r = 0; r < RZ_ROOMS; ++r)
        if (out->roomStart[r]) RmScanRoom(w, out->roomStart[r], stage, r, out);
    return !out->bad;
}
static int RmScanScript(const RzWin *w, unsigned script, int stage, RmScan *out) { return RmScanScript2(w, script, stage, 0, out); }
// v3.75 R2 (U-4): a room's enemy placements that are no source, by reason ("7 on a wall or ceiling, 1 an event or boss
// spawn"): the count (0 = the room has none), the list in buf
static int RmLeftSay(const RmScan *sc, int room, char *buf, int size)
{
    int w, n = 0, o = 0;
    if (size > 0) buf[0] = 0;
    if (!sc || room <= 0 || room >= RZ_ROOMS) return 0;
    for (w = 1; w < RML_N; ++w) {
        const int c = sc->roomLeft[room][w];
        if (!c) continue;
        n += c;
        if (o < size - 48) {
            const int k = _snprintf_s(buf + o, (size_t)(size - o), _TRUNCATE, "%s%d %s", o ? ", " : "", c, kRmLeftWhy[w]);
            o = k < 0 ? size - 1 : o + k;
        }
    }
    return n;
}
// the slot of (room, n) in a scan, -1 = not a source placement
static int RmSlotOf(const RmScan *sc, int room, int n)
{
    int i;
    for (i = 0; sc && i < sc->n; ++i)
        if (sc->s[i].room == room && sc->s[i].n == n) return i;
    return -1;
}

// ---------------------------------------------------------------- the stock table (tools/rzmon_scan.py --header)
typedef struct { int stage, visit; unsigned script; int kind2, n; unsigned char cnt[6]; } RmVisitCount;
static const unsigned char kRmCntType[6] = { 0x02, 0x03, 0x07, 0x08, 0x09, 0x0A };
// stock exe md5 15a85581eca3d0664089c440b0acada1: the scripts that hold kind-2 objects (visit 1 only where the second
// half has its own script); kind-2 placements, source placements, by source type 02 03 07 08 09 0A
static const RmVisitCount kRmStock[] = {
    { 0x0, 0, 0x00655420,   2,   0, { 0, 0, 0, 0, 0, 0 } },
    { 0x2, 0, 0x0067EF60,  46,  11, { 0, 0, 0, 0, 0, 11 } },  // v3.51 SN351: + room 2's 3 event dogs (was 8)
    { 0x2, 1, 0x00683AA0,  53,  21, { 0, 0, 6, 0, 10, 5 } },
    { 0x3, 0, 0x00667D30,  41,  11, { 0, 1, 0, 0, 0, 10 } },
    { 0x3, 1, 0x0066C558,  37,  12, { 0, 5, 1, 3, 0, 3 } },
    { 0x4, 0, 0x006888C0, 142,  29, { 23, 0, 0, 4, 2, 0 } },
    { 0x4, 1, 0x0068E578, 162,  71, { 61, 0, 0, 9, 1, 0 } },
    { 0x5, 0, 0x0065FCC0,  81,  22, { 8, 0, 8, 0, 0, 6 } },
    { 0x5, 1, 0x006632C8,  74,  34, { 8, 14, 3, 0, 0, 9 } },
    { 0x6, 0, 0x00672090,  44,  19, { 0, 2, 0, 0, 10, 7 } },
    { 0x7, 0, 0x006763E0,  53,   0, { 0, 0, 0, 0, 0, 0 } },
    { 0x8, 0, 0x00679FF0,  34,   8, { 0, 0, 0, 8, 0, 0 } },
    { 0x9, 0, 0x00679DB0,   2,   0, { 0, 0, 0, 0, 0, 0 } },
    { 0xB, 0, 0x0067E270,  12,   0, { 0, 0, 0, 0, 0, 0 } },
};
#define RM_STOCK_N ((int)(sizeof kRmStock / sizeof kRmStock[0]))
#define RM_STOCK_KIND2 783
#define RM_STOCK_TOTAL 238   // v3.51 SN351: + the 3 event dogs (v3.50: 235)
#define RM_STOCK_EVENTS 3    // v3.51 SN351: of them event dogs (Subway room 2:2)
// v3.75 R2: the hanging placements that are sources with Hanging=1 (RmHangMode; not in kRmStock's counts): Forest 1st half 12
// Hummers (mode 0060), Water Prison 38 / 29 Tremers, Building 31 / 19 Tremers, Apartment 7 Hummers (0040)
typedef struct { int stage, visit, n; } RmHangCount;
static const RmHangCount kRmStockHang[] = { { 3, 0, 12 }, { 4, 0, 38 }, { 4, 1, 29 }, { 5, 0, 31 }, { 5, 1, 19 }, { 6, 0, 7 } };
#define RM_STOCK_HANGS 136
static int RmStockHangs(int stage, int visit)
{
    int i;
    for (i = 0; i < (int)(sizeof kRmStockHang / sizeof kRmStockHang[0]); ++i)
        if (kRmStockHang[i].stage == stage && kRmStockHang[i].visit == visit) return kRmStockHang[i].n;
    return 0;
}
// 1 = the scan of (stage, visit) gives the stock counts and script start; 0 = not; -1 = not in the table. v3.75 R2: the hanging
// sources (Hanging=1) are counted apart (kRmStockHang)
static int RmStockMatch(int stage, int visit, unsigned script, const RmScan *sc)
{
    int i, k, j;
    for (i = 0; i < RM_STOCK_N; ++i) {
        const RmVisitCount *v = &kRmStock[i];
        unsigned char c[6];
        if (v->stage != stage || v->visit != visit) continue;
        if (v->script != script || sc->bad || sc->overflow || sc->kind2 != v->kind2 || sc->n - sc->hangs != v->n) return 0;
        if (sc->events != (stage == 2 && visit == 0 ? RM_STOCK_EVENTS : 0)) return 0;  // v3.51 SN351: only room 2:2's event dogs
        if (sc->hangs != (sc->hangOk ? RmStockHangs(stage, visit) : 0)) return 0;          // v3.75 R2
        memset(c, 0, sizeof c);
        for (k = 0; k < sc->n; ++k)
            for (j = 0; j < 6; ++j)
                if (sc->s[k].type == kRmCntType[j] && !sc->s[k].hang) ++c[j];
        return memcmp(c, v->cnt, sizeof c) == 0;
    }
    return -1;
}

// ---------------------------------------------------------------- the plan of one room load
// a placement's key: the seed, the stage and half, the room, the object number (the script id's parts); Change Each Visit:
// rando_sim.h RzVisitKey with the room's visit count (0 = fixed)
static unsigned RmSlotKey(unsigned seed, int stage, int half, int room, int n)
{
    return RzHash4(seed ^ 0x4D4F4E53u, (unsigned)stage | (unsigned)(half & 1) << 8, (unsigned)room, 0x4D000000u ^ (unsigned)(n & 0xFFFF));
}
typedef struct {
    int mode;                   // RMM_ROOM / RMM_WORLD / RMM_ALL (v3.50 RM350)
    unsigned seed;
    int stage, half, room;
    unsigned visit;             // the room's visit count (Change Each Visit On), 0 = fixed
    int reroll;                 // Change Each Visit On: a record in this room keeps no type (the roll decides; another type's
                                // record is deleted: that monster comes back fresh, at its placement, as the new type)
    unsigned resident;          // bit i: target i's files are resident here now (EnmLoadedHere)
    unsigned world;             // bit i: target i is placed by this world's scripts (both halves: RmScan.placed of each)
    unsigned allowed;           // bit i: target i may be used at all (RM_ALL_TARGETS less the Gum Heads without a guard)
    int freeBones, totalBones;  // the bone pool now (0xED73E4 / 0xED73EC)
    int released;               // v3.51 SN351: story flag 0x130 is set (byte 0x13D80C6 bit 0): the event dogs may roll
    int rollAgain;              // v3.51 SN351: a roll that gives the placement's own type rolls once more (another type in the pool)
    unsigned dead;              // v3.58 RZ358: bit k: rec[k] is a body lying here (state 0x0B, this stage, this room)
    unsigned killed;            // v3.58 RZ358: bit k: slot k's kill bit is set (the gate answers 3: never made)
    // v3.65 RZ365C (DESIGN 2 / 4): the Enemy Types shares of this room load, by target bit (weights_sim.h WtEnemyQ of the
    // effective, rerolled shares over the pool: rzmon.inc RmFillIn); q[t] = 0 never draws t. legacy: the stored shares are
    // v3.64's (WtLegacyEnemies): RmDrawTarget runs v3.64's RmNthBit(pool, key % cnt) over the pool minus the zero shares
    unsigned q[RM_TARGET_N];
    int legacy;
    unsigned guarded;           // v3.65 RZ365C: the targets RmGuardAllowed kept out of this room (why[t] says why; logs only)
    unsigned char why[RM_TARGET_N];
    unsigned lifted;            // v3.70 P4: the targets only Any Time lets in here (RmAnyTimeLifted; logs only)
    unsigned flags;             // v3.70 P4: the RMF_* the guards read (logs: RmAnyTimeWhy)
    int eventRoll;              // v3.75 R2 (U-1): [Randomizer] EventDogs=1: the event dogs roll before story flag 0x130 too
} RmPlanIn;
typedef char RmPlanQFits[RM_TARGET_N == WT_N_ENEMIES ? 1 : -1];  // v3.65 RZ365C: WtEnemyQ writes WT_N_ENEMIES slots of q
// the game's record of a placement (the caller reads the 64 records): type -1 = none; here = in this room; ours = Refined
// made that monster as exactly that type and variant (v3.49 fix2 RZ349-SAVE-001: the provenance table RmProv, below)
typedef struct { int type, variant, here, ours; } RmRec;
enum { RMW_SAME, RMW_ROLL, RMW_STICKY, RMW_AWAY, RMW_BONES, RMW_FLOOR, RMW_FILES, RMW_NONE, RMW_OTHER, RMW_WORDS, RMW_EVENT,
       RMW_DEAD, RMW_KILLED, RMW_N };  // v3.58 RZ358: + DEAD (its body lies here: the type it died as), KILLED (its kill bit)  // fix2: + OTHER  // v3.50 RM350: + WORDS (a word not the stock value: put back)  // v3.51 SN351: + EVENT (an event dog before story flag 0x130: as placed)
// drop: the record in this room is deleted first; adopt (v3.50 RM350): the placement's record here was the game's own record
// of its stock monster (not Refined's): adopted, rolled like a fresh placement (RmPlanRoom rule 0); again (v3.51 SN351): the
// first roll gave its own type and it rolled once more
typedef struct { unsigned char type, variant, why, drop, adopt, again; } RmPick;
// v3.50 RM350: + adopted (game records adopted), adoptChanged (of them made as another type: their record deleted), rollStock
// (rolled their own stock type), same (kept the stock type by a record of the stock type); v3.51 SN351: + again (rolled once
// more for their own type), event (event dogs kept as placed: story flag 0x130 clear), eventPlanned (event dogs planned as the
// others: the flag set)
typedef struct { int n, changed, sticky, away, bones, floor, files, drops, none, cost0, cost, limit, other, adopted, adoptChanged,
                 rollStock, same, again, event, eventPlanned, dead, killed; } RmPlanStat;  // v3.58 RZ358: + dead, killed
// This Room: the resident targets; This World: also every target this world places (the stage's two halves: the same
// world's monsters, its sound tables; their files are loaded at the room load); v3.50 RM350 All Worlds: every target of any
// world (the files of each one not resident loaded at the room load; its sounds may be missing outside its own worlds)
static unsigned RmPool(const RmPlanIn *in)
{
    const unsigned m = in->mode == RMM_ALL ? RM_ALL_TARGETS : in->mode == RMM_WORLD ? in->resident | in->world : in->resident;
    return m & in->allowed & RM_ALL_TARGETS;
}
// v3.65 RZ365C: the targets whose share is on (q[t] > 0)
static unsigned RmQMask(const unsigned *q)
{
    unsigned m = 0;
    int t;
    for (t = 0; t < RM_TARGET_N; ++t)
        if (q[t]) m |= 1u << t;
    return m;
}
// v3.65 RZ365C (DESIGN 2 "Pick" / "Legacy draw"): one draw over `pool` by the shares q with `key`; -1 = no target with a
// share in the pool. legacy: v3.64's draw verbatim, RmNthBit(pool', key % cnt) over pool' = pool minus the zero shares
// (for L_enemy: minus bits 15..20, which v3.64 never had: pool' = v3.64's pool, every pick the same). Else WtPick:
// P(t) = q[t] / the pool's sum of q, cumulative in target-bit order, x = key % total.
static int RmDrawTarget(unsigned pool, const unsigned *q, unsigned key, int legacy)
{
    unsigned w[RM_TARGET_N];
    int t, cnt;
    pool &= RmQMask(q) & RM_ALL_TARGETS;
    if (legacy) {
        cnt = RmBitCount(pool);
        return cnt ? RmNthBit(pool, (int)(key % (unsigned)cnt)) : -1;
    }
    for (t = 0; t < RM_TARGET_N; ++t) w[t] = (pool >> t & 1u) ? q[t] : 0u;
    return WtPick(w, RM_TARGET_N, key);
}
// the room's slots idx[0..m) (script order), their records rec[k] and floor answers floorOk[k] (1 = a walker may stand at
// a flyer's spot: only asked for Hummer sources; v3.75 R2: and hanging ones, RmHighSpot); out[k] the picks. The rules, in order:
// 0. (v3.49 fix2 RZ349-SAVE-001) a record Refined did not make (not `ours`: another writer, or the game's own from before
//    Refined planned the room) keeps the placement as placed and is never deleted (RMW_OTHER when its type is not the
//    stock one, RMW_AWAY when it is the stock one in another room); only Refined's own records follow rules 1 and 5.
//    v3.50 RM350 (the user's v3.49 QA: a save-based game never rolled): the game's own record of the stock monster (its
//    type and variant = the placement's stock ones, this stage, in this room: what every room a save visited holds) is
//    adopted: rolled like a fresh placement (rule 2); when the roll gives another type that record is deleted (rule 5:
//    that monster comes back fresh, at its placement, as the new type: its hurt / downed state and spot are lost); when
//    the roll gives the stock type the record stays (the monster as the save left it). The caller then writes the
//    provenance (RmProvPut), so the record is Refined's from then on (save filter, RmDescFix, RmDropForeign);
// 1. a record of the placement holds the type it was made as: a target in the pool keeps it (sticky: the type's restore
//    reads its own record; with reroll, only a record elsewhere: one in this room is rolled over); its stock type keeps
//    the stock (no reroll); another one is deleted when it is in this room (else the stock create would restore a
//    record of another type), and left alone (the stock type) when it is elsewhere;
// 2. else a roll over the pool (RmSlotKey + the visit), each target alike (any strength, a mix per enemy); v3.51 SN351 with
//    rollAgain: a roll that gives the placement's own type (any variant) rolls once more (RmAgainKey) while the pool holds
//    another type (the own type then 1 in n^2 / k^2 instead of k / n; never excluded: a world keeps its own monsters);
// (v3.51 SN351, before rule 0) an event dog while story flag 0x130 is clear: as placed (RMW_EVENT), its record kept unless it
//    is Refined's of another type in this room (rule 5);
// 3. a walker at a Hummer's spot needs a floor under it (else the stock type);
// 4. the bones: the room may never need more than max(the pool's free part, the stock room's estimate): a dearer type
//    that does not fit keeps the stock type;
// 5. whatever the pick, a record of Refined's (or an adopted one, v3.50 RM350) in this room of another type than the pick is
//    deleted (drop).
// (v3.58 RZ358, before every rule) the dead stay dead, whatever the reroll: a slot whose kill bit is set keeps its stock
//    words (RMW_KILLED: the gate never makes it; its record, if any, is kept); a body lying here (in->dead: its record's
//    state 0x0B, this stage, this room) that is Refined's or of the stock type keeps the type it died as (RMW_DEAD: never
//    rolled, adopted or dropped; no floor or bone rule: it lies there already). Another writer's body follows rule 0.
// v3.50 RM350: is rec the game's own record of slot s's stock monster in this room (rule 0's adoption)?
static int RmRecAdopt(const RmRec *r, const RmSlot *s)
{
    return r->type >= 0 && !r->ours && r->here && r->type == s->type && r->variant == s->variant;
}
// v3.51 SN351: does the pool hold a target of another type than `type`? And the second roll's key
static int RmPoolOther(unsigned pool, int type)
{
    int i;
    for (i = 0; i < RM_TARGET_N; ++i)
        if ((pool >> i & 1u) && kRmTargets[i].type != type) return 1;
    return 0;
}
static unsigned RmAgainKey(unsigned key) { return RzHash4(key, 0x41474149u, 0x534E3531u, 0); }
// v3.65 RZ365C G-N4: the new target (bit) a record in this room holds, 0 = none
static unsigned RmNewHeld(const RmRec *r)
{
    const int ti = r->type >= 0 && r->here ? RmTargetIndex(r->type, r->variant) : -1;
    return ti >= 0 && (RM_NEW_TARGETS >> ti & 1u) ? 1u << ti : 0u;
}
// v3.65 RZ365C: the draw of rule 2 is RmDrawTarget (the shares q; the legacy draw when in->legacy), over the pool minus the
// targets whose share is 0 (rule 1's "in the pool" too: a 0 % type is never kept by a record either); G-N4: once a slot is
// made as one of the six new targets (a draw, its record, its body) that target leaves the pool for the room's later slots.
static void RmPlanRoom(const RmPlanIn *in, const RmScan *sc, const int *idx, int m, const RmRec *rec, const unsigned char *floorOk,
                       RmPick *out, RmPlanStat *st)
{
    const unsigned pool0 = RmPool(in) & RmQMask(in->q);  // v3.65 RZ365C: (was RmPool(in))
    const int base = sc && in->room >= 0 && in->room < RZ_ROOMS ? sc->roomCost[in->room] : 0;
    const int avail = in->freeBones - EnmReserve(in->totalBones);
    int k, cur = base;
    unsigned newUsed = 0, held = 0;  // v3.65 RZ365C G-N4: the new targets made in this room so far / held by a record here
    memset(st, 0, sizeof *st);
    st->n = m, st->cost0 = base, st->limit = avail > base ? avail : base;
    for (k = 0; k < m; ++k)  // v3.65 RZ365C G-N4: a record lying here of a new target keeps it from the room's other slots
        held |= RmNewHeld(&rec[k]);
    for (k = 0; k < m; ++k) {
        const RmSlot *s = &sc->s[idx[k]];
        const RmRec *r = &rec[k];
        const unsigned pool = pool0 & ~newUsed & ~(held & ~RmNewHeld(r));  // v3.65 RZ365C G-N4
        RmPick p;
        int ti, delta;
        p.type = s->type, p.variant = s->variant, p.why = RMW_SAME, p.drop = 0, p.again = 0;  // v3.51 SN351: + again
        const int rStock = r->type == s->type && r->variant == s->variant, rKeeps = r->type >= 0 && !(in->reroll && r->here);
        const int dead = (in->dead >> k & 1u) && r->type >= 0 && r->here && (r->ours || rStock);  // v3.58 RZ358
        p.adopt = (unsigned char)RmRecAdopt(r, s);  // v3.50 RM350
        if (in->killed >> k & 1u) {  // v3.58 RZ358: its kill bit: never made (any type); words and record as they are
            p.adopt = 0, p.why = RMW_KILLED;
        } else if (dead) {  // v3.58 RZ358: its body lies here: the type it died as (the reroll never brings it back)
            p.adopt = 0, p.type = (unsigned char)r->type, p.variant = (unsigned char)r->variant, p.why = RMW_DEAD;
        } else if (s->event && !in->released && !in->eventRoll) {  // v3.51 SN351: an event dog before its release: as placed
            // v3.75 R2 (U-1): eventRoll: rolled as the others. Its events read nothing of it (00A: EventPlayCutsceneInit /
            // EventCutscene04Update / 0x4EE110 play cut-scene 4 and set flag 0x130, 04A: CynthiaJoin; en_48bdb0.c: only the dog's
            // own task 0x492C00 waits for the flag): a Sniffer Dog drawn keeps mode 6 / 7 (asleep as placed), another type is
            // made awake with the plain mode word (RmModeWord)
            p.adopt = 0, p.why = RMW_EVENT;
        } else if (r->type >= 0 && !r->ours && !p.adopt) {  // v3.49 fix2: not Refined's record: as placed, the record kept
            p.why = rStock ? RMW_AWAY : RMW_OTHER;   // v3.50 RM350: the stock one elsewhere = recorded elsewhere (was SAME)
        } else if (!p.adopt && rKeeps && !rStock && (ti = RmTargetIndex(r->type, r->variant)) >= 0 && (pool >> ti & 1u)) {
            p.type = (unsigned char)r->type, p.variant = (unsigned char)r->variant, p.why = RMW_STICKY;
        } else if (!p.adopt && r->type >= 0 && !rStock && !r->here) {
            p.why = RMW_AWAY;
        } else if (p.adopt || !rKeeps || !rStock) {  // v3.50 RM350: + an adopted record: rolled as a fresh placement
            const unsigned key = RzVisitKey(RmSlotKey(in->seed, in->stage, in->half, s->room, s->n), in->visit);
            int t = RmDrawTarget(pool, in->q, key, in->legacy);  // v3.65 RZ365C: (was RmNthBit(pool, key % cnt))
            if (t < 0) {
                p.why = RMW_NONE;
            } else {
                if (in->rollAgain && kRmTargets[t].type == s->type && RmPoolOther(pool, s->type)) {  // v3.51 SN351: once more
                    const int t2 = RmDrawTarget(pool, in->q, RmAgainKey(key), in->legacy);  // v3.65 RZ365C (the same pool)
                    if (t2 >= 0) t = t2;  // (never -1 here: the pool is not empty)
                    p.again = 1;
                }
                p.type = kRmTargets[t].type, p.variant = kRmTargets[t].variant, p.why = RMW_ROLL;
            }
        }
        // v3.75 R2: a Hummer's spot or a hanging one's (RmHighSpot; another type than the stock one: the stock type keeps its
        // whole mode word, the turn too); for a Hummer the same rule as before (a walker is never a Hummer)
        if (p.why != RMW_DEAD && p.type != s->type && RmHighSpot(s->type, s->mw) && !RmIsFlyer(p.type) &&
            !(floorOk && floorOk[k]))  // v3.58 RZ358: (a body lies where it died)
            p.type = s->type, p.variant = s->variant, p.why = RMW_FLOOR;
        delta = RmPlaceCost(p.type) - RmPlaceCost(s->type);
        if (delta > 0 && cur + delta > st->limit && p.why != RMW_DEAD) {  // v3.58 RZ358: (a body is never made another type)
            p.type = s->type, p.variant = s->variant, p.why = RMW_BONES;
            delta = 0;
        }
        cur += delta;
        if (r->type >= 0 && (r->ours || p.adopt) && r->here && !(r->type == p.type && r->variant == p.variant) &&
            p.why != RMW_KILLED && p.why != RMW_DEAD)  // v3.58 RZ358: a dead one's record is never deleted
            p.drop = 1;  // fix2: + ours  // v3.50 RM350: + adopted
        if (p.why != RMW_KILLED && (ti = RmTargetIndex(p.type, p.variant)) >= 0 && (RM_NEW_TARGETS >> ti & 1u))
            newUsed |= 1u << ti;  // v3.65 RZ365C G-N4: one of each new target a room load (a later slot draws another)
        out[k] = p;
        {
            const int changed = p.type != s->type || p.variant != s->variant;
            st->changed += changed;
            st->adopted += p.adopt, st->adoptChanged += p.adopt && changed;  // v3.50 RM350
            st->rollStock += p.why == RMW_ROLL && !changed, st->same += p.why == RMW_SAME;
            st->again += p.again, st->event += p.why == RMW_EVENT, st->eventPlanned += s->event && p.why != RMW_EVENT && p.why != RMW_KILLED && p.why != RMW_DEAD;  // v3.51 SN351  // v3.58 RZ358: (a dead dog is not planned)
            st->dead += p.why == RMW_DEAD, st->killed += p.why == RMW_KILLED;  // v3.58 RZ358
        }
        st->sticky += p.why == RMW_STICKY, st->away += p.why == RMW_AWAY, st->bones += p.why == RMW_BONES;
        st->floor += p.why == RMW_FLOOR, st->none += p.why == RMW_NONE, st->drops += p.drop, st->other += p.why == RMW_OTHER;
    }
    st->cost = cur;
}
// v3.50 RM350: a pick put back to the stock type after the plan (its files, its words): the counts follow; a record of
// Refined's (or adopted) in this room of another type than the stock one is dropped; an adopted record (the stock type)
// stays. why: the new reason
static void RmPickBack(RmPick *p, const RmSlot *s, const RmRec *r, RmPlanStat *st, int why)
{
    if (p->type != s->type || p->variant != s->variant) {
        --st->changed;
        if (p->adopt) --st->adoptChanged;
    }
    if (p->drop) --st->drops;
    p->type = s->type, p->variant = s->variant, p->why = (unsigned char)why;
    p->drop = r->type >= 0 && (r->ours || p->adopt) && r->here && !(r->type == s->type && r->variant == s->variant);  // fix2: + ours
    st->drops += p->drop;
}
// a pick whose files could not be loaded goes back to the stock type (its record, if any, of the pick's type: dropped)
static void RmRevertPick(RmPick *p, const RmSlot *s, const RmRec *r, RmPlanStat *st)
{
    RmPickBack(p, s, r, st, RMW_FILES);  // v3.50 RM350 (the same rule, shared with the words' fallback)
    ++st->files;
}
// v3.58 RZ358: a dead pick (RMW_DEAD of another type than the stock one) that cannot be made as its body's type here (its
// files, a word that is not the stock value), or a body of Refined's in a room left as placed (Enemies Off, a full room):
// the body record stays and the placement stays empty for this room's script run (its kill bit set for the run and
// cleared right after it: the gate's 3, as Enemies Follow keeps a follower's home empty) when it has a kill index
// (RMD_HIDE); without one nothing can keep it dead and keep the record safe for the stock create: the record goes as
// before v3.58 (RMD_LOST, logged; no stock source placement lacks a kill index: test/rzmon_sim_test.c)
enum { RMD_HIDE = 1, RMD_LOST = 2 };
static int RmDeadFallback(const RmSlot *s) { return s && s->kill > 0 ? RMD_HIDE : RMD_LOST; }

// ---------------------------------------------------------------- v3.58 RZ358: Extra Enemies' copies draw their own types
// With Enemies Same World / All Worlds each copy (k = 1..3) of a randomized room's original draws its own type by the
// placements' rules and seed (RmPool: the world's or every world's targets, the story rule, the Gum Heads' guard), salted
// by k, so copies differ from their original and from each other; the visit salt is the placements' (Reroll By Room /
// By World). A copy may be every target but the Tremer (Enemy Copies never copies 09). Originals that are no source, or
// whose plan kept them out of the draw (a body, a kill bit, an event dog asleep, another writer's record, recorded
// elsewhere), keep copies of their own type.
#define RM_TREMER_TARGET (1u << 6)                           // kRmTargets[6] = 09 v0 (test/rzmon_sim_test.c checks it)
#define RM_COPY_TARGETS (RM_ALL_TARGETS & ~RM_TREMER_TARGET & ~RM_NEW_TARGETS)  // v3.65 RZ365C G-N5: never one of the six new
#define RM_COPY_K 3                                          // = enemies_sim.h ENM_COPY_MAXK (x4)
static int RmCopiesDrawn(int type, int why)  // does an original made as `type` (its plan's why) get copies of drawn types?
{
    if (!EnmCopyMonster(type) || type == 0x11) return 0;
    return why != RMW_DEAD && why != RMW_KILLED && why != RMW_EVENT && why != RMW_OTHER && why != RMW_AWAY;
}
static unsigned RmCopyKey(const RmPlanIn *in, const RmSlot *s, int k)
{
    return RzHash4(RzVisitKey(RmSlotKey(in->seed, in->stage, in->half, s->room, s->n), in->visit), 0x434F5059u, (unsigned)k,
                   0x524D3538u);
}
// copy k of slot s: the target index it is made as, -1 = none in the pool (it keeps its original's type)
// v3.65 RZ365C: drawn by RmDrawTarget (the shares; the legacy draw = v3.64's RmNthBit(pool, key % cnt))
static int RmCopyDraw(const RmPlanIn *in, const RmSlot *s, int k)
{
    if (!in || !s || k < 1 || k > RM_COPY_K) return -1;
    return RmDrawTarget(RmPool(in) & RM_COPY_TARGETS, in->q, RmCopyKey(in, s, k), in->legacy);
}
// The enemy records at a room exit (recevict.inc's alloc: a free slot, else a copy's record, else the game's lowest
// class): may the room's copies write theirs without taking a real record? Worst case every real write comes first: those
// take the free slots, then the other stages' monster records (classes 1 / 2 / 6, the game's own first choice); the first
// copy's write then finds a free slot, or another stage's record, only while freeRecs + otherStage > realWrites; after it
// the table holds a copy's record, which every later write takes first. RM_CRG_STRICT: a free slot only (no real record of
// any stage); RM_CRG_OFF: v3.57 (no test). realWrites = the room's real enemies (each writes at the exit) and the
// followers still on their way. [Gameplay] CopyRecordGuard (hidden, enemies.inc).
enum { RM_CRG_OFF, RM_CRG_WORLD, RM_CRG_STRICT, RM_CRG_N };
static int RmCopyRecordsOk(int mode, int freeRecs, int otherStage, int realWrites)
{
    if (mode == RM_CRG_OFF) return 1;
    if (mode == RM_CRG_STRICT) return freeRecs > realWrites;
    return freeRecs + otherStage > realWrites;
}
// a descriptor made as (type, variant) from slot s's stock words (RmFixDesc, also back to the stock type): the type's 4
// functions (row) and the mode word RmModeWord gives. (A copy of a retyped original that draws the stock type.)
static void RmFixDescTo(unsigned char *desc, const RmSlot *s, int type, int variant, const unsigned *row)
{
    const unsigned mw = RmModeWord(s->type, s->mw, type, variant);
    memcpy(desc + 4, row, 16);
    memcpy(desc + 0x24, &mw, 4);
}

// ---------------------------------------------------------------- the descriptor transform (enemies.inc EnmWalkC)
// A placement rebuilt from its script (Enemy Copies, Enemies Follow's and the wanderers' replays) gets the type it lives
// as: desc+4 .. +0x10 the type's 4 functions (row = 0x615348 + 16 * type, as command 7), desc+0x24 its mode word.
// row: the 4 words of the row (the caller reads them). 1 = changed
static int RmFixDesc(unsigned char *desc, const RmSlot *s, int type, int variant, const unsigned *row)
{
    unsigned mw;
    if (type == s->type && variant == s->variant) return 0;
    memcpy(desc + 4, row, 16);
    mw = RmModeWord(s->type, s->mw, type, variant);
    memcpy(desc + 0x24, &mw, 4);
    return 1;
}

// ---------------------------------------------------------------- records
#define RM_REC_SIZE 0x50
#define RM_REC_N 64
#define RM_SAVE_RECS 0x80  // the records' offset in the 0x1B90 bytes the save copies (from the kill bits 0xFCF010)
static unsigned RmRecId(const unsigned char *r) { unsigned v; memcpy(&v, r + 0x20, 4); return v; }
static int RmRecType(const unsigned char *r) { short v; memcpy(&v, r + 0x24, 2); return v; }
static int RmRecState(const unsigned char *r) { short v; memcpy(&v, r + 0x26, 2); return v; }
static int RmRecVariant(const unsigned char *r) { return (signed char)r[0x33]; }
static int RmRecStage(const unsigned char *r) { return (signed char)r[0x36]; }
static int RmRecRoom(const unsigned char *r) { return (signed char)r[0x37]; }
// the record of script id `id` among n records (state != 0), NULL = none
static const unsigned char *RmRecFind(const unsigned char *recs, int n, unsigned id)
{
    int i;
    for (i = 0; i < n; ++i, recs += RM_REC_SIZE)
        if (RmRecState(recs) != 0 && RmRecId(recs) == id) return recs;
    return NULL;
}
// v3.49 fix2 RZ349-SAVE-001 (Codex inspection 2): provenance. For every source placement whose room Refined built (its
// plan, or Monsters Off / left as placed) the table holds the script id, the type and variant Refined made it as and the
// stock ones (this session, memory only; an entry is kept while a record of Refined's with that type lives in another
// room: a follower, a wanderer). A record is Refined's ("ours") only while it still holds exactly that type and variant;
// only such a record is ever deleted, filtered from a save or used for a rebuilt placement. Every other mismatch (another
// mod, the cheat table, a record of Refined's that another writer changed later) is left alone.
#define RM_PROV_N 512  // (the stock scripts: 235 sources, + 27 of the single-script stages under either half's id)
typedef struct { unsigned id; unsigned char type, variant, stockType, stockVariant; } RmProvE;
typedef struct { int n, full; RmProvE e[RM_PROV_N]; } RmProv;
static const RmProvE *RmProvFind(const RmProv *p, unsigned id)
{
    int i;
    for (i = 0; p && i < p->n; ++i)
        if (p->e[i].id == id) return &p->e[i];
    return NULL;
}
static void RmProvPut(RmProv *p, unsigned id, int type, int variant, int stockType, int stockVariant)  // add or overwrite
{
    RmProvE *e = (RmProvE *)RmProvFind(p, id);
    if (!e) {
        if (p->n >= RM_PROV_N) {
            ++p->full;  // (not with the stock scripts: such a placement's records are then nobody's: left alone)
            return;
        }
        e = &p->e[p->n++];
        e->id = id;
    }
    e->type = (unsigned char)type, e->variant = (unsigned char)variant;
    e->stockType = (unsigned char)stockType, e->stockVariant = (unsigned char)stockVariant;
}
// a live record that Refined made: its id is in the table and it holds exactly the type and variant Refined made it as
static int RmProvOurs(const RmProv *p, const unsigned char *r)
{
    const RmProvE *e;
    if (!r || RmRecState(r) == 0 || !(e = RmProvFind(p, RmRecId(r)))) return 0;
    return RmRecType(r) == e->type && RmRecVariant(r) == e->variant;
}
// ... and that type is not its placement's stock one (a randomized monster)
static int RmProvRetyped(const RmProv *p, const unsigned char *r)
{
    const RmProvE *e = RmProvOurs(p, r) ? RmProvFind(p, RmRecId(r)) : NULL;
    return e && !(e->type == e->stockType && e->variant == e->stockVariant);
}
// Monsters Off / a room left as placed: a record in this room (stage, room) is deleted only when it is Refined's randomized one
static int RmOffDrops(const RmProv *p, const unsigned char *r, int stage, int room)
{
    return r && RmRecRoom(r) == room && RmRecStage(r) == stage && RmProvRetyped(p, r);
}
// the save filter: in the copy the save made (64 records), every record of a monster Refined randomized (RmProvRetyped) is
// cleared as EnemyRecordDelete 0x464380 clears one (0x50 zero bytes): a save never holds a monster Refined randomized (it
// comes back as placed). Every other record stays, also one of another type that Refined did not make. The live records
// are not touched. n cleared (nothing while Refined randomized nothing)
// v3.58 RZ358: before RmSaveClean, a randomized monster lying dead (its record: state 0x0B, a monster's type, a world
// stage, a kill index) stays dead in the save: its kill bit is set in the save's own copy of the kill bits (bits: the
// 32 dwords at the copy's start; the record is then cleared by RmSaveClean as before). After a load the gate answers 3
// whatever the placement is made as (no record of another type for the stock create); Enemies Return clears that bit
// when it brings the room's / world's dead back (By Room / By World), as the game's own kill bits. A pinned ghost (its
// 0x0B is the Sword's) and a body without a kill index are left to RmSaveClean (back as placed after a load: as v3.57).
// *lost = such bodies without a kill index. Returns the bodies kept dead.
static int RmSaveKeepDead(unsigned char *bits, const unsigned char *recs, const RmProv *p, int *lost)
{
    int i, n = 0;
    if (lost) *lost = 0;
    if (!p || !p->n) return 0;
    for (i = 0; i < RM_REC_N; ++i, recs += RM_REC_SIZE) {
        short k;
        int w;
        unsigned m, v;
        if (!RmProvRetyped(p, recs) || RmRecState(recs) != 0x0B || EnmGhostType(RmRecType(recs))) continue;
        memcpy(&k, recs + 0x30, 2);
        if (k <= 0 || !EnmKillBit(RmRecStage(recs), k, &w, &m) || RmRecStage(recs) < 2 || RmRecStage(recs) > 8) {
            if (lost) ++*lost;
            continue;
        }
        memcpy(&v, bits + 4 * w, 4);
        v |= m;
        memcpy(bits + 4 * w, &v, 4);
        ++n;
    }
    return n;
}
static int RmSaveClean(unsigned char *recs, const RmProv *p)
{
    int i, n = 0;
    if (!p || !p->n) return 0;
    for (i = 0; i < RM_REC_N; ++i, recs += RM_REC_SIZE)
        if (RmProvRetyped(p, recs)) {
            memset(recs, 0, RM_REC_SIZE);
            ++n;
        }
    return n;
}

// ---------------------------------------------------------------- patch-and-restore: one word list per room-script run
// (rando_sim.h's RzPatchOne / RzRestoreAll; the same levels as the Items' list: push at the run's start, pop in the
// __finally after the runner, the deepest first)
#define RM_PATCH_MAX (6 * RM_ROOM_MAX)  // a type word, a mode word and a y word a placement at most  // v3.56 RE356: + x / z (Spawn Site: 5)  // v3.70 P4: + Cynthia's command word (6)
typedef struct { RzPatchRec rec[RZ_DEPTH][RM_PATCH_MAX]; int n[RZ_DEPTH]; int depth; } RmPatchStack;
static int RmStackPush(RmPatchStack *s)
{
    const int d = s->depth++;
    if (d >= 0 && d < RZ_DEPTH) s->n[d] = 0;
    return d;
}
static int RmStackAdd(RmPatchStack *s, int d, unsigned *word, unsigned stock, unsigned now)  // 1 = written
{
    RzPatchRec *r;
    if (d < 0 || d >= RZ_DEPTH || s->n[d] >= RM_PATCH_MAX) return 0;
    r = &s->rec[d][s->n[d]];
    r->word = word, r->stock = stock, r->now = now;
    if (!RzPatchOne(r)) return 0;
    ++s->n[d];
    return 1;
}
static int RmStackTrim(RmPatchStack *s, int d, int keep)
{
    int other;
    if (d < 0 || d >= RZ_DEPTH || s->n[d] <= keep) return 0;
    other = RzRestoreAll(&s->rec[d][keep], s->n[d] - keep);
    s->n[d] = keep;
    return other;
}
static int RmStackPop(RmPatchStack *s, int d)
{
    int k, other = 0;
    if (d < 0) d = 0;
    for (k = (s->depth < RZ_DEPTH ? s->depth : RZ_DEPTH) - 1; k >= d; --k) other += RmStackTrim(s, k, 0);
    s->depth = d;
    return other;
}

#endif
