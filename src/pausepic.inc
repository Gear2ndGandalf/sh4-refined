// ================================================================ v3.62 DS362: the pause picture keeps its shape (issue 2)
// The why and the rules: pausepic_sim.h. Included after screenfx.inc (FxSave / FxBase / FxSampler / FxRect / FxRestore,
// FxOnBackBuffer). No exe site of its own: it rides on screenfx.inc's two hooks, which are Refined's since v3.22:
//   0x55AE31 / 0x55AE44 (hkFxCopyDraw, after the game's `call 55A8C0` drew the frozen picture): PicCopyFix draws the
//     picture again over it in its own shape when the back buffer's shape differs from the capture's;
//   0x55AC29 (FxAfterPost, every frame end): PicFrameEnd notes the shape of a capture taken in this frame (state 1 there:
//     0x55AC0C ran) and logs the pause picture's chain (sizes, the camera's aspect / zoom) once per new combination.
// Hidden [Window] PauseShapeFix=1 (0 = the game's own stretch).
// Special filters: the frozen picture already carries the filter of its capture frame (Thermal's heat bodies, Spirit
// Vision's ghosts and edges, the Night Visions: screenfx.inc G3); this draw only shows that same picture without the
// stretch, before screenfx.inc's FxBackdropFrame (a filter changed during the pause: its clean picture, filled the same
// way) and before the pause menu, prints, bars and text. So every filter looks as it did, at the right shape.
#include "pausepic_sim.h"

static int g_ppicOn = 1;                 // [Window] PauseShapeFix
static int g_ppicHooks;                  // screenfx.inc's frame-start draws in place (0 = PicCopyFix never runs)
static int g_ppicW, g_ppicH;               // the shape of the last capture (0 = none yet: the game's own draw)
static LONG g_ppicDrawFrame = -2;        // the frame (g_fxFrame) whose start drew the frozen picture
static int g_ppicFixW, g_ppicFixH, g_ppicFixPw, g_ppicFixPh;  // the last pair logged by PicCopyFix
static LONG g_ppicFixes, g_ppicFails;
static LONG g_ppicFillFrame = -2;       // v3.62 MERGE: the frame (g_fxFrame) whose start drew the refit picture
static volatile LONG g_ppicQ, g_ppicQCap, g_ppicQA;

// screenfx.inc ScreenFxInstall, after its frame-start sites (n of 2 in place)
static void PicInstall(int n)
{
    g_ppicOn = GetPrivateProfileIntA("Window", "PauseShapeFix", 1, g_iniPath) != 0;
    g_ppicHooks = n == 2;
    Log("pause picture: %s ([Window] PauseShapeFix=%d%s): after a size change in a pause the frozen picture is shown in the "
        "shape it was taken in, filling the screen (cropped, centred), not stretched", g_ppicOn && g_ppicHooks ? "shape kept" : "OFF",
        g_ppicOn, g_ppicHooks ? "" : "; the frame-start draws 0055AE31 / 0055AE44 are not Refined's");
}

// the picture drawn again over the whole back buffer in its shape (pw x ph), cropped to fill; 1 = drawn
static int PicFill(void *dev, void *tex, int pw, int ph)
{
    FxSaved sv;
    const float w = (float)*(volatile int *)0x5D524C, h = (float)*(volatile int *)0x5D5250;
    float u0, v0, u1, v1;
    if (w <= 0.0f || h <= 0.0f || !FxSave(dev, &sv, 0)) return 0;
    PpicFillUV(w, h, (float)pw, (float)ph, &u0, &v0, &u1, &v1);
    FxBase(dev);  // (no alpha blending, no Z: as 0x55A8C0's own states)
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);  // XYZRHW | DIFFUSE | TEX1
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 27 /*ALPHABLENDENABLE*/, 0);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 2 /*TEXTURE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 2 /*TEXTURE*/);
    FxSampler(dev, tex, 0, 0);  // clamp, linear (the game's own draw filters linearly too)
    FxRect(dev, 0xFFFFFFFFu, 0, 0, w, h, u0, v0, u1, v1);
    FxRestore(dev, &sv);
    return 1;
}

// hkFxCopyDraw (game thread, frame start, the game's frozen picture just drawn over the whole back buffer)
static void __cdecl PicCopyFix(void)
{
    const int w = *(volatile int *)0x5D524C, h = *(volatile int *)0x5D5250;
    void *dev = DEV, *tex;
    g_ppicDrawFrame = g_fxFrame;
    if (PpicDecide(g_ppicOn && g_ppicHooks, g_ppicW, g_ppicH, w, h) != PPIC_FILL) return;
    tex = *(void *volatile *)0x6E8DF4;  // fixed target 1, the frozen picture (gRenderFixedTargets[1], 4096 x 4096)
    if (!dev || !tex) return;
    __try {
        if (!FxOnBackBuffer(dev) || !PicFill(dev, tex, g_ppicW, g_ppicH)) {
            if (InterlockedIncrement(&g_ppicFails) == 1)
                LogAnomaly("pause picture", "the %dx%d picture could not be drawn again at %dx%d: the game's stretch stays", g_ppicW, g_ppicH, w, h);
            return;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (InterlockedIncrement(&g_ppicFails) == 1)
            LogAnomaly("pause picture", "drawing the %dx%d picture again at %dx%d faulted: the game's stretch stays", g_ppicW, g_ppicH, w, h);
        return;
    }
    ++g_ppicFixes;
    g_ppicFillFrame = g_fxFrame;  // v3.62 MERGE: widescreen.inc draws no cut-scene sides over it this frame
    if ((g_ppicFixW != w || g_ppicFixH != h || g_ppicFixPw != g_ppicW || g_ppicFixPh != g_ppicH) && LogQuota(&g_ppicQ, 40)) {
        g_ppicFixW = w, g_ppicFixH = h, g_ppicFixPw = g_ppicW, g_ppicFixPh = g_ppicH;
        Log("pause picture: taken at %dx%d, shown at %dx%d: drawn in its own shape, filling the screen (the game would stretch it "
            "%.2fx sideways)", g_ppicW, g_ppicH, w, h, ((double)w / h) / ((double)g_ppicW / g_ppicH));
    }
}

// v3.62 MERGE: 1 = this frame's start drew the frozen picture again in its own shape, filling the screen (WsMsgBox asks)
static int PicFilledNow(void) { return g_ppicFillFrame == g_fxFrame; }
// the D3D8 texture's level 0 size (0 when it cannot be read)
static void PicTexSize(void *tex, UINT *w, UINT *h)
{
    FxSurfDesc8 d;
    *w = *h = 0;
    if (tex && SUCCEEDED(((HRESULT(STDMETHODCALLTYPE *)(void *, UINT, FxSurfDesc8 *))VT(tex, 14))(tex, 0, &d)))  // GetLevelDesc
        *w = d.w, *h = d.h;
}

// FxAfterPost (game thread, every frame end, after 0x55AC0C): a capture in this frame takes the back buffer's shape
static void PicFrameEnd(void)
{
    static int s_w, s_h, s_bw, s_bh, s_cw, s_ch, s_drew, s_said;
    const int w = *(volatile int *)0x5D524C, h = *(volatile int *)0x5D5250;
    const int drew = g_ppicDrawFrame == g_fxFrame;  // this frame started with the frozen picture (a capture inside a pause)
    void *dev = DEV, *bb = NULL;
    UINT bw = 0, bh = 0, cw = 0, ch = 0;
    if (*(volatile int *)0x12E3E2C != 1) return;  // not a capture frame (RenderFrameEnd took one only in state 1)
    PpicOnCapture(w, h, &g_ppicW, &g_ppicH);
    __try {  // the chain, for the log (LOGCHECK_v361 2.2: the cause was not visible in v3.61's log)
        FxSurfDesc8 d;
        if (dev && SUCCEEDED(((GetBB_t)VT(dev, VT_GETBACKBUFFER))(dev, 0, 0, &bb)) && bb) {
            if (SUCCEEDED(((FxGetDesc_t)VT(bb, 8))(bb, &d))) bw = d.w, bh = d.h;
            ((Release_t)VT(bb, VT_RELEASE))(bb);
        }
        PicTexSize(*(void *volatile *)0x13DC3A0, &cw, &ch);  // the game's screen copy (RenderScreenTargetsCreate, every reset)
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    if (s_said && w == s_w && h == s_h && (int)bw == s_bw && (int)bh == s_bh && (int)cw == s_cw && (int)ch == s_ch && drew == s_drew) return;
    s_said = 1, s_w = w, s_h = h, s_bw = (int)bw, s_bh = (int)bh, s_cw = (int)cw, s_ch = (int)ch, s_drew = drew;
    if (!LogQuota(&g_ppicQCap, 60)) return;
    {
        const BYTE *const cam = *(const BYTE *const volatile *)0x12E4160;  // gDrawCamera.cur: +0x44 zoom, +0x48 aspect
        float zoom = 0.0f, aspect = 0.0f;
        __try {
            if (cam) zoom = *(const float *)(cam + 0x44), aspect = *(const float *)(cam + 0x48);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        LogV("pause picture: taken at %dx%d (back buffer %ux%u, the game's screen copy %ux%u; the draw camera's aspect %.4f, zoom %.4f, "
             "the shape's %.4f / %.4f); %s", w, h, bw, bh, cw, ch, aspect, zoom, 0.78125f * GameShape(), GameShape(),
             drew ? "inside a pause (the frame began with the frozen picture)" : "of the world");
        if ((bw && (bw != (UINT)w || bh != (UINT)h)) || (cw && (cw != (UINT)w || ch != (UINT)h)))
            if (LogQuota(&g_ppicQA, 5))
                LogAnomaly("pause picture", "a capture at %dx%d read a %ux%u back buffer / a %ux%u screen copy: the picture's sizes differ",
                           w, h, bw, bh, cw, ch);
    }
}
