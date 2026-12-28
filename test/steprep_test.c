// v3.81 G2: native test of src\steprep_sim.h (test\build_steprep_test.cmd): the held-key repeat of the Options number rows.
// Checks: the set of repeat rows (every kRepRows id is a plain value row of the plan, unique, and the set is the one pinned
// below: the number rows by name; the generator tools\gen_reprows.py --check pins the words), the timing (the weight rows'
// 400 ms / 8 a second / 16 a second, the same walk at 30 / 60 / 120 / 180 fps), the clamp at both ends (no wrap, one buzzer,
// nothing more until the key is let go), a press, a new row / a gap starting the hold again.
// Usage: out\steprep_test.exe
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/steprep_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// the pinned set (plan page id / row name): the rows whose words are numbers or percentages
static const char *const kPinned[][2] = {
    { "controls", "World FOV" }, { "controls", "Room 302 FOV" }, { "room302", "Look Down" }, { "room302", "Look Up" },
    { "room302", "Look Smoothing" }, { "henrybody", "Eye Height" }, { "henrybody", "Camera Ahead" }, { "henrybody", "Body Down" },
    { "henrybody", "Near Clip" }, { "eileenbody", "Eye Height" }, { "eileenbody", "Camera Ahead" },
    { "eileenbody", "Camera Feel" },  /* v3.94.0 MENU */ { "eileenbody", "Arm Reach Near" }, { "eileenbody", "Arm Reach Delay" },  /* v3.98.0 JOIN */ { "sound", "Stereo Width" }, { "setup", "Vision Duration" }, { "setup", "Vision Cooldown" },
    { "shadows", "Darkness" },
    { "healthbars", "Opacity" },  // v3.83 HB
    { "hud", "Size" }, { "hud", "Opacity" },  // v3.86 U6
    { "steering", "Mouse Sensitivity" },  // v3.84 MG1: gen_reprows.py lists it (20 number values); MC said "not in the list" before the generator ran
};
// rows that must keep StepValue's wrap (named lists and toggles)
static const char *const kWrap[][2] = {
    { "effects", "Filter" }, { "effects", "Bloom" }, { "dof", "Fog" }, { "dof", "Fog Colour" }, { "interface", "Menu Font" },
    { "display", "Resolution" }, { "display", "Aspect Ratio" }, { "subtitles", "Colour" }, { "gameplay", "Blood Colour" },
    { "effects", "Toggle Vision" }, { "drops", "Rarity" },
};

static int SrcOf(const char *pp, const char *pn)  // the OLS_* of the plan row (OLK_VALUE rows), -1 = none
{
    int lp, i, found = -1;
    for (lp = 0; lp < LP_MAX; ++lp) {
        const OlRowDef *r = kOlPage[lp].rows;
        if (!r) continue;
        for (i = 0; r[i].kind != OLK_END && i < 40; ++i)
            if (r[i].kind == OLK_VALUE && r[i].pp && r[i].pn && !strcmp(r[i].pp, pp) && !strcmp(r[i].pn, pn)) found = r[i].src;
    }
    return found;
}

static void TestSet(void)
{
    int i, j;
    CHECK(REP_ROWS_N == (int)(sizeof kPinned / sizeof kPinned[0]), "the repeat set has %d rows, pinned %d", REP_ROWS_N, (int)(sizeof kPinned / sizeof kPinned[0]));
    for (i = 0; i < REP_ROWS_N; ++i) {
        CHECK(kRepRows[i] > OLS_NONE && kRepRows[i] < OLS_N, "id %d out of range", kRepRows[i]);
        for (j = 0; j < i; ++j) CHECK(kRepRows[i] != kRepRows[j], "id %d twice", kRepRows[i]);
    }
    for (i = 0; i < (int)(sizeof kPinned / sizeof kPinned[0]); ++i) {
        const int s = SrcOf(kPinned[i][0], kPinned[i][1]);
        CHECK(s > 0, "%s > %s: no plain value row", kPinned[i][0], kPinned[i][1]);
        CHECK(s > 0 && SrIsRepSrc(s), "%s > %s is not a repeat row", kPinned[i][0], kPinned[i][1]);
    }
    for (i = 0; i < (int)(sizeof kWrap / sizeof kWrap[0]); ++i) {
        const int s = SrcOf(kWrap[i][0], kWrap[i][1]);
        CHECK(s < 0 || !SrIsRepSrc(s), "%s > %s must keep its wrap", kWrap[i][0], kWrap[i][1]);
    }
    CHECK(!SrIsRepSrc(OLS_NONE) && !SrIsRepSrc(OLS_FILTER) && !SrIsRepSrc(OLS_ASPECT) && !SrIsRepSrc(OLS_BLOOM), "named rows are not repeat rows");
}

static void TestTiming(void)
{
    static const int kFps[] = { 30, 60, 120, 180 };
    unsigned ms;
    int f;
    // v3.83 RZ: the clock is holdrep_sim.h's (tested in holdrep_test.c); here: the list row's step in its own unit
    CHECK(HrDue(0, 100) == 1 && HrDue(399, 100) == 1 && HrDue(400, 100) == 2, "phase edges");
    CHECK(SrStepMilli(100) == 1000 && SrStepMilli(1000) == 100 && SrStepMilli(12) == 8333 && SrStepMilli(100000) == 1, "a list row's step in thousandths of a percent of its range");
    for (ms = 1; ms < 20000; ms += 7) CHECK(HrDue(ms, 100) >= HrDue(ms - 1, 100), "steps due never fall (%u ms)", ms);
    for (f = 0; f < 4; ++f) {
        SrHold h;
        int v = 0, b, t = 0, last = 0;
        const unsigned dt = 1000u / (unsigned)kFps[f];
        unsigned now = 5000, at400 = 0, heldEnd = 0;
        memset(&h, 0, sizeof h);
        for (;; now += dt) {
            const unsigned held = now - 5000;
            int nv = SrStep(&h, 7, v, 1000, 1, 0, now, &b);
            if (nv >= 0) v = nv;
            if (!at400 && held >= 400) at400 = (unsigned)v;
            heldEnd = held;
            if (held >= 3000) break;
            last = held;
        }
        (void)t;
        CHECK(at400 == 2 || at400 == 1, "%d fps: at 400 ms the value is %u (first repeat)", kFps[f], at400);
        // 3 s of hold: SrSteps(3000 - dt .. 3000) - 1 steps from 0, whatever the frame rate
        CHECK(v == (int)HrDue(heldEnd, SrStepMilli(1000)), "%d fps: after %u ms v = %d, want %u", kFps[f], heldEnd, v, HrDue(heldEnd, SrStepMilli(1000)));
        (void)last;
    }
}

static void TestClamp(void)
{
    SrHold h;
    int b, nv, now = 1000;
    memset(&h, 0, sizeof h);
    // the top end: a hold stops there, one buzzer, nothing until it is let go
    nv = SrStep(&h, 1, 8, 10, 1, 1, (unsigned)now, &b);
    CHECK(nv == 9 && !b, "step to the last value");
    now += 16;
    nv = SrStep(&h, 1, 9, 10, 1, 0, (unsigned)now, &b);
    CHECK(nv == -1 && b == 0, "held at the end before the repeat: nothing yet");
    now += 600;
    nv = SrStep(&h, 1, 9, 10, 1, 0, (unsigned)now, &b);
    CHECK(nv == -1 && b == 1, "the repeat meets the end: the buzzer, no wrap (nv %d buzz %d)", nv, b);
    now += 16;
    nv = SrStep(&h, 1, 9, 10, 1, 0, (unsigned)now, &b);
    CHECK(nv == -1 && b == 0, "still held: silent");
    {
        int k, quiet = 1;
        for (k = 0; k < 125; ++k) {
            now += 16;
            nv = SrStep(&h, 1, 9, 10, 1, 0, (unsigned)now, &b);
            if (nv != -1 || b) quiet = 0;
        }
        CHECK(quiet, "still held for 2 s: no wrap, silent");
    }
    now += 16;
    nv = SrStep(&h, 1, 9, 10, 0, 0, (unsigned)now, &b);
    CHECK(nv == -1 && b == 0, "released");
    now += 16;
    nv = SrStep(&h, 1, 9, 10, 0, 1, (unsigned)now, &b);
    CHECK(nv == -1 && b == 1, "a press at the end: the buzzer, no wrap");
    now += 16;
    nv = SrStep(&h, 1, 9, 10, -1, -1, (unsigned)now, &b);
    CHECK(nv == 8 && !b, "the other way works at once");
    // the bottom end
    memset(&h, 0, sizeof h);
    now = 9000;
    nv = SrStep(&h, 2, 0, 10, 0, -1, (unsigned)now, &b);
    CHECK(nv == -1 && b == 1, "a press left of the first value: no wrap");
    nv = SrStep(&h, 2, 1, 10, 0, -1, (unsigned)(now += 16), &b);
    CHECK(nv == 0, "press to the first value");
    // a fast hold never passes an end: from 3 up to the end in a few seconds, always in range
    memset(&h, 0, sizeof h);
    {
        int v = 3, t, hit = 0;
        for (t = 0; t < 400; ++t) {
            nv = SrStep(&h, 3, v, 14, 1, 0, (unsigned)(20000 + 16 * t), &b);
            if (nv >= 0) v = nv;
            CHECK(v >= 0 && v <= 13, "value %d out of range", v);
            if (v == 13) hit = 1;
        }
        CHECK(hit && v == 13, "a 6 s hold ends on the last value (v %d)", v);
    }
    CHECK(SrStep(&h, 3, 0, 1, 1, 1, 50000, &b) == -1, "a one-value row has nothing to step");
}

static void TestRestart(void)
{
    SrHold h;
    int b, nv;
    memset(&h, 0, sizeof h);
    nv = SrStep(&h, 5, 0, 20, 1, 0, 1000, &b);
    CHECK(nv == 1, "first step of a hold");
    nv = SrStep(&h, 5, 1, 20, 1, 0, 1100, &b);
    CHECK(nv == -1, "100 ms in: no repeat yet");
    nv = SrStep(&h, 5, 1, 20, 1, 0, 1420, &b);
    CHECK(nv == 2, "420 ms: the first repeat (%d)", nv);
    // another row: a new hold (the first call steps once at once)
    nv = SrStep(&h, 6, 5, 20, 1, 0, 1436, &b);
    CHECK(nv == 6, "another row starts its own hold (%d)", nv);
    // the cursor was elsewhere for a while: a new hold
    nv = SrStep(&h, 6, 6, 20, 1, 0, 3000, &b);
    CHECK(nv == 7, "after a gap the hold starts again (%d)", nv);
    // the direction changes: a new hold that way
    nv = SrStep(&h, 6, 7, 20, -1, -1, 3016, &b);
    CHECK(nv == 6, "left after right (%d)", nv);
}

int main(void)
{
    TestSet();
    TestTiming();
    TestClamp();
    TestRestart();
    printf("%d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
