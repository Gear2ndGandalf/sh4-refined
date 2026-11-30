// v3.63.3 WP3633: pure rules of the street's reach behind Room 302's window look-out (widescreen.inc / winreach.inc;
// native test test\wr3633_test.c, test\build_wr3633_test.cmd; the mock-up tools\wr3633_dump.c + tools\wr3633_mockup.py).
// No game addresses, no Windows headers: the callers pass the game's values in.
//
// The user (QA 5 of v3.63.2): "the pan both right and left pan the street a little too far so we are seeing outside the
// level. The pan distance should match the 4:3 aspect if that makes any sense."
//
// The street view (decomp src/haunting/evlook_54b9e0.c, checked in the stock exe):
//   0x54BAE0 turns the base axis (1, 0, 0) by pitch * 0.30543262 rad (17.5 deg, about side = (0, 1, 0) x axis) and
//   then by yaw * 0.82903141 rad (47.5 deg, `fld [edi]; fmul [5C5DB4]` at 0x54BDAA) about the pitched up axis;
//   0x54BE40 builds the camera from that direction and the world up (0, 1, 0) (side = up x dir, up' = dir x side) with
//   the fov 45 deg (0x54C002; a story look: 0x54EBE0's degrees). The projection 0x41CB60: x_ndc = (zoom / tan(fov / 2))
//   X / Z, y_ndc = (zoom / (aspect tan(fov / 2))) Y / Z; Refined's Hor+ sets zoom = (4/3) H / W, aspect = 0.78125 zoom:
//   the screen's edge is at X / Z = S tan(fov / 2) (S = (W / H) / (4 / 3)), its top at Y / Z = 0.78125 tan(fov / 2).
//   The 2D frame (EventDraw2DFrame 0x54C690, winpanes_sim.h) is drawn in canvas units; canvas x maps to the same
//   X / Z = (x - 256) / 256 * tan(fov / 2) at every shape (Menus43 squeezes the canvas by the same S).
// What shows of the street at a pan end: the screen up to the post's fully opaque part (rows 0 .. 20 / 64 .. 85 of
// tw_cars.bin:4:2 = the post's outer 41.7 / 43.7 canvas units). At 4:3 (yaw +-1) the post's outer edge is at the screen
// edge; Stretch Panes (v3.63) moves it out with the screen's edge, so at a wide shape the opening reaches S times farther
// out while the street still turns the stock 47.5 deg: at 32:9 the street showed 93.6 deg off the window's axis where
// 4:3 shows 66.7 (pitch 0): beyond the street model ("outside the level").
//
// Match (the fix): the street turns k * 47.5 deg at the pan ends (k <= 1, the largest that keeps every azimuth the street
// shows, at every yaw, every pitch and both sides, within what 4:3 shows at its own pan ends); the frame's pan stays the
// stock +-256 units (one post at each screen edge at the ends, Stretch Panes unchanged). k = 1 at 4:3 (not armed: the
// game's product, bit for bit). A story look (fixed yaw / pitch / fov) keeps its angle unless it would show more; then it
// is held at the nearest angle that does not.
#ifndef WINREACH_SIM_H
#define WINREACH_SIM_H

#include <math.h>

#define WR_YAW_RAD 0.82903141f    // [0x5C5DB4]: radians the street turns per yaw unit (47.5 deg)
#define WR_PITCH_RAD 0.30543262f  // [0x5C5DB8]: radians per pitch unit (17.5 deg)
#define WR_FOV_FREE 0.78539819f   // the free look's fov (0x54C002 `push 3F490FDB`): 45 deg across at 4:3
#define WR_VTAN 0.78125           // the top edge's Y / Z per tan(fov / 2) (CamAspect / zoom: the stock 4:3 vertical)
#define WR_POST_OPAQUE 43.68      // canvas units of a post that are fully opaque, from its outer edge (the wider of its
                                  // halves: v 0 .. 20.5 / 64 .. 85.5 of 63 texels over 128 units: 41.65 / 43.68)
#define WR_X1_YAW0 767.5          // the frame's right edge at yaw 0 (winpanes_sim.h WP_X0_YAW0 + 1024)
#define WR_X0_YAW0 (-256.5)       // its left edge at yaw 0
#define WR_PAN 256.0              // canvas units per yaw unit
#define WR_TOL_DEG 1e-6           // the reach comparisons' tolerance (degrees)
#define WR_PI 3.14159265358979323846

enum { WR_REACH_MATCH = 0, WR_REACH_FULL = 1, WR_REACH_N = 2 };
static const char *const kWrReachIni[WR_REACH_N] = { "Match", "Full" };  // hidden [Window] WindowViewReach

static int WrLower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
static int WrSame(const char *a, const char *b)
{
    while (*a && WrLower((unsigned char)*a) == WrLower((unsigned char)*b)) ++a, ++b;
    return !*a && !*b;
}
// [Window] WindowViewReach: Match (empty, the default; also "4:3", "1") / Full (v3.63.2: the stock turn; also "0");
// *known = 0 for any other word (Match)
static int WrReachParse(const char *s, int *known)
{
    if (known) *known = 1;
    if (!s || !*s || WrSame(s, "Match") || WrSame(s, "4:3") || WrSame(s, "1")) return WR_REACH_MATCH;
    if (WrSame(s, "Full") || WrSame(s, "0")) return WR_REACH_FULL;
    if (known) *known = 0;
    return WR_REACH_MATCH;
}

// ---- the game's camera (0x54BAE0 + 0x54BE40), in double ----
typedef struct { double x, y, z; } WrV;
typedef struct { double x, y, z, w; } WrQ;

static WrV WrCross(WrV a, WrV b) { WrV r; r.x = a.y * b.z - a.z * b.y; r.y = a.z * b.x - a.x * b.z; r.z = a.x * b.y - a.y * b.x; return r; }
static WrV WrNorm(WrV a)
{
    const double n = sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
    if (n > 0.0) a.x /= n, a.y /= n, a.z /= n;
    return a;
}
static WrQ WrAxisAngle(WrV ax, double ang)  // MathQuatFromAxisAngle 0x421B30
{
    WrQ q;
    const double s = sin(ang * 0.5);
    q.x = ax.x * s, q.y = ax.y * s, q.z = ax.z * s, q.w = cos(ang * 0.5);
    return q;
}
static WrQ WrQMul(WrQ a, WrQ b)  // MathQuatMul 0x5741D0 (a then... Hamilton a * b)
{
    WrQ r;
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    r.x = a.y * b.z - a.z * b.y + b.w * a.x + a.w * b.x;
    r.y = a.z * b.x - a.x * b.z + b.w * a.y + a.w * b.y;
    r.z = a.x * b.y - a.y * b.x + b.w * a.z + a.w * b.z;
    return r;
}
static WrV WrQRot(WrQ q, WrV v)  // MathQuatRotateVec 0x574300: 2 (w^2 v + (u.v) u + w (u x v)) - v
{
    const WrV u = { q.x, q.y, q.z };
    const WrV c = WrCross(u, v);
    const double d = u.x * v.x + u.y * v.y + u.z * v.z, ww = q.w * q.w;
    WrV r;
    r.x = 2.0 * (ww * v.x + d * u.x + q.w * c.x) - v.x;
    r.y = 2.0 * (ww * v.y + d * u.y + q.w * c.y) - v.y;
    r.z = 2.0 * (ww * v.z + d * u.z + q.w * c.z) - v.z;
    return r;
}
// The camera's basis for the street turned by ang (radians) at this pitch (-1 .. 1): view dir, screen right, screen up
static void WrCamera(double ang, double pitch, WrV *dir, WrV *side, WrV *up)
{
    const WrV wup = { 0.0, 1.0, 0.0 }, axis = { 1.0, 0.0, 0.0 };  // D_006112D0; D_006984C0[mode] (both windows)
    const WrV s0 = WrNorm(WrCross(wup, axis));
    const WrQ q1 = WrAxisAngle(s0, -(pitch * (double)WR_PITCH_RAD));
    const WrV a1 = WrQRot(q1, axis);
    const WrV u1 = WrNorm(WrCross(a1, s0));
    const WrQ q3 = WrQMul(WrAxisAngle(u1, ang), q1);
    const WrV d = WrQRot(q3, axis);
    *side = WrNorm(WrCross(wup, d));  // 0x54BE40: side = up x dir, up' = dir x side
    *up = WrNorm(WrCross(d, *side));
    *dir = WrNorm(d);
}
// The street's farthest azimuth (degrees off the window's axis, toward this side) on the screen column dist (X / Z, >= 0)
// of side (+1 right, -1 left): the column's top and bottom rays (the azimuth along a column is monotonic, so its ends
// hold the largest)
static double WrColumnReach(double ang, double pitch, int side, double dist, double tv)
{
    WrV d, s, u;
    double best = -1e9;
    int i;
    WrCamera(ang, pitch, &d, &s, &u);
    for (i = 0; i < 2; ++i) {
        const double ty = i ? tv : -tv, sx = side * dist;
        const double rx = d.x + sx * s.x + ty * u.x, rz = d.z + sx * s.z + ty * u.z;
        const double az = atan2(-side * rz, rx) * (180.0 / WR_PI);
        if (az > best) best = az;
    }
    return best;
}

// ---- what of the street shows (canvas units -> X / Z) ----
typedef struct {
    double S;      // the screen's squeeze (W / H) / (4 / 3), = 1 / the camera's zoom
    double E;      // the frame's extra width on each side (winpanes_sim.h WpExtra; 0 = the stock frame / Full's post)
    double op;     // the post's opaque width (canvas units)
    double t;      // tan(fov / 2)
} WrShape;

// The farthest visible screen column (X / Z) on side at the frame's yaw (the raw yaw, as the frame is drawn): the screen
// edge, or the post's opaque inner edge when the post is on the screen there (Full: the post drawn on beyond x1 is
// opaque too, so the same rule with E = 0)
static double WrVisibleDist(const WrShape *sh, int side, double yaw)
{
    double c;
    if (side > 0) {
        const double scr = 256.0 + 256.0 * sh->S, post = WR_X1_YAW0 + sh->E - WR_PAN * yaw - sh->op;
        c = (post < scr ? post : scr) - 256.0;
    } else {
        const double scr = 256.0 - 256.0 * sh->S, post = WR_X0_YAW0 - sh->E - WR_PAN * yaw + sh->op;
        c = 256.0 - (post > scr ? post : scr);
    }
    if (c < 0.0) c = 0.0;
    return c / 256.0 * sh->t;
}

// The street's farthest azimuth toward side over the pan end's band (yaw side * 0.80 .. side * 1.00, where the post comes
// in; the reach grows with the yaw: the native test scans every yaw) and pitch -1 .. 1 (5 values; the test scans 41),
// with the street turned k * 47.5 deg per yaw unit
#define WR_BAND_N 21
#define WR_PITCH_N 5
static double WrSideReach(const WrShape *sh, double k, int side)
{
    double best = -1e9;
    int i, j;
    for (i = 0; i < WR_BAND_N; ++i) {
        const double y = side * (0.80 + 0.20 * i / (WR_BAND_N - 1));
        const double dist = WrVisibleDist(sh, side, y);
        for (j = 0; j < WR_PITCH_N; ++j) {
            const double p = -1.0 + 2.0 * j / (WR_PITCH_N - 1);
            const double r = WrColumnReach(k * y * (double)WR_YAW_RAD, p, side, dist, WR_VTAN * sh->t);
            if (r > best) best = r;
        }
    }
    return best;
}

// 4:3's reach on each side (the reference: what the game shows at 4:3, its own pan ends, with the same post)
static void WrRef43(double op, double ref[2])
{
    WrShape sh;
    sh.S = 1.0, sh.E = 0.0, sh.op = op, sh.t = tan(0.5 * (double)WR_FOV_FREE);
    ref[0] = WrSideReach(&sh, 1.0, -1);
    ref[1] = WrSideReach(&sh, 1.0, 1);
}

// k for the free look at this shape: 1 if the stock turn already stays within 4:3's reach (4:3, Full's drawn-on post),
// else the largest k in [0, 1] that does (bisection, 2^-24); 0 when even the unturned street shows more (S > ~6)
static double WrFreeK(const WrShape *sh, const double ref[2])
{
    double lo = 0.0, hi = 1.0;
    int i;
    if (WrSideReach(sh, 1.0, -1) <= ref[0] + WR_TOL_DEG && WrSideReach(sh, 1.0, 1) <= ref[1] + WR_TOL_DEG) return 1.0;
    for (i = 0; i < 24; ++i) {
        const double k = 0.5 * (lo + hi);
        if (WrSideReach(sh, k, -1) <= ref[0] + WR_TOL_DEG && WrSideReach(sh, k, 1) <= ref[1] + WR_TOL_DEG) lo = k;
        else hi = k;
    }
    return lo;
}

// A story look (0x54EB40's fixed yaw / pitch, 0x54EBE0's fov in sh->t): the street's angle (radians) it keeps, ang =
// yaw * 47.5 deg, unless the street would show more than 4:3's free look shows on a side: then the nearest angle that
// does not (each side's reach is monotonic in the angle: bisection between the stock turn's ends)
static double WrStoryAngle(const WrShape *sh, double yaw, double pitch, const double ref[2])
{
    const double ang = yaw * (double)WR_YAW_RAD, lim = (double)WR_YAW_RAD, tv = WR_VTAN * sh->t;
    const double dr = WrVisibleDist(sh, 1, yaw), dl = WrVisibleDist(sh, -1, yaw);
    double a = -lim, b = lim, lo, hi;
    int i;
    if (WrColumnReach(ang, pitch, 1, dr, tv) <= ref[1] + WR_TOL_DEG && WrColumnReach(-ang, pitch, 1, dl, tv) <= ref[0] + WR_TOL_DEG)
        return ang;  // (the left side's reach at ang = the right side's at -ang: the camera is mirror symmetric)
    if (WrColumnReach(lim, pitch, 1, dr, tv) > ref[1] + WR_TOL_DEG) {  // b: the largest angle the right side allows
        lo = -lim, hi = lim;
        for (i = 0; i < 40; ++i) {
            const double m = 0.5 * (lo + hi);
            if (WrColumnReach(m, pitch, 1, dr, tv) <= ref[1] + WR_TOL_DEG) lo = m; else hi = m;
        }
        b = lo;
    }
    if (WrColumnReach(lim, pitch, 1, dl, tv) > ref[0] + WR_TOL_DEG) {  // a: the smallest the left side allows
        lo = -lim, hi = lim;
        for (i = 0; i < 40; ++i) {
            const double m = 0.5 * (lo + hi);
            if (WrColumnReach(m, pitch, 1, dl, tv) <= ref[0] + WR_TOL_DEG) lo = m; else hi = m;
        }
        a = -lo;
    }
    if (a > b) return 0.5 * (a + b);  // (no angle can: never at a real shape)
    return ang < a ? a : ang > b ? b : ang;
}

// The street's farthest azimuth on either side at this frame yaw / pitch and street angle (for the logs and the test)
static double WrReachAt(const WrShape *sh, double yaw, double ang, double pitch, int side)
{
    return WrColumnReach(ang, pitch, side, WrVisibleDist(sh, side, yaw), WR_VTAN * sh->t);
}

#endif
