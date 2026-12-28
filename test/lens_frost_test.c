// lens_frost_test.c: v3.93 FROST: the native test of the Lens Effect Frost.
//   lens_frost_test.exe                                              the checks (exit code 0 = all passed)
//   lens_frost_test.exe dump <file> <secs> <hurt> <run> <strength> [filter 0 none 1 Thermal 2 night] [w] [h] [seed]
//       the triangles of the frame after <secs> of play (the last 2 s with <run>) for the draft renderer
//   lens_frost_test.exe tex <file>                                   the two textures, raw A8R8G8B8: 1024 x 1024, then 512 x 512
// Real parts: lens_frost_sim.h, lens_frost.inc. Stand-ins: the lens contract's block, RnPush2 / RnFlush2 / FxSampler (as rain.inc and
// screenfx.inc have them) and a fake Direct3D 8 device that keeps the states and counts.
#include <windows.h>
#include <float.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---------------------------------------------------------------- the contract (a copy of the block in BRIEF_BUILD.md)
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

// ---------------------------------------------------------------- what the mod gives lens_frost.inc
#define VT(o, i) ((*(void ***)(o))[i])
typedef HRESULT(STDMETHODCALLTYPE *SpSetRS_t)(void *, DWORD, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpSetTex_t)(void *, DWORD, void *);
typedef HRESULT(STDMETHODCALLTYPE *SpSetTSS_t)(void *, DWORD, DWORD, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpDrawUP_t)(void *, DWORD, UINT, const void *, UINT);
typedef HRESULT(STDMETHODCALLTYPE *SpSetDW_t)(void *, DWORD);
enum { SPV_SETRS = 50, SPV_SETTEX = 61, SPV_SETTSS = 63, SPV_DRAWUP = 72, SPV_SETVS = 76, SPV_SETPS = 88 };
enum { FXF_NONE, FXF_CRT, FXF_VIVID, FXF_SEPIA, FXF_OLDFILM, FXF_NV, FXF_NVMONO, FXF_THERMAL, FXF_GHOST, FXF_VIGNETTE, FXF_REDREM, FXF_IRFILM };
#define RN_VMAX 3072
typedef struct { float x, y, z, rhw; DWORD c; float u0, v0, u1, v1; } RnV2;
static RnV2 g_rnV2[RN_VMAX];
static int g_rnN2, g_rnDraws;
static float g_rnTw, g_rnTh;
static int g_logN;
static char g_logLast[512];
static void Log(const char *f, ...)
{
    va_list a;
    va_start(a, f), _vsnprintf_s(g_logLast, sizeof g_logLast, _TRUNCATE, f, a), va_end(a);
    ++g_logN;
}
static void RnFlush2(void *dev)
{
    if (g_rnN2 >= 3) ((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4, (UINT)(g_rnN2 / 3), g_rnV2, sizeof(RnV2)), ++g_rnDraws;
    g_rnN2 = 0;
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
static void FxSampler(void *dev, void *tex, int wrap, int point)
{
    ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, tex);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 13, wrap ? 1 : 3), ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 14, wrap ? 1 : 3);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 16, point ? 1 : 2), ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 17, point ? 1 : 2);
}
// the fake device
static void *g_vt[100];
static struct { void **vt; } g_devA = { g_vt }, g_devB = { g_vt };
static DWORD g_rs[256], g_tss[8][32], g_vs, g_ps = 7;
static void *g_tex[8];
static int g_quads, g_draws, g_copies, g_badDraw, g_nanV, g_texMade, g_texFail, g_copyFail, g_dim;  // v3.99.0 LENS: g_dim
static float g_maxA;
static char g_tAtlas, g_tFilm, g_tFrame;
static HRESULT STDMETHODCALLTYPE DvRs(void *d, DWORD s, DWORD v) { (void)d; g_rs[s & 255] = v; return 0; }
static HRESULT STDMETHODCALLTYPE DvTex(void *d, DWORD s, void *t) { (void)d; g_tex[s & 7] = t; return 0; }
static HRESULT STDMETHODCALLTYPE DvTss(void *d, DWORD s, DWORD k, DWORD v) { (void)d; g_tss[s & 7][k & 31] = v; return 0; }
static HRESULT STDMETHODCALLTYPE DvVs(void *d, DWORD v) { (void)d; g_vs = v; return 0; }
static HRESULT STDMETHODCALLTYPE DvPs(void *d, DWORD v) { (void)d; g_ps = v; return 0; }
static HRESULT STDMETHODCALLTYPE DvDraw(void *d, DWORD type, UINT prims, const void *p, UINT stride)
{
    const RnV2 *v = (const RnV2 *)p;
    UINT i;
    (void)d;
    ++g_draws, g_quads += (int)prims / 2;
    if (type != 4 || stride != sizeof(RnV2) || g_vs != 0x244 || g_ps != 0 || !g_tex[1]) ++g_badDraw;
    if (g_rs[27] != 1 || (g_dim ? g_rs[19] != 1 || g_rs[20] != 6 || g_tex[0] : g_rs[19] != 5 || (g_rs[20] != 6 && g_rs[20] != 2)) || g_tss[1][4] != 4 || g_tss[2][1] != 1) ++g_badDraw;
    if (g_tex[0] ? g_tss[0][1] != 5 : g_tss[0][1] != 3) ++g_badDraw;
    if (g_tex[1] == &g_tFilm ? g_tss[1][13] != 1 : g_tss[1][13] != 3) ++g_badDraw;
    for (i = 0; i < prims * 3; ++i) {
        const float a = (float)(v[i].c >> 24) / 255.0f;
        if (!_finite(v[i].x) || !_finite(v[i].y) || !_finite(v[i].u0) || !_finite(v[i].v0) || !_finite(v[i].u1) || !_finite(v[i].v1)) ++g_nanV;
        if (fabsf(v[i].x) > 1e4f || fabsf(v[i].y) > 1e4f) ++g_nanV;
        if (a > g_maxA) g_maxA = a;
    }
    return 0;
}
static void *LensTexture(void *dev, int slot, int w, int h, const DWORD *argb)
{
    (void)dev;
    if (g_texFail || !argb) return NULL;
    ++g_texMade;
    if (slot == 0 && w == 1024 && h == 1024) return &g_tAtlas;
    if (slot == 1 && w == 512 && h == 512) return &g_tFilm;
    return NULL;
}
static void *g_frameTex;
static int LensRecopy(void *dev)
{
    RnFlush2(dev), ++g_copies;
    if (g_copyFail) return 0;
    g_rnTw = 2048.0f, g_rnTh = 1152.0f, g_frameTex = &g_tFrame;
    return 1;
}
#define LFR_FRAMETEX() g_frameTex
#include "../src/lens_frost.inc"

// ---------------------------------------------------------------- the checks
static int g_fail;
static void Check(int ok, const char *f, ...)
{
    va_list a;
    printf(ok ? "  ok    " : "  FAIL  ");
    va_start(a, f), vprintf(f, a), va_end(a), printf("\n");
    if (!ok) ++g_fail;
}
typedef struct { FILE *f; int n, bad, part; float mid, aw, mc; } TCtx;
static void Emit(void *c, const LfrQuad *q)
{
    TCtx *t = (TCtx *)c;
    int i;
    ++t->n;
    for (i = 0; i < 4; ++i) {
        if (!_finite(q->x[i]) || !_finite(q->y[i]) || !_finite(q->sx[i]) || !_finite(q->u[i]) || !_finite(q->v[i]) || !(q->a[i] >= 0.0f && q->a[i] <= 1.0f)) ++t->bad;
        if (t->part == 1 && (q->u[i] < 0.0f || q->u[i] > 1.0f || q->v[i] < 0.0f || q->v[i] > 1.0f)) ++t->bad;
        if (fabsf(q->x[i] - 0.5f * t->aw) < 160.0f && fabsf(q->y[i] - 360.0f) < 250.0f && q->a[i] > t->mid) t->mid = q->a[i];  // the character's box
    }
    if (t->f) {
        fwrite(&t->part, 4, 1, t->f);
        fwrite(q, sizeof *q, 1, t->f);
    }
}
static LfrState A, B;
static void Run(LfrState *s, float fps, float secs, float run, float w)
{
    const int n = (int)(secs * fps + 0.5f);
    int i;
    for (i = 0; i < n; ++i) LfrAdvance(s, 1.0f / fps, run, w);
}
static int Quads(const LfrState *s, int look, float strength, TCtx *t)
{
    TCtx c;
    int n;
    memset(&c, 0, sizeof c), c.aw = s->w;
    n = LfrWalk(s, 0, look, strength, 1.5f, Emit, &c), c.part = 1, n += LfrWalk(s, 1, look, strength, 1.5f, Emit, &c);
    if (t) *t = c;
    return n;
}

int main(int argc, char **argv)
{
    static const float kFps[4] = { 30, 60, 120, 180 };
    int i, j, k;
    g_vt[SPV_SETRS] = (void *)DvRs, g_vt[SPV_SETTEX] = (void *)DvTex, g_vt[SPV_SETTSS] = (void *)DvTss, g_vt[SPV_DRAWUP] = (void *)DvDraw,
    g_vt[SPV_SETVS] = (void *)DvVs, g_vt[SPV_SETPS] = (void *)DvPs;
    if (argc >= 7 && !strcmp(argv[1], "dump")) {
        const float secs = (float)atof(argv[3]), run = (float)atof(argv[5]), st = (float)atof(argv[6]);
        const int look = argc > 7 ? atoi(argv[7]) : 0;
        const float w = argc > 9 ? 720.0f * (float)atof(argv[8]) / (float)atof(argv[9]) : 1280.0f;
        TCtx c;
        memset(&c, 0, sizeof c), c.aw = w;
        LfrReset(&A, argc > 10 ? (unsigned)atoi(argv[10]) : 4u);
        if (run > 0.0f && secs > 2.0f) Run(&A, 60, secs - 2.0f, 0.0f, w), Run(&A, 60, 2.0f, run, w);
        else Run(&A, 60, secs, run, w);
        if (fopen_s(&c.f, argv[2], "wb") || !c.f) return 2;
        LfrWalk(&A, 0, look, st, argc > 9 ? (float)atof(argv[9]) / 720.0f : 1.0f, Emit, &c), i = c.n, c.part = 1, LfrWalk(&A, 1, look, st, argc > 9 ? (float)atof(argv[9]) / 720.0f : 1.0f, Emit, &c);
        fclose(c.f);
        printf("g %.3f: %d quads (film %d, plumes %d of %d), middle alpha %.3f\n", A.g, c.n, i, c.n - i, A.count, c.mid);
        return 0;
    }
    if (argc >= 3 && !strcmp(argv[1], "tex")) {
        LfrBuild *b = (LfrBuild *)calloc(1, sizeof *b);
        FILE *f;
        while (!LfrBuildSlice(b)) ;
        if (fopen_s(&f, argv[2], "wb") || !f) return 2;
        fwrite(b->atlas, 1, sizeof b->atlas, f), fwrite(b->film, 1, sizeof b->film, f), fclose(f);
        return 0;
    }
    printf("1. the same ice at 30, 60, 120 and 180 fps\n");
    for (j = 0; j < 3; ++j) {
        const float kW[3] = { 960.0f, 1280.0f, 1680.0f };
        LfrReset(&A, 11u + (unsigned)j);
        Run(&A, 120, 9, 0, kW[j]), Run(&A, 120, 1, 1, kW[j]), Run(&A, 120, 7, 0.4f, kW[j]), Run(&A, 120, 2, 0, kW[j]);
        for (i = 0; i < 4; ++i) {
            memset(&B, 0xAA, sizeof B), LfrReset(&B, 11u + (unsigned)j);
            Run(&B, kFps[i], 9, 0, kW[j]), Run(&B, kFps[i], 1, 1, kW[j]), Run(&B, kFps[i], 7, 0.4f, kW[j]), Run(&B, kFps[i], 2, 0, kW[j]);
            k = A.g == B.g && A.rate == B.rate && A.wet == B.wet && A.step == B.step && A.count == B.count && !memcmp(A.p, B.p, sizeof(LfrPlume) * (size_t)A.count);
            Check(k, "width %.0f, %3.0f fps: step %d, g %.6f, %d plumes: bit-identical to 120 fps", kW[j], kFps[i], B.step, B.g, B.count);
        }
    }
    LfrReset(&A, 3), LfrReset(&B, 3);
    {   // uneven frames
        unsigned s = 5;
        double t = 0;
        while (t < 11.9) { const float dt = LfrRange(&s, 0.003f, 0.05f); t += dt, LfrAdvance(&A, dt, 0, 1280); }
        LfrAdvance(&A, (float)(12.0 - t), 0, 1280), Run(&B, 60, 12, 0, 1280);
        Check(abs(A.step - B.step) <= 1 && fabsf(A.g - B.g) < 0.001f, "uneven frames over 12 s: step %d / %d, g %.5f / %.5f", A.step, B.step, A.g, B.g);
    }

    printf("2. the behaviour\n");
    LfrReset(&A, 1);
    Run(&A, 60, 6, 0, 1280), Check(A.g > 0.25f && A.g < 0.36f, "6 s: g %.3f (the draft's start picture: 0.33)", A.g);
    for (i = 6; A.g < 1.0f && i < 60; ++i) Run(&A, 60, 1, 0, 1280);
    Check(i >= 19 && i <= 22, "full after %d s (wanted: about 20)", i);
    for (i = 0; A.g > 0.0f && i < 600; ++i) LfrAdvance(&A, 1.0f / 60.0f, 1, 1280);
    Check(i > 210 && i < 300, "running: gone after %.2f s (wanted: about 4)", (float)i / 60.0f);
    Check(Quads(&A, 0, 1, NULL) == 0, "nothing is drawn then");
    Run(&A, 60, 3, 0, 1280), Check(A.g > 0.08f, "it comes back when the running stops: g %.3f after 3 s", A.g);
    LfrReset(&A, 1), Run(&A, 60, 8, 0.2f, 1280), LfrReset(&B, 1), Run(&B, 60, 8, 0, 1280);
    Check(A.g == B.g, "walking (run 0.2) = standing");
    k = A.step, LfrAdvance(&A, 0, 1, 1280), Check(A.step == k && A.g == B.g, "paused (dt 0): nothing moves");
    {
        LensDrive d;
        float g0;
        memset(&d, 0, sizeof d), d.dt = 1.0f / 60.0f, d.w = 1920, d.h = 1080, d.unit = 1.5f, d.strength = 1;
        LfrReset(&g_lfr[0], 9);
        for (i = 0; i < 300; ++i) LensFrostStep(&d);
        g0 = g_lfr[0].g, LfrReset(&g_lfr[0], 9), d.hurt = 1;
        for (i = 0; i < 300; ++i) LensFrostStep(&d);
        Check(g_lfr[0].g == g0 && g0 > 0.2f, "hurt changes nothing (the frost is about standing still, by plan)");
        Check(!g_lfr[1].planned, "the preview's state is its own");
    }
    LfrReset(&A, 21), Run(&A, 60, 20, 0, 1280), LfrReset(&A, 22), Check(A.g == 0 && !A.planned && A.step == 0, "reset: empty");
    LfrAdvance(&A, 0, 0, 1280), LfrReset(&B, 21), LfrAdvance(&B, 0, 0, 1280);
    Check(memcmp(A.p, B.p, sizeof(LfrPlume) * 40) != 0, "another seed, other plumes (%d / %d)", A.count, B.count);

    printf("3. bounds and budget (all the way up and down, 24 seeds x 4 screen shapes)\n");
    {
        static const float kW[4] = { 960, 1280, 1680, 2560 };
        for (j = 0; j < 4; ++j) {
            int top = 0, full = 0, bad = 0, minP = 9999, maxP = 0, maxDraw = 0;
            float mid = 0, at = 0;
            for (k = 0; k < 24; ++k) {
                LfrReset(&A, 100u + (unsigned)k * 7u);
                LfrAdvance(&A, 0, 0, kW[j]);
                if (A.count < minP) minP = A.count;
                if (A.count > maxP) maxP = A.count;
                for (i = 0; i <= 50; ++i) {
                    TCtx c;
                    int n, f, look = i % 3;
                    A.g = (float)i / 50.0f;
                    n = Quads(&A, look, 1.4f, &c);
                    memset(&c.f, 0, sizeof c.f), bad += c.bad;
                    f = LfrWalk(&A, 0, look, 1.4f, 1.5f, Emit, &c), f = (f + 511) / 512 + (n - f + 511) / 512;
                    if (n > top) top = n, at = A.g;
                    if (f > maxDraw) maxDraw = f;
                    if (i == 50 && n > full) full = n;
                    if (c.mid > mid) mid = c.mid;
                }
            }
            Check(!bad && top <= 2500 && maxDraw <= 8, "width %4.0f: at most %d quads (at g %.2f), %d when full, %d batches, %d .. %d plumes, 0 bad", kW[j], top, at, full, maxDraw, minP, maxP);
            Check(mid < 0.02f, "width %4.0f: the box round the character (320 x 500): highest corner alpha %.3f", kW[j], mid);
        }
    }
    LfrReset(&A, 5);
    LfrAdvance(&A, sqrtf(-1.0f), sqrtf(-1.0f), sqrtf(-1.0f)), LfrAdvance(&A, -1.0f, -5.0f, 0), LfrAdvance(&A, 1e9f, 1e9f, 1e9f), LfrAdvance(&A, 0.1f, 0, 1280);
    Check(_finite(A.g) && A.g >= 0 && A.g <= 1 && _finite(A.rate), "NaN, negative and huge inputs: g %.4f stays in 0 .. 1", A.g);

    printf("4. the table row on a fake device\n");
    {
        void *dev = &g_devA;
        LensDrive d;
        LARGE_INTEGER f, a, b;
        double msPlan = 0, msDraw = 0;
        QueryPerformanceFrequency(&f);
        memset(&d, 0, sizeof d), d.dt = 1.0f / 60.0f, d.w = 1920, d.h = 1080, d.unit = 1.5f, d.strength = 1;
        kLensFrost.reset(0);
        for (i = 0; i < 200 && !(g_lfrAtlas && g_lfrFilm); ++i) {
            if (!kLensFrost.ready(dev)) break;
            QueryPerformanceCounter(&a), kLensFrost.step(&d), QueryPerformanceCounter(&b);
            kLensFrost.draw(dev, &d);
            if (!i) msPlan = 1000.0 * (double)(b.QuadPart - a.QuadPart) / (double)f.QuadPart;
        }
        Check(g_lfrAtlas && g_lfrFilm && g_texMade == 2 && !g_lfrBuild, "textures: %.1f ms over %d frames, the worst frame %.1f ms", g_lfrMsSum, g_lfrMsFrames, g_lfrMsMax);
        Check(g_lfrMsMax + msPlan < 20.0, "the first use costs one frame at most %.1f ms (textures %.1f + plan %.2f)", g_lfrMsMax + msPlan, g_lfrMsMax, msPlan);
        for (i = 0; i < 1300; ++i) kLensFrost.step(&d);
        for (i = 0; i < 4; ++i) {
            static const int kF[4] = { FXF_NONE, FXF_NV, FXF_THERMAL, FXF_GHOST };
            static const char *const kN[4] = { "no filter", "Night Vision", "Thermal", "Spirit Vision" };
            d.filter = kF[i], g_quads = g_draws = g_copies = g_badDraw = g_nanV = 0;
            QueryPerformanceCounter(&a), kLensFrost.draw(dev, &d), QueryPerformanceCounter(&b);
            msDraw = 1000.0 * (double)(b.QuadPart - a.QuadPart) / (double)f.QuadPart;
            Check(!g_badDraw && !g_nanV && (i == 3 ? !g_draws && !g_copies : g_draws > 0 && g_draws <= 8 && g_copies == 1),
                  "%s: %d quads, %d batches, %d copy, %.2f ms, states right", kN[i], g_quads, g_draws, g_copies, msDraw);
            if (i != 3) Check(g_tss[1][1] == 1 && !g_tex[1] && !g_rnN2, "  stage 1 is off again, nothing left in the array");
        }
        d.filter = 0, g_copyFail = 1, g_quads = g_draws = g_badDraw = 0, g_frameTex = NULL;
        kLensFrost.draw(dev, &d);
        Check(g_draws > 0 && !g_badDraw && g_rs[20] == 2, "no frame copy: the ice's light only, added (%d quads): never a black picture", g_quads);
        // v3.99.0 LENS: Thermal: as dark as with the copy (alpha x (1 - 2 grey)), only not bent
        {
            float with;
            int q;
            g_copyFail = 0, d.filter = FXF_THERMAL, g_maxA = 0.0f, g_quads = 0, kLensFrost.draw(dev, &d), with = g_maxA, q = g_quads;
            g_copyFail = g_dim = 1, g_maxA = 0.0f, g_quads = g_draws = g_badDraw = 0, kLensFrost.draw(dev, &d), g_dim = 0;
            Check(g_draws > 0 && !g_badDraw && g_quads == q && g_maxA > 0.6f * with && g_maxA < 0.8f * with, "no frame copy under Thermal: it still darkens (%d quads, alpha %.3f of %.3f)", g_quads, g_maxA, with);
        }
        g_copyFail = 0, d.filter = 0;
        // a new device whose textures fail
        g_texFail = 1, dev = &g_devB, g_logN = 0, g_draws = 0;
        for (i = 0; i < 200; ++i) if (kLensFrost.ready(dev)) kLensFrost.draw(dev, &d);
        Check(!kLensFrost.ready(dev) && !g_draws && g_logN == 1 && !g_lfrBuild, "textures fail: not drawn, ready 0, %d line: \"%s\"", g_logN, g_logLast);
        Check(kLensFrost.over == NULL, "nothing over Thermal (cold)");
    }
    printf(g_fail ? "\nlens_frost_test: %d FAILED\n" : "\nlens_frost_test: all passed\n", g_fail);
    return g_fail != 0;
}
