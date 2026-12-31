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
    }
}
static void TestSteps(void)
{
    CHECK(CnWrap(0, -1, 21) == 20 && CnWrap(20, 1, 21) == 0 && CnWrap(5, 1, 21) == 6 && CnWrap(0, -1, 34) == 33 && CnWrap(3, 0, 5) == 3);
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
    int i;
    DtInit(&t);
    memcpy(s, WtDefaults(WT_SUPPLY), sizeof(unsigned) * WT_N_SUPPLY);
    any = DtNominal(&t, 1.0f, 0, s, 1, p);
    CnFillGraph(&g, &t, 0, -1, GR_PIE, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
    CHECK(g.n == 39 && g.sel == -1 && g.style == GR_PIE && g.x == 36.0f && g.w == 440.0f && g.h == 172.0f);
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
    CnFillGraph(&g, &t, 0, 0, GR_PIE, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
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
        CnFillGraph(&ge, &t, 3, -1, GR_PIE, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
        CnFillGraphE(&g, &t, 3, -1, GR_PIE, s, 1, WT_ALL(DT_CELLS), 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
        CHECK(!memcmp(&g.e, &ge.e, sizeof g.e) && g.rest == ge.rest);  // every item eligible = the old call
        CnFillGraphE(&g, &t, 3, -1, GR_PIE, s, 1, el, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
        CHECK(loss > 0.0 && g.e[0].v == 0.0 && g.e[9].v == 0.0 && (g.e[0].flags & GR_DIM) && (g.e[9].flags & GR_DIM));
        CHECK(fabs(g.rest - (1.0 - anyE + loss) * 100.0) < 1e-9);  // the part goes to No Drop
        for (k = 0; k < DT_CELLS; ++k)
            if (k != 0 && k != 9) CHECK(g.e[k].v == pe[k] * 100.0 && !(g.e[k].flags & GR_DIM));
        CnFillGraphE(&g, &t, 3, -1, GR_PIE, s, 1, 0ull, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);  // nothing can drop
        CHECK(fabs(g.rest - 100.0) < 1e-9);
    }
    {  // the pie builds a valid graph from it (the draw's own checks live in graph_sim_test)
        static GrOut o;
        static GrTri tri[GR_MAX_TRI];
        static GrLabel lab[GR_MAX_LABEL];
        CnFillGraph(&g, &t, 3, 2, GR_PIE, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
        CHECK(g.style == GR_PIE && g.sel == 2);
        o.tri = tri, o.triCap = GR_MAX_TRI, o.lab = lab, o.labCap = GR_MAX_LABEL;
        GrBuild(&g, &o);
        CHECK(o.nTri > 0);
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
#define KEY_STEP 50  // v3.106.0 CHP: (the 0.05 % and 0.01 % rows are gone with CnStepSigned; what is checked is HrStep's sign and repeat on a plain grid)
static int KeyStep(int cur, int dir, int pts, int unit)
{
    const int n = pts < 0 ? -pts : pts, v = dir > 0 ? (cur / unit + n) * unit : ((cur + unit - 1) / unit - n) * unit;
    return v < 0 ? 0 : v > 100000 ? 100000 : v;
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
    CHECK(HrStep(&r, -1, -1, 1000u, KEY_STEP) < 0);                                   // the signed contract: Left is negative
    HrReset(&r);
    CHECK(PageFrame(&r, 11500, 0, -1, 1000u, KEY_STEP) == 11450);           // a lone Left press lowers one step (0.05 %)
    HrReset(&r);
    CHECK(PageFrame(&r, 11500, 0, 1, 1000u, KEY_STEP) == 11550);            // Right raises
    HrReset(&r);
    CHECK(PageFrame(&r, 0, 0, -1, 1000u, KEY_STEP) == 0);                   // zero floor
    HrReset(&r);
    CHECK(PageFrame(&r, 100000, 0, 1, 1000u, KEY_STEP) == 100000);          // the DT_MAX end
    HrReset(&r);
    CHECK(PageFrame(&r, 100000, 0, -1, 1000u, KEY_STEP) == 99950);
    HrReset(&r);
    CHECK(PageFrame(&r, 12, 0, -1, 1000u, 10) == 10);                // Fine Tune cell, 0.01 %
    HrReset(&r);
    CHECK(PageFrame(&r, 5, 0, -1, 1000u, 10) == 0);
    // a hold: Left and Right move the same distance, mirrored
    {
        int up = 20000, dn = 20000;
        HrHold ru, rd;
        HrReset(&ru), HrReset(&rd);
        for (t = 1000u, i = 0; i < 200; ++i, t += 16u) {
            up = PageFrame(&ru, up, 1, i == 0 ? 1 : 0, t, KEY_STEP);
            dn = PageFrame(&rd, dn, -1, i == 0 ? -1 : 0, t, KEY_STEP);
        }
        CHECK(up > 20000 && dn < 20000 && up - 20000 == 20000 - dn);
    }
    // a short hold (3 frames, 48 ms): the first frame steps once; Left lowers
    HrReset(&r);
    v = 11500;
    for (t = 1000u, i = 0; i < 3; ++i, t += 16u) v = PageFrame(&r, v, -1, i == 0 ? -1 : 0, t, KEY_STEP);
    CHECK(v == 11450);
    // a long hold reaches zero and stays there; the up hold reaches the cap
    HrReset(&r);
    v = 2000;
    for (t = 1000u, i = 0; i < 2000; ++i, t += 16u) v = PageFrame(&r, v, -1, i == 0 ? -1 : 0, t, KEY_STEP);
    CHECK(v == 0);
    HrReset(&r);
    v = 98000;
    for (t = 1000u, i = 0; i < 2000; ++i, t += 16u) v = PageFrame(&r, v, 1, i == 0 ? 1 : 0, t, KEY_STEP);
    CHECK(v == 100000);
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
    CHECK(5 == 5 && CnWrap(0, -1, 5) == 4 && CnWrap(4, 1, 5) == 0 && CnWrap(2, 1, 5) == 3);
    for (g = 0, k = 0; k < 20; ++k) g = CnWrap(g, 1, 5);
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
    CHECK(DtSetRar(&t, 0, WTD_WEAPON) == -1 && DtGetRar(&t, 0) == WTD_COMMON);  // a supply never takes By Share
    // Chance edits the picked band's number and only it (every band, a few enemies)
    DtResetRar(&t);
    DtSetRar(&t, kit, WTD_LEGENDARY), DtSetRar(&t, sword, WTD_MYTHIC);
    for (row = 0; row < WT_N_ENEMIES; row += 4) {
        for (g = 0; g < 5; ++g) {
            int cur, nv, got, gg, r2;
            DtTable b = t;  // v3.83 DS: the new defaults are off the Chance step's grid (23.854 ...): the base is the number rounded down to the grid
            b.num[row][g] = b.num[row][g] / 50u * 50u;
            w = b;
            cur = (int)w.num[row][g];
            nv = cur + 50;
            got = DtEditNumPure(&w, row, g, nv, s);
            CHECK(got == nv && (int)w.num[row][g] == nv && nv == cur + 50);
            for (gg = 0; gg < DTG_N; ++gg) if (gg != g) CHECK(w.num[row][gg] == b.num[row][gg]);
            for (r2 = 0; r2 < DT_ROWS; ++r2) if (r2 != row) CHECK(!memcmp(w.num[r2], b.num[r2], sizeof w.num[r2]));
            CHECK(!memcmp(w.cell, b.cell, sizeof w.cell) && !memcmp(w.rar, b.rar, sizeof w.rar));
            nv = (int)w.num[row][g] - 50;  // and back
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
        sh[9] += 50;  // v3.106.0 CHP: (the All Weapons row is gone: one share changed by hand)
        CHECK(memcmp(sh, WtDefaults(WT_SUPPLY), sizeof(unsigned) * WT_N_SUPPLY) != 0);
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
        CnFillGraph(&gi, &t, 0, -1, GR_PIE, s, 1, 36.0f, 256.0f, 440.0f, 160.0f, title, sizeof title, 1.0f);
        CHECK(gi.e[kit].group == 4 && gi.e[sword].group == 5 && gi.e[pipe].group == 0 && gi.e[10].group == 3);
        for (i = 0; i < GR_GROUPS; ++i) CHECK(gi.groupName[i] && !strcmp(gi.groupName[i], kCnBandName[i]));
        CnFillRarityGraph(&gi, &t, s, 1, 5, GR_PIE, 36.0f, 256.0f, 440.0f, 160.0f, title, sizeof title, 1.0f);
        CHECK(gi.n == 39 && gi.sel == 5 && gi.title == title);
        CHECK(gi.e[kit].group == 4 && gi.e[sword].group == 5 && gi.e[pipe].group == 0 && gi.e[10].group == 3 && gi.e[0].group == 0);
        for (i = 0; i < gi.n; ++i) any += gi.e[i].v;
        CHECK(any > 0.0 && any < 100.0 && fabs(gi.rest - (100.0 - any)) < 1e-9);
        CHECK(gi.e[kit].v > 0.0 && gi.e[sword].v > 0.0 && gi.e[0].v > 0.0);  // v3.84: the new defaults give Legendary and Mythic a chance on every enemy
        { int r; for (r = 0; r < WT_N_ENEMIES; ++r) t.num[r][DTG_LEGENDARY] = t.num[r][DTG_MYTHIC] = 0; }  // a band with no chance draws nothing
        CnFillRarityGraph(&gi, &t, s, 1, 5, GR_PIE, 36.0f, 256.0f, 440.0f, 160.0f, title, sizeof title, 1.0f);
        CHECK(gi.e[kit].v == 0.0 && gi.e[sword].v == 0.0 && gi.e[0].v > 0.0);
        { int r; /* the Kit's band gets a chance on every enemy that can drop */ for (r = 0; r < WT_N_ENEMIES; ++r) if (kDtRowClass[r] != DTK_NONE) t.num[r][DTG_LEGENDARY] = 5000; }
        CnFillRarityGraph(&gi, &t, s, 1, -1, GR_PIE, 36.0f, 256.0f, 440.0f, 160.0f, title, sizeof title, 1.0f);
        CHECK(gi.e[kit].v > 0.0 && gi.sel == -1);
        {
            CnFillRarityGraph(&gi, &t, s, 1, 5, GR_PIE, 36.0f, 256.0f, 440.0f, 160.0f, title, sizeof title, 1.0f);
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
    CHECK(in.rev == 7 && in.style == GR_TABLE && in.n == 11 && in.scale == 1 && in.w == 472.0f && in.x + in.w <= 512.0f && in.y + in.h == 416.0f);  // v3.85 PS: 12 lines, single size (V385_PRESETS G1)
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
    CnFillGraph(&gi, &dt, 0, 3, GR_PIE, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
    CHECK(!strcmp(title, "Hummer: any item 25 %  1 in 4"));
    CnFillGraph(&gi, &dt, 4, 3, GR_PIE, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
    CHECK(strstr(title, "Bottom: any item ") == title && strstr(title, "1 in ") && strlen(title) <= 41);
    CnFillGraph(&gi, &dt, CN_WHITESTOOL, 3, GR_PIE, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
    CHECK(!strcmp(title, "Whitestool: no item"));
    for (i = 0; i < WT_N_ENEMIES; ++i) {  // the longest Fine Tune title fits the graph panel's 72 characters at scale 1; Enemy Drops' five numbers too
        CnFillGraph(&gi, &dt, i, 3, GR_PIE, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
        CHECK(strlen(title) <= (size_t)GrCharsFor(1, 440.0f - 6.0f));
        CnFillGraph(&gi, &dt, i, -1, GR_PIE, s, 1, 36.0f, 254.0f, 440.0f, 172.0f, title, sizeof title, 1.0f);
        CHECK(strlen(title) <= (size_t)GrCharsFor(1, 440.0f - 6.0f));
    }
    {   // v3.81 G1 (5): the Drop Rate's factor reaches the graph: Off = empty with its title, Rare halves, Abundant doubles, the title says so
        static GrIn g0, g1, g2, g3;
        static char t0[96], t1[96], t2[96], t3[96];
        double s0 = 0.0, s1 = 0.0, s2 = 0.0, s3 = 0.0;
        CnFillGraph(&g0, &dt, 0, -1, GR_PIE, s, 1, 36.0f, 254.0f, 440.0f, 160.0f, t0, sizeof t0, 0.0f);
        CnFillGraph(&g1, &dt, 0, -1, GR_PIE, s, 1, 36.0f, 254.0f, 440.0f, 160.0f, t1, sizeof t1, 0.5f);
        CnFillGraph(&g2, &dt, 0, -1, GR_PIE, s, 1, 36.0f, 254.0f, 440.0f, 160.0f, t2, sizeof t2, 1.0f);
        CnFillGraph(&g3, &dt, 0, -1, GR_PIE, s, 1, 36.0f, 254.0f, 440.0f, 160.0f, t3, sizeof t3, 2.0f);
        for (i = 0; i < DT_CELLS; ++i) s0 += g0.e[i].v, s1 += g1.e[i].v, s2 += g2.e[i].v, s3 += g3.e[i].v;
        CHECK(s0 == 0.0 && s1 > 0.0 && fabs(s1 * 2.0 - s2) < 1e-6 && fabs(s2 * 2.0 - s3) < 1e-6);
        CHECK(!strcmp(t0, "Drop Rate Off: no drops") && strstr(t1, "(x0.5)") && !strstr(t2, "(x") && strstr(t3, "(x2)"));
        CHECK(strlen(t3) <= (size_t)GrCharsFor(1, 440.0f - 6.0f));
        CnFillRarityGraph(&g0, &dt, s, 1, 5, GR_PIE, 36.0f, 256.0f, 440.0f, 160.0f, t0, sizeof t0, 2.0f);
        CHECK(strstr(t0, "(x2)") != NULL);
        CnFillRarityGraph(&g0, &dt, s, 1, 5, GR_PIE, 36.0f, 256.0f, 440.0f, 160.0f, t0, sizeof t0, 0.0f);
        CHECK(!strcmp(t0, "Drop Rate Off: no drops"));
        // (8) all weapon shares 0 (the default): the Weapons legend says where to set them; one weapon share > 0: the plain name
        {
            unsigned s2b[WT_N_MAX];
            memcpy(s2b, s, sizeof s2b);
            for (i = 0; i < WT_N_ITEMS; ++i)
                if (kWtItems[i].flags & WTF_WEAPON) s2b[i] = 0;
            CnFillGraph(&g0, &dt, 0, -1, GR_PIE, s2b, 1, 36.0f, 254.0f, 440.0f, 160.0f, t0, sizeof t0, 1.0f);
            CHECK(g0.groupName[3] && strstr(g0.groupName[3], "Item Rarity"));
            for (i = 0; i < WT_N_ITEMS; ++i)
                if (kWtItems[i].flags & WTF_WEAPON) { s2b[i] = 100; break; }
            CnFillGraph(&g0, &dt, 0, -1, GR_PIE, s2b, 1, 36.0f, 254.0f, 440.0f, 160.0f, t0, sizeof t0, 1.0f);
            CHECK(!strcmp(g0.groupName[3], "Weapons"));
        }
    }
    // v3.119.0 PRE: a new install has its own numbers; Classic (the numbers before) moves the rarities, both share lists and the drops
    CnSetDefault(&cur);
    DiffOfPreset(&cur, CN_PRESET_CLASSIC, &d);
    CHECK(DtIsShipped(&cur.dt) && !memcmp(cur.sI, kWtDefItems, sizeof kWtDefItems) && !memcmp(cur.sE, kWtDefEnemies, sizeof kWtDefEnemies));
    CHECK(d.line[CNP_RARITY].changed && d.line[CNP_ISPAWN].changed && d.line[CNP_ESPAWN].changed && d.line[CNP_DROPS].changed && !d.line[CNP_RATE].changed && !d.line[CNP_RANDO].changed);
    CHECK(!strcmp(d.line[CNP_RARITY].a, "DEFAULT") && !strcmp(d.line[CNP_RARITY].b, "CUSTOM") && !strcmp(d.line[CNP_DROPS].b, "25.0 %") && !strstr(d.line[CNP_DROPS].a, "BY HAND"));
    CheckTable(&d, 0, CN_PRESET_CLASSIC, NULL);
    // the table: Classic on its own numbers changes nothing
    DtInit(&cur.dt), memcpy(cur.sI, WtBase(WT_ITEMS), sizeof kWtBaseItems), memcpy(cur.sE, WtBase(WT_ENEMIES), sizeof kWtBaseEnemies);
    for (i = WT_N_HENRY; i < WT_N_ITEMS; ++i) cur.sS[i] = 20;  // (hersout.h took hers out of the default list; the presets carry them since v3.119.0)
    DiffOfPreset(&cur, CN_PRESET_CLASSIC, &d);  // v3.85 PS: Classic is index 3 (Vanilla first)
    CHECK(d.nChanged == 0);
    for (i = 0; i < CNP_N; ++i) {
        CHECK(!d.line[i].changed && d.line[i].a[0]);
        if (d.line[i].changed) printf("  line %d: %s > %s\n", i, d.line[i].a, d.line[i].b);
    }
    CheckTable(&d, 0, CN_PRESET_CLASSIC, &nl);
    CHECK(nl == 3 + 3 * CNP_N);  // v3.81 G1: every line has its cell B (v3.85 PS: 12 lines, 39 labels)
    CHECK(!strcmp(d.line[CNP_FOLLOW].a, "BOTH") && !strcmp(d.line[CNP_PURSUIT].a, "NORMAL") && !strcmp(d.line[CNP_DIFF].a, "NORMAL"));
    CnFillTable(&gi, &d, 0, kCnPresetUpper[CN_PRESET_CLASSIC], 20.0f, 234.0f, 472.0f, 182.0f, title, sizeof title, 1);
    CHECK(!strcmp(title, "CLASSIC MATCHES YOUR SETTINGS") && !strcmp(gi.head[0], "YOURS") && !strcmp(gi.head[1], "CLASSIC"));
    CHECK(!strcmp(d.line[CNP_RATE].a, "X1") && !strcmp(d.line[CNP_COPIES].a, "OFF") && !strcmp(d.line[CNP_REVIVE].a, "BY WORLD") &&
          !strcmp(d.line[CNP_ISPAWN].a, "WEAP 16 %") && !strcmp(d.line[CNP_ESPAWN].a, "60 M 40 V") && !strcmp(d.line[CNP_RARITY].a, "CUSTOM") && !strcmp(d.line[CNP_RANDO].a, "0 ON") &&
          !strcmp(d.line[CNP_ISPAWN].b, d.line[CNP_ISPAWN].a) && !strcmp(d.line[CNP_RARITY].b, "CUSTOM") && !strcmp(d.line[CNP_RANDO].b, "0 ON") &&
          !strcmp(d.line[CNP_DROPS].a, "25.0 %"));
    // Scarce (v3.85 PS: index 4): the drop rate and the healing tilt (shares: rarity, item spawns, the mean drop); armed; after a load
    DiffOfPreset(&cur, 4, &d);
    CHECK(d.line[CNP_RATE].changed && d.line[CNP_RARITY].changed && d.line[CNP_ISPAWN].changed && !d.line[CNP_ESPAWN].changed && !d.line[CNP_COPIES].changed &&
          d.line[CNP_FOLLOW].changed && !d.line[CNP_PURSUIT].changed && !d.line[CNP_REVIVE].changed && !d.line[CNP_RANDO].changed);
    CHECK(!strcmp(d.line[CNP_RATE].a, "X1") && !strcmp(d.line[CNP_RATE].b, "X0.5"));  // v3.103.0 CH: Scarce: only victims follow
    CheckTable(&d, 0, 4, &nl);
    CHECK(nl == 3 + 3 * CNP_N);
    {
        char want[64];
        CnFillTable(&gi, &d, 0, kCnPresetUpper[4], 20.0f, 234.0f, 472.0f, 182.0f, title, sizeof title, 1);
        sprintf_s(want, sizeof want, "SCARCE WOULD CHANGE %d OF 10", d.nChanged);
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
    CHECK(d.line[CNP_RATE].changed && d.line[CNP_DROPS].changed && d.line[CNP_ESPAWN].changed && d.line[CNP_COPIES].changed &&
          d.line[CNP_PURSUIT].changed && d.line[CNP_REVIVE].changed && !d.line[CNP_FOLLOW].changed && !d.line[CNP_RANDO].changed);
    CHECK(!strcmp(d.line[CNP_ESPAWN].a, "60 M 40 V") && !strcmp(d.line[CNP_ESPAWN].b, "39 M 61 V") && !strcmp(d.line[CNP_COPIES].b, "X3") &&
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
    CHECK(d.line[CNP_RATE].changed && d.line[CNP_DROPS].changed && d.line[CNP_ISPAWN].changed && d.line[CNP_FOLLOW].changed &&
          d.line[CNP_PURSUIT].changed && d.line[CNP_REVIVE].changed && !d.line[CNP_COPIES].changed);
    CHECK(!strcmp(d.line[CNP_RATE].b, "X2") && !strncmp(d.line[CNP_ISPAWN].a, "HEAL ", 5) && !strncmp(d.line[CNP_ISPAWN].b, "HEAL ", 5) && !strcmp(d.line[CNP_FOLLOW].b, "OFF") &&
          !strcmp(d.line[CNP_PURSUIT].b, "FORGETFUL") && !strcmp(d.line[CNP_ESPAWN].b, "80 M 20 V") && !strcmp(d.line[CNP_DIFF].b, "EASY"));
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
    CHECK(d.line[CNP_RARITY].changed && !strcmp(d.line[CNP_RARITY].a, "-") && !strcmp(d.line[CNP_RARITY].b, "1 ITEMS") && d.nChanged == 2 &&
          d.line[CNP_DROPS].changed && !strcmp(d.line[CNP_DROPS].a, "22.3 %") && !strcmp(d.line[CNP_DROPS].b, "25.0 %"));  // v3.81 G1
    DiffOfText(&hand, "[DropRarity]\r\nKit=Legendary\r\n", &d);
    CHECK(!d.line[CNP_RARITY].changed && d.nChanged == 0);
    DiffOfText(&cur, "[DropRarity]\r\nKit=Legendary\r\nChainsaw=Mythic\r\nPistolAmmo=Weapon\r\nDrink=Bogus\r\n", &d);  // a supply cannot be Weapon, a word that is none: ignored
    CHECK(d.line[CNP_RARITY].changed && !strcmp(d.line[CNP_RARITY].a, "-") && !strcmp(d.line[CNP_RARITY].b, "2 ITEMS"));  // (Kit, Chainsaw)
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
    CHECK(d.line[CNP_ESPAWN].changed && strstr(d.line[CNP_ESPAWN].a, " M "));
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

// v3.81 G3: Fine Tune's value / line texts, the confirm window, the hold's ramp
static void TestFineTune(void)
{
    char b[96];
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
    // the confirm uses the Preset row's rules: a gap of 250 ms drops it; a first Enter is not a load
    CHECK(CnPresetArmFrame(2, 1000, 900) == 2 && CnPresetArmFrame(2, 1300, 900) == -1);
}

// ---------------------------------------------------------------- v3.82 FT: Fine Tune's Enemy, Item Filter and Tuning rows
static WtMask Bits(const int *v, int n) { WtMask m = 0; int i; for (i = 0; i < n; ++i) m |= WT_BIT(v[i]); return m; }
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
    TestSteps();
    TestKeys();
    TestGraph();
    TestRarity();
    TestPresetArm();
    TestOverview();
    TestFineTune();
    printf("chances_test: %d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
