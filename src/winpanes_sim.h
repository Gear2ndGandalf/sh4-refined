// v3.63 WP363: pure rules of Room 302's window look-out at full pan, Stretch Panes (widescreen.inc / winpanes.inc;
// native test test\wp363_test.c, test\build_wp363_test.cmd; the mock-up tools\wp363_dump.c + tools\wp363_mockup.py).
// No game addresses, no Windows headers: the callers pass the game's values in.
//
// The user (QA 5 of v3.62): "I do not suppose there is a way you can have the full viewing scope work seamlessly with
// only the one frame on each end though." Decision (2026-11-29, staging\aspect_research\REPORT.md section 2, question 3;
// R0_window_columns.md): Stretch Panes.
//
// The frame picture (EventDraw2DFrame 0x54C690, decomp src/haunting/evlook_54b9e0.c; checked in the stock exe):
//   x0 = -256.5 - 256 yaw (canvas units, pre-offset: the flush adds OFS_X later), x1 = x0 + 1024, y1 = y0 + 1024.
//   Block 1 = the dirty glass (tw_cars.bin:4:1, 256 x 256 DXT3, about 22 % opaque, a darker vignette at its outer 40
//     texels): ONE quad, GfxQueueRect(x0, y0, x1, y1, u 0, v 0, u 1, v 1) = 6 vertices of a triangle list, flushed with
//     width / height 1.0 (u, v already 0 .. 1).
//   Block 2 = the wooden frame (tw_cars.bin:4:2, 256 x 128): four corner quads of 4 fan vertices, each 128 x 512 units:
//     left top / left bottom at x [x0, x0 + 128], right top / right bottom at x [x1 - 128, x1] (the opaque post in the
//     outer ~40 units, its shadow fading inward).
// Menus43 draws this 2D canvas squeezed by S = (W / H) / (4 / 3): the screen spans canvas x [256 - 256 S, 256 + 256 S].
// At 4:3 (S = 1) the frame's posts reach the screen's edges exactly at the stock pan ends (yaw +-1); wider, they cannot.
//
// Stretch Panes: the frame becomes E = 256 (S - 1) + WP_MARGIN canvas units wider on EACH side (E = 0 at 4:3: nothing is
// touched):
//   - the four post quads move out by E (left ones -E, right ones +E), their u / v / size unchanged;
//   - the glass quad is drawn as three quads split at texel columns u 56 | 184 of 256: the left part (224 units, u 0 ..
//     56) and the right part (288 units, u 184 .. 256) keep the stock 4 units per texel, only the plain middle (u 56 ..
//     184, the same 22 % smudge over every column) is widened from 512 to 512 + 2 E units.
// So at yaw -1 the left post's outer edge lies WP_MARGIN + 0.5 units beyond the screen's left edge, at yaw +1 the right
// post's WP_MARGIN - 0.5 beyond the right edge; the pan travel stays the stock +-256 units (the frame and the street
// move together); exactly one post at each end, nothing opaque stretched, nothing repeated, no black.
#ifndef WINPANES_SIM_H
#define WINPANES_SIM_H

#define WP_FRAME_W 1024.0f     // the frame picture's width and height (canvas units)
#define WP_POST_W 128.0f       // a post quad's width (canvas units)
#define WP_POST_H 512.0f       // a post quad's height
#define WP_X0_YAW0 (-256.5f)   // x0 at yaw 0: (1536 * 16 - 8) / 16 - 2048 + 256
#define WP_PAN 256.0f          // canvas units per yaw unit (0x200 - canvas width / 2)
#define WP_GLASS_TEXELS 256    // the glass texture's width (texels; 4 canvas units each)
#define WP_SPLIT_L 56          // texel column where the widened middle starts (R0: the reflections end at ~48)
#define WP_SPLIT_R 184         // texel column where it ends (R0: the right vignette starts at ~192)
#define WP_MARGIN 2.0f         // canvas units added past the screen edge at a pan end: with the stock -0.5 the right post's
                               // edge lies 1.5 units (>= 1.9 px at 480 lines, minus v3.42's half-pixel alignment) beyond
                               // the right edge, the left one 2.5 units: never a sliver of street beside a post
#define WP_TOL 1.0f            // the geometry checks' tolerance (canvas units)
#define WP_VSTRIDE 7           // floats a batch vertex: x y z rhw colour u v (0x12F6DE0, 28 bytes)
#define WP_GLASS_N 6           // vertices of the stock glass quad
#define WP_GLASS_OUT 18        // vertices drawn instead (three quads)
#define WP_POST_N 4            // vertices of a post quad (a fan)

enum { WP_PART_GLASS = 0, WP_PART_LT = 1, WP_PART_LB = 2, WP_PART_RT = 3, WP_PART_RB = 4, WP_PARTS = 5 };
#define WP_ALL ((1 << WP_PARTS) - 1)

// E: the extra width on each side at squeeze S (0: 4:3 or narrower, or a bad S: draw the stock frame)
static float WpExtra(float S)
{
    if (!(S > 1.001f) || !(S < 16.0f)) return 0.0f;
    return 256.0f * (S - 1.0f) + WP_MARGIN;
}

// The stock frame's left edge at this yaw (pre-offset canvas units)
static float WpStockX0(float yaw) { return WP_X0_YAW0 - WP_PAN * yaw; }

// One column of the glass: canvas x0 .. x1, u0 .. u1 (normalised, as the batch holds them)
typedef struct { float x0, x1, u0, u1; } WpCol;

// The glass's three columns for a stock frame [x0, x0 + 1024] widened by E on each side
static void WpGlassCols(float x0, float E, WpCol c[3])
{
    const float unit = WP_FRAME_W / (float)WP_GLASS_TEXELS;  // 4 canvas units per texel
    const float l = x0 - E, r = x0 + WP_FRAME_W + E;
    const float a = l + unit * (float)WP_SPLIT_L, b = r - unit * (float)(WP_GLASS_TEXELS - WP_SPLIT_R);
    c[0].x0 = l, c[0].x1 = a, c[0].u0 = 0.0f, c[0].u1 = (float)WP_SPLIT_L / (float)WP_GLASS_TEXELS;
    c[1].x0 = a, c[1].x1 = b, c[1].u0 = c[0].u1, c[1].u1 = (float)WP_SPLIT_R / (float)WP_GLASS_TEXELS;
    c[2].x0 = b, c[2].x1 = r, c[2].u0 = c[1].u1, c[2].u1 = 1.0f;
}

static float WpAbs(float a) { return a < 0.0f ? -a : a; }

// The batch's x / y extent; 0 when n < 1 or a value is not finite
static int WpExtent(const float *v, int n, float *x0, float *x1, float *y0, float *y1)
{
    int i;
    if (!v || n < 1) return 0;
    *x0 = *x1 = v[0];
    *y0 = *y1 = v[1];
    for (i = 0; i < n; ++i) {
        const float x = v[i * WP_VSTRIDE], y = v[i * WP_VSTRIDE + 1];
        if (!(x == x) || !(y == y) || WpAbs(x) > 1.0e6f || WpAbs(y) > 1.0e6f) return 0;
        if (x < *x0) *x0 = x;
        if (x > *x1) *x1 = x;
        if (y < *y0) *y0 = y;
        if (y > *y1) *y1 = y;
    }
    return 1;
}

// Guard 1 (R0): the glass batch is the stock quad: 6 vertices, every u and v exactly 0 or 1, the u = 0 vertices on its
// left edge and the u = 1 ones on its right (not mirrored), x and y spans 1024 +- WP_TOL. *x0 = its left edge.
// Returns NULL when it is, else the reason.
static const char *WpGlassCheck(const float *v, int n, float *x0)
{
    float a, b, c, d;
    int i;
    if (n != WP_GLASS_N) return "the glass batch is not 6 vertices";
    if (!WpExtent(v, n, &a, &b, &c, &d)) return "the glass batch's coordinates are not finite";
    if (WpAbs(b - a - WP_FRAME_W) > WP_TOL || WpAbs(d - c - WP_FRAME_W) > WP_TOL) return "the glass is not 1024 x 1024 units";
    for (i = 0; i < n; ++i) {
        const float *p = v + i * WP_VSTRIDE, u = p[5], t = p[6];
        if (!(u == 0.0f || u == 1.0f) || !(t == 0.0f || t == 1.0f)) return "the glass's u / v are not the stock 0 / 1";
        if (p[0] != (u == 0.0f ? a : b)) return "the glass's u does not run left to right";
    }
    *x0 = a;
    return 0;
}

// Guard 2 (R0): a post batch: 4 vertices, x span 128 +- WP_TOL, y span 512 +- WP_TOL, on the frame's own edge (the left
// posts start at the glass's x0, the right ones end at x0 + 1024; the game queues both from the same floats).
static const char *WpPostCheck(const float *v, int n, int part, float x0)
{
    float a, b, c, d;
    if (n != WP_POST_N) return "a post batch is not 4 vertices";
    if (!WpExtent(v, n, &a, &b, &c, &d)) return "a post batch's coordinates are not finite";
    if (WpAbs(b - a - WP_POST_W) > WP_TOL || WpAbs(d - c - WP_POST_H) > WP_TOL) return "a post is not 128 x 512 units";
    if (part == WP_PART_LT || part == WP_PART_LB) {
        if (WpAbs(a - x0) > 0.01f) return "a left post is not on the glass's left edge";
    } else if (part == WP_PART_RT || part == WP_PART_RB) {
        if (WpAbs(b - (x0 + WP_FRAME_W)) > 0.01f) return "a right post is not on the glass's right edge";
    } else
        return "not a post";
    return 0;
}

// The glass drawn as three quads: out (18 vertices) from the stock 6 (each column repeats the stock quad's vertices in
// the stock order, so y, z, rhw, colour and v are the game's own; only x and u change). The stock quad must have passed
// WpGlassCheck (its left edge x0).
static void WpGlassWrite(const float *in, float *out, float x0, float E)
{
    WpCol c[3];
    int k, i, j;
    WpGlassCols(x0, E, c);
    for (k = 0; k < 3; ++k)
        for (i = 0; i < WP_GLASS_N; ++i) {
            const float *p = in + i * WP_VSTRIDE;
            float *q = out + (k * WP_GLASS_N + i) * WP_VSTRIDE;
            const int right = p[5] != 0.0f;
            for (j = 0; j < WP_VSTRIDE; ++j) q[j] = p[j];
            q[0] = right ? c[k].x1 : c[k].x0;
            q[5] = right ? c[k].u1 : c[k].u0;
        }
}

// A post moved out: the left ones by -E, the right ones by +E (x only)
static float WpPostShift(int part, float E)
{
    if (part == WP_PART_LT || part == WP_PART_LB) return -E;
    if (part == WP_PART_RT || part == WP_PART_RB) return E;
    return 0.0f;
}
static void WpPostWrite(float *v, int n, int part, float E)
{
    const float dx = WpPostShift(part, E);
    int i;
    for (i = 0; i < n; ++i) v[i * WP_VSTRIDE] += dx;
}

// The widened frame's edges at this yaw and S (canvas units), and the screen's
static void WpFrameEdges(float yaw, float S, float *left, float *right)
{
    const float E = WpExtra(S), x0 = WpStockX0(yaw);
    *left = x0 - E;
    *right = x0 + WP_FRAME_W + E;
}
static void WpScreenEdges(float S, float *left, float *right)
{
    const float s = S > 1.0f ? S : 1.0f;
    *left = 256.0f - 256.0f * s;
    *right = 256.0f + 256.0f * s;
}

#endif
