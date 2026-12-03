// v3.69 DF369: native test of src\pacediag_sim.h (refreshes per picture), test\build_pacediag_test.cmd
#include <stdio.h>
#include "../src/pacediag_sim.h"
static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
int main(void)
{
    const long long per = 55555, v0 = 1000000, r0 = 5000;  // 180 Hz in 10 MHz ticks
    PdHist h;
    char t[256];
    int k;
    long long prev = 0;
    CHECK(PdRefreshAt(v0, v0, per, r0) == r0 && PdRefreshAt(v0 + per, v0, per, r0) == r0 + 1 && PdRefreshAt(v0 + per - 1, v0, per, r0) == r0, "forward from the known vblank");
    CHECK(PdRefreshAt(v0 - 1, v0, per, r0) == r0 - 1 && PdRefreshAt(v0 - per, v0, per, r0) == r0 - 1 && PdRefreshAt(v0 - per - 1, v0, per, r0) == r0 - 2, "backward (a vblank time in the future)");
    CHECK(PdRefreshAt(v0, v0, 0, r0) == 0 && PdRefreshAt(v0, v0, per, 0) == 0, "an unusable timing: 0");
    // 60 fps on 180 Hz, a steady phase: every picture 3 refreshes
    PdHistReset(&h);
    for (k = 0; k < 120; ++k) {
        const long long idx = PdRefreshAt(v0 + (long long)k * 3 * per + 100, v0, per, r0);
        if (prev) PdHistAdd(&h, idx - prev);
        prev = idx;
    }
    PdHistText(&h, t, sizeof t);
    CHECK(h.n[3] == 119 && h.pics == 119 && h.sum / h.pics == 3.0, "a steady 60: all 3 (%s)", t);
    // a drifting phase: 2, 4, 3 mix
    PdHistReset(&h);
    for (k = 0; k < 100; ++k) PdHistAdd(&h, k % 10 == 0 ? 2 : k % 10 == 1 ? 4 : 3);
    PdHistText(&h, t, sizeof t);
    CHECK(h.n[2] == 10 && h.n[4] == 10 && h.n[3] == 80 && strstr(t, "80 % on 3") && strstr(t, "2:10") && strstr(t, "4:10"), "a drift: %s", t);
    CHECK(!PdHistAdd(&h, -1) && !PdHistAdd(&h, 61) && PdHistAdd(&h, 9) && h.n[PD_BINS - 1] == 1, "a gap is not counted; 6 or more is one bin");
    PdHistReset(&h);
    PdHistText(&h, t, sizeof t);
    CHECK(strcmp(t, "no pictures") == 0, "empty");
    printf("pacediag: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
