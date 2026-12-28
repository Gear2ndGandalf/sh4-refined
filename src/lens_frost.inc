// ================================================================ v3.93 FROST Lens Effect Frost: the draw
// The simulation, the plan of the plumes and the two textures are lens_frost_sim.h (pure C). This file is the table row the lens host
// (lens.inc) calls. Per frame: one frame copy (LensRecopy), then two layers of triangles, both in ONE pass each:
//   stage 0 = the frame copy, shifted, x diffuse grey x 2;  stage 1 = + (ice texel - 0.5): the light and relief of the ice;
//   blended by ice alpha x vertex alpha. No shader. The draft needed three passes (refraction, 2x modulate, additive) for this look.
// The textures (slot 0 = the plume atlas 1024 x 1024, slot 1 = the ice film 512 x 512) are made on first use, a few ms a frame, while
// the ice is still too thin to be seen. Special filters: Thermal = only darkens (cold); Night Vision / Night Mono / Infrared = a little
// brighter; Spirit Vision = not drawn; every other filter lies over it as over the scene.
#include "lens_frost_sim.h"

#define LFR_SLOT_ATLAS 0
#define LFR_SLOT_FILM  1
#define LFR_BUILD_MS   3.0    // no new slice in this frame after so many ms
#ifndef LFR_FRAMETEX
#define LFR_FRAMETEX() (*(void *volatile *)0x13DC3A0)  // the frame-copy texture LensRecopy fills (the test has its own)
#endif

static LfrState g_lfr[2];     // 0 gameplay, 1 the Options page's preview
static unsigned g_lfrSeed;
static LfrBuild *g_lfrBuild;  // only while the textures are being made
static void *g_lfrDev, *g_lfrAtlas, *g_lfrFilm;
static int g_lfrFailed;
static double g_lfrMsMax, g_lfrMsSum;  // what the making cost the game thread (worst frame, all)
static int g_lfrMsFrames;

static double LfrMs(void)
{
    LARGE_INTEGER c, f;
    QueryPerformanceCounter(&c), QueryPerformanceFrequency(&f);
    return 1000.0 * (double)c.QuadPart / (double)f.QuadPart;
}
static void LfrDropBuild(void)
{
    if (g_lfrBuild) HeapFree(GetProcessHeap(), 0, g_lfrBuild);
    g_lfrBuild = NULL;
}
static void LfrDevice(void *dev)  // a new device: the old textures went with the old one
{
    if (dev != g_lfrDev) g_lfrDev = dev, g_lfrAtlas = g_lfrFilm = NULL, g_lfrFailed = 0;
}
// goes on with the textures (once a frame, from the draw); 1 = both are there
static int LfrTextures(void *dev)
{
    double t0, ms;
    LfrDevice(dev);
    if (g_lfrAtlas && g_lfrFilm) return 1;
    if (g_lfrFailed || !dev) return 0;
    t0 = LfrMs();
    if (!g_lfrBuild) g_lfrBuild = (LfrBuild *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof *g_lfrBuild), g_lfrMsMax = g_lfrMsSum = 0.0, g_lfrMsFrames = 0;
    if (g_lfrBuild) {
        int done = g_lfrBuild->slice >= LFR_SLICES;
        if (done) {  // everything was drawn in the frames before: this frame only hands it over
            g_lfrAtlas = LensTexture(dev, LFR_SLOT_ATLAS, LFR_AW, LFR_AH, (const DWORD *)g_lfrBuild->atlas);
            if (g_lfrAtlas) g_lfrFilm = LensTexture(dev, LFR_SLOT_FILM, LFR_FW, LFR_FW, (const DWORD *)g_lfrBuild->film);
            LfrDropBuild();
        } else {
            while (!LfrBuildSlice(g_lfrBuild) && LfrMs() - t0 < LFR_BUILD_MS) ;
        }
        ms = LfrMs() - t0, g_lfrMsSum += ms, ++g_lfrMsFrames;
        if (ms > g_lfrMsMax) g_lfrMsMax = ms;
        if (!done) return 0;
        if (g_lfrAtlas && g_lfrFilm) {
            Log("lens effect: Frost: textures ready (%.1f ms over %d frames, at most %.1f ms in one)", g_lfrMsSum, g_lfrMsFrames, g_lfrMsMax);
            return 1;
        }
    }
    g_lfrAtlas = g_lfrFilm = NULL, g_lfrFailed = 1;
    Log("lens effect: Frost: its textures could not be made: not drawn (logged once)");
    return 0;
}
static int LensFrostReady(void *dev)  // 1 also while the draw is still making the textures (the ice starts at nothing); 0 = they failed
{
    LfrDevice(dev);
    return dev && !g_lfrFailed;
}
static void LensFrostReset(int preview)
{
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    LfrReset(&g_lfr[preview ? 1 : 0], LfrHash((unsigned)c.LowPart ^ ++g_lfrSeed * 0x9E3779B9u));
}
static void LensFrostStep(const LensDrive *d)
{
    LfrAdvance(&g_lfr[d->preview ? 1 : 0], d->dt, d->run, d->h > 1.0f ? 720.0f * d->w / d->h : 1280.0f);
}

typedef struct { void *dev; float unit; int dim; } LfrCtx;  // v3.99.0 LENS: dim = Thermal without a frame copy
static void LfrPush(void *ctx, const LfrQuad *q)
{
    static const int kIdx[6] = { 0, 1, 2, 1, 3, 2 };  // as RnPush2
    const LfrCtx *c = (const LfrCtx *)ctx;
    const float ku = c->unit / g_rnTw, kv = c->unit / g_rnTh;
    const DWORD grey = (DWORD)(q->c * 255.0f + 0.5f) * 0x010101u;
    float x[4], y[4], fu[4], fv[4];
    DWORD col[4];
    int i;
    for (i = 0; i < 4; ++i) {
        x[i] = q->x[i] * c->unit, y[i] = q->y[i] * c->unit;
        fu[i] = q->sx[i] * ku, fv[i] = q->sy[i] * kv;
        col[i] = (DWORD)(q->a[i] * (c->dim ? 1.0f - 2.0f * q->c : 1.0f) * 255.0f + 0.5f) << 24 | grey;
    }
    RnPush2(c->dev, x, y, fu, fv, q->u, q->v, col[0]);
    for (i = 0; i < 6; ++i) g_rnV2[g_rnN2 - 6 + i].c = col[kIdx[i]];  // RnPush2 takes one colour: the alpha per corner
}
static void LensFrostDraw(void *dev, const LensDrive *d)
{
    const LfrState *s = &g_lfr[d->preview ? 1 : 0];
    const int look = d->filter == FXF_THERMAL ? LFR_LOOK_DARK : d->filter == FXF_NV || d->filter == FXF_NVMONO || d->filter == FXF_IRFILM ? LFR_LOOK_NIGHT : LFR_LOOK_NONE;
    LfrCtx c;
    void *frame = NULL;
    int part;
    if (d->filter == FXF_GHOST || !LfrTextures(dev) || !s->planned || s->g <= 0.0f || !(d->unit > 0.0f)) return;
    if (LensRecopy(dev)) frame = LFR_FRAMETEX();
    if (g_rnTw < 1.0f || g_rnTh < 1.0f) frame = NULL, g_rnTw = d->w, g_rnTh = d->h;
    // v3.99.0 LENS: Thermal without the copy (was: no ice): the picture x (1 - alpha x (1 - 2 grey)), as dark as with it, only not bent
    c.dev = dev, c.unit = d->unit, c.dim = !frame && look == LFR_LOOK_DARK;
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x244);  // FVF XYZRHW | DIFFUSE | TEX2
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 27 /*ALPHABLENDENABLE*/, 1);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 19 /*SRCBLEND*/, c.dim ? 1 /*ZERO*/ : 5 /*SRCALPHA*/);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 20 /*DESTBLEND*/, frame || c.dim ? 6 /*INVSRCALPHA*/ : 2 /*ONE: no copy = the ice's light only*/);
    FxSampler(dev, frame, 0, 0);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, frame ? 5 /*MODULATE2X*/ : 3 /*SELECTARG2*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 2 /*TEXTURE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 3 /*COLORARG2*/, 0 /*DIFFUSE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 0 /*DIFFUSE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 1 /*COLOROP*/, !frame ? 10 /*SUBTRACT: texel - 0.5*/ : look == LFR_LOOK_DARK ? 3 /*SELECTARG2*/ : 8 /*ADDSIGNED*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 2 /*COLORARG1*/, 2 /*TEXTURE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 3 /*COLORARG2*/, 1 /*CURRENT*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 4 /*ALPHAOP*/, 4 /*MODULATE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 5 /*ALPHAARG1*/, 2 /*TEXTURE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 6 /*ALPHAARG2*/, 1 /*CURRENT*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 11 /*TEXCOORDINDEX*/, 1);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 16 /*MAGFILTER*/, 2 /*LINEAR*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 17 /*MINFILTER*/, 2);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 2, 1 /*COLOROP*/, 1 /*DISABLE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 2, 4 /*ALPHAOP*/, 1 /*DISABLE*/);
    for (part = 0; part < 2; ++part) {
        ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 1, part ? g_lfrAtlas : g_lfrFilm);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 13 /*ADDRESSU*/, part ? 3 /*CLAMP*/ : 1 /*WRAP: the film is a tile*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 14 /*ADDRESSV*/, part ? 3 : 1);
        LfrWalk(s, part, look, d->strength, d->unit, LfrPush, &c);
        RnFlush2(dev);
    }
    ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 1, NULL);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 1 /*COLOROP*/, 1 /*DISABLE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 4 /*ALPHAOP*/, 1 /*DISABLE*/);
}
static const LensFx kLensFrost = { LensFrostReady, LensFrostReset, LensFrostStep, LensFrostDraw, NULL };  // (cold: nothing glows over Thermal)
