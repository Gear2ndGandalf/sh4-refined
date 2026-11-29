// v3.63 FT363: wsshift_sim.h native test (staging/v363_feedback/w1_feet/PLAN.md; USER_FEEDBACK_v362 "w1_feet": the
// characters' feet sunk into the floor in cut-scenes).
// The game's matrices are built here exactly as the decompilation does (the author's SH4 decompilation, github.com/Gear2ndGandalf/sh4-decomp, matched code):
//   CameraBuildProjectionB 0x41CB60 (src/camera/camera.c), CameraBuildCullProjection 0x41D240 (= 0x41CB60 with scale
//   1 / div), ScreenGetMatrix2's flipY diag(1, -1, 1, 1) and ScreenBuildFlipMatrix 0x41D570 diag(div, -div, 1, 1)
//   (src/camera/screen.c), MathMatrixMultiply(out, a, b) = Vu0MulMatrixX87: out[i][j] = sum_k b[i][k] a[k][j]
//   (src/vu0/vu0_401000.c), row vectors (clip = v M, w = z: MathMatrixTransformPoint, src/math/m_421440.c).
//   - skinned bodies: projB (with v3.61's m21 = s from the 0x41D111 hook) then flipY       (0x429DF0)
//   - rigid models:   0x41D240(cam, 7.0) then ScreenBuildFlipMatrix(7.0)                   (0x422940, call 0x4229E5)
//   - shadows:        0x41D240(cam, 1.9) then clip diag(1.9, -1.9, 1, 1)                    (0x424A30, call 0x424AF3)
// 1. The bug: with the stock 0x41D240 (m21 = 0) a body's point and the floor's point at the same view position land
//    s x H / 2 pixels apart (the body lower), at every size, every fov, every depth: the feet under the floor.
// 2. The fix (WsCullShift: m21 = projB m21 / div): the rigid and shadow matrices give the body's x, y, depth exactly
//    (within float rounding) at all 30 Aspect Ratio sizes + 4 screens, the bars / no bars / Fill cases, several fovs
//    and near planes, points from the near plane to the far one.
// 3. Off (WsCutNoShift): s = 0, the zoom and the pillars unchanged, every path agrees (nothing to copy).
// 4. The guards (NaN, beyond +-1, a bad div, 0) and the ini words.
// 6. Stage 1c (WsFrustumFov): outside a crop the frustum 0x41CC30 builds is narrower than the drawn view by 1 / zoom in
//    both directions (Hor+ G < 1); built with fov' it equals the view (all sizes, fovs, FOV-row zooms); zoom >= 1 is left
//    as built; the aspect alone (the report's wording) fixes only the height.
// 5. --dump: the matrices of the preview sheet (tools/ws363_preview.py) at 2560x1440 with the game's bars, as JSON.
// Build and run: test\build_ws363_test.cmd (cl /O2 x86, as build.cmd).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include "../src/wsshift_sim.h"

static int g_fail, g_n;
static void Check(int ok, const char *what, double a, double b)
{
    ++g_n;
    if (!ok) {
        if (g_fail < 60) printf("FAIL  %s (%g, %g)\n", what, a, b);
        ++g_fail;
    }
}
#define CHECK(ok, what) Check((ok), (what), 0.0, 0.0)
#define CHECK2(ok, what, a, b) Check((ok), (what), (double)(a), (double)(b))

static const int kSizes[][2] = {
    { 640, 480 }, { 1024, 768 }, { 1280, 960 }, { 1600, 1200 }, { 2048, 1536 }, { 2880, 2160 },     // kSizes (sh4windowmod.c)
    { 768, 480 }, { 1280, 800 }, { 1440, 900 }, { 1920, 1200 }, { 2560, 1600 }, { 3840, 2400 },
    { 854, 480 }, { 1280, 720 }, { 1366, 768 }, { 1920, 1080 }, { 2560, 1440 }, { 3840, 2160 },
    { 1720, 720 }, { 1920, 800 }, { 2560, 1080 }, { 3440, 1440 }, { 3840, 1600 }, { 5120, 2160 },
    { 1920, 540 }, { 2560, 720 }, { 3200, 900 }, { 3840, 1080 }, { 5120, 1440 }, { 7680, 2160 },
    { 1680, 1050 }, { 1600, 900 }, { 1920, 822 }, { 1360, 768 },                                        // other screens
};
#define NSIZES ((int)(sizeof kSizes / sizeof kSizes[0]))

typedef struct { float m[4][4]; } M44;

static void Ident(M44 *o)
{
    int i, j;
    for (i = 0; i < 4; ++i)
        for (j = 0; j < 4; ++j) o->m[i][j] = i == j ? 1.0f : 0.0f;
}
// MathMatrixMultiply (Vu0MulMatrixX87): out[i][j] = sum_k b[i][k] * a[k][j] (= b x a: a is applied after b)
static void Mul(M44 *out, const M44 *a, const M44 *b)
{
    M44 t;
    int i, j, k;
    for (i = 0; i < 4; ++i)
        for (j = 0; j < 4; ++j) {
            float s = 0.0f;
            for (k = 0; k < 4; ++k) s += b->m[i][k] * a->m[k][j];
            t.m[i][j] = s;
        }
    *out = t;
}
typedef struct { float fov, aspect, zoom, nearZ, farZ; } Cam;
// CameraBuildProjectionB 0x41CB60 (z: 1 at near, 0 at far); scale multiplies the zoom
static void ProjB(const Cam *c, M44 *out, float scale)
{
    const float t = (float)tan(c->fov * 0.5f);
    const float right = t * c->nearZ, left = -right, top = right * c->aspect, bottom = -top;
    float s = c->zoom * scale;
    if (s == 0.0f) s = 1.0f;
    Ident(out);
    out->m[3][3] = 0.0f;
    out->m[2][3] = 1.0f;
    out->m[0][0] = (c->nearZ + c->nearZ) / (right - left) * s;
    out->m[1][1] = (c->nearZ + c->nearZ) / (top - bottom) * s;
    out->m[2][2] = -(c->nearZ / (c->farZ - c->nearZ));
    out->m[3][2] = c->farZ * c->nearZ / (c->farZ - c->nearZ);
}
static void Flip(M44 *out, float scale)  // ScreenGetMatrix2's flip (scale 1) / ScreenBuildFlipMatrix 0x41D570
{
    Ident(out);
    out->m[0][0] = scale;
    out->m[1][1] = -scale;
}
// the three final matrices of one frame: skinned (projB with v3.61's m21 = s, then flipY), rigid (div 7) and shadow
// (div 1.9), the last two with the stock 0x41D240 (fix = 0) or through WsCullShift (fix = 1)
static void Finals(const Cam *c, float s, int fix, M44 *skin, M44 *rigid, M44 *shadow)
{
    M44 pb, f1, p7, f7, p19, f19;
    float m21;
    ProjB(c, &pb, 1.0f);
    pb.m[2][1] = s;              // hkWsFrustum (0x41D111): projB m21 (cam+0xA0+0x24)
    Flip(&f1, 1.0f);
    Mul(skin, &f1, &pb);         // 0x429DF0: MathMatrixMultiply(m, ScreenGetMatrix2, projB)
    ProjB(c, &p7, 1.0f / 7.0f);  // 0x41D240(cam, out, 7.0)
    if (fix && WsCullShift(pb.m[2][1], 7.0f, &m21)) p7.m[2][1] = m21;
    Flip(&f7, 7.0f);
    Mul(rigid, &f7, &p7);        // 0x422940: unk_140 = Mul(flip, cull) (cull = proj x view x world: view space here)
    ProjB(c, &p19, 1.0f / 1.9f); // 0x424A30: 0x41D240(cam, out, 1.9)
    if (fix && WsCullShift(pb.m[2][1], 1.9f, &m21)) p19.m[2][1] = m21;
    Flip(&f19, 1.9f);
    Mul(shadow, &f19, &p19);     // gShadowVol.mtx = Mul(clip, viewProj)
}
// a view-space point through M: NDC x, y (D3D: y up) and the stored depth z / w
static void Project(const M44 *M, float x, float y, float z, float out[3])
{
    const float v[4] = { x, y, z, 1.0f };
    float r[4];
    int j, k;
    for (j = 0; j < 4; ++j) {
        r[j] = 0.0f;
        for (k = 0; k < 4; ++k) r[j] += v[k] * M->m[k][j];
    }
    out[0] = r[0] / r[3], out[1] = r[1] / r[3], out[2] = r[2] / r[3];
}

// the cut-scene camera of one frame as widescreen.inc's WsCameraFrame makes it
static void CutOf(int w, int h, int bars, int noBars, WsCut *o)
{
    float f, c;
    WsVanillaPicture(bars, WS_BAR_TOP, WS_BAR_BOT, noBars, &f, &c);
    WsCutFrame(WsShape(w, h), WS_CUT_VANILLA, 1, f, c, o);
}

static const float kFov[] = { 0.61086524f, 0.35f, 0.9f, 1.4f };  // DrawCameraInit's 35 deg; cut-scene angles
static const float kNear[] = { 50.0f, 12.0f, 4.0f };             // the game's 50; HY362's Near Clip values
static const float kDepth[] = { 60.0f, 150.0f, 400.0f, 1000.0f, 2500.0f, 6000.0f, 15000.0f, 39000.0f };

// 1 + 2: the bug and the fix at every size, picture, fov, near plane and depth
static void TestPaths(void)
{
    int si, b, fi, ni, di, ix, iy;
    double worstFix = 0.0, worstZ = 0.0;
    int bugSeen = 0;
    for (si = 0; si < NSIZES; ++si)
        for (b = 0; b < 3; ++b) {  // 0: the game's bars, 1: no bars (Pillars), 2: no bars (Fill)
            const int w = kSizes[si][0], h = kSizes[si][1];
            WsCut o;
            CutOf(w, h, b == 0, b == 2 ? WS_NOBARS_FILL : WS_NOBARS_PILLARS, &o);
            for (fi = 0; fi < (int)(sizeof kFov / sizeof kFov[0]); ++fi)
                for (ni = 0; ni < (int)(sizeof kNear / sizeof kNear[0]); ++ni) {
                    Cam c;
                    M44 skin, r0, h0, r1, h1;
                    c.fov = kFov[fi], c.aspect = 0.78125f * WsShape(w, h), c.zoom = o.zoom, c.nearZ = kNear[ni], c.farZ = 40000.0f;
                    Finals(&c, o.shift, 0, &skin, &r0, &h0);
                    Finals(&c, o.shift, 1, &skin, &r1, &h1);
                    for (di = 0; di < (int)(sizeof kDepth / sizeof kDepth[0]); ++di)
                        for (ix = -2; ix <= 2; ++ix)
                            for (iy = -2; iy <= 2; ++iy) {
                                const float z = kDepth[di];
                                const float x = 0.4f * (float)ix * z, y = 0.25f * (float)iy * z;  // the screen and beyond it
                                float ps[3], pr0[3], ph0[3], pr1[3], ph1[3];
                                double dy, e;
                                Project(&skin, x, y, z, ps);
                                Project(&r0, x, y, z, pr0);
                                Project(&h0, x, y, z, ph0);
                                Project(&r1, x, y, z, pr1);
                                Project(&h1, x, y, z, ph1);
                                // the bug: the body (skinned) lies s lower (NDC, y up) than the room and the shadow
                                dy = (double)pr0[1] - (double)ps[1];
                                CHECK2(fabs(dy - o.shift) < 2e-5 * (1.0 + fabs(ps[1])), "v3.62: body vs room = the shift", dy, o.shift);
                                CHECK2(fabs((double)ph0[1] - (double)ps[1] - o.shift) < 2e-5 * (1.0 + fabs(ps[1])),
                                       "v3.62: body vs shadow = the shift", ph0[1] - ps[1], o.shift);
                                if (o.shift > 0.01f && dy > 0.01) bugSeen = 1;
                                // the fix: room and shadow equal the body in x, y and depth
                                e = fabs((double)pr1[0] - ps[0]) + fabs((double)pr1[1] - ps[1]);
                                e += fabs((double)ph1[0] - ps[0]) + fabs((double)ph1[1] - ps[1]);
                                if (e > worstFix) worstFix = e;
                                CHECK2(e < 4e-5 * (1.0 + fabs(ps[0]) + fabs(ps[1])), "v3.63: room / shadow x y = the body's", e, o.shift);
                                e = fabs((double)pr1[2] - ps[2]) + fabs((double)ph1[2] - ps[2]);
                                if (e > worstZ) worstZ = e;
                                CHECK2(e < 1e-6 + 1e-5 * fabs(ps[2]), "v3.63: room / shadow depth = the body's", e, ps[2]);
                                CHECK2(pr1[2] == pr0[2] && pr1[0] == pr0[0], "v3.63: the fix moves only y", pr1[2], pr0[2]);
                            }
                }
            // only a picture with the game's bars has a shift (16:9 .. 32:9); a scene without bars none
            if (b != 0) CHECK2(o.shift == 0.0f, "no bars: no shift", o.shift, w);
            if (b == 0 && WsShape(w, h) < 0.999f) CHECK2(o.shift > 0.04f && o.shift < 0.06f, "bars: shift +0.04 .. +0.06", o.shift, w);
            if (WsShape(w, h) >= 0.999f) CHECK2(!o.crop && o.shift == 0.0f, "4:3 and narrower: no crop, no shift", o.shift, w);
        }
    CHECK(bugSeen, "the v3.62 offset is reproduced");
    printf("paths: worst v3.63 x+y error %.2e NDC, depth %.2e\n", worstFix, worstZ);
}

// the sink in pixels the user's shots show (2560x1440 game, 2000x1125 screenshots) and the 1080p one
static void TestSink(void)
{
    WsCut o;
    double px;
    CutOf(2560, 1440, 1, WS_NOBARS_PILLARS, &o);
    px = o.shift * 1440.0 / 2.0;
    printf("sink: 2560x1440 with bars: shift %+.4f = %.1f px (%.1f px in a 2000x1125 screenshot); ", o.shift, px, o.shift * 1125.0 / 2.0);
    CHECK2(px > 35.0 && px < 38.0, "2560x1440: 35 .. 38 px", px, o.shift);
    CutOf(1920, 1080, 1, WS_NOBARS_PILLARS, &o);
    printf("1920x1080 %.1f px; ", o.shift * 540.0);
    CutOf(3840, 2160, 1, WS_NOBARS_PILLARS, &o);
    printf("3840x2160 (the tester) %.1f px; ", o.shift * 1080.0);
    CutOf(3440, 1440, 1, WS_NOBARS_PILLARS, &o);
    printf("3440x1440 %.1f px\n", o.shift * 720.0);
}

// 3. Off: no lens shift anywhere; the zoom and the pillars as WsCutFrame made them; the frustum for the zoom alone
static void TestOff(void)
{
    int si, b;
    for (si = 0; si < NSIZES; ++si)
        for (b = 0; b < 2; ++b) {
            WsCut o, n;
            Cam c;
            M44 skin, r, hh;
            float ps[3], pr[3], ph[3];
            CutOf(kSizes[si][0], kSizes[si][1], b == 0, WS_NOBARS_PILLARS, &o);
            n = o;
            WsCutNoShift(&n);
            CHECK2(n.shift == 0.0f && n.zoom == o.zoom && n.pillar == o.pillar && n.crop == o.crop, "Off: s = 0, zoom / pillars kept", n.shift, o.zoom);
            CHECK2(!n.crop ? n.frustum == o.frustum : fabs(n.frustum - 1.0f / n.zoom) < 1e-6f, "Off: the frustum for the zoom", n.frustum, n.zoom);
            CHECK2(n.frustum <= o.frustum + 1e-6f, "Off: never a narrower frustum needed than with the shift", n.frustum, o.frustum);
            c.fov = 0.61086524f, c.aspect = 0.78125f * WsShape(kSizes[si][0], kSizes[si][1]), c.zoom = n.zoom, c.nearZ = 50.0f, c.farZ = 40000.0f;
            Finals(&c, n.shift, 1, &skin, &r, &hh);
            Project(&skin, 300.0f, 400.0f, 2000.0f, ps);
            Project(&r, 300.0f, 400.0f, 2000.0f, pr);
            Project(&hh, 300.0f, 400.0f, 2000.0f, ph);
            CHECK2(fabs(pr[1] - ps[1]) < 1e-5f && fabs(ph[1] - ps[1]) < 1e-5f, "Off: every path agrees", pr[1], ps[1]);
        }
}

// 4. the guards and the words
static void TestGuards(void)
{
    float out = 123.0f;
    const float nan = (float)sqrt(-1.0);
    int known;
    CHECK(!WsCullShift(0.0f, 7.0f, &out) && out == 123.0f, "no shift: the matrix as built");
    CHECK(!WsCullShift(nan, 7.0f, &out) && out == 123.0f, "NaN: as built");
    CHECK(!WsCullShift(1.5f, 7.0f, &out) && !WsCullShift(-1.01f, 7.0f, &out) && out == 123.0f, "beyond +-1: as built");
    CHECK(!WsCullShift(0.05f, 0.0f, &out) && !WsCullShift(0.05f, -7.0f, &out) && !WsCullShift(0.05f, nan, &out) && out == 123.0f,
          "a bad div: as built");
    CHECK(WsCullShift(0.0506f, 7.0f, &out) && fabs(out - 0.0506f / 7.0f) < 1e-9f, "div 7: m21 / 7");
    CHECK(WsCullShift(-0.0506f, 1.9f, &out) && fabs(out + 0.0506f / 1.9f) < 1e-9f, "div 1.9: m21 / 1.9 (either sign)");
    CHECK(WsShiftParse("", &known) == WS_SHIFT_ALL && known, "CutsceneShift: empty = All");
    CHECK(WsShiftParse(" all ", &known) == WS_SHIFT_ALL && known && WsShiftParse("1", &known) == WS_SHIFT_ALL && known &&
          WsShiftParse("On", &known) == WS_SHIFT_ALL && known, "CutsceneShift: All / 1 / On");
    CHECK(WsShiftParse("Off", &known) == WS_SHIFT_OFF && known && WsShiftParse("0", &known) == WS_SHIFT_OFF && known &&
          WsShiftParse("none", &known) == WS_SHIFT_OFF && known, "CutsceneShift: Off / 0 / None");
    CHECK(WsShiftParse("Bodies", &known) == WS_SHIFT_ALL && !known, "CutsceneShift: other text = All, not known");
    CHECK(!strcmp(kWsShiftIni[WS_SHIFT_ALL], "All") && !strcmp(kWsShiftIni[WS_SHIFT_OFF], "Off"), "CutsceneShift: the ini words");
}

// 6. stage 1c: the frustum outside a crop (CameraBuildFrustum 0x41CC30: half-width w = tan(fov / 2) near, half-height
// h = w aspect, at the near plane) against the view 0x41CB60 draws (half-width near / m00, half-height near / m11)
static void TestFrustum(void)
{
    int si, fi, k, aspectOnlyShort = 0, n = 0;
    static const float kZoomK[] = { 1.0f, 0.8f, 1.25f };  // Hor+ G alone, and with a wider / narrower FOV row on top
    for (si = 0; si < NSIZES; ++si)
        for (fi = 0; fi < (int)(sizeof kFov / sizeof kFov[0]); ++fi)
            for (k = 0; k < 3; ++k) {
                Cam c;
                M44 pb;
                float fov2, w0, h0, w1, h1, vw, vh, wa, ha;
                const float G = WsShape(kSizes[si][0], kSizes[si][1]);
                c.fov = kFov[fi], c.aspect = 0.78125f * G, c.zoom = G * kZoomK[k], c.nearZ = 50.0f, c.farZ = 40000.0f;
                ProjB(&c, &pb, 1.0f);
                vw = c.nearZ / pb.m[0][0], vh = c.nearZ / pb.m[1][1];            // the drawn view at the near plane
                w0 = (float)tan(c.fov * 0.5f) * c.nearZ, h0 = w0 * c.aspect;     // the game's frustum
                wa = w0, ha = h0 / (c.zoom < 1.0f ? c.zoom : 1.0f);              // the report's wording: the aspect / zoom only
                if (WsFrustumFov(c.fov, c.zoom, &fov2)) {
                    w1 = (float)tan(fov2 * 0.5f) * c.nearZ, h1 = w1 * c.aspect;  // v3.63: built with fov'
                    ++n;
                    CHECK2(c.zoom < 1.0f, "1c: widened only when zoom < 1", c.zoom, G);
                } else {
                    w1 = w0, h1 = h0;
                    CHECK2(!(c.zoom < 0.9999f), "1c: as built only when zoom >= 1", c.zoom, G);
                }
                if (c.zoom < 0.9999f) {  // Hor+ wider than 4:3: the game's frustum is short both ways
                    CHECK2(w0 < vw * 0.9999f && h0 < vh * 0.9999f, "1c: v3.62's frustum is narrower than the view", w0, vw);
                    CHECK2(fabs(w1 - vw) < 1e-4f * vw && fabs(h1 - vh) < 1e-4f * vh, "1c: v3.63's frustum = the drawn view", w1, vw);
                    if (wa < vw * 0.9999f) ++aspectOnlyShort;
                    CHECK2(fabs(ha - vh) < 1e-4f * vh, "1c: the aspect alone fixes only the height", ha, vh);
                } else {
                    CHECK2(w1 == w0 && h1 == h0 && w0 >= vw * 0.9999f && h0 >= vh * 0.9999f, "1c: zoom >= 1: the game's frustum holds the view", w0, vw);
                }
            }
    CHECK(aspectOnlyShort > 0, "1c: widening the aspect alone leaves the sides short");
    {
        float out = 9.0f;
        const float nan = (float)sqrt(-1.0);
        CHECK(!WsFrustumFov(0.61f, nan, &out) && !WsFrustumFov(0.61f, 0.0f, &out) && !WsFrustumFov(nan, 0.5f, &out) &&
              !WsFrustumFov(3.2f, 0.5f, &out) && out == 9.0f, "1c: bad zoom / fov: as built");
        CHECK(WsFrustumFov(3.1f, 0.06f, &out) && out <= WS_FOV_MAX, "1c: never above CameraSetFov's ceiling");
    }
    printf("frustum (1c): %d widened cases; the aspect alone leaves the sides short in %d\n", n, aspectOnlyShort);
}

// 5. the preview sheet's matrices (JSON): vanilla 4:3 with bars, v3.62 and v3.63 No Bars at 2560x1440
static void PrintM(const char *name, const M44 *m, int last)
{
    int i, j;
    printf("  \"%s\": [", name);
    for (i = 0; i < 4; ++i)
        for (j = 0; j < 4; ++j) printf("%.9g%s", m->m[i][j], i == 3 && j == 3 ? "" : ", ");
    printf("]%s\n", last ? "" : ",");
}
static void Dump(void)
{
    WsCut o, v;
    Cam c;
    M44 skin, r0, h0, r1, h1, vs, vr, vh;
    const int w = 2560, h = 1440;
    CutOf(w, h, 1, WS_NOBARS_PILLARS, &o);
    c.fov = 0.61086524f, c.aspect = 0.78125f * WsShape(w, h), c.zoom = o.zoom, c.nearZ = 50.0f, c.farZ = 40000.0f;
    Finals(&c, o.shift, 0, &skin, &r0, &h0);
    Finals(&c, o.shift, 1, &skin, &r1, &h1);
    v.zoom = 1.0f, v.shift = 0.0f;  // vanilla at 4:3 (G = 1, aspect 0.78125, no shift)
    c.aspect = 0.78125f, c.zoom = 1.0f;
    Finals(&c, 0.0f, 0, &vs, &vr, &vh);
    printf("{\n  \"w\": %d, \"h\": %d, \"zoom\": %.6f, \"shift\": %.6f, \"bar_top\": %d, \"bar_bot\": %d,\n", w, h, o.zoom, o.shift,
           WS_BAR_TOP, WS_BAR_BOT);
    PrintM("skin", &skin, 0);
    PrintM("rigid_v362", &r0, 0);
    PrintM("shadow_v362", &h0, 0);
    PrintM("rigid_v363", &r1, 0);
    PrintM("shadow_v363", &h1, 0);
    PrintM("vanilla43", &vs, 1);
    printf("}\n");
}

int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "--dump")) {
        Dump();
        return 0;
    }
    TestPaths();
    TestSink();
    TestOff();
    TestGuards();
    TestFrustum();  // stage 1c
    printf("ws363_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
