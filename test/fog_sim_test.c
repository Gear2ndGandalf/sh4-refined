// fog_sim_test.c - v3.80 E4: the distance fog's pure plan (src\fog_sim.h). Build and run: test\build_fog_test.cmd
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../src/fog_sim.h"
#include "../src/fogsprite_sim.h"  // (fix round 1 R4: the sprite factors on every early return of the fog frame)
#define DOF_HF_M1_TEST 0x1u  // dof_sim.h DOF_HF_M1 (not included here)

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
            CHECK(FogAlphaAt(&p, 30000.0f) > prev + (lv == FOG_THICK ? 0.04f : 0.1f), "level %d hides more than %d (d %d)", lv, lv - 1, d);
            prev = FogAlphaAt(&p, 30000.0f);
        }
    }
    {   // Ultra begins nearer (x 0.74)
        FogPlanT h, u;
        FogMakePlan(FOG_HIGH, FOGD_MEDIUM, 0.0f, 1.0f, FOG_SLICES, &h);
        FogMakePlan(FOG_ULTRA, FOGD_MEDIUM, 0.0f, 1.0f, FOG_SLICES, &u);
        CHECK(Absf(u.start - h.start * FOG_ULTRA_K) < 0.01f, "Ultra start x 0.74");
        FogMakePlan(FOG_THICK, FOGD_MEDIUM, 0.0f, 1.0f, FOG_SLICES, &u);  // v3.81 F1
        CHECK(Absf(u.start - h.start * 0.6f) < 0.01f && kFogMaxA[FOG_THICK] == 0.96f, "Thick: start x 0.6, max 96 %%");
        CHECK(Absf(u.a[FOG_SLICES - 1] - 0.96f) < 1e-5f, "Thick's top 0.96");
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
        {   // (v3.81 F1: Thick begins at x 0.6, so High and Medium are both at the top by 2000: compared at 1200)
            const float at = lv == FOG_THICK ? 1200.0f : 2000.0f;
            CHECK(FogAlphaAt(&h, at) > FogAlphaAt(&m, at) && FogAlphaAt(&m, at) > FogAlphaAt(&l, at),
                  "at %.0f High is thicker than Medium, Medium than Low (lv %d)", at, lv);
        }
        CHECK(l.w[FOG_SLICES - 1] > m.w[FOG_SLICES - 1] && m.w[FOG_SLICES - 1] > h.w[FOG_SLICES - 1], "full depth order (lv %d)", lv);
    }
    CHECK(FogStartW(FOG_HIGH, 99, 0.0f) == kFogStart[FOGD_DEF], "a bad density reads as Medium");
    // v3.81 F1: Very High and Closest begin nearer still (her depth known: 100, the guard at 110)
    for (lv = FOG_LOW; lv < FOG_N; ++lv) {
        FogPlanT h, v, c;
        FogMakePlan(lv, FOGD_HIGH, 100.0f, 1.0f, FOG_SLICES, &h);
        FogMakePlan(lv, FOGD_VHIGH, 100.0f, 1.0f, FOG_SLICES, &v);
        FogMakePlan(lv, FOGD_CLOSEST, 100.0f, 1.0f, FOG_SLICES, &c);
        CHECK(h.start > v.start && v.start > c.start, "start order High > Very High > Closest (lv %d: %.0f %.0f %.0f)", lv, h.start,
              v.start, c.start);
        CHECK(FogAlphaAt(&v, 1000.0f) > FogAlphaAt(&h, 1000.0f) && FogAlphaAt(&c, 500.0f) > FogAlphaAt(&v, 500.0f),
              "nearer densities are thicker close by (lv %d)", lv);
        CHECK(h.w[FOG_SLICES - 1] > v.w[FOG_SLICES - 1] && v.w[FOG_SLICES - 1] > c.w[FOG_SLICES - 1], "full depth order (lv %d)", lv);
    }
    CHECK(kFogStart[FOGD_VHIGH] == 240.0f && kFogSpan[FOGD_VHIGH] == 5.5f && kFogStart[FOGD_CLOSEST] == 140.0f &&
          kFogSpan[FOGD_CLOSEST] == 6.0f, "Very High 240 x 5.5, Closest 140 x 6");
    // with no player depth the fog never begins nearer than FOG_START_NOPLAYER (every v3.80 start was above it: unchanged)
    for (lv = FOG_LOW; lv < FOG_N; ++lv) {
        int d;
        for (d = 0; d < FOGD_N; ++d) {
            const float s = FogStartW(lv, d, 0.0f);
            CHECK(s >= FOG_START_NOPLAYER, "no player: start %.0f >= the floor (lv %d d %d)", s, lv, d);
            if (lv <= FOG_ULTRA && d <= FOGD_HIGH)
                CHECK(s == kFogStart[d] * (lv == FOG_ULTRA ? FOG_ULTRA_K : 1.0f), "v3.80 words keep their start (lv %d d %d)", lv, d);
        }
    }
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
    // v3.81 F1: the new words, appended (the old words keep their numbers: an existing ini value keeps its meaning)
    CHECK(FogParseWord("Off", kFogName, FOG_N) == 0 && FogParseWord("Low", kFogName, FOG_N) == 1 && FogParseWord("Medium", kFogName, FOG_N) == 2 &&
          FogParseWord("High", kFogName, FOG_N) == 3 && FogParseWord("Ultra", kFogName, FOG_N) == 4 && FogParseWord("thick", kFogName, FOG_N) == 5 &&
          FOG_N == 6, "Fog words: Off .. Ultra 0 .. 4, Thick 5 (appended)");
    CHECK(FogParseWord("Low", kFogDenName, FOGD_N) == 0 && FogParseWord("Medium", kFogDenName, FOGD_N) == 1 &&
          FogParseWord("High", kFogDenName, FOGD_N) == 2 && FogParseWord("Very High", kFogDenName, FOGD_N) == FOGD_VHIGH && FOGD_VHIGH == 3 &&
          FogParseWord("CLOSEST", kFogDenName, FOGD_N) == FOGD_CLOSEST && FOGD_CLOSEST == 4 && FOGD_N == 5 && FOGD_DEF == FOGD_MEDIUM,
          "FogDensity words: Low .. High 0 .. 2, Very High 3, Closest 4; default Medium");
    CHECK(FogParseWord("VeryHigh", kFogDenName, FOGD_N) == -1, "the word has its space");
    for (c = 0; c < FOGC_N; ++c)  // v3.81 F1: Infrared Vision: dark grey x 0.5 whatever the user's colour
        CHECK(FogColour(c, 3, FOGX_IR, &k) == 0x2A2A2Au && Absf(k - 0.5f) < 1e-6f, "Infrared Vision: dark grey x 0.5");
    CHECK(FogLuma(kFogSpecRgb[FOGX_IR]) < 0.2f, "IR fog is dark");
}
// v3.81 F1: Infrared Vision's lamp (a black falloff beyond 300) and the gate's level under it
static void TestIrLamp(void)
{
    const float pws[] = { 0.0f, 150.0f, 400.0f, 900.0f };
    unsigned i;
    FogPlanT p;
    CHECK(FogScatFactor(FOGS_HIGH, FOGX_IR) == 0.0f && FogScatFactor(FOGS_LOW, FOGX_IR) == 0.0f, "IR: no Scatter");
    CHECK(!FogIrLampPlan(0.0f, 0.0f, FOG_SLICES, &p) && p.n == 0, "k 0: no lamp");
    for (i = 0; i < sizeof pws / sizeof pws[0]; ++i) {
        float w, prev = 0.0f;
        CHECK(FogIrLampPlan(pws[i], 1.0f, FOG_SLICES, &p) && p.n == FOG_SLICES, "a lamp plan (pw %.0f)", pws[i]);
        CHECK(p.start >= FOG_IR_START && p.start >= pws[i] * FOG_PLAYER_K - 0.01f, "it begins at 300 or beyond her (%.0f)", p.start);
        CHECK(FogAlphaAt(&p, pws[i]) == 0.0f && FogAlphaAt(&p, 299.0f) == 0.0f, "she and everything nearer than 300 stay lit");
        CHECK(Absf(FogAlphaAt(&p, p.start * FOG_IR_SPAN * 1.01f) - FOG_IR_MAXA) < 0.02f, "black %.2f beyond the short span",
              FogAlphaAt(&p, p.start * FOG_IR_SPAN * 1.01f));
        for (w = 100.0f; w < 40000.0f; w *= 1.07f) {
            const float a = FogAlphaAt(&p, w);
            CHECK(a + 1e-6f >= prev && a <= FOG_IR_MAXA + 0.02f, "monotone, never above the top (w %.0f)", w);
            prev = a;
        }
    }
    CHECK(FogIrLampPlan(0.0f, 0.5f, FOG_SLICES_HALF, &p) && p.n == FOG_SLICES_HALF && Absf(p.a[p.n - 1] - 0.5f * FOG_IR_MAXA) < 1e-5f,
          "eased: the top scales with k; the GPU ladder's half slices");
    CHECK(FOG_IR_SPAN < kFogSpan[FOGD_LOW], "a short span (shorter than any density's)");
    CHECK(FogGateLevel(FOG_OFF, FOGX_IR) == FOG_LOW && FogGateLevel(FOG_OFF, FOGX_NV) == FOG_OFF && FogGateLevel(FOG_OFF, FOGX_NONE) == FOG_OFF,
          "Fog Off: only Infrared Vision's lamp asks the gate");
    CHECK(FogGateLevel(FOG_HIGH, FOGX_IR) == FOG_HIGH && FogGateLevel(FOG_THICK, FOGX_NONE) == FOG_THICK && FogGateLevel(77, FOGX_NONE) == FOG_OFF,
          "a set level is kept; a bad one is Off");
    CHECK(FogGate(FogGateLevel(FOG_OFF, FOGX_IR), 1, 0, 1, 0, 1, 0, 0) == FOGG_ON && FogGate(FogGateLevel(FOG_OFF, FOGX_IR), 1, 0, 1, 1, 1, 0, 0) == FOGG_R302,
          "the lamp keeps every gate reason (Room 302's first-person view: none)");
    CHECK(FogGateDraws(FOGG_ON) && FogGateDraws(FOGG_PHASE) && !FogGateDraws(FOGG_PROBEWAIT) && !FogGateDraws(FOGG_OFF) &&
          !FogGateDraws(FOGG_SPIRIT) && !FogGateDraws(FOGG_ROOMOFF), "the fill is wanted while the slices draw or ease out");
    {   // the new words with her near: she is never fogged (FOG_PLAYER_K), Thick + Closest included
        FogPlanT t;
        CHECK(FogMakePlan(FOG_THICK, FOGD_CLOSEST, 400.0f, 1.0f, FOG_SLICES, &t) && FogAlphaAt(&t, 400.0f * 1.09f) == 0.0f &&
              t.start >= 440.0f - 0.01f, "Thick + Closest: she stays unfogged (start %.0f)", t.start);
        CHECK(FogAlphaAt(&t, 1e5f) <= 0.96f + 0.01f, "Thick's alpha never above 0.96");
    }
}
static void TestGate(void)
{
    CHECK(FogGate(FOG_OFF, 1, 0, 1, 0, 1, 0, 0) == FOGG_OFF, "Off");
    CHECK(FogGate(FOG_LOW, 1, 0, 1, 0, 1, 0, 0) == FOGG_ON, "on in play");
    CHECK(FogGate(FOG_LOW, 0, 0, 1, 0, 1, 0, 0) == FOGG_NOTPLAY, "not in play");
    CHECK(FogGate(FOG_LOW, 1, 1, 1, 0, 1, 0, 0) == FOGG_PHASE && FogGate(FOG_LOW, 1, 2, 1, 0, 1, 0, 0) == FOGG_PAUSE, "cut-scene / pause (v3.88 G: a gate of its own)");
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
// ---------------------------------------------------------------- v3.88 G: fog at once: the strength over every edge, frame by frame
#define CKX(c, ...) (++g_n, (c) ? (void)0 : (++g_fail, printf("FAIL line %d: ", __LINE__), printf(__VA_ARGS__), (void)printf("\n")))  // (an expression)
// One frame of fog.inc FogFrame's gate part, in its order, on the shipping functions; the cover is the drawn slices' (8 bit)
typedef struct {
    FogGateMem m;
    FogRoomsT rooms;
    FogRoomT *mem;
    unsigned long room;
    int said, elig, lv, den, cplx, cutOn, spirit, gpu;     // the rows and the filter
    int flat;                                                // what this room's probe will say
    int probe;                                               // 0 pending, 1 real, 2 flat
    float k, cutT, dt;
    int gate, drawn, wants, waited;                          // the frame's result
} Fw;
static void FwNew(Fw *f, int fps)
{
    const FogGateMem m0 = FOG_GATE_MEM0;
    memset(f, 0, sizeof *f);
    f->m = m0, f->dt = 1.0f / (float)fps, f->lv = FOG_THICK, f->den = FOGD_CLOSEST, f->cplx = 1, f->room = 0xFFFFFFFFul;
}
static float FwCover(const Fw *f, float w)
{
    static FogCurveT c;
    static FogPlanT p;
    float left = 1.0f;
    int i;
    if (!f->drawn) return 0.0f;
    FogCurveMakeA(f->cplx, f->lv, f->den, 718.0f, 718.0f, 1, 0.26f, f->k * FogCutK(f->cutT), &c);
    FogCurveApplyCap(&c, c.eT);
    FogCurvePlan(&c, 0, &p);
    for (i = 0; i < p.n; ++i)
        if (p.w[i] <= w) left *= 1.0f - (float)p.b8[i] / 255.0f;
    return 1.0f - left;
}
static float FwFrame(Fw *f, unsigned long room, int play, int phase, int roomDrawn)  // the cover at view depth 3000
{
    int gate;
    f->drawn = f->wants = 0;
    if (f->lv == FOG_OFF) {
        f->k = f->cutT = 0.0f, f->gate = FOGG_OFF;
        FogGateNone(&f->m, FOGG_OFF);
        return 0.0f;
    }
    if (play && room != f->room) {
        f->room = room, f->probe = 0, f->elig = 0, f->m.fresh = 1, f->said = 0, f->mem = FogRoomFind(&f->rooms, room);
    }
    if (play && f->probe && !f->said) f->said = 1, f->mem = FogRoomSay(&f->rooms, room, f->probe);
    gate = FogGateSpirit(FogGate(f->lv, play, FogCutPhase(f->cutOn, phase), roomDrawn, 0, f->probe, f->gpu, 0), f->spirit && !f->cplx);
    gate = FogGateGuess(&f->m, gate, !f->gpu && FogRoomGuess(&f->rooms, f->mem), f->k);
    if (gate == FOGG_PROBEWAIT || gate == FOGG_ENTER) ++f->elig;
    f->wants = FogGateWants(gate);
    FogGateStep(&f->m, gate, f->cutOn, phase, f->dt, &f->k, &f->cutT);
    f->gate = gate, f->drawn = FogFrameDraws(f->k, roomDrawn, f->probe, f->gpu, gate);
    if (!f->probe && f->elig >= 10) f->probe = f->flat ? 2 : 1;  // (DOF_PROBE_AFTER; dof.inc DofFrame asks after the fog's frame)
    return FwCover(f, 3000.0f);
}
static float FwPlay(Fw *f, int n)  // n frames of play in room 1
{
    float c = 0.0f;
    while (n-- > 0) c = FwFrame(f, 1, 1, 0, 1);
    return c;
}
static void TestAtOnce(void)
{
    static const int kFps[4] = { 30, 60, 120, 180 };
    static const float kPause[4] = { 0.0f, 0.43f, 0.8f, 60.0f };
    int s, v, i, n, st;
    for (s = 0; s < 4; ++s)
        for (st = 0; st < 2; ++st)
            for (v = FOG_LOW; v < FOG_N; ++v) {
                const int fps = kFps[s];
                Fw f;
                float full, c, prev;
#define FW_SAY "(%d fps, %s, level %d: %.3f, full %.3f)", fps, st ? "Complex" : "Simple", v, c, full
#define FW_NEW() do { FwNew(&f, fps); f.cplx = st, f.lv = v, f.den = v == FOG_THICK ? FOGD_CLOSEST : FOGD_MEDIUM; full = c = FwPlay(&f, 40); } while (0)
                FW_NEW();
                CKX(full > 0.1f && f.k == 1.0f && f.probe == 1 && f.gate == FOGG_ON, "steady play " FW_SAY);
                // the pause: every length (one frame = the floating menu's photo frame), twice
                for (i = 0; i < 8; ++i) {
                    int over = 0, held = 1, want = 1;
                    n = (int)(kPause[i & 3] * (float)fps) + 1;
                    while (n-- > 0) {
                        FwFrame(&f, 1, 1, 2, 1);
                        over += f.drawn, held &= f.k == 1.0f, want &= f.wants;
                    }
                    CKX(!over, "a pause of %.2f s: nothing of the fog over the frozen picture (%d frames)", kPause[i & 3], over);
                    CKX(held && want, "a pause of %.2f s: the strength stands, the walls' depth stays wanted", kPause[i & 3]);
                    c = FwPlay(&f, 1);
                    CKX(c == full, "the first live frame after a pause covers as the last one before " FW_SAY);
                    c = FwPlay(&f, 1 + (i & 1));
                    CKX(c == full, "... and the next ones " FW_SAY);
                }
                // a pause while a Fog row's soft change runs: held in it, full after it
                FW_NEW();
                f.lv = FOG_OFF, FwPlay(&f, 5), f.lv = v;
                c = FwPlay(&f, 1);
                CKX(f.k > 0.0f && f.k <= 1.0f / 30.0f / FOG_EASE_S + 1e-4f, "a Fog row turned on in play: soft (k %.3f)", f.k);
                for (i = 1, prev = f.k; prev < 1.0f && i < 1000; ++i) FwPlay(&f, 1), CKX(f.k > prev, "... it rises"), prev = f.k;
                CKX(Absf((float)i / (float)fps - FOG_EASE_S) < 0.04f, "... in %.2f s", (float)i / (float)fps);
                f.lv = FOG_OFF, FwPlay(&f, 5), f.lv = v, FwPlay(&f, fps / 6);
                prev = f.k, FwFrame(&f, 1, 1, 2, 1), FwFrame(&f, 1, 1, 2, 1);
                CKX(prev > 0.1f && prev < 0.6f && f.k == prev && !f.drawn, "a pause inside it holds (%.3f)", prev);
                c = FwPlay(&f, 1);
                CKX(c == full, "... and the first live frame has the full fog " FW_SAY);
                // the row turned on in the pause's Options
                f.lv = FOG_OFF, FwPlay(&f, 3), FwFrame(&f, 1, 1, 2, 1), f.lv = v, FwFrame(&f, 1, 1, 2, 1);
                CKX(!f.drawn, "turned on in the pause: nothing over the picture");
                c = FwPlay(&f, 1);
                CKX(c == full, "... full in the first live frame " FW_SAY);
                // a cut-scene, In Cutscenes Off: eases out (as before), a pause in it holds, play starts with the full fog
                FW_NEW();
                for (i = 0; i < fps / 5; ++i) FwFrame(&f, 1, 1, 1, 1);
                prev = f.k;
                CKX(f.drawn && prev > 0.4f && prev < 0.75f, "a cut-scene's start eases out (%.3f)", prev);
                for (i = 0; i < fps; ++i) FwFrame(&f, 1, 1, 2, 1), CKX(!f.drawn && f.k == prev, "a pause inside it holds");
                FwFrame(&f, 1, 1, 1, 1);
                CKX(f.k < prev && f.k > prev - 0.08f && f.wants, "... and goes on from there (%.3f)", f.k);
                for (i = 0; i < fps; ++i) FwFrame(&f, 1, 1, 1, 1);
                CKX(!f.drawn && f.k == 0.0f && f.wants, "... out; the walls' depth stays wanted");
                c = FwPlay(&f, 1);
                CKX(c == full && f.m.snap, "the first picture after a cut-scene has the full fog " FW_SAY);
                // In Cutscenes On: the close-up rule blends in, is held in a pause, and is gone in the first picture of play
                FW_NEW();
                f.cutOn = 1;
                for (i = 0; i < fps / 4; ++i) FwFrame(&f, 1, 1, 1, 1);
                prev = f.cutT;
                CKX(prev > 0.2f && prev < 0.6f && f.k == 1.0f && !f.m.snap, "the close-up rule blends in (%.3f)", prev);
                for (i = 0; i < fps; ++i) FwFrame(&f, 1, 1, 2, 1), CKX(!f.drawn && f.cutT == prev, "... held in a pause");
                FwFrame(&f, 1, 1, 1, 1);
                CKX(f.cutT > prev && f.cutT < prev + 0.08f && !f.m.snap && f.k == 1.0f, "... and goes on (%.3f)", f.cutT);
                c = FwPlay(&f, 1);
                CKX(c == full && f.cutT == 0.0f && f.m.snap, "In Cutscenes On: play starts with the full fog " FW_SAY);
                f.cutOn = 0;
                for (i = 0; i < fps; ++i) FwFrame(&f, 1, 1, 1, 1);
                f.cutOn = 1, FwFrame(&f, 1, 1, 2, 1), FwFrame(&f, 1, 1, 1, 1);
                CKX(f.k == 1.0f && f.cutT == 1.0f && f.drawn, "In Cutscenes turned on in a paused cut-scene: at once, with its close-up rule");
                // a peephole or a window view; Spirit Vision (Simple Fog: none under it; Complex draws on)
                FW_NEW();
                for (i = 0; i < fps; ++i) FwFrame(&f, 1, 1, 0, 0), CKX(!f.drawn && f.wants, "a look-out: no fog, the walls' depth wanted");
                c = FwPlay(&f, 1);
                CKX(c == full, "the first picture after a look-out has the full fog " FW_SAY);
                f.spirit = 1;
                for (i = 0; i < 9; ++i) FwPlay(&f, 1), CKX(f.drawn == st, "Spirit Vision: Simple none, Complex as ever");
                FwFrame(&f, 1, 1, 2, 1), CKX(!f.drawn, "Spirit Vision in a pause");
                FwPlay(&f, 2), CKX(f.drawn == st, "... and after it");
                f.spirit = 0, c = FwPlay(&f, 1);
                CKX(c == full, "Spirit Vision off: the full fog in that picture " FW_SAY);
                // the GPU ladder still eases in
                f.gpu = 1, FwPlay(&f, 3), CKX(!f.drawn && f.k == 0.0f, "the GPU ladder drops it");
                f.gpu = 0, FwPlay(&f, 1), CKX(f.k < 0.1f, "... and it comes back softly");
                // a new room: a first visit, a second one, a load (no play in between), a load into the same room
                FW_NEW();
                for (n = 2; n < 6; ++n) {
                    int all = 1;
                    if (n > 3) for (i = 0; i < 5; ++i) FwFrame(&f, 1, 0, 0, 1), CKX(!f.drawn && f.k == 0.0f, "no play: nothing");
                    for (i = 0; i < 30; ++i) all &= FwFrame(&f, (unsigned long)(n == 5 ? 4 : n), 1, 0, 1) == full;
                    CKX(all, "a new room: the full fog from its first picture on, before and after its probe " FW_SAY);
                    CKX(FwPlay(&f, 1) == full && f.gate == FOGG_ENTER, "back in room 1: at once");
                }
                // a room entered in a cut-scene, In Cutscenes Off: nothing of the last room's fog fades in it
                for (i = 0; i < 12; ++i) FwFrame(&f, 9, 1, 1, 1), CKX(!f.drawn, "a room that begins with a cut-scene");
                c = FwFrame(&f, 9, 1, 0, 1);
                CKX(c == full, "... play starts with the full fog " FW_SAY);
            }
}
static void TestFlatRoom(void)  // a room whose depth is flat: a first visit only, at most the probe's wait and a quarter second
{
    static const int kFps[4] = { 30, 60, 120, 180 };
    int s, i, n;
    for (s = 0; s < 4; ++s) {
        const int fps = kFps[s];
        Fw f;
        float prev = 2.0f, full, seen = 0.0f;
        FwNew(&f, fps);
        full = FwPlay(&f, 40);
        f.flat = 1;
        for (i = 0, n = 0; i < 2 * fps; ++i) {
            const float c = FwFrame(&f, 7, 1, 0, 1), t = (float)(i + 1) / (float)fps, lit = t < 8.0f / 30.0f ? t * 30.0f / 8.0f : 1.0f;
            if (c > 0.0f) ++n;
            if (i < 10) CKX(c == full && f.gate == FOGG_ENTER, "flat: guessed for the probe's wait");
            else CKX(c <= prev && prev - c < 0.45f, "flat: thins out without a jump (%d fps, frame %d: %.3f -> %.3f)", fps, i, prev, c);
            if (c * lit > seen) seen = c * lit;
            prev = c;
        }
        CKX(prev == 0.0f && f.gate == FOGG_ROOMOFF && !f.drawn, "flat: gone");
        CKX(n <= 10 + (int)(FOG_UNGUESS_S * (float)fps + 1.0f), "flat: %d frames at %d fps", n, fps);
        printf("a flat room's first visit at %d fps: fog in the first %d frames (%.2f s), at most %.0f %% of a wall seen through the game's fade-in\n",
               fps, n, (float)n / (float)fps, seen * 100.0f);
        f.flat = 0, FwPlay(&f, 20), f.flat = 1;
        for (i = 0; i < 30; ++i) FwFrame(&f, 7, 1, 0, 1), CKX(!f.drawn, "flat: never again on a later visit");
        f.flat = 0, FwPlay(&f, 20);
        for (i = 0; i < 30; ++i) FwFrame(&f, 7, 1, 0, 1), CKX(f.k < 1.0f || i > 9, "flat before, real now: not guessed, eased in");
        CKX(FwPlay(&f, 1) == full && FwFrame(&f, 7, 1, 0, 1) == full, "... and known as real from then on");
        // a backend whose rooms are all flat: one wrong guess in the session, no more
        FwNew(&f, fps), f.flat = 1;
        for (i = 0; i < fps; ++i) FwFrame(&f, 1, 1, 0, 1);
        for (n = 2; n < 9; ++n)
            for (i = 0; i < 30; ++i) FwFrame(&f, (unsigned long)n, 1, 0, 1), CKX(!f.drawn, "all rooms flat: only the first is guessed (room %d)", n);
        // a pause while a wrong guess thins out: gone after it
        FwNew(&f, fps), f.flat = 1;
        for (i = 0; i < 12; ++i) FwFrame(&f, 1, 1, 0, 1);
        CKX(f.gate == FOGG_UNGUESS && f.drawn, "thinning out");
        FwFrame(&f, 1, 1, 2, 1), CKX(!f.drawn, "a pause in it: nothing over the picture");
        FwFrame(&f, 1, 1, 0, 1), CKX(!f.drawn && f.gate == FOGG_ROOMOFF, "... and none after it");
    }
    {   // the memory: more rooms than it holds
        static FogRoomsT m;
        for (i = 0; i < 3 * FOG_ROOMS_N; ++i) {
            FogRoomT *r = FogRoomSay(&m, (unsigned long)i, i % 7 ? 1 : 2);
            r->wallW = (float)i;
            CKX(m.n <= FOG_ROOMS_N && FogRoomFind(&m, (unsigned long)i) == r && r->st == (i % 7 ? 1 : 2), "room %d kept", i);
            if (i) CKX(FogRoomFind(&m, (unsigned long)i - 1) != 0, "... and the one before it");
        }
        CKX(!FogRoomFind(&m, 0) && FogRoomGuess(&m, NULL) && FogRoomGuess(&m, FogRoomFind(&m, 3 * FOG_ROOMS_N - 1)), "the oldest went");
    }
    {   // the reasons that never start in full, and what is drawn or wanted by gate
        int g, p;
        for (g = 0; g < FOGG_N; ++g) {
            CKX(kFogWhy[g] && kFogWhy[g][0], "a reason word for gate %d", g);
            CKX(!FogStartsFull(FOGG_OFF, g, 1) && !FogStartsFull(FOGG_SHED, g, 0) && !FogStartsFull(FOGG_PROBEWAIT, g, 0), "gate %d after Off, the ladder, a wait", g);
            for (p = 0; p < FOGG_N; ++p) CKX(!FogStartsFull(p, g, 1) || g == FOGG_ON || g == FOGG_ENTER, "only a drawn gate starts");
            CKX(!FogGateDraws(g) || FogGateWants(g), "drawn: wanted");
        }
        CKX(!FogGateDraws(FOGG_PAUSE) && FogGateWants(FOGG_PAUSE) && !FogGateWants(FOGG_OFF) && !FogGateWants(FOGG_R302) &&
              !FogGateWants(FOGG_ROOMOFF) && !FogGateWants(FOGG_FAILED) && !FogGateWants(FOGG_SHED), "the pause draws nothing and keeps the walls' depth");
        CKX(FogEase(0.37f, FOGG_PAUSE, 9.0f) == 0.37f, "the pause: the strength stands");
    }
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
            for (n = 4; n <= FOG_SLICES; ++n) {  // (FIX1 F10: an unmasked plan never has more than 16, FogSlicesN; masked 24: TestEven24)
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
// v3.80 E4b / v3.81 F2: Fog Scatter's pure plan (the bright pass, the floor + depth weights, the screen blend)
static void TestScatter(void)
{
    int lv, d, sc, sp, i;
    FogPlanT p;
    FogScatT s, lo, hi;
    float t[3];
    {
        int at;
        const char *why;
        CHECK(PsLint(kPsFogScat, 64, &at, &why) == PSL_OK && at == -1, "the bright pass uses proven ps.1.1 forms only (%s)", why);
    }
    CHECK(FogScatFactor(FOGS_OFF, FOGX_NONE) == 0.0f && FogScatFactor(-1, 0) == 0.0f && FogScatFactor(FOGS_N, 0) == 0.0f, "Off");
    CHECK(FogScatFactor(FOGS_HIGH, FOGX_NONE) == 1.0f && FogScatFactor(FOGS_LOW, FOGX_NONE) == 1.0f, "no filter: full");
    CHECK(Absf(FogScatFactor(FOGS_HIGH, FOGX_NV) - 0.5f) < 1e-6f, "Night Vision / Mono x 0.5");
    CHECK(FogScatFactor(FOGS_HIGH, FOGX_THERMAL) == 0.0f && FogScatFactor(FOGS_LOW, FOGX_THERMAL) == 0.0f, "Thermal: none");
    CHECK(FogScatFactor(FOGS_HIGH, FOGX_SPIRIT) == 0.0f, "Spirit: none");
    CHECK(FogScatFactor(FOGS_HIGH, 77) == 1.0f, "a bad filter reads as none");
    // the bright pass: dim walls give nothing, a lamp gives a visible glow (E4b gave +1 .. +7 / 255)
    CHECK(FogScatBright(0.0f) == 0.0f && FogScatBright(0.3f) == 0.0f && FogScatBright(FOG_SCAT_TH) == 0.0f, "dim: none");
    CHECK(FogScatBright(1.0f) == 1.0f && Absf(FogScatBright(0.6f) - 0.45f) < 1e-5f, "bright: sat((b - 0.45) x 3)");
    for (i = 0; i <= 100; ++i) CHECK(FogScatBright(i / 100.0f) + 1e-6f >= FogScatBright((i - 1) / 100.0f), "rising");
    {   // a small lamp in the eighth (blur 0.7) under Fog Medium, Scatter Low, at her depth: at least +12 / 255 on a dark wall
        FogMakePlan(FOG_MEDIUM, FOGD_MEDIUM, 520.0f, 1.0f, FOG_SLICES, &p);
        FogScatPlan(&p, FOGS_LOW, FOGX_NONE, 0x808080u, &s);
        CHECK(FogScatPixel(0.1f, 0.7f, FogScatAt(&p, &s, 400.0f), 1.0f) - 0.1f > 12.0f / 255.0f, "a lamp near her glows (%.3f)",
              FogScatPixel(0.1f, 0.7f, FogScatAt(&p, &s, 400.0f), 1.0f) - 0.1f);
        CHECK(FogScatPixel(0.2f, 0.4f, 1.0f, 1.0f) == 0.2f, "a dim wall never gets a veil");
        for (i = 0; i <= 20; ++i) CHECK(FogScatPixel(i / 20.0f, 1.0f, 1.0f, 1.0f) <= 1.0f, "the screen blend never clips");
    }
    {   // the threshold: never below FOG_SCAT_TH; a thick pale fog (Forest, Thick / Ultra) never glows by itself
        int lvs[2] = { FOG_ULTRA, FOG_THICK }, j, c;
        CHECK(FogScatThreshold(0x202020u, 0.25f) == FOG_SCAT_TH, "a dark fog: the plain threshold");
        for (j = 0; j < 2; ++j) {
            const float a = kFogMaxA[lvs[j]], th = FogScatThreshold(0xD8D8D8u, a);
            for (c = 0; c <= 10; ++c) {
                const float fogged = (216.0f / 255.0f) * a + (c / 10.0f) * (1.0f - a);
                CHECK(FogScatBrightT(fogged, th) == 0.0f, "White fog %s over a %.1f wall: no glow of its own", kFogName[lvs[j]], c / 10.0f);
            }
            CHECK(FogScatBrightT(1.0f, th) > 0.0f, "a lamp still glows through it");
        }
        CHECK(FogScatBright(FogLuma(0x8C6B61u)) < 0.02f, "a lit red coat (0.55, 0.42, 0.38) barely passes the luma pass");
    }
    FogScatTint(0x808080u, t);
    CHECK(t[0] == 1.0f && t[1] == 1.0f && t[2] == 1.0f, "grey fog: a white glow");
    FogScatTint(0x5A4A38u, t);
    CHECK(t[0] == 1.0f && t[1] < t[0] && t[2] < t[1] && t[2] >= 0.55f, "Subway brown: a warm glow");
    FogScatTint(0, t);
    CHECK(t[0] == 1.0f && t[2] == 1.0f, "black: white");
    FogMakePlan(FOG_HIGH, FOGD_MEDIUM, 0.0f, 1.0f, FOG_SLICES, &p);
    CHECK(!FogScatPlan(&p, FOGS_OFF, FOGX_NONE, 0x808080u, &s) && s.n == 0, "Off: nothing drawn");
    CHECK(!FogScatPlan(&p, FOGS_HIGH, FOGX_THERMAL, 0x808080u, &s) && s.n == 0, "Thermal: nothing drawn");
    CHECK(!FogScatPlan(&p, FOGS_HIGH, FOGX_IR, 0x808080u, &s) && s.n == 0, "Infrared Vision: nothing drawn");
    {
        FogPlanT none;
        FogMakePlan(FOG_OFF, FOGD_MEDIUM, 0.0f, 1.0f, FOG_SLICES, &none);
        CHECK(!FogScatPlan(&none, FOGS_HIGH, FOGX_NONE, 0x808080u, &s), "no fog: no scatter");
    }
    for (lv = FOG_LOW; lv < FOG_N; ++lv)
        for (d = 0; d < FOGD_N; ++d)
            for (sp = 0; sp < FOGX_N; ++sp) {
                float k = 1.0f;
                FogColour(FOGC_WORLD, 3, sp, &k);
                if (!FogMakePlan(lv, d, 520.0f, k, FOG_SLICES, &p)) continue;
                for (sc = FOGS_LOW; sc < FOGS_N; ++sc) {
                    float prev = 0.0f, w;
                    const int on = FogScatPlan(&p, sc, sp, 0x787878u, &s);
                    CHECK(on == (FogScatFactor(sc, sp) > 0.0f), "drawn iff its factor: lv %d d %d sp %d sc %d", lv, d, sp, sc);
                    if (!on) continue;
                    CHECK(s.top <= FOG_SCAT_K && s.top > 0.0f && s.base * 0.5f <= 1.0f, "the weight stays within K (c3 <= 1)");
                    CHECK(Absf(FogScatAt(&p, &s, 1e9f) - s.top) < 1e-4f, "as drawn = planned (%.4f vs %.4f)", FogScatAt(&p, &s, 1e9f), s.top);
                    CHECK(Absf(FogScatAt(&p, &s, 100.0f) - s.top * kFogScatFloor[sc]) < 1e-5f, "near things: the floor only");
                    for (w = 100.0f; w < 40000.0f; w *= 1.07f) {
                        const float g = FogScatAt(&p, &s, w);
                        CHECK(g + 1e-6f >= prev, "the glow rises with depth (w %.0f)", w);
                        prev = g;
                    }
                    for (i = 0; i < s.n; ++i) CHECK(s.g[i] >= 0.0f, "layer weights never negative");
                    CHECK(s.spread == kFogScatSpread[sc], "the taps' spread");
                }
            }
    FogMakePlan(FOG_ULTRA, FOGD_HIGH, 0.0f, 1.0f, FOG_SLICES, &p);
    FogScatPlan(&p, FOGS_LOW, FOGX_NONE, 0x808080u, &lo), FogScatPlan(&p, FOGS_HIGH, FOGX_NONE, 0x808080u, &hi);
    CHECK(hi.base > lo.base && hi.spread > lo.spread, "High: a higher floor and a wider halo than Low");
    CHECK(Absf(hi.top - FOG_SCAT_K) < 1e-5f, "Ultra: the full weight");
    {
        FogPlanT thin;
        FogScatT st;
        FogMakePlan(FOG_LOW, FOGD_HIGH, 0.0f, 1.0f, FOG_SLICES, &thin);
        FogScatPlan(&thin, FOGS_HIGH, FOGX_NONE, 0x808080u, &st);
        CHECK(st.top < hi.top && Absf(st.top - 0.6f * FOG_SCAT_K) < 1e-4f, "a thin fog glows less (%.3f)", st.top);
    }
}
// v3.81 F2: Complex Fog
static void TestComplex(void)
{
    int lv, d, n, i, sp, st, x, y;
    FogPlanT s, c;
    for (sp = 0; sp < FOGX_N; ++sp) CHECK(FogCplxSpecK(sp) <= 1.0f && FogCplxSpecK(sp) > 0.0f, "every vision has its layers");
    CHECK(FogCplxSpecK(FOGX_NV) == kFogSpecK[FOGX_NV] && FogCplxSpecK(FOGX_THERMAL) == kFogSpecK[FOGX_THERMAL] &&
          FogCplxSpecK(FOGX_IR) == 0.5f && Absf(FogCplxSpecK(FOGX_SPIRIT) - 0.35f) < 1e-6f, "the same FOGX k; Spirit 0.35");
    CHECK(kFogCplxSpeed[FOGX_IR] < kFogCplxSpeed[FOGX_NONE], "Infrared Vision: slower drift");
    CHECK(!FogCplxPlan(FOG_OFF, FOGD_MEDIUM, 0.0f, 1.0f, FOG_SLICES, &c) && c.n == 0, "Off draws nothing");
    CHECK(!FogCplxPlan(FOG_HIGH, FOGD_MEDIUM, 0.0f, 0.0f, FOG_SLICES, &c), "k 0 draws nothing");
    for (lv = FOG_LOW; lv < FOG_N; ++lv)
        for (d = 0; d < FOGD_N; ++d)
            for (n = FOG_SLICES_HALF; n <= FOG_SLICES; n += FOG_SLICES - FOG_SLICES_HALF) {
                const float pws[2] = { 0.0f, 520.0f };
                int k;
                for (k = 0; k < 2; ++k) {
                    float w;
                    CHECK(FogMakePlan(lv, d, pws[k], 1.0f, n, &s) && FogCplxPlan(lv, d, pws[k], 1.0f, n, &c) && c.n == n, "plans");
                    CHECK(c.start == s.start, "the same start (density, distance, player guard): lv %d d %d", lv, d);
                    CHECK(Absf(c.a[n - 1] - FogCplxTop(lv)) < 1e-6f && c.a[n - 1] > s.a[n - 1], "v3.84: the raised top (lv %d)", lv);
                    CHECK(c.w[n - 1] < s.w[n - 1], "complex: the top sooner (lv %d d %d)", lv, d);
                    if (pws[k] > 0.0f) CHECK(FogCplxAlphaAt(&c, pws[k] * 1.09f, 1.0f) == 0.0f, "she is never fogged");
                    for (w = 50.0f; w < 60000.0f; w *= 1.05f) {
                        const float m1 = FogCplxAlphaAt(&c, w, 1.0f);
                        CHECK(m1 <= FogCplxTop(lv) + 0.01f, "complex plan bound: alpha <= its raised top (lv %d w %.0f: %.3f)", lv, w, m1);
                        CHECK(FogCplxAlphaAt(&c, w, FOG_CPLX_NLO * FOG_CPLX_NLO * FOG_CPLX_HIGH_K) <= m1 + 1e-6f, "thinned, never thicker");
                    }
                }
            }
    // the vertex alpha never exceeds the plan's b8; the band: thick below the horizon
    for (i = 0; i < 256; ++i) {
        CHECK(FogCplxVtxA((unsigned char)i, 1.0f) == i && FogCplxVtxA((unsigned char)i, 7.0f) == i, "band 1: the plan's alpha");
        CHECK(FogCplxVtxA((unsigned char)i, FOG_CPLX_HIGH_K) <= i && FogCplxVtxA((unsigned char)i, -1.0f) == 0, "never above");
    }
    CHECK(FogCplxBand(0.9f, 0.4f, 1) == 1.0f && FogCplxBand(0.0f, 0.4f, 1) == FOG_CPLX_HIGH_K, "ground below: thick low, thin high");
    CHECK(FogCplxBand(0.9f, 0.4f, -1) == FOG_CPLX_HIGH_K, "ground above: flipped");
    CHECK(Absf(FogCplxBand(0.4f, 0.4f, 1) - (1.0f + FOG_CPLX_HIGH_K) / 2) < 1e-5f, "the horizon: halfway");
    CHECK(FogCplxBand(0.1f, 0.5f, 0) == FogCplxBand(0.9f, 0.5f, 0), "no horizon: flat");
    for (y = 0; y <= 20; ++y) CHECK(FogCplxBand(y / 20.0f, 0.45f, 1) + 1e-6f >= FogCplxBand((y - 1) / 20.0f, 0.45f, 1), "band rises downward");
    {   // the camera: a view matrix for yaw a, pitch b (SH4: Y down; row vectors; view x right, y down, z forward)
        float V[16], P[16], yaw, pitch, yh;
        int ys, gs;
        const float a = 0.7f, b = 0.25f;
        const float fx = sinf(a) * cosf(b), fy = sinf(b), fz = cosf(a) * cosf(b);  // forward (down positive)
        const float rx = cosf(a), rz = -sinf(a);                                    // right (level)
        float ux = fy * rz - fz * 0.0f, uy = fz * rx - fx * rz, uz = fx * 0.0f - fy * rx;  // f x r, turned to point down
        if (uy < 0.0f) ux = -ux, uy = -uy, uz = -uz;
        memset(V, 0, sizeof V), memset(P, 0, sizeof P);
        V[0] = rx, V[4] = 0.0f, V[8] = rz;   // column 0: right
        V[1] = ux, V[5] = uy, V[9] = uz;     // column 1: view down
        V[2] = fx, V[6] = fy, V[10] = fz;    // column 2: forward
        V[15] = 1.0f;
        P[0] = 1.2f, P[5] = -1.6f, P[10] = 1.0f, P[11] = 1.0f, P[14] = -10.0f;  // flipY x proj: view y down -> clip y up
        CHECK(FogCamAngles(V, &yaw, &pitch, &ys) && Absf(yaw - a) < 1e-4f && Absf(pitch - b) < 1e-4f, "yaw / pitch (%.3f %.3f)", yaw, pitch);
        CHECK(ys == 1, "a rising yaw turns right here");
        CHECK(FogHorizon(V, P, &yh, &gs) && gs == 1, "the ground is below");
        CHECK(yh < 0.5f && Absf(yh - (0.5f - 0.5f * tanf(b) * 1.6f)) < 1e-3f, "looking down: the horizon above the centre (%.3f)", yh);
        V[6] = -fy, V[5] = uy;  // looking up
        FogHorizon(V, P, &yh, &gs);
        CHECK(yh > 0.5f, "looking up: the horizon below the centre (%.3f)", yh);
        memset(V, 0, sizeof V);
        CHECK(!FogCamAngles(V, &yaw, &pitch, &ys) && !FogHorizon(V, P, &yh, &gs) && gs == 0, "no matrix: none, flat band");
    }
    // parallax: near slices move more; a full turn: whole tiles (no jump at the wrap)
    for (n = FOG_SLICES_HALF; n <= FOG_SLICES; n += FOG_SLICES - FOG_SLICES_HALF)
        for (i = 0; i < n; ++i)
            for (st = 0; st < 2; ++st) {
                const float T = FogCplxTurnTiles(i, n, st);
                float u0, v0, u1, v1;
                const float wind[2] = { 0.3f, 0.6f };
                CHECK(T >= 1.0f && T == floorf(T), "whole tiles a turn");
                FogCplxOffset(i, n, st, wind, -3.14159265f, 0.1f, 1, &u0, &v0);
                FogCplxOffset(i, n, st, wind, 3.14159265f, 0.1f, 1, &u1, &v1);
                CHECK(Absf(u0 - u1) < 1e-3f || Absf(Absf(u0 - u1) - 1.0f) < 1e-3f, "no jump at the yaw wrap");
                CHECK(u0 >= 0.0f && u0 < 1.0f && v0 >= 0.0f && v0 < 1.0f, "offsets in 0..1");
                if (i) CHECK(FogCplxPar(i, n) < FogCplxPar(i - 1, n) && FogCplxRep(i, n, st) > FogCplxRep(i - 1, n, st), "near moves more");
            }
    {   // the wind: slow, bounded per frame, near faster, IR half
        const float a0 = FogCplxWindStep(0.0f, 0, 16, 0, 0, FOGX_NONE, 0.05f), a15 = FogCplxWindStep(0.0f, 15, 16, 0, 0, FOGX_NONE, 0.05f);
        CHECK(a0 > a15 && a15 > 0.0f && a0 < 0.01f, "near drifts faster, all slow (%.5f %.5f)", a0, a15);
        CHECK(Absf(FogCplxWindStep(0.0f, 0, 16, 0, 0, FOGX_IR, 0.05f) - 0.5f * a0) < 1e-6f, "IR: half");
        CHECK(FogCplxWindStep(0.0f, 0, 16, 0, 0, FOGX_NONE, 5.0f) == FogCplxWindStep(0.0f, 0, 16, 0, 0, FOGX_NONE, 0.1f), "dt clamped");
        CHECK(FogCplxWindStep(0.999f, 0, 16, 0, 0, FOGX_NONE, 0.1f) < 0.01f, "wraps into 0..1");
    }
    {   // the noise: deterministic, in range, tileable, uneven
        static unsigned char t1[FOG_NOISE_N * FOG_NOISE_N], t2[FOG_NOISE_N * FOG_NOISE_N];
        static float work[FOG_NOISE_N * FOG_NOISE_N];
        int lo = 255, hi = 0, worstEdge = 0, worstIn = 0;
        double sum = 0.0;
        FogNoiseFill(FOG_NOISE_SEED, t1, work);
        FogNoiseFill(FOG_NOISE_SEED, t2, work);
        CHECK(!memcmp(t1, t2, sizeof t1), "the same seed: the same texture");
        for (i = 0; i < FOG_NOISE_N * FOG_NOISE_N; ++i) {
            lo = t1[i] < lo ? t1[i] : lo, hi = t1[i] > hi ? t1[i] : hi, sum += t1[i];
        }
        CHECK(lo >= (int)(FOG_CPLX_NLO * 255.0f) && lo <= (int)(FOG_CPLX_NLO * 255.0f) + 1 && hi == 255, "range NLO .. 1 (%d .. %d)", lo, hi);
        CHECK(sum / (FOG_NOISE_N * FOG_NOISE_N) > 175.0 && sum / (FOG_NOISE_N * FOG_NOISE_N) < 235.0, "mean in the middle");
        for (y = 0; y < FOG_NOISE_N; ++y)
            for (x = 0; x < FOG_NOISE_N; ++x) {
                const int v = t1[x + y * FOG_NOISE_N], r = t1[(x + 1) % FOG_NOISE_N + y * FOG_NOISE_N];
                const int dn = t1[x + ((y + 1) % FOG_NOISE_N) * FOG_NOISE_N];
                const int e = abs(v - r) > abs(v - dn) ? abs(v - r) : abs(v - dn);
                if (x == FOG_NOISE_N - 1 || y == FOG_NOISE_N - 1) worstEdge = e > worstEdge ? e : worstEdge;
                else worstIn = e > worstIn ? e : worstIn;
            }
        CHECK(worstEdge <= worstIn + 1 && worstIn < 24, "tileable: the wrap edge as smooth as inside (%d vs %d)", worstEdge, worstIn);
        FogNoiseFill(FOG_NOISE_SEED + 1, t2, work);
        CHECK(memcmp(t1, t2, sizeof t1) != 0, "another seed: another texture");
    }
}
static void TestEven24(void)  // v3.84 FIX1 F10: the masked plans at 24 / 15 slices keep equal alpha steps
{
    static const int kN[2] = { FOG_SLICES_M, FOG_SLICES_M_HALF };
    int lv, d, k, c, i;
    for (c = 0; c < 2; ++c)
        for (lv = FOG_HIGH; lv <= FOG_THICK; ++lv)
            for (d = 0; d < FOGD_N; ++d)
                for (k = 0; k < 2; ++k) {
                    FogPlanT p;
                    float keep = 1.0f, prev = 0.0f, lo = 1.0f, hi = 0.0f;
                    FogPlanM(c, lv, d, 650.0f, 1.0f, kN[k], 1, &p);
                    CHECK(p.n == kN[k], "F10: masked plan has %d slices (c %d lv %d d %d): %d", kN[k], c, lv, d, p.n);
                    for (i = 0; i < p.n; ++i) {
                        float a, st;
                        keep *= 1.0f - (float)p.b8[i] / 255.0f;
                        a = 1.0f - keep, st = a - prev, prev = a;
                        lo = st < lo ? st : lo, hi = st > hi ? st : hi;
                        if (i) CHECK(p.w[i] > p.w[i - 1], "F10: depths rise");
                    }
                    CHECK(hi - lo < 0.0065f, "F10 (b8 byte rounding, about 0.006 near the top): even steps c %d lv %d d %d n %d: %.4f .. %.4f", c, lv, d, kN[k], lo, hi);
                }
}
static void TestDebug(void)  // v3.84 DBG
{
    CHECK(FogSlicesN(FOG_HIGH, 1, 0) == 24 && FogSlicesN(FOG_ULTRA, 1, 0) == 24 && FogSlicesN(FOG_THICK, 1, 0) == 24 &&
          FogSlicesN(FOG_THICK, 1, 1) == 15, "F10: masked High / Ultra / Thick: 24 (ladder 15)");
    CHECK(FogSlicesN(FOG_LOW, 1, 0) == 16 && FogSlicesN(FOG_MEDIUM, 1, 0) == 16 && FogSlicesN(FOG_THICK, 0, 0) == 16 &&
          FogSlicesN(FOG_HIGH, 0, 1) == 10 && FogSlicesN(FOG_MEDIUM, 1, 1) == 10, "F10: Low / Medium / unmasked: 16 (ladder 10)");
    CHECK(FOG_HIGH == 3 && FOG_THICK == 5 && FOG_SLICES_M <= FOG_SLICES_MAX, "F10: level numbers as FogSlicesN reads them");
    int i, j, lv, d, st, n, differ;
    for (i = 0; i < FOG_DBG_N; ++i)
        for (j = i + 1; j < FOG_DBG_N; ++j) {
            const unsigned a = kFogDbgHue[i], b = kFogDbgHue[j];
            const int dr = abs((int)(a >> 16 & 255) - (int)(b >> 16 & 255)), dg = abs((int)(a >> 8 & 255) - (int)(b >> 8 & 255)),
                      db = abs((int)(a & 255) - (int)(b & 255));
            CHECK(dr + dg + db >= 42, "debug hues %d and %d are distinct (%d; v3.84.1 CORE: 36 hues, one 10 degree step = 42; v3.84 FIX1 F10: 24 hues, 64)", i, j, dr + dg + db);
        }
    for (i = 0; i < FOG_DBG_N; ++i) {
        const unsigned h = kFogDbgHue[i];
        CHECK((h >> 24) == 0 && (h & 0xFFFFFFu) == h, "hue %d is a plain 0xRRGGBB", i);
        CHECK((h >> 16 & 255) == 255 || (h >> 8 & 255) == 255 || (h & 255) == 255, "hue %d is fully bright", i);
        CHECK(FogDbgHue(i) == h && FogDbgHue(i + FOG_DBG_N) == h && FogDbgHue(i - FOG_DBG_N) == h, "hue %d wraps by FOG_DBG_N", i);
    }
    CHECK(FOG_DBG_N == FOG_SLICES_MAX, "one hue per possible slice");
    // the flag off: every slice keeps the plan's own colour and alpha; the plan itself does not take the flag
    differ = 0;
    for (lv = FOG_LOW; lv < FOG_N; ++lv)
        for (d = 0; d < FOGD_N; ++d)
            for (st = 0; st < 2; ++st)
                for (n = FOG_SLICES_HALF; n <= FOG_SLICES; n += FOG_SLICES - FOG_SLICES_HALF) {
                    FogPlanT p1, p2;
                    const unsigned rgb = 0x123456u + (unsigned)lv * 0x010101u;
                    int k;
                    if (st) FogCplxPlan(lv, d, 650.0f, 1.0f, n, &p1), FogCplxPlan(lv, d, 650.0f, 1.0f, n, &p2);
                    else FogMakePlan(lv, d, 650.0f, 1.0f, n, &p1), FogMakePlan(lv, d, 650.0f, 1.0f, n, &p2);
                    CHECK(p1.n == p2.n && memcmp(p1.w, p2.w, sizeof(float) * (size_t)p1.n) == 0 && memcmp(p1.b8, p2.b8, (size_t)p1.n) == 0,
                          "the plan is a pure function of its inputs (no flag)");
                    for (k = 0; k < p1.n; ++k) {
                        unsigned orgb;
                        unsigned char ob;
                        FogDbgSlice(0, k, rgb, p1.b8[k], &orgb, &ob);
                        if (orgb != rgb || ob != p1.b8[k]) ++differ;
                        FogDbgSlice(1, k, rgb, p1.b8[k], &orgb, &ob);
                        CHECK(orgb == kFogDbgHue[k] && ob == (p1.b8[k] ? FOG_DBG_ALPHA : 0),
                              "on: slice %d hue and the fixed alpha only where the plan draws (lv %d d %d st %d)", k, lv, d, st);
                    }
                }
    CHECK(differ == 0, "FogDebug off: colour and alpha of every slice unchanged (%d differ)", differ);
}
static float MaskAlpha(int st, const FogPlanT *p, float w) { return st ? FogCplxAlphaAt(p, w, 1.0f) : FogAlphaAt(p, w); }
static void TestMask(void)  // v3.84 MASK
{
    static const float pws[] = { 0.0f, 300.0f, 650.0f, 1000.0f, 1500.0f };
    int lv, d, st, n, k, i;
    float w;
    // no mask: v3.83's plan byte for byte (both styles, both slice counts, any player depth)
    for (lv = FOG_OFF; lv < FOG_N; ++lv)
        for (d = 0; d < FOGD_N; ++d)
            for (st = 0; st < 2; ++st)
                for (n = FOG_SLICES_HALF; n <= FOG_SLICES; n += FOG_SLICES - FOG_SLICES_HALF)
                    for (k = 0; k < 5; ++k) {
                        FogPlanT a, b;
                        int ra, rb;
                        memset(&a, 0xA5, sizeof a), memset(&b, 0xA5, sizeof b);
                        ra = FogPlanM(st, lv, d, pws[k], 0.8f, n, 0, &a);
                        rb = st ? FogCplxPlan(lv, d, pws[k], 0.8f, n, &b) : FogMakePlan(lv, d, pws[k], 0.8f, n, &b);
                        CHECK(ra == rb && memcmp(&a, &b, sizeof a) == 0, "mask off = v3.83's plan (lv %d d %d st %d n %d pw %.0f)", lv, d, st, n, pws[k]);
                    }
    // with the mask: the top alpha per level unchanged, the start the density's own (>= the floor), the slices inside the ramp
    for (lv = FOG_LOW; lv < FOG_N; ++lv)
        for (d = 0; d < FOGD_N; ++d)
            for (st = 0; st < 2; ++st) {
                FogPlanT p;
                const float s = FogStartM(lv, d), top = FogTopM(lv, d);
                CHECK(FogPlanM(st, lv, d, 650.0f, 1.0f, FOG_SLICES, 1, &p) && p.n == FOG_SLICES, "masked plan lv %d d %d", lv, d);
                CHECK(Absf(p.a[p.n - 1] - (st ? FogCplxTop(lv) : kFogMaxA[lv])) < 1e-5f, "masked: the top alpha is the level's (Complex: CPLX's FogCplxTop; v3.84 MERGE) (lv %d d %d st %d)", lv, d, st);
                CHECK(p.start == s && s >= FOG_M_MIN_W, "masked: start %.0f = the density's own, >= %.0f", s, FOG_M_MIN_W);
                CHECK(s == (kFogStart[d] * FogLevelK(lv) < FOG_M_MIN_W ? FOG_M_MIN_W : kFogStart[d] * FogLevelK(lv)), "start rule lv %d d %d", lv, d);
                CHECK(top >= s * FOG_M_SPAN_MIN - 0.01f, "top >= start x the least span");
                for (i = 0; i < p.n; ++i) CHECK(p.w[i] >= s && p.w[i] <= top + 0.5f, "masked slice %d inside [start, top]", i);
                for (k = 0; k < 5; ++k) {
                    FogPlanT q;
                    FogPlanM(st, lv, d, pws[k], 1.0f, FOG_SLICES, 0, &q);
                    CHECK(p.start <= q.start + 0.01f, "the mask never starts the fog later (lv %d d %d pw %.0f: %.0f vs %.0f)", lv, d, pws[k], p.start, q.start);
                }
                {   // never less fog than v3.83's at her usual depth, anywhere
                    FogPlanT q;
                    FogPlanM(st, lv, d, 650.0f, 1.0f, FOG_SLICES, 0, &q);
                    for (w = 50.0f; w < 40000.0f; w *= 1.07f)
                        CHECK(MaskAlpha(st, &p, w) >= MaskAlpha(st, &q, w) - 1e-4f, "masked >= v3.83 at w %.0f (lv %d d %d st %d)", w, lv, d, st);
                }
            }
    // monotonic: a higher level or a higher density never starts later, never tops out farther, never fogs less at any depth
    for (lv = FOG_LOW; lv < FOG_N; ++lv)
        for (d = 0; d < FOGD_N; ++d) {
            if (lv + 1 < FOG_N) CHECK(FogStartM(lv + 1, d) <= FogStartM(lv, d) && FogTopM(lv + 1, d) <= FogTopM(lv, d), "level monotonic lv %d d %d", lv, d);
            if (d + 1 < FOGD_N) CHECK(FogStartM(lv, d + 1) <= FogStartM(lv, d) && FogTopM(lv, d + 1) <= FogTopM(lv, d), "density monotonic lv %d d %d", lv, d);
            for (st = 0; st < 2; ++st) {
                FogPlanT p, q, r;
                FogPlanM(st, lv, d, 650.0f, 1.0f, FOG_SLICES, 1, &p);
                if (lv + 1 < FOG_N) FogPlanM(st, lv + 1, d, 650.0f, 1.0f, FOG_SLICES, 1, &q);
                if (d + 1 < FOGD_N) FogPlanM(st, lv, d + 1, 650.0f, 1.0f, FOG_SLICES, 1, &r);
                for (w = 50.0f; w < 40000.0f; w *= 1.07f) {
                    if (lv + 1 < FOG_N) CHECK(MaskAlpha(st, &q, w) >= MaskAlpha(st, &p, w) - 1e-4f, "alpha rises with the level (w %.0f lv %d d %d st %d)", w, lv, d, st);
                    if (d + 1 < FOGD_N) CHECK(MaskAlpha(st, &r, w) >= MaskAlpha(st, &p, w) - 1e-4f, "alpha rises with the density (w %.0f lv %d d %d st %d)", w, lv, d, st);
                }
            }
        }
    {   // the user's two ends: Low x Low as today; Thick x Closest a wall of fog from 100 to about 1000
        FogPlanT a, b;
        FogPlanM(0, FOG_LOW, FOGD_LOW, 650.0f, 1.0f, FOG_SLICES, 1, &a);
        FogMakePlan(FOG_LOW, FOGD_LOW, 650.0f, 1.0f, FOG_SLICES, &b);
        CHECK(a.n == b.n && a.n <= FOG_SLICES && memcmp(a.w, b.w, sizeof a.w[0] * a.n) == 0 && memcmp(a.b8, b.b8, a.n) == 0, "Low x Low: today's plan");
        CHECK(FogStartM(FOG_THICK, FOGD_CLOSEST) == FOG_M_MIN_W && FogTopM(FOG_THICK, FOGD_CLOSEST) <= 1100.0f, "Thick x Closest: 100 .. %.0f",
              FogTopM(FOG_THICK, FOGD_CLOSEST));
        FogPlanM(0, FOG_THICK, FOGD_CLOSEST, 650.0f, 1.0f, FOG_SLICES, 1, &a);
        CHECK(FogAlphaAt(&a, 650.0f) > 0.6f, "Thick x Closest: over 60 %% at her depth (%.2f)", FogAlphaAt(&a, 650.0f));
    }
    // the slice tests
    CHECK(FogSliceTest(300.0f, 0, 700.0f, 650.0f, 0, FOG_HOLE_ALL) == FOGT_NONE, "nothing marked: no test");
    CHECK(FogSliceTest(300.0f, 1, 700.0f, 650.0f, 0, FOG_HOLE_ALL) == FOGT_PLAYER, "a slice before her back skips her");
    CHECK(FogSliceTest(700.0f, 1, 700.0f, 650.0f, 0, FOG_HOLE_ALL) == FOGT_NONE, "a slice at or beyond her back: no test (the depth test)");
    CHECK(FogSliceTest(300.0f, 1, 700.0f, 650.0f, 1, 2000.0f) == FOGT_PLAYER, "before the far wall: the holes take the slice");
    CHECK(FogSliceTest(2500.0f, 1, 700.0f, 650.0f, 1, 2000.0f) == FOGT_HOLES, "beyond the far wall: the holes skip it");
    CHECK(FogSliceTest(300.0f, 1, 700.0f, 650.0f, 1, 200.0f) == FOGT_BOTH, "a near far wall and her: both skipped (EQUAL 0)");
    CHECK(FogSliceTest(300.0f, 0, 700.0f, 650.0f, 1, 0.0f) == FOGT_HOLES, "v3.81's guard: every slice skips the holes");
    CHECK(FogSliceTest(1e6f, 0, 0.0f, 0.0f, 1, FOG_HOLE_ALL) == FOGT_NONE, "no estimate, open: the holes take every slice (v3.83)");
    CHECK(FogHoleW(1800.0f, 0) == 1800.0f && FogHoleW(1800.0f, 1) == 1800.0f, "an estimate: the far wall, closed or open");
    CHECK(FogHoleW(0.0f, 1) == 0.0f && FogHoleW(0.0f, 0) == FOG_HOLE_ALL, "no estimate: v3.81's guard / v3.83");
    {
        float f, b;
        CHECK(FogMaskBand(650.0f, 10.0f, &f, &b) && f == 650.0f - FOG_M_FRONT && b == 650.0f + FOG_M_BACK, "her band");
        CHECK(FogMaskBand(40.0f, 10.0f, &f, &b) && f == 10.0f, "the band's front clipped at the near plane");
        CHECK(!FogMaskBand(5.0f, 10.0f, &f, &b), "the camera inside her: no mask");
        CHECK(FOG_M_CODE != DOF_HF_M1_TEST && FOG_M_CODE != 0 && FOG_M_CODE <= 15u, "her code is free in the field (holes 1)");
    }
}
// v3.84 CPLX: Complex adds density: at full depth about 0.7 .. 1.3 x Simple's alpha, the top under the next level's max
static void TestCplxAdds(void)
{
    int lv, d;
    const float mLo = FOG_CPLX_NLO * FOG_CPLX_NLO, mMid = 0.25f * (1.0f + FOG_CPLX_NLO) * (1.0f + FOG_CPLX_NLO);
    CHECK(FogCplxTop(FOG_OFF) == 0.0f && FogCplxTop(FOG_N) == 0.0f, "no top for Off / a bad level");
    CHECK(FogCplxTop(FOG_THICK) == FOG_CPLX_THICK_CAP && FOG_CPLX_THICK_CAP < 0.99f, "Thick: a sane cap below 100 %%");
    for (lv = FOG_LOW; lv < FOG_N; ++lv) {
        const float cap = lv + 1 < FOG_N ? kFogMaxA[lv + 1] : FOG_CPLX_THICK_CAP;
        CHECK(FogCplxTop(lv) > kFogMaxA[lv] && FogCplxTop(lv) <= cap + 1e-6f && FogCplxTop(lv) <= kFogMaxA[lv] * FOG_CPLX_GAIN + 1e-6f,
              "lv %d: top %.3f above Simple's %.3f, at most %.3f", lv, FogCplxTop(lv), kFogMaxA[lv], cap);
        for (d = 0; d < FOGD_N; ++d) {
            FogPlanT s, c;
            float far, lo, mid, hi;
            FogMakePlan(lv, d, 0.0f, 1.0f, FOG_SLICES, &s), FogCplxPlan(lv, d, 0.0f, 1.0f, FOG_SLICES, &c);
            far = FogAlphaAt(&s, 1e6f), lo = FogCplxAlphaAt(&c, 1e6f, mLo), mid = FogCplxAlphaAt(&c, 1e6f, mMid), hi = FogCplxAlphaAt(&c, 1e6f, 1.0f);
            CHECK(hi > far + 0.015f, "banks thicker than Simple (lv %d d %d: %.3f vs %.3f)", lv, d, hi, far);
            CHECK(lo >= 0.6f * far && lo < far, "the thin places 0.6 .. 1 x Simple (lv %d d %d: %.3f vs %.3f)", lv, d, lo, far);
            CHECK(mid >= 0.9f * far, "the middle about Simple (lv %d d %d: %.3f vs %.3f)", lv, d, mid, far);
            CHECK(FogCplxAlphaAt(&c, 2.0f * s.start, 1.0f) >= FogAlphaAt(&s, 2.0f * s.start), "thicker sooner at full noise (lv %d d %d)", lv, d);
        }
    }
}
// a camera at world (0, -camH, 0) (Y down: camH above the floor y 0), yaw 0, pitch b (down positive); V row vectors, view x right,
// y down, z forward; P as TestComplex's (flipY x proj)
static void GrCam(float camH, float b, float V[16], float P[16])
{
    const float C[3] = { 0.0f, -camH, 0.0f };
    int j;
    memset(V, 0, 16 * sizeof(float)), memset(P, 0, 16 * sizeof(float));
    V[0] = 1.0f, V[4] = 0.0f, V[8] = 0.0f;                  // right = world x
    V[1] = 0.0f, V[5] = cosf(b), V[9] = -sinf(b);           // view down
    V[2] = 0.0f, V[6] = sinf(b), V[10] = cosf(b);           // forward (pitched down by b)
    V[15] = 1.0f;
    for (j = 0; j < 3; ++j) V[12 + j] = -(C[0] * V[j] + C[1] * V[4 + j] + C[2] * V[8 + j]);
    P[0] = 1.2f, P[5] = -1.6f, P[10] = 1.0f, P[11] = 1.0f, P[14] = -10.0f;
}
static void TestGround(void)
{
    int lv, i, r;
    float V[16], P[16], h, prev;
    FogGroundT g;
    for (i = 0; i < 256; ++i) CHECK(FogGroundA((unsigned char)i, 1.0f) == i, "k 1: b8 itself (%d)", i);
    for (h = -500.0f; h < 3000.0f; h += 7.0f) CHECK(FogGroundK(FOG_GR_OFF, h) == 1.0f && FogGroundK(9, h) == 1.0f, "Off: exactly 1");
    {   volatile float neg = -1.0f;
        const float nanv = sqrtf(neg);
        CHECK(FogGroundK(FOG_GR_HIGH, nanv) == 1.0f, "a NaN height: 1"); }
    for (lv = FOG_GR_LOW; lv < FOG_GR_N; ++lv) {
        CHECK(FogGroundK(lv, 0.0f) == kFogGrFloorK[lv] && FogGroundK(lv, -50.0f) == kFogGrFloorK[lv], "lv %d: the floor's factor", lv);
        CHECK(Absf(FogGroundK(lv, kFogGrFallH[lv]) - kFogGrAboveK[lv]) < 1e-6f && FogGroundK(lv, 5000.0f) == kFogGrAboveK[lv], "lv %d: above", lv);
        CHECK(kFogGrFloorK[lv] > 1.0f && kFogGrAboveK[lv] <= 1.0f, "lv %d: thicker low, never thicker high", lv);
        for (prev = 1e9f, h = 0.0f; h < 400.0f; h += 3.0f) {
            CHECK(FogGroundK(lv, h) <= prev + 1e-6f, "lv %d: falls with height (%.0f)", lv, h);
            prev = FogGroundK(lv, h);
        }
        for (i = 0; i < 256; ++i) {
            const unsigned char up = FogGroundA((unsigned char)i, kFogGrFloorK[lv]), dn = FogGroundA((unsigned char)i, kFogGrAboveK[lv]);
            CHECK(up >= i && (up <= FOG_GR_B8_MAX || up == i), "raised: >= b8, <= the max (%d -> %d)", i, up);
            CHECK(dn <= i, "lowered: <= b8 (%d -> %d)", i, dn);
        }
    }
    CHECK(kFogGrAboveK[FOG_GR_LOW] == 1.0f && kFogGrAboveK[FOG_GR_HIGH] < 1.0f && kFogGrFloorK[FOG_GR_HIGH] > kFogGrFloorK[FOG_GR_LOW],
          "Low: only thicker at the feet; High: more at the floor, clearer above");
    CHECK(FOG_GR_DEF == FOG_GR_LOW && !strcmp(kFogGrName[FOG_GR_HIGH], "High"), "default Low; words");
    // the geometry: a level camera 160 above the floor, her feet 600 ahead on the floor
    {
        const float feet[3] = { 0.0f, 0.0f, 600.0f };
        float vy, yf;
        GrCam(160.0f, 0.0f, V, P);
        vy = feet[1] * V[5] + V[13];   // her feet in view: y 160 (down), z 600
        yf = 0.5f - 0.5f * (vy / 600.0f) * (-1.6f);
        r = FogGroundSetup(FOG_GR_LOW, V, P, feet, 600.0f, 1, yf, &g);
        CHECK(r == 2 && g.up == 1.0f, "a level camera: usable, matched, Y down (%d %.0f)", r, g.up);
        g.vx = 0.0f, g.vy = 0.0f, g.vw = 1000.0f, g.vh = 500.0f;
        CHECK(Absf(FogGroundHeight(&g, 300.0f, 0.5f, 0.5f) - 160.0f) < 0.01f && Absf(FogGroundHeight(&g, 3000.0f, 0.2f, 0.5f) - 160.0f) < 0.05f,
              "the centre row: the camera's height at every depth");
        CHECK(Absf(FogGroundHeight(&g, 600.0f, 0.5f, yf)) < 0.05f, "her feet's pixel at her depth: the floor (%.2f)", FogGroundHeight(&g, 600.0f, 0.5f, yf));
        CHECK(FogGroundHeight(&g, 600.0f, 0.5f, 0.1f) > 160.0f, "above the centre: higher");
        CHECK(FogGroundVtxA(&g, 100, 600.0f, 500.0f, yf * 500.0f) == FogGroundA(100, kFogGrFloorK[FOG_GR_LOW]), "the floor's vertex: raised");
        CHECK(FogGroundVtxA(&g, 100, 600.0f, 500.0f, 0.0f) == 100, "Low: high up unchanged");
        CHECK(FogGroundVtxA(NULL, 77, 600.0f, 1.0f, 1.0f) == 77, "no ground: b8 itself");
        g.level = FOG_GR_OFF;
        for (i = 0; i < 256; i += 5) CHECK(FogGroundVtxA(&g, (unsigned char)i, 600.0f, 500.0f, yf * 500.0f) == i, "level Off: today's alpha");
        CHECK(FogGroundSetup(FOG_GR_LOW, V, P, feet, 600.0f, 0, 0.0f, &g) == 1, "feet off screen: usable, unconfirmed");
        CHECK(FogGroundSetup(FOG_GR_LOW, V, P, feet, 900.0f, 1, yf, &g) == 0, "depth of field disagrees on her depth: unusable");
        CHECK(FogGroundSetup(FOG_GR_LOW, V, P, feet, 600.0f, 1, yf - 0.2f, &g) == 3, "the screen mapping disagrees: off");
        CHECK(FogGroundSetup(FOG_GR_OFF, V, P, feet, 600.0f, 1, yf, &g) == 0, "level Off: nothing");
        V[12] = V[13] = V[14] = 0.0f;  // a view matrix without its translation fails the depth check
        CHECK(FogGroundSetup(FOG_GR_HIGH, V, P, feet, 600.0f, 1, yf, &g) == 3, "no translation in V: her feet land elsewhere: not trusted");
    }
    {   // pitched down 0.3: the centre ray meets the floor at view depth 160 / sin(0.3)
        const float b = 0.3f, feet[3] = { 0.0f, 0.0f, 160.0f / tanf(0.3f) };
        const float wHit = 160.0f / sinf(b);
        float vz, vy;
        GrCam(160.0f, b, V, P);
        vz = feet[1] * V[6] + feet[2] * V[10] + V[14], vy = feet[1] * V[5] + feet[2] * V[9] + V[13];
        r = FogGroundSetup(FOG_GR_HIGH, V, P, feet, vz, 1, 0.5f - 0.5f * (vy / vz) * (-1.6f), &g);
        CHECK(r == 2, "pitched: matched (%d)", r);
        CHECK(Absf(FogGroundHeight(&g, wHit, 0.5f, 0.5f)) < 0.1f && Absf(FogGroundHeight(&g, 0.5f * wHit, 0.5f, 0.5f) - 80.0f) < 0.1f,
              "pitched: the centre ray falls to the floor (%.2f)", FogGroundHeight(&g, wHit, 0.5f, 0.5f));
        V[4] *= 2.0f, V[5] *= 2.0f, V[6] *= 2.0f;  // not a rotation: V's view z of her feet no longer matches
        CHECK(FogGroundSetup(FOG_GR_HIGH, V, P, feet, vz, 1, 0.5f, &g) == 0, "a broken matrix (rows of unequal length) is unusable");
        V[4] *= 0.5f, V[5] *= 0.5f, V[6] *= 0.5f;
        for (r = 0; r < 15; ++r) V[r] *= 3.0f;  // one uniform scale: view units x 3, the same heights
        CHECK(FogGroundSetup(FOG_GR_HIGH, V, P, feet, 3.0f * vz, 1, 0.5f - 0.5f * (vy / vz) * (-1.6f), &g) == 2 &&
              Absf(FogGroundHeight(&g, 3.0f * wHit, 0.5f, 0.5f)) < 0.3f, "a uniformly scaled view: the same heights");
    }
}
// v3.84 FIX1 F9: her mask box hugs her (camera-facing, ankles up, a narrower band) and is smaller than v3.84's first box
static void TestMaskBox(void)
{
    // body points (bind scale, world units): lateral (across the view), height above her feet, depth behind her centre (+ = away)
    static const float kHenry[][3] = { { 40, 270, 0 }, { -40, 270, 0 }, { 46, 150, 0 }, { -46, 150, 0 }, { 0, 330, 0 }, { 18, 214, 0 },
                                       { 0, 200, 18 }, { 0, 280, 22 }, { 0, 160, -40 }, { 30, 120, -55 }, { 16, 60, 0 }, { 16, 16, 4 } };
    static const float kEileen[][3] = { { 33, 255, 0 }, { -33, 255, 0 }, { 38, 140, 0 }, { -38, 140, 0 }, { 0, 315, 0 }, { 12, 205, 0 },
                                        { 0, 190, 15 }, { 0, 250, 22 }, { 0, 150, -35 }, { 11, 16, 3 } };
    static const float kEyeH[] = { 60.0f, 150.0f, 250.0f, 400.0f }, kDist[] = { 120.0f, 250.0f, 400.0f, 800.0f };
    int a, b, k, i;
    float yaw;
    for (a = 0; a < 4; ++a)
        for (b = 0; b < 4; ++b) {
            const float bot = FogMaskBottom(kEyeH[a], kDist[b]);
            CHECK(bot >= FOG_M_ANKLE && bot <= FOG_M_BOT_MAX, "F9: bottom at her ankles or above, capped (%.1f)", bot);
            CHECK(FOG_M_TOP - bot < FOG_M_TOP + 12.0f, "F9: box shorter than the first box (bottom 12 below her feet)");
            for (k = 0; k < 2; ++k) {
                const float (*pt)[3] = k ? kEileen : kHenry;
                const int n = k ? (int)(sizeof kEileen / sizeof kEileen[0]) : (int)(sizeof kHenry / sizeof kHenry[0]);
                for (i = 0; i < n; ++i) {
                    const int skip = pt[i][1] < bot;  // (her feet / toes under the bottom: a little fog there is accepted)
                    if (skip) continue;
                    CHECK(fabsf(pt[i][0]) <= FOG_M_HALF && pt[i][1] <= FOG_M_TOP, "F9: %s point %d inside the box", k ? "Eileen" : "Henry", i);
                    CHECK(pt[i][2] <= FOG_M_BACK && pt[i][2] >= -FOG_M_FRONT, "F9: %s point %d inside her depth band", k ? "Eileen" : "Henry", i);
                }
            }
        }
    CHECK(FogMaskBottom(400.0f, 0.0f) == FOG_M_BOT_MAX && FogMaskBottom(-5.0f, 100.0f) == FOG_M_ANKLE, "F9: overhead / eye below her feet");
    CHECK(FOG_M_BACK < 35.0f && FOG_M_HALF < 55.0f, "F9: the band and the box are narrower than the first build's");
    for (yaw = 0.0f; yaw < 6.2832f; yaw += 0.1f) {  // corners: +-HALF across the view at every heading; the old square's extent is larger
        const float feet[3] = { 1000.0f, 50.0f, -300.0f }, eye[3] = { 1000.0f - 400.0f * sinf(yaw), -150.0f, -300.0f - 400.0f * cosf(yaw) };
        const float fx = sinf(yaw), fz = cosf(yaw), oldExt = 55.0f * (fabsf(cosf(yaw)) + fabsf(sinf(yaw)));
        float c[8][3];
        CHECK(FogMaskCorners(feet, eye, c), "F9: corners");
        for (i = 0; i < 8; ++i) {
            const float lx = c[i][0] - feet[0], lz = c[i][2] - feet[2], along = lx * fx + lz * fz, lat = sqrtf(lx * lx + lz * lz);
            CHECK(fabsf(along) < 0.01f && fabsf(lat - FOG_M_HALF) < 0.01f && lat < oldExt, "F9: corner %d across the view (yaw %.1f)", i, yaw);
            CHECK(c[i][1] == feet[1] - ((i & 4) ? FOG_M_TOP : FogMaskBottom(200.0f, 400.0f)), "F9: corner %d height", i);
        }
    }
    {
        const float feet[3] = { 0.0f, 0.0f, 0.0f }, eye[3] = { 0.0f, -300.0f, 0.0f };
        float c[8][3];
        CHECK(FogMaskCorners(feet, eye, c) && fabsf(c[1][0] - FOG_M_HALF) < 0.01f, "F9: camera straight above: world axes");
    }
}
static void TestCut(void)
{
    FogPlanT p, q;
    float t;
    CHECK(!FogGroundPhaseOk(1) && FogGroundPhaseOk(0) && FogGroundPhaseOk(2) && FogGroundPhaseOk(-1),
          "v3.84 FIX1 F3: Ground Fog off in a cut-scene (phase 1) only");
    int i, n;
    CHECK(FogCutPhase(0, 1) == 1 && FogCutPhase(1, 1) == 0 && FogCutPhase(1, 2) == 2 && FogCutPhase(1, 0) == 0 && FogCutPhase(0, 2) == 2,
          "On: a cut-scene reads as play; the pause stays the pause (v3.88 G: held); Off: as before");
    CHECK(FogGate(FOG_MEDIUM, 1, FogCutPhase(0, 1), 1, 0, 1, 0, 0) == FOGG_PHASE, "Off (the default): today's eased-out cut-scene");
    CHECK(FogGate(FOG_MEDIUM, 1, FogCutPhase(1, 1), 1, 0, 1, 0, 0) == FOGG_ON, "On: drawn in a cut-scene");
    CHECK(FogGate(FOG_MEDIUM, 1, FogCutPhase(1, 1), 1, 1, 1, 0, 0) == FOGG_R302 && FogGate(FOG_MEDIUM, 1, FogCutPhase(1, 1), 0, 0, 1, 0, 0) == FOGG_VIEW &&
          FogGate(FOG_MEDIUM, 1, FogCutPhase(1, 1), 1, 0, 2, 0, 0) == FOGG_ROOMOFF, "On: the other reasons still hold");
    CHECK(FogCutK(0.0f) == 1.0f && Absf(FogCutK(1.0f) - FOG_CUT_TOP_K) < 1e-6f && FogCutK(5.0f) == FogCutK(1.0f), "the top factor");
    for (t = 0.0f, i = 0; i < 40; ++i) t = FogCutEase(t, 1, 0.033f);
    CHECK(t == 1.0f, "eases in");
    CHECK(Absf(FogCutEase(0.0f, 1, 0.1f) - 0.1f / FOG_EASE_S) < 1e-6f && FogCutEase(0.0f, 0, 0.1f) == 0.0f && FogCutEase(0.5f, 1, 9.0f) <= 0.5f + 0.1f / FOG_EASE_S + 1e-6f,
          "the step, clamps");
    CHECK(FogCutMinStart(0, 2000.0f) == FOG_CUT_FLOOR && FogCutMinStart(1, 100.0f) == FOG_CUT_FLOOR &&
          FogCutMinStart(1, 1000.0f) == 1000.0f * FOG_CUT_SUBJ_K && FogCutMinStart(1, 1e9f) == FOG_CUT_FLOOR, "the nearest start");
    for (n = FOG_SLICES_HALF; n <= FOG_SLICES; n += FOG_SLICES - FOG_SLICES_HALF) {
        FogMakePlan(FOG_THICK, FOGD_CLOSEST, 0.0f, 1.0f, n, &p);
        q = p;
        FogCutShift(&q, 0.0f, 1.0f);
        CHECK(!memcmp(&p, &q, sizeof p), "a start already beyond: unchanged");
        q = p;
        FogCutShift(&q, 900.0f, 0.0f);
        CHECK(!memcmp(&p, &q, sizeof p), "t 0: unchanged");
        q = p;
        FogCutShift(&q, 900.0f, 1.0f);
        CHECK(Absf(q.start - 900.0f) < 0.01f && FogAlphaAt(&q, 899.0f) == 0.0f, "t 1: a face nearer than 900 stays clear");
        for (i = 0; i < n; ++i) CHECK(q.b8[i] == p.b8[i] && q.a[i] == p.a[i] && q.w[i] > p.w[i], "the same ramp, farther");
        q = p;
        FogCutShift(&q, 900.0f, 0.5f);
        CHECK(Absf(q.start - 0.5f * (p.start + 900.0f)) < 0.01f, "halfway at t 0.5");
        FogMakePlan(FOG_HIGH, FOGD_MEDIUM, 0.0f, FogCutK(1.0f), n, &q);
        CHECK(Absf(q.a[n - 1] - 0.75f * FOG_CUT_TOP_K) < 1e-5f, "the lighter top");
    }
}
// v3.84.1 CORE: the continuous curve anchored on her (fog_sim.h FogCurve*; PLAN_3841 Revision 1 F2 / F3 / F7)
static float CrvK(int spec, int st) { return spec == FOGX_NONE ? 1.0f : st ? FogCplxSpecK(spec) : kFogSpecK[spec]; }
// fix round 1 (Codex p1 R1): v3.84.1 T1's curve, its math copied verbatim, to prove the anchored curve equals it when the anchor has
// settled on a depth inside [FOG_ANC_MIN, FOG_ANC_MAX]
typedef struct { float pw, F, B, L, top, veil; } OldCrvT;
static int OldCrvMake(int cplx, int level, int density, float pw, float sinPitch, float k, OldCrvT *c)
{
    float top0, v, s, L, Lmin;
    if (level <= FOG_OFF || level >= FOG_N || !(k > 0.0f)) return 0;
    if (k > 1.0f) k = 1.0f;
    top0 = cplx ? FogCplxTop(level) : kFogMaxA[level];
    if (top0 > 0.99f) top0 = 0.99f;
    s = fabsf(sinPitch);
    if (s > 1.0f) s = 1.0f;
    c->pw = pw;
    c->F = FOG_CRV_F0 + FOG_CRV_H * s, c->B = FOG_CRV_B0 + FOG_CRV_H * s;
    c->top = top0 * k;
    v = top0 * kFogVeilK[density];
    if (v > FOG_CRV_VEIL_MAX) v = FOG_CRV_VEIL_MAX;
    c->veil = v * k * FogEaseT((c->pw - c->F) / FOG_CRV_CLOSE);
    L = kFogCrvL[density] * FogLevelK(level);
    Lmin = (c->top - c->veil) / FOG_CRV_SLOPE_MAX;
    c->L = L > Lmin ? L : Lmin;
    return 1;
}
static float OldCrvAt(const OldCrvT *c, float w)
{
    float wf;
    if (!(w > 0.0f)) return 0.0f;
    wf = c->pw - c->F;
    if (w < wf) return c->veil * powf(FogEaseT(w / wf), FOG_CRV_NEAR_P);
    if (w <= c->pw + c->B) return c->veil;
    return c->veil + (c->top - c->veil) * (1.0f - expf(-(w - c->pw - c->B) / c->L));
}
static void TestCurveOld(void)
{
    static const float kPitch[4] = { 0.0f, 25.0f, 45.0f, 80.0f }, kPwIn[6] = { 450.0f, 500.0f, 650.0f, 777.0f, 850.0f, 900.0f };
    int sp, lv, d, st, ip, iw, i, bad = 0;
    float worst = 0.0f;
    for (sp = 0; sp < FOGX_N; ++sp)
        for (lv = FOG_LOW; lv < FOG_N; ++lv)
            for (d = 0; d < FOGD_N; ++d)
                for (st = 0; st < 2; ++st)
                    for (ip = 0; ip < 4; ++ip)
                        for (iw = 0; iw < 6; ++iw) {
                            const float k = CrvK(sp, st), sn = sinf(kPitch[ip] * 3.14159265f / 180.0f), pw = kPwIn[iw];
                            FogCurveT c;
                            OldCrvT o;
                            if (!(k > 0.0f)) continue;
                            FogCurveMakeA(st, lv, d, pw, pw, 1, sn, k, &c);  // the anchor settled on her depth
                            OldCrvMake(st, lv, d, pw, sn, k, &o);
                            for (i = 0; i <= 800; ++i) {
                                const float w = (pw + o.B + 6.0f * o.L) * (float)i / 800.0f, df = Absf(FogCurveAt(&c, w) - OldCrvAt(&o, w));
                                if (df > worst) worst = df;
                                if (df > 1e-6f) ++bad;
                            }
                        }
    CHECK(!bad, "anchor settled on pw inside [450, 900]: the curve = v3.84.1 T1's to 1e-6 (%d depths off, worst %.2e)", bad, worst);
    printf("anchored curve vs T1 (pw 450 .. 900, settled): worst %.2e\n", worst);
}
// fix round 1 (Codex p1 R1): her depth steps 400 -> 1200 and back; per frame at 30 and 60 fps the curve at any fixed depth outside
// her span (the union of her span this frame and last: the plateau's own move with her is excluded) changes by <= 0.01
static void TestAnchorSeq(void)
{
    static const float kFps[2] = { 30.0f, 60.0f }, kPitch[4] = { 0.0f, 25.0f, 45.0f, 80.0f };
    int ifp, lv, d, st, ip, f, i, bad = 0;
    float worst = 0.0f;
    for (ifp = 0; ifp < 2; ++ifp)
        for (lv = FOG_LOW; lv < FOG_N; ++lv)
            for (d = 0; d < FOGD_N; ++d)
                for (st = 0; st < 2; ++st)
                    for (ip = 0; ip < 4; ++ip) {
                        const float dt = 1.0f / kFps[ifp], sn = sinf(kPitch[ip] * 3.14159265f / 180.0f);
                        const int nHalf = (int)((FOG_ANC_MAX - FOG_ANC_MIN) / (FOG_ANC_RATE * dt)) + 10;
                        float A = FogAnchorStep(0.0f, 400.0f, dt), pwOld = 400.0f, wMax;
                        FogCurveT c0, c1;
                        FogCurveMakeA(st, lv, d, A, pwOld, 1, sn, 1.0f, &c0);
                        CHECK(A == FOG_ANC_MIN, "pw 400: the anchor starts on 450");
                        wMax = 1.3f * (FOG_ANC_MAX + c0.B + FOG_CRV_FAR_E * c0.L + c0.F + c0.B);
                        for (f = 0; f < 2 * nHalf; ++f) {
                            const float pwNew = f < nHalf ? 1200.0f : 400.0f;
                            const float lo = (pwOld < pwNew ? pwOld : pwNew) - c0.F, hi = (pwOld > pwNew ? pwOld : pwNew) + c0.B;
                            A = FogAnchorStep(A, pwNew, dt);
                            FogCurveMakeA(st, lv, d, A, pwNew, 1, sn, 1.0f, &c1);
                            // fix round 1b: the 0.01 a frame holds where the anchor governs (pw <= A in both frames); with her
                            // beyond it the rise starts behind HER (TestVeilCap's move-of-10 bound covers that case)
                            for (i = (c0.cap || c1.cap) ? 161 : 0; i <= 160; ++i) {
                                const float w = wMax * (float)i / 160.0f;
                                float df;
                                if (w >= lo && w <= hi) continue;
                                df = Absf(FogCurveAt(&c1, w) - FogCurveAt(&c0, w));
                                if (df > worst) worst = df;
                                if (df > 0.01f) ++bad;
                            }
                            c0 = c1, pwOld = pwNew;
                        }
                        CHECK(A == FOG_ANC_MIN, "back at pw 400: the anchor settles on 450 again (%.2f)", A);
                    }
    CHECK(!bad, "pw 400 -> 1200 -> 400 at 30 / 60 fps: a(w) outside her span moves <= 0.01 a frame (%d off, worst %.4f)", bad, worst);
    printf("anchor sequence (pw 400 -> 1200 -> 400, 30 / 60 fps): worst change a frame outside her span %.4f\n", worst);
}
// fix round 1b: the fog in front of her and on her never above the veil v (= veil0: veil x filter k x close factor) at any camera
// distance; the two cases (pw < A: the anchored base shifted by F + B; pw >= A: the rise from pw + B) meet continuously at pw = A;
// with pw > A a move of 10 changes a(w) behind her by <= 0.03 (the slope limit); monotonic; no slice in her span; step gates
static void TestVeilCap(void)
{
    static const float kPitch[4] = { 0.0f, 25.0f, 45.0f, 80.0f }, kA[3] = { 450.0f, 650.0f, 900.0f };
    int sp, lv, d, st, ip, ia, i, over = 0, mono = 0, inSpan = 0, steps = 0, cont = 0, mv = 0, cap2k = 0;
    float pw, worstOver = -1.0f, worstCont = 0.0f, worstMove = 0.0f, worst900 = 0.0f;
    for (sp = 0; sp < FOGX_N; ++sp)
        for (lv = FOG_LOW; lv < FOG_N; ++lv)
            for (d = 0; d < FOGD_N; ++d)
                for (st = 0; st < 2; ++st)
                    for (ip = 0; ip < 4; ++ip)
                        for (ia = 0; ia < 3; ++ia) {
                            const float k = CrvK(sp, st), sn = sinf(kPitch[ip] * 3.14159265f / 180.0f), A = kA[ia];
                            FogCurveT c, c2;
                            FogPlanT p;
                            int j, half;
                            if (!(k > 0.0f)) continue;
                            for (pw = 150.0f; pw <= 4000.0f; pw += 50.0f) {
                                float prev = -1.0f;
                                FogCurveMakeA(st, lv, d, A, pw, 1, sn, k, &c);
                                {   // (1c) the cap on her: vCap = min(v x (1 + smooth((pw - 900) / 1100)), max(v, 0.9 top))
                                    float vc = c.veil0 * (1.0f + FogEaseT((pw - 900.0f) / 1100.0f));
                                    if (vc > 0.9f * c.top) vc = 0.9f * c.top > c.veil0 ? 0.9f * c.top : c.veil0;
                                    if (c.veil > vc + 1e-6f) ++over;
                                }
                                for (i = 0; i <= 100; ++i) {  // in front of her and on her: never above vCap (the fog on her)
                                    const float a = FogCurveAt(&c, (pw + c.B) * (float)i / 100.0f);
                                    if (a - c.veil > worstOver) worstOver = a - c.veil;
                                    if (a > c.veil + 1e-6f) ++over;
                                }
                                for (i = 0; i <= 300; ++i) {
                                    const float a = FogCurveAt(&c, c.wFar * 1.3f * (float)i / 300.0f);
                                    if (a < prev - 1e-6f) ++mono;
                                    prev = a;
                                }
                                for (half = 0; half < 2; ++half) {
                                    FogCurvePlan(&c, half, &p);
                                    for (j = 0; j < p.n; ++j)
                                        if (p.w[j] > pw - c.F + 0.01f && p.w[j] < pw + c.B - 0.01f) ++inSpan;
                                    if (FogStepMax(&p) > (half ? 0.045f : 0.03f)) ++steps;
                                }
                            }
                            for (j = -1; j <= 1; j += 2) {  // the case boundary pw = A: the other case's formula at pw = A -/+ 1
                                FogCurveMakeA(st, lv, d, A, A + (float)j, 1, sn, k, &c);
                                c2 = c;
                                c2.cap = !c.cap;
                                c2.veil = c2.cap ? c.veil0 : FogCurveBase(&c, c.pw - c.F, 0);
                                if (c2.veil > c.veil0) c2.veil = c.veil0;
                                for (i = 0; i <= 400; ++i) {
                                    const float w = c.wFar * 1.3f * (float)i / 400.0f, df = Absf(FogCurveAt(&c, w) - FogCurveAt(&c2, w));
                                    if (df > worstCont) worstCont = df;
                                    if (df > 0.005f) ++cont;
                                }
                            }
                            if (ia == 0) {  // (1c) settled anchor: v on her for pw 450 .. 900, 2 v (or 0.9 top) at 2000, continuous at 900
                                float vc;
                                for (pw = 450.0f; pw <= 900.0f; pw += 25.0f) {
                                    FogCurveMake(st, lv, d, pw, sn, k, &c);
                                    if (FogCurveAt(&c, pw) != c.veil0) ++over;
                                }
                                FogCurveMake(st, lv, d, 2000.0f, sn, k, &c);
                                vc = 2.0f * c.veil0;
                                if (vc > 0.9f * c.top) vc = 0.9f * c.top;
                                if (Absf(FogCurveAt(&c, 2000.0f) - vc) > 1e-5f) ++cap2k;
                                FogCurveMake(st, lv, d, 899.5f, sn, k, &c);
                                FogCurveMake(st, lv, d, 900.5f, sn, k, &c2);
                                for (i = 0; i <= 400; ++i) {
                                    const float w = c2.wFar * 1.3f * (float)i / 400.0f, df = Absf(FogCurveAt(&c, w) - FogCurveAt(&c2, w));
                                    if (df > worst900) worst900 = df;
                                    if (df > 0.005f) ++cont;
                                }
                            }
                            if (ia == 2)  // her beyond the anchor (A 900): a move of 10 changes a(w) behind her by <= 0.03
                                for (pw = 950.0f; pw <= 3990.0f; pw += 130.0f) {
                                    FogCurveMakeA(st, lv, d, A, pw, 1, sn, k, &c);
                                    FogCurveMakeA(st, lv, d, A, pw + 10.0f, 1, sn, k, &c2);
                                    for (i = 0; i <= 200; ++i) {
                                        const float w = pw + 10.0f + c.B + 0.01f + 6.0f * c.L * (float)i / 200.0f;
                                        const float df = Absf(FogCurveAt(&c2, w) - FogCurveAt(&c, w));
                                        if (df > worstMove) worstMove = df;
                                        if (df > 0.03f) ++mv;
                                    }
                                }
                        }
    CHECK(!over, "pw 150 .. 4000, anchor 450 / 650 / 900: a(w) in front of and on her <= vCap + 1e-6, = v for pw 450 .. 900 settled "
          "(%d off, worst over %.2e)", over, worstOver);
    CHECK(!cap2k, "pw 2000 settled: the fog on her = 2 v (or 0.9 top) (%d off)", cap2k);
    CHECK(Absf(FogCapStep(-1.0f, 0.2f, 0.016f) - 0.2f) < 1e-7f && Absf(FogCapStep(0.0f, 0.25f, 0.1f) - 0.025f) < 1e-6f &&
          Absf(FogCapStep(0.0f, 0.25f, 5.0f) - 0.025f) < 1e-6f && Absf(FogCapStep(0.2f, 0.0f, 1.0f / 30.0f) - (0.2f - 0.25f / 30.0f)) < 1e-6f,
          "vCap's extra: first frame on target, 0.25 a second, dt clamped to 0.1 s");
    printf("vCap (1c): continuity at pw 900 (899.5 / 900.5) %.4f\n", worst900);
    CHECK(!mono, "pw 150 .. 4000: monotonic (%d off)", mono);
    CHECK(!inSpan, "pw 150 .. 4000: no slice in her span, full and half level (%d)", inSpan);
    CHECK(!steps, "pw 150 .. 4000: largest drawn step <= 0.03 full / 0.045 half (%d off)", steps);
    CHECK(!cont, "the case boundary pw = A -/+ 1: the two formulas within 0.005 (%d off, worst %.4f)", cont, worstCont);
    CHECK(!mv, "pw > A: a move of 10 changes a(w) behind her by <= 0.03 (%d off, worst %.4f)", mv, worstMove);
    printf("veil cap (1b): worst a - v in front of / on her %.2e; case boundary %.4f; pw > A move of 10 behind her %.4f\n", worstOver,
           worstCont, worstMove);
    {   // the veil on her (Simple, pitch 0, k 1, settled anchor) for the notes
        static const float kP[5] = { 650.0f, 900.0f, 1200.0f, 1500.0f, 2000.0f };
        FogCurveT c;
        for (i = 0; i < 5; ++i) {
            float tc, hh;
            FogCurveMake(0, FOG_THICK, FOGD_CLOSEST, kP[i], 0.0f, 1.0f, &c);
            tc = FogCurveAt(&c, kP[i]);
            FogCurveMake(0, FOG_HIGH, FOGD_HIGH, kP[i], 0.0f, 1.0f, &c);
            hh = FogCurveAt(&c, kP[i]);
            printf("veil on her at pw %.0f: Thick x Closest %.3f, High x High %.3f\n", kP[i], tc, hh);
        }
    }
}
// fix round 1 (Codex p1 R4): no harness compiles fog.inc against a device, so the frame's decisions are tested at the plan level:
// Fog Off / Memo Sketch take FogFrame's first return (gateLv FOG_OFF: no device call, nothing read); every later early return is
// FogFrameDraws = 0 (or no slices planned); on all of them g_fogCrv stays reset (fog.inc: g_fogCrv.on = 0 before any return), so
// the exported curve is the no-fog curve and every sprite factor is exactly 1.0f
static void TestFrameDecisions(void)
{
    int g, sp, i, ok = 1;
    FogCurveT c;
    FogPlanT p;
    for (sp = 0; sp < FOGX_N; ++sp)  // Fog Off: the first return, except Infrared Vision's lamp (v3.81 F1, as v3.84.0)
        CHECK(FogGateLevel(FOG_OFF, sp) == (sp == FOGX_IR ? FOG_LOW : FOG_OFF), "Fog Off: gate level Off (filter %d)", sp);
    CHECK(FogGate(FOG_OFF, 1, 0, 1, 0, 1, 0, 0) == FOGG_OFF && !FogGateDraws(FOGG_OFF), "the Off gate draws nothing");
    CHECK(FogFrameDraws(1.0f, 1, 1, 0, FOGG_ON), "all clear: draws");
    CHECK(!FogFrameDraws(0.0f, 1, 1, 0, FOGG_ON) && !FogFrameDraws(-0.0f / 1.0f, 1, 1, 0, FOGG_ON), "eased out (k 0): nothing");
    CHECK(!FogFrameDraws(1.0f, 0, 1, 0, FOGG_ON), "the room not drawn: nothing");
    CHECK(!FogFrameDraws(1.0f, 1, 0, 0, FOGG_ON) && !FogFrameDraws(1.0f, 1, 2, 0, FOGG_ON), "the depth probe waiting / room off: nothing");
    CHECK(!FogFrameDraws(1.0f, 1, 1, 1, FOGG_ON), "the GPU ladder off: nothing");
    for (g = 0; g < FOGG_N; ++g)
        CHECK(FogFrameDraws(1.0f, 1, 1, 0, g) == (g == FOGG_ON || FogGateSoft(g)), "gate %d: draws only ON / the soft fade (%s)", g, kFogWhy[g]);
    CHECK(!FogCurveMakeA(0, FOG_OFF, FOGD_MEDIUM, 650.0f, 650.0f, 1, 0.0f, 1.0f, &c) && !FogCurvePlan(&c, 0, &p) && p.n == 0,
          "Fog Off: no curve, no slices");
    memset(&c, 0, sizeof c);  // the reset curve every early return leaves (g_fogCrv.on = 0)
    for (i = 0; i < 400; ++i) {
        const float w = 37.5f * (float)i, a = FogCurveAt(&c, w);
        if (a != 0.0f || FogShineFactorA(a, c.on ? c.top : 0.0f) != 1.0f || FogSceneFactorA(a) != 1.0f ||
            FogShineSize(FogShineFactorA(a, 0.0f)) != 1.0f || FogShineRay(FogShineFactorA(a, 0.0f)) != 1.0f)
            ok = 0;
    }
    CHECK(ok, "every early return: the exported curve is 0 everywhere and every sprite factor is exactly 1.0f");
}
static void TestCurve(void)
{
    static const float kPitch[4] = { 0.0f, 25.0f, 45.0f, 80.0f }, kPw[5] = { 150.0f, 300.0f, 650.0f, 1200.0f, 2000.0f };
    int lv, d, st, ip, iw, sp, i, worstN = 0;
    float worstStep = 0.0f, worstBreath = 0.0f, leastRise = 1.0f, worstHalf = 0.0f, worstHalfReach = 0.0f;
    for (sp = 0; sp < FOGX_N; ++sp)
        for (lv = FOG_LOW; lv < FOG_N; ++lv)
            for (d = 0; d < FOGD_N; ++d)
                for (st = 0; st < 2; ++st)
                    for (ip = 0; ip < 4; ++ip)
                        for (iw = 0; iw < 5; ++iw) {
                            const float k = CrvK(sp, st), sn = sinf(kPitch[ip] * 3.14159265f / 180.0f), pw = kPw[iw];
                            const float top0 = st ? FogCplxTop(lv) : kFogMaxA[lv];
                            FogCurveT c, c2;
                            FogPlanT p, ph;
                            float prev = -1.0f, a, step, rise;
                            int mono = 1, inSpan = 0, rising = 1, breath = 1;
                            if (!(k > 0.0f)) {  // Spirit Vision Simple: no fog (FogGateSpirit keeps it out anyway)
                                CHECK(!FogCurveMake(st, lv, d, pw, sn, k, &c) && !c.on && FogCurveAt(&c, pw) == 0.0f &&
                                      !FogCurvePlan(&c, 0, &p) && p.n == 0, "k 0: no curve, no slices (sp %d lv %d)", sp, lv);
                                continue;
                            }
                            CHECK(FogCurveMake(st, lv, d, pw, sn, k, &c) && c.on, "a curve (sp %d lv %d d %d st %d)", sp, lv, d, st);
                            CHECK(Absf(c.top - top0 * k) < 1e-5f, "top = the Fog row's ceiling x k (sp %d lv %d st %d)", sp, lv, st);
                            CHECK(c.veil0 >= 0.0f && c.veil0 <= FOG_CRV_VEIL_MAX * k + 1e-6f && c.veil0 <= c.top && c.veil <= c.top,
                                  "veil0 <= 0.25 x k and <= top; her veil <= top");
                            CHECK(pw < FOG_ANC_MIN || pw > FOG_ANC_MAX || c.veil == c.veil0, "her depth inside the anchor's range: her veil = veil0");
                            if (sp == FOGX_THERMAL) CHECK(c.veil0 <= 0.125f + 1e-6f, "Thermal: the base veil <= 0.125 (%.3f)", c.veil0);
                            for (i = 0; i <= 600; ++i) {
                                a = FogCurveAt(&c, c.wFar * 1.3f * (float)i / 600.0f);
                                if (a < prev - 1e-6f) mono = 0;
                                prev = a;
                            }
                            CHECK(mono, "a(w) never falls (sp %d lv %d d %d st %d pitch %.0f pw %.0f)", sp, lv, d, st, kPitch[ip], pw);
                            CHECK(FogCurveAt(&c, pw) == c.veil, "a(pw) = veil exactly");
                            CHECK(FogCurveAt(&c, pw + c.B) == c.veil && FogCurveAt(&c, pw - 0.5f * c.F) == c.veil &&
                                  (pw - c.F <= 0.0f || FogCurveAt(&c, pw - c.F) == c.veil), "flat across her span [pw - F, pw + B]");
                            rise = FogCurveAt(&c, pw + c.B + c.L) - FogCurveAt(&c, pw);
                            if (pw >= FOG_ANC_MIN && pw <= FOG_ANC_MAX && rise < leastRise) leastRise = rise;
                            CHECK(pw < FOG_ANC_MIN || pw > FOG_ANC_MAX || rise > 0.05f, "a(pw + B + L) - a(pw) = %.3f > 0.05 (sp %d lv %d d %d st %d)", rise, sp, lv, d, st);
                            CHECK(FogCurvePlan(&c, 0, &p) && p.n >= FOG_CRV_N && p.n <= FOG_SLICES_MAX, "full plan: 32 .. max slices (%d)", p.n);
                            for (i = 0; i < p.n; ++i) {
                                if (p.w[i] > pw - c.F + 0.01f && p.w[i] < pw + c.B - 0.01f) inSpan = 1;
                                if (i && p.w[i] < p.w[i - 1]) rising = 0;
                            }
                            {   // the coordinator's preview: slices moved to the span's edge made a 0.148 jump; the drawn stack is FLAT
                                // across [pw - F, pw + B] (no step inside), and the curve's rise lies only before pw - F and after pw + B
                                const float w0 = pw - c.F > 0.0f ? pw - c.F + 0.02f : 0.02f, a0 = FogAlphaAt(&p, w0);
                                int flat = 1, j;
                                for (j = 0; j <= 40; ++j) {
                                    float w = w0 + (pw + c.B - w0) * (float)j / 40.0f;
                                    if (w > pw + c.B) w = pw + c.B;  // (float rounding at j = 40)
                                    if (FogAlphaAt(&p, w) != a0 || FogCurveAt(&c, w) != c.veil) flat = 0;
                                }
                                CHECK(flat, "flat veil span: drawn stack and curve constant across [pw - F, pw + B] (sp %d lv %d d %d st %d pitch %.0f pw %.0f)",
                                      sp, lv, d, st, kPitch[ip], pw);
                            }
                            CHECK(!inSpan, "no slice inside her span (sp %d lv %d d %d st %d pitch %.0f pw %.0f)", sp, lv, d, st, kPitch[ip], pw);
                            CHECK(rising, "the slices' depths rise");
                            step = FogStepMax(&p);
                            if (step > worstStep) worstStep = step, worstN = p.n;
                            CHECK(step <= 0.03f, "largest drawn step %.4f <= 0.03 (sp %d lv %d d %d st %d pitch %.0f pw %.0f, n %d)", step, sp, lv,
                                  d, st, kPitch[ip], pw, p.n);
                            CHECK(Absf(FogAlphaAt(&p, pw) - c.veil) <= 0.03f, "the drawn stack at her = veil within one step");
                            CHECK(FogCurvePlan(&c, 1, &ph) && ph.n == FOG_CRV_N_HALF, "the GPU ladder's half level: 24 slices");
                            {   // fix round 1 (Codex p1 R2): the half level's largest drawn step, over the same grid; its stack still
                                // reaches the far alpha; no slice inside her span there either
                                const float sh = FogStepMax(&ph), reach = Absf(FogAlphaAt(&ph, c.wFar * 1.3f) - c.aFar);
                                int inH = 0;
                                if (sh > worstHalf) worstHalf = sh;
                                if (reach > worstHalfReach) worstHalfReach = reach;
                                for (i = 0; i < ph.n; ++i)
                                    if (ph.w[i] > pw - c.F + 0.01f && ph.w[i] < pw + c.B - 0.01f) inH = 1;
                                CHECK(sh <= 0.045f, "half level: largest drawn step %.4f <= 0.045 (sp %d lv %d d %d st %d pitch %.0f pw %.0f)", sh, sp,
                                      lv, d, st, kPitch[ip], pw);
                                CHECK(reach <= 0.045f, "half level: the stack reaches the far alpha within a step (%.4f)", reach);
                                CHECK(!inH, "half level: no slice inside her span (pw %.0f pitch %.0f)", pw, kPitch[ip]);
                            }
                            FogCurveMake(st, lv, d, pw + 10.0f, sn, k, &c2);
                            for (i = 0; i <= 400; ++i) {
                                const float w = c.wFar * 1.3f * (float)i / 400.0f, db = Absf(FogCurveAt(&c2, w) - FogCurveAt(&c, w));
                                if (db > worstBreath) worstBreath = db;
                                if (db > 0.03f) breath = 0;
                            }
                            CHECK(breath, "breathing: |a(w; pw + 10) - a(w; pw)| <= 0.03 (sp %d lv %d d %d st %d pitch %.0f pw %.0f)", sp, lv, d, st,
                                  kPitch[ip], pw);
                        }
    printf("curve: worst drawn step %.4f (n %d), worst breathing %.4f, least rise behind her %.3f; half level (%d): worst step %.4f, "
           "worst far reach %.4f\n", worstStep, worstN, worstBreath, leastRise, FOG_CRV_N_HALF, worstHalf, worstHalfReach);
    TestCurveOld();
    TestAnchorSeq();
    TestFrameDecisions();
    TestVeilCap();
    {   // Fog Off: no curve, nothing planned, FogFrameAlphaAt's source gives 0 (fog.inc resets g_fogCrv every frame)
        FogCurveT c;
        FogPlanT p;
        CHECK(!FogCurveMake(0, FOG_OFF, FOGD_MEDIUM, 650.0f, 0.0f, 1.0f, &c) && !c.on, "Fog Off: no curve");
        CHECK(!FogCurvePlan(&c, 0, &p) && p.n == 0, "Fog Off: nothing drawn");
        for (i = 0; i < 50; ++i) CHECK(FogCurveAt(&c, 100.0f * (float)i) == 0.0f, "Fog Off: alpha 0 at every depth");
        CHECK(FogCurveAt(NULL, 500.0f) == 0.0f, "no curve: 0");
        memset(&c, 0, sizeof c);
        CHECK(FogCurveAt(&c, 500.0f) == 0.0f, "a reset curve (g_fogCrv.on = 0): 0");
        CHECK(!FogCurveMake(1, FOG_THICK, FOGD_CLOSEST, 650.0f, 0.0f, 0.0f, &c), "k 0 (eased out): no curve");
    }
    {   // a camera at her shoulder: almost no veil; her depth missing: the fallback
        FogCurveT c;
        FogCurveMake(0, FOG_THICK, FOGD_CLOSEST, 150.0f, 0.0f, 1.0f, &c);
        CHECK(c.veil < 0.02f, "camera at her shoulder (pw 150): veil %.3f ~ 0", c.veil);
        FogCurveMake(0, FOG_THICK, FOGD_CLOSEST, 0.0f, 0.0f, 1.0f, &c);
        CHECK(c.pw == FOG_PW_FALLBACK, "no depth: pw = the fallback 650");
        FogCurveMake(0, FOG_THICK, FOGD_CLOSEST, 2000.0f, 0.0f, 1.0f, &c);
        CHECK(Absf(c.veil0 - FOG_CRV_VEIL_MAX) < 1e-5f && Absf(c.veil - 2.0f * c.veil0) < 1e-5f,
              "Thick x Closest far away (2000): the fog on her = vCap = 2 x 0.25 (%.3f, %.3f)", c.veil0, c.veil);
        CHECK(!c.pl || c.pw == 2000.0f, "far away: her plateau at her real depth");
        FogCurveMake(0, FOG_THICK, FOGD_CLOSEST, 0.0f, 0.0f, 1.0f, &c);
        CHECK(!c.pl && c.A == FOG_PW_FALLBACK && FogCurveAt(&c, 1000.0f) == FogCurveBase(&c, 1000.0f, 0), "no player: anchor 650, no plateau");
    }
    {   // the anchor (fix round 1 R1; replaces v3.84.1's FogPwEase)
        float e = FogAnchorStep(0.0f, 650.0f, 1.0f / 30.0f);
        CHECK(e == 650.0f, "first fog frame: the anchor on its target at once");
        CHECK(FogAnchorStep(0.0f, 200.0f, 0.0f) == FOG_ANC_MIN && FogAnchorStep(0.0f, 9000.0f, 0.0f) == FOG_ANC_MAX, "target clamped 450 .. 900");
        CHECK(FogAnchorStep(0.0f, 0.0f, 0.0f) == FOG_PW_FALLBACK && FogAnchorStep(650.0f, -1.0f, 1.0f) == FOG_PW_FALLBACK, "no player: 650");
        CHECK(Absf(FogAnchorStep(650.0f, 900.0f, 1.0f / 30.0f) - 652.0f) < 1e-4f && Absf(FogAnchorStep(650.0f, 450.0f, 1.0f / 60.0f) - 649.0f) < 1e-4f,
              "60 units a second at 30 / 60 fps, no snap on a large change (a camera cut)");
        CHECK(Absf(FogAnchorStep(650.0f, 900.0f, 5.0f) - 656.0f) < 1e-4f, "a long frame is clamped to 0.1 s");
        CHECK(FogAnchorStep(650.0f, 651.0f, 1.0f / 30.0f) == 651.0f, "within one step: on the target exactly");
    }
    {   // In Cutscenes: a translation of the curve and its slices
        FogCurveT c, c0;
        FogPlanT p, p0;
        FogCurveMake(0, FOG_HIGH, FOGD_HIGH, 650.0f, 0.0f, 0.75f, &c);
        FogCurvePlan(&c, 0, &p);
        c0 = c, p0 = p;
        FogCurveCutShift(&c, &p, 600.0f, 0.5f);
        CHECK(Absf(c.wOff - 300.0f) < 1e-3f && Absf(p.w[0] - p0.w[0] - 300.0f) < 1e-3f && Absf(p.start - p0.start - 300.0f) < 1e-3f,
              "the cut-scene rule moves everything out by minStart x t");
        CHECK(Absf(FogCurveAt(&c, 1000.0f) - FogCurveAt(&c0, 700.0f)) < 1e-6f && FogCurveAt(&c, 250.0f) == 0.0f, "the shape is kept");
        FogCurveCutShift(&c, &p, 600.0f, 0.5f);
        CHECK(Absf(c.wOff - 300.0f) < 1e-3f, "idempotent for the same t");
    }
    {   // Complex: the same curve with its higher top; the noise (0.56 .. 1 per layer) only thins each slice (cap as today)
        FogCurveT c;
        FogPlanT p;
        FogCurveMake(1, FOG_HIGH, FOGD_MEDIUM, 650.0f, 0.0f, 1.0f, &c);
        FogCurvePlan(&c, 0, &p);
        CHECK(Absf(c.top - FogCplxTop(FOG_HIGH)) < 1e-6f, "Complex: top = FogCplxTop");
        CHECK(FogCplxAlphaAt(&p, 1e9f, 1.0f) == FogAlphaAt(&p, 1e9f) && FogCplxAlphaAt(&p, 1e9f, 0.56f) < FogAlphaAt(&p, 1e9f),
              "Complex: noise 1 = the plan, less thins it");
        CHECK(kFogCplxWind[1][0] * kFogCplxWind[0][0] + kFogCplxWind[1][1] * kFogCplxWind[0][1] == 0.0f &&
              Absf(sqrtf(kFogCplxWind[1][0] * kFogCplxWind[1][0] + kFogCplxWind[1][1] * kFogCplxWind[1][1]) * 2.0f -
                   sqrtf(kFogCplxWind[0][0] * kFogCplxWind[0][0] + kFogCplxWind[0][1] * kFogCplxWind[0][1])) < 1e-4f,
              "Complex: the second drift layer crosses the first at half its speed");
    }
    {   // Ground Fog keeps its height factor on the new slices (FogGroundA on each slice's b8)
        FogCurveT c;
        FogPlanT p;
        FogCurveMake(0, FOG_HIGH, FOGD_HIGH, 650.0f, 0.0f, 1.0f, &c);
        FogCurvePlan(&c, 0, &p);
        for (i = 0; i < p.n; ++i)
            CHECK(FogGroundA(p.b8[i], FogGroundK(FOG_GR_HIGH, 0.0f)) >= p.b8[i] && FogGroundA(p.b8[i], FogGroundK(FOG_GR_OFF, 0.0f)) == p.b8[i],
                  "Ground Fog: thicker at the floor, Off = the slice's own alpha (slice %d)", i);
    }
}
int main(void)
{
    TestCurve();
    TestCplxAdds();
    TestGround();
    TestCut();
    TestMaskBox();
    TestEven24();
    TestDebug();
    TestMask();
    TestRamp();
    TestLevels();
    TestDensity();
    TestPlayerGuard();
    TestColour();
    TestGate();
    TestEase();
    TestAtOnce();    // v3.88 G
    TestFlatRoom();  // v3.88 G
    TestDepth();
    TestBanding();
    TestScatter();
    TestComplex();
    TestIrLamp();
    printf("fog_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
