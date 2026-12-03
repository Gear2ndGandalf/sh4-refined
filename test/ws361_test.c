// v3.61 WS361: ws_sim.h native test (staging/v361_feedback/w8_wide/PLAN.md; USER_FEEDBACK_v360 issue 4 and improvement 1,
// and the session's follow-up: Vanilla Frame, "keep the full vanilla frame").
// 1. The ini words: [Window] CutsceneView Vanilla / Wide (1 / 0, the screen words, the first build's Fill), CutsceneNoBars.
// 2. The cut-scene camera, through the projection of 0x41CB60 with Refined's aspect 0.78125 G and what WsCutFrame gives
//    (zoom, the m21 shift, the frustum's aspect factor, the pillars in whole pixels), at all 30 sizes of the Aspect Ratio
//    row (and 4 other screens), five fovs: with the game's bars (0x33 / 0x44 of 448: rows 51 .. 380 show) the picture
//    is NEVER WIDER than the 4:3 frame (between the pillars, at most a pixel narrower), NEVER SHORTER than the vanilla
//    bar-to-bar picture (rows 51 .. 380 all on screen), never shows above or below the 4:3 frame, fills the screen
//    (no pillars) at 16:10 and 16:9, keeps the stock pixel shape, hides Jasper's spot (1.2 half-widths left), and the
//    frustum holds the whole picture; a scene without bars keeps the whole 4:3 frame (Pillars) or the 4:3 width (Fill);
//    4:3, Wide + Bars, play and Room 302's views keep zoom G, no shift (Hor+).
// 3. Room 302's window look-out: the frame picture (1024 canvas units, left edge -256.5 - 256 yaw) under Menus43's squeeze
//    S covers the whole screen, 1 px to spare, for every yaw in [-L, L] at every size; at L = 0 (32:9) the picture and the
//    black beyond it cover the screen together and the black never reaches into the picture by more than a pixel; at the
//    stock +-1 a wide shape shows the street (the issue).
// Build and run: test\build_ws361_test.cmd (cl /O2 x86, as build.cmd).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "../src/ws_sim.h"

static int g_fail, g_n;
static void Check(int ok, const char *fmt, const char *what, double a, double b)
{
    ++g_n;
    if (!ok) {
        printf("FAIL  ");
        printf(fmt, what, a, b);
        printf("\n");
        ++g_fail;
    }
}
#define CHECK(ok, what) Check((ok), "%s (%g, %g)", (what), 0.0, 0.0)
#define CHECK2(ok, what, a, b) Check((ok), "%s (%g, %g)", (what), (double)(a), (double)(b))

// every size the Aspect Ratio row offers (sh4windowmod.c kSizes: 4:3, 16:10, 16:9, 21:9, 32:9 x 6) and some screens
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
    static const struct { const char *s; int v, known; } k[] = {
        // v3.70.1 P3: empty = Full Width (the new default); Black Bars' words read as Full Width; unknown = Full Width
        { "", WS_CUT_FILL, 1 }, { "Vanilla", WS_CUT_VANILLA, 1 }, { "vanilla", WS_CUT_VANILLA, 1 }, { " VANILLA ", WS_CUT_VANILLA, 1 },
        { "Vanilla Frame", WS_CUT_VANILLA, 1 }, { "1", WS_CUT_VANILLA, 1 }, { "On", WS_CUT_VANILLA, 1 },
        { "Fill", WS_CUT_VANILLA, 1 }, { "Fill Screen", WS_CUT_VANILLA, 1 },
        { "Wide", WS_CUT_FILL, 1 }, { "wide", WS_CUT_FILL, 1 }, { "0", WS_CUT_FILL, 1 }, { "Wide + Bars", WS_CUT_FILL, 1 },
        { "Off", WS_CUT_FILL, 1 }, { "Wide\r\n", WS_CUT_FILL, 1 },
        { "2", WS_CUT_FILL, 0 }, { "Vanil", WS_CUT_FILL, 0 }, { "Widescreen", WS_CUT_FILL, 0 }, { "Vanilla Frames", WS_CUT_FILL, 0 },
    };
    int i, known;
    char what[96];
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) {
        const int v = WsCutParse(k[i].s, &known);
        sprintf(what, "CutsceneView=\"%s\" reads %d (known %d)", k[i].s, v, known);
        CHECK(v == k[i].v && known == k[i].known, what);
    }
    CHECK(WsCutParse(NULL, &known) == WS_CUT_FILL && known, "no value: Full Width (v3.70.1 P3)");
    CHECK(!strcmp(kWsCutIni[WS_CUT_VANILLA], "Zoom") && !strcmp(kWsCutIni[WS_CUT_ORIGINAL], "Original"), "the ini words are Zoom / Original (v3.70.1 P3)");
    for (i = 0; i < WS_CUT_N; ++i) CHECK(WsCutParse(kWsCutIni[i], &known) == i && known, "every written word reads back");
    for (i = 0; i < WS_NOBARS_N; ++i) CHECK(WsNoBarsParse(kWsNoBarsIni[i], &known) == i && known, "CutsceneNoBars: every word reads back");
    CHECK(WsNoBarsParse("", &known) == WS_NOBARS_PILLARS && known && WsNoBarsParse("x", &known) == WS_NOBARS_PILLARS && !known,
          "CutsceneNoBars: empty = Pillars, junk = Pillars (logged)");
}

// one camera frame through the projection (row vectors, w = z): a 4:3-NDC point (x43, y43; y down) -> screen NDC
typedef struct { double m00, m11, m21; } Pj;
static Pj ProjOf(float fov, float aspect, float zoom, float shift)
{
    const double t = tan(0.5 * fov);
    Pj p;
    p.m00 = zoom / t;
    p.m11 = zoom / (aspect * t);
    p.m21 = shift;
    return p;
}
static double ScrX(const Pj *p, float fov, double x43) { return p->m00 * x43 * tan(0.5 * fov); }
static double ScrY(const Pj *p, float fov, double y43) { return p->m11 * y43 * 0.78125 * tan(0.5 * fov) + p->m21; }
static double Back43Y(const Pj *p, float fov, double ys) { return (ys - p->m21) / (p->m11 * 0.78125 * tan(0.5 * fov)); }

static void TestCutCamera(void)
{
    static const float kFov[] = { 0.2f, 0.61086524f, 0.7853982f, 1.0f, 1.4f };  // a cut-scene's own angles (35, 45 deg, ...)
    const double vTop = 51.0 / 224.0 - 1.0, vBot = 380.0 / 224.0 - 1.0;          // the vanilla picture's rows in 4:3 NDC
    int i, fv, mode, scene, nb;
    char what[200];
    float f, c;
    WsVanillaPicture(1, WS_BAR_TOP, WS_BAR_BOT, WS_NOBARS_PILLARS, &f, &c);
    CHECK2(f == 329.0f / 448.0f && fabs(c + 17.0f / 448.0f) < 1e-7f, "the bars: 329 of 448 rows show, centred 8.5 rows high", f, c);
    printf("  vanilla bars: top %d, bottom %d of %d rows: %.4f of the 4:3 height shows (the user's 16:9 shot: 827 / 1125 = %.4f)\n",
           WS_BAR_TOP, WS_BAR_BOT, WS_CANVAS_H, f, 827.0 / 1125.0);
    for (i = 0; i < NSIZES; ++i) {
        const int w = kSizes[i][0], h = kSizes[i][1];
        const float G = WsShape(w, h), aspect = 0.78125f * G;  // Refined's camera pair (CamAspect, CamZoomBits)
        const int wide = 3 * w > 4 * h + 2;
        for (nb = 0; nb < 3; ++nb) {  // 0: bars; 1: no bars, Pillars; 2: no bars, Fill
            WsCut o;
            int px;
            WsVanillaPicture(nb == 0, WS_BAR_TOP, WS_BAR_BOT, nb == 2 ? WS_NOBARS_FILL : WS_NOBARS_PILLARS, &f, &c);
            WsCutFrame(G, WS_CUT_VANILLA, 1, f, c, &o);
            px = WsPillarPx(w, o.pillar);
            sprintf(what, "%dx%d case %d: Vanilla Frame only at a wide shape", w, h, nb);
            CHECK2(o.crop == wide, what, o.crop, wide);
            if (!wide) {
                CHECK2(o.zoom == G && o.shift == 0.0f && px == 0, "4:3: unchanged", o.zoom, o.shift);
                continue;
            }
            for (fv = 0; fv < (int)(sizeof kFov / sizeof kFov[0]); ++fv) {
                const float fov = kFov[fv];
                const Pj a = ProjOf(fov, 0.78125f, 1.0f, 0.0f), p = ProjOf(fov, aspect, o.zoom, o.shift);
                const double edge = 1.0 - 2.0 * px / (double)w;                 // the screen NDC x the pillars leave
                const double xw = edge / ScrX(&p, fov, 1.0);                     // the 4:3 half-widths between them
                const double y0 = Back43Y(&p, fov, -1.0), y1 = Back43Y(&p, fov, 1.0);  // the screen's top / bottom rows
                const double ext = fabs(y0) > fabs(y1) ? fabs(y0) : fabs(y1);
                sprintf(what, "%dx%d fov %.2f case %d: never wider than the 4:3 frame", w, h, fov, nb);
                CHECK2(xw <= 1.0 + 1e-5, what, xw, px);
                sprintf(what, "%dx%d fov %.2f case %d: at most a pixel of the 4:3 width under the pillars", w, h, fov, nb);
                CHECK2(xw >= 1.0 - 2.0 / (w * o.zoom) - 1e-5, what, xw, px);
                sprintf(what, "%dx%d fov %.2f case %d: never above / below the 4:3 frame", w, h, fov, nb);
                CHECK2(y0 >= -1.0 - 1e-5 && y1 <= 1.0 + 1e-5, what, y0, y1);
                if (nb == 0) {
                    sprintf(what, "%dx%d fov %.2f: never shorter than the vanilla bar-to-bar picture (rows 51 .. 380 on screen)", w, h, fov);
                    CHECK2(ScrY(&p, fov, vTop) >= -1.0 - 1e-5 && ScrY(&p, fov, vBot) <= 1.0 + 1e-5, what, ScrY(&p, fov, vTop), ScrY(&p, fov, vBot));
                    sprintf(what, "%dx%d fov %.2f: centred on the vanilla picture", w, h, fov);
                    CHECK2(fabs(ScrY(&p, fov, vTop) + ScrY(&p, fov, vBot)) < 1e-5, what, ScrY(&p, fov, vTop), ScrY(&p, fov, vBot));
                    sprintf(what, "%dx%d fov %.2f: the full screen (no pillars) when the screen is no wider than 1.8155:1", w, h, fov);
                    CHECK2((px == 0) == ((double)w / h <= (4.0 / 3.0) / f + 1e-6), what, px, (double)w / h);
                } else if (nb == 1) {
                    sprintf(what, "%dx%d fov %.2f: no bars, Pillars: the whole 4:3 frame", w, h, fov);
                    CHECK2(fabs(y0 + 1.0) < 1e-5 && fabs(y1 - 1.0) < 1e-5 && px > 0, what, y0, y1);
                } else {
                    sprintf(what, "%dx%d fov %.2f: no bars, Fill: the 4:3 width, the full screen, centred", w, h, fov);
                    CHECK2(px == 0 && o.zoom == 1.0f && o.shift == 0.0f && fabs(y0 + G) < 1e-5, what, y0, px);
                }
                sprintf(what, "%dx%d fov %.2f case %d: the stock pixel shape", w, h, fov, nb);
                CHECK2(fabs((p.m11 / p.m00) / ((double)w / h) - (a.m11 / a.m00) / (4.0 / 3.0)) < 1e-4, what, p.m11 / p.m00, a.m11 / a.m00);
                sprintf(what, "%dx%d fov %.2f case %d: Jasper (1.2 half-widths left) is hidden", w, h, fov, nb);
                CHECK2(fabs(ScrX(&p, fov, -1.2)) > edge, what, ScrX(&p, fov, -1.2), edge);
                sprintf(what, "%dx%d fov %.2f case %d: the frustum holds the picture (aspect x factor >= the view's height)", w, h, fov, nb);
                CHECK2(G * o.frustum >= ext * 1.0 - 1e-5 && o.frustum >= 1.0f, what, G * o.frustum, ext);
            }
        }
        for (mode = 0; mode < WS_CUT_N; ++mode)
            for (scene = 0; scene <= 1; ++scene) {
                WsCut o;
                WsVanillaPicture(1, WS_BAR_TOP, WS_BAR_BOT, WS_NOBARS_PILLARS, &f, &c);
                WsCutFrame(G, mode, scene, f, c, &o);
                sprintf(what, "%dx%d mode %d scene %d: Hor+ (zoom G, no shift, no pillars) unless No Bars / Full Width in a cut-scene", w, h, mode, scene);  // v3.66 CS366
                if (!(scene && wide))  // v3.66 CS366: Full Width crops too (ws365_test checks its numbers)  // v3.70.1 P3: every mode crops in a scene (Original too; ws3701_test)
                    CHECK2(!o.crop && o.zoom == G && o.shift == 0.0f && o.pillar == 0.0f && o.frustum == 1.0f, what, o.zoom, G);
            }
    }
    {
        WsCut o;
        WsVanillaPicture(1, 300, 300, WS_NOBARS_PILLARS, &f, &c);
        CHECK(f == 329.0f / 448.0f, "a strange bar record: the stock bars");
        WsVanillaPicture(1, -3, 68, WS_NOBARS_PILLARS, &f, &c);
        CHECK(f == 329.0f / 448.0f, "a negative bar: the stock bars");
        WsCutFrame(0.0f, WS_CUT_VANILLA, 1, 0.73f, 0.0f, &o);
        CHECK(o.zoom == 1.0f && !o.crop, "a bad shape: the stock zoom, no crop");
        CHECK(WsShape(0, 0) == 1.0f && WsShape(1024, 768) == 1.0f, "WsShape: 1 at 4:3 and for a bad size");
        CHECK(fabs(WsShape(2560, 1440) - 0.75f) < 1e-6f, "WsShape: 0.75 at 16:9");
        CHECK(WsPillarPx(2560, 0.0f) == 0 && WsPillarPx(1000, 0.1234f) == 124 && WsPillarPx(100, 0.9f) == 50, "WsPillarPx");
    }
    {   // the numbers of the sheet and the log, at the user's 16:9 and an ultrawide
        static const int kShow[][2] = { { 1920, 1200 }, { 2560, 1440 }, { 2560, 1080 }, { 3840, 1080 } };
        for (i = 0; i < 4; ++i) {
            WsCut o;
            float y0, y1, wd;
            WsVanillaPicture(1, WS_BAR_TOP, WS_BAR_BOT, WS_NOBARS_PILLARS, &f, &c);
            WsCutFrame(WsShape(kShow[i][0], kShow[i][1]), WS_CUT_VANILLA, 1, f, c, &o);
            WsCutShows(WsShape(kShow[i][0], kShow[i][1]), &o, &y0, &y1, &wd);
            printf("  %dx%d: zoom %.4f shift %+.4f pillars %d px: rows %.1f .. %.1f of 448 (vanilla 51 .. 380), %.1f %% of the 4:3 width\n",
                   kShow[i][0], kShow[i][1], o.zoom, o.shift, WsPillarPx(kShow[i][0], o.pillar), 224 * (1 + y0), 224 * (1 + y1), wd * 100);
        }
    }
}

// Pixels a span [x0, x1) of pixel-edge coordinates covers fully (pixel i spans [i, i + 1))
static void TestLook(void)
{
    int i, k;
    char what[200];
    double worstL[5] = { 9, 9, 9, 9, 9 };
    for (i = 0; i < NSIZES; ++i) {
        const int w = kSizes[i][0], h = kSizes[i][1];
        const float S = (float)((double)w / h / (4.0 / 3.0));
        const float L = WsLookYawLimit(S, w);
        const double ar = (double)w / h;
        const int shape = ar <= 1.34 ? 0 : ar <= 1.61 ? 1 : ar <= 1.79 ? 2 : ar <= 2.5 ? 3 : 4;  // 4:3, 16:10, 16:9, 21:9 (64:27), 32:9
        if (L < worstL[shape]) worstL[shape] = L;
        sprintf(what, "%dx%d: the limit is in 0..1", w, h);
        CHECK2(L >= 0.0f && L <= 1.0f, what, L, S);
        if (S <= 1.001f) {
            int l, r;
            sprintf(what, "%dx%d (4:3): the stock pan +-1", w, h);
            CHECK2(L == 1.0f, what, L, S);
            CHECK(!WsLookSides(w, S, 1.0f, &l, &r) && !l && !r, "4:3: no black beside the frame");
            continue;
        }
        for (k = -200; k <= 200; ++k) {
            const float yaw = WsClampYaw((float)k / 100.0f, L);  // the mouse / stick asking for anything up to +-2
            float a, b;
            int l, r;
            WsLookPicture(w, S, yaw, &a, &b);
            WsLookSides(w, S, yaw, &l, &r);
            sprintf(what, "%dx%d yaw %.3f: held to +-L", w, h, yaw);
            CHECK2(fabsf(yaw) <= L + 1e-6f, what, yaw, L);
            if (L > 0.0f) {
                sprintf(what, "%dx%d yaw %.3f: the frame covers the screen with a pixel to spare", w, h, yaw);
                CHECK2(a <= -0.999f && b >= (float)w + 0.999f, what, a, b - w);
                sprintf(what, "%dx%d yaw %.3f: no black needed", w, h, yaw);
                CHECK2(l == 0 && r == 0, what, l, r);
            } else {
                sprintf(what, "%dx%d yaw %.3f: picture + black cover the screen", w, h, yaw);
                CHECK2((float)l >= a + 0.5f - 1e-3f && (float)(w - r) <= b - 0.5f + 1e-3f, what, l - a, b - (w - r));
                sprintf(what, "%dx%d yaw %.3f: the black hides at most 1.5 px of the frame", w, h, yaw);
                CHECK2((float)l <= a + 1.5f && (float)(w - r) >= b - 1.5f, what, l - a, b - (w - r));
            }
        }
        {   // the issue: the stock pan's ends show what lies beyond the frame at every wide shape
            float a, b;
            WsLookPicture(w, S, -1.0f, &a, &b);
            sprintf(what, "%dx%d: the stock yaw -1 shows the street on the left", w, h);
            CHECK2(a > 0.0f, what, a, S);
            WsLookPicture(w, S, 1.0f, &a, &b);
            sprintf(what, "%dx%d: the stock yaw +1 shows the street on the right", w, h);
            CHECK2(b < (float)w, what, b, w);
        }
        {   // L is the largest such limit (a little more would show the street), unless held at 0 or 1
            if (L > 0.0f && L < 1.0f) {
                float a, b, a2, b2;
                WsLookPicture(w, S, -(L + 0.01f), &a, &b);
                WsLookPicture(w, S, L + 0.01f, &a2, &b2);
                sprintf(what, "%dx%d: L is tight (one hundredth more uncovers an edge)", w, h);
                CHECK2(a > -1.0f || b2 < (float)w + 1.0f, what, a, b2 - w);
            }
        }
    }
    CHECK2(fabs(WsLookYawLimit(1.2f, 1920) - 0.799) < 0.01, "16:10 1920x1200: +-0.80", WsLookYawLimit(1.2f, 1920), 0.799);
    CHECK2(fabs(WsLookYawLimit(4.0f / 3.0f, 2560) - 0.664) < 0.01, "16:9 2560x1440: +-0.66", WsLookYawLimit(4.0f / 3.0f, 2560), 0.664);
    CHECK2(fabs(WsLookYawLimit(1.7777778f, 2560) - 0.220) < 0.01, "21:9 2560x1080: +-0.22", WsLookYawLimit(1.7777778f, 2560), 0.220);
    CHECK2(WsLookYawLimit(2.6666667f, 3840) == 0.0f, "32:9 3840x1080: 0 (the picture is narrower than the screen)", WsLookYawLimit(2.6666667f, 3840), 0);
    CHECK2(WsLookYawLimit(1.0f, 1024) == 1.0f && WsLookYawLimit(0.9f, 1024) == 1.0f && WsLookYawLimit(1.5f, 0) == 1.0f,
           "no squeeze or a bad size: the stock +-1", 0, 0);
    {   // monotonic: a wider shape never gets more pan
        float s, prev = 2.0f;
        int ok = 1;
        for (s = 1.0f; s < 3.0f; s += 0.01f) {
            const float L = WsLookYawLimit(s, 2560);
            if (L > prev + 1e-6f) ok = 0;
            prev = L;
        }
        CHECK(ok, "the limit never grows with the shape");
    }
    {   // the stock clamp's NaN: left alone
        const float nan = (float)(0.0 / 0.0 * 0.0 + sqrt(-1.0));
        const float c = WsClampYaw(nan, 0.5f);
        CHECK(c != c, "NaN stays NaN (as the stock clamp leaves it)");
        CHECK(WsClampYaw(0.3f, 0.5f) == 0.3f && WsClampYaw(0.7f, 0.5f) == 0.5f && WsClampYaw(-0.7f, 0.5f) == -0.5f &&
              WsClampYaw(1.5f, 1.0f) == 1.0f && WsClampYaw(-1.5f, 1.0f) == -1.0f, "the clamp");
    }
    // the patch bytes' arithmetic (widescreen.inc WsInstall): 0x54BC13 fstp st0 (2) + call (5) + jmp short at 0x54BC1A
    CHECK(0x54BC1A + 2 + 0x1F == 0x54BC3B && 0x54BC13 + 11 == 0x54BC1E, "the short jump lands on the pitch clamp 0x54BC3B");
    printf("  look-out limits (worst per shape): 4:3 %.3f, 16:10 %.3f, 16:9 %.3f, 21:9 %.3f, 32:9 %.3f\n", worstL[0], worstL[1],
           worstL[2], worstL[3], worstL[4]);
}

int main(void)
{
    TestParse();
    TestCutCamera();
    TestLook();
    printf("%s: %d checks, %d failed\n", g_fail ? "FAILED" : "OK", g_n, g_fail);
    return g_fail ? 1 : 0;
}
