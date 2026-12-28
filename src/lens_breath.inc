// ================================================================ v3.93 LENS (BREATH): breath on the glass, the draw
// staging/v393in/PLAN_393.md, unit BREATH. The simulation, the mesh and the atlas are lens_breath_sim.h; this file draws
// them with Rain's helpers (rain.inc) and is one row of the host's effect table (kLensBreath; LensDrive / LensFx: lens_sim.h).
// One texture, no shader, at most 2 frame copies. Per frame, inside the host's FxSave / FxRestore:
//   1. a frame copy; 4 shifted samples of it, shaped by the fog's alpha (the blur);
//   2. a second copy (of the blurred picture); 3 wider samples of that, a little darker (the veil), then the fine drops and
//      the drops that stay, which show the picture behind them upside down;
//   3. 2x modulate: the grain of the fog, the drops' shaded rims, the bright lips of the wiped runs;
//   4. additive: the fog's grey light and the drops' glints.
// v3.99.0 LENS: no frame copy: 3. and 4. alone (fog, drops and glints that do not bend the picture), never nothing.
// Under Thermal Vision the fog adds next to no light (the ramp would only turn it a paler blue); the warm breath is drawn
// after the filter (LbOver). Spirit Vision: nothing.
#include "lens_breath_sim.h"

#define LB_SLOT 0  // LensTexture's slot (this effect's only one)

static LbState g_lbState[2];                 // 0 gameplay, 1 the Options page's preview
static LbFrame g_lbFrame;
static DWORD g_lbPx[LB_AW * LB_AH];          // the atlas; kept: LensTexture may make its texture again after a device loss
static int g_lbParts;                        // parts of the atlas made (one a frame: LbReady)
static float g_lbU, g_lbK;                   // px per 720-line px; the filter's share of the added light

static int LbReady(void *dev)
{
    static int s_failed;
    if (g_lbParts < LB_BUILD_N) {
        LbAtlasPart((LbU32 *)g_lbPx, g_lbParts++);
        return 0;
    }
    if (LensTexture(dev, LB_SLOT, LB_AW, LB_AH, g_lbPx)) return 1;
    if (!s_failed++) Log("lens effect: Breath: no texture: not drawn (logged once)");
    return 0;
}
static void LbLensReset(int preview) { LbReset(&g_lbState[preview ? 1 : 0]); }
static void LbLensStep(const LensDrive *d) { LbAdvance(&g_lbState[d->preview ? 1 : 0], d->dt, d->hurt, d->run); }

// a quad through Rain's arrays with a colour of its own at each corner (RnPush1/2 take one: the last 6 vertices are recoloured)
static void LbCorners1(void *dev, const float x[4], const float y[4], const float u[4], const float v[4], const DWORD c[4])
{
    static const int kIdx[6] = { 0, 1, 2, 1, 3, 2 };
    int i;
    RnPush1(dev, x, y, u, v, 0);
    for (i = 0; i < 6; ++i) g_rnV1[g_rnN1 - 6 + i].c = c[kIdx[i]];
}
static void LbCorners2(void *dev, const float x[4], const float y[4], const float u0[4], const float v0[4], const float u[4],
                       const float v[4], const DWORD c[4])
{
    static const int kIdx[6] = { 0, 1, 2, 1, 3, 2 };
    int i;
    RnPush2(dev, x, y, u0, v0, u, v, 0);
    for (i = 0; i < 6; ++i) g_rnV2[g_rnN2 - 6 + i].c = c[kIdx[i]];
}
static DWORD LbRgb(float r, float g, float b, float a)
{
    return (DWORD)(FxSat(a) * 255.0f + 0.5f) << 24 | (DWORD)(FxSat(r) * 255.0f + 0.5f) << 16 | (DWORD)(FxSat(g) * 255.0f + 0.5f) << 8 |
           (DWORD)(FxSat(b) * 255.0f + 0.5f);
}

enum { LBL_BLUR, LBL_VEIL, LBL_FOG_MOD, LBL_FOG_ADD, LBL_DOT_REFR, LBL_DOT_MOD, LBL_DOT_ADD, LBL_WARM };
// one layer of the mesh; ox, oy = where the frame copy is sampled (720-line px beside the place), k = the layer's share
static void LbMesh(void *dev, const LbFrame *f, int layer, float ox, float oy, float k)
{
    const int dots = layer == LBL_DOT_REFR || layer == LBL_DOT_MOD || layer == LBL_DOT_ADD;
    int i, j, m;
    for (j = 0; j < LB_NY; ++j)
        for (i = 0; i < f->nx; ++i) {
            float x[4], y[4], u[4], v[4], fu[4], fv[4], a[4], top = 0.0f, du = 0.0f, dv = 0.0f;
            DWORD c[4];
            for (m = 0; m < 4; ++m) {
                a[m] = (dots ? f->rim : f->a)[j + (m >> 1)][i + (m & 1)];
                if (a[m] > top) top = a[m];
            }
            if (top <= 0.012f) continue;
            if (dots) LbDotCell(i, j, &du, &dv);
            for (m = 0; m < 4; ++m) {
                const float px = (float)(i + (m & 1)) * LB_CELL, py = (float)(j + (m >> 1)) * LB_CELL;
                float q = a[m];
                x[m] = px * g_lbU, y[m] = (LB_Y0 + py) * g_lbU;
                if (dots) u[m] = (du + (float)((m & 1) * LB_DOT_C)) / LB_AW, v[m] = (dv + (float)((m >> 1) * LB_DOT_C)) / LB_AH;
                else {
                    const float tv = py / LB_TEXEL;
                    u[m] = (px / LB_TEXEL + 0.5f) / LB_AW, v[m] = (tv < LB_FOG_H - 1.0f ? tv + 0.5f : LB_FOG_H - 0.5f) / LB_AH;
                }
                fu[m] = (px + ox) * g_lbU / g_rnTw, fv[m] = (LB_Y0 + py + oy) * g_lbU / g_rnTh;
                switch (layer) {
                case LBL_BLUR: c[m] = LbRgb(1.0f, 1.0f, 1.0f, FxSat(q * 1.25f) * k); break;
                case LBL_VEIL: c[m] = LbRgb(0.75f, 0.76f, 0.78f, FxSat(q * 1.05f) * k); break;
                case LBL_DOT_REFR: c[m] = LbRgb(0.9f, 0.9f, 0.9f, q); break;
                case LBL_FOG_MOD: case LBL_DOT_MOD: c[m] = FxAlpha(q); break;
                case LBL_FOG_ADD: c[m] = LbRgb(0.160f * k * q, 0.171f * k * q, 0.180f * k * q, 1.0f); break;
                case LBL_DOT_ADD: c[m] = LbRgb(0.130f * k * q, 0.140f * k * q, 0.147f * k * q, 1.0f); break;
                default: {  // LBL_WARM: deep red at the edge, orange where it is dense
                    const float w = powf(q, 2.4f) * k;
                    c[m] = LbRgb(0.30f * q * k + 0.34f * w, 0.02f * q * k + 0.17f * w, 0.0f, 1.0f);
                    break;
                }
                }
            }
            if (layer == LBL_BLUR || layer == LBL_VEIL || layer == LBL_DOT_REFR) LbCorners2(dev, x, y, fu, fv, u, v, c);
            else LbCorners1(dev, x, y, u, v, c);
        }
}
static void LbDrops(void *dev, const LbFrame *f, int pass)  // pass 0 refraction, 1 modulate, 2 the glints
{
    int i, m;
    for (i = 0; i < f->beads; ++i) {
        const float a = f->bead[i].a, r = f->bead[i].r * (pass == 2 ? 0.5f : 1.0f);
        const float cx = f->bead[i].x - (pass == 2 ? 0.2f * f->bead[i].r : 0.0f), cy = f->bead[i].y - (pass == 2 ? 0.2f * f->bead[i].r : 0.0f);
        float x[4], y[4], u[4], v[4], fu[4], fv[4], u0, v0;
        LbCell(pass == 2 ? 3 : f->bead[i].cell, &u0, &v0);
        for (m = 0; m < 4; ++m) {
            const float qx = (m & 1) ? 1.0f : -1.0f, qy = (m & 2) ? 1.0f : -1.0f;
            x[m] = (cx + qx * r) * g_lbU, y[m] = (cy + qy * r) * g_lbU;
            u[m] = (u0 + ((m & 1) ? 59.5f : 0.5f)) / LB_AW, v[m] = (v0 + ((m & 2) ? 59.5f : 0.5f)) / LB_AH;
            fu[m] = (cx - qx * r * 3.2f) * g_lbU / g_rnTw, fv[m] = (cy - qy * r * 3.2f - 4.0f) * g_lbU / g_rnTh;
        }
        if (pass == 0) RnPush2(dev, x, y, fu, fv, u, v, LbRgb(0.95f, 0.95f, 0.95f, a));
        else if (pass == 1) RnPush1(dev, x, y, u, v, FxAlpha(a));
        else RnPush1(dev, x, y, u, v, LbRgb(0.20f * g_lbK * a, 0.20f * g_lbK * a, 0.20f * g_lbK * a, 1.0f));
    }
}
static void LbRefrStates(void *dev, void *frame, void *atlas)  // = FxRainDraw's: the frame copy x diffuse, alpha = atlas x diffuse
{
    static const DWORD kTss[][3] = {
        { 0, 1 /*COLOROP*/, 4 /*MODULATE*/ }, { 0, 2 /*COLORARG1*/, 2 /*TEXTURE*/ }, { 0, 3 /*COLORARG2*/, 0 /*DIFFUSE*/ },
        { 0, 4 /*ALPHAOP*/, 2 /*SELECTARG1*/ }, { 0, 5 /*ALPHAARG1*/, 0 /*DIFFUSE*/ },
        { 1, 1, 2 /*SELECTARG1*/ }, { 1, 2, 1 /*CURRENT*/ }, { 1, 4, 4 /*MODULATE*/ }, { 1, 5, 2 /*TEXTURE*/ }, { 1, 6 /*ALPHAARG2*/, 1 /*CURRENT*/ },
        { 1, 11 /*TEXCOORDINDEX*/, 1 }, { 1, 13 /*ADDRESSU*/, 3 /*CLAMP*/ }, { 1, 14 /*ADDRESSV*/, 3 }, { 1, 16 /*MAGFILTER*/, 2 /*LINEAR*/ },
        { 1, 17 /*MINFILTER*/, 2 }, { 2, 1, 1 /*DISABLE*/ }, { 2, 4, 1 /*DISABLE*/ } };
    int i;
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x244);  // FVF XYZRHW | DIFFUSE | TEX2
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 27 /*ALPHABLENDENABLE*/, 1);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 19 /*SRCBLEND*/, 5 /*SRCALPHA*/);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 20 /*DESTBLEND*/, 6 /*INVSRCALPHA*/);
    FxSampler(dev, frame, 0, 0);
    for (i = 0; i < (int)(sizeof kTss / sizeof kTss[0]); ++i) ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, kTss[i][0], kTss[i][1], kTss[i][2]);
    ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 1, atlas);
}
static void LbAddStates(void *dev, void *atlas)  // = Rain's glints: diffuse x the atlas's alpha, added
{
    FxOverlayStates(dev);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 19 /*SRCBLEND*/, 5 /*SRCALPHA*/);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 20 /*DESTBLEND*/, 2 /*ONE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 0 /*DIFFUSE*/);
    FxSampler(dev, atlas, 0, 0);
}
static int LbSetup(void *dev, const LensDrive *d, void **atlas)  // 1 = there is something to draw
{
    if (d->filter == FXF_GHOST || !(d->unit > 0.0f)) return 0;
    if (g_lbParts < LB_BUILD_N || (*atlas = LensTexture(dev, LB_SLOT, LB_AW, LB_AH, g_lbPx)) == NULL) return 0;
    g_lbU = d->unit;
    LbBuild(&g_lbState[d->preview ? 1 : 0], d->w / d->unit, d->strength, &g_lbFrame);
    return 1;
}
static void LbDraw(void *dev, const LensDrive *d)
{
    void *atlas = NULL, *frame = NULL;
    const LbFrame *f = &g_lbFrame;
    int i;
    if (!LbSetup(dev, d, &atlas)) return;
    if (!RnCopy(dev, &frame)) frame = NULL;  // v3.99.0 LENS: goes on without the refraction (was: return). RnCopy has logged it
    if (g_rnTw < 1.0f || g_rnTh < 1.0f) g_rnTw = d->w, g_rnTh = d->h;  // (never copied yet: LbMesh and LbDrops divide by them)
    g_lbK = d->filter == FXF_THERMAL ? 0.25f : d->filter == FXF_NV ? 0.8f : 1.0f;
    if (frame) {  // v3.99.0 LENS
    LbRefrStates(dev, frame, atlas);
    for (i = 0; i < 4; ++i) {  // 4 samples on a circle of 7.5 px, equal shares
        static const float kO[4][2] = { { 6.9f, 2.9f }, { -2.9f, 6.9f }, { -6.9f, -2.9f }, { 2.9f, -6.9f } };
        LbMesh(dev, f, LBL_BLUR, kO[i][0], kO[i][1], 1.0f / (float)(i + 1));
    }
    RnFlush2(dev);
    ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, NULL);
    LensRecopy(dev);  // (failed: the samples below come from the first copy: a slightly coarser blur)
    LbRefrStates(dev, frame, atlas);
    for (i = 0; i < 3; ++i) {
        static const float kO[3][2] = { { 0.0f, 13.0f }, { 11.3f, -6.5f }, { -11.3f, -6.5f } };
        LbMesh(dev, f, LBL_VEIL, kO[i][0], kO[i][1], 1.0f / (float)(i + 1));
    }
    LbMesh(dev, f, LBL_DOT_REFR, 3.0f, -9.0f, 1.0f);
    LbDrops(dev, f, 0);
    RnFlush2(dev);
    ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 1, NULL);
    }
    FxOverlayStates(dev);
    FxSampler(dev, atlas, 0, 0);
    LbMesh(dev, f, LBL_FOG_MOD, 0.0f, 0.0f, 1.0f);
    LbMesh(dev, f, LBL_DOT_MOD, 0.0f, 0.0f, 1.0f);
    LbDrops(dev, f, 1);
    RnFlush1(dev);
    LbAddStates(dev, atlas);
    LbMesh(dev, f, LBL_FOG_ADD, 0.0f, 0.0f, g_lbK);
    LbMesh(dev, f, LBL_DOT_ADD, 0.0f, 0.0f, g_lbK);
    LbDrops(dev, f, 2);
    RnFlush1(dev);
    FxOverlayStates(dev);
}
static void LbOver(void *dev, const LensDrive *d)  // after the filter, Thermal Vision only: the breath is the warm thing on the glass
{
    void *atlas = NULL;
    if (d->filter != FXF_THERMAL || !LbSetup(dev, d, &atlas)) return;
    LbAddStates(dev, atlas);
    LbMesh(dev, &g_lbFrame, LBL_WARM, 0.0f, 0.0f, 1.0f);
    RnFlush1(dev);
    FxOverlayStates(dev);
}
static const LensFx kLensBreath = { LbReady, LbLensReset, LbLensStep, LbDraw, LbOver };
