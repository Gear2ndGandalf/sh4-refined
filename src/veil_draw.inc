// veil_draw.inc - v3.81 V1: the lens veil's bodies (declared in veil.inc; the pure part in veil_sim.h). Included at the end of
// fadein.inc: it needs screenfx.inc (ThermDrawC, ThermClassify, g_thermHot, the glow's GvEnt / g_gvGlowC), post.inc (the
// lens state) and Fade In (FiDrawC, FiSeenOnly, g_fiReady, FI_SEE_THROUGH).
// Veiled: an enemy actor ghost (ThermClassify class 2, GVK_ACTOR, type 0x0B..0x0F: victims, Cynthia, Jasper, Andrew,
// Richard, pinned ones, their Enemy Copies) and the arriving placeholder (task update 0x486030, same spawn id as the ghost it
// becomes). Not Walter 0x10, the wall portals, Room 302 hauntings, companions. Only while the lens row is On and the lens is
// alive (post.inc), 0x45C880 is stock (g_fiReady), in play (phase 0xFD5C20 == 0); a cut-scene draws them as the game does,
// a pause keeps the last vis. A 32-entry table per room visit keyed by spawn id; an entry unseen for LV_UNSEEN_S starts
// again from unseen. Every game read and the see-through call are inside __try; a fault turns the veil off for the session
// (ghosts drawn as v3.80, logged once). Cost: nothing while the lens is Off; else ThermClassify's reads for each body.
#include "obscure.inc"  // v3.83 OV: Obscure Victims (ObHides: the six cues below hide a victim ghost whatever the veil says)
typedef struct {
    const void *task;
    unsigned id;          // spawn id (the key; 0 = keyed by task alone)
    int type, jasper, inside;
    float vis, drawn;     // the eased level; this frame's level with the flicker
    double tSeen;         // veil clock at its last draw
    LONG stamp;           // g_fxFrame of `drawn`
} VeEnt;
#define VE_N 32
static VeEnt g_ve[VE_N];
static DWORD g_veKey = 0xFFFFFFFFu;     // the room visit (as fadein.inc FiFrameTick)
static double g_veClock;                // the veil clock (s, advances once a drawn frame, play only)
static LONG g_veClockFrame = -100;
static float g_veDt;                    // this frame's step (s)
static LARGE_INTEGER g_veQpc;
static volatile int g_veFail;
static int g_veSaid, g_veHid, g_veShown;  // the first-use line; this room visit's counts (the room line)
static float g_veMinD = 1.0e9f;
static volatile LONG g_veQuotaRoom;
static float g_veGlowBase[5][4], g_veGlowLast[5][4];  // the glow constants as the pass set them / as VlGlowK last left them
static int g_veGlowHave;

static int VeOn(void)
{
    return !g_veFail && g_fiReady && g_ppOn && !g_ppDead && !g_ppFailed[PPE_LENS] && g_pp[PPE_LENS] == PPL_ON;
}
static void VeFailNow(const char *where, DWORD code)
{
    if (g_veFail) return;
    g_veFail = 1;
    Log("lens veil: a fault in %s (code %08lX): the veil is off for this session (ghosts are drawn as the game draws them)", where, code);
    LogAnomaly("lens veil", "a fault in %s (code %08lX): off for the session", where, code);
}
static void VeTick(void)  // once a drawn frame: the clock and the room visit
{
    LARGE_INTEGER now, f;
    const DWORD key = g_enmInstalled && !g_enmFail ? (DWORD)g_enmDoorSerial : 0x80000000u | (DWORD)(ENM_STAGE & 0xFF) << 8 | (DWORD)(ENM_ROOM & 0xFF);
    if (g_fxFrame != g_veClockFrame) {
        double dt = 0.0;
        QueryPerformanceCounter(&now);
        if (g_veQpc.QuadPart && QueryPerformanceFrequency(&f) && f.QuadPart) dt = (double)(now.QuadPart - g_veQpc.QuadPart) / (double)f.QuadPart;
        if (!(dt > 0.0)) dt = 0.0;
        if (dt > 0.1) dt = 0.1;  // a load or pause adds at most 0.1 s
        g_veQpc = now, g_veClockFrame = g_fxFrame;
        g_veClock += dt, g_veDt = (float)dt;
    }
    if (key != g_veKey) {
        if ((g_veHid || g_veShown) && LogQuota(&g_veQuotaRoom, 300))
            Log("lens veil: room visit done: %d ghost draws unseen, %d revealed (nearest %.0f units)", g_veHid, g_veShown, g_veMinD);
        g_veKey = key, g_veHid = g_veShown = 0, g_veMinD = 1.0e9f;
        memset(g_ve, 0, sizeof g_ve);
    }
}
// the entry for (task, id), made if new (the oldest goes when full)
static VeEnt *VeGet(const void *task, unsigned id, int type)
{
    int i, k = -1, freeK = -1, oldK = 0;
    for (i = 0; i < VE_N; ++i) {
        VeEnt *e = &g_ve[i];
        if (e->task && (id ? e->id == id : e->task == task)) { k = i; break; }
        if (!e->task && freeK < 0) freeK = i;
        if (e->tSeen < g_ve[oldK].tSeen) oldK = i;
    }
    if (k < 0) {
        k = freeK >= 0 ? freeK : oldK;
        memset(&g_ve[k], 0, sizeof g_ve[k]);
        g_ve[k].tSeen = g_veClock;
        g_ve[k].stamp = -100;
    }
    if (g_veClock - g_ve[k].tSeen > LV_UNSEEN_S) g_ve[k].vis = 0.0f, g_ve[k].inside = 0;  // unseen too long: from unseen again
    g_ve[k].task = task, g_ve[k].id = id, g_ve[k].type = type;
    return &g_ve[k];
}
// the entry drawn lately for a task (NULL: none / not veiled)
static const VeEnt *VeFind(const void *task)
{
    int i;
    if (!task) return NULL;
    for (i = 0; i < VE_N; ++i)
        if (g_ve[i].task == task && g_fxFrame - g_ve[i].stamp <= 3) return &g_ve[i];  // drawn in the last frames (a re-used task slot is not)
    return NULL;
}
static int VePlayOrPause(void)  // phase 0xFD5C20 is play (0) or the pause (2): the veil's levels apply (a cut-scene: no veil)
{
    __try {
        const int phase = *(volatile int *)0xFD5C20;
        return phase == 0 || phase == 2;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        VeFailNow("the phase read", GetExceptionCode());
        return 0;
    }
}
static float VeKFor(const void *task)  // this frame's drawn level of a veiled ghost (1 = not veiled / veil off / not play)
{
    const VeEnt *e;
    if (!VeOn() || !VePlayOrPause()) return 1.0f;
    e = VeFind(task);
    return e ? e->drawn : 1.0f;
}

static int VlDraw(const void *taskV, void *modelV)
{
    const BYTE *task = (const BYTE *)taskV;
    BYTE *model = (BYTE *)modelV;
    VeEnt *e = NULL;
    int pd = FI_PD_PLAIN, mode, r;
    float own = 0.0f, t, d = 1.0e9f;
    if (ObHides(task)) return 0;  // v3.83 OV: Obscure Victims: no draw, no collector (no glow / aura entry, lens bulge, After Shock or preview copy)
    if (!VeOn() || !task || !model) return -1;
    __try {
        int kind = 0, type, phase;
        DWORD fn;
        const BYTE *w, *rec;
        float p[3], q[3];
        unsigned id;
        phase = *(volatile int *)0xFD5C20;
        if (phase != 0 && phase != 2) return -1;  // a cut-scene: the game's draw
        VeTick();  // (every drawn frame while the lens is On: the clock, the room visit)
        fn = *(const DWORD *)(task + 0x404);
        type = *(const short *)(task + 0x414);
        if (!LvVeiledType(type)) return -1;
        if (fn != 0x486030 && (ThermClassify(task, 0, &kind, NULL) != 2 || kind != GVK_ACTOR)) return -1;
        w = *(const BYTE *const *)(task + 0x408);
        if ((ULONG_PTR)w < 0x10000 || *(const short *)(w + 0x20) != type) return -1;
        rec = *(const BYTE *const *)(task + 0x41C);
        if ((ULONG_PTR)rec >= 0x10000) pd = FiPreDrawKind(*(const DWORD *)(rec + 0x24));
        if (pd == FI_PD_OWNFADE) own = *(const float *)(w + 0x80);
        memcpy(p, w, sizeof p);
        memcpy(q, (const void *)0x10A0F60, sizeof q);
        id = ENM_ID(task);
        e = VeGet(task, id == 0xFFFFFFFFu ? 0u : id, type);
        e->jasper = type == 0x0D && ((EnmModeWord(task) >> 8) & 0xF) == 0;
        if (_finite(p[0]) && _finite(p[2]) && _finite(q[0]) && _finite(q[2]))
            d = sqrtf((p[0] - q[0]) * (p[0] - q[0]) + (p[2] - q[2]) * (p[2] - q[2]));
        if (e->stamp != g_fxFrame) {  // once a frame (a pause keeps the last level: no step, no new flicker)
            if (phase == 0) {
                e->vis = LvStep(e->vis, LvTarget(d, &e->inside), g_veDt, d);
                e->drawn = LvFlicker(e->id ? e->id : (unsigned)(ULONG_PTR)task, g_veClock, e->vis);
            }
            e->stamp = g_fxFrame;
            if (e->drawn > 0.0f) ++g_veShown; else ++g_veHid;
            if (d < g_veMinD) g_veMinD = d;
        }
        e->tSeen = g_veClock;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        VeFailNow("the ghost read", GetExceptionCode());
        return -1;  // (nothing drawn yet: the v3.80 path runs)
    }
    if (!g_veSaid++)
        Log("lens veil: on (the Otherworld Lens is On): ghosts unseen beyond %.0f units, revealed nearer (full at %.0f), flicker up "
            "to %.0f Hz; cut-scenes as the game draws them", LV_IN, LV_FULL, LV_FLICK_HZ);
    r = ThermDrawC(task, model);  // the collectors (the lens' own ghost first of all), Spirit Vision's list, Thermal's hide
    if (!r) {
        FiSeenOnly(task);  // Thermal hid it (as ThermDrawFi)
        return 0;
    }
    mode = LvDrawMode(e->drawn, pd, own, &t);
    if (mode == LV_D_SKIP) return 0;
    g_vlFiK = e->drawn;  // Fade In first: one see-through draw with both fades (fadein.inc FiDrawC, LvCompose)
    if (FiDrawC(task, model)) {  // (a FOREIGN look: Fade In leaves it to the game, done = 0)
        g_vlFiK = 1.0f;
        InterlockedExchange(&g_thermHot, 0);
        return 0;
    }
    g_vlFiK = 1.0f;
    if (mode == LV_D_STOCK) return 1;
    __try {
        FI_SEE_THROUGH(model, t);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        VeFailNow("the see-through draw", GetExceptionCode());
        return 1;
    }
    InterlockedExchange(&g_thermHot, 0);
    return 0;
}
static int VlShadow(const void *task) { return !ObHides(task) && LvHalfShown(VeKFor(task)); }  // v3.83 OV: + ObHides
static float VlBarK(const void *task) { return ObHides(task) ? 0.0f : VeKFor(task); }  // v3.83 OV: + ObHides
static float VlAuraK(const void *gvEnt) { return gvEnt && ObHides(((const GvEnt *)gvEnt)->task) ? 0.0f : gvEnt ? VeKFor(((const GvEnt *)gvEnt)->task) : 1.0f; }  // v3.83 OV: + ObHides
static int VlFlames(void)
{
    int i;
    if (ObOn() && VePlayOrPause()) return 1;  // v3.83 OV: Obscure Victims: every Jasper is a hidden victim (his flames are his alone)
    if (!VeOn() || !VePlayOrPause()) return 0;
    for (i = 0; i < VE_N; ++i)
        if (g_ve[i].task && g_ve[i].jasper && g_fxFrame - g_ve[i].stamp <= 3 && !LvHalfShown(g_ve[i].drawn)) return 1;
    return 0;
}
static float VlGlowK(const void *gvEnt)
{
    const float k = gvEnt && ObHides(((const GvEnt *)gvEnt)->task) ? 0.0f : gvEnt ? VeKFor(((const GvEnt *)gvEnt)->task) : 1.0f;  // v3.83 OV: + ObHides
    int r, j;
    if (memcmp(g_gvGlowC, g_veGlowLast, sizeof g_veGlowLast) || !g_veGlowHave) {  // the pass set them afresh
        memcpy(g_veGlowBase, g_gvGlowC, sizeof g_veGlowBase);
        g_veGlowHave = 1;
    }
    if (k <= 0.0f) return 0.0f;
    for (r = 0; r < 5; ++r)  // additive glow: its colour rows (not the alpha rows c3 / c4 of the blood ramp, not .w) x k
        for (j = 0; j < 4; ++j)
            g_gvGlowC[r][j] = r < 3 && j < 3 ? g_veGlowBase[r][j] * k : g_veGlowBase[r][j];
    memcpy(g_veGlowLast, g_gvGlowC, sizeof g_veGlowLast);
    return k;
}
