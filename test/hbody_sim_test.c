// v3.62 HY362: native test of src\hbody_sim.h (Henry's first-person body in Room 302): the contract's struct layouts
// (SH4R_Room302Body 52 bytes, SH4PE_Room302Yield v2 36 bytes), the host decision, the rows' values and ini reading, the
// eye values, the pivot and eye clearance against a transcription of Playable Eileen v1.26's FpPivot / FpEyeClear (with
// Henry's tables), the strides, show / hide, the near-plane rule, the end plans, the tick plan over a whole visit (build,
// pose, release, destroy, bank changes: one end per body), and the head fold against v3.61's R3FoldHead.
// v3.63 HB363: + the push ring (HyPushAge) and the game's frame order over a walk at 30 .. 180 fps (TestPushRing).
// Build and run: test\build_hbody_test.cmd (x86 /O2, as build.cmd).
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../src/hbody_sim.h"
#include "../src/r302_sim.h"

static int g_n, g_fail;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static float Rnd(float a, float b) { return a + (b - a) * (float)rand() / (float)RAND_MAX; }

static void TestLayout(void)
{
    CHECK(sizeof(HyTable) == 52, "SH4R_Room302Body is %u bytes, not 52", (unsigned)sizeof(HyTable));
    CHECK(offsetof(HyTable, magic) == 0 && offsetof(HyTable, version) == 4 && offsetof(HyTable, size) == 8, "header offsets");
    CHECK(offsetof(HyTable, stageList) == 12 && offsetof(HyTable, afterUpdate) == 16 && offsetof(HyTable, destroy) == 20 &&
          offsetof(HyTable, buildMats) == 24 && offsetof(HyTable, camPush) == 28 && offsetof(HyTable, release) == 32,
          "callback offsets (HBODY_CONTRACT.md section 2)");
    CHECK(offsetof(HyTable, eyeY) == 36 && offsetof(HyTable, eyeSub) == 40 && offsetof(HyTable, bobMul) == 44 &&
          offsetof(HyTable, reserved) == 48, "value offsets");
    CHECK(HY_TABLE_MAGIC == 0x42483352u && !memcmp(&(unsigned){ HY_TABLE_MAGIC }, "R3HB", 4), "magic 'R3HB' in memory");
    CHECK(R3_HBODY == 4u && (R3_HBODY & R302F_ALL) == 0, "R3_HBODY = 4, apart from look / walk");
    CHECK(sizeof(HyPeYield2) == 36 && offsetof(HyPeYield2, henryBody) == 20 && offsetof(HyPeYield2, headHidden) == 24 &&
          offsetof(HyPeYield2, henryBank) == 28 && offsetof(HyPeYield2, bankSerial) == 32, "SH4PE_Room302Yield v2 layout");
    CHECK(offsetof(HyPeYield2, decided) == offsetof(R3PeYield, decided) && offsetof(HyPeYield2, yield) == offsetof(R3PeYield, yield) &&
          offsetof(HyPeYield2, peVersion) == offsetof(R3PeYield, peVersion) && sizeof(R3PeYield) == 20, "v2 keeps v1's first 20 bytes");
    CHECK(HY_STOCK_EYEY == -300.0f && HY_STOCK_EYESUB == 300.0f && HY_STOCK_BOBMUL == 3.0f, "stock values");
}

static void TestHost(void)
{
    HyHostIn in;
    memset(&in, 0, sizeof in);
    in.nativeOk = 1;
    CHECK(HyDecideHost(&in) == HY_HOST_NATIVE, "no PE: native");
    in.nativeOk = 0;
    CHECK(HyDecideHost(&in) == HY_HOST_NONE, "no PE, sites failed: none");
    in.peMapped = 1, in.nativeOk = 1;
    CHECK(HyDecideHost(&in) == HY_HOST_OLD_PE, "PE without the yield export (v1.24): old");
    in.yieldExp = 1, in.yieldVersion = 1;
    CHECK(HyDecideHost(&in) == HY_HOST_OLD_PE, "PE v1.25 (yield v1): old, never native while PE is loaded");
    in.yieldVersion = 2;
    CHECK(HyDecideHost(&in) == HY_HOST_WAIT, "v2 not decided at Init: wait");
    in.atTick = 1;
    CHECK(HyDecideHost(&in) == HY_HOST_PE_NO, "v2 never decided by the first tick: PE keeps it");
    in.decided = 1, in.yieldMask = 3, in.henryBody = 0;
    CHECK(HyDecideHost(&in) == HY_HOST_PE_NO, "v1.26 HandOver=0 / no bit 4: PE keeps it");
    in.yieldMask = 7, in.henryBody = 0;
    CHECK(HyDecideHost(&in) == HY_HOST_PE_NO, "bit 4 but henryBody 0: no");
    in.yieldMask = 3, in.henryBody = 1;
    CHECK(HyDecideHost(&in) == HY_HOST_PE_NO, "henryBody 1 but no bit 4: no");
    in.yieldMask = 7, in.henryBody = 1;
    CHECK(HyDecideHost(&in) == HY_HOST_PE, "v1.26 yields bit 4 + henryBody: PE hosts");
    in.atTick = 0;
    CHECK(HyDecideHost(&in) == HY_HOST_PE, "decided at Init already: PE hosts");
}

static void TestRows(void)
{
    int k, i, ex;
    for (k = 0; k < HYK_N; ++k) {
        CHECK(kHyDefault[k] >= 0 && kHyDefault[k] < kHyCount[k], "row %d default in range", k);
        for (i = 0; i < kHyCount[k]; ++i) {
            const int j = HyIndexOf(k, HyVal(k, i), &ex);
            CHECK(j == i && ex, "row %d value %d (%g) reads back as %d (exact %d)", k, i, (double)HyVal(k, i), j, ex);
        }
    }
    CHECK(HyVal(HYK_EYE, kHyDefault[HYK_EYE]) == 332.0f && HyVal(HYK_NEAR, kHyDefault[HYK_NEAR]) == 12.0f &&
          HyVal(HYK_BACK, kHyDefault[HYK_BACK]) == 0.0f && HyVal(HYK_DOWN, kHyDefault[HYK_DOWN]) == 0.0f &&
          kHyDefault[HYK_BODY] == 1 && kHyDefault[HYK_HEAD] == 1, "defaults On, On, 332, 0, 0, 12");
    CHECK(HyIndexOf(HYK_DOWN, -5.0f, &ex) == 1 && ex && HyIndexOf(HYK_DOWN, 5.0f, &ex) == 3 && ex, "-5 and 5 are two values");
    CHECK(HyIndexOf(HYK_EYE, 0.0f, &ex) == 0 && ex, "eye 0 = Game");
    CHECK(HyIndexOf(HYK_EYE, -3.0f, &ex) == 0 && !ex, "eye < 0 = Game, logged");
    CHECK(HyIndexOf(HYK_EYE, 330.0f, &ex) == 3 && !ex, "eye 330 -> 332 (nearest), logged");
    CHECK(HyIndexOf(HYK_EYE, 317.0f, &ex) == 1 && !ex, "a tie takes the lower (312 / 322)");
    CHECK(HyIndexOf(HYK_EYE, 1000.0f, &ex) == 5 && !ex, "eye 1000 -> 352");
    CHECK(HyIndexOf(HYK_NEAR, 0.0f, &ex) == 0 && ex, "near 0 = Game");
    CHECK(HyIndexOf(HYK_BODY, 0.0f, &ex) == 0 && ex && HyIndexOf(HYK_BODY, 1.0f, &ex) == 1 && ex, "switch 0 / 1");
    CHECK(HyIndexOf(HYK_BODY, 2.0f, &ex) == 1 && !ex, "switch 2 = On, logged");
    {
        const float nan = (float)strtod("nan", NULL);
        CHECK(HyIndexOf(HYK_EYE, nan, &ex) == kHyDefault[HYK_EYE] && !ex, "NaN = the default");
    }
    CHECK(HyVal(HYK_EYE, 99) == 332.0f && HyVal(99, 0) == 0.0f, "out-of-range index / row");
}

static void TestValues(void)
{
    float y, s, m;
    HyEyeValues(0, 332.0f, 0.0f, &y, &s, &m);
    CHECK(y == -300.0f && s == 300.0f && m == 3.0f, "row Off: the game's three");
    HyEyeValues(1, 0.0f, 0.0f, &y, &s, &m);
    CHECK(y == -300.0f && s == 300.0f && m == 3.0f, "Eye Height Game: the game's three");
    HyEyeValues(1, 332.0f, 0.0f, &y, &s, &m);
    CHECK(y == -332.0f && s == 332.0f && m == 3.0f, "332 on the floor at 0: -332 / 332 / 3");
    HyEyeValues(1, 332.0f, 40.0f, &y, &s, &m);
    CHECK(y == -292.0f && s == 292.0f, "floor 40 (lower, y down): -292");
    HyEyeValues(1, 312.0f, 500.0f, &y, &s, &m);
    CHECK(y == -312.0f && s == 312.0f, "a floor out of -400..400: absolute");
    HyEyeValues(1, 312.0f, (float)strtod("nan", NULL), &y, &s, &m);
    CHECK(y == -312.0f && s == 312.0f, "a NaN floor: absolute");
}

// ---- a transcription of Playable Eileen v1.26's FpEyeClear / FpPivot (SH4EileenWeapons.cpp 19375-19432) with Henry's tables
static float PeEyeClear(float h, float s, float c, float stump)
{
    const float *t = kHyClear;
    const float pitch = atan2f(s, c);
    float edge = pitch + 0.41888f - 1.5707963f;
    const float bt = edge > 0.0f ? tanf(edge) : 0.0f;
    const float lo = h - (4.0f + 12.0f * (s > 0.0f ? s : 0.0f)), hi = h + 2.0f + 10.0f * (c > 0.0f ? c : 0.0f);
    float u = (pitch - 0.2618f) / (0.9599f - 0.2618f), marg, need = -1e9f, st;
    int i;
    u = u < 0.0f ? 0.0f : (u > 1.0f ? 1.0f : u);
    marg = -10.0f + (2.0f - -10.0f) * u * u * (3.0f - 2.0f * u);
    for (i = 0; i < 56; ++i) {
        const float hb = 230.0f + ((float)i + 0.5f) * 2.0f;
        const float out = (lo > hb ? lo - hb : 0.0f) + (hb > hi ? hb - hi : 0.0f);
        const float n = t[i] + marg + (h > hb ? h - hb : 0.0f) * bt - 1.5f * out;
        if (n > need) need = n;
    }
    st = stump + 2.0f + (h > 300.9f ? h - 300.9f : 0.0f) * bt;
    return st > need ? st : need;
}
static void PePivot(const float *fwd, float back, float eyeHRow, float down, float stump, float *off)
{
    const float pa = back > 0.0f ? back : 0.0f;
    float h = (eyeHRow > 0.0f ? eyeHRow : 300.0f) - 317.1f;
    float pb, s, c, hx, hz, along, dn, eyeH, ahead, need, push;
    h = h < 0.0f ? 0.0f : (h > 25.0f ? 25.0f : h);
    pb = h + 4.5f;
    s = fwd[1];
    s = s > 0.9998f ? 0.9998f : (s < -0.9998f ? -0.9998f : s);
    c = sqrtf(fwd[0] * fwd[0] + fwd[2] * fwd[2]);
    if (c < 1e-4f) { off[0] = off[1] = off[2] = 0.0f; return; }
    hx = fwd[0] / c, hz = fwd[2] / c;
    along = pa * c + pb * s - pa;
    dn = pa * s - pb * c + pb;
    eyeH = (eyeHRow > 0.0f ? eyeHRow : 300.0f) - dn + down;
    ahead = back + -7.0f + along, need = PeEyeClear(eyeH, s, c, stump);
    push = need > ahead ? need - ahead : 0.0f;
    along += push;
    off[0] = hx * along, off[1] = dn, off[2] = hz * along;
}
static void TestPivot(void)
{
    int i, same = 0;
    float off[3], pe[3], push, prevAhead = -1e9f;
    for (i = 0; i < 4000; ++i) {
        const float yaw = Rnd(-3.14f, 3.14f), pitch = Rnd(-1.4f, 1.5f);
        const float f[3] = { sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch) };
        const float back = kHyBack[rand() % HY_BACK_N], eye = kHyEye[rand() % HY_EYE_N], down = kHyDown[rand() % HY_DOWN_N];
        const float st = HyStump(Rnd(-0.2f, 1.2f), Rnd(0.0f, 1.0f));
        HyPivot(f, back, eye, down, st, off, &push);
        PePivot(f, back, eye, down, st, pe);
        same += fabsf(off[0] - pe[0]) < 1e-3f && fabsf(off[1] - pe[1]) < 1e-3f && fabsf(off[2] - pe[2]) < 1e-3f;
    }
    CHECK(same == 4000, "HyPivot = Playable Eileen's FpPivot + FpEyeClear with Henry's tables (%d of 4000)", same);
    {   // straight ahead at 332 standing: the eye must clear his idle head (stump -2.9 + 2) and the bands at its height (none)
        const float f[3] = { 0.0f, 0.0f, 1.0f };
        CHECK(HyPivot(f, 0.0f, 332.0f, 0.0f, HyStump(0.0f, 0.0f), off, &push), "pivot read");
        CHECK(off[0] == 0.0f && fabsf(off[2] - (-0.9f - -7.0f)) < 1e-3f && fabsf(push - 6.1f) < 1e-3f,
              "pitch 0 standing: the eye moved 6.1 ahead (to -0.9, the idle stump + 2): off z %.2f push %.2f", off[2], push);
    }
    for (i = 0; i <= 85; i += 5) {  // looking down further never pulls the eye back toward his chest
        const float p = (float)i * 0.017453293f, f[3] = { 0.0f, sinf(p), cosf(p) };
        float ahead;
        HyPivot(f, 0.0f, 332.0f, 0.0f, HyStump(1.0f, 0.0f), off, &push);
        ahead = -7.0f + off[2];
        CHECK(ahead >= PeEyeClear(332.0f - off[1], sinf(p) > 0.9998f ? 0.9998f : sinf(p), cosf(p), HyStump(1.0f, 0.0f)) - 1e-3f,
              "pitch %d: the eye is ahead of his front profile", i);
        if (i >= 55) CHECK(ahead >= prevAhead - 0.5f, "pitch %d: no step back (%.1f after %.1f)", i, ahead, prevAhead);
        prevAhead = ahead;
    }
    {
        const float bad[3] = { 0.0f, 1.0f, 0.0f }, nanf3[3] = { (float)strtod("nan", NULL), 0.0f, 1.0f };
        CHECK(!HyPivot(bad, 0.0f, 332.0f, 0.0f, 0.0f, off, &push) && off[0] == 0.0f && off[1] == 0.0f && off[2] == 0.0f,
              "straight down (no facing): 0, no offset");
        CHECK(!HyPivot(nanf3, 0.0f, 332.0f, 0.0f, 0.0f, off, &push), "a NaN row: 0");
        CHECK(!HyPivot(NULL, 0.0f, 332.0f, 0.0f, 0.0f, off, NULL), "no row: 0");
    }
    CHECK(HyStump(0.0f, 1.0f) == HY_LEAN_IDLE + 3.0f, "standing: the idle stump");
    CHECK(HyStump(1.0f, 0.0f) == 7.4f + 3.0f && fabsf(HyStump(1.0f, 0.25f) - 19.9f) < 1e-4f && fabsf(HyStump(1.0f, 0.5f) - 29.4f) < 1e-4f &&
          HyStump(1.0f, 0.9f) == HyStump(1.0f, 0.5f) && HyStump(1.0f, -1.0f) == HyStump(1.0f, 0.0f), "the walk's stump follows w (clamped)");
    CHECK(fabsf(HyStump(0.5f, 0.0f) - (HY_LEAN_IDLE + 0.5f * (7.4f - HY_LEAN_IDLE) + 3.0f)) < 1e-4f && HyStump(2.0f, 0.0f) == HyStump(1.0f, 0.0f) &&
          HyStump((float)strtod("nan", NULL), 0.0f) == HyStump(0.0f, 0.0f), "between standing and walking: blended (clamped, NaN = standing)");
    {
        int i;
        float prev = -1e9f;
        for (i = 0; i <= 20; ++i) {
            const float v = HyStump((float)i / 20.0f, 0.0f);
            CHECK(v >= prev && v - (prev < -1e8f ? v : prev) <= 0.7f, "move %.2f: the stump moves on smoothly (%.2f)", (float)i / 20.0f, v);
            prev = v;
        }
    }
}

static void TestWalk(void)
{
    int i;
    for (i = 0; i <= 40; ++i) {
        const float w = (float)i / 40.0f, sp = HyStride(w) * HY_CAD_MAX;
        CHECK(fabsf(HyMixFor(sp) - w) < 1e-4f, "HyMixFor inverts HyStride at w %.3f (%.4f)", w, HyMixFor(sp));
    }
    CHECK(HyStride(0.0f) == 9.29f && HyStride(1.0f) == 18.96f && HyStride(-1.0f) == 9.29f && HyStride(2.0f) == 18.96f, "stride ends");
    CHECK(HyMixFor(1.0f) == 0.0f && HyMixFor(100.0f) == 1.0f && HyMixFor((float)strtod("nan", NULL)) == 0.0f, "mix ends");
    {   // Room 302's walk at Walk Speed 0.65: 10.5 x 0.65 = 6.8 per 30 Hz tick: the walk alone, 0.73 frames a tick
        const float sp = 10.5f * 0.65f;
        CHECK(HyMixFor(sp) == 0.0f && fabsf(HyCadence(sp, 0.0f) - sp / 9.29f) < 1e-5f, "Walk Speed 0.65: walk alone");
        CHECK(HyMixFor(10.5f * 1.2f) > 0.3f && HyMixFor(10.5f * 1.2f) < 0.5f, "Walk Speed 1.2: run mixed in under 0.5");
    }
    CHECK(HyCadence(0.0f, 0.0f) == 0.05f && HyCadence(1000.0f, 0.0f) == 3.0f, "cadence clamps");
    CHECK(HyRateK(30) == 1.0f && HyRateK(60) == 0.5f && fabsf(HyRateK(180) - 1.0f / 6.0f) < 1e-6f && HyRateK(0) == 1.0f, "rate scale");
    CHECK(HyDt(60) == 1.0f / 60.0f && HyDt(5) == 1.0f / 30.0f, "dt");
}

static void TestHide(void)
{
    HyHideIn in;
    memset(&in, 0, sizeof in);
    CHECK(HyHideWhy(&in) == HYH_SHOW, "all clear: shown");
    in.cutscene = 1, in.pstate = 200, in.scripted = 1;
    CHECK(HyHideWhy(&in) == HYH_CUTSCENE, "cut-scene first");
    in.cutscene = 0;
    CHECK(HyHideWhy(&in) == HYH_STATE, "state >= 100 next");
    in.pstate = 99;
    CHECK(HyHideWhy(&in) == HYH_SCRIPT, "scripted next");
    in.scripted = 0, in.peep = 1;
    CHECK(HyHideWhy(&in) == HYH_SCENECAM && HyHideWhyFar(&in, 96.0f) == HYH_SCENECAM, "v3.112.0: a look through a peephole, with every camera his own: hidden, hers too");
    in.peep = 0;
    CHECK(HyHideWhy(&in) == HYH_SHOW, "... and shown after it");
    in.rc[1] = 1.5f;
    CHECK(HyHideWhy(&in) == HYH_SCENECAM, "render camera 1.5 off: a scene camera");
    in.rc[1] = 0.9f;
    CHECK(HyHideWhy(&in) == HYH_SHOW, "0.9 off: the same camera");
    in.rc[0] = (float)strtod("nan", NULL);
    CHECK(HyHideWhy(&in) == HYH_SCENECAM, "a NaN render camera: hidden");
    in.rc[0] = 0.0f;
    in.dc[0] = 65.0f, in.rc[0] = 65.0f;
    CHECK(HyHideWhy(&in) == HYH_AWAY, "the eye 65 from him: away");
    in.dc[0] = in.rc[0] = 63.0f;
    CHECK(HyHideWhy(&in) == HYH_SHOW, "63: shown");
}

static void TestNear(void)
{
    HyNear n;
    float to = -1.0f;
    memset(&n, 0, sizeof n);
    CHECK(HyNearApply(&n, 50.0f, 12.0f, &to) && to == 12.0f && n.saved == 50.0f && n.ours, "apply: 50 saved, 12 set");
    to = -1.0f;
    CHECK(!HyNearApply(&n, 12.0f, 12.0f, &to) && to == -1.0f, "already ours: nothing");
    CHECK(HyNearApply(&n, 12.0f, 8.0f, &to) && to == 8.0f && n.saved == 50.0f, "the row changed live: 8, still 50 to restore");
    CHECK(HyNearRestore(&n, 8.0f, &to) && to == 50.0f && !n.ours, "restore: 50");
    CHECK(!HyNearRestore(&n, 50.0f, &to), "restore twice: nothing");
    HyNearApply(&n, 50.0f, 12.0f, &to);
    to = -1.0f;
    CHECK(!HyNearRestore(&n, 5.0f, &to) && to == -1.0f && !n.ours, "a scene set its own (5): kept");
    HyNearApply(&n, 5.0f, 12.0f, &to);
    CHECK(n.saved == 5.0f, "the scene's 5 is the next one restored");
}

static void TestEnds(void)
{
    int ev;
    for (ev = 0; ev < HYE_N; ++ev) {
        const unsigned all = HyEndPlan(ev, 1, 1, 1, 1);
        if (ev == HYE_RELEASE3 || ev == HYE_STAGE)  // v3.62 V362-002: not even the near plane
            CHECK(all == 0, "%s touches nothing of the game's", kHyEndName[ev]);
        else if (ev == HYE_FAULT)
            CHECK(all == HYF_NEAR, "%s: only the near plane back (if still ours)", kHyEndName[ev]);
        else
            CHECK(all == (HYF_TASK | HYF_CHAN | HYF_BODY | HYF_NEAR), "%s frees all that is ours", kHyEndName[ev]);
        CHECK((HyEndPlan(ev, 1, 1, 1, 0) & (HYF_CHAN | HYF_BODY)) == 0, "%s: its bank gone: channel and model left", kHyEndName[ev]);
        CHECK((HyEndPlan(ev, 0, 1, 1, 1) & HYF_TASK) == 0, "%s: a draw task the game freed is not freed again", kHyEndName[ev]);
        CHECK((HyEndPlan(ev, 1, 0, 0, 1) & (HYF_CHAN | HYF_BODY)) == 0, "%s: a channel / model not ours left", kHyEndName[ev]);
    }
}

// a whole Room 302 visit through the tick plan, with a fake world: each tick's action, the ends counted per body
typedef struct { int built, bodies, ends, endsOfBody; } Life;
static void LifeTick(Life *l, HyTickIn *in, int *lastEv)
{
    int ev, a;
    in->built = l->built;
    a = HyTickPlan(in, &ev);
    *lastEv = ev;
    if (a == HYA_END) {
        ++l->ends, ++l->endsOfBody, l->built = 0;
        CHECK(l->endsOfBody == 1, "one end per body (%d)", l->endsOfBody);
    } else if (a == HYA_BUILD) {
        l->built = 1, ++l->bodies, l->endsOfBody = 0;
    }
}
static void LifeEnd(Life *l)  // destroy / release from the host
{
    if (!l->built) return;
    l->built = 0, ++l->ends, ++l->endsOfBody;
    CHECK(l->endsOfBody == 1, "one end per body (%d)", l->endsOfBody);
}
static void TestTickPlan(void)
{
    HyTickIn in;
    Life l;
    int ev, t;
    memset(&l, 0, sizeof l);
    memset(&in, 0, sizeof in);
    in.stage1 = 1, in.rowOn = 1, in.hostActive = 1, in.bankSame = 1, in.live = 1;
    LifeTick(&l, &in, &ev);
    CHECK(l.built && l.bodies == 1, "the first tick builds");
    for (t = 0; t < 10; ++t) LifeTick(&l, &in, &ev);
    CHECK(l.built && l.bodies == 1 && l.ends == 0, "posed while all holds");
    LifeEnd(&l);  // release(1): an On switch in Room 302
    LifeEnd(&l);  // ... and the destroy later: no second end
    CHECK(l.ends == 1, "release then destroy: one end");
    in.hostActive = 0;  // PE On: it calls no afterUpdate (hostActive stands for that here): nothing built
    LifeTick(&l, &in, &ev);
    CHECK(!l.built && l.bodies == 1, "no build while not hosting");
    in.hostActive = 1;
    LifeTick(&l, &in, &ev);
    CHECK(l.built && l.bodies == 2, "back Off: built again");
    in.bankSame = 0;
    LifeTick(&l, &in, &ev);
    CHECK(!l.built && ev == HYE_BANK, "the bank changed: ended (bank)");
    LifeTick(&l, &in, &ev);
    CHECK(l.built && l.bodies == 3, "... and built from the new bank on the next tick");
    in.bankSame = 1, in.live = 0;
    LifeTick(&l, &in, &ev);
    CHECK(!l.built && ev == HYE_LOST, "a lost part: ended (lost)");
    in.live = 1, in.rowOn = 0;
    LifeTick(&l, &in, &ev);
    LifeTick(&l, &in, &ev);
    CHECK(!l.built && l.bodies == 3 && ev == -1, "row Off: no build");
    in.rowOn = 1;
    LifeTick(&l, &in, &ev);
    in.rowOn = 0;
    LifeTick(&l, &in, &ev);
    CHECK(!l.built && l.bodies == 4 && ev == HYE_ROW_OFF, "row On builds, row Off ends it (row off)");
    in.rowOn = 1, in.fault = 1;
    LifeTick(&l, &in, &ev);
    CHECK(!l.built, "a fault: no build");
    in.fault = 0, in.stage1 = 0;
    LifeTick(&l, &in, &ev);
    CHECK(!l.built, "not Room 302: nothing");
    in.stage1 = 1, in.built = 1, in.fault = 1;
    CHECK(HyTickPlan(&in, &ev) == HYA_END && ev == HYE_FAULT, "a fault ends a built body first");
}

// ---------------------------------------------------------------- v3.88 J: the opening nightmare (the player is Joseph)
// The game's side, as numbers read from the exe (0x62FDF0 .. 0x62FEE0, RoomSetVariant 0x4F6FE0): the version of a room of
// stage 1 is the first row whose story flag is set, else the closing row (flag 0).
typedef struct { int id, flag; } JoRow;
static const JoRow kJoRows[7][10] = {
    { { 24, 0x8 }, { 8, 0x7 }, { 24, 0x6 }, { 29, 0x62C }, { 22, 0x622 }, { 20, 0x46A }, { 15, 0x2CE }, { 8, 0x5EF }, { 1, 0x5E0 }, { 26, 0 } },
    { { 2, 0x7 }, { 16, 0x46A }, { 9, 0x2CE }, { 2, 0x5E0 }, { 30, 0 } },
    { { 27, 0x46A }, { 25, 0x38F }, { 23, 0x2CE }, { 21, 0x20A }, { 17, 0x13B }, { 10, 0x5E9 }, { 3, 0 } },
    { { 11, 0x497 }, { 4, 0x44D }, { 18, 0 } },
    { { 12, 0x476 }, { 5, 0 } },
    { { 19, 0x46A }, { 13, 0x2CE }, { 6, 0 } },
    { { 14, 0x46A }, { 7, 0 } } };
typedef struct { unsigned char flags[0x140]; int stage, room, variant; Life life; } JoGame;
static int JoFlag(const JoGame *g, int f) { return g->flags[f / 8] >> (f & 7) & 1; }
static void JoSet(JoGame *g, int f) { g->flags[f / 8] |= (unsigned char)(1 << (f & 7)); }
static void JoLoadRoom(JoGame *g, int stage, int room)  // the player task destroyed, the files read, the version chosen
{
    int i = 0;
    LifeEnd(&g->life);
    g->stage = stage, g->room = room, g->variant = room;
    if (stage == 1) {
        while (kJoRows[room - 1][i].flag && !JoFlag(g, kJoRows[room - 1][i].flag)) ++i;
        g->variant = kJoRows[room - 1][i].id;
    } else if (stage == 10 && room == 1 && !JoFlag(g, 0x709)) {
        g->variant = 12;
    }
}
static int JoBody(JoGame *g)  // ten Room 302 ticks: a body stands at the end (and none was built and thrown away on the way)
{
    HyTickIn in;
    const int bodies = g->life.bodies;
    int t, ev;
    memset(&in, 0, sizeof in);
    in.stage1 = g->stage == 1, in.rowOn = in.hostActive = in.bankSame = in.live = 1;
    for (t = 0; t < 10; ++t) {
        in.joseph = HyJoseph(g->stage, g->variant, g->flags);
        LifeTick(&g->life, &in, &ev);
        if (ev >= 0) return -1;
    }
    return g->life.bodies - bodies > 1 ? -1 : g->life.built;
}
static void JoNewGame(JoGame *g)  // SessionResetAll: every story flag cleared (also a new game from clear data), stage 1 room 2
{
    memset(g->flags, 0, sizeof g->flags);
    JoLoadRoom(g, 1, 2);
}
static void JoWakeUp(JoGame *g)  // the end of the nightmare, from the living room to Henry's bed
{
    CHECK(g->room == 1 && JoBody(g) == 0, "the nightmare's living room: no body");
    JoSet(g, 0x5E0);  // the cut-scene has played; the living room still stands until the film ends
    CHECK(JoBody(g) == 0, "flag 5E0 comes before the film: still no body (no pop in the living room)");
    JoSet(g, 0x5E1);
    CHECK(JoBody(g) == 0, "the film seen: still no body");
    JoLoadRoom(g, 1, 2);
    CHECK(g->variant == 2 && JoBody(g) == 1, "Henry's bedroom (version %d): his body, before he has woken up", g->variant);
    JoSet(g, 0x5E2);
    CHECK(JoBody(g) == 1, "... and after it");
}
static void TestJoseph(void)
{
    static const int kStory[] = { 0x5E9, 0x5EC, 0x5EE, 0x13B, 0x5EF, 0x20A, 0x2BD, 0x2CE, 0x38F, 0x44D, 0x46A, 0x51F, 0x622, 0x62C, 0x476, 0x497, 0x6, 0x7, 0x8 };
    static const int kOdd[] = { 0, -1, 31, 99, 0x7FFFFFFF, (int)0x80000000, (int)0xCDCDCDCD };
    unsigned char none[0x140], later[0x140];
    static JoGame g, night, day;
    int i, r;
    memset(none, 0, sizeof none);
    for (i = -2; i < 40; ++i)
        CHECK(HyJoseph(1, i, none) == (i == 26 || i == 30), "version %d of Room 302", i);
    for (i = 0; i < (int)(sizeof kOdd / sizeof kOdd[0]); ++i) CHECK(!HyJoseph(1, kOdd[i], none), "an unknown version (%d) is Henry's", kOdd[i]);
    for (i = 0; i <= 12; ++i)
        if (i != 1) CHECK(!HyJoseph(i, 26, none) && !HyJoseph(i, 30, none), "stage %d is never the nightmare", i);
    CHECK(!HyJoseph(1, 26, NULL) && !HyJoseph(1, 30, NULL), "no flags to read: Henry's");
    for (i = 0; i < WAKE_FLAG_N; ++i) {
        memset(later, 0, sizeof later);
        later[kWakeFlag[i] / 8] |= (unsigned char)(1 << (kWakeFlag[i] & 7));
        CHECK(!HyJoseph(1, 26, later) && !HyJoseph(1, 30, later), "flag %X of a later time: Henry's, whatever the room is", kWakeFlag[i]);
    }
    memset(later, 0, sizeof later);
    later[0x5DD / 8] |= 1 << (0x5DD & 7), later[0x5DE / 8] |= 1 << (0x5DE & 7), later[0x5DF / 8] |= 1 << (0x5DF & 7);
    CHECK(HyJoseph(1, 30, later) && HyJoseph(1, 26, later), "the nightmare's own flags (5DD first scene, 5DE scream, 5DF stain) keep it");
    // a whole game
    JoNewGame(&g);
    CHECK(g.variant == 30 && JoBody(&g) == 0, "a new game: the bedroom of the nightmare (version %d), no body from the first tick", g.variant);
    JoSet(&g, 0x5DD), JoSet(&g, 0x5DE);
    JoLoadRoom(&g, 1, 1);
    CHECK(g.variant == 26, "the living room of the nightmare is version %d", g.variant);
    night = g;
    CHECK(g.life.bodies == 0, "no body was built in the nightmare");
    JoWakeUp(&g);
    day = g;
    for (i = 0; i < (int)(sizeof kStory / sizeof kStory[0]); ++i) {
        JoSet(&g, kStory[i]);
        JoLoadRoom(&g, 2 + i % 6, 3);
        for (r = 1; r <= 7; ++r) {
            JoLoadRoom(&g, 1, r);
            CHECK(JoBody(&g) == 1, "after flag %X, room %d (version %d): Henry's body", kStory[i], r, g.variant);
        }
    }
    // loads: the flags of the save, then its room
    memcpy(g.flags, night.flags, sizeof g.flags);
    JoLoadRoom(&g, 1, 1);
    CHECK(JoBody(&g) == 0, "a save of the nightmare loaded from the last act: no body");
    memcpy(g.flags, day.flags, sizeof g.flags);
    JoLoadRoom(&g, 1, 2);
    CHECK(JoBody(&g) == 1, "a save of Henry's loaded from inside the nightmare: his body");
    memcpy(g.flags, night.flags, sizeof g.flags);
    JoLoadRoom(&g, 1, 1);
    JoWakeUp(&g);  // the nightmare played on from the loaded save
    JoNewGame(&g);
    CHECK(JoBody(&g) == 0, "a new game after it (also New Game Plus): no body in the nightmare");
    // a cheat's journey out of the nightmare that leaves 5E0 clear: the first world done, back in Room 302
    JoSet(&g, 0x13B);
    JoLoadRoom(&g, 1, 1);
    CHECK(g.variant == 26 && JoBody(&g) == 1, "5E0 never set but a world done: Henry's body (the safe side)");
    {   // the row and the events: a mark that begins under a built body ends it by its own name, a fault and the row first
        HyTickIn in;
        int ev;
        memset(&in, 0, sizeof in);
        in.stage1 = in.built = in.rowOn = in.hostActive = in.bankSame = in.live = in.joseph = 1;
        CHECK(HyTickPlan(&in, &ev) == HYA_END && ev == HYE_JOSEPH, "a body standing when the nightmare begins is ended");
        in.rowOn = 0;
        CHECK(HyTickPlan(&in, &ev) == HYA_END && ev == HYE_ROW_OFF, "the row Off is said first");
        in.built = 0;
        CHECK(HyTickPlan(&in, &ev) == HYA_NONE, "row Off in the nightmare: nothing");
    }
}
// v3.88 J: src\hbody.inc uses the mark at each place that shows something of the body
static const char *JoFind(const char *from, const char *what, const char *before)
{
    const char *p = from ? strstr(from, what) : NULL, *e = from && before ? strstr(from, before) : NULL;
    return p && (!before || (e && p < e)) ? p : NULL;
}
static void TestJosephWiring(void)
{
    static char src[262144];
    FILE *f = NULL;
    const char *p;
    size_t n;
    if (fopen_s(&f, "..\\src\\hbody.inc", "rb") || !f) {
        CHECK(0, "src\\hbody.inc not found");
        return;
    }
    n = fread(src, 1, sizeof src - 1, f);
    fclose(f);
    src[n] = 0;
    p = JoFind(src, "static void HyCoreAfterUpdate(void)  //", NULL);
    CHECK(p != NULL, "the Room 302 tick found");
    CHECK(JoFind(p, "HyJosephLook(1)", "HyTickPlan(&in"), "the tick reads the mark before its plan");
    CHECK(JoFind(p, "in.joseph = g_hyJoseph", "HyTickPlan(&in"), "... and gives it to the plan");
    p = JoFind(src, "static void HyValuesNow(void)", NULL);
    CHECK(JoFind(p, "!g_hyJoseph", "\n}"), "the eye height and the bob are the game's in the nightmare");
    p = JoFind(src, "static void HyCoreStageList(int stage)  //", NULL);
    CHECK(p && !JoFind(p, "g_hyJoseph", "\n}") && !JoFind(p, "HyJoseph(", "\n}"), "henry01 is still read with the nightmare's stage list (Henry wakes up in it)");
    CHECK(JoFind(src, "gGame.roomVariant", NULL) && JoFind(src, "0xFD5AB0", NULL) && JoFind(src, "0x13D80A0", NULL), "the addresses of the mark");
}

static void TestFold(void)
{
    static float m[128 * 16], r[128 * 16], ref[128 * 16];
    float saved[HY_FOLD_N][16];
    unsigned n;
    int i, sh, k;
    const unsigned sizes[4] = { 30, 36, 12, 128 };
    for (k = 0; k < 4; ++k) {
        n = sizes[k];
        for (i = 0; i < (int)(128 * 16); ++i) m[i] = Rnd(-300.0f, 300.0f);
        memcpy(r, m, sizeof m);
        CHECK(HyFoldDraw(r, n, 0.0f, 0.0f, 1, saved, &sh) == (n == 30 ? 2 : n == 12 ? 1 : 6) && !sh, "%u bones: folds", n);
        CHECK(R3FoldHead(m, ref, n) > 0 && !memcmp(r, ref, n * 64), "%u bones: the same fold as v3.61's R3FoldHead (PE's)", n);
        CHECK(!memcmp(r + n * 16, m + n * 16, (128 - n) * 64), "%u bones: nothing written past the last bone", n);
        HyUnfold(r, n, saved);
        CHECK(!memcmp(r, m, sizeof m), "%u bones: the post-draw puts every bone back", n);
    }
    n = 30;
    memcpy(r, m, sizeof m);
    CHECK(HyFoldDraw(r, n, 3.0f, -4.0f, 0, saved, &sh) == 0 && sh, "shift alone (Hide Head Off)");
    for (i = 0; i < (int)n; ++i)
        CHECK(r[i * 16 + 12] == m[i * 16 + 12] + 3.0f && r[i * 16 + 14] == m[i * 16 + 14] - 4.0f && r[i * 16 + 13] == m[i * 16 + 13],
              "bone %d shifted by (3, 0, -4)", i);
    memcpy(r, m, sizeof m);
    CHECK(HyFoldDraw(r, n, 40.0f, 0.0f, 0, saved, &sh) == 0 && !sh && !memcmp(r, m, sizeof m), "a shift of 40 or more: none");
    memcpy(r, m, sizeof m);
    HyFoldDraw(r, n, 1.0f, 1.0f, 1, saved, &sh);
    CHECK(r[11 * 16 + 12] == m[11 * 16 + 12] + 1.0f && r[23 * 16 + 12] == r[11 * 16 + 12], "the fold point is the shifted head joint");
    memcpy(r, m, sizeof m);
    r[11 * 16 + 13] = (float)strtod("nan", NULL);
    CHECK(HyFoldDraw(r, n, 0.0f, 0.0f, 1, saved, &sh) == 0, "a NaN head joint: no fold");
    CHECK(HyFoldDraw(r, 11, 0.0f, 0.0f, 1, saved, &sh) == 0 && HyFoldDraw(r, 129, 0.0f, 0.0f, 1, saved, &sh) == 0 &&
          HyFoldDraw(NULL, 30, 0.0f, 0.0f, 1, saved, &sh) == 0, "bad counts / no matrices: nothing");
    {
        const float cam[16] = { 0.0f, 0.0f, -1.0f };  // right = (0, 0, -1): yaw +90 degrees
        const float zero[16] = { 0 };
        CHECK(fabsf(HyYaw(cam, 0.0f) - 1.5707963f) < 1e-5f && HyYaw(zero, 0.7f) == 0.7f, "the yaw from the drawn camera, fallback");
    }
}

// v3.63 HB363: the push ring, and the frame order of the game (0x4EF7C0 copies the push to the drawn camera, then the
// camera task (group 4) pushes this frame's, then the player task (group 8) runs afterUpdate's show / hide and near plane)
// over a walk at 30, 60, 120 and 180 fps: v3.62's newest-only test hides him on nearly every walking frame and moves the
// near plane each time; the ring never does.
typedef struct { int hidden, toggles, nearSets; } HyWalkSim;
static HyWalkSim HySimWalk(int fps, float speed30, int ring)
{
    HyWalkSim s = { 0, 0, 0 };
    HyPushRing r;
    HyNear nr;
    float pending[3] = { 100.0f, -332.0f, 50.0f }, drawn[3], eye[3], cur = 50.0f, to;
    int f, was = 0;
    const float rk = 30.0f / (float)fps;
    memset(&r, 0, sizeof r);
    memset(&nr, 0, sizeof nr);
    HyPushAdd(&r, pending);
    for (f = 0; f < fps * 4; ++f) {  // 4 s
        const float t = (float)f / (float)fps;
        int hide, age;
        memcpy(drawn, pending, sizeof drawn);                          // 0x4EF7C0: the drawn camera of this frame
        eye[0] = 100.0f + speed30 * (float)f * rk;                     // group 4: his eye moved on (the walk) ...
        eye[1] = -332.0f + 1.5f * sinf(6.2831853f * 1.8f * t);        // ... with the bob
        eye[2] = 50.0f + 0.3f * (float)f * rk;
        HyPushAdd(&r, eye);
        memcpy(pending, eye, sizeof pending);
        if (ring) age = HyPushAge(&r, drawn, 1.0f);                   // group 8: afterUpdate
        else age = fabsf(drawn[0] - eye[0]) <= 1.0f && fabsf(drawn[1] - eye[1]) <= 1.0f && fabsf(drawn[2] - eye[2]) <= 1.0f ? 0 : -1;
        hide = age < 0;
        s.hidden += hide;
        s.toggles += hide != was;
        was = hide;
        if (!hide ? HyNearApply(&nr, cur, 12.0f, &to) : HyNearRestore(&nr, cur, &to)) cur = to, ++s.nearSets;
    }
    return s;
}
static void TestPushRing(void)
{
    HyPushRing r;
    float e[3];
    int i, k;
    static const int kFps[4] = { 30, 60, 120, 180 };
    memset(&r, 0, sizeof r);
    e[0] = e[1] = e[2] = 0.0f;
    CHECK(HyPushAge(&r, e, 1.0f) == -1, "an empty ring matches nothing");
    for (i = 0; i < 10; ++i) {
        e[0] = (float)i * 10.0f, e[1] = -300.0f, e[2] = (float)i;
        HyPushAdd(&r, e);
    }
    for (k = 0; k < HY_PUSH_N; ++k) {
        e[0] = (float)(9 - k) * 10.0f, e[1] = -300.0f, e[2] = (float)(9 - k);
        CHECK(HyPushAge(&r, e, 1.0f) == k, "the push %d back is found as %d", k, k);
    }
    e[0] = 50.0f, e[1] = -300.0f, e[2] = 5.0f;
    CHECK(HyPushAge(&r, e, 1.0f) == -1, "a push older than the ring is not ours any more");
    e[0] = 90.9f, e[1] = -300.9f, e[2] = 9.0f;
    CHECK(HyPushAge(&r, e, 1.0f) == 0, "within 1 on each axis");
    e[0] = 91.1f;
    CHECK(HyPushAge(&r, e, 1.0f) == -1, "1.1 off on one axis: another camera (a scene camera)");
    e[0] = (float)strtod("nan", NULL);
    CHECK(HyPushAge(&r, e, 1.0f) == -1, "a NaN eye matches nothing");
    for (i = 0; i < 4; ++i) {
        const HyWalkSim old = HySimWalk(kFps[i], 7.84f, 0), now = HySimWalk(kFps[i], 7.84f, 1);
        const HyWalkSim slow = HySimWalk(kFps[i], 3.0f, 1), fast = HySimWalk(kFps[i], 24.0f, 1);
        printf("  walk at %d fps (7.84 units a 30 Hz tick: 1.96 a frame at 120, PE's log of the user's session): v3.62 hidden %d of %d frames, %d toggles, %d near-plane calls; v3.63 hidden %d, "
               "%d toggles, %d near-plane call(s)\n", kFps[i], old.hidden, kFps[i] * 4, old.toggles, old.nearSets, now.hidden,
               now.toggles, now.nearSets);
        CHECK(old.hidden > 0, "%d fps: the v3.62 test hides him while he walks (the bug the user saw)", kFps[i]);
        CHECK(now.hidden == 0 && now.toggles == 0 && now.nearSets == 1, "%d fps: the ring never hides him, the near plane set once",
              kFps[i]);
        CHECK(slow.hidden == 0 && fast.hidden == 0, "%d fps: a slow and a fast walk stay shown too", kFps[i]);
    }
    {   // a pause (no push for frames): the drawn camera is then the newest push
        memset(&r, 0, sizeof r);
        e[0] = 1.0f, e[1] = 2.0f, e[2] = 3.0f;
        HyPushAdd(&r, e);
        CHECK(HyPushAge(&r, e, 1.0f) == 0, "no push since: the newest is the drawn one");
    }
}

int main(void)
{
    srand(362);
    TestPushRing();
    TestLayout();
    TestHost();
    TestRows();
    TestValues();
    TestPivot();
    TestWalk();
    TestHide();
    TestNear();
    TestEnds();
    TestTickPlan();
    TestJoseph();
    TestJosephWiring();
    TestFold();
    printf("%s: %d of %d checks passed\n", g_fail ? "FAILED" : "OK", g_n - g_fail, g_n);
    return g_fail ? 1 : 0;
}
