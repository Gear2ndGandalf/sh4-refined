// v3.62 MN362: menuwide_sim.h native test (staging/v362_feedback/w2_menus/PLAN.md; USER_FEEDBACK_v361 improvement 6).
// 1. The ini words: [Window] MenuSides Ambient / Black (1 / 0, any case, a trailing comment; missing = Ambient; unknown =
//    Ambient, reported), [Window] MenuBackdrop Sides / Stretch.
// 2. The strips at all 30 sizes of the Aspect Ratio row, for the three canvases the code meets (the 512 sprite canvas,
//    the 640 canvas, a space-0 batch in GS units centred on 2048), mapped to pixels the way the GPU does (clip -> x):
//    at every wide size both strips are drawn; together with the 4:3 picture they cover every pixel column of the
//    screen (no gap, so nothing of the black or the world shows between them); each strip runs past its screen edge;
//    each strip reaches under the picture by at most 2 px (the picture, drawn after, hides it); each strip covers at
//    least the black pillar VwPillars clears; at 4:3 and narrower nothing is drawn.
// 3. The texture: each strip starts at the picture's edge texel (no seam), mirrors MW_BAND_PERMILLE of the picture into
//    the side, never samples outside the picture; the sprite's whole-texel u0 / u1 give back those u through the game's
//    +0.5 / -0.5 rule; a batch keeps float u.
// 4. Refusals: a mirrored or too narrow texture span, NaN / infinite input, a picture already reaching the screen edge
//    (a zoomed map), s <= 1.
// 5. The colours: MwScale keeps alpha, scales the three colour bytes; Ambient's ramp is brighter beside the picture than
//    at the screen edge and never above the picture; Black is 0 / 0.
// 6. MwBatchExtent over the game's GfxQueueRect quad (0x563D50: six vertices), a NaN vertex, too few vertices.
// Build and run: test\build_mw_test.cmd (cl /O2 x86, as build.cmd).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "../src/menuwide_sim.h"
#include "../src/views_sim.h"

static int g_fail, g_n;
static void Check(int ok, const char *what)
{
    ++g_n;
    if (!ok) {
        ++g_fail;
        printf("FAIL  %s\n", what);
    }
}

static const int kSizes[5][6][2] = {  // sh4windowmod.c kSizes (the Aspect Ratio row's sizes)
    { { 640, 480 }, { 1024, 768 }, { 1280, 960 }, { 1600, 1200 }, { 2048, 1536 }, { 2880, 2160 } },
    { { 768, 480 }, { 1280, 800 }, { 1440, 900 }, { 1920, 1200 }, { 2560, 1600 }, { 3840, 2400 } },
    { { 854, 480 }, { 1280, 720 }, { 1366, 768 }, { 1920, 1080 }, { 2560, 1440 }, { 3840, 2160 } },
    { { 1720, 720 }, { 1920, 800 }, { 2560, 1080 }, { 3440, 1440 }, { 3840, 1600 }, { 5120, 2160 } },
    { { 1920, 540 }, { 2560, 720 }, { 3200, 900 }, { 3840, 1080 }, { 5120, 1440 }, { 7680, 2160 } },
};

static void TestWords(void)
{
    int k;
    Check(MwSidesParse("Ambient", &k) == MW_SIDES_AMBIENT && k, "MenuSides=Ambient");
    Check(MwSidesParse("ambient", &k) == MW_SIDES_AMBIENT && k, "MenuSides=ambient");
    Check(MwSidesParse("Black", &k) == MW_SIDES_BLACK && k, "MenuSides=Black");
    Check(MwSidesParse("  BLACK ; old", &k) == MW_SIDES_BLACK && k, "MenuSides=BLACK with a comment");
    Check(MwSidesParse("1", &k) == MW_SIDES_AMBIENT && k, "MenuSides=1");
    Check(MwSidesParse("0", &k) == MW_SIDES_BLACK && k, "MenuSides=0");
    Check(MwSidesParse("", &k) == MW_SIDES_AMBIENT && k, "MenuSides missing = Ambient");
    Check(MwSidesParse(NULL, &k) == MW_SIDES_AMBIENT && k, "MenuSides NULL = Ambient");
    Check(MwSidesParse("Blurry", &k) == MW_SIDES_AMBIENT && !k, "MenuSides unknown = Ambient, reported");
    Check(MwSidesParse("Blackout", &k) == MW_SIDES_AMBIENT && !k, "MenuSides=Blackout is not Black");
    Check(!strcmp(kMwSidesIni[MW_SIDES_AMBIENT], "Ambient") && !strcmp(kMwSidesIni[MW_SIDES_BLACK], "Black"), "MenuSides words");
    Check(MwBackParse("Sides", &k) == MW_BACK_SIDES && k, "MenuBackdrop=Sides");
    Check(MwBackParse("stretch", &k) == MW_BACK_STRETCH && k, "MenuBackdrop=stretch");
    Check(MwBackParse("0", &k) == MW_BACK_STRETCH && k && MwBackParse("1", &k) == MW_BACK_SIDES && k, "MenuBackdrop=0 / 1");
    Check(MwBackParse("", &k) == MW_BACK_SIDES && k, "MenuBackdrop missing = Sides");
    Check(MwBackParse("wide", &k) == MW_BACK_SIDES && !k, "MenuBackdrop unknown = Sides, reported");
}

// pixel x of canvas unit x under the native set (clip = (x - cx) / hw; x_px = (clip + 1) * w / 2)
static double Px(double cx, double hw, int w, double x) { return ((x - cx) / hw + 1.0) * w / 2.0; }

static void TestStrips(void)
{
    static const struct { float cx, hw, px0, px1; const char *name; } kCanvas[3] = {
        { 256.0f, 256.0f, 0.0f, 512.0f, "sprite 512" },
        { 320.0f, 320.0f, 0.0f, 640.0f, "sprite 640" },
        { 2048.0f, 256.0f, 1792.0f, 2304.0f, "batch space 0" },
    };
    int a, i, c, bad = 0, wide = 0;
    char msg[256];
    for (a = 0; a < 5; ++a)
        for (i = 0; i < 6; ++i)
            for (c = 0; c < 3; ++c) {
                const int w = kSizes[a][i][0], h = kSizes[a][i][1];
                const float s = (3.0f * w) / (4.0f * h), cx = kCanvas[c].cx, hw = kCanvas[c].hw;
                const float px0 = kCanvas[c].px0, px1 = kCanvas[c].px1, pu0 = 0.0f, pu1 = 512.0f;
                MwStrip L, R;
                int left = 0, right = 0, m;
                double picL, picR, lx0, lx1, rx0, rx1, band = MwBand(pu1 - pu0);
                memset(&L, 0, sizeof L);
                memset(&R, 0, sizeof R);
                m = MwStrips(cx, hw, w, s, px0, px1, pu0, pu1, c < 2 ? 0.5f : 0.0f, &L, &R);
                if (!VwPillars(w, h, &left, &right) || s <= 1.001f) {
                    sprintf(msg, "%dx%d %s: nothing at 4:3 or narrower (m %d)", w, h, kCanvas[c].name, m);
                    Check(m == 0, msg);
                    continue;
                }
                ++wide;
                sprintf(msg, "%dx%d %s: both strips", w, h, kCanvas[c].name);
                Check(m == 3, msg);
                if (m != 3) { ++bad; continue; }
                // the picture under the interface set: native n(px0) .. n(px1)
                picL = Px(cx, hw, w, MwNative(cx, s, px0));
                picR = Px(cx, hw, w, MwNative(cx, s, px1));
                lx0 = Px(cx, hw, w, L.x0); lx1 = Px(cx, hw, w, L.x1);
                rx0 = Px(cx, hw, w, R.x0); rx1 = Px(cx, hw, w, R.x1);
                sprintf(msg, "%dx%d %s: the strips run past the screen edges (%.2f, %.2f px)", w, h, kCanvas[c].name, lx0, rx1 - w);
                Check(lx0 <= -1.0 && rx1 >= w + 1.0, msg);
                sprintf(msg, "%dx%d %s: no gap beside the picture (left strip ends %.2f, picture %.2f .. %.2f, right starts %.2f)",
                        w, h, kCanvas[c].name, lx1, picL, picR, rx0);
                Check(lx1 >= picL + 0.5 && rx0 <= picR - 0.5, msg);
                sprintf(msg, "%dx%d %s: under the picture by at most 2 px (%.2f, %.2f)", w, h, kCanvas[c].name, lx1 - picL, picR - rx0);
                Check(lx1 - picL <= 2.0 && picR - rx0 <= 2.0, msg);
                sprintf(msg, "%dx%d %s: each strip covers its black pillar (%d | %d px; strips to %.2f / from %.2f)", w, h,
                        kCanvas[c].name, left, right, lx1, rx0);
                Check(lx1 >= left - 0.5 - 2.0 && rx0 <= w - right + 0.5 + 2.0, msg);  // the pillars overlap the picture by 1 px
                // texture
                sprintf(msg, "%dx%d %s: mirrored band (left %.2f -> %.2f, right %.2f -> %.2f, band %.2f)", w, h,
                        kCanvas[c].name, L.uL, L.uR, R.uL, R.uR, band);
                Check(L.uL > L.uR && R.uL > R.uR && fabs((L.uL - L.uR) - band) < 1e-3 && fabs((R.uL - R.uR) - band) < 1e-3, msg);
                sprintf(msg, "%dx%d %s: the edge texel beside the picture, inside the picture", w, h, kCanvas[c].name);
                Check(L.uR >= pu0 && L.uR <= pu0 + 0.5f && R.uL <= pu1 && R.uL >= pu1 - 0.5f && L.uL <= pu1 && R.uR >= pu0, msg);
                if (c < 2) {  // a sprite: whole texels, the game adds +0.5 at u0 and -0.5 at u1
                    int u0, u1;
                    MwSpriteU(&L, &u0, &u1);
                    sprintf(msg, "%dx%d %s: left u0 %d u1 %d", w, h, kCanvas[c].name, u0, u1);
                    Check(u1 == 1 && u0 == 41 && fabs((u0 + 0.5) - L.uL) <= 0.5 && fabs((u1 - 0.5) - L.uR) < 1e-6, msg);
                    MwSpriteU(&R, &u0, &u1);
                    sprintf(msg, "%dx%d %s: right u0 %d u1 %d", w, h, kCanvas[c].name, u0, u1);
                    Check(u0 == 511 && u1 == 471 && fabs((u0 + 0.5) - R.uL) < 1e-6 && fabs((u1 - 0.5) - R.uR) <= 0.5, msg);
                }
            }
    sprintf(msg, "%d wide size x canvas cases (expect 72), %d bad", wide, bad);
    Check(wide == 72 && !bad, msg);
}

static void TestRefusals(void)
{
    MwStrip L, R;
    volatile double zero = 0.0;
    const float nan = (float)sqrt(-1.0), inf = (float)(1.0 / zero);
    const float s169 = (3.0f * 1920) / (4.0f * 1080);
    Check(MwStrips(256, 256, 1920, 1.0f, 0, 512, 0, 512, 0.5f, &L, &R) == 0, "s = 1: nothing");
    Check(MwStrips(256, 256, 1920, 0.75f, 0, 512, 0, 512, 0.5f, &L, &R) == 0, "s < 1: nothing");
    Check(MwStrips(256, 256, 1920, s169, 0, 512, 512, 0, 0.5f, &L, &R) == 0, "a mirrored texture span: nothing");
    Check(MwStrips(256, 256, 1920, s169, 0, 512, 0, 7, 0.5f, &L, &R) == 0, "7 texels: nothing");
    Check(MwStrips(256, 256, 1920, s169, 0, 512, 0, 8, 0.5f, &L, &R) == 3, "8 texels: drawn");
    Check(MwBand(8.0f) == 2.0f && MwBand(512.0f) > 40.9f && MwBand(512.0f) < 41.0f && MwBand(3.0f) == 1.5f, "the band's limits");
    Check(MwStrips(256, 256, 1920, nan, 0, 512, 0, 512, 0.5f, &L, &R) == 0, "s NaN: nothing");
    Check(MwStrips(256, 256, 1920, s169, nan, 512, 0, 512, 0.5f, &L, &R) == 0, "x NaN: nothing");
    Check(MwStrips(256, 256, 1920, s169, 0, inf, 0, 512, 0.5f, &L, &R) == 0, "x infinite: nothing");
    Check(MwStrips(256, 256, 1920, s169, 0, 512, 0, nan, 0.5f, &L, &R) == 0, "u NaN: nothing");
    Check(MwStrips(256, nan, 1920, s169, 0, 512, 0, 512, 0.5f, &L, &R) == 0, "hw NaN: nothing");
    Check(MwStrips(256, 256, 1920, s169, 0, 512, 0, 512, 0.5f, &L, &R) == 3, "16:9 full picture: both");
    Check(MwStrips(256, 256, 15, s169, 0, 512, 0, 512, 0.5f, &L, &R) == 0 &&
          MwStrips(256, 256, 70000, s169, 0, 512, 0, 512, 0.5f, &L, &R) == 0, "an implausible screen width: nothing");
    // a zoomed map: 1.6 x the canvas, centred: it reaches past both screen edges at 16:9 (n(-153.6) = 256 - 409.6 / 1.333)
    Check(MwStrips(256, 256, 1920, s169, -153.6f, 665.6f, 0, 512, 0.5f, &L, &R) == 0, "a zoomed map past both edges: nothing");
    // panned to the right: its left edge inside the screen, its right edge past it
    Check(MwStrips(256, 256, 1920, s169, 100.0f, 919.0f, 0, 512, 0.5f, &L, &R) == 1, "a map panned right: the left strip only");
    Check(MwStrips(256, 256, 1920, 7680.0f / 2160 * 0.75f, -700.0f, 300.0f, 0, 512, 0.5f, &L, &R) == 2, "a map panned left at 32:9: right only");
}

static void TestColours(void)
{
    int kIn, kOut;
    Check(MwScale(0x80808080u, 256) == 0x80808080u, "MwScale 256 keeps the colour");
    Check(MwScale(0x80808080u, 0) == 0x80000000u, "MwScale 0: black, alpha kept");
    Check(MwScale(0xFF203040u, 128) == 0xFF101820u, "MwScale 128 halves the colour bytes, alpha kept");
    Check(MwScale(0x80808080u, 300) == 0x80808080u && MwScale(0x80808080u, -5) == 0x80000000u, "MwScale clamps k");
    MwShade(1, &kIn, &kOut);
    Check(kIn == MW_K_IN && kOut == MW_K_OUT && kIn > kOut && kOut > 0 && kIn <= 128, "Ambient: brighter beside the picture, never above half");
    MwShade(0, &kIn, &kOut);
    Check(kIn == 0 && kOut == 0, "Black: 0 / 0");
}

static void TestExtent(void)
{
    // GfxQueueRect(x0, y0, x1, y1, u0, v0, u1, v1): (x0,y0) (x1,y0) (x0,y1) (x1,y0) (x1,y1) (x0,y1); x y z rhw colour u v
    static const float q[6][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 0 }, { 1, 1 }, { 0, 1 } };
    float v[6 * 7];
    MwExtent e;
    int i;
    for (i = 0; i < 6; ++i) {
        v[i * 7 + 0] = 1792.0f + 512.0f * q[i][0];
        v[i * 7 + 1] = 1824.0f + 448.0f * q[i][1];
        v[i * 7 + 2] = 0.0f;
        v[i * 7 + 3] = 1.0f;
        memcpy(&v[i * 7 + 4], "\x80\x80\x80\xFF", 4);
        v[i * 7 + 5] = 512.0f * q[i][0];
        v[i * 7 + 6] = 448.0f * q[i][1];
    }
    Check(MwBatchExtent(v, 6, 7, &e) && e.x0 == 1792.0f && e.x1 == 2304.0f && e.y0 == 1824.0f && e.y1 == 2272.0f &&
          e.uAtX0 == 0.0f && e.uAtX1 == 512.0f && e.v0 == 0.0f && e.v1 == 448.0f, "the save picture's quad");
    Check(!MwBatchExtent(v, 2, 7, &e), "two vertices: no extent");
    Check(!MwBatchExtent(NULL, 6, 7, &e), "no vertices: no extent");
    v[4 * 7 + 5] = (float)sqrt(-1.0);
    Check(!MwBatchExtent(v, 6, 7, &e), "a NaN u: no extent");
}

int main(void)
{
    TestWords();
    TestStrips();
    TestRefusals();
    TestColours();
    TestExtent();
    printf("menuwide_sim_test: %d checks, %d failure(s)\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
