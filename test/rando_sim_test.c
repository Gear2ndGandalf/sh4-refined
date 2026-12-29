// v3.48 RZ348: native test of src\rando_sim.h (test\build_rando_test.cmd): the [Randomizer] texts and the seed, the script
// scan on the stock exe (SH4Decomp orig\sh4.exe: 137 plain pickups, the per-visit table, Room 302's 18; round 2: the 27
// weapon spots, their records and scripts, the weapons a spot may take) and on made-up scripts (the runner's flush rule,
// the exclusions, reads outside the window), Random's groups against drops.inc, the plans (Off changes nothing; Shuffle
// keeps each visit's counts, puts every weapon where it may lie and, fixed, the shared slots of both halves; Random draws
// the specials only with Keep Specials Off, weapons at the right share, never an owned one or one twice in a room, and
// with Change Each Visit a new item at the room's next visit; Room 302 Out; the seed decides), the record words a weapon
// spot gets, patch-and-restore.
// v3.65 RZ365B (DESIGN.md r4 sections 3, 10): the plans are Item Types now: the legacy draw = v3.64's Random picks
// (compared with v3.64.0's own code, test\rando_v364_ref.c), the weighted draw (fits, never placeable, owned, Same World
// sets, the shares, the weapon-spot rule), One Weapon (game mode 1: the Subway row, weapon spots, weapons out), Include
// Room, the reroll keys and By Room's per-room shares, the all-zero cases, the menu's mask. Shuffle and Keep Specials are gone.
// Usage: out\rando_sim_test.exe [path of the stock sh4.exe]
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#define DROP_PURE_ONLY
#include "../src/drops.inc"
#include "../src/rando_sim.h"

static int g_fail, g_n;
// v3.65 RZ365B: test\rando_v364_ref.c, v3.64.0's plan in its own translation unit (the identical-pick reference)
int Ref364Init(const unsigned char *img);
void Ref364Plan(int stage, unsigned seed, const unsigned *roomSalt, unsigned roomAll, unsigned long long owned,
                const unsigned char *taken, unsigned char *out0, unsigned char *pool0, unsigned *rec0, unsigned char *out1,
                unsigned char *pool1, unsigned *rec1);

#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// ---------------------------------------------------------------- the exe as mapped (sections at their VAs)
static unsigned char *g_img;
static unsigned g_imgSize;
static int LoadExe(const char *path)
{
    FILE *f = fopen(path, "rb");
    unsigned char *d;
    long n;
    unsigned pe, nsec, so, i, size;
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    d = (unsigned char *)malloc((size_t)n);
    if (!d || fread(d, 1, (size_t)n, f) != (size_t)n) return fclose(f), 0;
    fclose(f);
    memcpy(&pe, d + 0x3C, 4);
    nsec = *(unsigned short *)(d + pe + 6);
    so = pe + 24 + *(unsigned short *)(d + pe + 20);
    memcpy(&size, d + pe + 24 + 56, 4);  // SizeOfImage
    g_img = (unsigned char *)calloc(size, 1);
    g_imgSize = size;
    for (i = 0; i < nsec; ++i) {
        unsigned vs, va, rs, rp;
        memcpy(&vs, d + so + 40 * i + 8, 4);
        memcpy(&va, d + so + 40 * i + 12, 4);
        memcpy(&rs, d + so + 40 * i + 16, 4);
        memcpy(&rp, d + so + 40 * i + 20, 4);
        if (va + (rs < vs || !vs ? rs : vs) <= size) memcpy(g_img + va, d + rp, rs < vs || !vs ? rs : vs);
    }
    free(d);
    return 1;
}
static unsigned ImgU32(unsigned va)
{
    unsigned v = 0;
    if (va >= 0x400000u && va - 0x400000u + 4 <= g_imgSize) memcpy(&v, g_img + (va - 0x400000u), 4);
    return v;
}
static RzWin ExeWin(void)  // as randomizer.inc RzWindow: the pickup records / scripts / item tables .. the room scripts
{
    RzWin w;
    w.base = g_img + (RZ_DATA_LO - 0x400000u), w.lo = RZ_DATA_LO, w.hi = RZ_SCRIPT_HI;
    return w;
}

// ---------------------------------------------------------------- texts
static void TestTexts(void)
{
    CHECK(RzItemsOfText("Off") == RZI_OFF && RzItemsOfText("shuffle") == RZI_WORLD && RzItemsOfText(" RANDOM ") == RZI_ALL,
          "Items names");
    CHECK(RzItemsOfText("0") == 0 && RzItemsOfText("1") == 1 && RzItemsOfText("2") == 2 && RzItemsOfText("3") == -1 &&
          RzItemsOfText("") == -1 && RzItemsOfText("Randomize") == -1 && RzItemsOfText(NULL) == -1, "Items numbers and junk");
    CHECK(RzOnOffOfText("On") == 1 && RzOnOffOfText("off") == 0 && RzOnOffOfText("1") == 1 && RzOnOffOfText("0") == 0 &&
          RzOnOffOfText("yes") == 1 && RzOnOffOfText("maybe") == -1 && RzOnOffOfText("") == -1, "KeepSpecials / PerVisit texts");
    CHECK(RzR302OfText("In") == 1 && RzR302OfText("out") == 0 && RzR302OfText("On") == 1 && RzR302OfText("0") == 0 &&
          RzR302OfText("Inside") == -1, "Room302 texts");
    CHECK(RzSeedOfText("1") == 1u && RzSeedOfText(" 4294967295 ") == 4294967295u && RzSeedOfText("4294967296") == 0 &&
          RzSeedOfText("0") == 0 && RzSeedOfText("") == 0 && RzSeedOfText("12a") == 0 && RzSeedOfText("-5") == 0 &&
          RzSeedOfText("00000000123") == 0 && RzSeedOfText("0000000123") == 123u && RzSeedOfText(NULL) == 0, "Seed texts");
    CHECK(RZ_ITEMS_DEFAULT == RZI_OFF && RZ_INCL_DEFAULT == 0 && RZ_ONEWPN_DEFAULT == 0 && RZ_REROLL_DEFAULT == RZR_OFF,
          "the defaults (v3.79 E1): Items Off, Include Room Off, One Weapon Mode Off (Q6), Reroll Off");  // v3.56 RI356  // v3.65 RZ365R (W-R: the settings part's defaults; test\rzset_test.c has the rest)
    {
        unsigned a = RzSeedRoll(1, 2, 3), b = RzSeedRoll(1, 2, 4);
        CHECK(a && b && a != b && RzSeedRoll(0, 0, 0) != 0, "seed rolls (never 0)");
    }
    CHECK(RzIsHenryWeapon(0x10) && RzIsHenryWeapon(0x15) && !RzIsHenryWeapon(0x16) && RzIsHenryWeapon(0x2B) &&
          !RzIsHenryWeapon(0x2C) && RzIsHenryWeapon(0x2D) && !RzIsHenryWeapon(0x2E) && RzIsHenryWeapon(0x35) &&
          !RzIsHenryWeapon(0x36) && !RzIsHenryWeapon(0x80) && !RzIsHenryWeapon(0x0B), "Henry's weapons (no broken ones, no Eileen's)");
    CHECK(!strcmp(RzItemName(0x35), "Chainsaw") && !strcmp(RzItemName(0x10), "Pistol") && !strcmp(RzItemName(0x2B), "Putter") &&
          !strcmp(RzItemName(0x31), "Pickaxe of Despair"), "weapon names");
    CHECK(RzVisitKey(1234, 0) == 1234 && RzVisitKey(1234, 1) != 1234 && RzVisitKey(1234, 1) != RzVisitKey(1234, 2), "visit keys");
}

// ---------------------------------------------------------------- v3.56 RI356: the new rows' words and v3.55's migrations
static void TestMigrations(void)
{
    int old, i;
    // Specials: v3.55's KeepSpecials turned round (KeepSpecials On = they stay = Specials Off)
    CHECK(RzSpecialsOfKeep(1) == 0 && RzSpecialsOfKeep(0) == 1, "KeepSpecials On -> Specials Off, Off -> On");
    CHECK(RzSpecialsOfKeep(RzOnOffOfText("On")) == 0 && RzSpecialsOfKeep(RzOnOffOfText("off")) == 1 &&
          RzSpecialsOfKeep(RzOnOffOfText("Yes")) == 0, "KeepSpecials texts migrate");
    // Room302: the new words, and v3.55's In / Out (In = drawn like Items: the Items value in force)
    CHECK(RzR302Parse("Off", RZI_ALL, &old) == RZI_OFF && !old && RzR302Parse(" shuffle ", RZI_ALL, &old) == RZI_WORLD && !old &&
          RzR302Parse("Random", RZI_OFF, &old) == RZI_ALL && !old && RzR302Parse("0", 1, &old) == RZI_OFF && !old &&
          RzR302Parse("2", 1, &old) == RZI_ALL && !old, "Room302 new words (no migration)");
    for (i = 0; i < RZI_N; ++i) {
        CHECK(RzR302Parse("In", i, &old) == i && old, "Room302 In with Items %s -> %s", kRzItemsName[i], kRzItemsName[i]);
        CHECK(RzR302Parse("On", i, &old) == i && old && RzR302Parse("1", i, &old) == i && old, "Room302 On / 1 -> the Items value");
        CHECK(RzR302Parse("Out", i, &old) == RZI_OFF && old && RzR302Parse("No", i, &old) == RZI_OFF && old, "Room302 Out / No -> Off");
    }
    CHECK(RzR302Parse("In", 7, &old) == RZ_ITEMS_DEFAULT && old, "Room302 In with an Items value out of range: the default");
    CHECK(RzR302Parse("Inside", 1, &old) == -1 && RzR302Parse("", 1, &old) == -1 && RzR302Parse(NULL, 1, &old) == -1, "Room302 junk");
    CHECK(!strcmp(kRzR302Name[0], "Off") && !strcmp(kRzR302Name[1], "Shuffle") && !strcmp(kRzR302Name[2], "Random"),
          "Room302 writes Off / Shuffle / Random");
    // Reroll: By Room / By World; v3.55's PerVisit On -> By Room, Off (one fixed draw a seed) -> By World
    CHECK(RzRerollOfText("By Room") == RZR_ROOM && RzRerollOfText(" by world ") == RZR_WORLD && RzRerollOfText("ByRoom") == RZR_ROOM &&
          RzRerollOfText("World") == RZR_WORLD && RzRerollOfText("On") == -1 && RzRerollOfText("") == -1 && RzRerollOfText(NULL) == -1,
          "Reroll words");
    CHECK(RzRerollOfPerVisit(1) == RZR_ROOM && RzRerollOfPerVisit(0) == RZR_WORLD, "PerVisit On -> By Room, Off -> By World");
    CHECK(!strcmp(kRzRerollName[RZR_ROOM], "By Room") && !strcmp(kRzRerollName[RZR_WORLD], "By World"), "Reroll writes its words");
    // (v3.65 RZ365B: the stage's mode is Include Room's now: TestIncludeRoom)
}

// ---------------------------------------------------------------- Random's groups = Supply Drops'
static int SameW(const RzItemW *a, const DropItem *b, int n)
{
    int i;
    for (i = 0; i < n; ++i)
        if (a[i].item != b[i].item || a[i].weight != b[i].weight) return 0;
    return 1;
}
static void TestGroups(void)
{
    int i, k, hist[12], keepHist[12], n = 200000;
    CHECK(SameW(kRzCommon, kDropCommon, 3) && SameW(kRzUncommon, kDropUncommon, 2) && SameW(kRzRare, kDropRare, 4) &&
          DROP_N_COMMON == 3 && DROP_N_UNCOMMON == 2 && DROP_N_RARE == 4, "Random's groups are drops.inc's");
    for (i = 1; i <= 11; ++i) CHECK(i == 6 || i == 7 || !strcmp(RzItemName(i), DropItemName(i)), "item name %d", i);
    memset(hist, 0, sizeof hist), memset(keepHist, 0, sizeof keepHist);
    for (k = 0; k < n; ++k) {
        const int a = RzRandomItem(RzHash4(k, 7, 0, 0), 0), b = RzRandomItem(RzHash4(k, 7, 0, 0), 1);
        CHECK(RzIsConsumable(a) && RzIsConsumable(b), "a drawn item is a pickup item (%d %d)", a, b);
        ++hist[a], ++keepHist[b];
    }
    {   // shares: common 91/137 a third each, uncommon 28/137 (Kit 2 : Candle 1), rare 18/137 a quarter each
        const double c = 91.0 / 137 / 3, kit = 28.0 / 137 * 2 / 3, cand = 28.0 / 137 / 3, r = 18.0 / 137 / 4;
        const double e[12] = { 0, c, c, r, cand, r, 0, 0, r, c, r, kit };
        for (i = 1; i <= 11; ++i) {
            const double got = (double)hist[i] / n;
            CHECK(got > e[i] - 0.006 && got < e[i] + 0.006, "Random share of %s %.4f (want %.4f)", RzItemName(i), got, e[i]);
        }
        CHECK(!keepHist[4] && !keepHist[5] && !keepHist[8], "Keep Specials On: Random never draws a Candle, Sword or Medallion");
        CHECK(keepHist[0x0B] > n * 0.19 && keepHist[0x0A] > n * 0.06 && keepHist[3] > n * 0.06,
              "Keep Specials On: their groups keep the others (Kit %d, Ampoule %d, Silver %d)", keepHist[0x0B], keepHist[0x0A], keepHist[3]);
    }
}

// ---------------------------------------------------------------- the stock exe
static RzScan g_sc[RZ_STAGES][2];
static int g_has1[RZ_STAGES];
static RzWeapons g_wt;
static void TestExe(const char *path)
{
    int stage, v, total = 0, wtotal = 0, cnt[RZ_ITEM_N], wcnt[RZ_ITEM_N], r302 = 0, kind4 = 0, scripts = 0, i;
    unsigned seen[32];
    RzWin w;
    if (!LoadExe(path)) {
        CHECK(0, "the stock exe %s could not be read", path);
        return;
    }
    w = ExeWin();
    CHECK(Ref364Init(g_img), "v3.64.0's reference scanned the exe");  // v3.65 RZ365B
    RzWeaponsInit(&w, &g_wt);
    memset(cnt, 0, sizeof cnt), memset(wcnt, 0, sizeof wcnt);
    for (stage = 0; stage < RZ_STAGES; ++stage) {
        const unsigned p0 = ImgU32(0x6553A4u + 4 * stage), p1 = ImgU32(0x6553D8u + 4 * stage);
        g_has1[stage] = p1 != p0;
        for (v = 0; v < 1 + g_has1[stage]; ++v) {
            const unsigned p = v ? p1 : p0;
            int dup = 0, k;
            CHECK(RzScanScript(&w, p, &g_sc[stage][v]) && !g_sc[stage][v].overflow, "stage %d visit %d scans", stage, v);
            RzWeaponsAdd(&g_wt, &g_sc[stage][v]);
            for (k = 0; k < scripts; ++k) dup |= seen[k] == p;
            if (dup) continue;
            seen[scripts++] = p;
            CHECK(RzStockMatch(stage, v, p, &g_sc[stage][v]) == 1, "stage %d visit %d: the stock table (%d plain, %d weapon spots)",
                  stage, v, g_sc[stage][v].nPlain, g_sc[stage][v].nWeapon);
            total += g_sc[stage][v].nPlain;
            wtotal += g_sc[stage][v].nWeapon;
            kind4 += g_sc[stage][v].kind4;
            for (i = 0; i < g_sc[stage][v].n; ++i) {
                const RzSlot *s = &g_sc[stage][v].s[i];
                CHECK(s->va >= RZ_SCRIPT_LO && s->va < RZ_SCRIPT_HI && ImgU32(s->va) == s->item, "the item word of a slot holds its item");
                CHECK(g_sc[stage][v].roomStart[s->room] != 0, "a slot's room has a start");
                if (s->kind == RZK_PLAIN) {
                    ++cnt[s->item];
                    if (RzIsRoom302(stage)) ++r302;
                    CHECK(!s->recVa && !s->rec, "a plain slot has no record word");
                } else {
                    ++wcnt[s->item];
                    CHECK(s->recVa >= RZ_SCRIPT_LO && s->recVa < RZ_SCRIPT_HI && ImgU32(s->recVa) == s->rec &&
                          RzSimpleRecord(&w, s->rec, s->item), "a weapon spot's record word holds its simple record");
                }
            }
        }
    }
    CHECK(scripts == 17 && total == RZ_STOCK_TOTAL && kind4 == 273, "17 scripts, 137 plain of 273 kind-4 (got %d, %d, %d)", scripts, total, kind4);
    CHECK(wtotal == RZ_STOCK_WEAPON, "27 weapon spots (%d)", wtotal);
    CHECK(cnt[1] == 46 && cnt[9] == 40 && cnt[4] == 16 && cnt[0x0B] == 12 && cnt[8] == 8 && cnt[2] == 5 && cnt[0x0A] == 4 &&
          cnt[5] == 4 && cnt[3] == 2 && !cnt[6] && !cnt[7] && !cnt[0], "the report's item counts (46 40 16 12 8 5 4 4 2)");
    CHECK(r302 == 18, "18 in Room 302 (%d)", r302);
    CHECK(wcnt[0x11] == 2 && wcnt[0x14] == 4 && wcnt[0x2D] == 2 && wcnt[0x30] == 4 && wcnt[0x31] == 3 && wcnt[0x33] == 2 &&
          wcnt[0x35] == 2 && wcnt[0x1F] == 1 && wcnt[0x1D] == 2 && wcnt[0x15] == 1 && wcnt[0x17] == 1 && wcnt[0x2B] == 2 &&
          wcnt[0x1B] == 1 && !wcnt[0x10] && !wcnt[0x12] && !wcnt[0x13] && !wcnt[0x2F] && !wcnt[0x32] && !wcnt[0x34],
          "the weapon spots' weapons (distinct scripts; never the Pistol, Steel Pipe, Knife, Spade, Stun Gun, Torch)");
    {   // the weapon table: models, default scripts, simple records
        CHECK(!g_wt.m57[0x12] && !g_wt.m57[0x13] && !g_wt.m57[0x2F] && !g_wt.m57[0x32] && g_wt.m57[0x10] && g_wt.m57[0x35] &&
              g_wt.m57[0x14], "model files: Steel Pipe / Spade (file 4), Knife / Stun Gun (0x1C) not in wp_model.bin");
        CHECK(g_wt.def[0x14] && g_wt.def[0x2D] && g_wt.def[0x33] && g_wt.def[0x19] && !g_wt.def[0x10] && !g_wt.def[0x11] &&
              !g_wt.def[0x30] && !g_wt.def[0x31] && !g_wt.def[0x34] && !g_wt.def[0x35], "default scripts");
        CHECK(g_wt.rec[0x11] == 0x62ADA8u && g_wt.rec[0x30] && g_wt.rec[0x31] && g_wt.rec[0x35] == 0x62AEDCu && !g_wt.rec[0x10] &&
              !g_wt.rec[0x34], "simple records (the Pistol and the Torch have none: keyed)");
        CHECK(RzWeaponFits(&g_wt, 0x14, 0) && !RzWeaponFits(&g_wt, 0x35, 0) && RzWeaponFits(&g_wt, 0x35, 1) &&
              !RzWeaponFits(&g_wt, 0x10, 1) && !RzWeaponFits(&g_wt, 0x12, 1) && !RzWeaponFits(&g_wt, 0x34, 1) &&
              !RzWeaponFits(&g_wt, 0x16, 1), "which weapon fits where");
        CHECK(RzModelFile(&w, 0x11) == 0x57 && RzModelFile(&w, 0x30) == 0x57 && RzModelFile(&w, 0x31) == 0x57 && RzModelFile(&w, 0x35) == 0x57 &&
              RzModelFile(&w, 0x2F) == 4 && RzModelFile(&w, 0x12) == 4 && RzModelFile(&w, 0x13) == 0x1C && RzModelFile(&w, 0x32) == 0x1C,
              "v3.67 WP367: the Revolver, Rusty Axe, Pickaxe and Chainsaw in wp_model.bin (0x57, every world's list); the Spade / Steel "
              "Pipe in item_model2.bin (4), the Knife / Stun Gun in event_rl03_cmn.bin (0x1C)");
        CHECK(RzDefaultScript(&w, 1) && RzDefaultScript(&w, 5) && RzDefaultScript(&w, 0x0B) && RzModelFile(&w, 1) == 3 &&
              RzModelFile(&w, 5) == 0x57 && RzModelFile(&w, 6) == -1, "consumables: default scripts, models");
        CHECK(!RzSimpleRecord(&w, 0x61AFFCu, 0x10) && !RzSimpleRecord(&w, 0x622620u, 0x35) && !RzSimpleRecord(&w, 0x62244Cu, 0x34) &&
              RzSimpleRecord(&w, 0x62AEDCu, 0x35) && !RzSimpleRecord(&w, 0x62AEDCu, 0x34),
              "keyed / conditioned records are not simple (Room 302's Pistol, the Forest's Chainsaw, the Torch)");
    }
    for (stage = 1; stage <= 5; ++stage) {  // every 1st-half plain slot is in the 2nd half too, same bit, same item
        int ok = g_has1[stage];
        for (i = 0; ok && i < g_sc[stage][0].n; ++i) {
            int j, f = 0;
            if (g_sc[stage][0].s[i].kind != RZK_PLAIN) continue;
            for (j = 0; j < g_sc[stage][1].n; ++j)
                f |= g_sc[stage][1].s[j].room == g_sc[stage][0].s[i].room && g_sc[stage][1].s[j].taken == g_sc[stage][0].s[i].taken &&
                     g_sc[stage][1].s[j].item == g_sc[stage][0].s[i].item;
            ok = f;
        }
        CHECK(ok, "stage %d: the 1st half's plain slots are the 2nd half's too", stage);
    }
    CHECK(g_sc[1][0].n == 9 && g_sc[1][1].n == 9, "Room 302: 9 + 9");
    {
        const RzScan *a = &g_sc[2][0], *b = &g_sc[2][1];
        CHECK(RzVisitOfRoom(a, b, 5, a->roomStart[5]) == 0 && RzVisitOfRoom(a, b, 5, b->roomStart[5]) == 1 &&
              RzVisitOfRoom(a, b, 5, 0x12345678u) == -1 && RzVisitOfRoom(a, NULL, 5, b->roomStart[5]) == -1 &&
              RzVisitOfRoom(a, b, 300, a->roomStart[5]) == -1, "the visit of a room start");
    }
    {
        RzScan t = g_sc[2][1];
        for (i = 0; i < t.n && t.s[i].kind != RZK_PLAIN; ++i) {}
        t.s[i].item = t.s[i].item == 1 ? 9 : 1;
        CHECK(RzStockMatch(2, 1, ImgU32(0x6553D8u + 8), &t) == 0 && RzStockMatch(2, 1, 0x655420u, &g_sc[2][1]) == 0 &&
              RzStockMatch(13, 0, 0, &t) == -1, "a changed scan or another script start is refused");
    }
}

// ---------------------------------------------------------------- plans on the stock scripts (v3.65 RZ365B: Item Types)
// test\rando_v364_ref.c: v3.64.0's rando_sim.h verbatim (test\rando_v364_ref.h) in its own translation unit, so the legacy
// draw is compared with the real v3.64 code, not a copy of it
// (Ref364Init / Ref364Plan: declared at the top)
static RzPlanIn In(int mode, unsigned seed, const unsigned *rooms, unsigned roomAll, unsigned long long owned, const RzWeapons *wt)
{
    RzPlanIn in;
    memset(&in, 0, sizeof in);
    in.mode = mode, in.seed = seed, in.roomSalt = rooms, in.roomAll = roomAll, in.owned = owned, in.wt = wt, in.taken = NULL;
    in.E = WT_ALL(WT_N_ITEMS) & ~WtMaskNeverPlace() & ~WtItemMaskOwned(owned);
    in.e = kWtLItems;
    in.spotShare = RZ_SPOT_SHARE_DEFAULT;
    return in;
}
// the plan's eligible set and shares as RzPlanNow builds them (W-R's WtPlanShares without a reroll: WtEffective over E)
static unsigned g_eBuf[8][WT_N_ITEMS];
static void Shares(RzPlanIn *in, int slot, const unsigned *s, int worldOn, WtMask world)
{
    WtMask E;
    RzItemMaskWhy(&E, NULL, 1, worldOn, world, in->owned, in->weaponsOut, 1);
    in->E = E;
    in->e = WtEffective(s, WT_N_ITEMS, E, g_eBuf[slot]) ? g_eBuf[slot] : NULL;
}
static int Counts(const RzScan *v, const unsigned char *items, const unsigned char *pool, int *c)
{
    int i, n = 0;
    memset(c, 0, RZ_ITEM_N * sizeof(int));
    for (i = 0; i < v->n; ++i)
        if (pool[i]) ++c[items[i]], ++n;
    return n;
}
typedef struct { unsigned char o[RZ_VMAX], p[RZ_VMAX]; unsigned r[RZ_VMAX]; RzPlanStat s; } VPlan;
static void Plan(const RzPlanIn *in, int stage, VPlan *a, VPlan *b)
{
    RzPlanStage(in, stage, &g_sc[stage][0], g_has1[stage] ? &g_sc[stage][1] : NULL, a->o, a->p, a->r, &a->s, b->o, b->p, b->r, &b->s);
}
// every planned item may lie at its spot, the record word fits it
static void CheckFit(const RzPlanIn *in, const RzScan *sc, const VPlan *pl, int stage, int v)
{
    int i;
    for (i = 0; i < sc->n; ++i) {
        const RzSlot *s = &sc->s[i];
        const int it = pl->o[i];
        CHECK(RzIsConsumable(it) || (RzIsHenryWeapon(it) && in->wt && RzWeaponFits(in->wt, it, s->kind == RZK_WEAPON)),
              "stage %d visit %d slot %d: %02X may lie at a %s spot", stage, v, i, it, s->kind == RZK_WEAPON ? "weapon" : "plain");
        if (s->kind == RZK_PLAIN) continue;
        if (it == s->item) CHECK(pl->r[i] == s->rec, "an unchanged weapon spot keeps its record");
        else if (RzIsConsumable(it) || in->wt->def[it]) CHECK(pl->r[i] == 0, "a consumable / default-script weapon: the default record");
        else CHECK(pl->r[i] == in->wt->rec[it] && pl->r[i], "a weapon without a default script: its simple record");
    }
}
static int IsOneChoice(int stage, const RzSlot *s)
{
    return stage == 2 && s->room == 1 && s->taken >= 11 && s->taken <= 21;
}
// v3.65 FIX1 R1: RzOneChoiceSlot answers for game modes 1 and 2 only, the row's eleven bits only
static void TestOneChoiceModes(void)
{
    RzSlot s;
    int gm, b, bad = 0;
    memset(&s, 0, sizeof s);
    s.room = 1;
    for (gm = -1; gm <= 4; ++gm)
        for (b = 0; b < 64; ++b) {
            s.taken = (unsigned char)b;
            bad += RzOneChoiceSlot(gm, 2, &s) != ((gm == 1 || gm == 2) && b >= 11 && b <= 21);
            bad += RzOneChoiceSlot(gm, 3, &s) != 0;
        }
    s.room = 2, s.taken = 12;
    CHECK(!bad && !RzOneChoiceSlot(2, 2, &s), "v3.65 FIX1 R1: the one-choice row = 2:1 bits 11..21 in game modes 1 (One Weapon) and "
          "2 (All Weapons) only (%d wrong)", bad);
}
// v3.65 FIX1 R4: the saves' seeds (RzSd*): one entry a key (the newest seed), the oldest goes when full, never a seed 0,
// the file's bytes round-trip, a damaged file reads as none
static void TestSaveSeeds(void)
{
    static RzSdStore s, t;
    static unsigned char b[RZ_SD_HEAD + RZ_SD_N * RZ_SD_ENT + 8];
    RzSdKey k = { 0x0A1B2C3Du, 4000u, 2, 5 }, k2 = k;
    int i, n, ok = 1;
    memset(&s, 0, sizeof s);
    CHECK(RzSdFind(&s, &k) < 0 && RzSdPut(&s, &k, 0, 0) < 0 && !RzSdCount(&s), "v3.65 FIX1 R4: an empty store; a seed 0 is refused");
    CHECK(RzSdPut(&s, &k, 111, 0) >= 0 && RzSdPut(&s, &k, 222, 0) >= 0 && RzSdCount(&s) == 1 && s.e[RzSdFind(&s, &k)].seed == 222,
          "v3.65 FIX1 R4: the same save twice is one entry with the newest seed");
    k2.time = 4001;
    CHECK(RzSdFind(&s, &k2) < 0, "v3.65 FIX1 R4: another game time is another save");
    for (i = 0; i < RZ_SD_N + 10; ++i) {
        RzSdKey kk = { 0xC0DE0000u + (unsigned)i, (unsigned)i, 3, i % 40 };
        RzSdPut(&s, &kk, 1000u + (unsigned)i, 0);
    }
    for (i = 0; i < RZ_SD_N + 10; ++i) {
        RzSdKey kk = { 0xC0DE0000u + (unsigned)i, (unsigned)i, 3, i % 40 };
        const int at = RzSdFind(&s, &kk);
        ok &= i < 10 ? at < 0 : at >= 0 && s.e[at].seed == 1000u + (unsigned)i;
    }
    CHECK(ok && RzSdCount(&s) == RZ_SD_N && RzSdFind(&s, &k) < 0, "v3.65 FIX1 R4: full: the oldest go (the first save and the first 9)");
    n = RzSdPack(&s, b, sizeof b);
    CHECK(n == RZ_SD_HEAD + RZ_SD_N * RZ_SD_ENT && RzSdUnpack(&t, b, n) == RZ_SD_N, "v3.65 FIX1 R4: the file holds every entry (%d bytes)", n);
    for (i = 0, ok = 1; i < RZ_SD_N; ++i)
        if (s.e[i].used) {
            const int at = RzSdFind(&t, &s.e[i].key);
            ok &= at >= 0 && t.e[at].seed == s.e[i].seed && t.e[at].stamp == s.e[i].stamp;
        }
    CHECK(ok, "v3.65 FIX1 R4: the file's entries read back with their seeds and ages");
    CHECK(RzSdPack(&s, b, n - 1) == 0, "v3.65 FIX1 R4: a buffer too small: nothing written");
    CHECK(RzSdUnpack(&t, b, n - 1) == -1 && !RzSdCount(&t), "v3.65 FIX1 R4: a cut file is not read");
    b[0] ^= 1;
    CHECK(RzSdUnpack(&t, b, n) == -1, "v3.65 FIX1 R4: a wrong head is not read");
    b[0] ^= 1, b[8] = 0xFF;
    CHECK(RzSdUnpack(&t, b, n) == -1, "v3.65 FIX1 R4: a wrong count is not read");
    CHECK(RzSdUnpack(&t, NULL, 0) == -1, "v3.65 FIX1 R4: no file: none");
}
// v3.65 FIX2 R365P2A-WR-001: the save slot is in the key. The game's order: each save's snapshot puts (key, where 0), the
// save list / Quick Save then binds it to its slot (RzSeedOnSlotSave); a load asks for (key, its slot), then (key, 0).
static void SdSave(RzSdStore *s, const RzSdKey *img, unsigned where, unsigned seed)
{
    RzSdKey k = *img;
    k.where = 0;
    RzSdPut(s, &k, seed, 0);  // EfMgrSave -> RzSeedOnSave
    k.where = where;
    if (where) RzSdPut(s, &k, seed, 0);  // sb_catwr_c / QsSaveEx -> RzSeedOnSlotSave
}
static unsigned SdLoad(const RzSdStore *s, const RzSdKey *img, unsigned where, int *fell)
{
    RzSdKey k = *img;
    int at;
    k.where = where;
    at = RzSdFindLoad(s, &k, fell);
    return at < 0 ? 0 : s->e[at].seed;
}
static void TestSaveSeedSlots(void)
{
    static RzSdStore s, t;
    static unsigned char b[RZ_SD_HEAD + RZ_SD_N * RZ_SD_ENT + 8];
    const RzSdKey img = { 0x0A1B2C3Du, 4000u, 2, 5, 0 }, other = { 0x0BADF00Du, 4100u, 2, 5, 0 };
    const unsigned A = RZ_SD_LIST(1, 0), B = RZ_SD_LIST(1, 1), A2 = RZ_SD_LIST(2, 0), Q0 = RZ_SD_QUICK(0), Q1 = RZ_SD_QUICK(1);
    int fell, i, n, ok, bad;
    char w[40];
    memset(&s, 0, sizeof s);
    // the finding: slot A saved, Roll Now, slot B saved from the same state (same CRC, time, stage, room)
    SdSave(&s, &img, A, 111);
    SdSave(&s, &img, B, 222);
    CHECK(SdLoad(&s, &img, A, &fell) == 111 && !fell && SdLoad(&s, &img, B, &fell) == 222 && !fell,
          "v3.65 FIX2 R365P2A-WR-001: two slots from the same state keep their own seeds (A %u, B %u)", SdLoad(&s, &img, A, NULL),
          SdLoad(&s, &img, B, NULL));
    CHECK(SdLoad(&s, &img, 0, &fell) == 222 && !fell, "v3.65 FIX2: a Continue (no slot) takes the last snapshot's seed");
    SdSave(&s, &img, A2, 333);  // the same slot number in bank 2
    SdSave(&s, &img, Q0, 444);
    SdSave(&s, &img, Q1, 555);
    CHECK(SdLoad(&s, &img, A, NULL) == 111 && SdLoad(&s, &img, B, NULL) == 222 && SdLoad(&s, &img, A2, NULL) == 333 &&
          SdLoad(&s, &img, Q0, NULL) == 444 && SdLoad(&s, &img, Q1, NULL) == 555,
          "v3.65 FIX2: banks 1 / 2 and quick saves 1 / 2 of one state: five seeds");
    // a slot holds one save: a new image in slot A drops A's older entry
    SdSave(&s, &other, A, 666);
    CHECK(SdLoad(&s, &other, A, &fell) == 666 && !fell && SdLoad(&s, &img, A, &fell) == 555 && fell,
          "v3.65 FIX2: slot A overwritten: its new seed; the old image under A is gone (its snapshot entry answers)");
    // a slot without its own entry (a save of FIX1's build, a bind that did not run): the image's snapshot entry
    CHECK(SdLoad(&s, &img, RZ_SD_LIST(1, 7), &fell) == 555 && fell, "v3.65 FIX2: no entry for the slot: the image's snapshot entry");
    {
        const RzSdKey none = { 1u, 2u, 3, 4, 0 };
        CHECK(SdLoad(&s, &none, A, &fell) == 0 && !fell, "v3.65 FIX2: no entry at all: none");
    }
    // no slot that is not one
    {
        RzSdKey k = img;
        k.where = RZ_SD_LIST(1, 30);
        bad = RzSdPut(&s, &k, 9, 0) >= 0;
        k.where = RZ_SD_LIST(0, 1), bad += RzSdPut(&s, &k, 9, 0) >= 0;
        k.where = RZ_SD_LIST(1000, 1), bad += RzSdPut(&s, &k, 9, 0) >= 0;
        k.where = RZ_SD_QUICK(3), bad += RzSdPut(&s, &k, 9, 0) >= 0;
        k.where = 0x03000000u, bad += RzSdPut(&s, &k, 9, 0) >= 0;
        CHECK(!bad, "v3.65 FIX2: slots 31, bank 0 / 1000, quick save 4 and an unknown kind are refused (%d)", bad);
    }
    // the file (version 2) keeps the slots
    n = RzSdPack(&s, b, sizeof b);
    CHECK(n == RZ_SD_HEAD + RzSdCount(&s) * RZ_SD_ENT && RzSdUnpack(&t, b, n) == RzSdCount(&s) &&
          SdLoad(&t, &img, B, NULL) == 222 && SdLoad(&t, &img, A2, NULL) == 333 && SdLoad(&t, &other, A, NULL) == 666 &&
          SdLoad(&t, &img, Q1, NULL) == 555, "v3.65 FIX2: version 2 file round trip with the slots (%d bytes)", n);
    // a version-1 file (v3.65 FIX1's builds): read, every entry where 0, answering any slot's load
    {
        unsigned char v1[RZ_SD_HEAD + 2 * RZ_SD_ENT1];
        const unsigned w1[] = { RZ_SD_MAGIC, 1u, 2u, 0x0A1B2C3Du, 4000u, 2u, 5u, 777u, 3u, 0x0BADF00Du, 4100u, 2u, 5u, 888u, 4u };
        for (i = 0; i < 15; ++i) RzSdPutU32(v1 + 4 * i, w1[i]);
        CHECK(RzSdUnpack(&t, v1, sizeof v1) == 2 && SdLoad(&t, &img, B, &fell) == 777 && fell && SdLoad(&t, &other, 0, &fell) == 888 &&
              !fell && t.e[RzSdFind(&t, &other)].stamp == 4, "v3.65 FIX2: a version-1 file is read (where 0, its stamps)");
        CHECK(RzSdUnpack(&t, v1, sizeof v1 - 1) == -1 && RzSdUnpack(&t, b, n - 4) == -1, "v3.65 FIX2: cut files (v1, v2) are not read");
        RzSdPutU32(v1 + 4, 3u);
        CHECK(RzSdUnpack(&t, v1, sizeof v1) == -1, "v3.65 FIX2: version 3: not read");
    }
    // full: room checkpoints (snapshot entries) go first, the slots' entries stay
    memset(&s, 0, sizeof s);
    for (i = 0; i < 30; ++i) {
        RzSdKey k = { 0x5A0E0000u + (unsigned)i, 100u + (unsigned)i, 2, 1, 0 };
        SdSave(&s, &k, RZ_SD_LIST(1 + i % 3, i % 30), 5000u + (unsigned)i);
    }
    for (i = 0; i < 3 * RZ_SD_N; ++i) {
        RzSdKey k = { 0xC4EC0000u + (unsigned)i, 9000u + (unsigned)i, 3, i % 40, 0 };
        RzSdPut(&s, &k, 7000u + (unsigned)i, 0);
    }
    for (i = 0, ok = 1; i < 30; ++i) {
        RzSdKey k = { 0x5A0E0000u + (unsigned)i, 100u + (unsigned)i, 2, 1, 0 };
        ok &= SdLoad(&s, &k, RZ_SD_LIST(1 + i % 3, i % 30), &fell) == 5000u + (unsigned)i && !fell;
    }
    CHECK(ok && RzSdCount(&s) == RZ_SD_N, "v3.65 FIX2: 768 checkpoints later the 30 slots' seeds are all kept");
    {
        RzSdKey k = { 0xC4EC0000u + 3 * RZ_SD_N - 1, 9000u + 3 * RZ_SD_N - 1, 3, (3 * RZ_SD_N - 1) % 40, 0 };
        CHECK(SdLoad(&s, &k, 0, NULL) == 7000u + 3 * RZ_SD_N - 1, "v3.65 FIX2: the newest checkpoint is kept");
    }
    // the load's slot (savebanks.inc SbSeedLoadWhere)
    bad = 0;
    bad += RzSdWhereOfLoad(2, Q0, 1, 3, 1, 4000, 4000) != 0;                 // a Continue: the snapshot
    bad += RzSdWhereOfLoad(0, 0, 1, 3, 1, 4000, 4000) != 0;                  // no load
    bad += RzSdWhereOfLoad(1, Q1, 1, 3, 1, 4000, 4000) != Q1;                // Quick Load names its slot first
    bad += RzSdWhereOfLoad(1, 0, 2, 3, 1, 4000, 4000) != RZ_SD_LIST(2, 3);   // the save list: slot 4 of bank 2
    bad += RzSdWhereOfLoad(1, 0, 1, 3, 1, 4001, 4000) != 0;                  // the catalog's slot holds another time
    bad += RzSdWhereOfLoad(1, 0, 1, 3, 0, 4000, 4000) != 0;                  // the catalog's slot is empty
    bad += RzSdWhereOfLoad(1, 0, 1, 30, 1, 4000, 4000) != 0 || RzSdWhereOfLoad(1, 0, 1, -1, 1, 4000, 4000) != 0;
    bad += RzSdWhereOfLoad(1, 0, 0, 3, 1, 4000, 4000) != 0 || RzSdWhereOfLoad(1, 0, 1000, 3, 1, 4000, 4000) != 0;
    bad += RzSdWhereOfLoad(1, RZ_SD_QUICK(5), 1, 3, 1, 4000, 4000) != RZ_SD_LIST(1, 3);  // (a bad quick slot: the list's)
    CHECK(!bad, "v3.65 FIX2: the load's slot: Continue none, Quick Load its own, the save list's checked by the catalog (%d wrong)", bad);
    CHECK(!strcmp(RzSdWhereName(RZ_SD_LIST(2, 3), w, sizeof w), "slot 4 of bank 2") &&
          !strcmp(RzSdWhereName(RZ_SD_QUICK(1), w, sizeof w), "quick save 2") && !strcmp(RzSdWhereName(0, w, sizeof w), "the game's snapshot"),
          "v3.65 FIX2: the slots' words");
}
// v3.65 FIX4 R365-F23-001: the save list's slot bind is staged at the catalog write and kept only when the game's result word
// (0x13D1A80: r of the image write, stored only when r != 1) says the image was written; a failed write keeps nothing for
// the slot (its older entry stays with the image still in the slot). The game's order: the snapshot (where 0), the catalog
// write (the bind staged, the word = RZ_SD_WRITING), the image write (the word = 0 / -2 / -3), later polls.
static void TestSaveSeedPend(void)
{
    static RzSdStore s;
    const RzSdKey oldImg = { 0x01D01D01u, 3000u, 2, 5, 0 }, newImg = { 0x0E00E00Eu, 3600u, 2, 7, 0 };
    const unsigned A = RZ_SD_LIST(1, 0), B = RZ_SD_LIST(3, 4);
    RzSdPend p;
    int fell, word, r, bad = 0, k;
    memset(&s, 0, sizeof s);
    SdSave(&s, &oldImg, A, 111);  // slot A holds the old save (seed 111)
    for (k = 0; k < 4; ++k) {     // a new save into A with seed 222 whose image write fails (-2 / -3 / -1), or is written (0)
        static const int kRes[4] = { -2, -3, -1, 0 };
        RzSdStore t = s;
        RzSdKey nk = newImg;
        nk.where = 0;
        RzSdPut(&t, &nk, 222, 0);  // its snapshot entry (EfMgrSave), before the catalog write
        memset(&p, 0, sizeof p);
        p.on = 1, p.key = newImg, p.key.where = A, p.seed = 222;
        word = RZ_SD_WRITING;  // sb_catwr_c staged the bind
        r = RzSdPendApply(&t, &p, word);
        bad += r != 0 || !p.on || SdLoad(&t, &newImg, A, &fell) != 222 || !fell;  // writing: nothing kept for the slot yet
        bad += SdLoad(&t, &oldImg, A, &fell) != 111 || fell;
        word = kRes[k];  // the image write ended
        r = RzSdPendApply(&t, &p, word);
        if (kRes[k] < 0) {
            bad += r != -1 || p.on;
            bad += SdLoad(&t, &oldImg, A, &fell) != 111 || fell;  // the old save in A still loads its own seed, exactly
            nk = newImg, nk.where = A;
            bad += RzSdFind(&t, &nk) >= 0;  // no entry of the new image under A
        } else {
            bad += r != 1 || p.on;
            bad += SdLoad(&t, &newImg, A, &fell) != 222 || fell;  // written: the new save in A keeps 222
            bad += SdLoad(&t, &oldImg, A, &fell) != 111 || !fell;  // the old image is not in A any more (its snapshot entry only)
        }
        bad += RzSdPendApply(&t, &p, 0) != 0;  // once done, later polls do nothing
    }
    CHECK(!bad, "v3.65 FIX4 R365-F23-001: a failed image write (-2 / -3 / -1) keeps no seed for the slot, the save still in it keeps "
          "its own; a written one (0) binds the new seed; while writing nothing is kept (%d wrong)", bad);
    memset(&p, 0, sizeof p);
    p.on = 1, p.key = newImg, p.key.where = B, p.seed = 0;
    CHECK(RzSdPendApply(&s, &p, 0) == -1 && !p.on && RzSdPendStep(NULL, 0) == 0, "v3.65 FIX4: a seed 0 is never kept; no bind waiting");
    memset(&p, 0, sizeof p);
    CHECK(RzSdPendStep(&p, -2) == 0 && RzSdPendStep(&p, 0) == 0, "v3.65 FIX4: nothing staged: no step");
}
// v3.65 FIX1 R1: Room 302's All Weapons refills (0x4F78A0: 1:1 0x14..0x1D, 1:4 0x14..0x1A) are never pooled in game mode 2
// (a drawn item would come back at every room build); the other modes and every other slot are unchanged
static void TestModeRefill(void)
{
    int v, i, gm, k, inRefill = 0, outRefill = 0, other = 0, bad = 0, scanned = 0;
    for (v = 0; v < 1 + g_has1[1]; ++v)
        for (i = 0; i < g_sc[1][v].n; ++i) scanned += RzModeRefillSlot(2, 1, &g_sc[1][v].s[i]);
    CHECK(scanned >= 6, "v3.65 FIX1 R1: the stock scan of Room 302 holds the 1:4 refills (%d slot(s))", scanned);
    for (gm = 0; gm < 3; ++gm)
        for (k = 1; k <= 40; ++k) {
            VPlan a, b;
            RzPlanIn in = In(k & 1 ? RZP_ALL : RZP_WORLD, (unsigned)k, NULL, (unsigned)k, 0, &g_wt);
            in.gameMode = gm;
            Shares(&in, 0, kWtLItems, in.mode == RZP_WORLD, RzWorldMaskOf(&g_sc[1][0], g_has1[1] ? &g_sc[1][1] : NULL));
            in.legacy = WtLegacyItems(kWtLItems, in.mode, 0, 0);
            Plan(&in, 1, &a, &b);
            for (v = 0; v < 1 + g_has1[1]; ++v) {
                const RzScan *sc = &g_sc[1][v];
                const VPlan *pl = v ? &b : &a;
                int n = 0;
                for (i = 0; i < sc->n; ++i) {
                    const RzSlot *s = &sc->s[i];
                    const int r = s->taken >= 0x14 && ((s->room == 1 && s->taken <= 0x1D) || (s->room == 4 && s->taken <= 0x1A));
                    if (r && gm == 2) {
                        ++n;
                        if (pl->p[i]) ++inRefill;
                        else ++outRefill, bad += pl->o[i] != s->item || pl->r[i] != s->rec;
                    } else other += pl->p[i] != 0;
                    bad += RzModeRefillSlot(gm, 1, s) != (r && gm == 2) || RzModeRefillSlot(gm, 2, s) || RzModeRefillSlot(gm, 0, s);
                }
                bad += pl->s.refill != n;
            }
        }
    CHECK(!inRefill && outRefill && !bad && other, "v3.65 FIX1 R1: All Weapons: Room 302's refills stay stock (%d in, %d out, %d wrong); "
          "the room's other slots still draw (%d)", inRefill, outRefill, bad, other);
}
static unsigned Rnd(unsigned *x) { return *x = RzHash4(*x, 0x7E57u, 1, 2); }

// the identical-pick guarantee (DESIGN r4 section 2 / 10): L_items + All Worlds + no reroll scaling + weapons not out = the
// legacy draw = v3.64's Random picks, item and record words, for every stage scan x 10^4 seeds x By Room / By World / Off,
// owned sets and taken bits; game mode 0 and 2 everywhere, mode 1 everywhere but the Subway's one-choice row (kept out)
// and its room's other slots (a kept-out slot no longer reserves a weapon there)
static void TestLegacyIdentical(void)
{
    static unsigned rooms[RZ_ROOMS];
    static unsigned char bits[RZ_TAKEN_ROOMS * RZ_TAKEN_SLOTS / 8];
    unsigned x = 12345;
    int stage, si, salt, i, v, cmp = 0, bad = 0, gm, oneOut = 0, oneBad = 0;
    CHECK(WtLegacyItems(kWtLItems, RZP_ALL, 0, 0) && !WtLegacyItems(kWtLItems, RZP_WORLD, 0, 0) &&
          !WtLegacyItems(kWtLItems, RZP_ALL, 1, 0) && !WtLegacyItems(kWtLItems, RZP_ALL, 0, 1), "legacy: L_items + All Worlds only");
    for (stage = 0; stage < RZ_STAGES; ++stage)
        for (si = 0; si < 10000; ++si)
            for (salt = 0; salt < 3; ++salt) {
                const unsigned seed = Rnd(&x) | 1u;
                const unsigned long long owned = si % 3 ? 0 : (unsigned long long)Rnd(&x) << 8 & 0x3FFFFFFFFFull;
                const unsigned char *tk = NULL;
                unsigned char o0[RZ_VMAX], p0[RZ_VMAX], o1[RZ_VMAX], p1[RZ_VMAX];
                unsigned r0[RZ_VMAX], r1[RZ_VMAX];
                VPlan a, b;
                RzPlanIn in;
                gm = si % 7 == 3 ? 1 : si % 7 == 5 ? 2 : 0;
                if (salt == 0) for (i = 0; i < RZ_ROOMS; ++i) rooms[i] = Rnd(&x) % 5u;
                if (si % 4 == 1) {
                    for (i = 0; i < (int)sizeof bits; ++i) bits[i] = (unsigned char)(Rnd(&x) & Rnd(&x));
                    tk = bits;
                }
                in = In(RZP_ALL, seed, salt == 0 ? rooms : NULL, salt == 1 ? Rnd(&x) % 9u : 0, owned, &g_wt);
                in.legacy = WtLegacyItems(kWtLItems, in.mode, 0, 0);
                in.gameMode = gm, in.taken = tk;
                Shares(&in, 0, kWtLItems, 0, 0);
                Plan(&in, stage, &a, &b);
                Ref364Plan(stage, seed, in.roomSalt, in.roomAll, owned, tk, o0, p0, r0, o1, p1, r1);
                for (v = 0; v < 1 + g_has1[stage]; ++v) {
                    const RzScan *sc = &g_sc[stage][v];
                    const VPlan *pl = v ? &b : &a;
                    const unsigned char *ro = v ? o1 : o0, *rp = v ? p1 : p0;
                    const unsigned *rr = v ? r1 : r0;
                    for (i = 0; i < sc->n; ++i) {
                        const int one = IsOneChoice(stage, &sc->s[i]);
                        if ((gm == 1 || gm == 2) && one) {  // v3.65 FIX1 R1: + mode 2 (All Weapons)
                            oneOut += !pl->p[i] && pl->o[i] == sc->s[i].item && pl->r[i] == sc->s[i].rec;
                            oneBad += pl->p[i] != 0;
                            continue;
                        }
                        if ((gm == 1 || gm == 2) && stage == 2 && sc->s[i].room == 1) continue;  // v3.65 FIX1 R1
                        if (gm == 2 && stage == 1 && (sc->s[i].room == 1 || sc->s[i].room == 4)) {  // v3.65 FIX1 R1: the refills
                            if (RzModeRefillSlot(2, 1, &sc->s[i])) {
                                oneOut += !pl->p[i] && pl->o[i] == sc->s[i].item && pl->r[i] == sc->s[i].rec;
                                oneBad += pl->p[i] != 0;
                            }
                            continue;
                        }
                        ++cmp;
                        bad += pl->o[i] != ro[i] || pl->p[i] != rp[i] || pl->r[i] != rr[i];
                    }
                }
            }
    printf("info: legacy vs v3.64.0: %d slot plans compared, %d differ; mode 1's one-choice row kept out %d time(s)\n", cmp, bad, oneOut);
    CHECK(cmp > 3000000 && !bad, "legacy = v3.64's Random: %d slot plans compared, %d differ", cmp, bad);
    CHECK(oneOut > 0 && !oneBad, "legacy in game modes 1 / 2: the Subway's one-choice row kept out (%d, %d pooled)", oneOut, oneBad);
    {   // 1 bp off L_items is the weighted path: some picks differ from v3.64's
        unsigned s[WT_N_ITEMS];
        VPlan a, b, c, d;
        RzPlanIn in = In(RZP_ALL, 777, NULL, 0, 0, &g_wt), w;
        int diff = 0, k;
        memcpy(s, kWtLItems, sizeof s);
        s[0] += 1, s[2] -= 1;  // Drink 2122, Kit 1305
        CHECK(!WtLegacyItems(s, RZP_ALL, 0, 0), "legacy: Drink 2122 / Kit 1305 is not L_items");
        in.legacy = 1;
        Shares(&in, 0, kWtLItems, 0, 0);
        w = in;
        w.legacy = WtLegacyItems(s, RZP_ALL, 0, 0);
        Shares(&w, 1, s, 0, 0);
        for (k = 0; k < 50; ++k) {
            in.seed = w.seed = 1000u + (unsigned)k;
            Plan(&in, 8, &a, &b);
            Plan(&w, 8, &c, &d);
            for (i = 0; i < g_sc[8][0].n; ++i) diff += a.o[i] != c.o[i];
        }
        CHECK(diff > 0, "legacy: 1 bp off takes the weighted path (%d picks differ)", diff);
        // Same World is never legacy: the flag alone changes nothing there
        in = In(RZP_WORLD, 4242, NULL, 0, 0, &g_wt);
        Shares(&in, 0, kWtLItems, 1, RzWorldMaskOf(&g_sc[5][0], &g_sc[5][1]));
        Plan(&in, 5, &a, &b);
        in.legacy = 1;
        Plan(&in, 5, &c, &d);
        CHECK(!memcmp(a.o, c.o, g_sc[5][0].n) && !memcmp(b.o, d.o, g_sc[5][1].n), "Same World: the legacy flag is ignored");
    }
}

// Same World's sets (DESIGN r1 section 0 / fits.py): the stock items of both halves
static void TestWorldSets(void)
{
    static const unsigned char k1[] = { 1, 9, 0xA, 0xB };
    static const unsigned char k2[] = { 1, 3, 4, 5, 8, 9, 0xB, 0x11, 0x14, 0x2D, 0x30, 0x31, 0x33, 0x35 };
    static const unsigned char k3[] = { 1, 2, 3, 4, 8, 9, 0xB, 0x1F, 0x31 };
    static const unsigned char k4[] = { 1, 4, 8, 9, 0xB };
    static const unsigned char k5[] = { 1, 2, 4, 5, 8, 9, 0xB, 0x14, 0x15, 0x17, 0x1D, 0x30 };
    static const unsigned char k6[] = { 1, 0xB, 0x2B };
    static const unsigned char k7[] = { 1, 2, 4, 8, 9, 0xA, 0xB, 0x1B };
    static const unsigned char k8[] = { 1, 2, 4, 5, 8, 9, 0xA, 0xB, 0x2B };
    static const unsigned char *const kSet[9] = { NULL, k1, k2, k3, k4, k5, k6, k7, k8 };
    static const int kN[9] = { 0, sizeof k1, sizeof k2, sizeof k3, sizeof k4, sizeof k5, sizeof k6, sizeof k7, sizeof k8 };
    int stage;
    for (stage = 1; stage <= 8; ++stage) {
        const WtMask got = RzWorldMaskOf(&g_sc[stage][0], g_has1[stage] ? &g_sc[stage][1] : NULL);
        CHECK(got == WtItemMaskOfItems(kSet[stage], kN[stage]), "Same World: stage %d's set is the design's (%llX)", stage, got);
    }
    CHECK(!RzWorldMaskOf(&g_sc[0][0], NULL) && !RzWorldMaskOf(&g_sc[9][0], NULL) && !RzWorldMaskOf(NULL, NULL),
          "Same World: a stage without pickups has no set");
}

// the weighted draw: fits, never placeable, owned, a weapon once per room, Same World, the shares, the weapon-spot rule
static void TestWeighted(void)
{
    static const unsigned long long kOwn = 1ull << (0x35 - 0x10) | 1ull << (0x14 - 0x10);  // the Chainsaw and the Bat owned
    double plainW = 0, plainN = 0, wspotW = 0, wspotN = 0;
    int k, stage, i, v, never = 0, owned = 0, dup = 0, outWorld = 0, empty = 0;
    for (k = 1; k <= 400; ++k)
        for (stage = 0; stage < RZ_STAGES; ++stage) {
            static unsigned rooms[RZ_ROOMS];
            const int mode = k & 1 ? RZP_ALL : RZP_WORLD;
            const WtMask world = RzWorldMaskOf(&g_sc[stage][0], g_has1[stage] ? &g_sc[stage][1] : NULL);
            VPlan a, b;
            RzPlanIn in;
            for (i = 0; i < RZ_ROOMS; ++i) rooms[i] = (unsigned)k;
            in = In(mode, 9, rooms, 0, kOwn, &g_wt);
            Shares(&in, 0, kWtLItems, mode == RZP_WORLD && world != 0, world);
            Plan(&in, stage, &a, &b);
            for (v = 0; v < 1 + g_has1[stage]; ++v) {
                const RzScan *sc = &g_sc[stage][v];
                const VPlan *pl = v ? &b : &a;
                int j;
                CheckFit(&in, sc, pl, stage, v);
                empty += pl->s.empty;
                for (i = 0; i < sc->n; ++i) {
                    const int it = pl->o[i], wpn = RzIsHenryWeapon(it), e = WtItemIndex(it);
                    if (!pl->p[i]) continue;
                    if (mode == RZP_ALL) {
                        if (sc->s[i].kind == RZK_PLAIN) ++plainN, plainW += wpn;
                        else ++wspotN, wspotW += wpn;
                    }
                    never += e >= 0 && (WtMaskNeverPlace() >> e & 1u);
                    owned += it == 0x35 || it == 0x14;
                    outWorld += mode == RZP_WORLD && world && (e < 0 || !(world >> e & 1u));
                    for (j = 0; j < i; ++j) dup += wpn && pl->p[j] && sc->s[j].room == sc->s[i].room && pl->o[j] == it;
                }
            }
        }
    CHECK(!never && !owned && !dup && !outWorld && !empty, "weighted: never placeable %d, owned %d, a weapon twice in a room %d, "
          "Same World outside its set %d, kept stock %d (all 0)", never, owned, dup, outWorld, empty);
    // the defaults: at a plain spot the weapons' share of what fits there (15 weapons x 22 bp of 9912 = 3.3 %); at a weapon
    // spot half the draws are among the weapons, the other half the full mix (0.5 + 0.5 x 4.2 % = 52 %)
    printf("info: weighted defaults: weapons at plain spots %.4f (%.0f), at weapon spots %.4f (%.0f)\n", plainW / plainN, plainN,
           wspotW / wspotN, wspotN);
    CHECK(plainW / plainN > 0.025 && plainW / plainN < 0.045, "weighted: weapons at plain spots %.4f (want ~0.033)", plainW / plainN);
    CHECK(wspotW / wspotN > 0.47 && wspotW / wspotN < 0.58, "weighted: weapons at weapon spots %.4f (want ~0.52)", wspotW / wspotN);
    {   // WeaponSpotShare 0 / 100
        int share, n[2] = { 0, 0 }, w[2] = { 0, 0 };
        for (share = 0; share < 2; ++share)
            for (k = 1; k <= 300; ++k)
                for (stage = 2; stage <= 8; ++stage) {
                    VPlan a, b;
                    RzPlanIn in = In(RZP_ALL, (unsigned)k * 31u, NULL, 0, 0, &g_wt);
                    in.spotShare = share ? 100u : 0u;
                    Shares(&in, 0, kWtLItems, 0, 0);
                    Plan(&in, stage, &a, &b);
                    for (v = 0; v < 1 + g_has1[stage]; ++v) {
                        const RzScan *sc = &g_sc[stage][v];
                        const VPlan *pl = v ? &b : &a;
                        for (i = 0; i < sc->n; ++i)
                            if (pl->p[i] && sc->s[i].kind == RZK_WEAPON) ++n[share], w[share] += RzIsHenryWeapon(pl->o[i]);
                    }
                }
        printf("info: WeaponSpotShare 0: %d / %d weapons; 100: %d / %d\n", w[0], n[0], w[1], n[1]);
        CHECK(n[0] && (double)w[0] / n[0] < 0.08, "WeaponSpotShare 0: weapon spots draw the plain mix (%.3f)", (double)w[0] / n[0]);
        CHECK(n[1] && w[1] == n[1], "WeaponSpotShare 100: every weapon spot draws a weapon while one is eligible (%d of %d)", w[1], n[1]);
    }
    {   // the distribution at plain spots: P(entry) = e / sum of e over what fits (Same World, stage 8, the defaults)
        static unsigned rooms[RZ_ROOMS];
        const WtMask world = RzWorldMaskOf(&g_sc[8][0], NULL);
        double got[WT_N_ITEMS], want[WT_N_ITEMS], tot = 0, wt = 0;
        int n = 0;
        RzPlanIn in = In(RZP_WORLD, 0, rooms, 0, 0, &g_wt);
        Shares(&in, 0, kWtLItems, 1, world);
        memset(got, 0, sizeof got);
        for (i = 0; i < WT_N_ITEMS; ++i) {
            const int item = kWtItems[i].item;
            want[i] = in.e[i] && (RzIsConsumable(item) || RzWeaponFits(&g_wt, item, 0)) ? in.e[i] : 0;
            wt += want[i];
        }
        for (k = 0; k < 40000; ++k) {
            VPlan a, b;
            in.seed = (unsigned)k * 2654435761u + 1u;
            Plan(&in, 8, &a, &b);
            for (i = 0; i < g_sc[8][0].n; ++i)
                if (a.p[i] && g_sc[8][0].s[i].kind == RZK_PLAIN) {
                    const int e = WtItemIndex(a.o[i]);
                    if (e >= 0) got[e] += 1;
                    ++n;
                }
        }
        for (i = 0; i < WT_N_ITEMS; ++i) {
            const double p = want[i] / wt, f = got[i] / n;
            tot += f;
            CHECK(f > p - 0.004 && f < p + 0.004, "weighted Same World: %s at plain spots %.4f (want %.4f)", kWtItems[i].key, f, p);
        }
        CHECK(n > 500000 && tot > 0.999, "weighted: %d plain draws", n);
    }
}

// One Weapon (DESIGN r4 sections 1, 3, 10): game mode 1 + OneWeaponWeapons Off (weapons out): no weapon drawn anywhere,
// weapon spots out of the pool (stock item and record), the Subway row out; mode 1 + On: weapons drawn, the row still out;
// modes 0 and 2: the row pooled as before
static void TestOneWeapon(void)
{
    int gm, out, k, stage, i, v, rowSlots = 0;
    for (i = 0; i < g_sc[2][1].n; ++i) rowSlots += IsOneChoice(2, &g_sc[2][1].s[i]);
    for (i = 0; i < g_sc[2][0].n; ++i) rowSlots += IsOneChoice(2, &g_sc[2][0].s[i]);
    {
        int h, wsp[2] = { 0, 0 }, pl[2] = { 0, 0 };
        for (h = 0; h < 2; ++h)
            for (i = 0; i < g_sc[2][h].n; ++i)
                if (IsOneChoice(2, &g_sc[2][h].s[i])) ++(g_sc[2][h].s[i].kind == RZK_WEAPON ? wsp : pl)[h];
        printf("info: the Subway's one-choice row in the scans: half 0 %d weapon spot(s) + %d plain, half 1 %d + %d\n", wsp[0], pl[0],
               wsp[1], pl[1]);
    }
    CHECK(rowSlots > 0, "the Subway's one-choice row has pooled slots in the scans (%d)", rowSlots);
    for (gm = 0; gm < 3; ++gm)
        for (out = 0; out < 2; ++out) {
            int weapons = 0, spotsIn = 0, spotsOut = 0, rowIn = 0, rowOut = 0, bad = 0, stat1 = 0, stat2 = 0;
            const int wo = gm == 1 && out;  // RzWeaponsOut(): mode 1 and OneWeaponWeapons Off
            for (k = 1; k <= 100; ++k)
                for (stage = 0; stage < RZ_STAGES; ++stage) {
                    VPlan a, b;
                    RzPlanIn in = In(k & 1 ? RZP_ALL : RZP_WORLD, (unsigned)k, NULL, (unsigned)k, 0, &g_wt);
                    in.gameMode = gm, in.weaponsOut = wo;
                    Shares(&in, 0, kWtLItems, in.mode == RZP_WORLD, RzWorldMaskOf(&g_sc[stage][0], g_has1[stage] ? &g_sc[stage][1] : NULL));
                    in.legacy = WtLegacyItems(kWtLItems, in.mode, 0, wo);
                    Plan(&in, stage, &a, &b);
                    for (v = 0; v < 1 + g_has1[stage]; ++v) {
                        const RzScan *sc = &g_sc[stage][v];
                        const VPlan *pl = v ? &b : &a;
                        stat1 += pl->s.oneChoice, stat2 += pl->s.spotsStock;
                        for (i = 0; i < sc->n; ++i) {
                            const RzSlot *s = &sc->s[i];
                            if (pl->p[i]) weapons += RzIsHenryWeapon(pl->o[i]);
                            if (IsOneChoice(stage, s)) {
                                if (pl->p[i]) ++rowIn;
                                else ++rowOut, bad += pl->o[i] != s->item || pl->r[i] != s->rec;
                                continue;
                            }
                            if (s->kind == RZK_WEAPON) {
                                if (pl->p[i]) ++spotsIn;
                                else ++spotsOut, bad += pl->o[i] != s->item || pl->r[i] != s->rec;
                            }
                        }
                    }
                }
            printf("info: game mode %d, weapons out %d: weapons drawn %d, weapon spots %d in / %d out, the Subway row %d in / %d out\n",
                   gm, wo, weapons, spotsIn, spotsOut, rowIn, rowOut);
            if (wo) CHECK(!weapons && !spotsIn && spotsOut && !rowIn && rowOut && !bad && stat2 == spotsOut && stat1 == rowOut,
                          "One Weapon, weapons out: no weapon drawn (%d), weapon spots stock (%d in, %d out), the Subway row out "
                          "(%d in), counted (%d / %d)", weapons, spotsIn, spotsOut, rowIn, stat1, stat2);
            else if (gm == 1) CHECK(weapons && spotsIn && !spotsOut && !rowIn && rowOut && !bad && stat1 == rowOut,
                                    "One Weapon, weapons in: weapons drawn (%d), the Subway row out (%d in, %d out)", weapons, rowIn, rowOut);
            else if (gm == 2) CHECK(weapons && spotsIn && !spotsOut && !rowIn && rowOut && !bad && stat1 == rowOut && !stat2,
                                    "v3.65 FIX1 R1: All Weapons (mode 2): weapons drawn elsewhere (%d), the Subway's 11-weapon row "
                                    "never pooled (%d in, %d out, all stock)", weapons, rowIn, rowOut);
            else CHECK(weapons && spotsIn && !spotsOut && rowIn && !rowOut && !stat1 && !stat2,
                       "game mode %d: weapons drawn, the Subway row pooled (%d in)", gm, rowIn);
        }
}

// Include Room: Room 302 (stages 1 / 10) with the Items mode when On, Off = left alone
static void TestIncludeRoom(void)
{
    VPlan a, b;
    RzPlanIn in;
    int i, pooled = 0;
    CHECK(RzStageMode(1, RZP_ALL, 0) == RZI_OFF && RzStageMode(1, RZP_ALL, 1) == RZP_ALL && RzStageMode(0x0A, RZP_WORLD, 1) == RZP_WORLD &&
          RzStageMode(0x0A, RZP_WORLD, 0) == RZI_OFF && RzStageMode(2, RZP_WORLD, 0) == RZP_WORLD && RzStageMode(8, RZI_OFF, 1) == RZI_OFF,
          "Include Room: Room 302 takes the Items mode or Off; the worlds take Items");
    in = In(RzStageMode(1, RZP_ALL, 0), 5, NULL, 0, 0, &g_wt);
    Plan(&in, 1, &a, &b);
    for (i = 0; i < g_sc[1][0].n; ++i) pooled += a.p[i] || a.o[i] != g_sc[1][0].s[i].item;
    for (i = 0; i < g_sc[1][1].n; ++i) pooled += b.p[i] || b.o[i] != g_sc[1][1].s[i].item;
    CHECK(!pooled, "Include Room Off: Room 302 keeps its pickups");
    in = In(RzStageMode(1, RZP_ALL, 1), 5, NULL, 0, 0, &g_wt);
    Shares(&in, 0, kWtLItems, 0, 0);
    Plan(&in, 1, &a, &b);
    CHECK(a.s.pooled == 9 && b.s.pooled == 9 && a.s.changed + b.s.changed > 0, "Include Room On: Room 302's 9 + 9 drawn");
}

// By World / By Room: the slot keys as v3.64 (Off = the fixed draw); By Room with a reroll asks each room's shares once a
// room and draws its slots from them; By World one set for every room
typedef struct { int calls, last; } RoomCtx;
static int EvenOdd(void *ctx, int stage, int room, unsigned *out)  // even rooms: only Drink; odd: only Kit; room 7: nothing
{
    RoomCtx *c = (RoomCtx *)ctx;
    (void)stage;
    ++c->calls, c->last = room;
    memset(out, 0, WT_N_ITEMS * sizeof *out);
    if (room == 7) return 0;
    out[room & 1 ? 2 : 0] = WT_TOTAL;  // entry 0 Drink, 2 Kit
    return 1;
}
static void TestRerollKeys(void)
{
    static unsigned rooms0[RZ_ROOMS], rooms1[RZ_ROOMS], zero[RZ_ROOMS];
    VPlan a, b, c, d;
    RzPlanIn in;
    RoomCtx ctx;
    int i, v, stage, okRooms = 1, rooms = 0, bad = 0;
    // Reroll Off = salt 0 everywhere (v1's fixed draw): NULL / 0 = a room array of zeros
    for (stage = 1; stage <= 8; ++stage) {
        in = In(RZP_ALL, 31337, NULL, 0, 0, &g_wt);
        Shares(&in, 0, kWtLItems, 0, 0);
        Plan(&in, stage, &a, &b);
        in.roomSalt = zero;
        Plan(&in, stage, &c, &d);
        CHECK(!memcmp(a.o, c.o, g_sc[stage][0].n) && (!g_has1[stage] || !memcmp(b.o, d.o, g_sc[stage][1].n)), "Reroll Off = salt 0");
        // By World: roomAll = every room at the world visit's count
        in = In(RZP_ALL, 31337, NULL, 0xC0FFEEu, 0, &g_wt);
        Shares(&in, 0, kWtLItems, 0, 0);
        Plan(&in, stage, &a, &b);
        for (i = 0; i < RZ_ROOMS; ++i) rooms0[i] = 0xC0FFEEu;
        in.roomAll = 0, in.roomSalt = rooms0;
        Plan(&in, stage, &c, &d);
        CHECK(!memcmp(a.o, c.o, g_sc[stage][0].n) && (!g_has1[stage] || !memcmp(b.o, d.o, g_sc[stage][1].n)),
              "By World: roomAll = every room at the world visit's count");
    }
    // By Room: only the room visited again changes
    for (i = 0; i < RZ_ROOMS; ++i) rooms0[i] = 1, rooms1[i] = 1;
    rooms1[11] = 2;
    in = In(RZP_WORLD, 77, rooms0, 0, 0, &g_wt);
    Shares(&in, 0, kWtLItems, 1, RzWorldMaskOf(&g_sc[5][0], &g_sc[5][1]));
    Plan(&in, 5, &a, &b);
    in.roomSalt = rooms1;
    Plan(&in, 5, &c, &d);
    for (i = 0; i < g_sc[5][1].n; ++i)
        if (g_sc[5][1].s[i].room != 11) bad += b.o[i] != d.o[i];
    CHECK(!bad, "By Room: the other rooms keep their items (%d differ)", bad);
    {
        int k, changes = 0, spots = 0;
        unsigned char last[RZ_VMAX];
        memcpy(last, d.o, sizeof last);
        for (k = 3; k < 60; ++k) {
            rooms1[11] = (unsigned)k;
            Plan(&in, 5, &c, &d);
            for (i = 0; i < g_sc[5][1].n; ++i)
                if (g_sc[5][1].s[i].room == 11) ++spots, changes += d.o[i] != last[i], last[i] = d.o[i];
        }
        CHECK(spots > 0 && changes > spots / 3, "By Room: room 5:11's spots change between visits (%d of %d)", changes, spots);
    }
    // the per-room shares: asked once a room (per visit's plan), the room's slots drawn from its own set
    for (stage = 2; stage <= 8; ++stage) {
        int roomsHere = 0, last = -1;
        in = In(RZP_ALL, 5, NULL, 0, 0, &g_wt);
        Shares(&in, 0, kWtLItems, 0, 0);
        in.roomShares = EvenOdd, in.ctx = &ctx;
        memset(&ctx, 0, sizeof ctx);
        Plan(&in, stage, &a, &b);
        for (v = 0; v < 1 + g_has1[stage]; ++v) {
            const RzScan *sc = &g_sc[stage][v];
            const VPlan *pl = v ? &b : &a;
            int ord[RZ_VMAX], idx[RZ_VMAX], m = 0;
            for (i = 0; i < sc->n; ++i)
                if (pl->p[i]) idx[m++] = i;
            RzOrder(sc, idx, m, ord);
            for (i = 0; i < m; ++i) {
                const RzSlot *s = &sc->s[ord[i]];
                const int it = pl->o[ord[i]];
                if (s->room != last) ++roomsHere, last = s->room;
                if (s->room == 7) okRooms &= it == s->item;
                else okRooms &= it == (s->room & 1 ? 0x0B : 0x09);
            }
            last = -1;
        }
        rooms += roomsHere;
        CHECK(ctx.calls == roomsHere, "By Room: stage %d's shares asked once a room (%d calls, %d rooms)", stage, ctx.calls, roomsHere);
    }
    printf("info: By Room shares: %d room(s) asked\n", rooms);
    CHECK(okRooms && rooms > 10, "By Room: each room drew from its own shares (none on = the stock items stay)");
}

// all-zero cases: nothing on (WTP_EMPTY), only entries that fit no slot, Same World with none of its set on
static void TestAllZero(void)
{
    unsigned s[WT_N_ITEMS];
    VPlan a, b;
    RzPlanIn in;
    int i, stage, changed = 0, empty = 0, pooled = 0, chainsaw = 0, plainKept = 0;
    for (stage = 1; stage <= 8; ++stage) {
        in = In(RZP_ALL, 3, NULL, 0, 0, &g_wt);
        in.e = NULL;  // WTP_EMPTY
        Plan(&in, stage, &a, &b);
        changed += a.s.changed + b.s.changed, empty += a.s.empty + b.s.empty, pooled += a.s.pooled + b.s.pooled;
    }
    CHECK(!changed && empty == pooled && pooled > 100, "nothing on: every pooled slot keeps its item, counted (%d of %d)", empty, pooled);
    memset(s, 0, sizeof s);
    s[WtItemIndex(0x35)] = WT_TOTAL;  // only the Chainsaw (weapon spots only)
    for (stage = 1; stage <= 8; ++stage) {
        in = In(RZP_ALL, 3, NULL, 0, 0, &g_wt);
        Shares(&in, 0, s, 0, 0);
        Plan(&in, stage, &a, &b);
        for (i = 0; i < g_sc[stage][0].n; ++i) {
            if (!a.p[i]) continue;
            if (g_sc[stage][0].s[i].kind == RZK_PLAIN) plainKept += a.o[i] == g_sc[stage][0].s[i].item;
            chainsaw += a.o[i] == 0x35;
        }
    }
    printf("info: all zero: %d of %d kept; Chainsaw only: %d plain kept, %d Chainsaw(s)\n", empty, pooled, plainKept, chainsaw);
    CHECK(plainKept > 20 && chainsaw > 0, "only the Chainsaw on: plain spots keep their items (%d), weapon spots draw it (%d)", plainKept, chainsaw);
    memset(s, 0, sizeof s);
    s[WtItemIndex(0x0A)] = WT_TOTAL;  // only the Ampoule: Same World in stage 4 (not in its set) = nothing eligible
    in = In(RZP_WORLD, 3, NULL, 0, 0, &g_wt);
    Shares(&in, 0, s, 1, RzWorldMaskOf(&g_sc[4][0], &g_sc[4][1]));
    CHECK(in.e == NULL, "Same World with none of the world's set on: nothing eligible (WTP_EMPTY)");
    Plan(&in, 4, &a, &b);
    CHECK(!a.s.changed && !b.s.changed && b.s.empty == b.s.pooled, "... and every pooled slot keeps its item");
}

// v3.67 WP367: a never-placeable entry's reason: no pickup text yet (Pistol, Torch), else its model loads in few rooms
static int NeverWhy(int i) { return (kWtItems[i].flags & WTF_NO_TEXT) ? WTW_NO_TEXT : WTW_NEVER_LOOSE; }
// ---------------------------------------------------------------- v3.67 WP367: the pickup-script hook's five weapons
// (staging\v367_weapons\RESEARCH.md section 5, step 1; src\pickscript.inc): the hook's table on the stock exe (each script
// checked, a changed one unanswered), ItemGetPickupScript with the hook (every other id the stock answer), the weapon table
// with the hook (plain spots take the four wp_model.bin weapons; the legacy draw still v3.64's), the weighted plans with
// 100 % on them (placed, once a room, never owned, the record words, Same World), One Weapon / All Weapons, the guards
static RzWeapons g_wtH;  // g_wt + the hook's answers on the stock exe
static unsigned g_hookAns[RZ_ITEM_N];
static unsigned StockLookup(const RzWin *w, int item)  // ItemGetPickupScript 0x4F4790 as the stock code (the table, else 0x62DD0C's)
{
    unsigned s, it;
    int i;
    for (i = 0; i < 40; ++i)
        if (RzRd(w, 0x62DD18u + 8u * (unsigned)i + 4u, &it) && (int)(short)(it & 0xFFFFu) == item && RzRd(w, 0x62DD18u + 8u * (unsigned)i, &s)) return s;
    return RzRd(w, 0x62DD0Cu, &s) ? s : 0;
}
static unsigned HookedLookup(const RzWin *w, const unsigned *ans, int item)  // hkPsScript: an answered id, else the stock code
{
    return (unsigned)item <= (unsigned)(RZ_ITEM_N - 1) && ans[item] ? ans[item] : StockLookup(w, item);
}
static void TestHook367(void)
{
    static const unsigned char kHook[RZ_HOOK_N] = { 0x11, 0x2F, 0x30, 0x31, 0x35 };
    static unsigned char copy[RZ_SCRIPT_HI - RZ_DATA_LO];
    RzWin w = ExeWin(), wc;
    unsigned ans2[RZ_ITEM_N];
    int i, k, n, bad = 0;
    n = RzHookAnswers(&w, g_hookAns);
    for (k = 0; k < RZ_HOOK_N; ++k)
        bad += kRzHookScripts[k].item != kHook[k] || g_hookAns[kHook[k]] != kRzHookScripts[k].script || RzTableHasItem(&w, kHook[k]) ||
               !RzStdScript(&w, g_hookAns[kHook[k]], kHook[k]) || g_hookAns[kHook[k]] == StockLookup(&w, kHook[k]);
    CHECK(n == RZ_HOOK_N && !bad, "v3.67 hook on the stock exe: all five answered with their stock-shaped scripts giving them (%d, %d wrong)", n, bad);
    CHECK(StockLookup(&w, 0x11) == 0x618C60u && ImgU32(0x618C60u + 4u * 13u) == 4u && ImgU32(0x618C60u + 4u) == 0u && StockLookup(&w, 0x14) == 0x618F60u &&
          RzTableHasItem(&w, 0x14) && RzTableHasItem(&w, 1) && !RzTableHasItem(&w, 0x10) && !RzTableHasItem(&w, 0x34),
          "v3.67: the stock lookup gives the five (and the Pistol / Torch) the default script 0x618C60 (BANK 0, GIVE 4: a Holy Candle)");
    CHECK(!RzHookScriptOk(&w, 0x30, 0x619868u) && !RzHookScriptOk(&w, 0x14, 0x618F60u) && !RzHookScriptOk(&w, 0x10, 0x618C60u) &&
          !RzHookScriptOk(&w, 0x11, 0x619869u) && !RzHookScriptOk(&w, 0, 0x619868u) && !RzHookScriptOk(&w, RZ_ITEM_N, 0x619868u),
          "v3.67: a script of another item, an id the table has, a misaligned script, ids out of range: refused");
    for (i = -300, bad = 0; i < 0x200; ++i) {  // every other id: the stock answer; the five: theirs
        const int mine = i == 0x11 || i == 0x2F || i == 0x30 || i == 0x31 || i == 0x35;
        bad += mine ? HookedLookup(&w, g_hookAns, i) != g_hookAns[i] : HookedLookup(&w, g_hookAns, i) != StockLookup(&w, i);
    }
    CHECK(!bad, "v3.67 ItemGetPickupScript hooked: ids -300 .. 0x1FF other than the five answer as the stock code (%d differ)", bad);
    // a changed script word (another mod, a patched .data): that id unanswered, the others answered
    memcpy(copy, w.base, sizeof copy);
    wc = w, wc.base = copy;
    copy[0x62AD10u + 4u * 13u - RZ_DATA_LO] ^= 0x01;  // the Rusty Axe's GIVE operand 0x30 -> 0x31
    n = RzHookAnswers(&wc, ans2);
    CHECK(n == 4 && !ans2[0x30] && ans2[0x11] && ans2[0x31] && ans2[0x35] && ans2[0x2F], "v3.67: a changed script: that id unanswered (%d answered)", n);
    memcpy(copy, w.base, sizeof copy);
    copy[0x62DD18u + 8u * 39u + 4u - RZ_DATA_LO] = 0x11;  // the table's last row names the Revolver
    n = RzHookAnswers(&wc, ans2);
    CHECK(n == 4 && !ans2[0x11], "v3.67: an id the table has is never answered by the hook (%d)", n);
    CHECK(RzHookBits(g_hookAns) == (1ull << 1 | 1ull << 0x1F | 1ull << 0x20 | 1ull << 0x21 | 1ull << 0x25) && !RzHookBits(NULL) &&
          !WtMaskNoScript(RzHookBits(g_hookAns)) && WtMaskNoScript(RzHookBits(ans2)) == WT_BIT(WtItemIndex(0x11)),
          "v3.67: the hook's bits; no-script = only the unanswered ones");
    // the weapon table with the hook
    g_wtH = g_wt;
    RzWeaponsSetHook(&g_wtH, g_hookAns);
    for (i = 0, bad = 0; i < RZ_ITEM_N; ++i) {
        const int four = i == 0x11 || i == 0x30 || i == 0x31 || i == 0x35;
        bad += g_wtH.def[i] != g_wt.def[i] || g_wtH.rec[i] != g_wt.rec[i] || g_wtH.m57[i] != g_wt.m57[i];
        bad += RzWeaponFits(&g_wtH, i, 0) != (RzWeaponFits(&g_wt, i, 0) || four);
        bad += RzWeaponFits(&g_wtH, i, 1) != RzWeaponFits(&g_wt, i, 1);
        bad += RzWeaponFitsV364(&g_wtH, i, 0) != RzWeaponFits(&g_wt, i, 0) || RzWeaponFitsV364(&g_wtH, i, 1) != RzWeaponFits(&g_wt, i, 1);
        bad += g_wtH.hook[i] != (i == 0x11 || i == 0x2F || i == 0x30 || i == 0x31 || i == 0x35);
    }
    CHECK(!bad && !RzWeaponFits(&g_wtH, 0x2F, 0) && !RzWeaponFits(&g_wtH, 0x2F, 1) && !RzWeaponFits(&g_wtH, 0x10, 0) &&
          !RzWeaponFits(&g_wtH, 0x34, 1) && !RzWeaponFits(&g_wtH, 0x12, 1) && RzWeaponFits(&g_wtH, 0x11, 0),
          "v3.67 weapon table: plain spots take the Revolver, Rusty Axe, Pickaxe, Chainsaw; the Spade still not (item_model2.bin), "
          "nor the Pistol / Torch / Steel Pipe; v3.64's rule unchanged (%d wrong)", bad);
    {
        RzWeapons none = g_wt;
        RzWeaponsSetHook(&none, NULL);
        CHECK(!memcmp(&none, &g_wt, sizeof none), "v3.67: no hook (NULL) = the v3.66 table");
    }
    // the legacy draw with the hook's table: still v3.64's picks (its own fit rule)
    {
        static unsigned char bits[RZ_TAKEN_ROOMS * RZ_TAKEN_SLOTS / 8];
        unsigned x = 777, r0[RZ_VMAX], r1[RZ_VMAX];
        unsigned char o0[RZ_VMAX], p0[RZ_VMAX], o1[RZ_VMAX], p1[RZ_VMAX];
        int stage, si, v, cmp = 0;
        for (bad = 0, stage = 0; stage < RZ_STAGES; ++stage)
            for (si = 0; si < 1500; ++si) {
                const unsigned seed = Rnd(&x) | 1u;
                const unsigned long long owned = si % 3 ? 0 : (unsigned long long)Rnd(&x) << 8 & 0x3FFFFFFFFFull;
                VPlan a, b;
                RzPlanIn in = In(RZP_ALL, seed, NULL, si % 5u, owned, &g_wtH);
                in.legacy = WtLegacyItems(kWtLItems, in.mode, 0, 0);
                Shares(&in, 0, kWtLItems, 0, 0);
                for (i = 0; i < (int)sizeof bits; ++i) bits[i] = (unsigned char)(Rnd(&x) & Rnd(&x) & Rnd(&x));
                in.taken = si & 1 ? bits : NULL;
                Plan(&in, stage, &a, &b);
                Ref364Plan(stage, seed, in.roomSalt, in.roomAll, owned, in.taken, o0, p0, r0, o1, p1, r1);
                for (v = 0; v < 1 + g_has1[stage]; ++v)
                    for (i = 0; i < g_sc[stage][v].n; ++i, ++cmp)
                        bad += (v ? b.o : a.o)[i] != (v ? o1 : o0)[i] || (v ? b.r : a.r)[i] != (v ? r1 : r0)[i];
            }
        CHECK(cmp > 200000 && !bad, "v3.67: with the hook's table the legacy draw is still v3.64's Random (%d slot plans, %d differ)", cmp, bad);
    }
    // the weighted draw with 100 % on each of the four (All Worlds): at plain spots too, once a room, the record words fit
    for (k = 0; k < 5; ++k) {
        const int item = kHook[k], e = WtItemIndex(item);
        unsigned s[WT_N_ITEMS];
        int plain = 0, wsp = 0, plainNoHook = 0, owned = 0, dup = 0, recBad = 0, stage, v, seed;
        memset(s, 0, sizeof s);
        s[e] = WT_TOTAL;
        for (seed = 1; seed <= 200; ++seed)
            for (stage = 1; stage <= 8; ++stage) {
                VPlan a, b, c, d;
                RzPlanIn in = In(RZP_ALL, (unsigned)seed * 7919u, NULL, (unsigned)seed, 0, &g_wtH), in0, ino;
                Shares(&in, 0, s, 0, 0);
                Plan(&in, stage, &a, &b);
                in0 = in, in0.wt = &g_wt;  // no hook: fail closed
                Plan(&in0, stage, &c, &d);
                ino = in, ino.owned = 1ull << (item - 0x10);  // owned: never
                Shares(&ino, 1, s, 0, 0);
                for (v = 0; v < 1 + g_has1[stage]; ++v) {
                    const RzScan *sc = &g_sc[stage][v];
                    const VPlan *pl = v ? &b : &a, *pn = v ? &d : &c;
                    int j;
                    CheckFit(&in, sc, pl, stage, v);
                    CheckFit(&in0, sc, pn, stage, v);
                    for (i = 0; i < sc->n; ++i) {
                        if (!pl->p[i]) continue;
                        if (pl->o[i] == item && sc->s[i].item != item) {
                            if (sc->s[i].kind == RZK_PLAIN) ++plain;
                            else ++wsp, recBad += pl->r[i] != (g_wt.rec[item] ? g_wt.rec[item] : 0u);
                        }
                        plainNoHook += pn->p[i] && sc->s[i].kind == RZK_PLAIN && pn->o[i] == item;
                        for (j = 0; j < i; ++j)  // two DRAWN copies in a room (a stock spot of it that kept its item is the game's own)
                            dup += pl->p[j] && sc->s[j].room == sc->s[i].room && pl->o[j] == item && pl->o[i] == item &&
                                   sc->s[j].item != item && sc->s[i].item != item;
                    }
                }
                {
                    VPlan e1, e2;
                    Plan(&ino, stage, &e1, &e2);
                    for (v = 0; v < 1 + g_has1[stage]; ++v)
                        for (i = 0; i < g_sc[stage][v].n; ++i)  // (its own stock spots keep it: the game hides an owned weapon's pickup)
                            owned += (v ? e2.p : e1.p)[i] && (v ? e2.o : e1.o)[i] == item && g_sc[stage][v].s[i].item != item;
                }
            }
        if (item == 0x2F)
            CHECK(!plain && !wsp && !plainNoHook, "v3.67 Item Types 100 %% Spade: still never placed (its model loads in few rooms; probe P3)");
        else
            CHECK(plain > 100 && wsp > 0 && !plainNoHook && !owned && !dup && !recBad,
                  "v3.67 Item Types 100 %% %s: at plain spots %d, weapon spots %d (their own simple record); without the hook never "
                  "at a plain spot (%d); owned never (%d); once a room (%d dup); records %d wrong", RzItemName(item), plain, wsp,
                  plainNoHook, owned, dup, recBad);
    }
    // Same World: the Revolver's set is the Subway's (its 2:1 spot) and the 6:17 / 8:17 worlds'; elsewhere never
    {
        unsigned s[WT_N_ITEMS];
        int stage, v, seed, inSet = 0, outSet = 0;
        memset(s, 0, sizeof s);
        s[WtItemIndex(0x11)] = 5000, s[WtItemIndex(9)] = 5000;
        for (stage = 1; stage <= 8; ++stage) {
            const WtMask world = RzWorldMaskOf(&g_sc[stage][0], g_has1[stage] ? &g_sc[stage][1] : NULL);
            const int has = (world >> WtItemIndex(0x11) & 1u) != 0;
            for (seed = 1; seed <= 100; ++seed) {
                VPlan a, b;
                RzPlanIn in = In(RZP_WORLD, (unsigned)seed, NULL, (unsigned)seed, 0, &g_wtH);
                Shares(&in, 0, s, 1, world);
                Plan(&in, stage, &a, &b);
                for (v = 0; v < 1 + g_has1[stage]; ++v)
                    for (i = 0; i < g_sc[stage][v].n; ++i)
                        if ((v ? b.p : a.p)[i] && (v ? b.o : a.o)[i] == 0x11 && g_sc[stage][v].s[i].kind == RZK_PLAIN) *(has ? &inSet : &outSet) += 1;
            }
        }
        CHECK(inSet > 0 && !outSet, "v3.67 Same World: the Revolver at plain spots only in its own worlds (%d in, %d outside)", inSet, outSet);
    }
    // One Weapon (mode 1): weapons out = none of the four drawn; One Weapon Mode On = drawn, the Subway row still out; All
    // Weapons (mode 2): the row and Room 302's refills stay stock
    {
        unsigned s[WT_N_ITEMS];
        int gm, out, stage, v, seed;
        memset(s, 0, sizeof s);
        for (k = 0; k < 5; ++k) if (kHook[k] != 0x2F) s[WtItemIndex(kHook[k])] = 2000;
        s[WtItemIndex(9)] = 2000;
        for (gm = 0; gm < 3; ++gm)
            for (out = 0; out < 2; ++out) {
                const int wo = gm == 1 && out;
                int drawn = 0, rowIn = 0, refillIn = 0, spotsIn = 0;
                for (seed = 1; seed <= 60; ++seed)
                    for (stage = 1; stage <= 8; ++stage) {
                        VPlan a, b;
                        RzPlanIn in = In(RZP_ALL, (unsigned)seed * 31u, NULL, (unsigned)seed, 0, &g_wtH);
                        in.gameMode = gm, in.weaponsOut = wo;
                        Shares(&in, 0, s, 0, 0);
                        Plan(&in, stage, &a, &b);
                        for (v = 0; v < 1 + g_has1[stage]; ++v)
                            for (i = 0; i < g_sc[stage][v].n; ++i) {
                                const RzSlot *sl = &g_sc[stage][v].s[i];
                                const VPlan *pl = v ? &b : &a;
                                if (!pl->p[i]) continue;
                                drawn += RzIsHenryWeapon(pl->o[i]) && pl->o[i] != sl->item;
                                rowIn += IsOneChoice(stage, sl);
                                refillIn += RzModeRefillSlot(2, stage, sl) && gm == 2;
                                spotsIn += sl->kind == RZK_WEAPON;
                            }
                    }
                if (wo) CHECK(!drawn && !spotsIn && !rowIn, "v3.67 One Weapon, One Weapon Mode Off: none of the hook's weapons drawn (%d), weapon spots stock (%d)", drawn, spotsIn);
                else if (gm) CHECK(drawn && !rowIn && !refillIn, "v3.67 game mode %d: drawn (%d); the Subway row (%d) and the All Weapons refills (%d) never pooled", gm, drawn, rowIn, refillIn);
                else CHECK(drawn && rowIn, "v3.67 game mode 0: drawn (%d); the row pooled (%d: the game marks it taken in mode 0)", drawn, rowIn);
            }
    }
    // the Steel Pipe guard and the reasons (Item Types)
    {
        WtMask E;
        unsigned char why[WT_N_MAX];
        const int pipe = WtItemIndex(0x12);
        RzItemMaskWhy(&E, why, 1, 0, 0, 0, 0, 0);
        bad = why[pipe] != WTW_PIPE || (E >> pipe & 1u);
        RzItemMaskWhy(&E, why, 1, 0, 0, 0, 1, 0);
        bad += why[pipe] != WTW_PIPE;  // (first: before One Weapon)
        RzItemMaskWhy(&E, why, 1, 0, 0, 0, 0, 1);
        bad += why[pipe] != WTW_NEVER_LOOSE;
        RzItemMaskWhy(&E, why, 0, 0, 0, 0, 0, 0);
        bad += why[pipe] != WTW_NEVER_LOOSE;  // (the title: no guard)
        for (k = 0; k < 5; ++k) bad += kHook[k] == 0x2F ? why[WtItemIndex(0x2F)] != WTW_NEVER_LOOSE : why[WtItemIndex(kHook[k])] || !(E >> WtItemIndex(kHook[k]) & 1u);
        bad += why[WtItemIndex(0x10)] != WTW_NO_TEXT || why[WtItemIndex(0x34)] != WTW_NO_TEXT || why[WtItemIndex(0x13)] != WTW_NEVER_LOOSE ||
               why[WtItemIndex(0x32)] != WTW_NEVER_LOOSE;
        CHECK(!bad, "v3.67 Item Types reasons: the Steel Pipe 'Not before the bathroom pipe.' (v3.68 words) in a game while 0x5EB is clear, else "
              "'Its model is in too few rooms.' (with the Knife, Stun Gun, Spade); the Pistol / Torch 'No pickup message for it yet.'; "
              "the Revolver, Rusty Axe, Pickaxe, Chainsaw live (%d wrong)", bad);
    }
}

// the menu's mask (RzMenuItemMask's pure part) and the plan's E are one function
static void TestMenuMask(void)
{
    WtMask E, P;
    unsigned char why[WT_N_MAX];
    const WtMask world4 = RzWorldMaskOf(&g_sc[4][0], &g_sc[4][1]);
    const unsigned long long own = 1ull << (0x14 - 0x10);  // the Bat
    int i, bad = 0;
    RzItemMaskWhy(&E, why, 0, 1, world4, own, 1, 1);  // the title: never placeable only, whatever else is asked
    for (i = 0; i < WT_N_ITEMS; ++i) bad += (WtMaskNeverPlace() >> i & 1u) ? why[i] != NeverWhy(i) || (E >> i & 1u) :
                                              i >= WT_N_HENRY ? why[i] != WTW_EILEEN || (E >> i & 1u) :  // v3.105.0 EILEEN WPN: hers out here
                                              why[i] || !(E >> i & 1u);
    CHECK(!bad, "menu at the title: only the 6 never-placeable grey (%d wrong)", bad);
    RzItemMaskWhy(&E, why, 1, 1, world4, own, 0, 1);
    CHECK(why[WtItemIndex(0x14)] == WTW_OWNED && why[WtItemIndex(0x15)] == WTW_WORLD && why[WtItemIndex(0x10)] == WTW_NO_TEXT &&
          why[WtItemIndex(0x13)] == WTW_NEVER_LOOSE &&
          !why[WtItemIndex(9)] && (E >> WtItemIndex(9) & 1u) && why[WtItemIndex(0x0A)] == WTW_WORLD && !(E >> WtItemIndex(0x0A) & 1u),
          "menu in a game: owned, not in the world's set, never placeable; the world's own live");
    RzItemMaskWhy(&E, why, 1, 0, 0, own, 1, 1);
    for (i = 0, bad = 0; i < WT_N_ITEMS; ++i) {
        const int wpn = (kWtItems[i].flags & WTF_WEAPON) != 0, np = (WtMaskNeverPlace() >> i & 1u) != 0;
        bad += wpn ? why[i] != (np ? NeverWhy(i) : i >= WT_N_HENRY ? WTW_EILEEN : WTW_ONE_WEAPON) || (E >> i & 1u) : why[i] || !(E >> i & 1u);
    }
    CHECK(!bad, "menu in a One Weapon game (weapons out): every weapon grey, never placeable first (%d wrong)", bad);
    {
        RzPlanIn in = In(RZP_WORLD, 1, NULL, 0, own, &g_wt);
        Shares(&in, 0, kWtLItems, 1, world4);
        RzItemMaskWhy(&P, NULL, 1, 1, world4, own, 0, 1);
        CHECK(in.E == P, "the plan's E is the menu's in a game");
    }
}

// a plan is a pure function of its inputs (a load counts no visit: worldvisit_sim.h; the same counts = the same items)
static void TestDeterminism(void)
{
    static const unsigned kSeeds[] = { 1, 2, 12345, 0xDEADBEEFu, 4294967295u };
    int si, stage, mode, gm;
    for (si = 0; si < 5; ++si)
        for (mode = 0; mode < 3; ++mode)
            for (gm = 0; gm < 3; ++gm)
                for (stage = 0; stage < RZ_STAGES; ++stage) {
                    VPlan a, b, c, d;
                    RzPlanIn in = In(mode, kSeeds[si], NULL, 3, 0, &g_wt);
                    in.gameMode = gm, in.weaponsOut = gm == 1 && si & 1;
                    Shares(&in, 0, kWtLItems, mode == RZP_WORLD, RzWorldMaskOf(&g_sc[stage][0], g_has1[stage] ? &g_sc[stage][1] : NULL));
                    Plan(&in, stage, &a, &b);
                    Plan(&in, stage, &c, &d);
                    CHECK(!memcmp(a.o, c.o, g_sc[stage][0].n) && (!g_has1[stage] || !memcmp(b.o, d.o, g_sc[stage][1].n)),
                          "a plan is the same twice");
                    if (mode == RZI_OFF) CHECK(!a.s.pooled && !a.s.changed && (!g_has1[stage] || (!b.s.pooled && !b.s.changed)),
                                               "Off: nothing in the pool");
                    CheckFit(&in, &g_sc[stage][0], &a, stage, 0);
                    if (g_has1[stage]) CheckFit(&in, &g_sc[stage][1], &b, stage, 1);
                }
    {   // without the weapon table (wt NULL) the weapon spots stay, plain spots never draw weapons
        VPlan a, b;
        int i;
        RzPlanIn in = In(RZP_ALL, 5, NULL, 0, 0, NULL);
        Shares(&in, 0, kWtLItems, 0, 0);
        Plan(&in, 2, &a, &b);
        for (i = 0; i < g_sc[2][1].n; ++i) {
            if (g_sc[2][1].s[i].kind == RZK_WEAPON) CHECK(!b.p[i] && b.o[i] == g_sc[2][1].s[i].item && b.r[i] == g_sc[2][1].s[i].rec,
                                                          "no weapon table: a weapon spot stays");
            else CHECK(!RzIsHenryWeapon(b.o[i]), "no weapon table: no weapon drawn");
        }
    }
}

// ---------------------------------------------------------------- made-up scripts
static unsigned g_buf[512];
static int g_bn;
static void Put(unsigned tag, int argc, ...)
{
    va_list ap;
    int i;
    va_start(ap, argc);
    g_buf[g_bn++] = tag | (unsigned)argc << 16;
    for (i = 0; i < argc; ++i) g_buf[g_bn++] = va_arg(ap, unsigned);
    va_end(ap);
}
static RzWin BufWin(void)
{
    RzWin w;
    w.base = (const unsigned char *)g_buf, w.lo = 0x10000u, w.hi = 0x10000u + 4u * (unsigned)g_bn;
    return w;
}
static void TestMadeUp(void)
{
    RzScan sc;
    RzWin w;
    g_bn = 0;
    Put(0, 1, 3);                        // room 3
    Put(1, 1, 4), Put(0x0F, 1, 9), Put(0x1B, 1, 7);  // n 0: plain (the room's first command is a tag 1: no flush)
    Put(1, 1, 4), Put(0x0F, 1, 0x30);    // n 1: a weapon without a record
    Put(1, 1, 4), Put(0x0F, 1, 1), Put(0x18, 1, 0x61AFFCu);  // n 2: its own record
    Put(1, 1, 4), Put(0x0F, 1, 1), Put(0x0B, 1, 0xF000F001u);  // n 3: a model
    Put(1, 1, 4), Put(0x0F, 1, 1), Put(0x29, 1, 2);  // n 4: two item words
    Put(1, 1, 4), Put(0x0F, 1, 6);       // n 5: item 6
    Put(1, 1, 4), Put(0x0F, 1, 1), Put(3, 1, 0x401000u);  // n 6: its own create
    Put(1, 1, 2), Put(0x0F, 1, 1);       // n 7: an enemy
    Put(1, 1, 4), Put(0x0A, 4, 0, 0, 0x0B, 0xF), Put(0x25, 1, 0x12345);  // n 8: tag 0x0A's item, tag 0x25's bit
    Put(1, 1, 4), Put(0x0F, 1, 0x14), Put(0x18, 1, 0x10000u);  // n 9: a weapon with a "record" that is no record
    Put(0, 1, 4);                        // room 4
    Put(1, 1, 4), Put(0x29, 1, 8), Put(0x1B, 1, 3);  // n 0 (the end of the room flushes the last)
    g_buf[g_bn++] = 0xF0F0F0F0u;
    w = BufWin();
    CHECK(RzScanScript(&w, 0x10000u, &sc) && sc.rooms == 2 && sc.kind4 == 10, "made up: scanned (rooms %d, kind4 %d)", sc.rooms, sc.kind4);
    CHECK(sc.n == 3 && sc.nPlain == 3 && !sc.nWeapon && sc.s[0].room == 3 && sc.s[0].n == 0 && sc.s[0].item == 9 && sc.s[0].taken == 7 &&
          sc.s[0].va == 0x10000u + 4 * 5, "made up: the first object of a room (n 0, its item word); no weapon spot");
    CHECK(sc.s[1].room == 3 && sc.s[1].n == 8 && sc.s[1].item == 0x0B && sc.s[1].taken == 0x2345 && sc.s[2].room == 4 &&
          sc.s[2].n == 0 && sc.s[2].item == 8 && sc.s[2].taken == 3, "made up: tag 0x0A / 0x29 / 0x25, the last object of a room");
    CHECK(sc.roomStart[3] == 0x10000u + 8 && sc.roomStart[4] != 0 && !sc.roomStart[5], "made up: room starts");
    {
        RzWin s = w;
        s.hi -= 8;
        CHECK(!RzScanScript(&s, 0x10000u, &sc) && sc.bad, "made up: a script running past the window is refused");
        CHECK(!RzScanScript(&w, 0x10002u, &sc), "made up: a misaligned start is refused");
    }
    g_bn = 0;
    Put(0, 1, 300);
    g_buf[g_bn++] = 0xF0F0F0F0u;
    w = BufWin();
    CHECK(!RzScanScript(&w, 0x10000u, &sc), "made up: a room >= 256 is refused");
}

// ---------------------------------------------------------------- patch and restore
static void TestPatch(void)
{
    unsigned words[3] = { 9, 1, 4 };
    RzPatchRec r[3] = { { &words[0], 9, 4 }, { &words[1], 2, 8 }, { &words[2], 4, 5 } };
    int n = 0;
    n += RzPatchOne(&r[0]);
    CHECK(n == 1 && words[0] == 4, "patch: written over the stock item");
    CHECK(!RzPatchOne(&r[1]) && words[1] == 1, "patch: a word without the stock item is left");
    n += RzPatchOne(&r[2]);
    CHECK(n == 2 && words[2] == 5, "patch: the second word written");
    words[2] = 7;  // another writer during the build
    r[1] = r[2];   // (the list holds only the written ones, as RzBeforeScript keeps it)
    CHECK(RzRestoreAll(r, 2) == 1 && words[0] == 9 && words[2] == 7, "restore: ours back to stock, another writer's value left (and counted)");
}

// ---------------------------------------------------------------- v3.48 fix1 (Codex inspection 1)
static void SetTaken(unsigned char *bits, int room, int bit) { bits[room * 8 + bit / 8] |= (unsigned char)(1u << (bit % 8)); }
// RZ-001: a revisit with taken slots holding weapons: taken slots keep their item and change nothing else. The plan of the
// untaken slots equals the plan of the same scan with the taken slots removed (they neither redraw nor reserve a weapon).
// v3.65 RZ365B: both draws (lg 1 = the legacy draw, 0 = the weighted draw)
static void TestTakenSlots(void)
{
    static unsigned rooms[RZ_ROOMS];
    static unsigned char bits[RZ_TAKEN_ROOMS * RZ_TAKEN_SLOTS / 8];
    const RzScan *sc = &g_sc[2][1];
    int k, i, blockedBefore = 0, takenWeapons = 0, checked = 0, lg;
    for (lg = 0; lg < 2; ++lg)
    for (k = 1; k <= 300; ++k) {
        RzScan cut = *sc;
        VPlan a, b, c, d, e, f;
        RzPlanIn in, inCut;
        int m = 0, j;
        memset(bits, 0, sizeof bits);
        for (i = 0; i < sc->n; ++i)  // the weapon row of room 1 (bits 11..21) partly taken, and one plain spot elsewhere
            if ((sc->s[i].room == 1 && sc->s[i].kind == RZK_WEAPON && (sc->s[i].taken + k) % 3 == 0) ||
                (sc->s[i].kind == RZK_PLAIN && i == k % sc->n)) {
                SetTaken(bits, sc->s[i].room, sc->s[i].taken);
                takenWeapons += sc->s[i].kind == RZK_WEAPON;
            }
        for (i = 0; i < RZ_ROOMS; ++i) rooms[i] = (unsigned)k;
        in = In(RZP_ALL, 4242, rooms, 0, 0, &g_wt);
        Shares(&in, 0, kWtLItems, 0, 0);
        in.legacy = lg;
        in.taken = bits;
        RzPlanStage(&in, 2, &g_sc[2][0], sc, a.o, a.p, a.r, &a.s, b.o, b.p, b.r, &b.s);
        // without the taken state (round 2): count the cases where a taken slot's weapon was missing from an untaken one
        inCut = in;
        inCut.taken = NULL;
        RzPlanStage(&inCut, 2, &g_sc[2][0], sc, c.o, c.p, c.r, &c.s, d.o, d.p, d.r, &d.s);
        // the scan without the taken slots
        cut.n = 0;
        for (i = 0; i < sc->n; ++i) {
            RzPlanIn t = in;
            t.taken = bits;
            if (!RzSlotTaken(&t, &sc->s[i])) cut.s[cut.n++] = sc->s[i];
        }
        inCut.taken = NULL;
        RzPlanStage(&inCut, 2, &g_sc[2][0], &cut, e.o, e.p, e.r, &e.s, f.o, f.p, f.r, &f.s);
        for (i = 0; i < sc->n; ++i) {
            RzPlanIn t = in;
            if (RzSlotTaken(&t, &sc->s[i])) {
                CHECK(b.o[i] == sc->s[i].item && b.r[i] == sc->s[i].rec, "RZ-001: a taken slot keeps its item and record");
                continue;
            }
            CHECK(b.o[i] == f.o[m] && b.r[i] == f.r[m], "RZ-001: an untaken slot's draw ignores the taken slots (k %d slot %d)", k, i);
            ++m, ++checked;
            for (j = 0; j < i; ++j)
                if (sc->s[j].room == sc->s[i].room && RzIsHenryWeapon(b.o[i]) && b.o[j] == b.o[i] && !RzSlotTaken(&t, &sc->s[j]))
                    CHECK(0, "RZ-001: one weapon twice among a room's untaken slots");
            if (d.o[i] != b.o[i]) ++blockedBefore;
        }
    }
    printf("info: RZ-001: %d untaken slots checked, %d taken weapon spots, %d drew otherwise without the taken state\n", checked,
           takenWeapons, blockedBefore);
    CHECK(checked > 2000 && takenWeapons > 600, "RZ-001: enough cases (%d untaken slots, %d taken weapon spots)", checked, takenWeapons);
    CHECK(blockedBefore > 0, "RZ-001: without the taken state some untaken slot drew otherwise (%d: the bug the fix removes)", blockedBefore);
    {   // the game's rule outside its array: a room >= 50 or a bit >= 64 reads as taken
        RzPlanIn t = In(RZP_ALL, 1, NULL, 0, 0, NULL);
        RzSlot s;
        memset(&s, 0, sizeof s);
        memset(bits, 0, sizeof bits);
        t.taken = bits;
        s.room = 49, s.taken = 63;
        CHECK(!RzSlotTaken(&t, &s), "taken: room 49 bit 63 clear");
        SetTaken(bits, 49, 63);
        CHECK(RzSlotTaken(&t, &s), "taken: room 49 bit 63 set");
        s.room = 50;
        CHECK(RzSlotTaken(&t, &s), "taken: room 50 = taken (outside the array)");
        t.taken = NULL;
        CHECK(!RzSlotTaken(&t, &s), "taken: no bits = nothing taken");
    }
}
// RZ-003: the room visit count is 32 bit and stops at the top (never back to an earlier value)
static void TestVisitCount(void)
{
    unsigned k = 0, prev = 0;
    int i, up = 1;
    for (i = 0; i < 70000; ++i) {
        k = RzVisitNext(k);
        up &= k > prev;
        prev = k;
    }
    CHECK(up && k == 70000u, "RZ-003: 70000 visits count up without wrapping (%u)", k);
    CHECK(RzVisitNext(0xFFFFu) == 0x10000u && RzVisitNext(0xFFFFFFFEu) == 0xFFFFFFFFu && RzVisitNext(0xFFFFFFFFu) == 0xFFFFFFFFu,
          "RZ-003: past 65535, and it stops at 4294967295");
    CHECK(RzVisitKey(99, 0x10001u) != RzVisitKey(99, 1u), "RZ-003: visit 65537 is not visit 1");
}
// RZ-002: the patch stack: a run inside a run keeps the outer list; reverse order; the depth limit; a pop of an outer level
// also restores an inner one that was never popped
static void TestPatchStack(void)
{
    static RzPatchStack st;
    unsigned w[6] = { 1, 2, 3, 4, 5, 6 };
    int d0, d1, d2, k, deep[RZ_DEPTH + 2];
    memset(&st, 0, sizeof st);
    d0 = RzStackPush(&st);
    CHECK(d0 == 0 && RzStackAdd(&st, d0, &w[0], 1, 10) && RzStackAdd(&st, d0, &w[1], 2, 20), "stack: level 0 writes");
    CHECK(RzStackAdd(&st, d0, &w[0], 10, 11) && w[0] == 11, "stack: the same word twice in a level");
    d1 = RzStackPush(&st);  // a nested room build
    CHECK(d1 == 1 && RzStackAdd(&st, d1, &w[2], 3, 30) && st.n[0] == 3 && st.n[1] == 1, "stack: the nested run has its own list");
    CHECK(RzStackPop(&st, d1) == 0 && w[2] == 3 && w[0] == 11 && w[1] == 20 && st.depth == 1, "stack: the inner pop restores only its words");
    CHECK(RzStackPop(&st, d0) == 0 && w[0] == 1 && w[1] == 2 && st.depth == 0, "stack: the outer pop restores its words, the last first");
    // a word changed by someone else: left as found, counted
    d0 = RzStackPush(&st);
    RzStackAdd(&st, d0, &w[3], 4, 40);
    w[3] = 41;
    CHECK(RzStackPop(&st, d0) == 1 && w[3] == 41, "stack: another writer's value is left and counted");
    // an inner level never popped (its frame was skipped): the outer pop restores it too
    d0 = RzStackPush(&st);
    RzStackAdd(&st, d0, &w[4], 5, 50);
    d1 = RzStackPush(&st);
    RzStackAdd(&st, d1, &w[5], 6, 60);
    CHECK(RzStackPop(&st, d0) == 0 && w[4] == 5 && w[5] == 6 && st.depth == 0, "stack: an outer pop restores an inner level left open");
    // the depth limit: the levels past RZ_DEPTH write nothing; popping them changes no list below
    for (k = 0; k < RZ_DEPTH + 2; ++k) deep[k] = RzStackPush(&st);
    CHECK(deep[RZ_DEPTH] == RZ_DEPTH && !RzStackAdd(&st, deep[RZ_DEPTH], &w[0], 1, 99) && w[0] == 1, "stack: no list past the depth limit");
    RzStackAdd(&st, deep[0], &w[1], 2, 22);
    for (k = RZ_DEPTH + 1; k >= 1; --k) RzStackPop(&st, deep[k]);
    CHECK(w[1] == 22 && st.depth == 1 && st.n[0] == 1, "stack: popping the deep levels keeps level 0's list");
    RzStackPop(&st, deep[0]);
    CHECK(w[1] == 2 && st.depth == 0, "stack: level 0 restored last");
    // the trim (a weapon spot whose item word failed: its record word back)
    d0 = RzStackPush(&st);
    RzStackAdd(&st, d0, &w[0], 1, 7);
    RzStackAdd(&st, d0, &w[1], 2, 8);
    CHECK(RzStackTrim(&st, d0, 1) == 0 && w[1] == 2 && w[0] == 7 && st.n[0] == 1, "stack: trim back to a mark");
    RzStackPop(&st, d0);
    CHECK(w[0] == 1, "stack: then the rest");
    d2 = RzStackPush(&st);
    for (k = 0; k < RZ_PATCH_MAX; ++k) w[0] = 1, RzStackAdd(&st, d2, &w[0], 1, 2), w[0] = 1;
    CHECK(st.n[0] == RZ_PATCH_MAX && !RzStackAdd(&st, d2, &w[0], 1, 2), "stack: a full level refuses (bounded)");
    RzStackPop(&st, d2);
}

int main(int argc, char **argv)
{
    const char *exe = argc > 1 ? argv[1] : "sh4.exe";
    TestTexts();
    TestMigrations();  // v3.56 RI356
    TestGroups();
    TestExe(exe);
    TestLegacyIdentical();  // v3.65 RZ365B
    TestWorldSets();
    TestWeighted();
    TestOneWeapon();
    TestOneChoiceModes();  // v3.65 FIX1 R1
    TestModeRefill();      // v3.65 FIX1 R1
    TestSaveSeeds();       // v3.65 FIX1 R4
    TestSaveSeedSlots();   // v3.65 FIX2 R365P2A-WR-001
    TestSaveSeedPend();    // v3.65 FIX4 R365-F23-001
    TestIncludeRoom();
    TestRerollKeys();
    TestAllZero();
    TestMenuMask();
    TestHook367();  // v3.67 WP367
    TestDeterminism();
    TestMadeUp();
    TestPatch();
    TestTakenSlots();  // v3.48 fix1 RZ-001
    TestVisitCount();  // v3.48 fix1 RZ-003
    TestPatchStack();  // v3.48 fix1 RZ-002
    printf("rando_sim_test: %d check(s), %d failure(s)\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
