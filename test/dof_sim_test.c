// v3.43 DF343: native test of src\dof_sim.h (test\build_dof_test.cmd): the ini values, the slice plans for every focus
// and strength against an emulation of the stencil marking (every view depth gets the level its distance from the focus
// asks for; the blur never falls as the distance grows), the projection guard, the focus filter, the gate, the focus
// pick (cut-scene focus, player, first person), the depth probe's verdicts, the preview's mode, the card's sample depth.
// v3.47 DF347: the ramps (monotone in depth, no step over a quarter level, the first blur a quarter, each ramp centred on
// v3.46's step), the composite's draws (every code a blend of two levels), the pause's depth map (any strength's codes
// from it as from the depth), the card, the draws a frame.
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../src/dof_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// the game's camera (0x41CB60 with n 50, f 40000)
static const float kN = 50.0f, kF = 40000.0f;
static float P22(void) { return -kN / (kF - kN); }
static float P32(void) { return kF * kN / (kF - kN); }

static void TestParse(void)
{
    CHECK(DofParseMode("Off") == DOF_OFF && DofParseMode("0") == DOF_OFF && DofParseMode("none") == DOF_OFF, "Off");
    CHECK(DofParseMode("Cut-scenes") == DOF_CUT && DofParseMode("cutscenes") == DOF_CUT && DofParseMode("Cut scenes") == DOF_CUT &&
          DofParseMode("1") == DOF_CUT, "Cut-scenes");
    CHECK(DofParseMode("Always") == DOF_ALWAYS && DofParseMode("ON") == DOF_ALWAYS && DofParseMode("2") == DOF_ALWAYS, "Always");
    CHECK(DofParseMode("") == -1 && DofParseMode(NULL) == -1 && DofParseMode("3") == -1 && DofParseMode("Alway") == -1 &&
          DofParseMode("Alwayss") == -1, "not values");
    // v3.45 QS345: Low / Medium / High (0 / 1 / 2); legacy (no marker): v3.43 / v3.44's Low / 0 = Medium, High / 1 = High
    CHECK(DofParseStrength("Low", 0) == DOFS_LOW && DofParseStrength("medium", 0) == DOFS_MEDIUM && DofParseStrength("high", 0) == DOFS_HIGH &&
          DofParseStrength("0", 0) == DOFS_LOW && DofParseStrength("1", 0) == DOFS_MEDIUM && DofParseStrength("2", 0) == DOFS_HIGH, "strength");
    CHECK(DofParseStrength("Low", 1) == DOFS_MEDIUM && DofParseStrength("0", 1) == DOFS_MEDIUM && DofParseStrength("High", 1) == DOFS_HIGH &&
          DofParseStrength("1", 1) == DOFS_HIGH && DofParseStrength("Medium", 1) == DOFS_MEDIUM, "strength, legacy");
    CHECK(DofParseStrength("Strong", 0) == -1 && DofParseStrength("", 0) == -1 && DofParseStrength(NULL, 0) == -1 && DofParseStrength("4", 1) == -1,
          "strength not values");
    CHECK(DOFS_N == 4 && !strcmp(kDofStrName[DOFS_LOW], "Low") && !strcmp(kDofStrName[DOFS_MEDIUM], "Medium") && !strcmp(kDofStrName[DOFS_HIGH], "High") &&
          !strcmp(kDofStrName[DOFS_ULTRA], "Ultra"), "strength names (v3.59 DF359: + Ultra)");
    // v3.59 DF359: Ultra (or 3) is new and has no legacy meaning; High stays the word for the (new) High
    CHECK(DofParseStrength("Ultra", 0) == DOFS_ULTRA && DofParseStrength("ULTRA", 1) == DOFS_ULTRA && DofParseStrength("3", 0) == DOFS_ULTRA &&
          DofParseStrength("3", 1) == DOFS_ULTRA && DofParseStrength("Ultr", 0) == -1 && DofParseStrength("Ultras", 0) == -1, "Ultra");
    CHECK(DofParseStrength("High", 0) == DOFS_HIGH && DofParseStrength(kDofStrName[DOFS_HIGH], DOF_STR_MARK) == DOFS_HIGH,
          "v3.59 DF359: a stored High reads as the new High (no migration)");
    {   // v3.59 DF359: the start's note and the marker raise
        int note, k;
        CHECK(DofStrNotice(345, DOFS_HIGH, 1, &note) && note, "a v3.58 High: noted, marker raised");
        CHECK(DofStrNotice(345, DOFS_MEDIUM, 1, &note) && note, "a v3.58 Medium: noted");
        CHECK(DofStrNotice(345, DOFS_LOW, 1, &note) && !note, "a v3.58 Low (unchanged): marker raised, no note");
        CHECK(DofStrNotice(345, DOFS_MEDIUM, 0, &note) && !note, "no value in the ini (the default Medium): no note");
        CHECK(!DofStrNotice(DOF_STR_MARK, DOFS_HIGH, 1, &note) && !note, "a v3.59 ini: nothing to do");
        CHECK(!DofStrNotice(400, DOFS_HIGH, 1, &note) && !note, "a later marker: nothing to do");
        CHECK(DofStrNotice(0, DOFS_HIGH, 1, &note) && note, "no marker (the caller's legacy path writes it): noted");
        for (k = 0; k < DOFS_N; ++k) CHECK(DofStrWriteOrder(k, 0) == (k == DOFS_LOW ? DOFW_MARK_VALUE : DOFW_VALUE_MARK), "write order %d", k);
        CHECK(DOF_STR_MARK >= DOF_STR_VER, "the new marker is not legacy (a v3.58 reading it keeps Low as Low)");
    }
    {   // the one-time migration
        int rw, mk, v;
        v = DofStrMigrate("Low", 0, &rw, &mk);  // the user's v3.44 ini
        CHECK(v == DOFS_MEDIUM && rw && mk, "v3.44 Low -> Medium, rewritten, marked");
        v = DofStrMigrate("0", 0, &rw, &mk);
        CHECK(v == DOFS_MEDIUM && rw && mk, "v3.44 0 -> Medium");
        v = DofStrMigrate("High", 0, &rw, &mk);
        CHECK(v == DOFS_HIGH && !rw && mk, "v3.44 High stays High (no rewrite), marked");
        v = DofStrMigrate("1", 0, &rw, &mk);
        CHECK(v == DOFS_HIGH && rw && mk, "v3.44 1 -> written as High (1 would read Medium after the marker)");
        v = DofStrMigrate("Medium", 0, &rw, &mk);
        CHECK(v == DOFS_MEDIUM && !rw && mk, "no marker, already Medium (a fresh v3.45 ini): only marked");
        v = DofStrMigrate("bogus", 0, &rw, &mk);
        CHECK(v == -1 && !rw && mk, "not a value: not rewritten, marked");
        v = DofStrMigrate("Low", DOF_STR_VER, &rw, &mk);
        CHECK(v == DOFS_LOW && !rw && !mk, "after the marker a Low stays Low");
        v = DofStrMigrate("1", DOF_STR_VER, &rw, &mk);
        CHECK(v == DOFS_MEDIUM && !rw && !mk, "after the marker 1 = Medium");
        v = DofStrMigrate("High", 400, &rw, &mk);
        CHECK(v == DOFS_HIGH && !rw && !mk, "a later marker");
        v = DofStrMigrate(kDofStrName[DofStrMigrate("Low", 0, &rw, &mk)], DOF_STR_VER, &rw, &mk);
        CHECK(v == DOFS_MEDIUM && !rw && !mk, "the rewritten value read at the next start: Medium, nothing to do");
    }
    CHECK(!strcmp(kDofModeName[DofParseMode("cutscenes")], "Cut-scenes"), "the name written back");
}

// ---------------------------------------------------------------- v3.47 DF347: the ramps
// v3.46's tables (the steps the ramps are centred on): far ratios, near ratios, the whole level of each code
static const float kV346FarR[5] = { 1.25f, 1.6f, 2.2f, 3.2f, 5.0f };
static const float kV346NearR[2] = { 0.7f, 0.5f };
static const unsigned char kV346Lv[3][11] = {  // v3.59 DF359: v3.46's Low / Medium / High (not indexed by DOFS_*)
    { 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1 }, { 0, 0, 1, 1, 2, 2, 0, 0, 0, 0, 1 }, { 0, 1, 2, 3, 3, 3, 0, 0, 0, 1, 2 } };
// v3.59 DF359: the v3.46 row a strength's ramps are centred on: Low on v3.46's Low, Ultra (v3.58's High) on its High;
// the gentler Medium and High have none (-1: TestStrength measures them against v3.58's tables instead)
static int V346Of(int s) { return s == DOFS_LOW ? 0 : s == DOFS_ULTRA ? 2 : -1; }
static int V346Level(int s, float r)  // v3.46's whole level at w / F = r (s: a kV346Lv row)
{
    int k, code = 0;
    for (k = 1; k <= 5; ++k)
        if (r > kV346FarR[k - 1]) code = k;
    for (k = 1; k <= 2; ++k)
        if (r < kV346NearR[k - 1]) code = 8 + k;
    return kV346Lv[s][code];
}
static float V346Step(int s, int side, int L)  // the ratio where v3.46 reached level L on a side (0: never; s: a kV346Lv row)
{
    int k;
    if (side == DOF_FAR) {
        for (k = 1; k <= 5; ++k)
            if (kV346Lv[s][k] >= L) return kV346FarR[k - 1];
    } else {
        for (k = 1; k <= 2; ++k)
            if (kV346Lv[s][8 + k] >= L) return kV346NearR[k - 1];
    }
    return 0.0f;
}
// the code a view depth w should get on a side (the count of the side's slices it lies beyond)
static int WantCode(int s, int side, float F, float w)
{
    int c, code = 0;
    for (c = 1; c <= DofRampN(s, side); ++c) {
        const float t = DofSliceW(F, s, side, c);
        if (side == DOF_FAR ? w > t : w < t) code = c;
    }
    return code;
}

static void TestTables(void)
{
    int s, sd, c;
    for (s = 0; s < DOFS_N; ++s)
        for (sd = 0; sd < DOF_SIDES; ++sd) {
            const DofRampT *r = &kDofRamp[s][sd];
            // v3.59 DF359: a ramp may end between two levels (Medium 6, High 11 / 7); Low and Ultra end on whole levels
            CHECK(r->n >= DOF_Q && r->n <= DOF_SIDE_N && (V346Of(s) < 0 || r->n % DOF_Q == 0), "%s %s: quarter steps (%d)", kDofStrName[s],
                  kDofSideName[sd], r->n);
            CHECK(r->n <= DOF_LEVELS * DOF_Q, "%s %s: at most the eighth level", kDofStrName[s], kDofSideName[sd]);
            for (c = 0; c < r->n; ++c) {
                CHECK(sd == DOF_FAR ? r->g[c] > 0 : r->g[c] < 0, "%s %s slice %d on its side of the focus", kDofStrName[s], kDofSideName[sd], c + 1);
                if (c) CHECK(sd == DOF_FAR ? r->g[c] > r->g[c - 1] : r->g[c] < r->g[c - 1], "%s %s: the slices go outwards", kDofStrName[s],
                             kDofSideName[sd]);
                CHECK(DofCodeQ(s, sd, c + 1) == c + 1, "code c = c quarters");
            }
            // the same deepest level as v3.46 on both sides (v3.59 DF359: Low and Ultra; Medium / High: TestStrength)
            if (V346Of(s) >= 0) {
                int Lmax = 0, L;
                for (L = 1; L <= DOF_LEVELS; ++L)
                    if (V346Step(V346Of(s), sd, L) > 0.0f) Lmax = L;
                CHECK(r->n / DOF_Q == Lmax, "%s %s: reaches v3.46's deepest level %d (%d)", kDofStrName[s], kDofSideName[sd], Lmax, r->n / DOF_Q);
            }
        }
    CHECK(DofCodeQ(DOFS_LOW, DOF_FAR, 0) == 0 && DofCodeQ(DOFS_LOW, DOF_FAR, 5) == 0 && DofCodeQ(-1, 0, 1) == 0 && DofCodeQ(DOFS_N, 0, 1) == 0 &&
          DofCodeQ(0, 2, 1) == 0, "not codes");
    CHECK(DofLevelLo(0, 1) == 0 && DofLevelLo(3, 1) == 0 && DofLevelLo(4, 1) == 1 && DofLevelLo(7, 1) == 1 && DofLevelLo(12, 1) == 3 &&
          DofLevelLo(15, 1) == 3, "blend: the level below");
    CHECK(DofLevelLo(1, 0) == 0 && DofLevelLo(2, 0) == 1 && DofLevelLo(5, 0) == 1 && DofLevelLo(6, 0) == 2 && DofLevelLo(12, 0) == 3 &&
          DofLevelLo(15, 0) == 3, "no blend: the nearest whole level");
    CHECK(fabsf(DofGridR(24) - 2.0f) < 1e-5f && fabsf(DofGridR(-24) - 0.5f) < 1e-6f && DofGridR(0) == 1.0f, "the grid: 24 steps an octave");
    // the strengths stay ordered: at every distance Low <= Medium <= High <= Ultra (v3.59 DF359: + Ultra)
    {
        int bad = 0, i;
        for (i = -60; i <= 70; ++i) {
            const float r = DofGridR(i) * 1.0001f;
            int q[DOFS_N];
            for (s = 0; s < DOFS_N; ++s) q[s] = WantCode(s, DOF_FAR, 1000.0f, 1000.0f * r) + WantCode(s, DOF_NEAR, 1000.0f, 1000.0f * r);
            if (q[0] > q[1] || q[1] > q[2] || q[2] > q[3]) ++bad;
        }
        CHECK(!bad, "Low <= Medium <= High <= Ultra at every distance (%d misses)", bad);
    }
}

static void TestPlan(void)
{
    static const float kFoc[] = { 200.0f, 450.0f, 1000.0f, 1800.0f, 3000.0f, 7000.0f, 12000.0f, 20000.0f };
    const float p22 = P22(), p32 = P32();
    int s, f, i, bad, sd;
    for (s = 0; s < DOFS_N; ++s)
        for (f = 0; f < (int)(sizeof kFoc / sizeof kFoc[0]); ++f) {
            DofPlanT pl;
            const float F = kFoc[f];
            const int ok = DofMakePlan(F, p22, p32, s, &pl);
            CHECK(ok && pl.n > 0 && pl.n == pl.side[0].n + pl.side[1].n, "a plan for F %.0f %s", F, kDofStrName[s]);
            for (sd = 0; sd < DOF_SIDES; ++sd) {
                const DofSideT *t = &pl.side[sd];
                CHECK(t->n <= DofRampN(s, sd) && (t->codes & 1u), "side size");
                for (i = 0; i < t->n; ++i) {
                    CHECK(t->s[i].z > 0.0f && t->s[i].z < 1.0f, "slice z inside (0, 1)");
                    CHECK(fabsf(t->s[i].z - (p22 + p32 / t->s[i].w)) < 1e-6f, "z = P22 + P32 / w");
                    CHECK(t->s[i].code >= 1 && t->s[i].code <= DofRampN(s, sd) && (t->codes >> t->s[i].code & 1u), "codes");
                    CHECK(t->s[i].g == kDofRamp[s][sd].g[t->s[i].code - 1], "grid");
                    if (i) CHECK(sd == DOF_FAR ? t->s[i].w > t->s[i - 1].w : t->s[i].w < t->s[i - 1].w, "drawing order (outwards)");
                    if (i) CHECK(t->s[i].code > t->s[i - 1].code, "codes rise outwards");
                }
            }
            // every view depth from the near plane to beyond the far plane: the emulated stencil codes give the code the
            // depth asks for (beyond the far plane: the deepest kept far slice)
            bad = 0;
            for (i = 0; i <= 800; ++i) {
                const float w = kN * 1.001f * powf(kF * 1.5f / kN, (float)i / 800.0f);
                const float zs = w >= kF ? 0.0f : p22 + p32 / w;  // beyond the far plane: the cleared 0 (the sky)
                for (sd = 0; sd < DOF_SIDES; ++sd) {
                    const int got = DofEmulateCode(&pl.side[sd], sd, zs);
                    int want = WantCode(s, sd, F, w);
                    if (sd == DOF_FAR && (w >= kF || (want && DofSliceW(F, s, sd, want) >= kF))) {  // a far slice past the far plane: dropped
                        int c, deep = 0;
                        for (c = 0; c < pl.side[sd].n; ++c)
                            if (w >= kF || pl.side[sd].s[c].w < w) deep = pl.side[sd].s[c].code;
                        want = deep;
                    }
                    if (got != want) ++bad;
                }
            }
            CHECK(!bad, "the marking gives the asked code everywhere (F %.0f %s: %d misses)", F, kDofStrName[s], bad);
            CHECK(pl.maxLevel >= 1 && pl.maxLevel <= DOF_LEVELS && (pl.levels & 1u) == 0, "levels");
        }
    {   // v3.59 DF359: Medium at 1000: far 6 slices from 1587 (2^(16/24)), near 4 from 561 (2^(-20/24)); half size, the quarter
        // size blended in up to a half
        DofPlanT pl;
        DofMakePlan(1000.0f, p22, p32, DOFS_MEDIUM, &pl);
        CHECK(pl.side[DOF_FAR].n == 6 && pl.side[DOF_NEAR].n == 4 && pl.n == 10, "Medium's slices (%d + %d)", pl.side[0].n, pl.side[1].n);
        CHECK(fabsf(pl.side[DOF_FAR].s[0].w - 1587.40f) < 0.1f && fabsf(pl.side[DOF_NEAR].s[0].w - 561.23f) < 0.1f, "Medium's first depths (%.2f %.2f)",
              pl.side[DOF_FAR].s[0].w, pl.side[DOF_NEAR].s[0].w);
        CHECK(pl.maxLevel == 2 && pl.levels == 6u && pl.side[DOF_FAR].maxQ == 6, "Medium uses the half and (blended) quarter levels");
        DofMakePlan(1000.0f, p22, p32, DOFS_LOW, &pl);
        CHECK(pl.side[DOF_FAR].n == 4 && pl.side[DOF_NEAR].n == 4 && pl.maxLevel == 1 && pl.levels == 2u, "Low: half size only");
        DofMakePlan(1000.0f, p22, p32, DOFS_HIGH, &pl);
        CHECK(pl.n == 16 && pl.maxLevel == 3 && pl.levels == 14u && pl.side[DOF_FAR].maxQ == 10 && pl.side[DOF_NEAR].maxQ == 6,
              "v3.79 E4 High: 10 + 6 slices (was 11 + 7), the eighth blended in at 50 %%");
        DofMakePlan(1000.0f, p22, p32, DOFS_ULTRA, &pl);
        CHECK(pl.n == 20 && pl.maxLevel == 3 && pl.levels == 14u, "Ultra (v3.58's High): 12 + 8 slices, all three levels");
    }
    {   // a far focus: slices past the far plane are dropped, near ones remain (v3.70.1 DF3701: these counts are v3.70's rule,
        // DofDeepFocus=0; the far-focus rule's own: TestDeep)
        DofPlanT pl;
        const int deepWas = g_dofDeep;
        g_dofDeep = 0;
        DofMakePlan(20000.0f, p22, p32, DOFS_ULTRA, &pl);
        for (sd = 0; sd < DOF_SIDES; ++sd)
            for (i = 0; i < pl.side[sd].n; ++i) CHECK(pl.side[sd].s[i].w < kF, "no slice past the far plane");
        CHECK(pl.side[DOF_FAR].n == 8 && pl.side[DOF_NEAR].n == 8, "F 20000 Ultra: 8 far (up to 2^(20/24)) + 8 near (%d %d)", pl.side[0].n,
              pl.side[1].n);
        DofMakePlan(20000.0f, p22, p32, DOFS_HIGH, &pl);
        CHECK(pl.side[DOF_FAR].n == 5 && pl.side[DOF_NEAR].n == 6, "F 20000 High (v3.79 E4): 5 far (up to 2^(22/24)) + 6 near (%d %d)", pl.side[0].n,
              pl.side[1].n);
        DofMakePlan(20000.0f, p22, p32, DOFS_LOW, &pl);
        CHECK(pl.side[DOF_FAR].n == 1 && pl.side[DOF_NEAR].n == 4, "F 20000 Low: 1 far + 4 near");
        g_dofDeep = deepWas;
    }
    {
        DofPlanT pl;
        CHECK(!DofMakePlan(0.0f, p22, p32, DOFS_LOW, &pl) && !DofMakePlan(-5.0f, p22, p32, DOFS_LOW, &pl), "no focus, no plan");
        CHECK(!DofMakePlan(1000.0f, 0.0f, p32, DOFS_LOW, &pl) && !DofMakePlan(1000.0f, p22, 0.0f, DOFS_LOW, &pl) &&
              !DofMakePlan(1000.0f, 0.5f, p32, DOFS_LOW, &pl) && !DofMakePlan(1000.0f, sqrtf(-1.0f), p32, DOFS_LOW, &pl),
              "a bad projection: no plan");
        CHECK(!DofMakePlan(1000.0f, p22, p32, DOFS_N, &pl) && !DofMakePlan(1000.0f, p22, p32, -1, &pl) && pl.n == 0, "bad strength");
        CHECK(DofProjOk(p22, p32) && !DofProjOk(-1.5f, p32), "proj guard");
        DofPlanCodes(DOFS_N, &pl);
        CHECK(pl.n == 0 && pl.side[0].codes == 0, "no codes for a bad strength");
    }
}

// v3.47 DF347: the user's request: no hard start; a gradual ramp from sharp to the first level and between levels, near and far
static void TestEase(void)
{
    const float p22 = P22(), p32 = P32(), F = 1000.0f;
    int s, sd, blend;
    for (s = 0; s < DOFS_N; ++s)
        for (blend = 1; blend >= 0; --blend) {
            DofPlanT pl;
            DofMakePlan(F, p22, p32, s, &pl);
            for (sd = 0; sd < DOF_SIDES; ++sd) {
                int i, mono = 1, first = -1, L;
                float prev = 0.0f, maxStep = 0.0f, area = 0.0f, area346 = 0.0f, cross[DOF_LEVELS * DOF_Q + 1] = { 0 };
                const int N = 3000;
                for (i = 0; i <= N; ++i) {  // outwards from the focus: far 1 .. 8 x F, near 1 .. 1 / 4 x F
                    const float oct = 3.0f * (float)i / (float)N, r = sd == DOF_FAR ? powf(2.0f, oct) : powf(2.0f, -oct * (2.0f / 3.0f));
                    const float w = F * r, zs = p22 + p32 / w;
                    const int q = DofCodeQ(s, sd, DofEmulateCode(&pl.side[sd], sd, zs));
                    const int lo = DofLevelLo(q, blend);
                    const float b = blend ? (float)q / (float)DOF_Q : (float)lo;
                    const float d = b - prev;
                    if (d < 0.0f) mono = 0;
                    if (d > maxStep) maxStep = d;
                    if (first < 0 && b > 0.0f) {
                        first = i;
                        CHECK(b <= (blend ? 0.25f : 1.0f) + 1e-6f, "%s %s blend %d: the first blur %.2f", kDofStrName[s], kDofSideName[sd], blend, b);
                    }
                    for (L = 1; L <= DOF_LEVELS * DOF_Q; ++L)  // where the blur first reaches each quarter
                        if (cross[L] == 0.0f && b >= (float)L / (float)DOF_Q - 1e-6f) cross[L] = r;
                    if (i) {
                        const float dOct = 3.0f / (float)N * (sd == DOF_FAR ? 1.0f : 2.0f / 3.0f);
                        area += b * dOct, area346 += V346Of(s) >= 0 ? (float)V346Level(V346Of(s), r) * dOct : 0.0f;
                    }
                    prev = b;
                }
                CHECK(mono, "%s %s blend %d: the blur never falls going away from the focus", kDofStrName[s], kDofSideName[sd], blend);
                CHECK(maxStep <= (blend ? 0.25f : 1.0f) + 1e-6f, "%s %s blend %d: no step larger than %s (%.2f)", kDofStrName[s],
                      kDofSideName[sd], blend, blend ? "a quarter level" : "a level", maxStep);
                CHECK(first > 0, "%s %s: sharp at the focus", kDofStrName[s], kDofSideName[sd]);
                for (L = 1; L <= DOF_LEVELS && V346Of(s) >= 0; ++L) {  // each level's ramp centred within 0.1 octave of v3.46's step
                    const float old = V346Step(V346Of(s), sd, L);
                    float c = 0.0f;
                    int k, have = 1;
                    if (old <= 0.0f) {
                        CHECK(cross[L * DOF_Q] == 0.0f, "%s %s: no level %d (as v3.46)", kDofStrName[s], kDofSideName[sd], L);
                        continue;
                    }
                    if (blend) {  // the mean (log distance) of its four quarter steps
                        for (k = 1; k <= DOF_Q; ++k) {
                            const float r = cross[(L - 1) * DOF_Q + k];
                            if (!(r > 0.0f)) have = 0;
                            else c += log2f(r) / (float)DOF_Q;
                        }
                    } else {      // the one whole step
                        have = cross[L * DOF_Q] > 0.0f;
                        if (have) c = log2f(cross[L * DOF_Q]);
                    }
                    CHECK(have && fabsf(c - log2f(old)) <= 0.1f, "%s %s blend %d level %d: centred on v3.46's step %.2f (%.3f)", kDofStrName[s],
                          kDofSideName[sd], blend, L, old, have ? powf(2.0f, c) : 0.0f);
                }
                // (without the blend shader, a fallback, each whole step sits at the ramp's second quarter: a little more blur)
                if (V346Of(s) >= 0)  // v3.59 DF359: Low and Ultra (Medium / High: TestStrength)
                    CHECK(fabsf(area - area346) <= (blend ? 0.12f : 0.16f), "%s %s blend %d: about v3.46's blur in all (%.3f vs %.3f level octaves)",
                          kDofStrName[s], kDofSideName[sd], blend, area, area346);
            }
        }
    {   // v3.46's hard start, for the record: Medium went from sharp to a whole level at once at F x 1.6
        CHECK(V346Level(1, 1.59f) == 0 && V346Level(1, 1.61f) == 1, "v3.46: Medium's hard start at 1.6");
    }
}

// v3.47 DF347: the composite's draws give every code its blend of two levels
static void EmulateOps(const DofOp *op, int n, int code, float wt[DOF_LEVELS + 1])
{
    int i, L;
    for (L = 0; L <= DOF_LEVELS; ++L) wt[L] = L == 0 ? 1.0f : 0.0f;
    for (i = 0; i < n; ++i) {
        const int pass = op[i].func == DOFC_FROM ? code >= op[i].code : code == op[i].code;  // (ref >= 1: code 0 never passes)
        if (!pass) continue;
        for (L = 0; L <= DOF_LEVELS; ++L) wt[L] = (1.0f - op[i].a) * wt[L] + op[i].a * (L == op[i].level ? 1.0f : 0.0f);
    }
}
static void TestCompose(void)
{
    int s, sd, blend, drop;
    for (s = 0; s < DOFS_N; ++s)
        for (sd = 0; sd < DOF_SIDES; ++sd)
            for (blend = 0; blend < 2; ++blend)
                for (drop = 0; drop < 3; ++drop) {  // all codes; the outer half dropped (past the far plane); every other one
                    DofPlanT pl;
                    DofOp op[DOF_OPS_MAX];
                    DofSideT *t;
                    int n, c, i, bad = 0, seenBlend = 0, order = 1;
                    const int N = DofRampN(s, sd);
                    DofPlanCodes(s, &pl);
                    t = &pl.side[sd];
                    if (drop == 1) for (c = N / 2 + 1; c <= N; ++c) t->codes &= ~(1u << c);
                    if (drop == 2) for (c = 2; c <= N; c += 2) t->codes &= ~(1u << c);
                    n = DofComposeOps(t, s, sd, blend, op);
                    CHECK(n > 0 && n <= DOF_OPS_MAX, "ops %d", n);
                    for (i = 0; i < n; ++i) {
                        CHECK(op[i].level >= 1 && op[i].level <= DOF_LEVELS && op[i].code >= 1 && op[i].code <= N && (t->codes >> op[i].code & 1u),
                              "op %d sane", i);
                        CHECK(op[i].a > 0.0f && op[i].a <= 1.0f, "op weight");
                        if (op[i].a < 1.0f) {
                            seenBlend = 1;
                            CHECK(blend && op[i].func == DOFC_EQUAL, "a blend draw is per code, only with the shader");
                        } else if (seenBlend) {
                            order = 0;
                        }
                    }
                    CHECK(order, "%s %s: the opaque draws come first (DofCompose switches the states once)", kDofStrName[s], kDofSideName[sd]);
                    for (c = 0; c <= N; ++c) {
                        float wt[DOF_LEVELS + 1], ex[DOF_LEVELS + 1] = { 0 }, mean = 0.0f;
                        int L;
                        const int q = c && (t->codes >> c & 1u) ? DofCodeQ(s, sd, c) : 0;
                        if (c && !(t->codes >> c & 1u)) continue;
                        EmulateOps(op, n, c, wt);
                        if (blend) {
                            const int lo = q / DOF_Q;
                            const float fr = (float)(q % DOF_Q) / (float)DOF_Q;
                            ex[lo] = 1.0f - fr;
                            if (fr > 0.0f) ex[lo + 1] = fr;
                        } else {
                            ex[DofLevelLo(q, 0)] = 1.0f;
                        }
                        for (L = 0; L <= DOF_LEVELS; ++L) {
                            if (fabsf(wt[L] - ex[L]) > 1e-5f) ++bad;
                            mean += (float)L * wt[L];
                        }
                        if (blend && fabsf(mean - (float)q / (float)DOF_Q) > 1e-5f) ++bad;
                    }
                    CHECK(!bad, "%s %s blend %d drop %d: every code gets lerp(level q / 4, the next, q %% 4 / 4) (%d misses)", kDofStrName[s],
                          kDofSideName[sd], blend, drop, bad);
                }
}

// v3.47 DF347: the pause's depth map (a strength-free index) marks every strength's codes as the depth itself would
static int EmulateBand(const DofSliceList *bl, float storedZ)  // DofBandDraw: far-type slices near to far, alpha = code x 8
{
    int i;
    unsigned a = 0;
    for (i = 0; i < bl->n; ++i)
        if (bl->s[i].z > storedZ) a = DofBandAlpha(bl->s[i].code);
    return (int)a;
}
static void TestBand(void)
{
    int b[DOF_BAND_MAX], n = DofBandGrid(b), i, s, sd, c, cam;
    CHECK(n > 0 && n <= DOF_BAND_MAX && DofBandAlpha(n) <= 255u, "the band grid fits the map's alpha (%d)", n);
    for (i = 1; i < n; ++i) CHECK(b[i] > b[i - 1], "sorted, distinct");
    for (s = 0; s < DOFS_N; ++s)
        for (sd = 0; sd < DOF_SIDES; ++sd)
            for (c = 0; c < DofRampN(s, sd); ++c) CHECK(DofBandIndex(kDofRamp[s][sd].g[c]) >= 0, "every slice is in the band grid");
    CHECK(DofBandIndex(1000) == -1 && DofBandIndex(0) == -1, "not in it");
    {
        unsigned ref, a;
        int k, bad = 0;
        CHECK(DofBandTest(DOF_FAR, 1000, &ref) == 0, "a slice not in the grid: no test");
        // a backend that rounds the sampled alpha by up to 3 levels marks the same codes (the references are half-way)
        for (s = 0; s < DOFS_N; ++s)
            for (sd = 0; sd < DOF_SIDES; ++sd) {
                DofPlanT pl;
                DofPlanCodes(s, &pl);
                for (k = 0; k <= n; ++k)
                    for (a = DofBandAlpha(k) > 3u ? DofBandAlpha(k) - 3u : 0u; a <= DofBandAlpha(k) + 3u; ++a)
                        if (DofBandEmulate(&pl.side[sd], sd, a) != DofBandEmulate(&pl.side[sd], sd, DofBandAlpha(k))) ++bad;
                for (c = 0; c < pl.side[sd].n; ++c) {
                    const int f = DofBandTest(sd, pl.side[sd].s[c].g, &ref);
                    CHECK(f && ref % DOF_BAND_UNIT == DOF_BAND_UNIT / 2u && ref < 255u, "a half-way reference (%u)", ref);
                }
            }
        CHECK(!bad, "the map's marking is the same for an alpha rounded by 3 levels (%d misses)", bad);
    }
    for (cam = 0; cam < 2; ++cam) {  // the test camera; one with a near plane of 100 (a near slice in front of it)
        const float n0 = cam ? 100.0f : kN, f0 = cam ? 30000.0f : kF;
        const float p22 = -n0 / (f0 - n0), p32 = f0 * n0 / (f0 - n0);
        static const float kFoc[] = { 200.0f, 1000.0f, 5000.0f, 20000.0f };
        int f;
        for (f = 0; f < 4; ++f) {
            DofSliceList bl;
            const float F = kFoc[f];
            CHECK(DofMakeBandList(F, p22, p32, &bl) && bl.n <= n, "a band list");
            for (i = 1; i < bl.n; ++i) CHECK(bl.s[i].w > bl.s[i - 1].w && bl.s[i].code > bl.s[i - 1].code, "near to far");
            for (s = 0; s < DOFS_N; ++s) {
                DofPlanT real, codes;
                int bad = 0, k;
                DofMakePlan(F, p22, p32, s, &real);
                DofPlanCodes(s, &codes);
                for (k = 0; k <= 1200; ++k) {
                    const float w = n0 * 1.001f * powf(f0 * 1.5f / n0, (float)k / 1200.0f);
                    const float zs = w >= f0 ? 0.0f : p22 + p32 / w;
                    const unsigned a = (unsigned)EmulateBand(&bl, zs);
                    for (sd = 0; sd < DOF_SIDES; ++sd)
                        if (DofBandEmulate(&codes.side[sd], sd, a) != DofEmulateCode(&real.side[sd], sd, zs)) ++bad;
                }
                CHECK(!bad, "cam %d F %.0f %s: the map marks the codes the depth marks (%d misses)", cam, F, kDofStrName[s], bad);
            }
        }
    }
    {   // the card: far at the top, in focus in the lower middle (every strength), near at the bottom; the index never rises downwards
        int prev = 1 << 20, mono = 1, k;
        float y;
        for (k = 0; k <= 200; ++k) {
            const int v = DofCardBand((float)k / 200.0f);
            if (v > prev) mono = 0;
            prev = v;
        }
        CHECK(mono && DofCardBand(0.0f) == n && DofCardBand(1.0f) == 0, "the card: all far at the top, all near at the bottom");
        for (s = 0; s < DOFS_N; ++s) {
            DofPlanT pl;
            float y0 = -1.0f, y1 = -1.0f;
            DofPlanCodes(s, &pl);
            for (y = 0.0f; y <= 1.0f; y += 0.005f) {
                const unsigned a = DofBandAlpha(DofCardBand(y));
                if (!DofBandEmulate(&pl.side[DOF_FAR], DOF_FAR, a) && !DofBandEmulate(&pl.side[DOF_NEAR], DOF_NEAR, a)) {
                    if (y0 < 0.0f) y0 = y;
                    y1 = y;
                }
            }
            CHECK(y0 > 0.3f && y0 < 0.6f && y1 > 0.7f && y1 < 0.9f, "%s: the card is sharp in the lower middle (%.3f .. %.3f)", kDofStrName[s], y0, y1);
        }
    }
}

// v3.47 DF347: the cost: draws a frame (the copy and the chain's 4 passes apart), against v3.46 (marks where the level
// changed, one composite draw a blurred code, two clears)
static void TestCost(void)
{
    static const int kV346[DOFS_N] = { 6, -1, -1, 12 };  // Low: 2 marks + 2 composites + 2 clears; Ultra (v3.46's High) 5 + 5 + 2;
                                                         // v3.59 DF359: Medium / High are new (v3.46's Medium: 8)
    const float p22 = P22(), p32 = P32();
    int s;
    for (s = 0; s < DOFS_N; ++s) {
        DofPlanT pl;
        int comp = 0, comp0 = 0, n, n0;
        DofMakePlan(1000.0f, p22, p32, s, &pl);
        n = DofFrameDraws(&pl, s, 1, &comp);
        n0 = DofFrameDraws(&pl, s, 0, &comp0);
        printf("  cost %s: %d draws a frame (%d slices, %d composite, 3 clears; without the blend shader %d), v3.46 %d\n", kDofStrName[s], n,
               pl.n, comp, n0, kV346[s]);
        CHECK(n == pl.n + comp + 3 && n <= 45 && n0 < n, "%s: %d draws", kDofStrName[s], n);
    }
}

// v3.59 DF359 (USER_FEEDBACK_v358: "Weaken Depth of Field Medium and High a bit. Add an Ultra parameter."): Ultra is v3.58's
// High slice for slice; Medium and High a bit gentler, measured as the blur's width summed over the view (TestStrength's
// Width: the level's radius half size 1, quarter 2, eighth 4, a quarter step lerps; far F .. 4 F, near F .. F / 2, in 1/96
// octave steps), against v3.58's own tables
static const DofRampT kV358[3][DOF_SIDES] = {  // v3.58's Low, Medium, High
    { { 4, { 22, 25, 28, 31 } }, { 4, { -20, -23, -26, -29 } } },
    { { 8, { 12, 15, 18, 21, 35, 38, 41, 44 } }, { 4, { -20, -23, -26, -29 } } },
    { { 12, { 4, 7, 10, 13, 14, 16, 18, 20, 24, 26, 28, 30 } }, { 8, { -8, -11, -14, -17, -20, -23, -26, -29 } } } };
static float Radius(int q)
{
    static const float kR[DOF_LEVELS + 1] = { 0.0f, 1.0f, 2.0f, 4.0f };
    const int lo = q / DOF_Q;
    return lo >= DOF_LEVELS ? kR[DOF_LEVELS] : kR[lo] + (kR[lo + 1] - kR[lo]) * (float)(q % DOF_Q) / (float)DOF_Q;
}
static float Width(const DofRampT r[DOF_SIDES], float *maxR)
{
    int i, c, sd;
    float sum = 0.0f;
    *maxR = 0.0f;
    for (sd = 0; sd < DOF_SIDES; ++sd)
        for (i = 0; i < (sd == DOF_FAR ? 192 : 96); ++i) {  // far 2 octaves, near 1 octave (grid / 4 steps)
            const float g = ((float)i + 0.5f) / 4.0f;
            int q = 0;
            for (c = 0; c < r[sd].n; ++c) q += sd == DOF_FAR ? (float)r[sd].g[c] < g : (float)-r[sd].g[c] < g;
            sum += Radius(q);
        }
    for (sd = 0; sd < DOF_SIDES; ++sd) if (Radius(r[sd].n) > *maxR) *maxR = Radius(r[sd].n);
    return sum / 96.0f;
}
static void TestStrength(void)
{
    int sd, c, s;
    float m0, m1, mu, wl, wm0, wm1, wh0, wh1, wu;
    for (sd = 0; sd < DOF_SIDES; ++sd) {
        CHECK(kDofRamp[DOFS_ULTRA][sd].n == kV358[2][sd].n, "Ultra %s: v3.58's High's slice count", kDofSideName[sd]);
        for (c = 0; c < kV358[2][sd].n; ++c) CHECK(kDofRamp[DOFS_ULTRA][sd].g[c] == kV358[2][sd].g[c], "Ultra = v3.58's High, slice %d", c);
        CHECK(kDofRamp[DOFS_LOW][sd].n == kV358[0][sd].n && !memcmp(kDofRamp[DOFS_LOW][sd].g, kV358[0][sd].g, sizeof kV358[0][sd].g),
              "Low unchanged (%s)", kDofSideName[sd]);
    }
    wl = Width(kDofRamp[DOFS_LOW], &m0);
    wm0 = Width(kV358[1], &m0), wm1 = Width(kDofRamp[DOFS_MEDIUM], &m1);
    CHECK(wm1 < wm0 && wm1 / wm0 > 0.70f && wm1 / wm0 < 0.80f, "Medium a bit gentler: %.0f %% of v3.58's width (%.3f / %.3f)", 100.0f * wm1 / wm0, wm1, wm0);
    CHECK(m1 < m0 && m1 >= 1.5f - 1e-6f, "Medium's widest blur %.2f (v3.58 %.2f)", m1, m0);
    CHECK(wm1 > wl, "Medium still more than Low (%.3f / %.3f)", wm1, wl);
    wh0 = Width(kV358[2], &m0), wh1 = Width(kDofRamp[DOFS_HIGH], &m1);
    // v3.79 E4 (the user: "High is about as strong as Ultra"): High lies half way between Medium and Ultra, by this width
    wu = Width(kDofRamp[DOFS_ULTRA], &mu);
    CHECK(wh1 < wh0 && wh1 > wm1 && wh1 < wu, "High between Medium and Ultra (%.3f < %.3f < %.3f)", wm1, wh1, wu);
    CHECK((wh1 - wm1) / (wu - wm1) >= 0.40f && (wh1 - wm1) / (wu - wm1) <= 0.60f, "High's blur width is %.0f %% of the way from Medium to Ultra (40 to 60 %%)",
          100.0f * (wh1 - wm1) / (wu - wm1));
    CHECK(m1 > 1.5f && m1 < mu, "High's widest blur %.2f between Medium's 1.5 and Ultra's %.2f", m1, mu);
    CHECK(fabsf(wu - wh0) < 1e-5f && wh1 > wm0, "Ultra = v3.58's High (%.3f); the new High still above v3.58's Medium", wu);
    printf("  strength widths: Low %.3f, Medium %.3f (v3.58 %.3f, %.0f %%), High %.3f (v3.58 %.3f, %.0f %%), Ultra %.3f\n", wl, wm1, wm0,
           100.0f * wm1 / wm0, wh1, wh0, 100.0f * wh1 / wh0, wu);
    {   // no new grid step: the pause's depth map is a subset of v3.58's band grid (30 steps; v3.59: 25, the old Medium's
        // 12 / 15 / 21 / 35 / 38 are no strength's now)
        int b[DOF_BAND_MAX], n = DofBandGrid(b), i, k, bad = 0;
        for (i = 0; i < n; ++i) {
            int found = 0;
            for (s = 0; s < 3; ++s)
                for (sd = 0; sd < DOF_SIDES; ++sd)
                    for (k = 0; k < kV358[s][sd].n; ++k) found |= kV358[s][sd].g[k] == b[i];
            bad += !found;
        }
        CHECK(n == 25 && !bad, "the band grid: %d steps, every one of v3.58's (%d new)", n, bad);
    }
    for (s = 0; s < DOFS_N; ++s) CHECK(DofCodeQ(s, DOF_FAR, DofRampN(s, DOF_FAR)) == DofRampN(s, DOF_FAR), "the last code's blur");
}

static void TestFocus(void)
{
    float f = 0.0f;
    int i;
    CHECK(DofFocusStep(0.0f, 1000.0f, 0.016f, 0) == 1000.0f, "first value snaps");
    CHECK(DofFocusStep(1000.0f, 50.0f, 0.016f, 0) == DOF_F_MIN, "clamped and snapped (a 3x jump)");
    CHECK(DofFocusStep(1000.0f, 1e7f, 0.016f, 0) == DOF_F_MAX, "clamped high");
    f = 1000.0f;
    for (i = 0; i < 60; ++i) f = DofFocusStep(f, 2000.0f, 1.0f / 60.0f, 0);
    CHECK(f > 1900.0f && f < 2000.0f, "1 s at 60 fps: close to the target (%.1f)", f);
    f = 1000.0f;
    for (i = 0; i < 30; ++i) f = DofFocusStep(f, 2000.0f, 1.0f / 30.0f, 0);
    {
        float g = 1000.0f;
        for (i = 0; i < 60; ++i) g = DofFocusStep(g, 2000.0f, 1.0f / 60.0f, 0);
        CHECK(fabsf(f - g) < 1.0f, "the same at 30 and 60 fps (%.2f / %.2f)", f, g);
    }
    f = DofFocusStep(1000.0f, 1200.0f, 0.0f, 0);
    CHECK(f == 1000.0f, "dt 0: no move");
    CHECK(DofFocusStep(1000.0f, 1200.0f, 0.016f, 1) == 1200.0f, "snap");
    CHECK(DofFocusStep(1000.0f, 1200.0f, 5.0f, 0) > 1190.0f, "a long frame: almost there");
}

static void TestGate(void)
{
    CHECK(DofGate(DOF_OFF, 1, 0, 1, 0) == DOFG_OFF, "off");
    CHECK(DofGate(DOF_ALWAYS, 0, 0, 1, 0) == DOFG_NOTPLAY, "not play");
    CHECK(DofGate(DOF_ALWAYS, 1, 2, 1, 0) == DOFG_PHASE && DofGate(DOF_ALWAYS, 1, 3, 1, 0) == DOFG_PHASE, "paused");
    CHECK(DofGate(DOF_CUT, 1, 0, 1, 0) == DOFG_GAMEPLAY && DofGate(DOF_CUT, 1, 1, 1, 0) == DOFG_ON, "Cut-scenes");
    CHECK(DofGate(DOF_ALWAYS, 1, 0, 1, 0) == DOFG_ON && DofGate(DOF_ALWAYS, 1, 1, 1, 0) == DOFG_ON, "Always");
    CHECK(DofGate(DOF_ALWAYS, 1, 0, 0, 0) == DOFG_VIEW, "a peephole view");
    CHECK(DofGate(DOF_ALWAYS, 1, 0, 1, 1) == DOFG_FP && DofGate(DOF_ALWAYS, 1, 1, 1, 1) == DOFG_ON, "Room 302: play off, cut-scenes on");
    CHECK(DofIsRoom302(1) && DofIsRoom302(0x0A) && !DofIsRoom302(2) && !DofIsRoom302(0), "Room 302 stages");
    {   // v3.52 FX352: the game's first-person states are exactly the camera dispatch's (0x4FF900: stages 1 and 10 run
        // CameraFpUpdate) and the views of another place; the stages of the worlds never are
        unsigned st;
        for (st = 0; st < 0x20u; ++st)
            CHECK(DofIsRoom302(st) == (st == 1u || st == 10u), "stage %u first person = the CameraFp dispatch", st);
        CHECK(DofGate(DOF_ALWAYS, 1, 0, 1, DofIsRoom302(2)) == DOFG_ON && DofGate(DOF_ALWAYS, 1, 0, 1, DofIsRoom302(4)) == DOFG_ON,
              "the Subway / Water Prison worlds: on, however near the camera");
    }
    CHECK(DofGate(7, 1, 0, 1, 0) == DOFG_OFF && DofGate(-1, 1, 0, 1, 0) == DOFG_OFF, "bad mode");
    {   // v3.59 DF359: Spirit Vision drawing this frame: depth of field keeps out (by design), unless DofSpirit=1
        int g;
        CHECK(DofGateSpirit(DOFG_ON, 1, 0) == DOFG_SPIRIT && DofGateSpirit(DOFG_ON, 0, 0) == DOFG_ON && DofGateSpirit(DOFG_ON, 1, 1) == DOFG_ON,
              "Spirit Vision: kept out; another filter or DofSpirit=1: on");
        for (g = 0; g < DOFG_N; ++g)
            if (g != DOFG_ON) CHECK(DofGateSpirit(g, 1, 0) == g, "gate %d (not on) keeps its reason", g);
        CHECK(DofGateWhyNot(DOFG_SPIRIT) == DOFN_SPIRIT && DOFN_SPIRIT <= DOFN_DESIGN_END && DOFN_SPIRIT > DOFN_FP,
              "counted as a by-design skip");
        CHECK(strstr(kDofWhyNot[DOFN_SPIRIT], "Spirit Vision") == kDofWhyNot[DOFN_SPIRIT] && strstr(kDofGateWhy[DOFG_SPIRIT], "Spirit Vision"),
              "the reason's words");
    }
}

static void TestPick(void)
{
    float F = -1.0f;
    CHECK(DofPickFocus(1, 1, 2500.0f, 1, 900.0f, &F) == DOFF_SCENE && F == 2500.0f, "a cut-scene's own focus wins");
    CHECK(DofPickFocus(0, 1, 2500.0f, 1, 900.0f, &F) == DOFF_PLAYER && F == 900.0f, "in play the player (a stale scene focus)");
    CHECK(DofPickFocus(1, 0, 2500.0f, 1, 900.0f, &F) == DOFF_PLAYER && F == 900.0f, "a cut-scene without its own focus");
    CHECK(DofPickFocus(1, 1, 0.0f, 1, 900.0f, &F) == DOFF_PLAYER, "a zero scene focus");
    // v3.52 FX352 (USER_FEEDBACK_v351 D3): a close player is a focus, never "first person"
    CHECK(DofPickFocus(0, 0, 0.0f, 1, 60.0f, &F) == DOFF_CLOSE && F == 60.0f, "close to the camera: the close focus (was none)");
    CHECK(DofPickFocus(0, 0, 0.0f, 1, DOF_F_NOFOCUS, &F) == DOFF_CLOSE && DofPickFocus(0, 0, 0.0f, 1, DOF_F_NOFOCUS + 1.0f, &F) == DOFF_PLAYER,
          "the boundary: <= 150 close, above it the ordinary focus");
    CHECK(DofPickFocus(0, 0, 0.0f, 1, 0.0f, &F) == DOFF_NONE && DofPickFocus(0, 0, 0.0f, 1, -20.0f, &F) == DOFF_NONE && F == 0.0f,
          "at or behind the camera: none");
    CHECK(DofPickFocus(0, 0, 0.0f, 0, 60.0f, &F) == DOFF_NONE, "close but not read: none");
    CHECK(DofPickFocus(1, 1, 2500.0f, 1, 60.0f, &F) == DOFF_SCENE, "a cut-scene's own focus still wins over a close player");
    CHECK(DofPickFocus(1, 1, 100.0f, 1, 60.0f, &F) == DOFF_CLOSE, "a cut-scene focus of 100: not trusted, the close player");
    CHECK(DofPickFocus(0, 0, 0.0f, 0, 900.0f, &F) == DOFF_NONE, "no player");
    CHECK(DofPickFocus(0, 0, 0.0f, 1, sqrtf(-1.0f), &F) == DOFF_NONE, "NaN");
}

// v3.52 FX352 (USER_FEEDBACK_v351 D3, dof_close_camera.webp): a close third-person camera keeps the depth of field. The
// user's log: 10639 frames "nearer than 150", 7733 in Subway World room 1; the player's view depth 148 .. 152 at the edges.
static void TestClose(void)
{
    static const float kP22 = -50.0f / (40000.0f - 50.0f), kP32 = 40000.0f * 50.0f / (40000.0f - 50.0f);  // n 50, f 40000
    float F = 0.0f, f = 0.0f, Ft;
    int s, src, prev = DOFF_PLAYER, i, snaps = 0;
    DofPlanT pl, full;
    CHECK(DofSameSubject(DOFF_PLAYER, DOFF_CLOSE) && DofSameSubject(DOFF_CLOSE, DOFF_PLAYER) && DofSameSubject(DOFF_CLOSE, DOFF_CLOSE) &&
          !DofSameSubject(DOFF_CLOSE, DOFF_NONE) && !DofSameSubject(DOFF_SCENE, DOFF_CLOSE) && !DofSameSubject(DOFF_NONE, DOFF_PLAYER),
          "the player near and far is one subject");
    CHECK(kDofFocusName[DOFF_CLOSE] && strlen(kDofFocusName[DOFF_CLOSE]) > 0, "the close focus has a name");
    for (s = 0; s < DOFS_N; ++s) {
        // the player at 100 (closer than the old limit): a focus, on her (clamped to DOF_F_MIN), the far side only
        src = DofPickFocus(0, 0, 0.0f, 1, 100.0f, &Ft);
        F = DofFocusStep(0.0f, Ft, 0.016f, 1);
        CHECK(src == DOFF_CLOSE && F == DOF_F_MIN, "strength %d: the close focus is drawn at %.0f", s, F);
        CHECK(DofMakePlan(F, kP22, kP32, s, &full) && full.side[DOF_NEAR].n > 0, "strength %d: the ordinary plan has a near side", s);
        pl = full;
        CHECK(DofPlanFarOnly(&pl, s), "strength %d: something is left to draw", s);
        CHECK(pl.side[DOF_NEAR].n == 0 && pl.side[DOF_NEAR].codes == 1u && pl.side[DOF_NEAR].maxQ == 0, "strength %d: no near slices", s);
        CHECK(pl.side[DOF_FAR].n == full.side[DOF_FAR].n && pl.n == full.side[DOF_FAR].n && pl.maxLevel >= 1, "strength %d: the far side kept", s);
        {   // her (at 60 .. 150) and everything between her and the near plane stays sharp; the distance blurs
            const float ws[4] = { 55.0f, 60.0f, 100.0f, 150.0f };
            int k, code;
            for (k = 0; k < 4; ++k) {
                const float z = DofDepthAt(ws[k], kP22, kP32);
                code = DofEmulateCode(&pl.side[DOF_FAR], DOF_FAR, z);
                CHECK(code == 0 && DofEmulateCode(&pl.side[DOF_NEAR], DOF_NEAR, z) == 0, "strength %d: %.0f u from the camera sharp", s, ws[k]);
                CHECK(DofEmulateCode(&full.side[DOF_NEAR], DOF_NEAR, z) > 0 || ws[k] >= DofSliceW(F, s, DOF_NEAR, 1),
                      "strength %d: (the full plan would near-blur %.0f)", s, ws[k]);
            }
            code = DofEmulateCode(&pl.side[DOF_FAR], DOF_FAR, DofDepthAt(2000.0f, kP22, kP32));
            CHECK(code == DofRampN(s, DOF_FAR), "strength %d: the far background (2000 u) fully blurred (code %d)", s, code);
            code = DofEmulateCode(&pl.side[DOF_FAR], DOF_FAR, DofDepthAt(180.0f, kP22, kP32));
            CHECK(s >= DOFS_HIGH || code == 0, "strength %d: a companion just behind her (180 u) sharp at Low / Medium (code %d)", s, code);
        }
        {   // the composite runs on the far side only, the frame's draws fewer than the full plan's
            int compFull = 0, compFar = 0;
            CHECK(DofFrameDraws(&pl, s, 1, &compFar) < DofFrameDraws(&full, s, 1, &compFull) && compFar > 0 && compFar <= compFull,
                  "strength %d: fewer draws (%d / %d)", s, compFar, compFull);
        }
    }
    // the page's preview of a pause taken close: every code of the far side, none of the near side
    DofPlanCodes(DOFS_ULTRA, &pl);
    CHECK(DofPlanFarOnly(&pl, DOFS_ULTRA) && pl.side[DOF_NEAR].n == 0 && pl.side[DOF_FAR].n == DofRampN(DOFS_ULTRA, DOF_FAR), "the preview's plan");
    // a camera that swings in and out (148 .. 152, the log's edge, at 60 fps): never a snap, never none, the focus steady
    f = 0.0f;
    for (i = 0; i < 600; ++i) {
        const float w = 150.0f + 2.0f * sinf((float)i * 0.3f);
        const float before = f;
        src = DofPickFocus(0, 0, 0.0f, 1, w, &Ft);
        CHECK(src == DOFF_CLOSE || src == DOFF_PLAYER, "frame %d: a focus at %.1f", i, w);
        if (i && !DofSameSubject(src, prev)) ++snaps;
        f = DofFocusStep(f, Ft, 1.0f / 60.0f, i == 0 || !DofSameSubject(src, prev));
        CHECK(i == 0 || fabsf(f - before) < 1e-3f, "frame %d: the focus holds (%.3f -> %.3f)", i, before, f);
        prev = src;
    }
    CHECK(snaps == 0 && fabsf(f - DOF_F_MIN) < 0.01f, "no snap in 600 frames; the focus %.0f", f);
    // the player walks away from a close camera: the focus follows smoothly from DOF_F_MIN
    f = DOF_F_MIN, prev = DOFF_CLOSE;
    for (i = 0; i < 120; ++i) {
        const float w = 120.0f + 4.0f * (float)i, before = f;
        src = DofPickFocus(0, 0, 0.0f, 1, w, &Ft);
        f = DofFocusStep(f, Ft, 1.0f / 60.0f, !DofSameSubject(src, prev));
        CHECK(f >= before - 1e-3f && f <= DofClampF(w) + 1e-3f, "walking away, frame %d: %.0f -> %.0f (target %.0f)", i, before, f, w);
        prev = src;
    }
}

static void TestProbe(void)
{
    DofProbeIn in;
    float share;
    int c;
    CHECK(DofProbeCodeOf(100.0f) == 0 && DofProbeCodeOf(160.0f) == 1 && DofProbeCodeOf(1000.0f) == 3 && DofProbeCodeOf(1e9f) == DOF_PROBE_N,
          "probe codes");
    // the light grid's 2D depth (view depth ~27 000) or a cleared buffer: flat
    memset(&in, 0, sizeof in);
    in.n = DOF_PROBE_GX * DOF_PROBE_GY;
    in.hist[DofProbeCodeOf(27000.0f)] = in.n - 5, in.hist[3] = 5;
    in.figMin = -1;
    CHECK(DofProbeVerdict(&in, 1500.0f, &share) == DOFP_FLAT && share > 0.99f, "overwritten: flat");
    // v3.109.0 MIST: the numbers of 4:2B, 5:06 and 2:17: walls close by all round, she stands among them: no flat depth
    for (c = 0; c < 3; ++c) {
        static const int kNear[3] = { 0, 7, 5 };
        memset(&in, 0, sizeof in), in.n = 576, in.hist[2] = 576 - kNear[c], in.hist[1] = kNear[c], in.figN = 8, in.figMin = c ? 1 : 2;
        CHECK(DofProbeVerdict(&in, 470.0f, &share) == DOFP_OK, "a small room seen from close by: its depth is good (%d)", c);
    }
    CHECK(DofProbeVerdict(&in, 5000.0f, &share) == DOFP_FLAT, "she is somewhere else than that one depth: flat");
    in.figN = 0;
    CHECK(DofProbeVerdict(&in, 470.0f, &share) == DOFP_FLAT, "nothing seen of her: flat, as before");
    for (c = 0; c <= DOF_PROBE_N; c += DOF_PROBE_N) {
        memset(&in, 0, sizeof in), in.n = in.hist[c] = 576, in.figN = 9, in.figMin = c;
        CHECK(DofProbeVerdict(&in, c ? 40000.0f : 100.0f, &share) == DOFP_FLAT, "a cleared depth stays flat (%d)", c);
    }
    memset(&in, 0, sizeof in);
    // a room: spread codes, her figure at code 3 (F 1500: expected 3)
    memset(&in, 0, sizeof in);
    in.n = 576;
    for (c = 0; c <= DOF_PROBE_N; ++c) in.hist[c] = 64;
    in.figMin = 3, in.figN = 9;
    CHECK(DofProbeVerdict(&in, 1500.0f, &share) == DOFP_OK, "a room's depth: ok");
    in.figMin = 4;
    CHECK(DofProbeVerdict(&in, 1500.0f, &share) == DOFP_OK, "one code of slack (the figure's edge)");
    in.figMin = 6;
    CHECK(DofProbeVerdict(&in, 1500.0f, &share) == DOFP_PLAYER, "only far things where she stands");
    in.figN = 0;
    CHECK(DofProbeVerdict(&in, 1500.0f, &share) == DOFP_OK, "no figure samples: the grid decides");
    in.n = 20;
    CHECK(DofProbeVerdict(&in, 1500.0f, &share) == DOFP_FEW, "too few");
    {   // v3.45 QS345-02 / QS345-03: the fallback reads with the legacy meaning; the write order per value
        int rw, mk;
        CHECK(DofStrMigrate("Low", 0, &rw, &mk) == DOFS_MEDIUM && DofStrMigrate("1", 0, &rw, &mk) == DOFS_HIGH &&
              DofStrMigrate("0", 0, &rw, &mk) == DOFS_MEDIUM && DofStrMigrate("High", 0, &rw, &mk) == DOFS_HIGH &&
              DofStrMigrate("Medium", 0, &rw, &mk) == DOFS_MEDIUM, "v3.45 QS345-02: with no marker (the ini fallback too) a legacy "
              "Low / 0 reads Medium, 1 / High reads High");
        CHECK(DofStrWriteOrder(DOFS_LOW, 1) == DOFW_VALUE && DofStrWriteOrder(DOFS_MEDIUM, 1) == DOFW_VALUE &&
              DofStrWriteOrder(DOFS_LOW, 0) == DOFW_MARK_VALUE && DofStrWriteOrder(DOFS_MEDIUM, 0) == DOFW_VALUE_MARK &&
              DofStrWriteOrder(DOFS_HIGH, 0) == DOFW_VALUE_MARK && DofStrWriteOrder(DOFS_ULTRA, 0) == DOFW_VALUE_MARK &&
              DofStrWriteOrder(DOFS_ULTRA, 1) == DOFW_VALUE, "v3.45 QS345-03: marked: the value only; unmarked: Medium / High "
              "first (same meaning either way), a new Low after the marker (taken back if the value fails)");
    }
    CHECK(DofProbeRetry(DOFP_NOREAD, 0, 1) && DofProbeRetry(DOFP_NOREAD, 0, 2) && !DofProbeRetry(DOFP_NOREAD, 0, DOF_PROBE_TRIES) &&
          !DofProbeRetry(DOFP_NOREAD, 1, 1) && !DofProbeRetry(DOFP_OK, 0, 1) && !DofProbeRetry(DOFP_NONE, 0, 1) &&
          !DofProbeRetry(DOFP_FLAT, 0, 1), "v3.45 RB345-01: a transient no-read is retried (tries left, read back not off); "
          "the terminal off and every verdict end the room's probe");
    CHECK(DOFP_NOREAD < DOFP_N && strstr(kDofProbeName[DOFP_NOREAD], "not probed: no read back") == kDofProbeName[DOFP_NOREAD] &&
          strstr(kDofProbeName[DOFP_NOREAD], ": on"), "v3.45 RB345: the honest verdict: not probed, drawn");
}

static void TestPreview(void)
{
    DofPrevIn in;
    int why;
    memset(&in, 0, sizeof in);
    in.previewOn = 1, in.hook = 1, in.pausedGame = 1, in.haveCopy = 1, in.haveDepth = 1;
    CHECK(DofPreviewMode(&in, &why) == DOFV_SCENE && why == DOFW_SCENE, "the paused scene");
    in.haveDepth = 0;
    CHECK(DofPreviewMode(&in, &why) == DOFV_CARD && why == DOFW_NODEPTH, "no depth map: the card");
    in.haveDepth = 1, in.haveCopy = 0;
    CHECK(DofPreviewMode(&in, &why) == DOFV_CARD && why == DOFW_NOCOPY, "no copy");
    in.haveCopy = 1, in.pausedGame = 0;
    CHECK(DofPreviewMode(&in, &why) == DOFV_CARD && why == DOFW_NOPAUSE, "from the title");
    in.failed = 1;
    CHECK(DofPreviewMode(&in, &why) == DOFV_NONE && why == DOFW_FAILED, "failed");
    in.failed = 0, in.hook = 0;
    CHECK(DofPreviewMode(&in, &why) == DOFV_NONE && why == DOFW_NOHOOK, "no hook");
    in.previewOn = 0;
    CHECK(DofPreviewMode(&in, &why) == DOFV_NONE && why == DOFW_OFF, "off");
    {   // v3.59 DF359: the page's Filter is Spirit Vision: no depth of field on the preview, as in play
        memset(&in, 0, sizeof in);
        in.previewOn = 1, in.hook = 1, in.pausedGame = 1, in.haveCopy = 1, in.haveDepth = 1, in.spirit = 1;
        CHECK(DofPreviewMode(&in, &why) == DOFV_NONE && why == DOFW_SPIRIT, "Spirit Vision on the page: none");
        in.pausedGame = 0;
        CHECK(DofPreviewMode(&in, &why) == DOFV_NONE && why == DOFW_SPIRIT, "Spirit Vision from the title: none (not the card)");
        in.spirit = 0;
        CHECK(DofPreviewMode(&in, &why) == DOFV_CARD && why == DOFW_NOPAUSE, "another filter: the card again");
        in.spirit = 1, in.failed = 1, why = -1;
        CHECK(DofPreviewMode(&in, &why) == DOFV_NONE && why == DOFW_FAILED, "failed still says failed");
        CHECK(strstr(kDofWhy[DOFW_SPIRIT], "Spirit Vision") != NULL, "the reason names Spirit Vision");
    }
    // (v3.47 DF347: the card's sample depth is tested in TestBand)
    CHECK(DofCodeAlpha(8) == 128u && DofCodeAlpha(0) == 0u && DofCodeAlpha(-3) == 0u, "the probe's code alpha");
}

// DF343-001: the cleanup runs on every exit after the first stencil write (success, a failed draw, a fault), once
static int RunFrame(DofStGuard *g, int failAt, int faultAt)  // steps 0 clean, 1 mark, 2 compose; 1 = all drawn
{
    int step, ok = 1;
    DofStBegin(g);
    for (step = 0; step < 3 && ok; ++step) {
        if (step == faultAt) return -1;  // the fault handler cleans (below)
        ok = step != failAt;
    }
    if (DofStEnd(g)) { /* the cleanup quad */ }
    return ok;
}
static void TestStencilGuard(void)
{
    int f, k;
    for (f = -1; f < 3; ++f)
        for (k = -1; k < 3; ++k) {
            DofStGuard g;
            int r;
            memset(&g, 0, sizeof g);
            r = RunFrame(&g, f, k);
            if (r < 0) CHECK(DofStEnd(&g) == 1, "a fault at step %d: the handler cleans", k);
            CHECK(!g.dirty && g.cleaned == 1 && g.begun == 1, "fail %d fault %d: cleaned exactly once (%d)", f, k, g.cleaned);
            CHECK(DofStEnd(&g) == 0, "a second End does nothing");
        }
    {
        DofStGuard g;
        memset(&g, 0, sizeof g);
        CHECK(DofStEnd(&g) == 0, "no write begun: no cleanup (the chain failed before marking)");
    }
}

// DF343-001b: every exit (normal, a failed step, a fault at any point after the save) restores once, in order
static void TestRestorePlan(void)
{
    int saved, rs, held, dirty;
    for (saved = 0; saved < 2; ++saved)
        for (rs = 0; rs < 2; ++rs)
            for (held = 0; held < 2; ++held)
                for (dirty = 0; dirty < 2; ++dirty) {
                    DofRestoreIn f;
                    int st[DOFR_N], n, i, pos[DOFR_N];
                    f.saved = saved, f.rsSaved = rs, f.held = held, f.dirty = dirty;
                    n = DofRestorePlan(&f, st);
                    for (i = 0; i < DOFR_N; ++i) pos[i] = -1;
                    for (i = 0; i < n; ++i) pos[st[i]] = i;
                    CHECK((pos[DOFR_TARGET] >= 0) == held && (pos[DOFR_RELEASE] >= 0) == held, "target set back / released when held");
                    CHECK((pos[DOFR_CLEAN] >= 0) == (held && dirty), "the stencil cleaned when written, on the saved target");
                    CHECK((pos[DOFR_STATE] >= 0) == (saved || rs) && (pos[DOFR_VIEWPORT] >= 0) == saved, "states and viewport");
                    if (pos[DOFR_CLEAN] >= 0) CHECK(pos[DOFR_TARGET] < pos[DOFR_CLEAN] && (pos[DOFR_STATE] < 0 || pos[DOFR_CLEAN] < pos[DOFR_STATE]),
                                                    "clean after the target is back, before the states");
                    if (pos[DOFR_STATE] >= 0 && pos[DOFR_TARGET] >= 0) CHECK(pos[DOFR_TARGET] < pos[DOFR_STATE], "target before states");
                    if (pos[DOFR_VIEWPORT] >= 0) CHECK(pos[DOFR_STATE] < pos[DOFR_VIEWPORT], "viewport after FxRestore (it sets its own)");
                    if (pos[DOFR_RELEASE] >= 0) CHECK(pos[DOFR_RELEASE] == n - 1, "released last");
                    CHECK(DofRestorePlan(&f, st) == 0, "restore once: a second exit (a fault in the handler path) does nothing");
                }
}

// v3.44 DF344: every asked frame gets one reason; the room line's lists; the first of each kind (v3.52 FX352: no DOFN_NEAR)
static void TestWhyNot(void)
{
    DofTally t;
    char buf[1024];
    int g, k, first = 0;
    CHECK(DofGateWhyNot(DOFG_ON) == DOFN_DRAWN && DofGateWhyNot(DOFG_OFF) < 0 && DofGateWhyNot(DOFG_NOTPLAY) < 0, "gate: on / not counted");
    for (g = DOFG_PHASE; g < DOFG_N; ++g) {
        const int w = DofGateWhyNot(g);
        CHECK(w >= DOFN_PHASE && w <= DOFN_DESIGN_END, "gate %d is a by-design skip (%d)", g, w);
    }
    CHECK(DofGateWhyNot(DOFG_FP) == DOFN_FP && DofGateWhyNot(DOFG_GAMEPLAY) == DOFN_CUTMODE && DofGateWhyNot(DOFG_VIEW) == DOFN_VIEW,
          "gate names");
    // the no-focus reasons (v3.43: a fault in the matrix call, every frame: READ)
    CHECK(DofNoFocusWhy(0, 1500.0f, 1, 0) == DOFN_READ, "a fault reading the player / the matrix");
    CHECK(DofNoFocusWhy(1, -300.0f, 0, 0) == DOFN_BEHIND && DofNoFocusWhy(1, 0.0f, 0, 0) == DOFN_BEHIND, "behind the camera");
    CHECK(DofNoFocusWhy(1, sqrtf(-1.0f), 0, 0) == DOFN_BEHIND && DofNoFocusWhy(1, 2.0e6f, 1, 0) == DOFN_BEHIND, "NaN / too far");
    CHECK(DofNoFocusWhy(1, 120.0f, 0, 1) == DOFN_OFFSCREEN, "v3.52 FX352: a close player off screen in a cut-scene: off screen");
    CHECK(DofNoFocusWhy(1, 1500.0f, 0, 1) == DOFN_OFFSCREEN, "a cut-scene with her off screen");
    for (k = 0; k < 2; ++k) {  // whatever DofNoFocusWhy says is a refusal, never "drawn" or a by-design skip
        const float ws[5] = { -1.0f, 0.0f, 100.0f, 1500.0f, 3.0e6f };
        int i;
        for (i = 0; i < 5; ++i) {
            const int w = DofNoFocusWhy(k, ws[i], i & 1, i & 1);
            CHECK(w > DOFN_DESIGN_END && w < DOFN_N, "no-focus reason %d is a refusal", w);
        }
    }
    // the agreement with DofPickFocus: when it finds the player, DofNoFocusWhy is never needed; when it does not, a reason
    {
        const float ws[6] = { -50.0f, 100.0f, 151.0f, 1500.0f, 9.0e5f, 2.0e6f };
        int i, ph, fig;
        for (i = 0; i < 6; ++i)
            for (ph = 0; ph < 2; ++ph)
                for (fig = 0; fig < 2; ++fig) {
                    float F;
                    const int src = DofPickFocus(ph, 0, 0.0f, fig || ph == 0, ws[i], &F);
                    if (src == DOFF_NONE) {
                        const int w = DofNoFocusWhy(1, ws[i], fig, ph);
                        CHECK(w == DOFN_BEHIND || w == DOFN_OFFSCREEN, "w %.0f phase %d fig %d: %d", ws[i], ph, fig, w);
                        CHECK(!(ws[i] > 0.0f && ws[i] < 1.0e6f) || (ph == 1 && !fig), "v3.52 FX352: no focus only behind, too far or off "
                              "screen (w %.0f)", ws[i]);
                    } else {
                        CHECK((src == DOFF_PLAYER && ws[i] > DOF_F_NOFOCUS) || (src == DOFF_CLOSE && ws[i] > 0.0f && ws[i] <= DOF_F_NOFOCUS),
                              "the player found at %.0f (%d)", ws[i], src);
                    }
                }
    }
    // the tally
    memset(&t, 0, sizeof t);
    first += DofTallyAdd(&t, DOFN_DRAWN);
    first += DofTallyAdd(&t, DOFN_DRAWN);
    CHECK(first == 0, "drawn is never a first refusal");
    CHECK(DofTallyAdd(&t, DOFN_READ) == 1 && DofTallyAdd(&t, DOFN_READ) == 0 && DofTallyAdd(&t, DOFN_READ) == 0, "logged once a room");
    CHECK(DofTallyAdd(&t, DOFN_PHASE) == 1 && DofTallyAdd(&t, DOFN_PHASE) == 0, "a skip once too");
    CHECK(DofTallyAdd(&t, -1) == 0 && DofTallyAdd(&t, DOFN_N) == 0, "out of range: ignored");
    CHECK(DofTallyAsked(&t) == 5 && DofTallyDesign(&t) == 2, "asked 2 drawn + 3 refused; 2 skipped (%u %u)", DofTallyAsked(&t), DofTallyDesign(&t));
    DofTallyText(&t, 0, buf, (int)sizeof buf);
    CHECK(!strcmp(buf, "the player's position could not be projected 3"), "refusals text: %s", buf);
    DofTallyText(&t, 1, buf, (int)sizeof buf);
    CHECK(!strcmp(buf, "paused or an overlay 2"), "skips text: %s", buf);
    for (k = 0; k < 1234; ++k) DofTallyAdd(&t, DOFN_PROBEOFF);
    DofTallyAdd(&t, DOFN_NORT);
    DofTallyText(&t, 0, buf, (int)sizeof buf);
    CHECK(!strcmp(buf, "the player's position could not be projected 3, the room's depth probe turned it off 1234, "
                       "our render targets are not ready 1"), "refusals in enum order: %s", buf);
    memset(&t, 0, sizeof t);
    DofTallyText(&t, 0, buf, (int)sizeof buf);
    CHECK(!strcmp(buf, "none"), "empty: none (%s)", buf);
    for (k = 0; k < DOFN_N; ++k) t.n[k] = 4000000000u;
    DofTallyText(&t, 0, buf, 64);
    CHECK(strlen(buf) == 63, "a small buffer is cut, terminated (%u)", (unsigned)strlen(buf));
    DofTallyText(&t, 0, buf, (int)sizeof buf);
    CHECK(strlen(buf) < sizeof buf - 1 && buf[strlen(buf) - 1] == '0', "every refusal fits the room line's buffer (%u)", (unsigned)strlen(buf));
    for (k = 0; k < DOFN_N; ++k) {
        const char *s = kDofWhyNot[k];
        int c = 0;
        for (; *s; ++s) c += *s == ',' || *s == ';';
        CHECK(c == 0, "reason %d has no comma or semicolon (logcheck splits on them)", k);
    }
}

static void TestSizes(void)
{
    CHECK(DofLevelDim(1920, 1) == 960 && DofLevelDim(1920, 3) == 240 && DofLevelDim(1080, 3) == 135 && DofLevelDim(9, 3) == 8,
          "level sizes");
    CHECK(DofChainBytes(1920, 1080) > 1920u * 1080u * 4u && DofChainBytes(1920, 1080) < 1920u * 1080u * 6u, "chain bytes (%u)",
          DofChainBytes(1920, 1080));
}

// v3.61 DF361 (issue 11): the probe's read-back check, Room 302's first-person cut-scenes, the surfaces' formats
static void TestReadCheck(void)
{
    int read[DOF_CAL_N], k, t;
    for (t = 0; t < 2; ++t) {
        for (k = 0; k < DOF_CAL_N; ++k) read[k] = DofCalCode(k, t);
        CHECK(DofCalOk(read, t), "the patches as drawn read ok (try %d)", t);
        CHECK(!DofCalOk(read, t + 1), "a stale copy of the other try's patches fails (try %d)", t);
        for (k = 0; k < DOF_CAL_N; ++k) CHECK(DofCalCode(k, t) >= 1 && DofCalCode(k, t) <= DOF_PROBE_N, "a patch's code is a probe code");
    }
    for (k = 0; k < DOF_CAL_N; ++k) read[k] = 0;
    CHECK(!DofCalOk(read, 0) && !DofCalOk(read, 1), "the RTX 5080 tester's read back (all zero) fails");
    for (k = 0; k < DOF_CAL_N; ++k) read[k] = 15;
    CHECK(!DofCalOk(read, 0), "alpha 255 everywhere fails");
    CHECK(DofCalFits(3840, 2160) && DofCalFits(2560, 1440) && DofCalFits(1280, 720) && DofCalFits(640, 480), "the patches fit common sizes");
    CHECK(!DofCalFits(256, 200), "a tiny map has no room for them");
    for (k = 0; k < 4; ++k) {  // the patches never overlap a grid sample (x = (gx + 0.5) w / 32, y = (gy + 0.5) h / 18)
        static const int kW[4] = { 3840, 2560, 1280, 640 }, kH[4] = { 2160, 1440, 720, 480 };
        const int gx0 = (int)(0.5f * (float)kW[k] / DOF_PROBE_GX), gy0 = (int)(0.5f * (float)kH[k] / DOF_PROBE_GY);
        CHECK(gx0 >= DofCalX(DOF_CAL_N) && gy0 >= DOF_CAL_PX, "the grid's first sample (%d, %d) lies past the patches at %dx%d", gx0, gy0, kW[k], kH[k]);
    }
    CHECK(DOFP_BADREAD < DOFP_N && strstr(kDofProbeName[DOFP_BADREAD], "wrong pixels") && strstr(kDofProbeName[DOFP_BADREAD], ": on"),
          "the verdict's name says on");
    CHECK(!DofProbeRetry(DOFP_BADREAD, 0, 0), "a bad read back is not retried in the room (the session stops probing)");
}
static void TestFpCut(void)
{
    CHECK(DofGateFpCut(DOFG_ON, DOFF_NONE, 1, 1, 0.0f) == DOFG_FP, "Room 302 cut-scene, view depth 0: first person");
    CHECK(DofGateFpCut(DOFG_ON, DOFF_NONE, 1, 1, -5.0f) == DOFG_FP, "behind: first person");
    {
        volatile float neg = -1.0f;
        CHECK(DofGateFpCut(DOFG_ON, DOFF_NONE, 1, 1, sqrtf(neg)) == DOFG_FP, "NaN view depth: first person");
    }
    CHECK(DofGateFpCut(DOFG_ON, DOFF_NONE, 0, 1, 0.0f) == DOFG_ON, "not Room 302: still a refusal");
    CHECK(DofGateFpCut(DOFG_ON, DOFF_NONE, 1, 0, 0.0f) == DOFG_ON, "play (phase 0) is the gate's own DOFG_FP already");
    CHECK(DofGateFpCut(DOFG_ON, DOFF_PLAYER, 1, 1, 600.0f) == DOFG_ON, "a focus: drawn");
    CHECK(DofGateFpCut(DOFG_ON, DOFF_NONE, 1, 1, 600.0f) == DOFG_ON, "far but no focus (off screen): a refusal");
    CHECK(DofGateFpCut(DOFG_PHASE, DOFF_NONE, 1, 1, 0.0f) == DOFG_PHASE, "another gate kept");
    CHECK(DofGateWhyNot(DOFG_FP) == DOFN_FP && DOFN_FP <= DOFN_DESIGN_END, "counted by design");
}
static void TestFormats(void)
{
    CHECK(DofBackFmtOk(21) && DofBackFmtOk(22) && DofBackFmtOk(23) && DofBackFmtOk(24) && DofBackFmtOk(25), "32- and 16-bit back buffers");
    CHECK(!DofBackFmtOk(20) && !DofBackFmtOk(26) && !DofBackFmtOk(0), "others refused");
    CHECK(DofStencil8(75) == 1 && DofStencil8(83) == 1, "D24S8 / D24FS8: 8 stencil bits");
    CHECK(DofStencil8(80) == 0 && DofStencil8(77) == 0 && DofStencil8(71) == 0 && DofStencil8(73) == 0 && DofStencil8(79) == 0,
          "D16 / D24X8 / D32 / D15S1 / D24X4S4: fewer");
    CHECK(DofStencil8(0x5A544E49u) == -1, "INTZ / unknown: tried");
    CHECK(!strcmp(DofFmtName(75), "D24S8") && !strcmp(DofFmtName(22), "X8R8G8B8") && !strcmp(DofFmtName(12345), "?"), "names");
}

// v3.70.1 DF3701 (the Wall Boss room, stage 0x0B room 7, F ~ 2202): a focus farther than DOF_F_DEEP widens the sharp band on
// both sides and spreads its steps; at or under it every slice is v3.70's, bit for bit; DofDeepFocus=0 is v3.70's everywhere
static float LegacyW(float F, int s, int sd, int c) { return F * DofGridR(kDofRamp[s][sd].g[c - 1]); }  // v3.70's DofSliceW
static void TestDeep(void)
{
    static const float kTab[] = { 400.0f, 1000.0f, 2200.0f, 3000.0f };
    const float p22 = P22(), p32 = P32();
    int s, sd, c, k, bad = 0, badPlan = 0, badBand = 0;
    CHECK(g_dofDeep == 1, "the far-focus rule is on by default");
    for (k = 0; k <= 2000; ++k) {  // F 50 .. 1500 (the normal third-person and Shoulder range 150 .. 1500 inside it): v3.70's
        const float F = k == 2000 ? DOF_F_DEEP : 50.0f * powf(DOF_F_DEEP / 50.0f, (float)k / 2000.0f);
        DofPlanT a, b;
        DofSliceList la, lb;
        for (s = 0; s < DOFS_N; ++s) {
            for (sd = 0; sd < DOF_SIDES; ++sd)
                for (c = 1; c <= DofRampN(s, sd); ++c)
                    if (DofSliceW(F, s, sd, c) != LegacyW(F, s, sd, c)) ++bad;
            DofMakePlan(F, p22, p32, s, &a);
            g_dofDeep = 0, DofMakePlan(F, p22, p32, s, &b), g_dofDeep = 1;
            if (memcmp(&a, &b, sizeof a)) ++badPlan;
        }
        DofMakeBandList(F, p22, p32, &la);
        g_dofDeep = 0, DofMakeBandList(F, p22, p32, &lb), g_dofDeep = 1;
        if (memcmp(&la, &lb, sizeof la)) ++badBand;
    }
    CHECK(!bad && !badPlan && !badBand, "F <= %.0f: every slice, plan and depth map bit-identical to v3.70 (%d %d %d misses)", DOF_F_DEEP, bad,
          badPlan, badBand);
    CHECK(DofDeepK(DOF_F_DEEP) == 1.0f && DofDeepS(DOF_F_DEEP) == 1.0f && DofDeepK(0.0f) == 1.0f && DofDeepK(-5.0f) == 1.0f, "k = s = 1 up to it");
    bad = 0;
    for (k = 0; k <= 400; ++k) {  // DofDeepFocus=0: v3.70's at every focus
        const float F = 50.0f * powf(20000.0f / 50.0f, (float)k / 400.0f);
        g_dofDeep = 0;
        for (s = 0; s < DOFS_N; ++s)
            for (sd = 0; sd < DOF_SIDES; ++sd)
                for (c = 1; c <= DofRampN(s, sd); ++c)
                    if (DofSliceW(F, s, sd, c) != LegacyW(F, s, sd, c)) ++bad;
        g_dofDeep = 1;
    }
    CHECK(!bad, "DofDeepFocus=0: v3.70's rule at every focus (%d misses)", bad);
    bad = 0;
    for (k = 1; k <= 400; ++k) {  // F over DOF_F_DEEP: wider on both sides, the steps spread, every slice still outwards
        const float F = DOF_F_DEEP * powf(20000.0f / DOF_F_DEEP, (float)k / 400.0f);
        for (s = 0; s < DOFS_N; ++s)
            for (sd = 0; sd < DOF_SIDES; ++sd) {
                const int N = DofRampN(s, sd);
                for (c = 1; c <= N; ++c) {
                    const float w = DofSliceW(F, s, sd, c), w0 = LegacyW(F, s, sd, c);
                    if (sd == DOF_FAR ? !(w > w0 && w > F) : !(w < w0 && w < F && w > 0.0f)) ++bad;
                    if (c > 1 && (sd == DOF_FAR ? !(w > DofSliceW(F, s, sd, c - 1)) : !(w < DofSliceW(F, s, sd, c - 1)))) ++bad;
                }
                {   // the ramp's spread (its last slice over its first) is wider than v3.70's
                    const float r = DofSliceW(F, s, sd, N) / DofSliceW(F, s, sd, 1), r0 = LegacyW(F, s, sd, N) / LegacyW(F, s, sd, 1);
                    if (sd == DOF_FAR ? !(r > r0) : !(r < r0)) ++bad;
                }
            }
    }
    CHECK(!bad, "F > %.0f: the sharp band wider on both sides, its steps spread, still outwards (%d misses)", DOF_F_DEEP, bad);
    {   // continuous at DOF_F_DEEP (no jump as the focus crosses it)
        const float a = DofSliceW(DOF_F_DEEP, DOFS_MEDIUM, DOF_FAR, 1), b = DofSliceW(DOF_F_DEEP * 1.001f, DOFS_MEDIUM, DOF_FAR, 1);
        const float c0 = DofSliceW(DOF_F_DEEP, DOFS_HIGH, DOF_NEAR, 6), c1 = DofSliceW(DOF_F_DEEP * 1.001f, DOFS_HIGH, DOF_NEAR, 6);
        CHECK(fabsf(b / a - 1.0f) < 0.005f && fabsf(c1 / c0 - 1.0f) < 0.005f, "continuous at %.0f (%.4f %.4f)", DOF_F_DEEP, b / a, c1 / c0);
    }
    {   // the Wall Boss room (F 2202): R3's target (Medium's far blur from about 2.5 F, was 1.59 F); the near room sharp from about a
        // third of F (was 0.56 F); the four steps of a ramp over a depth ratio of 1.37 (was 1.30)
        const float F = 2202.0f;
        const float fa = DofSliceW(F, DOFS_MEDIUM, DOF_FAR, 1) / F, ne = DofSliceW(F, DOFS_MEDIUM, DOF_NEAR, 1) / F;
        const float sp = DofSliceW(F, DOFS_MEDIUM, DOF_FAR, 4) / DofSliceW(F, DOFS_MEDIUM, DOF_FAR, 1);
        CHECK(fa > 2.45f && fa < 2.75f && ne > 0.30f && ne < 0.37f && sp > 1.35f && sp < 1.40f, "Wall Boss Medium: far %.2f F, near %.2f F, spread %.3f",
              fa, ne, sp);
        for (s = 0; s < DOFS_N; ++s)
            CHECK(DofSliceW(F, s, DOF_NEAR, 1) < 0.7f * LegacyW(F, s, DOF_NEAR, 1) && DofSliceW(F, s, DOF_FAR, 1) > 1.5f * LegacyW(F, s, DOF_FAR, 1),
                  "Wall Boss %s: both band edges moved well out", kDofStrName[s]);
    }
    {   // F 20000 (DOF_F_MAX): the far side past the far plane (a far focus: the distance stays sharp), the near side still drawn
        DofPlanT pl;
        for (s = 0; s < DOFS_N; ++s) {
            CHECK(DofMakePlan(20000.0f, p22, p32, s, &pl) && pl.side[DOF_FAR].n == 0 && pl.side[DOF_NEAR].n == DofRampN(s, DOF_NEAR),
                  "F 20000 %s: no far slice, every near one (%d + %d)", kDofStrName[s], pl.side[DOF_FAR].n, pl.side[DOF_NEAR].n);
            for (c = 0; c < pl.side[DOF_NEAR].n; ++c) CHECK(pl.side[DOF_NEAR].s[c].w > 4.0f * kN, "the near slices stay off the near plane");
        }
        CHECK(DofDeepS(20000.0f) == DOF_DEEP_SMAX, "the spread is capped");
    }
    printf("  far-focus band (sharp from .. to = the first near / far slice; full ramp to = the last ones), v3.70 -> v3.70.1:\n");
    for (k = 0; k < 4; ++k)
        for (s = 0; s < DOFS_N; ++s) {
            const float F = kTab[k];
            const int nN = DofRampN(s, DOF_NEAR), nF = DofRampN(s, DOF_FAR);
            printf("    F %5.0f %-6s sharp %5.0f .. %6.0f -> %5.0f .. %6.0f; ramps %5.0f .. %6.0f -> %5.0f .. %6.0f\n", F, kDofStrName[s],
                   LegacyW(F, s, DOF_NEAR, 1), LegacyW(F, s, DOF_FAR, 1), DofSliceW(F, s, DOF_NEAR, 1), DofSliceW(F, s, DOF_FAR, 1),
                   LegacyW(F, s, DOF_NEAR, nN), LegacyW(F, s, DOF_FAR, nF), DofSliceW(F, s, DOF_NEAR, nN), DofSliceW(F, s, DOF_FAR, nF));
        }
}
// v3.70.1 DF3701: the GPU ladder's level 1 (BGG_HALF): every other quarter step, still blended: the same first blur at the
// same depth, the same deepest blur, no step over half a level, fewer draws than the full plan
static int CodeQ(const DofSideT *t, int s, int sd, float zs) { return DofCodeQ(s, sd, DofEmulateCode(t, sd, zs)); }
static void TestHalf(void)
{
    static const float kFoc[] = { 300.0f, 1000.0f, 2202.0f, 6000.0f };
    const float p22 = P22(), p32 = P32();
    int s, f, sd, k;
    for (s = 0; s < DOFS_N; ++s)
        for (f = 0; f < 4; ++f)
            for (k = 0; k < 2; ++k) {  // the full plan; a close player's (the far side only)
                DofPlanT full, half;
                int bad = 0, i, comp = 0, compH = 0, compW = 0, n, nH, nW;
                const float F = kFoc[f];
                DofMakePlan(F, p22, p32, s, &full);
                if (k) DofPlanFarOnly(&full, s);
                half = full;
                CHECK(DofPlanHalf(&half, s) == (full.n > 0), "a plan stays a plan");
                for (sd = 0; sd < DOF_SIDES; ++sd) {
                    const DofSideT *a = &full.side[sd], *b = &half.side[sd];
                    int prevQ = 0;
                    if (!a->n) { CHECK(!b->n && b->codes == 1u, "an empty side stays empty"); continue; }
                    CHECK(b->n >= (a->n + 1) / 2 && b->n <= a->n / 2 + 1 && b->s[0].code == a->s[0].code && b->s[0].w == a->s[0].w &&
                          b->s[b->n - 1].code == a->s[a->n - 1].code && b->maxQ == a->maxQ,
                          "%s F %.0f %s: the first and the deepest step kept (%d of %d)", kDofStrName[s], F, kDofSideName[sd], b->n, a->n);
                    for (i = 0; i <= 600; ++i) {  // along the depth, outwards from the focus
                        const float w = sd == DOF_FAR ? F * powf(2.0f, (float)i / 100.0f) : F * powf(2.0f, -(float)i / 150.0f);
                        const float zs = w >= kF ? 0.0f : w <= kN ? 1.0f : p22 + p32 / w;
                        const int qa = CodeQ(a, s, sd, zs), qb = CodeQ(b, s, sd, zs);
                        if (qb > qa || qa - qb > 1 || qb < prevQ || qb - prevQ > 2) ++bad;
                        prevQ = qb;
                    }
                    CHECK(!bad, "%s F %.0f %s%s: within a quarter of the full blur, steps of at most a half level (%d misses)", kDofStrName[s], F,
                          kDofSideName[sd], k ? " (far only)" : "", bad);
                }
                n = DofFrameDraws(&full, s, 1, &comp);
                nH = DofFrameDraws(&half, s, 1, &compH);
                nW = DofFrameDraws(&full, s, 0, &compW);  // v3.69's level 1: whole levels (hard edges)
                if (full.n > 2) CHECK(nH < n, "%s F %.0f: fewer draws (%d < %d)", kDofStrName[s], F, nH, n);
                if (f == 1 && !k)
                    printf("  GPU ladder level 1 %s (F 1000): full %d draws (%d slices + %d composite), half steps %d (%d + %d), v3.69's whole "
                           "levels %d (%d + %d)\n", kDofStrName[s], n, full.n, comp, nH, half.n, compH, nW, full.n, compW);
            }
}

// v3.71 DF371: the depth feather (QA 3 of v3.70.1: the hard line where the blur starts). D = 1 is v3.70.1 exactly (the same
// z, no alpha test, the same codes and draws); for D 2 .. 8: the dither's sets nested, every sub-quad in order outwards with
// no sub-zone crossing a neighbour's, centred on its slice (the sub-depths' mean = the slice's grid), the code monotone in
// depth for every dither rank, outside the zones the old code at every rank, coverage about (j + 1) / D. Prints the draws
// per GPU ladder level (budget_gpu_sim.h: 0 full, 1 half steps, 2 far side only in half steps, 3 off).
static float FzAt(float w, float p22, float p32) { return w >= kF ? 0.0f : w <= kN ? 1.0f : p22 + p32 / w; }
static void TestFeather(void)
{
    static const float kFoc[] = { 300.0f, 1000.0f, 1500.0f, 2202.0f, 2284.0f, 6000.0f, 20000.0f };
    const float p22 = P22(), p32 = P32();
    int s, f, v, sd, D, i, k, j, r;
    {   // the dither: a permutation of 0..15; the sets nested; coverage about (j + 1) / D; the last sub-quad untested
        unsigned seen = 0;
        for (r = 0; r < 16; ++r) seen |= 1u << kDofBayer4[r];
        CHECK(seen == 0xFFFFu, "the 4 x 4 Bayer matrix holds every rank once");
        for (D = 1; D <= DOF_FEATHER_MAX; ++D)
            for (j = 0; j < D; ++j) {
                int cov = 0, nest = 1;
                for (r = 0; r < 16; ++r) {
                    cov += DofFeatherPass(r, j, D);
                    if (j + 1 < D && DofFeatherPass(r, j, D) && !DofFeatherPass(r, j + 1, D)) nest = 0;
                }
                CHECK(nest, "D %d: sub-quad %d's pixels are inside sub-quad %d's", D, j, j + 1);
                CHECK(fabs((double)cov - 16.0 * (j + 1) / D) < 1.0, "D %d: sub-quad %d covers %d of 16 (about %.1f)", D, j, cov, 16.0 * (j + 1) / D);
                CHECK((DofFeatherRef(j, D) == 0) == (j == D - 1) && DofFeatherRef(j, D) < 256u, "D %d: only the last sub-quad untested", D);
            }
        CHECK(DofFeatherLadder(4, 0) == 4 && DofFeatherLadder(4, 1) == 2 && DofFeatherLadder(1, 1) == 1 && DofFeatherLadder(8, 0) == 8 &&
              DofFeatherLadder(2, 1) == 2 && DofFeatherLadder(0, 0) == 1, "the ladder's half steps: at most 2 sub-quads a slice");
        CHECK(DofFeatherClamp(0) == 1 && DofFeatherClamp(-5) == 1 && DofFeatherClamp(9) == 8 && DofFeatherClamp(4) == 4, "DofFeather clamped to 1 .. 8");
    }
    for (s = 0; s < DOFS_N; ++s)
        for (f = 0; f < (int)(sizeof kFoc / sizeof kFoc[0]); ++f)
            for (v = 0; v < 4; ++v) {  // the full plan, far only (a close player / ladder 2), half steps (ladder 1), both (ladder 2)
                const float F = kFoc[f];
                DofPlanT pl;
                DofMakePlan(F, p22, p32, s, &pl);
                if (v & 1) DofPlanFarOnly(&pl, s);
                if (v & 2) DofPlanHalf(&pl, s);
                for (D = 1; D <= DOF_FEATHER_MAX; ++D) {
                    DofFeatherT ft;
                    int sub = DofFeatherPlan(&pl, F, p22, p32, D, &ft), cnt = 0, comp1 = 0, comp2 = 0;
                    for (sd = 0; sd < DOF_SIDES; ++sd)
                        for (i = 0; i < pl.side[sd].n; ++i) cnt += ft.s[sd][i].m;
                    CHECK(sub == cnt && ft.D == D, "the sub-quad count");
                    CHECK(DofFrameDrawsF(&pl, &ft, s, 1, &comp1) == DofFrameDraws(&pl, s, 1, &comp2) - pl.n + sub && comp1 == comp2,
                          "the draws: the slices replaced by their sub-quads, the composite the same");
                    for (sd = 0; sd < DOF_SIDES; ++sd) {
                        const DofSideT *a = &pl.side[sd];
                        const DofFeatherSl *fs = ft.s[sd];
                        const float o = sd == DOF_FAR ? 1.0f : -1.0f;
                        int bad = 0, badMono = 0, badOut = 0, badCentre = 0, badZone = 0;
                        float prevG = -1e9f, prevZ = sd == DOF_FAR ? 2.0f : -1.0f;
                        if (!a->n) continue;
                        if (D == 1) {  // v3.70.1 exactly
                            for (i = 0; i < a->n; ++i)
                                if (fs[i].m != 1 || fs[i].z[0] != a->s[i].z || fs[i].j[0] != 0 || DofFeatherRef(fs[i].j[0], 1) != 0u) ++bad;
                            CHECK(!bad && DofFrameDrawsF(&pl, &ft, s, 1, NULL) == DofFrameDraws(&pl, s, 1, NULL),
                                  "%s F %.0f v%d %s: D 1 = v3.70.1 (one quad a slice at its own z, untested; the same draws)", kDofStrName[s], F, v,
                                  kDofSideName[sd]);
                        }
                        for (i = 0; i < a->n; ++i) {
                            const float wdt = DofFeatherWidth(a, i);
                            double mean = 0.0;
                            for (k = 0; k < fs[i].m; ++k) {
                                const float g = o * fs[i].g[k];  // outwards positive
                                if (!(g > prevG)) ++badZone;  // in order outwards, across the slices too: no zone crosses a neighbour's
                                if (sd == DOF_FAR ? !(fs[i].z[k] < prevZ) : !(fs[i].z[k] > prevZ)) ++badZone;
                                if (D > 1 && !(fabsf(fs[i].g[k] - (float)a->s[i].g) < 0.5f * wdt)) ++badZone;  // within half the gap
                                if (k && fs[i].j[k] <= fs[i].j[k - 1]) ++badZone;
                                prevG = g, prevZ = fs[i].z[k];
                                mean += fs[i].g[k];
                            }
                            if (D > 1 && fs[i].m == D && fabs(mean / D - a->s[i].g) > 1e-4) ++badCentre;
                        }
                        CHECK(!badZone, "%s F %.0f v%d D %d %s: the sub-quads in order outwards, none reaching a neighbour's zone (%d)",
                              kDofStrName[s], F, v, D, kDofSideName[sd], badZone);
                        CHECK(!badCentre, "%s F %.0f v%d D %d %s: centred on the old slice (%d)", kDofStrName[s], F, v, D, kDofSideName[sd], badCentre);
                        {   // along the depth, outwards from the focus: each rank's code never falls; outside the zones, the old code
                            const float g0 = (float)a->s[0].g - o * 6.0f, g1 = (float)a->s[a->n - 1].g + o * 6.0f;
                            int prev[16], q;
                            for (r = 0; r < 16; ++r) prev[r] = 0;
                            for (q = 0; q <= 4000; ++q) {
                                const float g = g0 + (g1 - g0) * (float)q / 4000.0f;
                                const float zs = FzAt(DofGridWf(F, g, sd), p22, p32);
                                const int old = DofEmulateCode(a, sd, zs);
                                int inZone = 0, cnt16 = 0;
                                for (i = 0; i < a->n; ++i)
                                    if (fabsf(g - (float)a->s[i].g) <= 0.5f * DofFeatherWidth(a, i) + 0.01f) inZone = 1;
                                for (r = 0; r < 16; ++r) {
                                    const int c = DofEmulateFeather(a, fs, D, sd, zs, r);
                                    if (c < prev[r]) ++badMono;
                                    if ((D == 1 || !inZone) && c != old) ++badOut;
                                    cnt16 += c >= old;
                                    prev[r] = c;
                                }
                                (void)cnt16;
                            }
                        }
                        CHECK(!badMono, "%s F %.0f v%d D %d %s: every dither rank's code rises with the depth (%d)", kDofStrName[s], F, v, D,
                              kDofSideName[sd], badMono);
                        CHECK(!badOut, "%s F %.0f v%d D %d %s: outside the feather zones (and at D 1 everywhere) the old code (%d)",
                              kDofStrName[s], F, v, D, kDofSideName[sd], badOut);
                    }
                }
            }
    {   // the first far step of the tester's frame (Wall Boss room, F 2284, High): the code fades in over its zone
        DofPlanT pl;
        DofFeatherT ft;
        const float F = 2284.0f;
        const DofSideT *a = &pl.side[DOF_FAR];
        float g, wdt;
        int lastCov = -1, steps = 0, mono = 1;
        DofMakePlan(F, p22, p32, DOFS_HIGH, &pl);
        DofFeatherPlan(&pl, F, p22, p32, DOF_FEATHER_DEF, &ft);
        wdt = DofFeatherWidth(a, 0);
        for (g = (float)a->s[0].g - wdt; g <= (float)a->s[0].g + wdt; g += 0.01f) {
            const float zs = FzAt(DofGridWf(F, g, DOF_FAR), p22, p32);
            int cov = 0;
            for (r = 0; r < 16; ++r) cov += DofEmulateFeather(a, ft.s[DOF_FAR], DOF_FEATHER_DEF, DOF_FAR, zs, r) >= a->s[0].code;
            if (cov < lastCov) mono = 0;
            if (cov != lastCov) ++steps;
            lastCov = cov;
        }
        CHECK(mono && steps == DOF_FEATHER_DEF + 1 && lastCov == 16,
              "Wall Boss (F 2284, High): the first far step fades in over %d coverage steps (0 .. 16 of 16) across %.1f grid steps (%d)",
              DOF_FEATHER_DEF, wdt, steps);
        printf("  depth feather (Wall Boss F 2284, High, D %d): the first far step from %.0f to %.0f (v3.70.1: one line at %.0f)\n",
               DOF_FEATHER_DEF, DofGridWf(F, ft.s[DOF_FAR][0].g[0], DOF_FAR), DofGridWf(F, ft.s[DOF_FAR][0].g[ft.s[DOF_FAR][0].m - 1], DOF_FAR),
               a->s[0].w);
    }
    for (s = 0; s < DOFS_N; ++s)  // the draws per GPU ladder level (level 3: none), D 1 (v3.70.1) and the default
        for (f = 1; f <= 4; f += 3) {
            const float F = kFoc[f];
            int lv, n1[3], n4[3];
            for (lv = 0; lv < 3; ++lv) {
                DofPlanT pl;
                DofFeatherT ft;
                DofMakePlan(F, p22, p32, s, &pl);
                if (lv == 2) DofPlanFarOnly(&pl, s);
                if (lv >= 1) DofPlanHalf(&pl, s);
                DofFeatherPlan(&pl, F, p22, p32, 1, &ft);
                n1[lv] = DofFrameDrawsF(&pl, &ft, s, 1, NULL);
                DofFeatherPlan(&pl, F, p22, p32, DofFeatherLadder(DOF_FEATHER_DEF, lv >= 1), &ft);  // as dof.inc DofDrawFrame
                n4[lv] = DofFrameDrawsF(&pl, &ft, s, 1, NULL);
                if (lv >= 1) CHECK(n4[lv] < n4[lv - 1] && n4[lv] * 5 <= n1[0] * 6, "%s F %.0f: ladder level %d saves draws (%d < %d) and stays within 20 %% of "
                                   "v3.70.1's level 0 (%d)", kDofStrName[s], F, lv, n4[lv], n4[lv - 1], n1[0]);
                CHECK(n4[lv] >= n1[lv] && n4[lv] <= n1[lv] + (DOF_FEATHER_DEF - 1) * pl.n, "the feather adds at most D - 1 draws a slice");
            }
            printf("  GPU ladder draws %s F %.0f (v3.70.1 -> v3.71 D %d, levels 1-2 D %d): level 0 %d -> %d, level 1 %d -> %d, level 2 %d -> %d, "
                   "level 3 0\n", kDofStrName[s], F, DOF_FEATHER_DEF, DOF_FEATHER_LADDER, n1[0], n4[0], n1[1], n4[1], n1[2], n4[2]);
        }
}
// v3.71 DF371: In Play / In Cutscenes: the migration, the legacy keys kept in step, the gate per phase, the preview's row
static void TestRows(void)
{
    int m, s, p, c, g, ph, rd, rm, mode, str, ok;
    CHECK(DofParseRow("Off") == 0 && DofParseRow("low") == 1 && DofParseRow("MEDIUM") == 2 && DofParseRow("High") == 3 &&
          DofParseRow("Ultra") == 4 && DofParseRow("0") == 0 && DofParseRow("4") == 4, "the row words");
    CHECK(DofParseRow("") == -1 && DofParseRow(NULL) == -1 && DofParseRow("5") == -1 && DofParseRow("Always") == -1 &&
          DofParseRow("Cut-scenes") == -1 && DofParseRow("12") == -1, "not row values");
    for (m = 0; m < DOF_MODE_N; ++m)
        for (s = 0; s < DOFS_N; ++s) {
            DofRowsMigrate(m, s, &p, &c);
            CHECK(m == DOF_OFF ? p == 0 && c == 0 : m == DOF_CUT ? p == 0 && c == s + 1 : p == s + 1 && c == s + 1,
                  "migration: DepthOfField %s + %s -> In Play %s, In Cutscenes %s", kDofModeName[m], kDofStrName[s], kDofRowName[p], kDofRowName[c]);
            DofRowsLegacy(p, c, s, &mode, &str);
            CHECK(mode == m && str == s, "migration: the old keys read back unchanged (%s %s -> %s %s)", kDofModeName[m], kDofStrName[s],
                  kDofModeName[mode], kDofStrName[str]);
            ok = 1;  // the same frames drawn, at the same strength, as v3.70.1's setting
            for (g = 0; g < 2; ++g)
                for (ph = 0; ph < 4; ++ph)
                    for (rd = 0; rd < 2; ++rd)
                        for (rm = 0; rm < 2; ++rm) {
                            const int a = DofGate(m, g, ph, rd, rm), b = DofGateRows(p, c, g, ph, rd, rm);
                            if (a != b || (b == DOFG_ON && DofPhaseStr(p, c, ph) != s)) ok = 0;
                        }
            CHECK(ok, "migration: %s %s gates and draws as before", kDofModeName[m], kDofStrName[s]);
        }
    DofRowsMigrate(DOF_ALWAYS, -3, &p, &c);
    CHECK(p == DOFS_MEDIUM + 1 && c == DOFS_MEDIUM + 1, "migration: a bad strength reads as Medium");
    for (p = 0; p < DOF_ROW_N; ++p)  // the old keys kept in step
        for (c = 0; c < DOF_ROW_N; ++c)
            for (s = 0; s < DOFS_N; ++s) {
                DofRowsLegacy(p, c, s, &mode, &str);
                CHECK(mode == (p ? DOF_ALWAYS : c ? DOF_CUT : DOF_OFF) && str == (p ? p - 1 : c ? c - 1 : s),
                      "legacy: In Play %s, In Cutscenes %s -> %s %s", kDofRowName[p], kDofRowName[c], kDofModeName[mode], kDofStrName[str]);
                for (ph = 0; ph < 2; ++ph) {
                    const int want = ph == 1 ? c : p, gate = DofGateRows(p, c, 1, ph, 1, 0);
                    CHECK(gate == (!p && !c ? DOFG_OFF : want ? DOFG_ON : DOFG_GAMEPLAY), "gate: In Play %s, In Cutscenes %s, phase %d -> %d",
                          kDofRowName[p], kDofRowName[c], ph, gate);
                    CHECK(!want || DofPhaseStr(p, c, ph) == want - 1, "the strength of the phase's own row");
                    CHECK(DofPhaseStr(p, c, ph) >= 0 && DofPhaseStr(p, c, ph) < DOFS_N, "always a strength (the pause's copy)");
                }
                CHECK(DofGateRows(p, c, 1, 2, 1, 0) == (!p && !c ? DOFG_OFF : DOFG_PHASE), "paused");
                CHECK(DofGateRows(p, c, 1, 0, 1, 1) == (!p && !c ? DOFG_OFF : !p ? DOFG_GAMEPLAY : DOFG_FP), "Room 302's play");
                CHECK(DofGateRows(p, c, 1, 0, 0, 0) == (!p && !c ? DOFG_OFF : !p ? DOFG_GAMEPLAY : DOFG_VIEW), "a view of another place");
                CHECK(DofPrevRow(p, c, 1, 1, 0) == c && DofPrevRow(p, c, 1, 0, 0) == p && DofPrevRow(p, c, 0, 1, 0) == p &&
                      DofPrevRow(p, c, 0, -1, 1) == p && DofPrevRow(p, c, 1, 0, 1) == (p ? p : c),
                      "the preview: the row under the cursor on Effects > Depth of Field, else In Play (DofCutDemo: In Cutscenes when In Play is Off)");
            }
    CHECK(DofGateRows(5, 0, 1, 0, 1, 0) == DOFG_OFF && DofGateRows(0, -1, 1, 1, 1, 0) == DOFG_OFF && DofPrevRow(9, 2, 1, 1, 0) == 0,
          "out of range: Off");
    CHECK(!strcmp(kDofRowName[0], "Off") && !strcmp(kDofRowName[DOF_ROW_N - 1], kDofStrName[DOFS_N - 1]), "the row words are the strengths' + Off");
}

// v3.72 DH372: the pixels with no scene depth (DofHolesSharp) and the pause map's focus index (DofBandFocusIdx)
static void TestHoles(void)
{
    static const unsigned wall[DOF_PROBE_N + 1] = { 0, 0, 220, 147, 81, 0, 0, 0, 128 };   // the Wall Boss room (stage B room 7)
    static const unsigned sky[DOF_PROBE_N + 1] = { 0, 10, 120, 147, 81, 40, 30, 20, 128 };  // an outdoor one (real depth past 7000)
    static const unsigned sky7[DOF_PROBE_N + 1] = { 0, 10, 120, 147, 81, 40, 0, 1, 50 };    // v3.72.2: one stray sample past 14000 is an edge, not open air
    static const unsigned none[DOF_PROBE_N + 1] = { 0, 10, 300, 147, 81, 38, 0, 0, 0 };     // a closed room without holes
    int m, s, sd, k;
    CHECK(DOF_HOLE_W == kDofProbeW[DOF_PROBE_N - 1], "the hole quad sits at the probe's last slice");
    CHECK(DofHolesSharp(wall, 1, 1) && DofHolesWhy(wall, 1, 1) == DOFH_WALL, "the Wall Boss room: sharp (a closed room)");
    CHECK(!DofHolesSharp(sky, 1, 1) && DofHolesWhy(sky, 1, 1) == DOFH_SKY, "outdoors: blurred (open air)");
    CHECK(DofHolesWhy(sky7, 1, 1) == DOFH_WALL, "one stray sample past 14000: still a closed room (v3.72.2)");
    {   // v3.72.2 DH3722: the live entry probe that v3.72.1's rule called open air (2 of 576 samples in codes 6 / 7)
        static const unsigned live[DOF_PROBE_N + 1] = { 17, 31, 122, 145, 84, 2, 1, 1, 173 };
        static const unsigned sky2[DOF_PROBE_N + 1] = { 0, 10, 120, 147, 81, 40, 6, 6, 166 };  // 12 of 576 = 2 %: open air
        CHECK(DofHolesWhy(live, 1, 1) == DOFH_WALL, "the Wall Boss room with stray far samples: a closed room");
        CHECK(DofHolesWhy(sky2, 1, 1) == DOFH_SKY, "2 %% of the samples beyond 7000: open air");
    }
    CHECK(DofHolesSharp(none, 1, 1) && DofHolesWhy(none, 1, 1) == DOFH_NONE, "no holes: nothing to change");
    CHECK(DofHolesSharp(wall, 0, 1) && DofHolesSharp(sky, 0, 1) && DofHolesSharp(NULL, 0, 1) && DofHolesWhy(sky, 0, 1) == DOFH_UNPROBED,
          "unprobed (probe off / no read back / a bad read): sharp");
    for (m = 0; m < 2; ++m) {
        CHECK(!DofHolesSharp(m ? wall : sky, 1, 0) && !DofHolesSharp(wall, 0, 0), "mode 0: never sharp (v3.71)");
        CHECK(DofHolesSharp(m ? wall : sky, 1, 2) && DofHolesSharp(sky, 0, 2), "mode 2: always sharp");
    }
    CHECK(DofHolesMode(-3) == 0 && DofHolesMode(1) == 1 && DofHolesMode(9) == 2 && DOF_HOLES_DEF == 1, "the key's range, Auto by default");
    for (k = 0; k < DOFH_N; ++k) CHECK(kDofHolesWhy[k] && kDofHolesWhy[k][0], "a text per reason");
    // the pause's map: a pixel at the focus's index gets code 0 on both sides at every strength (sharp)
    k = DofBandFocusIdx();
    CHECK(k > 0 && DofBandAlpha(k) <= 255u, "the focus index fits (%d)", k);
    for (s = 0; s < DOFS_N; ++s)
        for (sd = 0; sd < DOF_SIDES; ++sd) {
            DofPlanT pl;
            DofPlanCodes(s, &pl);
            CHECK(DofBandEmulate(&pl.side[sd], sd, DofBandAlpha(k)) == 0, "strength %d side %d: the focus index is sharp", s, sd);
        }
}
// v3.72.1 DH3721: the holes of a closed room take the walls' depth (DofHoleWallW), live (DofHoleCode) and in the pause's map
// (DofBandHoleAlpha) alike
static void TestHoleWall(void)
{
    // the tester's v3.72.0 probe of the Wall Boss room (over the shoulder, focus 391): codes 0 109 109 255 40 0 0 0 63
    static const unsigned wb[DOF_PROBE_N + 1] = { 0, 109, 109, 255, 40, 0, 0, 0, 63 };
    static const unsigned stray[DOF_PROBE_N + 1] = { 0, 109, 109, 255, 40, 1, 0, 0, 63 };  // one stray sample in code 5
    static const unsigned near0[DOF_PROBE_N + 1] = { 500, 0, 0, 0, 0, 0, 0, 0, 20 };       // nothing real beyond 150
    static const unsigned only5[DOF_PROBE_N + 1] = { 0, 0, 0, 0, 0, 3, 0, 0, 20 };         // few samples, all in code 5
    static const float kFoc[] = { 250.0f, 391.0f, 800.0f, 1643.0f, 2139.0f, 4000.0f };
    const float p22 = P22(), p32 = P32(), mid4 = sqrtf(1800.0f * 3500.0f);
    int s, f, j, bad = 0, sharpIn = 0;
    // the game's depth runs backwards (z = P22 + P32 / w, P22 < 0: near 1, far towards 0; KB 147), so a pixel with no scene depth
    // is behind every slice at the low end and a far-side quad (ZFUNC GREATER: the quad's z > the stored z) reaches it: the hole
    // quad at DOF_HOLE_W passes exactly the holes and real depth beyond DOF_HOLE_W (v3.72.0's QA showed it changing them)
    CHECK(DofDepthAt(DOF_HOLE_W, p22, p32) < DofDepthAt(150.0f, p22, p32) && DofDepthAt(DOF_HOLE_W, p22, p32) > 0.0f &&
          DofDepthAt(DOF_HOLE_W, p22, p32) < 1.0f, "the hole quad's z is inside (0, 1) and below every nearer slice's (reversed depth)");
    CHECK(DofHolesWhy(wb, 1, 1) == DOFH_WALL, "the tester's probe: a closed room");
    CHECK(fabsf(DofHoleWallW(wb, 391.0f, 391.0f) - mid4) < 1.0f, "at the probe's focus: code 4's middle (%.0f)", DofHoleWallW(wb, 391.0f, 391.0f));
    CHECK(fabsf(DofHoleWallW(wb, 391.0f, 2139.0f) - (mid4 + 1748.0f)) < 1.0f, "the game's camera (focus 2139): moved out by 1748");
    CHECK(fabsf(DofHoleWallW(wb, 391.0f, 250.0f) - (mid4 - 141.0f)) < 1.0f, "her close to the camera (focus 250): moved in");
    CHECK(fabsf(DofHoleWallW(stray, 391.0f, 391.0f) - mid4) < 1.0f, "a stray sample under 2 %% does not move the walls");
    CHECK(fabsf(DofHoleWallW(only5, 0.0f, 391.0f) - sqrtf(3500.0f * 7000.0f)) < 1.0f, "few samples: the farthest one with any");
    CHECK(DofHoleWallW(near0, 391.0f, 391.0f) == 0.0f && DofHoleWallW(NULL, 391.0f, 391.0f) == 0.0f, "no estimate: 0 (sharp)");
    CHECK(DofHoleWallW(wb, 5000.0f, 100.0f) == 900.0f, "clamped below at half the band's near slice");
    CHECK(DofHoleWallW(wb, 1.0f, 1.0e6f) == 0.9f * DOF_HOLE_W, "clamped below the hole quad");
    CHECK(DofHoleCode(NULL, 2000.0f) == 0, "no side: 0");
    for (s = 0; s < DOFS_N; ++s)
        for (f = 0; f < (int)(sizeof kFoc / sizeof kFoc[0]); ++f) {
            DofPlanT pl;
            const float F = kFoc[f];
            const DofSideT *fs = &pl.side[DOF_FAR];
            if (!DofMakePlan(F, p22, p32, s, &pl)) continue;
            if (DofHoleCode(fs, 0.0f) != 0 || DofHoleCode(fs, 0.5f * F) != 0) ++bad;  // no estimate / a wall nearer than her: sharp
            if (DofBandHoleAlpha(F, 0.0f) != DofBandAlpha(DofBandFocusIdx()) || DofBandHoleAlpha(F, 0.5f * F) != DofBandAlpha(DofBandFocusIdx())) ++bad;
            for (j = 0; j < fs->n; ++j) {  // a wall half-way between two of the far side's slices (and past the last one)
                const float wl = j + 1 < fs->n ? sqrtf(fs->s[j].w * fs->s[j + 1].w) : fs->s[j].w * 1.5f;
                const int live = DofHoleCode(fs, wl), map = DofBandEmulate(fs, DOF_FAR, DofBandHoleAlpha(F, wl));
                if (live != fs->s[j].code || map != live) {
                    if (++bad < 6) printf("  F %.0f %s slice %d (w %.0f): wall %.0f live %d map %d (want %d)\n", F, kDofStrName[s], j,
                                          fs->s[j].w, wl, live, map, fs->s[j].code);
                }
            }
            if (DofHoleCode(fs, DofHoleWallW(wb, 391.0f, F)) == 0) ++sharpIn;
        }
    for (f = 0; f < (int)(sizeof kFoc / sizeof kFoc[0]); ++f) {  // (information) High: the Wall Boss walls' code per focus
        DofPlanT pl;
        if (!DofMakePlan(kFoc[f], p22, p32, DOFS_HIGH, &pl)) continue;
        printf("  Wall Boss holes (High, focus %.0f): walls at %.0f -> far code %d of %d slices\n", kFoc[f], DofHoleWallW(wb, 391.0f, kFoc[f]),
               DofHoleCode(&pl.side[DOF_FAR], DofHoleWallW(wb, 391.0f, kFoc[f])), pl.side[DOF_FAR].n);
    }
    CHECK(!bad, "live and map give a wall the far side's code of its depth (%d wrong)", bad);
    CHECK(sharpIn < DOFS_N * (int)(sizeof kFoc / sizeof kFoc[0]), "the Wall Boss walls are not sharp at every focus (%d sharp)", sharpIn);
}
// v3.72.2 DH3722: when the walls' depth fill runs (DofHoleFillWhy, DofHfFresh), the ini clamps and DofView's colours
static void TestHoleFill(void)
{
    static const unsigned wb[DOF_PROBE_N + 1] = { 0, 109, 109, 255, 40, 0, 0, 0, 63 };   // the Wall Boss room: a closed room
    static const unsigned sky[DOF_PROBE_N + 1] = { 0, 109, 109, 255, 40, 0, 29, 0, 63 }; // real depth beyond 7000 in over 2 % of the samples: open air
    static const unsigned none[DOF_PROBE_N + 1] = { 0, 109, 109, 255, 40, 0, 0, 0, 0 };  // no holes
    const int wWall = DofHolesWhy(wb, 1, 1), wSky = DofHolesWhy(sky, 1, 1), wNone = DofHolesWhy(none, 1, 1);
    int m, c, prevR = -1, prevB = 256, prevG = -1;
    CHECK(wWall == DOFH_WALL && wSky == DOFH_SKY && wNone == DOFH_NONE, "the holes' rules: %d %d %d", wWall, wSky, wNone);
    // the ini
    CHECK(DofHoleFillMode(-1) == 0 && DofHoleFillMode(0) == 0 && DofHoleFillMode(1) == 1 && DofHoleFillMode(2) == 2 &&
          DofHoleFillMode(9) == 2, "DofHoleFill clamps to 0 .. 2");
    CHECK(DofHoleFillRef(0) == 1 && DofHoleFillRef(-5) == 1 && DofHoleFillRef(1) == 1 && DofHoleFillRef(64) == 64 &&
          DofHoleFillRef(255) == 255 && DofHoleFillRef(300) == 255, "DofHoleFillRef clamps to 1 .. 255");
    CHECK(DofHoleFillMode(DOF_HF_DEF) == 1 && DofHoleFillRef(DOF_HF_REF_DEF) == 64, "the defaults: Auto, 64");
    CHECK(DofViewMode(-1) == 0 && DofViewMode(0) == 0 && DofViewMode(1) == 1 && DofViewMode(2) == 2 && DofViewMode(3) == 2,
          "DofView clamps to 0 .. 2");
    // the rule: Auto fills a closed room only, 2 every probed room with holes
    CHECK(DofHoleFillWhy(1, 1, 0, 1, wWall, wb[DOF_PROBE_N], 1, 1, 0) == DOFHF_FILL, "Auto: a closed room, fresh, drawn: filled");
    CHECK(DofHoleFillWhy(1, 1, 0, 1, wSky, sky[DOF_PROBE_N], 1, 1, 0) == DOFHF_RULE, "Auto: open air is not filled (the sky keeps no depth)");
    CHECK(DofHoleFillWhy(1, 1, 0, 1, wNone, 0, 1, 1, 0) == DOFHF_FILL, "Auto: a closed room with no hole in the entry view: filled (the walls can turn into view)");
    CHECK(DofHoleFillWhy(2, 1, 0, 1, wSky, sky[DOF_PROBE_N], 1, 1, 0) == DOFHF_FILL, "2: open air with holes is filled too");
    CHECK(DofHoleFillWhy(2, 1, 0, 1, wNone, 0, 1, 1, 0) == DOFHF_NOHOLES, "2: a room without holes is not");
    CHECK(DofHoleFillWhy(1, 1, 0, 1, DofHolesWhy(wb, 1, 0), wb[DOF_PROBE_N], 1, 1, 0) == DOFHF_RULE &&
          DofHoleFillWhy(1, 1, 0, 1, DofHolesWhy(wb, 1, 2), wb[DOF_PROBE_N], 1, 1, 0) == DOFHF_RULE,
          "Auto follows DofHoles' Auto rule: DofHoles 0 / 2 never give a closed room");
    for (m = 0; m <= 2; ++m) {  // never before the room's first probe; every gate refuses on its own
        CHECK(DofHoleFillWhy(m, 1, 0, 0, DOFH_UNPROBED, 0, 1, 1, 0) == (m ? DOFHF_UNPROBED : DOFHF_OFF), "mode %d: unprobed: no fill", m);
        CHECK(DofHoleFillWhy(m, 0, 0, 1, wWall, wb[DOF_PROBE_N], 1, 1, 0) == (m ? DOFHF_NOSITE : DOFHF_OFF), "mode %d: no site", m);
        CHECK(DofHoleFillWhy(m, 1, 1, 1, wWall, wb[DOF_PROBE_N], 1, 1, 0) == (m ? DOFHF_FAULT : DOFHF_OFF), "mode %d: faulted", m);
        CHECK(DofHoleFillWhy(m, 1, 0, 1, wWall, wb[DOF_PROBE_N], 0, 1, 0) == (m ? DOFHF_NODRAW : DOFHF_OFF), "mode %d: not drawn", m);
        CHECK(DofHoleFillWhy(m, 1, 0, 1, wWall, wb[DOF_PROBE_N], 1, 0, 0) == (m ? DOFHF_STALE : DOFHF_OFF), "mode %d: stale", m);
    }
    for (c = 0; c < DOFHF_N; ++c) CHECK(kDofHfWhy[c] && kDofHfWhy[c][0], "every reason has a text (%d)", c);
    // v3.77 DU377: the fill without a probe (the read back not trusted, a known closed room, DofHoleFillUnprobed)
    {
        static const unsigned long kRooms[] = { 0xB0007ul, 0xB0006ul, 0x70007ul, 0x20001ul, 0x5001Bul, 0ul, 0xFFFFFFFFul };
        static const int kWhy[] = { DOFH_OFF, DOFH_ON, DOFH_UNPROBED, DOFH_WALL, DOFH_SKY, DOFH_NONE };
        int site, flt, pr, w, hl, wd, fr, key, r, same = 1, probedSame = 1, n = 0;
        CHECK(DofHfKnownClosed(0xB0007ul) && !DofHfKnownClosed(0xB0006ul) && !DofHfKnownClosed(0x70007ul) && !DofHfKnownClosed(0x7000Bul) &&
              !DofHfKnownClosed(0ul) && !DofHfKnownClosed(0xFFFFFFFFul), "the known closed rooms: the Wall Boss room (stage B room 7) only");
        CHECK(DOF_HF_UNPROBED_DEF == 1, "DofHoleFillUnprobed: on by default");
        CHECK(DofHfUnprobedOk(1, 1, 0xB0007ul) && !DofHfUnprobedOk(0, 1, 0xB0007ul) && !DofHfUnprobedOk(1, 0, 0xB0007ul) &&
              !DofHfUnprobedOk(1, 1, 0xB0006ul), "unprobed OK only with the key, the read back untrusted and the known room");
        // a trusted read back (rbUntrusted 0): every input gives v3.76's answer, whatever the key and the room
        for (m = 0; m <= 2; ++m)
            for (site = 0; site <= 1; ++site)
                for (flt = 0; flt <= 1; ++flt)
                    for (pr = 0; pr <= 1; ++pr)
                        for (w = 0; w < (int)(sizeof kWhy / sizeof kWhy[0]); ++w)
                            for (hl = 0; hl <= 1; ++hl)
                                for (wd = 0; wd <= 1; ++wd)
                                    for (fr = 0; fr <= 1; ++fr)
                                        for (key = 0; key <= 1; ++key)
                                            for (r = 0; r < (int)(sizeof kRooms / sizeof kRooms[0]); ++r) {
                                                const unsigned h = hl ? 63u : 0u;
                                                const int old = DofHoleFillWhy(m, site, flt, pr, kWhy[w], h, wd, fr, 0);
                                                if (DofHoleFillWhy(m, site, flt, pr, kWhy[w], h, wd, fr, DofHfUnprobedOk(key, 0, kRooms[r])) != old)
                                                    same = 0;
                                                // a probed room: the new argument never matters (even untrusted, even the known room)
                                                if (pr && DofHoleFillWhy(m, site, flt, pr, kWhy[w], h, wd, fr, 1) != old) probedSame = 0;
                                                ++n;
                                            }
        CHECK(same, "a trusted read back: all %d cases as v3.76", n);
        CHECK(probedSame, "a probed room: unchanged by the unprobed rule");
        // the read back not trusted, the known room, the key on: filled without a probe (Auto and 2), the other gates unchanged
        for (m = 0; m <= 2; ++m) {
            const int ok = DofHfUnprobedOk(1, 1, 0xB0007ul);
            CHECK(DofHoleFillWhy(m, 1, 0, 0, DOFH_UNPROBED, 0, 1, 1, ok) == (m ? DOFHF_FILL : DOFHF_OFF), "untrusted, the Wall Boss room, mode %d: %s", m,
                  m ? "filled" : "off");
            CHECK(DofHoleFillWhy(m, 0, 0, 0, DOFH_UNPROBED, 0, 1, 1, ok) == (m ? DOFHF_NOSITE : DOFHF_OFF), "untrusted, mode %d: no site", m);
            CHECK(DofHoleFillWhy(m, 1, 1, 0, DOFH_UNPROBED, 0, 1, 1, ok) == (m ? DOFHF_FAULT : DOFHF_OFF), "untrusted, mode %d: faulted", m);
            CHECK(DofHoleFillWhy(m, 1, 0, 0, DOFH_UNPROBED, 0, 0, 1, ok) == (m ? DOFHF_NODRAW : DOFHF_OFF), "untrusted, mode %d: not drawn", m);
            CHECK(DofHoleFillWhy(m, 1, 0, 0, DOFH_UNPROBED, 0, 1, 0, ok) == (m ? DOFHF_STALE : DOFHF_OFF), "untrusted, mode %d: stale", m);
            // the read back not trusted, another room: no fill (as v3.76)
            CHECK(DofHoleFillWhy(m, 1, 0, 0, DOFH_UNPROBED, 0, 1, 1, DofHfUnprobedOk(1, 1, 0xB0006ul)) == (m ? DOFHF_UNPROBED : DOFHF_OFF),
                  "untrusted, another room, mode %d: no fill", m);
            CHECK(DofHoleFillWhy(m, 1, 0, 0, DOFH_UNPROBED, 0, 1, 1, DofHfUnprobedOk(1, 1, 0x20001ul)) == (m ? DOFHF_UNPROBED : DOFHF_OFF),
                  "untrusted, a closed room not on the list, mode %d: no fill", m);
            // the key off: v3.76's rule (no fill without a probe)
            CHECK(DofHoleFillWhy(m, 1, 0, 0, DOFH_UNPROBED, 0, 1, 1, DofHfUnprobedOk(0, 1, 0xB0007ul)) == (m ? DOFHF_UNPROBED : DOFHF_OFF),
                  "DofHoleFillUnprobed=0, mode %d: no fill", m);
        }
    }
    {   // v3.81 F1 (the One Truth room's hard line): willDraw includes the fog; the capture is wanted for the fog too; the guard
        int a, b, c;
        for (a = 0; a < 2; ++a)
            for (b = 0; b < 2; ++b)
                for (c = 0; c < 2; ++c) {
                    CHECK(DofHfWillDraw(a, b, c) == (a || b || c), "willDraw includes fog: dof %d cap %d fog %d", a, b, c);
                    CHECK(DofHfWantCap(1, 1, 0, 0, a, b, c) == (a || b || c), "the capture is wanted: dof %d cap %d fog %d", a, b, c);
                }
        CHECK(DofHoleFillWhy(1, 1, 0, 1, wWall, wb[DOF_PROBE_N], DofHfWillDraw(0, 0, 1), 1, 0) == DOFHF_FILL,
              "depth of field Off, the fog draws: the Wall Boss room is filled");
        CHECK(DofHoleFillWhy(1, 1, 0, 0, DOFH_UNPROBED, 0, DofHfWillDraw(0, 0, 1), 1, DofHfUnprobedOk(1, 1, 0xB0007ul)) == DOFHF_FILL,
              "the fog alone, untrusted read back, the Wall Boss room: filled unprobed");
        CHECK(DofHoleFillWhy(1, 1, 0, 1, wWall, wb[DOF_PROBE_N], DofHfWillDraw(0, 0, 0), 1, 0) == DOFHF_NODRAW, "neither draws: no fill");
        CHECK(!DofHfWantCap(0, 1, 0, 0, 1, 1, 1) && !DofHfWantCap(1, 0, 0, 0, 1, 1, 1) && !DofHfWantCap(1, 1, 1, 0, 1, 1, 1) &&
              !DofHfWantCap(1, 1, 0, 1, 0, 0, 1), "no site / DofHoleFill=0 / faulted / depth of field failed: no capture");
        CHECK(!DofFogHoleGuard(0, DOFHF_STALE, 0) && !DofFogHoleGuard(0, DOFHF_OFF, 0), "open air: no guard (the sky stays fogged)");
        CHECK(!DofFogHoleGuard(1, DOFHF_FILL, 3), "a closed room filled this frame: no guard (the walls have depth)");
        CHECK(DofFogHoleGuard(1, DOFHF_FILL, 0) && DofFogHoleGuard(1, DOFHF_STALE, 2) && DofFogHoleGuard(1, DOFHF_FAULT, 0) &&
              DofFogHoleGuard(1, DOFHF_OFF, 0) && DofFogHoleGuard(1, DOFHF_NOSITE, 0), "a closed room not filled: the holes stay unfogged");
    }
    // a capture is fresh only from this frame (sequence) and this room, with a list
    CHECK(DofHfFresh(5, 5, 0xB0007ul, 0xB0007ul, wb), "same sequence and room: fresh");
    CHECK(!DofHfFresh(4, 5, 0xB0007ul, 0xB0007ul, wb), "an older sequence (a picture without the room's draw, a reset): stale");
    CHECK(!DofHfFresh(5, 5, 0xB0006ul, 0xB0007ul, wb), "another room: stale");
    CHECK(!DofHfFresh(5, 5, 0xB0007ul, 0xB0007ul, NULL), "no list: stale");
    // the markers: in depth of field's four bits, distinct, M2 = M1 inverted (STENCILZFAIL INVERT under the write mask)
    CHECK(DOF_HF_M1 && DOF_HF_M2 && DOF_HF_M1 != DOF_HF_M2 && DOF_HF_M1 <= 15u && DOF_HF_M2 <= 15u &&
          (((~(DOF_HF_M1 << DOF_STENCIL_SHIFT)) & DOF_STENCIL_MASK) >> DOF_STENCIL_SHIFT) == DOF_HF_M2, "the fill's stencil markers");
    // DofView 1's colours: code 0 untinted; far blue -> red with the code, near green brighter with the code; all blended
    CHECK(DofViewColor(DOF_FAR, 0, 15) == 0 && DofViewColor(DOF_NEAR, 0, 15) == 0, "code 0: untinted");
    CHECK(DofViewColor(DOF_FAR, 15, 15) == 0xA0FF0000ul, "the strongest far code: red");
    CHECK(DofViewColor(DOF_FAR, 20, 15) == 0xA0FF0000ul, "a code over the side's last: red (clamped)");
    for (c = 1; c <= 15; ++c) {
        const unsigned long f = DofViewColor(DOF_FAR, c, 15), n = DofViewColor(DOF_NEAR, c, 15);
        const int r = (int)(f >> 16 & 255u), g = (int)(f >> 8 & 255u), b = (int)(f & 255u), gn = (int)(n >> 8 & 255u);
        CHECK((f & 0xFF000000ul) == DOF_VIEW_A && (n & 0xFF000000ul) == DOF_VIEW_A, "code %d: blended", c);
        CHECK(g == 0 && r + b == 255 && r > prevR && b < prevB, "far code %d: from blue to red (%d %d %d)", c, r, g, b);
        CHECK((n & 0xFF00FFul) == 0 && gn > prevG && gn >= 64, "near code %d: green, brighter (%d)", c, gn);
        prevR = r, prevB = b, prevG = gn;
    }
    CHECK(DofViewColor(DOF_FAR, 1, 15) != DOF_VIEW_HOLE && DofViewColor(DOF_FAR, 1, 15) != DOF_VIEW_FILLED &&
          DOF_VIEW_HOLE != DOF_VIEW_FILLED, "DofView 2's two colours stand apart");
}
// v3.74 FR374: the "Around Player" focus radius: presets and ini values, the weight by focus and its ease, the spheres'
// radii and codes, the stencil emulation of the sphere marking (SH4's backwards depth) against the distance rule, and the
// radius frame's one pass against today's two
static void TestRadius(void)
{
    const float p22 = P22(), p32 = P32();
    float ri, ro, prev, t;
    int s, i, k, bad;
    // presets: ordered, every inner radius covers her figure from her centre, every outer beyond the inner by the gap
    for (i = 0; i < DOFRP_N; ++i) {
        CHECK(kDofRadPreset[i][0] >= DOF_RAD_BODY * 0.5f + 10.0f && kDofRadPreset[i][1] >= kDofRadPreset[i][0] + DOF_RAD_GAP &&
              kDofRadPreset[i][1] <= DOF_RAD_MAX, "preset %s: %.0f / %.0f", kDofRadPresetName[i], kDofRadPreset[i][0], kDofRadPreset[i][1]);
        if (i) CHECK(kDofRadPreset[i][0] + kDofRadPreset[i][1] > kDofRadPreset[i - 1][0] + kDofRadPreset[i - 1][1] && kDofRadPreset[i][1] > kDofRadPreset[i - 1][1], "preset %s wider", kDofRadPresetName[i]);
        CHECK(kDofRadPreset[i][0] >= kDofRadPreset[DOFRP_NORMAL][0], "preset %s: its inner radius is not below Normal's", kDofRadPresetName[i]);  // v3.100.0 TWEAK
    }
    DofRadPick(0, 0, &ri, &ro);
    CHECK(ri == kDofRadPreset[DOFRP_NORMAL][0] && ro == kDofRadPreset[DOFRP_NORMAL][1], "0 / 0: the Normal preset (%.0f %.0f)", ri, ro);
    DofRadPick(-5, 0, &ri, &ro);
    CHECK(ri == kDofRadPreset[DOFRP_NORMAL][0] && ro == kDofRadPreset[DOFRP_NORMAL][1], "a negative value: the preset");
    DofRadPick(10, 20, &ri, &ro);
    CHECK(ri == DOF_RAD_MIN && ro == DOF_RAD_MIN + DOF_RAD_GAP, "too small: clamped (%.0f %.0f)", ri, ro);
    DofRadPick(9000, 100, &ri, &ro);
    CHECK(ri == DOF_RAD_MAX - DOF_RAD_GAP && ro == DOF_RAD_MAX, "too large: clamped (%.0f %.0f)", ri, ro);
    DofRadPick(980, 0, &ri, &ro);
    CHECK(ri == 980.0f && ro == 1030.0f, "inner alone near the preset's outer: the outer moves out by the gap (%.0f %.0f)", ri, ro);
    DofRadPick(250, 1200, &ri, &ro);
    CHECK(ri == 250.0f && ro == 1200.0f, "both given: used");
    // the weight: the depth rule below DOF_RAD_F0, the radius rule from DOF_RAD_F1, centred on the wide band's threshold
    CHECK(DOF_RAD_F0 < DOF_F_DEEP && DOF_RAD_F1 > DOF_F_DEEP && fabsf((DOF_RAD_F0 + DOF_RAD_F1) * 0.5f - DOF_F_DEEP) < 1.0f,
          "the cross-over is centred on DOF_F_DEEP");
    CHECK(DofRadWeight(300.0f) == 0.0f && DofRadWeight(DOF_RAD_F0) == 0.0f && DofRadWeight(DOF_RAD_F1) == 1.0f &&
          DofRadWeight(2400.0f) == 1.0f && DofRadWeight(sqrtf(-1.0f)) == 0.0f && DofRadWeight(0.0f) == 0.0f, "the weight's ends");
    CHECK(fabsf(DofRadWeight(DOF_F_DEEP) - 0.5f) < 1e-4f, "half at DOF_F_DEEP (%.4f)", DofRadWeight(DOF_F_DEEP));
    for (prev = -1.0f, bad = 0, t = 1000.0f; t <= 2000.0f; t += 5.0f) {
        const float v = DofRadWeight(t);
        if (v < prev || v < 0.0f || v > 1.0f) ++bad;
        prev = v;
    }
    CHECK(!bad, "the weight rises with the focus, within 0..1 (%d bad)", bad);
    // the ease: a camera cut that snaps the focus fades the rule in about a second, never past its target
    CHECK(DofRadEase(0.3f, 1.0f, 0.016f, 1) == 1.0f && DofRadEase(sqrtf(-1.0f), 0.7f, 0.016f, 0) == 0.7f &&
          DofRadEase(0.5f, 1.0f, -1.0f, 0) == 1.0f && DofRadEase(0.4f, 0.4f, 0.016f, 0) == 0.4f, "snap / NaN / no time / at target");
    CHECK(DofRadEase(0.5f, 0.5f, 0.0f, 0) == 0.5f && DofRadEase(0.5f, 2.0f, 0.0f, 0) == 0.5f && DofRadEase(0.5f, 2.0f, 0.0f, 1) == 1.0f,
          "no time passed: unchanged; the target clamped to 1");
    {
        float v = 0.0f, last = 0.0f;
        int f, up = 1, at = -1;
        for (f = 0; f < 240; ++f) {
            v = DofRadEase(v, 1.0f, 1.0f / 60.0f, 0);
            if (v < last || v > 1.0f) up = 0;
            if (v == 1.0f && at < 0) at = f;
            last = v;
        }
        CHECK(up && at > 6 && at < 120, "0 -> 1 at 60 fps: rising, never over, whole after %d frames (a fade, not a pop)", at);
        CHECK(DofRadEase(0.0f, 1.0f, 1.0f / 60.0f, 0) < 0.1f, "the first frame after a cut moves less than a tenth");
    }
    for (s = 0; s < DOFS_N; ++s) {
        const int n = DofRampN(s, DOF_FAR);
        DofRadT rt;
        DofRadPick(0, 0, &ri, &ro);
        // the near side's codes are all far codes too (the radius frame's one composite takes the far side's ops)
        CHECK(DofRampN(s, DOF_NEAR) <= n && n < DOF_SIDE_N, "%s: near codes %d <= far codes %d < 15", kDofStrName[s], DofRampN(s, DOF_NEAR), n);
        // the radii: inner at the first step, outer at the last, rising as the ramp
        CHECK(DofRadR(ri, ro, s, 1) == ri && DofRadR(ri, ro, s, n) == ro, "%s: inner / outer at the ends", kDofStrName[s]);
        for (k = 2; k <= n; ++k) CHECK(DofRadR(ri, ro, s, k) > DofRadR(ri, ro, s, k - 1), "%s: radius %d beyond %d", kDofStrName[s], k, k - 1);
        // the plan at t = 0: nothing; at t = 1: one sphere a code, outermost first
        CHECK(!DofRadPlan(0.0f, s, ri, ro, &rt) && rt.n == 0 && rt.top == 0 && rt.codes == 1u, "%s: t 0: nothing to mark", kDofStrName[s]);
        CHECK(DofRadPlan(1.0f, s, ri, ro, &rt) && rt.top == n && rt.n == n, "%s: t 1: top %d, %d spheres", kDofStrName[s], rt.top, rt.n);
        for (i = 0, bad = 0; i < rt.n; ++i) {
            if (rt.out[i] != n - i || rt.mask[i] != ((n - i) ^ (n - i - 1)) || (i && !(rt.r[i] < rt.r[i - 1]))) ++bad;
            if (!(rt.codes >> rt.out[i] & 1u) || DofCodeQ(s, DOF_FAR, rt.out[i]) != rt.out[i]) ++bad;
        }
        CHECK(!bad && rt.r[0] == ro && rt.r[rt.n - 1] == ri, "%s: t 1: codes n .. 1, masks, radii outer .. inner (%d bad)", kDofStrName[s], bad);
        for (t = 0.05f; t <= 1.001f; t += 0.05f) {
            int x;
            DofRadPlan(t, s, ri, ro, &rt);
            for (x = rt.top, i = 0; i < rt.n; ++i) x ^= rt.mask[i];
            CHECK(x == 0 && rt.top == DofRadCodeT(t, n), "%s: t %.2f: the masks telescope to the sharp code 0 (left %d)", kDofStrName[s], t, x);
        }
        // the stencil emulation against the distance rule: rays parallel to the view axis at lateral offsets b from her centre
        // (view depth wc), the scene at view depth w on the ray: distance sqrt(b^2 + (w - wc)^2); sphere r meets the ray at
        // wc -+ sqrt(r^2 - b^2) when b < r. Points within 1 unit of a radius are skipped (the boundary is either side).
        {
            static const float kT[] = { 0.3f, 0.6f, 1.0f }, kB[] = { 0.0f, 120.0f, 400.0f, 900.0f, 1600.0f };
            const float wc = 1700.0f;
            int ti, bi, n1 = 0, wrong = 0, usual = 0;
            for (ti = 0; ti < 3; ++ti) {
                DofRadPlan(kT[ti], s, ri, ro, &rt);
                for (bi = 0; bi < 5; ++bi) {
                    float fz[DOF_SIDE_N], bz[DOF_SIDE_N], w;
                    int hit[DOF_SIDE_N];
                    const float b = kB[bi];
                    for (i = 0; i < rt.n; ++i) {
                        const float hh = b < rt.r[i] ? sqrtf(rt.r[i] * rt.r[i] - b * b) : 0.0f;
                        hit[i] = b < rt.r[i];
                        fz[i] = DofDepthAt(wc - hh, p22, p32), bz[i] = DofDepthAt(wc + hh, p22, p32);
                    }
                    for (w = 150.0f; w < 6000.0f; w += 7.0f) {
                        const float d = sqrtf(b * b + (w - wc) * (w - wc)), z = DofDepthAt(w, p22, p32);
                        int near = 0, got, want;
                        for (k = 1; k <= n; ++k) if (fabsf(d - DofRadR(ri, ro, s, k)) < 1.0f) near = 1;
                        if (near) continue;
                        got = DofRadEmulate(&rt, z, fz, bz, hit), want = DofRadCodeAt(d, kT[ti], ri, ro, s);
                        ++n1;
                        if (got != want) ++wrong;
                        {   // the same marking with the usual 0-near test (LESS): the parity counts the surfaces on ONE side of
                            // the scene point, and a point inside has one on each side, so it is the same away from equality
                            int c = rt.top;
                            for (i = 0; i < rt.n; ++i)
                                if (hit[i] && (((fz[i] < z) + (bz[i] < z)) & 1)) c ^= rt.mask[i];
                            if (c != got) ++usual;
                        }
                    }
                }
            }
            CHECK(n1 > 1000 && !wrong, "%s: the sphere marking gives the distance rule's code (%d of %d points wrong)", kDofStrName[s], wrong, n1);
            CHECK(!usual, "%s: the sphere parity does not depend on the depth direction (%d differ)", kDofStrName[s], usual);
            {   // where the direction does matter: the slices (DofEmulateRaise: far ZFUNC GREATER = the scene farther than the slice)
                DofPlanT pl;
                if (DofMakePlan(1714.0f, p22, p32, s, &pl) && pl.side[DOF_FAR].n) {
                    const float zBeyond = DofDepthAt(pl.side[DOF_FAR].s[pl.side[DOF_FAR].n - 1].w * 1.5f, p22, p32);
                    CHECK(zBeyond < pl.side[DOF_FAR].s[0].z && DofEmulateRaise(&pl.side[DOF_FAR], DOF_FAR, zBeyond, 0) == pl.side[DOF_FAR].s[pl.side[DOF_FAR].n - 1].code &&
                          DofEmulateRaise(&pl.side[DOF_FAR], DOF_FAR, DofDepthAt(1714.0f, p22, p32), 0) == 0,
                          "%s: backwards depth: farther = smaller z; the far slices raise only what lies beyond them", kDofStrName[s]);
                }
            }
            // her own pixels: sharp at every weight (inside the inner sphere)
            DofRadPlan(1.0f, s, ri, ro, &rt);
            {
                float fz[DOF_SIDE_N], bz[DOF_SIDE_N];
                int hit[DOF_SIDE_N];
                for (i = 0; i < rt.n; ++i) hit[i] = 1, fz[i] = DofDepthAt(wc - rt.r[i], p22, p32), bz[i] = DofDepthAt(wc + rt.r[i], p22, p32);
                CHECK(DofRadEmulate(&rt, DofDepthAt(wc, p22, p32), fz, bz, hit) == 0 &&
                      DofRadEmulate(&rt, DofDepthAt(wc + DOF_RAD_BODY * 0.5f, p22, p32), fz, bz, hit) == 0, "%s: her centre and her edge sharp", kDofStrName[s]);
                CHECK(DofRadEmulate(&rt, 0.0f, fz, bz, hit) == rt.top, "%s: the far plane (behind every sphere): the outermost code", kDofStrName[s]);
            }
        }
        // the radius frame (one pass: radius, near slices raised, far slices raised) against today's two passes
        {
            DofPlanT pl;
            DofSideT all;
            static const float kF[] = { 1400.0f, 1714.0f, 2400.0f };
            int fi, j, diff = 0, notMax = 0, notIn = 0;
            for (fi = 0; fi < 3; ++fi) {
                if (!DofMakePlan(kF[fi], p22, p32, s, &pl)) continue;
                for (j = 0; j < 400; ++j) {
                    const float w = 60.0f * powf(1.012f, (float)j), z = DofDepthAt(w, p22, p32);
                    const int fc = DofEmulateCode(&pl.side[DOF_FAR], DOF_FAR, z), nc = DofEmulateCode(&pl.side[DOF_NEAR], DOF_NEAR, z);
                    const int one = DofEmulateRaise(&pl.side[DOF_FAR], DOF_FAR, z, DofEmulateRaise(&pl.side[DOF_NEAR], DOF_NEAR, z, 0));
                    if ((fc && nc) || one != (fc ? fc : nc)) ++diff;  // disjoint sides: the one pass at top 0 is today's
                    {
                        int rc;
                        for (rc = 0; rc <= n; ++rc) {  // any radius code under it: the result is the larger
                            const int r2 = DofEmulateRaise(&pl.side[DOF_FAR], DOF_FAR, z, DofEmulateRaise(&pl.side[DOF_NEAR], DOF_NEAR, z, rc));
                            if (r2 != (rc > one ? rc : one)) ++notMax;
                        }
                    }
                }
                DofRadPlan(1.0f, s, ri, ro, &rt);
                DofRadSide(&pl, &rt, &all);
                for (k = 1; k <= DOF_SIDE_N; ++k)
                    if ((all.codes >> k & 1u) && DofCodeQ(s, DOF_FAR, k) != k) ++notIn;
                CHECK(all.n == pl.side[DOF_FAR].n && (all.codes & pl.side[DOF_NEAR].codes) == pl.side[DOF_NEAR].codes &&
                      (all.codes & rt.codes) == rt.codes, "%s focus %.0f: the one composite has every code", kDofStrName[s], kF[fi]);
            }
            CHECK(!diff, "%s: the one pass without radius codes = today's two passes (%d differ)", kDofStrName[s], diff);
            CHECK(!notMax, "%s: the raised slices keep the larger of the radius code and the depth code (%d not)", kDofStrName[s], notMax);
            CHECK(!notIn, "%s: every code of the one composite is a far code (%d not)", kDofStrName[s], notIn);
        }
    }
}
static void TestRadiusRow(void)  // v3.100.0 FOCUS: the row's preset, the hidden keys over it, the way between two presets
{
    float ri, ro, a, b;
    int i;
    DofRadPickRow(DOFRP_NORMAL, 0, 0, &ri, &ro);
    CHECK(ri == 130.0f && ro == 420.0f, "Normal is v3.99.0's 130 / 420: %g / %g", ri, ro);
    DofRadPickRow(DOFRP_NARROW, 0, 0, &ri, &ro);
    CHECK(ri == 150.0f && ro == 300.0f, "Narrow: %g / %g", ri, ro);
    DofRadPickRow(DOFRP_WIDE, 0, 0, &ri, &ro);
    CHECK(ri == 250.0f && ro == 900.0f, "Wide: %g / %g", ri, ro);
    DofRadPickRow(DOFRP_WIDE, 250, 1200, &ri, &ro);
    CHECK(ri == 250.0f && ro == 1200.0f, "both keys win over the row: %g / %g", ri, ro);
    DofRadPickRow(DOFRP_WIDE, 250, 0, &ri, &ro);
    CHECK(ri == 250.0f && ro == 900.0f, "one key wins, the other comes from the row: %g / %g", ri, ro);
    DofRadPickRow(DOFRP_NARROW, -1, 900, &ri, &ro);
    CHECK(ri == 150.0f && ro == 900.0f, "a key of 0 or less is no key: %g / %g", ri, ro);
    DofRadPickRow(7, 0, 0, &ri, &ro);
    CHECK(ri == 130.0f && ro == 420.0f, "an unknown row value is Normal: %g / %g", ri, ro);
    CHECK(DofRadStep(130.0f, 130.0f, 0.016f, 0) == 130.0f, "a radius at its preset stays exactly there");
    CHECK(DofRadStep(130.0f, 200.0f, 0.016f, 1) == 200.0f, "snap");
    a = DofRadStep(130.0f, 200.0f, 0.016f, 0);
    CHECK(a > 130.0f && a < 140.0f, "no jump: one frame on the way: %g", a);
    for (i = 0, b = 420.0f; i < 300; ++i) b = DofRadStep(b, 300.0f, 0.016f, 0);
    CHECK(b == 300.0f, "it lands: %g", b);
}
int main(void)
{
    TestParse();
    TestTables();
    TestPlan();
    TestEase();     // v3.47 DF347
    TestCompose();  // v3.47 DF347
    TestBand();     // v3.47 DF347
    TestCost();     // v3.47 DF347
    TestStrength(); // v3.59 DF359
    TestFocus();
    TestGate();
    TestPick();
    TestClose();  // v3.52 FX352
    TestProbe();
    TestPreview();
    TestSizes();
    TestStencilGuard();
    TestRestorePlan();
    TestWhyNot();  // v3.44 DF344
    TestReadCheck();  // v3.61 DF361
    TestFpCut();      // v3.61 DF361
    TestFormats();    // v3.61 DF361
    TestDeep();       // v3.70.1 DF3701
    TestHalf();       // v3.70.1 DF3701
    TestFeather();    // v3.71 DF371
    TestRows();       // v3.71 DF371
    TestHoles();      // v3.72 DH372
    TestHoleWall();   // v3.72.1 DH3721
    TestHoleFill();   // v3.72.2 DH3722
    TestRadius();     // v3.74 FR374
    TestRadiusRow();  // v3.100.0 FOCUS
    g_dofDeep = 0;   // v3.70.1 DF3701: the plan, band and close tests again with DofDeepFocus=0 (v3.70's rule)
    TestPlan();
    TestBand();
    TestClose();
    TestRadius();     // v3.74 FR374: its own rule (the one-pass check runs on v3.70's band)
    g_dofDeep = 1;
    printf("dof_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
