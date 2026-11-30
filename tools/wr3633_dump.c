// v3.63.3 WP3633: prints the street's camera behind Room 302's window as winreach_sim.h makes it (JSON, for
// tools\wr3633_mockup.py). Usage: wr3633_dump W H YAW PITCH [Match|Full]
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include "../src/winreach_sim.h"

static double ExtraOf(double S) { return (S > 1.001 && S < 16.0) ? 256.0 * (S - 1.0) + 2.0 : 0.0; }  // winpanes_sim.h WpExtra

int main(int argc, char **argv)
{
    const int w = argc > 1 ? atoi(argv[1]) : 1920, h = argc > 2 ? atoi(argv[2]) : 1080;
    const double yaw = argc > 3 ? atof(argv[3]) : 1.0, pitch = argc > 4 ? atof(argv[4]) : 0.0;
    int known, mode = WrReachParse(argc > 5 ? argv[5] : "", &known);
    const float Sf = (3.0f * (float)w) / (4.0f * (float)h);
    double ref[2], k = 1.0, ang;
    WrShape sh, s43;
    WrV d, s, u;
    WrRef43(WR_POST_OPAQUE, ref);
    sh.S = Sf, sh.E = ExtraOf(Sf), sh.op = WR_POST_OPAQUE, sh.t = tan(0.5 * (double)WR_FOV_FREE);
    s43 = sh, s43.S = 1.0, s43.E = 0.0;
    if (mode == WR_REACH_MATCH && Sf > 1.001f) k = WrFreeK(&sh, ref);
    ang = k * yaw * (double)WR_YAW_RAD;
    WrCamera(ang, pitch, &d, &s, &u);
    printf("{\"w\": %d, \"h\": %d, \"S\": %.7f, \"E\": %.4f, \"k\": %.6f, \"yaw\": %.4f, \"pitch\": %.4f, \"ang_deg\": %.5f, "
           "\"t\": %.9f, \"tv\": %.9f, \"dir\": [%.9f, %.9f, %.9f], \"side\": [%.9f, %.9f, %.9f], \"up\": [%.9f, %.9f, %.9f], "
           "\"vis\": [%.9f, %.9f], \"reach\": [%.5f, %.5f], \"ref\": [%.5f, %.5f], \"ref_here\": [%.5f, %.5f]}\n",
           w, h, (double)Sf, sh.E, k, yaw, pitch, ang * 180.0 / WR_PI, sh.t, WR_VTAN * sh.t, d.x, d.y, d.z, s.x, s.y, s.z,
           u.x, u.y, u.z, WrVisibleDist(&sh, -1, yaw), WrVisibleDist(&sh, 1, yaw), WrReachAt(&sh, yaw, ang, pitch, -1),
           WrReachAt(&sh, yaw, ang, pitch, 1), ref[0], ref[1], WrReachAt(&s43, -1.0, -(double)WR_YAW_RAD, pitch, -1),
           WrReachAt(&s43, 1.0, (double)WR_YAW_RAD, pitch, 1));
    return 0;
}
