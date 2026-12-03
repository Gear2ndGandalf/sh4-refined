// v3.70.1 P3: Display > Wide Screen (staging/options_layout/v3701/WIDESCREEN_WORDS.md; the user, 2026-12-03): the pure rules
// of the three rows over src/ws_sim.h, src/movie_sim.h and src/menuwide_sim.h:
//  1. [Window] CutsceneView: Original / Zoom / FullWidth, the old words (Vanilla / 1 -> Zoom, Wide / 0 -> FullWidth),
//     the default Full Width (an ini without the key), unknown text -> Full Width, the one-time word rewrite (value kept);
//  2. Cutscenes Original: the whole 4:3 frame in the middle (zoom G, shift 0, pillars (1 - G) / 2, the game's bars kept),
//     the views stay Hor+, the window story looks / hole scenes keep the bars, a memory flash lands on the stock 4:3 box;
//  3. [Window] Movies: the default Full Width;
//  4. [Window] MenuSides: FullWidth (new, the default, also for an unknown word), the row's order Wide Art / Black / Full
//     Width, Wide Art for every picture Full Width does not enlarge, MwFullScale (the backdrop enlarged to the width);
//  5. the 4:3 grey: WsNarrow at 4:3, 5:4 and a bad size; not at 16:10 and wider.
// Build: test\build_ws3701_test.cmd (x86 /O2 /W3 as build.cmd).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "../src/ws_sim.h"
#include "../src/movie_sim.h"
#include "../src/menuwide_sim.h"

static int g_n, g_fail;
#define CHECK(c, what) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL: %s\n", what); } } while (0)

static void TestCutWords(void)
{
    static const struct { const char *s; int v, known; const char *word; } k[] = {
        { "", WS_CUT_FILL, 1, NULL },                                     // no key: the new default, nothing written
        { "Original", WS_CUT_ORIGINAL, 1, NULL }, { "original", WS_CUT_ORIGINAL, 1, NULL },
        { "Zoom", WS_CUT_ZOOM, 1, NULL }, { " zoom ", WS_CUT_ZOOM, 1, NULL },
        { "FullWidth", WS_CUT_FILL, 1, NULL }, { "fullwidth", WS_CUT_FILL, 1, NULL },
        { "Full Width", WS_CUT_FILL, 1, "FullWidth" },                    // the screen word: rewritten to the ini word
        { "Vanilla", WS_CUT_ZOOM, 1, "Zoom" }, { "1", WS_CUT_ZOOM, 1, "Zoom" }, { "On", WS_CUT_ZOOM, 1, "Zoom" },
        { "No Bars", WS_CUT_ZOOM, 1, "Zoom" }, { "Vanilla Frame", WS_CUT_ZOOM, 1, "Zoom" }, { "Fill", WS_CUT_ZOOM, 1, "Zoom" },
        { "Wide", WS_CUT_FILL, 1, "FullWidth" }, { "0", WS_CUT_FILL, 1, "FullWidth" }, { "Off", WS_CUT_FILL, 1, "FullWidth" },
        { "Black Bars", WS_CUT_FILL, 1, "FullWidth" }, { "Wide + Bars", WS_CUT_FILL, 1, "FullWidth" },
        { "Wide View", WS_CUT_FILL, 1, "FullWidth" },
        { "2", WS_CUT_FILL, 0, NULL }, { "Origin", WS_CUT_FILL, 0, NULL }, { "Zoomed", WS_CUT_FILL, 0, NULL },
    };
    char what[160];
    int i, known;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) {
        const int v = WsCutParse(k[i].s, &known);
        const char *w = WsCutIniWord(k[i].s);
        sprintf(what, "CutsceneView=\"%s\" reads %d known %d, rewritten as %s", k[i].s, v, known, w ? w : "(nothing)");
        CHECK(v == k[i].v && known == k[i].known, what);
        CHECK(k[i].word ? w && !strcmp(w, k[i].word) : !w, what);
        if (w) {  // the rewritten word reads back as the same value, and is never rewritten again
            CHECK(WsCutParse(w, &known) == v && known && !WsCutIniWord(w), what);
        }
    }
    CHECK(WsCutParse(NULL, &known) == WS_CUT_DEFAULT && known && WS_CUT_DEFAULT == WS_CUT_FILL, "no value: Full Width");
    CHECK(WS_CUT_ORIGINAL == 0 && WS_CUT_ZOOM == 1 && WS_CUT_FILL == 2 && WS_CUT_N == 3, "the row's order is the enum's");
    CHECK(!strcmp(kWsCutIni[0], "Original") && !strcmp(kWsCutIni[1], "Zoom") && !strcmp(kWsCutIni[2], "FullWidth"),
          "the ini words Original / Zoom / FullWidth");
    CHECK(WsCutKeepsBars(WS_CUT_ORIGINAL) && !WsCutKeepsBars(WS_CUT_ZOOM) && !WsCutKeepsBars(WS_CUT_FILL),
          "only Original keeps the game's bars");
}

static void TestOriginal(void)
{
    static const int kSz[][2] = { { 1920, 1200 }, { 1920, 1080 }, { 2560, 1080 }, { 3440, 1440 }, { 5120, 1440 }, { 1280, 720 } };
    char what[160];
    int i, scene, bars;
    for (i = 0; i < (int)(sizeof kSz / sizeof kSz[0]); ++i) {
        const float G = WsShape(kSz[i][0], kSz[i][1]), S = 1.0f / G;
        for (scene = 0; scene <= 1; ++scene)
            for (bars = 0; bars <= 1; ++bars) {
                WsCut o;
                float f, c, y0, y1, wd, r[4];
                WsVanillaPicture(bars, WS_BAR_TOP, WS_BAR_BOT, WS_NOBARS_PILLARS, &f, &c);
                WsCutFrame(G, WS_CUT_ORIGINAL, scene, f, c, &o);
                sprintf(what, "%dx%d Original scene %d bars %d", kSz[i][0], kSz[i][1], scene, bars);
                if (!scene) {  // play / a view: Hor+ as every mode
                    CHECK(!o.crop && o.zoom == G && o.shift == 0.0f && o.pillar == 0.0f && o.frustum == 1.0f, what);
                    continue;
                }
                CHECK(o.crop && fabs(o.zoom - G) < 1e-6 && o.shift == 0.0f, what);              // the 4:3 height over the screen
                CHECK(fabs(o.pillar - 0.5f * (1.0f - G)) < 1e-6, what);                         // black beyond the 4:3 width
                CHECK(fabs(o.frustum - 1.0f / G) < 1e-4, what);                                 // the frustum holds the view
                WsCutShows(G, &o, &y0, &y1, &wd);
                CHECK(fabs(y0 + 1.0f) < 1e-5 && fabs(y1 - 1.0f) < 1e-5 && fabs(wd - 1.0f) < 1e-4, what);  // all 448 rows, 100 % width
                CHECK(WsFlashRoute(S, WS_CUT_ORIGINAL, 1, 1, 0) == WS_FLASH_ZOOM, what);
                CHECK(WsFlashRect(S, 1, o.zoom, o.shift, r) && fabs(r[0]) < 1e-2 && fabs(r[1]) < 1e-2 && fabs(r[2] - 512.0f) < 2e-2 &&
                      fabs(r[3] - 448.0f) < 2e-2, what);                                         // the flash: the stock 4:3 box
            }
        sprintf(what, "%dx%d: Original keeps the bars of the window story looks and the hole scenes", kSz[i][0], kSz[i][1]);
        CHECK(!WsWinStoryBarsOff(1, 1, G, WS_CUT_ORIGINAL, 1, 1) && WsWinStoryBarsOff(1, 1, G, WS_CUT_ZOOM, 1, 1) &&
              WsWinStoryBarsOff(1, 1, G, WS_CUT_FILL, 1, 1), what);
        CHECK(!WsHoleBarsOff(1, 0, 0, G, WS_CUT_ORIGINAL, 1) && WsHoleBarsOff(1, 0, 0, G, WS_CUT_FILL, 1), what);
    }
    {   // at 4:3 nothing crops, whatever the mode
        WsCut o;
        int m;
        for (m = 0; m < WS_CUT_N; ++m) {
            WsCutFrame(1.0f, m, 1, 0.7344f, -0.04f, &o);
            CHECK(!o.crop && o.zoom == 1.0f && o.pillar == 0.0f, "4:3: no crop in any mode");
        }
    }
}

static void TestMovies(void)
{
    int known;
    CHECK(MV_DEFAULT == MV_FILL && MvParse("", &known) == MV_FILL && known, "Movies: no key = Full Width (v3.70.1)");
    CHECK(MvParse("Zoom", &known) == MV_ZOOM && known && MvParse("Original", &known) == MV_PILLAR && known,
          "Movies: a stored value is kept");
}

static void TestMenus(void)
{
    static const struct { const char *s; int v, known; } k[] = {
        { "", MW_SIDES_FULLWIDTH, 1 }, { "FullWidth", MW_SIDES_FULLWIDTH, 1 }, { "fullwidth", MW_SIDES_FULLWIDTH, 1 },
        { "Full Width", MW_SIDES_FULLWIDTH, 1 }, { "3", MW_SIDES_FULLWIDTH, 1 },
        { "WideArt", MW_SIDES_WIDEART, 1 }, { "Black", MW_SIDES_BLACK, 1 }, { "0", MW_SIDES_BLACK, 1 }, { "Ambient", MW_SIDES_AMBIENT, 1 },
        { "Zoom", MW_SIDES_FULLWIDTH, 0 }, { "sideways", MW_SIDES_FULLWIDTH, 0 },
    };
    char what[128];
    int i, known;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) {
        const int v = MwSidesParse(k[i].s, &known);
        sprintf(what, "MenuSides=\"%s\" reads %d known %d", k[i].s, v, known);
        CHECK(v == k[i].v && known == k[i].known, what);
    }
    for (i = 0; i < 4; ++i) {
        sprintf(what, "MenuSides word %d reads back", i);
        CHECK(MwSidesParse(kMwSidesIni[i], &known) == i && known, what);
    }
    CHECK(MwSidesRowOf(MW_SIDES_WIDEART) == 0 && MwSidesRowOf(MW_SIDES_BLACK) == 1 && MwSidesRowOf(MW_SIDES_FULLWIDTH) == 2 &&
          MwSidesRowOf(MW_SIDES_AMBIENT) == 1, "Menus: the row's order Wide Art / Black / Full Width (Ambient shows as Black)");
    for (i = 0; i < 3; ++i) CHECK(MwSidesRowOf(MwSidesOfRow(i)) == i, "Menus: row -> value -> row");
    CHECK(MwSidesArt(MW_SIDES_WIDEART) && MwSidesArt(MW_SIDES_FULLWIDTH) && !MwSidesArt(MW_SIDES_BLACK) && !MwSidesArt(MW_SIDES_AMBIENT),
          "Menus: Full Width's other pictures keep Wide Art");
    CHECK(MwSidesClipArms(MW_SIDES_FULLWIDTH), "Menus: Full Width's fallback strips arm the 4:3 clip as Wide Art's");
    {   // MwFullScale: the grid (space 0: centre 256 / 224, the canvas 512 wide) at 16:9 / 21:9 / 32:9
        static const float kS[] = { 1.3333333f, 1.7777778f, 2.3703704f };
        MwExtent e;
        float kk, x, y;
        for (i = 0; i < 3; ++i) {
            e.x0 = 0.0f, e.x1 = 512.0f, e.y0 = 0.0f, e.y1 = 448.0f;
            CHECK(MwFullScale(256.0f, 224.0f, 256.0f, kS[i], &e, &kk) && fabs(kk - kS[i]) < 1e-5, "full canvas: k = S");
            x = 0.0f, y = 0.0f;
            MwFullVertex(256.0f, 224.0f, kk, &x, &y);
            // its left edge lands on the screen's left edge under the interface set: native 256 + (x - 256) / S = 0
            CHECK(fabs(256.0f + (x - 256.0f) / kS[i]) < 1e-3, "full canvas: the left edge on the screen's");
            CHECK(fabs(y - (224.0f - 224.0f * kS[i])) < 1e-3, "full canvas: the top cut (one k for x and y)");
            e.x0 = -8.0f, e.x1 = 520.0f;  // the wobble's overscan: k stays S (never narrower than the screen)
            CHECK(MwFullScale(256.0f, 224.0f, 256.0f, kS[i], &e, &kk) && fabs(kk - kS[i]) < 1e-5, "overscan: k = S");
            e.x0 = 16.0f, e.x1 = 496.0f;  // a bit narrower: k grows so it still fills
            CHECK(MwFullScale(256.0f, 224.0f, 256.0f, kS[i], &e, &kk) && fabs(kk - kS[i] * 512.0f / 480.0f) < 1e-4, "narrower: k fills");
            e.x0 = 100.0f, e.x1 = 400.0f;  // not a full backdrop: refused (Wide Art)
            CHECK(!MwFullScale(256.0f, 224.0f, 256.0f, kS[i], &e, &kk), "a small picture: refused");
            e.x0 = 40.0f, e.x1 = 552.0f;  // off centre by 40: refused
            CHECK(!MwFullScale(256.0f, 224.0f, 256.0f, kS[i], &e, &kk), "off centre: refused");
            e.x0 = 0.0f, e.x1 = 512.0f, e.y0 = 40.0f, e.y1 = 488.0f;  // off centre down: refused
            CHECK(!MwFullScale(256.0f, 224.0f, 256.0f, kS[i], &e, &kk), "off centre down: refused");
        }
        e.x0 = 0.0f, e.x1 = 512.0f, e.y0 = 0.0f, e.y1 = 448.0f;
        CHECK(!MwFullScale(256.0f, 224.0f, 256.0f, 1.0f, &e, &kk), "4:3: refused (nothing to do)");
        { volatile float z = 0.0f; e.x1 = z / z; }
        CHECK(!MwFullScale(256.0f, 224.0f, 256.0f, 1.7777778f, &e, &kk), "NaN: refused");
        CHECK(MwCanvasCy(0) == 224.0f && MwCanvasCy(1) == 240.0f, "the canvas centres");
    }
}

static void TestNarrow(void)
{
    CHECK(WsNarrow(1024, 768) && WsNarrow(1600, 1200) && WsNarrow(1280, 1024) && WsNarrow(0, 0) && WsNarrow(-1, 5),
          "4:3, 5:4 and a bad size: grey (Only for wide screens.)");
    CHECK(!WsNarrow(1680, 1050) && !WsNarrow(1920, 1080) && !WsNarrow(2560, 1080) && !WsNarrow(5120, 1440) && !WsNarrow(1366, 768),
          "16:10 and wider: live");
}

int main(void)
{
    TestCutWords();
    TestOriginal();
    TestMovies();
    TestMenus();
    TestNarrow();
    printf("ws3701_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
