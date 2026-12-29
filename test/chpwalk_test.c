// v3.106.0 CHP: walks every row of Item Drops, World Items and Enemy Spawns with random presses through the real rows (src\chances.inc on the real
// stores wtstore.inc / dtstore.inc, a memory ini in place of the file) and checks each press against a second, simple model of the rules written here:
// the ladder as a plain list of stops, "the rise comes out of nothing", "the untouched ones pay first", one factor for All Enemies. After every press:
// the sums, the shown number = the stored number = the ini's, nothing but the named thing moved, the ini written and read back the same, the window's
// numbers. Build and run: test\build_chpwalk_test.cmd [seeds] [presses each].
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static DWORD g_clock = 100000;
static DWORD TestTick(void) { return g_clock; }
#define GetTickCount TestTick
// ---- the ini in memory
typedef struct { char name[32]; DWORD len; char t[48000]; } Sect;
static Sect g_ini[8];
static int g_iniWrites;
static Sect *SectOf(const char *n)
{
    int i = 0;
    for (i = 0; i < 8; ++i)
        if (!g_ini[i].name[0] || !_stricmp(g_ini[i].name, n)) return strcpy(g_ini[i].name, n), &g_ini[i];
    return NULL;
}
static DWORD TestGetSect(const char *n, char *b, DWORD cap, const char *f)
{
    Sect *s = SectOf(n);
    const char *p = s->t;
    DWORD k = 0;
    (void)f;
    while ((DWORD)(p - s->t) < s->len && *p) {  // (comments are not returned, as Windows does)
        const size_t l = strlen(p) + 1;
        if (*p != ';' && k + l + 1 < cap) memcpy(b + k, p, l), k += (DWORD)l;
        p += l;
    }
    b[k] = 0, b[k ? k : 1] = 0;
    return k;
}
static BOOL TestPutSect(const char *n, const char *t, const char *f)
{
    Sect *s = SectOf(n);
    const char *p = t;
    (void)f;
    ++g_iniWrites;
    while (p && *p) p += strlen(p) + 1;
    s->len = (DWORD)(p - t);
    if (s->len + 1 > sizeof s->t) return FALSE;
    memcpy(s->t, t, s->len + 1);
    return TRUE;
}
static DWORD TestGetStr(const char *n, const char *k, const char *d, char *b, DWORD cap, const char *f) { (void)n, (void)k, (void)f; strncpy(b, d, cap); return (DWORD)strlen(b); }
#undef GetPrivateProfileSectionA
#undef WritePrivateProfileSectionA
#undef GetPrivateProfileStringA
#define GetPrivateProfileSectionA TestGetSect
#define WritePrivateProfileSectionA TestPutSect
#define GetPrivateProfileStringA TestGetStr
// ---- what the dll gives the two files
#include "chpwalk_host.h"
#include "../src/wtstore.inc"
#include "../src/chances.inc"
#include "chpstub.h"

#include "chpsame.h"
static int g_fail;
static long g_checks;
static char g_where[200];
#define CHECK(c, ...) do { ++g_checks; if (!(c) && ++g_fail <= 25) printf("FAIL %s: ", g_where), printf(__VA_ARGS__), printf("\n"); } while (0)
static unsigned long long g_rnd;
static unsigned Rnd(unsigned n) { g_rnd = g_rnd * 6364136223846793005ull + 1442695040888963407ull; return (unsigned)(g_rnd >> 33) % n; }

// ================================================================ the second model
static int MStop(double cur, int dir, int start)  // the next stop, thousandths of a percent: a plain list
{
    static int stop[260];
    static int n;
    int i, best = -1;
    if (!n) {
        const int low[] = { 0, 50, 100, 250, 500 };
        for (i = 0; i < 5; ++i) stop[n++] = low[i];
        for (i = 1000; i <= 100000; i += 500) stop[n++] = i;
        stop[n++] = -1;
    }
    stop[n - 1] = start;
    for (i = 0; i < n; ++i) {
        if (stop[i] < 0) continue;
        if (dir > 0 && stop[i] > cur && (best < 0 || stop[i] < best)) best = stop[i];
        if (dir < 0 && stop[i] < cur && (best < 0 || stop[i] > best)) best = stop[i];
    }
    return best;
}
typedef struct {  // everything the pages can show, as plain numbers
    double drop[DT_ROWS][DT_CELLS];  // at the Drop Rate in use, thousandths of a percent
    double ask[DT_ROWS][DT_CELLS];  // the same before a row that asks for more than 100 % at this rate is shrunk to it
    int cell[DT_ROWS][DT_CELLS];
    int rar[DT_CELLS];
    unsigned item[WT_N_ITEMS], foe[WT_N_ENEMIES];  // the effective shares
    unsigned rawI[WT_N_MAX], rawE[WT_N_MAX], rawS[WT_N_MAX];
    DtTable t;
    LONG ser[2];  // the serials of the world list and of the enemies' list
} Snap;
static void Take(Snap *q)
{
    unsigned s[WT_N_MAX];
    double p[DT_CELLS], full;
    int r, i, tilt;
    memset(q, 0, sizeof *q);
    q->ser[0] = g_wtSerial[WT_ITEMS], q->ser[1] = g_wtSerial[WT_ENEMIES];
    DtMenuTable(&q->t);
    memset(s, 0, sizeof s);
    tilt = (WtSupplyShares(s) & WTP_TILT) != 0;
    for (r = 0; r < DT_ROWS; ++r) {
        memset(p, 0, sizeof p);
        if (CnDropMult() > 0) DtNominalRaw(&q->t, CnDropMult(), r, s, tilt, p);
        for (i = 0, full = 0; i < DT_CELLS; ++i) full += p[i];
        for (i = 0; i < DT_CELLS; ++i) q->ask[r][i] = p[i] * 100000.0, q->drop[r][i] = q->ask[r][i] / (full > 1 ? full : 1), q->cell[r][i] = q->t.cell[r][i];
    }
    for (i = 0; i < DT_CELLS; ++i) q->rar[i] = DtGetRar(&q->t, i);
    memcpy(q->rawI, g_wtS[WT_ITEMS], sizeof q->rawI), memcpy(q->rawE, g_wtS[WT_ENEMIES], sizeof q->rawE), memcpy(q->rawS, g_wtS[WT_SUPPLY], sizeof q->rawS);
    // the effective shares, worked out here: each eligible share by the sum of them, whole hundredths, the largest remainders round up
    for (r = 0; r < 2; ++r) {
        const unsigned *a = r ? q->rawE : q->rawI;
        unsigned *o = r ? q->foe : q->item;
        const int n = r ? WT_N_ENEMIES : WT_N_HENRY;
        const WtMask E = r ? g_maskE : g_maskI;
        double rest[WT_N_MAX];
        unsigned long sum = 0;
        int left = 10000;
        for (i = 0; i < n; ++i) if (E >> i & 1u) sum += a[i];
        for (i = 0; i < n; ++i) {
            const double v = sum && (E >> i & 1u) ? a[i] * 10000.0 / sum : 0.0;
            o[i] = (unsigned)(v + 1e-9), rest[i] = v - o[i], left -= (int)o[i];
        }
        while (sum && left-- > 0) {
            int b = -1;
            for (i = 0; i < n; ++i) if (rest[i] > 1e-9 && (b < 0 || rest[i] > rest[b] + 1e-12)) b = i;
            if (b < 0) break;
            ++o[b], rest[b] = -1;
        }
    }
    for (i = WT_N_HENRY; i < WT_N_ITEMS; ++i) q->item[i] = g_maskI >> i & 1u ? q->rawI[i] : 0;
}
// the model's own memory of the visit
static int m_start[22][DT_CELLS], m_startI[WT_N_ITEMS], m_startE[WT_N_ENEMIES];
static unsigned char m_touchI[WT_N_ITEMS], m_touchE[WT_N_ENEMIES];
// the list before the entry's first step: a way back to the first number gives the first list back, exactly
static struct { int foes, i, now; LONG serial; unsigned raw[WT_N_ITEMS]; unsigned char touch[WT_N_ITEMS]; WtMask E; } m_org = { -1 };
static int g_backs;  // how often the walk came back to it
static void MOrgStart(const Snap *a, int foes)  // before the model of a press: goes on from the entry's first list, or takes this one
{
    const int i = foes ? g_cnEs : g_cnWItem;
    if (m_org.foes == foes && m_org.i == i && m_org.serial == a->ser[foes] && m_org.E == (foes ? g_maskE : g_maskI)) return;
    m_org.foes = foes, m_org.i = i, m_org.now = (int)(foes ? a->foe[i] : a->item[i]), m_org.E = foes ? g_maskE : g_maskI;
    if (foes) memcpy(m_org.raw, a->rawE, sizeof a->rawE), memcpy(m_org.touch, m_touchE, sizeof m_touchE);
    else memcpy(m_org.raw, a->rawI, sizeof a->rawI), memcpy(m_org.touch, m_touchI, sizeof m_touchI);
}
static int MOrgBack(const Snap *b, int foes)  // after a press that moved: 1 = the first number is back (the list and the touched marks must be too)
{
    const int i = m_org.i;
    m_org.serial = b->ser[foes];
    if ((int)(foes ? b->foe[i] : b->item[i]) != m_org.now) return 0;
    CHECK(!memcmp(m_org.raw, foes ? b->rawE : b->rawI, foes ? sizeof b->rawE : sizeof b->rawI), "back at the first number, but another list");
    if (foes) memcpy(m_touchE, m_org.touch, sizeof m_touchE);
    else memcpy(m_touchI, m_org.touch, sizeof m_touchI);
    ++g_backs;
    return 1;
}
static void MVisit(void)
{
    m_org.foes = -1;
    memset(m_start, -1, sizeof m_start), memset(m_startI, -1, sizeof m_startI), memset(m_startE, -1, sizeof m_startE);
    memset(m_touchI, 0, sizeof m_touchI), memset(m_touchE, 0, sizeof m_touchE);
}
static void SameDrops(const Snap *a, const Snap *b, int item, int row, double tol)  // row -1: every row; the item itself is left out
{
    int r, i, bad = 0;
    for (r = 0; r < DT_ROWS; ++r)
        for (i = 0; i < DT_CELLS; ++i)
            if ((i != item || (row >= 0 && r != row)) && fabs(a->drop[r][i] - b->drop[r][i]) > tol) ++bad;
    CHECK(!bad, "%d other drop chances moved", bad);
}
static void SameLists(const Snap *a, const Snap *b, int items, int foes)
{
    if (items) CHECK(!memcmp(a->rawI, b->rawI, sizeof a->rawI), "[RandomizerItems] moved");
    if (foes) CHECK(!memcmp(a->rawE, b->rawE, sizeof a->rawE), "[RandomizerEnemies] moved");
    CHECK(!memcmp(a->rawS, b->rawS, sizeof a->rawS), "[SupplyWeights] moved");
}
static const char *Shown(int arg) { return (const char *)CnText(CN_VALID(arg)) + 2; }
// a step of a drop chance on one row against the rule: x = the row's new number of the item, everything in thousandths of a percent
static void RowRule(const Snap *a, const Snap *b, int r, int item, double x, double tol)
{
    double other = 0, f = 1, sum = 0;
    int j, bad = 0;
    for (j = 0; j < DT_CELLS; ++j) if (j != item) other += a->ask[r][j];  // (a row that asked for more than 100 % at Abundant gives what it frees to those first)
    if (other + x > 100000.0 + 1e-3) f = other > 0 ? (100000.0 - x) / other : 0;  // nothing is used up: the others shrink evenly
    for (j = 0; j < DT_CELLS; ++j) {
        sum += b->drop[r][j];
        if (j != item && fabs(b->drop[r][j] - a->ask[r][j] * f) > (f < 1 ? 2.1 * CnDropMult() + 1.1 : 1e-6)) ++bad;
    }
    CHECK(!bad, "row %d: %d others are not what the rule says (factor %.4f)", r, bad, f);
    CHECK(fabs(b->drop[r][item] - x) <= tol, "row %d: %.2f, the rule says %.2f", r, b->drop[r][item], x);
    CHECK(sum <= 100000.0 + 0.01, "row %d adds up to %.3f", r, sum);
    if (f < 1) CHECK(sum > 100000.0 - 60 * CnDropMult() - 60, "row %d: something went back to nothing (%.2f)", r, sum);
}
static double AvgOf(const Snap *q, int item)
{
    double s = 0;
    int r;
    for (r = 0; r < DT_ROWS_PAGE; ++r) if (r != 9) s += q->drop[r][item];
    return s / 20;
}
static int Round3(double v)  // thousandths; exactly between two the code's own choice is taken (the last bit of a sum decides there)
{
    DtTable t;
    int c;
    if (fabs(v - floor(v) - 0.5) > 1e-6) return (int)floor(v + 0.5);
    DtMenuTable(&t);
    c = CnDropOf(&t, g_cnEnemy, g_cnItem);
    return c == (int)floor(v) || c == (int)floor(v) + 1 ? c : (int)floor(v + 0.5);
}
static int g_was3;  // Round3 of the chance before the press
static void DropModel(const Snap *a, const Snap *b, int dir, int moved)
{
    const int e = g_cnEnemy, i = g_cnItem;
    const double mult = CnDropMult(), cap1 = mult < 1 ? mult * 100000 : 100000;
    double cap = cap1;  // (All Enemies: an enemy at 0 stays at 0 while another has a chance, so the average ends at the others' caps)
    const double cur = g_was3, now = e ? b->drop[e - 1][i] : AvgOf(b, i);
    int *st = &m_start[e][i], want, k, r;
    const double tol = e ? 0.51 * mult + 0.02 : 0.51 * mult + 0.6;
    if (!e && AvgOf(a, i) > 0) for (cap = 0, r = 0; r < DT_ROWS_PAGE; ++r) cap += r != 9 && a->drop[r][i] > 0 ? cap1 / 20 : 0;
    if (*st < 0 && moved) *st = (int)cur;
    want = MStop(cur, dir, *st < 0 ? (int)cur : *st);
    while (want >= 0 && (want + 5) / 10 == ((int)cur + 5) / 10) want = MStop(want, dir, *st < 0 ? (int)cur : *st);
    if (*st >= 0 && want >= 0 && (want + 5) / 10 == (*st + 5) / 10) want = *st;  // (stops the two decimals do not tell apart are one)
    for (k = 0; k < 2 && want >= 0 && moved && fabs(now - (want > cap ? cap : want)) > tol; ++k) want = MStop(want, dir, *st);  // (a stop the store's thousandths cannot hold is passed over)
    if (!moved) {
        CHECK(want < 0 || (dir > 0 && cur >= cap - 1.01 * mult - 0.6) || fabs(want - cur) <= mult + 1.1 || fabs(want - cur) < 10, "refused at %.0f (the next stop is %d)", cur, want);
        CHECK(DtSameData(&a->t, &b->t), "refused, but the table changed");
        return;
    }
    CHECK(want >= 0, "moved from %.0f past the last stop", cur);
    if (want < 0) return;
    if (want > cap) want = (int)cap;
    CHECK(fabs(now - want) <= tol, "%.0f -> %.2f, the stop is %d (start %d)", cur, now, want, *st);
    CHECK(dir > 0 ? now > cur : now < cur, "the wrong way: %.1f -> %.1f", cur, now);
    if (e) {
        RowRule(a, b, e - 1, i, want, tol);
        SameDrops(a, b, -1, -1 , 1e30);
        for (r = 0; r < DT_ROWS; ++r) if (r != e - 1) CHECK(!memcmp(a->cell[r], b->cell[r], sizeof a->cell[r]), "row %d changed too", r);
    } else {  // one factor for every enemy, at most the cap
        const double avg = AvgOf(a, i);
        double lo = 0, hi = 1e9, f = 0;
        if (avg > 0) {
            for (k = 0; k < 200; ++k) {  // (found by halving: no formula shared with the code under test)
                double s = 0;
                f = (lo + hi) / 2;
                for (r = 0; r < DT_ROWS_PAGE; ++r) if (r != 9) s += a->drop[r][i] * f > cap1 ? cap1 : a->drop[r][i] * f;
                if (s / 20 > want) hi = f;
                else lo = f;
            }
        }
        for (r = 0; r < DT_ROWS; ++r) {
            double x = avg > 0 ? a->drop[r][i] * f : want;
            if (x > cap1) x = cap1;
            if (r == 9) CHECK(!memcmp(a->cell[r], b->cell[r], sizeof a->cell[r]), "Whitestool changed");
            else RowRule(a, b, r, i, x, 0.51 * mult + 0.02 + x * 1e-3 / (avg > 0 ? avg / 100000 * 1000 + 1 : 1));
        }
    }
    SameLists(a, b, 1, 1);
    for (r = 0; r < DT_CELLS; ++r) CHECK(a->rar[r] == b->rar[r], "a class moved");
}
static void ListModel(const Snap *a, const Snap *b, int foes, int dir, int moved)
{
    const unsigned *x = foes ? a->foe : a->item, *y = foes ? b->foe : b->item, *raw = foes ? a->rawE : a->rawI;
    const int n = foes ? WT_N_ENEMIES : WT_N_HENRY, i = foes ? g_cnEs : g_cnWItem, cur = 10 * (int)x[i], hers = !foes && i >= WT_N_HENRY;
    int *st = foes ? &m_startE[i] : &m_startI[i], want, j, sum = 0, U = 0, T = 0, nu = 0, nt = 0, full = 0, step, bad = 0, wj = 0;
    double wv = 0;
    unsigned char *touch = foes ? m_touchE : m_touchI;
    const WtMask E = foes ? g_maskE : g_maskI;
    CHECK(DtSameData(&a->t, &b->t), "the drop table moved");
    SameLists(a, b, foes, !foes);
    for (j = 0; j < n; ++j) {
        sum += (int)y[j], full += E >> j & 1u ? (int)raw[j] : 0;
        if (j == i || !x[j]) continue;
        if (touch[j]) T += (int)x[j], ++nt;
        else U += (int)x[j], ++nu;
    }
    step = full >= 10000 || full <= 0 ? 0 : 10000 / full + 1;  // (greyed entries hold a part of the list: the shown numbers have gaps)
    CHECK(sum == 10000, "the shares add up to %d", sum);
    want = MStop(cur, dir, *st < 0 ? cur : *st);
    if (!moved) {
        CHECK(!memcmp(raw, foes ? b->rawE : b->rawI, sizeof b->rawI), "refused, but the list changed");
        CHECK(want < 0 || (!hers && !(nu + nt)) || (dir > 0 && !hers && (int)x[i] >= 10000 - nu - nt - step) || step, "refused at %d (the next stop is %d)", cur, want);
        return;
    }
    if (*st < 0) *st = cur;
    want = MStop(cur, dir, *st);
    MOrgStart(a, foes);
    if (MOrgBack(b, foes)) {
        CHECK(step || want == 10 * (int)y[i], "%d -> %u, the stop is %d", cur, y[i] * 10, want);
        return;
    }
    if (hers) {
        CHECK((int)y[i] * 10 == want, "hers: %d -> %u, the stop is %d", cur, y[i] * 10, want);
        for (j = 0; j < WT_N_ITEMS; ++j) bad += j != i && a->rawI[j] != b->rawI[j];
        CHECK(!bad, "hers moved %d others", bad);
        touch[i] = 1;
        return;
    }
    if (want / 10 > 10000 - nu - nt) want = 10 * (10000 - nu - nt);
    if (step) {  // the stop the gaps allow
        CHECK(dir > 0 ? (int)y[i] * 10 > cur : (int)y[i] * 10 < cur, "the wrong way");
        touch[i] = 1;
        return;
    }
    CHECK((int)y[i] * 10 == want, "%d -> %u, the stop is %d (start %d)", cur, y[i] * 10, want, *st);
    for (j = 0; j < n; ++j) {  // the untouched ones pay first, in proportion; the touched ones only when those are down to their last hundredth
        const int R = 10000 - want / 10;
        double v;
        if (j == i || !x[j]) continue;
        if (nu && R >= T + nu) v = touch[j] ? x[j] : (double)x[j] * (R - T) / U;
        else if (nu && R >= T) v = touch[j] ? x[j] : 0.5;
        else v = touch[j] ? (double)x[j] * R / (T ? T : 1) : 0;
        if (fabs(v - y[j]) > (touch[j] && nu && R >= T ? 0.01 : 1.01 + (nu && R - T < 40 * nu ? nu : nt && R < 40 * nt ? nt : 0))) {
            if (!bad++) wj = j, wv = v;
        }
    }
    CHECK(!bad, "%d others are not what the rule says (want %d, U %d in %d, T %d in %d; entry %d %u -> %u, the rule %.2f%s)", bad, want, U, nu, T, nt, wj, x[wj], y[wj], wv, touch[wj] ? " touched" : "");
    touch[i] = 1;
}
static double MLevel(int i, int g)
{
    double s = 0;
    int j, n = 0;
    if (g != kWtItems[i].drop) for (j = 0; j < WT_N_HENRY; ++j) if (kWtItems[j].drop == g) s += kWtDefItems[j], ++n;
    return n ? s / n : kWtDefItems[i];
}
static void ClassModel(const Snap *a, const Snap *b, int i, int dir, int moved)
{
    const int c = (kWtItems[i].flags & WTF_WEAPON) ? 6 : 5, want = ((a->rar[i] + dir) % c + c) % c;
    int j, r, sum = 0;
    for (j = 0; j < DT_CELLS; ++j) CHECK(j == i || a->rar[j] == b->rar[j], "another item's class moved");
    CHECK(!memcmp(a->cell, b->cell, sizeof a->cell), "a class change touched hand-set chances");
    CHECK(!memcmp(a->t.num, b->t.num, sizeof a->t.num), "a class change touched [DropTable]");
    SameLists(a, b, 0, 1);
    if (!moved) {
        CHECK(a->rar[i] == b->rar[i] && !memcmp(a->rawI, b->rawI, sizeof a->rawI), "refused, but something changed");
        CHECK(strstr(Shown(CNR_DRARITY), kCnRarWord[b->rar[g_cnItem]]) != NULL, "the shown class is another");
        return;
    }
    CHECK(b->rar[i] == want, "class %d, expected %d", b->rar[i], want);
    for (r = 0; r < DT_ROWS; ++r) if (a->cell[r][i] >= 0) CHECK(fabs(a->drop[r][i] - b->drop[r][i]) < 1e-6 || CnDropMult() > 1, "a hand-set chance followed the class");
    for (j = 0; j < WT_N_HENRY; ++j) sum += (int)b->item[j];
    CHECK(sum == 10000, "the world shares add up to %d", sum);
    m_startI[i] = -1;
    for (r = 0; r < 22; ++r) m_start[r][i] = -1;
    for (j = 0; j < WT_N_ITEMS; ++j) m_touchI[j] = (unsigned char)(g_cnTouchW >> j & 1u);  // (which of them stand after a class change: read from the page)
}
// ---------------------------------------------------------------- after every press
static void Everywhere(const Snap *q, int lp)
{
    ChpWinIn *w = &g_chpStubIn;
    char want[32], star[4];
    double sum = 0;
    int i, l, sel = 0;
    static Snap s_was;
    // shown = stored
    if (lp == LP_DROPS && CnDropMult() > 0) {
        const double v = g_cnEnemy ? q->drop[g_cnEnemy - 1][g_cnItem] : AvgOf(q, g_cnItem);
        const int c = (Round3(v) + 5) / 10;
        int hand = 0;
        for (i = 0; i < 21; ++i) hand |= i != 9 && (!g_cnEnemy || g_cnEnemy == i + 1) && q->cell[i][g_cnItem] >= 0;
        strcpy(star, hand ? " *" : "");
        sprintf(want, "%d.%02d %%%s", c / 100, c % 100, star);
        if (g_cnEnemy != 10) CHECK(!strcmp(want, Shown(CNR_DCHANCE)), "shown \"%s\", stored \"%s\"", Shown(CNR_DCHANCE), want);
    } else if (lp != LP_DROPS) {
        const unsigned v = lp == LP_ITEMSP ? q->item[g_cnWItem] : q->foe[g_cnEs];
        sprintf(want, "%u.%02u %%", v / 100, v % 100);
        CHECK(!strcmp(want, Shown(lp == LP_ITEMSP ? CNR_WCHANCE : CNR_ECHANCE)), "shown \"%s\", stored \"%s\"", Shown(lp == LP_ITEMSP ? CNR_WCHANCE : CNR_ECHANCE), want);
    }
    // the window
    CnFrame(lp);
    CHECK(g_chpStubLp == lp && !g_graphOn, "the window's page is %d", g_chpStubLp);
    for (i = 0; i < w->nSlice; ++i) sum += w->slice[i].frac, sel += w->slice[i].sel;
    CHECK(sum < 1.0005 && (sum > 0.9995 || (lp == LP_DROPS && 0)), "the pie adds up to %.5f", sum);
    CHECK(sel == 1, "%d slices are picked", sel);
    for (sum = 0, i = 0; i < w->nLine; ++i) if (strcmp(w->line[i].name, OLW_CHPW_EILEENS)) sum += w->line[i].pct;
    CHECK(fabs(sum - 100.0) < 0.004, "the lines add up to %.3f", sum);
    CHECK(w->nLine >= (lp == LP_ENEMYSP ? 3 : 5) && w->nLine <= CHPW_LINES && w->nSlice <= CHPW_SLICES && w->odds[0] && w->head[0] && w->footText[0], "the window is not filled");
    // every line of the rows (nothing faults, nothing is empty where it must not be, no text is longer than its room)
    for (i = 0; i < CNR_N; ++i) {
        const int id = CnRowDesc(i);
        if (CnArgPage(i) == lp && id == MSG_V73 + CN_LINE0) CHECK(strlen((const char *)g_cnTxtLine + 2) > 4 && strlen((const char *)g_cnTxtLine + 2) <= 52, "row %d: \"%s\"", i, g_cnTxtLine + 2);
    }
    // written and read back the same (only the sections that changed)
    if (!DtSameData(&s_was.t, &q->t) || memcmp(s_was.rawI, q->rawI, sizeof q->rawI) || memcmp(s_was.rawE, q->rawE, sizeof q->rawE) || memcmp(s_was.rawS, q->rawS, sizeof q->rawS)) {
        const int dt = !DtSameData(&s_was.t, &q->t);
        g_clock += 600;
        WtFlush(0);
        for (l = 0; l < WT_LISTS; ++l) {
            unsigned keep[WT_N_MAX];
            CHECK(!g_wtDirty[l], "[%s] still waits", kWtSect[l]);
            memcpy(keep, g_wtS[l], sizeof keep);
            WtReadList(l, 0);
            CHECK(!memcmp(keep, g_wtS[l], sizeof(unsigned) * WtListN(l)), "[%s] reads back another list", kWtSect[l]);
        }
        if (dt) {
            const DtTable keep = g_dtT;
            CHECK(!g_dtT.dirty, "the drop table still waits");
            DtReadLocked(0);
            CHECK(DtSameData(&keep, &g_dtT), "the drop table reads back another");
        }
        s_was = *q;
    }
}
static int Press(int arg, int dir)  // one tap on a row; 1 = it clicked (moved), 0 = it buzzed
{
    const int c = g_clicks, b = g_buzz;
    g_clock += 300;
    g_press = dir, g_held = 0;
    CnRowInput(arg);
    g_press = 0;
    CnRowInput(arg);
    CHECK(g_clicks + g_buzz - c - b == 1, "row %d: %d clicks, %d buzzes", arg, g_clicks - c, g_buzz - b);
    return g_clicks > c;
}
static void Enter(int arg) { g_clock += 300, g_enter = 1, CnRowInput(arg), g_enter = 0; }
static void Open(int lp) { g_lpage = lp, CnFrame(LP_CHANCES), CnFrame(lp), MVisit(); }

static void Walk(unsigned seed, int presses)
{
    static const int kRows[3][6] = { { CNR_DITEM, CNR_DRARITY, CNR_DENEMY, CNR_DCHANCE, CNR_DRESETI, CNR_DRESETP }, { CNR_WITEM, CNR_WRARITY, CNR_WCHANCE, CNR_WRESETI, CNR_WRESETP, CNR_WCHANCE },
                                     { CNR_EENEMY, CNR_ECHANCE, CNR_ERESETP, CNR_ECHANCE, CNR_ECHANCE, CNR_EENEMY } };
    static const int kLp[3] = { LP_DROPS, LP_ITEMSP, LP_ENEMYSP };
    static Snap a, b;
    int pg, n, i;
    g_cnEnemy = seed % 22, g_cnItem = seed * 7 % DT_CELLS, g_cnWItem = seed * 5 % WT_N_ITEMS, g_cnEs = seed % WT_N_ENEMIES;
    g_rnd = seed * 11400714819323198485ull + 5;
    memset(g_ini, 0, sizeof g_ini);
    for (i = 0; i < WT_LISTS; ++i) WtReadList(i, 1);
    DtReadIni();
    g_maskI = g_maskS = WT_ALL(WT_N_ITEMS), g_maskE = WT_ALL(WT_N_ENEMIES);
    if (seed % 4 == 1) g_maskI &= ~WT_HERS_MASK, g_maskS &= ~WT_HERS_MASK;
    if (seed % 4 >= 2) for (i = 0; i < 6; ++i) g_maskI &= ~WT_BIT(Rnd(WT_N_ITEMS)), g_maskS &= ~WT_BIT(Rnd(WT_N_ITEMS)), g_maskE &= ~WT_BIT(Rnd(WT_N_ENEMIES));
    memset(g_wtCache, 0, sizeof g_wtCache);
    g_gp[GP_DROP] = seed % 5 == 4 ? 1 + (int)Rnd(DROP_LEVELS - 1) : DROP_NORMAL;
    if (seed % 7 == 6) for (i = 0; i < 8; ++i) DtEditCell(Rnd(DT_ROWS), Rnd(DT_CELLS), Rnd(9000));  // an old file with hand-set chances
    WtSnapshot();
    CnLeave();
    // nothing pressed: the pages are opened and every item and enemy is looked at; the stores and the file stay as they are
    Take(&a);
    for (pg = 0; pg < 3; ++pg) {
        sprintf(g_where, "seed %u, page %d, no press", seed, pg);
        Open(kLp[pg]);
        for (i = 0; i < 40; ++i) {
            const int arg = pg == 0 ? (i & 1 ? CNR_DENEMY : CNR_DITEM) : pg == 1 ? CNR_WITEM : CNR_EENEMY;
            Press(arg, 1);
            Everywhere(&a, kLp[pg]);
        }
    }
    Take(&b);
    sprintf(g_where, "seed %u, no press", seed);
    CHECK(!memcmp(&a, &b, sizeof a), "looking at the pages changed something");
    for (n = 0; n < presses; ++n) {
        int arg, dir = Rnd(2) ? 1 : -1, moved, r;
        if (n % 60 == 0) pg = (int)Rnd(3), Open(kLp[pg]);
        r = (int)Rnd(100);
        arg = r < 58 ? kRows[pg][pg == 0 ? 3 : pg == 1 ? 2 : 1] : kRows[pg][Rnd(6)];
        if ((n / 12) % 3) dir = (n / 36) & 1 ? 1 : -1;  // runs in one direction reach the ends
        if (CnArgKind(arg) == CNK_ACTION && Rnd(6)) continue;
        if (pg == 0 && Rnd(400) == 0) {  // another Drop Rate (the page's first row; not chances.inc's)
            const int was = g_gp[GP_DROP];
            g_gp[GP_DROP] = (int)Rnd(DROP_LEVELS);
            if (g_gp[GP_DROP] != was) memset(m_start, -1, sizeof m_start);
            CnFrame(LP_DROPS);
        }
        sprintf(g_where, "seed %u press %d row %d %+d (%s / %s / %s / %s, x%g)", seed, n, arg, dir, kCnItemName[g_cnItem], g_cnEnemy ? kCnEnemyName[g_cnEnemy - 1] : "all", kCnItemName[g_cnWItem],
                kCnEnemyName[g_cnEs], CnDropMult());
        Take(&a);
        if (CnArgKind(arg) == CNK_ACTION) {
            const int item = arg == CNR_WRESETI ? g_cnWItem : g_cnItem, grey = CnRowGrey(arg), bz = g_buzz;
            Enter(arg);
            if (arg == CNR_DRESETP || arg == CNR_WRESETP || arg == CNR_ERESETP) {
                Take(&b);
                CHECK(!memcmp(&a, &b, sizeof a), "Reset This Page did not ask");
                if (Rnd(2)) {  // too late: it asks again
                    CnFrame(kLp[pg]);
                    g_clock += 6100;
                    Enter(arg);
                    Take(&b);
                    CHECK(!memcmp(&a, &b, sizeof a), "a late Enter reset the page");
                }
                g_clock += 200;  // (the draw notes the cursor's row every frame; the harness only here)
                g_cursorArg = arg, CnFrame(kLp[pg]);
                g_clock -= 284, Enter(arg);  // the next frame
                g_cursorArg = -1;
                Take(&b);
                if (arg == CNR_ERESETP) CHECK(!memcmp(b.rawE, kWtDefEnemies, sizeof kWtDefEnemies) && DtSameData(&a.t, &b.t), "Enemy Spawns is not at its defaults");
                else if (arg == CNR_WRESETP) {
                    CHECK(!memcmp(b.rawI, kWtDefItems, sizeof kWtDefItems) && DtAllocIsDefault() && !memcmp(a.cell, b.cell, sizeof a.cell), "World Items is not at its defaults");
                } else {
                    DtTable d;
                    DtInit(&d);
                    CHECK(DtSameData(&d, &b.t) && !memcmp(b.rawS, kWtDefSupply, sizeof kWtDefSupply), "Item Drops is not at its defaults");
                }
                MVisit();
            } else {
                Take(&b);
                if (grey) CHECK(g_buzz == bz + 1 && !memcmp(&a, &b, sizeof a), "a grey Reset This Item did something");
                else {
                    CHECK(b.rar[item] == kWtItems[item].drop, "the class did not go back");
                    if (arg == CNR_DRESETI) for (i = 0; i < DT_ROWS; ++i) CHECK(b.cell[i][item] < 0, "a hand-set chance stayed (row %d)", i);
                    else CHECK(!memcmp(a.cell, b.cell, sizeof a.cell), "World Items reset hand-set drop chances");
                    { int nw = 0, df = CnWorldDefault(item, &nw); CHECK(CnRowGrey(arg), "Reset This Item is not grey after it (%d, default %d, before %u; class %d of %d)", nw, df, a.item[item], b.rar[item], kWtItems[item].drop); }
                    SameLists(&a, &b, 0, 1);
                }
                for (i = 0; i < 22 && !grey; ++i) m_start[i][item] = -1;
                if (!grey) m_startI[item] = -1;
                for (i = 0; i < WT_N_ITEMS; ++i) m_touchI[i] = (unsigned char)(g_cnTouchW >> i & 1u);
            }
            Everywhere(&b, kLp[pg]);
            continue;
        }
        if (CnArgKind(arg) == CNK_VALUE && !CnRowGrey(arg) && Rnd(25) == 0) {  // a held key: many steps, only what always holds
            int f;
            g_was3 = Round3(g_cnEnemy ? a.drop[g_cnEnemy - 1][g_cnItem] : AvgOf(&a, g_cnItem));
            g_press = dir;
            for (f = 0; f < 150; ++f) g_held = dir, g_clock += 16, CnRowInput(arg), g_press = 0;
            g_held = 0, g_clock += 300, CnRowInput(arg);
            Take(&b);
            if (arg == CNR_DCHANCE) {
                if (m_start[g_cnEnemy][g_cnItem] < 0 && !DtSameData(&a.t, &b.t)) m_start[g_cnEnemy][g_cnItem] = g_was3;
                SameLists(&a, &b, 1, 1);
            } else {
                int *st = arg == CNR_WCHANCE ? &m_startI[g_cnWItem] : &m_startE[g_cnEs];
                if (a.ser[arg == CNR_ECHANCE] != b.ser[arg == CNR_ECHANCE]) {
                    if (*st < 0) *st = 10 * (int)(arg == CNR_WCHANCE ? a.item[g_cnWItem] : a.foe[g_cnEs]);
                    MOrgStart(&a, arg == CNR_ECHANCE);
                    if (MOrgBack(&b, arg == CNR_ECHANCE)) ;
                    else if (arg == CNR_WCHANCE) m_touchI[g_cnWItem] = 1;
                    else m_touchE[g_cnEs] = 1;
                }
                CHECK(DtSameData(&a.t, &b.t), "the drop table moved");
                SameLists(&a, &b, arg != CNR_WCHANCE, arg != CNR_ECHANCE);
            }
            Everywhere(&b, kLp[pg]);
            continue;
        }
        {
            const int grey = CnArgKind(arg) == CNK_VALUE && CnRowGrey(arg), wasD = g_cnItem, wasW = g_cnWItem;
            if (arg == CNR_DCHANCE) g_was3 = Round3(g_cnEnemy ? a.drop[g_cnEnemy - 1][g_cnItem] : AvgOf(&a, g_cnItem));
            moved = Press(arg, dir);
            Take(&b);
            if (grey) CHECK(!moved && !memcmp(&a, &b, sizeof a), "a grey Chance moved");
            else if (arg == CNR_DCHANCE) DropModel(&a, &b, dir, moved);
            else if (arg == CNR_WCHANCE) ListModel(&a, &b, 0, dir, moved);
            else if (arg == CNR_ECHANCE) ListModel(&a, &b, 1, dir, moved);
            else if (arg == CNR_DRARITY) ClassModel(&a, &b, g_cnItem, dir, moved);
            else if (arg == CNR_WRARITY) ClassModel(&a, &b, g_cnWItem, dir, moved);
            else {
                CHECK(moved && !memcmp(&a, &b, sizeof a), "a picker changed a number");
                if (arg == CNR_DITEM) CHECK(wasD != g_cnItem && wasW == g_cnWItem, "the item row");
            }
        }
        Everywhere(&b, kLp[pg]);
    }
}
// a class stepped through and back gives the first world list; the window's words
static void Fixed(void)
{
    static Snap a, b;
    int i, k;
    strcpy(g_where, "fixed");
    Walk(1000, 0);
    g_gp[GP_DROP] = DROP_NORMAL, g_maskI = g_maskS = WT_ALL(WT_N_HENRY), g_maskE = WT_ALL(WT_N_ENEMIES);
    memset(g_wtCache, 0, sizeof g_wtCache);
    strcpy(g_where, "fixed");
    Open(LP_DROPS);
    g_cnItem = 2, g_cnEnemy = 6;  // Medical Kit, Gum Head: the draft's pictures
    CnFrame(LP_DROPS), g_clock += 300, CnFrame(LP_DROPS);
    CHECK(!strcmp(Shown(CNR_DCHANCE), "2.65 %"), "Medical Kit on Gum Head: %s", Shown(CNR_DCHANCE));
    CHECK(!strcmp(g_chpStubIn.odds, "1 in 38 kills") && !strcmp(g_chpStubIn.head, "WHAT GUM HEAD LEAVES"), "%s / %s", g_chpStubIn.odds, g_chpStubIn.head);
    CnRowDesc(CNR_DCHANCE);
    CHECK(!strcmp((char *)g_cnTxtLine + 2, "How often a Gum Head leaves it."), "%s", g_cnTxtLine + 2);
    for (i = 0; i < 15; ++i) Press(CNR_DCHANCE, 1);
    CnFrame(LP_DROPS), CnRowDesc(CNR_DCHANCE);
    CHECK(!strcmp(Shown(CNR_DCHANCE), "10.00 % *") && !strcmp((char *)g_cnTxtLine + 2, "7.35 % taken from nothing. The others stay."), "%s / %s", Shown(CNR_DCHANCE), g_cnTxtLine + 2);
    CHECK(!strcmp(g_chpStubIn.odds, "1 in 10 kills"), "%s", g_chpStubIn.odds);
    {
        static const char *const kN[6] = { "COMMON", "UNCOMMON", "RARE", "LEGENDARY", "MYTHIC", "NOTHING" };
        static const float kP[6] = { 17.58f, 13.35f, 1.20f, 0.15f, 0.07f, 67.65f };
        static const int kA[6] = { 0, 1, 0, 0, 0, -1 };
        CHECK(g_chpStubIn.nLine == 6 && !strcmp(g_chpStubIn.footText, "1.35 %"), "%d lines, foot %s", g_chpStubIn.nLine, g_chpStubIn.footText);
        for (i = 0; i < 6; ++i) CHECK(!strcmp(g_chpStubIn.line[i].name, kN[i]) && fabs(g_chpStubIn.line[i].pct - kP[i]) < 0.001 && g_chpStubIn.line[i].arrow == kA[i] && g_chpStubIn.line[i].hot == (kA[i] != 0),
                                      "line %d: %s %.2f %+d %d", i, g_chpStubIn.line[i].name, g_chpStubIn.line[i].pct, g_chpStubIn.line[i].arrow, g_chpStubIn.line[i].hot);
    }
    for (i = 0; i < 15; ++i) Press(CNR_DCHANCE, -1);
    CHECK(!strcmp(Shown(CNR_DCHANCE), "2.65 % *"), "back at its start: %s", Shown(CNR_DCHANCE));
    Enter(CNR_DRESETI);
    CHECK(!strcmp(Shown(CNR_DCHANCE), "2.65 %"), "reset: %s", Shown(CNR_DCHANCE));
    g_gp[GP_DROP] = 0, CnFrame(LP_DROPS);
    CHECK(CnRowGrey(CNR_DCHANCE) && !CnRowGrey(CNR_DRARITY), "Drop Rate Off");
    g_gp[GP_DROP] = 1, CnFrame(LP_DROPS);
    for (i = 0; i < 80; ++i) Press(CNR_DCHANCE, 1);
    CnRowDesc(CNR_DCHANCE);
    CHECK(!strcmp((char *)g_cnTxtLine + 2, "25 % is the most at Drop Rate x0.25."), "%s at %s", g_cnTxtLine + 2, Shown(CNR_DCHANCE));
    Enter(CNR_DRESETI);
    g_gp[GP_DROP] = DROP_NORMAL;
    Open(LP_ITEMSP);
    g_cnWItem = 33;  // Torch, a weapon: six classes round and back
    Take(&a);
    for (k = 0; k < 6; ++k) Press(CNR_WRARITY, 1);
    for (k = 0; k < 4; ++k) Press(CNR_WRARITY, -1);
    for (k = 0; k < 4; ++k) Press(CNR_WRARITY, 1);
    Take(&b);
    memcpy(b.ser, a.ser, sizeof b.ser);  // (counters of the changes, not the list)
    CHECK(!memcmp(&a, &b, sizeof a), "round through the classes and back: another list");
    CnFrame(LP_ITEMSP);
    g_cnWItem = 6, CnFrame(LP_ITEMSP);
    CHECK(!strcmp(g_chpStubIn.head, "WHAT A PICKUP BECOMES") && g_chpStubIn.nLine == 5, "%s %d", g_chpStubIn.head, g_chpStubIn.nLine);
    printf("  World Items: Holy Candle %s, %s; lines %.2f %.2f %.2f %.2f %.2f, weapons %s\n", Shown(CNR_WCHANCE), g_chpStubIn.odds, g_chpStubIn.line[0].pct, g_chpStubIn.line[1].pct, g_chpStubIn.line[2].pct,
           g_chpStubIn.line[3].pct, g_chpStubIn.line[4].pct, g_chpStubIn.footText);
    Press(CNR_WCHANCE, 1);
    CnRowDesc(CNR_WCHANCE);
    CHECK(!strcmp(Shown(CNR_WCHANCE), "6.00 %") && !strcmp((char *)g_cnTxtLine + 2, "The other 33 items share the rest: 94.00 %."), "%s / %s", Shown(CNR_WCHANCE), g_cnTxtLine + 2);
    Open(LP_ENEMYSP);
    CHECK(!strcmp(g_chpStubIn.footText, "1.5 : 1") && g_chpStubIn.nLine == 3 && fabs(g_chpStubIn.line[0].pct - 60.0) < 0.001, "%s %.2f", g_chpStubIn.footText, g_chpStubIn.line[0].pct);
    for (k = 0; k < 250; ++k) Press(CNR_ECHANCE, 1);  // to the top: there is a way back
    Take(&a);
    CHECK(a.foe[g_cnEs] == 10000 - 20, "the top is %u", a.foe[g_cnEs]);
    CHECK(Press(CNR_ECHANCE, -1), "no way back from the top");
    CnFrame(LP_CHANCES);
    CHECK(g_chpStubLp == -1 && g_cnOpen.lp == -1 && !g_cnTouchW && !g_cnTouchE && g_cnStartE[g_cnEs] == -1, "the visit is not over");
    WtDiscard();  // "No" at the exit
    Take(&b);
    CHECK(!memcmp(b.rawI, g_wtSnap[WT_ITEMS], sizeof(unsigned) * WT_N_ITEMS) && !memcmp(b.rawE, g_wtSnap[WT_ENEMIES], sizeof(unsigned) * WT_N_ENEMIES) && DtSameData(&b.t, &g_dtSnap), "\"No\" did not put everything back");
}
static void AsV3105(void)  // no press: an ini v3.105.0 wrote gives every chance it gave there (test\chpsame_v3105.txt), also after the pages were opened and looked at
{
    static char line[40000];
    unsigned long long o[SM_N], w;
    FILE *f = fopen("chpsame_v3105.txt", "rb");
    Sect *s = NULL;
    int n = 0, i, pass;
    CHECK(f != NULL, "chpsame_v3105.txt is missing");
    while (f && fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!strncmp(line, "#ini", 4)) memset(g_ini, 0, sizeof g_ini), s = NULL, sprintf(g_where, "v3.105.0's ini %s", line + 5);
        else if (line[0] == '[') line[strlen(line) - 1] = 0, s = SectOf(line + 1);
        else if (!strncmp(line, "#sums", 5)) {
            static Sect was[8];
            const int writes = g_iniWrites;
            int j, same = 1;
            memcpy(was, g_ini, sizeof was);
            SmLoad(), CnLeave();
            for (pass = 0; pass < 2; ++pass) {
                const char *p = line + 5;
                SmSums(o);
                for (i = 0; i < SM_N; ++i, p += 17) CHECK(sscanf(p, "%llx", &w) == 1 && w == o[i], "checksum %d differs (%s)", i, pass ? "after a look at the pages" : "as loaded");
                g_gp[GP_DROP] = DROP_NORMAL;
                for (i = 0; i < 60; ++i) {
                    static const int kLp[3] = { LP_DROPS, LP_ITEMSP, LP_ENEMYSP }, kA[3] = { CNR_DITEM, CNR_WITEM, CNR_EENEMY };
                    if (i % 20 == 0) Open(kLp[i / 20]);
                    Press(kA[i / 20], 1), CnFrame(kLp[i / 20]);
                }
                g_clock += 1000, WtFlush(1);
            }
            for (j = 0; j < 8; ++j) same &= was[j].len == g_ini[j].len && !memcmp(was[j].t, g_ini[j].t, was[j].len);  // (a section that was only asked for has a name and no text)
            CHECK(g_iniWrites == writes && same, "the ini was written without a press (%d writes)", g_iniWrites - writes);
            ++n;
        } else if (s && line[0] && line[0] != ';') {
            memcpy(s->t + s->len, line, strlen(line) + 1), s->len += (DWORD)strlen(line) + 1, s->t[s->len] = 0;
        }
    }
    if (f) fclose(f);
    CHECK(n == 16, "%d of 16 inis", n);
}
int main(int argc, char **argv)
{
    const int seeds = argc > 1 ? atoi(argv[1]) : 200, presses = argc > 2 ? atoi(argv[2]) : 10000;
    int i = 0;
    InitializeCriticalSection(&g_cs);
    AsV3105();
    printf("as v3.105.0: %ld checks, %d failed\n", g_checks, g_fail);
    Fixed();
    printf("fixed: %ld checks, %d failed\n", g_checks, g_fail);
    if (argc > 3) Walk((unsigned)atoi(argv[3]), presses);  // one seed alone
    else for (i = 0; i < seeds && g_fail < 25; ++i) Walk((unsigned)i, presses);
    CHECK(g_backs > 1000, "only %d ways back to a first number", g_backs);
    printf("%d times back at an entry's first number\n", g_backs);
    printf("chpwalk: %d seeds x %d presses, %ld checks, %d failed (%d ini writes)\n", i, presses, g_checks, g_fail, g_iniWrites);
    return g_fail != 0;
}
