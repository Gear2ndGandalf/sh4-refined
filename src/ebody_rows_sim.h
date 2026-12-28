// v3.94.0 MENU: the settings of Eileen's first-person body (Controls > Room 302 > Eileen's Body and [Room302] Eileen*): the pure
// part. Contract: FPBODY_CONTRACT.md section 5 (Playable Eileen's names, defaults and ranges). Test: test\ebody_rows_test.c.
// Unlike Henry's rows the value in force may lie between the row's values (a value copied from Playable Eileen): the number is
// kept, the row shows the nearest one, and the first press goes to the next one.
#ifndef EBODY_ROWS_SIM_H
#define EBODY_ROWS_SIM_H
#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { EYK_BODY, EYK_HEAD, EYK_EYE, EYK_AHEAD, EYK_FEEL,
       EYK_ARM, EYK_ARMNEAR, EYK_ARMDELAY,  // v3.98.0 ARM: her reaching hand (earm.inc)
       EYK_PAD,  // v3.98.0 MOVE: Analog Walk (emove.inc)
       EYK_FOLLOW, EYK_DOWN, EYK_NEAR, EYK_PLAYBACK, EYK_SIDESTEP, EYK_N };
#define EY_UI_N 9  // the rows: the first keys, EYK_BODY .. EYK_PAD (v3.98.0 ARM, MOVE: 5 -> 9); the rest are ini only
#define EY_ARM_N 6  // v3.98.0 ARM
#define EY_EYE_N 10
#define EY_AHEAD_N 7
#define EY_FEEL_N 9
static const float kEyEye[EY_EYE_N] = { 0.0f, 282.0f, 292.0f, 302.0f, 312.0f, 322.0f, 332.0f, 342.0f, 352.0f, 360.0f };  // 0 = Game
static const float kEyAhead[EY_AHEAD_N] = { 0.0f, 5.0f, 10.0f, 15.0f, 20.0f, 30.0f, 40.0f };
static const float kEyFeel[EY_FEEL_N] = { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f, 1.25f, 1.5f, 1.75f, 2.0f };
static const float kEyArmNear[EY_ARM_N] = { 0.0f, 0.2f, 0.35f, 0.5f, 0.75f, 1.0f }, kEyArmDelay[EY_ARM_N] = { 0.0f, 0.2f, 0.35f, 0.5f, 1.0f, 1.5f };  // v3.98.0 ARM
static const int kEyCount[EY_UI_N] = { 2, 2, EY_EYE_N, EY_AHEAD_N, EY_FEEL_N, 2, EY_ARM_N, EY_ARM_N /* v3.98.0 ARM */, 2 /* MOVE */ };
static const char *const kEyKey[EYK_N] = { "EileenBody", "EileenHideHead", "EileenEyeHeight", "EileenCameraAhead", "EileenFeel",
    "ArmReach", "ArmReachNear", "ArmReachDelay",  // v3.98.0 ARM
    "EileenPadAnalog",  // v3.98.0 MOVE
    "EileenHeadFollow", "EileenBodyDown", "EileenNearClip", "EileenWalkPlayback", "EileenSideStep" };
static const char *const kEyPeKey[EYK_N] = { "FirstPersonBody", "HideHead", "EyeHeight", "BodyBack", "Feel",
    "ArmReach", "ArmReachNear", "ArmReachDelay",  // v3.98.0 ARM
    "PadAnalog",  // v3.98.0 MOVE
    "HeadFollow",  // [Room302]
    "BodyDown", "NearClip", "WalkPlayback", "SideStep" };                                             // of SH4PlayableEileen.ini
static const float kEyDefault[EYK_N] = { 1.0f, 1.0f, 322.0f, 0.0f, 1.0f, 1.0f, 0.35f, 0.5f /* v3.98.0 ARM */, 1.0f /* MOVE */, 0.75f, 0.0f, 5.0f, 1.0f, 1.0f };

static int EySwitch(int k) { return k == EYK_BODY || k == EYK_HEAD || k == EYK_ARM || k == EYK_SIDESTEP || k == EYK_PAD; }  // v3.98.0 ARM, MOVE
static int EyArmKey(int k) { return k == EYK_ARM || k == EYK_ARMNEAR || k == EYK_ARMDELAY; }  // v3.98.0 ARM
// Playable Eileen's ranges: switches 0 / 1 (anything not 0 is On); Eye Height and Near Clip: 0 or less = the game's
static float EyClamp(int k, float v)
{
    static const float kLo[EYK_N] = { 0.0f, 0.0f, 200.0f, -40.0f, 0.0f, 0.0f, 0.0f, 0.0f /* v3.98.0 ARM */, 0.0f /* MOVE */, 0.0f, -40.0f, 2.0f, 0.1f, 0.0f };
    static const float kHi[EYK_N] = { 1.0f, 1.0f, 400.0f, 80.0f, 2.0f, 1.0f, 1.0f, 1.5f /* v3.98.0 ARM */, 1.0f /* MOVE */, 1.0f, 60.0f, 50.0f, 3.0f, 1.0f };
    if (k < 0 || k >= EYK_N) return 0.0f;
    if (!(v - v == 0.0f)) return kEyDefault[k];  // NaN, infinity
    if (EySwitch(k)) return v != 0.0f ? 1.0f : 0.0f;
    if ((k == EYK_EYE || k == EYK_NEAR) && v <= 0.0f) return 0.0f;
    return v < kLo[k] ? kLo[k] : v > kHi[k] ? kHi[k] : v;
}
// an ini text: a number, a decimal comma as Playable Eileen reads it. 1 = *v is in range as written, 0 = clamped (*v), -1 = not a
// number (*v = the default)
static int EyParse(int k, const char *text, float *v)
{
    char b[48], *end, *c;
    double d;
    size_t n = strlen(text);
    if (n >= sizeof b) n = sizeof b - 1;
    memcpy(b, text, n), b[n] = 0;
    c = strchr(b, ',');
    if (c && !strchr(b, '.') && !strchr(c + 1, ',')) *c = '.';
    d = strtod(b, &end);
    while (*end == ' ' || *end == '\t') ++end;
    if (end == b || *end || !(d - d == 0.0)) {
        *v = k >= 0 && k < EYK_N ? kEyDefault[k] : 0.0f;
        return -1;
    }
    *v = EyClamp(k, (float)d);
    return fabsf(*v - (float)d) < 1e-4f ? 1 : 0;
}
static float EyListVal(int k, int i)
{
    if (k < 0 || k >= EY_UI_N || i < 0 || i >= kEyCount[k]) return k >= 0 && k < EYK_N ? kEyDefault[k] : 0.0f;
    switch (k) {
    case EYK_EYE: return kEyEye[i];
    case EYK_AHEAD: return kEyAhead[i];
    case EYK_FEEL: return kEyFeel[i];
    case EYK_ARMNEAR: return kEyArmNear[i];    // v3.98.0 ARM
    case EYK_ARMDELAY: return kEyArmDelay[i];
    }
    return (float)i;  // the switches
}
// the row's index of a value: the nearest, the lower on a tie. *exact = the value is one of the row's.
static int EyIndex(int k, float v, int *exact)
{
    int i, best = 0;
    float bd = 1e9f;
    if (k < 0 || k >= EY_UI_N) {
        if (exact) *exact = 0;
        return 0;
    }
    for (i = 0; i < kEyCount[k]; ++i) {
        const float d = fabsf(EyListVal(k, i) - v);
        if (d < bd - 1e-4f) bd = d, best = i;
    }
    if (exact) *exact = bd < 1e-4f;
    return best;
}
// a value between the row's values: the index of the next one up (dir > 0) or down; -1 = the row has none that way
static int EyNext(int k, float v, int dir)
{
    int i;
    if (k < 0 || k >= EY_UI_N) return -1;
    if (dir > 0) {
        for (i = 0; i < kEyCount[k]; ++i)
            if (EyListVal(k, i) > v + 1e-4f) return i;
    } else {
        for (i = kEyCount[k] - 1; i >= 0; --i)
            if (EyListVal(k, i) < v - 1e-4f) return i;
    }
    return -1;
}
// the one-time copy: a key is taken from Playable Eileen's ini when ours does not hold it, or holds the default this start wrote
// (a new SH4Refined.ini is written with every key before the copy can run)
static int EyCopyWanted(int k, int ourHasKey, float ourVal, int iniNewThisStart)
{
    return !ourHasKey || (iniNewThisStart && fabsf(ourVal - kEyDefault[k]) < 1e-4f);
}
#endif
