// v3.86 PV2: what pvlive.inc stands on, for test\pvfog_test.c: a stand-in game frame (camera, depth buffer, lamps, her) in a fake game
// memory, render targets on the software device, and pvlive.inc itself, cut by pvfog_slice.py (its addresses go to GA()). LiveTests:
// the checks; LiveStill: one page picture of a room written by tools\pvlive_sheet.py, so the preview can be judged by eye.
static void Rows(int lv, int den, int col, int sc, int cplx, int gr, int wi, int f);
static float Mean(void);
static Dev g_d;
static BYTE g_mem[6][0x11000];
static ULONG_PTR GA(DWORD a)
{
    static const DWORD kBase[6] = { 0xF4E000, 0xFD5000, 0x10A0000, 0x12E0000, 0x12E7000, 0xFD6000 };
    int i;
    for (i = 0; i < 6; ++i) if (a >= kBase[i] && a < kBase[i] + 0x10000 && !(i == 3 && a >= 0x12E7000) && !(i == 1 && a >= 0xFD6000)) return (ULONG_PTR)&g_mem[i][a - kBase[i]];
    printf("FAIL an address of no use here: %lX\n", a), exit(1);
}
#define GF(a) (*(float *)GA(a))
#define GI(a) (*(int *)GA(a))
typedef struct { void *tex, *surf; int w, h; DWORD fmt; } ShRt;
typedef ShRt DofRt;
typedef struct { DWORD fmt, type, usage, pool, size, msaa; UINT w, h; } FxSurfDesc8;
typedef struct { void *rt, *ds; Viewport8 vp; } DofCtx;
typedef struct { long x1, y1, x2, y2; } Rect8;
typedef HRESULT(STDMETHODCALLTYPE *FxGetDesc_t)(void *, FxSurfDesc8 *);
typedef HRESULT(STDMETHODCALLTYPE *FxCopyRects_t)(void *, void *, const RECT *, UINT, void *, const POINT *);
typedef HRESULT(STDMETHODCALLTYPE *DofSetRT_t)(void *, void *, void *);
typedef HRESULT(STDMETHODCALLTYPE *Clear_t)(void *, DWORD, const Rect8 *, DWORD, DWORD, float, DWORD);
enum { DOFVT_COPYRECTS = 28, DOFVT_SETRT = 31, VT_CLEAR = 36 };
static Tex *g_bb, *g_rt;            // the back buffer; the target set
static float g_zb[MAXH][MAXW];      // the game's depth buffer (backwards: 0 = nothing drawn)
static int g_rtAlive, g_rtFail, g_ctx, g_quads, g_badQuad, g_reads, g_readBad, g_hfRuns, g_margin = 900;
static int g_own, g_ownBad;             // the interpolator's "own draws" bracket; ours drawn outside it, the frame's inside it
static void Interp_OwnBegin(void) { ++g_own; }
static void Interp_OwnEnd(void) { --g_own; }
static HRESULT STDMETHODCALLTYPE RDesc(void *t, FxSurfDesc8 *d) { memset(d, 0, sizeof *d); d->fmt = 22, d->w = ((Tex *)t)->w, d->h = ((Tex *)t)->h; return 0; }
static HRESULT STDMETHODCALLTYPE DCopy(void *d, void *s, const RECT *r, UINT n, void *t, const POINT *p)
{
    (void)d, (void)r, (void)n, (void)p;
    memcpy(((Tex *)t)->px, ((Tex *)s)->px, (size_t)((Tex *)s)->w * ((Tex *)s)->h * 4);
    return 0;
}
static HRESULT STDMETHODCALLTYPE DSetRt(void *d, void *s, void *z) { (void)d, (void)z; g_rt = (Tex *)s; return 0; }
static HRESULT STDMETHODCALLTYPE DClear(void *d, DWORD n, const Rect8 *r, DWORD f, DWORD c, float z, DWORD s)
{
    int i;
    (void)d, (void)n, (void)r, (void)z, (void)s;
    if (f != 1) ++g_badQuad;  // (never the game's depth)
    for (i = 0; i < g_rt->w * g_rt->h; ++i) ((DWORD *)g_rt->px)[i] = c;
    return 0;
}
static int PvRtMake(void *dev, ShRt *r, int w, int h, DWORD fmt, const char *what, int *made)
{
    (void)dev, (void)what;
    if (r->tex && r->w == w && r->h == h && r->fmt == fmt) return 1;
    if (g_rtFail) return 0;
    if (r->tex) TRelease(r->tex), --g_rtAlive;
    r->tex = r->surf = TexNew(w, h), r->w = w, r->h = h, r->fmt = fmt, *made = 1, ++g_rtAlive;
    return 1;
}
static void PvRtFree(ShRt *r) { if (r->tex) TRelease(r->tex), --g_rtAlive; memset(r, 0, sizeof *r); }
static ShRt g_dofBand, g_dofFull;   // depth of field's own two (they stay)
static int DofRtMake(void *dev, DofRt *r, int w, int h, DWORD fmt, const char *what) { int m; const int a = g_rtAlive, k = PvRtMake(dev, r, w, h, fmt, what, &m); g_rtAlive = a; return k; }
static DofCtx g_dofCtx;
static int DofCtxSave(void *dev, DofCtx *c, int n) { (void)dev, (void)n; ++g_ctx, c->rt = g_bb, c->ds = g_zb, g_rt = g_bb; return 1; }
static void DofCtxRestore(void *dev) { (void)dev; --g_ctx, g_rt = g_bb; ((Dev *)dev)->tex[0] ? DSetTex(dev, 0, NULL) : 0; }
static void DofCtxRescue(void *dev, DofCtx *c) { (void)c; DofCtxRestore(dev); }
static int DofSurfaces(void *dev, const FxSurfDesc8 *d, void *ds, const char **f) { (void)dev, (void)d, (void)f; return ds != NULL; }
static void DofRs(void *dev, DWORD s, DWORD v) { DSetRS(dev, s, v); }
static void DofFlatStates(void *dev) { DofRs(dev, 7, 0), DofRs(dev, 27, 0); }
static int DofTarget(void *dev, const DofRt *r, void *ds) { (void)dev, (void)ds; g_rt = (Tex *)r->surf; return g_rt != NULL; }
static HRESULT DofQuadZ(void *dev, float w, float h, float z, DWORD c, float a, float b)
{
    Dev *d = (Dev *)dev;
    int x, y, k;
    (void)a, (void)b;
    if (!g_rt || (int)w != g_rt->w || (int)h != g_rt->h || g_rt == g_bb) return ++g_badQuad, E_FAIL;
    if (d->rs[7]) {  // depth-tested, flat: GREATER, no depth write
        if (d->rs[23] != 5 || d->rs[14] || g_rt->w != g_bb->w || g_rt->h != g_bb->h) ++g_badQuad;
        ++g_quads, g_ownBad += g_own != 1;
        for (y = 0; y < g_rt->h; ++y) for (x = 0; x < g_rt->w; ++x) if (z > g_zb[y][x]) ((DWORD *)g_rt->px)[y * g_rt->w + x] = c;
        return 0;
    }
    for (y = 0; y < g_rt->h; ++y) for (x = 0; x < g_rt->w; ++x) {
        float t[4];
        Sample(d, 0, (x + 0.5f) / w, (y + 0.5f) / h, t);
        for (k = 0; k < 4; ++k) g_rt->px[(y * g_rt->w + x) * 4 + k] = (BYTE)(t[k] * 255.0f + 0.5f);
    }
    return 0;
}
static DWORD *PvReadBack(void *dev, const ShRt *r, UINT *w, UINT *h)
{
    DWORD *p = (DWORD *)malloc((size_t)r->w * r->h * 4);
    int i;
    (void)dev, ++g_reads, *w = r->w, *h = r->h;
    for (i = 0; i < r->w * r->h; ++i) p[i] = g_readBad ? 0xFF000000u : ((DWORD *)((Tex *)r->tex)->px)[i] | 0xFF000000u;
    return p;
}
static float ShMb(unsigned b) { return (float)b / 1048576.0f; }
static int ShVaMarginMb(void) { return g_margin; }
static int g_pageDof, g_pageShadows, g_play = 1, g_pvF7Armed, g_fxPrevHook = 1, g_pvOn = 1, g_fogCutscenes, g_dofProbeState = 1, g_fxOn = 1, g_baked, g_pics;
static int g_dofHoleProbed = 1, g_dofHoles = 1, g_dofHfWhy, g_dofHfParts, g_dofCapOk, g_dofBandOk, g_dofBandCard, g_drawMode, g_fogNaId = 77, g_fogIrLampFrame = -1;
static unsigned g_dofDrawn, g_dofHoleHist[DOF_PROBE_N + 1];
static float g_dofHoleF, g_fogK, g_fogAnc, g_herW = 650.0f, g_fig[2][2];
static volatile LONG g_pvF7Frame = -10, g_pvCapDraws, g_fx[64];
static LONG g_dofHfDoneFrame, g_fxPausePicSeq = -1, g_dofCapFrame, g_pvStockNone;
enum { FX_FILTER = 0, FXF_NONE = 0 };
static int FxGameplay(void) { return g_play; }
static int ShPageShown(void) { return g_pageShadows; }
static int DofPageWants(void) { return g_pageDof; }
static int DofPlayGet(void) { return g_pageDof; }
static int DofCutGet(void) { return 0; }
static int DofPlayer(const Viewport8 *vp, float *w, float f[2][2], int *ok) { (void)vp; *w = g_herW, memcpy(f, g_fig, sizeof g_fig), *ok = 1; return g_herW > 0; }
static int FogPlayerShown(void) { return g_herW > 0; }
static FflField g_fogFfd;  // v3.91.2 MISTW: no map: the layer as v3.91
static int FogFloorEven(void) { return 0; }
static struct { float y; int above; } g_fogFlrSt;  // v3.91 STAIRS: the layer's floor (fog.inc FogFloorStep): here at her feet
static void FogFloorStep(const float feet[3]) { g_fogFlrSt.y = feet[1], g_fogFlrSt.above = 0; }
static void DofHfRun(void *dev, DWORD room, int a, int b, int c) { (void)dev, (void)room, (void)a, (void)b, (void)c; ++g_hfRuns, g_ownBad += g_own != 0; }
static void FogGridInstall(void) {}
static int FogCrvLiveNow(void) { return g_fogK > 0.0f && g_baked & 1; }
static int RbOff(void) { return 0; }
static void PvDevCheck(void *d) { (void)d; }
static const char *PvBaseName(const char *p) { const char *b = strrchr(p, '\\'); return b ? b + 1 : p; }
static const char *g_said;
static int Ol4Add(const char *t) { g_said = t; return 500; }
static int g_mfOpen;  // v3.87 M2B: the floating menu is up (menu.inc)
static int MfOpen(void) { return g_mfOpen; }
#include "out/pvlive_slice.h"
static LONG g_pp[PPE_N] = { PPB_HIGH };
static int g_fxPrevPause, g_ppSkyOn = 1;
static float g_ppSky = -1.0f, g_ppSkyT = -1.0f;
static PpFogHold g_ppFog = { 0.0f, 0.0f, -1 }, g_ppFogCopy;
static DWORD g_ppSkyKey;
static volatile LONG g_ppSkyQ;
static void PpFogNote(const PpBloomLook *L) { (void)L; }
#include "out/pvbloom_slice.h"

// ---------------------------------------------------------------- the stand-in room
static float g_scene[MAXH][MAXW][3], g_depthW[MAXH][MAXW];  // the frame before its fog; its view depths (0: nothing drawn there)
static struct { float p[3], s, c[3]; } g_lamp[8];
static int g_lamps;
static void Upload(const float (*f)[MAXW][3], Tex *t)
{
    int x, y, c;
    for (y = 0; y < t->h; ++y) for (x = 0; x < t->w; ++x) for (c = 0; c < 3; ++c) t->px[(y * t->w + x) * 4 + c] = (BYTE)(f[y][x][c] * 255.0f + 0.5f);
}
static void Page0(void)  // the pause's picture on the page: as FxBackdropC (PvBackPickMode picks, a full-screen draw)
{
    Dev *d = (Dev *)DEV;
    UINT pw = 0, ph = 0;
    int x, y, c;
    Tex *t = PvvPick(DEV) ? (Tex *)PvvPicTex(&pw, &ph) : NULL, *was = d->tex[0];
    const DWORD a = d->tss[0][13], b = d->tss[0][14];
    for (y = 0; y < g_sh; ++y) for (x = 0; x < g_sw; ++x)
        if (t) {
            float o[4];
            d->tex[0] = t, d->tss[0][13] = d->tss[0][14] = 3;
            Sample(d, 0, (x + 0.5f) / g_sw, (y + 0.5f) / g_sh, o);
            for (c = 0; c < 3; ++c) g_fb[y][x][c] = o[c];
        } else for (c = 0; c < 3; ++c) g_fb[y][x][c] = 0.9f;  // (the baked picture: a grey of its own, so it is seen at once)
    d->tex[0] = was, d->tss[0][13] = a, d->tss[0][14] = b;
}
static void LivePage(float a)
{
    ++g_fxFrame, g_pvBack = PVB_PAUSE, g_pvBackFrame = g_fxFrame, g_secs += 1.0f / 30.0f, g_draws = 0, g_picN = 0, g_fxPrevPause = 1;
    Page0(), g_glowOk = 1;
    PvFogOver(a);
    g_glowOk = 0, PvFogFrameEnd(g_shown);
}
static void Matrices(int flip, float pit, float tanY)  // y down in the world; flip: a view with y up
{
    const float c = cosf(pit), s = sinf(pit), P22 = -5.0f / (50000.0f - 5.0f), P32 = 50000.0f * 5.0f / (50000.0f - 5.0f), q = flip ? -1.0f : 1.0f;
    float V[16] = { 1, 0, 0, 0, 0, q * c, s, 0, 0, q * -s, c, 0, 0, 0, 0, 1 }, P[16] = { 0 };
    const float cam[3] = { 10.0f, -200.0f, -640.0f };
    int j;
    for (j = 0; j < 3; ++j) V[12 + j] = -(cam[0] * V[j] + cam[1] * V[4 + j] + cam[2] * V[8 + j]);
    P[0] = 1.0f / (tanY * g_sw / g_sh), P[5] = -q / tanY, P[10] = P22, P[11] = 1.0f, P[14] = P32;
    memcpy((void *)GA(0xF4E720), V, sizeof V), memcpy((void *)GA(0xF4E760), P, sizeof P), memcpy((void *)GA(0x12E3ED0), P, sizeof P);
}
static void Play(int capture, int f7)  // one frame at the hook 0x4EFBCA, the light grid's lamps after it, the scene slot
{
    int x, y, i;
    const float p22 = GF(0x12E3ED0 + 40), p32 = GF(0x12E3ED0 + 56);
    ++g_fxFrame, GI(0x12E3E2C) = capture, GI(0xFD5C20) = 0;
    if (f7) g_pvF7Armed = 1, g_pvF7Frame = g_fxFrame;
    if (!g_bb || g_bb->w != g_sw || g_bb->h != g_sh) { if (g_bb) TRelease(g_bb); g_bb = TexNew(g_sw, g_sh); }
    Upload(g_scene, g_bb);
    for (y = 0; y < g_sh; ++y) for (x = 0; x < g_sw; ++x) g_zb[y][x] = g_depthW[y][x] > 0.0f ? DofDepthAt(g_depthW[y][x], p22, p32) : 0.0f;
    PvvBegin(DEV);
    if (g_baked & 2) ++g_dofDrawn;
    PvvEnd();
    for (i = 0; i < g_lamps; ++i) PvvLamp(g_lamp[i].p, g_lamp[i].s, g_lamp[i].c[0], g_lamp[i].c[1], g_lamp[i].c[2]);
    if (capture) ++g_fxPausePicSeq, PvvTie();
    g_pvF7Armed = 0, GI(0x12E3E2C) = 0;
}
static void Corridor(void)  // floor, walls, a far wall with an opening (nothing drawn behind it), her in the middle
{
    int x, y, c;
    for (y = 0; y < g_sh; ++y) for (x = 0; x < g_sw; ++x) {
        const float u = fabsf((x + 0.5f) / g_sw * 2 - 1), v = fabsf((y + 0.5f) / g_sh * 2 - 1), m = u > v ? u : v;
        float w = 160.0f / (m + 0.02f);
        if (u < 0.1f && v < 0.5f) w = 650.0f;
        else if (w > 3000.0f) w = 0.0f;
        g_depthW[y][x] = w;
        for (c = 0; c < 3; ++c) g_scene[y][x][c] = 0.1f + 0.2f * ((x / 16 + y / 16) & 1);
    }
}
static float DiffScene(void)  // the page against the frame before its fog, the lamp glow left out (g_lamps 0)
{
    double s = 0;
    int x, y, c;
    for (y = 0; y < g_sh; ++y) for (x = 0; x < g_sw; ++x) for (c = 0; c < 3; ++c) s += fabsf(g_fb[y][x][c] - g_scene[y][x][c]);
    return (float)(s / (g_sw * g_sh * 3));
}
static int GreyShown(void) { return g_fb[3][3][0] > 0.89f && g_fb[g_sh - 4][g_sw / 2][2] > 0.89f; }  // the baked picture
static void Baked(int lv, int col, int dof)
{
    Rows(lv, 2, col, 0, 0, 0, 0, 0), g_fogK = lv ? 1.0f : 0.0f, g_fogAnc = lv ? 650.0f : 0.0f, g_pageDof = dof, g_baked = (lv ? 1 : 0) | (dof ? 2 : 0);
}
static void PureTests(void)  // pvlive_sim.h alone
{
    static const int kS[6][6] = { { 1920, 1080, 960, 540, 1280, 720 }, { 2560, 1440, 1280, 720, 1280, 720 }, { 3840, 2160, 1280, 720, 1280, 720 },
        { 5120, 1440, 1280, 360, 1280, 360 }, { 1280, 720, 1280, 720, 1280, 720 }, { 640, 480, 640, 480, 640, 480 } };
    PvdInfo in;
    float W[PVV_N], worst = 0.0f;
    int i, k, lv, den, cx, a, b;
    unsigned char h[128];
    for (i = 0; i < 6; ++i) {
        PvvMapSize(kS[i][0], kS[i][1], &a, &b); CHECK(a == kS[i][2] && b == kS[i][3], "the map at %dx%d: %dx%d", kS[i][0], kS[i][1], a, b);
        PvvPicSize(kS[i][0], kS[i][1], &a, &b); CHECK(a == kS[i][4] && b == kS[i][5], "the picture at %dx%d: %dx%d", kS[i][0], kS[i][1], a, b);
    }
    for (k = 0; k < 4; ++k) {
        static const float kPw[4] = { 150, 400, 650, 2500 };
        memset(&in, 0, sizeof in), in.pw = kPw[k], in.tanY = 0.48f, in.pitch = k * 0.2f;
        PvvPlan(&in, W);
        for (i = 1; i < PVV_N; ++i) CHECK(W[i] > W[i - 1] && W[i] <= PVD_W1 && W[0] >= PVD_W0, "the quads go near to far (%d: %.1f %.1f)", i, W[i - 1], W[i]);
        for (cx = 0; cx < 2; ++cx) for (lv = FOG_LOW; lv < FOG_N; ++lv) for (den = 0; den < FOGD_N; ++den) {
            FogCurveT c;
            if (!PvdCurve(&in, cx, lv, den, 1.0f, &c)) continue;
            for (i = 1; i < PVV_N; ++i) worst = max(worst, fabsf(FogCurveAt(&c, W[i]) - FogCurveAt(&c, W[i - 1])));
        }
    }
    CHECK(worst < 0.06f, "one step of the map is a small step of every fog (%.4f)", worst);
    printf("  the depth map's largest step in any fog of the rows: %.4f\n", worst);
    CHECK(PvvState(5, 0, 5, 0, 0, 0, 0) == PVVS_SAME && PvvState(0, 0, 5, 0, 1, 0, 0) == PVVS_FRESH && PvvState(0, 0, 5, 0, 0, 1, 1) == PVVS_NOPIC &&
          PvvState(7, 0, 5, 0, 1, 0, 1) == PVVS_NODEPTH && PvvState(0, 2, 5, 0, 1, 0, 1) == PVVS_FRESH && PvvState(0, 2, 0, 3, 1, 0, 0) == PVVS_NODEPTH &&
          PvvState(5, 0, -1, 0, 1, 1, 0) == PVVS_FRESH, "which picture the page shows");
    memset(h, 0, sizeof h), memcpy(h, "DDS ", 4), PvlWr32(h + 4, 124);
    CHECK(PvvTagRead(h, 128) == 0, "an older picture: no record");
    for (i = 0; i < 4; ++i) { PvvTagWrite(h, i); CHECK(PvvTagRead(h, 128) == i && !PvvTagRead(h, 100), "the record %d", i); }
}
static void LiveTests(const char *dir)
{
    const int alive = g_texAlive, flipN = 2;
    int i, k, x, y, bad, seen;
    float m[6], worst, was[2][4];
    Dev st;
    PpBloomLook bl, stock;
    char path[MAX_PATH], pdds[MAX_PATH], note[176];
    (void)alive;
    PureTests();
    g_dvt[28] = (void *)DCopy, g_dvt[31] = (void *)DSetRt, g_dvt[36] = (void *)DClear, g_tvt[8] = (void *)RDesc;
    g_envPage = 0, g_shown = 1, g_filter = 0;
    g_fig[0][0] = 3 + 25, g_fig[0][1] = 4 + 50, g_fig[1][0] = 3 + 25, g_fig[1][1] = 4 + 20;  // (in the stand-in's viewport 3 4 50 60)
    { Viewport8 v = { 0, 0, 640, 360, 0, 1 }; DVp(DEV, &v); g_fig[0][0] = g_fig[1][0] = 320, g_fig[0][1] = 330, g_fig[1][1] = 120; }
    GI(0xFD5A90) = 2, GI(0xFD6C78) = 1;
    g_dofHoleHist[DOF_PROBE_N] = 0;
    for (i = 0; i < 16; ++i) GF(0x10A0F60 + 0) = 0.0f;
    Matrices(0, 0.105f, 0.483f), Corridor();
    st = *(Dev *)DEV;
    // a. a frame of play: nothing at all is done; a pause in thick White fog: one keep
    Baked(5, 2, 0), Play(0, 0);
    CHECK(!g_quads && !g_rtAlive && !g_reads && g_pvv.frame < 0, "play: nothing kept, nothing drawn");
    // v3.87 M2B: the floating menu. The photo of its opening, its living frames and an F7 that falls due in that photo cost no map and keep nothing
    g_mfOpen = 1, Play(1, 0), PvvPauseTick(1);
    CHECK(!g_quads && !g_hfRuns && !g_rtAlive && g_pvv.frame < 0 && !PvvOurs(), "the menu's own photo: nothing kept (%d quads)", g_quads);
    Play(1, 1), PvvPauseTick(1);
    CHECK(!g_quads && !g_rtAlive && g_pvv.frame < 0, "... with an F7 due in it neither (%d quads)", g_quads);
    for (i = 0; i < 200; ++i) Play(0, 0), PvvPauseTick(1);  // (window B shows phase 0, no photo; the frame's end sees a pause)
    CHECK(!g_quads && !g_hfRuns && !g_rtAlive && !g_reads && g_pvv.frame < 0, "200 living frames: nothing (%d quads)", g_quads);
    // a pause with its kept frame, then the menu from its row: that pause is over, both targets go at once; the next pause keeps again
    g_mfOpen = 0, Play(1, 0), PvvPauseTick(1);
    CHECK(g_rtAlive == 2 && g_quads == PVV_N + 1 && PvvOurs(), "a pause before it: kept as ever (%d targets)", g_rtAlive);
    g_mfOpen = 1, GI(0xFD5C20) = 2, PvvPauseTick(1);
    CHECK(!g_rtAlive && g_pvv.frame < 0 && !PvvOurs(), "the menu from the pause's row: let go (%d targets)", g_rtAlive);
    g_mfOpen = 0, GI(0xFD5C20) = 0, PvvPauseTick(0), Play(0, 0);
    CHECK(!g_rtAlive && g_pvv.frame < 0, "back in play");
    g_quads = g_hfRuns = 0;
    Play(1, 0);
    CHECK(g_pvv.why == PVVN_OK && g_quads == PVV_N + 1 && !g_badQuad && !g_ctx && g_rtAlive == 2 && !g_reads, "one pause: %d quads, %d targets, why %d, bad %d", g_quads, g_rtAlive, g_pvv.why, g_badQuad);
    CHECK(g_pvv.fog == PvvFogKey(0) && !g_pvv.dof && g_pvv.fogHere && g_dofHfDoneFrame == g_fxFrame && g_hfRuns == 1, "what the pause has baked in");
    CHECK(!g_own && !g_ownBad, "v3.86 CR: the kept picture's quads inside the interpolator's bracket, the walls' depth outside (%d wrong)", g_ownBad);
    CHECK(fabsf(g_pvv.in.tanY - 0.483f) < 1e-3f && fabsf(g_pvv.in.pitch - 0.105f) < 1e-3f && g_pvv.in.pw == 650.0f && g_pvv.in.eyeH > 200.0f && g_pvv.in.eyeH < 290.0f,
          "the camera (%.3f %.3f %.0f %.0f)", g_pvv.in.tanY, g_pvv.in.pitch, g_pvv.in.pw, g_pvv.in.eyeH);
    // b. the page asks for the same: the pause's own picture, untouched, no read back. Another look: the kept one, with THAT fog only
    g_nlog = 0, LivePage(1.0f);
    CHECK(GreyShown() && !g_draws && !g_reads && PvvLine(0) == 0, "the same rows: the pause's own picture, nothing over it");
    CHECK(PvvBackBits() == PVVB_FOG, "... which has its own fog");
    Rows(3, 2, 2, 0, 0, 0, 0, 0), LivePage(1.0f), m[3] = Mean();
    CHECK(!GreyShown() && g_draws == 1 && g_reads == 1 && g_rtAlive == 1 && g_pvv.code, "White High: the kept picture, one fog draw, one read back, the map's target gone (%d draws, %d reads, %d)", g_draws, g_reads, g_rtAlive);
    CHECK(g_picN == 1 && !g_nan, "Bloom is told of that fog once");
    // THE PROOF (High to Off shows no fog): every pixel is the frame before its fog
    Rows(0, 2, 2, 0, 0, 0, 0, 0), LivePage(1.0f), m[0] = DiffScene();
    CHECK(!GreyShown() && !g_draws && !g_picN && m[0] < 0.003f, "Fog High to Off: no fog at all is left (mean difference from the frame before its fog %.5f)", m[0]);
    printf("  Fog High -> Off: %d fog draws, mean difference from the scene before its fog %.5f of 1\n", g_draws, m[0]);
    // c. every level: the fog is the live curve at the scene's REAL depth, with the no-depth opening unfogged or walled
    for (k = 0, worst = 0.0f, seen = 0; k < 2; ++k)
        for (i = 1; i < FOG_N; ++i) {
            FogCurveT c;
            Rows(i, k ? 4 : 1, 2, 0, 0, 0, 0, 0), LivePage(1.0f);
            if (PvvFogKey(0) == g_pvv.fog) continue;  // (the pause's own look: its own picture. v3.89 FB: several old rows are one look now)
            CHECK(PvdCurve(&g_pvv.in, 0, i, k ? 4 : 1, 1.0f, &c), "a curve");
            for (y = 5; y < g_sh; y += 11) for (x = 5; x < g_sw; x += 11) {
                const float w = g_depthW[y][x], a = FogCurveAt(&c, w), col = (FogColour(2, 2, 0, NULL) & 255) / 255.0f;
                const float e = fabsf(g_scene[y][x][0] * (1 - a) + col * a - g_fb[y][x][0]);
                if (!(w > 0.0f) || fabsf(g_depthW[y][x + 1] - w) > w * 0.05f || fabsf(g_depthW[y][x - 1] - w) > w * 0.05f || y > g_sh - 8 ||
                    fabsf(g_depthW[y + 1][x] - w) > w * 0.05f || fabsf(g_depthW[y - 1][x] - w) > w * 0.05f || g_scene[y][x - 1][0] != g_scene[y][x + 1][0]) continue;
                ++seen, worst = e > worst ? e : worst;
            }
        }
    CHECK(seen > 2000 && worst < 0.03f, "the page's fog is play's curve at the scene's own depth (%d spots, worst %.4f)", seen, worst);
    printf("  Live fog against play's curve at the true depth: %d spots, worst %.4f of 1\n", seen, worst);
    CHECK(g_reads == 1, "one read back a pause (%d)", g_reads);
    // d. Bloom's hold: the fog now shown, once; the pause's own (pale, thick) is not counted as well
    g_ppFogCopy.c = 0.9f, g_ppFogCopy.a = 1.0f, stock = kPpBloom[PPB_HIGH];
    Rows(0, 2, 2, 0, 0, 0, 0, 0), LivePage(1.0f), PpSkyLook(0, &bl);
    CHECK(bl.th == stock.th, "Fog Off over a pause taken in White fog: Bloom holds nothing back (%.3f, %.3f)", bl.th, stock.th);
    Rows(3, 2, 2, 0, 0, 0, 0, 0), LivePage(1.0f), PpSkyLook(0, &bl), m[1] = bl.th;
    { PpFogHold h; PpBloomLook w; h.c = PpFogC(g_picRgb), h.a = PpFogAmount(g_picRgb, g_picTop); PpLookOver(&stock, 0.0f, &h, &w); CHECK(g_picN == 1 && bl.th == w.th && bl.th > stock.th, "White High: the hold of that fog, once (%.3f, %.3f)", bl.th, w.th); }
    Rows(5, 2, 2, 0, 0, 0, 0, 0), LivePage(1.0f), PpSkyLook(0, &bl);
    CHECK(GreyShown() && !g_picN && bl.th > m[1], "back to the pause's own look: the pause's own hold (%.3f)", bl.th);
    // e. depth of field: baked in: never twice; the row at Off shows the sharp frame without any depth; the band rule
    CHECK(!PvvDofBaked(), "no blur in this pause");
    Baked(3, 3, 3), Play(1, 0), g_nlog = 0, LivePage(1.0f);
    CHECK(GreyShown() && PvvDofBaked() && g_pvv.dof == 3, "the same strength: the pause's own blur, none over it");
    g_pageDof = 0, Rows(0, 2, 3, 0, 0, 0, 0, 0), x = g_reads, LivePage(1.0f);
    CHECK(!GreyShown() && !PvvDofBaked() && g_reads == x && DiffScene() < 0.003f, "both rows Off: the sharp frame, and no depth is even read");
    g_pageDof = 4, LivePage(1.0f);
    CHECK(PvvFresh() && g_reads == x + 1, "another strength: the kept frame with its depth");
    {
        float F = 0;
        const unsigned short *code = PvvDofCodes(DEV, kPvvPath, g_pvv.w, g_pvv.h, &F);
        static unsigned char idx[MAXW * MAXH];
        int b[DOF_BAND_MAX], n = DofBandGrid(b), u, off = 0;
        CHECK(code && F == 650.0f, "its depth and focus (%.0f)", F);
        if (code) DofIdxFromDepth(code, (size_t)g_pvv.w * g_pvv.h, F, idx);
        for (y = 9, seen = 0; y < g_sh - 9; y += 13) for (x = 9; x < g_sw - 9; x += 13) {
            const float w = g_depthW[y][x];
            int want = 0;
            if (!(w > 0) || fabsf(g_depthW[y][x + 2] - w) > w * 0.04f || fabsf(g_depthW[y][x - 2] - w) > w * 0.04f || fabsf(g_depthW[y - 2][x] - w) > w * 0.04f || fabsf(g_depthW[y + 2][x] - w) > w * 0.04f) continue;
            for (u = 0; u < n; ++u) want += DofGridW(F, b[u]) < w;
            ++seen, off += abs(want - (int)idx[y * g_pvv.w + x]) > 1;
        }
        CHECK(seen > 300 && off * 50 < seen, "depth of field's bands at the true depth (%d of %d off by more than one)", off, seen);
    }
    // f. the lamps: the glow is put back, dimmed by the NEW fog; the two handednesses of a view agree
    g_lamps = 1, g_lamp[0].p[0] = 60, g_lamp[0].p[1] = -330, g_lamp[0].p[2] = 1500, g_lamp[0].s = 1, g_lamp[0].c[0] = 2.0f, g_lamp[0].c[1] = 1.6f, g_lamp[0].c[2] = 1.0f;
    for (k = 0; k < flipN; ++k) {
        Matrices(k, 0.105f, 0.483f), Baked(5, 3, 0), Play(1, 0);
        CHECK(g_pvv.lamps.n == 1, "one lamp kept");
        for (i = 0; i < 4; ++i) {
            static const int kLv[4] = { 0, 1, 3, 5 };
            Rows(kLv[i], i == 3 ? 4 : 2, 3, 0, 0, 0, 0, 0), LivePage(1.0f);
            CHECK(g_draws == (i ? 3 : 2), "the glow's two passes after the fog (%d)", g_draws);
            for (y = 0, was[k][i] = 0; y < g_sh / 2; ++y) for (x = 0; x < g_sw; ++x) was[k][i] = max(was[k][i], g_fb[y][x][2] - g_scene[y][x][2]);
        }
        CHECK(was[k][0] > 0.2f && was[k][1] > was[k][2] && was[k][2] > was[k][3] && was[k][3] < 0.35f * was[k][0], "thicker fog, dimmer lamp (%.3f %.3f %.3f %.3f)", was[k][0], was[k][1], was[k][2], was[k][3]);
    }
    for (i = 0; i < 4; ++i) CHECK(fabsf(was[0][i] - was[1][i]) < 0.01f, "y up or down in the view: the same glow (%.3f, %.3f)", was[0][i], was[1][i]);
    printf("  the lamp's glow at Fog Off / Low / High / Thick: %.3f %.3f %.3f %.3f\n", was[0][0], was[0][1], was[0][2], was[0][3]);
    Rows(3, 2, 2, 1, 0, 0, 0, 0), LivePage(1.0f);
    for (i = 0, k = 0; i < FOG_GRID_N; ++i) k += g_pvf.in.grid.near_[i][0] > 8;
    CHECK(k > 0, "Scatter reads the kept lamps");
    // g. the special filters: their own fog over the kept frame; Sketch and Spirit's Simple style: none
    for (i = 0; i < 5; ++i) {
        static const int kF[5] = { FXF_THERMAL, FXF_NV, FXF_NVMONO, FXF_IRFILM, FXF_SKETCH };
        Rows(3, 2, 3, 0, 0, 0, 0, kF[i]), LivePage(1.0f);
        CHECK(PvvFresh() && !g_nan && (kF[i] == FXF_SKETCH ? g_draws == 2 : g_draws >= 3 || kF[i] == FXF_IRFILM), "filter %d: the kept frame (%d draws)", kF[i], g_draws);
    }
    // h. nothing kept (low address space, a room without fog, a bad read back, a lost device): the pause's own picture and the row's line
    g_margin = 100, Baked(4, 2, 0), Play(1, 0), g_margin = 900;
    CHECK(!g_rtAlive && g_pvv.why == PVVN_MEM, "low address space: nothing made");
    Rows(1, 2, 2, 0, 0, 0, 0, 0), g_said = NULL, LivePage(1.0f), i = PvvLine(0);
    CHECK(GreyShown() && !g_draws && i == 500 && g_said && strstr(g_said, "no depth was kept"), "the row says so (%s)", g_said ? g_said : "-");
    Rows(4, 2, 2, 0, 0, 0, 0, 0), LivePage(1.0f);
    CHECK(PvvLine(0) == 0, "... and not while the row is what the pause shows");
    Baked(4, 2, 0), Play(1, 0), g_readBad = 1, Rows(1, 2, 2, 0, 0, 0, 0, 0), LivePage(1.0f), g_readBad = 0;
    CHECK(GreyShown() && !g_draws && !g_pvv.code && g_pvv.why == PVVN_READ && PvvLine(0) == 500, "a bad read back: never a wrong picture");
    Rows(0, 2, 2, 0, 0, 0, 0, 0), LivePage(1.0f);
    CHECK(!GreyShown() && DiffScene() < 0.06f, "... Fog Off still needs none");
    GI(0xFD5A90) = 1, Baked(0, 2, 0), Play(1, 0), Rows(4, 2, 2, 0, 0, 0, 0, 0), LivePage(1.0f);
    CHECK(GreyShown() && !g_draws && PvvLine(0) == g_fogNaId, "Room 302: play has no fog there, so the page shows none and the row says so");
    GI(0xFD5A90) = 2, g_rtFail = 1, Play(1, 0), g_rtFail = 0;
    CHECK(g_pvv.why == PVVN_DRAW && !g_rtAlive && !g_ctx && !g_pvvOff, "a failed target: nothing kept, the states put back");
    Baked(4, 2, 0), Play(1, 0), Rows(2, 2, 2, 0, 0, 0, 0, 0), LivePage(1.0f), k = g_draws, x = g_rtAlive, PvvLost();
    LivePage(1.0f);
    CHECK(k > 1 && x == 1 && GreyShown(), "a device reset under the page: the pause's own picture");
    g_texAlive -= x, g_rtAlive -= x;  // (the lost device's)
    g_pageShadows = 1, Baked(4, 2, 0), Play(1, 0), Rows(2, 2, 2, 0, 0, 0, 0, 0), LivePage(1.0f), g_pageShadows = 0;
    CHECK(GreyShown(), "the Shadows page keeps its own picture");
    // i. no figure: her view depth unknown
    g_herW = 0.0f, Baked(4, 2, 0), Play(1, 0), Rows(3, 2, 2, 0, 0, 0, 0, 0), LivePage(1.0f);
    CHECK(PvvFresh() && (g_pvv.in.flags & PVD_F_NOPL) && !g_nan && g_draws > 1, "she is not drawn: play's fallback");
    g_herW = 650.0f;
    // j. F7: the frame's depth beside its picture, the record in its header; no second fog over it; everything freed
    PvvFree(), Baked(3, 2, 0), Play(0, 1);
    CHECK(g_pvv.f7 && g_rtAlive == 1 && PvvOwnBits() == PVVB_FOG, "F7's frame: the depth only (%d)", g_rtAlive);
    sprintf(path, "%s\\pvlive_f7.depth", dir), sprintf(pdds, "%s\\pvlive_f7.dds", dir);
    i = PvvF7(DEV, path, path, (UINT)g_sw, (UINT)g_sh, 0x1234567u, note, sizeof note);
    CHECK(i && strstr(note, "its own fog") && !g_rtAlive && !g_pvv.code, "written (%s)", note);
    {
        static BYTE b[4 << 20];
        static unsigned short code[MAXW * MAXH];
        PvdInfo in;
        FILE *f = fopen(path, "rb");
        size_t n = f ? fread(b, 1, sizeof b, f) : 0;
        if (f) fclose(f);
        CHECK(PvdCheck(b, n, (UINT)g_sw, (UINT)g_sh, 0x1234567u) == PVLR_OK && PvdDecode(b, n, &in, code) && in.flags == PVD_F_REAL && in.pw == 650.0f && in.anc == 0.0f, "a depth file the page reads");
        for (y = 20, worst = 0; y < g_sh - 20; y += 9) { const float w = g_depthW[y][20]; if (w > 0) worst = max(worst, fabsf(PvdCodeW(code[y * g_sw + 20]) / w - 1)); }
        CHECK(worst < 0.05f, "its depths are the scene's (%.3f)", worst);
        memset(b, 0, 128), memcpy(b, "DDS ", 4), PvlWr32(b + 4, 124), PvvTagWrite(b, PvvOwnBits());
        f = fopen(pdds, "wb"), fwrite(b, 1, 200, f), fclose(f);
    }
    strcpy(g_pvStockPath, pdds), Rows(5, 2, 2, 0, 0, 0, 0, 0), PvvTagClear();
    g_pvBack = PVB_STOCKPIC, ++g_fxFrame, g_pvBackFrame = g_fxFrame, g_draws = 0, g_nlog = 0, PvFogOver(1.0f);
    CHECK(!g_draws && Said("it was taken with fog in it") == 1 && PvvLine(0) == 500 && strstr(g_said, "its own fog") && !PvvLine(1), "an F7 picture taken in fog: no second fog, the row says so");
    DeleteFileA(path), DeleteFileA(pdds), PvvTagClear();
    // k. the pause ends: all of it goes
    Baked(4, 2, 0), Play(1, 0), Rows(2, 2, 2, 0, 0, 0, 0, 0), LivePage(1.0f);
    CHECK(!g_shown || g_pvf.pic == 2, "in use");
    for (i = 0; i < 300; ++i) ++g_fxFrame, GI(0xFD5C20) = 2, PvvPauseTick(1);
    CHECK(g_pvv.code && g_pvf.tex, "a long pause keeps it");
    ++g_fxFrame, GI(0xFD5C20) = 0, PvvPauseTick(0);
    CHECK(!g_rtAlive && !g_pvf.tex && !g_pvv.code, "nothing is left after the pause");
    LivePage(1.0f);
    CHECK(GreyShown() && !g_draws && PvvLine(0) == 500 && !PvvLine(1), "no frame kept at all: its own picture, the row says so");
    Play(1, 0);
    for (i = 0; i < 119; ++i) ++g_fxFrame, PvvPauseTick(0);
    CHECK(g_rtAlive == 2, "it waits for its pause");
    ++g_fxFrame, PvvPauseTick(0);
    CHECK(!g_rtAlive, "no pause came: it goes");
    { Dev *d = (Dev *)DEV; Dev now = *d; d->rs[7] = st.rs[7], d->rs[14] = st.rs[14], d->rs[23] = st.rs[23], d->rs[27] = st.rs[27], d->rs[168] = st.rs[168]; memcpy(d->tss, st.tss, sizeof d->tss), d->ps = st.ps, d->vs = st.vs; (void)now; }  // (the stand-in DofCtxRestore keeps no states: DofCtxSave's own test is dof_sim_test / the game)
    bad = g_badQuad;
    CHECK(!bad && !g_pvvOff && !g_ctx, "%d bad quad(s), off %d, %d context(s) open", bad, g_pvvOff, g_ctx);
    g_lamps = 0, g_pageDof = 0, g_fxPrevPause = 0;
    if (g_bb) TRelease(g_bb), g_bb = NULL;
    PvRtFree(&g_dofBand), PvRtFree(&g_dofFull), g_rtAlive = 0;
}

// pvfog_test still <room.bin> <out> <baked fog density colour scatter complex> <page: fog density colour scatter complex ground wisps filter> <dof 0..4>
// out.raw: BGRX of the page before its filter; out.idx: depth of field's band indices (dof > 0); prints "same" / "kept"
static int LiveStill(int argc, char **argv)
{
    static float buf[3];
    int o[14] = { 0 }, i, x, y, c, dims[3];
    float cam[16], her[8];
    char p[MAX_PATH];
    FILE *f = fopen(argv[2], "rb");
    if (!f || argc < 5) return printf("cannot read the room\n"), 2;
    for (i = 0; i < 14 && 4 + i < argc; ++i) o[i] = atoi(argv[4 + i]);
    fread(dims, 4, 3, f), g_sw = dims[0], g_sh = dims[1], g_lamps = dims[2];
    Tables(), DevInit(&g_d), DEV = &g_d;
    g_dvt[28] = (void *)DCopy, g_dvt[31] = (void *)DSetRt, g_dvt[36] = (void *)DClear, g_tvt[8] = (void *)RDesc;
    fread(cam, 4, 16, f), memcpy((void *)GA(0xF4E720), cam, 64);
    fread(cam, 4, 16, f), memcpy((void *)GA(0xF4E760), cam, 64), memcpy((void *)GA(0x12E3ED0), cam, 64);
    fread(her, 4, 8, f), memcpy((void *)GA(0x10A0F60), her, 12), g_herW = her[3], memcpy(g_fig, her + 4, 16);  // feet x y z, her depth, foot x y, head x y (pixels)
    fread(g_lamp, sizeof g_lamp[0], (size_t)g_lamps, f);
    for (y = 0; y < g_sh; ++y) for (x = 0; x < g_sw; ++x) { fread(buf, 4, 3, f); for (c = 0; c < 3; ++c) g_scene[y][x][c] = buf[2 - c]; }
    for (y = 0; y < g_sh; ++y) fread(g_depthW[y], 4, (size_t)g_sw, f);
    fclose(f);
    { Viewport8 v = { 0, 0, (DWORD)g_sw, (DWORD)g_sh, 0, 1 }; DVp(DEV, &v); }
    g_fogNoise = TexNew(FOG_NOISE_N, FOG_NOISE_N), g_smoke = TexNew(64, 32);
    {
        static unsigned char nz[FOG_NOISE_N * FOG_NOISE_N];
        static float wk[FOG_NOISE_N * FOG_NOISE_N];
        FogNoiseFill(FOG_NOISE_SEED, nz, wk);
        for (i = 0; i < FOG_NOISE_N * FOG_NOISE_N; ++i) memset(((Tex *)g_fogNoise)->px + i * 4, nz[i], 4);
    }
    GI(0xFD5A90) = 2, GI(0xFD6C78) = 1;
    Rows(o[0], o[1], o[2], o[3], o[4], 0, 0, 0), g_fogK = o[0] ? 1.0f : 0.0f, g_fogAnc = o[0] ? g_herW : 0.0f, g_baked = o[0] ? 1 : 0;
    Play(1, 0);
    Rows(o[5], o[6], o[7], o[8], o[9], o[10], o[11], o[12]), g_pageDof = o[13], LivePage(1.0f);
    printf("%s; %d quads, %d holes%%, code %s\n", PvvFresh() ? "kept" : "same", g_quads, 0, g_pvv.code ? "read" : "none");
    sprintf(p, "%s.raw", argv[3]), f = fopen(p, "wb");
    for (y = 0; y < g_sh; ++y) for (x = 0; x < g_sw; ++x) {
        BYTE b[4] = { 0 };
        for (c = 0; c < 3; ++c) b[c] = (BYTE)(max(0.0f, min(1.0f, g_fb[y][x][c])) * 255.0f + 0.5f);
        fwrite(b, 1, 4, f);
    }
    fclose(f);
    if (o[13] && g_pvv.code) {
        static unsigned char idx[MAXW * MAXH];
        DofIdxFromDepth(g_pvv.code, (size_t)g_pvv.w * g_pvv.h, g_pvv.in.pw, idx);
        sprintf(p, "%s.idx", argv[3]), f = fopen(p, "wb"), fwrite(idx, 1, (size_t)g_pvv.w * g_pvv.h, f), fclose(f);
    }
    return g_nan || g_fail || g_badQuad;
}
