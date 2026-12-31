// v3.65 RZ365R: native test of W-R's settings (test\build_rzset_test.cmd): src\rando_sim.h's settings part (the ini
// words of Items / Include Room / Reroll / One Weapon Mode, the migrations' readers, the Reroll row's order, the visit
// salt with Reroll Off, the game mode only in a game, the One Weapon predicate, the New Game seed's once-per-room-load
// rule, the hidden number keys) and src\wtstore_sim.h (the section text, the log texts, the tally), plus the weight
// sections through the real GetPrivateProfileSectionA / WritePrivateProfileSectionA on a scratch ini (test\out\): the
// pre-release splits written back once, ratios, ClassTilt kept, the next section's notes kept, the note line never read
// back. Spec: staging\v365_rando\DESIGN.md r4 sections 1, 2, 8; V365_LAYOUT.md L365-1 / L365-2.
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/rando_sim.h"
#include "../src/wtstore_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// a "\0"-separated section text holds this whole line ("*key" = a line starting with key)
static int SectHas(const char *buf, const char *line)
{
    const char *p;
    for (p = buf; *p; p += strlen(p) + 1)
        if (!strcmp(p, line) || (line[0] == '*' && strstr(p, line + 1) == p)) return 1;
    return 0;
}
static unsigned Sum(const unsigned *s, int n)
{
    unsigned t = 0;
    int i;
    for (i = 0; i < n; ++i) t += s[i];
    return t;
}

// ---------------------------------------------------------------- rando_sim.h: the settings part
static void TestWords(void)
{
    int k;
    // Items: the new words, the numbers, the old words (read as the new values and flagged for the rewrite)
    CHECK(RzItemsOfText("Off") == RZI_OFF && RzItemsOfText(" same world ") == RZI_WORLD && RzItemsOfText("ALL WORLDS") == RZI_ALL,
          "Items words");
    CHECK(RzItemsOfText("World") == RZI_WORLD && RzItemsOfText("SameWorld") == RZI_WORLD && RzItemsOfText("All") == RZI_ALL &&
          RzItemsOfText("AllWorlds") == RZI_ALL, "Items short words");
    CHECK(RzItemsOfText("0") == RZI_OFF && RzItemsOfText("1") == RZI_WORLD && RzItemsOfText("2") == RZI_ALL &&
          RzItemsOfText("3") == -1 && RzItemsOfText("") == -1 && RzItemsOfText("Same") == -1 && RzItemsOfText(NULL) == -1,
          "Items numbers and junk");
    CHECK(RzItemsOfText("Shuffle") == RZI_WORLD && RzItemsOfText(" random") == RZI_ALL && RzItemsOld("shuffle") &&
          RzItemsOld("Random ") && !RzItemsOld("Same World") && !RzItemsOld("All Worlds") && !RzItemsOld("1") && !RzItemsOld(NULL),
          "v3.64's Shuffle -> Same World, Random -> All Worlds, flagged for the one rewrite");
    for (k = 0; k < RZI_N; ++k) CHECK(RzItemsOfText(kRzItemsName[k]) == k && !RzItemsOld(kRzItemsName[k]), "Items round trip %d", k);
    CHECK(!strcmp(kRzItemsName[RZI_WORLD], "Same World") && !strcmp(kRzItemsName[RZI_ALL], "All Worlds") &&
          RZI_OFF == 0 && RZI_WORLD == 1 && RZI_ALL == 2 &&
          RZI_ALL == WT_RZI_ALL, "Items values (the layout's words; v3.64's numbers; weights_sim.h WT_RZI_ALL)");
    // Include Room (and One Weapon Mode): On / Off; v3.64's Room302 read once
    CHECK(RzOnOffOfText("On") == 1 && RzOnOffOfText("off") == 0 && RzOnOffOfText("Yes") == 1 && RzOnOffOfText("0") == 0 &&
          RzOnOffOfText("Same World") == -1, "Include Room / One Weapon Mode words");
    {
        static const char *const kOn[] = { "Shuffle", "random", "In", "On", "Yes", "1", "2" };
        static const char *const kOff[] = { "Off", "out", "No", "0" };
        static const char *const kJunk[] = { "", "Inside", "3", "Same World", "maybe" };
        for (k = 0; k < (int)(sizeof kOn / sizeof kOn[0]); ++k) CHECK(RzInclOfRoom302(kOn[k]) == 1, "Room302 %s -> On", kOn[k]);
        for (k = 0; k < (int)(sizeof kOff / sizeof kOff[0]); ++k) CHECK(RzInclOfRoom302(kOff[k]) == 0, "Room302 %s -> Off", kOff[k]);
        for (k = 0; k < (int)(sizeof kJunk / sizeof kJunk[0]); ++k) CHECK(RzInclOfRoom302(kJunk[k]) == -1, "Room302 \"%s\" -> unknown", kJunk[k]);
        CHECK(RzInclOfRoom302(NULL) == -1, "Room302 missing");
    }
    // Reroll: Off new; v3.55's PerVisit words stay unknown in this key
    CHECK(RzRerollOfText("Off") == RZR_OFF && RzRerollOfText("By Room") == RZR_ROOM && RzRerollOfText(" by world") == RZR_WORLD &&
          RzRerollOfText("On") == -1 && RzRerollOfText("No") == -1 && RzRerollOfText("") == -1, "Reroll words");
    for (k = 0; k < RZR_N; ++k) CHECK(RzRerollOfText(kRzRerollName[k]) == k, "Reroll round trip %d", k);
    CHECK(RZR_ROOM == 0 && RZR_WORLD == 1 && RZR_OFF == 2 && RZR_N == 3, "Reroll values (PHASE0 decision 9)");
    // the row lists Off / By World / By Room (V365_LAYOUT L365-1): row <-> value
    CHECK(!strcmp(kRzRerollName[kRzRerollRow[0]], "Off") && !strcmp(kRzRerollName[kRzRerollRow[1]], "By World") &&
          !strcmp(kRzRerollName[kRzRerollRow[2]], "By Room"), "the Reroll row's order is the layout's");
    for (k = 0; k < RZR_N; ++k) CHECK(RzRerollRowOf(kRzRerollRow[k]) == k, "row %d round trip", k);
    // the defaults (the user's Q1 / Q6; Codex L365-02)
    CHECK(RZ_ITEMS_DEFAULT == RZI_OFF && RZ_INCL_DEFAULT == 0 && RZ_REROLL_DEFAULT == RZR_OFF && RZ_ONEWPN_DEFAULT == 0,
          "defaults (v3.79 E1): Items Off, Include Room Off, Reroll Off, One Weapon Mode Off");
    // v3.55 / v3.56 readers still answer (the migrations of older files)
    CHECK(RzRerollOfPerVisit(1) == RZR_ROOM && RzRerollOfPerVisit(0) == RZR_WORLD, "v3.55 PerVisit");
}
static void TestRules(void)
{
    long long last = -1;
    int bad, k;
    // Reroll's visit salt: By Room the room's entries, By World the world visit, Off none (v1's fixed draw)
    CHECK(RzVisitSaltOf(RZR_ROOM, 7, 99) == 7 && RzVisitSaltOf(RZR_WORLD, 7, 99) == 99 && RzVisitSaltOf(RZR_OFF, 7, 99) == 0,
          "visit salt");
    CHECK(RzRerollPerVisit(RZR_ROOM) && !RzRerollPerVisit(RZR_WORLD) && !RzRerollPerVisit(RZR_OFF), "per visit = By Room only");
    CHECK(RzRerollOn(RZR_ROOM) && RzRerollOn(RZR_WORLD) && !RzRerollOn(RZR_OFF) && !RzRerollOn(7), "the weights redrawn: By World / By Room");
    CHECK(!WtRerollScales(RzRerollOn(RZR_OFF), 3) && WtRerollScales(RzRerollOn(RZR_ROOM), 3) && !WtRerollScales(RzRerollOn(RZR_WORLD), 1),
          "Off never scales; Spread 1 never scales");
    // the game mode only in a game
    CHECK(RzGameModeOf(6, 0, &bad) == 0 && !bad && RzGameModeOf(6, 1, &bad) == 1 && !bad && RzGameModeOf(6, 2, &bad) == 2 && !bad,
          "in a game: the mode");
    CHECK(RzGameModeOf(3, 1, &bad) == 0 && !bad && RzGameModeOf(5, 1, &bad) == 0 && !bad && RzGameModeOf(0, 2, NULL) == 0,
          "the title, its Options: 0");
    CHECK(RzGameModeOf(6, 3, &bad) == 0 && bad && RzGameModeOf(6, 0xFFFFFFFFu, &bad) == 0 && bad, "out of range: 0, said");
    // One Weapon: weapons out only in mode 1 with One Weapon Mode Off
    CHECK(RzWeaponsOutOf(1, 0) && !RzWeaponsOutOf(1, 1) && !RzWeaponsOutOf(0, 0) && !RzWeaponsOutOf(2, 0) && !RzWeaponsOutOf(0, 1),
          "weapons out");
    // the New Game seed: the first room load after a reset (WV_FIRST) rolls, once; loads and room changes never
    CHECK(RzNewGameDue(1, 1, 10, &last) && last == 10, "a New Game's first room load rolls");
    CHECK(!RzNewGameDue(1, 1, 10, &last), "the same room load (a nested build) does not roll again");
    CHECK(!RzNewGameDue(0, 1, 11, &last) && last == 10, "a room change / a load (not WV_FIRST) never rolls");
    CHECK(RzNewGameDue(1, 1, 30, &last) && last == 30, "the next New Game rolls again");
    CHECK(!RzNewGameDue(1, 0, 40, &last) && last == 30, "hidden NewGameSeed=0: never");
    // v3.75 R1 (U-2; the user: "Let Roll Now and the Reroll rows win over a loaded save."): the seed pin
    {
        int pin = 0;
        CHECK(RzSeedOfLoad(111u, 222u, pin) == 222u, "not pinned: a load puts the save's seed back (v3.74)");
        pin = RzSeedPinAfter(pin, RZ_PIN_ROLL_NOW);
        CHECK(pin == 1 && RzSeedOfLoad(111u, 222u, pin) == 111u, "Roll Now pins: a load keeps the seed in force");
        pin = RzSeedPinAfter(pin, RZ_PIN_LOAD);
        CHECK(pin == 1 && RzSeedOfLoad(111u, 333u, pin) == 111u, "a load leaves the pin: the next load keeps it too");
        pin = RzSeedPinAfter(pin, RZ_PIN_NEW_GAME);
        CHECK(pin == 0 && RzSeedOfLoad(444u, 222u, pin) == 222u, "a New Game's fresh seed clears the pin");
        pin = RzSeedPinAfter(pin, RZ_PIN_HAND_SEED);
        CHECK(pin == 1 && RzSeedOfLoad(555u, 222u, pin) == 555u, "a Seed changed by hand in the ini pins too");
        CHECK(RzSeedOfLoad(555u, 0u, 0) == 555u && RzSeedPinAfter(0, RZ_PIN_LOAD) == 0, "no seed kept for the save: the seed stays");
    }
    // hidden number keys
    CHECK(RzIntOfText("3", 1, 100, 3, &bad) == 3 && !bad && RzIntOfText(" 100 ", 1, 100, 3, &bad) == 100 && !bad, "numbers");
    CHECK(RzIntOfText("0", 1, 100, 3, &bad) == 3 && bad && RzIntOfText("101", 1, 100, 3, &bad) == 3 && bad &&
          RzIntOfText("2.5", 1, 100, 3, &bad) == 3 && bad && RzIntOfText("-1", 0, 100, 50, &bad) == 50 && bad, "out of range / not whole");
    CHECK(RzIntOfText("", 0, 1, 1, &bad) == 1 && !bad && RzIntOfText(NULL, 0, 1, 1, &bad) == 1 && !bad, "empty: the default, silent");
    CHECK(RzIntOfText("99999999999", 0, 100, 50, &bad) == 50 && bad, "too long");
    for (k = 0; k <= 100; ++k) {
        char b[8];
        sprintf(b, "%d", k);
        CHECK(RzIntOfText(b, 0, 100, 50, &bad) == k && !bad, "WeaponSpotShare %d", k);
    }
}

// ---------------------------------------------------------------- wtstore_sim.h
static void TestSect(void)
{
    char buf[4096];
    unsigned s[WT_N_MAX], back[WT_N_MAX], len;
    WtParseInfo info;
    int list, k;
    for (list = 0; list < WT_LISTS; ++list) {
        const int n = WtListN(list);
        memcpy(s, WtDefaults(list), sizeof(unsigned) * (size_t)n);
        s[0] += 1, s[n - 1] -= (list == WT_ENEMIES ? 1 : 0);  // (a user vector, still 10000)
        if (list != WT_ENEMIES) s[1] -= 1;
        CHECK(Sum(s, list == WT_ENEMIES ? n : WT_N_HENRY) == WT_TOTAL, "list %d sums", list);  // v3.105.0 EILEEN WPN: hers on top
        len = WtSectBuild(list, s, 1, 0, buf, sizeof buf);
        CHECK(len > 0 && buf[0] == ';' && buf[len - 1] == 0 && buf[len - 2] == 0, "list %d: built (%u bytes)", list, len);
        CHECK(WtParse(list, buf, len - 1, back, &info) == 1 && !memcmp(back, s, sizeof(unsigned) * (size_t)n) && !info.unknown &&
              !info.bad && !info.splits && info.present == WT_ALL(n), "list %d: read back exactly (the note skipped)", list);
        CHECK(!SectHas(buf, "*ClassTilt"), "list %d: no ClassTilt unless kept", list);
        for (k = 8; k < 120; k += 7) CHECK(WtSectBuild(list, s, 1, 0, buf, (unsigned)k) == 0, "list %d: %d bytes too small", list, k);
    }
    // Supply's hidden ClassTilt: kept when it was in the file or is not 1
    len = WtSectBuild(WT_SUPPLY, kWtLSupply, 0, 0, buf, sizeof buf);
    {
        CHECK(len && SectHas(buf, "ClassTilt=0"), "ClassTilt 0 written");
        CHECK(WtParse(WT_SUPPLY, buf, len - 1, back, &info) == 0 && info.oldDefault && !info.unknown && !memcmp(back, kWtDefSupply, sizeof kWtDefSupply),
              "ClassTilt is a known key of the section (v3.84 RC: the v3.65 list reads as the new defaults)");
    }
    len = WtSectBuild(WT_SUPPLY, kWtLSupply, 1, 1, buf, sizeof buf);
    CHECK(len && SectHas(buf, "ClassTilt=1"), "ClassTilt 1 kept when it was in the file");
    len = WtSectBuild(WT_ITEMS, kWtLItems, 0, 1, buf, sizeof buf);
    CHECK(len && !SectHas(buf, "*ClassTilt"), "ClassTilt only in [SupplyWeights]");
    CHECK(WtSectBuild(-1, kWtLItems, 1, 0, buf, sizeof buf) == 0 && WtSectBuild(WT_LISTS, kWtLItems, 1, 0, buf, sizeof buf) == 0,
          "no such list");
    for (list = 0; list < WT_LISTS; ++list)
        CHECK(strlen(kWtSectNote[list]) < 200 && kWtSectNote[list][0] == ';' && !strchr(kWtSectNote[list], '='), "note %d", list);
}
static void TestTexts(void)
{
    char out[400];
    unsigned a[WT_N_MAX], b[WT_N_MAX];
    WtTally t;
    unsigned e[WT_N_MAX];
    int c, i;
    memcpy(a, kWtLItems, sizeof kWtLItems);
    memcpy(b, kWtLItems, sizeof kWtLItems);
    CHECK(WtDiffText(WT_ITEMS, a, b, out, sizeof out, 6) == 0 && !strcmp(out, "no change"), "no change");
    b[0] = 3121, b[2] = 306;
    c = WtDiffText(WT_ITEMS, a, b, out, sizeof out, 6);
    CHECK(c == 2 && !strcmp(out, "Drink 21.21 -> 31.21, Kit 13.06 -> 3.06"), "two changes: %s", out);
    for (i = 9; i < 30; ++i) b[i] = a[i] + 1;
    c = WtDiffText(WT_ITEMS, a, b, out, sizeof out, 6);
    CHECK(c == 23 && strstr(out, "(+17 more)"), "many: %d, %s", c, out);
    c = WtDiffText(WT_ITEMS, a, b, out, 48, 6);
    CHECK(c == 23 && strlen(out) < 48, "a short buffer stays inside");
    WtTopText(WT_ITEMS, kWtLItems, 3, out, sizeof out);
    CHECK(!strcmp(out, "Drink 21.2 %, PistolAmmo 21.2 %, RevolverAmmo 21.2 %"), "top 3: %s", out);
    WtTopText(WT_ENEMIES, kWtBaseEnemies, 2, out, sizeof out);
    CHECK(!strcmp(out, "Hummer 6.6 %, SnifferDog 6.6 %"), "enemy top 2 (DESIGN 2's shown 6.6 %%): %s", out);
    memset(e, 0, sizeof e);
    WtTopText(WT_ENEMIES, e, 2, out, sizeof out);
    CHECK(!strcmp(out, "none on"), "none on");
    CHECK(WtVecKind(WT_ITEMS, kWtDefItems) == 1 && WtVecKind(WT_SUPPLY, kWtDefSupply) == 1 && WtVecKind(WT_ENEMIES, kWtDefEnemies) == 1 &&
          WtVecKind(WT_ENEMIES, kWtLEnemy) == 2 && WtVecKind(WT_ITEMS, b) == 0, "the named vectors");
    // the tally
    memset(&t, 0, sizeof t);
    memcpy(e, kWtLItems, sizeof kWtLItems);
    for (i = 0; i < 1000; ++i) WtTallyAdd(&t, WT_N_ITEMS, i % 3 == 0 ? 0 : 2, e);
    WtTallyAdd(&t, WT_N_ITEMS, -1, e);
    WtTallyAdd(&t, WT_N_ITEMS, WT_N_ITEMS, e);
    CHECK(t.draws == 1000 && t.drawn[0] == 334 && t.drawn[2] == 666 && t.eSum[0] == 2121ull * 1000, "tally counts");
    WtTallyText(WT_ITEMS, &t, 2, out, sizeof out);
    CHECK(!strcmp(out, "1000 draw(s): Drink 334 (33.4 % drawn, 21.2 % expected), PistolAmmo 0 (0.0 % drawn, 21.2 % expected)"),
          "tally text: %s", out);
    memset(&t, 0, sizeof t);
    WtTallyText(WT_ITEMS, &t, 2, out, sizeof out);
    CHECK(!strcmp(out, "0 draw(s)"), "no draws: %s", out);
}

// ---------------------------------------------------------------- the real ini calls (a scratch file)
static void PutText(const char *path, const char *text)
{
    FILE *f = fopen(path, "wb");
    if (f) {
        fputs(text, f);
        fclose(f);
    }
}
static char *GetText(const char *path)
{
    static char b[16384];
    FILE *f = fopen(path, "rb");
    size_t n = 0;
    b[0] = 0;
    if (f) {
        n = fread(b, 1, sizeof b - 1, f);
        fclose(f);
    }
    b[n] = 0;
    return b;
}
static void TestIni(void)
{
    char path[MAX_PATH], sect[4096], buf[4096];
    unsigned s[WT_N_MAX], s2[WT_N_MAX];
    WtParseInfo info;
    DWORD len;
    unsigned blen;
    int i;
    const char *f;
    GetFullPathNameA("out\\rzset_scratch.ini", MAX_PATH, path, NULL);
    PutText(path,
              "; SH4REFINED\r\n[Randomizer]\r\nItems=Shuffle\r\nRoom302=Random\r\n\r\n"
              "; ITEM TYPES (a header note: before the header, inside the section above)\r\n[RandomizerItems]\r\n"
              "Drink=2\r\nKit=1\r\n\r\n"
              "[RandomizerEnemies]\r\nHummer=1\r\nSnifferDog=2\r\nTwinVictim=2\r\nGumHead=2\r\nTremer=1\r\nMush=1\r\nVictims=6\r\n"
              "Wheelchair=0\r\nCynthia=0\r\nJasper=0\r\nAndrew=0\r\nRichard=0\r\nWalter=0\r\n\r\n"
              "; SUPPLY WEIGHTS NOTE\r\n[SupplyWeights]\r\nClassTilt=0\r\nDrink=50\r\nOldKey=3\r\n\r\n"
              "; NEXT SECTION NOTE\r\n[Next]\r\nkeep=1\r\n");
    // Item Types: a partial section of ratios (missing keys take their default ratio)
    len = GetPrivateProfileSectionA("RandomizerItems", sect, sizeof sect, path);
    CHECK(len > 0 && WtParse(WT_ITEMS, sect, len, s, &info) == 1 && Sum(s, WT_N_HENRY) == WT_TOTAL && s[34] == kWtBaseItems[34] && s[0] > s[2] && s[0] < s[3] &&
          info.present == (WT_BIT(0) | WT_BIT(2)), "Items: ratios read (Drink %u, Kit %u)", s[0], s[2]);
    // Enemy Types: the pre-release keys: Mush -> Whitestool, Victims x 6, SnifferDog / TwinVictim / GumHead x 2
    len = GetPrivateProfileSectionA("RandomizerEnemies", sect, sizeof sect, path);
    CHECK(len > 0 && WtParse(WT_ENEMIES, sect, len, s, &info) == 1, "Enemies read");
    CHECK(info.splits == (WTS_MUSH | WTS_VICTIMS | WTS_SNIFFER | WTS_TWIN | WTS_GUM), "every split said (%02X)", info.splits);
    // the v3.64 mix written as pre-release ratios: a pair key (2) splits into two of 1, Victims (6) into six of 1: every
    // one of the 15 targets one count = L_enemy exactly (DESIGN 2)
    CHECK(!memcmp(s, kWtLEnemy, sizeof kWtLEnemy) && WtLegacyEnemies(s, 0), "the v3.64 mix as pre-release ratios = L_enemy (legacy draw)");
    // written back once with the new keys: re-read gives the same vector, no split left
    blen = WtSectBuild(WT_ENEMIES, s, 1, 0, buf, sizeof buf);
    CHECK(blen && WritePrivateProfileSectionA("RandomizerEnemies", buf, path), "Enemies written");
    len = GetPrivateProfileSectionA("RandomizerEnemies", sect, sizeof sect, path);
    CHECK(len > 0 && WtParse(WT_ENEMIES, sect, len, s2, &info) == 1 && !info.splits && !info.unknown &&
          info.present == WT_ALL(WT_N_ENEMIES) && !memcmp(s, s2, sizeof(unsigned) * WT_N_ENEMIES), "re-read: the same, no split again");
    CHECK(!strstr(sect, ";"), "GetPrivateProfileSectionA never returns the note");
    // Supply Weights: ClassTilt and an unknown key; the write keeps ClassTilt, drops the unknown key
    len = GetPrivateProfileSectionA("SupplyWeights", sect, sizeof sect, path);
    CHECK(len > 0 && WtParse(WT_SUPPLY, sect, len, s, &info) == 1 && info.unknown == 1, "Supply read (1 unknown key)");
    blen = WtSectBuild(WT_SUPPLY, s, (int)GetPrivateProfileIntA("SupplyWeights", "ClassTilt", 1, path), 1, buf, sizeof buf);
    CHECK(blen && WritePrivateProfileSectionA("SupplyWeights", buf, path), "Supply written");
    CHECK(GetPrivateProfileIntA("SupplyWeights", "ClassTilt", 7, path) == 0 && GetPrivateProfileIntA("SupplyWeights", "OldKey", 7, path) == 7,
          "ClassTilt kept, the unknown key gone");
    // the file: every note before a header kept, the [Next] section untouched, the notes of ours in place
    f = GetText(path);
    CHECK(strstr(f, "; NEXT SECTION NOTE\r\n[Next]\r\nkeep=1") != NULL, "the next section's note and keys kept");
    CHECK(strstr(f, "; SUPPLY WEIGHTS NOTE\r\n[SupplyWeights]") != NULL, "the Supply section's own note (before its header) kept");
    CHECK(strstr(f, kWtSectNote[WT_ENEMIES]) && strstr(f, kWtSectNote[WT_SUPPLY]), "our notes are in the file");
    CHECK(strstr(f, "Mush") == NULL && strstr(f, "Victims=") == NULL && strstr(f, "GumHead2=") && strstr(f, "Victim14="),
          "the pre-release keys replaced by the new ones");
    CHECK(GetPrivateProfileIntA("Next", "keep", 0, path) == 1, "[Next] still read");
    // no section at all: the defaults, silently
    CHECK(GetPrivateProfileSectionA("Nothing", sect, sizeof sect, path) == 0 && WtParse(WT_ITEMS, NULL, 0, s, &info) == 0 &&
          !memcmp(s, kWtDefItems, sizeof kWtDefItems) && !info.allZero, "no section: the defaults");
    // every edit-like vector of 10000 written and read back exactly (all three lists, many vectors)
    for (i = 0; i < 60; ++i) {
        const int list = i % 3, n = WtListN(list);
        int j;
        unsigned long long ent = 0x9E3779B97F4A7C15ull * (unsigned)(i + 1);
        memcpy(s, WtDefaults(list), sizeof(unsigned) * (size_t)n);
        if (list == WT_SUPPLY) for (j = 9; j < n; ++j) s[j] = 0;  // (zeros stay zero: give Supply some on entries)
        if (list == WT_SUPPLY) s[9] = 5, s[0] -= 5;
        {   // v3.77.1: a varied vector over the on entries (WtRollWeights is gone with the Roll Weights rows)
            unsigned long long w[64];
            unsigned out[64];
            for (j = 0; j < n; ++j) w[j] = s[j] ? 1000ull + WtHash4((unsigned)ent, (unsigned)(ent >> 32), (unsigned)j, 0x524F4C4Cu) % 100000u : 0ull;
            if (WtApportion64(WT_TOTAL, w, n, out)) memcpy(s, out, sizeof(unsigned) * (size_t)n);
        }
        blen = WtSectBuild(list, s, 1, 0, buf, sizeof buf);
        CHECK(blen && WritePrivateProfileSectionA(kWtSect[list], buf, path), "vector %d written", i);
        len = GetPrivateProfileSectionA(kWtSect[list], sect, sizeof sect, path);
        CHECK(len > 0 && WtParse(list, sect, len, s2, &info) == 1 && !memcmp(s, s2, sizeof(unsigned) * (size_t)n) && !info.unknown,
              "vector %d (list %d) read back exactly", i, list);
    }
    DeleteFileA(path);
}

int main(void)
{
    TestWords();
    TestRules();
    TestSect();
    TestTexts();
    TestIni();
    printf("rzset_test: %d check(s), %d failure(s)\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
