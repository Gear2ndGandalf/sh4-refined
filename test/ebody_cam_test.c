// v3.94.0 CAM: native test of src\ebody_cam_sim.h and src\ebody_cam.inc (the eyes of Eileen's first-person body in Room 302).
// The expected numbers were worked out from the contract's text (FPBODY_CONTRACT.md 2.8, 2.9), not by the code under test. The
// second half runs the calls themselves at their real addresses with stand-ins for the game (ebody_cam_game.h).
// Build and run: test\build_ebody_cam_test.cmd
#include "ebody_cam_game.h"
#include <math.h>
#include <float.h>
#include <string.h>
#include "../src/ebody_env.h"
#define HY_P ((BYTE *)(ULONG_PTR)0x10A0F20)
#define HY_VIEW ((const float *)(ULONG_PTR)0x10834D0)
#define HY_DRAWN ((const float *)(ULONG_PTR)0xFD5AC0)
#define HY_STAGE (*(volatile const DWORD *)(ULONG_PTR)0xFD5A90)
#define HY_VARIANT (*(volatile const int *)(ULONG_PTR)0xFD5AB0)
#define HY_FLAGS ((const unsigned char *)(ULONG_PTR)0x13D80A0)
enum { EYK_BODY, EYK_HEAD, EYK_EYE, EYK_AHEAD, EYK_FEEL, EYK_FOLLOW, EYK_DOWN, EYK_NEAR, EYK_PLAYBACK, EYK_SIDESTEP, EYK_N };
static float g_ey[EYK_N];
static float EyVal(int k) { return g_ey[k]; }
static int EyRowOn(void) { return g_ey[EYK_BODY] != 0.0f; }
static struct { int built, hidden, still; float pos[4]; } g_hy;  // what ebody_cam.inc reads of the body record
#include "../src/ebody_cam_sim.h"
#include "../src/ebody_cam.inc"

static int g_n, g_fail;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static int Near(float a, float b, float tol) { return fabsf(a - b) <= tol; }
#define EQ(a, b, tol, what) CHECK(Near(a, b, tol), "%s: %.5f, expected %.5f", what, (double)(a), (double)(b))
static const EcsSet kSet = { 322.0f, 0.0f, 0.75f, 1.0f, 5.0f };  // eye, ahead, follow, feel, near
static const int kFps[3] = { 30, 60, 180 };
static void View(float *v, float yaw, float pitch)  // degrees, pitch + = down; rows right, down, forward
{
    const float y = yaw * 0.017453293f, p = pitch * 0.017453293f, sy = sinf(y), cy = cosf(y), sp = sinf(p), cp = cosf(p);
    memset(v, 0, 64);
    v[0] = cy, v[2] = -sy, v[4] = -sy * sp, v[5] = cp, v[6] = -cy * sp, v[8] = sy * cp, v[9] = sp, v[10] = cy * cp, v[15] = 1.0f;
}

// ---------------------------------------------------------------- the pure parts
static void TestEye(void)  // C1, C2: the eye ahead of the player's point and above the floor, at a look down of p degrees
{
    static const struct { float p, ahead, h322; } k[6] = { { -85, -23.0857f, 327.7119f }, { -40, -10.1372f, 327.5092f }, { 0, 0.0f, 322.0f },
                                                           { 30, 5.4340f, 315.2240f }, { 60, 8.2944f, 307.0228f }, { 85, 8.4656f, 299.7759f } };
    static const float kLow[6] = { -23.0857f, -10.1372f, 0.0f, 21.4340f, 36.0072f, 40.3438f };  // Eye Height 282
    const float p[3] = { 100.0f, 22.0f, -50.0f };  // the floor at 37
    int i, b;
    for (i = 0; i < 6; ++i)
        for (b = 0; b < 2; ++b) {
            EcsState e;
            EcsSet s = kSet;
            float v[16], xyz[3], base[2];
            memset(&e, 0, sizeof e);
            s.ahead = b * 20.0f;
            View(v, 90.0f, k[i].p);  // she faces +x
            CHECK(EcsEye(&e, &s, 1, v + 8, p, 0, 1, 1 / 60.0f, xyz, base) == 1, "an eye in x and z");
            EQ(xyz[0], 100.0f + k[i].ahead + s.ahead, 2e-3f, "the eye ahead (Camera Ahead only along her facing)");
            EQ(xyz[2], -50.0f, 2e-3f, "the eye to the side");
            EQ(xyz[1], 37.0f - k[i].h322, 2e-3f, "the eye's height");
            CHECK(base[0] == 100.0f && base[1] == -50.0f, "no wall: P' is the player's point");
            s.eyeH = 282.0f, EcsEye(&e, &s, 1, v + 8, p, 0, 1, 1 / 60.0f, xyz, base);
            EQ(xyz[0], 100.0f + kLow[i] + s.ahead, 2e-3f, "a low eye goes ahead of her chest");
            EQ(xyz[1], 37.0f - k[i].h322 + 40.0f, 2e-3f, "a low eye's height");
        }
    {
        EcsState e;
        float xyz[3] = { 7, 7, 7 }, base[2], v[16], far_[3] = { 0, 900.0f, 0 };
        memset(&e, 0, sizeof e);
        View(v, 0, 0);
        CHECK(EcsEye(&e, &kSet, 0, v + 8, p, 0, 1, 0.02f, xyz, base) == 0 && xyz[0] == 7 && xyz[1] == -285.0f, "no body: the height only");
        CHECK(EcsEye(&e, &kSet, 1, v + 8, far_, 0, 1, 0.02f, xyz, base) == 0 && xyz[1] == -322.0f, "a floor out of range: absolute");
        e.at[0] = 3.0f, e.at[1] = -4.0f, e.at[2] = 10.0f;
        EcsEye(&e, &kSet, 1, v + 8, p, 0, 1, 0.02f, xyz, base);  // she faces +z, her right is +x
        CHECK(Near(xyz[0], 103, 1e-3f) && Near(xyz[1], 37 - 318, 1e-3f) && Near(xyz[2], -40, 1e-3f), "the way of her head: %g %g %g", xyz[0], xyz[1], xyz[2]);
    }
}
static void TestWall(void)  // C6
{
    static const float kLean[4] = { 0.0f, 0.6f, -0.8f, 260.0f }, kFlat[4] = { 0.1f, 0.99f, 0.1f, 0.0f }, kBack[4] = { 0.0f, 0.0f, 1.0f, -30.0f };
    const float p[3] = { 0.0f, -15.0f, 0.0f };
    EcsState e;
    float line[8];
    int f, i;
    memset(&e, 0, sizeof e);
    EcsWallLine(p, 322.0f, 0.6f, 0.8f, line);
    CHECK(line[1] == -322.0f && line[5] == -322.0f && Near(line[4], 120, 1e-3f) && Near(line[6], 160, 1e-3f) && line[3] == 1 && line[7] == 1, "the line: 200 ahead at eye height");
    EcsWallSet(&e, p, -322.0f, kLean);  // at eye height it stands at z = (260 - 193.2) / 0.8 = 83.5
    CHECK(e.wallOn && Near(e.wall[2], -1, 1e-5f) && Near(e.wall[3], 83.5f, 1e-3f), "a leaning wall at eye height: %g", e.wall[3]);
    EcsWallSet(&e, p, -322.0f, kFlat);
    CHECK(!e.wallOn, "a floor is no wall");
    EcsWallSet(&e, p, -322.0f, kBack);  // the plane's normal points away from her: turned
    CHECK(e.wallOn && e.wall[2] == -1.0f && e.wall[3] == 30.0f, "the normal toward her");
    // 30 ahead; near plane 5: the eye stays 14.5 away, so at most 15.5 ahead; near plane 50 (Game): at most 40 away
    EQ(EcsGuard(&e, 5.0f, 0, 0, 0, 1, 20.0f), 4.5f, 1e-4f, "the guard at 20 ahead");
    EQ(EcsGuard(&e, 5.0f, 0, 0, 0, 1, 15.0f), 0.0f, 1e-4f, "no guard at 15 ahead");
    EQ(EcsGuard(&e, 0.0f, 0, 0, 0, 1, 20.0f), 20.0f, 1e-4f, "the guard with the game's near plane");
    EQ(EcsGuard(&e, 5.0f, 0, 0, 0.8f, 0.6f, 30.0f), 30.0f - 15.5f / 0.6f, 1e-3f, "the guard at an angle");
    EQ(EcsGuard(&e, 5.0f, 0, 0, 0, -1, 20.0f), 0.0f, 0.0f, "she looks away from it");
    e.wall[3] = 60.0f;
    EQ(EcsGuard(&e, 0.0f, 0, 0, 0, 1, 25.0f), 5.0f, 1e-4f, "never more than 40 from the wall");
    e.wall[0] = -1.0f, e.wall[2] = 0.0f, e.wall[3] = 30.0f, e.guard = 0;
    {
        EcsSet s = kSet;
        float v[16], xyz[3], base[2];
        s.ahead = 25.5f;
        View(v, 90, 0);
        EcsEye(&e, &s, 1, v + 8, p, 0, 1, 10.0f, xyz, base);
        CHECK(Near(base[0], -10, 1e-3f) && Near(xyz[0], 15.5f, 1e-3f), "a wall at her other side: %g %g", base[0], xyz[0]);
    }
    e.wall[0] = 0.0f, e.wall[2] = -1.0f;
    for (f = 0; f < 3; ++f) {  // eased the same way at every rate: 0.05 s leave 1 / e
        EcsSet s = kSet;
        float v[16], xyz[3], base[2];
        s.ahead = 25.5f, e.guard = 0;
        View(v, 0, 0);
        for (i = 0; i < kFps[f] / 10; ++i) EcsEye(&e, &s, 1, v + 8, p, 0, 1, 1.0f / kFps[f], xyz, base);
        EQ(e.guard, 8.64665f, 1e-3f, "the guard after 0.1 s");  // 10 (1 - e^-2)
        EQ(base[1], -8.64665f, 1e-3f, "she stands back with it");
        EQ(xyz[2], 25.5f - 8.64665f, 1e-3f, "the eye too");
    }
}
static void TestFollow(void)  // C3, C4: 0.5 s of a head 20 ahead
{
    static const float kAt[3] = { 17.68696f, 17.65977f, 17.63956f };
    const float h[3] = { 0.0f, 0.0f, 20.0f }, wide[3] = { -99.0f, 99.0f, 99.0f }, low[3] = { -99.0f, -99.0f, 99.0f }, bad[3] = { 0.0f, (float)sqrt(-1.0), 0.0f };
    const float head[3] = { 109.0f, 37.0f - 300.0f, 53.0f }, root[3] = { 100.0f, 37.0f, 50.0f };
    float w[3];
    EcsState e;
    EcsSet s = kSet;
    int f, i;
    for (f = 0; f < 3; ++f) {
        memset(&e, 0, sizeof e);
        for (i = 0; i < kFps[f] / 2; ++i) EcsFollow(&e, &kSet, h, 1.0f / kFps[f]);
        EQ(e.mean[2], 11.30804f, 1e-3f, "the slow mean");
        EQ(e.at[2], kAt[f], 1e-3f, "what the eye takes");
    }
    s.feel = 2.0f, s.follow = 1.0f;  // the share is at most 1
    memset(&e, 0, sizeof e);
    EcsFollow(&e, &s, h, 1 / 60.0f);
    EQ(e.at[2], 20.0f * 0.2834687f, 1e-3f, "the steps in full, never more");
    memset(&e, 0, sizeof e);
    for (i = 0; i < 600; ++i) EcsFollow(&e, &s, wide, 1 / 60.0f);
    CHECK(Near(e.at[0], -14, 1e-2f) && Near(e.at[1], 8, 1e-2f) && Near(e.at[2], 40, 1e-2f), "clamped: %g %g %g", e.at[0], e.at[1], e.at[2]);
    EcsFollow(&e, &s, low, 100.0f);
    CHECK(Near(e.at[1], -30, 1e-3f), "clamped down: %g", e.at[1]);
    e.at[1] = 8.0f;
    EcsFollow(&e, &s, bad, 1 / 60.0f);
    CHECK(Near(e.at[2], 40, 1e-2f), "a head that cannot be read changes nothing");
    EcsHeadWay(head, root, 1.0f, 0.0f, w);  // she faces +x: her right is -z
    CHECK(Near(w[0], -3, 1e-4f) && Near(w[1], -7.3f, 1e-3f) && Near(w[2], 3, 1e-4f), "her head from its place: %g %g %g", w[0], w[1], w[2]);
}
// v3.96.0 FEEL: the formula up to v3.95.1, kept for the bit-for-bit comparison at 60
static void OldFeel(EcsState *e, float feel, float yawRate, float fx, float fz, float dx, float dz, float dt)
{
    const float side = dx * fz + dz * -fx, fwd = dx * fx + dz * fz;
    const float rollT = (ECS_LEAN_TURN * yawRate + ECS_LEAN_STRAFE * side) * feel;
    const float w0 = 6.2831853f * ECS_NOD_HZ;
    float acc;
    e->roll = EcsLim(e->roll + (1.0f - expf(-dt / ECS_ROLL_TAU)) * (rollT - e->roll), ECS_ROLL_MAX);
    acc = EcsLim(fwd - e->vPrev, ECS_ACC_MAX);
    e->vPrev = fwd;
    e->nodV += ((-w0 * w0 * e->nod - 2.0f * ECS_NOD_ZETA * w0 * e->nodV) - ECS_NOD_K * feel * acc * w0 * w0) * dt;
    e->nod = EcsLim(e->nod + e->nodV * dt, ECS_ROLL_MAX);
    e->lag = -ECS_LAG_K * e->nod;
    if (!HyFinite(e->roll + e->nod + e->nodV)) EcsFeelRest(e);
}
static void TestFeelRates(void)  // v3.96.0 FEEL: as strong at every rate as at 60 (SPEC.md and its table)
{
    static const int kR[6] = { 30, 60, 90, 120, 180, 240 };
    static const float kLift[6] = { 0.195f, 0.186f, 0.184f, 0.183f, 0.182f, 0.181f };  // hard start to 300 a second
    static const int kBad[4] = { 0, 9, 241, -60 };
    EcsState e, o;
    int f, i;
    for (f = 0; f < 6; ++f) {
        float low = 0, roll = 0;
        memset(&e, 0, sizeof e);
        for (i = 0; i < kR[f] * 3 / 2; ++i) {
            EcsFeel(&e, 1.0f, 3.0f / kR[f], 0, 1, 0, 300.0f / kR[f], 1.0f / kR[f], kR[f]);
            if (e.nod < low) low = e.nod;
            if (e.roll > roll) roll = e.roll;
        }
        EQ(-low, kLift[f], 8e-4f, "the table's lift");
        EQ(roll, 0.45f, 2e-3f, "the table's roll");
    }
    memset(&e, 0, sizeof e), memset(&o, 0, sizeof o);
    for (i = 0; i < 600; ++i) {  // at 60: the same bits, through starts, stops, both limits and three strengths
        const float yaw = 0.09f * sinf(i * 0.11f), dx = 7.0f * sinf(i * 0.053f), dz = i % 90 < 45 ? 5.3f : (i % 7 ? -0.7f : 40.0f);
        const float fl = i < 200 ? 1.0f : i < 400 ? 0.25f : 2.0f;
        EcsFeel(&e, fl, yaw, 0.6f, 0.8f, dx, dz, 1.0f / 60, 60);
        OldFeel(&o, fl, yaw, 0.6f, 0.8f, dx, dz, 1.0f / 60);
        CHECK(memcmp(&e, &o, sizeof e) == 0, "at 60 the same bits as before (%d): %.9g %.9g", i, (double)e.nod, (double)o.nod);
    }
    for (f = 0; f < 4; ++f) {  // a rate out of range counts as 30
        memset(&e, 0, sizeof e), memset(&o, 0, sizeof o);
        for (i = 0; i < 10; ++i) {
            EcsFeel(&e, 1.0f, 0.1f, 0, 1, 4, 9, 1.0f / 30, kBad[f]);
            EcsFeel(&o, 1.0f, 0.1f, 0, 1, 4, 9, 1.0f / 30, 30);
        }
        CHECK(memcmp(&e, &o, sizeof e) == 0 && e.roll != 0, "rate %d as 30", kBad[f]);
    }
}
static void TestFeel(void)  // 2.9: the start of a walk (9.5 per 1/30 s) with a step aside and a turn of 3 rad a second, 0.5 s
{
    static const float kRoll[6] = { 0.67930f, 0.67930f, 0.67930f, 0.67930f, 0.67930f, 0.67930f };
    static const float kLow[6] = { -0.18532f, -0.17641f, -0.17438f, -0.17355f, -0.17269f, -0.17226f };  // v3.96.0 FEEL
    static const int kR[6] = { 30, 60, 90, 120, 180, 240 };
    EcsState e;
    float v[16], c[16];
    int f, i;
    for (f = 0; f < 6; ++f) {
        const float k = 30.0f / kR[f];
        float low = 0;
        memset(&e, 0, sizeof e);
        for (i = 0; i < kR[f] / 2; ++i) {
            EcsFeel(&e, 1.0f, 3.0f / kR[f], 0, 1, 6.0f * k, 9.5f * k, 1.0f / kR[f], kR[f]);
            if (e.nod < low) low = e.nod;
        }
        EQ(e.roll, kRoll[f], 1e-3f, "roll");
        EQ(low, kLow[f], 1e-3f, "the lift at the start");
        EQ(e.lag, -0.9f * e.nod, 1e-6f, "lag");
    }
    for (i = 0; i < 60; ++i) EcsFeel(&e, 2.0f, 5.0f, 0, 1, 0, i & 1 ? 60.0f : -60.0f, 1 / 30.0f, 30);
    CHECK(e.roll <= 2.0f && fabsf(e.nod) <= 2.0f, "at most 2 degrees: %g %g", e.roll, e.nod);
    EcsFeel(&e, 1.0f, (float)sqrt(-1.0), 0, 1, 0, 0, 1 / 30.0f, 30);
    CHECK(e.roll == 0 && e.nod == 0 && e.lag == 0, "a turn that is no number: at rest");
    View(v, 0, 0);
    v[12] = 5, v[13] = -300, v[14] = 9;
    e.nod = 2.0f, e.roll = 0.0f, e.lag = -1.8f;
    EcsFeelView(&e, v, c);
    CHECK(Near(c[9], 0.0348995f, 1e-6f) && Near(c[10], 0.9993908f, 1e-6f) && Near(c[14], 7.2f, 1e-5f) && c[12] == 5, "nod tips the view down, lag moves it back");
    e.nod = 0.0f, e.roll = 2.0f, e.lag = 0.0f;
    EcsFeelView(&e, v, c);
    CHECK(Near(c[1], 0.0348995f, 1e-6f) && Near(c[0], 0.9993908f, 1e-6f) && Near(c[4], -0.0348995f, 1e-6f) && c[10] == 1.0f, "roll: her right side down");
}
static void TestToes(void)
{
    static const float k[9] = { 12, 10.4f, 9, 12, 16.9f, 10, 17.1f, 10, 8.9f };
    static const int want[9] = { 0, 1, 0, 0, 0, 0, 0, 1, 0 };
    EcsState e;
    int i;
    memset(&e, 0, sizeof e);
    for (i = 0; i < 9; ++i) CHECK(EcsToe(&e, 0, k[i], 1) == want[i], "footfall at toe height %g (%d)", k[i], i);
    CHECK(EcsToe(&e, 1, 5.0f, 0) == 0 && e.toeDown[1] == 1, "standing: the toe is down, no footfall");
}
static void TestRing(void)  // C8
{
    EcsRing r;
    float v[16], base[2] = { 0, 0 }, none[16] = { 0 };
    int i;
    memset(&r, 0, sizeof r);
    CHECK(EcsPushOf(&r, none) == NULL, "an empty place is no push");
    View(v, 0, 0);
    for (i = 0; i < 6; ++i) v[12] = 10.0f * i, base[0] = (float)i, EcsPushAdd(&r, v, base, v);
    for (i = 0; i < 6; ++i) {
        const EcsPush *e;
        v[12] = 10.0f * i + 0.005f;
        e = EcsPushOf(&r, v);
        CHECK(i < 2 ? e == NULL : e && e->base[0] == (float)i, "the last four pushes, push %d", i);
    }
    v[12] = 50.02f;
    CHECK(EcsPushOf(&r, v) == NULL, "0.02 away is another camera");
}
static void TestFold(void)  // C7
{
    static float m[36 * 16], o[36 * 16], saved[HY_FOLD_N][16];
    int i, b, kept = 1;
    for (i = 0; i < 36 * 16; ++i) o[i] = (float)(i % 37) - 18.0f;
    o[11 * 16 + 12] = 100, o[11 * 16 + 13] = -307, o[11 * 16 + 14] = 50, o[10 * 16 + 12] = 90, o[10 * 16 + 13] = -297, o[10 * 16 + 14] = 60;
    memcpy(m, o, sizeof m);
    CHECK(EcsFold(m, 36, 0.6f, 0.8f, saved) == 6, "six bones");
    for (i = 0; i < 6; ++i) {
        const float *q = m + kHyFoldBones[i] * 16;
        CHECK(Near(q[12], 92.2f, 1e-4f) && Near(q[13], -304, 1e-4f) && Near(q[14], 46.6f, 1e-4f), "bone %d lies at %g %g %g", kHyFoldBones[i], q[12], q[13], q[14]);
        CHECK(Near(q[0], o[kHyFoldBones[i] * 16] * 0.001f, 1e-7f), "its axes are next to nothing");
    }
    for (b = 0; b < 36; ++b) if (b != 11 && b != 23 && b < 32) kept &= !memcmp(m + b * 16, o + b * 16, 64);
    CHECK(kept, "no other bone moved");
    HyUnfold(m, 36, saved);
    CHECK(!memcmp(m, o, sizeof m), "put back");
    CHECK(EcsFold(m, 30, 0, 1, saved) == 2 && EcsFold(m, 11, 0, 1, saved) == 0 && EcsFold(NULL, 36, 0, 1, saved) == 0, "bodies with fewer bones");
    m[11 * 16 + 13] = (float)sqrt(-1.0);
    memcpy(o, m, sizeof m);
    CHECK(EcsFold(m, 36, 0, 1, saved) == 0 && !memcmp(m, o, sizeof m), "a head that is no number: nothing touched");
}

// ---------------------------------------------------------------- the calls
static int g_wall, g_lines, g_badAlign, g_boneAsk[8], g_boneN;
static float g_line[8], g_boneAt[40][3];
static void *__cdecl SBone(void *skel, int b) { if (skel != (void *)(GPL + 0xC0)) ++g_badAlign; g_boneAsk[g_boneN++ & 7] = b; return g_boneAt[b]; }
static void __cdecl SPos(void *bone, float *o) { memcpy(o, bone, 12); o[3] = 1.0f; }
static void *__cdecl SLine(float *out, const float *line, float c)
{
    ++g_lines, g_badAlign += ((ULONG_PTR)out | (ULONG_PTR)line) & 15 || c != 1.0f;
    memcpy(g_line, line, 32);
    return g_wall ? &g_wall : NULL;
}
static void __cdecl SPlane(const void *poly, float *pl) { g_badAlign += (ULONG_PTR)pl & 15 || poly != &g_wall; pl[0] = 0, pl[1] = 0, pl[2] = 1, pl[3] = -50; }  // a wall at z = 50
static void TestCalls(void)
{
    float xyz[3], v[16], out[16], p2[2], f2[2], fold[HY_FOLD_N][16];
    static float mats[36 * 16];
    int i;
    if (!GameMemInit()) { ++g_fail; return; }
    GameJump(0x55C370, SBone), GameJump(0x419F70, SPos), GameJump(0x5635F0, SLine), GameJump(0x41F360, SPlane);
    g_ey[EYK_BODY] = 1, g_ey[EYK_HEAD] = 1, g_ey[EYK_EYE] = 322, g_ey[EYK_FEEL] = 1, g_ey[EYK_FOLLOW] = 0.75f, g_ey[EYK_NEAR] = 5;
    GI(0xFD5A90) = 1, GI(0xFD5AB0) = 2, GF(GPL + 0x44) = -15.0f, *(void **)(GPL + 0x1B0) = (void *)(GPL + 0xC0);
    g_eb.fps = 60, g_eb.dt = 1 / 60.0f, g_eb.k30 = 0.5f;
#define EYE(want, why) do { xyz[0] = 1, xyz[1] = -300, xyz[2] = 2; CHECK(EcEye(xyz) == (want), "EcEye: %s", why); } while (0)
    View(v, 30, 40), memcpy((void *)0x10834D0, v, 64);
    EYE(1, "no body yet");
    CHECK(xyz[0] == 1 && xyz[1] == -322 && xyz[2] == 2, "without a body the height only");
    CHECK(EcPush(HY_VIEW, out) == 0, "no push without a body");
    CHECK(EcBobMul() == 3.0f, "the game's bob without a body");
    EcReset(), g_hy.built = 1, g_hy.hidden = 0;
    EYE(1, "her eye");
    EQ(xyz[1], -322.0f + 17 * 0.438371f + 19.2f * (1 - 0.898794f), 1e-3f, "from this tick's look (26 degrees of the neck)");
    g_ey[EYK_EYE] = 0;
    EYE(0, "Eye Height Game");
    CHECK(xyz[1] == -300 && EcPush(HY_VIEW, out) == 0, "then nothing is changed and nothing pushed");
    g_ey[EYK_EYE] = 322, g_ey[EYK_BODY] = 0;
    EYE(0, "the row Off");
    g_ey[EYK_BODY] = 1, GI(0xFD5AB0) = 30;
    EYE(0, "the opening nightmare");
    GI(0xFD5AB0) = 2;
    // a tick: her head where it stands, 20 ahead of its place; one toe comes down
    g_hy.pos[0] = 0, g_hy.pos[1] = 0, g_hy.pos[2] = -23;
    g_boneAt[11][1] = -307.3f, g_boneAt[11][2] = -23 + 6 + 20, g_boneAt[24][1] = -20, g_boneAt[22][1] = -9;
    GI(GPL + 0x3B8) = 1, g_wall = 1, GF(0x1083544) = 1.0f;
    View((float *)0xFD5AC0, 0, 0), GF(0xFD5AC0 + 48) = 777;
    g_boneN = 0, EcTick(0, 1, 0, 0);
    CHECK(g_boneN == 3 && g_boneAsk[0] == 11 && g_boneAsk[1] == 24 && g_boneAsk[2] == 22, "her head and both toes");
    CHECK(GF(0x1083544) == 3.1415827f && g_ecs.steps == 1, "a footfall lets the step sound go");
    CHECK(g_ecs.mean[2] > 0.5f && g_ecs.mean[2] < 0.6f, "the way of her head: %g", g_ecs.mean[2]);
    CHECK(g_lines == 1 && !g_badAlign && Near(g_line[6], 200, 1e-3f) && g_line[1] == -322, "one line, buffers on 16 bytes (%d)", g_badAlign);
    CHECK(g_ecs.wallOn && g_ecs.wall[2] == -1 && g_ecs.wall[3] == 50, "the wall 50 ahead");
    EcTick(0, 1, 0, 0);
    CHECK(GF(0x1083544) == 0.0f && g_ecs.steps == 1, "the phase is held after it");
    g_wall = 0, g_hy.hidden = 1, GF(0x1083544) = 1.0f, EcTick(0, 1, 0, 0);
    CHECK(!g_ecs.wallOn && GF(0x1083544) == 1.0f && EcBobMul() == 3.0f, "no wall; hidden: the game's own steps and bob");
    g_hy.hidden = 0;
    CHECK(EcBobMul() == 0.0f, "her bob in place of the game's");
    g_ey[EYK_FEEL] = 0;
    CHECK(EcBobMul() == 3.0f, "Camera Feel 0: the game's bob");
    g_ey[EYK_FEEL] = 1;
    // the turn of the tick, the view's facing for the wall, no footfall when she stands
    EcReset(), g_eb.yawRate = 0.05f, EcTick(1, 0, 0, 0);
    EQ(g_ecs.roll, 0.45f * (1 - 0.8703252f), 1e-5f, "a turn to the right: her right side down");
    CHECK(Near(g_line[4], 0, 1e-3f) && Near(g_line[6], 200, 1e-3f), "the line goes where she looks, not where her body faces");
    CHECK(GF(0x1083544) == 3.1415827f, "a toe down while she walks");
    EcReset(), g_hy.still = 3, EcTick(0, 1, 0, 0);
    CHECK(GF(0x1083544) == 0.0f, "none while she stands");
    g_hy.still = 0, g_eb.yawRate = 0;
    // pushes: the feel on the camera handed on, the clean view and P' kept
    for (i = 0; i < 5; ++i) {
        GF(GPL + 0x40) = 10.0f * i;
        EYE(1, "a walk");
        View(v, 90, 0), v[12] = xyz[0], v[13] = xyz[1], v[14] = xyz[2], memcpy((void *)0x10834D0, v, 64);
        g_ecs.roll = 2.0f;
        CHECK(EcPush(v, out) == 0 && EcPush(HY_VIEW, out) == 1, "only the game's view is pushed");
        CHECK(Near(out[1], 0.0348995f, 1e-6f) && !memcmp((void *)0x10834D0, v, 64), "the roll on the camera, not on the view");
        CHECK(!memcmp(g_ecsPush.p[(g_ecsPush.n - 1) % 4].clean, v, 64), "the view without the feel is kept");
        if (i == 3) memcpy((void *)0xFD5AC0, out, 64);
    }
    g_hy.hidden = 1;
    CHECK(EcPush(HY_VIEW, out) == 1 && !memcmp(out, v, 64), "hidden: the view as it is");
    g_hy.hidden = 0, GI(0xFD5A90) = 2;
    CHECK(EcPush(HY_VIEW, out) == 0, "not in Room 302");
    GI(0xFD5A90) = 1;
    CHECK(EcDrawn(HY_DRAWN, p2, f2) == 1 && Near(p2[0], 30, 1e-4f) && Near(f2[0], 1, 1e-6f) && Near(f2[1], 0, 1e-6f), "an older push: P' %g, facing %g %g", p2[0], f2[0], f2[1]);
    GF(0xFD5AC0 + 48) = -5000;
    CHECK(EcDrawn(HY_DRAWN, p2, f2) == 0 && p2[0] == 40, "a camera of the game's: the player's point");
    memset((void *)0xFD5AC0, 0, 48), GF(GPL + 0xA4) = 1.5707963f;
    CHECK(EcDrawn(HY_DRAWN, p2, f2) == 0 && Near(f2[0], 1, 1e-6f), "a camera without a facing: the player's");
    CHECK(EcFold(mats, 36, 0, 1, fold) == 6, "Hide Head On");
    g_ey[EYK_HEAD] = 0;
    CHECK(EcFold(mats, 36, 0, 1, fold) == 0, "Hide Head Off");
}
int main(void)
{
    TestEye(), TestWall(), TestFollow(), TestFeel(), TestFeelRates(), TestToes(), TestRing(), TestFold(), TestCalls();
    printf("ebody_cam_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
