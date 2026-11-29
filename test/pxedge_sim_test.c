// v3.63.1 PX363: native test of src\pxedge_sim.h (the picture edges: the light bottom row of the title / Options
// backdrop and the Load Game picture) and the audit of the other pixel edges (the 2D canvas, the black sides, the
// Borderless / Windowed client and the wrapper's fit). Build and run: test\build_pxedge_test.cmd. "pxedge_sim_test table"
// also prints the audit table (staging/v363_feedback/w9_edges/PLAN.md quotes it).
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include "../src/pxedge_sim.h"
#include "../src/views_sim.h"

static int g_fail, g_checks;
static void check(int ok, const char *what)
{
    ++g_checks;
    if (!ok) {
        ++g_fail;
        printf("FAIL %s\n", what);
    }
}

// sh4windowmod.c kSizes (the Resolution row's sizes per shape; a copy: keep it in step)
static const int kSizes[5][6][2] = {
    { { 640, 480 }, { 1024, 768 }, { 1280, 960 }, { 1600, 1200 }, { 2048, 1536 }, { 2880, 2160 } },
    { { 768, 480 }, { 1280, 800 }, { 1440, 900 }, { 1920, 1200 }, { 2560, 1600 }, { 3840, 2400 } },
    { { 854, 480 }, { 1280, 720 }, { 1366, 768 }, { 1920, 1080 }, { 2560, 1440 }, { 3840, 2160 } },
    { { 1720, 720 }, { 1920, 800 }, { 2560, 1080 }, { 3440, 1440 }, { 3840, 1600 }, { 5120, 2160 } },
    { { 1920, 540 }, { 2560, 720 }, { 3200, 900 }, { 3840, 1080 }, { 5120, 1440 }, { 7680, 2160 } },
};
static const char *const kShape[5] = { "4:3", "16:10", "16:9", "21:9", "32:9" };
// the user's two monitors (both 2560x1440), the tester's 3840x2160, and other common ones (a monitor whose size is not
// the window's)
static const int kMon[6][2] = { { 2560, 1440 }, { 3840, 2160 }, { 1920, 1080 }, { 3440, 1440 }, { 2560, 1080 }, { 1920, 1200 } };

// ---------------------------------------------------------------- 1. the bleed of the last row (the cause)
static void TestBleed(void)
{
    char b[160];
    int h, k;
    float e, w;
    // the user's 1440 rows: 0.34 with v3.42's half pixel, 0.19 with the game's own mapping
    w = PxBleed(1440, 448.0f, 0.5f, 0.0f, 0.0f);
    sprintf_s(b, sizeof b, "1440 rows, aligned: the last row takes %.3f of texel row 448 (0.344)", w);
    check(fabsf(w - 0.3444f) < 0.002f, b);
    w = PxBleed(1440, 448.0f, 0.0f, 0.0f, 0.0f);
    sprintf_s(b, sizeof b, "1440 rows, the game's own mapping: %.3f (0.189)", w);
    check(fabsf(w - 0.1889f) < 0.002f, b);
    check(PxBleed(2160, 448.0f, 0.5f, 0.0f, 0.0f) > 0.39f, "2160 rows, aligned: 0.40");
    check(PxBleed(768, 448.0f, 0.0f, 0.0f, 0.0f) == 0.0f, "768 rows, the game's own mapping: none");
    check(PxBleed(768, 448.0f, 0.5f, 0.0f, 0.0f) > 0.2f, "768 rows, aligned: 0.21");
    check(PxBleed(448, 448.0f, 0.5f, 0.0f, 0.0f) < 1e-4f, "448 rows (1:1), aligned: none");
    // the fix: none at any size, with or without the alignment, at every backend edge offset below half a pixel
    for (k = 0; k < 2; ++k)
        for (h = 240; h <= 4320; ++h)
            for (e = -0.49f; e <= 0.4901f; e += 0.01f) {
                w = PxBleed(h, 448.0f, k ? 0.5f : 0.0f, e, PX_INSET);
                if (w > 0.0f) {
                    sprintf_s(b, sizeof b, "the inset: %d rows, shift %d, offset %.2f: still %.4f of row 448", h, k, e, w);
                    check(0, b);
                    k = 2, h = 99999;
                    break;
                }
            }
    ++g_checks;
    // and without it the aligned mapping bleeds at every size above 448 rows (the line is not a 32:9 matter)
    for (h = 449; h <= 4320; ++h)
        if (!(PxBleed(h, 448.0f, 0.5f, 0.0f, 0.0f) > 0.0f)) {
            sprintf_s(b, sizeof b, "%d rows aligned: no bleed (expected some)", h);
            check(0, b);
            break;
        }
    ++g_checks;
}

// The last row's colour over a picture of grey p (alpha pa, 0..1) with the texture's row 448 grey q, alpha qa, blended
// (PS2 0x44 = source alpha) over a background d; bilinear on unpremultiplied texels as Direct3D 9 does.
static float LastRow(float wt, float p, float pa, float q, float qa, float d)
{
    const float c = p * (1.0f - wt) + q * wt, a = pa * (1.0f - wt) + qa * wt;
    return c * a + d * (1.0f - a);
}

static void TestColours(void)
{
    char b[200];
    const float w0 = PxBleed(1440, 448.0f, 0.5f, 0.0f, 0.0f), w1 = PxBleed(1440, 448.0f, 0.5f, 0.0f, PX_INSET);
    // a42d8d319a17db0b (the Options backdrop): the last picture row about 4, alpha 244 / 255; row 448 white, alpha 0
    const float before = LastRow(w0, 4.0f, 0.957f, 255.0f, 0.0f, 0.0f), after = LastRow(w1, 4.0f, 0.957f, 255.0f, 0.0f, 0.0f);
    // the black strips (colour 0, the grid's alpha) over a background of 40
    const float sb = LastRow(w0, 0.0f, 0.957f, 0.0f, 0.0f, 40.0f), sa = LastRow(w1, 0.0f, 0.957f, 0.0f, 0.0f, 40.0f);
    sprintf_s(b, sizeof b, "the Options backdrop's last row at 1440: %.0f before (a light row over a picture of 4), %.0f after", before, after);
    check(before > 50.0f && after < 5.0f, b);
    sprintf_s(b, sizeof b, "the black strips' last row over 40: %.1f before (see-through), %.1f after", sb, sa);
    check(sb > 10.0f && sa < 2.0f, b);
}

// ---------------------------------------------------------------- 2. the inset of a batch
// The Options grid as 0x523160 builds it (9 x 9 points, the inner ones moved up to 0.15 of a cell) and 0x552FA0 draws
// it (u = du * x + u0, v = dv * y + v0 over the layer's uv 0, 0, 512, 448), 128 triangles of 7 floats.
static int MakeGrid(float *vt, int rate0)
{
    float px[81], py[81];
    int x, y, n = 0, i, k;
    unsigned seed = 12345;
    if (rate0) {  // rate 0: one rectangle (GfxQueueRect: two triangles)
        static const float q[6][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 0 }, { 1, 1 }, { 0, 1 } };
        for (i = 0; i < 6; ++i, ++n) {
            float *p = vt + n * 7;
            memset(p, 0, 7 * sizeof(float));
            p[0] = q[i][0] * 512.0f, p[1] = q[i][1] * 448.0f, p[3] = 1.0f;
            p[5] = q[i][0] * 512.0f, p[6] = q[i][1] * 448.0f;
        }
        return n;
    }
    for (y = 0; y < 9; ++y)
        for (x = 0; x < 9; ++x) {
            float rx = 0.0f, ry = 0.0f;
            if (y && y < 8 && x && x < 8) {
                seed = seed * 1103515245u + 12345u, rx = ((float)((seed >> 16) & 0x7FFF) / 16383.5f - 1.0f) * 0.15f;
                seed = seed * 1103515245u + 12345u, ry = ((float)((seed >> 16) & 0x7FFF) / 16383.5f - 1.0f) * 0.15f;
            }
            px[y * 9 + x] = (float)(x * 0.125) + rx * 0.125f;
            py[y * 9 + x] = (float)(y * 0.125) + ry * 0.125f;
        }
    for (y = 1; y < 73; y += 9)  // the index list of 0x523160
        for (k = y; k < y + 8; ++k) {
            const int tri[2][3] = { { k - 1, k, k + 8 }, { k, k + 9, k + 8 } };
            for (i = 0; i < 6; ++i, ++n) {
                const int m = tri[i / 3][i % 3];
                float *p = vt + n * 7;
                memset(p, 0, 7 * sizeof(float));
                p[0] = px[m] * 512.0f, p[1] = py[m] * 448.0f, p[3] = 1.0f;
                p[5] = 512.0f * px[m], p[6] = py[m] * 448.0f;
            }
        }
    return n;
}

static void TestGridInset(void)
{
    static float vt[400 * 7], keep[400 * 7];
    char b[160];
    float r[4], tw, th;
    int pass, n, i, m, moved, bad;
    check(PxTexSize(512.0f, 512.0f, 0, 0, &tw, &th) && tw == 512.0f && th == 512.0f, "the grid's size arguments 512 x 512");
    check(PxTexSize(-1.0f, -1.0f, 512, 512, &tw, &th) && tw == 512.0f && th == 512.0f, "the Load picture: the header's size");
    check(!PxTexSize(-1.0f, -1.0f, 0, 512, &tw, &th), "a header of width 0: refused");
    check(!PxTexSize(-1.0f, -1.0f, 40000, 512, &tw, &th), "a header of 40000: refused");
    for (pass = 0; pass < 2; ++pass) {
        n = MakeGrid(vt, pass == 0);
        memcpy(keep, vt, sizeof vt);
        check(n == (pass == 0 ? 6 : 384), pass == 0 ? "rate 0: one rectangle, 6 vertices" : "the wobbling grid: 384 vertices");
        check(PxUvRange(vt, n, 7, r) && r[0] == 0.0f && r[2] == 512.0f && r[1] == 0.0f && r[3] == 448.0f, "u 0 .. 512, v 0 .. 448");
        m = PxEdgesInside(r, 512.0f, 512.0f);
        sprintf_s(b, sizeof b, "the grid (pass %d): only the bottom edge is inside the 512 x 512 texture (mask %d)", pass, m);
        check(m == PX_BOTTOM, b);
        moved = PxInsetVerts(vt, n, 7, r, m);
        bad = 0;
        for (i = 0; i < n; ++i) {
            const float *a = vt + i * 7, *o = keep + i * 7;
            if (a[0] != o[0] || a[1] != o[1] || a[5] != o[5]) ++bad;                // x, y, u never change
            if (o[6] == 448.0f ? a[6] != 447.5f : a[6] != o[6]) ++bad;              // only v 448 moves, to 447.5
        }
        sprintf_s(b, sizeof b, "the grid (pass %d): %d vertices moved (the bottom row's), %d wrong", pass, moved, bad);
        check(bad == 0 && moved == (pass == 0 ? 3 : 24), b);
        // a second flush of the same vertices (they are rebuilt each frame; if not, a second inset must not walk on)
        check(PxUvRange(vt, n, 7, r) && r[3] == 447.5f, "after the inset: v max 447.5");
        m = PxEdgesInside(r, 512.0f, 512.0f);
        moved = PxInsetVerts(vt, n, 7, r, m);
        check(PxUvRange(vt, n, 7, r) && r[3] == 447.0f, "a second inset of the same batch moves half a texel more (the game rebuilds it each frame)");
    }
}

static void TestOtherRects(void)
{
    float v[6 * 7], r[4];
    int i, m;
    static const float q[6][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 0 }, { 1, 1 }, { 0, 1 } };
    // an atlas cell u 64 .. 192, v 32 .. 96 of a 256 x 256 texture: all four edges inside
    for (i = 0; i < 6; ++i) {
        memset(v + i * 7, 0, 7 * sizeof(float));
        v[i * 7 + 5] = 64.0f + q[i][0] * 128.0f, v[i * 7 + 6] = 32.0f + q[i][1] * 64.0f;
    }
    check(PxUvRange(v, 6, 7, r), "the atlas cell's range");
    m = PxEdgesInside(r, 256.0f, 256.0f);
    check(m == (PX_BOTTOM | PX_RIGHT | PX_TOP | PX_LEFT), "an atlas cell: all four edges inside");
    PxInsetVerts(v, 6, 7, r, m);
    check(PxUvRange(v, 6, 7, r) && r[0] == 64.5f && r[2] == 191.5f && r[1] == 32.5f && r[3] == 95.5f, "an atlas cell: each edge half a texel in");
    // the whole texture: nothing inside (CLAMP)
    for (i = 0; i < 6; ++i) v[i * 7 + 5] = q[i][0] * 512.0f, v[i * 7 + 6] = q[i][1] * 512.0f;
    check(PxUvRange(v, 6, 7, r) && PxEdgesInside(r, 512.0f, 512.0f) == 0, "a picture as large as its texture: no edge");
    // a picture ending in the last texel (v 511.5 of 512): no whole texel beyond
    for (i = 0; i < 6; ++i) v[i * 7 + 6] = q[i][1] * 511.5f;
    check(PxUvRange(v, 6, 7, r) && !(PxEdgesInside(r, 512.0f, 512.0f) & PX_BOTTOM), "v 511.5 of 512: left alone");
    // too thin to move: a 1-texel line
    for (i = 0; i < 6; ++i) v[i * 7 + 6] = 100.0f + q[i][1];
    check(PxUvRange(v, 6, 7, r) && !(PxEdgesInside(r, 512.0f, 512.0f) & (PX_BOTTOM | PX_TOP)), "a 1-texel line: v left alone");
    // not finite
    {
        volatile float zero = 0.0f;
        v[5] = zero / zero;
    }
    check(!PxUvRange(v, 6, 7, r), "a NaN u: refused");
    check(!PxUvRange(v, 2, 7, r), "fewer than 3 vertices: refused");
    check(PxInsetVerts(NULL, 6, 7, r, PX_BOTTOM) == 0, "no vertices: nothing moved");
    check(!strcmp(PxEdgeNames(PX_BOTTOM), "bottom") && !strcmp(PxEdgeNames(PX_BOTTOM | PX_RIGHT), "bottom and right") &&
          !strcmp(PxEdgeNames(15), "several"), "the edge names");
}

// ---------------------------------------------------------------- 3. the audit: the 2D canvas and the black sides
// Every Resolution size: the aligned full-canvas quad [-0.5, w - 0.5) x [-0.5, h - 0.5) and the pillar quads cover the
// last row and the last column, the pillars meet the picture, at backend offsets up to 0.49 px either way.
static int Covered(float a, float b, float c) { return a <= c && c < b; }

static void TestCanvasEdges(void)
{
    char buf[200];
    int s, k, bad = 0;
    float e;
    for (s = 0; s < 5; ++s)
        for (k = 0; k < 6; ++k) {
            const int w = kSizes[s][k][0], h = kSizes[s][k][1];
            int left = 0, right = 0, n;
            float q[2][4];
            const double L = (3.0 * w - 4.0 * h) / 6.0;
            VwPillars(w, h, &left, &right);
            n = VwPillarQuads(w, h, left, right, q);
            for (e = -0.49f; e <= 0.4901f; e += 0.07f) {
                const float last = (float)(h - 1) + e, col = (float)(w - 1) + e;
                if (!Covered(-0.5f, (float)h - 0.5f, last) || !Covered(-0.5f, (float)h - 0.5f, e)) ++bad;   // rows h - 1 / 0
                if (!Covered(-0.5f, (float)w - 0.5f, col) || !Covered(-0.5f, (float)w - 0.5f, e)) ++bad;    // columns w - 1 / 0
                if (s > 0) {
                    // the 4:3 picture: [L - 0.5, w - L - 0.5); the pillars must reach past its edges
                    const float pl = (float)L - 0.5f, pr = (float)(w - L) - 0.5f;
                    if (n != 2 || q[0][2] < pl || q[1][0] > pr) ++bad;
                    if (!Covered(q[0][1], q[0][3], last) || !Covered(q[1][1], q[1][3], last)) ++bad;  // the pillars' last row
                    if (!Covered(q[1][0], q[1][2], col) || !Covered(q[0][0], q[0][2], e)) ++bad;     // the outer columns
                }
            }
        }
    sprintf_s(buf, sizeof buf, "the 2D canvas and the black sides cover row 0 / the last row and column 0 / the last column at all 30 sizes (%d misses)", bad);
    check(bad == 0, buf);
}

// ---------------------------------------------------------------- 4. the audit: Borderless and Windowed rectangles
static void PrintAudit(int table)
{
    int s, k, m, frac = 0, total = 0;
    if (table) printf("\nBorderless (the client = the monitor; GOG's wrapper fits the back buffer, aspect kept):\n");
    for (m = 0; m < 6; ++m) {
        if (table) printf("  monitor %dx%d:\n", kMon[m][0], kMon[m][1]);
        for (s = 0; s < 5; ++s) {
            if (table) printf("    %-5s", kShape[s]);
            for (k = 0; k < 6; ++k) {
                double x0, y0, x1, y1;
                const int whole = PxFitRect(kSizes[s][k][0], kSizes[s][k][1], kMon[m][0], kMon[m][1], &x0, &y0, &x1, &y1);
                ++total;
                frac += !whole;
                if (table)
                    printf(" %dx%d->%.1fx%.1f@%.1f,%.1f%s", kSizes[s][k][0], kSizes[s][k][1], x1 - x0, y1 - y0, x0, y0,
                           whole ? "" : "*");
            }
            if (table) printf("\n");
        }
    }
    if (table) printf("  (* = an edge of the picture falls between two pixels: that row / column is a blend of the picture and black,\n"
                      "   darker, never lighter; the wrapper's own rounding decides it)\n");
    printf("audit: %d of %d (size, monitor) pairs leave a fractional band edge in the wrapper's fit\n", frac, total);
    // Windowed: the client is ShapeWidth(h) = MulDiv(h, w, h0) (round to nearest) x h; the wrapper's fit then leaves at
    // most this many pixels of bar on each side
    {
        static const int kStdH[] = { 480, 540, 600, 720, 768, 800, 864, 900, 960, 1050, 1080, 1200, 1440, 1536, 1600, 1800, 2160, 2400 };
        double worst = 0.0;
        int i;
        for (s = 0; s < 5; ++s)
            for (k = 0; k < 6; ++k)
                for (i = 0; i < (int)(sizeof kStdH / sizeof kStdH[0]); ++i) {
                    const int ch = kStdH[i];
                    const long long num = (long long)ch * kSizes[s][k][0];
                    const int cw = (int)((num + kSizes[s][k][1] / 2) / kSizes[s][k][1]);  // MulDiv rounds to nearest
                    double x0, y0, x1, y1, bar;
                    PxFitRect(kSizes[s][k][0], kSizes[s][k][1], cw, ch, &x0, &y0, &x1, &y1);
                    bar = x0 > y0 ? x0 : y0;
                    if (bar > worst) worst = bar;
                }
        printf("audit: Windowed (client in the picture's shape, MulDiv): the wrapper's fit leaves at most %.3f px of bar on a side\n", worst);
        check(worst < 0.5, "Windowed: under half a pixel of bar");
    }
}

int main(int argc, char **argv)
{
    const int table = argc > 1 && !strcmp(argv[1], "table");
    TestBleed();
    TestColours();
    TestGridInset();
    TestOtherRects();
    TestCanvasEdges();
    PrintAudit(table);
    if (table) {
        int h;
        printf("\nThe last row's share of texel row 448 (aligned / the game's own / after the fix):\n");
        for (h = 480; h <= 2400; h += 120)
            printf("  %4d rows: %.3f / %.3f / %.3f\n", h, PxBleed(h, 448.0f, 0.5f, 0.0f, 0.0f), PxBleed(h, 448.0f, 0.0f, 0.0f, 0.0f),
                   PxBleed(h, 448.0f, 0.5f, 0.0f, PX_INSET));
    }
    printf("pxedge_sim_test: %d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
