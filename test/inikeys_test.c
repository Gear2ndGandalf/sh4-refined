// v3.75 B2-02: test of the once-per-key "not in the settings table" decision: src\inikeys_sim.h.
// Build: test\build_inikeys_test.cmd
#include <stdio.h>
#include <string.h>
#include "..\src\inikeys_sim.h"
static int fails, checks;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)
int main(void)
{
    IniUnkSeen seen[INIUNK_MAX];
    int n = 0, i;
    char k[32];
    CHECK(IniUnkFirst(seen, &n, "Input", "PadWatchThread") == 1);   // first read: log
    CHECK(IniUnkFirst(seen, &n, "Input", "PadWatchThread") == 0);   // again: silent
    CHECK(IniUnkFirst(seen, &n, "Input", "PadHotPlug") == 1);       // another key of the section
    CHECK(IniUnkFirst(seen, &n, "Window", "PadWatchThread") == 1);  // the same key name in another section
    CHECK(IniUnkFirst(seen, &n, "Input", "PadWatchThread") == 0);
    CHECK(n == 3);
    for (i = 0; i < INIUNK_MAX; ++i) { sprintf_s(k, sizeof k, "K%d", i); IniUnkFirst(seen, &n, "S", k); }
    CHECK(n == INIUNK_MAX);                                          // full: stops, no overflow
    CHECK(IniUnkFirst(seen, &n, "S", "OneMore") == 0);
    CHECK(n == INIUNK_MAX);
    printf("inikeys_test: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
