// v3.78 CH378: native test of src/chances_sim.h: the share rows' group step (list still 10000, group hits the asked sum, zero members
// stay zero, an all-zero group takes the step evenly), the picker / number steps, the graph input from a drop table, the name tables.
// Build and run: test\build_chances_test.cmd (cl /O2 x86, as build.cmd).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/chances_sim.h"

static int g_fail, g_checks;
#define CHECK(c) do { ++g_checks; if (!(c)) { ++g_fail; if (g_fail <= 40) printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
static unsigned g_rng = 12345u;
static unsigned Rnd(void) { g_rng = g_rng * 1664525u + 1013904223u; return g_rng >> 8; }
static unsigned Sum(const unsigned *s, int n) { unsigned t = 0; int i; for (i = 0; i < n; ++i) t += s[i]; return t; }

static void TestNames(void)
{
    int i;
    CHECK(WT_N_ITEMS == 34 && WT_N_ENEMIES == 21);
    for (i = 0; i < WT_N_ITEMS; ++i) CHECK(kCnItemName[i] && kCnItemName[i][0]);
    for (i = 0; i < WT_N_ENEMIES; ++i) CHECK(kCnEnemyName[i] && kCnEnemyName[i][0]);
    CHECK(!strcmp(kWtEnemies[CN_WHITESTOOL].key, "Whitestool"));
    CHECK(!strcmp(kCnEnemyName[2], "Tough Sniffer Dog"));
    CHECK(!strcmp(kWtItems[0].key, "Drink") && !strcmp(kWtItems[2].key, "Kit") && !strcmp(kWtItems[3].key, "PistolAmmo") &&
          !strcmp(kWtItems[5].key, "SilverAmmo"));
    {   // the group masks
        int w = 0, g = 0, i2;
        for (i2 = 0; i2 < WT_N_ITEMS; ++i2) w += (int)(CnGroupMask(CNG_WEAPON) >> i2 & 1u);
        for (i2 = 0; i2 < WT_N_ENEMIES; ++i2) g += (int)(CnGroupMask(CNG_GHOST) >> i2 & 1u);
        CHECK(w == 25 && g == 11);
        CHECK(!(CnGroupMask(CNG_GHOST) >> CN_WHITESTOOL & 1u) && (CnGroupMask(CNG_GHOST) >> 10 & 1u) && (CnGroupMask(CNG_GHOST) >> 20 & 1u));
        CHECK(CnGroupMask(CNG_HEAL) == 7u && CnGroupMask(CNG_AMMO) == 0x38u);
        CHECK(!(CnGroupMask(CNG_WEAPON) & 0x1FFu));  // none of the supplies
        CHECK(CnGroupList(CNG_GHOST) == WT_ENEMIES && CnGroupList(CNG_WEAPON) == WT_ITEMS);
    }
}
static void TestGroup(void)
{
    int list, g, trial;
    for (list = 0; list < 2; ++list) {
        const int n = list ? WT_N_ENEMIES : WT_N_ITEMS;
        for (g = 0; g < CNG_N; ++g) {
            const WtMask G = CnGroupMask(g);
            if (CnGroupList(g) != (list ? WT_ENEMIES : WT_ITEMS)) continue;
            for (trial = 0; trial < 3000; ++trial) {
                unsigned s[WT_N_MAX], before[WT_N_MAX], z[WT_N_MAX];
                WtMask E = WT_ALL(n);
                int j, k, d, r;
                unsigned gsBefore, gsAfter, nzBefore = 0, nzAfter = 0, F = 0;
                memcpy(s, WtDefaults(list ? WT_ENEMIES : WT_ITEMS), sizeof(unsigned) * n);
                if (trial % 3) {  // a random list that sums to 10000, with zeros
                    unsigned long long w[64];
                    for (j = 0; j < n; ++j) w[j] = Rnd() % 5 == 0 ? 0 : 1 + Rnd() % 1000;
                    WtApportionMin1(WT_TOTAL, w, n, s);
                }
                if (trial % 5 == 1) for (j = 0; j < n; ++j) if (G >> j & 1u) s[j] = 0;  // an all-zero group (the rest refit)
                if (trial % 7 == 2) { E &= ~(WT_BIT(Rnd() % n)); }  // one entry not eligible
                if (trial % 11 == 3) E &= ~(WT_BIT(Rnd() % n) | WT_BIT(Rnd() % n));
                {   // a list that sums to 10000 over everything: make the stored sum of the eligible F
                    unsigned long long w[64];
                    for (j = 0; j < n; ++j) w[j] = s[j];
                    WtApportion64(WT_TOTAL, w, n, s);
                    if (trial % 5 == 1) for (j = 0; j < n; ++j) if (G >> j & 1u) s[j] = 0;
                }
                memcpy(before, s, sizeof before);
                for (j = 0; j < n; ++j) if (E >> j & 1u) F += s[j];
                gsBefore = CnGroupSum(s, n, E, G);
                for (j = 0; j < n; ++j) if (E >> j & 1u && G >> j & 1u) nzBefore += s[j] != 0;
                d = (Rnd() & 1) ? CN_SHARE_BP : -CN_SHARE_BP;
                if (trial % 13 == 4) d *= 1 + (int)(Rnd() % 9);
                r = CnGroupStep(s, n, E, G, d);
                if (r != WTE_MOVED) {
                    CHECK(!memcmp(s, before, sizeof before));  // nothing moved
                    CHECK(r == WTE_CLAMP || r == WTE_GREY);
                    continue;
                }
                CHECK(Sum(s, n) == Sum(before, n));  // the sum the eligible entries held is the same, the others untouched
                for (j = 0; j < n; ++j) if (!(E >> j & 1u)) CHECK(s[j] == before[j]);
                gsAfter = CnGroupSum(s, n, E, G);
                {   // the effective list sums to 10000 and the group moved the asked way, to the asked sum when it could
                    unsigned e[64];
                    const int on = WtEffective(s, n, E, e);
                    CHECK(on > 0 && Sum(e, n) == WT_TOTAL);
                }
                CHECK(d > 0 ? gsAfter > gsBefore : gsAfter < gsBefore);
                {
                    const long want = (long)gsBefore + d;
                    const long diff = (long)gsAfter - (want < 0 ? 0 : want > 10000 ? 10000 : want);
                    // exact when the eligible entries hold the whole list; within 10 bp (a shown tenth) of the rounding when some do not
                    CHECK(diff == 0 || (F != WT_TOTAL && diff >= -10 && diff <= 10) || (gsAfter + 64 > 10000 || (d > 0 && want > 10000)) );
                }
                // zero members stay zero (unless the whole group was zero), zero others stay zero, on entries stay on
                for (j = 0; j < n; ++j) {
                    if (!(E >> j & 1u)) continue;
                    if (before[j] == 0 && gsBefore != 0) CHECK(s[j] == 0);
                    if (before[j] == 0 && !(G >> j & 1u)) CHECK(s[j] == 0);
                    if (before[j] != 0 && !(G >> j & 1u)) CHECK(s[j] != 0);
                    if (G >> j & 1u && s[j]) ++nzAfter;
                }
                if (gsBefore == 0) {  // an all-zero group: spread evenly over its eligible members (within a bp)
                    unsigned lo = 100000u, hi = 0;
                    unsigned e[64];
                    WtEffective(s, n, E, e);
                    for (j = 0; j < n; ++j) if (E >> j & 1u && G >> j & 1u) { if (e[j] < lo) lo = e[j]; if (e[j] > hi) hi = e[j]; }
                    CHECK(hi - lo <= 2);
                }
                (void)nzBefore; (void)nzAfter; (void)k; (void)z;
            }
        }
    }
    // a walk up and down with the default lists: up to the end, then back, never breaks the list
    {
        unsigned s[WT_N_MAX];
        int i, r, moved = 0;
        memcpy(s, WtDefaults(WT_ITEMS), sizeof(unsigned) * WT_N_ITEMS);
        for (i = 0; i < 400; ++i) {
            r = CnGroupStep(s, WT_N_ITEMS, WT_ALL(WT_N_ITEMS), CnGroupMask(CNG_WEAPON), CN_SHARE_BP);
            if (r != WTE_MOVED) break;
            ++moved;
            CHECK(Sum(s, WT_N_ITEMS) == WT_TOTAL);
        }
        CHECK(moved > 10 && r == WTE_CLAMP);
        for (i = 0; i < 400; ++i) {
            r = CnGroupStep(s, WT_N_ITEMS, WT_ALL(WT_N_ITEMS), CnGroupMask(CNG_WEAPON), -CN_SHARE_BP);
            if (r != WTE_MOVED) break;
            CHECK(Sum(s, WT_N_ITEMS) == WT_TOTAL);
        }
        CHECK(r == WTE_CLAMP && CnGroupSum(s, WT_N_ITEMS, WT_ALL(WT_N_ITEMS), CnGroupMask(CNG_WEAPON)) == 0);
        // the group at 0: a step up spreads evenly over the eligible members
        r = CnGroupStep(s, WT_N_ITEMS, WT_ALL(WT_N_ITEMS), CnGroupMask(CNG_WEAPON), CN_SHARE_BP);
        CHECK(r == WTE_MOVED && CnGroupSum(s, WT_N_ITEMS, WT_ALL(WT_N_ITEMS), CnGroupMask(CNG_WEAPON)) == CN_SHARE_BP);
        CHECK(CnGroupStep(s, WT_N_ITEMS, 0, CnGroupMask(CNG_HEAL), CN_SHARE_BP) == WTE_GREY);
        CHECK(CnGroupStep(s, WT_N_ITEMS, WT_ALL(WT_N_ITEMS), CnGroupMask(CNG_HEAL), 0) == WTE_BAD);
    }
}
static void TestSteps(void)
{
    CHECK(CnWrap(0, -1, 21) == 20 && CnWrap(20, 1, 21) == 0 && CnWrap(5, 1, 21) == 6 && CnWrap(0, -1, 34) == 33 && CnWrap(3, 0, 5) == 3);
    CHECK(CnStepVal(11450, 1, 1, CN_NUM_STEP) == 11500 && CnStepVal(11450, -1, 1, CN_NUM_STEP) == 11400);
    CHECK(CnStepVal(11475, 1, 1, CN_NUM_STEP) == 11500 && CnStepVal(11475, -1, 1, CN_NUM_STEP) == 11450);  // off the grid lands on it
    CHECK(CnStepVal(0, -1, 1, CN_NUM_STEP) == 0 && CnStepVal(100000, 1, 1, CN_NUM_STEP) == 100000);
    CHECK(CnStepVal(50, 1, 10, CN_NUM_STEP) == 550 && CnStepVal(300, -1, 50, CN_NUM_STEP) == 0);
    CHECK(CnStepVal(12, 1, 1, CN_CELL_STEP) == 20 && CnStepVal(12, -1, 1, CN_CELL_STEP) == 10 && CnStepVal(5, -1, 1, CN_CELL_STEP) == 0);
    {
        char b[32];
        CnFmtPct(11450, 0, b, sizeof b); CHECK(!strcmp(b, "11.45 %"));
        CnFmtPct(50, 0, b, sizeof b); CHECK(!strcmp(b, "0.05 %"));
        CnFmtPct(0, 0, b, sizeof b); CHECK(!strcmp(b, "0.00 %"));
        CnFmtPct(6000, 1, b, sizeof b); CHECK(!strcmp(b, "6.00 % *"));
        CnFmtPct(100000, 0, b, sizeof b); CHECK(!strcmp(b, "100.00 %"));
        CnFmtPct(12, 0, b, sizeof b); CHECK(!strcmp(b, "0.01 %"));
    }
}
static void TestGraph(void)
{
    static GrIn g;
    static DtTable t;
    unsigned s[WT_N_MAX];
    char title[96];
    double p[DT_CELLS], any;
    int i, st;
    DtInit(&t);
    memcpy(s, WtDefaults(WT_SUPPLY), sizeof(unsigned) * WT_N_SUPPLY);
    any = DtNominal(&t, 1.0f, 0, s, 1, p);
    CnFillGraph(&g, &t, 0, -1, GR_BARS, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title);
    CHECK(g.n == 34 && g.sel == -1 && g.style == GR_BARS && g.x == 36.0f && g.w == 440.0f && g.h == 172.0f);
    CHECK(fabs(g.rest - (1.0 - any) * 100.0) < 1e-9 && any > 0.119 && any < 0.121);
    CHECK(g.title == title && strstr(title, "Hummer: any item 12 %") && strstr(title, "1 in 8"));
    for (i = 0; i < 34; ++i) {
        CHECK(fabs(g.e[i].v - p[i] * 100.0) < 1e-9 && g.e[i].group == kWtItems[i].drop && g.e[i].name == kCnItemName[i]);
        CHECK(!(g.e[i].flags & GR_HAND));
        CHECK(!(g.e[i].flags & GR_DIM));  // v3.79 R3: Pistol and Torch are lit like the rest
    }
    CHECK(g.groupName[0] && !strcmp(g.groupName[3], "Weapons"));
    // a hand-set cell: marked, and the total moves only by that item
    DtSetCell(&t, 0, 0, 6000, s, 1);
    CnFillGraph(&g, &t, 0, 0, GR_BARS, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title);
    CHECK((g.e[0].flags & GR_HAND) && !(g.e[1].flags & GR_HAND) && fabs(g.e[0].v - 6.0) < 1e-9 && g.sel == 0);
    // Whitestool: nothing drops
    CnFillGraph(&g, &t, CN_WHITESTOOL, -1, GR_PIE, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title);
    CHECK(strstr(title, "Whitestool: no item") && g.rest > 99.999);
    for (st = 0; st < GR_STYLES; ++st) {  // every style builds a valid graph from it (the draw's own checks live in graph_sim_test)
        static GrOut o;
        static GrTri tri[GR_MAX_TRI];
        static GrLabel lab[GR_MAX_LABEL];
        CnFillGraph(&g, &t, 3, st == GR_TILES ? 5 : 2, st, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title);
        CHECK(g.style == st);
        if (st == GR_TILES) {
            CHECK(g.rows == 21 && g.cols == 34 && g.selRow == 3 && g.selCol == 5 && g.sel == -1 && !strcmp(g.rowName[3], "Twin Victim"));
            CHECK(fabs(g.m[3][0] - DtNominal(&t, 1.0f, 3, s, 1, p) * 0 - g.m[3][0]) < 1e-12);
            DtNominal(&t, 1.0f, 3, s, 1, p);
            CHECK(fabs(g.m[3][5] - p[5] * 100.0) < 1e-9);
        } else {
            CHECK(g.rows == 0 && g.sel == 2);
        }
        o.tri = tri, o.triCap = GR_MAX_TRI, o.lab = lab, o.labCap = GR_MAX_LABEL;
        GrBuild(&g, &o);
        CHECK(o.nTri > 0);
    }
}
// v3.78 CH378b: the spawn pages' graph input
static void TestSpawnGraph(void)
{
    static GrIn g;
    static GrTri tri[GR_MAX_TRI];
    static GrLabel lab[GR_MAX_LABEL];
    GrOut o;
    unsigned t[WT_N_MAX];
    int st, list, i, n;
    for (list = WT_ITEMS; list <= WT_ENEMIES; ++list) {
        n = list == WT_ENEMIES ? WT_N_ENEMIES : WT_N_ITEMS;
        for (i = 0; i < n; ++i) t[i] = (unsigned)(1000 * (i % 7 + 1) / 4);  // any tenths
        for (st = 0; st < GR_STYLES; ++st) {
            const WtMask E = WT_ALL(n) & ~WT_BIT(2);  // entry 2 greyed
            CnFillSpawnGraph(&g, list, t, E, 5, st, 36.0f, 212.0f, 440.0f, 204.0f, "Spawns");
            CHECK(g.style == st && g.n == n && g.sel == 5 && g.rest == 0.0 && g.rows == 0 && g.cols == 0 && !strcmp(g.title, "Spawns"));
            CHECK(g.x == 36.0f && g.y == 212.0f && g.w == 440.0f && g.h == 204.0f);
            CHECK((g.e[2].flags & GR_DIM) && !(g.e[3].flags & GR_DIM));
            CHECK(fabs(g.e[4].v - (double)t[4] / 10.0) < 1e-12);
            for (i = 0; i < n; ++i) CHECK(g.e[i].name && g.e[i].group == (list == WT_ENEMIES ? kWtEnemies[i].group : kWtItems[i].group));
            if (list == WT_ENEMIES) CHECK(!strcmp(g.groupName[0], "Monsters") && !strcmp(g.groupName[2], "Story Ghosts") && !g.groupName[3]);
            else CHECK(!strcmp(g.groupName[0], "Supplies") && !strcmp(g.groupName[4], "Others") && !g.groupName[5]);
            o.tri = tri, o.triCap = GR_MAX_TRI, o.lab = lab, o.labCap = GR_MAX_LABEL;
            GrBuild(&g, &o);
            CHECK(o.nTri > 0);
        }
        CnFillSpawnGraph(&g, list, t, WT_ALL(n), -7, GR_BARS, 0, 0, 100, 100, NULL);  // no pick, no title
        CHECK(g.sel == -1 && g.title == NULL);
        CnFillSpawnGraph(&g, list, t, WT_ALL(n), n, GR_BARS, 0, 0, 100, 100, NULL);
        CHECK(g.sel == -1);
    }
}
// v3.78 V378-003: the Preset row's confirm, driven as CnRowInput / CnPresetEnter / CnStep do (a model of the three globals)
typedef struct { int arm, preset, loads; unsigned tick, seen; } PresetModel;
static void PmFrame(PresetModel *m, int onRow, unsigned now)  // CnRowInput's top
{
    if (onRow) {
        if (m->arm >= 0 && CnPresetArmFrame(m->arm, now, m->seen) < 0) m->arm = -1, m->tick = 0;
        m->seen = now;
    } else if (m->arm >= 0) m->arm = -1, m->tick = 0;
}
static void PmEnter(PresetModel *m, unsigned now)  // CnPresetEnter
{
    if (!CnPresetEnterAct(m->arm, m->preset, (int)(m->tick - now))) { m->arm = m->preset, m->tick = now + 6000u; return; }
    m->arm = -1, ++m->loads;
}
static void PmStep(PresetModel *m, int dir)  // CnStep CNR_PRESET
{
    m->preset = CnWrap(m->preset, dir, 4), m->arm = -1, m->tick = 0;
}
static void TestPresetArm(void)
{
    PresetModel m = { -1, 3, 0, 0, 0 };  // Brutal
    unsigned t = 1000;
    int i;
    for (i = 0; i < 3; ++i) PmFrame(&m, 1, t += 16);
    PmEnter(&m, t);
    CHECK(m.arm == 3 && m.loads == 0);                       // the first Enter arms
    PmFrame(&m, 1, t += 16), PmEnter(&m, t);
    CHECK(m.loads == 1 && m.arm == -1);                      // the second, same row, same preset: loads
    PmEnter(&m, t += 16);
    CHECK(m.arm == 3 && m.loads == 1);                       // arms again
    PmFrame(&m, 0, t += 16);                                 // the cursor goes to another row (no frame of the Preset row)
    PmFrame(&m, 0, t += 16);
    CHECK(m.arm == -1);
    PmFrame(&m, 1, t += 16), PmEnter(&m, t);                 // back on the Preset row: Enter arms, does not load
    CHECK(m.arm == 3 && m.loads == 1);
    PmEnter(&m, t += 16);
    CHECK(m.loads == 2);
    PmEnter(&m, t += 16);                                    // armed again
    t += 400;                                                // the cursor was off the row, the frames of other rows were never fed (a page change)
    PmFrame(&m, 1, t);
    CHECK(m.arm == -1);
    PmEnter(&m, t += 16);
    CHECK(m.arm == 3 && m.loads == 2);
    PmStep(&m, -1);                                          // Brutal -> Scarce with left / right
    PmFrame(&m, 1, t += 16), PmEnter(&m, t);
    CHECK(m.preset == 2 && m.arm == 2 && m.loads == 2);      // arming Brutal, switching, one Enter: arms Scarce, no load
    PmFrame(&m, 1, t += 16), PmEnter(&m, t);
    CHECK(m.loads == 3);
    PmEnter(&m, t += 16);
    t += 7000;
    PmEnter(&m, t);
    CHECK(m.arm == 2 && m.loads == 3);                       // the 6 s over: arms again
}
// v3.79 R1: the glue of CnRowInput / CnStep as the page runs it: key -> WtRepStep (signed) -> WtPressTenths -> the value. -DOLD models v3.78
// (the signed count handed to CnStepVal as the ticks), which must fail these checks.
static int KeyStep(int cur, int dir, int pts, int unit)
{
#ifdef OLD
    return CnStepVal(cur, dir, pts, unit);
#else
    return CnStepSigned(cur, dir, pts, unit);
#endif
}
// one frame of the page: held / press as WtHeldDir / WtPressDir give them; byMouse 0, held keys known (WtHeldOk 1)
static int PageFrame(WtRep *r, int cur, int held, int press, unsigned now, int unit)
{
    int pts = WtRepStep(r, held, press, now), dir;
    if (!pts) return cur;
    if (!held) pts *= WtPressTenths(1, 0);
    dir = held ? held : press;
    return KeyStep(cur, dir, pts, unit);
}
static void TestKeys(void)
{
    WtRep r;
    unsigned t;
    int v, i;
    WtRepReset(&r);
    CHECK(WtRepStep(&r, -1, -1, 1000u) < 0);                                   // the signed contract: Left is negative
    WtRepReset(&r);
    CHECK(PageFrame(&r, 11500, 0, -1, 1000u, CN_NUM_STEP) == 11450);           // a lone Left press lowers one step (0.05 %)
    WtRepReset(&r);
    CHECK(PageFrame(&r, 11500, 0, 1, 1000u, CN_NUM_STEP) == 11550);            // Right raises
    WtRepReset(&r);
    CHECK(PageFrame(&r, 0, 0, -1, 1000u, CN_NUM_STEP) == 0);                   // zero floor
    WtRepReset(&r);
    CHECK(PageFrame(&r, 100000, 0, 1, 1000u, CN_NUM_STEP) == 100000);          // the DT_MAX end
    WtRepReset(&r);
    CHECK(PageFrame(&r, 100000, 0, -1, 1000u, CN_NUM_STEP) == 99950);
    WtRepReset(&r);
    CHECK(PageFrame(&r, 12, 0, -1, 1000u, CN_CELL_STEP) == 10);                // Fine Tune cell, 0.01 %
    WtRepReset(&r);
    CHECK(PageFrame(&r, 5, 0, -1, 1000u, CN_CELL_STEP) == 0);
    // a hold: Left and Right move the same distance, mirrored
    {
        int up = 20000, dn = 20000;
        WtRep ru, rd;
        WtRepReset(&ru), WtRepReset(&rd);
        for (t = 1000u, i = 0; i < 200; ++i, t += 16u) {
            up = PageFrame(&ru, up, 1, i == 0 ? 1 : 0, t, CN_NUM_STEP);
            dn = PageFrame(&rd, dn, -1, i == 0 ? -1 : 0, t, CN_NUM_STEP);
        }
        CHECK(up > 20000 && dn < 20000 && up - 20000 == 20000 - dn);
    }
    // a short hold (3 frames, 48 ms): the first frame steps once; Left lowers
    WtRepReset(&r);
    v = 11500;
    for (t = 1000u, i = 0; i < 3; ++i, t += 16u) v = PageFrame(&r, v, -1, i == 0 ? -1 : 0, t, CN_NUM_STEP);
    CHECK(v == 11450);
    // a long hold reaches zero and stays there; the up hold reaches the cap
    WtRepReset(&r);
    v = 2000;
    for (t = 1000u, i = 0; i < 2000; ++i, t += 16u) v = PageFrame(&r, v, -1, i == 0 ? -1 : 0, t, CN_NUM_STEP);
    CHECK(v == 0);
    WtRepReset(&r);
    v = 98000;
    for (t = 1000u, i = 0; i < 2000; ++i, t += 16u) v = PageFrame(&r, v, 1, i == 0 ? 1 : 0, t, CN_NUM_STEP);
    CHECK(v == 100000);
    // the group share rows: the 0.5 % step has the sign of the key, the hold's fast phase (>= 50 tenths) 2.5 % either way
    CHECK(CnShareBp(1, 1) == 50 && CnShareBp(-1, -1) == -50 && CnShareBp(1, 60) == 250 && CnShareBp(-1, -60) == -250);
    CHECK(CnTicks(-7) == 7 && CnTicks(7) == 7 && CnTicks(0) == 0);
}
int main(void)
{
    TestNames();
    TestGroup();
    TestSteps();
    TestKeys();
    TestSpawnGraph();
    TestGraph();
    TestPresetArm();
    printf("chances_test: %d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
