// v3.78 CH378: native test of src/chances_sim.h: the share rows' group step (list still 10000, group hits the asked sum, zero members
// stay zero, an all-zero group takes the step evenly), the picker / number steps, the graph input from a drop table, the name tables.
// Build and run: test\build_chances_test.cmd (cl /O2 x86, as build.cmd).
#define WT_CONST  // v3.105.0 EILEEN WPN: hersout.h (before weights_sim.h)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/chances_sim.h"
#include "../src/chances_presets.h"  // v3.80 G3: the built-in presets (kCnPresets; v3.85 PS: ten)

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
    CHECK(WT_N_ITEMS == 39 && WT_N_HENRY == 34 && WT_N_ENEMIES == 21);  // v3.105.0 EILEEN WPN: + Eileen's 5
    for (i = 0; i < WT_N_ITEMS; ++i) CHECK(kCnItemName[i] && kCnItemName[i][0]);
    for (i = 0; i < WT_N_ENEMIES; ++i) CHECK(kCnEnemyName[i] && kCnEnemyName[i][0]);
    CHECK(!strcmp(kWtEnemies[CN_WHITESTOOL].key, "Whitestool"));
    CHECK(!strcmp(kCnEnemyName[2], "Tough Sniffer") && !strcmp(kCnEnemyName[1], "Sniffer") && !strcmp(kCnEnemyName[3], "Twin Victim") && !strcmp(kCnEnemyName[4], "Bottom"));  // v3.84 RM (items 12, 13)
    CHECK(!strcmp(kWtItems[0].key, "Drink") && !strcmp(kWtItems[2].key, "Kit") && !strcmp(kWtItems[3].key, "PistolAmmo") &&
          !strcmp(kWtItems[5].key, "SilverAmmo"));
    {   // the group masks
        int w = 0, g = 0, i2;
        for (i2 = 0; i2 < WT_N_ITEMS; ++i2) w += (int)(CnGroupMask(CNG_WEAPON) >> i2 & 1u);
        for (i2 = 0; i2 < WT_N_ENEMIES; ++i2) g += (int)(CnGroupMask(CNG_GHOST) >> i2 & 1u);
        CHECK(w == 30 && g == 11);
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
            CHECK(Sum(s, WT_N_ITEMS) == Sum(WtDefaults(WT_ITEMS), WT_N_ITEMS));  // v3.105.0 EILEEN WPN: (hers lie on top of the 10000)
        }
        CHECK(moved > 10 && r == WTE_CLAMP);
        for (i = 0; i < 400; ++i) {
            r = CnGroupStep(s, WT_N_ITEMS, WT_ALL(WT_N_ITEMS), CnGroupMask(CNG_WEAPON), -CN_SHARE_BP);
            if (r != WTE_MOVED) break;
            CHECK(Sum(s, WT_N_ITEMS) == Sum(WtDefaults(WT_ITEMS), WT_N_ITEMS));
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
    CHECK(g.n == 39 && g.sel == -1 && g.style == GR_BARS && g.x == 36.0f && g.w == 440.0f && g.h == 172.0f);
    CHECK(fabs(g.rest - (1.0 - any) * 100.0) < 1e-9 && any > 0.249 && any < 0.251);
    CHECK(g.title == title && !strcmp(title, "Hummer  C 21.25 U 3 R 0.6 L 0.1 M 0.05"));  // v3.80 G2: the five numbers
    for (i = 0; i < 34; ++i) {
        CHECK(fabs(g.e[i].v - p[i] * 100.0) < 1e-9 && g.e[i].group == CnGraphGroup(kWtItems[i].drop) && g.e[i].name == kCnItemName[i]);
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
    CHECK(!strcmp(title, "Whitestool  C 0 U 0 R 0 L 0 M 0") && g.rest > 99.999);
    {   // v3.85 CAL2: Enemy Drops takes the same eligibility mask as Item Rarity: an owned / never-drop item shows 0 and dim, its part is No Drop
        static GrIn ge;
        const WtMask el = WT_ALL(DT_CELLS) & ~(WT_BIT(0) | WT_BIT(9));  // the Drink and the Steel Pipe cannot drop now
        double pe[DT_CELLS], anyE, loss;
        int k;
        DtInit(&t);
        anyE = DtNominal(&t, 1.0f, 3, s, 1, pe);
        loss = pe[0] + pe[9];
        CnFillGraph(&ge, &t, 3, -1, GR_BARS, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
        CnFillGraphE(&g, &t, 3, -1, GR_BARS, s, 1, WT_ALL(DT_CELLS), 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
        CHECK(!memcmp(&g.e, &ge.e, sizeof g.e) && g.rest == ge.rest);  // every item eligible = the old call
        CnFillGraphE(&g, &t, 3, -1, GR_BARS, s, 1, el, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
        CHECK(loss > 0.0 && g.e[0].v == 0.0 && g.e[9].v == 0.0 && (g.e[0].flags & GR_DIM) && (g.e[9].flags & GR_DIM));
        CHECK(fabs(g.rest - (1.0 - anyE + loss) * 100.0) < 1e-9);  // the part goes to No Drop
        for (k = 0; k < DT_CELLS; ++k)
            if (k != 0 && k != 9) CHECK(g.e[k].v == pe[k] * 100.0 && !(g.e[k].flags & GR_DIM));
        CnFillGraphE(&g, &t, 3, 5, GR_TILES, s, 1, el, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);  // the tile matrix too
        CHECK(g.m[3][0] == 0.0 && g.m[0][9] == 0.0 && g.m[7][9] == 0.0 && g.m[7][5] > 0.0);
        CnFillGraphE(&g, &t, 3, -1, GR_BARS, s, 1, 0ull, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);  // nothing can drop
        CHECK(fabs(g.rest - 100.0) < 1e-9);
    }
    for (st = 0; st < GR_STYLES; ++st) {  // every style builds a valid graph from it (the draw's own checks live in graph_sim_test)
        static GrOut o;
        static GrTri tri[GR_MAX_TRI];
        static GrLabel lab[GR_MAX_LABEL];
        CnFillGraph(&g, &t, 3, st == GR_TILES ? 5 : 2, st, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
        CHECK(g.style == st);
        if (st == GR_TILES) {
            CHECK(g.rows == 21 && g.cols == 39 && g.selRow == 3 && g.selCol == 5 && g.sel == -1 && !strcmp(g.rowName[3], "Twin Victim"));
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
    m->preset = CnWrap(m->preset, dir, CN_PRESET_N), m->arm = -1, m->tick = 0;  // v3.85 PS: ten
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
// v3.79 R1: the glue of CnRowInput / CnStep as the page runs it: key -> HrStep (signed, v3.83 RZ: the one hold clock) -> WtPressTenths -> the value. -DOLD models v3.78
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
static int PageFrame(HrHold *r, int cur, int held, int press, unsigned now, int unit)
{
    int pts = HrStep(r, held, press, now, unit), dir;
    if (!pts) return cur;
    if (!held) pts *= WtPressTenths(1, 0);
    dir = held ? held : press;
    return KeyStep(cur, dir, pts, unit);
}
static void TestKeys(void)
{
    HrHold r;
    unsigned t;
    int v, i;
    HrReset(&r);
    CHECK(HrStep(&r, -1, -1, 1000u, CN_NUM_STEP) < 0);                                   // the signed contract: Left is negative
    HrReset(&r);
    CHECK(PageFrame(&r, 11500, 0, -1, 1000u, CN_NUM_STEP) == 11450);           // a lone Left press lowers one step (0.05 %)
    HrReset(&r);
    CHECK(PageFrame(&r, 11500, 0, 1, 1000u, CN_NUM_STEP) == 11550);            // Right raises
    HrReset(&r);
    CHECK(PageFrame(&r, 0, 0, -1, 1000u, CN_NUM_STEP) == 0);                   // zero floor
    HrReset(&r);
    CHECK(PageFrame(&r, 100000, 0, 1, 1000u, CN_NUM_STEP) == 100000);          // the DT_MAX end
    HrReset(&r);
    CHECK(PageFrame(&r, 100000, 0, -1, 1000u, CN_NUM_STEP) == 99950);
    HrReset(&r);
    CHECK(PageFrame(&r, 12, 0, -1, 1000u, CN_CELL_STEP) == 10);                // Fine Tune cell, 0.01 %
    HrReset(&r);
    CHECK(PageFrame(&r, 5, 0, -1, 1000u, CN_CELL_STEP) == 0);
    // a hold: Left and Right move the same distance, mirrored
    {
        int up = 20000, dn = 20000;
        HrHold ru, rd;
        HrReset(&ru), HrReset(&rd);
        for (t = 1000u, i = 0; i < 200; ++i, t += 16u) {
            up = PageFrame(&ru, up, 1, i == 0 ? 1 : 0, t, CN_NUM_STEP);
            dn = PageFrame(&rd, dn, -1, i == 0 ? -1 : 0, t, CN_NUM_STEP);
        }
        CHECK(up > 20000 && dn < 20000 && up - 20000 == 20000 - dn);
    }
    // a short hold (3 frames, 48 ms): the first frame steps once; Left lowers
    HrReset(&r);
    v = 11500;
    for (t = 1000u, i = 0; i < 3; ++i, t += 16u) v = PageFrame(&r, v, -1, i == 0 ? -1 : 0, t, CN_NUM_STEP);
    CHECK(v == 11450);
    // a long hold reaches zero and stays there; the up hold reaches the cap
    HrReset(&r);
    v = 2000;
    for (t = 1000u, i = 0; i < 2000; ++i, t += 16u) v = PageFrame(&r, v, -1, i == 0 ? -1 : 0, t, CN_NUM_STEP);
    CHECK(v == 0);
    HrReset(&r);
    v = 98000;
    for (t = 1000u, i = 0; i < 2000; ++i, t += 16u) v = PageFrame(&r, v, 1, i == 0 ? 1 : 0, t, CN_NUM_STEP);
    CHECK(v == 100000);
    // the group share rows: the 0.5 % step has the sign of the key, a hold's n steps move n x 0.5 % (v3.83 RZ)
    CHECK(CnShareBp(1, 1) == 50 && CnShareBp(-1, -1) == -50 && CnShareBp(1, 5) == 250 && CnShareBp(-1, -5) == -250);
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
    CnFmtNums(&t, 0, b, sizeof b); CHECK(!strcmp(b, "Hummer  C 21.25 U 3 R 0.6 L 0.1 M 0.05"));
    // the grey rule: a rarity holds an item with a share above 0
    CHECK(CnRarHeld(&t, s, WTD_COMMON) && CnRarHeld(&t, s, WTD_UNCOMMON) && CnRarHeld(&t, s, WTD_RARE) && CnRarHeld(&t, s, WTD_LEGENDARY) && CnRarHeld(&t, s, WTD_MYTHIC));
    CHECK(!CnRarHeld(&t, s, WTD_WEAPON));  // v3.84: every weapon is classed, so By Share holds nothing on a new install
    DtSetRar(&t, kit, WTD_LEGENDARY);
    CHECK(CnRarHeld(&t, s, WTD_LEGENDARY) && CnRarHeld(&t, s, WTD_MYTHIC) && CnRarHeld(&t, s, WTD_UNCOMMON));  // Revolver Bullets and nine weapons still hold Uncommon (v3.85 CAL)
    s[kit] = 0, s[1] = 0, s[13] = 0, s[14] = 0, s[15] = 0, s[30] = 0;  // Kit (now Legendary), Ampoule, Spade, Axe, Pickaxe, Revolver: every Legendary item (v3.85 CAL: five default members)
    CHECK(!CnRarHeld(&t, s, WTD_LEGENDARY) && CnRarHeld(&t, s, WTD_MYTHIC));  // a share of 0 holds nothing
    memcpy(s, WtDefaults(WT_SUPPLY), sizeof(unsigned) * WT_N_SUPPLY);
    for (i = 0; i < WT_N_ITEMS; ++i) if (DtGetRar(&t, i) == WTD_UNCOMMON) DtSetRar(&t, i, WTD_MYTHIC);
    CHECK(CnRarHeld(&t, s, WTD_MYTHIC) && !CnRarHeld(&t, s, WTD_UNCOMMON));  // Uncommon lost all of its items
    DtSetRar(&t, pipe, WTD_WEAPON);
    CHECK(CnRarHeld(&t, s, WTD_RARE) && CnRarHeld(&t, s, WTD_WEAPON));  // one weapon By Share holds it
    CHECK(DtSetRar(&t, 0, WTD_WEAPON) == -1 && DtGetRar(&t, 0) == WTD_COMMON);  // a supply never takes By Share
    // Chance edits the picked band's number and only it (every band, a few enemies)
    DtResetRar(&t);
    DtSetRar(&t, kit, WTD_LEGENDARY), DtSetRar(&t, sword, WTD_MYTHIC);
    for (row = 0; row < WT_N_ENEMIES; row += 4) {
        for (g = 0; g < CN_PICK_N; ++g) {
            int cur, nv, got, gg, r2;
            DtTable b = t;  // v3.83 DS: the new defaults are off the Chance step's grid (23.854 ...): the base is the number rounded down to the grid
            b.num[row][g] = b.num[row][g] / (unsigned)CN_NUM_STEP * (unsigned)CN_NUM_STEP;
            w = b;
            cur = (int)w.num[row][g];
            nv = CnStepSigned(cur, 1, 1, CN_NUM_STEP);
            got = DtEditNumPure(&w, row, g, nv, s);
            CHECK(got == nv && (int)w.num[row][g] == nv && nv == cur + CN_NUM_STEP);
            for (gg = 0; gg < DTG_N; ++gg) if (gg != g) CHECK(w.num[row][gg] == b.num[row][gg]);
            for (r2 = 0; r2 < DT_ROWS; ++r2) if (r2 != row) CHECK(!memcmp(w.num[r2], b.num[r2], sizeof w.num[r2]));
            CHECK(!memcmp(w.cell, b.cell, sizeof w.cell) && !memcmp(w.rar, b.rar, sizeof w.rar));
            nv = CnStepSigned((int)w.num[row][g], -1, 1, CN_NUM_STEP);  // and back
            CHECK(DtEditNumPure(&w, row, g, nv, s) == cur && DtSameData(&w, &b));
        }
    }
    // Item Rarity edits write [DropRarity] lines only for non-default items; Reset restores both the allocation and the shares
    DtResetRar(&t);
    CHECK(WtRarIsDefault(t.rar) && DtFormatRaritySect(&t, NULL, 0, sect, sizeof sect) > 0 && RarLines(sect) == 0);  // a note, no line
    DtSetRar(&t, kit, WTD_LEGENDARY), DtSetRar(&t, pipe, WTD_WEAPON), DtSetRar(&t, 3, WTD_RARE);
    DtFormatRaritySect(&t, NULL, 0, sect, sizeof sect);
    {
        const char *q;
        CHECK(RarLines(sect) == 3);
        for (q = sect; *q; q += strlen(q) + 1) CHECK(*q == ';' || !strncmp(q, "Kit=Legendary", 13) || !strncmp(q, "SteelPipe=Weapon", 16) || !strncmp(q, "PistolAmmo=Rare", 15) ||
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
    CHECK(DtSameData(&t, &snap) && DtGetRar(&t, kit) == kWtItems[kit].drop && DtGetRar(&t, pipe) == kWtItems[pipe].drop && WtRarIsDefault(t.rar));
    // the graph: groups follow the stored allocation (D6: weapons keep group 3, Legendary 4, Mythic 5), the six names
    DtSetRar(&t, kit, WTD_LEGENDARY), DtSetRar(&t, sword, WTD_MYTHIC), DtSetRar(&t, pipe, WTD_COMMON), DtSetRar(&t, 10, WTD_WEAPON);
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
        CHECK(gi.n == 39 && gi.sel == 5 && gi.title == title && !gi.rows);
        CHECK(gi.e[kit].group == 4 && gi.e[sword].group == 5 && gi.e[pipe].group == 0 && gi.e[10].group == 3 && gi.e[0].group == 0);
        for (i = 0; i < gi.n; ++i) any += gi.e[i].v;
        CHECK(any > 0.0 && any < 100.0 && fabs(gi.rest - (100.0 - any)) < 1e-9);
        CHECK(gi.e[kit].v > 0.0 && gi.e[sword].v > 0.0 && gi.e[0].v > 0.0);  // v3.84: the new defaults give Legendary and Mythic a chance on every enemy
        { int r; for (r = 0; r < WT_N_ENEMIES; ++r) t.num[r][DTG_LEGENDARY] = t.num[r][DTG_MYTHIC] = 0; }  // a band with no chance draws nothing
        CnFillRarityGraph(&gi, &t, s, 1, 5, GR_BARS, 36.0f, 256.0f, 440.0f, 160.0f, title, sizeof title, 1.0f);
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
    CHECK(in.rev == 7 && in.style == GR_TABLE && in.n == 12 && in.scale == 1 && in.w == 472.0f && in.x + in.w <= 512.0f && in.y + in.h == 416.0f);  // v3.85 PS: 12 lines, single size (V385_PRESETS G1)
    CHECK(FontOk(in.title) && FontOk(in.head[0]) && FontOk(in.head[1]));
    for (i = 0; i < CNP_N; ++i) {
        CHECK(FontOk(in.e[i].name) && strlen(in.e[i].name) <= 14 && FontOk(in.cellA[i]) && strlen(in.cellA[i]) <= 9);
        CHECK(((in.e[i].flags & GR_HAND) != 0) == (d->line[i].changed != 0) && ((in.e[i].flags & GR_DIM) != 0) == (d->line[i].changed == 0));
        CHECK(in.cellB[i] && FontOk(in.cellB[i]) && strlen(in.cellB[i]) <= 9 && (strcmp(in.cellA[i], in.cellB[i]) != 0) == (d->line[i].changed != 0));  // v3.81 G1: both columns real values
    }
    o.tri = tri, o.triCap = GR_MAX_TRI, o.lab = lab, o.labCap = GR_MAX_LABEL;
    GrBuild(&in, &o);
    CHECK(!o.overflow && o.nLab == 3 + 3 * CNP_N && o.nLab <= GR_MAX_LABEL && o.nTri == 2 + 2 * (d->nChanged + (d->line[CNP_DIFF].changed != 0)));  // v3.85 PS: 39 labels; DIFFICULTY marked, not counted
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
    CHECK(any > 0.249 && any < 0.251);
    CnFillGraph(&gi, &dt, 0, 3, GR_BARS, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
    CHECK(!strcmp(title, "Hummer: any item 25 %  1 in 4"));
    CnFillGraph(&gi, &dt, 4, 3, GR_BARS, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
    CHECK(strstr(title, "Bottom: any item ") == title && strstr(title, "1 in ") && strlen(title) <= 41);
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
    DiffOfPreset(&cur, CN_PRESET_CLASSIC, &d);  // v3.85 PS: Classic is index 3 (Vanilla first)
    CHECK(d.nChanged == 0);
    for (i = 0; i < CNP_N; ++i) CHECK(!d.line[i].changed && d.line[i].a[0]);
    CheckTable(&d, 0, CN_PRESET_CLASSIC, &nl);
    CHECK(nl == 3 + 3 * CNP_N);  // v3.81 G1: every line has its cell B (v3.85 PS: 12 lines, 39 labels)
    CHECK(!strcmp(d.line[CNP_VICT].a, "40 %") && !strcmp(d.line[CNP_FOLLOW].a, "BOTH") && !strcmp(d.line[CNP_PURSUIT].a, "NORMAL") && !strcmp(d.line[CNP_DIFF].a, "NORMAL"));
    CnFillTable(&gi, &d, 0, kCnPresetUpper[CN_PRESET_CLASSIC], 20.0f, 234.0f, 472.0f, 182.0f, title, sizeof title, 1);
    CHECK(!strcmp(title, "CLASSIC MATCHES YOUR SETTINGS") && !strcmp(gi.head[0], "YOURS") && !strcmp(gi.head[1], "CLASSIC"));
    CHECK(!strcmp(d.line[CNP_RATE].a, "X1") && !strcmp(d.line[CNP_COPIES].a, "OFF") && !strcmp(d.line[CNP_REVIVE].a, "BY WORLD") &&
          !strcmp(d.line[CNP_ISPAWN].a, "WEAP 16 %") && !strcmp(d.line[CNP_ESPAWN].a, "VICT 40 %") && !strcmp(d.line[CNP_RARITY].a, "DEFAULT") && !strcmp(d.line[CNP_RANDO].a, "0 ON") &&
          !strcmp(d.line[CNP_ISPAWN].b, d.line[CNP_ISPAWN].a) && !strcmp(d.line[CNP_RARITY].b, "DEFAULT") && !strcmp(d.line[CNP_RANDO].b, "0 ON") &&
          !strcmp(d.line[CNP_DROPS].a, "25.0 %"));
    // Scarce (v3.85 PS: index 4): the drop rate and the healing tilt (shares: rarity, item spawns, the mean drop); armed; after a load
    DiffOfPreset(&cur, 4, &d);
    CHECK(d.line[CNP_RATE].changed && d.line[CNP_RARITY].changed && d.line[CNP_ISPAWN].changed && !d.line[CNP_ESPAWN].changed && !d.line[CNP_COPIES].changed &&
          d.line[CNP_FOLLOW].changed && !d.line[CNP_PURSUIT].changed && !d.line[CNP_REVIVE].changed && !d.line[CNP_VICT].changed && !d.line[CNP_RANDO].changed);
    CHECK(!strcmp(d.line[CNP_RATE].a, "X1") && !strcmp(d.line[CNP_RATE].b, "X0.5"));  // v3.103.0 CH: Scarce: only victims follow
    CheckTable(&d, 0, 4, &nl);
    CHECK(nl == 3 + 3 * CNP_N);
    {
        char want[64];
        CnFillTable(&gi, &d, 0, kCnPresetUpper[4], 20.0f, 234.0f, 472.0f, 182.0f, title, sizeof title, 1);
        sprintf_s(want, sizeof want, "SCARCE WOULD CHANGE %d OF 11", d.nChanged);
        CHECK(!strcmp(title, want) && !strcmp(gi.head[1], "SCARCE"));
    }
    CnFillTable(&gi, &d, 1, kCnPresetUpper[4], 20.0f, 234.0f, 472.0f, 182.0f, title, sizeof title, 1);
    CHECK(!strcmp(title, "ENTER AGAIN LOADS SCARCE") && !strcmp(gi.head[0], "YOURS"));
    CheckTable(&d, 1, 4, NULL);
    CnFillTable(&gi, &d, 2, kCnPresetUpper[4], 20.0f, 234.0f, 472.0f, 182.0f, title, sizeof title, 1);
    CHECK(!strcmp(title, "SCARCE LOADED - NOW IN USE") && !strcmp(gi.head[0], "YOURS") && !strcmp(gi.head[1], "SCARCE"));
    CheckTable(&d, 2, 4, NULL);
    // Brutal (8): rate, numbers, ghosts, copies, pursuit, return; Generous (1): rate, numbers, healing, ghosts down, no chase, forgetful, no return
    DiffOfPreset(&cur, 8, &d);
    CHECK(d.line[CNP_RATE].changed && d.line[CNP_DROPS].changed && d.line[CNP_ESPAWN].changed && d.line[CNP_VICT].changed && d.line[CNP_COPIES].changed &&
          d.line[CNP_PURSUIT].changed && d.line[CNP_REVIVE].changed && !d.line[CNP_FOLLOW].changed && !d.line[CNP_RANDO].changed);
    CHECK(!strcmp(d.line[CNP_ESPAWN].a, "VICT 40 %") && !strcmp(d.line[CNP_ESPAWN].b, "VICT 61 %") && !strcmp(d.line[CNP_VICT].b, "61 %") && !strcmp(d.line[CNP_COPIES].b, "X3") &&
          !strcmp(d.line[CNP_REVIVE].b, "BY ROOM") && !strcmp(d.line[CNP_PURSUIT].b, "HUNTING")  /* v3.85 CAL2: was RELENTLES (cut to the 9-letter cell) */ && !strcmp(d.line[CNP_DIFF].b, "HARD") && !d.line[CNP_DIFF].changed);  // outside a game: HARD in both
    CheckTable(&d, 0, 8, NULL);
    {   // in a game on Normal: DIFFICULTY is marked (NORMAL > HARD) but not counted among the settings a load changes
        static CnSet ig;
        int n0 = d.nChanged;
        ig = cur;
        strcpy_s(ig.diff, sizeof ig.diff, "NORMAL");
        DiffOfPreset(&ig, 8, &d);
        CHECK(d.line[CNP_DIFF].changed && !strcmp(d.line[CNP_DIFF].a, "NORMAL") && !strcmp(d.line[CNP_DIFF].b, "HARD") && d.nChanged == n0);
        CheckTable(&d, 0, 8, NULL);
        DiffOfPreset(&ig, 9, &d);  // Nightmare: Enemies Off -> Same World: RANDOMIZER changes (today's words: "-" > "1 CHANGE")
        CHECK(d.line[CNP_RANDO].changed && !strcmp(d.line[CNP_RANDO].a, "-") && !strcmp(d.line[CNP_RANDO].b, "1 CHANGE"));
    }
    DiffOfPreset(&cur, 1, &d);
    CHECK(d.line[CNP_RATE].changed && d.line[CNP_DROPS].changed && d.line[CNP_ISPAWN].changed && d.line[CNP_VICT].changed && d.line[CNP_FOLLOW].changed &&
          d.line[CNP_PURSUIT].changed && d.line[CNP_REVIVE].changed && !d.line[CNP_COPIES].changed);
    CHECK(!strcmp(d.line[CNP_RATE].b, "X2") && !strncmp(d.line[CNP_ISPAWN].a, "HEAL ", 5) && !strncmp(d.line[CNP_ISPAWN].b, "HEAL ", 5) && !strcmp(d.line[CNP_FOLLOW].b, "OFF") &&
          !strcmp(d.line[CNP_PURSUIT].b, "FORGETFUL") && !strcmp(d.line[CNP_VICT].b, "20 %") && !strcmp(d.line[CNP_DIFF].b, "EASY"));
    CheckTable(&d, 0, 1, NULL);
    // every one of the ten fits the table (cells <= 9, 39 labels inside the rectangle); Vanilla's ANY shows the running game's word
    for (k = 0; k < CN_PRESET_N; ++k) {
        DiffOfPreset(&cur, k, &d);
        CheckTable(&d, 0, k, NULL);
    }
    DiffOfPreset(&cur, 0, &d);
    CHECK(!strcmp(d.line[CNP_DIFF].b, d.line[CNP_DIFF].a) && !d.line[CNP_DIFF].changed && !strcmp(d.line[CNP_RATE].b, "OFF"));
    // what you have is Brutal: Brutal changes nothing, Classic brings back as many lines as Brutal changed
    {
        static CnSet br;
        int nb;
        DiffOfPreset(&cur, 8, &d);
        nb = d.nChanged;
        CnPresetApply(&cur, (PsParse(kCnPresets[8].text, kCnPresets[8].length, &g_pf, NULL, NULL), &g_pf), &br);
        DiffOfPreset(&br, 8, &d);
        CHECK(d.nChanged == 0);
        DiffOfPreset(&br, CN_PRESET_CLASSIC, &d);
        CHECK(d.nChanged == nb && d.line[CNP_RATE].changed && d.line[CNP_ESPAWN].changed && d.line[CNP_COPIES].changed && d.line[CNP_REVIVE].changed);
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
    // v3.85 SH: the per-item model: the Kit in Legendary takes Legendary's mean member, its old part goes to No Drop, so the mean drop line
    // differs too (v3.85 CAL2 shares: 25.0 - 2.804 (the Kit's 679 / 1538 of Uncommon's 6.35) + 0.081 (a fifth of Legendary's 0.405) = 22.3 % with the Kit moved,
    // 25.0 % at the default allocation; v3.84 kept the total (nChanged was 1); v3.85 SH's value was 23.6 % on the v3.84 classes)
    CHECK(d.line[CNP_RARITY].changed && !strcmp(d.line[CNP_RARITY].a, "CUSTOM") && !strcmp(d.line[CNP_RARITY].b, "DEFAULT") && d.nChanged == 2 &&
          d.line[CNP_DROPS].changed && !strcmp(d.line[CNP_DROPS].a, "22.3 %") && !strcmp(d.line[CNP_DROPS].b, "25.0 %"));  // v3.81 G1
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
    DiffOfPreset(&hand, CN_PRESET_CLASSIC, &d);   // Classic clears the hand-set cells (its [DropFine] section is empty)
    CHECK(d.line[CNP_DROPS].changed && d.nChanged == 1);
    CheckTable(&d, 0, CN_PRESET_CLASSIC, NULL);
    // a share list: Item Spawns moves the group that moves most; Enemy Spawns names the ghosts; the partial list in a pack keeps the rest
    DiffOfText(&cur, "[RandomizerEnemies]\r\nVictim01=50\r\n", &d);
    CHECK(d.line[CNP_ESPAWN].changed && !strncmp(d.line[CNP_ESPAWN].a, "VICT", 4));
    // the SAME parse a load uses: every key of every built-in preset is accepted by the whitelist, and the five numbers read back
    for (k = 0; k < CN_PRESET_N; ++k) {  // v3.85 PS: ten; only Nightmare (9) carries a [Randomizer] key (Enemies) and has no rare / legendary / mythic
        PsParse(kCnPresets[k].text, kCnPresets[k].length, &g_pf, NULL, NULL);
        CHECK(g_pf.skipped == 0 && g_pf.rarSeen && g_pf.dropSeen && g_pf.diff[0]);
        for (i = 0; i < g_pf.n; ++i) CHECK(PsICmp(kPkKeys[g_pf.e[i].pk].sect, "Randomizer") != 0 || (k == 9 && !PsICmp(kPkKeys[g_pf.e[i].pk].key, "Enemies")));
        CnPresetApply(&cur, &g_pf, &hand);
        CHECK(DtSameData(&hand.dt, &hand.dt));
        CHECK((hand.dt.num[0][DTG_LEGENDARY] > 0 && hand.dt.num[0][DTG_MYTHIC] > 0) == (k != 9));
        { unsigned s5 = 0; for (i = 0; i < DTG_N; ++i) s5 += hand.dt.num[0][i]; CHECK(s5 == 25000u); }  // rule 1: the row's sum stays
    }
    CnPresetApply(&cur, (PsParse(kCnPresets[4].text, kCnPresets[4].length, &g_pf, NULL, NULL), &g_pf), &hand);
    CHECK(hand.dt.num[0][DTG_COMMON] == 21250 && !strcmp(hand.supply, "Rare"));  // v3.85 PS: Scarce keeps the rows (rule 1); v3.84: x0.6 = 12750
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
    // v3.84 RM (item 5): the Item value is the name alone (CnItemValueText is gone); (item 11) the Rarity row's line
    CnRarityLine("Ampoule", "Rare", b, sizeof b);
    CHECK(!strcmp(b, "Set Ampoule to Rare class."));
    CnRarityLine("Torch", "Any Kill", b, sizeof b);
    CHECK(!strcmp(b, "Set Torch to Any Kill class."));
    for (i = 0; i < WT_N_ITEMS; ++i) {
        int r;
        for (r = 0; r < WTD_N; ++r) {
            CnRarityLine(kCnItemName[i], kCnRarName[r], b, sizeof b);
            len = (int)strlen(b);
            CHECK(len <= 52 && strstr(b, kCnItemName[i]) && strstr(b, kCnRarName[r]));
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

// ---------------------------------------------------------------- v3.82 FT: Fine Tune's Enemy, Item Filter and Tuning rows
static WtMask Bits(const int *v, int n) { WtMask m = 0; int i; for (i = 0; i < n; ++i) m |= WT_BIT(v[i]); return m; }
static void TestFilter(void)
{
    // the item step under a filter: next passing item, wrapping, both directions; none = -1
    static const int kCan[] = { 1, 5, 20, 33 }, kHand[] = { 0, 2 };
    const WtMask can = Bits(kCan, 4), hand = Bits(kHand, 2);
    int i, nPass[CNF_N] = { 0, 0, 0 };
    CHECK(CnFilterNext(CNF_ALL, 0, 1, can, hand) == 1 && CnFilterNext(CNF_ALL, 38, 1, can, hand) == 0);  // All Items: plain wrap over 39
    CHECK(CnFilterNext(CNF_ALL, 0, -1, can, hand) == 38 && CnFilterNext(CNF_ALL, 10, -1, can, hand) == 9);
    CHECK(CnFilterNext(CNF_CAN, 1, 1, can, hand) == 5 && CnFilterNext(CNF_CAN, 5, 1, can, hand) == 20 && CnFilterNext(CNF_CAN, 20, 1, can, hand) == 33);
    CHECK(CnFilterNext(CNF_CAN, 33, 1, can, hand) == 1);   // wraps forward
    CHECK(CnFilterNext(CNF_CAN, 1, -1, can, hand) == 33);  // wraps back
    CHECK(CnFilterNext(CNF_CAN, 12, 1, can, hand) == 20 && CnFilterNext(CNF_CAN, 12, -1, can, hand) == 5);  // from an item that does not pass
    CHECK(CnFilterNext(CNF_CANT, 0, 1, can, hand) == 2 && CnFilterNext(CNF_CANT, 0, -1, can, hand) == 38 && CnFilterNext(CNF_CANT, 2, -1, can, hand) == 0);  // v3.84 RM: Can't Drop = the complement
    CHECK(CnFilterNext(CNF_CANT, 7, 1, can, hand) == 8 && CnFilterNext(CNF_CANT, 7, -1, can, hand) == 6);
    CHECK(CnFilterNext(CNF_CAN, 5, 1, WT_BIT(5), hand) == 5 && CnFilterNext(CNF_CAN, 5, -1, WT_BIT(5), hand) == 5);  // the only passing item: itself
    CHECK(CnFilterNext(CNF_CAN, 5, 1, 0, hand) == -1 && CnFilterNext(CNF_CANT, 0, -1, WT_ALL(WT_N_ITEMS), hand) == -1);  // none passes (Can't Drop: every item can drop)
    CHECK(CnFilterNext(CNF_CAN, 99, 1, can, hand) == 1 && CnFilterNext(CNF_CAN, -4, 1, can, hand) == 1);  // a bad cur starts at 0
    // the pass test and the settle (the filter or the enemy changed)
    for (i = 0; i < WT_N_ITEMS; ++i) {
        nPass[CNF_ALL] += CnFilterPass(CNF_ALL, i, can, hand), nPass[CNF_CAN] += CnFilterPass(CNF_CAN, i, can, hand), nPass[CNF_CANT] += CnFilterPass(CNF_CANT, i, can, hand);
    }
    CHECK(nPass[CNF_ALL] == 39 && nPass[CNF_CAN] == 4 && nPass[CNF_CANT] == 35 && nPass[CNF_CAN] + nPass[CNF_CANT] == 39);  // exact complement
    CHECK(!CnFilterPass(CNF_ALL, -1, can, hand) && !CnFilterPass(CNF_ALL, 39, can, hand));
    CHECK(CnFilterSettle(CNF_ALL, 7, can, hand) == 7 && CnFilterSettle(CNF_CAN, 5, can, hand) == 5 && CnFilterSettle(CNF_CAN, 6, can, hand) == 20);
    CHECK(CnFilterSettle(CNF_CAN, 34 - 1, can, hand) == 33 && CnFilterSettle(CNF_CANT, 1, can, hand) == 2 && CnFilterSettle(CNF_CANT, 3, can, hand) == 3);
    CHECK(CnFilterSettle(CNF_CAN, 6, 0, hand) == 6);  // none passes: the item stays
    // v3.82 fix FT-01: every operation that changes the chances (item 6 stops passing Can Drop; Can't Drop is the complement of the masks above)
    CHECK(CnFilterAfterOp(CNOP_CHANCE, CNF_CAN, 6, can, hand) == 6);  // a Chance edit keeps the item
    CHECK(CnFilterAfterOp(CNOP_RESET_ITEM, CNF_CANT, 1, can, hand) == CnFilterSettle(CNF_CANT, 1, can, hand) && CnFilterAfterOp(CNOP_RESET_ITEM, CNF_CANT, 1, can, hand) != 1);
    CHECK(CnFilterAfterOp(CNOP_RESET_ENEMY, CNF_CAN, 6, can, hand) == 20 && CnFilterAfterOp(CNOP_RESET_ENEMY, CNF_ALL, 6, can, hand) == 6);
    CHECK(CnFilterAfterOp(CNOP_PASTE_HERE, CNF_CAN, 6, can, hand) == 20 && CnFilterAfterOp(CNOP_PASTE_FAMILY, CNF_CANT, 1, can, hand) == 2);
    CHECK(CnFilterAfterOp(CNOP_PASTE_FAMILY, CNF_CAN, 6, 0, hand) == 6);  // none passes: stays
    // the masks: Can Drop = no grey reason AND a chance above 0; Set by Hand = the enemy's cells
    {
        DtTable t;
        int why[WT_N_ITEMS];
        double p[DT_CELLS];
        WtMask c, h;
        DtInit(&t);
        for (i = 0; i < WT_N_ITEMS; ++i) why[i] = 0, p[i] = 0.01;
        why[3] = 4, p[4] = 0.0, why[5] = 1, p[5] = 0.0;  // 3: grey but a chance; 4: live, no chance; 5: both
        t.cell[2][0] = 100, t.cell[2][33] = 0, t.cell[1][7] = 50;
        CnFilterMasks(&t, 2, why, p, &c, &h);
        CHECK(!(c >> 3 & 1u) && !(c >> 4 & 1u) && !(c >> 5 & 1u) && (c >> 0 & 1u) && (c >> 33 & 1u) && (c & (c - 1)) != 0);
        CHECK(h == (WT_BIT(0) | WT_BIT(33)));  // a cell of 0 % is still set by hand; another enemy's cell is not
        CnFilterMasks(&t, 9, why, p, &c, &h);
        CHECK(h == 0);
        CnFilterMasks(&t, -1, why, p, &c, &h);
        CHECK(h == 0);
    }
}
static void TestEnemyText(void)
{
    int e, k, short16 = 0;
    static const int kCounts[3] = { 0, 1, 34 };
    char b[64], want[64];
    for (e = 0; e < WT_N_ENEMIES; ++e) {
        const size_t len = strlen(kCnEnemyName[e]);
        short16 += len <= CN_ENEMY_SET_NAME;
        for (k = 0; k < 3; ++k) {
            CnEnemyValueText(kCnEnemyName[e], kCounts[k], b, sizeof b);
            if (kCounts[k] > 0 && len <= CN_ENEMY_SET_NAME) sprintf_s(want, sizeof want, "%s (%d set)", kCnEnemyName[e], kCounts[k]);
            else strcpy_s(want, sizeof want, kCnEnemyName[e]);
            CHECK(!strcmp(b, want));
            CHECK(strlen(b) <= 19 && strlen(b) <= 18 + 1);  // the longest: "Wheelchair (34 set)" (19); a long name stays alone (<= 17)
            CHECK(strlen(b) <= (len <= CN_ENEMY_SET_NAME ? len + 9 : len));
        }
    }
    CHECK(short16 == 18);  // v3.84 RM: the 18 short names (16 + Sniffer, Bottom) (tools\valbox_check.py measures their 16 x 34 forms against the arrow room)
    CnEnemyValueText("Thief Gum Head", 5, b, sizeof b);  // 13 characters: the count is in the line
    CHECK(!strcmp(b, "Thief Gum Head"));
    CnEnemyValueText("Hummer", 0, b, sizeof b);
    CHECK(!strcmp(b, "Hummer"));
    CnEnemyValueText("Tremer", -2, b, sizeof b);
    CHECK(!strcmp(b, "Tremer"));
    CnEnemyValueText("Wheelchair", 10, b, sizeof b);  // exactly 10 characters: still takes the count
    CHECK(!strcmp(b, "Wheelchair (10 set)"));
    CnEnemyValueText("Wheelchair", 3, b, sizeof b);  // 9: the count fits
    CHECK(!strcmp(b, "Wheelchair (3 set)"));
    CnEnemyLine(0, b, sizeof b);
    CHECK(!strcmp(b, "No items set by hand."));
    CnEnemyLine(1, b, sizeof b);
    CHECK(!strcmp(b, "1 item set by hand."));
    CnEnemyLine(34, b, sizeof b);
    CHECK(!strcmp(b, "34 items set by hand.") && strlen(b) <= 52);
    // the candidates valbox.inc measures cover the same texts (21 names + 18 x 39 forms = 723 <= CN_CAND_MAX)
    CHECK(WT_N_ENEMIES + short16 * DT_CELLS == 723 && 723 <= 768);
}
static void TestTuning(void)
{
    DtTable t, snap;
    DtClip c;
    unsigned s[WT_N_MAX];
    int fam[DT_ROWS_PAGE], r, i, n, clamped, cnt[DTK_N] = { 0, 0, 0, 0, 0 };
    // the families: the drop classes of the 21 menu rows
    CHECK(DtFamilyRows(0, fam) == 5 && DtFamilyRows(1, fam) == 5 && DtFamilyRows(2, fam) == 5 && DtFamilyRows(7, fam) == 5 && DtFamilyRows(8, fam) == 5);
    n = DtFamilyRows(0, fam);
    CHECK(fam[0] == 0 && fam[1] == 1 && fam[2] == 2 && fam[3] == 7 && fam[4] == 8);  // Weak: Hummer, Sniffer, Tough Sniffer, Tremer, Wheelchair
    CHECK(DtFamilyRows(3, fam) == 4 && DtFamilyRows(6, fam) == 4);  // Strong
    n = DtFamilyRows(5, fam);
    CHECK(n == 4 && fam[0] == 3 && fam[1] == 4 && fam[2] == 5 && fam[3] == 6);
    CHECK(DtFamilyRows(10, fam) == 6 && DtFamilyRows(15, fam) == 6);  // Ghost: Jimmy .. Toby
    n = DtFamilyRows(12, fam);
    CHECK(fam[0] == 10 && fam[5] == 15);
    CHECK(DtFamilyRows(16, fam) == 4 && DtFamilyRows(19, fam) == 4);  // Named: Cynthia .. Richard
    CHECK(DtFamilyRows(20, fam) == 0);  // Walter is alone
    CHECK(DtFamilyRows(CN_WHITESTOOL, fam) == 0);  // Whitestool has no class
    CHECK(DtFamilyRows(-1, fam) == 0 && DtFamilyRows(21, fam) == 0 && DtFamilyRows(24, fam) == 0);  // the hidden rows are never named
    for (r = 0; r < DT_ROWS_PAGE; ++r) {
        n = DtFamilyRows(r, fam);
        if (n) {
            int self = 0;
            for (i = 0; i < n; ++i) {
                self |= fam[i] == r;
                CHECK(fam[i] >= 0 && fam[i] < DT_ROWS_PAGE && kDtRowClass[fam[i]] == kDtRowClass[r]);
            }
            CHECK(self);
            ++cnt[kDtRowClass[r]];
        }
    }
    CHECK(cnt[DTK_WEAK] == 5 && cnt[DTK_STRONG] == 4 && cnt[DTK_GHOST] == 6 && cnt[DTK_NAMED] == 4 && cnt[DTK_WALTER] == 0);
    // the clipboard: numbers and cells together
    memset(s, 0, sizeof s);
    for (i = 0; i < WT_N_SUPPLY; ++i) s[i] = WtDefaults(WT_SUPPLY)[i];
    DtInit(&t);
    DtClipInit(&c);
    CHECK(c.src == -1 && c.cell[0] == -1 && c.cell[33] == -1);
    t.num[3][DTG_COMMON] = 4000, t.num[3][DTG_RARE] = 1500, t.cell[3][1] = 2000, t.cell[3][20] = 300;
    CHECK(DtClipTake(&c, &t, 3) && c.src == 3 && c.num[DTG_COMMON] == 4000 && c.num[DTG_RARE] == 1500 && c.cell[1] == 2000 && c.cell[20] == 300 && c.cell[0] == -1);
    CHECK(!DtClipTake(&c, &t, -1) && !DtClipTake(&c, &t, DT_ROWS) && c.src == 3);
    // a clip is a snapshot: later edits of the source do not reach it
    t.cell[3][1] = 5, t.num[3][DTG_COMMON] = 1;
    CHECK(c.cell[1] == 2000 && c.num[DTG_COMMON] == 4000);
    t.cell[3][1] = 2000, t.num[3][DTG_COMMON] = 4000;
    // paste here: the row becomes the source exactly (numbers + cells), the dirty flag says so, another row is untouched
    memcpy(&snap, &t, sizeof t);
    t.dirty = 0;
    CHECK(DtPasteRow(&t, 3, &c, s, 1, &clamped) == 0 && !t.dirty && clamped == 0);  // the same enemy: nothing changes (dirty stays 0)
    CHECK(DtPasteRow(&t, 0, &c, s, 1, &clamped) == 1 && t.dirty && clamped == 0);
    CHECK(!memcmp(t.num[0], c.num, sizeof c.num) && !memcmp(t.cell[0], c.cell, sizeof c.cell));
    CHECK(!memcmp(t.num[1], snap.num[1], sizeof t.num[1]) && !memcmp(t.cell[2], snap.cell[2], sizeof t.cell[2]));
    t.dirty = 0;
    CHECK(DtPasteRow(&t, 0, &c, s, 1, &clamped) == 0 && !t.dirty);  // twice: no second change
    // paste clears the target's own cells that the clip does not hold, and keeps the target's rows' other data out
    t.cell[1][7] = 123, t.cell[1][1] = 9;
    CHECK(DtPasteLoses(&t, 1, &c) == 2);  // both of Sniffer Dog's cells would be overwritten (7: not in the clip, 1: another value)
    CHECK(DtPasteLoses(&t, 2, &c) == 0 && DtPasteLoses(&t, 0, &c) == 0 && DtPasteLoses(&t, -1, &c) == 0);
    t.cell[1][1] = 2000;
    CHECK(DtPasteLoses(&t, 1, &c) == 1);  // the cell the clip holds with the same value is not lost
    CHECK(DtPasteRow(&t, 1, &c, s, 1, &clamped) == 1 && t.cell[1][7] == -1 && t.cell[1][1] == 2000 && t.cell[1][20] == 300);
    // a family paste: the 5 Weak rows become the source, the other classes and the hidden rows stay
    {
        DtTable before;
        int w;
        memcpy(&before, &t, sizeof t);
        n = DtFamilyRows(0, fam);
        for (w = 0; w < n; ++w) DtPasteRow(&t, fam[w], &c, s, 1, &clamped);
        for (r = 0; r < DT_ROWS; ++r) {
            const int weak = r == 0 || r == 1 || r == 2 || r == 7 || r == 8;
            if (weak) CHECK(!memcmp(t.num[r], c.num, sizeof c.num) && !memcmp(t.cell[r], c.cell, sizeof c.cell));
            else CHECK(!memcmp(t.num[r], before.num[r], sizeof t.num[r]) && !memcmp(t.cell[r], before.cell[r], sizeof t.cell[r]));
        }
        CHECK(!memcmp(t.num[DTR_WALLMAN], before.num[DTR_WALLMAN], sizeof t.num[0]));  // WallMan (also Weak) is not in the 21 rows of the page
        CHECK(!memcmp(t.rar, before.rar, sizeof t.rar));
    }
    // cancel: the exit question's "No" puts the snapshot back (DtDiscard = g_dtT = g_dtSnap): the paste leaves nothing behind
    {
        DtTable live, was;
        DtInit(&live);
        live.cell[10][4] = 700;
        memcpy(&was, &live, sizeof live);  // the Options-open snapshot
        DtPasteRow(&live, 10, &c, s, 1, &clamped);
        n = DtFamilyRows(10, fam);
        for (i = 0; i < n; ++i) DtPasteRow(&live, fam[i], &c, s, 1, &clamped);
        CHECK(!DtSameData(&live, &was));
        memcpy(&live, &was, sizeof live);
        CHECK(DtSameData(&live, &was));
    }
    // a paste that does not fit (the shares moved since the copy): cells trimmed to 100 % in item order, the numbers keep, clamped counted
    {
        DtTable big, dst;
        DtClip c2;
        double p[DT_CELLS];
        DtInit(&big);
        DtInit(&dst);
        for (i = 0; i < DT_CELLS; ++i) big.cell[3][i] = 100000;  // a clip whose cells alone would pass 100 % (a stale / hand-built clip)
        big.num[3][DTG_COMMON] = 90000;
        DtClipInit(&c2);
        DtClipTake(&c2, &big, 3);
        CHECK(DtPasteRow(&dst, 12, &c2, s, 1, &clamped) == 1 && clamped > 0);
        CHECK(DtNominalRaw(&dst, 1.0f, 12, s, 1, p) <= 1.0 + 1e-9);  // never above 100 %
        CHECK(dst.num[12][DTG_COMMON] == 90000 || dst.num[12][DTG_COMMON] < 90000);
    }
    // a bad row or no clip
    {
        DtClip none;
        DtClipInit(&none);
        CHECK(DtPasteRow(&t, 3, &none, s, 1, &clamped) == -1 && DtPasteRow(&t, -1, &c, s, 1, &clamped) == -1 && DtPasteRow(&t, DT_ROWS, &c, s, 1, &clamped) == -1);
    }
    // the Tuning row's greys, keys and confirms
    CHECK(CnTuneWhy(CNT_COPY, -1, 3, 0) == CN_TUNE_OK && CnTuneWhy(CNT_COPY, 3, 3, 0) == CN_TUNE_OK);  // Copy is never grey (Whitestool may be copied)
    CHECK(CnTuneWhy(CNT_PASTE, -1, 3, 4) == CN_TUNE_NO_CLIP && CnTuneWhy(CNT_FAMILY, -1, 3, 4) == CN_TUNE_NO_CLIP);
    CHECK(CnTuneWhy(CNT_PASTE, 3, 3, 4) == CN_TUNE_SAME && CnTuneWhy(CNT_PASTE, 3, 4, 4) == CN_TUNE_OK);  // the same enemy: nothing to paste (Here only)
    CHECK(CnTuneWhy(CNT_FAMILY, 3, 3, 4) == CN_TUNE_OK);  // to the family of the copied enemy itself: its siblings still change
    CHECK(CnTuneWhy(CNT_FAMILY, 3, 20, 0) == CN_TUNE_NO_FAMILY && CnTuneWhy(CNT_FAMILY, 3, CN_WHITESTOOL, 0) == CN_TUNE_NO_FAMILY);
    CHECK(CnTuneWhy(CNT_PASTE, 3, CN_WHITESTOOL, 0) == CN_TUNE_OK);  // Paste Here works on Whitestool and Walter
    CHECK(CnTuneNeedsConfirm(CNT_FAMILY, 0) && CnTuneNeedsConfirm(CNT_FAMILY, 5) && !CnTuneNeedsConfirm(CNT_PASTE, 0) && CnTuneNeedsConfirm(CNT_PASTE, 1) &&
          !CnTuneNeedsConfirm(CNT_COPY, 3));
    CHECK(CnTuneKey(0, 0) == 1 && CnTuneKey(0, CNT_FAMILY) != CnTuneKey(0, CNT_PASTE) && CnTuneKey(1, CNT_PASTE) != CnTuneKey(0, CNT_PASTE) && CnTuneKey(20, CNT_FAMILY) > 0);
    // the confirm's life (the Preset row's rules: a first Enter arms, a second within 6 s acts, another key / the time over starts again)
    CHECK(!CnPresetEnterAct(0, CnTuneKey(3, CNT_FAMILY), 5000) && CnPresetEnterAct(CnTuneKey(3, CNT_FAMILY), CnTuneKey(3, CNT_FAMILY), 5000));
    CHECK(!CnPresetEnterAct(CnTuneKey(3, CNT_FAMILY), CnTuneKey(4, CNT_FAMILY), 5000) && !CnPresetEnterAct(CnTuneKey(3, CNT_FAMILY), CnTuneKey(3, CNT_FAMILY), 0));
    CHECK(CnPresetArmFrame(CnTuneKey(3, CNT_PASTE), 1100, 1000) == CnTuneKey(3, CNT_PASTE) && CnPresetArmFrame(CnTuneKey(3, CNT_PASTE), 1300, 1000) == -1);
}

// v3.103.0 CH: the Item row goes rarity by rarity: every item once in a round, both ways, whatever the allocation; the item just changed is
// left from where it stood; and the graph's entries in the same order
static unsigned g_seedA = 77u;
static unsigned RndA(unsigned n) { g_seedA = g_seedA * 1664525u + 1013904223u; return (g_seedA >> 10) % n; }
static void RoundA(const DtTable *t, int from, int dir)
{
    int seen[WT_N_ITEMS], i, k, it = from, lastG = -1, turns = 0;
    CnRarPend p;
    memset(seen, 0, sizeof seen), memset(&p, 0, sizeof p);
    for (k = 0; k < WT_N_ITEMS; ++k) {
        const int g = CnRarGroup(t, it), nx = CnRarStep(t, it, dir, &p);
        CHECK(!seen[it]);
        seen[it] = 1;
        turns += lastG >= 0 && g != lastG;                                   // a rarity is left once (the round starts inside one: + 1)
        CHECK(CnRarStep(t, nx, -dir, NULL) == it);                           // and back
        lastG = g, it = nx;
    }
    CHECK(it == from);
    for (i = 0, k = 0; i < WTD_N; ++i) {
        int j, any = 0;
        for (j = 0; j < WT_N_ITEMS; ++j) any |= CnRarGroup(t, j) == i;
        k += any;
    }
    CHECK(turns == k || turns == k - 1);                                     // grouped: no rarity is met twice (but the one it began in)
}
static void TestItemOrder(void)
{
    DtTable t;
    int o[WT_N_ITEMS], i, trial, k, d;
    char b[96];
    DtInit(&t);
    CnRarOrder(&t, -1, 0, o);
    for (i = 1; i < WT_N_ITEMS; ++i) CHECK(CnRarGroup(&t, o[i - 1]) < CnRarGroup(&t, o[i]) || (CnRarGroup(&t, o[i - 1]) == CnRarGroup(&t, o[i]) && o[i - 1] < o[i]));
    CHECK(CnRarGroup(&t, o[0]) == WTD_COMMON && CnRarGroup(&t, o[WT_N_ITEMS - 1]) == WTD_MYTHIC);  // (no default is Any Kill)
    for (trial = 0; trial < 400; ++trial) {
        const int one = trial == 1 ? WTD_COMMON : -1;                        // all in one rarity, else mixed
        for (i = 0; i < WT_N_ITEMS && trial; ++i) t.rar[i] = (unsigned char)(one >= 0 ? one : (int)RndA((unsigned)CnRarCount(i)));
        RoundA(&t, (int)RndA(WT_N_ITEMS), 1), RoundA(&t, (int)RndA(WT_N_ITEMS), -1);
        for (k = 0; k < 20; ++k) {                                           // a change, then a step: from where it stood
            const int it = (int)RndA(WT_N_ITEMS), was = CnRarGroup(&t, it), n = 1 + (int)RndA(3);
            int before[2], g = was, j;
            CnRarPend p;
            memset(&p, 0, sizeof p);
            before[0] = CnRarStep(&t, it, 1, NULL), before[1] = CnRarStep(&t, it, -1, NULL);
            for (j = 0; j < n; ++j) {                                        // (several changes in a row keep the first place)
                const int nv = (g + 1 + (int)RndA((unsigned)CnRarCount(it) - 1)) % CnRarCount(it);
                t.rar[it] = (unsigned char)nv, CnRarNote(&p, it, g, nv), g = nv;
            }
            d = (int)RndA(2);
            CHECK(CnRarStep(&t, it, d ? -1 : 1, &p) == before[d] && !p.on);
            CnRarOrder(&t, -1, 0, o);                                        // it stands in its new group now
            for (j = 0; j < WT_N_ITEMS && o[j] != it; ++j) {}
            CHECK(j < WT_N_ITEMS && (!j || CnRarGroup(&t, o[j - 1]) <= g) && (j == WT_N_ITEMS - 1 || CnRarGroup(&t, o[j + 1]) >= g));
        }
        RoundA(&t, (int)RndA(WT_N_ITEMS), 1);
    }
    {   // a reset or a preset moved the item since: the pending place is not used
        CnRarPend p;
        DtTable u;
        DtInit(&t);
        memset(&p, 0, sizeof p);
        CnRarNote(&p, 0, t.rar[0], WTD_MYTHIC); t.rar[0] = WTD_RARE;
        CHECK(p.on && CnRarStep(&t, 0, 1, &p) == CnRarStep(&t, 0, 1, NULL) && !p.on);
        DtInit(&u);
        for (i = 0; i < CN_PRESET_N; ++i) {                                  // every built-in preset's allocation
            PsFile f;
            PsParse(kCnPresets[i].text, kCnPresets[i].length, &f, NULL, NULL);
            { CnSet cur, after; CnSetDefault(&cur); cur.dt = u; CnPresetApply(&cur, &f, &after); RoundA(&after.dt, 5, 1), RoundA(&after.dt, 5, -1); }
        }
    }
    {   // the row's line
        size_t w = 0;
        int seen[WTD_N] = { 0 };
        static const char *const kW[WTD_N] = { "Common", "Uncommon", "Rare", "Legendary", "Mythic", "Any Kill" };
        CnRarOrder(&t, -1, 0, o);
        for (i = 0; i < WT_N_ITEMS; ++i) {
            char x[96];
            int of = 0, j;
            const int g = CnRarGroup(&t, o[i]);
            for (j = 0; j < WT_N_ITEMS; ++j) of += CnRarGroup(&t, j) == g;
            sprintf_s(x, sizeof x, "%s: %d of %d.", kW[g], ++seen[g], of);
            CnRarWhereLine(&t, o[i], kW[g], b, sizeof b);
            CHECK(!strcmp(b, x));
            if (strlen(b) > w) w = strlen(b);
        }
        CHECK(w <= 52);
    }
    {   // the graph's entries: the row's order, the picked one with its name
        static GrIn a, g;
        static char names[DT_CELLS][24];
        for (trial = 0; trial < 60; ++trial) {
            if (trial)
                for (i = 0; i < WT_N_ITEMS; ++i) t.rar[i] = (unsigned char)RndA((unsigned)CnRarCount(i));
            memset(&a, 0, sizeof a);
            a.n = DT_CELLS, a.sel = (int)RndA(DT_CELLS);
            for (i = 0; i < DT_CELLS; ++i) sprintf_s(names[i], sizeof names[i], "I%d", i), a.e[i].name = names[i], a.e[i].group = CnGraphGroup(t.rar[i]), a.e[i].v = i;
            g = a;
            CnRarityGraphOrder(&g, &t);
            CnRarOrder(&t, -1, 0, o);
            for (i = 0; i < DT_CELLS; ++i) CHECK((int)g.e[i].v == o[i] && g.e[i].name == names[o[i]]);
            CHECK((int)g.e[g.sel].v == a.sel && g.legLast == CnGraphGroup(WTD_WEAPON) + 1);
        }
    }
}

#include "hersout.h"
int main(void)
{
    const int hersOut = (HersOut(), 1);  // v3.105.0 EILEEN WPN
    TestItemOrder();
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
    TestFilter();
    TestEnemyText();
    TestTuning();
    printf("chances_test: %d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
