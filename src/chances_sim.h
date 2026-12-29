// v3.78 CH378 (staging\v378\PLAN_RANDOMIZER_378.md section 5): the Chances pages, pure (no game memory, no Windows).
//  - the four share rows' group step (CnGroupStep: one record, two rows: the weights lists are the only store),
//  - the picker / number steps (CnWrap, CnStepVal) and their texts (CnFmtPct),
//  - the graph's input (CnFillGraph: GrIn of graph_sim.h from a drop table row, or the whole table as a matrix),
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

enum { CNG_GHOST, CNG_HEAL, CNG_AMMO, CNG_WEAPON, CNG_RWEAPON, CNG_N };  // v3.80 G2: CNG_RWEAPON = Item Rarity's All Weapons (the same 25 weapons, in the Supply Weights list)
#define CN_SHARE_BP 50   // a share row's step: 0.5 % of the list
#define CN_NUM_STEP 50   // an Enemy Drops number's step: 0.05 % (thousandths of a percent)
#define CN_CELL_STEP 10  // Fine Tune's step: 0.01 %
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
#define CN_PICK_N 5  // Enemy Drops' Rarity picker: Common, Uncommon, Rare, Legendary, Mythic (= WTD_COMMON .. WTD_MYTHIC; not stored)

// the list a share row edits, and its members' mask
static int CnGroupList(int g) { return g == CNG_GHOST ? WT_ENEMIES : g == CNG_RWEAPON ? WT_SUPPLY : WT_ITEMS; }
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
    } else if (g == CNG_WEAPON || g == CNG_RWEAPON) {
        for (i = 0; i < WT_N_ITEMS; ++i)
            if (kWtItems[i].flags & WTF_WEAPON) m |= WT_BIT(i);
    }
    return m;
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
// One step of deltaBp (signed) on the group's effective share. s = the stored shares (edited in place), E = the eligible
// entries, G = the group (only members in E count). The members keep their own ratios, the other eligible entries refit by
// theirs (each on entry keeps >= 1 bp, zeros stay zero); an all-zero group takes a rise evenly over its eligible members. The
// entries outside E never change and the sum over E stays what it was. Returns WTE_MOVED / WTE_GREY (no eligible member) /
// WTE_CLAMP (the end of the range: nothing moved) / WTE_BAD.
static int CnGroupStep(unsigned *s, int n, WtMask E, WtMask G, int deltaBp)
{
    unsigned e[64], part[64], out[64], F = 0, gs = 0, target, nzG = 0, nzO = 0, restBp;
    unsigned long long w[64];
    long tl;
    int j, anyOn;
    if (n <= 0 || n > 64 || !deltaBp) return WTE_BAD;
    G &= E;
    if (!G) return WTE_GREY;
    for (j = 0; j < n; ++j)
        if (E >> j & 1u) F += s[j];
    anyOn = WtEffective(s, n, E, e);
    for (j = 0; j < n; ++j) {
        if (!(E >> j & 1u) || !anyOn) continue;
        if (G >> j & 1u) gs += e[j], nzG += e[j] != 0;
        else nzO += e[j] != 0;
    }
    if (deltaBp < 0 && (!gs || !nzO)) return WTE_CLAMP;  // nothing to lower, or nothing else on to take the freed share
    tl = (long)gs + (long)deltaBp;
    target = tl <= 0 ? 0u : (unsigned)tl;
    if (target > WT_TOTAL - nzO) target = WT_TOTAL - nzO;  // every other on entry keeps >= 1 bp
    if (target == gs) return WTE_CLAMP;
    restBp = WT_TOTAL - target;
    for (j = 0; j < n; ++j) out[j] = 0;
    for (j = 0; j < n; ++j) w[j] = (G >> j & 1u) ? (gs ? e[j] : 1u) : 0;  // the group: its ratios (all zero: evenly)
    if (target) {
        if (gs && target < nzG) WtApportion64(target, w, n, part);
        else WtApportionMin1(target, w, n, part);
        for (j = 0; j < n; ++j) out[j] += (G >> j & 1u) ? part[j] : 0;
    }
    for (j = 0; j < n; ++j) w[j] = (E >> j & 1u) && !(G >> j & 1u) && anyOn ? e[j] : 0;  // the others: their ratios
    if (restBp && nzO) {
        WtApportionMin1(restBp, w, n, part);
        for (j = 0; j < n; ++j) out[j] += (E >> j & 1u) && !(G >> j & 1u) ? part[j] : 0;
    }
    // stored shares: the new effective values scaled to F (what the eligible entries held), the others untouched
    for (j = 0; j < n; ++j) w[j] = (E >> j & 1u) ? out[j] : 0;
    WtApportionMin1(F ? F : WT_TOTAL, w, n, part);
    for (j = 0; j < n; ++j)
        if (E >> j & 1u) s[j] = part[j];
    return WTE_MOVED;
}
// v3.85 fix 1 (Codex pass 1, finding 1): the group step of a share row WITH the 100 % clamp. Only the Supply list feeds the drop rows
// (CnGroupList: All Weapons on Item Rarity); for it fits(old, new, tilt) decides (the game: dtstore.inc DtShareStepFits, the same check
// as the Supply Weights page's WtEdit; the tests: DtSharesFit on a test table). A refused step is undone byte for byte and returns
// WTE_CLAMP (CnStep returns 0: the row buzzes). The Item Types / Enemy Types lists (Healing, Ammo, Weapons, Ghosts) are not drop rows.
typedef int (*CnFitFn)(const unsigned *sOld, const unsigned *sNew, int tilt);
static int CnGroupStepFit(unsigned *s, int list, int n, WtMask E, WtMask G, int deltaBp, CnFitFn fits, int tilt)
{
    unsigned before[64];
    int r;
    if (n <= 0 || n > 64) return WTE_BAD;
    memset(before, 0, sizeof before);
    memcpy(before, s, sizeof(unsigned) * (size_t)n);
    r = CnGroupStep(s, n, E, G, deltaBp);
    if (r == WTE_MOVED && list == WT_SUPPLY && fits && !fits(before, s, tilt)) {
        memcpy(s, before, sizeof(unsigned) * (size_t)n);
        r = WTE_CLAMP;
    }
    return r;
}

// ---------------------------------------------------------------- pickers and numbers
static int CnWrap(int i, int dir, int n) { return n <= 0 ? 0 : ((i + dir) % n + n) % n; }
// thousandths of a percent: the value `ticks` steps of `unit` from cur in direction dir, on the grid of the unit (a value off the
// grid first lands on it), kept in 0 .. DT_MAX
static int CnStepVal(int cur, int dir, int ticks, int unit)
{
    long v;
    if (unit <= 0 || ticks <= 0 || !dir) return cur;
    if (dir > 0) v = ((long)cur / unit + ticks) * unit;
    else v = (((long)cur + unit - 1) / unit - ticks) * unit;
    return v < 0 ? 0 : v > DT_MAX ? DT_MAX : (int)v;
}
// v3.79 R1: the key -> step decision of the number rows. WtRepStep returns a SIGNED count of tenths (Left = negative), CnStepVal wants the
// direction in `dir` and a MAGNITUDE in `ticks`; passing the signed count on made Left a no-op (buzzer). CnTicks is the magnitude; CnStepSigned
// is what CnStep does for a number row (cur -> the next value), CnShareBp the signed basis points of one group-share step.
static int CnTicks(int pts) { return pts < 0 ? -pts : pts; }
static int CnStepSigned(int cur, int dir, int pts, int unit) { return CnStepVal(cur, dir, CnTicks(pts), unit); }
static int CnShareBp(int dir, int pts) { return dir * CN_SHARE_BP * CnTicks(pts); }  // v3.83 RZ: pts = the hold's steps of 0.5 % (was: 5 steps once the tenths reached 50)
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
// does any item with a share above 0 hold rarity g (WTD_*)? s = the 34 stored supply shares. Chance on Enemy Drops greys without one.
static int CnRarHeld(const DtTable *t, const unsigned *s, int g)
{
    int i;
    for (i = 0; i < DT_CELLS; ++i)
        if (s[i] > 0 && DtRar(t->rar, i) == g) return 1;
    return 0;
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
// hand-set cells, rest = no item, title "<Enemy>  C 11.45  U 0.5  R 0.05  L 0  M 0" (v3.80 G2). style Tiles = the matrix
// of the 21 enemies x 34 items with the picked enemy's row (and the picked item's column when sel >= 0) lit.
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
// v3.84 RM (item 4): the ini words of the Graph rows. Pie is the default of every chart page. A missing key and the stored word Bars (written by
// v3.78 to v3.83 for the untouched default AND for a chosen bar chart: not told apart) both read as Pie; a deliberately chosen bar chart is stored
// as the new word Strips. Strip, Tiles, Odds and Pie are kept as written. Nothing in an existing ini is rewritten until the player changes the row.
static const char *const kCnIniStyleWord[GR_STYLES] = { "Strips", "Pie", "Strip", "Tiles", "Odds" };  // index = GR_BARS .. GR_ODDS
static int CnStyleFromIni(const char *w)  // an ini word (or NULL = key missing) -> GR_*; Bars, empty, unknown: Pie
{
    int i;
    if (!w) return GR_PIE;
    for (i = 0; i < GR_STYLES; ++i)
        if (!_stricmp(w, kCnIniStyleWord[i])) return i;
    return GR_PIE;
}
static const char *CnIniStyleWord(int st) { return kCnIniStyleWord[(unsigned)st < GR_STYLES ? st : GR_PIE]; }
// v3.84 RM (item 5): Fine Tune's Item value is the item's name alone (the "Ampoule - Rare" suffix is gone; the line under the row says the rarity)
// v3.84 RM (item 11): Item Rarity's Rarity row line: "Set Torch to Any Kill class." (longest: 4 + 18 + 4 + 9 + 7 = 42 characters, at most 52)
static void CnRarityLine(const char *item, const char *word, char *b, size_t n)
{
    _snprintf_s(b, n, _TRUNCATE, "Set %s to %s class.", item ? item : "", word ? word : "");
}
// v3.81 G3: Fine Tune's Chance line (<= 52): the chance per kill at the Drop Rate in use. pct = percent at that rate (DtNominal at mult * 100)
static void CnChanceLine(double pct, float mult, int hand, char *b, size_t n)
{
    char a[24];
    long odds;
    if (mult <= 0.0f) {
        _snprintf_s(b, n, _TRUNCATE, "Drop Rate Off: no drops.");
        return;
    }
    if (!(pct > 0.0)) {
        _snprintf_s(b, n, _TRUNCATE, "At x%g: it never drops here.", (double)mult);
        return;
    }
    if (pct > 100.0) pct = 100.0;
    CnFmtPct((int)(pct * 1000.0 + 0.5), 0, a, sizeof a);
    odds = (long)(100.0 / pct + 0.5);
    if (odds < 1) odds = 1;
    if (mult == 1.0f) _snprintf_s(b, n, _TRUNCATE, "Per kill: %s, 1 in %ld.%s", a, odds, hand ? " * = yours." : "");
    else _snprintf_s(b, n, _TRUNCATE, "At x%g: %s per kill, 1 in %ld.%s", (double)mult, a, odds, hand ? " * = yours." : "");
}
// v3.81 G3: the two-press confirm of Reset This Enemy: the same arm / gap rules as the Preset row (CnPresetArmFrame / CnPresetEnterAct)
#define CN_RESET_ARM_MS 6000
// v3.81 G3: the hold's ramp on Fine Tune's Chance (0.01 % a step is 10 000 steps for the range): the tick count x5 after 1.2 s, x25 after 2.5 s.
// v3.83 RZ: no longer used by CnRowInput (the ramp is holdrep_sim.h's HrDue, in the row's own step, capped after); kept for its test.
static int CnCellRamp(unsigned heldMs) { return heldMs >= 2500u ? 25 : heldMs >= 1200u ? 5 : 1; }

// ---------------------------------------------------------------- v3.82 FT: Fine Tune's Enemy, Item Filter and Tuning rows (all pure)
// Item Filter (not stored): All Items / Can Drop / Can't Drop (v3.84 RM; was Set by Hand). Can Drop = the item is not grey on the weight rows' reasons (WtGreyWhy(WT_SUPPLY, i) == 0)
// AND its chance for this enemy is above 0. Can't Drop = every other item. The masks are built by chances.inc (CnFilterMasks) from the
// game's state; everything below works on them.
enum { CNF_ALL, CNF_CAN, CNF_CANT, CNF_N };  // v3.84 RM (item 7): Set by Hand became Can't Drop
enum { CNT_COPY, CNT_PASTE, CNT_FAMILY, CNT_N };  // the Tuning row's values (an action on Enter)
static int CnFilterPass(int f, int i, WtMask can, WtMask hand)
{
    if (i < 0 || i >= WT_N_ITEMS) return 0;
    if (f == CNF_CAN) return (int)(can >> i & 1u);
    if (f == CNF_CANT) return !(can >> i & 1u);  // v3.84 RM: the exact complement of Can Drop over the 34 items (hand is unused now)
    return 1;
}
// the next passing item from cur in direction dir (+1 / -1), wrapping over the 34; the item itself comes last (it is returned when it is the
// only one that passes). -1 = no item passes (the caller keeps cur and refuses the step).
static int CnFilterNext(int f, int cur, int dir, WtMask can, WtMask hand)
{
    int k;
    if (cur < 0 || cur >= WT_N_ITEMS) cur = 0;
    if (dir != -1) dir = 1;
    for (k = 1; k <= WT_N_ITEMS; ++k) {
        const int j = CnWrap(cur + dir * k, 0, WT_N_ITEMS);
        if (CnFilterPass(f, j, can, hand)) return j;
    }
    return -1;
}
// the item to show after the filter or the enemy changed: cur when it passes, else the next passing item forward; cur when none passes
static int CnFilterSettle(int f, int cur, WtMask can, WtMask hand)
{
    int n;
    if (CnFilterPass(f, cur, can, hand)) return cur;
    n = CnFilterNext(f, cur, 1, can, hand);
    return n < 0 ? cur : n;
}
// v3.82 fix FT-01: the operations that change the shown enemy's chances. A Chance edit keeps the item (the player is still holding the
// edit); Reset Item, Reset This Enemy and a paste settle it at once
enum { CNOP_CHANCE, CNOP_RESET_ITEM, CNOP_RESET_ENEMY, CNOP_PASTE_HERE, CNOP_PASTE_FAMILY };
static int CnFilterAfterOp(int op, int f, int cur, WtMask can, WtMask hand)
{
    return op == CNOP_CHANCE ? cur : CnFilterSettle(f, cur, can, hand);
}
// the masks from the 34 items' reasons (why[i] = WtGreyWhy(WT_SUPPLY, i), 0 = live), their chances at this enemy (p[i], any unit) and the
// enemy's cells
static void CnFilterMasks(const DtTable *t, int row, const int *why, const double *p, WtMask *can, WtMask *hand)
{
    int i;
    *can = 0, *hand = 0;
    for (i = 0; i < WT_N_ITEMS; ++i) {
        if (!why[i] && p[i] > 0.0) *can |= WT_BIT(i);
        if (row >= 0 && row < DT_ROWS && t->cell[row][i] >= 0) *hand |= WT_BIT(i);
    }
}
// the Enemy row's value: "Hummer (3 set)" when the name is at most CN_ENEMY_SET_NAME characters and the enemy has items set by hand, else the
// name alone (every name fits the Chances arrow room; with the count the 16 short names still do: tools\valbox_check.py)
#define CN_ENEMY_SET_NAME 10
static void CnEnemyValueText(const char *name, int nSet, char *b, size_t n)
{
    if (name && nSet > 0 && strlen(name) <= (size_t)CN_ENEMY_SET_NAME) _snprintf_s(b, n, _TRUNCATE, "%s (%d set)", name, nSet);
    else _snprintf_s(b, n, _TRUNCATE, "%s", name ? name : "");
}
// the Enemy row's line: how many items this enemy has set by hand
static void CnEnemyLine(int nSet, char *b, size_t n)
{
    if (nSet <= 0) _snprintf_s(b, n, _TRUNCATE, "No items set by hand.");
    else if (nSet == 1) _snprintf_s(b, n, _TRUNCATE, "1 item set by hand.");
    else _snprintf_s(b, n, _TRUNCATE, "%d items set by hand.", nSet);
}
// the Tuning row: why the shown value cannot act now (0 = it can; the row dims, the line says it). clipSrc = the copied enemy (-1 none), row =
// the enemy shown, nFamily = DtFamilyRows(row, ...). Copy always can.
#define CN_TUNE_OK 0
#define CN_TUNE_NO_CLIP 1
#define CN_TUNE_SAME 2
#define CN_TUNE_NO_FAMILY 3
static int CnTuneWhy(int value, int clipSrc, int row, int nFamily)
{
    if (value == CNT_COPY) return CN_TUNE_OK;
    if (clipSrc < 0) return CN_TUNE_NO_CLIP;
    if (value == CNT_PASTE && clipSrc == row) return CN_TUNE_SAME;
    if (value == CNT_FAMILY && nFamily < 2) return CN_TUNE_NO_FAMILY;
    return CN_TUNE_OK;
}
// the two-press confirm of a paste (the Preset row's rules: CnPresetArmFrame / CnPresetEnterAct). The arm key names the enemy and the value, so
// another enemy or value starts over: 0 = no arm. A paste here needs the second press only when it would overwrite hand-set cells; to the family always.
static int CnTuneKey(int row, int value) { return 1 + row * CNT_N + value; }
static int CnTuneNeedsConfirm(int value, int loses) { return value == CNT_FAMILY || (value == CNT_PASTE && loses > 0); }

// v3.81 G3: the 34 items in four sections under the bars: healing (Drink, Ampoule, Kit), ammo (three), charms and tools (Candle, Medallion,
// Sword), then every weapon (the first WTF_WEAPON entry starts it). The list order is fixed (kWtItems), the three supply sections are 3 each.
static void CnSetSections(GrIn *g)
{
    int i, w0 = 0;
    for (i = 0; i < WT_N_ITEMS; ++i)
        if (kWtItems[i].flags & WTF_WEAPON) {
            w0 = i;
            break;
        }
    if (w0 < 9) return;  // (the order changed: no headers rather than wrong ones)
    g->nSect = 4;
    g->sect[0] = "HEAL", g->sect[1] = "AMMO", g->sect[2] = "CHARMS", g->sect[3] = "WEAPONS";
    g->sectAt[0] = 0, g->sectAt[1] = 3, g->sectAt[2] = 6, g->sectAt[3] = w0;
}
// v3.85 CAL2 (NOTES_SH "Not covered"): elig = the items that can drop now, the SAME mask Item Rarity uses (WtShownCache.E; WT_ALL = every item): an
// item outside it shows 0 and dim (bars / pie / tiles alike) and its part is in No Drop, as the game roll gives it. CnFillGraph = every item eligible.
static void CnFillGraphE(GrIn *g, const DtTable *t, int row, int sel, int style, const unsigned *s, int tilt, WtMask elig, float x, float y, float w,
                         float h, char *title, size_t titleN, float mult)
{
    double p[DT_CELLS], any;
    int i, r;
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
    if (style == GR_BARS) CnSetSections(g);  // v3.81 G3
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
    if (style == GR_TILES) {  // the matrix: every enemy of the page against every item
        g->rows = WT_N_ENEMIES, g->cols = DT_CELLS, g->selRow = row, g->selCol = sel;
        for (r = 0; r < WT_N_ENEMIES; ++r) {
            double q[DT_CELLS];
            DtNominal(t, mult, r, s, tilt, q);
            for (i = 0; i < DT_CELLS; ++i)
                if (!(elig >> i & 1u)) q[i] = 0.0;
            g->rowName[r] = kCnEnemyName[r];
            for (i = 0; i < DT_CELLS; ++i) g->m[r][i] = q[i] * 100.0;
        }
    } else {
        g->sel = sel;
    }
}
static void CnFillGraph(GrIn *g, const DtTable *t, int row, int sel, int style, const unsigned *s, int tilt, float x, float y, float w,
                        float h, char *title, size_t titleN, float mult)
{
    CnFillGraphE(g, t, row, sel, style, s, tilt, WT_ALL(DT_CELLS), x, y, w, h, title, titleN, mult);
}
// ---------------------------------------------------------------- v3.80 G2: Item Rarity's graph
// Every item coloured by its rarity (the stored allocation), its size = its part of an average kill's drops: DtNominal at mult 1 averaged over
// the enemies that can drop (a row with a class). sel = the picked item (-1 none). Tiles = the list mode (no matrix). title = static buffer.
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
    if (g->n != DT_CELLS || g->rows) return;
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
// ---------------------------------------------------------------- v3.78 CH378b: Item Spawns / Enemy Spawns
// The list's shares as a graph: the values are the shown tenths (WtShownCache.t: percent of the list x 10) as percents, the groups the
// five item pages (Supplies, Melee, Long Clubs, Short Clubs, Others) / the three enemy groups (Monsters, Victims, Story Ghosts),
// GR_DIM on the entries the menu greys now (not in E), sel = the picked entry, no rest. Tiles = list mode (rows 0).
// list = WT_ITEMS or WT_ENEMIES; tenths[n]; title = a string that stays valid (static).
static const char *const kCnItemGroupName[WTG_N] = { "Supplies", "Melee", "Long Clubs", "Short Clubs", "Others" };
static const char *const kCnEnemyGroupName[WTEG_N] = { "Monsters", "Victims", "Story Ghosts" };
static void CnFillSpawnGraph(GrIn *g, int list, const unsigned *tenths, WtMask E, int sel, int style, float x, float y, float w, float h,
                             const char *title)
{
    const int n = list == WT_ENEMIES ? WT_N_ENEMIES : WT_N_ITEMS;
    int i;
    memset(g, 0, sizeof *g);
    g->style = style;
    g->x = x, g->y = y, g->w = w, g->h = h, g->scale = 1;
    if (list == WT_ENEMIES) {
        for (i = 0; i < WTEG_N; ++i) g->groupName[i] = kCnEnemyGroupName[i];
    } else {
        for (i = 0; i < WTG_N; ++i) g->groupName[i] = kCnItemGroupName[i];
    }
    g->n = n;
    for (i = 0; i < n; ++i) {
        g->e[i].v = (double)tenths[i] / 10.0;
        g->e[i].group = list == WT_ENEMIES ? kWtEnemies[i].group : kWtItems[i].group;
        g->e[i].flags = (E >> i & 1u) ? 0u : GR_DIM;
        g->e[i].name = list == WT_ENEMIES ? kCnEnemyName[i] : kCnItemName[i];
    }
    g->sel = sel >= 0 && sel < n ? sel : -1;
    g->rest = 0.0;
    g->title = title;
}

// ---------------------------------------------------------------- v3.80 G3: the preset overview (LAYOUT_380 section 4)
// CnSet = the settings a preset can change, as the game holds them. CnPresetApply(cur, pf) = what they would be after the load: it
// goes through the SAME parse the load uses (PsParse's PsFile: its key whitelist, DtParseSections, DtParseRarity, WtParse), and
// only overlays the file's keys on cur (a key the file does not carry keeps cur's value, as the ini does). CnSetDiff compares two sets
// into the twelve lines (v3.85 PS: + VICTIMS, DOOR CHASE, PURSUIT, DIFFICULTY). Cells are at most 9 characters (graph_sim.h GrTable); a list
// line shows "-" under NOW.
enum { CNP_RATE, CNP_DROPS, CNP_RARITY, CNP_ISPAWN, CNP_ESPAWN, CNP_VICT, CNP_COPIES, CNP_FOLLOW, CNP_PURSUIT, CNP_REVIVE, CNP_DIFF, CNP_RANDO, CNP_N };
static const char *const kCnPLine[CNP_N] = { "DROP RATE", "ENEMY DROPS", "ITEM RARITY", "ITEM SPAWNS", "ENEMY SPAWNS", "VICTIMS", "EXTRA ENEMIES",
                                             "DOOR CHASE", "PURSUIT", "ENEMIES RETURN", "DIFFICULTY", "RANDOMIZER" };
static const int kCnPGroup[CNP_N] = { 4, 0, 5, 3, 2, 2, 2, 2, 2, 2, 4, 1 };  // the marker colours (graph groups)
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
    DtInit(&c->dt);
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
    for (r = 0; r < WT_N_ENEMIES; ++r) n += DtCellCount(t, r);
    return n;
}
static void CnWeightList(int list, const char *sect, const PsFile *pf, const unsigned *cur, unsigned *out)  // the file's keys over the current list
{
    static char buf[4096];
    unsigned len = 0;
    int e, i, any = 0;
    WtParseInfo wi;
    for (i = 0; i < WtListN(list); ++i) {
        char v[40];
        const char *val = NULL;
        int n;
        for (e = 0; e < pf->n; ++e)
            if (!PsICmp(kPkKeys[pf->e[e].pk].sect, sect) && !PsICmp(kPkKeys[pf->e[e].pk].key, WtKey(list, i))) val = pf->e[e].value;
        if (val) any = 1;
        else WtFormatValue(cur[i], v, sizeof v), val = v;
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
    static DtTable def;
    int i;
    DtInit(&def);
    for (i = 0; i < WT_N_ITEMS; ++i)
        if (c->dt.rar[i] != def.rar[i]) return "CUSTOM";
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
    L = &d->line[CNP_DROPS];  // ENEMY DROPS: the mean chance per kill; N BY HAND when only Fine Tune cells differ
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
        if (!numDiff && cellDiff) {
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
    for (g = 0; g < 2; ++g) {  // ITEM SPAWNS, ENEMY SPAWNS: the group that moves most and its share
        static const int kG[2][3] = { { CNG_HEAL, CNG_AMMO, CNG_WEAPON }, { CNG_GHOST, -1, -1 } };
        static const char *const kN[2][3] = { { "HEAL", "AMMO", "WEAP" }, { "VICT", "", "" } };  // v3.81 G1: All Ghosts -> All Victims
        const int list = g ? WT_ENEMIES : WT_ITEMS, n = WtListN(list);
        const unsigned *sa = g ? a->sE : a->sI, *sb = g ? b->sE : b->sI;
        unsigned best = 0, ba = 0, bb = 0;
        int bi = -1, j;
        L = &d->line[g ? CNP_ESPAWN : CNP_ISPAWN];
        for (i = 0, cnt = 0; i < n; ++i) cnt += sa[i] != sb[i];
        L->changed = cnt > 0;
        if (!L->changed) {  // v3.81 G1: the real value in both columns: the weapons' share of the items, the victims' share of the enemies
            // v3.105.0 EILEEN WPN: Henry's list alone (a preset does not carry hers): the same numbers whoever is played
            const unsigned v = CnGroupSum(sa, n, WT_ALL(n) & ~WT_HERS_MASK, CnGroupMask(kG[g][g ? 0 : 2]));
            CnShareCell(L->a, sizeof L->a, kN[g][g ? 0 : 2], v), strcpy_s(L->b, sizeof L->b, L->a);
            continue;
        }
        for (j = 0; j < 3 && kG[g][j] >= 0; ++j) {
            const unsigned x = CnGroupSum(sa, n, WT_ALL(n) & ~WT_HERS_MASK, CnGroupMask(kG[g][j])), y = CnGroupSum(sb, n, WT_ALL(n) & ~WT_HERS_MASK, CnGroupMask(kG[g][j]));
            const unsigned dl = x > y ? x - y : y - x;
            if (dl > best) best = dl, bi = j, ba = x, bb = y;
        }
        if (bi >= 0) {
            CnShareCell(L->a, sizeof L->a, kN[g][bi], ba), CnShareCell(L->b, sizeof L->b, kN[g][bi], bb);
        } else {
            strcpy_s(L->a, sizeof L->a, "-");
            _snprintf_s(L->b, sizeof L->b, _TRUNCATE, "%d ITEMS", cnt);
        }
    }
    L = &d->line[CNP_VICT];  // v3.85 PS: VICTIMS: the six victims' and five story ghosts' share of the enemy list
    {
        const WtMask gm = CnGroupMask(CNG_GHOST);
        const unsigned va = CnGroupSum(a->sE, WT_N_ENEMIES, WT_ALL(WT_N_ENEMIES), gm), vb = CnGroupSum(b->sE, WT_N_ENEMIES, WT_ALL(WT_N_ENEMIES), gm);
        _snprintf_s(L->a, sizeof L->a, _TRUNCATE, "%.3g %%", va / 100.0), _snprintf_s(L->b, sizeof L->b, _TRUNCATE, "%.3g %%", vb / 100.0);
        L->changed = va != vb;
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
