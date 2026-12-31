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
static void TestShare(void)
{
    unsigned s[64], b[64], e[64], o[64], F, sum;
    const int n = Rnd(2) ? WT_N_ITEMS : WT_N_ENEMIES, h = n == WT_N_ITEMS ? WT_N_HENRY : n;
    const int full = Rnd(3) != 0;
    WtMask E = WT_ALL(n), touched = 0;
    int k, j, i, bp, got, want, nOn, sumT, nU, untouchedLive, movedT;
    RandShares(s, n, Rnd(2));
    if (!full)
        for (k = (int)Rnd(8); k >= 0; --k) E &= ~WT_BIT(Rnd(h));
    for (k = 0; k < 12; ++k) {
        WtMask was = touched;
        i = (int)Rnd(n);
        if (!(E >> i & 1u)) continue;
        bp = (int)Rnd(Rnd(2) ? 10001 : 700);
        if (!Rnd(12)) bp = 10000;
        memcpy(b, s, sizeof s);
        Eff(b, n, E, o);
        got = ChpSetShare(s, n, E, i, bp, &touched);
        CHECK(touched == (was | WT_BIT(i)));
        if (i >= h) {
            CHECK(got == bp && s[i] == (unsigned)bp);
            for (j = 0; j < n; ++j)
                if (j != i) CHECK(s[j] == b[j]);
            continue;
        }
        Eff(s, n, E, e);
        for (j = 0, F = 0, sum = 0; j < h; ++j) {
            sum += s[j];
            if (E >> j & 1u) F += b[j];
            else CHECK(s[j] == b[j] || !F);
        }
        CHECK(sum == WT_TOTAL || !full);
        for (j = h; j < n; ++j) CHECK(s[j] == b[j]);
        for (j = 0, sum = 0; j < h; ++j) sum += (E >> j & 1u) ? e[j] : 0;
        CHECK(sum == WT_TOTAL && got == (int)e[i]);
        if (!full) {
            if (F >= 100) {
                for (j = 0, nOn = 0; j < h; ++j) nOn += j != i && (E >> j & 1u) && o[j];
                if (nOn && bp < 10000 - nOn) CHECK(abs(got - bp) <= (int)(10000 / F + 1) * (nOn + 1));
            }
            continue;
        }
        for (j = 0, nOn = 0, sumT = 0, nU = 0; j < h; ++j) {
            if (j == i || !(E >> j & 1u) || !o[j]) continue;
            ++nOn;
            if (was >> j & 1u) sumT += o[j];
            else ++nU;
        }
        want = !nOn ? 10000 : bp < 10000 && bp > 10000 - nOn ? 10000 - nOn : bp;
        CHECK(got == want);
        if (want == (int)o[i]) continue;
        untouchedLive = 0, movedT = 0;
        for (j = 0; j < h; ++j) {
            if (j == i || !(E >> j & 1u)) continue;
            if (!o[j]) CHECK(!e[j]);
            else if (was >> j & 1u) movedT |= e[j] != o[j];
            else untouchedLive |= e[j] != 0;
            if (o[j] && 10000 - want - sumT >= nU && nU) CHECK(e[j] >= 1);
            if (o[j] && !nU && 10000 - want >= nOn) CHECK(e[j] >= 1);
        }
        CHECK(!(untouchedLive && movedT));
        if (nU && 10000 - want >= sumT) CHECK(!movedT);
    }
    {  // ini round trip
        char buf[4096];
        unsigned len, back[64];
        const int list = n == WT_N_ITEMS ? WT_ITEMS : WT_ENEMIES;
        if (full) {
            len = WtFormat(list, s, buf, sizeof buf);
            CHECK(len > 0);
            WtParse(list, buf, len, back, NULL);
            CHECK(!memcmp(back, s, sizeof(unsigned) * (size_t)n));
        }
    }
}
// v3.119.0 APPLY: steps on a page's copy (never past 100 %), then Apply, against the rule written out: what is missing goes to the entries nobody touched
// that are above 0, in proportion; without one, to all above 0
static int g_apShared, g_apAll, g_apZero;
static void TestApply(void)
{
    unsigned s[64], b[64], w[64], w0[64], e[64], F = 0, G = 0;
    const int n = Rnd(2) ? WT_N_ITEMS : WT_N_ENEMIES, h = n == WT_N_ITEMS ? WT_N_HENRY : n, full = Rnd(3) != 0, few = Rnd(4) == 0;
    WtMask E = WT_ALL(n), touched = 0;
    int k, j, i, sum = 0, miss, U = 0, all, rc, moved = 0;
    memset(s, 0, sizeof s), memset(w, 0, sizeof w);
    RandShares(s, n, Rnd(2));
    if (few) for (memset(s, 0, sizeof(unsigned) * (size_t)h), s[1] = 6000, s[4] = 3000, s[7] = 1000; 0;) {}
    if (!full) for (k = (int)Rnd(8); k >= 0; --k) E &= ~WT_BIT(Rnd(h));
    Eff(s, n, E, w);
    for (j = h; j < n; ++j) w[j] = E >> j & 1u ? s[j] : 0;
    memcpy(w0, w, sizeof w), memcpy(b, s, sizeof s);
    CHECK(ChpShareSum(w, n) == (int)WT_TOTAL || (!full && !ChpShareSum(w, n)));
    if (full) for (j = 0; j < h; ++j) CHECK(ChpShareRoom(w, n, j) == (int)w[j]);  // a page starts at 100 %: no number can go up
    for (k = (int)Rnd(few ? 30 : 12); k > 0; --k) {
        const int v = Rnd(5) ? (int)Rnd(1200) : 0;
        i = few && Rnd(3) ? 1 + 3 * (int)Rnd(3) : (int)Rnd(n);
        if (!(E >> i & 1u) || v > ChpShareRoom(w, n, i)) continue;  // (the page buzzes)
        w[i] = (unsigned)v, touched |= WT_BIT(i);
        CHECK(ChpShareSum(w, n) <= (int)WT_TOTAL);
    }
    if (few && !Rnd(8)) for (j = 0; j < h; ++j) if (E >> j & 1u) w[j] = 0, touched |= WT_BIT(j);
    for (j = 0; j < h; ++j) sum += (int)w[j], moved |= w[j] != w0[j], U += touched >> j & 1u ? 0 : (int)w[j];
    miss = (int)WT_TOTAL - sum, all = !U;
    rc = ChpApplyShare(s, w, w0, n, E, touched);
    if (moved && !sum) {
        CHECK(!rc && !memcmp(s, b, sizeof s));
        ++g_apZero;
        return;
    }
    CHECK(rc == 1);
    for (j = h; j < n; ++j) CHECK(s[j] == (E >> j & 1u ? w[j] : b[j]));
    if (!moved) {
        CHECK(!memcmp(s, b, sizeof(unsigned) * (size_t)h));
        return;
    }
    Eff(s, n, E, e);
    for (j = 0; j < h; ++j) {
        if (E >> j & 1u) F += b[j], G += s[j];
        else CHECK(s[j] == b[j]);
    }
    CHECK(F ? F == G : 1);
    for (j = 0, k = 0; j < h; ++j) k += (int)e[j];
    CHECK(k == (int)WT_TOTAL);
    if (miss) all ? ++g_apAll : ++g_apShared;
    if (F != WT_TOTAL) return;  // (the entries that are out hold a part: the shown numbers have gaps)
    for (j = 0; j < h; ++j) {
        const double want = !(all || !(touched >> j & 1u)) ? w[j] : w[j] + (double)miss * w[j] / (all ? sum : U);
        if (!w[j]) CHECK(!e[j]);
        else if (!all && (touched >> j & 1u)) CHECK(e[j] == w[j]);
        else CHECK(fabs(e[j] - want) < 1.0);
    }
}
static int g_drift;
static void TestClass(void)
{
    unsigned s[WT_N_ITEMS], b[WT_N_ITEMS];
    unsigned char ra[DT_CELLS], rb[DT_CELLS];
    WtMask touched = 0;
    const WtMask E = WT_ALL(WT_N_ITEMS);
    int i, j, g, k, n, def = Rnd(2);
    double mean;
    if (def) memcpy(s, kWtDefItems, sizeof s);
    else RandShares(s, WT_N_ITEMS, 0);
    for (j = 0; j < DT_CELLS; ++j) ra[j] = rb[j] = (unsigned char)DtDefRar(j);
    i = (int)Rnd(DT_CELLS);
    do g = (int)Rnd(WTD_N); while (!DtRarAllowed(i, g) || g == ra[i]);
    rb[i] = (unsigned char)g;
    memcpy(b, s, sizeof s);
    ChpClassWorld(s, ra, rb, i, E, &touched);
    for (j = 0, mean = 0, n = 0; j < WT_N_HENRY; ++j)
        if (DtDefRar(j) == g) mean += kWtDefItems[j], ++n;
    mean = n ? mean / n : kWtDefItems[i];
    if (def && b[i]) CHECK(fabs((double)s[i] - mean) <= 0.51);
    if (b[i] && !def) {
        double tiltd = (double)b[i] / kWtDefItems[i], x = mean * tiltd;
        if (x < 9000 && x >= 1 && fabs((double)b[i] - kWtDefItems[i]) > 0.5) CHECK(fabs((double)s[i] - x) <= 0.51);
    }
    if (!b[i]) CHECK(!memcmp(s, b, sizeof s));
    touched = 0;
    ChpClassWorld(s, rb, ra, i, E, &touched);
    if (def) {
        CHECK(s[i] == b[i]);
        for (k = 0; k < WT_N_ITEMS; ++k) {
            if (abs((int)s[k] - (int)b[k]) > g_drift) g_drift = abs((int)s[k] - (int)b[k]);
            CHECK(abs((int)s[k] - (int)b[k]) <= 1);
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
        TestDrop(), TestAll(), TestReset(), TestShare(), TestApply(), TestClass(), TestStep(), TestIni();
    }
    CHECK(g_apShared > 200 && g_apAll > 20 && g_apZero > 5 && g_refused > 200);
    printf("  Apply: shared among the untouched %d, among all %d, everything 0 %d; steps past 100 %%: %d\n", g_apShared, g_apAll, g_apZero, g_refused);
    printf("chpages: %d checks, %d failed (class there-and-back drift %d bp)\n", g_n, g_fail, g_drift);
    return g_fail != 0;
}
