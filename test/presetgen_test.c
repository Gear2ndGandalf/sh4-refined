// v3.80 G3: the presets no longer carry the eight [Randomizer] switches (QUESTIONS Q2: a preset does not touch the Randomizer's choices), every
// [DropTable] line has five numbers (common, uncommon, rare, legendary, mythic), and a [DropRarity] section is always there (D4: it replaces the
// whole allocation; the four built-in ones leave every item at its default, so it is empty). Classic = the v3.79 defaults of the numbers and of
// SupplyDrops (Normal), EnemyCopies (Off) and EnemyRevive (By World).
// v3.78 PG378 (staging\v378\BRIEF_S4_PRESETS.md): generates the four randomizer preset files (Classic, Scarce, Brutal, Generous), checks
// them against the real pure headers, and writes the Content Manager's drop test vectors.
//   presetgen_test                       check: staging\v378\presets\*.ini are byte-identical to what is generated here, and each
//                                        parses back through the real preset parser (PsParse), WtParse and DtParseSections to the
//                                        intended values (every key accepted, none skipped, every weight list 10000, every row <= 100 %)
//   presetgen_test <dir>                 write the four files into <dir>
//   presetgen_test <dir> <vectors.json>  also write the vectors (cm\drop_vectors.json)
//   presetgen_test - <vectors.json>      only the vectors
// Includes the real headers: weights_sim.h, droptable_sim.h, chances_sim.h (the share-row step), preset_sim.h (+ preset_keys.h).
// The files are written with the game's own preset writer's line ends (CRLF, PsSaveText) and key order (kPkKeys), [Preset] first,
// [DropFine] (empty) right after [DropTable].
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/chances_sim.h"
#include "../src/preset_sim.h"

static int g_fail, g_checks;
#define CHECK(c) do { ++g_checks; if (!(c)) { ++g_fail; if (g_fail <= 60) printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

#define DEFAULT_PRESETS_DIR "..\\..\\presets"
// Brutal's ghost share (Victims + Story Ghosts of Enemy Types) in basis points of the list. The brief says "raised to 30 %", but the
// shipped default is 40 % (kWtDefEnemies: the six Victims 3600 + the five story ghosts 400 of 10000), so 30 % would LOWER it. Set to
// 50 % (raised); change this one number and regenerate (presetgen_test <dir>) if another is wanted.
#define BRUTAL_GHOST_BP 5000u
static const char *const kName[4] = { "Classic", "Scarce", "Brutal", "Generous" };

typedef struct {
    const char *desc;
    const char *supply, *copies, *revive;                                                                      // [Gameplay]
    unsigned sI[WT_N_ITEMS], sE[WT_N_ENEMIES], sS[WT_N_SUPPLY];
    DtTable dt;
    unsigned residual;  // the largest miss (bp) of a group share after the refit
} Preset;

// ---------------------------------------------------------------- building the values
static unsigned GroupBp(const unsigned *s, int n, WtMask G) { return CnGroupSum(s, n, WT_ALL(n), G); }
// move the groups G[0..k) to targets[0..k) (bp of the list) with the hub's own share-row step; the groups move each other a little,
// so go round until none is off (at most 300 rounds)
static unsigned FitGroups(unsigned *s, int n, const WtMask *G, const unsigned *target, int k)
{
    int it, j, moved;
    unsigned worst = 0;
    for (it = 0; it < 300; ++it) {
        moved = 0;
        for (j = 0; j < k; ++j) {
            const int d = (int)target[j] - (int)GroupBp(s, n, G[j]);
            if (d && CnGroupStep(s, n, WT_ALL(n), G[j], d) == WTE_MOVED) moved = 1;
        }
        if (!moved) break;
    }
    for (j = 0; j < k; ++j) {
        const int d = (int)target[j] - (int)GroupBp(s, n, G[j]);
        const unsigned a = (unsigned)(d < 0 ? -d : d);
        if (a > worst) worst = a;
    }
    return worst;
}
static void MakePreset(int k, Preset *p)
{
    int r, i;
    memset(p, 0, sizeof *p);
    p->supply = "Normal", p->copies = "Off", p->revive = "By World";  // v3.79 E1: the new-install defaults (Classic)
    memcpy(p->sI, kWtDefItems, sizeof p->sI), memcpy(p->sE, kWtDefEnemies, sizeof p->sE), memcpy(p->sS, kWtDefSupply, sizeof p->sS);
    DtInit(&p->dt);
    p->desc = "Today's defaults: every table at its shipped value.";
    if (k == 1) {  // Scarce
        p->supply = "Rare";
        for (r = 0; r < DT_ROWS_PAGE; ++r) p->dt.num[r][DTG_COMMON] = p->dt.num[r][DTG_COMMON] * 6u / 10u;
        p->desc = "Rare drops, every enemy's common chance x0.6.";
    } else if (k == 2) {  // Brutal
        const WtMask G[1] = { CnGroupMask(CNG_GHOST) };
        const unsigned t[1] = { BRUTAL_GHOST_BP };
        p->residual = FitGroups(p->sE, WT_N_ENEMIES, G, t, 1);
        p->copies = "x2", p->revive = "By Room", p->supply = "Rare";
        p->desc = "More ghosts, x2 enemies that come back.";
    } else if (k == 3) {  // Generous
        const WtMask G[1] = { CnGroupMask(CNG_HEAL) };
        const unsigned t[1] = { GroupBp(p->sI, WT_N_ITEMS, G[0]) * 3u / 2u };
        p->residual = FitGroups(p->sI, WT_N_ITEMS, G, t, 1);
        p->supply = "Abundant";
        for (r = 0; r < DT_ROWS_PAGE; ++r) {
            p->dt.num[r][DTG_RARE] = p->dt.num[r][DTG_RARE] * 2u;
            p->dt.num[r][DTG_UNCOMMON] = p->dt.num[r][DTG_UNCOMMON] * 3u / 2u;
        }
        p->desc = "Abundant drops, better rare chances, more healing.";
    }
    for (i = 0; i < DT_ROWS; ++i) (void)i;
}

// ---------------------------------------------------------------- the file text
// the value a preset carries for [sect] key; 0 = the preset does not carry the key (EileenOutfit, everything outside the lists)
static int ValueFor(const Preset *p, const char *sect, const char *key, char *buf, size_t cap)
{
    int i;
    const char *v = NULL;
    buf[0] = 0;
    if (!strcmp(sect, "Gameplay")) {
        v = !strcmp(key, "SupplyDrops") ? p->supply : !strcmp(key, "EnemyCopies") ? p->copies : !strcmp(key, "EnemyRevive") ? p->revive : NULL;
    } else if (!strcmp(sect, "RandomizerItems") || !strcmp(sect, "SupplyWeights")) {
        for (i = 0; i < WT_N_ITEMS; ++i)
            if (!strcmp(kWtItems[i].key, key)) {
                WtFormatValue(!strcmp(sect, "SupplyWeights") ? p->sS[i] : p->sI[i], buf, (int)cap);
                return 1;
            }
    } else if (!strcmp(sect, "RandomizerEnemies")) {
        for (i = 0; i < WT_N_ENEMIES; ++i)
            if (!strcmp(kWtEnemies[i].key, key)) {
                WtFormatValue(p->sE[i], buf, (int)cap);
                return 1;
            }
    } else if (!strcmp(sect, "DropTable")) {
        for (i = 0; i < DT_ROWS_PAGE; ++i)
            if (!strcmp(DtRowKey(i), key)) {
                char x[5][24];
                int k;
                for (k = 0; k < 5; ++k) DtFormatNum(p->dt.num[i][k], x[k], sizeof x[k]);
                sprintf(buf, "%s, %s, %s, %s, %s", x[0], x[1], x[2], x[3], x[4]);  // v3.80 D3: presets always five numbers
                return 1;
            }
    } else if (!strcmp(sect, "DropRarity")) {  // sparse: only an item that is not at its default (none in the four built-in presets)
        for (i = 0; i < WT_N_ITEMS; ++i)
            if (!strcmp(kWtItems[i].key, key) && p->dt.rar[i] != kWtItems[i].drop) {
                strcpy(buf, kDtRarWord[p->dt.rar[i]]);
                return 1;
            }
    }
    if (!v) return 0;
    strcpy(buf, v);
    return 1;
}
static int FileText(const Preset *p, const char *name, char *out, size_t cap)
{
    size_t pos = 0;
    int k;
    const char *last = NULL;
    char v[96], line[256];
    sprintf(line, "; SH4 Refined preset %s (v3.84): the randomizer's numbers, shares and drop settings, and nothing else (not the seed, not the graph styles).\r\n", name);
    if (!PsAppend(out, cap, &pos, line)) return -1;
    if (!PsAppend(out, cap, &pos, "; Built into the game: Gameplay > Randomizer > Chances > Preset. A pack's settings.ini can carry the same sections.\r\n"))
        return -1;
    sprintf(line, "[Preset]\r\nDescription=%s\r\nAuthor=SH4 Refined\r\n", p->desc);
    if (!PsAppend(out, cap, &pos, line)) return -1;
    if (!PsAppend(out, cap, &pos, "[DropRarity]\r\n")) return -1;  // v3.80 D4: always there; its lines are written below with their section's keys
    for (k = 0; k < PK_N; ++k) {
        if (!ValueFor(p, kPkKeys[k].sect, kPkKeys[k].key, v, sizeof v)) continue;
        if (!PsICmp(kPkKeys[k].sect, "DropRarity")) {  // (the header is already out)
            sprintf(line, "%s=%s\r\n", kPkKeys[k].key, v);
            if (!PsAppend(out, cap, &pos, line)) return -1;
            continue;
        }
        if (!last || PsICmp(last, kPkKeys[k].sect)) {
            if (last && !PsICmp(last, "DropTable") && !PsAppend(out, cap, &pos, "[DropFine]\r\n")) return -1;  // (a DropTable is never last)
            sprintf(line, "[%s]\r\n", kPkKeys[k].sect);
            if (!PsAppend(out, cap, &pos, line)) return -1;
            last = kPkKeys[k].sect;
        }
        sprintf(line, "%s=%s\r\n", kPkKeys[k].key, v);
        if (!PsAppend(out, cap, &pos, line)) return -1;
    }
    return (int)pos;
}
static int g_nCarried;  // the keys the first preset carries (the others must carry the same number)
static int CountCarried(const Preset *p)
{
    int k, n = 0;
    char v[96];
    for (k = 0; k < PK_N; ++k) n += ValueFor(p, kPkKeys[k].sect, kPkKeys[k].key, v, sizeof v);
    return n;
}

// ---------------------------------------------------------------- the checks of one file
static int g_skips;
static void OnSkip(void *ctx, int why, const char *sect, const char *key)
{
    (void)ctx;
    ++g_skips;
    printf("  skipped: [%s] %s (%s)\n", sect, key, PsWhyText(why));
}
static PsFile g_pf;  // big: static
static void CheckParsed(const Preset *p, const char *name, const char *text, size_t len)
{
    int e, k, i, r;
    char v[96];
    static char sect[3][2048];
    unsigned slen[3] = { 0, 0, 0 };  // items, enemies, supply
    static char dtSect[4096];
    unsigned dtLen = 0;
    unsigned s[64];
    WtParseInfo wi;
    DtTable t;
    DtParseInfo di;
    g_skips = 0;
    PsParse(text, len, &g_pf, OnSkip, NULL);
    CHECK(g_skips == 0 && g_pf.skipped == 0);
    CHECK(g_pf.n == g_nCarried);
    CHECK(g_pf.rarSeen == 1);  // v3.80 D4: [DropRarity] is there (empty = every item at its default)
    CHECK(g_pf.dropSeen == 1 && g_pf.fineN == 0 && g_pf.fineLen == 0);  // [DropFine] present and empty: it clears the player's cells
    CHECK(strlen(g_pf.desc) > 0 && strlen(g_pf.desc) <= PS_LINE_MAX && !strcmp(g_pf.desc, p->desc));
    for (e = 0; e < g_pf.n; ++e) {
        k = g_pf.e[e].pk;
        CHECK(k >= 0 && k < PK_N);
        if (k < 0 || k >= PK_N) continue;
        CHECK(ValueFor(p, kPkKeys[k].sect, kPkKeys[k].key, v, sizeof v) && !strcmp(v, g_pf.e[e].value));
        // the section buffers the weight and table parsers read ("key=value\0 ... \0")
        i = !strcmp(kPkKeys[k].sect, "RandomizerItems") ? 0 : !strcmp(kPkKeys[k].sect, "RandomizerEnemies") ? 1 : !strcmp(kPkKeys[k].sect, "SupplyWeights") ? 2 : -1;
        if (i >= 0) {
            int n = sprintf(sect[i] + slen[i], "%s=%s", kPkKeys[k].key, g_pf.e[e].value);
            slen[i] += (unsigned)n + 1u;
            sect[i][slen[i]] = 0;
        } else if (!strcmp(kPkKeys[k].sect, "DropTable")) {
            int n = sprintf(dtSect + dtLen, "%s=%s", kPkKeys[k].key, g_pf.e[e].value);
            dtLen += (unsigned)n + 1u;
            dtSect[dtLen] = 0;
        }
    }
    // v3.80 Q2: no [Randomizer] switch is carried; every [DropTable] line has five numbers
    for (e = 0; e < g_pf.n; ++e) {
        const char *sc = kPkKeys[g_pf.e[e].pk].sect;
        const char *c;
        int commas = 0;
        CHECK(PsICmp(sc, "Randomizer") != 0);
        if (!PsICmp(sc, "DropTable"))
            for (c = g_pf.e[e].value; *c; ++c) commas += *c == ',';
        if (!PsICmp(sc, "DropTable")) CHECK(commas == 4);
        CHECK(PsICmp(sc, "DropRarity") != 0);  // the four built-in presets leave every item at its default
    }
    // the three weight lists: all keys present, parsed to the intended shares, 10000
    for (i = 0; i < 3; ++i) {
        const int list = i == 0 ? WT_ITEMS : i == 1 ? WT_ENEMIES : WT_SUPPLY;
        const unsigned *want = i == 0 ? p->sI : i == 1 ? p->sE : p->sS;
        const int n = WtListN(list);
        unsigned sum = 0;
        int j;
        memset(&wi, 0, sizeof wi);
        CHECK(WtParse(list, sect[i], slen[i], s, &wi) == 1);
        CHECK(wi.bad == 0 && wi.capped == 0 && !wi.allZero && wi.unknown == 0 && wi.splits == 0);
        CHECK(wi.present == WT_ALL(n));
        for (j = 0; j < n; ++j) {
            sum += s[j];
            CHECK(s[j] == want[j]);
        }
        CHECK(sum == WT_TOTAL);
        for (j = 0, sum = 0; j < n; ++j) sum += want[j];
        CHECK(sum == WT_TOTAL);
    }
    // the drop table: 21 rows read, none bad / scaled, every row within 100 %, the ini-only rows at their defaults, no cells
    DtParseSections(&t, dtSect, dtLen, NULL, 0, &di);
    CHECK(di.bad == 0 && di.scaled == 0 && di.unknownT == 0 && di.badCells == 0 && di.unknownF == 0);
    CHECK(DtSameData(&t, &p->dt));
    for (r = 0; r < DT_ROWS; ++r) {
        unsigned long long sum = 0;
        for (i = 0; i < DTG_N; ++i) sum += t.num[r][i];
        CHECK(sum <= (unsigned long long)DT_MAX);
        if (r >= DT_ROWS_PAGE) CHECK(DtNumsDefault(&t, r));
        for (i = 0; i < DT_CELLS; ++i) CHECK(t.cell[r][i] < 0);
    }
    printf("%s: %d keys parsed, 0 skipped, lists 10000, rows <= 100 %%, group fit miss %u bp\n", name, g_pf.n, p->residual);
}
// the settings the files claim as the shipped defaults, against the live source's key table
// v3.79 E1: the new-install defaults changed (Randomizer all Off, Supply Drops Normal, Enemies Return By World); the four presets are
// designs and keep their own values (Classic = v3.78's defaults), so this list holds the table's new defaults, not the presets'
static void CheckDefaultsAgainstSource(void)
{
    static const char *const kDef[][3] = {
        { "Gameplay", "SupplyDrops", "Normal" }, { "Gameplay", "EnemyCopies", "Off" }, { "Gameplay", "EnemyRevive", "By World" },
        { "Randomizer", "Items", "Off" }, { "Randomizer", "IncludeRoom", "Off" }, { "Randomizer", "Enemies", "Off" },
        { "Randomizer", "SpawnSite", "Off" }, { "Randomizer", "Reroll", "Off" }, { "Randomizer", "WeaponLimits", "Off" },
        { "Randomizer", "StoryGhosts", "0" }, { "Randomizer", "OneWeaponWeapons", "Off" } };
    static char buf[3 << 20];
    FILE *f = fopen("..\\src\\sh4windowmod.c", "rb");
    size_t n = 0;
    int i;
    if (!f) {
        printf("note: ..\\src\\sh4windowmod.c not found: the defaults are not compared with kIniKeys\n");
        return;
    }
    n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    buf[n] = 0;
    for (i = 0; i < (int)(sizeof kDef / sizeof kDef[0]); ++i) {
        char pat[160];
        sprintf(pat, "{ \"%s\", \"%s\", \"%s\",", kDef[i][0], kDef[i][1], kDef[i][2]);
        CHECK(strstr(buf, pat) != NULL);
    }
}
static void CheckRelations(const Preset *p4)
{
    // the four presets differ where the plan says; Classic is everything at its default
    const Preset *c = &p4[0], *s = &p4[1], *b = &p4[2], *g = &p4[3];
    const WtMask heal = CnGroupMask(CNG_HEAL), ammo = CnGroupMask(CNG_AMMO), ghost = CnGroupMask(CNG_GHOST);
    int r;
    CHECK(DtAllDefault(&c->dt) && !memcmp(c->sI, kWtDefItems, sizeof c->sI) && !memcmp(c->sE, kWtDefEnemies, sizeof c->sE) && !memcmp(c->sS, kWtDefSupply, sizeof c->sS));
    CHECK(!strcmp(c->supply, "Normal") && !strcmp(c->copies, "Off") && !strcmp(c->revive, "By World"));  // v3.79's defaults
    CHECK(!strcmp(s->supply, "Rare") && !strcmp(b->supply, "Rare") && !strcmp(g->supply, "Abundant"));
    CHECK(!strcmp(b->copies, "x2") && !strcmp(b->revive, "By Room") && !strcmp(s->revive, "By World") && !strcmp(g->copies, "Off"));
    CHECK(GroupBp(b->sE, WT_N_ENEMIES, ghost) + 1u >= BRUTAL_GHOST_BP && GroupBp(b->sE, WT_N_ENEMIES, ghost) <= BRUTAL_GHOST_BP + 1u);
    CHECK(GroupBp(g->sI, WT_N_ITEMS, heal) + 1u >= GroupBp(c->sI, WT_N_ITEMS, heal) * 3u / 2u && GroupBp(g->sI, WT_N_ITEMS, heal) <= GroupBp(c->sI, WT_N_ITEMS, heal) * 3u / 2u + 1u);
    CHECK(!memcmp(s->sI, kWtDefItems, sizeof s->sI) && b->residual <= 1 && g->residual <= 1);
    CHECK(!memcmp(b->sI, kWtDefItems, sizeof b->sI) && !memcmp(s->sE, kWtDefEnemies, sizeof s->sE) && !memcmp(g->sE, kWtDefEnemies, sizeof g->sE));
    for (r = 0; r < DT_ROWS_PAGE; ++r) {
        CHECK(s->dt.num[r][DTG_COMMON] == c->dt.num[r][DTG_COMMON] * 6u / 10u);  // x0.6, rounded down (v3.83 DS: the new defaults are no longer multiples of 50)
        CHECK(s->dt.num[r][DTG_UNCOMMON] == c->dt.num[r][DTG_UNCOMMON] && s->dt.num[r][DTG_RARE] == c->dt.num[r][DTG_RARE]);
        CHECK(g->dt.num[r][DTG_RARE] == 2u * c->dt.num[r][DTG_RARE] && g->dt.num[r][DTG_UNCOMMON] == c->dt.num[r][DTG_UNCOMMON] * 3u / 2u);  // x1.5 rounded down (v3.83 DS)
        CHECK(g->dt.num[r][DTG_COMMON] == c->dt.num[r][DTG_COMMON] && DtNumsDefault(&b->dt, r));
    }
    // Whitestool never dies: still 0 in all four
    CHECK(s->dt.num[CN_WHITESTOOL][0] == 0 && g->dt.num[CN_WHITESTOOL][2] == 0);
    (void)ghost;
}
static int ReadFile(const char *path, char *buf, size_t cap, size_t *len)
{
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    *len = fread(buf, 1, cap - 1, f);
    buf[*len] = 0;
    fclose(f);
    return 1;
}

// ---------------------------------------------------------------- the vectors (Content Manager)
static const char *const kBandName[4] = { "common", "uncommon", "rare", "weapons" };
static const char *const kClassName[DTK_N + 1] = { "weak", "strong", "ghost", "named", "walter", "none" };
static int g_nCase;
static void JsonCase(FILE *f, const char *name, int row, const char *level, float mult, int tilt, const DtTable *t, const unsigned *s)
{
    double p[DT_CELLS], any, raw;
    DtTable tc = *t;
    int i, g, first = 1;
    raw = DtNominalRaw(&tc, mult, row, s, tilt, p);
    any = DtNominal(&tc, mult, row, s, tilt, p);
    fprintf(f, "%s    {\n      \"name\": \"%s\",\n      \"row\": \"%s\", \"level\": \"%s\", \"mult\": %.9g, \"classTilt\": %d,\n", g_nCase ? ",\n" : "", name, DtRowKey(row), level,
            (double)mult, tilt);
    fprintf(f, "      \"numbers\": [%u, %u, %u],\n      \"cells\": {", t->num[row][0], t->num[row][1], t->num[row][2]);
    for (i = 0; i < DT_CELLS; ++i)
        if (t->cell[row][i] >= 0) fprintf(f, "%s\"%s\": %d", first ? "" : ", ", DtItemKey(i), t->cell[row][i]), first = 0;
    fprintf(f, "},\n      \"supply\": [");
    for (i = 0; i < DT_CELLS; ++i) fprintf(f, "%s%u", i ? ", " : "", s[i]);
    fprintf(f, "],\n      \"chances\": [");
    for (i = 0; i < DT_CELLS; ++i) fprintf(f, "%s%.9g", i ? ", " : "", p[i]);
    fprintf(f, "],\n      \"any\": %.9g, \"rawAny\": %.9g, \"scaledDown\": %s\n    }", any, raw, raw > 1.0 ? "true" : "false");
    (void)g;
    ++g_nCase;
}
static void SetNums(DtTable *t, int row, unsigned c, unsigned u, unsigned r) { t->num[row][0] = c, t->num[row][1] = u, t->num[row][2] = r; }
static void SetCell(DtTable *t, int row, const char *item, int v) { t->cell[row][DtItemFind(item, strlen(item))] = v; }
static unsigned g_rng = 20261216u;
static unsigned Rnd(void) { g_rng = g_rng * 1664525u + 1013904223u; return g_rng >> 8; }
static void WriteVectors(const char *path)
{
    FILE *f = fopen(path, "wb");
    static const char *const kLv[3] = { "Rare", "Normal", "Abundant" };
    static const float kMult[3] = { 0.5f, 1.0f, 2.0f };
    unsigned sDef[DT_CELLS], sHeal[DT_CELLS], sWeap[DT_CELLS], sNoRare[DT_CELLS], sNever[DT_CELLS], sRand[DT_CELLS], w[DT_CELLS];
    DtTable t;
    int i, r, lv, tilt, n;
    static const char *const kRep[] = { "Hummer", "Cynthia", "Walter", "Victim01", "TwinVictim" };
    char nm[96];
    if (!f) {
        printf("cannot write %s\n", path);
        ++g_fail;
        return;
    }
    memcpy(sDef, kWtDefSupply, sizeof sDef);
    // other Supply Weights
    memset(w, 0, sizeof w);
    w[0] = 50, w[1] = 30, w[2] = 20;  // healing only
    WtApportion(WT_TOTAL, w, DT_CELLS, sHeal);
    memset(w, 0, sizeof w);
    w[0] = 40, w[DtItemFind("Sword", 5)] = 20, w[DtItemFind("Chainsaw", 8)] = 15, w[DtItemFind("Putter", 6)] = 15, w[DtItemFind("Kit", 3)] = 10;  // weapons 30 %
    WtApportion(WT_TOTAL, w, DT_CELLS, sWeap);
    memcpy(w, kWtDefSupply, sizeof w);
    for (i = 0; i < DT_CELLS; ++i)
        if (kWtItems[i].drop == WTD_RARE) w[i] = 0;
    WtApportion(WT_TOTAL, w, DT_CELLS, sNoRare);  // an empty rare band
    memset(w, 0, sizeof w);
    w[0] = 30, w[3] = 20, w[DtItemFind("Pistol", 6)] = 25, w[DtItemFind("Torch", 5)] = 25, w[DtItemFind("Bat", 3)] = 0;  // v3.79 R3: Pistol and Torch hold shares (they drop like any other item)
    WtApportion(WT_TOTAL, w, DT_CELLS, sNever);
    for (i = 0; i < DT_CELLS; ++i) w[i] = 1u + Rnd() % 97u;
    WtApportion(WT_TOTAL, w, DT_CELLS, sRand);
    fprintf(f, "{\n  \"format\": \"SH4 Refined v3.79 drop vectors\",\n  \"generatedBy\": \"test/presetgen_test.c (the real droptable_sim.h DtNominal)\",\n");
    fprintf(f, "  \"notes\": [\n    \"numbers and cells are thousandths of a percent (11450 = 11.45 %%); supply is the 34 Supply Weights shares in basis points (10000 = 100 %%), item order below.\",\n");
    fprintf(f, "    \"chances[i] is the chance per kill of item i as a fraction 0..1 (Supply Drops at the case's level), any = their sum (the any-item total), rawAny = the sum before the 100 %% clamp.\",\n");
    fprintf(f, "    \"The game computes the three group chances and the band masses in 32-bit floats (DtMasses): reproduce with Math.fround or accept a relative error of 1e-6.\"\n  ],\n");
    fprintf(f, "  \"levels\": { \"Rare\": 0.5, \"Normal\": 1, \"Abundant\": 2 },\n  \"rows\": [\n");
    for (r = 0; r < DT_ROWS; ++r)
        fprintf(f, "%s    { \"key\": \"%s\", \"index\": %d, \"onPage\": %s, \"class\": \"%s\", \"default\": [%u, %u, %u] }", r ? ",\n" : "", DtRowKey(r), r,
                r < DT_ROWS_PAGE ? "true" : "false", kClassName[kDtRowClass[r]], DtDefaultNum(r, 0), DtDefaultNum(r, 1), DtDefaultNum(r, 2));
    fprintf(f, "\n  ],\n  \"items\": [\n");
    for (i = 0; i < DT_CELLS; ++i)
        fprintf(f, "%s    { \"key\": \"%s\", \"index\": %d, \"band\": \"%s\", \"neverDrop\": %s, \"defaultSupplyShare\": %u, \"bandModelShare\": %u }", i ? ",\n" : "", DtItemKey(i), i,
                kBandName[kWtItems[i].drop], "false" /* v3.79 R3: no item never drops in the table (the field stays for older readers) */, kWtDefSupply[i], kWtLSupply[i]);
    fprintf(f, "\n  ],\n  \"cases\": [\n");
    // 1. the default row of every one of the 26 rows, Normal, defaults
    DtInit(&t);
    for (r = 0; r < DT_ROWS; ++r) {
        sprintf(nm, "default %s", DtRowKey(r));
        JsonCase(f, nm, r, "Normal", 1.0f, 1, &t, sDef);
    }
    // 2. each level, one row of each class
    for (i = 0; i < 5; ++i)
        for (lv = 0; lv < 3; lv += 2) {
            r = DtRowFind(kRep[i], strlen(kRep[i]));
            sprintf(nm, "default %s %s", kRep[i], kLv[lv]);
            JsonCase(f, nm, r, kLv[lv], kMult[lv], 1, &t, sDef);
        }
    // 3. edited rows
    r = DtRowFind("Hummer", 6);
    SetNums(&t, r, 20000, 3000, 1000);
    JsonCase(f, "edited Hummer 20 / 3 / 1", r, "Normal", 1.0f, 1, &t, sDef);
    JsonCase(f, "edited Hummer 20 / 3 / 1 Abundant", r, "Abundant", 2.0f, 1, &t, sDef);
    SetNums(&t, r, 0, 0, 0);
    JsonCase(f, "edited Hummer 0 / 0 / 0", r, "Normal", 1.0f, 1, &t, sDef);
    SetNums(&t, r, 100000, 0, 0);
    JsonCase(f, "edited Hummer 100 / 0 / 0 Rare", r, "Rare", 0.5f, 1, &t, sDef);
    JsonCase(f, "edited Hummer 100 / 0 / 0 Abundant (clamped)", r, "Abundant", 2.0f, 1, &t, sDef);
    SetNums(&t, r, 0, 0, 40000);
    JsonCase(f, "edited Hummer 0 / 0 / 40 (rare only)", r, "Normal", 1.0f, 1, &t, sDef);
    SetNums(&t, r, 40000, 40000, 20000);
    JsonCase(f, "edited Hummer 40 / 40 / 20 Abundant (clamped)", r, "Abundant", 2.0f, 0, &t, sDef);
    DtInit(&t);
    r = DtRowFind("Whitestool", 10);
    SetNums(&t, r, 10000, 5000, 1000);
    JsonCase(f, "edited Whitestool 10 / 5 / 1 (dies never, the numbers still compute)", r, "Normal", 1.0f, 1, &t, sDef);
    DtInit(&t);
    // 4. rows with hand-set cells
    r = DtRowFind("Hummer", 6);
    SetCell(&t, r, "Drink", 6000);
    JsonCase(f, "Hummer.Drink = 6", r, "Normal", 1.0f, 1, &t, sDef);
    JsonCase(f, "Hummer.Drink = 6 Abundant", r, "Abundant", 2.0f, 1, &t, sDef);
    JsonCase(f, "Hummer.Drink = 6 ClassTilt 0", r, "Normal", 1.0f, 0, &t, sDef);
    SetCell(&t, r, "Kit", 0);
    SetCell(&t, r, "Sword", 12500);
    JsonCase(f, "Hummer three cells (Drink 6, Kit 0, Sword 12.5)", r, "Normal", 1.0f, 1, &t, sDef);
    SetCell(&t, r, "Chainsaw", 2500);
    SetCell(&t, r, "Putter", 125);
    JsonCase(f, "Hummer five cells incl. weapons", r, "Rare", 0.5f, 1, &t, sDef);
    r = DtRowFind("Walter", 6);
    SetCell(&t, r, "Sword", 2500);
    JsonCase(f, "Walter.Sword = 2.5", r, "Normal", 1.0f, 1, &t, sDef);
    JsonCase(f, "Walter.Sword = 2.5 non-default supply (healing only)", r, "Normal", 1.0f, 1, &t, sHeal);
    r = DtRowFind("Cynthia", 7);
    SetCell(&t, r, "Ampoule", 90000);
    JsonCase(f, "Cynthia.Ampoule = 90 (cells push the total above 100 %: clamp)", r, "Normal", 1.0f, 1, &t, sDef);
    r = DtRowFind("Victim01", 8);
    SetCell(&t, r, "Candle", 100000);
    JsonCase(f, "Victim01.Candle = 100 Abundant", r, "Abundant", 2.0f, 1, &t, sDef);
    SetCell(&t, r, "Candle", 1000);
    SetCell(&t, r, "Drink", 1000);
    SetNums(&t, r, 0, 0, 0);
    JsonCase(f, "Victim01 numbers 0, two cells only", r, "Normal", 1.0f, 1, &t, sDef);
    DtInit(&t);
    // 5. non-default Supply Weights, both ClassTilts
    {
        const unsigned *sv[5] = { sHeal, sWeap, sNoRare, sNever, sRand };
        static const char *const kSn[5] = { "healing only", "weapons 30 %", "no rare items", "Pistol and Torch hold shares", "random shares" };
        for (n = 0; n < 5; ++n)
            for (tilt = 1; tilt >= 0; --tilt) {
                r = DtRowFind(n & 1 ? "Walter" : "Hummer", n & 1 ? 6 : 6);
                if (n & 1) r = DTR_WALTER;
                sprintf(nm, "default %s, supply %s, ClassTilt %d", DtRowKey(r), kSn[n], tilt);
                JsonCase(f, nm, r, "Normal", 1.0f, tilt, &t, sv[n]);
            }
    }
    // 6. ClassTilt 0 on defaults, every class, each level
    for (i = 0; i < 5; ++i) {
        r = DtRowFind(kRep[i], strlen(kRep[i]));
        lv = i % 3;
        sprintf(nm, "default %s ClassTilt 0 %s", kRep[i], kLv[lv]);
        JsonCase(f, nm, r, kLv[lv], kMult[lv], 0, &t, sDef);
    }
    // 7. random edited rows with cells and random supply, all levels
    for (n = 0; n < 8; ++n) {
        unsigned a, b, c;
        int k;
        DtInit(&t);
        r = (int)(Rnd() % DT_ROWS);
        a = Rnd() % 30000u, b = Rnd() % 20000u, c = Rnd() % 10000u;
        SetNums(&t, r, a, b, c);
        for (k = 0; k < (int)(Rnd() % 4u); ++k) {
            const int it = (int)(Rnd() % DT_CELLS);
            t.cell[r][it] = (int)(Rnd() % 20000u);
        }
        lv = n % 3, tilt = (n & 4) ? 0 : 1;
        sprintf(nm, "random %d: %s edited, cells %d, supply random, ClassTilt %d, %s", n, DtRowKey(r), DtCellCount(&t, r), tilt, kLv[lv]);
        JsonCase(f, nm, r, kLv[lv], kMult[lv], tilt, &t, n & 1 ? sRand : sDef);
    }
    fprintf(f, "\n  ]\n}\n");
    fclose(f);
    printf("vectors: %d cases written to %s\n", g_nCase, path);
    CHECK(g_nCase >= 40);
}

// v3.78 PRE378b: src\chances_presets.h, the four texts embedded in the dll (chances.inc applies them through presets.inc PsLoadPreset)
static int HeaderText(char (*text)[8192], const int *len, char *out, size_t cap)
{
    size_t n = 0;
    int k, i;
    n += (size_t)sprintf(out + n, "// chances_presets.h: GENERATED by test\\presetgen_test.c (run it with a folder argument), do not edit.\n"
                                  "// The four built-in presets of Options > Gameplay > Randomizer > Chances > Preset: byte-identical to staging\\v383\\presets\\*.ini.\n");
    for (k = 0; k < 4; ++k) {
        n += (size_t)sprintf(out + n, "static const char kCnPresetText%d[] =\n", k);
        for (i = 0; i < len[k]; ) {
            int j = i;
            while (j < len[k] && text[k][j] != '\n') ++j;
            if (j < len[k]) ++j;  // the line with its end
            n += (size_t)sprintf(out + n, "    \"");
            for (; i < j; ++i) {
                const unsigned char c = (unsigned char)text[k][i];
                if (c == '\r') n += (size_t)sprintf(out + n, "\\r");
                else if (c == '\n') n += (size_t)sprintf(out + n, "\\n");
                else if (c == '"' || c == '\\') n += (size_t)sprintf(out + n, "\\%c", c);
                else if (c < 32 || c > 126) n += (size_t)sprintf(out + n, "\\%03o", c);
                else out[n++] = (char)c;
            }
            n += (size_t)sprintf(out + n, "\"\n");
            if (n + 600 > cap) return -1;
        }
        out[n - 1] = ';', out[n++] = '\n';
    }
    n += (size_t)sprintf(out + n, "typedef struct { const char *name; const char *text; unsigned length; } CnPresetDef;\n"
                                  "static const CnPresetDef kCnPresets[4] = {\n");
    for (k = 0; k < 4; ++k) n += (size_t)sprintf(out + n, "    { \"%s\", kCnPresetText%d, %d },\n", kName[k], k, len[k]);
    n += (size_t)sprintf(out + n, "};\n");
    out[n] = 0;
    return (int)n;
}
// ---------------------------------------------------------------- main
int main(int argc, char **argv)
{
    static Preset P[4];
    static char text[4][8192], disk[8192];
    int k, len[4];
    const char *outDir = argc > 1 && strcmp(argv[1], "-") ? argv[1] : NULL;
    const char *vecPath = argc > 2 ? argv[2] : NULL;
    int vecOnly = argc > 1 && !strcmp(argv[1], "-");
    const char *envDir = getenv("PRESETGEN_DIR");  // the shipped files' folder when the sandbox is not staging\v378\sb1 (check mode)
    g_nCarried = 0;
    for (k = 0; k < 4; ++k) {
        MakePreset(k, &P[k]);
        if (!k) g_nCarried = CountCarried(&P[0]);
        CHECK(CountCarried(&P[k]) == g_nCarried);
        len[k] = FileText(&P[k], kName[k], text[k], sizeof text[k]);
        CHECK(len[k] > 0);
    }
    CHECK(g_nCarried == 3 + WT_N_ITEMS + WT_N_ENEMIES + WT_N_SUPPLY + DT_ROWS_PAGE);  // 113 (v3.79: 121 with the eight switches)
    CheckRelations(P);
    CheckDefaultsAgainstSource();
    if (vecOnly) {
        WriteVectors(vecPath ? vecPath : "drop_vectors.json");
        printf("presetgen: vectors only; %d checks, %d failed\n", g_checks, g_fail);
        return g_fail ? 1 : 0;
    }
    for (k = 0; k < 4; ++k) {
        char path[300];
        size_t dl = 0;
        CheckParsed(&P[k], kName[k], text[k], (size_t)len[k]);
        sprintf(path, "%s\\%s.ini", outDir ? outDir : envDir ? envDir : DEFAULT_PRESETS_DIR, kName[k]);
        if (outDir) {
            FILE *f = fopen(path, "wb");
            if (!f || fwrite(text[k], 1, (size_t)len[k], f) != (size_t)len[k]) {
                printf("cannot write %s\n", path);
                ++g_fail;
            }
            if (f) fclose(f);
            printf("wrote %s (%d bytes)\n", path, len[k]);
        }
        // the file on disk (the one just written, or the shipped one) is byte-identical to the generated text
        CHECK(ReadFile(path, disk, sizeof disk, &dl) && dl == (size_t)len[k] && !memcmp(disk, text[k], dl));
        if (dl != (size_t)len[k] || memcmp(disk, text[k], dl)) printf("  %s differs from the generated text (disk %u bytes, generated %d)\n", path, (unsigned)dl, len[k]);
        if (dl) {  // and what is on disk parses back the same
            size_t i2;
            int crlf = 0, lf = 0;
            for (i2 = 0; i2 < dl; ++i2) lf += disk[i2] == '\n', crlf += disk[i2] == '\n' && i2 && disk[i2 - 1] == '\r';
            CHECK(lf == crlf && lf > 0);  // CRLF line ends only, as the game's preset writer
            CheckParsed(&P[k], kName[k], disk, dl);
        }
    }
    {   // v3.78 PRE378b: the embedded header
        static char hdr[40000], dh[40000];
        char hp[300];
        size_t hl = 0;
        int n = HeaderText(text, len, hdr, sizeof hdr);
        const char *hdir = getenv("PRESETGEN_HDR");
        sprintf(hp, "%s", hdir ? hdir : "..\\src\\chances_presets.h");
        CHECK(n > 0);
        if (outDir && n > 0) {
            FILE *f = fopen(hp, "wb");
            if (!f || fwrite(hdr, 1, (size_t)n, f) != (size_t)n) printf("cannot write %s\n", hp), ++g_fail;
            if (f) fclose(f);
            printf("wrote %s (%d bytes)\n", hp, n);
        }
        CHECK(n > 0 && ReadFile(hp, dh, sizeof dh, &hl) && hl == (size_t)n && !memcmp(dh, hdr, hl));
        if (n <= 0 || hl != (size_t)n || memcmp(dh, hdr, hl)) printf("  %s differs from the generated header\n", hp);
    }
    if (vecPath) WriteVectors(vecPath);
    printf("presetgen: 4 files, %d keys each, %d checks, %d failed\n", g_nCarried, g_checks, g_fail);
    return g_fail ? 1 : 0;
}
