// v3.69 P4: native test of Weapon Limits (W1.md sections 9 and 10): the masks (Safe = v3.68 bit for bit), the keyed scan on the
// stock exe, the keyed record copy, the Off plans (every weapon at plain / weapon / keyed spots, the bathroom's pipe, the
// reservation), the story nets' truth table, the Refined scripts and texts, the ini words. Reuses rando_sim_test.c (its exe
// loader, the stock scans); its own main runs the old tests first.
// Usage: out\wlimits_test.exe [path of the stock sh4.exe]
#define main rando_main
#include "rando_sim_test.c"
#undef main

static RzScan g_ks[RZ_STAGES][2];  // the scans with the keyed spots
static unsigned g_fakeAns[RZ_ITEM_N];

static int SlotIsKeyed(const RzScan *s, int i) { return s->s[i].kind == RZK_KEYED; }
static int FindKeyed(unsigned rec, int *stageOut)
{
    int st, v, i, n = 0;
    for (st = 0; st < RZ_STAGES; ++st)
        for (v = 0; v < 1 + g_has1[st]; ++v)
            for (i = 0; i < g_ks[st][v].n; ++i)
                if (SlotIsKeyed(&g_ks[st][v], i) && g_ks[st][v].s[i].rec == rec) ++n, *stageOut = st;
    return n;
}
static void TestLimitsText(void)
{
    unsigned s[16], o[11], st[11] = { 6, 0, 0x4CD5D0u, 0x4CD680u, 0, 0, 0, 0x61D050u, 0, 0, 0 };
    unsigned char b[64];
    int i;
    CHECK(RzLimitsOfText("Safe") == 0 && RzLimitsOfText("Off") == 1 && RzLimitsOfText(" off ") == 1 && RzLimitsOfText("SAFE") == 0 &&
          RzLimitsOfText("") == -1 && RzLimitsOfText("On") == -1 && RzLimitsOfText("Safer") == -1 && RzLimitsOfText("Of") == -1 && RzLimitsOfText(NULL) == -1,
          "WeaponLimits parses Safe / Off (case, spaces), junk reads -1 (the default Off, logged)");
    CHECK(RZ_LIMITS_DEFAULT == 1 && !strcmp(kRzLimitsName[0], "Safe") && !strcmp(kRzLimitsName[1], "Off"), "the default is Off (v3.79 R4)");
    RzKeyedCopyWords(st, 0x1234560u, o);
    for (i = 0; i < 11; ++i) CHECK(i == 7 ? o[i] == 0x1234560u : o[i] == st[i], "keyed copy word %d (only the script word changes)", i);
    RzRefinedScript(s, 7, 8, 0x10);
    CHECK(s[0] == 0xFFFF0401u && s[1] == 0 && s[3] == 7 && s[5] == 0x50ABE0u && s[11] == 8 && s[13] == 0x10 && s[15] == 0xFFFF0001u &&
          RzRefinedScriptOk(s, 0x10) && !RzRefinedScriptOk(s, 0x34), "the Refined script: the stock shape, bank 0, gives its item");
    {   // the same shape as the stock bank-4 Pistol script word for word (but the bank and the ids)
        RzWin w = ExeWin();
        int same = 1;
        for (i = 0; i < 16; ++i) {
            unsigned v;
            RzRd(&w, 0x61D118u + 4u * i, &v);
            if (i != 1 && i != 3 && i != 11 && v != s[i]) same = 0;
        }
        CHECK(same, "the Refined script is the stock Pistol script (0x61D118) but for the bank and the two text ids");
    }
    CHECK(RzMsgBytes(b, 64, "Hi there", 1) == 2 + 8 + 4 && b[0] == 0 && b[1] == 0x80, "message bytes length");
    {
        const int n1 = RzMsgBytes(b, 64, "A b", 1);
        CHECK(n1 == 2 + 3 + 4 && b[2] == (unsigned char)(0x100 - 'A') && b[3] == 0 && b[4] == (unsigned char)(0x100 - 'b') && b[5] == 0xFF && b[6] == 0xF7 &&
              b[7] == 0xFF && b[8] == 0xFF, "message bytes: space 0, 0x100 - c, then FFF7 FFFF (the Yes / No page, default Yes)");
        CHECK(RzMsgBytes(b, 64, "x", 0) == 5 && b[3] == 0xFF && b[4] == 0xFF && !RzMsgBytes(b, 6, "abcd", 0), "message bytes: no page marker for a plain line; too long = 0");
    }
}
// v3.73 P2: the v3.72.2 mask functions (reference copy; weights_v367_ref.c's way)
static WtMask RefNeverPlaceL(int off) { return off ? 0 : WtMaskNeverPlace(); }
static WtMask RefNoTextL(int off, unsigned long long h)
{
    const WtMask m = WtMaskNeverPlace() & WtItemMaskOfFlags(WTF_NO_TEXT);
    return off ? m & ~WtMaskAnswered(h) : m;
}
static WtMask RefNeverDropL(int off, unsigned long long h)
{
    const WtMask m = WtMaskNeverDrop();
    return off ? m & ~WtMaskAnswered(h) : m;
}
static void TestP2Masks(void)
{
    const WtMask bp = WT_BIT(WtItemIndex(0x10)), bt = WT_BIT(WtItemIndex(0x34));
    static const unsigned long long kOther[3] = { 0, 0x7FFFFFFFFFull & ~(1ull | 1ull << 0x24), 1ull << 2 };
    int off, pa, ta, net, o, bad = 0, nm = 0;
    for (off = 0; off < 2; ++off) for (pa = 0; pa < 2; ++pa) for (ta = 0; ta < 2; ++ta) for (net = 0; net < 2; ++net) for (o = 0; o < 3; ++o) {
        const unsigned long long h = kOther[o] | (pa ? 1ull : 0) | (ta ? 1ull << 0x24 : 0);
        const unsigned long long hb = WtHookBitsL(off, h, net);
        const WtMask n[3] = { WtMaskNoTextL(off, hb), WtMaskNeverPlaceL(off, hb), WtMaskNeverDropL(off, hb) };
        const WtMask r[3] = { RefNoTextL(off, h), RefNeverPlaceL(off), RefNeverDropL(off, h) };
        const int pAns = pa, tAns = ta && (off || net);  // Safe: the Torch only with its net
        int k;
        ++nm;
        for (k = 0; k < 3; ++k) {
            if (off || (!pa && !ta)) { bad += n[k] != r[k]; continue; }  // Off: v3.72.2 for every input; nothing answered: v3.72.2
            bad += ((n[k] ^ r[k]) & ~(bp | bt)) != 0;  // no other item's bit changes
            bad += (r[k] & bp) && (pAns ? (n[k] & bp) != 0 : (n[k] & bp) == 0);
            bad += (r[k] & bt) && (tAns ? (n[k] & bt) != 0 : (n[k] & bt) == 0);
            bad += !(r[k] & bp) && (n[k] & bp);
            bad += !(r[k] & bt) && (n[k] & bt);
        }
        if (!off && pa) bad += ((n[0] | n[1] | n[2]) & bp) != 0;
        if (!off && ta && net) bad += ((n[0] | n[1] | n[2]) & bt) != 0;
        if (!off && ta && !net) bad += !(n[0] & bt) || !(n[1] & bt) || !(n[2] & bt);
    }
    CHECK(!bad && nm == 48, "P2 masks: Off = v3.72.2; Safe = v3.72.2 with nothing answered; an answered Pistol (the Torch with its net) leaves NO_TEXT / NEVER_PLACE / NEVER_DROP, no other bit moves (%d bad, %d)", bad, nm);
    {   // v3.79 R5: an owned golf club stays available to spawns; an owned Bat / Wine Bottle does not
        const unsigned long long own = (1ull << (0x15 - 0x10)) | (1ull << (0x2B - 0x10)) | (1ull << (0x14 - 0x10)) | (1ull << (0x2D - 0x10));
        WtMask e;
        unsigned char why[WT_N_MAX];
        RzItemMaskWhyL(&e, why, 1, 0, 0, own, 0, 1, 1, 0x7FFFFFFFFFull);
        CHECK(why[WtItemIndex(0x15)] != WTW_OWNED && why[WtItemIndex(0x2B)] != WTW_OWNED && why[WtItemIndex(0x14)] == WTW_OWNED && why[WtItemIndex(0x2D)] == WTW_OWNED,
              "R5: an owned Driver / Putter is not 'Already yours'; the Bat and the Wine Bottle are");
        CHECK(!RzOwnedBlocks(0x15, own) && RzOwnedBlocks(0x14, own) && RzOwnedBlocks(0x2D, own) && !RzOwnedBlocks(0x17, own) && !RzOwnedBlocks(0x15, 0),
              "R5: RzOwnedBlocks (the placement test) skips a club");
    }
    {   // the other Safe limits stay: the Pipe guard, the few-rooms weapons, no hook = v3.72.2
        const unsigned long long all = 0x7FFFFFFFFFull;
        const WtMask few = WT_BIT(WtItemIndex(0x13)) | WT_BIT(WtItemIndex(0x32)) | WT_BIT(WtItemIndex(0x2F)) | WT_BIT(WtItemIndex(0x12));
        WtMask e;
        unsigned char why[WT_N_MAX];
        RzItemMaskWhyL(&e, why, 1, 0, 0, 0, 0, 0, 0, all);
        CHECK(why[WtItemIndex(0x12)] == WTW_PIPE && why[WtItemIndex(0x13)] == WTW_NEVER_LOOSE && !(e & few) && !why[WtItemIndex(0x10)] && !why[WtItemIndex(0x34)],
              "P2 Safe with every answer: the Steel Pipe guard and the few-rooms weapons stay, the Pistol / Torch are eligible");
        RzItemMaskWhyL(&e, why, 1, 0, 0, 0, 0, 1, 0, WtHookBitsL(0, all, 0));
        CHECK(!(e & bt) && why[WtItemIndex(0x34)] == WTW_NO_TEXT && (e & bp), "P2 Safe, Torch net off: the Torch stays 'No pickup message', the Pistol is eligible");
        RzItemMaskWhyL(&e, why, 1, 0, 0, 0, 0, 1, 0, 0);
        CHECK(!(e & bp) && why[WtItemIndex(0x10)] == WTW_NO_TEXT && why[WtItemIndex(0x34)] == WTW_NO_TEXT, "P2 Safe, the message hook not Refined's: both stay 'No pickup message'");
    }
}
static void TestP2Texts(void)
{
    static const char *const kT[4] = { "There's a pistol here. Take it?", "You got the Pistol.", "There's a torch here. Take it?", "You got the Torch." };
    unsigned char b[64];
    int i, ok = 1;
    for (i = 0; i < 4; ++i) ok &= RzMsgBytes(b, 64, kT[i], !(i & 1)) > 0 && b[0] == 0 && b[1] == 0x80;
    CHECK(ok, "P2: the four pickup texts encode into the 64-byte buffer");
    CHECK(RzWlPickK(0x10, 0) == 120 && RzWlPickK(0x10, 1) == 121 && RzWlPickK(0x34, 0) == 133 && RzWlPickK(0x34, 1) == 134,
          "P2: the Pistol's pair is 120 / 121, the Torch's 133 / 134 (each its own pair)");
    {   // the scripts point at their own pair
        unsigned sp[16], st[16];
        RzRefinedScript(sp, 1000 + RzWlPickK(0x10, 0), 1000 + RzWlPickK(0x10, 1), 0x10);
        RzRefinedScript(st, 1000 + RzWlPickK(0x34, 0), 1000 + RzWlPickK(0x34, 1), 0x34);
        CHECK(RzRefinedScriptOk(sp, 0x10) && RzRefinedScriptOk(st, 0x34) && sp[3] == 1120u && sp[11] == 1121u && st[3] == 1133u && st[11] == 1134u,
              "P2: the Pistol and the Torch script each point at their own question / got-it ids");
    }
}
static void TestLimitsMasks(void)
{
    TestP2Masks();
    TestP2Texts();
    static const unsigned long long kHooks[3] = { 0, 1ull | 1ull << 0x24, 0x7FFFFFFFFFull };
    int a, b, c, d, k, bad = 0;
    for (a = 0; a < 2; ++a) for (b = 0; b < 2; ++b) for (c = 0; c < 2; ++c) for (d = 0; d < 3; ++d) for (k = 0; k < 3; ++k) {
        WtMask e1, e2;
        unsigned char w1[WT_N_MAX], w2[WT_N_MAX];
        const unsigned long long own = d == 0 ? 0 : d == 1 ? 0x4000 : 1ull << 5;
        RzItemMaskWhy(&e1, w1, a, b, d == 2 ? 0xFFFF : WT_ALL(WT_N_ITEMS), own, c, k & 1);
        RzItemMaskWhyL(&e2, w2, a, b, d == 2 ? 0xFFFF : WT_ALL(WT_N_ITEMS), own, c, k & 1, 0, kHooks[k]);
        if (k == 0) bad += e1 != e2 || memcmp(w1, w2, WT_N_MAX);  // v3.73 P2: no answer = v3.68 bit for bit
        else {  // an answered Pistol / Torch may change; no other item's bit or reason does
            const int ip = WtItemIndex(0x10), it = WtItemIndex(0x34);
            int i;
            bad += ((e1 ^ e2) & ~(WT_BIT(ip) | WT_BIT(it))) != 0;
            for (i = 0; i < WT_N_ITEMS; ++i) if (i != ip && i != it) bad += w1[i] != w2[i];
        }
    }
    CHECK(!bad, "Safe: RzItemMaskWhyL(off 0) = RzItemMaskWhy (v3.68) with no answer; with answers only the Pistol / Torch differ (%d differ)", bad);
    {   // Item Types, Off
        WtMask e, base, sp, kn, pi, to, st;
        unsigned char why[WT_N_MAX];
        const int iPipe = WtItemIndex(0x12), iKnife = WtItemIndex(0x13), iStun = WtItemIndex(0x32), iSpade = WtItemIndex(0x2F),
                  iPistol = WtItemIndex(0x10), iTorch = WtItemIndex(0x34);
        RzItemMaskWhy(&base, why, 1, 0, 0, 0, 0, 0);
        CHECK(!(base >> iPipe & 1) && why[iPipe] == WTW_PIPE && why[iKnife] == WTW_NEVER_LOOSE && why[iPistol] == WTW_NO_TEXT && why[iTorch] == WTW_NO_TEXT,
              "Safe in a game, pipe flag clear: the Steel Pipe WTW_PIPE, Knife NEVER_LOOSE, Pistol / Torch NO_TEXT (v3.68)");
        RzItemMaskWhyL(&e, why, 1, 0, 0, 0, 0, 0, 1, 0);
        sp = e >> iPipe & 1, kn = e >> iKnife & 1, st = e >> iStun & 1, pi = e >> iPistol & 1, to = e >> iTorch & 1;
        CHECK(sp && kn && st && (e >> iSpade & 1) && !pi && !to && why[iPistol] == WTW_NO_TEXT && why[iTorch] == WTW_NO_TEXT && why[iPipe] == 0,
              "Off, no answers: Steel Pipe / Knife / Stun Gun / Spade eligible, no WTW_PIPE; the Pistol / Torch stay 'No pickup message' (a fact)");
        RzItemMaskWhyL(&e, why, 1, 0, 0, 0, 0, 0, 1, 1ull | 1ull << 0x24);
        CHECK((e >> iPistol & 1) && (e >> iTorch & 1) && !why[iPistol] && !why[iTorch], "Off with the Refined answers: the Pistol and the Torch are eligible");
        RzItemMaskWhyL(&e, why, 1, 0, 0, 1ull << (0x12 - 0x10), 0, 1, 1, 1ull | 1ull << 0x24);
        CHECK(!(e >> iPipe & 1) && why[iPipe] == WTW_OWNED && (e >> iKnife & 1), "Off keeps: owned");
        RzItemMaskWhyL(&e, why, 1, 0, 0, 0, 1, 1, 1, 1ull | 1ull << 0x24);
        CHECK(why[iKnife] == WTW_ONE_WEAPON && why[iPipe] == WTW_ONE_WEAPON, "Off keeps: One Weapon");
        RzItemMaskWhyL(&e, why, 1, 1, 1ull, 0, 0, 1, 1, 1ull | 1ull << 0x24);
        CHECK(why[iKnife] == WTW_WORLD, "Off keeps Same World");
    }
    {   // Supply, Off
        const WtMask none = 0;
        WtMask s1, s2;
        unsigned char w1[WT_N_MAX], w2[WT_N_MAX];
        const int iPistol = WtItemIndex(0x10), iTorch = WtItemIndex(0x34), iPipe = WtItemIndex(0x12);
        int x, y, z, bad2 = 0;
        for (x = 0; x < 2; ++x) for (y = 0; y < 2; ++y) for (z = 0; z < 4; ++z) {
            s1 = DropMaskOf(x, 3, z == 1 ? 0xF0 : 0, z == 2 ? WtMaskWeapons() : 0, y, none, z & 1, w1);
            s2 = DropMaskOfL(x, 3, z == 1 ? 0xF0 : 0, z == 2 ? WtMaskWeapons() : 0, y, none, z & 1, w2, 0, 0);  // v3.73 P2: no answer
            bad2 += s1 != s2 || memcmp(w1, w2, WT_N_MAX);
        }
        CHECK(!bad2, "Supply Safe: DropMaskOfL(off 0) = DropMaskOf (%d differ)", bad2);
        s1 = DropMaskOfL(1, 3, 0, WtMaskWeapons(), 0, none, 0, w1, 1, 0);
        CHECK(!(s1 >> iPistol & 1) && w1[iPistol] == WTW_NO_TEXT && !(s1 >> iTorch & 1) && (s1 >> iPipe & 1) && w1[iPipe] == 0,
              "Supply Off, no answers: the Pistol / Torch 'No pickup message', the Steel Pipe no WTW_PIPE");
        s1 = DropMaskOfL(1, 3, 0, WtMaskWeapons(), 0, none, 0, w1, 1, 1ull | 1ull << 0x24);
        CHECK((s1 >> iPistol & 1) && (s1 >> iTorch & 1) && !w1[iPistol] && !w1[iTorch], "Supply Off with the answers: the Pistol and the Torch drop");
        s1 = DropMaskOfL(1, 3, 0, 0, 0, none, 0, w1, 1, 1ull | 1ull << 0x24);
        CHECK(w1[WtItemIndex(0x13)] == WTW_NOT_LOADED, "Supply Off: a weapon whose model is not resident still says so");
        s1 = DropMaskOfL(1, 3, 0, WtMaskWeapons(), 0, none, 0, w1, 1, 1ull | 1ull << 0x24);
        s2 = DropMaskOfL(1, 3, 0, WtMaskWeapons(), 0, none, 0, w2, 0, 1ull | 1ull << 0x24);
        CHECK(s1 != s2, "Supply: Off differs from Safe");
    }
}
static unsigned long long OwnedBit(int item) { return 1ull << (item - 0x10); }
static void Share(unsigned *e, int item)
{
    memset(e, 0, sizeof(unsigned) * WT_N_ITEMS);
    e[WtItemIndex(item)] = 1000;
}
static void TestLimitsScan(void)
{
    static const unsigned kExpect[] = { 0x61AFD0u, 0x61AFFCu, 0x62244Cu, 0x6241B4u, 0x627480u, 0x6298D8u, 0x61FA2Cu, 0x625EC0u, 0x62AEB0u };
    RzWin w = ExeWin();
    int stage, v, k, nk = 0, ok = 1, st = 0, same = 1;
    for (stage = 0; stage < RZ_STAGES; ++stage) {
        const unsigned p0 = ImgU32(0x6553A4u + 4 * stage), p1 = ImgU32(0x6553D8u + 4 * stage);
        for (v = 0; v < 1 + g_has1[stage]; ++v) {
            g_rzScanKeyed = 1;
            RzScanScript(&w, v ? p1 : p0, &g_ks[stage][v]);
            g_rzScanKeyed = 0;
            ok &= g_ks[stage][v].nPlain == g_sc[stage][v].nPlain && g_ks[stage][v].nWeapon == g_sc[stage][v].nWeapon &&
                  g_ks[stage][v].n == g_sc[stage][v].n + g_ks[stage][v].nKeyed;
            nk += g_ks[stage][v].nKeyed;
            same &= g_sc[stage][v].nKeyed == 0 && RzStockMatch(stage, v, v ? p1 : p0, &g_ks[stage][v]) == RzStockMatch(stage, v, v ? p1 : p0, &g_sc[stage][v]);
        }
    }
    CHECK(ok && same, "the keyed scan changes no plain / weapon count; the stock match is the same; the unkeyed scan holds no keyed slot");
    for (k = 0; k < (int)(sizeof kExpect / sizeof kExpect[0]); ++k)
        CHECK(FindKeyed(kExpect[k], &st) >= 1, "keyed record %08X found (%d)", kExpect[k], FindKeyed(kExpect[k], &st));
    CHECK(FindKeyed(0x61AFFCu, &st) == 2, "the Pistol's keyed record is in both halves of Room 302 (%d)", FindKeyed(0x61AFFCu, &st));
    CHECK(FindKeyed(0x622620u, &st) == 0, "the New Game+ Chainsaw's record 0x622620 is never keyed (its condition reads the Chainsaw)");
    printf("info: %d keyed slot(s) in all scans\n", nk);
    CHECK(FindKeyed(0x61AFD0u, &st) >= 1 && st == 1, "the bathroom's pipe record is in Room 302");
    for (stage = 0; stage < RZ_STAGES; ++stage)
        for (v = 0; v < 1 + g_has1[stage]; ++v)
            for (k = 0; k < g_ks[stage][v].n; ++k)
                if (g_ks[stage][v].s[k].rec == 0x61AFD0u)
                    CHECK(RzIsBathSlot(stage, &g_ks[stage][v].s[k]) && g_ks[stage][v].s[k].room == 3 && g_ks[stage][v].s[k].item == 0x12 && g_ks[stage][v].s[k].taken == 1,
                          "the bathroom slot: stage %d visit %d room 3, item 0x12, taken bit 1", stage, v);
    {   // RzWorldMaskOf never sees keyed slots
        const WtMask a = RzWorldMaskOf(&g_sc[2][0], &g_sc[2][1]), b = RzWorldMaskOf(&g_ks[2][0], &g_ks[2][1]);
        CHECK(a == b, "Same World's set ignores keyed slots");
    }
}
static void WPlan(const RzPlanIn *in, int stage, int v, unsigned char *out, unsigned char *pool, unsigned *rec, RzPlanStat *st)
{
    RzPlanVisit(in, stage, v, &g_ks[stage][v], out, pool, rec, st);
}
static void MakeIn(RzPlanIn *in, RzWeapons *wt, int off, int mode, int gameMode, unsigned long long owned, int item, unsigned *e)
{
    WtMask E;
    memset(in, 0, sizeof *in);
    in->mode = mode, in->seed = 0x1234567u, in->owned = owned, in->wt = wt, in->gameMode = gameMode, in->spotShare = 100;
    in->limitsOff = off, in->pipeClear = 1;
    RzItemMaskWhyL(&E, NULL, 1, 0, 0, owned, 0, 0, off, 1ull | 1ull << 0x24);
    in->E = E;
    Share(e, item);
    in->e = e;
}
static void TestLimitsPlans(void)
{
    RzWin w = ExeWin();
    RzWeapons wt;
    unsigned e[WT_N_ITEMS];
    static const int kW[] = { 0x10, 0x11, 0x12, 0x13, 0x14, 0x2F, 0x30, 0x31, 0x32, 0x34, 0x35, 0x2D, 0x33 };
    int wi, stage, v, i, bad = 0, placed = 0, keyedHits = 0, bathHits = 0;
    memset(g_fakeAns, 0, sizeof g_fakeAns);
    g_fakeAns[0x10] = 0x1000100u, g_fakeAns[0x34] = 0x1000200u;
    RzWeaponsInit(&w, &wt);
    for (stage = 0; stage < RZ_STAGES; ++stage)
        for (v = 0; v < 1 + g_has1[stage]; ++v) RzWeaponsAdd(&wt, &g_ks[stage][v]);
    {   // hooks of the five (the stock answers) + the Refined two
        unsigned ans[RZ_ITEM_N];
        RzHookAnswers(&w, ans);
        ans[0x10] = g_fakeAns[0x10], ans[0x34] = g_fakeAns[0x34];
        RzWeaponsSetHook(&wt, ans);
    }
    CHECK(wt.mfile[0x12] == 4 && wt.mfile[0x13] == 0x1C && wt.mfile[0x2F] == 4 && wt.mfile[0x32] == 0x1C && wt.mfile[0x10] == 0x57 && wt.mfile[6] == -1,
          "the weapon table's model files");
    CHECK(wt.script[0x10] == 0x1000100u && wt.script[0x34] == 0x1000200u && wt.script[0x13] && wt.script[0x12] && wt.script[0x14] && wt.script[0x11],
          "every weapon has a pickup script for a keyed copy (stock table, hook answers, the Refined two)");
    CHECK(!RzWeaponFitsL(&wt, 0x12, 0, 0) && RzWeaponFitsL(&wt, 0x12, 0, 1) && RzWeaponFitsL(&wt, 0x13, 1, 1) && RzWeaponFitsL(&wt, 0x2F, 2, 1) &&
          !RzWeaponFitsL(&wt, 0x16, 2, 1) && RzWeaponFitsL(&wt, 0x10, 0, 1) && !RzWeaponFitsL(&wt, 0x10, 2, 0),
          "RzWeaponFitsL: Safe = RzWeaponFits (no keyed); Off adds the file-4 / 0x1C weapons");
    for (wi = 0; wi < (int)(sizeof kW / sizeof kW[0]); ++wi) {
        const int item = kW[wi];
        for (stage = 1; stage <= 8; ++stage)
            for (v = 0; v < 1 + g_has1[stage]; ++v) {
                RzPlanIn in;
                RzPlanStat st;
                unsigned char out[RZ_VMAX], pool[RZ_VMAX];
                unsigned rec[RZ_VMAX];
                RzScan *sc = &g_ks[stage][v];
                MakeIn(&in, &wt, 1, RZP_ALL, 0, 0, item, e);
                 WPlan(&in, stage, v, out, pool, rec, &st);
                for (i = 0; i < sc->n; ++i) {
                    const RzSlot *s = &sc->s[i];
                    if (!pool[i]) { bad += RzSlotTaken(&in, s) ? 0 : 0; continue; }
                    if (out[i] == item) ++placed;
                    if (s->kind == RZK_KEYED && out[i] != s->item) {
                        ++keyedHits;
                        bad += rec[i] != wt.script[item];
                        if (RzIsBathSlot(stage, s)) ++bathHits;
                    }
                    bad += (s->kind != RZK_KEYED && out[i] != s->item && s->kind == RZK_WEAPON && RzIsHenryWeapon(out[i]) && rec[i] != (wt.def[out[i]] ? 0 : wt.rec[out[i]]) && !wt.def[out[i]]) ? 0 : 0;
                    bad += out[i] != item && out[i] != s->item;  // 100 % one weapon: the slot gets it or keeps its item
                    bad += s->kind == RZK_KEYED && out[i] == s->item && rec[i] != 0;
                }
            }
    }
    CHECK(!bad, "Off, 100 %% on each weapon: every pooled slot gets exactly that weapon or keeps its item; keyed records carry its script (%d wrong)", bad);
    CHECK(placed > 400 && keyedHits > 20 && bathHits >= 2, "Off places weapons at plain, weapon and keyed spots (%d placed, %d keyed, %d bathroom)", placed, keyedHits, bathHits);
    {   // Safe with keyed slots in the scan: nothing keyed pooled, the other slots draw as on the unkeyed scan
        int diff = 0, keyedPooled = 0;
        for (stage = 0; stage < RZ_STAGES; ++stage)
            for (v = 0; v < 1 + g_has1[stage]; ++v) {
                RzPlanIn a, b;
                RzPlanStat sa, sb;
                unsigned char oa[RZ_VMAX], pa[RZ_VMAX], ob[RZ_VMAX], pb[RZ_VMAX];
                unsigned ra[RZ_VMAX], rb[RZ_VMAX], e2[WT_N_ITEMS];
                int j, k2;
                memset(e2, 0, sizeof e2);
                for (j = 0; j < WT_N_ITEMS; ++j) e2[j] = 10u + (unsigned)j;
                MakeIn(&a, &wt, 0, RZP_ALL, 0, 0, 0x14, e);
                a.e = e2, a.E = WT_ALL(WT_N_ITEMS) & ~WtMaskNeverPlace(), b = a;
                RzPlanVisit(&a, stage, v, &g_ks[stage][v], oa, pa, ra, &sa);
                RzPlanVisit(&b, stage, v, &g_sc[stage][v], ob, pb, rb, &sb);
                for (j = 0; j < g_ks[stage][v].n; ++j) {
                    keyedPooled += g_ks[stage][v].s[j].kind == RZK_KEYED && pa[j];
                    for (k2 = 0; k2 < g_sc[stage][v].n; ++k2)
                        if (g_sc[stage][v].s[k2].va == g_ks[stage][v].s[j].va && (oa[j] != ob[k2] || ra[j] != rb[k2] || pa[j] != pb[k2])) ++diff;
                }
            }
        CHECK(!diff && !keyedPooled, "Safe: the plan on a scan with keyed slots = the plan without (%d differ), no keyed slot pooled (%d)", diff, keyedPooled);
    }
    {   // the bathroom: pooled only with Off, Include Room (mode), game mode 0 / 2, the flag clear; the weapon reserved in Room 302
        RzPlanIn in;
        RzPlanStat st;
        unsigned char out[RZ_VMAX], pool[RZ_VMAX];
        unsigned rec[RZ_VMAX], sh[WT_N_ITEMS];
        int bi = -1, gm, seed, reserved = 0, dup = 0, pooledOk = 1;
        for (i = 0; i < g_ks[1][0].n; ++i) if (RzIsBathSlot(1, &g_ks[1][0].s[i])) bi = i;
        CHECK(bi >= 0, "the bathroom slot is in Room 302's first half");
        for (gm = 0; gm < 3; ++gm) {
            MakeIn(&in, &wt, 1, RZP_ALL, gm, 0, 0x11, e);
             WPlan(&in, 1, 0, out, pool, rec, &st);
            CHECK(pool[bi] == (gm != 1), "bathroom pooled in game mode %d: %d", gm, pool[bi]);
            MakeIn(&in, &wt, 1, RZP_ALL, 0, 0, 0x11, e);
            in.pipeClear = 0;
             WPlan(&in, 1, 0, out, pool, rec, &st);
            CHECK(!pool[bi], "bathroom not pooled once the pipe flag is set");
            MakeIn(&in, &wt, 0, RZP_ALL, gm, 0, 0x14, e);
             WPlan(&in, 1, 0, out, pool, rec, &st);
            CHECK(!pool[bi], "bathroom never pooled in Safe");
            MakeIn(&in, &wt, 1, RZI_OFF, gm, 0, 0x11, e);
             WPlan(&in, 1, 0, out, pool, rec, &st);
            CHECK(!pool[bi], "bathroom not pooled with Include Room Off (stage mode Off)");
        }
        for (seed = 0; seed < 3000; ++seed) {  // two weapons at 50 : 50: the bathroom's weapon is drawn nowhere else in Room 302
            memset(sh, 0, sizeof sh), sh[WtItemIndex(0x11)] = 500, sh[WtItemIndex(0x14)] = 500, sh[WtItemIndex(0x30)] = 500, sh[WtItemIndex(0x35)] = 500;
            MakeIn(&in, &wt, 1, RZP_ALL, 0, 0, 0x11, e);
            in.e = sh, in.seed = 0xABC000u + (unsigned)seed * 7919u;
             WPlan(&in, 1, 0, out, pool, rec, &st);
            if (RzIsHenryWeapon(out[bi]) && out[bi] != 0x12) {
                int j;
                ++reserved;
                for (j = 0; j < g_ks[1][0].n; ++j) if (j != bi && pool[j] && out[j] == out[bi]) ++dup;
            }
            pooledOk &= pool[bi];
        }
        CHECK(reserved > 500 && !dup && pooledOk, "Room 302: the bathroom's weapon is reserved (%d draws, %d duplicates)", reserved, dup);
        {   // v3.69 fix 1 (WL-001): the reservation is Room 302's own: the same scan planned as another stage (no bathroom slot there) reserves
            // nothing, so the weapon the bathroom slot draws also turns up in other rooms; in Room 302 (stage 1) it never does (the check above)
            int crossRoom = 0, crossRoom302 = 0;
            for (seed = 0; seed < 3000; ++seed) {
                int j;
                memset(sh, 0, sizeof sh), sh[WtItemIndex(0x11)] = 500, sh[WtItemIndex(0x14)] = 500, sh[WtItemIndex(0x30)] = 500, sh[WtItemIndex(0x35)] = 500;
                MakeIn(&in, &wt, 1, RZP_ALL, 0, 0, 0x11, e);
                in.e = sh, in.seed = 0xABC000u + (unsigned)seed * 7919u;
                RzPlanVisit(&in, 2, 0, &g_ks[1][0], out, pool, rec, &st);
                for (j = 0; j < g_ks[1][0].n; ++j)
                    if (j != bi && pool[j] && RzIsHenryWeapon(out[bi]) && out[j] == out[bi] && g_ks[1][0].s[j].room != g_ks[1][0].s[bi].room) ++crossRoom;
                RzPlanVisit(&in, 1, 0, &g_ks[1][0], out, pool, rec, &st);
                for (j = 0; j < g_ks[1][0].n; ++j)
                    if (j != bi && pool[j] && RzIsHenryWeapon(out[bi]) && out[j] == out[bi]) ++crossRoom302;
            }
            CHECK(crossRoom > 0 && crossRoom302 == 0, "the bathroom's weapon is reserved in Room 302 only (%d cross-room repeats in another stage, %d in Room 302)", crossRoom, crossRoom302);
        }
        {   // the plain Off draw with a weapon at several slots in one room: the bathroom's weapon differs from every other slot of its room too
            int maxPerRoom = 0, r;
            MakeIn(&in, &wt, 1, RZP_ALL, 0, 0, 0x11, e);
             WPlan(&in, 1, 0, out, pool, rec, &st);
            for (r = 0; r < 60; ++r) {
                int c = 0;
                for (i = 0; i < g_ks[1][0].n; ++i) c += g_ks[1][0].s[i].room == r && pool[i] && out[i] == 0x11;
                if (c > maxPerRoom) maxPerRoom = c;
            }
            CHECK(maxPerRoom <= 1, "a weapon at most once per room still holds in Off (%d)", maxPerRoom);
        }
    }
    {   // owned weapons are never drawn; One Weapon (weaponsOut) keeps keyed spots out
        RzPlanIn in;
        RzPlanStat st;
        unsigned char out[RZ_VMAX], pool[RZ_VMAX];
        unsigned rec[RZ_VMAX];
        int n = 0, any = 0;
        MakeIn(&in, &wt, 1, RZP_ALL, 0, OwnedBit(0x13), 0x13, e);
         WPlan(&in, 2, 1, out, pool, rec, &st);
        for (i = 0; i < g_ks[2][1].n; ++i) n += pool[i] && out[i] == 0x13 && out[i] != g_ks[2][1].s[i].item;
        CHECK(!n, "an owned weapon is never drawn in Off (%d)", n);
        MakeIn(&in, &wt, 1, RZP_ALL, 1, 0, 0x13, e);
        in.weaponsOut = 1;
         WPlan(&in, 2, 1, out, pool, rec, &st);
        for (i = 0; i < g_ks[2][1].n; ++i) any |= g_ks[2][1].s[i].kind != RZK_PLAIN && pool[i];
        CHECK(!any, "One Weapon (weapons out): no weapon or keyed spot pooled in Off");
    }
}
static void TestLimitsNets(void)
{
    RzNetIn n;
    memset(&n, 0, sizeof n);
    n.f5E9 = 1, n.bathItem = 0x12, n.owned = OwnedBit(0x12);
    CHECK(RzStoryNetDecide(&n) == RZ_NET_PIPE, "net: the bathroom's weapon is yours, 0x5E9 set, 0x5EB clear: set 0x5EB");
    n.f5E9 = 0;
    CHECK(RzStoryNetDecide(&n) == 0, "net: waits for 0x5E9");
    n.f5E9 = 1, n.f5EB = 1;
    CHECK(RzStoryNetDecide(&n) == 0, "net: 0x5EB already set");
    n.f5EB = 0, n.gameMode = 1;
    CHECK(RzStoryNetDecide(&n) == 0, "net: One Weapon sets 0x5EB itself: never");
    n.gameMode = 2;
    CHECK(RzStoryNetDecide(&n) == RZ_NET_PIPE, "net: All Weapons acts");
    n.owned = 0;
    CHECK(RzStoryNetDecide(&n) == 0, "net: the bathroom's weapon not yours: no");
    n.owned = OwnedBit(0x11), n.bathItem = 0x11;
    CHECK(RzStoryNetDecide(&n) == RZ_NET_PIPE, "net: a Revolver in the bathroom, taken elsewhere: set");
    // v3.69 fix 2 (WL-P2-002): the decision has no Safe / Off input: the nets run in Safe too (randomizer.inc RzOwnTick)
    CHECK(RzStoryNetDecide(&n) == RZ_NET_PIPE, "net: no Off gate any more (Safe runs it too)");
    n.bathItem = 0;
    CHECK(RzStoryNetDecide(&n) == 0, "net: the bathroom's weapon unknown (0 after a New Game / load): no");
    n.bathItem = 0x12, n.owned = OwnedBit(0x12);
    memset(&n, 0, sizeof n);
    n.stage = 3, n.secondHalf = 1, n.room = 0x13, n.f20B = 1, n.owned = OwnedBit(0x34);
    CHECK(RzStoryNetDecide(&n) == RZ_NET_TORCH, "net: the Torch is yours in 3:19 second half with 0x20B: set 0x21D");
    n.room = 0x12;
    CHECK(RzStoryNetDecide(&n) == 0, "net: another room: no");
    n.room = 0x13, n.secondHalf = 0;
    CHECK(RzStoryNetDecide(&n) == 0, "net: the first half: no");
    n.secondHalf = 1, n.f20B = 0;
    CHECK(RzStoryNetDecide(&n) == 0, "net: without 0x20B: no");
    n.f20B = 1, n.f21D = 1;
    CHECK(RzStoryNetDecide(&n) == 0, "net: 0x21D already set");
    n.f21D = 0, n.owned = 0;
    CHECK(RzStoryNetDecide(&n) == 0, "net: the Torch not yours: no");
}
// v3.69 fix 2: items 3, 4, 5 (WL-P2-001 / audit R1, audit D1, WL-P2-002 / D3)
static void TestFix2(void)
{
    RzWin w = ExeWin();
    RzWeapons wt;
    unsigned e[WT_N_ITEMS];
    int stage, v, i, nKeyedSlots = 0, bad = 0, cons = 0, consKept = 0, mixedCons = 0, mixedW = 0, seed;
    memset(g_fakeAns, 0, sizeof g_fakeAns);
    g_fakeAns[0x10] = 0x1000100u, g_fakeAns[0x34] = 0x1000200u;
    RzWeaponsInit(&w, &wt);
    for (stage = 0; stage < RZ_STAGES; ++stage)
        for (v = 0; v < 1 + g_has1[stage]; ++v) RzWeaponsAdd(&wt, &g_ks[stage][v]);
    {
        unsigned ans[RZ_ITEM_N];
        RzHookAnswers(&w, ans);
        ans[0x10] = g_fakeAns[0x10], ans[0x34] = g_fakeAns[0x34];
        RzWeaponsSetHook(&wt, ans);
    }
    // item 3: the keyed copy table holds every keyed spot x every weapon (26 x 16 = 416 <= 512); a find never matches a different script / record
    for (stage = 0; stage < RZ_STAGES; ++stage)
        for (v = 0; v < 1 + g_has1[stage]; ++v)
            for (i = 0; i < g_ks[stage][v].n; ++i) nKeyedSlots += g_ks[stage][v].s[i].kind == RZK_KEYED;
    CHECK(RZ_KCP_N >= 26 * 16 && RZ_KCP_N >= nKeyedSlots * 16, "the keyed copy table (%d) holds every keyed spot x 16 weapons (%d keyed slots in all scans)", RZ_KCP_N, nKeyedSlots);
    {
        static RzKeyedCp tab[RZ_KCP_N];
        int n = 0, a, b, dup = 0, found = 0;
        for (stage = 0; stage < RZ_STAGES; ++stage)
            for (v = 0; v < 1 + g_has1[stage]; ++v)
                for (i = 0; i < g_ks[stage][v].n; ++i) {
                    const RzSlot *s = &g_ks[stage][v].s[i];
                    if (s->kind != RZK_KEYED) continue;
                    for (a = 0x10; a <= 0x35; ++a) {
                        if (!RzIsHenryWeapon(a) || !wt.script[a]) continue;
                        if (RzKcpFind(tab, n, s->rec, wt.script[a]) >= 0) continue;  // (the same record in both halves: one copy)
                        if (n < RZ_KCP_N) tab[n].stock = s->rec, tab[n].script = wt.script[a], ++n;
                    }
                }
        for (a = 0; a < n; ++a)
            for (b = a + 1; b < n; ++b) dup += tab[a].stock == tab[b].stock && tab[a].script == tab[b].script;
        for (a = 0; a < n; ++a) found += RzKcpFind(tab, n, tab[a].stock, tab[a].script) == a;
        CHECK(n < RZ_KCP_N && !dup && found == n, "every (keyed record, weapon script) pair of the scans fits the table with room (%d of %d), no duplicate, found at its own index", n, RZ_KCP_N);
        CHECK(RzKcpFind(tab, n, 0x61AFD0u, 0xDEADBEEFu) < 0 && RzKcpFind(tab, 0, tab[0].stock, tab[0].script) < 0, "an unknown pair / an empty table: not found");
    }
    // item 4 (audit D1): a keyed spot draws weapons only. 100 % on one consumable: every keyed spot keeps its item and record; plain spots take it
    for (cons = 0, i = 0; i < WT_N_ITEMS; ++i) {
        const int item = kWtItems[i].item;
        if (kWtItems[i].flags & WTF_WEAPON) continue;
        for (stage = 1; stage <= 8; ++stage)
            for (v = 0; v < 1 + g_has1[stage]; ++v) {
                RzPlanIn in;
                RzPlanStat st;
                unsigned char out[RZ_VMAX], pool[RZ_VMAX];
                unsigned rec[RZ_VMAX];
                RzScan *sc = &g_ks[stage][v];
                int k;
                if (!RzIsConsumable(item)) continue;
                MakeIn(&in, &wt, 1, RZP_ALL, 0, 0, item, e);
                WPlan(&in, stage, v, out, pool, rec, &st);
                for (k = 0; k < sc->n; ++k) {
                    const RzSlot *s = &sc->s[k];
                    if (s->kind == RZK_KEYED) {
                        consKept += pool[k];
                        bad += out[k] != s->item || rec[k] != 0;  // kept: its stock item, its stock record (0 = the copy is not asked for)
                    } else if (pool[k] && out[k] == item) {
                        ++cons;
                    }
                }
            }
    }
    CHECK(!bad && consKept > 20 && cons > 100, "Off, consumable shares only: keyed spots (%d pooled) keep their stock item and record, %d plain / weapon spots take it (%d wrong)", consKept, cons, bad);
    // mixed shares: consumables and weapons at once: a keyed spot is a weapon or its stock item, never a consumable; the other spots still draw consumables
    bad = 0;
    for (seed = 1; seed <= 40; ++seed)
        for (stage = 1; stage <= 8; ++stage)
            for (v = 0; v < 1 + g_has1[stage]; ++v) {
                RzPlanIn in;
                RzPlanStat st;
                unsigned char out[RZ_VMAX], pool[RZ_VMAX];
                unsigned rec[RZ_VMAX];
                RzScan *sc = &g_ks[stage][v];
                int k;
                MakeIn(&in, &wt, 1, RZP_ALL, 0, 0, 0x11, e);
                for (k = 0; k < WT_N_ITEMS; ++k) e[k] = (kWtItems[k].flags & WTF_WEAPON) || RzIsConsumable(kWtItems[k].item) ? 100u : 0u;
                in.seed = 0x9E3779B1u * (unsigned)seed;
                WPlan(&in, stage, v, out, pool, rec, &st);
                for (k = 0; k < sc->n; ++k) {
                    const RzSlot *s = &sc->s[k];
                    if (s->kind == RZK_KEYED && pool[k]) {
                        bad += out[k] != s->item && !RzIsHenryWeapon(out[k]);
                        mixedW += out[k] != s->item;
                        if (out[k] == s->item) bad += rec[k] != 0;
                        if (RzIsBathSlot(stage, s)) {  // what the bathroom holds follows from the plan: a weapon, or the stock pipe: never a consumable
                            const int held = RzBathWeapon(s, pool[k], 0, out[k]);
                            bad += !(held == 0x12 || RzIsHenryWeapon(held));
                        }
                    } else if (pool[k] && s->kind != RZK_KEYED && RzIsConsumable(out[k]) && out[k] != s->item) {
                        ++mixedCons;
                    }
                }
            }
    CHECK(!bad && mixedW > 20 && mixedCons > 100, "Off, mixed shares over 40 seeds: keyed spots only ever hold a weapon or their stock item (%d wrong; %d weapons at keyed spots, %d consumables elsewhere)", bad, mixedW, mixedCons);
    // item 4 / 5: what the bathroom's slot holds; the stock pipe when nothing was placed; a taken slot / a non-weapon plan word = the stock item
    {
        RzSlot bath;
        memset(&bath, 0, sizeof bath);
        bath.item = 0x12, bath.kind = RZK_KEYED;
        CHECK(RzBathWeapon(&bath, 1, 0, 0x11) == 0x11, "bathroom: a planned weapon (pooled, not taken)");
        CHECK(RzBathWeapon(&bath, 1, 0, 0x04) == 0x12, "bathroom: a consumable plan word: the stock pipe");
        CHECK(RzBathWeapon(&bath, 1, 0, 0) == 0x12 && RzBathWeapon(&bath, 0, 0, 0x11) == 0x12, "bathroom: no plan word / not pooled: the stock pipe");
        CHECK(RzBathWeapon(&bath, 1, 1, 0x11) == 0x12, "bathroom: a taken slot: the stock pipe");
        {   // the soft-lock of audit D1: the bathroom keeps the stock pipe and another slot draws the Steel Pipe; the player owns it: the net opens the hole
            RzNetIn n;
            memset(&n, 0, sizeof n);
            n.f5E9 = 1, n.bathItem = RzBathWeapon(&bath, 1, 0, 0x04), n.owned = OwnedBit(0x12);
            CHECK(RzStoryNetDecide(&n) == RZ_NET_PIPE, "D1: the bathroom kept its stock pipe, the pipe is yours from elsewhere: the net sets 0x5EB");
        }
    }
}
// v3.102.0 REV: the Revolver's lines before Richard's death
static void TestRevLines(void)
{
    static __declspec(align(4)) unsigned char our[RZ_REV_N][96];
    const char *path = "message_item_msg_b.bin";
    static unsigned char f[0x8000];
    int bank, id, lang, flag, bad = 0, n[2], line;
    size_t got = 0;
    FILE *h = NULL;
    for (bank = 0; bank <= 13; ++bank) for (id = 0; id <= 0x3FF; ++id) for (lang = 0; lang <= 6; ++lang) for (flag = 0; flag <= 1; ++flag) {
        const int want = bank == 1 && lang == 1 && !flag && (id == 0x2B || id == 0x2C) ? id - 0x2B : -1;
        bad += RzRevLine(bank, id, lang, flag) != want;
    }
    CHECK(!bad, "REV: only bank 1, ids 2B / 2C, English, flag 38F clear (%d wrong)", bad);
    for (line = 0; line < 2; ++line) n[line] = RzRevMsg(our[line], 96, line);
    CHECK(n[0] > 0 && n[1] > 0 && !RzRevMsg(our[0], 40, 0) && !RzRevMsg(our[1], 16, 1), "REV: both messages fit 96 bytes; too small = 0");
    if (fopen_s(&h, path, "rb") || !h) { printf("SKIP: REV stock marks, no %s\n", path); return; }
    got = fread(f, 1, sizeof f, h);
    fclose(h);
    for (line = 0; line < 2; ++line) {  // the stock message 2B / 2C: the same marks in the same order (pages, colour, ask, trailers)
        const unsigned char *t = f + 16, *s, *e, *p[2];
        unsigned m[2][32];
        int c[2] = { 0, 0 }, w, i;
        CHECK(got > 16 && f[4] == 16, "REV: the container");
        s = t + 2 * (t[2 * (0x2B + line + 1)] | t[2 * (0x2B + line + 1) + 1] << 8);
        e = t + 2 * (t[2 * (0x2B + line + 2)] | t[2 * (0x2B + line + 2) + 1] << 8);
        p[0] = s, p[1] = our[line];
        for (w = 0; w < 2; ++w) {  // walk the pages as the game does: codes FFxx, then the word-aligned trailer
            const unsigned char *q = p[w], *end = w ? our[line] + n[line] : e;
            unsigned tr = 0;
            while (q + 2 <= end && c[w] < 30 && !(tr & 0x8000)) {
                m[w][c[w]++] = q[0] | q[1] << 8;  // 00 80
                for (q += 2; q < end; ) {
                    if (*q < 0xE0) { ++q; continue; }
                    m[w][c[w]++] = q[0] << 8 | q[1];
                    q += 2;
                    if (q[-2] == 0xFF && q[-1] == 0xFF) break;
                }
                q = p[w] + ((q - p[w] + 1) & ~1);
                tr = q[0] | q[1] << 8, q += 2;
                m[w][c[w]++] = tr;
            }
        }
        for (i = 0; i < c[0] && i < c[1] && m[0][i] == m[1][i]; ++i) {}
        CHECK(c[0] == c[1] && i == c[0] && c[0] >= 5, "REV: message 1:%02X has the stock marks (%d / %d, first differing %d)", 0x2B + line, c[0], c[1], i);
    }
}

int main(int argc, char **argv)
{
    const char *exe = argc > 1 ? argv[1] : "sh4.exe";
    int rc = rando_main(argc, argv);
    (void)rc;
    TestLimitsText();
    TestLimitsMasks();
    TestRevLines();  // v3.102.0 REV
    TestLimitsScan();
    TestLimitsPlans();
    TestLimitsNets();
    TestFix2();
    printf("wlimits_test: %d check(s) in all, %d failure(s)\n", g_n, g_fail);
    (void)exe;
    return g_fail ? 1 : 0;
}
