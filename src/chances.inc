// ================================================================ Randomizer > Chances and its three pages (v3.78 CH378; v3.106.0 CHP: new pages)
// Included by layout.inc (before OlBuildPage). The rows are layout.inc's OLK_CHANCE rows (arg = CNR_*), built from layout_sim.h's tables: a record with its
// own input / getter / line thunks per arg (as wtrows.inc), its value text answered when the game asks for it (CnText).
//   - Chances (45): Preset, Save Preset, the three pages, One Weapon Mode, Weapon Limits; the preset overview below them (graph.inc).
//   - Item Drops (46): Item, Rarity, Enemy (All Enemies first), Chance at the Drop Rate in use, Reset This Item, Reset This Page.
//   - World Items (47): Item, Rarity (the same class), Chance, the two resets. Enemy Spawns (49): Enemy, Chance, Ghosts Appear, Reset This Page.
// The rules of the numbers are chpages_sim.h's, none is here. A visit = one of the three pages from its opening until it is left: it keeps the numbers of
// the opening (the window's arrows). v3.119.0 APPLY: the rows of a visit show and change a COPY of the numbers (g_cnD); the row Apply alone puts it into
// the stores (the randomizer, SH4Refined.ini). Leaving the page drops the copy. The two Reset This Page rows and a preset set the stores at once.
// Beside the rows of the three pages stands the window (chpfill_sim.h fills ChpWinIn; chpwin.inc draws it): CnFrame, once a frame, row 0 of the page shown.
// Their row step is 22 (SlotRowStep's 12-row pitch), their description sits lower (descfit.inc DescShift), their arrows left of the window (valbox.inc).
#include "graph_sim.h"
static void GraphSet(const GrIn *in, int lp);  // v3.78 GR378: graph.inc (included after screenfx.inc: its device helpers)
static void GraphOff(void);
#include "chances_sim.h"
#include "chpfill_sim.h"  // v3.106.0 CHP: + the window's types
static void ChpWinSet(const ChpWinIn *in, int lp);  // chpwin.inc
static void ChpWinOff(void);

typedef char CnRowsFit[CN_WHY0 + 1 == CN_LINE0 && CN_WHY1 + 1 < CN_LINE1 && CN_LINE1 + 1 == CN_END && CN_END <= V73_N && CNR_N == 19 && CNR_VALN == 11 ? 1 : -1];
// v3.80 G2: the value text id of row r is MSG_V65 + CN_V65_VAL0 + r (IDS_380.md: G2's V65 96 .. 150; sh4windowmod.c MsgText sends it here)
#define CN_VALID(r) (MSG_V65 + CN_V65_VAL0 + (r))
#define CN_GRAPH_BOTTOM 416.0f  // (the canvas is 448 high: the description's one line sits under it)

static const char *const kCnRarWord[WTD_N] = { OLW_DROPS_RARITY_V_COMMON, OLW_DROPS_RARITY_V_UNCOMMON, OLW_DROPS_RARITY_V_RARE,
                                               OLW_DROPS_RARITY_V_LEGENDARY, OLW_DROPS_RARITY_V_MYTHIC, OLW_DROPS_RARITY_V_ANY_KILL };
static int g_cnEnemy;                    // Item Drops' enemy: 0 = All Enemies, 1 .. 21 = the Enemy Types entry (= the drop table's row) + 1
static int g_cnItem, g_cnWItem;          // the picked item (the weight lists' order, 0 .. 38): Item Drops, World Items
static int g_cnEs;                       // the picked enemy (Enemy Spawns), 0 .. 20
static CnRarPend g_cnPendD, g_cnPendW;   // Item Drops / World Items: the place of the item whose rarity was just changed (chances_sim.h)
// v3.106.0 CHP: the visit (CnVisit / CnVisitEnd)
static struct { int lp; float mult; DtTable t; unsigned s[WT_LISTS][WT_N_MAX]; } g_cnOpen = { -1 };  // everything as the page was opened
// v3.119.0 APPLY: the page's copy. t = classes and drop chances (Item Drops, World Items), w = the shown shares in hundredths of a percent (World Items,
// Enemy Spawns); t0 / w0 = as the copy began; E, dt, wt = what it was made from (another one: a new copy)
static struct { DtTable t, t0; unsigned w[WT_N_MAX], w0[WT_N_MAX]; WtMask one, E; LONG dt, wt; unsigned rev; } g_cnD;  // (one = the items stepped on a single enemy)
static int g_cnOver = -1;                // the enemy (the drop table's row) a refused step would take past 100 % (-1 none)
static char g_cnDoneMsg[64];             // what Apply did
static DWORD g_cnNoVal[2] = { V365_BLANK_ID, V365_BLANK_ID };  // the value table of a row without a value: a blank text, not the game's "Press" (it stood on the window)
static int g_cnArm = -1, g_cnDone = -1;  // the Reset This Page row a first Enter armed / it or the Apply row that was just done (-1 none)
static DWORD g_cnArmTick, g_cnDoneTick;
static unsigned g_cnArmSeen;
static int g_cnSayArg = -1;              // the Rarity row whose class / the Chance row whose step up was refused, until g_cnSayTick
static DWORD g_cnSayTick;
typedef struct { int lp, a, b; float mult, visit; LONG dt, wt0, wt1, wt2; WtMask E; DWORD quarter; unsigned rev; } CnWinSig;  // what the window was filled from
static int g_cnPreset;                   // v3.78 CH378b: the Preset row's picked name (not saved)
static int g_cnPresetArm = -1;           // the preset a first Enter armed (-1 none)
static unsigned g_cnPresetSeen;            // v3.78 V378-003: the last frame the Preset row was the cursor row (WtNowMs)
static DWORD g_cnPresetTick;             // when the armed state / the result message ends
static BYTE g_cnTxtPreset[112];          // the Preset row's line while armed / after a load
static const char *const kCnPresetName[CN_PRESET_N] = {  // v3.85 PS: the ten, in kCnPresets' order
    OLW_CHANCES_PRESET_V_VANILLA, OLW_CHANCES_PRESET_V_GENEROUS, OLW_CHANCES_PRESET_V_CASUAL, OLW_CHANCES_PRESET_V_CLASSIC, OLW_CHANCES_PRESET_V_SCARCE,
    OLW_CHANCES_PRESET_V_BALANCED, OLW_CHANCES_PRESET_V_HUNTED, OLW_CHANCES_PRESET_V_HAUNTED, OLW_CHANCES_PRESET_V_BRUTAL, OLW_CHANCES_PRESET_V_NIGHTMARE };
// v3.103.0 CH: the player's own five (ownpreset.inc) after the ten: g_cnPreset = CN_PRESET_N + slot
static const char *const kCnOwnWord[OPS_N] = { OLW_CHANCES_SAVE_PRESET_V_MY_PRESET_1, OLW_CHANCES_SAVE_PRESET_V_MY_PRESET_2, OLW_CHANCES_SAVE_PRESET_V_MY_PRESET_3,
                                               OLW_CHANCES_SAVE_PRESET_V_MY_PRESET_4, OLW_CHANCES_SAVE_PRESET_V_MY_PRESET_5 };
static const char *const kCnOwnHead[OPS_N] = { "PRESET 1", "PRESET 2", "PRESET 3", "PRESET 4", "PRESET 5" };  // the table's column for one without a name
static char g_cnHead[24];                // v3.106.0 CHP: and for one with a name
static int g_cnSave;                     // Save Preset's picked slot, 0 .. 4 (not stored)
static int g_cnSaveArm = -1;             // the slot a first Enter armed (-1 none; 6 s, only while the cursor stays on the row)
static DWORD g_cnSaveTick;
static unsigned g_cnSaveSeen;
static char g_cnSaveMsg[64];             // the row's line while armed / after a save
// v3.106.0 CHP: typing the name of the slot (CnTypeMsg / CnTypePoll below)
static OpsEdit g_cnEd;
static int g_cnEdEnd, g_cnEdSaved;       // OPE_KEEP / OPE_LEAVE waits for the next poll; it began right after a save (another line)
static int g_cnEdAge = 999;              // input polls since the Save Preset row was last drawn as the cursor row
static int g_cnLine[CNR_N];              // each row's own line id (Ol4Add)
static DWORD g_cnValIds[CNR_VALN][2];    // each value row's value table { X, X } (both arrows)
static BYTE g_cnTxt[CNR_VALN][48];       // the value texts as last asked
static BYTE g_cnTxtWhy[48];              // "Never dies."
static BYTE g_cnTxtLine[96];             // the cursor row's line made for it
static int g_cnBuilt;
// v3.80 G3: the preset overview (Chances is a table page: the table under its rows). g_cnAfter = the preset a load just applied (-1 none): the table
// then says "<PRESET> LOADED - NOW IN USE" (v3.81 G1: its cells are recomputed against the new settings at once, so they read all equal) until the
// page is left or another name is picked. g_cnAfterDiff = the diff made just before the load (only its count: the Preset line says it).
static int g_cnAfter = -1;
static CnDiff g_cnDiff, g_cnAfterDiff;
static PsFile g_cnPf;                    // the preset's text, parsed by PsParse (the same parse a load uses)
static GrIn g_cnTblIn;
static char g_cnTblTitle[64];
static int g_cnTblRev;                   // GrIn.rev: the table's texts are pointers into g_cnDiff, so a rebuild must differ in the input
typedef struct { int lp, preset, mode, after, own; LONG dt, wt0, wt1, wt2; } CnTSig;  // v3.103.0 CH: own = g_opsRev
static CnTSig g_cnTSig;
typedef struct { int arg; unsigned pressMs, soundMs; HrHold hr; } CnHold;  // v3.83 RZ: hr = holdrep_sim.h's clock (stop = the refusal's direction)
static CnHold g_cnh = { -1, 0, 0, { 0, 0, 0, 0, 0, 0 } };
static LONG g_cnQ, g_cnQRefuse;
static int g_cnGraphOn;                  // GraphSet was called for the page shown
static float CnDropMult(void)  // v3.81 G1: the Drop Rate's factor the game's roll uses (drops.inc kDropRates; Off 0, Very Rare 0.25, Rare 0.5, Normal 1, Abundant 2)
{
    const int r = g_gp[GP_DROP];
    return kDropRates[(unsigned)r < DROP_LEVELS ? r : DROP_NORMAL].mult;
}

// v3.103.0 CH: the Preset row's list: the ten, then the own ones whose file exists
static int CnOwnSlot(int id) { return id >= CN_PRESET_N && id < CN_PRESET_N + OPS_N ? id - CN_PRESET_N : -1; }
static int CnPick(void)  // the row's picked preset; a slot whose file is gone, or a bad number = Classic
{
#if V373_HAVE_PRESETS
    if (CnOwnSlot(g_cnPreset) >= 0 && OpsListOk(g_cnPreset, CN_PRESET_N, OpsMask())) return g_cnPreset;
#endif
    return CnPresetIdx(g_cnPreset);
}
static const char *CnPickName(int id)  // the shown name: an own one's [Preset] Name, else "My Preset N"
{
    const int k = CnOwnSlot(id);
#if V373_HAVE_PRESETS
    if (k >= 0 && g_ops[k].name[0]) return g_ops[k].name;
#endif
    return k >= 0 ? kCnOwnWord[k] : kCnPresetName[CnPresetIdx(id)];
}
static int CnPickBad(int id)  // an own preset whose file cannot be used
{
#if V373_HAVE_PRESETS
    const int k = CnOwnSlot(id);
    return k >= 0 && g_ops[k].state != OPS_OK;
#else
    return CnOwnSlot(id) >= 0;
#endif
}
static int InFront(void);  // sh4windowmod.c
#if V373_HAVE_PRESETS
static int CnTypeReady(void) { return g_origProc != NULL && g_omReady; }  // v3.106.0 CHP: the window's messages reach us and the game's input can be held back
#endif
static int g_cnOwnLp = -1, g_cnFront = 1;
static void CnOwnFrame(int lp)  // CnFrame: the files are read when the page opens and when the game window comes back to the front
{
#if V373_HAVE_PRESETS
    if (g_olOn && lp == LP_CHANCES) {
        const int front = InFront();
        if (g_cnOwnLp != lp || (front && !g_cnFront)) OpsScan(), VbxForget(LP_CHANCES);  // (valbox.inc: the box is measured again, with their names)
        g_cnFront = front;
    }
#endif
    g_cnOwnLp = lp;
}
static void CnTexts(void)  // OlLayoutBuild, before the pages
{
    g_cnBuilt = 0;
    Encode(g_cnTxtWhy, sizeof g_cnTxtWhy, OLW_CHP_NEVER_DIES);
    Encode(g_cnTxtPreset, sizeof g_cnTxtPreset, "");
}
// the value texts
static int CnPageList(int lp) { return lp == LP_ITEMSP ? WT_ITEMS : lp == LP_ENEMYSP ? WT_ENEMIES : -1; }
static int CnListN(int lp) { return lp == LP_ITEMSP ? WT_N_ITEMS : lp == LP_ENEMYSP ? WT_N_ENEMIES : 0; }
static void CnShown(int list, const unsigned *s, WtMask E, unsigned *e)  // a stored list as the pages show it: hundredths of a percent, 0 = it cannot come now
{
    memset(e, 0, sizeof(unsigned) * WT_N_MAX);
    WtEffective(s, WtListN(list), E, e);  // v4.0.0 HUNDRED: Eileen's weapons are a part of the 100 %
}
static int CnListNow(int list, int i)  // the share the row shows: the page's copy while its page is open
{
    unsigned s[WT_N_MAX], e[WT_N_MAX];
    if (g_cnOpen.lp >= 0 && CnPageList(g_cnOpen.lp) == list) return (int)g_cnD.w[i];
    WtCopy(list, s);
    CnShown(list, s, WtCacheGet(list)->E, e);
    return (int)e[i];
}
static void CnTable(DtTable *t)  // the drop table the rows show: the page's copy on Item Drops and World Items
{
    if (g_cnOpen.lp == LP_DROPS || g_cnOpen.lp == LP_ITEMSP) *t = g_cnD.t;
    else DtMenuTable(t);
}
static int CnShares(unsigned *s)  // the supply shares the drops are worked out with; returns ClassTilt
{
    memset(s, 0, sizeof(unsigned) * WT_N_MAX);
    return (WtSupplyShares(s) & WTP_TILT) != 0;
}
static int CnDropOf(const DtTable *t, int enemy, int item)  // Item Drops' Chance in thousandths of a percent at the Drop Rate in use (enemy 0 = All Enemies)
{
    unsigned s[WT_N_MAX];
    const float mult = CnDropMult();
    int tilt;
    if (!(mult > 0.0f) || enemy - 1 == CHP_NO_DEATH) return 0;
    tilt = CnShares(s);
    return enemy ? ChpDropNow(t, enemy - 1, item, s, tilt, mult) : ChpDropAll(t, item, s, tilt, mult);
}
static int CnDropHand(const DtTable *t, int enemy, int item)  // the enemies (of the 21) whose chance for the item was set by hand
{
    int r, n = 0;
    if (enemy) return DtCellIsHand(t, enemy - 1, item);  // v3.119.0 PRE: (a default chance is not)
    for (r = 0; r < DT_ROWS_PAGE; ++r) n += r != CHP_NO_DEATH && DtCellIsHand(t, r, item);
    return n;
}
// v3.85 COL: the rarity's word is drawn in its rarity's colour (graph_sim.h kGrRarity); v3.106.0 CHP: and the item's name. sh4windowmod.c RowValueC asks
// for the row being drawn; 1 = *rgb is the game's text colour (0x80 per channel = full), 0 = stock.
static int CnRarWordRgb(int page, int row, DWORD *rgb)
{
    int op, orow, arg, item, g;
    DtTable t;
    if (!g_olOn || OlRowAt(page, row, &op, &orow, &arg) != OLK_CHANCE) return 0;
    if (arg != CNR_DITEM && arg != CNR_DRARITY && arg != CNR_WITEM && arg != CNR_WRARITY) return 0;
    item = arg == CNR_DITEM || arg == CNR_DRARITY ? g_cnItem : g_cnWItem;
    __try {
        CnTable(&t);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
    g = CnGraphGroup(CnRarGroup(&t, item));
    *rgb = GrTextBgr(kGrRarity[g < 0 || g >= GR_GROUPS ? 0 : g]);  // v3.86 LT: 0x00BBGGRR (graph_sim.h; red and blue were swapped)
    return 1;
}
static const BYTE *CnText(int id)  // MsgText: the value texts (MSG_V65 + CN_V65_VAL0 + r) and MSG_V73 + CN_WHY0 .. CN_END - 1 (the titles: look.inc LkText)
{
    const int k = id - MSG_V73;
    if (id >= CN_VALID(0) && id < CN_VALID(CNR_VALN)) {
        const int r = id - CN_VALID(0);
        const char *w = "";
        char b[64];
        DtTable t;
        b[0] = 0;
        __try {
            switch (r) {
            case CNR_PRESET: w = CnPickName(CnPick()); break;  // v3.103.0 CH: + the own ones
            case CNR_SAVEP:
                w = kCnOwnWord[(unsigned)g_cnSave < OPS_N ? g_cnSave : 0];
                if (g_cnEd.on) _snprintf_s(b, sizeof b, _TRUNCATE, "%s_", g_cnEd.s);  // v3.106.0 CHP: the name being typed, "_" = the cursor
                break;
            case CNR_DITEM: w = kCnItemName[g_cnItem]; break;
            case CNR_WITEM: w = kCnItemName[g_cnWItem]; break;
            case CNR_DENEMY: w = g_cnEnemy ? kCnEnemyName[g_cnEnemy - 1] : OLW_DROPS_ENEMY_V_ALL_ENEMIES; break;
            case CNR_EENEMY: w = kCnEnemyName[g_cnEs]; break;
            case CNR_DRARITY: case CNR_WRARITY:
                CnTable(&t);
                w = kCnRarWord[CnRarGroup(&t, r == CNR_DRARITY ? g_cnItem : g_cnWItem)];
                break;
            case CNR_DCHANCE:
                CnTable(&t);
                CnFmtPct(CnDropOf(&t, g_cnEnemy, g_cnItem), CnDropHand(&t, g_cnEnemy, g_cnItem) > 0, b, sizeof b);
                break;
            case CNR_WCHANCE: CnFmtPct(10 * CnListNow(WT_ITEMS, g_cnWItem), 0, b, sizeof b); break;
            case CNR_ECHANCE: CnFmtPct(10 * CnListNow(WT_ENEMIES, g_cnEs), 0, b, sizeof b); break;
            }
            if (!b[0]) _snprintf_s(b, sizeof b, _TRUNCATE, "%s", w);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            static LONG s_f;
            b[0] = 0;
            if (LogQuota(&s_f, 3)) LogAnomaly("chances", "a value text faulted (row %d)", r);
        }
        Encode(g_cnTxt[r], sizeof g_cnTxt[r], b);
        return g_cnTxt[r];
    }
    if (k == CN_WHY0) return g_cnTxtWhy[0] == 0x00 ? g_cnTxtWhy : V365_BLANK_TEXT;
    if (k == CN_LINE0) return g_cnTxtLine[0] == 0x00 ? g_cnTxtLine : V365_BLANK_TEXT;
    if (k == CN_LINE1) return g_cnTxtPreset[0] == 0x00 ? g_cnTxtPreset : V365_BLANK_TEXT;
    return V365_BLANK_TEXT;
}

// v3.81 G2 (NOTES_A 6): every text a Chances value row can show, for valbox.inc (the page's arrow box is measured once with the widest of
// them: the arrows never move while a page is open). CnArgCandidate(arg, i) = candidate i of the row with arg CNR_*, NULL after the last
// (and NULL at i = 0 for a row with no value text). The Chance rows' widest text is "100.00 % *".
static const char *CnOwnName(int k)  // v3.103.0 CH: slot k's [Preset] Name ("" = none)
{
#if V373_HAVE_PRESETS
    return g_ops[k].name;
#else
    return (void)k, "";
#endif
}
static const char *CnArgCandidate(int arg, int i)
{
    if (i < 0) return NULL;
    switch (arg) {
    case CNR_DENEMY: return i < WT_N_ENEMIES ? kCnEnemyName[i] : i == WT_N_ENEMIES ? OLW_DROPS_ENEMY_V_ALL_ENEMIES : NULL;
    case CNR_EENEMY: return i < WT_N_ENEMIES ? kCnEnemyName[i] : NULL;
    case CNR_DITEM: case CNR_WITEM: return i < WT_N_ITEMS ? kCnItemName[i] : NULL;
    case CNR_DRARITY: case CNR_WRARITY: return i < WTD_N ? kCnRarWord[i] : NULL;
    case CNR_PRESET: return i < CN_PRESET_N ? kCnPresetName[i] : i < CN_PRESET_N + OPS_N ? kCnOwnWord[i - CN_PRESET_N] : i < CN_PRESET_N + 2 * OPS_N ? CnOwnName(i - CN_PRESET_N - OPS_N) : NULL;  // v3.103.0 CH: + the own
    case CNR_SAVEP: return i < OPS_N ? kCnOwnWord[i] : NULL;
    case CNR_DCHANCE: case CNR_WCHANCE: case CNR_ECHANCE: return i == 0 ? "100.00 % *" : NULL;
    }
    return NULL;
}
static int OlRowAt(int page, int row, int *op, int *orow, int *arg);  // layout.inc
static const char *CnRowCandidate(int lp, int row, int i)
{
    int op, orow, arg;
    if (OlRowAt(lp, row, &op, &orow, &arg) != OLK_CHANCE) return NULL;
    return CnArgCandidate(arg, i);
}

// ---------------------------------------------------------------- a visit: one of the three window pages from its opening until it is left
static int CnArgPage(int arg)  // the window page of a row, -1 = Chances itself
{
    switch (arg) {
    case CNR_DITEM: case CNR_DRARITY: case CNR_DENEMY: case CNR_DCHANCE: case CNR_DRESETI: case CNR_DRESETP: case CNR_DAPPLY: return LP_DROPS;
    case CNR_WITEM: case CNR_WRARITY: case CNR_WCHANCE: case CNR_WRESETI: case CNR_WRESETP: case CNR_WAPPLY: return LP_ITEMSP;
    case CNR_EENEMY: case CNR_ECHANCE: case CNR_ERESETP: case CNR_EAPPLY: return LP_ENEMYSP;
    }
    return -1;
}
enum { CNK_PICKER, CNK_VALUE, CNK_ACTION };  // Left / Right a press at a time; a held key repeats; Enter or a click
static int CnArgKind(int arg)
{
    return arg >= CNR_VALN ? CNK_ACTION : arg == CNR_DCHANCE || arg == CNR_WCHANCE || arg == CNR_ECHANCE ? CNK_VALUE : CNK_PICKER;
}
// ---------------------------------------------------------------- v3.119.0 APPLY: the page's copy
static int CnDirty(void)  // the page shows a number or a class that is not applied
{
    const int n = CnListN(g_cnOpen.lp);
    if (g_cnOpen.lp < 0) return 0;
    if (g_cnOpen.lp != LP_ENEMYSP && !DtSameData(&g_cnD.t, &g_cnD.t0)) return 1;
    return n && memcmp(g_cnD.w, g_cnD.w0, sizeof(unsigned) * (size_t)n) != 0;
}
// v4.0.0 HUNDRED: leaving a page whose numbers are not applied (the user: "leaving the page undoes changes with a warning"): the first try (Back, Esc, a page
// key, a name of the strip) stays, and the line of the row under the cursor warns; the second one leaves, and the numbers are gone. Another row, a step or
// Enter on a row: asked anew. Where nobody could be asked (the settings changed from outside, Options closed): the next Chances row drawn says it, 6 s.
static struct { int on, row; unsigned rev; } g_cnLv;  // on: 1 = warned, 2 = the player said yes
static int g_cnUndone;                                // 1 = to be said, 2 = shown until g_cnUndoneEnd
static DWORD g_cnUndoneEnd;
static int CnLeaveAsked(void)  // (asked by the line every frame, so a cursor that went to another row and came back counts as elsewhere)
{
    if (g_cnLv.on == 1 && (g_cnLv.rev != g_cnD.rev || g_cnLv.row != ActiveCursor() || !CnDirty())) g_cnLv.on = 0;
    return g_cnLv.on == 1;
}
static int CnUndoneNow(void)
{
    if (g_cnUndone == 1) g_cnUndone = 2, g_cnUndoneEnd = GetTickCount() + 6000;
    if (g_cnUndone == 2 && (int)(g_cnUndoneEnd - GetTickCount()) <= 0) g_cnUndone = 0;
    return g_cnUndone;
}
static const char *CnLeaveLine(void) { return CnLeaveAsked() ? OLW_CHP_LEAVE : CnUndoneNow() ? OLW_CHP_UNDONE : NULL; }
static LONG CnDraftWt(int lp) { return g_wtSerial[lp == LP_DROPS ? WT_SUPPLY : CnPageList(lp)]; }
static WtMask CnDraftE(int lp) { return lp == LP_DROPS ? 0 : WtCacheGet(CnPageList(lp))->E; }  // (what can drop now does not change the drop table's numbers)
static void CnDraftNew(int lp)  // a new copy of the stored numbers
{
    unsigned s[WT_N_MAX];
    const int list = CnPageList(lp);
    g_cnD.dt = g_dtSerial, g_cnD.wt = CnDraftWt(lp), g_cnD.E = CnDraftE(lp), g_cnD.one = 0;
    DtMenuTable(&g_cnD.t);
    g_cnD.t0 = g_cnD.t;
    memset(g_cnD.w, 0, sizeof g_cnD.w);
    if (list >= 0) WtCopy(list, s), CnShown(list, s, g_cnD.E, g_cnD.w);
    memcpy(g_cnD.w0, g_cnD.w, sizeof g_cnD.w0);
    ++g_cnD.rev, g_cnSayArg = -1;
}
static void CnVisitEnd(void)
{
    if (CnDirty()) {
        if (g_cnLv.on != 2) g_cnUndone = 1;
        if (LogQuota(&g_cnQ, 40)) LogV("chances: page %d left without Apply: the old numbers stay%s", g_cnOpen.lp, g_cnLv.on == 2 ? "" : " (not asked)");
    }
    g_cnOpen.lp = -1, g_cnLv.on = 0;
    ++g_cnD.rev;
    g_cnArm = g_cnSayArg = -1;
}
static void CnVisit(int lp)  // called by the draw and by the input of a window page: the first of them opens the visit
{
    int l;
    if (g_cnOpen.lp != lp) {
        CnVisitEnd();
        g_cnOpen.lp = lp, g_cnOpen.mult = CnDropMult();
        DtMenuTable(&g_cnOpen.t);
        for (l = 0; l < WT_LISTS; ++l) WtCopy(l, g_cnOpen.s[l]);
        CnDraftNew(lp);
    } else if ((lp != LP_ENEMYSP && g_cnD.dt != g_dtSerial) || g_cnD.wt != CnDraftWt(lp) || g_cnD.E != CnDraftE(lp)) {
        if (CnDirty()) {
            g_cnUndone = 1;
            if (LogQuota(&g_cnQ, 40)) LogV("chances: page %d: the settings changed from outside: the numbers not applied are gone", lp);
        }
        CnDraftNew(lp);  // (a preset from the floating menu, an edit of the file, an item that can come now)
    }
}

// ---------------------------------------------------------------- greys, lines, yellow
#define CN_WHY_NEVER_DIES (-1)
#define CN_WHY_RATE_OFF (-2)   // v3.106.0 CHP: "Drop Rate is Off."
#define CN_WHY_SAME (-4)       // v3.119.0 APPLY: Apply: nothing was changed
#define CN_WHY_TOTAL (-5)      // v4.0.0 HUNDRED: Apply: the page does not add up to 100 %
#define CN_WHY_DEFAULT (-3)    // v3.106.0 CHP: Reset This Item: "Already at its default."
static int CnWorldDefault(int item)  // the item's share in the default list as the page would show it
{
    unsigned e[WT_N_MAX];
    CnShown(WT_ITEMS, kWtDefItems, g_cnD.E, e);
    return (int)e[item];
}
static int CnItemAtDefault(int item, int world)
{
    DtTable t;
    CnTable(&t);
    if (world) return DtGetRar(&t, item) == DtDefRar(item) && (!(g_cnD.E >> item & 1u) || CnListNow(WT_ITEMS, item) == CnWorldDefault(item));  // (one that cannot come now: its rarity)
    ChpResetItem(&t, item);
    return DtSameData(&t, &g_cnD.t);
}
static int CnApplyWhy(int lp)  // v3.119.0 APPLY: why Apply can do nothing (0 = it can)
{
    const int n = CnListN(lp);
    if (g_cnOpen.lp != lp || !CnDirty()) return CN_WHY_SAME;
    return n && memcmp(g_cnD.w, g_cnD.w0, sizeof(unsigned) * (size_t)n) && ChpShareSum(g_cnD.w, n) != (int)WT_TOTAL ? CN_WHY_TOTAL : 0;  // (a class alone: always)
}
static int CnRowGreyWhy(int arg)  // 0 = live; WTW_* (the item's / the enemy's own reason), < 0 = CN_WHY_*
{
    switch (arg) {
    case CNR_DITEM: {  // it cannot drop now: grey with its reason (Left / Right go on, its numbers can be set)
        const int w = WtGreyWhy(WT_SUPPLY, g_cnItem);
        return w == WTW_SUPPLY_OFF ? CN_WHY_RATE_OFF : w;
    }
    case CNR_DENEMY: return g_cnEnemy - 1 == CN_WHITESTOOL ? CN_WHY_NEVER_DIES : 0;
    case CNR_DCHANCE: return g_cnEnemy - 1 == CN_WHITESTOOL ? CN_WHY_NEVER_DIES : CnDropMult() > 0.0f ? 0 : CN_WHY_RATE_OFF;
    case CNR_WITEM: case CNR_WCHANCE: return WtGreyWhy(WT_ITEMS, g_cnWItem);
    case CNR_EENEMY: case CNR_ECHANCE: return WtGreyWhy(WT_ENEMIES, g_cnEs);
    case CNR_DRESETI: return CnItemAtDefault(g_cnItem, 0) ? CN_WHY_DEFAULT : 0;
    case CNR_WRESETI: return CnItemAtDefault(g_cnWItem, 1) ? CN_WHY_DEFAULT : 0;
    case CNR_DAPPLY: case CNR_WAPPLY: case CNR_EAPPLY: return CnApplyWhy(CnArgPage(arg));
    }
    return 0;
}
static int CnRowGrey(int arg) { return CnRowGreyWhy(arg) != 0; }
// v3.81 G1 (9): a grey row says why AND how to free it (the stock reasons name only the why); a reason that already says how is kept
static const char *CnWhyHow(int why)
{
    switch (why) {
    case WTW_ITEMS_OFF: return "Items is Off: switch it on.";
    case WTW_ENEMIES_OFF: return "Enemies is Off: switch it on.";
    case WTW_SUPPLY_OFF: return OLW_CHP_RATE_OFF;
    case WTW_OWNED: return "You own it: it won't drop.";
    case WTW_NEVER_DROPS: return "No script: set Limits to Off.";
    case WTW_ONE_WEAPON: return "One Weapon game: turn Mode On.";
    case WTW_NOT_LOADED: return "Not loaded: try another room.";
    default: return (unsigned)why < WTW_N ? kWtWhyWords[why] : "";
    }
}
// v3.85.0 RST merge: the one-time reset's notice (ChrSayTake, chreset.inc) shows as the description line of the first Chances row drawn after
// the start that reset the numbers, for 12 s; state 0 = not asked yet, 1 = showing, 2 = done / none.
static int g_cnRstState;
static DWORD g_cnRstEnd;
static int CnRstNotice(void)
{
    if (!ChrNoticeStep(&g_cnRstState, &g_cnRstEnd, GetTickCount())) return 0;  // v3.85 fix 1: the clock in chreset.inc (host-tested)
    Encode(g_cnTxtLine, sizeof g_cnTxtLine, CHR_SAY);
    return MSG_V73 + CN_LINE0;
}
static void CnRateText(char *b, size_t n) { _snprintf_s(b, n, _TRUNCATE, "x%g", (double)CnDropMult()); }
static int CnSays(int arg) { return g_cnSayArg == arg && (int)(g_cnSayTick - GetTickCount()) > 0; }  // the row's last step was refused
static void CnSay(int arg, int over) { g_cnSayArg = arg, g_cnOver = over, g_cnSayTick = GetTickCount() + 4000; }
static void CnOverLine(char *b, size_t n)  // v3.119.0 APPLY: a step that would pass 100 %
{
    if (!g_cnEnemy && g_cnOver >= 0 && g_cnOver < WT_N_ENEMIES) _snprintf_s(b, n, _TRUNCATE, OLW_CHP_OVER_ENEMY, kCnEnemyName[g_cnOver]);
    else _snprintf_s(b, n, _TRUNCATE, "%s", OLW_CHP_OVER);
}
static void CnDropLine(char *b, size_t n)  // Item Drops > Chance: why it cannot go on, else what all items add up to
{
    const float mult = CnDropMult();
    unsigned s[WT_N_MAX];
    DtTable t;
    char a[24], r[16];
    int now;
    CnTable(&t);
    now = CnDropOf(&t, g_cnEnemy, g_cnItem);
    if (CnSays(CNR_DCHANCE) && g_cnOver >= 0) {
        CnOverLine(b, n);
        return;
    }
    if (mult < 1.0f && now >= (int)(mult * 100000.0f) - 1) {  // the most a kill can leave at this Drop Rate
        _snprintf_s(a, sizeof a, _TRUNCATE, "%g %%", (double)mult * 100.0);
        CnRateText(r, sizeof r);
        _snprintf_s(b, n, _TRUNCATE, OLW_CHP_TOP_RATE, a, r);
        return;
    }
    if (now >= DT_MAX || CnSays(CNR_DCHANCE)) {  // (All Enemies ends when every enemy that has a chance is at its top)
        _snprintf_s(b, n, _TRUNCATE, "%s", OLW_CHP_TOP);
        return;
    }
    if (!CnDirty() && CnDropHand(&t, g_cnEnemy, g_cnItem)) {
        _snprintf_s(b, n, _TRUNCATE, "%s", OLW_CHP_HAND);
        return;
    }
    now = CnShares(s);
    CnFmtPct((int)(ChpRowTotal(&t, g_cnEnemy - 1, s, now, mult) * 100000.0 + 0.5), 0, a, sizeof a);
    _snprintf_s(b, n, _TRUNCATE, CnDirty() ? OLW_CHP_TOTAL_NEW : g_cnEnemy ? OLW_CHP_TOTAL_KILL : OLW_CHP_TOTAL_AVG, a);
}
static void CnTotalLine(int lp, char *b, size_t n)  // v4.0.0 HUNDRED: "Total 97.00 %: Apply needs 100 %."
{
    const int sum = ChpShareSum(g_cnD.w, CnListN(lp));
    char a[24];
    CnFmtPct(10 * sum, 0, a, sizeof a);
    _snprintf_s(b, n, _TRUNCATE, !CnDirty() ? OLW_CHP_TOTAL_ALL : sum == (int)WT_TOTAL ? OLW_CHP_TOTAL_NEW : OLW_CHP_NEED, a);
}
static void CnListLine(int arg, char *b, size_t n)  // World Items / Enemy Spawns > Chance
{
    if (CnSays(arg)) _snprintf_s(b, n, _TRUNCATE, "%s", OLW_CHP_FULL);
    else CnTotalLine(CnArgPage(arg), b, n);
}
static void CnApplyLine(int lp, char *b, size_t n)  // Apply while it can be used
{
    (void)lp;
    _snprintf_s(b, n, _TRUNCATE, "%s", OLW_CHP_APPLY_FULL);
}
static int CnRarityLineNow(int item, char *b, size_t n)  // "Set Torch to Rare class.", or how many enemies keep a chance set by hand
{
    DtTable t;
    int k;
    if (CnSays(CNR_DRARITY) || CnSays(CNR_WRARITY)) {  // the class was refused
        _snprintf_s(b, n, _TRUNCATE, "%s", OLW_CHP_CLASS_OVER);
        return 1;
    }
    CnTable(&t);
    k = CnDropHand(&t, 0, item);
    if (k == 1) _snprintf_s(b, n, _TRUNCATE, "%s", OLW_CHP_KEEP_1);
    else if (k) _snprintf_s(b, n, _TRUNCATE, OLW_CHP_KEEP_N, k);
    else CnRarityLine(kCnItemName[item], kCnRarWord[CnRarGroup(&t, item)], b, n);
    return 1;
}
static int CnMadeLine(int arg, char *b, size_t n)  // the line made for a live row's state; 0 = its own fixed line
{
    DtTable t;
    int i;
    switch (arg) {
    case CNR_DITEM: case CNR_WITEM:  // v3.103.0 CH: where the item stands in its rarity: "Rare: 3 of 8."
        i = arg == CNR_DITEM ? g_cnItem : g_cnWItem;
        CnTable(&t);
        CnRarWhereLine(&t, i, kCnRarWord[CnRarGroup(&t, i)], b, n);
        return 1;
    case CNR_DRARITY: return CnRarityLineNow(g_cnItem, b, n);
    case CNR_WRARITY: return CnRarityLineNow(g_cnWItem, b, n);
    case CNR_DCHANCE: return CnDropLine(b, n), 1;
    case CNR_WCHANCE: case CNR_ECHANCE: return CnListLine(arg, b, n), 1;
    case CNR_DRESETI: case CNR_WRESETI:
        if (!CnSays(arg)) return 0;
        return _snprintf_s(b, n, _TRUNCATE, "%s", arg == CNR_DRESETI ? OLW_CHP_OVER : OLW_CHP_FULL), 1;
    case CNR_DAPPLY: case CNR_WAPPLY: case CNR_EAPPLY: return CnApplyLine(CnArgPage(arg), b, n), 1;
    case CNR_DRESETP: case CNR_WRESETP: case CNR_ERESETP:
        if (g_cnArm == arg && (int)(g_cnArmTick - GetTickCount()) > 0) return _snprintf_s(b, n, _TRUNCATE, "%s", OLW_CHP_RESET_ASK), 1;
        if (g_cnDone == arg && (int)(g_cnDoneTick - GetTickCount()) > 0) return _snprintf_s(b, n, _TRUNCATE, "%s", OLW_CHP_RESET_DONE), 1;
        return 0;
    }
    return 0;
}
static int CnRowDesc(int arg)
{
    const int why = CnRowGreyWhy(arg);
    const DWORD line = g_cnLine[arg] ? (DWORD)g_cnLine[arg] : V365_BLANK_ID;
    const int rst = CnRstNotice();
    char b[96];
    int made = 0;
    if (rst) return rst;
    if (CnLeaveLine()) {  // v4.0.0 HUNDRED
        Encode(g_cnTxtLine, sizeof g_cnTxtLine, CnLeaveLine());
        return MSG_V73 + CN_LINE0;
    }
    if (arg == CNR_PRESET && g_cnTxtPreset[0] == 0x00 && (int)(g_cnPresetTick - GetTickCount()) > 0) return MSG_V73 + CN_LINE1;  // armed / a result
    if (arg == CNR_PRESET && CnPickBad(CnPick())) {  // v3.103.0 CH
        Encode(g_cnTxtLine, sizeof g_cnTxtLine, "This file can't be read. See the log.");
        return MSG_V73 + CN_LINE0;
    }
#if V373_HAVE_PRESETS
    if (arg == CNR_SAVEP) {  // v3.103.0 CH: the armed confirm / a result, else what the slot holds
        if (g_cnEd.on) {  // v3.106.0 CHP
            Encode(g_cnTxtLine, sizeof g_cnTxtLine, g_cnEdSaved ? OLW_CHP_NAME_SAVED : OLW_CHP_NAME_ASK);
        } else if (g_cnSaveMsg[0] && (int)(g_cnSaveTick - GetTickCount()) > 0) {
            Encode(g_cnTxtLine, sizeof g_cnTxtLine, g_cnSaveMsg);
        } else {
            const OpsSlot *s = &g_ops[(unsigned)g_cnSave < OPS_N ? g_cnSave : 0];
            OpsSlotLine(s->state, s->name, CnTypeReady(), s->when.wYear, s->when.wMonth, s->when.wDay, s->when.wHour, s->when.wMinute, b, sizeof b);
            Encode(g_cnTxtLine, sizeof g_cnTxtLine, b);
        }
        return MSG_V73 + CN_LINE0;
    }
#endif
    if (arg >= CNR_DAPPLY && g_cnDone == arg && (int)(g_cnDoneTick - GetTickCount()) > 0) {  // v3.119.0 APPLY: what it did (the row is grey again)
        Encode(g_cnTxtLine, sizeof g_cnTxtLine, g_cnDoneMsg);
        return MSG_V73 + CN_LINE0;
    }
    if (why == CN_WHY_NEVER_DIES) return LkGrey65(OLW_CHP_NEVER_DIES, line, MSG_V73 + CN_WHY0);
    if (why == CN_WHY_RATE_OFF) return LkGrey65(OLW_CHP_RATE_OFF, line, V365_BLANK_ID);
    if (why == CN_WHY_SAME) return LkGrey65(OLW_CHP_SAME, line, V365_BLANK_ID);
    if (why == CN_WHY_TOTAL) {  // v4.0.0 HUNDRED
        CnTotalLine(CnArgPage(arg), b, sizeof b);
        Encode(g_cnTxtLine, sizeof g_cnTxtLine, b);
        return MSG_V73 + CN_LINE0;
    }
    if (why == CN_WHY_DEFAULT) return LkGrey65(OLW_CHP_NO_RESET, line, V365_BLANK_ID);
    if (why == WTW_OWNED && CnArgPage(arg) == LP_ITEMSP) return LkGrey65(OLW_CHP_OWNED_W, line, V365_BLANK_ID);  // (World Items: nothing "drops" there)
    if (why > 0) return LkGrey65(CnWhyHow(why), line, MSG_V65 + WtWhyTextOffset(why));  // v3.105.0 EILEEN WPN
    b[0] = 0;
    __try {
        made = CnMadeLine(arg, b, sizeof b);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        made = 0;
    }
    if (!made || !b[0]) return (int)line;
    Encode(g_cnTxtLine, sizeof g_cnTxtLine, b);
    return MSG_V73 + CN_LINE0;
}
static int CnRowYellow(int arg)  // RowChangedDraw: the number against the Options-open snapshot (v3.119.0: the number shown, applied or not)
{
    static struct { LONG dt, wt; int enemy, item; float mult; unsigned rev; DWORD ms; int r; } s_c;  // (All Enemies asks forty rows of the table: not every frame)
    DtTable a;
    if (!g_snapOn) return 0;
    switch (arg) {
    case CNR_DRARITY: return CnTable(&a), a.rar[g_cnItem] != g_dtSnap.rar[g_cnItem];  // v3.80 G2: the allocation is part of the snapshot (DtTable.rar)
    case CNR_WRARITY: return CnTable(&a), a.rar[g_cnWItem] != g_dtSnap.rar[g_cnWItem];
    case CNR_WCHANCE: return WtRowChanged(WT_ITEMS, g_cnWItem) || (g_cnOpen.lp == LP_ITEMSP && g_cnD.w[g_cnWItem] != g_cnD.w0[g_cnWItem]);  // v3.78 CH378b: against the weight lists' own snapshot
    case CNR_ECHANCE: return WtRowChanged(WT_ENEMIES, g_cnEs) || (g_cnOpen.lp == LP_ENEMYSP && g_cnD.w[g_cnEs] != g_cnD.w0[g_cnEs]);
    case CNR_DCHANCE:
        if (s_c.dt != g_dtSerial || s_c.wt != g_wtSerial[WT_SUPPLY] || s_c.enemy != g_cnEnemy || s_c.item != g_cnItem || s_c.mult != CnDropMult() || s_c.rev != g_cnD.rev || GetTickCount() - s_c.ms > 250) {
            DtTable b;
            CnTable(&a);
            GpLock();
            b = g_dtSnap;
            GpUnlock();
            s_c.dt = g_dtSerial, s_c.wt = g_wtSerial[WT_SUPPLY], s_c.enemy = g_cnEnemy, s_c.item = g_cnItem, s_c.mult = CnDropMult(), s_c.rev = g_cnD.rev, s_c.ms = GetTickCount();
            s_c.r = CnDropOf(&a, g_cnEnemy, g_cnItem) != CnDropOf(&b, g_cnEnemy, g_cnItem) || CnDropHand(&a, g_cnEnemy, g_cnItem) != CnDropHand(&b, g_cnEnemy, g_cnItem);
        }
        return s_c.r;
    }
    return 0;
}

// ---------------------------------------------------------------- the input
#ifndef CN_BUZZ  // (test\chpwalk_test.c counts them)
#define CN_BUZZ() ((Fn1)0x56CC40)(0x9C44)
#define CN_CLICK() ((Fn1)0x56CC40)(0x9C43)
#endif
static void CnBuzz(void) { CN_BUZZ(); }
static void CnClick(void) { CN_CLICK(); }
static int CnLeaveHold(void)  // v4.0.0 HUNDRED: every way out of a page asks here (HiddenBack, PageKeyFade, GpBackIn): 1 = stay, 0 = go
{
    if (g_cnOpen.lp < 0 || g_cnOpen.lp != g_lpage || !CnDirty()) return 0;
    if (CnLeaveAsked()) {
        g_cnLv.on = 2;
        return 0;
    }
    g_cnLv.on = 1, g_cnLv.row = ActiveCursor(), g_cnLv.rev = g_cnD.rev;
    CnBuzz();
    return 1;
}
static void CnResetList(int list) { WtEditList(list, WtDefaults(list)); }  // Reset This Page: the list back to its defaults
// the Preset row: Enter once arms it, Enter again within 6 s loads the built-in preset (presets.inc PsLoadPreset)
static void CnPresetSay(const char *t, DWORD ms)
{
    Encode(g_cnTxtPreset, sizeof g_cnTxtPreset, t);
    g_cnPresetTick = GetTickCount() + ms;
}
// v3.80 G3: the settings in use (the same places a load reads its undo values from: the ini for the words, the stores for the tables)
static int DifInGame(void);
static int DifRead(void);
static void CnReadCur(CnSet *c)
{
    char b[PS_VALUE_MAX + 1];
    int j;
    DtTable t;
    CnSetDefault(c);
    GetPrivateProfileStringA("Gameplay", "SupplyDrops", c->supply, b, sizeof b, g_iniPath), strcpy_s(c->supply, sizeof c->supply, b);
    GetPrivateProfileStringA("Gameplay", "EnemyCopies", c->copies, b, sizeof b, g_iniPath), strcpy_s(c->copies, sizeof c->copies, b);
    GetPrivateProfileStringA("Gameplay", "EnemyRevive", c->revive, b, sizeof b, g_iniPath), strcpy_s(c->revive, sizeof c->revive, b);
    GetPrivateProfileStringA("Gameplay", "EnemyFollow", c->follow, b, sizeof b, g_iniPath), strcpy_s(c->follow, sizeof c->follow, b);  // v3.85 PS
    GetPrivateProfileStringA("Gameplay", "EnemyPursuit", c->pursuit, b, sizeof b, g_iniPath), strcpy_s(c->pursuit, sizeof c->pursuit, b);
    {   // v3.85 PS: DIFFICULTY's YOURS cell = the running game's level (difficulty.inc), "-" outside a game
        static const char *const kD[4] = { "-", "EASY", "NORMAL", "HARD" };
        const int lv = DifInGame() ? DifRead() : 0;
        strcpy_s(c->diff, sizeof c->diff, kD[lv >= 1 && lv <= 3 ? lv : 0]);
    }
    for (j = 0; j < CN_RZ_N; ++j) {
        GetPrivateProfileStringA("Randomizer", kCnRzKey[j], c->rz[j], b, sizeof b, g_iniPath), strcpy_s(c->rz[j], sizeof c->rz[j], b);
    }
    DtMenuTable(&t);
    c->dt = t;
    GpLock();
    memcpy(c->sI, g_wtS[WT_ITEMS], sizeof(unsigned) * WT_N_ITEMS);
    memcpy(c->sE, g_wtS[WT_ENEMIES], sizeof(unsigned) * WT_N_ENEMIES);
    memcpy(c->sS, g_wtS[WT_SUPPLY], sizeof(unsigned) * WT_N_SUPPLY);
    GpUnlock();
    {
        unsigned s[WT_N_MAX];
        memset(s, 0, sizeof s);
        c->tilt = (WtSupplyShares(s) & WTP_TILT) != 0;
    }
}
static void CnTableCompute(int idx, CnDiff *d)  // the settings in use against preset idx (CnPick's number)
{
    static CnSet cur;
    CnReadCur(&cur);
#if V373_HAVE_PRESETS
    if (CnOwnSlot(idx) >= 0) {  // v3.103.0 CH: an own one, by the text OpsScan read (the one a load writes)
        const OpsSlot *s = &g_ops[CnOwnSlot(idx)];
        if (s->state == OPS_OK) OpsCheck(s->text, s->len, &g_cnPf);
        else PsFileInit(&g_cnPf);
        CnPresetDiff(&cur, &g_cnPf, d);
        return;
    }
#endif
    PsParse(kCnPresets[CnPresetIdx(idx)].text, kCnPresets[CnPresetIdx(idx)].length, &g_cnPf, NULL, NULL);
    CnPresetDiff(&cur, &g_cnPf, d);
}
// v3.107.0 MENU: the pick and the load, for this row and for the floating menu's Preset / Load Preset (menurows.inc): one pick, one load path
static void CnPresetPicked(int id)
{
    g_cnPreset = id;
    g_cnPresetArm = -1, g_cnPresetTick = 0;  // another name: the confirm and its message are gone
    g_cnAfter = -1;                          // v3.80 G3: and the table compares again
    Encode(g_cnTxtPreset, sizeof g_cnTxtPreset, "");
}
static int CnPresetLoad(int id, char *b, size_t cap)  // loads preset id; b = what to say; 1 = loaded
{
    const char *name = CnPickName(id);
    int r;
    g_cnPresetArm = -1;
    __try {
        CnTableCompute(id, &g_cnAfterDiff);  // v3.80 G3: what the load will change, made before it (the table keeps it as BEFORE / NOW)
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        memset(&g_cnAfterDiff, 0, sizeof g_cnAfterDiff);
    }
#if V373_HAVE_PRESETS
    r = CnOwnSlot(id) >= 0 ? OpsLoad(CnOwnSlot(id)) : PsLoadPreset(id);
#else
    r = 0;
#endif
    g_cnAfter = r > 0 ? id : -1;
    g_cnPendD.on = g_cnPendW.on = 0;
    if (r > 0) {  // v3.81 G1: how many of the lines the table showed it changed
        if (g_cnAfterDiff.nChanged == 1) _snprintf_s(b, cap, _TRUNCATE, "%s loaded: 1 setting changed.", name);  // v3.107.0 MENU
        else if (g_cnAfterDiff.nChanged > 0) _snprintf_s(b, cap, _TRUNCATE, "%s loaded: %d settings changed.", name, g_cnAfterDiff.nChanged);
        else _snprintf_s(b, cap, _TRUNCATE, "%s loaded: nothing changed.", name);
    }
    else _snprintf_s(b, cap, _TRUNCATE, "%s could not be loaded. See the log.", name);
    return r > 0;
}
static void CnPresetEnter(void)
{
    char b[112];
    int r;
    const int id = CnPick();  // v3.103.0 CH: + the own ones
    const char *name = CnPickName(id);
    if (CnPickBad(id)) {
        CnBuzz();
        return;
    }
    if (!CnPresetEnterAct(g_cnPresetArm, id, (int)(g_cnPresetTick - GetTickCount()))) {  // the first Enter: arm
        g_cnPresetArm = id;
        _snprintf_s(b, sizeof b, _TRUNCATE, "Press Enter again to load %s.", name);
        CnPresetSay(b, 6000);
        CnClick();
        return;
    }
    r = CnPresetLoad(id, b, sizeof b);
    CnPresetSay(b, 5000);
    if (r > 0) CnClick();
    else CnBuzz();
}
// v3.103.0 CH: Save Preset's Enter: twice within 6 s, then what is set now goes into the slot and the Preset row stands on it
static void CnSaveSay(const char *t, DWORD ms)
{
    _snprintf_s(g_cnSaveMsg, sizeof g_cnSaveMsg, _TRUNCATE, "%s", t);
    g_cnSaveTick = GetTickCount() + ms;
}
// ---------------------------------------------------------------- v3.106.0 CHP: a name for the slot (F2, and right after a save)
// The keys come as the window's messages (HookProc; WM_CHAR = a character of the player's own keyboard layout), on the game's thread between two frames;
// what ends the typing is carried out at the next poll. From its start until every control was let go the game reads nothing (0x553D20's words, the
// mouse) and none of our hotkeys is read (KeyAsync). The game's key array is left alone: its next poll needs it to see a key let go.
#if V373_HAVE_PRESETS
static void MhBlankPad(void);  // menu.inc
static void MhBlankMouse(void);
static int g_cnEdFree, g_cnEdKeys, g_cnEdMsgs, g_cnEdBuzz, g_cnEdClean;
static DWORD g_cnEdT, g_cnEdPadT;  // the end of the typing; the pad was last used on this row
static int CnTypeDown(const BYTE *in)  // what is down: 1 a key, 2 the pad, 4 a mouse button
{
    static const int kDead = 600;
    const volatile int *const m = (const volatile int *)0x5FF268;
    int i, d = m[9] || m[10] || m[11] ? 4 : 0;
    if (!in) return d;
    for (i = 0; i < 256; ++i) d |= in[0x50 + i] & 0x80 ? 1 : 0;
    if (*(void *const *)(in + 0xC)) {
        for (i = 0; i < 16; ++i) d |= in[0x180 + i] ? 2 : 0;
        for (i = 0; i < 4; ++i) d |= ((const int *)(in + 0x260))[i] ? 2 : 0;
        if (labs(g_omCapX) > kDead || labs(g_omCapY) > kDead) d |= 2;
    }
    return d;
}
static void CnTypeStart(int saved)
{
    const int k = (unsigned)g_cnSave < OPS_N ? g_cnSave : 0;
    OpsEditStart(&g_cnEd, k, g_ops[k].name, kCnOwnWord[k]);
    g_cnEdEnd = g_cnEdFree = g_cnEdKeys = g_cnEdMsgs = g_cnEdBuzz = 0, g_cnEdSaved = saved;
    g_cnSaveArm = -1, g_cnSaveMsg[0] = 0;
    g_typing = 1;
}
static void CnTypeEnd(int how)
{
    const int k = g_cnEd.slot;
    char b[96];
    int r = 2;
    g_cnEd.on = g_cnEdEnd = 0, g_cnEdClean = 0, g_cnEdT = GetTickCount();
    VbxForget(LP_CHANCES);  // (the box is measured again: with the new name, without the typed one)
    if (how != OPE_KEEP) return;
    __try {
        r = OpsNameSet(k, OpsEditName(&g_cnEd, kCnOwnWord[k]));
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        LogAnomaly("chances", "renaming a preset faulted");
        r = 0;
    }
    if (r == 1) _snprintf_s(b, sizeof b, _TRUNCATE, OLW_CHP_RENAMED, CnPickName(CN_PRESET_N + k)), CnSaveSay(b, 5000);
    else if (!r) CnSaveSay(OLW_CHP_NOT_RENAMED, 5000);
    if (r) CnClick();
    else CnBuzz();
}
static int CnTypeMsg(UINT msg, WPARAM wp, LPARAM lp)
{
    int r = OPE_NONE;
    if (!g_cnEd.on) {
        if (msg != WM_KEYDOWN || wp != VK_F2 || (lp & 0x40000000) || !g_typeF2 || g_typing) return 0;
        CnTypeStart(0);
        return 1;
    }
    if (!OpsEditMsg(&g_cnEd, g_cnEdEnd, msg, (unsigned)wp, (long)lp, &r)) return 0;  // v3.114.0 A1: nametype_sim.h
    ++g_cnEdMsgs;
    if (r == OPE_KEEP || r == OPE_LEAVE) g_cnEdEnd = r;
    if (r == OPE_REFUSED) g_cnEdBuzz = 1;
    return 1;
}
static void CnTypeHandOver(void)               // v3.114.0 A1: the editor's typing ended: its last key is not the game's and no hotkey either (CnTypePoll waits)
{
    g_typing = 1, g_cnEdClean = 0, g_cnEdT = GetTickCount();
}
static void CnTypePoll(void)
{
    const BYTE *const in = *(const BYTE *volatile *)0x6E8EA4;
    int d;
    if (g_cnEdAge < 999) ++g_cnEdAge;
    if (g_typing == 2) return;                 // v3.114.0 A1: the editor has a pack's name typed (editor.inc)
    g_typeF2 = !g_typing && g_cnEdAge <= 8 && CnTypeReady() && InFront() && g_ops[(unsigned)g_cnSave < OPS_N ? g_cnSave : 0].state == OPS_OK;
    if (!g_typing && g_cnEdAge > 8) return;
    d = CnTypeDown(in);
    if (!g_typing) {
        if (d & 2) g_cnEdPadT = GetTickCount();
        return;
    }
    if (g_cnEd.on) {
        if (!d) g_cnEdFree = 1;
        else if (g_cnEdFree && d == 1 && !g_cnEdMsgs && ++g_cnEdKeys >= 5) {
            g_cnEdEnd = OPE_LEAVE;
            Log("chances: typing a name: the window gets no key messages: stopped");
        }
        // the window is no longer in front, the row is no longer shown, the pad or a mouse button is used: the old name stays
        if (!g_cnEdEnd && (!InFront() || g_cnEdAge > 30 || (g_cnEdFree && (d & 6)))) {
            g_cnEdEnd = OPE_LEAVE;
            LogV("chances: typing a name: stopped, the old name stays (%s)", !InFront() ? "another window is in front" : g_cnEdAge > 30 ? "the row is gone" : d & 2 ? "the pad" : "a mouse button");
        }
        if (g_cnEdBuzz) g_cnEdBuzz = 0, CnBuzz();
        if (g_cnEdEnd) CnTypeEnd(g_cnEdEnd);
    } else {  // it ended: the key that ended it is not the game's either
        g_cnEdClean = d ? 0 : g_cnEdClean + 1;
        if (g_cnEdClean > 2 || GetTickCount() - g_cnEdT > 10000) {
            g_typing = 0;
            return;
        }
    }
    MhBlankPad(), MhBlankMouse();
    ((volatile int *)0x5FF268)[1] = 0;  // (and the pointer moves no row)
}
#else
static int CnTypeMsg(UINT msg, WPARAM wp, LPARAM lp) { (void)msg, (void)wp, (void)lp; return 0; }
static void CnTypePoll(void) {}
static void CnTypeHandOver(void) {}
#endif
static void CnSaveEnter(void)
{
#if V373_HAVE_PRESETS
    const int k = (unsigned)g_cnSave < OPS_N ? g_cnSave : 0;
    char b[96];
    int r = 0;
    if (!CnPresetEnterAct(g_cnSaveArm, k, (int)(g_cnSaveTick - GetTickCount()))) {
        g_cnSaveArm = k;
        if (g_ops[k].state == OPS_EMPTY) _snprintf_s(b, sizeof b, _TRUNCATE, "Press Enter again to save %s.", kCnOwnWord[k]);
        else _snprintf_s(b, sizeof b, _TRUNCATE, "Press Enter again to replace %s.", CnPickName(CN_PRESET_N + k));
        CnSaveSay(b, CN_RESET_ARM_MS);
        CnClick();
        return;
    }
    g_cnSaveArm = -1;
    __try {
        r = OpsSave(k);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        LogAnomaly("chances", "Save Preset faulted");
    }
    if (r > 0) {
        g_cnPreset = CN_PRESET_N + k, g_cnAfter = -1;
        _snprintf_s(b, sizeof b, _TRUNCATE, "Saved as %s.", CnPickName(g_cnPreset));
        CnClick();
        if (CnTypeReady() && GetTickCount() - g_cnEdPadT > 500) {  // v3.106.0 CHP: and its name (saved with the pad: no keyboard in the hand, F2 does it later)
            CnTypeStart(1);
            return;
        }
    } else {
        _snprintf_s(b, sizeof b, _TRUNCATE, "Not saved: nothing changed. See the log.");
        CnBuzz();
    }
    CnSaveSay(b, 5000);
#endif
}
// ---------------------------------------------------------------- v3.106.0 CHP: the steps (the rules: chpages_sim.h); v3.119.0 APPLY: all of them on the copy
static int CnRarityStep(int arg, int item, int dir)
{
    CnRarPend *p = arg == CNR_DRARITY ? &g_cnPendD : &g_cnPendW;
    DtTable t = g_cnD.t;
    unsigned s[WT_N_MAX];
    const int cur = DtGetRar(&t, item), want = CnRarNext(cur, item, dir), tilt = CnShares(s);
    g_cnSayArg = -1;
    if (want == cur || !DtRarAllowed(item, want)) return 0;
    DtRarMove(&t, item, want);
    if (ChpOverRow(&g_cnD.t, &t, s, tilt, 1.0f) >= 0) {  // (a chance would pass 100 % at Drop Rate x1: the line says so)
        CnSay(arg, -1);
        return 0;
    }
    CnRarNote(p, item, cur, want);  // v3.103.0 CH
    g_cnD.t = t, ++g_cnD.rev;
    return 1;
}
static int CnDropStep(int dir)  // one step of Item Drops > Chance. A target the store cannot hold (its rounding) is passed over for the next one
{
    const int e = g_cnEnemy, i = g_cnItem, r0 = e ? e - 1 : 0, r1 = e ? e : DT_ROWS;
    const float mult = CnDropMult();
    unsigned s[WT_N_MAX];
    const int tilt = CnShares(s), start = DtGetRar(&g_cnD.t, i) == DtGetRar(&g_cnD.t0, i) ? CnDropOf(&g_cnD.t0, e, i) : -1, cur = CnDropOf(&g_cnD.t, e, i);
    const int whole = e || !(g_cnD.one >> i & 1u);  // (All Enemies after a step on one enemy: not back to the start, that would lose the step)
    int want = cur, next, k, r, got, back;
    for (k = 0; k < 5; ++k, want = next) {
        DtTable t = g_cnD.t;
        next = ChpStep(want, dir, start < 0 ? cur : start);
        if (next == want) return 0;
        if ((next + 5) / 10 == (cur + 5) / 10) continue;  // (the row would show the same number)
        if (start >= 0 && next != start && (next + 5) / 10 == (start + 5) / 10) next = start;  // (0.102 beside 0.1: the way back ends at the exact start)
        back = (whole && next == start) || (!e && !cur && start > 0);
        if (back) for (r = r0; r < r1; ++r) t.cell[r][i] = g_cnD.t0.cell[r][i];  // (the start itself; All Enemies up from 0: its proportions)
        if (back && dir < 0 && ChpOverRow(&g_cnD.t, &t, s, tilt, mult) >= 0) t = g_cnD.t, back = 0;  // (an enemy past 100 % would rise on the way: a plain step down)
        if (next != start || !back) {
            if (e) ChpSetDrop(&t, e - 1, i, next, s, tilt, mult);
            else ChpSetDropAll(&t, i, next, s, tilt, mult);
        }
        got = CnDropOf(&t, e, i);
        if (dir > 0 ? (got + 5) / 10 <= (cur + 5) / 10 : (got + 5) / 10 >= (cur + 5) / 10) continue;
        if ((r = ChpOverRow(&g_cnD.t, &t, s, tilt, mult)) >= 0) {
            CnSay(CNR_DCHANCE, r);
            return 0;
        }
        if (e) g_cnD.one |= WT_BIT(i);
        g_cnD.t = t, ++g_cnD.rev;
        return 1;
    }
    return 0;
}
static int CnListStep(int i, int dir)  // one step of World Items / Enemy Spawns > Chance: this number alone; a step up ends at 100 % in total
{
    const int next = ChpShareStep(g_cnD.w, CnListN(g_cnOpen.lp), i, dir, g_cnD.w0[i]);
    if (next == (int)g_cnD.w[i]) return 0;
    g_cnD.w[i] = (unsigned)next, ++g_cnD.rev;
    return 1;
}
// v3.119.0 APPLY: the copy goes into the stores. v4.0.0 HUNDRED: World Items / Enemy Spawns only at 100 % (CnApplyWhy): nothing is shared out, and a class
// that changed moves no number of World Items: only the player does. Item Drops: nothing is missing below 100 % (a kill may leave nothing).
static int CnApply(int lp)
{
    const int list = CnPageList(lp), n = CnListN(lp);
    unsigned s[WT_N_MAX];
    if (CnApplyWhy(lp)) return 0;
    if (n && memcmp(g_cnD.w, g_cnD.w0, sizeof(unsigned) * (size_t)n)) {
        WtCopy(list, s);
        if (!ChpApplyShare(s, g_cnD.w, n, g_cnD.E, WtDefaults(list))) return 0;
        WtEditList(list, s);
    }
    if (lp != LP_ENEMYSP) DtEditTable(&g_cnD.t);
    _snprintf_s(g_cnDoneMsg, sizeof g_cnDoneMsg, _TRUNCATE, "%s", OLW_CHP_APPLIED);
    CnDraftNew(lp);  // (the page shows what is used now)
    return 1;
}
// one step of a row: dir -1 / +1, pts = the hold's steps. 1 = moved, 0 = refused (grey / the end)
static int CnStep(int arg, int dir, int pts)
{
    DtTable t;
    int n = pts < 0 ? -pts : pts, moved = 0;
    if (CnArgPage(arg) >= 0) CnVisit(CnArgPage(arg));
    g_cnLv.on = 0;  // v4.0.0 HUNDRED: the player goes on here
    switch (arg) {
    case CNR_DENEMY: g_cnEnemy = CnWrap(g_cnEnemy, dir, 1 + WT_N_ENEMIES), g_cnSayArg = -1; return 1;
    case CNR_EENEMY: g_cnEs = CnWrap(g_cnEs, dir, WT_N_ENEMIES); return 1;
    case CNR_DITEM: case CNR_WITEM: {  // v3.103.0 CH: rarity by rarity
        int *i = arg == CNR_DITEM ? &g_cnItem : &g_cnWItem;
        CnTable(&t);
        *i = CnRarStep(&t, *i, dir, arg == CNR_DITEM ? &g_cnPendD : &g_cnPendW);
        g_cnSayArg = -1;
        return 1;
    }
    case CNR_DRARITY: return CnRarityStep(arg, g_cnItem, dir);
    case CNR_WRARITY: return CnRarityStep(arg, g_cnWItem, dir);
    case CNR_PRESET:
#if V373_HAVE_PRESETS
        CnPresetPicked(OpsListStep(CnPick(), dir, CN_PRESET_N, OpsMask()));  // v3.103.0 CH: + the own ones that exist
#else
        CnPresetPicked(CnWrap(CnPresetIdx(g_cnPreset), dir, CN_PRESET_N));
#endif
        return 1;
    case CNR_SAVEP:  // v3.103.0 CH: the slot only: Enter saves (CnSaveEnter)
        g_cnSave = CnWrap(g_cnSave, dir, OPS_N);
        g_cnSaveArm = -1, g_cnSaveMsg[0] = 0;
        return 1;
    case CNR_DCHANCE: case CNR_WCHANCE: case CNR_ECHANCE:
        if (CnRowGrey(arg)) return 0;
        g_cnSayArg = -1;
        for (; n > 0; --n, moved = 1)
            if (!(arg == CNR_DCHANCE ? CnDropStep(dir) : CnListStep(arg == CNR_WCHANCE ? g_cnWItem : g_cnEs, dir))) break;
        if (moved || dir < 0) g_cnSayArg = -1;
        else CnSay(arg, g_cnSayArg == arg ? g_cnOver : -1);  // (the line says why it cannot go higher)
        return moved;
    }
    return 0;
}
static int CnResetItemRow(int item, int world)  // Reset This Item: in the page's copy, as a step (v3.119.0); 0 = no room below 100 %
{
    DtTable t = g_cnD.t;
    if (world) {  // World Items: its default rarity and its default chance here
        const int d = CnWorldDefault(item), in = (g_cnD.E >> item & 1u) != 0;
        if (in && d > ChpShareRoom(g_cnD.w, WT_N_ITEMS, item)) return 0;
        DtRarMove(&t, item, DtDefRar(item));
        if (in) g_cnD.w[item] = (unsigned)d;
    } else {  // Item Drops: its default rarity and its default chance on every enemy
        unsigned s[WT_N_MAX];
        const int tilt = CnShares(s);
        ChpResetItem(&t, item);
        if (CnDropMult() > 0.0f && ChpOverRow(&g_cnD.t, &t, s, tilt, CnDropMult()) >= 0) return 0;
    }
    g_cnD.t = t, ++g_cnD.rev;
    return 1;
}
static void CnResetPage(int arg)  // Reset This Page: the stores at once
{
    if (arg == CNR_ERESETP) {
        CnResetList(WT_ENEMIES);
    } else if (arg == CNR_WRESETP) {
        DtEditResetRar();
        CnResetList(WT_ITEMS);
    } else {
        DtEditResetPage();
        CnResetList(WT_SUPPLY);
    }
    CnDraftNew(CnArgPage(arg));
    g_cnPendD.on = g_cnPendW.on = 0;
}
static void CnLeave(void)  // the cursor left the row / Options opened again: forget the hold; the graph and the window go off
{
    g_cnh.arg = -1, g_cnh.hr.stop = 0;
    HrReset(&g_cnh.hr);
    GraphOff();  // v3.79 R2: always (Options closing or opening: no graph, whatever g_cnGraphOn says)
    g_cnGraphOn = 0;
    ChpWinOff();  // v3.106.0 CHP
    CnVisitEnd();
    g_cnPresetArm = -1, g_cnPresetTick = 0;  // v3.78 CH378b: a new Options opening: no waiting confirm
    g_cnSaveArm = -1, g_cnSaveMsg[0] = 0, g_cnPendD.on = g_cnPendW.on = 0;  // v3.103.0 CH
    g_cnEdAge = 999;  // v3.106.0 CHP: (a name being typed: the next poll ends it)
    g_cnOwnLp = -1;                            // (the own presets are read again when the page opens)
    g_cnAfter = -1;                           // v3.80 G3: the page was left: the table is the comparison again
    memset(&g_cnTSig, 0, sizeof g_cnTSig);
}
// v3.83 RZ (R1): the hold clock's row step and apply (holdrep_sim.h HrFrame)
#define CN_STEP_MILLI 500  // a Chance step: 0.5 % (below 1 % the ladder's smaller ones, at the same pace)
typedef struct { int arg, pts, dir; } CnApplyCtx;
static int CnApplyHold(void *ctx, int steps)
{
    CnApplyCtx *c = (CnApplyCtx *)ctx;
    c->pts = steps;
    return CnStep(c->arg, steps < 0 ? -1 : 1, steps);
}
// v3.103.0 F1: the confirms (Preset, Save Preset, Reset This Page) live while the cursor stays on their row. The page input 0x525AA0 calls
// a row's input only while left / right is held, on Enter let go or on a click, so the time of the last frame comes from the draw (CnFrame) as well:
// before, every second Enter more than 250 ms after the first one found a gap and only armed again. arg = the cursor row's, -1 = no row of Chances.
static void CnArmsFrame(int arg, unsigned now)
{
    if (arg == CNR_PRESET) {  // v3.78 V378-003: the confirm lives only while the cursor stays on this row (a gap of frames = it was elsewhere)
        if (g_cnPresetArm >= 0 && CnPresetArmFrame(g_cnPresetArm, now, g_cnPresetSeen) < 0) {
            g_cnPresetArm = -1, g_cnPresetTick = 0;
            Encode(g_cnTxtPreset, sizeof g_cnTxtPreset, "");
        }
        g_cnPresetSeen = now;
    } else if (g_cnPresetArm >= 0) {  // another row has the cursor: the confirm and its message are gone
        g_cnPresetArm = -1, g_cnPresetTick = 0;
        Encode(g_cnTxtPreset, sizeof g_cnTxtPreset, "");
    }
    if (arg != CNR_SAVEP) {  // v3.103.0 CH: the same rules for Save Preset's confirm
        g_cnSaveArm = -1, g_cnSaveMsg[0] = 0;
    } else {
        if (g_cnSaveArm >= 0 && CnPresetArmFrame(g_cnSaveArm, now, g_cnSaveSeen) < 0) g_cnSaveArm = -1, g_cnSaveMsg[0] = 0;
        g_cnSaveSeen = now;
    }
    if (arg != g_cnArm) g_cnArm = -1;  // v3.106.0 CHP: the same rules for Reset This Page's
    else if (g_cnArm >= 0 && CnPresetArmFrame(g_cnArm, now, g_cnArmSeen) < 0) g_cnArm = -1;
    g_cnArmSeen = now;
    if (arg != g_cnDone) g_cnDone = -1;
}
static int CnActionInput(int arg)  // the resets and Apply: Enter or a click
{
    static const char *const kPage[3] = { "Item Drops", "World Items", "Enemy Spawns" };
    const int lp = CnArgPage(arg), k = lp == LP_DROPS ? 0 : lp == LP_ITEMSP ? 1 : 2;
    if (!FcClickOk()) return 0;
    CnVisit(lp);
    g_cnLv.on = 0;  // v4.0.0 HUNDRED
    if (CnRowGrey(arg)) {  // (Apply: nothing changed, or everything at 0)
        CnBuzz();
        return 0;
    }
    if (arg >= CNR_DAPPLY) {  // v3.119.0 APPLY
        if (!CnApply(lp)) {
            CnBuzz();
            return 0;
        }
        g_cnDone = arg, g_cnDoneTick = GetTickCount() + 4000;
        if (LogQuota(&g_cnQ, 40)) LogV("chances: %s: %s", kPage[k], g_cnDoneMsg);
        CnClick();
        return 0;
    }
    if (arg == CNR_DRESETI || arg == CNR_WRESETI) {
        const int item = arg == CNR_WRESETI ? g_cnWItem : g_cnItem;
        if (!CnResetItemRow(item, arg == CNR_WRESETI)) {
            CnSay(arg, -1);
            CnBuzz();
            return 0;
        }
        if (LogQuota(&g_cnQ, 40)) LogV("chances: %s: Reset This Item: %s", kPage[k], kCnItemName[item]);
    } else if (g_cnArm == arg && (int)(g_cnArmTick - GetTickCount()) > 0) {  // the second Enter within 6 s
        g_cnArm = -1, g_cnDone = arg, g_cnDoneTick = GetTickCount() + 4000;
        CnResetPage(arg);
        if (LogQuota(&g_cnQ, 40)) LogV("chances: %s: Reset This Page", kPage[k]);
    } else {  // the first Enter: arm (the line asks)
        g_cnArm = arg, g_cnArmTick = GetTickCount() + CN_RESET_ARM_MS, g_cnDone = -1;
    }
    CnClick();
    return 0;
}
static int CnRowInput(int arg)  // the cursor row's input (0x525AA0: not every frame, see CnArmsFrame)
{
    int press, held, byMouse = 0;
    const unsigned now = WtNowMs();
    CnArmsFrame(arg, now);
    if (CnArgKind(arg) == CNK_ACTION) return CnActionInput(arg);
    if (arg != g_cnh.arg) {
        g_cnh.arg = arg, g_cnh.hr.stop = 0;
        HrReset(&g_cnh.hr);
    }
    press = WtPressDir(&byMouse);
    held = WtHeldDir();
    if (press && now - g_cnh.pressMs < 12) press = 0;
    if (press) g_cnh.pressMs = now;
    if (g_cnh.hr.stop && now - g_cnh.hr.stopMs > HR_GAP_MS) g_cnh.hr.stop = 0;  // v3.84 MO: a release no call saw (holdrep_sim.h HrFrame's rule)
    if (held != g_cnh.hr.stop) g_cnh.hr.stop = 0;
    if (g_cnh.hr.stop) {
        g_cnh.hr.stopMs = now;
        return 0;
    }
    if (arg == CNR_PRESET && FcComboOk()) {  // v3.78 CH378b: Enter (or a click on the label)
        CnPresetEnter();
        return 0;
    }
    if (arg == CNR_SAVEP && FcComboOk()) {  // v3.103.0 CH
        CnSaveEnter();
        return 0;
    }
    if (CnArgKind(arg) == CNK_PICKER) {  // a press, no repeat (a grey item or enemy is stepped too)
        if (!press) return 0;
        if (CnStep(arg, press, 1)) CnClick();
        else CnBuzz();
        return 0;
    }
    if (CnRowGrey(arg)) {  // grey: the buzzer once per press
        if (!(held ? held : press)) return 0;
        if (press) CnBuzz();
        g_cnh.hr.stop = held, g_cnh.hr.stopMs = now;
        HrReset(&g_cnh.hr);
        return 0;
    }
    // v3.83 RZ (R1): one clock for every value row (holdrep_sim.h); a refused step is retried as one step
    {
        CnApplyCtx c;
        int r;
        c.arg = arg, c.pts = 0, c.dir = held ? held : press;
        r = HrFrame(&g_cnh.hr, held, press, now, CN_STEP_MILLI, CnApplyHold, &c);
        if (r == HR_MOVED) {
            if (now - g_cnh.soundMs >= 60) {
                CnClick();
                g_cnh.soundMs = now;
            }
            if (LogQuota(&g_cnQ, 60)) LogV("chances: row %d (%s): %+d step(s)%s", arg, arg == CNR_ECHANCE ? kCnEnemyName[g_cnEs] : kCnItemName[arg == CNR_WCHANCE ? g_cnWItem : g_cnItem],
                                           c.pts, held ? " (held)" : "");
        } else if (r == HR_ENDED) {
            CnBuzz();  // the end of the range, even as one step: once, then the repeat waits until the key is let go or reversed
            if (LogQuota(&g_cnQRefuse, 40)) LogV("chances: row %d at its end", arg);
        }
    }
    return 0;
}

// ---------------------------------------------------------------- once a frame, row 0 of the page shown: the window, the preset table
static void CnWinFrame(int lp)  // Item Drops, World Items, Enemy Spawns
{
    static ChpWinIn s_in;
    static CnWinSig s_sig;
    CnWinSig g;
    unsigned s[WT_N_MAX], s0[WT_N_MAX];
    CnVisit(lp);
    memset(&g, 0, sizeof g);
    g.lp = lp, g.a = lp == LP_ENEMYSP ? g_cnEs : lp == LP_ITEMSP ? g_cnWItem : g_cnItem, g.b = lp == LP_DROPS ? g_cnEnemy : 0;
    g.mult = CnDropMult(), g.dt = g_dtSerial, g.visit = g_cnOpen.mult;
    g.wt0 = g_wtSerial[WT_ITEMS], g.wt1 = g_wtSerial[WT_ENEMIES], g.wt2 = g_wtSerial[WT_SUPPLY];
    g.E = WtCacheGet(lp == LP_DROPS ? WT_SUPPLY : lp == LP_ITEMSP ? WT_ITEMS : WT_ENEMIES)->E, g.quarter = GetTickCount() / 250, g.rev = g_cnD.rev;
    if (memcmp(&g, &s_sig, sizeof g)) {
        const DtTable *t = &g_cnD.t;  // v3.119.0 APPLY: the window shows the numbers of the rows, applied or not
        if (lp == LP_DROPS) {
            int tilt;
            memset(s, 0, sizeof s);
            tilt = (WtSupplyShares(s) & WTP_TILT) != 0;
            memcpy(s0, g_cnOpen.s[WT_SUPPLY], sizeof s0);
            if (!s[WT_N_HENRY] && !(g.E & WT_HERS_MASK)) memset(s0 + WT_N_HENRY, 0, sizeof(unsigned) * WT_N_HERS);  // (hers out: as WtSupplyShares)
            ChpFillDrops(&s_in, t, s, g.mult, &g_cnOpen.t, s0, g_cnOpen.mult, tilt, g.E, g_cnEnemy - 1, g_cnItem);
        } else {
            CnShown(CnPageList(lp), g_cnOpen.s[CnPageList(lp)], g.E, s0);
            if (lp == LP_ITEMSP) ChpFillItems(&s_in, t, g_cnD.w, &g_cnOpen.t, s0, g.E, g_cnWItem);
            else ChpFillEnemies(&s_in, g_cnD.w, s0, g_cnEs);
        }
        s_sig = g;
    }
    ChpWinSet(&s_in, lp);
}
static void CnFrame(int lp)
{
    CnOwnFrame(lp);  // v3.103.0 CH
    if (g_olOn && lp == g_lpage) {  // v3.103.0 F1 / F2: each frame of the page shown
        int op, orow, arg = -1;
        if (OlRowAt(lp, ActiveCursor(), &op, &orow, &arg) != OLK_CHANCE) arg = -1;
        CnArmsFrame(arg, WtNowMs());
        if (arg == CNR_SAVEP) g_cnEdAge = 0;  // v3.106.0 CHP
        WtFlush(0);  // an edit is written 500 ms after its last step (before: only with the next input or when the page was left)
    }
    if (lp != LP_CHANCES) g_cnAfter = -1;  // v3.80 G3: the page was left: the table is the comparison again
    if (g_olOn && (lp == LP_DROPS || lp == LP_ITEMSP || lp == LP_ENEMYSP)) {  // v3.106.0 CHP: the window
        if (g_cnGraphOn) GraphOff();
        g_cnGraphOn = 0;
        __try {
            CnWinFrame(lp);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            static LONG s_f;
            if (LogQuota(&s_f, 3)) LogAnomaly("chances", "the window's content faulted");
        }
        return;
    }
    if (g_cnOpen.lp >= 0) {  // the page was left: the visit and what was not applied are gone
        CnVisitEnd();
        ChpWinOff();
    }
    if (g_olOn && lp == LP_CHANCES) {  // v3.80 G3: the preset overview below the eight rows
        CnTSig ts;
        float y;
        int n;
        const int idx = CnPick(), own = CnOwnSlot(idx);  // v3.103.0 CH: + the own ones
        char up[24];
        const int armed = g_cnPresetArm >= 0 && (int)(g_cnPresetTick - GetTickCount()) > 0;
        const int mode = g_cnAfter >= 0 ? 2 : armed ? 1 : 0;
        memset(&ts, 0, sizeof ts);
        ts.lp = lp, ts.preset = idx, ts.mode = mode, ts.after = g_cnAfter, ts.dt = g_dtSerial;
#if V373_HAVE_PRESETS
        ts.own = g_opsRev;
#endif
        ts.wt0 = g_wtSerial[WT_ITEMS], ts.wt1 = g_wtSerial[WT_ENEMIES], ts.wt2 = g_wtSerial[WT_SUPPLY];
        if (g_cnGraphOn && !memcmp(&ts, &g_cnTSig, sizeof ts)) {
            GraphSet(&g_cnTblIn, lp);  // v3.81 G1 (4): back from a child page g_grLp still holds the child's id: the table must be shown again
            return;
        }
        __try {  // v3.81 G1 (2): every mode compares the settings in use now (after a load: against the new settings, so the cells read equal)
            CnTableCompute(idx, &g_cnDiff);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            static LONG s_f;
            memset(&g_cnDiff, 0, sizeof g_cnDiff);
            if (LogQuota(&s_f, 3)) LogAnomaly("chances", "the preset overview faulted");
        }
        n = g_lpCount[lp];
        y = (float)(96 + 22 * (n > 0 ? n - 1 : 0) + 24 + 4);
        if (own < 0) strcpy_s(up, sizeof up, kCnPresetUpper[idx]);
        else CnUpper(CnPickName(idx), up, sizeof up);
        CnFillTable(&g_cnTblIn, &g_cnDiff, mode, up, CN_TABLE_X, y, CN_TABLE_W, CN_GRAPH_BOTTOM - y,
                    g_cnTblTitle, sizeof g_cnTblTitle, ++g_cnTblRev);
        if (own >= 0 && CnOwnName(own)[0]) strcpy_s(g_cnHead, sizeof g_cnHead, up), g_cnTblIn.head[1] = g_cnHead;  // v3.106.0 CHP: its name
        else if (own >= 0) g_cnTblIn.head[1] = kCnOwnHead[own];  // (up is this call's: the title holds its own copy)
        else g_cnTblIn.head[1] = kCnPresetUpper[idx];
        if (CnPickBad(idx)) {  // nothing to compare with
            int i;
            for (i = 0; i < CNP_N; ++i) g_cnTblIn.cellB[i] = "-";
            _snprintf_s(g_cnTblTitle, sizeof g_cnTblTitle, _TRUNCATE, "%s CANNOT BE READ", up);
        }
        GraphSet(&g_cnTblIn, lp);
        g_cnGraphOn = 1;
        g_cnTSig = ts;
        return;
    }
    if (g_cnGraphOn) GraphOff();
    ChpWinOff();
    g_cnGraphOn = 0;
}

// ---------------------------------------------------------------- the thunks and the records
#define CN_ROW(n) \
    static int __cdecl CnIn##n(BYTE *c, int k) { (void)c; (void)k; return CnRowInput(n); } \
    static int __cdecl CnGet##n(void) { return 0; } \
    static int __cdecl CnDs##n(void) { return CnRowDesc(n); }
CN_ROW(0) CN_ROW(1) CN_ROW(2) CN_ROW(3) CN_ROW(4) CN_ROW(5) CN_ROW(6) CN_ROW(7) CN_ROW(8) CN_ROW(9) CN_ROW(10) CN_ROW(11) CN_ROW(12) CN_ROW(13) CN_ROW(14) CN_ROW(15) CN_ROW(16) CN_ROW(17) CN_ROW(18)
static const void *const kCnIn[CNR_N] = { CnIn0, CnIn1, CnIn2, CnIn3, CnIn4, CnIn5, CnIn6, CnIn7, CnIn8, CnIn9, CnIn10, CnIn11, CnIn12, CnIn13, CnIn14, CnIn15, CnIn16, CnIn17, CnIn18 };
static const void *const kCnGet[CNR_N] = { CnGet0, CnGet1, CnGet2, CnGet3, CnGet4, CnGet5, CnGet6, CnGet7, CnGet8, CnGet9, CnGet10, CnGet11, CnGet12, CnGet13, CnGet14, CnGet15, CnGet16, CnGet17, CnGet18 };
static const void *const kCnDs[CNR_N] = { CnDs0, CnDs1, CnDs2, CnDs3, CnDs4, CnDs5, CnDs6, CnDs7, CnDs8, CnDs9, CnDs10, CnDs11, CnDs12, CnDs13, CnDs14, CnDs15, CnDs16, CnDs17, CnDs18 };

// layout.inc OlBuildPage: an OLK_CHANCE row's record (d->arg = CNR_*, d->label / d->desc its words); 0 = left out
static int CnRowFill(DWORD *r, const OlRowDef *d, const DWORD *actIds)
{
    const int a = d->arg;
    if (a < 0 || a >= CNR_N || !d->label) return 0;
    g_cnLine[a] = Ol4Add(d->desc);
    if (a < CNR_VALN) {
        g_cnValIds[a][0] = g_cnValIds[a][1] = (DWORD)CN_VALID(a);
        FillRow(r, kCnIn[a], kCnGet[a], g_cnValIds[a], 2, Ol4Add(d->label), kCnDs[a]);
    } else {
        (void)actIds;
        FillRow(r, kCnIn[a], (const void *)0x51EB10, g_cnNoVal, 1, Ol4Add(d->label), kCnDs[a]);  // an action (Button Config's shape; v3.119.0: without its "Press")
    }
    ++g_cnBuilt;
    return 1;
}
// v3.119.0: Back on the Chances pages: no "Press" either, and its line says it while the page holds numbers that are not applied
static int g_cnBackLine;
static int __cdecl CnBackDesc(void)
{
    const char *t = CnLeaveLine();  // v4.0.0 HUNDRED
    if (!t && !CnDirty()) return g_cnBackLine;
    Encode(g_cnTxtLine, sizeof g_cnTxtLine, t ? t : OLW_CHP_BACK_UNDO);
    return MSG_V73 + CN_LINE0;
}
static void CnBackRow(int lp, DWORD *r, int line)  // layout.inc OlBuildPage, OLK_BACK
{
    if (lp != LP_CHANCES && lp != LP_DROPS && lp != LP_ITEMSP && lp != LP_ENEMYSP) return;
    if (r[3]) r[3] = (DWORD)(ULONG_PTR)g_cnNoVal;
    if (lp != LP_CHANCES) g_cnBackLine = line, r[6] = (DWORD)(ULONG_PTR)CnBackDesc;
}
