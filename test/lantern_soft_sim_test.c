// lantern_soft_sim_test.c: v3.95.1 SOFT: the pure rules of the soft edge of the lantern's shadows (src\lantern_soft_sim.h).
#include <stdio.h>
#include "../src/lantern_soft_sim.h"
static int g_n, g_bad;
#define CK(c, ...) ((void)(++g_n, (c) ? 0 : (++g_bad, printf("BAD line %d: ", __LINE__), printf(__VA_ARGS__), printf("\n"))))
int main(void)
{
    static const int lines[] = { 720, 1080, 1440, 2160 };
    volatile float zero = 0.0f;
    float s[48], last = 0.0f;
    int i, k, p;
    for (i = 0; i < 4; ++i) {  // as long as asked, on every screen (what the hard edge cannot be: 1 pixel)
        const float px = LS_PX_DEF * lines[i] / 720.0f, off = LsOff(px), len = LsLength(off);
        printf("%d lines: taps %.2f away, %.1f pixels asked, %.1f made\n", lines[i], off, px, len);
        CK(len > px * 0.9f && len < px * 1.1f, "%d lines: %.2f for %.2f", lines[i], len, px);
        for (p = 0; p < 8; ++p) {
            LsProfile(off, p / 8.0f, s, 48);
            CK(s[0] < 0.5f, "little light beside the edge: %.3f", s[0]);
            CK(s[47] > 0.999f, "whole light away from it: %.4f", s[47]);
            for (k = 1; k < 48; ++k) {
                CK(s[k] >= s[k - 1] - 1e-5f, "never darker farther away (%d: %.4f, %.4f)", k, s[k - 1], s[k]);
                CK(s[k] - s[k - 1] < 1.6f / len, "no step to see (%d lines, %d: %.3f of a ramp of %.1f)", lines[i], k, s[k] - s[k - 1], len);
            }
        }
    }
    for (i = 0; i <= 40; ++i) { const float l = LsLength(LS_OFF_MAX * i / 40); CK(l >= last - 0.05f, "farther taps, longer ramp: %.3f after %.3f", l, last); last = l; }
    CK(fabsf(LsRamp(0.5f) - 0.2f) < 1e-5f && LsRamp(0.2f) == 0.0f && LsRamp(LS_FROM) == 0.0f && LsRamp(1.0f) == 1.0f && LsRamp(0.9f) > 0.999f, "the ramp's ends");
    CK(LsPx(0.0f) == 0.0f && LsPx(-3.0f) == 0.0f && LsPx(5.0f) == 5.0f && LsPx(99.0f) == LS_PX_MAX && LsPx(zero / zero) == LS_PX_DEF, "the number asked for");
    { const char *why = ""; int at = -1, e = PsLint(kLsAddPs, 64, &at, &why); CK(e == PSL_OK, "the shader has proven forms only: %d at %d (%s)", e, at, why); }
    printf("lantern_soft_sim_test: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
