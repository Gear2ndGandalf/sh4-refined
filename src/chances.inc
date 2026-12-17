// ================================================================ v3.78 CH378: Randomizer > Chances, Enemy Drops, Fine Tune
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
static void GraphSet(const GrIn *in);  // v3.78 GR378: graph.inc (included after screenfx.inc: its device helpers)
static void GraphOff(void);
#include "chances_sim.h"

typedef char CnRowsFit[CN_VAL0 + 11 <= CN_WHY0 && CN_VAL1 + (CNR_VALN - 11) == CN_LINE1 && CN_LINE1 + 1 == CN_END && CN_END <= V73_N && CNR_N == 22 ? 1 : -1];
// the text id offset (from MSG_V73) of value row r
#define CN_VALOFF(r) ((r) < 11 ? CN_VAL0 + (r) : CN_VAL1 + (r) - 11)
#define CN_GRAPH_X 36.0f
#define CN_GRAPH_W 440.0f
#define CN_GRAPH_BOTTOM 416.0f  // (the canvas is 448 high: the description's one line sits under it)

static const char *const kCnStyleWord[GR_STYLES] = { OLW_DROPS_GRAPH_V_BARS, OLW_DROPS_GRAPH_V_PIE, OLW_DROPS_GRAPH_V_STRIP,
                                                      OLW_DROPS_GRAPH_V_TILES, OLW_DROPS_GRAPH_V_ODDS };
static int g_cnEnemy;                    // the picked Enemy Types entry (= the drop table's row), 0 .. 20
static int g_cnItem;                     // the picked item (Supply Weights order), 0 .. 33
static volatile LONG g_cnStyle = GR_BARS;  // [Randomizer] GraphDrops
static volatile LONG g_cnStyleIt = GR_BARS, g_cnStyleEn = GR_BARS;  // v3.78 CH378b: [Randomizer] GraphItems / GraphEnemies
static int g_cnIs, g_cnEs;               // v3.78 CH378b: the picked item (Item Spawns), the picked enemy (Enemy Spawns)
static int g_cnPreset;                   // v3.78 CH378b: the Preset row's picked name (not saved)
static int g_cnPresetArm = -1;           // the preset a first Enter armed (-1 none)
static unsigned g_cnPresetSeen;            // v3.78 V378-003: the last frame the Preset row was the cursor row (WtNowMs)
static DWORD g_cnPresetTick;             // when the armed state / the result message ends
static BYTE g_cnTxtPreset[112];          // the Preset row's line while armed / after a load
static const char *const kCnPresetName[4] = { OLW_CHANCES_PRESET_V_CLASSIC, OLW_CHANCES_PRESET_V_SCARCE, OLW_CHANCES_PRESET_V_BRUTAL,
                                              OLW_CHANCES_PRESET_V_GENEROUS };
static int g_cnLine[CNR_N];              // each row's own line id (Ol4Add)
static DWORD g_cnValIds[CNR_VALN][2];    // each value row's value table { X, X } (both arrows)
static BYTE g_cnTxt[CNR_VALN][48];       // the value texts as last asked
static BYTE g_cnTxtWhy[48];              // "Never dies."
static BYTE g_cnTxtLine[96];             // Fine Tune's folder line
static int g_cnStyleLine[3][GR_STYLES];  // Graph's line for each style (the plan's value lines, Ol4Add): [0] Enemy Drops, [1] Item Spawns, [2] Enemy Spawns
static int g_cnBuilt;
typedef struct { int arg, stopDir; unsigned pressMs, soundMs; WtRep rep; } CnHold;
static CnHold g_cnh = { -1, 0, 0, 0, { 0, 0, 0 } };
static LONG g_cnQ, g_cnQRefuse;
static int g_cnGraphOn;                  // GraphSet was called for the page shown
typedef struct { int lp, enemy, item, style; LONG dt, wt; } CnSig;
static CnSig g_cnSig;

static void CnTexts(void)  // OlLayoutBuild, before the pages
{
    g_cnBuilt = 0;
    Encode(g_cnTxtWhy, sizeof g_cnTxtWhy, OLW_DROPS_COMMON_GREY);
    Encode(g_cnTxtPreset, sizeof g_cnTxtPreset, "");
}
static const BYTE *CnText(int id)  // MsgText: MSG_V73 + CN_VAL0 .. CN_END - 1 (the titles: look.inc LkText)
{
    const int k = id - MSG_V73;
    if ((k >= CN_VAL0 && k < CN_VAL0 + 11) || (k >= CN_VAL1 && k < CN_VAL1 + (CNR_VALN - 11))) {
        const int r = k < CN_VAL1 ? k - CN_VAL0 : k - CN_VAL1 + 11;
        char b[64];
        unsigned s[WT_N_MAX];
        DtTable t;
        b[0] = 0;
        __try {
            if (r <= CNR_WEAPON) {  // a share: the group's shown tenths added (the weight pages' own numbers)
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
            } else if (r >= CNR_COMMON && r <= CNR_RARE) {
                DtMenuTable(&t);
                CnFmtPct((int)t.num[g_cnEnemy][r - CNR_COMMON], 0, b, sizeof b);
            } else if (r == CNR_GRAPH) {
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s", kCnStyleWord[(unsigned)g_cnStyle < GR_STYLES ? g_cnStyle : 0]);
            } else if (r == CNR_PRESET) {
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s", kCnPresetName[g_cnPreset & 3]);
            } else if (r == CNR_ISITEM) {
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s", kCnItemName[g_cnIs]);
            } else if (r == CNR_ESITEM) {
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s", kCnEnemyName[g_cnEs]);
            } else if (r == CNR_ISSHARE || r == CNR_ESSHARE) {  // the weight row's own number
                WtFormatShown(WtShown(r == CNR_ISSHARE ? WT_ITEMS : WT_ENEMIES, r == CNR_ISSHARE ? g_cnIs : g_cnEs), b, sizeof b);
            } else if (r == CNR_ISGRAPH || r == CNR_ESGRAPH) {
                const int st = (int)(r == CNR_ISGRAPH ? g_cnStyleIt : g_cnStyleEn);
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s", kCnStyleWord[(unsigned)st < GR_STYLES ? st : 0]);
            } else if (r == CNR_ITEM) {
                _snprintf_s(b, sizeof b, _TRUNCATE, "%s", kCnItemName[g_cnItem]);
            } else if (r == CNR_CHANCE) {
                DtMenuTable(&t);
                if (CnItemNever(g_cnItem)) {
                    CnFmtPct(0, 0, b, sizeof b);
                } else if (t.cell[g_cnEnemy][g_cnItem] >= 0) {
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
    if (k == CN_LINE0) return g_cnTxtLine[0] == 0x00 ? g_cnTxtLine : V365_BLANK_TEXT;
    if (k == CN_LINE1) return g_cnTxtPreset[0] == 0x00 ? g_cnTxtPreset : V365_BLANK_TEXT;
    return V365_BLANK_TEXT;
}

// ---------------------------------------------------------------- greys, lines, yellow
static int CnRowGreyWhy(int arg)  // 0 = live; WTW_* (a weight reason) or -1 = "Never dies."
{
    if (arg <= CNR_WEAPON) {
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
    if (arg >= CNR_COMMON && arg <= CNR_RARE && g_cnEnemy == CN_WHITESTOOL) return -1;
    if (arg == CNR_CHANCE && CnItemNever(g_cnItem)) return WTW_NEVER_DROPS;
    return 0;
}
static int CnRowGrey(int arg) { return CnRowGreyWhy(arg) != 0; }
static int CnStyleOfRow(int arg, int *grp)  // a Graph row's style (and which line table), -1 = not a Graph row
{
    if (arg == CNR_GRAPH) return *grp = 0, (int)g_cnStyle;
    if (arg == CNR_ISGRAPH) return *grp = 1, (int)g_cnStyleIt;
    if (arg == CNR_ESGRAPH) return *grp = 2, (int)g_cnStyleEn;
    return -1;
}
static int CnShareWtArg(int arg)  // v3.78 CH378b: a Share row's weight row arg (wtrows.inc), -1 = not a Share row
{
    if (arg == CNR_ISSHARE) return WtArgOf(WT_ITEMS, g_cnIs);
    if (arg == CNR_ESSHARE) return WtArgOf(WT_ENEMIES, g_cnEs);
    return -1;
}
static int CnRowDesc(int arg)
{
    const int why = CnRowGreyWhy(arg);
    const DWORD line = g_cnLine[arg] ? (DWORD)g_cnLine[arg] : V365_BLANK_ID;
    int grp = 0;
    const int st = CnStyleOfRow(arg, &grp);
    const int wa = CnShareWtArg(arg);
    if (arg == CNR_PRESET && g_cnTxtPreset[0] == 0x00 && (int)(g_cnPresetTick - GetTickCount()) > 0) return MSG_V73 + CN_LINE1;  // armed / a result
    if (wa >= 0 && wa == g_wh.refuseArg && GetTickCount() - g_wh.refuseTick < 1000) return MSG_V65 + V65_WHY0 + WTW_ONE_ON - 1;
    if (!why) return st >= 0 && st < GR_STYLES && g_cnStyleLine[grp][st] ? g_cnStyleLine[grp][st] : (int)line;
    if (why < 0) return LkGrey65(OLW_DROPS_COMMON_GREY, line, MSG_V73 + CN_WHY0);
    return LkGrey65(kWtWhyWords[why], line, MSG_V65 + V65_WHY0 + why - 1);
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
    if (arg <= CNR_WEAPON) {
        const int list = CnGroupList(arg);
        const WtMask G = CnGroupMask(arg);
        for (i = 0; i < WtListN(list); ++i)
            if ((G >> i & 1u) && WtRowChanged(list, i)) return 1;
        return 0;
    }
    if (arg >= CNR_COMMON && arg <= CNR_RARE) return g_dtT.num[g_cnEnemy][arg - CNR_COMMON] != g_dtSnap.num[g_cnEnemy][arg - CNR_COMMON];
    if (arg == CNR_CHANCE) return g_dtT.cell[g_cnEnemy][g_cnItem] != g_dtSnap.cell[g_cnEnemy][g_cnItem];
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
    if (st >= 0 && st < GR_STYLES) RzWrite(grp == 0 ? "GraphDrops" : grp == 1 ? "GraphItems" : "GraphEnemies", kCnStyleWord[st]);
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
static void CnPresetEnter(void)
{
    char b[112];
    int r;
    if (!CnPresetEnterAct(g_cnPresetArm, g_cnPreset, (int)(g_cnPresetTick - GetTickCount()))) {  // the first Enter: arm
        g_cnPresetArm = g_cnPreset;
        _snprintf_s(b, sizeof b, _TRUNCATE, "Press Enter again to load %s.", kCnPresetName[g_cnPreset & 3]);
        CnPresetSay(b, 6000);
        CnClick();
        return;
    }
    g_cnPresetArm = -1;
#if V373_HAVE_PRESETS
    r = PsLoadPreset(g_cnPreset & 3);
#else
    r = 0;
#endif
    if (r > 0) _snprintf_s(b, sizeof b, _TRUNCATE, "%s loaded.", kCnPresetName[g_cnPreset & 3]);
    else _snprintf_s(b, sizeof b, _TRUNCATE, "%s could not be loaded. See the log.", kCnPresetName[g_cnPreset & 3]);
    CnPresetSay(b, 5000);
    if (r > 0) CnClick();
    else CnBuzz();
}
// one step of a value row: dir -1 / +1, pts = the hold's tenths (WtRepStep). 1 = moved, 0 = refused (grey / the end)
static int CnStep(int arg, int dir, int pts)
{
    int cur, nv, got, row = g_cnEnemy;
    DtTable t;
    if (CnRowGrey(arg)) return 0;
    if (arg <= CNR_WEAPON) {  // a share: 0.5 % of its list (the hold's faster phases: 2.5 %)
        const int list = CnGroupList(arg);
        const WtMask E = WtCacheGet(list)->E;
        const int n = WtListN(list);
        int r;
        GpLock();
        r = CnGroupStep(g_wtS[list], n, E, CnGroupMask(arg), dir * CN_SHARE_BP * (pts >= 50 ? 5 : 1));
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
        g_cnItem = CnWrap(g_cnItem, dir, WT_N_ITEMS);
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
    case CNR_ESITEM:
        g_cnEs = CnWrap(g_cnEs, dir, WT_N_ENEMIES);
        return 1;
    case CNR_PRESET:
        g_cnPreset = CnWrap(g_cnPreset, dir, 4);
        g_cnPresetArm = -1, g_cnPresetTick = 0;  // another name: the confirm and its message are gone
        Encode(g_cnTxtPreset, sizeof g_cnTxtPreset, "");
        return 1;
    case CNR_COMMON:
    case CNR_UNCOMMON:
    case CNR_RARE:
        DtMenuTable(&t);
        cur = (int)t.num[row][arg - CNR_COMMON];
        nv = CnStepVal(cur, dir, pts, CN_NUM_STEP);
        if (nv == cur) return 0;
        got = DtEditNum(row, arg - CNR_COMMON, nv);  // the stored value comes back: the edit stops where the total would pass 100 %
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
        nv = CnStepVal(cur, dir, pts, CN_CELL_STEP);
        if (nv == cur && t.cell[row][g_cnItem] >= 0) return 0;
        got = DtEditCell(row, g_cnItem, nv);
        return got >= 0 && got != t.cell[row][g_cnItem];
    }
    }
    return 0;
}
static void CnLeave(void)  // the cursor left the row / Options opened again: forget the hold; the graph goes off
{
    g_cnh.arg = -1, g_cnh.stopDir = 0;
    WtRepReset(&g_cnh.rep);
    if (g_cnGraphOn) GraphOff();
    g_cnGraphOn = 0;
    memset(&g_cnSig, 0, sizeof g_cnSig);
    g_cnSig.lp = -1;
    g_cnPresetArm = -1, g_cnPresetTick = 0;  // v3.78 CH378b: a new Options opening: no waiting confirm
}
static int CnRowInput(int arg)  // the page input calls the cursor row's input every frame
{
    int press, held, pts, byMouse = 0, moved, dir;
    const unsigned now = WtNowMs();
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
    if (CnShareWtArg(arg) >= 0) return WtRowInput(CnShareWtArg(arg));  // v3.78 CH378b: the weight row's own edit (hold, grey, settle)
    if (arg == CNR_ISRESET || arg == CNR_ESRESET) {  // v3.78 CH378b: Reset This Page: Enter or a click
        const int list = arg == CNR_ISRESET ? WT_ITEMS : WT_ENEMIES;
        if (!FcClickOk()) return 0;
        CnResetList(list);
        CnClick();
        if (LogQuota(&g_cnQ, 40)) LogV("chances: Reset This Page: %s back to its defaults", list == WT_ITEMS ? "Item Types" : "Enemy Types");
        return 0;
    }
    if (arg == CNR_FOLLOW || arg == CNR_RESET) {  // actions: Enter or a click
        if (!FcClickOk()) return 0;
        if (arg == CNR_FOLLOW) DtEditClearCell(g_cnEnemy, g_cnItem);
        else DtEditResetRow(g_cnEnemy);
        CnClick();
        if (LogQuota(&g_cnQ, 40)) LogV("chances: %s: %s%s%s", arg == CNR_FOLLOW ? "Follow Group" : "Reset This Enemy", kCnEnemyName[g_cnEnemy],
                                       arg == CNR_FOLLOW ? " / " : "", arg == CNR_FOLLOW ? kCnItemName[g_cnItem] : "");
        return 0;
    }
    if (arg != g_cnh.arg) {
        g_cnh.arg = arg, g_cnh.stopDir = 0;
        WtRepReset(&g_cnh.rep);
    }
    press = WtPressDir(&byMouse);
    held = WtHeldDir();
    if (press && now - g_cnh.pressMs < 12) press = 0;
    if (press) g_cnh.pressMs = now;
    if (held != g_cnh.stopDir) g_cnh.stopDir = 0;
    if (g_cnh.stopDir) return 0;
    if (arg == CNR_PRESET && FcComboOk()) {  // v3.78 CH378b: Enter (or a click on the label)
        CnPresetEnter();
        return 0;
    }
    if (arg == CNR_ENEMY || arg == CNR_ITEM || arg == CNR_GRAPH || arg == CNR_PRESET || arg == CNR_ISITEM || arg == CNR_ESITEM ||
        arg == CNR_ISGRAPH || arg == CNR_ESGRAPH) {  // pickers: a press, no repeat
        if (!press) return 0;
        CnStep(arg, press, 1);
        CnClick();
        return 0;
    }
    pts = WtRepStep(&g_cnh.rep, held, press, now);
    if (!pts) return 0;
    if (!held) pts *= WtPressTenths(WtHeldOk(), byMouse);
    {
        dir = held ? held : press;
        if (!dir) return 0;
        if (CnRowGrey(arg)) {  // grey: the buzzer once per press
            if (press) CnBuzz();
            g_cnh.stopDir = held;
            WtRepReset(&g_cnh.rep);
            return 0;
        }
        moved = CnStep(arg, dir, pts);
    }
    if (moved) {
        if (now - g_cnh.soundMs >= 60) {
            CnClick();
            g_cnh.soundMs = now;
        }
        if (LogQuota(&g_cnQ, 60)) LogV("chances: row %d (%s%s%s): %+d step(s)%s", arg, g_cnEnemy < WT_N_ENEMIES ? kCnEnemyName[g_cnEnemy] : "?",
                                       arg == CNR_CHANCE ? " / " : "", arg == CNR_CHANCE ? kCnItemName[g_cnItem] : "", dir * pts, held ? " (held)" : "");
    } else {
        CnBuzz();  // the end of the range (or the 100 % clamp): once, then the repeat waits until the key is let go
        g_cnh.stopDir = held;
        WtRepReset(&g_cnh.rep);
        if (LogQuota(&g_cnQRefuse, 40)) LogV("chances: row %d at its end", arg);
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
    if (g_olOn && (lp == LP_ITEMSP || lp == LP_ENEMYSP)) {  // v3.78 CH378b: the list's shares (GraphSet compares: only a change rebuilds)
        static GrIn sg;
        static char stitle[2][16];
        const int list = lp == LP_ITEMSP ? WT_ITEMS : WT_ENEMIES, pick = lp == LP_ITEMSP ? g_cnIs : g_cnEs;
        int st = (int)(lp == LP_ITEMSP ? g_cnStyleIt : g_cnStyleEn);
        const WtShownCache *c;
        n = g_lpCount[lp];
        y = (float)(96 + 22 * (n > 0 ? n - 1 : 0) + 24 + 4);
        if ((unsigned)st >= GR_STYLES) st = GR_BARS;
        c = WtCacheGet(list);
        _snprintf_s(stitle[list == WT_ENEMIES], sizeof stitle[0], _TRUNCATE, "%s", list == WT_ENEMIES ? "Enemy Spawns" : "Item Spawns");
        CnFillSpawnGraph(&sg, list, c->t, c->E, pick, st, CN_GRAPH_X, y, CN_GRAPH_W, CN_GRAPH_BOTTOM - y, stitle[list == WT_ENEMIES]);
        GraphSet(&sg);
        g_cnGraphOn = 1;
        g_cnSig.lp = -1;
        return;
    }
    if (!g_olOn || (lp != LP_DROPS && lp != LP_FINETUNE)) {
        if (g_cnGraphOn) GraphOff();
        g_cnGraphOn = 0;
        g_cnSig.lp = -1;
        return;
    }
    now.lp = lp, now.enemy = g_cnEnemy, now.item = lp == LP_FINETUNE ? g_cnItem : -1, now.style = (int)g_cnStyle;
    now.dt = g_dtSerial, now.wt = g_wtSerial[WT_SUPPLY];
    if (g_cnGraphOn && !memcmp(&now, &g_cnSig, sizeof now)) return;
    n = g_lpCount[lp];
    y = (float)(96 + 22 * (n > 0 ? n - 1 : 0) + 24 + 4);
    DtMenuTable(&t);
    memset(s, 0, sizeof s);
    fl = WtSupplyShares(s);
    CnFillGraph(&gi, &t, g_cnEnemy, now.item, (unsigned)g_cnStyle < GR_STYLES ? (int)g_cnStyle : GR_BARS, s, (fl & WTP_TILT) != 0, CN_GRAPH_X, y,
                CN_GRAPH_W, CN_GRAPH_BOTTOM - y, title, sizeof title);
    GraphSet(&gi);
    g_cnGraphOn = 1;
    g_cnSig = now;
}

// ---------------------------------------------------------------- the ini
static int CnStyleOfWord(const char *b)  // a style word (Bars, Pie, ...) -> GR_*; anything else: Bars
{
    int i, st = GR_BARS;
    for (i = 0; i < GR_STYLES; ++i)
        if (WtTextIs(b, kCnStyleWord[i])) st = i;
    return st;
}
static void CnReadIni(void)  // [Randomizer] GraphDrops (Bars, Pie, Strip, Tiles, Odds; default Bars)
{
    char b[24];
    int i, st = GR_BARS;
    b[0] = 0;
    if (!RzReadRaw("GraphDrops", b, sizeof b)) b[0] = 0;
    for (i = 0; i < GR_STYLES; ++i)
        if (WtTextIs(b, kCnStyleWord[i])) st = i;
    InterlockedExchange(&g_cnStyle, st);
    b[0] = 0;  // v3.78 CH378b: the two spawn pages' styles
    if (!RzReadRaw("GraphItems", b, sizeof b)) b[0] = 0;
    InterlockedExchange(&g_cnStyleIt, CnStyleOfWord(b));
    b[0] = 0;
    if (!RzReadRaw("GraphEnemies", b, sizeof b)) b[0] = 0;
    InterlockedExchange(&g_cnStyleEn, CnStyleOfWord(b));
}

// ---------------------------------------------------------------- the thunks and the records
#define CN_ROW(n) \
    static int __cdecl CnIn##n(BYTE *c, int k) { (void)c; (void)k; return CnRowInput(n); } \
    static int __cdecl CnGet##n(void) { return 0; } \
    static int __cdecl CnDs##n(void) { return CnRowDesc(n); }
CN_ROW(0) CN_ROW(1) CN_ROW(2) CN_ROW(3) CN_ROW(4) CN_ROW(5) CN_ROW(6) CN_ROW(7) CN_ROW(8) CN_ROW(9) CN_ROW(10) CN_ROW(11) CN_ROW(12)
CN_ROW(13) CN_ROW(14) CN_ROW(15) CN_ROW(16) CN_ROW(17) CN_ROW(18) CN_ROW(19) CN_ROW(20) CN_ROW(21)
static const void *const kCnIn[CNR_N] = { CnIn0, CnIn1, CnIn2, CnIn3, CnIn4, CnIn5, CnIn6, CnIn7, CnIn8, CnIn9, CnIn10, CnIn11, CnIn12,
    CnIn13, CnIn14, CnIn15, CnIn16, CnIn17, CnIn18, CnIn19, CnIn20, CnIn21 };
static const void *const kCnGet[CNR_N] = { CnGet0, CnGet1, CnGet2, CnGet3, CnGet4, CnGet5, CnGet6, CnGet7, CnGet8, CnGet9, CnGet10, CnGet11, CnGet12,
    CnGet13, CnGet14, CnGet15, CnGet16, CnGet17, CnGet18, CnGet19, CnGet20, CnGet21 };
static const void *const kCnDs[CNR_N] = { CnDs0, CnDs1, CnDs2, CnDs3, CnDs4, CnDs5, CnDs6, CnDs7, CnDs8, CnDs9, CnDs10, CnDs11, CnDs12,
    CnDs13, CnDs14, CnDs15, CnDs16, CnDs17, CnDs18, CnDs19, CnDs20, CnDs21 };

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
    if (a < CNR_VALN) {
        g_cnValIds[a][0] = g_cnValIds[a][1] = MSG_V73 + CN_VALOFF(a);
        FillRow(r, kCnIn[a], kCnGet[a], g_cnValIds[a], 2, Ol4Add(d->label), kCnDs[a]);
    } else {
        FillRow(r, kCnIn[a], (const void *)0x51EB10, actIds, 1, Ol4Add(d->label), kCnDs[a]);  // an action (Button Config's shape)
    }
    ++g_cnBuilt;
    return 1;
}
