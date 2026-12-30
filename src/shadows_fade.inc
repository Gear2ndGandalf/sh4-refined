// ================================================================ queued S1: a figure's shadow changes its light softly
// Included by shadows.inc before its composite hook. The rules: shadows_fade_sim.h; the test: test\shadows_fade_test.c (the game's own shadow
// code over a software device). [Shadows] LightFade: the change's length in ms, 400; 0 = the game's jump.
//
// The site (byte-checked, on its own: a refusal leaves the rest of the shadows as they are):
//   0x424E80 the head of the volume's builder (cdecl, the model's shadow record = model + D4; its only caller is ModelDrawShadow 0x55C860, just
//   after the light was picked: by the game, or by lantern.inc at 0x55C9DF, whose byte check covers the call 0x55C9E5, so the call stays).
// At rest: a look-up, then the game's own code; nothing is drawn, set or cleared by us. While a figure's light changes:
//   at 0x424E80  its volume is not drawn into the common stencil; its matrices as they are now, the two lights and the viewport are kept (the game's
//                matrix step still runs: the next figure's volume leans on what it leaves behind, 0xF29080);
//   at 0x55FE43  (ShDrawHook, the game's mask 0x12E7C40 is made and holds every other figure) for each kept figure: stencil cleared, the old
//                volume, what it covers marked 0x80, the new volume on top; then quads into the mask with BLENDOP MAX: only the old = 1 - w,
//                both volumes = whole, only the new = w. So the part both shadows share stays dark, and no other shadow is darkened twice.
// Then Edge, Darkness, the preview's copy and the lantern's strength work on the mask as always. No texture, buffer or target of our own.
// The stencil is left empty (the game leaves its counts there after the composite in play; nothing reads them: dof.inc's header).
#include "shadows_fade_sim.h"

typedef HRESULT(STDMETHODCALLTYPE *ShfClear_t)(void *, DWORD, const void *, DWORD, DWORD, float, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *ShfGetIx_t)(void *, void **, UINT *);
typedef HRESULT(STDMETHODCALLTYPE *ShfSetIx_t)(void *, void *, UINT);
enum { SHFV_CLEAR = 36, SHFV_SETIX = 85, SHFV_GETIX = 86 };
#define SHF_WORK   0xF29080   // the volume code's own matrices (95)
#define SHF_LIGHT  0xF2A844   // the light of this volume
#define SHF_DEFL   0xF2A850   // the light picked
#define SHF_CAM    0xF2A848
#define SHF_LEN    0xF2A86C
#define SHF_NOVOL  0xFD5C74   // the game builds no volumes now
#define SHF_ROOML  0x12E5A80  // the room's shadow lights: 32 of C0
static const Site kShfSite = { 0x424E80, { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x08, 0x56, 0x8B, 0x30, 0x81, 0x3E, 0x00, 0x70, 0xC0, 0x0F, 0x75, 0x26, 0x8B, 0x0D, 0x50, 0xA8, 0xF2, 0x00 }, 23 };
static const Site kShfUse[] = {
    { 0x424A30, { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x81, 0xEC, 0xD4, 0x00, 0x00, 0x00, 0x53, 0x8B, 0x5D, 0x08 }, 16 },  // the matrix step
    { 0x41D1D0, { 0x56, 0x8B, 0x74, 0x24, 0x08, 0x8B, 0xC6, 0xE8 }, 8 },                                                  // the camera's view
    { 0x4249D0, { 0x8B, 0x44, 0x24, 0x04, 0xA3, 0x6C, 0xA8, 0xF2, 0x00, 0xC3 }, 10 } };                                    // the length
static const DWORD g_shfOn1 = 0x424E86;
static int g_drkCarryOut;     // dark.inc: v3.93.1 CHAIN: the lantern's own light pass lights this picture
static int LanMarks(void);  // lantern.inc: figures are marked in the stencil
static int LanShadeOnly(void), LanShadeMarks(void), LanShadeOk(void);  // v3.99.0 SHADE2: ... only those on shade floor; they can be
typedef struct { float lamp[3], dist, reach, turned; } ShfGapSay;
static void LanNoShadow(const BYTE *shadow, int which, int none, const ShfGapSay *gap);  // v3.95.1 VANISH: lantern.inc: the game has no shadow for the player here, for the log
static int g_shfGapOn = 1;    // v3.95.1 VANISH: hidden [Shadows] GapLight
static int g_shfMeant;        // ... lantern.inc LanPick settled this figure's light itself: "none" is meant then (Pitch Black, or the pass without the lamps' shadows)
static __declspec(align(16)) BYTE g_shfGapL[0x50];  // the light the game's builder gets
typedef struct {
    BYTE *shadow;             // the model's shadow record: +0 mesh, +4 matrices, +8 one matrix only
    float w;
    ShfLight a, b;
    Viewport8 vp;
    __declspec(align(16)) float bone[SHF_BONES][16], work[SHF_BONES][16];  // the figure's matrices, and the work buffer as it found it
} ShfKept;
static __declspec(align(16)) ShfKept g_shfK[SHF_BOTH];
static __declspec(align(16)) float g_shfWork[SHF_BONES][16];
static ShfTab g_shfTab;
static int g_shfCarry;  // v3.93.1 CHAIN: g_drkCarryOut in the picture before
static int g_shfMs = SHF_MS_DEF, g_shfOn, g_shfOff, g_shfN, g_shfIn;  // g_shfOff: off for the session (a fault); g_shfIn: our own volumes run
static unsigned g_shfTick = 1;
static LONG g_shfFrame = -1;
static LARGE_INTEGER g_shfQ;
static float g_shfDt;
static int g_shfCut, g_shfViewOk, g_shfHeld;  // g_shfHeld: a pause since the last picture
static float g_shfView[16];
static DWORD g_shfRoom = 0xFFFFFFFFu;
static int g_shfPhase = -1;
static struct { unsigned starts, snaps, full, two; float ms, msMax; } g_shfSt;  // this room's
static struct { int saved; FxSaved sv; void *rt, *ds, *ib; UINT base; DWORD rs[8]; BYTE *shadow; void *mtx; } g_shfCtx;
static const DWORD kShfRs[8] = { 53 /*STENCILFAIL*/, 54 /*STENCILZFAIL*/, 55 /*STENCILPASS*/, 56 /*STENCILFUNC*/, 57 /*STENCILREF*/, 58 /*STENCILMASK*/,
                                 59 /*STENCILWRITEMASK*/, 60 /*TEXTUREFACTOR*/ };

static void ShfRoomSay(void)
{
    static volatile LONG s_q;
    if (g_shfSt.starts + g_shfSt.snaps && LogQuota(&s_q, 200))
        LogV("shadows: room %X:%02X: %u light change(s) of a figure faded over %d ms, %u at once%s; %u picture(s) with two volumes, ours %.3f ms on average, "
             "%.3f at most", g_shfRoom >> 16, g_shfRoom & 0xFFFF, g_shfSt.starts, g_shfMs, g_shfSt.snaps, g_shfSt.full ? " (some: too many at a time)" : "",
             g_shfSt.two, g_shfSt.two ? g_shfSt.ms / (float)g_shfSt.two : 0.0f, g_shfSt.msMax);
    memset(&g_shfSt, 0, sizeof g_shfSt);
}
static void ShfDie(const char *what)
{
    if (!g_shfOff) LogAnomaly("shadows", "%s: the shadows change their light at once for this session, and are gone where no lamp reaches (the game's way)", what);
    g_shfOff = 1, g_shfN = 0;
}
static void ShfPicture(void)  // the first figure of a picture: the clock, the room, the camera
{
    const DWORD room = (DWORD)*(volatile int *)0xFD5A90 << 16 | ((DWORD)*(volatile int *)0xFD5A94 & 0xFFFF);
    const int phase = *(volatile int *)0xFD5C20;
    LARGE_INTEGER now;
    float v[16];
    if (g_shfFrame == g_fxFrame) return;
    g_shfFrame = g_fxFrame, g_shfN = 0, g_shfCut = 0;
    if (!g_shQf.QuadPart) QueryPerformanceFrequency(&g_shQf);
    QueryPerformanceCounter(&now);
    g_shfDt = g_shfQ.QuadPart && g_shQf.QuadPart ? (float)((double)(now.QuadPart - g_shfQ.QuadPart) / (double)g_shQf.QuadPart) : 0.0f;
    g_shfQ = now;
    if (!(g_shfDt >= 0.0f) || g_shfHeld || MfStands()) g_shfDt = 0.0f;
    g_shfHeld = 0;
    if (g_shfDt > SHF_DT_MAX) g_shfDt = SHF_DT_MAX;
    if (room != g_shfRoom) ShfRoomSay(), g_shfRoom = room, g_shfCut = 1;
    if (phase != 2 && phase != g_shfPhase) g_shfPhase = phase, g_shfCut = 1;
    // v3.93.1 CHAIN: the light pass took the lantern over (or gave it back after a refusal): no lamp has changed. The lantern's shadow of the old way, fading
    // out over a figure that is no longer marked, made her a third darker for a second (measured on the user's chain)
    if (g_drkCarryOut != g_shfCarry) g_shfCarry = g_drkCarryOut, g_shfCut = 1;
    if (*(void *volatile *)SHF_CAM) {
        ((void(__cdecl *)(void *, void *))0x41D1D0)(*(void *volatile *)SHF_CAM, v);
        if (!g_shfViewOk || ShfIsCut(g_shfView, v)) g_shfCut = 1;
        memcpy(g_shfView, v, sizeof v), g_shfViewOk = 1;
    }
}
static void ShfTake(ShfLight *l)  // the light the game (or the lantern) has just handed over
{
    const BYTE *const p = *(const BYTE *volatile *)SHF_DEFL;
    memset(l, 0, sizeof *l);
    if (!p) return;
    l->src = p, l->own = (DWORD)(ULONG_PTR)p - SHF_ROOML >= 32u * 0xC0u, l->len = *(volatile float *)SHF_LEN;
    memcpy(l->r.b, p, sizeof l->r.b);
}
// v3.95.1 VANISH: the game found no light: no lamp's reach holds the figure and none shines from above. Rooms like 2:02 have such places between two lamps, and
// the shadow was gone there. The room's nearest shadow lamp serves. A cutscene keeps what its makers set. The builder reads the light after our hook
static int ShfGap(const float *at, ShfLight *l, ShfGapSay *say)
{
    const BYTE *best = NULL, *p = (const BYTE *)SHF_ROOML;
    float d2 = 0.0f, r, len;
    int i;
    if (!g_shfGapOn || g_shfPhase == 1) return 0;
    for (i = 0; i < 32; ++i, p += 0xC0) {
        const float q = ShfDist2((const float *)p + SHF_LPOS, at);
        if (!p[0xB8] || ((const int *)p)[SHF_LTYPE] != 3 || !(q >= 0.0f) || (best && q >= d2)) continue;
        best = p, d2 = q;
    }
    if (!best) return 0;
    r = SHF_REACH * *(const float *)(best + 0x38), len = *(const float *)(best + 0x54);
    memset(l, 0, sizeof *l), l->src = best, l->gap = 1, l->len = fabsf(len) < 1e-4f ? 2000.0f : len;  // (0 is 2000, as the game does it)
    memcpy(l->r.b, best, sizeof l->r.b);
    memcpy(say->lamp, best + 4 * SHF_LPOS, 12), say->dist = sqrtf(d2), say->reach = r;
    say->turned = ShfGapLift(at, say->lamp, say->dist - r, l->r.f + SHF_LPOS);
    memcpy(g_shfGapL, l->r.b, sizeof g_shfGapL);
    *(const void *volatile *)SHF_DEFL = g_shfGapL, *(volatile float *)SHF_LEN = l->len;
    return 1;
}
static int ShfFigure(BYTE *shadow)  // 1 = kept for the composite; 0 = the game's own volume
{
    const BYTE *const mesh = *(const BYTE *const *)shadow;
    void *const dev = *(void *volatile *)0x6E7D94;
    const int single = *(const int *)(shadow + 8), bones = *(const int *)(mesh + 0x14);
    const float *const at = (const float *)0x12E73A0;  // the figure's place, as the game has just handed it to its lights
    ShfLight now;
    ShfKept *k;
    ShfFig *f;
    float w;
    int two, ev, none;
    const int meant = g_shfMeant;
    ShfGapSay say;
    g_shfMeant = 0;
    if (*(const DWORD *)mesh != 0x0FC07000 || *(volatile int *)SHF_NOVOL) return 0;
    ShfPicture();
    ShfTake(&now);
    none = !now.src && !meant;  // v3.95.1 VANISH
    if (none && ShfGap(at, &now, &say)) LanNoShadow(shadow, 0, 1, &say);
    else LanNoShadow(shadow, 0, none, NULL);
    f = ShfFind(&g_shfTab, shadow);
    two = ShfStep(f, shadow, mesh, at, g_shfTick, &now, f->tick == g_shfTick ? 0.0f : g_shfDt, (float)g_shfMs / 1000.0f, g_shfCut, &w, &ev);
    if (ev == SHF_EV_SNAP) ++g_shfSt.snaps;
    if (two != SHF_TWO) return 0;
    if (LanMarks() && !LanShadeOnly() /* v3.99.0 SHADE2 */) return f->run = 0;  // v3.93.1 BODY: its counting would wipe out the marks; the lights that change then change where the lantern's reach ends
    if (g_shfN >= SHF_BOTH || !dev || bones < 1 || bones > SHF_BONES || !*(void *const *)(shadow + 4)) {
        f->run = 0, ++g_shfSt.snaps, g_shfSt.full |= g_shfN >= SHF_BOTH;
        return 0;
    }
    k = &g_shfK[g_shfN];
    if (FAILED(((Viewport_t)VT(dev, FXV_GETVP))(dev, &k->vp))) return f->run = 0;
    if (ev == SHF_EV_START || ev == SHF_EV_NEXT) ++g_shfSt.starts;
    k->shadow = shadow, k->w = w, k->a = f->a, k->b = f->b;
    memcpy(k->bone, *(void *const *)(shadow + 4), single ? 64u : 64u * (unsigned)bones);
    memcpy(k->work, (const void *)SHF_WORK, sizeof k->work);
    if (now.src) {  // the game's matrix step, for the figures behind it
        *(const void *volatile *)SHF_LIGHT = now.gap ? (const void *)g_shfGapL : now.src;
        ((int(__cdecl *)(void *))0x424A30)(shadow);
    }
    ++g_shfN;
    return 1;
}
static int __cdecl ShfVolume(BYTE *shadow)
{
    int r = 0;
    if (g_shfOff || g_shfIn || !(g_shfMs || g_shfGapOn)) return 0;
    __try {
        r = ShfFigure(shadow);
    } __except (LhFaultSeen(GetExceptionInformation(), "a shadow's light change")) {
        ShfDie("a fault while a figure's shadow light was compared");
        r = 0;
    }
    return r;
}
static __declspec(naked) void hkShfVolume(void)  // 0x424E80: was `push ebp; mov ebp, esp; mov eax, [ebp+8]`
{
    __asm {
        push dword ptr [esp + 4]
        call ShfVolume
        add esp, 4
        test eax, eax
        jnz kept
        push ebp
        mov ebp, esp
        mov eax, [ebp + 8]
        jmp dword ptr [g_shfOn1]
    kept:
        ret
    }
}

// ---------------------------------------------------------------- the two volumes into the mask
static void ShfRs(void *dev, DWORD s, DWORD v) { ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, s, v); }
static void ShfDraw(void *dev, const ShfKept *k, const ShfLight *l)  // one volume, by the game's own code
{
    ((Viewport_t)VT(dev, FXV_SETVP))(dev, (Viewport8 *)&k->vp);
    memcpy((void *)SHF_WORK, k->work, sizeof k->work);
    *(const void *volatile *)SHF_DEFL = l->r.b;
    *(volatile float *)SHF_LEN = l->len;
    ((void(__cdecl *)(void *))0x424E80)(k->shadow);
}
static int ShfQuadW(void *dev, const Viewport8 *full, DWORD func, DWORD ref, DWORD read, DWORD pass, DWORD write, DWORD blend, DWORD cwe, DWORD c)  // v3.99.0 SHADE2: + write, blend
{
    typedef struct { float x, y, z, rhw; DWORD c; } V;
    const float x1 = (float)full->w, y1 = (float)full->h;
    const V v[4] = { { 0, 0, 0, 1, c }, { x1, 0, 0, 1, c }, { 0, y1, 0, 1, c }, { x1, y1, 0, 1, c } };
    ((Viewport_t)VT(dev, FXV_SETVP))(dev, (Viewport8 *)full);
    FxBase(dev);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 2 /*SELECTARG1*/), ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2, 0 /*DIFFUSE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 2), ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5, 0);
    ShfRs(dev, 27 /*ALPHABLENDENABLE*/, blend), ShfRs(dev, 19 /*SRCBLEND*/, 2 /*ONE*/), ShfRs(dev, 20 /*DESTBLEND*/, 2), ShfRs(dev, 171 /*BLENDOP*/, 5 /*MAX*/);
    ShfRs(dev, 168 /*COLORWRITEENABLE*/, cwe);
    ShfRs(dev, 52 /*STENCILENABLE*/, 1), ShfRs(dev, 53, 1 /*KEEP*/), ShfRs(dev, 54, 1), ShfRs(dev, 55, pass), ShfRs(dev, 56, func), ShfRs(dev, 57, ref);
    ShfRs(dev, 58, read), ShfRs(dev, 59, write);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x44 /*XYZRHW DIFFUSE*/);
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    return SUCCEEDED(((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 5 /*TRIANGLESTRIP*/, 2, v, sizeof(V)));
}
static int ShfQuad(void *dev, const Viewport8 *full, DWORD func, DWORD ref, DWORD read, DWORD pass, DWORD cwe, DWORD c) { return ShfQuadW(dev, full, func, ref, read, pass, 0xFF, 1, cwe, c); }
// v3.99.0 SHADE2: the same two volumes where figures on shade floor are marked (0x80), and the marks live through it. The game's volume code sets the write mask to
// all bits itself, so its counts borrow from the bits above them: with one bit above (64 apart) a borrowed top reads 01 or 11, with two (32 apart)
// 01 1 or 11 1. Here 0x80 the mark, 0x40 under the old volume, a count below 32 either way
static int ShfMarksPlain(void *dev, const Viewport8 *full, DWORD borrowed)  // back to 0x80 on the marked ones, 0 elsewhere
{
    const int ok = ShfQuadW(dev, full, 3 /*EQUAL*/, borrowed, borrowed, 6 /*INVERT*/, 0x80, 0, 0, 0);  // (first: a sum of two calls has no order)
    return ok & ShfQuadW(dev, full, 8 /*ALWAYS*/, 0, 0xFF, 2 /*ZERO*/, 0x7F, 0, 0, 0);
}
static void ShfDraw(void *dev, const ShfKept *k, const ShfLight *l);
static int ShfTwoMarked(void *dev, const ShfKept *k, const Viewport8 *full, DWORD tf, DWORD ka, DWORD kb)
{
    const DWORD c = tf & 0xFFFFFFu;
    int ok = 1;
    if (k->a.src) {
        ShfDraw(dev, k, &k->a);
        ok &= ShfQuadW(dev, full, 3, 0x40, 0x40, 6, 0xC0, 0, 0, 0);                         // the borrowed tops put right: 01 -> 10, 11 -> 00
        ok &= ShfQuadW(dev, full, 6 /*NOTEQUAL*/, 0x40, 0x3F, 3 /*REPLACE*/, 0x7F, 0, 0, 0);  // a count: 0x40
    }
    if (k->b.src) ShfDraw(dev, k, &k->b);
    if (k->a.src) ok &= ShfQuadW(dev, full, 3, 0x40, 0x7F, 2, 0x7F, 1, ka ? 0xF : 0, ka | c);  // only the old one (and done with)
    if (k->a.src && k->b.src) ok &= ShfQuad(dev, full, 3, 0x40, 0x60, 1, 0xF, tf) & ShfQuad(dev, full, 3, 0x20, 0x60, 1, 0xF, tf);  // both: whole
    if (k->b.src && kb) ok &= ShfQuad(dev, full, 6, 0, 0x7F, 1, 0xF, kb | c);              // the new one (MAX)
    return ok & ShfMarksPlain(dev, full, 0x60);
}
static void ShfBack(void *dev)  // everything as the composite had it
{
    int i;
    if (g_shfCtx.shadow) *(void **)(g_shfCtx.shadow + 4) = g_shfCtx.mtx, g_shfCtx.shadow = NULL;
    if (g_shfCtx.saved) {
        if (g_shfCtx.rt) ((ShSetRT_t)VT(dev, SHV_SETRT))(dev, g_shfCtx.rt, g_shfCtx.ds);
        ((ShfSetIx_t)VT(dev, SHFV_SETIX))(dev, g_shfCtx.ib, g_shfCtx.base);
        for (i = 0; i < 8; ++i) ShfRs(dev, kShfRs[i], g_shfCtx.rs[i]);
        FxRestore(dev, &g_shfCtx.sv);
        ((Viewport_t)VT(dev, FXV_SETVP))(dev, &g_shfCtx.sv.vp);
        g_shfCtx.saved = 0;
    }
    if (g_shfCtx.rt) ((Release_t)VT(g_shfCtx.rt, VT_RELEASE))(g_shfCtx.rt);
    if (g_shfCtx.ds) ((Release_t)VT(g_shfCtx.ds, VT_RELEASE))(g_shfCtx.ds);
    if (g_shfCtx.ib) ((Release_t)VT(g_shfCtx.ib, VT_RELEASE))(g_shfCtx.ib);
    g_shfCtx.rt = g_shfCtx.ds = g_shfCtx.ib = NULL;
}
static int ShfMaskBody(void *dev, void *mask, DWORD tf, const Viewport8 *full, int soft)
{
    void *surf = NULL;
    int i, n, bad = 0, ok;
    const int marked = LanShadeOnly();  // v3.99.0 SHADE2
    if (!FxSave(dev, &g_shfCtx.sv, 0)) return 0;
    for (i = 0; i < 8; ++i)
        if (FAILED(((SpGetRS_t)VT(dev, SPV_GETRS))(dev, kShfRs[i], &g_shfCtx.rs[i]))) bad = 1;
    if (FAILED(((ShfGetIx_t)VT(dev, SHFV_GETIX))(dev, &g_shfCtx.ib, &g_shfCtx.base))) g_shfCtx.ib = NULL, bad = 1;
    if (FAILED(((GetSurf_t)VT(dev, VT_GETRT))(dev, &g_shfCtx.rt)) || !g_shfCtx.rt) g_shfCtx.rt = NULL, bad = 1;
    if (FAILED(((GetSurf_t)VT(dev, SHV_GETDS))(dev, &g_shfCtx.ds)) || !g_shfCtx.ds) g_shfCtx.ds = NULL, bad = 1;
    if (FAILED(((ShTexSurf_t)VT(mask, 15))(mask, 0, &surf)) || !surf) surf = NULL, bad = 1;
    g_shfCtx.saved = 1;
    for (i = 0; i < 4; ++i) ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, (DWORD)i, NULL);  // (the mask is drawn into)
    ok = !bad && SUCCEEDED(((ShSetRT_t)VT(dev, SHV_SETRT))(dev, surf, g_shfCtx.ds));
    for (n = 0; ok && n < g_shfN; ++n) {
        const ShfKept *const k = &g_shfK[n];
        const DWORD c = tf & 0xFFFFFFu, ka = ShfAlpha(tf >> 24, 1.0f - k->w, soft) << 24, kb = ShfAlpha(tf >> 24, k->w, soft) << 24;
        ((Viewport_t)VT(dev, FXV_SETVP))(dev, (Viewport8 *)full);
        if (marked) {  // v3.99.0 SHADE2: no clear, the marks stay
            if (!n) ok &= ShfMarksPlain(dev, full, 0x40);
            g_shfCtx.shadow = k->shadow, g_shfCtx.mtx = *(void **)(k->shadow + 4), *(void **)(k->shadow + 4) = (void *)k->bone;
            ok &= ShfTwoMarked(dev, k, full, tf, ka, kb);
            *(void **)(k->shadow + 4) = g_shfCtx.mtx, g_shfCtx.shadow = NULL;
            continue;
        }
        if (FAILED(((ShfClear_t)VT(dev, SHFV_CLEAR))(dev, 0, NULL, 4 /*STENCIL*/, 0, 0.0f, 0))) {  // v3.91.3: old counts would make a wrong shadow
            ok = 0;
            break;
        }
        g_shfCtx.shadow = k->shadow, g_shfCtx.mtx = *(void **)(k->shadow + 4), *(void **)(k->shadow + 4) = (void *)k->bone;
        if (k->a.src) {
            ShfDraw(dev, k, &k->a);
            ok &= ShfQuad(dev, full, 6 /*NOTEQUAL*/, 0x80, 0x7F, 3 /*REPLACE*/, 0, 0);
        }
        if (k->b.src) ShfDraw(dev, k, &k->b);
        *(void **)(k->shadow + 4) = g_shfCtx.mtx, g_shfCtx.shadow = NULL;
        // now: 0x80 + n under the old one, n elsewhere; n = the new one's count, 0 outside it, below 64 either way (the game's windings count down)
        if (k->a.src) ok &= ShfQuad(dev, full, 3 /*EQUAL*/, 0x80, 0xFF, 2 /*ZERO*/, ka ? 0xF : 0, ka | c);  // only the old one (and done with)
        if (k->a.src && k->b.src) ok &= ShfQuad(dev, full, 3, 0x80, 0xC0, 1, 0xF, tf) & ShfQuad(dev, full, 3, 0x40, 0xC0, 1, 0xF, tf);  // both: whole
        if (k->b.src && kb) ok &= ShfQuad(dev, full, 6 /*NOTEQUAL*/, 0, 0xFF, 1, 0xF, kb | c);  // the new one (MAX: nothing more under both)
    }
    if (LanShadeMarks() && ok)  // v3.99.0 SHADE2: the marked figures out of the mask (the game made it wherever the stencil is not 0; a pause's copy is taken from it)
        ok = ShfQuadW(dev, full, 3, 0x40, 0xC0, 1, 0xFF, 0, 8 /*alpha*/, 0) & ShfQuadW(dev, full, 3, 0x80, 0xC0, 1, 0xFF, 0, 8, 0);
    if (!LanShadeMarks() && (ok || n)) {  // (n: also after a refused quad: no mark stays behind)
        ((Viewport_t)VT(dev, FXV_SETVP))(dev, (Viewport8 *)full);
        if (FAILED(((ShfClear_t)VT(dev, SHFV_CLEAR))(dev, 0, NULL, 4, 0, 0.0f, 0))) ok = 0;
    }
    if (surf) ((Release_t)VT(surf, VT_RELEASE))(surf);
    return ok;
}
static void ShfMask(void *dev, DWORD type, UINT start, UINT count)  // 0x55FE43, before anything reads the mask
{
    void *mask = NULL;
    const void *const defl = *(const void *volatile *)SHF_DEFL, *const light = *(const void *volatile *)SHF_LIGHT;
    const float len = *(volatile float *)SHF_LEN;
    LARGE_INTEGER t0;
    FxSurfDesc8 d;
    DWORD tf = 0;
    int ok = 0;
    if (!g_shfN && !LanShadeMarks()) return;  // v3.99.0 SHADE2: + the marks
    if (!g_shfOff && ShCallOk(type, start, count) && SUCCEEDED(((SpGetRS_t)VT(dev, SPV_GETRS))(dev, 60 /*TEXTUREFACTOR*/, &tf))) {
        if (!(tf >> 24)) {  // no darkness here: nothing to see
            g_shfN = 0;
            return;
        }
        QueryPerformanceCounter(&t0);
        BgPush(BGC_SHADOW);
        memcpy(g_shfWork, (const void *)SHF_WORK, sizeof g_shfWork);
        g_shfIn = 1;
        __try {
            if (SUCCEEDED(((SpGetTex_t)VT(dev, SPV_GETTEX))(dev, 0, &mask)) && mask && mask == *(void *volatile *)0x12E7C40 &&
                SUCCEEDED(((ShTexDesc_t)VT(mask, 14))(mask, 0, &d))) {
                Viewport8 full;
                full.x = full.y = 0, full.w = d.w, full.h = d.h, full.minZ = 0.0f, full.maxZ = 1.0f;
                ok = ShfMaskBody(dev, mask, tf, &full, ShEdgeGet() == SH_SOFT && !g_shFailed);
            }
        } __except (LhFaultSeen(GetExceptionInformation(), "a shadow's light change, the mask")) {
            ok = 0;
        }
        __try {
            ShfBack(dev);
            if (mask) ((Release_t)VT(mask, VT_RELEASE))(mask);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            ok = 0;
        }
        g_shfIn = 0;
        memcpy((void *)SHF_WORK, g_shfWork, sizeof g_shfWork);
        *(const void *volatile *)SHF_DEFL = defl, *(const void *volatile *)SHF_LIGHT = light, *(volatile float *)SHF_LEN = len;
        BgPop();
        {
            const float ms = ShMsSince(&t0);
            if (g_shfN) ++g_shfSt.two, g_shfSt.ms += ms, g_shfSt.msMax = ms > g_shfSt.msMax ? ms : g_shfSt.msMax;
        }
    }
    g_shfN = 0;
    if (!ok) ShfDie("a changing shadow could not be drawn into the mask");
}
// ---------------------------------------------------------------- v3.99.0 SHADOW: floors marked as shade
// A floor polygon of the room can carry the mark 0x100 (0x561B40). The game then draws who stands on it without the lamps' light: bit 1 of the model's flags
// (0x55C3D0), set anew in every tick by the player's step (0x534AE0, the weapon in hand too), by Eileen's (0x441AE0, her weapon 0x4456C0) and by the
// monsters' floor tests (their flag 7). But ModelDrawShadow asks for the same bit (0x55C896), before it looks for a lamp, so the shadow is cut off at the
// mark's edge and comes back behind it: 2:02 between z -6750 and -6250, 22 rooms more. Here the bit is out while the shadow is built; the body keeps its
// look. The bit set for another reason (Eileen beyond a wall, a victim's copy, the scenes' figures) stays. Not in a cutscene and not with GapLight=0: the
// game's way. No question for Darkness or a vision here: what they do to a shadow (the lantern's 0x55C9DF, Thermal's ghosts, the filter over the picture)
// comes before or behind this and is the same beside the mark, so nothing jumps when one is switched. No site of its own: 0x52AF95 (screenfx.inc, hkThermShadow)
static BYTE *EchoPeWeapon(void);   // echo.inc
#define SHF_MARK 0x100
static int ShfShadeWho(const BYTE *task, const BYTE *model)  // 1 the player, 2 the weapon in hand, 3 Eileen, 4 her weapon, 5 a monster: dark because of the floor; 0 no
{   // v3.108.0 COMPANION: 4 = any weapon whose owner is the companion: Henry's (Playable Eileen v1.54.0) is an object of its own, not [0xFCE5B0]
    const BYTE *const her = *(const BYTE *const volatile *)(0x10A0F20 + 0x1B0), *eil = *(const BYTE *const volatile *)0xFCE6B4, *w;
    if (model == her) return 1;
    if (model == *(const BYTE *const volatile *)(0x10A0F20 + 0x340) || model == EchoPeWeapon()) return 2;
    w = eil && TaskSlotOk(eil) ? *(const BYTE *const *)(eil + 0x408) : NULL;
    if (w && (task == eil || task == *(const BYTE *const volatile *)0xFCE5B0 ||
              (*(const DWORD *)(task + 0x404) == 0x4456C0 && *(const BYTE *const *)(task + 0x408) == model && *(const BYTE *const *)(model + 0xF0) == w))) {
        const BYTE *const floor = *(const BYTE *const *)(w + 0x20C);
        if (task != eil) {  // (the weapon's work: the model first, its owner at +F0)
            if (*(const DWORD *)(task + 0x404) != 0x4456C0 || *(const BYTE *const *)(task + 0x408) != model || *(const BYTE *const *)(model + 0xF0) != w) return 0;
        } else if (*(const BYTE *const *)(w + 0x18) != model) return 0;
        return floor && *(const WORD *)(floor + 16 * floor[0xC] - 2) & SHF_MARK ? task == eil ? 3 : 4 : 0;
    }
    if (*(const short *)(task + 0x414) < 1 || *(const short *)(task + 0x414) >= 0x13 || (w = *(const BYTE *const *)(task + 0x408)) == NULL) return 0;  // 0x45B660
    return *(const DWORD *)(w + 0x5C) & 1u << 7 ? 5 : 0;  // 0x45B900
}
static int ShfShadeOn(void)
{
    const int phase = *(volatile int *)0xFD5C20;
    return g_shfOn && g_shfGapOn && !g_shfOff && (phase == 2 ? g_shfPhase : phase) != 1;
}
// v3.99.0 SHADE2: is this model, about to be drawn, one whose shadow ShfShadeDraw will keep? (lantern.inc LanMarkShade: it is marked, its shadow leaves it out)
static int LanWho(const BYTE *m);
static int ShfShadeMine(const BYTE *model)
{
    if ((*(const WORD *)(model + 0xE4) & 0x23) != 1 || !ShfShadeOn()) return 0;
    if (model == *(const BYTE *const volatile *)(0x10A0F20 + 0x1B0) || LanWho(model)) return 1;
    return model == g_shfDrawM && g_shfDrawT && ShfShadeWho(g_shfDrawT, model) != 0;
}
static int __cdecl ShfShadeDraw(const BYTE *task, BYTE *model)  // 1 = the figure's shadow was built here; 0 = the game's own call
{
    static DWORD s_room = 0xFFFFFFFFu;
    static volatile LONG s_q;
    WORD *const fl = (WORD *)(model + 0xE4);
    int who = 0;
    if ((*fl & 0x23) != 1) return 0;  // (2: no shadow; 0x20: dimmed)
    __try {
        if (task && ShfShadeOn() && LanShadeOk() /* v3.99.0 SHADE2 */) who = ShfShadeWho(task, model);
    } __except (LhFaultSeen(GetExceptionInformation(), "a figure on a floor in the shade")) {
        ShfDie("a fault while a figure's floor was looked at");
        who = 0;
    }
    if (!who) return 0;
    if (who == 1) {
        const DWORD room = *(volatile DWORD *)0xFD5A90 << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF);
        const float *const at = (const float *)0x10A0F60;
        if (room != s_room && LogQuota(&s_q, 40))
            LogV("shadows: room %lX:%02lX: at %.0f %.0f %.0f the floor is marked as shade (the game drops the shadow there): it is kept", room >> 16, room & 0xFFFF, at[0], at[1], at[2]);
        s_room = room;
    }
    *fl &= ~1;
    __try {
        ((void(__cdecl *)(void *))g_fnShadow)(model);
    } __finally {  // v3.99.0 REVIEW (399-F1): also when the shadow's own code faults and somebody above goes on: the body keeps its look
        *fl |= 1;
    }
    return 1;
}
static void ShfFrameEnd(void)  // every picture (ShFrameEnd): one that shows the world moving counts, a paused one does not
{
    if (*(volatile int *)0xFD5C20 == 2) g_shfHeld = 1;
    else ++g_shfTick;
}
static void ShfInstall(void)  // after the composite's hook is in
{
    int k;
    g_shfMs = GetPrivateProfileIntA("Shadows", "LightFade", SHF_MS_DEF, g_iniPath);
    if (g_shfMs < 0) g_shfMs = 0;
    if (g_shfMs > SHF_MS_MAX) g_shfMs = SHF_MS_MAX;
    g_shfGapOn = GetPrivateProfileIntA("Shadows", "GapLight", 1, g_iniPath) != 0;  // v3.95.1 VANISH
    if (!g_shfMs) Log("shadows: [Shadows] LightFade=0: a shadow jumps when its light changes (the game's way)");
    if (!g_shfGapOn) Log("shadows: [Shadows] GapLight=0: no shadow where no lamp of the room reaches (the game's way)");
    if (!g_shfMs && !g_shfGapOn) return;
    for (k = 0; k < (int)(sizeof kShfUse / sizeof kShfUse[0]) && SiteOk(&kShfUse[k]); ++k) {}
    if (k < (int)(sizeof kShfUse / sizeof kShfUse[0]) || !SiteOk(&kShfSite)) {
        LogAnomaly("shadows", "the volume code at %08lX is not the game's (another mod?): a shadow jumps when its light changes, and is gone where no lamp reaches",
                   k < (int)(sizeof kShfUse / sizeof kShfUse[0]) ? kShfUse[k].va : kShfSite.va);
        return;
    }
    if (!PokeBranch(kShfSite.va, 0xE9, (const void *)hkShfVolume, 6)) {
        LogAnomaly("shadows", "%08lX could not be written: a shadow jumps when its light changes, and is gone where no lamp reaches", kShfSite.va);
        return;
    }
    g_shfOn = 1;
    if (g_shfGapOn) Log("shadows: where no lamp of the room reaches a figure, the nearest one throws its shadow (hook 00424E80)");
    if (g_shfGapOn) Log("shadows: on a floor marked as shade a figure keeps its shadow (at the call 0052AF95, if the Thermal hooks are in)");  // v3.99.0 SHADOW
    if (g_shfMs) Log("shadows: when a figure's shadow gets another light, the old shadow fades out and the new one in over %d ms (hook 00424E80)", g_shfMs);
}
