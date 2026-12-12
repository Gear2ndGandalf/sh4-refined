// ================================================================ v3.61 WS361: widescreen cut-scenes and Room 302's wide look-out
// Spec: staging/v361_feedback/USER_FEEDBACK_v360.md issue 4 and improvement 1, and the session's follow-up ("keep the full
// vanilla frame"; w8_wide/PLAN.md). The rules are ws_sim.h.
//
// 1. Cut-scenes (Display > Cut-scene View, [Window] CutsceneView = Vanilla (default) / Wide). The game frame runs the step
//    list of its phase (0x4EF980): phase 0 (play) starts with 0x4EF7C0, which ends `jmp 55BDF0` (DrawCameraApply) at
//    0x4EF7E7; phase 1 (cut-scenes and Room 302's views) starts with CameraCutsceneFrame 0x4EF7F0, which ends `call
//    55BDF0` at 0x4EF867. Both are replaced by our functions, which set the draw camera's zoom (CameraSetZoom 0x41CA70 on
//    gDrawCamera.cur, 0x12E4160 -> 0x12E3E30) and then call DrawCameraApply. In a story cut-scene's frame (phase 1, not a
//    Room 302 window / peephole / hole view: cutrate_sim.h CrViewKind) at a shape wider than 4:3, Vanilla Frame shows the
//    picture vanilla shows between its own bars (the live bar records 0x1079B98 / 0x1079B00, drawn when the game would
//    draw them: CinemaBarsDraw's conditions of 0x4EFBC0), as large as the screen allows (ws_sim.h WsCutFrame): a zoom, a
//    lens shift that centres that picture, and black pillars when the screen is wider than it. A scene without bars is the
//    whole 4:3 frame (hidden [Window] CutsceneNoBars = Pillars, default, / Fill: the 4:3 width, cropped).
//    - The shift: CameraUpdate 0x41D0D0 builds both projections, then `call 41CC30` (the frustum) at 0x41D111, then the
//      proj x view products: that call is ours (hkWsFrustum): the frustum is built with the camera aspect x (1 + |s|) / z
//      (it ignores zoom and shift; this way it holds the whole picture), and m21 of projA (cam+0x60) / projB (cam+0xA0)
//      gets the shift before the products. Only the draw camera, only while Vanilla Frame is on.
//    - The bars: CinemaBars (sh4windowmod.c, Menus43's hook of 0x4EFC56) asks WsBarsOff; without Menus43 0x4EFC56 is ours.
//    - The pillars: 0x4EFC65 `call 50BE60` (MsgBoxUpdate, right after the bars, before the message box and every text)
//      draws them first (WsSides), every frame of the crop, also in a pause over the cut-scene.
//    In every other frame the zoom is G again and the shift 0 (Hor+, what CamZoomBits sets), but only when we changed it.
//    A pause keeps the last frame's choice (phase 2 runs no camera step). Films are FMV (no draw camera); gameplay keeps
//    the user's FOV (0x4F70A0 is not touched; a cut-scene's own angle was never scaled).
// 2. Room 302's window look-out ([Window] WindowViewWide=1, default; 0 = v3.41's WindowView43 rules). Its 2D frame is
//    drawn at its true proportions over the Hor+ scenery (Menus43); instead of black sides beside the 4:3 area, the pan
//    is held so the frame picture always covers the screen (ws_sim.h WsLookYawLimit): the stock yaw clamp at 0x54BC13
//    (`fcomp [1.0]` .. 0x54BC3B, 11 bytes) becomes `fstp st0; call hkWsYawA; jmp 54BC3B` (our clamp to +-L, L = 1 at 4:3),
//    and the scripted look's `jmp 54BC67` at 0x54BB0B (after 0x54EB40 wrote yaw) jumps through hkWsYawB, which clamps
//    the same way. The frame's draw (LookOutDraw, the v3.41 hook of 0x54CC10) then clears only what lies beyond the
//    picture (nothing, except at 32:9 where the picture is narrower than the screen and L = 0).
// Special filters: our only drawing is black (pillars, sides), after the filters, as the bars were; the filters see the
//    cut-scene's picture, with heat bodies and the spirit world on it through the game's own matrices.
// v3.62 WS362 (USER_FEEDBACK_v361 QA 7, QA 8, improvement 2; staging/v362_feedback/w1_wide/PLAN.md):
// 3. Cut-scene View's values are named No Bars (was Vanilla Frame) / Black Bars (was Wide + Bars); the ini words stay
//    Vanilla / Wide (nothing migrates; the new screen words read too).
// 4. Display > Cut-scene Sides (new; [Window] CutsceneSides = Ambient, default, / Black; grey with Black Bars): the
//    sides of a cut-scene narrower than the screen (21:9, 32:9, a scene without bars at 16:9) show the picture's own
//    edge, mirrored, blurred and darkened outward (ws_sim.h WsAmbPass / WsAmbShade; drawn by widescreen_draw.inc
//    WsAmbDraw at 0x4EFC65 where the black pillars were); any failure draws v3.61's black for that frame.
// 5. Room 302's window look-out pans the stock +-1 at every shape again (hidden [Window] WindowViewPan = Full, default;
//    Frame = v3.61's held pan): beyond the frame picture its outer post is drawn on (ws_sim.h WsLookExtend;
//    widescreen_draw.inc WsLookExtendDraw), so the screen stays full width and the opening (the view) is the 4:3 one.
//    With Full the yaw clamps 0x54BC13 / 0x54BB0B are not written (the stock +-1 clamp is the rule).
// 6. The 0x4EFC56 probe (is it still the game's call?) is a plain memcmp: v3.61's SiteOk logged Menus43's own hook
//    there as a failed byte check at every start (LOGCHECK_v361 1.2).
// v3.63 FT363 (USER_FEEDBACK_v362 "w1_feet": the characters' feet sunk into the floor in cut-scenes; w1_feet/PLAN.md):
// 7. No Bars' lens shift (section 1) reached only the draws that read the camera's projections (skinned bodies, effects);
//    rooms, props and the game's stencil shadows are drawn through CameraBuildCullProjection 0x41D240, which builds a
//    fresh projection without it, so every body stood s x H / 2 px below its floor (36 px at 1440 lines). Its two calls
//    (0x4229E5 rigid models, 0x424AF3 shadows) now go through WsCullProjRoom / WsCullProjShadow, which copy the
//    camera's own projB m21 into the built matrix (wsshift_sim.h WsCullShift). Hidden [Window] CutsceneShift = All
//    (default) / Off; Off, or the two calls not hooked: no lens shift at all (WsCutNoShift), every draw alike.
// 8. Stage 1c (staging/aspect_research/REPORT.md): outside a cut-scene crop (play, Room 302's views, Black Bars) the
//    frustum hook builds the frustum with fov' = 2 atan(tan(fov / 2) / zoom) (wsshift_sim.h WsFrustumFov) and puts the
//    camera's fov back: 0x41CC30 ignores the zoom, so with Hor+ its frustum was 1 / zoom too narrow across AND down.
//    Hidden [Window] FrustumWide = 1 (default) / 0 (v3.62). No new site.
// v3.63 WP363 (USER_FEEDBACK_v362 QA 5; staging/aspect_research/R0_window_columns.md; w5_window/PLAN.md):
// 9. [Window] WindowViewPan = Stretch (hidden, the new default): Stretch Panes (winpanes.inc, winpanes_sim.h): the
//    window frame drawn wider (only the glass's plain middle widened, the posts moved out), so at both stock pan ends
//    one post sits at the screen's edge; no repeated post, nothing drawn beyond the frame. Any check that fails gives
//    that frame Full's look (5.). Full and Frame stay hidden choices. (v3.63 MERGE: WP363's point 7 numbered 9 after
//    FT363's 7 and 8.)
// v3.63.3 WP3633 (USER_FEEDBACK_v3632 QA 5; w1_window/PLAN.md):
// 10. [Window] WindowViewReach = Match (hidden, the default): Stretch Panes' wider opening showed the street farther out
//    than 4:3 at the pan ends ("outside the level"); the street now turns k * 47.5 deg (winreach.inc, winreach_sim.h:
//    0x54BDAA through hkWrAngle) so it shows no farther than 4:3 does; the frame's pan is unchanged. Full = v3.63.2.
// v3.66 CS366 (staging/v365_next/cutscenes/DESIGN.md r1; the user's answers of 2026-12-01; ws_sim.h 6 .. 9):
// 11. Cut-scene View = Full Width ([Window] CutsceneView=FullWidth): No Bars' crop with the 4:3 width over the whole
//    screen in every scene (zoom 1, no pillars, top / bottom cut at 21:9 / 32:9); the bars and pillars follow the crop as
//    for No Bars (WsBarsOff / WsMsgBox test "not Black Bars").
// 12. Room 302's window story looks (the look-out record with [0x10A5850] = 1, set by func_0054F2F0(1) in 0x54B9E0; its
//    draw sets [0xFD5C60] every frame (0x54CC61 / 0x54CC6A), which makes 0x4EFBC0 draw the cinema bars) draw no bars at a
//    wide shape unless Black Bars: g_wsWinStory, asked by WsBarsOff. The look keeps the look-out's own framing. Hidden
//    [Window] CutsceneWindowBars = Off (default) / Game.
// 13. The peep records' lead-in scenes (0x61B6B8 + scene 0x32 = d_050, 0x61B86C + scene 0x37 = d_055; gCutscene.id
//    [0x10774B8], written at 0x4F1D5F) are framed as story scenes (CR_SCENE); the mask views after them stay views.
//    Hidden [Window] CutscenePeepLeadIn = 1 (default) / 0.
// 14. The memory flashes (scenes 0x16 / 0x17 / 0x18: func_00507C00 draws demo022_flash.bin over the 512 x 448 canvas,
//    `call 565840` at 0x507CEF, return 0x507CF4) are drawn at the cut-scene picture's own scale: SpriteDraw40 asks
//    WsFlashPre before the trampoline (the sprite's rect +0x30 .. +0x3C set for this one draw) and WsFlashPost after it
//    (the four floats put back). Hidden [Window] CutsceneFlash = Zoom (default) / Off.
// v3.70.1 P3 (staging/options_layout/v3701/WIDESCREEN_WORDS.md; ws_sim.h's head): the row is Cutscenes = Original / Zoom /
//    Full Width (default Full Width; [Window] CutsceneView = Original / Zoom / FullWidth, old words rewritten once):
//    Zoom is No Bars, Black Bars is gone (its words read as Full Width), Original is new: the crop with f = 1 in every
//    story scene (the 4:3 frame, zoom G, shift 0), the game's bars drawn (WsBarsOff: WsCutKeepsBars), the pillars as in
//    every crop (the cut-scene sides: Black, or the hidden CutsceneSides=Ambient). The lens-shift sites (0x4229E5 /
//    0x424AF3) copy a shift of 0; the frustum is built 1 / G wide as for No Bars' scenes without bars; a memory flash
//    lands on the stock 4:3 box (k = G S = 1); peep lead-ins are story scenes (Original); the window story looks and
//    the hole scenes keep the game's bars and the look-out's Hor+ view (as Black Bars did); subtitles and the message
//    box stay on the 4:3 canvas (drawn after the pillars). At 4:3 the three Wide Screen rows are grey and inert
//    ("Only for wide screens.", WsNarrowNow).
#include "ws_sim.h"
#include "wsshift_sim.h"  // v3.63 FT363

static int g_wsCut = WS_CUT_DEFAULT;  // [Window] CutsceneView (the row)  // v3.70.1 P3: Full Width by default (was Vanilla)
static int g_wsCutSnap = WS_CUT_DEFAULT;
static int g_wsNoBars = WS_NOBARS_PILLARS;  // hidden [Window] CutsceneNoBars
static int g_wsCutOk;                // the cut-scene hooks are in (0x4EF867, 0x4EF7E7, 0x41D111, 0x4EFC65)
static int g_wsBarsOwn;              // 0x4EFC56 is ours (Menus43 off)
static int g_wsLookWant = 1;         // [Window] WindowViewWide
static int g_wsLookOk;               // the yaw clamps are in (0x54BC13 + 0x54BB0B)
static volatile LONG g_wsCrop;       // the last camera frame had Vanilla Frame (the bars and pillars follow it)
static WsCut g_wsCam = { 1.0f, 0.0f, 1.0f, 0.0f, 0 };  // what the draw camera has now (the frustum hook reads it)
static int g_wsZoomed;               // we changed zoom / shift and owe G / 0 back
static int g_wsPillarPx;             // the pillars of the last camera frame, pixels on each side
static int g_wsLastKind = -2, g_wsLastBars = -1;  // for the log: the camera frame's kind (-1 play) and bars last seen
static int g_wsUnsaved;
static DWORD g_wsLookLast;
static DWORD g_wsAspectSaved;        // the camera aspect's bits while the frustum is built
static volatile LONG g_wsQCut, g_wsQLook, g_wsQCam, g_wsQRow;
static const char *const kWsCutName[WS_CUT_N] = { "Original", "Zoom", "Full Width" };  // v3.70.1 P3: the row's words (were Black Bars / No Bars)  // v3.62 WS362: the screen words (were Wide + Bars / Vanilla Frame)  // v3.66 CS366: + Full Width
// v3.66 CS366: the window story looks, the peep lead-ins, the memory flashes (hidden keys and this frame's state)
static int g_wsWinBarsOff = 1;              // hidden [Window] CutsceneWindowBars (Off = 1: no bars in a story look)
static int g_wsLeadIn = 1;                  // hidden [Window] CutscenePeepLeadIn
static int g_wsFlashIni = 1;                // hidden [Window] CutsceneFlash (Zoom = 1)
static volatile LONG g_wsWinStory;          // this camera frame is a window story look without bars (WsBarsOff)
static int g_wsLeadLast;                    // the last camera frame was a peep lead-in (for its line)
static DWORD g_wsFlashScene = 0xFFFFFFFFu;  // the scene whose flash line was written
static volatile LONG g_wsQStory, g_wsQLead, g_wsQFlash, g_wsQHole;
// v3.62 WS362: the sides' look and the window's pan
static int g_wsSides = WS_SIDES_BLACK;     // [Window] CutsceneSides (the row Display > Cut-scene Sides) (v3.63 WS363: Black)
static int g_wsSidesSnap = WS_SIDES_BLACK;  // v3.63 WS363: Black (was Ambient)
static int g_wsSidesUnsaved;
static int g_wsMenuSnap = MW_SIDES_WIDEART;  // v3.63 WA363: the Wide Sides row's value when Options opened (MenuSides)
static int g_wsPan = WS_PAN_STRETCH;       // hidden [Window] WindowViewPan (v3.63 WP363: Stretch is the default)
static int g_wsYawOk;                      // the yaw clamps 0x54BC13 / 0x54BB0B are in (WindowViewPan=Frame only)
static unsigned g_wsAmbN, g_wsAmbBlackN;   // frames of this crop: ambient sides drawn / black instead
static double g_wsAmbMs, g_wsAmbMsMax;     // their time (ms): the sum and the largest of this crop
static const char *g_wsAmbWhyLast;         // the last reason for black (logged when it changes)
static volatile LONG g_wsQAmb, g_wsQLookEnd;
static volatile LONG g_wsQStretch;            // v3.63 WP363: the stretch panes' refusal lines
static int g_wsAmbDead, g_wsLookDead;      // a fault in widescreen_draw.inc: off for this session (black instead)
static const char *const kWsSidesName[WS_SIDES_N] = { "Ambient", "Black" };
// v3.63 FT363: the lens shift in every projection
static int g_wsShift = WS_SHIFT_ALL;       // hidden [Window] CutsceneShift
static int g_wsShiftOk;                    // 0x4229E5 + 0x424AF3 go through WsCullProj* (else no lens shift: WsCutNoShift)
static unsigned g_wsShiftRoomN, g_wsShiftShadowN;  // projections of this crop that got the bodies' shift (game thread)
static float g_wsShiftLo, g_wsShiftHi;     // the shift's range in this crop (for its end line)
static int g_wsShiftSeen;                  // a crop frame was counted since the last end line
static volatile LONG g_wsQShift;
// v3.63 FT363 (stage 1c, staging/aspect_research/REPORT.md): the frustum outside a crop widened to the drawn view
static int g_wsFrustumWide = 1;            // hidden [Window] FrustumWide (1; 0 = v3.62: the game's frustum)
static DWORD g_wsFovSaved;                 // the camera fov's bits while the frustum is built
static int g_wsFovOwed;                    // WsFrustumPost puts g_wsFovSaved back
static unsigned g_wsFrustumN;              // frusta widened (for the session line)
static int WsAmbDraw(int left, int right, const char **why);                        // widescreen_draw.inc
static int WsLookExtendDraw(float S, float yaw, int *covL, int *covR, const char **why);  // widescreen_draw.inc

static int WsLookWanted(void) { return g_wsLookWant; }  // ApplyWindowView43: the draw hook is wanted for this too
#include "winpanes.inc"  // v3.63 WP363: Stretch Panes (WpArm / WpDisarm from LookOutDraw, WpFlush from Flush, WpFrameDone here)

// ---------------------------------------------------------------- 1. the cut-scene camera
// The bars the game draws in this frame (CinemaBarsDraw's conditions in 0x4EFBC0: the track plays or [0xFD5C60]; not an
// ambient scene / gCutscene.unk_8C4 unless [0xFD5C60]; a bar shown): 1 + their rows (top: y + h of 0x1079B98, bottom:
// 448 - y of 0x1079B00; CinemaBar +0x80 y, +0x88 h, +0x8C show), or 0. The getters are the game's own (no side effect).
static int WsBarsNow(int *top, int *bot)
{
    const BYTE *const tb = (const BYTE *)0x1079B98, *const bb = (const BYTE *)0x1079B00;
    const int d60 = *(volatile int *)0xFD5C60;
    const int ts = *(const int *)(tb + 0x8C), bs = *(const int *)(bb + 0x8C);
    *top = *bot = 0;
    if (!((int(__cdecl *)(void))0x4F1540)() && !d60) return 0;  // CutsceneTrackPlayingGet
    if (!d60 && (((int(__cdecl *)(void))0x4F16D0)() || ((int(__cdecl *)(void))0x4F1600)())) return 0;  // unk_8C4, CutsceneAmbientGet
    if (!ts && !bs) return 0;
    if (ts) *top = *(const int *)(tb + 0x80) + *(const int *)(tb + 0x88);
    if (bs) *bot = WS_CANVAS_H - *(const int *)(bb + 0x80);
    return 1;
}
// v3.63 FT363: the shift's range over a crop; when it ends, one line: how many room / prop and shadow projections took
// the bodies' shift (an ANOMALY if a crop had a shift and no room projection took it: the feet would sink again)
static void WsShiftFrame(const WsCut *o)
{
    if (o->crop) {
        if (!g_wsShiftSeen || o->shift < g_wsShiftLo) g_wsShiftLo = o->shift;
        if (!g_wsShiftSeen || o->shift > g_wsShiftHi) g_wsShiftHi = o->shift;
        g_wsShiftSeen = 1;
        return;
    }
    if (!g_wsShiftSeen) return;
    if (g_wsShiftOk && (g_wsShiftLo != 0.0f || g_wsShiftHi != 0.0f) && LogQuota(&g_wsQShift, 200)) {
        Log("widescreen: cut-scene lens shift %+.3f .. %+.3f: %u room / prop and %u shadow projection(s) took the bodies' shift",
            g_wsShiftLo, g_wsShiftHi, g_wsShiftRoomN, g_wsShiftShadowN);
        if (!g_wsShiftRoomN)
            LogAnomaly("widescreen", "a cut-scene had a lens shift but no room / prop projection took it (004229E5 not reached): "
                       "the bodies may stand below the floor");
    }
    g_wsShiftRoomN = g_wsShiftShadowN = 0, g_wsShiftSeen = 0;
}
// v3.66 CS366: Room 302's window story look in this camera frame: no bars (WsBarsOff) when ws_sim.h's rule says so;
// one line when a story look starts (its story key: func_0054EAF0 0x54EAF0, the game's own read-only key test, called
// only for that line). window = the frame is the look-out (CR_WINDOW); story = it runs a story look; rec = its record.
static void WsWinStoryFrame(int window, int story, float shape, DWORD rec)
{
    static const BYTE kKey[4] = { 0x47, 0x57, 0x74, 0x92 };  // func_0054EAF0's 0 .. 3 (evwin_54e520.c:598-611)
    const int off = WsWinStoryBarsOff(window, story, shape, g_wsCut, g_wsLookOk, g_wsWinBarsOff);
    static int s_story;
    if (story && !s_story && LogQuota(&g_wsQStory, 40)) {
        const int i = ((int(__cdecl *)(void))0x54EAF0)();
        char key[8];
        if (i >= 0 && i < 4) sprintf_s(key, sizeof key, "%X", kKey[i]); else strcpy_s(key, sizeof key, "?");
        if (off)
            Log("widescreen: Room 302 window story look (key %s, record %08lX): no bars (the look-out's framing)", key, rec);
        else
            LogV("widescreen: Room 302 window story look (key %s, record %08lX): the game's bars (%s)", key, rec,
                 !(shape < 0.999f) ? "4:3" : WsCutKeepsBars(g_wsCut) ? "Cutscenes Original" : !g_wsWinBarsOff ?
                 "[Window] CutsceneWindowBars=Game" : "the wide look-out is not in");
    }
    s_story = story;
    InterlockedExchange(&g_wsWinStory, off);
}
// v3.66 CS366: one line when a peep record's lead-in scene starts being framed as a story scene
static void WsLeadInLine(int lead, DWORD rec)
{
    if (lead && !g_wsLeadLast && LogQuota(&g_wsQLead, 40))
        Log("widescreen: peep lead-in scene %lX (record %08lX): framed as a story cut-scene (Cutscenes %s), not a view",
            *(volatile DWORD *)0x10774B8, rec, kWsCutName[g_wsCut]);
    g_wsLeadLast = lead;
}
// zoom and shift for this camera frame; cut = 1 in the phase-1 step (CameraCutsceneFrame)
static void WsCameraFrame(int cut)
{
    BYTE *const cam = *(BYTE *const *)0x12E4160;  // gDrawCamera.cur (decomp src/model/model_55bd10.c)
    const int w = *(volatile int *)0x5D524C, h = *(volatile int *)0x5D5250;
    const float shape = WsShape(w, h);
    int kind = -1, bars = 0, top = 0, bot = 0, lead = 0, story = 0;  // v3.66 CS366: + lead, story
    DWORD rec = 0;                                                    // v3.66 CS366: the view record (read once)
    float f = 1.0f, c = 0.0f;
    WsCut o;
    if (cut) {
        rec = FovViewNow();
        kind = CrViewKind(*(volatile DWORD *)0xFD5A90, rec, *(volatile int *)0xFD5BE8 != 0);
        // v3.66 CS366: a peep record's lead-in scene (d_050 / d_055) is a story scene: the user's Cut-scene View
        if (kind == CR_PEEP && g_wsLeadIn && WsPeepLeadIn(rec, *(volatile DWORD *)0x10774B8))  // gCutscene.id
            kind = CR_SCENE, lead = 1;
        story = kind == CR_WINDOW && *(volatile int *)0x10A5850 != 0;  // v3.66 CS366: a window story look (0x54F2E0's flag)
    }
    WsWinStoryFrame(kind == CR_WINDOW, story, shape, rec);  // v3.66 CS366: its bars (WsBarsOff) and its line
    WsLeadInLine(lead, rec);             // v3.66 CS366
    if (!cut) g_wsFlashScene = 0xFFFFFFFFu;  // v3.66 CS366: play: the next flash scene writes its line again
    if (kind == CR_SCENE) {
        bars = WsBarsNow(&top, &bot);
        WsVanillaPicture(bars, top, bot, g_wsNoBars, &f, &c);
    }
    WsCutFrame(shape, g_wsCut, kind == CR_SCENE, f, c, &o);  // (v3.66 CS366: Full Width: f = 0 inside)
    if (!g_wsShiftOk) WsCutNoShift(&o);  // v3.63 FT363: rooms would not take the shift: none for anything (all alike)
    if (cam != (BYTE *)0x12E3E30) {  // (never seen: DrawCameraInit points it at its own camera)
        if (LogQuota(&g_wsQCam, 2))
            LogAnomaly("widescreen", "the draw camera is %p, not 012E3E30: cut-scenes keep the play camera's width", cam);
        InterlockedExchange(&g_wsCrop, 0);
        return;
    }
    if (o.crop || g_wsZoomed) {  // ours to set (in play only when we changed it: CamZoomBits owns it otherwise)
        if (*(const float *)(cam + 0x44) != o.zoom || g_wsCam.shift != o.shift || g_wsCam.frustum != o.frustum)
            ((void(__cdecl *)(BYTE *, float))0x41CA70)(cam, o.zoom);  // CameraSetZoom: also marks the camera dirty
        g_wsZoomed = o.crop;
    }
    g_wsCam = o;  // (the projections are rebuilt with it in CameraUpdate: hkWsFrustum)
    g_wsPillarPx = o.crop ? WsPillarPx(w, o.pillar) : 0;
    if (!o.crop && (int)g_wsCrop && (g_wsAmbN || g_wsAmbBlackN)) {  // v3.62 WS362: the sides of the crop that ends
        if (LogQuota(&g_wsQAmb, 200))
            Log("widescreen: cut-scene sides: %u frame(s) ambient (%.2f ms each, at most %.2f ms), %u black%s%s",
                g_wsAmbN, g_wsAmbN ? g_wsAmbMs / (double)g_wsAmbN : 0.0, g_wsAmbMsMax, g_wsAmbBlackN,
                g_wsAmbWhyLast ? ": the last because " : "", g_wsAmbWhyLast ? g_wsAmbWhyLast : "");
        g_wsAmbN = g_wsAmbBlackN = 0, g_wsAmbMs = g_wsAmbMsMax = 0.0, g_wsAmbWhyLast = NULL;
    }
    WsShiftFrame(&o);  // v3.63 FT363
    if (o.crop != (int)g_wsCrop || kind != g_wsLastKind || (o.crop && bars != g_wsLastBars)) {
        if (o.crop && LogQuota(&g_wsQCut, 200)) {
            float y0, y1, wide;
            WsCutShows(shape, &o, &y0, &y1, &wide);
            Log("widescreen: cut-scene (stage %lX room %lX): the vanilla picture (%s) at %dx%d: zoom %.3f, shift %+.3f, %s "  // v3.62 WS362: + the sides' look
                "sides %d px; it shows rows %.0f .. %.0f of the 448 and %.0f %% of the 4:3 width, %s; Cutscenes %s%s",  // v3.66 CS366: + the mode, a lead-in  // v3.70.1 P3: the bars (Original keeps them)
                *(volatile DWORD *)0xFD5A90, *(volatile DWORD *)0xFD5A94, bars ? "bars" : g_wsNoBars == WS_NOBARS_FILL ?
                "no bars: the 4:3 width, cropped" : "no bars: the whole 4:3 frame", w, h, o.zoom, o.shift,
                g_wsSides == WS_SIDES_AMBIENT ? "ambient" : "black", g_wsPillarPx,
                224.0f * (1.0f + y0), 224.0f * (1.0f + y1), wide * 100.0f, WsCutKeepsBars(g_wsCut) ? "the game's bars" : "no bars",
                kWsCutName[g_wsCut],
                lead ? " (a peep record's lead-in scene)" : "");
            if (bars) LogV("widescreen: the game's bars now: top %d, bottom %d rows of 448", top, bot);
        } else if (!o.crop && (int)g_wsCrop && LogQuota(&g_wsQCut, 200)) {
            LogV("widescreen: %s: the play camera's width again (%dx%d)", kind < 0 ? "play" : kind == CR_SCENE ? "cut-scene at 4:3"
                 : kCrKindName[kind], w, h);
        } else if (cut && kind != CR_SCENE && kind != g_wsLastKind && shape < 0.999f && LogQuota(&g_wsQCut, 200)) {
            LogV("widescreen: %s: the game's view (wide, not cropped)", kCrKindName[kind]);
        }
    }
    g_wsLastKind = kind;
    g_wsLastBars = bars;
    InterlockedExchange(&g_wsCrop, o.crop);
}
static void __cdecl WsCutApply(void)  // 0x4EF867 (was call 55BDF0): CameraCutsceneFrame's end
{
    WsCameraFrame(1);
    ((void(__cdecl *)(void))0x55BDF0)();  // DrawCameraApply
}
static void __cdecl WsPlayApply(void)  // 0x4EF7E7 (was jmp 55BDF0): the play camera step's end (a tail jump: we return for it)
{
    WsCameraFrame(0);
    ((void(__cdecl *)(void))0x55BDF0)();
}
// CameraUpdate's frustum call (0x41D111): before it the aspect is widened, after it the aspect is put back and the shift
// goes into both projections (row 2 col 1: +0x24 of each matrix), before the proj x view products
static void __cdecl WsFrustumPre(BYTE *cam)
{
    float a;
    if (cam == (BYTE *)0x12E3E30 && !g_wsCam.crop && g_wsFrustumWide) {  // v3.63 FT363 (stage 1c): play, views: the frustum = the drawn view
        float fov, zoom, wide;
        memcpy(&fov, cam + 0x40, 4);   // Camera.fov
        memcpy(&zoom, cam + 0x44, 4);  // Camera.zoom (Refined's Hor+ G, the FOV rows)
        if (WsFrustumFov(fov, zoom, &wide)) {
            memcpy(&g_wsFovSaved, cam + 0x40, 4);
            memcpy(cam + 0x40, &wide, 4);  // read only by CameraBuildFrustum; put back in WsFrustumPost
            g_wsFovOwed = 1;
            if (!g_wsFrustumN++)  // the first one: the user's check that it runs
                Log("widescreen: the view frustum widened to the drawn view (zoom %.3f: built with fov %.3f rad for the camera's %.3f)",
                    zoom, wide, fov);
        }
        return;
    }
    if (cam != (BYTE *)0x12E3E30 || !g_wsCam.crop || g_wsCam.frustum == 1.0f) return;
    memcpy(&g_wsAspectSaved, cam + 0x48, 4);
    memcpy(&a, cam + 0x48, 4);
    a *= g_wsCam.frustum;
    memcpy(cam + 0x48, &a, 4);
}
static void __cdecl WsFrustumPost(BYTE *cam)
{
    if (g_wsFovOwed) {  // v3.63 FT363 (stage 1c): the camera's own fov back (the projections were built before the frustum)
        memcpy(cam + 0x40, &g_wsFovSaved, 4);
        g_wsFovOwed = 0;
    }
    if (cam != (BYTE *)0x12E3E30 || !g_wsCam.crop) return;
    if (g_wsCam.frustum != 1.0f) memcpy(cam + 0x48, &g_wsAspectSaved, 4);
    *(float *)(cam + 0x60 + 0x24) = g_wsCam.shift;  // projA m21
    *(float *)(cam + 0xA0 + 0x24) = g_wsCam.shift;  // projB m21 (0x12E3ED0: the P the effects read)
}
static __declspec(naked) void hkWsFrustum(void)  // call from 0x41D111 (was call 41CC30): eax = edi = the camera
{
    __asm {
        push edi
        call WsFrustumPre
        add esp, 4
        mov eax, edi
        mov ecx, 41CC30h          // CameraBuildFrustum (camera in eax)
        call ecx
        push edi
        call WsFrustumPost
        add esp, 4
        ret
    }
}
// v3.63 FT363: CameraBuildCullProjection's two calls (0x4229E5 rigid models: div 7; 0x424AF3 the game's shadows: div
// 1.9). The game's function builds projB afresh (0x41CB60: m21 = 0) with x / y scaled by zoom / div; the draw camera's
// projB m21 (the shift hkWsFrustum wrote, 0 outside No Bars' crop) is copied in, / div (the caller's Post multiplies the
// y column by -div as projB x flipY does by -1): rooms, props and shadows then stand where the bodies stand.
typedef void(__cdecl *WsFnCullProj)(BYTE *cam, float *out, float div);
typedef float *(__cdecl *WsFnProjB)(BYTE *cam);
static void WsCullProj(BYTE *cam, float *out, float div, unsigned *n)
{
    float m21;
    ((WsFnCullProj)0x41D240)(cam, out, div);  // CameraBuildCullProjection (byte-checked at the start)
    if (!g_wsCrop || cam != (BYTE *)0x12E3E30 || !out) return;  // only the draw camera in No Bars' crop has a shift
    if (WsCullShift(((WsFnProjB)0x41D200)(cam)[9], div, &m21)) {  // CameraGetProjectionBPtr: projB after CameraUpdate; [9] = m21
        out[9] = m21;
        ++*n;
    }
}
static void __cdecl WsCullProjRoom(BYTE *cam, float *out, float div) { WsCullProj(cam, out, div, &g_wsShiftRoomN); }      // 0x4229E5
static void __cdecl WsCullProjShadow(BYTE *cam, float *out, float div) { WsCullProj(cam, out, div, &g_wsShiftShadowN); }  // 0x424AF3
// CinemaBars (sh4windowmod.c) / WsCinemaBars: no bars in No Bars' / Full Width's crop and in a window story look (v3.66 CS366)
// v3.69 I2: Room 302's hole scenes (record 0x61A38C, update 0x4D2E20) set [0xFD5C60] each update and fade the bars in / out
// in play (no crop, no story look); read at 0x4EFC56, before 0x4EFC5D clears it. One log line per scene (the flag's edge).
static int WsHoleBars(void)
{
    static int s_hole;
    const int w = *(volatile int *)0x5D524C, h = *(volatile int *)0x5D5250;
    const int flag = *(volatile int *)0xFD5C60, story = *(volatile int *)0x10A5850;
    const int track = flag && !story ? ((int(__cdecl *)(void))0x4F1540)() : 0;  // CutsceneTrackPlayingGet
    const int off = WsHoleBarsOff(flag, story, track, WsShape(w, h), g_wsCut, g_wsWinBarsOff);
    if (flag && !story && !track && off != s_hole && LogQuota(&g_wsQHole, 40))
        Log("widescreen: Room 302 hole scene: %s", off ? "no bars (Cutscenes)" : "the game's bars");
    s_hole = flag && !story && !track ? off : 0;
    return off;
}
static int WsBarsOff(void) { return g_wsCutOk && ((!WsCutKeepsBars(g_wsCut) && g_wsCrop) || g_wsWinStory || WsHoleBars()); }  // v3.70.1 P3: Original keeps the bars (was Black Bars, which had no crop)
static void __cdecl WsCinemaBars(void)  // 0x4EFC56 without Menus43 (with it: CinemaBars asks WsBarsOff)
{
    if (!WsBarsOff()) ((void(__cdecl *)(void))0x4F4870)();
}

// ---------------------------------------------------------------- v3.66 CS366: the memory flashes (SpriteDraw40's flash route)
#define WS_FLASH_SITE 0x507CF4u  // the return address of 0x507CEF `call 565840` (E8 4C DB 05 00) in func_00507C00
// The sprite (Sprite2, decomp include/sprite.h) is the stock full-canvas rect func_00507C00 sets: x 0, y 0, w 512, h 448
// (+0x30 .. +0x3C, SpriteSetPosSize 0x564900), angle 0 (+0x60), scale 1 / 1 (+0x64 / +0x68), pivot 0 / 0 (+0x6C / +0x70)
static int WsFlashStockRect(const BYTE *s)
{
    return *(const float *)(s + 0x30) == 0.0f && *(const float *)(s + 0x34) == 0.0f &&
           *(const float *)(s + 0x38) == 512.0f && *(const float *)(s + 0x3C) == 448.0f &&
           *(const float *)(s + 0x60) == 0.0f && *(const float *)(s + 0x64) == 1.0f && *(const float *)(s + 0x68) == 1.0f &&
           *(const int *)(s + 0x6C) == 0 && *(const int *)(s + 0x70) == 0;
}
// A census aid (Menus43Log only): any other textured full-canvas sprite drawn over a cut-scene crop, once per site
static void WsFlashCensus(const BYTE *s, int type, DWORD site)
{
    static DWORD s_sites[16];
    static int s_n;
    int i;
    if (!g_menus43Log || !g_wsCrop || type != 2 || site == WS_FLASH_SITE || !*(void *const *)(s + 0x18) ||
        !WsFlashStockRect(s) || s_n >= 16)
        return;
    for (i = 0; i < s_n; ++i)
        if (s_sites[i] == site) return;
    s_sites[s_n++] = site;
    Log("widescreen: a full-canvas textured sprite from %08lX is drawn 4:3 over a cropped cut-scene (scene %lX; flags %08lX)",
        site, *(volatile DWORD *)0x10774B8, *(const DWORD *)(s + 8));
}
// SpriteDraw40, before the trampoline: 1 = the flash's rect was zoomed for this one draw (keep = the four floats it had;
// WsFlashPost puts them back). 0 = the stock draw (anything else, or any check fails). k = SpriteFill's class (the flash
// is blended: 0; never a fill or a pillars picture).
static int WsFlashPre(void *o, int type, DWORD site, int k, float *keep)
{
    BYTE *const s = (BYTE *)o;
    float r[4];
    int crop;
    if (!s || !keep) return 0;
    WsFlashCensus(s, type, site);
    if (site != WS_FLASH_SITE || type != 2 || k != 0 || !g_wsCutOk || !g_wsFlashIni || !g_haveConsts || !g_ifaceSet)
        return 0;
    if (!WsFlashStockRect(s)) {
        static int s_said;  // once a start
        if (!s_said) {
            s_said = 1;
            Log("widescreen: the memory flash's sprite is not the stock full canvas (x %.1f y %.1f w %.1f h %.1f): drawn as the game "
                "draws it", *(const float *)(s + 0x30), *(const float *)(s + 0x34), *(const float *)(s + 0x38),
                *(const float *)(s + 0x3C));
        }
        return 0;
    }
    crop = g_wsCrop && g_wsCam.crop;  // this frame's camera (WsCameraFrame ran before the cut-scene's 2D handlers)
    if (WsFlashRoute(g_scale2d, g_wsCut, crop, g_wsFlashIni, 0) != WS_FLASH_ZOOM ||
        !WsFlashRect(g_scale2d, crop, g_wsCam.zoom, g_wsCam.shift, r))
        return 0;
    memcpy(keep, s + 0x30, 16);
    memcpy(s + 0x30, r, 16);  // x, y, w, h (canvas units; the sprite is built at once from them in 565840)
    if (*(volatile DWORD *)0x10774B8 != g_wsFlashScene) {  // one line per scene
        const float kk = r[2] / 512.0f, cy = r[1] + 224.0f * kk;
        float a = 224.0f + (0.0f - cy) / kk, b = 224.0f + (448.0f - cy) / kk;  // the flash's rows on the screen's rows 0 / 448
        g_wsFlashScene = *(volatile DWORD *)0x10774B8;
        if (a < 0.0f) a = 0.0f;
        if (b > 448.0f) b = 448.0f;
        if (LogQuota(&g_wsQFlash, 40))
            Log("widescreen: cut-scene %lX flash picture fitted to the picture (x%.3f, rows %.0f .. %.0f; %s)", g_wsFlashScene,
                kk, a, b, crop ? kWsCutName[g_wsCut] : "no crop: the width filled");
    }
    return 1;
}
static void WsFlashPost(void *o, const float *keep)  // SpriteDraw40, after the trampoline: the stock rect back
{
    if (o && keep) memcpy((BYTE *)o + 0x30, keep, 16);
}

// ---------------------------------------------------------------- 2. the window look-out
static float WsLookLimitNow(void)  // L for the current size and squeeze (1: the stock clamp)
{
    if (!g_wsYawOk || g_wsPan != WS_PAN_FRAME || !g_haveConsts || !(g_scale2d > 1.001f)) return 1.0f;  // v3.62 WS362: Full = the stock +-1
    return WsLookYawLimit(g_scale2d, *(volatile int *)0x5D524C);
}
static void __cdecl WsYawClampC(float *yaw)  // both clamp sites (the game thread); NaN stays as the stock clamp leaves it
{
    if (yaw) *yaw = WsClampYaw(*yaw, WsLookLimitNow());
}
static __declspec(naked) void hkWsYawA(void)  // call from 0x54BC15 (after our `fstp st0`): edi = &w->yaw
{
    __asm {
        pushad
        pushfd
        push edi
        call WsYawClampC
        add esp, 4
        popfd
        popad
        ret                       // to 0x54BC1A: `jmp 54BC3B` (the pitch clamp)
    }
}
static const DWORD g_wsBackB = 0x54BC67;
static __declspec(naked) void hkWsYawB(void)  // jmp from 0x54BB0B (the scripted look, after 0x54EB40): esi = the work
{
    __asm {
        pushad
        pushfd
        lea eax, [esi + 20h]      // &w->yaw
        push eax
        call WsYawClampC
        add esp, 4
        popfd
        popad
        jmp dword ptr [g_wsBackB]
    }
}
// LookOutDraw (sh4windowmod.c, after the event's draw): 1 = handled here (the wide look-out), 0 = v3.41's BlackSides
static void WsSides(int left, int right)  // black over [0, left) and [w - right, w), as BlackSides
{
    void *dev = DEV;
    const int w = *(int *)0x5D524C, h = *(int *)0x5D5250;
    Rect8 r[2];
    Viewport8 vp, full;
    int n = 0;
    if (!dev || (left <= 0 && right <= 0) || DrawingOffscreen()) return;
    if (left > 0) { r[n].x1 = 0; r[n].y1 = 0; r[n].x2 = left; r[n].y2 = h; ++n; }
    if (right > 0) { r[n].x1 = w - right; r[n].y1 = 0; r[n].x2 = w; r[n].y2 = h; ++n; }
    full.x = full.y = 0; full.w = (DWORD)w; full.h = (DWORD)h; full.minZ = 0.0f; full.maxZ = 1.0f;
    if (FAILED(((Viewport_t)VT(dev, VT_GETVP))(dev, &vp))) vp = full;
    ((Viewport_t)VT(dev, VT_SETVP))(dev, &full);
    ((Clear_t)VT(dev, VT_CLEAR))(dev, (DWORD)n, r, 1 /* D3DCLEAR_TARGET */, 0xFF000000, 1.0f, 0);
    if (g_pixAlign) PillarQuads(dev, w, h, left, right);  // (v3.42 EG342: column 0 and the inner edges for sure)
    ((Viewport_t)VT(dev, VT_SETVP))(dev, &vp);
}
// 0x4EFC65 (was call 50BE60, MsgBoxUpdate): the pillars of Vanilla Frame first (after the scene, the filters and where the
// bars were drawn; before the message box, the subtitles and every text)
static int PicFilledNow(void);  // v3.62 MERGE: pausepic.inc (DS362): the pause picture refit this frame
static void __cdecl WsMsgBox(void)
{
    if (g_wsCrop && g_wsPillarPx > 0 && !PicFilledNow()) {  // v3.70.1 P3: Original's pillars too (Black Bars had no crop)  // v3.66 CS366: != Black Bars (Full Width has no pillars: 0 px)  // v3.62 MERGE: not over DS362's refit pause picture (it fills the screen; the pillars are the last cut-scene frame's)
        // v3.62 WS362: Cut-scene Sides = Ambient: the picture's edge, mirrored, blurred, darkened; black on any failure
        const char *why = NULL;
        int drawn = 0;
        if (g_wsSides == WS_SIDES_AMBIENT) {
            LARGE_INTEGER t0, t1, qf;
            QueryPerformanceCounter(&t0);
            drawn = WsAmbDraw(g_wsPillarPx, g_wsPillarPx, &why);
            QueryPerformanceCounter(&t1);
            if (drawn && QueryPerformanceFrequency(&qf) && qf.QuadPart > 0) {
                const double ms = 1000.0 * (double)(t1.QuadPart - t0.QuadPart) / (double)qf.QuadPart;
                g_wsAmbMs += ms;
                if (ms > g_wsAmbMsMax) g_wsAmbMsMax = ms;
            }
        }
        if (drawn) {
            ++g_wsAmbN;
        } else {
            WsSides(g_wsPillarPx, g_wsPillarPx);
            if (g_wsSides == WS_SIDES_AMBIENT) {
                ++g_wsAmbBlackN;
                if (why && why != g_wsAmbWhyLast && LogQuota(&g_wsQAmb, 200))
                    Log("widescreen: the ambient cut-scene sides were not drawn (%s): black sides", why);
                g_wsAmbWhyLast = why;
            }
        }
    }
    ((void(__cdecl *)(void))0x50BE60)();
}
// v3.63 WP363: Stretch Panes drew this frame: once per view its line, and a line the first time each pan end is reached
static void WsLookStretchLines(int w, float yaw, DWORD now)
{
    static float s_yawMin, s_yawMax;
    const float k = WsCanvasK(w, g_scale2d), E = WpExtra(g_scale2d);
    float fl, fr, sl, sr;
    WpFrameEdges(yaw, g_scale2d, &fl, &fr);
    WpScreenEdges(g_scale2d, &sl, &sr);
    if (now - g_wsLookLast > 3000) {  // a new view (draws with no gap over 3 s)
        s_yawMin = s_yawMax = yaw;
        if (LogQuota(&g_wsQLook, 30))
            Log("widescreen: Room 302's window view at %dx%d: full width, the stock pan +-1; stretch panes: the window %.0f "
                "canvas units wide (stock 1024), its plain glass middle x%.2f, one post at each screen edge at the pan ends",
                w, *(volatile int *)0x5D5250, WP_FRAME_W + 2.0f * E, (512.0f + 2.0f * E) / 512.0f);
    }
    if (yaw < s_yawMin && yaw == yaw) {
        if (yaw <= -0.999f && s_yawMin > -0.999f && LogQuota(&g_wsQLookEnd, 40))
            Log("widescreen: Room 302's window view reached the left end (yaw %.3f): stretch panes, the post's outer edge "
                "%.1f px beyond the screen edge", yaw, (sl - fl) * k);
        s_yawMin = yaw;
    }
    if (yaw > s_yawMax) {
        if (yaw >= 0.999f && s_yawMax < 0.999f && LogQuota(&g_wsQLookEnd, 40))
            Log("widescreen: Room 302's window view reached the right end (yaw %.3f): stretch panes, the post's outer edge "
                "%.1f px beyond the screen edge", yaw, (fr - sr) * k);
        s_yawMax = yaw;
    }
}
static void WsLookStretchRefused(const char *why)  // v3.63 WP363: a line when the reason changes (bounded)
{
    static const char *s_last;
    if (!why || why == s_last) return;
    s_last = why;
    if (LogQuota(&g_wsQStretch, 20))
        Log("widescreen: Room 302's window view: stretch panes not drawn (%s): the frame's post drawn on (WindowViewPan=Full's "
            "look)", why);
}
static int WsLookDraw(const BYTE *task)
{
    const BYTE *wk;
    float yaw;
    int w, left = 0, right = 0;
    DWORD now;
    if (!g_wsLookOk || !task || !g_haveConsts || !(g_scale2d > 1.001f)) return 0;
    wk = *(const BYTE *const *)(task + 0x408);  // task->work_ptr: EvLookWork (decomp include/haunting_54a220.h)
    if (!wk || *(const int *)(wk + 0x54)) return 0;  // no frame drawn this time (unk_54 != 0): v3.41's rule (4:3 sides) as before
    yaw = *(const float *)(wk + 0x20);
    w = *(volatile int *)0x5D524C;
    now = GetTickCount();
    if (g_wsPan == WS_PAN_STRETCH) {  // v3.63 WP363: the frame was drawn wider (winpanes.inc): nothing beyond it to cover
        const char *why = NULL;
        if (WpFrameDone(&why)) {
            WsLookStretchLines(w, yaw, now);
            g_wsLookLast = now;
            return 1;
        }
        WsLookStretchRefused(why);  // else v3.62's Full for this frame
    }
    if (g_wsPan == WS_PAN_FULL || g_wsPan == WS_PAN_STRETCH) {  // v3.62 WS362: the stock pan; beyond the frame picture its post drawn on (else black)  // v3.63 WP363: + Stretch's fallback
        static float s_yawMin, s_yawMax;
        const char *why = NULL;
        int cl = 0, cr = 0, drawn = WsLookExtendDraw(g_scale2d, yaw, &cl, &cr, &why);
        if (!drawn) WsLookSides(w, g_scale2d, yaw, &left, &right);
        if (now - g_wsLookLast > 3000) {  // a new view: its line, and the pan range seen in it from now on
            s_yawMin = s_yawMax = yaw;
            if (LogQuota(&g_wsQLook, 30))
                Log("widescreen: Room 302's window view at %dx%d: full width, the stock pan +-1; %s %d | %d px beyond the frame%s%s",
                    w, *(volatile int *)0x5D5250, drawn ? "the frame's post drawn on" : "black", drawn ? cl : left,
                    drawn ? cr : right, why ? " (" : "", why ? why : "");
        }
        if (yaw < s_yawMin && yaw == yaw) {  // the first time a view reaches a pan end: one line (the user's check)
            if (yaw <= -0.999f && s_yawMin > -0.999f && LogQuota(&g_wsQLookEnd, 40))
                Log("widescreen: Room 302's window view reached the left end (yaw %.3f): %d | %d px drawn on", yaw, cl, cr);
            s_yawMin = yaw;
        }
        if (yaw > s_yawMax) {
            if (yaw >= 0.999f && s_yawMax < 0.999f && LogQuota(&g_wsQLookEnd, 40))
                Log("widescreen: Room 302's window view reached the right end (yaw %.3f): %d | %d px drawn on", yaw, cl, cr);
            s_yawMax = yaw;
        }
        g_wsLookLast = now;
        if (!drawn) WsSides(left, right);
        return 1;
    }
    WsLookSides(w, g_scale2d, yaw, &left, &right);
    if (now - g_wsLookLast > 3000 && LogQuota(&g_wsQLook, 30))  // once per view (draws with no gap over 3 s), as VW341's line
        Log("widescreen: Room 302's window view at %dx%d: full width, the pan held to +-%.2f (stock +-1); black beyond the frame "
            "%d | %d px", w, *(volatile int *)0x5D5250, WsLookLimitNow(), left, right);
    g_wsLookLast = now;
    WsSides(left, right);
    return 1;
}

// ---------------------------------------------------------------- the row (Display > Cut-scene View; Presentation origin page)
// v3.70.1 P3: + WSM_GREY (MSG_V61 + 120, 9 of the row's 16 ids 112 .. 127: no new block): V0 / D0 Original, V1 / D1 Zoom,
// V2 / D2 Full Width (the row's order = the enum's)
enum { WSM_L, WSM_V0, WSM_V1, WSM_D0, WSM_D1, WSM_V2, WSM_D2, WSM_NA, WSM_GREY, WSM_N };  // MSG_V61 + 112 .. (BRIEF_COMMON: w8's ids 112 .. 127)  // v3.66 CS366: + V2 / D2 (Full Width; 8 of the 16)
typedef char WsTextsFit[WSM_N <= 16 ? 1 : -1];
static BYTE g_txtWs[WSM_N][80];
static DWORD g_wsIds[WS_CUT_N];
static int g_presWs = -1;           // its row on the Presentation origin page
static const BYTE *WsText(int id)
{
    const int i = id - (MSG_V61 + 112);
    return g_txtWs[i >= 0 && i < WSM_N ? i : WSM_NA];
}
// the row's order: v3.70.1 P3: Original / Zoom / Full Width = WS_CUT_ORIGINAL / ZOOM / FILL (the enum's order)
static int WsRowOf(int mode) { return mode >= 0 && mode < WS_CUT_N ? mode : WS_CUT_DEFAULT; }
static int WsModeOf(int row) { return row >= 0 && row < WS_CUT_N ? row : WS_CUT_DEFAULT; }
// v3.70.1 P3: the game picture is no wider than 4:3: the three Wide Screen rows are grey and inert ("Only for wide screens.")
static int WsNarrowNow(void) { return WsNarrow(*(volatile int *)0x5D524C, *(volatile int *)0x5D5250); }
static void WsSet(int mode, const char *from)
{
    const int was = g_wsCut;
    if (mode < 0 || mode >= WS_CUT_N) return;  // v3.66 CS366: + Full Width  // v3.70.1 P3: Original / Zoom / Full Width
    g_wsCut = mode;
    g_wsUnsaved = 0;
    if (!g_iniFallback && !WritePrivateProfileStringA("Window", "CutsceneView", kWsCutIni[mode], g_iniPath)) {
        g_wsUnsaved = 1;
        Log("widescreen: Cutscenes %s (was %s; %s) applies now but could not be saved in SH4Refined.ini (error %lu)",
            kWsCutName[mode], kWsCutName[was], from, GetLastError());
    } else if (LogQuota(&g_wsQRow, 100)) {
        Log("widescreen: Cutscenes %s (was %s; %s)%s", kWsCutName[mode], kWsCutName[was], from,
            g_wsCutOk ? "" : " (its hooks are not in: no effect)");
    }
}
static int __cdecl WsIn(BYTE *cfg, int count)
{
    int v;
    (void)cfg;
    (void)count;
    if (!g_wsCutOk || WsNarrowNow()) {  // v3.70.1 P3: + grey at 4:3
        return GreyRowBuzz();  // v3.75 Z: once per press, not every frame of a hold  // the buzzer: nothing to change
    }
    v = StepValue(WsRowOf(g_wsCut), WS_CUT_N);
    if (v >= 0) WsSet(WsModeOf(v), "Options");
    return 0;
}
static int __cdecl WsGet(void) { return WsRowOf(g_wsCut); }
static int __cdecl WsDesc(void)  // v3.66 CS366: + Full Width's line
{
    // v3.70.1 P3: + the 4:3 grey; D0 Original, D1 Zoom, D2 Full Width
    return MSG_V61 + 112 + (!g_wsCutOk ? WSM_NA : WsNarrowNow() ? WSM_GREY : g_wsCut == WS_CUT_ORIGINAL ? WSM_D0 :
                            g_wsCut == WS_CUT_FILL ? WSM_D2 : WSM_D1);
}
// ---------------------------------------------------------------- v3.62 WS362: the row Display > Cut-scene Sides
// v3.70.1 P3: the row is Menus = Wide Art / Black / Full Width (V2 / D2 new) + the 4:3 grey (GREY43): MSG_V62 + 0 .. 9 of
// the block's 16 ids (no new block)
enum { WSS_L, WSS_V0, WSS_V1, WSS_D0, WSS_D1, WSS_GREY, WSS_NA, WSS_V2, WSS_D2, WSS_GREY43, WSS_N };
#define WS_MENUS_N 3  // v3.70.1 P3: the Menus row's values (Wide Art, Black, Full Width)  // MSG_V62 + 0 .. (BRIEF_COMMON: w1's ids 0 .. 15)
typedef char WsSidesTextsFit[WSS_N <= 16 ? 1 : -1];
static BYTE g_txtWsS[WSS_N][80];
static DWORD g_wsSidesIds[WS_MENUS_N];  // v3.70.1 P3: three values (was WS_SIDES_N)
static int g_presWsSides = -1;      // its row on the Presentation origin page (3)
static const BYTE *WsSidesText(int id)  // MsgText: MSG_V62 + 0 .. 15
{
    const int i = id - MSG_V62;
    return g_txtWsS[i >= 0 && i < WSS_N ? i : WSS_NA];
}
// v3.62 MERGE: the row is Display > Wide Sides: it drives WS362's cut-scene sides and MN362's menu sides (menuwide.inc,
// included before this file), so it is grey (and inert) only when neither can show: the cut-scene hooks are not in and
// Menus43's sprite / flush hooks are not in (or MenuPillars=0). With Black Bars its cut-scene part rests (no sides then).
// v3.63 WS363 (staging/aspect_research/REPORT.md stage 1 / 4, the user 2026-11-29: no run-time Ambient look; black until
// a picture has its Wide Art): the row stays, always grey and inert, showing Black and Black's line ("Wide Art comes
// with its pack"); Ambient is only the hidden ini value (CutsceneSides / MenuSides = Ambient), never shown on the row.
// v3.63 WA363 (stage 2d, the user's approval of Wide Art): the row is live again and is the menus' half only: Wide Art
// (row value 0, the default: each picture's own wider art, black where it has none) / Black (1), written to
// [Window] MenuSides. Cut-scenes stay Black whatever it shows ([Window] CutsceneSides, read on its own, hidden Ambient;
// the row's line says so). Grey (and inert) only when the menu hooks are not in (sprite draw / flush, MenuPillars=0).
// A hidden MenuSides=Ambient shows as Black.
static int WsSidesGrey(void) { return !(g_menuPillars && g_spr40Tramp && g_flushTramp); }  // v3.63 WA363 (WS363: always 1)
static int WsSidesRow(void) { return MwSidesRowOf(g_mwSides); }  // v3.63 WA363: the row's value (0 Wide Art, 1 Black)  // v3.70.1 P3: 2 Full Width (menuwide_sim.h)
// v3.70.1 P3: + the 4:3 grey of both rows on their origin page (StockMoves=0 / no layout; on the Wide Screen page
// OlGreyDrawn greys its value rows by the page)
static int WsRowGrey(int page, int row)  // OlGreyDrawn
{
    if (page != 3 || row < 0) return 0;
    if (row == g_presWsSides) return WsSidesGrey() || WsNarrowNow();
    return row == g_presWs && WsNarrowNow();
}
static int WsValueIdGreyed(int id)  // RowValueC: the row's value ids while it is grey
{
    // v3.70.1 P3: + Full Width (V2), the 4:3 grey, and the Cutscenes / Movies value ids at 4:3
    if (g_presWsSides >= 0 && (WsSidesGrey() || WsNarrowNow()) &&
        ((id >= MSG_V62 + WSS_V0 && id <= MSG_V62 + WSS_V1) || id == MSG_V62 + WSS_V2))
        return 1;
    if (!WsNarrowNow()) return 0;
    return (id >= MSG_V61 + 112 + WSM_V0 && id <= MSG_V61 + 112 + WSM_V1) || id == MSG_V61 + 112 + WSM_V2 ||
           (id >= MSG_V66 + 112 && id < MSG_V66 + 115);  // movies.inc's three value ids (MV_ID0 + 0 .. 2)
}
// v3.62 MERGE: Wide Sides' menu half: MN362's g_mwSides (menuwide.inc) follows at once and [Window] MenuSides is written
// too (MwReadIni still reads it on its own at the next start). v3.63 WA363: the row's only half (mw = a MW_SIDES_ value);
// CutsceneSides is no longer written by the row (cut-scenes stay Black).
static void WsMenuSidesSet(int mw, const char *from)
{
    const int was = g_mwSides;
    if (mw == was || mw < MW_SIDES_BLACK || mw > MW_SIDES_FULLWIDTH) return;  // v3.70.1 P3: + Full Width
    g_mwSides = mw;
    if (!g_iniFallback && !WritePrivateProfileStringA("Window", "MenuSides", kMwSidesIni[mw], g_iniPath))
        Log("menus wide: Wide Sides %s (%s) applies now to the menus but [Window] MenuSides could not be saved (error %lu)",
            kMwSidesIni[mw], from, GetLastError());
    else if (LogQuota(&g_wsQRow, 100))  // v3.63 WA363: the row's line (was widescreen's, for CutsceneSides)
        Log("menus wide: Wide Sides %s (was %s; %s); cut-scenes stay %s", kMwSidesIni[mw], kMwSidesIni[was], from,
            kWsSidesName[g_wsSides]);
}
static int __cdecl WsSidesIn(BYTE *cfg, int count)
{
    int v;
    (void)cfg;
    (void)count;
    if (WsSidesGrey() || WsNarrowNow()) {  // v3.70.1 P3: + grey at 4:3
        return GreyRowBuzz();  // v3.75 Z: once per press, not every frame of a hold  // the buzzer: the menu hooks are not in (v3.63 WA363; WS363: always)
    }
    v = StepValue(WsSidesRow(), WS_MENUS_N);  // v3.63 WA363: the row's order: Wide Art, Black  // v3.70.1 P3: + Full Width
    if (v >= 0) WsMenuSidesSet(MwSidesOfRow(v), "Options");
    return 0;
}
static int __cdecl WsSidesGet(void) { return WsSidesRow(); }  // v3.63 WA363 (WS363: Black only)
static int __cdecl WsSidesDesc(void)
{
    // v3.63 WA363: the value's line (WS363: Black's always); the hooks' reason when the menu hooks are not in
    // v3.70.1 P3: + the 4:3 grey and Full Width's line
    return MSG_V62 + (WsSidesGrey() ? WSS_GREY : WsNarrowNow() ? WSS_GREY43 : WsSidesRow() == 0 ? WSS_D0 :
                      WsSidesRow() == 2 ? WSS_D2 : WSS_D1);
}
static int WsSidesFillRow(DWORD *t, int n)
{
    Encode(g_txtWsS[WSS_L], sizeof g_txtWsS[0], OLW_WIDESCREEN_MENUS_L);  // v3.62 MERGE: Wide Sides (was Cut-scene Sides)  // v3.64 OL364  // v3.70.1 P3: Menus (was Menu Sides)
    Encode(g_txtWsS[WSS_V0], sizeof g_txtWsS[0], OLW_WIDESCREEN_MENUS_V_WIDE_ART);  // v3.63 WA363: Wide Art (was Ambient)  // v3.64 OL364
    Encode(g_txtWsS[WSS_V1], sizeof g_txtWsS[0], OLW_WIDESCREEN_MENUS_V_BLACK);  // v3.64 OL364
    Encode(g_txtWsS[WSS_D0], sizeof g_txtWsS[0], OLW_WIDESCREEN_MENUS_VD_WIDE_ART);  // v3.63 WA363  // v3.64 OL364
    Encode(g_txtWsS[WSS_D1], sizeof g_txtWsS[0], OLW_WIDESCREEN_MENUS_VD_BLACK);  // v3.64 OL364
    Encode(g_txtWsS[WSS_V2], sizeof g_txtWsS[0], OLW_WIDESCREEN_MENUS_V_FULL_WIDTH);  // v3.70.1 P3
    Encode(g_txtWsS[WSS_D2], sizeof g_txtWsS[0], OLW_WIDESCREEN_MENUS_VD_FULL_WIDTH);  // v3.70.1 P3
    Encode(g_txtWsS[WSS_GREY43], sizeof g_txtWsS[0], OLW_WIDESCREEN_GREY_43);  // v3.70.1 P3
    Encode(g_txtWsS[WSS_GREY], sizeof g_txtWsS[0], OLW_DISPLAY_MENU_SIDES_GREY);  // v3.64 OL364
    Encode(g_txtWsS[WSS_NA], sizeof g_txtWsS[0], OLW_NA_GAME);
    g_wsSidesIds[0] = MSG_V62 + WSS_V0;  // v3.63 WA363: row value 0 = Wide Art (was WS_SIDES_AMBIENT)
    g_wsSidesIds[1] = MSG_V62 + WSS_V1;  // row value 1 = Black
    g_wsSidesIds[2] = MSG_V62 + WSS_V2;  // v3.70.1 P3: row value 2 = Full Width
    g_presWsSides = n;
    FillRow(t + 7 * n++, WsSidesIn, WsSidesGet, g_wsSidesIds, WS_MENUS_N, MSG_V62 + WSS_L, WsSidesDesc);
    return n;
}

static int WsFillRow(DWORD *t, int n)  // ApplyAspectMenu: after Renderer / Opening; the next free rows (v3.62 WS362: two)
{
    // v3.70.1 P3: Cutscenes = Original (V0) / Zoom (V1) / Full Width (V2) + the 4:3 grey
    Encode(g_txtWs[WSM_L], sizeof g_txtWs[0], OLW_WIDESCREEN_CUTSCENES_L);
    Encode(g_txtWs[WSM_V0], sizeof g_txtWs[0], OLW_WIDESCREEN_CUTSCENES_V_ORIGINAL);  // v3.70.1 P3: new (the 4:3 frame as the game shows it)
    Encode(g_txtWs[WSM_V1], sizeof g_txtWs[0], OLW_WIDESCREEN_CUTSCENES_V_ZOOM);  // v3.70.1 P3: Zoom (was No Bars; Black Bars removed)
    Encode(g_txtWs[WSM_D0], sizeof g_txtWs[0], OLW_WIDESCREEN_CUTSCENES_VD_ORIGINAL);
    Encode(g_txtWs[WSM_D1], sizeof g_txtWs[0], OLW_WIDESCREEN_CUTSCENES_VD_ZOOM);
    Encode(g_txtWs[WSM_V2], sizeof g_txtWs[0], OLW_WIDESCREEN_CUTSCENES_V_FULL_WIDTH);  // v3.66 CS366: Full Width
    Encode(g_txtWs[WSM_D2], sizeof g_txtWs[0], OLW_WIDESCREEN_CUTSCENES_VD_FULL_WIDTH);  // v3.66 CS366
    Encode(g_txtWs[WSM_NA], sizeof g_txtWs[0], OLW_NA_GAME);
    Encode(g_txtWs[WSM_GREY], sizeof g_txtWs[0], OLW_WIDESCREEN_GREY_43);  // v3.70.1 P3
    g_wsIds[0] = MSG_V61 + 112 + WSM_V0;  // v3.70.1 P3: row value 0 = Original
    g_wsIds[1] = MSG_V61 + 112 + WSM_V1;  //            row value 1 = Zoom
    g_wsIds[2] = MSG_V61 + 112 + WSM_V2;  // v3.66 CS366: row value 2 = Full Width
    g_presWs = n;
    FillRow(t + 7 * n++, WsIn, WsGet, g_wsIds, WS_CUT_N, MSG_V61 + 112 + WSM_L, WsDesc);
    return WsSidesFillRow(t, n);  // v3.62 WS362: Cut-scene Sides, the next row
}
static void WsSnapshot(void) { g_wsCutSnap = g_wsCut, g_wsSidesSnap = g_wsSides, g_wsMenuSnap = g_mwSides; }  // ResetPages (v3.62 WS362: + the sides; v3.63 WA363: + the menus' sides)
static int WsChanged(void) { return g_snapOn && (g_wsCut != g_wsCutSnap || g_mwSides != g_wsMenuSnap); }  // PadChanged (v3.63 WA363: the row is MenuSides)
static int WsRowChanged(int row)                                              // RowChangedDraw (Presentation origin rows); -1 = not ours
{
    if (row >= 0 && row == g_presWsSides) return g_snapOn && g_mwSides != g_wsMenuSnap;  // v3.62 WS362  // v3.63 WA363: MenuSides
    if (row < 0 || row != g_presWs) return -1;
    return g_snapOn && g_wsCut != g_wsCutSnap;
}
static void WsDiscard(void)                                                   // DiscardOwn ("No")
{
    if (g_wsCut != g_wsCutSnap) WsSet(g_wsCutSnap, "Options: No at the exit");
    if (g_mwSides != g_wsMenuSnap) WsMenuSidesSet(g_wsMenuSnap, "Options: No at the exit");  // v3.62 WS362  // v3.63 WA363: MenuSides
}

// ---------------------------------------------------------------- install (ApplyAspectMenu, after Menus43)
static void WsReadIni(void)
{
    char buf[48];
    int known;
    GetPrivateProfileStringA("Window", "CutsceneView", "", buf, sizeof buf, g_iniPath);
    g_wsCut = WsCutParse(buf, &known);
    if (!known) Log("widescreen: [Window] CutsceneView=%s is not Original, Zoom or FullWidth: FullWidth", buf);  // v3.66 CS366: + FullWidth  // v3.70.1 P3: the new words and default
    {   // v3.70.1 P3: an old word (Vanilla / 1 -> Zoom, Wide / 0 -> FullWidth, ...) is rewritten once; the value is kept
        const char *word = g_iniFallback ? NULL : WsCutIniWord(buf);
        if (word) {
            if (WritePrivateProfileStringA("Window", "CutsceneView", word, g_iniPath))
                Log("settings: [Window] CutsceneView=%s is now %s (Options > Display > Wide Screen > Cutscenes %s)%s", buf, word,
                    kWsCutName[g_wsCut], g_wsCut == WS_CUT_FILL && WsCutParse(buf, &known) == WS_CUT_FILL &&
                    !WsSame(buf, "Full Width") ? ": Black Bars is gone" : "");
            else
                Log("settings: [Window] CutsceneView=%s could not be rewritten as %s (error %lu); it still reads as %s", buf, word,
                    GetLastError(), kWsCutName[g_wsCut]);
        }
    }
    g_wsCutSnap = g_wsCut;
    GetPrivateProfileStringA("Window", "CutsceneNoBars", "", buf, sizeof buf, g_iniPath);
    g_wsNoBars = WsNoBarsParse(buf, &known);
    if (!known) Log("widescreen: [Window] CutsceneNoBars=%s is not Pillars or Fill: Pillars", buf);
    g_wsLookWant = GetPrivateProfileIntA("Window", "WindowViewWide", 1, g_iniPath) != 0;
    GetPrivateProfileStringA("Window", "CutsceneSides", "", buf, sizeof buf, g_iniPath);  // v3.62 WS362
    g_wsSides = WsSidesParse(buf, &known);
    if (!known) Log("widescreen: [Window] CutsceneSides=%s is not Ambient or Black: Black", buf);  // v3.63 WS363: Black
    g_wsSidesSnap = g_wsSides;
    GetPrivateProfileStringA("Window", "WindowViewPan", "", buf, sizeof buf, g_iniPath);  // v3.62 WS362 (hidden)
    g_wsPan = WsPanParse(buf, &known);
    if (!known) Log("widescreen: [Window] WindowViewPan=%s is not Stretch, Full or Frame: Stretch", buf);  // v3.63 WP363 (was Full)
    GetPrivateProfileStringA("Window", "CutsceneShift", "", buf, sizeof buf, g_iniPath);  // v3.63 FT363 (hidden)
    g_wsShift = WsShiftParse(buf, &known);
    if (!known) Log("widescreen: [Window] CutsceneShift=%s is not All or Off: All", buf);
    g_wsFrustumWide = GetPrivateProfileIntA("Window", "FrustumWide", 1, g_iniPath) != 0;  // v3.63 FT363 (stage 1c, hidden)
    GetPrivateProfileStringA("Window", "CutsceneWindowBars", "", buf, sizeof buf, g_iniPath);  // v3.66 CS366 (hidden)
    g_wsWinBarsOff = WsWinBarsParse(buf, &known);
    if (!known) Log("widescreen: [Window] CutsceneWindowBars=%s is not Off or Game: Off", buf);
    g_wsLeadIn = GetPrivateProfileIntA("Window", "CutscenePeepLeadIn", 1, g_iniPath) != 0;  // v3.66 CS366 (hidden)
    GetPrivateProfileStringA("Window", "CutsceneFlash", "", buf, sizeof buf, g_iniPath);  // v3.66 CS366 (hidden)
    g_wsFlashIni = WsFlashParse(buf, &known);
    if (!known) Log("widescreen: [Window] CutsceneFlash=%s is not Zoom or Off: Zoom", buf);
}
static int WsPokeAll(const DWORD *va, BYTE (*want)[16], const BYTE (*stock)[16], const int *len, int n, const char *what)
{
    int i, k;
    for (i = 0; i < n; ++i)
        if (!Poke(va[i], want[i], len[i]) || memcmp((const void *)(ULONG_PTR)va[i], want[i], len[i])) {
            for (k = 0; k <= i; ++k)  // all or nothing: put the stock bytes back (each checked)
                if (!Poke(va[k], stock[k], len[k]) || memcmp((const void *)(ULONG_PTR)va[k], stock[k], len[k]))
                    LogAnomaly("widescreen", "%s: %08lX could not be put back to the game's bytes", what, va[k]);
            Log("widescreen: %s: writing %08lX failed (error %lu): rolled back", what, va[i], GetLastError());
            return 0;
        }
    return 1;
}
static void WsRel(BYTE *b, BYTE op, DWORD at, const void *to)
{
    const DWORD rel = (DWORD)(ULONG_PTR)to - (at + 5);
    b[0] = op;
    memcpy(b + 1, &rel, 4);
}
#include "winreach.inc"  // v3.63.3 WP3633: the street's reach matched to 4:3's (WrReadIni / WrInstall from WsInstall)
// v3.63 FT363: the lens shift for rooms, props and shadows (after the cut-scene camera hooks are in): 0x4229E5 /
// 0x424AF3 call WsCullProjRoom / WsCullProjShadow instead of 0x41D240, all or nothing; else (or Off) no lens shift
static void WsShiftInstall(void)
{
    static const Site kCull[2] = {
        { 0x4229E5, { 0xE8, 0x56, 0xA8, 0xFF, 0xFF }, 5 },  // 0x422940 (the rigid model's matrices): call 41D240 (div 7.0)
        { 0x424AF3, { 0xE8, 0x48, 0x87, 0xFF, 0xFF }, 5 },  // ShadowPrepare 0x424A30: call 41D240 (div 1.9)
    };
    static const Site kCallee[2] = {  // called by WsCullProj, not patched
        { 0x41D240, { 0xD9, 0x05, 0x9C, 0x72, 0x5B, 0x00, 0x8B, 0x44, 0x24, 0x04, 0xD8, 0x74, 0x24, 0x0C, 0x56 }, 15 },  // CameraBuildCullProjection
        { 0x41D200, { 0x56, 0x8B, 0x74, 0x24, 0x08, 0x8B, 0xC6, 0xE8, 0xC4, 0xFE, 0xFF, 0xFF, 0x8D, 0x86, 0xA0, 0x00, 0x00, 0x00 }, 18 },  // CameraGetProjectionBPtr (cam+0xA0)
    };
    DWORD va[2] = { 0x4229E5, 0x424AF3 };
    BYTE want[2][16], stock[2][16];
    int len[2] = { 5, 5 }, i, bad = 0;
    g_wsShiftOk = 0;
    if (g_wsShift == WS_SHIFT_OFF) {
        Log("widescreen: cut-scene lens shift: Off ([Window] CutsceneShift=Off): No Bars centres nothing; bodies, rooms and shadows "
            "all unshifted (the picture sits as the rooms showed it in v3.62)");
        return;
    }
    for (i = 0; i < 4; ++i) {
        const Site *s = i < 2 ? &kCull[i] : &kCallee[i - 2];
        if (!SiteOk(s)) {
            const BYTE *p = (const BYTE *)(ULONG_PTR)s->va;
            Log("widescreen: unexpected bytes at %08lX (%02X %02X %02X %02X ...): the cut-scene lens shift is off (no shift for "
                "anything: bodies and rooms alike)", s->va, p[0], p[1], p[2], p[3]);
            ++bad;
        }
    }
    if (bad) return;
    WsRel(want[0], 0xE8, va[0], WsCullProjRoom);
    WsRel(want[1], 0xE8, va[1], WsCullProjShadow);
    for (i = 0; i < 2; ++i) memcpy(stock[i], kCull[i].stock, 5);
    g_wsShiftOk = WsPokeAll(va, want, (const BYTE(*)[16])stock, len, 2, "cut-scene lens shift");
    if (g_wsShiftOk)
        Log("widescreen: cut-scene lens shift: All ([Window] CutsceneShift=All): No Bars' shift in every projection of the draw "
            "camera: bodies, effects, rooms, props and the game's shadows (004229E5 / 00424AF3 hooked)");
    else
        Log("widescreen: the cut-scene lens shift could not be installed: no shift for anything (bodies and rooms alike)");
}
static void WsInstall(void)
{
    static const Site kCam[5] = {
        { 0x4EF867, { 0xE8, 0x84, 0xC5, 0x06, 0x00 }, 5 },  // CameraCutsceneFrame: call 55BDF0 (DrawCameraApply)
        { 0x4EF7E7, { 0xE9, 0x04, 0xC6, 0x06, 0x00 }, 5 },  // the play camera step 0x4EF7C0: jmp 55BDF0
        { 0x41D111, { 0xE8, 0x1A, 0xFB, 0xFF, 0xFF }, 5 },  // CameraUpdate: call 41CC30 (the frustum, between the projections and the products)
        { 0x4EFC65, { 0xE8, 0xF6, 0xC1, 0x01, 0x00 }, 5 },  // the render frame: call 50BE60 (MsgBoxUpdate, after the bars)
        { 0x41CA70, { 0x8B, 0x44, 0x24, 0x04, 0xD9, 0x44, 0x24, 0x08, 0x8B, 0x88, 0x80, 0x02, 0x00, 0x00 }, 14 },  // CameraSetZoom (only checked)
    };
    static const Site kBars = { 0x4EFC56, { 0xE8, 0x15, 0x4C, 0x00, 0x00 }, 5 };  // call 4F4870 (stock: Menus43 off)
    static const Site kYaw[2] = {
        { 0x54BC13, { 0xD8, 0x1D, 0x9C, 0x72, 0x5B, 0x00, 0xDF, 0xE0, 0xF6, 0xC4, 0x41 }, 11 },  // fcomp [5B729C] (1.0); fnstsw; test ah,41h
        { 0x54BB0B, { 0xE9, 0x57, 0x01, 0x00, 0x00 }, 5 },  // jmp 54BC67 (the scripted look's yaw is in)
    };
    static const Site kCopy = { 0x4036E0, { 0x83, 0xEC, 0x14, 0xA1, 0xE0, 0x8D, 0x6E, 0x00 }, 8 };  // v3.62 WS362: RenderCopyBackBufferToTexture (called, not patched)
    int i, bad = 0;
    WsReadIni();
    WrReadIni();  // v3.63.3 WP3633: hidden [Window] WindowViewReach
    if (!SiteOk(&kCopy)) {  // v3.62 WS362: the frame copy both draws call: not the game's: black sides, black beyond the window frame
        g_wsAmbDead = g_wsLookDead = 1;
        Log("widescreen: 004036E0 (the game's frame copy) has unexpected bytes: the ambient cut-scene sides and the window view's "
            "drawn-on frame are off (black)");
    }
    // 1. the cut-scene camera ([Window] CutsceneViewPatch=0: not installed; the row then buzzes)
    if (!GetPrivateProfileIntA("Window", "CutsceneViewPatch", 1, g_iniPath)) {
        Log("widescreen: [Window] CutsceneViewPatch=0: cut-scenes keep v3.60's look (wide, bars); nothing patched");
    } else {
        for (i = 0; i < 5; ++i)
            if (!SiteOk(&kCam[i])) {
                const BYTE *p = (const BYTE *)(ULONG_PTR)kCam[i].va;
                Log("widescreen: unexpected bytes at %08lX (%02X %02X %02X %02X ...): cut-scenes keep v3.60's look", kCam[i].va, p[0], p[1], p[2], p[3]);
                ++bad;
            }
        if (!bad) {
            DWORD va[4] = { 0x4EF867, 0x4EF7E7, 0x41D111, 0x4EFC65 };
            BYTE want[4][16], stock[4][16];
            int len[4] = { 5, 5, 5, 5 };
            WsRel(want[0], 0xE8, va[0], WsCutApply);
            WsRel(want[1], 0xE9, va[1], WsPlayApply);
            WsRel(want[2], 0xE8, va[2], hkWsFrustum);
            WsRel(want[3], 0xE8, va[3], WsMsgBox);
            for (i = 0; i < 4; ++i) memcpy(stock[i], kCam[i].stock, 5);
            g_wsCutOk = WsPokeAll(va, want, (const BYTE(*)[16])stock, len, 4, "cut-scene camera");
        }
        if (g_wsCutOk) {  // v3.61 V361-003: the bars are part of the all-or-nothing set (WS361-001): Vanilla Frame never runs with the bars on
            const BYTE *p = (const BYTE *)0x4EFC56;
            const DWORD tgt = 0x4EFC56 + 5 + *(const DWORD *)(p + 1);
            int barsOk;
            if (!memcmp((const void *)(ULONG_PTR)kBars.va, kBars.stock, kBars.len)) {  // Menus43 off: 0x4EFC56 is still the game's call: ours now
                // (v3.62 WS362: a plain memcmp, not SiteOk: with Menus43 on, its CinemaBars hook is there by design and
                // v3.61's SiteOk counted it as a failed byte check of the start: LOGCHECK_v361 1.2)
                g_wsBarsOwn = PokeBranch(0x4EFC56, 0xE8, WsCinemaBars, 5);
                barsOk = g_wsBarsOwn;
                if (!barsOk) Log("widescreen: 004EFC56 could not be written (error %lu)", GetLastError());
            } else {  // Menus43 on: its CinemaBars must be the call there (it asks WsBarsOff)
                barsOk = p[0] == 0xE8 && tgt == (DWORD)(ULONG_PTR)CinemaBars;
                if (!barsOk) Log("widescreen: 004EFC56 is neither the game's call nor Menus43's cinema bars (%02X -> %08lX)", p[0], tgt);
            }
            if (!barsOk) {  // put the four camera hooks back: cut-scenes keep v3.60's look
                DWORD va[4] = { 0x4EF867, 0x4EF7E7, 0x41D111, 0x4EFC65 };
                BYTE back[4][16];
                int len[4] = { 5, 5, 5, 5 };
                for (i = 0; i < 4; ++i) memcpy(back[i], kCam[i].stock, 5);
                if (!WsPokeAll(va, back, (const BYTE(*)[16])back, len, 4, "cut-scene camera (rollback)"))
                    LogAnomaly("widescreen", "the cut-scene camera hooks could not all be put back after the bars failed");
                g_wsCutOk = 0;
                Log("widescreen: the cinema bars could not be taken over: cut-scenes keep v3.60's look (wide, bars); Cutscenes is grey");
            }
        }
        if (g_wsCutOk)
            Log("widescreen: cut-scenes: %s ([Window] CutsceneView=%s): at a shape wider than 4:3 a story cut-scene shows the "
                "picture vanilla shows between its black bars (the 4:3 width, the bars' rows cropped), as large as the screen "
                "allows (sides when wider: %s, [Window] CutsceneSides=%s), without the bars; a scene without bars: %s; play keeps "  // v3.62 WS362: the sides' look
                "its own width and FOV, films and Room 302's views are not changed (004EF867 / 004EF7E7 / 0041D111 / 004EFC65 hooked%s)",
                kWsCutName[g_wsCut], kWsCutIni[g_wsCut], g_wsSides == WS_SIDES_AMBIENT ? "ambient (the picture's edge, mirrored, "
                "blurred, darkened)" : "black", kWsSidesIni[g_wsSides], g_wsNoBars == WS_NOBARS_FILL ? "the 4:3 width, cropped "
                "(CutsceneNoBars=Fill)" : "the whole 4:3 frame, sides beside it", g_wsBarsOwn ? ", cinema bars 004EFC56" : "");
        if (g_wsCutOk)  // v3.66 CS366: Full Width, the window story looks, the peep lead-ins, the memory flashes
            Log("widescreen: cut-scene framing (v3.66): %s; Room 302's window story looks: %s ([Window] CutsceneWindowBars=%s); "
                "the peep lead-ins d_050 / d_055 (scenes 32 / 37): %s ([Window] CutscenePeepLeadIn=%d); the memory flashes "
                "(scenes 16 / 17 / 18, 00507CF4): %s ([Window] CutsceneFlash=%s)",
                g_wsCut == WS_CUT_FILL ? "Full Width: the 4:3 width over the whole screen in every scene, top and bottom cut "
                "(no sides)" : g_wsCut == WS_CUT_VANILLA ? "Zoom (v3.61's No Bars)" : "Original: the whole 4:3 frame in the middle "
                "with the game's own bars, sides beside it", g_wsWinBarsOff && !WsCutKeepsBars(g_wsCut) ? "no bars at a wide "
                "shape" : "the game's bars", g_wsWinBarsOff ? "Off" : "Game", g_wsLeadIn ?  /* v3.70.1 P3: Original / Zoom (were Black Bars / No Bars) */
                "framed as story cut-scenes" : "framed as views (Hor+, bars)", g_wsLeadIn, g_wsFlashIni ?
                "drawn at the picture's own scale" : "4:3 (stock)", g_wsFlashIni ? "Zoom" : "Off");
        if (g_wsCutOk) WsShiftInstall();  // v3.63 FT363: the shift for rooms, props and shadows too (else none at all)
        if (g_wsCutOk)  // v3.63 FT363 (stage 1c)
            Log("widescreen: the view frustum outside cut-scene crops: %s ([Window] FrustumWide=%d; 0041D111)", g_wsFrustumWide ?
                "widened by 1 / zoom across and down to the drawn view (CameraBuildFrustum 0x41CC30 ignores the zoom; built with "
                "fov' = 2 atan(tan(fov / 2) / zoom), the camera's fov put back after it)" : "the game's (it ignores the zoom)",
                g_wsFrustumWide);
    }
    // 2. the window look-out (needs Menus43's squeeze and the v3.41 draw hook of 0x54CC10)
    if (!g_wsLookWant) {
        Log("widescreen: [Window] WindowViewWide=0: Room 302's window views follow WindowView43 (v3.41: 4:3 with black sides)");
        return;
    }
    if (!g_menus43Ini || !g_lookTramp) {
        Log("widescreen: Room 302's window views: %s: the wide look-out is off", !g_menus43Ini ? "Menus43=0 (the frame is stretched "
            "full width already)" : "the window view's draw hook 0054CC10 is not in");
        return;
    }
    if (g_wsPan == WS_PAN_STRETCH) {  // v3.63 WP363: the stock pan (+-1): nothing to patch; the frame drawn wider (winpanes.inc)
        g_wsLookOk = 1;
        Log("widescreen: Room 302's window views: full width and the stock pan +-1 at every shape ([Window] WindowViewPan=Stretch): "
            "stretch panes, the window frame wider so one post sits at each screen edge at the pan ends (16:10 %.0f, 16:9 %.0f, "
            "21:9 %.0f, 32:9 %.0f canvas units, stock 1024; only the glass's plain middle, texels %d .. %d, widened; the posts "
            "moved out); the flush 00564210 rewrites the frame's batches by return address (0054C897 the glass; 0054C9A3 / "
            "0054CA77 / 0054CB3D / 0054CBF3 the posts), the textures checked (tw_cars.bin:4 keys %016I64x / %016I64x); any "
            "check fails: Full's look (the post drawn on); the yaw clamps 0054BC13 / 0054BB0B are left stock",
            WP_FRAME_W + 2.0f * WpExtra(1.2f), WP_FRAME_W + 2.0f * WpExtra(4.0f / 3.0f), WP_FRAME_W + 2.0f * WpExtra(1.8f),
            WP_FRAME_W + 2.0f * WpExtra(8.0f / 3.0f), WP_SPLIT_L, WP_SPLIT_R, WP_KEY_GLASS, WP_KEY_POSTS);
        WrInstall();  // v3.63.3 WP3633: the street turns less where the wider opening would show more than 4:3
        return;
    }
    if (g_wsPan == WS_PAN_FULL) {  // v3.62 WS362: the stock pan (+-1): nothing to patch; the draw covers beyond the frame
        g_wsLookOk = 1;
        Log("widescreen: Room 302's window views: full width and the stock pan +-1 at every shape ([Window] WindowViewPan=Full); "
            "beyond the frame picture its outer post is drawn on (%.0f canvas units of it, mirrored tile by tile, down to %.0f %% "
            "light %.0f units out; black if a draw fails); the yaw clamps 0054BC13 / 0054BB0B are left stock",
            WS_LOOK_BAND, WS_LOOK_FAR * 100.0f, WS_LOOK_FADE);
        WrInstall();  // v3.63.3 WP3633 (with Full's drawn-on post the rule gives k = 1: the stock turn)
        return;
    }
    for (i = 0, bad = 0; i < 2; ++i)
        if (!SiteOk(&kYaw[i])) {
            const BYTE *p = (const BYTE *)(ULONG_PTR)kYaw[i].va;
            Log("widescreen: unexpected bytes at %08lX (%02X %02X %02X %02X ...): Room 302's window views keep v3.41's black sides",
                kYaw[i].va, p[0], p[1], p[2], p[3]);
            ++bad;
        }
    if (!bad) {
        DWORD va[2] = { 0x54BC13, 0x54BB0B };
        BYTE want[2][16], stock[2][16];
        int len[2] = { 11, 5 };
        want[0][0] = 0xDD, want[0][1] = 0xD8;      // fstp st(0): the yaw the stock fcomp popped
        WsRel(want[0] + 2, 0xE8, va[0] + 2, hkWsYawA);
        want[0][7] = 0xEB, want[0][8] = 0x1F;      // jmp short 54BC3B (0x54BC1C + 0x1F): the pitch clamp
        want[0][9] = want[0][10] = 0x90;
        WsRel(want[1], 0xE9, va[1], hkWsYawB);
        memcpy(stock[0], kYaw[0].stock, 11);
        memcpy(stock[1], kYaw[1].stock, 5);
        g_wsLookOk = g_wsYawOk = WsPokeAll(va, want, (const BYTE(*)[16])stock, len, 2, "window view pan");  // v3.62 WS362: + g_wsYawOk
    }
    if (g_wsLookOk) {
        const int w = *(volatile int *)0x5D524C;
        Log("widescreen: Room 302's window views ([Window] WindowViewPan=Frame): full width; the pan is held so the window frame always covers the screen "
            "(16:10 +-%.2f, 16:9 +-%.2f, 21:9 +-%.2f, 32:9 %.2f: black beyond the frame; stock +-1; 0054BC13 / 0054BB0B hooked)",
            WsLookYawLimit(1.2f, w > 0 ? w : 1920), WsLookYawLimit(4.0f / 3.0f, w > 0 ? w : 1920),
            WsLookYawLimit(1.7777778f, w > 0 ? w : 1920), WsLookYawLimit(2.6666667f, w > 0 ? w : 1920));
    }
}
