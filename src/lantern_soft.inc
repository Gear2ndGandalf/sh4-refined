// ================================================================ v3.95.1 SOFT: a soft edge for the lantern's shadows (Shadow Edge = Soft)
// Included by lantern_pass.inc, before its pass. The rules and why: lantern_soft_sim.h. Behind the volumes:
//   the target becomes the game's own shadow mask (0x12E7C40: the screen's size, drawn over the game's depth and stencil as the game does it; its composite
//   is done and clears it before it uses it again), black, alpha 1; the parts that lie in shadow: alpha 0; the light as ever, only into it (LsSoft);
//   the alpha blurred by four small draws at half size, into two targets the game's soft edge has already (g_shChain[SHB_L1], g_shFig: none of our own);
//   one quad adds light x ramp to the picture (LsAdd).
// (The ramp cannot be looked up in the light's own shader: GOG's wrapper drops D3DTTFF_PROJECTED, measured on dgVoodoo2 and on Windows' d3d9:
// NOTES_SOFT.md. The picture's alpha as a factor would do, but some of the game's later effects blend with it.)
// Whatever is refused: the hard edge from then on, one line in the log. Stock: nothing here runs.
#include "lantern_soft_sim.h"

static float g_lsPx = LS_PX_DEF;          // hidden [ScreenEffects] LanternSoftPx (at 720 lines)
static struct { DWORD ps; int known, bad, said, h; float px, off; } g_ls;  // bad: not on this device any more; h, px, off: the taps for this height
static volatile LONG g_lsQ;

static void LsReadIni(void)
{
    char b[16];
    GetPrivateProfileStringA("ScreenEffects", "LanternSoftPx", "", b, sizeof b, g_iniPath);
    g_lsPx = b[0] ? LsPx((float)atof(b)) : LS_PX_DEF;
}
static void LsDrop(void *dev)  // with the pass's shaders; dev NULL: their device is gone
{
    const DWORD ps = g_ls.ps;
    g_ls.ps = 0, g_ls.known = g_ls.bad = 0;
    if (dev && ps) ((SpSetDW_t)VT(dev, LPAV_DELETEPS))(dev, ps);
}
static int LsTargetBack(void *dev)  // the game's target again; refused: once more, and by LpaBack again (it must not stay ours). 0 = still refused
{
    HRESULT hr = S_OK;
    int i;
    if (g_lpaKeep.rt && g_lpaKeep.ds) {
        for (i = 0; i < 2; ++i) if (SUCCEEDED(hr = ((ShSetRT_t)VT(dev, SHV_SETRT))(dev, g_lpaKeep.rt, g_lpaKeep.ds))) break;
        if (FAILED(hr) && !g_lpaKeep.tried++) return LpaNo(hr, "SetRenderTarget", "the game's own again");
        ((Viewport_t)VT(dev, FXV_SETVP))(dev, &g_lpa.vp);  // (a new target sets its own)
    }
    if (g_lpaKeep.rt) ((Release_t)VT(g_lpaKeep.rt, VT_RELEASE))(g_lpaKeep.rt);
    if (g_lpaKeep.ds) ((Release_t)VT(g_lpaKeep.ds, VT_RELEASE))(g_lpaKeep.ds);
    g_lpaKeep.rt = g_lpaKeep.ds = NULL, g_lpaKeep.tried = 0;
    return SUCCEEDED(hr);
}
static int LsMake(void *dev, int w, int h)
{
    HRESULT hr;
    ShDevCheck(dev);
    if (!ShShaders(dev)) return LpaNo(0, "ShShaders", "the shadows' own");
    if (!g_ls.ps && FAILED(hr = ((FxCreatePs_t)VT(dev, FXV_CREATEPS))(dev, kLsAddPs, &g_ls.ps))) return g_ls.ps = 0, LpaNo(hr, "CreatePixelShader", "the light and its ramp");
    if (!ShRtMake(dev, &g_shChain[SHB_L1], ShHalf(w), ShHalf(h), 21 /*A8R8G8B8*/, kShChainName[SHB_L1]) || !ShRtMake(dev, &g_shFig, ShHalf(w), ShHalf(h), 21, "the shadow beside figures"))
        return LpaNo(0, "CreateTexture", "half the screen, %d x %d", ShHalf(w), ShHalf(h));
    if (g_ls.h != h || g_ls.px != g_lsPx) g_ls.h = h, g_ls.px = g_lsPx, g_ls.off = LsOff(g_lsPx * (float)h / 720.0f);
    return 1;
}
static int LpaLight(void *dev, const LpaPart *q, const float p[3], int mask);
static int LsInto(void *dev, const float p[3], int w, int h)  // the mask is the target, its alpha says where the shadows lie. 0 = refused
{
    void *const mask = *(void *volatile *)0x12E7C40;
    void *surf = NULL;
    FxSurfDesc8 z;
    HRESULT hr;
    int i;
    memset(&z, 0, sizeof z);
    if (!mask || FAILED(((ShTexDesc_t)VT(mask, 14))(mask, 0, &z)) || (int)z.w != w || (int)z.h != h) return LpaNo(0, "the game's shadow mask", "%p, %u x %u", mask, z.w, z.h);
    if (!LsMake(dev, w, h)) return 0;
    if (FAILED(hr = ((GetSurf_t)VT(dev, VT_GETRT))(dev, &g_lpaKeep.rt)) || !g_lpaKeep.rt) return g_lpaKeep.rt = NULL, LpaNo(hr, "GetRenderTarget", "the game's");
    if (FAILED(hr = ((GetSurf_t)VT(dev, SHV_GETDS))(dev, &g_lpaKeep.ds)) || !g_lpaKeep.ds) return g_lpaKeep.ds = NULL, LpaNo(hr, "GetDepthStencilSurface", "the game's");
    if (FAILED(hr = ((ShTexSurf_t)VT(mask, 15))(mask, 0, &surf)) || !surf) return LpaNo(hr, "GetSurfaceLevel", "the game's shadow mask");
    hr = ((ShSetRT_t)VT(dev, SHV_SETRT))(dev, surf, g_lpaKeep.ds);
    ((Release_t)VT(surf, VT_RELEASE))(surf);
    if (FAILED(hr)) return LpaNo(hr, "SetRenderTarget", "the game's shadow mask");
    if (FAILED(hr = ((Viewport_t)VT(dev, FXV_SETVP))(dev, &g_lpaKeep.vpWhole)) || FAILED(hr = ((LpaClear_t)VT(dev, LPAV_CLEAR))(dev, 0, NULL, 1 /*TARGET*/, 0xFF000000u, 0.0f, 0))) return LpaNo(hr, "Clear", "the mask");
    if (FAILED(hr = ((Viewport_t)VT(dev, FXV_SETVP))(dev, &g_lpa.vp))) return LpaNo(hr, "SetViewport", "the mask's");
    FxBase(dev);
    LpaRs(dev, 7, 1), LpaRs(dev, 23, 7), LpaRs(dev, 168, 8 /*alpha*/), LpaRs(dev, 20 /*DESTBLEND*/, 1 /*ZERO*/);
    LpaRs(dev, 52, 1), LpaRs(dev, 53, 1), LpaRs(dev, 54, 1), LpaRs(dev, 55, 1), LpaRs(dev, 56, 6 /*NOTEQUAL*/), LpaRs(dev, 57, 0), LpaRs(dev, 58, 0xFF), LpaRs(dev, 59, 0xFF);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 4 /*MODULATE*/), ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5, 2 /*TEXTURE*/), ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 6, 0 /*DIFFUSE*/);  // (for a part's alpha test)
    if (FAILED(hr = ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, g_lpaRes.vs)) || FAILED(hr = ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0))) return LpaNo(hr, "SetVertexShader / SetPixelShader", "the mask's");
    for (i = 0; i < g_lpa.n; ++i) if (!LpaLight(dev, &g_lpaPart[i], p, 1)) return 0;
    return !g_lpaNo.call;
}
// The game's target has 8 samples a pixel, its mask one. dgVoodoo2 gives the mask the mean of the samples: light + picture is the hard picture again,
// to the bit. Windows' own Direct3D 9 gives it the middle one: a bright line of one pixel round every figure (up to 63 of 255, measured). There: hard.
static int LsSums(void *dev)
{
    const HMODULE d9 = GetModuleHandleA("d3d9.dll");
    char path[MAX_PATH], *sl;
    void *rt = NULL;
    FxSurfDesc8 z;
    memset(&z, 0, sizeof z), z.ms = 8;
    if (SUCCEEDED(((GetSurf_t)VT(dev, VT_GETRT))(dev, &rt)) && rt) ((FxGetDesc_t)VT(rt, 8))(rt, &z), ((Release_t)VT(rt, VT_RELEASE))(rt);
    if (z.ms < 2) return 1;
    if (!d9 || !GetModuleFileNameA(d9, path, sizeof path) || !(sl = strrchr(path, '\\'))) return 0;
    sl[1] = 0;
    if (_stricmp(path, g_dir)) return 0;  // (as PerfBackendDetect: the game folder's d3d9.dll, dgVoodoo.conf beside it)
    sprintf_s(path, sizeof path, "%sdgVoodoo.conf", g_dir);
    return GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES;
}
static void LsBad(void *dev)  // not again on this device
{
    if (DrkLost(dev)) return;
    g_ls.bad = 1;
    if (LogQuota(&g_lsQ, 5)) Log("lantern: light pass: the soft edge was refused: %s: %08lX (%s): its shadows keep the hard edge", g_lpaNo.call ? g_lpaNo.call : "?", g_lpaNo.hr, g_lpaNo.about);
}
static int LsSoft(void *dev, const float p[3])  // 1 = the light is to be drawn into the mask, LsAdd behind it; 0 = into the picture, with the hard edge
{
    const int w = (int)g_lpaKeep.vpWhole.w, h = (int)g_lpaKeep.vpWhole.h;
    if (g_shEdge != SH_SOFT || g_ls.bad || !(g_lsPx > 0.0f) || !g_shOn || g_shFailed || w < 2 * SH_RT_MIN || h < 2 * SH_RT_MIN || g_lpaNo.call) return 0;
    if (!g_ls.known) {
        g_ls.known = 1;
        if (!LsSums(dev)) {
            g_ls.bad = 1;
            if (LogQuota(&g_lsQ, 5)) Log("lantern: light pass: its shadows keep the hard edge: the soft one needs dgVoodoo2 (Renderer) with several samples a pixel");
            return 0;
        }
    }
    if (LsInto(dev, p, w, h)) return 1;
    LsTargetBack(dev);
    LsBad(dev);
    g_lpaNo.call = NULL;  // (the light itself goes on)
    return 0;
}
static int LsBlurAdd(void *dev)
{
    const float w = (float)g_lpaKeep.vpWhole.w, h = (float)g_lpaKeep.vpWhole.h;
    void *const mask = *(void *volatile *)0x12E7C40;
    HRESULT hr;
    int i;
    for (i = 0; i <= LS_BLURS; ++i) {  // half the size, then blurred, from the one into the other: the last into g_shFig
        const ShRt *const to = i & 1 ? &g_shFig : &g_shChain[SHB_L1];
        const float o = i ? LsTapAt(g_ls.off, i - 1) : 0.0f, du = i ? o / (float)to->w : 1.0f / w, dv = i ? o / (float)to->h : 1.0f / h;
        if (!ShTarget(dev, to, g_lpaKeep.ds)) return LpaNo(0, "SetRenderTarget", "half the screen, step %d", i);
        FxBase(dev);
        LpaRs(dev, 168, 0xF);
        ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x444), ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, g_shPsDown);
        ShPsc(dev, 0, 0.5f, 0.5f, 0.5f, 0.5f);
        ShTex4(dev, !i ? mask : i & 1 ? g_shChain[SHB_L1].tex : g_shFig.tex);
        if (FAILED(hr = ShQuad4(dev, -0.5f, -0.5f, (float)to->w, (float)to->h, -1e9f, 1e9f, du, dv))) return LpaNo(hr, "DrawPrimitiveUP", "the blur, step %d", i);
    }
    if (!LsTargetBack(dev)) return 0;
    if (FAILED(hr = ((Viewport_t)VT(dev, FXV_SETVP))(dev, &g_lpaKeep.vpWhole))) return LpaNo(hr, "SetViewport", "the whole picture");
    FxBase(dev);
    LpaRs(dev, 27, 1), LpaRs(dev, 19, 5 /*SRCALPHA*/), LpaRs(dev, 20, 2 /*ONE*/);
    LpaTex(dev, 0, mask), LpaTex(dev, 1, g_shFig.tex);
    ShPsc(dev, 0, 1.0f, 1.0f, 1.0f, LS_FROM), ShPsc(dev, 1, 1.0f, 1.0f, 1.0f, 0.0f);  // (c0, c1: what LpaSave has kept)
    if (FAILED(hr = ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x444)) || FAILED(hr = ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, g_ls.ps))) return LpaNo(hr, "SetVertexShader / SetPixelShader", "the light and its ramp, %lX", g_ls.ps);
    if (FAILED(hr = ShQuad4(dev, -0.5f, -0.5f, w, h, -1e9f, 1e9f, 0.0f, 0.0f))) return LpaNo(hr, "DrawPrimitiveUP", "the light and its ramp");
    return !g_lpaNo.call;
}
static int LsAdd(void *dev)  // the light in the mask x its ramp, added to the picture. 0 = refused (this picture without the lantern, a second the old way, then the hard edge)
{
    if (!LsBlurAdd(dev)) return LsBad(dev), 0;
    if (!g_ls.said++) Log("lantern: light pass: its shadows get a soft edge ([ScreenEffects] LanternSoftPx=%.1f at 720 lines, here %.1f pixels)", g_lsPx, LsLength(g_ls.off));
    return 1;
}
