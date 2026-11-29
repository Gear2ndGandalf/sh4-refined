// v3.61 WS361: pure rules of the widescreen cut-scenes and of Room 302's window look-out at full width
// (widescreen.inc; native test test\ws361_test.c, test\build_ws361_test.cmd). No game addresses, no Windows headers:
// the callers pass the game's values in.
//
// 1. Cut-scenes (USER_FEEDBACK_v360 issue 4; the session's follow-up "keep the full vanilla frame"): Vanilla Frame.
//    The draw camera's projection (0x41CB60 B / 0x41CA90 A, decomp src/camera/camera.c), row vectors (clip = v M, w = z):
//      m00 = zoom / tan(fov / 2),  m11 = zoom / (aspect * tan(fov / 2)),  y_ndc = m11 y / z + m21 (m21 = 0 stock).
//    SH4 Refined (CamAspect / CamZoomBits at 0x41D600 / 0x5A9360) sets aspect = 0.78125 G, zoom = G with the shape factor
//      G = (4/3) * H / W   (1 at 4:3, 0.8333 at 16:10, 0.75 at 16:9, 0.5625 at 2560x1080, 0.375 at 32:9):
//    the 4:3 height, wider sideways (Hor+): a cut-scene composed for 4:3 shows what lay beside its frame (Jasper).
//    What vanilla shows of a cut-scene: the 4:3 frame between the game's own cinema bars (CinemaBarsInit 0x4F4FB0: top
//    0x33, bottom 0x44 of the 448-row canvas, the same in every scene that draws them): rows 51 .. 380, 329 / 448 =
//    0.7344 of the height (the user's 16:9 shot: 827 of 1125 rows = 0.735), its centre 8.5 rows above the frame's.
//    Vanilla Frame shows exactly that picture, as large as the screen allows:
//      f = the vanilla picture's height (0.7344 with bars; 1 for a scene without bars, or 0 = fill: the hidden choice),
//      zoom z = min(1, G / f): the screen shows G / z >= f of the 4:3 height and 1 / z >= 1 of its width;
//      when z < 1 (wider than the vanilla picture: 21:9, 32:9; a scene without bars at 16:9) black pillars of
//      (1 - z) / 2 of the screen width on each side keep the width at exactly the 4:3 frame's;
//      the lens shift m21 = s puts the vanilla picture's centre on the screen's centre (else 16:9's 0.75 window,
//      centred on the frame, would shave 5 rows off the top of the 51 .. 380 picture), never past the frame's own edge.
//    Nothing vanilla showed between its bars is lost; nothing beside the 4:3 frame shows; the bars are left out. The
//    frustum (0x41CC30) ignores zoom and shift: it is built with the aspect x (1 + |s|) / z so it holds the whole view.
// 2. The cinema bars (0x4F4870) are left out while Vanilla Frame is on; pillars are drawn at 0x4EFC65 when needed.
// 3. Room 302's window look-out (USER_FEEDBACK_v360 improvement 1). Its 2D frame picture (EventDraw2DFrame 0x54C690) is
//    1024 x 1024 canvas units on the 512 x 448 canvas, left edge x0 = -256.5 - 256 * yaw (yaw -1 .. 1; the 3D view turns
//    0.829 rad per unit), so at 4:3 it pans by exactly its slack. Menus43 draws the canvas squeezed by S = (W/H) / (4/3)
//    (the 4:3 area in the middle, the picture's true proportions over the Hor+ scenery): the screen spans canvas
//    x in [256 - 256 S, 256 + 256 S]. The picture covers it while
//      x0 <= 256 - 256 S - m   and   x0 + 1024 >= 256 + 256 S + m      (m = margin, canvas units)
//    so yaw is held to [-L, L], L = min(512.5 - 256 S - m, 511.5 - 256 S - m) / 256, 0 .. 1 (16:10 0.79, 16:9 0.66,
//    21:9 0.22, 32:9 0: no horizontal pan, the picture is narrower than the screen and black covers beyond it).
#ifndef WS_SIM_H
#define WS_SIM_H

// ---------------------------------------------------------------- 1. the ini values and the cut-scene camera
enum { WS_CUT_WIDE = 0, WS_CUT_VANILLA = 1, WS_CUT_N = 2 };  // the row's values (row order: Vanilla Frame first)
static const char *const kWsCutIni[WS_CUT_N] = { "Wide", "Vanilla" };  // the ini words ([Window] CutsceneView)
enum { WS_NOBARS_PILLARS = 0, WS_NOBARS_FILL = 1, WS_NOBARS_N = 2 };  // a scene without bars (hidden [Window] CutsceneNoBars)
static const char *const kWsNoBarsIni[WS_NOBARS_N] = { "Pillars", "Fill" };

static int WsLower(int c) { return c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c; }
static int WsSame(const char *a, const char *b)  // case-blind, leading / trailing blanks ignored in a
{
    const char *e;
    if (!a || !b) return 0;
    while (*a == ' ' || *a == '\t') ++a;
    e = a;
    while (*e) ++e;
    while (e > a && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n')) --e;
    while (a < e && *b && WsLower((unsigned char)*a) == WsLower((unsigned char)*b)) ++a, ++b;
    return a == e && !*b;
}
// [Window] CutsceneView: Vanilla / Wide (the row's words), also 1 / 0, the screen words and the first build's Fill;
// empty = the default (Vanilla). *known = 0 for any other text (read as Vanilla).
static int WsCutParse(const char *s, int *known)
{
    *known = 1;
    if (!s || !*s || WsSame(s, "Vanilla") || WsSame(s, "Vanilla Frame") || WsSame(s, "1") || WsSame(s, "On") ||
        WsSame(s, "Fill") || WsSame(s, "Fill Screen"))
        return WS_CUT_VANILLA;
    if (WsSame(s, "Wide") || WsSame(s, "0") || WsSame(s, "Wide + Bars") || WsSame(s, "Off")) return WS_CUT_WIDE;
    *known = 0;
    return WS_CUT_VANILLA;
}
// hidden [Window] CutsceneNoBars: Pillars (default) / Fill; *known as above
static int WsNoBarsParse(const char *s, int *known)
{
    *known = 1;
    if (!s || !*s || WsSame(s, "Pillars") || WsSame(s, "0")) return WS_NOBARS_PILLARS;
    if (WsSame(s, "Fill") || WsSame(s, "1")) return WS_NOBARS_FILL;
    *known = 0;
    return WS_NOBARS_PILLARS;
}

// The shape factor G = (4/3) H / W of a w x h game picture (1 for a bad size), as sh4windowmod.c's GameShape.
static float WsShape(int w, int h) { return w > 0 && h > 0 ? (4.0f / 3.0f) * (float)h / (float)w : 1.0f; }

#define WS_CANVAS_H 448        // the 2D canvas's rows (RenderGetCanvasHeight 0x55A0D0)
#define WS_BAR_TOP 0x33        // CinemaBarsInit 0x4F4FB0: the top bar's rows
#define WS_BAR_BOT 0x44        // and the bottom bar's

// The vanilla picture of this frame: the bars the game draws now (rows of the 448-row canvas, from the live bar records;
// out of range = the stock 0x33 / 0x44), or none. *f = its height / the 4:3 height (0 = fill the screen), *c = its
// centre against the frame's in 4:3 NDC (y down: negative = above the centre).
static void WsVanillaPicture(int bars, int top, int bot, int noBars, float *f, float *c)
{
    if (!bars) {
        *f = noBars == WS_NOBARS_FILL ? 0.0f : 1.0f;
        *c = 0.0f;
        return;
    }
    if (top < 0 || bot < 0 || top + bot >= WS_CANVAS_H - 8) top = WS_BAR_TOP, bot = WS_BAR_BOT;  // (a strange record)
    *f = (float)(WS_CANVAS_H - top - bot) / (float)WS_CANVAS_H;
    *c = (float)(top - bot) / (float)WS_CANVAS_H;
}

typedef struct {
    float zoom;     // the camera's zoom
    float shift;    // m21 of both projections (screen NDC, y down)
    float frustum;  // the camera aspect's factor while the frustum is built (1: as it is)
    float pillar;   // black on each side, a fraction of the screen width (0: none)
    int crop;       // 1: Vanilla Frame is on in this frame (no bars; the cut-scene camera's own rule)
} WsCut;

// The cut-scene camera of this frame. shape = G; mode = WS_CUT_*; scene = 1 in a story cut-scene's camera frame (not
// Room 302's window / peephole views, not play); f / c = WsVanillaPicture.
static void WsCutFrame(float shape, int mode, int scene, float f, float c, WsCut *o)
{
    float h, lim;
    if (!(shape > 0.05f && shape <= 4.0f)) shape = 1.0f;  // (a bad size: the stock 4:3 zoom)
    o->zoom = shape, o->shift = 0.0f, o->frustum = 1.0f, o->pillar = 0.0f, o->crop = 0;
    if (mode != WS_CUT_VANILLA || !scene || !(shape < 0.999f)) return;  // play, a view, 4:3, Wide + Bars: Hor+ as before
    o->crop = 1;
    o->zoom = f > 0.0f && shape / f < 1.0f ? shape / f : 1.0f;      // z = min(1, G / f)
    h = shape / o->zoom;                                             // the height shown, of the 4:3 height (>= f)
    lim = 1.0f - h;                                                  // never past the 4:3 frame's top / bottom
    if (lim < 0.0f) lim = 0.0f;
    if (c > lim) c = lim;
    if (c < -lim) c = -lim;
    o->shift = -c / h;                                               // the vanilla picture's centre to the screen's
    o->frustum = (1.0f + (o->shift < 0.0f ? -o->shift : o->shift)) / o->zoom;
    o->pillar = o->zoom < 0.9995f ? 0.5f * (1.0f - o->zoom) : 0.0f;
}

// The 4:3 frame's rows a frame shows (4:3 NDC y, down positive: -1 = the frame's top row, 1 = its bottom) and the width
// shown of the 4:3 width after the pillars. For the log, the test and the preview sheet.
static void WsCutShows(float shape, const WsCut *o, float *y0, float *y1, float *wide)
{
    float h;
    if (!(shape > 0.05f && shape <= 4.0f)) shape = 1.0f;
    h = shape / o->zoom;                     // the screen's height in 4:3 heights
    *y0 = -h - o->shift * h;                 // screen NDC -1 / +1 back to 4:3 NDC: (ndc - shift) * h
    *y1 = h - o->shift * h;
    *wide = (1.0f / o->zoom) * (1.0f - 2.0f * o->pillar);  // the 4:3 widths between the pillars
}
// the pillar width in pixels on a w-wide screen (a whole pixel more than the exact edge: never a sliver of the outside)
static int WsPillarPx(int w, float pillar)
{
    float x;
    int n;
    if (w <= 0 || !(pillar > 0.0f)) return 0;
    x = pillar * (float)w;
    n = (int)x;
    if ((float)n < x) ++n;
    return n > w / 2 ? w / 2 : n;
}

// ---------------------------------------------------------------- 3. the window look-out
#define WS_PIC_W 1024.0f        // the frame picture's width in canvas units (EventDraw2DFrame: px .. px + 1024)
#define WS_PIC_X0 (-256.5f)     // its left edge at yaw 0: (1536 * 16 - 8) / 16 - 2048 + 256
#define WS_PIC_PAN 256.0f       // canvas units per yaw unit (0x200 - canvas width / 2)
#define WS_MARGIN_PX 1.0f       // the margin m, screen pixels

// The canvas -> screen factor (pixels per canvas unit) of Menus43's interface set: w / (512 S).
static float WsCanvasK(int w, float S) { return w > 0 && S > 0.0f ? (float)w / (512.0f * S) : 0.0f; }

// L: the yaw limit at squeeze S (1 = no squeeze: the stock +-1) for a w-pixel-wide target
static float WsLookYawLimit(float S, int w)
{
    float m, l, r, L;
    if (!(S > 1.001f) || w <= 0) return 1.0f;
    m = WS_MARGIN_PX * 512.0f * S / (float)w;
    l = (-WS_PIC_X0 + 256.0f - 256.0f * S - m) / WS_PIC_PAN;               // x0 <= 256 - 256 S - m  <=>  yaw >= -l
    r = (WS_PIC_X0 + WS_PIC_W - 256.0f - 256.0f * S - m) / WS_PIC_PAN;     // x0 + 1024 >= 256 + 256 S + m  <=>  yaw <= r
    L = l < r ? l : r;
    if (L > 1.0f) L = 1.0f;
    if (L < 0.0f) L = 0.0f;
    return L;
}

// yaw held to [-L, L] (NaN stays NaN, as the stock clamp leaves it)
static float WsClampYaw(float yaw, float L)
{
    if (yaw > L) return L;
    if (yaw < -L) return -L;
    return yaw;
}

// The frame picture's screen edges (pixel edges; the canvases are aligned since v3.42) at this yaw
static void WsLookPicture(int w, float S, float yaw, float *left, float *right)
{
    const float k = WsCanvasK(w, S > 1.0f ? S : 1.0f), x0 = WS_PIC_X0 - WS_PIC_PAN * yaw;
    *left = 0.5f * (float)w + (x0 - 256.0f) * k;
    *right = 0.5f * (float)w + (x0 + WS_PIC_W - 256.0f) * k;
}

// Black beyond the picture: the widths of [0, left) and [w - right, w) to cover (0 = the picture covers that side).
// As views_sim.h's pillars: half a pixel over the picture's edge (ceil(edge + 0.5)), never more than half the screen.
static int WsLookSides(int w, float S, float yaw, int *left, int *right)
{
    float a, b;
    *left = *right = 0;
    if (w <= 0 || !(S > 1.001f)) return 0;
    WsLookPicture(w, S, yaw, &a, &b);
    if (a > -0.5f) {
        const float x = a + 0.5f;
        *left = (int)x + ((float)(int)x < x ? 1 : 0);
    }
    if (b < (float)w + 0.5f) {
        const float x = (float)w - b + 0.5f;
        *right = (int)x + ((float)(int)x < x ? 1 : 0);
    }
    if (*left > w / 2) *left = w / 2;
    if (*right > w / 2) *right = w / 2;
    if (*left < 0) *left = 0;
    if (*right < 0) *right = 0;
    return *left > 0 || *right > 0;
}

#endif
