// v3.85 SH (PLAN_385 REVISION 1 F1 / F4 / F5 / F8): native test of the per-item drop model in src\droptable_sim.h (DtItemP, DtNominal,
// DtItemBasis, the clamp, the three-number read rule), the one roll in src\drops.inc (DropDecideP via DropDecideRow) and the Item Rarity
// graph in src\chances_sim.h (CnFillRarityGraphE, CnWeaponsAvg). Build and run: test\build_share385_test.cmd.
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define WT_CONST  // v3.85 CAL: writable class / share tables for dt384_ref.h's Ref384Inject (before weights_sim.h)
#define DROP_PURE_ONLY
#include "../src/drops.inc"
#include "../src/chances_sim.h"
#include "dt384_ref.h"

static int g_fail, g_n;
static void Say(const char *what, int ok)
{
    ++g_n;
    printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++g_fail;
}
static int Key(const char *k) { return DtItemFind(k, strlen(k)); }
static unsigned KeyOf(int i, int salt) { return DropHash4((unsigned)i, 0x385u + (unsigned)salt, 0x5Bu, 0x1Du); }
static double ClassSum(const double *p, const unsigned char *rar, int g)
{
    double s = 0.0;
    int i;
    for (i = 0; i < DT_CELLS; ++i) s += DtRar(rar, i) == g ? p[i] : 0.0;
    return s;
}

// 1. at the default settings every per-item and per-class number equals v3.84.1's (dt384_ref.h, the frozen old functions)
static void TestDefaults384(void)
{
    Ref384Inject();  // v3.84.1's classes and default shares are the model's defaults for this whole test (restored at its end)
    static const float mults[4] = { 0.25f, 0.5f, 1.0f, 2.0f };
    DtTable t;
    double worst = 0.0;
    int r, m, tilt, cells, i, g, ok = 1;
    for (cells = 0; cells < 3; ++cells) {
        DtInit(&t);
        if (cells >= 1) t.cell[0][Key("Drink")] = 6000, t.cell[16][Key("Sword")] = 2500, t.cell[3][Key("Bat")] = 1000;
        if (cells == 2) t.num[3][0] = 50000, t.num[16][4] = 3000, t.num[20][1] = 0;  // edited numbers (the default shares still)
        for (r = 0; r < DT_ROWS; ++r)
            for (m = 0; m < 4; ++m)
                for (tilt = 0; tilt < 2; ++tilt) {
                    double a[DT_CELLS], b[DT_CELLS];
                    const double sa = DtNominal(&t, mults[m], r, kWtDefSupply, tilt, a), sb = Ref384Nominal(&t, mults[m], r, kWtDefSupply, tilt, b);
                    ok &= fabs(sa - sb) <= 1e-7 * sb + 1e-15;
                    for (i = 0; i < DT_CELLS; ++i) {
                        ok &= fabs(a[i] - b[i]) <= 1e-7 * b[i] + 1e-15;
                        if (fabs(a[i] - b[i]) > worst) worst = fabs(a[i] - b[i]);
                    }
                    for (g = 0; g <= DTG_N; ++g) ok &= fabs(ClassSum(a, t.rar, g) - ClassSum(b, t.rar, g)) <= 1e-7 * ClassSum(b, t.rar, g) + 1e-15;
                }
    }
    printf("      largest item difference to v3.84.1: %.3g (a chance of 1 = 100 %%; the display step is 1e-5)\n", worst);
    Say("defaults: every row x Drop Rate x ClassTilt x (no cell / cells / edited numbers): each item and each class = v3.84.1's (1e-7 relative)", ok);
    {  // the Item Rarity graph and the class legend at the defaults
        GrIn g0;
        char title[64];
        double avg[DT_CELLS] = { 0 }, p[DT_CELLS];
        int rows = 0;
        DtInit(&t);
        CnFillRarityGraph(&g0, &t, kWtDefSupply, 1, -1, GR_PIE, 0, 0, 440, 160, title, sizeof title, 1.0f);
        for (r = 0; r < WT_N_ENEMIES; ++r) {
            if (kDtRowClass[r] == DTK_NONE) continue;
            Ref384Nominal(&t, 1.0f, r, kWtDefSupply, 1, p);
            for (i = 0; i < DT_CELLS; ++i) avg[i] += p[i];
            ++rows;
        }
        for (i = 0, ok = 1; i < DT_CELLS; ++i) ok &= fabs(g0.e[i].v - avg[i] / rows * 100.0) < 1e-5;
        Say("defaults: the Item Rarity graph's 34 values = v3.84.1's averages (1e-5 %)", ok && fabs(g0.rest - 75.0) < 1e-4);
    }
    Say("injection: during this test the classes and shares are v3.84.1's (class sums 8290 / 1400 / 240 / 40 / 30)",
        DtBandD(WTD_COMMON) == 8290 && DtBandD(WTD_UNCOMMON) == 1400 && DtBandD(WTD_RARE) == 240 && DtBandD(WTD_LEGENDARY) == 40 && DtBandD(WTD_MYTHIC) == 30);
    Ref384Restore();
}

// 1b. v3.85 CAL (task item 5 ii): the NEW defaults pinned by fixed vectors: every item's % per kill on the five enemy classes (x1, every item eligible)
static const double kNewPct[DTK_N][34] = {  // % per kill at x1, items in kWtItems order, computed by scratchCAL\derive.py (p = row[class] x share / class sum)
    { 10.2887658228, 0.0968615143, 1.3244473342, 10.2887658228, 1.3244473342, 0.0166666667, 0.5572953737, 0.0166666667, 0.0166666667, 0.2241561181, 0.2241561181, 0.0047449585, 0.2241561181, 0.0007846214, 0.0007846214, 0.0007846214, 0.0390117035, 0.0047449585, 0.0047449585, 0.0047449585, 0.0047449585, 0.0390117035, 0.0390117035, 0.0047449585, 0.0047449585, 0.0390117035, 0.0047449585, 0.0047449585, 0.0390117035, 0.0390117035, 0.0007846214, 0.0390117035, 0.0390117035, 0.0390117035 },
    { 8.5094145570, 0.1452922715, 2.6488946684, 8.5094145570, 2.6488946684, 0.0250000000, 1.1145907473, 0.0250000000, 0.0250000000, 0.1853902954, 0.1853902954, 0.0094899170, 0.1853902954, 0.0011769321, 0.0011769321, 0.0011769321, 0.0780234070, 0.0094899170, 0.0094899170, 0.0094899170, 0.0094899170, 0.0780234070, 0.0780234070, 0.0094899170, 0.0094899170, 0.0780234070, 0.0094899170, 0.0094899170, 0.0780234070, 0.0780234070, 0.0011769321, 0.0780234070, 0.0780234070, 0.0780234070 },
    { 7.2747626582, 0.2421537858, 3.5318595579, 7.2747626582, 3.5318595579, 0.0416666667, 1.4861209964, 0.0416666667, 0.0416666667, 0.1584915612, 0.1584915612, 0.0126532226, 0.1584915612, 0.0019615536, 0.0019615536, 0.0019615536, 0.1040312094, 0.0126532226, 0.0126532226, 0.0126532226, 0.0126532226, 0.1040312094, 0.1040312094, 0.0126532226, 0.0126532226, 0.1040312094, 0.0126532226, 0.0126532226, 0.1040312094, 0.1040312094, 0.0019615536, 0.1040312094, 0.1040312094, 0.1040312094 },
    { 5.0838607595, 0.9686151432, 3.5318595579, 5.0838607595, 3.5318595579, 0.1666666667, 4.6441281139, 0.1666666667, 0.1666666667, 0.1107594937, 0.1107594937, 0.0395413207, 0.1107594937, 0.0078462142, 0.0078462142, 0.0078462142, 0.1040312094, 0.0395413207, 0.0395413207, 0.0395413207, 0.0395413207, 0.1040312094, 0.1040312094, 0.0395413207, 0.0395413207, 0.1040312094, 0.0395413207, 0.0395413207, 0.1040312094, 0.1040312094, 0.0078462142, 0.1040312094, 0.1040312094, 0.1040312094 },
    { 5.3259493671, 1.4529227148, 3.5318595579, 5.3259493671, 3.5318595579, 0.3333333333, 3.2508896797, 0.3333333333, 0.3333333333, 0.1160337553, 0.1160337553, 0.0276789245, 0.1160337553, 0.0117693213, 0.0117693213, 0.0117693213, 0.1040312094, 0.0276789245, 0.0276789245, 0.0276789245, 0.0276789245, 0.1040312094, 0.1040312094, 0.0276789245, 0.0276789245, 0.1040312094, 0.0276789245, 0.0276789245, 0.1040312094, 0.1040312094, 0.0117693213, 0.1040312094, 0.1040312094, 0.1040312094 },
};
static void TestNewDefaults(void)
{
    DtTable t;
    double p[DT_CELLS], tot[DTK_N][DTG_N], mx = 0.0;
    static const int kRep[DTK_N] = { 0, 3, 10, 16, 20 };  // Hummer, GumHead, Victim01, Cynthia, Walter
    int k, i, g, ok = 1, ok2 = 1, nw = 0;
    DtInit(&t);
    for (k = 0; k < DTK_N; ++k) {
        DtNominal(&t, 1.0f, kRep[k], kWtDefSupply, 1, p);
        for (g = 0; g < DTG_N; ++g) tot[k][g] = 0.0;
        for (i = 0; i < DT_CELLS; ++i) {
            const double want = i < WT_N_HENRY ? kNewPct[k][i] : 0.0;  // v3.105.0 EILEEN WPN: hers never drop at the defaults
            const double v = p[i] * 100.0, d = fabs(v - want);
            ok &= d <= 1e-5 * want + 1e-9;
            if (d > mx) mx = d;
            tot[k][DtRar(t.rar, i)] += v;
        }
        for (g = 0; g < DTG_N; ++g) ok2 &= fabs(tot[k][g] - kDtClassNum[k][g] / 1000.0) < 1e-4;  // a class's total = its row number (no class is empty, every item eligible)
    }
    printf("      largest difference to the pinned vectors: %.3g %%\n", mx);
    Say("new defaults: every item's % per kill on the five enemy classes = the pinned vectors (derive.py, 1e-5 relative)", ok);
    Say("new defaults: each class's total = its row number on every enemy class (no renormalisation needed: nothing is lost)", ok2);
    for (i = 0; i < DT_CELLS; ++i) nw += (kWtItems[i].flags & WTF_WEAPON) != 0 && t.rar[i] == kWtItems[i].drop;
    Say("new defaults: 30 weapons classed (v3.105.0: + Eileen's 5, no default share), none By Share; 3 / 5 / 10 / 11 / 5 members in Mythic / Legendary / Rare / Uncommon / Common",
        nw == 30 && DtBandN(WTD_MYTHIC) == 3 && DtBandN(WTD_LEGENDARY) == 5 && DtBandN(WTD_RARE) == 10 && DtBandN(WTD_UNCOMMON) == 11 && DtBandN(WTD_COMMON) == 5);
}

// 2. the Nutrition Drink moved to Mythic (weak enemy, x1, default shares): Mythic grows by one mean member, Common shrinks by exactly the
// Drink's part, No Drop takes the difference; the PLAN's worked example (Common 21.25 -> 12.19 %, Mythic 0.05 -> 0.0667 %)
static void TestDrinkMythic(void)
{
    DtTable a, b;
    double pa[DT_CELLS], pb[DT_CELLS], sa, sb;
    const int dr = Key("Drink");
    DtInit(&a);
    b = a;
    DtSetRar(&b, dr, WTD_MYTHIC);
    sa = DtNominal(&a, 1.0f, 0, kWtDefSupply, 1, pa);
    sb = DtNominal(&b, 1.0f, 0, kWtDefSupply, 1, pb);
    {
        const double cA = ClassSum(pa, a.rar, WTD_COMMON), cB = ClassSum(pb, b.rar, WTD_COMMON), mA = ClassSum(pa, a.rar, WTD_MYTHIC),
                     mB = ClassSum(pb, b.rar, WTD_MYTHIC), mean = (double)DtChanceF(50) / DtBandN(WTD_MYTHIC);
        int i, others = 1;
        printf("      Drink -> Mythic: Common %.4f -> %.4f %%, Mythic %.5f -> %.5f %%, No Drop %.4f -> %.4f %%\n", cA * 100, cB * 100, mA * 100, mB * 100,
               (1 - sa) * 100, (1 - sb) * 100);
        for (i = 0; i < DT_CELLS; ++i) others &= i == dr || pa[i] == pb[i];
        Say("Drink -> Mythic: Mythic grows by exactly one mean Mythic member (0.05 % / 3)", fabs((mB - mA) - mean) < 1e-15 && fabs(pb[dr] - mean) < 1e-15);
        Say("Drink -> Mythic: Common shrinks by exactly the Drink's part (21.25 % x 918 / 1896)", fabs((cA - cB) - pa[dr]) < 1e-15 &&
            fabs(pa[dr] - (double)DtChanceF(21250) * kWtDefSupply[dr] / DtBandD(WTD_COMMON)) < 1e-15);
        Say("Drink -> Mythic: No Drop takes the difference; every other item keeps its chance", fabs(((1 - sb) - (1 - sa)) - (pa[dr] - mean)) < 1e-12 && others);
        Say("Drink -> Mythic: the PLAN's worked example on the v3.85 defaults (Common 21.25 -> 10.961 %, Mythic 0.05 -> 0.0667 %; v3.85 CAL's shares gave 12.116 %, v3.84.1's 12.19 %)", fabs(cB * 100 - 10.9612) < 0.001 && fabs(mB * 100 - 0.0667) < 0.0001);
    }
    {  // the game rolls the same numbers: 400000 kills, the Drink's frequency = its p (4 sigma)
        DropWtIn in;
        DropWtOut o;
        long long n = 0, any = 0;
        const int N = 400000;
        int k;
        memset(&in, 0, sizeof in);
        in.s = kWtDefSupply, in.tilt = 1, in.owned = 3, in.elig = WT_ALL(WT_N_SUPPLY), in.rar = b.rar;
        for (k = 0; k < N; ++k) {
            const int it = DropDecideRow(DROP_NORMAL, DRC_WEAK, &b, 0, KeyOf(k, 1), &in, &o);
            n += it == kWtItems[dr].item, any += it != 0;
            if (it == kWtItems[dr].item && o.band != DRG_MYTHIC) n = -1000000;
        }
        Say("Drink -> Mythic in the game roll: drops at its graph chance, as a Mythic (4 sigma), the any-drop rate = the graph's sum (4 sigma)",
            fabs((double)n / N - pb[dr]) <= 4 * sqrt(pb[dr] / N) + 1e-9 && fabs((double)any / N - sb) <= 4 * sqrt(sb * (1 - sb) / N));
    }
}

// 3. an owned weapon's part goes to No Drop: for every key the decision with the weapon ineligible equals the decision without, except
// that a key that dropped the weapon now drops nothing (DWO_NONE, o.inel = the weapon)
static void TestOwnedToNoDrop(void)
{
    DtTable t;
    DropWtIn in;
    const int iron = Key("Iron5"), bat = Key("Bat");
    int k, ok = 1, hit = 0, row;
    DtInit(&t);
    memset(&in, 0, sizeof in);
    in.s = kWtDefSupply, in.tilt = 1, in.owned = 3, in.rar = t.rar;
    for (row = 0; row < DT_ROWS; ++row)
        for (k = 0; k < 40000; ++k) {
            DropWtOut a, b;
            int ia, ib;
            in.elig = WT_ALL(WT_N_SUPPLY);
            ia = DropDecideRow(DROP_ABUNDANT, DRC_WEAK, &t, row, KeyOf(k, 3 + row), &in, &a);
            in.elig = WT_ALL(WT_N_SUPPLY) & ~WT_BIT(iron) & ~WT_BIT(bat);
            ib = DropDecideRow(DROP_ABUNDANT, DRC_WEAK, &t, row, KeyOf(k, 3 + row), &in, &b);
            if (ia == kWtItems[iron].item || ia == kWtItems[bat].item) ok &= ib == 0 && b.outcome == DWO_NONE && (b.inel == iron || b.inel == bat), ++hit;
            else ok &= ia == ib && a.outcome == b.outcome;
        }
    printf("      %d keys fell on the two owned weapons\n", hit);
    Say("an owned weapon's part goes to No Drop: every other decision unchanged, its keys give no drop (26 rows x 40000 keys, Abundant)", ok && hit > 100);
    {  // the graph shows them as not dropping, and the rest grows by their average part
        GrIn g0, g1;
        char t0[64], t1[64];
        const WtMask E = WT_ALL(WT_N_SUPPLY) & ~WT_BIT(iron) & ~WT_BIT(bat);
        double w;
        CnFillRarityGraph(&g0, &t, kWtDefSupply, 1, -1, GR_PIE, 0, 0, 440, 160, t0, sizeof t0, 1.0f);
        CnFillRarityGraphE(&g1, &t, kWtDefSupply, 1, E, -1, GR_PIE, 0, 0, 440, 160, t1, sizeof t1, 1.0f);
        w = CnWeaponsAvg(&t, kWtDefSupply, 1, E, 1.0f);
        {
            double ws = 0.0;
            int i;
            for (i = 0; i < DT_CELLS; ++i) ws += (kWtItems[i].flags & WTF_WEAPON) ? g1.e[i].v : 0.0;
            Say("graph: owned weapons show 0 and dim, No Drop grows by their average part; All Weapons = the weapons' slices",
                g1.e[iron].v == 0.0 && (g1.e[iron].flags & GR_DIM) && g1.e[bat].v == 0.0 && !(g1.e[0].flags & GR_DIM) &&
                fabs((g1.rest - g0.rest) - (g0.e[iron].v + g0.e[bat].v)) < 1e-9 && fabs(w - ws) < 1e-9);
            printf("      All Weapons at the defaults: %.3f %% per average kill (%.3f %% with the two owned)\n", CnWeaponsAvg(&t, kWtDefSupply, 1, WT_ALL(WT_N_SUPPLY), 1.0f), w);
        }
    }
}

// 4. the three-number read rule
static void TestThreeNumbers(void)
{
    static const char kT[] = "Hummer=16.146, 12.499, 1.042\0SnifferDog=1, 2, 3, 0, 0\0Victim01=16.146, 8.333, 0.521\0Cynthia=99, 0.95, 0\0"
                             "Whitestool=1, 2, 3\0Walter=60, 50, 40\0\0";
    static char sT[8192];
    DtTable t, u;
    DtParseInfo info;
    unsigned len;
    DtParseSections(&t, kT, (unsigned)sizeof kT - 1, NULL, 0, &info);
    Say("three numbers: kept, Legendary / Mythic read at the enemy's default (Hummer 16.146, 12.499, 1.042 + 0.1, 0.05)",
        t.num[0][0] == 16146 && t.num[0][1] == 12499 && t.num[0][2] == 1042 && t.num[0][3] == DtDefaultNum(0, 3) && t.num[0][4] == DtDefaultNum(0, 4) &&
        (info.lmDefault & 1u));
    Say("five numbers with 0, 0 stay 0, 0", t.num[1][3] == 0 && t.num[1][4] == 0 && !(info.lmDefault >> 1 & 1u));
    Say("an old default row (v3.83's three numbers) still reads as the new default row", (info.migrated >> 10 & 1u) && DtNumsDefault(&t, 10));
    Say("only what fits under 100 % is added, Legendary first (Cynthia 99, 0.95, 0 -> L 0.05, M 0)", t.num[16][3] == 50 && t.num[16][4] == 0);
    Say("a classless row (Whitestool) adds 0, 0; a three-number row over 100 % is scaled and adds at most its rounding",
        t.num[9][3] == 0 && t.num[9][4] == 0 && (info.scaled >> 20 & 1u) && t.num[20][3] + t.num[20][4] <= 2u &&
        t.num[20][0] + t.num[20][1] + t.num[20][2] + t.num[20][3] + t.num[20][4] <= 100000u);  // (the scaling's floor may leave a thousandth or two)
    DtInit(&t);
    t.num[3][3] = 0, t.num[3][4] = 0;  // the player set Legendary / Mythic to 0 by hand
    len = DtFormatTableSect(&t, NULL, 0, sT, sizeof sT);
    DtParseSections(&u, sT, len, NULL, 0, &info);
    Say("a row with Legendary / Mythic set to 0 by hand is written with five numbers and reads back 0, 0", len && DtSameData(&t, &u) && !info.lmDefault);
}

// 5. a [DropFine] cell and the 100 % cap
static void TestFineCap(void)
{
    DtTable t;
    double p[DT_CELLS], sum;
    int v;
    DtInit(&t);
    v = DtSetCell(&t, 0, Key("Drink"), 100000, kWtDefSupply, 1);
    sum = DtNominalRaw(&t, 1.0f, 0, kWtDefSupply, 1, p);
    Say("a Drink cell asked at 100 % is clamped so Hummer's any-item chance stays <= 100 % (and one more thousandth would not fit)",
        v > 0 && v < 100000 && sum <= 1.0 + 1e-9 && fabs(p[Key("Drink")] - v / 100000.0) < 1e-12 && (t.cell[0][Key("Drink")] = v + 1, !DtFits(&t, 0, kWtDefSupply, 1)));
    t.cell[0][Key("Drink")] = v;
    sum = DtNominal(&t, 2.0f, 0, kWtDefSupply, 1, p);
    Say("... at Abundant the cell doubles and the whole row is scaled to exactly 100 %", sum == 1.0);
    {
        DropWtIn in;
        DropWtOut o;
        int k, n = 0, fine = 1;
        memset(&in, 0, sizeof in);
        in.s = kWtDefSupply, in.tilt = 1, in.owned = 3, in.elig = WT_ALL(WT_N_SUPPLY), in.rar = t.rar;
        for (k = 0; k < 100000; ++k) {
            n += DropDecideRow(DROP_ABUNDANT, DRC_WEAK, &t, 0, KeyOf(k, 5), &in, &o) != 0;
            fine &= o.path == DWP_FINE;
        }
        Say("... and the game roll then always drops (100000 of 100000), on the fine path (the flag)", n == 100000 && fine);
        DtInit(&t);
        DropDecideRow(DROP_NORMAL, DRC_WEAK, &t, 0, 1u, &in, &o);
        Say("a row without a cell rolls on the item-chance path (DWP_TILT), ClassTilt 0 on DWP_FLAT (the logs' and counters' flag)",
            o.path == DWP_TILT && (in.tilt = 0, DropDecideRow(DROP_NORMAL, DRC_WEAK, &t, 0, 1u, &in, &o), o.path == DWP_FLAT));
    }
}

// 6. division-by-zero guards and bad input
static void TestGuards(void)
{
    static const unsigned zero[WT_N_MAX];
    unsigned D0[DTG_N] = { 0 }, N0[DTG_N] = { 0 }, s[WT_N_MAX];
    DtTable t;
    double p[DT_CELLS], sum;
    DropWtIn in;
    DropWtOut o;
    int i, ok = 1, k;
    DtInit(&t);
    sum = DtNominal(&t, 1.0f, 0, zero, 1, p);
    for (i = 0; i < DT_CELLS; ++i) ok &= p[i] == 0.0;
    Say("every share 0: every p 0, sum 0", ok && sum == 0.0);
    memset(&in, 0, sizeof in);
    in.s = zero, in.tilt = 1, in.elig = WT_ALL(WT_N_SUPPLY), in.rar = t.rar;
    Say("... and the roll misses (DWO_LOST)", DropDecideRow(DROP_NORMAL, DRC_WEAK, &t, 0, 7u, &in, &o) == 0 && o.outcome == DWO_LOST);
    Say("DtItemPartDN: no default share sum / no default member -> 0 (the fallback divisor 0 too)",
        DtItemPartDN(0, WTD_COMMON, kWtDefSupply, D0, N0) == 0.0 && DtItemPartDN(Key("Sword"), WTD_COMMON, kWtDefSupply, D0, N0) == 0.0 &&
        DtItemPartDN(-1, 0, kWtDefSupply, NULL, NULL) == 0.0 && DtItemPartDN(0, DTG_N, kWtDefSupply, NULL, NULL) == 0.0 && DtItemPartDN(0, 0, NULL, NULL, NULL) == 0.0);
    {
        unsigned N1[DTG_N] = { 0 }, Dd[DTG_N];
        int g;
        for (g = 0; g < DTG_N; ++g) Dd[g] = DtBandD(g);
        Say("a class with no default member: a moved item keeps its own default part (Sword -> Common, n_def 0: s / D_def(Mythic))",
            fabs(DtItemPartDN(Key("Sword"), WTD_COMMON, kWtDefSupply, Dd, N1) - (double)kWtDefSupply[Key("Sword")] / DtBandD(WTD_MYTHIC)) < 1e-15);
    }
    Say("bad level / no shares / no row and no class: no drop, DWO_BAD",
        DropDecideRow(DROP_OFF, DRC_WEAK, &t, 0, 1u, &in, &o) == 0 && o.outcome == DWO_BAD && (in.s = NULL, DropDecideRow(DROP_NORMAL, DRC_WEAK, &t, 0, 1u, &in, &o) == 0) &&
        o.outcome == DWO_BAD && (in.s = kWtDefSupply, DropDecideRow(DROP_NORMAL, -1, NULL, -1, 1u, &in, &o) == 0) && o.outcome == DWO_BAD);
    {  // no row (row -1, no table): the safe fallback rolls the class's chances with the same model
        int same = 1;
        in.s = kWtDefSupply, in.elig = WT_ALL(WT_N_SUPPLY);
        for (k = 0; k < 20000; ++k) {
            DropWtOut a, b;
            same &= DropDecideRow(DROP_NORMAL, DRC_GHOST, NULL, -1, KeyOf(k, 6), &in, &a) == DropDecideRow(DROP_NORMAL, DRC_GHOST, &t, 10, KeyOf(k, 6), &in, &b);
        }
        Say("row -1 / no table: the class's chances, the same decisions as that class's default row (20000 keys)", same);
    }
    {  // random lists with zeros and moved items: never NaN, never negative, the clamp's sum guard holds
        unsigned long long x = 0x385u;
        int r;
        ok = 1;
        for (k = 0; k < 2000; ++k) {
            unsigned char rar[DT_CELLS];
            for (i = 0; i < WT_N_SUPPLY; ++i) {
                x = x * 6364136223846793005ull + 1442695040888963407ull;
                s[i] = (x >> 40) % 4 == 0 ? 0u : (unsigned)(x >> 33) % 3000u;
                rar[i] = (unsigned char)((x >> 20) % (kWtItems[i].flags & WTF_WEAPON ? WTD_N : DTG_N));
            }
            memcpy(t.rar, rar, sizeof rar);
            for (r = 0; r < DT_ROWS; ++r) {
                sum = DtNominal(&t, 2.0f, r, s, (int)(k & 1), p);
                ok &= sum >= 0.0 && sum <= 1.0;
                for (i = 0; i < DT_CELLS; ++i) ok &= p[i] >= 0.0 && p[i] == p[i];
            }
        }
        Say("2000 random lists (zeros, every item in a random class): no NaN, no negative, the sum in 0 .. 1", ok);
    }
}

// 7. the clamp for rarity moves and share edits
static void TestClamp(void)
{
    DtTable t;
    unsigned s2[WT_N_MAX];
    const int sword = Key("Sword"), drink = Key("Drink");
    int r;
    DtInit(&t);
    t.num[0][0] = 99000, t.num[0][1] = 500, t.num[0][2] = 300, t.num[0][3] = 100, t.num[0][4] = 100;  // Hummer at 100 %
    r = DtSetRarFit(&t, sword, WTD_COMMON, kWtDefSupply, 1);
    Say("a move that would lift a row past 100 % is refused (DT_SET_OVER), nothing changes", r == DT_SET_OVER && t.rar[sword] == WTD_MYTHIC && !t.dirty);
    r = DtSetRarFit(&t, drink, WTD_MYTHIC, kWtDefSupply, 1);
    Say("a move that lowers the row is taken", r == WTD_MYTHIC && t.rar[drink] == WTD_MYTHIC && t.dirty);
    Say("bad item / a supply given Weapon: -1", DtSetRarFit(&t, -1, 0, kWtDefSupply, 1) == -1 && DtSetRarFit(&t, drink, WTD_WEAPON, kWtDefSupply, 1) == -1);
    DtInit(&t);
    t.num[16][4] = 30000;  // Cynthia: Mythic 30 %
    memcpy(s2, kWtDefSupply, sizeof s2);
    s2[sword] = 9000;  // the Sword part = 9000 / 1488 = 6.05 x its class chance: 30 % x 6.05 = 181 % on Cynthia
    Say("a share step that lifts a row past 100 % is refused; a harmless one stands", !DtSharesFit(&t, kWtDefSupply, s2, 1) &&
        (s2[sword] = 20, DtSharesFit(&t, kWtDefSupply, s2, 1)));
    t.num[16][4] = 500;
    DtSetNum(&t, 16, DTG_COMMON, 100000, kWtDefSupply, 1);
    Say("DtSetNum: the five numbers never pass 100 % together (the room clamp)",
        t.num[16][0] + t.num[16][1] + t.num[16][2] + t.num[16][3] + t.num[16][4] <= 100000 &&
        t.num[16][0] + t.num[16][1] + t.num[16][2] + t.num[16][3] + t.num[16][4] >= 99990);
}

// v3.85 fix 1 (Codex pass 1, finding 1): the Item Rarity page's All Weapons group step goes through the same clamp (CnGroupStepFit,
// as chances.inc CnStep calls it with DtShareStepFits); without the clamp the same steps lift Cynthia past 100 %.
static DtTable g_fitT;
static int TestFitFn(const unsigned *sOld, const unsigned *sNew, int tilt) { return DtSharesFit(&g_fitT, sOld, sNew, tilt); }
static double MaxRaw(const DtTable *t, const unsigned *s)
{
    double p[DT_CELLS], m = 0;
    int r;
    for (r = 0; r < DT_ROWS; ++r) {
        const double x = DtNominalRaw(t, 1.0f, r, s, 1, p);
        if (x > m) m = x;
    }
    return m;
}
static void TestGroupClamp(void)
{
    unsigned s[WT_N_MAX], u[WT_N_MAX], keep[WT_N_MAX], fr[WT_N_MAX];
    const WtMask G = CnGroupMask(CNG_RWEAPON);
    int k, w = -1, refused = 0, moved = 0, overOk = 1, undoOk = 1, crossOk = 1, r, rf;
    double freeMax = 0;
    for (k = 0; k < WT_N_ITEMS && w < 0; ++k) if (G >> k & 1u) w = k;
    DtInit(&g_fitT);
    g_fitT.num[16][4] = 30000;  // Cynthia: Mythic 30 %
    Say("group clamp: a weapon of the All Weapons group moved to Mythic (its part then grows with its share)", w >= 0 && DtSetRar(&g_fitT, w, WTD_MYTHIC) == WTD_MYTHIC);
    memcpy(s, kWtDefSupply, sizeof s), memcpy(u, s, sizeof u);
    Say("group clamp: the start fits (every row <= 100 %)", MaxRaw(&g_fitT, s) <= 1.0 + 1e-9);
    for (k = 0; k < 80; ++k) {  // +2.5 % a step on All Weapons, with the clamp (s) and, from the same shares, without it (fr)
        memcpy(keep, s, sizeof keep), memcpy(fr, s, sizeof fr);
        rf = CnGroupStepFit(fr, WT_SUPPLY, WT_N_ITEMS, WT_ALL(WT_N_ITEMS), G, 250, NULL, 1);
        r = CnGroupStepFit(s, WT_SUPPLY, WT_N_ITEMS, WT_ALL(WT_N_ITEMS), G, 250, TestFitFn, 1);
        if (r == WTE_MOVED) ++moved, overOk &= MaxRaw(&g_fitT, s) <= 1.0 + 1e-9;
        else {
            if (r == WTE_CLAMP && rf == WTE_MOVED) refused = 1, crossOk = MaxRaw(&g_fitT, fr) > 1.0 + 1e-9;  // the clamp, not the range's end
            undoOk &= !memcmp(keep, s, sizeof keep);
            break;
        }
    }
    for (k = 0; k < 80; ++k) CnGroupStepFit(u, WT_SUPPLY, WT_N_ITEMS, WT_ALL(WT_N_ITEMS), G, 250, NULL, 1);
    freeMax = MaxRaw(&g_fitT, u);
    printf("group clamp: %d step(s) taken, then refused by the clamp %d; without the clamp the max row reaches %.1f %%\n", moved, refused, freeMax * 100.0);
    Say("group clamp: rising All Weapons is refused (WTE_CLAMP) at the step that would pass 100 %, before any row passes it; the refused step leaves the shares byte for byte",
        refused && moved > 0 && overOk && undoOk && crossOk);
    Say("group clamp: without the check the same steps pass 100 % (the test bites)", freeMax > 1.0 + 1e-9);
    memcpy(s, kWtDefSupply, sizeof s);
    Say("group clamp: a lowering step stands; a list other than Supply is never checked",
        CnGroupStepFit(s, WT_SUPPLY, WT_N_ITEMS, WT_ALL(WT_N_ITEMS), G, -250, TestFitFn, 1) == WTE_MOVED &&
        (memcpy(u, kWtDefItems, sizeof u), CnGroupStepFit(u, WT_ITEMS, WtListN(WT_ITEMS), WT_ALL(WT_N_ITEMS), CnGroupMask(CNG_WEAPON), 5000, TestFitFn, 1) == WTE_MOVED));
    // preset / pack loads are outside the edit clamp: a hand-set list may read past 100 %; the roll's DtNominal scales it back to 100 %
    {
        double p[DT_CELLS], raw, sc, sum = 0;
        int i;
        raw = DtNominalRaw(&g_fitT, 1.0f, 16, u, 1, p);
        sc = DtNominal(&g_fitT, 1.0f, 16, u, 1, p);
        for (i = 0; i < DT_CELLS; ++i) sum += p[i];
        Say("a loaded over-100 % list: the raw row passes 100 %, the roll-time DtNominal caps it at 100 % (sum of the item chances)",
            raw > 1.0 + 1e-9 && sum <= 1.0 + 1e-9 && sum >= 1.0 - 1e-6 && sc <= 1.0 + 1e-9);
    }
}

// 8. the Share row's basis
static void TestBasis(void)
{
    DtTable t;
    const int drink = Key("Drink"), bat = Key("Bat");
    DtInit(&t);
    Say("Share basis: Drink = its part of Common (918 / 1896); ClassTilt 0 = its share of the whole list",
        fabs(DtItemBasis(&t, drink, kWtDefSupply, 1) - 918.0 / DtBandD(WTD_COMMON)) < 1e-15 && fabs(DtItemBasis(&t, drink, kWtDefSupply, 0) - 0.0918) < 1e-15);
    DtSetRar(&t, drink, WTD_MYTHIC);
    DtSetRar(&t, bat, WTD_WEAPON);
    Say("Share basis: Drink moved to Mythic = one mean member (1 / 3); a By Share weapon = its share of the whole",
        fabs(DtItemBasis(&t, drink, kWtDefSupply, 1) - 1.0 / 3.0) < 1e-15 && fabs(DtItemBasis(&t, bat, kWtDefSupply, 1) - kWtDefSupply[bat] / 10000.0) < 1e-15);
    {
        double p0[DT_CELLS], p1[DT_CELLS];
        DtNominalRaw(&t, 1.0f, 0, kWtDefSupply, 1, p0);
        DtNominalRaw(&t, 1.0f, DTR_CYNTHIA, kWtDefSupply, 1, p1);
        Say("Share basis = p / the class's number on every enemy (Hummer, Cynthia)",
            fabs(p0[drink] / DtChanceF(t.num[0][4]) - 1.0 / 3.0) < 1e-12 && fabs(p1[drink] / DtChanceF(t.num[DTR_CYNTHIA][4]) - 1.0 / 3.0) < 1e-12);
    }
}

// 9. fixed-key seed vectors of the v3.85 roll (Hummer at Normal, default settings; Cynthia at Abundant): the item of each key (0 = none)
static void TestVectors(void)
{
    static const int kWantH[24] = { 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 9, 1, 0, 1, 0, 0, 1, 0, 9 };
    static const int kWantC[24] = { 0, 0, 2, 0, 2, 0, 9, 2, 4, 0, 2, 1, 0, 2, 11, 0, 0, 0, 0, 0, 2, 0, 33, 9 };  // v3.85 CAL: both vectors re-pinned on the new classes / shares (v3.85 CAL2: the weapons' shares fell, so two keys that hit a weapon now land elsewhere: Hummer key 13 weapon 19 -> Ampoule 1, Cynthia key 23 weapon 41 -> 33; the other 46 keys are unchanged) (v3.85 SH's pins were on v3.84.1's; the same keys now fall on the new item sets)
    DtTable t;
    DropWtIn in;
    DropWtOut o;
    int k, ok = 1;
    DtInit(&t);
    memset(&in, 0, sizeof in);
    in.s = kWtDefSupply, in.tilt = 1, in.owned = 3, in.elig = WT_ALL(WT_N_SUPPLY), in.rar = t.rar;
    printf("      vectors H:");
    for (k = 0; k < 24; ++k) {
        const int it = DropDecideRow(DROP_NORMAL, DRC_WEAK, &t, 0, (unsigned)(k + 1) * 2654435761u, &in, &o);
        printf(" %d", it), ok &= it == kWantH[k];
    }
    printf("\n      vectors C:");
    for (k = 0; k < 24; ++k) {
        const int it = DropDecideRow(DROP_ABUNDANT, DRC_NAMED, &t, DTR_CYNTHIA, (unsigned)(k + 1) * 40503u ^ 0x5EEDu, &in, &o);
        printf(" %d", it), ok &= it == kWantC[k];
    }
    printf("\n");
    Say("fixed-key vectors (24 Hummer kills at Normal, 24 Cynthia downs at Abundant, default settings) = the v3.85 pins", ok);
}

#include "hersout.h"
int main(void)
{
    const int hersOut = (HersOut(), 1);  // v3.105.0 EILEEN WPN
    TestDefaults384();
    TestNewDefaults();
    TestDrinkMythic();
    TestOwnedToNoDrop();
    TestThreeNumbers();
    TestFineCap();
    TestGuards();
    TestClamp();
    TestGroupClamp();
    TestBasis();
    TestVectors();
    printf("share385_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
