// ================================================================ v3.80 E5: the Otherworld Lens' ghost (the collector)
// The lens' driver (BUILD_PLAN 4.2): the nearest actor ghost drawn this frame. LnCollect runs at the start of every
// registry model draw (screenfx.inc ThermDrawC, 0x52AEB5, beside DpCollect / EchoCollect), so it sees each ghost the game
// draws, under any filter (before Thermal's hide and Spirit Vision's branch). It keeps COPIES only: the ghost's work
// position (task + 0x408 -> +0, as svveins.inc SvbAura / SvWorkPos), lifted to the chest (SvChestH), its type and its xz
// distance to the player (0x10A0F60), stamped with g_fxFrame. No task, record or model pointer outlives the call. A stamp
// that is not this frame's means "no ghost" (post.inc PpLensFrame). Every read is inside __try; a value that is not finite
// is skipped; a fault drops this frame's ghost (logged at most 3 times). Cost: nothing while the lens is Off or outside
// play; else ThermClassify's reads for each body (as Ghost Vision) and the first ghost's viewport query.
// Pure maths: post_sim.h (LnCurve, LnProject, ...); test\lens_sim_test.c.
static LONG g_lnStamp = -100;   // the frame (g_fxFrame) of the copies below
static int g_lnHave;            // a ghost this frame
static float g_lnD;             // its xz distance to the player (units)
static float g_lnP[3];          // its chest point (world, y down)
static int g_lnType;            // its enemy type (the log)
static Viewport8 g_lnVp;        // the 3D viewport in force at the first ghost of the frame
static int g_lnVpOk;
static volatile LONG g_lnFaultQ;

static void LnCollect(const BYTE *task, BYTE *model)
{
    int kind = 0, type = 0;
    float p[3], q[3], d;
    if (!g_ppOn || g_ppDead || g_ppFailed[PPE_LENS] || g_pp[PPE_LENS] != PPL_ON || !task || !model) return;
    __try {
        const BYTE *w;
        if (*(volatile int *)0xFD5C20 != 0) return;  // play only (phase 0): elsewhere the stamp goes stale = no ghost  (v3.80 Z, Codex LENS-MEM-001: read inside the guard)
        if (g_lnStamp != g_fxFrame) g_lnStamp = g_fxFrame, g_lnHave = 0, g_lnVpOk = 0;
        if (ThermClassify(task, 0, &kind, &type) != 2 || kind != GVK_ACTOR) return;  // actor ghosts only (not walls, not Room 302)
        w = *(const BYTE *const *)(task + 0x408);
        if (!w) return;
        memcpy(p, w, sizeof p);                     // the work position (copied now; the task is not kept)
        memcpy(q, (const void *)0x10A0F60, sizeof q);  // the player
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_lnHave = 0;
        if (LogQuota(&g_lnFaultQ, 3)) LogAnomaly("post", "the Otherworld lens' ghost read faulted (code %08lX): no ghost this frame", GetExceptionCode());
        return;
    }
    if (!_finite(p[0]) || !_finite(p[1]) || !_finite(p[2]) || !_finite(q[0]) || !_finite(q[2])) return;
    d = sqrtf((p[0] - q[0]) * (p[0] - q[0]) + (p[2] - q[2]) * (p[2] - q[2]));
    if (!_finite(d)) return;
    if (g_lnHave && d >= g_lnD) return;
    if (!g_lnVpOk) {  // the first ghost of a frame: the 3D viewport the world is drawn in (as DpCollect)
        void *dev = DEV;
        g_lnVpOk = dev && SUCCEEDED(((Viewport_t)VT(dev, FXV_GETVP))(dev, &g_lnVp)) && g_lnVp.w >= 16 && g_lnVp.h >= 16;
    }
    g_lnHave = 1, g_lnD = d, g_lnType = type;
    g_lnP[0] = p[0], g_lnP[1] = p[1] - SvChestH(type), g_lnP[2] = p[2];  // y points down: the chest
}
// this frame's ghost (1) and its distance; 0 = none (stale stamp, none drawn, or not in play)
static int LnGhostNow(float *d)
{
    if (g_lnStamp != g_fxFrame || !g_lnHave) return 0;
    *d = g_lnD;
    return 1;
}
// the ghost's point on the frame (post_sim.h LnProject over the game's world -> GS matrix 0x55BF50 and GvScreen's
// mapping). 0 = no usable point (treated as no centre: the middle).
static __declspec(align(16)) float g_lnM[16];
static int LnGhostCentre(float *u, float *v, float *k)
{
    LnMap m;
    float h[4];
    int j;
    if (g_lnStamp != g_fxFrame || !g_lnHave) return 0;
    __try {
        ((void(__cdecl *)(float *))0x55BF50)(g_lnM);  // this frame's camera (as Item Shine, GvPass)
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (LogQuota(&g_lnFaultQ, 3)) LogAnomaly("post", "the Otherworld lens' camera matrix faulted (code %08lX): the lens in the middle", GetExceptionCode());
        return 0;
    }
    for (j = 0; j < 4; ++j) h[j] = g_lnP[0] * g_lnM[j] + g_lnP[1] * g_lnM[4 + j] + g_lnP[2] * g_lnM[8 + j] + g_lnM[12 + j];
    if (g_haveConsts && g_native.c2[0] != 0.0f && g_native.c2[1] != 0.0f)
        m.sx = g_native.c2[0], m.ox = g_native.c3[0], m.sy = g_native.c2[1], m.oy = g_native.c3[1];
    else
        m.sx = 1.0f / 256.0f, m.ox = -2048.0f / 256.0f, m.sy = -1.0f / 224.0f, m.oy = 2048.0f / 224.0f;
    m.fw = FxW(), m.fh = FxH();
    if (g_lnVpOk) m.vx = (float)g_lnVp.x, m.vy = (float)g_lnVp.y, m.vw = (float)g_lnVp.w, m.vh = (float)g_lnVp.h;
    else m.vx = m.vy = 0.0f, m.vw = m.fw, m.vh = m.fh;
    return LnProject(h, &m, u, v, k);
}
