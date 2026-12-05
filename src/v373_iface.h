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
enum { DYR_NONE, DYR_PACK, DYR_RELOAD, DYR_UNDO, DYR_SAVE, DYR_PRESET };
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
static int PkRowInput(int slot);
static int PkReloadInput(int slot);
static void PkSnapshot(void);
static int PkChanged(void);
static void PkDiscard(void);
static void PkRebindShown(void);

// ---------------------------------------------------------------- P4: presets (presets.inc, U5)
// PsBindPage(41): slots 16 (Undo Last Preset), 17 (Save as Preset), 18 .. 24 (presets 1-7); PsBindPage(42): 25 .. 34
// (presets 8-17). PsShownMore: 1 = page 42 has rows. The three inputs run only on a confirmed press (as PkReloadInput).
static void PsBindPage(int lp);
static int PsShownMore(void);
static int PsLoadInput(int slot);
static int PsUndoInput(int slot);
static int PsSaveInput(int slot);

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
static int PkRowInput(int slot) { (void)slot; return 0; }                                                   // v3.73 U6 STUB (owner U2)
static int PkReloadInput(int slot) { (void)slot; return 0; }                                                // v3.73 U6 STUB (owner U2)
static void PkSnapshot(void) {}                                                                             // v3.73 U6 STUB (owner U2)
static int PkChanged(void) { return 0; }                                                                    // v3.73 U6 STUB (owner U2)
static void PkDiscard(void) {}                                                                              // v3.73 U6 STUB (owner U2)
static void PkRebindShown(void) {}                                                                          // v3.73 U6 STUB (owner U2)
#endif
#if !V373_HAVE_PRESETS
static void PsBindPage(int lp) { if (lp == 41) DyHideSlots(16, 24); else if (lp == 42) DyHideSlots(25, 34); }  // v3.73 U6 STUB (owner U5)
static int PsShownMore(void) { return 0; }                                                                    // v3.73 U6 STUB (owner U5)
static int PsLoadInput(int slot) { (void)slot; return 0; }                                                    // v3.73 U6 STUB (owner U5)
static int PsUndoInput(int slot) { (void)slot; return 0; }                                                    // v3.73 U6 STUB (owner U5)
static int PsSaveInput(int slot) { (void)slot; return 0; }                                                    // v3.73 U6 STUB (owner U5)
#endif

#endif
