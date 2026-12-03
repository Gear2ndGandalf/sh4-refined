// v3.66 CS366: ws_sim.h native test of the cut-scene round (staging/v365_next/cutscenes/DESIGN.md r1 section 6; the
// user's answers of 2026-12-01: FullWidth, pure fill at every width, window story looks without bars, flashes zoomed).
// 1. The words: FullWidth / Full Width -> WS_CUT_FILL, every written word reads back, Fill / Fill Screen stay No Bars
//    (v3.61's first build wrote Fill), an unknown word -> Vanilla with known 0; the hidden CutsceneWindowBars /
//    CutsceneFlash words.
// 2. WsCutFrame with Full Width: no crop at 4:3; at 16:10 / 16:9 a bar scene is No Bars' numbers exactly, a scene without
//    bars fills the width (zoom 1, no pillars); at 21:9 / 32:9 zoom 1, no pillars, the rows shown inside the 4:3 frame and
//    centred on the vanilla picture (51 .. 380), the frustum >= 1 + |shift|. All 34 sizes of ws363_test.
// 3. WsPeepLeadIn: the two lead-in pairs only.
// 4. WsFlashRect: no rect at 4:3; for every size x Cut-scene View x scene with / without bars the flash's rows 0 / 51 / 224 /
//    380 / 448 land on the screen NDC of the same 4:3-frame rows of the 3D picture (WsCutShows' mapping) in a crop, its
//    sides on the frame's sides; k <= S (never wider than the screen); Black Bars k = S centred; the guards.
//    v3.66 FIX1B R1: a shift beyond the frame is held at k - 1 (was: no rect); TestFlashWide: 16:9 / 21:9 / 32:9 x the three
//    views x bar records up to the most lopsided: a rect every time, on the 3D picture's rows, Full Width over the whole
//    screen, the same rect wherever v3.66's first rule (kept here) gave one.
// 5. WsFlashRoute's truth table (never ART while artAllowed is 0) and WsWinStoryBarsOff's.
// 6. --dump: the numbers of the preview sheet (tools/cs366_preview.py) as JSON.
// Build and run: test\build_ws365_test.cmd (cl /O2 x86, as build.cmd).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "../src/ws_sim.h"

static int g_fail, g_n;
static void Check(int ok, const char *what, double a, double b)
{
    ++g_n;
    if (!ok) {
        if (g_fail < 60) printf("FAIL  %s (%g, %g)\n", what, a, b);
        ++g_fail;
    }
}
#define CHECK(ok, what) Check((ok), (what), 0.0, 0.0)
#define CHECK2(ok, what, a, b) Check((ok), (what), (double)(a), (double)(b))

static const int kSizes[][2] = {
    { 640, 480 }, { 1024, 768 }, { 1280, 960 }, { 1600, 1200 }, { 2048, 1536 }, { 2880, 2160 },     // kSizes (sh4windowmod.c)
    { 768, 480 }, { 1280, 800 }, { 1440, 900 }, { 1920, 1200 }, { 2560, 1600 }, { 3840, 2400 },
    { 854, 480 }, { 1280, 720 }, { 1366, 768 }, { 1920, 1080 }, { 2560, 1440 }, { 3840, 2160 },
    { 1720, 720 }, { 1920, 800 }, { 2560, 1080 }, { 3440, 1440 }, { 3840, 1600 }, { 5120, 2160 },
    { 1920, 540 }, { 2560, 720 }, { 3200, 900 }, { 3840, 1080 }, { 5120, 1440 }, { 7680, 2160 },
    { 1680, 1050 }, { 1600, 900 }, { 1920, 822 }, { 1360, 768 },                                        // other screens
};
#define NSIZES ((int)(sizeof kSizes / sizeof kSizes[0]))
static const int kModes[3] = { WS_CUT_VANILLA, WS_CUT_ORIGINAL, WS_CUT_FILL };  // v3.70.1 P3: Original (a crop) in Black Bars' place

static void TestWords(void)
{
    static const struct { const char *s; int v, known; } k[] = {
        { "FullWidth", WS_CUT_FILL, 1 }, { "fullwidth", WS_CUT_FILL, 1 }, { " FULLWIDTH ", WS_CUT_FILL, 1 },
        { "Full Width", WS_CUT_FILL, 1 }, { "full width\r\n", WS_CUT_FILL, 1 },
        { "Fill", WS_CUT_VANILLA, 1 }, { "Fill Screen", WS_CUT_VANILLA, 1 }, { "No Bars", WS_CUT_VANILLA, 1 },
        { "Vanilla", WS_CUT_VANILLA, 1 }, { "", WS_CUT_FILL, 1 }, { "1", WS_CUT_VANILLA, 1 },  // v3.70.1 P3: empty = Full Width
        { "Wide", WS_CUT_FILL, 1 }, { "Black Bars", WS_CUT_FILL, 1 }, { "0", WS_CUT_FILL, 1 },  // v3.70.1 P3: Black Bars is gone
        { "Full", WS_CUT_FILL, 0 }, { "Full Widths", WS_CUT_FILL, 0 }, { "Width", WS_CUT_FILL, 0 }, { "2", WS_CUT_FILL, 0 },
    };
    char what[128];
    int i, known;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) {
        const int v = WsCutParse(k[i].s, &known);
        sprintf(what, "CutsceneView=\"%s\" reads %d (known %d)", k[i].s, v, known);
        CHECK(v == k[i].v && known == k[i].known, what);
    }
    CHECK(WS_CUT_N == 3 && !strcmp(kWsCutIni[WS_CUT_FILL], "FullWidth") && !strcmp(kWsCutIni[WS_CUT_VANILLA], "Zoom") &&
          !strcmp(kWsCutIni[WS_CUT_ORIGINAL], "Original"), "the ini words: Original / Zoom / FullWidth (v3.70.1 P3)");
    for (i = 0; i < WS_CUT_N; ++i) CHECK(WsCutParse(kWsCutIni[i], &known) == i && known, "every written word reads back");
    CHECK(WsWinBarsParse("", &known) == 1 && known && WsWinBarsParse("Off", &known) == 1 && known &&
          WsWinBarsParse("game", &known) == 0 && known && WsWinBarsParse("1", &known) == 0 && known &&
          WsWinBarsParse("Bars", &known) == 1 && !known, "CutsceneWindowBars: Off (default) / Game; unknown = Off");
    CHECK(WsFlashParse(NULL, &known) == 1 && known && WsFlashParse("Zoom", &known) == 1 && known &&
          WsFlashParse(" off ", &known) == 0 && known && WsFlashParse("0", &known) == 0 && known &&
          WsFlashParse("Art", &known) == 1 && !known, "CutsceneFlash: Zoom (default) / Off; unknown = Zoom");
}

static void TestFill(void)
{
    char what[160];
    int i, bars;
    for (i = 0; i < NSIZES; ++i) {
        const int w = kSizes[i][0], h = kSizes[i][1];
        const float G = WsShape(w, h);
        const int wide = G < 0.999f;
        for (bars = 0; bars <= 1; ++bars) {
            WsCut o, nb;
            float f, c, y0, y1, wd;
            WsVanillaPicture(bars, WS_BAR_TOP, WS_BAR_BOT, WS_NOBARS_PILLARS, &f, &c);
            WsCutFrame(G, WS_CUT_FILL, 1, f, c, &o);
            WsCutFrame(G, WS_CUT_VANILLA, 1, f, c, &nb);
            sprintf(what, "%dx%d bars %d: Full Width crops only wider than 4:3", w, h, bars);
            CHECK(o.crop == wide, what);
            if (!wide) {
                sprintf(what, "%dx%d bars %d: 4:3: the stock camera", w, h, bars);
                CHECK2(o.zoom == G && o.shift == 0.0f && o.pillar == 0.0f && o.frustum == 1.0f, what, o.zoom, G);
                continue;
            }
            WsCutShows(G, &o, &y0, &y1, &wd);
            sprintf(what, "%dx%d bars %d: zoom 1, no pillars, the full 4:3 width", w, h, bars);
            CHECK2(o.zoom == 1.0f && o.pillar == 0.0f && fabs(wd - 1.0f) < 1e-6, what, o.zoom, wd);
            sprintf(what, "%dx%d bars %d: the rows shown lie inside the 4:3 frame", w, h, bars);
            CHECK2(y0 >= -1.0f - 1e-5f && y1 <= 1.0f + 1e-5f, what, y0, y1);
            sprintf(what, "%dx%d bars %d: the shown height is G of the 4:3 height", w, h, bars);
            CHECK2(fabs((y1 - y0) * 0.5f - G) < 1e-5, what, (y1 - y0) * 0.5f, G);
            sprintf(what, "%dx%d bars %d: centred on the vanilla picture as far as the frame allows", w, h, bars);
            {
                const float lim = 1.0f - G, want = c > lim ? lim : c < -lim ? -lim : c;
                CHECK2(fabs((y0 + y1) * 0.5f - want) < 1e-5, what, (y0 + y1) * 0.5f, want);
            }
            sprintf(what, "%dx%d bars %d: the frustum holds the view (>= 1 + |shift|)", w, h, bars);
            CHECK2(o.frustum >= 1.0f + fabs(o.shift) - 1e-6f, what, o.frustum, o.shift);
            if (bars && G / f >= 1.0f) {  // 16:10 / 16:9 with bars: No Bars already fills the width: the same numbers
                sprintf(what, "%dx%d: a bar scene at 16:10 / 16:9 is No Bars' picture", w, h);
                CHECK2(o.zoom == nb.zoom && o.shift == nb.shift && o.pillar == nb.pillar && o.frustum == nb.frustum, what, o.shift, nb.shift);
            }
            if (!bars) {
                sprintf(what, "%dx%d: a scene without bars: No Bars has pillars, Full Width none", w, h);
                CHECK2(nb.pillar > 0.0f && o.pillar == 0.0f, what, nb.pillar, o.pillar);
            }
        }
        {
            WsCut o;
            WsCutFrame(G, WS_CUT_FILL, 0, 0.7344f, 0.0f, &o);
            sprintf(what, "%dx%d: Full Width outside a story scene: Hor+ as before", w, h);
            CHECK2(!o.crop && o.zoom == G && o.shift == 0.0f, what, o.zoom, G);
        }
    }
    {   // the design's numbers: 32:9 rows ~131 .. 300 (168 of the 329), shift +0.101; 21:9 rows ~89 .. 341
        WsCut o;
        float f, c, y0, y1, wd;
        WsVanillaPicture(1, WS_BAR_TOP, WS_BAR_BOT, WS_NOBARS_PILLARS, &f, &c);
        WsCutFrame(WsShape(5120, 1440), WS_CUT_FILL, 1, f, c, &o);
        WsCutShows(WsShape(5120, 1440), &o, &y0, &y1, &wd);
        CHECK2(fabs(224.0f * (1.0f + y0) - 131.5f) < 1.0f && fabs(224.0f * (1.0f + y1) - 299.5f) < 1.0f && fabs(o.shift - 0.101f) < 0.001f,
               "32:9: rows 131.5 .. 299.5, shift +0.101", 224.0f * (1.0f + y0), o.shift);
        WsCutFrame(WsShape(2560, 1080), WS_CUT_FILL, 1, f, c, &o);
        WsCutShows(WsShape(2560, 1080), &o, &y0, &y1, &wd);
        CHECK2(fabs(224.0f * (1.0f + y0) - 89.5f) < 1.0f && fabs(224.0f * (1.0f + y1) - 341.5f) < 1.0f,
               "21:9 (2560x1080): rows 89.5 .. 341.5", 224.0f * (1.0f + y0), 224.0f * (1.0f + y1));
        WsVanillaPicture(1, WS_BAR_TOP, WS_BAR_BOT, WS_NOBARS_FILL, &f, &c);
        CHECK(f > 0.7f, "the hidden CutsceneNoBars=Fill shapes only a scene without bars");
    }
}

static void TestLeadIn(void)
{
    CHECK(WsPeepLeadIn(0x61B6B8u, 0x32u) && WsPeepLeadIn(0x61B86Cu, 0x37u), "the two lead-ins (d_050, d_055)");
    CHECK(!WsPeepLeadIn(0x61B6B8u, 0x4Bu) && !WsPeepLeadIn(0x61B86Cu, 0x65u), "the mask views stay views");
    CHECK(!WsPeepLeadIn(0x61B6B8u, 0x37u) && !WsPeepLeadIn(0x61B86Cu, 0x32u), "the pairs are not crossed");
    CHECK(!WsPeepLeadIn(0x61B790u, 0x32u) && !WsPeepLeadIn(0x61B790u, 0x37u) && !WsPeepLeadIn(0x61B790u, 0u), "the later hole views");
    CHECK(!WsPeepLeadIn(0u, 0x32u) && !WsPeepLeadIn(0u, 0x37u) && !WsPeepLeadIn(0x69843Cu, 0x32u), "no record, the window");
}

// the screen NDC (y down) of canvas row y: Menus43's interface set maps canvas rows 0 .. 448 onto the screen's height
static double CanvasNdcY(double y) { return y / 224.0 - 1.0; }
static void TestFlash(void)
{
    static const int kRows[5] = { 0, 51, 224, 380, 448 };
    char what[200];
    float r[4];
    int i, mi, bars, j;
    CHECK(!WsFlashRect(1.0f, 1, 1.0f, 0.0f, r) && !WsFlashRect(1.001f, 0, 1.0f, 0.0f, r), "4:3: no rect (the stock draw)");
    {
        volatile float z0 = 0.0f;
        const float nan = z0 / z0;
        CHECK(!WsFlashRect(1.778f, 1, nan, 0.0f, r) && !WsFlashRect(1.778f, 1, 1.0f, nan, r) && !WsFlashRect(nan, 0, 1.0f, 0.0f, r),
              "a NaN zoom, shift or S: no rect");
    }
    CHECK(!WsFlashRect(1.778f, 1, 0.0f, 0.0f, r) && !WsFlashRect(1.778f, 1, 1.2f, 0.0f, r), "zoom 0, zoom > 1: no rect");
    {   // v3.66 FIX1B R1: a shift beyond the frame is held at the frame's edge (was: no rect, the stock 4:3 box)
        volatile float z0 = 0.0f;
        const float inf = 1.0f / z0;
        CHECK2(WsFlashRect(1.778f, 1, 1.0f, 1.5f, r) && fabs(r[1]) < 1e-3 && r[1] + r[3] >= 448.0f - 1e-3f,
               "a shift beyond the frame: held at k - 1 (the frame's top row on the screen's top row)", r[1], r[1] + r[3]);
        CHECK2(WsFlashRect(1.778f, 1, 1.0f, -1.5f, r) && fabs(r[1] + r[3] - 448.0f) < 1e-3 && r[1] <= 1e-3f,
               "a shift beyond the frame (up): held at -(k - 1) (the frame's bottom row on the screen's bottom row)", r[1], r[1] + r[3]);
        CHECK(!WsFlashRect(1.778f, 1, 1.0f, inf, r) && !WsFlashRect(1.778f, 1, 1.0f, -inf, r), "an infinite shift: no rect");
    }
    CHECK(!WsFlashRect(1.778f, 1, 0.3f, 0.0f, r), "a zoom that would make the flash smaller than the canvas: no rect");
    CHECK(!WsFlashRect(1.778f, 1, 1.0f, 0.0f, NULL), "no out: no rect");
    for (i = 0; i < NSIZES; ++i) {
        const int w = kSizes[i][0], h = kSizes[i][1];
        const float G = WsShape(w, h), S = (3.0f * w) / (4.0f * h);  // S as SetConstants2D's g_scale2d
        for (mi = 0; mi < 3; ++mi)
            for (bars = 0; bars <= 1; ++bars) {
                const int mode = kModes[mi];
                WsCut o;
                float f, c, y0, y1, wd;
                int ok;
                WsVanillaPicture(bars, WS_BAR_TOP, WS_BAR_BOT, WS_NOBARS_PILLARS, &f, &c);
                WsCutFrame(G, mode, 1, f, c, &o);
                ok = WsFlashRect(S, o.crop, o.zoom, o.shift, r);
                if (!(S > 1.001f)) {
                    sprintf(what, "%dx%d mode %d: 4:3: no rect", w, h, mode);
                    CHECK(!ok && WsFlashRoute(S, mode, o.crop, 1, 0) == WS_FLASH_STOCK, what);
                    continue;
                }
                sprintf(what, "%dx%d mode %d bars %d: a rect", w, h, mode, bars);
                CHECK(ok, what);
                if (!ok) continue;
                sprintf(what, "%dx%d mode %d bars %d: one k for x and y, 1 <= k <= S (never wider than the screen)", w, h, mode, bars);
                CHECK2(fabs(r[2] / 512.0f - r[3] / 448.0f) < 1e-5 && r[2] / 512.0f >= 0.999f && r[2] <= 512.0f * S + 1e-3f, what, r[2] / 512.0f, S);
                sprintf(what, "%dx%d mode %d bars %d: centred across", w, h, mode, bars);
                CHECK2(fabs(r[0] + 0.5f * r[2] - 256.0f) < 1e-3, what, r[0] + 0.5f * r[2], 256.0);
                if (0) {  // v3.70.1 P3: Black Bars (no crop) is gone; Original crops: the checks below
                    sprintf(what, "%dx%d Black Bars bars %d: k = S, centred down (the width filled)", w, h, bars);
                    CHECK2(!o.crop && fabs(r[2] / 512.0f - S) < 1e-5 && fabs(r[1] + 0.5f * r[3] - 224.0f) < 1e-3, what, r[2] / 512.0f, S);
                    continue;
                }
                sprintf(what, "%dx%d mode %d bars %d: in the crop k = zoom S", w, h, mode, bars);
                CHECK2(o.crop && fabs(r[2] / 512.0f - o.zoom * S) < 1e-5, what, r[2] / 512.0f, o.zoom * S);
                sprintf(what, "%dx%d mode %d bars %d: the flash's sides on the 3D frame's sides (zoom of the screen width)", w, h, mode, bars);
                CHECK2(fabs((r[2] / (512.0f * S)) - o.zoom) < 1e-5, what, r[2] / (512.0f * S), o.zoom);
                WsCutShows(G, &o, &y0, &y1, &wd);
                for (j = 0; j < 5; ++j) {
                    const double fy = kRows[j] / 224.0 - 1.0;                 // the 4:3 frame's row in 4:3 NDC
                    const double hh = G / o.zoom;                             // the screen's height in 4:3 heights
                    const double want = fy / hh + o.shift;                    // its screen NDC (WsCutShows inverted)
                    const double got = CanvasNdcY(r[1] + kRows[j] * (r[3] / 448.0));
                    sprintf(what, "%dx%d mode %d bars %d: flash row %d on the 3D picture's row", w, h, mode, bars, kRows[j]);
                    CHECK2(fabs(got - want) < 1e-4, what, got, want);
                }
                sprintf(what, "%dx%d mode %d bars %d: WsCutShows agrees (screen top / bottom)", w, h, mode, bars);
                CHECK2(fabs(CanvasNdcY(r[1] + (224.0 * (1.0 + y0)) * (r[3] / 448.0)) + 1.0) < 1e-4 &&
                       fabs(CanvasNdcY(r[1] + (224.0 * (1.0 + y1)) * (r[3] / 448.0)) - 1.0) < 1e-4, what, y0, y1);
            }
    }
}

// v3.66 FIX1B R1 (MODES_CUTSCENES_AUDIT_366 R1): v3.66's first WsFlashRect, kept here only to compare: it refused
// |shift| >= 1 (the 4:3 box drawn stock).
static int WsFlashRectV366(float S, int crop, float zoom, float shift, float *out)
{
    float k, cy;
    if (!out || !(S > 1.001f && S < 16.0f)) return 0;
    if (crop) {
        if (!(zoom > 0.0f && zoom <= 1.0001f) || !(shift > -1.0f && shift < 1.0f)) return 0;
        k = zoom * S;
        cy = 224.0f * (1.0f + shift);
    } else {
        k = S;
        cy = 224.0f;
    }
    if (k > S) k = S;
    if (!(k >= 0.999f)) return 0;
    out[0] = 256.0f - 256.0f * k;
    out[1] = cy - 224.0f * k;
    out[2] = 512.0f * k;
    out[3] = 448.0f * k;
    return 1;
}
// 16:9, 21:9 (two), 32:9 (two) x the three views x bar records from none and the stock pair to the most lopsided ones the
// game's records may hold (WsVanillaPicture keeps any pair with top + bot < 440): a rect every time; in a crop the flash's
// rows on the 3D picture's rows and, in Full Width, over the whole screen (no 4:3 box); wherever v3.66's first rule gave a
// rect, the same rect. The old rule's refusals happen only at 32:9 (G <= 0.5) with a picture centred 0.375 or more off.
static void TestFlashWide(void)
{
    static const int kWide[5][2] = { { 1920, 1080 }, { 2560, 1080 }, { 3440, 1440 }, { 5120, 1440 }, { 3840, 1080 } };
    static const int kBars[][3] = {  // bars, top, bot (rows of 448)
        { 0, 0, 0 }, { 1, WS_BAR_TOP, WS_BAR_BOT }, { 1, 0, 0 }, { 1, 0, 300 }, { 1, 300, 0 }, { 1, 0, 439 }, { 1, 439, 0 },
        { 1, 10, 200 }, { 1, 200, 10 }, { 1, 120, 40 }, { 1, 300, 200 } /* a strange record: the stock pair */ };
    static const int kRows[5] = { 0, 51, 224, 380, 448 };
    const int nb = (int)(sizeof kBars / sizeof kBars[0]);
    char what[220];
    int i, mi, b, j, oldNo[5] = { 0, 0, 0, 0, 0 };
    for (i = 0; i < 5; ++i) {
        const int w = kWide[i][0], h = kWide[i][1];
        const float G = WsShape(w, h), S = (3.0f * w) / (4.0f * h);
        for (mi = 0; mi < 3; ++mi)
            for (b = 0; b < nb; ++b) {
                const int mode = kModes[mi];
                WsCut o;
                float f, c, r[4], q[4];
                int ok, okOld;
                WsVanillaPicture(kBars[b][0], kBars[b][1], kBars[b][2], WS_NOBARS_PILLARS, &f, &c);
                WsCutFrame(G, mode, 1, f, c, &o);
                ok = WsFlashRect(S, o.crop, o.zoom, o.shift, r);
                okOld = WsFlashRectV366(S, o.crop, o.zoom, o.shift, q);
                sprintf(what, "%dx%d mode %d bars %d %d/%d: a rect (route ZOOM)", w, h, mode, kBars[b][0], kBars[b][1], kBars[b][2]);
                CHECK2(ok && WsFlashRoute(S, mode, o.crop, 1, 0) == WS_FLASH_ZOOM, what, o.shift, S);
                if (!ok) continue;
                if (!okOld) ++oldNo[i];
                if (okOld) {
                    sprintf(what, "%dx%d mode %d bars %d %d/%d: the same rect as v3.66's first rule", w, h, mode, kBars[b][0], kBars[b][1], kBars[b][2]);
                    CHECK2(fabs(r[0] - q[0]) < 1e-4 && fabs(r[1] - q[1]) < 1e-4 && fabs(r[2] - q[2]) < 1e-4 && fabs(r[3] - q[3]) < 1e-4,
                           what, r[1], q[1]);
                } else {
                    // (No Bars too, for a picture so thin that its zoom is 1 as Full Width's: G / f >= 1)
                    sprintf(what, "%dx%d mode %d bars %d %d/%d: v3.66's first rule refused only a zoom-1 crop at 32:9", w, h, mode, kBars[b][0], kBars[b][1], kBars[b][2]);
                    CHECK2(o.crop && o.zoom == 1.0f && G <= 0.5f && fabs(o.shift) >= 1.0f, what, o.shift, G);
                }
                if (0) {  // v3.70.1 P3: Black Bars is gone
                    sprintf(what, "%dx%d Black Bars bars %d %d/%d: k = S, centred (unchanged)", w, h, kBars[b][0], kBars[b][1], kBars[b][2]);
                    CHECK2(!o.crop && fabs(r[2] / 512.0f - S) < 1e-5 && fabs(r[1] + 0.5f * r[3] - 224.0f) < 1e-3, what, r[2] / 512.0f, S);
                    continue;
                }
                for (j = 0; j < 5; ++j) {
                    const double fy = kRows[j] / 224.0 - 1.0, hh = G / o.zoom;
                    const double want = fy / hh + o.shift, got = CanvasNdcY(r[1] + kRows[j] * (r[3] / 448.0));
                    sprintf(what, "%dx%d mode %d bars %d %d/%d: flash row %d on the 3D picture's row", w, h, mode, kBars[b][0], kBars[b][1],
                            kBars[b][2], kRows[j]);
                    CHECK2(fabs(got - want) < 1e-4, what, got, want);
                }
                sprintf(what, "%dx%d mode %d bars %d %d/%d: the flash covers the screen's rows (no 4:3 box)", w, h, mode, kBars[b][0], kBars[b][1], kBars[b][2]);
                CHECK2(r[1] <= 1e-3f && r[1] + r[3] >= 448.0f - 1e-3f, what, r[1], r[1] + r[3]);
                if (mode == WS_CUT_FILL) {
                    sprintf(what, "%dx%d Full Width bars %d %d/%d: the flash covers the screen's width (k = S)", w, h, kBars[b][0], kBars[b][1], kBars[b][2]);
                    CHECK2(fabs(r[2] / 512.0f - S) < 1e-5 && r[0] <= 256.0f - 256.0f * S + 1e-3f, what, r[2] / 512.0f, S);
                }
            }
    }
    CHECK2(oldNo[0] == 0 && oldNo[1] == 0 && oldNo[2] == 0, "16:9 / 21:9: v3.66's first rule never refused", oldNo[1], oldNo[2]);
    CHECK2(oldNo[3] > 0 && oldNo[4] > 0, "32:9: v3.66's first rule refused the lopsided pictures (the audit's R1), now drawn", oldNo[3], oldNo[4]);
    {   // 32:9 Full Width, a picture far above the middle: the design's numbers by hand (h = 0.375, lim 0.625, shift 1.667)
        WsCut o;
        float f, c, r[4];
        const float G = WsShape(5120, 1440), S = 5120.0f * 3.0f / (4.0f * 1440.0f);
        WsVanillaPicture(1, 0, 400, WS_NOBARS_PILLARS, &f, &c);
        WsCutFrame(G, WS_CUT_FILL, 1, f, c, &o);
        CHECK2(fabs(o.shift - 1.6667f) < 1e-3 && !WsFlashRectV366(S, o.crop, o.zoom, o.shift, r), "32:9 top picture: shift +1.667 (v3.66 refused)",
               o.shift, 0);
        CHECK2(WsFlashRect(S, o.crop, o.zoom, o.shift, r) && fabs(r[1]) < 1e-2 && fabs(r[3] / 448.0f - S) < 1e-5,
               "32:9 top picture: the flash's top row on the screen's top row, the width filled", r[1], r[3] / 448.0f);
    }
}

static void TestRoute(void)
{
    static const float kS[5] = { 1.0f, 1.2f, 1.3333334f, 1.7777778f, 2.6666667f };
    char what[160];
    int si, m, crop, ini, art;
    for (si = 0; si < 5; ++si)
        for (m = 0; m < WS_CUT_N; ++m)
            for (crop = 0; crop <= 1; ++crop)
                for (ini = 0; ini <= 1; ++ini) {
                    const int rt = WsFlashRoute(kS[si], m, crop, ini, 0);
                    const int want = !(kS[si] > 1.001f) || !ini ? WS_FLASH_STOCK : WS_FLASH_ZOOM;
                    sprintf(what, "route S %.3f mode %d crop %d ini %d: %d (want %d; never ART in v3.66)", kS[si], m, crop, ini, rt, want);
                    CHECK(rt == want, what);
                    for (art = 0; art <= 1; ++art) {
                        const int ra = WsFlashRoute(kS[si], m, crop, ini, art);
                        sprintf(what, "route S %.3f mode %d crop %d ini %d art %d: ART only Black Bars outside a crop", kS[si], m, crop, ini, art);
                        CHECK((ra == WS_FLASH_ART) == (art && m == WS_CUT_ORIGINAL && !crop && kS[si] > 1.001f && ini), what);
                    }
                }
    CHECK(WsFlashRoute(1.7777778f, -1, 1, 1, 0) == WS_FLASH_STOCK && WsFlashRoute(1.7777778f, WS_CUT_N, 1, 1, 0) == WS_FLASH_STOCK &&
          WsFlashRoute(-1.0f, WS_CUT_VANILLA, 1, 1, 0) == WS_FLASH_STOCK, "route: a bad mode or S: STOCK");
}

static void TestWinStory(void)
{
    static const float kShape[3] = { 1.0f, 0.75f, 0.375f };
    char what[160];
    int win, story, si, m, look, off;
    for (win = 0; win <= 1; ++win)
        for (story = 0; story <= 1; ++story)
            for (si = 0; si < 3; ++si)
                for (m = 0; m < WS_CUT_N; ++m)
                    for (look = 0; look <= 1; ++look)
                        for (off = 0; off <= 1; ++off) {
                            const int got = WsWinStoryBarsOff(win, story, kShape[si], m, look, off);
                            const int want = win && story && kShape[si] < 0.999f && m != WS_CUT_ORIGINAL && look && off;  // v3.70.1 P3: Original keeps the bars
                            sprintf(what, "window %d story %d G %.3f mode %d look %d barsOff %d: %d", win, story, kShape[si], m, look, off, got);
                            CHECK(got == want, what);
                        }
    CHECK(!WsWinStoryBarsOff(1, 1, 0.75f, 3, 1, 1) && !WsWinStoryBarsOff(1, 1, 0.75f, -1, 1, 1) && !WsWinStoryBarsOff(1, 1, 0.0f, 1, 1, 1),
          "window story: a bad mode or shape keeps the bars");
}

// v3.69 I2: Room 302's hole scenes (flag [0xFD5C60] without the window story key and without a story track): no bars at
// 16:9 / 21:9 / 32:9 in No Bars and Full Width, the game's bars at 4:3, with Black Bars, with barsOff = 0
static void TestHole(void)
{
    int si, m, flag, story, track, off;
    for (si = 0; si < 4; ++si)
        for (m = 0; m < WS_CUT_N; ++m)
            for (flag = 0; flag <= 1; ++flag)
                for (story = 0; story <= 1; ++story)
                    for (track = 0; track <= 1; ++track)
                        for (off = 0; off <= 1; ++off) {
                            const float g = si == 0 ? 1.0f : (4.0f / 3.0f) * (si == 1 ? 9.0f / 16 : si == 2 ? 9.0f / 21 : 9.0f / 32);
                            const int got = WsHoleBarsOff(flag, story, track, g, m, off);
                            const int want = flag && !story && !track && g < 0.999f && m != WS_CUT_ORIGINAL && off;  // v3.70.1 P3
                            char what[160];
                            sprintf(what, "hole shape %.3f mode %d flag %d story %d track %d barsOff %d: %d", g, m, flag, story, track, off, got);
                            CHECK(got == want, what);
                        }
    CHECK(WsHoleBarsOff(1, 0, 0, 0.75f, WS_CUT_VANILLA, 1), "hole: 16:9 No Bars drops the bars");
    CHECK(!WsHoleBarsOff(1, 0, 0, 0.75f, WS_CUT_ORIGINAL, 1), "hole: Original keeps the bars (v3.70.1 P3; was Black Bars)");
    CHECK(!WsHoleBarsOff(1, 0, 0, 1.0f, WS_CUT_VANILLA, 1), "hole: 4:3 keeps the bars");
    CHECK(!WsHoleBarsOff(1, 1, 0, 0.75f, WS_CUT_VANILLA, 1), "hole: the window story look is WsWinStoryBarsOff's");
    CHECK(!WsHoleBarsOff(1, 0, 0, 0.75f, -1, 1) && !WsHoleBarsOff(1, 0, 0, 0.0f, WS_CUT_VANILLA, 1), "hole: a bad mode or shape keeps the bars");
}

// the preview sheet's numbers (tools/cs366_preview.py): per shape and Cut-scene View, a bar scene's 3D window in 4:3 NDC
// rows, the pillars and the flash rect
static void Dump(void)
{
    static const int kShow[][2] = { { 1024, 768 }, { 1920, 1200 }, { 2560, 1440 }, { 2560, 1080 }, { 5120, 1440 } };
    int i, mi, first = 1;
    printf("[\n");
    for (i = 0; i < 5; ++i)
        for (mi = 0; mi < 3; ++mi) {
            const int w = kShow[i][0], h = kShow[i][1], mode = kModes[mi];
            const float G = WsShape(w, h), S = (3.0f * w) / (4.0f * h);
            WsCut o;
            float f, c, y0, y1, wd, r[4] = { 0.0f, 0.0f, 512.0f, 448.0f };
            WsVanillaPicture(1, WS_BAR_TOP, WS_BAR_BOT, WS_NOBARS_PILLARS, &f, &c);
            WsCutFrame(G, mode, 1, f, c, &o);
            WsCutShows(G, &o, &y0, &y1, &wd);
            if (WsFlashRoute(S, mode, o.crop, 1, 0) == WS_FLASH_ZOOM) WsFlashRect(S, o.crop, o.zoom, o.shift, r);
            printf("%s {\"w\": %d, \"h\": %d, \"mode\": \"%s\", \"S\": %.6f, \"G\": %.6f, \"crop\": %d, \"zoom\": %.6f, \"shift\": %.6f, "
                   "\"pillar\": %.6f, \"y0\": %.6f, \"y1\": %.6f, \"flash\": [%.4f, %.4f, %.4f, %.4f]}\n", first ? " " : ",", w, h,
                   mode == WS_CUT_FILL ? "Full Width" : mode == WS_CUT_VANILLA ? "No Bars" : "Black Bars", S, G, o.crop, o.zoom,
                   o.shift, o.pillar, y0, y1, r[0], r[1], r[2], r[3]);
            first = 0;
        }
    printf("]\n");
}

int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "--dump")) {
        Dump();
        return 0;
    }
    TestWords();
    TestFill();
    TestLeadIn();
    TestFlash();
    TestFlashWide();  // v3.66 FIX1B R1
    TestRoute();
    TestWinStory();
    TestHole();  // v3.69 I2
    printf("ws365_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
