// v3.65 PHASE0 (owner W-R): native test of src\weights_sim.h (test\build_weights_test.cmd): the weight model of
// staging\v365_rando\DESIGN.md section 2 (r3) and every case of its section 10 "weights_sim_test", incl. the r3
// regression cases (R365-P3-001: exact legacy predicates; the Thief Gum Head split). Cross-checks the entries against
// rzmon_sim.h kRmTargets and WtHash4 against rando_sim.h RzHash4.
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
            CHECK(RzIsHenryWeapon(t->item), "%s 0x%02X is a Henry weapon", t->key, t->item);
            CHECK(t->drop == WTD_WEAPON && t->group != WTG_SUPPLIES, "%s weapon group", t->key);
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
    CHECK(nw == 25 && nNever == 6 && nSpot == 0 && nNoDrop == 2 && nLoaded == 4 && nHook == 5 && nText == 2 && nPipe == 1,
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
    for (i = 0; i < WT_N_ITEMS; ++i) {
        const int place = !(kWtItems[i].flags & WTF_NEVER_PLACE);
        if (kWtItems[i].flags & WTF_WEAPON) CHECK(kWtLItems[i] == (place ? 22u : 0u), "L_items weapon %s", kWtItems[i].key);
        CHECK(!(kWtItems[i].flags & WTF_WEAPON) || !kWtLSupply[i], "L_supply weapon %s 0", kWtItems[i].key);
    }
    for (k = 0, g = 0; k < 34; ++k) g += (kWtItems[k].drop == WTD_COMMON) * kWtLSupply[k];
    CHECK(g == 9543u, "common 9543 (%u)", g);
    for (k = 0, g = 0; k < 34; ++k) g += (kWtItems[k].drop == WTD_UNCOMMON) * kWtLSupply[k];
    CHECK(g == 417u, "uncommon 417 (%u)", g);
    for (k = 0, g = 0; k < 34; ++k) g += (kWtItems[k].drop == WTD_RARE) * kWtLSupply[k];
    CHECK(g == 40u, "rare 40 (%u)", g);
    CHECK(WtMaskDropGroup(WTD_COMMON) == (WT_BIT(0) | WT_BIT(3) | WT_BIT(4)) && WtMaskDropGroup(WTD_UNCOMMON) == (WT_BIT(2) | WT_BIT(6)) &&
          WtMaskDropGroup(WTD_RARE) == (WT_BIT(1) | WT_BIT(5) | WT_BIT(7) | WT_BIT(8)), "drop groups as drops.inc");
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
        CHECK(kWtDefEnemies[i] == want, "default %s %u (want %u)", kWtEnemies[i].key, kWtDefEnemies[i], want);
    }
    for (i = 0, g = 0; i < WT_N_ENEMIES; ++i) g += kWtEnemies[i].group == WTEG_MONSTERS ? kWtDefEnemies[i] : 0;
    CHECK(g == 6000u, "monsters 6000");
    CHECK(WtDefaults(WT_ITEMS) == kWtLItems && WtDefaults(WT_SUPPLY) == kWtLSupply && WtDefaults(WT_ENEMIES) == kWtDefEnemies &&
          !WtDefaults(WT_LISTS), "WtDefaults");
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
    n = WtEffective(kWtDefEnemies, 21, WT_ALL(21), e);
    CHECK(n == 21 && Eq(e, kWtDefEnemies, 21), "all eligible: e = s");
    WtShownTenths(e, 21, t);
    CHECK(Eq(t, kShownAll, 21) && Sum(t, 21) == 1000u, "shown, all eligible");
    if (!Eq(t, kShownAll, 21)) Dump("shown", t, 21);
    n = WtEffective(kWtDefEnemies, 21, WT_ALL(21) & ~WT_BIT(WT_ENTRY_WHEELCHAIR), e);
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

// ---------------------------------------------------------------- the edit
static void TestEdit(void)
{
    unsigned s[64], ref[64], before[64], e[64], t[64];
    int k, rc;
    // one press = 100 bp of effective share (E full: F = 10000)
    memcpy(s, kWtDefEnemies, sizeof kWtDefEnemies);
    memcpy(ref, s, sizeof kWtDefEnemies);
    rc = WtEditStep(s, ref, 21, 0, +1, WT_ALL(21));
    CHECK(rc == WTE_MOVED && s[0] == 754 && Sum(s, 21) == 10000u, "Hummer +1 point: 754 (%d %u)", rc, s[0]);
    rc = WtEditStep(s, ref, 21, 0, -1, WT_ALL(21));
    CHECK(rc == WTE_MOVED && Eq(s, kWtDefEnemies, 21), "and back: the reference exactly");
    // refusals
    CHECK(WtEditStep(s, ref, 21, 8, +1, WT_ALL(21) & ~WT_BIT(8)) == WTE_GREY && Eq(s, kWtDefEnemies, 21), "grey row: refused");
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
        CHECK(rc == WTE_MOVED && one[4] == 100 && one[3] == 9900 && t[4] == 10, "from 0 Right turns it on at 1.0 %% (%u)", one[4]);
        // with E holding only entry 3 (another on entry outside E): still the last of E
        one[3] = 9000, one[7] = 1000, one[4] = 0;
        memcpy(ref, one, sizeof one);
        CHECK(WtEditStep(one, ref, 21, 3, -1, WT_BIT(3) | WT_BIT(4)) == WTE_LAST, "last of E");
        CHECK(WtEditStep(one, ref, 21, 3, -1, WT_BIT(3) | WT_BIT(7)) == WTE_MOVED, "not last when another on entry is in E");
        CHECK(WtEditStep(s, ref, 21, -1, 1, WT_ALL(21)) == WTE_BAD && WtEditStep(s, ref, 21, 0, 0, WT_ALL(21)) == WTE_BAD, "bad args");
    }
    // the clamp: others keep >= 1 bp each
    {
        unsigned v[5] = { 9990, 3, 3, 4, 0 };
        memcpy(ref, v, sizeof v);
        CHECK(WtEditStep(v, ref, 5, 0, +1, WT_ALL(5)) == WTE_MOVED && v[0] == 9997 && v[1] == 1 && v[2] == 1 && v[3] == 1 && !v[4],
              "Right to the clamp: 9997 / 1 / 1 / 1 / 0 (%u %u %u %u %u)", v[0], v[1], v[2], v[3], v[4]);
        CHECK(WtEditStep(v, ref, 5, 0, +1, WT_ALL(5)) == WTE_CLAMP, "then clamped");
        CHECK(WtEditStep(v, ref, 5, 0, -1, WT_ALL(5)) == WTE_MOVED && Eq(v, ref, 5), "and one step back restores the reference");
    }
    // a small F: the step grows until the shown value moves
    {
        unsigned v[6] = { 4995, 3, 2, 5000, 0, 0 };
        const WtMask E = WT_BIT(1) | WT_BIT(2);
        memcpy(ref, v, sizeof v);
        rc = WtEditStep(v, ref, 6, 1, +1, E);
        CHECK(rc == WTE_MOVED && v[1] == 4 && v[2] == 1 && v[0] == 4995 && v[3] == 5000, "small F grows (%u %u)", v[1], v[2]);
    }
    // 100 000 random edits: sums, outside E untouched, zeros stay zero and on stays on for the other entries
    for (k = 0; k < 100000; ++k) {
        const int list = (int)(Rnd() % 3u), n = WtListN(list), i = (int)(Rnd() % (unsigned)n);
        const int pts = (Rnd() & 1u ? 1 : -1) * (Rnd() % 4u ? 1 : 5);
        WtMask E = (((WtMask)Rnd() << 32) | Rnd()) & WT_ALL(n);
        int j, ok = 1;
        if (Rnd() % 3u == 0) E = WT_ALL(n);
        RandStore(s, n, (int)(Rnd() % 80u));
        memcpy(ref, s, sizeof(unsigned) * (size_t)n);
        if (Rnd() & 1u) {  // a reference some steps old
            int h;
            for (h = (int)(Rnd() % 6u); h > 0; --h) WtEditStep(s, ref, n, i, pts, E);
        }
        memcpy(before, s, sizeof(unsigned) * (size_t)n);
        rc = WtEditStep(s, ref, n, i, pts, E);
        for (j = 0; j < n; ++j) {
            if (!(E >> j & 1u) && s[j] != before[j]) ok = 0;
            if (j != i && !before[j] && s[j]) ok = 0;
            if (j != i && before[j] && !s[j]) ok = 0;
        }
        if (rc != WTE_MOVED && !Eq(s, before, n)) ok = 0;
        if (!(E >> i & 1u) && rc != WTE_GREY) ok = 0;
        CHECK(ok && Sum(s, n) == 10000u && rc >= WTE_MOVED && rc <= WTE_CLAMP, "random edit %d (list %d, i %d, rc %d)", k, list, i, rc);
        if (!ok) break;
    }
    // the reference restore: up u steps and down u steps give the reference exactly (no clamp on the way)
    for (k = 0; k < 20000; ++k) {
        const int list = (int)(Rnd() % 3u), n = WtListN(list), i = (int)(Rnd() % (unsigned)n);
        const int pts = Rnd() & 1u ? 1 : -1, steps = 1 + (int)(Rnd() % 6u);
        WtMask E = Rnd() % 3u ? WT_ALL(n) : (((WtMask)Rnd() << 32) | Rnd()) & WT_ALL(n);
        int h, moved = 0, clamp = 0;
        E |= WT_BIT(i);
        RandStore(s, n, (int)(Rnd() % 60u));
        memcpy(ref, s, sizeof(unsigned) * (size_t)n);
        for (h = 0; h < steps; ++h) {
            rc = WtEditStep(s, ref, n, i, pts, E);
            if (rc == WTE_MOVED) ++moved;
            else clamp = 1;
        }
        if (clamp) continue;
        for (h = 0; h < moved; ++h) WtEditStep(s, ref, n, i, -pts, E);
        CHECK(Eq(s, ref, n), "restore %d (list %d, i %d, %d x %d)", k, list, i, moved, pts);
        if (!Eq(s, ref, n)) break;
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
    CHECK(WtLegacySupply(kWtLSupply, 1) && !WtLegacySupply(kWtLSupply, 0), "L_supply, ClassTilt 1 only");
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

// ---------------------------------------------------------------- Roll Weights
static void TestRoll(void)
{
    unsigned s[64], a[64], b[64];
    double mean = 0.0;
    int k, i, m;
    for (k = 0; k < 20000; ++k) {
        const int n = WtListN((int)(Rnd() % 3u));
        const unsigned long long ent = ((unsigned long long)Rnd() << 32) | Rnd();
        int ok = 1;
        RandStore(s, n, (int)(Rnd() % 95u));
        memcpy(a, s, sizeof(unsigned) * (size_t)n);
        memcpy(b, s, sizeof(unsigned) * (size_t)n);
        m = WtRollWeights(a, n, ent);
        WtRollWeights(b, n, ent);
        for (i = 0; i < n; ++i)
            if (!s[i] != !a[i]) ok = 0;
        CHECK(ok && m > 0 && Sum(a, n) == 10000u && Eq(a, b, n), "roll %d", k);
        if (!ok) break;
    }
    // Dirichlet(1) mean 1 / m, and a single entry takes all
    for (k = 0; k < 4000; ++k) {
        memcpy(s, kWtDefEnemies, sizeof kWtDefEnemies);
        WtRollWeights(s, 21, (unsigned long long)k * 0x9E3779B97F4A7C15ull);
        mean += s[0];
    }
    mean /= 4000.0;
    CHECK(fabs(mean - 10000.0 / 21.0) < 30.0, "mean share 1 / 21 (%.1f)", mean);
    memset(s, 0, sizeof s), s[4] = 10000;
    CHECK(WtRollWeights(s, 21, 99) == 1 && s[4] == 10000, "one on: 100 %%");
    memset(s, 0, sizeof s);
    CHECK(!WtRollWeights(s, 21, 99) && !Sum(s, 21), "none on: unchanged");
    memcpy(a, kWtDefEnemies, sizeof kWtDefEnemies), memcpy(b, kWtDefEnemies, sizeof kWtDefEnemies);
    WtRollWeights(a, 21, 1), WtRollWeights(b, 21, 2);
    CHECK(!Eq(a, b, 21), "another entropy, another set");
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
    CHECK(!WtParse(WT_ITEMS, sect, len, s, &inf) && Eq(s, kWtLItems, 34) && inf.unknown == 1 && !inf.allZero, "no entry key: defaults");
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
    len = WtFormat(WT_ENEMIES, kWtDefEnemies, buf, sizeof buf);
    CHECK(!strncmp(buf, "Hummer=6.54", 12) && buf[len] == 0 && buf[len - 1] == 0, "the enemy section starts Hummer=6.54");
    CHECK(!WtFormat(WT_ITEMS, kWtLItems, buf, 40), "too small: 0");
    // bad text = the default
    len = WtFormat(WT_ENEMIES, kWtDefEnemies, buf, sizeof buf);
    memcpy(sect, "Hummer=abc", 11);
    memcpy(sect + 11, buf + 12, len + 1 - 12);  // "Hummer=6.54\0" (12) -> "Hummer=abc\0" (11)
    rc = WtParse(WT_ENEMIES, sect, len - 1, s, &inf);
    CHECK(rc == 1 && Eq(s, kWtDefEnemies, 21) && inf.bad == WT_BIT(0), "bad text: the default (bad %llX)", inf.bad);
    // all zero = defaults
    {
        unsigned o = 0;
        int i;
        for (i = 0; i < 34; ++i) o += (unsigned)sprintf_s(sect + o, sizeof sect - o, "%s=0", kWtItems[i].key) + 1u;
        sect[o] = 0;
        CHECK(!WtParse(WT_SUPPLY, sect, o, s, &inf) && Eq(s, kWtLSupply, 34) && inf.allZero, "a zero section: defaults");
    }
    // a missing key = its default ratio among the given ones
    len = Sect(sect, sizeof sect, "Hummer=0");
    WtParse(WT_ENEMIES, sect, len, s, &inf);
    {
        unsigned r[21];
        memcpy(r, kWtDefEnemies, sizeof r), r[0] = 0;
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
    CHECK(Eq(s, s2, 21) && !inf.splits, "Mush = Whitestool exactly");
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
        for (i = 0; i < 21; ++i) r[i] = 6ull * kWtDefEnemies[i];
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
    CHECK(inf.splits == WTS_SNIFFER && Eq(s, s2, 21), "SnifferDog=13.34 = two of 6.67");
    len = Sect(sect, sizeof sect, R2 "Whitestool=6.67|SnifferDog=6.67|SnifferDog2=6.67|TwinVictim=13.34|GumHead=6.67|GumHead2=6.67|"
                                     "Victim01=6.67|Victim04=6.67|Victim10=6.67|Victim12=6.67|Victim13=6.67|Victim14=6.67");
    WtParse(WT_ENEMIES, sect, len, s, &inf);
    CHECK(inf.splits == WTS_TWIN && Eq(s, s2, 21), "TwinVictim=13.34 = two of 6.67");
    len = Sect(sect, sizeof sect, R2 "Whitestool=6.67|SnifferDog=6.67|SnifferDog2=6.67|TwinVictim=6.67|TwinVictim2=6.67|GumHead=13.34|"
                                     "Victim01=6.67|Victim04=6.67|Victim10=6.67|Victim12=6.67|Victim13=6.67|Victim14=6.67");
    WtParse(WT_ENEMIES, sect, len, s, &inf);
    CHECK(inf.splits == WTS_GUM && Eq(s, s2, 21) && s[5] == s[6], "r3: GumHead=13.34 without GumHead2 = two of 6.67");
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

// ---------------------------------------------------------------- the hold repeat at 30 / 60 / 120 / 180 fps
static void TestRep(void)
{
    static const unsigned kFps[4] = { 30, 60, 120, 180 };
    WtRep r;
    int f, k;
    CHECK(WtRepPoints(0) == 1 && WtRepPoints(399) == 1 && WtRepPoints(400) == 2 && WtRepPoints(1199) == 8 && WtRepPoints(1200) == 9 &&
          WtRepPoints(2399) == 28 && WtRepPoints(2400) == 29 && WtRepPoints(3599) == 67 && WtRepPoints(3600) == 72,
          "the schedule: 1, +7 (8 / s), +20 (16 / s), +39 (32 / s), then 5 a step");
    CHECK(WtRepPoints(3787) < 100 && WtRepPoints(3788) >= 100, "0 -> 100 points at 3.79 s");
    for (k = 0; k < 4; ++k) {
        unsigned total = 0, frame, t = 0;
        WtRepReset(&r);
        for (frame = 0; t <= 5000u; ++frame) {
            t = (unsigned)((unsigned long long)frame * 1000u / kFps[k]);
            total += (unsigned)WtRepStep(&r, +1, frame == 0, 7000u + t);
            if (t == 1200u || t == 2400u || t == 3600u) CHECK(total == WtRepPoints(t), "%u fps at %u ms", kFps[k], t);
        }
        CHECK(total == WtRepPoints(t), "%u fps: %u points after %u ms (%u)", kFps[k], total, t, WtRepPoints(t));
    }
    WtRepReset(&r);
    CHECK(WtRepStep(&r, 0, -1, 10) == -1 && WtRepStep(&r, 0, 0, 20) == 0, "a tap steps once");
    CHECK(WtRepStep(&r, -1, 1, 100) == -1 && WtRepStep(&r, -1, 0, 200) == 0 && WtRepStep(&r, -1, 0, 500) == -1, "held Left");
    CHECK(WtRepStep(&r, 1, 1, 600) == 1 && WtRepStep(&r, 1, 0, 700) == 0, "a new direction = a new hold");
    f = WtRepStep(&r, 1, 0, 600 + 5000);
    CHECK(f == WT_REP_FRAME_MAX, "a hitch gives at most %d (%d)", WT_REP_FRAME_MAX, f);
    CHECK(WtRepStep(&r, 0, 0, 6000) == 0 && r.dir == 0, "release resets");
    WtRepReset(&r);
    CHECK(WtRepStep(&r, 1, 1, 0xFFFFFF00u) == 1 && WtRepStep(&r, 1, 0, 0xFFFFFF00u + 400u) == 1, "the clock wraps");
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
          WtWhyTextOffset(WTW_NONE) == -1 && WtWhyTextOffset(WTW_N) == -1 && WTW_N <= 17, "reasons -> V65 + 16 .. 31");
    // v3.67 WP367: the block's last two ids; the hook's no-script mask, the Steel Pipe guard, the story flag reader
    CHECK(WtWhyTextOffset(WTW_NO_TEXT) == 30 && WtWhyTextOffset(WTW_PIPE) == 31 && WTW_N == 17, "v3.67: no text 30, pipe 31, the block full");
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
    TestPick();
    TestLegacy();
    TestReroll();
    TestRoll();
    TestParse();
    TestRep();
    TestMasks();
    TestHash();
    printf("weights_sim_test: %d check(s), %d failure(s)\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
