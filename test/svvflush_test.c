// v3.75 E2-01: the native test of SvVeinsDraw's mid-layer flush (src/svveins.inc, from the SvvDrawIUP_t typedef to
// `#undef SVV_R`, extracted by test\build_svvflush_test.cmd into out\svv_draw_extract.inc and compiled here against a
// fake device). Strips of one layer whose indices pass SVV_DI force a flush in the middle of the layer; every index handed
// to DrawIndexedPrimitiveUP must be below the vertex count handed with it (v3.74: the strip after the flush kept the old
// base, so its indices pointed past the copied vertices).
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <string.h>

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// ---- the dll's parts the extract uses (stubs)
#define VT(dev, i) ((*(void ***)(dev))[i])
#define VT_RELEASE 2
#define FXV_GETIDX 100
#define FXV_SETIDX 101
#define SPV_GETRS 102
#define SPV_SETRS 103
typedef ULONG(STDMETHODCALLTYPE *Release_t)(void *);
typedef HRESULT(STDMETHODCALLTYPE *GvGetIdx_t)(void *, void **, UINT *);
typedef HRESULT(STDMETHODCALLTYPE *GvSetIdx_t)(void *, void *, UINT);
typedef HRESULT(STDMETHODCALLTYPE *SpSetRS_t)(void *, DWORD, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpGetRS_t)(void *, DWORD, DWORD *);
typedef struct { float x, y, z, rhw; DWORD c; } GvVtx;
typedef struct { int w, h; } Viewport8;
static float FxSat(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }
static volatile LONG g_fxFrame = 7;
static int g_svZ = 1;
static float g_svMul = 1.0f;
static const Viewport8 g_vp = { 1280, 720 }, *g_svVp = &g_vp;
#define SVV_PREMUL(layer) ((layer) == 0 || (layer) == 3)
#define SVV_PV 40960
#define SVV_STR 2048
typedef struct { int first, rows, K, layer; } SvvStr;
static GvVtx g_svvPv[SVV_PV];
static SvvStr g_svvStr[SVV_STR];
static int g_svvStrN;
static LONG g_svvStamp = -1;

// ---- the fake device: DrawIndexedPrimitiveUP (73) checks every index against the vertex count
static int g_draws, g_bad, g_maxIdx, g_tris;
static HRESULT STDMETHODCALLTYPE FkDraw(void *d, DWORD type, UINT minV, UINT nV, UINT prims, const void *idx, DWORD fmt,
                                        const void *vtx, UINT stride)
{
    const WORD *ix = (const WORD *)idx;
    UINT i;
    (void)d, (void)type, (void)minV, (void)fmt, (void)vtx, (void)stride;
    ++g_draws;
    g_tris += (int)prims;
    for (i = 0; i < prims * 3; ++i) {
        if (ix[i] >= nV) ++g_bad;
        if (ix[i] > g_maxIdx) g_maxIdx = ix[i];
    }
    return 0;
}
static HRESULT STDMETHODCALLTYPE FkGetIdx(void *d, void **ib, UINT *base) { (void)d, (void)ib, (void)base; return E_FAIL; }
static HRESULT STDMETHODCALLTYPE FkSetIdx(void *d, void *ib, UINT base) { (void)d, (void)ib, (void)base; return 0; }
static HRESULT STDMETHODCALLTYPE FkGetRS(void *d, DWORD s, DWORD *v) { (void)d, (void)s; *v = 1; return 0; }
static HRESULT STDMETHODCALLTYPE FkSetRS(void *d, DWORD s, DWORD v) { (void)d, (void)s, (void)v; return 0; }
static ULONG STDMETHODCALLTYPE FkRelease(void *o) { (void)o; return 0; }

#include "out/svv_draw_extract.inc"

static void Strip(int rows, int K, int layer)
{
    SvvStr *s = &g_svvStr[g_svvStrN++];
    int i, first = g_svvStrN > 1 ? g_svvStr[g_svvStrN - 2].first + g_svvStr[g_svvStrN - 2].rows * g_svvStr[g_svvStrN - 2].K : 0;
    s->first = first, s->rows = rows, s->K = K, s->layer = layer;
    for (i = 0; i < rows * K; ++i) {
        GvVtx *v = &g_svvPv[first + i];
        v->x = (float)i, v->y = 1.0f, v->z = 0.5f, v->rhw = 1.0f, v->c = 0xFF804020u;
    }
}

int main(void)
{
    static void *vt[128];
    static void **obj;  // the device object: its first word points at the vtable
    void *dev = &obj;
    int i, drawn, quads;
    obj = vt;
    vt[VT_RELEASE] = (void *)FkRelease, vt[73] = (void *)FkDraw, vt[FXV_GETIDX] = (void *)FkGetIdx, vt[FXV_SETIDX] = (void *)FkSetIdx;
    vt[SPV_GETRS] = (void *)FkGetRS, vt[SPV_SETRS] = (void *)FkSetRS;
    // 1. one layer whose indices pass SVV_DI (12288): 30 x 28 strips (840 vertices, 4698 indices each); the third flushes
    g_svvStrN = 0;
    for (i = 0; i < 5; ++i) Strip(30, 28, 0);
    g_svvStamp = g_fxFrame;
    g_draws = g_bad = g_maxIdx = g_tris = 0;
    drawn = SvVeinsDraw(dev);
    quads = 5 * 29 * 27;
    CHECK(g_draws >= 2, "the layer flushed in the middle (%d draws)", g_draws);
    CHECK(g_tris == quads * 2 && drawn == g_tris, "every triangle drawn once (%d of %d, returned %d)", g_tris, quads * 2, drawn);
    CHECK(g_bad == 0, "E2-01: %d index(es) at or past the vertex count after a mid-layer flush (largest %d)", g_bad, g_maxIdx);
    // 2. a vertex-count flush (SVV_DV 4096): 100 x 2 strips (200 vertices, 594 indices), 25 of them in one layer
    g_svvStrN = 0;
    for (i = 0; i < 25; ++i) Strip(100, 2, 1);
    g_draws = g_bad = g_maxIdx = g_tris = 0;
    drawn = SvVeinsDraw(dev);
    CHECK(g_draws >= 2 && g_bad == 0 && g_tris == 25 * 99 * 2, "vertex flush: %d draws, %d bad index(es), %d triangles", g_draws, g_bad, g_tris);
    // 3. a strip whose indices alone pass SVV_DI (60 x 60: 3600 vertices, 20886 indices) is skipped, its neighbours drawn
    g_svvStrN = 0;
    Strip(30, 28, 0), Strip(60, 60, 0), Strip(30, 28, 0);
    g_draws = g_bad = g_maxIdx = g_tris = 0;
    drawn = SvVeinsDraw(dev);
    CHECK(g_bad == 0 && g_tris == 2 * 29 * 27 * 2, "an over-long strip skipped: %d bad index(es), %d triangles", g_bad, g_tris);
    printf("svvflush_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
