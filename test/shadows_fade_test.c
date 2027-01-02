// shadows_fade_test.c: queued S1: a figure's shadow changes its light softly (shadows_fade.inc), over the whole mod source. The game's memory
// 0x400000..0x1400000 is a block with the stock exe's sections in it (the program starts itself a second time to get it), so the shadows are the
// game's own: ModelDrawShadow 0x55C860, the choice of the light 0x55D500, the volumes 0x424E80 .. 0x425700, the composite 0x55F660, its camera
// 0x41D1D0. The device is a small software Direct3D 8: triangles with depth (SH4's backwards one) and stencil, the few stage and blend modes used,
// the three shaders of the soft edge. Stand-ins in the exe: 0x55C090 (the figure's place: model + 0x10), the two buffer makers 0x4174F0 / 0x417410,
// D3DXMatrixTranspose 0x58300A.
// The first half says nothing of S1's names, so it builds on a tree without it (there "the shadow jumps" fails). The clock is the test's.
// Arguments: strip <file> [pose] = pictures over a change, raw; cost <pose> = the time a change takes. Without: the checks.
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
static LONGLONG g_now = 10000000;  // 10 MHz
static int g_realClock;
static BOOL WINAPI RealQpc(LARGE_INTEGER *q) { return QueryPerformanceCounter(q); }
static BOOL WINAPI RealQpf(LARGE_INTEGER *q) { return QueryPerformanceFrequency(q); }
static BOOL WINAPI TestQpc(LARGE_INTEGER *q) { if (g_realClock) return RealQpc(q); q->QuadPart = g_now; return TRUE; }
static BOOL WINAPI TestQpf(LARGE_INTEGER *q) { if (g_realClock) return RealQpf(q); q->QuadPart = 10000000; return TRUE; }
static UINT TestGpi(const char *sect, const char *key, int def, const char *path) { (void)sect, (void)path; return !strcmp(key, "Preview") ? 0u : (UINT)def; }
static DWORD TestGpps(const char *sect, const char *key, const char *def, char *out, DWORD n, const char *path) { (void)sect, (void)key, (void)path; strcpy_s(out, n, def ? def : ""); return (DWORD)strlen(out); }
#define QueryPerformanceCounter TestQpc
#define QueryPerformanceFrequency TestQpf
#define GetPrivateProfileIntA TestGpi
#define GetPrivateProfileStringA TestGpps
#include "../src/sh4windowmod.c"
static int g_bad, g_n;
#define CK(c, ...) do { ++g_n; if (!(c)) { ++g_bad; printf("FAILED line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define D(a) (*(DWORD *)(ULONG_PTR)(a))
#define F(a) ((float *)(ULONG_PTR)(a))

// ---------------------------------------------------------------- the device
#define WMAX 640
#define HMAX 360
static int W = 240, H = 136;
typedef struct Surf { void **vt; int w, h, depth; DWORD *px; float *z; BYTE *st; } Surf;
typedef struct { void **vt; Surf s; } Tex;
typedef struct { void **vt; BYTE *mem; } Buf;
static struct { void **vt; } g_dev;
static void *g_vt[100], *g_vtS[32], *g_vtT[32], *g_vtB[32];
static DWORD g_rs[256], g_ts[8][32], g_vs, g_ps;
static float g_c[96][4], g_pscK[8][4];
static Surf *g_rt, *g_ds, g_back, g_depth;
static Tex g_mask, g_pool[16];
static int g_poolN, g_dips, g_volDraws, g_clears, g_ups, g_noDraw, g_failGet, g_fails, g_locks, g_failClear, g_failUp;
static const int *g_only;  // a refusal counts only while this is not 0
static void *g_tex[4], *g_vb, *g_ib;
static UINT g_stride, g_base;
static Viewport8 g_vp;
static unsigned g_hash;  // of every call that changes or draws
static void Hash(const void *p, int n) { if (g_noDraw) return; { const BYTE *b = (const BYTE *)p; while (n--) g_hash = (g_hash ^ *b++) * 16777619u; } }
static void Hash3(DWORD a, DWORD b, DWORD c) { DWORD v[3]; v[0] = a, v[1] = b, v[2] = c; Hash(v, 12); }
static BYTE g_thunk[100][12];
static void __cdecl Trap(int k) { printf("FAILED: the device has no method %d\n", k); ExitProcess(3); }
static ULONG __stdcall URef(void *o) { (void)o; return 1; }
typedef struct { float x, y, z, w; DWORD c; float u, v, t[4][2]; } Vx;
static BYTE U8(float v) { return (BYTE)(v <= 0 ? 0 : v >= 1 ? 255 : (int)(v * 255.0f + 0.5f)); }
static void Texel(const Surf *s, float u, float v, float o[4])  // bilinear, clamp
{
    const float x = u * s->w - 0.5f, y = v * s->h - 0.5f;
    const int x0 = (int)floorf(x), y0 = (int)floorf(y);
    int i, j, k;
    o[0] = o[1] = o[2] = o[3] = 0;
    for (j = 0; j < 2; ++j)
        for (i = 0; i < 2; ++i) {
            const int xx = x0 + i < 0 ? 0 : x0 + i >= s->w ? s->w - 1 : x0 + i, yy = y0 + j < 0 ? 0 : y0 + j >= s->h ? s->h - 1 : y0 + j;
            const float q = (i ? x - x0 : 1 - (x - x0)) * (j ? y - y0 : 1 - (y - y0));
            const DWORD p = s->px[yy * s->w + xx];
            if (q > 0) for (k = 0; k < 4; ++k) o[k] += q * (float)(p >> (k == 3 ? 24 : 16 - 8 * k) & 255) / 255.0f;
        }
}
static float Arg(DWORD a, int k, const float dif[4], const float tex[4])
{
    const DWORD tf = g_rs[60];
    return a == 0 ? dif[k] : a == 2 ? tex[k] : a == 3 ? (float)(tf >> (k == 3 ? 24 : 16 - 8 * k) & 255) / 255.0f : 0;
}
static int Cmp(DWORD f, double a, double b) { return f == 8 || (f == 2 && a < b) || (f == 3 && a == b) || (f == 4 && a <= b) || (f == 5 && a > b) || (f == 6 && a != b) || (f == 7 && a >= b); }
static void Sten(BYTE *s, DWORD op)
{
    const BYTE wm = (BYTE)g_rs[59];
    BYTE v = *s;
    if (op == 2) v = 0; else if (op == 3) v = (BYTE)g_rs[57]; else if (op == 6) v = (BYTE)~v; else if (op == 7) ++v; else if (op == 8) --v; else if (op != 1) Trap(200 + op);
    *s = (BYTE)((*s & ~wm) | (v & wm));
}
static void Pixel(int x, int y, float z, const Vx *v, const float b[3])
{
    const int at = y * g_rt->w + x;
    float dif[4], tex[4] = { 1, 1, 1, 1 }, src[4], dst[4];
    BYTE *st = g_ds && g_rs[52] ? &g_ds->st[y * g_ds->w + x] : NULL;
    int k, zok;
    DWORD p;
    if (st && !Cmp(g_rs[56], g_rs[57] & g_rs[58] & 255, *st & g_rs[58] & 255)) { Sten(st, g_rs[53]); return; }
    zok = !g_ds || !g_rs[7] || Cmp(g_rs[23], z, g_ds->z[y * g_ds->w + x]);
    if (st) Sten(st, zok ? g_rs[55] : g_rs[54]);
    if (!zok) return;
    if (g_ds && g_rs[7] && g_rs[14]) g_ds->z[y * g_ds->w + x] = z;
    if (!(g_rs[168] & 15)) return;
    for (k = 0; k < 4; ++k) dif[k] = (float)(v[0].c >> (k == 3 ? 24 : 16 - 8 * k) & 255) / 255.0f;
    if (g_ps) {  // the soft edge's three
        const DWORD *fn = (const DWORD *)(ULONG_PTR)g_ps;
        float m = 0, mb = 0;  // v3.93.1 BODY: mb: the blue
        int t;
        for (t = 0; t < 4; ++t) {
            Texel(&((Tex *)g_tex[t])->s, b[0] * v[0].t[t][0] + b[1] * v[1].t[t][0] + b[2] * v[2].t[t][0], b[0] * v[0].t[t][1] + b[1] * v[1].t[t][1] + b[2] * v[2].t[t][1], tex);
            m += tex[3] / 4, mb += tex[2] / 4;
        }
        if (fn == kPsShNorm) m = m * g_pscK[1][3] * 32 > 1 ? 1 : m * g_pscK[1][3] * 32;
        if (fn == kPsShComp) { for (k = 0; k < 3; ++k) src[k] = g_pscK[2][k]; src[3] = g_pscK[1][3] * (m + m * (1 - m)); }
        else src[0] = src[1] = src[2] = fn == kPsShNorm ? (mb * g_pscK[1][2] * 32 > 1 ? 1 : mb * g_pscK[1][2] * 32) : mb, src[3] = m;
#ifdef LAN_MARK
        if (fn == kShFigPs) src[0] = src[1] = src[2] = src[3] = ShFigT(m, mb);
#endif
    } else {
        if (g_tex[0]) Texel(&((Tex *)g_tex[0])->s, b[0] * v[0].u + b[1] * v[1].u + b[2] * v[2].u, b[0] * v[0].v + b[1] * v[1].v + b[2] * v[2].v, tex);
        for (k = 0; k < 4; ++k) {
            const DWORD *s = g_ts[0] + (k == 3 ? 3 : 0);
            const float a = Arg(s[2], k, dif, tex), c = s[1] == 2 ? 1 : Arg(s[3], k, dif, tex);
            if (s[1] != 2 && (s[1] < 4 || s[1] > 6)) Trap(300 + s[1]);
            src[k] = a * c * (s[1] == 6 ? 4 : s[1] == 5 ? 2 : 1), src[k] = src[k] > 1 ? 1 : src[k];
        }
    }
    p = g_rt->px[at];
    if (g_rs[27])
        for (k = 0; k < 4; ++k) {
            float fs, fd;
            const float sa = U8(src[3]) / 255.0f;
            dst[k] = (float)(p >> (k == 3 ? 24 : 16 - 8 * k) & 255) / 255.0f;
            fs = g_rs[19] == 2 ? 1 : g_rs[19] == 5 ? sa : 0, fd = g_rs[20] == 2 ? 1 : g_rs[20] == 6 ? 1 - sa : 0;
            if (g_rs[171] == 5) { if (dst[k] > src[k]) src[k] = dst[k]; }
            else src[k] = src[k] * fs + dst[k] * fd;
        }
    for (k = 0; k < 4; ++k)
        if (g_rs[168] >> (k == 3 ? 3 : k) & 1) {
            const int sh = k == 3 ? 24 : 16 - 8 * k;
            p = (p & ~(255u << sh)) | (DWORD)U8(src[k]) << sh;
        }
    g_rt->px[at] = p;
}
static void Tri(const Vx *v)  // screen space (x, y the pixel centres at whole numbers), z
{
    LONGLONG X[3], Y[3], ar, row[3], sx[3], sy[3], edge[3];
    int i, x, y, x0, y0, x1, y1;
    Vx o[3];
    for (i = 0; i < 3; ++i) X[i] = (LONGLONG)floor(v[i].x * 256.0 + 0.5), Y[i] = (LONGLONG)floor(v[i].y * 256.0 + 0.5), o[i] = v[i];
    ar = (X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0]);  // > 0: clockwise on the screen
    if (!ar || (g_rs[22] == 2 && ar > 0) || (g_rs[22] == 3 && ar < 0)) return;
    if (ar < 0) { LONGLONG t = X[1]; X[1] = X[2], X[2] = t, t = Y[1], Y[1] = Y[2], Y[2] = t, ar = -ar, o[1] = v[2], o[2] = v[1]; }
    x0 = y0 = 1 << 20, x1 = y1 = -(1 << 20);
    for (i = 0; i < 3; ++i) {
        const int a = (int)(X[i] >> 8), b = (int)(Y[i] >> 8);
        x0 = a < x0 ? a : x0, y0 = b < y0 ? b : y0, x1 = a + 1 > x1 ? a + 1 : x1, y1 = b + 1 > y1 ? b + 1 : y1;
    }
    if (x0 < (int)g_vp.x) x0 = (int)g_vp.x;
    if (y0 < (int)g_vp.y) y0 = (int)g_vp.y;
    if (x1 > (int)(g_vp.x + g_vp.w) - 1) x1 = (int)(g_vp.x + g_vp.w) - 1;
    if (y1 > (int)(g_vp.y + g_vp.h) - 1) y1 = (int)(g_vp.y + g_vp.h) - 1;
    if (x0 > x1 || y0 > y1) return;
    for (i = 0; i < 3; ++i) {
        const int p = (i + 1) % 3, q = (i + 2) % 3;
        const LONGLONG dx = X[q] - X[p], dy = Y[q] - Y[p];
        row[i] = dx * ((LONGLONG)y0 * 256 - Y[p]) - dy * ((LONGLONG)x0 * 256 - X[p]), sx[i] = -dy * 256, sy[i] = dx * 256;
        edge[i] = dy < 0 || (!dy && dx > 0) ? 0 : 1;  // a pixel on an edge belongs to one side
    }
    for (y = y0; y <= y1; ++y, row[0] += sy[0], row[1] += sy[1], row[2] += sy[2]) {
        LONGLONG e0 = row[0], e1 = row[1], e2 = row[2];
        for (x = x0; x <= x1; ++x, e0 += sx[0], e1 += sx[1], e2 += sx[2])
            if (e0 >= edge[0] && e1 >= edge[1] && e2 >= edge[2]) {
                float b[3];
                b[0] = (float)((double)e0 / (double)ar), b[1] = (float)((double)e1 / (double)ar), b[2] = (float)((double)e2 / (double)ar);
                Pixel(x, y, b[0] * o[0].z + b[1] * o[1].z + b[2] * o[2].z, o, b);
            }
    }
}
static void ClipTri(const float c[3][4], DWORD col)  // clip space: 0 <= z <= w, then the viewport
{
    float a[12][4], b[12][4];
    int n = 3, i, k, p;
    memcpy(a, c, sizeof(float) * 12);
    for (p = 0; p < 3; ++p) {
        int m = 0;
        for (i = 0; i < n; ++i) {
            const float *u = a[i], *w = a[(i + 1) % n];
            const float du = p == 0 ? u[3] - 1e-3f : p == 1 ? u[3] - u[2] : u[2], dw = p == 0 ? w[3] - 1e-3f : p == 1 ? w[3] - w[2] : w[2];
            if (du >= 0) memcpy(b[m++], u, 16);
            if ((du >= 0) != (dw >= 0)) {  // the same point whichever way the edge runs
                const float *s = du >= 0 ? u : w, *e = du >= 0 ? w : u, ds = du >= 0 ? du : dw, de = du >= 0 ? dw : du, t = ds / (ds - de);
                for (k = 0; k < 4; ++k) b[m][k] = s[k] + t * (e[k] - s[k]);
                ++m;
            }
        }
        memcpy(a, b, sizeof(float) * 4 * m), n = m;
        if (n < 3) return;
    }
    for (i = 2; i < n; ++i) {
        const int id[3] = { 0, i - 1, i };
        Vx v[3];
        memset(v, 0, sizeof v);
        for (k = 0; k < 3; ++k) {
            const float *q = a[id[k]];
            v[k].x = g_vp.x + (q[0] / q[3] + 1) * 0.5f * g_vp.w, v[k].y = g_vp.y + (1 - q[1] / q[3]) * 0.5f * g_vp.h, v[k].z = q[2] / q[3], v[k].c = col;
        }
        Tri(v);
    }
}
static HRESULT __stdcall DSetRs(void *d, DWORD s, DWORD v) { (void)d; g_rs[s & 255] = v; Hash3(50, s, v); return 0; }
static HRESULT __stdcall DGetRs(void *d, DWORD s, DWORD *v) { (void)d; if (g_failGet && !--g_failGet) return E_FAIL; *v = g_rs[s & 255]; return 0; }
static HRESULT __stdcall DSetTs(void *d, DWORD s, DWORD t, DWORD v) { (void)d; g_ts[s & 7][t & 31] = v; Hash3(63 + (s << 8), t, v); return 0; }
static HRESULT __stdcall DGetTs(void *d, DWORD s, DWORD t, DWORD *v) { (void)d; *v = g_ts[s & 7][t & 31]; return 0; }
static HRESULT __stdcall DSetTex(void *d, DWORD s, void *t) { (void)d; g_tex[s & 3] = t; Hash3(61, s, (DWORD)(ULONG_PTR)t); return 0; }
static HRESULT __stdcall DGetTex(void *d, DWORD s, void **t) { (void)d; *t = g_tex[s & 3]; return 0; }
static HRESULT __stdcall DSetVs(void *d, DWORD v) { (void)d; g_vs = v; Hash3(76, v, 0); return 0; }
static HRESULT __stdcall DGetVs(void *d, DWORD *v) { (void)d; *v = g_vs; return 0; }
static HRESULT __stdcall DSetPs(void *d, DWORD v) { (void)d; g_ps = v; Hash3(88, v, 0); return 0; }
static HRESULT __stdcall DGetPs(void *d, DWORD *v) { (void)d; *v = g_ps; return 0; }
static HRESULT __stdcall DMakePs(void *d, const DWORD *fn, DWORD *h) { (void)d; *h = (DWORD)(ULONG_PTR)fn; return 0; }
static HRESULT __stdcall DVsc(void *d, DWORD r, const void *v, DWORD n) { (void)d; memcpy(g_c[r], v, 16 * n); Hash3(79, r, n), Hash(v, 16 * (int)n); return 0; }
static HRESULT __stdcall DPsc(void *d, DWORD r, const void *v, DWORD n) { (void)d; memcpy(g_pscK[r], v, 16 * n); return 0; }
static HRESULT __stdcall DGetPsc(void *d, DWORD r, void *v, DWORD n) { (void)d; memcpy(v, g_pscK[r], 16 * n); return 0; }
static HRESULT __stdcall DSetVp(void *d, const Viewport8 *v) { (void)d; g_vp = *v; Hash(v, sizeof *v); return 0; }
static HRESULT __stdcall DGetVp(void *d, Viewport8 *v) { (void)d; *v = g_vp; return 0; }
static HRESULT __stdcall DSetRt(void *d, void *rt, void *ds) { (void)d; if (rt) g_rt = (Surf *)rt; g_ds = (Surf *)ds; g_vp.x = g_vp.y = 0, g_vp.w = g_rt->w, g_vp.h = g_rt->h, g_vp.minZ = 0, g_vp.maxZ = 1; Hash3(31, (DWORD)(ULONG_PTR)rt, (DWORD)(ULONG_PTR)ds); return 0; }
static HRESULT __stdcall DGetRt(void *d, void **o) { (void)d; *o = g_rt; return 0; }
static HRESULT __stdcall DGetDs(void *d, void **o) { (void)d; *o = g_ds; return g_ds ? 0 : E_FAIL; }
static HRESULT __stdcall DClear(void *d, DWORD n, const void *r, DWORD f, DWORD c, float z, DWORD s)
{
    int i;
    (void)d, (void)n, (void)r, (void)z;
    ++g_clears, Hash3(36, f, c);
    if (g_only && *g_only && g_failClear && !--g_failClear) return E_FAIL;
    if (f & 1) for (i = 0; i < g_rt->w * g_rt->h; ++i) g_rt->px[i] = c;
    if (f & 4) memset(g_ds->st, (int)s, (size_t)(g_ds->w * g_ds->h));
    return 0;
}
static HRESULT __stdcall DSetStream(void *d, UINT n, void *b, UINT s) { (void)d, (void)n; g_vb = b, g_stride = s; Hash3(83, (DWORD)(ULONG_PTR)b, s); return 0; }
static HRESULT __stdcall DGetStream(void *d, UINT n, void **b, UINT *s) { (void)d, (void)n; *b = g_vb, *s = g_stride; return 0; }
static HRESULT __stdcall DSetIx(void *d, void *b, UINT s) { (void)d; g_ib = b, g_base = s; Hash3(85, (DWORD)(ULONG_PTR)b, s); return 0; }
static HRESULT __stdcall DGetIx(void *d, void **b, UINT *s) { (void)d; *b = g_ib, *s = g_base; return 0; }
static HRESULT __stdcall DDip(void *d, DWORD t, UINT lo, UINT nv, UINT start, UINT count)
{
    const float *v = (const float *)((Buf *)g_vb)->mem;
    const WORD *ix = (const WORD *)((Buf *)g_ib)->mem + start;
    UINT i;
    int k, j;
    (void)d, (void)t, (void)lo;
    ++g_dips, Hash3(71, nv, count), Hash(v, 16 * (int)nv), Hash(ix, 6 * (int)count);
    if (g_noDraw) return 0;
    for (i = 0; i < count; ++i) {
        float c[3][4];
        for (k = 0; k < 3; ++k) {
            const float *q = v + 4 * ix[3 * i + k];
            for (j = 0; j < 4; ++j) c[k][j] = q[0] * g_c[5 + j][0] + q[1] * g_c[5 + j][1] + q[2] * g_c[5 + j][2] + q[3] * g_c[5 + j][3];
        }
        ClipTri((const float(*)[4])c, 0xFFFFFFFFu);
    }
    return 0;
}
static void Fvf(const BYTE *p, DWORD fvf, Vx *v)
{
    memset(v, 0, sizeof *v);
    memcpy(v, p, 20);
    if (fvf == 0x144) memcpy(&v->u, p + 20, 8);
    if (fvf == 0x444) memcpy(v->t, p + 20, 32), v->u = v->t[0][0], v->v = v->t[0][1];
}
static HRESULT __stdcall DDp(void *d, DWORD t, UINT s, UINT n)
{
    UINT i;
    Vx v[3];
    (void)d, (void)t;
    Hash3(70, s, n);
    if (g_noDraw) return 0;
    for (i = 0; i < n; ++i) {
        int k;
        for (k = 0; k < 3; ++k) Fvf(((Buf *)g_vb)->mem + g_stride * (s + 3 * i + k), g_vs, &v[k]);
        Tri(v);
    }
    return 0;
}
static HRESULT __stdcall DUp(void *d, DWORD t, UINT n, const void *p, UINT stride)
{
    Vx v[4], q[3];
    int k;
    (void)d;
    if (t != 5 || n != 2) Trap(172);
    ++g_ups, Hash3(72, stride, g_vs), Hash(p, 4 * (int)stride);
    if (g_only && *g_only && g_failUp && !--g_failUp) return E_FAIL;
    if (g_noDraw) return 0;
    for (k = 0; k < 4; ++k) Fvf((const BYTE *)p + stride * k, g_vs, &v[k]);
    q[0] = v[0], q[1] = v[1], q[2] = v[2], Tri(q);
    q[0] = v[2], q[1] = v[1], q[2] = v[3], Tri(q);
    return 0;
}
static void SurfMake(Surf *s, int w, int h, int depth)
{
    s->vt = g_vtS, s->w = w, s->h = h, s->depth = depth;
    if (depth) s->z = (float *)calloc((size_t)(w * h), 4), s->st = (BYTE *)calloc((size_t)(w * h), 1);
    else s->px = (DWORD *)calloc((size_t)(w * h), 4);
}
static HRESULT __stdcall DMakeTex(void *d, UINT w, UINT h, UINT l, DWORD u, DWORD f, DWORD pool, void **o)
{
    Tex *t = &g_pool[g_poolN++ & 15];
    (void)d, (void)l, (void)u, (void)f, (void)pool;
    t->vt = g_vtT, SurfMake(&t->s, (int)w, (int)h, 0);
    *o = t;
    return 0;
}
static HRESULT __stdcall DNoRt(void *d, UINT w, UINT h, DWORD f, DWORD m, BOOL l, void **o) { (void)d, (void)w, (void)h, (void)f, (void)m, (void)l; *o = NULL; return E_FAIL; }  // (the pixel check's own target: not here)
static HRESULT __stdcall DNoSf(void *d, UINT w, UINT h, DWORD f, void **o) { (void)d, (void)w, (void)h, (void)f; *o = NULL; return E_FAIL; }
static HRESULT __stdcall TDesc(void *t, UINT l, FxSurfDesc8 *o) { (void)l; memset(o, 0, sizeof *o); o->fmt = 21, o->w = (UINT)((Tex *)t)->s.w, o->h = (UINT)((Tex *)t)->s.h; return 0; }
static int g_dsFmt = 75;
static HRESULT __stdcall SDesc(void *s, FxSurfDesc8 *o) { memset(o, 0, sizeof *o); o->fmt = ((Surf *)s)->depth ? (DWORD)g_dsFmt : 21u, o->w = (UINT)((Surf *)s)->w, o->h = (UINT)((Surf *)s)->h; return 0; }
static HRESULT __stdcall TSurf(void *t, UINT l, void **o) { (void)l; *o = &((Tex *)t)->s; return 0; }
static HRESULT __stdcall BLock(void *b, UINT o, UINT n, BYTE **p, DWORD f) { (void)n, (void)f; ++g_locks; *p = ((Buf *)b)->mem + o; return 0; }
static HRESULT __stdcall BUnlock(void *b) { (void)b; return 0; }
static HRESULT __cdecl MakeBuf(void *d, UINT n, DWORD a, DWORD b, DWORD c, void **o, int e)
{
    Buf *u = (Buf *)calloc(1, sizeof *u);
    (void)d, (void)a, (void)b, (void)c, (void)e;
    u->vt = g_vtB, u->mem = (BYTE *)calloc(1, n), *o = u;
    return 0;
}
static float *__stdcall Turn(float *o, const float *m) { float t[16]; int i; for (i = 0; i < 16; ++i) t[i] = m[(i & 3) * 4 + i / 4]; memcpy(o, t, 64); return o; }  // D3DXMatrixTranspose (it asks Windows for the processor first)
static void DevMake(void)
{
    int i;
    for (i = 0; i < 100; ++i) {
        BYTE *t = g_thunk[i];
        const DWORD rel = (DWORD)(ULONG_PTR)Trap - (DWORD)(ULONG_PTR)(t + 10);
        t[0] = 0x68, memcpy(t + 1, &i, 4), t[5] = 0xE8, memcpy(t + 6, &rel, 4), g_vt[i] = t;
        if (i < 32) g_vtS[i] = g_vtT[i] = g_vtB[i] = t;
    }
    VirtualProtect(g_thunk, sizeof g_thunk, PAGE_EXECUTE_READWRITE, (DWORD *)&i);
    g_vtS[1] = g_vtS[2] = g_vtT[1] = g_vtT[2] = g_vtB[1] = g_vtB[2] = g_vt[1] = g_vt[2] = URef;
    g_vtS[8] = SDesc, g_vtT[14] = TDesc, g_vtT[15] = TSurf, g_vtB[11] = BLock, g_vtB[12] = BUnlock;
    g_vt[20] = DMakeTex, g_vt[25] = DNoRt, g_vt[27] = DNoSf, g_vt[31] = DSetRt, g_vt[32] = DGetRt, g_vt[33] = DGetDs, g_vt[36] = DClear, g_vt[40] = DSetVp, g_vt[41] = DGetVp, g_vt[50] = DSetRs, g_vt[51] = DGetRs;
    g_vt[60] = DGetTex, g_vt[61] = DSetTex, g_vt[62] = DGetTs, g_vt[63] = DSetTs, g_vt[70] = DDp, g_vt[71] = DDip, g_vt[72] = DUp, g_vt[76] = DSetVs, g_vt[77] = DGetVs;
    g_vt[79] = DVsc, g_vt[83] = DSetStream, g_vt[84] = DGetStream, g_vt[85] = DSetIx, g_vt[86] = DGetIx, g_vt[87] = DMakePs, g_vt[88] = DSetPs, g_vt[89] = DGetPs, g_vt[91] = DPsc, g_vt[92] = DGetPsc;
    g_dev.vt = g_vt;
    SurfMake(&g_back, W, H, 0), SurfMake(&g_depth, W, H, 1);
    g_mask.vt = g_vtT, SurfMake(&g_mask.s, W, H, 0);
}

// ---------------------------------------------------------------- the world: a floor, a wall, a camera, lamps, figures
static __declspec(align(16)) BYTE g_camera[0x290], g_mod[10][0x100], g_mesh[70000];
static __declspec(align(16)) float g_bind[96][16], g_mats[10][96][16];
static int g_bones, g_figs;
static DWORD g_sky[WMAX * HMAX];
static float g_skyZ[WMAX * HMAX];
static void Box(BYTE **at, BYTE *rec0, int bone, float cx, float cy, float cz, float hx, float hy, float hz)  // a closed box as one record of a shadow file
{
    static const BYTE q[6][4] = { { 0, 2, 3, 1 }, { 4, 5, 7, 6 }, { 0, 1, 5, 4 }, { 2, 6, 7, 3 }, { 0, 4, 6, 2 }, { 1, 3, 7, 5 } };
    BYTE *r = *at, tri[12][4];
    int i, j, k, ne = 0;
    memset(r, 0, 0x200);
    D(r + 8) = 0x38, D(r + 0x10) = 0x100, D(r + 0x18) = 0x40, D(r + 0x1C) = 12, D(r + 0x20) = 0x78, D(r + 0x24) = 8;
    ((WORD *)(r + 0x38))[0] = 1, ((WORD *)(r + 0x38))[1] = (WORD)bone;
    for (i = 0; i < 8; ++i) {
        float *v = F(r + 0x78 + 16 * i);
        v[0] = cx + (i & 1 ? hx : -hx), v[1] = cy + (i & 2 ? hy : -hy), v[2] = cz + (i & 4 ? hz : -hz);
    }
    for (i = 0; i < 6; ++i) {
        const BYTE a[2][3] = { { q[i][0], q[i][1], q[i][2] }, { q[i][0], q[i][2], q[i][3] } };
        for (j = 0; j < 2; ++j) for (k = 0; k < 4; ++k) tri[2 * i + j][k] = k < 3 ? a[j][k] : 0;
    }
    memcpy(r + 0x40, tri, sizeof tri);
    for (i = 0; i < 12; ++i)
        for (k = 0; k < 3; ++k) {
            const BYTE a = tri[i][k], b = tri[i][(k + 1) % 3];
            int m, n;
            for (m = i + 1; m < 12; ++m)
                for (n = 0; n < 3; ++n)
                    if (tri[m][n] == b && tri[m][(n + 1) % 3] == a) r[0x100 + 4 * ne] = a, r[0x101 + 4 * ne] = b, r[0x102 + 4 * ne] = (BYTE)i, r[0x103 + 4 * ne] = (BYTE)m, ++ne;
        }
    D(r + 0x14) = (DWORD)ne;
    (void)rec0;
    *at += 0x200;
}
static void Mesh(const char *pose)  // a man of nine boxes, or the game's own shadow file in one of its poses
{
    int i;
    BYTE *at = g_mesh + 0x40;
    FILE *h = pose ? fopen(pose, "rb") : NULL;
    memset(g_mesh, 0, sizeof g_mesh);
    if (h) {
        unsigned n[2];
        fread(n, 4, 2, h), fread(g_bind, 64, n[0], h), fread(g_mesh, 1, n[1], h), fclose(h);
        g_bones = (int)n[0];
        return;
    }
    g_bones = 9;
    for (i = 0; i < 96; ++i) memset(g_bind[i], 0, 64), g_bind[i][0] = g_bind[i][5] = g_bind[i][10] = g_bind[i][15] = 1;
    D(g_mesh) = 0x0FC07000, D(g_mesh + 0xC) = 9, D(g_mesh + 0x10) = 0x1C, D(g_mesh + 0x14) = 9, D(g_mesh + 0x18) = 0x4000;
    for (i = 0; i < 9; ++i) memcpy(g_mesh + 0x4000 + 64 * i, g_bind[i], 64);
    for (i = 0; i < 9; ++i) D(g_mesh + 0x1C + 4 * i) = 0x40 + 0x200 * i;
    Box(&at, 0, 0, 0, -205, 0, 26, 45, 14), Box(&at, 0, 1, 0, -285, 0, 13, 16, 13), Box(&at, 0, 2, -14, -125, 0, 10, 40, 10), Box(&at, 0, 3, 14, -125, 0, 10, 40, 10);
    Box(&at, 0, 4, -14, -45, 0, 9, 45, 9), Box(&at, 0, 5, 14, -45, 0, 9, 45, 9), Box(&at, 0, 6, -36, -210, 0, 7, 36, 7), Box(&at, 0, 7, 36, -210, 0, 7, 36, 7), Box(&at, 0, 8, 0, -8, 12, 24, 8, 20);
}
static void Place(int i, float x, float z)
{
    BYTE *m = g_mod[i];
    int b;
    F(m + 0x10)[0] = x, F(m + 0x10)[1] = -170, F(m + 0x10)[2] = z;
    for (b = 0; b < g_bones; ++b) memcpy(g_mats[i][b], g_bind[b], 64), g_mats[i][b][12] += x, g_mats[i][b][14] += z;
}
static void Model(int i, float x, float z)
{
    BYTE *m = g_mod[i];
    memset(m, 0, 0x100);
    D(m + 0xB4) = 1, D(m + 0xC0) = D(m + 0xD8) = (DWORD)(ULONG_PTR)g_mats[i], D(m + 0xD4) = (DWORD)(ULONG_PTR)g_mesh;
    Place(i, x, z);
}
static void LampAt(int i, float x, float y, float z, float r)  // a shadow light of the room
{
    BYTE *s = (BYTE *)(ULONG_PTR)(0x12E5A80 + 0xC0 * i);
    memset(s, 0, 0xC0);
    F(s)[0] = F(s)[1] = F(s)[2] = 1, F(s + 0x20)[0] = x, F(s + 0x20)[1] = y, F(s + 0x20)[2] = z, F(s + 0x20)[3] = 1;
    D(s + 0x30) = 3, F(s + 0x38)[0] = r, D(s + 0xB4) = 0x80000000u | i, s[0xB8] = 1, s[0xBA] = 1;
}
static void LampOff(int i) { memset((void *)(ULONG_PTR)(0x12E5A80 + 0xC0 * i), 0, 0xC0); }
static void Camera(float ex, float ey, float ez, float yaw, float pitch)
{
    float *w = F(g_camera);
    const float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch);
    ((void(__cdecl *)(void *))0x41D150)(g_camera);
    F(g_camera + 0x40)[0] = 0.9f, F(g_camera + 0x48)[0] = (float)W / (float)H;
    w[0] = cy, w[1] = 0, w[2] = -sy, w[3] = 0;                   // right
    w[4] = -sy * sp, w[5] = cp, w[6] = -cy * sp, w[7] = 0;       // down
    w[8] = sy * cp, w[9] = sp, w[10] = cy * cp, w[11] = 0;       // forward
    w[12] = ex, w[13] = ey, w[14] = ez, w[15] = 1;
    D(g_camera + 0x280) |= 1;
    D(0xF2A848) = (DWORD)(ULONG_PTR)g_camera;
}
static void WorldTri(const float m[16], const float *a, const float *b, const float *c, DWORD col)
{
    const float *p[3];
    float q[3][4];
    int k, j;
    p[0] = a, p[1] = b, p[2] = c;
    for (k = 0; k < 3; ++k) for (j = 0; j < 4; ++j) q[k][j] = p[k][0] * m[j] + p[k][1] * m[4 + j] + p[k][2] * m[8 + j] + m[12 + j];
    ClipTri((const float(*)[4])q, col);
}
static float g_sceneM[16];
static int g_hide;  // figures that throw a shadow and are not drawn
static void FigTris(int i)
{
    const float *const m = g_sceneM;
    int r, t, k;
        for (r = 0; r < (int)D(g_mesh + 0xC); ++r) {
            const BYTE *rec = g_mesh + D(g_mesh + D(g_mesh + 0x10) + 4 * r), *tr = rec + D(rec + 0x18);
            const WORD *map = (const WORD *)(rec + D(rec + 8));
            static float v[256][3];
            for (k = 0; k < (int)D(rec + 0x24); ++k) {
                const float *p = F(rec + D(rec + 0x20) + 16 * k), *b = g_mats[i][map[1 + *(const short *)(p + 3) / 4]];
                for (t = 0; t < 3; ++t) v[k][t] = p[0] * b[t] + p[1] * b[4 + t] + p[2] * b[8 + t] + b[12 + t];
            }
            for (t = 0; t < (int)D(rec + 0x1C); ++t, tr += 4) if (!tr[3]) {
                const float *a = v[tr[0]], *b = v[tr[1]], *c = v[tr[2]];
                const float nx = (b[1] - a[1]) * (c[2] - a[2]) - (b[2] - a[2]) * (c[1] - a[1]), ny = (b[2] - a[2]) * (c[0] - a[0]) - (b[0] - a[0]) * (c[2] - a[2]), nz = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]);
                const int sh = 60 + (int)(30 * (nx - 2 * nz - ny) / (2.5f * sqrtf(nx * nx + ny * ny + nz * nz) + 1e-9f));
                WorldTri(m, a, b, c, 0xFF000000 | (DWORD)sh * 0x010101);
            }
        }
}
static void Scene(void)  // the picture before the shadows, kept (colour and depth)
{
    static const float f[4][3] = { { -1500, 0, -200 }, { 1500, 0, -200 }, { -1500, 0, 900 }, { 1500, 0, 900 } }, w[4][3] = { { -1500, 0, 900 }, { 1500, 0, 900 }, { -1500, -1500, 900 }, { 1500, -1500, 900 } };
    float m[16];
    int i;
    D(0xF2A844) = 0x12E5A80;
    ((int(__cdecl *)(void *))0x424A30)(g_mod[0] + 0xD4);  // (the game's own matrix of the volumes, for the scene too)
    memcpy(m, (void *)0xF29040, 64);
    memset(g_rs, 0, sizeof g_rs);
    g_rs[7] = 1, g_rs[14] = 1, g_rs[23] = 7, g_rs[22] = 1, g_rs[168] = 7, g_ps = 0, g_vs = 0x44, g_tex[0] = NULL, g_ts[0][1] = g_ts[0][4] = 2, g_ts[0][2] = g_ts[0][5] = 0;
    DSetRt(NULL, &g_back, &g_depth);
    for (i = 0; i < W * H; ++i) g_back.px[i] = 0, g_depth.z[i] = 0;
    WorldTri(m, f[0], f[1], f[2], 0xFFA89C88), WorldTri(m, f[2], f[1], f[3], 0xFFA89C88);
    WorldTri(m, w[0], w[1], w[2], 0xFF8C8478), WorldTri(m, w[2], w[1], w[3], 0xFF8C8478);
    memcpy(g_sceneM, m, 64);
    for (i = 0; i < g_figs; ++i) if (!(g_hide >> i & 1)) FigTris(i);
    memcpy(g_sky, g_back.px, 4 * (size_t)(W * H)), memcpy(g_skyZ, g_depth.z, 4 * (size_t)(W * H));
    memset(g_rs, 0, sizeof g_rs);
    g_rs[7] = 1, g_rs[14] = 1, g_rs[23] = 7, g_rs[22] = 1, g_rs[168] = 15, g_rs[171] = 1, g_rs[27] = 0, g_rs[19] = 5, g_rs[20] = 6, g_rs[59] = g_rs[58] = 0xFF, g_rs[60] = 0x11223344;
}
// v3.93.1 BODY: the figures drawn (once more, on the same pixels) between the two calls the mod has round the game's draw of a figure
static int g_dark, g_loop;  // g_loop: v3.99.0 SHADOW: the figures by the game's loop 0x52AF60
static BYTE *g_taskOf[2];
static __declspec(align(16)) BYTE g_file[2][0x80];
static void Figures(void)
{
    DWORD rs[256];
    int i;
    g_drkF.frame = g_fxFrame, g_drkF.act = 1;
    memcpy(rs, g_rs, sizeof rs);
    for (i = 0; i < g_figs; ++i) {
        const DWORD tex = (DWORD)(ULONG_PTR)g_tex[0], t1 = g_ts[0][1], t2 = g_ts[0][2], t4 = g_ts[0][4], t5 = g_ts[0][5];
        g_rs[168] = 7, g_rs[27] = 0, g_rs[22] = 1, g_rs[7] = 1, g_rs[23] = 7;
        if (g_loop) g_shfDrawT = g_taskOf[i], g_shfDrawM = g_mod[i];  // v3.99.0 SHADE2: as ThermDrawFi notes it
        DrbBefore(g_mod[i]);
        g_tex[0] = NULL, g_ts[0][1] = g_ts[0][4] = 2, g_ts[0][2] = g_ts[0][5] = 0, g_ps = 0;
        if (!(g_hide >> i & 1)) FigTris(i);
        g_tex[0] = (void *)(ULONG_PTR)tex, g_ts[0][1] = t1, g_ts[0][2] = t2, g_ts[0][4] = t4, g_ts[0][5] = t5;
        DrbAfter();
        g_rs[168] = rs[168], g_rs[27] = rs[27], g_rs[22] = rs[22], g_rs[7] = rs[7], g_rs[23] = rs[23];
    }
    CK(!memcmp(rs, g_rs, sizeof rs), "behind the figures every state is as it was");
}
static const float *g_startZ;  // v3.99.0 SHADE2: the depth before the figures are drawn (NULL: they stand in it already)
static int g_figDraw = 1, g_oddVp, g_living;  // g_living: the floating menu's living picture: drawn as in play, the picture's end sees the pause
static void Picture(void)  // one picture of the game: the room (kept), the shadows of the figures, the composite, the end of the picture
{
    int i;
    ++g_fxFrame;
    g_rt = &g_back, g_ds = &g_depth;
    if (!g_noDraw) memcpy(g_back.px, g_sky, 4 * (size_t)(W * H)), memcpy(g_depth.z, g_startZ ? g_startZ : g_skyZ, 4 * (size_t)(W * H));
    memset(g_depth.st, 0, (size_t)(W * H));
    g_vp.x = g_vp.y = 0, g_vp.w = W, g_vp.h = H, g_vp.minZ = 0, g_vp.maxZ = 1;
    if (g_oddVp) g_vp.y = 20, g_vp.h = H - 40;
    g_dips = g_clears = g_ups = g_volDraws = g_locks = 0, g_hash = 2166136261u;
    if (g_figDraw) {
        if (g_dark) Figures();  // v3.93.1 BODY
        if (g_loop) ((void(__cdecl *)(void))0x52AF60)();
        else for (i = 0; i < g_figs; ++i) ((void(__cdecl *)(void *))0x55C860)(g_mod[i]);
        ((void(__cdecl *)(void))0x560070)();
    }
    if (g_living) D(0xFD5C20) = 2;
    ShFrameEnd();
    if (g_living) D(0xFD5C20) = 0;
}
static void Run(float fps, int n) { while (n--) g_now += (LONGLONG)(10000000.0 / fps + 0.5), Picture(); }
static void Settle(void) { D(0xFD5A94) ^= 1, Picture(), D(0xFD5A94) ^= 1, Picture(), Picture(); }  // another room and back: nothing runs
static int Lum(int i) { return (int)(g_back.px[i] >> 8 & 255); }
static BYTE g_a[WMAX * HMAX], g_b[WMAX * HMAX], g_was[WMAX * HMAX];
static void Keep(BYTE *o) { int i; for (i = 0; i < W * H; ++i) o[i] = (BYTE)Lum(i); }
static int Step(void) { int i, m = 0; for (i = 0; i < W * H; ++i) { const int d = abs(Lum(i) - g_was[i]); m = d > m ? d : m; } Keep(g_was); return m; }  // the largest change since the last picture
static int g_onlyA, g_onlyB, g_both, g_clear;  // places in the picture: under the one shadow, the other, both, none
static float g_deepA, g_deepB, g_deepAB;
static float At(int i) { return (float)((int)(g_sky[i] >> 8 & 255) - Lum(i)); }
static int Hollow(const BYTE *p, int x, int y, int dark, int n)  // alike for n pixels around
{
    int i, j;
    for (j = -n; j <= n; ++j) for (i = -n; i <= n; ++i) {
        const int k = (y + j) * W + x + i;
        if (g_skyZ[k] != 0 && ((int)(g_sky[k] >> 8 & 255) - p[k] >= 20) != dark) return 0;
        if ((g_sky[k] >> 8 & 255) != (g_sky[y * W + x] >> 8 & 255)) return 0;
    }
    return 1;
}
#define LX 260.0f
#define LY -640.0f
static void Figure0(int side) { LampAt(1, side ? LX - 2 : LX + 2, LY, 520, 1000); }  // which of the two lamps is the nearer one (the figure stands still)
static void Two(void)  // two lamps left and right behind the figure
{
    int i;
    for (i = 0; i < 32; ++i) LampOff(i), D(0x12E74B0 + 4 * i) = 0x80000000u | i;
    LampAt(0, -LX, LY, 520, 1000);
    g_figs = 1, Model(0, 0, 300), Figure0(0), Camera(0, -560, -190, 0, 0.72f), Scene(), Settle();
    Keep(g_a), Figure0(1), Settle(), Keep(g_b), Figure0(0), Settle(), Step();
    g_onlyA = g_onlyB = g_both = g_clear = -1;
    for (i = 0; i < W * H; ++i) {
        const int x = i % W, y = i / W;
        int a, b;
        if (x < 5 || y < 5 || x >= W - 5 || y >= H - 5) continue;
        a = Hollow(g_a, x, y, 1, 4) ? 1 : Hollow(g_a, x, y, 0, 4) ? 0 : 2, b = Hollow(g_b, x, y, 1, 4) ? 1 : Hollow(g_b, x, y, 0, 4) ? 0 : 2;
        if (a == 1 && b == 0) g_onlyA = i;
        if (a == 0 && b == 1) g_onlyB = i;
        if (Hollow(g_a, x, y, 1, 1) && Hollow(g_b, x, y, 1, 1)) g_both = i;
        if (a == 0 && b == 0) g_clear = i;
    }
}
static void Edge(int soft, int dark) { g_shEdge = soft, g_shDark = dark; }

// ---------------------------------------------------------------- the checks that need nothing of S1
static void TestJump(void)
{
    static const float kFps[4] = { 30, 60, 120, 180 };
    int soft, r, n;
    for (soft = 0; soft < 2; ++soft) {
        float seen[4][5][3];
        Edge(soft, soft ? 85 : 100), Two();
        CK(g_onlyA >= 0 && g_onlyB >= 0 && g_both >= 0 && g_clear >= 0, "places under one, the other, both, none (%d %d %d %d)", g_onlyA, g_onlyB, g_both, g_clear);
        if (g_onlyA < 0 || g_onlyB < 0 || g_both < 0 || g_clear < 0) return;
        g_deepA = At(g_onlyA), g_deepAB = At(g_both), Figure0(1), Settle(), g_deepB = At(g_onlyB), g_deepAB = At(g_both) < g_deepAB ? At(g_both) : g_deepAB, Figure0(0), Settle(), Step();
        CK(g_deepA > 25 && g_deepB > 25 && g_deepAB > 15, "the shadows are dark (%.0f %.0f %.0f)", g_deepA, g_deepB, g_deepAB);
        for (r = 0; r < 4; ++r) {
            const int pics = (int)(kFps[r] * 0.4f + 0.5f), tenth = (int)(kFps[r] / 10 + 0.5f);
            int worst = 0, bothLeast = 999, volMost = 0, i;
            Figure0(0), Settle(), Step();
            CK(g_dips == 6, "at rest one volume (%d draws)", g_dips);
            Figure0(1);
            for (n = 0; n <= pics; ++n) {
                Run(kFps[r], 1), i = Step(), worst = i > worst ? i : worst;
                bothLeast = (int)At(g_both) < bothLeast ? (int)At(g_both) : bothLeast, volMost = g_dips > volMost ? g_dips : volMost;
                if (n % tenth == 0) seen[r][n / tenth][0] = At(g_onlyA), seen[r][n / tenth][1] = At(g_onlyB), seen[r][n / tenth][2] = At(g_both);
                if (n < pics) CK(g_dips == 12, "%.0f a second, picture %d of the change: two volumes (%d draws)", kFps[r], n, g_dips);
            }
            printf("  %s, %3.0f pictures a second: the largest step of one picture %d of %.0f; old %.0f %.0f %.0f %.0f %.0f, new %.0f %.0f %.0f %.0f %.0f at 0 .. 400 ms\n", soft ? "Soft " : "Stock", kFps[r], worst,
                   g_deepA, seen[r][0][0], seen[r][1][0], seen[r][2][0], seen[r][3][0], seen[r][4][0], seen[r][0][1], seen[r][1][1], seen[r][2][1], seen[r][3][1], seen[r][4][1]);
            CK(worst <= (int)(1.5f / 0.4f / kFps[r] * (g_deepA > g_deepB ? g_deepA : g_deepB) * 1.15f) + 3, "%s, %.0f a second: the shadow jumps: %d of %.0f in one picture", soft ? "Soft" : "Stock", kFps[r], worst, g_deepA);
            CK(bothLeast >= (int)g_deepAB - 2, "the part under both stays dark (%d of %.0f)", bothLeast, g_deepAB);
            CK(g_dips == 6 && At(g_onlyA) == 0 && At(g_onlyB) == g_deepB && At(g_clear) == 0, "after 0.4 s: the new shadow alone, one volume (%d draws, %.0f, %.0f)", g_dips, At(g_onlyA), At(g_onlyB));
            for (n = 0; r && n < 5; ++n)
                CK(fabsf(seen[r][n][0] - seen[0][n][0]) <= 1.5f && fabsf(seen[r][n][1] - seen[0][n][1]) <= 1.5f, "the same at %.0f as at 30, %d ms (%.0f %.0f, %.0f %.0f)", kFps[r], n * 100, seen[r][n][0], seen[0][n][0], seen[r][n][1], seen[0][n][1]);
        }
        CK(fabsf(seen[1][2][0] - g_deepA / 2) <= g_deepA * 0.06f && fabsf(seen[1][2][1] - g_deepB / 2) <= g_deepB * 0.06f, "half way: half as dark each (%.0f of %.0f, %.0f of %.0f)", seen[1][2][0], g_deepA, seen[1][2][1], g_deepB);
    }
}
#ifdef SHADOWS_FADE_SIM_H
// ---------------------------------------------------------------- the rules, one by one
static int Same(const BYTE *a) { int i; for (i = 0; i < W * H; ++i) if (Lum(i) != a[i]) return 0; return 1; }
static void Third(int on) { if (on) LampAt(2, 0, LY, 540, 1000); else LampOff(2); }
static BYTE g_c3[WMAX * HMAX];
static void Rests(void)  // the three pictures at rest: g_a, g_b, g_c3
{
    Third(0), Figure0(0), Settle(), Keep(g_a), Figure0(1), Settle(), Keep(g_b), Third(1), Settle(), Keep(g_c3), Third(0), Figure0(0), Settle(), Step();
}
static void TestRest(void)  // the hook changes nothing at rest: not a pixel, not a call to the device
{
    unsigned h[2][4];
    static BYTE pic[4][WMAX * HMAX];
    BYTE ours[6];
    int k, n, same = 1;
    Edge(1, 85), Two(), g_figs = 2, Model(1, 150, 420), Scene(), Settle();
    memcpy(ours, (void *)0x424E80, 6);
    CK(ours[0] == 0xE9, "the hook is in");
    for (k = 0; k < 2; ++k) {
        if (k) memcpy((void *)0x424E80, kShfSite.stock, 6);
        Run(60, 4), D(0xF3D994) = 0;
        for (n = 0; n < 4; ++n) { Run(60, 1), h[k][n] = g_hash; if (!k) Keep(pic[n]); else same &= Same(pic[n]); }
        CK(g_dips == 12, "two figures, a volume each (%d)", g_dips);
    }
    memcpy((void *)0x424E80, ours, 6);
    CK(same, "at rest the picture is the game's, bit for bit");
    CK(!memcmp(h[0], h[1], sizeof h[0]), "and so is every call to the device (%08X %08X)", h[0][3], h[1][3]);
}
static void TestExact(void)  // the ends of a change are the pictures at rest, and the device and the game's memory are as they were
{
    static DWORD rs[256], ts[8][32];
    static BYTE work[95 * 64], work2[95 * 64], jump[WMAX * HMAX];
    BYTE ours[6];
    int soft, odd, i, off, others;
    for (soft = 0; soft < 2; ++soft)
        for (odd = 0; odd < 3; ++odd) {  // one figure; ... with one matrix for all her parts and a viewport of its own; three figures
            void *tx, *vb;
            DWORD vs, ps, defl;
            Edge(soft, soft ? 85 : 100), Two(), g_figs = odd == 2 ? 3 : 1, Model(1, 220, 480), Model(2, -220, 500), g_oddVp = odd == 1, Scene();
            if (odd == 2) LampAt(3, 340, -560, 600, 1000), LampAt(4, -340, -560, 600, 1000);  // the two others have lamps of their own
            if (odd == 1) D(g_mod[0] + 0xD4 + 8) = 1, memcpy(F(0x1300000), g_mats[0][0], 64), D(g_mod[0] + 0xD8) = 0x1300000;
            Rests();
            memcpy(rs, g_rs, sizeof rs), memcpy(ts, g_ts, sizeof ts), tx = g_tex[0], vb = g_vb, vs = g_vs, ps = g_ps, memcpy(work, (void *)0xF29080, sizeof work);
            // the game's own next picture (the jump), then the same moment again with the hook
            memcpy(ours, (void *)0x424E80, 6), memcpy((void *)0x424E80, kShfSite.stock, 6), Figure0(1), Run(60, 1), Keep(jump), defl = D(0xF2A850), memcpy(work2, (void *)0xF29080, sizeof work2);
            memcpy((void *)0x424E80, ours, 6), memcpy((void *)0xF29080, work, sizeof work), --g_shfTick, Run(60, 1);
            for (i = off = others = 0; i < W * H; ++i) {
                const int q = abs(Lum(i) - g_a[i]), v = abs(Lum(i) - jump[i]);
                off = q > off ? q : off, others += q && v;
            }
            printf("  first picture of a change (%s%s): the largest difference to the old one %d, at places that are neither the old nor the game's next one %d\n", soft ? "Soft" : "Stock", odd == 1 ? ", one matrix, odd viewport" : odd ? ", three figures" : "", off, others);
            CK(!off && !others && g_dips == (odd == 2 ? 24 : 12), "the first picture of a change is still the old one (%d %d: %d, %d; %d draws)", soft, odd, off, others, g_dips);
            CK(!memcmp(rs, g_rs, sizeof rs) && !memcmp(ts, g_ts, sizeof ts) && tx == g_tex[0] && vb == g_vb && vs == g_vs && ps == g_ps && g_rt == &g_back && g_ds == &g_depth, "the device is as the game leaves it (%d %d)", soft, odd);
            CK(D(0xF2A850) == defl && *F(0xF2A86C) == 2000 && !memcmp((void *)0xF29080, work2, sizeof work), "and the game's shadow memory (%d %d)", soft, odd);
            CK(D(g_mod[0] + 0xD8) == (odd == 1 ? 0x1300000 : (DWORD)(ULONG_PTR)g_mats[0]), "her matrices are her own again");
            Run(60, 24);
            CK(Same(g_b) && g_dips == (odd == 2 ? 18 : 6), "the last one is the new one (%d %d, %d draws)", soft, odd, g_dips);
            g_oddVp = 0;
        }
}
static void Bound(const char *what, int step, float fps) { const int most = (int)(1.5f / 0.4f / fps * 62 * 1.15f) + 3; CK(step <= most, "%s: a jump of %d in one picture (at most %d)", what, step, most); }
static void TestMeanwhile(void)
{
    int i, most;
    Edge(1, 85), Two(), Rests();
    // back again in the middle
    Figure0(1), Run(60, 9), Step(), Figure0(0);
    for (i = most = 0; i < 9; ++i) { int d; Run(60, 1), d = Step(), most = d > most ? d : most; }
    Bound("back to the old light", most, 60);
    CK(Same(g_a) && g_dips == 6, "it is back after the time it had run (%d draws)", g_dips);
    // to and fro in every picture: never a jump, it ends when the pick rests
    for (i = most = 0; i < 40; ++i) { int d; Figure0(i & 1), Run(60, 1), d = Step(), most = d > most ? d : most; }
    Bound("to and fro in every picture", most, 60);
    Figure0(0), Run(60, 26); CK(Same(g_a) && g_dips == 6, "and it comes to rest");
    // a third light in the middle: the running change ends, then the next begins
    Step(), Figure0(1), Run(60, 8), Step(), Third(1);
    for (i = most = 0; i < 16; ++i) { int d; Run(60, 1), d = Step(), most = d > most ? d : most; CK(g_dips == 12, "never more than two volumes (%d)", g_dips); }
    Bound("a third light", most, 60);
    CK(At(g_onlyA) <= 1 && At(g_onlyB) >= 45, "0.4 s after the first change: the second shadow (%.0f %.0f)", At(g_onlyA), At(g_onlyB));
    for (i = most = 0; i < 25; ++i) { int d; Run(60, 1), d = Step(), most = d > most ? d : most; }
    Bound("the third light's own change", most, 60);
    CK(Same(g_c3) && g_dips == 6, "0.4 s later: the third shadow alone");
    // one that came and went while the first change ran is never seen
    Third(0), Figure0(0), Settle(), Figure0(1), Run(60, 5), Third(1), Run(60, 5), Third(0), Run(60, 15); CK(Same(g_b) && g_dips == 6, "a light that came and went meanwhile is not shown");
    // a light goes out, a light comes on
    Step(), LampOff(0), LampOff(1);
    for (i = most = 0; i < 25; ++i) { int d; Run(60, 1), d = Step(), most = d > most ? d : most; }
    Bound("the last light goes out", most, 60);
    CK(g_dips == 0 && At(g_onlyA) == 0 && At(g_onlyB) == 0, "no light: no shadow (%d draws)", g_dips);
    Two(), LampOff(0), LampOff(1), Settle(), Step(), LampAt(0, -LX, LY, 520, 1000), Run(60, 1); CK(g_dips == 6 && At(g_onlyA) == 0, "a light comes on: from nothing (%d draws)", g_dips);
    for (i = most = 0; i < 25; ++i) { int d; Run(60, 1), d = Step(), most = d > most ? d : most; }
    Bound("a light comes on", most, 60);
    CK(Same(g_a), "to its whole shadow");
    // a slot used again for another lamp counts as another light; one that swings does not
    Two(), Rests(), LampAt(0, LX - 4, LY, 520, 1000), Run(60, 1); CK(g_dips == 12, "the same slot, a lamp elsewhere: a change");
    Two(), Rests(), LampAt(0, -LX + 40, LY, 520, 1000), Run(60, 1); CK(g_dips == 6, "a lamp that moves a little: none");
}
static void TestCuts(void)
{
    static BYTE held[WMAX * HMAX];
    int i;
    Edge(1, 85), Two(), Rests();
    // another room, a cutscene, back to play: at once
    Figure0(1), Run(60, 9), D(0xFD5A94) = 7, Run(60, 1); CK(Same(g_b) && g_dips == 6, "another room: at once, one volume"); D(0xFD5A94) = 1;
    Rests(), Figure0(1), Run(60, 9), D(0xFD5C20) = 1, Run(60, 1); CK(Same(g_b) && g_dips == 6, "a cutscene begins: at once");
    Figure0(0), Run(60, 9); CK(g_dips == 12, "inside a cutscene a light changes softly too");
    D(0xFD5C20) = 0, Run(60, 1); CK(Same(g_a) && g_dips == 6, "it ends: at once");
    // a cut of the camera, a camera that walks or turns along
    Rests(), Figure0(1), Run(60, 9), Camera(-500, -560, -100, 0.9f, 0.6f), Run(60, 1); CK(g_dips == 6, "the camera cuts: at once (%d)", g_dips);
    Two(), Rests(), Figure0(1), Run(60, 3);
    for (i = 1; i < 8; ++i) { Camera(4.0f * i, -560, -190.0f + 12 * i, 0.12f * i, 0.72f), Run(30, 1); CK(g_dips == 12, "a camera that moves along: the change runs on (%d)", i); }
    // she is put somewhere else; her model is another one; she was not drawn for some pictures
    Two(), Rests(), Figure0(1), Run(60, 9), Place(0, 100, 720), Run(60, 1); CK(g_dips == 6, "put somewhere else: at once");
    Two(), Rests(), Figure0(1), Run(60, 9), Place(0, 0, 306), Run(60, 1); CK(g_dips == 12, "a step is no such jump");
    Two(), Rests(), Figure0(1), Run(60, 9), memcpy(g_mesh + 0x8000, g_mesh, 0x8000), D(g_mod[0] + 0xD4) = (DWORD)(ULONG_PTR)g_mesh + 0x8000, Run(60, 1); CK(Same(g_b) && g_dips == 6, "another model: at once");
    Two(), Rests(), Figure0(1), Run(60, 9), g_figDraw = 0, Run(60, 3), g_figDraw = 1, Run(60, 1); CK(Same(g_b) && g_dips == 6, "a loaded game, or not drawn for a while: at once");
    // v3.93.1 CHAIN: the lantern's light pass takes over, or gives the lantern back after a refusal: no lamp has changed, the picture is lit another way
    for (i = 0; i < 2; ++i) {
        g_drkCarryOut = i, Two(), Rests(), Run(60, 2), Figure0(1), g_drkCarryOut = !i, Run(60, 1); CK(Same(g_b) && g_dips == 6, "the lantern's light pass goes %s: her shadow changes at once (%d)", i ? "off" : "on", g_dips);
        Two(), Rests(), Figure0(1), Run(60, 9); CK(g_dips == 12, "while it stays %s a lamp changes softly as ever (%d)", i ? "off" : "on", g_dips);
    }
    g_drkCarryOut = 0, Two(), Rests();
    // a pause: the clock stands
    Two(), Rests(), Figure0(1), Run(60, 12), Keep(held), D(0xFD5C20) = 2, g_figDraw = 0, Run(60, 90), g_figDraw = 1, D(0xFD5C20) = 0, Run(60, 1);
    CK(Same(held) && g_dips == 12, "after a pause the change goes on where it was");
    Run(60, 12); CK(g_dips == 12, "with the time it had left"); Run(60, 1); CK(Same(g_b) && g_dips == 6, "and ends");
    Two(), Rests(), Run(60, 1), D(0xFD5C20) = 2, g_figDraw = 0, Run(60, 30), g_figDraw = 1, D(0xFD5C20) = 0, Run(60, 1); CK(Same(g_a) && g_dips == 6, "a pause at rest: nothing");
    // the floating menu's living picture: the figures are drawn all the time, the change stands
    Two(), Rests(), Figure0(1), Run(60, 11), g_living = 1, Run(60, 1), Keep(held);
    for (i = 0; i < 40; ++i) { Run(60, 1); CK(Same(held) && g_dips == 12, "the menu's living picture: the change stands (%d)", i); }
    g_living = 0, Run(60, 1); CK(Same(held) && g_dips == 12, "the menu closes: it goes on from there");
    Run(60, 13); CK(Same(g_b) && g_dips == 6, "and ends");
    // a hitch of a second counts as a tenth
    Two(), Rests(), Figure0(1), Run(60, 1), Run(1, 1); CK(g_dips == 12 && At(g_onlyA) > 35, "a hitch does not swallow the change (%.0f)", At(g_onlyA));
}
static void TestLeft(void)  // the volume code leans on the matrices the figure before left behind: a figure's late volume gets the ones it would have had
{
    Edge(0, 100), Two(), g_figs = 2, Model(0, 220, 480), LampAt(3, 340, -560, 600, 1000), Model(1, 0, 300), Scene(), Figure0(0), Settle(), Run(60, 2), Keep(g_a);
    Figure0(1), Run(60, 1);
    CK(Same(g_a) && g_dips == 18, "the second figure's first picture of a change: the old one, bit for bit (%d draws)", g_dips);
}
static void TestMany(void)
{
    int i;
    Edge(0, 100), Two(), g_figs = 10;
    for (i = 0; i < 10; ++i) Model(i, 0, 300);
    Settle(); CK(g_dips == 60, "ten figures at rest (%d)", g_dips);
    Figure0(1), Run(60, 1); CK(g_dips == SHF_BOTH * 12 + (10 - SHF_BOTH) * 6, "eight change softly at a time, the others at once (%d)", g_dips);
    Run(60, 25); CK(g_dips == 60, "and all are at rest (%d)", g_dips);
    // two figures at different times: each has its own clock, the one at rest is not touched
    Two(), g_figs = 2, Model(1, 0, 300), Settle(), Figure0(1), Run(60, 1), Place(1, 0, 301), Run(60, 24); CK(g_dips == 12, "two at the same time end together (%d)", g_dips);
}
static void TestRules(void)  // ShfStep alone
{
    static ShfTab t;
    static ShfFig f;
    ShfLight room, lan, none;
    const float at[3] = { 0, 0, 0 };
    float w, prev = -1;
    int ev, i;
    memset(&room, 0, sizeof room), room.src = &room, room.r.i[SHF_LTYPE] = 3, lan = room, lan.src = &lan, lan.own = 1, memset(&none, 0, sizeof none);
    ShfStep(&f, &t, &t, at, 1, &room, 0, .4f, 0, &w, &ev);
    CK(ShfStep(&f, &t, &t, at, 2, &lan, .016f, .4f, 0, &w, &ev) == SHF_AS_IS && ev == SHF_EV_SNAP, "a room light and the lantern: at once (it fades by itself)");
    CK(ShfStep(&f, &t, &t, at, 3, &none, .016f, .4f, 0, &w, &ev) == SHF_TWO && ev == SHF_EV_START && w == 0, "out of the lantern's reach: softly");
    CK(ShfStep(&f, &t, &t, at, 4, &room, .016f, 0, 0, &w, &ev) == SHF_AS_IS, "LightFade=0: at once");
    for (i = 0; i <= 50; ++i) { const unsigned a = ShfAlpha(50, i / 50.0f, 1), b = ShfAlpha(50, i / 50.0f, 0); CK((float)a >= prev && a <= 50 && b <= 50 && b >= a, "the share %d of 50: %u %u", i, a, b); prev = (float)a; }
    CK(ShfAlpha(50, 1, 0) == 50 && ShfAlpha(50, 1, 1) == 50 && !ShfAlpha(50, 0, 0), "the ends are exact");
    for (i = 0; i < 100; ++i) ShfFind(&t, (void *)(ULONG_PTR)(i + 1))->who = (void *)(ULONG_PTR)(i + 1), ShfFind(&t, (void *)(ULONG_PTR)(i + 1))->tick = (unsigned)i;
    for (i = 100 - SHF_FIGS; i < 100; ++i) CK(ShfFind(&t, (void *)(ULONG_PTR)(i + 1))->tick == (unsigned)i, "the table keeps the last %d figures", SHF_FIGS);
}
static void TestFault(void)
{
    static DWORD rs[256];
    Edge(1, 85), Two(), Rests(), memcpy(rs, g_rs, sizeof rs);
    g_shfMs = 0, Figure0(1), Run(60, 1); CK(Same(g_b) && g_dips == 6, "LightFade=0: the game's jump"); g_shfMs = SHF_MS_DEF;
    Rests(), Figure0(1), Run(60, 3), g_failGet = 20, Run(60, 1); g_failGet = 0;
    CK(g_shfOff && !memcmp(rs, g_rs, sizeof rs) && g_rt == &g_back && D(g_mod[0] + 0xD8) == (DWORD)(ULONG_PTR)g_mats[0], "the device refuses: off for the session, everything put back");
    Run(60, 1); CK(Same(g_b) && g_dips == 6, "and the game's own shadows from the next picture on");
    g_shfOff = 0, g_only = &g_shfIn;
    {
        int k, i, left;
        for (k = 0; k < 3; ++k) {  // the stencil cannot be emptied (before the volumes, at the end), a quad is refused
            Rests(), Figure0(1), Run(60, 3);
            CK(!g_shfOff, "(on again)");
            g_failClear = k < 2 ? k + 1 : 0, g_failUp = k == 2 ? 2 : 0, Run(60, 1);
            CK(!g_failClear && !g_failUp && g_shfOff && !memcmp(rs, g_rs, sizeof rs) && g_rt == &g_back, "%s: off for the session, everything put back", k == 2 ? "a refused quad" : k ? "the last clear is refused" : "the first clear is refused");
            for (i = left = 0; i < g_ds->w * g_ds->h; ++i) left += g_ds->st[i] != 0;
            CK(k != 2 || !left, "a refused quad: no mark is left in the stencil (%d)", left);
            g_failClear = g_failUp = 0, g_shfOff = 0;
        }
    }
    g_only = NULL;
}
static void TestS1(void) { TestRest(), TestExact(), TestMeanwhile(), TestCuts(), TestLeft(), TestMany(), TestRules(), TestFault(); }
static double Pics(int n)  // ms a picture, the software device taking the calls and drawing nothing
{
    LARGE_INTEGER a, b, f;
    int i;
    RealQpf(&f), RealQpc(&a);
    for (i = 0; i < n; ++i) Picture();
    RealQpc(&b);
    return (double)(b.QuadPart - a.QuadPart) * 1000.0 / (double)f.QuadPart / n;
}
static void Cost(const char *pose)
{
    int figs, i;
    Mesh(pose), Edge(0, 100), Two();
    for (figs = 1; figs <= 5; figs += 4) {
        double rest, two;
        int d0, d1, l0;
        Two(), g_figs = figs;
        for (i = 0; i < figs; ++i) Model(i, 0, 300);
        Settle(), g_noDraw = 1, g_shfMs = SHF_MS_DEF, rest = Pics(3000), d0 = g_dips, l0 = g_locks;
        Figure0(1), Picture(), two = 1e9;  // (the test's clock stands: the change stays at its first picture)
        two = Pics(3000), d1 = g_dips;
        printf("cost: %d figure(s): at rest %d draws, %d locks, %.4f ms; all changing %d draws, %d locks, %d quads, %.4f ms: %.4f ms more a figure\n", figs, d0, l0, rest, d1, g_locks, g_ups, two, (two - rest) / figs);
        g_noDraw = 0;
    }
    g_noDraw = 1;
    {
        LARGE_INTEGER a, b, f;
        RealQpf(&f), RealQpc(&a);
        for (i = 0; i < 20000; ++i) D(0xF2A850) = 0x12E5A80, ((void(__cdecl *)(void *))0x424E80)(g_mod[0] + 0xD4);
        RealQpc(&b);
        printf("cost: one volume %.4f ms (with the hook's look-up)\n", (double)(b.QuadPart - a.QuadPart) * 1000.0 / (double)f.QuadPart / i);
    }
}
#else
static void TestS1(void) {}
static void Cost(const char *pose) { (void)pose; printf("no S1 in this tree\n"); }
#endif
static void Strip(const char *file, const char *pose)  // a file of raw pictures: before the change, then every 80 ms
{
    int i;
    FILE *h;
    Mesh(pose), Edge(1, 85), Two();
    if ((h = fopen(file, "wb")) == NULL) return;
    for (i = 0; i < 7; ++i) {
        if (i == 1) Figure0(1);
        if (i < 2) Run(60, 1); else Run(60, 5);
        fwrite(g_back.px, 4, (size_t)(W * H), h);
    }
    fclose(h);
}
static int LoadExe(void)
{
    static BYTE b[8 << 20];
    FILE *h = fopen("sh4.exe", "rb");
    size_t n;
    unsigned pe, i;
    if (!h) return 0;
    n = fread(b, 1, sizeof b, h), fclose(h);
    pe = *(unsigned *)(b + 0x3C);
    for (i = 0; n && i < *(unsigned short *)(b + pe + 6); ++i) {
        const unsigned *s = (const unsigned *)(b + pe + 24 + *(unsigned short *)(b + pe + 20) + 40 * i + 8);
        if (s[1] < 0x1000000) memcpy((void *)(ULONG_PTR)(0x400000 + s[1]), b + s[3], s[2] < s[0] || !s[0] ? s[2] : s[0]);
    }
    return n > 0;
}
static LONG WINAPI Crash(EXCEPTION_POINTERS *e)
{
    const DWORD *sp = (const DWORD *)(ULONG_PTR)e->ContextRecord->Esp;
    int i;
    printf("FAILED: a fault %08lX at %08lX, eax %08lX ecx %08lX, address %08lX; stack:", e->ExceptionRecord->ExceptionCode, e->ContextRecord->Eip, e->ContextRecord->Eax, e->ContextRecord->Ecx, (DWORD)e->ExceptionRecord->ExceptionInformation[1]);
    for (i = 0; i < 200; ++i) if ((sp[i] >= 0x401000 && sp[i] < 0x5B7000)) printf(" %08lX", sp[i]);
    printf("\n");
    return EXCEPTION_CONTINUE_SEARCH;
}
static void Jmp(DWORD at, const void *to) { const DWORD rel = (DWORD)(ULONG_PTR)to - (at + 5); *(BYTE *)(ULONG_PTR)at = 0xE9, memcpy((BYTE *)(ULONG_PTR)at + 1, &rel, 4); }

// v3.93.1 BODY: the lantern's shadow and the people in it. Over the game's own volumes and composite
static BYTE g_isFig[WMAX * HMAX];
static float NearFig(int x, int y, int n)  // the distance to a figure's pixel, n + 1: none so near
{
    int i, j, b = (n + 1) * (n + 1);
    for (j = -n; j <= n; ++j) for (i = -n; i <= n; ++i)
        if (x + i >= 0 && y + j >= 0 && x + i < W && y + j < H && g_isFig[(y + j) * W + x + i] && i * i + j * j < b) b = i * i + j * j;
    return sqrtf((float)b);
}
static void DarkSet(int level, float lx, float ly, float lz, int real)
{
    int i;
    for (i = 0; i < 2; ++i) *(int *)(g_file[i] + 12) = i ? 1 : 55, D(g_mod[i] + 0xB4) = (DWORD)(ULONG_PTR)g_file[i];
    g_dark = 1, g_drkIn = 3, g_drkLevel = g_drkTo = level, g_drkT = 1, g_drkNow = kDsLook[level], g_drkF.n = 0;
    memset(&g_drkCarry, 0, sizeof g_drkCarry);
    g_drkCarry.on = 1, g_drkCarry.p[0] = lx, g_drkCarry.p[1] = ly, g_drkCarry.p[2] = lz, g_drkCarry.r = 1300, g_drkCarry.rgb[0] = g_drkCarry.rgb[1] = g_drkCarry.rgb[2] = .8f;
    memset(&g_lan, 0, sizeof g_lan), g_lan.on = 1, g_lan.have = 1, g_lan.up = 149, g_lan.feet[2] = 300;
    memset(&g_lanIn, 0, sizeof g_lanIn), g_lanStep = LAN_ON, g_lanRange = LAN_RANGE_LONG, D(0x10A0F20 + 0x1B0) = (DWORD)(ULONG_PTR)g_mod[0];
    ((BYTE *)(ULONG_PTR)0x1091AD0)[0x19] = (BYTE)real;
    LanShApply();
    CK(g_lanShIn == 7 && LanReal() == real, "the lantern's shadow sites are in (%d), the game's own shadows: %d", g_lanShIn, LanReal());
}
// v3.95.1 VANISH: between the reaches of two lamps the game has no light for a shadow; the nearest lamp of the room throws it, and one line says where
static int Said(const char *f, const char *what)
{
    char b[8192];
    FILE *h;
    size_t n;
    int k = 0;
    const char *p = b;
    fflush(g_log), h = fopen(f, "rb");
    if (!h) return -1;
    n = fread(b, 1, sizeof b - 1, h), b[n] = 0, fclose(h);
    while ((p = strstr(p, what)) != NULL) ++k, ++p;
    return k;
}
static int Shaded(void) { int i, n = 0; for (i = 0; i < W * H; ++i) n += (int)(g_sky[i] >> 8 & 255) - Lum(i) > 20; return n; }
static int Darkest(void) { int i, n = 0; for (i = 0; i < W * H; ++i) if (g_sky[i] >> 8 & 255) { const int d = 1000 - 1000 * Lum(i) / (int)(g_sky[i] >> 8 & 255); n = d > n ? d : n; } return n; }
static int Off(const BYTE *a) { int i, n = 0; for (i = 0; i < W * H; ++i) n += abs(Lum(i) - a[i]) > 20; return n; }
static void TestNoLamp(void)
{
    static const char f[] = "out\\shf\\nolamp.txt", kNear[] = "the nearest one throws the shadow", kNone[] = "throws no shadow: no shadow lamp";
    static BYTE in[WMAX * HMAX];
    const float dist = sqrtf(LX * LX + (LY + 170) * (LY + 170) + 220 * 220), edge = dist / 1.5f;
    FILE *const was = g_log;
    const int level = g_logLevel;
    int i, with, k, dark;
    g_log = fopen(f, "wb"), g_logLevel = 2;
    CK(g_log != NULL, "a log");
    if (!g_log) { g_log = was; return; }
    for (i = 0; i < 32; ++i) LampOff(i);
    Edge(1, 85), g_dark = 0, g_figs = 1, g_hide = 0, Model(0, 0, 300), Model(1, 0, 300), Camera(0, -560, -190, 0, 0.72f), D(0x10A0F20 + 0x1B0) = (DWORD)(ULONG_PTR)g_mod[0];
    F(0x10A0F60)[0] = 0, F(0x10A0F60)[1] = 0, F(0x10A0F60)[2] = 300;
    LampAt(0, -LX, LY, 520, edge + 1), Scene(), Settle(), Run(60, 60), with = Shaded(), dark = Darkest(), Keep(in);
    CK(with > 100 && !Said(f, kNear) && !Said(f, kNone), "a lamp reaches her: a shadow (%d), no line", with);
    LampAt(0, -LX, LY, 520, edge - 1), Run(60, 1);
    CK(Off(in) <= 2, "one step out of its reach the picture is the same (%d pixels differ)", Off(in));
    Run(60, 60);
    CK(Off(in) <= 2 && Darkest() <= dark, "... and stays so, no darker (%d, %d of %d)", Off(in), Darkest(), dark);
    LampAt(0, -LX, LY, 520, 100), Run(60, 60);  // far beyond its reach
    CK(Shaded() > with / 3 && Darkest() <= dark, "no lamp reaches her: the nearest one's shadow (%d of %d), as dark as inside (%d, %d)", Shaded(), with, Darkest(), dark);
    CK(Said(f, kNear) == 1, "one line however long she stays (%d)", Said(f, kNear));
    LampAt(0, -LX, LY, 520, 1000), Run(60, 60), LampAt(0, -LX, LY, 520, 300), Run(60, 60);
    CK(Said(f, kNear) == 1, "in and out at the same place: not said again (%d)", Said(f, kNear));
    // the nearest one, whichever slot; a light of another kind or an empty slot is none
    LampAt(0, -LX, LY, 520, 1000), Run(60, 60), Keep(in);
    LampAt(0, -3000, LY, 520, 100), LampAt(5, -LX, LY, 520, edge - 1), LampAt(6, -10, -500, 300, 1), D(0x12E5A80 + 0xC0 * 6 + 0x30) = 6, Run(60, 60);
    CK(Off(in) <= 2, "the nearest shadow lamp, not the first (%d)", Off(in));
    LampOff(5), LampOff(6);
    // who else: a figure that is not the player (as before: no line)
    D(0x10A0F20 + 0x1B0) = (DWORD)(ULONG_PTR)g_mod[1], F(0x10A0F60)[0] = 3000;
    LampAt(0, -LX, LY, 520, 1000), Run(60, 60), LampAt(0, -LX, LY, 520, 300), Run(60, 60);
    CK(Shaded() > with / 3 && Said(f, kNear) == 1, "somebody else gets one too (%d), nothing said (%d)", Shaded(), Said(f, kNear));
    D(0x10A0F20 + 0x1B0) = (DWORD)(ULONG_PTR)g_mod[0];
    // what stays without: a cutscene, a room without a lamp, Pitch Black, a lit room with a light from above
    D(0xFD5C20) = 1, Run(60, 60), k = Shaded(), D(0xFD5C20) = 0;
    CK(k == 0, "a cutscene keeps its own lights (%d)", k);
    LampOff(0), Run(60, 60);
    CK(Shaded() == 0 && Said(f, kNone) == 1, "a room without a shadow lamp: none (%d), said (%d)", Shaded(), Said(f, kNone));
    LampAt(0, -LX, LY, 520, 300), DarkSet(DS_PITCH, 9000, -149, 9000, 1), g_drkCarry.on = 0, Run(60, 60), k = Shaded();
    CK(k == 0, "Pitch Black: the lamps are out (%d)", k);
    // Darkness between Low and Ultra with the light pass at work: the lamps' composite is the game's, in the gap as beside it
    DarkSet(DS_HIGH, 9000, -149, 9000, 1), D(0x10A0F20 + 0x1B0) = (DWORD)(ULONG_PTR)g_mod[1], g_drkCarryOut = 1;
    LampAt(0, -LX, LY, 520, 1000), Run(60, 60), k = Shaded(), dark = Darkest(), LampAt(0, -LX, LY, 520, 300), Run(60, 60);
    CK(k > 100 && Shaded() > k / 3 && Darkest() <= dark && Darkest() > dark - 20, "High, beside the pass: a shadow in the gap (%d of %d), as dark (%d of %d)", Shaded(), k, Darkest(), dark);
    g_drkCarryOut = 0;
    D(0x10A0F20 + 0x1B0) = 0, g_drkCarry.on = 0, g_lanStep = 0, g_drkLevel = g_drkTo = DS_OFF, g_drkIn = 0, g_dark = 0, memset(&g_drkNow, 0, sizeof g_drkNow), LanShApply();
    D(0x10A0F20 + 0x1B0) = (DWORD)(ULONG_PTR)g_mod[0];
#ifdef SHF_GAP_DEG
    LampAt(0, -LX, LY, 520, 1000), Run(60, 60), g_shfGapOn = 0, LampAt(0, -LX, LY, 520, 300), Run(60, 60);
    CK(Shaded() == 0, "GapLight=0: the game's gaps (%d)", Shaded());
    g_shfGapOn = 1, g_shfMs = 0, Run(60, 1);
    CK(Shaded() > with / 3, "LightFade=0: at once (%d)", Shaded());
    g_shfMs = SHF_MS_DEF;
    {   // the lift: at the reach's end nothing, from SHF_GAP_SOFT on the full height, the side and the distance the lamp's own
        static const float at[3] = { 100, -50, 200 };
        static const float to[5][3] = { { 3100, -350, 200 }, { 100, 900, -4000 }, { -700, -500, 900 }, { 160, -2400, 240 }, { 100, 400, 200 } };
        int n;
        for (n = 0; n < 5; ++n) {
            float o[3], last = 0, j, big = 0, e = 0;
            CK(ShfGapLift(at, to[n], 0, o) == 0 && !memcmp(o, to[n], 12), "lamp %d: at the edge its own place", n);
            for (j = 0; j <= 900; j += 10) {
                const float t = ShfGapLift(at, to[n], j, o), h = sqrtf((o[0] - at[0]) * (o[0] - at[0]) + (o[2] - at[2]) * (o[2] - at[2]));
                big = t - last > big ? t - last : big, last = t, e = atan2f(at[1] - o[1], h) * 57.29578f;
                if (fabsf(sqrtf(ShfDist2(o, at)) - sqrtf(ShfDist2(to[n], at))) > 1 || (n < 3 && fabsf((o[0] - at[0]) * (to[n][2] - at[2]) - (o[2] - at[2]) * (to[n][0] - at[0])) > 1e-3f * ShfDist2(to[n], at))) big = 999;
            }
            CK(big < 4 && e > SHF_GAP_DEG - .1f, "lamp %d: turned up by %.1f, at most %.1f in 10 units; it stands %.1f high", n, last, big, e);
        }
        { float o[3]; CK(ShfGapLift(at, to[3], 900, o) == 0 && !memcmp(o, to[3], 12), "a high lamp is left alone"); }
    }
#endif
    D(0x10A0F20 + 0x1B0) = 0, fclose(g_log), g_log = was, g_logLevel = level, F(0x10A0F60)[0] = F(0x10A0F60)[2] = 0;
}
static void FigPixels(void)  // where a figure is to be seen
{
    static DWORD with[WMAX * HMAX];
    int i;
    Scene(), memcpy(with, g_sky, sizeof with);
    i = g_hide, g_hide = 255, Scene(), g_hide = i;
    for (i = 0; i < W * H; ++i) g_isFig[i] = with[i] != g_sky[i];
}
static void TestFigures(const char *out)
{
    static BYTE ideal[WMAX * HMAX], pic[WMAX * HMAX], old[WMAX * HMAX];
    static float dist[WMAX * HMAX];
    int soft, i, k;
#ifdef LAN_MARK
    { int at; const char *why; CK(PsLint(kShFigPs, 64, &at, &why) == PSL_OK, "the clean edge: proven forms only (%s at %d)", why, at); }
#endif
    for (i = 0; i < 32; ++i) LampOff(i);
    for (soft = 0; soft < 2; ++soft) {
        int figs = 0, dark = 0, darkOld = 0, shade = 0, far_ = 0, out_ = 0, rim = 0, rimOld = 0, rimN = 0, R;
        double sum = 0, sumOld = 0;
        Edge(soft, 85), g_figs = 1, g_hide = 0, Model(0, 0, 300), Camera(-150, -300, -190, .43f, 0.25f);
        DarkSet(DS_PITCH, 80, -149, 380, 1);
        FigPixels(), g_hide = 1, Scene(), Picture(), Picture(), Keep(ideal);   // her shadow without her in the picture
        g_hide = 0, Scene(), Picture(), Picture(), Keep(pic);
        CK(!g_shFailed, "the soft edge works");
        for (i = 0; i < W * H; ++i) if (g_depth.st[i]) break;
        CK(i == W * H, "behind the composite the stencil is empty");
        g_dsFmt = 77, Picture(), Keep(old), g_dsFmt = 75;  // no stencil: the picture as it was before (v3.93)
        R = soft ? (int)(24.0f * H / 720 + 6) : 4;
        for (i = 0; i < W * H; ++i) {
            const int was = (int)(g_sky[i] >> 8 & 255);
            if (g_isFig[i]) { ++figs, dark += pic[i] != was, darkOld += was - old[i] > was / 2; continue; }
            if (g_skyZ[i] == 0) continue;
            shade += was - pic[i] > was / 2;
            dist[i] = NearFig(i % W, i / W, R);
            if (dist[i] > R) {
                const int x = i % W, y = i / W;
                ++out_;
                if (soft || x < 3 || y < 3 || x > W - 4 || y > H - 4) far_ += soft && pic[i] != old[i];
                else far_ += pic[i] != old[i] && old[i - 3 * W - 3] == old[i] && old[i + 3 * W + 3] == old[i] && old[i - 3] == old[i] && old[i + 3] == old[i];  // (Stock: its 2 pixels of edge apart)
            }
            else {
                const int a = abs(pic[i] - ideal[i]), b = abs(old[i] - ideal[i]);
                sum += a, sumOld += b, ++rimN, rim = a > rim ? a : rim, rimOld = b > rimOld ? b : rimOld;
            }
        }
        printf("  %s: %d pixels of the figure, %d darkened (as it was: %d black); floor in shadow %d; within %d px of her %.1f off on average, %d at most (as it was %.1f, %d)\n",
               soft ? "Soft " : "Stock", figs, dark, darkOld, shade, R, sum / rimN, rim, sumOld / rimN, rimOld);
        CK(figs > 300 && shade > 300, "she and her shadow are in the picture (%d, %d)", figs, shade);
        CK(dark == 0, "%s: not a pixel of her is darkened (%d of %d)", soft ? "Soft" : "Stock", dark, figs);
        CK(out_ > 1000 && far_ == 0, "%s: the shadow in the room is the same to the bit (%d of %d)", soft ? "Soft" : "Stock", far_, out_);
        CK(sum / rimN < (soft ? 3.0 : 12.0), "no rim of light or dark round her: %.1f of 255 on average (as it was %.1f)", sum / rimN, sumOld / rimN);
        if (out) {
            char nm[300];
            FILE *h;
            for (k = 0; k < 3; ++k) {
                const BYTE *const p = k == 0 ? old : k == 1 ? pic : ideal;
                sprintf_s(nm, sizeof nm, "%s_%s_%d.pgm", out, soft ? "soft" : "stock", k), h = fopen(nm, "wb");
                if (h) fprintf(h, "P5 %d %d 255\n", W, H), fwrite(p, 1, (size_t)(W * H), h), fclose(h);
            }
        }
        // below Pitch Black where the game draws shadows too: one mask for both, as it was
        DarkSet(DS_HIGH, 80, -149, 380, 1), Picture(), Picture(), Keep(pic), k = g_dips;
        g_dsFmt = 77, Picture(), Keep(old), g_dsFmt = 75;
        CK(Same(old) && k == g_dips && !memcmp(pic, old, (size_t)(W * H)), "High, the game's shadows on: as it was, to the bit");
        // ... where it draws none, the shadow is the lantern's alone
        DarkSet(DS_HIGH, 80, -149, 380, 0), Picture(), Picture();
        for (i = dark = shade = 0; i < W * H; ++i) if (g_isFig[i]) dark += Lum(i) != (int)(g_sky[i] >> 8 & 255); else shade += (int)(g_sky[i] >> 8 & 255) - Lum(i) > 20;
        CK(dark == 0 && shade > 300, "High, Realtime Shadow off: she is spared (%d), the floor is not (%d)", dark, shade);
        // on the way into Pitch Black: a part
        DarkSet(DS_PITCH, 80, -149, 380, 1), g_drkNow.pitch = .5f, Picture(), Picture(), Keep(pic);
        for (i = dark = k = 0; i < W * H; ++i) if (g_isFig[i]) { const int was = (int)(g_sky[i] >> 8 & 255); dark += was - pic[i] > was / 5, k += was - pic[i] > was * 7 / 10; }
        CK(dark > 100 && !k, "half way to Pitch Black her own side is half as dark (%d darkened, %d black)", dark, k);
        // a door in front of her takes the marks away; behind her it does not
        g_figs = 2, Model(1, -40, 200), DarkSet(DS_PITCH, 80, -149, 380, 1), D(g_mod[1] + 0xD4) = 0;
        Scene(), Picture(), Picture(), Keep(pic);
        g_dsFmt = 77, Picture(), Keep(old), g_dsFmt = 75;
        for (i = k = far_ = 0; i < W * H; ++i) {
            const int was = (int)(g_sky[i] >> 8 & 255);
            if (was != old[i] && was - old[i] > was / 2 && pic[i] == old[i] && pic[i] != was) ++k;
            if (pic[i] > was) ++far_;
        }
        CK(k > 200 && !far_, "a thing in front of her still takes the shadow (%d pixels)", k);
        g_figs = 1;
    }
    // Darkness off: nothing of ours
    Edge(1, 85), D(0x10A0F20 + 0x1B0) = 0, g_drkCarry.on = 0, g_lanStep = 0, g_drkLevel = g_drkTo = DS_OFF, g_drkIn = 0, LanShApply(), ((BYTE *)(ULONG_PTR)0x1091AD0)[0x19] = 1;
    CK(!g_lanShIn, "Darkness off: the shadow code is the game's again");
    g_dark = 0, Two(), Run(60, 4), D(0xF3D994) = 0, Picture(), k = (int)g_hash, g_dark = 1, D(0xF3D994) = 0, Picture();
    CK((int)g_hash == k, "Darkness off: not a call to the device more or other (%08X %08X)", k, g_hash);
    g_dark = 0;
}
// v3.99.0 SHADOW: a floor marked as shade (0x100): the game's shadow loop 0x52AF60 over actors of ours, with the hook at its call
static __declspec(align(16)) BYTE g_task[2][0x460], g_rec[2][0x40], g_work[2][0x300], g_wep[0x140], g_poly[2][64];
static void Flag(int i, int on) { WORD *const w = (WORD *)(g_mod[i] + 0xE4); *w = (WORD)(on ? *w | 1 : *w & ~1); }
static int Look(int pictures) { Run(60, pictures); return Shaded(); }
// v3.99.0 SHADE2: the shadow that a figure keeps on shade floor falls on the room, not on the figure
static int Darkened(void) { int i, n = 0; for (i = 0; i < W * H; ++i) n += g_isFig[i] && Lum(i) != (int)(g_sky[i] >> 8 & 255); return n; }
static int EdgeOf(const BYTE *a, int i, int n) { const int x = i % W, y = i / W; int k, j; if (x < n || y < n || x >= W - n || y >= H - n) return 1; for (k = -n; k <= n; ++k) for (j = -n; j <= n; ++j) if (a[i + k * W + j] != a[i]) return 1; return 0; }
static int OffFloor(const BYTE *a)  // pixels of the room that differ at all; not within the soft edge's reach of a figure, with Stock not on a shadow's own 2 pixels of edge
{
    const int soft = ShEdgeGet() == SH_SOFT, R = soft ? (int)(24.0f * H / 720 + 6) : 4;
    int i, n = 0;
    for (i = 0; i < W * H; ++i) n += Lum(i) != a[i] && g_skyZ[i] != 0 && !g_isFig[i] && NearFig(i % W, i / W, R) > R && (soft || !EdgeOf(a, i, 3));
    return n;
}
static void TestShadeBody(void)
{
    static BYTE beside[WMAX * HMAX], today[WMAX * HMAX], ideal[WMAX * HMAX], pic[WMAX * HMAX], run[30][WMAX * HMAX];
    static float z[WMAX * HMAX], z2[WMAX * HMAX];
    static DWORD rs[256];
    int soft, i, k, n, was, h, full;
    for (soft = 0; soft < 2; ++soft) for (n = 0; n < 2; ++n) {  // n 1: Shadow Darkness 100
        const char *const e = soft ? "Soft" : "Stock";
        int R = soft ? (int)(24.0f * H / 720 + 6) : 4, rim = 0, rimWas = 0, rimN = 0;
        Edge(soft, n ? 100 : 85), g_dark = 0, g_figs = 1, g_hide = 0, Model(0, 0, 300), Model(1, 0, 300), Camera(-150, -300, -190, .43f, 0.25f);
        for (i = 0; i < 32; ++i) LampOff(i);
        LampAt(0, 20, -640, 60, 2000), FigPixels(), Scene(), Flag(0, 0), Settle(), Run(60, 60);
        // beside the mark: not a call to the device more or other than without the marks
        Keep(beside), g_dark = 1, g_drbIn = 0, D(0xF3D994) = 0, Run(60, 1), h = (int)g_hash, g_drbIn = 1, D(0xF3D994) = 0, Run(60, 1);
        CK((int)g_hash == h && Same(beside), "%s: beside the mark not a call to the device more or other (%08X %08X)", e, h, g_hash);
        memcpy(rs, g_rs, sizeof rs), was = Darkened();
        CK(was > 100, "%s: beside the mark she has her own shadow on her (%d)", e, was);
        g_dark = 0, Flag(0, 1), Run(60, 60), Keep(today);  // nobody marked: v3.99.0 as it was played
        CK(Same(beside), "%s: today's shadow is the one beside the mark", e);
        g_dark = 1, Run(60, 1), Keep(pic);
        CK(Darkened() == 0, "%s: on the mark not a pixel of her is darkened by her own shadow (%d, today %d)", e, Darkened(), was);
        CK(OffFloor(today) == 0 && Shaded() > 200, "%s: the room's pixels are today's (%d differ), in shadow %d", e, OffFloor(today), Shaded());
        CK(!memcmp(rs, g_rs, sizeof rs), "%s: every state behind the picture as beside the mark", e);
        for (i = 0; i < W * H && !g_depth.st[i]; ++i) {}
        CK(i == W * H, "%s: the stencil is empty behind it", e);
        Run(60, 30);
        CK(Same(pic), "%s: ... and stays so", e);
        g_hide = 1, Scene(), Flag(0, 0), g_dark = 0, Run(60, 2), Keep(ideal), g_hide = 0, Scene(), g_dark = 1;  // her shadow without her
        for (i = 0; i < W * H; ++i) if (!g_isFig[i] && g_skyZ[i] != 0 && NearFig(i % W, i / W, R) <= R) rim += abs(pic[i] - ideal[i]), rimWas += abs(today[i] - ideal[i]), ++rimN;
        printf("  %s %d: %d of her pixels dark today, 0 now; within %d px of her %.1f of 255 off (today %.1f)\n", e, n ? 100 : 85, was, R, (double)rim / rimN, (double)rimWas / rimN);
        CK((double)rim / rimN < (soft ? 3.0 : 12.0), "%s: no rim round her (%.1f)", e, (double)rim / rimN);
        // no stencil to mark in: v3.98.0's way, no shadow
        Flag(0, 1), g_dsFmt = 77, Run(60, 2), k = Shaded(), g_dsFmt = 75;
        CK(k == 0, "%s: no eight-bit stencil: the game's way (%d)", e, k);
        g_drbIn = 0, Run(60, 2), k = Shaded(), g_drbIn = 1;
        CK(k == 0, "%s: the figures' hooks not in: the game's way (%d)", e, k);
        // somebody beside the mark in front of her: her shadow falls on him, his own too, as always
        D(0x10A0930) = 2;
        for (was = 0; was < 2; ++was) {  // behind her, before her
        if (was) LampAt(0, 20, -640, 620, 2000);  // (from behind: the side to us is the dark one)
        g_figs = 2, Model(1, was ? -30.0f : -50.0f, was ? 200.0f : 430.0f), Flag(1, 0), Flag(0, 0), g_hide = 255, Scene(), memcpy(z, g_skyZ, sizeof z), g_startZ = z, g_hide = 0, Scene(), Run(60, 60), Keep(beside), full = Darkest(), Flag(0, 1), Run(60, 60), Keep(run[0]), g_startZ = NULL;
        g_hide = 2, Scene(), memcpy(z, g_skyZ, sizeof z), g_hide = 1, Scene(), memcpy(z2, g_skyZ, sizeof z2), g_hide = 0, Scene();
        for (i = 0; i < W * H; ++i) g_isFig[i] = g_skyZ[i] != z2[i];  // where she is to be seen; he: where the depth is not that of her alone
        for (i = k = h = 0; i < W * H; ++i)
            if (g_skyZ[i] != z[i] && NearFig(i % W, i / W, R) > R && (soft || 1000 - 1000 * beside[i] / (int)(g_sky[i] >> 8 & 255) > full - 40)) h += beside[i] != (int)(g_sky[i] >> 8 & 255), k += run[0][i] != beside[i];  // (Stock: under both copies)
        CK(h > 50 && !k, "%s: another figure beside the mark keeps the shadows on it (%s: %d, %d differ)", e, was ? "before her" : "behind her", h, k);
        }
        D(0x10A0930) = 1, LampAt(0, 20, -640, 60, 2000);
        g_figs = 1, FigPixels(), Scene();
        // a monster by its flag 7, by the task that was noted before its draw
        D(0x10A0F20 + 0x1B0) = 0, *(short *)(g_task[0] + 0x414) = 5, D(g_work[0] + 0x5C) = 0x80, Run(60, 60);
        CK(Darkened() == 0 && Same(pic), "%s: a monster on the mark: the same (%d)", e, Darkened());
        *(short *)(g_task[0] + 0x414) = 0, D(g_work[0] + 0x5C) = 0, D(0x10A0F20 + 0x1B0) = (DWORD)(ULONG_PTR)g_mod[0];
        // the lamp changes while she stands on the mark: the soft change beside it, picture by picture, and nothing on her
        for (k = 0; k < 2; ++k) {
            int off = 0, dark = 0, moved = 0;
            LampAt(0, -200, -640, 60, 2000), LampAt(1, 400, -640, 60, 2000), Flag(0, k), Run(60, 60);
            LampAt(0, -600, -640, 60, 2000), LampAt(1, 200, -640, 60, 2000);
            for (i = 0; i < 30; ++i) {
                Run(60, 1);
                if (!k) Keep(run[i]); else off += OffFloor(run[i]), dark += Darkened();
                moved += g_shfSt.two > 0;
            }
            CK(moved > 20, "%s: the change ran (%d)", e, moved);
            if (k) CK(off == 0 && dark == 0, "%s: a lamp's change on the mark: %d pixels of the room differ, %d of her darkened", e, off, dark);
            if (k) CK(!memcmp(rs, g_rs, sizeof rs), "%s: ... every state as before", e);
        }
        LampOff(1), LampAt(0, 20, -640, 60, 2000), Run(60, 60);
    }
    CK(!g_shfOff && !g_shFailed, "nothing refused on the way");
    g_shfDrawT = g_shfDrawM = NULL, ThermDrawFi(g_task[0], g_mod[0]);
    CK(g_shfDrawT == g_task[0] && g_shfDrawM == g_mod[0], "the hook before a figure's draw notes it");
    g_only = &g_dark, g_failUp = 1, Run(60, 1), g_failUp = 0, g_only = NULL;
    CK(g_shfOff, "a refused draw in the mask: off for the session"); Run(60, 2);
    CK(Shaded() == 0, "... and v3.98.0's way: no shadow on the mark (%d)", Shaded());
    g_shfOff = 0, Flag(0, 0), g_figs = 1;
}
static void TestShade(void)
{
    static const char f[] = "out\\shf\\shade.txt", kLine[] = "marked as shade";
    static const int kVis[4] = { FXF_THERMAL, FXF_GHOST, FXF_NV, FXF_NVMONO };
    static BYTE in[WMAX * HMAX];
    FILE *const was = g_log;
    const int level = g_logLevel, fxOn = g_fxOn, filt = g_fx[FX_FILTER];
    const DWORD call = *(DWORD *)0x52AF96;
    int i, with, k;
    g_log = fopen(f, "wb"), g_logLevel = 2;
    CK(g_log != NULL, "a log");
    if (!g_log) { g_log = was; return; }
    for (i = 0; i < 32; ++i) LampOff(i);
    for (i = 0; i < 2; ++i) {
        D(0x1093B00 + 0xB0 * i) = (DWORD)(ULONG_PTR)g_task[i], D(g_task[i] + 0x41C) = (DWORD)(ULONG_PTR)g_rec[i], D(g_task[i] + 0x408) = (DWORD)(ULONG_PTR)g_work[i];
        D(g_rec[i] + 0x14) = (DWORD)(ULONG_PTR)g_mod[i];
        g_poly[i][0xC] = 4, *(WORD *)(g_poly[i] + 62) = i ? 0x101 : 0x001;
    }
    CK(*(BYTE *)0x52AF95 == 0xE8 && call == 0x55C860 - 0x52AF9A, "the game's call");
    D(0x52AF96) = (DWORD)(ULONG_PTR)hkThermShadow - 0x52AF9A;
    CK(!g_drbIn, "(the figures' hooks are set here)");
    g_drbIn = 1, g_taskOf[0] = g_task[0], g_taskOf[1] = g_task[1];  // v3.99.0 SHADE2
    g_loop = 1, D(0x10A0930) = 1, g_fxOn = 1, g_fx[FX_FILTER] = FXF_NONE;
    Edge(1, 85), g_dark = 0, g_figs = 1, g_hide = 0, Model(0, 0, 300), Model(1, 0, 300), Camera(0, -560, -190, 0, 0.72f), D(0x10A0F20 + 0x1B0) = (DWORD)(ULONG_PTR)g_mod[0];
    F(0x10A0F60)[0] = 0, F(0x10A0F60)[1] = 0, F(0x10A0F60)[2] = 300;
    LampAt(0, -LX, LY, 520, 1000), Scene(), Flag(0, 0), Settle(), with = Look(60), Keep(in);
    CK(with > 100 && !Said(f, kLine), "beside the mark a shadow (%d), no line", with);
    Flag(0, 1), Run(60, 1);
    CK(Off(in) == 0, "one step onto the mark: the same picture (%d pixels differ)", Off(in));
    CK(Look(60) == with && Off(in) == 0 && Said(f, kLine) == 1, "... and stays so; one line (%d)", Said(f, kLine));
    CK(*(WORD *)(g_mod[0] + 0xE4) == 1, "the mark's bit is back for the body (%X)", *(WORD *)(g_mod[0] + 0xE4));
    {   // v3.99.0 REVIEW (399-F1): a fault in the shadow's own code: the mark's bit is back all the same
        const WORD was2 = *(WORD *)0x55C860;
        int hit = 0;
        *(WORD *)0x55C860 = 0x0B0F;  // ud2
        FlushInstructionCache(GetCurrentProcess(), (void *)0x55C860, 2);
        __try { ShfShadeDraw(g_task[0], g_mod[0]); } __except (EXCEPTION_EXECUTE_HANDLER) { hit = 1; }
        *(WORD *)0x55C860 = was2;
        FlushInstructionCache(GetCurrentProcess(), (void *)0x55C860, 2);
        CK(hit && (*(WORD *)(g_mod[0] + 0xE4) & 1), "a fault in 0055C860: seen (%d), the bit is back (%X)", hit, *(WORD *)(g_mod[0] + 0xE4));
    }
    LampAt(0, -LX, LY, 520, 100), k = Look(60);
    CK(k > with / 3 && Said(f, "the nearest one throws the shadow") == 1, "the mark in a gap between the lamps (2:02 at z -6600): the nearest lamp's (%d)", k);
    LampAt(0, -LX, LY, 520, 1000);
    TestShadeBody();  // v3.99.0 SHADE2
    for (i = 0; i < 32; ++i) LampOff(i);
    Edge(1, 85), g_dark = 0, g_figs = 1, g_hide = 0, Model(0, 0, 300), Model(1, 0, 300), Camera(0, -560, -190, 0, 0.72f), LampAt(0, -LX, LY, 520, 1000), Scene(), Flag(0, 1), Settle(), Look(60);
    // the game's own way stays: GapLight=0, a cutscene, the other bits
    g_shfGapOn = 0, k = Look(60), g_shfGapOn = 1;
    CK(k == 0, "GapLight=0: none (%d)", k);
    D(0xFD5C20) = 1, k = Look(60), D(0xFD5C20) = 0;
    CK(k == 0, "a cutscene: none (%d)", k);
    for (i = 0; i < 4; ++i) {  // the four visions: on the mark what is drawn beside it, and no jump at the switch
        g_fx[FX_FILTER] = FXF_NONE, Run(60, 60), Keep(in), g_fx[FX_FILTER] = kVis[i], Run(60, 1);
        CK(Off(in) == 0, "vision %d switched on while she stands on the mark: no jump (%d)", i, Off(in));
        Flag(0, 0), Run(60, 60), k = Shaded(), Keep(in), Flag(0, 1), Run(60, 60);
        CK(k == with && Off(in) == 0, "vision %d: the shadow of beside the mark (%d of %d, %d differ)", i, k, with, Off(in));
        g_fx[FX_FILTER] = FXF_NONE, Run(60, 1);
        CK(Off(in) == 0, "vision %d switched off: no jump (%d)", i, Off(in));
    }
    {   // Thermal's own rule comes first: a ghost it hides has no shadow, beside the mark or on it
        const DWORD fn = D(g_task[0] + 0x404);
        const int hooks = g_thermHooks, sp = g_spInstalled;
        D(0x10A0F20 + 0x1B0) = 0, D(g_task[0] + 0x404) = 0x487650, g_fx[FX_FILTER] = FXF_THERMAL;
        g_thermHooks = 1, g_spInstalled = 1, D(0x1236D4C) = 6, D(0x1236D50) = 2;
        CK(ThermalLive() && Look(60) == 0, "Thermal, a hidden ghost on the mark: none (%d, live %d)", Shaded(), ThermalLive());
        Flag(0, 0);
        CK(Look(60) == 0, "... and beside it (%d)", Shaded());
        Flag(0, 1), D(0x10A0F20 + 0x1B0) = (DWORD)(ULONG_PTR)g_mod[0], D(g_task[0] + 0x404) = fn, g_fx[FX_FILTER] = FXF_NONE;
        g_thermHooks = hooks, g_spInstalled = sp, D(0x1236D4C) = D(0x1236D50) = 0;
    }
    FigPixels(), Scene();  // v3.99.0 SHADE2
    for (i = 0; i < 4; ++i) {  // Darkness: High and Pitch Black, Realtime Shadow On and Off: the lantern's shadow on the mark is the one beside it
        DarkSet(i & 1 ? DS_PITCH : DS_HIGH, 80, -149, 380, !(i & 2)), Flag(0, 0), Run(60, 60), k = Shaded(), Keep(in), Flag(0, 1), Run(60, 60);
        CK(k > 100 && OffFloor(in) == 0 && Darkened() == 0, "Darkness %d: the lantern's shadow (%d, %d of the room differ), %d pixels of her darkened", i, k, OffFloor(in), Darkened());  // v3.99.0 SHADE2: (was: the same picture)
    }
    for (i = 0; i < 2; ++i) {  // the light pass at work: her figure is taken down for it
        int n;
        ++g_fxFrame, g_drkF.frame = g_fxFrame, g_drkF.act = 1, g_drkCarryOut = 1, g_lpaOff = 0, g_lpa.frame = g_fxFrame, g_lpa.passed = 0, n = g_lpa.figs = 0, Flag(0, i);
        ((void(__cdecl *)(void))0x52AF60)(), n = g_lpa.figs, g_lpa.figs = 0, g_lpa.frame = 0, g_drkCarryOut = 0;
        CK(n == 1, "the pass gets her figure %s the mark (%d)", i ? "on" : "beside", n);
    }
    g_drkCarry.on = 0, g_lanStep = 0, g_drkLevel = g_drkTo = DS_OFF, g_drkIn = 0, g_dark = 0, memset(&g_drkNow, 0, sizeof g_drkNow), LanShApply();
    ((BYTE *)(ULONG_PTR)0x1091AD0)[0x19] = 1, k = Look(60);
    CK(k == with, "Darkness Off again (%d of %d)", k, with);
    *(WORD *)(g_mod[0] + 0xE4) = 3, k = Look(60);
    CK(k == 0, "a figure without a shadow (bit 2): none (%d)", k);
    *(WORD *)(g_mod[0] + 0xE4) = 0x21, k = Look(60);
    CK(k == 0, "a dimmed one: none (%d)", k);
    // somebody else in the same place: a monster by its flag 7, Eileen by the floor under her, her weapon by its owner
    *(WORD *)(g_mod[0] + 0xE4) = 1, D(0x10A0F20 + 0x1B0) = 0;
    CK(Look(60) == 0, "nobody we know: the game's way (%d)", Shaded());
    *(short *)(g_task[0] + 0x414) = 5, D(g_work[0] + 0x5C) = 0x100;
    CK(Look(60) == 0, "a monster made dark for another reason: none (%d)", Shaded());
    D(g_work[0] + 0x5C) = 0x80;
    CK(Look(60) == with, "a monster on the mark: its shadow (%d of %d)", Shaded(), with);
    *(short *)(g_task[0] + 0x414) = 0x13;
    CK(Look(60) == 0, "no monster's number: none (%d)", Shaded());
    *(short *)(g_task[0] + 0x414) = 0;
    {
        BYTE *const slot = (BYTE *)(ULONG_PTR)TP_BASE, *const wslot = slot + TP_REC;  // two slots of the game's task pool
        memcpy(slot, g_task[0], 0x430), memcpy(wslot, g_task[0], 0x430);
        D(0x1093B00) = (DWORD)(ULONG_PTR)slot, D(0xFCE6B4) = (DWORD)(ULONG_PTR)slot, D(0xFCE5B0) = (DWORD)(ULONG_PTR)wslot;
        D(g_work[0] + 0x18) = (DWORD)(ULONG_PTR)g_mod[0], D(g_work[0] + 0x20C) = (DWORD)(ULONG_PTR)g_poly[1];
        CK(TaskSlotOk(slot) && TaskSlotOk(wslot), "the slots are live");
        CK(Look(60) == with, "Eileen on the mark: her shadow (%d of %d)", Shaded(), with);
        D(g_work[0] + 0x20C) = (DWORD)(ULONG_PTR)g_poly[0];
        CK(Look(60) == 0, "Eileen beyond the wall, no mark under her: none (%d)", Shaded());
        D(g_work[0] + 0x20C) = 0;
        CK(Look(60) == 0, "no floor under her: none (%d)", Shaded());
        D(g_work[0] + 0x20C) = (DWORD)(ULONG_PTR)g_poly[1];
        D(wslot + 0x404) = 0x4456C0, D(wslot + 0x408) = (DWORD)(ULONG_PTR)g_wep, D(g_wep + 0xF0) = (DWORD)(ULONG_PTR)g_work[0];
        CK(ShfShadeWho(wslot, g_wep) == 4, "her weapon with her");
        D(g_wep + 0xF0) = (DWORD)(ULONG_PTR)g_work[1];
        CK(ShfShadeWho(wslot, g_wep) == 0, "a weapon of somebody else: not");
        D(0xFCE6B4) = D(0xFCE5B0) = 0, memset(slot, 0, 2 * TP_REC);
    }
    D(0x10A0F20 + 0x340) = (DWORD)(ULONG_PTR)g_mod[1];
    CK(ShfShadeWho(g_task[1], g_mod[1]) == 2, "the weapon in hand");
    D(0x10A0F20 + 0x340) = 0;
    CK(!g_shfOff, "no fault on the way");
    // a fault while the floor is looked at: the game's way, for good
    D(0x1093B00) = (DWORD)(ULONG_PTR)g_task[0], *(short *)(g_task[0] + 0x414) = 5, D(g_task[0] + 0x408) = 0x10;
    CK(Look(3) == 0 && g_shfOff && *(WORD *)(g_mod[0] + 0xE4) == 1, "a fault: the game's way (%d, off %d)", Shaded(), g_shfOff);
    g_drbIn = 0, g_shfDrawT = g_shfDrawM = NULL;  // v3.99.0 SHADE2
    g_shfOff = 0, Flag(0, 0), D(0x52AF96) = call, g_loop = 0, D(0x10A0930) = 0, D(0x1093B00) = D(0x1093BB0) = 0;
    D(0x10A0F20 + 0x1B0) = 0, fclose(g_log), g_log = was, g_logLevel = level, g_fxOn = fxOn, g_fx[FX_FILTER] = filt, F(0x10A0F60)[0] = F(0x10A0F60)[2] = 0;
}

int main(int argc, char **argv)
{
    if (argc < 2 || strcmp(argv[1], "child")) {
        int tries, i;
        for (tries = 0; tries < 20; ++tries) {
            char exe[MAX_PATH], cmd[3 * MAX_PATH];
            STARTUPINFOA si = { sizeof si };
            PROCESS_INFORMATION pi;
            DWORD rc = 1;
            GetModuleFileNameA(NULL, exe, sizeof exe);
            sprintf_s(cmd, sizeof cmd, "\"%s\" child", exe);
            for (i = 1; i < argc; ++i) strcat_s(cmd, sizeof cmd, " \""), strcat_s(cmd, sizeof cmd, argv[i]), strcat_s(cmd, sizeof cmd, "\"");
            if (!CreateProcessA(exe, cmd, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi)) return printf("cannot start myself\n"), 1;
            if (!VirtualAllocEx(pi.hProcess, (void *)0x400000, 0x1000000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)) {
                TerminateProcess(pi.hProcess, 9); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); continue;
            }
            ResumeThread(pi.hThread);
            WaitForSingleObject(pi.hProcess, 300000);
            GetExitCodeProcess(pi.hProcess, &rc);
            CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
            if (rc != 0 && rc != 1) printf("shadows_fade_test: the child ended with %08lX\n", rc);
            return (int)rc;
        }
        return printf("the block at 0x400000 is not free\n"), 1;
    }
    setvbuf(stdout, NULL, _IONBF, 0);
    SetUnhandledExceptionFilter(Crash);
    if (argc > 2 && (!strcmp(argv[2], "strip") || !strcmp(argv[2], "figures"))) W = WMAX, H = HMAX;
    if (!LoadExe()) return printf("the stock exe is not there\n"), 1;
    {
        static const BYTE place[] = { 0x8B, 0x48, 0x10, 0x89, 0x0F, 0x8B, 0x48, 0x14, 0x89, 0x4F, 0x04, 0x8B, 0x48, 0x18, 0x89, 0x4F, 0x08, 0xC7, 0x47, 0x0C, 0, 0, 0x80, 0x3F, 0xC3 };
        memcpy((void *)0x55C090, place, sizeof place);
        Jmp(0x4174F0, MakeBuf), Jmp(0x417410, MakeBuf), Jmp(0x58300A, Turn);
        ((void(__cdecl *)(void))0x402400)();
    }
    strcpy_s(g_iniPath, sizeof g_iniPath, "X:\\none\\SH4Refined.ini");
    DevMake(), Mesh(NULL);
    D(0x6E7D94) = (DWORD)(ULONG_PTR)&g_dev, D(0x6E7D98) = (DWORD)(ULONG_PTR)&g_back, D(0x6E7D9C) = (DWORD)(ULONG_PTR)&g_depth, D(0x12E7C40) = (DWORD)(ULONG_PTR)&g_mask;
    D(0x5D524C) = W, D(0x5D5250) = H, *F(0xF2A86C) = 2000, D(0xF2A868) = 1;
    D(0xFD5A90) = 5, D(0xFD5A94) = 1, ((BYTE *)(ULONG_PTR)0x1091AD0)[0x19] = 1, D(0x699C30) = 0;
    ShadowsInstall();
    CK(g_shOn, "the shadows' hooks are in");
    if (argc > 3 && !strcmp(argv[2], "strip")) return Strip(argv[3], argc > 4 ? argv[4] : NULL), 0;
    if (argc > 3 && !strcmp(argv[2], "figures")) { if (argc > 4) Mesh(argv[4]); TestFigures(argv[3]); return g_bad != 0; }  // v3.93.1 BODY: figures <out> [pose]: pictures
    if (argc > 3 && !strcmp(argv[2], "cost")) return Cost(argv[3]), 0;
    TestJump();
    TestS1();
    TestNoLamp();  // v3.95.1 VANISH
    TestShade();  // v3.99.0 SHADOW
    TestFigures(NULL);  // v3.93.1 BODY
    printf("shadows_fade_test: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
