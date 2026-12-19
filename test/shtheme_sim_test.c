// v3.81 V2: native test of src\shtheme_sim.h (test\build_sht_test.cmd): Item Shine's looks. The stock look is v3.80's
// shine exactly (sizes, alphas, the warm tint's colour rule, one additive pass); Infrared Vision a bigger, brighter, pure
// white glint; Memo Sketch an ink star (dark sepia, alpha in the alpha byte) under a smaller white core; bad input is safe.
#include <stdio.h>
#include <math.h>
#include <float.h>
#include "../src/shtheme_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// v3.80's colour rule (items_draw.inc SparkleDrawList before v3.81)
static unsigned OldColour(unsigned tint, float a)
{
    if (a < 0.0f) a = 0.0f;
    if (a > 1.0f) a = 1.0f;
    return (unsigned)(((tint >> 16) & 0xFF) * a) << 16 | (unsigned)(((tint >> 8) & 0xFF) * a) << 8 | (unsigned)((tint & 0xFF) * a) |
           0xFF000000u;
}
static float Luma(unsigned c)
{
    return (0.2126f * (float)((c >> 16) & 0xFF) + 0.7152f * (float)((c >> 8) & 0xFF) + 0.0722f * (float)(c & 0xFF)) / 255.0f;
}

static void TestStock(void)
{
    static const float kA[7] = { 0.0f, 0.1f, 0.37f, 0.5f, 0.99f, 1.0f, 1.25f };
    int i, layer;
    for (i = 0; i < 7; ++i) {
        CHECK(ShtColour(SHT_STOCK, 0, kA[i]) == OldColour(0xFFF0C8u, kA[i]), "stock colour at %.2f: %08X vs %08X", kA[i],
              ShtColour(SHT_STOCK, 0, kA[i]), OldColour(0xFFF0C8u, kA[i]));
        for (layer = 0; layer < 2; ++layer) {
            float sz = 31.5f, a = kA[i];
            const int draw = ShtPoint(SHT_STOCK, 0, layer, &sz, &a);
            CHECK(sz == 31.5f && a == (kA[i] > 1.0f ? 1.0f : kA[i]) && draw == (kA[i] > 0.0f), "stock layer %d at %.2f: size %g alpha %g", layer,
                  kA[i], sz, a);
            sz = 31.5f, a = kA[i];
            CHECK(!ShtPoint(SHT_STOCK, 1, layer, &sz, &a), "stock has no ink pass (layer %d)", layer);
        }
    }
    CHECK(ShtGet(-1) == &kShTheme[SHT_STOCK] && ShtGet(SHT_N) == &kShTheme[SHT_STOCK] && ShtGet(99) == &kShTheme[SHT_STOCK], "bad looks -> stock");
}

static void TestIr(void)
{
    int layer;
    for (layer = 0; layer < 2; ++layer) {
        float s0 = 30.0f, a0 = 0.4f, s1 = 30.0f, a1 = 0.4f;
        ShtPoint(SHT_STOCK, 0, layer, &s0, &a0);
        ShtPoint(SHT_IR, 0, layer, &s1, &a1);
        CHECK(s1 >= 1.3f * s0, "IR layer %d bigger: %g vs %g", layer, s1, s0);
        CHECK(a1 >= 1.4f * a0 && a1 <= 1.0f, "IR layer %d brighter: %g vs %g", layer, a1, a0);
        s1 = 30.0f, a1 = 0.4f;
        CHECK(!ShtPoint(SHT_IR, 1, layer, &s1, &a1), "IR: no ink");
    }
    {
        const unsigned c = ShtColour(SHT_IR, 0, 1.0f), st = ShtColour(SHT_STOCK, 0, 1.0f);
        CHECK(c == 0xFFFFFFFFu, "IR glint pure white at full: %08X", c);
        CHECK(Luma(ShtColour(SHT_IR, 0, 0.5f)) > Luma(ShtColour(SHT_STOCK, 0, 0.5f)) && (st & 0xFF) < (c & 0xFF), "IR whiter than stock");
    }
}

static void TestSketch(void)
{
    float ss = 30.0f, sa = 0.8f, is = 30.0f, ia = 0.8f, gs = 30.0f, ga = 0.8f, cs = 30.0f, ca = 0.8f;
    unsigned ink;
    CHECK(ShtPoint(SHT_SKETCH, 1, 1, &is, &ia), "Sketch: the star has ink");
    CHECK(ShtPoint(SHT_SKETCH, 0, 1, &cs, &ca), "Sketch: the star has a core");
    ShtPoint(SHT_STOCK, 0, 1, &ss, &sa);
    CHECK(is >= ss && cs <= 0.5f * is, "Sketch: the ink star (%g) is the star's size or more, the core (%g) at most half of it", is, cs);
    CHECK(ShtPoint(SHT_SKETCH, 1, 0, &gs, &ga) && ga <= 0.3f, "Sketch: the glow is a light ink wash (%g)", ga);
    ink = ShtColour(SHT_SKETCH, 1, 0.5f);
    CHECK((ink >> 24) == 128u, "Sketch ink: alpha in the alpha byte (%08X)", ink);
    CHECK(Luma(ink & 0xFFFFFFu) < 0.15f && ((ink >> 16) & 0xFF) > ((ink >> 8) & 0xFF) && ((ink >> 8) & 0xFF) > (ink & 0xFF),
          "Sketch ink: dark sepia (%06X)", ink & 0xFFFFFFu);
    CHECK(ShtColour(SHT_SKETCH, 0, 1.0f) == 0xFFFFFFFFu, "Sketch core white");
    CHECK(ShtColour(SHT_SKETCH, 1, 0.0f) >> 24 == 0u, "Sketch ink at alpha 0 is see-through");
}

static void TestSafety(void)
{
    const float nan = sqrtf(-1.0f);
    int look, pass, layer;
    for (look = -1; look <= SHT_N; ++look)
        for (pass = 0; pass < 2; ++pass)
            for (layer = 0; layer < 3; ++layer) {
                float s = nan, a = 0.5f;
                const int d = ShtPoint(look, pass, layer, &s, &a);
                CHECK(!d && s == 0.0f, "look %d pass %d layer %d: NaN size draws nothing", look, pass, layer);
                s = 20.0f, a = nan;
                CHECK(!ShtPoint(look, pass, layer, &s, &a) && a == 0.0f, "NaN alpha -> 0");
                s = -5.0f, a = 0.5f;
                CHECK(!ShtPoint(look, pass, layer, &s, &a), "negative size draws nothing");
                CHECK((ShtColour(look, pass, nan) & 0xFFFFFFu) == (pass ? (ShtGet(look)->inkRgb & 0xFFFFFFu) : 0u), "NaN colour safe");
                s = 1e30f, a = 1e30f;
                ShtPoint(look, pass, layer, &s, &a);
                CHECK(a <= 1.0f && s == s, "huge input clamps");
            }
    CHECK(!ShtPoint(SHT_IR, 0, 0, NULL, NULL), "NULL safe");
}

int main(void)
{
    TestStock();
    TestIr();
    TestSketch();
    TestSafety();
    printf("shtheme_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
