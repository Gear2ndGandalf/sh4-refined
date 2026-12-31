// v3.78 DT378 (staging\v378\PLAN_RANDOMIZER_378.md sections 3 and 4): the drop table, pure (no game memory).
// One row per enemy: the chances of the three groups (common / uncommon / rare) per kill on Supply Drops Normal, in
// thousandths of a percent (0 .. 100000), and 34 optional hand-set cells (one item's chance per kill on Normal; -1 = the
// item follows the three numbers and Supply Weights). 26 rows: the 21 Enemy Types entries (kWtEnemies order), then five that
// only the ini names (WallMan, WallMan2, WallMan3, Wheelchair2, Patient). The defaults are v3.77.1's class table
// (drops.inc kDropClassNormal; test\droptable_test.c checks the two agree).
// The model: a row's numbers (times the level factor) are the group chances of v3.65's weighted draw (DtMasses: the same
// arithmetic DropWtMasses always had; drops.inc calls it); a hand-set cell replaces ITS item's chance and moves nothing else
// (DtNominal); the sum over the items is the enemy's "any item" chance, never above 1.0.
// Included by drops.inc and by the store (dtstore.inc); needs weights_sim.h (kWtItems, kWtEnemies, WtSectFind, WtLineKey).
#ifndef DROPTABLE_SIM_H
#define DROPTABLE_SIM_H
#include <stdio.h>
#include <string.h>
#include "weights_sim.h"

#define DT_ROWS 26
#define DT_ROWS_PAGE 21        // the rows the menu shows (Enemy Types)
#define DT_CELLS WT_N_ITEMS    // 34 items (Supply Weights order)
#define DT_MAX 100000          // 100 % in thousandths of a percent
enum { DTG_COMMON, DTG_UNCOMMON, DTG_RARE, DTG_LEGENDARY, DTG_MYTHIC, DTG_N };  // = drops.inc DRG_*, weights_sim.h WTD_* (v3.80 G1: five rarities)
enum { DTK_WEAK, DTK_STRONG, DTK_GHOST, DTK_NAMED, DTK_WALTER, DTK_N, DTK_NONE = DTK_N };  // = drops.inc DRC_* (+ none)
enum { DTR_WALLMAN = 21, DTR_WALLMAN2, DTR_WALLMAN3, DTR_WHEELCHAIR2, DTR_PATIENT };
enum { DTR_CYNTHIA = 16, DTR_WALTER = 20 };

// v3.83 DS: the class table at x1 in thousandths of a percent: v3.82.1's table x 25/12, so every class sums to exactly 25 000 (25 % any
// item per kill at x1; No Drop 75 %). Each number is the old one x 25 / 12 rounded to the nearest thousandth; Walter's common is 14 583.33 ->
// 14 584 (the three remainders are all .33: the largest-remainder rule gives the missing thousandth to the first) so his row also sums to 25 000.
// v3.84 RC (INV_RARITY 5.1, the user's rarity answers): five classes, every row still sums to 25 000; Legendary and Mythic now hold items.
static const unsigned kDtClassNum[DTK_N][DTG_N] = {
    { 21250, 3000, 600, 100, 50 }, { 17575, 6000, 1200, 150, 75 }, { 15025, 8000, 1600, 250, 125 }, { 10500, 8000, 5000, 1000, 500 },
    { 11000, 8000, 3500, 1500, 1000 },
};
// v3.84 RC: the class table of v3.83.0 .. v3.84 (the v3.83 DS numbers above them until v3.84 RC): a second OLD default set (DtIsOldDefaultRow)
static const unsigned kDtOldClassNum383[DTK_N][DTG_N] = {
    { 23854, 1042, 104, 0, 0 }, { 20625, 4167, 208, 0, 0 }, { 16146, 8333, 521, 0, 0 }, { 10417, 8333, 6250, 0, 0 }, { 14584, 8333, 2083, 0, 0 },
};
// v3.85 CAL (F3): an exact copy of v3.84.0 / v3.84.1's default class rows (INV_RARITY 5.1). CAL left the five rows as they were (the new classes
// and shares meet the weapons' 5 % and the class order with them), so today they equal kDtClassNum; the copy stays so a later change of kDtClassNum
// cannot lose the v3.84 default: a row equal to its own class's row here reads as the new default (DtIsOldDefaultRow), nothing is written.
static const unsigned kDtOldClassNum384[DTK_N][DTG_N] = {
    { 21250, 3000, 600, 100, 50 }, { 17575, 6000, 1200, 150, 75 }, { 15025, 8000, 1600, 250, 125 }, { 10500, 8000, 5000, 1000, 500 },
    { 11000, 8000, 3500, 1500, 1000 },
};
// v3.83 DS: the class table of v3.38 DR338c .. v3.82.1 (sum 12 000 each). A [DropTable] row that equals its OWN class's row here is "still the old
// default": every load reads it as the new default (DtParseSections); nothing is written because of it. Also what every shipped preset text of
// v3.78 / v3.80 / v3.82 carries on the rows they did not change (Classic, Brutal, and the unchanged rows of Scarce / Generous).
static const unsigned kDtOldClassNum[DTK_N][DTG_N] = {
    { 11450, 500, 50, 0, 0 }, { 9900, 2000, 100, 0, 0 }, { 7750, 4000, 250, 0, 0 }, { 5000, 4000, 3000, 0, 0 }, { 7000, 4000, 1000, 0, 0 },
};
static const unsigned char kDtRowClass[DT_ROWS] = {
    DTK_WEAK, DTK_WEAK, DTK_WEAK, DTK_STRONG, DTK_STRONG, DTK_STRONG, DTK_STRONG, DTK_WEAK, DTK_WEAK, DTK_NONE,  // Hummer .. Whitestool
    DTK_GHOST, DTK_GHOST, DTK_GHOST, DTK_GHOST, DTK_GHOST, DTK_GHOST,                                          // Victim01 .. Victim14
    DTK_NAMED, DTK_NAMED, DTK_NAMED, DTK_NAMED, DTK_WALTER,                                                    // Cynthia .. Richard, Walter
    DTK_WEAK, DTK_STRONG, DTK_STRONG, DTK_WEAK, DTK_GHOST,                                                     // WallMan, 2, 3, Wheelchair2, Patient
};
typedef struct { const char *key; unsigned char type, variant; } DtExtraRow;
static const DtExtraRow kDtExtra[DT_ROWS - DT_ROWS_PAGE] = {
    { "WallMan", 5, 0 }, { "WallMan2", 5, 1 }, { "WallMan3", 5, 2 }, { "Wheelchair2", 6, 1 }, { "Patient", 0x11, 0 },
};
static const char *DtRowKey(int row)
{
    if (row < 0 || row >= DT_ROWS) return NULL;
    return row < DT_ROWS_PAGE ? kWtEnemies[row].key : kDtExtra[row - DT_ROWS_PAGE].key;
}
static const char *DtItemKey(int item) { return item >= 0 && item < DT_CELLS ? kWtItems[item].key : NULL; }
static unsigned DtDefaultNum(int row, int g)
{
    if (row < 0 || row >= DT_ROWS || g < 0 || g >= DTG_N || kDtRowClass[row] == DTK_NONE) return 0;
    return kDtClassNum[kDtRowClass[row]][g];
}
// v3.83 DS: 1 when `num` (five numbers) is exactly the OLD default row of this row's own class (a row of another class that happens to equal this
// class's old numbers is hand-set: it stays exact). A row without a class (Whitestool) has no old default.
static int DtIsOldDefaultRow(int row, const unsigned *num)
{
    const unsigned char k = row >= 0 && row < DT_ROWS ? kDtRowClass[row] : (unsigned char)DTK_NONE;
    int g;
    int a = 1, b = 1, c = 1, same = 1;  // (a) v3.38 .. v3.82.1's row, (b) v3.83.0 .. v3.83.x's row, (c) v3.84.0 / v3.84.1's row (v3.85 CAL F3) of the same class
    if (k == DTK_NONE) return 0;
    for (g = 0; g < DTG_N; ++g) {
        if (num[g] != kDtOldClassNum[k][g]) a = 0;
        if (num[g] != kDtOldClassNum383[k][g]) b = 0;
        if (num[g] != kDtOldClassNum384[k][g]) c = 0;
        if (num[g] != kDtClassNum[k][g]) same = 0;
    }
    return a || b || (c && !same);  // (c) is a no-op while kDtClassNum = v3.84's rows: a row already equal to the new default is not "read by the rule"
}
// a stored number as the float chance on Normal (division of two exact floats: the nearest float of the decimal, as the
// literals of kDropClassNormal)
static float DtChanceF(unsigned v) { return (float)v / 100000.0f; }

typedef struct {
    unsigned num[DT_ROWS][DTG_N];
    int cell[DT_ROWS][DT_CELLS];  // -1 = follows
    unsigned char rar[DT_CELLS];  // v3.80 G1: the rarity (WTD_*) of each item; the default is kWtItems[i].drop; a supply never holds WTD_WEAPON
    int dirty;                    // a change waits to be written
} DtTable;
static void DtInit(DtTable *t)
{
    int r, g, i;
    memset(t, 0, sizeof *t);
    for (r = 0; r < DT_ROWS; ++r) {
        for (g = 0; g < DTG_N; ++g) t->num[r][g] = DtDefaultNum(r, g);
        for (i = 0; i < DT_CELLS; ++i) t->cell[r][i] = -1;
    }
    for (i = 0; i < DT_CELLS; ++i) t->rar[i] = kWtItems[i].drop;
}
static int DtNumsDefault(const DtTable *t, int row)
{
    int g;
    for (g = 0; g < DTG_N; ++g)
        if (t->num[row][g] != DtDefaultNum(row, g)) return 0;
    return 1;
}
static int DtRowIsDefault(const DtTable *t, int row)
{
    int i;
    if (row < 0 || row >= DT_ROWS) return 1;
    if (!DtNumsDefault(t, row)) return 0;
    for (i = 0; i < DT_CELLS; ++i)
        if (t->cell[row][i] >= 0) return 0;
    return 1;
}
static int DtRowHasCells(const DtTable *t, int row)
{
    int i;
    for (i = 0; row >= 0 && row < DT_ROWS && i < DT_CELLS; ++i)
        if (t->cell[row][i] >= 0) return 1;
    return 0;
}
static int DtCellCount(const DtTable *t, int row)
{
    int i, n = 0;
    for (i = 0; row >= 0 && row < DT_ROWS && i < DT_CELLS; ++i) n += t->cell[row][i] >= 0;
    return n;
}
static int DtSameData(const DtTable *a, const DtTable *b) { return !memcmp(a->num, b->num, sizeof a->num) && !memcmp(a->cell, b->cell, sizeof a->cell) && !memcmp(a->rar, b->rar, sizeof a->rar); }
static int DtAllDefault(const DtTable *t)
{
    int r;
    for (r = 0; r < DT_ROWS; ++r)
        if (!DtRowIsDefault(t, r)) return 0;
    return WtRarIsDefault(t->rar);
}

// ---------------------------------------------------------------- v3.119.0 PRE: the defaults (the user's own preset, "My Preset 1", 2026-12)
// DtInit stays what a missing line of a table somebody HAS set means (the five class numbers split by the shares), so old settings files and old
// presets keep every chance. A file whose drops nobody ever set (DtReadSects), Reset This Page and Reset This Item give DtInitDefault: the same five
// numbers, and each item's chance as a cell. In the preset all enemies of one class have the same 39 chances: five rows (thousandths of a percent at
// Drop Rate x1; kWtItems' order, Eileen's five last).
static const int kDtDefCell[DTK_N][DT_CELLS] = {
    { 6647, 245, 1889, 6647, 1889, 124, 294, 128, 66, 2659, 2659, 280, 2659, 125, 124, 142, 472,
      35, 35, 35, 35, 118, 118, 35, 35, 118, 35, 35, 118, 708, 240, 472, 708, 708,
      2659, 380, 708, 708, 280 },  // weak: 35.372 % of the kills
    { 5496, 370, 3779, 5496, 3779, 188, 586, 192, 98, 2200, 2200, 600, 2200, 187, 186, 202, 948,
      75, 75, 75, 75, 237, 237, 75, 75, 237, 75, 75, 237, 1422, 359, 948, 1422, 1422,
      2200, 582, 1422, 1422, 600 },  // strong: 42.054 % of the kills
    { 4700, 618, 5040, 4700, 5040, 312, 782, 316, 164, 1880, 1880, 800, 1880, 311, 309, 344, 1259,
      100, 100, 100, 100, 315, 315, 100, 100, 315, 100, 100, 315, 1888, 579, 1259, 1888, 1888,
      1880, 962, 1888, 1888, 800 },  // ghost: 47.315 % of the kills
    { 3000, 2251, 4605, 3000, 4605, 1099, 2229, 1129, 561, 1191, 1191, 2210, 1191, 1181, 1182, 1125, 1144,
      267, 267, 267, 267, 277, 277, 267, 267, 277, 267, 267, 277, 1718, 564, 1144, 1718, 1718,
      1191, 0, 1718, 1718, 2210 },  // named: 49.837 % of the kills
    { 2859, 3080, 4195, 2859, 4195, 2090, 1417, 2179, 1048, 1138, 1138, 1412, 1138, 1611, 1635, 1514, 1040,
      170, 170, 170, 170, 251, 251, 170, 170, 251, 170, 170, 251, 1567, 1345, 1040, 1567, 1567,
      1138, 0, 1567, 1567, 1412 },  // walter: 49.682 % of the kills
};
static int DtDefCell(int row, int item)  // -1 = none (Whitestool never dies)
{
    return row < 0 || row >= DT_ROWS || item < 0 || item >= DT_CELLS || kDtRowClass[row] >= DTK_N ? -1 : kDtDefCell[kDtRowClass[row]][item];
}
static int DtDefRar(int item) { return item == 16 || item == 31 ? WTD_RARE : kWtItems[item].drop; }  // Chainsaw, Stun Gun
static void DtInitDefault(DtTable *t)
{
    int r, i;
    DtInit(t);
    for (r = 0; r < DT_ROWS; ++r)
        for (i = 0; i < DT_CELLS; ++i) t->cell[r][i] = DtDefCell(r, i);
    for (i = 0; i < DT_CELLS; ++i) t->rar[i] = (unsigned char)DtDefRar(i);
}
static int DtIsShipped(const DtTable *t)
{
    DtTable d;
    DtInitDefault(&d);
    return DtSameData(t, &d);
}
static int DtCellIsHand(const DtTable *t, int row, int item) { return t->cell[row][item] >= 0 && t->cell[row][item] != DtDefCell(row, item); }  // (the " *")
static int DtHandCount(const DtTable *t, int row)
{
    int i, n = 0;
    for (i = 0; row >= 0 && row < DT_ROWS && i < DT_CELLS; ++i) n += DtCellIsHand(t, row, i);
    return n;
}
static int DtHasDefCells(const DtTable *t, int not)  // 1 = some other item still has its default chance on every enemy: a table that came from the defaults
{
    int r, i;
    for (i = 0; i < DT_CELLS; ++i) {
        for (r = 0; r < DT_ROWS && i != not && t->cell[r][i] == DtDefCell(r, i); ++r) {}
        if (r == DT_ROWS) return 1;
    }
    return 0;
}
// An item's class changes. Its default chances belong to its default class: they are cleared, so the item follows the new class; back at the default
// class they are there again (only in a table that came from the defaults: an old file's items always followed). A chance set by hand stays.
static void DtRarMove(DtTable *t, int item, int g)
{
    int r;
    if (item < 0 || item >= DT_CELLS || t->rar[item] == (unsigned char)g) return;
    if (g != DtDefRar(item)) {
        for (r = 0; r < DT_ROWS; ++r)
            if (t->cell[r][item] >= 0 && !DtCellIsHand(t, r, item)) t->cell[r][item] = -1;
    } else if (DtHasDefCells(t, item)) {
        for (r = 0; r < DT_ROWS; ++r)
            if (t->cell[r][item] < 0) t->cell[r][item] = DtDefCell(r, item);
    }
    t->rar[item] = (unsigned char)g, t->dirty = 1;
}

// ---------------------------------------------------------------- which row a roll uses
// type / variant: the being as DropOnEvent sees it; ident: the top-level identity (drops.inc DI_*: 0 Cynthia .. 3 Richard,
// 4 Walter; -1 none); ghost: a ghost's full down (not a named one). -1 = no row: the caller keeps today's class rule.
// A named ghost and Walter by `ident` (rows 16 .. 20; a copy of one carries its ident too). A ghost by (type, variant) among
// the six Victim entries; type 0x11 = the Patient. A mortal monster by (type, variant) among the monster rows. A story ghost
// the Randomizer retyped (ident -1, a ghost, type 0x0C v0 / 0x0D v0 / 0x0E / 0x0F: DropKindOf3) rolls the ghosts' class today
// and is named by no Victim row, so it has no row (-1): its roll is today's, whatever the table says.
static int DtRowOf(int type, int variant, int ident, int ghost)
{
    int i;
    if (ident >= 0 && ident <= 4) return DTR_CYNTHIA + ident;
    if (ghost) {
        if (type == 0x11) return DTR_PATIENT;
        for (i = 10; i < 16; ++i)
            if (kWtEnemies[i].type == type && kWtEnemies[i].variant == variant) return i;
        return -1;
    }
    for (i = 0; i < 10; ++i)
        if (kWtEnemies[i].type == type && kWtEnemies[i].variant == variant) return i;
    for (i = 0; i < DT_ROWS - DT_ROWS_PAGE; ++i)
        if (kDtExtra[i].type == type && kDtExtra[i].variant == variant && kDtExtra[i].type != 0x11) return DT_ROWS_PAGE + i;
    return -1;
}
static int DtRowFind(const char *name, size_t n)  // by key, case ignored; -1 = none
{
    int r;
    for (r = 0; r < DT_ROWS; ++r) {
        const char *k = DtRowKey(r);
        size_t i;
        for (i = 0; i < n && k[i]; ++i) {
            char a = name[i], b = k[i];
            if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
            if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
            if (a != b) break;
        }
        if (i == n && !k[i]) return r;
    }
    return -1;
}
static int DtItemFind(const char *name, size_t n)
{
    int r;
    for (r = 0; r < DT_CELLS; ++r) {
        const char *k = kWtItems[r].key;
        size_t i;
        for (i = 0; i < n && k[i]; ++i) {
            char a = name[i], b = k[i];
            if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
            if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
            if (a != b) break;
        }
        if (i == n && !k[i]) return r;
    }
    return -1;
}

// ---------------------------------------------------------------- the weighted masses (drops.inc DropWtMasses calls this)
// ch = the chances of a roll after the level factor (common, uncommon, rare; floats as DropClassChance gives them); s = the
// Supply shares (34, basis points). m[0..2] = the three supply bands' masses, m[3] = the weapons'. Returns T = r + n + c.
static unsigned DtBandD(int g)  // v3.84 RC: the tilt reference's sum over a band by the DEFAULT allocation (the default shares; test-pinned)
{
    unsigned d = 0;
    int i;
    for (i = 0; i < WT_N_HENRY; ++i)  // v3.105.0 EILEEN WPN: (hers lie on top of the classes)
        if (kWtItems[i].drop == g) d += kWtDefSupply[i];
    return d;
}
// v3.80 G1 (five rarities, PLAN section 3): ch[DTG_N] = the five chances (common .. mythic), rar = the allocation (NULL = the defaults),
// s = the 34 shares. m[0 .. DTG_N - 1] = the bands' masses, m[DTG_N] = the weapons' (a weapon moved out of WTD_WEAPON stops adding to it).
// T = ((r + n) + c) first, a legendary / mythic chance counts only if its band holds an item with a share (decision D2).
// v3.84 RC, tilt T1' (INV_RARITY 6.1 item 4): W[g] = the shares in band g (every entry, weapons too); D[g] = the DEFAULT shares' sum in it
// (kWtDefSupply; the reference moves with its item, decision D1). A band with a reference and shares tilts by ch x W / D: at the defaults
// k = ch exactly (the class chance shown is the real one); a hand-set share still tilts its class (v3.79's meaning). A band without a
// reference keeps ch. (v3.79 .. v3.83: D = v3.64's L_supply and only the supplies' shares tilted.)
static float DtMasses(const float *ch, const unsigned *s, const unsigned char *rar, double *m)
{
    const float r = ch[DTG_RARE], n = ch[DTG_UNCOMMON], c = ch[DTG_COMMON];
    float T = r + n + c;
    unsigned W[DTG_N + 1] = { 0 }, D[DTG_N + 1] = { 0 };
    double k[DTG_N], sum = 0.0;
    int i, g;
    for (i = 0; i < WT_N_SUPPLY; ++i) {
        g = DtRar(rar, i);
        if (g < 0 || g > DTG_N) continue;  // (DtRar gives 0 .. WTD_WEAPON = DTG_N; never out of range)
        W[g] += s[i];
        if (i < WT_N_HENRY) D[g] += kWtDefSupply[i];  // v3.105.0 EILEEN WPN
    }
    if (W[DTG_LEGENDARY]) T += ch[DTG_LEGENDARY];
    if (W[DTG_MYTHIC]) T += ch[DTG_MYTHIC];
    m[DTG_N] = (double)T * (W[DTG_N] < WT_TOTAL ? W[DTG_N] : WT_TOTAL) / (double)WT_TOTAL;
    for (g = 0; g < DTG_N; ++g) {
        k[g] = D[g] && W[g] ? (double)ch[g] * W[g] / D[g] : W[g] ? (double)ch[g] : 0.0;
        sum += k[g];
    }
    for (g = 0; g < DTG_N; ++g) m[g] = sum > 0.0 ? ((double)T - m[DTG_N]) * k[g] / sum : 0.0;
    return T;
}

// ---------------------------------------------------------------- v3.85 SH: the per-item model (PLAN_385 "The model", REVISION 1 F1)
// v3.85: DtMasses above is no longer on any live path (the v3.84.1 reference for the tests and the retired DropDecideWC only).
// D_def[g] = the DEFAULT members' default shares (DtBandD), n_def[g] = how many default members have a default share above 0. Both are fixed by
// the DEFAULT membership (kWtItems[].drop, kWtDefSupply): a move never changes them.
static unsigned DtBandN(int g)
{
    unsigned n = 0;
    int i;
    for (i = 0; i < WT_N_HENRY; ++i)  // v3.105.0 EILEEN WPN
        if (kWtItems[i].drop == g && kWtDefSupply[i]) ++n;
    return n;
}
// The item's part of the chance of class g (q_i x tilt_i; p_i = ch[g] x this). In its default class: s_i / D_def[g] (= sdef_i / D_def x
// s_i / sdef_i). Moved to another class: 1 / n_def[g] x s_i / sdef_i (the class's mean member, tilted by its own share). An item without
// a default share (sdef_i = 0): s_i / D_def[g] of the class it is in. A class without a default member: the item keeps its own default
// part (s_i / D_def of its default class). D / N = DtBandD / DtBandN per class (NULL: computed here). Every divisor is guarded: 0 = no chance.
static double DtItemPartDN(int i, int g, const unsigned *s, const unsigned *D, const unsigned *N)
{
    int dg;
    unsigned sd, d, n;
    if (i < 0 || i >= WT_N_SUPPLY || g < 0 || g >= DTG_N || !s) return 0.0;
    dg = kWtItems[i].drop, sd = kWtDefSupply[i];
    if (g == dg || !sd) {
        d = D ? D[g] : DtBandD(g);
        return d ? (double)s[i] / (double)d : 0.0;
    }
    n = N ? N[g] : DtBandN(g);
    if (n) return (double)s[i] / ((double)n * (double)sd);
    d = dg >= 0 && dg < DTG_N ? (D ? D[dg] : DtBandD(dg)) : 0u;
    return d ? (double)s[i] / (double)d : 0.0;
}
static double DtItemPart(int i, int g, const unsigned *s) { return DtItemPartDN(i, g, s, NULL, NULL); }
// p[34] of one roll before the hand-set cells: ch = the five class chances after the level factor, s = the shares, rar = the allocation
// (NULL = the defaults). tilt (ClassTilt 1): p_i = ch[class] x DtItemPart; no renormalisation to the row total (a freed part is No Drop,
// the user's answer 3). The Weapon / By Share class (no default member) keeps its own term as before: T x min(W, 10000) / 10000 split by
// share, T = c + u + r (+ legendary / mythic when their class holds a share: v3.84's T). ClassTilt 0: T x share / 10000 as before.
// An empty class gives 0. At the default shares and allocation p equals v3.84.1's DtNominalRaw (test-pinned). Returns the sum.
static double DtItemP(const float *ch, const unsigned *s, const unsigned char *rar, int tilt, double *p)
{
    const float r = ch[DTG_RARE], n = ch[DTG_UNCOMMON], c = ch[DTG_COMMON];
    float T = r + n + c;
    unsigned W[DTG_N + 1] = { 0 }, D[DTG_N], N[DTG_N];
    double sum = 0.0, mw;
    int i, g;
    for (i = 0; i < DT_CELLS; ++i) p[i] = 0.0;
    if (!s) return 0.0;
    for (i = 0; i < WT_N_SUPPLY; ++i) {
        g = DtRar(rar, i);
        if (g >= 0 && g <= DTG_N) W[g] += s[i];
    }
    if (W[DTG_LEGENDARY]) T += ch[DTG_LEGENDARY];
    if (W[DTG_MYTHIC]) T += ch[DTG_MYTHIC];
    for (g = 0; g < DTG_N; ++g) D[g] = DtBandD(g), N[g] = DtBandN(g);
    mw = (double)T * (W[DTG_N] < WT_TOTAL ? W[DTG_N] : WT_TOTAL) / (double)WT_TOTAL;
    for (i = 0; i < DT_CELLS; ++i) {
        g = DtRar(rar, i);
        if (!tilt) p[i] = (double)T * s[i] / (double)WT_TOTAL;
        else if (g == DTG_N) p[i] = W[DTG_N] ? mw * s[i] / (double)W[DTG_N] : 0.0;
        else if (g >= 0 && g < DTG_N) p[i] = (double)ch[g] * DtItemPartDN(i, g, s, D, N);
        if (!(p[i] > 0.0)) p[i] = 0.0;  // (NaN / negative never reach a roll)
        sum += p[i];
    }
    return sum;
}
// ---------------------------------------------------------------- the nominal chances
// Every item eligible (the caller masks: the game roll gives an ineligible item's part to No Drop, the graph shows it as not dropping).
// mult = the level factor (kDropRates.mult: Rare 0.5, Normal 1, Abundant 2). ch = the five chances after the level factor; cells = the row's
// hand-set cells (NULL none): a cell replaces its item's value by cell x mult whatever its class; nothing else moves. p[34] (doubles).
// The Raw forms return the sum as it is; DtNominalCh / DtNominal scale everything down to sum 1.0 when it is above (the roll cannot pass
// 100 %) and return the sum ("any item").
static double DtNominalChRaw(const float *ch, const unsigned char *rar, const int *cells, float mult, const unsigned *s, int tilt, double *p)
{
    double sum = 0.0;
    int i;
    DtItemP(ch, s, rar, tilt, p);
    for (i = 0; i < DT_CELLS; ++i) {
        if (cells && cells[i] >= 0) p[i] = (double)cells[i] / 100000.0 * (double)mult;
        sum += p[i];
    }
    return sum;
}
static double DtNominalCh(const float *ch, const unsigned char *rar, const int *cells, float mult, const unsigned *s, int tilt, double *p)
{
    double sum = DtNominalChRaw(ch, rar, cells, mult, s, tilt, p);
    int i;
    if (sum > 1.0) {
        for (i = 0; i < DT_CELLS; ++i) p[i] /= sum;
        sum = 1.0;
    }
    return sum;
}
static double DtNominalRaw(const DtTable *t, float mult, int row, const unsigned *s, int tilt, double *p)
{
    float ch[DTG_N];
    int i, g;
    for (i = 0; i < DT_CELLS; ++i) p[i] = 0.0;
    if (row < 0 || row >= DT_ROWS) return 0.0;
    for (g = 0; g < DTG_N; ++g) ch[g] = DtChanceF(t->num[row][g]) * mult;
    return DtNominalChRaw(ch, t->rar, t->cell[row], mult, s, tilt, p);
}
// v3.85 SH: the Share row's number: the item's part of its class's chance per kill (p_i / the class's number: the same on every enemy, cells
// aside); a weapon in By Share, or any item under ClassTilt 0: its share of the row's whole chance. 0 .. (a hand-set share can pass 1).
static double DtItemBasis(const DtTable *t, int i, const unsigned *s, int tilt)
{
    int g;
    if (!t || !s || i < 0 || i >= DT_CELLS) return 0.0;
    g = DtRar(t->rar, i);
    if (!tilt || g >= DTG_N) return (double)s[i] / (double)WT_TOTAL;
    return DtItemPart(i, g, s);
}
static double DtNominal(const DtTable *t, float mult, int row, const unsigned *s, int tilt, double *p)
{
    double sum = DtNominalRaw(t, mult, row, s, tilt, p);
    int i;
    if (sum > 1.0) {
        for (i = 0; i < DT_CELLS; ++i) p[i] /= sum;
        sum = 1.0;
    }
    return sum;
}

// ---------------------------------------------------------------- numbers: parse and format
// A number of 0 .. 100 with up to three decimals, in thousandths. Spaces / tabs are ignored; no sign, no exponent.
static int DtNumOf(const char *s, unsigned *out)
{
    unsigned whole = 0, frac = 0, scale = 100, nd = 0, nf = 0;
    if (!*s) return 0;
    for (; *s >= '0' && *s <= '9'; ++s) {
        if (++nd > 3) return 0;
        whole = whole * 10u + (unsigned)(*s - '0');
    }
    if (*s == '.') {
        for (++s; *s >= '0' && *s <= '9'; ++s) {
            if (++nf > 3) return 0;
            frac += (unsigned)(*s - '0') * scale;
            scale /= 10u;
        }
        if (!nf) return 0;
    }
    if (*s || !nd) return 0;
    if (whole * 1000u + frac > (unsigned)DT_MAX) return 0;
    *out = whole * 1000u + frac;
    return 1;
}
static int DtSqueeze(const char *s, char *b, size_t cap)  // s without spaces / tabs / CR / LF; 0 = too long
{
    size_t n = 0;
    for (; *s; ++s) {
        if (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') continue;
        if (n + 1 >= cap) return 0;
        b[n++] = *s;
    }
    b[n] = 0;
    return 1;
}
// "11.45, 0.5, 0.05" (v3.80 G1: or five: "11.45, 0.5, 0.05, 0.01, 0"): three or five numbers split by ',' or ';'; a three-number line reads
// as (a, b, c, 0, 0). 1 = ok (out[DTG_N] = the numbers; *scaled = 1 when their sum was above 100 % and they were scaled down to 100 %);
// 0 = bad (another count, text, a negative, NaN, over 100: the caller keeps the default)
// v3.85 SH: *count (may be NULL) = 3 or 5, how many numbers the text gave (the three-number read rule: DtParseSections)
static int DtParseRowN(const char *text, unsigned *out, int *scaled, int *count)
{
    char b[96], tok[5][32];
    int n = 0, k, ok = 1;
    unsigned v[5] = { 0, 0, 0, 0, 0 };
    size_t i, a = 0;
    if (scaled) *scaled = 0;
    if (count) *count = 0;
    if (!text || !DtSqueeze(text, b, sizeof b)) return 0;
    for (i = 0;; ++i) {
        if (b[i] == ',' || b[i] == ';' || !b[i]) {
            if (n >= 5 || i - a >= sizeof tok[0]) return 0;
            memcpy(tok[n], b + a, i - a), tok[n][i - a] = 0;
            ++n, a = i + 1;
            if (!b[i]) break;
        }
    }
    if (n != 3 && n != 5) return 0;
    for (k = 0; k < n; ++k) ok &= DtNumOf(tok[k], &v[k]);
    if (!ok) return 0;
    {
        const unsigned long long sum = (unsigned long long)v[0] + v[1] + v[2] + v[3] + v[4];
        if (sum > (unsigned long long)DT_MAX) {
            for (k = 0; k < 5; ++k) v[k] = (unsigned)((unsigned long long)v[k] * DT_MAX / sum);
            if (scaled) *scaled = 1;
        }
    }
    for (k = 0; k < 5; ++k) out[k] = v[k];
    if (count) *count = n;
    return 1;
}
static int DtParseRow(const char *text, unsigned *out, int *scaled) { return DtParseRowN(text, out, scaled, NULL); }
// v3.85 SH (PLAN_385 answer 11, REVISION 1 F2): a THREE-number row keeps its three numbers and reads Legendary and Mythic at that enemy's
// default (a READ rule: the file is not touched). Only what still fits under 100 % is added (Legendary first), so the three numbers never
// change. A five-number row is never touched (0, 0 stays 0, 0).
static void DtFillDefaultLM(int row, unsigned *num)
{
    const unsigned long long s3 = (unsigned long long)num[DTG_COMMON] + num[DTG_UNCOMMON] + num[DTG_RARE];
    unsigned room = s3 < (unsigned long long)DT_MAX ? (unsigned)(DT_MAX - s3) : 0u, l = DtDefaultNum(row, DTG_LEGENDARY), m = DtDefaultNum(row, DTG_MYTHIC);
    if (l > room) l = room;
    room -= l;
    if (m > room) m = room;
    num[DTG_LEGENDARY] = l, num[DTG_MYTHIC] = m;
}
static int DtParseCell(const char *text, int *out)  // one number 0 .. 100 (thousandths); 0 = bad
{
    char b[48];
    unsigned v;
    if (!text || !DtSqueeze(text, b, sizeof b) || !DtNumOf(b, &v)) return 0;
    *out = (int)v;
    return 1;
}
// "Hummer.Drink" (case ignored, spaces around the key ignored): 1 and the row / the item
static int DtCellKey(const char *key, int *row, int *item)
{
    char b[96];
    const char *dot;
    if (!key || !DtSqueeze(key, b, sizeof b) || !(dot = strchr(b, '.'))) return 0;
    *row = DtRowFind(b, (size_t)(dot - b));
    *item = DtItemFind(dot + 1, strlen(dot + 1));
    return *row >= 0 && *item >= 0;
}
static int DtFormatNum(unsigned v, char *b, size_t cap)  // the shortest decimal form: 11.45, 0.5, 3, 0.05
{
    char t[24];
    int n;
    if (v % 1000u) {
        n = sprintf_s(t, sizeof t, "%u.%03u", v / 1000u, v % 1000u);
        while (n > 0 && t[n - 1] == '0') t[--n] = 0;
    } else {
        n = sprintf_s(t, sizeof t, "%u", v / 1000u);
    }
    if ((size_t)n + 1 > cap) return 0;
    memcpy(b, t, (size_t)n + 1);
    return n;
}
static int DtFormatRow(const unsigned *num, char *b, size_t cap)  // "11.45, 0.5, 0.05"; v3.80 G1: five numbers once legendary or mythic is above 0 (D3: v3.79's lines stay byte-identical)
{
    char x[5][24];
    int k;
    for (k = 0; k < 5; ++k)
        if (!DtFormatNum(num[k], x[k], sizeof x[k])) return 0;
    if (!num[DTG_LEGENDARY] && !num[DTG_MYTHIC]) return sprintf_s(b, cap, "%s, %s, %s", x[0], x[1], x[2]);
    return sprintf_s(b, cap, "%s, %s, %s, %s, %s", x[0], x[1], x[2], x[3], x[4]);
}
static int DtFormatCell(int v, char *b, size_t cap) { return v < 0 ? 0 : DtFormatNum((unsigned)v, b, cap); }
// v3.85 SH: the row's text for the ini: three numbers only when they read back the same (the row's default Legendary and Mythic are 0 too,
// DtFillDefaultLM); a row whose Legendary and Mythic were set to 0 by hand keeps them as "..., 0, 0"
static int DtFormatRowFor(int row, const unsigned *num, char *b, size_t cap)
{
    char x[5][24];
    int k;
    if (num[DTG_LEGENDARY] || num[DTG_MYTHIC] || (!DtDefaultNum(row, DTG_LEGENDARY) && !DtDefaultNum(row, DTG_MYTHIC))) return DtFormatRow(num, b, cap);
    for (k = 0; k < 5; ++k)
        if (!DtFormatNum(num[k], x[k], sizeof x[k])) return 0;
    return sprintf_s(b, cap, "%s, %s, %s, %s, %s", x[0], x[1], x[2], x[3], x[4]);
}

// ---------------------------------------------------------------- the two ini sections
// sect / len: GetPrivateProfileSectionA's buffer ("key=value\0 ... \0"). A missing key / section = the default.
typedef struct {
    unsigned bad, scaled;      // rows (bits) whose text was not a row / was scaled down to 100 %
    unsigned migrated;         // v3.83 DS: rows (bits) that equalled their class's OLD default and were read as the new one
    int badCells, unknownT, unknownF;
    unsigned lmDefault;        // v3.85 SH: three-number rows (bits) whose Legendary / Mythic were read at the enemy's default
    char firstBadCell[64], firstUnknown[64];
} DtParseInfo;
static void DtParseSections(DtTable *t, const char *sT, unsigned lT, const char *sF, unsigned lF, DtParseInfo *info)
{
    DtParseInfo dummy;
    const char *p, *end;
    int r;
    if (!info) info = &dummy;
    memset(info, 0, sizeof *info);
    DtInit(t);
    for (r = 0; r < DT_ROWS; ++r) {
        const char *v = WtSectFind(sT, lT, DtRowKey(r));
        unsigned n[5];
        int sc, cnt;
        if (!v) continue;
        if (!DtParseRowN(v, n, &sc, &cnt)) {
            info->bad |= 1u << r;
            continue;
        }
        if (!sc && DtIsOldDefaultRow(r, n)) {  // v3.83 DS: the read rule (the file is not touched)
            info->migrated |= 1u << r;
            continue;                          // (the row stays at DtInit's new default)
        }
        if (cnt == 3) {  // v3.85 SH: the three-number read rule (after the old-default rule: an old default row still reads as the new row)
            DtFillDefaultLM(r, n);
            if (n[DTG_LEGENDARY] || n[DTG_MYTHIC]) info->lmDefault |= 1u << r;
        }
        memcpy(t->num[r], n, sizeof n);
        if (sc) info->scaled |= 1u << r;
    }
    for (p = sT, end = sT ? sT + lT : NULL; p && p < end && *p; p += strlen(p) + 1) {
        const char *eq = strchr(p, '=');
        int known = *p == ';' || *p == '#' || !eq;
        if (!known) {
            char k[64];
            size_t kl = (size_t)(eq - p);
            if (kl >= sizeof k) kl = sizeof k - 1;
            memcpy(k, p, kl), k[kl] = 0;
            {
                char sq[64];
                known = DtSqueeze(k, sq, sizeof sq) && DtRowFind(sq, strlen(sq)) >= 0;
                if (!known && !info->unknownT++ && !info->firstUnknown[0]) strcpy_s(info->firstUnknown, sizeof info->firstUnknown, sq);
            }
        }
    }
    for (p = sF, end = sF ? sF + lF : NULL; p && p < end && *p; p += strlen(p) + 1) {
        const char *eq = strchr(p, '=');
        char k[64];
        size_t kl;
        int row, item, v;
        if (*p == ';' || *p == '#' || !eq) continue;
        kl = (size_t)(eq - p);
        if (kl >= sizeof k) kl = sizeof k - 1;
        memcpy(k, p, kl), k[kl] = 0;
        if (!DtCellKey(k, &row, &item)) {
            if (!info->unknownF++ && !info->firstUnknown[0]) strcpy_s(info->firstUnknown, sizeof info->firstUnknown, k);
            continue;
        }
        if (t->cell[row][item] >= 0) continue;  // (the first of a repeated key counts)
        if (!DtParseCell(eq + 1, &v)) {  // v3.79 R3: Pistol and Torch cells are read like any other (v3.78 V378-002 refused them)
            if (!info->badCells++) strcpy_s(info->firstBadCell, sizeof info->firstBadCell, p);
            continue;
        }
        t->cell[row][item] = v;
    }
}
// [DropTable] text for WritePrivateProfileSectionA: a note, the 21 page rows always, the five ini-only rows only when they
// differ from the default. keepUnknown / keepLen: the old section's lines with a key of no row, kept as they were. 0 = does not fit.
static unsigned DtFormatTableSect(const DtTable *t, const char *old, unsigned oldLen, char *buf, unsigned size)
{
    static const char kNote[] = "; chance per kill on Supply Drops Normal, in percent: common, uncommon, rare";
    unsigned o = 0;
    int r;
    const char *p, *end;
    if (sizeof kNote + 1u > size) return 0;
    memcpy(buf, kNote, sizeof kNote), o = (unsigned)sizeof kNote;
    for (r = 0; r < DT_ROWS; ++r) {
        char v[80];
        const char *key = DtRowKey(r);
        int vl;
        unsigned kl = (unsigned)strlen(key);
        if (r >= DT_ROWS_PAGE && DtNumsDefault(t, r)) continue;
        vl = DtFormatRowFor(r, t->num[r], v, sizeof v);  // v3.85 SH
        if (vl <= 0 || o + kl + 1u + (unsigned)vl + 2u > size) return 0;
        memcpy(buf + o, key, kl), o += kl;
        buf[o++] = '=';
        memcpy(buf + o, v, (size_t)vl), o += (unsigned)vl;
        buf[o++] = 0;
    }
    for (p = old, end = old ? old + oldLen : NULL; p && p < end && *p; p += strlen(p) + 1) {
        const char *eq = strchr(p, '=');
        char k[64], sq[64];
        size_t kl;
        if (*p == ';' || *p == '#' || !eq) continue;
        kl = (size_t)(eq - p);
        if (kl >= sizeof k) kl = sizeof k - 1;
        memcpy(k, p, kl), k[kl] = 0;
        if (DtSqueeze(k, sq, sizeof sq) && DtRowFind(sq, strlen(sq)) >= 0) continue;
        if (o + (unsigned)strlen(p) + 2u > size) return 0;
        memcpy(buf + o, p, strlen(p) + 1), o += (unsigned)strlen(p) + 1u;
    }
    if (o + 1u > size) return 0;
    buf[o] = 0;
    return o;
}
// [DropFine]: only the hand-set cells (an empty table: just the note), then the old section's unknown lines kept
static unsigned DtFormatFineSect(const DtTable *t, const char *old, unsigned oldLen, char *buf, unsigned size)
{
    static const char kNote[] = "; optional: one item's chance per kill for one enemy, in percent (Supply Drops Normal); Enemy.Item = value";
    unsigned o = 0;
    int r, i;
    const char *p, *end;
    if (sizeof kNote + 1u > size) return 0;
    memcpy(buf, kNote, sizeof kNote), o = (unsigned)sizeof kNote;
    for (r = 0; r < DT_ROWS; ++r)
        for (i = 0; i < DT_CELLS; ++i) {
            char v[24], line[96];
            int n;
            if (t->cell[r][i] < 0) continue;
            DtFormatCell(t->cell[r][i], v, sizeof v);
            n = sprintf_s(line, sizeof line, "%s.%s=%s", DtRowKey(r), DtItemKey(i), v);
            if (n <= 0 || o + (unsigned)n + 2u > size) return 0;
            memcpy(buf + o, line, (size_t)n + 1), o += (unsigned)n + 1u;
        }
    for (p = old, end = old ? old + oldLen : NULL; p && p < end && *p; p += strlen(p) + 1) {
        const char *eq = strchr(p, '=');
        char k[64];
        size_t kl;
        int row, item;
        if (*p == ';' || *p == '#' || !eq) continue;
        kl = (size_t)(eq - p);
        if (kl >= sizeof k) kl = sizeof k - 1;
        memcpy(k, p, kl), k[kl] = 0;
        if (DtCellKey(k, &row, &item)) continue;
        if (o + (unsigned)strlen(p) + 2u > size) return 0;
        memcpy(buf + o, p, strlen(p) + 1), o += (unsigned)strlen(p) + 1u;
    }
    if (o + 1u > size) return 0;
    buf[o] = 0;
    return o;
}

// ---------------------------------------------------------------- v3.80 G1: the rarity allocation ([DropRarity] <Item>=Common|..|Weapon)
// Sparse: a missing line = the item's default (kWtItems[i].drop); only non-default lines are written. A supply never holds Weapon; a
// weapon may hold any of the six. A bad word, a supply given Weapon: its default (counted, the caller logs).
static const char *const kDtRarWord[WTD_N] = { "Common", "Uncommon", "Rare", "Legendary", "Mythic", "Weapon" };
static int DtRarOfWord(const char *w)  // case ignored, spaces ignored; -1 = not a word
{
    char b[32];
    int g;
    if (!w || !DtSqueeze(w, b, sizeof b)) return -1;
    for (g = 0; g < WTD_N; ++g) {
        const char *k = kDtRarWord[g];
        size_t i;
        for (i = 0; k[i] && b[i]; ++i) {
            char a = b[i], c = k[i];
            if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
            if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
            if (a != c) break;
        }
        if (!k[i] && !b[i]) return g;
    }
    return -1;
}
static int DtRarAllowed(int item, int g)  // a supply cannot be a weapon-band item; a weapon may be anywhere
{
    return item >= 0 && item < DT_CELLS && g >= 0 && g < WTD_N && (g != WTD_WEAPON || (kWtItems[item].flags & WTF_WEAPON));
}
typedef struct { int bad, unknown; char firstBad[64]; } DtRarInfo;
static void DtParseRarity(DtTable *t, const char *sR, unsigned lR, DtRarInfo *info)  // t's rar start as DtInit left them
{
    DtRarInfo dummy;
    unsigned char seen[DT_CELLS];
    const char *p, *end;
    if (!info) info = &dummy;
    memset(info, 0, sizeof *info);
    memset(seen, 0, sizeof seen);
    for (p = sR, end = sR ? sR + lR : NULL; p && p < end && *p; p += strlen(p) + 1) {
        const char *eq = strchr(p, '=');
        char k[64], sq[64];
        size_t kl;
        int item, g;
        if (*p == ';' || *p == '#' || !eq) continue;
        kl = (size_t)(eq - p);
        if (kl >= sizeof k) kl = sizeof k - 1;
        memcpy(k, p, kl), k[kl] = 0;
        if (!DtSqueeze(k, sq, sizeof sq) || (item = DtItemFind(sq, strlen(sq))) < 0) {
            ++info->unknown;
            continue;
        }
        if (seen[item]) continue;  // (the first of a repeated key counts)
        seen[item] = 1;
        g = DtRarOfWord(eq + 1);
        if (g < 0 || !DtRarAllowed(item, g)) {
            if (!info->bad++) strcpy_s(info->firstBad, sizeof info->firstBad, p);
            continue;
        }
        t->rar[item] = (unsigned char)g;
    }
}
// v3.119.0 PRE: 1 = the section names a row (k 0, [DropTable]), a cell (1, [DropFine]) or an item (2, [DropRarity])
static int DtSectNames(const char *s, unsigned len, int k)
{
    const char *p, *end;
    for (p = s, end = s ? s + len : NULL; p && p < end && *p; p += strlen(p) + 1) {
        const char *eq = strchr(p, '=');
        char b[64], sq[64];
        size_t kl;
        int row, item;
        if (*p == ';' || *p == '#' || !eq) continue;
        kl = (size_t)(eq - p);
        if (kl >= sizeof b) kl = sizeof b - 1;
        memcpy(b, p, kl), b[kl] = 0;
        if (k == 1 ? DtCellKey(b, &row, &item) : DtSqueeze(b, sq, sizeof sq) && (k ? DtItemFind(sq, strlen(sq)) : DtRowFind(sq, strlen(sq))) >= 0) return 1;
    }
    return 0;
}
// The three sections of a settings file. None of them names anything and the supply shares are the default ones: nobody set a drop, the table is
// DtInitDefault's (returns 1). Else a missing line means what it always did (DtInit): never half of the one and half of the other.
static int DtReadSects(DtTable *t, const char *sT, unsigned lT, const char *sF, unsigned lF, const char *sR, unsigned lR, int sharesDefault, DtParseInfo *info, DtRarInfo *rinfo)
{
    DtParseSections(t, sT, lT, sF, lF, info);
    DtParseRarity(t, sR, lR, rinfo);
    if (!sharesDefault || DtSectNames(sT, lT, 0) || DtSectNames(sF, lF, 1) || DtSectNames(sR, lR, 2)) return 0;
    DtInitDefault(t);
    return 1;
}
// [DropRarity] text: a note, then one line per item whose rarity is not its default, then the old section's lines of no item kept.
// 0 = does not fit.
static unsigned DtFormatRaritySect(const DtTable *t, const char *old, unsigned oldLen, char *buf, unsigned size)
{
    static const char kNote[] = "; optional: the rarity of an item (Common, Uncommon, Rare, Legendary, Mythic, Weapon); a missing line = its default";
    unsigned o = 0;
    int i;
    const char *p, *end;
    if (sizeof kNote + 1u > size) return 0;
    memcpy(buf, kNote, sizeof kNote), o = (unsigned)sizeof kNote;
    for (i = 0; i < DT_CELLS; ++i) {
        char line[64];
        int n;
        if (t->rar[i] == kWtItems[i].drop || t->rar[i] >= WTD_N) continue;
        n = sprintf_s(line, sizeof line, "%s=%s", kWtItems[i].key, kDtRarWord[t->rar[i]]);
        if (n <= 0 || o + (unsigned)n + 2u > size) return 0;
        memcpy(buf + o, line, (size_t)n + 1), o += (unsigned)n + 1u;
    }
    for (p = old, end = old ? old + oldLen : NULL; p && p < end && *p; p += strlen(p) + 1) {
        const char *eq = strchr(p, '=');
        char k[64], sq[64];
        size_t kl;
        if (*p == ';' || *p == '#' || !eq) continue;
        kl = (size_t)(eq - p);
        if (kl >= sizeof k) kl = sizeof k - 1;
        memcpy(k, p, kl), k[kl] = 0;
        if (DtSqueeze(k, sq, sizeof sq) && DtItemFind(sq, strlen(sq)) >= 0) continue;
        if (o + (unsigned)strlen(p) + 2u > size) return 0;
        memcpy(buf + o, p, strlen(p) + 1), o += (unsigned)strlen(p) + 1u;
    }
    if (o + 1u > size) return 0;
    buf[o] = 0;
    return o;
}

// ---------------------------------------------------------------- the edit API (for the pages of stage 3)
// Every call works on the Normal level (mult 1) and the shares / ClassTilt the caller passes (the stored Supply Weights).
// A number or a cell is clamped so the enemy's "any item" chance (DtNominalRaw) stays at or below 100 %; the call returns
// the value stored. `dirty` is set when something changed.
static double DtAnyItemNormal(const DtTable *t, int row, const unsigned *s, int tilt)
{
    double p[DT_CELLS];
    return DtNominal(t, 1.0f, row, s, tilt, p);
}
static int DtFits(const DtTable *t, int row, const unsigned *s, int tilt)
{
    double p[DT_CELLS];
    return DtNominalRaw(t, 1.0f, row, s, tilt, p) <= 1.0 + 1e-9;
}
static int DtGetNum(const DtTable *t, int row, int g) { return row >= 0 && row < DT_ROWS && g >= 0 && g < DTG_N ? (int)t->num[row][g] : -1; }
static int DtGetRar(const DtTable *t, int item) { return item >= 0 && item < DT_CELLS ? t->rar[item] : -1; }
static int DtGetCell(const DtTable *t, int row, int item) { return row >= 0 && row < DT_ROWS && item >= 0 && item < DT_CELLS ? t->cell[row][item] : -1; }
static int DtSetNum(DtTable *t, int row, int g, int value, const unsigned *s, int tilt)  // -1 = bad row / group
{
    DtTable w;
    int lo = 0, hi;
    if (row < 0 || row >= DT_ROWS || g < 0 || g >= DTG_N) return -1;
    if (value < 0) value = 0;
    if (value > DT_MAX) value = DT_MAX;
    {  // v3.85 SH: the five numbers never pass 100 % together either (a move / a tilt can leave p below the row's sum; DtParseRow would
       // scale such a row down on the next read)
        long long room = DT_MAX;
        int k;
        for (k = 0; k < DTG_N; ++k)
            if (k != g) room -= t->num[row][k];
        if (room < 0) room = 0;
        if (value > room) value = (int)room;
    }
    w = *t;
    w.num[row][g] = (unsigned)value;
    if (!DtFits(&w, row, s, tilt)) {  // the largest value that fits (the sum grows with the value)
        hi = value;
        while (lo < hi) {
            const int mid = (lo + hi + 1) / 2;
            w.num[row][g] = (unsigned)mid;
            if (DtFits(&w, row, s, tilt)) lo = mid;
            else hi = mid - 1;
        }
        value = lo;
    }
    if (t->num[row][g] != (unsigned)value) t->num[row][g] = (unsigned)value, t->dirty = 1;
    return value;
}
static int DtSetCell(DtTable *t, int row, int item, int value, const unsigned *s, int tilt)  // -1 = bad
{
    DtTable w;
    int lo = 0, hi;
    if (row < 0 || row >= DT_ROWS || item < 0 || item >= DT_CELLS) return -1;
    if (value < 0) value = 0;
    if (value > DT_MAX) value = DT_MAX;
    w = *t;
    w.cell[row][item] = value;
    if (!DtFits(&w, row, s, tilt)) {
        hi = value;
        while (lo < hi) {
            const int mid = (lo + hi + 1) / 2;
            w.cell[row][item] = mid;
            if (DtFits(&w, row, s, tilt)) lo = mid;
            else hi = mid - 1;
        }
        value = lo;
    }
    if (t->cell[row][item] != value) t->cell[row][item] = value, t->dirty = 1;
    return value;
}
static int DtSetRar(DtTable *t, int item, int g)  // v3.80 G1: -1 = bad item / a supply given Weapon / bad rarity; else the rarity stored
{
    if (!DtRarAllowed(item, g)) return -1;
    if (t->rar[item] != (unsigned char)g) t->rar[item] = (unsigned char)g, t->dirty = 1;
    return g;
}
// v3.85 SH (REVISION 1 F1): the clamp for rarity moves and share edits. Under the per-item model a move or a share can raise an enemy's
// "any item" chance (no renormalisation), so no row may be driven past 100 % silently: 1 when some row of (b, sb) is above 100 % at Normal
// and above what it was in (a, sa) (a row a hand-set list already put past 100 % may still go down or stay). tilt = ClassTilt 1.
static int DtWorseFit(const DtTable *a, const unsigned *sa, const DtTable *b, const unsigned *sb, int tilt)
{
    double pa[DT_CELLS], pb[DT_CELLS];
    int r;
    for (r = 0; r < DT_ROWS; ++r) {
        const double xb = DtNominalRaw(b, 1.0f, r, sb, tilt, pb);
        if (xb > 1.0 + 1e-9 && xb > DtNominalRaw(a, 1.0f, r, sa, tilt, pa) + 1e-12) return 1;
    }
    return 0;
}
#define DT_SET_OVER (-2)  // a rarity move refused by the clamp (DtSetRarFit): nothing changed
// a rarity move through the clamp: -1 = bad (as DtSetRar), DT_SET_OVER = refused (it would lift a row past 100 %), else the rarity stored
static int DtSetRarFit(DtTable *t, int item, int g, const unsigned *s, int tilt)
{
    DtTable w;
    if (!DtRarAllowed(item, g)) return -1;
    if (t->rar[item] == (unsigned char)g) return g;
    w = *t;
    w.rar[item] = (unsigned char)g;
    if (DtWorseFit(t, s, &w, s, tilt)) return DT_SET_OVER;
    return DtSetRar(t, item, g);
}
// a share edit through the clamp: 1 = the new shares sNew may stand, 0 = refuse the step (some row would pass 100 %)
static int DtSharesFit(const DtTable *t, const unsigned *sOld, const unsigned *sNew, int tilt) { return !DtWorseFit(t, sOld, t, sNew, tilt); }
static void DtResetRar(DtTable *t)  // every item back to its default rarity
{
    int i;
    for (i = 0; i < DT_CELLS; ++i)
        if (t->rar[i] != kWtItems[i].drop) t->rar[i] = kWtItems[i].drop, t->dirty = 1;
}
static void DtClearCell(DtTable *t, int row, int item)
{
    if (row < 0 || row >= DT_ROWS || item < 0 || item >= DT_CELLS || t->cell[row][item] < 0) return;
    t->cell[row][item] = -1, t->dirty = 1;
}
static void DtResetRow(DtTable *t, int row)  // numbers to the default, every cell cleared
{
    int g, i;
    if (row < 0 || row >= DT_ROWS || DtRowIsDefault(t, row)) return;
    for (g = 0; g < DTG_N; ++g) t->num[row][g] = DtDefaultNum(row, g);
    for (i = 0; i < DT_CELLS; ++i) t->cell[row][i] = -1;
    t->dirty = 1;
}
static void DtResetAll(DtTable *t)
{
    int r;
    for (r = 0; r < DT_ROWS; ++r) DtResetRow(t, r);
}
// "changed since the default" per row is !DtRowIsDefault; the page's "since Options opened" mark is a memcmp of two tables

#endif
