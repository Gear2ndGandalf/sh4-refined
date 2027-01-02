// v3.103.0 OPTBG: native test of src\optbg.inc (test\build_optbg_host_test.cmd): the game's OWN background code (the stock exe's sections at their own
// addresses: 0x524010 the Options' pages, 0x5240A0 Button Config, 0x5240E0 the title, the grid 0x552FA0, the flush 0x564210) draws on a Direct3D 8
// stand-in that keeps every state and every draw, with our flush in front of the stock one. Stand-ins in the exe: the texture lookup and binding,
// rand and the stick. The picture files are made here (every block says where it lies in the file), so a cut can be read back from the texture.
// OBG_BREAK=1..5 (build switch /DOBG_BREAK=n): broken on purpose, the test must fail.  `optbg_host_test <options_door.dds>`: the real file too.
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <intrin.h>
#include <io.h>
#include <math.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#pragma bss_seg(".zgame")
__declspec(align(4096)) static BYTE g_arena[0x1400000];
#pragma bss_seg()
#define M(a) (*(volatile DWORD *)(ULONG_PTR)(a))
static int bad, n, g_logs, g_anoms;
static char g_last[700];
static void Log(const char *f, ...) { va_list a; ++g_logs; va_start(a, f), _vsnprintf_s(g_last, sizeof g_last, _TRUNCATE, f, a), va_end(a); }
static void LogAnomaly(const char *w, const char *f, ...) { va_list a; (void)w; ++g_anoms; va_start(a, f), _vsnprintf_s(g_last, sizeof g_last, _TRUNCATE, f, a), va_end(a); }
static int LogQuota(volatile LONG *q, LONG max) { return InterlockedIncrement(q) <= max; }
static void Chk(int ok, int line, const char *what, const char *f, ...)
{
    va_list a;
    ++n;
    if (ok || ++bad >= 40) return;
    printf("FAIL line %d: %s: ", line, what);
    va_start(a, f), vprintf(f, a), va_end(a), printf("   (last log: %s)\n", g_last);
}
#define T(c, ...) Chk((c) != 0, __LINE__, #c, __VA_ARGS__)

// ---- what the mod gives optbg.inc
#define DEV (*(void **)0x6E7D94)
#define VT(o, i) ((*(void ***)(o))[i])
#define VT_RELEASE 2
#define TP_FMT_DXT1 0x31545844u
#define MW_SITE_GRID 0x553286
#define BATCH_SLOTS 2
#define BATCH_USED(b) (*(DWORD *)(0x12F6DC4 + (b) * 12))
#define BATCH_COUNT(b) (*(DWORD *)(0x12F6DC8 + (b) * 12))
#define BATCH_VERTS(b) ((const float *)(0x12F6DE0 + (b) * 280000))
typedef unsigned long long TpKey;
typedef ULONG(STDMETHODCALLTYPE *Release_t)(void *);
typedef HRESULT(STDMETHODCALLTYPE *WartCreateTex_t)(void *, UINT, UINT, UINT, DWORD, DWORD, DWORD, void **);
typedef HRESULT(STDMETHODCALLTYPE *WartLock_t)(void *, UINT, int *, const RECT *, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *WartUnlock_t)(void *, UINT);
typedef HRESULT(STDMETHODCALLTYPE *WartGetTex_t)(void *, DWORD, void **);
typedef HRESULT(STDMETHODCALLTYPE *SpSetDW_t)(void *, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpSetRS_t)(void *, DWORD, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpSetTSS_t)(void *, DWORD, DWORD, DWORD);
enum { WARTV_CREATETEX = 20, WARTV_GETTEX = 60, SPV_SETRS = 50, SPV_SETTEX = 61, SPV_SETTSS = 63, SPV_DRAWUP = 72, SPV_SETVS = 76, SPV_SETPS = 88 };
typedef struct { int a0, a1, a2, a3, a4, a5, a6; void *tex; int a8, a9; void *tex2; int a11, a12, mode; } MwFlushArgs;
typedef struct { const BYTE *hdr; BYTE *d3d; const BYTE *l0; DWORD n; unsigned w, h, fmt; } WartOrig;
typedef struct { WORD w, p0, h, p1; TpKey key; BYTE l0[64]; void *tex; } Pic;  // the header SgTexGetSize reads (width +0, height +4), and what the test knows of it
static int g_hashes, g_origFault;
static int WartOrigOf(const BYTE *hdr, const BYTE *rec, int sel, const void *bound, WartOrig *o, char *why, size_t whyN)
{
    const Pic *p = (const Pic *)hdr;
    (void)rec, (void)sel, (void)why, (void)whyN;
    if (g_origFault) RaiseException(0xC0000005, 0, 0, NULL);
    T(bound == p->tex, "the game's texture is bound when we look at it");
    o->hdr = hdr, o->l0 = p->l0, o->n = sizeof p->l0, o->w = p->w, o->h = p->h;
    return 1;
}
static unsigned WartFingerprint(const void *p, unsigned len) { unsigned h = 0; const BYTE *b = p; while (len--) h = h * 31 + *b++; return h; }
static TpKey TpKeyOf(const void *p, unsigned len) { (void)len; ++g_hashes; return ((const Pic *)((const BYTE *)p - offsetof(Pic, l0)))->key; }
enum { CU_KIND_WIDE, CU_KIND_TEX, OWNP_WIDE = 7 };
static int g_custom[2];
static int CuHasKey(int kind, TpKey key) { return key == 0xa42d8d319a17db0bULL && g_custom[kind]; }
static char g_dirT[MAX_PATH], g_file[MAX_PATH];
static int OwnFindShipFile(int id, const char *leaf, char *out, size_t len)
{
    T(id == OWNP_WIDE && !strcmp(leaf, "options_door.dds"), "the file asked for: %d %s", id, leaf);
    strcpy_s(out, len, g_file);
    return GetFileAttributesA(g_file) == INVALID_FILE_ATTRIBUTES ? -1 : 0;
}
static HANDLE g_hold;  // not NULL: the read waits for it
static HANDLE U8CreateFile(const char *path, DWORD acc, DWORD share, DWORD disp, DWORD fl) { if (g_hold) WaitForSingleObject(g_hold, 10000); return CreateFileA(path, acc, share, NULL, disp, fl, NULL); }
static DWORD g_tick = 100000;
static DWORD Tick(void) { return g_tick; }
static DWORD g_mwBlackFrame, g_wartFrame = 77;
static int g_onBB = 1, g_saves, g_restores, g_failSave, g_faultDraw;
static int FxOnBackBuffer(void *d) { (void)d; return g_onBB; }
static float FxW(void) { return (float)*(volatile int *)0x5D524C; }
static float FxH(void) { return (float)*(volatile int *)0x5D5250; }

// ---- the device
typedef struct { DWORD rs[256], tss[8][32], vs, ps; void *tex[8]; } State;
typedef struct Tex { void **vt; int refs, w, h, locked; DWORD fmt; BYTE *p; } Tex;
typedef struct { int prim, count, stride; float v[600][7]; State s; } DrawT;
static State g_s;
static DrawT g_d[8];
static int g_draws, g_texLive, g_texMade, g_failTex, g_failLock, g_capsFail;
static DWORD g_maxW = 16384, g_maxH = 16384, g_texCaps = 0;
static void *g_dv[100], *g_tv[20];
static struct { void **vt; } g_dev = { g_dv }, g_dev2 = { g_dv };
static Tex g_gameTex[3];
static HRESULT __stdcall DTrap(void *d) { (void)d; printf("FAIL: a device method the test does not know\n"); exit(2); }
static HRESULT __stdcall DCaps(void *d, DWORD *c) { (void)d; if (g_capsFail) return E_FAIL; memset(c, 0, 212), c[15] = g_texCaps, c[22] = g_maxW, c[23] = g_maxH; return 0; }
static HRESULT __stdcall DSetRs(void *d, DWORD s, DWORD v) { (void)d; if (s < 256) g_s.rs[s] = v; return 0; }
static HRESULT __stdcall DGetRs(void *d, DWORD s, DWORD *v) { (void)d; *v = s < 256 ? g_s.rs[s] : 0; return 0; }
static HRESULT __stdcall DSetTss(void *d, DWORD s, DWORD t, DWORD v) { (void)d; g_s.tss[s & 7][t & 31] = v; return 0; }
static HRESULT __stdcall DGetTss(void *d, DWORD s, DWORD t, DWORD *v) { (void)d; *v = g_s.tss[s & 7][t & 31]; return 0; }
static HRESULT __stdcall DSetTex(void *d, DWORD s, void *t) { (void)d; g_s.tex[s & 7] = t; return 0; }
static HRESULT __stdcall DGetTex(void *d, DWORD s, void **t) { (void)d; *t = g_s.tex[s & 7]; if (*t) ++((Tex *)*t)->refs; return 0; }
static HRESULT __stdcall DSetVs(void *d, DWORD v) { (void)d; g_s.vs = v; return 0; }
static HRESULT __stdcall DSetPs(void *d, DWORD v) { (void)d; g_s.ps = v; return 0; }
static HRESULT __stdcall DConst(void *d, DWORD r, const void *p, DWORD c) { (void)d, (void)r, (void)p, (void)c; return 0; }
static HRESULT __stdcall DUp(void *d, DWORD prim, UINT cnt, const void *v, UINT stride)
{
    DrawT *q = &g_d[g_draws < 7 ? g_draws : 7];
    const int nv = prim == 4 ? cnt * 3 : cnt + 2;
    (void)d;
    if (g_faultDraw) RaiseException(0xC0000005, 0, 0, NULL);
    ++g_draws, q->prim = prim, q->count = nv, q->stride = stride, q->s = g_s;
    T(stride == 28 && nv <= 600, "stride %u, %d vertices", stride, nv);
    memcpy(q->v, v, (size_t)min(nv, 600) * 28);
    return 0;
}
static ULONG __stdcall XRel(Tex *t) { T(t->refs > 0, "a texture released once too often"); if (--t->refs) return t->refs; T(!t->locked, "released while locked"), T(g_s.tex[0] != t, "released while bound"), --g_texLive, free(t->p), free(t); return 0; }
static HRESULT __stdcall XLock(Tex *t, UINT l, struct { int pitch; BYTE *bits; } *r, const RECT *q, DWORD f) { (void)l, (void)q, (void)f; if (g_failLock) return E_FAIL; t->locked = 1, r->pitch = t->w / 4 * 8 + 32, r->bits = t->p; return 0; }
static HRESULT __stdcall XUnlock(Tex *t, UINT l) { (void)l; t->locked = 0; return 0; }
static HRESULT __stdcall DMake(void *d, UINT w, UINT h, UINT lv, DWORD use, DWORD fmt, DWORD pool, Tex **o)
{
    Tex *t;
    (void)d;
    T(lv == 1 && !use && fmt == TP_FMT_DXT1 && pool == 1 && !(w % 4) && !(h % 4), "CreateTexture %ux%u levels %u usage %lu format %08lX pool %lu", w, h, lv, use, fmt, pool);
    T(w <= g_maxW && h <= g_maxH, "past the device's limit: %ux%u", w, h);
    if (g_failTex) return *o = NULL, 0x8876017C;
    t = calloc(1, sizeof *t), t->vt = g_tv, t->refs = 1, t->w = w, t->h = h, t->fmt = fmt, t->p = calloc(h / 4, w / 4 * 8 + 32), *o = t, ++g_texLive, ++g_texMade;
    return 0;
}
// screenfx.inc's helpers, as far as the picture depends on them (FxSave: every state, FxBase, FxSampler, FxRect: the same calls)
typedef struct { State s; } FxSaved;
static int FxSave(void *d, FxSaved *s, int c) { (void)d, (void)c; if (g_failSave) return 0; ++g_saves, s->s = g_s; return 1; }
static void FxRestore(void *d, FxSaved *s) { (void)d; ++g_restores, g_s = s->s; }
static void FxBase(void *d) { int i; (void)d; for (i = 0; i < 256; ++i) g_s.rs[i] = 0; g_s.rs[19] = 2, g_s.rs[20] = 1, g_s.rs[22] = 1, g_s.rs[23] = 8, g_s.rs[168] = 7, g_s.tss[0][1] = 4, g_s.tss[0][2] = 2, g_s.tss[0][3] = 0, g_s.tss[0][4] = 2, g_s.tss[0][5] = 2, g_s.tss[0][13] = g_s.tss[0][14] = 3, g_s.tss[0][16] = g_s.tss[0][17] = 2, g_s.tss[1][1] = 1; }
static void FxSampler(void *d, void *t, int wrap, int point) { (void)d; g_s.tex[0] = t, T(!wrap && !point, "clamped and linear"); }
static void FxRect(void *d, DWORD c, float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1)
{
    float q[4][7];
    int m;
    for (m = 0; m < 4; ++m) q[m][0] = ((m & 1) ? x1 : x0) - .5f, q[m][1] = ((m & 2) ? y1 : y0) - .5f, q[m][2] = 0, q[m][3] = 1, *(DWORD *)&q[m][4] = c, q[m][5] = (m & 1) ? u1 : u0, q[m][6] = (m & 2) ? v1 : v0;
    DUp(d, 5, 2, q, 28);
}
static int g_obgPage;                 // screenfx.inc
static void __cdecl ObgPage(void);
enum { HDP_MENUS = 2 };  // v4.8.0 HDPIC: hdpics.inc: the row Menu Backgrounds
static int g_menusOff;
static int HdpKindOn(int k) { return k == HDP_MENUS && !g_menusOff; }
#define GetTickCount Tick
#include "../src/optbg.inc"
#undef GetTickCount

// ---- the flush hook (sh4windowmod.c Flush, its first line) in front of the stock flush
typedef int(__cdecl *Flush_t)(int, int, int, int, int, int, int, void *, int, int, void *, int, int, int);
static Flush_t g_tramp;
static int g_off, g_ours, g_stock;
static int __cdecl Flush(int a0, int a1, int a2, int a3, int a4, int a5, int a6, void *tex, int a8, int a9, void *tex2, int a11, int a12, int mode)
{
    const DWORD site = (DWORD)(ULONG_PTR)_ReturnAddress();
    const MwFlushArgs fa = { a0, a1, a2, a3, a4, a5, a6, tex, a8, a9, tex2, a11, a12, mode };
    if (!g_off && ObgFlush(site, &fa)) { ++g_ours; return 1; }
    ++g_stock;
    return g_tramp(a0, a1, a2, a3, a4, a5, a6, tex, a8, a9, tex2, a11, a12, mode);
}
static void Jmp(DWORD at, const void *to) { const DWORD rel = (DWORD)(ULONG_PTR)to - (at + 5); *(BYTE *)(ULONG_PTR)at = 0xE9, memcpy((void *)(ULONG_PTR)(at + 1), &rel, 4); }
static Pic g_pOpt = { 512, 0, 512, 0, 0xa42d8d319a17db0bULL }, g_pTitle = { 512, 0, 512, 0, 0x038ac0584929d18dULL }, *g_opt = &g_pOpt;
static void *__cdecl GameTex(DWORD id, int i) { (void)i; T(id == 0xF000F1E8, "file %08lX", id); return g_opt; }
static void *__cdecl GameClut(DWORD id, int i) { (void)id, (void)i; return NULL; }
static void __cdecl GameBind(const Pic *p, int s) { DSetTex(DEV, s, p->tex); }
static int __cdecl GameRand(void) { static unsigned x = 5; x = x * 214013 + 2531011; return x >> 16 & 0x7FFF; }
static float __cdecl Stick(int p) { (void)p; return 0.0f; }

static void Reset(void) { g_draws = g_ours = g_stock = 0; }
static void Page(void)  // hkFxPageFrame on a page that shows the background
{
    Reset(), g_s.rs[0] = 0x55, ObgPage();
    g_obgPage = 1, ((void(__cdecl *)(void))0x524010)(), g_obgPage = 0;
    ++g_wartFrame, g_tick += 16, ObgFrameEnd();
}
static void WaitRead(void) { int i; for (i = 0; i < 500 && g_obg.state == OBG_READING; ++i) Sleep(2); T(g_obg.state != OBG_READING, "the read did not end"); }
static void Close(void) { WaitRead(), g_tick += 1100, ObgFrameEnd(); T(g_obg.state == OBG_NONE && !g_texLive && !g_obg.buf, "closed: state %ld, %d textures", g_obg.state, g_texLive); }
static void Screen(int w, int h) { M(0x5D524C) = w, M(0x5D5250) = h; }
static void Size(LONGLONG to)  // the file's length (below 0: that much less); a longer one is sparse, nothing is written
{
    HANDLE h = CreateFileA(g_file, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    LARGE_INTEGER l;
    DWORD g;
    DeviceIoControl(h, FSCTL_SET_SPARSE, NULL, 0, NULL, 0, &g, NULL), GetFileSizeEx(h, &l);
    l.QuadPart = to < 0 ? l.QuadPart + to : to;
    T(SetFilePointerEx(h, l, NULL, FILE_BEGIN) && SetEndOfFile(h), "the test's file"), CloseHandle(h);
}
static void Make(const char *name, unsigned w, unsigned h, int levels, DWORD four, long cut)  // blocks that say where they are; cut: bytes left off
{
    DWORD hd[32] = { 0x20534444, 124, 0x21007, 0 }, l, x, y;
    FILE *f;
    sprintf_s(g_file, sizeof g_file, "%s\\%s", g_dirT, name);
    f = fopen(g_file, "wb");
    hd[3] = h, hd[4] = w, hd[7] = levels, hd[19] = 32, hd[20] = 4, hd[21] = four, hd[27] = 0x1000;
    fwrite(hd, 4, 32, f);
    for (l = 0; l < (DWORD)levels; ++l) for (y = 0; y < (h >> l) / 4; ++y) for (x = 0; x < (w >> l) / 4; ++x) { const WORD b[4] = { (WORD)l, (WORD)x, (WORD)y, 0x5A5A }; fwrite(b, 8, 1, f); }
    fclose(f);
    if (cut) Size(-cut);
}
static void Ready(void) { Page(), WaitRead(), Page(), g_tick += OBG_FADE_MS, Page(); }

static void Quiet(void) { g_obgLogQ = g_obgReadyQ = 0, g_obg.said[0] = 0, g_obg.saidW = 0; }
static void Shape(int w, int h, unsigned fw, unsigned fh)  // the picture for one screen
{
    const DrawT *d = &g_d[0];
    const Tex *t;
    double sx, sy, cx, cy, u0, u1, v0, v1;
    int x, y, wrong = 0;
    Quiet(), Screen(w, h), Ready();
    T(g_obg.state == OBG_READY && g_draws == 1 && g_ours == 2 && !g_stock, "%dx%d: state %ld, %d draws, %d ours, %d stock", w, h, g_obg.state, g_draws, g_ours, g_stock);
    if (g_obg.state != OBG_READY) { Close(); return; }
    t = (const Tex *)d->s.tex[0];
    T(d->prim == 5 && d->count == 4 && d->s.vs == 0x144 && !d->s.ps && !d->s.rs[27] && t == g_obg.tex, "%dx%d: one opaque quad with the picture", w, h);
    T(d->v[0][0] == -.5f && d->v[0][1] == -.5f && d->v[3][0] == w - .5f && d->v[3][1] == h - .5f, "%dx%d: %.1f %.1f .. %.1f %.1f", w, h, d->v[0][0], d->v[0][1], d->v[3][0], d->v[3][1]);
    T(*(DWORD *)&d->v[0][4] == 0xFFFFFFFF, "colour %08lX", *(DWORD *)&d->v[0][4]);
    u0 = g_obg.c.x + (double)d->v[0][5] * t->w, u1 = g_obg.c.x + (double)d->v[3][5] * t->w, v0 = (double)d->v[0][6] * t->h, v1 = (double)d->v[3][6] * t->h;
    sx = (u1 - u0) / w, sy = (v1 - v0) / h, cx = (u0 + u1) / 2, cy = (v0 + v1) / 2;
    T(fabs(sx / sy - 1) < 2e-3, "%dx%d: stretched: %.4f texels a pixel across, %.4f down", w, h, sx, sy);
    T(fabs(cx - (fw >> g_obg.c.level) / 2.0) < .02 && fabs(cy - (fh >> g_obg.c.level) / 2.0) < .02, "%dx%d: not the middle: %.2f %.2f", w, h, cx, cy);
    T(u0 > -.01 && v0 > -.01 && u1 < (fw >> g_obg.c.level) + .01 && v1 < (fh >> g_obg.c.level) + .01, "%dx%d: outside the picture", w, h);
    T(u0 < .01 || v0 < .01, "%dx%d: the picture is not used up to an edge", w, h);
    T((sx < 2.001 && (sx > .999 || !g_obg.c.level)), "%dx%d: size %d: %.3f texels a pixel", w, h, g_obg.c.level, sx);
    T(d->v[0][5] * t->w >= .99f || !g_obg.c.x, "%dx%d: no texel left of the edge", w, h);
    T((1 - d->v[3][5]) * t->w >= .99f || g_obg.c.x + g_obg.c.w == fw >> g_obg.c.level, "%dx%d: no texel right of the edge", w, h);
    for (y = 0; y < t->h / 4; ++y) for (x = 0; x < t->w / 4; ++x) { const WORD *b = (const WORD *)(t->p + y * (t->w / 4 * 8 + 32) + x * 8); wrong += b[0] != g_obg.c.level || b[1] != g_obg.c.x / 4 + x || b[2] != y; }
    T(!wrong, "%dx%d: %d blocks from another place of the file", w, h, wrong);
    Close();
}
static void Falls(const char *what, const char *why)  // the game's own picture, one line, no crash; and again after the next opening
{
    const int l = g_logs;
    int i;
    Page(), WaitRead();
    for (i = 0; i < 3; ++i) Page();
    T(g_stock == 2 && !g_ours && g_draws == 2 && g_d[0].s.tex[0] == g_opt->tex && g_d[0].s.vs != 0x144, "%s: %d stock, %d ours, %d draws", what, g_stock, g_ours, g_draws);
    T(g_logs == l + 1 && strstr(g_last, why), "%s: %d lines, wanted \"%s\"", what, g_logs - l, why);
    Close(), Page(), WaitRead(), Page();
    T(g_stock == 2 && g_logs == l + 1, "%s: the second opening: %d stock, %d lines", what, g_stock, g_logs - l);
    Close(), Quiet();
}

int main(int argc, char **argv)
{
    static BYTE tr[16];
    static const int kShape[][2] = { { 3840, 2160 }, { 1920, 1080 }, { 2560, 1440 }, { 1280, 720 }, { 1366, 768 }, { 1920, 1200 }, { 640, 480 }, { 1024, 768 }, { 1600, 1200 }, { 1280, 1024 }, { 2560, 1080 }, { 3440, 1440 },
        { 5120, 1440 }, { 7680, 2160 }, { 5760, 1080 }, { 7680, 1440 }, { 1080, 1920 }, { 1440, 2560 }, { 2160, 3840 }, { 720, 1280 }, { 800, 1280 }, { 1000, 1000 }, { 3839, 2159 }, { 1111, 333 } };
    BYTE *exe;
    FILE *f = fopen("sh4.exe", "rb");
    unsigned i, a, len;
    DrawT was[2];
    State st;
    if ((ULONG_PTR)g_arena > 0x400000 || (ULONG_PTR)g_arena + sizeof g_arena < 0x13E0000 || !f) { printf("FAIL: the block for the game lies at %p, or no exe\n", (void *)g_arena); return 1; }
    fseek(f, 0, SEEK_END), len = ftell(f), fseek(f, 0, SEEK_SET), exe = malloc(len), len = (unsigned)fread(exe, 1, len, f), fclose(f), g_arena[0] = 1;
    {
        const unsigned pe = *(unsigned *)(exe + 0x3C), ns = *(unsigned short *)(exe + pe + 6), oh = *(unsigned short *)(exe + pe + 20);
        for (i = 0; i < ns; ++i) { const unsigned *q = (const unsigned *)(exe + pe + 24 + oh + 40 * i + 8); memcpy((void *)(ULONG_PTR)(0x400000 + q[1]), exe + q[3], q[2] < q[0] || !q[0] ? q[2] : q[0]); }
    }
    T(*(BYTE *)0x526A53 == 0xE8 && 0x526A58 + M(0x526A54) == 0x524010, "the Options' page calls 524010 at 526A53");
    T(*(BYTE *)0x5240A0 == 0xE9 && 0x5240A5 + M(0x5240A1) == 0x524010, "Button Config's way is a jump to it");
    for (i = 0; i < 100; ++i) g_dv[i] = (void *)DTrap;
    for (i = 0; i < 20; ++i) g_tv[i] = (void *)DTrap;
    g_dv[7] = DCaps, g_dv[20] = DMake, g_dv[50] = DSetRs, g_dv[51] = DGetRs, g_dv[60] = DGetTex, g_dv[61] = DSetTex, g_dv[62] = DGetTss, g_dv[63] = DSetTss, g_dv[72] = DUp, g_dv[76] = DSetVs, g_dv[79] = DConst, g_dv[88] = DSetPs;
    g_tv[2] = XRel, g_tv[16] = XLock, g_tv[17] = XUnlock;
    DEV = &g_dev;
    for (i = 0; i < 3; ++i) g_gameTex[i].vt = g_tv, g_gameTex[i].refs = 1000000;
    g_pOpt.tex = &g_gameTex[0], g_pTitle.tex = &g_gameTex[1], g_pTitle.l0[3] = 9;
    Jmp(0x5645B0, GameTex), Jmp(0x5645D0, GameClut), Jmp(0x42ABA0, GameBind), Jmp(0x5771A6, GameRand), Jmp(0x4F86B0, Stick), Jmp(0x4F8700, Stick);
    memcpy(tr, (void *)0x564210, 5), T(tr[0] == 0xA1, "the flush"), g_tramp = (Flush_t)(void *)tr;
    { const DWORD rel = 0x564215 - ((DWORD)(ULONG_PTR)tr + 10); DWORD old; tr[5] = 0xE9, memcpy(tr + 6, &rel, 4), VirtualProtect(tr, 16, PAGE_EXECUTE_READWRITE, &old); }
    Jmp(0x564210, Flush);
    GetModuleFileNameA(NULL, g_dirT, MAX_PATH), *strrchr(g_dirT, '\\') = 0, strcat_s(g_dirT, MAX_PATH, "\\optbg_files"), CreateDirectoryA(g_dirT, NULL);
    M(0x5D5248) = 60, Screen(3840, 2160);
    ((void(__cdecl *)(void))0x5240B0)();

    // 1. the stock drawing (what stays for everyone else)
    g_off = 1;
    for (i = 0; i < 9; ++i) Page();
    memcpy(was, g_d, sizeof was);
    T(g_draws == 2 && was[0].prim == 4 && was[0].count == 384 && was[1].count == 384, "stock: %d draws of %d and %d vertices", g_draws, was[0].count, was[1].count);
    T(*(DWORD *)&was[0].v[0][4] >> 24 == 0xFF && *(DWORD *)&was[1].v[0][4] >> 24 < 0xFF, "stock layers: %08lX, %08lX", *(DWORD *)&was[0].v[0][4], *(DWORD *)&was[1].v[0][4]);
    g_off = 0;

    // 2. every shape of the screen
    Make("a.dds", 7680, 2160, 3, 0x31545844, 0);
    for (i = 0; i < sizeof kShape / sizeof kShape[0]; ++i) Shape(kShape[i][0], kShape[i][1], 7680, 2160);
    Make("b.dds", 512, 144, 1, 0x31545844, 0);  // a small one with one size
    Screen(1280, 720), Ready(), T(g_obg.state == OBG_READY && g_draws == 1 && g_ours == 2, "a small picture is enlarged"), Close();
    Make("a.dds", 7680, 2160, 3, 0x31545844, 0);
    Quiet(), Screen(3840, 2160), Ready();
    T(g_obg.c.x == 1916 && g_obg.c.w == 3848 && g_obg.c.h == 2160 && fabs(g_d[0].v[0][5] * 3848 - 4) < 1e-3 && g_d[0].v[0][6] == 0 && g_d[0].v[3][6] == 1, "16:9 at 4K: one texel a pixel (%u + %u)", g_obg.c.x, g_obg.c.w);
    T(strstr(g_last, "4.0 MB"), "the line says the memory");

    // 3. held, still, given back; the state of the device put back
    st = g_s, i = g_texMade, a = g_hashes;
    { const DrawT d0 = g_d[0]; int k; for (k = 0; k < 200; ++k) Page(); T(!memcmp(&d0.v, &g_d[0].v, 4 * 28), "it does not move"); }
    T(g_texMade == (int)i && g_hashes == (int)a && g_mwBlackFrame == g_wartFrame - 1, "made once, hashed once, the 4:3 clip armed for the frame");
    Page();
    T(g_saves == g_restores && !memcmp(&st, &g_s, sizeof st), "the device's state is put back");
    for (i = 0; i < 100; ++i) Reset(), ObgPage(), g_tick += 16, ObgFrameEnd();  // a preview page: open, not drawn
    T(g_obg.state == OBG_READY && !g_draws, "a preview's page keeps it");
    ObgBeforeReset();
    T(g_obg.state == OBG_NONE && !g_texLive, "given back before a reset");
    Screen(1920, 1080), Page(), T(g_draws == 1 && !g_d[0].s.tex[0] && *(DWORD *)&g_d[0].v[0][4] == 0xFF000000, "black while it is read again"), WaitRead(), Page();
    T(g_obg.state == OBG_READY && g_obg.c.h == 1080 && g_obg.sw == 1920, "the new size after a reset");
    Screen(2560, 1080), Page(), WaitRead(), g_tick += 300, Page(), T(g_obg.state == OBG_READY && g_obg.sw == 2560 && g_texLive == 1, "a size changed without a reset");
    DEV = &g_dev2, Page(), WaitRead(), Page(), T(g_obg.state == OBG_READY && g_obg.dev == &g_dev2 && g_texLive == 1, "another device"), DEV = &g_dev;
    Close();

    // 4. never held up: black until it is there, then out of the black
    g_hold = CreateEventA(NULL, TRUE, FALSE, NULL), Screen(3840, 2160);
    for (i = 0; i < 5; ++i) {
        Page();
        T(g_ours == 2 && g_draws == 1 && *(DWORD *)&g_d[0].v[0][4] == 0xFF000000 && !g_d[0].s.tex[0] && !g_d[0].s.rs[27], "black while it is read");
    }
    g_tick += 5000, ObgFrameEnd(), T(g_obg.state == OBG_READING, "closed during the read: the read goes on");
    ObgBeforeReset(), T(g_obg.state == OBG_READING, "a reset during the read");
    SetEvent(g_hold), WaitRead(), ObgFrameEnd(), T(g_obg.state == OBG_NONE && !g_obg.buf && !g_texLive, "and is dropped after it");
    CloseHandle(g_hold), g_hold = NULL;
    Page(), WaitRead();
    for (i = 0, a = 0; i < 30; ++i) { DWORD c; Page(), c = *(DWORD *)&g_d[0].v[0][4]; T(c >> 24 == 0xFF && (c & 255) >= a && (c & 255) == (c >> 8 & 255) && (c & 255) == (c >> 16 & 255), "coming up: %08lX after %02X", c, a), a = c & 255; if (!i) T(!a, "from black"); }
    T(a == 255, "all the way: %02X", a);

    // 5. the cross-fade's alpha, as the game's own two layers have it
    for (i = 0; i <= 128; i += 8) {
        DWORD c[2], g[2];
        double os, gs;
        int k;
        ((void(__cdecl *)(int))0x5240C0)(i);
        ((void(__cdecl *)(void *))0x552F80)((void *)0x1092170), g_off = 1, Page(), Page(), Page(), g_off = 0;  // (the transition from its start, for both the same step)
        for (k = 0; k < 2; ++k) g[k] = *(DWORD *)&g_d[k].v[0][4];
        gs = 1 - (1 - (g[0] >> 24) / 255.0) * (1 - (g[1] >> 24) / 255.0);
        T(g_draws == 2 && g_d[0].s.rs[27] == 1 && g_d[0].s.rs[19] == 5 && g_d[0].s.rs[20] == 6, "the game blends its layers: %lu %lu %lu", g_d[0].s.rs[27], g_d[0].s.rs[19], g_d[0].s.rs[20]);
        ((void(__cdecl *)(void *))0x552F80)((void *)0x1092170), Page(), Page(), Page();
        T(g_ours == 2 && !g_stock && g_draws == (i == 128 ? 1 : 2), "alpha %u: %d ours, %d draws", i, g_ours, g_draws);
        for (k = 0; k < 2; ++k) c[k] = k < g_draws ? *(DWORD *)&g_d[k].v[0][4] : 0;
        os = 1 - (1 - (c[0] >> 24) / 255.0) * (1 - (c[1] >> 24) / 255.0);
        T(fabs(os - gs) < .004 && (i == 128 || (g_d[0].s.rs[27] == 1 && g_d[0].s.rs[19] == 5 && g_d[0].s.rs[20] == 6 && g_d[0].s.tss[0][5] == 0)), "alpha %u: the game covers %.3f, we %.3f", i, gs, os);
    }
    ((void(__cdecl *)(int))0x5240C0)(128), Close();

    // 6. Button Config: the same picture by another call, no page hook: ours too; the title untouched, vertex for vertex
    {
        void(__cdecl *const bc)(void) = (void(__cdecl *)(void))0x5240A0;
        Reset(), g_s.rs[0] = 0x55, bc(), ++g_wartFrame, g_tick += 16, ObgFrameEnd();
        T(g_ours == 2 && !g_stock && g_draws == 1 && g_obg.state != OBG_NONE, "Button Config, first frame: %d ours, %d stock, %d draws", g_ours, g_stock, g_draws);
        WaitRead();
        for (i = 0; i < 40; ++i) Reset(), g_s.rs[0] = 0x55, bc(), ++g_wartFrame, g_tick += 16, ObgFrameEnd(), T(g_ours == 2 && !g_stock && g_draws == 1, "Button Config, frame %d: %d ours, %d stock", i, g_ours, g_stock);
        T(g_obg.state == OBG_READY && g_d[0].count == 4 && g_d[0].s.vs == 0x144 && g_d[0].s.tex[0] == g_obg.tex && !g_d[0].s.rs[27], "Button Config: one opaque quad with the picture");
        // the frame in which one page follows the other: each draws its own background over what the other left
        Reset(), g_s.rs[0] = 0x55, ObgPage(), g_obgPage = 1, ((void(__cdecl *)(void))0x524010)(), g_obgPage = 0, bc(), T(g_ours == 4 && !g_stock && g_draws == 2, "an Options page, then Button Config: %d, %d", g_ours, g_draws);
        ObgFrameEnd(), Reset(), bc(), ObgPage(), g_obgPage = 1, ((void(__cdecl *)(void))0x524010)(), g_obgPage = 0, T(g_ours == 4 && !g_stock && g_draws == 2, "Button Config, then an Options page: %d, %d", g_ours, g_draws);
        g_tick += 16, ObgFrameEnd(), T(!g_obg.opaque, "a new frame starts with no layer drawn"), Close();
    }
    {
        const int l = g_logs;
        Reset(), ObgPage(), ((void(__cdecl *)(void *, void *))0x5240E0)(&g_pTitle, NULL);
        T(!g_ours && g_stock == 2 && g_draws == 2 && g_d[0].count == 384 && g_d[0].s.vs != 0x144 && g_logs == l && g_obg.state == OBG_NONE, "the title: %d ours, %d stock, state %ld", g_ours, g_stock, g_obg.state);
    }
    g_opt = &g_pTitle, Page(), T(!g_ours && g_stock == 2 && g_obg.state == OBG_NONE, "another picture on an Options page"), g_opt = &g_pOpt;
    for (i = 0; i < 2; ++i) g_custom[i] = 1, Page(), T(!g_ours && g_stock == 2 && g_obg.state == OBG_NONE, "a picture of the user's own (%u) goes first", i), g_custom[i] = 0;
    g_onBB = 0, Page(), T(!g_ours && g_stock == 2, "not on the back buffer"), g_onBB = 1;
    { const MwFlushArgs fa = { 0, 0, 0, 0, 0, 0, 1, &g_pOpt }; g_obgPage = 1, T(!ObgFlush(0x570584, &fa) && !ObgFlush(0x51B416, &fa), "another flush during a page"), g_obgPage = 0; }

    // v4.8.0 HDPIC: Menu Backgrounds on Original: the game's own picture at once, ours given back at the frame's end; HD again
    Ready(), T(g_obg.state == OBG_READY && g_ours == 2, "HD first");
    g_menusOff = 1, Page(), T(!g_ours && g_stock == 2 && g_draws == 2 && g_obg.state == OBG_NONE && !g_texLive, "Original: %d ours, %d stock, state %ld, %d textures", g_ours, g_stock, g_obg.state, g_texLive);
    g_menusOff = 0, Ready(), T(g_obg.state == OBG_READY && g_ours == 2, "HD again"), Close();
    Quiet();
    // 7. files that are missing or broken
    sprintf_s(g_file, sizeof g_file, "%s\\nothing.dds", g_dirT), DeleteFileA(g_file), Falls("missing", "the file is missing");
    Make("c.dds", 7680, 2160, 1, 0x35545844, 0), Falls("DXT5", "it is not DXT1");
    Make("c.dds", 7680, 2160, 1, 0x31545844, 100), Falls("short", "it ends too early");
    Make("c.dds", 7682, 2160, 1, 0x31545844, 0), Falls("odd size", "out of range");
    Make("c.dds", 32, 32, 1, 0x31545844, 0), Falls("tiny", "out of range");
    f = fopen(g_file, "wb"), fclose(f), Falls("empty", "not a DDS");
    f = fopen(g_file, "wb"), fwrite("DDS |", 1, 5, f), fclose(f), Falls("5 bytes", "not a DDS");
    f = fopen(g_file, "wb"); for (i = 0; i < 4000; ++i) fputc(rand(), f); fclose(f), Falls("noise", "not a DDS");
    Make("c.dds", 512, 144, 1, 0x31545844, 0), Size(0x4000001), Falls("65 MB", "larger than 64 MB");
    Size(5000000000LL), Falls("5 GB", "larger than 64 MB"), DeleteFileA(g_file);
    Make("c.dds", 512, 144, 1, 0x31545844, 0);
    { DWORD v = 0xFFFFFFFF; f = fopen(g_file, "r+b"), fseek(f, 16, SEEK_SET), fwrite(&v, 4, 1, f), fclose(f); } Falls("a width of 4 billion", "out of range");
    strcpy_s(g_file, sizeof g_file, g_dirT), Falls("a folder of that name", "cannot be opened");
    Make("c.dds", 7680, 2160, 3, 0x31545844, 0);
    { HANDLE h = CreateFileA(g_file, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL); Falls("held by another program", "cannot be opened"), CloseHandle(h); }
    Make("c.dds", 7680, 2160, 3, 0x31545844, 518400), Screen(640, 480), Ready(), T(g_obg.state == OBG_READY && g_obg.f.levels == 2 && g_obg.c.level == 1, "the last size is missing: the one before"), Close();

    // 8. devices that cannot
    Make("a.dds", 7680, 2160, 3, 0x31545844, 0), Screen(3840, 2160);
    g_maxW = g_maxH = 2048, Ready(), T(g_obg.state == OBG_READY && g_obg.c.level == 1 && g_obg.c.w == 1928, "2048: the half size (%d, %u)", g_obg.c.level, g_obg.c.w), Close();
    g_maxW = g_maxH = 512, Falls("a limit of 512", "too small"), g_maxW = g_maxH = 16384;
    g_texCaps = 2, Falls("powers of two only", "powers of two"), g_texCaps = 0x102, Ready(), T(g_obg.state == OBG_READY, "conditional is enough"), Close(), g_texCaps = 0;
    g_capsFail = 1, Falls("no caps", "how large"), g_capsFail = 0;
    g_failTex = 1, Falls("no texture", "made no 3848x2160"), g_failTex = 0;
    g_failLock = 1, Falls("no lock", "made no"), g_failLock = 0;
    Ready(), T(g_obg.state == OBG_READY, "and well again"), T(g_saves == g_restores, "saved %d, restored %d", g_saves, g_restores);
    g_failSave = 1, Page(), T(!g_ours && g_stock == 2, "a state that cannot be read"), g_failSave = 0, Page(), T(g_ours == 2, "the next frame");
    g_faultDraw = 1, Reset(), ObgPage(), g_obgPage = 1; { const MwFlushArgs fa = { 0, 0, 0, 0, 0, 0, 1, &g_pOpt }; BATCH_USED(0) = 1, BATCH_COUNT(0) = 6, g_s.tex[0] = g_pOpt.tex, st = g_s; T(!ObgFlush(MW_SITE_GRID, &fa) && g_obg.dead && g_anoms == 1 && !memcmp(&st, &g_s, sizeof st), "a fault: off, the state put back"); } g_faultDraw = 0, g_obgPage = 0;
    Page(), T(!g_ours && g_stock == 2 && g_anoms == 1, "the game's picture for the rest of the start"), Close(), g_obg.dead = 0;

    // 9. the real file
    if (argc > 1) {
        strcpy_s(g_file, sizeof g_file, argv[1]);
        for (i = 0; i < 4; ++i) { static const int k[4][2] = { { 3840, 2160 }, { 7680, 2160 }, { 1920, 1080 }, { 1024, 768 } }; Screen(k[i][0], k[i][1]), Ready(), T(g_obg.state == OBG_READY && g_obg.f.w == 7680 && g_obg.f.h == 2160 && g_obg.f.levels == 3, "the real file at %dx%d", k[i][0], k[i][1]), printf("  %s\n", g_last), Close(); }
    }
    for (i = 0; i < 3; ++i) { static const char *const k[3] = { "a.dds", "b.dds", "c.dds" }; sprintf_s(g_file, sizeof g_file, "%s\\%s", g_dirT, k[i]), DeleteFileA(g_file); }
    RemoveDirectoryA(g_dirT);
    printf("%s: %d checks, %d failed\n", bad ? "FAIL" : "ok", n, bad);
    return bad != 0;
}
