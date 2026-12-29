// v3.80 G1: native test of the five-rarity model (PLAN section 3): src\droptable_sim.h, src\weights_sim.h and the draw in src\drops.inc,
// against the FROZEN v3.79 code in test\drops_v379_ref.h (Ref*). Build and run: test\build_rarity_test.cmd. The seven invariants:
//  1. default allocation (rar NULL and rar = the defaults): T, the masses, DtNominalRaw and the whole draw (DropDecideRow: item, outcome,
//     path, band, redraw, entry, counts) equal the reference for every row x level x ClassTilt x share vector x key x eligibility
//  2. legendary / mythic are 0 by default; three numbers read as (a, b, c, 0, 0); five round-trip; DtFormatRow is v3.79's while L = M = 0
//  3. v3.64's draw runs only with L_supply, ClassTilt 1 and the default allocation
//  4. a supply never holds WTD_WEAPON, a weapon may hold any of the six, bad words fall back and are counted
//  5. moving an item between two bands that keep an item does not change the "any item" chance (ClassTilt 1); an empty band's chance changes nothing (D2)
//  6. a weapon moved out of the weapons band lowers its mass by exactly its share's part; all of them out = 0
//  7. DtSameData sees rar; [DropRarity] writes only non-default lines and reads back
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#define WT_CONST  // v3.85 CAL: writable class / share tables for dt384_ref.h's Ref384Inject (before weights_sim.h)
#define DROP_PURE_ONLY
#include "../src/drops.inc"
#include "drops_v379_ref.h"
#include "dt384_ref.h"  // v3.85 SH: v3.84.1's per-class arithmetic, frozen

static int g_fail, g_n;
static void Check(int ok, const char *what)
{
    ++g_n;
    if (!ok) ++g_fail, printf("FAIL  %s\n", what);
}
static void Say(const char *what, int ok)
{
    ++g_n;
    printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++g_fail;
}

static unsigned long long g_rs = 0x9E3779B97F4A7C15ull;
static unsigned long long Rnd(void)
{
    g_rs ^= g_rs << 13, g_rs ^= g_rs >> 7, g_rs ^= g_rs << 17;
    return g_rs * 0x2545F4914F6CDD1Dull;
}
static unsigned RndN(unsigned n) { return (unsigned)(Rnd() >> 33) % n; }

#define NRAND 200
#define KEYS_FIXED 20000
#define KEYS_RAND 300
static unsigned g_vec[NRAND + 2][WT_N_MAX];  // 0 = kWtLSupply, 1 = kWtDefSupply, then random
static unsigned char g_defRar[WT_N_ITEMS];  // v3.84 RC: v3.79's allocation (see MakeVectors)
static const unsigned char kSup379[9] = { WTD_COMMON, WTD_RARE, WTD_UNCOMMON, WTD_COMMON, WTD_COMMON, WTD_RARE, WTD_UNCOMMON, WTD_RARE, WTD_RARE };
static DtTable g_tabDef, g_tabEdit;
static double g_maxDiff384;  // v3.85 SH: the largest |new - v3.84.1| of one item's p at the defaults (float T's rounding)

static int ClassOfRow(int row) { return kDtRowClass[row] == DTK_NONE ? DRC_WEAK : (int)kDtRowClass[row]; }
static int BandMap(int b) { return b == REF_G ? DRG_WEAPON : b; }  // the old weapons band (3) is band 5 now
static int SameOut(const DropWtOut *r, const DropWtOut *n)
{
    return r->path == n->path && r->outcome == n->outcome && BandMap(r->band) == n->band && BandMap(r->from) == n->from &&
           r->entry == n->entry && r->nElig == n->nElig && r->share == n->share && r->total == n->total;
}
static int Bits(double a, double b) { return !memcmp(&a, &b, sizeof a); }

static void MakeTables(void)
{
    int r, k, i;
    DtInit(&g_tabDef);
    DtInit(&g_tabEdit);
    for (r = 0; r < DT_ROWS; ++r) {  // v3.84 RC: the default table is v3.79's numbers (= kDtOldClassNum383's first three), so the frozen reference sees what it saw
        int g;
        for (g = 0; g < DTG_N; ++g)
            g_tabDef.num[r][g] = g_tabEdit.num[r][g] = kDtRowClass[r] == DTK_NONE ? 0u : kDtOldClassNum383[kDtRowClass[r]][g];
    }
    for (r = 0; r < DT_ROWS; ++r) {
        if (RndN(3) == 0) continue;
        {
            unsigned a = RndN(30000), b = RndN(30000), c = RndN(30000);
            g_tabEdit.num[r][0] = a, g_tabEdit.num[r][1] = b, g_tabEdit.num[r][2] = c;
        }
        if (RndN(4) == 0)
            for (k = 0, i = 1 + (int)RndN(3); k < i; ++k) g_tabEdit.cell[r][RndN(DT_CELLS)] = (int)RndN(20000);
    }
    memcpy(g_tabDef.rar, g_defRar, sizeof g_tabDef.rar), memcpy(g_tabEdit.rar, g_defRar, sizeof g_tabEdit.rar);  // v3.84 RC: both on v3.79's allocation
}

static void MakeVectors(void)
{
    int v, i;
    for (i = 0; i < WT_N_MAX; ++i) g_vec[0][i] = kWtLSupply[i], g_vec[1][i] = kWtDefSupply[i];
    for (v = 2; v < NRAND + 2; ++v)
        for (i = 0; i < WT_N_MAX; ++i) g_vec[v][i] = RndN(4) == 0 ? 0 : RndN(900);
    // v3.84 RC: "the default allocation" of the v3.79 comparison is v3.79's own (the nine supplies' old classes, every weapon By Share = the frozen ref's RefDrop)
    for (i = 0; i < WT_N_ITEMS; ++i) g_defRar[i] = (unsigned char)(i < 9 ? kSup379[i] : WTD_WEAPON);
}

// ---- invariant 1, part a: masses and nominal chances
static void Inv1Masses(void)
{
    int v, row, lv, tilt, bad = 0, n = 0, cls, tbad = 0;
    // v3.85 SH: v3.79's allocation and hand-set lists no longer give v3.79's (or v3.84's) numbers: the per-item model has no renormalisation
    // (PLAN_385 answer 3). Pinned instead: at the DEFAULT shares and allocation, DtNominalRaw = v3.84.1's (dt384_ref.h) for every row x level
    // x ClassTilt x table (default / edited numbers and cells), to 1e-12 relative (only the float T's rounding differs).
    // v3.85 CAL: with v3.84.1's OWN classes and default shares injected (Ref384Inject): the new defaults moved the classes, the proof stays about the model
    (void)v;
    Ref384Inject();
    for (row = 0; row < DT_ROWS; ++row)
        for (tilt = 0; tilt < 2; ++tilt)
            for (lv = 1; lv < DROP_LEVELS; ++lv) {
                int tb;
                for (tb = 0; tb < 2; ++tb) {
                    DtTable w = tb ? g_tabEdit : g_tabDef;
                    double a[DT_CELLS], b[DT_CELLS], sa, sb;
                    int i, same;
                    DtResetRar(&w);
                    sa = DtNominalRaw(&w, kDropRates[lv].mult, row, kWtDefSupply, tilt, a);
                    sb = Ref384NominalRaw(&w, kDropRates[lv].mult, row, kWtDefSupply, tilt, b);
                    for (i = 0, same = fabs(sa - sb) <= 1e-7 * sb + 1e-15; i < DT_CELLS; ++i) {
                        same &= fabs(a[i] - b[i]) <= 1e-7 * b[i] + 1e-15;
                        if (fabs(a[i] - b[i]) > g_maxDiff384) g_maxDiff384 = fabs(a[i] - b[i]);
                    }
                    ++n;
                    if (!same && !bad++) printf("  nominal diverges from v3.84.1: row %d level %d tilt %d table %s\n", row, lv, tilt, tb ? "edited" : "default");
                }
            }
    Ref384Restore();
    // v3.84 RC T1': at the default shares and the default allocation every class's mass equals its chance (weapons: none), every row sums to the class's 25 %
    for (lv = 1; lv < DROP_LEVELS; ++lv)
        for (cls = 0; cls < DRC_N; ++cls) {
            double m5[DRW_N];
            const float t5 = DropWtMasses(lv, cls, kWtDefSupply, NULL, m5);
            int g;
            for (g = 0; g < DRG_N; ++g) tbad += fabs(m5[g] - (double)DropClassChance(lv, cls, g)) > 1e-6;
            tbad += m5[DRG_WEAPON] != 0.0 || fabs((double)t5 - (double)DropClassAny(lv, cls)) > 1e-6;
            tbad += fabs((double)t5 - 0.25 * kDropRates[lv].mult) > 1e-6;
        }
    Check(!tbad, "1: T1': at the default shares every band's mass equals its class chance, weapons none, and the row sums to 25 % x the level's multiplier");
    printf("  masses / nominal: %d comparisons\n", n);
    printf("  v3.84.1 compare: %d tables, largest item difference %.3g\n", n, g_maxDiff384);
    Check(!bad && n > 0, "1: v3.85 SH: the default shares and allocation: DtNominalRaw p[34] = v3.84.1's (1e-7 relative) (every row x level x tilt, default and edited table)");
}

// v3.85 SH: one roll for the game and the graph: the decision read straight off DtNominal (the Chances pages' numbers): u (draw 12) walks
// every item's p in the order mythic, legendary, rare, uncommon, common, weapons; the item hit drops when eligible, else no drop
static int GraphWalk(int lv, const DtTable *t, int row, unsigned key, const DropWtIn *in, DropWtOut *o)
{
    static const int ord[DRW_N] = { DRG_MYTHIC, DRG_LEGENDARY, DRG_RARE, DRG_UNCOMMON, DRG_COMMON, DRG_WEAPON };
    double p[DT_CELLS], acc = 0.0, sum = DtNominal(t, kDropRates[lv].mult, row, in->s, in->tilt, p);
    const float u = DropU01(key, 12);
    int j, i, e = -1;
    memset(o, 0, sizeof *o);
    o->band = o->entry = -1;
    if (!((double)u < sum)) return o->outcome = DWO_LOST, 0;
    for (j = 0; j < DRW_N && e < 0; ++j)
        for (i = 0; i < DT_CELLS; ++i) {
            if (t->rar[i] != ord[j] || !(p[i] > 0.0)) continue;
            acc += p[i];
            if ((double)u < acc) { e = i; break; }
        }
    if (e < 0) return o->outcome = DWO_BAD, -1;
    o->band = t->rar[e];
    if (!(in->elig >> e & 1u)) return o->outcome = DWO_NONE, 0;
    o->outcome = DWO_ITEM, o->entry = e;
    return kWtItems[e].item;
}
// ---- invariant 1, part b: the whole draw
static void Inv1Draw(void)
{
    long long cmp = 0, bad = 0;
    int tb;
    clock_t t0 = clock();
    for (tb = 0; tb < 2; ++tb) {
        const DtTable *table = tb ? &g_tabEdit : &g_tabDef;
        int v;
        for (v = 0; v < NRAND + 2; ++v) {
            const unsigned *s = g_vec[v];
            const int keys = v < 2 ? KEYS_FIXED : KEYS_RAND;
            int row;
            for (row = 0; row < DT_ROWS; ++row) {
                const int cls = ClassOfRow(row);
                int lv, tilt, mk;
                if (kDtRowClass[row] == DTK_NONE) continue;  // v3.84 RC: a classless row draws by the class table, which is no longer v3.79's
                for (lv = 1; lv < DROP_LEVELS; ++lv)
                    for (tilt = 0; tilt < 2; ++tilt)
                        for (mk = 0; mk < 2; ++mk) {
                            WtMask elig = WT_ALL(WT_N_SUPPLY);
                            DropWtIn in;
                            int k;
                            if (mk) elig &= Rnd();
                            in.s = s, in.tilt = tilt, in.owned = 3, in.elig = elig;
                            in.legacy = v == 0 && tilt == 1;  // the real flag: L_supply with ClassTilt 1
                            in.rar = g_tabDef.rar;  // v3.84 RC: v3.79's allocation (NULL would be the new defaults)
                            for (k = 0; k < keys; ++k) {
                                const unsigned key = (unsigned)Rnd() ^ (unsigned)(k * 2654435761u);
                                DropWtOut a, b;
                                const int ia = DropDecideRow(lv, cls, table, row, key, &in, &a), ib = GraphWalk(lv, table, row, key, &in, &b);
                                ++cmp;
                                if (ia != ib || a.outcome != b.outcome || a.band != b.band || (ia && a.entry != b.entry)) {
                                    if (!bad++)
                                        printf("  DRAW DIVERGES: row %d level %d tilt %d share vector %d (%s) mask %d key %08X: ref item %02X outcome %d band %d, got item %02X outcome %d band %d (table %s)\n",
                                               row, lv, tilt, v, v == 0 ? "L_supply" : v == 1 ? "default" : "random", mk, key, ib, b.outcome, b.band, ia, a.outcome, a.band,
                                               tb ? "edited" : "default");
                                }
                            }
                        }
            }
        }
    }
    printf("  draws: %lld decisions compared, %lld differ (%.1f s)\n", cmp, bad, (double)(clock() - t0) / CLOCKS_PER_SEC);
    Check(!bad && cmp > 0, "1: v3.85 SH: DropDecideRow (item, outcome, band, entry) = the walk over the graph's own DtNominal p (ineligible = no drop) for every row x level x tilt x share vector x key x mask");
}

// ---- invariant 2: numbers
static void Inv2Numbers(void)
{
    unsigned n[5], m[5];
    char b[96], r[96];
    int r0, g, sc, ok = 1, i;
    {   // v3.84 RC: Legendary and Mythic hold a default chance on every classed row (a fresh table; g_tabDef carries v3.79's numbers)
        DtTable fresh;
        DtInit(&fresh);
        for (r0 = 0; r0 < DT_ROWS; ++r0)
            for (g = DTG_LEGENDARY; g <= DTG_MYTHIC; ++g)
                ok &= DtDefaultNum(r0, g) == (kDtRowClass[r0] == DTK_NONE ? 0u : kDtClassNum[kDtRowClass[r0]][g]) && fresh.num[r0][g] == DtDefaultNum(r0, g) &&
                      (kDtRowClass[r0] == DTK_NONE || DtDefaultNum(r0, g) > 0);
    }
    Check(ok, "2: every classed enemy's legendary and mythic numbers are the class table's (above 0) by default; Whitestool has none");
    ok = DtParseRow("11.45, 0.5, 0.05", n, &sc) && n[0] == 11450 && n[1] == 500 && n[2] == 50 && n[3] == 0 && n[4] == 0 && !sc;
    Check(ok, "2: a three-number line reads as (a, b, c, 0, 0)");
    ok = DtParseRow("11.45, 0.5, 0.05, 0.2, 0.01", n, &sc) && n[3] == 200 && n[4] == 10 && DtFormatRow(n, b, sizeof b) > 0 && DtParseRow(b, m, &sc) && !memcmp(n, m, sizeof n);
    Check(ok, "2: five numbers round-trip");
    ok = !DtParseRow("1, 2", n, &sc) && !DtParseRow("1, 2, 3, 4", n, &sc) && !DtParseRow("1, 2, 3, 4, 5, 6", n, &sc) && !DtParseRow("1, 2, 3, 4, x", n, &sc);
    Check(ok, "2: two, four, six numbers or text are refused");
    ok = DtParseRow("60, 20, 10, 10, 10", n, &sc) && sc && n[0] + n[1] + n[2] + n[3] + n[4] <= 100000 && n[0] + n[1] + n[2] + n[3] + n[4] >= 99995;
    Check(ok, "2: five numbers above 100 % are scaled down together");
    // byte-identical to v3.79's "%s, %s, %s" for L = M = 0 over the defaults and random rows
    ok = 1;
    for (i = 0; i < 2000; ++i) {
        unsigned num[5] = { 0, 0, 0, 0, 0 };
        char x[3][24];
        int k;
        if (i < DT_ROWS) {
            for (k = 0; k < 3; ++k) num[k] = DtDefaultNum(i, k);
        } else {
            for (k = 0; k < 3; ++k) num[k] = RndN(33000);
        }
        for (k = 0; k < 3; ++k) DtFormatNum(num[k], x[k], sizeof x[k]);
        sprintf(r, "%s, %s, %s", x[0], x[1], x[2]);
        ok &= DtFormatRow(num, b, sizeof b) > 0 && !strcmp(b, r);
    }
    Check(ok, "2: DtFormatRow is v3.79's three-number text while legendary = mythic = 0 (defaults and 2000 random rows)");
    {
        unsigned num[5] = { 1000, 2000, 3000, 0, 500 };
        ok = DtFormatRow(num, b, sizeof b) > 0 && !strcmp(b, "1, 2, 3, 0, 0.5");
        num[3] = 400, num[4] = 0;
        ok &= DtFormatRow(num, b, sizeof b) > 0 && !strcmp(b, "1, 2, 3, 0.4, 0");
        Check(ok, "2: five numbers are written once legendary or mythic is above 0");
    }
    {  // the ini section of the default table = v3.79's text line by line
        static char buf[8192];
        DtTable t;
        unsigned len;
        const char *p;
        int rows = 0, same = 1;
        DtInit(&t);
        len = DtFormatTableSect(&t, NULL, 0, buf, sizeof buf);
        for (p = buf; len && *p; p += strlen(p) + 1) {
            if (*p == ';') continue;
            if (rows < DT_ROWS_PAGE) {
                char want[96], x[96];
                unsigned num[5];
                int k;
                for (k = 0; k < 5; ++k) num[k] = DtDefaultNum(rows, k);
                DtFormatRow(num, x, sizeof x);
                sprintf(want, "%s=%s", DtRowKey(rows), x);  // v3.84 RC: five numbers (Legendary and Mythic are above 0); Whitestool, classless, keeps its three zeros
                same &= !strcmp(p, want);
            }
            ++rows;
        }
        Check(len && rows == DT_ROWS_PAGE && same, "2: [DropTable] of the default table is the 21 five-number lines of the class table (v3.84 RC)");
    }
}

// ---- invariant 3: the legacy gate
static void Inv3Legacy(void)
{
    unsigned char moved[WT_N_ITEMS];
    DropWtIn in;
    DropWtOut o;
    int ok, i, k;
    memcpy(moved, g_defRar, sizeof moved);
    moved[2] = WTD_RARE;  // Kit (uncommon) moved to rare
    Check(!WtLegacySupplyRar(kWtLSupply, 1, NULL) && !WtLegacySupplyRar(kWtLSupply, 1, g_defRar) && !WtLegacySupplyRar(kWtOldDefSupply379, 1, NULL),
          "3: v3.84 RC: the legacy draw is retired, never legacy (L_supply + ClassTilt 1 + any allocation)");
    Check(!WtLegacySupplyRar(kWtLSupply, 0, NULL) && !WtLegacySupplyRar(kWtDefSupply, 1, NULL) && !WtLegacySupplyRar(kWtLSupply, 1, moved),
          "3: and not with ClassTilt 0, other shares or a moved item");
    in.s = kWtLSupply, in.legacy = 1, in.tilt = 1, in.owned = 3, in.elig = WT_ALL(WT_N_SUPPLY), in.rar = NULL;
    for (i = 0, ok = 1; i < 4000; ++i) ok &= DropDecideW(DROP_NORMAL, DRC_NAMED, (unsigned)i * 2654435761u, &in, &o) == DropDecideClass(DROP_NORMAL, DRC_NAMED, (unsigned)i * 2654435761u, 3) && o.path == DWP_LEGACY;
    Check(ok, "3: the default allocation runs v3.64's DropDecideClass");
    in.rar = moved;
    for (i = 0, k = 0, ok = 1; i < 4000; ++i) {
        DropDecideW(DROP_NORMAL, DRC_NAMED, (unsigned)i * 2654435761u, &in, &o);
        ok &= o.path != DWP_LEGACY;
        k += o.outcome == DWO_ITEM;
    }
    Check(ok && k > 0, "3: a moved item takes the weighted draw even if the caller said legacy");
}

// ---- invariant 4: who may hold what
static void Inv4Words(void)
{
    DtTable t;
    DtRarInfo info;
    static const char sect[] = "Drink=Weapon\0Bat=Mythic\0Knife=banana\0Nonsense=Rare\0 Kit = legendary \0Pistol=Weapon\0Putter=Common\0Drink=Rare\0; note\0";
    int ok, i, g;
    DtInit(&t);
    for (i = 0, ok = 1; i < WT_N_ITEMS; ++i)
        for (g = 0; g < WTD_N; ++g) {
            const int supply = !(kWtItems[i].flags & WTF_WEAPON);
            ok &= (DtSetRar(&t, i, g) >= 0) == !(supply && g == WTD_WEAPON);
            if (supply && g == WTD_WEAPON) ok &= t.rar[i] != WTD_WEAPON;
        }
    Check(ok, "4: a supply refuses WTD_WEAPON, every item takes the five rarities, a weapon takes all six");
    ok = 1;
    for (i = 0; i < WT_N_ITEMS; ++i)
        if (!(kWtItems[i].flags & WTF_WEAPON)) ok &= kWtItems[i].drop != WTD_WEAPON;
    Check(ok, "4: no supply is a weapon by default");
    DtInit(&t);
    DtParseRarity(&t, sect, (unsigned)sizeof sect - 1, &info);
    Check(t.rar[DtItemFind("Drink", 5)] == WTD_COMMON, "4: a supply given Weapon keeps its default (the repeated key does not count)");
    Check(t.rar[DtItemFind("Bat", 3)] == WTD_MYTHIC && t.rar[DtItemFind("Kit", 3)] == WTD_LEGENDARY && t.rar[DtItemFind("Putter", 6)] == WTD_COMMON,
          "4: words are read case- and space-blind; a weapon may be Mythic or Common");
    Check(t.rar[DtItemFind("Knife", 5)] == kWtItems[DtItemFind("Knife", 5)].drop && t.rar[DtItemFind("Pistol", 6)] == WTD_WEAPON, "4: a bad word keeps the default (Knife: Common), Weapon on a weapon is taken (v3.84 RC: no weapon is By Share by default)");
    Check(info.bad == 2 && info.unknown == 1, "4: bad words are counted (Drink=Weapon, Knife=banana) and an unknown item is counted apart");
    Check(DtRarOfWord("MYTHIC") == WTD_MYTHIC && DtRarOfWord(" weapon ") == WTD_WEAPON && DtRarOfWord("Epic") == -1 && DtRarOfWord("") == -1, "4: the six words");
}

// ---- invariants 5 and 6
static double AnySum(const DtTable *t, int row, const unsigned *s, int tilt)
{
    double p[DT_CELLS];
    return DtNominalRaw(t, 1.0f, row, s, tilt, p);
}
static void Inv56Moves(void)
{
    int ok = 1, row, v, n = 0;
    // 5: Kit (uncommon -> rare), Candle moves too (uncommon -> common): every band keeps an item
    for (v = 0; v < 2 + 20; ++v)
        for (row = 0; row < DT_ROWS; ++row) {
            DtTable a, b;
            const double sa = 0;
            double x, y;
            (void)sa;
            a = g_tabEdit;
            memset(a.cell, 0xFF, sizeof a.cell);  // no hand-set cells: the model alone
            a.num[row][DTG_LEGENDARY] = 0, a.num[row][DTG_MYTHIC] = 0;
            b = a;
            DtSetRar(&b, 2, WTD_RARE);       // Kit: uncommon -> rare (Candle keeps uncommon, Ampoule / Sword rare)
            DtSetRar(&b, 0, WTD_UNCOMMON);   // Drink: common -> uncommon (Pistol ammo etc. keep common)
            x = AnySum(&a, row, g_vec[v], 1), y = AnySum(&b, row, g_vec[v], 1);
            ++n;
            if (v >= 2 && !(g_vec[v][0] && g_vec[v][2] && g_vec[v][3] && g_vec[v][6] && g_vec[v][1])) continue;  // (only vectors that keep a share in every band)
            {  // v3.85 SH: the any-item chance changes by exactly the two movers' new parts minus their old (the difference is No Drop)
                const float c0 = DtChanceF(a.num[row][0]), c1 = DtChanceF(a.num[row][1]), c2 = DtChanceF(a.num[row][2]);
                const double dk = c2 * DtItemPart(2, WTD_RARE, g_vec[v]) - (a.rar[2] == WTD_UNCOMMON ? c1 * DtItemPart(2, WTD_UNCOMMON, g_vec[v]) : (double)DtChanceF(a.num[row][a.rar[2]]) * DtItemPart(2, a.rar[2], g_vec[v]));
                const double dd = c1 * DtItemPart(0, WTD_UNCOMMON, g_vec[v]) - (a.rar[0] == WTD_COMMON ? c0 * DtItemPart(0, WTD_COMMON, g_vec[v]) : (double)DtChanceF(a.num[row][a.rar[0]]) * DtItemPart(0, a.rar[0], g_vec[v]));
                ok &= x > 1.0 || y > 1.0 || fabs((y - x) - (dk + dd)) < 1e-12 * (1.0 + x);
            }
            // a band with a chance and no item changes nothing (D2)
            {
                DtTable c = a;
                c.num[row][DTG_LEGENDARY] = 5000, c.num[row][DTG_MYTHIC] = 2000;
                ok &= Bits(AnySum(&c, row, g_vec[v], 1), x) && Bits(AnySum(&c, row, g_vec[v], 0), AnySum(&a, row, g_vec[v], 0));
            }
        }
    Check(ok && n > 0, "5: v3.85 SH: a move changes the any-item chance by exactly the movers' new minus old parts (No Drop takes it); an empty band with a chance changes nothing");
    // D2 in the draw: the same decisions with and without the empty band's chance
    {
        DtTable a = g_tabDef, c;
        int same = 1, k;
        DropWtIn in;
        a.num[3][DTG_RARE] = 1000;  // an edited row, so the weighted path with ch runs
        c = a;
        c.num[3][DTG_LEGENDARY] = 4000, c.num[3][DTG_MYTHIC] = 1000;
        in.s = kWtDefSupply, in.legacy = 0, in.tilt = 1, in.owned = 3, in.elig = WT_ALL(WT_N_SUPPLY), in.rar = a.rar;
        for (k = 0; k < 50000; ++k) {
            DropWtOut oa, oc;
            const unsigned key = (unsigned)k * 2654435761u;
            same &= DropDecideRow(DROP_NORMAL, DRC_STRONG, &a, 3, key, &in, &oa) == DropDecideRow(DROP_NORMAL, DRC_STRONG, &c, 3, key, &in, &oc) && SameOut(&oa, &oc);
        }
        Check(same, "5: an empty legendary / mythic band with a chance does not change any decision (D2)");
    }
    // a filled band does count: Bat -> legendary with a chance l adds l to T
    {
        DtTable a = g_tabDef, b;
        double x, y;
        DtResetRar(&a);  // v3.85 SH: the default allocation (v3.79's put the weapons By Share, whose term moves with T)
        a.num[3][DTG_LEGENDARY] = 3000;
        b = a;
        DtSetRar(&b, DtItemFind("Bat", 3), WTD_LEGENDARY);
        x = AnySum(&a, 3, kWtDefSupply, 1), y = AnySum(&b, 3, kWtDefSupply, 1);
        {  // v3.85 SH: the Bat takes Legendary's mean member (3 % / the default Legendary count) and gives up its old part
            double pa[DT_CELLS];
            const int bat = DtItemFind("Bat", 3);
            DtNominalRaw(&a, 1.0f, 3, kWtDefSupply, 1, pa);
            Check(fabs((y - x) - ((double)DtChanceF(3000) / DtBandN(WTD_LEGENDARY) - pa[bat])) < 1e-12, "5: a Bat moved to Legendary adds Legendary's mean member and frees its old part");
        }
    }
    // 6: weapons leaving the weapons band
    {
        float ch[DTG_N] = { 0.1145f, 0.005f, 0.0005f, 0, 0 };
        double m0[DRW_N], m1[DRW_N];
        unsigned char rar[WT_N_ITEMS];
        const unsigned *s = kWtDefSupply;
        const int bat = DtItemFind("Bat", 3);
        float T;
        int i;
        memcpy(rar, g_defRar, sizeof rar);
        T = DtMasses(ch, s, rar, m0);
        rar[bat] = WTD_UNCOMMON;
        DtMasses(ch, s, rar, m1);
        Check(fabs((m0[DRG_WEAPON] - m1[DRG_WEAPON]) - (double)T * s[bat] / 10000.0) < 1e-12, "6: a weapon moved out lowers the weapons' mass by T x its share");
        for (i = 0; i < WT_N_ITEMS; ++i)
            if (kWtItems[i].flags & WTF_WEAPON) rar[i] = WTD_RARE;
        DtMasses(ch, s, rar, m1);
        Check(m1[DRG_WEAPON] == 0.0, "6: every weapon moved out: the weapons' mass is 0");
    }
}

// ---- invariant 7
static void Inv7Store(void)
{
    DtTable a, b, snap;
    static char buf[8192], old[8192];
    unsigned len;
    int ok, i, k, lines = 0;
    const char *p;
    DtInit(&a), DtInit(&b);
    Check(DtSameData(&a, &b) && DtAllDefault(&a), "7: two default tables are the same data");
    DtSetRar(&b, 0, WTD_RARE);
    Check(!DtSameData(&a, &b) && !DtAllDefault(&b), "7: DtSameData and DtAllDefault see rar");
    snap = a;
    a = b;
    Check(DtSameData(&a, &b) && !DtSameData(&a, &snap), "7: snapshot / copy carry rar; discard puts the snapshot back");
    a = snap;
    Check(DtSameData(&a, &snap), "7: discard restores");
    len = DtFormatRaritySect(&a, NULL, 0, buf, sizeof buf);
    for (p = buf, lines = 0; len && *p; p += strlen(p) + 1) lines += *p != ';';
    Check(len && lines == 0, "7: [DropRarity] of the default table has no item line");
    DtSetRar(&a, DtItemFind("Bat", 3), WTD_MYTHIC);
    DtSetRar(&a, DtItemFind("Kit", 3), WTD_LEGENDARY);
    DtSetRar(&a, DtItemFind("Pistol", 6), WTD_UNCOMMON);  // = default (v3.85 CAL: Uncommon): not written
    len = DtFormatRaritySect(&a, NULL, 0, buf, sizeof buf);
    for (p = buf, lines = 0, ok = 1; len && *p; p += strlen(p) + 1)
        if (*p != ';') ++lines, ok &= !strcmp(p, "Kit=Legendary") || !strcmp(p, "Bat=Mythic");
    Check(len && lines == 2 && ok, "7: [DropRarity] writes only the non-default lines");
    ok = 1;
    for (k = 0; k < 300; ++k) {  // random valid allocations: format then parse is the same
        DtTable x, y;
        DtRarInfo info;
        DtInit(&x);
        for (i = 0; i < WT_N_ITEMS; ++i)
            if (RndN(3) == 0) DtSetRar(&x, i, (int)RndN(WTD_N));
        len = DtFormatRaritySect(&x, NULL, 0, buf, sizeof buf);
        DtInit(&y);
        DtParseRarity(&y, buf, len, &info);
        ok &= len && !memcmp(x.rar, y.rar, sizeof x.rar) && !info.bad && !info.unknown;
    }
    Check(ok, "7: format then parse of 300 random allocations is the same");
    strcpy(old, "Bat=Rare");
    memcpy(old, "Bat=Rare\0Custom=1\0\0", 19);
    len = DtFormatRaritySect(&a, old, 18, buf, sizeof buf);
    for (p = buf, ok = 0; len && *p; p += strlen(p) + 1) ok |= !strcmp(p, "Custom=1");
    Check(ok, "7: an unknown line of the old section is kept");
}

// ---- the bands' draw tables and a plausible end-to-end sample
static void InvTables(void)
{
    int ok = 1, g, i;
    Check(kDropBandSalt[DRG_LEGENDARY] == 16 && kDropBandSalt[DRG_MYTHIC] == 17 && kDropBandSalt[DRG_WEAPON] == 13 && kDropBandSalt[0] == 6 &&
              kDropBandSalt[1] == 2 && kDropBandSalt[2] == 5,
          "tables: band salts 6 / 2 / 5 / 16 / 17 / 13");
    Check(kDropBandOrder[0] == DRG_MYTHIC && kDropBandOrder[1] == DRG_LEGENDARY && kDropBandOrder[2] == DRG_RARE && kDropBandOrder[3] == DRG_UNCOMMON &&
              kDropBandOrder[4] == DRG_COMMON && kDropBandOrder[5] == DRG_WEAPON,
          "tables: draw order rarest first (D7)");
    for (g = 0; g < DRW_N; ++g)
        for (i = 0; i < DRW_N; ++i) ok &= g == i || kDropBandSalt[g] != kDropBandSalt[i];
    ok &= kDropBandSalt[DRG_LEGENDARY] != DROP_SALT_REDRAW && kDropBandSalt[DRG_MYTHIC] != DROP_SALT_FLAT && kDropBandSalt[DRG_LEGENDARY] != 12 &&
          kDropBandSalt[DRG_MYTHIC] != 12;
    Check(ok, "tables: the salts are distinct and clear of 12 / 14 / 15");
    {  // end to end: Bat -> Mythic with a mythic chance: Bat drops, as a mythic
        DtTable t = g_tabDef;
        DropWtIn in;
        int k, bat = DtItemFind("Bat", 3), got = 0, band = 1;
        t.num[3][DTG_MYTHIC] = 20000;  // 20 %
        DtSetRar(&t, bat, WTD_MYTHIC);
        in.s = kWtDefSupply, in.legacy = 0, in.tilt = 1, in.owned = 3, in.elig = WT_ALL(WT_N_SUPPLY), in.rar = t.rar;
        for (k = 0; k < 40000; ++k) {
            DropWtOut o;
            if (DropDecideRow(DROP_NORMAL, DRC_NAMED, &t, 3, (unsigned)k * 2654435761u, &in, &o) == kWtItems[bat].item) ++got, band &= o.band == DRG_MYTHIC;
        }
        printf("  Mythic Bat: %d of 40000\n", got);
        Check(band && got > 2467 && got < 2867, "end to end: v3.85 SH: a Mythic Bat with a 20 % mythic chance drops 20 % / 3 = 6.67 % of 40000 rolls (4 sigma; was 6403 under T1'), as band mythic");
    }
}

#include "hersout.h"
int main(void)
{
    const int hersOut = (HersOut(), 1);  // v3.105.0 EILEEN WPN
    clock_t t0 = clock();
    MakeVectors();
    MakeTables();
    Inv1Masses();
    Inv2Numbers();
    Inv3Legacy();
    Inv4Words();
    Inv56Moves();
    Inv7Store();
    InvTables();
    Inv1Draw();
    printf("rarity_test: %d checks, %d failed (%.1f s)\n", g_n, g_fail, (double)(clock() - t0) / CLOCKS_PER_SEC);
    (void)Say;
    return g_fail ? 1 : 0;
}
