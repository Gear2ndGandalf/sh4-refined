// fog_sim_test.c - v3.80 E4: the distance fog's pure plan (src\fog_sim.h). Build and run: test\build_fog_test.cmd
#include <stdio.h>
#include <string.h>
#include "../src/fog_sim.h"

static int g_n, g_fail;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static float Absf(float x) { return x < 0.0f ? -x : x; }

static void TestRamp(void)
{
    int lv, d, n, i;
    for (lv = FOG_LOW; lv < FOG_N; ++lv)
        for (d = 0; d < FOGD_N; ++d)
            for (n = 2; n <= FOG_SLICES_MAX; ++n) {
                FogPlanT p;
                float prevW = 0.0f, prevA = 0.0f, prevAt = 0.0f, w;
                CHECK(FogMakePlan(lv, d, 0.0f, 1.0f, n, &p) && p.n == n, "plan lv %d d %d n %d", lv, d, n);
                for (i = 0; i < p.n; ++i) {
                    CHECK(p.w[i] > prevW, "depth rises: lv %d d %d n %d slice %d", lv, d, n, i);
                    CHECK(p.a[i] >= prevA, "alpha rises: lv %d d %d n %d slice %d", lv, d, n, i);
                    CHECK(p.b[i] >= 0.0f && p.b[i] <= 1.0f, "layer alpha in range");
                    prevW = p.w[i], prevA = p.a[i];
                }
                CHECK(Absf(p.a[p.n - 1] - kFogMaxA[lv]) < 1e-5f, "top = the level's max: lv %d %.4f", lv, p.a[p.n - 1]);
                // the stack of quads gives the planned alpha (8-bit rounding: within 2 %)
                for (i = 0; i < p.n; ++i) {
                    const float at = FogAlphaAt(&p, p.w[i] * 1.001f);
                    CHECK(Absf(at - p.a[i]) < 0.02f, "stack = plan: lv %d d %d n %d slice %d: %.4f vs %.4f", lv, d, n, i, at, p.a[i]);
                }
                for (w = 1.0f; w < 40000.0f; w *= 1.07f) {  // monotone over a depth sweep; nothing before the start
                    const float at = FogAlphaAt(&p, w);
                    CHECK(at + 1e-6f >= prevAt, "monotone at w %.0f", w);
                    if (w <= p.start) CHECK(at == 0.0f, "clear before the start (w %.0f, start %.0f)", w, p.start);
                    CHECK(at <= kFogMaxA[lv] + 0.02f, "never above the max");
                    prevAt = at;
                }
            }
}
static void TestLevels(void)
{
    int d, lv;
    FogPlanT p;
    CHECK(!FogMakePlan(FOG_OFF, FOGD_MEDIUM, 0.0f, 1.0f, FOG_SLICES, &p) && p.n == 0, "Off draws nothing");
    CHECK(!FogMakePlan(FOG_HIGH, FOGD_MEDIUM, 0.0f, 0.0f, FOG_SLICES, &p) && p.n == 0, "k 0 draws nothing");
    CHECK(!FogMakePlan(FOG_N, FOGD_MEDIUM, 0.0f, 1.0f, FOG_SLICES, &p), "a bad level draws nothing");
    CHECK(kFogMaxA[FOG_LOW] == 0.25f && kFogMaxA[FOG_MEDIUM] == 0.5f && kFogMaxA[FOG_HIGH] == 0.75f && kFogMaxA[FOG_ULTRA] == 0.9f,
          "25 / 50 / 75 / 90 %%");
    for (d = 0; d < FOGD_N; ++d) {
        float prev = 0.0f;
        for (lv = FOG_LOW; lv < FOG_N; ++lv) {  // at a far wall each level hides more than the one below
            FogMakePlan(lv, d, 0.0f, 1.0f, FOG_SLICES, &p);
            CHECK(FogAlphaAt(&p, 30000.0f) > prev + 0.1f, "level %d hides more than %d (d %d)", lv, lv - 1, d);
            prev = FogAlphaAt(&p, 30000.0f);
        }
    }
    {   // Ultra begins nearer (x 0.74)
        FogPlanT h, u;
        FogMakePlan(FOG_HIGH, FOGD_MEDIUM, 0.0f, 1.0f, FOG_SLICES, &h);
        FogMakePlan(FOG_ULTRA, FOGD_MEDIUM, 0.0f, 1.0f, FOG_SLICES, &u);
        CHECK(Absf(u.start - h.start * FOG_ULTRA_K) < 0.01f, "Ultra start x 0.74");
    }
    {   // k scales the whole ramp
        FogPlanT a, b;
        FogMakePlan(FOG_HIGH, FOGD_MEDIUM, 0.0f, 1.0f, FOG_SLICES, &a);
        FogMakePlan(FOG_HIGH, FOGD_MEDIUM, 0.0f, 0.5f, FOG_SLICES, &b);
        CHECK(Absf(b.a[FOG_SLICES - 1] - 0.5f * a.a[FOG_SLICES - 1]) < 1e-5f, "k 0.5 halves the top");
        CHECK(FogMakePlan(FOG_HIGH, FOGD_MEDIUM, 0.0f, 7.0f, FOG_SLICES, &b) && Absf(b.a[FOG_SLICES - 1] - 0.75f) < 1e-5f, "k clamps at 1");
    }
}
static void TestDensity(void)
{
    int lv;
    for (lv = FOG_LOW; lv < FOG_N; ++lv) {
        FogPlanT l, m, h;
        FogMakePlan(lv, FOGD_LOW, 0.0f, 1.0f, FOG_SLICES, &l);
        FogMakePlan(lv, FOGD_MEDIUM, 0.0f, 1.0f, FOG_SLICES, &m);
        FogMakePlan(lv, FOGD_HIGH, 0.0f, 1.0f, FOG_SLICES, &h);
        CHECK(l.start > m.start && m.start > h.start, "density start order: Low far, High near (lv %d)", lv);
        CHECK(FogAlphaAt(&h, 2000.0f) > FogAlphaAt(&m, 2000.0f) && FogAlphaAt(&m, 2000.0f) > FogAlphaAt(&l, 2000.0f),
              "at 2000 High is thicker than Medium, Medium than Low (lv %d)", lv);
        CHECK(l.w[FOG_SLICES - 1] > m.w[FOG_SLICES - 1] && m.w[FOG_SLICES - 1] > h.w[FOG_SLICES - 1], "full depth order (lv %d)", lv);
    }
    CHECK(FogStartW(FOG_HIGH, 99, 0.0f) == kFogStart[FOGD_DEF], "a bad density reads as Medium");
}
static void TestPlayerGuard(void)
{
    int lv, d;
    const float pws[] = { 0.0f, 100.0f, 400.0f, 900.0f, 1500.0f, 3000.0f, 9000.0f };
    unsigned k;
    for (lv = FOG_LOW; lv < FOG_N; ++lv)
        for (d = 0; d < FOGD_N; ++d)
            for (k = 0; k < sizeof pws / sizeof pws[0]; ++k) {
                FogPlanT p;
                FogMakePlan(lv, d, pws[k], 1.0f, FOG_SLICES, &p);
                CHECK(p.start >= pws[k] * FOG_PLAYER_K - 0.01f, "the fog begins beyond her x 1.1 (pw %.0f)", pws[k]);
                CHECK(FogAlphaAt(&p, pws[k]) == 0.0f, "she is never fogged (pw %.0f lv %d d %d)", pws[k], lv, d);
                CHECK(FogAlphaAt(&p, pws[k] * 1.09f) == 0.0f, "nor just behind her");
            }
    {
        FogPlanT p;
        volatile float zero = 0.0f;
        const float nan = zero / zero;  // (NaN: no guard, the density's start)
        FogMakePlan(FOG_HIGH, FOGD_MEDIUM, nan, 1.0f, FOG_SLICES, &p);
        CHECK(p.start == kFogStart[FOGD_MEDIUM], "NaN player depth: the plain start");
    }
}
static void TestColour(void)
{
    unsigned st;
    float k;
    int c, s;
    CHECK(FogWorldRgb(2) == 0x5A4A38u, "Subway brown");
    CHECK(FogWorldRgb(3) == 0x8A9686u && FogWorldRgb(4) == 0x6E7A70u, "Forest / Water Prison grey-green");
    CHECK(FogWorldRgb(5) == 0x6A7484u, "Building blue-grey");
    CHECK(FogWorldRgb(6) == 0x7A7A7Au && FogWorldRgb(7) == 0x8E8A6Au, "Apartment grey, Hospital yellow-grey");
    CHECK(FogWorldRgb(0x55) == 0x787878u, "an unknown stage: grey");
    for (st = 2; st <= 7; ++st) {  // each world's tint differs from the others
        unsigned o;
        for (o = st + 1; o <= 7; ++o) CHECK(FogWorldRgb(st) != FogWorldRgb(o), "world %u vs %u tints differ", st, o);
    }
    CHECK(FogColour(FOGC_WORLD, 3, FOGX_NONE, &k) == FogWorldRgb(3) && k == 1.0f, "World = the stage's tint");
    for (c = FOGC_GREY; c < FOGC_N; ++c) CHECK(FogColour(c, 3, FOGX_NONE, &k) == kFogColRgb[c] && k == 1.0f, "fixed colour %d", c);
    CHECK(FogColour(-5, 4, FOGX_NONE, &k) == FogWorldRgb(4), "a bad colour reads as World");
    // the special filters (D10): their own colour and factor whatever the user's colour
    for (c = 0; c < FOGC_N; ++c) {
        CHECK(FogColour(c, 3, FOGX_NV, &k) == 0x808080u && Absf(k - 0.6f) < 1e-6f, "Night Vision: grey x 0.6");
        CHECK(FogColour(c, 3, FOGX_THERMAL, &k) == 0x10141Cu && Absf(k - 0.5f) < 1e-6f, "Thermal: cold near-black x 0.5");
        CHECK(FogColour(c, 3, FOGX_SPIRIT, &k) == 0xD0D8E0u && k == 0.0f, "Spirit: no fog (E4b: factor 0)");
    }
    for (s = 1; s < FOGX_N; ++s) CHECK(kFogSpecK[s] < 1.0f, "every special look is lighter than the plain fog");
    for (c = 0; c < FOGC_N; ++c) CHECK(FogParseWord(kFogColName[c], kFogColName, FOGC_N) == c, "colour word %d", c);
    CHECK(FogParseWord("grey", kFogColName, FOGC_N) == FOGC_GREY && FogParseWord("Gray", kFogColName, FOGC_N) == -1, "words");
    CHECK(FogParseWord("ULTRA", kFogName, FOG_N) == FOG_ULTRA && FogParseWord("", kFogName, FOG_N) == -1 && FogParseWord(NULL, kFogName, FOG_N) == -1, "parse");
}
static void TestGate(void)
{
    CHECK(FogGate(FOG_OFF, 1, 0, 1, 0, 1, 0, 0) == FOGG_OFF, "Off");
    CHECK(FogGate(FOG_LOW, 1, 0, 1, 0, 1, 0, 0) == FOGG_ON, "on in play");
    CHECK(FogGate(FOG_LOW, 0, 0, 1, 0, 1, 0, 0) == FOGG_NOTPLAY, "not in play");
    CHECK(FogGate(FOG_LOW, 1, 1, 1, 0, 1, 0, 0) == FOGG_PHASE && FogGate(FOG_LOW, 1, 2, 1, 0, 1, 0, 0) == FOGG_PHASE, "cut-scene / pause");
    CHECK(FogGate(FOG_LOW, 1, 0, 0, 0, 1, 0, 0) == FOGG_VIEW, "a look-out");
    CHECK(FogGate(FOG_LOW, 1, 0, 1, 1, 1, 0, 0) == FOGG_R302, "Room 302 (D12)");
    CHECK(FogGate(FOG_LOW, 1, 1, 1, 1, 1, 0, 0) == FOGG_R302, "Room 302 in a cut-scene too (play only)");
    CHECK(FogGate(FOG_LOW, 1, 0, 1, 0, 0, 0, 0) == FOGG_PROBEWAIT, "probe pending");
    CHECK(FogGate(FOG_LOW, 1, 0, 1, 0, 2, 0, 0) == FOGG_ROOMOFF, "probe off: flat / player-only depth");
    CHECK(FogGate(FOG_LOW, 1, 0, 1, 0, 1, 1, 0) == FOGG_SHED, "GPU ladder");
    CHECK(FogGate(FOG_LOW, 1, 0, 1, 0, 1, 0, 1) == FOGG_FAILED, "failed");
    {   // v3.80 E4b: Spirit Vision: no fog (hard: dropped at once), every other reason kept
        int g;
        FogPlanT p;
        float k;
        unsigned rgb = FogColour(FOGC_GREY, 3, FOGX_SPIRIT, &k);
        for (g = 0; g < FOGG_N; ++g) {
            const int s = FogGateSpirit(g, 1);
            if (g == FOGG_ON || g == FOGG_PROBEWAIT || g == FOGG_PHASE) CHECK(s == FOGG_SPIRIT, "Spirit replaces %d", g);
            else CHECK(s == g, "Spirit keeps the hard reason %d", g);
            CHECK(FogGateSpirit(g, 0) == g, "no Spirit: unchanged %d", g);
        }
        CHECK(FogEase(1.0f, FOGG_SPIRIT, 0.01f) == 0.0f, "Spirit drops the fog at once");
        CHECK(!FogMakePlan(FOG_ULTRA, FOGD_HIGH, 0.0f, 1.0f * k, FOG_SLICES, &p), "Spirit's factor draws nothing (rgb %06X)", rgb);
        CHECK(kFogWhy[FOGG_SPIRIT] != NULL && kFogWhy[FOGG_N - 1] != NULL, "a reason word for Spirit");
    }
}
static void TestEase(void)
{
    float k = 0.0f;
    int i;
    for (i = 0; i < 15; ++i) k = FogEase(k, FOGG_ON, 1.0f / 30.0f);  // 0.5 s at 30 fps
    CHECK(Absf(k - 1.0f) < 1e-4f, "eased in over 0.5 s (%.4f)", k);
    k = FogEase(0.0f, FOGG_ON, 1.0f / 30.0f);
    CHECK(k > 0.0f && k < 0.1f, "no pop: the first frame small (%.4f)", k);
    k = 1.0f;
    for (i = 0; i < 7; ++i) k = FogEase(k, FOGG_PHASE, 1.0f / 30.0f);
    CHECK(k > 0.4f && k < 0.6f, "half way out after 0.23 s (%.3f)", k);
    for (i = 0; i < 20; ++i) k = FogEase(k, FOGG_PHASE, 1.0f / 30.0f);
    CHECK(k == 0.0f, "out after 0.5 s");
    CHECK(FogEase(1.0f, FOGG_ROOMOFF, 0.01f) == 0.0f && FogEase(1.0f, FOGG_R302, 0.01f) == 0.0f && FogEase(1.0f, FOGG_OFF, 0.01f) == 0.0f,
          "hard reasons drop at once");
    CHECK(FogEase(0.0f, FOGG_ON, 5.0f) <= 0.2f + 1e-6f, "a long frame jumps 0.1 s at most");
    CHECK(FogEase(0.5f, FOGG_ON, -1.0f) == 0.5f, "a negative dt holds");
}
static void TestDepth(void)
{
    float z;
    // a typical SH4 projection (depth backwards: near 1, far towards 0): P22 + P32 / w
    const float p22 = -0.0005f, p32 = 10.0f;
    CHECK(FogQuadZ(1000.0f, p22, p32, &z) && z > 0.0f && z < 1.0f, "a slice at 1000 is drawable (%.5f)", z);
    CHECK(!FogQuadZ(0.0f, p22, p32, &z), "w 0 is not");
    CHECK(!FogQuadZ(5.0f, p22, p32, &z), "nearer than the near plane is not (z %.3f)", z);
    CHECK(!FogQuadZ(1e9f, p22, p32, &z), "beyond the far plane is not (z %.6f)", z);
    {
        float z1, z2;
        FogQuadZ(800.0f, p22, p32, &z1), FogQuadZ(1600.0f, p22, p32, &z2);
        CHECK(z2 < z1, "farther = smaller z (backwards depth)");
    }
}
// v3.80 E4b: the banding: every step equal in alpha (maxA / n, the least n flat quads can give) and within 1.5 % of full
// brightness at Ultra / Density High where the fog and the wall differ by up to 0.25 (the World tints over SH4's walls)
static void TestBanding(void)
{
    int lv, d, n, i;
    for (lv = FOG_LOW; lv < FOG_N; ++lv)
        for (d = 0; d < FOGD_N; ++d)
            for (n = 4; n <= FOG_SLICES_MAX; ++n) {
                FogPlanT p;
                float keep = 1.0f, prev = 0.0f, lo = 1.0f, hi = 0.0f;
                FogMakePlan(lv, d, 0.0f, 1.0f, n, &p);
                for (i = 0; i < p.n; ++i) {
                    float a, st;
                    keep *= 1.0f - (float)p.b8[i] / 255.0f;
                    a = 1.0f - keep, st = a - prev, prev = a;
                    lo = st < lo ? st : lo, hi = st > hi ? st : hi;
                }
                CHECK(FogStepMax(&p) <= kFogMaxA[lv] / (float)n + 0.004f, "the largest step = maxA / n: lv %d d %d n %d: %.4f", lv, d, n,
                      FogStepMax(&p));
                CHECK(hi - lo < 0.006f, "the steps are even: lv %d d %d n %d: %.4f .. %.4f", lv, d, n, lo, hi);
                for (i = 1; i < p.n; ++i)  // the slices follow the same smooth ramp: inside [start, start x span]
                    CHECK(p.w[i] > p.start && p.w[i] < p.start * kFogSpan[d], "slice %d inside the ramp's depths", i);
            }
    {
        FogPlanT p;
        unsigned st;
        FogMakePlan(FOG_ULTRA, FOGD_HIGH, 0.0f, 1.0f, FOG_SLICES, &p);
        CHECK(FogStepMax(&p) < 0.0605f, "Ultra / High: the largest alpha step %.4f (E4's smoothstep spacing: 0.084)", FogStepMax(&p));
        for (st = 2; st <= 7; ++st) {  // each World tint over a wall 0.25 darker or lighter than it: at most 1.5 % a step
            const unsigned rgb = FogWorldRgb(st);
            const float l = FogLuma(rgb);
            CHECK(FogStepLuma(&p, rgb, l - 0.25f) <= 0.015f && FogStepLuma(&p, rgb, l + 0.25f) <= 0.015f,
                  "world %u: a step %.4f of full brightness", st, FogStepLuma(&p, rgb, l - 0.25f));
        }
        // the floor (stated plainly): a black wall under Ultra grey fog steps by maxA / 16 x the fog's brightness
        CHECK(FogStepLuma(&p, 0x787878u, 0.0f) < 0.028f, "black wall, grey fog: %.4f (16 flat quads cannot do less)",
              FogStepLuma(&p, 0x787878u, 0.0f));
    }
}
// v3.80 E4b: Fog Scatter's pure plan
static void TestScatter(void)
{
    int lv, d, sc, sp, i;
    FogPlanT p;
    FogScatT s, lo, hi;
    CHECK(FogScatFactor(FOGS_OFF, FOGX_NONE) == 0.0f && FogScatFactor(-1, 0) == 0.0f && FogScatFactor(FOGS_N, 0) == 0.0f, "Off");
    CHECK(Absf(FogScatFactor(FOGS_LOW, FOGX_NONE) - 0.5f * FogScatFactor(FOGS_HIGH, FOGX_NONE)) < 1e-6f, "Low = half of High");
    CHECK(Absf(FogScatFactor(FOGS_HIGH, FOGX_NONE) - FOG_SCAT_TOP) < 1e-6f, "High = the top");
    CHECK(Absf(FogScatFactor(FOGS_HIGH, FOGX_NV) - 0.5f * FOG_SCAT_TOP) < 1e-6f, "Night Vision / Mono x 0.5");
    CHECK(FogScatFactor(FOGS_HIGH, FOGX_THERMAL) == 0.0f && FogScatFactor(FOGS_LOW, FOGX_THERMAL) == 0.0f, "Thermal: none");
    CHECK(FogScatFactor(FOGS_HIGH, FOGX_SPIRIT) == 0.0f, "Spirit: none (no fog either)");
    CHECK(FogScatFactor(FOGS_HIGH, 77) == FOG_SCAT_TOP, "a bad filter reads as none");
    FogMakePlan(FOG_HIGH, FOGD_MEDIUM, 0.0f, 1.0f, FOG_SLICES, &p);
    CHECK(!FogScatPlan(&p, FOGS_OFF, FOGX_NONE, &s) && s.n == 0, "Off: nothing drawn");
    CHECK(!FogScatPlan(&p, FOGS_HIGH, FOGX_THERMAL, &s) && s.n == 0, "Thermal: nothing drawn");
    {
        FogPlanT none;
        FogMakePlan(FOG_OFF, FOGD_MEDIUM, 0.0f, 1.0f, FOG_SLICES, &none);
        CHECK(!FogScatPlan(&none, FOGS_HIGH, FOGX_NONE, &s), "no fog: no scatter");
    }
    for (lv = FOG_LOW; lv < FOG_N; ++lv)
        for (d = 0; d < FOGD_N; ++d)
            for (sp = 0; sp < FOGX_N; ++sp) {
                float k = 1.0f;
                FogColour(FOGC_WORLD, 3, sp, &k);
                if (!FogMakePlan(lv, d, 520.0f, k, FOG_SLICES, &p)) continue;
                for (sc = FOGS_LOW; sc < FOGS_N; ++sc) {
                    float prev = 0.0f, w;
                    const int on = FogScatPlan(&p, sc, sp, &s);
                    CHECK(on == (FogScatFactor(sc, sp) > 0.0f), "drawn iff its factor: lv %d d %d sp %d sc %d", lv, d, sp, sc);
                    if (!on) continue;
                    CHECK(Absf(s.top - FogScatFactor(sc, sp) * p.a[p.n - 1]) < 1e-5f, "the top follows the fog's top");
                    CHECK(Absf(FogScatAt(&p, &s, 1e9f) - s.top) < 0.012f, "as drawn = planned (%.4f vs %.4f)", FogScatAt(&p, &s, 1e9f), s.top);
                    CHECK(FogScatAt(&p, &s, 520.0f) == 0.0f && FogScatAt(&p, &s, p.start) == 0.0f, "near things (her) get none");
                    for (w = 100.0f; w < 40000.0f; w *= 1.07f) {
                        const float g = FogScatAt(&p, &s, w);
                        CHECK(g + 1e-6f >= prev, "the glow rises with depth (w %.0f)", w);
                        CHECK(g <= FogScatFactor(sc, sp) * FogAlphaAt(&p, w) + 0.015f, "the glow follows the local fog (w %.0f)", w);
                        prev = g;
                    }
                    for (i = 0; i < s.n; ++i) CHECK(s.g[i] >= 0.0f, "layer weights never negative");
                }
            }
    FogMakePlan(FOG_ULTRA, FOGD_HIGH, 0.0f, 1.0f, FOG_SLICES, &p);
    FogScatPlan(&p, FOGS_LOW, FOGX_NONE, &lo), FogScatPlan(&p, FOGS_HIGH, FOGX_NONE, &hi);
    CHECK(Absf(FogScatAt(&p, &lo, 1e9f) - 0.5f * FogScatAt(&p, &hi, 1e9f)) < 0.01f, "as drawn: Low about half of High (%.4f / %.4f)",
          FogScatAt(&p, &lo, 1e9f), FogScatAt(&p, &hi, 1e9f));
    CHECK(Absf(hi.top - 0.54f) < 1e-4f, "Ultra High: 0.54 x blur^2 at full fog");
}
int main(void)
{
    TestRamp();
    TestLevels();
    TestDensity();
    TestPlayerGuard();
    TestColour();
    TestGate();
    TestEase();
    TestDepth();
    TestBanding();
    TestScatter();
    printf("fog_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
