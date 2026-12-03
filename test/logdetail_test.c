// v3.68 C LD368: native test of Gameplay > Log Detail's live switch: src\logcore.inc (the dll's own level gates LogV / LogT /
// LogQuota / LogDeep / the verbose cap, moved there unchanged, and LogLevelSet) and src\loglevel_sim.h (LogCapFor,
// LogQuotaFor, the row's value <-> level). The level changes at once: the gates, the quotas (x10 at 3 / 4) and the cap
// (32 MB, 128 MB at 3 / 4) follow from the next line; one log line says the new level; [Log] Level is written (a scratch
// ini in %TEMP%), [Log] Keep left as it is; an unwritable ini keeps the level for the session. The row's words are the
// plan's (ol_words.h: Normal / Detailed* / Every Step / Deep = 1 .. 4). build: test\build_logdetail_test.cmd.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "../src/ol_words.h"
#include "../src/loglevel_sim.h"

// ---- the dll's parts logcore.inc uses (sh4windowmod.c: LogLine, Log, g_logBytes, g_iniPath, LOG_VERBOSE_CAP)
static char g_iniPath[MAX_PATH];
static volatile LONG g_logBytes;
static char g_buf[1 << 16];
static size_t g_len;
static int g_lines;
#define LOG_VERBOSE_CAP LogCapFor(g_logLevel)  // as sh4windowmod.c
static void LogLine(const char *prefix, const char *fmt, va_list ap)
{
    int a, b;
    a = _snprintf_s(g_buf + g_len, sizeof g_buf - g_len, _TRUNCATE, "%s", prefix);
    if (a > 0) g_len += (size_t)a;
    b = _vsnprintf_s(g_buf + g_len, sizeof g_buf - g_len, _TRUNCATE, fmt, ap);
    if (b > 0) g_len += (size_t)b;
    if (g_len + 2 < sizeof g_buf) g_buf[g_len++] = '\n', g_buf[g_len] = 0;
    g_logBytes += 13 + (a > 0 ? a : 0) + (b > 0 ? b : 0) + 1;  // (the dll counts its time stamp too)
    ++g_lines;
}
static void Log(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    LogLine("", fmt, ap);
    va_end(ap);
}
#include "../src/logcore.inc"

static int g_checks, g_fails;
#define CHECK(c, ...)                                                                                                  \
    do {                                                                                                               \
        ++g_checks;                                                                                                    \
        if (!(c)) {                                                                                                    \
            ++g_fails;                                                                                                 \
            printf("FAIL line %d: ", __LINE__);                                                                        \
            printf(__VA_ARGS__);                                                                                       \
            printf("\n");                                                                                              \
        }                                                                                                              \
    } while (0)

static void Clear(void) { g_len = 0, g_buf[0] = 0, g_lines = 0; }
static int Has(const char *s) { return strstr(g_buf, s) != NULL; }
static int IniLevel(void) { return (int)GetPrivateProfileIntA("Log", "Level", -1, g_iniPath); }
static int IniKeep(void) { return (int)GetPrivateProfileIntA("Log", "Keep", -1, g_iniPath); }
// the gates as a feature sees them: did LogV / LogT write a line, how many lines does a quota of max let through
static int VWrites(void) { const size_t n = g_len; LogV("a verbose line"); return strstr(g_buf + n, "[v] a verbose line") != NULL; }
static int TWrites(void) { const size_t n = g_len; LogT("a trace line"); return strstr(g_buf + n, "[t] a trace line") != NULL; }
static int QuotaLets(LONG max)
{
    volatile LONG c = 0;
    int k = 0;
    while (k < 1000 && LogQuota(&c, max)) ++k;
    return k;
}

int main(void)
{
    char tmp[MAX_PATH];
    int v, lv;
    GetTempPathA(sizeof tmp, tmp);
    sprintf_s(g_iniPath, sizeof g_iniPath, "%sld368_%lu.ini", tmp, GetCurrentProcessId());
    if (strstr(g_iniPath, "Silent Hill 4")) return 2;  // (never a game folder)
    DeleteFileA(g_iniPath);
    WritePrivateProfileStringA("Log", "Keep", "5", g_iniPath);

    // the row's values (layout_data.py v3.68: Normal / Detailed* / Every Step / Deep = [Log] Level 1 .. 4)
    CHECK(LOG_ROW_N == 4 && LogRowOfLevel(LOG_LEVEL_DEFAULT) == 1, "4 values, the default Detailed (2) is value 1");
    for (v = 0; v < LOG_ROW_N; ++v) {
        CHECK(LogRowOfLevel(LogLevelOfRow(v)) == v && LogLevelOfRow(v) == v + 1, "value %d <-> level %d", v, LogLevelOfRow(v));
        CHECK(atoi(kLogLevelIni[v]) == LogLevelOfRow(v), "the ini word of value %d", v);
    }
    CHECK(LogRowOfLevel(0) == 0 && LogRowOfLevel(9) == 3 && LogLevelOfRow(-3) == 1 && LogLevelOfRow(7) == 4, "out of range clamped");
    CHECK(!strcmp(OlShow(OLM_GAMEPLAY_LOG_DETAIL, "1"), OLW_GAMEPLAY_LOG_DETAIL_V_NORMAL) &&
          !strcmp(OlShow(OLM_GAMEPLAY_LOG_DETAIL, "2"), OLW_GAMEPLAY_LOG_DETAIL_V_DETAILED) &&
          !strcmp(OlShow(OLM_GAMEPLAY_LOG_DETAIL, "3"), OLW_GAMEPLAY_LOG_DETAIL_V_EVERY_STEP) &&
          !strcmp(OlShow(OLM_GAMEPLAY_LOG_DETAIL, "4"), OLW_GAMEPLAY_LOG_DETAIL_V_DEEP), "the plan's words in level order");
    CHECK(strlen(OLW_GAMEPLAY_LOG_DETAIL_VD_EVERY_STEP) < 64 && strlen(OLW_YCONTENT_YOUR_CONTENT_VD_ON) < 64 &&
          strlen(OLW_GAMEPLAY_LOG_DETAIL_VD_DETAILED) < 64 && strlen(OLW_GAMEPLAY_LOG_DETAIL_VD_DEEP) < 64 &&
          strlen(OLW_GAMEPLAY_LOG_DETAIL_VD_NORMAL) < 64 && strlen(OLW_YCONTENT_YOUR_CONTENT_VD_OFF) < 64,
          "every value line fits modrows.inc's 64-byte texts");

    // the start: Level 2 (Detailed)
    CHECK(g_logLevel == LOG_LEVEL_DEFAULT, "the start level 2");
    CHECK(VWrites() && !TWrites() && !LogDeep() && QuotaLets(3) == 3, "level 2: LogV yes, LogT no, no samples, quotas x1");

    // Normal: LogV stops at once; one line; the ini written, Keep untouched
    Clear();
    CHECK(LogLevelSet(1, "Options") == 1 && g_logLevel == 1, "-> 1");
    CHECK(g_lines == 1 && Has("log: level 1 (normal; was 2; Options, live): verbose cap 32 MB\n"), "one line:\n%s", g_buf);
    CHECK(IniLevel() == 1 && IniKeep() == 5, "[Log] Level=1 written, Keep left (%d, %d)", IniLevel(), IniKeep());
    CHECK(!VWrites() && !TWrites() && !LogDeep() && QuotaLets(3) == 3, "level 1: no LogV from the next line on");
    Clear();
    CHECK(LogLevelSet(1, "Options") == 0 && g_lines == 0, "the same level: no change, no line");

    // Every Step: LogT, quotas x10, the cap 128 MB
    Clear();
    CHECK(LogLevelSet(3, "Options") == 1 && g_logLevel == 3 && IniLevel() == 3, "-> 3");
    CHECK(g_lines == 1 && Has("log: level 3 (trace: every decision; was 1; Options, live): verbose cap 128 MB, quotas x10, the "
                              "Randomizer's per-draw lines on"), "the level 3 line:\n%s", g_buf);
    CHECK(VWrites() && TWrites() && !LogDeep() && QuotaLets(3) == 30, "level 3: LogV, LogT, quotas x10 (%d)", QuotaLets(3));

    // the cap follows the level: 40 MB written passes level 2's 32 MB, not level 3's 128 MB
    g_logBytes = 40L << 20;
    CHECK(VWrites(), "40 MB at level 3: still under the 128 MB cap");
    CHECK(LogLevelSet(2, "Options") == 1 && !VWrites(), "-> 2 with 40 MB written: past 32 MB, LogV stops at once");
    CHECK(Has("log: 32 MB written this session: verbose and trace lines stop here"), "the cap's note (once)");
    CHECK(LogLevelSet(3, "Options") == 1 && VWrites() && TWrites(), "-> 3 again: under 128 MB, LogV and LogT write again");
    g_logBytes = 0;

    // Deep: the per-second samplers
    CHECK(LogLevelSet(4, "Options") == 1 && LogDeep() && QuotaLets(2) == 20 && IniLevel() == 4, "-> 4: samples on, quotas x10");
    CHECK(LogLevelSet(9, "test") == 0 && g_logLevel == 4, "9 clamps to 4 (no change)");
    CHECK(LogLevelSet(0, "test") == 1 && g_logLevel == 1 && IniLevel() == 1, "0 clamps to 1");

    // Left / Right through the row (StepValue's wrap: (v + 1) % 4 / (v + 3) % 4) from each value
    for (v = 0; v < LOG_ROW_N; ++v) {
        LogLevelSet(LogLevelOfRow(v), "test");
        lv = LogLevelOfRow((LogRowOfLevel(g_logLevel) + 1) % LOG_ROW_N);
        LogLevelSet(lv, "Right");
        CHECK(g_logLevel == (v == 3 ? 1 : v + 2) && IniLevel() == g_logLevel, "Right from value %d: level %d", v, g_logLevel);
        lv = LogLevelOfRow((LogRowOfLevel(g_logLevel) + LOG_ROW_N - 1) % LOG_ROW_N);
        LogLevelSet(lv, "Left");
        CHECK(g_logLevel == v + 1, "Left back to value %d", v);
    }

    // the Options' No (modrows.inc MrDiscard: LogLevelSet with the snapshot)
    LogLevelSet(2, "test");
    Clear();
    LogLevelSet(4, "Options");
    LogLevelSet(2, "Options: No at the exit");
    CHECK(g_logLevel == 2 && IniLevel() == 2 && Has("was 4; Options: No at the exit, live"), "No: back to 2:\n%s", g_buf);

    // an ini that cannot be written: the level holds for this session, the line says so, the file is not touched
    g_iniFallback = 1;
    Clear();
    CHECK(LogLevelSet(3, "Options") == 1 && g_logLevel == 3 && IniLevel() == 2, "not writable: 3 now, the file keeps 2");
    CHECK(Has("SH4Refined.ini is not writable: for this session only"), "says so:\n%s", g_buf);
    g_iniFallback = 0;
    CHECK(IniKeep() == 5, "[Log] Keep never touched");

    DeleteFileA(g_iniPath);
    printf("logdetail_test: %d checks, %d failed\n", g_checks, g_fails);
    return g_fails ? 1 : 0;
}
