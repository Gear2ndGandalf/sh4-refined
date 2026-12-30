// v3.73 P3 / P4 (CONTRACT_P3P4.md 2.1 / 2.2, unit U6): the dynamic-row engine's shared state and the providers' interface.
// Included once by sh4windowmod.c right after v365_iface.h (before MsgText: DyText), so every .inc after it (custom.inc's
// rescan, packrows.inc, presets.inc, modrows.inc, look.inc, layout.inc, dynrows.inc) sees the slots and every prototype.
//
// THE SCHEME (as v365_iface.h). The engine (dynrows.inc, layout.inc OlDyRefill) owns the 35 dynamic slots g_dy[] and their
// texts; two providers bind slots to their lists: P3 packs (src\packrows.inc, unit U2: slots 0 .. 15) and P4 presets
// (src\presets.inc, unit U5: slots 16 .. 34). Each provider has one switch below, `#define V373_HAVE_PACKS 0` /
// `#define V373_HAVE_PRESETS 0`: while it is 0 the stubs below compile and every slot of that provider's pages stays hidden
// (shown = 0), and sh4windowmod.c does not include the provider's file. A provider that lands changes ITS ONE line to 1 (or
// defines the macro to 1 before this include, e.g. /DV373_HAVE_PACKS=1): the stubs drop out and its .inc is included.
// Every provider function is `static` (one translation unit) and must be defined with exactly the prototype below; a body
// defined while its stub is in is a compile error (C2084), a prototype whose body never comes is one too (C2129).
#ifndef V373_IFACE_H
#define V373_IFACE_H

#ifndef V373_HAVE_PACKS
#define V373_HAVE_PACKS 1    // U2 (packrows.inc) sets 1
#endif
#ifndef V373_HAVE_PRESETS
#define V373_HAVE_PRESETS 1  // U5 (presets.inc) sets 1
#endif

// ---------------------------------------------------------------- the slots (layout_sim.h DY_N 35, OLDYN rows)
enum { DYR_NONE, DYR_PACK, DYR_RELOAD, DYR_UNDO, DYR_SAVE, DYR_PRESET,
       DYR_PACKSW, DYR_CHEAT,
       DYR_PACKS, DYR_CHFOLDER,
       DYR_PE, DYR_PEFOLDER };  // v3.97.0 OPTIONS: a setting of Playable Eileen (a value row), the folder row of her page (blue); peopt.inc  // v3.74 PACKS374: page 39's Packs row (slot 0, a value row whose value is the pack's name) and the
                                  // Cheats folder row (slot 1, action-shaped, drawn blue). DYR_PACK .. DYR_PRESET and DYR_PACKSW: no slot has them now  // v3.74 MENU374B: pages 43 / 44: the pack's switch (slot 35), its cheats (36 .. 44): On / Off value rows
#define DY_KEY_MAX 65  // = custom_sim.h CU_NAME_MAX (checked in dynrows.inc): a pack folder name, or a preset's "<root>|<stem>"
typedef struct {
    int role, shown, value, grey, yellow;  // role: DYR_* (fixed per slot, dynrows.inc); value: the getter's answer; grey / yellow: the provider's
    int index;                             // the provider's list index bound at the last refill (a hint only)
    char key[DY_KEY_MAX];                  // the identity bound: a pack folder name / a preset's "<root>|<stem>" ("" = none)
} DySlot;
static DySlot g_dy[DY_N];
// each slot's value table (the record's ids, count 2). Pack slots start as Off / On (layout.inc g_olOnOffIds, One-Hit Kill's
// texts); DyPackValIds switches a pack slot to "Off (folder)" / back. Action slots (Reload, Undo, Save, presets): { 0, 0 }
static DWORD g_dyValIds[DY_N][2];

// the engine's calls for the providers (dynrows.inc)
static void DySetText(int slot, const char *label, const char *line);  // label and line: sanitised to ASCII, cut to 18 / 52, Encode
static void DySetLine(int slot, const char *line);                     // the line alone (the same rules)
static void DyPackValIds(int slot, int folderOff);                     // a pack slot's values: 1 = "Off (folder)" both, 0 = Off / On
static void DyBlankVal(int slot);                                      // v3.74 MENU374B: a value slot draws no value (the "N more" row)
static void DySetPacksValue(const char *name);                         // v3.74 PACKS374: the Packs row's value (ASCII, cut to 24 with "...")
static int DyRowGrey(int slot);     // g_dy[slot].grey (look.inc Lk65RowGrey)
static int DyRowChanged(int slot);  // g_dy[slot].yellow (layout.inc OlSrcChangedAt)
static const BYTE *DyText(int id);  // MsgText: MSG_V73 + 0 .. DY_TITLE40 - 1
static void OlDyRefill(int lp);     // layout.inc: recompose page lp (39 .. 42) from its template; SubScreen / ResetPages only

// ---------------------------------------------------------------- P3: packs (packrows.inc, U2)
// PkBindPage(39): slots 0 .. 4 (packs 1-5) and 5 (Reload Now, always shown); PkBindPage(40): slots 6 .. 15 (packs 6-15).
// Each call sets shown / value / grey / key / index and the texts (DySetText) of its slots. PkShownMore: 1 = page 40 has rows.
// The inputs are the rows' (dynrows.inc DyRowInput): PkRowInput on Left / Right / Enter (it calls StepValue itself);
// PkReloadInput only on a confirmed press (the engine checked FcClickOk and played the confirm sound). Each returns 0.
// PkSnapshot / PkChanged / PkDiscard: from modrows.inc MrSnapshot / MrChanged / MrDiscard (the Options' open / exit question / No).
// PkRebindShown: the end of custom.inc CuRescanNow (U2's call): the bound slots' value / grey / line by key, never a row count.
static void PkBindPage(int lp);
static int PkShownMore(void);
static int PkPacksInput(int slot);   // v3.74 PACKS374: the Packs row (was PkRowInput / PkReloadInput)
static int PkCheatsInput(int slot);  // v3.74 PACKS374: the Cheats folder row
static void PkSnapshot(void);
static int PkChanged(void);
static void PkDiscard(void);
static void PkRebindShown(void);
// v3.74 MENU374B (NOTES_MENU374.md Part C item 2; packrows.inc): a pack's page with its cheats, pages 43 / 44, slots 35 .. 44.
// CpOpen: a pack row's / Your Cheats' Enter or label click when its cheats.ini lists a cheat (asks the page, returns the row
// code). CpBindPage(43 / 44): layout.inc OlDyRefill. CpOpener(lp): the slot that opened lp (-1 = Your Cheats, -2 = none).
// CpRowInput: the slots' input. CpSnapshot / CpChanged / CpDiscard: modrows.inc MrSnapshot / MrChanged / MrDiscard.
static int CpHasCheats(const char *folder);
static int CpOpen(int lp, int from, const char *folder);
static void CpBindPage(int lp);
static int CpOpener(int lp);
static int CpRowInput(int slot);
static void CpSnapshot(void);
static int CpChanged(void);
static void CpDiscard(void);
static void CpRefresh(void);

// v3.74 PACKS374 (presets.inc): a pack's settings.ini against presets_undo.ini's record (Amendment A1): the same = nothing; else
// the undo file's values back, then the active pack's settings applied and recorded. At the start (custom.inc, first re-read)
// and at every switch of the Packs row (packrows.inc PkPacksApply).
static void PsPackSync(const char *why);

// ---------------------------------------------------------------- P4: presets (presets.inc, U5)
// PsBindPage(41): slots 16 (Undo Last Preset), 17 (Save as Preset), 18 .. 24 (presets 1-7); PsBindPage(42): 25 .. 34
// (presets 8-17). PsShownMore: 1 = page 42 has rows. The three inputs run only on a confirmed press (as PkReloadInput).
// v3.74 PACKS374: the Presets page is gone (Undo / Save / the preset rows / Delete): no provider function is left here
// v3.74 MENU374B (NOTES_MENU374.md Part C item 3): PsArmInput: dynrows.inc DyRowInput on a preset row before its confirm test (1 =
// taken: keyboard Right armed a delete of your own preset, Enter / a click on the armed row deleted it, another key disarmed, or a
// refusal); PsArmFrame: look.inc once a frame (the cursor off the armed row, or another page, disarms)

// ---------------------------------------------------------------- v3.97.0 OPTIONS: Playable Eileen's settings (peopt.inc)
// slots 21 .. 33 = her 13 rows, 34 = the folder row (packrows.inc hides 2 .. 20 only); the texts of slots 2 .. 20 (no page has them) hold her words
// v3.108.0 COMPANION: Play As went from slot 22 to 21, the row Companion (her v1.55.0) has 22; one slot less for words
#define PEO_S0 21
#define PEO_N 13
#define PEO_FOLDER 34
#define PEO_WS0 2
#define PEO_WSN 19
#define PEO_WMAX 8
#define PEO_W_CUSTOM "Custom"
#include "perows_fwd.h"
static DWORD g_peoIds[PEO_N][PEO_WMAX + 1];  // each row's words (text ids), then "Custom"
static int PeoRowInput(int slot);            // dynrows.inc DyRowInput
static void PeoRefill(int lp);               // SubScreen (the screen is black)
static void PeoOpen(void);                   // ResetPages
static int PeoChanged(void);                 // PadChanged
static void PeoLeave(int keep, const char *why);  // SetResIndex (Yes), DiscardOwn (No), WM_CLOSE: PrwSettle, once, if something is held
static void PeoFrame(int lp);                // look.inc LkRowDraw
static void PeoFrameEnd(void);               // FrameEndC

// ---------------------------------------------------------------- the stubs (until each provider lands)
static void DyHideSlots(int lo, int hi)  // slots lo .. hi: not shown, unbound
{
    int k;
    for (k = lo; k <= hi && k < DY_N; ++k) {
        g_dy[k].shown = 0, g_dy[k].grey = 0, g_dy[k].yellow = 0, g_dy[k].index = -1;
        g_dy[k].key[0] = 0;
    }
}
#if !V373_HAVE_PACKS
static void PkBindPage(int lp) { if (lp == 39) DyHideSlots(0, 5); else if (lp == 40) DyHideSlots(6, 15); }  // v3.73 U6 STUB (owner U2)
static int PkShownMore(void) { return 0; }                                                                  // v3.73 U6 STUB (owner U2)
static void PkSnapshot(void) {}                                                                             // v3.73 U6 STUB (owner U2)
static int PkChanged(void) { return 0; }                                                                    // v3.73 U6 STUB (owner U2)
static void PkDiscard(void) {}                                                                              // v3.73 U6 STUB (owner U2)
static void PkRebindShown(void) {}                                                                          // v3.73 U6 STUB (owner U2)
#endif

#endif
