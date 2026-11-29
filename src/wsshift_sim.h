// v3.63 FT363: pure rules of the cut-scene lens shift for every projection the game builds (widescreen.inc; native
// test test\ws363_test.c, test\build_ws363_test.cmd). No game addresses are read here: the callers pass the values in.
// Spec: staging/v363_feedback/USER_FEEDBACK_v362.md "w1_feet" (characters' feet sunk into the floor in cut-scenes);
// proof: staging/v363_feedback/w1_feet/PLAN.md.
//
// The cause. No Bars (v3.61 WS361, ws_sim.h section 1) centres the vanilla picture between the bars with a lens shift:
// m21 = s of the draw camera's two projections (projA cam+0x60, projB cam+0xA0), written in CameraUpdate's frustum call
// (0x41D111). Two of the game's draw paths read those matrices, one does not (decomp src/model, KB "The depth the 3D
// pass stores"):
//   - skinned bodies (every character): c10..c13 = projB x flipY (0x429DF0 -> 0xF8D510 -> 0xF4E760): SHIFTED;
//   - effects and Refined's sprites: projA / projB / projViewA (0x55BF10 / 0x55BF50 / 0x12E3ED0): SHIFTED;
//   - rigid models (rooms, floors, props) and the game's stencil shadows: CameraBuildCullProjection 0x41D240 builds a
//     fresh projB (0x41CB60, m21 = 0) with x / y scaled by zoom / div, then Post = diag(div, -div, 1, 1)
//     (0x422940: div 7, call at 0x4229E5; ShadowPrepare 0x424A30: div 1.9, call at 0x424AF3): NOT shifted.
// So in a cut-scene with the game's bars (top 51, bottom 68 rows: s = +0.051 at 16:9) every body was drawn s x H / 2
// pixels lower than the floor it stands on (36 px at 1440 lines, 27 px at 1080): the nearer floor in front of the
// feet wins the depth test and covers them. Frame-rate independent (the 60 fps tester saw it too); v3.61 had it too.
//
// The fix (CutsceneShift = All): the two 0x41D240 calls go through Refined, which copies the camera's own projB m21
// into the built matrix, divided by div (Post multiplies the y column by -div, projB x flipY by -1; row vectors,
// MathMatrixMultiply(out, a, b) = b x a: decomp src/vu0/vu0_401000.c Vu0MulMatrixX87). Every draw of the frame then
// has the same y = (m11 y + m21 z) / z; x, z and w are untouched (m21 is the y column's z row only).
// If the two calls cannot be hooked, or with hidden [Window] CutsceneShift=Off, there is no lens shift at all
// (WsCutNoShift): every draw is unshifted alike (the picture sits as v3.62's rooms showed it).
#ifndef WSSHIFT_SIM_H
#define WSSHIFT_SIM_H
#include <math.h>
#include "ws_sim.h"

enum { WS_SHIFT_ALL = 0, WS_SHIFT_OFF = 1, WS_SHIFT_N = 2 };
static const char *const kWsShiftIni[WS_SHIFT_N] = { "All", "Off" };  // hidden [Window] CutsceneShift

// hidden [Window] CutsceneShift: All (default: the shift in every projection) / Off (no lens shift); also 1 / 0, On /
// None; empty = All; *known = 0 for any other text (All)
static int WsShiftParse(const char *s, int *known)
{
    *known = 1;
    if (!s || !*s || WsSame(s, "All") || WsSame(s, "1") || WsSame(s, "On")) return WS_SHIFT_ALL;
    if (WsSame(s, "Off") || WsSame(s, "0") || WsSame(s, "None")) return WS_SHIFT_OFF;
    *known = 0;
    return WS_SHIFT_ALL;
}

// m21 for a projection CameraBuildCullProjection built with this div, from the camera's projB m21 (pb21): 1 and *out =
// pb21 / div when there is a shift to copy; 0 (leave the matrix as built) for no shift, a bad div or a strange m21
// (NaN, beyond +-1: v3.61's shift never leaves +-0.3).
static int WsCullShift(float pb21, float div, float *out)
{
    if (!(div > 0.01f && div < 1000.0f)) return 0;
    if (!(pb21 >= -1.0f && pb21 <= 1.0f) || pb21 == 0.0f) return 0;  // (NaN fails both compares)
    *out = pb21 / div;
    return 1;
}

// No lens shift (CutsceneShift=Off, or the two calls not hooked): the same zoom and pillars, s = 0, and the frustum
// widened only for the zoom (WsCutFrame's rule with s = 0)
static void WsCutNoShift(WsCut *o)
{
    o->shift = 0.0f;
    if (o->crop) o->frustum = o->zoom > 0.0f ? 1.0f / o->zoom : 1.0f;
}

// v3.63 FT363 (stage 1c of staging/aspect_research/REPORT.md): the view frustum outside a cut-scene crop.
// CameraBuildFrustum 0x41CC30 ignores the zoom: its half-width is w = tan(fov / 2) near, its half-height h = w aspect,
// while the drawn view (0x41CB60) reaches tan(fov / 2) / zoom across and tan(fov / 2) aspect / zoom down. Refined's
// Hor+ (zoom = G < 1 wider than 4:3) thus leaves the frustum narrower than the picture in BOTH directions by 1 / zoom.
// Widening the aspect alone (the report's wording) only fixes h: w comes from the fov. So the frustum is built with
// fov' = 2 atan(tan(fov / 2) / zoom) and the aspect as it is: w' = w / zoom, h' = w' aspect = h / zoom, exactly the
// drawn view. Never narrower than the game's (zoom >= 1: as built); a bad zoom / fov: as built. 1 and *out = fov' when
// it widens. (A cut-scene crop keeps WS361's rule: the aspect x (1 + |s|) / z; its pillars hold the width to 4:3.)
#define WS_FOV_MAX 3.1315928f  // CameraSetFov's own ceiling
static int WsFrustumFov(float fov, float zoom, float *out)
{
    float t, f;
    if (!(zoom > 0.05f && zoom < 0.9999f)) return 0;   // (NaN fails) zoom 1 or more: the frustum already holds the view
    if (!(fov > 0.0f && fov < WS_FOV_MAX)) return 0;
    t = (float)tan(0.5 * (double)fov) / zoom;
    f = (float)(2.0 * atan((double)t));
    if (!(f > fov)) return 0;
    *out = f < WS_FOV_MAX ? f : WS_FOV_MAX;
    return 1;
}

#endif
