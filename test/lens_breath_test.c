// v3.93 LENS (BREATH): the native test of src/lens_breath_sim.h and src/lens_breath.inc (the real draw code over a recording
// device). No argument: the checks. dump <file> <secs> <hurt> <run> <strength> [filter] [w h]: one frame's quads for
// staging/v393in/drafts/fx_core.py. Format (little endian): int 'LBD1', int aw, int ah, aw * ah DWORDs (the atlas), then
// records: int kind (0 refraction, 1 modulate, 2 additive, 3 frame copy; + 16 = after the filter), int quads, quads * 4 corners
// * 10 floats: x y (720-line px), fx fy (where the frame copy is sampled, same px), u v (atlas texels), r g b a (0 .. 1).
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <float.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- the contract (a copy of BRIEF_BUILD.md's block; the real one is lens_sim.h)
enum { LENS_OFF, LENS_RAIN, LENS_FROST, LENS_BREATH, LENS_CRACKS, LENS_N };
typedef struct {
    float dt;        // seconds since this state's last frame, 0 .. 0.1 (0 while the game is paused)
    float secs;      // running play time in seconds of this state
    float hurt;      // 0 = full health .. 1 = near death (smoothed by the host, about 0.5 s)
    float run;       // 0 = standing or walking .. 1 = running (smoothed by the host, about 0.5 s)
    float strength;  // 0.6 Low, 1.0 Normal, 1.4 High
    int   filter;    // FXF_* now shown (0 = none)
    int   preview;   // 1 = the Options page's demo: own state, the host drives hurt / run / dt as a slow demo
    float w, h, unit;// screen size in px; unit = px per 720-line px
} LensDrive;
typedef struct {     // one per effect, a static const table row in the effect's .inc
    int  (*ready)(void *dev);                          // textures there? builds them on first use; 0 = do not draw
    void (*reset)(int preview);                        // new room / just switched on: start empty
    void (*step)(const LensDrive *d);                  // advance (fixed 1/120 s steps inside)
    void (*draw)(void *dev, const LensDrive *d);       // under the filter, inside FxSave / FxRestore
    void (*over)(void *dev, const LensDrive *d);       // after the filter, Thermal only; NULL = nothing
} LensFx;

// ---- the recording device: the few calls the effect makes (slot numbers are the test's own)
enum { SPV_SETRS, SPV_SETTSS, SPV_SETTEX, SPV_SETPS, SPV_SETVS, SPV_DRAWUP, SPV_N };
typedef HRESULT(STDMETHODCALLTYPE *SpSetRS_t)(void *, DWORD, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpSetTex_t)(void *, DWORD, void *);
typedef HRESULT(STDMETHODCALLTYPE *SpSetTSS_t)(void *, DWORD, DWORD, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpDrawUP_t)(void *, DWORD, UINT, const void *, UINT);
typedef HRESULT(STDMETHODCALLTYPE *SpSetDW_t)(void *, DWORD);
typedef struct { float x, y, z, rhw; DWORD c; float u, v; } SpVtx;
#define VT(dev, i) ((*(void ***)(dev))[i])
enum { FXF_NONE, FXF_CRT, FXF_VIVID, FXF_SEPIA, FXF_OLDFILM, FXF_NV, FXF_NVMONO, FXF_THERMAL, FXF_GHOST,
       FXF_VIGNETTE, FXF_REDREM, FXF_IRFILM, FXF_RUST, FXF_SKETCH, FXF_N };
#define ATLAS ((void *)0xA71A5)
#define FRAME ((void *)0xF7A3E)

static DWORD g_rs[256], g_tss[4][32], g_vs, g_ps;
static void *g_tex[4];
static int g_draws, g_quads, g_copies, g_badState, g_badVtx, g_logs, g_failCopy, g_failTex, g_failRecopy, g_isOver;
static float g_maxX, g_scrW, g_scrH, g_scrU;
static FILE *g_dump;
static int g_fail, g_checks;

static HRESULT STDMETHODCALLTYPE MkRS(void *d, DWORD s, DWORD v) { (void)d; if (s < 256) g_rs[s] = v; return 0; }
static HRESULT STDMETHODCALLTYPE MkTSS(void *d, DWORD n, DWORD s, DWORD v) { (void)d; if (n < 4 && s < 32) g_tss[n][s] = v; return 0; }
static HRESULT STDMETHODCALLTYPE MkTex(void *d, DWORD n, void *t) { (void)d; if (n < 4) g_tex[n] = t; return 0; }
static HRESULT STDMETHODCALLTYPE MkPS(void *d, DWORD v) { (void)d; g_ps = v; return 0; }
static HRESULT STDMETHODCALLTYPE MkVS(void *d, DWORD v) { (void)d; g_vs = v; return 0; }
static HRESULT STDMETHODCALLTYPE MkDraw(void *d, DWORD prim, UINT n, const void *p, UINT stride);
static void *g_vt[SPV_N] = { (void *)MkRS, (void *)MkTSS, (void *)MkTex, (void *)MkPS, (void *)MkVS, (void *)MkDraw };
static void *g_dev[1] = { g_vt };

static void Log(const char *fmt, ...) { (void)fmt; ++g_logs; }
static float FxSat(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }
static DWORD FxAlpha(float s) { return (DWORD)(FxSat(s) * 255.0f + 0.5f) << 24 | 0x808080; }
// screenfx.inc's FxOverlayStates and FxSampler, as they are there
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
// rain.inc's arrays and helpers, as they are there
#define RN_VMAX 3072
typedef struct { float x, y, z, rhw; DWORD c; float u0, v0, u1, v1; } RnV2;
static RnV2 g_rnV2[RN_VMAX];
static SpVtx g_rnV1[RN_VMAX];
static int g_rnN2, g_rnN1, g_rnDraws;
static float g_rnTw, g_rnTh;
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
static void RnPush2(void *dev, const float x[4], const float y[4], const float u0[4], const float v0[4], const float u1[4],
                    const float v1[4], DWORD c)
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
static void DumpHead(int kind, int n) { if (g_dump) { kind += g_isOver ? 16 : 0; fwrite(&kind, 4, 1, g_dump); fwrite(&n, 4, 1, g_dump); } }
static int RnCopy(void *dev, void **out)
{
    (void)dev;
    *out = NULL;
    if (g_failCopy) return 0;
    ++g_copies, *out = FRAME, g_rnTw = g_scrW, g_rnTh = g_scrH;
    DumpHead(3, 0);
    return 1;
}
static int LensRecopy(void *dev)
{
    void *t;
    RnFlush2(dev), RnFlush1(dev);
    return g_failRecopy ? 0 : RnCopy(dev, &t);
}
static void *LensTexture(void *dev, int slot, int w, int h, const DWORD *px)
{
    (void)dev;
    return g_failTex || slot < 0 || slot > 5 || w != 512 || h != 512 || !px ? NULL : ATLAS;
}
#include "../src/lens_breath.inc"

static HRESULT STDMETHODCALLTYPE MkDraw(void *d, DWORD prim, UINT n, const void *p, UINT stride)
{
    int kind = -1;
    UINT i;
    (void)d;
    ++g_draws, g_quads += (int)n / 2;
    if (g_rs[27] == 1 && g_ps == 0 && prim == 4) {
        if (g_vs == 0x244 && stride == sizeof(RnV2) && g_rs[19] == 5 && g_rs[20] == 6 && g_tex[0] == FRAME && g_tex[1] == ATLAS && g_tss[0][1] == 4 && g_tss[0][2] == 2 &&
            g_tss[0][3] == 0 && g_tss[0][4] == 2 && g_tss[0][5] == 0 && g_tss[1][1] == 2 && g_tss[1][2] == 1 && g_tss[1][4] == 4 && g_tss[1][5] == 2 && g_tss[1][6] == 1 && g_tss[2][1] == 1) kind = 0;
        else if (g_vs == 0x144 && stride == sizeof(SpVtx) && g_tex[0] == ATLAS && g_tss[1][1] == 1 && g_tss[0][4] == 2 && g_tss[0][5] == 2) {
            if (g_rs[19] == 9 && g_rs[20] == 3 && g_tss[0][1] == 12 && g_tss[0][2] == 2 && g_tss[0][3] == 0) kind = 1;
            else if (g_rs[19] == 5 && g_rs[20] == 2 && g_tss[0][1] == 2 && g_tss[0][2] == 0) kind = 2;
        }
    }
    if (kind < 0) { ++g_badState; return 0; }
    DumpHead(kind, (int)n / 2);
    for (i = 0; i < n * 3; ++i) {
        const float *f = (const float *)((const char *)p + i * stride);
        const DWORD c = *(const DWORD *)(f + 4);
        const float *t = f + 5;
        float o[10];
        int k;
        o[0] = (f[0] + 0.5f) / g_scrU, o[1] = (f[1] + 0.5f) / g_scrU;
        o[2] = kind ? 0.0f : t[0] * g_rnTw / g_scrU, o[3] = kind ? 0.0f : t[1] * g_rnTh / g_scrU;
        if (!kind) t += 2;
        o[4] = t[0] * 512.0f, o[5] = t[1] * 512.0f;
        for (k = 0; k < 4; ++k) o[6 + k] = (float)(c >> (k == 3 ? 24 : 16 - 8 * k) & 255u) / 255.0f;
        for (k = 0; k < 10; ++k)
            if (!_finite(o[k])) ++g_badVtx;
        if (o[4] < 0.0f || o[4] > 512.0f || o[5] < 0.0f || o[5] > 512.0f || o[0] < -20.0f || o[1] < 200.0f || o[1] > 760.0f) ++g_badVtx;
        if (o[0] * g_scrU > g_maxX) g_maxX = o[0] * g_scrU;
        if (g_dump && i % 6 != 3 && i % 6 != 5) fwrite(o, 4, 10, g_dump);  // corners 0 1 2 of the first, 3 of the second triangle
    }
    return 0;
}
#define CHECK(c, ...) do { ++g_checks; if (!(c)) { ++g_fail; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static double Ms(void)
{
    LARGE_INTEGER f, t;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t);
    return 1000.0 * (double)t.QuadPart / (double)f.QuadPart;
}
static LensDrive Drive(float hurt, float run, float strength, int filter, float w, float h)
{
    LensDrive d;
    memset(&d, 0, sizeof d);
    d.hurt = hurt, d.run = run, d.strength = strength, d.filter = filter, d.w = w, d.h = h, d.unit = h / 720.0f;
    g_scrW = w, g_scrH = h, g_scrU = d.unit;
    return d;
}
static void Frame(const LensDrive *d)  // one frame as the host draws it
{
    g_draws = g_quads = g_copies = 0;
    g_maxX = 0.0f;
    kLensBreath.draw(g_dev, d);
    g_isOver = 1;
    kLensBreath.over(g_dev, d);
    g_isOver = 0;
}
static float Fogged(const LbFrame *f, float over)  // mesh corners with more fog than this
{
    int i, j, n = 0;
    for (j = 0; j <= LB_NY; ++j) for (i = 0; i <= f->nx; ++i) n += f->a[j][i] > over;
    return (float)n;
}
static void Same(const char *name, int moving)  // the same picture at any frame rate
{
    static const int kFps[] = { 30, 60, 120, 180, 144, 24 };
    static LbState ref[121];
    int q, i;
    for (q = 0; q < 6; ++q) {
        LbState s;
        LbReset(&s);
        for (i = 0; i < 60 * kFps[q]; ++i) {
            const float t = (float)(i / (kFps[q] / 2)) * 0.5f;  // the drive changes each half second
            LbAdvance(&s, 1.0f / (float)kFps[q], moving ? 0.5f + 0.5f * sinf(t * 0.4f) : 0.0f, moving ? LbSat(sinf(t * 0.23f)) : 0.0f);
            if ((i + 1) % (kFps[q] / 2) == 0) {
                const int k = (i + 1) / (kFps[q] / 2);
                if (!q) ref[k] = s;
                else CHECK(!memcmp(&ref[k], &s, offsetof(LbState, acc)), "%s: %d fps differs at %.1f s (step %d / %d)", name, kFps[q], k * 0.5, s.step, ref[k].step);
            }
        }
    }
    printf("frame rate, %s: 30 = 60 = 120 = 180 = 144 = 24 fps, bit for bit, 120 moments in 60 s\n", name);
}
int main(int argc, char **argv)
{
    static const float kScr[][2] = { { 960, 720 }, { 1280, 720 }, { 1680, 720 }, { 1440, 1080 }, { 1920, 1080 }, { 2560, 1080 }, { 3440, 1440 }, { 2880, 2160 }, { 3840, 2160 }, { 5120, 2160 }, { 5120, 1440 } };
    double part[LB_BUILD_N], all = 0.0, worst = 0.0, t0;
    LensDrive d;
    int i, k, s, n;
    for (i = 0; i < LB_BUILD_N; ++i) {
        t0 = Ms();
        CHECK(!kLensBreath.ready(g_dev), "ready before the atlas is whole");
        part[i] = Ms() - t0, all += part[i];
        if (part[i] > worst) worst = part[i];
    }
    CHECK(kLensBreath.ready(g_dev), "not ready after %d frames", LB_BUILD_N);
    if (argc >= 7 && !strcmp(argv[1], "dump")) {
        const int hd[3] = { 0x3144424C, LB_AW, LB_AH };
        d = Drive((float)atof(argv[3 + 1]), (float)atof(argv[5]), (float)atof(argv[6]), argc > 7 ? atoi(argv[7]) : 0, argc > 9 ? (float)atof(argv[8]) : 1280.0f, argc > 9 ? (float)atof(argv[9]) : 720.0f);
        kLensBreath.reset(0);
        d.dt = 1.0f / 60.0f;
        for (n = (int)(atof(argv[3]) * 60.0 + 0.5); n > 0; --n) kLensBreath.step(&d);
        if (!(g_dump = fopen(argv[2], "wb"))) return 2;
        fwrite(hd, 4, 3, g_dump);
        fwrite(g_lbPx, 4, LB_AW * LB_AH, g_dump);
        Frame(&d);
        fclose(g_dump);
        printf("%s: %d quads, %d batches, %d copies\n", argv[2], g_quads, g_draws, g_copies);
        return g_badState || g_badVtx;
    }
    printf("atlas: %.2f ms in %d frames (", all, LB_BUILD_N);
    for (i = 0; i < LB_BUILD_N; ++i) printf("%s%.2f", i ? ", " : "", part[i]);
    printf("), the longest %.2f ms\n", worst);
    CHECK(worst < 20.0, "the first use takes %.1f ms in one frame", worst);

    Same("calm", 0);
    Same("hurt and run changing", 1);
    {   // uneven frame times: never more than one step apart from the clock
        LbState a;
        double t = 0.0;
        LbReset(&a);
        for (i = 0; i < 6000; ++i) {
            const float dt = 0.002f + 0.03f * LbRnd((LbU32)i + 77u);
            t += dt;
            LbAdvance(&a, dt, 0.3f, 0.0f);
        }
        CHECK(fabs(a.step - t * LB_HZ) < 2.0, "uneven frames: %d steps in %.3f s", a.step, t);
    }
    // the rhythm: breaths in 72 s
    {
        static const float kG[4][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 0.5f, 0 } };
        int c[4];
        for (k = 0; k < 4; ++k) {
            LbState a;
            LbReset(&a);
            for (i = 0; i < 72 * 60; ++i) LbAdvance(&a, 1.0f / 60.0f, kG[k][0], kG[k][1]);
            c[k] = a.n;
        }
        printf("breaths in 72 s: calm %d, near death %d, running %d, half hurt %d\n", c[0], c[1], c[2], c[3]);
        CHECK(c[0] >= 20 && c[0] <= 21 && c[1] >= 34 && c[1] <= 36 && c[2] == c[1] && c[3] > c[0] && c[3] < c[1], "the rhythm is off");
    }
    // one breath: empty, out, dry from its edge inwards, gone but for the drops; bigger when hurt
    for (k = 0; k < 2; ++k) {
        static LbFrame f;
        LbState a;
        float e[5], mid[5];
        static const float kT[5] = { 0.0f, 1.0f, 2.2f, 3.3f, 9.0f };
        LbReset(&a);
        LbBuild(&a, 1280.0f, 1.0f, &f);
        CHECK(Fogged(&f, 0.0f) == 0.0f && f.beads == 0, "not empty after a reset");
        while (!a.n) LbStep1(&a, (float)k);
        for (i = 0; i < 5; ++i) {
            while (a.step < a.b[0].born + (int)(kT[i] * LB_HZ)) a.phase = 0.0f, LbStep1(&a, (float)k);
            LbBuild(&a, 1280.0f, 1.0f, &f);
            e[i] = Fogged(&f, 0.03f), mid[i] = f.a[11][4];
        }
        printf("one breath, effort %d: fogged mesh corners at 0 / 1 / 2.2 / 3.3 / 9 s: %.0f %.0f %.0f %.0f %.0f; its middle %.2f %.2f %.2f %.2f %.2f\n", k, e[0], e[1], e[2], e[3], e[4], mid[0], mid[1], mid[2], mid[3], mid[4]);
        CHECK(e[0] == 0.0f && e[1] > 25.0f && e[2] < e[1] && e[3] < e[2] && e[4] == 0.0f, "it does not grow and dry");
        CHECK(mid[2] > 0.55f * mid[1] && e[2] < 0.9f * e[1], "it does not dry from the edge first");
        CHECK(f.beads == 0, "drops stay for ever");
    }
    // no jumps: the fog changes little from step to step, also when the effort swings
    {
        static LbFrame f, g;
        LbState a;
        float most = 0.0f;
        int x, y;
        LbReset(&a);
        for (i = 0; i < 40 * LB_HZ; ++i) {
            LbStep1(&a, 0.5f + 0.5f * sinf((float)i / (float)LB_HZ * 0.9f));
            LbBuild(&a, 1280.0f, 1.0f, &f);
            for (y = 0; i && y <= LB_NY; ++y) for (x = 0; x <= f.nx; ++x) if (fabsf(f.a[y][x] - g.a[y][x]) > most) most = fabsf(f.a[y][x] - g.a[y][x]);
            g = f;
        }
        printf("the largest change of the fog in one step (1/120 s): %.3f\n", most);
        CHECK(most < 0.06f, "the fog jumps by %.3f in one step", most);
    }
    // every screen, strength, effort and filter: budget, bounds, the middle third, the blend states
    {
        int mq = 0, md = 0, mc = 0, frames = 0, seen = 0;
        double tmax = 0.0, tsum = 0.0;
        float mr = 0.0f;
        for (s = 0; s < (int)(sizeof kScr / sizeof kScr[0]); ++s)
            for (k = 0; k < 12; ++k) {
                static const int kF[4] = { FXF_NONE, FXF_THERMAL, FXF_NV, FXF_SKETCH };
                d = Drive((k & 1) ? 1.0f : 0.0f, k == 4 ? 1.0f : 0.0f, k % 3 == 0 ? 0.6f : k % 3 == 1 ? 1.0f : 1.4f, kF[k >> 1 & 3], kScr[s][0], kScr[s][1]);
                kLensBreath.reset(0);
                d.dt = 1.0f / 30.0f;
                for (i = 0; i < 30 * 12; ++i) {
                    int x, y;
                    kLensBreath.step(&d);
                    t0 = Ms();
                    Frame(&d);
                    t0 = Ms() - t0;
                    if (t0 > tmax) tmax = t0;
                    tsum += t0, ++frames, seen += g_quads > 0;
                    if (g_quads > mq) mq = g_quads;
                    if (g_draws > md) md = g_draws;
                    if (g_copies > mc) mc = g_copies;
                    if (g_maxX / d.w > mr) mr = g_maxX / d.w;
                    for (y = 0; y <= LB_NY; ++y)
                        for (x = 0; x <= g_lbFrame.nx; ++x) {
                            const float a = g_lbFrame.a[y][x], r = g_lbFrame.rim[y][x];
                            if (!(a >= 0.0f && a <= 1.0f && r >= 0.0f && r <= 1.0f) || ((y == 0 || x == g_lbFrame.nx) && (a > 0.0f || r > 0.0f))) ++g_badVtx;
                        }
                }
            }
        printf("%d frames, 11 screens (4:3 to 32:9, 720 to 2160 lines): at most %d quads, %d batches, %d copies; furthest right %.4f of the width; CPU %.3f ms a frame, worst %.3f\n", frames, mq, md, mc, mr, tsum / frames, tmax);
        CHECK(mq <= 2500 && md <= 8 && mc <= 2, "over the budget");
        CHECK(mr <= 1.0f / 3.0f + 1e-4f, "it reaches the middle third");
        CHECK(!g_badState, "%d draws with wrong states", g_badState);
        CHECK(!g_badVtx, "%d bad vertices / opacities", g_badVtx);
        CHECK(seen > frames * 7 / 10, "drawn in %d of %d frames only", seen, frames);
    }
    // the filters, failures, pause, reset, the preview's own state
    d = Drive(1.0f, 0.0f, 1.0f, FXF_NONE, 1280, 720);
    d.dt = 1.0f / 60.0f;
    kLensBreath.reset(0), kLensBreath.reset(1);
    for (i = 0; i < 360; ++i) kLensBreath.step(&d);
    CHECK(g_lbState[1].step == 0, "the game's step moved the preview");
    n = g_lbState[0].step, d.dt = 0.0f;
    kLensBreath.step(&d);
    d.dt = (float)sqrt(-1.0);
    kLensBreath.step(&d);
    CHECK(g_lbState[0].step == n, "it moves while paused");
    Frame(&d);
    printf("6 s near death: %d quads, %d batches, %d copies\n", g_quads, g_draws, g_copies);
    k = g_draws;
    CHECK(g_draws > 0, "nothing drawn");
    for (i = 0; i < FXF_N; ++i) {
        d.filter = i;
        g_draws = 0, kLensBreath.over(g_dev, &d);
        CHECK((g_draws > 0) == (i == FXF_THERMAL), "after filter %d: %d draws", i, g_draws);
        g_draws = 0, kLensBreath.draw(g_dev, &d);
        CHECK((g_draws > 0) == (i != FXF_GHOST), "under filter %d: %d draws", i, g_draws);
    }
    d.filter = 0;
    // v3.99.0 LENS: no frame copy: the fog and the drops without the refraction, never nothing; also when none was ever made (no size known yet)
    {
        static const int kF[4] = { FXF_NONE, FXF_THERMAL, FXF_NV, FXF_NVMONO };
        for (i = 0; i < 4; ++i) {
            d.filter = kF[i], g_failCopy = 1, g_rnTw = g_rnTh = 0.0f, g_badState = g_badVtx = 0, Frame(&d);
            CHECK(g_draws >= 2 && g_draws < k + (kF[i] == FXF_THERMAL) && g_quads > 100 && !g_copies && !g_badState && !g_badVtx, "filter %d, no frame copy: %d draws, %d quads, %d wrong states, %d bad vertices", kF[i], g_draws, g_quads, g_badState, g_badVtx);
            CHECK(g_tex[1] == NULL || g_tss[1][1] == 1, "stage 1 is left on");
        }
        d.filter = FXF_GHOST, Frame(&d);
        CHECK(!g_draws, "Spirit Vision, no frame copy: %d draws", g_draws);
        d.filter = 0;
    }
    g_failCopy = 0, g_failRecopy = 1, Frame(&d);
    CHECK(g_draws == k && g_copies == 1 && !g_badState, "the second copy failed: %d draws", g_draws);
    g_failRecopy = 0;
    g_logs = 0, g_failTex = 1;
    for (i = 0; i < 5; ++i) CHECK(!kLensBreath.ready(g_dev), "ready without a texture");
    Frame(&d);
    CHECK(!g_draws && !g_copies && g_logs == 1, "no texture: %d draws, %d log lines", g_draws, g_logs);
    g_failTex = 0;
    CHECK(kLensBreath.ready(g_dev), "does not come back");
    kLensBreath.reset(0);
    Frame(&d);
    CHECK(!g_draws, "drawn after a reset");
    d.preview = 1, d.dt = 0.05f;
    for (i = 0; i < 100; ++i) kLensBreath.step(&d);
    CHECK(g_lbState[1].step == 600 && g_lbState[0].step == 0, "the preview has no state of its own (%d, %d)", g_lbState[1].step, g_lbState[0].step);
    printf("%s: %d checks, %d failed\n", g_fail ? "FAILED" : "PASS", g_checks, g_fail);
    return g_fail != 0;
}
