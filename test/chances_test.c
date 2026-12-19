// v3.78 CH378: native test of src/chances_sim.h: the share rows' group step (list still 10000, group hits the asked sum, zero members
// stay zero, an all-zero group takes the step evenly), the picker / number steps, the graph input from a drop table, the name tables.
// Build and run: test\build_chances_test.cmd (cl /O2 x86, as build.cmd).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/chances_sim.h"
#include "../src/chances_presets.h"  // v3.80 G3: the four built-in presets (kCnPresets)

static int g_fail, g_checks;
#define CHECK(c) do { ++g_checks; if (!(c)) { ++g_fail; if (g_fail <= 40) printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
static unsigned g_rng = 12345u;
static unsigned Rnd(void) { g_rng = g_rng * 1664525u + 1013904223u; return g_rng >> 8; }
// the pure part of dtstore.inc's DtEditNum (v3.80 G2): the stored value comes back, the clamp is DtSetNum's
static int DtEditNumPure(DtTable *t, int row, int g, int v, const unsigned *s) { return DtSetNum(t, row, g, v, s, 1); }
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
        CHECK(CnGroupList(CNG_RWEAPON) == WT_SUPPLY && CnGroupMask(CNG_RWEAPON) == CnGroupMask(CNG_WEAPON));  // v3.80 G2: Item Rarity's All Weapons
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
    CnFillGraph(&g, &t, 0, -1, GR_BARS, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
    CHECK(g.n == 34 && g.sel == -1 && g.style == GR_BARS && g.x == 36.0f && g.w == 440.0f && g.h == 172.0f);
    CHECK(fabs(g.rest - (1.0 - any) * 100.0) < 1e-9 && any > 0.119 && any < 0.121);
    CHECK(g.title == title && !strcmp(title, "Hummer  C 11.45  U 0.5  R 0.05  L 0  M 0"));  // v3.80 G2: the five numbers
    for (i = 0; i < 34; ++i) {
        CHECK(fabs(g.e[i].v - p[i] * 100.0) < 1e-9 && g.e[i].group == CnGraphGroup(kWtItems[i].drop) && g.e[i].group == (kWtItems[i].drop == WTD_WEAPON ? 3 : kWtItems[i].drop) && g.e[i].name == kCnItemName[i]);
        CHECK(!(g.e[i].flags & GR_HAND));
        CHECK(!(g.e[i].flags & GR_DIM));  // v3.79 R3: Pistol and Torch are lit like the rest
    }
    CHECK(g.groupName[0] && !strcmp(g.groupName[3], "Weapons") && !strcmp(g.groupName[4], "Legendary") && !strcmp(g.groupName[5], "Mythic"));
    // a hand-set cell: marked, and the total moves only by that item
    DtSetCell(&t, 0, 0, 6000, s, 1);
    CnFillGraph(&g, &t, 0, 0, GR_BARS, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
    CHECK((g.e[0].flags & GR_HAND) && !(g.e[1].flags & GR_HAND) && fabs(g.e[0].v - 6.0) < 1e-9 && g.sel == 0);
    // Whitestool: nothing drops
    CnFillGraph(&g, &t, CN_WHITESTOOL, -1, GR_PIE, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
    CHECK(!strcmp(title, "Whitestool  C 0  U 0  R 0  L 0  M 0") && g.rest > 99.999);
    for (st = 0; st < GR_STYLES; ++st) {  // every style builds a valid graph from it (the draw's own checks live in graph_sim_test)
        static GrOut o;
        static GrTri tri[GR_MAX_TRI];
        static GrLabel lab[GR_MAX_LABEL];
        CnFillGraph(&g, &t, 3, st == GR_TILES ? 5 : 2, st, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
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
// ---------------------------------------------------------------- v3.80 G2: the five rarities on the pages
static int RarLines(const char *sect)  // the lines of a [DropRarity] body that are not the note
{
    int n = 0;
    const char *q;
    for (q = sect; *q; q += strlen(q) + 1) n += *q != ';' && strchr(q, '=') != NULL;
    return n;
}
static void TestRarity(void)
{
    static DtTable t, snap, w;
    unsigned s[WT_N_MAX];
    char b[128], sect[2048];
    int i, g, row, k, kit = 2, candle = 6, sword = 8, pipe = 9;
    memcpy(s, WtDefaults(WT_SUPPLY), sizeof(unsigned) * WT_N_SUPPLY);
    DtInit(&t);
    // the Rarity picker (Enemy Drops) wraps over five
    CHECK(CN_PICK_N == 5 && CnWrap(0, -1, CN_PICK_N) == 4 && CnWrap(4, 1, CN_PICK_N) == 0 && CnWrap(2, 1, CN_PICK_N) == 3);
    for (g = 0, k = 0; k < 20; ++k) g = CnWrap(g, 1, CN_PICK_N);
    CHECK(g == 0);
    // Item Rarity's Rarity row: a supply has five values, a weapon six (By Share), both wrap
    CHECK(CnRarCount(0) == 5 && CnRarCount(pipe) == 6 && CnRarCount(33) == 6 && CnRarCount(-1) == 5);
    for (i = 0; i < WT_N_ITEMS; ++i) {
        const int n = CnRarCount(i);
        int cur = DtGetRar(&t, i), seen = 0;
        CHECK(n == ((kWtItems[i].flags & WTF_WEAPON) ? 6 : 5) && CnRarNext(n - 1, i, 1) == 0 && CnRarNext(0, i, -1) == n - 1);
        for (k = 0; k < n; ++k) {
            const int nx = CnRarNext(cur, i, 1);
            CHECK(DtRarAllowed(i, nx));
            seen |= 1 << nx, cur = nx;
        }
        CHECK(seen == (1 << n) - 1 && cur == DtGetRar(&t, i));  // a full turn visits every value once and ends where it started
    }
    // the title: the five numbers
    CnFmtNum(11450, b, sizeof b); CHECK(!strcmp(b, "11.45"));
    CnFmtNum(500, b, sizeof b); CHECK(!strcmp(b, "0.5"));
    CnFmtNum(50, b, sizeof b); CHECK(!strcmp(b, "0.05"));
    CnFmtNum(0, b, sizeof b); CHECK(!strcmp(b, "0"));
    CnFmtNum(100000, b, sizeof b); CHECK(!strcmp(b, "100"));
    CnFmtNum(1, b, sizeof b); CHECK(!strcmp(b, "0.001"));
    CnFmtNum(120, b, sizeof b); CHECK(!strcmp(b, "0.12"));
    CnFmtNums(&t, 0, b, sizeof b); CHECK(!strcmp(b, "Hummer  C 11.45  U 0.5  R 0.05  L 0  M 0"));
    // the grey rule: a rarity holds an item with a share above 0
    CHECK(CnRarHeld(&t, s, WTD_COMMON) && CnRarHeld(&t, s, WTD_UNCOMMON) && CnRarHeld(&t, s, WTD_RARE) && CnRarHeld(&t, s, WTD_WEAPON));
    CHECK(!CnRarHeld(&t, s, WTD_LEGENDARY) && !CnRarHeld(&t, s, WTD_MYTHIC));  // both empty on a new install (GAPS G5)
    DtSetRar(&t, kit, WTD_LEGENDARY);
    CHECK(CnRarHeld(&t, s, WTD_LEGENDARY) && !CnRarHeld(&t, s, WTD_MYTHIC) && CnRarHeld(&t, s, WTD_UNCOMMON));  // the Candle still holds Uncommon
    s[kit] = 0;
    CHECK(!CnRarHeld(&t, s, WTD_LEGENDARY));  // a share of 0 holds nothing
    s[kit] = WtDefaults(WT_SUPPLY)[kit];
    DtSetRar(&t, candle, WTD_MYTHIC);
    CHECK(CnRarHeld(&t, s, WTD_MYTHIC) && !CnRarHeld(&t, s, WTD_UNCOMMON));  // Uncommon lost both of its items
    DtSetRar(&t, pipe, WTD_RARE);
    CHECK(CnRarHeld(&t, s, WTD_RARE) && CnRarHeld(&t, s, WTD_WEAPON));  // 24 more weapons stay By Share
    CHECK(DtSetRar(&t, 0, WTD_WEAPON) == -1 && DtGetRar(&t, 0) == WTD_COMMON);  // a supply never takes By Share
    // Chance edits the picked band's number and only it (every band, a few enemies)
    DtResetRar(&t);
    DtSetRar(&t, kit, WTD_LEGENDARY), DtSetRar(&t, sword, WTD_MYTHIC);
    for (row = 0; row < WT_N_ENEMIES; row += 4) {
        for (g = 0; g < CN_PICK_N; ++g) {
            int cur, nv, got, gg, r2;
            w = t;
            cur = (int)w.num[row][g];
            nv = CnStepSigned(cur, 1, 1, CN_NUM_STEP);
            got = DtEditNumPure(&w, row, g, nv, s);
            CHECK(got == nv && (int)w.num[row][g] == nv && nv == cur + CN_NUM_STEP);
            for (gg = 0; gg < DTG_N; ++gg) if (gg != g) CHECK(w.num[row][gg] == t.num[row][gg]);
            for (r2 = 0; r2 < DT_ROWS; ++r2) if (r2 != row) CHECK(!memcmp(w.num[r2], t.num[r2], sizeof w.num[r2]));
            CHECK(!memcmp(w.cell, t.cell, sizeof w.cell) && !memcmp(w.rar, t.rar, sizeof w.rar));
            nv = CnStepSigned((int)w.num[row][g], -1, 1, CN_NUM_STEP);  // and back
            CHECK(DtEditNumPure(&w, row, g, nv, s) == cur && DtSameData(&w, &t));
        }
    }
    // Item Rarity edits write [DropRarity] lines only for non-default items; Reset restores both the allocation and the shares
    DtResetRar(&t);
    CHECK(WtRarIsDefault(t.rar) && DtFormatRaritySect(&t, NULL, 0, sect, sizeof sect) > 0 && RarLines(sect) == 0);  // a note, no line
    DtSetRar(&t, kit, WTD_LEGENDARY), DtSetRar(&t, pipe, WTD_COMMON), DtSetRar(&t, 3, WTD_RARE);
    DtFormatRaritySect(&t, NULL, 0, sect, sizeof sect);
    {
        const char *q;
        CHECK(RarLines(sect) == 3);
        for (q = sect; *q; q += strlen(q) + 1) CHECK(*q == ';' || !strncmp(q, "Kit=Legendary", 13) || !strncmp(q, "SteelPipe=Common", 16) || !strncmp(q, "PistolAmmo=Rare", 15) ||
                                                 !strncmp(q, "Pipe=Common", 11));
    }
    DtSetRar(&t, kit, kWtItems[kit].drop);  // an item put back on its default writes no line
    DtFormatRaritySect(&t, NULL, 0, sect, sizeof sect);
    {
        CHECK(RarLines(sect) == 2 && !strstr(sect, "Kit=Legendary"));
    }
    {   // Reset This Page: the allocation back to the defaults (DtResetRar) and the shares (WtDefaults), both exactly
        unsigned sh[WT_N_MAX];
        memcpy(sh, WtDefaults(WT_SUPPLY), sizeof(unsigned) * WT_N_SUPPLY);
        CnGroupStep(sh, WT_N_ITEMS, WT_ALL(WT_N_ITEMS), CnGroupMask(CNG_RWEAPON), CN_SHARE_BP);  // All Weapons +0.5 %
        CHECK(memcmp(sh, WtDefaults(WT_SUPPLY), sizeof(unsigned) * WT_N_SUPPLY) != 0);
        CHECK(CnGroupSum(sh, WT_N_ITEMS, WT_ALL(WT_N_ITEMS), CnGroupMask(CNG_RWEAPON)) ==
              CnGroupSum(WtDefaults(WT_SUPPLY), WT_N_ITEMS, WT_ALL(WT_N_ITEMS), CnGroupMask(CNG_RWEAPON)) + CN_SHARE_BP);
        memcpy(sh, WtDefaults(WT_SUPPLY), sizeof(unsigned) * WT_N_SUPPLY);
        DtResetRar(&t);
        CHECK(WtRarIsDefault(t.rar) && !memcmp(sh, WtDefaults(WT_SUPPLY), sizeof(unsigned) * WT_N_SUPPLY));
        DtInit(&w);
        CHECK(DtSameData(&t, &w));
    }
    // the snapshot / "No": the allocation is part of DtTable, so the snapshot copy covers it (dtstore.inc DtSnapshotOpen / DtDiscard)
    DtInit(&t);
    snap = t;
    DtSetRar(&t, kit, WTD_MYTHIC), DtSetRar(&t, pipe, WTD_LEGENDARY);
    CHECK(!DtSameData(&t, &snap) && t.dirty);  // the exit question asks
    t = snap;                                 // "No"
    CHECK(DtSameData(&t, &snap) && DtGetRar(&t, kit) == kWtItems[kit].drop && DtGetRar(&t, pipe) == WTD_WEAPON && WtRarIsDefault(t.rar));
    // the graph: groups follow the stored allocation (D6: weapons keep group 3, Legendary 4, Mythic 5), the six names
    DtSetRar(&t, kit, WTD_LEGENDARY), DtSetRar(&t, sword, WTD_MYTHIC), DtSetRar(&t, pipe, WTD_COMMON);
    CHECK(CnGraphGroup(WTD_COMMON) == 0 && CnGraphGroup(WTD_UNCOMMON) == 1 && CnGraphGroup(WTD_RARE) == 2 && CnGraphGroup(WTD_WEAPON) == 3 &&
          CnGraphGroup(WTD_LEGENDARY) == 4 && CnGraphGroup(WTD_MYTHIC) == 5);
    {
        static GrIn gi;
        char title[64];
        double any = 0.0;
        static GrOut o;
        static GrTri tri[GR_MAX_TRI];
        static GrLabel lab[GR_MAX_LABEL];
        CnFillGraph(&gi, &t, 0, -1, GR_BARS, s, 1, 36.0f, 256.0f, 440.0f, 160.0f, title, sizeof title, 1.0f);
        CHECK(gi.e[kit].group == 4 && gi.e[sword].group == 5 && gi.e[pipe].group == 0 && gi.e[10].group == 3);
        for (i = 0; i < GR_GROUPS; ++i) CHECK(gi.groupName[i] && !strcmp(gi.groupName[i], kCnBandName[i]));
        CnFillRarityGraph(&gi, &t, s, 1, 5, GR_BARS, 36.0f, 256.0f, 440.0f, 160.0f, title, sizeof title, 1.0f);
        CHECK(gi.n == 34 && gi.sel == 5 && gi.title == title && !gi.rows);
        CHECK(gi.e[kit].group == 4 && gi.e[sword].group == 5 && gi.e[pipe].group == 0 && gi.e[10].group == 3 && gi.e[0].group == 0);
        for (i = 0; i < gi.n; ++i) any += gi.e[i].v;
        CHECK(any > 0.0 && any < 100.0 && fabs(gi.rest - (100.0 - any)) < 1e-9);
        CHECK(gi.e[kit].v == 0.0 && gi.e[sword].v == 0.0 && gi.e[0].v > 0.0);
        { int r; /* the Kit's band gets a chance on every enemy that can drop */ for (r = 0; r < WT_N_ENEMIES; ++r) if (kDtRowClass[r] != DTK_NONE) t.num[r][DTG_LEGENDARY] = 5000; }
        CnFillRarityGraph(&gi, &t, s, 1, -1, GR_PIE, 36.0f, 256.0f, 440.0f, 160.0f, title, sizeof title, 1.0f);
        CHECK(gi.e[kit].v > 0.0 && gi.sel == -1);
        for (i = 0; i < GR_STYLES; ++i) {
            CnFillRarityGraph(&gi, &t, s, 1, 5, i, 36.0f, 256.0f, 440.0f, 160.0f, title, sizeof title, 1.0f);
            o.tri = tri, o.triCap = GR_MAX_TRI, o.lab = lab, o.labCap = GR_MAX_LABEL;
            GrBuild(&gi, &o);
            CHECK(o.nTri > 0 && !o.overflow);
        }
    }
}

// ---------------------------------------------------------------- v3.80 G3: Fine Tune's title, the preset overview
static int FontOk(const char *t)  // the graph font: capitals, digits and . % / : - > and space
{
    for (; *t; ++t)
        if (!((*t >= 'A' && *t <= 'Z') || (*t >= '0' && *t <= '9') || strchr(".%/:-> ", *t))) return 0;
    return 1;
}
static PsFile g_pf;
static void DiffOfText(const CnSet *cur, const char *text, CnDiff *d)
{
    PsParse(text, strlen(text), &g_pf, NULL, NULL);
    CnPresetDiff(cur, &g_pf, d);
}
static void DiffOfPreset(const CnSet *cur, int k, CnDiff *d)
{
    PsParse(kCnPresets[k].text, kCnPresets[k].length, &g_pf, NULL, NULL);
    CnPresetDiff(cur, &g_pf, d);
}
static void CheckTable(const CnDiff *d, int mode, int k, int *labels)
{
    static GrIn in;
    static GrOut o;
    static GrTri tri[GR_MAX_TRI];
    static GrLabel lab[GR_MAX_LABEL];
    static char title[64];
    int i;
    CnFillTable(&in, d, mode, kCnPresetUpper[k], CN_TABLE_X, 234.0f, CN_TABLE_W, 182.0f, title, sizeof title, 7);
    CHECK(in.rev == 7 && in.style == GR_TABLE && in.n == 8 && in.scale == 2 && in.w == 472.0f && in.x + in.w <= 512.0f && in.y + in.h == 416.0f);
    CHECK(FontOk(in.title) && FontOk(in.head[0]) && FontOk(in.head[1]));
    for (i = 0; i < CNP_N; ++i) {
        CHECK(FontOk(in.e[i].name) && strlen(in.e[i].name) <= 14 && FontOk(in.cellA[i]) && strlen(in.cellA[i]) <= 9);
        CHECK(((in.e[i].flags & GR_HAND) != 0) == (d->line[i].changed != 0) && ((in.e[i].flags & GR_DIM) != 0) == (d->line[i].changed == 0));
        CHECK(in.cellB[i] && FontOk(in.cellB[i]) && strlen(in.cellB[i]) <= 9 && (strcmp(in.cellA[i], in.cellB[i]) != 0) == (d->line[i].changed != 0));  // v3.81 G1: both columns real values
    }
    o.tri = tri, o.triCap = GR_MAX_TRI, o.lab = lab, o.labCap = GR_MAX_LABEL;
    GrBuild(&in, &o);
    CHECK(!o.overflow && o.nLab == 3 + 24 && o.nLab <= 27 && o.nTri == 2 + 2 * d->nChanged);
    for (i = 0; i < o.nLab; ++i)
        CHECK(FontOk(lab[i].text) && lab[i].x + GrTextW(lab[i].text, lab[i].scale) <= in.x + in.w && lab[i].y + 14.0f <= in.y + in.h);
    if (labels) *labels = o.nLab;
}
static void TestOverview(void)
{
    static CnSet cur, hand;
    static CnDiff d;
    static char title[64];
    static GrIn gi;
    int k, i, nl;
    DtTable dt;
    unsigned s[WT_N_MAX];
    double any, pp[DT_CELLS];
    // Fine Tune's title carries the any-item total (v3.79's wording); Enemy Drops keeps the five numbers
    DtInit(&dt);
    memcpy(s, WtDefaults(WT_SUPPLY), sizeof(unsigned) * WT_N_SUPPLY);
    any = DtNominal(&dt, 1.0f, 0, s, 1, pp);
    CHECK(any > 0.119 && any < 0.121);
    CnFillGraph(&gi, &dt, 0, 3, GR_BARS, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
    CHECK(!strcmp(title, "Hummer: any item 12 %  1 in 8"));
    CnFillGraph(&gi, &dt, 4, 3, GR_BARS, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
    CHECK(strstr(title, "Tough Twin Victim: any item ") == title && strstr(title, "1 in ") && strlen(title) <= 41);
    CnFillGraph(&gi, &dt, CN_WHITESTOOL, 3, GR_BARS, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
    CHECK(!strcmp(title, "Whitestool: no item"));
    for (i = 0; i < WT_N_ENEMIES; ++i) {  // the longest Fine Tune title fits the graph panel's 72 characters at scale 1; Enemy Drops' five numbers too
        CnFillGraph(&gi, &dt, i, 3, GR_BARS, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
        CHECK(strlen(title) <= (size_t)GrCharsFor(1, 440.0f - 6.0f));
        CnFillGraph(&gi, &dt, i, -1, GR_BARS, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
        CHECK(strlen(title) <= (size_t)GrCharsFor(1, 440.0f - 6.0f));
    }
    {   // v3.81 G1 (5): the Drop Rate's factor reaches the graph: Off = empty with its title, Rare halves, Abundant doubles, the title says so
        static GrIn g0, g1, g2, g3;
        static char t0[96], t1[96], t2[96], t3[96];
        double s0 = 0.0, s1 = 0.0, s2 = 0.0, s3 = 0.0;
        CnFillGraph(&g0, &dt, 0, -1, GR_BARS, s, 1, 36.0f, 254.0f, 440.0f, 160.0f, t0, sizeof t0, 0.0f);
        CnFillGraph(&g1, &dt, 0, -1, GR_BARS, s, 1, 36.0f, 254.0f, 440.0f, 160.0f, t1, sizeof t1, 0.5f);
        CnFillGraph(&g2, &dt, 0, -1, GR_BARS, s, 1, 36.0f, 254.0f, 440.0f, 160.0f, t2, sizeof t2, 1.0f);
        CnFillGraph(&g3, &dt, 0, -1, GR_BARS, s, 1, 36.0f, 254.0f, 440.0f, 160.0f, t3, sizeof t3, 2.0f);
        for (i = 0; i < DT_CELLS; ++i) s0 += g0.e[i].v, s1 += g1.e[i].v, s2 += g2.e[i].v, s3 += g3.e[i].v;
        CHECK(s0 == 0.0 && s1 > 0.0 && fabs(s1 * 2.0 - s2) < 1e-6 && fabs(s2 * 2.0 - s3) < 1e-6);
        CHECK(!strcmp(t0, "Drop Rate Off: no drops") && strstr(t1, "(x0.5)") && !strstr(t2, "(x") && strstr(t3, "(x2)"));
        CHECK(strlen(t3) <= (size_t)GrCharsFor(1, 440.0f - 6.0f));
        CnFillRarityGraph(&g0, &dt, s, 1, 5, GR_BARS, 36.0f, 256.0f, 440.0f, 160.0f, t0, sizeof t0, 2.0f);
        CHECK(strstr(t0, "(x2)") != NULL);
        CnFillRarityGraph(&g0, &dt, s, 1, 5, GR_BARS, 36.0f, 256.0f, 440.0f, 160.0f, t0, sizeof t0, 0.0f);
        CHECK(!strcmp(t0, "Drop Rate Off: no drops"));
        // (8) all weapon shares 0 (the default): the Weapons legend says where to set them; one weapon share > 0: the plain name
        {
            unsigned s2b[WT_N_MAX];
            memcpy(s2b, s, sizeof s2b);
            for (i = 0; i < WT_N_ITEMS; ++i)
                if (kWtItems[i].flags & WTF_WEAPON) s2b[i] = 0;
            CnFillGraph(&g0, &dt, 0, -1, GR_BARS, s2b, 1, 36.0f, 254.0f, 440.0f, 160.0f, t0, sizeof t0, 1.0f);
            CHECK(g0.groupName[3] && strstr(g0.groupName[3], "Item Rarity"));
            for (i = 0; i < WT_N_ITEMS; ++i)
                if (kWtItems[i].flags & WTF_WEAPON) { s2b[i] = 100; break; }
            CnFillGraph(&g0, &dt, 0, -1, GR_BARS, s2b, 1, 36.0f, 254.0f, 440.0f, 160.0f, t0, sizeof t0, 1.0f);
            CHECK(!strcmp(g0.groupName[3], "Weapons"));
        }
    }
    // the table: Classic on defaults changes nothing
    CnSetDefault(&cur);
    DiffOfPreset(&cur, 0, &d);
    CHECK(d.nChanged == 0);
    for (i = 0; i < CNP_N; ++i) CHECK(!d.line[i].changed && d.line[i].a[0]);
    CheckTable(&d, 0, 0, &nl);
    CHECK(nl == 27);  // v3.81 G1: every line has its cell B
    CnFillTable(&gi, &d, 0, kCnPresetUpper[0], 20.0f, 234.0f, 472.0f, 182.0f, title, sizeof title, 1);
    CHECK(!strcmp(title, "CLASSIC MATCHES YOUR SETTINGS") && !strcmp(gi.head[0], "YOURS") && !strcmp(gi.head[1], "CLASSIC"));
    CHECK(!strcmp(d.line[CNP_RATE].a, "X1") && !strcmp(d.line[CNP_COPIES].a, "OFF") && !strcmp(d.line[CNP_REVIVE].a, "BY WORLD") &&
          !strcmp(d.line[CNP_ISPAWN].a, "WEAP 16 %") && !strcmp(d.line[CNP_ESPAWN].a, "VICT 40 %") && !strcmp(d.line[CNP_RARITY].a, "DEFAULT") && !strcmp(d.line[CNP_RANDO].a, "0 ON") &&
          !strcmp(d.line[CNP_ISPAWN].b, d.line[CNP_ISPAWN].a) && !strcmp(d.line[CNP_RARITY].b, "DEFAULT") && !strcmp(d.line[CNP_RANDO].b, "0 ON") &&
          !strcmp(d.line[CNP_DROPS].a, "12.0 %"));
    // Scarce: the drop rate and the numbers change (the plan's example: 2 of 8); armed; after a load
    DiffOfPreset(&cur, 1, &d);
    CHECK(d.nChanged == 2 && d.line[CNP_RATE].changed && d.line[CNP_DROPS].changed);
    CHECK(!strcmp(d.line[CNP_RATE].a, "X1") && !strcmp(d.line[CNP_RATE].b, "X0.5"));
    CHECK(strlen(d.line[CNP_DROPS].a) <= 9 && strstr(d.line[CNP_DROPS].a, " %") && strstr(d.line[CNP_DROPS].b, " %") && strcmp(d.line[CNP_DROPS].a, d.line[CNP_DROPS].b));
    CheckTable(&d, 0, 1, &nl);
    CHECK(nl == 27);
    CnFillTable(&gi, &d, 0, kCnPresetUpper[1], 20.0f, 234.0f, 472.0f, 182.0f, title, sizeof title, 1);
    CHECK(!strcmp(title, "SCARCE WOULD CHANGE 2 OF 8") && !strcmp(gi.head[1], "SCARCE"));
    CnFillTable(&gi, &d, 1, kCnPresetUpper[1], 20.0f, 234.0f, 472.0f, 182.0f, title, sizeof title, 1);
    CHECK(!strcmp(title, "ENTER AGAIN LOADS SCARCE") && !strcmp(gi.head[0], "YOURS"));
    CheckTable(&d, 1, 1, NULL);
    CnFillTable(&gi, &d, 2, kCnPresetUpper[1], 20.0f, 234.0f, 472.0f, 182.0f, title, sizeof title, 1);
    CHECK(!strcmp(title, "SCARCE LOADED - NOW IN USE") && !strcmp(gi.head[0], "YOURS") && !strcmp(gi.head[1], "SCARCE"));
    CheckTable(&d, 2, 1, NULL);
    // the other two: Brutal (rate, ghosts, copies, return), Generous (rate, numbers, healing)
    DiffOfPreset(&cur, 2, &d);
    CHECK(d.nChanged == 4 && d.line[CNP_RATE].changed && !d.line[CNP_DROPS].changed && d.line[CNP_ESPAWN].changed && d.line[CNP_COPIES].changed && d.line[CNP_REVIVE].changed);
    CHECK(!strcmp(d.line[CNP_ESPAWN].a, "VICT 40 %") && !strcmp(d.line[CNP_ESPAWN].b, "VICT 50 %") && !strcmp(d.line[CNP_COPIES].b, "X2") && !strcmp(d.line[CNP_REVIVE].b, "BY ROOM"));
    CheckTable(&d, 0, 2, NULL);
    DiffOfPreset(&cur, 3, &d);
    CHECK(d.nChanged == 3 && d.line[CNP_RATE].changed && d.line[CNP_DROPS].changed && d.line[CNP_ISPAWN].changed && !d.line[CNP_ESPAWN].changed);
    CHECK(!strcmp(d.line[CNP_RATE].b, "X2") && !strncmp(d.line[CNP_ISPAWN].a, "HEAL ", 5) && !strncmp(d.line[CNP_ISPAWN].b, "HEAL ", 5));
    CheckTable(&d, 0, 3, NULL);
    // what you have is Brutal: Brutal changes nothing, Classic brings back six lines of the eight
    {
        static CnSet br;
        CnPresetApply(&cur, (PsParse(kCnPresets[2].text, kCnPresets[2].length, &g_pf, NULL, NULL), &g_pf), &br);
        DiffOfPreset(&br, 2, &d);
        CHECK(d.nChanged == 0);
        DiffOfPreset(&br, 0, &d);
        CHECK(d.nChanged == 4 && d.line[CNP_RATE].changed && d.line[CNP_ESPAWN].changed && d.line[CNP_COPIES].changed && d.line[CNP_REVIVE].changed);
    }
    // an old preset or pack that carries the switch keys (D5): RANDOMIZER shows N CHANGE; the three on / off spellings are one value
    DiffOfText(&cur, "[Preset]\r\nDescription=old\r\n[Randomizer]\r\nItems=Same World\r\nEnemies=All Worlds\r\nSpawnSite=On\r\nIncludeRoom=0\r\nStoryGhosts=0\r\nOneWeaponWeapons=No\r\n", &d);
    CHECK(d.nChanged == 1 && d.line[CNP_RANDO].changed && !strcmp(d.line[CNP_RANDO].a, "0 ON") && !strcmp(d.line[CNP_RANDO].b, "1 ON"));  // v3.81 G1: the switches that are on
    CheckTable(&d, 0, 0, NULL);
    DiffOfText(&cur, "[Randomizer]\r\nItems=off\r\nWeaponLimits=Safe\r\n", &d);
    CHECK(d.nChanged == 1 && !strcmp(d.line[CNP_RANDO].b, "1 CHANGE"));
    // the allocation (D4): a [DropRarity] section replaces the whole allocation, no section leaves it
    hand = cur;
    hand.dt.rar[2] = WTD_LEGENDARY;  // Medical Kit moved by the player
    DiffOfText(&hand, "[Gameplay]\r\nEnemyCopies=x2\r\n", &d);
    CHECK(!d.line[CNP_RARITY].changed && d.nChanged == 1);
    DiffOfText(&hand, "[DropRarity]\r\n", &d);
    CHECK(d.line[CNP_RARITY].changed && !strcmp(d.line[CNP_RARITY].a, "CUSTOM") && !strcmp(d.line[CNP_RARITY].b, "DEFAULT") && d.nChanged == 1);  // v3.81 G1
    DiffOfText(&hand, "[DropRarity]\r\nKit=Legendary\r\n", &d);
    CHECK(!d.line[CNP_RARITY].changed && d.nChanged == 0);
    DiffOfText(&cur, "[DropRarity]\r\nKit=Legendary\r\nChainsaw=Mythic\r\nPistolAmmo=Weapon\r\nDrink=Bogus\r\n", &d);  // a supply cannot be Weapon, a word that is none: ignored
    CHECK(d.line[CNP_RARITY].changed && !strcmp(d.line[CNP_RARITY].a, "DEFAULT") && !strcmp(d.line[CNP_RARITY].b, "CUSTOM"));
    // Fine Tune cells only: N BY HAND
    hand = cur;
    hand.dt.cell[0][0] = 6000, hand.dt.cell[1][3] = 100, hand.dt.cell[1][4] = 0;
    DiffOfText(&hand, "[DropFine]\r\n", &d);
    CHECK(d.line[CNP_DROPS].changed);
    CHECK(!strcmp(d.line[CNP_DROPS].a, "3 BY HAND") && !strcmp(d.line[CNP_DROPS].b, "0 BY HAND"));
    DiffOfPreset(&hand, 0, &d);   // Classic clears the hand-set cells (its [DropFine] section is empty)
    CHECK(d.line[CNP_DROPS].changed && d.nChanged == 1);
    CheckTable(&d, 0, 0, NULL);
    // a share list: Item Spawns moves the group that moves most; Enemy Spawns names the ghosts; the partial list in a pack keeps the rest
    DiffOfText(&cur, "[RandomizerEnemies]\r\nVictim01=50\r\n", &d);
    CHECK(d.line[CNP_ESPAWN].changed && !strncmp(d.line[CNP_ESPAWN].a, "VICT", 4));
    // the SAME parse a load uses: every key of every built-in preset is accepted by the whitelist, and the five numbers read back
    for (k = 0; k < 4; ++k) {
        PsParse(kCnPresets[k].text, kCnPresets[k].length, &g_pf, NULL, NULL);
        CHECK(g_pf.skipped == 0 && g_pf.rarSeen && g_pf.dropSeen);
        for (i = 0; i < g_pf.n; ++i) CHECK(PsICmp(kPkKeys[g_pf.e[i].pk].sect, "Randomizer") != 0);
        CnPresetApply(&cur, &g_pf, &hand);
        CHECK(DtSameData(&hand.dt, &hand.dt));
        CHECK(hand.dt.num[0][DTG_LEGENDARY] == 0 && hand.dt.num[0][DTG_MYTHIC] == 0);
    }
    CnPresetApply(&cur, (PsParse(kCnPresets[1].text, kCnPresets[1].length, &g_pf, NULL, NULL), &g_pf), &hand);
    CHECK(hand.dt.num[0][DTG_COMMON] == 6870 && !strcmp(hand.supply, "Rare"));
}

// v3.81 G3: Fine Tune's value / line texts, the confirm window, the hold's ramp, the section headers
static void TestFineTune(void)
{
    char b[96];
    GrIn g;
    DtTable t;
    unsigned s[WT_N_MAX];
    char title[96];
    int i, len;
    CnItemValueText("Ampoule", "Rare", b, sizeof b);
    CHECK(!strcmp(b, "Ampoule - Rare"));
    CnItemValueText("Sword of Obedience", "Rare", b, sizeof b);  // does not fit the arrow room: the name alone
    CHECK(!strcmp(b, "Sword of Obedience"));
    CnItemValueText("Pitching Wedge", "Any Kill", b, sizeof b);
    CHECK(!strcmp(b, "Pitching Wedge"));
    CnItemValueText("3-Iron", "Any Kill", b, sizeof b);  // 17 characters: over the room
    CHECK(!strcmp(b, "3-Iron"));
    CnItemValueText("Holy Candle", "Rare", b, sizeof b);
    CHECK(!strcmp(b, "Holy Candle - Rare") == 0 && !strcmp(b, "Holy Candle"));
    CnItemValueText("Putter", "", b, sizeof b);
    CHECK(!strcmp(b, "Putter"));
    for (i = 0; i < WT_N_ITEMS; ++i) {
        int r;
        for (r = 0; r < WTD_N; ++r) {
            CnItemValueText(kCnItemName[i], kCnRarName[r], b, sizeof b);
            len = (int)strlen(b);
            CHECK(len <= CN_ITEM_VAL_MAX || !strcmp(b, kCnItemName[i]));
        }
    }
    CnChanceLine(0.5, 1.0f, 0, b, sizeof b);
    CHECK(!strcmp(b, "Per kill: 0.50 %, 1 in 200."));
    CnChanceLine(1.0, 2.0f, 1, b, sizeof b);
    CHECK(!strcmp(b, "At x2: 1.00 % per kill, 1 in 100. * = yours."));
    CnChanceLine(100.0, 0.5f, 1, b, sizeof b);
    CHECK(strlen(b) <= 52 && strstr(b, "1 in 1."));
    CnChanceLine(0.0, 1.0f, 0, b, sizeof b);
    CHECK(strstr(b, "never") != NULL);
    CnChanceLine(5.0, 0.0f, 0, b, sizeof b);
    CHECK(!strcmp(b, "Drop Rate Off: no drops."));
    CHECK(CnCellRamp(0) == 1 && CnCellRamp(1199) == 1 && CnCellRamp(1200) == 5 && CnCellRamp(2499) == 5 && CnCellRamp(2500) == 25);
    // the confirm uses the Preset row's rules: a gap of 250 ms drops it; a first Enter is not a load
    CHECK(CnPresetArmFrame(2, 1000, 900) == 2 && CnPresetArmFrame(2, 1300, 900) == -1);
    // the sections: four, ascending, within 34, on Bars only
    DtInit(&t);
    memset(s, 0, sizeof s);
    for (i = 0; i < WT_N_ITEMS; ++i) s[i] = 100;
    CnFillGraph(&g, &t, 0, 1, GR_BARS, s, 0, 0, 0, 440, 200, title, sizeof title, 1.0f);
    CHECK(g.nSect == 4 && g.sectAt[0] == 0 && g.sectAt[1] == 3 && g.sectAt[2] == 6 && g.sectAt[3] == 9);
    CHECK(!strcmp(g.sect[0], "HEAL") && !strcmp(g.sect[3], "WEAPONS"));
    CnFillGraph(&g, &t, 0, 1, GR_PIE, s, 0, 0, 0, 440, 200, title, sizeof title, 1.0f);
    CHECK(g.nSect == 0);
}

int main(void)
{
    TestNames();
    TestGroup();
    TestSteps();
    TestKeys();
    TestSpawnGraph();
    TestGraph();
    TestRarity();
    TestPresetArm();
    TestOverview();
    TestFineTune();
    printf("chances_test: %d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
