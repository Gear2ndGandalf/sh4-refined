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

enum { CNG_GHOST, CNG_HEAL, CNG_AMMO, CNG_WEAPON, CNG_N };
#define CN_SHARE_BP 50   // a share row's step: 0.5 % of the list
#define CN_NUM_STEP 50   // an Enemy Drops number's step: 0.05 % (thousandths of a percent)
#define CN_CELL_STEP 10  // Fine Tune's step: 0.01 %
#define CN_WHITESTOOL 9  // the Enemy Types entry that never dies

static const char *const kCnItemName[WT_N_ITEMS] = {
    "Nutrition Drink", "Ampoule", "Medical Kit", "Pistol Bullets", "Revolver Bullets", "Silver Bullets", "Holy Candle",
    "Saint Medallion", "Sword of Obedience", "Steel Pipe", "Cutter Knife", "Aluminium Bat", "Wine Bottle", "Spade", "Rusty Axe",
    "Pickaxe of Despair", "Chainsaw", "Driver", "3-Wood", "3-Iron", "4-Iron", "5-Iron", "6-Iron", "7-Iron", "8-Iron", "9-Iron",
    "Pitching Wedge", "Sand Wedge", "Putter", "Pistol", "Richard's Revolver", "Stun Gun", "Bug Spray", "Torch" };
static const char *const kCnEnemyName[WT_N_ENEMIES] = {
    "Hummer", "Sniffer Dog", "Tough Sniffer Dog", "Twin Victim", "Tough Twin Victim", "Gum Head", "Thief Gum Head", "Tremer",
    "Wheelchair", "Whitestool", "Jimmy", "Steve", "Eric", "Peter", "Sharon", "Toby", "Cynthia"  /* v3.79 R6: Victim 01 / 04 / 10 / 12 / 13 / 14 */, "Jasper",
    "Andrew", "Richard", "Walter" };
static const char *const kCnBandName[4] = { "Common", "Uncommon", "Rare", "Weapons" };

// the list a share row edits, and its members' mask
static int CnGroupList(int g) { return g == CNG_GHOST ? WT_ENEMIES : WT_ITEMS; }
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
static int CnShareBp(int dir, int pts) { return dir * CN_SHARE_BP * (CnTicks(pts) >= 50 ? 5 : 1); }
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

// ---------------------------------------------------------------- the graph's input
// The picked enemy's 34 item chances on Normal (DtNominal at mult 1, every item eligible): groups = the drop bands, GR_HAND on
// hand-set cells, rest = no item, title "<Enemy>: any item 12 %  1 in 8". style Tiles = the matrix
// of the 21 enemies x 34 items with the picked enemy's row (and the picked item's column when sel >= 0) lit.
// x, y, w, h = the rectangle in canvas units. title = a caller buffer that stays valid (static).
static void CnFillGraph(GrIn *g, const DtTable *t, int row, int sel, int style, const unsigned *s, int tilt, float x, float y, float w,
                        float h, char *title, size_t titleN)
{
    double p[DT_CELLS], any;
    int i, r;
    memset(g, 0, sizeof *g);
    if (row < 0 || row >= WT_N_ENEMIES) row = 0;
    g->style = style;
    g->x = x, g->y = y, g->w = w, g->h = h, g->scale = 1;
    for (i = 0; i < 4; ++i) g->groupName[i] = kCnBandName[i];
    any = DtNominal(t, 1.0f, row, s, tilt, p);
    g->n = DT_CELLS;
    for (i = 0; i < DT_CELLS; ++i) {
        g->e[i].v = p[i] * 100.0;
        g->e[i].group = kWtItems[i].drop;
        g->e[i].flags = (t->cell[row][i] >= 0 ? GR_HAND : 0u);  // v3.79 R3: no GR_DIM for Pistol / Torch any more
        g->e[i].name = kCnItemName[i];
    }
    g->sel = -1;
    g->rest = (1.0 - any) * 100.0;
    if (g->rest < 0.0) g->rest = 0.0;
    if (title && titleN) {
        char a[24], o[40];
        GrFormatPct(any * 100.0, a, sizeof a);
        if (any > 0.0) {
            GrFormatOdds(any * 100.0, o, sizeof o);
            _snprintf_s(title, titleN, _TRUNCATE, "%s: any item %s  %s", kCnEnemyName[row], a, o);
        } else {
            _snprintf_s(title, titleN, _TRUNCATE, "%s: no item", kCnEnemyName[row]);
        }
        g->title = title;
    }
    if (style == GR_TILES) {  // the matrix: every enemy of the page against every item
        g->rows = WT_N_ENEMIES, g->cols = DT_CELLS, g->selRow = row, g->selCol = sel;
        for (r = 0; r < WT_N_ENEMIES; ++r) {
            double q[DT_CELLS];
            DtNominal(t, 1.0f, r, s, tilt, q);
            g->rowName[r] = kCnEnemyName[r];
            for (i = 0; i < DT_CELLS; ++i) g->m[r][i] = q[i] * 100.0;
        }
    } else {
        g->sel = sel;
    }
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
#endif
