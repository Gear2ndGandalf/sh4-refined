// v3.91.3 WALL: See Through Walls: the faint layer (included by walls.inc; test\walls_faint_cases.h). The user: "Wall stays, very faint": a wall that hides
// her fades as one, and about a quarter of it stays ([Camera] SeeThroughFaint, percent; 0 = it goes completely, as v3.91.2).
//
//   in the room's draw   a part that is on its way or faint is left out and written down as it stands on the device then (its picture, buffers, shader,
//                        constants and states, by the game and by the Darkness): StlTake. Nothing of it gets into the picture or the depth buffer.
//   0x4EFBCA             (dof.inc DofFrameC, one call, behind our fog and the depth of field) StlLate:
//     1. what is solid is drawn once more into a picture of our own with a depth buffer of its own: there the nearest one wins, as in the game, and what
//        the game blends on it (dirt, signs: list 1) lies on it. Its alpha holds how much of each stays;
//     2. on the game's target its shape is marked in stencil bit 0x80: depth test against the finished scene, nothing written but the bit;
//     3. our picture is laid over the marked places, once a place, so two skins of a wall never add up. No depth is ever written.
//     4. blended pieces with nothing solid of ours behind them (a curtain, a pane) are drawn with their own alpha times that share, one a place (bit 0x40).
// Why behind the fog: the wall is near. Before it, it would get the fog of whatever lies far behind it (the depth buffer knows only that): it would turn
// to fog at the first step of its way, and nothing of it would be left before the open end of a room. The depth of field would blur it in pieces, too.
// A refusal anywhere: no layer in this picture, the wall is gone completely; three of them, or a fault: v3.91.2's way for the session.
typedef HRESULT(STDMETHODCALLTYPE *StlSetRt_t)(void *, void *, void *);
typedef HRESULT(STDMETHODCALLTYPE *StlMakeDs_t)(void *, UINT, UINT, DWORD, DWORD, void **);
typedef HRESULT(STDMETHODCALLTYPE *StlClear_t)(void *, DWORD, const void *, DWORD, DWORD, float, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *StlConst_t)(void *, DWORD, void *, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *StlLevel_t)(void *, UINT, void **);
enum { STLV_MAKEDS = 26, STLV_SETRT = 31, STLV_GETRT = 32, STLV_GETDS = 33, STLV_CLEAR = 36, STLV_SETVP = 40, STLV_SETC = 79, STLV_GETC = 80, STLV_SURF = 15 };
#define STL_PARTS 192   // parts in one picture; more: no layer
#define STL_RUNS 1024
#define STL_NC 96
#define STL_BLEND 0x40u  // the second mark
// what one part's draw needs. The game sets no pixel shader and only stage 0 for a map part
// v3.93.1 PASS: 47 ZBIAS is not asked any more (the reason: lantern_pass.inc kLpaRs): dgVoodoo2 refused the question, so the layer was never drawn there;
// Windows' own d3d9 answered BAADCAFE, which, put back, spoiled the room's draws. It is 0 in the layer and 0 afterwards
static const DWORD kStlRs[] = { 9 /*SHADEMODE*/, 15 /*ALPHATESTENABLE*/, 19 /*SRCBLEND*/, 20 /*DESTBLEND*/, 22 /*CULLMODE*/, 23 /*ZFUNC*/, 24 /*ALPHAREF*/, 25 /*ALPHAFUNC*/,
                                27 /*ALPHABLENDENABLE*/, 28 /*FOGENABLE*/, 34 /*FOGCOLOR*/, 35 /*FOGTABLEMODE*/, 60 /*TEXTUREFACTOR*/, 128 /*WRAP0*/, 152 /*CLIPPLANEENABLE*/ };
enum { STLR_TEST = 1, STLR_SRC, STLR_DST, STLR_ZF = 5, STLR_REF, STLR_FUNC, STLR_BLEND, STLR_TF = 12, STL_NR = sizeof kStlRs / sizeof kStlRs[0] };
static const DWORD kStlTs[] = { 1 /*COLOROP*/, 2, 3, 4 /*ALPHAOP*/, 5 /*ALPHAARG1*/, 6, 11 /*TEXCOORDINDEX*/, 13 /*ADDRESSU*/, 14, 16 /*MAGFILTER*/, 17, 18 /*MIPFILTER*/, 24 /*TRANSFORM*/ };
enum { STL_NT = sizeof kStlTs / sizeof kStlTs[0] };
// ... and what else we touch
static const DWORD kStlRs2[] = { 7 /*ZENABLE*/, 14 /*ZWRITEENABLE*/, 29 /*SPECULARENABLE*/, 137 /*LIGHTING*/, 168 /*COLORWRITEENABLE*/, 171 /*BLENDOP*/, 52 /*STENCILENABLE*/, 53, 54, 55, 56, 57, 58, 59 };
static const DWORD kStlTs2[][2] = { { 1, 1 }, { 1, 2 }, { 1, 3 }, { 1, 4 }, { 1, 5 }, { 1, 6 }, { 2, 1 }, { 2, 4 } };
enum { STL_NR2 = sizeof kStlRs2 / sizeof kStlRs2[0], STL_NT2 = sizeof kStlTs2 / sizeof kStlTs2[0] };
typedef struct {
    void *tex, *vb, *vb1, *ib;            // ours until the layer (or the next picture) gives them back
    UINT stride, st1, base, low, nv;
    DWORD type, vs, rs[STL_NR], ts[STL_NT];
    float c[STL_NC][4];
    int run, runs, lamp;                  // lamp (v3.109.0 WALLS): its number in the lantern's own pass + 1, 0: that has no light for it
} StlPart;
typedef struct { UINT at, prims; int a; } StlRun;  // a: how much stays, 0 .. 255
static volatile LONG g_stlFaint = 25;     // [Camera] SeeThroughFaint: percent that stay
static int g_stlOff, g_stlBad;            // off for this session; refusals so far
static int g_stlOn;                       // this picture: what goes is written down and drawn late
static LONG g_stlSeen = -100;             // the last picture in which our late call came
static struct { void *dev, *tex, *surf, *ds; UINT w, h; DWORD zf; } g_stlRt;
static StlPart *g_stlPart;                // STL_PARTS of them, made when first needed
static StlRun g_stlRun[STL_RUNS];
static struct { int n, runs, bad, lit; LONG frame; void *zs; Viewport8 vp; } g_stl;  // lit (v3.109.0 WALLS): so many of them lie in our picture already, with the lantern's light
static struct {
    int saved, mark;
    DWORD rs[STL_NR], rs2[STL_NR2], ts[STL_NT], ts2[STL_NT2], vs, ps;
    void *tex[2], *vb[2], *ib, *rt, *ds;
    UINT st[2], base;
    Viewport8 vp;
    float c[STL_NC][4];
} g_stlKeep;
static volatile LONG g_stlQ;

// v3.93.1 PASS: which call was refused, for the log line; the first one of a picture is kept
static struct { const char *call; HRESULT hr; DWORD n; } g_stlNo;
static HRESULT g_stlHr;
static int StlNo(HRESULT hr, const char *call, DWORD n) { if (!g_stlNo.call) g_stlNo.hr = hr, g_stlNo.n = n, g_stlNo.call = call; return 0; }  // always 0
#define STL_OK(what, call, n) (SUCCEEDED(g_stlHr = (what)) ? 1 : StlNo(g_stlHr, call, (DWORD)(n)))
static void StlRelease(void **o) { void *const p = *o; *o = NULL; if (p) ((Release_t)VT(p, VT_RELEASE))(p); }
static void StlPartFree(StlPart *q) { StlRelease(&q->tex), StlRelease(&q->vb), StlRelease(&q->vb1), StlRelease(&q->ib); }
static void StlDrop(void)  // the list (guarded as StwTexFree: forgotten if its device is gone already)
{
    __try {
        while (g_stl.n > 0) StlPartFree(&g_stlPart[--g_stl.n]);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (LogQuota(&g_stlQ, 10)) Log("see through walls: a part of an older Direct3D device was gone already: forgotten");
    }
    g_stl.n = g_stl.runs = g_stl.bad = g_stl.lit = 0;
}
static void StlFree(void)  // everything on the device: a reset, another device, the row Off
{
    StlDrop();
    __try {
        StlRelease(&g_stlRt.surf), StlRelease(&g_stlRt.tex), StlRelease(&g_stlRt.ds);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (LogQuota(&g_stlQ, 10)) Log("see through walls: the faint layer's targets of an older Direct3D device were gone already: forgotten");
    }
    memset(&g_stlRt, 0, sizeof g_stlRt);
    g_stlOn = 0;
}
static void StlFail(const char *what)
{
    void *const dev = DEV;
    char no[96] = "";
    if (g_stlNo.call) _snprintf_s(no, sizeof no, _TRUNCATE, ": %s %lu: %08lX", g_stlNo.call, g_stlNo.n, g_stlNo.hr), g_stlNo.call = NULL;
    if (!dev || ((HRESULT(STDMETHODCALLTYPE *)(void *))VT(dev, 3 /*TestCooperativeLevel*/))(dev) != 0) return;  // a lost device: it comes back
    if (++g_stlBad >= 3) g_stlOff = 1;
    if (LogQuota(&g_stlQ, 10)) Log("see through walls: the faint layer: %s%s (%d of 3)%s", what, no, g_stlBad, g_stlOff ? ": walls go completely for this session" : ": the wall is gone completely in this picture");
}
static int StlMake(void *dev)  // our picture and its depth, as large as the game's target. 0 = no layer
{
    FxSurfDesc8 d, z;
    void *rt = NULL, *ds = NULL;
    int ok;
    memset(&d, 0, sizeof d), memset(&z, 0, sizeof z);
    ok = STL_OK(((GetSurf_t)VT(dev, STLV_GETRT))(dev, &rt), "GetRenderTarget", 0) && rt && STL_OK(((GetSurf_t)VT(dev, STLV_GETDS))(dev, &ds), "GetDepthStencilSurface", 0) && ds &&
         STL_OK(((FxGetDesc_t)VT(rt, 8))(rt, &d), "GetDesc", 0) && STL_OK(((FxGetDesc_t)VT(ds, 8))(ds, &z), "GetDesc", 1) && d.w >= 16 && d.h >= 16;
    if (rt) ((Release_t)VT(rt, VT_RELEASE))(rt);
    if (ds) ((Release_t)VT(ds, VT_RELEASE))(ds);
    if (!ok) { StlFail("the game's target could not be read"); return 0; }
    if (!g_stlPart && !(g_stlPart = (StlPart *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, STL_PARTS * sizeof *g_stlPart))) return 0;
    if (g_stlRt.tex && g_stlRt.dev == dev && g_stlRt.w == d.w && g_stlRt.h == d.h && g_stlRt.zf == z.fmt) return 1;
    StlFree();
    if (!STL_OK(((SpCreateTex_t)VT(dev, SPV_CREATETEX))(dev, d.w, d.h, 1, 1 /*RENDERTARGET*/, 21 /*A8R8G8B8*/, 0 /*DEFAULT*/, &g_stlRt.tex), "CreateTexture", d.w) || !g_stlRt.tex) g_stlRt.tex = NULL, ok = 0;
    if (ok && (!STL_OK(((StlLevel_t)VT(g_stlRt.tex, STLV_SURF))(g_stlRt.tex, 0, &g_stlRt.surf), "GetSurfaceLevel", 0) || !g_stlRt.surf)) g_stlRt.surf = NULL, ok = 0;
    if (ok && (!STL_OK(((StlMakeDs_t)VT(dev, STLV_MAKEDS))(dev, d.w, d.h, z.fmt, 0, &g_stlRt.ds), "CreateDepthStencilSurface, format", z.fmt) || !g_stlRt.ds)) g_stlRt.ds = NULL, ok = 0;
    if (!ok) { StlFree(), StlFail("its picture or its depth buffer could not be made"); return 0; }
    g_stlRt.dev = dev, g_stlRt.w = d.w, g_stlRt.h = d.h, g_stlRt.zf = z.fmt;
    LogV("see through walls: the faint layer's targets made: %ux%u (%.1f MB)", d.w, d.h, (double)d.w * d.h * 8.0 / 1048576.0);
    return 1;
}
// walls.inc StwFrame: this picture's groups are known; act: something goes
static void StlFrame(void *dev, int act, int look)
{
    const LONG since = g_fxFrame - g_stlSeen;
    g_stlNo.call = NULL;
    if (g_stl.n || g_stl.bad) StlDrop();  // (the late call of that picture never came, or the room is drawn for another view: that view's walls do not lie over this one)
    g_stlOn = act && !look && g_stlFaint > 0 && !g_stlOff && since > 0 && since <= 2 && StlMake(dev);  // (our call stands and has not been here yet in this picture)
}
static int StlStays(int level, int big, float near_)  // near_ (v3.109.0 WALLS): 0 .. 1, ShowNear. How much of it is there, 0 .. 255. level: how far it is gone; big: how far the large one is gone that it is or hangs on (0: it is small)
{
    const float gone = level > 0 ? (float)(level - 1) / 254.0f : 0.0f, faint = big > 0 ? 0.01f * (float)g_stlFaint * (float)(big - 1) / 254.0f * near_ : 0.0f;
    return (int)(255.0f * (1.0f - gone + faint) + 0.5f);  // (a poster that began to go before its wall: no jump when that follows)
}
// The part as it stands on the device now; its pieces follow by StlPiece. 0 = it goes completely
static int StlNone(int why) { g_stl.bad = why, g_stl.frame = g_fxFrame; return 0; }  // never half a wall: no layer in this picture. 1 = refused, 2 = too much
// v3.109.0 WALLS: while the lantern has a light pass of its own, the rooms' shader leaves it out, and that pass lights only what stands whole: a wall or floor lost
// the lantern's light in the first picture of its way (0.004 gone) and lay as a black pane over the view, a quarter of all light away, until it stood again.
// Now the pass lights our picture, too, with the same shadows on it (StlLitBegin, StlLitEnd: lantern_pass.inc LpaPass). The way before that, the light from the
// rooms' shader, was worse: it knows no shadow, so a post in the dark lit up in the picture in which it began to go (3:1: the light of the view 12 -> 21).
// What looks away from the lantern is black in Pitch Black, before it goes and on its way: nothing of that stays (DrkPane).
static const float *DrkLampAt(void);  // where the lantern is, NULL: it has no light pass of its own in this picture
static float DrkPane(float lit);      // lit 0 .. 1 (ShowLitOf): this much of the faint share stays
static int StlTake(void *dev, DWORD type, UINT low, UINT nv)
{
    StlPart *q;
    DWORD ps = 0, op1 = 1;
    void *zs = NULL;
    int i, bad = 0;
    if (g_stl.bad) return 0;
    if (!g_stl.n) g_stl.frame = g_fxFrame;
    if (g_stl.n >= STL_PARTS) return StlNone(2);
    q = &g_stlPart[g_stl.n];
    memset(q, 0, sizeof *q);
    q->type = type, q->low = low, q->nv = nv, q->run = g_stl.runs, q->lamp = g_stwLamp;
    for (i = 0; i < STL_NR; ++i) if (!STL_OK(STW_GETRS(dev, kStlRs[i], &q->rs[i]), "GetRenderState", kStlRs[i])) return StlNone(1);
    for (i = 0; i < STL_NT; ++i) if (!STL_OK(((SpGetTSS_t)VT(dev, SPV_GETTSS))(dev, 0, kStlTs[i], &q->ts[i]), "GetTextureStageState", kStlTs[i])) return StlNone(1);
    if (!STL_OK(((SpGetTSS_t)VT(dev, SPV_GETTSS))(dev, 1, 1, &op1), "GetTextureStageState, stage 1,", 1) || !STL_OK(((SpGetDW_t)VT(dev, SPV_GETPS))(dev, &ps), "GetPixelShader", 0) ||
        !STL_OK(((SpGetDW_t)VT(dev, SPV_GETVS))(dev, &q->vs), "GetVertexShader", 0) || !STL_OK(((StlConst_t)VT(dev, STLV_GETC))(dev, 0, q->c, STL_NC), "GetVertexShaderConstant", 0)) return StlNone(1);
    if (ps || op1 != 1 /*DISABLE*/) return 0;                                       // (not a map part as we know it)
    if (q->rs[STLR_BLEND] && (q->rs[STLR_SRC] != 5 /*SRCALPHA*/ || (q->rs[STLR_DST] != 6 /*INVSRCALPHA*/ && q->rs[STLR_DST] != 2 /*ONE*/))) return 0;  // (the game's map has only these two, sb24's additive part included: another one goes at once)
    if (!g_stl.n) {
        if (!STL_OK(((Viewport_t)VT(dev, VT_GETVP))(dev, &g_stl.vp), "GetViewport", 0) || !STL_OK(((GetSurf_t)VT(dev, STLV_GETDS))(dev, &zs), "GetDepthStencilSurface", 0) || !zs) return StlNone(1);
        ((Release_t)VT(zs, VT_RELEASE))(zs), g_stl.zs = zs;                          // (compared only)
    }
    if (!STL_OK(((SpGetTex_t)VT(dev, SPV_GETTEX))(dev, 0, &q->tex), "GetTexture", 0)) q->tex = NULL, bad = 1;
    if (!STL_OK(((SpGetStream_t)VT(dev, SPV_GETSTREAM))(dev, 0, &q->vb, &q->stride), "GetStreamSource", 0) || !q->vb) q->vb = NULL, bad = 1;
    if (FAILED(((SpGetStream_t)VT(dev, SPV_GETSTREAM))(dev, 1, &q->vb1, &q->st1))) q->vb1 = NULL, q->st1 = 0;
    if (!STL_OK(((DofGetIdx_t)VT(dev, STWV_GETIDX))(dev, &q->ib, &q->base), "GetIndices", 0) || !q->ib) q->ib = NULL, bad = 1;
    if (bad) { StlPartFree(q); return StlNone(1); }
    ++g_stl.n;
    return 1;
}
static void StlPiece(UINT at, UINT prims, int a)  // of the part taken last; neighbours with the same share are one draw
{
    StlPart *const q = &g_stlPart[g_stl.n - 1];
    StlRun *r = q->runs ? &g_stlRun[g_stl.runs - 1] : NULL;
    if (a <= 0 || !prims) return;
    if (r && r->a == a && q->type == 4 && r->at + 3 * r->prims == at) { r->prims += prims; return; }
    if (g_stl.runs >= STL_RUNS) { StlNone(2); return; }
    r = &g_stlRun[g_stl.runs++], ++q->runs;
    r->at = at, r->prims = prims, r->a = a;
}

// ---------------------------------------------------------------- the late call
static void StlTs(void *dev, DWORD stage, DWORD s, DWORD v) { ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, stage, s, v); }
static void StlLet(void)  // what StlSave holds
{
    int i;
    for (i = 0; i < 2; ++i) StlRelease(&g_stlKeep.tex[i]), StlRelease(&g_stlKeep.vb[i]);
    StlRelease(&g_stlKeep.ib), StlRelease(&g_stlKeep.rt), StlRelease(&g_stlKeep.ds);
}
static int StlSave(void *dev)  // 0 = a query failed: nothing is touched
{
    int i, bad = 0;
    memset(&g_stlKeep, 0, sizeof g_stlKeep);
    for (i = 0; i < STL_NR; ++i) bad |= !STL_OK(STW_GETRS(dev, kStlRs[i], &g_stlKeep.rs[i]), "GetRenderState", kStlRs[i]);
    for (i = 0; i < STL_NR2; ++i) bad |= !STL_OK(STW_GETRS(dev, kStlRs2[i], &g_stlKeep.rs2[i]), "GetRenderState", kStlRs2[i]);
    for (i = 0; i < STL_NT; ++i) bad |= !STL_OK(((SpGetTSS_t)VT(dev, SPV_GETTSS))(dev, 0, kStlTs[i], &g_stlKeep.ts[i]), "GetTextureStageState", kStlTs[i]);
    for (i = 0; i < STL_NT2; ++i) bad |= !STL_OK(((SpGetTSS_t)VT(dev, SPV_GETTSS))(dev, kStlTs2[i][0], kStlTs2[i][1], &g_stlKeep.ts2[i]), "GetTextureStageState, 32 x stage +", 32 * kStlTs2[i][0] + kStlTs2[i][1]);
    bad |= !STL_OK(((SpGetDW_t)VT(dev, SPV_GETVS))(dev, &g_stlKeep.vs), "GetVertexShader", 0) || !STL_OK(((SpGetDW_t)VT(dev, SPV_GETPS))(dev, &g_stlKeep.ps), "GetPixelShader", 0);
    bad |= !STL_OK(((StlConst_t)VT(dev, STLV_GETC))(dev, 0, g_stlKeep.c, STL_NC), "GetVertexShaderConstant", 0) || !STL_OK(((Viewport_t)VT(dev, VT_GETVP))(dev, &g_stlKeep.vp), "GetViewport", 0);
    for (i = 0; i < 2 && !bad; ++i) {
        if (!STL_OK(((SpGetTex_t)VT(dev, SPV_GETTEX))(dev, (DWORD)i, &g_stlKeep.tex[i]), "GetTexture", i)) g_stlKeep.tex[i] = NULL, bad = 1;
        if (!STL_OK(((SpGetStream_t)VT(dev, SPV_GETSTREAM))(dev, (UINT)i, &g_stlKeep.vb[i], &g_stlKeep.st[i]), "GetStreamSource", i)) g_stlKeep.vb[i] = NULL, bad = 1;
    }
    if (!bad && !STL_OK(((DofGetIdx_t)VT(dev, STWV_GETIDX))(dev, &g_stlKeep.ib, &g_stlKeep.base), "GetIndices", 0)) g_stlKeep.ib = NULL, bad = 1;
    if (!bad && (!STL_OK(((GetSurf_t)VT(dev, STLV_GETRT))(dev, &g_stlKeep.rt), "GetRenderTarget", 0) || !g_stlKeep.rt)) g_stlKeep.rt = NULL, bad = 1;
    if (!bad && (!STL_OK(((GetSurf_t)VT(dev, STLV_GETDS))(dev, &g_stlKeep.ds), "GetDepthStencilSurface", 0) || !g_stlKeep.ds)) g_stlKeep.ds = NULL, bad = 1;
    if (bad) { StlLet(); return 0; }
    return g_stlKeep.saved = 1;
}
static void StlStencil(void *dev, DWORD func, DWORD ref, DWORD mask, DWORD pass, DWORD write)  // (what fails either test: kept)
{
    STW_SETRS(dev, 52, 1), STW_SETRS(dev, 53, 1), STW_SETRS(dev, 54, 1), STW_SETRS(dev, 55, pass), STW_SETRS(dev, 56, func), STW_SETRS(dev, 57, ref), STW_SETRS(dev, 58, mask), STW_SETRS(dev, 59, write);
}
static int StlQuad(void *dev, int over, DWORD zero, int a)  // over the room's viewport. over: our picture, where it is marked (a: its share; 0: its own alpha says it); zero: these bits go
{
    static const BYTE kX[6] = { 0, 1, 0, 1, 1, 0 }, kY[6] = { 0, 0, 1, 0, 1, 1 };
    SpVtx v[6];
    int i;
    for (i = 0; i < 6; ++i) {
        v[i].x = (float)(g_stl.vp.x + (kX[i] ? g_stl.vp.w : 0)) - 0.5f, v[i].y = (float)(g_stl.vp.y + (kY[i] ? g_stl.vp.h : 0)) - 0.5f, v[i].z = 0.0f, v[i].rhw = 1.0f, v[i].c = 0xFFFFFFFF;
        v[i].u = (v[i].x + 0.5f) / (float)g_stlRt.w, v[i].v = (v[i].y + 0.5f) / (float)g_stlRt.h;
    }
    STW_SETRS(dev, 7, 0), STW_SETRS(dev, 14, 0), STW_SETRS(dev, 15, 0), STW_SETRS(dev, 22, 1), STW_SETRS(dev, 28, 0), STW_SETRS(dev, 9, 2), STW_SETRS(dev, 128, 0), STW_SETRS(dev, 152, 0);
    STW_SETRS(dev, 168, over ? 7 : 0), STW_SETRS(dev, 27, over != 0), STW_SETRS(dev, 19, 5), STW_SETRS(dev, 20, 6), STW_SETRS(dev, 60, (DWORD)a << 24);
    if (over) StlStencil(dev, 3 /*EQUAL*/, STW_BIT, STW_BIT, zero ? 2 /*ZERO*/ : 1 /*KEEP*/, zero);
    else StlStencil(dev, 8 /*ALWAYS*/, 0, 0xFF, 2, zero);
    StlTs(dev, 0, 1, 2 /*SELECTARG1*/), StlTs(dev, 0, 2, over ? 2 /*TEXTURE*/ : 0 /*DIFFUSE*/), StlTs(dev, 0, 4, 2), StlTs(dev, 0, 5, over && !a ? 2 : 3 /*TFACTOR*/);
    StlTs(dev, 0, 11, 0), StlTs(dev, 0, 13, 3 /*CLAMP*/), StlTs(dev, 0, 14, 3), StlTs(dev, 0, 16, 1 /*POINT*/), StlTs(dev, 0, 17, 1), StlTs(dev, 0, 18, 0), StlTs(dev, 0, 24, 0);
    StlTs(dev, 1, 1, 1 /*DISABLE*/), StlTs(dev, 1, 4, 1);
    if (!STL_OK(((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0), "SetPixelShader", 0) || !STL_OK(((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144), "SetVertexShader", 0x144)) return 0;  // XYZRHW | DIFFUSE | TEX1
    if (FAILED(((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, over ? g_stlRt.tex : NULL)) && over) return 0;  // (never with another texture over the picture)
    return STL_OK(((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4, 2, v, sizeof(SpVtx)), "DrawPrimitiveUP", over);
}
static void StlBack(void *dev)  // every way out: all as it was
{
    int i;
    if (!g_stlKeep.saved) return;
    if (g_stlKeep.mark) {  // (left by a refusal or a fault)
        g_stlKeep.mark = 0;
        ((StlSetRt_t)VT(dev, STLV_SETRT))(dev, g_stlKeep.rt, g_stlKeep.ds);
        ((Viewport_t)VT(dev, STLV_SETVP))(dev, &g_stl.vp);
        if (!StlQuad(dev, 0, STW_BIT | STL_BLEND, 0)) StlFail("its marks could not be taken away");
    }
    g_stlKeep.saved = 0;
    for (i = 0; i < 2; ++i) ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, (DWORD)i, NULL);
    ((StlSetRt_t)VT(dev, STLV_SETRT))(dev, g_stlKeep.rt, g_stlKeep.ds);
    ((Viewport_t)VT(dev, STLV_SETVP))(dev, &g_stlKeep.vp);
    for (i = 0; i < 2; ++i) {
        ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, (DWORD)i, g_stlKeep.tex[i]);
        ((SpSetStream_t)VT(dev, SPV_SETSTREAM))(dev, (UINT)i, g_stlKeep.vb[i], g_stlKeep.st[i]);
    }
    ((DofSetIdx_t)VT(dev, STWV_SETIDX))(dev, g_stlKeep.ib, g_stlKeep.base);
    ((StlConst_t)VT(dev, STLV_SETC))(dev, 0, g_stlKeep.c, STL_NC);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, g_stlKeep.vs), ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, g_stlKeep.ps);
    for (i = 0; i < STL_NT; ++i) StlTs(dev, 0, kStlTs[i], g_stlKeep.ts[i]);
    for (i = 0; i < STL_NT2; ++i) StlTs(dev, kStlTs2[i][0], kStlTs2[i][1], g_stlKeep.ts2[i]);
    for (i = 0; i < STL_NR; ++i) STW_SETRS(dev, kStlRs[i], g_stlKeep.rs[i]);
    for (i = 0; i < STL_NR2; ++i) STW_SETRS(dev, kStlRs2[i], g_stlKeep.rs2[i]);
    STW_SETRS(dev, 47, 0);
    StlLet();
}
enum { STLW_PICTURE, STLW_ALPHA, STLW_MARK, STLW_DIRECT };  // into our picture; its alpha alone; the marks; a blended piece on the game's target
static int StlPlay(void *dev, const StlPart *q, int what, int one)  // one: every piece has the same share. 0 = refused
{
    const int blend = q->rs[STLR_BLEND] != 0;
    int i, k;
    if (!q->runs) return 1;
    if (!STL_OK(((StlConst_t)VT(dev, STLV_SETC))(dev, 0, (void *)q->c, STL_NC), "SetVertexShaderConstant", 0) || !STL_OK(((SpSetDW_t)VT(dev, SPV_SETVS))(dev, q->vs), "SetVertexShader", q->vs) ||
        !STL_OK(((SpSetStream_t)VT(dev, SPV_SETSTREAM))(dev, 0, q->vb, q->stride), "SetStreamSource, stride", q->stride) ||
        !STL_OK(((DofSetIdx_t)VT(dev, STWV_SETIDX))(dev, q->ib, q->base), "SetIndices, base", q->base) || !STL_OK(((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, q->tex), "SetTexture", 0)) return 0;
    ((SpSetStream_t)VT(dev, SPV_SETSTREAM))(dev, 1, q->vb1, q->st1);  // (a part without lights has none)
    for (i = 0; i < STL_NR; ++i) STW_SETRS(dev, kStlRs[i], q->rs[i]);
    for (i = 0; i < STL_NT; ++i) StlTs(dev, 0, kStlTs[i], q->ts[i]);
    STW_SETRS(dev, 7, 1), STW_SETRS(dev, 14, what == STLW_PICTURE && !blend);
    if (what == STLW_PICTURE) {
        // (a part without an alpha test writes its share together with its colours; else the alpha is still needed for the test)
        const int both = !one && !blend && !q->rs[STLR_TEST];
        STW_SETRS(dev, 168, both ? 15 : 7);
        if (both) StlTs(dev, 0, 4, 2 /*SELECTARG1*/), StlTs(dev, 0, 5, 3 /*TFACTOR*/);
    } else if (what == STLW_ALPHA) {
        STW_SETRS(dev, 168, 8), STW_SETRS(dev, 15, 0), STW_SETRS(dev, 23, 3 /*EQUAL*/), STW_SETRS(dev, 28, 0);
        StlTs(dev, 0, 4, 2), StlTs(dev, 0, 5, 3);
    } else if (what == STLW_MARK) STW_SETRS(dev, 168, 0);
    else {
        STW_SETRS(dev, 168, 7);
        StlTs(dev, 1, 2, 1 /*CURRENT*/), StlTs(dev, 1, 4, 4 /*MODULATE*/), StlTs(dev, 1, 5, 1), StlTs(dev, 1, 6, 3), StlTs(dev, 2, 1, 1), StlTs(dev, 2, 4, 1), StlTs(dev, 1, 1, 2 /*SELECTARG1*/);
    }
    for (i = 0, k = 1; i < q->runs && k; ++i) {
        const StlRun *const r = &g_stlRun[q->run + i];
        STW_SETRS(dev, 60, (DWORD)r->a << 24 | (q->rs[STLR_TF] & 0xFFFFFF));
        if (what == STLW_DIRECT) {  // (the test asks the same as in the game, and nothing that cannot be seen takes the place)
            STW_SETRS(dev, 15, 1);
            if (q->rs[STLR_TEST]) STW_SETRS(dev, 24, (q->rs[STLR_REF] & 255) * (DWORD)r->a / 255);
            else STW_SETRS(dev, 24, 0), STW_SETRS(dev, 25, 5 /*GREATER*/);
        }
        k = STL_OK(((StwDip_t)VT(dev, STWV_DIP))(dev, q->type, q->low, q->nv, r->at, r->prims), "DrawIndexedPrimitive, primitives", r->prims);
    }
    if (what == STLW_DIRECT) StlTs(dev, 1, 1, 1), StlTs(dev, 1, 4, 1);
    return k;
}
// The solid parts and what lies on them, from number `from` on, into our picture; it stays the target. one: every piece has the same share. 0 = refused
static int StlPicture(void *dev, int from, int one)
{
    int i;
    DWORD far_ = 0;
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    STW_SETRS(dev, 29, 0), STW_SETRS(dev, 137, 0), STW_SETRS(dev, 171, 1 /*ADD*/), STW_SETRS(dev, 52, 0), STW_SETRS(dev, 47, 0);
    StlTs(dev, 1, 1, 1 /*DISABLE*/), StlTs(dev, 1, 4, 1), ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, NULL), ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 1, NULL);
    for (i = 0; i < g_stl.n; ++i) if (g_stlPart[i].runs && !g_stlPart[i].rs[STLR_BLEND]) far_ = g_stlPart[i].rs[STLR_ZF] == 4 || g_stlPart[i].rs[STLR_ZF] == 2;  // (the game's depth runs backwards: 0 is far)
    if (!STL_OK(((StlSetRt_t)VT(dev, STLV_SETRT))(dev, g_stlRt.surf, g_stlRt.ds), "SetRenderTarget, ours", 0) || !STL_OK(((Viewport_t)VT(dev, STLV_SETVP))(dev, &g_stl.vp), "SetViewport", 0) ||
        (!from && !STL_OK(((StlClear_t)VT(dev, STLV_CLEAR))(dev, 0, NULL, 3 /*TARGET | ZBUFFER*/, 0, far_ ? 1.0f : 0.0f, 0), "Clear", 3))) return 0;
    for (i = from; i < g_stl.n; ++i) if (!g_stlPart[i].rs[STLR_BLEND] && !StlPlay(dev, &g_stlPart[i], STLW_PICTURE, one)) return 0;
    for (i = from; i < g_stl.n; ++i) if (!one && !g_stlPart[i].rs[STLR_BLEND] && g_stlPart[i].rs[STLR_TEST] && !StlPlay(dev, &g_stlPart[i], STLW_ALPHA, one)) return 0;
    for (i = from; i < g_stl.n; ++i) if (g_stlPart[i].rs[STLR_BLEND] && !StlPlay(dev, &g_stlPart[i], STLW_PICTURE, one)) return 0;
    return 1;
}
// v3.109.0 WALLS: the lantern's own light pass, behind its work on the scene (lantern_pass.inc LpaPass). 1 = our picture is drawn and is the target, with its own
// depth and stencil: the caller lights it as it lit the scene, and calls StlLitEnd in any case. 0 = nothing to light, or refused: the layer comes without that light
static int g_stlLitBad;
static int StlLitBegin(void *dev)
{
    int i, some = 0;
    if (g_stlLitBad >= 3 || !g_stlOn || g_stlOff || g_stl.bad || g_stl.lit || g_stl.frame != g_fxFrame || g_stlRt.dev != dev || !g_stlRt.tex) return 0;
    for (i = 0; i < g_stl.n; ++i) some |= g_stlPart[i].runs && g_stlPart[i].lamp && !g_stlPart[i].rs[STLR_BLEND];
    if (!some || !StlSave(dev)) return 0;
    if (g_stlKeep.ds == g_stl.zs && StlPicture(dev, 0, 0)) return 1;
    ++g_stlLitBad, StlBack(dev);
    return 0;
}
static void StlLitEnd(void *dev, int ok)  // all as before StlLitBegin
{
    if (ok) g_stl.lit = g_stl.n;
    else if (++g_stlLitBad == 3 && LogQuota(&g_stlQ, 10)) Log("see through walls: the lantern's light on the faint layer was refused three times: it comes without it for this session");
    StlBack(dev);
}
static int StlDraw(void *dev)  // 0 = the device refused something
{
    int i, share = -1, one = !g_stl.lit, solid = 0, blended = 0;
    if (g_stlRt.dev != dev || !g_stlRt.tex || g_stlKeep.ds != g_stl.zs) return 0;  // (the room was drawn into another depth buffer)
    for (i = 0; i < g_stl.runs; ++i) {
        if (share < 0) share = g_stlRun[i].a;
        if (g_stlRun[i].a != share) one = 0;
    }
    if (share < 0) return 1;
    for (i = 0; i < g_stl.n; ++i) if (g_stlPart[i].runs) {
        if (g_stlPart[i].rs[STLR_BLEND]) ++blended;
        else ++solid;
    }
    if (solid && g_stl.lit < g_stl.n && !StlPicture(dev, g_stl.lit, one)) return 0;  // (what the lantern has lit is there already)
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    STW_SETRS(dev, 29, 0), STW_SETRS(dev, 137, 0), STW_SETRS(dev, 171, 1 /*ADD*/), STW_SETRS(dev, 52, 0), STW_SETRS(dev, 47, 0);
    StlTs(dev, 1, 1, 1 /*DISABLE*/), StlTs(dev, 1, 4, 1), ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, NULL), ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 1, NULL);
    if (solid && !STL_OK(((StlSetRt_t)VT(dev, STLV_SETRT))(dev, g_stlKeep.rt, g_stlKeep.ds), "SetRenderTarget, the game's", 0)) return 0;
    if (!STL_OK(((Viewport_t)VT(dev, STLV_SETVP))(dev, &g_stl.vp), "SetViewport", 0)) return 0;
    g_stlKeep.mark = 1;
    if (!StlQuad(dev, 0, STW_BIT | STL_BLEND, 0)) return 0;  // (whatever the shadows left in our bits)
    if (solid) {
        StlStencil(dev, 8 /*ALWAYS*/, STW_BIT, 0xFF, 3 /*REPLACE*/, STW_BIT);
        for (i = 0; i < g_stl.n; ++i) if (!g_stlPart[i].rs[STLR_BLEND] && !StlPlay(dev, &g_stlPart[i], STLW_MARK, one)) return 0;
        if (!StlQuad(dev, 1, blended ? 0 : STW_BIT, one ? share : 0)) return 0;
    }
    if (blended) {
        StlStencil(dev, 3 /*EQUAL*/, 0, STW_BIT | STL_BLEND, 6 /*INVERT*/, STL_BLEND);
        for (i = 0; i < g_stl.n; ++i) if (g_stlPart[i].rs[STLR_BLEND] && !StlPlay(dev, &g_stlPart[i], STLW_DIRECT, one)) return 0;
        if (!StlQuad(dev, 0, STW_BIT | STL_BLEND, 0)) return 0;
    }
    g_stlKeep.mark = 0;
    return 1;
}
static void StlLate(void)  // dof.inc DofFrameC, once a picture
{
    void *const dev = DEV;
    int r = 1;
    g_stlSeen = g_fxFrame;
    if (g_stl.bad == 1 && g_stl.frame == g_fxFrame) StlFail("a part could not be written down");
    else if (g_stl.bad && LogQuota(&g_stlQ, 10)) Log("see through walls: the faint layer: more than %d parts or %d pieces: the wall is gone completely", STL_PARTS, STL_RUNS);
    if (!g_stl.n || g_stl.bad) { StlDrop(); return; }
    if (!dev || dev != g_stlRt.dev || g_stl.frame != g_fxFrame || g_stlOff || g_stwFault) { StlDrop(); return; }
    __try {
        __try {
            r = StlSave(dev) && StlDraw(dev);
        } __finally {
            StlBack(dev);
        }
        if (!r) StlFail("the device refused a step of it");
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_stlOff = 1, g_stlKeep.saved = 0;
        LogAnomaly("see through walls", "a fault in the faint layer: walls go completely for this session");
    }
    StlDrop();
}
