// v3.62 SK362: native test of src\spiritkey_sim.h (test\build_sk_test.cmd): the key's states (the flash in, Spirit
// Vision held, Duration, the flash out, the cooldown, presses refused / not queued, forced ends with and without a
// cooldown, frame-rate independence at 30 / 60 / 120 / 180 / 240 fps and with hitches), the flash (its shape, colours
// and the drain), the strafe chord, and the ini words.
// spiritkey_test.exe --dump prints the transition's numbers for tools\sk362_mockup.py (the mock-up uses this code's numbers).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../src/spiritkey_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static const int kDur[5] = { 0, 10, 20, 30, 60 }, kCool[5] = { 0, 5, 10, 30, 60 };

// runs frames of dt until (bits & stop) or n frames; returns the bits seen, *frames the count
static int Run(SkState *s, float dt, int n, float dur, float cool, int stop, int *frames)
{
    int i, all = 0;
    for (i = 0; i < n; ++i) {
        const int a = SkStep(s, dt, 1, 0, 0, dur, cool);
        all |= a;
        if (a & stop) {
            ++i;
            break;
        }
    }
    if (frames) *frames = i;
    return all;
}

static void TestCycle(void)
{
    SkState s;
    int a, f;
    SkReset(&s);
    a = SkStep(&s, 1.0f / 60, 1, 1, 0, 30, 10);
    CHECK(a == SKA_STARTED && s.st == SKS_IN && !s.spirit, "a press starts the flash in, Spirit Vision not yet (%d)", a);
    a = Run(&s, 1.0f / 60, 100, 30, 10, SKA_TO_SPIRIT, &f);
    CHECK((a & SKA_TO_SPIRIT) && s.spirit && s.shown, "the switch comes");
    CHECK(fabsf(f / 60.0f - SK_T_RISE) <= 1.0f / 60 + 1e-4f, "at the flash's peak (%d frames)", f);
    Run(&s, 1.0f / 60, 100, 30, 10, 0, NULL);
    CHECK(s.st == SKS_ON, "then Spirit Vision is held (%s)", kSkStateName[s.st]);
    a = SkStep(&s, 1.0f / 60, 1, 1, 0, 30, 10);
    CHECK((a & SKA_PRESSED_OUT) && s.st == SKS_OUT && s.spirit, "the same key starts the flash out, Spirit still drawn");
    a = Run(&s, 1.0f / 60, 100, 30, 10, SKA_TO_USER, &f);
    CHECK((a & SKA_TO_USER) && !s.spirit, "the user's Filter comes back at the peak");
    a = Run(&s, 1.0f / 60, 100, 30, 10, SKA_ENDED, &f);
    CHECK((a & SKA_ENDED) && s.st == SKS_COOL && fabsf(s.cool - 10) < 1e-4f, "then the cooldown (%s, %.2f)", kSkStateName[s.st], s.cool);
    a = SkStep(&s, 1.0f / 60, 1, 1, 0, 30, 10);
    CHECK((a & SKA_REFUSED) && s.st == SKS_COOL, "a press while cooling down is refused");
    a = Run(&s, 1.0f / 60, 2000, 30, 10, SKA_READY, &f);
    CHECK((a & SKA_READY) && s.st == SKS_IDLE && abs(f - 600) <= 2, "ready after 10 s of play (%d frames)", f);
    a = SkStep(&s, 1.0f / 60, 1, 1, 0, 30, 10);
    CHECK(a & SKA_STARTED, "and the key works again");
}

static void TestDuration(void)
{
    int d, f, a;
    for (d = 1; d < 5; ++d) {
        SkState s;
        SkReset(&s);
        SkStep(&s, 1.0f / 60, 1, 1, 0, (float)kDur[d], 0);
        a = Run(&s, 1.0f / 60, 100000, (float)kDur[d], 0, SKA_TIMED_OUT, &f);
        CHECK(a & SKA_TIMED_OUT, "Duration %d s ends it", kDur[d]);
        CHECK(fabsf(f / 60.0f - (SK_T_TOTAL + kDur[d])) <= 2.0f / 60, "after the flash in + %d s (%.2f s)", kDur[d], f / 60.0f);
        a = Run(&s, 1.0f / 60, 1000, (float)kDur[d], 0, SKA_ENDED, NULL);
        CHECK((a & SKA_ENDED) && (a & SKA_READY) && s.st == SKS_IDLE, "Cooldown Off: ready at once after the flash out");
    }
    {   // Duration Off: until pressed again
        SkState s;
        SkReset(&s);
        SkStep(&s, 1.0f / 60, 1, 1, 0, 0, 0);
        a = Run(&s, 1.0f / 60, 60 * 3600, 0, 0, SKA_TIMED_OUT | SKA_ENDED, NULL);
        CHECK(!(a & (SKA_TIMED_OUT | SKA_ENDED)) && s.st == SKS_ON, "Duration Off: still on after an hour");
    }
}

static void TestLive(void)
{
    SkState s;
    int i, a;
    SkReset(&s);
    a = SkStep(&s, 1.0f / 60, 0, 1, 0, 10, 5);
    CHECK(a == 0 && s.st == SKS_IDLE, "not live (a menu, a pause, a cut-scene): a press does nothing");
    SkStep(&s, 1.0f / 60, 1, 1, 0, 10, 5);
    Run(&s, 1.0f / 60, 200, 10, 5, 0, NULL);
    CHECK(s.st == SKS_ON, "on");
    for (i = 0; i < 60 * 60; ++i) SkStep(&s, 1.0f / 60, 0, 0, 0, 10, 5);
    CHECK(s.st == SKS_ON && s.held < 10, "a paused minute does not count against Duration (held %.2f)", s.held);
    SkReset(&s);
    SkStep(&s, 1.0f / 60, 1, 1, 0, 10, 5);
    for (i = 0; i < 4; ++i) SkStep(&s, 1.0f / 60, 1, 0, 0, 10, 5);
    {
        const float t = s.t;
        for (i = 0; i < 100; ++i) SkStep(&s, 1.0f / 60, 0, 0, 0, 10, 5);
        CHECK(s.t == t && s.st == SKS_IN, "the flash waits in a pause (t %.3f)", s.t);
    }
}

static void TestPressDuringFlash(void)
{
    SkState s;
    int a, i, all = 0;
    SkReset(&s);
    SkStep(&s, 1.0f / 60, 1, 1, 0, 0, 0);
    for (i = 0; i < 3; ++i) all |= SkStep(&s, 1.0f / 60, 1, 1, 0, 0, 0);
    CHECK(!(all & (SKA_PRESSED_OUT | SKA_STARTED)) && s.st == SKS_IN, "presses during the flash in are not queued");
    Run(&s, 1.0f / 60, 200, 0, 0, 0, NULL);
    CHECK(s.st == SKS_ON, "it still ends on");
    SkStep(&s, 1.0f / 60, 1, 1, 0, 0, 0);
    all = 0;
    for (i = 0; i < 200 && s.st == SKS_OUT; ++i) all |= SkStep(&s, 1.0f / 60, 1, 1, 0, 0, 0);
    CHECK((all & SKA_ENDED) && !(all & SKA_STARTED) && s.st == SKS_IDLE, "a press held through the flash out does not restart it");
    a = SkStep(&s, 1.0f / 60, 1, 1, 0, 0, 0);
    CHECK(a & SKA_STARTED, "the next press does");
}

static void TestForced(void)
{
    SkState s;
    int a;
    SkReset(&s);
    SkStep(&s, 1.0f / 60, 1, 1, 0, 30, 10);
    a = SkStep(&s, 1.0f / 60, 1, 0, 1, 30, 10);
    CHECK((a & SKA_FORCED) && (a & SKA_ENDED) && !(a & SKA_TO_USER) && s.st == SKS_IDLE,
          "forced before the switch: nothing to put back, no cooldown (a %d, %s)", a, kSkStateName[s.st]);
    SkStep(&s, 1.0f / 60, 1, 1, 0, 30, 10);
    Run(&s, 1.0f / 60, 200, 30, 10, 0, NULL);
    a = SkStep(&s, 1.0f / 60, 1, 0, 1, 30, 10);
    CHECK((a & SKA_TO_USER) && (a & SKA_FORCED) && s.st == SKS_COOL && !s.spirit, "forced while on: the Filter back, the cooldown");
    a = SkStep(&s, 1.0f / 60, 1, 0, 1, 30, 10);
    CHECK(a == 0 && s.st == SKS_COOL, "forcing an idle / cooling key does nothing");
    SkReset(&s);
    SkStep(&s, 1.0f / 60, 1, 1, 0, 30, 0);
    Run(&s, 1.0f / 60, 200, 30, 0, 0, NULL);
    a = SkStep(&s, 1.0f / 60, 1, 0, 1, 30, 0);
    CHECK((a & SKA_READY) && s.st == SKS_IDLE, "forced with Cooldown Off: ready at once");
    {   // forced in the flash out after the switch back: nothing more to put back
        SkReset(&s);
        SkStep(&s, 1.0f / 60, 1, 1, 0, 30, 5);
        Run(&s, 1.0f / 60, 200, 30, 5, 0, NULL);
        SkStep(&s, 1.0f / 60, 1, 1, 0, 30, 5);
        Run(&s, 1.0f / 60, 200, 30, 5, SKA_TO_USER, NULL);
        a = SkStep(&s, 1.0f / 60, 1, 0, 1, 30, 5);
        CHECK(!(a & SKA_TO_USER) && (a & SKA_ENDED) && s.st == SKS_COOL, "forced late in the flash out: the Filter is already back");
    }
}

// every frame rate (and hitches) gives the same switch time, end time and Duration (+- one frame)
static void TestRates(void)
{
    static const float kFps[6] = { 30, 60, 120, 144, 180, 240 };
    int k;
    for (k = 0; k < 6; ++k) {
        SkState s;
        const float dt = 1.0f / kFps[k];
        float t = 0, tSw = -1, tOn = -1, tOut = -1, tEnd = -1;
        int i, a;
        SkReset(&s);
        SkStep(&s, dt, 1, 1, 0, 10, 5);
        for (i = 0; i < 100000 && tEnd < 0; ++i) {
            a = SkStep(&s, dt, 1, 0, 0, 10, 5);
            t += dt;
            if ((a & SKA_TO_SPIRIT) && tSw < 0) tSw = t;
            if (s.st == SKS_ON && tOn < 0) tOn = t;
            if ((a & SKA_TIMED_OUT) && tOut < 0) tOut = t;
            if (a & SKA_ENDED) tEnd = t;
        }
        CHECK(fabsf(tSw - SK_T_RISE) <= dt + 1e-3f, "%g fps: the switch at %.3f s", kFps[k], tSw);
        CHECK(fabsf(tOn - SK_T_TOTAL) <= dt + 1e-3f, "%g fps: on at %.3f s", kFps[k], tOn);
        CHECK(fabsf(tOut - (SK_T_TOTAL + 10)) <= 2 * dt + 2e-3f, "%g fps: Duration ends at %.3f s", kFps[k], tOut);
        CHECK(fabsf(tEnd - (2 * SK_T_TOTAL + 10)) <= 3 * dt + 3e-3f, "%g fps: the flash out ends at %.3f s", kFps[k], tEnd);
    }
    {   // a 2 s hitch: one step of SK_DT_MAX at most, the switch is never skipped
        SkState s;
        int a;
        SkReset(&s);
        SkStep(&s, 1.0f / 60, 1, 1, 0, 10, 5);
        a = SkStep(&s, 2.0f, 1, 0, 0, 10, 5);
        CHECK(!(a & SKA_TO_SPIRIT) && fabsf(s.t - SK_DT_MAX) < 1e-5f, "a hitch steps SK_DT_MAX (t %.3f)", s.t);
        a = SkStep(&s, 2.0f, 1, 0, 0, 10, 5);
        CHECK((a & SKA_TO_SPIRIT) && s.spirit, "the next one reaches the switch");
        SkStep(&s, -5.0f, 1, 0, 0, 10, 5);
        SkStep(&s, (float)sqrt(-1.0), 1, 0, 0, 10, 5);
        CHECK(fabsf(s.t - 2 * SK_DT_MAX) < 1e-5f, "a negative or NaN step is no time");
    }
}

static void TestFlash(void)
{
    int ph, i;
    float u, rgb[3], prev = -1;
    CHECK(SkFlashA(0, 0, 0, 0, 0) == 0.0f, "no phase, no flash");
    CHECK(fabsf(SkFlashA(1, 1, 0, 0, 0) - SK_PEAK) < 1e-5f, "the peak in the middle");
    CHECK(SkFlashA(1, 1, 1, 0, 0) < SK_PEAK * 0.7f, "less in the corners (%.3f)", SkFlashA(1, 1, 1, 0, 0));
    for (i = 0; i <= 20; ++i) {
        const float a = SkFlashA(1, i / 20.0f, 0.3f, 0, 0);
        CHECK(a >= prev - 1e-6f && a >= 0 && a <= 1, "the rise never falls (%d: %.3f)", i, a);
        prev = a;
    }
    CHECK(fabsf(SkWash(2, 0, 0.3f) - SkWash(1, 1, 0.3f)) < 1e-5f, "no jump at the switch");
    CHECK(SkFlashA(2, 1, 0.5f, 0, 0) < 1e-4f && SkFlashA(2, 1, 0, 1, 2) < 1e-4f, "nothing left at the end");
    {   // the ring runs outward
        float best0 = 0, r0 = 0, best1 = 0, r1 = 0, r;
        for (r = 0; r <= 1.2f; r += 0.01f) {
            const float g0 = SkRing(2, 0.2f, r, 0.3f, 0), g1 = SkRing(2, 0.6f, r, 0.3f, 0);
            if (g0 > best0) best0 = g0, r0 = r;
            if (g1 > best1) best1 = g1, r1 = r;
        }
        CHECK(r1 > r0 + 0.2f && best1 < best0, "the ring runs out and fades (%.2f -> %.2f)", r0, r1);
    }
    for (ph = 1; ph <= 2; ++ph)
        for (u = 0; u <= 1.0001f; u += 0.05f)
            for (i = 0; i < 8; ++i) {
                const float a = SkFlashA(ph, u, i * 0.17f, i * 0.8f, u * 3);
                CHECK(a >= 0 && a <= 1, "opacity in range");
            }
    SkFlashRgb(1, 0, 1, SKL_NV, rgb);
    CHECK(rgb[1] == 1.0f && rgb[0] < 0.8f, "into Spirit from Night Vision: the flash starts phosphor green");
    SkFlashRgb(1, 1, 1, SKL_NV, rgb);
    CHECK(fabsf(rgb[0] - kSkGold[0]) < 1e-5f && fabsf(rgb[2] - kSkGold[2]) < 1e-5f, "... white-gold at the peak");
    SkFlashRgb(2, 1, 1, SKL_NV, rgb);
    CHECK(fabsf(rgb[2] - kSkLight[SKL_SPIRIT][2]) < 1e-5f, "... spirit blue as it falls into Spirit Vision");
    SkFlashRgb(1, 0, 0, SKL_THERMAL, rgb);
    CHECK(fabsf(rgb[2] - kSkLight[SKL_SPIRIT][2]) < 1e-5f, "out of Spirit: it starts spirit blue");
    SkFlashRgb(2, 1, 0, SKL_THERMAL, rgb);
    CHECK(fabsf(rgb[2] - kSkLight[SKL_THERMAL][2]) < 1e-5f, "... and ends white-hot over Thermal Vision");
    SkFlashRgb(2, 1, 0, 99, rgb);
    CHECK(fabsf(rgb[2] - kSkGold[2]) < 1e-5f, "an unknown look: white-gold");
    CHECK(SkMixA(2, 0, 1) == 1.0f && SkMixA(2, 1, 1) == 0.0f && SkMixA(2, 0.5f, 1) > 0.4f, "the drain: the plain world 1 -> 0");
    CHECK(SkMixA(1, 0.5f, 1) == 0 && SkMixA(2, 0.3f, 0) == 0, "no drain before the switch or on the way out");
    {
        SkState s;
        int in;
        SkReset(&s);
        CHECK(SkPhase(&s, &u, &in) == 0, "idle: no phase");
        SkStep(&s, 1.0f / 60, 1, 1, 0, 0, 0);
        SkStep(&s, 0.05f, 1, 0, 0, 0, 0);
        CHECK(SkPhase(&s, &u, &in) == 1 && in && u > 0.3f && u < 0.5f, "rising (u %.2f)", u);
        SkStep(&s, 0.1f, 1, 0, 0, 0, 0);
        CHECK(SkPhase(&s, &u, &in) == 2 && u > 0 && u < 0.2f, "falling (u %.2f)", u);
    }
}

static void TestChord(void)
{
    SkChord c;
    SkChordReset(&c);
    CHECK(!SkChordStep(&c, 1000, 1, 0), "one strafe: no chord");
    CHECK(SkChordStep(&c, 1100, 1, 1), "the other within 150 ms: the chord");
    CHECK(!SkChordStep(&c, 1120, 1, 1), "held: once");
    CHECK(!SkChordStep(&c, 1200, 0, 1) && !SkChordStep(&c, 1400, 1, 1), "one let go, pressed again 300 ms after the other: a strafe");
    SkChordStep(&c, 1500, 1, 0);
    CHECK(!SkChordStep(&c, 1600, 1, 1), "the left held since 1400, the right again at 1600: a strafe");
    SkChordStep(&c, 1650, 0, 0);
    CHECK(SkChordStep(&c, 1700, 1, 1), "both let go, both again: the chord again");
    SkChordStep(&c, 1700, 0, 0);
    SkChordReset(&c);
    SkChordStep(&c, 1000, 1, 0);
    CHECK(!SkChordStep(&c, 1300, 1, 1), "a slow second press is a strafe, not the chord");
    CHECK(!SkChordStep(&c, 1400, 1, 1), "and it does not fire later while both are held");
    SkChordStep(&c, 1500, 0, 0);
    CHECK(SkChordStep(&c, 1600, 1, 1), "both together from nothing");
    SkChordReset(&c);
    SkChordStep(&c, 100, 0, 1);
    CHECK(SkChordStep(&c, 240, 1, 1), "either first (right then left, 140 ms)");
    SkChordReset(&c);
    CHECK(!SkChordStep(&c, 4294967200UL, 1, 0) && SkChordStep(&c, 50, 1, 1), "across GetTickCount's wrap (146 ms): the chord");
    SkChordReset(&c);
    CHECK(!SkChordStep(&c, 4294967000UL, 1, 0) && !SkChordStep(&c, 50, 1, 1), "across the wrap, 346 ms: a strafe");
}

static void TestIni(void)
{
    int vk, known, k;
    char b[8];
    CHECK(SkKeyParse("G", 0, &vk) && vk == 'G', "G");
    CHECK(SkKeyParse("g", 0, &vk) && vk == 'G', "g");
    CHECK(SkKeyParse("F3", 0, &vk) && vk == 0x72, "F3");
    CHECK(SkKeyParse("F12", 0, &vk) && vk == 0x7B, "F12");
    CHECK(!SkKeyParse("F13", 'G', &vk) && vk == 'G', "F13: the default");
    CHECK(!SkKeyParse("F0", 'G', &vk) && vk == 'G', "F0: the default");
    CHECK(SkKeyParse("5", 0, &vk) && vk == '5', "5");
    CHECK(SkKeyParse("None", 'G', &vk) && vk == 0 && SkKeyParse("off", 'G', &vk) && vk == 0, "None / Off: no key");
    CHECK(!SkKeyParse("Space", 'G', &vk) && vk == 'G' && !SkKeyParse("", 'G', &vk) && !SkKeyParse(NULL, 'G', &vk), "others");
    CHECK(!SkKeyParse("GG", 'G', &vk) && !SkKeyParse("F1x", 'G', &vk), "no trailing letters");
    CHECK(!strcmp(SkKeyName('G', b, sizeof b), "G") && !strcmp(SkKeyName(0x7B, b, sizeof b), "F12") &&
          !strcmp(SkKeyName(0x70, b, sizeof b), "F1") && !strcmp(SkKeyName(0x10, b, sizeof b), ""), "names");
    for (vk = 0; vk < 256; ++vk) {
        int back;
        SkKeyName(vk, b, sizeof b);
        CHECK(strlen(b) <= 3, "a name of 3 characters at most (the Options line)");
        if (b[0]) CHECK(SkKeyParse(b, 0, &back) && back == vk, "the name reads back (%d %s)", vk, b);
    }
    CHECK(SkSecsParse("Off", kDur, 5, 3, &known) == 0 && known, "Off");
    CHECK(SkSecsParse("0", kDur, 5, 3, &known) == 0 && known, "0");
    for (k = 1; k < 5; ++k) {
        sprintf(b, "%d", kDur[k]);
        CHECK(SkSecsParse(b, kDur, 5, 3, &known) == k && known, "%s", b);
    }
    CHECK(SkSecsParse("25", kDur, 5, 3, &known) == 2 && !known, "25 -> 20 (the nearest; said)");
    CHECK(SkSecsParse("45", kDur, 5, 3, &known) == 3 && !known, "45 -> 30 (a tie goes to the first)");
    CHECK(SkSecsParse("9999", kDur, 5, 3, &known) == 4 && !known, "9999 -> 60");
    CHECK(SkSecsParse("30s", kDur, 5, 1, &known) == 3 && known, "30s");
    CHECK(SkSecsParse("abc", kDur, 5, 3, &known) == 3 && !known, "a word: the default");
    CHECK(SkSecsParse("-5", kCool, 5, 2, &known) == 2 && !known, "negative: the default");
    CHECK(SkSecsParse("5", kCool, 5, 2, &known) == 1 && known, "Cooldown 5");
    {
        const int keys[4] = { 0x11, 0x22, 0, 0x22 };
        CHECK(SkKeyBound(0x22, keys, 4) == 1 && SkKeyBound(0x30, keys, 4) == -1 && SkKeyBound(0, keys, 4) == -1, "bound keys");
    }
}

// v3.80 E1: Toggle Vision (the parse table, the target of each value, the messages, the flash light of each vision)
static void TestVision(void)
{
    static const struct { const char *in; int v, known; } kT[] = {
        { "Off", SKV_OFF, 1 }, { "off", SKV_OFF, 1 }, { "OFF", SKV_OFF, 1 }, { "0", SKV_OFF, 1 },
        { "On", SKV_SPIRIT, 1 }, { "on", SKV_SPIRIT, 1 }, { "ON", SKV_SPIRIT, 1 }, { "1", SKV_SPIRIT, 1 },
        { "Night Vision", SKV_NV, 1 }, { "night vision", SKV_NV, 1 }, { "NIGHT VISION", SKV_NV, 1 },
        { "Night Vision Mono", SKV_MONO, 1 }, { "night vision mono", SKV_MONO, 1 }, { "Night Mono", SKV_MONO, 1 },
        { "Thermal", SKV_THERMAL, 1 }, { "THERMAL", SKV_THERMAL, 1 }, { "Thermal Vision", SKV_THERMAL, 1 },
        { "Spirit Vision", SKV_SPIRIT, 1 }, { "spirit vision", SKV_SPIRIT, 1 }, { "  Thermal", SKV_THERMAL, 1 },
        { "2", SKV_OFF, 0 }, { "Spirit", SKV_OFF, 0 }, { "Night", SKV_OFF, 0 }, { "", SKV_OFF, 0 }, { "Yes", SKV_OFF, 0 },
    };
    int i, known, v;
    char b[48], src[1 << 16];
    FILE *f;
    for (i = 0; i < (int)(sizeof kT / sizeof kT[0]); ++i) {
        v = SkVisionParse(kT[i].in, &known);
        CHECK(v == kT[i].v && known == kT[i].known, "parse \"%s\": %d known %d (want %d known %d)", kT[i].in, v, known, kT[i].v, kT[i].known);
    }
    CHECK(SkVisionParse(NULL, &known) == SKV_OFF && !known, "NULL: Off");
    for (i = 0; i < SKV_N; ++i) {  // every written word and every screen word reads back as itself
        CHECK(SkVisionParse(kSkSetIni[i], &known) == i && known, "ini word %s reads back", kSkSetIni[i]);
        CHECK(SkVisionParse(kSkShow[i], &known) == i && known, "screen word %s reads back", kSkShow[i]);
    }
    CHECK(SKV_N == 6 && SKV_IR == 5 && !strcmp(kSkSetIni[SKV_MONO], "Night Vision Mono") && !strcmp(kSkSetIni[SKV_THERMAL], "Thermal") &&
          !strcmp(kSkSetIni[SKV_IR], "Infrared Vision"), "the ini words are the Filter row's (v3.81 E1: + Infrared Vision = 5)");
    CHECK(SkVisionParse("Infrared Vision", &known) == SKV_IR && known && SkVisionParse("infrared vision", &known) == SKV_IR && known &&
          SkVisionParse("Infrared Film", &known) == SKV_OFF && !known, "v3.81 E1: Infrared Vision parses (the old v3.80 words never stored it: Off)");
    // the target of each value (screenfx.inc's enum: FXF_NONE, CRT, VIVID, SEPIA, OLDFILM, NV, NVMONO, THERMAL, GHOST)
    CHECK(SkTargetOf(SKV_OFF) == 0 && SkTargetOf(SKV_NV) == 5 && SkTargetOf(SKV_MONO) == 6 && SkTargetOf(SKV_THERMAL) == 7 &&
          SkTargetOf(SKV_SPIRIT) == 8 && SkTargetOf(SKV_IR) == 11 && SkTargetOf(-1) == 0 && SkTargetOf(SKV_N) == 0, "target per value");
    f = fopen("../src/screenfx.inc", "rb");
    CHECK(f != NULL, "../src/screenfx.inc readable (run from test\\)");
    if (f) {
        size_t n = fread(src, 1, sizeof src - 1, f);
        const char *e;
        src[n] = 0;
        fclose(f);
        e = strstr(src, "enum { FXF_NONE, FXF_CRT, FXF_VIVID, FXF_SEPIA, FXF_OLDFILM, FXF_NV, FXF_NVMONO, FXF_THERMAL, FXF_GHOST,");
        CHECK(e != NULL, "screenfx.inc's FXF enum has the four specials at 5 .. 8 (the code asserts it too)");
    }
    for (i = 1; i < SKV_N; ++i) CHECK(SkVisionLook(i) == (i == SKV_NV ? SKL_NV : i == SKV_MONO ? SKL_MONO : i == SKV_THERMAL ? SKL_THERMAL : i == SKV_IR ? SKL_IR : SKL_SPIRIT), "look %d", i);
    CHECK(SkVisionLook(SKV_OFF) == SKL_PLAIN, "Off: plain look");
    // the messages
    SkRestText(b, sizeof b, 7);
    CHECK(!strcmp(b, "The vision rests: 7 s"), "rest text (%s)", b);
    SkRestText(b, sizeof b, 0);
    CHECK(!strcmp(b, "The vision rests: 1 s"), "rest text never below 1 s (%s)", b);
    SkRestText(b, sizeof b, 60);
    CHECK(!strcmp(b, "The vision rests: 60 s") && strstr(b, "Spirit") == NULL, "rest text is general (%s)", b);
    for (i = 1; i < SKV_N; ++i) {
        char want[48];
        SkOwnText(b, sizeof b, i);
        sprintf(want, "%s is your Filter", kSkShow[i]);
        CHECK(!strcmp(b, want) && strlen(b) < 40, "refusal text: %s", b);
    }
    SkOwnText(b, sizeof b, SKV_SPIRIT);
    CHECK(!strcmp(b, "Spirit Vision is your Filter"), "the Spirit Vision refusal keeps its words");
    SkOwnText(b, 8, SKV_THERMAL);
    CHECK(b[7] == 0, "a short buffer is terminated");
    // the flash's light follows the chosen vision (out of the user's look at the peak, into the vision's as it falls)
    for (i = 1; i < SKV_N; ++i) {
        float rgb[3];
        const int vl = SkVisionLook(i);
        SkFlashRgbV(2, 1, 1, SKL_PLAIN, vl, rgb);
        CHECK(fabsf(rgb[0] - kSkLight[vl][0]) < 1e-5f && fabsf(rgb[2] - kSkLight[vl][2]) < 1e-5f, "into vision %d: the flash ends in its light", i);
        SkFlashRgbV(1, 0, 0, SKL_PLAIN, vl, rgb);
        CHECK(fabsf(rgb[1] - kSkLight[vl][1]) < 1e-5f, "out of vision %d: the flash starts in its light", i);
        SkFlashRgbV(2, 1, 0, SKL_NV, vl, rgb);
        CHECK(fabsf(rgb[1] - kSkLight[SKL_NV][1]) < 1e-5f, "out of vision %d: it ends in the user's look", i);
    }
    {   // SkFlashRgb stays the Spirit Vision case
        float a[3], c[3];
        SkFlashRgb(2, 0.4f, 1, SKL_THERMAL, a);
        SkFlashRgbV(2, 0.4f, 1, SKL_THERMAL, SKL_SPIRIT, c);
        CHECK(a[0] == c[0] && a[1] == c[1] && a[2] == c[2], "SkFlashRgb is SkFlashRgbV with Spirit Vision");
    }
    {   // the cycle is the same for every vision: the switch at the peak, the Filter back, a cooldown (the state machine knows no target)
        SkState s;
        int a, fr, sw = 0;
        SkReset(&s);
        SkStep(&s, 1.0f / 60, 1, 1, 0, 10, 5);
        a = Run(&s, 1.0f / 60, 100, 10, 5, SKA_TO_SPIRIT, &fr);
        sw = (a & SKA_TO_SPIRIT) != 0;
        CHECK(sw && s.spirit, "the switch comes at the flash's peak for any vision");
        a = SkStep(&s, 0, 1, 0, 1, 10, 5);
        CHECK((a & SKA_FORCED) && (a & SKA_TO_USER) && s.st == SKS_COOL, "a forced end (a Filter change) puts the Filter back and starts the cooldown");
    }
}

// the numbers of one transition for the mock-up: per frame at 30 fps, the phase, u, in, the drain and a radial profile
static void Dump(void)
{
    SkState s;
    int i, f, look;
    printf("# spiritkey_sim.h dump: SK_T_RISE %g SK_T_FALL %g SK_PEAK %g\n", SK_T_RISE, SK_T_FALL, SK_PEAK);
    for (look = 0; look < SKL_N; ++look) {
        float c[3];
        SkFlashRgb(1, 0, 1, look, c);
        printf("light %d %.4f %.4f %.4f\n", look, c[0], c[1], c[2]);
    }
    for (i = 0; i < 2; ++i) {
        SkReset(&s);
        if (i == 1) {
            SkStep(&s, 1.0f / 30, 1, 1, 0, 0, 0);
            Run(&s, 1.0f / 30, 100, 0, 0, 0, NULL);
        }
        SkStep(&s, 1.0f / 30, 1, 1, 0, 0, 0);
        for (f = 0; f < 40; ++f) {
            float u, rgb[3];
            int in, ph = SkPhase(&s, &u, &in), k;
            printf("frame %d %d %d %.4f %d %.4f", i, f, ph, u, s.spirit, SkMixA(ph, u, in));
            for (k = 0; k < SKL_N; ++k) {
                SkFlashRgb(ph, u, in, k, rgb);
                printf(" %.4f %.4f %.4f", rgb[0], rgb[1], rgb[2]);
            }
            for (k = 0; k <= 12; ++k) printf(" %.4f", SkWash(ph, u, k / 10.0f));
            for (k = 0; k <= 12; ++k) printf(" %.4f", SkRing(ph, u, k / 10.0f, 0.0f, f / 30.0f) / (1.0f - SK_SHIMMER + SK_SHIMMER * sinf(9.0f * f / 30.0f)));
            printf("\n");
            SkStep(&s, 1.0f / 30, 1, 0, 0, 0, 0);
            if (!SkActive(&s)) break;
        }
    }
}

int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "--dump")) {
        Dump();
        return 0;
    }
    TestCycle();
    TestDuration();
    TestLive();
    TestPressDuringFlash();
    TestForced();
    TestRates();
    TestFlash();
    TestChord();
    TestIni();
    TestVision();
    printf("spiritkey_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
