// v3.84 RC: native test of the rarity calibration (Randomizer 14 + 15): the user's classes, the new default shares, the class table, the
// T1' tilt at the defaults, the retired v3.64 draw and the read rules ("everyone still on old defaults": an old shipped default reads as the
// new default, a hand-set value stays, nothing is written). Build and run: test\build_rcread_test.cmd. Model: dtmigrate_test.c.
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../src/droptable_sim.h"

static int g_fail, g_n;
static void Say(const char *what, int ok)
{
    ++g_n;
    printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++g_fail;
}
static int Key(const char *k) { return DtItemFind(k, strlen(k)); }
// a [SupplyWeights] section of a list as the menu writes it (WtFormat), parsed back
static int Reparse(const unsigned *v, unsigned *out, WtParseInfo *info)
{
    static char buf[8192];
    const unsigned len = WtFormat(WT_SUPPLY, v, buf, sizeof buf - 1);
    if (!len) return -1;
    buf[len] = 0;
    return WtParse(WT_SUPPLY, buf, len + 1, out, info);
}
int main(void)
{
    static const char *const kM[] = { "SilverAmmo", "Medallion", "Sword" }, *const kL[] = { "Pickaxe", "Ampoule" },
                             *const kR[] = { "Revolver", "Axe", "Spade", "StunGun" },
                             *const kU[] = { "Kit", "Candle", "RevolverAmmo", "Bat", "Driver", "Wood3", "Iron3", "Iron4", "BugSpray", "Chainsaw" };
    unsigned s[WT_N_MAX], v[WT_N_MAX];
    WtParseInfo info;
    DtTable t;
    double p[DT_CELLS], m[DTG_N + 1];
    int i, k, ok, rc;

    // ---- the classes (the user's answers, 2026-12-20)
    ok = 1;
    for (i = 0; i < 3; ++i) ok &= kWtItems[Key(kM[i])].drop == WTD_MYTHIC;
    for (i = 0; i < 2; ++i) ok &= kWtItems[Key(kL[i])].drop == WTD_LEGENDARY;
    for (i = 0; i < 4; ++i) ok &= kWtItems[Key(kR[i])].drop == WTD_RARE;
    for (i = 0; i < 10; ++i) ok &= kWtItems[Key(kU[i])].drop == WTD_UNCOMMON;
    for (i = 0, k = 0; i < WT_N_ITEMS; ++i) k += kWtItems[i].drop == WTD_COMMON, ok &= kWtItems[i].drop != WTD_WEAPON;
    Say("classes: Mythic Silver / Medallion / Sword; Legendary Pickaxe / Ampoule; Rare the 4 weapons; Uncommon 10; Common the other 15; none By Share", ok && k == 15);
    // ---- the shares
    for (i = 0, k = 0; i < WT_N_SUPPLY; ++i) k += (int)kWtDefSupply[i];
    ok = k == 10000 && kWtDefSupply[Key("Drink")] == kWtDefSupply[Key("PistolAmmo")] && kWtDefSupply[Key("RevolverAmmo")] == 240 &&
         kWtDefSupply[Key("Kit")] == 360 && kWtDefSupply[Key("Candle")] == 240;
    for (i = 0; i < WT_N_SUPPLY; ++i)
        if (kWtItems[i].flags & WTF_WEAPON)
            for (k = 0; k < WT_N_SUPPLY; ++k)
                if ((kWtItems[k].flags & WTF_WEAPON) && kWtItems[k].drop == kWtItems[i].drop) ok &= kWtDefSupply[k] == kWtDefSupply[i];
    Say("shares: sum 10000, Drink = Pistol Bullets, Revolver Bullets 240, Kit 360, Candle 240, one share per weapon inside each class", ok);
    // ---- T1' at the defaults: every class mass = its chance; the per-item order on a weak enemy; weapons 4.5 .. 5.5 %; rows 25 %
    DtInit(&t);
    ok = 1;
    for (k = 0; k < DTK_N; ++k) {
        float ch[DTG_N];
        int g;
        for (g = 0; g < DTG_N; ++g) ch[g] = DtChanceF(kDtClassNum[k][g]);
        DtMasses(ch, kWtDefSupply, NULL, m);
        for (g = 0; g < DTG_N; ++g) ok &= fabs(m[g] - ch[g]) < 1e-7;
        ok &= m[DTG_N] == 0.0;
    }
    Say("T1': at the default shares every class's mass is its chance (5 enemy classes x 5 rarities), no By Share band", ok);
    {
        double w = 0.0, sum = DtNominalRaw(&t, 1.0f, 0, kWtDefSupply, 1, p);
        const double c = p[Key("Iron5")], u = p[Key("Bat")], r = p[Key("Axe")], l = p[Key("Pickaxe")], my = p[Key("Medallion")];
        for (i = 0; i < DT_CELLS; ++i) w += (kWtItems[i].flags & WTF_WEAPON) ? p[i] : 0.0;
        printf("   weak: common weapon %.4f %%, uncommon %.4f, rare %.4f, Legendary %.4f, Mythic %.4f; weapons %.3f %% of %.3f %%\n", c * 100, u * 100, r * 100, l * 100,
               my * 100, w * 100, sum * 100);
        Say("weak enemy at x1: common weapon > uncommon weapon > rare weapon > Legendary item > Mythic item; weapons 4.5 .. 5.5 %; 25 % in all",
            c > u && u > r && r > l && l > my && fabs(p[Key("Ampoule")] - l) < 1e-12 && w > 0.045 && w < 0.055 && fabs(sum - 0.25) < 1e-9);
        Say("Saint Medallion: 1 in 6000 weak kills, 1 in 600 named downs at x1", fabs(1.0 / my - 6000.0) < 1.0 &&
            fabs(1.0 / DtNominalRaw(&t, 1.0f, DTR_CYNTHIA, kWtDefSupply, 1, p) * 0 + 1.0 / p[Key("Medallion")] - 600.0) < 0.5);
    }
    ok = 1;
    for (k = 0; k < DT_ROWS; ++k) ok &= kDtRowClass[k] == DTK_NONE || fabs(DtNominalRaw(&t, 1.0f, k, kWtDefSupply, 1, p) - 0.25) < 1e-6;  // (float chances)
    Say("every classed row sums to 25 % at x1 at the defaults", ok);
    // ---- a hand-set share still tilts its class (v3.79's meaning): Kit doubled -> the uncommon class's mass grows by its W / D
    memcpy(s, kWtDefSupply, sizeof s);
    s[Key("Kit")] += 360, s[Key("Drink")] -= 360;
    {
        float ch[DTG_N];
        int g;
        for (g = 0; g < DTG_N; ++g) ch[g] = DtChanceF(kDtClassNum[DTK_WEAK][g]);
        DtMasses(ch, s, NULL, m);
        Say("a hand-set share tilts its class: Kit + 360 bp (from Drink) raises the uncommon mass above 3 % on a weak enemy, the total stays", m[DTG_UNCOMMON] > 0.0301 &&
            fabs(m[0] + m[1] + m[2] + m[3] + m[4] - 0.25) < 1e-6);
    }
    // ---- the retired draw
    Say("v3.64's draw retired: WtLegacySupply never holds (v3.64 / v3.79 / v3.84 lists, ClassTilt 0 / 1)",
        !WtLegacySupply(kWtLSupply, 1) && !WtLegacySupply(kWtOldDefSupply379, 1) && !WtLegacySupply(kWtDefSupply, 1) && !WtLegacySupplyRar(kWtLSupply, 1, NULL));
    // ---- read rule c: v3.79's list (every shipped preset text v3.79 .. v3.83, every pack built from them) reads as the new defaults
    rc = Reparse(kWtOldDefSupply379, v, &info);
    Say("read rule (c): [SupplyWeights] = v3.79's list (as the menu wrote it) reads as v3.84's defaults, flagged, 'the defaults'",
        rc == 0 && info.oldDefault && !memcmp(v, kWtDefSupply, sizeof kWtDefSupply));
    // ---- read rule d: v3.64's list (v3.65 .. v3.78, v3.78's presets)
    rc = Reparse(kWtLSupply, v, &info);
    Say("read rule (d): [SupplyWeights] = v3.64's L_supply reads as v3.84's defaults (its draw is retired)", rc == 0 && info.oldDefault && !memcmp(v, kWtDefSupply, sizeof kWtDefSupply));
    // ---- hand-set lists stay exact
    memcpy(s, kWtOldDefSupply379, sizeof s);
    s[Key("Drink")] += 1, s[Key("Candle")] -= 1;
    rc = Reparse(s, v, &info);
    Say("a hand-set list (v3.79's with 1 bp moved) stays exact, not flagged", rc == 1 && !info.oldDefault && !memcmp(v, s, sizeof kWtDefSupply));
    memcpy(s, kWtLSupply, sizeof s);
    s[Key("Kit")] += 2, s[Key("Drink")] -= 2;
    rc = Reparse(s, v, &info);
    Say("a hand-set list (v3.64's with 2 bp moved) stays exact, not flagged", rc == 1 && !info.oldDefault && !memcmp(v, s, sizeof kWtDefSupply));
    rc = Reparse(kWtDefSupply, v, &info);
    Say("the new defaults written out read back the same, not flagged", rc == 1 && !info.oldDefault && !memcmp(v, kWtDefSupply, sizeof kWtDefSupply));
    {   // the shipped preset texts' percent form ("Drink=12.96 ...") of v3.79's list, keys in another case and order
        static const char sect[] = "kit=1.14\0Drink=12.96\0Ampoule=0.04\0PistolAmmo=12.96\0RevolverAmmo=12.96\0SilverAmmo=0.04\0Candle=0.57\0Medallion=0.04\0Sword=0.04\0"
                                   "SteelPipe=4.17\0Knife=4.17\0Bat=4.17\0WineBottle=4.17\0Spade=4.17\0Axe=4.17\0Pickaxe=4.17\0Chainsaw=4.17\0Driver=0.42\0Wood3=0.42\0"
                                   "Iron3=0.42\0Iron4=0.42\0Iron5=0.42\0Iron6=0.42\0Iron7=0.42\0Iron8=0.42\0Iron9=0.42\0PitchingWedge=0.42\0SandWedge=0.42\0Putter=0.42\0"
                                   "Pistol=4.17\0Revolver=4.17\0StunGun=4.17\0BugSpray=4.17\0Torch=4.17\0ClassTilt=1\0\0";
        rc = WtParse(WT_SUPPLY, sect, (unsigned)sizeof sect - 1, v, &info);
        Say("v3.79's list in the preset texts' percent form (any key case / order, ClassTilt line) reads as v3.84's defaults", rc == 0 && info.oldDefault && !info.unknown &&
            !memcmp(v, kWtDefSupply, sizeof kWtDefSupply));
    }
    // ---- [DropTable]: both old sets read as the new rows; a row of another class or one number off stays (dtmigrate_test pins the rest)
    {
        static const char sT[] = "Hummer=11.45, 0.5, 0.05\0SnifferDog=20.625, 4.167, 0.208\0Walter=14.584, 8.333, 2.083\0Cynthia=23.854, 1.042, 0.104\0Victim01=16.146, 8.333, 0.52\0\0";
        DtParseInfo di;
        DtParseSections(&t, sT, (unsigned)sizeof sT - 1, NULL, 0, &di);
        Say("[DropTable]: v3.82.1's (Hummer) and v3.83's (Walter) own-class rows read as v3.84's; the strong row on the (weak) SnifferDog, the weak row on Cynthia "
            "and one number off stay exact; not dirty",
            DtNumsDefault(&t, 0) && t.num[DtRowFind("SnifferDog", 10)][0] == 20625 && DtNumsDefault(&t, DTR_WALTER) && t.num[DTR_CYNTHIA][0] == 23854 &&
                t.num[DtRowFind("Victim01", 8)][2] == 520 && di.migrated == (1u << 0 | 1u << DTR_WALTER) && !t.dirty);
    }
    // ---- [DropRarity]: sparse, no rule; an explicit line stays
    {
        static const char sR[] = "Pickaxe=Rare\0Kit=Mythic\0\0";
        DtInit(&t);
        DtParseRarity(&t, sR, (unsigned)sizeof sR - 1, NULL);
        Say("[DropRarity]: a missing line is v3.84's default (Medallion Mythic, Bat Uncommon); explicit lines stay (Pickaxe Rare, Kit Mythic)",
            t.rar[Key("Pickaxe")] == WTD_RARE && t.rar[Key("Kit")] == WTD_MYTHIC && t.rar[Key("Medallion")] == WTD_MYTHIC && t.rar[Key("Bat")] == WTD_UNCOMMON);
    }
    printf("rcread: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
