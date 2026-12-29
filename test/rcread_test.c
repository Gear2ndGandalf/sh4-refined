// v3.84 RC: native test of the rarity calibration (Randomizer 14 + 15): the user's classes, the new default shares, the class table, the
// T1' tilt at the defaults, the retired v3.64 draw and the read rules ("everyone still on old defaults": an old shipped default reads as the
// new default, a hand-set value stays, nothing is written). Build and run: test\build_rcread_test.cmd. Model: dtmigrate_test.c.
#define _CRT_SECURE_NO_WARNINGS
#define WT_CONST  // v3.105.0 EILEEN WPN: hersout.h (before weights_sim.h)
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
#include "hersout.h"
int main(void)
{
    const int hersOut = (HersOut(), 1);  // v3.105.0 EILEEN WPN
    static const char *const kM[] = { "SilverAmmo", "Medallion", "Sword" }, *const kL[] = { "Pickaxe", "Ampoule", "Spade", "Revolver", "Axe" },
                             *const kR[] = { "Driver", "Iron3", "Bat", "Wood3", "Iron4", "Iron7", "Iron8", "SandWedge", "PitchingWedge", "Candle" },
                             *const kU[] = { "StunGun", "Iron5", "Putter", "Iron6", "Kit", "Torch", "Iron9", "Pistol", "BugSpray", "Chainsaw", "RevolverAmmo" };
    unsigned s[WT_N_MAX], v[WT_N_MAX];
    WtParseInfo info;
    DtTable t;
    double p[DT_CELLS], m[DTG_N + 1];
    int i, k, ok, rc;

    // ---- the classes (the user's answers, 2026-12-20)
    ok = 1;
    for (i = 0; i < 3; ++i) ok &= kWtItems[Key(kM[i])].drop == WTD_MYTHIC;
    for (i = 0; i < 5; ++i) ok &= kWtItems[Key(kL[i])].drop == WTD_LEGENDARY;
    for (i = 0; i < 10; ++i) ok &= kWtItems[Key(kR[i])].drop == WTD_RARE;
    for (i = 0; i < 11; ++i) ok &= kWtItems[Key(kU[i])].drop == WTD_UNCOMMON;
    for (i = 0, k = 0; i < WT_N_HENRY; ++i) k += kWtItems[i].drop == WTD_COMMON, ok &= kWtItems[i].drop != WTD_WEAPON;
    Say("classes (v3.85 CAL, PLAN_385 answer 9): Mythic 3; Legendary Pickaxe / Ampoule / Spade / Revolver / Axe; Rare 10 (nine weapons + Candle); Uncommon 11; Common the other 5; none By Share", ok && k == 5);
    // ---- the shares
    for (i = 0, k = 0; i < WT_N_SUPPLY; ++i) k += (int)kWtDefSupply[i];
    ok = k == 10000 && kWtDefSupply[Key("Drink")] == 918 && kWtDefSupply[Key("PistolAmmo")] == 918 && kWtDefSupply[Key("RevolverAmmo")] == 679 &&
         kWtDefSupply[Key("Kit")] == 679 && kWtDefSupply[Key("Candle")] == 2349 && kWtDefSupply[Key("Ampoule")] == 2469 && kWtDefSupply[Key("Medallion")] == 496;
    for (i = 0; i < WT_N_HENRY; ++i)
        ok &= !(kWtItems[i].flags & WTF_WEAPON) || kWtDefSupply[i] == 20u;  // every weapon 20 (the supplies are pinned above)
    Say("shares (v3.85 CAL2): sum 10000, every weapon 20; Drink / Pistol Bullets 918, Kit / Revolver Bullets 679, Ampoule 2469, Candle 2349, Silver Bullets / Medallion / Sword 496 (weapons = 5 % of the drops made)", ok);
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
        const double c = p[Key("SteelPipe")], u = p[Key("Iron5")], r = p[Key("Bat")], l = p[Key("Axe")], my = p[Key("Medallion")];
        const double sc = p[Key("Drink")], su = p[Key("Kit")], sr = p[Key("Candle")], sl = p[Key("Ampoule")];
        for (i = 0; i < DT_CELLS; ++i) w += (kWtItems[i].flags & WTF_WEAPON) ? p[i] : 0.0;
        printf("   weak: common weapon %.4f %%, uncommon %.4f, rare %.4f, Legendary %.4f, Mythic supply %.4f; weapons %.3f %% of %.3f %%\n", c * 100, u * 100, r * 100, l * 100,
               my * 100, w * 100, sum * 100);
        // v3.85 CAL: per item the chance falls class by class, weapons and supplies alike; on a weak enemy the weapons are 4.31 % of the 25 %
        Say("weak enemy at x1: common weapon > uncommon > rare > Legendary weapon; supplies Drink > Kit > Candle > Ampoule > Medallion; a supply above 2 x a weapon of its class; 25 % in all",
            c > u && u > r && r > l && sc > su && su > sr && sr > sl && sl > my && sc > 2 * c && su > 2 * u && sr > 2 * r && sl > 2 * l && fabs(sum - 0.25) < 1e-7);  // v3.85 SH: 1e-7 (was 1e-9): the per-item sum adds the five float chances in double (25 % + 5e-9), v3.84 used the float T
        {   // the weapons' part: the user's "about 5 %" = their summed chance per AVERAGE kill (the Item Rarity pie's average: the 20 classed enemies), Pistol and Torch cannot drop
            double wa = 0.0, wm = 0.0;
            int rows = 0, row;
            for (row = 0; row < WT_N_ENEMIES; ++row) {
                if (kDtRowClass[row] == DTK_NONE) continue;
                DtNominalRaw(&t, 1.0f, row, kWtDefSupply, 1, p);
                for (i = 0; i < DT_CELLS; ++i)
                    if (kWtItems[i].flags & WTF_WEAPON) wa += p[i], wm += (kWtItems[i].flags & WTF_NEVER_DROP) ? 0.0 : p[i];
                ++rows;
            }
            wa = wa / rows * 100.0, wm = wm / rows * 100.0;
            printf("   average kill: weapons %.3f %% (menu %.3f %%)\n", wa, wm);
            Say("weapons 5 % of the DROPS MADE on the average kill: 1.407 % of kills nominal, 1.242 % without Pistol and Torch = 5.00 % of the 24.83 % that drop an item (v3.84.1: 7.14 / 6.78 % of kills)", rows == 20 && fabs(wa - 1.4073) < 0.0005 && fabs(wm - 1.2421) < 0.0005 && fabs(wm / 24.8349 - 0.05) < 0.0003);
        }
        DtNominalRaw(&t, 1.0f, 0, kWtDefSupply, 1, p);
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
        Say("[DropRarity]: a missing line is the v3.85 default (Medallion Mythic, Bat Rare, Pistol Uncommon); explicit lines stay (Pickaxe Rare, Kit Mythic)",
            t.rar[Key("Pickaxe")] == WTD_RARE && t.rar[Key("Kit")] == WTD_MYTHIC && t.rar[Key("Medallion")] == WTD_MYTHIC && t.rar[Key("Bat")] == WTD_RARE && t.rar[Key("Pistol")] == WTD_UNCOMMON);
    }
    // ---- v3.85 CAL F3: the v3.84.0 / v3.84.1 defaults read as the new defaults (a pack's settings.ini, an old preset text); every row class tested
    rc = Reparse(kWtOldDefSupply384, v, &info);
    Say("F3: [SupplyWeights] = v3.84.1's default list reads as the new defaults, flagged", rc == 0 && info.oldDefault && !memcmp(v, kWtDefSupply, sizeof kWtDefSupply));
    memcpy(s, kWtOldDefSupply384, sizeof s);
    s[Key("Drink")] += 1, s[Key("Kit")] -= 1;
    rc = Reparse(s, v, &info);
    Say("F3: v3.84.1's list with 1 bp moved is hand-set: stays exact, not flagged", rc == 1 && !info.oldDefault && !memcmp(v, s, sizeof kWtDefSupply));
    {
        static const int kRep[DTK_N] = { 0, 3, 10, 16, 20 };  // Hummer (weak), GumHead (strong), Victim01 (ghost), Cynthia (named), Walter
        int cl, g, ok3 = 1, ok4 = 1, ok5 = 1;
        for (cl = 0; cl < DTK_N; ++cl) {
            static char sec[256];
            const int row = kRep[cl], other = kRep[(cl + 1) % DTK_N];
            DtParseInfo di;
            int n = 0;
            ok3 &= kDtRowClass[row] == cl;
            n += sprintf(sec, "%s=", DtRowKey(row));
            for (g = 0; g < DTG_N; ++g) n += sprintf(sec + n, "%s%u.%03u", g ? ", " : "", kDtOldClassNum384[cl][g] / 1000u, kDtOldClassNum384[cl][g] % 1000u);
            sec[n++] = 0;
            n += sprintf(sec + n, "%s=", DtRowKey(other));  // another class's v3.84 row on this row: hand-set, stays exact
            for (g = 0; g < DTG_N; ++g) n += sprintf(sec + n, "%s%u.%03u", g ? ", " : "", kDtOldClassNum384[cl][g] / 1000u, kDtOldClassNum384[cl][g] % 1000u);
            sec[n++] = 0, sec[n++] = 0;
            DtInit(&t);
            DtParseSections(&t, sec, (unsigned)n, NULL, 0, &di);
            ok4 &= DtNumsDefault(&t, row) && !t.dirty;
            for (g = 0; g < DTG_N; ++g) ok5 &= t.num[other][g] == kDtOldClassNum384[cl][g];
        }
        Say("F3: v3.84.1's default row of each of the five row classes (weak, strong, ghost, named, Walter) reads as the default row; the five rows are kDtOldClassNum384", ok3 && ok4);
        Say("F3: another class's v3.84 row on a row of a different class stays exact (hand-set)", ok5);
        ok = 1;
        for (cl = 0; cl < DTK_N; ++cl)
            for (g = 0; g < DTG_N; ++g) ok &= kDtOldClassNum384[cl][g] == (unsigned)(cl == 0 ? (unsigned[]){ 21250, 3000, 600, 100, 50 }[g] : cl == 1 ? (unsigned[]){ 17575, 6000, 1200, 150, 75 }[g] :
                                                  cl == 2 ? (unsigned[]){ 15025, 8000, 1600, 250, 125 }[g] : cl == 3 ? (unsigned[]){ 10500, 8000, 5000, 1000, 500 }[g] : (unsigned[]){ 11000, 8000, 3500, 1500, 1000 }[g]);
        Say("F3: kDtOldClassNum384 = v3.84.1's rows exactly (the default rows were NOT changed by CAL)", ok);
    }
    printf("rcread: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
