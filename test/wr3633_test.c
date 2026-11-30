// v3.63.3 WP3633: winreach_sim.h native test (the street's reach behind Room 302's window; w1_window/PLAN.md).
// 1. The ini words: WindowViewReach Match (empty, the default; "4:3", "1") / Full ("0"); any other word = Match, unknown.
// 2. The camera replica (0x54BAE0 + 0x54BE40): at pitch 0 a column's reach is ang + atan(dist) exactly; the camera is
//    mirror symmetric (the left side at ang = the right side at -ang, every pitch); a column's top / bottom rays hold its
//    largest azimuth (33 rows never exceed them).
// 3. 4:3: k = 1 (not armed anyway); Full's drawn-on post (E = 0) at every shape: k = 1 (it already shows no more).
// 4. Stretch Panes at every size (4:3 .. 32:9, 21 sizes): the stock turn shows more than 4:3 (the cause, > 1 deg past it
//    from 16:10 on); with k every azimuth the street shows (yaw -1 .. 1 by 0.005, pitch -1 .. 1 by 0.05, 9 rows, both
//    sides) is within 4:3's own pan-end reach; k is tight (k + 0.002 shows more); k falls as S grows; the pan-end band
//    the runtime scans holds the largest reach of every yaw; the post's wider opaque half (43.68) is the stricter.
// 5. The story looks (D_00699430's four scenes, both windows, fov 20 / 40): held only when they would show more, then
//    within 4:3's reach and tight; never held at 4:3; never turned past their own angle or across 0.
// Build and run: test\build_wr3633_test.cmd (cl /O2 x86, as build.cmd).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "../src/winreach_sim.h"

static int g_fail, g_n;
static void Check(int ok, const char *what, double a, double b)
{
    ++g_n;
    if (!ok) {
        if (g_fail < 60) printf("FAIL  %s (%.9g, %.9g)\n", what, a, b);
        ++g_fail;
    }
}
#define CHECK(ok, what) Check((ok), (what), 0.0, 0.0)
#define CHECK2(ok, what, a, b) Check((ok), (what), (double)(a), (double)(b))

static const int kSizes[][2] = {
    { 640, 480 }, { 1024, 768 }, { 1440, 1080 },                              // 4:3
    { 1280, 800 }, { 1920, 1200 }, { 2560, 1600 },                            // 16:10
    { 1280, 720 }, { 1366, 768 }, { 1920, 1080 }, { 2560, 1440 }, { 3840, 2160 },  // 16:9
    { 2560, 1080 }, { 3440, 1440 }, { 3840, 1600 }, { 5120, 2160 },          // 21:9
    { 3840, 1080 }, { 5120, 1440 }, { 7680, 2160 },                          // 32:9
    { 1680, 1050 }, { 1600, 900 }, { 1920, 800 },
};
#define NSIZES ((int)(sizeof kSizes / sizeof kSizes[0]))

static float SOf(int w, int h) { return (3.0f * (float)w) / (4.0f * (float)h); }  // g_scale2d
static float WpExtraT(float S) { return (S > 1.001f && S < 16.0f) ? 256.0f * (S - 1.0f) + 2.0f : 0.0f; }  // winpanes_sim.h WpExtra

static WrShape Shape(float S, int stretch, double op, double fovRad)
{
    WrShape sh;
    sh.S = S, sh.E = stretch ? WpExtraT(S) : 0.0, sh.op = op, sh.t = tan(0.5 * fovRad);
    return sh;
}
// The densest scan: the street's farthest azimuth toward side over every yaw, pitch and row
static double DenseReach(const WrShape *sh, double k, int side, double *atYaw)
{
    double best = -1e9;
    int iy, ip, ir;
    for (iy = 0; iy <= 400; ++iy) {
        const double y = -1.0 + iy * 0.005;
        const double dist = WrVisibleDist(sh, side, y);
        for (ip = 0; ip <= 40; ++ip) {
            const double p = -1.0 + ip * 0.05;
            WrV d, s, u;
            WrCamera(k * y * (double)WR_YAW_RAD, p, &d, &s, &u);
            for (ir = 0; ir <= 8; ++ir) {
                const double ty = (-1.0 + ir * 0.25) * WR_VTAN * sh->t, sx = side * dist;
                const double rx = d.x + sx * s.x + ty * u.x, rz = d.z + sx * s.z + ty * u.z;
                const double az = atan2(-side * rz, rx) * (180.0 / WR_PI);
                if (az > best) best = az, *atYaw = y;
            }
        }
    }
    return best;
}

static void TestWords(void)
{
    int known;
    CHECK(WrReachParse("", &known) == WR_REACH_MATCH && known, "empty = Match");
    CHECK(WrReachParse(0, &known) == WR_REACH_MATCH && known, "null = Match");
    CHECK(WrReachParse("Match", &known) == WR_REACH_MATCH && known, "Match");
    CHECK(WrReachParse("match", &known) == WR_REACH_MATCH && known, "match");
    CHECK(WrReachParse("4:3", &known) == WR_REACH_MATCH && known, "4:3");
    CHECK(WrReachParse("1", &known) == WR_REACH_MATCH && known, "1");
    CHECK(WrReachParse("Full", &known) == WR_REACH_FULL && known, "Full");
    CHECK(WrReachParse("FULL", &known) == WR_REACH_FULL && known, "FULL");
    CHECK(WrReachParse("0", &known) == WR_REACH_FULL && known, "0");
    CHECK(WrReachParse("Stretch", &known) == WR_REACH_MATCH && !known, "unknown = Match");
    CHECK(!strcmp(kWrReachIni[WR_REACH_MATCH], "Match") && !strcmp(kWrReachIni[WR_REACH_FULL], "Full"), "ini words");
}

static void TestCamera(void)
{
    const double t = tan(0.5 * (double)WR_FOV_FREE), tv = WR_VTAN * t;
    WrV d, s, u;
    int ia, ip, ir, id;
    WrCamera(0.0, 0.0, &d, &s, &u);
    CHECK2(fabs(d.x - 1.0) < 1e-12 && fabs(d.y) < 1e-12 && fabs(d.z) < 1e-12, "dir at 0 / 0 = the base axis", d.x, d.z);
    CHECK2(fabs(u.y - 1.0) < 1e-12, "up at 0 / 0 = the world up", u.y, 0);
    for (ia = -20; ia <= 20; ++ia) {
        const double ang = ia * 0.05 * (double)WR_YAW_RAD;
        for (id = 0; id <= 10; ++id) {
            const double dist = id * 0.12;
            const double want = ang * (180.0 / WR_PI) + atan(dist) * (180.0 / WR_PI);
            CHECK2(fabs(WrColumnReach(ang, 0.0, 1, dist, tv) - want) < 1e-9, "pitch 0: reach = ang + atan(dist)",
                   WrColumnReach(ang, 0.0, 1, dist, tv), want);
            for (ip = 0; ip <= 8; ++ip) {
                const double p = -1.0 + ip * 0.25;
                const double l = WrColumnReach(ang, p, -1, dist, tv), r = WrColumnReach(-ang, p, 1, dist, tv);
                double best = -1e9;
                CHECK2(fabs(l - r) < 1e-9, "mirror: left at ang = right at -ang", l, r);
                WrCamera(ang, p, &d, &s, &u);
                for (ir = 0; ir <= 32; ++ir) {
                    const double ty = (-1.0 + ir / 16.0) * tv;
                    const double rx = d.x + dist * s.x + ty * u.x, rz = d.z + dist * s.z + ty * u.z;
                    const double az = atan2(-rz, rx) * (180.0 / WR_PI);
                    if (az > best) best = az;
                }
                CHECK2(best <= WrColumnReach(ang, p, 1, dist, tv) + 1e-9, "a column's ends hold its largest azimuth", best,
                       WrColumnReach(ang, p, 1, dist, tv));
            }
        }
    }
    // the visible column at 4:3's pan ends: the post's opaque edge (outer edge -0.5 left / +-0.5 right of the screen's)
    {
        const WrShape sh = Shape(1.0f, 0, WR_POST_OPAQUE, (double)WR_FOV_FREE);
        CHECK2(fabs(WrVisibleDist(&sh, 1, 1.0) - (511.5 - WR_POST_OPAQUE - 256.0) / 256.0 * t) < 1e-12, "4:3 right end column",
               WrVisibleDist(&sh, 1, 1.0), 0);
        CHECK2(fabs(WrVisibleDist(&sh, -1, -1.0) - (256.0 - (-0.5 + WR_POST_OPAQUE)) / 256.0 * t) < 1e-12, "4:3 left end column",
               WrVisibleDist(&sh, -1, -1.0), 0);
        CHECK2(fabs(WrVisibleDist(&sh, 1, 0.0) - t) < 1e-12, "4:3 yaw 0: the screen's edge", WrVisibleDist(&sh, 1, 0.0), t);
    }
}

static double g_ref[2];
static void TestShapes(void)
{
    double lastK = 2.0, lastS = 0.0;
    int i;
    WrRef43(WR_POST_OPAQUE, g_ref);
    printf("4:3's reach (the reference): left %.4f, right %.4f deg off the window's axis\n", g_ref[0], g_ref[1]);
    CHECK2(g_ref[0] > 69.0 && g_ref[0] < 70.5 && g_ref[1] > 69.0 && g_ref[1] < 70.5, "4:3's reach about 69.7 deg", g_ref[0], g_ref[1]);
    {   // the band the runtime scans holds 4:3's own largest reach too
        const WrShape sh = Shape(1.0f, 0, WR_POST_OPAQUE, (double)WR_FOV_FREE);
        double y, dl = DenseReach(&sh, 1.0, -1, &y), dr = DenseReach(&sh, 1.0, 1, &y);
        CHECK2(fabs(dl - g_ref[0]) < 1e-6 && fabs(dr - g_ref[1]) < 1e-6, "4:3: the dense scan = the band's reach", dl - g_ref[0], dr - g_ref[1]);
        CHECK(WrFreeK(&sh, g_ref) == 1.0, "4:3: k = 1");
    }
    for (i = 0; i < NSIZES; ++i) {
        const int w = kSizes[i][0], h = kSizes[i][1];
        const float S = SOf(w, h);
        const WrShape st = Shape(S, 1, WR_POST_OPAQUE, (double)WR_FOV_FREE), fu = Shape(S, 0, WR_POST_OPAQUE, (double)WR_FOV_FREE);
        const double k = WrFreeK(&st, g_ref), kf = WrFreeK(&fu, g_ref);
        double yl, yr, dl, dr, sl, sr;
        char what[160];
        CHECK2(kf == 1.0, "Full's drawn-on post: k = 1", kf, S);
        dl = DenseReach(&fu, 1.0, -1, &yl), dr = DenseReach(&fu, 1.0, 1, &yr);
        CHECK2(dl <= g_ref[0] + 1e-5 && dr <= g_ref[1] + 1e-5, "Full: the stock turn shows no more than 4:3", dl - g_ref[0], dr - g_ref[1]);
        if (!(S > 1.001f)) {
            CHECK2(k == 1.0, "4:3 sizes: k = 1", k, S);
            continue;
        }
        sl = DenseReach(&st, 1.0, -1, &yl), sr = DenseReach(&st, 1.0, 1, &yr);  // v3.63.2: the cause
        sprintf(what, "%dx%d Stretch, the stock turn shows more than 4:3 (the cause)", w, h);
        CHECK2(sl > g_ref[0] + (S > 1.15f ? 1.0 : 0.1) && sr > g_ref[1] + (S > 1.15f ? 1.0 : 0.1), what, sl - g_ref[0], sr - g_ref[1]);
        dl = DenseReach(&st, k, -1, &yl), dr = DenseReach(&st, k, 1, &yr);
        sprintf(what, "%dx%d Stretch with k: every azimuth within 4:3's reach", w, h);
        CHECK2(dl <= g_ref[0] + 1e-5 && dr <= g_ref[1] + 1e-5, what, dl - g_ref[0], dr - g_ref[1]);
        CHECK2(fabs(yl + 1.0) < 1e-9 && fabs(yr - 1.0) < 1e-9, "the largest reach at the pan ends", yl, yr);
        CHECK2(fabs(dl - WrSideReach(&st, k, -1)) < 1e-6 && fabs(dr - WrSideReach(&st, k, 1)) < 1e-6,
               "the runtime's band = the dense scan", dl - WrSideReach(&st, k, -1), dr - WrSideReach(&st, k, 1));
        CHECK2(WrSideReach(&st, k + 0.002, -1) > g_ref[0] || WrSideReach(&st, k + 0.002, 1) > g_ref[1], "k is tight", k, S);
        CHECK2(k > 0.1 && k < 1.0, "k in (0.1, 1)", k, S);
        if (S > lastS + 1e-6) CHECK2(k < lastK + 1e-9, "k falls as S grows", k, lastK);
        {
            const WrShape thin = Shape(S, 1, 41.65, (double)WR_FOV_FREE);
            double rt[2];
            WrRef43(41.65, rt);
            CHECK2(WrFreeK(&thin, rt) >= k - 1e-9, "the post's wider opaque half is the stricter", WrFreeK(&thin, rt), k);
        }
        printf("%5dx%-5d S %.4f: k %.4f (the street turns +-%.2f deg), reach %.2f | %.2f deg (v3.63.2 %.2f | %.2f; 4:3 %.2f | %.2f)\n",
               w, h, S, k, k * 47.5, dl, dr, sl, sr, g_ref[0], g_ref[1]);
        lastK = k, lastS = S;
    }
}

static void TestStory(void)
{
    // D_00699430 (0x699430): scene, {window 0: yaw, pitch}, {window 1: yaw, pitch}, fov (degrees); the dwords as floats
    static const unsigned kPair[4][4] = {
        { 0x3F490FF9, 0x3F3CBFB1, 0x3F66A7F0, 0x3F2D7732 }, { 0x3F490FF9, 0x3F3CBFB1, 0x3F66A7F0, 0x3F2D7732 },
        { 0xBEEF1AA0, 0x3F2D4FDF, 0xBD9BA5E3, 0x3F26809D }, { 0x3F663F14, 0x3F800000, 0x3F800000, 0x3F800000 },
    };
    static const float kFov[4] = { 20.0f, 20.0f, 20.0f, 40.0f };
    int i, sc, win, held = 0;
    for (i = 0; i < NSIZES; ++i) {
        const float S = SOf(kSizes[i][0], kSizes[i][1]);
        for (sc = 0; sc < 4; ++sc)
            for (win = 0; win < 2; ++win) {
                float yaw, pitch;
                double ang, a, rl, rr, rl0, rr0;
                WrShape sh;
                int stretch;
                memcpy(&yaw, &kPair[sc][win * 2], 4);
                memcpy(&pitch, &kPair[sc][win * 2 + 1], 4);
                for (stretch = 0; stretch < 2; ++stretch) {
                    sh = Shape(S, stretch, WR_POST_OPAQUE, kFov[sc] * (WR_PI / 180.0));
                    ang = yaw * (double)WR_YAW_RAD;
                    a = WrStoryAngle(&sh, yaw, pitch, g_ref);
                    rl = WrReachAt(&sh, yaw, a, pitch, -1), rr = WrReachAt(&sh, yaw, a, pitch, 1);
                    rl0 = WrReachAt(&sh, yaw, ang, pitch, -1), rr0 = WrReachAt(&sh, yaw, ang, pitch, 1);
                    CHECK2(rl <= g_ref[0] + 1e-5 && rr <= g_ref[1] + 1e-5, "a story look within 4:3's reach", rl - g_ref[0], rr - g_ref[1]);
                    if (rl0 <= g_ref[0] + WR_TOL_DEG && rr0 <= g_ref[1] + WR_TOL_DEG) {
                        CHECK2(a == ang, "a story look that shows no more keeps its angle", a, ang);
                    } else {
                        const double toward = a + (ang > a ? 1e-4 : -1e-4);
                        ++held;
                        CHECK2(fabs(a) < fabs(ang) && a * ang >= 0.0, "held toward the middle, not across it", a, ang);
                        CHECK2(WrReachAt(&sh, yaw, toward, pitch, -1) > g_ref[0] - 1e-3 || WrReachAt(&sh, yaw, toward, pitch, 1) > g_ref[1] - 1e-3,
                               "held tight", a, ang);
                    }
                    if (!(S > 1.001f)) CHECK2(a == ang, "4:3: never held", a, ang);
                    if (i == 16 && stretch)  // 5120x1440 (the user's)
                        printf("5120x1440 story scene %d window %d (fov %.0f): yaw %.4f -> %.2f deg (own %.2f), reach %.2f | %.2f (own %.2f | %.2f)\n",
                               sc, win, kFov[sc], yaw, a * 180.0 / WR_PI, ang * 180.0 / WR_PI, rl, rr, rl0, rr0);
                }
            }
    }
    printf("story looks held: %d of %d\n", held, NSIZES * 16);
}

int main(void)
{
    TestWords();
    TestCamera();
    TestShapes();
    TestStory();
    printf("wr3633_test: %d checks, %d failure(s)\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
