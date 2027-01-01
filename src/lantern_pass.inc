// ================================================================ v3.92 L6: the lantern's own light pass ([ScreenEffects] LanternPass, 0; v3.112.0: Effects > Environment > Lantern Shadows)
// Off: nothing here runs, no byte of the game is ours for it, the lantern is added corner by corner in the rooms' shader as in v3.91.
// On, in play, while the lantern burns: the rooms' shader leaves it out (dark.inc g_drkCarryOut) and its light is added afterwards, pixel by
// pixel, only where no shadow of the lantern lies. The rules: lantern_pass_sim.h (test\lantern_pass_test.c); this file over a device:
// test\lantern_pass_host_test.c. staging\v3912in\NOTES_L6.md has the numbers.
//   in the room's draw   each part that the light reaches is written down (its buffers, picture, states, matrix)      LpaPartSeen
//   in the figures' draw each figure in reach is written down (its bones); the game's own shadow goes by its own light LpaFigure
//   0x4EF760 `call 560070` (play's composite, after the last figure): the composite, then the pass                      LpaAfter
//       stencil emptied; the figures' volumes from the flame, by the game's own builder 0x424E80; the room's volume; the parts once more, added;
//       stencil emptied; every state as it was.
//   0x422D5B `jmp 424830` (the room's third part list, drawn one step later: RoomDrawThirdList 0x4F09E0)                LpaThirdList
//       v4.0.0 THIRD: 40 room meshes have such a list (Room 302 at the start: the left wall of the hallway, 31 m2 of wall in all). It is drawn when the pass
//       is over, with the lantern left out of its shader: these parts are written down and lit by themselves, right behind their draw.
// What throws the room's shadow: the triangles of its solid list, copied once a room and made ready by a thread of their own (LpaWorker). Until that is
// done, in cutscenes, and whenever something is refused, the lantern is lit the old way.
// Doors and props are lit but throw no shadow. What See Through Walls has faded (walls.inc) is not lit; it still stands in the light's way.
#include "lantern_pass_sim.h"

typedef HRESULT(STDMETHODCALLTYPE *LpaClear_t)(void *, DWORD, const void *, DWORD, DWORD, float, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *LpaDip_t)(void *, DWORD, UINT, UINT, UINT, UINT);
typedef HRESULT(STDMETHODCALLTYPE *LpaDipUp_t)(void *, DWORD, UINT, UINT, UINT, const void *, DWORD, const void *, UINT);
typedef HRESULT(STDMETHODCALLTYPE *LpaDesc_t)(void *, UINT, FxSurfDesc8 *);
typedef HRESULT(STDMETHODCALLTYPE *LpaTexLock_t)(void *, UINT, void *, const RECT *, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *LpaTexUnlock_t)(void *, UINT);
typedef HRESULT(STDMETHODCALLTYPE *LpaMakeBuf_t)(void *, UINT, DWORD, DWORD, DWORD, void **);
typedef HRESULT(STDMETHODCALLTYPE *LpaBufLock_t)(void *, UINT, UINT, BYTE **, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *LpaBufUnlock_t)(void *);
enum { LPAV_MAKEVB = 23, LPAV_MAKEIB = 24, LPAV_BUFLOCK = 11, LPAV_BUFUNLOCK = 12 };
enum { LPAV_CLEAR = 36, LPAV_DIP = 71, LPAV_DIPUP = 73, LPAV_DELETEPS = 90 };
#define LPA_PARTS 384
#define LPA_FIGS 24
#define LPA_BONES 95
#define LPA_TEX 256
#define LPA_NEARER 2e-6f                  // the added light stands so much nearer in the depth buffer (0.04 units at 1000): two shaders may round a place differently
#define LPA_BADMAX 3
static const Site kLpaSite = { 0x4EF760, { 0xE8, 0x0B, 0x09, 0x07, 0x00, 0xC7, 0x05, 0x74, 0x5C, 0xFD, 0x00, 0x01, 0x00, 0x00, 0x00 }, 15 };
static const Site kLpaUse[] = {
    { 0x560070, { 0xE9, 0xEB, 0xF5, 0xFF, 0xFF }, 5 },                                                                        // the composite
    { 0x4232B0, { 0x83, 0xEC, 0x08, 0x53, 0x55, 0x8B, 0x6C, 0x24, 0x14, 0x66, 0x8B, 0x45, 0x0C, 0x56, 0x57, 0x33, 0xFF, 0x66, 0x3B, 0xC7 }, 20 } };  // a part's picture
static const Site kLpaThird = { 0x422D5B, { 0xE9, 0xD0, 0x1A, 0x00, 0x00, 0x5E, 0xC3 }, 7 };  // v4.0.0 THIRD: the third list's draw (a tail jump, its one argument on the stack)
static const Site kLpaVol = { 0x424E86, { 0x56, 0x8B, 0x30, 0x81, 0x3E, 0x00, 0x70, 0xC0, 0x0F, 0x75, 0x26, 0x8B, 0x0D, 0x50, 0xA8, 0xF2, 0x00 }, 17 };  // the volume's builder (behind its head)

static const DWORD kLpaPartRs[] = { 22 /*CULLMODE*/, 27 /*ALPHABLENDENABLE*/, 19 /*SRCBLEND*/, 15 /*ALPHATESTENABLE*/, 24 /*ALPHAREF*/, 25 /*ALPHAFUNC*/, 28 /*FOGENABLE*/ };
static const DWORD kLpaPartTss[] = { 1 /*COLOROP*/, 13 /*ADDRESSU*/, 14 /*ADDRESSV*/, 16 /*MAGFILTER*/, 17 /*MINFILTER*/, 18 /*MIPFILTER*/ };
enum { LPA_NRS = sizeof kLpaPartRs / sizeof kLpaPartRs[0], LPA_NTSS = sizeof kLpaPartTss / sizeof kLpaPartTss[0] };
typedef struct {
    const BYTE *part;
    void *tex, *vb, *ib;                  // ours until the pass (or the next picture) gives them back
    UINT stride, base;
    int nv, ni, faded;                    // faded: 1 some groups of a room's part are on their way, 2 a thing is
    DWORD rs[LPA_NRS], tss[LPA_NTSS];
    float c[11][4], w[3][4];              // the game's c0 .. c10; its place in the world
} LpaPart;
typedef struct {
    BYTE *shadow;                         // the model's shadow record: +0 mesh, +4 matrices, +8 one matrix only
    __declspec(align(16)) float bone[LPA_BONES][16];
} LpaFig;
typedef struct {                          // a room's triangles on their way to LpWorld. Whoever sees the other's mark last frees it
    volatile LONG state, stop;            // state: 0 the thread is at it, 1 done, 2 nobody wants it any more
    int n, max, ok, holes, ntex, unknown;
    float *tri;                           // 15 floats: three places, three u v
    short *tex;
    BYTE (*grid)[LP_GRID * LP_GRID / 8];
    LpWorld w;
    LpWork k;
    double ms;
} LpaJob;
static int g_lpaThirdIn, g_lpaThirdBad;   // v4.0.0 THIRD: 0x422D5B is ours; refusals and faults there so far
static int g_lpaOn, g_lpaIn, g_lpaOff, g_lpaBad;   // the key; our call stands; off for this session; faults and refusals so far
static volatile LONG g_lpaQ, g_lpaRoomQ;
static struct {
    LpaJob *job;
    const BYTE *model[2];
    DWORD room, sig;
    int got, wait, said;                  // which models are copied (bits); pictures since the first; its line is logged
    LONG frame, passed, due;              // the picture the list below is of; the last one in which our call at 0x4EF760 ran; v3.102.0 FLICK: one that waits for it (-1: none)
    int miss, skip;                       // v3.102.0 FLICK: it waited in vain; pictures to go the old way after a refusal
    int n, figs, camera, left;            // left: parts that could not be written down
    float cam[4][4];
    Viewport8 vp;
    int third, figsWere;                  // v4.0.0 THIRD: the third list is being drawn, its parts are written down; the pass's figures
    LONG lit;                             // ... the last picture that the pass has lit
} g_lpa = { NULL, { NULL, NULL }, 0, 0, 0, 0, 0, -1, -9, -1 };
static LpaPart g_lpaPart[LPA_PARTS];
static __declspec(align(16)) LpaFig g_lpaFig[LPA_FIGS];
static struct { void *dev, *map; DWORD vs, vsVol, ps; float *v; unsigned short *ix; void *vb, *ib; int noBuf; void *left; DWORD psLift; int noLift; } g_lpaRes;  // vb, ib: v3.93.1 PASS: the volume's, dynamic; noBuf: this device gives none; v3.102.0 NITE: left, psLift, noLift: the same for the lift
static float g_lpaLift = LP_LIFT_DEF;     // v3.102.0 NITE: hidden [ScreenEffects] LanternLift
static struct { int pictures, parts, draws, tris, sides, facets, figs, pieces; double ms, msMax; } g_lpaSt;  // this room's

static const DWORD kLpaPs[] = { PS_VER, PS_TEX(0), PS_TEX(1), PS_TEX(2),
    I_SUB, D_R(0) | D_SAT, S_C(1), S_T(1),          // 1 - (x^2 + z^2) / r^2; alpha 1
    I_SUB, D_R(0) | D_SAT, S_R(0), S_T(2),          // - y^2 / r^2
    I_MUL, D_R(0), S_R(0), S_R(0),
    I_MUL, D_R(0), S_R(0), S_C(0),                  // the lantern's colour
    I_MUL, D_R(1), S_T(0), 0x90E40000u,             // the part's picture x v0 (white, the corner's own alpha)
    I_MUL, D_R(0), S_R(0), S_R(1), PS_END };
// v3.102.0 NITE: the same with the picture's dark values lifted (lantern_pass_sim.h LpLift). The lantern's colour comes in v0; stage 1 holds LpMapLeft. Eight
// instructions, all there are; no 1-x: GOG's translator does not know it (post_sim.h PsLint)
static const DWORD kLpaPsLift[] = { PS_VER, PS_TEX(0), PS_TEX(1), PS_TEX(2),
    I_SUB, D_R(0) | D_SAT, S_T(1), S_T(2),          // 1 - d^2 / r^2; alpha 1
    I_MUL, D_R(0), S_R(0), S_R(0),
    I_MUL, D_R(0), S_R(0), S_T(0),                  // x the part's picture
    I_MUL, D_R(0), S_R(0), 0x90E40000u,             // x the lantern's colour, the corner's own alpha
    I_SUB, D_R(1) | D_SAT, S_C(1), S_T(0),          // how far the picture lies below the knee; alpha 0
    I_MUL, D_R(1) | D_X4, S_R(1), S_R(1),
    I_MUL, D_R(1) | D_X4, S_R(1), S_C(0),
    I_MAD, D_R(0), S_R(0), S_R(1), S_R(0), PS_END };
#define LPA_CC(n, s) DS_T_SRC(2, n, s)
#define LPA_POS(c, o) DS_DP4, DS_RD(0, DS_MX), DS_V(0, DS_XYZW), LPA_CC(c, DS_XYZW), DS_DP4, DS_RD(0, DS_MY), DS_V(0, DS_XYZW), LPA_CC((c) + 1, DS_XYZW), \
    DS_DP4, DS_RD(0, DS_MZ), DS_V(0, DS_XYZW), LPA_CC((c) + 2, DS_XYZW), DS_DP4, DS_RD(0, DS_MW), DS_V(0, DS_XYZW), LPA_CC((c) + 3, DS_XYZW)
#define LPA_C 72                          // ours from here: three rows of the light's place, one of white; for the volumes the camera's four rows
// one axis: the place in the picture (r0, the game's camera c7 .. c10) and seen from the light (r1, our rows)
#define LPA_AXIS(m, k) DS_DP4, DS_RD(0, m), DS_V(0, DS_XYZW), LPA_CC(7 + (k), DS_XYZW), DS_DP4, DS_RD(1, m), DS_V(0, DS_XYZW), LPA_CC(LPA_C + (k), DS_XYZW)
static const DWORD kLpaVs[] = { 0xFFFE0101u, LPA_AXIS(DS_MX, 0), LPA_AXIS(DS_MY, 1), LPA_AXIS(DS_MZ, 2),
    DS_DP4, DS_RD(0, DS_MW), DS_V(0, DS_XYZW), LPA_CC(10, DS_XYZW), DS_MOV, DS_RD(1, DS_MW), LPA_CC(LPA_C + 3, DS_W),
    // the fog the game's constants ask for: c4.y / w + c4.x, between c0.w and c1.w
    6 /*RCP*/, DS_RD(2, DS_MX), DS_R(0, DS_W), 5 /*MUL*/, DS_RD(2, DS_MX), DS_R(2, DS_X), LPA_CC(4, DS_Y), 2 /*ADD*/, DS_RD(2, DS_MX), DS_R(2, DS_X), LPA_CC(4, DS_X),
    DS_MAX, DS_RD(2, DS_MX), DS_R(2, DS_X), LPA_CC(0, DS_W), DS_MIN, DS_T_DST(4, 1, DS_MX), DS_R(2, DS_X), LPA_CC(1, DS_W),
    DS_MOV, DS_T_DST(6, 0, DS_MALL), DS_V(2, DS_XYZW), DS_MOV, DS_T_DST(6, 1, DS_MALL), DS_R(1, 0xF8 /*xzww*/), DS_MOV, DS_T_DST(6, 2, DS_MALL), DS_R(1, 0xFD /*ywww*/),
    DS_MOV, DS_OD0(DS_MXYZ), LPA_CC(LPA_C + 3, DS_XYZW) /* v3.102.0 NITE: a colour (was .x) */, DS_MOV, DS_OD0(DS_MW), DS_V(1, DS_W), DS_MOV, DS_T_DST(4, 0, DS_MALL), DS_R(0, DS_XYZW), 0x0000FFFFu };
static const DWORD kLpaVsVol[] = { 0xFFFE0101u, LPA_POS(LPA_C, 0), DS_MOV, DS_OD0(DS_MALL), LPA_CC(LPA_C + 4, DS_XYZW), DS_MOV, DS_T_DST(4, 0, DS_MALL), DS_R(0, DS_XYZW), 0x0000FFFFu };
static const DWORD kLpaDecl[] = { 0x20000000, 0x40020000, 0x40040001, 0x40010002, 0xFFFFFFFF }, kLpaDeclVol[] = { 0x20000000, 0x40020000, 0xFFFFFFFF };

// ---------------------------------------------------------------- the room's triangles
static void LpaJobFree(LpaJob *j)
{
    LpFree(&j->w), LpWorkFree(&j->k), free(j->tri), free(j->tex), free(j->grid), free(j);
}
static DWORD WINAPI LpaWorker(void *arg)
{
    LpaJob *const j = (LpaJob *)arg;
    LARGE_INTEGER a, z, f;
    int i, n = 0;
    QueryPerformanceCounter(&a);
    for (i = 0; i < j->n && !j->stop; ++i) {
        const float *const t = j->tri + 15 * i;
        if (j->tex[i] >= 0 && LpHoles(j->grid[j->tex[i]], t + 9) >= LP_HOLES) { ++j->holes; continue; }
        memmove(j->tri + 9 * n++, t, 36);  // (never past the place it is read from)
    }
    j->ok = !j->stop && n && LpBuild(&j->w, j->tri, n, &j->stop) && LpWorkMake(&j->k, &j->w);
    free(j->tri), j->tri = NULL;
    QueryPerformanceCounter(&z), QueryPerformanceFrequency(&f);
    j->ms = f.QuadPart ? 1000.0 * (double)(z.QuadPart - a.QuadPart) / (double)f.QuadPart : 0.0;
    if (InterlockedCompareExchange(&j->state, 1, 0) == 2) LpaJobFree(j);
    return 0;
}
static void LpaRoomDrop(void)
{
    LpaJob *const j = g_lpa.job;
    g_lpa.job = NULL;
    if (j && g_lpa.wait >= 0) LpaJobFree(j);  // (no thread was started yet)
    else if (j) {
        InterlockedExchange(&j->stop, 1);
        if (InterlockedCompareExchange(&j->state, 2, 0) != 0) LpaJobFree(j);  // (else the thread does it)
    }
    g_lpa.got = g_lpa.said = 0, g_lpa.wait = 0, g_lpa.model[0] = g_lpa.model[1] = NULL;
}
static int LpaHolesOf(LpaJob *j, void *tex)  // the texture's holes on a grid: its number, -1: it has none (or it cannot be read: it counts as solid)
{
    static struct { int pitch; const BYTE *bits; } lr;
    FxSurfDesc8 d;
    BYTE *g;
    int x, y, any = 0;
    memset(&d, 0, sizeof d);
    if (FAILED(((LpaDesc_t)VT(tex, 14))(tex, 0, &d)) || d.w < 4 || d.h < 4 || j->ntex >= LPA_TEX) return ++j->unknown, -1;
    if (FAILED(((LpaTexLock_t)VT(tex, 16))(tex, 0, &lr, NULL, 0x10 /*READONLY*/))) return ++j->unknown, -1;
    g = j->grid[j->ntex], memset(g, 0, sizeof j->grid[0]);
    for (y = 0; y < LP_GRID && any >= 0; ++y)
        for (x = 0; x < LP_GRID; ++x) {
            const int a = LpAlpha(d.fmt, lr.bits, lr.pitch, (int)((2 * x + 1) * d.w / (2 * LP_GRID)), (int)((2 * y + 1) * d.h / (2 * LP_GRID))), i = y * LP_GRID + x;
            if (a < 0) { any = -1; break; }
            if (!a) g[i >> 3] |= (BYTE)(1 << (i & 7)), any = 1;
        }
    ((LpaTexUnlock_t)VT(tex, 17))(tex, 0);
    if (any < 0) ++j->unknown;
    return any > 0 ? j->ntex++ : -1;
}
static int LpaCollect(void *dev, int k, const BYTE *cur)  // model k's solid list into the job; cur: the part the game is drawing (its picture is bound again). 0 = no memory
{
    static struct { void *tex; int id; } s_t[LPA_TEX];
    const BYTE *const m = g_drkRoom.model[k];
    const int o = DsI(m + 8);
    const BYTE *p = o ? m + o + DsI(m + o + 4) : NULL;
    const float *const mt = (const float *)(m + DsI(m + 0x14));
    LpaJob *j = g_lpa.job;
    int i, q, c, nt = 0;
    if (!j) {
        if (!(j = (LpaJob *)calloc(1, sizeof *j))) return 0;
        g_lpa.job = j;
        if (!(j->grid = (BYTE(*)[LP_GRID * LP_GRID / 8])malloc(LPA_TEX * sizeof j->grid[0]))) return 0;
    }
    for (i = o ? DsI(m + o) : 0; i > 0 && i < 4096; --i, p += DsI(p)) {
        DsMesh e;
        if (!*(const short *)(p + 0x18) && DsMeshOf(p, &e)) {
            void *tex = NULL;
            int id = -1;
            if (j->n + e.ni > j->max) {
                const int want = (j->n + e.ni) * 3 / 2 + 4096;
                float *const a = (float *)realloc(j->tri, 60 * (size_t)want);
                short *b;
                if (!a) return 0;
                j->tri = a;
                if (!(b = (short *)realloc(j->tex, 2 * (size_t)want))) return 0;
                j->tex = b, j->max = want;
            }
            ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, NULL);
            ((unsigned __int64(__cdecl *)(const BYTE *))0x4232B0)(p);
            if (SUCCEEDED(((SpGetTex_t)VT(dev, SPV_GETTEX))(dev, 0, &tex)) && tex) {
                for (q = 0; q < nt && s_t[q].tex != tex; ++q) {}
                if (q < nt) id = s_t[q].id;
                else if (id = LpaHolesOf(j, tex), nt < LPA_TEX) s_t[nt].tex = tex, s_t[nt++].id = id;
                ((Release_t)VT(tex, VT_RELEASE))(tex);
            }
            for (q = 0; q + 2 < e.ni; ++q) {
                float *const t = j->tri + 15 * j->n;
                const int a = e.idx[q], b = e.idx[q + 1], d = e.idx[q + 2], v[3] = { a, b, d };
                if (a == b || b == d || a == d || a >= e.nv || b >= e.nv || d >= e.nv) continue;
                for (c = 0; c < 3; ++c) {
                    const BYTE *const x = e.vtx + 24 * v[c];
                    float s[5];
                    int r;
                    memcpy(s, x, 12), memcpy(s + 3, x + 16, 8);
                    for (r = 0; r < 3; ++r) t[3 * c + r] = s[0] * mt[r] + s[1] * mt[4 + r] + s[2] * mt[8 + r] + mt[12 + r];
                    memcpy(t + 9 + 2 * c, s + 3, 8);
                }
                j->tex[j->n++] = (short)id;
            }
        }
        if (!DsI(p)) break;
    }
    ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, NULL);
    ((unsigned __int64(__cdecl *)(const BYTE *))0x4232B0)(cur);
    return 1;
}
static int LpaSameRoom(void) { return g_lpa.model[0] == g_drkRoom.model[0] && g_lpa.model[1] == g_drkRoom.model[1] && g_lpa.room == g_drkRoom.room && g_lpa.sig == g_drkRoom.sig; }
static void LpaRoomStart(void)  // once a picture: the copy is whole: the thread goes to work (wait < 0 from then on)
{
    HANDLE h;
    if (!g_lpa.job || g_lpa.wait < 0) return;
    if ((g_lpa.model[0] && !(g_lpa.got & 1)) || (g_lpa.model[1] && !(g_lpa.got & 2))) if (++g_lpa.wait < 30) return;  // (the second model may not be drawn at all)
    g_lpa.wait = -1;
    h = CreateThread(NULL, 0, LpaWorker, g_lpa.job, 0, NULL);
    if (h) SetThreadPriority(h, THREAD_PRIORITY_BELOW_NORMAL), CloseHandle(h);
    else LpaWorker(g_lpa.job);
}

// ---------------------------------------------------------------- in and out, the device's things
static void LpaListDrop(void)
{
    int i;
    for (i = 0; i < g_lpa.n; ++i) {
        LpaPart *const q = &g_lpaPart[i];
        if (q->tex) ((Release_t)VT(q->tex, VT_RELEASE))(q->tex);
        if (q->vb) ((Release_t)VT(q->vb, VT_RELEASE))(q->vb);
        if (q->ib) ((Release_t)VT(q->ib, VT_RELEASE))(q->ib);
        q->tex = q->vb = q->ib = NULL;
    }
    g_lpa.n = g_lpa.figs = g_lpa.camera = g_lpa.left = 0;
}
static void LpaBufDrop(void)  // v3.93.1 PASS: they are DEFAULT: a Reset fails while one of them lives (guarded: forgotten if their device is gone already)
{
    void *const b[2] = { g_lpaRes.vb, g_lpaRes.ib };
    int i;
    g_lpaRes.vb = g_lpaRes.ib = NULL;
    __try {
        for (i = 0; i < 2; ++i) if (b[i]) ((Release_t)VT(b[i], VT_RELEASE))(b[i]);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (LogQuota(&g_lpaQ, 20)) Log("lantern: light pass: a buffer of an older Direct3D device was gone already: forgotten");
    }
}
static void LsDrop(void *dev);
static void LpaLiftDrop(void *dev)  // v3.102.0 NITE; dev NULL: their device is gone
{
    void *const left = g_lpaRes.left;
    const DWORD ps = g_lpaRes.psLift;
    g_lpaRes.left = NULL, g_lpaRes.psLift = 0, g_lpaRes.noLift = 0;
    if (dev && left) ((Release_t)VT(left, VT_RELEASE))(left);
    if (dev && ps) ((SpSetDW_t)VT(dev, LPAV_DELETEPS))(dev, ps);
}
static void LpaDevDrop(void *dev)  // before a Reset, and when the pass goes out: nothing of ours stays with the device
{
    const DWORD vs[2] = { g_lpaRes.vs, g_lpaRes.vsVol }, ps = g_lpaRes.ps;
    void *const map = g_lpaRes.map;
    const int same = dev && g_lpaRes.dev == dev;
    LpaListDrop();
    LpaBufDrop(), g_lpaRes.noBuf = 0;
    g_lpaRes.dev = g_lpaRes.map = NULL, g_lpaRes.vs = g_lpaRes.vsVol = g_lpaRes.ps = 0;
    LsDrop(same ? dev : NULL);  // v3.95.1 SOFT
    LpaLiftDrop(same ? dev : NULL);  // v3.102.0 NITE
    if (!same) return;  // (a new device: the old one took them along)
    if (map) ((Release_t)VT(map, VT_RELEASE))(map);
    if (vs[0]) ((SpSetDW_t)VT(dev, DRKV_DELETEVS))(dev, vs[0]);
    if (vs[1]) ((SpSetDW_t)VT(dev, DRKV_DELETEVS))(dev, vs[1]);
    if (ps) ((SpSetDW_t)VT(dev, LPAV_DELETEPS))(dev, ps);
}
// v3.93.1 PASS: what was refused, for the log: the call, the device's answer, the numbers that matter. The first refusal of a picture is kept
static struct { const char *call; HRESULT hr; char about[112]; } g_lpaNo;
static volatile LONG g_lpaMenuQ;
static int LpaNo(HRESULT hr, const char *call, const char *f, ...)  // always 0
{
    va_list a;
    if (g_lpaNo.call) return 0;
    va_start(a, f), _vsnprintf_s(g_lpaNo.about, sizeof g_lpaNo.about, _TRUNCATE, f, a), va_end(a);
    g_lpaNo.hr = hr, g_lpaNo.call = call;
    return 0;
}
static void LpaDie(const char *what)
{
    if (g_lpaOff) return;
    g_lpaOff = 1, g_drkCarryOut = 0;
    LogAnomaly("lantern", "%s: no light pass for this session, the lantern lights corner by corner as before", what);
}
static void LpaFail(const char *what)  // refused, but nothing broken: the old way for a second; the third time for good
{
    const int refused = g_lpaNo.call != NULL;
    char s[256];
    g_drkCarryOut = 0, g_lpa.skip = 30;
    if (refused) _snprintf_s(s, sizeof s, _TRUNCATE, "%s: %s: %08lX (%s)", what, g_lpaNo.call, g_lpaNo.hr, g_lpaNo.about), what = s, g_lpaNo.call = NULL;  // v3.93.1 PASS
    if (DEV && DrkLost(DEV)) return;  // (it comes back)
    if (refused && MfLive()) {  // v3.93.1 PASS: the floating menu draws its living picture: no reason to give play up
        if (LogQuota(&g_lpaMenuQ, 10)) Log("lantern: light pass: %s, in the menu's living picture: not counted, lit the old way for a second", what);
        return;
    }
    if (++g_lpaBad >= LPA_BADMAX) LpaDie(what);
    else if (LogQuota(&g_lpaQ, 20)) Log("lantern: light pass: %s (%d of %d): lit the old way for a second", what, g_lpaBad, LPA_BADMAX);
}
// v3.102.0 NITE: how much the lantern lifts the pictures' dark values in this picture. Spirit Vision, Memo Sketch and Otherworld Rust draw lines from the
// picture's own steps of light: they get the picture they had. (Thermal, Infrared, Night Vision and Night Mono: no darkness there and so no lantern.)
static float LpaLiftNow(void)
{
    const LONG f = g_fx[FX_FILTER];
    return g_lpaRes.psLift && g_lpaRes.left && f != FXF_GHOST && f != FXF_SKETCH && f != FXF_RUST
               ? LpLiftIn(g_lpaLift, *(volatile int *)0xFD5A90, *(volatile int *)0xFD5A90 == 1 ? ((int(__cdecl *)(void))0x4F6EB0)() : 0)  // RoomGetVariant: reads only
               : 0.0f;
}
static void LpaLiftMake(void *dev)  // refused: the light as it was, one line in the log
{
    struct { int pitch; BYTE *bits; } lr;
    HRESULT hr;
    int x, y;
    if (!(g_lpaLift > 0.0f) || g_lpaRes.psLift || g_lpaRes.noLift) return;
    if (FAILED(hr = ((SpCreateTex_t)VT(dev, SPV_CREATETEX))(dev, LP_MAP, LP_MAP, 1, 0, 21, 1 /*MANAGED*/, &g_lpaRes.left)) || !g_lpaRes.left) { g_lpaRes.left = NULL; goto no; }
    if (FAILED(hr = ((SpLock_t)VT(g_lpaRes.left, 16))(g_lpaRes.left, 0, &lr, NULL, 0))) goto no;
    for (y = 0; y < LP_MAP; ++y)
        for (x = 0; x < LP_MAP; ++x) ((DWORD *)(lr.bits + y * lr.pitch))[x] = LpMapLeft(x, y);
    ((SpUnlock_t)VT(g_lpaRes.left, 17))(g_lpaRes.left, 0);
    if (FAILED(hr = ((FxCreatePs_t)VT(dev, FXV_CREATEPS))(dev, kLpaPsLift, &g_lpaRes.psLift))) { g_lpaRes.psLift = 0; goto no; }
    return;
no:
    LpaLiftDrop(dev);
    if (DrkLost(dev)) return;  // (it comes back)
    g_lpaRes.noLift = 1;
    if (LogQuota(&g_lpaQ, 20)) Log("lantern: light pass: the shader for dark pictures was refused (%08lX): painted shadows stay as dark as before", hr);
}
static int LpaMake(void *dev)
{
    struct { int pitch; BYTE *bits; } lr;
    FxSurfDesc8 z;
    void *ds = NULL;
    HRESULT hr;
    int x, y;
    if (g_lpaRes.dev == dev && g_lpaRes.map) return LpaLiftMake(dev), 1;
    LpaDevDrop(NULL);
    if (!g_lpaRes.v && !(g_lpaRes.v = (float *)malloc(12 * LP_VB))) return LpaDie("no memory for the volumes"), 0;
    if (!g_lpaRes.ix && !(g_lpaRes.ix = (unsigned short *)malloc(2 * LP_IB))) return LpaDie("no memory for the volumes"), 0;
    memset(&z, 0, sizeof z);
    if (FAILED(hr = ((GetSurf_t)VT(dev, DOFVT_GETDS))(dev, &ds)) || !ds) return LpaNo(hr, "GetDepthStencilSurface", "surface %p", ds), LpaFail("the depth buffer could not be asked"), 0;
    if (FAILED(((FxGetDesc_t)VT(ds, 8))(ds, &z))) z.fmt = 0;
    ((Release_t)VT(ds, VT_RELEASE))(ds);
    if (DofStencil8(z.fmt) != 1) return LpaDie("the depth buffer has no 8 stencil bits"), 0;
    g_lpaRes.dev = dev;
    if (FAILED(hr = ((SpCreateTex_t)VT(dev, SPV_CREATETEX))(dev, LP_MAP, LP_MAP, 1, 0, 21, 1 /*MANAGED*/, &g_lpaRes.map)) || !g_lpaRes.map) {
        LpaNo(hr, "CreateTexture", "%d x %d, A8R8G8B8, managed", LP_MAP, LP_MAP);
        g_lpaRes.map = NULL;
        goto no;
    }
    if (FAILED(hr = ((SpLock_t)VT(g_lpaRes.map, 16))(g_lpaRes.map, 0, &lr, NULL, 0))) { LpaNo(hr, "LockRect", "the light's picture"); goto no; }
    for (y = 0; y < LP_MAP; ++y)
        for (x = 0; x < LP_MAP; ++x) ((DWORD *)(lr.bits + y * lr.pitch))[x] = LpMapTexel(x, y);
    ((SpUnlock_t)VT(g_lpaRes.map, 17))(g_lpaRes.map, 0);
    if (FAILED(hr = ((DrkCreate_t)VT(dev, DRKV_CREATEVS))(dev, kLpaDecl, kLpaVs, &g_lpaRes.vs, 0))) { g_lpaRes.vs = 0, LpaNo(hr, "CreateVertexShader", "the light"); goto no; }
    if (FAILED(hr = ((DrkCreate_t)VT(dev, DRKV_CREATEVS))(dev, kLpaDeclVol, kLpaVsVol, &g_lpaRes.vsVol, 0))) { g_lpaRes.vsVol = 0, LpaNo(hr, "CreateVertexShader", "the volume"); goto no; }
    if (FAILED(hr = ((FxCreatePs_t)VT(dev, FXV_CREATEPS))(dev, kLpaPs, &g_lpaRes.ps))) { g_lpaRes.ps = 0, LpaNo(hr, "CreatePixelShader", "the light"); goto no; }
    LpaLiftMake(dev);
    return 1;
no:
    LpaDevDrop(dev);
    LpaFail("the device gives no shader or picture");
    return 0;
}
static void LpaReset(int all)  // dark.inc: before a device reset (0), and when the darkness stops or is off (1)
{
    __try {
        LpaDevDrop(DEV);
        g_drkCarryOut = 0;
        if (all) LpaRoomDrop();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_lpa.n = 0;
        LpaDie("a fault while the light pass let go of the device's things");
    }
}
// once a picture, before its first part: 1 = the pass lights this picture, the rooms' shader leaves the lantern out
static int LpaFrame(void *dev)
{
    const int phase = *(volatile int *)0xFD5C20;
    LpaListDrop();
    g_lpa.third = 0;  // v4.0.0 THIRD (a fault in the game's own draw)
    g_lpa.frame = g_fxFrame, g_lpaNo.call = NULL;
    if (g_lpa.due != -1) {  // v3.102.0 FLICK (never seen)
        g_lpa.due = -1, g_lpa.miss = 1;
        if (LogQuota(&g_lpaQ, 20)) Log("lantern: light pass: the game's shadows did not come in a picture of play: the old way until they do");
    }
    if (g_lpaOff || !g_lpaIn) return 0;
    if (g_lpa.job && !LpaSameRoom()) LpaRoomDrop();
    LpaRoomStart();
    if (g_lpa.skip > 0) return --g_lpa.skip, 0;
    if (g_lpa.job && g_lpa.wait < 0 && g_lpa.job->state == 1 && !g_lpa.job->ok && !g_lpa.said) {
        g_lpa.said = 1;
        if (LogQuota(&g_lpaRoomQ, 200)) Log("lantern: light pass: stage %lX room %lX: its %d triangles could not be made ready: lit the old way here", g_lpa.room >> 16, g_lpa.room & 0xFFFF, g_lpa.job->n);
    }
    if (!DsCarryOk(&g_drkCarry) || !g_lpa.job || g_lpa.wait >= 0 || g_lpa.job->state != 1 || !g_lpa.job->ok) return 0;
    // v3.102.0 FLICK: does our call come in this picture? It stands in play's list of steps, which the game runs to its end in every picture of phase 0: also in the first
    // one behind a menu's photo, and in the first living picture of the floating menu (menulive.inc shows phase 0 while it draws). Until v3.101.1 the picture before had to
    // have had it, and just these two were lit the old way: one picture without shadows. It is not in a cutscene's list, and that one draws on in the picture in which the
    // scene ends, with phase 0 already. Should the call fail to come all the same, the old rule holds until it has come again
    if (g_lanIn.scene || phase != 0 || g_fxEndPhase == 1 || (g_lpa.miss && g_fxFrame - g_lpa.passed > 1)) return 0;
    if (g_fx[FX_FILTER] == FXF_GHOST) return 0;  // v3.112.0: Spirit Vision draws a line along every sharp edge: our shadows stood on the floor as outlines. The simpler light has none
    if (DrkLost(dev) || !LpaMake(dev)) return 0;
    if (g_lpa.passed != g_fxFrame) g_lpa.due = g_fxFrame;
    if (!g_lpa.said) {
        const LpaJob *const j = g_lpa.job;
        g_lpa.said = 1;
        if (LogQuota(&g_lpaRoomQ, 200))
            LogV("lantern: light pass: stage %lX room %lX: %d triangles (%d with holes left out, %d picture(s) not readable), %d flat pieces, %d outline sides, %.1f MB, made ready in %.1f ms beside the game",
                 g_lpa.room >> 16, g_lpa.room & 0xFFFF, j->n, j->holes, j->unknown, j->w.nf, j->w.ne, (double)j->w.bytes / 1048576.0, j->ms);
    }
    return 1;
}
// a part whose shader has just been set (everything else of its draw is set already). frame: ebp of the game's drawer. w: its place in the world
static void LpaPartSeen(void *dev, const BYTE *part, int lit, const BYTE *frame, const float w[3][4], const float *mn, const float *mx)
{
    const BYTE *const mtx = *(const BYTE *const *)0xED882C;
    LpaPart *q;
    HRESULT hr;
    int i, k, bad = 0;
    if (g_lpaOff || !g_lpaIn || g_dofHfGameHeld || g_lpa.frame != g_fxFrame || (g_lpa.passed == g_fxFrame && !g_lpa.third)) return;  // (after the pass: other units draw the rooms again; v4.0.0 THIRD: but for the third list)
    for (k = 0; k < 2 && g_lpa.wait >= 0; ++k)
        if (g_drkRoom.model[k] && !(g_lpa.got & 1 << k) && mtx == g_drkRoom.model[k] + DsI(g_drkRoom.model[k] + 0x14) && DrkRoomStands()) {
            if (!g_lpa.got) LpaRoomDrop(), g_lpa.model[0] = g_drkRoom.model[0], g_lpa.model[1] = g_drkRoom.model[1], g_lpa.room = g_drkRoom.room, g_lpa.sig = g_drkRoom.sig;
            if (!LpaCollect(dev, k, part)) { LpaDie("no memory for the room's triangles"); return; }
            g_lpa.got |= 1 << k;
        }
    if (!g_drkCarryOut || (mn && !DsCarryHits(&g_drkCarry, mn, mx))) return;
    if (g_lpa.n >= LPA_PARTS) { ++g_lpa.left; return; }
    q = &g_lpaPart[g_lpa.n];
    memset(q, 0, sizeof *q);
    q->part = part, q->nv = *(const int *)(frame - (lit ? 0x1C : 0x10)), q->ni = *(const int *)(frame - (lit ? 0x18 : 0x0C));
    memcpy(q->w, w, sizeof q->w);
    if (FAILED(hr = ((FxPsc_t)VT(dev, FXV_GETVSC))(dev, 0, q->c, 11))) bad = 1, LpaNo(hr, "GetVertexShaderConstant", "c0 .. c10 of a part");
    for (i = 0; i < LPA_NRS; ++i) if (FAILED(hr = ((SpGetRS_t)VT(dev, SPV_GETRS))(dev, kLpaPartRs[i], &q->rs[i]))) bad = 1, LpaNo(hr, "GetRenderState", "state %lu of a part", kLpaPartRs[i]);
    for (i = 0; i < LPA_NTSS; ++i) if (FAILED(hr = ((SpGetTSS_t)VT(dev, SPV_GETTSS))(dev, 0, kLpaPartTss[i], &q->tss[i]))) bad = 1, LpaNo(hr, "GetTextureStageState", "stage 0, state %lu of a part", kLpaPartTss[i]);
    if (!g_lpa.camera && !*(const DWORD *)0xED8400 && !*(const int *)0xF28E20) {  // drawn in the room's own space: its matrix is the camera
        if (FAILED(hr = ((Viewport_t)VT(dev, FXV_GETVP))(dev, &g_lpa.vp))) bad = 1, LpaNo(hr, "GetViewport", "the room's");
        memcpy(g_lpa.cam, q->c[7], sizeof g_lpa.cam), g_lpa.camera = !bad;
    }
    if (q->tss[0] != 4 /*MODULATE*/ || (q->rs[1] && q->rs[2] != 5 /*SRCALPHA*/ && q->rs[2] != 2 /*ONE*/)) return;  // (its baked light is not used, or it takes light away: nothing to add)
    if (FAILED(hr = ((SpGetTex_t)VT(dev, SPV_GETTEX))(dev, 0, &q->tex))) q->tex = NULL, bad = 1, LpaNo(hr, "GetTexture", "stage 0 of a part");
    if (FAILED(hr = ((SpGetStream_t)VT(dev, SPV_GETSTREAM))(dev, 0, &q->vb, &q->stride))) q->vb = NULL, bad = 1, LpaNo(hr, "GetStreamSource", "stream 0 of a part");
    if (FAILED(hr = ((DofGetIdx_t)VT(dev, DOFVT_GETIDX))(dev, &q->ib, &q->base))) q->ib = NULL, bad = 1, LpaNo(hr, "GetIndices", "a part's");
    ++g_lpa.n;  // (what it holds is given back with the list)
    if (bad || !q->tex || !q->vb || !q->ib) q->ni = 0, g_lpa.left += bad;
}
static int LpaFaded(const BYTE *part, int room)  // walls.inc: this part, or groups of it, are on their way. Its number + 1, 0: no light on it
{
    LpaPart *const q = g_lpa.n ? &g_lpaPart[g_lpa.n - 1] : NULL;
    if (!q || q->part != part || (g_lpa.passed == g_fxFrame && !g_lpa.third)) return 0;
    q->faded = room ? 1 : 2;
    return g_lpa.third ? 0 : g_lpa.n;  // v4.0.0 THIRD: (the faint layer has had its light already)
}
static int LpaOwed(void) { return g_drkCarryOut && !g_lpaOff && g_lpa.frame == g_fxFrame && g_lpa.passed != g_fxFrame; }
static int LpaFigure(const BYTE *model, int hers, const float *at)  // lantern.inc LanTake: 1 = written down; the caller goes on with the game's own light
{
    BYTE *const sh = (BYTE *)model + 0xD4;
    const BYTE *const mesh = *(const BYTE *const *)sh;
    const void *const mats = *(void *const *)(sh + 4);
    const float x = at[0] - g_drkCarry.p[0], y = at[1] - g_drkCarry.p[1], z = at[2] - g_drkCarry.p[2];
    LpaFig *f;
    int n;
    if (!hers && !(x * x + y * y + z * z < g_drkCarry.r * g_drkCarry.r)) return 0;
    if (!mesh || !mats || *(const DWORD *)mesh != 0x0FC07000 || g_lpa.figs >= LPA_FIGS) return 0;
    n = *(const int *)(sh + 8) ? 1 : *(const int *)(mesh + 0x14);
    if (n < 1 || n > LPA_BONES) return 0;
    f = &g_lpaFig[g_lpa.figs++], f->shadow = sh;
    memcpy(f->bone, mats, 64 * (size_t)n);
    return 1;
}

// ---------------------------------------------------------------- the pass
// v3.93.1 PASS: 47 ZBIAS is set but never asked: under GOG's d3d8 the device is a Direct3D 9 one, which has no such state. dgVoodoo2 refuses the question
// (8876086C, D3DERR_INVALIDCALL: the pass never ran there), Windows' own d3d9 says yes and gives BAADCAFE, which, set back, was a depth bias of -15660. The game
// never sets it: it is 0 (the device's default) before and after us
static const DWORD kLpaRs[] = { 24, 25, 34 /*FOGCOLOR*/, 53, 54, 55, 56, 57, 58, 59, 60 /*TEXTUREFACTOR*/, 152 /*CLIPPLANEENABLE*/ };
enum { LPA_NSAVE = sizeof kLpaRs / sizeof kLpaRs[0] };
static struct {
    int saved, game, pieces;              // pieces: of the volume, so far in this picture
    int own, nv, ni;                      // v3.109.0 WALLS: its first piece lies in our buffers: so many corners and indices
    FxSaved sv;
    DofHfDev hf;
    DWORD rs[LPA_NSAVE];
    DWORD rs0[LPA_NSAVE]; FxSaved sv0;    // v4.0.0 THIRD: the states in which the first pass of this picture found the device (no references)
    BYTE *shadow;
    void *mtx;
    const void *defl, *light;
    float len;
    DWORD cam, off;                       // the game moves a figure's bones up to 3 units along the light before it makes the volume (against marks on the figure itself)
    Viewport8 vpWhole;
    void *rt, *ds; int tried;                        // v3.95.1 SOFT: the game's target and depth buffer while ours is drawn into (ours to release)
    __declspec(align(16)) float work[LPA_BONES][16];
} g_lpaKeep;
static void LpaRs(void *dev, DWORD s, DWORD v) { const HRESULT hr = ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, s, v); if (FAILED(hr)) LpaNo(hr, "SetRenderState", "state %lu = %lu", s, v); }
static void LpaTex(void *dev, DWORD n, void *t) { const HRESULT hr = ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, n, t); if (FAILED(hr)) LpaNo(hr, "SetTexture", "stage %lu, %p", n, t); }
// v3.93.1 PASS: a draw from memory (..UP) leaves stream 0 and the indices empty. GOG's ori_d3d8.dll does not know that: it still names the old ones and leaves
// out a Set.. of the same; the next draw is then refused under dgVoodoo2 (8876086C; measured, staging\v3931in\NOTES_PASS.md). Both emptied by name first
static void LpaLoose(void *dev) { ((SpSetStream_t)VT(dev, SPV_SETSTREAM))(dev, 0, NULL, 0), ((DofSetIdx_t)VT(dev, DOFVT_SETIDX))(dev, NULL, 0); }
static int LpaWhich(void *dev, const char *who)  // v3.93.1 PASS: FxSave / DofHfDevSave gave up: their questions once more, for the name of the one that is refused
{
    float c[DOF_HF_VSC][4];
    Viewport8 vp;
    HRESULT hr;
    DWORD v;
    UINT n;
    int i;
    for (i = 0; i < FX_NRS + 2; ++i) {
        const DWORD s = i < FX_NRS ? kFxRs[i] : kDofHfRs[i - FX_NRS];
        if (FAILED(hr = ((SpGetRS_t)VT(dev, SPV_GETRS))(dev, s, &v))) return LpaNo(hr, "GetRenderState", "state %lu, %s", s, who);
    }
    for (i = 0; i < FX_NTSS; ++i) if (FAILED(hr = ((SpGetTSS_t)VT(dev, SPV_GETTSS))(dev, kFxTss[i][0], kFxTss[i][1], &v))) return LpaNo(hr, "GetTextureStageState", "stage %d, state %d, %s", kFxTss[i][0], kFxTss[i][1], who);
    for (i = 0; i < 7; ++i) {  // four pictures, two streams, the indices
        void *o = NULL;
        hr = i < 4 ? ((SpGetTex_t)VT(dev, SPV_GETTEX))(dev, (DWORD)i, &o) : i < 6 ? ((SpGetStream_t)VT(dev, SPV_GETSTREAM))(dev, (UINT)i - 4, &o, &n) : ((DofGetIdx_t)VT(dev, DOFVT_GETIDX))(dev, &o, &n);
        if (FAILED(hr)) return LpaNo(hr, i < 4 ? "GetTexture" : i < 6 ? "GetStreamSource" : "GetIndices", "number %d, %s", i < 4 ? i : i < 6 ? i - 4 : 0, who);
        if (o) ((Release_t)VT(o, VT_RELEASE))(o);
    }
    if (FAILED(hr = ((SpGetDW_t)VT(dev, SPV_GETVS))(dev, &v))) return LpaNo(hr, "GetVertexShader", "%s", who);
    if (FAILED(hr = ((SpGetDW_t)VT(dev, SPV_GETPS))(dev, &v))) return LpaNo(hr, "GetPixelShader", "%s", who);
    if (FAILED(hr = ((FxPsc_t)VT(dev, FXV_GETVSC))(dev, 0, c, DOF_HF_VSC))) return LpaNo(hr, "GetVertexShaderConstant", "c0, %d of them, %s", DOF_HF_VSC, who);
    if (FAILED(hr = ((FxPsc_t)VT(dev, FXV_GETPSC))(dev, 0, c, 2))) return LpaNo(hr, "GetPixelShaderConstant", "c0, 2 of them, %s", who);
    if (FAILED(hr = ((Viewport_t)VT(dev, FXV_GETVP))(dev, &vp))) return LpaNo(hr, "GetViewport", "%s", who);
    return LpaNo(E_FAIL, who, "refused once, not when asked again");
}
static int LpaSave(void *dev)
{
    HRESULT hr;
    int i, bad = 0;
    memset(&g_lpaKeep.rs, 0, sizeof g_lpaKeep.rs);
    for (i = 0; i < LPA_NSAVE; ++i) if (FAILED(hr = ((SpGetRS_t)VT(dev, SPV_GETRS))(dev, kLpaRs[i], &g_lpaKeep.rs[i]))) bad = 1, LpaNo(hr, "GetRenderState", "state %lu", kLpaRs[i]);
    if (bad) return 0;
    if (!DofHfDevSave(dev, &g_lpaKeep.hf)) return LpaWhich(dev, "DofHfDevSave");
    if (!FxSave(dev, &g_lpaKeep.sv, 2)) return LpaWhich(dev, "FxSave"), DofHfDevRestore(dev, &g_lpaKeep.hf), 0;
    g_lpaKeep.defl = *(const void *volatile *)0xF2A850, g_lpaKeep.light = *(const void *volatile *)0xF2A844, g_lpaKeep.len = *(volatile float *)0xF2A86C;
    g_lpaKeep.cam = *(volatile DWORD *)0xF2A868, g_lpaKeep.off = *(volatile DWORD *)0xF2A870;
    memcpy(g_lpaKeep.work, (const void *)0xF29080, sizeof g_lpaKeep.work);
    g_lpaKeep.vpWhole = g_lpaKeep.sv.vp, g_lpaKeep.vpWhole.x = g_lpaKeep.vpWhole.y = 0;
    g_lpaKeep.vpWhole.w = (DWORD)*(volatile int *)0x5D524C, g_lpaKeep.vpWhole.h = (DWORD)*(volatile int *)0x5D5250;  // (as FxSave)
    return g_lpaKeep.saved = 1;
}
static int LsTargetBack(void *dev);
static void LpaBack(void *dev)  // every way out: all as it was
{
    int i;
    LsTargetBack(dev);  // v3.95.1 SOFT (a fault while its target was set; else nothing)
    g_shfIn = 0;  // v3.91.3 JOIN
    if (g_lpaKeep.shadow) *(void **)(g_lpaKeep.shadow + 4) = g_lpaKeep.mtx, g_lpaKeep.shadow = NULL;
    if (!g_lpaKeep.saved) return;
    g_lpaKeep.saved = 0;
    memcpy((void *)0xF29080, g_lpaKeep.work, sizeof g_lpaKeep.work);
    *(const void *volatile *)0xF2A850 = g_lpaKeep.defl, *(const void *volatile *)0xF2A844 = g_lpaKeep.light, *(volatile float *)0xF2A86C = g_lpaKeep.len;
    *(volatile DWORD *)0xF2A868 = g_lpaKeep.cam, *(volatile DWORD *)0xF2A870 = g_lpaKeep.off;
    for (i = 0; i < LPA_NSAVE; ++i) LpaRs(dev, kLpaRs[i], g_lpaKeep.rs[i]);
    LpaRs(dev, 47, 0);
    LpaLoose(dev);                // (a fault between the volume and the light)
    g_lpaKeep.sv.vpSet = 1;       // (the figures' volumes had the room's)
    FxRestore(dev, &g_lpaKeep.sv);
    DofHfDevRestore(dev, &g_lpaKeep.hf);
}
static int LpaClear(void *dev)  // the whole target's stencil (FxSave has set the whole viewport)
{
    const HRESULT hr = ((LpaClear_t)VT(dev, LPAV_CLEAR))(dev, 0, NULL, 4 /*STENCIL*/, 0, 0.0f, 0);
    return SUCCEEDED(hr) ? 1 : LpaNo(hr, "Clear", "the stencil, %lu x %lu", g_lpaKeep.vpWhole.w, g_lpaKeep.vpWhole.h);
}
static void LpaFigures(void *dev, const float p[3])
{
    static __declspec(align(16)) BYTE s_light[0x50];
    static const float one[4] = { 1, 1, 1, 1 };
    int i;
    memset(s_light, 0, sizeof s_light);
    memcpy(s_light, one, 16), memcpy(s_light + 0x20, p, 12), *(float *)(s_light + 0x2C) = 1.0f;
    *(int *)(s_light + 0x30) = 3, *(float *)(s_light + 0x34) = 100.0f, *(float *)(s_light + 0x38) = g_drkCarry.r;
    *(volatile DWORD *)0xF2A868 = *(volatile DWORD *)0xF2A870 = 0;  // not moved: the flame is so near to her that 3 units are 4 degrees, and nothing of a figure is lit here
    g_shfIn = 1;  // v3.91.3 JOIN: 0x424E80 is hooked by shadows_fade.inc (S1): the flame is no new lamp to it, and the volume is to be drawn now
    for (i = 0; i < g_lpa.figs; ++i) {
        LpaFig *const f = &g_lpaFig[i];
        *(const void *volatile *)0xF2A850 = s_light, *(volatile float *)0xF2A86C = 1.2f * g_drkCarry.r;
        g_lpaKeep.mtx = *(void **)(f->shadow + 4), g_lpaKeep.shadow = f->shadow, *(void **)(f->shadow + 4) = f->bone;
        ((void(__cdecl *)(void *))0x424E80)(f->shadow);
        *(void **)(f->shadow + 4) = g_lpaKeep.mtx, g_lpaKeep.shadow = NULL;
    }
    g_shfIn = 0;  // v3.91.3 JOIN (a fault on the way: LpaBack)
}
// v3.93.1 PASS: the volume lies in two dynamic buffers, uploaded once for both ways round. dgVoodoo2's Direct3D 11 needs 2 to 5 ms for the same two draws from
// memory (measured; 0.1 so). Only a picture's first piece: a second Lock with DISCARD in one picture would cost the frame interpolation its in-between
// pictures (interp.c BAD_DISCARD), and a second piece needs more than 60000 corners (the most seen in 60 rooms: 20000). 0 = drawn from memory, as before
static int LpaUpload(void *dev, const LpOut *o)
{
    const char *what = "made";
    const UINT size[2] = { 12u * (UINT)o->nv, 2u * (UINT)o->ni };
    HRESULT hr;
    BYTE *b;
    int k;
    if (g_lpaRes.noBuf) return 0;
    if (!g_lpaRes.vb && (FAILED(hr = ((LpaMakeBuf_t)VT(dev, LPAV_MAKEVB))(dev, 12 * LP_VB, 0x208 /*DYNAMIC | WRITEONLY*/, 0, 0 /*DEFAULT*/, &g_lpaRes.vb)) || !g_lpaRes.vb)) { g_lpaRes.vb = NULL; goto no; }
    if (!g_lpaRes.ib && (FAILED(hr = ((LpaMakeBuf_t)VT(dev, LPAV_MAKEIB))(dev, 2 * LP_IB, 0x208, 101 /*INDEX16*/, 0, &g_lpaRes.ib)) || !g_lpaRes.ib)) { g_lpaRes.ib = NULL; goto no; }
    what = "locked";
    for (k = 0; k < 2; ++k) {
        void *const buf = k ? g_lpaRes.ib : g_lpaRes.vb;
        b = NULL;
        if (FAILED(hr = ((LpaBufLock_t)VT(buf, LPAV_BUFLOCK))(buf, 0, size[k], &b, 0x2000 /*DISCARD*/))) goto no;
        if (b) memcpy(b, k ? (const void *)o->ix : (const void *)o->v, size[k]);
        ((LpaBufUnlock_t)VT(buf, LPAV_BUFUNLOCK))(buf);
        if (!b) { hr = E_FAIL; goto no; }
    }
    return 1;
no:
    LpaBufDrop();
    if (DrkLost(dev)) return 0;  // (it comes back)
    g_lpaRes.noBuf = 1;
    if (LogQuota(&g_lpaQ, 20)) Log("lantern: light pass: the volume's buffers could not be %s (%08lX): drawn from memory instead (slower with dgVoodoo2)", what, hr);
    return 0;
}
static int LpaPiece(void *ctx, const LpOut *o, int own);
static int LpaFlush(void *ctx, LpOut *o)  // a piece of the room's volume
{
    const int own = !g_lpaKeep.pieces++ && LpaUpload(ctx, o);
    if (own) g_lpaKeep.own = 1, g_lpaKeep.nv = o->nv, g_lpaKeep.ni = o->ni;
    return LpaPiece(ctx, o, own);
}
static int LpaPiece(void *ctx, const LpOut *o, int own)  // what lies behind the picture's surface is counted, one way round up, the other down
{
    HRESULT hr;
    int k;
    if (own && (FAILED(hr = ((SpSetStream_t)VT(ctx, SPV_SETSTREAM))(ctx, 0, g_lpaRes.vb, 12)) || FAILED(hr = ((DofSetIdx_t)VT(ctx, DOFVT_SETIDX))(ctx, g_lpaRes.ib, 0))))
        return LpaNo(hr, "SetStreamSource / SetIndices", "the volume's buffers");
    for (k = 0; k < 2; ++k) {
        LpaRs(ctx, 22, k ? 3 : 2), LpaRs(ctx, 54 /*STENCILZFAIL*/, k ? 8 /*DECR*/ : 7 /*INCR*/);
        if (own) {
            if (FAILED(hr = ((LpaDip_t)VT(ctx, LPAV_DIP))(ctx, 4, 0, (UINT)o->nv, 0, (UINT)o->ni / 3)))
                return LpaNo(hr, "DrawIndexedPrimitive", "the room's volume: %d corners, %d triangles, way %d", o->nv, o->ni / 3, k);
        } else if (FAILED(hr = ((LpaDipUp_t)VT(ctx, LPAV_DIPUP))(ctx, 4, 0, (UINT)o->nv, (UINT)o->ni / 3, o->ix, 101 /*INDEX16*/, o->v, 12)))
            return LpaNo(hr, "DrawIndexedPrimitiveUP", "the room's volume: %d corners, %d triangles, way %d", o->nv, o->ni / 3, k);
        ++g_lpaSt.draws;
    }
    return 1;
}
#include "lantern_soft.inc"  // v3.95.1 SOFT
static int LpaLightSet(void *dev, const LpaPart *q, const float p[3], int mask)  // all that a part's light needs but its indices. 0 = refused
{
    float c[11][4], l[4][4];
    HRESULT hr;
    int i;
    memcpy(c, q->c, sizeof c);
    for (i = 0; i < 4; ++i) c[9][i] += LPA_NEARER * c[10][i];
    LpLightRows(q->w, p, g_drkCarry.r, l), l[3][0] = l[3][1] = l[3][2] = 1.0f, l[3][3] = 0.5f;
    if (LpaLiftNow() > 0.0f) for (i = 0; i < 3; ++i) l[3][i] = g_drkCarry.rgb[i] < 1.0f ? g_drkCarry.rgb[i] : 1.0f;  // v3.102.0 NITE: (kLpaPsLift)
    if (FAILED(hr = ((DrkConst_t)VT(dev, DRKV_SETVSC))(dev, 0, c, 11)) || FAILED(hr = ((DrkConst_t)VT(dev, DRKV_SETVSC))(dev, LPA_C, l, 4))) return LpaNo(hr, "SetVertexShaderConstant", "a part's");
    for (i = 0; i < LPA_NRS; ++i) LpaRs(dev, kLpaPartRs[i], q->rs[i]);
    LpaRs(dev, 55 /*STENCILPASS*/, q->rs[1] ? 1 : 7);
    LpaRs(dev, 27, 1), LpaRs(dev, 19, q->rs[1] ? q->rs[2] : 2 /*ONE*/);
    if (mask) LpaRs(dev, 55, 1), LpaRs(dev, 19, 1 /*ZERO*/), LpaRs(dev, 28, 0);
    for (i = 1; i < LPA_NTSS; ++i) if (FAILED(hr = ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, kLpaPartTss[i], q->tss[i]))) return LpaNo(hr, "SetTextureStageState", "stage 0, state %lu = %lu", kLpaPartTss[i], q->tss[i]);
    LpaTex(dev, 0, q->tex);
    if (FAILED(hr = ((SpSetStream_t)VT(dev, SPV_SETSTREAM))(dev, 0, q->vb, q->stride))) return LpaNo(hr, "SetStreamSource", "a part's corners, %u bytes each", q->stride);
    return 1;
}
static int LpaLight(void *dev, const LpaPart *q, const float p[3], int mask)  // one part once more. 0 = refused. mask (v3.95.1 SOFT): into the soft edge's mask
{
    const LpaDip_t dip = (LpaDip_t)VT(dev, LPAV_DIP);
    HRESULT hr;
    int i, k;
    if (!q->ni || q->faded == 2 || (mask && q->rs[1])) return 1;  // (what can be seen through lies on something that is in the mask)
    if (!LpaLightSet(dev, q, p, mask)) return 0;
    if (!q->faded) {
        if (FAILED(hr = ((DofSetIdx_t)VT(dev, DOFVT_SETIDX))(dev, q->ib, q->base))) return LpaNo(hr, "SetIndices", "a part's, base %u", q->base);
        if (FAILED(hr = dip(dev, 5, 0, (UINT)q->nv, 0, (UINT)q->ni - 2))) return LpaNo(hr, "DrawIndexedPrimitive", "a part's strip: %d corners, %d indices", q->nv, q->ni);
        ++g_lpaSt.draws;
        return 1;
    }
    {   // the groups that stand whole
        StwPart *const r = StwPartOf(q->part);
        const StwSplit *const s = r ? StwSplitOf(dev, r, (UINT)q->nv, (UINT)q->ni) : NULL;
        if (!s) return 1;
        if (FAILED(hr = ((DofSetIdx_t)VT(dev, DOFVT_SETIDX))(dev, s->ib, 0))) return LpaNo(hr, "SetIndices", "a part in groups");
        for (i = 0; i < r->runs; i = k > i ? k : i + 1) {
            int n = 0;
            for (k = i; k < r->runs && !StwEff(ShowLevel(&g_stwShow, g_stwWorld.grp, s->run[k].group)); ++k) n += s->run[k].n;
            if (!n) continue;
            if (FAILED(hr = dip(dev, 4, 0, (UINT)q->nv, 3u * (UINT)s->run[i].at, (UINT)n))) return LpaNo(hr, "DrawIndexedPrimitive", "a part in groups: %d corners, %d triangles from %d", q->nv, n, s->run[i].at);
            ++g_lpaSt.draws;
        }
    }
    return 1;
}
// v3.109.0 WALLS: the same light on the faint layer of See Through Walls: its pieces, from the last one on (walls_layer.inc)
static int LpaLayer(void *dev, const float p[3])
{
    const LpaDip_t dip = (LpaDip_t)VT(dev, LPAV_DIP);
    HRESULT hr;
    int i, k;
    for (i = g_stl.n - 1; i >= 0; --i) {
        const StlPart *const s = &g_stlPart[i];
        const LpaPart *const q = s->runs && s->lamp > 0 && s->lamp <= g_lpa.n ? &g_lpaPart[s->lamp - 1] : NULL;
        if (!q || !q->ni) continue;
        if (!LpaLightSet(dev, q, p, 0)) return 0;
        if (FAILED(hr = ((DofSetIdx_t)VT(dev, DOFVT_SETIDX))(dev, s->ib, s->base))) return LpaNo(hr, "SetIndices", "a part of the faint layer");
        for (k = 0; k < s->runs; ++k) {
            const StlRun *const r = &g_stlRun[s->run + k];
            if (FAILED(hr = dip(dev, s->type, s->low, s->nv, r->at, r->prims))) return LpaNo(hr, "DrawIndexedPrimitive", "a part of the faint layer: %u triangles from %u", r->prims, r->at);
            ++g_lpaSt.draws;
        }
    }
    return 1;
}
static void LpaAsFound(void *dev, int third)  // the states in which the pass found the device (its target and viewport stay): the game's volumes are drawn with some of them
{
    const FxSaved *const s = third ? &g_lpaKeep.sv0 : &g_lpaKeep.sv;  // v4.0.0 THIRD: behind the third list: as the first pass found them
    int i;
    for (i = 0; i < LPA_NSAVE; ++i) LpaRs(dev, kLpaRs[i], (third ? g_lpaKeep.rs0 : g_lpaKeep.rs)[i]);
    for (i = 0; i < 4; ++i) LpaTex(dev, (DWORD)i, third ? NULL : s->tex[i]);
    for (i = 0; i < FX_NTSS; ++i) ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, kFxTss[i][0], kFxTss[i][1], s->tss[i]);
    for (i = 0; i < FX_NRS; ++i) LpaRs(dev, kFxRs[i], s->rs[i]);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, s->vs), ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, s->ps);
}
static int LpaDraw(void *dev, int layer)  // 0 = the device refused something. layer 1 (v3.109.0 WALLS): the target is the faint layer's picture, and that is lit; 2 (v4.0.0 THIRD): the third list's parts
{
    static const float white[4] = { 1, 1, 1, 1 };
    const float lift = LpaLiftNow();  // v3.102.0 NITE
    float p[3], eye[3], plane[20], c[5][4], pc[2][4];
    LpOut o;
    LpCount n;
    HRESULT hr;
    int i, soft;
    LanFlame(p);
    if (LanFree(NULL, g_drkCarry.p, p) < 1.0f) memcpy(p, g_drkCarry.p, 12);  // (moved out of her arm, but through a wall)
    if (!LpCamera(g_lpa.cam, eye, plane)) return 1;
    if (!LpaClear(dev)) return 0;
    if (FAILED(hr = ((Viewport_t)VT(dev, FXV_SETVP))(dev, &g_lpa.vp))) return LpaNo(hr, "SetViewport", "%lu x %lu", g_lpa.vp.w, g_lpa.vp.h);
    LpaRs(dev, 152, 0);
    LpaFigures(dev, p);
    FxBase(dev);
    LpaRs(dev, 7 /*ZENABLE*/, 1), LpaRs(dev, 23 /*ZFUNC*/, 7 /*GREATEREQUAL*/), LpaRs(dev, 47, 0), LpaRs(dev, 168 /*COLORWRITEENABLE*/, 0);
    LpaRs(dev, 52 /*STENCILENABLE*/, 1), LpaRs(dev, 53, 1 /*KEEP*/), LpaRs(dev, 55, 1), LpaRs(dev, 56, 8 /*ALWAYS*/), LpaRs(dev, 57, 0), LpaRs(dev, 58, 0xFF), LpaRs(dev, 59, 0xFF);
    LpAway(g_lpa.cam, eye, c), memcpy(c[4], white, 16);
    if (FAILED(hr = ((DrkConst_t)VT(dev, DRKV_SETVSC))(dev, LPA_C, c, 5))) return LpaNo(hr, "SetVertexShaderConstant", "c%d, 5 of them", LPA_C);
    if (FAILED(hr = ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, g_lpaRes.vsVol))) return LpaNo(hr, "SetVertexShader", "the volume's, %lX", g_lpaRes.vsVol);
    if (FAILED(hr = ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0))) return LpaNo(hr, "SetPixelShader", "none");
    for (i = 0; i < 4; ++i) LpaTex(dev, (DWORD)i, NULL);
    o.v = g_lpaRes.v, o.ix = g_lpaRes.ix, o.away = LpFarOf(g_lpa.cam, p);
    if (layer && g_lpaKeep.own && g_lpaKeep.pieces == 1) {  // (the volume of the scene, still in our buffers)
        o.nv = g_lpaKeep.nv, o.ni = g_lpaKeep.ni, memset(&n, 0, sizeof n);
        i = LpaPiece(dev, &o, 1);
    } else {
        if (!layer) g_lpaKeep.pieces = g_lpaKeep.own = 0;  // (the layer: from memory: no second DISCARD in one picture)
        i = LpVolume(&g_lpa.job->w, &g_lpa.job->k, p, g_drkCarry.r, plane, 5, &o, LpaFlush, dev, &n);
    }
    LpaLoose(dev);
    if (!i)  // (0 comes from LpaFlush, which has named its call already; else these words)
        return LpaNo(0, "LpVolume (no call of the device)", "%d flat pieces, %d triangles, %d sides, piece %d", n.facets, n.tris, n.sides, n.pieces);
    g_lpaSt.tris += 2 * n.tris + 2 * n.sides, g_lpaSt.sides += n.sides, g_lpaSt.facets += n.facets, g_lpaSt.pieces += n.pieces;
    soft = !layer && LsSoft(dev, p);  // v3.95.1 SOFT: 0 also: Shadow Edge is Stock
    // the light
    FxBase(dev);
    LpaRs(dev, 7, 1), LpaRs(dev, 23, 7), LpaRs(dev, 20 /*DESTBLEND*/, 2 /*ONE*/), LpaRs(dev, 34, 0);
    LpaRs(dev, 52, 1), LpaRs(dev, 53, 1), LpaRs(dev, 54, 1), LpaRs(dev, 55, 1), LpaRs(dev, 56, 3 /*EQUAL*/), LpaRs(dev, 59, 0xFF);
    if (soft || layer == 1) LpaRs(dev, 168, 7);  // (the alpha there says where the shadows lie; the layer's: how much of it stays)
    LpaTex(dev, 1, lift > 0.0f ? g_lpaRes.left : g_lpaRes.map), LpaTex(dev, 2, g_lpaRes.map);
    for (i = 0; i < 3; ++i) pc[0][i] = g_drkCarry.rgb[i] < 1.0f ? g_drkCarry.rgb[i] : 1.0f;
    pc[0][3] = 1.0f, memcpy(pc[1], white, 16);
    if (lift > 0.0f) LpLiftConsts(lift, pc);
    if (FAILED(hr = ((FxPsc_t)VT(dev, FXV_SETPSC))(dev, 0, pc, 2))) return LpaNo(hr, "SetPixelShaderConstant", "c0, 2 of them");
    if (FAILED(hr = ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, g_lpaRes.vs))) return LpaNo(hr, "SetVertexShader", "the light's, %lX", g_lpaRes.vs);
    if (FAILED(hr = ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, lift > 0.0f ? g_lpaRes.psLift : g_lpaRes.ps))) return LpaNo(hr, "SetPixelShader", "the light's, %lX", lift > 0.0f ? g_lpaRes.psLift : g_lpaRes.ps);
    // the last part first, and an opaque one marks its pixels: where two lie in the same place only the one that is seen gets the light, once
    if (layer == 1) return LpaLayer(dev, p) && !g_lpaNo.call;
    for (i = g_lpa.n - 1; i >= 0; --i) if (!LpaLight(dev, &g_lpaPart[i], p, 0)) return 0;
    if (soft && !LsAdd(dev)) return 0;
    return !g_lpaNo.call;  // (a state or a picture that was refused on the way)
}
static void LpaOnLayer(void *dev)  // v3.109.0 WALLS: a refusal here costs the faint layer its light, nothing else
{
    int ok = 0;
    if (!StlLitBegin(dev)) return;
    __try {
        LpaAsFound(dev, 0);
        ok = LpaDraw(dev, 1);
    } __finally {
        LpaLoose(dev);
        StlLitEnd(dev, ok);
        g_lpaNo.call = NULL;
    }
}
static void LpaPass(void)
{
    void *const dev = DEV;
    const int owed = LpaOwed();
    LARGE_INTEGER a, z, f;
    int r = -1;
    g_lpa.passed = g_fxFrame, g_lpa.figsWere = g_lpa.figs;
    g_lpaKeep.own = g_lpaKeep.pieces = 0;  // v4.0.0 THIRD: (no volume of an older picture)
    if (g_lpa.due == g_fxFrame) g_lpa.due = -1, g_lpa.miss = 0;  // v3.102.0 FLICK
    if (!owed || !dev || g_drkFault || !g_drkF.act) return;
    QueryPerformanceCounter(&a);
    __try {
        __try {
            if (g_lpaNo.call) r = 0;  // v3.93.1 PASS: a part of this picture could not be asked for: it would stand in the dark
            else if (g_lpa.camera && g_lpa.n) {
                if (!LpaSave(dev)) r = 0;
                else {
                    memcpy(g_lpaKeep.rs0, g_lpaKeep.rs, sizeof g_lpaKeep.rs0), g_lpaKeep.sv0 = g_lpaKeep.sv;  // v4.0.0 THIRD
                    r = LpaDraw(dev, 0);
                    if (r) LpaOnLayer(dev);
                    ((Viewport_t)VT(dev, FXV_SETVP))(dev, &g_lpaKeep.vpWhole);
                    if (!LpaClear(dev)) r = 0;  // v3.91.3: marks left behind would count for the next one who uses the stencil
                }
            }
        } __finally {
            LpaBack(dev);
            LpaListDrop();
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_lpaNo.call = NULL, LpaFail("a fault while the light was drawn");
        return;
    }
    if (!r) { LpaFail("the device refused a call"); return; }
    if (r > 0) g_lpa.lit = g_fxFrame;  // v4.0.0 THIRD
    QueryPerformanceCounter(&z), QueryPerformanceFrequency(&f);
    {
        const double ms = f.QuadPart ? 1000.0 * (double)(z.QuadPart - a.QuadPart) / (double)f.QuadPart : 0.0;
        g_lpaSt.ms += ms, g_lpaSt.msMax = ms > g_lpaSt.msMax ? ms : g_lpaSt.msMax;
    }
    if (++g_lpaSt.pictures == 300) {
        const double k = 1.0 / g_lpaSt.pictures;
        if (LogQuota(&g_lpaRoomQ, 200))
            LogV("lantern: light pass: 300 pictures: %.0f draws, %.0f volume triangles (%.0f flat pieces, %.0f sides) a picture, CPU %.3f ms on average, %.3f at most; %d part(s) could not be written down",
                 k * g_lpaSt.draws, k * g_lpaSt.tris, k * g_lpaSt.facets, k * g_lpaSt.sides, k * g_lpaSt.ms, g_lpaSt.msMax, g_lpa.left);
        memset(&g_lpaSt, 0, sizeof g_lpaSt);
    }
}
static void __cdecl LpaAfter(void)  // 4EF760: was `call 560070`
{
    ((void(__cdecl *)(void))0x560070)();
    LpaPass();
}
// v4.0.0 THIRD: the parts of the room's third list, right behind their own draw (they write depth and blend over what the pass has lit): the same volumes
// counted once more, against the depth there is now, and the light on these parts alone. Hard edges, as on the faint layer. No such part in reach: no call
static void LpaThirdPass(void)
{
    void *const dev = DEV;
    int r = 0;
    g_lpa.figs = g_lpa.figsWere;
    __try {
        __try {
            if (!g_lpaNo.call && g_lpa.camera && LpaSave(dev)) {
                LpaAsFound(dev, 1);
                r = LpaDraw(dev, 2);
                ((Viewport_t)VT(dev, FXV_SETVP))(dev, &g_lpaKeep.vpWhole);
                if (!LpaClear(dev)) r = 0;
            }
        } __finally {
            LpaBack(dev);
            LpaListDrop();
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r = 0;
    }
    if (r || DrkLost(dev)) { g_lpaNo.call = NULL; return; }  // (lost: it comes back)
    ++g_lpaThirdBad;  // these walls stay without the lantern in this picture, the third time for the session; the pass itself goes on
    if (LogQuota(&g_lpaQ, 20)) Log("lantern: light pass: the room's third list could not be lit (%d of %d): %s %08lX (%s)", g_lpaThirdBad, LPA_BADMAX, g_lpaNo.call ? g_lpaNo.call : "a fault", g_lpaNo.hr, g_lpaNo.about);
    g_lpaNo.call = NULL;
}
static void __cdecl LpaThirdList(void *first)  // 422D5B: was `jmp 424830`: the room's third list, then the extra model's
{
    const int on = g_lpaThirdBad < LPA_BADMAX && g_lpaIn && !g_lpaOff && g_drkCarryOut && g_lpa.lit == g_fxFrame && !g_dofHfGameHeld && g_drkF.act && !g_drkFault && DEV;
    if (on) LpaListDrop();
    g_lpa.third = on;
    ((void(__cdecl *)(void *))0x424830)(first);
    g_lpa.third = 0;
    if (on && g_lpa.n) LpaThirdPass();
    else if (on) LpaListDrop();
}

// ---------------------------------------------------------------- the site, in and out
static int LpaOurs(void)
{
    const BYTE *const p = (const BYTE *)0x4EF760;
    return p[0] == 0xE8 && *(const DWORD *)(p + 1) == (DWORD)(ULONG_PTR)LpaAfter - 0x4EF765u;
}
static int LpaThirdOurs(void)
{
    const BYTE *const p = (const BYTE *)0x422D5B;
    return p[0] == 0xE9 && *(const DWORD *)(p + 1) == (DWORD)(ULONG_PTR)LpaThirdList - 0x422D60u;
}
static void LpaThirdSite(int in)  // v4.0.0 THIRD: refused: the third list stays without the lantern, as before; the pass does not depend on it
{
    if (!in) {
        if (g_lpaThirdIn && LpaThirdOurs()) Poke(0x422D5B, kLpaThird.stock, 5);
        g_lpaThirdIn = LpaThirdOurs();  // (else it only passes the list on, and is tried again)
        return;
    }
    if (g_lpaThirdIn) return;
    if (SiteOk(&kLpaThird) && PokeBranch(0x422D5B, 0xE9, (const void *)LpaThirdList, 5) && LpaThirdOurs()) { g_lpaThirdIn = 1; return; }
    if (LpaThirdOurs()) Poke(0x422D5B, kLpaThird.stock, 5);
    if (LogQuota(&g_lpaQ, 20)) Log("lantern: light pass: 00422D5B is not the game's code or could not be written: walls of a room's third list stay without the lantern");
}
static void LpaReadLift(void)  // v3.102.0 NITE: lantern.inc LanReadIni
{
    char b[16];
    GetPrivateProfileStringA("ScreenEffects", "LanternLift", "", b, sizeof b, g_iniPath);
    g_lpaLift = b[0] ? LpLiftOf((float)atof(b)) : LP_LIFT_DEF;
}
static void LpaApply(void)  // lantern.inc LanRowSet: Lantern Shadows (the key), the Lantern row or the Darkness row changed
{
    const int want = g_lpaOn && !g_lpaOff && !g_lanFault && g_drkLevel != DS_OFF && g_lanStep != LAN_OFF;
    int k;
    if (want == g_lpaIn) return;
    if (!want) {
        g_drkLpFrame = NULL, g_drkLpPart = NULL, g_drkLpDrop = NULL, g_stwFaded = NULL;
        LpaReset(1);
        LpaThirdSite(0);  // v4.0.0 THIRD
        if (!LpaOurs()) g_lpaIn = 0, LogAnomaly("lantern", "004EF760 was changed by someone else since: left as it is");
        else if (Poke(0x4EF760, kLpaSite.stock, 5)) g_lpaIn = 0;  // (else it only passes the composite on, and is tried again)
        return;
    }
    if (!g_ppResetHook) { LpaDie("the device reset hook (post effects, 00402DF4) is not in place"); return; }
    for (k = 0; k < (int)(sizeof kLpaUse / sizeof kLpaUse[0]) && SiteOk(&kLpaUse[k]); ++k) {}
    if (!SiteOk(&kLpaSite) || k < (int)(sizeof kLpaUse / sizeof kLpaUse[0]) || !SiteOk(&kLpaVol)) {
        LpaDie("the shadow pass 004EF760 or what it stands on is not the game's code (another mod?)");
        return;
    }
    if (!PokeBranch(0x4EF760, 0xE8, (const void *)LpaAfter, 5) || !LpaOurs()) {
        if (LpaOurs()) Poke(0x4EF760, kLpaSite.stock, 5);
        LpaDie("004EF760 could not be written");
        return;
    }
    g_lpaIn = 1, g_lpa.passed = g_lpa.lit = -9, g_lpa.skip = 0;
    LpaThirdSite(1);  // v4.0.0 THIRD
    g_drkLpFrame = LpaFrame, g_drkLpPart = LpaPartSeen, g_drkLpDrop = LpaReset, g_stwFaded = LpaFaded;
    if (LogQuota(&g_lpaQ, 20)) Log("lantern: its own light pass is on ([ScreenEffects] LanternPass=1): light per pixel, shadows of walls and figures; dark pictures lifted by %.2f (LanternLift; twice in the nightmare at the start)", g_lpaLift);
}
