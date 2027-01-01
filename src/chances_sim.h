// v3.78 CH378 (staging\v378\PLAN_RANDOMIZER_378.md section 5): the Chances pages, pure (no game memory, no Windows).
//  - v3.106.0 CHP: (the four share rows' group step is gone; the weights lists are the only store),
//  - the picker / number steps (CnWrap, CnStepVal) and their texts (CnFmtPct),
//  - the graph's input (CnFillGraph: GrIn of graph_sim.h from a drop table row),
//  - the Options names of the 34 items and 21 enemies (the plan's names; the test checks the keys against weights_sim.h).
// Included by chances.inc (layout.inc) and by test\chances_test.c. Needs weights_sim.h, droptable_sim.h, graph_sim.h.
#ifndef CHANCES_SIM_H
#define CHANCES_SIM_H
#include "weights_sim.h"
#include "droptable_sim.h"
#include "graph_sim.h"
#include "holdrep_sim.h"  // v3.83 RZ: the hold clock (HrFrame)
#include "ownpreset_sim.h"  // v3.103.0 CH: the player's own presets in the Preset row's list
#include "preset_sim.h"  // v3.80 G3: the overview parses a preset through the same PsParse a load uses

enum { CNG_GHOST, CNG_HEAL, CNG_AMMO, CNG_WEAPON, CNG_N };  // the groups the preset table names
#define CN_WHITESTOOL 9  // the Enemy Types entry that never dies

static const char *const kCnItemName[WT_N_ITEMS] = {
    "Nutrition Drink", "Ampoule", "Medical Kit", "Pistol Bullets", "Revolver Bullets", "Silver Bullets", "Holy Candle",
    "Saint Medallion", "Sword of Obedience", "Steel Pipe", "Cutter Knife", "Aluminium Bat", "Wine Bottle", "Spade", "Rusty Axe",
    "Pickaxe of Despair", "Chainsaw", "Driver", "3-Wood", "3-Iron", "4-Iron", "5-Iron", "6-Iron", "7-Iron", "8-Iron", "9-Iron",
    "Pitching Wedge", "Sand Wedge", "Putter", "Pistol", "Richard's Revolver", "Stun Gun", "Bug Spray", "Torch",
    "Eileen's Bag", "Submachine Gun", "Nightstick", "Riding Crop", "Chain" };  // v3.105.0 EILEEN WPN (items_table.inc's names)
static const char *const kCnEnemyName[WT_N_ENEMIES] = {
    "Hummer", "Sniffer", "Tough Sniffer", "Twin Victim", "Bottom", "Gum Head", "Thief Gum Head", "Tremer",
    "Wheelchair", "Whitestool", "Jimmy", "Steve", "Eric", "Peter", "Sharon", "Toby", "Cynthia"  /* v3.79 R6: Victim 01 / 04 / 10 / 12 / 13 / 14 */, "Jasper",
    "Andrew", "Richard", "Walter" };
// v3.80 G2 (decision D6): the graph's six groups. Common 0, Uncommon 1, Rare 2, Weapons 3 (its colour unchanged), Legendary 4, Mythic 5
static const char *const kCnBandName[GR_GROUPS] = { "Common", "Uncommon", "Rare", "Weapons", "Legendary", "Mythic" };
static const char *const kCnRarName[WTD_N] = { "Common", "Uncommon", "Rare", "Legendary", "Mythic", "By Share" };  // WTD_* order
static int CnGraphGroup(int rar)  // an item's rarity (WTD_*) -> its graph group
{
    return rar == WTD_WEAPON ? 3 : rar == WTD_LEGENDARY ? 4 : rar == WTD_MYTHIC ? 5 : rar;
}

static WtMask CnGroupMask(int g)
{
    WtMask m = 0;
    int i;
    if (g == CNG_GHOST) {
        for (i = 0; i < WT_N_ENEMIES; ++i)
            if (kWtEnemies[i].group == WTEG_VICTIMS || kWtEnemies[i].group == WTEG_STORY) m |= WT_BIT(i);
    } else if (g == CNG_HEAL) {
        m = WT_BIT(0) | WT_BIT(1) | WT_BIT(2);  // Drink, Ampoule, Kit
    } else if (g == CNG_AMMO) {
        m = WT_BIT(3) | WT_BIT(4) | WT_BIT(5);  // PistolAmmo, RevolverAmmo, SilverAmmo
    } else if (g == CNG_WEAPON) {
        for (i = 0; i < WT_N_ITEMS; ++i)
            if (kWtItems[i].flags & WTF_WEAPON) m |= WT_BIT(i);
    }
    return m;
}
// v4.0.0 HUNDRED: how many entries have another share of their list. Not the stored numbers: the same list may be stored on another scale (ChpApplyShare).
static int CnShareDiff(const unsigned *a, const unsigned *b, int n)
{
    unsigned x[WT_N_MAX], y[WT_N_MAX];
    const int ok = (WtEffective(a, n, WT_ALL(n), x) != 0) + (WtEffective(b, n, WT_ALL(n), y) != 0);
    int i, cnt = 0;
    for (i = 0; i < n; ++i) cnt += ok == 2 ? x[i] != y[i] : a[i] != b[i];
    return cnt;
}
// the group's effective share in bp (of the eligible entries E; 0 when nothing is on)
static unsigned CnGroupSum(const unsigned *s, int n, WtMask E, WtMask G)
{
    unsigned e[64], sum = 0;
    int i;
    if (!WtEffective(s, n, E, e)) return 0;
    for (i = 0; i < n; ++i)
        if (G >> i & 1u) sum += e[i];
    return sum;
}

// ---------------------------------------------------------------- pickers and numbers
static int CnWrap(int i, int dir, int n) { return n <= 0 ? 0 : ((i + dir) % n + n) % n; }
// "11.45 %" / "6.00 % *" (two decimals; thousandths of a percent in)
static void CnFmtPct(int v, int star, char *buf, size_t n)
{
    int c;
    if (v < 0) v = 0;
    c = (v + 5) / 10;  // hundredths
    _snprintf_s(buf, n, _TRUNCATE, "%d.%02d %%%s", c / 100, c % 100, star ? " *" : "");
}
// v3.78 V378-003: the Preset row's confirm. The arm (the preset a first Enter armed, -1 none) lives only while the cursor stays on the row:
// CnPresetArmFrame runs every frame the row is the cursor row (lastSeen = the previous such frame's time); a gap of CN_PRESET_GAP_MS or more
// (the cursor was on another row, another page, Options closed) drops it. CnPresetEnterAct: 1 = load (armed with this very preset, its
// 6 s not over), 0 = arm (the first Enter, another preset, the time over). A left / right on the row changes the preset: the arm no longer matches.
#define CN_PRESET_GAP_MS 250u
static int CnPresetArmFrame(int arm, unsigned now, unsigned lastSeen) { return now - lastSeen >= CN_PRESET_GAP_MS ? -1 : arm; }
static int CnPresetEnterAct(int arm, int preset, int msLeft) { return arm == preset && msLeft > 0; }

// ---------------------------------------------------------------- v3.80 G2: rarity helpers
// "11.45" / "0.5" / "0.05" / "0": thousandths of a percent, up to three decimals, trailing zeros cut (the graph title's numbers)
static void CnFmtNum(unsigned v, char *buf, size_t n)
{
    char f[8];
    int k;
    _snprintf_s(f, sizeof f, _TRUNCATE, "%03u", v % 1000u);
    for (k = 2; k >= 0 && f[k] == '0'; --k) f[k] = 0;
    if (k < 0) _snprintf_s(buf, n, _TRUNCATE, "%u", v / 1000u);
    else _snprintf_s(buf, n, _TRUNCATE, "%u.%s", v / 1000u, f);
}
// the title of Enemy Drops' graph: the enemy and its five numbers ("Hummer  C 11.45  U 0.5  R 0.05  L 0  M 0")
static void CnFmtNums(const DtTable *t, int row, char *buf, size_t n)
{
    static const char kL[DTG_N] = { 'C', 'U', 'R', 'L', 'M' };
    char b[DTG_N][16];
    int g;
    if (row < 0 || row >= WT_N_ENEMIES) row = 0;
    for (g = 0; g < DTG_N; ++g) CnFmtNum(t->num[row][g], b[g], sizeof b[g]);
    _snprintf_s(buf, n, _TRUNCATE, "%s  %c %s %c %s %c %s %c %s %c %s", kCnEnemyName[row], kL[0], b[0], kL[1], b[1], kL[2], b[2], kL[3], b[3], kL[4], b[4]);  // v3.84 RM (item 10): one space between pairs (-4 characters)
}
// Item Rarity's Rarity row: the values an item offers (a weapon six, a supply five) and one step (dir +-1, wrapping)
static int CnRarCount(int item) { return item >= 0 && item < WT_N_ITEMS && (kWtItems[item].flags & WTF_WEAPON) ? WTD_N : WTD_N - 1; }
static int CnRarNext(int cur, int item, int dir) { return CnWrap(cur, dir, CnRarCount(item)); }
// v3.103.0 CH: Item Rarity > Item goes through the items rarity by rarity (Common, Uncommon, Rare, Legendary, Mythic, Any Kill: the WTD_* order; inside
// one the list order), by the stored allocation. The item number itself (g_cnRi, every other page, the ini) is unchanged.
// The item whose rarity was just changed: the next step goes on from where it stood before (CnRarPend), so working through one rarity does not
// jump away with the item that was moved out of it; after that step it stands in its new place.
typedef struct { int on, item, was, now; } CnRarPend;
static int CnRarGroup(const DtTable *t, int i) { return t->rar[i] < WTD_N ? t->rar[i] : 0; }
static void CnRarOrder(const DtTable *t, int item, int asRar, int *out)  // out[34] = the item numbers in the row's order; item (-1 none) counts as asRar
{
    int g, i, n = 0;
    for (g = 0; g < WTD_N; ++g)
        for (i = 0; i < WT_N_ITEMS; ++i)
            if ((i == item ? asRar : CnRarGroup(t, i)) == g) out[n++] = i;
}
static void CnRarNote(CnRarPend *p, int item, int was, int now)  // the item's rarity was changed from was to now (a second change keeps the first place)
{
    if (!p->on || p->item != item || p->now != was) p->item = item, p->was = was;
    p->now = now, p->on = p->was != now;
}
static int CnRarStep(const DtTable *t, int item, int dir, CnRarPend *p)  // the next item; the pending place is used up
{
    int o[WT_N_ITEMS], i;
    const int old = p && p->on && p->item == item && p->was >= 0 && p->was < WTD_N && (unsigned)item < WT_N_ITEMS && CnRarGroup(t, item) == p->now;  // (a reset or a preset moved it since: no)
    CnRarOrder(t, old ? item : -1, old ? p->was : 0, o);
    if (p) p->on = 0;
    for (i = 0; i < WT_N_ITEMS; ++i)
        if (o[i] == item) return o[CnWrap(i, dir, WT_N_ITEMS)];
    return o[0];
}
static void CnRarWhereLine(const DtTable *t, int item, const char *word, char *b, size_t n)  // "Rare: 3 of 8."
{
    int i, at = 0, of = 0;
    for (i = 0; i < WT_N_ITEMS; ++i)
        if (CnRarGroup(t, i) == CnRarGroup(t, item)) ++of, at += i <= item;
    _snprintf_s(b, n, _TRUNCATE, "%s: %d of %d.", word ? word : "", at, of);
}

// ---------------------------------------------------------------- the graph's input
// The picked enemy's 34 item chances on Normal (DtNominal at mult 1, every item eligible): groups = the drop bands, GR_HAND on
// hand-set cells, rest = no item, title "<Enemy>  C 11.45  U 0.5  R 0.05  L 0  M 0" (v3.80 G2). sel = the picked item (-1 none).
// x, y, w, h = the rectangle in canvas units. title = a caller buffer that stays valid (static).
// v3.81 G1: mult = the Drop Rate's factor (kDropRates[].mult: Off 0, Very Rare 0.25, Rare 0.5, Normal 1, Abundant 2) the game's roll uses; the title says "(x2)"
// when it is not 1 and "Drop Rate Off: no drops" at 0; with every weapon share 0 the Weapons legend says where to set them.
static int CnWeaponSharesZero(const unsigned *s)
{
    int i, any = 0;
    for (i = 0; i < WT_N_ITEMS; ++i)
        if (kWtItems[i].flags & WTF_WEAPON) {
            if (s[i] > 0) return 0;
            any = 1;
        }
    return any;
}
static void CnMultSuffix(char *title, size_t titleN, float mult)
{
    char b[24];
    size_t l = strlen(title);
    if (mult == 1.0f || mult <= 0.0f || l + 1 >= titleN) return;
    _snprintf_s(b, sizeof b, _TRUNCATE, " (x%g)", (double)mult);
    _snprintf_s(title + l, titleN - l, _TRUNCATE, "%s", b);
}
// v3.84 RM (item 5): the Item value is the item's name alone (the "Ampoule - Rare" suffix is gone; the line under the row says the rarity)
// v3.84 RM (item 11): Item Rarity's Rarity row line: "Set Torch to Any Kill class." (longest: 4 + 18 + 4 + 9 + 7 = 42 characters, at most 52)
static void CnRarityLine(const char *item, const char *word, char *b, size_t n)
{
    _snprintf_s(b, n, _TRUNCATE, "Set %s to %s class.", item ? item : "", word ? word : "");
}
// v3.81 G3: the two-press confirm of Reset This Enemy: the same arm / gap rules as the Preset row (CnPresetArmFrame / CnPresetEnterAct)
#define CN_RESET_ARM_MS 6000


// v3.85 CAL2 (NOTES_SH "Not covered"): elig = the items that can drop now, the SAME mask Item Rarity uses (WtShownCache.E; WT_ALL = every item): an
// item outside it shows 0 and dim and its part is in No Drop, as the game roll gives it. CnFillGraph = every item eligible.
static void CnFillGraphE(GrIn *g, const DtTable *t, int row, int sel, int style, const unsigned *s, int tilt, WtMask elig, float x, float y, float w,
                         float h, char *title, size_t titleN, float mult)
{
    double p[DT_CELLS], any;
    int i;
    memset(g, 0, sizeof *g);
    if (row < 0 || row >= WT_N_ENEMIES) row = 0;
    g->style = style;
    g->x = x, g->y = y, g->w = w, g->h = h, g->scale = 1;
    for (i = 0; i < GR_GROUPS; ++i) g->groupName[i] = kCnBandName[i];
    any = DtNominal(t, mult, row, s, tilt, p);
    for (i = 0; i < DT_CELLS; ++i)
        if (!(elig >> i & 1u)) any -= p[i], p[i] = 0.0;  // v3.85 CAL2: an item that cannot drop now: its part is No Drop
    if (any < 0.0) any = 0.0;
    g->n = DT_CELLS;
    if (s && CnWeaponSharesZero(s)) g->groupName[3] = "Weapons: set on Item Rarity";  // v3.81 G1 (8)
    for (i = 0; i < DT_CELLS; ++i) {
        g->e[i].v = p[i] * 100.0;
        g->e[i].group = CnGraphGroup(DtRar(t->rar, i));  // v3.80 G2: the item's rarity under the stored allocation (D6)
        g->e[i].flags = (t->cell[row][i] >= 0 ? GR_HAND : 0u) | (elig >> i & 1u ? 0u : GR_DIM);  // v3.79 R3: no GR_DIM for Pistol / Torch any more (v3.85 CAL2: dim = cannot drop now)
        g->e[i].name = kCnItemName[i];
    }
    g->sel = -1;
    g->rest = (1.0 - any) * 100.0;
    if (g->rest < 0.0) g->rest = 0.0;
    if (title && titleN) {
        if (mult <= 0.0f) {  // v3.81 G1 (5): no drop is rolled at all
            _snprintf_s(title, titleN, _TRUNCATE, "Drop Rate Off: no drops");
        } else if (sel >= 0) {  // v3.80 G3: Fine Tune is about one enemy's items: the any-item total (v3.79's wording, 41 characters at most)
            char a[24], o[40];
            GrFormatPct(any * 100.0, a, sizeof a);
            if (any > 0.0) {
                GrFormatOdds(any * 100.0, o, sizeof o);
                _snprintf_s(title, titleN, _TRUNCATE, "%s: any item %s  %s", kCnEnemyName[row], a, o);
            } else {
                _snprintf_s(title, titleN, _TRUNCATE, "%s: no item", kCnEnemyName[row]);
            }
        } else {  // v3.80 G2: Enemy Drops: the enemy and its five numbers
            CnFmtNums(t, row, title, titleN);
        }
        CnMultSuffix(title, titleN, mult);
        g->title = title;
    }
    g->sel = sel;
}
static void CnFillGraph(GrIn *g, const DtTable *t, int row, int sel, int style, const unsigned *s, int tilt, float x, float y, float w,
                        float h, char *title, size_t titleN, float mult)
{
    CnFillGraphE(g, t, row, sel, style, s, tilt, WT_ALL(DT_CELLS), x, y, w, h, title, titleN, mult);
}
// ---------------------------------------------------------------- v3.80 G2: Item Rarity's graph
// Every item coloured by its rarity (the stored allocation), its size = its part of an average kill's drops: DtNominal at mult 1 averaged over
// the enemies that can drop (a row with a class). sel = the picked item (-1 none). title = static buffer.
// v3.85 SH (PLAN_385 answer 10): elig = the items that can drop now (the menu's mask, WtShownCache.E; WT_ALL = all): an item outside it
// shows 0 and dim, and its part is in No Drop (the game roll, DropDecideP, gives it to No Drop too). The per-item line under the graph
// reads the same values. CnFillRarityGraph = every item eligible (the tests' and graph_dump's form).
static void CnFillRarityGraphE(GrIn *g, const DtTable *t, const unsigned *s, int tilt, WtMask elig, int sel, int style, float x, float y, float w,
                               float h, char *title, size_t titleN, float mult)
{
    double avg[DT_CELLS], p[DT_CELLS], any = 0.0;
    int i, r, rows = 0;
    memset(g, 0, sizeof *g);
    g->style = style;
    g->x = x, g->y = y, g->w = w, g->h = h, g->scale = 1;
    for (i = 0; i < GR_GROUPS; ++i) g->groupName[i] = kCnBandName[i];
    for (i = 0; i < DT_CELLS; ++i) avg[i] = 0.0;
    for (r = 0; r < WT_N_ENEMIES; ++r) {
        if (kDtRowClass[r] == DTK_NONE) continue;
        DtNominal(t, mult, r, s, tilt, p);
        for (i = 0; i < DT_CELLS; ++i)
            if (elig >> i & 1u) avg[i] += p[i];
        ++rows;
    }
    g->n = DT_CELLS;
    for (i = 0; i < DT_CELLS; ++i) {
        const double v = rows ? avg[i] / rows * 100.0 : 0.0;
        g->e[i].v = v;
        g->e[i].group = CnGraphGroup(DtRar(t->rar, i));
        g->e[i].flags = elig >> i & 1u ? 0u : GR_DIM;
        g->e[i].name = kCnItemName[i];
        any += v;
    }
    g->sel = sel >= 0 && sel < DT_CELLS ? sel : -1;
    g->rest = 100.0 - any > 0.0 ? 100.0 - any : 0.0;
    if (title && titleN) {
        if (mult <= 0.0f) _snprintf_s(title, titleN, _TRUNCATE, "Drop Rate Off: no drops");
        else _snprintf_s(title, titleN, _TRUNCATE, "Item Rarity: an average kill");
        CnMultSuffix(title, titleN, mult);
        g->title = title;
    }
}
static void CnFillRarityGraph(GrIn *g, const DtTable *t, const unsigned *s, int tilt, int sel, int style, float x, float y, float w, float h,
                              char *title, size_t titleN, float mult)
{
    CnFillRarityGraphE(g, t, s, tilt, WT_ALL(DT_CELLS), sel, style, x, y, w, h, title, titleN, mult);
}
// v3.103.0 CH: Item Rarity's graph in the order of its Item row: the entries go rarity by rarity (the picked one with them), Any Kill last in the legend
static void CnRarityGraphOrder(GrIn *g, const DtTable *t)
{
    GrEntry e[DT_CELLS];
    int o[WT_N_ITEMS], i, sel = -1;
    if (g->n != DT_CELLS) return;
    memcpy(e, g->e, sizeof e);
    CnRarOrder(t, -1, 0, o);
    for (i = 0; i < DT_CELLS; ++i) {
        g->e[i] = e[o[i]];
        if (o[i] == g->sel) sel = i;
    }
    g->sel = sel;
    g->legLast = CnGraphGroup(WTD_WEAPON) + 1;
}
// v3.85 SH: Item Rarity's All Weapons value: the weapons' summed drop chance per average kill in percent (the graph's average: every enemy
// row with a class, at the Drop Rate in use, only the weapons in elig), so it is the sum of the weapons' slices of the pie.
static double CnWeaponsAvg(const DtTable *t, const unsigned *s, int tilt, WtMask elig, float mult)
{
    double p[DT_CELLS], sum = 0.0;
    int i, r, rows = 0;
    for (r = 0; r < WT_N_ENEMIES; ++r) {
        if (kDtRowClass[r] == DTK_NONE) continue;
        DtNominal(t, mult, r, s, tilt, p);
        for (i = 0; i < DT_CELLS; ++i)
            if ((kWtItems[i].flags & WTF_WEAPON) && (elig >> i & 1u)) sum += p[i];
        ++rows;
    }
    return rows ? sum / rows * 100.0 : 0.0;
}
// ---------------------------------------------------------------- v3.80 G3: the preset overview (LAYOUT_380 section 4)
// CnSet = the settings a preset can change, as the game holds them. CnPresetApply(cur, pf) = what they would be after the load: it
// goes through the SAME parse the load uses (PsParse's PsFile: its key whitelist, DtParseSections, DtParseRarity, WtParse), and
// only overlays the file's keys on cur (a key the file does not carry keeps cur's value, as the ini does). CnSetDiff compares two sets
// into the twelve lines (v3.85 PS: + VICTIMS, DOOR CHASE, PURSUIT, DIFFICULTY). Cells are at most 9 characters (graph_sim.h GrTable); a list
// line shows "-" under NOW.
enum { CNP_RATE, CNP_DROPS, CNP_RARITY, CNP_ISPAWN, CNP_ESPAWN, CNP_COPIES, CNP_FOLLOW, CNP_PURSUIT, CNP_REVIVE, CNP_DIFF, CNP_RANDO, CNP_N };
static const char *const kCnPLine[CNP_N] = { "DROP RATE", "ITEM DROPS", "ITEM RARITY", "WORLD ITEMS", "ENEMY SPAWNS", "EXTRA ENEMIES",
                                             "DOOR CHASE", "PURSUIT", "ENEMIES RETURN", "DIFFICULTY", "RANDOMIZER" };
static const int kCnPGroup[CNP_N] = { 4, 0, 5, 3, 2, 2, 2, 2, 2, 4, 1 };  // the marker colours (graph groups)
#define CN_RZ_N 8
static const char *const kCnRzKey[CN_RZ_N] = { "Items", "IncludeRoom", "Enemies", "SpawnSite", "Reroll", "OneWeaponWeapons", "WeaponLimits", "StoryGhosts" };
static const char *const kCnRzDef[CN_RZ_N] = { "Off", "Off", "Off", "Off", "Off", "Off", "Off", "0" };  // the v3.79 new-install defaults
// v3.85 PS: ten built-in presets, Vanilla first, then easiest to hardest (staging\options_layout\v385\V385_PRESETS.md); the same order in
// chances_presets.h (kCnPresets), chances.inc (kCnPresetName) and test\presetgen_test.c (kName). Every index goes through CnPresetIdx.
#define CN_PRESET_N 10
#define CN_PRESET_CLASSIC 3  // the shipped defaults
static const char *const kCnPresetUpper[CN_PRESET_N] = { "VANILLA", "GENEROUS", "CASUAL", "CLASSIC", "SCARCE", "BALANCED", "HUNTED", "HAUNTED",
                                                         "BRUTAL", "NIGHTMARE" };
static int CnPresetIdx(int i) { return i >= 0 && i < CN_PRESET_N ? i : CN_PRESET_CLASSIC; }  // an index out of range = Classic
// v3.84's four presets were Classic, Scarce, Brutal, Generous (index 0..3): the same-named preset's index now (out of range = Classic)
static int CnPresetFrom384(int old)
{
    static const int kMap[4] = { 3, 4, 8, 1 };
    return old >= 0 && old < 4 ? kMap[old] : CN_PRESET_CLASSIC;
}
static int CnPresetFind(const char *name)  // a preset's name (any case) -> its index, -1 = none
{
    int i, k;
    if (!name) return -1;
    for (i = 0; i < CN_PRESET_N; ++i) {
        const char *u = kCnPresetUpper[i];
        for (k = 0; u[k] && name[k] && (name[k] >= 'a' && name[k] <= 'z' ? name[k] - 32 : name[k]) == u[k]; ++k) {}
        if (!u[k] && !name[k]) return i;
    }
    return -1;
}
typedef struct {
    char supply[PS_VALUE_MAX + 1], copies[PS_VALUE_MAX + 1], revive[PS_VALUE_MAX + 1];  // [Gameplay] SupplyDrops, EnemyCopies, EnemyRevive
    char follow[PS_VALUE_MAX + 1], pursuit[PS_VALUE_MAX + 1];                           // v3.85 PS: [Gameplay] EnemyFollow, EnemyPursuit
    char diff[16];                                                                       // v3.85 PS: EASY / NORMAL / HARD / ANY ("-" = unknown)
    char rz[CN_RZ_N][PS_VALUE_MAX + 1];                                                 // [Randomizer] the eight switches
    DtTable dt;                                                                          // numbers, Fine Tune cells, the allocation
    unsigned sI[WT_N_MAX], sE[WT_N_MAX], sS[WT_N_MAX];                                   // the three share lists (basis points)
    int tilt;                                                                            // [SupplyWeights] ClassTilt (the preset leaves it)
} CnSet;
typedef struct { int changed; char a[24], b[24]; } CnLine;
typedef struct { CnLine line[CNP_N]; int nChanged; } CnDiff;
static void CnSetDefault(CnSet *c)  // the shipped defaults (a test's base; the game fills a CnSet from its live state)
{
    int j;
    memset(c, 0, sizeof *c);
    strcpy_s(c->supply, sizeof c->supply, "Normal"), strcpy_s(c->copies, sizeof c->copies, "Off"), strcpy_s(c->revive, sizeof c->revive, "By World");
    strcpy_s(c->follow, sizeof c->follow, "Monsters + Victims"), strcpy_s(c->pursuit, sizeof c->pursuit, "Normal"), strcpy_s(c->diff, sizeof c->diff, "-");
    for (j = 0; j < CN_RZ_N; ++j) strcpy_s(c->rz[j], sizeof c->rz[j], kCnRzDef[j]);
    DtInitDefault(&c->dt);  // v3.119.0 PRE
    memcpy(c->sI, WtDefaults(WT_ITEMS), sizeof(unsigned) * WT_N_ITEMS);
    memcpy(c->sE, WtDefaults(WT_ENEMIES), sizeof(unsigned) * WT_N_ENEMIES);
    memcpy(c->sS, WtDefaults(WT_SUPPLY), sizeof(unsigned) * WT_N_SUPPLY);
    c->tilt = 1;
}
static int CnWordKey(const char *v, char *out, size_t n)  // lower case, spaces out; the on / off spellings folded ("0" "no" "false" = off, "1" "yes" "true" = on)
{
    size_t k = 0;
    const char *p;
    for (p = v; *p && k + 1 < n; ++p)
        if (*p != ' ') out[k++] = (char)PsLower((unsigned char)*p);
    out[k] = 0;
    if (!strcmp(out, "0") || !strcmp(out, "no") || !strcmp(out, "false")) strcpy_s(out, n, "off");
    else if (!strcmp(out, "1") || !strcmp(out, "yes") || !strcmp(out, "true")) strcpy_s(out, n, "on");
    return (int)k;
}
static int CnWordEq(const char *a, const char *b)
{
    char x[PS_VALUE_MAX + 1], y[PS_VALUE_MAX + 1];
    CnWordKey(a, x, sizeof x), CnWordKey(b, y, sizeof y);
    return !strcmp(x, y);
}
static void CnUpper(const char *v, char *out, size_t n)  // "By World" -> "BY WORLD" (cut to n - 1)
{
    size_t k;
    for (k = 0; v[k] && k + 1 < n; ++k) out[k] = v[k] >= 'a' && v[k] <= 'z' ? (char)(v[k] - 32) : v[k];
    out[k] = 0;
}
// the chance per kill on Normal, averaged over the enemies that can drop (a row with a class): percent
static double CnMeanAny(const DtTable *t, const unsigned *s, int tilt, float mult)
{
    double p[DT_CELLS], sum = 0.0;
    unsigned h[WT_N_MAX] = { 0 };  // v3.105.0 EILEEN WPN: Henry's list alone, as the spawn lines below
    int r, rows = 0;
    memcpy(h, s, sizeof(unsigned) * WT_N_HENRY);
    for (r = 0; r < WT_N_ENEMIES; ++r) {
        if (kDtRowClass[r] == DTK_NONE) continue;
        sum += DtNominal(t, mult, r, h, tilt, p);
        ++rows;
    }
    return rows ? sum / rows * 100.0 : 0.0;
}
static int CnHandCount(const DtTable *t)
{
    int r, n = 0;
    for (r = 0; r < WT_N_ENEMIES; ++r) n += DtHandCount(t, r);  // v3.119.0 PRE: (not the default chances)
    return n;
}
static void CnWeightList(int list, const char *sect, const PsFile *pf, const unsigned *cur, unsigned *out)  // the file's keys over the current list
{
    static char buf[4096];
    unsigned len = 0;
    unsigned own[WT_N_MAX];
    unsigned long long h = 0;
    int e, i, any = 0;
    WtParseInfo wi;
    memcpy(own, cur, sizeof(unsigned) * (size_t)WtListN(list));
    for (i = 0; list != WT_ENEMIES && i < WT_N_HENRY; ++i) h += cur[i];
    for (i = WT_N_HENRY; h && h != WT_TOTAL && i < WtListN(list); ++i)  // v4.0.0 HUNDRED: a file without her keys brings Henry's 10000: hers on that scale
        own[i] = !cur[i] ? 0u : (unsigned)((cur[i] * (unsigned long long)WT_TOTAL + h / 2) / h), own[i] += cur[i] && !own[i];
    for (i = 0; i < WtListN(list); ++i) {
        char v[40];
        const char *val = NULL;
        int n;
        for (e = 0; e < pf->n; ++e)
            if (!PsICmp(kPkKeys[pf->e[e].pk].sect, sect) && !PsICmp(kPkKeys[pf->e[e].pk].key, WtKey(list, i))) val = pf->e[e].value;
        if (val) any = 1;
        else WtFormatValue(own[i], v, sizeof v), val = v;
        n = sprintf_s(buf + len, sizeof buf - len - 1, "%s=%s", WtKey(list, i), val);
        if (n <= 0) return;
        len += (unsigned)n + 1u;
    }
    buf[len] = 0;
    if (any) WtParse(list, buf, len, out, &wi);
}
static void CnPresetApply(const CnSet *cur, const PsFile *pf, CnSet *out)
{
    static char sT[8192], sR[2048], sF[PS_FINE_MAX + 4];
    unsigned lT = 0, lR = 0, lF;
    int e, r, anyT = 0, j;
    *out = *cur;
    for (e = 0; e < pf->n; ++e) {
        const PkKey *k = &kPkKeys[pf->e[e].pk];
        const char *v = pf->e[e].value;
        if (!PsICmp(k->sect, "Gameplay")) {
            if (!PsICmp(k->key, "SupplyDrops")) strcpy_s(out->supply, sizeof out->supply, v);
            else if (!PsICmp(k->key, "EnemyCopies")) strcpy_s(out->copies, sizeof out->copies, v);
            else if (!PsICmp(k->key, "EnemyRevive")) strcpy_s(out->revive, sizeof out->revive, v);
            else if (!PsICmp(k->key, "EnemyFollow")) strcpy_s(out->follow, sizeof out->follow, v);
            else if (!PsICmp(k->key, "EnemyPursuit")) strcpy_s(out->pursuit, sizeof out->pursuit, v);
        } else if (!PsICmp(k->sect, "Randomizer")) {  // v3.80 D5: an old file's switches still count
            for (j = 0; j < CN_RZ_N; ++j)
                if (!PsICmp(k->key, kCnRzKey[j]) && (pf->exact /* v3.103.0 CH */ || !PsKeepCur(k->sect, k->key, v, cur->rz[j]))) strcpy_s(out->rz[j], sizeof out->rz[j], v);  // v3.85 PS: Nightmare's rule
        }
    }
    if (pf->diff[0]) CnUpper(pf->diff, out->diff, sizeof out->diff);  // v3.85 PS: [Preset] Difficulty (a suggestion; nothing is written)
    CnWeightList(WT_ITEMS, "RandomizerItems", pf, cur->sI, out->sI);
    CnWeightList(WT_ENEMIES, "RandomizerEnemies", pf, cur->sE, out->sE);
    CnWeightList(WT_SUPPLY, "SupplyWeights", pf, cur->sS, out->sS);
    for (e = 0; e < pf->n; ++e) anyT |= !PsICmp(kPkKeys[pf->e[e].pk].sect, "DropTable");
    if (anyT || pf->dropSeen) {  // [DropTable] / [DropFine]: DtParseSections over the current rows with the file's lines over them
        DtParseInfo di;
        for (r = 0; r < DT_ROWS; ++r) {
            char v[96];
            const char *val = NULL;
            int n;
            for (e = 0; e < pf->n; ++e)
                if (!PsICmp(kPkKeys[pf->e[e].pk].sect, "DropTable") && !PsICmp(kPkKeys[pf->e[e].pk].key, DtRowKey(r))) val = pf->e[e].value;
            if (!val) DtFormatRow(cur->dt.num[r], v, sizeof v), val = v;
            n = sprintf_s(sT + lT, sizeof sT - lT - 1, "%s=%s", DtRowKey(r), val);
            if (n <= 0) break;
            lT += (unsigned)n + 1u;
        }
        sT[lT] = 0;
        if (pf->dropSeen) {
            lF = (unsigned)pf->fineLen;
            memcpy(sF, pf->fine, (size_t)lF + 2u);
        } else {
            lF = DtFormatFineSect(&cur->dt, NULL, 0, sF, sizeof sF);
        }
        DtParseSections(&out->dt, sT, lT, sF, lF, &di);
        memcpy(out->dt.rar, cur->dt.rar, sizeof out->dt.rar);  // (DtParseSections starts from the defaults)
    }
    if (pf->rarSeen) {  // v3.80 D4: the file's [DropRarity] replaces the whole allocation (a missing line = the default)
        DtTable d;
        DtInit(&d);
        for (e = 0; e < pf->n; ++e) {
            int n;
            if (PsICmp(kPkKeys[pf->e[e].pk].sect, "DropRarity")) continue;
            n = sprintf_s(sR + lR, sizeof sR - lR - 1, "%s=%s", kPkKeys[pf->e[e].pk].key, pf->e[e].value);
            if (n > 0) lR += (unsigned)n + 1u;
        }
        sR[lR] = 0;
        DtParseRarity(&d, sR, lR, NULL);
        memcpy(out->dt.rar, d.rar, sizeof out->dt.rar);
    }
}
static void CnCellOfLevel(const char *v, char *out, size_t n)  // SupplyDrops: OFF, X0.25, X0.5, X1, X2
{
    if (CnWordEq(v, "Off")) strcpy_s(out, n, "OFF");
    else if (CnWordEq(v, "Very Rare")) strcpy_s(out, n, "X0.25");  // v3.83 DS
    else if (CnWordEq(v, "Rare")) strcpy_s(out, n, "X0.5");
    else if (CnWordEq(v, "Normal")) strcpy_s(out, n, "X1");
    else if (CnWordEq(v, "Abundant")) strcpy_s(out, n, "X2");
    else CnUpper(v, out, n > 10 ? 10 : n);
}
static void CnFollowCell(const char *v, char *out, size_t n)  // v3.85 PS: EnemyFollow: OFF, MONSTERS, VICTIMS, BOTH
{
    if (CnWordEq(v, "Monsters + Victims")) strcpy_s(out, n, "BOTH");
    else if (CnWordEq(v, "Victims Only")) strcpy_s(out, n, "VICTIMS");
    else CnUpper(v, out, n > 10 ? 10 : n);
}
static void CnShareCell(char *out, size_t n, const char *name, unsigned bp)
{
    char b[24];
    _snprintf_s(b, sizeof b, _TRUNCATE, "%s %u %%", name, (bp + 50u) / 100u);
    if (strlen(b) > 9) _snprintf_s(b, sizeof b, _TRUNCATE, "%s %u%%", name, (bp + 50u) / 100u);
    _snprintf_s(out, n, _TRUNCATE, "%s", b);
}
// v3.81 G1: the real values of the list lines (an unchanged line shows them in both columns): the rarity allocation and the supply shares
// against the shipped ones, and the switches that are on
static const char *CnRarityWord(const CnSet *c)
{
    int i;
    for (i = 0; i < WT_N_ITEMS; ++i)
        if (c->dt.rar[i] != DtDefRar(i)) return "CUSTOM";  // v3.119.0 PRE
    for (i = 0; i < WT_N_SUPPLY; ++i)
        if (c->sS[i] != WtDefaults(WT_SUPPLY)[i]) return "CUSTOM";
    return "DEFAULT";
}
static int CnRzOn(const CnSet *c)
{
    char k[24];
    int i, n = 0;
    for (i = 0; i < CN_RZ_N; ++i) n += CnWordKey(c->rz[i], k, sizeof k) > 0 && !strcmp(k, "on");
    return n;
}
static void CnSetDiff(const CnSet *a, const CnSet *b, CnDiff *d)
{
    int i, g, cnt;
    CnLine *L;
    memset(d, 0, sizeof *d);
    L = &d->line[CNP_RATE];  // DROP RATE
    CnCellOfLevel(a->supply, L->a, sizeof L->a), CnCellOfLevel(b->supply, L->b, sizeof L->b);
    L->changed = !CnWordEq(a->supply, b->supply);
    L = &d->line[CNP_DROPS];  // ITEM DROPS: the mean chance per kill; N BY HAND when only Fine Tune cells differ
    {
        const double ma = CnMeanAny(&a->dt, a->sS, a->tilt, 1.0f), mb = CnMeanAny(&b->dt, b->sS, b->tilt, 1.0f);  // (at Normal: the Drop Rate line shows the rate)
        int numDiff = 0, ha = CnHandCount(&a->dt), hb = CnHandCount(&b->dt), cellDiff = 0;
        char ta[24], tb[24];
        _snprintf_s(ta, sizeof ta, _TRUNCATE, "%.1f %%", ma), _snprintf_s(tb, sizeof tb, _TRUNCATE, "%.1f %%", mb);
        for (i = 0; i < WT_N_ENEMIES; ++i)
            for (g = 0; g < DTG_N; ++g) numDiff |= a->dt.num[i][g] != b->dt.num[i][g];
        for (i = 0; i < WT_N_ENEMIES; ++i)
            for (g = 0; g < DT_CELLS; ++g) cellDiff |= a->dt.cell[i][g] != b->dt.cell[i][g];
        L->changed = numDiff || cellDiff || strcmp(ta, tb);
        if (!numDiff && cellDiff && ha + hb) {
            _snprintf_s(L->a, sizeof L->a, _TRUNCATE, ha < 10 ? "%d BY HAND" : "%d HAND", ha);
            _snprintf_s(L->b, sizeof L->b, _TRUNCATE, hb < 10 ? "%d BY HAND" : "%d HAND", hb);
        } else {
            strcpy_s(L->a, sizeof L->a, ta), strcpy_s(L->b, sizeof L->b, tb);
        }
    }
    L = &d->line[CNP_RARITY];  // ITEM RARITY: items whose rarity or share differ
    for (i = 0, cnt = 0; i < WT_N_ITEMS; ++i) cnt += a->dt.rar[i] != b->dt.rar[i] || a->sS[i] != b->sS[i];
    L->changed = cnt > 0;
    {
        const char *wa = CnRarityWord(a), *wb = CnRarityWord(b);
        if (L->changed && !strcmp(wa, wb)) {
            strcpy_s(L->a, sizeof L->a, "-");
            _snprintf_s(L->b, sizeof L->b, _TRUNCATE, "%d ITEMS", cnt);
        } else {
            strcpy_s(L->a, sizeof L->a, wa), strcpy_s(L->b, sizeof L->b, wb);
        }
    }
    {  // v3.106.0 CHP: ENEMY SPAWNS: monsters and victims (story ghosts count as victims), in whole percent: "60 M 40 V"
        const WtMask gm = CnGroupMask(CNG_GHOST);
        const unsigned va = CnGroupSum(a->sE, WT_N_ENEMIES, WT_ALL(WT_N_ENEMIES), gm), vb = CnGroupSum(b->sE, WT_N_ENEMIES, WT_ALL(WT_N_ENEMIES), gm);
        const unsigned pa = (va + 50) / 100, pb = (vb + 50) / 100;
        L = &d->line[CNP_ESPAWN];
        cnt = CnShareDiff(a->sE, b->sE, WT_N_ENEMIES);
        L->changed = cnt > 0;
        _snprintf_s(L->a, sizeof L->a, _TRUNCATE, "%u M %u V", 100 - pa, pa), _snprintf_s(L->b, sizeof L->b, _TRUNCATE, "%u M %u V", 100 - pb, pb);
        if (cnt && pa == pb) strcpy_s(L->a, sizeof L->a, "-"), _snprintf_s(L->b, sizeof L->b, _TRUNCATE, "%d CHANGE", cnt);  // (enemies, not items; 9 characters)
    }
    {  // WORLD ITEMS: the group that moves most and its share
        static const int kG[3] = { CNG_HEAL, CNG_AMMO, CNG_WEAPON };
        static const char *const kN[3] = { "HEAL", "AMMO", "WEAP" };
        const unsigned *sa = a->sI, *sb = b->sI;
        const int n = WtListN(WT_ITEMS);
        unsigned best = 0, ba = 0, bb = 0;
        int bi = -1, j;
        L = &d->line[CNP_ISPAWN];
        cnt = CnShareDiff(sa, sb, n);
        L->changed = cnt > 0;
        if (!L->changed) {  // v3.81 G1: the real value in both columns: the weapons' share of the items
            // v3.105.0 EILEEN WPN: Henry's list alone (a preset does not carry hers): the same numbers whoever is played
            CnShareCell(L->a, sizeof L->a, kN[2], CnGroupSum(sa, n, WT_ALL(n) & ~WT_HERS_MASK, CnGroupMask(kG[2]))), strcpy_s(L->b, sizeof L->b, L->a);
        } else {
            for (j = 0; j < 3; ++j) {
                const unsigned x = CnGroupSum(sa, n, WT_ALL(n) & ~WT_HERS_MASK, CnGroupMask(kG[j])), y = CnGroupSum(sb, n, WT_ALL(n) & ~WT_HERS_MASK, CnGroupMask(kG[j]));
                const unsigned dl = x > y ? x - y : y - x;
                if (dl > best) best = dl, bi = j, ba = x, bb = y;
            }
            if (bi >= 0) {
                CnShareCell(L->a, sizeof L->a, kN[bi], ba), CnShareCell(L->b, sizeof L->b, kN[bi], bb);
            } else {
                strcpy_s(L->a, sizeof L->a, "-");
                _snprintf_s(L->b, sizeof L->b, _TRUNCATE, "%d ITEMS", cnt);
            }
        }
    }
    L = &d->line[CNP_COPIES];
    CnUpper(a->copies, L->a, sizeof L->a), CnUpper(b->copies, L->b, sizeof L->b);
    L->changed = !CnWordEq(a->copies, b->copies);
    L = &d->line[CNP_FOLLOW];  // v3.85 PS: DOOR CHASE
    CnFollowCell(a->follow, L->a, sizeof L->a), CnFollowCell(b->follow, L->b, sizeof L->b);
    L->changed = strcmp(L->a, L->b) != 0;
    L = &d->line[CNP_PURSUIT];  // v3.85 PS: PURSUIT (a cell holds 9 letters: v3.85 CAL2: RELENTLESS (10) reads HUNTING there; the row shows the whole word)
    CnUpper(a->pursuit, L->a, 10), CnUpper(b->pursuit, L->b, 10);
    if (!strcmp(L->a, "RELENTLES") || !_stricmp(a->pursuit, "relentless")) strcpy_s(L->a, sizeof L->a, "HUNTING");
    if (!strcmp(L->b, "RELENTLES") || !_stricmp(b->pursuit, "relentless")) strcpy_s(L->b, sizeof L->b, "HUNTING");
    L->changed = !CnWordEq(a->pursuit, b->pursuit);
    L = &d->line[CNP_REVIVE];
    CnUpper(a->revive, L->a, sizeof L->a), CnUpper(b->revive, L->b, sizeof L->b);
    L->changed = !CnWordEq(a->revive, b->revive);
    L = &d->line[CNP_DIFF];  // v3.85 PS: DIFFICULTY: the running game's against the preset's suggestion (outside a game / ANY: the other column's
    // word in both); marked when they differ, never counted in nChanged (nothing is written: the game keeps its level in the save)
    strcpy_s(L->a, sizeof L->a, strcmp(a->diff, "-") ? a->diff : b->diff), strcpy_s(L->b, sizeof L->b, strcmp(b->diff, "ANY") && strcmp(b->diff, "-") ? b->diff : L->a);
    L->changed = strcmp(L->a, L->b) != 0;
    L = &d->line[CNP_RANDO];  // RANDOMIZER: switches that differ (only an old preset or pack carries them)
    for (i = 0, cnt = 0; i < CN_RZ_N; ++i) cnt += !CnWordEq(a->rz[i], b->rz[i]);
    L->changed = cnt > 0;
    if (L->changed && CnRzOn(a) == CnRzOn(b)) {
        strcpy_s(L->a, sizeof L->a, "-");
        _snprintf_s(L->b, sizeof L->b, _TRUNCATE, "%d CHANGE", cnt);
    } else {
        _snprintf_s(L->a, sizeof L->a, _TRUNCATE, "%d ON", CnRzOn(a)), _snprintf_s(L->b, sizeof L->b, _TRUNCATE, "%d ON", CnRzOn(b));
    }
    for (i = 0; i < CNP_N; ++i) d->nChanged += d->line[i].changed != 0 && i != CNP_DIFF;  // v3.85 PS: the settings a load writes (DIFFICULTY is not one)
}
// the settings in use against a preset's text: the file is parsed by PsParse (as PsApplyCore does), applied over the set, compared
static void CnPresetDiff(const CnSet *cur, const PsFile *pf, CnDiff *d)
{
    static CnSet after;
    CnPresetApply(cur, pf, &after);
    CnSetDiff(cur, &after, d);
}
// the table's input. mode 0 = before the choice (NOW / the preset), 1 = after the first Enter, 2 = after a load (BEFORE / NOW; d = the diff
// made just before the load). name = the preset's name upper case. title is the caller's (static); rev = graph_sim.h GrIn.rev (the texts are pointers).
#define CN_TABLE_W 472.0f  // wider than the other graphs: cell B starts at x + 348 and needs 130 pixels (graph_sim.h GrTable)
#define CN_TABLE_X 20.0f
static void CnFillTable(GrIn *g, const CnDiff *d, int mode, const char *name, float x, float y, float w, float h, char *title, size_t titleN, int rev)
{
    int i;
    memset(g, 0, sizeof *g);
    g->style = GR_TABLE, g->n = CNP_N;
    g->scale = (float)((CNP_N + 2) * PERF_LINE_H * 2) <= h ? 2 : 1;  // v3.85 PS: twelve lines fit 182 pixels only at single size (V385_PRESETS G1)
    g->x = x, g->y = y, g->w = w, g->h = h, g->rev = rev;
    for (i = 0; i < CNP_N; ++i) {
        g->e[i].name = kCnPLine[i];
        g->e[i].group = kCnPGroup[i];
        g->e[i].flags = d->line[i].changed ? GR_HAND : GR_DIM;
        g->cellA[i] = d->line[i].a;
        g->cellB[i] = d->line[i].b;  // v3.81 G1: both columns are real values (graph_sim.h GrTable draws an unchanged line dim, "= value")
    }
    g->head[0] = "YOURS", g->head[1] = name;  // v3.81 G1: always your settings against the preset; after a load d is recomputed (all equal)
    if (mode == 2) _snprintf_s(title, titleN, _TRUNCATE, "%s LOADED - NOW IN USE", name);
    else if (mode == 1) _snprintf_s(title, titleN, _TRUNCATE, "ENTER AGAIN LOADS %s", name);
    else if (d->nChanged) _snprintf_s(title, titleN, _TRUNCATE, "%s WOULD CHANGE %d OF %d", name, d->nChanged, CNP_N - 1);  // v3.85 PS: 11 settings (DIFFICULTY is a hint)
    else _snprintf_s(title, titleN, _TRUNCATE, "%s MATCHES YOUR SETTINGS", name);
    g->title = title;
}
#endif
