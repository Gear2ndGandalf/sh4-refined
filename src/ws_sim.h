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
// v3.62 WS362 (USER_FEEDBACK_v361 QA 7, QA 8, improvement 2; staging/v362_feedback/w1_wide/PLAN.md):
// 4. The sides of a cut-scene narrower than the screen (21:9, 32:9; a scene without bars at 16:9) are no longer a black
//    box by default: Display > Cut-scene Sides = Ambient (default) / Black ([Window] CutsceneSides). Ambient fills each
//    side with the picture's own edge, mirrored at the join (the first column next to the picture is the picture's edge
//    column), stretched when the side is wider than the band it mirrors, blurred (a 48 x 64 px box at 1080 lines, made
//    of four passes over the game's own frame copy, below) and darkened outward (WsAmbShade): no content beyond the 4:3
//    frame is shown (every sample is proven to lie inside the picture or inside the side itself), no hard edge, and it
//    moves with the scene. The passes, each over the frame copy 0x4036E0 made right before it:
//      0  X: the band mirrored into the side, WS_AMB_NA taps WS_AMB_SA px apart, inward (never past the picture's far end)
//      1  Y: the side blurred down / up, WS_AMB_NB taps WS_AMB_SB px apart (inside the side; rows clamped to the screen)
//      2  Y: again, WS_AMB_NC taps WS_AMB_SC px apart (with pass 1: a 64 px box of taps 2 px apart, no comb)
//      3  the shade: the side multiplied by WsAmbShade (no copy; untextured)
//    Each tap of a pass is drawn over the one before with alpha 1 / (i + 1): the plain mean of the taps.
// 5. The window look-out at full pan (QA 8): the pan is the stock +-1 at every shape again ([Window] WindowViewPan =
//    Full, default; Frame = v3.61's held pan); where the frame picture does not reach the screen's edge (beyond its outer
//    post) the post's outer band (WS_LOOK_BAND canvas units, the frame's own pixels on the screen) is drawn on past its
//    end, mirrored tile by tile, slightly darker outward: the window's opening is untouched (the 2D frame and the
//    street behind it are drawn as before), so the view through it is the 4:3 view at every yaw.
//    v3.63 WP363: WindowViewPan = Stretch is the new default (winpanes_sim.h: the glass wider, one post at each screen
//    edge at the pan ends); Full (above) is what a Stretch frame falls back to when a check fails.

// v3.66 CS366 (staging/v365_next/cutscenes/DESIGN.md r1; the user's answers of 2026-12-01):
// 6. Cut-scene View = Full Width (WS_CUT_FILL, ini word FullWidth): No Bars' crop with f = 0 for every scene: the 4:3
//    frame's width always spans the screen (zoom 1, no pillars), the height shown is G of the 4:3 height, centred on the
//    vanilla picture's centre as far as the frame allows (top / bottom cut at 21:9 / 32:9). The old word "Fill" stays
//    No Bars (v3.61's first build wrote it).
// 7. The peep records' lead-in scenes (d_050 = scene 0x32 of the door viewer 0x61B6B8, d_055 = scene 0x37 of Eileen's
//    hole 0x61B86C) are story scenes, not mask views: WsPeepLeadIn. The mask views (0x4B / 0x65) stay views.
// 8. Room 302's window story looks (the look-out record with [0x10A5850] set) draw no cinema bars at a wide shape
//    unless Black Bars: WsWinStoryBarsOff.
// 9. The memory flashes (scenes 0x16 / 0x17 / 0x18, the full-canvas demo022_flash sprite drawn from 0x507CF4) are
//    drawn at the cut-scene picture's own scale: WsFlashRoute / WsFlashRect.
// v3.70.1 P3 (staging/options_layout/v3701/WIDESCREEN_WORDS.md; the user, 2026-12-03): the row is Cutscenes with the
// values Original / Zoom / Full Width (default Full Width, ini Original / Zoom / FullWidth):
// - Zoom = v3.61's No Bars (WS_CUT_VANILLA, the same look; ini Zoom, the old Vanilla / 1 / On / No Bars read as Zoom).
// - Black Bars (v3.60's Hor+ view with the game's bars) is gone: Wide / 0 / Off / Black Bars read as Full Width.
// - Original (WS_CUT_ORIGINAL, the old enum slot 0 of Black Bars) is new: the whole 4:3 frame in the middle, the game's
//   own bars drawn as the game draws them: WsCutFrame's crop with f = 1 in every scene (zoom = G: the 4:3 height over
//   the screen's height, the 4:3 width between black pillars, shift 0), the bars kept (WsCutKeepsBars). Views (Room
//   302's window / peephole / hole) stay views with the game's bars, as Black Bars kept them.
// - The old words are rewritten once to the new ones at the start (WsCutIniWord), the value kept (Wide: Full Width).
// - At 4:3 (and narrower) the three Wide Screen rows are grey "Only for wide screens." (WsNarrow).
#ifndef WS_SIM_H
#define WS_SIM_H

// ---------------------------------------------------------------- 1. the ini values and the cut-scene camera
// the row's values (row order: No Bars, Black Bars, Full Width); v3.66 CS366: + WS_CUT_FILL
// v3.70.1 P3: the row's order and ini words are Original (0) / Zoom (1) / Full Width (2) = the enum; Black Bars
// (WS_CUT_WIDE, slot 0 until v3.70.0) is gone, Original takes its slot; WS_CUT_ZOOM names v3.61's WS_CUT_VANILLA.
enum { WS_CUT_ORIGINAL = 0, WS_CUT_VANILLA = 1, WS_CUT_FILL = 2, WS_CUT_N = 3 };
#define WS_CUT_ZOOM WS_CUT_VANILLA
#define WS_CUT_DEFAULT WS_CUT_FILL  // v3.70.1 P3: a new install and an ini without the key (was Vanilla)
static const char *const kWsCutIni[WS_CUT_N] = { "Original", "Zoom", "FullWidth" };  // the ini words ([Window] CutsceneView)  // v3.66 CS366: + FullWidth  // v3.70.1 P3: Original, Zoom (were Wide, Vanilla)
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
// [Window] CutsceneView (v3.70.1 P3): Original / Zoom / FullWidth (the row's ini words, also the screen words);
// the old words still read: Vanilla, Vanilla Frame, 1, On, Fill, Fill Screen, No Bars = Zoom (v3.61's No Bars look);
// Wide, 0, Off, Wide + Bars, Black Bars = Full Width (Black Bars is gone, the user's "Omit Wide View", 2026-12-03).
// Empty (no key) = the default, Full Width. *known = 0 for any other text (read as the default, Full Width).
static int WsCutParse(const char *s, int *known)
{
    *known = 1;
    if (!s || !*s) return WS_CUT_DEFAULT;  // v3.70.1 P3: was Vanilla
    if (WsSame(s, "Original")) return WS_CUT_ORIGINAL;  // v3.70.1 P3
    if (WsSame(s, "FullWidth") || WsSame(s, "Full Width")) return WS_CUT_FILL;  // v3.66 CS366
    if (WsSame(s, "Zoom") || WsSame(s, "Vanilla") || WsSame(s, "Vanilla Frame") || WsSame(s, "1") || WsSame(s, "On") ||
        WsSame(s, "Fill") || WsSame(s, "Fill Screen") || WsSame(s, "No Bars"))  // v3.62 WS362: + the screen word  // v3.70.1 P3: + Zoom
        return WS_CUT_ZOOM;
    if (WsSame(s, "Wide") || WsSame(s, "0") || WsSame(s, "Wide + Bars") || WsSame(s, "Off") || WsSame(s, "Black Bars") ||
        WsSame(s, "Wide View"))  // v3.70.1 P3: Black Bars is gone: its words read as Full Width
        return WS_CUT_FILL;
    *known = 0;
    return WS_CUT_DEFAULT;  // v3.70.1 P3: was Vanilla
}
// v3.70.1 P3: the word to write back once at the start: NULL = leave the key as it is (missing, already the ini word
// of its value, or unknown: the unknown text is only logged); else kWsCutIni[value] (an old word: Vanilla -> Zoom,
// Wide -> FullWidth, Full Width -> FullWidth ...). The value never changes.
static const char *WsCutIniWord(const char *s)
{
    int known, v;
    if (!s || !*s) return 0;
    v = WsCutParse(s, &known);
    if (!known || WsSame(s, kWsCutIni[v])) return 0;
    return kWsCutIni[v];
}
// v3.70.1 P3: 1 = this frame keeps the game's own cinema bars in a crop (Original; Zoom and Full Width leave them out)
static int WsCutKeepsBars(int mode) { return mode == WS_CUT_ORIGINAL; }
// v3.70.1 P3: 1 = a w x h game picture is no wider than 4:3 (the three Wide Screen rows are grey: "Only for wide
// screens."); the same 4:3 test as WsCutFrame's (G = (4/3) H / W >= 0.999); a bad size counts as 4:3.
static float WsShape(int w, int h);
static int WsNarrow(int w, int h) { return !(WsShape(w, h) < 0.999f); }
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
// v3.66 CS366: Full Width (WS_CUT_FILL) is the same crop with f = 0 (zoom 1: the 4:3 width over the whole screen, no
// pillars), centred on c (the vanilla picture's centre) as far as the frame allows.
static void WsCutFrame(float shape, int mode, int scene, float f, float c, WsCut *o)
{
    float h, lim;
    if (!(shape > 0.05f && shape <= 4.0f)) shape = 1.0f;  // (a bad size: the stock 4:3 zoom)
    o->zoom = shape, o->shift = 0.0f, o->frustum = 1.0f, o->pillar = 0.0f, o->crop = 0;
    if (mode < 0 || mode >= WS_CUT_N || !scene || !(shape < 0.999f)) return;  // play, a view, 4:3: Hor+ as before  // v3.66 CS366: + FILL  // v3.70.1 P3: + Original (Black Bars gone)
    if (mode == WS_CUT_FILL) f = 0.0f;  // v3.66 CS366: Full Width fills the width in every scene
    if (mode == WS_CUT_ORIGINAL) f = 1.0f, c = 0.0f;  // v3.70.1 P3: Original: the whole 4:3 frame (its bars drawn on it) in every scene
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

// ---------------------------------------------------------------- 4. v3.62 WS362: the cut-scene sides
enum { WS_SIDES_AMBIENT = 0, WS_SIDES_BLACK = 1, WS_SIDES_N = 2 };       // the row's order (Ambient first, the default)
static const char *const kWsSidesIni[WS_SIDES_N] = { "Ambient", "Black" };  // [Window] CutsceneSides
// [Window] CutsceneSides: Ambient / Black (also 1 / 0, On / Off); empty = Black; *known = 0 for any other text (Black)
// v3.63 WS363 (aspect_research REPORT stage 4, the user 2026-11-29): the default is Black (was Ambient), Ambient hidden
static int WsSidesParse(const char *s, int *known)
{
    *known = 1;
    if (!s || !*s) return WS_SIDES_BLACK;  // v3.63 WS363: was Ambient
    if (WsSame(s, "Ambient") || WsSame(s, "1") || WsSame(s, "On")) return WS_SIDES_AMBIENT;
    if (WsSame(s, "Black") || WsSame(s, "0") || WsSame(s, "Off")) return WS_SIDES_BLACK;
    *known = 0;
    return WS_SIDES_BLACK;  // v3.63 WS363: was Ambient
}
enum { WS_PAN_FULL = 0, WS_PAN_FRAME = 1, WS_PAN_STRETCH = 2, WS_PAN_N = 3 };  // v3.63 WP363: + Stretch
static const char *const kWsPanIni[WS_PAN_N] = { "Full", "Frame", "Stretch" };   // hidden [Window] WindowViewPan
// hidden [Window] WindowViewPan: Stretch (v3.63 WP363, default: the stock +-1, the window's glass wider so its posts
// reach the screen's edges at the pan ends; winpanes_sim.h) / Full (v3.62: the stock +-1, the frame drawn on past its
// end) / Frame (v3.61: the pan held so the frame covers the screen); empty = Stretch; *known = 0 for any other text
// (Stretch). v3.62's words still read as they did (Full / 1, Frame / 0).
static int WsPanParse(const char *s, int *known)
{
    *known = 1;
    if (!s || !*s || WsSame(s, "Stretch") || WsSame(s, "Stretch Panes") || WsSame(s, "2")) return WS_PAN_STRETCH;  // v3.63 WP363
    if (WsSame(s, "Full") || WsSame(s, "1")) return WS_PAN_FULL;
    if (WsSame(s, "Frame") || WsSame(s, "0")) return WS_PAN_FRAME;
    *known = 0;
    return WS_PAN_STRETCH;  // v3.63 WP363: the default (was Full)
}

#define WS_AMB_REF_H 1080.0f    // the px sizes below are at 1080 lines (scaled by h / 1080)
#define WS_AMB_BAND 0.30f       // a side mirrors the picture's outer band, at most this share of the picture's width
#define WS_AMB_NA 16            // pass 0 (X): taps, px apart (inward): a 48 px box of the band
#define WS_AMB_SA 3.0f
#define WS_AMB_NB 8             // pass 1 (Y): taps, px apart: a 16 px box
#define WS_AMB_SB 2.0f
#define WS_AMB_NC 4             // pass 2 (Y): taps, px apart: with pass 1 a 64 px box (32 taps 2 px apart)
#define WS_AMB_SC 16.0f
#define WS_AMB_NEAR 0.78f       // the shade just beyond the feather (the picture's own brightness is 1)
#define WS_AMB_FEATHER 0.10f    // ... reached over this share of the side from 1 at the join: no step at the join
#define WS_AMB_FAR 0.22f        // ... at the screen's outer edge
#define WS_AMB_VIG 0.25f        // ... times 1 - VIG * yn^2 (yn = -1 top .. 1 bottom): darker toward the corners
#define WS_AMB_GX 8             // the shade grid: columns (non-linear in t) and rows of each side
#define WS_AMB_GY 6
#define WS_AMB_QMAX 64          // quads of one pass (both sides): pass 0 2 x 16, pass 1 2 x 8 x 3, pass 2 2 x 4 x 3
#define WS_AMB_PASSES 3         // passes with a copy before them (then the shade)

// One quad of a pass. dst: screen pixel edges; src: the frame copy's pixel coordinates (texel centres at .5) at the
// dst edges, linear in between (sx0 > sx1: mirrored); a = the tap's alpha 1 / (i + 1); tap = its index in the pass.
typedef struct { float dx0, dx1, dy0, dy1, sx0, sx1, sy0, sy1, a; int tap; } WsQuad;

static float WsAmbScale(int h) { return h > 0 ? (float)h / WS_AMB_REF_H : 1.0f; }
// the band a side mirrors (px of the picture): its width, never wider than the side (then a pure mirror) nor than
// WS_AMB_BAND of the picture
static float WsAmbBand(int side, int pic)
{
    float b = WS_AMB_BAND * (float)pic;
    if (b > (float)side) b = (float)side;
    return b < 1.0f ? 1.0f : b;
}
static int WsAmbPush(WsQuad *q, int *n, int qmax, float dx0, float dx1, float dy0, float dy1, float sx0, float sx1,
                     float sy0, float sy1, int tap)
{
    WsQuad *e;
    if (*n >= qmax) return 0;
    e = &q[(*n)++];
    e->dx0 = dx0, e->dx1 = dx1, e->dy0 = dy0, e->dy1 = dy1;
    e->sx0 = sx0, e->sx1 = sx1, e->sy0 = sy0, e->sy1 = sy1;
    e->a = 1.0f / (float)(tap + 1), e->tap = tap;
    return 1;
}
// The quads of pass p (0 .. 2) on a w x h screen whose sides are left / right px wide (0 = none there), the picture
// between them. Returns their number (both sides, tap by tap), 0 for a bad input or a full array.
// Pass 0 samples only the picture's own columns (left + 0.5 .. w - right - 0.5), passes 1 / 2 only the side's own columns,
// and every pass only rows 0.5 .. h - 0.5: a tap whose rows would leave the screen takes the edge row there.
static int WsAmbPass(int w, int h, int left, int right, int p, WsQuad *q, int qmax)
{
    const float s = WsAmbScale(h), H = (float)h;
    const int pic = w - left - right;
    int side, i, n = 0;
    if (w <= 0 || h < 8 || left < 0 || right < 0 || pic < 16 || p < 0 || p >= WS_AMB_PASSES || !q) return 0;
    for (side = 0; side < 2; ++side) {
        const int P = side ? right : left;
        const float x0 = side ? (float)(w - right) : 0.0f, x1 = side ? (float)w : (float)left;
        if (P <= 0) continue;
        if (p == 0) {
            const float B = WsAmbBand(P, pic);
            for (i = 0; i < WS_AMB_NA; ++i) {
                const float o = (float)i * WS_AMB_SA * s;  // inward, into the picture
                float j = side ? (float)(w - right) - 0.5f - o : (float)left + 0.5f + o;  // the join's sample
                const float fe = side ? j - B : j + B;                                    // the screen edge's sample
                const float lo = (float)left + 0.5f, hi = (float)(w - right) - 0.5f;      // the picture's texel centres
                float f = fe;
                if (f < lo) f = lo;  // (a band and taps longer than the picture: never past its far end)
                if (f > hi) f = hi;
                if (j < lo) j = lo;
                if (j > hi) j = hi;
                if (!WsAmbPush(q, &n, qmax, x0, x1, 0.0f, H, side ? j : f, side ? f : j, 0.0f, H, i)) return 0;
            }
        } else {
            const int N = p == 1 ? WS_AMB_NB : WS_AMB_NC;
            const float sp = (p == 1 ? WS_AMB_SB : WS_AMB_SC) * s;
            for (i = 0; i < N; ++i) {
                const float o = ((float)i - 0.5f * (float)(N - 1)) * sp;  // symmetric about the row
                float a = 0.5f - o, b = H - 0.5f - o;                    // dst rows whose source stays on the screen
                if (a < 0.0f) a = 0.0f;
                if (b > H) b = H;
                if (b < a) b = a;
                if (a > 0.0f && !WsAmbPush(q, &n, qmax, x0, x1, 0.0f, a, x0, x1, 0.5f, 0.5f, i)) return 0;  // top: row 0
                if (b > a && !WsAmbPush(q, &n, qmax, x0, x1, a, b, x0, x1, a + o, b + o, i)) return 0;
                if (b < H && !WsAmbPush(q, &n, qmax, x0, x1, b, H, x0, x1, H - 0.5f, H - 0.5f, i)) return 0;  // bottom
            }
        }
    }
    return n;
}
// The shade (pass 3: the side is multiplied by it): t = 0 at the join .. 1 at the screen's outer edge, yn = -1 (top) .. 1
static float WsAmbShade(float t, float yn)
{
    float u, k;
    if (!(t > 0.0f)) t = 0.0f;  // (NaN: the join's)
    if (t > 1.0f) t = 1.0f;
    if (!(yn > -1.0f)) yn = -1.0f;
    if (yn > 1.0f) yn = 1.0f;
    u = 1.0f - t;
    k = WS_AMB_FAR + (WS_AMB_NEAR - WS_AMB_FAR) * u * (2.0f - u) * u;  // u^2 (2 - u): slow near the join, then down
    k *= 1.0f - WS_AMB_VIG * yn * yn;
    if (t < WS_AMB_FEATHER) k += (1.0f - k) * (1.0f - t / WS_AMB_FEATHER);  // the feather: 1 at the join, every row
    return k;
}
// the shade grid's column c (0 .. WS_AMB_GX) as t: 0, the feather's end, then on to 1 by squares (denser near the join,
// where the shade changes fastest); the Gouraud shading between the columns is linear
static float WsAmbGridT(int c)
{
    float x;
    if (c <= 0) return 0.0f;
    if (c == 1) return WS_AMB_FEATHER;
    if (c >= WS_AMB_GX) return 1.0f;
    x = (float)(c - 1) / (float)(WS_AMB_GX - 1);
    return WS_AMB_FEATHER + (1.0f - WS_AMB_FEATHER) * x * x;
}
// ---------------------------------------------------------------- 5. v3.62 WS362: the window look-out at full pan
#define WS_LOOK_BAND 24.0f      // canvas units of the frame's outer post drawn on past its end (inside its opaque dark wood)
#define WS_LOOK_FAR 0.70f       // the extension's shade WS_LOOK_FADE canvas units from the frame's edge (1 at the edge)
#define WS_LOOK_FADE 256.0f
#define WS_LOOK_TMAX 96         // tiles (both sides): 32:9 needs 2 x 18 at most

// One tile beyond the frame picture, the full screen height: dst [dx0, dx1) px, its source columns sx0 / sx1 (at dx0 /
// dx1, texel centres at .5, linear between) and its shade k0 / k1 there.
typedef struct { float dx0, dx1, sx0, sx1, k0, k1; } WsTile;

static float WsLookShade(float dpx, float k)  // the shade dpx screen px beyond the frame's edge (k = px per canvas unit)
{
    float d = k > 0.0f ? dpx / k : 0.0f;
    if (!(d > 0.0f)) d = 0.0f;
    if (d > WS_LOOK_FADE) d = WS_LOOK_FADE;
    return 1.0f - (1.0f - WS_LOOK_FAR) * d / WS_LOOK_FADE;
}
static int WsLookTile(WsTile *t, int *n, int tmax, float dx0, float dx1, float sx0, float sx1, float k0, float k1)
{
    if (*n >= tmax) return 0;
    t[*n].dx0 = dx0, t[*n].dx1 = dx1, t[*n].sx0 = sx0, t[*n].sx1 = sx1, t[*n].k0 = k0, t[*n].k1 = k1;
    ++*n;
    return 1;
}
// The tiles that cover the screen beyond the frame picture at this yaw (w px wide, squeeze S): the post's outer band
// (WS_LOOK_BAND canvas units from the first column wholly inside the picture) mirrored at the edge, then alternately
// straight and mirrored, out to the screen's edge. *covL / *covR = the px covered on each side (0: the picture reaches
// that edge). Returns the number of tiles (0 also when nothing is needed or the input is bad).
static int WsLookExtend(int w, float S, float yaw, WsTile *t, int tmax, int *covL, int *covR)
{
    float a, b, k, bw;
    int n = 0, ia, ib, j;
    *covL = *covR = 0;
    if (w <= 0 || !(S > 1.001f) || !t || !(yaw == yaw)) return 0;
    k = WsCanvasK(w, S);
    bw = WS_LOOK_BAND * k;
    if (!(bw >= 1.0f)) return 0;
    WsLookPicture(w, S, yaw, &a, &b);
    ia = a > 0.0f ? (int)a + ((float)(int)a < a ? 1 : 0) : 0;   // the first column wholly inside the picture
    ib = b < (float)w ? (b > 0.0f ? (int)b : 0) : w;            // one past the last such column
    if (ia > w) ia = w;
    if (ib < 0) ib = 0;
    if ((float)(ib - ia) < 2.0f * bw + 2.0f) return 0;           // (a picture this narrow: the caller draws black)
    if (ia > 0) {  // left: from the edge column ia leftwards
        const float e = (float)ia + 0.5f;
        float xr = (float)ia;
        for (j = 0; xr > 0.0f; ++j) {
            const float xl = xr - bw > 0.0f ? xr - bw : 0.0f, run = xr - xl;
            const float kr = WsLookShade((float)ia - xr, k), kl = WsLookShade((float)ia - xl, k);
            if (j & 1) {  // straight: the band's inner end at the tile's right (continues the mirrored tile beside it)
                if (!WsLookTile(t, &n, tmax, xl, xr, e + bw - run, e + bw, kl, kr)) return 0;
            } else {      // mirrored: the edge column at the tile's right
                if (!WsLookTile(t, &n, tmax, xl, xr, e + run, e, kl, kr)) return 0;
            }
            xr = xl;
        }
        *covL = ia;
    }
    if (ib < w) {  // right: from the edge column ib - 1 rightwards
        const float e = (float)ib - 0.5f;
        float xl = (float)ib;
        for (j = 0; xl < (float)w; ++j) {
            const float xr = xl + bw < (float)w ? xl + bw : (float)w, run = xr - xl;
            const float kl = WsLookShade(xl - (float)ib, k), kr = WsLookShade(xr - (float)ib, k);
            if (j & 1) {
                if (!WsLookTile(t, &n, tmax, xl, xr, e - bw, e - bw + run, kl, kr)) return 0;
            } else {
                if (!WsLookTile(t, &n, tmax, xl, xr, e, e - run, kl, kr)) return 0;
            }
            xl = xr;
        }
        *covR = w - ib;
    }
    return n;
}

// ---------------------------------------------------------------- 6 .. 9. v3.66 CS366: Full Width, lead-ins, window story looks, flashes
// 7. 1: this peep record runs its lead-in scene (a story scene: the user's Cut-scene View applies). rec = FovViewNow's
//    record, scene = gCutscene.id. The door viewer 0x61B6B8 plays 0x32 (d_050) before its mask view 0x4B; Eileen's hole
//    0x61B86C plays 0x37 (d_055) before 0x65 (ev_4d7420.c:225-294, ev_4d8390.c:390-486; pushes at 0x4D7776 / 0x4D8B6A).
static int WsPeepLeadIn(unsigned rec, unsigned scene)
{
    return (rec == 0x61B6B8u && scene == 0x32u) || (rec == 0x61B86Cu && scene == 0x37u);
}

// 8. 1: the cinema bars are left out in this frame of Room 302's window look-out. window = the frame is the look-out
//    (CR_WINDOW), story = a story look runs ([0x10A5850]; v3.69: the window look (0x54CC6C) is NOT the only writer of
//    [0xFD5C60]: Room 302's hole scenes set it too, see WsHoleBarsOff below),
//    shape = G, mode = Cut-scene View, lookOk = the wide look-out is in, barsOff = hidden [Window] CutsceneWindowBars=Off.
//    4:3 and Black Bars keep the game's bars.
static int WsWinStoryBarsOff(int window, int story, float shape, int mode, int lookOk, int barsOff)
{
    return window && story && shape > 0.05f && shape < 0.999f && !WsCutKeepsBars(mode) && mode >= 0 && mode < WS_CUT_N &&  // v3.70.1 P3: Original keeps the bars (was Black Bars)
           lookOk && barsOff;
}
// 8b. v3.69 I2: the cinema bars are left out in Room 302's hole-appears scenes (record 0x61A38C, update 0x4D2E20: it sets
//    [0xFD5C60] every update and fades the bars in and out itself, in play, no crop). flag = [0xFD5C60] (the game asks
//    for bars this frame), story = [0x10A5850] (the window story look: WsWinStoryBarsOff's), track = a story track plays
//    (CutsceneTrackPlayingGet 0x4F1540: the crop rule owns it), shape = G, mode = Cut-scene View, barsOff = hidden
//    [Window] CutsceneWindowBars Off (shared with the window look). 4:3 and Black Bars keep the game's bars.
static int WsHoleBarsOff(int flag, int story, int track, float shape, int mode, int barsOff)
{
    return flag && !story && !track && shape > 0.05f && shape < 0.999f && !WsCutKeepsBars(mode) && mode >= 0 &&  // v3.70.1 P3: Original keeps the bars
           mode < WS_CUT_N && barsOff;
}
// hidden [Window] CutsceneWindowBars: Off (default: no bars in a story look) / Game (the game's bars); *known as above
static int WsWinBarsParse(const char *s, int *known)
{
    *known = 1;
    if (!s || !*s || WsSame(s, "Off") || WsSame(s, "0")) return 1;
    if (WsSame(s, "Game") || WsSame(s, "On") || WsSame(s, "1")) return 0;
    *known = 0;
    return 1;
}

// 9. The memory flash (one textured sprite over the whole 512 x 448 canvas, drawn in Menus43's interface set: the screen
//    spans canvas x 256 -+ 256 S and canvas y 0 .. 448). Its route for one draw:
enum { WS_FLASH_STOCK = 0, WS_FLASH_ZOOM = 1, WS_FLASH_ART = 2 };
// hidden [Window] CutsceneFlash: Zoom (default, 1) / Off (0); *known as above
static int WsFlashParse(const char *s, int *known)
{
    *known = 1;
    if (!s || !*s || WsSame(s, "Zoom") || WsSame(s, "On") || WsSame(s, "1")) return 1;
    if (WsSame(s, "Off") || WsSame(s, "0")) return 0;
    *known = 0;
    return 1;
}
// S = the squeeze (g_scale2d), mode = Cut-scene View, crop = this frame is a cut-scene crop, flashIni = CutsceneFlash,
// artAllowed = a Wide Art flash may draw (0 in v3.66: ART is decided before the zoom and never with it; Black Bars only)
static int WsFlashRoute(float S, int mode, int crop, int flashIni, int artAllowed)
{
    if (!(S > 1.001f && S < 16.0f) || !flashIni || mode < 0 || mode >= WS_CUT_N) return WS_FLASH_STOCK;
    if (artAllowed && mode == WS_CUT_ORIGINAL && !crop) return WS_FLASH_ART;  // v3.70.1 P3: was Black Bars (never reached: artAllowed is 0)
    return WS_FLASH_ZOOM;
}
// The zoomed rect (canvas units: x, y, w, h). In a crop (No Bars / Full Width) the flash takes the 3D picture's own
// scale: the 4:3 frame's row r lands on screen row 224 (1 + shift) + (r - 224) k with k = zoom S (WsCutShows' mapping),
// and its width spans 512 k canvas units about 256; outside a crop (Black Bars: Hor+, the game's bars drawn after it)
// k = S, centred: the width filled. One k for x and y (no stretch), 1 <= k <= S. 0 = no rect (the stock draw).
// v3.66 FIX1B R1 (MODES_CUTSCENES_AUDIT_366 R1): the shift is held to |shift| <= k - 1 instead of refused at |shift| >= 1.
// k - 1 is exactly the shift at which the 4:3 frame's top / bottom row reaches the screen's top / bottom row (rect top
// 224 (1 + shift - k) <= 0 and bottom 224 (1 + shift + k) >= 448), and WsCutFrame never shifts further (|c| <= 1 - h, so
// |shift| = |c| / h <= 1 / h - 1 = k - 1): for its frames the hold changes nothing (up to float rounding), so No Bars,
// Black Bars and 4:3 keep their numbers. v3.66 refused |shift| >= 1, which Full Width reaches wider than 2.67:1 (h = G
// <= 0.5: 32:9) with a vanilla picture centred 0.375 or more off the middle: that flash fell back to the stock 4:3 box.
// Only a NaN / infinite zoom, shift or S is refused now.
static int WsFlashRect(float S, int crop, float zoom, float shift, float *out)
{
    float k, cy, lim;
    if (!out || !(S > 1.001f && S < 16.0f)) return 0;
    if (crop) {
        if (!(zoom > 0.0f && zoom <= 1.0001f) || !(shift >= -1.0e6f && shift <= 1.0e6f)) return 0;  // (NaN, inf too)  // v3.66 FIX1B R1: was |shift| < 1
        k = zoom * S;
    } else {
        k = S;
        shift = 0.0f;
    }
    if (k > S) k = S;
    if (!(k >= 0.999f)) return 0;  // (never smaller than the stock canvas)
    lim = k - 1.0f;                // v3.66 FIX1B R1: the frame's rows always cover the screen's rows
    if (lim < 0.0f) lim = 0.0f;
    if (shift > lim) shift = lim;
    if (shift < -lim) shift = -lim;
    cy = 224.0f * (1.0f + shift);
    out[0] = 256.0f - 256.0f * k;
    out[1] = cy - 224.0f * k;
    out[2] = 512.0f * k;
    out[3] = 448.0f * k;
    return 1;
}

#endif
