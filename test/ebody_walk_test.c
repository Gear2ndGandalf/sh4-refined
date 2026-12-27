// v3.94.0 WALK: native test of src\ebody_walk_sim.h and src\ebody_walk.inc (Eileen's first-person body in Room 302: standing,
// the start of the walk, the walk, steps back and aside, the held arms) over a stand-in for the game (ebody_walk_game.h).
// Part 1: the pure numbers. Part 2: visits at 30, 60 and 180 ticks a second, healthy and injured: which game calls on which
// tick (the expected lines are those of Playable Eileen v1.41 on the same visits: staging, parity_WALK), and that her feet
// stay planted: clip frames x stride = ground. Part 3: the held arms. "ebody_walk_test print" prints the visits' lines.
// Build and run: test\build_ebody_walk_test.cmd (x86 /O2, as build.cmd).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "ebody_walk_game.h"
static int g_n, g_fail, g_print;
static void Bad(int line, const char *f, ...)
{
    va_list a;
    if (++g_fail >= 40) return;
    printf("FAIL %d: ", line), va_start(a, f), vprintf(f, a), va_end(a), printf("\n");
}
#define CHECK(c, ...) (++g_n, (c) ? (void)0 : Bad(__LINE__, __VA_ARGS__))
static int Eq(float a, float b) { return fabsf(a - b) <= 1e-4f; }

static void TestNumbers(void)
{
    static const float kW[5] = { 0, .25f, .5f, .75f, 1 }, kH[5] = { 11.00f, 12.98f, 14.84f, 16.69f, 18.50f }, kI[5] = { 7.94f, 9.54f, 10.53f, 11.98f, 13.6f };
    int i, d;
    for (i = 0; i < 5; ++i) {
        CHECK(Eq(EwStride(0, kW[i]), kH[i]) && Eq(EwStride(1, kW[i]), kI[i]), "strides at w %g", kW[i]);
        CHECK(Eq(EwMixFor(0, kH[i] * 0.9f), kW[i]) && Eq(EwMixFor(1, kI[i] * 0.9f), kW[i]), "the run weight at %g", kH[i] * 0.9f);
    }
    CHECK(Eq(EwStride(0, 0.125f), 11.99f) && EwMixFor(0, 40.0f) == 1.0f && EwMixFor(1, 0.0f) == 0.0f, "between the points and past the ends");
    CHECK(Eq(EwCadence(1, 9.9f, 11), 0.9f) && EwCadence(1, 0, 11) == 0.05f && EwCadence(2, 40, 11) == 3.0f && Eq(EwCadence(0.5f, 9.9f, 11), 0.45f), "the cadence and its ends");
    for (d = -180; d < 180; d += 1) {  // from each direction in force: 45 degrees to a side, 10 more to leave it
        const float a = (float)d + 0.5f, f = cosf(a / 57.29578f), s = sinf(a / 57.29578f), aa = fabsf(a);
        const int fresh = aa <= 45 ? EWD_FWD : aa >= 135 ? EWD_BACK : a < 0 ? EWD_LEFT : EWD_RIGHT;
        CHECK(EwDirOf(f, s, 1, EWD_FWD) == (aa < 55 ? EWD_FWD : fresh), "from ahead at %g", a);
        CHECK(EwDirOf(f, s, 1, EWD_BACK) == (aa > 125 ? EWD_BACK : fresh), "from back at %g", a);
        CHECK(EwDirOf(f, s, 1, EWD_LEFT) == (a < -35 && a > -145 ? EWD_LEFT : fresh), "from left at %g", a);
        CHECK(EwDirOf(f, s, 1, EWD_RIGHT) == (a > 35 && a < 145 ? EWD_RIGHT : fresh), "from right at %g", a);
    }
    CHECK(EwDirOf(-1, 0, 0.4f, EWD_LEFT) == EWD_LEFT, "too little travel to tell");
    CHECK(EwStartFrame(0) == 0 && Eq(EwStartFrame(1.068f), 7) && Eq(EwStartFrame(5.8215f), 17.5f) && Eq(EwStartFrame(11.375f), 24) && EwStartFrame(50) == 24, "the start clip's frames");
    CHECK(Eq(EwStartStep(1.068f, 24, 6, 1), 1) && Eq(EwStartStep(11, 24, 2, 0.5f), 1.5f) && Eq(EwStartStep(0, 24, 2, 0.5f), 0.025f), "the start clip's step and its ends");
    CHECK(EwBackTime(256, 0.5f, 24) == 128 && EwBackTime(100, 1, 24) == 24 * 256 - 156 && EwBackTime(0, 0, 24) == 0, "the walk backwards");
    CHECK(EwSideTurn(5) == 19 && EwSideTurn(0) == 0 && EwSideTurn(23.5f) == 0.5f && Eq(EwSideNext(23, 2.5f), 1.5f), "the side step's turn and wrap");
    CHECK(EwSideTime(EWD_LEFT, 5) == 5 * 256 && EwSideTime(EWD_RIGHT, 5) == 30 * 256 && EwSideTime(EWD_LEFT, 23.99f) < 24 * 256 && EwSideTime(EWD_RIGHT, 23.99f) < 49 * 256, "the side step's halves");
    CHECK(Eq(EwArmEase(0, 1, 1 / 30.0f), 0.340758f) && Eq(EwArmEase(1, 0, 1 / 30.0f), 0.800737f), "the arms' ease %f %f", EwArmEase(0, 1, 1 / 30.0f), EwArmEase(1, 0, 1 / 30.0f));
}

// ---------------------------------------------------------------- visits
static char g_line[2048];
static int g_at, g_inj;
static float g_ground, g_frames;  // travel and clip frames of the last leg after its first half second
static void Begin(int bank, int fps)
{
    GM_FPS = fps;
    GmBank(bank), g_inj = bank == GMB_INJURED || bank == GMB_INJURED_WIDE;
    GmBody(), EwReset();
    memset(&g_hy, 0, sizeof g_hy), g_hy.still = 1000;
    g_ey[EYK_PLAYBACK] = 1, g_ey[EYK_SIDESTEP] = 1, g_gmRefuse = 0;
    g_line[0] = 0, g_at = 0;
}
static int GmPhase(void) { return GM_I(GM_ANIM(GM_I(GM_P, 0x3C4) == 1 ? 1 : 0), 0x34); }
static int GmLen(void) { return *(short *)(GM_PTR(GM_ANIM(GM_I(GM_P, 0x3C4) == 1 ? 1 : 0), 0) + 4) << 8; }
static void Go(float sec, float f, float s, float inF, float inS, int inOk)
{
    GmIn in = { 0.7f, 0, 0, 0, 0, 0 };
    int n = sec < 0 ? (int)-sec : (int)(sec * (float)GM_FPS + 0.5f), i, k, t0;
    in.f = f, in.s = s, in.inF = inF, in.inS = inS, in.inOk = inOk;
    g_ground = g_frames = 0;
    for (i = 0; i < n; ++i) {
        int adv;
        GmEnv(&in, g_inj), GmMove(&in);
        g_gmN = 0, ++g_at, t0 = GmPhase();
        GmOurTick(&in);
        for (k = 0; k < g_gmN; ++k) {  // the calls that change something: S state, V state.variant, M mix, B blend
            const GmCall *c = &g_gmLog[k];
            char b[64] = "";
            static int st, va;  // the last mix (a repeated one sets only the weight)
            if (c->fn == 0x52E740) sprintf_s(b, sizeof b, " %d:S%d%s", g_at, c->a, c->a == 6 && c->row6 == 0xF0DFF20Au || c->a == 13 && c->row13 == 0xF0DFF20Au ? "w" : ""), st = 0;
            if (c->fn == 0x52E770) sprintf_s(b, sizeof b, " %d:V%d.%d", g_at, c->a, c->b), st = 0;
            if (c->fn == 0x52E7A0 && (c->a != st || c->b != va)) sprintf_s(b, sizeof b, " %d:M%d.%d", g_at, c->a, c->b), st = c->a, va = c->b;
            if (c->fn == 0x55BB40) sprintf_s(b, sizeof b, " B%.2f", c->f);
            strcat_s(g_line, sizeof g_line, b);
        }
        CHECK(*(DWORD *)(GM_ROW + 6 * 16) == 0xF006F20Au && *(DWORD *)(GM_ROW + 13 * 16) == 0xF01AF20Au, "the table's clips are back (tick %d)", g_at);
        GmSpeedTick(GM_P);
        adv = GmPhase() - t0;
        if (i > n / 2) {
            const int len = GmLen() == 49 * 256 ? 24 * 256 : GmLen();
            while (adv < -len / 2) adv += len;
            while (adv > len / 2) adv -= len;
            g_frames += (float)adv / 256.0f, g_ground += sqrtf(f * f + s * s) * HyRateK(GM_FPS);
        }
    }
}
static void Stop(void) { Go(1, 0, 0, 0, 0, 1); }
static void Is(const char *what, const char *at30, const char *at60, const char *at180)
{
    const char *want = GM_FPS == 30 ? at30 : GM_FPS == 60 ? at60 : at180;
    if (g_print) printf("LINE|%s|%d|%s\n", what, GM_FPS, g_line);
    else CHECK(!strcmp(g_line, want), "%s at %d:\n  got %s\n want %s", what, GM_FPS, g_line, want);
    g_line[0] = 0, g_at = 0;
}
static void Feet(const char *what, float stride)  // planted: clip frames x stride = ground, within 3 % (the clip time is cut to 1/256 frames each tick)
{
    const float g = fabsf(g_frames) * stride;
    CHECK(g_ground > 0 && fabsf(g - g_ground) < 0.03f * g_ground, "%s at %d, %s: her feet go %.1f, she %.1f", what, GM_FPS, g_inj ? "injured" : "healthy", g, g_ground);
}
static void TestVisits(void)
{
    static const int kFps[3] = { 30, 60, 180 };
    int i;
    for (i = 0; i < 3; ++i) {
        Begin(GMB_HEALTHY, kFps[i]);
        Stop(), Is("standing", "", "", "");
        Go(2, 8.4f, 0, 1, 0, 1), Feet("the walk", 11), Stop(), Is("ahead, then standing", " 1:M2.5 15:M1.4 63:S0", " 1:M2.5 30:M1.4 123:S0", " 1:M2.5 90:M1.4 363:S0");
        Go(1.5f, 13, 0, 1, 0, 1), CHECK(Eq(g_ew.w, 0.446838f) && Eq(g_ew.cadence, 0.9f), "fast: the run mixed in, %f %f", g_ew.w, g_ew.cadence), Stop(), Is("fast", " 1:M2.5 10:M1.4 48:S0", " 1:M2.5 20:M1.4 93:S0", " 1:M2.5 58:M1.4 273:S0");
        Go(2, 0, -8.4f, 0, -.8f, 1), Feet("left", 6.25f), Go(1, 0, 8.4f, 0, .8f, 1), Feet("right", 6.25f), Stop(), Is("left, right", " 1:S6w B0.25 61:S13w B0.25 93:S0 B0.25",
           " 1:S6w B0.25 121:S13w B0.25 183:S0 B0.25",
           " 1:S6w B0.25 361:S13w B0.25 543:S0 B0.25");
        Go(2, -8.4f, 0, -.8f, 0, 1), Feet("back", 8.25f), Go(.5f, 8.4f, 0, 1, 0, 1), Stop(), Is("back, then ahead", " 1:S3 B0.25 61:M1.4 B0.25 78:S0",
           " 1:S3 B0.25 121:M1.4 B0.25 153:S0",
           " 1:S3 B0.25 361:M1.4 B0.25 453:S0");
        Go(1, 0, -4, 1, -.2f, 1), Stop(), Is("ahead into a wall, sliding left: still the walk", " 1:M1.4 B0.15 33:S0", " 1:M1.4 B0.15 63:S0", " 1:M1.4 B0.15 183:S0");
        Go(1, 0, 0, 0, -.8f, 1), CHECK(g_ew.armBoth && g_ew.armW > .99f, "both arms held"), Stop(), Is("the stick to the left, a wall", " 1:S6w B0.25 31:S0 B0.25",
           " 1:S6w B0.25 61:S0 B0.25",
           " 1:S6w B0.25 181:S0 B0.25");
        Go(1, -8.4f, 0, 1, 0, 0), Stop(), Is("no input of this tick: the travel decides", " 1:S3 B0.25 33:S0 B0.25",
           " 1:S3 B0.25 63:S0 B0.25",
           " 1:S3 B0.25 183:S0 B0.25");
        Go(-1, 8.4f, 0, 0, 0, 1), Stop(), Is("one step", " 1:M2.5 4:S0", " 1:M2.5 4:S0", " 1:M2.5 4:S0");
        g_ey[EYK_SIDESTEP] = 0;
        Go(2, 0, 8.4f, 0, .8f, 1), Feet("right, the stance's", 4.14f), Stop(), Is("right, the row Off", " 1:S13 B0.25 63:S0 B0.25",
           " 1:S13 B0.25 123:S0 B0.25",
           " 1:S13 B0.25 363:S0 B0.25");

        Begin(GMB_INJURED, kFps[i]);
        Go(2, 6, 0, 1, 0, 1), Feet("the walk", 7.94f), Stop(), Is("injured: ahead, no start clip", " 1:M1.4 B0.15 63:S0", " 1:M1.4 B0.15 123:S0", " 1:M1.4 B0.15 363:S0");
        Go(2, 0, 6, 0, .8f, 1), Feet("right", 4.81f), CHECK(!g_ew.armBoth && g_ew.armW > .99f, "the right arm only"), Go(2, -6, 0, -.8f, 0, 1), Feet("back", 7.29f), Stop(), Is("injured: right, back", " 1:V0.10 B0.25 61:V0.8 B0.25 123:V0.0 B0.25",
           " 1:V0.10 B0.25 121:V0.8 B0.25 243:V0.0 B0.25",
           " 1:V0.10 B0.25 361:V0.8 B0.25 723:V0.0 B0.25");
        Begin(GMB_INJURED_WIDE, kFps[i]);
        Go(2, 0, 6, 0, .8f, 1), Feet("right, her own", 6.25f), CHECK(!g_ew.armBoth && g_ew.armW > .99f, "the right arm only"), Stop(), Is("injured with the wide step", " 1:S13w B0.25 63:S0 B0.25",
           " 1:S13w B0.25 123:S0 B0.25",
           " 1:S13w B0.25 363:S0 B0.25");

        Begin(GMB_BARE, kFps[i]);
        Go(2, -8.4f, 0, -.8f, 0, 1), CHECK(g_frames < 0, "the walk runs backwards: %f", g_frames), Feet("back, no clip for it", 11), Stop(), Is("a bank without steps", " 1:M1.4 B0.15 63:S0", " 1:M1.4 B0.15 123:S0", " 1:M1.4 B0.15 363:S0");

        Begin(GMB_HEALTHY, kFps[i]);
        Go(1, 8.4f, 0, 1, 0, 1);
        g_ey[EYK_PLAYBACK] = 0.5f, Go(2, 8.4f, 0, 1, 0, 1), Feet("Walk Playback 0.5", 22);
        g_ey[EYK_PLAYBACK] = 2, Go(2, 8.4f, 0, 1, 0, 1), Feet("Walk Playback 2", 5.5f);
    }
}
static void TestGuards(void)
{
    Begin(GMB_HEALTHY, 60);
    g_gmRefuse = 1, Go(.5f, 0, 8.4f, 0, .8f, 1);
    CHECK(GM_I(GM_P, 0x3B8) == 0 && !g_ew.sideDir, "the game refuses the state: she stands");
    g_gmRefuse = 0, Go(.5f, 0, 8.4f, 0, .8f, 1);
    CHECK(GM_I(GM_P, 0x3B8) == 13 && g_ew.sideDir == EWD_RIGHT, "and steps when it takes it");
    GM_PTR(GM_NODE(1), 0x4C) = (BYTE *)0x10;  // a controller that is no memory
    Go(.5f, 8.4f, 0, 1, 0, 1), Go(.2f, -8.4f, 0, -1, 0, 1);
    CHECK(1, "no fault");
    EwReset();
    CHECK(g_ew.armW == 0 && !g_ew.dir && !g_ew.sideDir && !g_ew.start, "a new body starts at rest");
}

// ---------------------------------------------------------------- the held arms
static void TestArms(void)
{
    static float a[36 * 16], b[36 * 16];
    int i, k, bone;
    GmArms(a, 36), memcpy(b, a, sizeof b);
    EwReset();
    EwOutArm(GM_MODEL, b, 36);
    CHECK(!memcmp(a, b, sizeof a), "share 0: nothing");
    g_ew.armW = 0.6f, g_ew.armBoth = 1;
    EwOutArm(GM_MODEL, b, 21);
    CHECK(!memcmp(a, b, sizeof a), "a body without arms: nothing");
    g_ew.armBoth = 0, EwOutArm(GM_MODEL, b, 36);
    for (bone = 0; bone < 36; ++bone)
        CHECK((memcmp(a + bone * 16, b + bone * 16, 64) != 0) == (bone >= 12 && bone <= 16), "injured: bone %d", bone);
    CHECK(!memcmp(a + 12 * 16 + 12, b + 12 * 16 + 12, 12), "the clavicle keeps its place");
    memcpy(b, a, sizeof b), g_ew.armBoth = 1, EwOutArm(GM_MODEL, b, 36);
    for (bone = 12; bone <= 21; ++bone) {
        const float *m = b + bone * 16;
        CHECK(Eq(EwDot3(m, m), 1) && Eq(EwDot3(m + 4, m + 4), 1) && Eq(EwDot3(m + 8, m + 8), 1) && Eq(EwDot3(m, m + 4), 0) && Eq(EwDot3(m, m + 8), 0) && Eq(EwDot3(m + 4, m + 8), 0), "bone %d stays a turn", bone);
    }
    {
        static const int kB[4] = { 14, 16, 19, 21 };
        static const float kWant[4][6] = {  // the x axis and the place of these bones (as compared with Playable Eileen in parity_WALK)
            { -0.63257f, -0.37423f, 0.67809f, -25.38963f, -232.68239f, -17.95880f },
            { 0.49492f, -0.62678f, 0.60183f, -8.33025f, -240.26254f, -8.22385f },
            { 0.16411f, -0.35950f, -0.91860f, -9.89438f, -245.69861f, 16.47778f },
            { -0.32278f, -0.46041f, -0.82695f, 8.16039f, -254.46867f, 4.65379f },
        };
        for (i = 0; i < 4; ++i) {
            const float *m = b + kB[i] * 16;
            const float g[6] = { m[0], m[1], m[2], m[12], m[13], m[14] };
            if (g_print) printf("ARM            { %.5ff, %.5ff, %.5ff, %.5ff, %.5ff, %.5ff },\n", g[0], g[1], g[2], g[3], g[4], g[5]);
            else for (k = 0; k < 6; ++k) CHECK(fabsf(g[k] - kWant[i][k]) < 1e-3f, "bone %d [%d]: %f", kB[i], k, g[k]);
        }
    }
}
int main(int argc, char **argv)
{
    g_print = argc > 1 && !strcmp(argv[1], "print");
    if (!GmInit()) return printf("FAIL: the image does not cover the game's addresses\n"), 1;
    TestNumbers(), TestVisits(), TestGuards(), TestArms();
    printf("ebody walk: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
