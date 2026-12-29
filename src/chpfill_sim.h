// v3.106.0 CHP: what the window beside the rows of Item Drops, World Items and Enemy Spawns shows (ChpWinIn): the pie, the lines with the arrows
// against the page's opening, "1 in n", the foot. Pure: no Windows, no globals. chances.inc CnWinFrame fills it, test\chpwalk_test.c checks it.
#ifndef CHPFILL_SIM_H
#define CHPFILL_SIM_H
#include "chances_sim.h"
#include "chpages_sim.h"
#include "ol_words.h"
#include "chpwin_sim.h"

#define CHP_SEEN 4.9e-5  // a change the two decimals can show (0.005 %): less gives no arrow
typedef struct { const char *name; unsigned rgb; double now, was; } ChpRow;  // 1 = 100 %

// parts of 1 -> hundredths of a percent that add up to `total` (the largest remainders round up)
static void ChpHundredths(const double *v, int n, int total, int *out)
{
    double rest[CHPW_LINES];
    int i, k, sum = 0;
    for (i = 0; i < n; ++i) {
        out[i] = (int)(v[i] * 10000.0 + 1e-6);
        rest[i] = v[i] * 10000.0 - out[i];
        sum += out[i];
    }
    for (k = 0; k < n && sum < total; ++k) {
        int b = 0;
        for (i = 1; i < n; ++i)
            if (rest[i] > rest[b]) b = i;
        ++out[b], ++sum, rest[b] = -1.0;
    }
}
static void ChpLines(ChpWinIn *o, const ChpRow *r, int n, int nSum)  // the first nSum lines add up to 100.00 when their parts do
{
    double v[CHPW_LINES], all = 0.0;
    int h[CHPW_LINES], i, any = 0;
    if (n > CHPW_LINES) n = CHPW_LINES;
    for (i = 0; i < nSum && i < n; ++i) v[i] = r[i].now, all += r[i].now;
    ChpHundredths(v, nSum, all > 0.99995 && all < 1.00005 ? 10000 : (int)(all * 10000.0 + 0.5), h);
    for (; i < n; ++i) h[i] = (int)(r[i].now * 10000.0 + 0.5);
    for (i = 0; i < n; ++i) {
        ChpWinLine *l = &o->line[i];
        _snprintf_s(l->name, sizeof l->name, _TRUNCATE, "%s", r[i].name);
        l->rgb = r[i].rgb & 0xFFFFFFu, l->pct = (float)h[i] / 100.0f;
        l->arrow = r[i].now - r[i].was > CHP_SEEN ? 1 : r[i].was - r[i].now > CHP_SEEN ? -1 : 0;
        any |= l->arrow;
    }
    for (i = 0; i < n; ++i) o->line[i].hot = !any || o->line[i].arrow != 0;
    o->nLine = n;
}
static void ChpOddsText(char *b, size_t n, double p, const char *pat, const char *every)  // "1 in 38 kills"
{
    const double o = ChpOdds(p);
    char a[24];
    if (!(p > 0.0)) {
        _snprintf_s(b, n, _TRUNCATE, "%s", OLW_CHPW_NEVER);
        return;
    }
    if (p > 0.9999) {
        _snprintf_s(b, n, _TRUNCATE, "%s", every);
        return;
    }
    if (o < 9.95) {
        _snprintf_s(a, sizeof a, _TRUNCATE, "%.1f", o);
        if (strlen(a) > 2 && !strcmp(a + strlen(a) - 2, ".0")) a[strlen(a) - 2] = 0;
    } else {
        _snprintf_s(a, sizeof a, _TRUNCATE, "%.0f", o);
    }
    _snprintf_s(b, n, _TRUNCATE, pat, a);
}
static unsigned ChpRarRgb(int rar)
{
    const int g = CnGraphGroup(rar);
    return kGrRarity[(unsigned)g < GR_GROUPS ? g : 0] & 0xFFFFFFu;
}
static void ChpItemSlices(ChpWinIn *o, const DtTable *t, const double *p, int sel, double whole)  // rarity by rarity, as the Item row goes
{
    int ord[WT_N_ITEMS], k;
    CnRarOrder(t, -1, 0, ord);
    for (k = 0; k < WT_N_ITEMS; ++k) {
        ChpWinSlice *s = &o->slice[o->nSlice++];
        s->frac = whole > 0.0 ? (float)(p[ord[k]] / whole) : 0.0f;
        s->rgb = ChpRarRgb(CnRarGroup(t, ord[k])), s->sel = ord[k] == sel;
    }
}
static int ChpClassUsed(const DtTable *t, int g)
{
    int i;
    for (i = 0; i < WT_N_ITEMS; ++i)
        if (CnRarGroup(t, i) == g) return 1;
    return 0;
}
static int ChpClassRows(ChpRow *r, const DtTable *t, const double *p, const DtTable *t0, const double *p0, int n)  // items 0 .. n-1; returns the lines
{
    static const char *const kName[WTD_N] = { OLW_CHPW_COMMON, OLW_CHPW_UNCOMMON, OLW_CHPW_RARE, OLW_CHPW_LEGENDARY, OLW_CHPW_MYTHIC, OLW_CHPW_ANY_KILL };
    int g, i, k = 0;
    for (g = 0; g < WTD_N; ++g) {
        if (g == WTD_WEAPON && !ChpClassUsed(t, g) && !ChpClassUsed(t0, g)) continue;  // (Any Kill: only while something has it)
        r[k].name = kName[g], r[k].rgb = ChpRarRgb(g), r[k].now = r[k].was = 0.0;
        for (i = 0; i < n; ++i) {
            if (CnRarGroup(t, i) == g) r[k].now += p[i];
            if (CnRarGroup(t0, i) == g) r[k].was += p0[i];
        }
        ++k;
    }
    return k;
}
static double ChpWeapons(const double *p, int n)
{
    double x = 0.0;
    int i;
    for (i = 0; i < n; ++i)
        if (kWtItems[i].flags & WTF_WEAPON) x += p[i];
    return x;
}
// what a kill leaves: row 0 .. 20, -1 = the average of the 20 that can die; an item that cannot drop now (not in E) leaves nothing
static void ChpDropsOf(const DtTable *t, int row, const unsigned *s, int tilt, WtMask E, float mult, double *p)
{
    double q[DT_CELLS];
    int r, i;
    memset(p, 0, sizeof(double) * DT_CELLS);
    if (!(mult > 0.0f) || row == CHP_NO_DEATH) return;
    for (r = row < 0 ? 0 : row; r < (row < 0 ? DT_ROWS_PAGE : row + 1); ++r) {
        if (r == CHP_NO_DEATH) continue;
        DtNominal(t, mult, r, s, tilt, q);
        for (i = 0; i < DT_CELLS; ++i)
            if (E >> i & 1u) p[i] += row < 0 ? q[i] / (DT_ROWS_PAGE - 1) : q[i];
    }
}
static void ChpFillDrops(ChpWinIn *o, const DtTable *t, const unsigned *s, float mult, const DtTable *t0, const unsigned *s0, float mult0, int tilt, WtMask E, int row, int item)
{
    double p[DT_CELLS], p0[DT_CELLS], sum = 0.0, sum0 = 0.0;
    ChpRow r[CHPW_LINES];
    char up[32];
    int i, n;
    memset(o, 0, sizeof *o);
    ChpDropsOf(t, row, s, tilt, E, mult, p), ChpDropsOf(t0, row, s0, tilt, E, mult0, p0);
    for (i = 0; i < DT_CELLS; ++i) sum += p[i], sum0 += p0[i];
    o->kind = 0, o->pic = item, o->nameRgb = ChpRarRgb(CnRarGroup(t, item));
    _snprintf_s(o->name, sizeof o->name, _TRUNCATE, "%s", kCnItemName[item]);
    ChpOddsText(o->odds, sizeof o->odds, p[item], OLW_CHPW_KILLS, OLW_CHPW_EVERY_KILL);
    if (row < 0) _snprintf_s(o->head, sizeof o->head, _TRUNCATE, "%s", OLW_CHPW_HEAD_KILL);
    else CnUpper(kCnEnemyName[row], up, sizeof up), _snprintf_s(o->head, sizeof o->head, _TRUNCATE, OLW_CHPW_HEAD_ENEMY, up);
    ChpItemSlices(o, t, p, item, 1.0);
    o->slice[o->nSlice].frac = sum < 1.0 ? (float)(1.0 - sum) : 0.0f, o->slice[o->nSlice++].rgb = GR_REST & 0xFFFFFFu;
    n = ChpClassRows(r, t, p, t0, p0, DT_CELLS);
    r[n].name = OLW_CHPW_NOTHING, r[n].rgb = GR_REST, r[n].now = sum < 1.0 ? 1.0 - sum : 0.0, r[n].was = sum0 < 1.0 ? 1.0 - sum0 : 0.0, ++n;
    ChpLines(o, r, n, n);
    strcpy_s(o->footName, sizeof o->footName, OLW_CHPW_ALL_WEAPONS);
    CnFmtPct((int)(ChpWeapons(p, DT_CELLS) * 100000.0 + 0.5), 0, o->footText, sizeof o->footText);
}
// the shown shares of World Items (hundredths of a percent): Henry's add up to 10000, Eileen's five lie on top with their own number
static void ChpWorldOf(const unsigned *s, WtMask E, unsigned *e)
{
    int i;
    WtEffective(s, WT_N_ITEMS, E & ~WT_HERS_MASK, e);
    for (i = WT_N_HENRY; i < WT_N_ITEMS; ++i) e[i] = E >> i & 1u ? s[i] : 0u;
}
static void ChpFillItems(ChpWinIn *o, const DtTable *t, const unsigned *s, const DtTable *t0, const unsigned *s0, WtMask E, int item)
{
    unsigned e[WT_N_MAX], e0[WT_N_MAX];
    double p[WT_N_ITEMS], p0[WT_N_ITEMS], sum = 0.0, hers = 0.0, hers0 = 0.0;
    ChpRow r[CHPW_LINES];
    int i, n, nSum;
    memset(o, 0, sizeof *o), memset(e, 0, sizeof e), memset(e0, 0, sizeof e0);
    ChpWorldOf(s, E, e), ChpWorldOf(s0, E, e0);
    for (i = 0; i < WT_N_ITEMS; ++i) {
        p[i] = e[i] / (double)WT_TOTAL, p0[i] = e0[i] / (double)WT_TOTAL, sum += p[i];
        if (i >= WT_N_HENRY) hers += p[i], hers0 += p0[i];
    }
    o->kind = 0, o->pic = item, o->nameRgb = ChpRarRgb(CnRarGroup(t, item));
    _snprintf_s(o->name, sizeof o->name, _TRUNCATE, "%s", kCnItemName[item]);
    ChpOddsText(o->odds, sizeof o->odds, p[item], OLW_CHPW_PICKUPS, OLW_CHPW_EVERY_PICKUP);
    strcpy_s(o->head, sizeof o->head, OLW_CHPW_HEAD_PICKUP);
    ChpItemSlices(o, t, p, item, sum);
    nSum = n = ChpClassRows(r, t, p, t0, p0, WT_N_HENRY);
    if (E & WT_HERS_MASK) r[n].name = OLW_CHPW_EILEENS, r[n].rgb = kGrGroup[2], r[n].now = hers, r[n].was = hers0, ++n;
    ChpLines(o, r, n, nSum);
    strcpy_s(o->footName, sizeof o->footName, OLW_CHPW_ALL_WEAPONS);
    CnFmtPct((int)(ChpWeapons(p, WT_N_HENRY) * 100000.0 + 0.5), 0, o->footText, sizeof o->footText);
}
static void ChpRatio(char *b, size_t n, double a, double c)  // "1.5 : 1", "1 : 1.5"
{
    char x[24];
    double v;
    if (!(a > 0.0) || !(c > 0.0)) {
        _snprintf_s(b, n, _TRUNCATE, "%s", a > 0.0 ? "1 : 0" : c > 0.0 ? "0 : 1" : "0 : 0");
        return;
    }
    v = a >= c ? a / c : c / a;
    _snprintf_s(x, sizeof x, _TRUNCATE, v < 99.95 ? "%.1f" : "%.0f", v);
    if (strlen(x) > 2 && !strcmp(x + strlen(x) - 2, ".0")) x[strlen(x) - 2] = 0;
    _snprintf_s(b, n, _TRUNCATE, a >= c ? "%s : 1" : "1 : %s", x);
}
static void ChpFillEnemies(ChpWinIn *o, const unsigned *s, const unsigned *s0, WtMask E, int enemy)
{
    static const char *const kName[WTEG_N] = { OLW_CHPW_MONSTERS, OLW_CHPW_VICTIMS, OLW_CHPW_STORY_GHOSTS };
    unsigned e[WT_N_MAX], e0[WT_N_MAX];
    ChpRow r[WTEG_N];
    int g, i;
    memset(o, 0, sizeof *o), memset(e, 0, sizeof e), memset(e0, 0, sizeof e0);
    WtEffective(s, WT_N_ENEMIES, E, e), WtEffective(s0, WT_N_ENEMIES, E, e0);
    o->kind = 1, o->pic = enemy, o->nameRgb = 0xFFFFFFu;  // white (mock 5): the group shows in the pie
    _snprintf_s(o->name, sizeof o->name, _TRUNCATE, "%s", kCnEnemyName[enemy]);
    ChpOddsText(o->odds, sizeof o->odds, e[enemy] / (double)WT_TOTAL, OLW_CHPW_ENEMIES, OLW_CHPW_EVERY_ENEMY);
    strcpy_s(o->head, sizeof o->head, OLW_CHPW_HEAD_SPAWN);
    for (g = 0; g < WTEG_N; ++g) {
        r[g].name = kName[g], r[g].rgb = kGrGroup[g], r[g].now = r[g].was = 0.0;
        for (i = 0; i < WT_N_ENEMIES; ++i) {
            ChpWinSlice *w;
            if (kWtEnemies[i].group != g) continue;
            w = &o->slice[o->nSlice++];
            w->frac = (float)(e[i] / (double)WT_TOTAL), w->rgb = kGrGroup[g] & 0xFFFFFFu, w->sel = i == enemy;
            r[g].now += e[i] / (double)WT_TOTAL, r[g].was += e0[i] / (double)WT_TOTAL;
        }
    }
    ChpLines(o, r, WTEG_N, WTEG_N);
    strcpy_s(o->footName, sizeof o->footName, OLW_CHPW_RATIO);
    ChpRatio(o->footText, sizeof o->footText, r[0].now, r[1].now + r[2].now);
}
#endif
