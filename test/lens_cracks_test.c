// v3.93 CRACKS native test: src/lens_cracks_sim.h and the real draw code of src/lens_cracks.inc over a recording device.
// Proves: the same picture at 30 / 60 / 120 / 180 fps and with uneven frames; the budget (quads, draws, copies, milliseconds of
// the first use) over many networks, screen shapes and sizes; nothing at full health; growth, healing, the heart's answer to
// hurt and run; the middle of the screen stays clear; no NaN; reset; each filter's passes; a failed copy or texture.
// `lens_cracks_test dump <file> <secs> <hurt> <run> <strength> [w h filter seed]` writes the triangles that reach the device
// (after `secs` seconds) for the draft renderer (staging/v393in/drafts/fx_core.py).
// Build: test\build_lens_cracks_test.cmd
#define WIN32_LEAN_AND_MEAN
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <float.h>

// ---- the contract (BRIEF_BUILD.md; lens_sim.h has it in the mod)
enum { LENS_OFF, LENS_RAIN, LENS_FROST, LENS_BREATH, LENS_CRACKS, LENS_N };
typedef struct {
    float dt, secs, hurt, run, strength;
    int filter, preview;
    float w, h, unit;
} LensDrive;
typedef struct {
    int (*ready)(void *dev);
    void (*reset)(int preview);
    void (*step)(const LensDrive *d);
    void (*draw)(void *dev, const LensDrive *d);
    void (*over)(void *dev, const LensDrive *d);
} LensFx;
static void *LensTexture(void *dev, int slot, int w, int h, const DWORD *argb);
static int LensRecopy(void *dev);

// ---- what lens_cracks.inc uses of the mod (same text as items_draw.inc, screenfx.inc, rain.inc)
#define VT(dev, i) ((*(void ***)(dev))[i])
typedef HRESULT(STDMETHODCALLTYPE *SpSetRS_t)(void *, DWORD, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpSetTex_t)(void *, DWORD, void *);
typedef HRESULT(STDMETHODCALLTYPE *SpSetTSS_t)(void *, DWORD, DWORD, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpDrawUP_t)(void *, DWORD, UINT, const void *, UINT);
typedef HRESULT(STDMETHODCALLTYPE *SpSetDW_t)(void *, DWORD);
enum { SPV_SETRS = 50, SPV_SETTEX = 61, SPV_SETTSS = 63, SPV_DRAWUP = 72, SPV_SETVS = 76, SPV_SETPS = 88 };
enum { FXF_NONE, FXF_CRT, FXF_VIVID, FXF_SEPIA, FXF_OLDFILM, FXF_NV, FXF_NVMONO, FXF_THERMAL, FXF_GHOST, FXF_VIGNETTE, FXF_REDREM, FXF_IRFILM, FXF_RUST, FXF_SKETCH };
typedef struct { float x, y, z, rhw; DWORD c; float u, v; } SpVtx;
typedef struct { float x, y, z, rhw; DWORD c; float u0, v0, u1, v1; } RnV2;
#define RN_VMAX 3072
static RnV2 g_rnV2[RN_VMAX];
static SpVtx g_rnV1[RN_VMAX];
static int g_rnN2, g_rnN1, g_rnDraws;
static float g_rnTw, g_rnTh;
static int g_logs;
static void Log(const char *f, ...) { va_list a; va_start(a, f); printf("  log: "); vprintf(f, a); printf("\n"); va_end(a); ++g_logs; }
static void RnFlush2(void *dev)
{
    if (g_rnN2 >= 3) ((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4, (UINT)(g_rnN2 / 3), g_rnV2, sizeof(RnV2)), ++g_rnDraws;
    g_rnN2 = 0;
}
static void RnFlush1(void *dev)
{
    if (g_rnN1 >= 3) ((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4, (UINT)(g_rnN1 / 3), g_rnV1, sizeof(SpVtx)), ++g_rnDraws;
    g_rnN1 = 0;
}
static void RnPush2(void *dev, const float x[4], const float y[4], const float u0[4], const float v0[4], const float u1[4], const float v1[4], DWORD c)
{
    static const int kIdx[6] = { 0, 1, 2, 1, 3, 2 };
    int i;
    if (g_rnN2 + 6 > RN_VMAX) RnFlush2(dev);
    for (i = 0; i < 6; ++i) {
        RnV2 *o = &g_rnV2[g_rnN2++];
        const int k = kIdx[i];
        o->x = x[k] - 0.5f, o->y = y[k] - 0.5f, o->z = 0.0f, o->rhw = 1.0f, o->c = c;
        o->u0 = u0[k], o->v0 = v0[k], o->u1 = u1[k], o->v1 = v1[k];
    }
}
static void RnPush1(void *dev, const float x[4], const float y[4], const float u[4], const float v[4], DWORD c)
{
    static const int kIdx[6] = { 0, 1, 2, 1, 3, 2 };
    int i;
    if (g_rnN1 + 6 > RN_VMAX) RnFlush1(dev);
    for (i = 0; i < 6; ++i) {
        SpVtx *o = &g_rnV1[g_rnN1++];
        const int k = kIdx[i];
        o->x = x[k] - 0.5f, o->y = y[k] - 0.5f, o->z = 0.0f, o->rhw = 1.0f, o->c = c;
        o->u = u[k], o->v = v[k];
    }
}
static void FxOverlayStates(void *dev)
{
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 27, 1);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 19, 9);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 20, 3);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1, 12);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2, 2);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 3, 0);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4, 2);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5, 2);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 1, 1, 1);
}
static void FxSampler(void *dev, void *tex, int wrap, int point)
{
    ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, tex);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 13, wrap ? 1 : 3);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 14, wrap ? 1 : 3);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 16, point ? 1 : 2);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 17, point ? 1 : 2);
}
static void *g_frameTex;  // stands for *(void **)0x13DC3A0
#define CK_FRAMECOPY (&g_frameTex)
#include "../src/lens_cracks.inc"

// ---------------------------------------------------------------- the recording device
static struct { void **vt; } g_dev;
static void *g_vt[128];
static DWORD g_rs[256], g_tss[3][32], g_vs, g_ps;
static void *g_tex[4];
static int g_frameId, g_atlasId;  // their addresses are the texture handles
static int g_quads, g_draws, g_copies, g_badState, g_badVtx, g_inBox, g_texFail, g_copyFail, g_after, g_kinds[4];
static unsigned g_hash;
static float g_aw, g_u, g_boxW = 160.0f;
static FILE *g_dump;
static int g_fail;
static void Check(int ok, const char *f, ...)
{
    va_list a;
    va_start(a, f);
    printf(ok ? "ok    " : "FAIL  ");
    vprintf(f, a);
    printf("\n");
    va_end(a);
    if (!ok) ++g_fail;
}
static HRESULT STDMETHODCALLTYPE MSetRS(void *d, DWORD s, DWORD v) { (void)d; if (s < 256) g_rs[s] = v; return 0; }
static HRESULT STDMETHODCALLTYPE MSetTex(void *d, DWORD s, void *t) { (void)d; if (s < 4) g_tex[s] = t; return 0; }
static HRESULT STDMETHODCALLTYPE MSetTSS(void *d, DWORD n, DWORD s, DWORD v) { (void)d; if (n < 3 && s < 32) g_tss[n][s] = v; return 0; }
static HRESULT STDMETHODCALLTYPE MSetVS(void *d, DWORD v) { (void)d; g_vs = v; return 0; }
static HRESULT STDMETHODCALLTYPE MSetPS(void *d, DWORD v) { (void)d; g_ps = v; return 0; }
static HRESULT STDMETHODCALLTYPE MDraw(void *d, DWORD prim, UINT n, const void *p, UINT stride)
{
    int kind = -1, i;
    (void)d;
    ++g_draws, g_quads += (int)n / 2;
    if (prim != 4 || n > 1024 || g_ps || g_rs[27] != 1) ++g_badState;
    if (g_vs == 0x244 && stride == sizeof(RnV2) && g_rs[19] == 5 && g_rs[20] == 6 && g_tex[0] == &g_frameId && g_tex[1] == &g_atlasId && g_tss[0][1] == 4 &&
        g_tss[0][4] == 2 && g_tss[0][5] == 0 && g_tss[1][1] == 2 && g_tss[1][2] == 1 && g_tss[1][4] == 4 && g_tss[1][5] == 2 && g_tss[1][6] == 1 && g_tss[1][11] == 1 &&
        g_tss[2][1] == 1 && g_tss[0][13] == 3) kind = 0;
    else if (g_vs == 0x144 && stride == sizeof(SpVtx) && g_tex[0] == &g_atlasId && g_tss[1][1] == 1 && g_tss[0][14] == 1) {
        if (g_rs[19] == 9 && g_rs[20] == 3 && g_tss[0][1] == 12) kind = 1;
        else if (g_rs[19] == 2 && g_rs[20] == 2 && g_tss[0][1] == 4) kind = g_after ? 3 : 2;
    }
    if (kind < 0) ++g_badState, kind = 0;
    ++g_kinds[kind];
    if (g_dump) { int hd[2]; hd[0] = kind, hd[1] = (int)n * 3; fwrite(hd, 4, 2, g_dump); }
    for (i = 0; i < (int)n * 3; ++i) {
        const float *v = (const float *)((const BYTE *)p + (size_t)i * stride);
        const int nf = stride == sizeof(RnV2) ? 9 : 7;
        float o[7] = { 0 };
        int k;
        for (k = 0; k < nf; ++k) if (k != 4 && !_finite(v[k])) ++g_badVtx;
        if (v[0] < -300.0f * g_u || v[0] > (g_aw + 300.0f) * g_u || v[1] < -300.0f * g_u || v[1] > 1020.0f * g_u) ++g_badVtx;
        if (kind != 0 && fabsf(v[0] / g_u - 0.5f * g_aw) < g_boxW && v[1] / g_u > 110.0f && v[1] / g_u < 640.0f) ++g_inBox;
        for (k = 0; k < (int)stride / 4; ++k) g_hash = (g_hash ^ ((const unsigned *)v)[k]) * 16777619u;
        o[0] = v[0], o[1] = v[1];
        memcpy(&o[2], &v[4], 4);
        for (k = 5; k < nf; ++k) o[k - 2] = v[k];
        if (g_dump) fwrite(o, 4, 7, g_dump);
    }
    return 0;
}
static void *LensTexture(void *dev, int slot, int w, int h, const DWORD *argb)
{
    (void)dev;
    if (slot < 0 || slot > 5 || w != CK_ATLAS_W || h != CK_ATLAS_H || !argb) ++g_badState;
    return g_texFail ? NULL : (void *)&g_atlasId;
}
static int LensRecopy(void *dev)
{
    RnFlush2(dev), RnFlush1(dev);
    ++g_copies;
    return !g_copyFail;
}
static double Ms(void)
{
    LARGE_INTEGER c, f;
    QueryPerformanceCounter(&c), QueryPerformanceFrequency(&f);
    return 1000.0 * (double)c.QuadPart / (double)f.QuadPart;
}
static LensDrive Drive(float w, float h, float hurt, float run, float strength, int filter)
{
    LensDrive d;
    memset(&d, 0, sizeof d);
    d.dt = 1.0f / 60.0f, d.hurt = hurt, d.run = run, d.strength = strength, d.filter = filter, d.w = w, d.h = h, d.unit = h / 720.0f;
    return d;
}
static void Frame(const LensDrive *d)  // what the host does each frame
{
    g_quads = g_draws = g_copies = g_badVtx = g_inBox = g_after = 0, g_hash = 2166136261u;
    memset(g_kinds, 0, sizeof g_kinds);
    g_u = d->unit, g_aw = d->w / d->unit;
    g_rnTw = d->w, g_rnTh = d->h;
    if (!kLensCracks.ready(&g_dev)) return;
    kLensCracks.draw(&g_dev, d);
    g_after = 1;
    if (d->filter == FXF_THERMAL && kLensCracks.over) kLensCracks.over(&g_dev, d);
}
static void Run(LensDrive d, float secs, unsigned seed)
{
    int i;
    CkReset(&g_ck[0], seed);
    for (i = 0; i < (int)(secs * 60.0f + 0.5f); ++i) kLensCracks.step(&d);
}
// the same play at another frame rate: hurt / run change at 3 s and 7 s (frame boundaries of every sequence)
static void Play(int kind, double upto, CkState *out)
{
    static const double kCut[4] = { 3.0, 7.0, 11.0, 1e9 };
    static const float kHurt[4] = { 0.8f, 0.35f, 1.0f, 0.0f }, kRun[4] = { 0.0f, 1.0f, 0.4f, 0.0f };
    static const int kFps[4] = { 30, 60, 120, 180 };
    LensDrive d = Drive(1280, 720, 0, 0, 1, 0);
    double t = 0.0;
    int c = 0, n = 0;
    CkReset(&g_ck[0], 77u);
    while (t < upto - 1e-9) {
        double e = kind < 4 ? (double)(n + 1) / kFps[kind] : t + 0.004 + 0.05 * CkRnd((CkU32)n * 31u + 5u);
        ++n;
        if (e > kCut[c] - 1e-7) e = kCut[c];
        if (e > upto) e = upto;
        d.dt = (float)(e - t), d.hurt = kHurt[c], d.run = kRun[c];
        kLensCracks.step(&d);
        t = e;
        if (t >= kCut[c]) ++c;
    }
    *out = g_ck[0];
}
static int Same(const CkState *a, const CkState *b)
{
    return a->step == b->step && a->g == b->g && a->beat == b->beat && a->npt == b->npt && !memcmp(a->pt, b->pt, sizeof a->pt) && !memcmp(a->dx, b->dx, sizeof a->dx) &&
           !memcmp(a->dy, b->dy, sizeof a->dy);
}
static CkState g_ref, g_got;
static float g_sink;
static void Sink(void *ctx, const CkQuad *q) { (void)ctx; g_sink += q->x[0] + q->c[3]; }

int main(int argc, char **argv)
{
    int i, j;
    for (i = 0; i < 128; ++i) g_vt[i] = NULL;
    g_vt[SPV_SETRS] = (void *)MSetRS, g_vt[SPV_SETTEX] = (void *)MSetTex, g_vt[SPV_SETTSS] = (void *)MSetTSS, g_vt[SPV_DRAWUP] = (void *)MDraw;
    g_vt[SPV_SETVS] = (void *)MSetVS, g_vt[SPV_SETPS] = (void *)MSetPS;
    g_dev.vt = g_vt, g_frameTex = &g_frameId;
    if (argc >= 7 && !strcmp(argv[1], "dump")) {
        const float secs = (float)atof(argv[3]);
        const float w = argc > 8 ? (float)atof(argv[7]) : 1280.0f, h = argc > 8 ? (float)atof(argv[8]) : 720.0f;
        LensDrive d = Drive(w, h, (float)atof(argv[4]), (float)atof(argv[5]), (float)atof(argv[6]), argc > 9 ? atoi(argv[9]) : 0);
        int hd[4];
        kLensCracks.ready(&g_dev);
        Run(d, secs, argc > 10 ? (unsigned)atoi(argv[10]) : 25u);
        g_dump = fopen(argv[2], "wb");
        if (!g_dump) return 2;
        hd[0] = (int)w, hd[1] = (int)h, hd[2] = CK_ATLAS_W, hd[3] = CK_ATLAS_H;
        fwrite(hd, 4, 4, g_dump);
        fwrite(g_ckPx, 4, CK_ATLAS_W * CK_ATLAS_H, g_dump);
        Frame(&d);
        fclose(g_dump);
        printf("%d quads, %d draws, %d copies; veins %d, cracks %d, branches %d, grown %.3f\n", g_quads, g_draws, g_copies, g_ck[0].nv, g_ck[0].nc, g_ck[0].nbr, g_ck[0].g);
        return 0;
    }
    {   // the first use, and a frame's cost. The checks take the best of several runs (the suite runs many tests at once)
        LensDrive d = Drive(1920, 1080, 1, 0, 1, 0);
        double t0, t1, t2, t3, best = 1e9, first = 0.0, a = 0, n = 0, dr = 0;
        for (i = 0; i < 9; ++i) {
            g_ckPxMade = 0;
            t0 = Ms();
            kLensCracks.ready(&g_dev), t1 = Ms();
            kLensCracks.reset(0);
            kLensCracks.step(&d), t2 = Ms();
            Frame(&d), t3 = Ms();
            if (!i) first = t3 - t0;
            if (t3 - t0 < best) best = t3 - t0, a = t1 - t0, n = t2 - t1, dr = t3 - t2;
        }
        Check(best < 20.0, "the first use %.2f ms; best of 9: %.2f (atlas %.2f, network + first step %.2f, first draw %.2f); at most 20", first, best, a, n, dr);
        Run(d, 6.0f, 25u);
        for (i = 0, best = 1e9; i < 1000; ++i) {
            t0 = Ms();
            kLensCracks.step(&d);
            CkPose(&g_ck[0], 1.0f, g_ckPose);
            for (j = CKP_SLIP; j <= CKP_LIGHT; ++j) CkWalk(&g_ck[0], g_ckPose, j, d.unit, d.w, d.h, 1.0f, Sink, NULL);
            t1 = Ms() - t0, a = i ? a + t1 : t1;
            if (t1 < best) best = t1;
        }
        Check(best < 0.6 && g_sink != 0.0f, "a frame at full growth (step, pose, quads): %.3f ms mean, %.3f best", a / 1000.0, best);
    }
    {   // the same at any frame rate
        static const char *const kName[5] = { "30", "60", "120", "180", "uneven" };
        static const double kAt[5] = { 0.5, 2.0, 6.0, 10.0, 20.0 };
        LensDrive d = Drive(1920, 1080, 0.8f, 0, 1, 0);
        for (i = 1; i < 5; ++i) {
            int ok = 1, pic = 1;
            for (j = 0; j < 5; ++j) {
                unsigned h0;
                Play(0, kAt[j], &g_ref);
                Frame(&d), h0 = g_hash;
                Play(i, kAt[j], &g_got);
                Frame(&d);
                if (!Same(&g_ref, &g_got)) ok = 0;
                if (g_hash != h0) pic = 0;
            }
            Check(ok && pic, "%s fps = 30 fps at 0.5, 2, 6, 10, 20 s: state %s, vertices %s", kName[i], ok ? "identical" : "DIFFERS", pic ? "identical" : "DIFFER");
        }
        d.dt = 0.0f, g_ref = g_ck[0];
        for (i = 0; i < 100; ++i) kLensCracks.step(&d);
        Check(Same(&g_ref, &g_ck[0]), "paused (dt 0): nothing moves");
    }
    {   // the budget, over networks, shapes and sizes
        static const float kSize[8][2] = { { 960, 720 }, { 1280, 720 }, { 1680, 720 }, { 1440, 1080 }, { 1920, 1080 }, { 2560, 1080 }, { 3840, 2160 }, { 5120, 2160 } };
        static const int kFlt[2] = { 0, FXF_THERMAL };
        int q1 = 0, dr = 0, bad = 0, box = 0, few = 1 << 30, minV = 1 << 30, minC = 1 << 30, cp = 0, n = 0, k, full = 0;
        for (i = 0; i < 200; ++i) {
            for (j = 0; j < 8; ++j) {
                if (i >= 40 && j != 0 && j != 4 && j != 5) continue;
                for (k = 0; k < 2; ++k) {
                    LensDrive d = Drive(kSize[j][0], kSize[j][1], 1, 0, 1.4f, kFlt[k]);
                    if (!k) Run(d, 6.0f, 1000u + (unsigned)i);
                    Frame(&d), ++n;
                    if (g_quads > q1) q1 = g_quads;
                    if (g_quads < few) few = g_quads;
                    if (g_draws > dr) dr = g_draws;
                    if (g_copies > cp) cp = g_copies;
                    bad += g_badVtx, box += g_inBox;
                    if (g_ck[0].nv < minV) minV = g_ck[0].nv;
                    if (g_ck[0].nc < minC) minC = g_ck[0].nc;
                    if (g_ck[0].nv >= CK_VSEG) ++full;
                }
            }
        }
        Check(q1 <= 2500, "%d frames (200 networks, 8 sizes 960x720 .. 5120x2160, strength High, no filter and Thermal): %d .. %d quads; at most 2500", n, few, q1);
        Check(dr <= 8 && cp <= 1, "... %d draws, %d copy at most", dr, cp);
        Check(!bad && !g_badState, "... %d bad vertices (NaN or far outside), %d bad states", bad, g_badState);
        Check(!box, "... %d vertices in the character's box (320 x 530 in the middle)", box);
        Check(minV > 350 && minC > 90, "... the smallest network: %d vein pieces, %d crack pieces (%d of %d reach the vein budget)", minV, minC, full, n);
    }
    {   // health
        LensDrive d = Drive(1920, 1080, 0, 0, 1.4f, 0);
        float last, at50 = 0, at99 = 0;
        int mono = 1, n;
        Run(d, 10.0f, 5u);
        Frame(&d);
        Check(!g_quads && !g_copies && !g_draws && !g_ck[0].npt, "full health: %d quads, %d draws, %d copies, no network", g_quads, g_draws, g_copies);
        printf("      hurt -> quads (settled):");
        for (i = 0, last = -1; i <= 10; ++i) {
            d.hurt = (float)i / 10.0f;
            Run(d, 12.0f, 25u);
            Frame(&d);
            printf(" %.1f:%d", d.hurt, g_quads);
            if ((float)g_quads < last) mono = 0;
            last = (float)g_quads;
        }
        printf("\n");
        Check(mono, "more hurt = more cracks");
        d.hurt = 1.0f;
        CkReset(&g_ck[0], 25u);
        for (n = 0, last = 0, mono = 1; n < 1200 && g_ck[0].g < 1.0f; ++n) {
            kLensCracks.step(&d);
            if (g_ck[0].g < last || g_ck[0].g - last > 0.02f) mono = 0;
            last = g_ck[0].g;
            if (!at50 && last >= 0.5f) at50 = (float)(n + 1) / 60.0f;
            if (!at99 && last >= 0.99f) at99 = (float)(n + 1) / 60.0f;
        }
        Check(mono && at50 > 0.8f && at99 < 6.0f, "from nothing to near death: half in %.1f s, 99 %% in %.1f s, no jump", at50, at99);
        d.hurt = 0.0f, at50 = at99 = 0;
        for (n = 0, mono = 1; n < 1800 && g_ck[0].g > 0.0f; ++n) {
            kLensCracks.step(&d);
            if (g_ck[0].g > last || last - g_ck[0].g > 0.01f) mono = 0;
            last = g_ck[0].g;
            if (!at50 && last <= 0.5f) at50 = (float)(n + 1) / 60.0f;
        }
        Frame(&d);
        Check(mono && at50 > 3.0f && g_ck[0].g == 0.0f && !g_quads && !g_copies, "healed: half gone in %.1f s, all gone in %.1f s, then nothing is drawn", at50, (float)n / 60.0f);
    }
    {   // the heart
        static const float kH[3] = { 0.3f, 1.0f, 1.0f }, kR[3] = { 0.0f, 0.0f, 1.0f };
        float bpm[3];
        for (j = 0; j < 3; ++j) {
            LensDrive d = Drive(1280, 720, kH[j], kR[j], 1, 0);
            float last = 0;
            int beats = 0;
            CkReset(&g_ck[0], 3u);
            for (i = 0; i < 3600; ++i) {
                kLensCracks.step(&d);
                if (g_ck[0].beat < last) ++beats;
                last = g_ck[0].beat;
            }
            bpm[j] = (float)beats;
        }
        Check(bpm[0] < bpm[1] && bpm[1] < bpm[2], "the heart: %.0f a minute at hurt 0.3, %.0f near death, %.0f near death and running", bpm[0], bpm[1], bpm[2]);
    }
    {   // the pulse moves the picture smoothly; the crawl's step
        LensDrive d = Drive(1280, 720, 1, 0, 1, 0);
        static CkPose1 a[CK_PTS], b[CK_PTS];
        float mv = 0, mw = 0, off = 0;
        Run(d, 8.0f, 25u);
        for (j = 0; j < 600; ++j) {
            CkPose(&g_ck[0], 1, a);
            kLensCracks.step(&d);
            CkPose(&g_ck[0], 1, b);
            for (i = 0; i < g_ck[0].npt; ++i) {
                const float dx = b[i].x - a[i].x, dy = b[i].y - a[i].y, m = sqrtf(dx * dx + dy * dy);
                if (m > mv) mv = m;
                if (fabsf(b[i].w - a[i].w) > mw) mw = fabsf(b[i].w - a[i].w);
                if (fabsf(b[i].x - g_ck[0].pt[i].x) > off) off = fabsf(b[i].x - g_ck[0].pt[i].x);
            }
        }
        Check(mv > 0.02f && mv < 1.0f && off <= CK_CRAWL + 0.01f && mw < 2.0f, "a 60 fps frame moves a point %.2f px at most (it wanders %.1f px), a width %.2f px", mv, off, mw);
    }
    {   // the filters
        LensDrive d = Drive(1280, 720, 1, 0, 1, FXF_THERMAL);
        Run(d, 6.0f, 25u);
        Frame(&d);
        Check(g_kinds[0] && g_kinds[1] && g_kinds[2] && g_kinds[3], "Thermal: slip %d, dark %d, glass %d, hot veins after the filter %d draws; %d quads", g_kinds[0], g_kinds[1], g_kinds[2], g_kinds[3], g_quads);
        d.filter = FXF_GHOST, Frame(&d);
        Check(!g_quads && !g_copies, "Spirit Vision: nothing");
        d.filter = 0, Frame(&d);
        Check(g_kinds[0] && g_kinds[1] && g_kinds[2] && !g_kinds[3], "no filter: slip %d, dark %d, light %d draws; %d quads", g_kinds[0], g_kinds[1], g_kinds[2], g_quads);
        j = g_quads;
        g_copyFail = 1, Frame(&d);
        Check(!g_kinds[0] && g_kinds[1] && g_kinds[2] && g_quads < j, "a failed copy: the cracks without the slip (%d quads)", g_quads);
        g_logs = 0, Frame(&d);
        Check(!g_logs, "... logged once");
        g_copyFail = 0, g_texFail = 1, Frame(&d);
        Check(!g_quads && !g_copies, "a failed texture: nothing is drawn");
        g_texFail = 0;
    }
    {   // reset, the preview's own state, wild input
        LensDrive d = Drive(1280, 720, 1, 0, 1, 0), p = d;
        static CkPt net[CK_PTS];
        float nan;
        *(DWORD *)&nan = 0x7FC00000u;
        kLensCracks.reset(0);
        for (i = 0; i < 300; ++i) kLensCracks.step(&d);
        memcpy(net, g_ck[0].pt, sizeof net);
        g_ref = g_ck[0], p.preview = 1, p.hurt = 0.5f;
        kLensCracks.reset(1);
        for (i = 0; i < 300; ++i) kLensCracks.step(&p);
        Check(Same(&g_ref, &g_ck[0]) && g_ck[1].g > 0.1f, "the preview has its own state");
        kLensCracks.reset(0);
        Frame(&d);
        Check(!g_quads && g_ck[0].g == 0.0f && g_ck[1].g > 0.1f, "reset starts empty and leaves the preview alone");
        for (i = 0; i < 300; ++i) kLensCracks.step(&d);
        Check(memcmp(net, g_ck[0].pt, sizeof net) != 0, "... and another network grows");
        d.hurt = d.run = d.dt = nan;
        for (i = 0; i < 100; ++i) kLensCracks.step(&d);
        d.dt = 0.05f;
        for (i = 0; i < 100; ++i) kLensCracks.step(&d);
        d.hurt = 1e30f, d.run = -1e30f, d.dt = 1e9f, kLensCracks.step(&d);
        d.dt = 5.0f, i = g_ck[0].step, kLensCracks.step(&d);
        d.dt = 0.02f, Frame(&d);
        Check(!g_badVtx && g_ck[0].g >= 0.0f && g_ck[0].g <= 1.0f && g_ck[0].step - i <= CK_MAX_STEPS, "NaN, huge and negative input: bounded (grown %.2f, a 5 s frame = %d steps)", g_ck[0].g, g_ck[0].step - i);
    }
    printf(g_fail ? "%d FAILED\n" : "all passed\n", g_fail);
    return g_fail != 0;
}
