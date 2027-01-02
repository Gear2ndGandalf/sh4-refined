// hudlook_part.h: v3.91 LOOK: HUD Look and the cursor rows, over the real hudset.inc and a real file (part of hudset_test.c).
// The fault this guards against: the player's own HUD values lost or changed by a look.
static int g_lkOwned[HUDR_N];                         // written out here, not read from the code
static void LkOwned(void) { g_lkOwned[HUDR_STYLE] = g_lkOwned[HUDR_COLOUR] = g_lkOwned[HUDR_LINE] = g_lkOwned[HUDR_RING] = g_lkOwned[HUDR_OPAC] = g_lkOwned[HUDR_WCUR] = g_lkOwned[HUDR_ICUR] = 1; }
static void Again(void) { g_hstRead = 0, g_snapOn = 0; HudSetInit(); }   // the next start of the game, with the file as it is
static void Now(int o[HUDR_N]) { int r; for (r = 0; r < HUDR_N; ++r) o[r] = HudRowGet(r); }
static int Same(const int a[HUDR_N], const int b[HUDR_N], int butLook) { int r; for (r = 0; r < HUDR_N; ++r) if (a[r] != b[r] && !(butLook && r == HUDR_LOOK)) return 0; return 1; }
static const char *const kLkIni[] = {
    "[HUD]\r\nStyle=Glass\r\nColour=Pink\r\nColourLine=Gold\r\nColourRing=Cyan\r\nSize=150 %\r\nOpacity=60 %\r\nChargeRing=Off\r\nRegenEffect=Always\r\nBeltColours=By Type\r\nExamineIcon=Eye\r\nWeaponCursor=Gold\r\nItemCursor=Own\r\nLook=Own\r\nWeaponColour=102030\r\nItemColour=AA33CC\r\nX=77\r\n",
    "[HUD]\r\nStyle=Stock\r\nBeltColours=Stock\r\n",                                                 // Stock, most keys missing (an old ini)
    "[HUD]\r\nStyle=flat ; mine\r\nColour=silver\r\nOpacity=55\r\nSize=125\r\nWeaponColour=ff8000\r\n",  // other spellings, a hex by hand
    "[HUD]\r\nStyle=Vellum\r\nColour=Mauve\r\nExamineIcon=Hand\r\nItemColour=9FF0FF\r\n" };          // words that are none
static void TestLookKeeps(void)
{
    int i, look, r, own[HUDR_N], now[HUDR_N], k;
    char txt[HUDR_N][64];
    LkOwned();
    for (i = 0; i < 4; ++i)
        for (look = 1; look < 5; ++look) {
            Fresh(kLkIni[i]);
            Now(own);
            for (r = 0; r < HUDR_N; ++r) strcpy_s(txt[r], 64, Ini(kHudSetKey[r]));
            HudRowSet(HUDR_LOOK, look, 1);
            CHECK(HudRowGet(HUDR_LOOK) == look && !strcmp(Ini("Look"), HudRowWord(HUDR_LOOK, look)), "ini %d look %d is on and saved", i, look);
            for (r = 0; r < HUDR_N; ++r) {
                if (r == HUDR_LOOK) continue;
                if (g_lkOwned[r] && !strcmp(txt[r], "(none)")) CHECK(!strcmp(Ini(kHudSetKey[r]), HudRowWord(r, own[r])), "ini %d look %d: the own %s was in no key: it is now (%s)", i, look, kHudSetKey[r], Ini(kHudSetKey[r]));
                else CHECK(!strcmp(Ini(kHudSetKey[r]), txt[r]), "ini %d look %d: %s is still '%s', not '%s'", i, look, kHudSetKey[r], txt[r], Ini(kHudSetKey[r]));
                if (!g_lkOwned[r]) CHECK(HudRowGet(r) == own[r], "ini %d look %d: %s is no part of a look", i, look, kHudSetKey[r]);
            }
            CHECK(HudRowGet(HUDR_STYLE) > 0, "look %d has a style of ours", look);
            Now(now);
            for (k = 0; k < 3; ++k) {                 // restarts, polls, a preset that knows nothing of the HUD
                Again();
                WritePrivateProfileStringA("Gameplay", "Regen", k & 1 ? "Slow" : "Off", g_iniPath);
                HudSetIniReread();
                CHECK(HudRowGet(HUDR_LOOK) == look, "ini %d look %d: on after the start %d", i, look, k);
            }
            for (r = 0; r < HUDR_N; ++r) HudRowSet(r, HudRowGet(r), 1);  // THE TRAP: the menus save a value that is only the look's
            CHECK(HudRowGet(HUDR_LOOK) == look, "saving what is shown changes nothing");
            for (r = 0; r < HUDR_N; ++r)
                if (g_lkOwned[r]) CHECK(HudSetParse(r, Ini(kHudSetKey[r]), NULL) == own[r] || HudCurNorm(HudSetParse(r, Ini(kHudSetKey[r]), NULL), HstOwnHex(r)) == own[r], "ini %d look %d: the look's %s was written over the own one: %s", i, look, kHudSetKey[r], Ini(kHudSetKey[r]));
            HudRowSet(HUDR_LOOK, 1 + look % 4, 0), HudRowSet(HUDR_LOOK, 1 + look % 4, 1);  // on to another look, then Own (what Reset sets)
            HudRowSet(HUDR_LOOK, kHudSetNew[HUDR_LOOK], 1);
            Now(now);
            CHECK(Same(now, own, 0), "ini %d look %d: Own brings back exactly what was there", i, look);
            Again();
            Now(now);
            CHECK(Same(now, own, 0) && HudHiddenNow()->weaponRgb == (i == 0 ? 0x102030u : i == 2 ? 0xFF8000u : 0xFFFFFFu), "ini %d look %d: and at the next start, the hex keys too", i, look);
            CHECK(g_locks == 0, "every lock is left");
        }
}
static void TestLookByHand(void)
{
    int look, r, v, k, own[HUDR_N], mix[HUDR_N], now[HUDR_N], live;
    for (look = 1; look < 5; ++look)
        for (r = 0; r < HUDR_N; ++r)
            for (live = 0; live < 2; ++live) {
                if (r == HUDR_LOOK) continue;
                Fresh(kLkIni[0]);
                Now(own);
                HudRowSet(HUDR_LOOK, look, 1);
                Now(mix);
                v = (mix[r] + 1) % kHudSetCount[r];
                if (live) HudRowSet(r, v, 0);         // (the floating menu: live first, saved a moment later)
                if (live && g_lkOwned[r]) CHECK(HudRowGet(HUDR_LOOK) == 0 && !strcmp(Ini("Style"), "Glass"), "live: the row says Own, the file is as it was");
                HudRowSet(r, v, 1);
                Now(now);
                mix[r] = v;
                if (g_lkOwned[r]) mix[HUDR_LOOK] = 0;
                CHECK(Same(now, mix, 0), "look %d, %s by hand: the mix on screen with that change, HUD Look %d", look, kHudSetKey[r], HudRowGet(HUDR_LOOK));
                Again();
                Now(now);
                CHECK(Same(now, mix, 0), "look %d, %s by hand: the next start shows the same", look, kHudSetKey[r]);
                if (!g_lkOwned[r]) {                  // Size and the rest: the look stays, Own gives the own values and the new Size
                    HudRowSet(HUDR_LOOK, 0, 1);
                    Now(now), own[r] = v;
                    CHECK(Same(now, own, 0), "look %d, %s changed under it: the own values are untouched", look, kHudSetKey[r]);
                    continue;
                }
                HudRowSet(HUDR_LOOK, 1 + look % 4, 1), HudRowSet(HUDR_LOOK, 0, 1);
                Now(now);
                CHECK(Same(now, mix, 0), "look %d, %s by hand: the mix is the new Own, another look keeps it", look, kHudSetKey[r]);
            }
    for (look = 1; look < 5; ++look)                  // one step to the side and back: nothing was meant, the old own values live
        for (r = 0; r < HUDR_N; ++r) {
            if (!g_lkOwned[r]) continue;
            Fresh(kLkIni[0]);
            Now(own);
            HudRowSet(HUDR_LOOK, look, 1);
            v = HudRowGet(r);
            for (k = 1; k < 3; ++k) HudRowSet(r, (v + k) % kHudSetCount[r], 1);
            HudRowSet(r, v, 1);
            CHECK(HudRowGet(HUDR_LOOK) == look && !strcmp(Ini("Look"), HudRowWord(HUDR_LOOK, look)), "%s there and back: the look is on again", kHudSetKey[r]);
            Again();
            HudRowSet(HUDR_LOOK, 0, 1);
            Now(now);
            CHECK(Same(now, own, 0), "%s there and back under look %d: the own values are the old ones", kHudSetKey[r], look);
        }
}
static void TestLookFile(void)
{
    int own[HUDR_N], now[HUDR_N], shown[HUDR_N];
    Fresh(kLkIni[0]);
    Now(own);
    g_snapOn = 1, HstSnapshot();
    // a preset switches a look on; its undo takes the values back
    WritePrivateProfileStringA("HUD", "Look", "Night", g_iniPath), HudSetIniReread();
    CHECK(HudRowGet(HUDR_LOOK) == 4 && HudRowGet(HUDR_RING) == kHudLook[4][3] && HudRowGet(HUDR_OPAC) == kHudLook[4][4] && own[HUDR_OPAC] != kHudLook[4][4] && !HstChanged(), "a preset's look is on, and is no change of the menu's");
    WritePrivateProfileStringA("HUD", "Look", NULL, g_iniPath), HudSetIniReread();
    Now(now);
    CHECK(Same(now, own, 0) && !HstChanged(), "the key is taken out again: Own, exactly");
    // a preset with a HUD of its own while a look is on: the look stays; its values are the own ones until the undo, which gives back the old
    HudRowSet(HUDR_LOOK, 3, 1);
    Now(shown);
    WritePrivateProfileStringA("HUD", "Style", "Flat", g_iniPath), WritePrivateProfileStringA("HUD", "Opacity", "30 %", g_iniPath), HudSetIniReread();
    Now(now);
    CHECK(Same(now, shown, 0) && strstr(g_logLast, "waits under it"), "the look stays, and the log says what waits (%s)", g_logLast);
    WritePrivateProfileStringA("HUD", "Style", "Glass", g_iniPath), WritePrivateProfileStringA("HUD", "Opacity", "60 %", g_iniPath), HudSetIniReread();
    HudRowSet(HUDR_LOOK, 0, 1);
    Now(now);
    CHECK(Same(now, own, 0), "after its undo Own is exactly the old one");
    // a file that cannot be read for a moment
    HudRowSet(HUDR_LOOK, 2, 1);
    Now(shown);
    {
        char keep[MAX_PATH];
        strcpy_s(keep, sizeof keep, g_iniPath), strcat_s(g_iniPath, sizeof g_iniPath, ".none");
        HudSetIniReread();
        strcpy_s(g_iniPath, sizeof g_iniPath, keep);
    }
    Now(now);
    CHECK(Same(now, shown, 0), "no file for a moment: the look and the values stay");
    // "No" at the exit of Options: the look, and a mix by hand
    Fresh(kLkIni[0]);
    Now(own);
    g_snapOn = 1, HstSnapshot();
    HudRowSet(HUDR_LOOK, 1, 1);
    CHECK(HstChanged() && HstRowChanged(HUDR_LOOK), "a look is a change");
    HstDiscard();
    Now(now);
    CHECK(Same(now, own, 0) && !HstChanged() && !strcmp(Ini("Look"), "Own"), "No: the look is gone");
    HudRowSet(HUDR_LOOK, 1, 1), HudRowSet(HUDR_RING, 4, 1), HudRowSet(HUDR_SIZE, 0, 1);
    HstDiscard();
    Again();
    Now(now);
    CHECK(Same(now, own, 0), "No after a look and a change by hand: every own value is back, in the file too");
    HudRowSet(HUDR_LOOK, 2, 1);
    Now(shown);
    g_snapOn = 1, HstSnapshot();
    HudRowSet(HUDR_COLOUR, 3, 1);
    HstDiscard();
    Now(now);
    CHECK(Same(now, shown, 0), "No, opened with a look on: the look is back");
    HudRowSet(HUDR_LOOK, 0, 1);
    Now(now);
    CHECK(Same(now, own, 0), "... and the own values under it");
    HudRowSet(HUDR_RING, 2, 1);                       // (Gold, as Classic's: the discard finds nothing to change in this row)
    HudRowSet(HUDR_LOOK, 2, 1), g_snapOn = 1, HstSnapshot(), HudRowSet(HUDR_COLOUR, 3, 0), HstDiscard();
    WritePrivateProfileStringA("HUD", "ColourRing", "Silver", g_iniPath), HudSetIniReread(), HudRowSet(HUDR_LOOK, 0, 1);
    CHECK(HudRowGet(HUDR_RING) == 5, "a live change that was put back leaves nothing waiting: the file is read again");
    // an ini that could not be written: live only
    Fresh(NULL);
    g_hstRead = 0, g_iniFallback = 1, HudSetInit();
    HudRowSet(HUDR_LOOK, 3, 1), HudRowSet(HUDR_LOOK, 0, 1);
    CHECK(HudRowGet(HUDR_STYLE) == kHudSetNew[HUDR_STYLE] && FileRead() < 0, "no ini: a look and back, nothing written");
    g_iniFallback = 0;
}
static unsigned g_lkSeed = 391;
static int LkRnd(int n) { g_lkSeed = g_lkSeed * 1103515245u + 12345u; return (int)((g_lkSeed >> 16) % (unsigned)n); }
static void TestLookRandom(void)  // 600 random steps against a small model of the promise: the own values change only by the player's hand
{
    int own[HUDR_N], mix[5][HUDR_N], now[HUDR_N], was[HUDR_N], look = 0, wasLook = 0, i, r, v, k, bad = 0;
    Fresh(kLkIni[0]);
    for (look = 4; look >= 0; --look) HudRowSet(HUDR_LOOK, look, 1), Now(mix[look]);
    look = 0;
    Now(own);
    for (i = 0; i < 600 && bad < 5; ++i) {
        switch (LkRnd(10)) {
        case 0: case 1: case 2: v = LkRnd(5); HudRowSet(HUDR_LOOK, v, LkRnd(2)), HudRowSet(HUDR_LOOK, v, 1); if (v != look) wasLook = 0; look = v; break;
        case 3: Again(), wasLook = 0; break;
        case 4: HudSetIniReread(); break;
        case 5: g_snapOn = 1, HstSnapshot(), HudRowSet(HUDR_LOOK, LkRnd(5), 1), HudRowSet(LkRnd(HUDR_LOOK), LkRnd(4), 1), HstDiscard(), g_snapOn = 0, wasLook = 0; break;
        case 6: r = LkRnd(HUDR_LOOK), HudRowSet(r, HudRowGet(r), 1); break;
        default:
            r = LkRnd(HUDR_LOOK), v = LkRnd(HudRowOffers(r));
            if (LkRnd(2)) HudRowSet(r, v, 0);
            HudRowSet(r, v, 1);
            if (look && g_lkOwned[r] && v != mix[look][r]) {
                memcpy(was, own, sizeof was), wasLook = look;
                for (k = 0; k < HUDR_LOOK; ++k) if (g_lkOwned[k]) own[k] = mix[look][k];
                own[r] = v, look = 0;
            } else if (!(look && g_lkOwned[r])) {
                own[r] = v;
                for (k = 0; k < HUDR_LOOK && wasLook && g_lkOwned[r]; ++k) if (g_lkOwned[k] && own[k] != mix[wasLook][k]) break;
                if (wasLook && g_lkOwned[r] && k == HUDR_LOOK) {
                    for (k = 0; k < HUDR_LOOK; ++k) if (g_lkOwned[k]) own[k] = was[k];
                    look = wasLook, wasLook = 0;
                }
            }
        }
        Now(now);
        for (r = 0; r < HUDR_LOOK; ++r) {
            const int want = look && g_lkOwned[r] ? mix[look][r] : own[r];
            const int file = HudCurNorm(HudSetParse(r, Ini(kHudSetKey[r]), NULL), HudSetIsCursor(r) ? HstOwnHex(r) : 0);
            if (now[r] != want || file != own[r] || now[HUDR_LOOK] != look) { ++bad; CHECK(0, "step %d: %s shows %d (want %d), the file has %d (own %d), look %d (want %d)", i, kHudSetKey[r], now[r], want, file, own[r], now[HUDR_LOOK], look); }
        }
    }
    CHECK(i == 600 && !bad && g_locks == 0, "600 random steps");
}
static void TestCursors(void)
{
    int v, i;
    // an ini from before v3.91: the hex decides, and shows its word
    Fresh("[HUD]\r\nStyle=Glass\r\nBeltColours=By Type\r\n");
    CHECK(HudRowGet(HUDR_WCUR) == 6 && HudRowGet(HUDR_ICUR) == 7 && HudCursorRgb(0) == 0xFFFFFF && HudCursorRgb(1) == 0x3C8CFF && HudRowOffers(HUDR_WCUR) == 8, "no key at all: White and Blue, as v3.90 drew them");
    Fresh("[HUD]\r\nStyle=Glass\r\nBeltColours=By Type\r\nWeaponColour=#E8303C\r\nItemColour=12AB34\r\n");
    CHECK(HudRowGet(HUDR_WCUR) == 3 && HudRowGet(HUDR_ICUR) == 8 && !strcmp(HudRowShown(HUDR_ICUR, 8), "Own") && HudCursorRgb(0) == 0xE8303C && HudCursorRgb(1) == 0x12AB34 && HudRowOffers(HUDR_ICUR) == 9 && HudRowOffers(HUDR_WCUR) == 8,
          "a hex by hand: Red is Red, 12AB34 is Own");
    CHECK(!strcmp(Ini("ItemCursor"), "(none)"), "reading adds no key");
    for (v = 0; v < 8; ++v) {
        HudRowSet(HUDR_ICUR, v, 1);
        CHECK(!strcmp(Ini("ItemCursor"), HudRowWord(HUDR_ICUR, v)) && !strcmp(Ini("ItemColour"), "12AB34") && HudCursorRgb(1) == kHudSetRgb[v], "%s: the word is saved, the hand-written hex stays", HudRowWord(HUDR_ICUR, v));
    }
    HudRowSet(HUDR_ICUR, 8, 1), Again();
    CHECK(HudRowGet(HUDR_ICUR) == 8 && HudCursorRgb(1) == 0x12AB34, "Own again: the same colour, after a start too");
    HudRowSet(HUDR_WCUR, 8, 1);
    CHECK(HudRowGet(HUDR_WCUR) == 3, "Own where the hex has a word: the word");
    WritePrivateProfileStringA("HUD", "ItemColour", "00FF01", g_iniPath), HudSetIniReread();
    CHECK(HudRowGet(HUDR_ICUR) == 8 && HudCursorRgb(1) == 0x00FF01, "the hex edited in play shows at once");
    HudRowSet(HUDR_BELT, 0, 1);
    for (i = HUDR_WCUR; i <= HUDR_ICUR; ++i) CHECK(HudRowWhy(i) && !strcmp(HudRowWhy(i), "Belt Colours is Stock."), "grey with Belt Colours Stock");
    CHECK(HudRowWhy(HUDR_LOOK) == NULL && HudRowWhy(HUDR_BELT) == NULL && strlen(HudRowWhy(HUDR_WCUR)) <= 40, "HUD Look is never grey");
    HudRowSet(HUDR_BELT, 1, 1), HudRowSet(HUDR_STYLE, 0, 1), HudRowSet(HUDR_BAR, 1, 1);  // v4.7.0 HDBAR
    CHECK(!HudRowWhy(HUDR_WCUR) && !HudRowWhy(HUDR_LOOK) && HudRowWhy(HUDR_COLOUR), "By Type: live, with HUD Style Stock too");
}
