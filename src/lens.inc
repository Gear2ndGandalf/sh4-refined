// ================================================================ v3.93 LENS: the Lens Effect, the host
// [ScreenEffects] LensEffect (Off, Rain, Frost, Breath, Cracks) and LensStrength (Low, Medium, High): the rows are fxrows.inc's (Effects >
// Film Grain, the floating menu's Picture page), the contract and every pure part lens_sim.h's. One effect at a time, on the glass in front
// of the picture, together with any film grain and without the game's Film Grain switch.
//   LensFrame   (screenfx.inc FxSceneFrame, after the grain and the clean grabs, before bloom and the filter): steps and draws. The clean
//               grabs (F7, a pause's picture for the Effects pages) come first, so no page draws a second lens over a baked one.
//   LensOver    (where SkSceneDraw draws: over the filtered picture): the warm parts of an effect under Thermal Vision.
//   LensPreview (screenfx.inc FxBackdropFilter): the Effects pages' preview, a state of its own, driven by LensDemo.
// In play and, with Cut-scenes On, in cutscenes. Never in Spirit Vision. Rain also not under Memo Sketch (as since v3.83: its drops would
// become ink specks). A fault, a missing texture or a failed copy: no effect, one log line, the picture stays.
// Included by screenfx.inc after rain.inc.
#include "lens_sim.h"
#define LENS_TEX 6          // LensTexture's slots (each effect has its own six)
#define LENS_COPIES_MAX 2   // frame copies one draw may take

typedef struct { int kind, drawn; LONG frame;  // drawn: this frame's draw went through (review 393-1: only then LensOver)
                 LONGLONG clk; DWORD room; float demo; LensDrive d; LensFeel feel; } LensState;
static LensState g_lns[2];                   // 0 play, 1 the preview (and the floating menu's sample)
static int g_lnsCur;                         // the effect whose functions run now (LensTexture's owner)
static void *g_lnsTex[LENS_N][LENS_TEX], *g_lnsTexDev;
static BYTE g_lnsTexBad[LENS_N][LENS_TEX], g_lnsDead[LENS_N], g_lnsSaid[LENS_N];
static int g_lnsCopies, g_lnsMenuDemo;
static volatile LONG g_lnsQ;
static int GvEdgesOk(void);  // screenfx.inc (below)

// ---- the services for the effects
// slot 0 .. 5 of the running effect. argb = w * h texels, read only while the texture is not there yet (NULL then: only asks, NULL back).
// MANAGED: it survives a device reset; a new device makes it again. A failed one is not tried again on this device.
static void *LensTexture(void *dev, int slot, int w, int h, const DWORD *argb)
{
    struct { int pitch; BYTE *bits; } lr;
    void *tex = NULL;
    int y;
    if ((unsigned)slot >= LENS_TEX || !dev) return NULL;
    if (dev != g_lnsTexDev) g_lnsTexDev = dev, memset(g_lnsTex, 0, sizeof g_lnsTex), memset(g_lnsTexBad, 0, sizeof g_lnsTexBad);  // (they went with their device, as every texture of ours: screenfx.inc FxDeviceCheck)
    if (g_lnsTex[g_lnsCur][slot]) return g_lnsTex[g_lnsCur][slot];
    if (g_lnsTexBad[g_lnsCur][slot] || !argb || w < 1 || h < 1) return NULL;
    if (SUCCEEDED(((SpCreateTex_t)VT(dev, SPV_CREATETEX))(dev, w, h, 1, 0, 21 /*A8R8G8B8*/, 1 /*MANAGED*/, &tex)) && tex) {
        if (SUCCEEDED(((SpLock_t)VT(tex, 16))(tex, 0, &lr, NULL, 0))) {
            for (y = 0; y < h; ++y) memcpy(lr.bits + y * lr.pitch, argb + (size_t)y * w, (size_t)w * 4);
            ((SpUnlock_t)VT(tex, 17))(tex, 0);
            return g_lnsTex[g_lnsCur][slot] = tex;
        }
        ((Release_t)VT(tex, VT_RELEASE))(tex);
    }
    g_lnsTexBad[g_lnsCur][slot] = 1;
    if (LogQuota(&g_lnsQ, 20)) Log("lens: %s: a %d x %d texture could not be made: no Lens Effect", kLensName[g_lnsCur], w, h);
    return NULL;
}
// the frame copy (the texture RnCopy gave) again, with what the effect has drawn so far
static int LensRecopy(void *dev)
{
    void *tex;
    RnFlush2(dev), RnFlush1(dev);
    if (g_lnsCopies >= LENS_COPIES_MAX) return 0;
    return RnCopy(dev, &tex);
}

// ---- Rain (rain.inc), the first row: as strong at Medium as the Grain Type Rain was at the game's usual grain (48 of 255)
#define LENS_RAIN_LEVEL (48.0f / 255.0f)
static int LensRainReady(void *dev) { return FxTexture(dev, FXX_DROP) && FxTexture(dev, FXX_TRAIL) && FxTexture(dev, FXX_STREAK); }
static void LensRainReset(int preview) { g_rnInit[preview ? 1 : 0] = 0; }
static void LensRainStep(const LensDrive *d) { FxRainStep(d->preview ? 1 : 0, d->dt, d->w, d->h, LENS_RAIN_LEVEL * d->strength); }
static void LensRainDraw(void *dev, const LensDrive *d) { FxRainDraw(dev, d->preview ? 1 : 0, LENS_RAIN_LEVEL * d->strength, d->w, d->h); }
static const LensFx kLensRain = { LensRainReady, LensRainReset, LensRainStep, LensRainDraw, NULL };

#include "lens_frost.inc"
#include "lens_breath.inc"
#include "lens_cracks.inc"
static const LensFx *kLensFx[LENS_N] = { NULL, &kLensRain, &kLensFrost, &kLensBreath, &kLensCracks };

// ---- the player: health and place out of the slot of whoever is played (Henry, Playable Eileen; a later being that keeps its health
// elsewhere: here). 0 = nothing read: healthy, standing
static int LensPlayer(float *x, float *z, float *hp, float *mx)
{
    static int s_off;
    *x = *z = *hp = *mx = 0.0f;
    if (s_off) return 0;
    __try {
        *hp = *(volatile const float *)0x10A0F28, *mx = *(volatile const float *)0x10A0F4C;  // (as Red Remains' heartbeat)
        *x = *(volatile const float *)0x10A0F60, *z = *(volatile const float *)0x10A0F68;
        return 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        s_off = 1, *x = *z = *hp = *mx = 0.0f;
        Log("lens: the player's health and place could not be read: the Lens Effect does not follow them this session");
        return 0;
    }
}

// the effect to draw now under filter f (0: none)
static int LensKind(int f)
{
    const int k = FxrGet(FXR_LENS);
    if (k <= LENS_OFF || k >= LENS_N || g_lnsDead[k] || !kLensFx[k]->ready) return 0;
    if (f == FXF_GHOST && GvEdgesOk()) return 0;           // Spirit Vision: a world of edges, no glass
    if (k == LENS_RAIN && f == FXF_SKETCH && GvEdgesOk()) return 0;  // Memo Sketch: as v3.83 (GvNoiseOff)
    return k;
}
static void LensFault(int k)
{
    g_lnsDead[k] = 1;
    g_rnN1 = g_rnN2 = 0;
    LogAnomaly("lens", "%s faulted: off until the game is started again", kLensName[k]);
}
// state p: this frame's drive, the step, the draw
static void LensRun(void *dev, int p, int k, int f)
{
    LensState *const s = &g_lns[p];
    const LensFx *const fx = kLensFx[k];
    const LONGLONG clk = FxClock();
    const DWORD room = *(volatile DWORD *)0xFD5A90 << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF);
    const int cont = s->kind == k && g_fxFrame == s->frame + 1;
    float dt = cont ? (float)((double)(clk - s->clk) / (double)g_fxQf.QuadPart) : 0.0f;
    float x, z, hp, mx;
    FxSaved sv;
    s->clk = clk, s->frame = g_fxFrame, s->drawn = 0;
    if (!(dt > 0.0f)) dt = 0.0f;
    if (dt > LENS_DT_MAX) dt = LENS_DT_MAX;
    if (!p && MfStands()) dt = 0.0f;  // the floating menu's living picture: the world stands, the glass too
    g_lnsCur = k;
    __try {
        if (!fx->ready(dev)) return;
        // empty at the start: switched on, another room (rain falls on through a door), a new device; the preview each time a page opens
        if (s->kind != k || (p ? !cont : room != s->room && k != LENS_RAIN)) {
            fx->reset(p);
            s->d.secs = s->demo = 0.0f;
            if (s->kind != k || p) LensFeelReset(&s->feel);
        }
        s->kind = k, s->room = room;
        s->d.strength = kLensStrength[FxrGet(FXR_LENSSTR)], s->d.filter = f, s->d.preview = p;
        s->d.w = FxW(), s->d.h = FxH(), s->d.unit = s->d.h / 720.0f;
        if (p) {
            s->demo = fmodf(s->demo + dt, LENS_DEMO_S);
            dt *= LensDemo(k, s->demo, &s->d.hurt, &s->d.run);
            if (dt > LENS_DT_MAX) dt = LENS_DT_MAX;
        } else {
            LensPlayer(&x, &z, &hp, &mx);
            LensFeelStep(&s->feel, x, z, hp, mx, dt);
            s->d.hurt = s->feel.hurt, s->d.run = s->feel.run;
        }
        s->d.dt = dt, s->d.secs += dt;
        fx->step(&s->d);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        LensFault(k);
        return;
    }
    if (!FxSave(dev, &sv, 0)) return;
    __try {
        FxBase(dev);
        FxOverlayStates(dev);
        g_fxNCol = 0;  // (Grain Colour is the grain's)
        g_rnUnit = s->d.unit, g_rnDraws = g_lnsCopies = g_rnN1 = g_rnN2 = 0;
        fx->draw(dev, &s->d);
        RnFlush2(dev), RnFlush1(dev);  // (nothing left when the effect flushed, as it must before it changes a state)
        s->drawn = 1;
        if (!g_lnsSaid[k] && g_rnDraws) {  // v3.99.0 LENS: the first that shows something (the glass starts empty: it always said 0 draw calls)
            g_lnsSaid[k] = 1;
            Log("lens: %s, strength %s: its first frame (%d draw calls, %d frame copies)", kLensName[k], kLensStrName[FxrGet(FXR_LENSSTR)], g_rnDraws, g_lnsCopies);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        LensFault(k);
    }
    FxRestore(dev, &sv);
}
static int LensGate(void)
{
    const int phase = *(volatile int *)0xFD5C20;
    if (!g_fxOn || !g_spInstalled || !FxGameplay() || FxEndScreen()) return 0;
    return phase == 0 || (phase == 1 && !FxCutOff());  // (a pause shows its picture: the lens is in it)
}
static int LensFilterNow(void) { return g_fx[FX_FILTER] > 0 && FxSceneGate() ? (int)g_fx[FX_FILTER] : 0; }
static void LensFrame(void)
{
    void *dev = DEV;
    int k, f;
    if (!MfOpen()) g_lnsMenuDemo = 0;
    if (!dev || FxrGet(FXR_LENS) == LENS_OFF) { g_lns[0].kind = g_lns[1].kind = 0; return; }
    if (!LensGate() || !FxOnBackBuffer(dev)) return;
    f = LensFilterNow(), k = LensKind(f);
    // changed in the floating menu over the standing world: the sample shows what it does (an empty state that stands would show nothing)
    if (k) LensRun(dev, g_lnsMenuDemo && MfStands() ? 1 : 0, k, f);
}
static void LensOver(int p)  // p < 0: the scene; else the preview
{
    void *dev = DEV;
    LensState *const s = &g_lns[p >= 0 ? 1 : g_lns[0].frame == g_fxFrame ? 0 : 1];
    const int k = s->kind;
    FxSaved sv;
    if (!dev || s->frame != g_fxFrame || !s->drawn || k <= 0 || g_lnsDead[k] || s->d.filter != FXF_THERMAL || !kLensFx[k]->over) return;
    if (!FxOnBackBuffer(dev) || !FxSave(dev, &sv, 0)) return;
    g_lnsCur = k;
    __try {
        FxBase(dev);
        FxOverlayStates(dev);
        g_rnUnit = s->d.unit, g_lnsCopies = g_rnN1 = g_rnN2 = 0;
        kLensFx[k]->over(dev, &s->d);
        RnFlush2(dev), RnFlush1(dev);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        LensFault(k);
    }
    FxRestore(dev, &sv);
}
static void LensPreview(int f)  // f = the filter the page shows (0: none)
{
    void *dev = DEV;
    const int k = LensKind(f);
    if (k && dev && g_fxOn && FxOnBackBuffer(dev)) LensRun(dev, 1, k, f);
}
static void LensRowSet(void)  // fxrows.inc: a row was changed
{
    if (MfOpen()) g_lnsMenuDemo = 1;
}
static void LensBeforeReset(void) { g_lns[0].kind = g_lns[1].kind = 0; }  // dof.inc DofBeforeReset: the glass starts empty again (the textures stay)
