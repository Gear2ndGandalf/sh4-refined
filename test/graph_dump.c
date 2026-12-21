// v3.78 GR378: prints the geometry of src/graph_sim.h for the real default tables as plain text (tools\render_graph.py draws it).
// graph_dump [textScale]   (default 1; the panel is 300 x 240 units, the matrix 560 x 230, the compact one 170 x 250)
//   FONT <char code> <7 row bytes>      the 5 x 7 font of perfhud_sim.h, once
//   CASE <sheet> <style name> <w> <h>   a graph starts (coordinates are local to its panel: 0, 0 = its top-left)
//   T x0 y0 x1 y1 x2 y2 AARRGGBB        a triangle
//   L x y scale AARRGGBB text           a label (top-left, perfhud font pixels x scale)
//   END
// Build: test\build_graph_dump.cmd (x86 /O2, as the tests).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/weights_sim.h"
#include "../src/graph_sim.h"
#include "../src/chances_presets.h"  // v3.80 G3: the built-in presets (kCnPresets)
#include "../src/chances_sim.h"  // v3.80 G2: the real graph inputs of the Chances pages (CnFillGraph, CnFillRarityGraph)

// the full item names of drops.inc DropItemName (copied, the file is not included), in kWtItems order
static const char *const kItemName[WT_N_ITEMS] = {
    "Nutrition Drink", "Ampoule", "Portable Medical Kit", "Pistol Bullets", "Revolver Bullets", "Silver Bullets", "Holy Candle",
    "Saint Medallion", "Sword of Obedience", "Steel Pipe", "Paper-Cutting Knife", "Aluminium Bat", "Wine Bottle", "Spade", "Rusty Axe",
    "Pickaxe of Despair", "Chainsaw", "Driver", "3-Wood", "3-Iron", "4-Iron", "5-Iron", "6-Iron", "7-Iron", "8-Iron", "9-Iron",
    "Pitching Wedge", "Sand Wedge", "Putter", "Pistol", "Richard's Revolver", "Stun Gun", "Bug Spray", "Torch"
};
// the Enemy Types row labels of the Options (ol_words.h OLW_ET_*_L), in kWtEnemies order
static const char *const kEnemyName[WT_N_ENEMIES] = {
    "Hummer", "Sniffer", "Tough Sniffer", "Twin Victim", "Bottom", "Gum Head", "Thief Gum Head", "Tremer",
    "Wheelchair", "Whitestool", "Jimmy", "Steve", "Eric", "Peter", "Sharon", "Toby", "Cynthia", "Jasper",
    "Andrew", "Richard", "Walter"
};
static const char *const kStyleName[GR_STYLES + 1] = { "bars", "pie", "strip", "tiles", "odds", "table" };

static GrTri g_tri[GR_MAX_TRI];
static GrLabel g_lab[GR_MAX_LABEL];
static GrOut g_o;
static GrIn g_in;
static int g_scale = 1;

// v3.85 COL: the sheets that stand for the rarity pages (Enemy Drops, Item Rarity, Fine Tune; chances.inc sets GrIn.pal = GR_PAL_RARITY on them)
// draw with the rarity palette; every other sheet keeps the standard one (the compare against v3.84.1's dump: all of those byte-equal)
static int RaritySheet(const char *sheet)
{
    return !strncmp(sheet, "g2_enemy_drops", 14) || !strncmp(sheet, "g2_item_rarity", 14) || !strncmp(sheet, "ft_", 3) || !strncmp(sheet, "ds_pair_", 8);
}
static void Emit(const char *sheet, const GrIn *in0)
{
    int i;
    GrIn in1 = *in0;
    const GrIn *in = &in1;
    if (RaritySheet(sheet)) in1.pal = GR_PAL_RARITY;
    g_o.tri = g_tri, g_o.triCap = GR_MAX_TRI, g_o.lab = g_lab, g_o.labCap = GR_MAX_LABEL;
    GrBuild(in, &g_o);
    printf("CASE %s %s %d %d\n", sheet, kStyleName[in->style], (int)in->w, (int)in->h);
    for (i = 0; i < g_o.nTri; ++i)
        printf("T %.2f %.2f %.2f %.2f %.2f %.2f %08X\n", g_tri[i].x[0], g_tri[i].y[0], g_tri[i].x[1], g_tri[i].y[1], g_tri[i].x[2],
               g_tri[i].y[2], g_tri[i].c);
    for (i = 0; i < g_o.nLab; ++i) printf("L %.2f %.2f %d %08X %s\n", g_lab[i].x, g_lab[i].y, g_lab[i].scale, g_lab[i].c, g_lab[i].text);
    printf("END %d tri %d lab%s\n", g_o.nTri, g_o.nLab, g_o.overflow ? " OVERFLOW" : "");
}

// v3.78 GR378 (S2b): "graph_dump 1 snap" prints only the Walter wide panel as the game draws it: GrToPixels at the 1080p
// factor 2.41 (text rectangles snapped to whole pixels), as T lines in pixels (+0.5: Direct3D 9's pixel centres are the
// integers, the renderer's are the half integers) after a SNAP line that gives the factor.
static GrVtx g_snapV[GR_MAX_VTX];
static void EmitSnap(const char *sheet, const GrIn *in, float f)
{
    GrMap m;
    int i, n, lost = 0;
    m.ox = m.oy = 0.0f, m.sx = m.sy = f;
    g_o.tri = g_tri, g_o.triCap = GR_MAX_TRI, g_o.lab = g_lab, g_o.labCap = GR_MAX_LABEL;
    GrBuild(in, &g_o);
    n = GrToPixels(&g_o, &m, g_snapV, GR_MAX_VTX, &lost);
    printf("CASE %s %s %d %d\nSNAP %.4f\n", sheet, kStyleName[in->style], (int)in->w, (int)in->h, f);
    for (i = 0; i + 3 <= n; i += 3)
        printf("T %.2f %.2f %.2f %.2f %.2f %.2f %08X\n", g_snapV[i].x + 0.5f, g_snapV[i].y + 0.5f, g_snapV[i + 1].x + 0.5f, g_snapV[i + 1].y + 0.5f,
               g_snapV[i + 2].x + 0.5f, g_snapV[i + 2].y + 0.5f, g_snapV[i].c);
    printf("END %d vertices (%d tri + text) lost %d\n", n, g_o.nTri, lost);
}

// v3.80 G3: "graph_dump 1 table" prints only the preset overview (LAYOUT_380 section 4) in its states, from the real presets and the real diff:
// g3_before (Scarce on the defaults), g3_armed (after the first Enter), g3_after (after the load: BEFORE / NOW), g3_classic (nothing to change),
// g3_brutal, g3_generous, g3_old_keys (an old preset that still carries [Randomizer] switches, a [DropRarity] line and a hand-set cell)
static void EmitTables(void)
{
    static CnSet cur, mid;
    static CnDiff d;
    static PsFile pf;
    static GrIn gi;
    static char title[64];
    static const char kOld[] = "[Preset]\r\nDescription=old\r\n[Randomizer]\r\nItems=Same World\r\nEnemies=All Worlds\r\nSpawnSite=On\r\n"
                               "[DropRarity]\r\nKit=Legendary\r\nChainsaw=Mythic\r\n[Gameplay]\r\nSupplyDrops=Abundant\r\n";
    const int st[7][2] = { { 1, 0 }, { 1, 1 }, { 1, 2 }, { 0, 0 }, { 2, 0 }, { 3, 0 }, { -1, 0 } };
    static const char *const kSheet[7] = { "g3_before", "g3_armed", "g3_after", "g3_classic", "g3_brutal", "g3_generous", "g3_old_keys" };
    int i;
    CnSetDefault(&cur);
    for (i = 0; i < 7; ++i) {
        const int k = st[i][0] >= 0 ? CnPresetFrom384(st[i][0]) : -1;  // v3.85 PS: the same-named preset in the ten (st keeps v3.84's indices)
        if (k >= 0) PsParse(kCnPresets[k].text, kCnPresets[k].length, &pf, NULL, NULL);
        else PsParse(kOld, sizeof kOld - 1, &pf, NULL, NULL);
        CnPresetDiff(&cur, &pf, &d);
        if (i == 6) {   // a hand-set cell and a moved item on the player's side first, so the table has something to say about both
            mid = cur;
            mid.dt.cell[0][0] = 6000;
            CnPresetDiff(&mid, &pf, &d);
        }
        CnFillTable(&gi, &d, st[i][1], k >= 0 ? kCnPresetUpper[k] : "OLD PACK", 0.0f, 0.0f, CN_TABLE_W, 182.0f, title, sizeof title, 1);
        Emit(kSheet[i], &gi);
    }
}

// the drop classes of the plan's section 3.2 (percent: common, uncommon, rare) of the 21 enemy rows
static void ClassOf(int e, double *c, double *u, double *r)
{
    if (e == 9) *c = *u = *r = 0.0;                                   // Whitestool: never dies
    else if (e == 0 || e == 1 || e == 2 || e == 7 || e == 8) *c = 11.45, *u = 0.5, *r = 0.05;   // weak
    else if (e >= 3 && e <= 6) *c = 9.9, *u = 2.0, *r = 0.1;          // strong
    else if (e >= 10 && e <= 15) *c = 7.75, *u = 4.0, *r = 0.25;      // ghost
    else if (e >= 16 && e <= 19) *c = 5.0, *u = 4.0, *r = 3.0;        // named ghost
    else *c = 7.0, *u = 4.0, *r = 1.0;                                // Walter
}
// one enemy's 34 item values (percent per kill) from its class: common / 3 each, Kit 2/3 + Candle 1/3 of uncommon, rare / 4 each
static void DropRow(double c, double u, double r, double *v)
{
    int i;
    for (i = 0; i < WT_N_ITEMS; ++i) v[i] = 0.0;
    v[0] = v[3] = v[4] = c / 3.0;     // Drink, Pistol Bullets, Revolver Bullets
    v[2] = u * 2.0 / 3.0, v[6] = u / 3.0;   // Kit, Candle
    v[1] = v[5] = v[7] = v[8] = r / 4.0;    // Ampoule, Silver Bullets, Medallion, Sword
}
static void DropSet(GrIn *in, const char *title, const double *v, double rest, int sel)
{
    int i;
    memset(in, 0, sizeof *in);
    in->n = WT_N_ITEMS, in->sel = sel, in->rest = rest, in->title = title, in->scale = g_scale;
    { int g; for (g = 0; g < GR_GROUPS; ++g) in->groupName[g] = kCnBandName[g]; }  // v3.80 G2: six groups (D6)
    in->restName = "No Drop";
    in->selRow = in->selCol = -1;
    for (i = 0; i < WT_N_ITEMS; ++i) {
        in->e[i].v = v[i], in->e[i].group = CnGraphGroup(kWtItems[i].drop), in->e[i].name = kItemName[i];
    }
}
static void Sheet(const char *sheet, const GrIn *base, float w, float h)
{
    int s;
    for (s = 0; s < GR_STYLES; ++s) {
        g_in = *base;
        g_in.style = s, g_in.x = 0.0f, g_in.y = 0.0f, g_in.w = w, g_in.h = h;
        Emit(sheet, &g_in);
    }
}

int main(int argc, char **argv)
{
    static GrIn hum, wal, itm, enm, mtx;
    double v[WT_N_ITEMS], c, u, r;
    int i, k;
    if (argc > 1) g_scale = atoi(argv[1]);
    if (g_scale < 1 || g_scale > 3) g_scale = 1;
    for (i = 0; i < PERF_GLYPHS; ++i) {
        printf("FONT %d", (int)(unsigned char)kPerfFont[i].c);
        for (k = 0; k < 7; ++k) printf(" %d", (int)kPerfFont[i].row[k]);
        printf("\n");
    }
    // Hummer (weak): 12 % in all, picked Portable Medical Kit
    ClassOf(0, &c, &u, &r);
    DropRow(c, u, r, v);
    DropSet(&hum, "Hummer: any item 12 %", v, 88.0, 2);
    // Walter: 7 / 4 / 1 and the Sword of Obedience set by hand to 2.5 %
    ClassOf(20, &c, &u, &r);
    DropRow(c, u, r, v);
    v[8] = 2.5;
    DropSet(&wal, "Walter: any item 14.25 %", v, 100.0 - (7.0 + 4.0 + 0.75 + 2.5), 8);
    wal.e[8].flags |= GR_HAND;
    // Item Spawns: kWtDefItems (basis points of the list) as percent
    memset(&itm, 0, sizeof itm);
    itm.n = WT_N_ITEMS, itm.sel = 12, itm.title = "Item Spawns: what a pickup spot becomes", itm.scale = g_scale;
    itm.groupName[0] = "Supplies", itm.groupName[1] = "Melee", itm.groupName[2] = "Long", itm.groupName[3] = "Short", itm.groupName[4] = "Other";
    itm.selRow = itm.selCol = -1;
    for (i = 0; i < WT_N_ITEMS; ++i) {
        itm.e[i].v = (double)kWtDefItems[i] / 100.0, itm.e[i].group = kWtItems[i].group, itm.e[i].name = kItemName[i];
        if (kWtItems[i].flags & WTF_NEVER_PLACE) itm.e[i].flags |= GR_DIM;   // cannot appear in a pickup spot
    }
    // Enemy Spawns: kWtDefEnemies
    memset(&enm, 0, sizeof enm);
    enm.n = WT_N_ENEMIES, enm.sel = 5, enm.title = "Enemy Spawns: what a monster becomes", enm.scale = g_scale;
    enm.groupName[0] = "Monsters", enm.groupName[1] = "Victims", enm.groupName[2] = "Story Ghosts";
    enm.selRow = enm.selCol = -1;
    for (i = 0; i < WT_N_ENEMIES; ++i) enm.e[i].v = (double)kWtDefEnemies[i] / 100.0, enm.e[i].group = kWtEnemies[i].group, enm.e[i].name = kEnemyName[i];
    if (argc > 2 && !strcmp(argv[2], "table")) {
        EmitTables();
        return 0;
    }
    if (argc > 2 && !strcmp(argv[2], "snap")) {
        for (i = 0; i < GR_STYLES; ++i) {
            g_in = wal;
            g_in.style = i, g_in.x = g_in.y = 0.0f, g_in.w = 440.0f, g_in.h = 176.0f;
            EmitSnap("snap_drops_walter", &g_in, 2.41f);
        }
        return 0;
    }
    Sheet("drops_hummer", &hum, 300.0f, 240.0f);
    Sheet("drops_walter", &wal, 300.0f, 240.0f);
    Sheet("item_spawns", &itm, 300.0f, 240.0f);
    Sheet("enemy_spawns", &enm, 300.0f, 240.0f);
    Sheet("wide_drops_hummer", &hum, 440.0f, 176.0f);   // the wide panel under the rows
    Sheet("wide_drops_walter", &wal, 440.0f, 176.0f);
    Sheet("wide_item_spawns", &itm, 440.0f, 176.0f);
    Sheet("wide_enemy_spawns", &enm, 440.0f, 176.0f);
    Sheet("compact_hummer", &hum, 170.0f, 250.0f);   // the width that is left beside the rows at 4:3
    // the matrix: 21 enemies x 34 items, the default table
    DropSet(&mtx, "Enemy Drops: the whole table", v, 0.0, -1);
    mtx.style = GR_TILES, mtx.x = 0.0f, mtx.y = 0.0f, mtx.w = 560.0f, mtx.h = 230.0f;
    mtx.rows = WT_N_ENEMIES, mtx.cols = WT_N_ITEMS, mtx.selRow = 5, mtx.selCol = 2;
    for (i = 0; i < WT_N_ENEMIES; ++i) {
        mtx.rowName[i] = kEnemyName[i];
        ClassOf(i, &c, &u, &r);
        DropRow(c, u, r, v);
        for (k = 0; k < WT_N_ITEMS; ++k) mtx.m[i][k] = v[k];
    }
    Emit("tiles_matrix", &mtx);
    {   // v3.80 G2: the three graphs as the pages draw them at 7 rows (440 x 160 units: y 256 .. 416), straight from the real inputs
        static DtTable t;
        static GrIn g2;
        static char title[96], rtitle[40];
        unsigned sh[WT_N_MAX];
        memcpy(sh, kWtDefSupply, sizeof(unsigned) * WT_N_SUPPLY);
        DtInit(&t);
        CnFillGraph(&g2, &t, 0, 2, GR_BARS, sh, 1, 0.0f, 0.0f, 440.0f, 160.0f, title, sizeof title, 1.0f);
        Sheet("g2_enemy_drops_default", &g2, 440.0f, 160.0f);
        // an allocation that uses all six groups: Kit Legendary, Sword of Obedience Mythic, Pitching Wedge Rare, Steel Pipe Common
        DtSetRar(&t, 2, WTD_LEGENDARY), DtSetRar(&t, 8, WTD_MYTHIC), DtSetRar(&t, 26, WTD_RARE), DtSetRar(&t, 9, WTD_COMMON);
        for (i = 0; i < WT_N_ENEMIES; ++i)
            if (kDtRowClass[i] != DTK_NONE) t.num[i][DTG_LEGENDARY] = 1500, t.num[i][DTG_MYTHIC] = 200;
        CnFillGraph(&g2, &t, 0, 2, GR_BARS, sh, 1, 0.0f, 0.0f, 440.0f, 160.0f, title, sizeof title, 1.0f);
        Sheet("g2_enemy_drops", &g2, 440.0f, 160.0f);
        CnFillRarityGraph(&g2, &t, sh, 1, 2, GR_BARS, 0.0f, 0.0f, 440.0f, 160.0f, rtitle, sizeof rtitle, 1.0f);
        Sheet("g2_item_rarity", &g2, 440.0f, 160.0f);
        DtResetRar(&t);
        CnFillRarityGraph(&g2, &t, sh, 1, 9, GR_BARS, 0.0f, 0.0f, 440.0f, 160.0f, rtitle, sizeof rtitle, 1.0f);
        Sheet("g2_item_rarity_default", &g2, 440.0f, 160.0f);
        Sheet("g2_item_spawns", &itm, 440.0f, 160.0f);
        // v3.82 FT: Fine Tune at 8 rows (Enemy, Item Filter, Item, Chance, Reset Item, Tuning, Reset This Enemy, Back): y 278 .. 416 = 440 x 138 units
        DtInit(&t);
        CnFillGraph(&g2, &t, 3, 2, GR_BARS, sh, 1, 0.0f, 0.0f, 440.0f, 138.0f, title, sizeof title, 1.0f);
        Sheet("ft_fine_tune_default", &g2, 440.0f, 138.0f);
        t.cell[3][8] = 2500, t.cell[3][1] = 300;  // the Sword and the Ampoule set by hand (the * marks)
        CnFillGraph(&g2, &t, 3, 8, GR_BARS, sh, 1, 0.0f, 0.0f, 440.0f, 138.0f, title, sizeof title, 1.0f);
        Sheet("ft_fine_tune_hand", &g2, 440.0f, 138.0f);
        {   // v3.83 DS (R3): the pie pair as Enemy Drops (no picked item) and Item Rarity (a picked item) draw it, at x1 and at x0.25 (No Drop 93.75 %)
            static const float mult[2] = { 1.0f, 0.25f };
            static const char *const nm[2][2] = { { "ds_pair_drops_x1", "ds_pair_rarity_x1" }, { "ds_pair_drops_x025", "ds_pair_rarity_x025" } };
            int m;
            DtInit(&t);
            for (m = 0; m < 2; ++m) {
                CnFillGraph(&g2, &t, 0, -1, GR_PIE, sh, 1, 0.0f, 0.0f, 440.0f, 160.0f, title, sizeof title, mult[m]);
                g2.pair = 1;
                Emit(nm[m][0], &g2);
                CnFillRarityGraph(&g2, &t, sh, 1, 2, GR_PIE, 0.0f, 0.0f, 440.0f, 160.0f, rtitle, sizeof rtitle, mult[m]);
                g2.pair = 1;
                Emit(nm[m][1], &g2);
            }
        }
    }
    mtx.w = 440.0f, mtx.h = 176.0f;   // the wide panel: names shortened by the cut, row pitch 7 units
    Emit("wide_tiles_matrix", &mtx);
    return 0;
}
