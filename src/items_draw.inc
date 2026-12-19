// ================================================================ v3.3 [Items] Sparkle: drawing (items.inc uses it)
//
// A small additive star drawn with the game's own IDirect3DDevice8 ([0x6E7D94]) as pre-transformed quads (XYZRHW,
// DIFFUSE, TEX1 = FVF 0x144) after the world, with our own 64x64 A8R8G8B8 texture in the managed pool (made once per
// device, so it survives Reset). Every state it touches is read first and put back, the vertex and pixel shaders too.
// D3D8 vtable indices (d3d8.h order): CreateTexture 20, GetViewport 41, SetRenderState 50, GetRenderState 51,
// GetTexture 60, SetTexture 61, GetTextureStageState 62, SetTextureStageState 63, DrawPrimitiveUP 72,
// SetVertexShader 76, GetVertexShader 77, SetStreamSource 83, GetStreamSource 84, SetPixelShader 88, GetPixelShader 89;
// texture LockRect 16, UnlockRect 17. (v3.3.1: v3.3.0 called 84 / 85 as the pixel shader pair; 85 is SetIndices, and
// handing it a stack address corrupted the game's vertex buffers: the user's crash at 0x415F0B, a Lock on a freed VB.)
// DrawPrimitiveUP sets stream 0 to NULL (D3D8), so the game's stream 0 is read first and put back too.

#include "shtheme_sim.h"  // v3.81 V2: Item Shine's looks under Infrared Vision and Memo Sketch (ShtColour)

typedef struct { float x, y, z, size, alpha, spin; } SpPt;  // centre in render-target pixels, depth 0..1, size in
                                                             // pixels, alpha 0..1

typedef HRESULT(STDMETHODCALLTYPE *SpCreateTex_t)(void *, UINT, UINT, UINT, DWORD, DWORD, DWORD, void **);
typedef HRESULT(STDMETHODCALLTYPE *SpLock_t)(void *, UINT, void *, const RECT *, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpUnlock_t)(void *, UINT);
typedef HRESULT(STDMETHODCALLTYPE *SpSetRS_t)(void *, DWORD, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpGetRS_t)(void *, DWORD, DWORD *);
typedef HRESULT(STDMETHODCALLTYPE *SpGetTex_t)(void *, DWORD, void **);
typedef HRESULT(STDMETHODCALLTYPE *SpSetTex_t)(void *, DWORD, void *);
typedef HRESULT(STDMETHODCALLTYPE *SpSetTSS_t)(void *, DWORD, DWORD, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpGetTSS_t)(void *, DWORD, DWORD, DWORD *);
typedef HRESULT(STDMETHODCALLTYPE *SpDrawUP_t)(void *, DWORD, UINT, const void *, UINT);
typedef HRESULT(STDMETHODCALLTYPE *SpSetDW_t)(void *, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpGetDW_t)(void *, DWORD *);
typedef HRESULT(STDMETHODCALLTYPE *SpGetStream_t)(void *, UINT, void **, UINT *);
typedef HRESULT(STDMETHODCALLTYPE *SpSetStream_t)(void *, UINT, void *, UINT);

enum { SPV_CREATETEX = 20, SPV_GETVP = 41, SPV_SETRS = 50, SPV_GETRS = 51, SPV_GETTEX = 60, SPV_SETTEX = 61,
       SPV_GETTSS = 62, SPV_SETTSS = 63, SPV_DRAWUP = 72, SPV_SETVS = 76, SPV_GETVS = 77, SPV_SETSTREAM = 83, SPV_GETSTREAM = 84,
       SPV_SETPS = 88, SPV_GETPS = 89 };

static void *g_spTex, *g_spTexDev;  // our texture and the device it belongs to
static int g_spTexFailed;

#define SP_TEX 64
// The picture: a soft round glow plus a four-point star (long thin rays on the axes, short ones on the diagonals),
// white, the shape in alpha (premultiplied into the colour too, since the blend is additive: ONE, ONE).
static int SparkleMakeTex(void *dev)
{
    struct { int pitch; BYTE *bits; } lr;
    void *tex = NULL;
    int x, y;
    if (FAILED(((SpCreateTex_t)VT(dev, SPV_CREATETEX))(dev, SP_TEX, SP_TEX, 1, 0, 21 /*A8R8G8B8*/, 1 /*MANAGED*/, &tex)) || !tex)
        return 0;
    if (FAILED(((SpLock_t)VT(tex, 16))(tex, 0, &lr, NULL, 0))) {
        ((Release_t)VT(tex, VT_RELEASE))(tex);
        return 0;
    }
    for (y = 0; y < SP_TEX; ++y) {
        DWORD *row = (DWORD *)(lr.bits + y * lr.pitch);
        for (x = 0; x < SP_TEX; ++x) {
            const float u = (x + 0.5f) / (SP_TEX * 0.5f) - 1.0f, v = (y + 0.5f) / (SP_TEX * 0.5f) - 1.0f;
            const float r = sqrtf(u * u + v * v);
            const float au = fabsf(u), av = fabsf(v);
            const float d1 = fabsf(u - v) * 0.70710678f, d2 = fabsf(u + v) * 0.70710678f;  // distance to the diagonals
            float a = 0.0f, ray;
            // glow: bright core, soft halo
            a += expf(-r * r * 60.0f) * 1.0f + expf(-r * r * 9.0f) * 0.35f;
            // axis rays: thin, fading towards the edge
            ray = expf(-av * av * 900.0f) * (1.0f - au) + expf(-au * au * 900.0f) * (1.0f - av);
            if (ray > 0.0f) a += ray * 0.9f;
            // diagonal rays: thinner and half as long
            ray = expf(-d1 * d1 * 1400.0f) + expf(-d2 * d2 * 1400.0f);
            if (r < 0.5f) a += ray * (1.0f - r * 2.0f) * 0.55f;
            if (r > 0.98f) a = 0.0f;
            if (a > 1.0f) a = 1.0f;
            {
                const DWORD c = (DWORD)(a * 255.0f + 0.5f);
                row[x] = c << 24 | c << 16 | c << 8 | c;
            }
        }
    }
    ((SpUnlock_t)VT(tex, 17))(tex, 0);
    g_spTex = tex;
    g_spTexDev = dev;
    return 1;
}

typedef struct { float x, y, z, rhw; DWORD c; float u, v; } SpVtx;

// Draws the points on the current render target, inside the game's scene (between its BeginScene and EndScene).
// v3.81 V2: look / pass (shtheme_sim.h) give the colour: pass 0 additive (ONE, ONE; the stock look's warm tint as v3.80),
// pass 1 Memo Sketch's ink (SRCALPHA, INVSRCALPHA: the ink colour, each point's alpha in the alpha byte).
// v3.3.2: depth = 1 tests each point against the game's depth buffer (ZENABLE on, LESSEQUAL, no writes), so Eileen,
// enemies and props in front hide it pixel by pixel.
// v3.60 FQ360: stencil = 1 draws only where SparkleStencilPass marked the stencil bit SP_STENCIL_BIT this frame (the
// items whose collision ray was blocked but whose point the scene's own depth shows: items.inc SpMarkFrame).
#define SP_STENCIL_BIT 0x80u  // v3.60 FQ360: one of DoF's top four bits (dof.inc DOF_STENCIL_MASK): DoF clears them before ours
static const DWORD kSpStRs[] = { 52 /*STENCILENABLE*/, 53 /*STENCILFAIL*/, 54 /*STENCILZFAIL*/, 55 /*STENCILPASS*/,
                                 56 /*STENCILFUNC*/, 57 /*STENCILREF*/, 58 /*STENCILMASK*/, 59 /*STENCILWRITEMASK*/ };  // v3.60 FQ360
#define SP_ST_N ((int)(sizeof kSpStRs / sizeof kSpStRs[0]))
static void SparkleDrawList(const SpPt *pts, int n, int look, int pass, int depth, int stencil)  // v3.60 FQ360: + stencil; v3.81 V2: look, pass (was tint)
{
    // v3.60 FQ360: the stencil test (EQUAL on our bit, no writes); read first and put back (after the list's own states)
    const DWORD kStSet[SP_ST_N] = { 1, 1 /*KEEP*/, 1, 1, 3 /*EQUAL*/, SP_STENCIL_BIT, SP_STENCIL_BIT, 0 };
    DWORD st[SP_ST_N];
    static const DWORD kRs[] = { 7 /*ZENABLE*/, 14 /*ZWRITEENABLE*/, 15 /*ALPHATESTENABLE*/, 19 /*SRCBLEND*/,
                                 20 /*DESTBLEND*/, 22 /*CULLMODE*/, 27 /*ALPHABLENDENABLE*/, 28 /*FOGENABLE*/,
                                 52 /*STENCILENABLE*/, 137 /*LIGHTING*/, 168 /*COLORWRITEENABLE*/, 171 /*BLENDOP*/,
                                 23 /*ZFUNC*/ };
    DWORD kRsSet[] = { 0, 0, 0, 2 /*ONE*/, 2 /*ONE*/, 1 /*NONE*/, 1, 0, 0, 0, 0xF, 1 /*ADD*/, 4 /*LESSEQUAL*/ };
    static const DWORD kTss[][2] = { { 0, 1 }, { 0, 2 }, { 0, 3 }, { 0, 4 }, { 0, 5 }, { 0, 6 }, { 0, 11 }, { 0, 13 },
                                     { 0, 14 }, { 0, 16 }, { 0, 17 }, { 0, 18 }, { 0, 24 }, { 1, 1 }, { 1, 4 } };
    static const DWORD kTssSet[] = { 4 /*MODULATE*/, 2 /*TEXTURE*/, 0 /*DIFFUSE*/, 4 /*MODULATE*/, 2, 0, 0, 3 /*CLAMP*/,
                                     3, 2 /*LINEAR*/, 2, 0 /*NONE*/, 0, 1 /*DISABLE*/, 1 };
    DWORD rs[sizeof kRs / sizeof kRs[0]], tss[sizeof kTssSet / sizeof kTssSet[0]], vs = 0, ps = 0;
    void *dev = DEV, *oldTex = NULL, *oldVb = NULL;
    UINT oldStride = 0;
    SpVtx v[6 * 16];
    int i, k, m;
    if (!dev || n <= 0) return;
    kRsSet[0] = depth ? 1 : 0;  // ZENABLE (D3DZB_TRUE)
    if (pass) kRsSet[3] = 5 /*SRCALPHA*/, kRsSet[4] = 6 /*INVSRCALPHA*/;  // v3.81 V2: the ink pass
    if (dev != g_spTexDev) {  // a new device: the old texture went with it (not released: it was the old device's)
        g_spTex = NULL;
        g_spTexDev = NULL;
        if (g_spTexFailed > 3) return;
        if (!SparkleMakeTex(dev)) {
            if (++g_spTexFailed == 1) Log("items: the shine texture could not be made; no item shine");
            return;
        }
    }
    for (i = 0; i < (int)(sizeof kRs / sizeof kRs[0]); ++i) ((SpGetRS_t)VT(dev, SPV_GETRS))(dev, kRs[i], &rs[i]);
    for (i = 0; i < (int)(sizeof kTssSet / sizeof kTssSet[0]); ++i)
        ((SpGetTSS_t)VT(dev, SPV_GETTSS))(dev, kTss[i][0], kTss[i][1], &tss[i]);
    ((SpGetDW_t)VT(dev, SPV_GETVS))(dev, &vs);
    ((SpGetDW_t)VT(dev, SPV_GETPS))(dev, &ps);
    ((SpGetTex_t)VT(dev, SPV_GETTEX))(dev, 0, &oldTex);  // AddRef'd
    if (FAILED(((SpGetStream_t)VT(dev, SPV_GETSTREAM))(dev, 0, &oldVb, &oldStride))) oldVb = NULL;  // AddRef'd

    if (stencil)  // v3.60 FQ360
        for (i = 0; i < SP_ST_N; ++i) ((SpGetRS_t)VT(dev, SPV_GETRS))(dev, kSpStRs[i], &st[i]);
    for (i = 0; i < (int)(sizeof kRs / sizeof kRs[0]); ++i) ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, kRs[i], kRsSet[i]);
    if (stencil)  // v3.60 FQ360 (after kRs: its STENCILENABLE 0 is overridden)
        for (i = 0; i < SP_ST_N; ++i) ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, kSpStRs[i], kStSet[i]);
    for (i = 0; i < (int)(sizeof kTssSet / sizeof kTssSet[0]); ++i)
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, kTss[i][0], kTss[i][1], kTssSet[i]);
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);  // FVF XYZRHW | DIFFUSE | TEX1
    ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, g_spTex);

    for (i = 0; i < n; i += 16) {
        const int cnt = n - i < 16 ? n - i : 16;
        for (k = 0; k < cnt; ++k) {
            const SpPt *p = &pts[i + k];
            const float h = p->size * 0.5f, cs = cosf(p->spin) * h, sn = sinf(p->spin) * h;
            const DWORD c = ShtColour(look, pass, p->alpha);  // v3.81 V2 (additive: the colour carries the strength, as v3.80)
            SpVtx q[4];
            for (m = 0; m < 4; ++m) {
                const float cx = (m == 1 || m == 2) ? 1.0f : -1.0f, cy = (m >= 2) ? 1.0f : -1.0f;
                q[m].x = p->x + cx * cs - cy * sn - 0.5f;
                q[m].y = p->y + cx * sn + cy * cs - 0.5f;
                q[m].z = depth ? p->z : 0.0f;
                q[m].rhw = 1.0f;
                q[m].c = c;
                q[m].u = cx > 0.0f ? 1.0f : 0.0f;
                q[m].v = cy > 0.0f ? 1.0f : 0.0f;
            }
            v[k * 6 + 0] = q[0];
            v[k * 6 + 1] = q[1];
            v[k * 6 + 2] = q[2];
            v[k * 6 + 3] = q[0];
            v[k * 6 + 4] = q[2];
            v[k * 6 + 5] = q[3];
        }
        ((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, (UINT)(cnt * 2), v, sizeof(SpVtx));
    }

    ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, oldTex);
    if (oldVb) {
        ((SpSetStream_t)VT(dev, SPV_SETSTREAM))(dev, 0, oldVb, oldStride);
        ((Release_t)VT(oldVb, VT_RELEASE))(oldVb);
    }
    if (oldTex) ((Release_t)VT(oldTex, VT_RELEASE))(oldTex);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, vs);
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, ps);
    for (i = 0; i < (int)(sizeof kTssSet / sizeof kTssSet[0]); ++i)
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, kTss[i][0], kTss[i][1], tss[i]);
    if (stencil)  // v3.60 FQ360: before kRs (whose STENCILENABLE then goes back last)
        for (i = SP_ST_N - 1; i >= 0; --i) ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, kSpStRs[i], st[i]);
    for (i = 0; i < (int)(sizeof kRs / sizeof kRs[0]); ++i) ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, kRs[i], rs[i]);
}

// v3.60 FQ360: Item Shine's see-through marks (items.inc SpMarkFrame at 0x4EFBCA, SpMarkEnd at the HUD call). mode 1: each
// square (centre x / y, side size, its top edge's depth z, its bottom edge's depth in alpha: SpPt) is drawn with no colour and no depth write, depth test GREATEREQUAL
// against the scene (the 3D pass stores z = P22 + P32 / w, near 1: KB 147), setting SP_STENCIL_BIT where it passes; mode 0:
// that bit cleared over the viewport vp (no depth test). Every state touched is read first and put back. 1 = all drawn.
static int SparkleStencilPass(const SpPt *pts, int n, const Viewport8 *vp, int mode)
{
    static const DWORD kRs[] = { 7 /*ZENABLE*/, 14 /*ZWRITEENABLE*/, 15 /*ALPHATESTENABLE*/, 22 /*CULLMODE*/, 23 /*ZFUNC*/,
                                 27 /*ALPHABLENDENABLE*/, 28 /*FOGENABLE*/, 137 /*LIGHTING*/, 168 /*COLORWRITEENABLE*/,
                                 52, 53, 54, 55, 56, 57, 58, 59 /*the stencil: kSpStRs*/ };
    const DWORD kSet[] = { mode ? 1u : 0u, 0, 0, 1 /*NONE*/, 7 /*GREATEREQUAL*/, 0, 0, 0, 0,
                           1, 1 /*KEEP*/, 1 /*KEEP*/, mode ? 3u /*REPLACE*/ : 2u /*ZERO*/, 8 /*ALWAYS*/, SP_STENCIL_BIT, 0xFF,
                           SP_STENCIL_BIT };
    static const DWORD kTss[][2] = { { 0, 1 }, { 0, 2 }, { 0, 4 }, { 0, 5 }, { 1, 1 }, { 1, 4 } };
    static const DWORD kTssSet[] = { 2 /*SELECTARG1*/, 0 /*DIFFUSE*/, 2, 0, 1 /*DISABLE*/, 1 };
    DWORD rs[sizeof kRs / sizeof kRs[0]], tss[sizeof kTssSet / sizeof kTssSet[0]], vs = 0, ps = 0;
    void *dev = DEV, *oldTex = NULL, *oldVb = NULL;
    UINT oldStride = 0;
    SpVtx v[6 * 16];
    int i, k, m, ok = 1;
    const int total = mode ? n : 1;
    if (!dev || !vp || (mode && n <= 0)) return mode ? 0 : 1;
    for (i = 0; i < (int)(sizeof kRs / sizeof kRs[0]); ++i)
        if (FAILED(((SpGetRS_t)VT(dev, SPV_GETRS))(dev, kRs[i], &rs[i]))) return 0;  // (nothing set yet)
    for (i = 0; i < (int)(sizeof kTssSet / sizeof kTssSet[0]); ++i)
        ((SpGetTSS_t)VT(dev, SPV_GETTSS))(dev, kTss[i][0], kTss[i][1], &tss[i]);
    ((SpGetDW_t)VT(dev, SPV_GETVS))(dev, &vs);
    ((SpGetDW_t)VT(dev, SPV_GETPS))(dev, &ps);
    ((SpGetTex_t)VT(dev, SPV_GETTEX))(dev, 0, &oldTex);  // AddRef'd
    if (FAILED(((SpGetStream_t)VT(dev, SPV_GETSTREAM))(dev, 0, &oldVb, &oldStride))) oldVb = NULL;  // AddRef'd
    for (i = 0; i < (int)(sizeof kRs / sizeof kRs[0]); ++i) ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, kRs[i], kSet[i]);
    for (i = 0; i < (int)(sizeof kTssSet / sizeof kTssSet[0]); ++i)
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, kTss[i][0], kTss[i][1], kTssSet[i]);
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);  // FVF XYZRHW | DIFFUSE | TEX1 (no texture: the diffuse, not written)
    ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, NULL);
    for (i = 0; i < total; i += 16) {
        const int cnt = total - i < 16 ? total - i : 16;
        for (k = 0; k < cnt; ++k) {
            float x0, y0, x1, y1, z, zb;
            SpVtx q[4];
            if (mode) {
                const SpPt *p = &pts[i + k];
                const float h = p->size * 0.5f;
                x0 = p->x - h - 0.5f, y0 = p->y - h - 0.5f, x1 = p->x + h - 0.5f, y1 = p->y + h - 0.5f, z = p->z;
                zb = p->alpha > p->z && p->alpha < 1.0f ? p->alpha : p->z;  // the bottom edge's depth (the floor under the glow)
            } else {
                x0 = (float)vp->x - 0.5f, y0 = (float)vp->y - 0.5f, x1 = (float)(vp->x + vp->w) - 0.5f, y1 = (float)(vp->y + vp->h) - 0.5f;
                z = zb = 0.0f;
            }
            for (m = 0; m < 4; ++m) {
                q[m].x = m == 1 || m == 2 ? x1 : x0;
                q[m].y = m >= 2 ? y1 : y0;
                q[m].z = m >= 2 ? zb : z;  // (the top edge at the item's depth, the bottom edge at the floor's under it)
                q[m].rhw = 1.0f;
                q[m].c = 0;
                q[m].u = q[m].v = 0.0f;
            }
            v[k * 6 + 0] = q[0], v[k * 6 + 1] = q[1], v[k * 6 + 2] = q[2];
            v[k * 6 + 3] = q[0], v[k * 6 + 4] = q[2], v[k * 6 + 5] = q[3];
        }
        if (FAILED(((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, (UINT)(cnt * 2), v, sizeof(SpVtx)))) ok = 0;
    }
    ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, oldTex);
    if (oldVb) {
        ((SpSetStream_t)VT(dev, SPV_SETSTREAM))(dev, 0, oldVb, oldStride);
        ((Release_t)VT(oldVb, VT_RELEASE))(oldVb);
    }
    if (oldTex) ((Release_t)VT(oldTex, VT_RELEASE))(oldTex);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, vs);
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, ps);
    for (i = 0; i < (int)(sizeof kTssSet / sizeof kTssSet[0]); ++i)
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, kTss[i][0], kTss[i][1], tss[i]);
    for (i = (int)(sizeof kRs / sizeof kRs[0]) - 1; i >= 0; --i) ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, kRs[i], rs[i]);
    return ok;
}
