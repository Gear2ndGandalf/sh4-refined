// v3.75 B3-01: native test of src\aspectgate_sim.h (AspectMenu=0 or a failed Options site must not drop 4:3 menus, wide
// cut-scenes, Movies or Frame Pacing).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include "../src/aspectgate_sim.h"
static int g_checks, g_fails;
#define CHECK(c, ...) do { ++g_checks; if (!(c)) { ++g_fails; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void)
{
    const int keep = AG_WIDE | AG_MOVIES | AG_PACING;
    int am, m43, ok;
    for (am = 0; am <= 1; ++am)
        for (m43 = 0; m43 <= 1; ++m43)
            for (ok = 0; ok <= 1; ++ok) {
                const int m = AgInstalls(am, m43, ok);
                CHECK((m & keep) == keep, "am %d m43 %d ok %d: wide / movies / pacing lost (%d)", am, m43, ok, m);
                CHECK(!!(m & AG_MENUS43) == m43, "am %d m43 %d ok %d: menus43 follows only its own key (%d)", am, m43, ok, m);
                CHECK(!!(m & AG_OPTIONS) == (am && ok), "am %d m43 %d ok %d: options only with AspectMenu and every site (%d)", am, m43, ok, m);
            }
    CHECK(AgInstalls(1, 1, 1) == (AG_OPTIONS | AG_MENUS43 | keep), "all on");
    CHECK(AgInstalls(0, 1, 1) == (AG_MENUS43 | keep), "AspectMenu=0: only the Options go");
    CHECK(AgInstalls(1, 1, 0) == (AG_MENUS43 | keep), "an Options site fails: only the Options go");
    printf("aspectgate_sim_test: %d checks, %d failed\n", g_checks, g_fails);
    return g_fails != 0;
}
