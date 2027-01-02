// v3.43 PP343: native test of src\post_sim.h (test\build_post_test.cmd): the row / ini values, the pause-copy key, which
// filters each effect runs under, the bloom chain's plan for 480 .. 2160 lines and 4:3 .. 32:9 (sizes, order, no draw
// stretched more than 2x, the targets' memory), the bright pass, the grading presets (constants inside ps.1.1's -1..1, the
// looks' directions: PS2 greener with lifted blacks, Otherworld cold and drained, Apartment warm, Bleach harder; no
// value leaves 0..1), the lens' strength from the haunting sums and its fades, the warp (centre fixed, samples inside
// the frame, red further in than blue, Off = identity). v3.44 CS344: Bloom Very High (1.6x High), the grade's proven-forms
// shader (PsLint, the same formula as v3.43's), the pixel check's verdicts. v3.52 FX352: Bloom Off / Low / Medium / High /
// Ultra (each step clearly stronger, High at least v3.51's Very High), the one-time migration of a v3.51 value (BloomV),
// its write order, the lens' base 70 % (LensBase) and the room line's tally. v3.61 MERGE: the read back's test patches
// (RbTpColour / RbTpOk: zeros, a stale, saturated or shifted copy fail).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>  // (_finite: thermal_sim.h)
#include "../src/post_sim.h"
#include "../src/dark_sim.h"  // v3.91 DROW: the stand-in holds the same numbers
#include "px_model.h"  // v3.47 PX347
#include "../src/thermal_sim.h"  // v3.88 G: ThCopyDrawnNow
#include "../src/fog_sim.h"  // v3.86 BL: the fog colours, tops and the fade the bloom hold is tested against

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void TestParse(void)
{
    CHECK(PpParse(PPE_BLOOM, "Off") == PPB_OFF && PpParse(PPE_BLOOM, "low") == PPB_LOW && PpParse(PPE_BLOOM, " HIGH ") == PPB_HIGH,
          "bloom names, any case, blanks");
    CHECK(PpParse(PPE_GRADE, "PS2") == PPG_PS2 && PpParse(PPE_GRADE, "otherworld") == PPG_OTHER &&
          PpParse(PPE_GRADE, "Apartment") == PPG_APT && PpParse(PPE_GRADE, "bleach") == PPG_BLEACH, "grading names");
    CHECK(PpParse(PPE_LENS, "On") == PPL_ON && PpParse(PPE_LENS, "off") == PPL_OFF, "lens names");
    CHECK(PpParse(PPE_BLOOM, "3") == PPB_HIGH && PpParse(PPE_GRADE, "4") == PPG_BLEACH && PpParse(PPE_LENS, "1") == PPL_ON,
          "digits");
    CHECK(PpParse(PPE_BLOOM, "Medium") == PPB_MED && PpParse(PPE_BLOOM, "ultra") == PPB_ULTRA && PpParse(PPE_BLOOM, "4") == PPB_ULTRA &&
          PpParse(PPE_BLOOM, "Very High") == -1, "v3.52: Bloom Medium / Ultra (the generic parser: new names only)");
    CHECK(PpParse(PPE_BLOOM, "5") == -1 && PpParse(PPE_LENS, "2") == -1 && PpParse(PPE_GRADE, "") == -1 &&
          PpParse(PPE_GRADE, NULL) == -1 && PpParse(PPE_GRADE, "PS") == -1 && PpParse(PPE_GRADE, "PS22") == -1 &&
          PpParse(PPE_BLOOM, "Med") == -1 && PpParse(3, "Off") == -1 && PpParse(-1, "Off") == -1, "not values");
    CHECK(kPpCount[PPE_BLOOM] == 5 && kPpCount[PPE_GRADE] == 5 && kPpCount[PPE_LENS] == 2 && PP_VMAX >= 5, "the value counts");
    {
        int k, v;
        for (k = 0; k < PPE_N; ++k)
            for (v = 0; v < kPpCount[k]; ++v) {
                CHECK(kPpName[k][v] && strlen(kPpName[k][v]) <= 12, "a short value name %d %d", k, v);
                CHECK(PpParse(k, kPpName[k][v]) == v, "each name reads back %d %d", k, v);
            }
        {   // the pause-copy keys are distinct
            int seen[4096], b, g, l, d, dup = 0;  // v3.86 PV: + Darkness; v3.91 DROW: 5 steps
            memset(seen, 0, sizeof seen);
            for (b = 0; b < PPB_N; ++b)
                for (g = 0; g < PPG_N; ++g)
                    for (l = 0; l < PPL_N; ++l)
                        for (d = 0; d < DK_N; ++d) {
                            const int key = PpKey(b, g, l, d);
                            if (key < 0 || key >= 4096 || seen[key]++) dup = 1;
                        }
            CHECK(!dup, "every combination its own pause key");
        }
        CHECK(PpKey(0, 0, 0, 0) == 0 && PpKey(2, 4, 1, 0) > 0 && PpKey(4, 0, 0, 0) != PpKey(0, 0, 0, 0) && PpKey(4, 0, 0, 0) != PpKey(0, 0, 1, 0) &&
              PpKey(0, 0, 0, 3) != PpKey(0, 0, 0, 0),
              "all Off = key 0; v3.52 FX352: Ultra its own key");
    }
}

static void TestFilters(void)
{
    enum { NONE, CRT, VIVID, SEPIA, OLDF, NV, NVM, THERMAL, SPIRIT, VIG };
    CHECK(PpWith(kPpGradeWith, NONE) && PpWith(kPpGradeWith, CRT) && PpWith(kPpGradeWith, VIVID) && PpWith(kPpGradeWith, VIG),
          "grading with the filters that keep the colours");
    CHECK(!PpWith(kPpGradeWith, SEPIA) && !PpWith(kPpGradeWith, OLDF) && !PpWith(kPpGradeWith, NV) && !PpWith(kPpGradeWith, NVM) &&
          !PpWith(kPpGradeWith, THERMAL) && !PpWith(kPpGradeWith, SPIRIT), "no grading under the colour filters");
    CHECK(PpWith(kPpBloomWith, NONE) && PpWith(kPpBloomWith, SEPIA) && PpWith(kPpBloomWith, OLDF) && !PpWith(kPpBloomWith, NV) &&
          !PpWith(kPpBloomWith, NVM) && !PpWith(kPpBloomWith, THERMAL) && !PpWith(kPpBloomWith, SPIRIT), "bloom's filters");
    CHECK(PpWith(kPpLensWith, THERMAL) && PpWith(kPpLensWith, NV) && PpWith(kPpLensWith, SPIRIT) && PpWith(kPpLensWith, NONE),
          "the lens' filters (v3.80 E5 D14: also Spirit Vision, the bulge only)");
    CHECK(!PpWith(kPpLensWith, -1) && !PpWith(kPpLensWith, PP_FILTERS), "out of range: not drawn");
    {   // v3.80 E2: Red Remains 10, Infrared Film 11, Otherworld Rust 12, Memo Sketch 13 (appended; fxorder_test pins the enum)
        enum { REDREM = 10, IRFILM, RUST, SKETCH };
        CHECK(PP_FILTERS == 14, "14 filters");
        CHECK(!PpWith(kPpGradeWith, REDREM) && !PpWith(kPpGradeWith, IRFILM) && !PpWith(kPpGradeWith, SKETCH) && PpWith(kPpGradeWith, RUST),
              "grading: not under Red Remains / Infrared Film / Memo Sketch, under Rust");
        CHECK(PpWith(kPpBloomWith, REDREM) && !PpWith(kPpBloomWith, IRFILM) && PpWith(kPpBloomWith, RUST) && PpWith(kPpBloomWith, SKETCH) &&  // v3.81 E1: Infrared Vision: no bloom row (its own glow)
              PpWith(kPpLensWith, REDREM) && PpWith(kPpLensWith, IRFILM) && PpWith(kPpLensWith, RUST) && PpWith(kPpLensWith, SKETCH),
              "bloom and the lens under the four new filters");
    }
}

static void TestPlan(void)
{
    static const int kH[] = { 480, 600, 720, 768, 900, 1080, 1200, 1440, 1600, 2160 };
    static const float kA[] = { 4.0f / 3.0f, 16.0f / 10.0f, 16.0f / 9.0f, 21.0f / 9.0f, 32.0f / 9.0f };
    PpPlan p;
    int i, j, k;
    CHECK(!PpMakePlan(32, 32, &p) && !PpMakePlan(0, 720, &p) && !PpMakePlan(20000, 720, &p), "no plan for a silly size");
    for (i = 0; i < (int)(sizeof kH / sizeof kH[0]); ++i)
        for (j = 0; j < (int)(sizeof kA / sizeof kA[0]); ++j) {
            const int h = kH[i], w = (int)(h * kA[j] + 0.5f);
            int bright = 0, comp = 0, blur = 0, up = 0, down = 0;
            CHECK(PpMakePlan(w, h, &p), "plan %dx%d", w, h);
            CHECK(p.levels == PP_LEVELS && p.nsteps == 1 + (PP_LEVELS - 1) + 2 + (PP_LEVELS - 1) + 1, "draw count %dx%d: %d", w, h, p.nsteps);
            for (k = PPR_L1; k <= PPR_L4; ++k) {
                CHECK(p.w[k] >= PP_RT_MIN && p.h[k] >= PP_RT_MIN, "level %d at least the minimum %dx%d", k, w, h);
                CHECK(p.w[k] * 2 >= p.w[k - 1] && p.w[k] * 2 <= p.w[k - 1] + 1 && p.h[k] * 2 >= p.h[k - 1] && p.h[k] * 2 <= p.h[k - 1] + 1,
                      "each level half the one above (%dx%d level %d: %dx%d of %dx%d)", w, h, k, p.w[k], p.h[k], p.w[k - 1], p.h[k - 1]);
            }
            CHECK(p.w[PPR_X] == p.w[PPR_L4] && p.h[PPR_X] == p.h[PPR_L4], "the blur's second target at the smallest size");
            for (k = 0; k < p.nsteps; ++k) {
                const PpStep *s = &p.step[k];
                const float sx = (float)s->dw / (float)p.w[s->src], sy = (float)s->dh / (float)p.h[s->src];
                CHECK(s->dw == p.w[s->dst] && s->dh == p.h[s->dst], "step %d draws its whole target", k);
                CHECK(sx <= 2.01f && sy <= 2.01f && sx >= 0.49f && sy >= 0.49f, "step %d at most a 2x stretch (%.2f x %.2f) at %dx%d", k, sx, sy, w, h);
                CHECK(s->du > 0.0f && s->dv > 0.0f && s->du < 0.5f && s->dv < 0.5f, "step %d tap offsets", k);
                CHECK(s->src != s->dst, "step %d does not read its own target", k);
                if (s->kind == PPS_BRIGHT) {
                    ++bright;
                    CHECK(k == 0 && s->src == PPR_FRAME && s->dst == PPR_L1, "the bright pass first");
                }
                if (s->kind == PPS_DOWN) {
                    ++down;
                    CHECK(s->dst == s->src + 1, "down one level");
                }
                if (s->kind == PPS_BLUR) {
                    ++blur;
                    CHECK(s->dw == p.w[PPR_L4], "blur at the smallest level");
                }
                if (s->kind == PPS_UP) {
                    ++up;
                    CHECK(s->dst == s->src - 1, "up one level");
                }
                if (s->kind == PPS_COMP) {
                    ++comp;
                    CHECK(k == p.nsteps - 1 && s->src == PPR_L1 && s->dst == PPR_BACK, "the composite last, from the half size");
                }
            }
            CHECK(bright == 1 && down == PP_LEVELS - 1 && blur == 2 && up == PP_LEVELS - 1 && comp == 1, "the steps' kinds %dx%d", w, h);
            CHECK(p.step[1 + (PP_LEVELS - 1)].dst == PPR_X && p.step[2 + (PP_LEVELS - 1)].dst == PPR_L4, "the blur goes there and back");
            CHECK(PpPlanBytes(&p) <= (unsigned)w * (unsigned)h * 4u * 36u / 100u, "the targets cost at most 36 %% of one frame (%u)", PpPlanBytes(&p));
            if (h == 1440 && j == 2) printf("  2560x1440: half %dx%d .. 1/16 %dx%d, %.1f MB\n", p.w[PPR_L1], p.h[PPR_L1], p.w[PPR_L4],
                                            p.h[PPR_L4], PpPlanBytes(&p) / 1048576.0f);
        }
}

static void TestBright(void)
{
    int b;
    float e[PPB_N];
    for (b = PPB_LOW; b < PPB_N; ++b) {
        const PpBloomLook *L = &kPpBloom[b];
        CHECK(PpBright(L, 0.0f) == 0.0f && PpBright(L, L->th) == 0.0f && PpBright(L, L->th - 0.1f) == 0.0f, "dark and mid tones never bloom (%d)", b);
        CHECK(PpBright(L, 1.0f) > 0.9f, "white blooms fully (%d: %.2f)", b, PpBright(L, 1.0f));
        CHECK(PpBright(L, 0.9f) >= PpBright(L, 0.8f) && PpBright(L, 0.8f) >= PpBright(L, 0.7f) && PpBright(L, 0.7f) >= PpBright(L, 0.6f) &&
              PpBright(L, 0.6f) > PpBright(L, 0.4f) - 1e-6f, "rises with brightness (%d)", b);
        // v3.52 FX352: k / 2 is the composite's constant (kPsPpComp mul_x2), gain / 4 the bright pass's
        CHECK(L->th > 0.25f && L->th < 0.8f && L->gain * 0.25f <= 1.0f && L->k > 0.0f && L->k * 0.5f <= 1.0f && L->up > 0.0f && L->up < 1.0f,
              "constants inside ps.1.1's -1..1 (%d)", b);
        CHECK(PpScreen(0.5f, 0.5f) == 0.75f && PpScreen(1.0f, 1.0f) == 1.0f && PpScreen(0.2f, 0.0f) == 0.2f, "screen blend");
        e[b] = PpBloomEnergy(L);
    }
    e[PPB_OFF] = PpBloomEnergy(&kPpBloom[PPB_OFF]);
    CHECK(e[PPB_OFF] == 0.0f, "Off: no glow");
    for (b = PPB_MED; b < PPB_N; ++b) {  // v3.52 FX352 (USER_FEEDBACK_v351 D7): each step clearly stronger
        const PpBloomLook *L = &kPpBloom[b], *P = &kPpBloom[b - 1];
        CHECK(L->th < P->th && L->up >= P->up && L->k >= P->k && L->gain >= P->gain, "level %d: more light, wider, no weaker", b);
        CHECK(e[b] >= 1.2f * e[b - 1], "level %d's glow %.3f is at least 1.2x the one below (%.3f)", b, e[b], e[b - 1]);  // v3.79 E5: was 1.3x (Low / Medium / High rise toward the unchanged Ultra)
    }
    // v3.79 E5 (the user: Low and Medium "almost nonexistent"): Low's glow is at least 0.45 of Ultra's, Medium's and High's follow
    CHECK(e[PPB_LOW] >= 0.45f * e[PPB_ULTRA], "Low's glow %.3f is at least 0.45 of Ultra's (%.3f): %.2f", e[PPB_LOW], e[PPB_ULTRA], e[PPB_LOW] / e[PPB_ULTRA]);
    CHECK(e[PPB_MED] >= 0.55f * e[PPB_ULTRA] && e[PPB_HIGH] >= 0.75f * e[PPB_ULTRA] && e[PPB_HIGH] < e[PPB_ULTRA], "Medium %.2f and High %.2f of Ultra's glow (at least 0.55 / 0.75, High below Ultra)",
          e[PPB_MED] / e[PPB_ULTRA], e[PPB_HIGH] / e[PPB_ULTRA]);
    {   // no level adds more light than Ultra at any brightness, so none clips harder (the composite is a screen blend of k x the bright pass)
        const PpBloomLook *U = &kPpBloom[PPB_ULTRA];
        int worse = 0, i;
        for (b = PPB_LOW; b < PPB_ULTRA; ++b)
            for (i = 0; i <= 100; ++i) {
                const float m = (float)i / 100.0f;
                if (kPpBloom[b].k * PpBright(&kPpBloom[b], m) > U->k * PpBright(U, m) + 1e-6f) ++worse;
            }
        CHECK(worse == 0, "no level adds more glow than Ultra at any brightness (%d misses)", worse);
    }
    {   // v3.51's looks (post_sim.h before v3.52) for the migration's promise
        static const PpBloomLook kOld[3] = { { 0.62f, 3.0f, 0.90f, 0.80f }, { 0.52f, 2.6f, 1.00f, 0.85f }, { 0.41f, 3.5f, 1.00f, 0.90f } };
        const float oLow = PpBloomEnergy(&kOld[0]), oHigh = PpBloomEnergy(&kOld[1]), oVh = PpBloomEnergy(&kOld[2]);
        CHECK(e[PPB_HIGH] >= oVh * 1.2f && kPpBloom[PPB_HIGH].th <= kOld[2].th && kPpBloom[PPB_HIGH].up >= kOld[2].up,
              "the new High (v3.51's Very High migrated) is at least as strong: %.3f vs %.3f", e[PPB_HIGH], oVh);
        CHECK(e[PPB_MED] >= oHigh * 1.3f && kPpBloom[PPB_MED].th < kOld[1].th, "the new Medium (v3.51's High migrated) is stronger: %.3f vs %.3f",
              e[PPB_MED], oHigh);
        CHECK(e[PPB_LOW] > oLow * 1.3f && kPpBloom[PPB_LOW].th < kOld[0].th, "the new Low is more than v3.51's Low (\"hardly any\"): %.3f vs %.3f",
              e[PPB_LOW], oLow);
        CHECK(e[PPB_ULTRA] >= 1.8f * oVh, "Ultra clearly beyond v3.51's Very High: %.3f vs %.3f", e[PPB_ULTRA], oVh);
        printf("bloom (v3.52): glow Low %.3f, Medium %.3f, High %.3f, Ultra %.3f (v3.51: Low %.3f, High %.3f, Very High %.3f)\n", e[PPB_LOW],
               e[PPB_MED], e[PPB_HIGH], e[PPB_ULTRA], oLow, oHigh, oVh);
    }
    CHECK(PpBright(&kPpBloom[PPB_ULTRA], 0.25f) == 0.0f, "Ultra: the dark quarter of the picture never blooms");
}

// v3.52 FX352: the one-time migration of a v3.43 .. v3.51 Bloom value and the write order
static void TestBloomMigrate(void)
{
    static const struct { const char *s; int legacy, v; } kRead[] = {
        { "Off", 1, PPB_OFF }, { "Low", 1, PPB_LOW }, { "High", 1, PPB_MED }, { "Very High", 1, PPB_HIGH }, { "veryhigh", 1, PPB_HIGH },
        { " VERY  HIGH ", 1, PPB_HIGH }, { "0", 1, PPB_OFF }, { "1", 1, PPB_LOW }, { "2", 1, PPB_MED }, { "3", 1, PPB_HIGH },
        { "4", 1, PPB_ULTRA }, { "Medium", 1, PPB_MED }, { "Ultra", 1, PPB_ULTRA },
        { "Off", 0, PPB_OFF }, { "Low", 0, PPB_LOW }, { "Medium", 0, PPB_MED }, { "High", 0, PPB_HIGH }, { "HIGH\r\n", 0, PPB_HIGH },
        { "Ultra", 0, PPB_ULTRA }, { "Very High", 0, PPB_HIGH }, { "2", 0, PPB_MED }, { "3", 0, PPB_HIGH }, { "4", 0, PPB_ULTRA },
        { "", 1, -1 }, { "Very", 1, -1 }, { "5", 0, -1 }, { "Med", 0, -1 }, { "Highest", 1, -1 }, { "\t ", 0, -1 },
    };
    int i, rw, mk, v;
    for (i = 0; i < (int)(sizeof kRead / sizeof kRead[0]); ++i)
        CHECK(PpBloomParse(kRead[i].s, kRead[i].legacy) == kRead[i].v, "Bloom=\"%s\" (%s) -> %d (got %d)", kRead[i].s,
              kRead[i].legacy ? "legacy" : "marked", kRead[i].v, PpBloomParse(kRead[i].s, kRead[i].legacy));
    CHECK(PpBloomParse(NULL, 1) == -1, "NULL");
    // the user's v3.51 ini: Bloom=Very High, no marker -> High, rewritten, marked
    v = PpBloomMigrate("Very High", 0, &rw, &mk);
    CHECK(v == PPB_HIGH && rw && mk, "v3.51 Very High -> High, rewritten, marked");
    v = PpBloomMigrate("High", 0, &rw, &mk);
    CHECK(v == PPB_MED && rw && mk, "v3.51 High -> Medium, rewritten, marked");
    v = PpBloomMigrate("Low", 0, &rw, &mk);
    CHECK(v == PPB_LOW && !rw && mk, "v3.51 Low -> Low: the text stays, marked");
    v = PpBloomMigrate("Off", 0, &rw, &mk);
    CHECK(v == PPB_OFF && !rw && mk, "Off stays Off, marked");
    v = PpBloomMigrate("High", PP_BLOOM_VER, &rw, &mk);
    CHECK(v == PPB_HIGH && !rw && !mk, "marked: High is High, nothing written (once only)");
    v = PpBloomMigrate("High", 351, &rw, &mk);
    CHECK(v == PPB_MED && rw && mk, "an older marker number: legacy");
    v = PpBloomMigrate("Ultra", 0, &rw, &mk);
    CHECK(v == PPB_ULTRA && !rw && mk, "Ultra without the marker (a marker write that failed): Ultra");
    v = PpBloomMigrate("nonsense", 0, &rw, &mk);
    CHECK(v == -1 && !rw && !mk, "not a value: nothing written (the caller keeps Off and logs it)");
    // every v3.52 name reads back as itself with and without the marker, except High (only with the marker): the write
    // order puts the marker first for High
    for (v = 0; v < PPB_N; ++v) {
        const int same = PpBloomParse(kPpName[PPE_BLOOM][v], 1) == v && PpBloomParse(kPpName[PPE_BLOOM][v], 0) == v;
        CHECK(same == (v != PPB_HIGH), "%s reads the same either way: %d", kPpName[PPE_BLOOM][v], same);
        CHECK(PpBloomWriteOrder(v, 1) == PPBW_VALUE, "marked: the value only (%d)", v);
        CHECK(PpBloomWriteOrder(v, 0) == (v == PPB_HIGH ? PPBW_MARK_VALUE : PPBW_VALUE_MARK), "unmarked: the order (%d)", v);
    }
    {   // whatever step fails, the ini left on disk reads as the level chosen or as the level it held before
        int prev, want, failAt;
        for (prev = 0; prev < PPB_N; ++prev)
            for (want = 0; want < PPB_N; ++want)
                for (failAt = 0; failAt < 3; ++failAt) {  // 0: nothing fails, 1: the first write fails, 2: the second
                    const char *val = kPpName[PPE_BLOOM][prev];
                    int marker = 0;
                    const int order = PpBloomWriteOrder(want, 0);
                    if (order == PPBW_VALUE_MARK) {
                        if (failAt != 1) val = kPpName[PPE_BLOOM][want];
                        if (failAt == 0) marker = PP_BLOOM_VER;
                    } else {
                        if (failAt != 1) marker = PP_BLOOM_VER;
                        if (failAt == 0) val = kPpName[PPE_BLOOM][want];
                        if (failAt == 2) marker = 0;  // the value failed: the marker taken back
                    }
                    {
                        const int got = PpBloomParse(val, marker < PP_BLOOM_VER);
                        const int before = PpBloomParse(kPpName[PPE_BLOOM][prev], 1);  // the old line, legacy (no marker yet)
                        CHECK(got == want || got == before, "prev %d want %d fail %d: reads %d", prev, want, failAt, got);
                    }
                }
    }
}

static float Luma(const float c[3]) { return PP_LUMA_R * c[0] + PP_LUMA_G * c[1] + PP_LUMA_B * c[2]; }
static float Chroma(const float c[3])
{
    float mx = c[0], mn = c[0];
    int i;
    for (i = 1; i < 3; ++i) mx = c[i] > mx ? c[i] : mx, mn = c[i] < mn ? c[i] : mn;
    return mx - mn;
}
static void TestGrade(void)
{
    float c[6][4], in[3], out[3];
    int g, r, gg, b;
    for (g = 0; g < PPG_N; ++g) CHECK(PpGradeConsts(&kPpGrade[g], c), "preset %d: every constant inside -1..1", g);
    for (g = 0; g < PPG_N; ++g)  // a 9^3 cube: inside 0..1, finite
        for (r = 0; r <= 8; ++r)
            for (gg = 0; gg <= 8; ++gg)
                for (b = 0; b <= 8; ++b) {
                    in[0] = r / 8.0f, in[1] = gg / 8.0f, in[2] = b / 8.0f;
                    PpGradePixel(&kPpGrade[g], in, out);
                    CHECK(out[0] >= 0.0f && out[0] <= 1.0f && out[1] >= 0.0f && out[1] <= 1.0f && out[2] >= 0.0f && out[2] <= 1.0f,
                          "preset %d in range", g);
                }
    for (r = 0; r <= 8; ++r) {  // Off is the identity
        in[0] = r / 8.0f, in[1] = 1.0f - r / 8.0f, in[2] = 0.3f;
        PpGradePixel(&kPpGrade[PPG_OFF], in, out);
        CHECK(fabsf(out[0] - in[0]) < 1e-5f && fabsf(out[1] - in[1]) < 1e-5f && fabsf(out[2] - in[2]) < 1e-5f, "Off = identity");
    }
    {   // the looks' directions on a neutral grey, black and a colour
        const float grey[3] = { 0.4f, 0.4f, 0.4f }, black[3] = { 0, 0, 0 }, red[3] = { 0.8f, 0.2f, 0.15f };
        float o[3], o2[3];
        PpGradePixel(&kPpGrade[PPG_PS2], grey, o);
        CHECK(o[1] > o[0] && o[1] > o[2], "PS2: a grey turns green (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        PpGradePixel(&kPpGrade[PPG_PS2], black, o);
        CHECK(o[1] > 0.03f && o[0] > 0.02f && o[1] < 0.1f, "PS2: the blacks lifted (fog) (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        PpGradePixel(&kPpGrade[PPG_OTHER], grey, o);
        CHECK(o[2] > o[1] && o[1] > o[0], "Otherworld: a grey turns cold (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        PpGradePixel(&kPpGrade[PPG_OTHER], red, o);
        CHECK(Chroma(o) < 0.7f * Chroma(red), "Otherworld: drained (chroma %.3f of %.3f)", Chroma(o), Chroma(red));
        PpGradePixel(&kPpGrade[PPG_APT], grey, o);
        CHECK(o[0] > o[1] && o[1] > o[2], "Apartment: a grey turns warm (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        PpGradePixel(&kPpGrade[PPG_APT], red, o);
        CHECK(Chroma(o) >= Chroma(red) * 0.98f, "Apartment: the colour kept");
        {
            const float dark[3] = { 0.15f, 0.15f, 0.15f }, light[3] = { 0.7f, 0.7f, 0.7f };
            PpGradePixel(&kPpGrade[PPG_BLEACH], dark, o);
            PpGradePixel(&kPpGrade[PPG_BLEACH], light, o2);
            CHECK(Luma(o2) - Luma(o) > (0.7f - 0.15f) * 1.1f, "Bleach: harder contrast (%.3f)", Luma(o2) - Luma(o));
            CHECK(Luma(o) > 0.08f, "Bleach: the dark greys of a dark game stay visible (%.3f)", Luma(o));
            PpGradePixel(&kPpGrade[PPG_BLEACH], red, o);
            CHECK(Chroma(o) < 0.8f * Chroma(red), "Bleach: less colour");
        }
        for (g = 1; g < PPG_N; ++g) {  // no preset blows a mid grey out or crushes it (still readable in a dark game)
            PpGradePixel(&kPpGrade[g], grey, o);
            CHECK(Luma(o) > 0.3f && Luma(o) < 0.52f, "preset %d keeps a mid grey near its level (%.3f)", g, Luma(o));
            PpGradePixel(&kPpGrade[g], black, o);
            CHECK(Luma(o) < 0.07f, "preset %d: black stays dark (%.3f)", g, Luma(o));
        }
    }
}

// v3.44 CS344: the v3.43 shaders GOG's translator dropped (the `1-x` modifier), for PsLint
static const PsTok kOldGrade343[] = { PS_VER, PS_TEX(0),
    I_DP3, D_R(1), S_T(0), S_C(0), I_LRP, D_R(0), S_C(1), S_R(1), S_T(0), I_MUL, D_R(0) | D_X2, S_R(0), S_C(2),
    I_ADD, D_R(0), S_R(0), S_C(3), I_MAD, D_R(0), S_R(1) | S_INV, S_C(4), S_R(0), I_MUL, D_R(1), S_R(1), S_R(1),
    I_MUL, D_R(1), S_R(1), S_C(5), I_ADD, D_R(0) | D_SAT, S_R(0), S_R(1), PS_END };
static void TestGrade344(void)
{
    const char *why;
    int at, g, k, i, r, gg, b, off;
    float chg, exChg, worst = 0.0f;
    CHECK(PsLint(kPpGradePs, 64, &at, &why) == PSL_OK && at == -1, "the new grade uses proven forms only (%s)", why);
    CHECK(PsLint(kOldGrade343, 64, &at, &why) == PSL_MOD && at == 5, "v3.43's grade: a source modifier at instruction 5 (%d %s)", at, why);
    {   // the lint's other rules
        static const PsTok two[] = { PS_VER, PS_TEX(0), I_MAD, D_R(0), S_T(0), S_C(1), S_C(2), PS_END };
        static const PsTok rep[] = { PS_VER, PS_TEX(0), I_MUL, D_R(0), S_RA(0), S_C(1), PS_END };
        static const PsTok bias[] = { PS_VER, PS_TEX(0), I_MUL, D_R(0), S_T(0) | S_BIAS, S_C(1), PS_END };
        static const PsTok late[] = { PS_VER, PS_TEX(0), I_MUL, D_R(0), S_T(0), S_C(1), PS_TEX(1), PS_END };
        static const PsTok mask[] = { PS_VER, PS_TEX(0), I_MUL, 0x80080000u, S_T(0), S_C(1), PS_END };
        static const PsTok cois[] = { PS_VER, PS_TEX(0), I_MUL | 0x40000000u, D_R(0), S_T(0), S_C(1), PS_END };
        static const PsTok r2[] = { PS_VER, PS_TEX(0), I_MUL, D_R(2), S_T(0), S_C(1), PS_END };
        static const PsTok noend[] = { PS_VER, PS_TEX(0), I_MUL, D_R(0), S_T(0), S_C(1) };
        static const PsTok ver[] = { 0xFFFF0104u, PS_TEX(0), PS_END };
        PsTok longp[2 + 2 + 9 * 4 + 1];
        int n = 0;
        longp[n++] = PS_VER, longp[n++] = 0x42u, longp[n++] = 0xB00F0000u;
        for (k = 0; k < 9; ++k) longp[n++] = I_ADD, longp[n++] = D_R(0), longp[n++] = S_R(0), longp[n++] = S_T(0);
        longp[n++] = PS_END;
        CHECK(PsLint(two, 64, &at, &why) == PSL_TWOC, "two constants (%s)", why);
        CHECK(PsLint(rep, 64, &at, &why) == PSL_SWZ, ".a replicate (%s)", why);
        CHECK(PsLint(bias, 64, &at, &why) == PSL_MOD, "_bias (%s)", why);
        CHECK(PsLint(late, 64, &at, &why) == PSL_TEXLATE, "tex after arithmetic (%s)", why);
        CHECK(PsLint(mask, 64, &at, &why) == PSL_DEST, "a partial write mask (%s)", why);
        CHECK(PsLint(cois, 64, &at, &why) == PSL_OPCODE, "co-issue (%s)", why);
        CHECK(PsLint(r2, 64, &at, &why) == PSL_DEST, "r2 (%s)", why);
        CHECK(PsLint(noend, sizeof noend / sizeof noend[0], &at, &why) == PSL_END, "no end token (%s)", why);
        CHECK(PsLint(ver, 64, &at, &why) == PSL_VERSION, "ps.1.4 (%s)", why);
        CHECK(PsLint(longp, n, &at, &why) == PSL_LONG && at == 9, "9 arithmetic instructions (%s at %d)", why, at);
    }
    for (g = 0; g < PPG_N; ++g)  // the rebuilt shader's sim = v3.43's formula (the same picture once it draws)
        for (r = 0; r <= 8; ++r)
            for (gg = 0; gg <= 8; ++gg)
                for (b = 0; b <= 8; ++b) {
                    const PpGradeLook *G = &kPpGrade[g];
                    float in[3], out[3];
                    in[0] = r / 8.0f, in[1] = gg / 8.0f, in[2] = b / 8.0f;
                    PpGradePixel(G, in, out);
                    for (i = 0; i < 3; ++i) {
                        const float L = PP_LUMA_R * in[0] + PP_LUMA_G * in[1] + PP_LUMA_B * in[2];
                        float v = ((1.0f - G->sat) * L + G->sat * in[i]) * G->gain[i] + G->off[i] + (1.0f - L) * G->sh[i] + L * L * G->hi[i];
                        v = v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
                        if (fabsf(v - out[i]) > worst) worst = fabsf(v - out[i]);
                    }
                }
    CHECK(worst < 2e-6f, "v3.44's grade = v3.43's formula (worst %.2g)", worst);
    for (g = PPG_PS2; g < PPG_N; ++g) {  // the pixel check tells each preset from "unchanged", "nothing" and wrong pixels
        unsigned char ex[PP_PX_N][3], o[PP_PX_N][3];
        int maxd = 0;
        PpPxExpect(&kPpGrade[g], ex);
        for (k = 0; k < PP_PX_N; ++k)
            for (i = 0; i < 3; ++i) {
                const int d = abs((int)ex[k][i] - (int)kPpPxIn[k][i]);
                if (d > maxd) maxd = d;
            }
        CHECK(maxd > 2 * PP_PX_TOL + 1, "preset %d changes a test colour by %d levels (> 2 x the tolerance)", g, maxd);
        CHECK(PpPxVerdict(ex, ex, &off, &chg, &exChg) == PPX_OK && off == 0 && chg == exChg, "the sim read back: ok (%d)", g);
        memcpy(o, ex, sizeof o);
        o[1][1] = (unsigned char)(o[1][1] + PP_PX_TOL);
        o[3][0] = (unsigned char)(o[3][0] - PP_PX_TOL);
        CHECK(PpPxVerdict(o, ex, &off, &chg, &exChg) == PPX_OK && off == PP_PX_TOL, "within the rounding tolerance: ok (%d)", g);
        CHECK(PpPxVerdict(kPpPxIn, ex, &off, &chg, &exChg) == PPX_SAME && chg == 0.0f && exChg > 1.0f,
              "the input unchanged: SAME (the v3.43 failure) (%d: %d off)", g, off);
        for (k = 0; k < PP_PX_N; ++k) o[k][0] = 0xFF, o[k][1] = 0x00, o[k][2] = 0xFF;
        CHECK(PpPxVerdict(o, ex, &off, &chg, &exChg) == PPX_NOTHING, "the destination's clear colour: NOTHING (%d)", g);
        for (k = 0; k < PP_PX_N; ++k) o[k][0] = o[k][1] = o[k][2] = 0;
        CHECK(PpPxVerdict(o, ex, &off, &chg, &exChg) == PPX_OFF, "black: OFF (%d)", g);
    }
    {
        unsigned char ex[PP_PX_N][3];
        PpPxExpect(&kPpGrade[PPG_PS2], ex);
        printf("grade (v3.44): PS2's test colours 38 -> %u,%u,%u; 128 -> %u,%u,%u; 217 -> %u,%u,%u; (153,77,51) -> %u,%u,%u\n",
               ex[0][0], ex[0][1], ex[0][2], ex[1][0], ex[1][1], ex[1][2], ex[2][0], ex[2][1], ex[2][2], ex[3][0], ex[3][1], ex[3][2]);
    }
}

static void TestLens(void)
{
    float s = 0.0f, t;
    int i;
    CHECK(PpLensTarget(0.0f, 0.0f, 3, 0, 0) == 0.0f, "no haunting: no lens");
    CHECK(PpLensTarget(0.0f, 0.0f, 3, 0, 1) == 1.0f, "LensAlways: full");
    CHECK(PP_LENS_BASE >= 0.65f && PP_LENS_BASE > PP_LENS_BASE_V351, "v3.52 FX352: the base raised (%.2f; v3.51 %.2f)", PP_LENS_BASE,
          PP_LENS_BASE_V351);
    CHECK(fabsf(PpLensTargetB(2.0f, 0.0f, 3, 0, 0, 0.40f) - 0.40f) < 1e-6f && fabsf(PpLensTargetB(2.0f, 0.0f, 3, 0, 0, 1.0f) - 1.0f) < 1e-6f,
          "LensBase: the base as given");
    CHECK(PpLensTargetB(2.0f, 0.0f, 3, 0, 0, 0.0f) == PpLensTarget(2.0f, 0.0f, 3, 0, 0) &&
          PpLensTargetB(2.0f, 0.0f, 3, 0, 0, 2.0f) == PpLensTarget(2.0f, 0.0f, 3, 0, 0) &&
          PpLensTargetB(2.0f, 0.0f, 3, 0, 0, sqrtf(-1.0f)) == PpLensTarget(2.0f, 0.0f, 3, 0, 0), "LensBase out of range / NaN: the default");
    CHECK(PpLensTargetB(2.0f, 1.0f, 3, 0, 0, 0.40f) > 0.99f && PpLensTargetB(0.0f, 0.0f, 3, 0, 0, 0.9f) == 0.0f,
          "any base: full halfway in, nothing without a haunting");
    {
        int ok;
        CHECK(fabsf(PpLensBaseParse(70, &ok) - 0.70f) < 1e-6f && ok && fabsf(PpLensBaseParse(40, &ok) - 0.40f) < 1e-6f && ok &&
              PpLensBaseParse(100, &ok) == 1.0f && ok && PpLensBaseParse(10, &ok) > 0.09f && ok, "LensBase 10..100");
        CHECK(PpLensBaseParse(9, &ok) == PP_LENS_BASE && !ok && PpLensBaseParse(101, &ok) == PP_LENS_BASE && !ok &&
              PpLensBaseParse(-5, &ok) == PP_LENS_BASE && !ok, "LensBase out of range: the default, reported");
    }
    {   // v3.52 FX352: the room line's tally (when it shows)
        PpLensRoom r;
        int i;
        float s2 = 0.0f;
        memset(&r, 0, sizeof r);
        for (i = 0; i < 600; ++i) {  // 10 s at 60 fps: a haunting registered for the last 4 s, the player at its edge
            const float tg = i >= 360 ? PpLensTarget(2.0f, 0.0f, 2, 0, 0) : 0.0f;
            s2 = PpLensStep(s2, tg, 1.0f / 60.0f);
            PpLensRoomAdd(&r, 1.0f / 60.0f, tg, s2, i >= 360 ? 2.0f : 0.0f, 0.0f);
        }
        CHECK(fabsf(r.secs - 10.0f) < 0.05f && fabsf(r.shown - 4.0f) < 0.05f, "shown 4 of 10 s (%.2f of %.2f)", r.shown, r.secs);
        CHECK(fabsf(r.maxS - PP_LENS_BASE) < 1e-4f && r.maxSum == 2.0f && r.maxNear == 0.0f, "at most the base (%.2f)", r.maxS);
        PpLensRoomAdd(&r, 5.0f, 0.0f, 0.0f, sqrtf(-1.0f), sqrtf(-1.0f));
        CHECK(fabsf(r.secs - 10.25f) < 0.05f && r.maxSum == 2.0f, "a hitch counts 0.25 s; NaN sums ignored");
        PpLensRoomAdd(&r, 0.0f, 1.0f, 1.0f, 1.0f, 3.0f);
        CHECK(r.maxS < 0.99f, "dt 0: nothing counted");
        PpLensRoomAdd(&r, 0.01f, 1.0f, 0.5f, 1.0f, 3.0f);
        CHECK(r.maxNear == 1.0f, "nearness clamped to 1");
    }
    CHECK(fabsf(PpLensTarget(2.0f, 0.0f, 3, 0, 0) - PP_LENS_BASE) < 1e-6f, "a haunting registered, far: the base");
    CHECK(PpLensTarget(2.0f, 1.0f, 3, 0, 0) > 0.99f, "halfway into the aura: full");
    CHECK(PpLensTarget(2.0f, 0.4f, 3, 0, 0) > PP_LENS_BASE && PpLensTarget(2.0f, 0.4f, 3, 0, 0) < 1.0f, "between: between");
    CHECK(PpLensTarget(2.0f, 5.0f, 3, 0, 0) == 1.0f, "a falloff above the sum: clamped");
    CHECK(PpLensTarget(0.5f, 0.1f, 3, 0, 0) == PpLensTarget(50.0f, 10.0f, 3, 0, 0), "no unit: the ratio counts");
    CHECK(PpLensTarget(-1.0f, 0.5f, 3, 0, 0) == 0.0f && PpLensTarget(1e9f, 1.0f, 3, 0, 0) == 0.0f, "nonsense sums: none");
    {
        volatile float zero = 0.0f;
        const float nan = zero / zero;
        CHECK(PpLensTarget(nan, 0.5f, 3, 0, 0) == 0.0f && PpLensTarget(1.0f, nan, 3, 0, 0) == 0.0f, "NaN: none");
        CHECK(PpLensStep(nan, 1.0f, 0.1f) >= 0.0f && PpLensStep(nan, 1.0f, 0.1f) <= 1.0f, "NaN strength recovers");
    }
    CHECK(PpLensTarget(0.0f, 0.0f, 3, 1, 0) == PP_LENS_OW && PpLensTarget(0.0f, 0.0f, 1, 1, 0) == 0.0f &&
          PpLensTarget(0.0f, 0.0f, 0x0A, 1, 0) == 0.0f, "LensOtherworld: faint in Otherworld stages, not in Room 302");
    CHECK(PpLensTarget(2.0f, 1.0f, 3, 1, 0) > 0.99f, "LensOtherworld does not cap a near haunting");
    for (t = 0.0f, i = 0; i < 200 && s < 1.0f; ++i, t += 1.0f / 60.0f) s = PpLensStep(s, 1.0f, 1.0f / 60.0f);
    CHECK(fabsf(t - PP_LENS_IN_S) < 0.05f, "fades in over %.1f s (%.2f)", PP_LENS_IN_S, t);
    for (t = 0.0f, i = 0; i < 400 && s > 0.0f; ++i, t += 1.0f / 60.0f) s = PpLensStep(s, 0.0f, 1.0f / 60.0f);
    CHECK(fabsf(t - PP_LENS_OUT_S) < 0.05f, "fades out over %.1f s (%.2f)", PP_LENS_OUT_S, t);
    CHECK(PpLensStep(0.0f, 1.0f, 5.0f) <= 0.25f / PP_LENS_IN_S + 1e-6f, "a 5 s hitch: no jump");
    CHECK(PpLensStep(0.3f, 0.3f, 0.1f) == 0.3f && PpLensStep(0.3f, 1.0f, 0.0f) == 0.3f && PpLensStep(0.3f, 1.0f, -1.0f) == 0.3f, "holds");
    CHECK(PpLensStep(0.9f, 0.4f, 1.0f / 60.0f) >= 0.4f && PpLensStep(0.41f, 0.4f, 1.0f) == 0.4f, "fades out to the target, not past it");
    {   // the warp
        const float asp[3] = { 4.0f / 3.0f, 16.0f / 9.0f, 32.0f / 9.0f };
        int a, ch, x, y;
        for (a = 0; a < 3; ++a)
            for (ch = 0; ch < 3; ++ch) {
                const float k = PpLensK(1.0f, 1.5f, ch);  // the breathing's top
                float u, v;
                PpLensUv(0.5f, 0.5f, asp[a], k, &u, &v);
                CHECK(u == 0.5f && v == 0.5f, "the centre stays");
                for (y = 0; y <= PP_LENS_GY; ++y)
                    for (x = 0; x <= PP_LENS_GX; ++x) {
                        const float u0 = (float)x / PP_LENS_GX, v0 = (float)y / PP_LENS_GY;
                        PpLensUv(u0, v0, asp[a], k, &u, &v);
                        CHECK(u >= 0.0f && u <= 1.0f && v >= 0.0f && v <= 1.0f, "every sample inside the frame");
                        CHECK(fabsf(u - 0.5f) <= fabsf(u0 - 0.5f) + 1e-6f && fabsf(v - 0.5f) <= fabsf(v0 - 0.5f) + 1e-6f, "never outward");
                        CHECK(fabsf(u - u0) < 0.04f && fabsf(v - v0) < 0.04f, "gentle: at most 4 %% of the frame (%.3f %.3f)", u - u0, v - v0);
                    }
                PpLensUv(0.0f, 0.0f, asp[a], 0.0f, &u, &v);
                CHECK(u == 0.0f && v == 0.0f, "strength 0: the identity");
            }
        {
            float ur, vr, ub, vb, ug, vg;
            PpLensUv(1.0f, 1.0f, 16.0f / 9.0f, PpLensK(1.0f, 0.0f, 0), &ur, &vr);
            PpLensUv(1.0f, 1.0f, 16.0f / 9.0f, PpLensK(1.0f, 0.0f, 1), &ug, &vg);
            PpLensUv(1.0f, 1.0f, 16.0f / 9.0f, PpLensK(1.0f, 0.0f, 2), &ub, &vb);
            CHECK(ur < ug && ug < ub, "red further in than green than blue at the corner (%.4f %.4f %.4f)", ur, ug, ub);
            CHECK(ub - ur < 0.02f && ub - ur > 0.004f, "the fringe slight: %.4f of the width", ub - ur);
        }
        for (t = 0.0f; t < PP_LENS_BREATHE_S; t += 0.25f)
            CHECK(PpLensK(1.0f, t, 2) >= 0.0f && PpLensK(1.0f, t, 0) <= 0.1f, "the breathing stays gentle and blue never outward");
        CHECK(PpLensK(0.0f, 2.0f, 0) == 0.0f, "strength 0: k 0");
    }
}

// v3.43 REV343 PP343-001: the put-back's guard: a normal pass puts back once; a fault after the switch puts back once
// (the handler), the tail never runs; a fault in the handler's own put-back is not repeated; nothing armed = nothing
static int g_putBack;
static void Cleanup(int *armed) { if (PpOnceTake(armed)) ++g_putBack; }
static void TestOnce(void)
{
    int armed = 0, fault;
    for (fault = 0; fault < 3; ++fault) {
        g_putBack = 0;
        armed = 1;                       // FxSave succeeded
        if (fault == 1) Cleanup(&armed); // the handler (a fault in the chain): the tail is skipped
        else Cleanup(&armed);            // the tail
        if (fault == 2) Cleanup(&armed); // a fault after the tail's put-back: the handler finds nothing
        CHECK(g_putBack == 1 && armed == 0, "put back exactly once (case %d: %d)", fault, g_putBack);
    }
    g_putBack = 0;
    Cleanup(&armed);
    CHECK(g_putBack == 0, "nothing armed (FxSave failed): nothing put back");
    CHECK(!PpOnceTake(NULL), "no guard: nothing");
}

// v3.45 RB345: the read back's path choice (post_sim.h RbOrder / RbNote): the lockable target first; the path that worked
// first from then on; a path given up after RB_TRIES failures only if it never worked; off (one event) when every path
// is given up; nothing tried once off; a winner that fails is kept (LOST) and the next path takes over (SWITCH)
static void TestReadBack(void)
{
    RbState s;
    int o[RBP_N], n, i, ev, offs;
    RbInit(&s);
    n = RbOrder(&s, o);
    CHECK(n == 2 && o[0] == RBP_LOCKRT && o[1] == RBP_IMAGE && s.win == -1 && !s.off, "fresh: the lockable target, then the image surface");
    // dgVoodoo2 Direct3D 11 (the v3.43 log): the lockable target works at once
    CHECK(RbNote(&s, RBP_LOCKRT, RBS_OK, 0) == RBE_FIRST && s.win == RBP_LOCKRT, "D3D11: the first success is logged once");
    CHECK(RbNote(&s, RBP_LOCKRT, RBS_OK, 0) == RBE_NONE, "D3D11: the next successes are quiet");
    n = RbOrder(&s, o);
    CHECK(n == 2 && o[0] == RBP_LOCKRT, "D3D11: the lockable target stays first");
    // GOG's own wrapper without a lockable target: the image surface works, then goes first
    RbInit(&s);
    CHECK(RbNote(&s, RBP_LOCKRT, RBS_MAKE, 0x8876086CuL) == RBE_NONE, "stock: a first failure is quiet");
    CHECK(RbNote(&s, RBP_IMAGE, RBS_OK, 0) == RBE_FIRST && s.win == RBP_IMAGE, "stock: the image surface's success is the one line");
    n = RbOrder(&s, o);
    CHECK(n == 2 && o[0] == RBP_IMAGE && o[1] == RBP_LOCKRT, "stock: the image surface first now");
    CHECK(RbNote(&s, RBP_LOCKRT, RBS_COPY, 1) == RBE_NONE && RbGivenUp(&s, RBP_LOCKRT), "stock: the lockable target given up after 2");
    n = RbOrder(&s, o);
    CHECK(n == 1 && o[0] == RBP_IMAGE, "stock: only the image surface is tried");
    // no read back at all: two calls of two tries, then off, once; nothing tried after
    RbInit(&s);
    offs = 0;
    for (i = 0; i < 6; ++i) {
        int k;
        n = RbOrder(&s, o);
        for (k = 0; k < n; ++k) {
            ev = RbNote(&s, o[k], RBS_COPY, 0x8876086CuL);
            CHECK(ev == RBE_NONE || ev == RBE_OFF, "none: only quiet or off (%d)", ev);
            offs += ev == RBE_OFF;
        }
        CHECK(i < 2 ? n == 2 : n == 0, "none: call %d tries %d path(s)", i, n);
    }
    CHECK(offs == 1 && s.off && s.fail[RBP_LOCKRT] == 2 && s.fail[RBP_IMAGE] == 2 && s.step[RBP_IMAGE] == RBS_COPY &&
          s.hr[RBP_IMAGE] == 0x8876086CuL, "none: off logged once, after RB_TRIES each");
    CHECK(RbNote(&s, RBP_LOCKRT, RBS_OK, 0) == RBE_NONE && s.off, "off stays off (a late success is ignored)");
    // a winner that fails later: kept, the other path takes over, then the winner again
    RbInit(&s);
    RbNote(&s, RBP_LOCKRT, RBS_OK, 0);
    CHECK(RbNote(&s, RBP_LOCKRT, RBS_LOCK, 5) == RBE_LOST && !RbGivenUp(&s, RBP_LOCKRT), "a path that worked is never given up");
    CHECK(RbNote(&s, RBP_IMAGE, RBS_OK, 0) == RBE_SWITCH && s.win == RBP_IMAGE, "the other path takes over: one switch line");
    for (i = 0; i < 5; ++i) RbNote(&s, RBP_LOCKRT, RBS_COPY, 5);
    n = RbOrder(&s, o);
    CHECK(!s.off && n == 2 && o[0] == RBP_IMAGE && o[1] == RBP_LOCKRT, "the old winner still a fallback");
    CHECK(RbNote(&s, RBP_IMAGE, RBS_COPY, 5) == RBE_LOST && !s.off, "both have worked: never off");
    // bad input
    RbInit(&s);
    CHECK(RbNote(&s, -1, RBS_OK, 0) == RBE_NONE && RbNote(&s, RBP_N, RBS_COPY, 0) == RBE_NONE && s.win == -1, "no such path: nothing");
    RbNote(&s, RBP_IMAGE, 99, 0);
    CHECK(s.step[RBP_IMAGE] > RBS_OK && s.step[RBP_IMAGE] < RBS_N, "an unknown step stays a name index");
    for (i = 0; i < RBP_N; ++i) CHECK(kRbPathName[i][0] && kRbPathShort[i][0], "path names %d", i);
    for (i = 0; i < RBS_N; ++i) CHECK(kRbStepName[i][0], "step names %d", i);
}

// v3.47 PX347: the grade's pixel check. (1) The v3.46 log (SH4Refined.log 2026-11-24 18:45, dgVoodoo2 Direct3D 11): the
// v3.44 pattern under a sampler half a texel left (black past the edge) reproduces every value logged within 1 level
// and the "off" maxima, so the check read across cells; the shader is its sim. (2) The v3.47 pattern passes under any
// offset of up to 1 texel either way, clamp or black, and measures the offset. (3) A Clear that does not land: found in
// the source read back, the shader judged on what the source held.
static void PxmGrade(const float in[4], float out[4], const void *ctx)
{
    PpGradePixel((const PpGradeLook *)ctx, in, out);
    out[3] = 1.0f;
}
static void TestPx347(void)
{
    static const unsigned char kLog[PPG_N][3][3] = {  // the v3.46 log's "test colours" (three cells a line)
        { { 0 } },
        { { 25, 32, 25 }, { 84, 93, 82 }, { 164, 179, 160 } },
        { { 16, 20, 29 }, { 74, 82, 95 }, { 154, 169, 189 } },
        { { 26, 21, 14 }, { 96, 85, 69 }, { 195, 175, 143 } },
        { { 10, 10, 11 }, { 88, 88, 88 }, { 197, 197, 195 } } };
    static const int kLogOff[PPG_N] = { 0, 70, 77, 72, 88 };
    static PxmTex t;
    unsigned long cells[PX_CELLS], old[PX_CELLS];
    unsigned char o[PP_PX_N][3], ex[PP_PX_N][3], in[PP_PX_N][3];
    PxProbe p;
    int g, k, i, off, n, worst = 0, cases = 0, bx, oi, oj;
    float chg, exChg, wo = 0.0f;
    for (k = 0; k < PX_CELLS; ++k) cells[k] = 0xFF000000uL | (unsigned long)kPpPxIn[k][0] << 16 | (unsigned long)kPpPxIn[k][1] << 8 | kPpPxIn[k][2];
    CHECK(PX_W == 32 && PX_H == 4 && PxCol(0, PXC_MID) == 4 && PxCol(3, PXC_FIRST) == 24 && PxCol(3, PXC_LAST) == 31 &&
          PxRow(PXC_MID) == 2 && PxRow(PXC_TOP) == 0, "the pattern: 4 cells of 8 x 4, read at (8k + 4, 2)");
    for (g = PPG_PS2; g < PPG_N; ++g) {  // (1)
        PxmOld(cells, -1, -0.5f, -0.5f, 1, PxmGrade, &kPpGrade[g], PP_PX_DST, 0, old);
        for (k = 0; k < PP_PX_N; ++k)
            o[k][0] = (unsigned char)(old[k] >> 16), o[k][1] = (unsigned char)(old[k] >> 8), o[k][2] = (unsigned char)old[k];
        for (k = 0; k < 3; ++k)
            for (i = 0; i < 3; ++i) {
                const int d = abs((int)o[k][i] - (int)kLog[g][k][i]);
                if (d > worst) worst = d;
            }
        PpPxExpect(&kPpGrade[g], ex);
        CHECK(PpPxVerdict(o, ex, &off, &chg, &exChg) == PPX_OFF && abs(off - kLogOff[g]) <= 1,
              "v3.46's pattern half a texel off: FAILED, %d levels off (logged %d) (%d)", off, kLogOff[g], g);
        PxmOld(cells, -1, 0.0f, 0.0f, 0, PxmGrade, &kPpGrade[g], PP_PX_DST, 0, old);  // GOG's own wrapper: on the centres
        for (k = 0; k < PP_PX_N; ++k)
            o[k][0] = (unsigned char)(old[k] >> 16), o[k][1] = (unsigned char)(old[k] >> 8), o[k][2] = (unsigned char)old[k];
        CHECK(PpPxVerdict(o, ex, &off, &chg, &exChg) == PPX_OK, "v3.46's pattern on the texel centres: ok (%d off) (%d)", off, g);
    }
    CHECK(worst <= 1, "the v3.46 log = the grade's sim on half / half mixed cells, within %d level(s) (12 cells x 3)", worst);
    for (g = PPG_PS2; g < PPG_N; ++g)  // (2)
        for (bx = 0; bx < 2; ++bx)
            for (oi = -4; oi <= 4; ++oi)
                for (oj = -2; oj <= 2; ++oj) {
                    const float ox = 0.25f * (float)oi, oy = 0.25f * (float)oj;
                    float m;
                    PxmFill(&t, PX_W, PX_H, PX_CW, cells, PX_CELLS, -1);
                    PxmProbe(&t, ox, oy, bx, PxmGrade, &kPpGrade[g], PP_PX_DST, 0, &p);
                    for (k = 0; k < PP_PX_N; ++k)
                        o[k][0] = (unsigned char)(p.dst[k][PXC_MID] >> 16), o[k][1] = (unsigned char)(p.dst[k][PXC_MID] >> 8),
                        o[k][2] = (unsigned char)p.dst[k][PXC_MID];
                    PpPxExpect(&kPpGrade[g], ex);
                    CHECK(PpPxVerdict(o, ex, &off, &chg, &exChg) == PPX_OK && off <= 1, "v3.47 pattern ok at (%.2f, %.2f) %s (%d off) (%d)",
                          ox, oy, bx ? "black" : "clamp", off, g);
                    for (k = 0; k < PX_CELLS; ++k) CHECK(PxSrcHeld(cells[k], p.src[k], 0x00FFFFFFuL), "the source as asked (%d)", k);
                    m = PxEdgeOffset(&p, 8, &n);
                    CHECK(n >= 4 && fabsf(m - ox) <= 0.12f, "the offset measured %.3f for %.2f (%d edges) (%d)", m, ox, n, g);
                    if (fabsf(m - ox) > wo) wo = fabsf(m - ox);
                    ++cases;
                }
    printf("pixel check (v3.47): the v3.46 log reproduced within %d level(s); the new pattern ok in %d cases, the offset measured "
           "within %.3f texel\n", worst, cases, wo);
    {  // (3) the third cell's Clear lost (the v3.46 shadow check's source): found, then judged on the source as read back
        PxmFill(&t, PX_W, PX_H, PX_CW, cells, PX_CELLS, 2);
        PxmProbe(&t, -0.5f, -0.5f, 1, PxmGrade, &kPpGrade[PPG_BLEACH], PP_PX_DST, 0, &p);
        for (k = 0; k < PP_PX_N; ++k) {
            o[k][0] = (unsigned char)(p.dst[k][PXC_MID] >> 16), o[k][1] = (unsigned char)(p.dst[k][PXC_MID] >> 8), o[k][2] = (unsigned char)p.dst[k][PXC_MID];
            in[k][0] = (unsigned char)(p.src[k] >> 16), in[k][1] = (unsigned char)(p.src[k] >> 8), in[k][2] = (unsigned char)p.src[k];
        }
        CHECK(!PxSrcHeld(cells[2], p.src[2], 0x00FFFFFFuL) && PxSrcHeld(cells[1], p.src[1], 0x00FFFFFFuL), "a lost Clear: found in the source");
        PpPxExpect(&kPpGrade[PPG_BLEACH], ex);
        CHECK(PpPxVerdict(o, ex, &off, &chg, &exChg) == PPX_OFF, "a lost Clear: against the colours asked, FAILED");
        PpPxExpectFrom(&kPpGrade[PPG_BLEACH], in, ex);
        CHECK(PpPxVerdictIn(o, ex, in, &off, &chg, &exChg) == PPX_OK && off <= 1, "a lost Clear: on the source as read back, ok (%d)", off);
        CHECK(PpPxVerdictIn(in, ex, in, &off, &chg, &exChg) == PPX_SAME, "the source itself read back: SAME");
    }
    CHECK(PxSrcHeld(0x80000000uL, 0x81000000uL, 0xFF000000uL) && !PxSrcHeld(0x80000000uL, 0x82000000uL, 0xFF000000uL) &&
          PxSrcHeld(0x80000000uL, 0x80FFFFFFuL, 0xFF000000uL) && !PxSrcHeld(0xFF262626uL, 0x00000000uL, 0x00FFFFFFuL) &&
          PxSrcHeld(0xFF262626uL, 0x00272526uL, 0x00FFFFFFuL), "PxSrcHeld: 1 level, the mask's bytes only");
    memset(&p, 0, sizeof p);
    CHECK(PxEdgeOffset(&p, 8, &n) == 0.0f && n == 0, "a flat probe: no offset measurable");
}

// v3.61 MERGE: the read back's test patches (post_sim.h RbTpColour / RbTpOk; post.inc RbTpCheck before every pixel check):
// the RTX 5080 tester's zeros fail, a stale copy (the last try's colours) fails, a saturated / shifted / swapped copy fails,
// the patches as cleared pass (and within RB_TP_TOL), and the colours are distinct, never 0 or all ones
static void TestReadBackTrust(void)
{
    unsigned long got[RB_TP_N];
    int k, j, t, s, distinct = 1, plain = 1;
    for (t = 0; t < 4; ++t) {
        for (k = 0; k < RB_TP_N; ++k) got[k] = RbTpColour(k, t);
        CHECK(RbTpOk(got, t), "the patches as cleared pass (try %d)", t);
        for (k = 0; k < RB_TP_N; ++k) got[k] = 0;
        CHECK(!RbTpOk(got, t), "a copy of zeros fails (the tester's read back, try %d)", t);
        for (k = 0; k < RB_TP_N; ++k) got[k] = 0xFFFFFFFFul;
        CHECK(!RbTpOk(got, t), "a saturated copy fails (try %d)", t);
        for (k = 0; k < RB_TP_N; ++k) got[k] = RbTpColour(k, t + 1);
        CHECK(!RbTpOk(got, t), "a stale copy (the other try's colours) fails (try %d)", t);
        for (k = 0; k < RB_TP_N; ++k) got[k] = RbTpColour((k + 1) % RB_TP_N, t);
        CHECK(!RbTpOk(got, t), "a shifted copy fails (try %d)", t);
        for (k = 0; k < RB_TP_N; ++k) got[k] = RbTpColour(k, t);
        got[RB_TP_N - 1] = 0;
        CHECK(!RbTpOk(got, t), "one patch lost fails (try %d)", t);
    }
    for (k = 0; k < RB_TP_N; ++k) got[k] = RbTpColour(k, 0) + 0x02020202ul;
    CHECK(RbTpOk(got, 0), "a copy within %d levels a channel passes", RB_TP_TOL);
    for (k = 0; k < RB_TP_N; ++k) got[k] = RbTpColour(k, 0) - 0x00000003ul;
    CHECK(!RbTpOk(got, 0), "a copy 3 levels off in one channel fails");
    for (t = 0; t < 2; ++t)
        for (k = 0; k < RB_TP_N; ++k) {
            const unsigned long c = RbTpColour(k, t);
            for (s = 0; s < 32; s += 8) {
                const unsigned b = (unsigned)((c >> s) & 0xFFul);
                if (b == 0 || b == 0xFF) plain = 0;
                for (j = 0; j < RB_TP_N; ++j)
                    if (j != k && ((RbTpColour(j, t) >> s) & 0xFFul) == b) distinct = 0;
                if (((RbTpColour(k, t + 1) >> s) & 0xFFul) == b) distinct = 0;
            }
        }
    CHECK(plain, "no patch channel is 0 or 255");
    CHECK(distinct, "no two patches (nor a patch and the other try's) share a byte in a channel");
    CHECK(RbTpColour(-1, 0) == 0 && RbTpColour(RB_TP_N, 0) == 0, "out of range: 0");
}

// v3.66 WP366 (BL365): the bloom sky guard. The glow k x B over frame values lo .. hi (mean of 1000 values).
static float SkyEnergy(const PpBloomLook *L, float lo, float hi)
{
    float s = 0.0f;
    int i;
    for (i = 0; i < 1000; ++i) s += PpBright(L, lo + (hi - lo) * ((float)i + 0.5f) / 1000.0f);
    return L->k * s / 1000.0f;
}
static void TestSkyGuard(void)
{
    int v, f;
    PpBloomLook g;
    static const char *const kN[PPB_N] = { "Off", "Low", "Medium", "High", "Ultra" };
    CHECK(PpSkyOf(0, 0, 0, 1) == 0.0f && PpSkyOf(255, 10, 10, 1) == 1.0f && PpSkyOf(10, 10, 255, 1) == 1.0f &&
          PpSkyOf(200, 220, 240, 0) == 0.0f && fabsf(PpSkyOf(128, 64, 32, 1) - 128.0f / 255.0f) < 1e-6f,
          "the sky: max(r, g, b) / 255 of the fog while it is on, else 0");
    for (v = 0; v < PPB_N; ++v) {
        const PpBloomLook *L = &kPpBloom[v];
        float s;
        PpSkyGuard(L, 0.0f, &g);
        CHECK(!memcmp(&g, L, sizeof g), "black fog: %s unchanged", kN[v]);
        PpSkyGuard(L, 0.449f, &g);
        CHECK(!memcmp(&g, L, sizeof g), "fog 0.449 (below the guard): %s unchanged", kN[v]);
        PpSkyGuard(L, (float)(0.0 * HUGE_VAL), &g);
        CHECK(!memcmp(&g, L, sizeof g), "a NaN sky: %s unchanged", kN[v]);
        for (s = 0.0f; s <= 1.2f; s += 0.01f) {  // never stronger than the plain look, the threshold inside ps.1.1's range
            PpSkyGuard(L, s, &g);
            if (!(g.th >= L->th && g.th <= 1.0f && g.k <= L->k && g.k >= 0.5f * L->k - 1e-6f && g.gain == L->gain && g.up == L->up)) {
                CHECK(0, "%s at sky %.2f: th %.3f k %.3f out of the rules", kN[v], s, g.th, g.k);
                break;
            }
        }
        if (v == PPB_OFF) continue;
        PpSkyGuard(L, 0.95f, &g);  // the Water Prison's near-white sky [I]
        {
            const float plain = SkyEnergy(L, 0.0f, 0.95f), guarded = SkyEnergy(&g, 0.0f, 0.95f);
            CHECK(plain > 0.0f && guarded < 0.05f * plain, "fog 0.95, %s: the glow of frame values up to the sky %.4f -> %.4f "
                  "(under 5 %%)", kN[v], plain, guarded);
            CHECK(g.th == 1.0f && fabsf(g.k - 0.5f * L->k) < 1e-5f, "fog 0.95, %s: threshold %.2f -> 1.00, strength %.2f -> %.2f",
                  kN[v], L->th, L->k, g.k);
        }
        PpSkyGuard(L, 0.5f, &g);  // a mid-grey fog: the lamps (frame values 0.8 .. 1) keep most of their glow
        {
            const float plain = SkyEnergy(L, 0.8f, 1.0f), guarded = SkyEnergy(&g, 0.8f, 1.0f);
            CHECK(guarded >= 0.85f * plain, "fog 0.5, %s: the highlights' glow %.3f -> %.3f (a small change only)", kN[v], plain, guarded);
            CHECK(fabsf(g.th - (L->th > 0.56f ? L->th : 0.56f)) < 1e-6f, "fog 0.5, %s: threshold %.2f", kN[v], g.th);
        }
    }
    PpSkyGuard(&kPpBloom[PPB_HIGH], 0.95f, &g);
    printf("  sky guard: High at fog 0.95: threshold %.2f -> %.2f, strength %.2f -> %.2f\n", kPpBloom[PPB_HIGH].th, g.th,
           kPpBloom[PPB_HIGH].k, g.k);
    for (f = 0; f < 4; ++f) {  // the ease at 30 / 60 / 120 / 180 fps: frame-rate independent, 95 % in 0.5 s, no pop
        static const int kF[4] = { 30, 60, 120, 180 };
        const float dt = 1.0f / (float)kF[f];
        float c = 0.0f, at25 = -1.0f, maxStep = 0.0f;
        int k;
        for (k = 1; k <= kF[f] * 3 / 2; ++k) {  // 1.5 s from a black fog to 0.95
            const float n = PpSkyEase(c, 0.95f, dt);
            if (n - c > maxStep) maxStep = n - c;
            c = n;
            if (k == kF[f] / 4) at25 = c;
            if (k == kF[f] / 2)
                CHECK(c >= 0.95f * 0.95f - 1e-3f && c <= 0.95f, "ease %d fps: %.3f after 0.5 s (95 %% of 0.95)", kF[f], c);
        }
        CHECK(at25 > 0.95f * 0.70f && at25 < 0.95f * 0.85f, "ease %d fps: %.3f after 0.25 s (the same at every rate)", kF[f], at25);
        CHECK(maxStep < 0.95f * 0.45f, "ease %d fps: no step over 45 %% (%.3f)", kF[f], maxStep);
        CHECK(c == 0.95f, "ease %d fps: lands on the target within 1.5 s", kF[f]);
    }
    CHECK(PpSkyEase(-1.0f, 0.7f, 0.016f) == 0.7f, "ease: the first use takes the target");
    CHECK(PpSkyEase(0.2f, 0.7f, 0.0f) == 0.2f && PpSkyEase(0.2f, 0.7f, -1.0f) == 0.2f, "ease: no time, no step");
    {
        const float a = PpSkyEase(0.0f, 1.0f, 5.0f);
        CHECK(a > 0.4f && a < 0.5f, "ease: a 5 s gap (a load) is one capped step (%.3f), not a jump", a);
    }
}

// v3.86 BL: Bloom holds back on Refined's own pale fog: identical with Fog Off, a dark colour or World; the fog alone never
// passes the bright pass, a lamp does; no step when the fog fades, rows act at once; the four visions need nothing
static void TestFogHold(void)
{
    const float nan_ = (float)(0.0 * HUGE_VAL);
    int v, i, lv, cx;
    float s, a;
    PpBloomLook g, p;
    PpFogHold h;
    for (i = FOGC_GREY; i < FOGC_N; ++i)
        for (s = 0.0f; s <= 1.0f; s += 0.05f) {
            const float am = PpFogAmount(kFogColRgb[i], s);
            const int pale = i == FOGC_GREY || i == FOGC_WHITE;
            CHECK(am == (pale ? s : 0.0f), "%s fog, top %.2f: held back %.2f", kFogColName[i], s, am);
        }
    for (i = 0; i < 12; ++i) {  // v3.86 BW: the World colour by its stage: all but Subway (2) and Room 302 (1, 0x0A: never drawn)
        const int pale = i != 1 && i != 2 && i != 0x0A;
        CHECK(PpFogAmount(FogWorldRgb((unsigned)i), 0.96f) == (pale ? 0.96f : 0.0f), "World, stage %d: held back %d", i, pale);
    }
    CHECK(PpFogAmount(0xD8D8D8u, nan_) == 0.0f && PpFogAmount(0xD8D8D8u, -1.0f) == 0.0f && PpFogAmount(0xD8D8D8u, 3.0f) == 1.0f, "a top out of range");
    CHECK(fabsf(PpFogC(0xD8D8D8u) - FogLuma(0xD8D8D8u)) < 1e-6f && fabsf(PpFogC(0x5E4A34u) - FogLuma(0x5E4A34u)) < 1e-6f, "the brightness is fog_sim.h's");
    for (v = 0; v < PPB_N; ++v) {
        const PpBloomLook *L = &kPpBloom[v];
        for (s = 0.0f; s <= 1.0f; s += 0.01f) {  // no fog, or a dark one: bit for bit v3.85's look, whatever the sky
            PpSkyGuard(L, s, &p);
            for (i = 0; i < FOGC_N; ++i) {  // (World: the Subway, its one dark tint in play)
                const unsigned rgb = i == FOGC_WORLD ? FogWorldRgb(2) : kFogColRgb[i];
                if (i == FOGC_GREY || i == FOGC_WHITE) continue;
                h.c = PpFogC(rgb), h.a = PpFogAmount(rgb, 0.96f), h.key = 0;
                PpLookOver(L, s, &h, &g);
                if (memcmp(&g, &p, sizeof g)) CHECK(0, "%s, %s fog, sky %.2f: not identical", kPpName[PPE_BLOOM][v], kFogColName[i], s);
            }
            h.c = 0.85f, h.a = 0.0f;
            PpLookOver(L, s, &h, &g);
            CHECK(!memcmp(&g, &p, sizeof g), "%s, Fog Off, sky %.2f: identical", kPpName[PPE_BLOOM][v], s);
            h.a = 0.96f;  // under white fog: never weaker than the sky guard alone, inside ps.1.1's range, only the threshold moves
            PpLookOver(L, s, &h, &g);
            CHECK(g.th >= p.th && g.th <= 1.0f && g.gain == p.gain && g.k == p.k && g.up == p.up, "%s, white fog, sky %.2f: th %.3f", kPpName[PPE_BLOOM][v], s, g.th);
        }
        PpFogGuard(L, nan_, 0.9f, &g);
        CHECK(!memcmp(&g, L, sizeof g), "%s: a NaN brightness: unchanged", kPpName[PPE_BLOOM][v]);
        PpFogGuard(L, 0.85f, nan_, &g);
        CHECK(!memcmp(&g, L, sizeof g), "%s: a NaN strength: unchanged", kPpName[PPE_BLOOM][v]);
        if (v == PPB_OFF) {
            PpFogGuard(L, 0.85f, 0.96f, &g);
            CHECK(!memcmp(&g, L, sizeof g), "Bloom Off: unchanged");
            continue;
        }
        for (i = 0; i < 8; ++i) {  // Grey, White, then World: stages 3 .. 7 and an unmapped one (v3.86 BW)
            const unsigned rgb = i < 2 ? kFogColRgb[FOGC_GREY + i] : FogWorldRgb((unsigned)i + 1);
            const char *const nm = i < 2 ? kFogColName[FOGC_GREY + i] : "World";
            const float c = PpFogC(rgb);
            float was = L->th;
            for (lv = FOG_LOW; lv < FOG_N; ++lv)
                for (cx = 0; cx < 2; ++cx) {
                    const float top = cx ? FogCplxTop(lv) : kFogMaxA[lv];
                    float w, lampFar, lamp, worst = 0.0f;
                    PpFogGuard(L, c, PpFogAmount(rgb, top), &g);
                    for (a = 0.0f; a <= top; a += 0.02f)  // any wall that did not glow without the fog, behind any part of it
                        for (w = 0.0f; w <= L->th; w += 0.02f) {
                            const float b = PpBright(&g, w * (1.0f - a) + c * a);
                            if (b > worst) worst = b;
                        }
                    CHECK(worst < 1e-5f, "Bloom %s, %s %s%s: the fog itself glows %.4f", kPpName[PPE_BLOOM][v], nm, kFogName[lv], cx ? " Complex" : "", worst);
                    lamp = PpBright(&g, 1.0f), lampFar = PpBright(&g, (1.0f - 0.5f * top) + c * 0.5f * top);
                    CHECK(lamp >= 0.55f, "Bloom %s, %s %s%s: a lamp in front of it glows %.2f", kPpName[PPE_BLOOM][v], nm, kFogName[lv], cx ? " Complex" : "", lamp);
                    CHECK(lampFar >= 0.3f, "Bloom %s, %s %s%s: a lamp half way in glows %.2f", kPpName[PPE_BLOOM][v], nm, kFogName[lv], cx ? " Complex" : "", lampFar);
                }
            for (a = 0.0f; a <= 1.0f; a += 0.01f) {  // the strength moves the threshold evenly: no step
                PpFogGuard(L, c, a, &g);
                CHECK(g.th >= was - 1e-6f && g.th - was <= 0.01f, "Bloom %s, %s, %.2f thick: a step of %.3f", kPpName[PPE_BLOOM][v], nm, a, g.th - was);
                was = g.th;
            }
        }
    }
    {   // the user's case: the wall behind White Thick, Bloom High: white before, the fog's own white now
        const PpBloomLook *L = &kPpBloom[PPB_HIGH];
        const float c = PpFogC(0xD8D8D8u), m = 0.96f * c + 0.04f * 0.1f;
        float b0 = L->k * PpBright(L, m), b1;
        PpFogGuard(L, c, 0.96f, &g);
        b1 = g.k * PpBright(&g, m);
        if (b0 > 1.0f) b0 = 1.0f;
        CHECK(PpScreen(m, b0) >= 250.0f / 255.0f && PpScreen(m, b1) == m, "White Thick, Bloom High: %.0f -> %.0f of 255", 255.0f * PpScreen(m, b0), 255.0f * PpScreen(m, b1));
        printf("  fog hold: Bloom High: White Thick threshold %.2f -> %.2f, a far wall %.0f -> %.0f of 255", L->th, g.th, 255.0f * PpScreen(m, b0), 255.0f * PpScreen(m, b1));
        PpFogGuard(L, PpFogC(0x808080u), 0.75f, &g);
        printf("; Grey High %.2f\n", g.th);
    }
    for (i = 0; i < 4; ++i) {  // the fog's own fade in and a hard end, at 30 / 60 / 120 / 180 fps
        static const int kF[4] = { 30, 60, 120, 180 };
        const float dt = 1.0f / (float)kF[i];
        float k = 0.0f, maxDown = 0.0f;
        int n;
        h.c = 0.0f, h.a = 0.0f, h.key = 7;
        for (n = 0; n < kF[i]; ++n) {
            k = FogEase(k, FOGG_ON, dt);
            PpFogStep(&h, 0xD8D8D8u, PpFogAmount(0xD8D8D8u, 0.96f * k), 7, dt);
            if (h.a != 0.96f * k) CHECK(0, "fade in %d fps: held %.3f under a fog of %.3f", kF[i], h.a, 0.96f * k);
        }
        CHECK(h.a == 0.96f && fabsf(h.c - 0.847f) < 0.001f, "fade in %d fps: full", kF[i]);
        for (n = 1; n <= 3 * kF[i] / 2; ++n) {
            const float was = h.a;
            PpFogStep(&h, 0xD8D8D8u, 0.0f, 7, dt);
            if (was - h.a > maxDown) maxDown = was - h.a;
            if (n == kF[i] / 2) CHECK(h.a < 0.06f && h.a > 0.02f, "hard end %d fps: %.3f after 0.5 s", kF[i], h.a);
        }
        CHECK(h.a == 0.0f && maxDown < 0.96f * 0.45f, "hard end %d fps: eased to 0 (largest step %.3f)", kF[i], maxDown);
    }
    {   // v3.86 BW: World, from any stage to any other in play: its fog is gone at once, the next one fades in under the old hold
        float worst = 0.0f, glow = 0.0f;
        int from, to, n;
        for (v = PPB_OFF + 1; v < PPB_N; ++v)
            for (i = 0; i < 4; ++i)
                for (from = 2; from <= 8; ++from)
                    for (to = 2; to <= 8; ++to) {
                        static const int kF[4] = { 30, 60, 120, 180 };
                        const float dt = 1.0f / (float)kF[i], full = 1.0f - (float)exp(-6.0 * dt);
                        const unsigned a0 = FogWorldRgb((unsigned)from), a1 = FogWorldRgb((unsigned)to);
                        const PpBloomLook *L = &kPpBloom[v];
                        const float c1 = PpFogC(a1);
                        float k = 0.0f, was;
                        h.c = PpFogC(a0), h.a = PpFogAmount(a0, 0.96f), h.key = 7;
                        PpFogGuard(L, h.c, h.a, &g), was = g.th;
                        for (n = 0; n < kF[i]; ++n) {
                            float top, d, b;
                            k = FogEase(k, FOGG_ON, dt), top = 0.96f * k;
                            PpFogStep(&h, a1, PpFogAmount(a1, top), 7, dt);
                            PpFogGuard(L, h.c, h.a, &g);
                            d = fabsf(g.th - was), was = g.th;
                            if (d > worst) worst = d;
                            CHECK(d <= 0.32f * full + 0.02f, "World %d -> %d, Bloom %s, %d fps, frame %d: a step of %.3f", from, to, kPpName[PPE_BLOOM][v], kF[i], n, d);
                            b = c1 >= PP_FOG_PALE ? PpBright(&g, L->th * (1.0f - top) + c1 * top) : 0.0f;
                            if (b > glow) glow = b;
                        }
                        CHECK(h.a == PpFogAmount(a1, 0.96f) || h.a < 0.004f, "World %d -> %d: ends at %.3f", from, to, h.a);
                        CHECK(h.a < 0.004f || h.c == c1, "World %d -> %d: ends at the new brightness", from, to);
                    }
        printf("  World, stage to stage: largest threshold step %.3f a frame, the new fog glows at most %.3f for a moment\n", worst, glow);
        CHECK(glow < 0.12f, "World, stage to stage: the new fog glows %.3f", glow);
    }
    h.c = 0.85f, h.a = 0.96f, h.key = 7;
    PpFogStep(&h, 0x0A0A0Au, 0.0f, 8, 0.016f);
    CHECK(h.a == 0.0f, "White -> Black (a row): at once");
    PpFogStep(&h, 0x808080u, 0.75f, 9, 0.0f);
    CHECK(h.a == 0.75f && fabsf(h.c - 0.502f) < 0.001f, "Black -> Grey (a row): at once");
    PpFogStep(&h, 0x808080u, nan_, 9, 5.0f);
    CHECK(h.a > 0.3f && h.a < 0.75f, "a NaN amount: eased towards none (%.2f)", h.a);
    h.a = 0.5f, h.key = -1;
    PpFogStep(&h, 0x808080u, 0.0f, 3, 0.016f);
    CHECK(h.a == 0.0f, "the first use takes the value");
    // the four visions: Bloom itself never draws there, and the night visions' own glow starts above what their grey fog gives
    for (i = 5; i <= 8; ++i) CHECK(!PpWith(kPpBloomWith, i), "filter %d: no Bloom", i);
    for (i = VG_F_NV; i <= VG_F_MONO; ++i)
        for (v = 0; v < PPB_N; ++v) {
            VgLook vl;
            float most = 0.0f;
            for (lv = FOG_LOW; lv < FOG_N; ++lv) most = fmaxf(most, fmaxf(kFogMaxA[lv], FogCplxTop(lv)));
            most *= kFogSpecK[FOGX_NV] * PpFogC(kFogSpecRgb[FOGX_NV]);
            CHECK(VgLookFor(i, v, &vl) && most < vl.th - 0.05f, "filter %d, Bloom %s: the fog gives %.2f, the glow starts at %.2f", i, kPpName[PPE_BLOOM][v], most, vl.th);
        }
}

// v3.81 E2: the vision glow (Vg*): which filters, k = vision + Bloom capped, the cap below white, the auto-gain, the easing,
// the shaders' forms and constants
static void TestVisionGlow(void)
{
    VgLook v;
    float c[8][4], o[3], A, t;
    static const float one[3] = { 1, 1, 1 }, zero[3] = { 0, 0, 0 }, dim[3] = { 0.1f, 0.1f, 0.1f };
    int f, b, r, i, at, ok;
    const char *why;
    for (f = 0, ok = 1; f < PP_FILTERS; ++f)
        if ((VgKind(f) != VG_NONE) != (f == 5 || f == 6 || f == 11)) ok = 0;
    CHECK(ok, "glow: exactly Night Vision, Night Mono and Infrared Vision");
    CHECK(!VgLookFor(0, PPB_ULTRA, &v) && !VgLookFor(7, PPB_ULTRA, &v) && !VgLookFor(8, PPB_OFF, &v), "glow: none under None, Thermal, Spirit Vision");
    CHECK(VgLookFor(5, PPB_OFF, &v) && fabsf(v.k - 1.2f) < 1e-5f, "glow NV, Bloom Off: k 1.2 (works with Bloom Off) %.2f", v.k);
    CHECK(VgLookFor(6, PPB_OFF, &v) && fabsf(v.k - 1.0f) < 1e-5f, "glow Mono, Bloom Off: k 1.0 %.2f", v.k);
    CHECK(VgLookFor(11, PPB_OFF, &v) && fabsf(v.k - 1.6f) < 1e-5f && v.tint[0] > 0.9f && v.tint[1] > 0.9f, "glow IR: k 1.6, white %.2f", v.k);
    CHECK(VgLookFor(5, PPB_LOW, &v) && v.k > 1.2f && fabsf(v.k - VG_K_CAP) < 1e-5f, "glow NV + Bloom Low adds, capped at 2.2 (%.2f)", v.k);
    CHECK(VgLookFor(6, PPB_LOW, &v) && fabsf(v.k - 2.1f) < 1e-5f, "glow Mono + Bloom Low = 1.0 + 1.1 (%.2f)", v.k);
    for (f = 5, ok = 1; f <= 11; f += 1)
        for (b = 0; b < PPB_N; ++b)
            if (VgLookFor(f, b, &v) && (v.k > VG_K_CAP + 1e-5f || v.th < 0.2f || v.th > 0.6f)) ok = 0;
    CHECK(ok, "glow: k never above the cap, the threshold in 0.2 .. 0.6 at every Bloom level");
    CHECK(PsLint(kPsVgComp, 64, &at, &why) == PSL_OK, "glow composite: proven forms (%s at %d)", why, at);
    CHECK(PsLint(kPsVgAdapt, 64, &at, &why) == PSL_OK, "glow adapt: proven forms (%s at %d)", why, at);
    for (f = 5, ok = 1; f <= 11; ++f)
        for (b = 0; b < PPB_N; ++b) {
            if (!VgLookFor(f, b, &v)) continue;
            VgCompConsts(&v, c);
            for (r = 0; r < 8; ++r) for (i = 0; i < 4; ++i) if (c[r][i] < -1.0f || c[r][i] > 1.0f) ok = 0;
        }
    for (t = 0.0f; t < 1.0f; t += 0.05f) {
        VgAdaptConsts(t, 0, c);
        for (r = 0; r < 8; ++r) for (i = 0; i < 4; ++i) if (c[r][i] < -1.0f || c[r][i] > 1.0f) ok = 0;
    }
    CHECK(ok, "glow: every constant in -1 .. 1");
    // the cap: the strongest glow (k 2.2, a fully bright frame and mean) over a frame at 0.95 stays below white
    VgLookFor(11, PPB_ULTRA, &v);
    VgCompPixel(&v, one, 1.0f, o);
    CHECK(o[0] <= VG_CAP + 1e-5f && o[1] <= VG_CAP + 1e-5f && o[2] <= VG_CAP * 1.05f, "glow: at most the cap (%.3f %.3f %.3f)", o[0], o[1], o[2]);
    CHECK(PpScreen(o[1], 0.95f) < 0.995f && PpScreen(o[1], 0.0f) < 0.9f, "glow: never fully white (0.95 -> %.3f, black -> %.3f)", PpScreen(o[1], 0.95f), PpScreen(o[1], 0.0f));
    CHECK(o[1] > 0.8f, "glow IR Ultra blinds: a lamp at the cap (%.3f)", o[1]);
    // the auto-gain: a dim glow in a dark room (m 0) vs a bright place (m 0.5): about (1 + B m) more
    VgLookFor(5, PPB_OFF, &v);
    {
        float d0[3], d1[3];
        VgCompPixel(&v, dim, 0.0f, d0);
        VgCompPixel(&v, dim, 0.5f, d1);
        CHECK(d0[1] > 0.05f && d0[1] < 0.2f, "glow NV dark room: a lamp's glare, not a white-out (%.3f)", d0[1]);
        CHECK(fabsf(d1[1] / d0[1] - (1.0f + VG_BOOST * 0.5f)) < 0.02f, "glow: a bright place x (1 + B m) (%.3f)", d1[1] / d0[1]);
        CHECK(d0[1] > d0[0] * 2.0f && d0[1] > d0[2] * 2.0f, "glow NV green");
        VgCompPixel(&v, zero, 1.0f, d1);
        CHECK(d1[1] == 0.0f, "glow: nothing bright, nothing added");
    }
    // the easing: fresh = the mean at once; up 95 % in 0.5 s, down 2 s (steps of VG_TICK_S)
    A = VgAdaptStep(0.3f, one, 0.0f, 1);
    CHECK(fabsf(A - 1.0f) < 1e-4f, "ease: a new pair takes the mean at once (%.3f)", A);
    for (A = 0.0f, i = 0; i < 5; ++i) A = VgAdaptStep(A, one, VG_TICK_S, 0);
    CHECK(A > 0.93f && A < 0.97f, "ease: up to about 95 %% in 0.5 s (%.3f)", A);
    for (A = 1.0f, i = 0; i < 5; ++i) A = VgAdaptStep(A, zero, VG_TICK_S, 0);
    CHECK(A > 0.4f, "ease: down slowly (0.5 s: still %.3f)", A);
    for (; i < 20; ++i) A = VgAdaptStep(A, zero, VG_TICK_S, 0);
    CHECK(A < 0.07f, "ease: down to about 5 %% in 2 s (%.3f)", A);
    A = VgAdaptStep(0.0f, one, 5.0f, 0);
    CHECK(A < 0.8f && A > 0.5f, "ease: a 5 s gap is one capped step (%.3f)", A);
    CHECK(VgRate(-1.0f, 1.0f) == 0.0f && VgRate(0.1f, 0.0f) == 0.0f, "ease: no step for a bad time");
}

// v3.81 E3: Darkness (post_sim.h Dk*)
static void TestDarkness(void)
{
    int at, v, k, i;
    const char *why = "";
    float a;
    DkLook L;
    CHECK(PsLint(kPsPpDark, 64, &at, &why) == PSL_OK, "darkness: proven forms (%s at %d)", why, at);
    // the words (the ini's, fxrows.inc's order; new values only at the end)
    // v3.91 DROW: the user's five steps (Off, Low, Medium, High, Ultra); the old words are read by dark_sim.h DsFromOldWord
    CHECK(DK_N == 21 && DS_N == 21 && DkParse("Off") == DK_OFF && DkParse("low") == DK_LOW && DkParse(" HIGH ") == DK_HIGH &&
          DkParse("Medium") == DK_MEDIUM && DkParse("ultra") == DK_ULTRA && DkParse("3") == DK_HIGH && DkParse("Pitch Black") == DK_PITCH, "darkness: words");  // v3.91 PITCH: the user's last step
    CHECK(DkParse("6") == -1 && DkParse("") == -1 && DkParse("Ultr") == -1 && DkParse(NULL) == -1 && DkParse("Pitch") == -1,
          "darkness: not values");
    // v3.91 DROW: the pass is the Options page's stand-in; it draws on the page only. v3.119.0 DKBACK: weaker than play, never black, each step darker
    for (v = DK_LOW; v < DK_N && v < DS_N; ++v) {
        DkLook P, Q, *const p = &P, *const q = &Q;  // v4.7.0 BARS: a step is 5 %: a quarter of the way from one old step to the next
        DkLookAt(v, 1.0f, &P), DkLookAt(v - 1, 1.0f, &Q);
        if (v % DK_WAS == 0) CHECK(!memcmp(p, &kDkLook[v / DK_WAS], sizeof P), "darkness: %d %% is as it was", 5 * v);
        CHECK(p->e >= kDsLook[v].b && p->e - p->s >= kDsLook[v].k && p->p == 0.0f, "darkness: the stand-in is not darker than play (%d)", v);
        CHECK(p->e >= 0.7f - 1e-6f && p->e <= q->e - 0.039f / DK_WAS && p->e - p->s <= q->e - q->s - 0.029f / DK_WAS && p->e - p->s > p->e, "darkness: the page's picture stays visible and shows every step (%d)", v);
        CHECK(DkStandIn(0, v, 0, 0) == v, "darkness: the page shows the row's own step (%d)", v);
    }
    CHECK(!DkPicNoBack(DK_OFF, 0, 0) && !DkPicNoBack(DK_OFF, 1, 0) && !DkPicNoBack(DK_LOW, 0, 0) && !DkPicNoBack(DK_MEDIUM, 0, 0) && DkPicNoBack(DK_LOW, 1, 0) &&
              DkPicNoBack(DK_MEDIUM, 1, 1) && DkPicNoBack(DK_HIGH, 0, 0) && DkPicNoBack(DK_ULTRA, 0, 0) && DkPicNoBack(DK_PITCH, 0, 0) && DkPicNoBack(DK_PITCH, 1, 0),
          "darkness: a pause picture darker than Medium is no page's backdrop, a darker one than Off not the Darkness row's page's");
    CHECK(!DkPicNoBack(DK_HIGH, 0, 1) && !DkPicNoBack(DK_ULTRA, 0, 1) && !DkPicNoBack(DK_PITCH, 0, 1) && DkPicNoBack(DK_PITCH, 1, 1) && !DkPicNoBack(DK_OFF, 1, 1),
          "darkness: ... but one lit by her own light is, except on the Darkness row's page");
    CHECK(DkStandIn(0, DK_ULTRA, 0, 0) == DK_ULTRA && DkStandIn(1, DK_ULTRA, 0, 0) == DK_OFF && DkStandIn(3, DK_ULTRA, 0, 0) == DK_OFF,
          "darkness: the old pass draws on the Options page only: not in the scene, not over the pause picture drawn again");
    CHECK(DkStandIn(0, DK_HIGH, 1, 0) == DK_OFF && DkStandIn(0, DK_HIGH, 0, 1) == DK_OFF && DkStandIn(0, DK_N, 0, 0) == DK_OFF,
          "darkness: not over a picture that has it already, not while the row is grey");
    for (v = 0; v <= DK_PITCH / DK_WAS; ++v) CHECK(DkParse(kDkName[v]) == v * DK_WAS, "darkness: each name reads back %d", v);
    CHECK(DkLevel(-1) == DK_OFF && DkLevel(DK_N) == DK_OFF && DkLevel(DK_HIGH) == DK_HIGH, "darkness: level clamp");
    // the vision gate: lifted under the three night visions, and under Thermal Vision (v3.86 PV, the user's choice)
    for (v = 0; v < 14; ++v)
        CHECK(DkGate(v) == !(v == VG_F_NV || v == VG_F_MONO || v == VG_F_IR || v == DK_F_THERMAL), "darkness: vision gate filter %d", v);
    CHECK(DkGate(0) && DkGate(8) && !DkGate(7), "v3.86: no filter and Spirit Vision keep the darkness, Thermal Vision not");
    // v3.86 PV: the strength by pass: the page and the pause picture drawn again full, the scene and a cut-scene's pause eased
    CHECK(DkPassA(0, 0, 0.2f) == 1.0f && DkPassA(0, 1, 0.0f) == 1.0f && DkPassA(1, 0, 0.2f) == 0.2f && DkPassA(3, 2, 0.0f) == 1.0f &&
          DkPassA(3, 1, 0.3f) == 0.3f, "v3.86: the darkness' strength by pass");
    // the phase gate and the ease
    CHECK(DkTarget(DK_LOW, 1, 0) == 1 && DkTarget(DK_LOW, 1, 1) == 0 && DkTarget(DK_LOW, 1, 2) == -1 &&
          DkTarget(DK_LOW, 0, 0) == -1 && DkTarget(DK_OFF, 1, 0) == 0, "darkness: play 1, cut-scene 0, pause / menu hold, Off 0");
    for (a = 0.0f, i = 0; i < 30; ++i) a = DkStep(a, 1, 1.0f / 60.0f);
    CHECK(a == 1.0f, "darkness: in within 0.5 s (%.3f)", a);
    for (i = 0; i < 15; ++i) a = DkStep(a, 0, 1.0f / 60.0f);
    CHECK(a > 0.45f && a < 0.55f, "darkness: half out at 0.25 s (%.3f)", a);
    for (i = 0; i < 16; ++i) a = DkStep(a, 0, 1.0f / 60.0f);
    CHECK(a == 0.0f, "darkness: out within 0.5 s (%.3f)", a);
    CHECK(DkStep(0.3f, -1, 0.1f) == 0.3f && DkStep(0.3f, 1, -1.0f) == 0.3f && DkStep(0.0f, 1, 9.0f) == 0.5f &&
          DkStep(-5.0f, -1, 0.1f) == 0.0f, "darkness: hold, a bad time, a capped step, a bad strength");
    // the look: strength 0 = the frame; each level darker than the one before; monotonic; the lights lose the most
    for (k = 0; k <= 10; ++k) {
        const float in[3] = { k / 10.0f, k / 10.0f, k / 10.0f };
        float o[3];
        DkLookAt(DK_ULTRA, 0.0f, &L), DkPixel(&L, in, o);
        CHECK(fabsf(o[0] - in[0]) < 1e-5f && fabsf(o[2] - in[2]) < 1e-5f, "darkness: strength 0 is the plain frame (%d)", k);
    }
    for (v = DK_LOW; v < DK_N; ++v) {
        float s;
        for (s = 0.25f; s <= 1.0f; s += 0.25f) {
            float prev = -1.0f;
            DkLookAt(v, s, &L);
            for (k = 0; k <= 255; ++k) {
                const float in[3] = { k / 255.0f, k / 255.0f, k / 255.0f };
                float o[3];
                DkPixel(&L, in, o);
                if (!(o[0] >= prev - 1e-6f) || !(o[0] <= in[0] + 1e-6f) || !(o[0] >= 0.0f)) {
                    CHECK(0, "darkness: level %d at %.2f monotonic and never brighter (grey %d: %.4f after %.4f)", v, s, k, o[0], prev);
                    break;
                }
                prev = o[0];
            }
        }
    }
    {
        static const float kGrey[3] = { 0.2f, 0.5f, 1.0f };
        float o[DK_N][3][3];
        for (v = DK_LOW; v < DK_N; ++v)
            for (i = 0; i < 3; ++i) {
                const float in[3] = { kGrey[i], kGrey[i], kGrey[i] };
                DkLookAt(v, 1.0f, &L), DkPixel(&L, in, o[v][i]);
            }
        for (i = 0; i < 3; ++i)
            CHECK(o[DK_MEDIUM][i][0] < o[DK_LOW][i][0] && o[DK_HIGH][i][0] < o[DK_MEDIUM][i][0] && o[DK_ULTRA][i][0] < o[DK_HIGH][i][0],
                  "darkness: each level darker (grey %.1f)", kGrey[i]);
        // v3.91 DROW: the user's "lamps stay lit": the opposite of the old pass, which took most off the lit parts
        for (v = DK_LOW; v < DK_PITCH; ++v) CHECK(o[v][2][0] / 1.0f > o[v][0][0] / 0.2f, "darkness: a lamp keeps more than the dim parts (%d)", v);
        // v3.119.0 DKBACK: the page's picture stays visible at every step (was: Ultra's shadows black, Pitch Black nothing at all)
        for (i = 0; i < 9; ++i)
            CHECK(o[DK_PITCH][i / 3][i % 3] >= 0.69f * kGrey[i / 3] && o[DK_PITCH][i / 3][i % 3] < o[DK_ULTRA][i / 3][i % 3],
                  "darkness: Pitch Black: the page's picture is still there, darker than Ultra's (%d: %.3f)", i, o[DK_PITCH][i / 3][i % 3]);
        CHECK(o[DK_LOW][1][0] > 0.3f, "darkness: Low keeps a mid grey readable (%.3f)", o[DK_LOW][1][0]);
    }
    {  // colours keep their hue (one factor per pixel)
        const float in[3] = { 0.8f, 0.4f, 0.2f };
        float o[3];
        DkLookAt(DK_HIGH, 1.0f, &L), DkPixel(&L, in, o);
        CHECK(o[0] > o[1] && o[1] > o[2] && o[2] >= 0.0f, "darkness: a warm colour stays warm");
    }
    {  // the constants fit ps.1.1 (-1 .. 1) and keep the alpha
        float c[8][4];
        for (v = DK_LOW; v < DK_N; ++v) {
            int r, ok = 1;
            DkLookAt(v, 1.0f, &L), DkConsts(&L, c);
            for (r = 0; r < 8; ++r)
                for (i = 0; i < 4; ++i) ok &= c[r][i] >= -1.0f && c[r][i] <= 1.0f;
            CHECK(ok, "darkness: constants in range (level %d)", v);
            CHECK(c[0][3] == 0.0f && c[2][3] == 0.0f && c[3][3] == 1.0f && c[4][3] == 0.0f, "darkness: alpha kept (level %d)", v);
        }
    }
}

// v3.88 G: the pause: no scene pass over a frozen picture, the lens and Darkness stand, the check line's edges
static void TestPause(void)
{
    static const int kFps[4] = { 30, 60, 120, 180 };
    int pic, back, ours, i, s;
    for (ours = 0; ours < 2; ++ours)
        for (pic = 0; pic < 4; ++pic)
            for (back = 0; back < 2; ++back) {
                const int copy = ThCopyDrawnNow(pic, back ? 9 : 8, 9);
                CHECK(PpSceneOn(0, 1, copy, ours) && PpSceneOn(1, 0, copy, ours) && !PpSceneOn(1, 1, copy, ours), "play and cut-scenes: picture %d", pic);
                CHECK(PpSceneOn(2, 0, copy, ours) == (ours && pic != 2 && !(pic == 3 && back)), "phase 2, picture %d, copy drawn %d, ours %d", pic, copy, ours);
                CHECK(!PpSceneOn(3, 0, copy, ours), "no other phase");
            }
    CHECK(!PpSceneOn(2, 0, ThCopyDrawnNow(3, 9, 9), 1), "the floating menu's photo frame (phase 2, picture 3): no second Bloom, Grading, Lens, Darkness");
    CHECK(PpSceneOn(0, 0, ThCopyDrawnNow(3, 9, 9), 0), "the first live frame (phase 0, picture 3): drawn");
    CHECK(LnHolds(1, 2) && !LnHolds(1, 0) && !LnHolds(1, 1) && !LnHolds(0, 2), "the lens is held in the pause only");
    for (s = 0; s < 4; ++s) {  // the lens at a near ghost and Darkness: the first live frame as the last one before the pause
        const float dt = 1.0f / (float)kFps[s];
        float ln = 1.0f, dk = 1.0f;
        for (i = 0; i < 20 * kFps[s]; ++i) {
            if (!LnHolds(1, 2)) ln = PpLensStep(ln, LnTarget(0, 0, -1.0f, 0), dt);
            dk = DkStep(dk, DkTarget(DK_HIGH, 1, 2), dt);
        }
        ln = PpLensStep(ln, LnTarget(1, 1, 0.0f, 0), dt), dk = DkStep(dk, DkTarget(DK_HIGH, 1, 0), dt);
        CHECK(ln == 1.0f && dk == 1.0f, "a pause of 20 s at %d fps: lens %.3f, darkness %.3f", kFps[s], ln, dk);
    }
    {   // the check line: live x 3, the photo's frame, frozen x 5, live: one opening, one closing; then the floating menu's single one
        static const int kPh[14] = { 0, 0, 0, 0, 2, 2, 2, 2, 2, 0, 0, 2, 0, 0 };
        PeHist h;
        int open = 0, close = 0;
        memset(&h, 0, sizeof h);
        for (i = 0; i < 14; ++i) {
            int e;
            h.now.phase = kPh[i], h.now.sub = i;
            e = PeStep(&h);
            CHECK(h.h[0].sub == i && h.now.sub == 0, "the newest frame is h[0]");
            open += e == PE_OPEN, close += e == PE_CLOSE;
            CHECK((e == PE_OPEN) == (i == 4 || i == 11) && (e != PE_OPEN || (h.h[1].sub == i - 1 && h.h[2].sub == i - 2)), "opened at %d", i);
            CHECK((e == PE_CLOSE) == (i == 9 || i == 12) && (e != PE_CLOSE || h.frozen == (i == 9 ? 5 : 1)), "closed at %d after %d", i, h.frozen);
        }
        CHECK(open == 2 && close == 2, "each edge once (%d, %d)", open, close);
    }
}

int main(void)
{
    TestPause();  // v3.88 G
    TestDarkness();  // v3.81 E3
    TestVisionGlow();  // v3.81 E2
    TestSkyGuard();  // v3.66 WP366
    TestFogHold();  // v3.86 BL
    TestReadBackTrust();  // v3.61 MERGE
    TestPx347();  // v3.47 PX347
    TestReadBack();  // v3.45 RB345
    TestOnce();
    TestParse();
    TestFilters();
    TestPlan();
    TestBright();
    TestBloomMigrate();  // v3.52 FX352
    TestGrade();
    TestGrade344();  // v3.44 CS344
    TestLens();
    printf("post_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
