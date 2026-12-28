// hudbelt.inc: v3.86 U5: the game's own HUD pieces under the visions, the belt's colours, the examine hand.
//
// The scene filter runs before the HUD, so the game's belt, icons, counts, prompts and subtitles used to stand in their stock
// colours over a thermal or phosphor picture. While Thermal Vision, Spirit Vision, Night Vision, Night Mono, Infrared Vision
// or Memo Sketch is on the picture (v3.90 HUD: not Red Remains), those draws (and only those: the whitelist of hudbelt_sim.h, by the caller's
// return address and the game's phase) get a small pixel shader for the length of the game's own draw: the brightness of
// texture x vertex colour on the vision's three colours. Pixel shader and constants are put back after each draw. No vision: the
// draw takes the old path and the device is not asked anything.
//   * sprites: SpriteDraw40 (sh4windowmod.c) calls HbltSpriteDraw instead of its trampoline. The sprite draw 0x565840 never sets
//     a pixel shader, so ours stays in force through it.
//   * batches: Flush (sh4windowmod.c) arms the site; the flush itself sets the "no pixel shader" state in its middle
//     (0x56439D: push 8 / call 0x404B80), so that call is hooked and our shader goes in right after it.
// Stage 0 of both is MODULATE x 1 (0x404550 sets D3DTOP 4; the "0x80 = full" doubling is done on the vertex colour by 0x5637A0),
// an untextured draw has stage 0 disabled: the shaders reproduce exactly that before the ramp (test\hudbelt_test.c).
// No pixel shaders on this device: the vertex colours are mapped for the draw instead (one log line).
// The belt cursor's colour setter 0x50D110 is hooked for [HUD] Belt = By Type. Room 302's examine eye is drawn with a hand made
// here (hudbelt_sim.h section 7) when [HUD] Eye = Hand and Playable Eileen does not draw her own.
// Game thread only. A fault in this file turns it off for the session.
#include "hudbelt_sim.h"

#define HBLT_VMAX 10000                                   // vertices of a batch (the game's own buffer: 280000 / 28)
typedef struct { int on; DWORD ps; float c[16]; } HbltSaved;
static int g_hbltIn;                                      // the visions' part is installed
static int g_hbltOff;                                     // a fault: off for the session
static void *g_hbltDev;                                   // the device the shaders and the hand belong to
static DWORD g_hbltPs[HBLV_N];
static int g_hbltPsBad;                                   // this device makes none: the vertex colour path
static volatile LONG g_hbltQLook, g_hbltQPs, g_hbltQHand;

static void HbltFault(const char *where, DWORD code)
{
    if (g_hbltOff++) return;
    Log("hud belt: %s faulted (code %08lX): the belt, prompts and subtitles keep their stock colours, the examine icon stays the eye, "
        "for this session", where, code);
}
static void HbltDeviceCheck(void *dev)                    // FxDeviceCheck's rule: a new device took the old resources with it
{
    if (dev == g_hbltDev) return;
    g_hbltDev = dev;
    memset(g_hbltPs, 0, sizeof g_hbltPs);
    g_hbltPsBad = 0;
}

// ---------------------------------------------------------------- which look, now
static int HbltLookOfFilter(int f)                        // HbThemeLookNow's switch without its scene gate (test: compared as text)
{
    switch (f) {
    case FXF_THERMAL: return g_fxPsFailed[kFxLook[f].tech] ? HBT_STOCK : HBT_THERMAL;
    case FXF_GHOST: return GvEdgesOk() ? HBT_SPIRIT : HBT_STOCK;
    case FXF_NV: return g_fxPsFailed[kFxLook[f].tech] ? HBT_STOCK : HBT_NV;
    case FXF_NVMONO: return g_fxPsFailed[kFxLook[f].tech] ? HBT_STOCK : HBT_MONO;
    case FXF_IRFILM: return g_fxPsFailed[kFxLook[f].tech] ? HBT_STOCK : HBT_IR;
    case FXF_SKETCH: return g_fxPsFailed[kFxLook[f].tech] || !GvEdgesOk() ? HBT_STOCK : HBT_SKETCH;
    case FXF_REDREM: return HBT_STOCK;
    default: return HBT_STOCK;
    }
}
static int HbltPhotoFilter(void)                          // the filter on the frozen picture under a message (0 = none)
{
    if (ThCopyDrawnNow(*(volatile int *)0x12E3E2C, g_fxBackFrame, g_fxFrame)) {   // (FxSceneGate's rule)
        const int look = g_fxBackFrame == g_fxFrame ? g_fxBackLook : g_fxCopyLook;
        if (look >= 0) return look;                       // filtered when it was taken
    }
    return FxSceneGate() ? (int)g_fx[FX_FILTER] : 0;      // or filtered now
}
static void HbltGateRead(HbltGate *g)
{
    g->hudIn = g_hwIn != 0;
    g->gameplay = FxGameplay();
    g->phase = MfLive() ? 0 : *(volatile int *)0xFD5C20;    // v3.87 M2B: a subtitle that stands in the floating menu's living picture keeps the vision's colours
    g->movie = *(volatile BYTE *)0x12A1DA6;
    g->loading = *(volatile DWORD *)0xFC7040 != 0;
    g->ended = FxEndScreen();
    g->subKind = *(volatile int *)0x107BF54;
    g->subCb = *(volatile DWORD *)0x107BF5C;
    g->askCb = DcAskFrameAddr();
    g->menuCb = MfCbAddr();                                 // v3.88 P
    g->msgState = *(volatile int *)0x108CE70;
}
static struct { int vision; float fsK; HstLook l; HbltRamp r[HBLR_N]; } g_hbltC;   // vision HBT_STOCK = nothing made yet
static void HbltLookSet(int vision, float fsK)
{
    static const HstPick kPick = { HSS_GLASS, HSC_PINK, HSC_PINK, HSC_PINK, 1.0f, 1.0f };   // (a vision has its own palette)
    int i;
    if (vision == g_hbltC.vision && fsK == g_hbltC.fsK) return;
    HstLookMake(&g_hbltC.l, &kPick, vision, fsK);
    for (i = 0; i < HBLR_N; ++i) HbltRampMake(&g_hbltC.r[i], &g_hbltC.l, i, 0);
    if (vision != g_hbltC.vision && LogQuota(&g_hbltQLook, 30))
        LogV("hud belt: the belt, counts, prompts and subtitles wear the %s look%s", kHbtName[vision], g_hbltPsBad ? " (vertex colours only)" : "");
    g_hbltC.vision = vision;
    g_hbltC.fsK = fsK;
}
static DWORD g_hbltSelIn, g_hbltSelOut;                    // v3.91 LOOK: the last colour the game asked for, and what it got: with one colour for
                                                           // both cursors only the first still tells a weapon from an item (the visions need that)
static struct { int next, on; float t; DWORD a, b, stockA, stockB; } g_hbltMix;   // v3.98.0 HUD: the cursor on its way between two colours: next = the
                                                           // setter's next colour is mapped already; on = the colour that stands is such a one
static const HbltRamp *HbltRampNow(const HbltSite *s)      // NULL = the stock draw
{
    HbltGate g;
    HbltRamp *r;
    float fsK = 1.0f;
    int p, v;
    if (!g_hbltIn || g_hbltOff || !g_ftOn || !g_fxOn || (g_fx[FX_FILTER] <= 0 && g_fxCopyLook <= 0)) return NULL;   // the usual way out
    HbltGateRead(&g);
    p = HbltPhase(&g, s->gate);
    if (p == HBLP_NONE) return NULL;
    if (p == HBLP_SCENE) v = HstVisionNow(&fsK);
    else v = HbltLookOfFilter(HbltPhotoFilter()), fsK = kPvFsK[PvFsNow()];
    if (v <= HBT_STOCK || v >= HBT_N) return NULL;
    HbltLookSet(v, fsK);
    r = &g_hbltC.r[s->ramp];
    if (s->ramp == HBLR_CURSOR) {                          // the colour the game set for the cursor, as a vision shows it
        const DWORD now = *(volatile DWORD *)0x108D940;    // v3.91 LOOK
        r->lo = r->mid = r->hi = HbltSelRgb(&g_hbltC.l, HbltSelKind(now == g_hbltSelOut ? g_hbltSelIn : now, HudCursorRgb(0), HudCursorRgb(1)));
        if (g_hbltMix.on && now == g_hbltSelOut)           // v3.98.0 HUD: on its way: between the two shades of the look
            r->lo = r->mid = r->hi = HstMix(HbltSelRgb(&g_hbltC.l, HbltSelKind(g_hbltMix.stockA, HudCursorRgb(0), HudCursorRgb(1))),
                                            HbltSelRgb(&g_hbltC.l, HbltSelKind(g_hbltMix.stockB, HudCursorRgb(0), HudCursorRgb(1))), g_hbltMix.t);
    }
    return r;
}

// ---------------------------------------------------------------- the device: one shader and four constants, put back
static DWORD HbltShader(void *dev, int variant)
{
    HRESULT hr;
    DWORD h = 0;
    HbltDeviceCheck(dev);
    if (g_hbltPsBad) return 0;
    if (g_hbltPs[variant]) return g_hbltPs[variant];
    hr = ((FxCreatePs_t)VT(dev, FXV_CREATEPS))(dev, (const DWORD *)kHbltPs[variant], &h);
    if (FAILED(hr) || !h) {
        g_hbltPsBad = 1;
        if (LogQuota(&g_hbltQPs, 4))
            Log("hud belt: CreatePixelShader failed (hr %08lX): under a vision the belt, prompts and subtitles are tinted by their vertex "
                "colours only", (unsigned long)hr);
        return 0;
    }
    return g_hbltPs[variant] = h;
}
static void HbltPut(void *dev, HbltSaved *sv)              // the shader first, then the constants it read
{
    if (!sv->on) return;
    sv->on = 0;
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, sv->ps);
    ((FxPsc_t)VT(dev, FXV_SETPSC))(dev, 0, sv->c, 4);
}
static int HbltSet(void *dev, int variant, const HbltRamp *r, HbltSaved *sv)   // 0 = nothing was changed
{
    float c[16];
    const DWORD h = HbltShader(dev, variant);
    sv->on = 0;
    if (!h) return 0;
    if (FAILED(((SpGetDW_t)VT(dev, SPV_GETPS))(dev, &sv->ps)) || FAILED(((FxPsc_t)VT(dev, FXV_GETPSC))(dev, 0, sv->c, 4))) {
        g_hbltPsBad = 1;                                   // a device that does not answer cannot be put back: never touch it
        if (LogQuota(&g_hbltQPs, 4)) Log("hud belt: the device does not tell its pixel shader: vertex colours only");
        return 0;
    }
    HbltConsts(c, r);
    sv->on = 1;
    if (FAILED(((FxPsc_t)VT(dev, FXV_SETPSC))(dev, 0, c, 4)) || FAILED(((SpSetDW_t)VT(dev, SPV_SETPS))(dev, h))) {
        HbltPut(dev, sv);
        return 0;
    }
    return 1;
}
static int HbltSetSafe(void *dev, int variant, const HbltRamp *r, HbltSaved *sv)
{
    __try {
        return HbltSet(dev, variant, r, sv);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        HbltFault("setting the shader", GetExceptionCode());
    }
    __try {                                                // what was already set goes back
        HbltPut(dev, sv);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        sv->on = 0;
    }
    return 0;
}
static void HbltPutSafe(void *dev, HbltSaved *sv)
{
    __try {
        HbltPut(dev, sv);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        sv->on = 0;
        HbltFault("putting the shader back", GetExceptionCode());
    }
}

// ---------------------------------------------------------------- the examine hand
// The game binds a sprite's texture through a record: width at +0, height at +4 (words), the offset of its Direct3D part at +0Ch
// and there the IDirect3DTexture8 at +1Ch (0x42AE20, 0x42AAC0: a texture that exists is used as it is). Ours is such a record.
#define HBLT_REC_D3D 0x10
static DWORD g_hbltRec[20];
static BYTE g_hbltHand[HBLT_HAND_N * HBLT_HAND_N];
static void *g_hbltHandTex, *g_hbltHandDev;
static int g_hbltHandAsp;                                  // the aspect x 100 the picture was made for (0 = none yet)
static int g_hbltHandBad;
static int HudOwns(int bit);                               // v3.86 U4: hud.inc: the ownership table (4 the belt's colours, 8 the examine icon)
static int HbltHandUpload(void *dev)
{
    static BYTE a[HBLT_HAND_N * HBLT_HAND_N];
    int lv, n, x, y;
    if (!g_hbltHandTex && (FAILED(((SpCreateTex_t)VT(dev, SPV_CREATETEX))(dev, HBLT_HAND_N, HBLT_HAND_N, 0, 0, 21 /*A8R8G8B8*/, 1 /*MANAGED*/,
                                                                      &g_hbltHandTex)) || !g_hbltHandTex)) return 0;
    memcpy(a, g_hbltHand, sizeof a);
    for (lv = 0, n = HBLT_HAND_N; n >= 1; ++lv, n >>= 1) {
        struct { int pitch; BYTE *bits; } lr;
        if (FAILED(((SpLock_t)VT(g_hbltHandTex, 16))(g_hbltHandTex, lv, &lr, NULL, 0))) return 0;
        for (y = 0; y < n; ++y)
            for (x = 0; x < n; ++x) ((DWORD *)(lr.bits + y * lr.pitch))[x] = (DWORD)a[y * n + x] << 24 | 0xFFFFFFu;
        ((SpUnlock_t)VT(g_hbltHandTex, 17))(g_hbltHandTex, lv);
        for (y = 0; y < n / 2; ++y)                        // the next level: 2 x 2 boxes, in place
            for (x = 0; x < n / 2; ++x)
                a[y * (n / 2) + x] = (BYTE)((a[2 * y * n + 2 * x] + a[2 * y * n + 2 * x + 1] + a[(2 * y + 1) * n + 2 * x] + a[(2 * y + 1) * n + 2 * x + 1] + 2) / 4);
    }
    return 1;
}
static void *HbltHandRec(void *dev)                        // NULL = no hand: the eye is drawn
{
    const int w = *(volatile int *)0x5D524C, h = *(volatile int *)0x5D5250;
    float asp = w > 0 && h > 0 ? ((float)w / (512.0f * HwS())) / ((float)h / 448.0f) : 1.1667f;
    int key, x, y, fresh = 0;
    if (g_hbltHandBad) return NULL;
    asp = asp < 0.8f ? 0.8f : asp > 2.6f ? 2.6f : asp;
    key = (int)(asp * 100.0f + 0.5f);
    if (dev != g_hbltHandDev) g_hbltHandDev = dev, g_hbltHandTex = NULL;   // (the old texture went with its device)
    if (key != g_hbltHandAsp) {                            // once a session, and when the window changes its shape
        for (y = 0; y < HBLT_HAND_N; ++y)
            for (x = 0; x < HBLT_HAND_N; ++x) g_hbltHand[y * HBLT_HAND_N + x] = (BYTE)(HbltHandAlpha(x, y, asp) * 255.0f + 0.5f);
        g_hbltHandAsp = key;
        fresh = 1;
    }
    if (!g_hbltHandTex || fresh) {
        if (!HbltHandUpload(dev)) {
            g_hbltHandBad = 1;
            Log("hud belt: the examine hand's texture could not be made: the icon stays the eye");
            return NULL;
        }
        if (LogQuota(&g_hbltQHand, 20)) Log("hud belt: Room 302's examine icon is the hand (made for a canvas aspect of %.2f)", asp);
    }
    memset(g_hbltRec, 0, sizeof g_hbltRec);
    ((WORD *)g_hbltRec)[0] = HBLT_HAND_N;
    ((WORD *)g_hbltRec)[2] = HBLT_HAND_N;
    g_hbltRec[3] = HBLT_REC_D3D;
    *(void **)((BYTE *)g_hbltRec + HBLT_REC_D3D + 0x1C) = g_hbltHandTex;
    return g_hbltRec;
}
// v3.98.0 HUD: for the ownership table: the examine icon can be drawn as [HUD] ExamineIcon asks for it. The eye is the game's own picture; the
// hand needs the sprite hook ([Window] Menus43), a texture and no fault here. Not tried yet counts as yes: HbltHandReady tries before play.
static int HbltIconOk(void) { return !HbltHandWanted(HudRowGet(HUDR_EYE), TpPeOn(), 1) || (g_spr40Tramp && !g_hbltOff && !g_hbltHandBad); }
static void HbltHandReady(void *dev)                       // hud.inc HudFrameEnd, only for a Playable Eileen that leaves the icon to us: the hand is made
{                                                          // from the title on, so that a failure is known before the icon is needed
    if (!dev || g_hbltOff || g_hbltHandBad || !g_spr40Tramp || (g_hbltHandTex && dev == g_hbltHandDev)) return;
    if (!HbltHandWanted(HudRowGet(HUDR_EYE), TpPeOn(), 1)) return;
    __try {
        if (((HRESULT(STDMETHODCALLTYPE *)(void *))VT(dev, 3))(dev) == 0) HbltHandRec(dev);   // (3 = TestCooperativeLevel: nothing is tried on a lost device)
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        HbltFault("the examine hand", GetExceptionCode());
    }
}
static void *HbltHandNow(void)
{
    void *dev = DEV;
    if (g_hbltOff || !dev || !HudOwns(8) || !HbltHandWanted(HudRowGet(HUDR_EYE), TpPeOn(), 1)) return NULL;  // v3.86 U4: the table decides (an old PE without SH4PE_Enabled is On too)
    __try {
        return HbltHandRec(dev);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        HbltFault("the examine hand", GetExceptionCode());
    }
    return NULL;
}
static int HbltEyeDraw(void *o, int type)                   // the game's sprite, place, pulse and echoes; only the picture is ours
{
    BYTE *b = (BYTE *)o;
    void *rec = HbltHandNow();
    DWORD tex, clut, uv[4];
    int r = 0;
    if (!rec) return g_spr40Tramp(o, type);
    tex = *(DWORD *)(b + 0x18), clut = *(DWORD *)(b + 0x20);
    memcpy(uv, b + 0x40, sizeof uv);
    *(void **)(b + 0x18) = rec;
    *(DWORD *)(b + 0x20) = 0;                              // (the atlas's second picture would be bound over ours)
    ((int *)(b + 0x40))[0] = ((int *)(b + 0x40))[1] = 0;
    ((int *)(b + 0x40))[2] = ((int *)(b + 0x40))[3] = HBLT_HAND_N;
    __try {
        r = g_spr40Tramp(o, type);
    } __finally {
        *(DWORD *)(b + 0x18) = tex, *(DWORD *)(b + 0x20) = clut;
        memcpy(b + 0x40, uv, sizeof uv);
    }
    return r;
}

// ---------------------------------------------------------------- sprites (SpriteDraw40, in place of its trampoline call)
static int HbltSpriteUnder(void *o, int type, const HbltRamp *r)
{
    BYTE *b = (BYTE *)o;
    void *dev = DEV;
    const int textured = *(void **)(b + 0x18) != NULL;
    HbltSaved sv = { 0 };
    DWORD col[4];
    int res = 0, vtx = 0, i;
    if (!dev || (textured && b[0x1D])) return g_spr40Tramp(o, type);   // (another texture function than MODULATE: none of ours has one)
    if (!HbltSetSafe(dev, HbltVariant(textured, b[0x1C]), r, &sv)) {
        if (!g_hbltPsBad || g_hbltOff) return g_spr40Tramp(o, type);
        memcpy(col, b + 0x50, sizeof col);
        for (i = 0; i < 4; ++i) ((DWORD *)(b + 0x50))[i] = HbltVtxPs2(r, col[i], textured);
        vtx = 1;
    }
    __try {                                                // (a fault of the game's own draw is not ours to swallow)
        res = g_spr40Tramp(o, type);
    } __finally {
        if (vtx) memcpy(b + 0x50, col, sizeof col);
        else HbltPutSafe(dev, &sv);
    }
    return res;
}
static int HbltSpriteDraw(void *o, int type, DWORD site)
{
    const HbltSite *s = type == 2 ? HbltSpriteSite(site) : NULL;
    const HbltRamp *r;
    if (!s || !o) return g_spr40Tramp(o, type);
    if (s->gate == HBLG_EYE) return HbltEyeDraw(o, type);
    r = HbltRampNow(s);
    return r ? HbltSpriteUnder(o, type, r) : g_spr40Tramp(o, type);
}

// ---------------------------------------------------------------- batches (Flush: armed before its trampoline, set at 0x56439D)
static struct { int on, vtx, variant; void *dev; HbltRamp r; HbltSaved sv; } g_hbltF;
static DWORD g_hbltVc[BATCH_SLOTS][HBLT_VMAX];
static int HbltVerts(int back)                             // no pixel shader: the queued vertices' colours mapped / put back
{
    int b;
    for (b = 0; b < BATCH_SLOTS; ++b) {
        const DWORD n = BATCH_COUNT(b);
        DWORD i, *v = (DWORD *)BATCH_VERTS(b) + 4;
        if (!BATCH_USED(b) || !n || n > HBLT_VMAX) continue;
        for (i = 0; i < n; ++i, v += 7)
            if (back) *v = g_hbltVc[b][i];
            else g_hbltVc[b][i] = *v, *v = (*v & 0xFF000000u) | HbltVtxRgb(&g_hbltF.r, *v & 0xFFFFFFu, g_hbltF.variant != HBLV_PLAIN);
    }
    return 1;
}
static int HbltFlushArm(DWORD site, const void *tex, const void *tex2)   // 1 = the caller runs HbltFlushDraw
{
    const HbltSite *s = HbltFlushSite(site);
    const HbltRamp *r = s ? HbltRampNow(s) : NULL;
    void *dev = DEV;
    if (!r || !dev) return 0;
    g_hbltF.r = *r;
    g_hbltF.dev = dev;
    g_hbltF.sv.on = 0;
    g_hbltF.variant = HbltVariant(tex || tex2, *(volatile int *)0x699FE4 & 0xFF);   // the flush's own tcc word
    HbltDeviceCheck(dev);
    g_hbltF.vtx = g_hbltPsBad;
    g_hbltF.on = 1;
    return 1;
}
static void HbltFlushDraw(const MwFlushArgs *fa)
{
    if (g_hbltF.vtx) HbltVerts(0);
    __try {
        g_flushTramp(fa->a0, fa->a1, fa->a2, fa->a3, fa->a4, fa->a5, fa->a6, fa->tex, fa->a8, fa->a9, fa->tex2, fa->a11, fa->a12, fa->mode);
    } __finally {
        g_hbltF.on = 0;
        HbltPutSafe(g_hbltF.dev, &g_hbltF.sv);
        if (g_hbltF.vtx) HbltVerts(1);                     // (the game may flush the same batch again)
        g_hbltF.vtx = 0;
    }
}
typedef int(__cdecl *HbltPsFn)(int);
static HbltPsFn g_hbltPsOrig = (HbltPsFn)0x404B80;
static int __cdecl hkHbltPs(int kind)                      // 0x56439D: was `call 404B80` (8 = no pixel shader), right before the draws
{
    const int r = g_hbltPsOrig(kind);
    if (g_hbltF.on && !g_hbltF.vtx && !g_hbltF.sv.on) HbltSetSafe(g_hbltF.dev, g_hbltF.variant, &g_hbltF.r, &g_hbltF.sv);
    return r;                                              // (a first draw on a device without shaders stays stock; the next one is tinted)
}

// ---------------------------------------------------------------- the belt cursor's colour (0x50D110)
typedef DWORD(__cdecl *HbltSelFn)(DWORD);
static HbltSelFn g_hbltSelTramp;
static DWORD __cdecl hkHbltSel(DWORD c)
{
    g_hbltSelIn = c;
    g_hbltMix.on = g_hbltMix.next, g_hbltMix.next = 0;     // v3.98.0 HUD
    if (g_hbltMix.on) return g_hbltSelTramp(g_hbltSelOut = c);   // (between two colours that are ours already)
    g_hbltSelOut = HbltSelMap(c, HudRowGet(HUDR_BELT) == 1 && HudOwns(4), HudCursorRgb(0), HudCursorRgb(1));  // v3.91 LOOK: the rows' colours
    return g_hbltSelTramp(g_hbltSelOut);
}

// v3.98.0 HUD: the three places where a stock selection colour does not go through the setter as it is. The item box's cursor on its way from slot
// to slot (0x511D99) and its tab change (0x51214D) mix two of them with 0x5109D0 and hand the mixture to the setter: between white and blue
// stood a brown. The four arms of the bracket are seeded with the weapon's red (0x50CFA0, its call at 0x50D056): their first frame was red.
// Both are for the played Eileen who leaves her selection colours to us (bit 4): she has them right in the exe's constants. For Henry and with
// an older Playable Eileen every colour passes as it is.
static int g_hbltSelAll;                                   // the setter and these three are hooked: only then the piece can be given to us
static int HudPe(void);                                    // hud.inc
static int HbltSelHers(void) { return g_hbltSelAll && HudRowGet(HUDR_BELT) == 1 && HudOwns(4) && HudPe() == 3 /* HUDP_NEW (hud.inc checks the number) */; }
static void __cdecl HbltMixEnds(DWORD from, DWORD to, float t)
{
    const int on = HbltSelHers();
    g_hbltMix.stockA = from, g_hbltMix.stockB = to, g_hbltMix.t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    g_hbltMix.a = HbltSelMap(from, on, HudCursorRgb(0), HudCursorRgb(1)), g_hbltMix.b = HbltSelMap(to, on, HudCursorRgb(0), HudCursorRgb(1));
    g_hbltMix.next = on;
}
static DWORD g_hbltMixFn = 0x5109D0;
static __declspec(naked) void hkHbltMix(void)              // 511D99 / 51214D: was `call 5109D0`: edi = from, esi = to, [esp+4] = 0..1, the caller pops; eax = the colour
{
    __asm {
        push esi
        push edi
        push dword ptr [esp+12]
        push esi
        push edi
        call HbltMixEnds
        add esp, 12
        mov edi, g_hbltMix.a
        mov esi, g_hbltMix.b
        push dword ptr [esp+12]
        call dword ptr [g_hbltMixFn]
        add esp, 4
        pop edi
        pop esi
        ret
    }
}
typedef void(__cdecl *HbltSeedFn)(void *, DWORD, DWORD, DWORD, DWORD);
static HbltSeedFn g_hbltSeedOrig = (HbltSeedFn)0x5649D0;
static void __cdecl hkHbltSeed(void *o, DWORD a, DWORD b, DWORD c, DWORD d)   // 50D056: was `call 5649D0` (the sprite's four corner colours)
{
    const int on = HbltSelHers();
    const unsigned w = HudCursorRgb(0);
    g_hbltSeedOrig(o, HbltSeedMap(a, on, w), HbltSeedMap(b, on, w), HbltSeedMap(c, on, w), HbltSeedMap(d, on, w));
}
static unsigned HbltCan(void) { return (g_hbltSelAll ? 4u : 0u) | (g_spr40Tramp ? 8u : 0u); }   // hud.inc: SH4R_Hud.can

// ---------------------------------------------------------------- the curse rings (hudbars.inc: HbArgb asks while HbCurse draws)
static HstLook g_hbltRingL;
static void HbltRingBegin(void)
{
    static const HstPick kPick = { HSS_GLASS, HSC_PINK, HSC_PINK, HSC_PINK, 1.0f, 1.0f };
    float fsK = 1.0f;
    const int v = g_hbltOff ? HBT_STOCK : HstVisionNow(&fsK);
    if (v <= HBT_STOCK || v >= HBT_N) return;              // g_hbRingMap stays 0: the stock colours, as before
    if (v != g_hbltRingL.vision) HstLookMake(&g_hbltRingL, &kPick, v, fsK);
    g_hbRingMap = 1;
}
static DWORD HbltRingColour(DWORD rgb, int role, float greyK) { return HbltRingRgb(&g_hbltRingL, rgb & 0xFFFFFF, role, greyK); }

// ---------------------------------------------------------------- Init (after ApplyMenus43: its sprite and flush hooks carry ours)
static void HbltInstall(void)
{
    static const Site kPs = { 0x56439D, { 0xE8, 0xDE, 0x07, 0xEA, 0xFF }, 5 };                                    // call 404B80
    static const Site kSel = { 0x50D110, { 0x8B, 0x44, 0x24, 0x04, 0xA3, 0x40, 0xD9, 0x08, 0x01, 0xC3 }, 10 };    // mov eax,[esp+4] / mov [108D940],eax / ret
    int sel = 0;
    if (!g_spr40Tramp || !g_flushTramp)
        Log("hud belt: the menus' 4:3 hooks are not in ([Window] Menus43): the belt, prompts and subtitles keep their stock colours under the "
            "visions, the examine icon stays the eye");
    else if (!SiteOk(&kPs) || !PokeBranch(0x56439D, 0xE8, hkHbltPs, 5))
        Log("hud belt: 0056439D is not the stock call: the belt, prompts and subtitles keep their stock colours under the visions");
    else g_hbltIn = 1;
    if (SiteOk(&kSel)) sel = (g_hbltSelTramp = (HbltSelFn)InlineHook(0x50D110, 9, hkHbltSel)) != NULL;
    if (!sel) Log("hud belt: 0050D110 is not the stock colour setter: the belt cursor keeps the game's colours (Belt: By Type does nothing)");
    if (sel) {                                             // v3.98.0 HUD: all three or none
        static const Site kMix[3] = { { 0x511D99, { 0xE8, 0x32, 0xEC, 0xFF, 0xFF, 0x50 }, 6 },                    // call 5109D0 / push eax
                                      { 0x51214D, { 0xE8, 0x7E, 0xE8, 0xFF, 0xFF, 0x83, 0xC4, 0x04 }, 8 },        // call 5109D0 / add esp,4
                                      { 0x50D056, { 0xE8, 0x75, 0x79, 0x05, 0x00, 0x6A, 0x00 }, 7 } };            // call 5649D0 / push 0
        static const Site kMixFn = { 0x5109D0, { 0x83, 0xEC, 0x0C, 0x33, 0xC0, 0xB9, 0x18, 0x00, 0x00, 0x00, 0x53 }, 11 };
        int i, n = 0;
        if (SiteOk(&kMix[0]) && SiteOk(&kMix[1]) && SiteOk(&kMix[2]) && SiteOk(&kMixFn))
            for (; n < 3; ++n) if (!PokeBranch(kMix[n].va, 0xE8, n < 2 ? (void *)hkHbltMix : (void *)hkHbltSeed, 5)) break;
        if (n < 3) for (i = 0; i < n; ++i) PokeBranch(kMix[i].va, 0xE8, (void *)(DWORD_PTR)(i < 2 ? 0x5109D0 : 0x5649D0), 5);
        g_hbltSelAll = n == 3;
        if (n < 3) Log("hud belt: the item box's colour mixtures are not hooked: Playable Eileen keeps her selection colours");
    }
    if (g_hbltIn && sel) Log("hud belt: installed (the visions' colours for the belt, prompts and subtitles; the belt cursor's colours; the examine hand)");
}
typedef char HbltRoleCheck[HSR_BACK == 0 && HSR_LINE == 1 && HSR_FILL == 2 && HSR_TEXT == 3 && HSR_ALERT == 4 && HBLT_STAGE == 8 &&
                           HB_RO_LINE == 1 && HB_RO_ALERT == 4 && HB_RO_STAGE == 8 ? 1 : -1];  // hudbars.inc's roles are HSR_*
