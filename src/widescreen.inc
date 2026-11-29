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
static const char *const kWsCutName[WS_CUT_N] = { "Wide + Bars", "Vanilla Frame" };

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
    if (o.crop != (int)g_wsCrop || kind != g_wsLastKind || (o.crop && bars != g_wsLastBars)) {
        if (o.crop && LogQuota(&g_wsQCut, 200)) {
            float y0, y1, wide;
            WsCutShows(shape, &o, &y0, &y1, &wide);
            Log("widescreen: cut-scene (stage %lX room %lX): the vanilla picture (%s) at %dx%d: zoom %.3f, shift %+.3f, black "
                "sides %d px; it shows rows %.0f .. %.0f of the 448 and %.0f %% of the 4:3 width, no bars",
                *(volatile DWORD *)0xFD5A90, *(volatile DWORD *)0xFD5A94, bars ? "bars" : g_wsNoBars == WS_NOBARS_FILL ?
                "no bars: the 4:3 width, cropped" : "no bars: the whole 4:3 frame", w, h, o.zoom, o.shift, g_wsPillarPx,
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
    if (!g_wsLookOk || !g_haveConsts || !(g_scale2d > 1.001f)) return 1.0f;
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
static void __cdecl WsMsgBox(void)
{
    if (g_wsCrop && g_wsPillarPx > 0 && g_wsCut == WS_CUT_VANILLA) WsSides(g_wsPillarPx, g_wsPillarPx);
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
    WsLookSides(w, g_scale2d, yaw, &left, &right);
    now = GetTickCount();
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
// the row's order: Vanilla Frame (WS_CUT_VANILLA) first, Wide + Bars second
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
static int WsFillRow(DWORD *t, int n)  // ApplyAspectMenu: after Renderer / Opening; the next free row
{
    Encode(g_txtWs[WSM_L], sizeof g_txtWs[0], OLW_DISPLAY_CUT_SCENE_VIEW_L);
    Encode(g_txtWs[WSM_V0], sizeof g_txtWs[0], OLW_DISPLAY_CUT_SCENE_VIEW_V_VANILLA_FRAME);
    Encode(g_txtWs[WSM_V1], sizeof g_txtWs[0], OLW_DISPLAY_CUT_SCENE_VIEW_V_WIDE_BARS);
    Encode(g_txtWs[WSM_D0], sizeof g_txtWs[0], OLW_DISPLAY_CUT_SCENE_VIEW_VD_VANILLA_FRAME);
    Encode(g_txtWs[WSM_D1], sizeof g_txtWs[0], OLW_DISPLAY_CUT_SCENE_VIEW_VD_WIDE_BARS);
    Encode(g_txtWs[WSM_NA], sizeof g_txtWs[0], OLW_NA_GAME);
    g_wsIds[0] = MSG_V61 + 112 + WSM_V0;
    g_wsIds[1] = MSG_V61 + 112 + WSM_V1;
    g_presWs = n;
    FillRow(t + 7 * n++, WsIn, WsGet, g_wsIds, WS_CUT_N, MSG_V61 + 112 + WSM_L, WsDesc);
    return n;
}
static void WsSnapshot(void) { g_wsCutSnap = g_wsCut; }                      // ResetPages
static int WsChanged(void) { return g_snapOn && g_wsCut != g_wsCutSnap; }     // PadChanged
static int WsRowChanged(int row)                                              // RowChangedDraw (Presentation origin rows); -1 = not ours
{
    if (row < 0 || row != g_presWs) return -1;
    return g_snapOn && g_wsCut != g_wsCutSnap;
}
static void WsDiscard(void)                                                   // DiscardOwn ("No")
{
    if (g_wsCut != g_wsCutSnap) WsSet(g_wsCutSnap, "Options: No at the exit");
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
    int i, bad = 0;
    WsReadIni();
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
            if (SiteOk(&kBars)) {  // Menus43 off: 0x4EFC56 is still the game's call: ours now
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
                "allows (black sides when wider), without the bars; a scene without bars: %s; play keeps its own width and FOV, "
                "films and Room 302's views are not changed (004EF867 / 004EF7E7 / 0041D111 / 004EFC65 hooked%s)",
                kWsCutName[g_wsCut], kWsCutIni[g_wsCut], g_wsNoBars == WS_NOBARS_FILL ? "the 4:3 width, cropped (CutsceneNoBars=Fill)"
                : "the whole 4:3 frame, black sides", g_wsBarsOwn ? ", cinema bars 004EFC56" : "");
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
        g_wsLookOk = WsPokeAll(va, want, (const BYTE(*)[16])stock, len, 2, "window view pan");
    }
    if (g_wsLookOk) {
        const int w = *(volatile int *)0x5D524C;
        Log("widescreen: Room 302's window views: full width; the pan is held so the window frame always covers the screen "
            "(16:10 +-%.2f, 16:9 +-%.2f, 21:9 +-%.2f, 32:9 %.2f: black beyond the frame; stock +-1; 0054BC13 / 0054BB0B hooked)",
            WsLookYawLimit(1.2f, w > 0 ? w : 1920), WsLookYawLimit(4.0f / 3.0f, w > 0 ? w : 1920),
            WsLookYawLimit(1.7777778f, w > 0 ? w : 1920), WsLookYawLimit(2.6666667f, w > 0 ? w : 1920));
    }
}
