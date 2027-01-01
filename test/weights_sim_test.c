// v3.65 PHASE0 (owner W-R): native test of src\weights_sim.h (test\build_weights_test.cmd): the weight model of
// staging\v365_rando\DESIGN.md section 2 (r3) and every case of its section 10 "weights_sim_test", incl. the r3
// regression cases (R365-P3-001: exact legacy predicates; the Thief Gum Head split). Cross-checks the entries against
// rzmon_sim.h kRmTargets and WtHash4 against rando_sim.h RzHash4.
// v3.68 A368 (staging\v368\STEP01_DESIGN.md section 6): the 0.1 % step's eight tests (TestTap, TestRestore, TestOnOff,
// TestSmallF, TestRep, TestWhole, TestPress, TestIni368 with v3.67.0's reader test\weights_v367_ref.c) and the Codex design
// review's W01 (TestCrossW01); TestEdit in tenths.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../src/weights_sim.h"
#include "../src/rzmon_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static unsigned g_rng = 0x12345678u;
static unsigned Rnd(void)  // xorshift32
{
    g_rng ^= g_rng << 13;
    g_rng ^= g_rng >> 17;
    g_rng ^= g_rng << 5;
    return g_rng;
}
static unsigned Sum(const unsigned *v, int n)
{
    unsigned s = 0;
    int i;
    for (i = 0; i < n; ++i) s += v[i];
    return s;
}
static int Eq(const unsigned *a, const unsigned *b, int n);
static int EqShown(const unsigned *a, const unsigned *b, int n)  // v4.0.0 HUNDRED: the same numbers on the page (a full list of the enemies is kept as written)
{
    unsigned x[64], y[64];
    WtEffective(a, n, WT_ALL(n), x), WtEffective(b, n, WT_ALL(n), y);
    return Eq(x, y, n);
}
static int Eq(const unsigned *a, const unsigned *b, int n) { return !memcmp(a, b, sizeof(unsigned) * (size_t)n); }
static void Dump(const char *what, const unsigned *v, int n)
{
    int i;
    printf("  %s:", what);
    for (i = 0; i < n; ++i) printf(" %u", v[i]);
    printf("\n");
}
// a random store of n entries summing to 10000, about `pz` percent zeros (at least one on)
static void RandStore(unsigned *s, int n, int pz)
{
    unsigned long long w[64];
    int i, any = 0;
    for (i = 0; i < n; ++i) {
        w[i] = (int)(Rnd() % 100u) < pz ? 0 : 1 + Rnd() % 1000u;
        any |= w[i] != 0;
    }
    if (!any) w[Rnd() % (unsigned)n] = 1;
    WtApportion64(WT_TOTAL, w, n, s);
}
// a section buffer from "k=v" lines ('|' separated) for WtParse; returns its length
static unsigned Sect(char *buf, unsigned size, const char *lines)
{
    unsigned o = 0;
    for (; *lines && o + 2 < size; ++lines) buf[o++] = *lines == '|' ? 0 : *lines;
    buf[o++] = 0;
    buf[o] = 0;
    return o;
}

// ---------------------------------------------------------------- the tables
static void TestTables(void)
{
    int i, j, nw = 0, nNever = 0, nSpot = 0, nNoDrop = 0, nLoaded = 0, nHook = 0, nText = 0, nPipe = 0, arg, k;
    unsigned targets = 0, e[WT_N_ENEMIES], q[WT_N_ENEMIES];
    for (i = 0; i < WT_N_ITEMS; ++i) {
        const WtItemEntry *t = &kWtItems[i];
        for (j = 0; j < i; ++j) CHECK(kWtItems[j].item != t->item && strcmp(kWtItems[j].key, t->key), "item %d duplicates %d", i, j);
        if (t->flags & WTF_WEAPON) {
            ++nw;
            CHECK(i < WT_N_HENRY ? RzIsHenryWeapon(t->item) : WtIsHers(t->item) && (t->flags & WTF_EILEEN), "%s 0x%02X is a Henry weapon (v3.105.0: the last five Eileen's)", t->key, t->item);
            CHECK(t->drop < WTD_WEAPON && t->group != WTG_SUPPLIES, "%s weapon group (v3.84 RC: every weapon classed)", t->key);
        } else {
            CHECK(RzIsConsumable(t->item) && t->group == WTG_SUPPLIES && t->drop != WTD_WEAPON, "%s consumable", t->key);
        }
        CHECK(strcmp(RzItemName(t->item), "?") != 0, "%s has a name", t->key);
        nNever += (t->flags & WTF_NEVER_PLACE) != 0, nSpot += (t->flags & WTF_SPOT_ONLY) != 0;
        nNoDrop += (t->flags & WTF_NEVER_DROP) != 0, nLoaded += (t->flags & WTF_DROP_LOADED) != 0;
        nHook += (t->flags & WTF_HOOK_SCRIPT) != 0, nText += (t->flags & WTF_NO_TEXT) != 0, nPipe += (t->flags & WTF_PIPE_GUARD) != 0;
        CHECK(WtItemIndex(t->item) == i, "WtItemIndex(%02X)", t->item);
    }
    // v3.67 WP367: spot-only 4 -> 0, never drops 7 -> 2, drops-where-loaded 3 -> 4 (+ the Spade); + hook 5, no text 2, pipe 1
    CHECK(nw == 30 && nNever == 6 && nSpot == 0 && nNoDrop == 2 && nLoaded == 9 && nHook == 5 && nText == 2 && nPipe == 1,
          "weapons %d never %d spot %d nodrop %d loaded %d hook %d no text %d pipe %d", nw, nNever, nSpot, nNoDrop, nLoaded, nHook,
          nText, nPipe);
    {
        static const unsigned char kNever[6] = { 0x10, 0x12, 0x13, 0x32, 0x2F, 0x34 };    // DESIGN 0 (fits.py)
        static const unsigned char kNoDrop[2] = { 0x10, 0x34 };                           // v3.67 WP367 (was KB 10594's 7)
        static const unsigned char kLoaded[4] = { 0x12, 0x13, 0x32, 0x2F };               // v3.67 WP367: + the Spade
        static const unsigned char kHook[5] = { 0x11, 0x2F, 0x30, 0x31, 0x35 };           // v3.67 WP367: pickscript.inc's
        for (k = 0; k < 6; ++k) CHECK(kWtItems[WtItemIndex(kNever[k])].flags & WTF_NEVER_PLACE, "never %02X", kNever[k]);
        for (k = 0; k < 2; ++k) CHECK((kWtItems[WtItemIndex(kNoDrop[k])].flags & (WTF_NEVER_DROP | WTF_NO_TEXT)) == (WTF_NEVER_DROP | WTF_NO_TEXT), "nodrop + no text %02X", kNoDrop[k]);
        for (k = 0; k < 4; ++k) CHECK(kWtItems[WtItemIndex(kLoaded[k])].flags & WTF_DROP_LOADED, "loaded %02X", kLoaded[k]);
        for (k = 0; k < 5; ++k) {
            const unsigned f = kWtItems[WtItemIndex(kHook[k])].flags;
            CHECK((f & WTF_HOOK_SCRIPT) && !(f & (WTF_NEVER_DROP | WTF_SPOT_ONLY)) && ((f & WTF_NEVER_PLACE) != 0) == (kHook[k] == 0x2F),
                  "v3.67 %02X: the hook's script, drops, placeable (the Spade: never placed until probe P3)", kHook[k]);
        }
        CHECK(kWtItems[WtItemIndex(0x12)].flags & WTF_PIPE_GUARD, "v3.67: the Steel Pipe carries the 0x5EB guard");
        CHECK(WtItemIndex(0x16) < 0 && WtItemIndex(0x2E) < 0 && WtItemIndex(0x06) < 0, "broken clubs / bottle, item 6 out");
    }
    // Enemy Types: 21 entries, 21 distinct targets 0..20; v3.64's bits as kRmTargets (W-C appends 15..20 in this order)
    for (i = 0; i < WT_N_ENEMIES; ++i) {
        const WtEnemyEntry *t = &kWtEnemies[i];
        CHECK(t->target < 21 && !(targets >> t->target & 1u), "%s target %u distinct", t->key, t->target);
        targets |= 1u << t->target;
        if (t->target < (unsigned)RM_TARGET_N)
            CHECK(kRmTargets[t->target].type == t->type && kRmTargets[t->target].variant == t->variant, "%s = kRmTargets[%u]", t->key,
                  t->target);
        CHECK((t->target < 15) == (i != WT_ENTRY_WHEELCHAIR && i < 16), "%s: a v3.64 target iff not new", t->key);
    }
    CHECK(targets == 0x1FFFFFu, "targets %X", targets);
    CHECK(kWtEnemies[WT_ENTRY_GUMHEAD].target == 2 && kWtEnemies[WT_ENTRY_GUMHEAD2].target == 3 &&
          (1u << 2 | 1u << 3) == (unsigned)RM_GUM_TARGETS, "GumHead -> bit 2, GumHead2 -> bit 3 (RM_GUM_TARGETS)");
    CHECK(kWtEnemies[WT_ENTRY_WHEELCHAIR].target == 15 && !strcmp(kWtEnemies[WT_ENTRY_WHEELCHAIR].key, "Wheelchair"), "Wheelchair 15");
    for (i = 0; i < WT_N_ENEMIES; ++i) e[i] = 100u + (unsigned)i;
    WtEnemyQ(e, q);
    for (i = 0; i < WT_N_ENEMIES; ++i) CHECK(q[kWtEnemies[i].target] == e[i], "WtEnemyQ one-to-one %d", i);
    CHECK(Sum(q, WT_N_ENEMIES) == Sum(e, WT_N_ENEMIES), "q keeps the sum");
    CHECK(WtEnemyMaskOfTargets(WT_ENEMY_TARGETS_V364) == (WT_ALL(16) & ~WT_BIT(WT_ENTRY_WHEELCHAIR)), "v3.64 targets = 15 entries");
    for (k = 0; k < 200; ++k) {
        const unsigned t = Rnd() & 0x1FFFFFu;
        CHECK(WtEnemyTargetsOfMask(WtEnemyMaskOfTargets(t)) == t, "targets round trip %X", t);
    }
    // row args 0..88
    for (arg = 0; arg < WT_ARG_N; ++arg) {
        const int l = WtArgList(arg, &i);
        CHECK(l >= 0 && i >= 0 && i < WtListN(l) && WtArgOf(l, i) == arg, "arg %d", arg);
    }
    CHECK(WtArgList(-1, &i) < 0 && WtArgList(WT_ARG_N, &i) < 0 && WtArgOf(WT_ENEMIES, 21) < 0, "args out of range");
    CHECK(WT_ARG_N == WT_N_ITEMS + WT_N_ENEMIES + WT_N_SUPPLY && WT_ARG_SUPPLY0 == 55, "89 weight rows");
    CHECK(!strcmp(WtKey(WT_SUPPLY, 0), "Drink") && !strcmp(WtKey(WT_ENEMIES, 6), "GumHead2") && !WtKey(WT_LISTS, 0), "keys");
}

// ---------------------------------------------------------------- the vectors
static void TestVectors(void)
{
    // Items: v3.64 Random's per-slot mix in 16302nds (DESIGN 2: plain spot weapon 6 / 143, 91 / 28 / 18 of 137)
    static const unsigned kRItems[WT_N_ITEMS] = { 3458, 513, 2128, 3458, 3458, 513, 1064, 513, 513, 0, 0, 36, 36, 0, 36, 36, 36,
                                                  36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 36, 0, 36, 0, 36, 0 };
    // Supply: the weak class (drops.inc kDropClassNormal 0.1145 / 0.005 / 0.0005) in 14400ths
    static const unsigned kRSupply[WT_N_SUPPLY] = { 4580, 15, 400, 4580, 4580, 15, 200, 15, 15 };
    unsigned v[WT_N_MAX], ones[WT_N_ENEMIES], mon[WT_N_ENEMIES], g;
    int i, k;
    CHECK(Sum(kRItems, WT_N_ITEMS) == 16302u, "items ratios sum");
    WtApportion(WT_TOTAL, kRItems, WT_N_ITEMS, v);
    CHECK(Eq(v, kWtLItems, WT_N_ITEMS), "L_items = WtApportion(v3.64 Random)");
    WtApportion(WT_TOTAL, kRSupply, WT_N_SUPPLY, v);
    CHECK(Eq(v, kWtLSupply, WT_N_SUPPLY), "L_supply = WtApportion(weak class)");
    CHECK(Sum(kWtLItems, 34) == 10000u && Sum(kWtLSupply, 34) == 10000u && Sum(kWtLEnemy, 21) == 10000u &&
          Sum(kWtDefEnemies, 21) == 10000u, "vectors sum 10000");
    for (i = 0; i < WT_N_HENRY; ++i) {
        const int place = !(kWtItems[i].flags & WTF_NEVER_PLACE);
        if (kWtItems[i].flags & WTF_WEAPON) CHECK(kWtLItems[i] == (place ? 22u : 0u), "L_items weapon %s", kWtItems[i].key);
        CHECK(!(kWtItems[i].flags & WTF_WEAPON) || !kWtLSupply[i], "L_supply weapon %s 0", kWtItems[i].key);
    }
    {   // v3.84 RC: the default shares' class sums (the T1' tilt reference) and the supplies' classes
        static const unsigned kSum[WTD_N] = { 1896, 1538, 2529, 2549, 1488, 0 };  // v3.85 CAL2: the new classes' default share sums (D_def; weapons 20 bp = 5 % of the drops made)
        for (i = 0; i < WTD_N; ++i) {
            for (k = 0, g = 0; k < 34; ++k) g += (kWtItems[k].drop == i) * kWtDefSupply[k];
            CHECK(g == kSum[i], "class %d default sum %u (want %u)", i, g, kSum[i]);
        }
    }
    CHECK((WtMaskDropGroup(WTD_COMMON) & 0x1FF) == (WT_BIT(0) | WT_BIT(3)) && (WtMaskDropGroup(WTD_UNCOMMON) & 0x1FF) == (WT_BIT(2) | WT_BIT(4)) &&
          (WtMaskDropGroup(WTD_RARE) & 0x1FF) == WT_BIT(6) && (WtMaskDropGroup(WTD_LEGENDARY) & 0x1FF) == WT_BIT(1) &&
          (WtMaskDropGroup(WTD_MYTHIC) & 0x1FF) == (WT_BIT(5) | WT_BIT(7) | WT_BIT(8)) && !WtMaskDropGroup(WTD_WEAPON), "drop groups as drops.inc (v3.85 CAL: Candle is Rare)");
    // L_enemy: ratio 1 on the 15 v3.64 targets in kWtEnemies order
    for (i = 0; i < WT_N_ENEMIES; ++i) ones[i] = kWtEnemies[i].target < 15 ? 1u : 0u;
    WtApportion(WT_TOTAL, ones, WT_N_ENEMIES, v);
    CHECK(Eq(v, kWtLEnemy, WT_N_ENEMIES), "L_enemy = WtApportion(1 x 15)");
    for (i = 0, k = 0; i < WT_N_ENEMIES; ++i) k += kWtLEnemy[i] == 667;
    CHECK(k == 10 && kWtLEnemy[9] == 667 && kWtLEnemy[10] == 667 && kWtLEnemy[11] == 666 && kWtLEnemy[15] == 666, "ten 667, five 666");
    // defaults: Monsters 6000 (Wheelchair 120, the nine WtApportion(5880, 1 x 9)), victims 600, story 80
    for (i = 0; i < WT_N_ENEMIES; ++i) mon[i] = kWtEnemies[i].group == WTEG_MONSTERS && i != WT_ENTRY_WHEELCHAIR;
    WtApportion(5880, mon, WT_N_ENEMIES, v);
    for (i = 0; i < WT_N_ENEMIES; ++i) {
        const unsigned want = kWtEnemies[i].group == WTEG_VICTIMS ? 600u : kWtEnemies[i].group == WTEG_STORY ? 80u :
                              i == WT_ENTRY_WHEELCHAIR ? 120u : v[i];
        CHECK(kWtBaseEnemies[i] == want, "base %s %u (want %u)", kWtEnemies[i].key, kWtBaseEnemies[i], want);
    }
    for (i = 0, g = 0; i < WT_N_ENEMIES; ++i) g += kWtEnemies[i].group == WTEG_MONSTERS ? kWtBaseEnemies[i] : 0;
    CHECK(g == 6000u, "monsters 6000");
    CHECK(WtDefaults(WT_ITEMS) == kWtDefItems && WtDefaults(WT_SUPPLY) == kWtDefSupply && WtDefaults(WT_ENEMIES) == kWtDefEnemies &&
          !WtDefaults(WT_LISTS), "WtDefaults");
    CHECK(WtBase(WT_ITEMS) == kWtBaseItems && WtBase(WT_SUPPLY) == kWtDefSupply && WtBase(WT_ENEMIES) == kWtBaseEnemies && !WtBase(WT_LISTS) && Sum(kWtDefItems, 34) == 10000u && Sum(kWtBaseItems, 34) == 10000u,
          "WtBase: what a missing line of a section means (v3.119.0)");
    {   // v3.79 R7: the new weapon defaults. Item Types: 13 non-club weapons 100, 12 clubs 25 (weapons 1600); Supply: 417 / 42 (weapons 5925); both 10000
        unsigned tot[2] = { 0, 0 }, wp[2] = { 0, 0 };
        int j;
        for (i = 0; i < WT_N_HENRY; ++i) {
            const int club = (kWtItems[i].flags & WTF_BREAKABLE) != 0, weapon = (kWtItems[i].flags & WTF_WEAPON) != 0;
            tot[0] += kWtBaseItems[i], tot[1] += kWtDefSupply[i];
            if (weapon) wp[0] += kWtBaseItems[i], wp[1] += kWtDefSupply[i];
            static const unsigned kWpn[WTD_N] = { 20, 20, 20, 20, 0, 0 };  // v3.85 CAL2: every weapon 20 bp (weapons = 5 % of the drops made; a supply 496..2469 bp)
            CHECK(!weapon || (kWtBaseItems[i] == (club ? 25u : 100u) && kWtItems[i].drop < WTD_MYTHIC && kWtDefSupply[i] == kWpn[kWtItems[i].drop] &&
                              kWtOldDefSupply379[i] == (club ? 42u : 417u)), "weapon default %s", kWtItems[i].key);
        }
        CHECK(tot[0] == 10000u && tot[1] == 10000u && wp[0] == 1600u && wp[1] == 500u, "default lists: sums %u %u, weapons %u %u", tot[0], tot[1], wp[0], wp[1]);
        {   // the nine other entries are L_items' / L_supply's own, WtApportion'd to what the weapons leave (v3.84 RC: v3.79's supply list = the old default)
            unsigned a[9], b[9];
            static const unsigned kSup[9] = { 918, 2469, 679, 918, 679, 496, 2349, 496, 496 };  // v3.85 CAL2
            WtApportion(8400u, kWtLItems, 9, a), WtApportion(4075u, kWtLSupply, 9, b);
            for (j = 0; j < 9; ++j) CHECK(a[j] == kWtBaseItems[j] && b[j] == kWtOldDefSupply379[j] && kWtDefSupply[j] == kSup[j], "non-weapon default %d", j);
            for (j = 9, a[0] = 0; j < 34; ++j) a[0] += kWtOldDefSupply379[j];
            CHECK(a[0] == 5925u, "v3.79's weapons 5925");
        }
        {   // v3.85 CAL F3: v3.84.1's default list is kept as an old default and reads as the new one; the new list is not an old default
            static const unsigned k384[WT_N_SUPPLY] = { 3534, 20, 360, 3534, 240, 10, 240, 10, 10, 94, 94, 80, 94, 60, 60, 20, 80, 80, 80, 80, 80, 94, 94, 94, 94, 94, 94, 94, 94, 94, 60, 60, 80, 94 };
            CHECK(Eq(kWtOldDefSupply384, k384, WT_N_HENRY) && Sum(kWtOldDefSupply384, 34) == 10000u, "v3.84.1 default shares kept (kWtOldDefSupply384)");
            CHECK(WtSupplyIsOldDefault(k384) && WtSupplyIsOldDefault(kWtOldDefSupply379) && !WtSupplyIsOldDefault(kWtDefSupply), "old-default read rule: v3.84's and v3.79's, not the new one");
        }
        CHECK(!WtLegacyItems(kWtDefItems, WT_RZI_ALL, 0, 0) && WtLegacyItems(kWtLItems, WT_RZI_ALL, 0, 0), "legacy placement draw: only the v3.64 list");
        CHECK(!WtLegacySupply(kWtDefSupply, 1) && !WtLegacySupply(kWtLSupply, 1) && !WtLegacySupply(kWtOldDefSupply379, 1), "legacy drops: retired (v3.84 RC)");
    }
}

// ---------------------------------------------------------------- shown values (Q7) with and without the Wheelchair
static void TestShown(void)
{
    static const unsigned kShownAll[21] = { 66, 66, 66, 65, 65, 65, 65, 65, 12, 65, 60, 60, 60, 60, 60, 60, 8, 8, 8, 8, 8 };
    static const unsigned kEffNoWh[21] = { 662, 662, 662, 661, 661, 661, 661, 661, 0, 661, 608, 607, 607, 607, 607, 607, 81, 81, 81, 81, 81 };
    static const unsigned kShownNoWh[21] = { 66, 66, 66, 66, 66, 66, 66, 66, 0, 66, 61, 61, 61, 61, 61, 61, 8, 8, 8, 8, 8 };
    unsigned e[WT_N_MAX], t[WT_N_MAX], s[WT_N_MAX];
    char b[16];
    int k, n;
    n = WtEffective(kWtBaseEnemies, 21, WT_ALL(21), e);
    CHECK(n == 21 && Eq(e, kWtBaseEnemies, 21), "all eligible: e = s");
    WtShownTenths(e, 21, t);
    CHECK(Eq(t, kShownAll, 21) && Sum(t, 21) == 1000u, "shown, all eligible");
    if (!Eq(t, kShownAll, 21)) Dump("shown", t, 21);
    n = WtEffective(kWtBaseEnemies, 21, WT_ALL(21) & ~WT_BIT(WT_ENTRY_WHEELCHAIR), e);
    CHECK(n == 20 && Eq(e, kEffNoWh, 21), "effective without the Wheelchair");
    if (!Eq(e, kEffNoWh, 21)) Dump("eff", e, 21);
    WtShownTenths(e, 21, t);
    CHECK(Eq(t, kShownNoWh, 21) && Sum(t, 21) == 1000u, "shown without the Wheelchair");
    if (!Eq(t, kShownNoWh, 21)) Dump("shown", t, 21);
    // random: sums 10000 / 1000, every on entry of E shown >= 0.1 %, nothing outside E
    for (k = 0; k < 20000; ++k) {
        const int list = (int)(Rnd() % 3u), nn = WtListN(list);
        WtMask E = (((WtMask)Rnd() << 32) | Rnd()) & WT_ALL(nn);
        int i, ok = 1, any = 0;
        RandStore(s, nn, (int)(Rnd() % 90u));
        if (!E) E = WT_BIT(Rnd() % (unsigned)nn);
        n = WtEffective(s, nn, E, e);
        WtShownTenths(e, nn, t);
        for (i = 0; i < nn; ++i) {
            const int in = (E >> i & 1u) != 0;
            any |= in && s[i];
            if (!in && (e[i] || t[i])) ok = 0;
            if (in && s[i] && (e[i] < s[i] || !t[i])) ok = 0;
            if (in && !s[i] && e[i]) ok = 0;
        }
        CHECK(ok && (any ? Sum(e, nn) == 10000u && Sum(t, nn) == 1000u : !n && !Sum(e, nn)), "random shown %d", k);
        if (!ok) break;
    }
    // proportional: e[i] within 1 bp of 10000 s[i] / F
    for (k = 0; k < 5000; ++k) {
        WtMask E = (((WtMask)Rnd() << 32) | Rnd()) & WT_ALL(34);
        unsigned F = 0;
        int i, ok = 1;
        RandStore(s, 34, 30);
        for (i = 0; i < 34; ++i) F += (E >> i & 1u) ? s[i] : 0;
        if (!F) continue;
        WtEffective(s, 34, E, e);
        for (i = 0; i < 34; ++i) {
            const double x = (E >> i & 1u) ? 10000.0 * s[i] / F : 0.0;
            if (fabs(e[i] - x) >= 1.0) ok = 0;
        }
        CHECK(ok, "exclusion proportional %d", k);
        if (!ok) break;
    }
    WtFormatShown(212, b, sizeof b);
    CHECK(!strcmp(b, "21.2 %"), "21.2 %% (%s)", b);
    WtFormatShown(0, b, sizeof b);
    CHECK(!strcmp(b, "0 %"), "0 %%");
    WtFormatShown(-1, b, sizeof b);
    CHECK(!strcmp(b, "0 %"), "grey 0 %%");
    WtFormatShown(1000, b, sizeof b);
    CHECK(!strcmp(b, "100.0 %"), "100.0 %%");
    WtFormatShown(5, b, sizeof b);
    CHECK(!strcmp(b, "0.5 %"), "0.5 %%");
    // an on entry too small for a tenth still shows 0.1 %
    {
        unsigned tiny[3] = { 9996, 2, 2 };
        WtShownTenths(tiny, 3, t);
        CHECK(t[0] == 998 && t[1] == 1 && t[2] == 1, "tiny on entries shown 0.1 %% (%u %u %u)", t[0], t[1], t[2]);
    }
}

// ---------------------------------------------------------------- apportion
static void TestApportion(void)
{
    unsigned w[64], o[64];
    int k;
    {
        const unsigned a[3] = { 1, 1, 1 };
        WtApportion(10, a, 3, o);
        CHECK(o[0] == 4 && o[1] == 3 && o[2] == 3, "ties to the lower index");
    }
    {
        const unsigned z[4] = { 0, 0, 0, 0 };
        CHECK(!WtApportion(10000, z, 4, o) && !Sum(o, 4), "all zero");
    }
    for (k = 0; k < 20000; ++k) {
        const int n = 1 + (int)(Rnd() % 34u);
        const unsigned total = 1 + Rnd() % 20000u;
        unsigned long long S = 0;
        int i, ok = 1;
        for (i = 0; i < n; ++i) S += w[i] = Rnd() % 4u ? Rnd() % 100000u : 0;
        if (!S) continue;
        WtApportion(total, w, n, o);
        for (i = 0; i < n; ++i) {
            const unsigned long long fl = (unsigned long long)total * w[i] / S;
            if (o[i] != fl && o[i] != fl + 1) ok = 0;
            if (!w[i] && o[i]) ok = 0;
        }
        CHECK(ok && Sum(o, n) == total, "Hamilton %d", k);
        if (!ok) break;
    }
}

// ---------------------------------------------------------------- the edit (v3.68 A368: tenths of a percent)
// the shown tenths of entry i for the store s under E
static unsigned ShownOf(const unsigned *s, int n, WtMask E, int i)
{
    unsigned e[64], t[64];
    WtEffective(s, n, E, e);
    WtShownTenths(e, n, t);
    return t[i];
}
static unsigned EffOf(const unsigned *s, int n, WtMask E, int i)
{
    unsigned e[64];
    WtEffective(s, n, E, e);
    return e[i];
}
static unsigned FOf(const unsigned *s, int n, WtMask E)
{
    unsigned F = 0;
    int j;
    for (j = 0; j < n; ++j) F += (E >> j & 1u) ? s[j] : 0;
    return F;
}
static int Bits(WtMask m)
{
    int c = 0;
    for (; m; m &= m - 1) ++c;
    return c;
}
static WtMask RandMask(int n) { return (((WtMask)Rnd() << 32) | Rnd()) & WT_ALL(n); }
// a random store and an E holding i with F >= fMin (E all when `all`); 0 = none found
static int RandCase(int *list, int *n, int *i, unsigned *s, WtMask *E, int all, unsigned fMin)
{
    int tries;
    for (tries = 0; tries < 200; ++tries) {
        *list = (int)(Rnd() % 3u), *n = WtListN(*list), *i = (int)(Rnd() % (unsigned)*n);
        RandStore(s, *n, (int)(Rnd() % 70u));
        *E = all ? WT_ALL(*n) : RandMask(*n) | WT_BIT(*i);
        if (FOf(s, *n, *E) >= fMin) return 1;
    }
    return 0;
}

static void TestEdit(void)
{
    unsigned s[64], ref[64], before[64], e[64], t[64];
    int k, rc;
    // v3.68 A368: one press = the next whole tenth (E full: F = 10000). The Hummer's 654 bp shows 6.6 (Hamilton): 660 would
    // show 6.6 too, so the step grows to 670 (6.7); the design's "664" was the reference-anchored grid it replaced
    memcpy(s, kWtBaseEnemies, sizeof kWtBaseEnemies);
    memcpy(ref, s, sizeof kWtBaseEnemies);
    CHECK(ShownOf(s, 21, WT_ALL(21), 0) == 66, "the Hummer's default shows 6.6 %%");
    rc = WtEditStep(s, ref, 21, 0, +1, WT_ALL(21));
    CHECK(rc == WTE_MOVED && s[0] == 670 && Sum(s, 21) == 10000u && ShownOf(s, 21, WT_ALL(21), 0) == 67 && g_wtEditLast.grow == 2,
          "Hummer +1 tenth: 670, shown 6.7 (%d %u grow %u)", rc, s[0], g_wtEditLast.grow);
    rc = WtEditStep(s, ref, 21, 0, -1, WT_ALL(21));
    CHECK(rc == WTE_MOVED && Eq(s, kWtBaseEnemies, 21) && g_wtEditLast.restored, "and back: the reference exactly");
    // refusals
    CHECK(WtEditStep(s, ref, 21, 8, +1, WT_ALL(21) & ~WT_BIT(8)) == WTE_GREY && Eq(s, kWtBaseEnemies, 21), "grey row: refused");
    {
        unsigned one[21] = { 0 };
        one[3] = 10000;
        memcpy(ref, one, sizeof one);
        CHECK(WtEditStep(one, ref, 21, 3, -1, WT_ALL(21)) == WTE_LAST, "the last on entry: One stays on");
        CHECK(WtEditStep(one, ref, 21, 3, +1, WT_ALL(21)) == WTE_CLAMP, "100 %%: Right clamps");
        CHECK(WtEditStep(one, ref, 21, 4, -1, WT_ALL(21)) == WTE_CLAMP, "0: Left clamps");
        rc = WtEditStep(one, ref, 21, 4, +1, WT_ALL(21));
        WtEffective(one, 21, WT_ALL(21), e);
        WtShownTenths(e, 21, t);
        CHECK(rc == WTE_MOVED && one[4] == 10 && one[3] == 9990 && t[4] == 1, "v3.68: from 0 Right turns it on at 0.1 %% (%u)", one[4]);
        // with E holding only entry 3 (another on entry outside E): still the last of E
        one[3] = 9000, one[7] = 1000, one[4] = 0;
        memcpy(ref, one, sizeof one);
        CHECK(WtEditStep(one, ref, 21, 3, -1, WT_BIT(3) | WT_BIT(4)) == WTE_LAST, "last of E");
        CHECK(WtEditStep(one, ref, 21, 3, -1, WT_BIT(3) | WT_BIT(7)) == WTE_MOVED, "not last when another on entry is in E");
        CHECK(WtEditStep(s, ref, 21, -1, 1, WT_ALL(21)) == WTE_BAD && WtEditStep(s, ref, 21, 0, 0, WT_ALL(21)) == WTE_BAD, "bad args");
    }
    // the clamp: others keep >= 1 bp each (the stored change at the clamp counts as a move: v3.65's rule)
    {
        unsigned v[5] = { 9990, 3, 3, 4, 0 };
        memcpy(ref, v, sizeof v);
        CHECK(WtEditStep(v, ref, 5, 0, +1, WT_ALL(5)) == WTE_MOVED && v[0] == 9997 && v[1] == 1 && v[2] == 1 && v[3] == 1 && !v[4],
              "Right to the clamp: 9997 / 1 / 1 / 1 / 0 (%u %u %u %u %u)", v[0], v[1], v[2], v[3], v[4]);
        CHECK(WtEditStep(v, ref, 5, 0, +1, WT_ALL(5)) == WTE_CLAMP && g_wtEditLast.edge, "then clamped");
        CHECK(WtEditStep(v, ref, 5, 0, -1, WT_ALL(5)) == WTE_MOVED && Eq(v, ref, 5), "and one step back restores the reference");
    }
    // a small F: the step grows until the shown value moves
    {
        unsigned v[6] = { 4995, 3, 2, 5000, 0, 0 };
        const WtMask E = WT_BIT(1) | WT_BIT(2);
        memcpy(ref, v, sizeof v);
        rc = WtEditStep(v, ref, 6, 1, +1, E);
        CHECK(rc == WTE_MOVED && v[1] == 4 && v[2] == 1 && v[0] == 4995 && v[3] == 5000, "small F grows (%u %u, grow %u)", v[1], v[2],
              g_wtEditLast.grow);
    }
    // 100 000 random edits of 1 / 5 / 10 / 50 tenths: sums, outside E untouched, zeros stay zero and on stays on for the
    // others, the shown value never against the press
    for (k = 0; k < 100000; ++k) {
        static const int kSz[4] = { 1, 5, 10, 50 };
        const int list = (int)(Rnd() % 3u), n = WtListN(list), i = (int)(Rnd() % (unsigned)n);
        const int pts = (Rnd() & 1u ? 1 : -1) * kSz[Rnd() % 4u];
        WtMask E = RandMask(n);
        unsigned sh0;
        int j, ok = 1;
        if (Rnd() % 3u == 0) E = WT_ALL(n);
        RandStore(s, n, (int)(Rnd() % 80u));
        memcpy(ref, s, sizeof(unsigned) * (size_t)n);
        if (Rnd() & 1u) {  // a reference some steps old
            int h;
            for (h = (int)(Rnd() % 6u); h > 0; --h) WtEditStep(s, ref, n, i, pts, E);
        }
        memcpy(before, s, sizeof(unsigned) * (size_t)n);
        sh0 = (E >> i & 1u) ? ShownOf(s, n, E, i) : 0;
        rc = WtEditStep(s, ref, n, i, pts, E);
        for (j = 0; j < n; ++j) {
            if (!(E >> j & 1u) && s[j] != before[j]) ok = 0;
            if (j != i && !before[j] && s[j]) ok = 0;
            if (j != i && before[j] && !s[j]) ok = 0;
        }
        if (rc != WTE_MOVED && !Eq(s, before, n)) ok = 0;
        if (!(E >> i & 1u) && rc != WTE_GREY) ok = 0;
        if (rc == WTE_MOVED && ((int)ShownOf(s, n, E, i) - (int)sh0) * (pts > 0 ? 1 : -1) < 0) ok = 0;
        if (g_wtEditLast.grow > WT_EDIT_GROW_MAX) ok = 0;
        CHECK(ok && Sum(s, n) == 10000u && rc >= WTE_MOVED && rc <= WTE_CLAMP, "random edit %d (list %d, i %d, rc %d)", k, list, i, rc);
        if (!ok) break;
    }
}

// v3.68 test 1 (STEP01_DESIGN.md section 6): tap exactness. 100 000 one-tenth presses (3 lists, E all and random with
// F >= 1000 bp, runs of presses from a fresh reference): every WTE_MOVED moves the shown value by exactly +-1 tenth in
// >= 99.8 % (all of them when E is all), never against the press, never 0 (a stored change at the clamp, v3.65's rule, is
// counted apart and must show no wrong-way move)
static void TestTap(void)
{
    unsigned s[64], ref[64];
    long moved[2] = { 0, 0 }, exact[2] = { 0, 0 }, jump[2] = { 0, 0 }, wrong[2] = { 0, 0 }, zero[2] = { 0, 0 }, edge0 = 0, restores = 0;
    long edits = 0;
    while (edits < 100000) {
        int list, n, i, h, presses, all = (int)(Rnd() & 1u), dir = Rnd() & 1u ? 1 : -1;
        WtMask E;
        if (!RandCase(&list, &n, &i, s, &E, all, 1000u)) continue;
        memcpy(ref, s, sizeof(unsigned) * (size_t)n);
        presses = 1 + (int)(Rnd() % 16u);
        for (h = 0; h < presses && edits < 100000; ++h, ++edits) {
            const unsigned sh0 = ShownOf(s, n, E, i);
            int rc, d;
            if (Rnd() % 4u == 0) dir = -dir;
            rc = WtEditStep(s, ref, n, i, dir, E);
            if (rc != WTE_MOVED) continue;
            d = ((int)ShownOf(s, n, E, i) - (int)sh0) * dir;
            restores += g_wtEditLast.restored;
            if (!d && g_wtEditLast.edge) {
                ++edge0;
                continue;
            }
            ++moved[all];
            if (d == 1) ++exact[all];
            else if (d > 1) {
                ++jump[all];
                if (all && jump[all] <= 8) {
                    unsigned e1[64], t1[64];
                    WtEffective(s, n, E, e1), WtShownTenths(e1, n, t1);
                    printf("  tap jump (E all): list %d i %d dir %d %u -> %u (s %u, restored %d, grow %u)\n", list, i, dir, sh0,
                           t1[i], s[i], g_wtEditLast.restored, g_wtEditLast.grow);
                    Dump("ref", ref, n), Dump("s", s, n), Dump("shown", t1, n);
                }
            }
            else if (d < 0) ++wrong[all];
            else ++zero[all];
        }
    }
    printf("  tap: E all %ld moves, %ld exact, %ld jumps; E random %ld moves, %ld exact (%.3f %%), %ld jumps; %ld clamp moves "
           "with the shown value kept, %ld reference restores\n", moved[1], exact[1], jump[1], moved[0], exact[0],
           moved[0] ? 100.0 * exact[0] / moved[0] : 0.0, jump[0], edge0, restores);
    CHECK(moved[1] > 20000 && moved[0] > 20000, "tap: enough moves (%ld / %ld)", moved[1], moved[0]);
    CHECK(exact[1] == moved[1], "tap, E all: every move exactly 0.1 (%ld of %ld)", exact[1], moved[1]);
    CHECK(exact[0] * 1000 >= moved[0] * 998, "tap, E random (F >= 10 %%): >= 99.8 %% exactly 0.1 (%ld of %ld)", exact[0], moved[0]);
    CHECK(!wrong[0] && !wrong[1] && !zero[0] && !zero[1], "tap: never against the press (%ld %ld), never 0 (%ld %ld)", wrong[0],
          wrong[1], zero[0], zero[1]);
}

// v3.68 test 2 (restated restore property, STEP01_DESIGN.md section 3 / 7): up u presses (0.1, 1 or 5 %), then down 0.1 %
// presses until the shown value equals the reference's shown value: s == ref exactly. Both directions, E all / random (any
// F), 20 000 runs. Must hold in every case.
static void TestRestore(void)
{
    unsigned s[64], ref[64];
    int k, bad = 0, ran = 0;
    for (k = 0; k < 20000; ++k) {
        static const int kSz[6] = { 1, 1, 1, 1, 10, 50 };
        int list, n, i, h, rc, dir = Rnd() & 1u ? 1 : -1, moved = 0, back = 0, ok = 1;
        const int u = 1 + (int)(Rnd() % 8u);
        unsigned shRef;
        WtMask E;
        if (!RandCase(&list, &n, &i, s, &E, Rnd() % 3u != 0, 1u)) continue;
        ++ran;
        memcpy(ref, s, sizeof(unsigned) * (size_t)n);
        shRef = ShownOf(ref, n, E, i);
        for (h = 0; h < u; ++h) {
            rc = WtEditStep(s, ref, n, i, dir * kSz[Rnd() % 6u], E);
            if (rc == WTE_MOVED) moved = 1;
            else break;  // (a clamp, the last one on: the hold stops)
        }
        if (!moved) {
            CHECK(Eq(s, ref, n), "restore %d: nothing moved, nothing changed", k);
            continue;
        }
        do {
            rc = WtEditStep(s, ref, n, i, -dir, E);
            if (rc != WTE_MOVED) ok = 0;
        } while (ok && ShownOf(s, n, E, i) != shRef && ++back < 2000);
        if (!ok || !Eq(s, ref, n)) {
            if (++bad <= 5) {
                printf("  restore %d: list %d i %d dir %d rc %d back %d F %u\n", k, list, i, dir, rc, back, FOf(ref, n, E));
                Dump("ref", ref, n), Dump("s", s, n);
            }
        }
    }
    CHECK(!bad && ran > 19000, "restore: back to the reference's shown value = the reference exactly (%d bad of %d)", bad, ran);
}

// v3.68 test 3: 0 -> Right = 10 bp, 0.1 -> Left = 0, the last on still refuses; on stays on for the others
static void TestOnOff(void)
{
    unsigned s[64], ref[64];
    int k, bad = 0;
    for (k = 0; k < 5000; ++k) {
        const int list = (int)(Rnd() % 3u), n = WtListN(list);
        int i, j, rc, ok = 1;
        RandStore(s, n, 50);
        for (i = 0; i < n && s[i]; ++i) {}
        if (i == n) continue;
        memcpy(ref, s, sizeof(unsigned) * (size_t)n);
        rc = WtEditStep(s, ref, n, i, +1, WT_ALL(n));
        if (rc != WTE_MOVED || s[i] != 10u || ShownOf(s, n, WT_ALL(n), i) != 1u) ok = 0;
        for (j = 0; j < n; ++j)
            if (j != i && (!ref[j]) != (!s[j])) ok = 0;
        rc = WtEditStep(s, ref, n, i, -1, WT_ALL(n));
        if (rc != WTE_MOVED || s[i] || !Eq(s, ref, n)) ok = 0;
        // a fresh 0.1 % entry (its own reference): Left turns it off, the others stay on
        s[i] = 10;
        for (j = 0; j < n; ++j)
            if (j != i && s[j] > 10u) {
                s[j] -= 10;
                break;
            }
        memcpy(ref, s, sizeof(unsigned) * (size_t)n);
        rc = WtEditStep(s, ref, n, i, -1, WT_ALL(n));
        if (rc != WTE_MOVED || s[i]) ok = 0;
        for (j = 0; j < n; ++j)
            if (j != i && (!ref[j]) != (!s[j])) ok = 0;
        if (!ok && ++bad <= 3) Dump("on / off", s, n);
    }
    CHECK(!bad, "0 -> Right = 10 bp (0.1 %%), back Left = the reference; 0.1 %% -> Left = 0; the others stay on (%d bad)", bad);
    {
        unsigned one[21] = { 0 };
        one[5] = 10000;
        memcpy(ref, one, sizeof one);
        CHECK(WtEditStep(one, ref, 21, 5, -1, WT_ALL(21)) == WTE_LAST && one[5] == 10000, "the last on refuses at 100 %%");
        memset(one, 0, sizeof one), one[5] = 9990, one[6] = 10;
        memcpy(ref, one, sizeof one);
        CHECK(WtEditStep(one, ref, 21, 6, -1, WT_BIT(6)) == WTE_LAST && one[6] == 10, "the last on of E refuses at 0.1 %%");
    }
}

// v3.68 test 4: a small eligible share F (2 .. 999 bp: a 0.1 % step cannot exist): every press either moves the shown value
// in its direction (or makes the stored change at the clamp) or returns CLAMP only at a true edge; the grow loop <= 1000
static void TestSmallF(void)
{
    unsigned s[64], ref[64];
    int k, bad = 0, presses = 0, clamps = 0;
    unsigned growMax = 0;
    for (k = 0; k < 20000; ++k) {
        const int list = (int)(Rnd() % 3u), n = WtListN(list);
        const unsigned F = 2u + Rnd() % 998u;
        unsigned rest = WT_TOTAL - F, left = F;
        int i, j, h, cnt = 2 + (int)(Rnd() % 4u), dir = Rnd() & 1u ? 1 : -1;
        WtMask E = 0;
        // E: cnt entries sharing F (each >= 1 bp, one may be 0), the rest outside E share the remaining 10000 - F
        memset(s, 0, sizeof s);
        while (Bits(E) < cnt) E |= WT_BIT(Rnd() % (unsigned)n);
        for (j = 0; j < n; ++j) {
            if (!(E >> j & 1u)) continue;
            --cnt;
            s[j] = cnt ? (left > (unsigned)cnt ? 1u + Rnd() % (left - (unsigned)cnt) : (left ? 1u : 0u)) : left;
            if (cnt && Rnd() % 8u == 0 && left > (unsigned)cnt) s[j] = 0;
            left -= s[j];
        }
        for (j = 0; j < n && rest; ++j)
            if (!(E >> j & 1u)) {
                const unsigned x = (j == n - 1 || Rnd() % 3u == 0) ? rest : Rnd() % (rest + 1u);
                s[j] += x, rest -= x;
            }
        if (rest) {  // (every entry is in E: put it back on one of E)
            for (j = 0; j < n && !(E >> j & 1u); ++j) {}
            s[j] += rest;
        }
        if (Sum(s, n) != WT_TOTAL || FOf(s, n, E) >= 1000u) continue;
        do i = (int)(Rnd() % (unsigned)n); while (!(E >> i & 1u));
        memcpy(ref, s, sizeof(unsigned) * (size_t)n);
        for (h = 0; h < 12; ++h, ++presses) {
            const unsigned sh0 = ShownOf(s, n, E, i), F2 = FOf(s, n, E);
            unsigned m = 0;
            int rc, d, ok = 1;
            if (Rnd() % 4u == 0) dir = -dir;
            for (j = 0; j < n; ++j) m += j != i && (E >> j & 1u) && s[j];
            rc = WtEditStep(s, ref, n, i, dir, E);
            d = ((int)ShownOf(s, n, E, i) - (int)sh0) * dir;
            if (g_wtEditLast.grow > growMax) growMax = g_wtEditLast.grow;
            if (rc == WTE_MOVED) {
                if (d < 0 || (!d && !g_wtEditLast.edge && !g_wtEditLast.restored)) ok = 0;
            } else if (rc == WTE_CLAMP) {
                ++clamps;
                if (!g_wtEditLast.edge || (dir > 0 ? s[i] != F2 - m && EffOf(s, n, E, i) < WT_TOTAL - m : s[i] != 0)) ok = 0;
            } else if (rc != WTE_LAST) {
                ok = 0;
            }
            if (!ok && ++bad <= 5) {
                printf("  small F %u: i %d dir %d rc %d d %d edge %d grow %u\n", F2, i, dir, rc, d, g_wtEditLast.edge, g_wtEditLast.grow);
                Dump("s", s, n);
            }
        }
    }
    printf("  small F: %d presses, %d clamps, the grow loop at most %u\n", presses, clamps, growMax);
    CHECK(!bad && presses > 100000 && growMax <= WT_EDIT_GROW_MAX, "small F: a press moves the shown value or clamps at a true edge "
          "(%d bad), grow <= %u (%u)", bad, WT_EDIT_GROW_MAX, growMax);
}

// v3.68 test 6: whole-percent rounding: a step of 10 or 50 tenths from x.y lands on a whole percent (E all: the stored
// share itself), unless it lands on the reference or the clamp
static void TestWhole(void)
{
    unsigned s[64], ref[64];
    int k, bad = 0, seen = 0, lifted = 0;
    for (k = 0; k < 20000; ++k) {
        const int list = (int)(Rnd() % 3u), n = WtListN(list), i = (int)(Rnd() % (unsigned)n);
        const int pts = (Rnd() & 1u ? 1 : -1) * (Rnd() & 1u ? 10 : 50);
        int rc;
        RandStore(s, n, (int)(Rnd() % 60u));
        memcpy(ref, s, sizeof(unsigned) * (size_t)n);
        rc = WtEditStep(s, ref, n, i, pts, WT_ALL(n));
        if (rc != WTE_MOVED || g_wtEditLast.restored || g_wtEditLast.edge) continue;
        ++seen;
        {   // the stored share is a whole percent; so is the shown value, but when a tiny on entry (< 0.05 %) is lifted to
            // 0.1 % from the largest share and that is entry i (WtShownTenths' rule since v3.65: counted apart)
            unsigned long long w[64];
            unsigned e[64], plain[64];
            int j;
            WtEffective(s, n, WT_ALL(n), e);
            for (j = 0; j < n; ++j) w[j] = e[j];
            WtApportion64(WT_SHOWN_TOTAL, w, n, plain);
            if (ShownOf(s, n, WT_ALL(n), i) != plain[i]) ++lifted;
            if (s[i] % 100u || plain[i] % 10u) {
                if (++bad <= 3) printf("  whole: i %d pts %d -> %u (shown %u)\n", i, pts, s[i], ShownOf(s, n, WT_ALL(n), i));
            }
        }
    }
    printf("  whole: %d steps of 1 %% / 5 %%, %d shown lower by the tiny entries' 0.1 %% lift\n", seen, lifted);
    CHECK(!bad && seen > 14000, "a 1 %% / 5 %% step lands on a whole percent (%d bad of %d)", bad, seen);
    {   // 22.8 % + 1 % = 23.0 %, + 5 % = 27.0 %; 22.8 % - 1 % = 22.0 %, - 5 % = 18.0 %
        unsigned v[3] = { 2280, 5000, 2720 };
        memcpy(ref, v, sizeof v);
        CHECK(WtEditStep(v, ref, 3, 0, +10, WT_ALL(3)) == WTE_MOVED && v[0] == 2300, "22.8 + 1 %% = 23.0 (%u)", v[0]);
        v[0] = 2280, v[1] = 5000, v[2] = 2720;
        CHECK(WtEditStep(v, ref, 3, 0, +50, WT_ALL(3)) == WTE_MOVED && v[0] == 2700, "22.8 + 5 %% = 27.0 (%u)", v[0]);
        v[0] = 2280, v[1] = 5000, v[2] = 2720;
        CHECK(WtEditStep(v, ref, 3, 0, -10, WT_ALL(3)) == WTE_MOVED && v[0] == 2200, "22.8 - 1 %% = 22.0 (%u)", v[0]);
        v[0] = 2280, v[1] = 5000, v[2] = 2720;
        CHECK(WtEditStep(v, ref, 3, 0, -50, WT_ALL(3)) == WTE_MOVED && v[0] == 1800, "22.8 - 5 %% = 18.0 (%u)", v[0]);
    }
}

// the Codex design review's W01 (2026-12-02): a non-whole-percent reference (23.4 %) is a stop for the hold's 10- and 50-tenth
// steps too, up and down, E all and a partial E: the step that would cross it lands on the reference vector exactly; the
// next step goes on from there
static void TestCrossW01(void)
{
    static const int kSz[2] = { 10, 50 };
    int part, sz, dir;
    for (part = 0; part < 2; ++part)
        for (sz = 0; sz < 2; ++sz)
            for (dir = -1; dir <= 1; dir += 2) {
                // the reference: entry 0 at 23.4 % of E's share; part 1: entry 4 (10 %) is out of E
                unsigned s[5] = { 2106, 3000, 2894, 1000, 1000 }, ref[5];
                const WtMask E = part ? WT_ALL(5) & ~WT_BIT(4) : WT_ALL(5);
                unsigned shRef, sh;
                int h, rc, steps = 0;
                if (!part) s[0] = 2340, s[1] = 3000, s[2] = 2660, s[3] = 1000, s[4] = 1000;
                memcpy(ref, s, sizeof s);
                shRef = ShownOf(ref, 5, E, 0);
                CHECK(shRef == 234, "W01 %d: the reference shows 23.4 %% (%u)", part, shRef);
                // 0.6 % away from it on the other side (0.1 % presses): 22.8 % below for a hold up, 24.0 % above for a hold down
                for (h = 0; h < 6; ++h) WtEditStep(s, ref, 5, 0, -dir, E);
                sh = ShownOf(s, 5, E, 0);
                CHECK(sh == (dir > 0 ? 228u : 240u), "W01 %d: the start %u", part, sh);
                if (dir < 0) {  // start from 24.6 % so that the first 1 % step does not cross (24.6 -> 24.0)
                    for (h = 0; h < 6; ++h) WtEditStep(s, ref, 5, 0, +1, E);
                    sh = ShownOf(s, 5, E, 0);
                }
                // the hold: steps of 10 / 50 tenths until the reference is reached; no step may pass it
                do {
                    rc = WtEditStep(s, ref, 5, 0, dir * kSz[sz], E);
                    sh = ShownOf(s, 5, E, 0);
                } while (rc == WTE_MOVED && !g_wtEditLast.restored && (dir > 0 ? sh < shRef : sh > shRef) && ++steps < 20);
                CHECK(rc == WTE_MOVED && g_wtEditLast.restored && Eq(s, ref, 5), "W01 %d: a %+d-tenth hold %s 23.4 %% lands on the "
                      "reference exactly (after %d steps, shown %u)", part, dir * kSz[sz], dir > 0 ? "up to" : "down to", steps + 1, sh);
                // and goes on past it
                rc = WtEditStep(s, ref, 5, 0, dir * kSz[sz], E);
                sh = ShownOf(s, 5, E, 0);
                CHECK(rc == WTE_MOVED && (dir > 0 ? sh > shRef : sh < shRef) && !g_wtEditLast.restored, "W01 %d: the hold goes on "
                      "past the reference (%u)", part, sh);
            }
}

// ---------------------------------------------------------------- the pick
static void TestPick(void)
{
    static unsigned cnt[64];
    const unsigned *w = kWtDefEnemies;
    double chi = 0.0;
    unsigned i, k;
    memset(cnt, 0, sizeof cnt);
    for (k = 0; k < 1000000u; ++k) {
        const int p = WtPick(w, 21, WtHash4(k, 0x7E57u, 1, 2));
        if (p >= 0) ++cnt[p];
    }
    for (i = 0; i < 21; ++i) {
        const double ex = 1e6 * w[i] / 10000.0;
        chi += (cnt[i] - ex) * (cnt[i] - ex) / ex;
    }
    CHECK(chi < 52.6, "chi-square defaults (df 20, p 0.0001): %.1f", chi);
    memset(cnt, 0, sizeof cnt);
    for (k = 0; k < 1000000u; ++k) ++cnt[WtPick(kWtLItems, 34, WtHash4(k, 0x7E58u, 3, 4))];
    for (i = 0, chi = 0.0; i < 34; ++i) {
        if (!kWtLItems[i]) {
            CHECK(!cnt[i], "a zero weight is never picked (%u)", i);
            continue;
        }
        chi += (cnt[i] - 1e6 * kWtLItems[i] / 1e4) * (cnt[i] - 1e6 * kWtLItems[i] / 1e4) / (1e6 * kWtLItems[i] / 1e4);
    }
    CHECK(chi < 59.7, "chi-square L_items (df 27, p 0.0001): %.1f", chi);
    {
        const unsigned z[3] = { 0, 0, 0 }, one[3] = { 0, 5, 0 };
        CHECK(WtPick(z, 3, 7) == -1 && WtPick(one, 3, 12345) == 1, "all zero / one entry");
    }
}

// ---------------------------------------------------------------- the legacy predicates (r3: exact)
static void TestLegacy(void)
{
    unsigned s[WT_N_MAX];
    char sect[2048];
    unsigned len;
    int i;
    CHECK(WtLegacyEnemies(kWtLEnemy, 0), "L_enemy");
    CHECK(!WtLegacyEnemies(kWtLEnemy, 1), "L_enemy with rerollScales");
    len = Sect(sect, sizeof sect, "Hummer=1|SnifferDog=1|SnifferDog2=1|TwinVictim=1|TwinVictim2=1|GumHead=1|GumHead2=1|Tremer=1|"
                                  "Wheelchair=0|Whitestool=1|Victim01=1|Victim04=1|Victim10=1|Victim12=1|Victim13=1|Victim14=1|"
                                  "Cynthia=0|Jasper=0|Andrew=0|Richard=0|Walter=0");
    CHECK(WtParse(WT_ENEMIES, sect, len, s, NULL) && Eq(s, kWtLEnemy, 21) && WtLegacyEnemies(s, 0),
          "every v3.64 key 1, the six 0 -> L_enemy, legacy");
    memset(s, 0, sizeof s), s[0] = s[5] = 5000;
    CHECK(WtLegacyEnemies(s, 0), "2 x 5000");
    memset(s, 0, sizeof s), s[1] = s[2] = s[16] = s[20] = 2500;
    CHECK(WtLegacyEnemies(s, 0), "4 x 2500");
    for (i = 0; i < 21; ++i) s[i] = i == 7 ? 0 : 500;
    CHECK(WtLegacyEnemies(s, 0), "20 x 500");
    memset(s, 0, sizeof s), s[20] = 10000;
    CHECK(WtLegacyEnemies(s, 0) && !WtLegacyEnemies(s, 1), "a single entry at 10000 (not with a reroll)");
    memcpy(s, kWtLEnemy, sizeof kWtLEnemy), s[0] = 668, s[15] = 665;
    CHECK(!WtLegacyEnemies(s, 0), "L_enemy with 1 bp moved (Hummer 668, Victim14 665)");
    memcpy(s, kWtLEnemy, sizeof kWtLEnemy), s[10] = 666, s[11] = 667;
    CHECK(!WtLegacyEnemies(s, 0), "L_enemy with a 667 and a 666 swapped");
    memset(s, 0, sizeof s), s[0] = 5001, s[1] = 4999;
    CHECK(!WtLegacyEnemies(s, 0), "5001 / 4999");
    len = Sect(sect, sizeof sect, "Hummer=1.01|SnifferDog=1|SnifferDog2=1|TwinVictim=1|TwinVictim2=1|GumHead=1|GumHead2=1|Tremer=1|"
                                  "Wheelchair=0|Whitestool=1|Victim01=1|Victim04=1|Victim10=1|Victim12=1|Victim13=1|Victim14=1|"
                                  "Cynthia=0|Jasper=0|Andrew=0|Richard=0|Walter=0");
    WtParse(WT_ENEMIES, sect, len, s, NULL);
    CHECK(!WtLegacyEnemies(s, 0), "the Codex case: 1.01 %% vs 1.00 %%");
    len = Sect(sect, sizeof sect, "Hummer=1|SnifferDog=1|SnifferDog2=1|TwinVictim=1|TwinVictim2=1|GumHead=1|GumHead2=1|Tremer=0|"
                                  "Wheelchair=0|Whitestool=0|Victim01=0|Victim04=0|Victim10=0|Victim12=0|Victim13=0|Victim14=0|"
                                  "Cynthia=0|Jasper=0|Andrew=0|Richard=0|Walter=0");
    WtParse(WT_ENEMIES, sect, len, s, NULL);
    CHECK(s[0] == 1429 && s[3] == 1429 && s[4] == 1428 && s[6] == 1428 && !WtLegacyEnemies(s, 0), "7 on: 1429 x 4 / 1428 x 3, weighted");
    CHECK(!WtLegacyEnemies(kWtDefEnemies, 0), "the shipped defaults: weighted");
    // Items
    CHECK(WtLegacyItems(kWtLItems, WT_RZI_ALL, 0, 0), "L_items, All Worlds");
    CHECK(!WtLegacyItems(kWtLItems, 1, 0, 0) && !WtLegacyItems(kWtLItems, WT_RZI_ALL, 1, 0) && !WtLegacyItems(kWtLItems, WT_RZI_ALL, 0, 1),
          "Same World / rerollScales / weaponsOut: weighted");
    memcpy(s, kWtLItems, sizeof kWtLItems), s[0] = 2122, s[2] = 1305;
    CHECK(!WtLegacyItems(s, WT_RZI_ALL, 0, 0), "L_items with 1 bp moved (Drink 2122, Kit 1305)");
    // Supply
    CHECK(!WtLegacySupply(kWtLSupply, 1) && !WtLegacySupply(kWtLSupply, 0), "L_supply: v3.64's draw retired (v3.84 RC)");
    memcpy(s, kWtLSupply, sizeof kWtLSupply), s[0] = 3182, s[6] = 138;
    CHECK(!WtLegacySupply(s, 1), "L_supply with 1 bp moved (Drink 3182, Candle 138)");
    // WtAllOnEqual
    {
        const unsigned none[3] = { 0, 0, 0 };
        CHECK(!WtAllOnEqual(none, 3), "none on: not equal");
    }
    CHECK(WtRerollScales(1, 3) && !WtRerollScales(1, 1) && !WtRerollScales(0, 3) && !WtRerollScales(1, 0), "rerollScales");
}

// ---------------------------------------------------------------- the reroll
static void TestReroll(void)
{
    unsigned s[64], e[64], o[64], o2[64];
    double meanK = 0.0;
    int k, i;
    unsigned j;
    // the power table: Spread^(k / 1024) in Q24
    for (j = 0; j < 1024; j += 7) {
        const double want = pow(3.0, j / 1024.0) * 16777216.0, got = (double)WtPowQ24(3, j);
        CHECK(fabs(got - want) / want < 2e-6, "3^(%u/1024) %.0f vs %.0f", j, got, want);
    }
    CHECK(WtPowQ24(7, 0) == 1ull << 24 && fabs((double)WtPowQ24(100, 512) / 16777216.0 - 10.0) < 1e-4, "pow edges");
    for (k = 0; k < 5000; ++k) {
        const int n = WtListN((int)(Rnd() % 3u));
        const unsigned key = Rnd(), S = 2 + Rnd() % 9u;
        int ok = 1;
        RandStore(s, n, (int)(Rnd() % 60u));
        WtEffective(s, n, WT_ALL(n), e);
        WtReroll(e, n, key, 1, o);
        CHECK(Eq(o, e, n), "Spread 1: identity");
        WtReroll(e, n, key, 0, o);
        CHECK(Eq(o, e, n), "Spread 0: identity");
        WtReroll(e, n, key, S, o);
        WtReroll(e, n, key, S, o2);
        CHECK(Eq(o, o2, n), "deterministic");
        for (i = 0; i < n; ++i) {
            if (!e[i] != !o[i]) ok = 0;  // zeros stay zero, on stays on
            meanK += (double)WtRerollExp(key, i) - 1024.0;
        }
        // bounds: o_i / o_j within [e_i / e_j / S^2, e_i / e_j * S^2] (+ rounding)
        for (i = 0; i < n && ok; ++i) {
            int jj;
            if (e[i] < 200) continue;
            for (jj = 0; jj < n; ++jj) {
                double r;
                if (e[jj] < 200 || jj == i) continue;
                r = ((double)o[i] / o[jj]) / ((double)e[i] / e[jj]);
                if (r > S * S * 1.05 || r < 1.0 / (S * S) / 1.05) ok = 0;
            }
        }
        CHECK(ok && Sum(o, n) == 10000u, "reroll %d (S %u)", k, S);
        if (!ok) break;
    }
    meanK /= 5000.0 * 25.0;
    CHECK(fabs(meanK) < 8.0, "the exponent is centred (%.2f / 1024)", meanK);
    // a different key gives a different set
    WtEffective(kWtDefEnemies, 21, WT_ALL(21), e);
    WtReroll(e, 21, 1, 3, o);
    WtReroll(e, 21, 2, 3, o2);
    CHECK(!Eq(o, o2, 21), "another key, another set");
    // K: By World ignores the room; By Room does not
    CHECK(WtRerollK(0, 3, 1, 5) == WtRerollK(0, 3, 9, 5) && WtRerollK(1, 3, 1, 5) != WtRerollK(1, 3, 9, 5) &&
          WtRerollK(0, 3, 1, 5) != WtRerollK(0, 3, 1, 6) && WtRerollK(0, 3, 1, 5) != WtRerollK(0, 4, 1, 5), "WtRerollK");
    CHECK(WtRerollKey(1, WT_ITEMS, 7) != WtRerollKey(1, WT_ENEMIES, 7) && WtRerollKey(1, WT_ITEMS, 7) != WtRerollKey(2, WT_ITEMS, 7),
          "WtRerollKey: seed and list");
}

// ---------------------------------------------------------------- parse / format
static void TestParse(void)
{
    char sect[4096], buf[2048];
    unsigned s[WT_N_MAX], s2[WT_N_MAX], len;
    unsigned long long v;
    WtParseInfo inf;
    int k, list, rc;
    // numbers
    CHECK(WtNumOfText("21.21", &v) == 1 && v == 2121, "21.21");
    CHECK(WtNumOfText(" 6.5 % ", &v) == 1 && v == 650, "6.5 %%");
    CHECK(WtNumOfText("100", &v) == 1 && v == 10000, "100");
    CHECK(WtNumOfText("0.005", &v) == 1 && v == 1 && WtNumOfText("0.004", &v) == 1 && v == 0, "third decimal rounds half up");
    CHECK(WtNumOfText("1.999", &v) == 1 && v == 200 && WtNumOfText("5.", &v) == 1 && v == 500 && WtNumOfText(".5", &v) == 1 && v == 50,
          "1.999 / 5. / .5");
    CHECK(!WtNumOfText("-1", &v) && !WtNumOfText("", &v) && !WtNumOfText(".", &v) && !WtNumOfText("1e3", &v) &&
          !WtNumOfText("abc", &v) && !WtNumOfText(NULL, &v) && !WtNumOfText("1 2", &v), "not numbers");
    CHECK(WtNumOfText("99999999", &v) == 2 && v == WT_RATIO_MAX, "capped");
    // values
    WtFormatValue(2121, buf, sizeof buf);
    CHECK(!strcmp(buf, "21.21"), "21.21 (%s)", buf);
    WtFormatValue(650, buf, sizeof buf);
    CHECK(!strcmp(buf, "6.5"), "6.5 (%s)", buf);
    WtFormatValue(10000, buf, sizeof buf);
    CHECK(!strcmp(buf, "100"), "100");
    WtFormatValue(22, buf, sizeof buf);
    CHECK(!strcmp(buf, "0.22"), "0.22");
    WtFormatValue(0, buf, sizeof buf);
    CHECK(!strcmp(buf, "0"), "0");
    // no section, an empty one
    CHECK(!WtParse(WT_ENEMIES, NULL, 0, s, &inf) && Eq(s, kWtDefEnemies, 21) && !inf.allZero, "no section: defaults");
    len = Sect(sect, sizeof sect, "; a comment|Unknown=3");
    CHECK(!WtParse(WT_ITEMS, sect, len, s, &inf) && Eq(s, kWtDefItems, 34) && inf.unknown == 1 && !inf.allZero, "no entry key: defaults");
    // round trip for random stores of every list, and the defaults
    for (k = 0; k < 3000; ++k) {
        unsigned o;
        list = (int)(Rnd() % 3u);
        RandStore(s, WtListN(list), (int)(Rnd() % 70u));
        o = WtFormat(list, s, buf, sizeof buf);
        rc = WtParse(list, buf, o, s2, &inf);
        CHECK(o && rc == 1 && Eq(s, s2, WtListN(list)) && !inf.bad && !inf.unknown && inf.present == WT_ALL(WtListN(list)),
              "round trip %d", k);
        if (!Eq(s, s2, WtListN(list))) break;
    }
    len = WtFormat(WT_ENEMIES, kWtBaseEnemies, buf, sizeof buf);
    CHECK(!strncmp(buf, "Hummer=6.54", 12) && buf[len] == 0 && buf[len - 1] == 0, "the enemy section starts Hummer=6.54");
    CHECK(!WtFormat(WT_ITEMS, kWtLItems, buf, 40), "too small: 0");
    // bad text = the default
    len = WtFormat(WT_ENEMIES, kWtBaseEnemies, buf, sizeof buf);
    memcpy(sect, "Hummer=abc", 11);
    memcpy(sect + 11, buf + 12, len + 1 - 12);  // "Hummer=6.54\0" (12) -> "Hummer=abc\0" (11)
    rc = WtParse(WT_ENEMIES, sect, len - 1, s, &inf);
    CHECK(rc == 1 && Eq(s, kWtBaseEnemies, 21) && inf.bad == WT_BIT(0), "bad text: the default (bad %llX)", inf.bad);
    // all zero = defaults
    {
        unsigned o = 0;
        int i;
        for (i = 0; i < 34; ++i) o += (unsigned)sprintf_s(sect + o, sizeof sect - o, "%s=0", kWtItems[i].key) + 1u;
        sect[o] = 0;
        CHECK(!WtParse(WT_SUPPLY, sect, o, s, &inf) && Eq(s, kWtDefSupply, 34) && inf.allZero, "a zero section: defaults");
    }
    // a missing key = its default ratio among the given ones
    len = Sect(sect, sizeof sect, "Hummer=0");
    WtParse(WT_ENEMIES, sect, len, s, &inf);
    {
        unsigned r[21];
        memcpy(r, kWtBaseEnemies, sizeof r), r[0] = 0;
        WtApportion(WT_TOTAL, r, 21, s2);
        CHECK(Eq(s, s2, 21) && !s[0], "missing keys take their default ratio");
    }
    // ratios: every item 1 = equal shares
    {
        unsigned o = 0, want[34];
        int i;
        for (i = 0; i < 34; ++i) o += (unsigned)sprintf_s(sect + o, sizeof sect - o, "%s = 1", kWtItems[i].key) + 1u;
        sect[o] = 0;
        WtParse(WT_ITEMS, sect, o, s, &inf);
        for (i = 0; i < 34; ++i) want[i] = 1;
        WtApportion(WT_TOTAL, want, 34, s2);
        CHECK(Eq(s, s2, 34) && s[0] == 295 && s[33] == 294, "ratios 1 x 34 (spaces around '=')");
    }
    // ClassTilt is no unknown key in [SupplyWeights]
    len = Sect(sect, sizeof sect, "Drink=50|Kit=50|ClassTilt=0");
    WtParse(WT_SUPPLY, sect, len, s, &inf);
    len = Sect(sect, sizeof sect, "Drink=50|Kit=50");
    WtParse(WT_SUPPLY, sect, len, s2, NULL);
    CHECK(!inf.unknown && Eq(s, s2, 34), "ClassTilt ignored by the parse");
    // the first of a repeated key counts; keys without case
    len = Sect(sect, sizeof sect, "drink=10|Drink=90|KIT=10");
    WtParse(WT_ITEMS, sect, len, s, &inf);
    len = Sect(sect, sizeof sect, "Drink=10|Kit=10");
    WtParse(WT_ITEMS, sect, len, s2, NULL);
    CHECK(Eq(s, s2, 34) && s[0] == s[2], "first key wins, no case");

    // ------------------------------------------------ the pre-release keys (DESIGN 1; r3: GumHead without GumHead2)
#define R2 "Hummer=6.67|Tremer=6.67|Wheelchair=0|Cynthia=0|Jasper=0|Andrew=0|Richard=0|Walter=0|"
    // Mush -> Whitestool
    len = Sect(sect, sizeof sect, R2 "Mush=6.67|SnifferDog=6.67|SnifferDog2=6.67|TwinVictim=6.67|TwinVictim2=6.67|GumHead=6.67|"
                                     "GumHead2=6.67|Victim01=6.67|Victim04=6.67|Victim10=6.67|Victim12=6.67|Victim13=6.67|Victim14=6.67");
    WtParse(WT_ENEMIES, sect, len, s, &inf);
    CHECK(inf.splits == WTS_MUSH && s[9] == s[0], "Mush -> Whitestool");
    len = Sect(sect, sizeof sect, R2 "Whitestool=6.67|SnifferDog=6.67|SnifferDog2=6.67|TwinVictim=6.67|TwinVictim2=6.67|GumHead=6.67|"
                                     "GumHead2=6.67|Victim01=6.67|Victim04=6.67|Victim10=6.67|Victim12=6.67|Victim13=6.67|Victim14=6.67");
    WtParse(WT_ENEMIES, sect, len, s2, &inf);
    CHECK(EqShown(s, s2, 21) && !inf.splits, "Mush = Whitestool exactly");
    // Victims -> six (x 6), exact: Victims=36 = six of 6
    len = Sect(sect, sizeof sect, R2 "Whitestool=6.67|SnifferDog=6.67|SnifferDog2=6.67|TwinVictim=6.67|TwinVictim2=6.67|GumHead=6.67|"
                                     "GumHead2=6.67|Victims=36");
    WtParse(WT_ENEMIES, sect, len, s, &inf);
    len = Sect(sect, sizeof sect, R2 "Whitestool=6.67|SnifferDog=6.67|SnifferDog2=6.67|TwinVictim=6.67|TwinVictim2=6.67|GumHead=6.67|"
                                     "GumHead2=6.67|Victim01=6|Victim04=6|Victim10=6|Victim12=6|Victim13=6|Victim14=6");
    WtParse(WT_ENEMIES, sect, len, s2, NULL);
    CHECK(inf.splits == WTS_VICTIMS && Eq(s, s2, 21), "Victims=36 = six of 6 exactly");
    // Victims=40 (not divisible by 6 in hundredths): the group keeps its share, the six equal (ties +-1)
    len = Sect(sect, sizeof sect, "Hummer=60|Victims=40");
    WtParse(WT_ENEMIES, sect, len, s, &inf);
    {
        unsigned long long r[21];
        unsigned want[21];
        int i;
        for (i = 0; i < 21; ++i) r[i] = 6ull * kWtBaseEnemies[i];
        r[0] = 6000ull * 6;
        for (i = 10; i < 16; ++i) r[i] = 4000;
        WtApportion64(WT_TOTAL, r, 21, want);
        CHECK(Eq(s, want, 21) && inf.splits == WTS_VICTIMS, "Victims=40: others x 6, each victim the old value");
    }
    // SnifferDog / TwinVictim / GumHead without their 2 key: half / half, exact
    len = Sect(sect, sizeof sect, R2 "Whitestool=6.67|SnifferDog=13.34|TwinVictim=6.67|TwinVictim2=6.67|GumHead=6.67|GumHead2=6.67|"
                                     "Victim01=6.67|Victim04=6.67|Victim10=6.67|Victim12=6.67|Victim13=6.67|Victim14=6.67");
    WtParse(WT_ENEMIES, sect, len, s, &inf);
    len = Sect(sect, sizeof sect, R2 "Whitestool=6.67|SnifferDog=6.67|SnifferDog2=6.67|TwinVictim=6.67|TwinVictim2=6.67|GumHead=6.67|"
                                     "GumHead2=6.67|Victim01=6.67|Victim04=6.67|Victim10=6.67|Victim12=6.67|Victim13=6.67|Victim14=6.67");
    WtParse(WT_ENEMIES, sect, len, s2, NULL);
    CHECK(inf.splits == WTS_SNIFFER && EqShown(s, s2, 21), "SnifferDog=13.34 = two of 6.67");
    len = Sect(sect, sizeof sect, R2 "Whitestool=6.67|SnifferDog=6.67|SnifferDog2=6.67|TwinVictim=13.34|GumHead=6.67|GumHead2=6.67|"
                                     "Victim01=6.67|Victim04=6.67|Victim10=6.67|Victim12=6.67|Victim13=6.67|Victim14=6.67");
    WtParse(WT_ENEMIES, sect, len, s, &inf);
    CHECK(inf.splits == WTS_TWIN && EqShown(s, s2, 21), "TwinVictim=13.34 = two of 6.67");
    len = Sect(sect, sizeof sect, R2 "Whitestool=6.67|SnifferDog=6.67|SnifferDog2=6.67|TwinVictim=6.67|TwinVictim2=6.67|GumHead=13.34|"
                                     "Victim01=6.67|Victim04=6.67|Victim10=6.67|Victim12=6.67|Victim13=6.67|Victim14=6.67");
    WtParse(WT_ENEMIES, sect, len, s, &inf);
    CHECK(inf.splits == WTS_GUM && EqShown(s, s2, 21) && s[5] == s[6], "r3: GumHead=13.34 without GumHead2 = two of 6.67");
    // GumHead with GumHead2 present: no split
    len = Sect(sect, sizeof sect, "GumHead=13.34|GumHead2=1|Hummer=10");
    WtParse(WT_ENEMIES, sect, len, s, &inf);
    CHECK(!(inf.splits & WTS_GUM) && s[5] > 6 * s[6], "GumHead2 present: no split");
    // the combined split (an r2-era section): Mush, Victims, SnifferDog, TwinVictim, GumHead all at once = the explicit one
    len = Sect(sect, sizeof sect, R2 "Mush=6.67|SnifferDog=13.34|TwinVictim=13.34|GumHead=13.34|Victims=36");
    WtParse(WT_ENEMIES, sect, len, s, &inf);
    len = Sect(sect, sizeof sect, R2 "Whitestool=6.67|SnifferDog=6.67|SnifferDog2=6.67|TwinVictim=6.67|TwinVictim2=6.67|GumHead=6.67|"
                                     "GumHead2=6.67|Victim01=6|Victim04=6|Victim10=6|Victim12=6|Victim13=6|Victim14=6");
    WtParse(WT_ENEMIES, sect, len, s2, NULL);
    CHECK(inf.splits == (WTS_MUSH | WTS_VICTIMS | WTS_SNIFFER | WTS_TWIN | WTS_GUM) && Eq(s, s2, 21), "the combined split = explicit");
    if (!Eq(s, s2, 21)) Dump("split", s, 21), Dump("explicit", s2, 21);
    // a pre-r3 GumHead-only r2 section with v3.64's mix: GumHead counted both 07 targets -> L_enemy
    len = Sect(sect, sizeof sect, "Hummer=1|SnifferDog=1|SnifferDog2=1|TwinVictim=1|TwinVictim2=1|GumHead=2|Tremer=1|Wheelchair=0|"
                                  "Whitestool=1|Victim01=1|Victim04=1|Victim10=1|Victim12=1|Victim13=1|Victim14=1|Cynthia=0|Jasper=0|"
                                  "Andrew=0|Richard=0|Walter=0");
    WtParse(WT_ENEMIES, sect, len, s, &inf);
    CHECK(inf.splits == WTS_GUM && Eq(s, kWtLEnemy, 21) && WtLegacyEnemies(s, 0), "r2 GumHead=2 (both targets) -> L_enemy, legacy");
#undef R2
    // the On / Off words (OneWeaponWeapons)
    CHECK(WtOnOffOfText("On") == 1 && WtOnOffOfText(" yes ") == 1 && WtOnOffOfText("1") == 1 && WtOnOffOfText("OFF") == 0 &&
          WtOnOffOfText("No") == 0 && WtOnOffOfText("0") == 0 && WtOnOffOfText("maybe") == -1 && WtOnOffOfText("") == -1 &&
          WtOnOffOfText(NULL) == -1, "OneWeaponWeapons words");
}

// ---------------------------------------------------------------- the hold repeat at 30 / 60 / 120 / 180 fps (v3.68 test 5: tenths)
static void TestRep(void)
{
    static const unsigned kFps[4] = { 30, 60, 120, 180 };
    WtRep r;
    int f, k;
    CHECK(WtRepTenths(0) == 1 && WtRepTenths(399) == 1 && WtRepTenths(400) == 2 && WtRepTenths(1199) == 8 && WtRepTenths(1200) == 9 &&
          WtRepTenths(2399) == 28 && WtRepTenths(2400) == 38 && WtRepTenths(3599) == 418 && WtRepTenths(3600) == 468,
          "the schedule: 0.1, +0.7 (8 / s), +2.0 (16 / s), +39 x 1 %% (32 / s), then 5 %% a step");
    CHECK(WtRepTenths(1262) < 10 && WtRepTenths(1263) >= 10, "1.0 %% after a 1.26 s hold (%u)", WtRepTenths(1263));
    CHECK(WtRepTenths(3943) < 1000 && WtRepTenths(3944) >= 1000, "0 -> 100 %% (1000 tenths) at 3.94 s, <= 3.95 s");
    for (k = 1; k < 20000; ++k) CHECK(WtRepTenths((unsigned)k) >= WtRepTenths((unsigned)k - 1), "monotone at %d ms", k);
    for (k = 0; k < 4; ++k) {
        unsigned total = 0, frame, t = 0, maxFrame = 0;
        WtRepReset(&r);
        for (frame = 0; t <= 5000u; ++frame) {
            unsigned d;
            t = (unsigned)((unsigned long long)frame * 1000u / kFps[k]);
            d = (unsigned)WtRepStep(&r, +1, frame == 0, 7000u + t);
            total += d;
            if (d > maxFrame) maxFrame = d;
            if (t == 1200u || t == 2400u || t == 3600u || t == 5000u) CHECK(total == WtRepTenths(t), "%u fps at %u ms", kFps[k], t);
        }
        CHECK(total == WtRepTenths(t), "%u fps: %u tenths after %u ms (%u)", kFps[k], total, t, WtRepTenths(t));
        CHECK(maxFrame < WT_REP_FRAME_MAX, "%u fps: at most %u tenths a frame (< the cap %d)", kFps[k], maxFrame, WT_REP_FRAME_MAX);
    }
    // the totals at 1.2 / 2.4 / 3.6 / 5 s equal at every frame rate (the frames need not land on those times)
    {
        unsigned tot[4][4];
        static const unsigned kAt[4] = { 1200u, 2400u, 3600u, 5000u };
        int a;
        for (k = 0; k < 4; ++k) {
            unsigned total = 0, frame, t;
            WtRepReset(&r);
            for (frame = 0, a = 0; a < 4; ++frame) {
                t = (unsigned)((unsigned long long)frame * 1000u / kFps[k]);
                if (t > kAt[a]) {
                    total += (unsigned)WtRepStep(&r, +1, 0, 7000u + kAt[a]);  // the frame at the checkpoint itself
                    tot[k][a++] = total;
                    --frame;
                    continue;
                }
                total += (unsigned)WtRepStep(&r, +1, frame == 0, 7000u + t);
            }
        }
        for (a = 0; a < 4; ++a)
            CHECK(tot[0][a] == tot[1][a] && tot[1][a] == tot[2][a] && tot[2][a] == tot[3][a] && tot[0][a] == WtRepTenths(kAt[a]),
                  "30 / 60 / 120 / 180 fps alike at %u ms: %u %u %u %u", kAt[a], tot[0][a], tot[1][a], tot[2][a], tot[3][a]);
    }
    WtRepReset(&r);
    CHECK(WtRepStep(&r, 0, -1, 10) == -1 && WtRepStep(&r, 0, 0, 20) == 0, "a tap steps once");
    CHECK(WtRepStep(&r, -1, 1, 100) == -1 && WtRepStep(&r, -1, 0, 200) == 0 && WtRepStep(&r, -1, 0, 500) == -1, "held Left");
    CHECK(WtRepStep(&r, 1, 1, 600) == 1 && WtRepStep(&r, 1, 0, 700) == 0, "a new direction = a new hold");
    f = WtRepStep(&r, 1, 0, 600 + 5000);
    CHECK(f == WT_REP_FRAME_MAX && WT_REP_FRAME_MAX == 250, "a 5 s hitch gives at most %d tenths (%d)", WT_REP_FRAME_MAX, f);
    CHECK(WtRepStep(&r, 0, 0, 6000) == 0 && r.dir == 0, "release resets");
    WtRepReset(&r);
    CHECK(WtRepStep(&r, 1, 1, 0xFFFFFF00u) == 1 && WtRepStep(&r, 1, 0, 0xFFFFFF00u + 400u) == 1, "the clock wraps");
}

// v3.68 test 7: a press's size without the held directions (0x5542A0 patched by another mod): a pad / key press 1 %, a
// mouse arrow click 0.1 %; with them both 0.1 % (a pad press is the hold's first step)
static void TestPress(void)
{
    CHECK(WtPressTenths(1, 0) == 1 && WtPressTenths(1, 1) == 1 && WtPressTenths(0, 0) == 10 && WtPressTenths(0, 1) == 1,
          "press sizes: held ok 1 / 1, without 0x5542A0 pad 10, mouse 1");
    {   // a pad press of 10 tenths from 6.54 % is v3.67's 1 % step, landing on a whole percent (7.0 %)
        unsigned s[21], ref[21];
        memcpy(s, kWtBaseEnemies, sizeof s), memcpy(ref, s, sizeof s);
        CHECK(WtEditStep(s, ref, 21, 0, WtPressTenths(0, 0), WT_ALL(21)) == WTE_MOVED && s[0] == 700, "pad press without 0x5542A0: "
              "6.54 -> 7.0 %% (%u)", s[0]);
    }
}

// v3.68 test 8: the ini. v3.67.0's reader (test\weights_v367_ref.c, its weights_sim.h byte for byte) reads every value v3.68
// can write: WtFormatValue of every share 0 .. 10000 bp, and whole sections of stores made by 0.1 % edits
int V367NumOfText(const char *s, unsigned long long *v);
int V367Parse(int list, const char *sect, unsigned len, unsigned *s);
static void TestIni368(void)
{
    char buf[2048];
    unsigned bp, s[64], ref[64], s2[64], s3[64];
    int k, bad = 0, badSect = 0, oldBad = 0;
    for (bp = 0; bp <= WT_TOTAL; ++bp) {
        unsigned long long v = 0, w = 0;
        WtFormatValue(bp, buf, sizeof buf);
        if (V367NumOfText(buf, &v) != 1 || v != bp || WtNumOfText(buf, &w) != 1 || w != bp) ++bad;
    }
    CHECK(!bad, "v3.67 reads every value 0 .. 100 %% in 0.01 %% that v3.68 writes (%d bad)", bad);
    for (k = 0; k < 3000; ++k) {
        const int list = (int)(Rnd() % 3u), n = WtListN(list), i = (int)(Rnd() % (unsigned)n);
        const WtMask E = Rnd() & 1u ? WT_ALL(n) : RandMask(n) | WT_BIT(i);
        unsigned o;
        int h;
        const int n0 = list == WT_ENEMIES ? n : WT_N_HENRY;  // v3.105.0 EILEEN WPN: an older version reads Henry's 34 of a file with hers
        int j;
        if (i >= n0) continue;
        memcpy(s, WtDefaults(list), sizeof(unsigned) * (size_t)n);
        RandStore(s, n0, (int)(Rnd() % 70u));
        for (j = n0; j < n; ++j) s[j] = Rnd() % 300u;
        memcpy(ref, s, sizeof(unsigned) * (size_t)n);
        for (h = 1 + (int)(Rnd() % 30u); h > 0; --h) WtEditStep(s, ref, n, i, (Rnd() & 1u ? 1 : -1) * (Rnd() % 5u ? 1 : 10), E & (n0 == n ? ~0ull : ~WT_HERS_MASK));
        o = WtFormat(list, s, buf, sizeof buf);
        if (!o || V367Parse(list, buf, o, s2) != 1 || !Eq(s, s2, n0) || WtParse(list, buf, o, s3, NULL) != 1 || !Eq(s, s3, n)) ++badSect;
    }
    for (k = 0; k < 3000; ++k) {  // v3.105.0 EILEEN WPN: (c) an old file (Henry's 34 keys, any ratios, some missing): his numbers as the older reader's, hers = her defaults
        const int list = Rnd() & 1u ? WT_ITEMS : WT_SUPPLY;
        const unsigned scale = Rnd() & 1u ? 1u : 1u + Rnd() % 40u;
        unsigned o = 0, w[64];
        int j, any = 0;
        RandStore(w, WT_N_HENRY, (int)(Rnd() % 70u));
        for (j = 0; j < WT_N_HENRY; ++j) {
            char v[16];
            if (Rnd() % 9u == 0) continue;
            WtFormatValue(w[j] / scale, v, sizeof v);
            any |= w[j] / scale != 0;
            o += (unsigned)sprintf_s(buf + o, sizeof buf - o, "%s=%s", kWtItems[j].key, v) + 1u;
        }
        buf[o++] = 0;
        if (!any) continue;
        {
            const int a = V367Parse(list, buf, o, s2), b = WtParse(list, buf, o, s3, NULL);
            // (a missing key's default changed since v3.67: only files with all 34 keys compare; the others keep the sum rule)
            int all = 1;
            for (j = 0; j < WT_N_HENRY; ++j) all &= WtSectFind(buf, o, kWtItems[j].key) != NULL;
            if (all && (a != 1 || b != 1 || !Eq(s2, s3, WT_N_HENRY))) ++oldBad;
            if (b == 1 && (Sum(s3, WT_N_HENRY) != WT_TOTAL || !Eq(s3 + WT_N_HENRY, WtBase(list) + WT_N_HENRY, WT_N_HERS))) ++oldBad;
        }
    }
    CHECK(!oldBad, "a file without Eileen's weapons: Henry's numbers as ever, hers = her defaults (%d bad)", oldBad);
    CHECK(!badSect, "v3.67 reads back every section of 0.1 %% edits exactly (%d bad of 3000)", badSect);
}

// ---------------------------------------------------------------- masks and reasons
static void TestMasks(void)
{
    static const unsigned char kStage6[3] = { 0x01, 0x0B, 0x2B };  // e.g. Pistol Bullets, Kits, the Putter
    unsigned char why[WT_N_MAX];
    WtMask E, m;
    int i;
    m = WtItemMaskOfItems(kStage6, 3);
    CHECK(m == (WT_BIT(3) | WT_BIT(2) | WT_BIT(28)), "Same World set -> entries (%llX)", m);
    CHECK(WtItemMaskOwned(1ull << (0x14 - 0x10) | 1ull << (0x35 - 0x10)) == (WT_BIT(11) | WT_BIT(16)), "owned Bat, Chainsaw");
    CHECK(WtMaskOneWeapon(1) == WtMaskWeapons() && !WtMaskOneWeapon(0), "One Weapon mask");
    for (i = 0; i < 34; ++i) CHECK(((WtMaskWeapons() >> i & 1u) != 0) == (i >= 9), "weapons are entries 9..33");
    CHECK(WtMaskNeverPlace() == (WT_BIT(9) | WT_BIT(10) | WT_BIT(13) | WT_BIT(29) | WT_BIT(31) | WT_BIT(33)), "never placeable");
    E = WT_ALL(34);
    memset(why, 0, sizeof why);
    WtMaskOut(&E, why, 34, WtMaskNeverPlace(), WTW_NEVER_LOOSE);
    WtMaskOut(&E, why, 34, WtMaskWeapons(), WTW_ONE_WEAPON);
    WtMaskOut(&E, why, 34, ~m & WT_ALL(34), WTW_WORLD);
    CHECK(why[9] == WTW_NEVER_LOOSE && why[11] == WTW_ONE_WEAPON && why[0] == WTW_WORLD && why[3] == WTW_NONE && E == (WT_BIT(2) | WT_BIT(3)),
          "first reason wins; E keeps the rest");
    // the redistribution (the user's "by their chosen ratios"): One Weapon out = the weapons' 4.18 % to the supplies
    {
        unsigned e[WT_N_MAX];
        const WtMask oneWpn = WT_ALL(34) & ~WtMaskOneWeapon(1);
        const WtMask bat = WT_ALL(34) & ~WtItemMaskOwned(1ull << (0x14 - 0x10));
        WtEffective(kWtLItems, 34, oneWpn, e);
        CHECK(Sum(e, 34) == 10000u && (e[0] == 2213 || e[0] == 2214) && e[2] == 1363 && !e[11] && !e[33], "One Weapon: Drink %u Kit %u",
              e[0], e[2]);
        WtEffective(kWtLItems, 34, bat, e);
        CHECK(Sum(e, 34) == 10000u && !e[11] && e[12] == 22 && e[0] == 2126, "owned Bat: its 22 bp go to the rest (Drink %u)", e[0]);
    }
    CHECK(WtWhyTextOffset(WTW_ITEMS_OFF) == 16 && WtWhyTextOffset(WTW_NO_ROOM) == 27 && WtWhyTextOffset(WTW_NOT_LOADED) == 29 &&
          WtWhyTextOffset(WTW_NONE) == -1 && WtWhyTextOffset(WTW_N) == -1 && WTW_N <= 18, "reasons -> V65 + 16 .. 31");
    // v3.67 WP367: the block's last two ids; the hook's no-script mask, the Steel Pipe guard, the story flag reader
    CHECK(WtWhyTextOffset(WTW_NO_TEXT) == 30 && WtWhyTextOffset(WTW_PIPE) == 31 && WtWhyTextOffset(WTW_EILEEN) == 254 && WTW_N == 18, "v3.67: no text 30, pipe 31, the block full (v3.105.0: Eileen's 254)");
    CHECK(WtMaskNoScript(0) == (WT_BIT(13) | WT_BIT(14) | WT_BIT(15) | WT_BIT(16) | WT_BIT(30)) &&
          WtMaskNoScript(1ull << (0x11 - 0x10) | 1ull << (0x30 - 0x10)) == (WT_BIT(13) | WT_BIT(15) | WT_BIT(16)) && !WtMaskNoScript(~0ull),
          "v3.67: no script = the hook's weapons it does not answer (Spade, Axe, Pickaxe, Chainsaw, Revolver)");
    CHECK(WtMaskPipe(0) == WT_BIT(9) && !WtMaskPipe(1), "v3.67: the guard takes the Steel Pipe only, only while 0x5EB is clear");
    {
        unsigned char fl[0x140];
        memset(fl, 0, sizeof fl);
        CHECK(!WtStoryFlag(fl, WT_FLAG_PIPE), "flag 0x5EB clear");
        fl[0x5EB / 8] = 0x08;  // byte 0xBD bit 3 (0x13D815D: the bathroom pipe's key 6 sets it; 0x4F7A90 in mode 1)
        CHECK(WT_FLAG_PIPE / 8 == 0xBD && WtStoryFlag(fl, WT_FLAG_PIPE) && !WtStoryFlag(fl, 0x5EA) && !WtStoryFlag(fl, 0x5EC) &&
              !WtStoryFlag(NULL, WT_FLAG_PIPE) && !WtStoryFlag(fl, 0x140 * 8), "flag 0x5EB = byte 0xBD bit 3 (STORY_FLAG)");
    }
}

static void TestHash(void)
{
    int k;
    for (k = 0; k < 2000; ++k) {
        const unsigned a = Rnd(), b = Rnd(), c = Rnd(), d = Rnd();
        CHECK(WtHash4(a, b, c, d) == RzHash4(a, b, c, d), "WtHash4 == RzHash4");
    }
}

int main(void)
{
    TestTables();
    TestVectors();
    TestShown();
    TestApportion();
    TestEdit();
    TestTap();       // v3.68 A368 (STEP01_DESIGN.md section 6, tests 1 .. 8; W01)
    TestRestore();
    TestOnOff();
    TestSmallF();
    TestWhole();
    TestCrossW01();
    TestPress();
    TestIni368();
    TestPick();
    TestLegacy();
    TestReroll();
    TestParse();
    TestRep();
    TestMasks();
    TestHash();
    printf("weights_sim_test: %d check(s), %d failure(s)\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
