// v3.69.0 P1 I3: movie_sim.h native test: the words, the scale per shape / mode / movie, the quad, the rows shown.
// Build and run: test\build_movie_test.cmd (cl /O2 x86, as build.cmd).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "../src/movie_sim.h"

static int g_fail, g_n;
static void Check(int ok, const char *what, double a, double b)
{
    ++g_n;
    if (!ok) {
        if (g_fail < 40) printf("FAIL  %s (%g, %g)\n", what, a, b);
        ++g_fail;
    }
}
#define CHECK(ok, what) Check((ok), (what), 0.0, 0.0)
#define CHECK2(ok, what, a, b) Check((ok), (what), (double)(a), (double)(b))
static int Near(double a, double b) { return fabs(a - b) < 1e-3; }
static float G(double w, double h) { return (float)((4.0 / 3.0) * h / w); }  // ws_sim.h WsShape

int main(void)
{
    static const struct { const char *name; double w, h; double fill, zoom; int r0, r1z; } kShape[] = {
        { "4:3", 4, 3, 1.0, 1.0, 0, 480 },
        { "16:10", 16, 10, 1.2, 1.2, 0, 0 },
        { "16:9", 16, 9, 4.0 / 3.0, 4.0 / 3.0, 60, 420 },    // Fill: rows 60..420 centred on 240 (fix 2: Zoom is 480 / active rows now)
        { "21:9", 21, 9, 0, 0, 0, 0 },
        { "32:9", 32, 9, 32.0 / 9.0 * 0.75, 1.3636364, 0, 0 },
    };
    int i, m, known, a, b;
    float x0, y0, x1, y1;
    // words
    CHECK(MvParse("Original", &known) == MV_PILLAR && known, "Original (v3.69 words)");
    CHECK(MvParse("FullWidth", &known) == MV_FILL && known && MvParse("full width", &known) == MV_FILL && known, "FullWidth / Full Width");
    CHECK(!strcmp(MvIni(MV_PILLAR), "Original") && !strcmp(MvIni(MV_ZOOM), "Zoom") && !strcmp(MvIni(MV_FILL), "FullWidth"), "the ini words written");
    CHECK(MvParse("Pillarbox", &known) == MV_PILLAR && known, "Pillarbox (the older word)");
    CHECK(MvParse("zoom", &known) == MV_ZOOM && known, "zoom (any case)");
    CHECK(MvParse("FILL", &known) == MV_FILL && known, "FILL (the older word)");
    CHECK(MvParse("", &known) == MV_ZOOM && known, "empty = the default Zoom");
    CHECK(MvParse("0", &known) == MV_PILLAR && MvParse("1", &known) == MV_ZOOM && MvParse("2", &known) == MV_FILL, "digits");
    CHECK(MvParse("Wide", &known) == MV_ZOOM && !known, "an unknown word = Zoom, known 0");
    CHECK(MvParse(NULL, &known) == MV_ZOOM && known, "NULL");
    for (m = 0; m < MV_N; ++m) CHECK(MvParse(MvIni(m), &known) == m && known, "MvIni round trip");
    // scale per shape x mode
    for (i = 0; i < 5; ++i) {
        const float g = G(kShape[i].w, kShape[i].h);
        const double S = (kShape[i].w / kShape[i].h) / (4.0 / 3.0);
        char what[120];
        sprintf(what, "%s Pillarbox 1", kShape[i].name);
        CHECK2(MvScale(MV_PILLAR, g, 5) == 1.0f, what, MvScale(MV_PILLAR, g, 5), 1);
        sprintf(what, "%s Fill = S", kShape[i].name);
        CHECK2(Near(MvScale(MV_FILL, g, 5), S), what, MvScale(MV_FILL, g, 5), S);
        sprintf(what, "%s Zoom = 480 / active rows (fix 2: the same on every wide screen)", kShape[i].name);
        CHECK2(i == 0 ? MvScale(MV_ZOOM, g, 5) == 1.0f : Near(MvScale(MV_ZOOM, g, 5), 480.0 / 350.0), what, MvScale(MV_ZOOM, g, 5), 480.0 / 350.0);
        sprintf(what, "%s title movie 4:3 in every mode", kShape[i].name);
        CHECK(MvScale(MV_FILL, g, 0) == 1.0f && MvScale(MV_ZOOM, g, 0) == 1.0f && MvScale(MV_PILLAR, g, 0) == 1.0f, what);
    }
    CHECK(MvScale(MV_FILL, 1.0f, 3) == 1.0f && MvScale(MV_ZOOM, 1.0f, 3) == 1.0f, "4:3 shape: unchanged");
    CHECK(MvScale(MV_FILL, 0.0f, 3) == 1.0f && MvScale(MV_FILL, 1.5f, 3) == 1.0f && MvScale(MV_FILL, -1.0f, 3) == 1.0f, "a bad shape: unchanged");
    CHECK(MvScale(7, G(16, 9), 3) == 1.0f && MvScale(-1, G(16, 9), 3) == 1.0f, "a bad mode: unchanged");
    // the numbers of research R2: 16:9 Fill / Zoom rows 60..420; 21:9 Fill rows 105..375 (S 1.778); 32:9 Fill rows 150..330
    // movie 3 (an ending, rows 54..404, centre 229): Fill is centred on the active rows now (fix 2)
    {
        float s = MvScale(MV_FILL, G(16, 9), 3);
        MvRect(s, MvCentre(MV_FILL, 3), &x0, &y0, &x1, &y1);
        MvRows(s, y0, &a, &b);
        CHECK2(a == 49 && b == 409, "16:9 Fill: rows 49..409 (360 rows centred on the active rows' middle 229)", a, b);
        CHECK2(a <= 54 && b >= 404, "16:9 Fill: every active row (54..404) is on the screen", a, b);
        s = MvScale(MV_FILL, G(64, 27), 3);
        MvRect(s, MvCentre(MV_FILL, 3), &x0, &y0, &x1, &y1);
        MvRows(s, y0, &a, &b);
        CHECK2(a == 94 && b == 364, "21:9 (64:27) Fill: rows 94..364 (270 rows around 229)", a, b);
        s = MvScale(MV_FILL, G(32, 9), 3);
        MvRect(s, MvCentre(MV_FILL, 3), &x0, &y0, &x1, &y1);
        MvRows(s, y0, &a, &b);
        CHECK2(a == 139 && b == 319, "32:9 Fill: rows 139..319 (180 rows around 229)", a, b);
    }
    MvRows(1.0f, 0.0f, &a, &b);
    CHECK2(a == 0 && b == 480, "s 1: all rows", a, b);
    // the quad: centred, the stock quad at s 1, symmetric
    MvRect(1.0f, 240.0f, &x0, &y0, &x1, &y1);
    CHECK(x0 == 0.0f && y0 == 0.0f && x1 == 640.0f && y1 == 480.0f, "s 1: the stock quad (0,0)-(640,480)");
    MvRect(2.0f, 240.0f, &x0, &y0, &x1, &y1);
    CHECK(x0 == -320.0f && x1 == 960.0f && y0 == -240.0f && y1 == 720.0f, "s 2: around the centre");
    CHECK(MvCentre(MV_PILLAR, 3) == 240.0f && MvScale(MV_PILLAR, G(16, 9), 3) == 1.0f, "Original: the stock quad, no shift");
    // ---- fix 2 (MOV-ZOOM-001 / audit R2): Zoom removes the baked bars at every wide shape, for every movie, centred on its active rows
    {
        static const struct { const char *name; double w, h; } kWide[] = { { "16:10", 16, 10 }, { "16:9", 16, 9 }, { "21:9", 64, 27 }, { "32:9", 32, 9 }, { "5:3", 5, 3 }, { "1.4:1", 1.4, 1 } };
        int id, k, bad = 0, badEdge = 0, badSide = 0, badCover = 0;
        for (id = 1; id <= 13; ++id) {
            int top, bot;
            MvActive(id, &top, &bot);
            for (k = 0; k < 6; ++k) {
                const float g = G(kWide[k].w, kWide[k].h), s = MvScale(MV_ZOOM, g, id), c = MvCentre(MV_ZOOM, id);
                double a0, a1;
                MvRect(s, c, &x0, &y0, &x1, &y1);
                a0 = (0.0 - y0) / s, a1 = (480.0 - y0) / s;  // the source rows on the screen (canvas rows 0..480)
                if (a0 < top - 0.01 || a1 > bot + 0.01) ++bad;                                  // a baked-bar row visible
                if (fabs(a0 - top) > 0.01 || fabs(a1 - bot) > 0.01) ++badEdge;                  // not exactly the active rows
                if (y0 > 0.001f || y1 < 479.999f) ++badCover;                                   // the quad covers the canvas
                if (fabs((x0 + x1) * 0.5 - 320.0) > 0.001) ++badSide;                          // centred sideways
            }
        }
        CHECK2(bad == 0, "Zoom: no baked-bar row is visible (movies 1..13 x 16:10, 16:9, 21:9, 32:9, 5:3, 1.4:1)", bad, 0);
        CHECK2(badEdge == 0, "Zoom: the visible rows are exactly the movie's active rows", badEdge, 0);
        CHECK2(badCover == 0 && badSide == 0, "Zoom: the quad covers the canvas rows, centred sideways", badCover, badSide);
    }
    {  // the numbers per shape for an ending (rows 54..404): 16:10 and 16:9 crop the sides a little, 21:9 / 32:9 keep the picture's 1.82:1 with black sides
        const float s = MvScale(MV_ZOOM, G(16, 9), 3);
        const double screenW = 640.0 * (16.0 / 9.0) / (4.0 / 3.0);  // the 16:9 screen's width in canvas units (853.3)
        CHECK2(Near(s, 480.0 / 350.0) && 640.0 * s > screenW, "16:9 Zoom: the picture is wider than the screen: the sides are cropped a little", 640.0 * s, screenW);
        CHECK2(640.0 * s - screenW < 30.0, "16:9 Zoom: less than 30 canvas units of width lost", 640.0 * s - screenW, 0);
        CHECK2(640.0 * s > 640.0 * (16.0 / 10.0) / (4.0 / 3.0), "16:10 Zoom: the sides are cropped more", 0, 0);
        CHECK2(640.0 * s < 640.0 * (64.0 / 27.0) / (4.0 / 3.0), "21:9 Zoom: black sides", 0, 0);
    }
    // per movie: the table (cropdetect on the user's files); the picture centres: m_01 240, m_02..06 229, m_07/08/10..13 240, m_09 241; unknown ids: 64..416 centred
    {
        int t, b;
        MvActive(2, &t, &b);
        CHECK2(t == 54 && b == 404 && MvCentre(MV_ZOOM, 2) == 229.0f, "m_02 = rows 54..404, centre 229", t, b);
        MvActive(10, &t, &b);
        CHECK2(t == 64 && b == 416 && MvCentre(MV_ZOOM, 10) == 240.0f, "m_10 = rows 64..416, centre 240", t, b);
        MvActive(9, &t, &b);
        CHECK2(t == 66 && b == 416, "m_09 = rows 66..416", t, b);
        MvActive(99, &t, &b);
        CHECK2(t == 64 && b == 416 && MvCentre(MV_ZOOM, 99) == 240.0f, "an unknown id: 64..416, centred", t, b);
        MvActive(-3, &t, &b);
        CHECK2(t == 64 && b == 416, "a negative id: the default", t, b);
        CHECK(MvScale(MV_ZOOM, G(16, 9), 99) == 480.0f / 352.0f, "an unknown id: scale 480 / 352");
        CHECK(MvScale(MV_ZOOM, 1.0f, 2) == 1.0f && MvScale(MV_ZOOM, G(16, 9), 0) == 1.0f, "Zoom: 4:3 and the title movie stay 1");
    }
    // the shift clamp: a small s (a barely wide screen with Full Width) never leaves a black strip above or below the quad
    {
        int ok = 1;
        float s;
        for (s = 1.001f; s < 1.5f; s += 0.003f) {
            MvRect(s, 229.0f, &x0, &y0, &x1, &y1);
            ok &= y0 <= 0.0f && y1 >= 480.0f && fabs((y1 - y0) - 480.0 * s) < 0.01;
        }
        CHECK(ok, "MvRect: the quad always covers rows 0..480 (shift clamped), its height is 480 * s");
    }
    CHECK(MvStockQuad(0, 0, 640, 480, 0, 0, 640, 480) && !MvStockQuad(0, 0, 640, 480, 0, 0, 640, 479) && !MvStockQuad(1, 0, 640, 480, 0, 0, 640, 480),
          "only the stock full-frame quad is rescaled");
    // v3.69 fix 1 (P1-MOV-001): the Options snapshot test (movies.inc MvChanged / MvDiscard use it): changed = a snapshot is on and the mode differs
    {
        int m, s, ok = 1;
        for (m = 0; m < MV_N; ++m)
            for (s = 0; s < MV_N; ++s) ok &= MvDirty(1, m, s) == (m != s) && !MvDirty(0, m, s);
        CHECK(ok, "Movies: changed only with a snapshot on and a different mode (all 9 pairs)");
        CHECK(!strcmp(MvIni(MV_PILLAR), "Original") && MvParse(MvIni(MV_FILL), &ok) == MV_FILL && ok, "Movies: the discard writes back the snapshot's ini word, which reads back as itself");
    }
    printf("movie_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
