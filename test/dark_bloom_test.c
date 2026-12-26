// v3.91 GLOW: what the Bloom row is drawn with under Pitch Black (post_sim.h PpBloomK, the call post.inc PpPass makes)
#include <stdio.h>
#include <math.h>
#include "../src/post_sim.h"
static int g_n, g_fail;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)
int main(void)
{
    int level, f, w, i;
    for (level = 0; level < PPB_N; ++level) for (f = 0; f < PP_FILTERS; ++f) for (w = 0; w < 4; w += 1) {
        const float k = level ? kPpBloom[level].k : 0.0f;
        const int on = level && PpWith(kPpBloomWith, f);  // b3's doB
        VgLook v0, v1;
        if (w == 2) continue;
        CHECK(PpBloomK(level, k, 0.0f, f, w) == (on ? k : -1.0f), "pitch 0 is b3 (%d %d %d)", level, f, w);
        for (i = 1; i < 4; ++i) CHECK(PpBloomK(level, k, 0.25f * i, f, w) == (!on ? -1.0f : w ? k * (1.0f - 0.25f * i) : k), "scaled (%d %d %d %d)", level, f, w, i);
        CHECK(PpBloomK(level, k, 1.0f, f, w) == (on && !w ? k : -1.0f), "pitch 1: no pass, the preview keeps it (%d %d %d)", level, f, w);
        // the scene (cut-scenes are the scene) and the kept pause picture: one path
        CHECK(PpBloomK(level, k, 0.5f, f, 1) == PpBloomK(level, k, 0.5f, f, 3), "pause as the scene (%d %d)", level, f);
        // the special filters' glow takes no pitch, and the filters that have one never draw the row's Bloom
        memset(&v0, 0, sizeof v0), memset(&v1, 0, sizeof v1);
        CHECK(VgLookFor(f, level, &v0) == VgLookFor(f, level, &v1) && !memcmp(&v0, &v1, sizeof v0), "the glow (%d %d)", f, level);
        if (VgKind(f) != VG_NONE) CHECK(!on, "a vision draws its glow, not the row's (%d)", f);
    }
    printf("dark_bloom_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
