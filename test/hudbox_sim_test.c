// v3.63 HW363: the native test of src\hudbox_sim.h (Interface > HUD Width): the ini words, the box B / shift D / export
// S / B at every shape from 5:4 to 48:9, both orders of two monitors (nothing is kept between sizes; a monitor left or right
// of the main one), the pieces' pixels against the box's edges, Playable Eileen's plus and ring models, Refined's rings, and
// the HUD pieces' return addresses. Build: test\build_hudbox_test.cmd (x86 /O2 /W3, as build.cmd).
#include <stdio.h>
#include <math.h>
#include "../src/hudbox_sim.h"

static int g_n, g_fail;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static int Near(double a, double b, double eps) { return fabs(a - b) <= eps; }

typedef struct { int w, h; const char *name; } Size;
static const Size kSizes[] = {
    { 1280, 1024, "5:4" },    { 1024, 768, "4:3" },     { 1600, 1200, "4:3" },    { 1680, 1050, "16:10" },
    { 1920, 1200, "16:10" },  { 1366, 768, "16:9" },    { 1920, 1080, "16:9" },   { 2560, 1440, "16:9" },
    { 3840, 2160, "16:9" },   { 2560, 1080, "21:9" },   { 3440, 1440, "21:9" },   { 3840, 1600, "21:9" },
    { 3840, 1080, "32:9" },   { 5120, 1440, "32:9" },   { 5760, 1080, "48:9" },   { 784, 588, "4:3 window" },
    { 1176, 441, "32:9 window" },
};
#define NS ((int)(sizeof kSizes / sizeof kSizes[0]))

static void TestParse(void)
{
    static const struct { const char *s; int want, known; } k[] = {
        { "", HW_43, 1 }, { "4:3", HW_43, 1 }, { "43", HW_43, 1 }, { "4x3", HW_43, 1 }, { "0", HW_43, 1 }, { " 4:3 ", HW_43, 1 },
        { "16:9", HW_169, 1 }, { "169", HW_169, 1 }, { "16X9", HW_169, 1 }, { "1", HW_169, 1 }, { "16 : 9", HW_169, 1 },
        { "Full", HW_FULL, 1 }, { "FULL", HW_FULL, 1 }, { "full", HW_FULL, 1 }, { "2", HW_FULL, 1 },
        { "16:10", HW_43, 0 }, { "Wide", HW_43, 0 }, { "3", HW_43, 0 }, { "21:9", HW_43, 0 },
    };
    int i, m;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) {
        int known = -1;
        const int v = HwParse(k[i].s, &known);
        CHECK(v == k[i].want && known == k[i].known, "parse \"%s\": %d (known %d), want %d (%d)", k[i].s, v, known, k[i].want, k[i].known);
    }
    {
        int known = -1;
        CHECK(HwParse(0, &known) == HW_43 && known == 1, "parse NULL: the default");
    }
    for (m = 0; m < HW_N; ++m) {  // every written word reads back as itself
        int known = -1;
        CHECK(HwParse(kHwIni[m], &known) == m && known, "round trip %s", kHwIni[m]);
    }
}

// one size: every mode's box, shift, export, the pieces' pixels
static void TestSize(const Size *z, double vx)
{
    const float S = HwSqueeze(z->w, z->h), W = (float)z->w;
    const double unit = W / (512.0 * (S > 1.001f ? S : 1.0f));  // pixels of a canvas unit
    int m;
    for (m = 0; m < HW_N; ++m) {
        const float B = HwBoxB(m, S), D = HwShift(m, S), es = HwExportS(m, S);
        float bx0, bx1;
        HwBoxPx(m, W, S, &bx0, &bx1);
        CHECK(B >= 1.0f - 1e-6f && B <= (S > 1.0f ? S : 1.0f) + 1e-5f, "%dx%d %s: B %.4f in 1 .. S %.4f", z->w, z->h, kHwName[m], B, S);
        CHECK(Near(D, 256.0 * (B - 1.0), 1e-3) && D >= 0.0f, "%dx%d %s: D %.3f = 256 (B - 1)", z->w, z->h, kHwName[m], D);
        if (!(S > 1.001f)) {  // 4:3 or narrower: nothing moves, the export is 1
            CHECK(B == 1.0f && D == 0.0f && es == 1.0f, "%dx%d (%s, S %.3f) %s: no box (B %.3f D %.3f export %.3f)", z->w, z->h, z->name, S,
                  kHwName[m], B, D, es);
        }
        if (m == HW_43) CHECK(B == 1.0f && D == 0.0f && Near(es, S > 1.001f ? S : 1.0f, 1e-6), "%dx%d 4:3: today exactly (export %.4f)", z->w, z->h, es);
        if (m == HW_FULL && S > 1.001f) CHECK(Near(B, S, 1e-6) && Near(es, 1.0, 1e-6) && Near(bx0, 0.0, 0.01) && Near(bx1, W, 0.01),
                                              "%dx%d Full: the screen (B %.4f, box %.2f .. %.2f)", z->w, z->h, B, bx0, bx1);
        if (m == HW_169) {
            CHECK(Near(B, !(S > 1.001f) ? 1.0f : S < HW_B169 ? S : HW_B169, 1e-6), "%dx%d 16:9: B %.4f", z->w, z->h, B);
            if (S > 1.001f && S <= HW_B169 + 1e-4f)  // at 16:10 / 16:9 the 16:9 box is the whole screen: identical to Full
                CHECK(Near(B, HwBoxB(HW_FULL, S), 1e-6) && Near(D, HwShift(HW_FULL, S), 1e-4), "%dx%d (%s): 16:9 = Full", z->w, z->h, z->name);
            if (S > HW_B169 + 1e-3f)  // wider: a 16:9 box (H * 16 / 9 pixels wide)
                CHECK(Near(bx1 - bx0, z->h * 16.0 / 9.0, 0.05), "%dx%d 16:9: the box is %.2f px wide (16:9 of %d = %.2f)", z->w, z->h,
                      bx1 - bx0, z->h, z->h * 16.0 / 9.0);
        }
        // the left piece's canvas 0 lands on the box's left edge, the right piece's 512 on its right edge (any viewport x)
        CHECK(Near(HwPxX(0.0f, HwSideDx(-1, m, S), (float)vx, W, S), vx + bx0, 0.02), "%dx%d %s vx %.0f: left edge %.3f vs %.3f", z->w, z->h,
              kHwName[m], vx, HwPxX(0.0f, HwSideDx(-1, m, S), (float)vx, W, S), vx + bx0);
        CHECK(Near(HwPxX(512.0f, HwSideDx(+1, m, S), (float)vx, W, S), vx + bx1, 0.02), "%dx%d %s vx %.0f: right edge", z->w, z->h, kHwName[m], vx);
        CHECK(Near(HwPxX(256.0f, HwSideDx(0, m, S), (float)vx, W, S), vx + 0.5 * W, 0.01), "%dx%d %s: a centred piece stays", z->w, z->h, kHwName[m]);
        // a piece keeps its size (200 canvas units: the gauge's frame)
        CHECK(Near(HwPxX(222.0f, HwSideDx(-1, m, S), 0, W, S) - HwPxX(22.0f, HwSideDx(-1, m, S), 0, W, S), 200.0 * unit, 0.02),
              "%dx%d %s: the gauge keeps its width", z->w, z->h, kHwName[m]);
        // nothing leaves the screen: the gauge (22 .. 222), the eye (97 .. 137), the main ring (435 .. 469) inside 0 .. W
        CHECK(HwPxX(22.0f, HwSideDx(-1, m, S), 0, W, S) >= -0.01f && HwPxX(469.0f, HwSideDx(+1, m, S), 0, W, S) <= W + 0.01f,
              "%dx%d %s: the pieces stay on the screen", z->w, z->h, kHwName[m]);
        // Playable Eileen's plus (HudBuild: Auto A = (vh/448) / (vw/512) * s, origin (X + R) * A, a unit sc * A * vw / (512 s)):
        // with s = the export it sits (X + R) * H / 448 px right of the box's left edge, at its own size
        {
            const double s = es, A = (z->h / 448.0) / (W / 512.0) * s, X = 24.0 + 8.0;  // [HUD] X 24 + its ring's outer part
            const double origin = vx + 0.5 * W + (X * A - 256.0) * W / (512.0 * s), perUnit = A * W / (512.0 * s);
            CHECK(Near(origin - (vx + bx0), X * z->h / 448.0, 0.05), "%dx%d %s: PE's plus %.2f px from the box's edge (want %.2f)", z->w, z->h,
                  kHwName[m], origin - (vx + bx0), X * z->h / 448.0);
            CHECK(Near(perUnit, z->h / 448.0, 1e-6), "%dx%d %s: PE's plus keeps its size", z->w, z->h, kHwName[m]);
        }
        // Playable Eileen's ring (CrFrame: cx = vw/2 + (x - 256) vw / (512 s)) lands on HwSpreadX; Refined's small ring beside
        // it keeps its canvas offset (414 - 452 = -38 units)
        {
            const double peRing = 0.5 * W + (452.0 - 256.0) * W / (512.0 * es);
            CHECK(Near(HwPxX(HwSpreadX(452.0f, m, S), 0.0f, 0.0f, W, S), peRing, 0.02), "%dx%d %s: PE's ring = the spread map", z->w, z->h, kHwName[m]);
            CHECK(Near(HwRingBesidePx(414.0f, 452.0f, W, S, m) - peRing, -38.0 * unit, 0.02), "%dx%d %s: the small ring beside PE's", z->w, z->h,
                  kHwName[m]);
            CHECK(Near(HwRingPx(452.0f, W, S, m), (bx1) - (512.0 - 452.0) * unit, 0.02), "%dx%d %s: Refined's ring 60 units from the box's edge",
                  z->w, z->h, kHwName[m]);
        }
    }
    // the box grows with the mode: 4:3 <= 16:9 <= Full
    CHECK(HwBoxB(HW_43, S) <= HwBoxB(HW_169, S) + 1e-6f && HwBoxB(HW_169, S) <= HwBoxB(HW_FULL, S) + 1e-6f, "%dx%d: 4:3 <= 16:9 <= Full", z->w, z->h);
}

// two monitors, both orders: the second size's answers are the same as for that size alone (nothing kept), with the game
// on a monitor left of the main one (viewport x is the back buffer's 0 either way; vx tests the formula's offset)
static void TestMonitors(void)
{
    static const int kPairs[][4] = { { 2560, 1440, 5120, 1440 }, { 1920, 1080, 3440, 1440 }, { 3840, 1600, 1024, 768 }, { 1280, 1024, 3840, 1080 } };
    int p, o, m;
    for (p = 0; p < (int)(sizeof kPairs / sizeof kPairs[0]); ++p)
        for (o = 0; o < 2; ++o) {
            const int w1 = kPairs[p][o ? 2 : 0], h1 = kPairs[p][o ? 3 : 1], w2 = kPairs[p][o ? 0 : 2], h2 = kPairs[p][o ? 1 : 3];
            for (m = 0; m < HW_N; ++m) {
                const float S1 = HwSqueeze(w1, h1), S2 = HwSqueeze(w2, h2);
                const float a1 = HwShift(m, S1), b2 = HwShift(m, S2), e2 = HwExportS(m, S2);
                const float fresh = HwShift(m, HwSqueeze(w2, h2)), freshE = HwExportS(m, HwSqueeze(w2, h2));
                (void)a1;
                CHECK(b2 == fresh && e2 == freshE, "monitors %dx%d -> %dx%d %s: the second size alone", w1, h1, w2, h2, kHwName[m]);
            }
        }
    for (o = 0; o < NS; ++o) {  // the main monitor's right (+W) and left (-W) neighbours
        TestSize(&kSizes[o], (double)kSizes[o].w);
        TestSize(&kSizes[o], -(double)kSizes[o].w);
    }
}

static void TestSites(void)
{
    static const unsigned long kLeft[] = { HW_RET_GAUGE_FILL, HW_RET_GAUGE_CHANGE, HW_RET_GAUGE_FRAME, HW_RET_EYE_0, HW_RET_EYE_1, HW_RET_EYE_2 };
    static const unsigned long kNot[] = { 0x50ED14, 0x50ED18, 0x50ED1A, 0x50EBC0, 0x4F4D11, 0x516AC5, 0x4CE1C5, 0x4CCD2A, 0x553286, 0x50EF0D, 0 };
    int i;
    for (i = 0; i < 6; ++i) CHECK(HwSpriteSide(kLeft[i]) == -1, "sprite ret %08lX: a left piece", kLeft[i]);
    for (i = 0; i < (int)(sizeof kNot / sizeof kNot[0]); ++i) CHECK(HwSpriteSide(kNot[i]) == 0, "sprite ret %08lX: not a HUD piece", kNot[i]);
    CHECK(HwFlushSide(HW_RET_PIE_FLUSH) == -1 && HwFlushSide(0x50EBBB) == 0 && HwFlushSide(0x553286) == 0 && HwFlushSide(0x570584) == 0,
          "the charge pie's flush only");
    // the return addresses are the calls' ends (call rel32 = 5 bytes): 50ED14 / 50ED51 / 50ED80, 50EBBB, 4F4D11 / 4F4EDC / 4F4F62
    CHECK(HW_RET_GAUGE_FILL == 0x50ED14u + 5 && HW_RET_GAUGE_CHANGE == 0x50ED51u + 5 && HW_RET_GAUGE_FRAME == 0x50ED80u + 5 &&
          HW_RET_PIE_FLUSH == 0x50EBBBu + 5 && HW_RET_EYE_0 == 0x4F4D11u + 5 && HW_RET_EYE_1 == 0x4F4EDCu + 5 && HW_RET_EYE_2 == 0x4F4F62u + 5,
          "the return addresses follow the calls");
}

int main(void)
{
    int i;
    TestParse();
    for (i = 0; i < NS; ++i) TestSize(&kSizes[i], 0.0);
    TestMonitors();
    TestSites();
    // the numbers the mock-up shows (tools\hw363_dump.c prints the same)
    printf("shape      size        S      | 4:3: D  | 16:9: B   D     | Full: B   D\n");
    for (i = 0; i < NS; ++i) {
        const float S = HwSqueeze(kSizes[i].w, kSizes[i].h);
        printf("%-10s %5dx%-5d %.3f  | %5.1f   | %.3f %6.1f   | %.3f %6.1f\n", kSizes[i].name, kSizes[i].w, kSizes[i].h, S, HwShift(HW_43, S),
               HwBoxB(HW_169, S), HwShift(HW_169, S), HwBoxB(HW_FULL, S), HwShift(HW_FULL, S));
    }
    printf("%s: %d checks, %d failed\n", g_fail ? "FAILED" : "OK", g_n, g_fail);
    return g_fail ? 1 : 0;
}
