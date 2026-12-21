// foglit_sim_test.c - v3.84 GRID: the light grid under the fog and the lamp-lit fog (src\foglit_sim.h).
// Build and run: test\build_foglit_test.cmd
#include <stdio.h>
#include <string.h>
#include "../src/foglit_sim.h"

static int g_n, g_fail;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static int Ch(unsigned rgb, int ch) { return (int)(rgb >> (16 - 8 * ch) & 255u); }
static const unsigned kBases[] = { 0x000000u, 0x0A0A0Au, 0x787878u, 0xD8D8D8u, 0xFFFFFFu, 0x6A2420u, 0x10141Cu, 0x808080u, 0x2A2A2Au };
#define NB (int)(sizeof kBases / sizeof kBases[0])

static void TestDim(void)
{
    int b, nr;
    float a;
    CHECK(FogGridDim(0.0f, 1) == 1.0f && FogGridDim(0.0f, 0) == 1.0f, "no fog: the game's grid");
    CHECK(FogGridDim(-1.0f, 1) == 1.0f, "negative alpha: the game's grid");
    for (b = 0; b < 256; ++b) CHECK(FogGridScaleByte((unsigned char)b, 1.0f) == b, "m 1: byte %d exactly", b);
    for (b = 0; b < 256; ++b) CHECK(FogGridScaleByte((unsigned char)b, 0.0f) == 0, "m 0: byte %d -> 0", b);
    for (nr = 0; nr < 2; ++nr) {
        float prev = 2.0f;
        for (a = 0.0f; a <= 1.0001f; a += 0.01f) {
            const float m = FogGridDim(a, nr);
            CHECK(m >= 0.0f && m <= 1.0f, "dim in range");
            CHECK(m <= prev + 1e-6f, "thicker fog never dims less (a %.2f)", a);
            prev = m;
        }
    }
    CHECK(FogGridDim(0.96f, 1) < 0.05f, "Thick leaves under 5 %% of the glow");
    CHECK(FogGridDim(0.25f, 1) > 0.7f, "Low keeps most of it");
    for (b = 0; b < 256; ++b) CHECK(FogGridScaleByte((unsigned char)b, 0.5f) <= b, "dimming never brightens");
}

static void TestColour(void)
{
    int i, s, sp, ch, li;
    const float Z[3] = { 0, 0, 0 };
    for (i = 0; i < NB; ++i)
        for (sp = 0; sp < FOGX_N; ++sp)
            for (li = 0; li <= 10; ++li) {
                const float L[3] = { li / 10.0f, li / 12.0f, li / 15.0f };
                CHECK(FogLitColour(kBases[i], L, FOGS_OFF, sp, 0) == kBases[i], "Off = base exactly");
                for (s = 0; s < FOGS_N; ++s) {
                    CHECK(FogLitColour(kBases[i], L, s, sp, 1) == kBases[i], "FogDebug = base (plain hues)");
                    CHECK(FogLitColour(kBases[i], Z, s, sp, 0) == kBases[i], "no light = base");
                    if (sp == FOGX_THERMAL || sp == FOGX_SPIRIT)
                        CHECK(FogLitColour(kBases[i], L, s, sp, 0) == kBases[i], "Thermal / Spirit: no lamp term");
                    for (ch = 0; ch < 3; ++ch)
                        CHECK(Ch(FogLitColour(kBases[i], L, s, sp, 0), ch) >= Ch(kBases[i], ch), "the light never darkens");
                }
                for (ch = 0; ch < 3; ++ch)
                    CHECK(Ch(FogLitColour(kBases[i], L, FOGS_HIGH, sp, 0), ch) >= Ch(FogLitColour(kBases[i], L, FOGS_LOW, sp, 0), ch),
                          "High >= Low");
            }
    {   // black fog glows round a lamp; white fog stays white; levels and filters scale the term
        const float L[3] = { 0.5f, 0.5f, 0.5f };
        const unsigned lo = FogLitColour(0x0A0A0Au, L, FOGS_LOW, FOGX_NONE, 0), hi = FogLitColour(0x0A0A0Au, L, FOGS_HIGH, FOGX_NONE, 0);
        const unsigned nv = FogLitColour(0x0A0A0Au, L, FOGS_HIGH, FOGX_NV, 0), ir = FogLitColour(0x0A0A0Au, L, FOGS_HIGH, FOGX_IR, 0);
        CHECK(Ch(lo, 0) > 40 && Ch(hi, 0) > Ch(lo, 0) + 30, "black fog: Low glows a little (%d), High brightly (%d)", Ch(lo, 0), Ch(hi, 0));
        CHECK(Ch(nv, 0) < Ch(hi, 0) && Ch(nv, 0) > 10, "Night Vision: k x 0.6 (%d)", Ch(nv, 0));
        CHECK(Ch(ir, 0) < Ch(hi, 0) && Ch(ir, 0) > 10, "Infrared: k x 0.5 (%d)", Ch(ir, 0));
        CHECK(FogLitColour(0xFFFFFFu, L, FOGS_HIGH, FOGX_NONE, 0) == 0xFFFFFFu, "white stays white");
    }
    {   // Night Vision: a red lamp lights the grey fog in the fog's own (grey) hue
        const float L[3] = { 1.0f, 0.0f, 0.0f };
        const unsigned c = FogLitColour(0x808080u, L, FOGS_HIGH, FOGX_NV, 0);
        CHECK(Ch(c, 0) == Ch(c, 1) && Ch(c, 1) == Ch(c, 2) && Ch(c, 0) > 0x80, "NV: the fog's hue (%06X)", c);
    }
    {   // saturation: the brightest light on the darkest fog never wraps
        const float L[3] = { 1.0f, 1.0f, 1.0f };
        for (sp = 0; sp < FOGX_N; ++sp) {
            const unsigned c = FogLitColour(0u, L, FOGS_HIGH, sp, 0);
            CHECK(c <= 0xFFFFFFu, "in range");
        }
    }
    CHECK(FogLitK(FOGS_HIGH, FOGX_NV, 0) == kFogLitK[FOGS_HIGH] * 0.6f, "NV k x 0.6");
    CHECK(FogLitK(FOGS_HIGH, FOGX_IR, 0) == kFogLitK[FOGS_HIGH] * 0.5f, "IR k x 0.5");
    CHECK(FogLitK(FOGS_LOW, FOGX_THERMAL, 0) == 0.0f && FogLitK(FOGS_HIGH, FOGX_SPIRIT, 0) == 0.0f, "Thermal / Spirit 0");
    CHECK(FogLitK(7, FOGX_NONE, 0) == 0.0f && FogLitK(-1, FOGX_NONE, 0) == 0.0f, "a bad level: 0");
}

static void TestSample(void)
{
    static FogGridCopyT g;
    int c, r, j, ch;
    float L[3];
    memset(&g, 0, sizeof g);
    for (c = 0; c < FOG_GRID_COLS; ++c)
        for (r = 0; r < FOG_GRID_ROWS; ++r) {
            FogLitSample(&g, c, r, L);
            CHECK(L[0] == 0.0f && L[1] == 0.0f && L[2] == 0.0f, "dark grid: no light");
        }
    // one lit cell (column 8, row 5): light only in column 8, near rows 4 .. 6 of the fog grid, peak there
    g.near_[8 * FOG_GRID_ROWS + 5][0] = 200, g.near_[8 * FOG_GRID_ROWS + 5][1] = 180, g.near_[8 * FOG_GRID_ROWS + 5][2] = 150;
    {
        float best = 0.0f;
        for (c = 0; c < FOG_GRID_COLS; ++c)
            for (r = 0; r < FOG_GRID_ROWS; ++r) {
                FogLitSample(&g, c, r, L);
                if (c != 8) CHECK(L[0] == 0.0f, "other columns dark (c %d r %d)", c, r);
                for (ch = 0; ch < 3; ++ch) CHECK(L[ch] >= 0.0f && L[ch] <= 1.0f, "in range");
                if (L[0] > best) best = L[0];
            }
        CHECK(best > 0.5f, "the lamp's cell lights its vertex (%.2f)", best);
    }
    for (c = 0; c < FOG_GRID_COLS; ++c)
        for (r = 0; r < FOG_GRID_ROWS; ++r) {
            const float jf = FogGridRowAt(c, r);
            CHECK(jf >= 0.0f && jf <= (float)(FOG_GRID_ROWS - 1), "row in range");
            if (r) CHECK(jf >= FogGridRowAt(c, r - 1), "rows rise down the screen");
        }
    // a uniform grid gives that light everywhere (both sums weighted, clamped)
    for (j = 0; j < FOG_GRID_N; ++j)
        for (ch = 0; ch < 3; ++ch) g.near_[j][ch] = 100, g.far_[j][ch] = 50;
    FogLitSample(&g, 3, 7, L);
    CHECK(L[0] > (FOG_LIT_W_NEAR * 100 + FOG_LIT_W_FAR * 50) / 255.0f - 1e-4f &&
          L[0] < (FOG_LIT_W_NEAR * 100 + FOG_LIT_W_FAR * 50) / 255.0f + 1e-4f, "uniform: %.4f", L[0]);
    FogLitSample(&g, -5, 99, L);
    CHECK(L[0] > 0.0f, "out-of-range vertex clamps");
}

static void TestMisc(void)
{
    CHECK(FogGridPtrOk(FOG_GRID_STOCK_PTR), "the stock base 006A7D90");
    CHECK(!FogGridPtrOk(0) && !FogGridPtrOk(0x1000) && !FogGridPtrOk(0x6A7D91) && !FogGridPtrOk(0x80000000ul), "bad bases");
    CHECK(FogLitFresh(1, 10, 11) && FogLitFresh(1, 10, 12) && !FogLitFresh(1, 10, 13) && !FogLitFresh(0, 10, 11), "age");
    CHECK(FogLitFresh(1, 0xFFFFFFFFu, 1), "wrap");
    CHECK(FOG_GRID_N == 204 && FOG_GRID_REC == 0x30 && FOG_GRID_RGB1 == 0x20 && FOG_GRID_RGB0 == 0x24, "layout");
}

static void TestFix1(void)  // v3.84 FIX1 F4 / F6 / F8
{
    FogGridArmT a;
    int f;
    CHECK(!FogGridPtrOk(0x6A7D94) && !FogGridPtrOk(0x00800000) && !FogGridPtrOk(0x01000000) && FogGridPtrOk(0x006A7D90),
          "F6: only the stock records' base");
    CHECK(FogLitWhy(0, 0.35f, 1, 1, 8) == 0, "F4: lit (Simple or Complex: no Complex reason any more)");
    CHECK(FogLitWhy(1, 0.35f, 1, 1, 8) == 1 && FogLitWhy(0, 0.0f, 1, 1, 8) == 2 && FogLitWhy(0, 0.35f, 0, 1, 8) == 3 &&
          FogLitWhy(0, 0.35f, 1, 0, 8) == 4 && FogLitWhy(0, 0.35f, 1, 1, 0) == 6, "F4: each reason");
    for (f = 0; f < 64; ++f) CHECK(FogLitWhy(f & 1, (f & 2) ? 0.5f : 0.0f, f >> 2 & 1, f >> 3 & 1, (f >> 4 & 1) * 4) != 5 &&
                                   FogLitWhy(f & 1, (f & 2) ? 0.5f : 0.0f, f >> 2 & 1, f >> 3 & 1, (f >> 4 & 1) * 4) < FOG_LITW_N, "F4: range");
    // F8: the arm (frame = g_fxFrame; visit = the 0x4EFBCA hook's entry; set = the fog drew; take = 0x433F00's tail)
    FogArmVisit(&a); FogArmSet(&a, 10);
    CHECK(FogArmTake(&a, 10) == 1 && FogArmTake(&a, 10) == 0, "F8: once per frame (a second call in the same frame: no dim)");
    FogArmVisit(&a); CHECK(FogArmTake(&a, 11) == 0, "F8: fog did not draw this pass (Fog switched Off, pause, menu): no dim");
    FogArmVisit(&a); FogArmSet(&a, 12); /* 0x4EFBDC skipped in frame 12 */ FogArmVisit(&a);
    CHECK(FogArmTake(&a, 12) == 0, "F8: armed pass whose grid call was skipped; the next pass (same g_fxFrame) did not draw: no dim");
    FogArmVisit(&a); FogArmSet(&a, 13);
    CHECK(FogArmTake(&a, 14) == 0, "F8: armed in frame 13, grid call in 14 (no pass of 0x4EFBCA between): no dim");
    FogArmVisit(&a); FogArmSet(&a, -1); CHECK(FogArmTake(&a, -1) == 0, "F8: -1 never arms (g_fxFrame skips -1)");
    a.frame = 20; FogArmVisit(&a); CHECK(FogArmTake(&a, 20) == 0, "F8: level load / first frame: a visit clears any old arm");
}
static float Absf(float x) { return x < 0.0f ? -x : x; }
// v3.84.1 CORE (PLAN_3841 Revision 1 F6): the grid dimmed by depth, a near and a far lamp; Scatter capped per level and filter
static void TestCore(void)
{
    int lv, d, st, sp, i, ch, s;
    float mN, mF;
    FogGridFactors(NULL, 0.0f, 0.0f, &mN, &mF);
    CHECK(mN == 1.0f && mF == 1.0f, "no fog (Fog Off, or not drawn this frame): the game's grid exactly");
    {
        FogCurveT c;
        memset(&c, 0, sizeof c);
        FogGridFactors(&c, 0.0f, 0.0f, &mN, &mF);
        CHECK(mN == 1.0f && mF == 1.0f, "a reset curve: the game's grid exactly");
        FogGridFactors(&c, 0.1f, 0.9f, &mN, &mF);
        CHECK(Absf(mN - 0.9f) < 1e-5f && Absf(mF - 0.1f) < 1e-5f, "Infrared Vision's lamp alone counts at its depths");
    }
    for (sp = 0; sp < FOGX_N; ++sp)
        for (lv = FOG_LOW; lv < FOG_N; ++lv)
            for (d = 0; d < FOGD_N; ++d)
                for (st = 0; st < 2; ++st) {
                    const float k = sp == FOGX_NONE ? 1.0f : st ? FogCplxSpecK(sp) : kFogSpecK[sp];
                    FogCurveT c;
                    unsigned char nearB, farB;
                    if (!FogCurveMake(st, lv, d, 650.0f, 0.0f, k, &c)) continue;
                    FogGridFactors(&c, 0.0f, 0.0f, &mN, &mF);
                    CHECK(Absf(mN - (1.0f - c.veil)) < 1e-5f, "near sum x (1 - veil) (sp %d lv %d d %d st %d)", sp, lv, d, st);
                    CHECK(mN >= 0.75f - 1e-5f, "near glow at most 25 %% dimmer than Fog Off (%.3f)", mN);
                    CHECK(Absf(mF - (1.0f - FogCurveAt(&c, c.pw + c.B + 2.0f * c.L))) < 1e-5f && mF <= mN, "far sum x (1 - a(pw + B + 2 L))");
                    nearB = FogGridScaleByte(200, mN), farB = FogGridScaleByte(200, mF);  // a lamp beside her, one across the room
                    CHECK(nearB >= 149 && farB <= nearB, "a near lamp keeps its glow (%d), a far one sinks into the fog (%d)", nearB, farB);
                    if (lv == FOG_THICK && sp == FOGX_NONE) CHECK(farB < 40, "Thick: a far lamp's glow mostly covered (%d)", farB);
                }
    for (s = 0; s < FOGS_N; ++s)
        for (sp = 0; sp < FOGX_N; ++sp)
            for (i = 0; i < NB; ++i) {
                static const float L[3] = { 1.0f, 1.0f, 1.0f };
                const float cap = s == FOGS_OFF ? 0.0f : (kFogLitCap[s] < kFogLitSpecCap[sp] ? kFogLitCap[s] : kFogLitSpecCap[sp]);
                const unsigned o = FogLitColour(kBases[i], L, s, sp, 0);
                if (s == FOGS_OFF) CHECK(o == kBases[i], "Scatter Off: the fog colour exactly (no light shows through)");
                for (ch = 0; ch < 3; ++ch) {
                    const float b = (float)Ch(kBases[i], ch);
                    CHECK((float)Ch(o, ch) <= b + (255.0f - b) * cap + 1.0f, "lit <= fog + (white - fog) x cap (s %d sp %d base %06X ch %d)", s,
                          sp, kBases[i], ch);
                }
            }
    {
        static const float L[3] = { 1.0f, 1.0f, 1.0f };
        CHECK(Ch(FogLitColour(0x0A0A0Au, L, FOGS_HIGH, FOGX_NONE, 0), 0) >= 215 && Ch(FogLitColour(0x0A0A0Au, L, FOGS_HIGH, FOGX_NONE, 0), 0) <= 219,
              "High: a bright lamp lifts dark fog to 0.85 of white");
        CHECK(Ch(FogLitColour(0x0A0A0Au, L, FOGS_LOW, FOGX_NONE, 0), 0) <= 158, "Low: at most 0.6 of the way to white");
        CHECK(Ch(FogLitColour(0x0A0A0Au, L, FOGS_HIGH, FOGX_NV, 0), 0) <= 134, "Night Vision: at most 0.5");
    }
}
int main(void)
{
    TestCore();
    TestFix1();
    TestDim();
    TestColour();
    TestSample();
    TestMisc();
    printf("foglit_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
