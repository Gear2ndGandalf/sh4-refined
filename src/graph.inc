// v3.78 GR378 (S2b): the graph of the Chances pages (graph_sim.h) drawn over the Options backdrop.
// The pages (the Options code, the game thread) call GraphSet(&in) every time they want a graph and GraphOff() on every page
// without one; hkFxPageFrame (screenfx.inc, 0x526A53: the page frame, under the page text, where FxPanels draws) calls
// GraphDrawC once a frame. in->x / y / w / h are canvas units (the 512 x 448 interface canvas, mapped as FxPanel does: the
// 4:3 area squeezed by SH4WM_Scale2D, centred). GrBuild runs only when the GrIn or the mapping changed; the built vertex list is
// kept. One DrawPrimitiveUP per batch of GR_BATCH_VTX vertices, untextured, diffuse colour and alpha (HbFlush / FxPanel's
// states), every state put back by FxRestore. A fault turns the graph off for the session (the pages keep their rows).
// Needs graph_sim.h (perfhud_sim.h's font) and screenfx.inc's helpers: included after screenfx.inc.
#include "graph_sim.h"

typedef char GrVtxIsSpVtx[sizeof(GrVtx) == sizeof(SpVtx) && offsetof(GrVtx, c) == offsetof(SpVtx, c) &&
                          offsetof(GrVtx, u) == offsetof(SpVtx, u) && offsetof(GrVtx, rhw) == offsetof(SpVtx, rhw) ? 1 : -1];

static GrIn g_grIn;                 // the graph asked for (a copy; its strings are the caller's static tables)
static GrTri g_grTri[GR_MAX_TRI];   // GrBuild's output (canvas units)
static GrLabel g_grLab[GR_MAX_LABEL];
static GrOut g_grOut;
static GrVtx g_grV[GR_MAX_VTX];     // the pixel vertices (kept between frames)
static int g_grNv;                  // vertices in g_grV
static int g_grOn;                  // GraphSet called, GraphOff not since
static int g_grLp = -1;             // v3.79 R2: the logical page the graph was set for (drawn only while that page is shown)
static int g_grDirty;               // the GrIn changed: rebuild
static int g_grDead;                // a fault: off for the session
static float g_grKey[3];            // the mapping the list was built for: back buffer w, h and the 2D squeeze
static int g_grFrames;              // frames drawn (the log line)

static void GraphSet(const GrIn *in, int lp)
{
    if (!in || g_grDead) return;
    g_grLp = lp;  // v3.79 R2
    if (!g_grOn || memcmp(&g_grIn, in, sizeof g_grIn) != 0) {
        memcpy(&g_grIn, in, sizeof g_grIn);
        g_grDirty = 1;
    }
    g_grOn = 1;
}
static void GraphOff(void)
{
    g_grOn = 0;
    g_grLp = -1;  // v3.79 R2
}

// the canvas -> pixel map of FxPanel: x = w/2 + (cx - 256) * w / (512 S), y = cy * h / 448
static int GraphMap(GrMap *m, float w, float h, float S)
{
    const float s = S > 0.0f ? S : 1.0f;
    if (!(w >= 64.0f) || !(h >= 64.0f) || w > 16384.0f || h > 16384.0f || !(s < 8.0f)) return 0;
    m->sx = w / (512.0f * s), m->sy = h / 448.0f;
    m->ox = 0.5f * w - 256.0f * m->sx, m->oy = 0.0f;
    return 1;
}

// v3.106.0 CHP: one list of untextured triangles with the page's fade (a256 of 256) over the back buffer, every state put back: the graph and the
// window of the Chances pages (chpwin.inc). 1 = drawn, 0 = not now (nothing to draw, not the back buffer), -1 = it faulted
static int GraphBatch(void *dev, const GrVtx *v, int nv, int a256)
{
    static GrVtx s_fv[GR_BATCH_VTX];  // v3.79 R2: one batch with the fade applied
    FxSaved sv;
    int faulted = 0, b;
    if (nv < 3 || !FxOnBackBuffer(dev) || !FxSave(dev, &sv, 0)) return 0;
    __try {
        FxBase(dev);
        ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
        ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);
        ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, NULL);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 2 /*SELECTARG1*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 0 /*DIFFUSE*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 2 /*SELECTARG1*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 0 /*DIFFUSE*/);
        ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 27 /*ALPHABLENDENABLE*/, 1);
        ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 19 /*SRCBLEND*/, 5 /*SRCALPHA*/);
        ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 20 /*DESTBLEND*/, 6 /*INVSRCALPHA*/);
        for (b = 0; b < nv; b += GR_BATCH_VTX) {
            const int n = nv - b < GR_BATCH_VTX ? nv - b : GR_BATCH_VTX;
            const GrVtx *src = &v[b];
            if (a256 < 256) GrScaleAlpha(s_fv, src, n, a256), src = s_fv;  // v3.79 R2
            ((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, (UINT)(n / 3), src, sizeof(SpVtx));
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        faulted = 1;
    }
    __try {
        FxRestore(dev, &sv);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        faulted = 1;
    }
    return faulted ? -1 : 1;
}

static void GraphDraw(void)
{
    void *const dev = DEV;
    const float W = FxW(), H = FxH(), S = SH4WM_Scale2D();
    static int s_logged;
    GrMap map;
    int faulted, a256;
    if (!GrShown(g_grOn, g_grLp, g_lpage) || g_grDead || !dev || !GraphMap(&map, W, H, S)) return;  // v3.79 R2: the page it was built for
    if (*(volatile int *)0x12E3E2C == 1) return;  // the pause picture is copied now: not drawn into it (as PerfDrawC)
    if (g_grDirty || g_grKey[0] != W || g_grKey[1] != H || g_grKey[2] != S) {
        int lost = 0;
        g_grOut.tri = g_grTri, g_grOut.triCap = GR_MAX_TRI, g_grOut.lab = g_grLab, g_grOut.labCap = GR_MAX_LABEL;
        GrBuild(&g_grIn, &g_grOut);
        g_grNv = GrToPixels(&g_grOut, &map, g_grV, GR_MAX_VTX, &lost);
        g_grNv -= g_grNv % 3;
        g_grDirty = 0, g_grKey[0] = W, g_grKey[1] = H, g_grKey[2] = S;
        if (g_grOut.overflow || lost) {
            static volatile LONG s_q;
            if (LogQuota(&s_q, 3)) LogAnomaly("graph", "style %d: %d triangle(s) / rectangle(s) did not fit (overflow %d)", g_grIn.style, lost, g_grOut.overflow);
        }
        if (!s_logged++)
            LogV("graph: first graph (style %d, %d triangles, %d labels, %d vertices; canvas %.0f,%.0f %.0fx%.0f -> pixels %.0f,%.0f %.0fx%.0f of %.0fx%.0f)",
                 g_grIn.style, g_grOut.nTri, g_grOut.nLab, g_grNv, g_grIn.x, g_grIn.y, g_grIn.w, g_grIn.h, map.ox + g_grIn.x * map.sx,
                 map.oy + g_grIn.y * map.sy, g_grIn.w * map.sx, g_grIn.h * map.sy, W, H);
    }
    a256 = GrFadeA256(*(volatile int *)0x137F98C);  // v3.79 R2: the page fades in and out with the game's global fade ([0x137F98C], 0 .. 0x80)
    if (a256 <= 0) return;
    faulted = GraphBatch(dev, g_grV, g_grNv, a256);  // v3.106.0 CHP: the drawing itself is a function of its own
    if (!faulted) return;
    if (faulted < 0) {
        g_grDead = 1, g_grOn = 0;
        LogAnomaly("graph", "the graph draw faulted: no graph for the rest of the session (the pages keep their rows)");
        return;
    }
    ++g_grFrames;
}
// called from hkFxPageFrame (screenfx.inc), after FxBackdropFilter and its panels
static void ChpWinDrawC(void);  // v3.106.0 CHP: chpwin.inc
static void __cdecl GraphDrawC(void)
{
    ChpWinDrawC();  // v3.106.0 CHP: the window of Item Drops, World Items, Enemy Spawns: the same place, the same way (no page shows both)
    __try {
        GraphDraw();
    } __except (EXCEPTION_EXECUTE_HANDLER) {  // the setup above the guarded draw (the build, the device query)
        if (!g_grDead) LogAnomaly("graph", "the graph set-up faulted: no graph for the rest of the session");
        g_grDead = 1, g_grOn = 0, g_grLp = -1;
    }
}
