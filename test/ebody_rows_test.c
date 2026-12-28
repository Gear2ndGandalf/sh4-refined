// v3.94.0 MENU: src\ebody_rows_sim.h and src\ebody_rows.inc over real ini files (in test\out) with the game's calls stubbed.
// Build and run: test\build_ebody_rows_test.cmd
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include "../src/ol_words.h"
#include "../src/ebody_env.h"
#include "../src/ebody_rows_sim.h"
#include "../src/r302_sim.h"     // v3.98.0 MOVE
#include "../src/earm_sim.h"      // v3.98.0 JOIN
#include "../src/emove_sim.h"

static char g_iniPath[MAX_PATH], g_r3PeIni[MAX_PATH];
static int g_iniFallback, g_iniCreated, g_snapOn, g_logs, g_buzz, g_press;  // g_press: -1 left, 1 right, 0 none
static HMODULE g_r3Pe;
static DWORD g_r3PeVer = (1u << 16) | 45u;  // v3.98.0 ARM, MOVE
static R3PeYield g_yield; static const R3PeYield *g_r3Yield = &g_yield;  // v3.98.0 MOVE
static LONG g_taken = 48;  // v3.98.0 JOIN: which of the bits 16 and 32 are ours
static void Log(const char *fmt, ...) { (void)fmt; ++g_logs; }
static int GreyRowBuzz(void) { if (g_press) ++g_buzz; return 0; }
static int StepValue(int v, int count) { return g_press ? (v + count + g_press) % count : -1; }
static const char *g_words[128];
static int g_wordN = 1;
static int Ol4Add(const char *s) { g_words[g_wordN] = s; return g_wordN++; }
static int g_rowCount[EY_UI_N], g_rowN;
static void FillRow(DWORD *t, const void *in, const void *get, const DWORD *ids, int count, int label, const void *desc)
{
    t[0] = (DWORD)(ULONG_PTR)in, t[1] = (DWORD)(ULONG_PTR)get, t[2] = (DWORD)(ULONG_PTR)ids, t[3] = count, t[4] = label;
    t[5] = 0, t[6] = (DWORD)(ULONG_PTR)desc;
    g_rowCount[g_rowN++] = count;
}
#include "../src/ebody_rows.inc"
static LONG EaTaken(void) { return g_taken & 16; }  // v3.98.0 ARM
static LONG EvTaken(void) { return g_taken & 32; }  // v3.98.0 MOVE

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void Write(const char *path, const char *text)
{
    FILE *f = NULL;
    fopen_s(&f, path, "wb");
    if (f) fputs(text, f), fclose(f);
}
static const char *Read(const char *path, const char *key)
{
    static char b[64];
    GetPrivateProfileStringA("Room302", key, "-", b, sizeof b, path);
    return b;
}
static void Fresh(const char *ours, const char *pe)
{
    DeleteFileA(g_iniPath), DeleteFileA(g_r3PeIni);
    Write(g_iniPath, ours);
    if (pe) Write(g_r3PeIni, pe);
    WritePrivateProfileStringA(NULL, NULL, NULL, g_iniPath), WritePrivateProfileStringA(NULL, NULL, NULL, g_r3PeIni);
    g_eyRead = g_eyCopied = 0, g_snapOn = 0, g_iniFallback = g_iniCreated = 0, g_ebHost = EB_HOST_US;
    memset(g_eySaid, 0, sizeof g_eySaid);
}
static void Press(int k, int dir) { g_press = dir; EyStep(k); g_press = 0; }

int main(void)
{
    static const struct { int k; const char *text; int r; float v; } kParse[] = {
        { EYK_EYE, "317", 1, 317 }, { EYK_EYE, " 302 ", 1, 302 }, { EYK_EYE, "0", 1, 0 }, { EYK_EYE, "-4", 0, 0 },
        { EYK_EYE, "150", 0, 200 }, { EYK_EYE, "900", 0, 400 }, { EYK_EYE, "abc", -1, 322 }, { EYK_EYE, "", -1, 322 },
        { EYK_EYE, "nan", -1, 322 }, { EYK_EYE, "1e999", -1, 322 }, { EYK_EYE, "32x", -1, 322 }, { EYK_AHEAD, "-60", 0, -40 },
        { EYK_AHEAD, "99", 0, 80 }, { EYK_FEEL, "0,5", 1, 0.5f }, { EYK_FEEL, "3", 0, 2 }, { EYK_FOLLOW, "2", 0, 1 },
        { EYK_DOWN, "-99", 0, -40 }, { EYK_DOWN, "99", 0, 60 }, { EYK_NEAR, "0", 1, 0 }, { EYK_NEAR, "1", 0, 2 },
        { EYK_NEAR, "70", 0, 50 }, { EYK_PLAYBACK, "0", 0, 0.1f }, { EYK_PLAYBACK, "9", 0, 3 }, { EYK_BODY, "2", 0, 1 },
        { EYK_SIDESTEP, "0", 1, 0 } };
    static DWORD table[(EY_UI_N + 3) * 7];
    char dir[MAX_PATH], before[512], after[512];
    FILE *f;
    size_t nb, na;
    float v;
    int i, k, ex;

    CreateDirectoryA("out", NULL);
    GetFullPathNameA("out", MAX_PATH, dir, NULL);
    sprintf_s(g_iniPath, MAX_PATH, "%s\\ey_ours.ini", dir);
    sprintf_s(g_r3PeIni, MAX_PATH, "%s\\ey_pe.ini", dir);

    // ---- the lists and the numbers
    for (k = 0; k < EY_UI_N; ++k)
        for (i = 0; i < kEyCount[k]; ++i)
            CHECK(EyIndex(k, EyListVal(k, i), &ex) == i && ex && (!i || EyListVal(k, i) > EyListVal(k, i - 1)), "list %d/%d", k, i);
    CHECK(EyIndex(EYK_EYE, 302, &ex) == 3 && ex && EyIndex(EYK_EYE, 322, &ex) == 5 && ex, "302 and 322 are on the Eye Height row");
    CHECK(EyListVal(EYK_EYE, 1) == 282 && EyListVal(EYK_EYE, EY_EYE_N - 1) == 360 && EyListVal(EYK_AHEAD, EY_AHEAD_N - 1) == 40 &&
          EyListVal(EYK_FEEL, EY_FEEL_N - 1) == 2, "the rows' ends");
    CHECK(EyIndex(EYK_EYE, 317, &ex) == 4 && !ex && EyIndex(EYK_EYE, 319, &ex) == 5 && !ex, "the nearest, the lower on a tie");
    CHECK(kEyDefault[EYK_EYE] == 322 && kEyDefault[EYK_NEAR] == 5 && kEyDefault[EYK_FOLLOW] == 0.75f && kEyDefault[EYK_FEEL] == 1 &&
          kEyDefault[EYK_AHEAD] == 0 && kEyDefault[EYK_DOWN] == 0 && kEyDefault[EYK_PLAYBACK] == 1 && kEyDefault[EYK_BODY] == 1 &&
          kEyDefault[EYK_HEAD] == 1 && kEyDefault[EYK_SIDESTEP] == 1, "the contract's defaults");
    for (i = 0; i < (int)(sizeof kParse / sizeof kParse[0]); ++i) {
        const int r = EyParse(kParse[i].k, kParse[i].text, &v);
        CHECK(r == kParse[i].r && fabsf(v - kParse[i].v) < 1e-4f, "parse %s '%s': %d %g", kEyKey[kParse[i].k], kParse[i].text, r, v);
    }

    // ---- reading never adds a key; broken numbers
    Fresh("[Room302]\nEileenEyeHeight=317\nEileenFeel=junk\n", NULL);
    CHECK(EyVal(EYK_EYE) == 317 && EyVal(EYK_FEEL) == 1 && EyVal(EYK_NEAR) == 5 && EyRowOn(), "read: exact, broken = default");
    CHECK(!strcmp(Read(g_iniPath, "EileenNearClip"), "-") && !strcmp(Read(g_iniPath, "EileenBody"), "-"), "no key added by reading");
    CHECK(g_logs == 1, "the broken number is logged once: %d", g_logs);

    // ---- a value between the row's values: shown as the nearest, kept until a press, then the next one
    CHECK(EyGet(EYK_EYE) == 4 && EyVal(EYK_EYE) == 317, "317 shows 312");
    Press(EYK_EYE, 1);
    CHECK(EyVal(EYK_EYE) == 322 && !strcmp(Read(g_iniPath, "EileenEyeHeight"), "322"), "right from 317 = 322: %g", EyVal(EYK_EYE));
    EySet(EYK_EYE, 317, "test"), Press(EYK_EYE, -1);
    CHECK(EyVal(EYK_EYE) == 312, "left from 317 = 312: %g", EyVal(EYK_EYE));
    Press(EYK_EYE, 1);
    CHECK(EyVal(EYK_EYE) == 322, "on the list: one step: %g", EyVal(EYK_EYE));
    EySet(EYK_EYE, 319, "test"), Press(EYK_EYE, 1);
    CHECK(EyVal(EYK_EYE) == 322, "right from 319 = 322, not past it: %g", EyVal(EYK_EYE));
    EySet(EYK_EYE, 400, "test"), Press(EYK_EYE, 1);
    CHECK(EyVal(EYK_EYE) == 400, "nothing above 400: kept");
    Press(EYK_EYE, -1);
    CHECK(EyVal(EYK_EYE) == 360, "left from 400 = 360: %g", EyVal(EYK_EYE));
    EySet(EYK_EYE, 250, "test"), Press(EYK_EYE, -1);
    CHECK(EyVal(EYK_EYE) == 0, "left from 250 = Game");
    EySet(EYK_AHEAD, 7, "test"), Press(EYK_AHEAD, 1);
    CHECK(EyVal(EYK_AHEAD) == 10, "right from 7 = 10");
    EySet(EYK_FEEL, 0.6f, "test"), Press(EYK_FEEL, -1);
    CHECK(EyVal(EYK_FEEL) == 0.5f, "left from 0.6 = 0.5");

    // ---- snapshot, changed, discard: the exact value comes back
    EySet(EYK_EYE, 317, "test");
    g_snapOn = 1;
    EySnapshot();
    CHECK(!EyChanged(), "nothing changed yet");
    Press(EYK_EYE, 1);
    CHECK(EyChanged() && EyRowChanged(EYK_EYE) && !EyRowChanged(EYK_HEAD), "the row is marked");
    EyDiscard();
    CHECK(EyVal(EYK_EYE) == 317 && !strcmp(Read(g_iniPath, "EileenEyeHeight"), "317"), "discard: 317 again");

    // ---- the one-time copy
    {
        const char *pe = "[Room302]\nFirstPersonBody=0\nHideHead=0\nEyeHeight=312\nBodyBack=7\nFeel=0,5\nHeadFollow=0.2\n"
                         "BodyDown=-12\nNearClip=12\nWalkPlayback=oops\nPadAnalog=0\n";
        Fresh("[Room302]\nEileenHideHead=1\n", pe);
        f = NULL, fopen_s(&f, g_r3PeIni, "rb");
        nb = f ? fread(before, 1, sizeof before, f) : 0;
        if (f) fclose(f);
        for (k = 0; k < 5; ++k) {
            static const LONG kHost[5] = { EB_HOST_WAIT, EB_HOST_OLD_PE, EB_HOST_PE_NO, EB_HOST_NO_PE, EB_HOST_NONE };
            g_ebHost = kHost[k];
            EyTick();
            CHECK(!strcmp(Read(g_iniPath, "EileenEyeHeight"), "-") && EyVal(EYK_EYE) == 322, "host %ld copies nothing", kHost[k]);
        }
        g_ebHost = EB_HOST_US;
        EyTick();
        CHECK(EyVal(EYK_BODY) == 0 && EyVal(EYK_EYE) == 312 && EyVal(EYK_AHEAD) == 7 && EyVal(EYK_FEEL) == 0.5f &&
              EyVal(EYK_FOLLOW) == 0.2f && EyVal(EYK_DOWN) == -12 && EyVal(EYK_NEAR) == 12 && EyVal(EYK_PAD) == 0, "her values taken");
        CHECK(EyVal(EYK_HEAD) == 1 && !strcmp(Read(g_iniPath, "EileenHideHead"), "1"), "our own key is kept");
        CHECK(EyVal(EYK_PLAYBACK) == 1 && EyVal(EYK_SIDESTEP) == 1, "broken or missing there: the default");
        {
            static const char *const kWant[EYK_N] = { "0", "1", "312", "7", "0.5", "1", "0.35", "0.5" /* v3.98.0 ARM */, "0" /* MOVE */, "0.2", "-12", "12", "1", "1" };
            for (k = 0; k < EYK_N; ++k)
                CHECK(!strcmp(Read(g_iniPath, kEyKey[k]), kWant[k]), "written %s=%s", kEyKey[k], Read(g_iniPath, kEyKey[k]));
        }
        f = NULL, fopen_s(&f, g_r3PeIni, "rb");
        na = f ? fread(after, 1, sizeof after, f) : 0;
        if (f) fclose(f);
        CHECK(nb && na == nb && !memcmp(before, after, nb), "her file is not changed");
        // v3.98.0 ARM: the hand's three values: from hers when the hand is ours, untouched while it is hers
        for (k = 0; k < 2; ++k) {
            Fresh("[Room302]\n", "[Room302]\nArmReach=0\nArmReachNear=0.6\nArmReachDelay=9\n"), g_taken = k * 16, EyTick();
            CHECK(!strcmp(Read(g_iniPath, "ArmReachNear"), k ? "0.6" : "-") && EyVal(EYK_ARM) == !k && EyVal(EYK_ARMDELAY) == (k ? 1.5f : 0.5f), "the hand's values, ours %d", k);
        }
        Fresh("[Room302]\nEileenEyeHeight=312\n", "[Room302]\nEyeHeight=302\n"), EyTick();
        WritePrivateProfileStringA("Room302", "EyeHeight", "342", g_r3PeIni);
        EyTick();
        CHECK(EyVal(EYK_EYE) == 312, "once a session");
        g_eyCopied = 0, g_eyRead = 0;  // the next start: our keys are there
        EyTick();
        CHECK(EyVal(EYK_EYE) == 312, "once for good: our key holds it");
    }
    // v3.98.0 MOVE: Analog Walk is copied when the movement is ours, not before; the other keys of an older start stay
    Fresh("[Room302]\nEileenBody=1\nEileenEyeHeight=332\n", "[Room302]\nEyeHeight=302\nPadAnalog=0\n");
    g_taken = 16, EyTick();
    CHECK(!strcmp(Read(g_iniPath, "EileenPadAnalog"), "-"), "bit 32 is hers: no copy");
    g_taken = 32, g_eyCopied = g_eyRead = 0, EyTick();
    CHECK(EyVal(EYK_PAD) == 0 && !strcmp(Read(g_iniPath, "EileenPadAnalog"), "0") && EyVal(EYK_EYE) == 332, "bit 32 is ours: PadAnalog=0 taken");
    // a new SH4Refined.ini of this start holds every default already: they are still taken from hers, a changed one is not
    Fresh("[Room302]\nEileenBody=1\nEileenEyeHeight=322\nEileenCameraAhead=20\n", "[Room302]\nFirstPersonBody=0\nEyeHeight=302\nBodyBack=4\n");
    g_iniCreated = 1;
    EyTick();
    CHECK(EyVal(EYK_BODY) == 0 && EyVal(EYK_EYE) == 302 && EyVal(EYK_AHEAD) == 20, "new ini: defaults replaced, the change kept");
    Fresh("[Room302]\nEileenEyeHeight=322\n", "[Room302]\nEyeHeight=302\n");  // not new: a present key stays
    EyTick();
    CHECK(EyVal(EYK_EYE) == 322, "an existing key stays");
    Fresh("[Room302]\n", NULL);  // no file of hers
    EyTick();
    CHECK(EyVal(EYK_EYE) == 322 && !strcmp(Read(g_iniPath, "EileenEyeHeight"), "322"), "no file of hers: the defaults");

    // ---- the rows: none without Playable Eileen; grey with a reason unless she is drawn by us
    Fresh("[Room302]\n", NULL);
    g_r3Pe = NULL;
    CHECK(EyPresRows(table, 3) == 3 && !g_eyRowN && !g_rowN, "no Playable Eileen: no rows");
    g_r3Pe = (HMODULE)1;
    CHECK(EyPresRows(table, 0) == EY_UI_N && g_eyRowN == EY_UI_N && g_rowN == EY_UI_N && EY_UI_N == 9, "nine rows");  // v3.98.0 JOIN: was five
    for (k = 0; k < EY_UI_N; ++k) CHECK(g_rowCount[k] == kEyCount[k], "row %d has %d words", k, g_rowCount[k]);
    for (i = 0; i < kEyCount[EYK_EYE]; ++i)
        CHECK(!i ? !strcmp(g_words[g_eyIds[EYK_EYE][i]], "Game") : (float)atof(g_words[g_eyIds[EYK_EYE][i]]) == kEyEye[i], "eye word %d", i);
    for (i = 0; i < kEyCount[EYK_AHEAD]; ++i) CHECK((float)atof(g_words[g_eyIds[EYK_AHEAD][i]]) == kEyAhead[i], "ahead word %d", i);
    for (i = 0; i < kEyCount[EYK_FEEL]; ++i) CHECK((float)atof(g_words[g_eyIds[EYK_FEEL][i]]) == kEyFeel[i], "feel word %d", i);
    {
        static const struct { LONG host; const char *text; } kGrey[] = { { EB_HOST_OLD_PE, "Needs a newer Playable Eileen." },
            { EB_HOST_PE_NO, "Playable Eileen does this itself." }, { EB_HOST_WAIT, "Needs a newer Playable Eileen." },
            { EB_HOST_NONE, "Not available. See SH4Refined.log." } };
        for (i = 0; i < 4; ++i) {
            g_ebHost = kGrey[i].host, g_buzz = 0;
            Press(EYK_EYE, 1);
            CHECK(EyRowGrey(EYK_EYE) && EyVal(EYK_EYE) == 322 && g_buzz == 1 && !strcmp(g_words[EyDescOf(EYK_EYE)], kGrey[i].text),
                  "grey host %ld: %s", kGrey[i].host, g_words[EyDescOf(EYK_EYE)]);
        }
        g_ebHost = EB_HOST_US;
        CHECK(!EyRowGrey(EYK_EYE) && !strcmp(g_words[EyDescOf(EYK_BODY)], "Her body in first person."), "live");
        // v3.98.0 ARM: her reaching hand's rows: not there with an older Playable Eileen, grey when the hand is not ours
        g_taken = 32, g_yield.yield = 63, g_buzz = 0, Press(EYK_ARM, 1);
        CHECK(EyRowGrey(EYK_ARM) && EyRowGrey(EYK_ARMDELAY) && !EyRowGrey(EYK_EYE) && g_buzz == 1 && EyVal(EYK_ARM) == 1 &&
              !strcmp(g_words[EyDescOf(EYK_ARM)], "Not available. See SH4Refined.log."), "nobody could take the hand: grey");
        g_yield.yield = 47;  // v3.98.0 JOIN: she kept the hand: its line says so, as Analog Walk's does
        CHECK(!strcmp(g_words[EyDescOf(EYK_ARMNEAR)], "Playable Eileen does this itself.") && !EyRowGrey(EYK_PAD), "the hand is hers, the movement ours");
        g_taken = 16;
        CHECK(EyRowGrey(EYK_PAD), "the hand ours, the movement not");
        CHECK(!EyRowGrey(EYK_ARM) && !strcmp(g_words[EyDescOf(EYK_ARM)], "Her hand reaches for what you use."), "the hand is ours: live");
        g_r3PeVer = (1u << 16) | 44u, g_rowN = 0;
        CHECK(EyPresRows(table, 0) == 5 && g_eyRowN == 5 && g_rowN == 5, "an older Playable Eileen: the five rows of v3.97.0");
    }
    // v3.98.0 MOVE: Analog Walk: live with bit 32; hers, or not in: grey, and the other rows live; an older Playable Eileen: no such row
    g_taken = 48, g_r3PeVer = (1u << 16) | 45u;
    CHECK(!EyRowGrey(EYK_PAD) && !strcmp(g_words[EyDescOf(EYK_PAD)], "Left stick walks at any angle and push."), "Analog Walk: live");
    g_taken = 0, g_yield.yield = 15;
    CHECK(EyRowGrey(EYK_PAD) && !EyRowGrey(EYK_FEEL) && !strcmp(g_words[EyDescOf(EYK_PAD)], "Playable Eileen does this itself."), "Analog Walk: hers");
    g_yield.yield = 47;
    CHECK(EyRowGrey(EYK_PAD) && !strcmp(g_words[EyDescOf(EYK_PAD)], "Not available. See SH4Refined.log."), "Analog Walk: given, not in");
    g_r3PeVer = (1u << 16) | 44u, g_rowN = 0;
    CHECK(EyPresRows(table, 0) == 5 && g_eyRowN == 5 && g_rowN == 5, "Playable Eileen 1.44: the five rows of v3.97.0");
    DeleteFileA(g_iniPath), DeleteFileA(g_r3PeIni);
    printf("ebody rows: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
