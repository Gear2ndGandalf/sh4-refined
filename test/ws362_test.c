// v3.62 WS362: ws_sim.h native test (staging/v362_feedback/w1_wide/PLAN.md; USER_FEEDBACK_v361 QA 7, QA 8, improvement 2).
// 1. The ini words: [Window] CutsceneView reads the new screen words No Bars / Black Bars (and v3.61's); CutsceneSides
//    Ambient / Black (1 / 0, On / Off); hidden WindowViewPan Full / Frame.
// 2. The ambient sides (WsAmbPass), at all 30 sizes of the Aspect Ratio row and 4 other screens, with the sides Vanilla
//    Frame gives there (with the game's bars and without), and at odd side widths (1 px, one side only): pass 0 samples
//    ONLY the picture's own texel centres (left + 0.5 .. w - right - 0.5: nothing beyond the 4:3 frame), mirrored (the
//    join's sample is the picture's edge column, the screen edge's lies further in); passes 1 / 2 sample only the side's
//    own columns, unmoved in x; every pass only rows 0.5 .. h - 0.5; every tap covers each pixel of the side exactly
//    once (as the rasteriser's top-left rule: centres in [x0, x1) x [y0, y1)); the taps' 8-bit alphas make a mean
//    (each weight within 25 % of 1 / N, the weights summing to 1); the quads fit WS_AMB_QMAX; bad inputs give 0.
// 3. The shade: 1 at the join on every row (no step), never brighter outward, never above 1 or below FAR x (1 - VIG),
//    symmetric top / bottom; the grid's columns rise from 0 to 1 with the feather's end as column 1.
// 4. The window look-out at full pan (WsLookExtend), every size, yaw -1 .. 1 by 0.01: the tiles and the frame picture
//    cover the screen with no gap and no overlap (pixel centres), every tile samples only the post's band (the first
//    WS_LOOK_BAND canvas units of whole picture columns), neighbouring tiles meet on the same source column (no seam),
//    the shade lies in [FAR, 1] and never rises outward; 4:3 needs nothing; a NaN yaw draws nothing.
// Build and run: test\build_ws362_test.cmd (cl /O2 x86, as build.cmd).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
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

static void TestParse(void)
{
    int known;
    CHECK(WsCutParse("No Bars", &known) == WS_CUT_VANILLA && known, "CutsceneView: No Bars reads as Vanilla");
    CHECK(WsCutParse(" black bars ", &known) == WS_CUT_FILL && known, "CutsceneView: Black Bars reads as Full Width (v3.70.1 P3)");
    CHECK(WsCutParse("Vanilla Frame", &known) == WS_CUT_VANILLA && known && WsCutParse("Wide + Bars", &known) == WS_CUT_FILL && known,
          "CutsceneView: v3.61's screen words still read");
    CHECK(!strcmp(kWsCutIni[WS_CUT_VANILLA], "Zoom") && !strcmp(kWsCutIni[WS_CUT_ORIGINAL], "Original"), "CutsceneView: the v3.70.1 ini words");
    CHECK(WsSidesParse("", &known) == WS_SIDES_BLACK && known, "CutsceneSides: empty = Black (v3.63 WS363: was Ambient)");
    CHECK(WsSidesParse("Ambient", &known) == WS_SIDES_AMBIENT && known && WsSidesParse("ambient\r\n", &known) == WS_SIDES_AMBIENT && known,
          "CutsceneSides: Ambient");
    CHECK(WsSidesParse("1", &known) == WS_SIDES_AMBIENT && known && WsSidesParse("On", &known) == WS_SIDES_AMBIENT && known, "CutsceneSides: 1 / On");
    CHECK(WsSidesParse("Black", &known) == WS_SIDES_BLACK && known && WsSidesParse("0", &known) == WS_SIDES_BLACK && known &&
          WsSidesParse("OFF", &known) == WS_SIDES_BLACK && known, "CutsceneSides: Black / 0 / Off");
    CHECK(WsSidesParse("Blur", &known) == WS_SIDES_BLACK && !known, "CutsceneSides: another word = Black, not known (v3.63 WS363)");
    CHECK(!strcmp(kWsSidesIni[WS_SIDES_AMBIENT], "Ambient") && !strcmp(kWsSidesIni[WS_SIDES_BLACK], "Black"), "CutsceneSides: the words written");
    CHECK(WsPanParse("Full", &known) == WS_PAN_FULL && known && WsPanParse("1", &known) == WS_PAN_FULL && known,
          "WindowViewPan: Full");  // v3.63 WP363: empty is Stretch now (test\wp363_test.c)
    CHECK(WsPanParse("Frame", &known) == WS_PAN_FRAME && known && WsPanParse("0", &known) == WS_PAN_FRAME && known, "WindowViewPan: Frame");
    CHECK(WsPanParse("", &known) == WS_PAN_STRETCH && known && WsPanParse("Held", &known) == WS_PAN_STRETCH && !known,
          "WindowViewPan: empty = Stretch, another word = Stretch, not known");  // v3.63 WP363 (was Full)
}

// pixel-centre helpers: the first and one-past-last pixel whose centre (i + 0.5) lies in [a, b)
static int PxLo(float a) { return (int)ceil((double)a - 0.5); }
static int PxHi(float b) { return (int)ceil((double)b - 0.5); }
static float Lerp(float a, float b, float f) { return a + (b - a) * f; }

// one plan: every check of section 2 for a w x h screen with sides left / right
static int g_ambPlans, g_ambSamples;
static void CheckAmb(int w, int h, int left, int right)
{
    static WsQuad q[WS_AMB_QMAX];
    static unsigned char cover[8192];
    char what[160];
    int p, i, side, tapN, x, y;
    for (p = 0; p < WS_AMB_PASSES; ++p) {
        const int n = WsAmbPass(w, h, left, right, p, q, WS_AMB_QMAX);
        const int N = p == 0 ? WS_AMB_NA : p == 1 ? WS_AMB_NB : WS_AMB_NC;
        int nsides = (left > 0) + (right > 0);
        sprintf(what, "%dx%d sides %d | %d pass %d", w, h, left, right, p);
        CHECK2(n > 0 && n <= WS_AMB_QMAX, what, n, WS_AMB_QMAX);
        if (n <= 0) return;
        ++g_ambPlans;
        for (side = 0; side < 2; ++side) {
            const int P = side ? right : left, X0 = side ? w - right : 0;
            int tap;
            if (P <= 0) continue;
            for (tap = 0; tap < N; ++tap) {
                // coverage: rows of this tap's quads over the side, each row exactly once, each quad the side's full width
                int rows = 0, bad = 0;
                memset(cover, 0, (size_t)h < sizeof cover ? (size_t)h : sizeof cover);
                for (i = 0; i < n; ++i) {
                    const WsQuad *e = &q[i];
                    if (e->tap != tap || (side ? e->dx0 < (float)(w - right) - 0.01f : e->dx1 > (float)left + 0.01f)) continue;
                    if (fabs(e->dx0 - (float)X0) > 0.01f || fabs(e->dx1 - (float)(X0 + P)) > 0.01f) ++bad;
                    if (fabs(e->a - 1.0f / (float)(tap + 1)) > 1e-6f) ++bad;
                    for (y = PxLo(e->dy0); y < PxHi(e->dy1); ++y) {
                        if (y < 0 || y >= h) { ++bad; continue; }
                        if (y < (int)sizeof cover) ++cover[y];
                        ++rows;
                    }
                    // the samples at every pixel centre of the quad (all columns of the first / last / middle row; every
                    // row of the first / last / middle column)
                    {
                        const int xa = PxLo(e->dx0), xb = PxHi(e->dx1), ya = PxLo(e->dy0), yb = PxHi(e->dy1);
                        const float lo = (float)left + 0.5f, hi = (float)(w - right) - 0.5f;
                        int k;
                        for (k = 0; k < 6; ++k) {
                            const int yy = k < 3 ? (k == 0 ? ya : k == 1 ? yb - 1 : (ya + yb) / 2) : -1;
                            const int xx = k >= 3 ? (k == 3 ? xa : k == 4 ? xb - 1 : (xa + xb) / 2) : -1;
                            int a0 = yy >= 0 ? xa : xx, a1 = yy >= 0 ? xb : xx + 1, b0 = yy >= 0 ? yy : ya, b1 = yy >= 0 ? yy + 1 : yb;
                            if (yb <= ya || xb <= xa) break;
                            for (y = b0; y < b1; ++y)
                                for (x = a0; x < a1; ++x) {
                                    const float fx = ((float)x + 0.5f - e->dx0) / (e->dx1 - e->dx0);
                                    const float fy = e->dy1 > e->dy0 ? ((float)y + 0.5f - e->dy0) / (e->dy1 - e->dy0) : 0.0f;
                                    const float sx = Lerp(e->sx0, e->sx1, fx), sy = Lerp(e->sy0, e->sy1, fy);
                                    ++g_ambSamples;
                                    if (!(sy >= 0.5f - 1e-3f && sy <= (float)h - 0.5f + 1e-3f)) ++bad;
                                    if (p == 0) {
                                        if (!(sx >= lo - 1e-3f && sx <= hi + 1e-3f)) ++bad;  // only the picture's texels
                                    } else if (fabs(sx - ((float)x + 0.5f)) > 1e-3f) {
                                        ++bad;  // the side's own column, unmoved
                                    }
                                }
                        }
                    }
                }
                for (y = 0; y < h && y < (int)sizeof cover; ++y)
                    if (cover[y] != 1) ++bad;
                sprintf(what, "%dx%d sides %d | %d pass %d side %d tap %d: coverage / samples", w, h, left, right, p, side, tap);
                CHECK2(!bad && rows == h, what, bad, rows);
            }
            (void)nsides;
        }
        if (p == 0) {  // the mirror: the join's sample is the picture's edge column (tap 0), the edge's further in
            for (i = 0; i < n; ++i)
                if (q[i].tap == 0) {
                    const int isRight = q[i].dx0 >= (float)(w - right) - 0.01f && right > 0;
                    const float join = isRight ? q[i].sx0 : q[i].sx1, edge = isRight ? q[i].sx1 : q[i].sx0;
                    sprintf(what, "%dx%d pass 0 tap 0: the join samples the picture's edge column, the screen edge further in", w, h);
                    CHECK2(fabs(join - (isRight ? (float)(w - right) - 0.5f : (float)left + 0.5f)) < 1e-3f &&
                           (isRight ? edge < join : edge > join), what, join, edge);
                }
        }
        // the mean: the 8-bit alphas of the N taps give each tap a weight within 25 % of 1 / N
        {
            double wgt[32], sum = 0.0, rest = 1.0;
            for (tapN = N - 1; tapN >= 0; --tapN) {
                const double a8 = floor(255.0 / (tapN + 1) + 0.5) / 255.0;  // WsGrey's rounding of 1 / (i + 1)
                wgt[tapN] = a8 * rest;
                rest *= 1.0 - a8;
            }
            for (tapN = 0; tapN < N; ++tapN) {
                sum += wgt[tapN];
                sprintf(what, "pass %d tap %d: the weight of an 8-bit alpha mean", p, tapN);
                CHECK2(fabs(wgt[tapN] * N - 1.0) < 0.25, what, wgt[tapN] * N, N);
            }
            CHECK2(fabs(sum - 1.0) < 1e-9, "the taps' weights sum to 1", sum, N);
        }
    }
}
static void TestAmb(void)
{
    WsQuad q[WS_AMB_QMAX];
    int s, bars;
    for (s = 0; s < NSIZES; ++s)
        for (bars = 0; bars < 2; ++bars) {
            const int w = kSizes[s][0], h = kSizes[s][1];
            float f, c;
            WsCut o;
            int px;
            WsVanillaPicture(bars, WS_BAR_TOP, WS_BAR_BOT, WS_NOBARS_PILLARS, &f, &c);
            WsCutFrame(WsShape(w, h), WS_CUT_VANILLA, 1, f, c, &o);
            px = WsPillarPx(w, o.pillar);
            if (px <= 0) continue;  // (4:3, 16:10 / 16:9 with bars: no sides)
            CheckAmb(w, h, px, px);
        }
    CheckAmb(1920, 1080, 1, 1);      // the thinnest sides
    CheckAmb(2560, 1080, 300, 0);    // one side only
    CheckAmb(2560, 1080, 0, 301);
    CheckAmb(3840, 1080, 940, 939);  // unequal
    CheckAmb(1000, 200, 480, 480);   // a picture of 40 px: the band and taps clamp inside it
    CHECK(WsAmbPass(0, 1080, 300, 300, 0, q, WS_AMB_QMAX) == 0, "bad input: w 0");
    CHECK(WsAmbPass(2560, 1080, 1275, 1275, 0, q, WS_AMB_QMAX) == 0, "bad input: a picture under 16 px");
    CHECK(WsAmbPass(2560, 1080, -1, 300, 0, q, WS_AMB_QMAX) == 0, "bad input: a negative side");
    CHECK(WsAmbPass(2560, 1080, 300, 300, 3, q, WS_AMB_QMAX) == 0, "bad input: pass 3 (the shade has no quads)");
    CHECK(WsAmbPass(2560, 1080, 300, 300, 1, q, 5) == 0, "a full array: 0, not a part");
    CHECK(WsAmbPass(2560, 1080, 300, 300, 0, NULL, WS_AMB_QMAX) == 0, "no array: 0");
    printf("ambient sides: %d plans, %d samples checked\n", g_ambPlans, g_ambSamples);
}

static void TestShade(void)
{
    int i, j;
    char what[96];
    for (j = 0; j <= 20; ++j) {
        const float yn = -1.0f + 0.1f * (float)j;
        float prev = 2.0f;
        CHECK2(fabs(WsAmbShade(0.0f, yn) - 1.0f) < 1e-6f, "shade: 1 at the join on every row", yn, WsAmbShade(0.0f, yn));
        CHECK2(fabs(WsAmbShade(0.4f, yn) - WsAmbShade(0.4f, -yn)) < 1e-6f, "shade: symmetric top / bottom", yn, 0);
        for (i = 0; i <= 1000; ++i) {
            const float t = (float)i / 1000.0f, k = WsAmbShade(t, yn);
            sprintf(what, "shade at t %.3f yn %.1f: in [FAR (1 - VIG), 1], never brighter outward", t, yn);
            CHECK2(k <= prev + 1e-6f && k <= 1.0f + 1e-6f && k >= WS_AMB_FAR * (1.0f - WS_AMB_VIG) - 1e-6f, what, k, prev);
            prev = k;
        }
    }
    CHECK(WsAmbShade(-1.0f, 0.0f) == WsAmbShade(0.0f, 0.0f) && WsAmbShade(5.0f, 0.0f) == WsAmbShade(1.0f, 0.0f), "shade: t clamped");
    CHECK(WsAmbShade((float)atof("nan"), 0.0f) == WsAmbShade(0.0f, 0.0f), "shade: NaN t = the join");
    CHECK(WsAmbGridT(0) == 0.0f && WsAmbGridT(1) == WS_AMB_FEATHER && WsAmbGridT(WS_AMB_GX) == 1.0f, "grid: 0, the feather, 1");
    for (i = 1; i <= WS_AMB_GX; ++i) CHECK2(WsAmbGridT(i) > WsAmbGridT(i - 1), "grid: columns rise", i, WsAmbGridT(i));
}

static int g_lookCases, g_lookTiles;
static void TestLook(void)
{
    static WsTile t[WS_LOOK_TMAX];
    static unsigned char cover[8192];
    char what[160];
    int s, iy, i, x;
    for (s = 0; s < NSIZES; ++s) {
        const int w = kSizes[s][0], h = kSizes[s][1];
        const float S = ((float)w / (float)h) / (4.0f / 3.0f);
        for (iy = -100; iy <= 100; ++iy) {
            const float yaw = (float)iy / 100.0f;
            int cl, cr, n, bad = 0;
            float a, b, k, bw;
            n = WsLookExtend(w, S, yaw, t, WS_LOOK_TMAX, &cl, &cr);
            sprintf(what, "%dx%d yaw %+.2f", w, h, yaw);
            if (!(S > 1.001f)) {
                CHECK2(n == 0 && cl == 0 && cr == 0, "4:3: nothing drawn on", w, n);
                continue;
            }
            ++g_lookCases;
            g_lookTiles += n;
            k = WsCanvasK(w, S);
            bw = WS_LOOK_BAND * k;
            WsLookPicture(w, S, yaw, &a, &b);
            // the picture's whole columns
            {
                const int ia = a > 0.0f ? (int)ceil(a) : 0, ib = b < (float)w ? (int)floor(b) : w;
                CHECK2(n >= 0 && n <= WS_LOOK_TMAX, what, n, WS_LOOK_TMAX);
                CHECK2(cl == (a > 0.0f ? ia : 0) && cr == (b < (float)w ? w - ib : 0), what, cl, cr);
                memset(cover, 0, (size_t)w < sizeof cover ? (size_t)w : sizeof cover);
                for (x = cl; x < w - cr && x < (int)sizeof cover; ++x) cover[x] = 1;  // the picture's own (whole) columns
                for (i = 0; i < n; ++i) {
                    const WsTile *e = &t[i];
                    const int isLeft = e->dx1 <= (float)cl + 1e-3f;
                    const float lo = isLeft ? (float)ia + 0.5f : (float)ib - 0.5f - bw, hi = isLeft ? (float)ia + 0.5f + bw : (float)ib - 0.5f;
                    int xx;
                    if (e->dx1 - e->dx0 > bw + 1e-3f || e->dx1 <= e->dx0) ++bad;
                    if (e->k0 < WS_LOOK_FAR - 1e-4f || e->k0 > 1.0f + 1e-6f || e->k1 < WS_LOOK_FAR - 1e-4f || e->k1 > 1.0f + 1e-6f) ++bad;
                    if (isLeft ? e->k0 > e->k1 + 1e-6f : e->k1 > e->k0 + 1e-6f) ++bad;  // darker outward
                    for (xx = PxLo(e->dx0); xx < PxHi(e->dx1); ++xx) {
                        const float f = ((float)xx + 0.5f - e->dx0) / (e->dx1 - e->dx0), sx = Lerp(e->sx0, e->sx1, f);
                        if (xx < 0 || xx >= w) { ++bad; continue; }
                        if (xx < (int)sizeof cover) ++cover[xx];
                        if (!(sx >= lo - 1e-2f && sx <= hi + 1e-2f)) ++bad;  // only the post's band
                    }
                    if (i + 1 < n) {  // a neighbour on the same side meets on the same source column
                        const WsTile *g = &t[i + 1];
                        if (isLeft && g->dx1 <= (float)cl + 1e-3f && fabs(g->dx1 - e->dx0) < 1e-3f && fabs(g->sx1 - e->sx0) > 1e-2f) ++bad;
                        if (!isLeft && g->dx0 >= (float)(w - cr) - 1e-3f && fabs(g->dx0 - e->dx1) < 1e-3f && fabs(g->sx0 - e->sx1) > 1e-2f) ++bad;
                    }
                }
                for (x = 0; x < w && x < (int)sizeof cover; ++x)
                    if (cover[x] != 1) ++bad;
                CHECK2(!bad, what, bad, n);
                CHECK2((float)(ib - ia) >= 2.0f * bw + 2.0f, "the picture is always wide enough for both bands", ib - ia, bw);
            }
        }
    }
    {
        int cl, cr;
        CHECK(WsLookExtend(1920, 1080.0f, (float)atof("nan"), t, WS_LOOK_TMAX, &cl, &cr) == 0 && cl == 0 && cr == 0, "NaN yaw: nothing");
        CHECK(WsLookExtend(3840, 2.6666667f, -1.0f, t, 3, &cl, &cr) == 0, "a full array: 0");
        CHECK(WsLookExtend(1920, 1.3333333f, -1.0f, t, WS_LOOK_TMAX, &cl, &cr) > 0 && cl > 0 && cr == 0, "16:9 at the left end: drawn on the left");
        CHECK(WsLookExtend(1920, 1.3333333f, 1.0f, t, WS_LOOK_TMAX, &cl, &cr) > 0 && cl == 0 && cr > 0, "16:9 at the right end: drawn on the right");
    }
    printf("window look-out: %d cases, %d tiles checked\n", g_lookCases, g_lookTiles);
}

int main(void)
{
    TestParse();
    TestAmb();
    TestShade();
    TestLook();
    printf("ws362_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
