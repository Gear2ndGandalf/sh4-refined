// ================================================================ v3.62 HB362: the body mask (what stands in front of a bar)
// USER_FEEDBACK_v361 issue 6 ("Enemy health bars appear through our character in all filters and on no filter"); plan:
// staging\v362_feedback\w6_bars\PLAN.md; the pure rules and their reasons: bodymask_sim.h (test\bodymask_sim_test.c).
// Included by sh4windowmod.c after spawnsite.inc and before hudbars.inc (its consumer). It uses items.inc's
// SpCompanionFeet and items_draw.inc's state typedefs and vertex, screenfx.inc's FxOnBackBuffer / FxGameplay / GvScreen /
// g_fxFrame, dof.inc's DofStencil8 and DOFVT_GETDS, fq_sim.h's FqDepthZ and FqSameVp. No exe byte is patched: the marks
// run from Depth of Field's frame hook 0x4EFBCA (dof.inc DofFrameC calls BmMarkFrame, after Item Shine's SpMarkFrame;
// the hook is in whenever Screen Effects is, whatever the Depth of Field setting) and are cleared at the HUD call
// (hudbars.inc HbFrame calls BmEnd every frame, before anything else there can return).
//   At 0x4EFBCA: for each body drawn this frame (the player [0x10A0F60] unless her model [0x10A0F20 + 0x1B0] has the
//   no-draw bit +0xE4 & 4 or the stage is Room 302's first person; companion Eileen [0xFCE6B4] and Cynthia [0xFD5A50]
//   as Item Shine finds them) a box on the screen is drawn at her threshold's depth with the depth test LESS (the
//   depth is reversed: the scene nearer than the threshold passes), setting her stencil bit (REPLACE, write mask her
//   bit). At the HUD call hudbars.inc asks BmReady / BmBarMask per bar and draws each bar with the stencil test EQUAL 0
//   on its bits; then BmEnd clears the bits over the boxes (ALWAYS, ZERO, write mask BM_BITS).
// Off (no marks, the bars over everything as v3.61): [ScreenEffects] BarBodies=0 (hidden), the stencil format has fewer
// than 8 bits, the HUD hook or the frame hook is not in, or 3 failed draws / faults this session (logged).
// A shared helper: any drawing at the HUD call that should be hidden behind the bodies can ask the same marks (BmReady,
// the bodies' thresholds g_bmBody, a stencil test on their bits) and raise g_bmWant for the frame after.
#include "bodymask_sim.h"

static int g_bmOn = 1;                // [ScreenEffects] BarBodies (hidden, default 1; 0 = v3.61: bars over bodies)
static volatile LONG g_bmWant;        // a consumer will draw at the next HUD call (hudbars.inc: bars were drawn last frame)
static int g_bmFaults;                // failed draws or faults (3: off for this session; declared in dof.inc too)
static int g_bmMarked;                // our bits may be set in the stencil (BmEnd clears them; the next mark first too)
static LONG g_bmFrame = -1;           // the frame (g_fxFrame) the bodies below were marked in
static Viewport8 g_bmVp;              // the viewport the marks were drawn in (and are cleared in)
static unsigned g_bmVpU[4];
static BmBody g_bmBody[BM_N];         // the bodies marked this frame: their threshold's view depth and bit
static int g_bmBodyN;
static BmRect g_bmRect[BM_N];         // their boxes (pixels)
static float g_bmZ[BM_N];             // their thresholds' stored depth (FqDepthZ)
static int g_bmRectN;
static float g_bmK = 1.0f;            // this frame's view depth per world unit (BmWScale of the matrix)
static __declspec(align(16)) float g_bmM[16];  // 0x55BF50's matrix (its SSE stores need 16 bytes: DF344)
static int g_bmStencil = -2;          // the depth-stencil's stencil bits: 1 eight, 0 fewer, -1 not known (tried), -2 not read
static void *g_bmStencilDev;
static DWORD g_bmRoom = 0xFFFFFFFFu;  // the room visit the counts below are for (stage << 16 | room)
static int g_bmRoomFrames, g_bmRoomView, g_bmRoomVp, g_bmRoomHid[BM_N];
static DWORD g_bmFramesN, g_bmHidN;   // this session: frames marked, frames a bar was hidden
static volatile LONG g_bmQ, g_bmRoomQ;

// the view depth's scale: how much w grows per world unit along its steepest direction (the matrix's w column)
static float BmWScale(const float *m)
{
    const float k = sqrtf(m[3] * m[3] + m[7] * m[7] + m[11] * m[11]);
    return _finite(k) && k > 1e-6f ? k : 0.0f;
}
static void BmXf(const float p[3], float h[4])  // row vector p x M (GvXform with our matrix)
{
    int j;
    for (j = 0; j < 4; ++j) h[j] = p[0] * g_bmM[j] + p[1] * g_bmM[4 + j] + p[2] * g_bmM[8 + j] + g_bmM[12 + j];
}

// The stencil rects. mode 1: rect i drawn at depth z[i] (no colour, no depth write, depth test LESS: the scene nearer
// than z passes) setting bit[i] (REPLACE); mode 0: our bits cleared over every rect (no depth test, ZERO, write mask
// BM_BITS). Every state touched is read first and put back. 1 = every rect drawn.
static int BmStencilRects(void *dev, const BmRect *r, const unsigned *bit, const float *z, int n, int mode)
{
    static const DWORD kRs[] = { 7 /*ZENABLE*/, 14 /*ZWRITEENABLE*/, 15 /*ALPHATESTENABLE*/, 22 /*CULLMODE*/, 23 /*ZFUNC*/,
                                 27 /*ALPHABLENDENABLE*/, 28 /*FOGENABLE*/, 137 /*LIGHTING*/, 168 /*COLORWRITEENABLE*/,
                                 52 /*STENCILENABLE*/, 53 /*STENCILFAIL*/, 54 /*STENCILZFAIL*/, 55 /*STENCILPASS*/,
                                 56 /*STENCILFUNC*/, 57 /*STENCILREF*/, 58 /*STENCILMASK*/, 59 /*STENCILWRITEMASK*/ };
    const DWORD kSet[] = { mode ? 1u : 0u, 0, 0, 1 /*NONE*/, 2 /*LESS*/, 0, 0, 0, 0,
                           1, 1 /*KEEP*/, 1 /*KEEP*/, mode ? 3u /*REPLACE*/ : 2u /*ZERO*/, 8 /*ALWAYS*/, 0, 0xFF, BM_BITS };
    static const DWORD kTss[][2] = { { 0, 1 }, { 0, 2 }, { 0, 4 }, { 0, 5 }, { 1, 1 }, { 1, 4 } };
    static const DWORD kTssSet[] = { 2 /*SELECTARG1*/, 0 /*DIFFUSE*/, 2, 0, 1 /*DISABLE*/, 1 };
    enum { NRS = sizeof kRs / sizeof kRs[0], NTSS = sizeof kTssSet / sizeof kTssSet[0] };
    DWORD rs[NRS], tss[NTSS], vs = 0, ps = 0;
    void *oldTex = NULL, *oldVb = NULL;
    UINT oldStride = 0;
    SpVtx v[6];
    int i, m, ok = 1;
    if (!dev || n <= 0) return 1;
    for (i = 0; i < NRS; ++i)
        if (FAILED(((SpGetRS_t)VT(dev, SPV_GETRS))(dev, kRs[i], &rs[i]))) return 0;  // (nothing set yet)
    for (i = 0; i < NTSS; ++i) ((SpGetTSS_t)VT(dev, SPV_GETTSS))(dev, kTss[i][0], kTss[i][1], &tss[i]);
    ((SpGetDW_t)VT(dev, SPV_GETVS))(dev, &vs);
    ((SpGetDW_t)VT(dev, SPV_GETPS))(dev, &ps);
    ((SpGetTex_t)VT(dev, SPV_GETTEX))(dev, 0, &oldTex);  // AddRef'd
    if (FAILED(((SpGetStream_t)VT(dev, SPV_GETSTREAM))(dev, 0, &oldVb, &oldStride))) oldVb = NULL;  // AddRef'd
    for (i = 0; i < NRS; ++i) ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, kRs[i], kSet[i]);
    for (i = 0; i < NTSS; ++i) ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, kTss[i][0], kTss[i][1], kTssSet[i]);
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);  // FVF XYZRHW | DIFFUSE | TEX1 (no texture; no colour written)
    ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, NULL);
    for (i = 0; i < n; ++i) {
        const float x0 = r[i].x0 - 0.5f, y0 = r[i].y0 - 0.5f, x1 = r[i].x1 - 0.5f, y1 = r[i].y1 - 0.5f;
        const float zz = mode ? z[i] : 0.0f;
        SpVtx q[4];
        if (mode) {  // her bit: the reference and the only bit written
            ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 57 /*STENCILREF*/, bit[i] & BM_BITS);
            ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 59 /*STENCILWRITEMASK*/, bit[i] & BM_BITS);
        }
        for (m = 0; m < 4; ++m) {
            q[m].x = m == 1 || m == 2 ? x1 : x0;
            q[m].y = m >= 2 ? y1 : y0;
            q[m].z = zz;
            q[m].rhw = 1.0f;
            q[m].c = 0;
            q[m].u = q[m].v = 0.0f;
        }
        v[0] = q[0], v[1] = q[1], v[2] = q[2], v[3] = q[0], v[4] = q[2], v[5] = q[3];
        if (FAILED(((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, 2, v, sizeof(SpVtx)))) ok = 0;
    }
    ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, oldTex);
    if (oldVb) {
        ((SpSetStream_t)VT(dev, SPV_SETSTREAM))(dev, 0, oldVb, oldStride);
        ((Release_t)VT(oldVb, VT_RELEASE))(oldVb);
    }
    if (oldTex) ((Release_t)VT(oldTex, VT_RELEASE))(oldTex);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, vs);
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, ps);
    for (i = 0; i < NTSS; ++i) ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, kTss[i][0], kTss[i][1], tss[i]);
    for (i = NRS - 1; i >= 0; --i) ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, kRs[i], rs[i]);
    return ok;
}

static void BmFail(const char *what)
{
    if (++g_bmFaults >= 3 || LogQuota(&g_bmQ, 20))
        Log("hud bars: the body marks %s (%d of 3)%s", what, g_bmFaults,
            g_bmFaults >= 3 ? ": off for this session (the enemy bars draw over the bodies, as v3.61)" : "");
}
// our bits cleared over the last marks' boxes, in the viewport they were drawn in
static void BmClear(void *dev)
{
    Viewport8 cur;
    int ok, vpOk;
    if (!g_bmMarked) return;
    g_bmMarked = 0;  // (first: a fault inside does not run it again)
    vpOk = SUCCEEDED(((Viewport_t)VT(dev, VT_GETVP))(dev, &cur));
    if (vpOk) ((Viewport_t)VT(dev, 40 /*SetViewport*/))(dev, &g_bmVp);
    ok = BmStencilRects(dev, g_bmRect, NULL, NULL, g_bmRectN, 0);
    if (vpOk) ((Viewport_t)VT(dev, 40 /*SetViewport*/))(dev, &cur);
    g_bmRectN = 0;
    if (!ok) BmFail("could not be cleared: our stencil bits may stay this frame");
}

// the depth-stencil has 8 stencil bits (read every marking frame: a Reset may change the format; cheap)
static int BmStencilOk(void *dev)
{
    void *ds = NULL;
    FxSurfDesc8 z;
    int st;
    memset(&z, 0, sizeof z);
    if (FAILED(((GetSurf_t)VT(dev, DOFVT_GETDS))(dev, &ds)) || !ds) return 0;  // no depth buffer: nothing to test against
    if (FAILED(((FxGetDesc_t)VT(ds, 8))(ds, &z))) z.fmt = 0;
    ((Release_t)VT(ds, VT_RELEASE))(ds);
    st = DofStencil8(z.fmt);
    if (st != g_bmStencil || dev != g_bmStencilDev) {
        if (g_bmStencil == -2 || st != g_bmStencil)
            Log("hud bars: the depth-stencil is %s (%lu): %s", DofFmtName(z.fmt), (unsigned long)z.fmt, st > 0 ? "bars are hidden behind "
                "the bodies (stencil bits 0x40 / 0x20 / 0x10)" : st < 0 ? "a stencil format not known here: tried" :
                "fewer than 8 stencil bits: the bars draw over the bodies (as v3.61)");
        g_bmStencil = st;
        g_bmStencilDev = dev;
    }
    return st != 0;
}

// the room visit's line (verbose; only when something happened), then its counts start again
static void BmRoomNote(DWORD room)
{
    int i, any = g_bmRoomView || g_bmRoomVp;
    if (room == g_bmRoom) return;
    for (i = 0; i < BM_N; ++i) any |= g_bmRoomHid[i];
    if (g_bmRoom != 0xFFFFFFFFu && any && LogQuota(&g_bmRoomQ, 200))
        LogV("hud bars: room %lu:%lX: body marks in %d frame(s); a bar hidden behind the player in %d, companion Eileen in %d, "
             "Cynthia in %d; the whole view marked in %d (the camera inside a body's box); %d frame(s) drawn in another viewport (no test)",
             g_bmRoom >> 16, g_bmRoom & 0xFFFF, g_bmRoomFrames, g_bmRoomHid[0], g_bmRoomHid[1], g_bmRoomHid[2], g_bmRoomView, g_bmRoomVp);
    g_bmRoom = room;
    g_bmRoomFrames = g_bmRoomView = g_bmRoomVp = 0;
    memset(g_bmRoomHid, 0, sizeof g_bmRoomHid);
}

// one body: its box and its threshold's depth into slot g_bmRectN (1 = added)
static int BmAddBody(const float feet[3], unsigned bit, const Viewport8 *vp, const float *eye, float p22, float p32, int *view)
{
    float c[8][3], h[4], sx[8], sy[8], d[3], len, t[3], z;
    int ok[8], i, kind;
    BmRect r;
    const float mid[3] = { feet[0], feet[1] - BM_CHEST, feet[2] };
    if (!_finite(feet[0] + feet[1] + feet[2]) || g_bmRectN >= BM_N) return 0;
    BmXf(mid, h);
    if (!(h[3] >= GV_NEAR_W)) return 0;  // the camera is inside her (a first-person view): nothing of her to mark
    d[0] = mid[0] - eye[0], d[1] = mid[1] - eye[1], d[2] = mid[2] - eye[2];
    len = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (!(len > 1.0f)) return 0;
    for (i = 0; i < 3; ++i) t[i] = mid[i] + d[i] / len * BM_BACK;  // her threshold: BM_BACK further along the eye's ray
    BmXf(t, h);
    if ((z = FqDepthZ(h[3], p22, p32)) <= 0.0f) return 0;
    BmCorners(feet, c);
    for (i = 0; i < 8; ++i) {
        float q[4];
        BmXf(c[i], q);
        ok[i] = GvScreen(q, vp, &sx[i], &sy[i]);
    }
    kind = BmBoxFrom(sx, sy, ok, 8, (float)vp->x, (float)vp->y, (float)vp->w, (float)vp->h, &r);
    if (kind == BMB_NONE) return 0;
    if (kind == BMB_VIEW) *view = 1;
    g_bmRect[g_bmRectN] = r;
    g_bmZ[g_bmRectN] = z;
    g_bmBody[g_bmRectN].wThr = h[3];
    g_bmBody[g_bmRectN].bit = bit;
    ++g_bmRectN;
    return 1;
}

// 0x4EFBCA (dof.inc DofFrameC, after Item Shine's marks): the bodies of this frame into our stencil bits
static void BmMarkFrame(void *dev)
{
    static const DWORD kEileenFn[] = { 0x44ADE0, 0x44B110, 0x44B3D0 }, kCynthiaFn[] = { 0x4ED000, 0x4ED4F0 };  // items.inc's
    static const unsigned kBits[BM_N] = { BM_BIT_PLAYER, BM_BIT_EILEEN, BM_BIT_CYNTHIA };
    const float *eye = (const float *)(0xFD5AC0 + 48);  // the camera eye (row 3), as Item Shine and the bars
    Viewport8 vp;
    float p22, p32;
    DWORD stage, room;
    int view = 0, i;
    if (!dev) return;
    if (g_bmMarked) BmClear(dev);  // (the last frame's HUD call did not clear them)
    g_bmBodyN = 0;
    if (!g_bmOn || g_bmFaults >= 3 || !g_bmWant || !g_spInstalled) return;  // (no HUD hook: nothing would clear the bits)
    if (!FxGameplay() || *(volatile DWORD *)0xFD5C20 != 0 || (!*(volatile BYTE *)0x1079C30 && !MfLive())) return;  // v3.87 M2: MfLive  // as the bars
    if (FAILED(((Viewport_t)VT(dev, VT_GETVP))(dev, &vp)) || vp.w < 16 || vp.h < 16 || !FxOnBackBuffer(dev)) return;
    if (!BmStencilOk(dev)) return;
    stage = *(volatile DWORD *)0xFD5A90;
    room = *(volatile DWORD *)0xFD5A94;
    BmRoomNote(stage << 16 | (room & 0xFFFF));
    p22 = *(volatile float *)(0x12E3ED0 + 4 * 10), p32 = *(volatile float *)(0x12E3ED0 + 4 * 14);  // KB 147 (as SpMarkFrame)
    ((void(__cdecl *)(float *))0x55BF50)(g_bmM);
    g_bmK = BmWScale(g_bmM);
    if (!(g_bmK > 0.0f) || !_finite(eye[0] + eye[1] + eye[2])) return;
    g_bmRectN = 0;
    if (stage != 1 && stage != 0x0A) {  // the player (Room 302 is first person: her own body is not in front of a bar there)
        const BYTE *model = NULL;
        int hidden = 0;
        __try {
            model = *(const BYTE *const volatile *)(0x10A0F20 + 0x1B0);  // her model object (room302.inc, fadein.inc)
            if ((ULONG_PTR)model >= 0x10000) hidden = (*(const DWORD *)(model + 0xE4) & 4) != 0;  // not drawn (0x55C650)
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            hidden = 0;
        }
        if (!hidden) BmAddBody((const float *)0x10A0F60, kBits[0], &vp, eye, p22, p32, &view);
    }
    {
        const float *f;
        if ((f = SpCompanionFeet(0xFCE6B4, kEileenFn, 3)) != NULL) BmAddBody(f, kBits[1], &vp, eye, p22, p32, &view);
        if ((f = SpCompanionFeet(0xFD5A50, kCynthiaFn, 2)) != NULL) BmAddBody(f, kBits[2], &vp, eye, p22, p32, &view);
    }
    if (!g_bmRectN) return;
    g_bmVp = vp;
    g_bmVpU[0] = vp.x, g_bmVpU[1] = vp.y, g_bmVpU[2] = vp.w, g_bmVpU[3] = vp.h;
    g_bmMarked = 1;  // (from the first stencil write on: BmEnd clears them whatever happens next)
    {
        unsigned bits[BM_N];
        for (i = 0; i < g_bmRectN; ++i) bits[i] = g_bmBody[i].bit;
        if (!BmStencilRects(dev, g_bmRect, bits, g_bmZ, g_bmRectN, 1)) {
            BmFail("could not be drawn");
            return;
        }
    }
    g_bmBodyN = g_bmRectN;
    g_bmFrame = g_fxFrame;
    ++g_bmRoomFrames;
    if (view) ++g_bmRoomView;
    if (!g_bmFramesN++)
        Log("hud bars: first body marks (stage %lu room %lu): %d body(ies) marked before the light grid (0x4EFBCA); a bar of an "
            "enemy behind them is hidden where they stand in front of it", stage, room, g_bmBodyN);
}

// the HUD call (hudbars.inc HbFrame, every frame): 1 = the marks of this frame can be used in viewport vp
static int BmReady(const Viewport8 *vp)
{
    unsigned u[4];
    if (!g_bmMarked || !g_bmBodyN || g_bmFrame != g_fxFrame) return 0;
    u[0] = vp->x, u[1] = vp->y, u[2] = vp->w, u[3] = vp->h;
    if (!FqSameVp(u, g_bmVpU)) {
        ++g_bmRoomVp;
        return 0;
    }
    return 1;
}
// a frame's hidden bars (bits: every body that hid one this frame; type / wBar: the first such bar): the room line's
// counts, the first one of the session logged. Once a frame.
static void BmNoteHidden(unsigned bits, int type, float wBar)
{
    int i, first = -1;
    if (!bits) return;
    for (i = 0; i < g_bmBodyN && i < BM_N; ++i)
        if (bits & g_bmBody[i].bit) {
            const int k = g_bmBody[i].bit == BM_BIT_PLAYER ? 0 : g_bmBody[i].bit == BM_BIT_EILEEN ? 1 : 2;
            ++g_bmRoomHid[k];
            if (first < 0) first = i;
        }
    if (first >= 0 && !g_bmHidN++)
        Log("hud bars: first bar behind a body (type %02X, its view depth %.0f; %s's threshold %.0f): hidden where the body is in "
            "front of it", type, wBar, kBmName[g_bmBody[first].bit == BM_BIT_PLAYER ? 0 : g_bmBody[first].bit == BM_BIT_EILEEN ? 1 : 2],
            g_bmBody[first].wThr);
}
// the HUD call, every frame (first in hudbars.inc HbFrame): our bits cleared
static void BmEnd(void)
{
    void *dev = DEV;
    if (!g_bmMarked || !dev) return;
    __try {
        BmClear(dev);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_bmMarked = 0, g_bmFaults = 3;
        Log("hud bars: the body marks faulted while clearing: off for this session");
    }
}
static void BmInit(void)  // hudbars.inc HbInit
{
    g_bmOn = g_iniFallback ? 1 : GetPrivateProfileIntA("ScreenEffects", "BarBodies", 1, g_iniPath) != 0;
    Log("hud bars: bars behind bodies %s ([ScreenEffects] BarBodies=%d, hidden): %s", g_bmOn ? "on" : "off", g_bmOn,
        g_bmOn ? "an enemy's bar is hidden where the player, companion Eileen or Cynthia stands in front of it (marked in the "
                 "stencil before the light grid, 0x4EFBCA), under every filter and bar look; never behind the enemy's own body" :
                 "v3.61: the enemy bars draw over everything");
}
