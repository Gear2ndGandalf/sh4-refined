// v4.0.0: the Glitch effect of the subtitles: in a burst the blocks of a letter and the black behind them lie on each other at every Subtitle Size
// (reported 2026-12-31 from Playable Eileen's play test: the letters were scaled twice, their black once, so at any size but 1 the line looked doubled).
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "out\subglitch_cut.h"
static int g_n, g_bad;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { if (++g_bad <= 12) printf("FAIL line %d: ", __LINE__), printf(__VA_ARGS__), printf("\n"); } } while (0)
static int Near(float a, float b) { return fabsf(a - b) < 0.01f; }
int main(void)
{
    static const float kS[] = { 0.8f, 1.0f, 1.25f, 1.5f };
    static const int kEdge[] = { 0, 2, 3 };
    int e, k, t, g, b;
    for (e = 0; e < 3; ++e) for (k = 0; k < 4; ++k) for (t = 0; t < 60; ++t) for (g = 0; g < 12; ++g) {
        const float s = kS[k], x0 = 200.0f + 12.0f * g, y0 = 400.0f, x1 = x0 + 11.0f, y1 = y0 + 22.0f;
        Rec sh[4], gl[4];
        int n = 0;
        memset(&g_rng, 0, sizeof g_rng);
        g_rng.n0 = 0, g_rng.n1 = 12, g_rng.ax = 320.0f, g_rng.ay = 440.0f, g_rng.s = s, g_rng.edge = kEdge[e], g_rng.fx = SFX_GLITCH, g_rng.p = -1.0f;
        g_idx = g, g_edgeTick = t, g_burst = 1;
        g_recN = 0;
        SubShadowC(x0 + 2, y0 + 2, x1 + 2, y1 + 2, 0, 0, 1, 1, 0x80000000u, 0x80000000u);
        CHECK(g_recN == 4, "the black has %d parts", g_recN);
        memcpy(sh, g_rec, sizeof sh);
        g_recN = 0;
        SubGlyphC(x0, y0, x1, y1, 0, 0, 1, 1, 0x80808080u, 0x80808080u);
        CHECK(g_recN >= 4 && g_recN <= 12, "the letter has %d parts", g_recN);
        for (b = 0; b < g_recN && n < 4; ++b) {  // a block away from its place: red, blue, then the block itself
            if (g_rec[b].c0 >> 24 == 0x40) { ++b; gl[n++] = g_rec[++b]; } else gl[n++] = g_rec[b];
        }
        CHECK(n == 4, "%d blocks", n);
        for (b = 0; b < 4; ++b) {
            CHECK(Near(gl[b].x0 + 2 * s, sh[b].x0) && Near(gl[b].x1 + 2 * s, sh[b].x1), "size %.2f letter %d block %d: %.2f .. %.2f, its black %.2f .. %.2f", s, g, b, gl[b].x0, gl[b].x1, sh[b].x0, sh[b].x1);
            CHECK(Near(gl[b].y0 + 2 * s, sh[b].y0) && Near(gl[b].y1 + 2 * s, sh[b].y1), "size %.2f letter %d block %d: y %.2f .. %.2f, its black %.2f .. %.2f", s, g, b, gl[b].y0, gl[b].y1, sh[b].y0, sh[b].y1);
            CHECK(Near(gl[b].y0, g_rng.ay + (y0 + (y1 - y0) * b / 4 - g_rng.ay) * s), "size %.2f: block %d starts at y %.2f", s, b, gl[b].y0);
        }
        // outside a burst: as ever, one letter at the same place
        g_burst = 0, g_recN = 0;
        SubGlyphC(x0, y0, x1, y1, 0, 0, 1, 1, 0x80808080u, 0x80808080u);
        CHECK(g_recN == 1 && Near(g_rec[0].x0, g_rng.ax + (x0 - g_rng.ax) * s) && Near(g_rec[0].y0, gl[0].y0) && Near(g_rec[0].y1, gl[3].y1), "size %.2f: the letter at rest %.2f, %.2f", s, g_rec[0].x0, g_rec[0].y0);
    }
    printf("subglitch_test: %d checks, %d failed%s\n", g_n, g_bad, g_bad ? "" : ": passed");
    return g_bad != 0;
}
