// v3.65 PHASE0 (FROZEN): the cross-worker interfaces of the Randomizer round (staging\v365_rando\DESIGN.md r3, section 12
// "Interfaces"; contracts in staging\v365_rando\w0_phase0\PHASE0.md). Included once by sh4windowmod.c, right before
// MsgText (after OlText: the stubs answer with its blank text), so every .inc after it sees every prototype.
//
// THE SCHEME. Each owner has one section: the prototypes (frozen: never change one; report a wrong one in BUILD_NOTES.md)
// and, under `#if !V365_HAVE_<OWNER>`, stub bodies that compile and return safe defaults, each tagged
// `// v3.65 PHASE0 STUB (owner W-x)`. An owner that defines the real bodies (in its own .inc / .h, anywhere after this
// include) changes its ONE line `#define V365_HAVE_<OWNER> 0` to `1` in this file (or defines the macro before this
// include) and the stubs drop out; a body defined while its stub is still in is a compile error (C2084), a prototype
// whose body never comes is one too (C2129), so nothing half-merged links. The sections are far apart, so the five
// one-line flips merge as separate hunks; the merge may then delete the stub blocks. Owners: V365_HAVE_WR (W-R settings
// + weight storage), V365_HAVE_WB (W-B Item Types), V365_HAVE_WC (W-C Enemy Types), V365_HAVE_WD (W-D Supply Weights +
// drops), V365_HAVE_WE (W-E cheats). W-A provides nothing here (it consumes the row functions and texts).
// Put Down (Pd*) is NOT declared here: it is being redesigned as a "discard broken items" prompt; W-E adds its own.
// The pure model (lists, entries, masks, WTW_* grey reasons, WTE_* edit results, the vectors) is weights_sim.h.
#ifndef V365_IFACE_H
#define V365_IFACE_H
#include "weights_sim.h"

// the stubs' blank text (OlText's OLW_RESERVED, "") and its id: a stub's description / text shows nothing
#define V365_BLANK_ID (MSG_V53 + OLT_NONE)
#define V365_BLANK_TEXT ((const BYTE *)g_txtOl[OLT_NONE])

// WtPlanShares / WtSupplyShares result flags
#define WTP_LEGACY 0x01u    // the list's legacy predicate holds: run v3.64's draw verbatim (DESIGN 2 "Legacy draw")
#define WTP_REROLLED 0x02u  // the shares were rerolled (Reroll By World / By Room, RerollSpread != 1)
#define WTP_EMPTY 0x04u     // no entry of E is on: out is all 0 (Items keep the stock item, Enemies RMW_NONE, Supply none)
#define WTP_TILT 0x08u      // WtSupplyShares: [SupplyWeights] ClassTilt is 1 (the two-stage draw by class)

// =================================================================================== W-R (settings, weight storage)
#ifndef V365_HAVE_WR
#define V365_HAVE_WR 1  // W-R: set to 1 when wtstore.inc / randomizer.inc define every function of this section  // v3.65 RZ365R: the real bodies (randomizer.inc, wtstore.inc)
#endif
// --- for the plans (W-B RzPlanNow, W-C RmFillIn / GcPlan / RmCopyPick, W-D DropDecideClass); safe from the game thread
static int WtPlanShares(int list, WtMask E, unsigned rerollK, unsigned *out);  // out[WT_N_MAX]; WTP_* flags
static int WtGetEffective(int list, WtMask E, unsigned *out);  // out[WT_N_MAX] = WtEffective(stored s, E); returns the count on
static int WtSupplyShares(unsigned *out);  // out[WT_N_SUPPLY] = the stored Supply s (no reroll); WTP_LEGACY / WTP_TILT
static int RzRerollNow(void);  // the Reroll setting now: RZR_ROOM 0 / RZR_WORLD 1 / RZR_OFF 2
static unsigned RzVisitSalt(int stage, int room);  // v3.64 (randomizer.inc:56), unchanged; Off -> 0 (W-R)
static int RzGameMode(void);    // *(DWORD *)0x13D1AA0 in a game (0 normal, 1 One Weapon, 2 the third mode); 0 at the title
static int RzWeaponsOut(void);  // RzGameMode() == 1 && OneWeaponWeapons Off: no weapon drawn, placed or dropped
static int RzNewGameSeed(void); // a New Game's first room load: roll + write a new seed once (1 = rolled now); W-B calls it
// v3.65 RZ365R: two getters W-B asked for after phase 0 (W-B's BUILD_NOTES "For the merge" 1; not frozen by PHASE0, the
// same prototypes as W-B's randomizer.inc block, whose stubs drop out with V365_HAVE_WR 1)
static int RzIncludeRoomNow(void);     // [Randomizer] IncludeRoom in force: 1 On, 0 Off (forced Off while Items is Off)
static unsigned RzSpotShareNow(void);  // hidden [Randomizer] WeaponSpotShare: 0..100 (default 50), read only, clamped
// --- for the menu (W-A: wtrows.inc thunks, look.inc greys, layout.inc sources); Options thread, under GpLock inside
static int WtShown(int list, int i);       // the shown tenths 0..1000 (one decimal), -1 = grey (not eligible here)
static int WtEdit(int list, int i, int points);  // a step of `points` on entry i -> WTE_*; points 0 = the hold ended (v3.68 A368: in tenths of a percent);
                                                  // i -1 = the cursor left the row / page / Options (settle, forget the ref; list -1 = all)
static int WtGreyWhy(int list, int i);     // WTW_* (0 = live): RzMenuItemMask / RmMenuEnemyMask / DropMenuMask + the DEPS
static int WtRoll(int list);               // Roll Weights (WT_ITEMS / WT_ENEMIES): 1 = rolled, 0 = refused
static int WtRowChanged(int list, int i);  // the yellow mark: s[i] differs from the Options-open snapshot
static int __cdecl RzInOneWpn(BYTE *cfg, int count);  // One Weapon Mode (both rows: OLS_RZ_ONEWPN_I / _S)
static int __cdecl RzGetOneWpn(void);                 // 0 Off / 1 On
static int __cdecl RzDescOneWpn(void);                // its value line's text id (V65 + 32..79)
static int __cdecl RzInLimits(BYTE *cfg, int count);  // v3.69 P4: Weapon Limits Safe / Off (both rows: OLS_RZ_LIMITS_I / _S)
static int __cdecl RzGetLimits(void);                 // 0 Safe / 1 Off
static int __cdecl RzDescLimits(void);                // its value line's text id (MSG_V66 + 118 / 119)
static DWORD g_rzIdsLimits[2];                        // its two value ids (MSG_V66 + 116 / 117; randomizer.inc fills them)
static int RzLimitsOff(void);                         // [Randomizer] WeaponLimits Off (randomizer.inc)
static unsigned long long PsHookBitsL(int off);       // v3.73 P2: PsHookBits for the masks (Safe: the Torch only while its net runs)
static unsigned long long PsHookBits(void);           // pickscript.inc: the answered weapons (bit item - 0x10), the Refined Pistol / Torch ones only while the message hook is Refined's
static int __cdecl RzInRollNow(BYTE *cfg, int count);      // the action rows (value-less)
static int __cdecl RzInRollItems(BYTE *cfg, int count);
static int __cdecl RzInRollEnemies(BYTE *cfg, int count);
// v3.65 MERGE: the phase-0 stubs of this section are deleted (every V365_HAVE_* is 1: one real body per interface)

// =================================================================================== W-B (Item Types draw)
#ifndef V365_HAVE_WB
#define V365_HAVE_WB 1  // v3.65 RZ365B: randomizer.inc defines RzMenuItemMask. W-B: set to 1 when randomizer.inc / rando_sim.h define RzMenuItemMask
#endif
// the Item Types rows' eligible mask now and each excluded entry's WTW_* reason (why[WT_N_MAX]; 0 for an eligible one):
// never placeable, owned (in a game), the Same World set of the stage in hand, RzWeaponsOut(); the title: never placeable
static void RzMenuItemMask(WtMask *E, unsigned char *why);
// v3.65 MERGE: the phase-0 stubs of this section are deleted (every V365_HAVE_* is 1: one real body per interface)

// =================================================================================== W-C (Enemy Types + guards)
#ifndef V365_HAVE_WC
#define V365_HAVE_WC 1  // W-C: set to 1 when rzmon.inc defines RmMenuEnemyMask and RmIsRetypedId  // v3.65 RZ365C: the bodies are in rzmon.inc
#endif
// the Enemy Types rows' eligible mask (why[WT_N_MAX]): the Gum crash guard (both Gum rows), Same World (the scan's world
// set), the Wheelchair while WheelchairSubway = 0 and no source can be retyped in its path rooms (WTW_NO_ROOM)
static void RmMenuEnemyMask(WtMask *E, unsigned char *why);
// 1 = RmProv shows this enemy record id retyped by Refined (G-S6: a retyped story ghost rolls the victims' drop class)
static int RmIsRetypedId(unsigned id);
static unsigned RmLiveTargets(void);  // v3.65 FIX1 R3: rzmon.inc (G-S7 in enemies.inc's arrival hook)
// v3.65 MERGE: the phase-0 stubs of this section are deleted (every V365_HAVE_* is 1: one real body per interface)

// =================================================================================== W-D (Supply Weights + drops)
#ifndef V365_HAVE_WD
#define V365_HAVE_WD 1  // v3.65 RZ365D: drops.inc defines them. W-D: set to 1 when drops.inc defines DropMenuMask and DropModelResident
#endif
// the Supply Weights rows' eligible mask (why[WT_N_MAX]): never drops, already yours, needs the pistol / revolver, its
// model not loaded here, RzWeaponsOut()
static void DropMenuMask(WtMask *E, unsigned char *why);
// 1 = the item's pickup model and texture (0x4F4710 / 0x4F4750: non-zero, not -1) are both resident (0x5736D0): the old
// inline test of DropOnEvent (drops.inc:1158-1166), called before a weapon is drawn or put down
static int DropModelResident(int item);
// the v3.64 drops API, frozen read-only (DESIGN 13.3; prototypes only: drops.inc keeps the bodies and their behaviour)
static int DropSpawnAt(int item, const float *p, float yaw, int *recI);
static void DropFloor(const float *p, float *out);
static BYTE *DropRec(int i);
static int DropRecOurs(const BYTE *r);
static unsigned DropMarkCheck(unsigned word74, unsigned key, int item, int stage, int room, unsigned px, unsigned pz);
// v3.65 MERGE: the phase-0 stubs of this section are deleted (every V365_HAVE_* is 1: one real body per interface)

// =================================================================================== W-E (cheats: Unbreakable)
#ifndef V365_HAVE_WE
#define V365_HAVE_WE 1  // W-E: set to 1 when unbreakable.inc defines UbIn / UbGet / UbDesc / UbText  // v3.65 CH365E: 1 (unbreakable.inc, discard.inc)
#endif
// Gameplay > Combat > Unbreakable (W-A's source OLS_UNBREAK: `*a = UbIn`; MsgText routes MSG_V65 + 320..323 to UbText)
static int __cdecl UbIn(BYTE *cfg, int count);
static int __cdecl UbGet(void);   // 0 Off / 1 On (0 while unavailable)
static int __cdecl UbDesc(void);  // the value line's id: V65 + 321 Off, 322 On, 323 unavailable
static const BYTE *UbText(int id);  // the texts of MSG_V65 + 320..323
// v3.65 CH365E: Gameplay > Items > Discard Broken (W-E's own, added here as PHASE0.md says "W-E declares its own"; W-A's source
// OLS_DISCARD (was OLS_PUTDOWN): `*a = DcIn`; MsgText routes MSG_V65 + 324..335 to DcText; bodies in discard.inc)
static int __cdecl DcIn(BYTE *cfg, int count);
static int __cdecl DcGet(void);   // 0 Off / 1 On (0 while unavailable)
static int __cdecl DcDesc(void);  // the value line's id: V65 + 325 Off, 326 On, 327 unavailable
static const BYTE *DcText(int id);  // the texts of MSG_V65 + 324..335 (328 = the prompt "It's broken. Discard?")
// v3.65 MERGE: the phase-0 stubs of this section are deleted (every V365_HAVE_* is 1: one real body per interface)

#endif
