// v3.106.0 CHP: native test of src\chpages_sim.h. Build and run: test\build_chpages_test.cmd
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../src/chpages_sim.h"

#define SEEDS 2000
static int g_fail, g_n;
static unsigned g_seed, g_r;
#define CHECK(c) do { ++g_n; if (!(c)) { if (++g_fail <= 25) printf("FAIL line %d seed %u: %s\n", __LINE__, g_seed, #c); } } while (0)
static unsigned Rnd(unsigned n) { g_r = g_r * 1664525u + 1013904223u; return (g_r >> 8) % n; }
static void RandShares(unsigned *s, int n, int sparse)
{
    unsigned long long w[64];
    int i, h = n == WT_N_ITEMS ? WT_N_HENRY : n;
    for (i = 0; i < n; ++i) w[i] = sparse && !Rnd(4) ? 0 : 1 + Rnd(Rnd(3) ? 1000 : 3);
    w[Rnd(h)] += 1;
    WtApportionMin1(WT_TOTAL, w, h, s);
    for (i = h; i < n; ++i) s[i] = Rnd(300);
}
static void RandTable(DtTable *t, unsigned *s, int *tilt, float *mult)
{
    static const float kM[4] = { 0.25f, 0.5f, 1.0f, 2.0f };
    int r, g, k;
    DtInit(t);
    *tilt = Rnd(4) != 0, *mult = kM[Rnd(4)];
    if (Rnd(3)) RandShares(s, WT_N_ITEMS, 1);
    else memcpy(s, kWtDefSupply, sizeof(unsigned) * WT_N_ITEMS);
    for (k = (int)Rnd(5); k > 0; --k) { int i = (int)Rnd(DT_CELLS), c = (int)Rnd(5); if (DtRarAllowed(i, c)) t->rar[i] = (unsigned char)c; }
    for (r = 0; r < DT_ROWS; ++r) {
        if (Rnd(2) && r != CHP_NO_DEATH)
            for (g = 0; g < DTG_N; ++g) t->num[r][g] = Rnd(g ? 6000 : 30000);
        for (k = (int)Rnd(4); k > 0; --k) DtSetCell(t, r, (int)Rnd(DT_CELLS), (int)Rnd(Rnd(2) ? 300 : 8000), s, *tilt);
    }
}
static double Raw(const DtTable *t, float mult, int r, const unsigned *s, int tilt, double *p) { return DtNominalRaw(t, mult, r, s, tilt, p); }

static void Others(const DtTable *t, const DtTable *w, int row, int item)  // v3.119.0 APPLY: nothing but the item's chance (on one row; -1 = on all) moved
{
    int r, j;
    for (r = 0; r < DT_ROWS; ++r)
        for (j = 0; j < DT_CELLS; ++j)
            if (j != item || (row >= 0 && r != row)) CHECK(w->cell[r][j] == t->cell[r][j]);
    CHECK(!memcmp(w->num, t->num, sizeof w->num) && !memcmp(w->rar, t->rar, sizeof w->rar));
}
static int g_refused;
static void Over(const DtTable *t, const DtTable *w, const unsigned *s, int tilt, float mult)  // ChpOverRow against the sums themselves
{
    double p[DT_CELLS];
    int r, want = -1;
    for (r = DT_ROWS - 1; r >= 0; --r) {
        const double x = Raw(w, mult, r, s, tilt, p), y = Raw(t, mult, r, s, tilt, p);
        if (x > 1.0 + 1e-9 && x > y + 1e-12) want = r;
    }
    CHECK(ChpOverRow(t, w, s, tilt, mult) == want);
    g_refused += want >= 0;
}
static void TestDrop(void)
{
    DtTable t, w;
    unsigned s[WT_N_ITEMS];
    double p[DT_CELLS], sum;
    int tilt, r, i, m, cap;
    float mult;
    RandTable(&t, s, &tilt, &mult);
    cap = mult < 1.0f ? (int)(100000 * mult) : 100000;
    for (r = 0; r < DT_ROWS_PAGE; ++r) {
        i = (int)Rnd(DT_CELLS);
        m = (int)Rnd(Rnd(3) ? 100001 : 3000);
        if (!Rnd(10)) m = 100000;
        w = t;
        CHECK(ChpSetDrop(&w, r, i, ChpDropNow(&w, r, i, s, tilt, mult), s, tilt, mult) >= 0 && DtSameData(&w, &t));
        ChpSetDrop(&w, r, i, m, s, tilt, mult);
        Others(&t, &w, r, i);
        Over(&t, &w, s, tilt, mult);
        sum = Raw(&w, mult, r, s, tilt, p);
        if (sum <= 1.0 + 1e-9) CHECK(abs(ChpDropNow(&w, r, i, s, tilt, mult) - (m < cap ? m : cap)) <= 1);
        if (r != CHP_NO_DEATH) CHECK(fabs(ChpRowTotal(&w, r, s, tilt, mult) - (sum > 1.0 ? 1.0 : sum)) < 1e-6);
    }
}
static void TestAll(void)
{
    DtTable t, w;
    unsigned s[WT_N_ITEMS];
    double p[DT_CELLS], old[DT_ROWS], now[DT_ROWS], f, cap, sum;
    int tilt, r, i, m, got, anyZero, over = 0, big = -1;
    float mult;
    RandTable(&t, s, &tilt, &mult);
    cap = mult < 1.0f ? mult : 1.0;
    i = (int)Rnd(DT_CELLS);
    if (!Rnd(6))
        for (r = 0; r < DT_ROWS; ++r) t.cell[r][i] = 0;
    m = (int)Rnd(Rnd(3) ? 8000 : 100001);
    for (r = 0; r < DT_ROWS; ++r) {
        sum = Raw(&t, mult, r, s, tilt, p);
        over |= sum > 1.0 + 1e-9;
        DtNominal(&t, mult, r, s, tilt, p), old[r] = p[i];
    }
    w = t;
    CHECK(ChpSetDropAll(&w, i, ChpDropAll(&w, i, s, tilt, mult), s, tilt, mult) >= 0 && DtSameData(&w, &t));
    got = ChpSetDropAll(&w, i, m, s, tilt, mult);
    CHECK(got == ChpDropAll(&w, i, s, tilt, mult));
    CHECK(!memcmp(w.cell[CHP_NO_DEATH], t.cell[CHP_NO_DEATH], sizeof w.cell[0]));
    Others(&t, &w, -1, i);
    Over(&t, &w, s, tilt, mult);
    if (over || DtSameData(&w, &t) || ChpOverRow(&t, &w, s, tilt, mult) >= 0) return;  // (the page refuses such a step)
    for (r = 0, anyZero = 0, sum = 0; r < DT_ROWS; ++r) {
        CHECK(Raw(&w, mult, r, s, tilt, p) <= 1.0 + 1e-9);
        now[r] = p[i];
        if (r < DT_ROWS_PAGE && r != CHP_NO_DEATH) anyZero += old[r] == 0.0, sum += old[r];
    }
    if (!anyZero && m <= (int)(cap * 100000)) CHECK(abs(got - m) <= 1);
    if (sum == 0.0) {
        for (r = 0; r < DT_ROWS; ++r)
            if (r != CHP_NO_DEATH) CHECK(fabs(now[r] - now[0]) < 1e-12);
        return;
    }
    for (r = 0; r < DT_ROWS; ++r)  // the one factor: from the largest row under the cap
        if (r != CHP_NO_DEATH && now[r] < cap - 2e-5 && (big < 0 || old[r] > old[big])) big = r;
    if (big < 0 || !(old[big] > 0.0)) return;
    f = now[big] / old[big];
    for (r = 0; r < DT_ROWS; ++r)
        if (r != CHP_NO_DEATH && now[r] < cap - 2e-5) CHECK(fabs(now[r] - f * old[r]) <= mult * 1e-5 * (1.0 + old[r] / old[big]) + 1e-9);
}
static void TestReset(void)  // Reset This Item: the default class and chances (droptable_sim.h DtInitDefault), nothing else
{
    DtTable t, w, d;
    unsigned s[WT_N_ITEMS];
    int tilt, r, j;
    const int i = (int)Rnd(DT_CELLS);
    float mult;
    RandTable(&t, s, &tilt, &mult);
    DtInitDefault(&d);
    w = t;
    ChpResetItem(&w, i);
    CHECK(w.rar[i] == d.rar[i] && !memcmp(w.num, t.num, sizeof w.num));
    for (r = 0; r < DT_ROWS; ++r) for (j = 0; j < DT_CELLS; ++j) CHECK(w.cell[r][j] == (j == i ? d : t).cell[r][j]);
}
static void Eff(const unsigned *s, int n, WtMask E, unsigned *e) { WtEffective(s, n, n == WT_N_ITEMS ? E & ~WT_HERS_MASK : E, e); }
// v4.0.0 HUNDRED: the store, its file and the page: what the page showed at Apply, it shows again, to the last digit; nobody else's page changes
static int g_apFile, g_apFine, g_apDef, g_apHers;
static unsigned g_apMax;
static void Refile(int list, unsigned *s)  // written to the file and read again
{
    static char buf[4096];
    unsigned r[64];
    WtParseInfo wi;
    const int n = WtListN(list);
    const unsigned len = WtFormat(list, s, buf, sizeof buf);
    CHECK(len > 0);
    memset(r, 0, sizeof r);
    WtParse(list, buf, len + 1, r, &wi);
    CHECK(!memcmp(r, s, sizeof(unsigned) * (size_t)n));
    memcpy(s, r, sizeof(unsigned) * (size_t)n), ++g_apFile;
}
static void TestApply(void)
{
    const int list = Rnd(2) ? WT_ITEMS : WT_ENEMIES, n = WtListN(list);
    const unsigned *def = WtDefaults(list);
    unsigned s[64], b[64], w[64], e[64], o0[64], o1[64];
    unsigned long long F, O, F1, O1;
    int round, k, j, i;
    memset(s, 0, sizeof s);
    if (Rnd(3)) memcpy(s, def, sizeof(unsigned) * (size_t)n);
    else RandShares(s, n, Rnd(2));
    for (round = 0; round < 6; ++round) {  // (a player who edits in several worlds, one after the other)
        WtMask E = WT_ALL(n);
        int only = Rnd(12) == 0;
        if (Rnd(3)) for (k = (int)Rnd(n - 1); k >= 0; --k) E &= ~WT_BIT(Rnd(n));
        if (list == WT_ITEMS && !Rnd(3)) E &= ~WT_HERS_MASK;
        if (!E || !WtEffective(s, n, E, w)) continue;
        memcpy(b, s, sizeof s);
        CHECK(ChpShareSum(w, n) == (int)WT_TOTAL);
        for (j = 0; j < n; ++j)
            if (E >> j & 1u) CHECK(ChpShareStep(w, n, j, 1, w[j]) == (int)w[j]);  // full: no number can go up, Eileen's neither
        if (!Rnd(6)) {
            WtEffective(def, n, E, w), ++g_apDef;  // (Reset This Item on all of them)
            if (ChpShareSum(w, n) != (int)WT_TOTAL) continue;
        }
        for (k = (int)Rnd(60) + (only ? 4000 : 0); k > 0; --k) {  // steps as the page makes them
            const int was = ChpShareSum(w, n), dir = only ? -1 : Rnd(2) ? 1 : -1;
            int next;
            i = (int)Rnd(n);
            if (!(E >> i & 1u) || (only && !(E & (WT_BIT(i) - 1)))) continue;
            next = ChpShareStep(w, n, i, dir, Rnd(2) ? w[i] : 300);
            if (dir < 0) CHECK(next < (int)w[i] || !w[i]);
            else CHECK(next > (int)w[i] || was == (int)WT_TOTAL);
            w[i] = (unsigned)next;
            CHECK(ChpShareSum(w, n) <= (int)WT_TOTAL && (dir > 0 ? ChpShareSum(w, n) >= was : ChpShareSum(w, n) <= was));
        }
        if (ChpShareSum(w, n) != (int)WT_TOTAL) {  // not 100 %: Apply does nothing. Then 100 % must be in reach: any item that is stepped up long enough gets there
            CHECK(!ChpApplyShare(s, w, n, E, def) && !memcmp(s, b, sizeof s));
            do i = (int)Rnd(n); while (!(E >> i & 1u));
            for (k = 0; k < 400 && ChpShareSum(w, n) < (int)WT_TOTAL; ++k) w[i] = (unsigned)ChpShareStep(w, n, i, 1, w[i]);
            CHECK(ChpShareSum(w, n) == (int)WT_TOTAL);
        }
        CHECK(ChpApplyShare(s, w, n, E, def) == 1);
        if (Rnd(2)) Refile(list, s);
        WtEffective(s, n, E, e);
        CHECK(!memcmp(e, w, sizeof(unsigned) * (size_t)n));  // THE rule: nothing was corrected
        for (F = O = F1 = O1 = 0, j = 0; j < n; ++j) E >> j & 1u ? (F += b[j], F1 += s[j]) : (O += b[j], O1 += s[j]);
        CHECK(F1 + O1 >= WT_TOTAL && F1 + O1 <= WT_WRITTEN_MAX);
        if (F1 + O1 > g_apMax) g_apMax = (unsigned)(F1 + O1);
        if (O) {
            const double was = (double)F / (double)(F + O), is = (double)F1 / (double)(F1 + O1);
            if (F) CHECK(fabs(is - was) < 1e-9 || (was < 5e-4 && fabs(is - was) < 2.5e-4));  // the two parts stand to each other as before
            WtEffective(b, n, WT_ALL(n) & ~E, o0), WtEffective(s, n, WT_ALL(n) & ~E, o1);
            CHECK(!memcmp(o0, o1, sizeof(unsigned) * (size_t)n));  // and a page that shows only the others shows the same numbers
            g_apFine += F1 > F;
        }
        if (list == WT_ITEMS && (E & WT_HERS_MASK)) {  // the draw (Henry's 10000 and hers behind them) has the page's odds
            unsigned all[64];
            double x = 0.0, h = 0.0;
            memset(all, 0, sizeof all), WtHersScale(w, all);
            for (j = WT_N_HENRY; j < n; ++j) x += all[j];
            for (j = 0; j < WT_N_HENRY; ++j) h += w[j];
            for (j = WT_N_HENRY; h > 0.0 && j < n; ++j) CHECK(fabs(all[j] / (WT_TOTAL + x) - w[j] / (double)WT_TOTAL) < 1e-4);
            ++g_apHers;
        }
    }
}
static void TestDefaults(void)  // the lists as they ship: every entry, every scale: nobody's odds change, and the defaults come back as the defaults
{
    int list, k;
    for (list = WT_ITEMS; list <= WT_ENEMIES; ++list) {
        const int n = WtListN(list);
        const unsigned *def = WtDefaults(list);
        unsigned s[64], w[64], e[64];
        int j;
        for (k = 0; k < 2; ++k) {
            const WtMask E = k && list == WT_ITEMS ? WT_ALL(WT_N_HENRY) : WT_ALL(n);
            double S = 0.0;
            WtEffective(def, n, E, w);
            for (j = 0; j < n; ++j) S += E >> j & 1u ? def[j] : 0;
            for (j = 0; j < n; ++j) CHECK(fabs(w[j] / (double)WT_TOTAL - (E >> j & 1u ? def[j] / S : 0.0)) < 1e-4);
            for (j = 0; j < n; ++j) s[j] = 7 * def[j];
            CHECK(ChpApplyShare(s, w, n, E, def) == 1 && WtEffective(s, n, E, e) && !memcmp(e, w, sizeof(unsigned) * (size_t)n) && !memcmp(s, def, sizeof(unsigned) * (size_t)n));
            for (j = 0; j < n; ++j) {  // only this one at 100 %, Eileen's, too
                unsigned one[64];
                if (!(E >> j & 1u)) continue;
                memset(one, 0, sizeof one), one[j] = WT_TOTAL, memcpy(s, def, sizeof(unsigned) * (size_t)n);
                CHECK(ChpApplyShare(s, one, n, E, def) == 1);
                Refile(list, s);
                CHECK(WtEffective(s, n, E, e) == 1 && e[j] == WT_TOTAL);
            }
        }
    }
}
static void TestStep(void)
{
    int k, v, start = (int)Rnd(100001), m;
    if (Rnd(2)) start = (int)Rnd(1500);
    if (start < 100000) CHECK(ChpStep(ChpStep(start, 1, start), -1, start) == start);
    if (start > 0) CHECK(ChpStep(ChpStep(start, -1, start), 1, start) == start);
    for (v = start, k = 0; k < 6 && v < 100000; ++k) { m = ChpStep(v, 1, start); CHECK(m > v && ChpStep(m, -1, start) == v); v = m; }
}
static void TestIni(void)
{
    static char bt[8192], bf[65536], br[4096];
    DtTable t, u;
    unsigned s[WT_N_ITEMS], lt, lf, lr;
    int tilt, r;
    float mult;
    RandTable(&t, s, &tilt, &mult);
    ChpSetDropAll(&t, (int)Rnd(DT_CELLS), (int)Rnd(20000), s, tilt, mult);
    for (r = 0; r < DT_ROWS_PAGE; ++r) ChpSetDrop(&t, r, (int)Rnd(DT_CELLS), (int)Rnd(100001), s, tilt, mult);
    lt = DtFormatTableSect(&t, NULL, 0, bt, sizeof bt), lf = DtFormatFineSect(&t, NULL, 0, bf, sizeof bf), lr = DtFormatRaritySect(&t, NULL, 0, br, sizeof br);
    CHECK(lt && lf && lr);
    DtParseSections(&u, bt, lt, bf, lf, NULL);
    DtParseRarity(&u, br, lr, NULL);
    CHECK(DtSameData(&t, &u));
}
static void TestFixed(void)
{
    DtTable t;
    double p[DT_CELLS];
    int r, i;
    DtInit(&t);
    for (r = 0; r < DT_ROWS; ++r) {
        DtNominal(&t, 1.0f, r, kWtDefSupply, 1, p);
        for (i = 0; i < DT_CELLS; ++i) CHECK(ChpDropNow(&t, r, i, kWtDefSupply, 1, 1.0f) == (int)(p[i] * 100000.0 + 0.5));
    }
    CHECK(ChpStep(0, 1, -1) == 50 && ChpStep(50, 1, -1) == 100 && ChpStep(1000, 1, -1) == 1500 && ChpStep(2650, 1, -1) == 3000 && ChpStep(2650, -1, -1) == 2500);
    CHECK(ChpStep(0, -1, -1) == 0 && ChpStep(100000, 1, -1) == 100000 && ChpStep(1500, -1, -1) == 1000 && ChpStep(250, -1, -1) == 100);
    CHECK(ChpOdds(0.0) == 0.0 && ChpOdds(0.25) == 4.0);
    CHECK(ChpSetDrop(&t, 0, 0, 100, kWtDefSupply, 1, 0.0f) == -1 && ChpSetDropAll(&t, 0, 100, kWtDefSupply, 1, 0.0f) == -1);
}
int main(void)
{
    TestFixed();
    for (g_seed = 0; g_seed < SEEDS; ++g_seed) {
        g_r = g_seed * 2654435761u + 7;
        TestDrop(), TestAll(), TestReset(), TestApply(), TestStep(), TestIni();
    }
    CHECK(g_apFile > 200 && g_apFine > 200 && g_apDef > 50 && g_apHers > 200 && g_refused > 200);
    TestDefaults();
    printf("  Apply: %d files read again, %d finer scales, %d times the defaults, %d with Eileen's; the largest sum %u\n", g_apFile, g_apFine, g_apDef, g_apHers, g_apMax);
    printf("chpages: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
