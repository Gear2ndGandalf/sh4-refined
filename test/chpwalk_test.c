// v3.106.0 CHP: walks every row of Item Drops, World Items and Enemy Spawns with random presses through the real rows (src\chances.inc on the real
// stores wtstore.inc / dtstore.inc, a memory ini in place of the file). v3.119.0 APPLY: a press changes the page's copy alone. Each press is checked
// against a second, simple model of the rules written here: the ladder as a plain list of stops, one number moves and nothing else, no sum past 100 %,
// one factor for All Enemies; until Apply (or Reset This Page) neither a store nor the ini moves. v4.0.0 HUNDRED: World Items (Eileen's weapons among them)
// and Enemy Spawns are 100 % in all: a step up ends there, Apply takes exactly 100 % and the page shows the same numbers afterwards; a page with numbers
// that are not applied is left at the second try only. After every press: the shown number, the window's numbers, the ini written and read back the same.
// Every(): each item and each enemy by itself, down to 0 and up to the end, with and without hers, at every Drop Rate.
// Build and run: test\build_chpwalk_test.cmd [seeds] [presses each].
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <process.h>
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
static void Fail(const char *f, ...)
{
    va_list a;
    if (++g_fail > 25) return;
    va_start(a, f), printf("FAIL %s: ", g_where), vprintf(f, a), printf("\n"), va_end(a);
}
#define CHECK(c, ...) ((void)++g_checks, (c) ? (void)0 : Fail(__VA_ARGS__))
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
typedef struct { DtTable t; unsigned rawI[WT_N_MAX], rawE[WT_N_MAX], rawS[WT_N_MAX]; } Store;  // what the game uses
static void Take(Store *q)
{
    memset(q, 0, sizeof *q);
    DtMenuTable(&q->t);
    q->t.dirty = 0;
    memcpy(q->rawI, g_wtS[WT_ITEMS], sizeof q->rawI), memcpy(q->rawE, g_wtS[WT_ENEMIES], sizeof q->rawE), memcpy(q->rawS, g_wtS[WT_SUPPLY], sizeof q->rawS);
}
static void Eff(const unsigned *a, int foes, unsigned *o)  // the shares over what can come now, worked out here: whole hundredths, the largest remainders round up
{
    const int n = foes ? WT_N_ENEMIES : WT_N_ITEMS;  // (v4.0.0: hers are a part of the 100 %)
    const WtMask E = foes ? g_maskE : g_maskI;
    double rest[WT_N_MAX];
    unsigned long sum = 0;
    int left = 10000, i;
    memset(o, 0, sizeof(unsigned) * WT_N_MAX);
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
    for (i = 0; sum > 10000 && i < n; ++i)  // (one that is on stays on)
        if ((E >> i & 1u) && a[i] && !o[i]) {
            int b = 0, j;
            for (j = 1; j < n; ++j) if (o[j] > o[b]) b = j;
            --o[b], o[i] = 1;
        }
}
static const char *Shown(int arg) { return (const char *)CnText(CN_VALID(arg)) + 2; }
static const char *Line(int arg) { return CnRowDesc(arg) == MSG_V73 + CN_LINE0 ? (const char *)g_cnTxtLine + 2 : ""; }
// the model's own copy of the page
static DtTable m_t, m_t0;
static unsigned m_w[WT_N_MAX], m_w0[WT_N_MAX];
static unsigned char m_one[WT_N_MAX];
static int m_lp;
static void MPage(int lp)  // the page is opened, or shows the stores again
{
    memset(m_w, 0, sizeof m_w), memset(m_one, 0, sizeof m_one);
    DtMenuTable(&m_t), m_t0 = m_t, m_lp = lp;
    if (lp != LP_DROPS) Eff(g_wtS[lp == LP_ITEMSP ? WT_ITEMS : WT_ENEMIES], lp == LP_ENEMYSP, m_w);
    memcpy(m_w0, m_w, sizeof m_w);
}
static int MSum(const unsigned *w) { int i, s = 0; for (i = 0; i < (m_lp == LP_ITEMSP ? WT_N_ITEMS : WT_N_ENEMIES); ++i) s += (int)w[i]; return s; }
static int MDirty(void) { return (m_lp != LP_ENEMYSP && !DtSameData(&m_t, &m_t0)) || memcmp(m_w, m_w0, sizeof m_w); }
static void Rows(const DtTable *t, double ask[DT_ROWS][DT_CELLS], double *full)  // thousandths of a percent at the Drop Rate in use
{
    unsigned s[WT_N_MAX];
    double p[DT_CELLS];
    int r, i, tilt;
    memset(s, 0, sizeof s);
    tilt = (WtSupplyShares(s) & WTP_TILT) != 0;
    for (r = 0; r < DT_ROWS; ++r) {
        memset(p, 0, sizeof p);
        if (CnDropMult() > 0) DtNominalRaw(t, CnDropMult(), r, s, tilt, p);
        for (i = 0, full[r] = 0; i < DT_CELLS; ++i) ask[r][i] = p[i] * 100000.0, full[r] += ask[r][i];
    }
}
static double Drop(const DtTable *t, int e, int i)  // the shown chance of enemy e (0 = the average of the 20)
{
    double a[DT_ROWS][DT_CELLS], f[DT_ROWS], s = 0;
    int r;
    Rows(t, a, f);
    if (e) return e == 10 ? 0 : a[e - 1][i] / (f[e - 1] > 100000 ? f[e - 1] / 100000 : 1);
    for (r = 0; r < DT_ROWS_PAGE; ++r) if (r != 9) s += a[r][i] / (f[r] > 100000 ? f[r] / 100000 : 1);
    return s / 20;
}
static int Cents(double v, int e, int i) { DtTable t; int c; CnTable(&t), c = CnDropOf(&t, e, i); return fabs(v - c) <= 0.51 ? (c + 5) / 10 : -1; }  // two decimals; -1 = the page works with another number
static int g_over, g_ups, g_ends;
static void DropModel(int dir, int moved)
{
    const int e = g_cnEnemy, i = g_cnItem;
    const double mult = CnDropMult(), cap = mult < 1 ? mult * 100000 : 100000, was = Drop(&m_t, e, i), now = Drop(&g_cnD.t, e, i), st = Drop(&m_t0, e, i);
    const int start = m_t.rar[i] == m_t0.rar[i] ? (int)floor(st + 0.5) : -1, cur = (int)floor(was + 0.5);
    double a[DT_ROWS][DT_CELLS], b[DT_ROWS][DT_CELLS], z[DT_ROWS][DT_CELLS], fa[DT_ROWS], fb[DT_ROWS], fz[DT_ROWS], f = 0, big = 0;
    int want, k, r, j, bad = 0;
    Rows(&m_t, a, fa), Rows(&g_cnD.t, b, fb), Rows(&m_t0, z, fz);
    for (r = 0; r < DT_ROWS; ++r) for (j = 0; j < DT_CELLS; ++j) bad += m_t.cell[r][j] != g_cnD.t.cell[r][j] && (!moved || j != i || r == 9 || (e && r != e - 1));
    CHECK(!bad && !memcmp(m_t.num, g_cnD.t.num, sizeof m_t.num) && !memcmp(m_t.rar, g_cnD.t.rar, sizeof m_t.rar), "%d other drop chances moved", bad);
    want = MStop(cur, dir, start);
    if (!moved) {
        int full = 0;
        for (r = 0; r < DT_ROWS; ++r)  // an enemy that has no room for the stop
            if (r != 9 && (!e || r == e - 1)) full |= fa[r] - a[r][i] + (e ? want : was > 0 ? a[r][i] * want / was : want) > 100000 - 1.1 * mult - 1;
        CHECK(want < 0 || (dir > 0 && (full || was >= cap - 1.1 * mult - 0.6 || (!e && was > 0))) || fabs(want - was) < 10 + mult, "refused at %.1f (the next stop is %d)", was, want);
        if (dir > 0 && full) {
            const char *l = Line(CNR_DCHANCE);
            ++g_over;
            CHECK(strstr(l, "lower another item") || strstr(l, "is the most at") || !strcmp(l, OLW_CHP_TOP), "full, but the line says \"%s\"", l);
        }
        return;
    }
    g_ups += dir > 0;
    CHECK(dir > 0 ? now > was : now < was, "the wrong way: %.1f -> %.1f", was, now);
    for (k = 0; k < 4 && want >= 0 && fabs(now - (want > cap ? cap : want)) > (e ? 0.51 * mult + 0.6 : 0.51 * mult + 1.1); ++k) want = MStop(want, dir, start);  // (a stop two decimals or the store do not tell apart is passed over)
    for (r = 0, j = 0; r < DT_ROWS; ++r) j |= r != 9 && (!e || r == e - 1) && (fa[r] > 100000 || fz[r] > 100000);  // (chances set at x1 that ask for more than 100 % at Abundant: the row shows them all shrunk)
    for (r = 0, k = j ? 0 : k; !e && dir > 0 && r < DT_ROWS_PAGE; ++r) if (b[r][i] > 0 && b[r][i] < cap - 0.5) break;
    j |= !e && dir > 0 && r == DT_ROWS_PAGE;  // (every enemy that leaves it is at the most: as far as it goes)
    CHECK(j || (want >= 0 && k < 4), "%.1f -> %.2f is no stop (start %d)", was, now, start);
    for (r = 0; r < DT_ROWS; ++r) CHECK(fb[r] <= 100000.0 + 0.001 || fb[r] <= fa[r] + 0.001, "row %d adds up to %.3f", r, fb[r]);
    if (!e && fa[0] <= 100000) {  // one factor for every enemy (from 0: the page's first proportions)
        double (*o)[DT_CELLS] = was > 0 || start <= 0 ? a : z;
        for (r = 0; r < DT_ROWS; ++r) if (r != 9 && o[r][i] > big && b[r][i] < cap - 2 * mult && fa[r] <= 100000) big = o[r][i], f = b[r][i] / o[r][i];
        for (r = 0; r < DT_ROWS && big > 0; ++r)
            if (r != 9 && b[r][i] < cap - 2 * mult && fa[r] <= 100000) CHECK(fabs(b[r][i] - o[r][i] * f) <= 1.1 * mult * (1 + o[r][i] / big) + 0.01 || DtSameData(&g_cnD.t, &m_t0) || (!m_one[i] && g_cnD.t.cell[r][i] == m_t0.cell[r][i]),
                                                        "row %d: %.2f, the factor says %.2f", r, b[r][i], o[r][i] * f);
    }
    if (e) m_one[i] = 1;
}
static void ListModel(int i, int dir, int moved)
{
    const int cur = 10 * (int)m_w[i], room = 10000 - MSum(m_w) + (int)m_w[i];
    int j, bad = 0, want = MStop(cur, dir, 10 * (int)m_w0[i]);
    if (want > 10 * room) want = 10 * room, ++g_ends;  // (the last step up ends where the page is at 100 %)
    if (want < 0 || want == cur) {
        CHECK(!moved && !memcmp(m_w, g_cnD.w, sizeof m_w), "%d -> %u: there is no room (%d)", cur, g_cnD.w[i] * 10, room);
        if (dir > 0) ++g_over, CHECK(!strcmp(Line(m_lp == LP_ITEMSP ? CNR_WCHANCE : CNR_ECHANCE), OLW_CHP_FULL), "no room, but the line says \"%s\"", g_cnTxtLine + 2);
        return;
    }
    CHECK(moved && (int)g_cnD.w[i] * 10 == want, "%d -> %u, the stop is %d", cur, g_cnD.w[i] * 10, want);
    for (j = 0; j < WT_N_MAX; ++j) bad += j != i && m_w[j] != g_cnD.w[j];
    CHECK(!bad && DtSameData(&m_t, &g_cnD.t), "%d others moved", bad);
    g_ups += dir > 0;
}
static void ClassModel(int i, int dir, int moved)
{
    const int c = (kWtItems[i].flags & WTF_WEAPON) ? 6 : 5, was = DtGetRar(&m_t, i), want = ((was + dir) % c + c) % c, now = DtGetRar(&g_cnD.t, i);
    int j, r, bad = 0;
    CHECK(!memcmp(m_w, g_cnD.w, sizeof m_w), "a class change moved a share");
    if (!moved) {
        CHECK(DtSameData(&m_t, &g_cnD.t), "refused, but something changed");
        return;
    }
    CHECK(now == want, "class %d, expected %d", now, want);
    for (r = 0; r < DT_ROWS; ++r)
        for (j = 0; j < DT_CELLS; ++j) {
            const int x = m_t.cell[r][j], y = g_cnD.t.cell[r][j], d = DtDefCell(r, j);
            bad += j != i ? x != y : x >= 0 && x != d ? y != x : want != DtDefRar(i) ? y != -1 : y != x && y != d;  // (hand-set: stays; a default one: only in its default class)
        }
    for (j = 0; j < DT_CELLS; ++j) bad += j != i && m_t.rar[j] != g_cnD.t.rar[j];
    CHECK(!bad && !memcmp(m_t.num, g_cnD.t.num, sizeof m_t.num), "a class change moved %d other things", bad);
}
static int g_applied, g_not100, g_asked;
static void ApplyModel(const Store *a, const Store *b)  // after Apply: the stores hold what the page showed
{
    const int foes = m_lp == LP_ENEMYSP, n = foes ? WT_N_ENEMIES : WT_N_ITEMS, moved = memcmp(m_w, m_w0, sizeof m_w) != 0;
    const unsigned *raw = foes ? a->rawE : a->rawI, *now = foes ? b->rawE : b->rawI;
    const WtMask E = foes ? g_maskE : g_maskI;
    unsigned e[WT_N_MAX];
    double out = 0, in = 0, out1 = 0, in1 = 0;
    int j;
    CHECK(!memcmp(a->rawS, b->rawS, sizeof a->rawS), "[SupplyWeights] moved");
    if (foes) CHECK(DtSameData(&a->t, &b->t) && !memcmp(a->rawI, b->rawI, sizeof a->rawI), "Enemy Spawns wrote another page");
    else CHECK(DtSameData(&m_t, &b->t) && !memcmp(a->rawE, b->rawE, sizeof a->rawE), "the drop table is not the page's");
    if (m_lp == LP_DROPS || !moved) {  // (v4.0.0: a class alone moves no number of World Items)
        CHECK(!memcmp(a->rawI, b->rawI, sizeof a->rawI) && !memcmp(a->rawE, b->rawE, sizeof a->rawE), "a class or a drop chance moved a list");
        return;
    }
    Eff(now, foes, e);
    CHECK(MSum(m_w) == 10000, "applied at %d", MSum(m_w));
    for (j = 0; j < n; ++j) {
        CHECK(e[j] == m_w[j], "entry %d: %u, the page showed %u", j, e[j], m_w[j]);
        E >> j & 1u ? (in += raw[j], in1 += now[j]) : (out += raw[j], out1 += now[j]);
    }
    if (in > 0 && out > 0) CHECK(fabs(out1 * in / (in1 * out) - 1) < 0.01, "what cannot come now had %.4f of the rest, now %.4f", out / in, out1 / in1);
    ++g_applied;
}
// ---------------------------------------------------------------- after every press
static void Everywhere(const Store *q, int lp)
{
    ChpWinIn *w = &g_chpStubIn;
    char want[32];
    double sum = 0, hers = 0, lines = 100;
    int i, l, sel = 0, moved;
    static Store s_was;
    CHECK(DtSameData(&m_t, &g_cnD.t) && !memcmp(m_w, g_cnD.w, sizeof m_w), "the page's copy is not the model's");
    if (lp == LP_DROPS && CnDropMult() > 0) {  // the shown number
        const int c = Cents(Drop(&m_t, g_cnEnemy, g_cnItem), g_cnEnemy, g_cnItem);
        int hand = 0;
        for (i = 0; i < 21; ++i) hand |= i != 9 && (!g_cnEnemy || g_cnEnemy == i + 1) && m_t.cell[i][g_cnItem] >= 0 && m_t.cell[i][g_cnItem] != DtDefCell(i, g_cnItem);
        sprintf(want, "%d.%02d %%%s", c / 100, c % 100, hand ? " *" : "");
        if (g_cnEnemy != 10) CHECK(!strcmp(want, Shown(CNR_DCHANCE)), "shown \"%s\", it is \"%s\"", Shown(CNR_DCHANCE), want);
    } else if (lp != LP_DROPS) {
        const unsigned v = m_w[lp == LP_ITEMSP ? g_cnWItem : g_cnEs];
        sprintf(want, "%u.%02u %%", v / 100, v % 100);
        CHECK(!strcmp(want, Shown(lp == LP_ITEMSP ? CNR_WCHANCE : CNR_ECHANCE)), "shown \"%s\", it is \"%s\"", Shown(lp == LP_ITEMSP ? CNR_WCHANCE : CNR_ECHANCE), want);
        for (i = WT_N_HENRY; lp == LP_ITEMSP && i < WT_N_ITEMS; ++i) hers += m_w[i] / 100.0;
        lines = MSum(m_w) / 100.0;
    }
    CnFrame(lp);  // the window: the page's numbers, a gap for what is missing
    CHECK(g_chpStubLp == lp && !g_graphOn, "the window's page is %d", g_chpStubLp);
    for (i = 0; i < w->nSlice; ++i) sum += w->slice[i].frac, sel += w->slice[i].sel;
    CHECK(fabs(sum - lines / 100) < 0.0005, "the pie adds up to %.5f (%.2f %% on the page)", sum, lines);
    CHECK(sel == 1, "%d slices are picked", sel);
    for (sum = 0, i = 0; i < w->nLine; ++i) sum += w->line[i].pct;
    CHECK(fabs(sum - lines) < 0.004, "the lines add up to %.3f, not %.2f", sum, lines);
    if (lp == LP_DROPS) {
        CHECK(!w->nMore, "Item Drops has no total");
    } else {  // v4.0.0 HUNDRED: TOTAL (red while it is not 100 %), and hers where they can come
        sprintf(want, "%.2f %%", lines);
        CHECK(w->nMore == 1 + (lp == LP_ITEMSP && (g_maskI & WT_HERS_MASK)) && !strcmp(w->more[0].name, OLW_CHPW_TOTAL) && !strcmp(w->more[0].text, want) && (w->more[0].rgb == 0) == (lines == 100),
              "TOTAL is \"%s\" (%06lX), the page has %s", w->more[0].text, w->more[0].rgb, want);
        sprintf(want, "%.2f %%", hers);
        if (w->nMore > 1) CHECK(!strcmp(w->more[1].name, OLW_CHPW_HERS) && !strcmp(w->more[1].text, want), "EILEEN'S is \"%s\", the page has %s", w->more[1].text, want);
    }
    CHECK(w->nLine >= (lp == LP_ENEMYSP ? 3 : 5) && w->nLine <= CHPW_LINES && w->nSlice <= CHPW_SLICES && w->odds[0] && w->head[0] && w->footText[0], "the window is not filled");
    for (i = 0; i < CNR_N; ++i) {  // every line of the rows (nothing faults, no text is longer than its room)
        const char *t = CnArgPage(i) == lp ? Line(i) : "";
        CHECK(!t[0] || (strlen(t) > 4 && strlen(t) <= 52), "row %d: \"%s\"", i, t);
    }
    i = lp == LP_DROPS ? CNR_DAPPLY : lp == LP_ITEMSP ? CNR_WAPPLY : CNR_EAPPLY;
    moved = lp != LP_DROPS && memcmp(m_w, m_w0, sizeof m_w);
    CHECK(CnRowGrey(i) == (!MDirty() || (moved && MSum(m_w) != 10000)), "Apply is %s at %.2f %%", CnRowGrey(i) ? "grey" : "live", lines);
    if (moved && MSum(m_w) != 10000) sprintf(want, "Total %.2f %%: Apply ", lines), CHECK(!strncmp(Line(i), want, strlen(want)), "Apply says \"%s\"", g_cnTxtLine + 2), ++g_not100;
    CHECK((CnBackDesc() == MSG_V73 + CN_LINE0) == MDirty(), "Back's line");
    // written and read back the same (only the sections that changed)
    if (memcmp(&s_was, q, sizeof s_was)) {
        const DtTable keep = g_dtT;
        g_clock += 600;
        WtFlush(0);
        for (l = 0; l < WT_LISTS; ++l) {
            unsigned k[WT_N_MAX];
            CHECK(!g_wtDirty[l], "[%s] still waits", kWtSect[l]);
            memcpy(k, g_wtS[l], sizeof k);
            WtReadList(l, 0);
            CHECK(!memcmp(k, g_wtS[l], sizeof(unsigned) * WtListN(l)), "[%s] reads back another list", kWtSect[l]);
        }
        CHECK(!g_dtT.dirty, "the drop table still waits");
        DtReadLocked(0);
        CHECK(DtSameData(&keep, &g_dtT), "the drop table reads back another");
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
static int Enter(int arg) { const int c = g_clicks; g_clock += 300, g_enter = 1, CnRowInput(arg), g_enter = 0; return g_clicks > c; }
static void Warned(const char *t)  // what every row says
{
    int i;
    for (i = 0; i < CNR_N; ++i) if (CnArgPage(i) == m_lp) CHECK(!strcmp(Line(i), t), "row %d says \"%s\", not \"%s\"", i, g_cnTxtLine + 2, t);
    CHECK(CnBackDesc() == MSG_V73 + CN_LINE0 && !strcmp((char *)g_cnTxtLine + 2, t), "Back says \"%s\"", g_cnTxtLine + 2);
}
static void Leave(void)  // v4.0.0 HUNDRED: Back, Esc, a page key: the first try stays and warns while something is not applied
{
    if (g_cnOpen.lp >= 0) {
        const int b = g_buzz, lost = MDirty();
        CHECK(lost == CnDirty(), "not applied: %d, the model says %d", CnDirty(), lost);
        CHECK(CnLeaveHold() == lost && g_buzz - b == lost, lost ? "left without a warning" : "warned with nothing to lose");
        if (lost) {
            ++g_asked;
            Warned(OLW_CHP_LEAVE);
            if (Rnd(3) == 0) {  // the cursor goes to another row and back: asked anew
                ++g_hostRow, Line(CNR_DCHANCE), --g_hostRow;
                CHECK(strcmp(Line(CNR_DCHANCE), OLW_CHP_LEAVE), "still armed on another row");
                CHECK(CnLeaveHold() == 1, "left without a second warning");
            }
            CHECK(!memcmp(m_w, g_cnD.w, sizeof m_w) && DtSameData(&m_t, &g_cnD.t), "the warning changed the page");
            CHECK(!CnLeaveHold() && CnDirty(), "the second try stays");
        }
    }
    CnFrame(LP_CHANCES);
    CHECK(!CnDirty() && g_cnOpen.lp == -1 && !g_cnUndone, "the page was left, its numbers are still there");
}
static void Open(int lp) { Leave(), g_lpage = lp, CnFrame(lp), MPage(lp); }
static void Sync(void) { m_t = g_cnD.t, memcpy(m_w, g_cnD.w, sizeof m_w); }

static void Walk(unsigned seed, int presses)
{
    static const int kRows[3][7] = { { CNR_DITEM, CNR_DRARITY, CNR_DENEMY, CNR_DCHANCE, CNR_DRESETI, CNR_DRESETP, CNR_DAPPLY }, { CNR_WITEM, CNR_WRARITY, CNR_WCHANCE, CNR_WRESETI, CNR_WRESETP, CNR_WCHANCE, CNR_WAPPLY },
                                     { CNR_EENEMY, CNR_ECHANCE, CNR_ERESETP, CNR_ECHANCE, CNR_ECHANCE, CNR_EENEMY, CNR_EAPPLY } };
    static const int kLp[3] = { LP_DROPS, LP_ITEMSP, LP_ENEMYSP };
    static Store a, b;
    int pg, n, i, writes;
    g_cnEnemy = seed % 22, g_cnItem = seed * 7 % DT_CELLS, g_cnWItem = seed * 5 % WT_N_ITEMS, g_cnEs = seed % WT_N_ENEMIES;
    g_rnd = seed * 11400714819323198485ull + 5;
    memset(g_ini, 0, sizeof g_ini);
    if (seed % 3 == 1) TestPutSect("DropTable", "Hummer=21.25, 3, 0.6, 0.1, 0.05\0", ""), TestPutSect("RandomizerItems", "Drink=18.6\0", "");  // a file of before v3.119.0
    for (i = 0; i < WT_LISTS; ++i) WtReadList(i, 1);
    DtReadIni();
    CHECK(seed % 3 == 1 ? DtAllDefault(&g_dtT) && !memcmp(g_wtS[WT_ITEMS], kWtBaseItems, sizeof kWtBaseItems) : DtIsShipped(&g_dtT) && !memcmp(g_wtS[WT_ITEMS], kWtDefItems, sizeof kWtDefItems), "seed %u: the first numbers", seed);
    g_maskI = g_maskS = WT_ALL(WT_N_ITEMS), g_maskE = WT_ALL(WT_N_ENEMIES);
    if (seed % 4 == 1) g_maskI &= ~WT_HERS_MASK, g_maskS &= ~WT_HERS_MASK;
    if (seed % 4 >= 2) for (i = 0; i < 6; ++i) g_maskI &= ~WT_BIT(Rnd(WT_N_ITEMS)), g_maskS &= ~WT_BIT(Rnd(WT_N_ITEMS)), g_maskE &= ~WT_BIT(Rnd(WT_N_ENEMIES));
    memset(g_wtCache, 0, sizeof g_wtCache);
    g_gp[GP_DROP] = seed % 5 == 4 ? 1 + (int)Rnd(DROP_LEVELS - 1) : DROP_NORMAL;
    if (seed % 7 == 6) for (i = 0; i < 8; ++i) DtEditCell(Rnd(DT_ROWS), Rnd(DT_CELLS), Rnd(9000));  // hand-set chances
    WtSnapshot();
    CnLeave(), g_cnUndone = 0;
    // nothing pressed: the pages are opened and every item and enemy is looked at; the stores and the file stay as they are
    Take(&a), g_clock += 1000, WtFlush(1), writes = g_iniWrites;
    for (pg = 0; pg < 3; ++pg) {
        sprintf(g_where, "seed %u, page %d, no press", seed, pg);
        Open(kLp[pg]);
        for (i = 0; i < 40; ++i) Press(pg == 0 ? (i & 1 ? CNR_DENEMY : CNR_DITEM) : pg == 1 ? CNR_WITEM : CNR_EENEMY, 1), Everywhere(&a, kLp[pg]);
    }
    Take(&b);
    sprintf(g_where, "seed %u, no press", seed);
    CHECK(!memcmp(&a, &b, sizeof a) && writes == g_iniWrites, "looking at the pages changed something");
    for (n = 0; n < presses; ++n) {
        int arg, dir = Rnd(2) ? 1 : -1, moved, r;
        if (n % 60 == 0) pg = (int)Rnd(3), Open(kLp[pg]);  // (what was not applied is thrown away)
        r = (int)Rnd(100);
        arg = r < 55 ? kRows[pg][pg == 0 ? 3 : pg == 1 ? 2 : 1] : r < 60 ? kRows[pg][6] : kRows[pg][Rnd(6)];
        if ((n / 12) % 3) dir = (n / 36) & 1 ? 1 : -1;  // runs in one direction reach the ends
        if (CnArgKind(arg) == CNK_ACTION && arg < CNR_DAPPLY && Rnd(6)) continue;
        if (arg == CNR_WAPPLY || arg == CNR_EAPPLY) {  // most of the time the player fills the page up first: one entry up to its end
            const int c = arg == CNR_WAPPLY ? CNR_WCHANCE : CNR_ECHANCE, n0 = pg == 1 ? WT_N_ITEMS : WT_N_ENEMIES;
            if (Rnd(4)) {
                int j = (int)Rnd(n0), k;
                for (k = 0; k < n0 && !((pg == 1 ? g_maskI : g_maskE) >> j & 1u); ++k) j = (j + 1) % n0;
                *(pg == 1 ? &g_cnWItem : &g_cnEs) = j;
                sprintf(g_where, "seed %u press %d, filling up with entry %d", seed, n, j);
                while (!CnRowGrey(c)) {
                    moved = Press(c, 1), ListModel(j, 1, moved), Sync();
                    if (!moved) break;
                }
                CHECK(CnRowGrey(c) || MSum(m_w) == 10000, "filled up, and it is %d", MSum(m_w));
            }
        }
        if (pg == 0 && Rnd(400) == 0) g_gp[GP_DROP] = (int)Rnd(DROP_LEVELS), CnFrame(LP_DROPS);  // another Drop Rate: the page keeps its copy
        sprintf(g_where, "seed %u press %d row %d %+d (%s / %s / %s / %s, x%g)", seed, n, arg, dir, kCnItemName[g_cnItem], g_cnEnemy ? kCnEnemyName[g_cnEnemy - 1] : "all", kCnItemName[g_cnWItem],
                kCnEnemyName[g_cnEs], CnDropMult());
        Take(&a), writes = g_iniWrites;
        if (arg >= CNR_DAPPLY) {
            const int grey = CnRowGrey(arg), ok = Enter(arg);
            Take(&b);
            CHECK(ok == !grey, "Apply: %s", ok ? "clicked while grey" : "buzzed");
            if (ok) {
                ApplyModel(&a, &b), MPage(kLp[pg]);
                CHECK(!strcmp(Line(arg), OLW_CHP_APPLIED) && CnRowGrey(arg), "after Apply: \"%s\"", g_cnTxtLine + 2);
                Take(&a);
                CHECK(!Enter(arg), "Apply twice"), Take(&b);
                CHECK(!memcmp(&a, &b, sizeof a), "a second Apply changed something");
            } else {
                CHECK(!memcmp(&a, &b, sizeof a), "a grey Apply did something");
            }
        } else if (arg == CNR_DRESETP || arg == CNR_WRESETP || arg == CNR_ERESETP) {
            Enter(arg), Take(&b);
            CHECK(!memcmp(&a, &b, sizeof a), "Reset This Page did not ask");
            if (Rnd(2)) {  // too late: it asks again
                CnFrame(kLp[pg]), g_clock += 6100, Enter(arg), Take(&b);
                CHECK(!memcmp(&a, &b, sizeof a), "a late Enter reset the page");
            }
            g_clock += 200;  // (the draw notes the cursor's row every frame; the harness only here)
            g_cursorArg = arg, CnFrame(kLp[pg]);
            g_clock -= 284, Enter(arg);  // the next frame
            g_cursorArg = -1;
            Take(&b);
            if (arg == CNR_ERESETP) CHECK(!memcmp(b.rawE, kWtDefEnemies, sizeof kWtDefEnemies) && DtSameData(&a.t, &b.t), "Enemy Spawns is not at its defaults");
            else if (arg == CNR_WRESETP) {
                CHECK(!memcmp(b.rawI, kWtDefItems, sizeof kWtDefItems), "World Items is not at its defaults");
                for (i = 0; i < DT_CELLS; ++i) CHECK(b.t.rar[i] == DtDefRar(i), "a class is not back");
            } else CHECK(DtIsShipped(&b.t) && !memcmp(b.rawS, kWtDefSupply, sizeof kWtDefSupply), "Item Drops is not at its defaults");
            MPage(kLp[pg]);
        } else if (CnArgKind(arg) == CNK_ACTION) {  // Reset This Item: a step on the copy
            const int item = arg == CNR_WRESETI ? g_cnWItem : g_cnItem, grey = CnRowGrey(arg), ok = Enter(arg);
            Take(&b);
            CHECK(!memcmp(&a, &b, sizeof a), "Reset This Item wrote before Apply");
            CHECK(!ok || !grey, "a grey Reset This Item did something");
            if (ok) {
                CHECK(g_cnD.t.rar[item] == DtDefRar(item) && CnRowGrey(arg), "Reset This Item: not at its default");
                for (i = 0; i < DT_ROWS && arg == CNR_DRESETI; ++i) CHECK(g_cnD.t.cell[i][item] == DtDefCell(i, item), "row %d: not the default chance", i);
                Sync();
                CHECK(m_lp != LP_ITEMSP || MSum(m_w) <= 10000, "past 100 %%");
            }
        } else if (CnArgKind(arg) == CNK_VALUE && !CnRowGrey(arg) && Rnd(25) == 0) {  // a held key: many steps, only what always holds
            int f;
            g_press = dir;
            for (f = 0; f < 150; ++f) g_held = dir, g_clock += 16, CnRowInput(arg), g_press = 0;
            g_held = 0, g_clock += 300, CnRowInput(arg);
            Take(&b);
            CHECK(!memcmp(&a, &b, sizeof a), "a held key wrote before Apply");
            if (arg == CNR_DCHANCE && g_cnEnemy) m_one[g_cnItem] = 1;
            Sync();
            CHECK(m_lp == LP_DROPS || MSum(m_w) <= 10000, "past 100 %%");
        } else {
            const int grey = CnArgKind(arg) == CNK_VALUE && CnRowGrey(arg), wasD = g_cnItem, wasW = g_cnWItem;
            moved = Press(arg, dir);
            Take(&b);
            CHECK(!memcmp(&a, &b, sizeof a), "a press wrote before Apply");
            if (grey) CHECK(!moved, "a grey Chance moved");
            else if (arg == CNR_DCHANCE) DropModel(dir, moved);
            else if (arg == CNR_WCHANCE) ListModel(g_cnWItem, dir, moved);
            else if (arg == CNR_ECHANCE) ListModel(g_cnEs, dir, moved);
            else if (arg == CNR_DRARITY || arg == CNR_WRARITY) ClassModel(arg == CNR_DRARITY ? g_cnItem : g_cnWItem, dir, moved);
            else if (arg == CNR_DITEM) CHECK(moved && wasD != g_cnItem && wasW == g_cnWItem, "the item row");
            Sync();
        }
        if (arg < CNR_DRESETI) CHECK(writes == g_iniWrites, "the ini was written before Apply");
        Everywhere(&b, kLp[pg]);
    }
    Take(&a), Leave(), g_clock += 1000, WtFlush(0), Take(&b);
    CHECK(!memcmp(&a, &b, sizeof a) && !CnDirty(), "leaving the page changed the stores");
}
#define SAYS(arg, t) CHECK(!strcmp(Line(arg), t), "\"%s\", not \"%s\"", g_cnTxtLine + 2, t)
#define SHOWS(arg, t) CHECK(!strcmp(Shown(arg), t), "\"%s\", not \"%s\"", Shown(arg), t)
static void Fixed(void)  // a new install, step by step, with the words
{
    static Store a, b;
    int i;
    Walk(1002, 0);  // (1002 % 3 == 0: no section in the file)
    g_gp[GP_DROP] = DROP_NORMAL, g_maskI = g_maskS = WT_ALL(WT_N_HENRY), g_maskE = WT_ALL(WT_N_ENEMIES);
    memset(g_wtCache, 0, sizeof g_wtCache);
    strcpy(g_where, "fixed, Enemy Spawns");
    CnLeave(), g_cnUndone = 0, Open(LP_ENEMYSP), Take(&a);
    g_cnEs = 0;  // Hummer
    SHOWS(CNR_ECHANCE, "3.15 %");
    SAYS(CNR_ECHANCE, "Total 100.00 %. Lower one to raise another.");
    CHECK(!Press(CNR_ECHANCE, 1), "100 %% and it went up");
    SHOWS(CNR_ECHANCE, "3.15 %");
    SAYS(CNR_ECHANCE, OLW_CHP_FULL);
    CHECK(CnRowGrey(CNR_EAPPLY) && !Enter(CNR_EAPPLY), "Apply without a change");
    CHECK(Press(CNR_ECHANCE, -1) && Press(CNR_ECHANCE, -1), "down");
    SHOWS(CNR_ECHANCE, "2.50 %");
    SAYS(CNR_ECHANCE, "Total 99.35 %: Apply needs 100 %.");
    SAYS(CNR_EAPPLY, "Total 99.35 %: Apply needs 100 %.");
    CHECK(CnRowGrey(CNR_EAPPLY) && !Enter(CNR_EAPPLY), "Apply at 99.35 %%");
    g_cnEs = 1;  // Sniffer Dog
    CHECK(Press(CNR_ECHANCE, 1), "up into the room");
    SHOWS(CNR_ECHANCE, "10.00 %");
    CHECK(Press(CNR_ECHANCE, 1) && Press(CNR_ECHANCE, 1) && !Press(CNR_ECHANCE, 1), "past 100 %%");  // (10.50 fits, the next step ends at 100 %)
    SHOWS(CNR_ECHANCE, "10.57 %");
    SAYS(CNR_ECHANCE, OLW_CHP_FULL);
    SAYS(CNR_EAPPLY, "Uses these numbers. Back throws them away.");
    CHECK(!CnRowGrey(CNR_EAPPLY), "Apply at 100 %%");
    CnBackDesc();
    CHECK(!strcmp((char *)g_cnTxtLine + 2, OLW_CHP_BACK_UNDO), "%s", g_cnTxtLine + 2);
    Take(&b);
    CHECK(!memcmp(&a, &b, sizeof a), "something was written before Apply");
    Sync(), Open(LP_ENEMYSP);  // left without Apply, at the second try
    SHOWS(CNR_ECHANCE, "9.92 %");
    g_cnEs = 0, Press(CNR_ECHANCE, -1), Press(CNR_ECHANCE, -1), g_cnEs = 1, Press(CNR_ECHANCE, 1), Press(CNR_ECHANCE, 1), Press(CNR_ECHANCE, 1);  // 2.50, 10.57
    CHECK(Enter(CNR_EAPPLY), "Apply");
    SAYS(CNR_EAPPLY, "Applied.");
    Take(&b);
    CHECK(b.rawE[0] == 250 && b.rawE[1] == 1057 && !memcmp(b.rawE + 2, a.rawE + 2, 19 * sizeof(unsigned)), "%u %u %u %u", b.rawE[0], b.rawE[1], b.rawE[2], b.rawE[3]);
    strcpy(g_where, "fixed, the settings change from outside");
    MPage(LP_ENEMYSP), Press(CNR_ECHANCE, -1);
    CHECK(CnDirty(), "no change"), WtEditList(WT_ENEMIES, WtDefaults(WT_ENEMIES)), CnFrame(LP_ENEMYSP);
    CHECK(!CnDirty(), "the page kept its numbers");
    Warned(OLW_CHP_UNDONE), g_clock += 6100, CHECK(strcmp(Line(CNR_ECHANCE), OLW_CHP_UNDONE), "said for ever");
    Press(CNR_ECHANCE, -1), CnLeave(), CHECK(!CnDirty() && g_cnUndone == 1, "Options closed: nothing to say");
    g_clock += 60000, CnFrame(LP_ENEMYSP), m_lp = LP_ENEMYSP, Warned(OLW_CHP_UNDONE), g_clock += 6100, Line(CNR_ECHANCE);
    WtEditList(WT_ENEMIES, b.rawE), CnFrame(LP_ENEMYSP), MPage(LP_ENEMYSP);
    strcpy(g_where, "fixed, Item Drops");
    Open(LP_DROPS);
    g_cnItem = 2, g_cnEnemy = 6;  // Medical Kit, Gum Head
    CnFrame(LP_DROPS), g_clock += 300, CnFrame(LP_DROPS);
    SHOWS(CNR_DCHANCE, "3.78 %");
    SAYS(CNR_DCHANCE, "Total 42.05 %: the other kills leave nothing.");
    CHECK(!strcmp(g_chpStubIn.odds, "1 in 26 kills") && !strcmp(g_chpStubIn.head, "WHAT GUM HEAD LEAVES"), "%s / %s", g_chpStubIn.odds, g_chpStubIn.head);
    for (i = 0; i < 13; ++i) Press(CNR_DCHANCE, 1);
    SHOWS(CNR_DCHANCE, "10.00 % *");
    SAYS(CNR_DCHANCE, "Total 48.28 %. Not applied yet: Apply uses it.");
    CnFrame(LP_DROPS);
    CHECK(!strcmp(g_chpStubIn.odds, "1 in 10 kills"), "%s", g_chpStubIn.odds);
    for (i = 0; i < 200; ++i) if (!Press(CNR_DCHANCE, 1)) break;
    SHOWS(CNR_DCHANCE, "61.50 % *");
    SAYS(CNR_DCHANCE, OLW_CHP_OVER);
    for (i = 0; i < 200; ++i) if (!strcmp(Shown(CNR_DCHANCE), "3.78 %") || !Press(CNR_DCHANCE, -1)) break;
    CHECK(!CnDirty(), "back at its start: %s", Shown(CNR_DCHANCE));
    g_gp[GP_DROP] = 4, g_cnEnemy = 0, CnFrame(LP_DROPS);  // Abundant: the named ghosts are nearly full
    CHECK(Press(CNR_DCHANCE, 1) && !Press(CNR_DCHANCE, 1), "past 100 %% on an enemy: %s", Shown(CNR_DCHANCE));
    SAYS(CNR_DCHANCE, "Cynthia would pass 100 %: lower another item.");
    g_gp[GP_DROP] = 0, CnFrame(LP_DROPS);
    CHECK(CnRowGrey(CNR_DCHANCE) && !CnRowGrey(CNR_DRARITY), "Drop Rate Off");
    g_gp[GP_DROP] = 1, g_cnEnemy = 6, CnFrame(LP_DROPS);
    for (i = 0; i < 80; ++i) Press(CNR_DCHANCE, 1);
    SAYS(CNR_DCHANCE, "25 % is the most at Drop Rate x0.25.");
    CHECK(Enter(CNR_DRESETI) && !CnDirty(), "Reset This Item");
    g_gp[GP_DROP] = DROP_NORMAL;
    strcpy(g_where, "fixed, World Items");
    Sync(), Open(LP_ITEMSP), Take(&a);
    g_cnWItem = 10;  // Knife, a weapon: six classes round and back, then one class and Apply
    for (i = 0; i < 6; ++i) Press(CNR_WRARITY, 1);
    CHECK(!CnDirty(), "round through the classes and back: something is left");
    Press(CNR_WRARITY, 1), Press(CNR_WRARITY, 1);
    CHECK(Enter(CNR_WAPPLY), "Apply a class"), Take(&b);
    CHECK(b.t.rar[10] == WTD_RARE && b.t.cell[0][10] == -1 && b.t.cell[0][9] == DtDefCell(0, 9) && !memcmp(b.rawI, a.rawI, sizeof a.rawI), "class %d, world %u -> %u", b.t.rar[10], a.rawI[10], b.rawI[10]);
    printf("  Knife made Rare: world %u -> %u\n", a.rawI[10], b.rawI[10]);
    g_cnWItem = 0;
    for (i = 0; i < 100; ++i) Press(CNR_WCHANCE, -1);
    SHOWS(CNR_WCHANCE, "0.00 %");
    CHECK(CnRowGrey(CNR_WAPPLY) && !Enter(CNR_WAPPLY), "Apply with a gap");
    for (g_cnWItem = 1, i = 0; i < 100; ++i) Press(CNR_WCHANCE, 1);
    SAYS(CNR_WCHANCE, OLW_CHP_FULL);
    CHECK(Enter(CNR_WAPPLY) && (Take(&b), b.rawI[0] == 0 && b.rawI[1] == a.rawI[0] + a.rawI[1]), "Drink at 0");
    WtDiscard();  // "No" at the exit
    Take(&b);
    CHECK(!memcmp(b.rawI, g_wtSnap[WT_ITEMS], sizeof(unsigned) * WT_N_ITEMS) && !memcmp(b.rawE, g_wtSnap[WT_ENEMIES], sizeof(unsigned) * WT_N_ENEMIES) && DtSameData(&b.t, &g_dtSnap), "\"No\" did not put everything back");
}
// v4.0.0 HUNDRED (the user: "Verify all items/enemies in all Chances submenus follow our rules"): every one of them by itself
static void One(int pg, int i, int enemy, int full)  // down to 0, up to its end, each step checked; the page is left as it was found
{
    static const int kA[3] = { CNR_DCHANCE, CNR_WCHANCE, CNR_ECHANCE };
    static Store a;
    const int arg = kA[pg];
    int dir, k, moved;
    if (pg == 0) g_cnItem = i, g_cnEnemy = enemy;
    else *(pg == 1 ? &g_cnWItem : &g_cnEs) = i;
    Take(&a);
    for (dir = -1; dir <= 1; dir += 2) {
        for (k = 0; k < 260; ++k) {
            moved = Press(arg, dir);
            if (pg == 0) DropModel(dir, moved);
            else ListModel(i, dir, moved);
            Sync();
            if (full || k < 3 || !moved) Everywhere(&a, m_lp);
            if (!moved) break;
        }
        CHECK(k < 260, "no end");
        if (dir < 0) CHECK(!strncmp(Shown(arg), "0.00 %", 6), "its lowest is %s", Shown(arg));
        else if (pg) CHECK(MSum(m_w) == 10000 && !CnDirty(), "up again, and the page has %d (the numbers it had: %d)", MSum(m_w), !CnDirty());
    }
}
static void Every(int rate)  // the lists with rate 1, Item Drops at this Drop Rate
{
    static Store a, b;
    int hers, lp, i, j, e, r, k, looked = 0;
    for (hers = 0; hers < 2; ++hers) {
        memset(g_ini, 0, sizeof g_ini);
        for (i = 0; i < WT_LISTS; ++i) WtReadList(i, 1);
        DtReadIni();
        g_maskI = g_maskS = hers ? WT_ALL(WT_N_ITEMS) : WT_ALL(WT_N_HENRY), g_maskE = WT_ALL(WT_N_ENEMIES), g_gp[GP_DROP] = DROP_NORMAL;
        memset(g_wtCache, 0, sizeof g_wtCache), WtSnapshot();
        for (lp = 1; rate == 1 && lp < 3; ++lp) {
            const int n = lp == 2 ? WT_N_ENEMIES : hers ? WT_N_ITEMS : WT_N_HENRY, arg = lp == 1 ? CNR_WCHANCE : CNR_ECHANCE;
            int *const at = lp == 1 ? &g_cnWItem : &g_cnEs;
            for (i = 0; i < n; ++i) {
                sprintf(g_where, "every: page %d, entry %d (%s), hers %d", lp, i, lp == 1 ? kCnItemName[i] : kCnEnemyName[i], hers);
                Open(lp == 1 ? LP_ITEMSP : LP_ENEMYSP);
                One(lp, i, 0, 1), ++looked;
                // half of it goes to another one, whatever it is: Apply, the same page, the file and back
                for (*at = i, k = 0; k < 400 && m_w[i] > m_w0[i] / 2; ++k) ListModel(i, -1, Press(arg, -1)), Sync();
                if (!m_w0[i]) continue;
                for (j = (i + 1 + i % 5) % n, *at = j, k = 0; k < 260; ++k) {
                    const int moved = Press(arg, 1);
                    ListModel(j, 1, moved), Sync();
                    if (!moved) break;
                }
                Take(&a), CHECK(Enter(lp == 1 ? CNR_WAPPLY : CNR_EAPPLY), "Apply at %d", MSum(m_w)), Take(&b);
                ApplyModel(&a, &b), MPage(m_lp), Everywhere(&b, m_lp);
            }
        }
        for (r = rate; r == rate; ++r)
            for (g_gp[GP_DROP] = r, e = 0; e < 22; ++e)
                for (i = 0; i < (hers ? DT_CELLS : WT_N_HENRY); ++i) {
                    if (e == 10) continue;  // (the one that never dies: a grey row)
                    sprintf(g_where, "every: Item Drops, x%g, enemy %d, %s, hers %d", CnDropMult(), e, kCnItemName[i], hers);
                    Open(LP_DROPS), One(0, i, e, 0), ++looked;
                }
    }
    Leave();
    printf("every item and enemy: %d walked\n", looked);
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
            CHECK((n < 2) == DtIsShipped(&g_dtT), "the drop table is %s", n < 2 ? "not the new defaults" : "the new defaults");  // v3.119.0 PRE: two of the files name no drop
            for (pass = 0; pass < 2; ++pass) {
                const char *p = line + 5;
                SmSums(o);
                for (i = 0; i < SM_N; ++i, p += 17) CHECK(sscanf(p, "%llx", &w) == 1 && (w == o[i] || (n < 2 && i < 12 + !n)), "checksum %d differs (%s)", i, pass ? "after a look at the pages" : "as loaded");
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
// Without a third number the work is done by four processes of this program side by side (part 0 .. 3: a Drop Rate of Every and every fourth seed).
int main(int argc, char **argv)
{
    const int seeds = argc > 1 ? atoi(argv[1]) : 200, presses = argc > 2 ? atoi(argv[2]) : 10000;
    const int part = argc > 4 ? atoi(argv[4]) : -1;
    int i = 0, n = 0;
    InitializeCriticalSection(&g_cs);
    if (argc <= 3) {
        intptr_t h[4];
        char p[4][16], a[16], b[16];
        sprintf(a, "%d", seeds), sprintf(b, "%d", presses);
        for (i = 0; i < 4; ++i) sprintf(p[i], "%d", i), h[i] = _spawnl(_P_NOWAIT, argv[0], "chpwalk_test", a, b, "part", p[i], NULL);
        for (i = 0; i < 4; ++i) {
            int rc = 1;
            if (h[i] == -1 || _cwait(&rc, h[i], 0) == -1 || rc) printf("FAIL part %d (%d)\n", i, rc), ++n;
        }
        printf("chpwalk: %d seeds x %d presses, 4 parts, %d failed\n", seeds, presses, n);
        return n != 0;
    }
    if (part <= 0) Fixed(), AsV3105();
    if (part >= 0) Every(part + 1);
    if (part < 0) Walk((unsigned)atoi(argv[3]), presses), n = 1;  // one seed alone
    else for (i = part; i < seeds && g_fail < 25; i += 4) Walk((unsigned)i, presses), ++n;
    if (part >= 0 && seeds >= 50) CHECK(g_applied > 50 && g_not100 > 500 && g_asked > 50 && g_ends > 50 && g_over > 125 && g_ups > 125, "too little happened");
    printf("part %d: %d Apply; %d looks at a page that is not 100 %%; %d warnings on leaving; %d steps up, %d ended at 100 %%, %d refused there\n", part, g_applied, g_not100, g_asked, g_ups, g_ends, g_over);
    printf("part %d: %d seeds x %d presses, %ld checks, %d failed (%d ini writes)\n", part, n, presses, g_checks, g_fail, g_iniWrites);
    return g_fail != 0;
}
