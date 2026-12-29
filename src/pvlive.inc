// ================================================================ v3.86 PV2: Preview Live with live Fog and Depth of Field rows
// The user (2026-12-25): "Some effects darkness and fog are not represented in our Stock and Live preview screenshots." A pause's own
// picture (grabbed at 0x4EFBFD) has the fog, its lamp glow and the depth of field of that frame in it. So at the capture frame's hook
// 0x4EFBCA, BEFORE FogFrame and DofFrame (dof.inc DofFrameC: PvvBegin), two small targets are kept once: the scene's picture (at most
// 1280 x 720) and its depth (PVV_N depth-tested quads into depth of field's own full-size map, drawn down). The page reads the depth
// back the first time a row needs it, and lets that target go; pvfog.inc then draws the Fog rows as on a still picture, with the light
// grid's glow (its lamps kept at their call, each dimmed by the NEW fog: unit LT's rule) over it. While the rows ask for exactly what
// the pause has, its own picture stays, untouched. F7 keeps the same depth beside its picture (.depth), and the picture's DDS header
// says when a fog or a blur is inside it (nothing is drawn a second time). All of it goes when the pause ends.
// Not in the kept picture: what the game draws between 0x4EFBCA and 0x4EFBFD besides the lamp glow (its colour filter queue, the grain).
// Included by preview.inc after pvfog.inc. A fault: off for the session, one line, the page as before. Pure rules: pvlive_sim.h.
#include "pvlive_sim.h"

typedef struct {
    void *dev;
    LONG frame, seq;               // the capture's g_fxFrame; its g_fxPausePicSeq (-1: F7's, or none)
    ShRt pic, map;                 // DEFAULT targets: the picture before the fog and the blur; the depth map (until it is read back)
    float W[PVV_N], holeW;         // the map's quads; the no-depth pixels' depth (<= 0: from the map)
    int f7;                        // F7's frame, not a pause's
    int held;                      // its pause was seen (phase 2): when that ends, all of it goes
    int w, h, tried;               // the map's size; tried: read back (code NULL: unusable)
    unsigned short *code;
    PvdInfo in;
    PvvLampsT lamps;
    int fogHere;                   // play draws fog in this room at all (not Room 302, not a room its probe turned off)
    int fog, dof;                  // baked into the pause's own picture: PvvFogKey (-1 half faded in), the depth of field row's value
    int why;                       // PVVN_*: why nothing was kept
} PvvT;
static PvvT g_pvv = { NULL, -10, -1 };
enum { PVVN_OK, PVVN_OFF, PVVN_MEM, PVVN_SURF, PVVN_CAM, PVVN_DRAW, PVVN_READ, PVVN_N };
static const char *const kPvvWhy[PVVN_N] = { "kept", "the preview's layers are off", "the address space is low", "the frame's surfaces cannot be used",
    "the camera could not be read", "a target or a draw failed", "the depth map could not be read back" };
static int g_pvvOff;               // a fault: off for the session
static int g_pvvBits;              // this frame's own fog / depth of field (PVVB_*, PvvEnd): an F7 picture's record
static unsigned g_pvvDrawn0;       // g_dofDrawn at PvvBegin
static LONG g_pvvLampFrame = -10;  // the frame whose lamps are kept
static LONG g_pvvDecFrame = -10;   // the page's choice: made once a frame
static int g_pvvState, g_pvvSaid = -1;  // PVVS_*; the last one logged
static int g_pvvDiff;              // PVVB_*: the rows ask for another fog / depth of field than the pause's own picture has
static volatile LONG g_pvvQ, g_pvvQ2;
static const char kPvvPath[] = "the paused scene";  // DofPicBuild's name for it

static void PvvFree(void)  // the pause ended, F7 is done, a reset, a fault: everything kept goes
{
    if (g_pvf.pic == 2) PvFogFree();  // (it reads our codes)
    PvRtFree(&g_pvv.pic), PvRtFree(&g_pvv.map);
    free(g_pvv.code);
    memset(&g_pvv, 0, sizeof g_pvv);
    g_pvv.frame = -10, g_pvv.seq = -1;
    g_pvvState = PVVS_SAME, g_pvvSaid = -1;
}
#define PVV_WAIT 120               // frames a kept frame waits for its pause (or for F7's picture) before it goes anyway
static void PvvPauseTick(int paused)  // preview.inc PvFrameEnd, once a frame
{
    if (g_pvv.frame < 0) return;
    if (MfOpen()) { PvvFree(); return; }  // v3.87 M2B: the floating menu came up (from the pause's row): it closes into play, that pause is over
    if (paused) g_pvv.held |= *(volatile int *)0xFD5C20 == 2;
    else if (g_pvv.held || g_fxFrame - g_pvv.frame >= PVV_WAIT) PvvFree();
}
static void PvvLost(void)  // the targets went with a device reset, or with an older device (the codes stay ours)
{
    memset(&g_pvv.pic, 0, sizeof g_pvv.pic), memset(&g_pvv.map, 0, sizeof g_pvv.map);
}
static void PvvFail(const char *why)
{
    if (g_pvvOff) return;
    g_pvvOff = 1;
    __try {
        PvvFree();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        memset(&g_pvv, 0, sizeof g_pvv);
        g_pvv.frame = -10, g_pvv.seq = -1, g_pvvState = PVVS_SAME;
    }
    LogAnomaly("screen effects", "the paused scene's depth for the preview is off for this session: %s (play is not affected)", why);
}
// the Fog rows under a filter as one number; 0 = no fog is drawn (as fog.inc's gate: off, Memo Sketch, Simple Fog under Spirit Vision)
static int PvvFogKey(int f)
{
    const int lv = FogRowGet(0), spec = PvFogSpec(f), cplx = FxrFogStyle() == FXR_STYLE_COMPLEX && !g_fogCplxOff;
    if (FogGateLevel(lv != FTY_OFF ? FOG_LOW : FOG_OFF, spec) == FOG_OFF || f == FXF_SKETCH || (spec == FOGX_SPIRIT && lv == FTY_CUSTOM && !cplx)) return 0;  // v3.89 FB: every kind of fog draws under Spirit Vision
    return 1 | FogKeyNow() << 1 | spec << 24;  // v3.89 FB (below 2^27)
}
// one drawn-down target from src (linear). 1 = drawn
static int PvvShrink(void *dev, const ShRt *r, void *src, void *ds)
{
    DofRt t;
    t.tex = r->tex, t.surf = r->surf, t.w = r->w, t.h = r->h, t.fmt = r->fmt;
    if (!DofTarget(dev, &t, ds)) return 0;
    DofFlatStates(dev);
    DofRs(dev, 168 /*COLORWRITEENABLE*/, 0xF);
    FxSampler(dev, src, 0, 0);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 2 /*TEXTURE*/);
    return SUCCEEDED(DofQuadZ(dev, (float)r->w, (float)r->h, 0.0f, 0xFFFFFFFFu, -1e9f, 1e9f));
}
// the two targets, in the frame before any of our draws. PVVN_*
static int PvvKeep(void *dev, int f7, float p22, float p32)
{
    const char *fail = NULL;
    void *rt, *ds;
    FxSurfDesc8 d;
    Viewport8 vp;
    int i, ok, made = 0, pw, ph;
    float z;
    if (!DofCtxSave(dev, &g_dofCtx, 3)) return PVVN_SURF;
    rt = g_dofCtx.rt, ds = g_dofCtx.ds;
    if (!rt || !ds || FAILED(((FxGetDesc_t)VT(rt, 8))(rt, &d)) || (d.fmt != 21 && d.fmt != 22) || d.w < 64 || d.h < 64 || !DofSurfaces(dev, &d, ds, &fail)) {
        DofCtxRestore(dev);
        return PVVN_SURF;
    }
    PvvMapSize((int)d.w, (int)d.h, &g_pvv.w, &g_pvv.h), PvvPicSize((int)d.w, (int)d.h, &pw, &ph);
    ok = DofRtMake(dev, &g_dofBand, (int)d.w, (int)d.h, 21, "the depth map") && PvRtMake(dev, &g_pvv.map, g_pvv.w, g_pvv.h, 21, "frame's depth", &made);
    g_dofCapOk = g_dofBandOk = g_dofBandCard = 0;  // (depth of field's own capture, right after us, makes them again)
    if (ok && !f7)  // (F7 writes the finished picture itself)
        ok = DofRtMake(dev, &g_dofFull, (int)d.w, (int)d.h, d.fmt, "the scene copy") && PvRtMake(dev, &g_pvv.pic, pw, ph, 22, "picture without its fog", &made) &&
             SUCCEEDED(((FxCopyRects_t)VT(dev, DOFVT_COPYRECTS))(dev, rt, NULL, 0, g_dofFull.surf, NULL)) && PvvShrink(dev, &g_pvv.pic, g_dofFull.tex, ds);
    if (ok && SUCCEEDED(((DofSetRT_t)VT(dev, DOFVT_SETRT))(dev, g_dofBand.surf, ds))) {
        const float w = (float)d.w, h = (float)d.h;
        vp.x = vp.y = 0, vp.w = d.w, vp.h = d.h, vp.minZ = 0.0f, vp.maxZ = 1.0f;
        ((Viewport_t)VT(dev, FXV_SETVP))(dev, &vp);
        ok = SUCCEEDED(((Clear_t)VT(dev, VT_CLEAR))(dev, 0, NULL, 1 /*TARGET*/, PVV_CLEAR, 0.0f, 0));
        DofFlatStates(dev);
        DofRs(dev, 168 /*COLORWRITEENABLE*/, 0xF);
        DofRs(dev, 7 /*ZENABLE*/, 1);
        DofRs(dev, 14 /*ZWRITEENABLE*/, 0);
        DofRs(dev, 23 /*ZFUNC*/, 5 /*GREATER*/);  // (as the fog's slices: a quad colours what lies beyond it)
        for (i = 0; i < PVV_N && ok; ++i) {
            z = DofDepthAt(g_pvv.W[i], p22, p32);
            if (z > 0.0f && z < 1.0f) ok = SUCCEEDED(DofQuadZ(dev, w, h, z, PvvColour(i), -1e9f, 1e9f));
        }
        z = DofDepthAt(DOF_HOLE_W, p22, p32);
        if (ok && z > 0.0f && z < 1.0f) ok = SUCCEEDED(DofQuadZ(dev, w, h, z, PVV_HOLE, -1e9f, 1e9f));
        if (ok) ok = PvvShrink(dev, &g_pvv.map, g_dofBand.tex, ds);
    } else {
        ok = 0;
    }
    DofCtxRestore(dev);
    return ok ? PVVN_OK : PVVN_DRAW;
}
// v3.86 CR (review DEEP_386 1): these draws are ours, not the frame's: the interpolator (FrameMode 1) neither records nor replays them
static int PvvKeepOwn(void *dev, int f7, float a, float b)
{
    int why = PVVN_CAM;
    Interp_OwnBegin();
    __try {
        why = PvvKeep(dev, f7, a, b);
    } __finally {
        Interp_OwnEnd();
    }
    return why;
}
static void PvvBeginC(void *dev)
{
    const int play = FxGameplay(), phase = *(volatile int *)0xFD5C20, capture = *(volatile int *)0x12E3E2C == 1;
    const int f7 = !capture && g_pvF7Armed && g_pvF7Frame == g_fxFrame;
    const int stage = *(volatile int *)0xFD5A90, probe = g_dofProbeState == 2 ? 2 : 1;
    const DWORD room = (DWORD)stage << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF);
    float V[16], P[16], feet[3], pw = 0.0f, fig[2][2] = { { 0 } }, foot[2], head[2], wall;
    int figOk = 0, shown, i, closed;
    Viewport8 vp;
    LARGE_INTEGER t0, t1, qf;
    if (capture && MfOpen()) return;  // v3.87 M2B: the photo of the floating menu's opening is no pause: no page can show it (and an F7 due in it is not taken: PvF7Due says so)
    if ((!capture && !f7) || !play || (phase != 0 && phase != 1) || g_pvv.frame == g_fxFrame || !g_fxPrevHook) return;
    QueryPerformanceFrequency(&qf), QueryPerformanceCounter(&t0);
    PvvFree();
    g_pvv.frame = g_fxFrame, g_pvv.dev = dev, g_pvv.f7 = f7;
    g_pvv.fogHere = FogGate(FOG_HIGH, play, FogCutPhase(g_fogCutscenes, phase), *(volatile int *)0xFD6C78 != 0, FogR302Now(DofIsRoom302(stage), phase), probe, 0, g_fogFailed) == FOGG_ON;
    if (!g_pvOn) { g_pvv.why = PVVN_OFF; return; }
    if (!ShKeepTargets(ShVaMarginMb())) { g_pvv.why = PVVN_MEM; return; }
    g_pvv.why = PVVN_SURF;
    if (!FxOnBackBuffer(dev)) return;
    DofDevCheck(dev), PvDevCheck(dev);
    if (FAILED(((Viewport_t)VT(dev, FXV_GETVP))(dev, &vp)) || vp.w < 64 || vp.h < 64) return;
    g_pvv.why = PVVN_CAM;
    memcpy(V, (const void *)0xF4E720, sizeof V), memcpy(P, (const void *)0xF4E760, sizeof P), memcpy(feet, (const void *)0x10A0F60, sizeof feet);
    shown = DofPlayer(&vp, &pw, fig, &figOk) && pw > 0.0f && FogPlayerShown();
    for (i = 0; i < 2; ++i) {
        const float o = (float)(i ? vp.y : vp.x), s = (float)(i ? vp.h : vp.w);
        foot[i] = (fig[0][i] - o) / s, head[i] = (fig[1][i] - o) / s;
    }
    if (!PvvInfo(V, P, feet, shown ? pw : 0.0f, foot, head, figOk, (unsigned)stage & 0xFFu, &g_pvv.in)) return;
    if (!DofProjOk(*(volatile float *)(0x12E3ED0 + 4 * 10), *(volatile float *)(0x12E3ED0 + 4 * 14))) return;
    if (g_fogK > 0.0f && g_fogAnc > 0.0f) g_pvv.in.anc = g_fogAnc;  // (v3.89 FA: the depth the live fog counts from, when she is not drawn)
    if (shown) FogFloorStep(feet), g_pvv.in.lay = g_fogFlrSt.y - feet[1], g_pvv.in.layOpen = g_fogFlrSt.above, g_pvv.in.fld = g_fogFfd.ok ? &g_fogFfd : NULL, g_pvv.in.layEven = FogFloorEven();  // v3.91 STAIRS; v3.91.2 MISTW: + fld
    PvvPlan(&g_pvv.in, g_pvv.W);
    DofHfRun(dev, room, 0, 0, 1);  // the walls' own depth first (FogFrame and DofFrame then skip it in this frame)
    g_dofHfDoneFrame = g_fxFrame;
    // the no-depth pixels as in play (FogFrame): the probe's far wall; a closed room without one: v3.89 FA: FogHoleW's guess (was no
    // fog on them); else from the map
    closed = g_dofHoleProbed ? DofHolesWhy(g_dofHoleHist, g_dofHoleProbed, g_dofHoles) == DOFH_WALL : DofHfKnownClosed((unsigned long)room);
    wall = g_dofHoleProbed ? DofHoleWallW(g_dofHoleHist, g_dofHoleF, shown ? pw : 0.0f) : 0.0f;
    g_pvv.holeW = wall > 0.0f ? wall : DofFogHoleGuard(closed, g_dofHfWhy, g_dofHfParts) ? FogHoleW(0.0f, 1, g_pvv.in.pw) : 0.0f;
    g_pvv.lamps.p0 = P[0] / P[11], g_pvv.lamps.p5 = P[5] / P[11];
    FogGridInstall();  // (once a session, here as in FogFrame: 0x433F00 is not running; it checks its own bytes)
    g_pvvLampFrame = g_fxFrame;
    g_pvv.why = PvvKeepOwn(dev, f7, *(volatile float *)(0x12E3ED0 + 4 * 10), *(volatile float *)(0x12E3ED0 + 4 * 14));
    if (g_pvv.why != PVVN_OK) PvRtFree(&g_pvv.pic), PvRtFree(&g_pvv.map);
    InterlockedIncrement(&g_pvCapDraws);  // (this frame's interval is not a play sample)
    QueryPerformanceCounter(&t1);
    if (LogQuota(&g_pvvQ, 60))
        LogV("screen effects: the %s frame before its fog and blur: %s: depth %dx%d, picture %dx%d (%.1f MB), her view depth %.0f%s, %.2f ms",
             f7 ? "F7" : "pause's", kPvvWhy[g_pvv.why], g_pvv.map.w, g_pvv.map.h, g_pvv.pic.w, g_pvv.pic.h,
             ShMb(ShPicBytes(g_pvv.map.w, g_pvv.map.h) + ShPicBytes(g_pvv.pic.w, g_pvv.pic.h)), g_pvv.in.pw,
             g_pvv.in.flags & PVD_F_NOPL ? " (not shown)" : "", qf.QuadPart ? (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)qf.QuadPart : 0.0);
}
static void PvvBegin(void *dev)  // dof.inc DofFrameC, before FogFrame (every frame: a few reads unless this one is kept)
{
    g_pvvDrawn0 = g_dofDrawn;
    if (g_pvvOff) return;
    __try {
        PvvBeginC(dev);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        DofCtxRescue(dev, &g_dofCtx);
        PvvFail("a fault while the frame was kept");
    }
}
static void PvvEnd(void)  // ... after DofFrame: what this frame has baked in
{
    const int fog = FogCrvLiveNow() || g_fogIrLampFrame == g_fxFrame, dof = g_dofDrawn != g_pvvDrawn0;
    g_pvvBits = (fog ? PVVB_FOG : 0) | (dof ? PVVB_DOF : 0);
    if (g_pvv.frame != g_fxFrame) return;
    g_pvv.fog = !fog ? 0 : g_fogK > 0.98f ? PvvFogKey(g_fxOn ? (int)g_fx[FX_FILTER] : FXF_NONE) : -1;
    if (fog && g_fogAnc > 0.0f) g_pvv.in.anc = g_fogAnc;
    g_pvv.dof = !dof ? 0 : DofPhaseStr(DofPlayGet(), DofCutGet(), *(volatile int *)0xFD5C20) + 1;
}
static void PvvLamp(const float *pos, float strength, float r, float g, float b)  // fog.inc hkFogGridLamp: one lamp, before any dimming
{
    PvvLampT *l;
    float V[16], x, y, z, k;
    if (g_pvvLampFrame != g_fxFrame || g_pvv.lamps.n >= PVV_LAMPS) return;
    __try {
        l = &g_pvv.lamps.l[g_pvv.lamps.n];
        memcpy(V, (const void *)0xF4E720, sizeof V);
        x = pos[0] * V[0] + pos[1] * V[4] + pos[2] * V[8] + V[12];
        y = pos[0] * V[1] + pos[1] * V[5] + pos[2] * V[9] + V[13];
        z = pos[0] * V[2] + pos[1] * V[6] + pos[2] * V[10] + V[14];
        k = sqrtf(x * x + y * y + z * z);
        if (!(k > 1.0f) || !(k < 1e9f)) return;
        l->len = FogLampLen(V, pos), l->w = FogLampW(z * *(volatile float *)0xF4E78C, l->len);  // (the projection's w column)
        if (*(volatile float *)0xF4E78C < 0.0f) k = -k;  // (so z is the depth, as PvvCells' rays)
        l->v[0] = x / k, l->v[1] = y / k, l->v[2] = z / k;
        l->strength = strength, l->rgb[0] = r, l->rgb[1] = g, l->rgb[2] = b;
        if (l->len > 1.0f && FogFin(l->w + strength + r + g + b)) ++g_pvv.lamps.n;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_pvvLampFrame = -10;
    }
}
static void PvvTie(void)  // PvCapture, the same frame: the pause picture it belongs to
{
    if (g_pvv.frame == g_fxFrame) g_pvv.seq = g_fxPausePicSeq;
}
// the depth map read back, once; the target goes. 1 = g_pvv.code is there
static int PvvCodes(void *dev)
{
    DWORD *px;
    UINT w = 0, h = 0;
    LARGE_INTEGER t0, t1, qf;
    float holes = 0.0f;
    if (g_pvv.tried || !g_pvv.map.tex || g_pvv.dev != dev) return g_pvv.code != NULL;
    g_pvv.tried = 1;
    QueryPerformanceFrequency(&qf), QueryPerformanceCounter(&t0);
    px = RbOff() ? NULL : PvReadBack(dev, &g_pvv.map, &w, &h);
    if (px && (int)w == g_pvv.w && (int)h == g_pvv.h && (g_pvv.code = (unsigned short *)malloc((size_t)w * h * sizeof *g_pvv.code)) != NULL &&
        !PvvDecode((unsigned *)px, (int)w, (int)h, g_pvv.W, g_pvv.holeW, g_pvv.code, &holes))
        free(g_pvv.code), g_pvv.code = NULL;
    free(px);
    PvRtFree(&g_pvv.map);
    if (!g_pvv.code) g_pvv.why = PVVN_READ;
    QueryPerformanceCounter(&t1);
    if (LogQuota(&g_pvvQ, 60))
        Log("screen effects: the frame's depth: %s (%dx%d, %.0f %% without scene depth, %d lamp(s)), %.1f ms", g_pvv.code ? "read back" : kPvvWhy[PVVN_READ],
            g_pvv.w, g_pvv.h, 100.0f * holes, g_pvv.lamps.n, qf.QuadPart ? (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)qf.QuadPart : 0.0);
    return g_pvv.code != NULL;
}
static int PvvOurs(void) { return !g_pvvOff && g_pvv.seq >= 0 && g_pvv.seq == g_fxPausePicSeq; }  // it belongs to the pause picture shown
// PvBackPickMode, the pause's picture chosen: 1 = the kept one instead (once a frame; a page being left keeps its last choice)
static int PvvPick(void *dev)
{
    int fog, dof;
    if (g_pvvDecFrame == g_fxFrame) return g_pvvState == PVVS_FRESH;
    g_pvvDecFrame = g_fxFrame;
    if (!PvvOurs() || ShPageShown()) return g_pvvState = PVVS_SAME, 0;
    if (FxPageShown()) {
        fog = g_pvv.fogHere && !g_pvfOff && !g_fogFailed ? PvvFogKey(PvPageFilter()) : 0;
        dof = PvPageEnv() ? 0 : DofPageWants();
        g_pvvDiff = (fog != g_pvv.fog ? PVVB_FOG : 0) | (dof != g_pvv.dof ? PVVB_DOF : 0);
        g_pvvState = PvvState(fog, dof, g_pvv.fog, g_pvv.dof, g_pvv.pic.tex != NULL && g_pvv.dev == dev, 1, 1);
        if (g_pvvState == PVVS_FRESH && (fog || dof))  // (only now is the depth needed)
            g_pvvState = PvvState(fog, dof, g_pvv.fog, g_pvv.dof, 1, PvvCodes(dev), g_dofCapOk && g_dofBandOk && g_dofCapFrame == g_pvv.frame);
        if (g_pvvState != g_pvvSaid && LogQuota(&g_pvvQ2, 60)) {
            g_pvvSaid = g_pvvState;
            Log("screen effects: Preview Live shows %s%s%s%s", kPvvState[g_pvvState], g_pvv.why ? " (" : "", g_pvv.why ? kPvvWhy[g_pvv.why] : "", g_pvv.why ? ")" : "");
        }
    }
    if (g_pvvState == PVVS_FRESH && !g_pvv.pic.tex) g_pvvState = PVVS_NOPIC;  // (left with a device reset)
    return g_pvvState == PVVS_FRESH;
}
static int PvvFresh(void) { return g_pvvDecFrame == g_fxFrame && g_pvvState == PVVS_FRESH; }  // this frame's Live picture is the kept one

// ---------------------------------------------------------------- the light grid's glow, which the kept picture does not have
// 0x433C70's two passes over the 17 x 12 cells: the far colours blended, the near ones added; both x 2 (the 2D batch), a: the fade
static int PvvGlow(void *dev, float w, float h, const FogGridCopyT *g, float a)
{
    static FxVtx4 q[(FOG_GRID_COLS - 1) * (FOG_GRID_ROWS - 1) * 6];  // (game thread only)
    static const int kC[6] = { 0, 1, 0, 1, 1, 0 }, kR[6] = { 0, 0, 1, 0, 1, 1 };
    int pass, c, r, k, ch, ok = 1;
    for (pass = 0; pass < 2 && ok; ++pass) {
        const DWORD al = (DWORD)((float)(pass ? PVV_A_NEAR : PVV_A_FAR) * (a > 1.0f ? 1.0f : a) + 0.5f);
        int m = 0;
        for (r = 0; r < FOG_GRID_ROWS - 1; ++r)
            for (c = 0; c < FOG_GRID_COLS - 1; ++c)
                for (k = 0; k < 6; ++k) {
                    const int cc = c + kC[k], rr = r + kR[k];
                    const unsigned char *b = pass ? g->near_[cc * FOG_GRID_ROWS + rr] : g->far_[cc * FOG_GRID_ROWS + rr];
                    FxVtx4 *x = &q[m++];
                    DWORD col = al << 24;
                    memset(x, 0, sizeof *x);
                    for (ch = 0; ch < 3; ++ch) col |= (DWORD)(b[ch] > 127 ? 255 : 2 * b[ch]) << (16 - 8 * ch);
                    x->x = w * (float)cc / (float)(FOG_GRID_COLS - 1) - 0.5f, x->y = h * PvvCellY(cc, rr) - 0.5f, x->rhw = 1.0f, x->c = col;
                }
        PvBlend(dev, 5 /*SRCALPHA*/, pass ? 2 /*ONE*/ : 6 /*INVSRCALPHA*/);
        ok = SUCCEEDED(((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, (UINT)(m / 3), q, sizeof(FxVtx4)));
    }
    return ok;
}
// pvfog.inc PvFogOver, after its fog: L the look drawn (NULL: no fog), a: the picture's fade
static void PvvGlowOver(void *dev, float a, const PvdLookT *L)
{
    FogGridCopyT g;
    FxSaved sv;
    int ok = 0;
    if (g_pvv.lamps.n <= 0) return;
    PvvCells(&g_pvv.lamps, L && L->fog ? &L->c : NULL, L && L->lamp ? &L->pl : NULL, L ? L->lampP : 2.0f, &g);
    if (!FxSave(dev, &sv, 0)) return;
    __try {
        FxBase(dev);
        ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0), ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x444);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 3 /*SELECTARG2: DIFFUSE*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 3);
        ok = PvvGlow(dev, FxW(), FxH(), &g, a);
    } __finally {
        FxRestore(dev, &sv);
    }
    if (!ok) PvvFail("the lamp glow could not be drawn");
}
// pvfog.inc PvFogSource / PvFogDraw: the kept frame as a picture's depth; its light grid under a look
static int PvvPause(void *dev, const unsigned short **code, UINT *w, UINT *h, PvdInfo *in)
{
    if (!PvvOurs() || !PvvCodes(dev)) return 0;
    *code = g_pvv.code, *w = (UINT)g_pvv.w, *h = (UINT)g_pvv.h, *in = g_pvv.in;
    return 1;
}
static void PvvLit(const PvdLookT *L, FogGridCopyT *g) { PvvCells(&g_pvv.lamps, L->fog ? &L->c : NULL, L->lamp ? &L->pl : NULL, L->lampP, g); }
static int PvvHere(void) { return g_pvv.fogHere; }  // play draws fog in this room

// ---------------------------------------------------------------- what an F7 picture has in it, and what the rows' lines say
static struct { char path[MAX_PATH]; int bits; } g_pvvTag;  // one picture's record, read once a page opening
static int PvvPicBits(const char *path)
{
    unsigned char hdr[128];
    DWORD g = 0;
    HANDLE f;
    if (!path || !path[0]) return 0;
    if (!strcmp(path, g_pvvTag.path)) return g_pvvTag.bits;
    strcpy_s(g_pvvTag.path, sizeof g_pvvTag.path, path), g_pvvTag.bits = 0;
    f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f != INVALID_HANDLE_VALUE) {
        if (ReadFile(f, hdr, sizeof hdr, &g, NULL)) g_pvvTag.bits = PvvTagRead(hdr, g);
        CloseHandle(f);
    }
    return g_pvvTag.bits;
}
static void PvvTagClear(void) { g_pvvTag.path[0] = 0; }
static int PvvOwnBits(void) { return g_pvvBits; }
static void *PvvPicTex(UINT *pw, UINT *ph) { *pw = (UINT)g_pvv.pic.w, *ph = (UINT)g_pvv.pic.h; return g_pvv.pic.tex; }
static int PvvCodesNow(void *dev, UINT *w, UINT *h)
{
    if (!PvvCodes(dev)) return 0;
    *w = (UINT)g_pvv.w, *h = (UINT)g_pvv.h;
    return 1;
}
static const char *PvvName(void) { return kPvvPath; }
static int PvvBackBits(void)  // the picture shown this frame has a fog / a blur of its own that the rows cannot change (PVVB_*)
{
    const int back = g_pvBackFrame == g_fxFrame ? g_pvBack : -1;
    if (back == PVB_STOCKPIC || back == PVB_PICTURE) return PvvPicBits(back == PVB_PICTURE ? g_fxPrevPath : g_pvStockPath);
    if (back != PVB_PAUSE || !PvvOurs() || PvvFresh()) return 0;
    return (g_pvv.fog ? PVVB_FOG : 0) | (g_pvv.dof ? PVVB_DOF : 0);
}
static int PvvDofBaked(void) { return (PvvBackBits() & PVVB_DOF) != 0; }  // dof.inc DofFxPreview: no second blur over it
// the row's line when the picture on the page cannot follow it (0: it does). dof: the depth of field rows, else Fog's
static int PvvLine(int dof)
{
    const int back = g_fxOn && FxPageShown() && g_fxFrame - g_pvBackFrame <= 1 ? g_pvBack : -1, bit = dof ? PVVB_DOF : PVVB_FOG;
    if (back == PVB_STOCKPIC || back == PVB_PICTURE)
        return !(PvvPicBits(back == PVB_PICTURE ? g_fxPrevPath : g_pvStockPath) & bit) ? 0 :
               dof ? Ol4Add("Not shown: this picture has its own blur.") : Ol4Add("Not shown: this picture has its own fog.");
    if (back != PVB_PAUSE || ShPageShown()) return 0;
    if (!PvvOurs()) return dof ? 0 : Ol4Add("Not shown: no depth was kept in this pause.");  // (depth of field has its own map of the pause)
    if (!dof && !g_pvv.fogHere && FogRowGet(0) != FOG_OFF) return (int)g_fogNaId;
    if (!(g_pvvDiff & bit) || (dof && !g_pvv.dof)) return 0;  // (a pause without a blur of its own still shows the row's)
    return g_pvvState == PVVS_NOPIC || g_pvvState == PVVS_NODEPTH ? Ol4Add("Not shown: no depth was kept in this pause.") : 0;
}

// ---------------------------------------------------------------- depth of field's own use of the same depth (dof.inc DofPicBuild)
// the true depth codes of the page's picture (w x h) and her view depth; NULL: none (the shipped picture's fitted one is not used)
static const unsigned short *PvvDofCodes(void *dev, const char *path, UINT w, UINT h, float *F)
{
    const int pause = path == kPvvPath, pic = !pause && path == g_fxPrevPath;
    if (pause) {
        if (!PvvOurs() || !PvvCodes(dev) || (int)w != g_pvv.w || (int)h != g_pvv.h) return NULL;
        *F = g_pvv.in.pw;
        return g_pvv.code;
    }
    if (!pic && g_pvStockKind != PVK_MINE) return NULL;
    g_pvfFrame = g_fxFrame;
    if (!PvFogSource(dev, pic ? PVB_PICTURE : PVB_STOCKPIC, 1) || !(g_pvf.in.flags & PVD_F_REAL) || g_pvf.w != w || g_pvf.h != h) return NULL;
    *F = g_pvf.in.pw;
    return g_pvf.code;
}

// ---------------------------------------------------------------- F7
// PvF7Layers: the frame's depth beside its picture (ow x oh, its stamp). note: for F7's line. 1 = written
static int PvvF7(void *dev, const char *path, const char *shown, UINT ow, UINT oh, DWORD stamp, char *note, size_t cap)
{
    unsigned char *buf = NULL;
    char tmp[MAX_PATH];
    size_t n = 0, max;
    DWORD done = 0;
    HANDLE f;
    int ok = 0;
    PvdInfo in;
    if (g_pvvOff || g_pvv.frame != g_fxFrame || g_pvv.why != PVVN_OK) sprintf_s(note, cap, "none (%s)", g_pvvOff ? "off" : g_pvv.frame != g_fxFrame ? "not F7's frame" : kPvvWhy[g_pvv.why]);
    else if (!PvvCodes(dev)) sprintf_s(note, cap, "none (%s)", kPvvWhy[PVVN_READ]);
    else if ((UINT)g_pvv.w != ow || (UINT)g_pvv.h != oh) sprintf_s(note, cap, "none (%dx%d, not the picture's %ux%u)", g_pvv.w, g_pvv.h, ow, oh);
    else {
        in = g_pvv.in, in.flags |= PVD_F_REAL;
        PvvCells(&g_pvv.lamps, NULL, NULL, 2.0f, &in.grid);  // (the lamps as they are; the glow is in the picture already)
        max = PvdMaxBytes(ow, oh);
        if ((buf = (unsigned char *)malloc(max)) != NULL) n = PvdEncode(&in, g_pvv.code, ow, oh, stamp, buf, max);
        if (n && sprintf_s(tmp, sizeof tmp, "%s.tmp", path) > 0) {
            f = CreateFileA(tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
            if (f != INVALID_HANDLE_VALUE) {
                ok = WriteFile(f, buf, (DWORD)n, &done, NULL) && done == (DWORD)n;
                CloseHandle(f);
                ok = ok && MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING);
                if (!ok) DeleteFileA(tmp);
            }
        }
        free(buf);
        if (ok) sprintf_s(note, cap, "saved %s (%u KB)%s", PvBaseName(shown), (unsigned)((n + 1023) / 1024),
                          g_pvvBits & PVVB_FOG ? "; the picture has its own fog: the Fog rows do not change it" : "");
        else sprintf_s(note, cap, "none (%s could not be written)", PvBaseName(path));
    }
    if (g_pvv.f7) PvvFree();  // (written: nothing of it stays)
    return ok;
}
