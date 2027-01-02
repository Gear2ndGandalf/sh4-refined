// v3.86 U6: the HUD settings. Part 1: hudset_sim.h (words, defaults, parse, clamp, turn, grey, colours, hidden keys). Part 2:
// hudset.inc itself over a real ini file in test\out (the game-side functions it calls are stubs here): what is read, what is
// written and, above all, what is never written.
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static int g_checks, g_fail;
#define CHECK(c, ...) do { ++g_checks; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// ---------------------------------------------------------------- the stubs hudset.inc needs (sh4windowmod.c, gameplay.inc, layout.inc)
#include "../src/ol_words.h"
#include "../src/layout_sim.h"
static char g_iniPath[MAX_PATH], g_logLast[1024];
static int g_iniFallback, g_logs, g_notUnderstood, g_locks, g_snapOn, g_step = -1, g_stepSeen, g_buzz;
static void Log(const char *f, ...) { va_list a; va_start(a, f); vsprintf_s(g_logLast, sizeof g_logLast, f, a); va_end(a); ++g_logs; }
static int LogQuota(volatile LONG *n, LONG max) { return InterlockedIncrement(n) <= max; }
static void GpLock(void) { ++g_locks; }
static void GpUnlock(void) { --g_locks; }
static void IniNotUnderstood(const char *s, const char *k, const char *v, const char *keep) { (void)s, (void)k, (void)v, (void)keep; ++g_notUnderstood; }
static int GreyRowBuzz(void) { ++g_buzz; return 0; }
static int StepValue(int v, int count)  // g_step: -1 nothing pressed, 0 left, 1 right
{
    g_stepSeen = v;
    return g_step < 0 ? -1 : g_step ? (v + 1) % count : (v + count - 1) % count;
}
#define MSG_V66 31000
#define V365_BLANK_TEXT ((const BYTE *)"")
static void Encode(BYTE *out, int n, const char *s) { CHECK((int)strlen(s) + 4 <= n, "\"%s\" does not fit %d", s, n); strcpy_s((char *)out, n, s); }
static const DWORD *g_lpTable[LP_MAX];
static int g_lpCount[LP_MAX];
static void FillRow(DWORD *r, const void *in, const void *get, const DWORD *ids, int count, int label, const void *desc)
{
    r[0] = (DWORD)(ULONG_PTR)in, r[1] = (DWORD)(ULONG_PTR)get, r[2] = 0, r[3] = (DWORD)(ULONG_PTR)ids, r[4] = count, r[5] = label, r[6] = (DWORD)(ULONG_PTR)desc;
}
#include "../src/hudset.inc"

// ---------------------------------------------------------------- part 1
static void TestWords(void)
{
    static const int kStub[HUDR_N] = { 1, 0, 0, 0, 2, 0, 0, 1, 1, 1, 6, 7, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0 };  // the frozen contract's defaults  // v3.91 LOOK: + White, Blue, Own
    static const char *const kNew[HUDR_N] = { "Glass", "Pink", "Pink", "Pink", "100 %", "100 %", "Always", "On", "By Type", "Hand", "White", "Blue", "Own",
                                               "HD", "Glowing Frame", "Original", "Original", "Original", "100 %", "100 %", "Always", "Off" };  // v4.7.0 HDBAR
    int r, v, ok;
    for (r = 0; r < HUDR_N; ++r) {
        CHECK(kHudSetNew[r] == kStub[r] && !strcmp(HudRowWord(r, kHudSetNew[r]), kNew[r]), "row %d: a new install has %s", r, HudRowWord(r, kHudSetNew[r]));
        CHECK(HudRowCount(r) == kHudSetCount[r] && kHudSetCount[r] >= 2 && kHudSetCount[r] <= HUDSET_VMAX, "row %d: %d values", r, HudRowCount(r));
        for (v = 0; v < HUDSET_VMAX; ++v) CHECK((kHudSetWord[r][v] != NULL) == (v < kHudSetCount[r]), "row %d value %d: a word for each value, no more", r, v);
        for (v = 0; v < kHudSetCount[r]; ++v) {
            char up[40];
            CHECK(HudSetParse(r, HudRowWord(r, v), &ok) == v && ok, "row %d: \"%s\" reads back", r, HudRowWord(r, v));
            CHECK(strlen(HudRowWord(r, v)) <= 13, "\"%s\": 13 characters at most", HudRowWord(r, v));
            sprintf_s(up, sizeof up, "  %s ; a comment", HudRowWord(r, v));
            _strupr_s(up, sizeof up);
            CHECK(HudSetParse(r, up, &ok) == v && ok, "row %d: \"%s\" reads as %d", r, up, v);
            CHECK(HudSetTurn(r, HudSetTurn(r, v)) == v, "row %d value %d: the turn is its own inverse", r, v);
        }
        CHECK(HudSetParse(r, "Purple Haze", &ok) == kHudSetNew[r] && !ok, "row %d: an unknown word is the default", r);
        CHECK(HudSetParse(r, "", &ok) == kHudSetNew[r] && !ok && HudSetParse(r, NULL, &ok) == kHudSetNew[r] && !ok, "row %d: an empty value is the default", r);
        CHECK(HudSetClamp(r, -5) == 0 && HudSetClamp(r, 99) == kHudSetCount[r] - 1, "row %d clamps", r);
    }
    CHECK(kHudSetOld[HUDR_STYLE] == 0 && kHudSetOld[HUDR_BELT] == 0 && kHudSetOld[HUDR_EYE] == 0 && kHudSetOld[HUDR_SFX] == 0, "an old install: Stock, Stock, Eye");
    for (r = 0; r < HUDR_N; ++r)
        if (r != HUDR_STYLE && r != HUDR_BELT && r != HUDR_EYE && r != HUDR_SFX) CHECK(kHudSetOld[r] == kHudSetNew[r], "row %d: the same default in both", r);
    CHECK(HudRowCount(-1) == 0 && HudRowCount(HUDR_N) == 0 && !HudRowWord(-1, 0)[0] && !HudRowWord(HUDR_N, 0)[0] && HudSetParse(HUDR_N, "Glass", &ok) == 0, "no such row");
}
static void TestNumbers(void)
{
    static const struct { int r; const char *s; int v, ok; } kIn[] = {
        { HUDR_SIZE, "50", 0, 1 }, { HUDR_SIZE, "100%", 2, 1 }, { HUDR_SIZE, " 125 % ; x", 3, 1 }, { HUDR_SIZE, "200", 6, 1 }, { HUDR_SIZE, "110", 2, 1 },
        { HUDR_SIZE, "115", 3, 1 }, { HUDR_SIZE, "49", 2, 0 }, { HUDR_SIZE, "201", 2, 0 }, { HUDR_SIZE, "1000000", 2, 0 }, { HUDR_SIZE, "100x", 2, 0 },
        { HUDR_SIZE, "%", 2, 0 }, { HUDR_OPAC, "100", 0, 1 }, { HUDR_OPAC, "10", 9, 1 }, { HUDR_OPAC, "55", 4, 1 }, { HUDR_OPAC, "54 %", 5, 1 },
        { HUDR_OPAC, "9", 0, 0 }, { HUDR_OPAC, "101", 0, 0 }, { HUDR_OPAC, "-10", 0, 0 }, { HUDR_STYLE, "2", 1, 0 }, { HUDR_COLOUR, "Grey", 0, 0 } };
    int i, ok, v;
    for (i = 0; i < (int)(sizeof kIn / sizeof kIn[0]); ++i) {
        v = HudSetParse(kIn[i].r, kIn[i].s, &ok);
        CHECK(v == kIn[i].v && ok == kIn[i].ok, "row %d \"%s\": %d ok %d (want %d %d)", kIn[i].r, kIn[i].s, v, ok, kIn[i].v, kIn[i].ok);
    }
    for (v = 0; v < 7; ++v) CHECK(HudSetPct(HUDR_SIZE, v) == atoi(HudRowWord(HUDR_SIZE, v)), "Size %d is %d %%", v, HudSetPct(HUDR_SIZE, v));
    for (v = 0; v < 10; ++v) CHECK(HudSetPct(HUDR_OPAC, v) == atoi(HudRowWord(HUDR_OPAC, v)), "Opacity %d is %d %%", v, HudSetPct(HUDR_OPAC, v));
    CHECK(HudSizeMul(2) == 1.0f && HudSizeMul(0) == 0.5f && HudSizeMul(6) == 2.0f && HudOpacMul(0) == 1.0f && HudOpacMul(9) > 0.099f && HudOpacMul(9) < 0.101f, "the multipliers");
}
static void TestGreyAndColours(void)
{
    static const char kNeeds[HUDR_N + 1] = "0111111100000011111111";  // Style, 3 colours, Size, Opacity, Charge, Regen; not Belt Colours, Examine Icon
    int r, s;
    for (r = 0; r < HUDR_N; ++r)
        for (s = 0; s < 5; ++s) {
            CHECK(HudSetGrey(r, s, 1) == (s == 0 && (kNeeds[r] == '1' || r == HUDR_SFX)), "row %d with style %d: grey %d", r, s, HudSetGrey(r, s, 1));
            CHECK(!HudSetGrey(r, s, 0), "row %d with style %d and Health Bar HD: live", r, s);  // v4.7.0 HDBAR
            CHECK((HudSetWhy(r, s, 1, 0) == 3) == (s != 0 && (r == HUDR_BAR || r == HUDR_SFX)), "row %d with style %d: only Stock's", r, s);
        }
    CHECK(!HudSetGrey(-1, 0, 1) && !HudSetGrey(HUDR_N, 0, 1), "no such row is not grey");
    for (s = 0; s < 6; ++s) {
        const unsigned t = GrTextBgr(kHudSetRgb[s]);
        const int R = t & 0xFF, G = t >> 8 & 0xFF, B = t >> 16 & 0xFF;
        CHECK(!(t & 0xFF808080) && R == (int)(kHudSetRgb[s] >> 16) / 2 && G == (int)(kHudSetRgb[s] >> 8 & 0xFF) / 2 && B == (int)(kHudSetRgb[s] & 0xFF) / 2,
              "%s: %06X -> %06X", HudRowWord(HUDR_COLOUR, s), kHudSetRgb[s], t);
        if (s == 1) CHECK(B > R, "Cyan is blue, not red");
        if (s == 2 || s == 3 || s == 0) CHECK(R > B, "%s is red, not blue", HudRowWord(HUDR_COLOUR, s));
        if (s == 4) CHECK(G > R && G > B, "Green is green");
    }
}
static void TestHidden(void)
{
    static const struct { int k; const char *s; int ok; const char *back; } kIn[] = {
        { HUDH_X, "24", 1, "24" }, { HUDH_X, "120.5", 1, "120.50" }, { HUDH_X, "-5", 1, "0" }, { HUDH_X, "9999", 1, "800" }, { HUDH_X, "left", 0, "24" },
        { HUDH_Y, " 300 ; low", 1, "300" }, { HUDH_Y, "1e9", 0, "24" }, { HUDH_Y, "nan", 0, "24" }, { HUDH_BRIGHT, "85", 1, "85" }, { HUDH_BRIGHT, "85 %", 1, "85" },
        { HUDH_BRIGHT, "5", 1, "20" }, { HUDH_PULSE, "0", 1, "0" }, { HUDH_PULSE, "Off", 1, "0" }, { HUDH_PULSE, "On", 1, "1" }, { HUDH_PULSE, "maybe", 0, "1" },
        { HUDH_CURSEX, "400", 1, "400" }, { HUDH_CURSEY, "60", 1, "60" }, { HUDH_CURSESIZE, "150", 1, "150" }, { HUDH_CURSESIZE, "10", 1, "50" },
        { HUDH_WEAPON, "ff8000", 1, "FF8000" }, { HUDH_ITEM, "#102030", 1, "102030" }, { HUDH_ITEM, "0x0000ff ; blue", 1, "0000FF" }, { HUDH_ITEM, "FFF", 0, "3C8CFF" },
        { HUDH_WEAPON, "FF80001", 0, "FFFFFF" }, { HUDH_WEAPON, "", 0, "FFFFFF" } };
    HudHidden h, d;
    char b[32];
    int i, k;
    HudHidDefault(&d);
    CHECK(d.x == 24 && d.y == 24 && d.bright > 0.69f && d.bright < 0.71f && d.pulse == 1 && d.curseX == 452 && d.curseY == 42 && d.curseSize == 1.0f && d.weaponRgb == 0xFFFFFF &&
          d.itemRgb == 0x3C8CFF && d.keysFound == 0, "the hidden defaults are Playable Eileen's");
    CHECK(!memcmp(&d, &g_hstHid[0], sizeof d), "hudset.inc starts with the same defaults");
    for (i = 0; i < (int)(sizeof kIn / sizeof kIn[0]); ++i) {
        int ok;
        HudHidDefault(&h);
        ok = HudHidParse(&h, kIn[i].k, kIn[i].s);
        HudHidFormat(&h, kIn[i].k, b, sizeof b);
        CHECK(ok == kIn[i].ok && !strcmp(b, kIn[i].back), "%s=\"%s\": ok %d, %s (want %d, %s)", kHudHidKey[kIn[i].k], kIn[i].s, ok, b, kIn[i].ok, kIn[i].back);
        for (k = 0; k < HUDH_N; ++k)
            if (k != kIn[i].k) CHECK(HudHidSame(&h, &d, k), "%s left alone", kHudHidKey[k]);
    }
    for (k = 0; k < HUDH_N; ++k) {  // what is written reads back
        HudHidden q;
        HudHidDefault(&h), HudHidDefault(&q);
        h.x = 100, h.y = 50, h.bright = 0.45f, h.pulse = 0, h.curseX = 60, h.curseY = 70, h.curseSize = 1.25f, h.weaponRgb = 0x123456, h.itemRgb = 0xABCDEF;
        HudHidFormat(&h, k, b, sizeof b);
        CHECK(HudHidParse(&q, k, b) && HudHidSame(&h, &q, k) && !HudHidSame(&h, &d, k), "%s=%s reads back", kHudHidKey[k], b);
    }
    h.x = -50, h.y = 5000, h.bright = 9, h.curseSize = 0, h.weaponRgb = 0xFF123456;
    HudHidClamp(&h);
    CHECK(h.x == 0 && h.y == 448 && h.bright == 1.0f && h.curseSize == 0.5f && h.weaponRgb == 0x123456, "a struct from outside is clamped");
}

// ---------------------------------------------------------------- part 2: hudset.inc over a file
static char g_file[8192];
static int FileRead(void)
{
    FILE *f;
    size_t n;
    if (fopen_s(&f, g_iniPath, "rb")) return -1;
    n = fread(g_file, 1, sizeof g_file - 1, f);
    fclose(f);
    g_file[n] = 0;
    return (int)n;
}
static void Fresh(const char *text)  // a new start with this ini (NULL = none)
{
    int r;
    HudHidden d;
    WritePrivateProfileStringA(NULL, NULL, NULL, g_iniPath);
    DeleteFileA(g_iniPath);
    if (text) {
        FILE *f;
        if (!fopen_s(&f, g_iniPath, "wb")) fputs(text, f), fclose(f);
    }
    HudHidDefault(&d);
    for (r = 0; r < HUDR_N; ++r) g_hst[r] = kHudSetOld[r], g_hstSnap[r] = 0, g_hstUnsaved[r] = 0;
    g_hstHid[0] = d, g_hstHidAt = 0, g_hstRead = 0, g_hstHidUnsaved = 0, g_notUnderstood = 0, g_iniFallback = 0, g_snapOn = 0, g_step = -1, g_buzz = 0;
    HudSetInit();
}
static const char *Ini(const char *key)
{
    static char b[64];
    GetPrivateProfileStringA(strcmp(key, "HealthBar") ? "HUD" : "HDPictures", key, "(none)", b, sizeof b, g_iniPath);
    return b;
}
static void TestLoad(void)
{
    static const char kOldIni[] = "; my notes\r\n[Window]\r\nBorderless=1\r\n\r\n[Gameplay]\r\nCurseMeter=Companion\r\n";
    static const char kNewIni[] = "[HUD]\r\nStyle=Glass\r\nColour=Pink\r\nColourLine=Pink\r\nColourRing=Pink\r\nSize=100 %\r\nOpacity=100 %\r\nChargeRing=Always\r\n"
                                  "RegenEffect=On\r\nBeltColours=By Type\r\nExamineIcon=Hand\r\nWeaponCursor=White\r\nItemCursor=Blue\r\nLook=Own\r\n"
                                  "StockCharge=Glowing Frame\r\nStockColour=Original\r\nStockColourLine=Original\r\nStockColourRing=Original\r\nStockSize=100 %\r\n"
                                  "StockOpacity=100 %\r\nStockChargeRing=Always\r\nStockRegenEffect=Off\r\n\r\n[HDPictures]\r\nHealthBar=HD\r\n";
    static const char kOdd[] = "[HUD]\r\nStyle=Vellum\r\nColour=silver\r\nSize=140\r\nX=100\r\nItemColour=zz\r\n";
    int r;
    Fresh(kOldIni);
    CHECK(HudHiddenNow()->keysFound == 0 && HudRowGet(HUDR_STYLE) == 0 && HudRowGet(HUDR_BELT) == 0 && HudRowGet(HUDR_EYE) == 0 && HudRowGet(HUDR_SIZE) == 2,
          "an ini without [HUD]: keysFound 0, the old look");
    HudSetIniReread();
    CHECK(FileRead() == (int)sizeof kOldIni - 1 && !strcmp(g_file, kOldIni), "an ini without [HUD]: not a byte of it changed");
    Fresh(kNewIni);
    for (r = 0; r < HUDR_N; ++r) CHECK(HudRowGet(r) == kHudSetNew[r], "a new ini: row %d is %d", r, HudRowGet(r));
    CHECK(HudHiddenNow()->keysFound == HUDR_N - 1 && g_notUnderstood == 0 && FileRead() >= 0 && !strcmp(g_file, kNewIni), "a new ini: every key, nothing written");
    Fresh(kOdd);
    CHECK(HudRowGet(HUDR_STYLE) == 1 && HudRowGet(HUDR_COLOUR) == 5 && HudRowGet(HUDR_SIZE) == 4 && HudRowGet(HUDR_BELT) == 0 && HudRowGet(HUDR_EYE) == 0 &&
              HudRowGet(HUDR_REGEN) == 1, "an odd ini: unknown word = the default, a missing key = today's look");
    CHECK(HudHiddenNow()->keysFound == 5 && HudHiddenNow()->x == 100.0f && HudHiddenNow()->itemRgb == 0x3C8CFF && g_notUnderstood == 2, "hidden keys: found %d, not understood %d",
          HudHiddenNow()->keysFound, g_notUnderstood);
    CHECK(FileRead() >= 0 && !strcmp(g_file, kOdd), "an unknown word is not rewritten");
    Fresh(NULL);
    CHECK(HudHiddenNow()->keysFound == 0 && FileRead() < 0, "no ini at all: none is made here");
    g_hstRead = 0, g_iniFallback = 1;
    HudSetInit();
    for (r = 0; r < HUDR_N; ++r) CHECK(HudRowGet(r) == kHudSetNew[r], "an ini that could not be written: the new defaults (row %d)", r);
    HudRowSet(HUDR_STYLE, 4, 1);
    CHECK(HudRowGet(HUDR_STYLE) == 4 && FileRead() < 0 && HudHiddenNow()->keysFound == HUDR_N, "then a change is live only, and nobody imports");
}
static void TestSet(void)
{
    static const int kUser[HUDR_N] = { 4, 3, 5, 5, 2, 0, 0, 2, 1, 1, 6, 8, 0, 1, 2, 1, 2, 3, 4, 5, 1, 1 };  // Flat, Red, Silver, Silver, drip Always (a mixed Playable Eileen setup)
    HudHidden h;
    int r;
    Fresh("[Window]\r\nBorderless=1\r\n");
    HudRowSet(HUDR_STYLE, 0, 1);
    CHECK(!strcmp(Ini("Style"), "Stock"), "save 1 writes the key even when the value is unchanged (%s)", Ini("Style"));
    HudRowSet(HUDR_COLOUR, 3, 0);
    CHECK(HudRowGet(HUDR_COLOUR) == 3 && !strcmp(Ini("Colour"), "(none)"), "save 0 is live only");
    HudRowSet(HUDR_SIZE, 99, 1);
    CHECK(HudRowGet(HUDR_SIZE) == 6 && !strcmp(Ini("Size"), "200 %"), "clamped: %s", Ini("Size"));
    HudRowSet(-1, 1, 1), HudRowSet(HUDR_N, 1, 1);
    CHECK(HudRowGet(-1) == 0 && HudRowGet(HUDR_N) == 0, "no such row");
    CHECK(g_locks == 0, "every lock is left");
    // the import: all rows, the hidden keys that differ from the default
    Fresh("[Window]\r\nBorderless=1\r\n");
    HudHidDefault(&h);
    h.y = 60, h.itemRgb = 0x00FF00;
    HudSetAll(kUser, &h, 1);
    for (r = 0; r < HUDR_N; ++r) CHECK(HudRowGet(r) == kUser[r] && !strcmp(Ini(kHudSetKey[r]), HudRowWord(r, kUser[r])), "import: %s=%s", kHudSetKey[r], Ini(kHudSetKey[r]));
    CHECK(!strcmp(Ini("Y"), "60") && !strcmp(Ini("ItemColour"), "00FF00") && !strcmp(Ini("X"), "(none)") && !strcmp(Ini("CurseSize"), "(none)"), "import: only the hidden keys that differ");
    CHECK(HudHiddenNow()->keysFound == HUDR_N && HudHiddenNow()->y == 60.0f, "after the import keysFound says it is done");
    g_hstRead = 0;
    HudSetInit();  // the next start reads the same
    for (r = 0; r < HUDR_N; ++r) CHECK(HudRowGet(r) == kUser[r], "the next start: row %d", r);
    CHECK(HudHiddenNow()->keysFound == HUDR_N - 1 + 2 && HudHiddenNow()->y == 60.0f && HudHiddenNow()->itemRgb == 0x00FF00, "the next start: the hidden keys");
    // back to the default: a key that is in the ini is written, not left with the old value
    HudHidDefault(&h);
    HudSetAll(NULL, &h, 1);
    CHECK(!strcmp(Ini("Y"), "24") && !strcmp(Ini("X"), "(none)"), "a hidden key that is there follows (Y=%s)", Ini("Y"));
    CHECK(g_locks == 0, "every lock is left");
}
static void TestReread(void)
{
    Fresh("[HUD]\r\nStyle=Glass\r\nSize=100 %\r\nBeltColours=By Type\r\n");
    g_snapOn = 1;
    HstSnapshot();
    WritePrivateProfileStringA("HUD", "Style", "Flat", g_iniPath);
    WritePrivateProfileStringA("HUD", "Size", "huge", g_iniPath);
    WritePrivateProfileStringA("HUD", "BeltColours", NULL, g_iniPath);
    WritePrivateProfileStringA("HUD", "Brightness", "100", g_iniPath);
    HudSetIniReread();
    CHECK(HudRowGet(HUDR_STYLE) == 4 && HudRowGet(HUDR_SIZE) == 2 && HudRowGet(HUDR_BELT) == 1 && HudHiddenNow()->bright == 1.0f, "an edit outside: a new word is taken, a wrong or missing one keeps the value");
    CHECK(!HstChanged(), "an edit outside is not a change of the menu's");
    HudRowSet(HUDR_CHARGE, 2, 1);
    CHECK(HstChanged() && HstRowChanged(HUDR_CHARGE) && !HstRowChanged(HUDR_STYLE), "a menu change is one");
    HstDiscard();
    CHECK(HudRowGet(HUDR_CHARGE) == 0 && !strcmp(Ini("ChargeRing"), "Always") && !HstChanged(), "\"No\" at the exit puts it back, in the ini too");
}
#include "hudlook_part.h"  // v3.91 LOOK: HUD Look and the player's own values, the two cursor rows
typedef int(__cdecl *In2)(BYTE *, int);
typedef int(__cdecl *Fn0T)(void);
static void TestRows(void)
{
    static const char *const kLine[HUDR_BAR] = { OLW_HUD_HUD_STYLE_D, OLW_HUDCOLOURS_HEALTH_D, OLW_HUDCOLOURS_OUTLINE_D, OLW_HUDCOLOURS_RING_D, OLW_HUD_SIZE_D, OLW_HUD_OPACITY_D,
                                               OLW_HUD_CHARGE_RING_D, OLW_HUD_REGEN_EFFECT_D, OLW_HUDCOLOURS_BELT_COLOURS_D, OLW_HUD_EXAMINE_ICON_D,
                                               OLW_HUDCOLOURS_WEAPON_CURSOR_D, OLW_HUDCOLOURS_ITEM_CURSOR_D, OLW_HUD_HUD_LOOK_D };
    static DWORD t[2][11 * 7];
    static const int kHud[] = { HUDR_STYLE, HUDR_SIZE, HUDR_OPAC, HUDR_CHARGE, HUDR_REGEN, HUDR_EYE, HUDR_LOOK }, kCol[] = { HUDR_COLOUR, HUDR_LINE, HUDR_RING, HUDR_BELT, HUDR_WCUR, HUDR_ICUR };
    int i, p, v;
    DWORD rgb;
    Fresh("[HUD]\r\nStyle=Stock\r\nColour=Cyan\r\n[HDPictures]\r\nHealthBar=Original\r\n");
    for (i = 0; i < 7; ++i) HstFillRow(kHud[i], t[0] + 7 * i, 100 + i);
    for (i = 0; i < 6; ++i) HstFillRow(kCol[i], t[1] + 7 * i, 200 + i);
    g_lpTable[LP_HUD] = t[0], g_lpCount[LP_HUD] = 7, g_lpTable[LP_HUDCOL] = t[1], g_lpCount[LP_HUDCOL] = 6;
    for (p = 0; p < 2; ++p)
        for (i = 0; i < (p ? 6 : 7); ++i) {
            const int r = p ? kCol[i] : kHud[i], page = p ? LP_HUDCOL : LP_HUD;
            const DWORD *const rec = t[p] + 7 * i;
            HudRowSet(HUDR_STYLE, 1, 0);          // v4.7.0 HDBAR: (with Stock the row stands for Stock's own)
            CHECK(HstRowAt(page, i) == r && (int)rec[4] == HudRowCount(r) + HudSetIsColour(r) && ((Fn0T)(ULONG_PTR)rec[1])() == (r == HUDR_CHARGE ? 2 - HudRowGet(r) : HudRowGet(r)), "page %d row %d is row %d", page, i, r);
            HudRowSet(HUDR_STYLE, 0, 0);
            for (v = 0; v < HudRowCount(r); ++v) {  // v3.90 HUD (the user, 2026-12-25): Charge Ring reads Off, Charging, On and Regen Effect Off, Healing, On; the ini's words are as before
                static const char *const kSay[2][3] = { { "Off", "Charging", "On" }, { "Off", "Healing", "On" } };
                CHECK(!strcmp((const char *)HudSetText((int)((const DWORD *)(ULONG_PTR)rec[3])[v]), r == HUDR_CHARGE ? kSay[0][v] : r == HUDR_REGEN ? kSay[1][v] : HudRowWord(r, v)), "row %d value %d: its text", r, v);
            }
            CHECK(HstLkGrey(page, i) == HudSetNeedsStyle(r), "row %d grey with Stock", r);
            CHECK(!strcmp((const char *)HudSetText(((Fn0T)(ULONG_PTR)rec[6])()), HudSetNeedsStyle(r) ? "Needs Health Bar HD." : kLine[r]), "row %d: its line with Stock", r);
            g_step = 1, g_buzz = 0;
            v = HudRowGet(r);
            if (HudSetNeedsStyle(r)) {
                ((In2)(ULONG_PTR)rec[0])(NULL, 0);
                CHECK(HudRowGet(r) == v && g_buzz == 1 && !strcmp(Ini(kHudSetKey[r]), r == HUDR_COLOUR ? "Cyan" : "(none)"), "row %d: a grey row buzzes and changes nothing", r);
            }
            HudRowSet(HUDR_STYLE, 1, 0);
            v = HudRowGet(r);
            CHECK(!HstLkGrey(page, i) && !strcmp((const char *)HudSetText(((Fn0T)(ULONG_PTR)rec[6])()), kLine[r]), "row %d live with Glass", r);
            ((In2)(ULONG_PTR)rec[0])(NULL, 0);
            CHECK(HudRowGet(r) == HudSetTurn(r, (HudSetTurn(r, v) + 1) % HudRowOffers(r)) && !strcmp(Ini(kHudSetKey[r]), HudRowWord(r, HudRowGet(r))), "row %d: Right steps and saves (%s)", r, Ini(kHudSetKey[r]));
            HudRowSet(HUDR_STYLE, 0, 0);
            if (r == HUDR_LOOK) Fresh("[HUD]\r\nStyle=Stock\r\nColour=Cyan\r\n[HDPictures]\r\nHealthBar=Original\r\n");  // (a look ended by hand writes seven keys)
        }
    HudRowSet(HUDR_STYLE, 1, 0), HudRowSet(HUDR_OPAC, 5, 0);
    g_step = 1, ((In2)(ULONG_PTR)t[0][7 * 2])(NULL, 0);
    CHECK(HudRowGet(HUDR_OPAC) == 4, "Right raises Opacity: 50 %% -> %s", HudRowWord(HUDR_OPAC, HudRowGet(HUDR_OPAC)));
    {   // v3.90 HUD: Right goes Off, Charging, On (Regen Effect: Off, Healing, On) and saves the words the ini always had
        static const char *const kIni[2][3] = { { "Off", "Charging", "Always" }, { "Off", "On", "Always" } };
        static const int kRow[2] = { 3, 4 }, kOff[2] = { 2, 0 };
        for (p = 0; p < 2; ++p) for (HudRowSet(kHud[kRow[p]], kOff[p], 0), v = 1; v < 4; ++v) {
            g_step = 1, ((In2)(ULONG_PTR)t[0][7 * kRow[p]])(NULL, 0);
            CHECK(((Fn0T)(ULONG_PTR)t[0][7 * kRow[p] + 1])() == v % 3 && !strcmp(Ini(kHudSetKey[kHud[kRow[p]]]), kIni[p][v % 3]), "row %d, %d steps right of Off: the ini says %s", kHud[kRow[p]], v, Ini(kHudSetKey[kHud[kRow[p]]]));
        }
    }
    HudRowSet(HUDR_COLOUR, 1, 0);
    CHECK(HstWordRgb(LP_HUDCOL, 0, &rgb) && rgb == GrTextBgr(0x9FF0FF) && !HstWordRgb(LP_HUDCOL, 3, &rgb) && !HstWordRgb(LP_HUD, 0, &rgb) && !HstWordRgb(LP_HUDCOL, 9, &rgb) &&
          !HstWordRgb(-1, 0, &rgb), "the colour word's colour: only the three colour rows");
    CHECK(HstRowAt(LP_MAX, 0) == -1 && HstRowAt(LP_HUD, 7) == -1 && HstRowAt(LP_SOUND, 0) == -1 && !HstLkGrey(LP_SOUND, 0), "no such row");
}
// v4.7.0 HDBAR: with HUD Style Stock and Health Bar HD the seven rows are Stock's own: other keys, a list with Original, nothing spills either way
static void TestStock(void)
{
    static DWORD t[5 * 7];
    static const int kR[5] = { HUDR_COLOUR, HUDR_RING, HUDR_OPAC, HUDR_BAR, HUDR_SFX };
    DWORD rgb = 0;
    int i;
    Fresh("[HUD]\r\nStyle=Stock\r\nColour=Cyan\r\n");
    CHECK(HudRowGet(HUDR_BAR) == 0 && HudRowGet(HUDR_SFX) == 0 && HudRowGet(HUDR_SCOL) == 0 && HudRowGet(HUDR_SSIZE) == 2 && HudRowGet(HUDR_SREGEN) == 0, "an ini from before: HD, no effect, the game's look");
    for (i = 0; i < 5; ++i) HstFillRow(kR[i], t + 7 * i, 300 + i);
    g_lpTable[LP_HUDCOL] = t, g_lpCount[LP_HUDCOL] = 5;
    for (i = 0; i < 5; ++i) CHECK(HstRowAt(LP_HUDCOL, i) == kR[i] && !HstLkGrey(LP_HUDCOL, i), "row %d is live with Stock and HD", kR[i]);
#define GETR(i) ((Fn0T)(ULONG_PTR)t[7 * (i) + 1])()
#define STEP(i, d) (g_step = (d), ((In2)(ULONG_PTR)t[7 * (i)])(NULL, 0))
#define WORD(i) ((const char *)HudSetText((int)((const DWORD *)(ULONG_PTR)t[7 * (i) + 3])[GETR(i)]))
    CHECK(GETR(0) == 6 && !strcmp(WORD(0), "Original") && !HstWordRgb(LP_HUDCOL, 0, &rgb), "Health says Original (%s)", WORD(0));
    STEP(0, 1);
    CHECK(GETR(0) == 0 && !strcmp(WORD(0), "Pink") && !strcmp(Ini("StockColour"), "Pink") && !strcmp(Ini("Colour"), "Cyan") && HudRowGet(HUDR_COLOUR) == 1, "a step: Pink, under its own key");
    CHECK(HstWordRgb(LP_HUDCOL, 0, &rgb) && rgb == GrTextBgr(0xEC78AA), "its word has the bar's pink");
    STEP(2, 1);  // (from 100 % on: round to 10 %)
    CHECK(!strcmp(WORD(2), "10 %") && !strcmp(Ini("StockOpacity"), "10 %") && !strcmp(Ini("Opacity"), "(none)"), "Opacity: %s", WORD(2));
    STEP(4, 1);
    CHECK(!strcmp(WORD(4), "Glowing Frame") && !strcmp(Ini("StockCharge"), "Glowing Frame"), "Charge Effect: %s", WORD(4));
    HudRowSet(HUDR_STYLE, 1, 1);
    CHECK(GETR(0) == 1 && !strcmp(WORD(0), "Cyan") && HstWordRgb(LP_HUDCOL, 0, &rgb) && rgb == GrTextBgr(0x9FF0FF), "with Glass: the plus's Cyan");
    CHECK(HstLkGrey(LP_HUDCOL, 3) && HstLkGrey(LP_HUDCOL, 4) && !strcmp((const char *)HudSetText(((Fn0T)(ULONG_PTR)t[7 * 4 + 6])()), "Only with HUD Style Stock."), "Health Bar and Charge Effect are grey then");
    STEP(0, 1);
    CHECK(!strcmp(Ini("Colour"), "Gold") && !strcmp(Ini("StockColour"), "Pink"), "a step there leaves Stock's alone");
    HudRowSet(HUDR_STYLE, 0, 1), STEP(3, 1);
    CHECK(!strcmp(Ini("HealthBar"), "Original") && HstLkGrey(LP_HUDCOL, 0) && HstLkGrey(LP_HUDCOL, 4) && !HstLkGrey(LP_HUDCOL, 3), "Health Bar Original: the colours and the effect are grey");
    HudSetIniReread();
    CHECK(HudRowGet(HUDR_BAR) == 1 && HudRowGet(HUDR_SCOL) == 1, "the file says the same");
#undef GETR
#undef STEP
#undef WORD
}
// The ini template in sh4windowmod.c, read as text: WriteIni writes only the keys of a section that kIniSections lists, so a key whose
// section is missing there never reaches a new install's file (and [HUD] would then read as an old install's).
static void TestTemplate(void)
{
    static char src[1 << 20];
    static char secs[64][32];
    FILE *f;
    size_t n;
    int nsec = 0, r, keys = 0, hud = 0;
    char *p, *end, s[32], k[48], d[64];
    if (fopen_s(&f, "..\\src\\sh4windowmod.c", "rb")) {
        CHECK(0, "src\\sh4windowmod.c does not open");
        return;
    }
    n = fread(src, 1, sizeof src - 1, f);
    fclose(f);
    CHECK(n < sizeof src - 1, "the source fits the buffer");
    src[n] = 0;
    p = strstr(src, "} kIniSections[] = {"), end = p ? strstr(p, "\n};") : NULL;
    CHECK(p && end, "kIniSections is there");
    if (!p || !end) return;
    while ((p = strstr(p, "\n    { \"")) != NULL && p < end && nsec < 64) {
        p += 8;
        if (sscanf_s(p, "%31[^\"]", s, (unsigned)sizeof s) == 1) strcpy_s(secs[nsec++], sizeof secs[0], s);
    }
    p = strstr(src, "kIniKeys[] = {"), end = p ? strstr(p, "\n};") : NULL;
    CHECK(p && end && nsec >= 15, "kIniKeys is there, %d sections", nsec);
    if (!p || !end) return;
    while ((p = strstr(p, "\n    { \"")) != NULL && p < end) {
        int i, found = 0;
        p += 8;
        d[0] = 0;
        if (sscanf_s(p, "%31[^\"]\", \"%47[^\"]\", \"%63[^\"]", s, (unsigned)sizeof s, k, (unsigned)sizeof k, d, (unsigned)sizeof d) < 2) continue;
        ++keys;
        for (i = 0; i < nsec; ++i) found |= !strcmp(secs[i], s);
        CHECK(found, "[%s] %s: kIniSections has no [%s], so a new ini never gets this key", s, k, s);
        if (strcmp(s, "HUD") && (strcmp(s, "HDPictures") || strcmp(k, "HealthBar"))) continue;  // (v4.8.0 HDPIC: the other four of [HDPictures]: hdpics.inc)
        ++hud;
        for (r = 0; r < HUDR_N; ++r)
            if (!strcmp(kHudSetKey[r], k)) break;
        CHECK(r < HUDR_N && !strcmp(d, HudRowWord(r, kHudSetNew[r])), "[HUD] %s: the template says %s", k, d);
    }
    CHECK(keys > 150 && hud == HUDR_N, "%d keys read, %d of [HUD]", keys, hud);
}
int main(void)
{
    GetFullPathNameA("out\\hudset_test.ini", sizeof g_iniPath, g_iniPath, NULL);
    TestHidden();
    TestWords();
    TestNumbers();
    TestGreyAndColours();
    TestLoad();
    TestSet();
    TestReread();
    TestLookKeeps();
    TestLookByHand();
    TestLookFile();
    TestLookRandom();
    TestCursors();
    TestRows();
    TestStock();
    TestTemplate();
    DeleteFileA(g_iniPath);
    printf("hudset_test: %d checks, %d failed\n", g_checks, g_fail);
    return g_fail != 0;
}
