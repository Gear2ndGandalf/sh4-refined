// v3.68 C LD368: the log levels' gates, moved here from sh4windowmod.c unchanged (lines 159 .. 208 of v3.67.0) so that
// test\logdetail_test.c compiles the same code; + LogLevelSet, the live switch of Gameplay > Log Detail ([Log] Level).
// Included by sh4windowmod.c after Log (needs LogLine, Log, g_logBytes, g_iniPath; loglevel_sim.h above).
// v3.33 LOG333: log levels ([Log] Level, hidden: 1 normal = v3.32, 2 verbose = the default during QA rounds, 3 trace).
// LogV: decisions a tester needs (why a feature did or did not act), rate-limited by the caller (LogQuota).
// LogT: per-tick detail, only when asked for. LogAnomaly: always written, "ANOMALY: <area>: ..." so one grep finds every
// state a feature should never reach (a hook that never fires while its row is on, a value out of range, a fault).
// v3.66 PK366: 3 = trace (every decision, the Randomizer's per-draw lines, cap 128 MB, quotas x10), 4 = deep (+ the
// time-sampled diagnostics: v3.65's Level 3); loglevel_sim.h
static int g_logLevel = LOG_LEVEL_DEFAULT;
static volatile LONG g_logAnomalies;  // this session's ANOMALY lines (the first 300 are written, then one note)
static int LogVerboseFull(void)  // v3.33 LOG333 (W7): past the cap, verbose / trace lines stop (one note)
{
    static volatile LONG s_said;
    if (g_logBytes < LOG_VERBOSE_CAP) return 0;
    if (!InterlockedExchange(&s_said, 1)) Log("log: %ld MB written this session: verbose and trace lines stop here "
                                              "(normal lines and ANOMALY lines go on)", (long)(LOG_VERBOSE_CAP >> 20));
    return 1;
}
static void LogV(const char *fmt, ...)
{
    va_list ap;
    if (g_logLevel < 2 || LogVerboseFull()) return;  // v3.33 LOG333 (W7): + the cap
    va_start(ap, fmt);
    LogLine("[v] ", fmt, ap);
    va_end(ap);
}
static void LogT(const char *fmt, ...)
{
    va_list ap;
    if (g_logLevel < 3 || LogVerboseFull()) return;  // v3.33 LOG333 (W7): + the cap
    va_start(ap, fmt);
    LogLine("[t] ", fmt, ap);
    va_end(ap);
}
static void LogAnomaly(const char *area, const char *fmt, ...)
{
    va_list ap;
    char pre[80];
    const LONG n = InterlockedIncrement(&g_logAnomalies);
    if (n > 300) {
        if (n == 301) Log("ANOMALY: log: more than 300 anomaly lines this session; the rest are counted only");
        return;
    }
    sprintf_s(pre, sizeof pre, "ANOMALY: %s: ", area ? area : "?");
    va_start(ap, fmt);
    LogLine(pre, fmt, ap);
    va_end(ap);
}
// A per-site quota: 1 while *n (a static counter of the caller) is under max (verbose lines that could repeat each tick).
// v3.66 PK366: x10 at Level 3 / 4 (loglevel_sim.h LogQuotaFor; a counter past 2^31 is never reached at these rates)
static int LogQuota(volatile LONG *n, LONG max) { return InterlockedIncrement(n) <= LogQuotaFor(max, g_logLevel); }
static int LogDeep(void) { return g_logLevel >= LOG_LEVEL_DEEP; }  // v3.66 PK366: the time-sampled lines (v3.65's Level 3)

// v3.68 C LD368: Gameplay > Log Detail (layout_data.py v3.68: Normal / Detailed* / Every Step / Deep = [Log] Level 1 .. 4).
// Live: g_logLevel is the only state; every gate above, LogQuota's multiplier (LogQuotaFor), the verbose cap (LogCapFor),
// LogDeep's samplers and the Randomizer's per-draw lines (RzTrace) read it at each call, so the new level holds from the
// next line on. One line says it; the ini is written (not with g_iniFallback: the value then holds for this session).
// [Log] Keep stays ini-only. Returns 1 when the level changed.
static int g_iniFallback;  // (the settings file could not be written: CreateIni, below)
static int LogLevelSet(int level, const char *from)
{
    const int was = g_logLevel;
    char v[8];
    int saved = 0;
    level = LogLevelClamp(level);
    if (level == was) return 0;
    g_logLevel = level;
    sprintf_s(v, sizeof v, "%d", level);
    if (!g_iniFallback) saved = WritePrivateProfileStringA("Log", "Level", v, g_iniPath) != 0;
    Log("log: level %d (%s; was %d; %s, live)%s%s", level, LogLevelName(level), was, from ? from : "?",
        level >= LOG_LEVEL_TRACE ? ": verbose cap 128 MB, quotas x10, the Randomizer's per-draw lines on" : ": verbose cap 32 MB",
        g_iniFallback ? "; SH4Refined.ini is not writable: for this session only" : saved ? "" : "; could not be saved in SH4Refined.ini");
    return 1;
}
