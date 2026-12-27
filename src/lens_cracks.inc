// ================================================================ v3.93 CRACKS: Lens Effect "Cracks": the draw
// The network, its growth, the crawl and the heartbeat are lens_cracks_sim.h (fixed 1/120 s steps); this file only turns its
// quads into draws. Needs lens_sim.h / lens.inc (LensDrive, LensFx, LensTexture, LensRecopy), rain.inc (RnPush1/2, RnFlush1/2,
// g_rnTw/Th, the frame copy) and screenfx.inc (FxOverlayStates, FxSampler). No shader, no hook, nothing written to the game.
//   1. one frame copy, only when there are cracks to draw: the picture slips a few px along each crack (SRCALPHA blend);
//   2. 2x modulate: the bruise and the dark vein in one cross section, the cracks' dark line;
//   3. additive: the veins' own dark red and their cold wet line (so they are seen in a black and in a red room), the
//      cracks' pale edge. Thermal: only the cracks' edge here, and the veins hot after the filter (kLensCracks.over).
// At full growth about 2300 quads, 5 draws (Thermal 6), 1 copy; nothing at all at full health.
#include "lens_cracks_sim.h"

#define CK_SLOT 4  // LensTexture's slot (the effect's own number: LENS_CRACKS)

static CkState g_ck[2];               // 0 the game, 1 the Options page's preview
static CkPose1 g_ckPose[CK_PTS];
static CkU32 g_ckPx[CK_ATLAS_W * CK_ATLAS_H];  // kept: another device needs it again
static int g_ckPxMade;
static CkU32 g_ckSeeds;
static void *g_ckTex;

typedef struct { void *dev; } CkPen;
#ifndef CK_FRAMECOPY
#define CK_FRAMECOPY 0x13DC3A0  // the game's frame-copy texture (rain.inc RnCopy); the test has its own
#endif
static DWORD CkVtx(int pass, const CkQuad *q, int k)
{
    if (pass == CKP_SLIP) return CkByte(q->c[k]) << 24 | 0xFFFFFFu;
    if (pass == CKP_DARK) return CkByte(q->c[k]) << 24 | 0x808080u;
    return 0xFF000000u | CkByte(q->c[k] * q->rgb[0]) << 16 | CkByte(q->c[k] * q->rgb[1]) << 8 | CkByte(q->c[k] * q->rgb[2]);
}
static const int kCkIdx[6] = { 0, 1, 2, 1, 3, 2 };  // RnPush's corner order
static void CkEmitSlip(void *ctx, const CkQuad *q)
{
    float su[4], sv[4];
    int k;
    for (k = 0; k < 4; ++k) su[k] = q->sx[k] / g_rnTw, sv[k] = q->sy[k] / g_rnTh;
    RnPush2(((CkPen *)ctx)->dev, q->x, q->y, su, sv, q->u, q->v, 0);
    for (k = 0; k < 6; ++k) g_rnV2[g_rnN2 - 6 + k].c = CkVtx(CKP_SLIP, q, kCkIdx[k]);  // (RnPush gives a quad one colour)
}
static void CkEmitDark(void *ctx, const CkQuad *q)
{
    int k;
    RnPush1(((CkPen *)ctx)->dev, q->x, q->y, q->u, q->v, 0);
    for (k = 0; k < 6; ++k) g_rnV1[g_rnN1 - 6 + k].c = CkVtx(CKP_DARK, q, kCkIdx[k]);
}
static void CkEmitLight(void *ctx, const CkQuad *q)
{
    int k;
    RnPush1(((CkPen *)ctx)->dev, q->x, q->y, q->u, q->v, 0);
    for (k = 0; k < 6; ++k) g_rnV1[g_rnN1 - 6 + k].c = CkVtx(CKP_LIGHT, q, kCkIdx[k]);
}
static void CkStatesSlip(void *dev, void *frame)  // rain.inc pass 2: stage 0 the copy x diffuse, stage 1 the atlas' alpha x the vertex alpha
{
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x244);  // FVF XYZRHW | DIFFUSE | TEX2
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 27 /*ALPHABLENDENABLE*/, 1);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 19 /*SRCBLEND*/, 5 /*SRCALPHA*/);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 20 /*DESTBLEND*/, 6 /*INVSRCALPHA*/);
    FxSampler(dev, frame, 0, 0);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 4 /*MODULATE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 2 /*TEXTURE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 3 /*COLORARG2*/, 0 /*DIFFUSE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 0 /*DIFFUSE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 1 /*COLOROP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 2 /*COLORARG1*/, 1 /*CURRENT*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 4 /*ALPHAOP*/, 4 /*MODULATE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 5 /*ALPHAARG1*/, 2 /*TEXTURE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 6 /*ALPHAARG2*/, 1 /*CURRENT*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 11 /*TEXCOORDINDEX*/, 1);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 13 /*ADDRESSU*/, 3 /*CLAMP*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 14 /*ADDRESSV*/, 3);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 16 /*MAGFILTER*/, 2 /*LINEAR*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 17 /*MINFILTER*/, 2);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 2, 1 /*COLOROP*/, 1 /*DISABLE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 2, 4 /*ALPHAOP*/, 1 /*DISABLE*/);
    ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 1, g_ckTex);
}
static void CkStatesLight(void *dev)  // rain.inc 3b: ONE / ONE, the atlas' colour x diffuse
{
    FxOverlayStates(dev);  // (no shader, the vertex format, stage 1 off)
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 19 /*SRCBLEND*/, 2 /*ONE*/);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 20 /*DESTBLEND*/, 2 /*ONE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 4 /*MODULATE*/);
    FxSampler(dev, g_ckTex, 1 /*WRAP*/, 0);
}

static int CkReady(void *dev)
{
    if (!g_ckPxMade) CkAtlas(g_ckPx), g_ckPxMade = 1;
    g_ckTex = LensTexture(dev, CK_SLOT, CK_ATLAS_W, CK_ATLAS_H, (const DWORD *)g_ckPx);
    return g_ckTex != NULL;
}
static void CkFxReset(int preview)
{
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    CkReset(&g_ck[preview ? 1 : 0], CkHash((CkU32)t.QuadPart ^ ++g_ckSeeds * 0x9E3779B9u));  // another network each time
}
static void CkFxStep(const LensDrive *d)
{
    CkAdvance(&g_ck[d->preview ? 1 : 0], d->dt, d->hurt, d->run, d->unit > 0.0f ? d->w / d->unit : 1280.0f);
}
static void CkFxDraw(void *dev, const LensDrive *d)
{
    const CkState *s = &g_ck[d->preview ? 1 : 0];
    CkPen pen;
    if (s->g <= 0.0f || d->filter == FXF_GHOST || !g_ckTex) return;  // full health: nothing, not even a copy
    pen.dev = dev;
    CkPose(s, d->strength, g_ckPose);
    if (LensRecopy(dev) && *(void *volatile *)CK_FRAMECOPY) {
        CkStatesSlip(dev, *(void *volatile *)CK_FRAMECOPY);
        CkWalk(s, g_ckPose, CKP_SLIP, d->unit, d->w, d->h, d->strength, CkEmitSlip, &pen);
        RnFlush2(dev);
        ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 1, NULL);
    } else {
        static int s_logged;
        if (!s_logged++) Log("lens effect: Cracks: no frame copy: the picture does not slip along the cracks (logged once)");
    }
    FxOverlayStates(dev);
    FxSampler(dev, g_ckTex, 1 /*WRAP: the cross sections repeat along a branch*/, 0);
    CkWalk(s, g_ckPose, CKP_DARK, d->unit, d->w, d->h, d->strength, CkEmitDark, &pen);
    RnFlush1(dev);
    CkStatesLight(dev);
    CkWalk(s, g_ckPose, d->filter == FXF_THERMAL ? CKP_GLASS : CKP_LIGHT, d->unit, d->w, d->h, d->strength, CkEmitLight, &pen);
    RnFlush1(dev);
    FxOverlayStates(dev);
}
static void CkFxOver(void *dev, const LensDrive *d)  // Thermal: the veins are hot, over the filtered picture
{
    const CkState *s = &g_ck[d->preview ? 1 : 0];
    CkPen pen;
    if (s->g <= 0.0f || d->filter != FXF_THERMAL || !g_ckTex) return;
    pen.dev = dev;
    CkPose(s, d->strength, g_ckPose);
    CkStatesLight(dev);
    CkWalk(s, g_ckPose, CKP_HOT, d->unit, d->w, d->h, d->strength, CkEmitLight, &pen);
    RnFlush1(dev);
    FxOverlayStates(dev);
}
static const LensFx kLensCracks = { CkReady, CkFxReset, CkFxStep, CkFxDraw, CkFxOver };
