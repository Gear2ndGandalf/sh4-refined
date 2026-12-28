// v3.59 CT359: native test of src\omnilatch_sim.h (test\build_omnilatch_test.cmd): the control-direction latch's release
// rule (Refined's 15 degrees on top of the game's 0.7), the game's triggers as 0x502040 decides them (cut, drawn-camera
// jump, the rig's look rate), the camera yaw, the ini texts of [Input] OmniLatch / [Gameplay] LockOnWalk, and Lock-On
// Walk's step gate (the move amount raised to a full push's; the step scale) against a model of the game's latch and of
// its ready-stance gates (0x53462E / 0x53CA17, stock 0.9 or Playable Eileen's 0.9 x 30 / rate).
// v3.60 CT360: Lock-On Walk while attacking: [Gameplay] LockOnWalkAttacks, the clips the walk joins, the legs chooser, the
// clip's playback scale, and the per-attack rules (LwaTick: legs changes, release, own motion, restarts, other modes).
// v3.63.2 LW363: Henry's jitter: the step scale against the frame-rate table's own step (fps_tail_table.h 0x5C5BF4),
// v3.63.1's maths (flips by rate / 30 frame to frame) and v3.63.2's (one speed, 273 u/s); Eileen's operand unchanged.
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "../src/omnilatch_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define PI 3.14159265358979

static float Nan(void) { volatile float z = 0.0f; return z / z; }
static void Dir(float deg, float len, float *x, float *y)  // a stick vector at deg (0 = up: y = -1, as the game's floats)
{
    *x = (float)(sin(deg * PI / 180.0) * len);
    *y = (float)(-cos(deg * PI / 180.0) * len);
}

static void TestParse(void)
{
    static const struct { const char *s; int v, known; } kLt[] = {
        { "0", LT_STOCK, 1 }, { "Off", LT_STOCK, 1 }, { "off", LT_STOCK, 1 }, { "STOCK", LT_STOCK, 1 }, { " 0 ", LT_STOCK, 1 },
        { "1", LT_REFINED, 1 }, { "On", LT_REFINED, 1 }, { "on\r\n", LT_REFINED, 1 }, { "\t1", LT_REFINED, 1 },
        { "", LT_REFINED, 1 }, { "   ", LT_REFINED, 1 },
        { "2", LT_REFINED, 0 }, { "yes", LT_REFINED, 0 }, { "Refined", LT_REFINED, 0 }, { "01", LT_REFINED, 0 },
        { "a very long text", LT_REFINED, 0 },
    };
    static const struct { const char *s; int v, known; } kLw[] = {
        { "Off", LW_OFF, 1 }, { "OFF", LW_OFF, 1 }, { "0", LW_OFF, 1 }, { " off ", LW_OFF, 1 },
        { "On", LW_ON, 1 }, { "on", LW_ON, 1 }, { "1", LW_ON, 1 }, { "", LW_ON, 1 },
        { "Stock", LW_ON, 0 }, { "2", LW_ON, 0 }, { "Of", LW_ON, 0 }, { "Offf", LW_ON, 0 },
    };
    int i, k;
    for (i = 0; i < (int)(sizeof kLt / sizeof kLt[0]); ++i) {
        const int v = LtParse(kLt[i].s, &k);
        CHECK(v == kLt[i].v && k == kLt[i].known, "OmniLatch \"%s\": %d known %d", kLt[i].s, v, k);
    }
    CHECK(LtParse(NULL, NULL) == LT_REFINED, "OmniLatch NULL: 1");
    for (i = 0; i < (int)(sizeof kLw / sizeof kLw[0]); ++i) {
        const int v = LwParse(kLw[i].s, &k);
        CHECK(v == kLw[i].v && k == kLw[i].known, "LockOnWalk \"%s\": %d known %d", kLw[i].s, v, k);
    }
    CHECK(!strcmp(kLwName[LW_OFF], "Off") && !strcmp(kLwName[LW_ON], "On"), "LockOnWalk writes Off / On");
    CHECK(LtParse(kLtModeName[LT_STOCK], NULL) == LT_STOCK && LtParse(kLtModeName[LT_REFINED], NULL) == LT_REFINED,
          "OmniLatch's own words read back");
    CHECK(LwParse(kLwName[LW_OFF], NULL) == LW_OFF && LwParse(kLwName[LW_ON], NULL) == LW_ON, "LockOnWalk's own words read back");
}

static void TestActive(void)
{
    CHECK(!LtActive(LT_STOCK, 1, 1), "OmniLatch 0: never");
    CHECK(!LtActive(LT_REFINED, 0, 0), "8-way stick, the game's camera: the game's latch");
    CHECK(LtActive(LT_REFINED, 1, 0), "Omni On");
    CHECK(LtActive(LT_REFINED, 0, 1), "the Shoulder camera's view");
    CHECK(LtActive(LT_REFINED, 1, 1), "both");
}

static void TestRelease(void)
{
    float lx, ly, cx, cy;
    int a;
    // the same direction, small turns: held
    for (a = 0; a <= 14; ++a) {
        Dir(30.0f, 0.8f, &lx, &ly);
        Dir(30.0f + a, 0.8f, &cx, &cy);
        CHECK(LtRelease(lx, ly, cx, cy, LT_MIN_PUSH, LT_COS_DEF) == LTR_HOLD, "turn %d deg: held", a);
        Dir(30.0f - a, 1.0f, &cx, &cy);
        CHECK(LtRelease(lx, ly, cx, cy, LT_MIN_PUSH, LT_COS_DEF) == LTR_HOLD, "turn -%d deg (longer): held", a);
    }
    // past 15 degrees either way, any length outside the centre: let go
    for (a = 16; a <= 180; a += 7) {
        Dir(-100.0f, 0.6f, &lx, &ly);
        Dir(-100.0f + a, 0.6f, &cx, &cy);
        CHECK(LtRelease(lx, ly, cx, cy, LT_MIN_PUSH, LT_COS_DEF) == LTR_ANGLE, "turn %d deg: let go", a);
        Dir(-100.0f - a, 1.0f, &cx, &cy);
        CHECK(LtRelease(lx, ly, cx, cy, LT_MIN_PUSH, LT_COS_DEF) == LTR_ANGLE, "turn -%d deg: let go", a);
    }
    // a push from centre, the stick let go, both centred
    Dir(0.0f, 0.6f, &cx, &cy);
    CHECK(LtRelease(0.0f, 0.0f, cx, cy, LT_MIN_PUSH, LT_COS_DEF) == LTR_PUSHED, "centred at the latch, pushed now");
    CHECK(LtRelease(0.1f, 0.1f, cx, cy, LT_MIN_PUSH, LT_COS_DEF) == LTR_PUSHED, "a drift at the latch, pushed now");
    CHECK(LtRelease(cx, cy, 0.0f, 0.0f, LT_MIN_PUSH, LT_COS_DEF) == LTR_LETGO, "pushed at the latch, let go now");
    CHECK(LtRelease(0.0f, 0.0f, 0.0f, 0.0f, LT_MIN_PUSH, LT_COS_DEF) == LTR_HOLD, "centred both: held (nothing to steer)");
    CHECK(LtRelease(0.1f, 0.0f, -0.1f, 0.0f, LT_MIN_PUSH, LT_COS_DEF) == LTR_HOLD, "drift both ways inside the centre: held");
    // NaN: the game's own rule decides
    CHECK(LtRelease(Nan(), 0.0f, 1.0f, 0.0f, LT_MIN_PUSH, LT_COS_DEF) == LTR_HOLD, "NaN latched: held");
    CHECK(LtRelease(1.0f, 0.0f, 0.0f, Nan(), LT_MIN_PUSH, LT_COS_DEF) == LTR_HOLD, "NaN now: held");
    CHECK(LtRelease(1.0f, 0.0f, 0.0f, 1.0f, LT_MIN_PUSH, Nan()) == LTR_HOLD, "NaN threshold: held");
    // the 8-way stick: every step is 45 degrees: Refined's rule lets go as the game's does
    {
        static const float kWay[8][2] = { { 0, -1 }, { 0.707f, -0.816f }, { 1, 0 }, { 0.707f, 0.816f }, { 0, 1 },
                                          { -0.707f, 0.816f }, { -1, 0 }, { -0.707f, -0.816f } };
        int i;
        for (i = 0; i < 8; ++i) {
            const int j = (i + 1) & 7;
            CHECK(LtRelease(kWay[i][0], kWay[i][1], kWay[j][0], kWay[j][1], LT_MIN_PUSH, LT_COS_DEF) == LTR_ANGLE, "8-way %d -> %d", i, j);
            CHECK(LtStickDist(kWay[i][0], kWay[i][1], kWay[j][0], kWay[j][1]) > 0.7f, "8-way %d -> %d: the game's 0.7 lets go too", i, j);
        }
    }
    CHECK(fabsf(LtStickDeg(1.0f, 0.0f, 0.0f, 1.0f) - 90.0f) < 0.01f, "the angle of two vectors");
    CHECK(LtStickDeg(0.0f, 0.0f, 0.0f, 1.0f) == 0.0f && LtStickDeg(Nan(), 0.0f, 1.0f, 0.0f) == 0.0f, "no angle when centred / NaN");
}

// A model of the game's latch (0x502040, its timer and its 0.7 release) with Refined's release rule on top, frame by frame,
// the stick turning at degPerS from its latched angle. Returns the seconds the latch held (the timer starts at 1.6).
static float ModelLatch(int refined, float degPerS, float len, int rate)
{
    const float dt = 1.0f / (float)rate;
    float timer = 1.6f, t = 0.0f, lx, ly, cx, cy;
    Dir(0.0f, len, &lx, &ly);
    while (timer > 0.0f && t < 5.0f) {
        t += dt;
        Dir(degPerS * t, len, &cx, &cy);
        if (refined && LtRelease(lx, ly, cx, cy, LT_MIN_PUSH, LT_COS_DEF) != LTR_HOLD) {  // what LtWrap does before the call:
            lx = cx + 1.0f;                                                               // the latched stick 1.0 away
            ly = cy;
        }
        timer = LtTimerLeft(timer, dt);
        if (LtStickDist(lx, ly, cx, cy) > 0.7f || timer <= 0.0f) break;  // the game's own release
    }
    return t;
}
static void TestModel(void)
{
    // an analog stick steering 30 degrees a second: the game holds the whole 1.6 s (a 0.7 distance needs 41 degrees, at
    // length 0.6 even 71); Refined lets go after 15 degrees (half a second)
    const float g = ModelLatch(0, 30.0f, 0.8f, 60), r = ModelLatch(1, 30.0f, 0.8f, 60);
    CHECK(g >= 1.59f, "the game's latch holds a slow analog turn for its full time (%.2f s)", g);
    CHECK(r > 0.45f && r < 0.6f, "Refined's lets go at 15 degrees (%.2f s)", r);
    CHECK(ModelLatch(0, 30.0f, 0.6f, 60) >= 1.59f, "a light push: the game's latch holds too");
    CHECK(ModelLatch(1, 0.0f, 0.8f, 60) >= 1.59f, "a held direction: Refined's latch holds its full time (the cut keeps its frame)");
    CHECK(ModelLatch(1, 5.0f, 1.0f, 180) >= 1.59f, "a slow drift (5 deg/s): held at 180 Hz too");
    CHECK(ModelLatch(0, 2000.0f, 1.0f, 30) < 0.1f && ModelLatch(1, 2000.0f, 1.0f, 30) < 0.1f, "a flick: both let go at once");
    // the forced release: the latched stick 1.0 away is past the game's 0.7 whatever the stick
    {
        float cx, cy;
        int a;
        for (a = 0; a < 360; a += 30) {
            Dir((float)a, 0.6f + a / 1000.0f, &cx, &cy);
            CHECK(LtStickDist(cx + 1.0f, cy, cx, cy) > 0.7f, "the forced release at %d deg passes the game's 0.7", a);
        }
        CHECK(LtStickDist(1.0f, 0.0f, 0.0f, 0.0f) > 0.7f, "the forced release with the stick centred (a stick lock) passes too");
    }
}

// The game's blend in its last second and the control length it hands to PlayerControlDirSet: |v| = |t ctrl + (1 - t) cam|,
// then v / sqrt(|v|): the length is sqrt(|v|) (0x5024D6 .. 0x502536). Below 0.95 the builder limits the turn and the move
// amount shrinks with it (forward = length x push): what Lock-On Walk's gate sees.
static float ModelControlLen(float t, float angDeg)
{
    const float a = (float)(angDeg * PI / 180.0);
    const float x = t * 0.0f + (1.0f - t) * sinf(a), z = t * 1.0f + (1.0f - t) * cosf(a);
    return sqrtf(sqrtf(x * x + z * z));
}
static void TestRateAndTrigger(void)
{
    CHECK(LtRateHold(0.0f) == 0.0f && LtRateHold(LT_HALF_PI) == 0.0f, "90 deg/s or slower: no hold");
    CHECK(fabsf(LtRateHold(LT_PI) - LT_HALF_PI * LT_RATE_K) < 1e-5f, "180 deg/s: 1.125 s");
    CHECK(LtRateHold(100.0f) == LT_RATE_MAX, "a fast swing: 1.8 s at most");
    CHECK(LtRateHold(Nan()) == 0.0f, "NaN: none");
    CHECK(LtTimerLeft(1.0f, 0.25f) == 0.75f && LtTimerLeft(0.1f, 0.25f) == 0.0f && LtTimerLeft(Nan(), 0.1f) == 0.0f, "the decrement");
    CHECK(LtTrigger(1, 0.0f, 0.0f, 0.0f, 1.8f, 0.0f) == LTT_CUT, "a cut first");
    CHECK(LtTrigger(0, 0.70f, 1.0f, 1.0f, 0.0f, 0.0f) == LTT_JUMP, "row 0 below 0.71: a jump");
    CHECK(LtTrigger(0, 1.0f, 1.0f, 0.5f, 0.0f, 0.0f) == LTT_JUMP, "row 2 below 0.71: a jump");
    CHECK(LtTrigger(0, 1.0f, Nan(), 1.0f, 0.0f, 0.0f) == LTT_NONE, "a NaN dot is no jump (the game's jnp)");
    CHECK(LtTrigger(0, 1.0f, 1.0f, 1.0f, 0.5f, 0.4f) == LTT_RATE, "the rate raises the timer");
    CHECK(LtTrigger(0, 1.0f, 1.0f, 1.0f, 0.4f, 0.5f) == LTT_NONE, "the rate below the timer: nothing new");
    CHECK(LtTrigger(0, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f) == LTT_NONE, "a still camera: nothing");
    // the blend's control length (why a latch also stops the ready-stance steps)
    CHECK(fabsf(ModelControlLen(1.0f, 90.0f) - 1.0f) < 1e-5f && fabsf(ModelControlLen(0.0f, 90.0f) - 1.0f) < 1e-5f, "the ends: 1");
    CHECK(ModelControlLen(0.5f, 90.0f) < 0.95f, "a 90-degree blend half way: %.3f (the turn is limited)", ModelControlLen(0.5f, 90.0f));
    CHECK(ModelControlLen(0.5f, 180.0f) < 0.01f, "a 180-degree blend half way: no movement at all (%.3f)", ModelControlLen(0.5f, 180.0f));
}

static void TestCamYaw(void)
{
    float m[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
    CHECK(fabsf(LtCamYaw(m)) < 1e-6f, "forward +z: yaw 0");
    m[8] = 1.0f, m[10] = 0.0f;
    CHECK(fabsf(LtCamYaw(m) - LT_HALF_PI) < 1e-5f, "forward +x: yaw pi/2");
    {   // pitched 30 degrees down, facing -x (yaw = atan2(x, z) = -pi/2): the flattened forward still points -x
        const float c = (float)cos(PI / 6), s = (float)sin(PI / 6);
        float p[16] = { 0, 0, 1, 0, -s, c, 0, 0, -c, -s, 0, 0, 0, 0, 0, 1 };
        CHECK(fabsf(LtCamYaw(p) + LT_HALF_PI) < 1e-4f, "pitched: yaw -pi/2 (%.4f)", LtCamYaw(p));
    }
    {
        float z[16] = { 0 };
        CHECK(LtCamYaw(z) == 0.0f, "a zero matrix: 0");
    }
    CHECK(fabsf(LtWrapAngle(3.0f * LT_PI) - LT_PI) < 1e-4f && fabsf(LtWrapAngle(-2.5f * LT_PI) + 0.5f * LT_PI) < 1e-4f, "the wrap");
    CHECK(LtWrapAngle(Nan()) == 0.0f && LtWrapAngle(1e9f) == 0.0f, "the wrap: NaN / huge = 0");
}

// Lock-On Walk against the game's gates: a step happens when the amount passes the gate (0.9, or 0.9 x 30 / rate)
static int StepPasses(float fwd, int rate, int stockGate) { return fwd > (stockGate ? 0.9f : 0.9f * 30.0f / (float)rate); }
static void TestLockOnWalk(void)
{
    static const int kRate[4] = { 30, 60, 120, 180 };
    int i, g;
    for (i = 0; i < 4; ++i)
        for (g = 0; g < 2; ++g) {
            const int rate = kRate[i];
            const float full = LwFull(rate, g), k = 30.0f / (float)rate;
            float push;
            CHECK(StepPasses(full, rate, g), "%d Hz, %s gate: a full push's amount passes", rate, g ? "stock" : "PE");
            for (push = 0.4f; push <= 1.0f; push += 0.05f) {
                const float fwd = push * k;  // the builder: push x control length 1 x dt x 30
                const float nf = LwForward(LW_ON, 2, 1, fwd, full);
                CHECK(StepPasses(nf, rate, g), "%d Hz %s: push %.2f steps", rate, g ? "stock" : "PE", push);
                CHECK(nf >= fwd, "never lowered");
                CHECK(LwForward(LW_OFF, 2, 1, fwd, full) == fwd, "Off: unchanged");
                CHECK(LwForward(LW_ON, 0, 1, fwd, full) == fwd, "free walking (mode 0): unchanged");
                CHECK(LwForward(LW_ON, 3, 1, fwd, full) == fwd, "a swing (mode 3): unchanged");
                CHECK(LwForward(LW_ON, 2, 0, fwd, full) == fwd, "Room 302's first person: unchanged");
            }
            CHECK(LwForward(LW_ON, 2, 1, 0.0f, full) == 0.0f, "no push: no step");
            CHECK(LwForward(LW_ON, 2, 1, -0.3f, full) == -0.3f, "a negative amount: unchanged");
            CHECK(LwForward(LW_ON, 2, 1, Nan(), full) != LwForward(LW_ON, 2, 1, Nan(), full), "NaN: unchanged (still NaN)");
            CHECK(LwForward(LW_ON, 2, 1, full * 1.08f, full) == full * 1.08f, "an 8-way diagonal above full: unchanged");
            // a latch blend's shorter control vector (length 0.84 at 90 degrees half way) at a full push
            CHECK(StepPasses(LwForward(LW_ON, 2, 1, 0.84f * k * 0.9f, full), rate, g), "%d Hz: a blend's amount steps", rate);
        }
    // without Playable Eileen at 60+ the game's own gate never passes even at a full push: the raised 1.0 does
    CHECK(!StepPasses(1.0f * 30.0f / 60.0f, 60, 1), "the game at 60 Hz: a full push never steps (the old bug)");
    CHECK(StepPasses(LwForward(LW_ON, 2, 1, 0.5f, LwFull(60, 1)), 60, 1), "Lock-On Walk at 60 Hz with the game's gate: steps");
    CHECK(LwFull(0, 0) == 1.0f && LwFull(5000, 0) == 1.0f, "a bad rate reads as 30");
    // the step's scale: the game's own 9.1 per call is for 30 calls a second (v3.63.2 LW363: only while it still reads 9.1)
    {
        const float s30 = 9.0999994f;
        CHECK(LwStepIs30(s30) && !LwStepIs30(9.1f) && !LwStepIs30(2.275f) && !LwStepIs30(Nan()), "the stock 9.1's bits only");
        CHECK(LwStepScale(30, 1, s30) == 1.0f && LwStepScale(60, 1, s30) == 0.5f && fabsf(LwStepScale(180, 1, s30) - 1.0f / 6.0f) < 1e-6f,
              "stock operand still 9.1 (a rate outside the table): 30 / rate");
        CHECK(LwStepScale(60, 0, 0.0f) == 1.0f && LwStepScale(180, 0, s30) == 1.0f, "Playable Eileen's operand holds the rate: 1");
        CHECK(LwStepScale(0, 1, s30) == 1.0f && LwStepScale(20, 1, s30) == 1.0f, "a bad rate: 1");
        CHECK(LwStepScale(120, 1, 2.275f) == 1.0f && LwStepScale(60, 1, 4.55f) == 1.0f, "the table's step: 1 (no second scale)");
        for (i = 0; i < 4; ++i) CHECK(fabsf(s30 * LwStepScale(kRate[i], 1, s30) * kRate[i] - 273.0f) < 0.01f, "%d Hz: 273 u/s", kRate[i]);
    }
}

// ---------------------------------------------------------------- v3.63.2 LW363: Henry's jitter (Playable Eileen Off)
// The frame-rate table's own row for the step float 0x5C5BF4 (fps_tail_table.h: 4.55 / 2.275 / 1.5167 at 60 / 120 / 180).
typedef struct { unsigned long va; int off, type, len; unsigned char orig[16]; double v[3]; int group; } RateTail;
typedef struct { unsigned long va; int len; unsigned char orig[8]; unsigned char per[3][8]; } RateRaw;
enum { RT_F32, RT_I8, RT_I32, RT_PTR, RT_I16 };
#include "../src/fps_tail_table.h"
static float TailStep(int rate)  // what 0x5C5BF4 holds at this rate (the stock 9.1 at 30 and outside the table)
{
    const int ri = rate == 60 ? 0 : rate == 120 ? 1 : rate == 180 ? 2 : -1;
    int i;
    for (i = 0; i < (int)(sizeof kTail / sizeof kTail[0]); ++i)
        if (kTail[i].va == 0x5C5BF4 && kTail[i].type == RT_F32) return ri < 0 ? 9.0999994f : (float)kTail[i].v[ri];
    return -1.0f;
}
static float StepScale3631(int rate, int stockStep)  // v3.63.1's LwStepScale, for the "before"
{
    if (!stockStep || rate <= 30 || rate > 1000) return 1.0f;
    return 30.0f / (float)rate;
}
// One ready-stance frame: the builder's amount (push x dt x 30), hkLwStep's raise and scale, the game's gate 0x53462E
// and its step (operand u a call) -> u this frame. peGate: Playable Eileen's 0.9 x 30 / rate (loaded, On or Off);
// stockOp: the operand is 0x5C5BF4 (Playable Eileen Off or absent); op: the float it reads; fixed: v3.63.2's scale.
static float Frame(float push, int rate, int peGate, int stockOp, float op, int fixed)
{
    const float fwd = push * (30.0f / (float)rate), full = LwFull(rate, !peGate);
    const float nf = LwForward(LW_ON, 2, 1, fwd, full);
    const float gate = peGate ? 0.9f * 30.0f / (float)rate : 0.9f;
    const float s = nf == fwd ? 1.0f : fixed ? LwStepScale(rate, stockOp, op) : StepScale3631(rate, stockOp);
    return nf > gate ? op * s : 0.0f;
}
static void TestGates396(void)  // v3.96.0 GATES: the gate told by its value: the raised amount passes it, whoever wrote it
{
    static const int kRate[4] = { 30, 60, 120, 180 };
    int i;
    for (i = 0; i < 4; ++i) {
        const float k = 30.0f / (float)kRate[i], gate[2] = { 0.9f, 0.9f * k };  // the game's; ours or Playable Eileen's
        int g;
        for (g = 0; g < 2; ++g)
            CHECK(LwFull(kRate[i], LwGateIs30(gate[g], gate[g])) > gate[g], "%d Hz, gate %.3f: a raised push steps", kRate[i], gate[g]);
        CHECK(LwGateIs30(gate[1], gate[1]) == (i == 0) && LwGateIs30(0.9f, gate[1]), "%d Hz: the gate's value", kRate[i]);
    }
}
static void TestHenryJitter(void)
{
    static const int kRate[4] = { 30, 60, 120, 180 };
    static const float kPush[8] = { 1.0f, 0.97f, 1.0f, 0.99f, 1.0f, 0.95f, 0.62f, 1.0f };  // an analog stick at its rim, then half
    int i, k;
    CHECK(TailStep(60) == 4.55f && TailStep(120) == 2.275f && fabsf(TailStep(180) - 1.51666667f) < 1e-6f,
          "the table rewrites 0x5C5BF4 (%.4f %.4f %.4f)", TailStep(60), TailStep(120), TailStep(180));
    for (i = 0; i < 4; ++i) {
        const int rate = kRate[i];
        const float henryOp = TailStep(rate), eileenOp = 9.1f * 30.0f / (float)rate;  // PE's g_readyStepNow = 9.1 x RateK
        float oMin = 1e9f, oMax = 0.0f, nMin = 1e9f, nMax = 0.0f;
        for (k = 0; k < 8; ++k) {
            const float o = Frame(kPush[k], rate, 1, 1, henryOp, 0), n = Frame(kPush[k], rate, 1, 1, henryOp, 1);
            oMin = o < oMin ? o : oMin, oMax = o > oMax ? o : oMax;
            nMin = n < nMin ? n : nMin, nMax = n > nMax ? n : nMax;
            // Eileen (Playable Eileen On): her own operand, the same before and after, bit for bit
            CHECK(Frame(kPush[k], rate, 1, 0, eileenOp, 0) == Frame(kPush[k], rate, 1, 0, eileenOp, 1), "%d Hz: Eileen unchanged", rate);
            // without Playable Eileen: the game's gate (always raised): one speed, and now the table's
            CHECK(fabsf(Frame(kPush[k], rate, 0, 1, henryOp, 1) * rate - 273.0f) < 0.5f, "%d Hz no PE: 273 u/s", rate);
        }
        printf("  Henry, PE Off, %3d Hz: v3.63.1 %.0f .. %.0f u/s (x%.2f), v3.63.2 %.0f .. %.0f u/s\n", rate, oMin * rate, oMax * rate,
               oMax / oMin, nMin * rate, nMax * rate);
        if (rate > 30) CHECK(fabsf(oMax / oMin - rate / 30.0f) < 1e-3f, "%d Hz: v3.63.1 flips by rate / 30 frame to frame (the jitter)", rate);
        CHECK(nMax == nMin, "%d Hz: v3.63.2 one step at every push (no jitter)", rate);
        CHECK(fabsf(nMax * rate - 273.0f) < 0.5f, "%d Hz: Henry at the game's 30 Hz speed, 273 u/s (%.1f)", rate, nMax * rate);
        CHECK(fabsf(Frame(1.0f, rate, 1, 1, henryOp, 1) - Frame(1.0f, rate, 1, 1, henryOp, 0)) == 0.0f, "%d Hz: a full push as before", rate);
    }
    {   // without Playable Eileen, v3.63.1 walked at 30 / rate of the speed (raised every frame): 68 u/s at 120
        const float o = Frame(0.8f, 120, 0, 1, TailStep(120), 0) * 120.0f;
        CHECK(fabsf(o - 68.25f) < 0.1f, "no PE 120 Hz: v3.63.1 at a quarter speed (%.2f)", o);
    }
    {   // a rate outside the table (the table leaves 9.1): still scaled once
        const float n = Frame(0.8f, 90, 1, 1, TailStep(90), 1) * 90.0f;
        CHECK(fabsf(n - 273.0f) < 0.5f, "90 Hz (outside the table): 273 u/s (%.1f)", n);
    }
}

// ---------------------------------------------------------------- v3.60 CT360: Lock-On Walk while attacking
static LwaIn AtkIn(void)  // a light swing (mode 3, clip 35, no second clip), pushed forward, 180 Hz, playback 1
{
    LwaIn x;
    memset(&x, 0, sizeof x);
    x.on = 1, x.mode = 3, x.animState = 0x23, x.animVar = 0, x.animTime = 256, x.pushed = 1;
    x.stickYaw = 0.0f, x.facing = 0.0f, x.locked = 1, x.pushLen = 0.0f, x.play = 1.0f, x.dt = 1.0f / 180.0f;
    return x;
}
static void TestAttackParse(void)
{
    static const struct { const char *s; int v, known; } k[] = {
        { "", 1, 1 }, { "1", 1, 1 }, { "On", 1, 1 }, { " on ", 1, 1 }, { "0", 0, 1 }, { "OFF", 0, 1 }, { "0\r\n", 0, 1 },
        { "2", 1, 0 }, { "yes", 1, 0 }, { "a very long text that does not fit", 1, 0 } };
    int i, known;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) {
        const int v = LwaParse(k[i].s, &known);
        CHECK(v == k[i].v && known == k[i].known, "LockOnWalkAttacks \"%s\": %d (%d)", k[i].s, v, known);
    }
    CHECK(LwaParse(NULL, NULL) == 1, "NULL: 1");
}
static void TestAttackClip(void)
{
    int v;
    for (v = 0; v <= 12; ++v) CHECK(LwaIsLower(v) == (v >= 7 && v <= 10), "lower variant %d", v);
    CHECK(LwaClip(0x23, 0) == 1 && LwaClip(0x24, 0) == 1 && LwaClip(0x71, 0) == 1, "a light swing / a shot: one clip");
    CHECK(LwaClip(0x23, 7) == 1 && LwaClip(0x24, 10) == 1 && LwaClip(0x71, 8) == 1, "with our legs");
    CHECK(LwaClip(0x24, 0x23) == 0, "the knife / wine bottle: the two-clip pitch blend (variant = a state): stands");
    CHECK(LwaClip(0x74, 0x73) == 0 && LwaClip(0x74, 0) == 0, "the broken bottle / the stun gun's bottle route: stands");
    CHECK(LwaClip(0x25, 0) == 0, "a charged swing's clip: never");
    CHECK(LwaClip(0x20, 7) == 2 && LwaClip(0x20, 9) == 2, "the stance step still on (the attack's first frame)");
    CHECK(LwaClip(0x20, 11) == 0 && LwaClip(0x20, 0) == 0 && LwaClip(0x20, 27) == 0, "the back dodge, no legs, the turn: no");
    CHECK(LwaClip(0x1E, 0) == 0 && LwaClip(0x63, 0) == 0 && LwaClip(0, 0) == 0, "the ready pose, a fidget, a restart: no");
    CHECK(LwaClip(0x23, 5) == 0 && LwaClip(0x23, 11) == 0, "another second clip: no");
}
static void TestAttackLegs(void)
{
    float d;
    // locked on: forward within 27 degrees, back within 27 of behind
    CHECK(LwaLegs(0.0f, 0.0f, 1) == 7, "ahead: forward");
    CHECK(LwaLegs(0.40f, 0.0f, 1) == 7 && LwaLegs(-0.40f, 0.0f, 1) == 7, "23 degrees: forward (locked on)");
    CHECK(LwaLegs(0.60f, 0.0f, 1) == 10 && LwaLegs(-0.60f, 0.0f, 1) == 9, "34 degrees: right / left (locked on)");
    CHECK(LwaLegs(0.60f, 0.0f, 0) == 7, "34 degrees without a target: forward (45-degree cone)");
    CHECK(LwaLegs(3.1f, 0.0f, 1) == 8 && LwaLegs(-3.1f, 0.0f, 1) == 8, "behind: back");
    CHECK(LwaLegs(1.57f, 0.0f, 1) == 10 && LwaLegs(-1.57f, 0.0f, 1) == 9, "the sides");
    CHECK(LwaLegs(0.1f + 6.2831853f, 0.0f, 1) == 7 && LwaLegs(3.0f, -3.0f, 1) == 7, "wrapped angles");  // 3 - (-3) = 6 ~ -0.28
    for (d = -3.1f; d <= 3.1f; d += 0.05f) {
        const int a = LwaLegs(d, 0.0f, 1), b = LwaLegs(d + 1.0f, 1.0f, 1);
        CHECK(a == b && LwaIsLower(a), "%.2f: the facing only shifts the angle", d);
    }
    CHECK(LwaIsLower(LwaLegs(Nan(), 0.0f, 1)), "NaN yaw: still a lower variant (the game's wrap gives 0)");
    CHECK(LwaPlayback(256, 256) == 1.0f && LwaPlayback(43, 42) > 1.0f, "playback 1 at 30 Hz; the 180 Hz step (7680 / 180)");
    CHECK(fabsf(LwaPlayback(102, 256) - 0.4f) < 0.01f, "the revolver's 0.4 shot");
    CHECK(LwaPlayback(256, 0) == 1.0f && LwaPlayback(-5, 256) == 0.0f && LwaPlayback(100000, 256) == LWA_PLAY_MAX, "clamps");
}
static void TestAttackTick(void)
{
    LwaMem m;
    LwaIn x;
    LwaOut o;
    int i, changes;
    // a swing pushed forward: walk at once, the forward legs at once (the first change is free)
    LwaReset(&m);
    x = AtkIn();
    o = LwaTick(&m, &x);
    CHECK(o.walk == 1 && o.scale == 1.0f && o.legs == 7, "the first frame: walk, legs forward (%d %d)", o.walk, o.legs);
    x.animVar = 7;
    o = LwaTick(&m, &x);
    CHECK(o.walk == 1 && o.legs == -1, "then: walk, the legs kept");
    // Off: never walks; with our legs on, the attack's own legs at once
    x.on = 0;
    o = LwaTick(&m, &x);
    CHECK(o.walk == 0 && o.legs == 0, "switched off mid-swing: no walk, the legs back (%d)", o.legs);
    x.animVar = 0;
    o = LwaTick(&m, &x);
    CHECK(o.walk == 0 && o.legs == -1, "Off: nothing");
    {   // Off from the start, a whole swing: nothing at all (today's behaviour)
        LwaReset(&m);
        x = AtkIn();
        x.on = 0;
        for (i = 0; i < 300; ++i) {
            o = LwaTick(&m, &x);
            CHECK(!o.walk && o.legs == -1, "Off frame %d: the game's standstill", i);
            x.animTime += 43;
        }
    }
    // the side legs, then a direction change: at most one change per 0.12 s
    LwaReset(&m);
    x = AtkIn();
    o = LwaTick(&m, &x);
    x.animVar = o.legs;
    x.stickYaw = 1.57f;  // right
    changes = 0;
    for (i = 0; i < 180; ++i) {  // one second, the stick flicking left / right every frame
        x.stickYaw = (i & 1) ? 1.57f : -1.57f;
        x.animTime += 43;
        o = LwaTick(&m, &x);
        CHECK(o.walk == 1, "flicking: walks every frame");
        if (o.legs >= 0) ++changes, x.animVar = o.legs;
    }
    CHECK(changes >= 7 && changes <= 9, "flicking for 1 s: %d legs changes (one per 0.12 s)", changes);
    // let go: no walk at once, the attack's own legs after 0.1 s
    LwaReset(&m);
    x = AtkIn();
    o = LwaTick(&m, &x);
    x.animVar = o.legs;
    for (i = 0; i < 30; ++i) {  // hold 1/6 s (past the hold time)
        x.animTime += 43;
        LwaTick(&m, &x);
    }
    x.pushed = 0;
    for (i = 0; i < 30; ++i) {
        x.animTime += 43;
        o = LwaTick(&m, &x);
        CHECK(o.walk == 0, "let go: no walk (frame %d)", i);
        if (o.legs == 0) break;
        CHECK(o.legs == -1, "let go: legs kept for a moment");
    }
    CHECK(o.legs == 0 && i >= 16 && i <= 19, "let go: the attack's own legs after 0.1 s (frame %d)", i);
    x.animVar = 0;
    o = LwaTick(&m, &x);
    CHECK(o.legs == -1 && o.walk == 0, "then nothing");
    x.pushed = 1;  // pushed again at once: walks at once, the legs again once the 0.12 s since the last change are over
    o = LwaTick(&m, &x);
    CHECK(o.walk == 1 && o.legs == -1, "pushed again at once: walks, the legs wait for the hold time");
    for (i = 0; i < 30 && o.legs < 0; ++i) {
        x.animTime += 43;
        o = LwaTick(&m, &x);
        CHECK(o.walk == 1, "pushed again: walks");
    }
    CHECK(o.legs == 7 && i >= 19 && i <= 22, "pushed again: the legs after 0.12 s (frame %d)", i);
    // a short tap (8-way keyboard): the legs stay through a gap shorter than 0.1 s
    LwaReset(&m);
    x = AtkIn();
    o = LwaTick(&m, &x);
    x.animVar = o.legs;
    x.pushed = 0;
    for (i = 0; i < 10; ++i) { o = LwaTick(&m, &x); CHECK(o.legs == -1 && !o.walk, "a gap of 10 frames: legs kept"); }
    x.pushed = 1;
    o = LwaTick(&m, &x);
    CHECK(o.walk == 1 && o.legs == -1, "pushed again: walks with the same legs");
    // the attack's own motion: a push frame adds no walk; 0.1 s of pushes ends the walk for the rest of the attack
    LwaReset(&m);
    x = AtkIn();
    o = LwaTick(&m, &x);
    x.animVar = o.legs;
    x.pushLen = 2.0f;
    o = LwaTick(&m, &x);
    CHECK(o.walk == 0 && o.legs == -1 && !o.ownNow, "one push frame: no walk on top, legs kept");
    x.pushLen = 0.0f;
    o = LwaTick(&m, &x);
    CHECK(o.walk == 1, "the push gone: walks");
    x.pushLen = 2.0f;
    for (i = 0; i < 30; ++i) {
        x.animTime += 43;
        o = LwaTick(&m, &x);
        CHECK(o.walk == 0, "pushes: no walk");
        if (o.ownNow) break;
    }
    CHECK(o.ownNow && o.legs == 0 && i >= 15 && i <= 18, "0.1 s of pushes: its own motion, the legs back (frame %d)", i);
    x.animVar = 0, x.pushLen = 0.0f;
    for (i = 0; i < 60; ++i) {
        x.animTime += 43;
        o = LwaTick(&m, &x);
        CHECK(!o.walk && o.legs == -1 && !o.ownNow, "own motion: no walk to the attack's end");
    }
    // a combo: the handler restarts the clip (anim_state 0 for a frame, then the clip at time 0): a new attack walks again
    x.animState = 0;
    o = LwaTick(&m, &x);
    CHECK(!o.walk && o.legs == -1, "the restart frame: nothing");
    x.animState = 0x23, x.animTime = 0;
    o = LwaTick(&m, &x);
    CHECK(o.walk == 1 && o.legs == 7, "the next swing of the combo: walks again");
    // a restart without the anim_state 0 frame (the time goes back in the same clip): a new attack too
    LwaReset(&m);
    x = AtkIn();
    x.pushLen = 2.0f;
    for (i = 0; i < 20; ++i) { x.animTime += 43; LwaTick(&m, &x); }
    x.pushLen = 0.0f, x.animTime = 10;
    o = LwaTick(&m, &x);
    CHECK(o.walk == 1, "the clip restarted (its time went back): the new attack walks");
    // other modes: never (charged 4, stomp 5, dodges, the ready stance, hurt), and the memory resets
    {
        static const int kMode[] = { 0, 2, 4, 5, 0x14, 0x15, 0x63, 100 };
        for (i = 0; i < (int)(sizeof kMode / sizeof kMode[0]); ++i) {
            LwaReset(&m);
            x = AtkIn();
            x.mode = kMode[i];
            o = LwaTick(&m, &x);
            CHECK(!o.walk && o.legs == -1 && !m.active, "mode %d: nothing", kMode[i]);
        }
    }
    // the clips that stand: the two-clip blends, the charged clip in mode 3, unknown states
    {
        static const int kSt[][2] = { { 0x24, 0x23 }, { 0x74, 0x73 }, { 0x25, 0 }, { 0x1E, 0 }, { 0x60, 7 } };
        for (i = 0; i < 5; ++i) {
            LwaReset(&m);
            x = AtkIn();
            x.animState = kSt[i][0], x.animVar = kSt[i][1];
            o = LwaTick(&m, &x);
            CHECK(!o.walk && o.legs == -1, "clip %d / %d: today's standstill", kSt[i][0], kSt[i][1]);
        }
    }
    // the attack's first frame (the stance step still on): walk, no legs change
    LwaReset(&m);
    x = AtkIn();
    x.animState = 0x20, x.animVar = 9;
    o = LwaTick(&m, &x);
    CHECK(o.walk == 1 && o.legs == -1, "first frame on the stance step: walk, legs untouched");
    // held by the game (P+0x220 / 0x228, first person): no walk, our legs back
    LwaReset(&m);
    x = AtkIn();
    o = LwaTick(&m, &x);
    x.animVar = o.legs, x.still = 1;
    o = LwaTick(&m, &x);
    CHECK(!o.walk && o.legs == 0, "held: no walk, the legs back");
    // the playback: a slow clip walks slower, a hit stop's freeze not at all
    LwaReset(&m);
    x = AtkIn();
    x.play = 0.75f;
    o = LwaTick(&m, &x);
    CHECK(o.walk == 1 && o.scale == 0.75f, "a 0.75 combo swing walks at 0.75");
    x.play = 0.02f;
    o = LwaTick(&m, &x);
    CHECK(o.walk == 0, "a hit stop's freeze: no walk this frame");
    // no push, no legs: nothing at all
    LwaReset(&m);
    x = AtkIn();
    x.pushed = 0;
    for (i = 0; i < 100; ++i) { o = LwaTick(&m, &x); CHECK(!o.walk && o.legs == -1, "not pushed: nothing"); }
}

// v3.61 CT361: each attack on its own (QA_v360 16 / Issue 8, 17:42 on 2026-11-28). The hook is not called in the ready
// stance (mode 2 steps at 0x534C23), so these frames are simply absent from the sequence; L2 raises the step count, which
// the next call sees as fresh = 1.
static int OldRuleNew(const LwaMem *m, const LwaIn *in)  // v3.60's test for a new attack (to show the case reproduces the bug)
{
    const int clip = LwaClip(in->animState, in->animVar);
    return !m->active || (clip == 1 && m->lastState == in->animState && in->animTime < m->lastTime);
}
static int SwingWithPushes(LwaMem *m, int firstState, int firstVar, int fresh, int pushFrames, int frames)
{   // one attack: its first frame (the stance step's clip or the swing's), then the swing; returns the frames walked
    LwaIn x = AtkIn();
    LwaOut o;
    int i, walked = 0;
    x.fresh = fresh, x.animState = firstState, x.animVar = firstVar, x.animTime = 300;
    o = LwaTick(m, &x);
    walked += o.walk;
    x.fresh = 0, x.animState = 0x23, x.animVar = o.legs > 0 ? o.legs : 7, x.animTime = 0;
    for (i = 0; i < frames; ++i) {
        x.pushLen = i >= 10 && i < 10 + pushFrames ? 3.3f : 0.0f;  // 0x545160's wall push: 600 u/s x 1/180 s
        x.animTime += 43;
        o = LwaTick(m, &x);
        walked += o.walk;
        if (o.legs > 0) x.animVar = o.legs;
    }
    return walked;
}
static void TestAttackNew(void)
{
    LwaMem m;
    LwaIn x;
    LwaOut o;
    int w, i;
    // attack A goes into a wall (20 push frames = 0.11 s): its own motion for the rest of A
    LwaReset(&m);
    w = SwingWithPushes(&m, 0x20, 7, 1, 20, 120);
    CHECK(m.own == 1 && w >= 10 && w < 40, "attack A: walks until the wall push, then its own motion (%d walked)", w);
    // the ready stance in between (no call), then attack B on the stance step's clip, the step count unchanged
    // (v3.60 without the count): B is a new attack by its first frame alone
    x = AtkIn();
    x.animState = 0x20, x.animVar = 9, x.animTime = 500;
    CHECK(!OldRuleNew(&m, &x), "v3.60's rule keeps A's memory here (the 17:42 case)");
    w = SwingWithPushes(&m, 0x20, 9, 0, 0, 120);
    CHECK(w == 121 && !m.own, "attack B (from the stance step, no push): walks every frame (%d of 121)", w);
    // attack C straight in the swing's clip, the time going on (no restart seen), after a stance frame: fresh = 1
    LwaReset(&m);
    SwingWithPushes(&m, 0x20, 7, 1, 30, 60);
    CHECK(m.own, "attack before C: its own motion");
    x = AtkIn();
    x.fresh = 1, x.animTime = 60 * 43 + 500;  // a later time in the same clip state: v3.60 saw no new attack
    CHECK(!OldRuleNew(&m, &x), "v3.60's rule: not a new attack");
    o = LwaTick(&m, &x);
    CHECK(o.walk == 1 && o.newAtk == 1 && !m.own, "attack C after a stance step: walks (new attack)");
    // without the stance in between and the same clip going on: still the same attack (own stays)
    LwaReset(&m);
    SwingWithPushes(&m, 0x23, 0, 1, 30, 60);
    x = AtkIn();
    x.animTime = 60 * 43 + 100;
    o = LwaTick(&m, &x);
    CHECK(!o.walk && !o.newAtk && m.own, "the same attack going on: its own motion stays");
    // Playable Eileen's third combo hit: state 35 -> 36 with no zero frame: a new attack
    x.animState = 0x24, x.animTime = 0;
    o = LwaTick(&m, &x);
    CHECK(o.walk == 1 && o.newAtk == 1 && !m.own, "the combo's next hit in another clip state: a new attack, walks");
    // many attacks from the stance step, each with a short wall push (10 frames < 0.1 s): never their own motion
    LwaReset(&m);
    for (i = 0; i < 10; ++i) {
        w = SwingWithPushes(&m, 0x20, 7, 1, 10, 80);
        CHECK(w == 71 && !m.own, "attack %d with a 10-frame push: walks the other 71 frames (%d)", i, w);
    }
    // a push already on at the first frame (a dodge's smoothing tail, exp(-6 t)): no walk while it lasts, not own motion
    LwaReset(&m);
    x = AtkIn();
    x.fresh = 1, x.pushLen = 4.7f;
    o = LwaTick(&m, &x);
    CHECK(!o.walk && o.carried && o.newAtk, "first frame with the tail: no walk, carried");
    for (i = 0; i < 200 && x.pushLen > LWA_PUSH_EPS; ++i) {
        x.fresh = 0, x.animTime += 43, x.pushLen *= 1.0f - 6.0f / 180.0f;
        if (x.pushLen < 0.1f) x.pushLen = 0.0f;  // 0x530830 snaps below 0.1
        o = LwaTick(&m, &x);
        CHECK(!o.ownNow, "the tail is not the attack's own motion (frame %d)", i);
        if (x.pushLen > LWA_PUSH_EPS) CHECK(!o.walk && o.carried, "the tail: no walk on top (frame %d)", i);
    }
    CHECK(i > 18 && !m.own && o.walk == 1, "after a %d-frame tail the attack walks", i);
    for (i = 0; i < 30; ++i) { x.animTime += 43, x.pushLen = 3.3f; o = LwaTick(&m, &x); if (o.ownNow) break; }
    CHECK(o.ownNow && !o.carried, "a push of the attack itself after the tail: its own motion after 0.1 s (frame %d)", i);
    // a hurt, a dodge or a charged swing between still resets (as v3.60)
    x.mode = 100;
    LwaTick(&m, &x);
    CHECK(!m.active, "a hurt: forgotten");
}

int main(void)
{
    TestParse();
    TestActive();
    TestRelease();
    TestModel();
    TestRateAndTrigger();
    TestCamYaw();
    TestLockOnWalk();
    TestAttackParse();  // v3.60 CT360
    TestAttackClip();
    TestAttackLegs();
    TestAttackTick();
    TestAttackNew();  // v3.61 CT361
    TestGates396();  // v3.96.0 GATES
    TestHenryJitter();  // v3.63.2 LW363
    printf("omnilatch_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
