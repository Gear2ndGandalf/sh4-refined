#define _CRT_SECURE_NO_WARNINGS
// v3.62 DS362: native test of src\monwatch_sim.h (test\build_monwatch_test.cmd): the GDI number, the list order, the
// remembered monitor (v1.7's rules, as MonInit had them), a monitor found again in a new list, the signature, the
// Options byte remap, the debounce, the row's state, and a model of the user's session of 2026-11-28 (one monitor at the
// start, the second plugged in at 21:55: the row becomes live; chosen Second, unplugged, plugged back).
#include <stdio.h>
#include <string.h>
#include "../src/monwatch_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static MwMon Mon(const char *dev, const char *name, const char *path, int primary, long l, long t, long r, long b)
{
    MwMon m;
    memset(&m, 0, sizeof m);
    strcpy(m.dev, dev);
    strcpy(m.name, name);
    strcpy(m.path, path);
    m.num = MwDevNum(dev);
    m.primary = primary;
    m.rc[0] = l, m.rc[1] = t, m.rc[2] = r, m.rc[3] = b;
    return m;
}

#define ACER "\\\\?\\DISPLAY#ACR0000#1&12345678&0&UID200#{e6f07b5f}"
#define ACER_OLD "\\\\?\\DISPLAY#ACR0000#1&12345678&0&UID100#{e6f07b5f}"
#define LG "\\\\?\\DISPLAY#GSM0000#1&12345678&0&UID300#{e6f07b5f}"

static void TestNum(void)
{
    CHECK(MwDevNum("\\\\.\\DISPLAY13") == 13, "DISPLAY13");
    CHECK(MwDevNum("\\\\.\\display2") == 2, "lower case");
    CHECK(MwDevNum("\\\\.\\DISPLAY") == 0 && MwDevNum("WINDISC") == 0 && MwDevNum("") == 0, "no number");
}

static void TestOrder(void)
{
    MwMon m[3];
    m[0] = Mon("\\\\.\\DISPLAY3", "B", "", 0, 2560, 0, 5120, 1440);
    m[1] = Mon("\\\\.\\DISPLAY2", "A", "", 0, -1920, 0, 0, 1080);
    m[2] = Mon("\\\\.\\DISPLAY13", "Main", "", 1, 0, 0, 2560, 1440);
    qsort(m, 3, sizeof m[0], MwCmp);
    CHECK(m[0].primary && !strcmp(m[1].dev, "\\\\.\\DISPLAY2") && !strcmp(m[2].dev, "\\\\.\\DISPLAY3"), "primary first, then the number");
    CHECK(MwPrimary(m, 3) == 0 && MwPrimary(m + 1, 2) == 0, "the primary (else 0)");
}

static void TestMatch(void)
{
    MwMon m[2];
    const char *how = NULL;
    m[0] = Mon("\\\\.\\DISPLAY13", "XZ320QU S3", ACER, 1, 0, 0, 2560, 1440);
    m[1] = Mon("\\\\.\\DISPLAY14", "LG ULTRAGEAR", LG, 0, 2560, 0, 5120, 1440);
    CHECK(MwMatchIni(m, 2, "", "", "", &how) == -1 && strstr(how, "Monitor=0"), "empty: primary");
    CHECK(MwMatchIni(m, 2, "0", "x", LG, &how) == -1, "0: primary whatever the other keys");
    CHECK(MwMatchIni(m, 2, "14", "", "", &how) == 1 && strstr(how, "number"), "a plain number");
    CHECK(MwMatchIni(m, 2, "7", "", "", &how) == -1 && strstr(how, "no \\\\.\\DISPLAYn"), "a number not attached");
    CHECK(MwMatchIni(m, 2, "\\\\.\\DISPLAY1", "", LG, &how) == 1 && strstr(how, "MonitorPath"), "path first");
    // the user's ini (log 20:55:22): Monitor \\.\DISPLAY1, MonitorName XZ320QU S3, MonitorPath ...UID768 (an older port)
    CHECK(MwMatchIni(m, 2, "\\\\.\\DISPLAY1", "XZ320QU S3", ACER_OLD, &how) == 0 && strstr(how, "MonitorName"), "the user's: by its name");
    m[1] = Mon("\\\\.\\DISPLAY14", "XZ320QU S3", LG, 0, 2560, 0, 5120, 1440);
    CHECK(MwMatchIni(m, 2, "\\\\.\\DISPLAY14", "XZ320QU S3", ACER_OLD, &how) == 1 && strstr(how, "GDI"), "two of the name: the GDI name");
    CHECK(MwMatchIni(m, 2, "\\\\.\\DISPLAY9", "XZ320QU S3", ACER_OLD, &how) == -1 && strstr(how, "not attached"), "none: primary");
    CHECK(MwMatchIni(m, 0, "\\\\.\\DISPLAY9", "a", "b", &how) == -1, "an empty list");
}

static void TestFindSigRemap(void)
{
    MwMon a[1], b[2], c[2];
    int map[2];
    a[0] = Mon("\\\\.\\DISPLAY13", "XZ320QU S3", ACER, 1, 0, 0, 2560, 1440);
    b[0] = a[0];
    b[1] = Mon("\\\\.\\DISPLAY14", "LG", LG, 0, 2560, 0, 5120, 1440);
    CHECK(MwFind(b, 2, &a[0]) == 0 && MwFind(a, 1, &b[1]) == -1, "found by path / gone");
    c[0] = Mon("\\\\.\\DISPLAY14", "XZ320QU S3", ACER, 1, 0, 0, 2560, 1440);  // the same screen, another GDI number
    c[1] = Mon("\\\\.\\DISPLAY13", "LG", LG, 0, 2560, 0, 5120, 1440);         // its old number on the other one
    CHECK(MwFind(c, 2, &a[0]) == 0, "by path, not by the GDI name that moved");
    {
        MwMon np = Mon("\\\\.\\DISPLAY13", "x", "", 1, 0, 0, 1, 1);
        CHECK(MwFind(c, 2, &np) == 1, "without a path: by the GDI name");
    }
    CHECK(MwSameList(b, 2, b, 2) && !MwSameList(a, 1, b, 2) && !MwSameList(b, 2, c, 2), "same list");
    {
        MwMon r[2];
        r[0] = b[1], r[1] = b[0];
        CHECK(MwSigOf(b, 2) == MwSigOf(r, 2), "the signature ignores the order");
        CHECK(MwSigOf(a, 1) != MwSigOf(b, 2) && MwSigOf(b, 2) != MwSigOf(c, 2), "another set, another signature");
        r[1].rc[2] = 1920;
        CHECK(MwSigOf(r, 2) != MwSigOf(b, 2), "a mode change changes it");
        CHECK(MwSigOf(b, 0) != MwSigOf(a, 1), "none");
    }
    // the bytes: list b -> c (Main stays Main at index 0; the LG stays index 1)
    map[0] = 0, map[1] = 1;
    CHECK(MwRemapByte(1, map, 2, 0, 0) == 1 && MwRemapByte(2, map, 2, 0, 0) == 2, "a pending choice follows its monitor");
    map[1] = -1;
    CHECK(MwRemapByte(2, map, 2, 0, 0) == 1, "a pending choice of a monitor that went: the one in force");
    CHECK(MwRemapByte(0, map, 2, 0, 0) == 1 && MwRemapByte(9, map, 2, 0, 0) == 1, "not chosen / out of range: in force");
    map[0] = -1, map[1] = 0;
    CHECK(MwRemapByte(1, map, 2, 0, 0) == 1, "the one in force was gone: the new one in force");
    CHECK(MwRemapByte(2, map, 2, 1, 0) == 1, "the byte of the one in force names the new one in force");
}

static void TestTimes(void)
{
    CHECK(!MwHintDue(1000, 900, 1) && MwHintDue(1300, 900, 1) && !MwHintDue(5000, 900, 0), "the settle time");
    CHECK(MwHintDue(200, 0xFFFFFF00u, 1), "across the tick wrap");
    CHECK(!MwPollDue(1500, 1000) && MwPollDue(2000, 1000) && MwPollDue(100, 0xFFFFFC00u), "the poll, wrap");
    CHECK(MwRowGrey(0) && MwRowGrey(1) && !MwRowGrey(2) && !MwRowGrey(16), "grey with fewer than two");
    CHECK(MwRowCount(0) == 1 && MwRowCount(1) == 1 && MwRowCount(3) == 3 && MwRowCount(40) == MW_MAX, "the row's count");
}

// the user's evening: one monitor at the start (DISPLAY13, the ini names it by its name), the second plugged in, chosen,
// unplugged (the primary in force, the ini still names the second), plugged back (the second again)
static void TestSession(void)
{
    MwMon one[1], two[2];
    char monIni[64] = "\\\\.\\DISPLAY1", nameIni[64] = "XZ320QU S3", pathIni[300] = ACER_OLD;
    const char *how;
    int sel, map[2];
    one[0] = Mon("\\\\.\\DISPLAY13", "XZ320QU S3", ACER, 1, 0, 0, 2560, 1440);
    sel = MwMatchIni(one, 1, monIni, nameIni, pathIni, &how);
    if (sel < 0) sel = MwPrimary(one, 1);
    CHECK(sel == 0 && MwRowGrey(1), "start: Main, the row grey (v3.61: the row was not built)");
    two[0] = one[0];
    two[1] = Mon("\\\\.\\DISPLAY14", "LG ULTRAGEAR", LG, 0, 2560, 0, 5120, 1440);
    CHECK(MwSigOf(two, 2) != MwSigOf(one, 1) && !MwRowGrey(2), "plugged in: the watch sees it, the row is live");
    map[0] = MwFind(two, 2, &one[0]);
    sel = MwMatchIni(two, 2, monIni, nameIni, pathIni, &how);
    if (sel < 0) sel = MwPrimary(two, 2);
    CHECK(map[0] == 0 && sel == 0, "Main stays chosen (%d %d)", map[0], sel);
    strcpy(monIni, two[1].dev), strcpy(nameIni, two[1].name), strcpy(pathIni, two[1].path);  // chosen Second (MonSave)
    sel = MwMatchIni(one, 1, monIni, nameIni, pathIni, &how);
    if (sel < 0) sel = MwPrimary(one, 1);
    CHECK(sel == 0 && strstr(how, "not attached"), "unplugged: the primary, the ini keeps Second");
    sel = MwMatchIni(two, 2, monIni, nameIni, pathIni, &how);
    CHECK(sel == 1 && strstr(how, "MonitorPath"), "plugged back: Second again");
}

int main(void)
{
    TestNum();
    TestOrder();
    TestMatch();
    TestFindSigRemap();
    TestTimes();
    TestSession();
    printf("monwatch_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
