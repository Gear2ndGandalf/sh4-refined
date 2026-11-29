// ================================================================ v3.62 WS362: the drawing of widescreen.inc
// Spec: staging/v362_feedback/USER_FEEDBACK_v361.md QA 7 (ultrawide cut-scenes: "a black square box"), QA 8 (the window
// look-out pans less the wider the screen); plan: staging/v362_feedback/w1_wide/PLAN.md. The rules are ws_sim.h (4, 5);
// this file only draws them. Included by sh4windowmod.c after screenfx.inc / preview.inc (it uses screenfx.inc's device
// helpers FxSave / FxBase / FxRestore / FxOnBackBuffer and items_draw.inc's SpVtx); widescreen.inc calls it through the
// two prototypes there (WsAmbDraw, WsLookExtendDraw).
//
// Both draw with the game's own frame copy: RenderCopyBackBufferToTexture 0x4036E0 (the back buffer 0x6E7DA0 into the
// texture [0x13DC3A0], re-created by the game at every Reset; screenfx.inc's filters call it every frame) made right
// before each pass, so no texture or render target of ours exists (nothing to release at a device reset). Every user of
// that texture copies it again right before its own use (sh4-display.md), so a copy made here changes nothing for them.
// Every draw is XYZRHW (FVF 0x144: SpVtx) over the whole target, no depth, no fog, no shader, between FxSave and
// FxRestore (every state put back). A failed query, copy or draw: nothing more is drawn this frame and the caller draws
// black (as v3.61); a fault: the ambient sides (or the window's drawn-on frame) are off for the session (logged).
// Special filters: both read the frame as it is at their point (0x4EFC65 after the scene pass's filter 0x4EFBFD; the
// window frame's own draw), so the sides carry the filter's look (Thermal / Spirit / Night Vision / Night Mono).

#define WS_AMB_VMAX (WS_AMB_QMAX * 6)                       // a pass's triangle list
#define WS_AMB_GVMAX (2 * WS_AMB_GX * WS_AMB_GY * 6)       // the shade grids of both sides
#define WS_LOOK_VMAX (WS_LOOK_TMAX * 6)
static SpVtx g_wsV[WS_AMB_VMAX > WS_AMB_GVMAX ? (WS_AMB_VMAX > WS_LOOK_VMAX ? WS_AMB_VMAX : WS_LOOK_VMAX)
                   : (WS_AMB_GVMAX > WS_LOOK_VMAX ? WS_AMB_GVMAX : WS_LOOK_VMAX)];  // the game thread only
// (g_wsAmbDead, g_wsLookDead: widescreen.inc, which reports them)
static volatile LONG g_wsQAmbFail, g_wsQLookFail;

// one vertex: screen pixel edges -> D3D8 pixel centres (-0.5), texel coordinates -> UV
static void WsVert(SpVtx *v, float x, float y, DWORD c, float sx, float sy, float tw, float th)
{
    v->x = x - 0.5f, v->y = y - 0.5f, v->z = 0.0f, v->rhw = 1.0f, v->c = c;
    v->u = tw > 0.0f ? sx / tw : 0.0f, v->v = th > 0.0f ? sy / th : 0.0f;
}
// a quad as two triangles (0 1 2, 1 3 2): corners top-left, top-right, bottom-left, bottom-right
static int WsQuadVerts(SpVtx *v, const float x[4], const float y[4], const DWORD c[4], const float sx[4], const float sy[4],
                       float tw, float th)
{
    static const int kIdx[6] = { 0, 1, 2, 1, 3, 2 };
    int i;
    for (i = 0; i < 6; ++i) WsVert(&v[i], x[kIdx[i]], y[kIdx[i]], c[kIdx[i]], sx[kIdx[i]], sy[kIdx[i]], tw, th);
    return 6;
}
// The game's frame copy of this moment, checked: the texture and its level-0 size (never smaller than the screen)
static void *WsFrameCopy(void *dev, int w, int h, float *tw, float *th, const char **why)
{
    float fw = 0.0f, fh = 0.0f;
    void *tex, *surf = NULL;
    FxSurfDesc8 d;
    *tw = *th = 0.0f;
    if (!*(void *volatile *)0x13DC3A0) return *why = "no frame-copy texture", (void *)0;
    tex = ((void *(__cdecl *)(float *, float *))0x4036E0)(&fw, &fh);  // RenderCopyBackBufferToTexture (the frame so far)
    if (!tex) return *why = "the frame copy returned no texture", (void *)0;
    if (FAILED(((FxGetLevel_t)VT(tex, 15))(tex, 0, &surf)) || !surf) return *why = "GetSurfaceLevel failed", (void *)0;
    if (FAILED(((FxGetDesc_t)VT(surf, 8))(surf, &d))) {
        ((Release_t)VT(surf, VT_RELEASE))(surf);
        return *why = "GetDesc failed", (void *)0;
    }
    ((Release_t)VT(surf, VT_RELEASE))(surf);
    if ((int)d.w < w || (int)d.h < h) return *why = "the frame copy is smaller than the screen", (void *)0;
    *tw = (float)d.w, *th = (float)d.h;
    return tex;
}
// the states of a textured pass: no shader, FVF XYZRHW | DIFFUSE | TEX1, colour = texel x diffuse, alpha = diffuse's
static void WsTexStates(void *dev, int blend)
{
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 27 /*ALPHABLENDENABLE*/, blend ? 1 : 0);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 19 /*SRCBLEND*/, 5 /*SRCALPHA*/);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 20 /*DESTBLEND*/, 6 /*INVSRCALPHA*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 4 /*MODULATE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 2 /*TEXTURE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 3 /*COLORARG2*/, 0 /*DIFFUSE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 0 /*DIFFUSE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 13 /*ADDRESSU*/, 3 /*CLAMP*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 14 /*ADDRESSV*/, 3);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 16 /*MAGFILTER*/, 2 /*LINEAR*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 17 /*MINFILTER*/, 2);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 1 /*COLOROP*/, 1 /*DISABLE*/);
}
static DWORD WsGrey(float k, float a)  // a diffuse colour: grey k, alpha a (both 0 .. 1, rounded)
{
    const DWORD g = (DWORD)(FxSat(k) * 255.0f + 0.5f), al = (DWORD)(FxSat(a) * 255.0f + 0.5f);
    return al << 24 | g << 16 | g << 8 | g;
}

// ---------------------------------------------------------------- the ambient sides (0x4EFC65: WsMsgBox)
static const char *WsAmbPasses(void *dev, int w, int h, int left, int right)
{
    static WsQuad q[WS_AMB_QMAX];
    const char *why = NULL;
    float tw, th;
    int p, i, n, nv;
    WsTexStates(dev, 1);
    for (p = 0; p < WS_AMB_PASSES; ++p) {
        void *tex;
        n = WsAmbPass(w, h, left, right, p, q, WS_AMB_QMAX);
        if (n <= 0) return "no plan (a size too small)";
        tex = WsFrameCopy(dev, w, h, &tw, &th, &why);  // the frame as it is now (the pass before included)
        if (!tex) return why;
        ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, tex);
        for (i = 0, nv = 0; i < n; ++i) {
            const WsQuad *e = &q[i];
            const DWORD c = WsGrey(1.0f, e->a);
            const float x[4] = { e->dx0, e->dx1, e->dx0, e->dx1 }, y[4] = { e->dy0, e->dy0, e->dy1, e->dy1 };
            const DWORD cc[4] = { c, c, c, c };
            const float sx[4] = { e->sx0, e->sx1, e->sx0, e->sx1 }, sy[4] = { e->sy0, e->sy0, e->sy1, e->sy1 };
            nv += WsQuadVerts(g_wsV + nv, x, y, cc, sx, sy, tw, th);
        }
        if (FAILED(((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, (UINT)(nv / 3), g_wsV, sizeof(SpVtx))))
            return "a draw failed";
        ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, NULL);
    }
    // pass 3: the shade, the side multiplied by WsAmbShade (no texture: DEST x diffuse)
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 27 /*ALPHABLENDENABLE*/, 1);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 19 /*SRCBLEND*/, 1 /*ZERO*/);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 20 /*DESTBLEND*/, 3 /*SRCCOLOR*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 0 /*DIFFUSE*/);
    nv = 0;
    for (p = 0; p < 2; ++p) {
        const int P = p ? right : left;
        const float x0 = p ? (float)(w - right) : 0.0f;
        int gx, gy;
        if (P <= 0) continue;
        for (gx = 0; gx < WS_AMB_GX; ++gx)
            for (gy = 0; gy < WS_AMB_GY; ++gy) {
                const float t0 = WsAmbGridT(gx), t1 = WsAmbGridT(gx + 1);
                const float y0 = (float)h * (float)gy / WS_AMB_GY, y1 = (float)h * (float)(gy + 1) / WS_AMB_GY;
                const float yn0 = -1.0f + 2.0f * (float)gy / WS_AMB_GY, yn1 = -1.0f + 2.0f * (float)(gy + 1) / WS_AMB_GY;
                // t runs from the join outward: left side x = left - t P, right side x = (w - right) + t P
                const float xa = p ? x0 + t0 * (float)P : (float)left - t0 * (float)P;
                const float xb = p ? x0 + t1 * (float)P : (float)left - t1 * (float)P;
                const float xl = xa < xb ? xa : xb, xr = xa < xb ? xb : xa;
                const float tl = xa < xb ? t0 : t1, tr = xa < xb ? t1 : t0;
                const float x[4] = { xl, xr, xl, xr }, y[4] = { y0, y0, y1, y1 }, zero[4] = { 0, 0, 0, 0 };
                const DWORD c[4] = { WsGrey(WsAmbShade(tl, yn0), 1.0f), WsGrey(WsAmbShade(tr, yn0), 1.0f),
                                     WsGrey(WsAmbShade(tl, yn1), 1.0f), WsGrey(WsAmbShade(tr, yn1), 1.0f) };
                if (nv + 6 > (int)(sizeof g_wsV / sizeof g_wsV[0])) return "the shade grid is too large";
                nv += WsQuadVerts(g_wsV + nv, x, y, c, zero, zero, 1.0f, 1.0f);
            }
    }
    if (nv && FAILED(((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, (UINT)(nv / 3), g_wsV, sizeof(SpVtx))))
        return "the shade draw failed";
    return NULL;
}
// 1 = the sides are drawn (ambient); 0 = the caller draws black. *why = the reason of a 0 (NULL: off / not needed).
static int WsAmbDraw(int left, int right, const char **why)
{
    void *dev = DEV;
    const int w = *(volatile int *)0x5D524C, h = *(volatile int *)0x5D5250;
    FxSaved sv;
    const char *bad = NULL;
    int ok = 0;
    *why = NULL;
    if (g_wsAmbDead) return *why = "off for this session (a fault)", 0;
    if (!dev || (left <= 0 && right <= 0)) return 0;
    if (DrawingOffscreen() || !FxOnBackBuffer(dev)) return *why = "not drawing to the back buffer", 0;
    if (!FxSave(dev, &sv, 0)) return *why = "a device state query failed", 0;
    __try {
        FxBase(dev);
        bad = WsAmbPasses(dev, w, h, left, right);
        ok = !bad;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_wsAmbDead = 1;
        bad = "a fault";
        LogAnomaly("widescreen", "the ambient cut-scene sides faulted: black sides for the rest of the session");
    }
    FxRestore(dev, &sv);
    if (!ok) *why = bad;
    return ok;
}

// ---------------------------------------------------------------- the window look-out's frame drawn on (LookOutDraw)
// 1 = the screen beyond the frame picture is covered by its post drawn on (or nothing was needed: *covL / *covR 0);
// 0 = the caller draws black beyond it (*why says why).
static int WsLookExtendDraw(float S, float yaw, int *covL, int *covR, const char **why)
{
    static WsTile t[WS_LOOK_TMAX];
    void *dev = DEV, *tex;
    const int w = *(volatile int *)0x5D524C, h = *(volatile int *)0x5D5250;
    FxSaved sv;
    float tw, th;
    const char *bad = NULL;
    int n, i, nv = 0, ok = 0;
    *why = NULL;
    n = WsLookExtend(w, S, yaw, t, WS_LOOK_TMAX, covL, covR);
    if (n <= 0) {
        float a, b;
        WsLookPicture(w, S, yaw, &a, &b);
        if (a > 0.0f || b < (float)w) return *why = "no plan (the frame picture is too narrow)", 0;  // (never at the 5 shapes)
        return 1;  // the picture covers the screen
    }
    if (g_wsLookDead) return *why = "off for this session (a fault)", 0;
    if (!dev || DrawingOffscreen() || !FxOnBackBuffer(dev)) return *why = "not drawing to the back buffer", 0;
    if (!FxSave(dev, &sv, 0)) return *why = "a device state query failed", 0;
    __try {
        FxBase(dev);
        WsTexStates(dev, 0);
        tex = WsFrameCopy(dev, w, h, &tw, &th, &bad);
        if (tex) {
            ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, tex);
            for (i = 0; i < n; ++i) {
                const WsTile *e = &t[i];
                const float x[4] = { e->dx0, e->dx1, e->dx0, e->dx1 }, y[4] = { 0.0f, 0.0f, (float)h, (float)h };
                const DWORD c[4] = { WsGrey(e->k0, 1.0f), WsGrey(e->k1, 1.0f), WsGrey(e->k0, 1.0f), WsGrey(e->k1, 1.0f) };
                const float sx[4] = { e->sx0, e->sx1, e->sx0, e->sx1 }, sy[4] = { 0.0f, 0.0f, (float)h, (float)h };  // rows 1:1
                nv += WsQuadVerts(g_wsV + nv, x, y, c, sx, sy, tw, th);
            }
            if (FAILED(((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, (UINT)(nv / 3), g_wsV, sizeof(SpVtx))))
                bad = "a draw failed";
            else
                ok = 1;
            ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, NULL);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_wsLookDead = 1;
        ok = 0;
        bad = "a fault";
        LogAnomaly("widescreen", "the window view's drawn-on frame faulted: black beyond the frame for the rest of the session");
    }
    FxRestore(dev, &sv);
    if (!ok) *why = bad ? bad : "the frame copy failed";
    return ok;
}
typedef char WsLookVertsFit[WS_LOOK_TMAX * 6 <= sizeof g_wsV / sizeof g_wsV[0] ? 1 : -1];
typedef char WsAmbVertsFit[WS_AMB_QMAX * 6 <= sizeof g_wsV / sizeof g_wsV[0] ? 1 : -1];
