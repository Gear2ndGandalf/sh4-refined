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
#include "ws_sim.h"

static int g_wsCut = WS_CUT_VANILLA;  // [Window] CutsceneView (the row)
static int g_wsCutSnap = WS_CUT_VANILLA;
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
static const char *const kWsCutName[WS_CUT_N] = { "Black Bars", "No Bars" };  // v3.62 WS362: the screen words (were Wide + Bars / Vanilla Frame)
// v3.62 WS362: the sides' look and the window's pan
static int g_wsSides = WS_SIDES_AMBIENT;   // [Window] CutsceneSides (the row Display > Cut-scene Sides)
static int g_wsSidesSnap = WS_SIDES_AMBIENT;
static int g_wsSidesUnsaved;
static int g_wsPan = WS_PAN_FULL;          // hidden [Window] WindowViewPan
static int g_wsYawOk;                      // the yaw clamps 0x54BC13 / 0x54BB0B are in (WindowViewPan=Frame only)
static unsigned g_wsAmbN, g_wsAmbBlackN;   // frames of this crop: ambient sides drawn / black instead
static double g_wsAmbMs, g_wsAmbMsMax;     // their time (ms): the sum and the largest of this crop
static const char *g_wsAmbWhyLast;         // the last reason for black (logged when it changes)
static volatile LONG g_wsQAmb, g_wsQLookEnd;
static int g_wsAmbDead, g_wsLookDead;      // a fault in widescreen_draw.inc: off for this session (black instead)
static const char *const kWsSidesName[WS_SIDES_N] = { "Ambient", "Black" };
static int WsAmbDraw(int left, int right, const char **why);                        // widescreen_draw.inc
static int WsLookExtendDraw(float S, float yaw, int *covL, int *covR, const char **why);  // widescreen_draw.inc

static int WsLookWanted(void) { return g_wsLookWant; }  // ApplyWindowView43: the draw hook is wanted for this too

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
// zoom and shift for this camera frame; cut = 1 in the phase-1 step (CameraCutsceneFrame)
static void WsCameraFrame(int cut)
{
    BYTE *const cam = *(BYTE *const *)0x12E4160;  // gDrawCamera.cur (decomp src/model/model_55bd10.c)
    const int w = *(volatile int *)0x5D524C, h = *(volatile int *)0x5D5250;
    const float shape = WsShape(w, h);
    int kind = -1, bars = 0, top = 0, bot = 0;
    float f = 1.0f, c = 0.0f;
    WsCut o;
    if (cut) kind = CrViewKind(*(volatile DWORD *)0xFD5A90, FovViewNow(), *(volatile int *)0xFD5BE8 != 0);
    if (kind == CR_SCENE) {
        bars = WsBarsNow(&top, &bot);
        WsVanillaPicture(bars, top, bot, g_wsNoBars, &f, &c);
    }
    WsCutFrame(shape, g_wsCut, kind == CR_SCENE, f, c, &o);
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
    if (o.crop != (int)g_wsCrop || kind != g_wsLastKind || (o.crop && bars != g_wsLastBars)) {
        if (o.crop && LogQuota(&g_wsQCut, 200)) {
            float y0, y1, wide;
            WsCutShows(shape, &o, &y0, &y1, &wide);
            Log("widescreen: cut-scene (stage %lX room %lX): the vanilla picture (%s) at %dx%d: zoom %.3f, shift %+.3f, %s "  // v3.62 WS362: + the sides' look
                "sides %d px; it shows rows %.0f .. %.0f of the 448 and %.0f %% of the 4:3 width, no bars",
                *(volatile DWORD *)0xFD5A90, *(volatile DWORD *)0xFD5A94, bars ? "bars" : g_wsNoBars == WS_NOBARS_FILL ?
                "no bars: the 4:3 width, cropped" : "no bars: the whole 4:3 frame", w, h, o.zoom, o.shift,
                g_wsSides == WS_SIDES_AMBIENT ? "ambient" : "black", g_wsPillarPx,
                224.0f * (1.0f + y0), 224.0f * (1.0f + y1), wide * 100.0f);
            if (bars) LogV("widescreen: the game's bars now: top %d, bottom %d rows of 448", top, bot);
        } else if (!o.crop && (int)g_wsCrop && LogQuota(&g_wsQCut, 200)) {
            LogV("widescreen: %s: the play camera's width again (%dx%d)", kind < 0 ? "play" : kind == CR_SCENE ? "cut-scene at 4:3 / Wide + Bars"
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
    if (cam != (BYTE *)0x12E3E30 || !g_wsCam.crop || g_wsCam.frustum == 1.0f) return;
    memcpy(&g_wsAspectSaved, cam + 0x48, 4);
    memcpy(&a, cam + 0x48, 4);
    a *= g_wsCam.frustum;
    memcpy(cam + 0x48, &a, 4);
}
static void __cdecl WsFrustumPost(BYTE *cam)
{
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
static int WsBarsOff(void) { return g_wsCutOk && g_wsCut == WS_CUT_VANILLA && g_wsCrop; }  // CinemaBars (sh4windowmod.c)
static void __cdecl WsCinemaBars(void)  // 0x4EFC56 without Menus43 (with it: CinemaBars asks WsBarsOff)
{
    if (!WsBarsOff()) ((void(__cdecl *)(void))0x4F4870)();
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
    if (g_wsCrop && g_wsPillarPx > 0 && g_wsCut == WS_CUT_VANILLA && !PicFilledNow()) {  // v3.62 MERGE: not over DS362's refit pause picture (it fills the screen; the pillars are the last cut-scene frame's)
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
    if (g_wsPan == WS_PAN_FULL) {  // v3.62 WS362: the stock pan; beyond the frame picture its post drawn on (else black)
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
enum { WSM_L, WSM_V0, WSM_V1, WSM_D0, WSM_D1, WSM_NA, WSM_N };  // MSG_V61 + 112 .. (BRIEF_COMMON: w8's ids 112 .. 127)
typedef char WsTextsFit[WSM_N <= 16 ? 1 : -1];
static BYTE g_txtWs[WSM_N][80];
static DWORD g_wsIds[WS_CUT_N];
static int g_presWs = -1;           // its row on the Presentation origin page
static const BYTE *WsText(int id)
{
    const int i = id - (MSG_V61 + 112);
    return g_txtWs[i >= 0 && i < WSM_N ? i : WSM_NA];
}
// the row's order: No Bars (WS_CUT_VANILLA) first, Black Bars second
static int WsRowOf(int mode) { return mode == WS_CUT_VANILLA ? 0 : 1; }
static int WsModeOf(int row) { return row == 0 ? WS_CUT_VANILLA : WS_CUT_WIDE; }
static void WsSet(int mode, const char *from)
{
    const int was = g_wsCut;
    if (mode != WS_CUT_VANILLA && mode != WS_CUT_WIDE) return;
    g_wsCut = mode;
    g_wsUnsaved = 0;
    if (!g_iniFallback && !WritePrivateProfileStringA("Window", "CutsceneView", kWsCutIni[mode], g_iniPath)) {
        g_wsUnsaved = 1;
        Log("widescreen: Cut-scene View %s (was %s; %s) applies now but could not be saved in SH4Refined.ini (error %lu)",
            kWsCutName[mode], kWsCutName[was], from, GetLastError());
    } else if (LogQuota(&g_wsQRow, 100)) {
        Log("widescreen: Cut-scene View %s (was %s; %s)%s", kWsCutName[mode], kWsCutName[was], from,
            g_wsCutOk ? "" : " (its hooks are not in: no effect)");
    }
}
static int __cdecl WsIn(BYTE *cfg, int count)
{
    int v;
    (void)cfg;
    (void)count;
    if (!g_wsCutOk) {
        ((Fn1)0x56CC40)(0x9C44);  // the buzzer: nothing to change
        return 0;
    }
    v = StepValue(WsRowOf(g_wsCut), WS_CUT_N);
    if (v >= 0) WsSet(WsModeOf(v), "Options");
    return 0;
}
static int __cdecl WsGet(void) { return WsRowOf(g_wsCut); }
static int __cdecl WsDesc(void) { return MSG_V61 + 112 + (!g_wsCutOk ? WSM_NA : g_wsCut == WS_CUT_VANILLA ? WSM_D0 : WSM_D1); }
// ---------------------------------------------------------------- v3.62 WS362: the row Display > Cut-scene Sides
enum { WSS_L, WSS_V0, WSS_V1, WSS_D0, WSS_D1, WSS_GREY, WSS_NA, WSS_N };  // MSG_V62 + 0 .. (BRIEF_COMMON: w1's ids 0 .. 15)
typedef char WsSidesTextsFit[WSS_N <= 16 ? 1 : -1];
static BYTE g_txtWsS[WSS_N][80];
static DWORD g_wsSidesIds[WS_SIDES_N];
static int g_presWsSides = -1;      // its row on the Presentation origin page (3)
static const BYTE *WsSidesText(int id)  // MsgText: MSG_V62 + 0 .. 15
{
    const int i = id - MSG_V62;
    return g_txtWsS[i >= 0 && i < WSS_N ? i : WSS_NA];
}
// v3.62 MERGE: the row is Display > Wide Sides: it drives WS362's cut-scene sides and MN362's menu sides (menuwide.inc,
// included before this file), so it is grey (and inert) only when neither can show: the cut-scene hooks are not in and
// Menus43's sprite / flush hooks are not in (or MenuPillars=0). With Black Bars its cut-scene part rests (no sides then).
static int WsSidesGrey(void) { return !g_wsCutOk && !(g_menuPillars && g_spr40Tramp && g_flushTramp); }
static int WsRowGrey(int page, int row) { return page == 3 && row >= 0 && row == g_presWsSides && WsSidesGrey(); }  // OlGreyDrawn
static int WsValueIdGreyed(int id)  // RowValueC: the row's value ids while it is grey
{
    return g_presWsSides >= 0 && WsSidesGrey() && id >= MSG_V62 + WSS_V0 && id <= MSG_V62 + WSS_V1;
}
static void WsMenuSidesSet(int v, const char *from);  // v3.62 MERGE: below (Wide Sides' menu half)
static void WsSidesSet(int v, const char *from)
{
    const int was = g_wsSides;
    if (v != WS_SIDES_AMBIENT && v != WS_SIDES_BLACK) return;
    WsMenuSidesSet(v, from);  // v3.62 MERGE: the one row writes both keys (MenuSides, then CutsceneSides below)
    g_wsSides = v;
    g_wsSidesUnsaved = 0;
    if (!g_iniFallback && !WritePrivateProfileStringA("Window", "CutsceneSides", kWsSidesIni[v], g_iniPath)) {
        g_wsSidesUnsaved = 1;
        Log("widescreen: Wide Sides %s (was %s; %s) applies now but could not be saved in SH4Refined.ini (error %lu)",  // v3.62 MERGE: the row's name
            kWsSidesName[v], kWsSidesName[was], from, GetLastError());
    } else if (LogQuota(&g_wsQRow, 100)) {
        Log("widescreen: Wide Sides %s (was %s; %s)%s", kWsSidesName[v], kWsSidesName[was], from,  // v3.62 MERGE: the row's name
            g_wsAmbDead ? " (the ambient sides are off for this session: black)" : "");
    }
}
// v3.62 MERGE: Wide Sides' menu half: MN362's g_mwSides (menuwide.inc) follows at once and [Window] MenuSides is written
// too (MwReadIni still reads it on its own at the next start)
static void WsMenuSidesSet(int v, const char *from)
{
    const int mw = v == WS_SIDES_AMBIENT ? MW_SIDES_AMBIENT : MW_SIDES_BLACK;
    if (g_mwSides == mw) return;
    g_mwSides = mw;
    if (!g_iniFallback && !WritePrivateProfileStringA("Window", "MenuSides", kMwSidesIni[mw], g_iniPath))
        Log("menus wide: Wide Sides %s (%s) applies now to the menus but [Window] MenuSides could not be saved (error %lu)",
            kMwSidesIni[mw], from, GetLastError());
}
static int __cdecl WsSidesIn(BYTE *cfg, int count)
{
    int v;
    (void)cfg;
    (void)count;
    if (WsSidesGrey()) {
        ((Fn1)0x56CC40)(0x9C44);  // the buzzer: neither the cut-scene nor the menu hooks are in (v3.62 MERGE)
        return 0;
    }
    v = StepValue(g_wsSides, WS_SIDES_N);  // the row's order is the enum's (Ambient, Black)
    if (v >= 0) WsSidesSet(v, "Options");
    return 0;
}
static int __cdecl WsSidesGet(void) { return g_wsSides; }
static int __cdecl WsSidesDesc(void)
{
    return MSG_V62 + (WsSidesGrey() ? WSS_GREY : g_wsSides == WS_SIDES_AMBIENT ? WSS_D0 : WSS_D1);  // v3.62 MERGE: grey only when neither part can show
}
static int WsSidesFillRow(DWORD *t, int n)
{
    Encode(g_txtWsS[WSS_L], sizeof g_txtWsS[0], OLW_DISPLAY_WIDE_SIDES_L);  // v3.62 MERGE: Wide Sides (was Cut-scene Sides)
    Encode(g_txtWsS[WSS_V0], sizeof g_txtWsS[0], OLW_DISPLAY_WIDE_SIDES_V_AMBIENT);
    Encode(g_txtWsS[WSS_V1], sizeof g_txtWsS[0], OLW_DISPLAY_WIDE_SIDES_V_BLACK);
    Encode(g_txtWsS[WSS_D0], sizeof g_txtWsS[0], OLW_DISPLAY_WIDE_SIDES_VD_AMBIENT);
    Encode(g_txtWsS[WSS_D1], sizeof g_txtWsS[0], OLW_DISPLAY_WIDE_SIDES_VD_BLACK);
    Encode(g_txtWsS[WSS_GREY], sizeof g_txtWsS[0], OLW_DISPLAY_WIDE_SIDES_GREY);
    Encode(g_txtWsS[WSS_NA], sizeof g_txtWsS[0], OLW_NA_GAME);
    g_wsSidesIds[WS_SIDES_AMBIENT] = MSG_V62 + WSS_V0;
    g_wsSidesIds[WS_SIDES_BLACK] = MSG_V62 + WSS_V1;
    g_presWsSides = n;
    FillRow(t + 7 * n++, WsSidesIn, WsSidesGet, g_wsSidesIds, WS_SIDES_N, MSG_V62 + WSS_L, WsSidesDesc);
    return n;
}

static int WsFillRow(DWORD *t, int n)  // ApplyAspectMenu: after Renderer / Opening; the next free rows (v3.62 WS362: two)
{
    Encode(g_txtWs[WSM_L], sizeof g_txtWs[0], OLW_DISPLAY_CUT_SCENE_VIEW_L);
    Encode(g_txtWs[WSM_V0], sizeof g_txtWs[0], OLW_DISPLAY_CUT_SCENE_VIEW_V_NO_BARS);  // v3.62 WS362: No Bars (was Vanilla Frame)
    Encode(g_txtWs[WSM_V1], sizeof g_txtWs[0], OLW_DISPLAY_CUT_SCENE_VIEW_V_BLACK_BARS);  // v3.62 WS362: Black Bars (was Wide + Bars)
    Encode(g_txtWs[WSM_D0], sizeof g_txtWs[0], OLW_DISPLAY_CUT_SCENE_VIEW_VD_NO_BARS);  // v3.62 WS362
    Encode(g_txtWs[WSM_D1], sizeof g_txtWs[0], OLW_DISPLAY_CUT_SCENE_VIEW_VD_BLACK_BARS);  // v3.62 WS362
    Encode(g_txtWs[WSM_NA], sizeof g_txtWs[0], OLW_NA_GAME);
    g_wsIds[0] = MSG_V61 + 112 + WSM_V0;
    g_wsIds[1] = MSG_V61 + 112 + WSM_V1;
    g_presWs = n;
    FillRow(t + 7 * n++, WsIn, WsGet, g_wsIds, WS_CUT_N, MSG_V61 + 112 + WSM_L, WsDesc);
    return WsSidesFillRow(t, n);  // v3.62 WS362: Cut-scene Sides, the next row
}
static void WsSnapshot(void) { g_wsCutSnap = g_wsCut, g_wsSidesSnap = g_wsSides; }  // ResetPages (v3.62 WS362: + the sides)
static int WsChanged(void) { return g_snapOn && (g_wsCut != g_wsCutSnap || g_wsSides != g_wsSidesSnap); }  // PadChanged
static int WsRowChanged(int row)                                              // RowChangedDraw (Presentation origin rows); -1 = not ours
{
    if (row >= 0 && row == g_presWsSides) return g_snapOn && g_wsSides != g_wsSidesSnap;  // v3.62 WS362
    if (row < 0 || row != g_presWs) return -1;
    return g_snapOn && g_wsCut != g_wsCutSnap;
}
static void WsDiscard(void)                                                   // DiscardOwn ("No")
{
    if (g_wsCut != g_wsCutSnap) WsSet(g_wsCutSnap, "Options: No at the exit");
    if (g_wsSides != g_wsSidesSnap) WsSidesSet(g_wsSidesSnap, "Options: No at the exit");  // v3.62 WS362
}

// ---------------------------------------------------------------- install (ApplyAspectMenu, after Menus43)
static void WsReadIni(void)
{
    char buf[48];
    int known;
    GetPrivateProfileStringA("Window", "CutsceneView", "", buf, sizeof buf, g_iniPath);
    g_wsCut = WsCutParse(buf, &known);
    if (!known) Log("widescreen: [Window] CutsceneView=%s is not Vanilla or Wide: Vanilla", buf);
    g_wsCutSnap = g_wsCut;
    GetPrivateProfileStringA("Window", "CutsceneNoBars", "", buf, sizeof buf, g_iniPath);
    g_wsNoBars = WsNoBarsParse(buf, &known);
    if (!known) Log("widescreen: [Window] CutsceneNoBars=%s is not Pillars or Fill: Pillars", buf);
    g_wsLookWant = GetPrivateProfileIntA("Window", "WindowViewWide", 1, g_iniPath) != 0;
    GetPrivateProfileStringA("Window", "CutsceneSides", "", buf, sizeof buf, g_iniPath);  // v3.62 WS362
    g_wsSides = WsSidesParse(buf, &known);
    if (!known) Log("widescreen: [Window] CutsceneSides=%s is not Ambient or Black: Ambient", buf);
    g_wsSidesSnap = g_wsSides;
    GetPrivateProfileStringA("Window", "WindowViewPan", "", buf, sizeof buf, g_iniPath);  // v3.62 WS362 (hidden)
    g_wsPan = WsPanParse(buf, &known);
    if (!known) Log("widescreen: [Window] WindowViewPan=%s is not Full or Frame: Full", buf);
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
                Log("widescreen: the cinema bars could not be taken over: cut-scenes keep v3.60's look (wide, bars); Cut-scene View is grey");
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
    if (g_wsPan == WS_PAN_FULL) {  // v3.62 WS362: the stock pan (+-1): nothing to patch; the draw covers beyond the frame
        g_wsLookOk = 1;
        Log("widescreen: Room 302's window views: full width and the stock pan +-1 at every shape ([Window] WindowViewPan=Full); "
            "beyond the frame picture its outer post is drawn on (%.0f canvas units of it, mirrored tile by tile, down to %.0f %% "
            "light %.0f units out; black if a draw fails); the yaw clamps 0054BC13 / 0054BB0B are left stock",
            WS_LOOK_BAND, WS_LOOK_FAR * 100.0f, WS_LOOK_FADE);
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
