// v3.106.0 CHP: the rules of the new Chances pages (Item Drops, World Items, Enemy Spawns). Pure C: no Windows, no globals.
// Drop chances are "milli" (thousandths of a percent, 100000 = 100 %) AT THE DROP RATE IN USE (mult); the cells stay on Normal.
// Shares are hundredths of a percent (10000 = 100 %). Eileen's five (WT_HERS_MASK) lie on top of Henry's part.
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
// v3.119.0 APPLY: World Items / Enemy Spawns. The page edits w, a copy of the shown shares (w0 = as it began: 100 %): a step changes one number, and
// none may take the sum past 100 %. Eileen's five have no part in it (each stands on top by itself).
static int ChpInSum(int n, int i) { return n != WT_N_ITEMS || i < WT_N_HENRY; }
static int ChpShareSum(const unsigned *w, int n)
{
    int j, sum = 0;
    for (j = 0; j < n; ++j)
        if (ChpInSum(n, j)) sum += (int)w[j];
    return sum;
}
static int ChpShareRoom(const unsigned *w, int n, int i)  // the most entry i may have now
{
    return ChpInSum(n, i) ? (int)WT_TOTAL - ChpShareSum(w, n) + (int)w[i] : (int)WT_TOTAL;
}
// Apply: w over the eligible entries E into the stored list s. What is missing to 100 % goes, in proportion, to the entries the player did not touch and
// that are above 0; without one, to all above 0. 0 = every number is 0, nothing is changed.
static int ChpApplyShare(unsigned *s, const unsigned *w, const unsigned *w0, int n, WtMask E, WtMask touched)
{
    unsigned long long u[64];
    unsigned add[64], out[64], part[64], F = 0;
    const int sum = ChpShareSum(w, n);
    int j, moved = 0, any = 0;
    if (n <= 0 || n > 64) return 0;
    for (j = 0; j < n; ++j) moved |= ChpInSum(n, j) && w[j] != w0[j];
    if (moved && sum <= 0) return 0;
    for (j = 0; j < n; ++j)
        if (!ChpInSum(n, j) && (E >> j & 1u) && w[j] != w0[j]) s[j] = w[j];
    if (!moved) return 1;  // (hers alone: his stored numbers stay to the last digit)
    for (j = 0; j < n; ++j) u[j] = ChpInSum(n, j) && !(touched >> j & 1u) ? w[j] : 0, any |= u[j] != 0;
    for (j = 0; j < n && !any; ++j) u[j] = ChpInSum(n, j) ? w[j] : 0;
    WtApportion64(sum < (int)WT_TOTAL ? WT_TOTAL - (unsigned)sum : 0u, u, n, add);
    for (j = 0; j < n; ++j) {
        out[j] = ChpInSum(n, j) ? w[j] + add[j] : 0;
        if (ChpInSum(n, j) && (E >> j & 1u)) F += s[j];
        u[j] = out[j];
    }
    if (F && F != WT_TOTAL) WtApportionMin1(F, u, n, part);  // (entries that cannot come now keep the part they hold in the list)
    else memcpy(part, out, sizeof part);
    for (j = 0; j < n; ++j)
        if (ChpInSum(n, j) && ((E >> j & 1u) || !F)) s[j] = part[j];
    return 1;
}
// v3.106.0 CHP: one share set at once, the effective shares over E (Henry's part) stay 10000, untouched entries pay first. v3.119.0: only for an item's
// share in the world when its class changed (ChpClassWorld)
static int ChpSetShare(unsigned *s, int n, WtMask E, int i, int bp, WtMask *touched)
{
    unsigned e[64], out[64], F = 0, rest = 0, sumT = 0, nU = 0, nT = 0, R, part[64];
    unsigned long long wu[64], wt[64];
    int j;
    if (n <= 0 || n > 64 || i < 0 || i >= n || !(E >> i & 1u)) return -1;
    if (bp < 0) bp = 0;
    if (bp > (int)WT_TOTAL) bp = WT_TOTAL;
    if (n == WT_N_ITEMS) {
        if (i >= WT_N_HENRY) {  // hers: on top, nothing of Henry's moves
            s[i] = (unsigned)bp, *touched |= WT_BIT(i);
            return bp;
        }
        E &= ~WT_HERS_MASK;
    }
    WtEffective(s, n, E, e);
    for (j = 0; j < n; ++j) {
        out[j] = 0, wu[j] = wt[j] = 0;
        if (!(E >> j & 1u)) {
            if (n != WT_N_ITEMS || j < WT_N_HENRY) rest += s[j];
            continue;
        }
        F += s[j];
        if (j == i || !e[j]) continue;
        if (*touched >> j & 1u) wt[j] = e[j], sumT += e[j], ++nT;
        else wu[j] = e[j], ++nU;
    }
    *touched |= WT_BIT(i);
    if (!nU && !nT) bp = WT_TOTAL;  // nothing else to take the rest
    else if (bp < (int)WT_TOTAL && bp > (int)(WT_TOTAL - nU - nT)) bp = (int)(WT_TOTAL - nU - nT);
    R = WT_TOTAL - (unsigned)bp;
    if (bp != (int)e[i] || !e[i]) {
        if (nU && R >= sumT) {  // the touched ones stand, the untouched share what is left
            if (R - sumT >= nU) WtApportionMin1(R - sumT, wu, n, out);
            else WtApportion64(R - sumT, wu, n, out);
            for (j = 0; j < n; ++j) out[j] += wt[j] ? (unsigned)wt[j] : 0;
        } else if (nT) {  // untouched at 0: the touched ones shrink too
            if (R >= nT) WtApportionMin1(R, wt, n, out);
            else WtApportion64(R, wt, n, out);
        }
        out[i] = (unsigned)bp;
        if (F == WT_TOTAL || !F) {
            for (j = 0; j < n; ++j) {
                if (E >> j & 1u) s[j] = out[j];
                else if (!F && rest && (n != WT_N_ITEMS || j < WT_N_HENRY)) s[j] = 0;
            }
        } else {  // entries outside E hold a share: the eligible ones keep their sum F
            unsigned long long w[64];
            for (j = 0; j < n; ++j) w[j] = out[j];
            WtApportionMin1(F, w, n, part);
            for (j = 0; j < n; ++j)
                if (E >> j & 1u) s[j] = part[j];
        }
    }
    WtEffective(s, n, E, e);
    return (int)e[i];
}
// v3.106.0 CHP: the world level of class g for an item: the mean default world share of g's default members
static double ChpLevel(int item, int g)
{
    unsigned sum = 0, cnt = 0;
    int j;
    if (g != DtDefRar(item))
        for (j = 0; j < WT_N_HENRY; ++j)
            if (DtDefRar(j) == g) sum += kWtDefItems[j], ++cnt;
    return cnt ? (double)sum / cnt : (double)kWtDefItems[item];
}
static void ChpClassWorld(unsigned *s, const unsigned char *rarOld, const unsigned char *rarNew, int item, WtMask E, WtMask *touched)
{
    double was, now, x;
    unsigned F = 0;
    int j;
    if (item < 0 || item >= WT_N_ITEMS) return;
    was = ChpLevel(item, DtRar(rarOld, item)), now = ChpLevel(item, DtRar(rarNew, item));
    if (DtRar(rarOld, item) == DtRar(rarNew, item) || !s[item] || !(was > 0.0)) return;
    x = was - s[item] <= 0.5 && s[item] - was <= 0.5 ? now : now * s[item] / was;  // (a rounded level counts as tilt 1)
    if (item < WT_N_HENRY) {
        if (!(E >> item & 1u)) E = WT_ALL(WT_N_HENRY);  // an entry that is out just now: its stored share among all of his
        for (j = 0; j < WT_N_HENRY; ++j)
            if (E >> j & 1u) F += s[j];
        if (F) x = x * WT_TOTAL / F;  // stored units -> what the page shows
    } else {
        E |= WT_BIT(item);
    }
    j = (int)(x + 0.5);
    ChpSetShare(s, WT_N_ITEMS, E, item, j < 1 ? 1 : j, touched);
}
static double ChpOdds(double p) { return p > 0.0 ? 1.0 / p : 0.0; }
#endif
