// ================================================================ v3.78 CH378: Randomizer > Chances, Enemy Drops, Fine Tune
// v3.80 G2: Enemy Drops = Rarity picker + Chance (the picked rarity's number of five), Item Rarity (page 23: Item, Rarity, Share, All Weapons, Graph, Reset This Page).
// Spec: staging\v378\PLAN_RANDOMIZER_378.md section 5, staging\v378\BRIEF_S3A_PAGES.md. Included by layout.inc (before OlBuildPage).
// The rows are layout.inc's OLK_CHANCE rows (arg = CHR_*), built from layout_sim.h's tables: a record with its own input / getter /
// line thunks per arg (as wtrows.inc), its value text answered when the game asks for it (CnText, MSG_V73 + CN_VAL0 + row).
//   - Chances: four share rows (the SAME records as the weight pages: they edit the Item Types / Enemy Types lists through
//     chances_sim.h's CnGroupStep, so both pages always show the same numbers) and the Enemy Drops folder.
//   - Enemy Drops: the Enemy picker (21 Enemy Types, wrapping), three numbers (DtEditNum: 0.05 %, hold repeats), the Fine Tune
//     folder (its line says how many items are set by hand) and the Graph style ([Randomizer] GraphDrops).
//   - Fine Tune: the Item picker (34, Supply Weights order), Chance (DtEditCell: 0.01 %, `*` = set by hand), Follow Group and
//     Reset This Enemy (actions).
// The graph below the rows of the two table pages: CnFrame (once a frame, row 0 of the page shown) calls GraphSet when anything
// it shows changed, GraphOff off those pages (graph.inc). Their row step is 22 (SlotRowStep's 12-row pitch) and their description
// sits lower (descfit.inc DescShift).
#include "graph_sim.h"
static void GraphSet(const GrIn *in, int lp);  // v3.78 GR378: graph.inc (included after screenfx.inc: its device helpers)
static void GraphOff(void);
#include "chances_sim.h"

typedef char CnRowsFit[CN_WHY0 + 1 == CN_LINE0 && CN_WHY1 + 1 < CN_LINE1 && CN_LINE1 + 1 == CN_END && CN_END <= V73_N && CNR_N == 31 && CNR_VALN == 26 ? 1 : -1];
// v3.80 G2: the value text id of row r is MSG_V65 + CN_V65_VAL0 + r (IDS_380.md: G2's V65 96 .. 150; sh4windowmod.c MsgText sends it here)
#define CN_VALID(r) (MSG_V65 + CN_V65_VAL0 + (r))
#define CN_GRAPH_X 36.0f
#define CN_GRAPH_W 440.0f
#define CN_GRAPH_BOTTOM 416.0f  // (the canvas is 448 high: the description's one line sits under it)

static const char *const kCnRarPickWord[CN_PICK_N] = { OLW_DROPS_RARITY_V_COMMON, OLW_DROPS_RARITY_V_UNCOMMON, OLW_DROPS_RARITY_V_RARE,
                                                       OLW_DROPS_RARITY_V_LEGENDARY, OLW_DROPS_RARITY_V_MYTHIC };  // Enemy Drops' Rarity picker (WTD_COMMON .. WTD_MYTHIC)
static const char *const kCnRarWord[WTD_N] = { OLW_RARITY_RARITY_V_COMMON, OLW_RARITY_RARITY_V_UNCOMMON, OLW_RARITY_RARITY_V_RARE,
                                               OLW_RARITY_RARITY_V_LEGENDARY, OLW_RARITY_RARITY_V_MYTHIC, OLW_RARITY_RARITY_V_ANY_KILL };  // Item Rarity's Rarity row
static const char *const kCnStyleWord[GR_STYLES] = { OLW_DROPS_GRAPH_V_BARS, OLW_DROPS_GRAPH_V_PIE, OLW_DROPS_GRAPH_V_STRIP,
                                                      OLW_DROPS_GRAPH_V_TILES, OLW_DROPS_GRAPH_V_ODDS };
static int g_cnEnemy;                    // the picked Enemy Types entry (= the drop table's row), 0 .. 20
static int g_cnItem;                     // the picked item (Supply Weights order), 0 .. 33
static int g_cnRarPick;                  // v3.80 G2: Enemy Drops' Rarity picker, 0 .. 4 (= WTD_COMMON .. WTD_MYTHIC; not stored)
static int g_cnRi;                       // v3.80 G2: Item Rarity's picked item (Supply Weights order), 0 .. 33
static volatile LONG g_cnStyleRa = GR_PIE;  // v3.80 G2: [Randomizer] GraphRarity
static volatile LONG g_cnStyle = GR_PIE;  // v3.84 RM: Pie is the default of every chart page; [Randomizer] GraphDrops
static volatile LONG g_cnStyleIt = GR_PIE, g_cnStyleEn = GR_PIE;  // v3.78 CH378b: [Randomizer] GraphItems / GraphEnemies
static int g_cnIs, g_cnEs;               // v3.78 CH378b: the picked item (Item Spawns), the picked enemy (Enemy Spawns)
static int g_cnPreset;                   // v3.78 CH378b: the Preset row's picked name (not saved)
// v3.82 FT: Fine Tune's Item Filter, Tuning and clipboard (none stored: they live until the game exits; CnLeave drops only the confirm)
static int g_cnFilter;                   // CNF_ALL / CNF_CAN / CNF_CANT
static int g_cnTuneVal;                  // Tuning's picked value: CNT_COPY / CNT_PASTE / CNT_FAMILY
static DtClip g_cnClip = { -1 };         // the copied enemy's numbers and cells (src -1 = none; DtClipInit fills the cells at CnTexts)
static int g_cnTuneArm;                  // CnTuneKey of the paste a first Enter armed (0 none); lives CN_RESET_ARM_MS while the cursor stays on the row
static DWORD g_cnTuneTick;               // when the armed state ends
static unsigned g_cnTuneSeen;            // the last frame the Tuning row was the cursor row (WtNowMs)
static DWORD g_cnTuneMsgTick;            // when the result line ends
static char g_cnTuneMsg[64];             // the Tuning row's line after a Copy / Paste ("Pasted on 5 Weak enemies.")
static int g_cnFtEnemy = -1;             // the enemy the Item row was last settled for (CnFrame: Enemy Drops may have changed it)
static int g_cnFilterLine[CNF_N], g_cnTuneLine[CNT_N];  // the value lines (Ol4Add)
static const char *const kCnFilterWord[CNF_N] = { OLW_FINETUNE_ITEM_FILTER_V_ALL_ITEMS, OLW_FINETUNE_ITEM_FILTER_V_CAN_DROP,
                                                  OLW_FINETUNE_ITEM_FILTER_V_CAN_T_DROP };  // v3.84 RM (item 7)
static const char *const kCnTuneWord[CNT_N] = { OLW_FINETUNE_TUNING_V_COPY, OLW_FINETUNE_TUNING_V_PASTE_HERE, OLW_FINETUNE_TUNING_V_PASTE_TO_FAMILY };
static const char *const kCnClassWord[DTK_N] = { "Weak", "Strong", "Ghost", "Named", "Walter" };  // the drop classes (kDtRowClass), for the paste lines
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
static const char *const kCnOwnHead[OPS_N] = { "PRESET 1", "PRESET 2", "PRESET 3", "PRESET 4", "PRESET 5" };  // the table's column (nine letters at most)
static int g_cnSave;                     // Save Preset's picked slot, 0 .. 4 (not stored)
static int g_cnSaveArm = -1;             // the slot a first Enter armed (-1 none; 6 s, only while the cursor stays on the row)
static DWORD g_cnSaveTick;
static unsigned g_cnSaveSeen;
static char g_cnSaveMsg[64];             // the row's line while armed / after a save
static CnRarPend g_cnRarPend;            // Item Rarity: the place of the item whose rarity was just changed (chances_sim.h)
static int g_cnLine[CNR_N];              // each row's own line id (Ol4Add)
static DWORD g_cnValIds[CNR_VALN][2];    // each value row's value table { X, X } (both arrows)
static BYTE g_cnTxt[CNR_VALN][48];       // the value texts as last asked
static BYTE g_cnTxtWhy[48];              // "Never dies."
static BYTE g_cnTxtWhy1[48];             // v3.80 G2: "No item has this rarity."
static int g_cnShareAllLine, g_cnShareBandLine;  // v3.80 G2: Item Rarity > Share's line for an Any Kill item; v3.81 G1: and for a banded item (Ol4Add)
static BYTE g_cnTxtLine[96];             // Fine Tune's folder line
static int g_cnStyleLine[4][GR_STYLES];  // Graph's line for each style (the plan's value lines, Ol4Add): [0] Enemy Drops, [1] Item Spawns, [2] Enemy Spawns, [3] Item Rarity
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
typedef struct { int lp, enemy, item, style, rate; LONG dt, wt; } CnSig;  // (Item Rarity: enemy = -1)
static CnSig g_cnSig;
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
static int g_cnOwnLp = -1, g_cnFront = 1;
static void CnOwnFrame(int lp)  // CnFrame: the files are read when the page opens and when the game window comes back to the front
{
#if V373_HAVE_PRESETS
    if (g_olOn && lp == LP_CHANCES) {
        const int front = InFront();
        if (g_cnOwnLp != lp || (front && !g_cnFront)) OpsScan(), g_vbxCnW = -1.0f;  // (valbox.inc: the box is measured again, with their names)
        g_cnFront = front;
    }
#endif
    g_cnOwnLp = lp;
}
static void CnTexts(void)  // OlLayoutBuild, before the pages
{
    g_cnBuilt = 0;
    Encode(g_cnTxtWhy, sizeof g_cnTxtWhy, OLW_DROPS_COMMON_GREY);
    Encode(g_cnTxtWhy1, sizeof g_cnTxtWhy1, OLW_DROPS_CHANCE_GREY);
    Encode(g_cnTxtPreset, sizeof g_cnTxtPreset, "");
    if (g_cnClip.src < 0) DtClipInit(&g_cnClip);  // (the clipboard survives a rebuild of the pages: only a first build empties it)
}
// v3.85 COL: the class word of Enemy Drops' Rarity row and Item Rarity's Rarity row is drawn in its rarity's colour (graph_sim.h kGrRarity, the same
// table as the graphs). sh4windowmod.c RowValueC asks for the row being drawn; 1 = *rgb is the game's text colour (0x80 per channel = full), 0 = stock.
static int CnRarWordRgb(int page, int row, DWORD *rgb)
{
    int op, orow, arg, rar = -1, g;
    if (!g_olOn || OlRowAt(page, row, &op, &orow, &arg) != OLK_CHANCE) return 0;
    if (arg == CNR_DRARITY) {
        rar = g_cnRarPick;
    } else if (arg == CNR_RRARITY) {
        DtTable t;
        __try {
            DtMenuTable(&t);
            rar = DtGetRar(&t, g_cnRi);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return 0;
        }
    } else {
        return 0;
    }
    g = CnGraphGroup(rar);
    *rgb = GrTextBgr(kGrRarity[g < 0 || g >= GR_GROUPS ? 0 : g]);  // v3.86 LT: 0x00BBGGRR (graph_sim.h; red and blue were swapped)
    return 1;
}
static const BYTE *CnText(int id)  // MsgText: the value texts (MSG_V65 + CN_V65_VAL0 + r) and MSG_V73 + CN_WHY0 .. CN_END - 1 (the titles: look.inc LkText)
{
    const int k = id - MSG_V73;
    if (id >= CN_VALID(0) && id < CN_VALID(CNR_VALN)) {
        const int r = id - CN_VALID(0);
        char b[64];
        unsigned s[WT_N_MAX];
        DtTable t;
        b[0] = 0;
        __try {
            if (r == CNR_RWEAPON) {  // v3.85 SH: All Weapons = the weapons' summed drop chance per average kill (CnWeaponsAvg: the pie's weapon slices)
                int fl;
                DtMenuTable(&t);
                memset(s, 0, sizeof s);
                fl = WtSupplyShares(s);
                CnFmtPct((int)(CnWeaponsAvg(&t, s, (fl & WTP_TILT) != 0, WtCacheGet(WT_SUPPLY)->E, CnDropMult()) * 1000.0 + 0.5), 0, b, sizeof b);
            } else if (r <= CNR_RWEAPON) {  // a share: the group's shown tenths added (the weight pages' own numbers)
                const int list = CnGroupList(r);
                const WtMask G = CnGroupMask(r);
                const WtShownCache *c = WtCacheGet(list);
                unsigned sum = 0;
                int i;
                for (i = 0; i < WtListN(list); ++i)
                    if ((G & c->E) >> i & 1u) sum += c->t[i];
                WtFormatShown((int)sum, b, sizeof b);
            } else if (r == CNR_ENEMY) {
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s", kCnEnemyName[g_cnEnemy]);
            } else if (r == CNR_DRARITY) {
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s", kCnRarPickWord[g_cnRarPick]);
            } else if (r == CNR_DCHANCE) {
                DtMenuTable(&t);
                CnFmtPct((int)t.num[g_cnEnemy][g_cnRarPick], 0, b, sizeof b);
            } else if (r == CNR_RITEM) {
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s", kCnItemName[g_cnRi]);
            } else if (r == CNR_RRARITY) {
                int g;
                DtMenuTable(&t);
                g = DtGetRar(&t, g_cnRi);
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s", kCnRarWord[(unsigned)g < WTD_N ? g : 0]);
            } else if (r == CNR_RSHARE) {  // v3.85 SH: the item's part of its rarity's chance (DtItemBasis; By Share / ClassTilt 0: of the whole); grey = 0
                int fl;
                DtMenuTable(&t);
                memset(s, 0, sizeof s);
                fl = WtSupplyShares(s);
                if (!(WtCacheGet(WT_SUPPLY)->E >> g_cnRi & 1u)) WtFormatShown(0, b, sizeof b);
                else CnFmtPct((int)(DtItemBasis(&t, g_cnRi, s, (fl & WTP_TILT) != 0) * 100000.0 + 0.5), 0, b, sizeof b);
            } else if (r == CNR_RGRAPH) {
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s", kCnStyleWord[(unsigned)g_cnStyleRa < GR_STYLES ? g_cnStyleRa : 0]);
            } else if (r == CNR_GRAPH) {
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s", kCnStyleWord[(unsigned)g_cnStyle < GR_STYLES ? g_cnStyle : 0]);
            } else if (r == CNR_PRESET) {
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s", CnPickName(CnPick()));  // v3.103.0 CH: + the own ones
            } else if (r == CNR_SAVEP) {
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s", kCnOwnWord[(unsigned)g_cnSave < OPS_N ? g_cnSave : 0]);
            } else if (r == CNR_ISITEM) {
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s", kCnItemName[g_cnIs]);
            } else if (r == CNR_ESITEM) {
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s", kCnEnemyName[g_cnEs]);
            } else if (r == CNR_ISSHARE || r == CNR_ESSHARE) {  // the weight row's own number
                WtFormatShown(WtShown(r == CNR_ISSHARE ? WT_ITEMS : WT_ENEMIES, r == CNR_ISSHARE ? g_cnIs : g_cnEs), b, sizeof b);
            } else if (r == CNR_ISGRAPH || r == CNR_ESGRAPH) {
                const int st = (int)(r == CNR_ISGRAPH ? g_cnStyleIt : g_cnStyleEn);
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s", kCnStyleWord[(unsigned)st < GR_STYLES ? st : 0]);
            } else if (r == CNR_FENEMY) {  // v3.82 FT: "Hummer (3 set)" (the count only for a short name: CnEnemyValueText)
                DtMenuTable(&t);
                CnEnemyValueText(kCnEnemyName[(unsigned)g_cnEnemy < WT_N_ENEMIES ? g_cnEnemy : 0], DtCellCount(&t, g_cnEnemy), b, sizeof b);
            } else if (r == CNR_FILTER) {
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s", kCnFilterWord[(unsigned)g_cnFilter < CNF_N ? g_cnFilter : 0]);
            } else if (r == CNR_TUNING) {
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s", kCnTuneWord[(unsigned)g_cnTuneVal < CNT_N ? g_cnTuneVal : 0]);
            } else if (r == CNR_ITEM) {  // v3.84 RM (item 5): the item's name alone (v3.81's " - Rare" suffix is gone)
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s", kCnItemName[(unsigned)g_cnItem < WT_N_ITEMS ? g_cnItem : 0]);
            } else if (r == CNR_CHANCE) {
                DtMenuTable(&t);
                if (t.cell[g_cnEnemy][g_cnItem] >= 0) {
                    CnFmtPct(t.cell[g_cnEnemy][g_cnItem], 1, b, sizeof b);
                } else {
                    double p[DT_CELLS];
                    const int fl = WtSupplyShares(s);
                    DtNominal(&t, 1.0f, g_cnEnemy, s, (fl & WTP_TILT) != 0, p);
                    CnFmtPct((int)(p[g_cnItem] * 100000.0 + 0.5) / CN_CELL_STEP * CN_CELL_STEP, 0, b, sizeof b);
                }
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            static LONG s_f;
            b[0] = 0;
            if (LogQuota(&s_f, 3)) LogAnomaly("chances", "a value text faulted (row %d)", r);
        }
        Encode(g_cnTxt[r], sizeof g_cnTxt[r], b);
        return g_cnTxt[r];
    }
    if (k == CN_WHY0) return g_cnTxtWhy[0] == 0x00 ? g_cnTxtWhy : V365_BLANK_TEXT;
    if (k == CN_WHY1) return g_cnTxtWhy1[0] == 0x00 ? g_cnTxtWhy1 : V365_BLANK_TEXT;
    if (k == CN_LINE0) return g_cnTxtLine[0] == 0x00 ? g_cnTxtLine : V365_BLANK_TEXT;
    if (k == CN_LINE1) return g_cnTxtPreset[0] == 0x00 ? g_cnTxtPreset : V365_BLANK_TEXT;
    return V365_BLANK_TEXT;
}

// v3.81 G2 (NOTES_A 6): every text a Chances value row can show, for valbox.inc (the page's arrow box is measured once with the widest of
// them: the arrows never move while a page is open). CnArgCandidate(arg, i) = candidate i of the row with arg CNR_*, NULL after the last
// (and NULL at i = 0 for a row with no value text). The number rows' widest text is the Fine Tune Chance's "100.00 % *" (a hand value).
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
    case CNR_ENEMY: case CNR_ESITEM: return i < WT_N_ENEMIES ? kCnEnemyName[i] : NULL;
    case CNR_ITEM: return i < WT_N_ITEMS ? kCnItemName[i] : NULL;  // v3.84 RM (item 5): the names alone
    case CNR_RITEM: case CNR_ISITEM: return i < WT_N_ITEMS ? kCnItemName[i] : NULL;
    case CNR_DRARITY: return i < CN_PICK_N ? kCnRarPickWord[i] : NULL;
    case CNR_RRARITY: return i < WTD_N ? kCnRarWord[i] : NULL;
    case CNR_GRAPH: case CNR_ISGRAPH: case CNR_ESGRAPH: case CNR_RGRAPH: return i < GR_STYLES ? kCnStyleWord[i] : NULL;
    case CNR_PRESET: return i < CN_PRESET_N ? kCnPresetName[i] : i < CN_PRESET_N + OPS_N ? kCnOwnWord[i - CN_PRESET_N] : i < CN_PRESET_N + 2 * OPS_N ? CnOwnName(i - CN_PRESET_N - OPS_N) : NULL;  // v3.103.0 CH: + the own five, and their names
    case CNR_SAVEP: return i < OPS_N ? kCnOwnWord[i] : NULL;
    case CNR_FILTER: return i < CNF_N ? kCnFilterWord[i] : NULL;  // v3.82 FT
    case CNR_TUNING: return i < CNT_N ? kCnTuneWord[i] : NULL;
    case CNR_FENEMY: {  // v3.82 FT: the 21 names, then "name (N set)" for every short name x every count 1 .. 34 (the digits differ in width: all are measured)
        static char s_e[64];
        int m, k, seen = 0;
        if (i < WT_N_ENEMIES) return kCnEnemyName[i];
        k = i - WT_N_ENEMIES;
        for (m = 0; m < WT_N_ENEMIES; ++m) {
            if (strlen(kCnEnemyName[m]) > CN_ENEMY_SET_NAME) continue;
            if (k < seen + DT_CELLS) {
                CnEnemyValueText(kCnEnemyName[m], k - seen + 1, s_e, sizeof s_e);
                return s_e;
            }
            seen += DT_CELLS;
        }
        return NULL;
    }
    case CNR_GHOST: case CNR_HEAL: case CNR_AMMO: case CNR_WEAPON: case CNR_RWEAPON: case CNR_DCHANCE: case CNR_CHANCE:
    case CNR_ISSHARE: case CNR_ESSHARE: case CNR_RSHARE:
        return i == 0 ? "100.00 % *" : NULL;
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

// ---------------------------------------------------------------- greys, lines, yellow
#define CN_WHY_NEVER_DIES (-1)
#define CN_WHY_NO_HOLDER (-2)  // v3.80 G2: "No item has this rarity."
#define CN_WHY_NOT_SET (-3)    // v3.81 G3: Fine Tune's Reset Item: "Not set by hand: nothing to reset."
#define CN_WHY_NO_PASS (-4)    // v3.82 FT: Fine Tune's Item with a filter that no item passes: "No item passes the filter."
#define CN_WHY_TUNE0 (-5)      // v3.82 FT: Tuning's value cannot act: CN_WHY_TUNE0 - CN_TUNE_* (-6 nothing copied, -7 same enemy, -8 no family)
static int g_cnResetArm = -1;  // v3.81 G3: the enemy a first Enter on Reset This Enemy armed (-1 none); lives 6 s while the cursor stays on the row
static DWORD g_cnResetTick;
static unsigned g_cnResetSeen;
// v3.80 G2: Chance (Enemy Drops) is grey when the picked rarity holds no item with a share above 0 (the stored shares, the stored allocation)
static int CnRarityEmpty(void)
{
    DtTable t;
    unsigned s[WT_N_MAX];
    memset(s, 0, sizeof s);
    WtSupplyShares(s);
    DtMenuTable(&t);
    return !CnRarHeld(&t, s, g_cnRarPick);
}
// v3.82 FT: the Item Filter's masks for the enemy shown, from the game's state (the pure part is chances_sim.h CnFilterMasks). 0 = faulted (no item passes)
static int CnFilterNow(WtMask *can, WtMask *hand)
{
    DtTable t;
    double p[DT_CELLS];
    unsigned s[WT_N_MAX];
    int why[WT_N_ITEMS], i, fl;
    *can = 0, *hand = 0;
    __try {
        DtMenuTable(&t);
        memset(s, 0, sizeof s);
        fl = WtSupplyShares(s);
        memset(p, 0, sizeof p);
        DtNominal(&t, 1.0f, g_cnEnemy, s, (fl & WTP_TILT) != 0, p);
        for (i = 0; i < WT_N_ITEMS; ++i) why[i] = WtGreyWhy(WT_SUPPLY, i);
        CnFilterMasks(&t, g_cnEnemy, why, p, can, hand);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *can = 0, *hand = 0;
        return 0;
    }
    return 1;
}
static void CnFilterFix(void)  // the filter or the enemy changed: the Item row moves on to the next item that passes (stays when none does)
{
    WtMask can, hand;
    if (g_cnFilter == CNF_ALL) return;
    CnFilterNow(&can, &hand);
    g_cnItem = CnFilterSettle(g_cnFilter, g_cnItem, can, hand);
}
static void CnFilterAfter(int op)  // v3.82 fix FT-01: after Reset Item / Reset This Enemy / a paste the item settles on one that passes (a Chance edit keeps it)
{
    WtMask can, hand;
    if (g_cnFilter == CNF_ALL) return;
    CnFilterNow(&can, &hand);
    g_cnItem = CnFilterAfterOp(op, g_cnFilter, g_cnItem, can, hand);
}
static int CnFilterNoPass(void)  // a filter is on and not one of the 34 items passes it for this enemy
{
    WtMask can, hand;
    if (g_cnFilter == CNF_ALL) return 0;
    CnFilterNow(&can, &hand);
    return CnFilterNext(g_cnFilter, g_cnItem, 1, can, hand) < 0;
}
static int CnTuneNow(void)  // the Tuning row's shown value against the clipboard and the enemy: CN_TUNE_* (0 = it can act)
{
    int fam[DT_ROWS_PAGE];
    return CnTuneWhy(g_cnTuneVal, g_cnClip.src, g_cnEnemy, DtFamilyRows(g_cnEnemy, fam));
}
static int CnRowGreyWhy(int arg)  // 0 = live; WTW_* (a weight reason), -1 = "Never dies.", -2 = "No item has this rarity."
{
    if (arg <= CNR_RWEAPON) {
        const int list = CnGroupList(arg);
        const int why = WtDepsWhy(list);
        if (why != WTW_NONE) return why;
        {   // no eligible member: the first member's own reason (the weight pages' grey)
            const WtShownCache *c = WtCacheGet(list);
            const WtMask G = CnGroupMask(arg);
            int i;
            if (G & c->E) return 0;
            for (i = 0; i < WtListN(list); ++i)
                if (G >> i & 1u) return c->why[i] ? c->why[i] : WTW_NO_ROOM;
        }
        return 0;
    }
    if (arg == CNR_ISSHARE) return WtGreyWhy(WT_ITEMS, g_cnIs);  // v3.78 CH378b: the weight row's own reasons
    if (arg == CNR_ESSHARE) return WtGreyWhy(WT_ENEMIES, g_cnEs);
    if (arg == CNR_RSHARE) return WtGreyWhy(WT_SUPPLY, g_cnRi);  // v3.80 G2: the Supply Weights row's reasons (Already yours, One Weapon game, ..)
    if (arg == CNR_DCHANCE) {
        if (g_cnEnemy == CN_WHITESTOOL) return CN_WHY_NEVER_DIES;
        if (CnRarityEmpty()) return CN_WHY_NO_HOLDER;
    }
    if (arg == CNR_ITEM && CnFilterNoPass()) return CN_WHY_NO_PASS;  // v3.82 FT
    if (arg == CNR_TUNING) {  // v3.82 FT: the row dims while its shown value cannot act (Left / Right still step it: CnStep)
        const int w = CnTuneNow();
        if (w) return CN_WHY_TUNE0 - w;
    }
    if (arg == CNR_FOLLOW) {  // v3.81 G3: Reset Item is grey while this item has no hand-set chance
        DtTable t;
        DtMenuTable(&t);
        if (t.cell[g_cnEnemy][g_cnItem] < 0) return CN_WHY_NOT_SET;
    }
    return 0;
}
static int CnRowGrey(int arg) { return CnRowGreyWhy(arg) != 0; }
static int CnStyleOfRow(int arg, int *grp)  // a Graph row's style (and which line table), -1 = not a Graph row
{
    if (arg == CNR_RGRAPH) return *grp = 3, (int)g_cnStyleRa;
    if (arg == CNR_GRAPH) return *grp = 0, (int)g_cnStyle;
    if (arg == CNR_ISGRAPH) return *grp = 1, (int)g_cnStyleIt;
    if (arg == CNR_ESGRAPH) return *grp = 2, (int)g_cnStyleEn;
    return -1;
}
static int CnShareWtArg(int arg)  // v3.78 CH378b: a Share row's weight row arg (wtrows.inc), -1 = not a Share row
{
    if (arg == CNR_ISSHARE) return WtArgOf(WT_ITEMS, g_cnIs);
    if (arg == CNR_ESSHARE) return WtArgOf(WT_ENEMIES, g_cnEs);
    if (arg == CNR_RSHARE) return WtArgOf(WT_SUPPLY, g_cnRi);  // v3.80 G2: [SupplyWeights] as the old Supply Weights rows
    return -1;
}
// v3.81 G1 (9): a grey Share row says why AND how to free it (the stock reasons name only the why); a reason that already says how is kept
static const char *CnWhyHow(int why)
{
    switch (why) {
    case WTW_ITEMS_OFF: return "Items is Off: switch it on.";
    case WTW_ENEMIES_OFF: return "Enemies is Off: switch it on.";
    case WTW_SUPPLY_OFF: return "Drop Rate Off: see Enemy Drops.";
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
static int CnRowDesc(int arg)
{
    const int why = CnRowGreyWhy(arg);
    const DWORD line = g_cnLine[arg] ? (DWORD)g_cnLine[arg] : V365_BLANK_ID;
    int grp = 0;
    const int st = CnStyleOfRow(arg, &grp);
    const int wa = CnShareWtArg(arg);
    const int rst = CnRstNotice();
    if (rst) return rst;
    if (arg == CNR_PRESET && g_cnTxtPreset[0] == 0x00 && (int)(g_cnPresetTick - GetTickCount()) > 0) return MSG_V73 + CN_LINE1;  // armed / a result
    if (wa >= 0 && wa == g_wh.refuseArg && GetTickCount() - g_wh.refuseTick < 1000) return MSG_V65 + V65_WHY0 + WTW_ONE_ON - 1;
    if (arg == CNR_PRESET && CnPickBad(CnPick())) {  // v3.103.0 CH
        Encode(g_cnTxtLine, sizeof g_cnTxtLine, "This file can't be read. See the log.");
        return MSG_V73 + CN_LINE0;
    }
#if V373_HAVE_PRESETS
    if (arg == CNR_SAVEP) {  // v3.103.0 CH: the armed confirm / a result, else what the slot holds
        if (g_cnSaveMsg[0] && (int)(g_cnSaveTick - GetTickCount()) > 0) {
            Encode(g_cnTxtLine, sizeof g_cnTxtLine, g_cnSaveMsg);
        } else {
            const OpsSlot *s = &g_ops[(unsigned)g_cnSave < OPS_N ? g_cnSave : 0];
            char b[96];
            OpsSlotLine(s->state, s->when.wYear, s->when.wMonth, s->when.wDay, s->when.wHour, s->when.wMinute, b, sizeof b);
            Encode(g_cnTxtLine, sizeof g_cnTxtLine, b);
        }
        return MSG_V73 + CN_LINE0;
    }
#endif
    if (!why && arg == CNR_RITEM) {  // v3.103.0 CH: where the item stands in its rarity: "Rare: 3 of 8."
        DtTable t;
        char b[96];
        b[0] = 0;
        __try {
            DtMenuTable(&t);
            CnRarWhereLine(&t, (unsigned)g_cnRi < WT_N_ITEMS ? g_cnRi : 0, kCnRarWord[CnRarGroup(&t, (unsigned)g_cnRi < WT_N_ITEMS ? g_cnRi : 0)], b, sizeof b);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            b[0] = 0;
        }
        if (!b[0]) return (int)line;
        Encode(g_cnTxtLine, sizeof g_cnTxtLine, b);
        return MSG_V73 + CN_LINE0;
    }
    if (!why && arg == CNR_RRARITY) {  // v3.84 RM (item 11): "Set Torch to Rare class." (the shown item and the shown rarity)
        DtTable t;
        char b[96];
        int g = 0;
        __try {
            DtMenuTable(&t);
            g = DtGetRar(&t, g_cnRi);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            g = -1;
        }
        if ((unsigned)g >= WTD_N) return (int)line;  // fails closed: the row's generic line
        CnRarityLine(kCnItemName[(unsigned)g_cnRi < WT_N_ITEMS ? g_cnRi : 0], kCnRarWord[g], b, sizeof b);
        Encode(g_cnTxtLine, sizeof g_cnTxtLine, b);
        return MSG_V73 + CN_LINE0;
    }
    if (!why && arg == CNR_RSHARE && g_cnShareAllLine) {  // an Any Kill item: its part of every drop; any other: its part of its rarity's drops
        DtTable t;
        DtMenuTable(&t);
        if (DtGetRar(&t, g_cnRi) == WTD_WEAPON) return g_cnShareAllLine;
        if (g_cnShareBandLine) return g_cnShareBandLine;
    }
    if (arg == CNR_TUNING && g_cnTuneMsg[0] && (int)(g_cnTuneMsgTick - GetTickCount()) > 0) {  // v3.82 FT: a result / the armed confirm
        Encode(g_cnTxtLine, sizeof g_cnTxtLine, g_cnTuneMsg);
        return MSG_V73 + CN_LINE0;
    }
    if (!why && arg == CNR_FENEMY) {  // v3.82 FT: how many items this enemy has set by hand (the value may not say: a long name)
        char b[96];
        DtTable t;
        int n = 0;
        __try {
            DtMenuTable(&t);
            n = DtCellCount(&t, g_cnEnemy);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            n = 0;
        }
        CnEnemyLine(n, b, sizeof b);
        Encode(g_cnTxtLine, sizeof g_cnTxtLine, b);
        return MSG_V73 + CN_LINE0;
    }
    if (!why && arg == CNR_FILTER && (unsigned)g_cnFilter < CNF_N && g_cnFilterLine[g_cnFilter]) return g_cnFilterLine[g_cnFilter];
    if (!why && arg == CNR_TUNING && (unsigned)g_cnTuneVal < CNT_N && g_cnTuneLine[g_cnTuneVal]) return g_cnTuneLine[g_cnTuneVal];
    if (!why && arg == CNR_RESET && g_cnResetArm == g_cnEnemy && (int)(g_cnResetTick - GetTickCount()) > 0) {  // v3.81 G3: the armed confirm
        char b[96];
        _snprintf_s(b, sizeof b, _TRUNCATE, "Press Enter again to reset %s.", kCnEnemyName[g_cnEnemy]);
        Encode(g_cnTxtLine, sizeof g_cnTxtLine, b);
        return MSG_V73 + CN_LINE0;
    }
    if (!why && (arg == CNR_ITEM || arg == CNR_CHANCE)) {  // v3.81 G3: the picked item's rarity / its chance per kill at the Drop Rate in use
        char b[96];
        DtTable t;
        int why2 = 0;
        __try {
            DtMenuTable(&t);
            if (arg == CNR_ITEM) {
                const int g = DtGetRar(&t, g_cnItem);
                why2 = WtGreyWhy(WT_SUPPLY, g_cnItem);  // an item that cannot drop now: the reason (the row stays live: you may still set it)
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s: %s.", kCnItemName[g_cnItem], kCnRarWord[(unsigned)g < WTD_N ? g : 0]);
            } else {
                double p[DT_CELLS];
                unsigned s[WT_N_MAX];
                const int fl = (memset(s, 0, sizeof s), WtSupplyShares(s));
                DtNominal(&t, CnDropMult(), g_cnEnemy, s, (fl & WTP_TILT) != 0, p);
                CnChanceLine(p[g_cnItem] * 100.0, CnDropMult(), t.cell[g_cnEnemy][g_cnItem] >= 0, b, sizeof b);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            b[0] = 0;
            why2 = 0;
        }
        if (b[0]) {
            if (why2 > 0 && why2 < WTW_N) {
                const char *w = CnWhyHow(why2);
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s: %s", kCnItemName[g_cnItem], w);
            }
            Encode(g_cnTxtLine, sizeof g_cnTxtLine, b);
            return MSG_V73 + CN_LINE0;
        }
    }
    if (!why) return st >= 0 && st < GR_STYLES && g_cnStyleLine[grp][st] ? g_cnStyleLine[grp][st] : (int)line;
    if (why == CN_WHY_NOT_SET) return LkGrey65("Not set by hand: nothing to reset.", line, V365_BLANK_ID);
    if (why == CN_WHY_NO_PASS) return LkGrey65("No item passes the filter.", line, V365_BLANK_ID);  // v3.82 FT
    if (why == CN_WHY_TUNE0 - CN_TUNE_NO_CLIP) return LkGrey65("Nothing copied yet.", g_cnTuneLine[g_cnTuneVal] ? (DWORD)g_cnTuneLine[g_cnTuneVal] : line, V365_BLANK_ID);
    if (why == CN_WHY_TUNE0 - CN_TUNE_SAME) return LkGrey65("Same enemy: nothing to paste.", g_cnTuneLine[g_cnTuneVal] ? (DWORD)g_cnTuneLine[g_cnTuneVal] : line, V365_BLANK_ID);
    if (why == CN_WHY_TUNE0 - CN_TUNE_NO_FAMILY) return LkGrey65("No family.", g_cnTuneLine[g_cnTuneVal] ? (DWORD)g_cnTuneLine[g_cnTuneVal] : line, V365_BLANK_ID);
    if (why == CN_WHY_NO_HOLDER) return LkGrey65(OLW_DROPS_CHANCE_GREY, line, MSG_V73 + CN_WHY1);
    if (why < 0) return LkGrey65(OLW_DROPS_COMMON_GREY, line, MSG_V73 + CN_WHY0);
    return LkGrey65(CnWhyHow(why), line, MSG_V65 + WtWhyTextOffset(why));  // v3.105.0 EILEEN WPN
}
static int CnFineDesc(void)  // Enemy Drops' Fine Tune folder: how many items this enemy has set by hand
{
    DtTable t;
    int n = 0;
    char b[96];
    __try {
        DtMenuTable(&t);
        n = DtCellCount(&t, g_cnEnemy);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        n = 0;
    }
    if (n <= 0) return Ol4Add(OLW_DROPS_FINE_TUNE_D);
    _snprintf_s(b, sizeof b, _TRUNCATE, "%d set by hand. Press to edit this enemy's items.", n);
    Encode(g_cnTxtLine, sizeof g_cnTxtLine, b);
    return MSG_V73 + CN_LINE0;
}
static int __cdecl CnDsFine(void) { return CnFineDesc(); }  // the folder row's line thunk
static int CnRowYellow(int arg)  // RowChangedDraw: the number against the Options-open snapshot
{
    int i;
    if (!g_snapOn) return 0;
    if (arg <= CNR_RWEAPON) {
        const int list = CnGroupList(arg);
        const WtMask G = CnGroupMask(arg);
        for (i = 0; i < WtListN(list); ++i)
            if ((G >> i & 1u) && WtRowChanged(list, i)) return 1;
        return 0;
    }
    if (arg == CNR_DCHANCE) return g_dtT.num[g_cnEnemy][g_cnRarPick] != g_dtSnap.num[g_cnEnemy][g_cnRarPick];
    if (arg == CNR_RRARITY) return g_dtT.rar[g_cnRi] != g_dtSnap.rar[g_cnRi];  // v3.80 G2: the allocation is part of the snapshot (DtTable.rar)
    if (arg == CNR_RSHARE) return WtRowChanged(WT_SUPPLY, g_cnRi);
    if (arg == CNR_CHANCE) return g_dtT.cell[g_cnEnemy][g_cnItem] != g_dtSnap.cell[g_cnEnemy][g_cnItem];
    if (arg == CNR_FENEMY)  // v3.82 FT: this enemy's numbers or hand-set chances differ from the Options-open snapshot (a paste included)
        return memcmp(g_dtT.num[g_cnEnemy], g_dtSnap.num[g_cnEnemy], sizeof g_dtT.num[g_cnEnemy]) ||
               memcmp(g_dtT.cell[g_cnEnemy], g_dtSnap.cell[g_cnEnemy], sizeof g_dtT.cell[g_cnEnemy]);
    if (arg == CNR_ISSHARE) return WtRowChanged(WT_ITEMS, g_cnIs);  // v3.78 CH378b: against the weight lists' own snapshot
    if (arg == CNR_ESSHARE) return WtRowChanged(WT_ENEMIES, g_cnEs);
    return 0;
}

// ---------------------------------------------------------------- the input
static void CnBuzz(void) { ((Fn1)0x56CC40)(0x9C44); }
static void CnClick(void) { ((Fn1)0x56CC40)(0x9C43); }
static void CnStyleWrite(int arg)
{
    int grp = 0;
    const int st = CnStyleOfRow(arg, &grp);
    if (st >= 0 && st < GR_STYLES) RzWrite(grp == 0 ? "GraphDrops" : grp == 1 ? "GraphItems" : grp == 2 ? "GraphEnemies" : "GraphRarity", CnIniStyleWord(st));  // v3.84 RM: the bar chart is stored as Strips
}
// Reset This Page: the list back to its defaults (the weight store's own edit bookkeeping: written ~0.5 s later, yellow against the
// Options-open snapshot, the exit question and "No" cover it)
static void CnResetList(int list)
{
    const unsigned *def = WtDefaults(list);
    const int n = WtListN(list);
    if (!def || n <= 0) return;
    GpLock();
    memcpy(g_wtS[list], def, sizeof(unsigned) * (size_t)n);
    g_wtRefList = -1, g_wtRefI = -1;
    InterlockedIncrement(&g_wtSerial[list]);
    g_wtDirty[list] = 1;
    g_wtDue[list] = GetTickCount() + WT_SETTLE_MS;
    g_wtUser[list] = 1;
    ++g_wtEdits[list];
    GpUnlock();
}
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
    g_cnRarPend.on = 0;
    if (r > 0) {  // v3.81 G1: how many of the lines the table showed it changed
        if (g_cnAfterDiff.nChanged > 0) _snprintf_s(b, sizeof b, _TRUNCATE, "%s loaded: %d settings changed.", name, g_cnAfterDiff.nChanged);
        else _snprintf_s(b, sizeof b, _TRUNCATE, "%s loaded: nothing changed.", name);
    }
    else _snprintf_s(b, sizeof b, _TRUNCATE, "%s could not be loaded. See the log.", name);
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
    } else {
        _snprintf_s(b, sizeof b, _TRUNCATE, "Not saved: nothing changed. See the log.");
        CnBuzz();
    }
    CnSaveSay(b, 5000);
#endif
}
// one step of a value row: dir -1 / +1, pts = the hold's steps in the row's own unit (HrFrame). 1 = moved, 0 = refused (grey / the end)
static int CnStep(int arg, int dir, int pts)
{
    int cur, nv, got, row = g_cnEnemy;
    DtTable t;
    if (arg != CNR_TUNING && CnRowGrey(arg)) return 0;  // (Tuning dims while its value cannot act, but Left / Right still step it)
    if (arg <= CNR_RWEAPON) {  // a share: 0.5 % of its list (the hold's faster phases: 2.5 %)
        const int list = CnGroupList(arg);
        const WtMask E = WtCacheGet(list)->E;
        const int n = WtListN(list);
        int r;
        GpLock();
        r = CnGroupStepFit(g_wtS[list], list, n, E, CnGroupMask(arg), CnShareBp(dir, pts), DtShareStepFits, g_wtTilt == 1);  // v3.85 fix 1: the 100 % clamp (refused = 0: buzzes)
        if (r == WTE_MOVED) {
            InterlockedIncrement(&g_wtSerial[list]);
            g_wtDirty[list] = 1;
            g_wtDue[list] = GetTickCount() + WT_SETTLE_MS;
            g_wtUser[list] = 1;
            ++g_wtEdits[list];
        }
        GpUnlock();
        return r == WTE_MOVED;
    }
    switch (arg) {
    case CNR_ENEMY:
        g_cnEnemy = CnWrap(g_cnEnemy, dir, WT_N_ENEMIES);
        return 1;
    case CNR_ITEM:
        if (g_cnFilter != CNF_ALL) {  // v3.82 FT: the next item that passes (wraps; none = refused, the caller buzzes)
            WtMask can, hand;
            int nx;
            CnFilterNow(&can, &hand);
            nx = CnFilterNext(g_cnFilter, g_cnItem, dir, can, hand);
            if (nx < 0) return 0;
            g_cnItem = nx;
            return 1;
        }
        g_cnItem = CnWrap(g_cnItem, dir, WT_N_ITEMS);
        return 1;
    case CNR_FENEMY:  // v3.82 FT: the same enemy as Enemy Drops'; the Item row moves on when the new enemy fails the filter
        g_cnEnemy = CnWrap(g_cnEnemy, dir, WT_N_ENEMIES);
        g_cnFtEnemy = g_cnEnemy;
        g_cnTuneArm = 0, g_cnTuneMsgTick = 0;
        CnFilterFix();
        return 1;
    case CNR_FILTER:
        g_cnFilter = CnWrap(g_cnFilter, dir, CNF_N);
        CnFilterFix();
        return 1;
    case CNR_TUNING:  // the value only: Enter acts (CnTuneEnter)
        g_cnTuneVal = CnWrap(g_cnTuneVal, dir, CNT_N);
        g_cnTuneArm = 0, g_cnTuneMsgTick = 0;  // another value: the confirm and its message are gone
        return 1;
    case CNR_GRAPH:
        InterlockedExchange(&g_cnStyle, CnWrap((int)g_cnStyle, dir, GR_STYLES));
        CnStyleWrite(arg);
        return 1;
    case CNR_ISGRAPH:  // v3.78 CH378b
        InterlockedExchange(&g_cnStyleIt, CnWrap((int)g_cnStyleIt, dir, GR_STYLES));
        CnStyleWrite(arg);
        return 1;
    case CNR_ESGRAPH:
        InterlockedExchange(&g_cnStyleEn, CnWrap((int)g_cnStyleEn, dir, GR_STYLES));
        CnStyleWrite(arg);
        return 1;
    case CNR_ISITEM:
        g_cnIs = CnWrap(g_cnIs, dir, WT_N_ITEMS);
        return 1;
    case CNR_DRARITY:  // v3.80 G2: the picker wraps over the five rarities
        g_cnRarPick = CnWrap(g_cnRarPick, dir, CN_PICK_N);
        return 1;
    case CNR_RITEM:
        DtMenuTable(&t);
        g_cnRi = CnRarStep(&t, g_cnRi, dir, &g_cnRarPend);  // v3.103.0 CH: rarity by rarity (was the list order)
        return 1;
    case CNR_RGRAPH:
        InterlockedExchange(&g_cnStyleRa, CnWrap((int)g_cnStyleRa, dir, GR_STYLES));
        CnStyleWrite(arg);
        return 1;
    case CNR_RRARITY:  // the item's rarity: one of the five (a weapon also By Share), wrapping; the stored allocation changes (DtTable.rar)
        DtMenuTable(&t);
        cur = DtGetRar(&t, g_cnRi);
        nv = CnRarNext(cur, g_cnRi, dir);
        got = DtEditRar(g_cnRi, nv);
        if (got >= 0 && got != cur) CnRarNote(&g_cnRarPend, g_cnRi, cur, got);  // v3.103.0 CH
        return got >= 0 && got != cur;
    case CNR_ESITEM:
        g_cnEs = CnWrap(g_cnEs, dir, WT_N_ENEMIES);
        return 1;
    case CNR_PRESET:
#if V373_HAVE_PRESETS
        g_cnPreset = OpsListStep(CnPick(), dir, CN_PRESET_N, OpsMask());  // v3.103.0 CH: + the own ones that exist
#else
        g_cnPreset = CnWrap(CnPresetIdx(g_cnPreset), dir, CN_PRESET_N);
#endif
        g_cnPresetArm = -1, g_cnPresetTick = 0;  // another name: the confirm and its message are gone
        g_cnAfter = -1;                           // v3.80 G3: and the table compares again
        Encode(g_cnTxtPreset, sizeof g_cnTxtPreset, "");
        return 1;
    case CNR_SAVEP:  // v3.103.0 CH: the slot only: Enter saves (CnSaveEnter)
        g_cnSave = CnWrap(g_cnSave, dir, OPS_N);
        g_cnSaveArm = -1, g_cnSaveMsg[0] = 0;
        return 1;
    case CNR_DCHANCE:  // v3.80 G2: the picked rarity's number (Enemy Drops' five)
        DtMenuTable(&t);
        cur = (int)t.num[row][g_cnRarPick];
        nv = CnStepSigned(cur, dir, pts, CN_NUM_STEP);  // v3.79 R1: pts is signed (Left < 0)
        if (nv == cur) return 0;
        got = DtEditNum(row, g_cnRarPick, nv);  // the stored value comes back: the edit stops where the total would pass 100 %
        return got >= 0 && got != cur;
    case CNR_CHANCE: {
        unsigned s[WT_N_MAX];
        DtMenuTable(&t);
        cur = t.cell[row][g_cnItem];
        if (cur < 0) {  // no cell yet: the automatic chance (Normal, every item eligible), rounded to the step, is the start
            double p[DT_CELLS];
            const int fl = WtSupplyShares(s);
            DtNominal(&t, 1.0f, row, s, (fl & WTP_TILT) != 0, p);
            cur = (int)(p[g_cnItem] * 100000.0 + 0.5) / CN_CELL_STEP * CN_CELL_STEP;
        }
        nv = CnStepSigned(cur, dir, pts, CN_CELL_STEP);  // v3.79 R1
        if (nv == cur && t.cell[row][g_cnItem] >= 0) return 0;
        got = DtEditCell(row, g_cnItem, nv);
        return got >= 0 && got != t.cell[row][g_cnItem];
    }
    }
    return 0;
}
// v3.82 FT: Tuning's Enter. Copy keeps the shown enemy's numbers and cells; Paste Here / Paste to Family put them on this enemy / its family
// through DtEditPaste (ONE locked edit: yellow marks, the exit question and "No" work as for hand edits). A paste that would overwrite
// hand-set chances (here) or reaches the family asks twice (the Preset row's confirm: 6 s, only while the cursor stays on the row).
static void CnTuneSay(const char *t, DWORD ms)
{
    _snprintf_s(g_cnTuneMsg, sizeof g_cnTuneMsg, _TRUNCATE, "%s", t);
    g_cnTuneMsgTick = GetTickCount() + ms;
}
static void CnTuneEnter(void)
{
    DtTable t;
    int fam[DT_ROWS_PAGE], nf, why, loses = 0, changed, clamped = 0, key;
    char b[96];
    const int v = g_cnTuneVal, e = g_cnEnemy;
    __try {
        DtMenuTable(&t);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        CnBuzz();
        return;
    }
    nf = DtFamilyRows(e, fam);
    if (v == CNT_COPY) {
        DtClipTake(&g_cnClip, &t, e);
        g_cnTuneArm = 0;
        _snprintf_s(b, sizeof b, _TRUNCATE, "Copied %s's tuning.", kCnEnemyName[e]);
        CnTuneSay(b, 5000);
        CnClick();
        if (LogQuota(&g_cnQ, 40)) LogV("chances: Tuning: copied %s (%d hand-set)", kCnEnemyName[e], DtCellCount(&t, e));
        return;
    }
    why = CnTuneWhy(v, g_cnClip.src, e, nf);
    if (why) {  // nothing copied / the same enemy / no family: the buzzer
        CnBuzz();
        return;
    }
    if (v == CNT_PASTE) loses = DtPasteLoses(&t, e, &g_cnClip);
    key = CnTuneKey(e, v);
    if (CnTuneNeedsConfirm(v, loses) && !(g_cnTuneArm == key && CnPresetEnterAct(g_cnTuneArm, key, (int)(g_cnTuneTick - GetTickCount())))) {  // the first Enter: arm
        g_cnTuneArm = key;
        g_cnTuneTick = GetTickCount() + CN_RESET_ARM_MS;
        if (v == CNT_FAMILY) _snprintf_s(b, sizeof b, _TRUNCATE, "Enter again: paste to the %d %s enemies.", nf, kCnClassWord[kDtRowClass[e]]);
        else _snprintf_s(b, sizeof b, _TRUNCATE, loses == 1 ? "Enter again: replaces %d hand-set chance." : "Enter again: replaces %d hand-set chances.", loses);  // v3.95.0 TEXTS: two whole patterns (was chance%s)
        CnTuneSay(b, CN_RESET_ARM_MS);
        CnClick();
        return;
    }
    g_cnTuneArm = 0;
    if (v == CNT_PASTE) {
        const int one[1] = { e };
        changed = DtEditPaste(&g_cnClip, one, 1, &clamped);
    } else {
        changed = DtEditPaste(&g_cnClip, fam, nf, &clamped);
    }
    if (!changed) _snprintf_s(b, sizeof b, _TRUNCATE, "Nothing changed: already the same.");
    else if (v == CNT_PASTE) _snprintf_s(b, sizeof b, _TRUNCATE, clamped ? "Pasted on %s; %d trimmed." : "Pasted on %s.", kCnEnemyName[e], clamped);
    else _snprintf_s(b, sizeof b, _TRUNCATE, clamped ? "Pasted on %d %s enemies; %d trimmed." : "Pasted on %d %s enemies.", nf, kCnClassWord[kDtRowClass[e]], clamped);
    CnTuneSay(b, 5000);
    if (changed) CnClick();
    else CnBuzz();
    if (LogQuota(&g_cnQ, 40)) LogV("chances: Tuning: pasted %s's tuning on %s: %d row(s) changed, %d value(s) trimmed", (unsigned)g_cnClip.src < WT_N_ENEMIES ? kCnEnemyName[g_cnClip.src] : "?", v == CNT_PASTE ? kCnEnemyName[e] : "its family", changed, clamped);
}
static void CnLeave(void)  // the cursor left the row / Options opened again: forget the hold; the graph goes off
{
    g_cnh.arg = -1, g_cnh.hr.stop = 0;
    HrReset(&g_cnh.hr);
    GraphOff();  // v3.79 R2: always (Options closing or opening: no graph, whatever g_cnGraphOn says)
    g_cnGraphOn = 0;
    memset(&g_cnSig, 0, sizeof g_cnSig);
    g_cnSig.lp = -1;
    g_cnPresetArm = -1, g_cnPresetTick = 0;  // v3.78 CH378b: a new Options opening: no waiting confirm
    g_cnResetArm = -1;                       // v3.81 G3: nor Reset This Enemy's
    g_cnTuneArm = 0, g_cnTuneMsgTick = 0;    // v3.82 FT: nor a paste's (the clipboard and the filter stay until the game exits)
    g_cnSaveArm = -1, g_cnSaveMsg[0] = 0, g_cnRarPend.on = 0;  // v3.103.0 CH
    g_cnOwnLp = -1;                            // (the own presets are read again when the page opens)
    g_cnAfter = -1;                           // v3.80 G3: the page was left: the table is the comparison again
    memset(&g_cnTSig, 0, sizeof g_cnTSig);
}
// v3.83 RZ (R1): the hold clock's row step and apply (holdrep_sim.h HrFrame)
typedef struct { int arg, held, byMouse, pts, dir; } CnApplyCtx;
static int CnStepMilli(int arg) { return arg <= CNR_RWEAPON ? CN_SHARE_BP * 10 : arg == CNR_DCHANCE ? CN_NUM_STEP : CN_CELL_STEP; }  // thousandths of a percent
static int CnApplyHold(void *ctx, int steps)
{
    CnApplyCtx *c = (CnApplyCtx *)ctx;
    int pts = steps;
    if (!c->held && (c->arg == CNR_CHANCE || c->arg == CNR_DCHANCE)) pts *= WtPressTenths(WtHeldOk(), c->byMouse);  // a tap on a number row without 0x5542A0 (no hold exists then): the old 10 ticks
    c->pts = pts;
    return CnStep(c->arg, steps < 0 ? -1 : 1, pts);
}
// v3.103.0 F1: the confirms (Preset, Save Preset, Tuning, Reset This Enemy) live while the cursor stays on their row. The page input 0x525AA0 calls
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
    if (arg != CNR_TUNING) {  // v3.82 FT: another row has the cursor: the paste's confirm and its message are gone
        g_cnTuneArm = 0, g_cnTuneMsgTick = 0;
    } else {  // (the cursor was elsewhere a while: the same gap rule as the Preset row)
        if (g_cnTuneArm && CnPresetArmFrame(g_cnTuneArm, now, g_cnTuneSeen) < 0) g_cnTuneArm = 0, g_cnTuneMsgTick = 0;
        g_cnTuneSeen = now;
    }
    if (arg != CNR_SAVEP) {  // v3.103.0 CH: the same rules for Save Preset's confirm
        g_cnSaveArm = -1, g_cnSaveMsg[0] = 0;
    } else {
        if (g_cnSaveArm >= 0 && CnPresetArmFrame(g_cnSaveArm, now, g_cnSaveSeen) < 0) g_cnSaveArm = -1, g_cnSaveMsg[0] = 0;
        g_cnSaveSeen = now;
    }
    if (arg != CNR_RESET) g_cnResetArm = -1;  // v3.81 G3: another row has the cursor: the confirm is gone
    else if (g_cnResetArm >= 0 && CnPresetArmFrame(g_cnResetArm, now, g_cnResetSeen) < 0) g_cnResetArm = -1;  // (the cursor was elsewhere a while)
    if (arg == CNR_RESET) g_cnResetSeen = now;
}
static int CnRowInput(int arg)  // the cursor row's input (0x525AA0: not every frame, see CnArmsFrame)
{
    int press, held, byMouse = 0;
    const unsigned now = WtNowMs();
    CnArmsFrame(arg, now);
    if (CnShareWtArg(arg) >= 0) return WtRowInput(CnShareWtArg(arg));  // v3.78 CH378b: the weight row's own edit (hold, grey, settle)
    if (arg == CNR_ISRESET || arg == CNR_ESRESET || arg == CNR_RRESET) {  // v3.78 CH378b: Reset This Page: Enter or a click
        const int list = arg == CNR_ISRESET ? WT_ITEMS : arg == CNR_ESRESET ? WT_ENEMIES : WT_SUPPLY;
        if (!FcClickOk()) return 0;
        if (arg == CNR_RRESET) DtEditResetRar();  // v3.80 G2: Item Rarity: the default allocation (the shares just below) ..
        CnResetList(list);                        // .. and the default shares
        g_cnRarPend.on = 0;  // v3.103.0 CH
        CnClick();
        if (LogQuota(&g_cnQ, 40)) LogV("chances: Reset This Page: %s back to its defaults", list == WT_ITEMS ? "Item Spawns" : list == WT_ENEMIES ? "Enemy Spawns" : "Item Rarity");
        return 0;
    }
    if (arg == CNR_FOLLOW || arg == CNR_RESET) {  // actions: Enter or a click
        if (!FcClickOk()) return 0;
        if (arg == CNR_FOLLOW) {  // v3.81 G3: Reset Item: only a hand-set chance can be reset (grey otherwise: the buzzer)
            if (CnRowGrey(arg)) {
                CnBuzz();
                return 0;
            }
            DtEditClearCell(g_cnEnemy, g_cnItem);
        } else if (g_cnResetArm == g_cnEnemy && (int)(g_cnResetTick - GetTickCount()) > 0) {  // the second Enter within 6 s: reset
            g_cnResetArm = -1;
            DtEditResetRow(g_cnEnemy);
        } else {  // the first Enter: arm (the line says "Press Enter again to reset <Enemy>.")
            g_cnResetArm = g_cnEnemy, g_cnResetTick = GetTickCount() + CN_RESET_ARM_MS;
            CnClick();
            return 0;
        }
        CnClick();
        if (LogQuota(&g_cnQ, 40)) LogV("chances: %s: %s%s%s", arg == CNR_FOLLOW ? "Reset Item" : "Reset This Enemy", kCnEnemyName[g_cnEnemy],
                                       arg == CNR_FOLLOW ? " / " : "", arg == CNR_FOLLOW ? kCnItemName[g_cnItem] : "");
        return 0;
    }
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
    if (arg == CNR_TUNING && FcComboOk()) {  // v3.82 FT: Enter (or a click on the label)
        CnTuneEnter();
        return 0;
    }
    if (arg == CNR_ENEMY || arg == CNR_FENEMY || arg == CNR_FILTER || arg == CNR_TUNING || arg == CNR_ITEM || arg == CNR_GRAPH || arg == CNR_PRESET || arg == CNR_SAVEP || arg == CNR_ISITEM || arg == CNR_ESITEM ||
        arg == CNR_ISGRAPH || arg == CNR_ESGRAPH || arg == CNR_DRARITY || arg == CNR_RITEM || arg == CNR_RRARITY ||
        arg == CNR_RGRAPH) {  // pickers: a press, no repeat
        if (!press) return 0;
        if (CnStep(arg, press, 1)) CnClick();
        else CnBuzz();  // v3.82 FT: a refused step (no item passes the filter) buzzes like the other refused actions
        return 0;
    }
    if (CnRowGrey(arg)) {  // grey: the buzzer once per press
        if (!(held ? held : press)) return 0;
        if (press) CnBuzz();
        g_cnh.hr.stop = held, g_cnh.hr.stopMs = now;
        HrReset(&g_cnh.hr);
        return 0;
    }
    // v3.83 RZ (R1): one clock for every value row (holdrep_sim.h), in the row's own step: a share 0.5 %, an Enemy Drops number
    // 0.05 %, a Fine Tune cell 0.01 %; the cap (1 % a call) is applied to the final count; a refused step is retried as one step
    {
        CnApplyCtx c;
        int r;
        c.arg = arg, c.held = held, c.byMouse = byMouse, c.pts = 0, c.dir = held ? held : press;
        r = HrFrame(&g_cnh.hr, held, press, now, CnStepMilli(arg), CnApplyHold, &c);
        if (r == HR_MOVED) {
            if (now - g_cnh.soundMs >= 60) {
                CnClick();
                g_cnh.soundMs = now;
            }
            if (LogQuota(&g_cnQ, 60)) LogV("chances: row %d (%s%s%s): %+d step(s)%s", arg, g_cnEnemy < WT_N_ENEMIES ? kCnEnemyName[g_cnEnemy] : "?",
                                           arg == CNR_CHANCE ? " / " : "", arg == CNR_CHANCE ? kCnItemName[g_cnItem] : "", c.dir * CnTicks(c.pts), held ? " (held)" : "");
        } else if (r == HR_ENDED) {
            CnBuzz();  // the end of the range (or the 100 % clamp), even as one step: once, then the repeat waits until the key is let go or reversed
            if (LogQuota(&g_cnQRefuse, 40)) LogV("chances: row %d at its end", arg);
        }
    }
    return 0;
}

// ---------------------------------------------------------------- the graph (once a frame, row 0 of the page shown)
static void CnFrame(int lp)
{
    CnSig now;
    static GrIn gi;
    static char title[96];
    DtTable t;
    unsigned s[WT_N_MAX];
    int fl, n;
    float y;
    CnOwnFrame(lp);  // v3.103.0 CH
    if (g_olOn && lp == g_lpage) {  // v3.103.0 F1 / F2: each frame of the page shown
        int op, orow, arg = -1;
        if (OlRowAt(lp, ActiveCursor(), &op, &orow, &arg) != OLK_CHANCE) arg = -1;
        CnArmsFrame(arg, WtNowMs());
        WtFlush(0);  // an edit is written 500 ms after its last step (before: only with the next input or when the page was left)
    }
    if (lp != LP_CHANCES) g_cnAfter = -1;  // v3.80 G3: the page was left: the table is the comparison again
    if (g_olOn && (lp == LP_ITEMSP || lp == LP_ENEMYSP)) {  // v3.78 CH378b: the list's shares (GraphSet compares: only a change rebuilds)
        static GrIn sg;
        static char stitle[2][16];
        const int list = lp == LP_ITEMSP ? WT_ITEMS : WT_ENEMIES, pick = lp == LP_ITEMSP ? g_cnIs : g_cnEs;
        int st = (int)(lp == LP_ITEMSP ? g_cnStyleIt : g_cnStyleEn);
        const WtShownCache *c;
        n = g_lpCount[lp];
        y = (float)(96 + 22 * (n > 0 ? n - 1 : 0) + 24 + 4);
        if ((unsigned)st >= GR_STYLES) st = GR_PIE;
        c = WtCacheGet(list);
        _snprintf_s(stitle[list == WT_ENEMIES], sizeof stitle[0], _TRUNCATE, "%s", list == WT_ENEMIES ? "Enemy Spawns" : "Item Spawns");
        CnFillSpawnGraph(&sg, list, c->t, c->E, pick, st, CN_GRAPH_X, y, CN_GRAPH_W, (lp == LP_ENEMYSP ? CN_GRAPH_BOTTOM_ES : CN_GRAPH_BOTTOM) - y, stitle[list == WT_ENEMIES]);  // v3.81 G1: Enemy Spawns leaves two description lines
        GraphSet(&sg, lp);
        g_cnGraphOn = 1;
        g_cnSig.lp = -1;
        return;
    }
    if (g_olOn && lp == LP_RARITY) {  // v3.80 G2: Item Rarity: every item coloured by its rarity (the stored allocation), the picked one marked
        static GrIn rg;
        static char rtitle[40];
        now.lp = lp, now.enemy = -1, now.item = g_cnRi, now.style = (int)g_cnStyleRa, now.rate = g_gp[GP_DROP];
        now.dt = g_dtSerial, now.wt = g_wtSerial[WT_SUPPLY];
        if (g_cnGraphOn && !memcmp(&now, &g_cnSig, sizeof now)) return;
        n = g_lpCount[lp];
        y = (float)(96 + 22 * (n > 0 ? n - 1 : 0) + 24 + 4);
        DtMenuTable(&t);
        memset(s, 0, sizeof s);
        fl = WtSupplyShares(s);
        // v3.85 SH: + the eligibility mask (owned / never-drop items show as not dropping)
        CnFillRarityGraphE(&rg, &t, s, (fl & WTP_TILT) != 0, WtCacheGet(WT_SUPPLY)->E, g_cnRi, (unsigned)g_cnStyleRa < GR_STYLES ? (int)g_cnStyleRa : GR_PIE, CN_GRAPH_X, y,
                          CN_GRAPH_W, CN_GRAPH_BOTTOM - y, rtitle, sizeof rtitle, CnDropMult());
        CnRarityGraphOrder(&rg, &t);  // v3.103.0 CH: the Item row's order
        rg.pal = GR_PAL_RARITY;  // v3.85 COL: the rarity colours
        rg.pair = 1;  // v3.83 DS (R3): Pie = the pie + the drops-only pie (graph_sim.h GrPie2; other styles ignore it)
        GraphSet(&rg, lp);
        g_cnGraphOn = 1;
        g_cnSig = now;
        return;
    }
    if (g_olOn && lp == LP_CHANCES) {  // v3.80 G3: the preset overview below the six rows
        CnTSig ts;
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
        if (own >= 0) g_cnTblIn.head[1] = kCnOwnHead[own];  // (up is this call's: the title holds its own copy)
        else g_cnTblIn.head[1] = kCnPresetUpper[idx];
        if (CnPickBad(idx)) {  // nothing to compare with
            int i;
            for (i = 0; i < CNP_N; ++i) g_cnTblIn.cellB[i] = "-";
            _snprintf_s(g_cnTblTitle, sizeof g_cnTblTitle, _TRUNCATE, "%s CANNOT BE READ", up);
        }
        GraphSet(&g_cnTblIn, lp);
        g_cnGraphOn = 1;
        g_cnSig.lp = -1;
        g_cnTSig = ts;
        return;
    }
    if (g_olOn && lp == LP_FINETUNE && g_cnFtEnemy != g_cnEnemy) {  // v3.82 FT: Enemy Drops may have changed the enemy: the Item row settles for the filter
        g_cnFtEnemy = g_cnEnemy;
        CnFilterFix();
    }
    if (!g_olOn || (lp != LP_DROPS && lp != LP_FINETUNE)) {
        if (g_cnGraphOn) GraphOff();
        g_cnGraphOn = 0;
        g_cnSig.lp = -1;
        return;
    }
    now.lp = lp, now.enemy = g_cnEnemy, now.item = lp == LP_FINETUNE ? g_cnItem : -1, now.style = (int)g_cnStyle, now.rate = g_gp[GP_DROP];
    now.dt = g_dtSerial, now.wt = g_wtSerial[WT_SUPPLY];
    if (g_cnGraphOn && !memcmp(&now, &g_cnSig, sizeof now)) return;
    n = g_lpCount[lp];
    y = (float)(96 + 22 * (n > 0 ? n - 1 : 0) + 24 + 4);
    DtMenuTable(&t);
    memset(s, 0, sizeof s);
    fl = WtSupplyShares(s);
    CnFillGraphE(&gi, &t, g_cnEnemy, now.item, (unsigned)g_cnStyle < GR_STYLES ? (int)g_cnStyle : GR_PIE, s, (fl & WTP_TILT) != 0, WtCacheGet(WT_SUPPLY)->E, CN_GRAPH_X, y,
                 CN_GRAPH_W, CN_GRAPH_BOTTOM - y, title, sizeof title, CnDropMult());  // v3.85 CAL2: the same eligibility mask as Item Rarity (owned / never-drop items dim)
    gi.pal = GR_PAL_RARITY;  // v3.85 COL: Enemy Drops and Fine Tune show the rarity classes: the rarity colours
    gi.pair = 1;  // v3.84 RM (item 3): Enemy Drops' and Fine Tune's Pie both get the zoomed pie (v3.83 gave it to Enemy Drops only)
    GraphSet(&gi, lp);
    g_cnGraphOn = 1;
    g_cnSig = now;
}

// ---------------------------------------------------------------- the ini
static int CnStyleOfWord(const char *b)  // v3.84 RM (item 4): an ini word -> GR_* (chances_sim.h CnStyleFromIni: missing, empty, Bars, unknown = Pie)
{
    return CnStyleFromIni(b);
}
static void CnReadIni(void)  // [Randomizer] GraphDrops / GraphItems / GraphEnemies / GraphRarity (Strips, Pie, Strip, Tiles, Odds; default Pie since v3.84)
{
    char b[24];
    b[0] = 0;
    InterlockedExchange(&g_cnStyle, RzReadRaw("GraphDrops", b, sizeof b) ? CnStyleFromIni(b) : GR_PIE);  // missing = Pie
    b[0] = 0;  // v3.78 CH378b: the two spawn pages' styles
    InterlockedExchange(&g_cnStyleIt, RzReadRaw("GraphItems", b, sizeof b) ? CnStyleFromIni(b) : GR_PIE);
    b[0] = 0;
    InterlockedExchange(&g_cnStyleEn, RzReadRaw("GraphEnemies", b, sizeof b) ? CnStyleFromIni(b) : GR_PIE);
    b[0] = 0;  // v3.80 G2: Item Rarity's style
    InterlockedExchange(&g_cnStyleRa, RzReadRaw("GraphRarity", b, sizeof b) ? CnStyleFromIni(b) : GR_PIE);
}

// ---------------------------------------------------------------- the thunks and the records
#define CN_ROW(n) \
    static int __cdecl CnIn##n(BYTE *c, int k) { (void)c; (void)k; return CnRowInput(n); } \
    static int __cdecl CnGet##n(void) { return 0; } \
    static int __cdecl CnDs##n(void) { return CnRowDesc(n); }
CN_ROW(0) CN_ROW(1) CN_ROW(2) CN_ROW(3) CN_ROW(4) CN_ROW(5) CN_ROW(6) CN_ROW(7) CN_ROW(8) CN_ROW(9) CN_ROW(10) CN_ROW(11) CN_ROW(12)
CN_ROW(13) CN_ROW(14) CN_ROW(15) CN_ROW(16) CN_ROW(17) CN_ROW(18) CN_ROW(19) CN_ROW(20) CN_ROW(21) CN_ROW(22) CN_ROW(23) CN_ROW(24) CN_ROW(25) CN_ROW(26)
CN_ROW(27) CN_ROW(28) CN_ROW(29) CN_ROW(30)
static const void *const kCnIn[CNR_N] = { CnIn0, CnIn1, CnIn2, CnIn3, CnIn4, CnIn5, CnIn6, CnIn7, CnIn8, CnIn9, CnIn10, CnIn11, CnIn12,
    CnIn13, CnIn14, CnIn15, CnIn16, CnIn17, CnIn18, CnIn19, CnIn20, CnIn21, CnIn22, CnIn23, CnIn24, CnIn25, CnIn26, CnIn27, CnIn28, CnIn29, CnIn30 };
static const void *const kCnGet[CNR_N] = { CnGet0, CnGet1, CnGet2, CnGet3, CnGet4, CnGet5, CnGet6, CnGet7, CnGet8, CnGet9, CnGet10, CnGet11, CnGet12,
    CnGet13, CnGet14, CnGet15, CnGet16, CnGet17, CnGet18, CnGet19, CnGet20, CnGet21, CnGet22, CnGet23, CnGet24, CnGet25, CnGet26, CnGet27, CnGet28, CnGet29, CnGet30 };
static const void *const kCnDs[CNR_N] = { CnDs0, CnDs1, CnDs2, CnDs3, CnDs4, CnDs5, CnDs6, CnDs7, CnDs8, CnDs9, CnDs10, CnDs11, CnDs12,
    CnDs13, CnDs14, CnDs15, CnDs16, CnDs17, CnDs18, CnDs19, CnDs20, CnDs21, CnDs22, CnDs23, CnDs24, CnDs25, CnDs26, CnDs27, CnDs28, CnDs29, CnDs30 };

// layout.inc OlBuildPage: an OLK_CHANCE row's record (d->arg = CHR_*, d->label / d->desc its words); 0 = left out
static int CnRowFill(DWORD *r, const OlRowDef *d, const DWORD *actIds)
{
    const int a = d->arg;
    if (a < 0 || a >= CNR_N || !d->label) return 0;
    g_cnLine[a] = Ol4Add(d->desc);
    if (a == CNR_GRAPH) {  // the picked style's own line (layout_data.py's value lines)
        g_cnStyleLine[0][GR_BARS] = Ol4Add(OLW_DROPS_GRAPH_VD_BARS), g_cnStyleLine[0][GR_PIE] = Ol4Add(OLW_DROPS_GRAPH_VD_PIE);
        g_cnStyleLine[0][GR_STRIP] = Ol4Add(OLW_DROPS_GRAPH_VD_STRIP), g_cnStyleLine[0][GR_TILES] = Ol4Add(OLW_DROPS_GRAPH_VD_TILES);
        g_cnStyleLine[0][GR_ODDS] = Ol4Add(OLW_DROPS_GRAPH_VD_ODDS);
    }
    if (a == CNR_RGRAPH) {  // v3.80 G2: Item Rarity's styles
        g_cnStyleLine[3][GR_BARS] = Ol4Add(OLW_RARITY_GRAPH_VD_BARS), g_cnStyleLine[3][GR_PIE] = Ol4Add(OLW_RARITY_GRAPH_VD_PIE);
        g_cnStyleLine[3][GR_STRIP] = Ol4Add(OLW_RARITY_GRAPH_VD_STRIP), g_cnStyleLine[3][GR_TILES] = Ol4Add(OLW_RARITY_GRAPH_VD_TILES);
        g_cnStyleLine[3][GR_ODDS] = Ol4Add(OLW_RARITY_GRAPH_VD_ODDS);
    }
    if (a == CNR_RSHARE) {  // v3.81 G1 (9): what the Share is a part of, by the item's rarity
        g_cnShareAllLine = Ol4Add("Its part of every drop.");
        g_cnShareBandLine = Ol4Add("Its part of its rarity's drops.");
    }
    if (a == CNR_ISGRAPH) {  // v3.78 CH378b
        g_cnStyleLine[1][GR_BARS] = Ol4Add(OLW_ITEMSPAWNS_GRAPH_VD_BARS), g_cnStyleLine[1][GR_PIE] = Ol4Add(OLW_ITEMSPAWNS_GRAPH_VD_PIE);
        g_cnStyleLine[1][GR_STRIP] = Ol4Add(OLW_ITEMSPAWNS_GRAPH_VD_STRIP), g_cnStyleLine[1][GR_TILES] = Ol4Add(OLW_ITEMSPAWNS_GRAPH_VD_TILES);
        g_cnStyleLine[1][GR_ODDS] = Ol4Add(OLW_ITEMSPAWNS_GRAPH_VD_ODDS);
    }
    if (a == CNR_ESGRAPH) {
        g_cnStyleLine[2][GR_BARS] = Ol4Add(OLW_ENEMYSPAWNS_GRAPH_VD_BARS), g_cnStyleLine[2][GR_PIE] = Ol4Add(OLW_ENEMYSPAWNS_GRAPH_VD_PIE);
        g_cnStyleLine[2][GR_STRIP] = Ol4Add(OLW_ENEMYSPAWNS_GRAPH_VD_STRIP), g_cnStyleLine[2][GR_TILES] = Ol4Add(OLW_ENEMYSPAWNS_GRAPH_VD_TILES);
        g_cnStyleLine[2][GR_ODDS] = Ol4Add(OLW_ENEMYSPAWNS_GRAPH_VD_ODDS);
    }
    if (a == CNR_FILTER) {  // v3.82 FT: the picked filter's own line (layout_data.py's value lines)
        g_cnFilterLine[CNF_ALL] = Ol4Add(OLW_FINETUNE_ITEM_FILTER_VD_ALL_ITEMS), g_cnFilterLine[CNF_CAN] = Ol4Add(OLW_FINETUNE_ITEM_FILTER_VD_CAN_DROP);
        g_cnFilterLine[CNF_CANT] = Ol4Add(OLW_FINETUNE_ITEM_FILTER_VD_CAN_T_DROP);
    }
    if (a == CNR_TUNING) {
        g_cnTuneLine[CNT_COPY] = Ol4Add(OLW_FINETUNE_TUNING_VD_COPY), g_cnTuneLine[CNT_PASTE] = Ol4Add(OLW_FINETUNE_TUNING_VD_PASTE_HERE);
        g_cnTuneLine[CNT_FAMILY] = Ol4Add(OLW_FINETUNE_TUNING_VD_PASTE_TO_FAMILY);
    }
    if (a < CNR_VALN) {
        g_cnValIds[a][0] = g_cnValIds[a][1] = (DWORD)CN_VALID(a);
        FillRow(r, kCnIn[a], kCnGet[a], g_cnValIds[a], 2, Ol4Add(d->label), kCnDs[a]);
    } else {
        FillRow(r, kCnIn[a], (const void *)0x51EB10, actIds, 1, Ol4Add(d->label), kCnDs[a]);  // an action (Button Config's shape)
    }
    ++g_cnBuilt;
    return 1;
}
