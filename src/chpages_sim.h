// v3.106.0 CHP: the rules of the new Chances pages (Item Drops, World Items, Enemy Spawns). Pure C: no Windows, no globals.
// Drop chances are "milli" (thousandths of a percent, 100000 = 100 %) AT THE DROP RATE IN USE (mult); the cells stay on Normal.
// Shares are hundredths of a percent: 10000 = 100 % over everything that can come now (v4.0.0 HUNDRED: Eileen's five among them).
#ifndef CHPAGES_SIM_H
#define CHPAGES_SIM_H
#include "droptable_sim.h"

#define CHP_NO_DEATH 9  // v3.106.0 CHP: Whitestool never dies (the one page row without a class)

// v3.106.0 CHP: the next stop up / down: 0, 50, 100, 250, 500, 1000, then every 500; startMilli (-1 none) is a stop too
static int ChpStep(int milli, int dir, int startMilli)
{
    static const int kLow[] = { 0, 50, 100, 250, 500, 1000 };
    int i, r = milli;
    if (milli < 0) milli = r = 0;
    if (dir > 0) {
        if (milli >= DT_MAX) return DT_MAX;
        r = (milli / 500 + 1) * 500;
        for (i = 5; i >= 0; --i)
            if (kLow[i] > milli) r = kLow[i];
        if (startMilli > milli && startMilli < r) r = startMilli;
    } else if (dir < 0) {
        if (milli > DT_MAX) return DT_MAX;
        if (milli > 1000) r = (milli - 1) / 500 * 500;
        else
            for (r = 0, i = 0; i < 6; ++i)
                if (kLow[i] < milli) r = kLow[i];
        if (startMilli >= 0 && startMilli < milli && startMilli > r) r = startMilli;
    }
    return r;
}
static int ChpRound(double p) { return (int)(p * 100000.0 + 0.5); }
static int ChpDropNow(const DtTable *t, int row, int item, const unsigned *s, int tilt, float mult)
{
    double p[DT_CELLS];
    if (row < 0 || row >= DT_ROWS || item < 0 || item >= DT_CELLS) return -1;
    DtNominal(t, mult, row, s, tilt, p);
    return ChpRound(p[item]);
}
// v3.106.0 CHP: put probability x (at mult) on one item of one row; v3.119.0 APPLY: the other items stay (ChpOverRow says when that is too much)
static void ChpPut(DtTable *t, int row, int item, double x, float mult)
{
    int v = (int)(x / (double)mult * 100000.0 + 0.5);
    if (v > DT_MAX) v = DT_MAX;
    if ((double)v / 100000.0 * (double)mult > 1.0) v = (int)(100000.0 / (double)mult);
    if (t->cell[row][item] != v) t->cell[row][item] = v, t->dirty = 1;
}
// v3.119.0 APPLY: the first enemy whose drops add up to more than 100 % in b, and to more than in a; -1 = none (the step may stand)
static int ChpOverRow(const DtTable *a, const DtTable *b, const unsigned *s, int tilt, float mult)
{
    double p[DT_CELLS];
    int r;
    for (r = 0; r < DT_ROWS; ++r) {
        const double x = DtNominalRaw(b, mult, r, s, tilt, p);
        if (x > 1.0 + 1e-9 && x > DtNominalRaw(a, mult, r, s, tilt, p) + 1e-12) return r;
    }
    return -1;
}
static double ChpRowTotal(const DtTable *t, int row, const unsigned *s, int tilt, float mult)  // what an enemy leaves altogether, 0 .. 1; row -1 = the average
{
    double p[DT_CELLS], sum = 0.0;
    int r, i;
    if (!(mult > 0.0f)) return 0.0;
    for (r = row < 0 ? 0 : row; r < (row < 0 ? DT_ROWS_PAGE : row + 1); ++r) {
        if (r == CHP_NO_DEATH) continue;
        DtNominal(t, mult, r, s, tilt, p);
        for (i = 0; i < DT_CELLS; ++i) sum += p[i];
    }
    return row < 0 ? sum / (DT_ROWS_PAGE - 1) : sum;
}
static int ChpSetDrop(DtTable *t, int row, int item, int milli, const unsigned *s, int tilt, float mult)
{
    if (row < 0 || row >= DT_ROWS || item < 0 || item >= DT_CELLS || !(mult > 0.0f)) return -1;
    if (milli < 0) milli = 0;
    if (milli > DT_MAX) milli = DT_MAX;
    if (ChpDropNow(t, row, item, s, tilt, mult) != milli) ChpPut(t, row, item, milli / 100000.0, mult);
    return ChpDropNow(t, row, item, s, tilt, mult);
}
// v3.106.0 CHP: "All Enemies": the average over the 20 page rows that can die
static double ChpAvg(const DtTable *t, int item, const unsigned *s, int tilt, float mult)
{
    double p[DT_CELLS], sum = 0.0;
    int r;
    for (r = 0; r < DT_ROWS_PAGE; ++r) {
        if (r == CHP_NO_DEATH) continue;
        DtNominal(t, mult, r, s, tilt, p);
        sum += p[item];
    }
    return sum / (DT_ROWS_PAGE - 1);
}
static int ChpDropAll(const DtTable *t, int item, const unsigned *s, int tilt, float mult)
{
    return item < 0 || item >= DT_CELLS ? -1 : ChpRound(ChpAvg(t, item, s, tilt, mult));
}
static int ChpSetDropAll(DtTable *t, int item, int milli, const unsigned *s, int tilt, float mult)
{
    double now[DT_ROWS], p[DT_CELLS], avg, target, cap, f = 0.0;
    int r, pass;
    if (item < 0 || item >= DT_CELLS || !(mult > 0.0f)) return -1;
    if (milli < 0) milli = 0;
    if (milli > DT_MAX) milli = DT_MAX;
    if (ChpDropAll(t, item, s, tilt, mult) == milli) return milli;
    for (r = 0; r < DT_ROWS; ++r) DtNominal(t, mult, r, s, tilt, p), now[r] = p[item];
    avg = ChpAvg(t, item, s, tilt, mult);
    cap = mult < 1.0f ? (double)mult : 1.0;
    target = milli / 100000.0;
    if (target > cap) target = cap;
    if (avg > 0.0) {
        double last = -1.0;
        for (pass = 0; pass <= DT_ROWS; ++pass) {  // one factor; a row at the cap leaves its rest to the others
            double need = target * (DT_ROWS_PAGE - 1), open = 0.0;
            for (r = 0; r < DT_ROWS_PAGE; ++r) {
                if (r == CHP_NO_DEATH) continue;
                if (pass && f * now[r] >= cap) need -= cap;
                else open += now[r];
            }
            f = open > 0.0 ? need / open : f;
            if (f < 0.0) f = 0.0;
            if (f == last) break;
            last = f;
        }
    }
    for (r = 0; r < DT_ROWS; ++r) {
        double v = avg > 0.0 ? f * now[r] : target;
        if (r == CHP_NO_DEATH) continue;
        if (v > cap) v = cap;
        if (v - now[r] > 1e-12 || now[r] - v > 1e-12) ChpPut(t, r, item, v, mult);
    }
    return ChpDropAll(t, item, s, tilt, mult);
}
static void ChpResetItem(DtTable *t, int item)  // v3.119.0 PRE: its default rarity and its default chance on every enemy
{
    int r;
    if (item < 0 || item >= DT_CELLS) return;
    if (t->rar[item] != DtDefRar(item)) t->rar[item] = (unsigned char)DtDefRar(item), t->dirty = 1;
    for (r = 0; r < DT_ROWS; ++r)
        if (t->cell[r][item] != DtDefCell(r, item)) t->cell[r][item] = DtDefCell(r, item), t->dirty = 1;
}
// v4.0.0 HUNDRED: World Items / Enemy Spawns. The page edits w, a copy of the shown shares of everything that can come now, Eileen's weapons among them:
// together 100 %. A step changes one number, none may take the sum past 100 %, and Apply wants exactly 100 %: nothing is ever shared out.
static int ChpShareSum(const unsigned *w, int n)
{
    int j, sum = 0;
    for (j = 0; j < n; ++j) sum += (int)w[j];
    return sum;
}
static int ChpShareRoom(const unsigned *w, int n, int i) { return (int)WT_TOTAL - ChpShareSum(w, n) + (int)w[i]; }  // the most entry i may have now
static int ChpShareStep(const unsigned *w, int n, int i, int dir, unsigned start)  // entry i one step on; up it ends where the sum is 100 %. w[i] = refused
{
    const int now = (int)w[i], room = ChpShareRoom(w, n, i);
    int next = ChpStep(10 * now, dir, 10 * (int)start) / 10;
    if (dir > 0 && next > room) next = room;
    return dir > 0 && next < now ? now : next;
}
// Apply: w (100 %) over the entries E that can come now into the stored list s. The page shows the same numbers again afterwards, to the last digit; the
// entries that cannot come keep their part against the others. Everything is in E: s = w. Else the whole list is taken times a whole number first when E's
// part is too coarse: over 2 stored units to 0.01 % the largest remainders give every number back. The numbers of `def` are stored as `def` has them.
#define CHP_FINE 20000u
static int ChpApplyShare(unsigned *s, const unsigned *w, int n, WtMask E, const unsigned *def)
{
    unsigned long long u[64], F = 0, O = 0, T = 0, q = 1;
    unsigned e[64], part[64];
    int j, same = def != NULL;
    if (n <= 0 || n > 64 || ChpShareSum(w, n) != (int)WT_TOTAL) return 0;
    for (j = 0; j < n; ++j) {
        const int in = (int)(E >> j & 1u);
        if (!in && w[j]) return 0;
        u[j] = w[j];
        if (in) F += s[j], T += def ? def[j] : 0;
        else O += s[j];
    }
    if (!O && T < WT_TOTAL) same = 0;  // (a file's numbers count as written from 100 % up)
    if (same) {
        WtEffective(def, n, E, e);
        for (j = 0; j < n && same; ++j) same = E >> j & 1u ? e[j] == w[j] : !O || (F && s[j] * T == def[j] * F);
    }
    if (same) {
        for (j = 0; j < n; ++j)
            if (O || (E >> j & 1u)) s[j] = def[j];
        return 1;
    }
    if (O && F && F <= CHP_FINE) q = CHP_FINE / F + 1;
    if (!O || !F || F == WT_TOTAL) {
        memcpy(part, w, sizeof(unsigned) * (size_t)n), q = 1;
    } else if ((F + O) * q > WT_WRITTEN_MAX) {  // E's part is under 0.04 % of the whole list: w itself, the others times what fits
        memcpy(part, w, sizeof(unsigned) * (size_t)n);
        q = (WT_TOTAL + F / 2) / F, q = q < 1 ? 1 : q;
        if (O * q > WT_WRITTEN_MAX - WT_TOTAL) q = (WT_WRITTEN_MAX - WT_TOTAL) / O, q = q < 1 ? 1 : q;
    } else {
        WtApportionMin1((unsigned)(F * q), u, n, part);
    }
    for (j = 0; j < n; ++j) s[j] = E >> j & 1u ? part[j] : (unsigned)(s[j] * q);
    return 1;
}
static double ChpOdds(double p) { return p > 0.0 ? 1.0 / p : 0.0; }
#endif
