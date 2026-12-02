// v3.66 PK366: the log levels' pure rules (staging\v365_next\misc\DESIGN.md section 1.5; the user, 2026-12-01: "Level 3
// redefined as every decision, the noisy samples to Level 4, a bigger cap"). test\loglevel_test.c.
//   1 normal   Log only (and ANOMALY lines)
//   2 verbose  + LogV: why a feature did or did not act (the default)
//   3 trace    + LogT: every decision and per-draw detail; the Randomizer's per-draw lines ([Randomizer] Trace) on; the
//              verbose cap 128 MB instead of 32 MB; every LogQuota x10 (a per-tick site still stops at 10x its quota)
//   4 deep     + the time-sampled diagnostics (frame / perf / echo / omni / latch samples, No Clip's Fly per tick): what
//              Level 3 was up to v3.65
#ifndef LOGLEVEL_SIM_H
#define LOGLEVEL_SIM_H

#define LOG_LEVEL_MIN 1
#define LOG_LEVEL_DEFAULT 2
#define LOG_LEVEL_TRACE 3
#define LOG_LEVEL_DEEP 4
#define LOG_LEVEL_MAX 4
#define LOG_CAP_VERBOSE (32L << 20)   // bytes written in a session after which LogV / LogT stop (Levels 1, 2)
#define LOG_CAP_TRACE (128L << 20)    // the same at Level 3 and 4
#define LOG_QUOTA_TRACE_X 10          // LogQuota's max is multiplied by this at Level 3 and 4

static int LogLevelClamp(int v) { return v < LOG_LEVEL_MIN ? LOG_LEVEL_MIN : v > LOG_LEVEL_MAX ? LOG_LEVEL_MAX : v; }
static long LogCapFor(int level) { return level >= LOG_LEVEL_TRACE ? LOG_CAP_TRACE : LOG_CAP_VERBOSE; }
static long LogQuotaFor(long max, int level)  // a site's quota at this level (never overflows: max <= 0x7FFFFFFF / 10 kept)
{
    if (level < LOG_LEVEL_TRACE || max <= 0) return max;
    return max > 0x7FFFFFFFL / LOG_QUOTA_TRACE_X ? 0x7FFFFFFFL : max * LOG_QUOTA_TRACE_X;
}
static const char *LogLevelName(int level)
{
    return level <= 1 ? "normal" : level == 2 ? "verbose" : level == 3 ? "trace: every decision" : "deep: + per-second samples";
}
// v3.68 C LD368: Gameplay > Log Detail (the Options Layout session's row, layout_data.py v3.68): value v = level - 1, the
// plan's words Normal / Detailed* / Every Step / Deep (no Off: Level 1 still writes the normal log). [Log] Keep is no row.
#define LOG_ROW_N (LOG_LEVEL_MAX - LOG_LEVEL_MIN + 1)
static int LogRowOfLevel(int level) { return LogLevelClamp(level) - LOG_LEVEL_MIN; }
static int LogLevelOfRow(int v) { return LogLevelClamp(v + LOG_LEVEL_MIN); }
static const char *const kLogLevelIni[LOG_ROW_N] = { "1", "2", "3", "4" };  // the ini words the row writes ([Log] Level)
#endif
