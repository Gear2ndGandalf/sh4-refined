// v3.85 PS: TEN presets in V385_PRESETS.md's order (Vanilla, Generous, Casual, Classic, Scarce, Balanced, Hunted, Haunted, Brutal, Nightmare),
// made from the NEW defaults (v3.85 CAL's classes and shares) with the plan's levers: every [DropTable] row keeps its shipped sum (quality moves
// inside it), the healing / ammo tilt and the victims' weights act on the default lists, [Gameplay] also carries EnemyFollow and EnemyPursuit,
// [Preset] carries Difficulty= (a suggestion), Nightmare alone carries [Randomizer] Enemies=Same World (applied only when Enemies is Off).
// The shipped files are compared at ..\presets (cwd = test, as build_presetgen_test.cmd runs it; the old ..\..\presets was outside the tree).
//   presetgen_test --order <file>        also: write the plain order list (staging\v385in\PRESET_ORDER.txt, for the Content Manager)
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
#include <math.h>
#include "../src/chances_sim.h"
#include "../src/preset_sim.h"
#include "../src/chances_presets.h"  // v3.85 PS: the embedded ten (their order is checked against kName)

static int g_fail, g_checks;
#define CHECK(c) do { ++g_checks; if (!(c)) { ++g_fail; if (g_fail <= 60) printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

#define DEFAULT_PRESETS_DIR "..\\presets"
#define NP CN_PRESET_N
static const char *const kName[NP] = { "Vanilla", "Generous", "Casual", "Classic", "Scarce", "Balanced", "Hunted", "Haunted", "Brutal", "Nightmare" };

// the levers (V385_PRESETS.md section 1 and "What else each preset sets"); factors in percent, victims' / story ghosts' weights in bp each (0 = shipped)
typedef struct {
    const char *desc, *supply, *copies, *follow, *pursuit, *revive, *diff;
    unsigned ux, rx;      // uncommon x, rare (and legendary, mythic) x, percent; common takes the rest of the row's sum
    unsigned vic, story;  // [RandomizerEnemies] each victim / each story ghost, bp (0 = the shipped list)
    unsigned hx, ax;      // healing x, ammo x, percent ([SupplyWeights] and [RandomizerItems])
} Lever;
static const Lever kLever[NP] = {
    { "The game as it was: no drops, nobody follows.", "Off", "Off", "Off", "Normal", "Off", "Any", 100, 100, 0, 0, 100, 100 },
    { "1 in 2 drops, better finds, more healing.", "Abundant", "Off", "Off", "Forgetful", "Off", "Easy", 150, 200, 300, 40, 150, 110 },
    { "1 in 4 drops; monsters follow, but give up soon.", "Normal", "Off", "Monsters", "Forgetful", "Off", "Easy", 100, 100, 450, 60, 125, 100 },
    { "SH4 Refined's numbers up to v3.118: 1 in 4 drops.", "Normal", "Off", "Monsters + Victims", "Normal", "By World", "Normal", 100, 100, 0, 0, 100, 100 },
    { "1 in 8 drops, less healing; victims follow you.", "Rare", "Off", "Victims", "Normal", "By World", "Normal", 100, 100, 0, 0, 70, 85 },
    { "Twice the enemies, the same drops from each.", "Normal", "x2", "Monsters + Victims", "Normal", "By World", "Normal", 100, 100, 0, 0, 100, 100 },
    { "x2 monsters that never give up, back in each room.", "Normal", "x2", "Monsters", "Relentless", "By Room", "Hard", 100, 100, 0, 0, 100, 100 },
    { "Far more victims' ghosts, and only they follow you.", "Rare", "x2", "Victims", "Relentless", "By World", "Hard", 100, 100, 1000, 250, 85, 100 },
    { "x3 enemies, more ghosts, poor finds, 1 in 8 drops.", "Rare", "x3", "Monsters + Victims", "Relentless", "By Room", "Hard", 50, 25, 850, 200, 60, 80 },
    { "x4 random enemies, mostly ghosts; 1 in 16 drops.", "Very Rare", "x4", "Monsters + Victims", "Relentless", "By Room", "Hard", 25, 0, 1100, 300, 40, 60 },
};
#define NIGHTMARE 9

typedef struct {
    const char *desc, *diff;
    const char *supply, *copies, *revive, *follow, *pursuit, *rzEnemies;                                   // [Gameplay], [Randomizer] (NULL = not carried)
    unsigned sI[WT_N_ITEMS], sE[WT_N_ENEMIES], sS[WT_N_SUPPLY];
    DtTable dt;
    unsigned residual;  // (kept for the print: 0, the lists are apportioned, not refitted)
} Preset;
static int IsStory(const char *k) { return !strcmp(k, "Cynthia") || !strcmp(k, "Jasper") || !strcmp(k, "Andrew") || !strcmp(k, "Richard") || !strcmp(k, "Walter"); }
static int IsVictim(const char *k) { return !strncmp(k, "Victim", 6); }

// ---------------------------------------------------------------- building the values
static unsigned GroupBp(const unsigned *s, int n, WtMask G) { return CnGroupSum(s, n, WT_ALL(n), G); }
static unsigned Pct(unsigned v, unsigned pct) { return (unsigned)(((unsigned long long)v * pct + 50u) / 100u); }  // v x pct %, rounded
static void Tilt(const unsigned *def, unsigned *out, unsigned hx, unsigned ax)  // healing x hx %, ammo x ax %, the list kept at 10000
{
    const WtMask heal = CnGroupMask(CNG_HEAL), ammo = CnGroupMask(CNG_AMMO);
    unsigned w[WT_N_ITEMS];
    int i;
    for (i = 0; i < WT_N_HENRY; ++i) w[i] = def[i] * ((heal >> i) & 1u ? hx : (ammo >> i) & 1u ? ax : 100u);
    WtApportion(WT_TOTAL, w, WT_N_HENRY, out);
    for (i = WT_N_HENRY; i < WT_N_ITEMS; ++i) out[i] = def[i];  // v3.105.0 EILEEN WPN: hers stay
}
static void MakePreset(int k, Preset *p)
{
    const Lever *L = &kLever[k];
    int r, g, i;
    memset(p, 0, sizeof *p);
    p->desc = L->desc, p->diff = L->diff;
    p->supply = L->supply, p->copies = L->copies, p->revive = L->revive, p->follow = L->follow, p->pursuit = L->pursuit;
    p->rzEnemies = k == NIGHTMARE ? "Same World" : NULL;  // the user, 2026-12-20: Nightmare alone switches the Randomizer's Enemies on
    memcpy(p->sI, kWtBaseItems, sizeof p->sI), memcpy(p->sE, kWtBaseEnemies, sizeof p->sE), memcpy(p->sS, kWtDefSupply, sizeof p->sS);
    DtInit(&p->dt);
    for (r = 0; r < DT_ROWS_PAGE; ++r) {  // rule 1: the row's sum stays; uncommon x ux, rare / legendary / mythic x rx, common the rest
        unsigned s = 0, rest = 0;
        for (g = 0; g < DTG_N; ++g) s += p->dt.num[r][g];
        p->dt.num[r][DTG_UNCOMMON] = Pct(p->dt.num[r][DTG_UNCOMMON], L->ux);
        for (g = DTG_RARE; g < DTG_N; ++g) p->dt.num[r][g] = Pct(p->dt.num[r][g], L->rx);
        for (g = DTG_UNCOMMON; g < DTG_N; ++g) rest += p->dt.num[r][g];
        p->dt.num[r][DTG_COMMON] = rest <= s ? s - rest : 0u;
    }
    if (L->hx != 100u || L->ax != 100u) Tilt(kWtBaseItems, p->sI, L->hx, L->ax), Tilt(kWtDefSupply, p->sS, L->hx, L->ax);
    if (L->vic) {  // each victim / story ghost its weight; the monsters share the rest in their shipped proportions
        unsigned w[WT_N_ENEMIES], m[WT_N_ENEMIES], fixed = 0;
        for (i = 0; i < WT_N_ENEMIES; ++i) {
            const char *key = kWtEnemies[i].key;
            w[i] = IsVictim(key) || IsStory(key) ? 0u : kWtBaseEnemies[i];
            fixed += IsVictim(key) ? L->vic : IsStory(key) ? L->story : 0u;
        }
        WtApportion(WT_TOTAL - fixed, w, WT_N_ENEMIES, m);
        for (i = 0; i < WT_N_ENEMIES; ++i) p->sE[i] = IsVictim(kWtEnemies[i].key) ? L->vic : IsStory(kWtEnemies[i].key) ? L->story : m[i];
    }
}

// ---------------------------------------------------------------- the file text
// the value a preset carries for [sect] key; 0 = the preset does not carry the key (EileenOutfit, everything outside the lists)
static int ValueFor(const Preset *p, const char *sect, const char *key, char *buf, size_t cap)
{
    int i;
    const char *v = NULL;
    buf[0] = 0;
    if (!strcmp(sect, "Gameplay")) {
        v = !strcmp(key, "SupplyDrops") ? p->supply : !strcmp(key, "EnemyCopies") ? p->copies : !strcmp(key, "EnemyRevive") ? p->revive
          : !strcmp(key, "EnemyFollow") ? p->follow : !strcmp(key, "EnemyPursuit") ? p->pursuit : NULL;
    } else if (!strcmp(sect, "Randomizer")) {  // v3.85 PS: Nightmare's one switch
        v = !strcmp(key, "Enemies") ? p->rzEnemies : NULL;
    } else if (!strcmp(sect, "RandomizerItems") || !strcmp(sect, "SupplyWeights")) {
        for (i = 0; i < WT_N_ITEMS; ++i)  // v3.119.0 PRE: hers are written too: the defaults have other numbers of hers now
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
    sprintf(line, "; SH4 Refined preset %s (v3.85): the randomizer's numbers, shares and drop settings, and nothing else (not the seed, not the graph styles).\r\n", name);
    if (!PsAppend(out, cap, &pos, line)) return -1;
    if (!PsAppend(out, cap, &pos, "; Built into the game: Gameplay > Randomizer > Chances > Preset. A pack's settings.ini can carry the same sections.\r\n"))
        return -1;
    sprintf(line, "[Preset]\r\nDescription=%s\r\nAuthor=SH4 Refined\r\nDifficulty=%s\r\n", p->desc, p->diff);  // v3.85 PS: a suggestion line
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
static int g_nCarried;  // the keys the first preset carries (the others the same; Nightmare one more: [Randomizer] Enemies)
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
    CHECK(g_pf.n == g_nCarried + (p->rzEnemies != NULL));
    CHECK(p->diff && !PsICmp(g_pf.diff, p->diff));  // v3.85 PS: [Preset] Difficulty read back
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
        if (!PsICmp(sc, "Randomizer")) CHECK(p->rzEnemies && !PsICmp(kPkKeys[g_pf.e[e].pk].key, "Enemies") && !strcmp(g_pf.e[e].value, "Same World"));  // v3.85 PS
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
            if (list == WT_ENEMIES || j < WT_N_HENRY) sum += s[j];
            CHECK(s[j] == want[j]);
        }
        CHECK(sum == WT_TOTAL);
        for (j = 0, sum = 0; j < (list == WT_ENEMIES ? n : WT_N_HENRY); ++j) sum += want[j];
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
        { "Gameplay", "EnemyFollow", "Monsters + Victims" }, { "Gameplay", "EnemyPursuit", "Normal" },  // v3.85 PS: Classic carries them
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
// v3.119.0 PRE: a new install has the chances of the user's own preset: test\defaults_v3119.ini holds its five sections (its switches are not in it)
static void CheckNewInstall(void)
{
    static char txt[PS_FILE_MAX], bT[8192], bF[40960], bR[4096];
    static CnSet def, base, got;
    static DtTable t;
    FILE *f = fopen("defaults_v3119.ini", "rb");
    size_t n = f ? fread(txt, 1, sizeof txt - 1, f) : 0;
    unsigned lT, lF, lR, s[WT_N_MAX];
    int l, r, i;
    CHECK(f != NULL && n > 1000);
    if (!f) return;
    fclose(f), txt[n] = 0;
    PsParse(txt, n, &g_pf, NULL, NULL);
    CHECK(g_pf.n == 21 + 39 + 39 + 21 + 2);  // (+ the 975 lines of [DropFine])
    CnSetDefault(&def), base = def;
    DtInit(&base.dt), memcpy(base.sI, kWtBaseItems, sizeof kWtBaseItems), memcpy(base.sE, kWtBaseEnemies, sizeof kWtBaseEnemies);
    CnPresetApply(&base, &g_pf, &got);
    CHECK(DtSameData(&got.dt, &def.dt) && DtIsShipped(&got.dt) && !memcmp(got.sI, kWtDefItems, sizeof kWtDefItems) && !memcmp(got.sE, kWtDefEnemies, sizeof kWtDefEnemies)
          && !memcmp(got.sS, kWtDefSupply, sizeof kWtDefSupply));
    // a file without the sections reads as these; one line of the player's own and it means what it always did; written out it reads back the same
    CHECK(DtReadSects(&t, NULL, 0, NULL, 0, NULL, 0, 1, NULL, NULL) == 1 && DtSameData(&t, &def.dt));
    CHECK(DtReadSects(&t, "Nobody=3\0", 9, NULL, 0, NULL, 0, 1, NULL, NULL) == 1 && DtReadSects(&t, NULL, 0, NULL, 0, NULL, 0, 0, NULL, NULL) == 0 && DtAllDefault(&t));
    CHECK(DtReadSects(&t, "Hummer=25,0,0,0,0\0", 18, NULL, 0, NULL, 0, 1, NULL, NULL) == 0 && t.num[0][0] == 25000 && t.cell[1][0] == -1 && WtRarIsDefault(t.rar));
    CHECK(DtReadSects(&t, NULL, 0, "Hummer.Drink=5\0", 15, NULL, 0, 1, NULL, NULL) == 0 && t.cell[0][0] == 5000 && t.cell[0][1] == -1);
    CHECK(DtReadSects(&t, NULL, 0, NULL, 0, "Drink=Rare\0", 11, 1, NULL, NULL) == 0 && t.rar[0] == WTD_RARE && t.rar[16] == kWtItems[16].drop);
    lT = DtFormatTableSect(&def.dt, NULL, 0, bT, sizeof bT), lF = DtFormatFineSect(&def.dt, NULL, 0, bF, sizeof bF), lR = DtFormatRaritySect(&def.dt, NULL, 0, bR, sizeof bR);
    CHECK(lT && lF && lR && DtReadSects(&t, bT, lT, bF, lF, bR, lR, 1, NULL, NULL) == 0 && DtSameData(&t, &def.dt));
    for (l = 0; l < WT_LISTS; ++l) CHECK(!WtParse(l, NULL, 0, s, NULL) && !memcmp(s, WtDefaults(l), sizeof(unsigned) * (size_t)WtListN(l)));
    for (r = 0; r < DT_ROWS; ++r) CHECK(DtNominalRaw(&def.dt, 2.0f, r, kWtDefSupply, 1, (double[DT_CELLS]){ 0 }) <= 1.0);  // (no enemy past 100 % at Abundant either)
    CHECK(CnHandCount(&def.dt) == 0);
    // a class and back: the default chances come again; an old file's item only follows its class
    t = def.dt, DtRarMove(&t, 10, WTD_RARE);
    for (r = 0, i = 0; r < DT_ROWS; ++r) i += t.cell[r][10] >= 0;
    CHECK(!i && !DtSameData(&t, &def.dt));
    DtRarMove(&t, 10, DtDefRar(10));
    CHECK(DtSameData(&t, &def.dt));
    DtInit(&t), DtRarMove(&t, 16, WTD_MYTHIC), DtRarMove(&t, 16, WTD_RARE);
    CHECK(t.cell[0][16] == -1 && t.rar[16] == WTD_RARE);
}
// v3.85 PS: the relations V385_PRESETS.md sets
static const double kAny[5] = { 0.0, 0.25, 0.5, 1.0, 2.0 };
static double AnyOf(const char *v) { return !strcmp(v, "Off") ? 0.0 : !strcmp(v, "Very Rare") ? 0.25 : !strcmp(v, "Rare") ? 0.5 : !strcmp(v, "Normal") ? 1.0 : 2.0; }
static double g_score[NP];  // the plan's order number (enemy pressure, raised where drops are scarcer); [0] = Vanilla, outside the order
static unsigned Victims(const Preset *p) { return GroupBp(p->sE, WT_N_ENEMIES, CnGroupMask(CNG_GHOST)); }
static unsigned Healing(const Preset *p) { return GroupBp(p->sS, WT_N_ITEMS, CnGroupMask(CNG_HEAL)); }
static void CheckRelations(const Preset *P)
{
    const Preset *c = &P[CN_PRESET_CLASSIC];
    int k, r, g, i;
    static CnSet def, after;
    static CnDiff d;
    static char txt[8192];
    int len;
    // Classic = the defaults of v3.85 to v3.118 exactly: the lists, the table, the five [Gameplay] keys, and loaded over those it changes nothing
    CHECK(DtAllDefault(&c->dt) && !memcmp(c->sI, kWtBaseItems, sizeof c->sI) && !memcmp(c->sE, kWtBaseEnemies, sizeof c->sE) && !memcmp(c->sS, kWtDefSupply, sizeof c->sS));
    CHECK(!strcmp(c->supply, "Normal") && !strcmp(c->copies, "Off") && !strcmp(c->revive, "By World") && !strcmp(c->follow, "Monsters + Victims") && !strcmp(c->pursuit, "Normal"));
    CnSetDefault(&def);
    DtInit(&def.dt), memcpy(def.sI, kWtBaseItems, sizeof kWtBaseItems), memcpy(def.sE, kWtBaseEnemies, sizeof kWtBaseEnemies);  // v3.119.0 PRE: what they were
    len = FileText(c, kName[CN_PRESET_CLASSIC], txt, sizeof txt);
    PsParse(txt, (size_t)len, &g_pf, NULL, NULL);
    CnPresetDiff(&def, &g_pf, &d);
    CHECK(d.nChanged == 0);
    if (d.nChanged) for (i = 0; i < CNP_N; ++i) if (d.line[i].changed) printf("  Classic changes %s: %s > %s\n", kCnPLine[i], d.line[i].a, d.line[i].b);
    // the shipped victims' model the weights are written against: six victims 600 bp, five story ghosts 80 bp (40 %)
    for (i = 0; i < WT_N_ENEMIES; ++i)
        if (IsVictim(kWtEnemies[i].key) || IsStory(kWtEnemies[i].key)) CHECK(kWtBaseEnemies[i] == (IsVictim(kWtEnemies[i].key) ? 600u : 80u));
    for (k = 0; k < NP; ++k) {
        const Preset *p = &P[k];
        const Lever *L = &kLever[k];
        double press;
        // the order is the same everywhere: chances_sim.h's upper names, chances_presets.h's names
        {
            char up[16];
            CnUpper(kName[k], up, sizeof up);
            CHECK(!strcmp(up, kCnPresetUpper[k]) && CnPresetFind(kName[k]) == k);
        }
        CHECK(strlen(p->desc) <= PS_LINE_MAX && strlen(kName[k]) <= 13);
        // rule 1: every row keeps its shipped sum; the effective chance per kill (the per-item model, the preset's shares) stays <= 100 %
        for (r = 0; r < DT_ROWS; ++r) {
            unsigned s = 0, s0 = 0;
            double pp[DT_CELLS];
            for (g = 0; g < DTG_N; ++g) s += p->dt.num[r][g], s0 += DtDefaultNum(r, g);
            CHECK(s == s0);
            CHECK(DtNominalRaw(&p->dt, 2.0f, r, p->sS, 1, pp) <= 1.0 + 1e-9);
        }
        if (L->ux == 100u && L->rx == 100u) CHECK(DtAllDefault(&p->dt));
        if (L->rx == 0u) for (r = 0; r < DT_ROWS_PAGE; ++r) CHECK(p->dt.num[r][DTG_RARE] == 0u && p->dt.num[r][DTG_LEGENDARY] == 0u && p->dt.num[r][DTG_MYTHIC] == 0u);
        CHECK(p->dt.num[CN_WHITESTOOL][0] == 0);  // Whitestool never dies
        // the victims' weights as the plan; shipped otherwise
        for (i = 0; i < WT_N_ENEMIES; ++i) {
            const char *key = kWtEnemies[i].key;
            if (L->vic && IsVictim(key)) CHECK(p->sE[i] == L->vic);
            if (L->vic && IsStory(key)) CHECK(p->sE[i] == L->story);
        }
        if (!L->vic) CHECK(!memcmp(p->sE, kWtBaseEnemies, sizeof p->sE));
        if (L->hx == 100u && L->ax == 100u) CHECK(!memcmp(p->sS, kWtDefSupply, sizeof p->sS) && !memcmp(p->sI, kWtBaseItems, sizeof p->sI));
        else CHECK((Healing(p) > Healing(c)) == (L->hx > 100u) && (Healing(p) < Healing(c)) == (L->hx < 100u));
        // only Nightmare carries a [Randomizer] key
        CHECK((p->rzEnemies != NULL) == (k == NIGHTMARE));
        press = (!strcmp(p->copies, "x2") ? 2.0 : !strcmp(p->copies, "x3") ? 3.0 : !strcmp(p->copies, "x4") ? 4.0 : 1.0) * (strcmp(p->follow, "Off") ? 1.5 : 1.0) *
                (!strcmp(p->pursuit, "Forgetful") ? 0.8 : !strcmp(p->pursuit, "Relentless") ? 1.3 : 1.0) *
                (!strcmp(p->revive, "By Room") ? 1.4 : !strcmp(p->revive, "By World") ? 1.15 : 1.0) * (1.0 + Victims(p) / 10000.0);
        g_score[k] = AnyOf(p->supply) > 0.0 ? press * sqrt(1.0 / AnyOf(p->supply)) : 0.0;
        printf("  %-9s drops %-9s any %5.2f %% x %-3s chase %-18s pursuit %-10s return %-8s victims %5.1f %% heal %5.1f %% diff %-6s score %.1f\n", kName[k], p->supply,
               25.0 * AnyOf(p->supply), p->copies, p->follow, p->pursuit, p->revive, Victims(p) / 100.0, Healing(p) / 100.0, p->diff, g_score[k]);
    }
    for (k = 2; k < NP; ++k) CHECK(g_score[k] > g_score[k - 1] * 1.3);  // the order rises strictly from Generous to Nightmare (each step >= 1.3x)
    CHECK(!strcmp(P[0].supply, "Off") && !strcmp(P[0].follow, "Off") && !strcmp(P[0].revive, "Off"));  // Vanilla = the original game (G4: not the defaults)
    // the preset index: no out-of-range index reaches an array (a stored value, a pack, the menu: everything goes through CnPresetIdx)
    {
        static const int kBad[] = { -1, -2147483647 - 1, 10, 11, 255, 1000, 2147483647 };
        static const char *const kOld[4] = { "CLASSIC", "SCARCE", "BRUTAL", "GENEROUS" };  // v3.84's four, index 0..3
        for (i = 0; i < (int)(sizeof kBad / sizeof kBad[0]); ++i) CHECK(CnPresetIdx(kBad[i]) == CN_PRESET_CLASSIC && CnPresetFrom384(kBad[i]) == CN_PRESET_CLASSIC);
        for (i = 0; i < NP; ++i) CHECK(CnPresetIdx(i) == i);
        for (i = 0; i < 4; ++i) CHECK(!strcmp(kCnPresetUpper[CnPresetFrom384(i)], kOld[i]) && CnPresetFind(kOld[i]) == CnPresetFrom384(i));
        CHECK(CnPresetFind("classic") == CN_PRESET_CLASSIC && CnPresetFind("NIGHTMARE") == NIGHTMARE && CnPresetFind("Classic2") < 0 && CnPresetFind("") < 0 && CnPresetFind(NULL) < 0);
        CHECK(sizeof kCnPresetUpper / sizeof kCnPresetUpper[0] == NP && sizeof kCnPresets / sizeof kCnPresets[0] == NP);
        if (sizeof kCnPresets / sizeof kCnPresets[0] == NP) for (i = 0; i < NP; ++i) CHECK(!strcmp(kCnPresets[i].name, kName[i]));  // the embedded header's order
    }
    // Nightmare's Enemies rule: on only when Off; Same World / All Worlds are kept (presets.inc PsApplyCore and the overview use PsKeepCur)
    {
        static const char *const kKeep[] = { "Same World", "All Worlds", "same world" };
        static const char *const kSet[] = { "Off", "off", "0", "", "No" };
        static CnSet cur;
        for (i = 0; i < 3; ++i) CHECK(PsKeepCur("Randomizer", "Enemies", "Same World", kKeep[i]) == 1);
        for (i = 0; i < 5; ++i) CHECK(PsKeepCur("Randomizer", "Enemies", "Same World", kSet[i]) == 0);
        CHECK(PsKeepCur("Randomizer", "Enemies", "Same World", NULL) == 0 && PsKeepCur("Randomizer", "Enemies", "Off", "All Worlds") == 0);
        CHECK(PsKeepCur("Randomizer", "Items", "Same World", "On") == 0 && PsKeepCur("Gameplay", "Enemies", "Same World", "All Worlds") == 0);
        len = FileText(&P[NIGHTMARE], kName[NIGHTMARE], txt, sizeof txt);
        PsParse(txt, (size_t)len, &g_pf, NULL, NULL);
        for (i = 0; i < 3; ++i) {
            static const char *const kFrom[3] = { "Off", "Same World", "All Worlds" };
            static const char *const kWant[3] = { "Same World", "Same World", "All Worlds" };
            CnSetDefault(&cur);
            strcpy_s(cur.rz[2], sizeof cur.rz[2], kFrom[i]);  // kCnRzKey[2] = Enemies
            CnPresetApply(&cur, &g_pf, &after);
            CHECK(!strcmp(after.rz[2], kWant[i]));
            for (g = 0; g < CN_RZ_N; ++g) if (g != 2) CHECK(!strcmp(after.rz[g], cur.rz[g]));  // nothing else of the Randomizer moves
            CnPresetDiff(&cur, &g_pf, &d);
            CHECK(d.line[CNP_RANDO].changed == (i == 0) && !strcmp(d.line[CNP_DIFF].b, "HARD") && !d.line[CNP_DIFF].changed);
        }
        CHECK(!strcmp(kCnRzKey[2], "Enemies"));
    }
    (void)kAny;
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

// v3.78 PRE378b: src\chances_presets.h, the ten texts (v3.85 PS; four before) embedded in the dll (chances.inc applies them through presets.inc PsLoadPreset)
static int HeaderText(char (*text)[8192], const int *len, char *out, size_t cap)  // (v3.85 PS: ten)
{
    size_t n = 0;
    int k, i;
    n += (size_t)sprintf(out + n, "// chances_presets.h: GENERATED by test\\presetgen_test.c (run it with a folder argument), do not edit.\n"
                                  "// The ten built-in presets of Options > Gameplay > Randomizer > Chances > Preset (v3.85): byte-identical to presets\\*.ini.\n");
    for (k = 0; k < NP; ++k) {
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
                                  "static const CnPresetDef kCnPresets[10] = {\n");
    for (k = 0; k < NP; ++k) n += (size_t)sprintf(out + n, "    { \"%s\", kCnPresetText%d, %d },\n", kName[k], k, len[k]);
    n += (size_t)sprintf(out + n, "};\n");
    out[n] = 0;
    return (int)n;
}
// ---------------------------------------------------------------- main
int main(int argc, char **argv)
{
    static Preset P[NP];
    static char text[NP][8192], disk[8192];
    int k, len[NP];
    const char *outDir = argc > 1 && strcmp(argv[1], "-") ? argv[1] : NULL;
    const char *vecPath = argc > 2 ? argv[2] : NULL;
    int vecOnly = argc > 1 && !strcmp(argv[1], "-");
    const char *envDir = getenv("PRESETGEN_DIR");  // the shipped files' folder when the sandbox is not staging\v378\sb1 (check mode)
    g_nCarried = 0;
    if (argc > 2 && !strcmp(argv[1], "--order")) {  // v3.85 PS: the plain list for the Content Manager (it sorts by file name)
        FILE *f = fopen(argv[2], "wb");
        for (k = 0; f && k < NP; ++k) fprintf(f, "%s\r\n", kName[k]);
        if (f) fclose(f);
        printf("%s %s\n", f ? "wrote" : "cannot write", argv[2]);
        return f ? 0 : 1;
    }
    for (k = 0; k < NP; ++k) {
        MakePreset(k, &P[k]);
        if (!k) g_nCarried = CountCarried(&P[0]);
        CHECK(CountCarried(&P[k]) == g_nCarried + (P[k].rzEnemies != NULL));
        len[k] = FileText(&P[k], kName[k], text[k], sizeof text[k]);
        CHECK(len[k] > 0);
    }
    CHECK(g_nCarried == 5 + 2 * WT_N_ITEMS + WT_N_ENEMIES + DT_ROWS_PAGE);  // 125 (v3.119.0 PRE: + hers in two lists; 115 before; v3.85 PS: + EnemyFollow, EnemyPursuit; v3.84 113)
    CheckRelations(P);
    CheckDefaultsAgainstSource();
    CheckNewInstall();
    if (vecOnly) {
        WriteVectors(vecPath ? vecPath : "drop_vectors.json");
        printf("presetgen: vectors only; %d checks, %d failed\n", g_checks, g_fail);
        return g_fail ? 1 : 0;
    }
    for (k = 0; k < NP; ++k) {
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
        static char hdr[60000], dh[60000];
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
    printf("presetgen: %d files, %d keys each (Nightmare + 1), %d checks, %d failed\n", NP, g_nCarried, g_checks, g_fail);
    return g_fail ? 1 : 0;
}
