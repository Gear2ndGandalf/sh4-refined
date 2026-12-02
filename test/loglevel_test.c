// v3.66 PK366: tests src\loglevel_sim.h (the log levels: Level 3 = every decision, Level 4 = the samples) and
// src\about_sim.h (Gameplay > About's line). Build: test\build_loglevel_test.cmd
#include <stdio.h>
#include <string.h>
#include "../src/loglevel_sim.h"
#include "../src/about_sim.h"
static int fails, checks;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

int main(void)
{
    char b[ABOUT_MAX], small[40];
    // levels: clamp, caps, quotas, names
    CHECK(LogLevelClamp(0) == 1); CHECK(LogLevelClamp(-5) == 1); CHECK(LogLevelClamp(1) == 1); CHECK(LogLevelClamp(3) == 3);
    CHECK(LogLevelClamp(4) == 4); CHECK(LogLevelClamp(5) == 4); CHECK(LogLevelClamp(99) == 4);
    CHECK(LogCapFor(1) == 32L << 20); CHECK(LogCapFor(2) == 32L << 20); CHECK(LogCapFor(3) == 128L << 20);
    CHECK(LogCapFor(4) == 128L << 20);
    CHECK(LogQuotaFor(100, 1) == 100); CHECK(LogQuotaFor(100, 2) == 100); CHECK(LogQuotaFor(100, 3) == 1000);
    CHECK(LogQuotaFor(4000, 4) == 40000); CHECK(LogQuotaFor(0, 3) == 0); CHECK(LogQuotaFor(-1, 3) == -1);
    CHECK(LogQuotaFor(0x7FFFFFFFL, 3) == 0x7FFFFFFFL); CHECK(LogQuotaFor(300000000L, 3) == 0x7FFFFFFFL);
    CHECK(!strcmp(LogLevelName(1), "normal")); CHECK(!strcmp(LogLevelName(2), "verbose"));
    CHECK(!strncmp(LogLevelName(3), "trace", 5)); CHECK(!strncmp(LogLevelName(4), "deep", 4));
    CHECK(LOG_LEVEL_DEFAULT == 2);  // the default stays verbose (QA rounds)
    // About: the plan's version replaced by the build's, the names after it
    CHECK(AboutBuild(b, sizeof b, "SH4 Refined v3.65.0. Thanks to the QA testers:", "3.66.0",
                     "Perfect End Strange, Lexzeyfer, Prime, EliParker28."));
    CHECK(!strcmp(b, "SH4 Refined v3.66.0. Thanks to the QA testers: Perfect End Strange, Lexzeyfer, Prime, EliParker28."));
    printf("about: %s (%u characters)\n", b, (unsigned)strlen(b));
    CHECK(AboutBuild(b, sizeof b, "SH4 Refined v3.65.0. Thanks:", "3.65.0", NULL) && !strcmp(b, "SH4 Refined v3.65.0. Thanks:"));
    CHECK(AboutBuild(b, sizeof b, "SH4 Refined v3.65. Thanks:", "3.66.1", "A.") && !strcmp(b, "SH4 Refined v3.66.1. Thanks: A."));
    CHECK(AboutBuild(b, sizeof b, "No version here.", "3.66.0", "A, B.") && !strcmp(b, "No version here. A, B."));
    CHECK(AboutBuild(b, sizeof b, "Thanks via the testers v3.6:", "3.66.0", "") && !strcmp(b, "Thanks via the testers v3.66.0:"));
    CHECK(AboutBuild(b, sizeof b, "SH4 Refined v3.65.0.", "", "X") && !strcmp(b, "SH4 Refined v3.65.0. X"));  // no version: as is
    CHECK(!AboutBuild(small, sizeof small, "SH4 Refined v3.65.0. Thanks to the QA testers:", "3.66.0", "A long list of names."));
    CHECK(strlen(small) == sizeof small - 1);  // cut to fit, still NUL-terminated
    CHECK(!AboutBuild(b, 0, "x", "1", "y")); CHECK(!AboutBuild(b, sizeof b, NULL, "1", "y") && b[0] == 0);
    printf("loglevel_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
