// lantern_pass_host_test.c: v3.92 L6: the lantern's own light pass (lantern_pass.inc) over the whole mod source, the game's own code and a small
// software Direct3D 8 device (colour, depth, 8 stencil bits, every state kept, vertex and pixel shaders run token by token). The game's memory
// 0x400000..0x1400000 is a block with the stock exe's sections in it (the program starts itself a second time to get it). A real room of the game's
// data is drawn by the game's own map drawer 0x424830, figures of boxes throw their shadows by its own 0x55C860 / 0x424E80, and its step 0x4EF760
// ends the shadows. Stand-ins in the exe: a part's picture 0x4232B0, the box test, the light choice, the composite 0x55F660, the draw passes behind it.
//   lantern_pass_host_test            the checks (L6_BASE defined: only what a tree without the pass can do), in parts side by side (v3.95.1 BD04: Parts)
//   lantern_pass_host_test part <n>  one of them; 0: all in one process, one after the other (3 minutes)
//   lantern_pass_host_test calls     the sum of all device calls and of the pictures with the key off (to hold against another tree)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
static BOOL TestWpps(const char *sect, const char *key, const char *val, const char *path);
static DWORD TestGpps(const char *sect, const char *key, const char *def, char *out, DWORD n, const char *path);
static UINT TestGpi(const char *sect, const char *key, int def, const char *path);
#define GetPrivateProfileIntA TestGpi
#undef WritePrivateProfileStringA
#undef GetPrivateProfileStringA
#define WritePrivateProfileStringA TestWpps
#define GetPrivateProfileStringA TestGpps
#include "../src/sh4windowmod.c"
#include "dark_vs11.h"

static int g_bad, g_n;
static int Bad(int line, const char *f, ...) { va_list a; if (++g_bad < 60) printf("BAD line %d: ", line), va_start(a, f), vprintf(f, a), va_end(a), printf("\n"); return 0; }
#define CK(c, ...) ((void)(++g_n, (c) ? 0 : Bad(__LINE__, __VA_ARGS__)))
#define D(a) (*(DWORD *)(ULONG_PTR)(a))
#define F(a) ((float *)(ULONG_PTR)(a))
#define P 0x10A0F20
static struct { char s[32], k[48], v[128]; int on; } g_ini[600];
static int IniAt(const char *s, const char *k)
{
    int i;
    for (i = 0; i < 600; ++i)
        if (g_ini[i].on && !_stricmp(g_ini[i].s, s) && !_stricmp(g_ini[i].k, k)) return i;
    return -1;
}
static BOOL TestWpps(const char *sect, const char *key, const char *val, const char *path)
{
    int i;
    (void)path;
    if (!sect) return TRUE;
    if (!key) { for (i = 0; i < 600; ++i) if (g_ini[i].on && !_stricmp(g_ini[i].s, sect)) g_ini[i].on = 0; return TRUE; }
    i = IniAt(sect, key);
    if (!val) { if (i >= 0) g_ini[i].on = 0; return TRUE; }
    if (i < 0) for (i = 0; i < 599 && g_ini[i].on; ++i) {}
    g_ini[i].on = 1, strcpy_s(g_ini[i].s, 32, sect), strcpy_s(g_ini[i].k, 48, key), strncpy_s(g_ini[i].v, 128, val, _TRUNCATE);
    return TRUE;
}
static DWORD TestGpps(const char *sect, const char *key, const char *def, char *out, DWORD n, const char *path)
{
    const int i = sect && key ? IniAt(sect, key) : -1;
    (void)path;
    strncpy_s(out, n, i >= 0 ? g_ini[i].v : def ? def : "", _TRUNCATE);
    return (DWORD)strlen(out);
}
static void SetKey(const char *k, const char *v) { TestWpps("ScreenEffects", k, v, ""); }
static UINT TestGpi(const char *sect, const char *key, int def, const char *path) { const int i = IniAt(sect, key); (void)path; return i < 0 ? (UINT)def : (UINT)atoi(g_ini[i].v); }

// ---------------------------------------------------------------- the device
#ifdef L6_BIG  // (for pictures to look at)
#define W 640
#define H 360
#else
#define W 160
#define H 90
#endif
typedef struct Obj { void **vt; int ref, kind; BYTE *mem; UINT size, w, h; } Obj;  // kind 1 texture (A8R8G8B8), 2 buffer, 3 the depth surface
static Obj g_obj[20000], g_dsObj = { NULL, 1, 3 }, g_rtObj = { NULL, 1, 3 };
static int g_objN;
static struct { void **vt; } g_dev;
static void *g_vt[100], *g_vtO[32];
typedef struct { DWORD rs[256], ts[8][32], vs, ps; float c[96][4], psc[8][4]; Obj *tex[4], *vb[2], *ib; UINT stride[2], base; Viewport8 vp; } State;
static State S;
typedef struct { const DWORD *code; int ps, gone; } Shader;
static Shader g_sh[600];
static int g_shN = 1, g_dips, g_ups, g_clears, g_failDraw, g_faultDraw, g_failMake, g_failGet, g_failClear, g_lost, g_volTris, g_hashOn;
static unsigned g_hash;
static float g_col[W * H][3], g_z[W * H], g_wp[W * H][3], g_al[W * H][3];
static BYTE g_st[W * H], g_soft[W * H];     // soft: something without a depth of its own was drawn there
static int g_thirdBase;                     // v4.0.0 THIRD: ... of the third list
static BYTE g_thirdAt[W * H];               // ... 1: it has drawn this pixel, 2: a hair behind what is there (a seam: the pass draws that hair nearer, both walls light it)
static int g_base;                          // the game's own draws run: note place and picture of each pixel
static BYTE g_thunk[100][12];
static void Hash(DWORD a, DWORD b, DWORD c) { if (g_hashOn) g_hash = (((g_hash ^ a) * 16777619u ^ b) * 16777619u ^ c) * 16777619u; }
static void HashMem(const void *p, size_t n) { const BYTE *b = (const BYTE *)p; if (g_hashOn) while (n--) g_hash = (g_hash ^ *b++) * 16777619u; }
static int Id(const Obj *o) { return o ? (int)(o - g_obj) + 1 : 0; }
static void __cdecl Trap(int k) { printf("FAILED: the device has no method %d\n", k); ExitProcess(3); }
static ULONG __stdcall ORef(Obj *o) { return ++o->ref; }
static ULONG __stdcall ORel(Obj *o) { CK(o->ref > 0, "an object given back too often"); return --o->ref; }
static Obj *New(int kind, UINT size, UINT w, UINT h)
{
    Obj *o = &g_obj[g_objN++];
    if (g_objN >= 20000) { printf("FAILED: too many objects\n"); ExitProcess(4); }
    o->vt = g_vtO, o->ref = 1, o->kind = kind, o->size = size, o->w = w, o->h = h, o->mem = (BYTE *)calloc(1, size + 16);
    return o;
}
static HRESULT __stdcall DCoop(void *d) { (void)d; return g_lost ? 0x88760868 : 0; }
static HRESULT __stdcall DMakeTex(void *d, UINT w, UINT h, UINT l, DWORD u, DWORD f, DWORD pool, void **o) { (void)d, (void)l, (void)u, (void)pool; if (g_failMake || f != 21) return E_FAIL; *o = New(1, 4 * w * h, w, h); return 0; }
// v3.93.1 PASS: the volume's own two buffers: kind 3 (DEFAULT, dynamic); g_failBuf: this many makings are refused; g_vols: draws from them
static int g_lpaBufTest, g_failBuf, g_failLock, g_locks, g_vols, g_ownMade;
static HRESULT __stdcall DMakeBuf(void *d, UINT n, DWORD a, DWORD b, DWORD c, void **o)
{
    (void)d, (void)b;
    if (!c && a == 0x208) { if (g_failBuf) return --g_failBuf, 0x8876086C; ++g_ownMade, *o = New(3, n, 0, 0); return 0; }
    *o = New(2, n, 0, 0);
    return 0;
}
static HRESULT __stdcall ODesc(Obj *t, UINT l, FxSurfDesc8 *o) { (void)l; memset(o, 0, sizeof *o); o->fmt = 21, o->w = t->w, o->h = t->h; return 0; }
static HRESULT __stdcall OLock(Obj *t, UINT l, void *o, const RECT *r, DWORD f) { struct { int pitch; void *bits; } *q = o; (void)l, (void)r, (void)f; q->pitch = (int)(4 * t->w), q->bits = t->mem; return 0; }
static HRESULT __stdcall OUnlock(Obj *t, UINT l) { (void)t, (void)l; return 0; }
static HRESULT __stdcall DsDesc(Obj *t, FxSurfDesc8 *o) { (void)t; memset(o, 0, sizeof *o); o->fmt = 75 /*D24S8*/, o->w = W, o->h = H; return 0; }
static HRESULT __stdcall BLock(Obj *b, UINT o, UINT n, BYTE **p, DWORD f)
{
    if (b->kind == 3) {
        ++g_locks, CK(f == 0x2000 && !o && n && n <= b->size, "one upload, what was there is thrown away (%lX, %u, %u)", f, o, n);
        if (g_failLock && !--g_failLock) return 0x8876086C;
        memset(b->mem, 0xCC, n);
    }
    *p = b->mem + o;
    return 0;
}
static HRESULT __stdcall BUnlock(Obj *b) { (void)b; return 0; }
static HRESULT __stdcall DGetDs(void *d, void **o) { (void)d; *o = &g_dsObj, ++g_dsObj.ref; return 0; }
static HRESULT __stdcall DGetRt(void *d, void **o) { (void)d; *o = &g_rtObj, ++g_rtObj.ref; return 0; }  // v3.91.3 SKY: the back buffer is the target
static HRESULT __stdcall DGetBb(void *d, UINT i, int k, void **o) { (void)i, (void)k; return DGetRt(d, o); }
// v3.109.0 WALLS: a second target with its own depth: the faint layer's picture. What the pixels are written to is swapped with it
static Obj g_ds2Obj = { NULL, 1, 3 }, g_rt2Obj = { NULL, 1, 3 };
static int g_onLayer, g_failRt;
static float g_layCol[W * H][3], g_layZ[W * H];
static BYTE g_laySt[W * H];
static void Swap(void *a, void *b, size_t n) { BYTE *p = a, *q = b; while (n--) { const BYTE t = *p; *p++ = *q, *q++ = t; } }
static HRESULT __stdcall DSetRt2(void *d, Obj *rt, Obj *ds)
{
    const int to = rt == &g_rt2Obj;
    (void)d;
    if (g_failRt && !--g_failRt) return E_FAIL;
    CK(to ? ds == &g_ds2Obj : rt == &g_rtObj && ds == &g_dsObj, "a target with its own depth");
    if (to != g_onLayer) Swap(g_col, g_layCol, sizeof g_layCol), Swap(g_z, g_layZ, sizeof g_layZ), Swap(g_st, g_laySt, sizeof g_laySt), g_onLayer = to;
    S.vp.x = S.vp.y = 0, S.vp.w = W, S.vp.h = H;
    return 0;
}
static HRESULT __stdcall DMakeDs(void *d, UINT w, UINT h, DWORD f, DWORD ms, Obj **o) { (void)d, (void)w, (void)h, (void)f, (void)ms; ++g_ds2Obj.ref, *o = &g_ds2Obj; return 0; }
static HRESULT __stdcall OLevel(Obj *t, UINT l, Obj **o) { (void)t, (void)l; ++g_rt2Obj.ref, *o = &g_rt2Obj; return 0; }
static HRESULT __stdcall DClear(void *d, DWORD n, const void *r, DWORD f, DWORD c, float z, DWORD s)
{
    if (f == 3 && g_onLayer) { int i; memset(g_col, 0, sizeof g_col); for (i = 0; i < W * H; ++i) g_z[i] = z; return 0; }
    (void)d, (void)n, (void)r, (void)c, (void)z;
    if (f == 1 && g_drkF.parts == 1) return 0;  // v3.91.3 SKY: the background before the first part (dark_sky_host_test.c); no picture's colour is kept here
    ++g_clears, Hash(36, f, s);
    CK(f == 4 && !S.vp.x && !S.vp.y && S.vp.w == W && S.vp.h == H, "only the stencil, the whole of it (%lu, %lu x %lu)", f, S.vp.w, S.vp.h);
    if (g_failClear && !--g_failClear) return E_FAIL;
    memset(g_st, (int)s, sizeof g_st);
    return 0;
}
static HRESULT __stdcall DSetVp(void *d, const Viewport8 *v) { (void)d; S.vp = *v; Hash(40, v->w, v->h); return 0; }
static HRESULT __stdcall DGetVp(void *d, Viewport8 *v) { (void)d; *v = S.vp; return 0; }
static HRESULT __stdcall DSetRs(void *d, DWORD s, DWORD v) { (void)d; S.rs[s & 255] = v; Hash(50, s, v); return 0; }
// v3.93.1 PASS: what the user's own chain (GOG's d3d8.dll > ori_d3d8.dll > a d3d9.dll) does, measured with a program of its own over copies of those files
// (staging\v3931in\NOTES_PASS.md). 1: dgVoodoo2, Direct3D 11 and 12 alike: a state that Direct3D 9 does not have cannot be asked for (setting it is taken).
// 2: Windows' own d3d9.dll: the answer to some of them is yes and BAADCAFE. 0: takes and knows everything (as this device was before)
static int g_chain = 1, g_asked47;
static struct { Obj *vb[2], *ib; UINT stride[2], base; } g_named;  // ori_d3d8.dll's own memory: a Set.. of the same buffer never reaches the device
static int NoRs(DWORD s)
{
    static const BYTE dg[] = { 0, 1, 2, 3, 4, 5, 6, 10, 11, 12, 13, 17, 18, 21, 30, 31, 32, 33, 39, 40, 41, 42, 43, 44, 45, 46, 47, 49, 50, 51, 138, 144, 149, 150, 164, 177, 196, 197 };
    static const BYTE yes[] = { 0, 42, 47, 50, 138, 149, 150, 177 };  // (Windows' d3d9: these with BAADCAFE; 40 is answered)
    int i;
    for (i = 0; g_chain == 2 && i < (int)sizeof yes; ++i) if (s == yes[i]) return 2;
    if (s >= 61 && s <= 127) return g_chain == 2 && (s <= 63 || s >= 96) ? 2 : 1;
    if (s >= 210) return g_chain;
    for (i = 0; i < (int)sizeof dg; ++i) if (s == dg[i]) return !(g_chain == 2 && s == 40);
    return 0;
}
static HRESULT __stdcall DGetRs(void *d, DWORD s, DWORD *v) { (void)d; if (g_chain && NoRs(s)) { g_asked47 += s == 47; if (NoRs(s) == 1) return (HRESULT)0x8876086C; *v = 0xBAADCAFE; return 0; } if (g_failGet && !--g_failGet) return E_FAIL; *v = S.rs[s & 255]; return 0; }
static HRESULT __stdcall DSetTs(void *d, DWORD s, DWORD t, DWORD v) { (void)d; S.ts[s & 7][t & 31] = v; Hash(63 + (s << 8), t, v); return 0; }
static HRESULT __stdcall DGetTs(void *d, DWORD s, DWORD t, DWORD *v) { (void)d; *v = S.ts[s & 7][t & 31]; return 0; }
static HRESULT __stdcall DSetTex(void *d, DWORD s, Obj *t) { (void)d; S.tex[s & 3] = t; Hash(61, s, (DWORD)Id(t)); return 0; }
static HRESULT __stdcall DGetTex(void *d, DWORD s, Obj **t) { (void)d; if ((*t = S.tex[s & 3]) != NULL) ++(*t)->ref; return 0; }
static HRESULT __stdcall DSetVs(void *d, DWORD v) { (void)d; if (v >= 1000 && (v - 1000 >= (DWORD)g_shN || g_sh[v - 1000].gone || g_sh[v - 1000].ps)) { CK(0, "a vertex shader the device does not have"); return E_FAIL; } S.vs = v; Hash(76, v, 0); return 0; }
static HRESULT __stdcall DGetVs(void *d, DWORD *v) { (void)d; *v = S.vs; return 0; }
static HRESULT __stdcall DSetPs(void *d, DWORD v) { (void)d; if (v && (v - 1000 >= (DWORD)g_shN || g_sh[v - 1000].gone || !g_sh[v - 1000].ps)) { CK(0, "a pixel shader the device does not have"); return E_FAIL; } S.ps = v; Hash(88, v, 0); return 0; }
static HRESULT __stdcall DGetPs(void *d, DWORD *v) { (void)d; *v = S.ps; return 0; }
static HRESULT Make(const DWORD *code, DWORD *h, int ps)
{
    DWORD n = 1, *own;
    if (g_failMake || g_lost || g_shN >= 600) return E_FAIL;
    while (code[n++] != 0xFFFF) {}
    own = (DWORD *)malloc(4 * n), memcpy(own, code, 4 * n);
    g_sh[g_shN].code = own, g_sh[g_shN].ps = ps, *h = 1000 + (DWORD)g_shN++;
    return 0;
}
static HRESULT __stdcall DMakeVs(void *d, const DWORD *decl, const DWORD *code, DWORD *h, DWORD use) { (void)d, (void)decl, (void)use; return Make(code, h, 0); }
static HRESULT __stdcall DMakePs(void *d, const DWORD *code, DWORD *h) { (void)d; return Make(code, h, 1); }
static HRESULT __stdcall DDel(void *d, DWORD h) { (void)d; CK(h - 1000 < (DWORD)g_shN && !g_sh[h - 1000].gone && h != S.vs && h != S.ps, "a shader deleted twice, or while it is set"); g_sh[h - 1000].gone = 1; return 0; }
static HRESULT __stdcall DVsc(void *d, DWORD r, const void *v, DWORD n) { (void)d; CK(r + n <= 96, "constants"); memcpy(S.c[r], v, 16 * n); Hash(79, r, n), HashMem(v, 16 * n); return 0; }
static HRESULT __stdcall DGetVsc(void *d, DWORD r, void *v, DWORD n) { (void)d; memcpy(v, S.c[r], 16 * n); return 0; }
static HRESULT __stdcall DPsc(void *d, DWORD r, const void *v, DWORD n) { (void)d; memcpy(S.psc[r], v, 16 * n); Hash(91, r, n), HashMem(v, 16 * n); return 0; }
static HRESULT __stdcall DGetPsc(void *d, DWORD r, void *v, DWORD n) { (void)d; memcpy(v, S.psc[r], 16 * n); return 0; }
static HRESULT __stdcall DSetStream(void *d, UINT n, Obj *b, UINT s) { (void)d; if (g_chain && g_named.vb[n & 1] == b && g_named.stride[n & 1] == s) return 0; g_named.vb[n & 1] = b, g_named.stride[n & 1] = s; S.vb[n & 1] = b, S.stride[n & 1] = s; Hash(83 + (n << 8), (DWORD)Id(b), s); return 0; }
static HRESULT __stdcall DGetStream(void *d, UINT n, Obj **b, UINT *s) { (void)d; *b = g_chain ? g_named.vb[n & 1] : S.vb[n & 1], *s = g_chain ? g_named.stride[n & 1] : S.stride[n & 1]; if (*b) ++(*b)->ref; return 0; }
static HRESULT __stdcall DSetIx(void *d, Obj *b, UINT s) { (void)d; if (g_chain && g_named.ib == b && g_named.base == s) return 0; g_named.ib = b, g_named.base = s; S.ib = b, S.base = s; Hash(85, (DWORD)Id(b), s); return 0; }
static HRESULT __stdcall DGetIx(void *d, Obj **b, UINT *s) { (void)d; *b = g_chain ? g_named.ib : S.ib, *s = g_chain ? g_named.base : S.base; if (*b) ++(*b)->ref; return 0; }

typedef struct { float x, y, z, iw, a[15]; } Vx;  // a: colour 4, t0 2, t1 2, t2 2, fog, place 3, spare
#define NA 14
static int Cmp(DWORD f, double a, double b) { return f == 8 || (f == 2 && a < b) || (f == 3 && a == b) || (f == 4 && a <= b) || (f == 5 && a > b) || (f == 6 && a != b) || (f == 7 && a >= b); }
static void Sten(BYTE *s, DWORD op)
{
    const BYTE m = (BYTE)S.rs[59], v = op == 1 ? *s : op == 2 ? 0 : op == 3 ? (BYTE)S.rs[57] : op == 7 ? (BYTE)(*s + 1) : op == 8 ? (BYTE)(*s - 1) : (Trap(400 + op), 0);
    *s = (BYTE)((*s & ~m) | (v & m));
}
static void Tex4(const Obj *t, float u, float v, int linear, int clamp, float o[4])
{
    const float x = u * t->w - 0.5f, y = v * t->h - 0.5f;
    const int xi = (int)floorf(linear ? x : x + 0.5f), yi = (int)floorf(linear ? y : y + 0.5f);
    int i, k;
    for (k = 0; k < 4; ++k) o[k] = 0;
    for (i = 0; i < (linear ? 4 : 1); ++i) {
        int a = xi + (i & 1), b = yi + (i >> 1);
        const float fx = x - floorf(x), fy = y - floorf(y), w = !linear ? 1 : (i & 1 ? fx : 1 - fx) * (i >> 1 ? fy : 1 - fy);
        DWORD p;
        if (clamp) a = a < 0 ? 0 : a >= (int)t->w ? (int)t->w - 1 : a, b = b < 0 ? 0 : b >= (int)t->h ? (int)t->h - 1 : b;
        else a = ((a % (int)t->w) + (int)t->w) % (int)t->w, b = ((b % (int)t->h) + (int)t->h) % (int)t->h;
        p = ((const DWORD *)t->mem)[b * t->w + a];
        for (k = 0; k < 4; ++k) o[k] += w * (float)(p >> (k == 3 ? 24 : 16 - 8 * k) & 255) / 255.0f;
    }
}
static void Ps(const DWORD *p, const float *a, float o[4])  // ps.1.1: tex, sub, mul, v3.102.0 NITE: mad, _x4 (what the pass uses; another instruction ends the test)
{
    float r[2][4] = { { 0 } }, t[4][4] = { { 0 } };
    CK(*p == 0xFFFF0101u, "ps.1.1"); ++p;
    while (*p != 0xFFFF) {
        const DWORD op = *p & 0xFFFF, d = p[1];
        float s[3][4];
        const int ns = op == 4 ? 3 : 2, sh = 1 << (d >> 24 & 15);
        int i, k, nc = 0;
        if (op == 0x42) { const int n = (int)(d & 3); if (S.tex[n]) Tex4(S.tex[n], a[4 + 2 * n], a[5 + 2 * n], S.ts[n][16] == 2, S.ts[n][13] == 3, t[n]); p += 2; continue; }
        if (op != 3 && op != 5 && op != 4) Trap(500 + op);
        for (i = 0; i < ns; ++i) {
            const DWORD q = p[2 + i], ty = q >> 28 & 7;
            const float *f = ty == 0 ? r[q & 1] : ty == 1 ? a : ty == 2 ? S.psc[q & 7] : t[q & 3];
            nc += ty == 2, memcpy(s[i], f, 16);
            CK((q & 0x0FFF0000u) == 0x00E40000u, "a source without modifiers");
        }
        CK(nc < 2, "one constant an instruction");
        for (k = 0; k < 4; ++k) { float v = (op == 3 ? s[0][k] - s[1][k] : op == 4 ? s[0][k] * s[1][k] + s[2][k] : s[0][k] * s[1][k]) * (float)sh; if (d & 0x100000) v = v < 0 ? 0 : v > 1 ? 1 : v; r[d & 1][k] = v; }
        p += 2 + ns;
    }
    memcpy(o, r[0], 16);
}
static void Pixel(int x, int y, float z, const Vx *v, const float b[3])
{
    const int at = y * W + x;
    float a[NA], src[4], tex[4] = { 1, 1, 1, 1 }, w = 0;
    int k, zok;
    if (S.rs[52] && !Cmp(S.rs[56], S.rs[57] & S.rs[58] & 255, g_st[at] & S.rs[58] & 255)) { Sten(&g_st[at], S.rs[53]); return; }
    if (!(S.rs[168] & 15)) goto depth;
    for (k = 0; k < 3; ++k) w += b[k] * v[k].iw;
    for (k = 0; k < NA; ++k) a[k] = (b[0] * v[0].iw * v[0].a[k] + b[1] * v[1].iw * v[1].a[k] + b[2] * v[2].iw * v[2].a[k]) / w;
    for (k = 0; k < 4; ++k) a[k] = a[k] < 0 ? 0 : a[k] > 1 ? 1 : a[k];
    if (S.ps) Ps(g_sh[S.ps - 1000].code, a, src);
    else {
        if (S.tex[0]) Tex4(S.tex[0], a[4], a[5], 0, 0, tex);
        for (k = 0; k < 4; ++k) src[k] = tex[k] * a[k];
    }
    if (S.rs[15] && !Cmp(S.rs[25], (int)(src[3] * 255 + .5f), (int)(S.rs[24] & 255))) return;
depth:
    zok = !S.rs[7] || Cmp(S.rs[23], z, g_z[at]);
    if (S.rs[52]) Sten(&g_st[at], zok ? S.rs[55] : S.rs[54]);
    if (g_base == 2 && !zok && z > g_z[at] - 5e-6f) g_thirdAt[at] = 2;
    if (!zok) return;
    if (S.rs[7] && S.rs[14]) g_z[at] = z;
    if (!(S.rs[168] & 15)) return;
    if (S.rs[28]) for (k = 0; k < 3; ++k) { const float f = a[10] < 0 ? 0 : a[10] > 1 ? 1 : a[10], c = (float)(S.rs[34] >> (16 - 8 * k) & 255) / 255.0f; src[k] = f * src[k] + (1 - f) * c; }
    if (g_base == 2) g_thirdAt[at] = 1;
    if (g_base) {
        if (S.rs[14] && (!S.rs[27] || g_base == 2)) g_soft[at] = 0, memcpy(g_wp[at], a + 11, 12), memcpy(g_al[at], tex, 12);
        else g_soft[at] = 1;
    }
    if (S.rs[171] != 1 && S.rs[27]) Trap(700 + S.rs[171]);
    for (k = 0; k < 3; ++k) {
        const float fs = !S.rs[27] || S.rs[19] == 2 ? 1 : S.rs[19] == 5 ? src[3] : S.rs[19] == 6 ? 1 - src[3] : 0, fd = !S.rs[27] ? 0 : S.rs[20] == 2 ? 1 : S.rs[20] == 6 ? 1 - src[3] : S.rs[20] == 5 ? src[3] : 0, q = src[k] * fs + g_col[at][k] * fd;
        if (S.rs[168] >> k & 1) g_col[at][k] = q > 1 ? 1 : q;  // (v3.109.0 WALLS: the mask)
    }
}
static void Tri(const Vx *v)  // screen space (x, y the pixel centres at whole numbers), z
{
    LONGLONG X[3], Y[3], ar, row[3], sx[3], sy[3], edge[3];
    int i, x, y, x0, y0, x1, y1;
    Vx o[3];
    for (i = 0; i < 3; ++i) X[i] = (LONGLONG)floor(v[i].x * 256.0 + 0.5), Y[i] = (LONGLONG)floor(v[i].y * 256.0 + 0.5), o[i] = v[i];
    ar = (X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0]);  // > 0: clockwise on the screen
    if (!ar || (S.rs[22] == 2 && ar > 0) || (S.rs[22] == 3 && ar < 0)) return;
    if (ar < 0) { LONGLONG t = X[1]; X[1] = X[2], X[2] = t, t = Y[1], Y[1] = Y[2], Y[2] = t, ar = -ar, o[1] = v[2], o[2] = v[1]; }
    x0 = y0 = 1 << 20, x1 = y1 = -(1 << 20);
    for (i = 0; i < 3; ++i) {
        const int a = (int)(X[i] >> 8), b = (int)(Y[i] >> 8);
        x0 = a < x0 ? a : x0, y0 = b < y0 ? b : y0, x1 = a + 1 > x1 ? a + 1 : x1, y1 = b + 1 > y1 ? b + 1 : y1;
    }
    if (x0 < (int)S.vp.x) x0 = (int)S.vp.x;
    if (y0 < (int)S.vp.y) y0 = (int)S.vp.y;
    if (x1 > (int)(S.vp.x + S.vp.w) - 1) x1 = (int)(S.vp.x + S.vp.w) - 1;
    if (y1 > (int)(S.vp.y + S.vp.h) - 1) y1 = (int)(S.vp.y + S.vp.h) - 1;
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
                Pixel(x, y, (float)((double)b[0] * o[0].z + (double)b[1] * o[1].z + (double)b[2] * o[2].z), o, b);
            }
    }
}
static void Clip(const float c[3][4], const float a[3][NA])  // clip space: w > 0, 0 <= z <= w, and a wide guard band
{
    typedef struct { float c[4], a[NA]; } Cv;
    Cv p[16], q[16];
    int n = 3, i, k, e;
    for (i = 0; i < 3; ++i) memcpy(p[i].c, c[i], 16), memcpy(p[i].a, a[i], sizeof p[i].a);
    for (e = 0; e < 7; ++e) {
        int m = 0;
        for (i = 0; i < n; ++i) {
            const Cv *u = &p[i], *w = &p[(i + 1) % n];
            float d[2];
            for (k = 0; k < 2; ++k) { const float *g = k ? w->c : u->c; d[k] = e == 0 ? g[3] - 1e-3f : e == 1 ? g[3] - g[2] : e == 2 ? g[2] : e == 3 ? 8 * g[3] - g[0] : e == 4 ? 8 * g[3] + g[0] : e == 5 ? 8 * g[3] - g[1] : 8 * g[3] + g[1]; }
            if (d[0] >= 0) q[m++] = *u;
            if ((d[0] >= 0) != (d[1] >= 0)) {  // the same point whichever way the edge runs
                const Cv *s = d[0] >= 0 ? u : w, *f = d[0] >= 0 ? w : u;
                const float ds = d[0] >= 0 ? d[0] : d[1], de = d[0] >= 0 ? d[1] : d[0], t = ds / (ds - de);
                for (k = 0; k < 4; ++k) q[m].c[k] = s->c[k] + t * (f->c[k] - s->c[k]);
                for (k = 0; k < NA; ++k) q[m].a[k] = s->a[k] + t * (f->a[k] - s->a[k]);
                ++m;
            }
        }
        memcpy(p, q, sizeof(Cv) * (size_t)m), n = m;
        if (n < 3) return;
    }
    for (i = 2; i < n; ++i) {
        const int id[3] = { 0, i - 1, i };
        Vx v[3];
        for (k = 0; k < 3; ++k) {
            const Cv *g = &p[id[k]];
            v[k].x = S.vp.x + (g->c[0] / g->c[3] + 1) * 0.5f * S.vp.w, v[k].y = S.vp.y + (1 - g->c[1] / g->c[3]) * 0.5f * S.vp.h, v[k].z = g->c[2] / g->c[3], v[k].iw = 1 / g->c[3];
            memcpy(v[k].a, g->a, sizeof g->a);
        }
        Tri(v);
    }
}
static HRESULT Draw(DWORD type, UINT nv, const WORD *ix, UINT prims, const BYTE *vb, UINT stride)
{
    static float s_c[65536][4], s_a[65536][NA];
    const DWORD *code = S.vs >= 1000 ? g_sh[S.vs - 1000].code : NULL;
    UINT i, k;
    if (g_faultDraw && !--g_faultDraw) *(volatile int *)8 = 1;
    if (g_failDraw && !--g_failDraw) return E_FAIL;
    if (!code) { CK(0, "a draw without a shader (%lX)", S.vs); return 0; }
    for (i = 0; i < nv; ++i) {
        const BYTE *v = vb + stride * i;
        float in[4][4] = { { 0, 0, 0, 1 }, { 0 }, { 0, 0, 0, 1 }, { 0, 0, 0, 1 } };
        VsOut o;
        memcpy(in[0], v, 12);
        if (stride == 16) memcpy(in[0], v, 16);
        if (stride == 24) for (memcpy(in[2], v + 16, 8), k = 0; k < 4; ++k) in[1][k] = v[k == 3 ? 15 : 14 - k] / 255.0f;
        VsRun((const unsigned *)code, S.c, in, &o);
        if (o.bad) { CK(0, "the vertex shader ran wrong (%d)", o.bad); return 0; }
        memcpy(s_c[i], o.pos, 16), memcpy(s_a[i], o.d0, 16), memcpy(s_a[i] + 4, o.t0, 8), memcpy(s_a[i] + 6, o.t1, 8), memcpy(s_a[i] + 8, o.t2, 8), s_a[i][10] = o.fog[0], memcpy(s_a[i] + 11, v, 12);
    }
    for (i = 0; i < prims; ++i) {
        const WORD *q = ix + (type == 5 ? i : 3 * i);
        const int odd = type == 5 && i & 1, t[3] = { q[0], q[odd ? 2 : 1], q[odd ? 1 : 2] };
        float c[3][4], a[3][NA];
        if (t[0] == t[1] || t[1] == t[2] || t[0] == t[2]) continue;
        for (k = 0; k < 3; ++k) memcpy(c[k], s_c[t[k]], 16), memcpy(a[k], s_a[t[k]], sizeof a[k]);
        Clip((const float(*)[4])c, (const float(*)[NA])a);
    }
    return 0;
}
static HRESULT __stdcall DDip(void *d, DWORD t, UINT lo, UINT nv, UINT start, UINT count)
{
    (void)d;
    ++g_dips, Hash(71 + (t << 8), nv, count), Hash(lo, start, 0);
    if (S.vb[0] && S.vb[0]->kind == 3) ++g_vols, --g_dips, g_volTris += (int)count, CK(t == 4 && !lo && !start && S.stride[0] == 12 && S.ib && S.ib->kind == 3 && !S.base, "the volume's draw from its own buffers");
    if (!S.vb[0] || !S.ib) { CK(0, "a draw without buffers (%p %p; named %p %p)", (void *)S.vb[0], (void *)S.ib, (void *)g_named.vb[0], (void *)g_named.ib); return (HRESULT)0x8876086C; }
    CK(S.vb[0]->ref > 0 && S.ib->ref > 0 && nv * S.stride[0] <= S.vb[0]->size && 2 * (start + (t == 5 ? count + 2 : 3 * count)) <= S.ib->size, "buffers that are there");
    return Draw(t, nv, (const WORD *)S.ib->mem + start, count, S.vb[0]->mem, S.stride[0]);
}
static HRESULT __stdcall DUp(void *d, DWORD t, UINT lo, UINT nv, UINT count, const void *ix, DWORD fmt, const void *v, UINT stride)
{
    HRESULT hr;
    (void)d;
    ++g_ups, g_volTris += (int)count, Hash(73 + (t << 8), nv, count);
    CK(t == 4 && !lo && fmt == 101 && stride == 12, "the volume's draw");
    hr = g_lpaBufTest ? 0 : Draw(t, nv, (const WORD *)ix, count, (const BYTE *)v, stride);
    S.vb[0] = NULL, S.stride[0] = 0, S.ib = NULL;  // (Direct3D 8 leaves both empty behind it)
    return hr;
}
static HRESULT __cdecl MakeBuf(void *d, UINT n, DWORD a, DWORD b, DWORD c, void **o, int e) { (void)d, (void)a, (void)b, (void)c, (void)e; *o = New(2, n, 0, 0); return 0; }
static float *__stdcall Turn(float *o, const float *m) { float t[16]; int i; for (i = 0; i < 16; ++i) t[i] = m[(i & 3) * 4 + i / 4]; memcpy(o, t, 64); return o; }
static void DevMake(void)
{
    static void *ds[20];
    int i;
    for (i = 0; i < 100; ++i) {
        BYTE *t = g_thunk[i];
        const DWORD rel = (DWORD)(ULONG_PTR)Trap - (DWORD)(ULONG_PTR)(t + 10);
        t[0] = 0x68, memcpy(t + 1, &i, 4), t[5] = 0xE8, memcpy(t + 6, &rel, 4), g_vt[i] = t;
        if (i < 32) g_vtO[i] = t;
        if (i < 20) ds[i] = t;
    }
    VirtualProtect(g_thunk, sizeof g_thunk, PAGE_EXECUTE_READWRITE, (DWORD *)&i);
    ds[2] = ORel, ds[8] = DsDesc, g_dsObj.vt = g_rtObj.vt = g_ds2Obj.vt = g_rt2Obj.vt = ds;
    g_vtO[1] = ORef, g_vtO[2] = ORel, g_vtO[11] = BLock, g_vtO[12] = BUnlock, g_vtO[14] = ODesc, g_vtO[16] = OLock, g_vtO[17] = OUnlock;
    g_vtO[15] = OLevel, g_vt[26] = DMakeDs, g_vt[31] = DSetRt2;  // v3.109.0 WALLS
    g_vt[3] = DCoop, g_vt[20] = DMakeTex, g_vt[23] = g_vt[24] = DMakeBuf, g_vt[16] = DGetBb, g_vt[32] = DGetRt, g_vt[33] = DGetDs, g_vt[36] = DClear, g_vt[40] = DSetVp, g_vt[41] = DGetVp, g_vt[50] = DSetRs, g_vt[51] = DGetRs;
    g_vt[60] = DGetTex, g_vt[61] = DSetTex, g_vt[62] = DGetTs, g_vt[63] = DSetTs, g_vt[71] = DDip, g_vt[73] = DUp, g_vt[75] = DMakeVs, g_vt[76] = DSetVs, g_vt[77] = DGetVs, g_vt[78] = DDel;
    g_vt[79] = DVsc, g_vt[80] = DGetVsc, g_vt[83] = DSetStream, g_vt[84] = DGetStream, g_vt[85] = DSetIx, g_vt[86] = DGetIx, g_vt[87] = DMakePs, g_vt[88] = DSetPs, g_vt[89] = DGetPs, g_vt[90] = DDel, g_vt[91] = DPsc, g_vt[92] = DGetPsc;
    g_dev.vt = g_vt;
}

// ---------------------------------------------------------------- the world
static __declspec(align(16)) BYTE g_camera[0x290], g_mod[4][0x100], g_mesh[70000];
static __declspec(align(16)) float g_bind[96][16], g_mats[4][96][16];
static BYTE g_skel[0x40], *g_room;
static int g_bones = 9, g_figs = 2, g_comps, g_passes, g_figDraw = 1;
static Obj *g_tx[8];
static int g_pass2;
static State g_before;
static float g_dark[W * H][3];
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
static void Mesh(void)  // a man of nine boxes
{
    BYTE *at = g_mesh + 0x40;
    int i;
    for (i = 0; i < 96; ++i) memset(g_bind[i], 0, 64), g_bind[i][0] = g_bind[i][5] = g_bind[i][10] = g_bind[i][15] = 1;
    D(g_mesh) = 0x0FC07000, D(g_mesh + 0xC) = 9, D(g_mesh + 0x10) = 0x1C, D(g_mesh + 0x14) = 9, D(g_mesh + 0x18) = 0x4000;
    for (i = 0; i < 9; ++i) memcpy(g_mesh + 0x4000 + 64 * i, g_bind[i], 64), D(g_mesh + 0x1C + 4 * i) = 0x40 + 0x200 * i;
    Box(&at, 0, 0, 0, -205, 0, 26, 45, 14), Box(&at, 0, 1, 0, -285, 0, 13, 16, 13), Box(&at, 0, 2, -14, -125, 0, 10, 40, 10), Box(&at, 0, 3, 14, -125, 0, 10, 40, 10);
    Box(&at, 0, 4, -14, -45, 0, 9, 45, 9), Box(&at, 0, 5, 14, -45, 0, 9, 45, 9), Box(&at, 0, 6, -36, -210, 0, 7, 36, 7), Box(&at, 0, 7, 36, -210, 0, 7, 36, 7), Box(&at, 0, 8, 0, -8, 12, 24, 8, 20);
}
static float g_far = 40000;  // (DrawCameraInit 0x55BD30: 50 and 40000)
static void Camera(float ex, float ey, float ez, float yaw, float pitch)
{
    float *w = F(g_camera);
    const float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch);
    ((void(__cdecl *)(void *))0x41D150)(g_camera);
    F(g_camera + 0x40)[0] = 0.9f, F(g_camera + 0x4C)[0] = 50, F(g_camera + 0x50)[0] = g_far, F(g_camera + 0x48)[0] = (float)W / (float)H;
    w[0] = cy, w[1] = 0, w[2] = -sy, w[3] = 0;                   // right
    w[4] = -sy * sp, w[5] = cp, w[6] = -cy * sp, w[7] = 0;       // down
    w[8] = sy * cp, w[9] = sp, w[10] = cy * cp, w[11] = 0;       // forward
    w[12] = ex, w[13] = ey, w[14] = ez, w[15] = 1;
    D(g_camera + 0x280) |= 1;
    D(0xF2A848) = (DWORD)(ULONG_PTR)g_camera;
}
static void LampAt(int i, float x, float y, float z, float r)  // a shadow light of the room
{
    BYTE *s = (BYTE *)(ULONG_PTR)(0x12E5A80 + 0xC0 * i);
    memset(s, 0, 0xC0);
    F(s)[0] = F(s)[1] = F(s)[2] = 1, F(s + 0x20)[0] = x, F(s + 0x20)[1] = y, F(s + 0x20)[2] = z, F(s + 0x20)[3] = 1;
    D(s + 0x30) = 3, F(s + 0x38)[0] = r, D(s + 0xB4) = 0x80000000u | i, s[0xB8] = 1, s[0xBA] = 1;
}
static float g_her[3], g_yaw;
static void Figure(int i, float x, float y, float z)
{
    BYTE *m = g_mod[i];
    int b;
    memset(m, 0, 0x100);
    D(m + 0xB4) = 1, D(m + 0xC0) = D(m + 0xD8) = (DWORD)(ULONG_PTR)g_mats[i], D(m + 0xD4) = (DWORD)(ULONG_PTR)g_mesh, D(m + 0xE0) = (DWORD)(ULONG_PTR)g_skel;
    F(m + 0x10)[0] = x, F(m + 0x10)[1] = y - 170, F(m + 0x10)[2] = z;
    for (b = 0; b < 96; ++b) memcpy(g_mats[i][b], g_bind[b], 64), g_mats[i][b][0] = g_mats[i][b][10] = cosf(g_yaw), g_mats[i][b][8] = sinf(g_yaw), g_mats[i][b][2] = -sinf(g_yaw), g_mats[i][b][12] += x, g_mats[i][b][13] += y, g_mats[i][b][14] += z;
}
static void Stand(float x, float y, float z, float yaw)  // she, a figure ahead of her, the camera behind her
{
    const float fx = sinf(yaw), fz = cosf(yaw);
    float *draw = F(0xED8510);
    g_her[0] = x, g_her[1] = y, g_her[2] = z, g_yaw = yaw;
    memcpy(F(0x10A0F60), g_her, 12), *F(P + 0xA4) = yaw;
    Figure(0, x, y, z), Figure(1, x + 260 * fx - 60 * fz, y, z + 260 * fz + 60 * fx);
    D(P + 0x1B0) = (DWORD)(ULONG_PTR)g_mod[0];
    Camera(x - 420 * fx + 60 * fz, y - 330, z - 420 * fz - 60 * fx, yaw, 0.24f);
    D(0xF2A844) = 0x12E5A80;
    ((int(__cdecl *)(void *))0x424A30)(g_mod[0] + 0xD4);  // (the game's own matrix of the volumes, for the room too)
    memcpy(draw, (void *)0xF29040, 64);
}
static unsigned __int64 __cdecl Bind(const BYTE *part)  // 0x4232B0: one of eight pictures, by the part's number
{
    ((SpSetTex_t)VT(&g_dev, 61))(&g_dev, 0, g_tx[*(const short *)(part + 0xC) & 7]);
    return 0x400000000ull;  // (TCC 1, TFX 0: MODULATE)
}
static __declspec(naked) void BindIn(void)  // behind the 20 bytes the pass looks at: their pushes off again
{
    __asm {
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 8
        jmp Bind
    }
}
static BYTE *RoomFile(const char *name)
{
    static BYTE b[24 << 20];
    char f[MAX_PATH];
    FILE *h;
    size_t n, o;
    sprintf_s(f, sizeof f, "data\\%s.bin", name);
    if (!(h = fopen(f, "rb"))) return NULL;
    n = fread(b, 1, sizeof b, h), fclose(h);
    for (o = 0; o + 0x40 < n; o += 4) if (D(b + o) == DS_MAGIC && DsI(b + o + 4) == 3 && (unsigned)DsI(b + o + 8) < n - o) {
        BYTE *r = (BYTE *)_aligned_malloc(n - o, 16);
        memcpy(r, b + o, n - o);
        return r;
    }
    return NULL;
}
static void Composite(void) { ++g_comps; }
static void PassStub(void) { ++g_passes; }
static void Begin(void)  // the device as the game has it when a picture starts
{
    int i;
    for (i = 0; i < W * H; ++i) g_z[i] = 0, g_col[i][0] = g_col[i][1] = g_col[i][2] = 0, g_soft[i] = 1;
    memset(g_st, 0, sizeof g_st);
    S.rs[7] = 1, S.rs[14] = 1, S.rs[23] = 7, S.rs[22] = 1, S.rs[168] = 7, S.rs[171] = 1, S.rs[27] = 0, S.rs[52] = 0, S.rs[58] = S.rs[59] = 0xFFFFFFFF, S.rs[53] = S.rs[54] = S.rs[55] = 1, S.rs[56] = 8, S.rs[9] = 2, S.rs[60] = 0x11223344;
    S.ps = 0, S.vp.x = S.vp.y = 0, S.vp.w = W, S.vp.h = H, S.vp.minZ = 0, S.vp.maxZ = 1;
}
static void Room(void)
{
    static const float one[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
    int k;
    D(0xED8400) = 0, memcpy(F(0xED8490), one, 64);
    D(0xED882C) = (DWORD)(ULONG_PTR)(g_room + DsI(g_room + 0x14)), D(0xED8408) = 0;
    g_base = 1;
    ((void(__cdecl *)(void))0x424820)();
    for (k = 0; k < 2; ++k) {
        const int o = DsI(g_room + 8 + 4 * k);
        ((void(__cdecl *)(int))0x422660)(!k), S.rs[14] = !k;
        if (o && DsI(g_room + o) > 0) ((void(__cdecl *)(void *))0x424830)(g_room + o + DsI(g_room + o + 4));
    }
    S.rs[14] = 1, g_base = 0;
}
static int g_third;  // v4.0.0 THIRD: the room's third list is drawn too, by the game's own tail jump at 0x422D5B, one step behind 0x4EF760
static void Third(void)
{
    const int o = DsI(g_room + 0x10);
    if (!g_third || !o || DsI(g_room + o) <= 0) return;
    D(0xED8400) = 0, D(0xED882C) = (DWORD)(ULONG_PTR)(g_room + DsI(g_room + 0x14)), D(0xED8408) = 0;
    ((void(__cdecl *)(void))0x424820)();
    S.rs[7] = 1, S.rs[14] = 1, S.rs[23] = 7, g_base = g_thirdBase ? 2 : 0;
    ((void(__cdecl *)(void *))0x422D5B)(g_room + o + DsI(g_room + o + 4));
    g_base = 0;
}
static int (*g_edge)(void);  // called between the figures and 0x4EF760
static void World(int call)  // the world in one picture. call 0: a cutscene's steps draw it: 0x4EF760 is not among them
{
    int i;
    Begin(), Room();
    if (g_figDraw) for (i = 0; i < g_figs; ++i) memcpy(F(0x12E73A0), F(g_mod[i] + 0x10), 12), ((void(__cdecl *)(void *))0x55C860)(g_mod[i]);
    if (g_edge) g_edge();
    memcpy(g_dark, g_col, sizeof g_dark), g_before = S;
    if (call) ((void(__cdecl *)(void))0x4EF760)();
    if (g_third) Third();
}
static void Ends(void) { g_fxEndPhase = *(volatile int *)0xFD5C20, ++g_fxFrame; }  // as screenfx.inc FxAfterPost
static void Picture(void) { World(1), Ends(); }
static void Jmp(DWORD at, const void *to) { const DWORD rel = (DWORD)(ULONG_PTR)to - (at + 5); *(BYTE *)(ULONG_PTR)at = 0xE9, memcpy((BYTE *)(ULONG_PTR)at + 1, &rel, 4); }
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
static double Sum(void) { double s = 0; int i; for (i = 0; i < W * H; ++i) s += g_col[i][0] + g_col[i][1] + g_col[i][2]; return s; }
static int Refs(void) { int i, s = 0; for (i = 0; i < g_objN; ++i) s += g_obj[i].ref; return s; }
static int StatesBack(void)  // every state as before 0x4EF760
{
    int i, bad = 0;
    for (i = 0; i < 256; ++i) if (S.rs[i] != g_before.rs[i]) printf("   render state %d: %lu, was %lu\n", i, S.rs[i], g_before.rs[i]), ++bad;
    for (i = 0; i < 256; ++i) if (S.ts[i / 32][i % 32] != g_before.ts[i / 32][i % 32]) printf("   stage state %d.%d: %lu, was %lu\n", i / 32, i % 32, S.ts[i / 32][i % 32], g_before.ts[i / 32][i % 32]), ++bad;
    for (i = 0; i < 96; ++i) if (memcmp(S.c[i], g_before.c[i], 16)) printf("   c%d\n", i), ++bad;
    if (S.vs != g_before.vs || S.ps != g_before.ps || memcmp(S.tex, g_before.tex, sizeof S.tex) || memcmp(S.vb, g_before.vb, sizeof S.vb) || memcmp(S.stride, g_before.stride, sizeof S.stride) || S.ib != g_before.ib || S.base != g_before.base) printf("   shader, texture or buffer\n"), ++bad;
    if (memcmp(S.psc, g_before.psc, sizeof S.psc) || memcmp(&S.vp, &g_before.vp, sizeof S.vp)) printf("   ps constants or viewport\n"), ++bad;
    return !bad;
}
static int StencilEmpty(void) { int i; for (i = 0; i < W * H; ++i) if (g_st[i]) return 0; return 1; }
static void LanRow(int k) { FxrSet(FXR_LRANGE, k == LAN_LONG ? LAN_RANGE_LONG : LAN_RANGE_SHORT, 1), FxrSet(FXR_LANT, k ? LAN_ON : LAN_OFF, 1); }  // v4.7.0 BARS: the row of before
static void Rows(int dark, int lant) { FxrSet(FXR_DARK, dark, 1), LanRow(lant); }
static void Setup(int pitch) { g_drkNow = g_drkFrom = kDsLook[pitch], g_drkTo = pitch, g_drkT = 1; }
#ifndef L6_BASE
static void Wait(void) { int i; for (i = 0; i < 400 && !(g_lpa.job && g_lpa.wait < 0 && g_lpa.job->state == 1); ++i) Picture(), Sleep(5); Picture(), Picture(); }
#include "lantern_pass_host_cases.h"
#endif

static int Child(const char *more, HANDLE out, PROCESS_INFORMATION *pi)  // this program a second time, with the game's memory set aside. out: where it writes (NULL: as we)
{
    int tries;
    for (tries = 0; tries < 20; ++tries) {
        char exe[MAX_PATH], cmd[3 * MAX_PATH];
        STARTUPINFOA si = { sizeof si };
        if (out) si.dwFlags = STARTF_USESTDHANDLES, si.hStdOutput = si.hStdError = out;
        GetModuleFileNameA(NULL, exe, sizeof exe);
        sprintf_s(cmd, sizeof cmd, "\"%s\" child%s", exe, more);
        if (!CreateProcessA(exe, cmd, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, pi)) return printf("cannot start myself\n"), 0;
        if (VirtualAllocEx(pi->hProcess, (void *)0x400000, 0x1000000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)) return ResumeThread(pi->hThread), 1;
        TerminateProcess(pi->hProcess, 9); CloseHandle(pi->hThread); CloseHandle(pi->hProcess);
    }
    return printf("the block at 0x400000 is not free\n"), 0;
}
#ifndef L6_BASE
// v4.0.0 THIRD: rooms with a third part list, each in a process of its own behind the parts: room, place, turn (places in front of such walls and floors)
static const char *const kThird[] = { "rl00g -373,0,267 -1.916", "rl00g -373,0,267 -0.955 2", "hs20 488,-1538,306 -2.433 2", "bd04 3,0,429 4.91", "bd17 596,72,-583 -2.120", "sb14 5010,-7,-755 -1.181 2" };
#define THIRDS ((int)(sizeof kThird / sizeof kThird[0]))
#define ALLPARTS (PARTS + THIRDS)
static int Parts(void)  // v3.95.1 BD04: every part in a process of its own, all at once; what they say one after the other, then the sum. One that ends early counts as failed
{
    static const char kLast[] = "lantern_pass_host_test: ";
    static char text[1 << 20];
    PROCESS_INFORMATION pi[ALLPARTS];
    int i, up[ALLPARTS] = { 0 }, n = 0, bad = 0;
    for (i = PART_START; i < ALLPARTS; ++i) {
        SECURITY_ATTRIBUTES sa = { sizeof sa, NULL, TRUE };
        char name[40], more[80];
        HANDLE f;
        sprintf_s(name, sizeof name, "out\\lph\\part%d.txt", i), i < PARTS ? sprintf_s(more, sizeof more, " part %d", i) : sprintf_s(more, sizeof more, " third %s", kThird[i - PARTS]);
        f = CreateFileA(name, GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, 0, NULL);
        if (f == INVALID_HANDLE_VALUE) { printf("cannot write %s\n", name); continue; }
        up[i] = Child(more, f, &pi[i]), CloseHandle(f);
    }
    for (i = PART_START; i < ALLPARTS; ++i) {
        char name[40], *t = text, *q, *last = NULL;
        int a = 0, b = 0;
        DWORD rc = 99;
        FILE *h;
        printf("part %d%s%s\n", i, i < PARTS ? "" : ": third list, ", i < PARTS ? "" : kThird[i - PARTS]), text[0] = 0;
        if (up[i]) {
            if (WaitForSingleObject(pi[i].hProcess, 600000)) TerminateProcess(pi[i].hProcess, 98), WaitForSingleObject(pi[i].hProcess, 5000);
            GetExitCodeProcess(pi[i].hProcess, &rc), CloseHandle(pi[i].hThread), CloseHandle(pi[i].hProcess);
            sprintf_s(name, sizeof name, "out\\lph\\part%d.txt", i);
            if ((h = fopen(name, "r")) != NULL) text[fread(text, 1, sizeof text - 1, h)] = 0, fclose(h);
        }
        while ((q = strstr(t, kLast)) != NULL) last = q, t = q + 1;
        if (last && sscanf(last + sizeof kLast - 1, "%d checks, %d failed", &a, &b) == 2) *last = 0; else a = b = 0, last = NULL;
        printf("%s", text), n += a, bad += b;
        if (!last || rc != (DWORD)(b != 0)) ++n, ++bad, printf("FAILED: part %d ended with %08lX%s\n", i, rc, last ? "" : " before its end");
        else printf("   part %d: %d checks, %d failed\n", i, a, b);
    }
    printf("%s%d checks, %d failed\n", kLast, n, bad);
    return bad != 0;
}
#endif

int main(int argc, char **argv)
{
    int i, k;
    if (argc < 2 || strcmp(argv[1], "child")) {
        char more[2 * MAX_PATH] = "";
        PROCESS_INFORMATION pi;
        DWORD rc = 1;
#ifndef L6_BASE
        if (argc < 2) return Parts();
#endif
        for (i = 1; i < argc; ++i) strcat_s(more, sizeof more, " "), strcat_s(more, sizeof more, argv[i]);
        if (!Child(more, NULL, &pi)) return 1;
        WaitForSingleObject(pi.hProcess, 600000);
        GetExitCodeProcess(pi.hProcess, &rc);
        CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
        if (rc != 0 && rc != 1) printf("lantern_pass_host_test: the child ended with %08lX\n", rc);
        return (int)rc;
    }
    setvbuf(stdout, NULL, _IONBF, 0);
    SetUnhandledExceptionFilter(Crash);
    if (!LoadExe()) return printf("the stock exe is not there\n"), 1;
    {
        static const BYTE place[] = { 0x8B, 0x48, 0x10, 0x89, 0x0F, 0x8B, 0x48, 0x14, 0x89, 0x4F, 0x04, 0x8B, 0x48, 0x18, 0x89, 0x4F, 0x08, 0xC7, 0x47, 0x0C, 0, 0, 0x80, 0x3F, 0xC3 };
        static const BYTE ret0[] = { 0x31, 0xC0, 0x31, 0xD2, 0xC3 };
        memcpy((void *)0x55C090, place, sizeof place);
        Jmp(0x4174F0, MakeBuf), Jmp(0x417410, MakeBuf), Jmp(0x58300A, Turn);
        memcpy((void *)0x422E40, ret0, 5), memcpy((void *)0x423210, ret0, 5), memcpy((void *)0x416B80, "\xC2\x08\x00", 3), memcpy((void *)0x422660, "\xC3", 1);
        Jmp(0x55F660, Composite);
        for (i = 0; i < 3; ++i) { const DWORD at = 0x4EF76F + 5 * i; Jmp(at + 5 + D(at + 1), PassStub); }
        ((void(__cdecl *)(void))0x402400)();
    }
    strcpy_s(g_iniPath, sizeof g_iniPath, "X:\\none\\SH4Refined.ini");
    if (!g_fxQf.QuadPart) QueryPerformanceFrequency(&g_fxQf);
    DevMake(), Mesh();
    D(0x6E7D94) = (DWORD)(ULONG_PTR)&g_dev;
    D(0x5D524C) = W, D(0x5D5250) = H, *F(0xF2A86C) = 2000, D(0xF2A868) = 1;
    ((void(__cdecl *)(void))0x4050D0)();  // the game makes its shaders
    for (i = 0; i < 8; ++i) {
        g_tx[i] = New(1, 4 * 16 * 16, 16, 16);
        for (k = 0; k < 256; ++k) ((DWORD *)g_tx[i]->mem)[k] = 0xFF000000u | (DWORD)(150 + 10 * i + 8 * ((k ^ k >> 4) & 1)) * 0x010101u;
    }
    *(int *)(g_skel + 0x14) = 30, g_ppResetHook = 1, g_ppOn = 1, g_lanFlick = 0, SetKey("LanternFlicker", "0");
    D(0xFD5A90) = 5, D(0xFD5A94) = 1, D(0xFD6C78) = 1, D(0x1236D4C) = 6, D(0x1236D50) = 2, D(0x1236D54) = 1, ((BYTE *)(ULONG_PTR)0x1091AD0)[0x19] = 1, D(0x699C30) = 0;
    if (!(g_room = RoomFile("bd01"))) return printf("the game's bd01.bin is not there\n"), 1;
    D(0xFD6C5C) = (DWORD)(ULONG_PTR)g_room;
    for (i = 0; i < 32; ++i) D(0x12E74B0 + 4 * i) = 0x80000000u | i;
    Stand(-2461, 20, 1631, 3.44f);
    Jmp(0x4232B0 + 20, BindIn);
    MfRowsInit(), DrkInstall(), LanInstall();
    if (argc > 2 && !strcmp(argv[2], "why")) { Rows(DS_HIGH, LAN_LONG), Picture(); printf("in %d refused %d fault %d act %d gate %d play %d level %d site %d room %d lamps %d dead %d/%d\n", g_drkIn, g_drkRefused, g_drkFault, g_drkF.act, DrkGateNow(), FxGameplay(), (int)g_drkLevel, StwSiteStock(0), g_drkRoom.have, g_drkF.n, g_drkFails, g_drkVs); return 0; }
    if (argc > 2 && !strcmp(argv[2], "calls")) {
        LampAt(0, -2300, -300, 1700, 3000);
        for (k = 0; k < 4; ++k) {
            Rows(k & 1 ? DS_PITCH : DS_HIGH, k < 2 ? LAN_LONG : LAN_SHORT), Setup(k & 1 ? DS_PITCH : DS_HIGH);
            g_lan.on = 1, g_lan.reach = LanReachOf((int)g_lanRange);
            for (i = 0; i < 70; ++i) Picture();
            g_lan.on = 1, g_lan.reach = LanReachOf((int)g_lanRange), g_lan.have = 0, g_hashOn = 1, g_hash = 2166136261u, g_dips = 0, Picture(), Picture(), g_hashOn = 0;
            printf("case %d: %d draws, calls %08X, light %.6f, lit %d\n", k, g_dips, g_hash, Sum(), g_drkCarry.on);
        }
        return g_bad != 0;
    }
#ifndef L6_BASE
    if (argc > 6 && !strcmp(argv[2], "pic")) {  // pic <file> <x,y,z> <yaw> <room>: raw floats: old way; the pass without figures, with her, with both
        FILE *h = fopen(argv[3], "wb");
        float x, y, z;
        if (!h || sscanf(argv[4], "%f,%f,%f", &x, &y, &z) != 3 || !(g_room = RoomFile(argv[6]))) return 1;
        D(0xFD6C5C) = (DWORD)(ULONG_PTR)g_room, Stand(x, y, z, (float)atof(argv[5]));
        Rows(DS_PITCH, LAN_LONG), Setup(DS_PITCH), g_lan.on = 1, g_lan.reach = kLanReach[LAN_LONG];
        SetKey("LanternLift", argc > 7 ? argv[7] : "0"), LanReadIni(0);  // v3.102.0 NITE
        for (i = 0; i < 80; ++i) Picture();
        fwrite(g_col, 1, sizeof g_col, h), SetKey("LanternPass", "1"), LanReadIni(0), Wait();
        for (k = 0; k < 3; ++k) { g_figs = k, Picture(), fwrite(g_col, 1, sizeof g_col, h); if (W < 200) g_say = !k, Truth(); }
        fclose(h), printf("pass %d, light at %.0f %.0f %.0f from her\n", g_drkCarryOut, g_drkCarry.p[0] - x, g_drkCarry.p[1] - y, g_drkCarry.p[2] - z);
        return 0;
    }
    if (argc > 5 && !strcmp(argv[2], "third")) {  // v4.0.0 THIRD: third <room> <x,y,z> <yaw>
        static float u[W * H][3], wp[W * H][3], al[W * H][3], full[W * H][3];
        float x, y, z, l[3];
        int lit = 0, litOk = 0, dark = 0, darkOk = 0, far_ = 0, farOk = 0, other = 0, seam = 0, amount = 0, t, dips;
        if (sscanf(argv[4], "%f,%f,%f", &x, &y, &z) != 3 || !(g_room = RoomFile(argv[3]))) return 1;
        D(0xFD6C5C) = (DWORD)(ULONG_PTR)g_room, Stand(x, y, z, (float)atof(argv[5]));
        Rows(DS_PITCH, LAN_LONG), Setup(DS_PITCH), g_lan.on = 1, g_lan.reach = kLanReach[LAN_LONG], SetKey("LanternLift", "0"), LanReadIni(0);
        g_figs = argc > 6 ? atoi(argv[6]) : 0;
        for (i = 0; i < 80; ++i) Picture();
        SetKey("LanternPass", "1"), LanReadIni(0), Wait();
        CK(g_lpaIn && g_lpaThirdIn && LpaThirdOurs() && g_drkCarryOut, "the pass and its third list stand (%d %d %d)", g_lpaIn, g_lpaThirdIn, g_drkCarryOut);
        Picture(), memset(g_thirdAt, 0, sizeof g_thirdAt);
        g_third = 1, LpaThirdSite(0), CK(SiteOk(&kLpaThird), "out: the game's bytes"), g_thirdBase = 1, Picture(), g_thirdBase = 0;  // as v4.0.0: the third list without the lantern
        memcpy(u, g_col, sizeof u), memcpy(wp, g_wp, sizeof wp), memcpy(al, g_al, sizeof al);
        LpaThirdSite(1), dips = g_dips, Picture(), dips = g_dips - dips, memcpy(full, g_col, sizeof full);
        CK(!g_lpaNo.call && !g_lpaBad && !g_lpaOff, "nothing refused (%d)", g_lpaBad), CK(StencilEmpty(), "the stencil is empty"), CK(!g_lpa.n && !g_lpa.figs && !g_lpa.third, "the list is given back");
        Blockers(), LanFlame(l); if (LanFree(NULL, g_drkCarry.p, l) < 1) memcpy(l, g_drkCarry.p, 12);
        for (i = 0; i < W * H; ++i) {
            const int mine = g_thirdAt[i] == 1;  // (not by the place: where such a wall meets one of the first list that is the same)
            float d[3], q, got = 0, want = 0, hit = 9, near_ = 9;
            for (k = 0; k < 3; ++k) got += full[i][k] - u[i][k];
            if (!mine) { if (got != 0 && g_thirdAt[i] == 2) ++seam; else if (got != 0) ++other, printf("   pixel %d,%d changed by %.4f at %.1f %.1f %.1f\n", i % W, i / W, got, wp[i][0], wp[i][1], wp[i][2]); continue; }
            LpSub(wp[i], l, d), q = 1 - LpDot(d, d) / (g_drkCarry.r * g_drkCarry.r);
            if (q <= .01f) { ++far_, farOk += got < .004f; continue; }
            for (k = 0; k < 3; ++k) want += al[i][k] * q * q * g_drkCarry.rgb[k];
            if (want < .03f) continue;
            for (t = 0; t < g_triN; ++t) { const float s = Way(l, d, g_tri + 9 * t); if (s > .0005f && s < .985f) hit = s; else if (s >= .985f && s < .9998f) near_ = s; }
            if (hit < 9) ++dark, darkOk += got <= .3f * want; else if (near_ == 9) ++lit, litOk += got >= .3f * want, amount += fabsf(got - want) < .05f * want + .02f;
        }
        printf("   %s: third list: %d pixels with a free way from the flame (%d lit, %d by the right amount), %d in shadow (%d dark), %d beyond the reach (%d dark); on a seam: %d; other pixels changed: %d; draws %d\n", argv[3], lit, litOk, amount, dark, darkOk, far_, farOk, seam, other, dips);
        CK(lit > 50 && litOk >= lit * 24 / 25 && darkOk >= dark * 23 / 25 && farOk == far_ && !other && seam <= 4, "the third list is lit where a ray gets through, nothing else changes");
        g_figs = 2, Picture(), CK(!g_lpaNo.call && !g_lpaBad && StencilEmpty(), "with two figures");
        Picture(), memcpy(full, g_col, sizeof full), Picture(), CK(!memcmp(full, g_col, sizeof full), "two pictures the same");
        dips = g_dips + g_ups + g_vols, Picture(), g_failDraw = g_dips + g_ups + g_vols - dips, Picture(), t = g_failDraw, g_failDraw = 0;  // the picture's last draw is the light on the third list
        CK(!t && g_lpaThirdBad == 1 && !g_lpaBad && !g_lpaOff && g_drkCarryOut && StencilEmpty() && !g_lpa.n && !g_lpa.third, "a refused draw there: counted there, the pass stands (%d %d %d)", t, g_lpaThirdBad, g_lpaBad);
        g_figs = argc > 6 ? atoi(argv[6]) : 0, Picture(), CK(g_lpaThirdBad == 1 && !g_lpaNo.call, "the next picture is whole again");
        SetKey("LanternPass", "0"), LanReadIni(0), CK(SiteOk(&kLpaThird) && SiteOk(&kLpaSite) && !g_lpaIn && !g_lpaThirdIn, "off: both places are the game's again");
        printf("lantern_pass_host_test: %d checks, %d failed\n", g_n, g_bad);
        return g_bad != 0;
    }
    g_joinOnly = argc > 2 && !strcmp(argv[2], "join");
    Cases(argc > 3 && !strcmp(argv[2], "part") ? atoi(argv[3]) : PART_ALL);
#endif
    printf("lantern_pass_host_test: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
