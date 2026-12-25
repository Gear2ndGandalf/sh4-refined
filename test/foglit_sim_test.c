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
        CHECK(Ch(lo, 0) > 25 && Ch(hi, 0) > Ch(lo, 0) + 25, "black fog: Low glows a little (%d), High clearly (%d)", Ch(lo, 0), Ch(hi, 0));  // v3.86 LT: was 40 / 30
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
                    // v3.86 LT: the fallback's near depth is 1500, not hers: the near sum takes lamps up to 3098 units away
                    CHECK(Absf(mN - (1.0f - FogCurveAt(&c, 1500.0f))) < 1e-5f && mN < 1.0f - c.veil, "near sum x (1 - a(1500)) (sp %d lv %d d %d st %d)",
                          sp, lv, d, st);
                    CHECK(Absf(mF - (1.0f - FogCurveAt(&c, FogSumFarW(&c)))) < 1e-5f && mF <= mN && FogSumFarW(&c) >= c.pw + c.B + 2.0f * c.L,
                          "far sum x (1 - a(at least pw + B + 2 L))");
                    nearB = FogGridScaleByte(200, mN), farB = FogGridScaleByte(200, mF);  // a lamp beside her, one across the room
                    CHECK(farB <= nearB, "the far sum never stays brighter than the near one (%d, %d)", nearB, farB);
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
        // v3.86 LT: the caps 0.30 / 0.50 (were 0.60 / 0.85) are approached, not reached: a soft glow
        CHECK(Ch(FogLitColour(0x0A0A0Au, L, FOGS_HIGH, FOGX_NONE, 0), 0) >= 90 && Ch(FogLitColour(0x0A0A0Au, L, FOGS_HIGH, FOGX_NONE, 0), 0) <= 132,
              "High: the brightest light lifts dark fog less than half way to white (%d)", Ch(FogLitColour(0x0A0A0Au, L, FOGS_HIGH, FOGX_NONE, 0), 0));
        CHECK(Ch(FogLitColour(0x0A0A0Au, L, FOGS_LOW, FOGX_NONE, 0), 0) <= 83, "Low: at most 0.3 of the way to white");
        CHECK(Ch(FogLitColour(0x0A0A0Au, L, FOGS_HIGH, FOGX_NV, 0), 0) <= 132, "Night Vision: at most 0.5");
    }
}
// ---------------------------------------------------------------- v3.86 LT: each lamp by its depth
// the game's own numbers (0x433550 / 0x433910, a port for this test only): the weight of a lamp for one screen point, the sums' byte
static float GridWeight(float cross, int near_, float len)
{
    const float range = near_ ? 1200.0f : 4000.0f, a = len > range ? range / len : 1.0f, att = near_ ? a * a - 0.15f : a + 0.5f;
    const float t = 1.0f - 1.5f * cross * (len / range + 1.0f);
    float w;
    if (!(att > 0.0f) || !(t > 0.0f)) return 0.0f;
    w = t * t * att;
    return w < 1.0f ? w : 1.0f;
}
static float GridByte(float sum) { const float b = 80.0f * sqrtf(sum > 0.0f ? sum : 0.0f); return b < 230.0f ? b : 230.0f; }
static void TestLamp(void)
{
    int lv, d, st, sp, i, near_;
    CHECK(FogLampT(NULL, NULL, 900.0f) == 1.0f && FogLampK(1.0f) == 1.0f, "no fog this frame: exactly 1");
    {
        FogCurveT c;
        FogPlanT ir;
        memset(&c, 0, sizeof c), memset(&ir, 0, sizeof ir);
        CHECK(FogLampT(&c, &ir, 5000.0f) == 1.0f, "a reset curve and an empty lamp plan: exactly 1");
    }
    for (sp = 0; sp < FOGX_N; ++sp)
        for (lv = FOG_LOW; lv < FOG_N; ++lv)
            for (d = 0; d < FOGD_N; ++d)
                for (st = 0; st < 2; ++st) {
                    const float k = sp == FOGX_NONE ? 1.0f : st ? FogCplxSpecK(sp) : kFogSpecK[sp];
                    float w, prev = 1.0f;
                    FogCurveT c;
                    FogPlanT ir;
                    if (!FogCurveMake(st, lv, d, 650.0f, 0.0f, k, &c)) continue;
                    for (w = 0.0f; w < 12000.0f; w += 50.0f) {
                        const float T = FogLampT(&c, NULL, w);
                        CHECK(Absf(T - (1.0f - FogCurveAt(&c, w))) < 1e-6f && T >= 0.0f && T <= 1.0f, "T = 1 - a(w)");
                        CHECK(T <= prev + 1e-6f, "a farther lamp is never brighter (sp %d lv %d d %d w %.0f)", sp, lv, d, w);
                        prev = T;
                    }
                    CHECK(FogLampT(&c, NULL, c.pw) >= 0.75f - 1e-5f, "a lamp beside her keeps three quarters (%.3f)", FogLampT(&c, NULL, c.pw));
                    if (sp == FOGX_NONE && lv == FOG_THICK) CHECK(FogLampT(&c, NULL, 12000.0f) < 0.05f, "Thick: a far lamp is gone (%.3f)", prev);
                    if (sp == FOGX_IR && FogIrLampPlan(650.0f, 1.0f, 16, &ir))
                        for (w = 200.0f; w < 6000.0f; w += 200.0f)
                            CHECK(Absf(FogLampT(&c, &ir, w) - (1.0f - FogCurveAt(&c, w)) * (1.0f - FogAlphaAt(&ir, w))) < 1e-6f &&
                                  Absf(FogLampT(NULL, &ir, w) - (1.0f - FogAlphaAt(&ir, w))) < 1e-6f, "Infrared Vision: both layers, or its own alone");
                }
    // the depth: the planar one, but never less than 0.6 x the distance (a lamp beside or behind the screen)
    CHECK(FogLampW(900.0f, 1000.0f) == 900.0f && FogLampW(100.0f, 1000.0f) == 600.0f && FogLampW(-500.0f, 1000.0f) == 600.0f, "the 0.6 rule");
    {   // the distance from a view matrix: turned 30 degrees about y, moved, and the same x a scale of 2
        const float s = 0.5f, co = 0.8660254f, eye[3] = { 100.0f, -50.0f, 2000.0f }, p[3] = { 400.0f, -450.0f, 3200.0f };
        float V[16], len;
        int q;
        for (q = 1; q <= 2; ++q) {
            const float R[9] = { co, 0, s, 0, 1, 0, -s, 0, co };
            memset(V, 0, sizeof V);
            for (i = 0; i < 9; ++i) V[i / 3 * 4 + i % 3] = R[i] * (float)q;
            for (i = 0; i < 3; ++i) V[12 + i] = -(eye[0] * V[i] + eye[1] * V[4 + i] + eye[2] * V[8 + i]);
            V[15] = 1.0f;
            len = FogLampLen(V, p);
            CHECK(Absf(len - 1300.0f) < 0.5f, "300, 400, 1200: 1300 units (%.2f, scale %d)", len, q);
        }
        memset(V, 0, sizeof V);
        CHECK(FogLampLen(V, p) < 0.0f, "no matrix: not usable");
        V[5] = 1.0f, V[12] = (float)(1e30 * 1e30);
        CHECK(FogLampLen(V, p) < 0.0f, "not a number: not usable");
    }
    // the fact the bug came from: the near sum (range 1200) takes a lamp up to 1200 / sqrt(0.15) = 3098 units away
    CHECK(GridWeight(0.0f, 1, 3000.0f) > 0.0f && GridWeight(0.0f, 1, 3100.0f) == 0.0f, "the near sum ends at 3098");
    CHECK(GridWeight(0.0f, 0, 9000.0f) > 0.5f, "the far sum never ends");
    for (near_ = 0; near_ < 2; ++near_)
        for (i = 1; i <= 25; ++i) {  // colour x T^2 = glow x T
            const float T = (float)i / 25.0f, w = GridWeight(0.05f, near_, 1500.0f), b = GridByte(1.0f * w), bt = GridByte(1.0f * FogLampK(T) * w);
            CHECK(Absf(bt - T * b) <= 1.0f, "the byte x T (%.2f: %.1f, %.1f)", T, bt, T * b);
        }
    {   // the user's rows (Thick, Closest, Complex): a near and a far lamp on one ray: the near one stays, the far one goes
        FogCurveT c;
        float n0, f0, both, only;
        CHECK(FogCurveMake(1, FOG_THICK, FOGD_N - 1, 650.0f, 0.0f, 1.0f, &c), "the curve");
        n0 = GridWeight(0.0f, 1, 700.0f), f0 = 2.5f * GridWeight(0.0f, 1, 2500.0f);
        only = GridByte(n0 * FogLampK(FogLampT(&c, NULL, 700.0f)));
        both = GridByte(n0 * FogLampK(FogLampT(&c, NULL, 700.0f)) + f0 * FogLampK(FogLampT(&c, NULL, 2500.0f)));
        CHECK(GridByte(f0) > 30.0f && GridByte(f0 * FogLampK(FogLampT(&c, NULL, 2500.0f))) < 1.5f, "the far lamp: %.0f before, %.1f now", GridByte(f0),
              GridByte(f0 * FogLampK(FogLampT(&c, NULL, 2500.0f))));
        CHECK(only > 0.7f * GridByte(n0) && Absf(both - only) < 0.5f, "the near lamp keeps its glow (%.0f of %.0f)", only, GridByte(n0));
    }
    {   // the room line's numbers
        FogLampStatT s;
        s.n = 0;
        FogLampStat(&s, 900.0f, 0.7f), FogLampStat(&s, 2500.0f, 0.1f), FogLampStat(&s, 600.0f, 0.75f);
        CHECK(s.n == 3 && s.wMin == 600.0f && s.wMax == 2500.0f && s.tMin == 0.1f, "the room's lamps");
    }
}
static void TestLit386(void)  // v3.86 LT: Scatter: the albedo, the soft cap, the ceiling
{
    int i, li, s, sp, ch;
    CHECK(Absf(FogLitAlbedo(0x0A0A0Au) - 0.493f) < 0.002f && FogLitAlbedo(0x808080u) == 1.0f && FogLitAlbedo(0xD8D8D8u) == 1.0f, "Black 0.49, Grey / White 1");
    for (i = 0; i < FOGC_N; ++i) if (i != FOGC_WORLD) CHECK(FogLitAlbedo(kFogColRgb[i]) >= 0.45f && FogLitAlbedo(kFogColRgb[i]) <= 1.0f, "in range (colour %d)", i);
    CHECK(FogLitAlbedo(kFogColRgb[FOGC_BLACK]) < FogLitAlbedo(kFogColRgb[FOGC_RED]) && FogLitAlbedo(kFogColRgb[FOGC_RED]) < FogLitAlbedo(kFogColRgb[FOGC_GREY]),
          "black fog swallows more light than red, red more than grey");
    for (i = 0; i < NB; ++i)
        for (s = FOGS_LOW; s < FOGS_N; ++s)
            for (sp = 0; sp < FOGX_N; ++sp) {
                unsigned prev = kBases[i];
                for (li = 0; li <= 20; ++li) {
                    const float L[3] = { li / 20.0f, li / 20.0f, li / 20.0f };
                    const unsigned o = FogLitColour(kBases[i], L, s, sp, 0);
                    for (ch = 0; ch < 3; ++ch) {
                        CHECK(Ch(o, ch) >= Ch(prev, ch), "more light is never darker");
                        if (Ch(kBases[i], ch) <= (int)(255.0f * FOG_LIT_TOP)) CHECK(Ch(o, ch) <= (int)(255.0f * FOG_LIT_TOP + 1.0f), "never past the ceiling (%06X -> %06X)", kBases[i], o);
                        else CHECK(Ch(o, ch) == Ch(kBases[i], ch), "fog brighter than the ceiling: its own colour");
                    }
                    prev = o;
                }
            }
    {   // one lamp in Black fog at High: near (600, T 0.8) the fog glows, far (2500, T 0.05) it does not
        const float n = (GridByte(GridWeight(0.0f, 1, 600.0f)) + 0.6f * GridByte(GridWeight(0.0f, 0, 600.0f))) / 255.0f * 0.8f;
        const float f = (GridByte(GridWeight(0.0f, 1, 2500.0f)) + 0.6f * GridByte(GridWeight(0.0f, 0, 2500.0f))) / 255.0f * 0.05f;
        const float Ln[3] = { n, n, n }, Lf[3] = { f, f, f };
        const int bn = Ch(FogLitColour(0x0A0A0Au, Ln, FOGS_HIGH, FOGX_NONE, 0), 0), bf = Ch(FogLitColour(0x0A0A0Au, Lf, FOGS_HIGH, FOGX_NONE, 0), 0);
        CHECK(bn >= 40 && bn <= 80, "near: a soft glow (%d)", bn);
        CHECK(bf <= 22, "far: dark (%d)", bf);
        CHECK(FogLitColour(0x0A0A0Au, Ln, FOGS_OFF, FOGX_NONE, 0) == 0x0A0A0Au, "Scatter Off: exact");
    }
}
int main(void)
{
    TestLamp();
    TestLit386();
    TestCore();
    TestFix1();
    TestDim();
    TestColour();
    TestSample();
    TestMisc();
    printf("foglit_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
