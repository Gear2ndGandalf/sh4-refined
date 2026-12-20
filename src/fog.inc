// v3.84 SEP: the distance fog's frame code, moved unchanged from dof.inc (v3.83.0 dof.inc:2578-2967). Included from
// sh4windowmod.c right after dof.inc; DofFrameC (dof.inc) calls FogFrame / FogFail through the two forward declarations there.
// v3.84 MERGE: g_fogGround / g_fogCutscenes (and fogwisp.inc's g_fogWisps) are fxrows.inc's mirrors of the Environment > Fog rows
// ---------------------------------------------------------------- v3.80 E4: the distance fog (BUILD_PLAN 4.1, fog_sim.h)
// Pass order in the frame: this hook (0x4EFBCA, after the world draw, before the light grid): FogFrame (the fog over the
// scene) -> DofFrame (its copy of the back buffer, so the fog blurs with the scene: D9) -> Item Shine / body marks; later
// the bloom / grade, the lens, the Filter and the HUD. The fog: FOG_SLICES depth-tested flat quads on the game's own target
// and depth (no target, viewport, texture or stencil of ours: fog_sim.h's header), every state saved and put back by
// DofCtxSave / DofCtxRestore (DofFrameC's handler: DofCtxRescue). It runs before DofFrame's early returns, so it works with
// In Play Off, and it runs the room's depth probe itself when depth of field does not (shared verdict: flat or player-only
// depth = no fog in this room, logged).
static float g_fogK;                     // the eased strength 0..1 (fog_sim.h FogEase)
static LONGLONG g_fogLastT;
static int g_fogFailed;                  // a fault or a failed draw: off for the session
static int g_fogGateWas = -1;            // the last gate logged in this room
static DWORD g_fogRoom = 0xFFFFFFFFu;
static unsigned g_fogElig, g_fogDrawnN, g_fogFirst;
static int g_fogSpiritSeen;              // v3.80 E4b: the first frame kept out of Spirit Vision was logged (once a session)
static int g_fogGuardWas = -1;           // v3.81 F1: the last hole-guard state logged (dof_sim.h DofFogHoleGuard)
static float g_fogWind[FOG_SLICES_MAX][2][2];  // v3.81 F2: Complex Fog's wind phases (slice, stage, u / v), 0..1
static int g_fogCplxOff;                 // v3.81 F2: a fault reading the camera's matrices: Complex draws as Simple this session
static unsigned g_fogCplxN;              // v3.81 F2: frames drawn with Complex Fog (the first is logged)
static int g_fogCplxHzWas = -2;          // v3.81 F2: the last horizon state logged (verbose)
static float g_fogCutT;                  // v3.84 CPLX: the cut-scene close-up rule's blend 0..1 (fog_sim.h FogCutEase)
static unsigned g_fogCutN;               // v3.84 CPLX: frames drawn in a cut-scene (the first is logged)
// v3.81 F2: Complex Fog's frame: the wind (dt), the camera's yaw / pitch and the horizon from the game's view matrix 0xF4E720 and
// projection 0xF4E760 (flipY x proj; the same reads as Spirit Vision's depth fit, screenfx.inc). A fault: Complex off for the
// session (logged once). No usable projection: a flat band (gs 0); the drift and parallax still run
static void FogCplxFrame(FogCplxFrameT *cf, int n, int spec, float dt)
{
    float V[16], P[16], yaw = 0.0f, pitch = 0.0f;
    int ys = 1, i, st, ax, pOk;
    __try {
        memcpy(V, (const void *)0xF4E720, sizeof V);
        memcpy(P, (const void *)0xF4E760, sizeof P);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fogCplxOff = 1;
        Log("fog: Complex Fog draws as Simple for this session: reading the camera's matrices (00F4E720 / 00F4E760) faulted");
        return;
    }
    pOk = _finite(P[5] + P[10] + P[11] + P[14]) && fabsf(P[11]) > 0.5f && P[10] != 0.0f && P[10] != 1.0f;
    if (!pOk || !FogHorizon(V, P, &cf->yh, &cf->gs)) cf->yh = 0.5f, cf->gs = 0;
    if (!FogCamAngles(V, &yaw, &pitch, &ys)) yaw = pitch = 0.0f, ys = 1;
    if (cf->gs != g_fogCplxHzWas) {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 20))
            LogV("fog: Complex Fog: %s (horizon at %.2f of the screen's height, yaw %.2f, pitch %.2f)", cf->gs > 0 ? "the ground below the horizon" :
                 cf->gs < 0 ? "the ground ABOVE the horizon (the camera upside down?)" : "no horizon (flat bands)", cf->yh, yaw, pitch);
        g_fogCplxHzWas = cf->gs;
    }
    for (i = 0; i < n && i < FOG_SLICES_MAX; ++i)
        for (st = 0; st < 2; ++st) {
            for (ax = 0; ax < 2; ++ax) g_fogWind[i][st][ax] = FogCplxWindStep(g_fogWind[i][st][ax], i, n, st, ax, spec, dt);
            FogCplxOffset(i, n, st, g_fogWind[i][st], yaw, pitch, ys, &cf->off[i][st][0], &cf->off[i][st][1]);
        }
}
static void FogFail(const char *why)
{
    if (g_fogFailed) return;
    g_fogFailed = 1, g_fogK = 0.0f, g_fogWantsFill = 0;
    Log("fog: off for this session: %s (nothing is drawn from now on; depth of field is not affected)", why);
}
// the special filter in use (D10): FOGX_*
static int FogSpecNow(void)
{
    const int f = g_fxOn ? (int)g_fx[FX_FILTER] : FXF_NONE;
    return f == FXF_NV || f == FXF_NVMONO ? FOGX_NV : f == FXF_THERMAL ? FOGX_THERMAL : f == FXF_GHOST ? FOGX_SPIRIT :
           f == FXF_IRFILM ? FOGX_IR : FOGX_NONE;  // v3.81 F1: Infrared Vision (ini word "Infrared Film")
}
// ---------------------------------------------------------------- v3.84 GRID: the light grid under the fog (foglit_sim.h)
// The game's light grid 0x433F00 (`call 433F00` at 0x4EFBDC, after this hook) ends `pop esi; jmp 433C70` (0x433F2E): its bytes
// are computed (0x433910) and then drawn (0x433C70). That tail jump goes to hkFogGrid, which runs FogGridC and jumps on to
// 0x433C70: FogGridC copies the 204 cells' two byte colours (the lit fog's light, read by the NEXT frame's fog: the 256 KB
// block behind *0x6122F0 is shared with other code, so the fog never reads it itself) and, only when the fog drew THIS frame
// (armed by FogFrame), scales both colours by FogGridDim. Installed the first time the fog draws (game thread, between
// 0x4EFBCA and 0x4EFBDC: 0x433F00 is not running); with the fog off (or never on) the grid draws exactly the game's bytes.
// Byte checks: 0x433F00 .. 0x433F34 (the whole function) and the caller 0x4EFBDC; any mismatch: no patch, one line, the fog
// draws as before (and Scatter stays flat). A fault reading the records: FogGridC does nothing more this session.
#include "foglit_sim.h"
static DWORD g_fogGridNext = 0x433C70;   // the tail jump's own target (checked)
static int g_fogGridOn;                  // 0 not tried, 1 in place, -1 refused (byte check or write)
static int g_fogGridFault;               // a fault in FogGridC: it only jumps on from now (the game's grid)
static FogGridArmT g_fogGridArm = { -1 };  // the frame (g_fxFrame) the fog drew in and wants the grid dimmed (v3.84 FIX1 F8: foglit_sim.h FogArm*)
static void FogGridVisit(void) { FogArmVisit(&g_fogGridArm); }  // v3.84 FIX1 F8: dof.inc DofFrameC's entry (0x4EFBCA), every pass
static float g_fogGridDimN = 1.0f, g_fogGridDimF = 1.0f;  // FogGridDim of the near (rgb1) / far (rgb0) colours
static FogGridCopyT g_fogGridCopy;       // the last copied cells (game thread only)
static int g_fogGridHave;                // the copy holds a frame's cells
static LONG g_fogGridStamp;              // ... of this frame
static unsigned g_fogGridDimmedN;        // frames dimmed (the first is logged)
static void __cdecl FogGridC(void)
{
    const LONG now = g_fxFrame;
    int arm;
    BYTE *base;
    int i, ch;
    if (g_fogGridOn != 1 || g_fogGridFault) return;
    arm = FogArmTake(&g_fogGridArm, (long)now);  // v3.84 FIX1 F8: once, and only after this pass's fog drew (0x433F00's only caller)
    __try {
        base = *(BYTE *const volatile *)0x6122F0;
        if (!FogGridPtrOk((unsigned long)(ULONG_PTR)base)) {
            static int s_seen;
            g_fogGridHave = 0;
            if (!s_seen++) Log("fog: the light grid's records pointer (006122F0 = %p) is not usable: the grid is not dimmed and Scatter "
                               "stays flat while it is (logged once)", (void *)base);
            return;
        }
        for (i = 0; i < FOG_GRID_N; ++i) {
            BYTE *const r = base + i * FOG_GRID_REC;
            for (ch = 0; ch < 3; ++ch) g_fogGridCopy.near_[i][ch] = r[FOG_GRID_RGB1 + ch], g_fogGridCopy.far_[i][ch] = r[FOG_GRID_RGB0 + ch];
            if (arm)
                for (ch = 0; ch < 3; ++ch) {
                    r[FOG_GRID_RGB1 + ch] = FogGridScaleByte(r[FOG_GRID_RGB1 + ch], g_fogGridDimN);
                    r[FOG_GRID_RGB0 + ch] = FogGridScaleByte(r[FOG_GRID_RGB0 + ch], g_fogGridDimF);
                }
        }
        g_fogGridHave = 1, g_fogGridStamp = now;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fogGridFault = 1, g_fogGridHave = 0;
        Log("fog: reading the light grid's records faulted: the grid draws as the game's and Scatter stays flat for this session");
        return;
    }
    if (arm && !g_fogGridDimmedN++)
        Log("fog: the light grid dimmed under the fog: first frame (near glow x %.2f, far glow x %.2f)", g_fogGridDimN, g_fogGridDimF);
}
static __declspec(naked) void hkFogGrid(void)  // 433F2E: was `jmp 433C70` (the tail of 0x433F00; esi already popped)
{
    __asm {
        pushad
        pushfd
        call FogGridC
        popfd
        popad
        jmp dword ptr [g_fogGridNext]
    }
}
static void FogGridInstall(void)
{
    static const Site kFn = { 0x433F00, { 0xE8, 0xAB, 0x4E, 0x0C, 0x00, 0x85, 0xC0, 0x75, 0x2B, 0x56, 0xE8, 0x71, 0x9E, 0x12, 0x00, 0x8B,
                                          0xF0, 0x85, 0xF6, 0x74, 0x1E, 0xE8, 0xE6, 0xF3, 0xFF, 0xFF, 0xE8, 0x71, 0xF4, 0xFF, 0xFF, 0x56 }, 32 };
    static const Site kTail = { 0x433F20, { 0xE8, 0x4B, 0xFC, 0xFF, 0xFF, 0x83, 0xC4, 0x04, 0xE8, 0xE3, 0xF9, 0xFF, 0xFF, 0x5E, 0xE9, 0x3D,
                                            0xFD, 0xFF, 0xFF, 0x5E, 0xC3 }, 21 };  // ... call 433910; pop esi; jmp 433C70; pop esi; ret
    static const Site kCall = { 0x4EFBDC, { 0xE8, 0x1F, 0x43, 0xF4, 0xFF }, 5 };  // call 433F00 (the frame's grid call)
    if (g_fogGridOn) return;
    g_fogGridOn = -1;
    if (!SiteOk(&kFn) || !SiteOk(&kTail) || !SiteOk(&kCall)) {
        Log("fog: the light grid (%s) is not stock (another mod?): not hooked; lamp glow is not dimmed by the fog and Scatter stays flat",
            !SiteOk(&kCall) ? "its call 004EFBDC" : "00433F00 .. 00433F34");
        return;
    }
    {   // v3.84 FIX1 (F7, Codex GRID-PROTECT-001): Poke's return is kept as it is for every older hook; here the restore of the
        // page's protection is watched (g_lhPokeRestoreFails) and the written bytes are read back
        const LONG rf0 = g_lhPokeRestoreFails;
        BYTE want[5];
        int back = 0;
        const DWORD rel = (DWORD)(ULONG_PTR)(const void *)hkFogGrid - (0x433F2Eu + 5u);
        want[0] = 0xE9, memcpy(want + 1, &rel, 4);
        if (!PokeBranch(0x433F2E, 0xE9, (const void *)hkFogGrid, 5)) {
            Log("fog: 00433F2E could not be written: the light grid is not dimmed by the fog and Scatter stays flat");
            return;
        }
        __try {
            back = memcmp((const void *)(ULONG_PTR)0x433F2E, want, 5) == 0;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            back = 0;
        }
        if (!back) {  // (the hook is not counted as in place: g_fogGridOn stays -1, FogGridC never runs its work)
            Log("fog: 00433F2E did not read back as written: the light grid hook is treated as not installed (not dimmed, Scatter flat)");
            return;
        }
        if (g_lhPokeRestoreFails != rf0)
            Log("fog: 00433F2E: the code page's old protection could not be put back after the write (it stays writable); the hook is "
                "in place and read back as written (logged once)");
    }
    g_fogGridOn = 1;
    Log("fog: light grid hooked (00433F2E, the tail of 00433F00 before its draw 00433C70): its glow is dimmed wherever the fog draws; "
        "Scatter lights the fog from its cells");
}
// v3.84 GRID: Scatter's lit fog for one frame: the vertex colours of the 17 x 12 grids (fog colour + the lamp term)
typedef struct { unsigned rgb[FOG_GRID_ROWS][FOG_GRID_COLS]; } FogLitT;
static int g_fogLitWhyWas = -1;          // the last "Scatter not lit this frame" reason logged
static unsigned g_fogLitN;               // frames drawn lamp-lit (the first is logged)
static void FogLitBuild(FogLitT *lt, unsigned base, int scat, int spec)
{
    int c, r;
    for (r = 0; r < FOG_GRID_ROWS; ++r)
        for (c = 0; c < FOG_GRID_COLS; ++c) {
            float L[3];
            FogLitSample(&g_fogGridCopy, c, r, L);
            lt->rgb[r][c] = FogLitColour(base, L, scat, spec, 0);
        }
}
// slice at depth z as one 17 x 12 vertex-coloured grid (ONE draw call, as the flat quad; 352 triangles), alpha b8 everywhere
// v3.84 MERGE: + g / wv (Ground Fog's frame, NULL: none; the slice's view depth): each vertex's alpha x the ground factor at its
// height (fog_sim.h FogGroundVtxA), on the grid's 12 rows (Ground Fog's own Simple strip has FOG_GR_ROWS)
static HRESULT FogLitGrid(void *dev, float w, float h, float z, unsigned char b8, const FogLitT *lt, const FogGroundT *g, float wv)
{
    static SpVtx q[(FOG_GRID_COLS - 1) * (FOG_GRID_ROWS - 1) * 6];  // (game thread only)
    static const int kC[6] = { 0, 1, 0, 1, 1, 0 }, kR[6] = { 0, 0, 1, 0, 1, 1 };
    int c, r, k, n = 0;
    for (r = 0; r < FOG_GRID_ROWS - 1; ++r)
        for (c = 0; c < FOG_GRID_COLS - 1; ++c)
            for (k = 0; k < 6; ++k) {
                const int cc = c + kC[k], rr = r + kR[k];
                const float x = w * (float)cc / (float)(FOG_GRID_COLS - 1), y = h * (float)rr / (float)(FOG_GRID_ROWS - 1);
                SpVtx *v = &q[n++];
                v->x = x - 0.5f, v->y = y - 0.5f, v->z = z, v->rhw = 1.0f;
                v->c = (DWORD)(g ? FogGroundVtxA(g, b8, wv, x, y) : b8) << 24 | (lt->rgb[rr][cc] & 0xFFFFFFu);
                v->u = x / w, v->v = y / h;
            }
    return ((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, (UINT)(n / 3), q, sizeof(SpVtx));
}
// the plan's quads over the game's target (its depth): 1 = drawn or skipped harmlessly, 0 = a draw failed
// ---------------------------------------------------------------- v3.84 MASK: her stencil mask (fog_sim.h "v3.84 MASK")
// Her box and depth band, from DofPlayer's matrix of this frame (g_dofM: FogFrame calls DofPlayer first) and bodymask_sim.h's
// BmBoxFrom (the enemy bars' box rule; their own marks, bits and state in bodymask.inc are not touched: those run after the fog
// in the same hook and are cleared at the HUD call). The controlled body only: 0x10A0F60 (Henry or playable Eileen; the plugin
// keeps the player there), never the companion or an enemy. Not in Room 302's first person, not while her model is hidden.
#include "bodymask_sim.h"  // (include-guarded: bodymask.inc includes it again later)
typedef struct { BmRect r; float zBack, zFront, wBack, wc; } FogMaskT;
static unsigned g_fogMaskN;              // frames drawn with her mask (the first is logged)
enum { FOGMW_ON, FOGMW_NOPLAYER, FOGMW_HIDDEN, FOGMW_NOBOX, FOGMW_VIEW, FOGMW_STENCIL, FOGMW_MARK, FOGMW_N };
static const char *const kFogMaskWhy[FOGMW_N] = { "on", "the player was not found this frame", "her model is hidden or the view is "
    "first person", "her box is off the screen", "the camera is inside her box", "the depth-stencil has fewer than 8 stencil bits",
    "her stencil mark could not be drawn" };
static int FogMaskFind(const Viewport8 *vp, float p22, float p32, FogMaskT *m)  // FOGMW_ON = found
{
    const float *eye = (const float *)(0xFD5AC0 + 48);  // the camera eye (row 3), as Item Shine and bodymask.inc
    float feet[3], mid[3], d[3], h[4], sx[8], sy[8], len, t[3];
    int ok[8], i;
    const DWORD stage = *(volatile DWORD *)0xFD5A90;
    if (stage == 1 || stage == 0x0A) return FOGMW_HIDDEN;  // Room 302: first person (bodymask.inc BmMarkFrame's rule)
    __try {
        const BYTE *model = *(const BYTE *const volatile *)(0x10A0F20 + 0x1B0);  // her model object (bodymask.inc)
        if ((ULONG_PTR)model >= 0x10000 && (*(const DWORD *)(model + 0xE4) & 4)) return FOGMW_HIDDEN;  // not drawn (0x55C650)
        memcpy(feet, (const void *)0x10A0F60, sizeof feet);
        memcpy(mid, eye, sizeof mid);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return FOGMW_NOPLAYER;
    }
    if (!_finite(feet[0] + feet[1] + feet[2]) || !_finite(mid[0] + mid[1] + mid[2])) return FOGMW_NOPLAYER;
    d[0] = feet[0] - mid[0], d[1] = feet[1] - FOG_M_CHEST - mid[1], d[2] = feet[2] - mid[2];  // eye -> her centre (y down)
    len = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (!(len > 1.0f)) return FOGMW_VIEW;
    mid[0] = feet[0], mid[1] = feet[1] - FOG_M_CHEST, mid[2] = feet[2];
    DofXform(mid, h);
    m->wc = h[3];
    for (i = 0; i < 3; ++i) t[i] = mid[i] + d[i] / len * FOG_M_BACK;  // her back along the eye's ray
    DofXform(t, h);
    m->wBack = h[3];
    {
        float front, back;
        if (!FogMaskBand(m->wc, GV_NEAR_W, &front, &back)) return FOGMW_VIEW;  // the camera at or inside her
        if (!(m->wBack > front)) m->wBack = back;
        if (!FogQuadZ(m->wBack, p22, p32, &m->zBack)) return FOGMW_VIEW;
        if (!FogQuadZ(front, p22, p32, &m->zFront)) m->zFront = 0.0f;  // (her front before the near plane: nothing nearer to unmark)
    }
    {   // v3.84 FIX1 (F9): the box faces the camera and starts at her ankles (fog_sim.h FogMaskCorners)
        float c[8][3];
        const float *eye3 = (const float *)(0xFD5AC0 + 48);
        float e3[3];
        __try {
            memcpy(e3, eye3, sizeof e3);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return FOGMW_NOPLAYER;
        }
        if (!FogMaskCorners(feet, e3, c)) return FOGMW_VIEW;
        for (i = 0; i < 8; ++i) {
            float q[4];
            DofXform(c[i], q);
            ok[i] = GvScreen(q, vp, &sx[i], &sy[i]);
        }
    }
    i = BmBoxFrom(sx, sy, ok, 8, (float)vp->x, (float)vp->y, (float)vp->w, (float)vp->h, &m->r);
    return i == BMB_BOX ? FOGMW_ON : i == BMB_VIEW ? FOGMW_VIEW : FOGMW_NOBOX;
}
// the depth-stencil bound now has 8 stencil bits (or a format not known here: tried, as depth of field and bodymask.inc)
static int FogStencilOk(void *dev)
{
    void *ds = NULL;
    FxSurfDesc8 z;
    memset(&z, 0, sizeof z);
    if (FAILED(((GetSurf_t)VT(dev, DOFVT_GETDS))(dev, &ds)) || !ds) return 0;
    if (FAILED(((FxGetDesc_t)VT(ds, 8))(ds, &z))) z.fmt = 0;
    ((Release_t)VT(ds, VT_RELEASE))(ds);
    return DofStencil8(z.fmt) != 0;
}
// one box quad of her mark at depth z: depth test LESS (the depth runs backwards: passes where the scene is nearer than z);
// where it passes the stencil op `pass` runs on the field (func / ref FOG_M_CODE against DOF_STENCIL_MASK)
static int FogMaskQuad(void *dev, const BmRect *r, float z, DWORD func, DWORD pass)
{
    SpVtx q[4];
    int m;
    DofFlatStates(dev);
    DofRs(dev, 168 /*COLORWRITEENABLE*/, 0);
    DofRs(dev, 7 /*ZENABLE*/, 1);
    DofRs(dev, 14 /*ZWRITEENABLE*/, 0);
    DofRs(dev, 23 /*ZFUNC*/, 2 /*LESS*/);
    DofRs(dev, 52 /*STENCILENABLE*/, 1);
    DofRs(dev, 56 /*STENCILFUNC*/, func);
    DofRs(dev, 57 /*STENCILREF*/, FOG_M_CODE << DOF_STENCIL_SHIFT);
    DofRs(dev, 58 /*STENCILMASK*/, DOF_STENCIL_MASK);
    DofRs(dev, 59 /*STENCILWRITEMASK*/, DOF_STENCIL_MASK);
    DofRs(dev, 53 /*STENCILFAIL*/, 1 /*KEEP*/);
    DofRs(dev, 54 /*STENCILZFAIL*/, 1 /*KEEP*/);
    DofRs(dev, 55 /*STENCILPASS*/, pass);
    for (m = 0; m < 4; ++m) {
        q[m].x = ((m & 1) ? r->x1 : r->x0) - 0.5f, q[m].y = ((m & 2) ? r->y1 : r->y0) - 0.5f;
        q[m].z = z, q[m].rhw = 1.0f, q[m].c = 0, q[m].u = q[m].v = 0.0f;
    }
    return SUCCEEDED(((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 5 /*TRIANGLESTRIP*/, 2, q, sizeof(SpVtx)));
}
// a slice's stencil test (fog_sim.h FogSliceTest)
static void FogSliceStencil(void *dev, int t)
{
    DofRs(dev, 52 /*STENCILENABLE*/, t != FOGT_NONE);
    if (t == FOGT_NONE) return;
    DofRs(dev, 56 /*STENCILFUNC*/, t == FOGT_BOTH ? 3 /*EQUAL*/ : 6 /*NOTEQUAL*/);
    DofRs(dev, 57 /*STENCILREF*/, t == FOGT_BOTH ? 0 : (t == FOGT_PLAYER ? FOG_M_CODE : DOF_HF_M1) << DOF_STENCIL_SHIFT);
    DofRs(dev, 58 /*STENCILMASK*/, DOF_STENCIL_MASK);
    DofRs(dev, 59 /*STENCILWRITEMASK*/, 0);
    DofRs(dev, 53 /*STENCILFAIL*/, 1), DofRs(dev, 54, 1), DofRs(dev, 55, 1);  // KEEP
}
// v3.84 CPLX: Ground Fog's per-frame setup (fog_sim.h FogGroundSetup) from the camera's matrices and her feet (0x10A0F60), checked
// against depth of field's view depth of her feet (pw) and, when they are on screen, where DofPlayer drew them (fig[0]). The
// screen check is kept once passed (her feet are often off screen in a close camera); a disagreement turns it off until the
// next pass. 1 = g is usable this frame; 0 = draw as Ground Fog Off (the reason logged when it changes)
static int g_fogGrVer = -1;              // her feet's screen check: -1 not seen yet, 1 passed, 0 failed
static int g_fogGrWhyWas = -1;           // the last state logged
static int g_fogGrOff;                   // reading the matrices / her position faulted: off for the session
static int FogGroundFrame(FogGroundT *g, float pw, int playerOk, const float fig[2][2], int figOk, const Viewport8 *vp)
{
    float V[16], P[16], feet[3];
    int r, use;
    if (g_fogGround <= FOG_GR_OFF || g_fogGround >= FOG_GR_N || g_fogGrOff || !playerOk || !(pw > 0.0f) || vp->w < 16 || vp->h < 16)
        return 0;
    __try {
        memcpy(V, (const void *)0xF4E720, sizeof V);
        memcpy(P, (const void *)0xF4E760, sizeof P);
        memcpy(feet, (const void *)0x10A0F60, sizeof feet);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fogGrOff = 1;
        Log("fog: Ground Fog off for this session: reading the camera's matrices / her position faulted (the fog draws as Ground Fog Off)");
        return 0;
    }
    r = FogGroundSetup(g_fogGround, V, P, feet, pw, figOk, figOk ? (fig[0][1] - (float)vp->y) / (float)vp->h : 0.0f, g);
    if (r == 2) g_fogGrVer = 1;
    else if (r == 3) g_fogGrVer = 0;
    use = r == 2 || (r == 1 && g_fogGrVer == 1);
    if (use) g->vx = (float)vp->x, g->vy = (float)vp->y, g->vw = (float)vp->w, g->vh = (float)vp->h;
    if (r != g_fogGrWhyWas) {
        static const char *const kW[4] = { "off this frame: the camera's matrices do not match depth of field's view depth of her feet",
            "her feet are off screen (drawn if they matched before)", "drawn (the matrices match her feet's depth and place)",
            "off: the matrices put her feet elsewhere on the screen than depth of field does" };
        static volatile LONG s_q;
        if (LogQuota(&s_q, 40)) LogV("fog: Ground Fog %s: %s%s", kFogGrName[g_fogGround], kW[r & 3], r == 1 && g_fogGrVer != 1 ? " (not yet: off)" : "");
        g_fogGrWhyWas = r;
    }
    return use;
}
// v3.84 CPLX: a Simple slice with Ground Fog: one strip of FOG_GR_ROWS rows at depth z (FVF 0x144 as DofQuadZ; ONE draw call),
// each vertex's alpha = b8 x the ground factor at its height (fog_sim.h FogGroundVtxA); wv = the slice's view depth
static HRESULT FogGroundQuad(void *dev, float w, float h, float z, unsigned char b8, DWORD rgb, const FogGroundT *g, float wv)
{
    SpVtx q[2 * (FOG_GR_ROWS + 1)];
    int r, e;
    for (r = 0; r <= FOG_GR_ROWS; ++r) {
        const float yf = (float)r / (float)FOG_GR_ROWS, y = yf * h;
        for (e = 0; e < 2; ++e) {
            SpVtx *v = &q[2 * r + e];
            const float x = e ? w : 0.0f;
            v->x = x - 0.5f, v->y = y - 0.5f, v->z = z, v->rhw = 1.0f;
            v->c = (DWORD)FogGroundVtxA(g, b8, wv, x, y) << 24 | (rgb & 0xFFFFFFu);
            v->u = x / w, v->v = yf;
        }
    }
    return ((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 5 /*TRIANGLESTRIP*/, 2 * FOG_GR_ROWS, q, sizeof(SpVtx));
}
// v3.84 CPLX: a Complex slice with Ground Fog: dof.inc FogCplxStrip with FOG_GR_ROWS rows and the ground factor on each vertex
static HRESULT FogCplxStripG(void *dev, float w, float h, float z, unsigned char b8, DWORD rgb, const FogCplxFrameT *cf, int i, int n,
                             const FogGroundT *g, float wv)
{
    FxVtx4 q[2 * (FOG_GR_ROWS + 1)];
    const float rep0 = FogCplxRep(i, n, 0), rep1 = FogCplxRep(i, n, 1);
    int r, e;
    for (r = 0; r <= FOG_GR_ROWS; ++r) {
        const float yf = (float)r / (float)FOG_GR_ROWS, y = yf * h;
        const unsigned char a = FogCplxVtxA(b8, FogCplxBand(yf, cf->yh, cf->gs));
        for (e = 0; e < 2; ++e) {
            FxVtx4 *v = &q[2 * r + e];
            const float x = e ? w : 0.0f;
            v->x = x - 0.5f, v->y = y - 0.5f, v->z = z, v->rhw = 1.0f;
            v->c = (DWORD)FogGroundVtxA(g, a, wv, x, y) << 24 | (rgb & 0xFFFFFFu);
            v->t[0][0] = x / h * rep0 + cf->off[i][0][0], v->t[0][1] = yf * rep0 + cf->off[i][0][1];
            v->t[1][0] = x / h * rep1 + cf->off[i][1][0], v->t[1][1] = yf * rep1 + cf->off[i][1][1];
            v->t[2][0] = v->t[2][1] = v->t[3][0] = v->t[3][1] = 0.0f;
        }
    }
    return ((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 5 /*TRIANGLESTRIP*/, 2 * FOG_GR_ROWS, q, sizeof(FxVtx4));
}
// v3.84 FIX1 (F4): a Complex slice with Scatter's lamp term: the noise strip laid on the light grid's 17 x 12 vertices (the
// same form as FogLitGrid: ONE TRIANGLELIST DrawPrimitiveUP a slice, 352 triangles; FxVtx4 with the noise coordinates as
// FogCplxStrip, under FogCplxStates' VS 0x444 / stages). Vertex colour = the lit colour of its grid point (FogLitBuild, sampled at
// the vertex's own screen position: the vertices ARE the grid points), alpha = Complex's band (FogCplxBand on the grid's 11 bands
// instead of the strip's FOG_CPLX_ROWS) x Ground Fog's factor when g is given (as FogCplxStripG)
static HRESULT FogCplxLitGrid(void *dev, float w, float h, float z, unsigned char b8, const FogLitT *lt, const FogCplxFrameT *cf, int i,
                              int n, const FogGroundT *g, float wv)
{
    static FxVtx4 q[(FOG_GRID_COLS - 1) * (FOG_GRID_ROWS - 1) * 6];  // (game thread only)
    static const int kC[6] = { 0, 1, 0, 1, 1, 0 }, kR[6] = { 0, 0, 1, 0, 1, 1 };
    const float rep0 = FogCplxRep(i, n, 0), rep1 = FogCplxRep(i, n, 1);
    int c, r, k, m = 0;
    for (r = 0; r < FOG_GRID_ROWS - 1; ++r)
        for (c = 0; c < FOG_GRID_COLS - 1; ++c)
            for (k = 0; k < 6; ++k) {
                const int cc = c + kC[k], rr = r + kR[k];
                const float xf = (float)cc / (float)(FOG_GRID_COLS - 1), yf = (float)rr / (float)(FOG_GRID_ROWS - 1);
                const float x = w * xf, y = h * yf;
                const unsigned char a = FogCplxVtxA(b8, FogCplxBand(yf, cf->yh, cf->gs));
                FxVtx4 *v = &q[m++];
                v->x = x - 0.5f, v->y = y - 0.5f, v->z = z, v->rhw = 1.0f;
                v->c = (DWORD)(g ? FogGroundVtxA(g, a, wv, x, y) : a) << 24 | (lt->rgb[rr][cc] & 0xFFFFFFu);
                v->t[0][0] = x / h * rep0 + cf->off[i][0][0], v->t[0][1] = yf * rep0 + cf->off[i][0][1];
                v->t[1][0] = x / h * rep1 + cf->off[i][1][0], v->t[1][1] = yf * rep1 + cf->off[i][1][1];
                v->t[2][0] = v->t[2][1] = v->t[3][0] = v->t[3][1] = 0.0f;
            }
    return ((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, (UINT)(m / 3), q, sizeof(FxVtx4));
}
// v3.81 F1: + lamp (Infrared Vision's black falloff, NULL: none), drawn after the fog's slices with the same states; + guard
// (dof_sim.h DofFogHoleGuard): the pixels with no scene depth are marked in depth of field's top stencil bits first (the fill's
// own mark quad, DOF_HF_M1) and every slice tests NOTEQUAL that mark, so a closed room's unfilled walls stay unfogged instead
// of one flat sheet; the bits are cleared again (DofStDisarm; the restore and the fault handler clean them too). No Scatter
// in a guarded frame (its blur would glow over the unfogged holes)
// v3.81 F2: + cf (Complex Fog's frame, NULL: Simple): the fog's slices become noise strips (FogCplxStrip, the same count, the
// same depths and alphas at most; the guard and the lamp as before; the lamp stays flat black)
// v3.84 MASK: + plN (the plan without her mask: v3.83's), mk (her mask's box and depths, NULL: none this frame; pl is then plN),
// pw (her view depth), holeW (fog_sim.h FogHoleW: the depth the no-depth pixels fog to; 0 = v3.81's guard, FOG_HOLE_ALL = no
// hole mark, as v3.83); *maskUsed = her mark went in (0 with mk: no 8-bit stencil or a failed mark: plN drawn, fail closed).
// Both marks share depth of field's field (DOF_STENCIL_MASK, cleared first): holes DOF_HF_M1, her FOG_M_CODE; each slice
// tests what fog_sim.h FogSliceTest says (the game's low stencil bits are never touched: mask 0xF0)
// v3.84 GRID: + lit (Scatter's lamp-lit fog, NULL: flat): the fog's flat slices become FogLitGrid's 17 x 12 vertex-coloured
// grids (the same draw calls, the same stencil test per slice); Infrared Vision's lamp stays as it was (v3.84 FIX1 F4: Complex
// strips with Scatter become FogCplxLitGrid: the strip on the same 17 x 12 lit vertices).
// v3.81 F2's Scatter glow over depth of field's blur chain is gone from the fog (the chain stays depth of field's)
// v3.84 CPLX: + gr (Ground Fog's frame, NULL: Off, or not usable this frame, or FogDebug): the fog's slices (not the lamp) become
// strips of FOG_GR_ROWS rows, thicker near her floor (FogGroundQuad / FogCplxStripG; the same draw calls). NULL: exactly v3.83's draws
// v3.84 MERGE: a lit slice with Ground Fog takes the ground factor on its 17 x 12 grid's vertices (12 rows, not FOG_GR_ROWS);
// every slice keeps MASK's stencil test. + wsp: the wisps (fogwisp.inc FogWispDraw) drawn after the slices, BEFORE the field is
// cleared, so they can test her code (only when her mark went in this frame)
static int FogDraw(void *dev, const FogPlanT *pl, const FogPlanT *plN, unsigned rgb, const FogLitT *lit, const FogPlanT *lamp,
                   float holeW, const FogMaskT *mk, float pw, const FogCplxFrameT *cf, const FogGroundT *gr, int wsp,
                   int *quads, int *litQuads, int *maskUsed)
{
    FxSurfDesc8 d;
    float p22, p32, w, h, zh = 0.0f;
    int i, ok = 1, pass, holes = holeW < FOG_HOLE_ALL, mask = mk != NULL, st8 = 0, cur;
    *quads = *litQuads = *maskUsed = 0;
    __try {
        p22 = *(volatile float *)(0x12E3ED0 + 4 * 10), p32 = *(volatile float *)(0x12E3ED0 + 4 * 14);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 1;
    }
    if (!DofCtxSave(dev, &g_dofCtx, 0)) return 1;  // a failed query: skipped (nothing changed yet)
    if (!g_dofCtx.rt || !g_dofCtx.ds || FAILED(((FxGetDesc_t)VT(g_dofCtx.rt, 8))(g_dofCtx.rt, &d)) || d.w < 64 || d.h < 64) {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 3)) LogAnomaly("fog", "no target or depth-stencil surface at 004EFBCA (frame %ld): not drawn", g_fxFrame);
        DofCtxRestore(dev);
        return 1;
    }
    w = (float)d.w, h = (float)d.h;
    if (holes || mask) {  // v3.81 F1: only on a depth-stencil with 8 stencil bits (or a format not known here: tried, as depth of field)
        FxSurfDesc8 zd;
        memset(&zd, 0, sizeof zd);
        zh = DofDepthAt(DOF_HOLE_W, p22, p32);
        st8 = SUCCEEDED(((FxGetDesc_t)VT(g_dofCtx.ds, 8))(g_dofCtx.ds, &zd)) && DofStencil8(zd.fmt) != 0;
        if (!st8 || !(zh > 0.0f && zh < 1.0f)) holes = 0;
        if (!st8) mask = 0;
    }
    if (holes || mask) {
        DofStArm(&g_dofCtx.sv.vp, w, h, -1e9f, 1e9f);  // DF343-001: cleaned below, by DofCtxRestore and by the fault handler
        if (!DofStencilClean(dev, w, h, -1e9f, 1e9f) ||
            (holes && !DofHfMarkQuad(dev, w, h, zh, 8 /*ALWAYS*/, DOF_HF_M1, 3 /*REPLACE*/, 1 /*KEEP*/))) {  // M1 = no scene depth
            static volatile LONG s_q;
            if (LogQuota(&s_q, 3)) LogAnomaly("fog", "the holes' stencil mark failed: this frame not drawn (frame %ld)", g_fxFrame);
            DofCtxRestore(dev);
            return 1;
        }
        // v3.84 MASK: her code where the scene is nearer than her back, then back to 0 where it is nearer than her front (her
        // depth band only; the no-depth holes never pass either quad: they keep M1)
        if (mask && !(FogMaskQuad(dev, &mk->r, mk->zBack, 8 /*ALWAYS*/, 3 /*REPLACE*/) &&
                      (!(mk->zFront > 0.0f) || FogMaskQuad(dev, &mk->r, mk->zFront, 3 /*EQUAL*/, 2 /*ZERO*/))))
            mask = 0;  // (a half-made mark is never tested: FogSliceTest gives no PLAYER / BOTH test with mask 0)
    }
    *maskUsed = mask;
    if (!mask) pl = plN;  // fail closed: v3.83's plan (the start beyond her x 1.1)
    DofFlatStates(dev);                           // FxBase (no stencil, no fog, no alpha test), stage 0 = the diffuse colour
    DofRs(dev, 168 /*COLORWRITEENABLE*/, 7);      // RGB (the back buffer's alpha untouched)
    DofRs(dev, 7 /*ZENABLE*/, 1);
    DofRs(dev, 14 /*ZWRITEENABLE*/, 0);
    DofRs(dev, 23 /*ZFUNC*/, 5 /*GREATER*/);      // SH4's depth runs backwards: the quad passes where the scene lies beyond it
    DofRs(dev, 27 /*ALPHABLENDENABLE*/, 1);
    DofRs(dev, 19 /*SRCBLEND*/, 5 /*SRCALPHA*/);
    DofRs(dev, 20 /*DESTBLEND*/, 6 /*INVSRCALPHA*/);
    cur = -1;  // v3.84 MASK: each slice's stencil test (FogSliceTest; read only: write mask 0, every op KEEP), set when it changes
    for (pass = 0; pass < 2 && ok; ++pass) {  // v3.81 F1: 0 the fog, 1 Infrared Vision's lamp (black)
        const FogPlanT *p = pass ? lamp : pl;
        const DWORD col = pass ? FOG_IR_RGB : rgb & 0xFFFFFFu;
        const int strips = !pass && cf;  // v3.81 F2: Complex Fog's noise strips (the lamp stays flat)
        if (!p) continue;
        if (strips) FogCplxStates(dev, 1);
        for (i = 0; i < p->n && ok; ++i) {
            float z;
            unsigned qrgb;
            unsigned char qb8;
            FogDbgSlice(g_fogDbg, i, col, p->b8[i], &qrgb, &qb8);  // v3.84 DBG: FogDebug=1: the slice's own hue, a fixed alpha (off: unchanged)
            if (!qb8 || !FogQuadZ(p->w[i], p22, p32, &z)) continue;  // (beyond the far plane or before the near one: none)
            {
                const int t = FogSliceTest(p->w[i], mask, mask ? mk->wBack : 0.0f, pw, holes, holeW);
                if (t != cur) FogSliceStencil(dev, t), cur = t;
            }
            if (strips && lit && !g_fogDbg)  // v3.84 FIX1 (F4): Complex + Scatter: the strip on the lit grid (+ Ground Fog)
                ok = SUCCEEDED(FogCplxLitGrid(dev, w, h, z, qb8, lit, cf, i, p->n, gr, p->w[i])), ++*litQuads;
            else if (strips)  // v3.81 F2 Complex (flat colour); v3.84 CPLX: + Ground Fog
                ok = gr ? SUCCEEDED(FogCplxStripG(dev, w, h, z, qb8, qrgb, cf, i, p->n, gr, p->w[i]))
                        : SUCCEEDED(FogCplxStrip(dev, w, h, z, qb8, qrgb, cf, i, p->n));
            else if (!pass && lit && !g_fogDbg)  // v3.84 GRID: lit grid (+ v3.84 MERGE: the ground factor on its vertices)
                ok = SUCCEEDED(FogLitGrid(dev, w, h, z, qb8, lit, gr, p->w[i])), ++*litQuads;
            else if (!pass && gr)  // v3.84 CPLX: Ground Fog
                ok = SUCCEEDED(FogGroundQuad(dev, w, h, z, qb8, qrgb, gr, p->w[i]));
            else
                ok = SUCCEEDED(DofQuadZ(dev, w, h, z, (DWORD)qb8 << 24 | qrgb, -1e9f, 1e9f));
            ++*quads;
        }
        if (strips) FogCplxStates(dev, 0);
    }
    if (ok && wsp) FogWispDraw(dev, w, h, *maskUsed, pw);  // v3.84 MERGE: the wisps while her code is still in the field (own fault path)
    if (holes || mask || st8) DofStDisarm(dev);  // v3.81 F1: our bits back to zero (a failed cleanup is logged there; DofCtxRestore tries again)
    DofCtxRestore(dev);
    return ok;
}
static void FogFrame(void *dev)
{
    const int lv = FogRowGet(0);
    int phase, play, capture, roomDrawn, r302, gate, gpu, spec, quads = 0, gateLv, cplx, gphase;
    DWORD room;
    float dt, pw = 0.0f, fig[2][2], specK = 1.0f;
    int figOk = 0, playerOk = 0;
    Viewport8 vp;
    LARGE_INTEGER t0, t1;
    spec = FogSpecNow();
    cplx = FxrFogStyle() == FXR_STYLE_COMPLEX && !g_fogCplxOff;  // v3.81 F2: Fog Style
    gateLv = FogGateLevel(lv, spec);  // v3.81 F1: Infrared Vision's lamp draws with the Fog row Off too
    if (g_fxOn && g_fx[FX_FILTER] == FXF_SKETCH && gateLv != FOG_OFF) {  // v3.83 FL (E2): no Refined fog under Memo Sketch (Simple
        static int s_skLogged;  // or Complex), as if the Fog row were Off: far edges exist for its edge passes to find (the fog
        if (!s_skLogged++)      // flattened everything past its start to one tone: no line); the Fog rows keep their values
            Log("fog: Memo Sketch draws: no fog under it (its edge passes need the far walls' steps; the Fog rows keep their values)");
        gateLv = FOG_OFF;
    }
    g_fogWantsFill = 0;
    if (gateLv == FOG_OFF || g_fogFailed) {  // Off: nothing read, nothing drawn (depth of field exactly as v3.79)
        g_fogK = 0.0f, g_fogLastT = 0, g_fogCutT = 0.0f;
        return;
    }
    phase = *(volatile int *)0xFD5C20, capture = *(volatile int *)0x12E3E2C == 1, play = FxGameplay();
    room = *(volatile DWORD *)0xFD5A90 << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF);
    roomDrawn = *(volatile int *)0xFD6C78 != 0, r302 = DofIsRoom302(room >> 16);
    if (!g_dofQf.QuadPart) QueryPerformanceFrequency(&g_dofQf);
    QueryPerformanceCounter(&t0);
    dt = g_fogLastT && g_dofQf.QuadPart ? (float)((double)(t0.QuadPart - g_fogLastT) / (double)g_dofQf.QuadPart) : 0.0f;
    g_fogLastT = t0.QuadPart;
    if (play) {
        DofRoomTick(room);  // (idempotent: DofFrame's own call then finds the room already set)
        if (room != g_fogRoom) g_fogRoom = room, g_fogElig = 0, g_fogGateWas = -1, g_fogRoomOff = 0, g_fogGuardWas = -1;
    }
    gpu = BgGpuLevel();
    gphase = FogCutPhase(g_fogCutscenes, phase);  // v3.84 CPLX: In Cutscenes On: a cut-scene (phase 1) is drawn as play
    gate = FogGateSpirit(FogGate(gateLv, play, gphase, roomDrawn, r302, g_dofProbeState, gpu >= BGG_OFF, g_fogFailed),
                         spec == FOGX_SPIRIT && !cplx);  // v3.81 F2: Complex's layers draw under Spirit Vision (BUILD_PLAN 3)
    if (gate == FOGG_SPIRIT && !g_fogSpiritSeen) {  // v3.80 E4b: once a session (as depth of field's DF359 line)
        g_fogSpiritSeen = 1;
        Log("fog: Spirit Vision draws: the fog keeps out of it (its edge pass would turn the fog's depth steps into lines; depth of "
            "field keeps out too; the Fog row says \"Not with Spirit Vision.\")");
    }
    if (gate == FOGG_PROBEWAIT || gate == FOGG_ON || FogGateSoft(gate)) {
        if (FAILED(((Viewport_t)VT(dev, FXV_GETVP))(dev, &vp)) || !FxOnBackBuffer(dev)) return;
        playerOk = DofPlayer(&vp, &pw, fig, &figOk);
    }
    if (gate == FOGG_PROBEWAIT) {  // depth of field's probe only runs while its gate is on: with In Play Off the fog runs it
        const int dofGate = DofGateSpirit(DofGateRows(DofPlayGet(), DofCutGet(), play, phase, roomDrawn, r302),
                                          DofSpiritNow(), g_dofSpiritKeep);
        ++g_fogElig;
        if ((dofGate != DOFG_ON || g_dofFailed) && playerOk && pw > DOF_F_NOFOCUS && !capture && !GtFadeLiveNow() &&
            g_fogElig >= (unsigned)DOF_PROBE_AFTER * (unsigned)(1 + g_dofProbeTries)) {
            float figc[2][2];
            memcpy(figc, fig, sizeof figc);
            DofProbeStep(dev, room, pw, figc, figOk, &vp, "fog");
            gate = FogGateSpirit(FogGate(gateLv, play, gphase, roomDrawn, r302, g_dofProbeState, gpu >= BGG_OFF, g_fogFailed), 0);
        }
    }
    g_fogWantsFill = FogGateDraws(gate);  // v3.81 F1: DofFrame asks the next room draw for the walls' capture (one frame late)
    if (gate != g_fogGateWas) {  // each change of reason once per room (verbose; the room-off one always)
        static volatile LONG s_q, s_q2;
        if (gate == FOGG_ROOMOFF) {
            g_fogRoomOff = 1;
            if (LogQuota(&s_q2, 30))
                Log("fog: stage %lX room %lX: off in this room: the depth probe found %s (flat or player-only depth; the Fog row "
                    "says \"Not available in this room.\")", room >> 16, room & 0xFFFF, kDofProbeName[g_dofProbeVerdict]);
        } else if (LogQuota(&s_q, 300)) {
            LogV("fog: stage %lX room %lX: %s", room >> 16, room & 0xFFFF, kFogWhy[gate]);
        }
        g_fogGateWas = gate;
    }
    g_fogK = FogEase(g_fogK, gate, dt);
    g_fogCutT = FogCutEase(g_fogCutT, g_fogCutscenes && phase == 1 && gate == FOGG_ON, dt);  // v3.84 CPLX: the close-up rule blends in
    if (!(g_fogK > 0.0f) || !roomDrawn || g_dofProbeState != 1 || gpu >= BGG_OFF || !(gate == FOGG_ON || FogGateSoft(gate))) return;
    g_bgGpuDofStamp = g_bgFrameNo;  // (the GPU ladder's depth levels are useful while the fog draws)
    {
        static FogPlanT s_pl;  // (game thread only)
        static FogPlanT s_plN;  // v3.84 MASK: the plan without her mask (v3.83's), drawn if her mark cannot go in this frame
        static FogMaskT s_mk;
        const FogPlanT *plN = &s_pl;
        const FogMaskT *mk = NULL;
        float holeW, wallW = 0.0f, p22 = 0.0f, p32 = 0.0f;
        int maskWhy = FOGMW_NOPLAYER, maskUsed = 0;
        static FogLitT s_lit;  // v3.84 GRID: Scatter's lamp-lit vertex colours
        static FogPlanT s_lamp;  // v3.81 F1: Infrared Vision's lamp
        static FogCplxFrameT s_cf;  // v3.81 F2
        static FogGroundT s_gr;     // v3.84 CPLX
        const FogCplxFrameT *cf = NULL;
        const FogLitT *lit = NULL;
        const FogGroundT *gr = NULL;
        int wsp;  // v3.84 MERGE: the wisps prepared this frame (drawn inside FogDraw)
        const FogPlanT *lamp = NULL;
        unsigned rgb;
        int litQuads = 0, scat = FogRowGet(3), litWhy = 0, guard, closed;
        const int nSl = FogSlicesN(lv, 0, gpu >= BGG_HALF);  // (v3.83's count: unmasked plans, the lamp; FIX1 F10: masked below)
        rgb = FogColour(FogRowGet(2), room >> 16, spec, &specK);
        if (cplx) specK = FogCplxSpecK(spec);  // v3.81 F2: the layers x the same FOGX k (Spirit Vision 0.35, its pale tint)
        // v3.84 MASK: her stencil mask this frame (fog_sim.h "v3.84 MASK"): found, on screen, an 8-bit stencil; else v3.83's plan
        __try {
            p22 = *(volatile float *)(0x12E3ED0 + 4 * 10), p32 = *(volatile float *)(0x12E3ED0 + 4 * 14);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            p22 = p32 = 0.0f;
        }
        if (playerOk && pw > 0.0f && p32 > 0.0f) maskWhy = FogMaskFind(&vp, p22, p32, &s_mk);
        if (maskWhy == FOGMW_ON && !FogStencilOk(dev)) maskWhy = FOGMW_STENCIL;
        FogPlanM(cplx, lv, FogRowGet(1), playerOk ? pw : 0.0f, g_fogK * specK * FogCutK(g_fogCutT), FogSlicesN(lv, maskWhy == FOGMW_ON, gpu >= BGG_HALF), maskWhy == FOGMW_ON, &s_pl);  // (Fog Off under Infrared Vision: n 0)
        if (maskWhy == FOGMW_ON) {
            FogPlanM(cplx, lv, FogRowGet(1), pw, g_fogK * specK * FogCutK(g_fogCutT), nSl, 0, &s_plN);
            plN = &s_plN, mk = &s_mk;
        }
        if (g_fogCutT > 0.0f && s_pl.n > 0) {  // v3.84 CPLX: In Cutscenes: no nearer than 600, nor than the scene's focus x 1.5
            // v3.84 MERGE: after MASK's plans, both of them (her masked start is pushed out too, so the push always holds)
            const int sceneOn = *(volatile int *)0x137FA1C != 0 && *(volatile int *)0x137FA10 != 0;  // (dof.inc DofFrame's reads)
            const float sceneF = *(volatile float *)0x137FA04;
            FogCutShift(&s_pl, FogCutMinStart(sceneOn, sceneF), g_fogCutT);
            if (plN != &s_pl) FogCutShift(&s_plN, FogCutMinStart(sceneOn, sceneF), g_fogCutT);
            if (phase == 1 && !g_fogCutN++)
                Log("fog: In Cutscenes: first cut-scene frame drawn: the fog from view depth %.0f (at least %.0f; the scene's focus %s %.0f), "
                    "top x %.2f (Fog %s)", s_pl.start, FogCutMinStart(sceneOn, sceneF), sceneOn ? "at" : "off, was", sceneF,
                    FogCutK(g_fogCutT), kFogName[lv]);
        }
        if (spec == FOGX_IR && FogIrLampPlan(playerOk ? pw : 0.0f, g_fogK, nSl, &s_lamp)) lamp = &s_lamp;
        if (s_pl.n <= 0 && !lamp) return;
        FogGridInstall();  // v3.84 GRID: the first frame the fog draws (once; its own byte checks; refused: the fog draws as before)
        // v3.81 F1 (NOTES_B 1, the One Truth room's hard line): the walls' depth fill BEFORE the slices (it ran only inside DofFrame,
        // after the fog, and not at all with depth of field Off). Strictly sequential: DofHfRun saves and puts back g_dofCtx itself,
        // then FogDraw saves its own. DofFrame skips its call this frame (g_dofHfDoneFrame)
        DofHfRun(dev, room, 0, 0, 1);
        g_dofHfDoneFrame = g_fxFrame;
        closed = g_dofHoleProbed ? DofHolesWhy(g_dofHoleHist, g_dofHoleProbed, g_dofHoles) == DOFH_WALL : DofHfKnownClosed((unsigned long)room);
        guard = DofFogHoleGuard(closed, g_dofHfWhy, g_dofHfParts);
        // v3.84 MASK (INV_FX C, the user: looking up = "Same as level view"): the no-depth pixels fog like the room's far wall (the
        // probe's farthest real band, dof_sim.h DofHoleWallW), closed room or open air; no estimate: v3.81 / v3.83 as before
        if (g_dofHoleProbed) wallW = DofHoleWallW(g_dofHoleHist, g_dofHoleF, playerOk ? pw : 0.0f);
        holeW = FogHoleW(wallW, guard);
        guard = guard || holeW < FOG_HOLE_ALL;  // (the line below: logged when the holes' rule changes)
        if (guard != g_fogGuardWas) {
            static volatile LONG s_q;
            if (LogQuota(&s_q, 60))
                LogV("fog: stage %lX room %lX: %s%.0f; the walls' depth fill is %s", room >> 16, room & 0xFFFF, !guard ?
                     "no hole mark (no depth estimate; the no-depth pixels take every slice, as v3.83)" : holeW > 0.0f ?
                     "the no-depth pixels (open ceiling, sky) fog like the room's far wall at view depth " : "a closed room with no depth "
                     "estimate: its no-depth walls are left unfogged (no Scatter) ", guard && holeW > 0.0f ? holeW : 0.0f,
                     (unsigned)g_dofHfWhy < DOFHF_N ? kDofHfWhy[g_dofHfWhy] : "?");
            g_fogGuardWas = guard;
        }
        if (g_fogDbg) {  // v3.84 DBG: FogDebug=1: the picture is the slices' hues only (flat, no noise, no Scatter glow); ONE line a room
            static DWORD s_dbgRoom = 0xFFFFFFFFu;
            if (room != s_dbgRoom) {
                static volatile LONG s_q;
                s_dbgRoom = room;
                if (LogQuota(&s_q, 200))
                    Log("fog debug: stage %lX room %lX: her view depth %.0f, planned start w %.0f, top w %.0f, %d slice(s), depth probe %d (%s), "
                        "hole guard %s (holes fog to w %.0f), her mask %s (%s), start floor %.0f (%s), Fog %s, Density %s, %s (%s), light grid hook %s (the grid is not dimmed in the debug view), "
                        "Scatter %s (no lamp term in the debug view), Ground Fog %s (no ground factor in the debug view), In Cutscenes %s "
                        "(cut-scene blend %.2f), Wisps %s (none in the debug view)",
                        room >> 16, room & 0xFFFF, playerOk ? pw : 0.0f,
                        s_pl.n > 0 ? s_pl.w[0] : 0.0f, s_pl.n > 0 ? s_pl.w[s_pl.n - 1] : 0.0f, s_pl.n, g_dofProbeState,
                        kDofProbeName[g_dofProbeVerdict], guard ? "on" : "off", holeW >= FOG_HOLE_ALL ? -1.0f : holeW,
                        mk ? "on" : "off", kFogMaskWhy[maskWhy], mk ? FogStartM(lv, FogRowGet(1)) : FogStartW(lv, FogRowGet(1), playerOk ? pw : 0.0f),
                        mk ? "the density's own start" : "her depth x 1.1", kFogName[lv], kFogDenName[FogRowGet(1)],
                        cplx ? "Complex" : "Simple", kFogSpecName[spec], g_fogGridOn == 1 && !g_fogGridFault ? "on" : "off",
                        kFogScatName[scat], kFogGrName[(unsigned)g_fogGround < FOG_GR_N ? g_fogGround : 0],
                        g_fogCutscenes ? "On" : "Off", g_fogCutT, kWspName[(unsigned)g_fogWisps < WSP_N ? g_fogWisps : 0]);
            }
        }
        if (cplx && s_pl.n > 0) DofDevCheck(dev);  // v3.81 F2: a new device forgets the old one's noise first (idempotent)
        if (cplx && s_pl.n > 0 && !g_fogDbg && FogNoiseTex(dev)) {  // v3.81 F2 (no noise texture on this device: Simple, logged once there)
            FogCplxFrame(&s_cf, s_pl.n, spec, dt);
            if (!g_fogCplxOff) cf = &s_cf;
        }
        // v3.84 GRID (the user: "Scattering should scatter the fog not the lights"): Scatter Low / High = the fog lit by the lamps
        // near it (foglit_sim.h), from the light grid's cells of the last frame; anything missing: flat fog (no glow, never an error)
        if (scat != FOGS_OFF) {
            litWhy = FogLitWhy(g_fogDbg, FogLitK(scat, spec, 0), g_fogGridOn == 1 && !g_fogGridFault,  // v3.84 FIX1 F4: Complex lit too
                               FogLitFresh(g_fogGridHave, (unsigned)g_fogGridStamp, (unsigned)g_fxFrame), s_pl.n);
            if (!litWhy) FogLitBuild(&s_lit, rgb, scat, spec), lit = &s_lit;
            if (litWhy != g_fogLitWhyWas) {
                static const char *const kW[7] = { "drawn (the fog glows round the lamps)", "the debug view (plain hues)",
                    "this filter has no lamp term (Thermal / Spirit Vision)", "the light grid is not hooked", "no lamps lit last frame (or "
                    "the grid did not run)", "(not used since v3.84 FIX1)", "no fog slices (the Fog row Off)" };
                static volatile LONG s_q;
                if (LogQuota(&s_q, 60)) LogV("fog: Scatter %s: %s", kFogScatName[scat], kW[litWhy]);
                g_fogLitWhyWas = litWhy;
            }
        }
        if (s_pl.n > 0 && !g_fogDbg && FogGroundPhaseOk(phase) && FogGroundFrame(&s_gr, playerOk ? pw : 0.0f, playerOk, fig, figOk, &vp)) gr = &s_gr;  // v3.84 CPLX
        wsp = FogWispPrep(dev, lv, FogRowGet(1), spec, rgb, g_fogK, playerOk ? pw : 0.0f, figOk ? fig : NULL, &vp, dt, phase);  // v3.84 WISP (FIX1 F1: none in a cut-scene)
        if (!FogDraw(dev, &s_pl, plN, rgb, lit, lamp, holeW, mk, playerOk ? pw : 0.0f, cf, gr, wsp, &quads, &litQuads, &maskUsed)) {
            FogFail("a fog quad could not be drawn");
            return;
        }
        FogWispLog(room, playerOk ? pw : 0.0f, spec);  // v3.84 WISP: the once-a-room line (drawn inside FogDraw)
        {   // v3.84 GRID: the light grid (after us in this frame) dimmed by the fog that was drawn: its top alpha (eased, x the filter's
            // k; Infrared Vision's lamp counted too), whatever Scatter says (foglit_sim.h FogGridDim)
            float aTop = s_pl.n > 0 ? FogAlphaAt(&s_pl, 1e30f) : 0.0f;
            if (lamp && FogAlphaAt(lamp, 1e30f) > aTop) aTop = FogAlphaAt(lamp, 1e30f);
            g_fogGridDimN = FogGridDim(aTop, 1), g_fogGridDimF = FogGridDim(aTop, 0);
            if (g_fogGridOn == 1 && quads > 0 && !g_fogDbg) FogArmSet(&g_fogGridArm, (long)g_fxFrame);  // v3.84 FIX1 F5: never in FogDebug
        }
        if (mk && !maskUsed) maskWhy = FOGMW_MARK;
        {   // v3.84 MASK: each reason her mask is missing, logged once a session (that frame drew v3.83's plan); the first masked frame
            static unsigned s_seen;
            if (maskWhy != FOGMW_ON && maskWhy != FOGMW_NOPLAYER && !(s_seen & 1u << maskWhy)) {
                s_seen |= 1u << maskWhy;
                Log("fog: her stencil mask is off for this frame: %s (the fog begins beyond her view depth x 1.1, as v3.83; logged once)",
                    kFogMaskWhy[maskWhy]);
            }
            if (maskUsed && !g_fogMaskN++)
                Log("fog: her stencil mask: first frame drawn (code %u in the top stencil bits, her box %.0f x %.0f px, depth band %.0f .. %.0f): "
                    "the fog begins at view depth %.0f (Fog %s, Density %s), she stays clear", FOG_M_CODE, s_mk.r.x1 - s_mk.r.x0,
                    s_mk.r.y1 - s_mk.r.y0, s_mk.wc - FOG_M_FRONT, s_mk.wBack, s_pl.start, kFogName[lv], kFogDenName[FogRowGet(1)]);
        }
        QueryPerformanceCounter(&t1);
        ++g_fogDrawnN;
        if (!g_fogFirst++) {
            const FogPlanT *lg = s_pl.n > 0 ? &s_pl : &s_lamp;  // v3.81 F1: Fog Off under Infrared Vision: the lamp's depths
            Log("fog: first frame drawn (Fog %s, Density %s, Colour %s%s, %s%s): %d quad(s) from view depth %.0f to %.0f (her depth %.0f), "
                "%.2f ms", kFogName[lv], kFogDenName[FogRowGet(1)], kFogColName[FogRowGet(2)],
                FogRowGet(2) == FOGC_WORLD ? " (this world's tint)" : "", kFogSpecName[spec], lamp ? ", its lamp's black falloff" : "",
                quads, lg->n > 0 ? lg->w[0] : 0.0f, lg->n > 0 ? lg->w[lg->n - 1] : 0.0f, pw,
                g_dofQf.QuadPart ? (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)g_dofQf.QuadPart : 0.0);
        }
        if (cf && !g_fogCplxN++)
            Log("fog: Complex Fog: first frame drawn: %d noise strip(s) of %d rows (the same draw calls as Simple), from view depth %.0f "
                "to %.0f, %s (%s)", s_pl.n, FOG_CPLX_ROWS, s_pl.w[0], s_pl.w[s_pl.n - 1], s_cf.gs ? "thick below the horizon" :
                "flat bands (no horizon)", kFogSpecName[spec]);
        if (lit && litQuads > 0 && !g_fogLitN++)
            Log("fog: Scatter %s: first lamp-lit frame: %d slice(s) as 17 x 12 grids from the light grid's cells (lamp term k %.2f, %s)",
                kFogScatName[scat], litQuads, FogLitK(scat, spec, 0), kFogSpecName[spec]);
    }
}
