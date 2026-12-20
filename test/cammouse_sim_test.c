// v3.84 MC: test of src\cammouse_sim.h (the Mouse Camera): counts -> radians per Sensitivity step, the per-poll sum and its
// limits, the gap / front / restart gate, invert, the pitch clamp, the sum with the stick, the same turn at 30 and 60 ticks a
// second (and with two polls per camera frame), and Off = CamLook alone, byte for byte.
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../src/cammouse_sim.h"

static int g_fail, g_ok;
static void Check(int c, const char *m)
{
    if (c) ++g_ok;
    else ++g_fail, printf("FAIL: %s\n", m);
}
static int Near(float a, float b, float e) { return fabsf(a - b) <= e; }

static void Cfg(CamCfg *c)
{
    float raw[CAMK_N];
    int i;
    for (i = 0; i < CAMK_N; ++i) raw[i] = kCamDefault[i];
    CamCfgFrom(raw, c);
}

static void TestK(void)
{
    int l;
    Check(Near(CamMouseK(6), 0.066f * CAM_DEG, 1e-7f), "level 6 = 0.066 deg a count");
    Check(Near(CamMouseK(1), 0.011f * CAM_DEG, 1e-8f), "level 1 = 0.011 deg");
    Check(Near(CamMouseK(20), 0.22f * CAM_DEG, 1e-7f), "level 20 = 0.22 deg");
    Check(CamMouseK(0) == CamMouseK(6) && CamMouseK(21) == CamMouseK(6) && CamMouseK(-3) == CamMouseK(6), "out of range = 6");
    for (l = 2; l <= 20; ++l) Check(CamMouseK(l) > CamMouseK(l - 1), "k rises with the level");
}

static void TestText(void)
{
    int k;
    Check(CamMouseOnOfText("", &k) == 1 && k, "missing = On");
    Check(CamMouseOnOfText("Off", &k) == 0 && k && CamMouseOnOfText("0", &k) == 0 && CamMouseOnOfText("no", &k) == 0, "Off words");
    Check(CamMouseOnOfText("On", &k) == 1 && k && CamMouseOnOfText("1", &k) == 1 && CamMouseOnOfText("YES", &k) == 1, "On words");
    Check(CamMouseOnOfText("maybe", &k) == 1 && !k, "unknown = On, flagged");
    Check(CamMouseSensOfText("", &k) == 6 && k, "missing = 6");
    Check(CamMouseSensOfText("1", &k) == 1 && CamMouseSensOfText("20", &k) == 20 && CamMouseSensOfText("12", &k) == 12 && k, "1..20");
    Check(CamMouseSensOfText("0", &k) == 6 && !k && CamMouseSensOfText("21", &k) == 6 && !k, "0 / 21 = 6");
    Check(CamMouseSensOfText("6x", &k) == 6 && !k && CamMouseSensOfText("-4", &k) == 6 && !k && CamMouseSensOfText("1000", &k) == 6, "junk = 6");
}

static void TestSum(void)
{
    CamMouseSum a;
    long dx, dy;
    memset(&a, 0, sizeof a);
    Check(CamMouseAdd(&a, 10, -4, 1) && CamMouseAdd(&a, 5, 1, 1), "two polls");
    CamMouseTake(&a, &dx, &dy);
    Check(dx == 15 && dy == -3 && a.dx == 0 && a.dy == 0 && a.polls == 0, "summed, then cleared");
    Check(!CamMouseAdd(&a, 10001, 0, 1) && !CamMouseAdd(&a, 0, -10001, 1) && a.dropped == 2 && a.dx == 0, "absurd poll dropped");
    Check(!CamMouseAdd(&a, 3, 0, 0) && a.dropped == 3 && a.dx == 0, "flags disagree: dropped");
    Check(CamMouseAdd(&a, 10000, -10000, 1) && CamMouseAdd(&a, 10000, -10000, 1) && CamMouseAdd(&a, 10000, -10000, 1), "big polls");
    Check(a.dx == CM_SUM_MAX && a.dy == -CM_SUM_MAX, "the sum held to 20000");
}

static void TestGate(void)
{
    Check(CamMouseGate(1, 1, 1, 0) && CamMouseGate(1, 1, 1, 150), "live");
    Check(!CamMouseGate(0, 1, 1, 10), "row Off");
    Check(!CamMouseGate(1, 0, 1, 10), "window behind");
    Check(!CamMouseGate(1, 1, 0, 10), "restarting behind the player");
    Check(!CamMouseGate(1, 1, 1, 151) && !CamMouseGate(1, 1, 1, 100000u), "after a gap of more than 150 ms");
}

static void TestTurn(void)
{
    CamCfg c;
    CamState s;
    const float k = CamMouseK(6);
    Cfg(&c);
    memset(&s, 0, sizeof s);
    CamLook(&s, &c, 0.5f, 0.0f, 0.0f, 1.0f);
    {
        const float y0 = s.yaw, c0 = s.cur, p0 = s.pitch, q0 = s.curP;
        Check(CamMouse(&s, &c, 100, 0, k) == 1, "turned");
        Check(Near(s.yaw - y0, 100 * k, 1e-5f) && Near(s.cur - c0, 100 * k, 1e-5f), "right = + yaw, target and eased alike");
        Check(s.pitch == p0 && s.curP == q0, "no tilt from x");
        CamMouse(&s, &c, 0, 50, k);
        Check(Near(s.pitch - p0, -50 * k, 1e-5f) && Near(s.curP - q0, -50 * k, 1e-5f), "towards you = as the stick's ly (minus)");
    }
    c.invX = c.invY = 1;
    {
        const float y0 = s.yaw, p0 = s.pitch;
        CamMouse(&s, &c, 100, 50, k);
        Check(Near(s.yaw - y0, -100 * k, 1e-5f) && Near(s.pitch - p0, 50 * k, 1e-5f), "Invert Turn / Tilt flip both");
    }
    c.invX = c.invY = 0;
    CamMouse(&s, &c, 0, -4000, CamMouseK(20));
    Check(s.pitch == CAM_PITCH_MAX && s.curP == CAM_PITCH_MAX, "tilt clamped up");
    CamMouse(&s, &c, 0, 4000, CamMouseK(20));
    CamMouse(&s, &c, 0, 4000, CamMouseK(20));
    Check(s.pitch == -CAM_PITCH_MAX && s.curP == -CAM_PITCH_MAX, "tilt clamped down");
    Check(CamMouse(&s, &c, 0, 0, k) == 0, "no counts: nothing");
    Check(CamMouse(&s, &c, 5, 5, NAN) == 0 && CamMouse(&s, &c, 5, 5, 0.0f) == 0, "a bad k: nothing");
    c.follow = 1;
    {
        const float o0 = s.yawOfs, y0 = s.yaw;
        CamMouse(&s, &c, 10, 0, k);
        Check(Near(s.yawOfs - o0, 10 * k, 1e-6f) && s.yaw == y0, "Follow: into the offset");
    }
    c.follow = 0;
    s.yaw = INFINITY;
    Check(CamMouse(&s, &c, 1, 0, k) == -1 && s.init == 0, "non-finite: restart");
}

// mouse + stick in one tick: the stick's eased turn plus the mouse's direct turn
static void TestWithStick(void)
{
    CamCfg c;
    CamState a, b;
    const float k = CamMouseK(6);
    Cfg(&c);
    memset(&a, 0, sizeof a);
    CamLook(&a, &c, 0.0f, 0.0f, 0.0f, 1.0f);
    b = a;
    CamLook(&a, &c, 0.0f, 1.0f, 0.0f, 1.0f);  // stick alone
    CamLook(&b, &c, 0.0f, 1.0f, 0.0f, 1.0f);
    CamMouse(&b, &c, 200, 0, k);              // stick + mouse
    Check(Near(b.yaw - a.yaw, 200 * k, 1e-5f) && Near(b.cur - a.cur, 200 * k, 1e-5f), "stick and mouse add");
}

// a mouse sweep of 900 counts over one second, then two seconds at rest: the same angles at 30 and 60 ticks a second, and
// with two polls per camera frame at 60 (the sum)
static float Sweep(int rate, int pollsPerFrame, float *pitch)
{
    CamCfg c;
    CamState s;
    CamMouseSum a;
    const float rk = CamRateK(rate), k = CamMouseK(6);
    const int polls = rate * pollsPerFrame, frames = rate;
    int f, p;
    Cfg(&c);
    memset(&s, 0, sizeof s);
    memset(&a, 0, sizeof a);
    for (f = 0; f < 3 * frames; ++f) {
        long dx, dy;
        for (p = 0; p < pollsPerFrame; ++p) {
            const int i = f * pollsPerFrame + p;
            const long cx = i < polls ? 900L * (i + 1) / polls - 900L * i / polls : 0;
            const long cy = i < polls ? 300L * (i + 1) / polls - 300L * i / polls : 0;
            CamMouseAdd(&a, cx, cy, 1);
        }
        CamLook(&s, &c, 0.0f, 0.0f, 0.0f, rk);
        CamMouseTake(&a, &dx, &dy);
        CamMouse(&s, &c, dx, dy, k);
    }
    *pitch = s.curP;
    return s.cur;
}
static void TestRates(void)
{
    float p30, p60, p60b, p120;
    const float y30 = Sweep(30, 1, &p30), y60 = Sweep(60, 1, &p60), y60b = Sweep(30, 2, &p60b), y120 = Sweep(120, 1, &p120);
    Check(Near(y30, 900 * CamMouseK(6), 1e-4f), "900 counts = 900 k");
    Check(Near(y30, y60, 1e-4f) && Near(y30, y120, 1e-4f) && Near(p30, p60, 1e-4f), "same turn at 30, 60, 120");
    Check(Near(y30, y60b, 1e-4f) && Near(p30, p60b, 1e-4f), "same turn with two polls per camera frame (summed)");
}

// Off (or the gate shut): CamLook alone, byte for byte
static void TestOff(void)
{
    CamCfg c;
    CamState a, b;
    CamMouseSum m;
    int f;
    Cfg(&c);
    memset(&a, 0, sizeof a);
    memset(&m, 0, sizeof m);
    b = a;
    for (f = 0; f < 200; ++f) {
        const float lx = (float)((f % 7) - 3) / 3.0f, ly = (float)((f % 5) - 2) / 2.0f;
        long dx, dy;
        CamLook(&a, &c, 0.1f * f, lx, ly, 0.5f);
        CamLook(&b, &c, 0.1f * f, lx, ly, 0.5f);
        CamMouseAdd(&m, 37, -11, 1);
        CamMouseTake(&m, &dx, &dy);
        if (CamMouseGate(0, 1, 1, 0)) CamMouse(&b, &c, dx, dy, CamMouseK(6));
    }
    Check(!memcmp(&a, &b, sizeof a), "Off: the camera is CamLook's exactly");
}

// v3.84 FIX2 (MC-STALE-INPUT-001): the counts are judged on the current state; nothing gathered while not live survives
static void TestLive(void)
{
    CamMouseSum a = { 0 };
    long dx, dy;
    int i;
    Check(CamMouseLive(1, 0, 1, 1, 0) && CamMouseLive(1, 0, 1, 1, 150), "live: On, no fault, in front, player camera, shown <= 150 ms");
    Check(!CamMouseLive(0, 0, 1, 1, 0), "live: row Off");
    Check(!CamMouseLive(1, 1, 1, 1, 0), "live: a fault");
    Check(!CamMouseLive(1, 0, 0, 1, 0), "live: another window in front");
    Check(!CamMouseLive(1, 0, 1, 0, 0), "live: the last frame was not the player camera's (other camera, Room 302, Camera Off)");
    Check(!CamMouseLive(1, 0, 1, 1, 151) && !CamMouseLive(1, 0, 1, 1, 0xFFFFFFFFu), "live: not shown for more than 150 ms (pause, menu)");
    Check(CamMousePoll(&a, 1, 5, -3, 1) == 1 && a.dx == 5 && a.dy == -3 && a.polls == 1, "poll live: summed");
    Check(CamMousePoll(&a, 0, 7, 7, 1) == 0 && a.dx == 0 && a.dy == 0 && a.polls == 0, "poll not live: the sum emptied, the poll not added");
    Check(CamMousePoll(&a, 1, 20000, 0, 1) == 0 && a.dx == 0 && a.dropped == 1, "poll live, absurd: dropped as before");
    /* the reported case: counts during a brief other-camera interval (< 150 ms), then the player camera is back */
    a.dx = a.dy = 0; a.polls = 0;
    for (i = 0; i < 3; ++i) CamMousePoll(&a, CamMouseLive(1, 0, 1, 1, (unsigned)(i * 16)), 40, 10, 1);
    Check(a.dx == 120 && a.dy == 30, "player camera: three polls summed");
    CamMouseClear(&a);  /* CamFilter bypass (other matrix): the sum cleared */
    for (i = 0; i < 4; ++i) CamMousePoll(&a, CamMouseLive(1, 0, 1, 0, (unsigned)(33 + i * 33)), 300, 0, 1);
    Check(a.dx == 0 && a.polls == 0, "other camera for 132 ms: its polls discarded");
    /* the first player frame back: CmFrame judges the state before CamFrame marks the player camera shown -> not live */
    if (!CamMouseLive(1, 0, 1, 0, 140)) CamMouseClear(&a);
    CamMouseTake(&a, &dx, &dy);
    Check(dx == 0 && dy == 0, "back within 150 ms: no queued counts turn the camera");
    /* Room 302 / pause / unfocused intervals: the same rule */
    CamMousePoll(&a, CamMouseLive(1, 0, 0, 1, 10), 50, 50, 1);
    CamMousePoll(&a, CamMouseLive(1, 0, 1, 1, 400), 50, 50, 1);
    CamMouseTake(&a, &dx, &dy);
    Check(dx == 0 && dy == 0, "unfocused, then a 400 ms pause: nothing kept");
    CamMousePoll(&a, CamMouseLive(0, 0, 1, 1, 0), 50, 50, 1);
    Check(a.dx == 0 && a.polls == 0, "Off: nothing summed (as v3.83)");
}

int main(void)
{
    TestK();
    TestText();
    TestSum();
    TestGate();
    TestTurn();
    TestWithStick();
    TestRates();
    TestOff();
    TestLive();
    printf("%s: %d passed, %d failed\n", g_fail ? "FAIL" : "ALL OK", g_ok, g_fail);
    return g_fail ? 1 : 0;
}
