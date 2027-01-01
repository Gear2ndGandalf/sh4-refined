// ================================================================ v3.91 MESH: a finer copy of the room's big triangles, for the Darkness
// The rules: dark_mesh_sim.h (test\dark_mesh_test.c, over every room of the game); this file: the building, the buffers, the draw
// (test\dark_host_test.c, on the game's own draw loop). Included by dark.inc, which calls DrmFrame once a picture and DrmBind for each part.
//
// Why: the Darkness lights corners, and a platform's floor has corners 1400 units apart: a carried light of 450 reaches none of them.
// When: only in pictures in which a light of the player's own is there (carried light, candle, Torch, zap), and at Pitch Black. So Low to
//   Ultra without one draw the game's own mesh, to the bit as before, and Darkness Off knows nothing of this.
// Which: the room's own two models (0xFD6C50, 0xFD6C64), lists 0 and 1. Doors and props are left alone.
// All parts of the room change together, at the start of a picture, when the last one is ready. So in any one picture everything that lies on
//   the same place (a stain part on a floor part; the walls' depth of dof.inc drawn again; the two cuts of See Through Walls) comes of the same mesh.
// How: after our shader is set (dark.inc DrkPart) our buffers take the game's place on the device, and the two numbers the game's drawer
//   0x424580 / 0x4246D0 keeps on its stack for its DrawIndexedPrimitive (vertices, indices) become ours. The game sets its own buffers again
//   for every part, so nothing has to be put back. The game's buffers and its data are only read.
// Work: under 1 ms a picture (at most 20 pictures for the largest room), then 6.5 MB of working space go back. No file is read.
#include "dark_mesh_sim.h"

#define DRM_PARTS 1024         // finer parts in a room (the most in the game: 62)
#define DRM_HASH 4096
#define DRM_BYTES (8u << 20)   // a room that wants more is left as it is (the most in the game: 3.2 MB)
#define DRM_WORK_MS 0.8
enum { DRM_NONE, DRM_REACH_1, DRM_REACH_2, DRM_REACH_3, DRM_WORK, DRM_READY };
typedef struct { const BYTE *part; DWORD gameVb; void *vb, *ib, *nb; int nv0, ni0, nv, ni; } DrmPart;
typedef struct { DmJob job; DmReach reach; FflRoom room; } DrmSpace;  // only while a room is being built
static struct {
    int state, use, stale;
    void *dev;
    const BYTE *model[2], *coll;
    DWORD room, sig, collSig[4];
    DrmSpace *w;
    float ext[4];
    int spots;                         // v4.1.0 SPOTS: how many of them were taken
    int k, li, left, at;               // the part at work: model, list, how many are left in it; how far its buffers are filled (-1: it is being cut)
    const BYTE *p;
    int n, was, is, pictures, drawn;   // parts; vertices of the room before and after; the building's pictures; parts drawn in this picture
    unsigned bytes;
    double ms, worst;
    DrmPart part[DRM_PARTS];
    short hash[DRM_HASH];              // place + 1 in part[]
} g_drm;
static const BYTE *(*g_drmSpot)(int i);  // v4.1.0 SPOTS: spots.inc: the i-th painted spot, a part in the game's own form on a wall of the room (NULL: no more)
static int g_drmOff;                   // a fault or a refusal: the game's mesh for this session
static volatile LONG g_drmQ, g_drmRoomQ;
typedef HRESULT(STDMETHODCALLTYPE *DrmMake_t)(void *, UINT, DWORD, DWORD, DWORD, void **);
typedef HRESULT(STDMETHODCALLTYPE *DrmLock_t)(void *, UINT, UINT, BYTE **, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *DrmUnk_t)(void *);
typedef HRESULT(STDMETHODCALLTYPE *DrmStream_t)(void *, UINT, void *, UINT);
typedef HRESULT(STDMETHODCALLTYPE *DrmIdx_t)(void *, void *, UINT);
enum { DRMV_VB = 23, DRMV_IB = 24, DRMV_STREAM = 83, DRMV_INDICES = 85, DRMB_RELEASE = 2, DRMB_LOCK = 11, DRMB_UNLOCK = 12 };
// where the drawers read the two numbers after our call: 0x424580 [ebp - 10] vertices, [ebp - C] indices; 0x4246D0 [ebp - 1C], [ebp - 18]
static const Site kDrmSite = { 0x424686, { 0x8B, 0x55, 0xF4, 0xA1, 0x94, 0x7D, 0x6E, 0x00, 0x8B, 0x08, 0x83, 0xC4, 0x20, 0x83, 0xC2, 0xFE, 0x52, 0x8B, 0x55, 0xF0, 0x6A, 0x00, 0x52, 0x6A, 0x00, 0x6A, 0x05 }, 27 };
static const Site kDrmSiteLit = { 0x4247CA, { 0x8B, 0x4D, 0xE8, 0xA1, 0x94, 0x7D, 0x6E, 0x00, 0x8B, 0x10, 0x83, 0xC4, 0x04, 0x83, 0xC1, 0xFE, 0x51, 0x8B, 0x4D, 0xE4, 0x6A, 0x00, 0x51, 0x6A, 0x00, 0x6A, 0x05 }, 27 };

static void DrmFree(void **o)
{
    void *const b = *o;
    *o = NULL;
    if (!b) return;
    __try {
        ((DrmUnk_t)VT(b, DRMB_RELEASE))(b);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_drmOff = 1;
    }
}
static void DrmDrop(void)  // everything back: the room is over, a device reset, Darkness Off, a fault
{
    int i;
    DrmSpace *const w = g_drm.w;
    g_drm.use = 0;
    if (g_drm.state == DRM_NONE && !w) return;
    g_drm.state = DRM_NONE, g_drm.w = NULL;
    for (i = 0; i <= g_drm.n && i < DRM_PARTS; ++i) DrmFree(&g_drm.part[i].vb), DrmFree(&g_drm.part[i].ib), DrmFree(&g_drm.part[i].nb);  // (n: the one at work)
    if (w) VirtualFree(w, 0, MEM_RELEASE);
    memset(&g_drm, 0, sizeof g_drm);
}
static void DrmSpotsNew(void) { if (g_drm.state != DRM_NONE) g_drm.stale = 1, g_drm.use = 0; }  // v4.1.0 SPOTS: other spots than before: all is made anew
static void DrmStop(const char *why)
{
    if (g_drmOff) return;
    g_drmOff = 1;
    DrmDrop();
    LogAnomaly("darkness", "the finer floors: %s: off for this session, the game's own mesh is lit", why);
}
static void DrmLeave(const char *why)  // this room stays as it is
{
    const DWORD room = g_drm.room;
    const BYTE *const m0 = g_drm.model[0], *const m1 = g_drm.model[1], *const c = g_drm.coll;
    DWORD sig[5];
    void *const dev = g_drm.dev;
    memcpy(sig, g_drm.collSig, 16), sig[4] = g_drm.sig;
    DrmDrop();
    g_drm.room = room, g_drm.model[0] = m0, g_drm.model[1] = m1, g_drm.coll = c, g_drm.dev = dev, memcpy(g_drm.collSig, sig, 16), g_drm.sig = sig[4];
    g_drm.state = DRM_READY;
    if (why && LogQuota(&g_drmRoomQ, 60)) LogV("darkness: stage %lX room %lX: no finer floors: %s", room >> 16, room & 0xFFFF, why);
}
static int DrmSame(void *dev, const BYTE *coll)  // is what we hold (or build) this room's
{
    return g_drm.dev == dev && !g_drm.stale && g_drm.model[0] == g_drkRoom.model[0] && g_drm.model[1] == g_drkRoom.model[1] && g_drm.room == g_drkRoom.room &&
           g_drm.sig == g_drkRoom.sig && g_drm.coll == coll && (!coll || !memcmp(g_drm.collSig, coll, 16));
}
static int DrmNext(void)  // the next part of the room's lists into g_drm.p; 0: that was the last
{
    for (;;) {
        if (g_drm.left > 0 && g_drm.p) {
            const int next = *(const int *)g_drm.p;
            if (--g_drm.left > 0 && next > 0) return g_drm.p += next, 1;
            g_drm.left = 0, g_drm.p = NULL;
        }
        if (++g_drm.li > 1) g_drm.li = 0, ++g_drm.k;
        if (g_drm.k > 1) return g_drmSpot && (g_drm.p = g_drmSpot(g_drm.spots)) != NULL ? g_drm.left = 1, ++g_drm.spots : 0;  // v4.1.0 SPOTS: cut as their walls are
        {
            const BYTE *const m = g_drm.model[g_drm.k];
            const int o = m ? *(const int *)(m + 8 + 4 * g_drm.li) : 0;
            if (!o || *(const int *)(m + o) <= 0 || *(const int *)(m + o) > 4096) continue;
            return g_drm.left = *(const int *)(m + o), g_drm.p = m + o + *(const int *)(m + o + 4), 1;
        }
    }
}
static int DrmMake(void *dev, int what, UINT size, void **o)  // as the game makes its own (0x417410, 0x4174F0): usage 0, managed
{
    const HRESULT hr = ((DrmMake_t)VT(dev, what))(dev, size, 0, what == DRMV_IB ? 101 /*INDEX16*/ : 0, 1 /*MANAGED*/, o);
    if (!FAILED(hr) && *o) return 1;
    *o = NULL;
    return 0;
}
static int DrmFill(DrmPart *q)  // a slice of the ready part into its buffers; 1 = that was the last, -1 = refused
{
    const DmJob *const j = &g_drm.w->job;
    BYTE *v = NULL, *s = NULL;
    if (g_drm.at < q->nv) {
        const int a = g_drm.at, m = q->nv - a < 2048 ? q->nv - a : 2048;
        if (FAILED(((DrmLock_t)VT(q->vb, DRMB_LOCK))(q->vb, 24u * (UINT)a, 24u * (UINT)m, &v, 0)) || !v) return -1;
        if (q->nb && (FAILED(((DrmLock_t)VT(q->nb, DRMB_LOCK))(q->nb, 12u * (UINT)a, 12u * (UINT)m, &s, 0)) || !s)) {
            ((DrmUnk_t)VT(q->vb, DRMB_UNLOCK))(q->vb);
            return -1;
        }
        DmOut(j, a, m, v, s);
        ((DrmUnk_t)VT(q->vb, DRMB_UNLOCK))(q->vb);
        if (q->nb) ((DrmUnk_t)VT(q->nb, DRMB_UNLOCK))(q->nb);
        g_drm.at += m;
        return 0;
    }
    {
        const int a = g_drm.at - q->nv, m = q->ni - a < 65536 ? q->ni - a : 65536;
        if (FAILED(((DrmLock_t)VT(q->ib, DRMB_LOCK))(q->ib, 2u * (UINT)a, 2u * (UINT)m, &v, 0)) || !v) return -1;
        memcpy(v, j->ix + a, 2 * (size_t)m);
        ((DrmUnk_t)VT(q->ib, DRMB_UNLOCK))(q->ib);
        g_drm.at += m;
        return a + m == q->ni;
    }
}
static double DrmMs(LONGLONG t0)
{
    static LARGE_INTEGER s_f;
    LARGE_INTEGER t;
    if (!s_f.QuadPart && (!QueryPerformanceFrequency(&s_f) || !s_f.QuadPart)) s_f.QuadPart = 1;
    QueryPerformanceCounter(&t);
    return 1000.0 * (double)(t.QuadPart - t0) / (double)s_f.QuadPart;
}
static void DrmWork(void *dev, LONGLONG t0)
{
    DmJob *const j = &g_drm.w->job;
    do {
        DrmPart *const q = &g_drm.part[g_drm.n];
        int s;
        if (g_drm.at >= 0) {
            if (!(s = DrmFill(q))) continue;
            if (s < 0) { DrmLeave("a buffer could not be filled"); return; }
            {
                unsigned h = (unsigned)(ULONG_PTR)q->part * 2654435761u >> 20;
                while (g_drm.hash[h]) h = (h + 1) & (DRM_HASH - 1);
                g_drm.hash[h] = (short)++g_drm.n;
            }
            g_drm.at = -1;
        } else {
            s = DmStep(j, 60);
            if (s < DMS_DONE) continue;
            g_drm.was += j->nv0, g_drm.is += s == DMS_DONE ? j->nv : j->nv0;
            if (s == DMS_BAD && j->why > 1 && LogQuota(&g_drmQ, 10)) Log("darkness: a part of stage %lX room %lX stays as the game has it (%d)", g_drm.room >> 16, g_drm.room & 0xFFFF, j->why);
            if (s == DMS_DONE) {
                const unsigned b = (unsigned)j->nv * (j->nrm ? 36u : 24u) + 2u * (unsigned)j->ni;
                if (g_drm.n + 1 >= DRM_PARTS || (g_drm.bytes += b) > DRM_BYTES) { DrmLeave("it would take too much memory"); return; }
                memset(q, 0, sizeof *q);
                q->part = g_drm.p, q->nv0 = j->nv0, q->ni0 = j->ni0, q->nv = j->nv, q->ni = j->ni;
                if (!DrmMake(dev, DRMV_VB, 24u * (UINT)q->nv, &q->vb) || !DrmMake(dev, DRMV_IB, 2u * (UINT)q->ni, &q->ib) || (j->nrm && !DrmMake(dev, DRMV_VB, 12u * (UINT)q->nv, &q->nb))) {
                    DrmLeave("the device gives no buffer");
                    return;
                }
                g_drm.at = 0;
                if (q->nv > 8192) return;  // (large buffers: enough for this picture)
                continue;
            }
        }
        if (!DrmNext()) {
            g_drm.state = DRM_READY;  // (the working space goes in the next picture)
            return;
        }
        DmStart(j, g_drm.p);
    } while (DrmMs(t0) < DRM_WORK_MS);
}
static void DrmBuild(void *dev, const BYTE *coll)
{
    LARGE_INTEGER t;
    double ms;
    QueryPerformanceCounter(&t);
    if (g_drm.state == DRM_NONE) {
        memset(&g_drm, 0, sizeof g_drm);
        g_drm.dev = dev, g_drm.model[0] = g_drkRoom.model[0], g_drm.model[1] = g_drkRoom.model[1], g_drm.room = g_drkRoom.room, g_drm.sig = g_drkRoom.sig, g_drm.coll = coll;
        if (!coll) { DrmLeave("no floor to walk on is known"); return; }
        memcpy(g_drm.collSig, coll, 16);
        if (!SiteOk(&kDrmSite) || !SiteOk(&kDrmSiteLit)) { DrmStop("the drawers 00424580 / 004246D0 are not the game's behind our call"); return; }
        if (!(g_drm.w = (DrmSpace *)VirtualAlloc(NULL, sizeof(DrmSpace), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE))) { DrmLeave("no working space"); return; }
        g_drm.state = DRM_REACH_1, g_drm.li = -1, g_drm.at = -1;
        return;  // (this picture has the room's statistics to pay already)
    }
    if (g_drm.state < DRM_WORK) {  // where she can be: one step a picture
        if (!DmReachStep(&g_drm.w->reach, &g_drm.w->room, coll, 0, g_drm.state - DRM_REACH_1, g_drm.ext)) { DrmLeave("its floors could not be read"); return; }
        if (++g_drm.state == DRM_WORK) {
            g_drm.w->job.reach = &g_drm.w->reach;
            if (!DrmNext()) { DrmLeave("no parts"); return; }
            DmStart(&g_drm.w->job, g_drm.p);
        }
    } else DrmWork(dev, t.QuadPart);
    ms = DrmMs(t.QuadPart), g_drm.ms += ms, ++g_drm.pictures;
    if (ms > g_drm.worst) g_drm.worst = ms;
    if (g_drm.state == DRM_READY && g_drm.pictures > 1 && LogQuota(&g_drmRoomQ, 60))
        LogV("darkness: stage %lX room %lX: finer floors for %d part(s): %d vertices instead of %d, %.2f MB; made in %d pictures, %.1f ms in all, at most %.2f ms in one",
             g_drm.room >> 16, g_drm.room & 0xFFFF, g_drm.n, g_drm.is, g_drm.was, (double)g_drm.bytes / 1048576.0, g_drm.pictures, g_drm.ms, g_drm.worst);
}
// once a picture, before its first part (DrkFrame; the room, the lamps and the carried light are known)
static void DrmFrame(void *dev)
{
    g_drm.use = g_drm.drawn = 0;
    if (g_drmOff) return;
    __try {
        const BYTE *const coll = *(const BYTE *const volatile *)0x12F6D70;  // the room's collision file (set by 0x561A20)
        if (!DrkRoomStands()) return;  // v3.91.1: the next room is being read
        if (g_drm.state != DRM_NONE && !DrmSame(dev, coll)) DrmDrop();
        if (g_drm.state != DRM_READY) DrmBuild(dev, coll);
        else if (g_drm.w) VirtualFree(g_drm.w, 0, MEM_RELEASE), g_drm.w = NULL;
        g_drm.use = g_drm.state == DRM_READY && g_drm.n && (g_drkNow.pitch > 0.0f || g_drkF.own || g_drkF.candles || DsCarryOk(&g_drkCarry));
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        static int s_n;                // v3.91.1: one bad read costs a picture its finer floors, not the session: made anew in the next one
        DrmDrop();
        if (++s_n >= 10) DrmStop("the tenth fault while they were made");
    }
}
// our shader is set for this part: our buffers too, if it has a finer copy. frame: ebp of the game's drawer; lit: it is 0x4246D0
static void DrmBind(void *dev, const BYTE *part, int lit, BYTE *frame)
{
    int i = 0, touched = 0;
    if (!g_drm.use) return;
    __try {
        const BYTE *const r = part + *(const int *)(part + 8);
        int *const nv = (int *)(frame - (lit ? 0x1C : 0x10)), *const ni = (int *)(frame - (lit ? 0x18 : 0x0C));
        unsigned h = (unsigned)(ULONG_PTR)part * 2654435761u >> 20;
        DrmPart *q;
        for (; (i = g_drm.hash[h]) != 0 && g_drm.part[i - 1].part != part; h = (h + 1) & (DRM_HASH - 1)) {}
        if (!i) return;
        q = &g_drm.part[i - 1];
        if (!q->gameVb) q->gameVb = *(const DWORD *)(r + 0x44);
        if (*nv != q->nv0 || *ni != q->ni0 || q->gameVb != *(const DWORD *)(r + 0x44) || (lit && !q->nb)) {  // the room was read again: made anew
            g_drm.stale = 1;
            return;
        }
        touched = 1;
        if (!FAILED(((DrmStream_t)VT(dev, DRMV_STREAM))(dev, 0, q->vb, 24)) && (!lit || !FAILED(((DrmStream_t)VT(dev, DRMV_STREAM))(dev, 1, q->nb, 12))) &&
            !FAILED(((DrmIdx_t)VT(dev, DRMV_INDICES))(dev, q->ib, 0))) {
            *nv = q->nv, *ni = q->ni, ++g_drm.drawn;
            return;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    if (touched) {  // refused half way: the game's own buffers again, for this part and from now on
        const BYTE *const r = part + *(const int *)(part + 8);
        ((DrmStream_t)VT(dev, DRMV_STREAM))(dev, 0, *(void *const *)(r + 0x44), 24);
        if (lit) ((DrmStream_t)VT(dev, DRMV_STREAM))(dev, 1, *(void *const *)(r + 0x64), 12);
        ((DrmIdx_t)VT(dev, DRMV_INDICES))(dev, *(void *const *)(r + 0x1C), 0);
    }
    DrmStop(touched ? "the device refused a buffer" : "a fault while a part was drawn");
}
