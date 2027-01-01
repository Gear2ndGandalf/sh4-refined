// hudstyle_dev_test.c: v3.86 U2: the native test of src\hudstyle.inc (atlas, font sheet, bake worker, shaders, HstDraw) over a fake
// Direct3D 8 device that keeps every state, texture and reference. Real parts: hudstyle.inc, the bake threads, the shipped FxSave /
// FxBase / FxRestore (hudstyle_extract.py), font_sim.h and a real .sh4font. usage: hudstyle_dev_test.exe <sheet.sh4font>
#include <windows.h>
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

// ---------------------------------------------------------------- what the mod gives hudstyle.inc
#define VT(o, i) ((*(void ***)(o))[i])
enum { VT_RELEASE = 2 };
typedef ULONG(STDMETHODCALLTYPE *Release_t)(void *);
typedef struct { DWORD x, y, w, h; float minZ, maxZ; } Viewport8;
typedef HRESULT(STDMETHODCALLTYPE *Viewport_t)(void *, Viewport8 *);
typedef struct { float x, y, z, rhw; DWORD c; float u, v; } SpVtx;
static int g_tScreenW = 1920, g_tScreenH = 1080;
static char g_logText[1 << 16];
static int g_logN, g_logVN;
static void Log(const char *f, ...)
{
    const size_t at = strlen(g_logText);
    va_list a;
    va_start(a, f);
    if (at + 600 < sizeof g_logText) _vsnprintf_s(g_logText + at, 512, _TRUNCATE, f, a), strcat_s(g_logText, sizeof g_logText, "\n");
    va_end(a);
    ++g_logN;
}
static void LogV(const char *f, ...) { (void)f; ++g_logVN; }
static int g_iniFallback;
static char g_iniPath[MAX_PATH] = "C:\\none\\none.ini";
static volatile LONG g_fxFrame;
static void *g_devPtr;
#define DEV ((void **)g_devPtr)
#include "font_sim.h"
static int g_fnState;
static char g_fnSrc[MAX_PATH];
static const BYTE *g_tFont;  // the game's font 0 pointer
#define FN_VA_FONT (&g_tFont)
static char g_tSheet[MAX_PATH];
static int CuFontPath(int k, const char *stem, char *path, size_t n, int *layer)
{
    *layer = -1;
    if (k || strcmp(stem, "EBGaramond")) return 0;
    strcpy_s(path, n, g_tSheet);
    return 1;
}
static HANDLE U8CreateFile(const char *p, DWORD a, DWORD s, DWORD d, DWORD f) { return CreateFileA(p, a, s, NULL, d, f, NULL); }
static const float kPvFsK[4] = { 0.35f, 0.65f, 1.0f, 1.35f };
static int PvFsNow(void) { return 3; }
static int HbThemeLookNow(void) { return 2; }
static DWORD g_now = 1000;
static int g_vaMb = 1500;
#define HSDV_TICK() g_now
#define HSDV_VA_MB() g_vaMb
#include "hudstyle_fxstate.h"

#include "hudstyle_sim.h"
static volatile LONG g_gate = 4096, g_rows, g_rowsMain;  // the worker waits before row g_gate
static DWORD g_mainTid;
static int g_rowFault;
static void TRow(int style, int y, unsigned *o)
{
    while (y >= g_gate) Sleep(1);
    if (g_rowFault && y == 300) RaiseException(0xE0000001, 0, 0, NULL);
    InterlockedIncrement(&g_rows);
    if (GetCurrentThreadId() == g_mainTid) InterlockedIncrement(&g_rowsMain);
    HstAtlasRow(style, y, o);
}
// v4.2.0 CYR: font.inc's two readers of a live font's own metrics (no Cyrillic mode here)
static unsigned int FnStockCrc(int f, const unsigned char *font) { (void)f; return FnMetricsCrc(font); }
static void FnStockMetrics(int f, const unsigned char *font, unsigned char *w, unsigned char *k) { (void)f; memcpy(w, font + 0x10, FN_NGLYPH); memcpy(k, font + 0xF0, FN_NGLYPH); }
#define HstAtlasRow TRow
#include "../src/hudstyle.inc"
#undef HstAtlasRow

static int g_fail, g_ok;
#define CHECK(c, ...) do { if (c) ++g_ok; else { ++g_fail; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// ---------------------------------------------------------------- the fake device
typedef struct Tex { void **vt; int refs, w, h, levels, fmt, pool, lockedLv, locks, dead, dev; BYTE *px[12]; } Tex;
typedef struct { DWORD rs[256], tss[8][32], vs, ps; Tex *tex[8]; Tex *vb; UINT stride; Viewport8 vp; float psc[8][4]; } State;
typedef struct { int n, mode, stencil, src, dst, blend, z, fog, fvf, shade, op, arg1, aop, mip, tris; DWORD ps; Tex *tex; float u0; } Draw;
typedef struct Dev {
    void **vt;
    State s;
    int id, lost, failCreate, failLock, failPs, failDraw, failGetRs, failGetPsc, faultDraw;
    int creates, psMade, calls, draws;
} Dev;
static Draw g_dr[256];
static Tex g_texs[4096];
static int g_texN, g_alive, g_badUse, g_frameTexN, g_frameMax, g_lockLeft;
static Tex *g_frameTex[8];
static void *g_devVt[128], *g_texVt[32];

static ULONG STDMETHODCALLTYPE TxAddRef(Tex *t) { return ++t->refs; }
static ULONG STDMETHODCALLTYPE TxRelease(Tex *t)
{
    int i;
    if (t->dead) { ++g_badUse; return 0; }
    if (--t->refs == 0) {
        t->dead = 1;
        --g_alive;
        for (i = 0; i < 12; ++i) free(t->px[i]), t->px[i] = NULL;
    }
    return t->refs;
}
static Dev *g_cur;
static HRESULT STDMETHODCALLTYPE TxLock(Tex *t, UINT l, void *out, const RECT *r, DWORD fl)
{
    struct { int pitch; BYTE *bits; } *lr = out;
    const int bpp = t->fmt == 26 ? 2 : 4;
    int i;
    (void)fl;
    if (t->dead || (int)l >= t->levels || t->lockedLv >= 0 || t->dev != g_cur->id) { ++g_badUse; return E_FAIL; }
    if (g_cur->failLock) return E_FAIL;
    if (r && (r->left < 0 || r->top < 0 || r->right > t->w >> l || r->bottom > t->h >> l || r->left >= r->right || r->top >= r->bottom)) { ++g_badUse; return E_FAIL; }
    for (i = 0; i < g_frameTexN && g_frameTex[i] != t; ++i) { }
    if (i == g_frameTexN && i < 8) g_frameTex[g_frameTexN++] = t;
    if (g_frameTexN > g_frameMax) g_frameMax = g_frameTexN;
    t->lockedLv = (int)l, ++t->locks, ++g_lockLeft;
    lr->pitch = (t->w >> l) * bpp + 32;  // (a pitch larger than the row)
    lr->bits = t->px[l] + (r ? r->top * lr->pitch + r->left * bpp : 0);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE TxUnlock(Tex *t, UINT l)
{
    if (t->lockedLv != (int)l) { ++g_badUse; return E_FAIL; }
    t->lockedLv = -1, --g_lockLeft;
    return S_OK;
}
static Tex *NewTex(int w, int h, int levels, int fmt, int pool, int dev)
{
    Tex *t = &g_texs[g_texN++];
    int l;
    memset(t, 0, sizeof *t);
    t->vt = g_texVt, t->refs = 1, t->w = w, t->h = h, t->levels = levels, t->fmt = fmt, t->pool = pool, t->lockedLv = -1, t->dev = dev;
    for (l = 0; l < levels; ++l) t->px[l] = calloc(1, (size_t)((w >> l) * (fmt == 26 ? 2 : 4) + 32) * (h >> l));
    ++g_alive;
    return t;
}
static HRESULT STDMETHODCALLTYPE DvTcl(Dev *d) { ++d->calls; return d->lost ? (HRESULT)0x88760868 : S_OK; }
static HRESULT STDMETHODCALLTYPE DvCreateTex(Dev *d, UINT w, UINT h, UINT lv, DWORD use, DWORD fmt, DWORD pool, void **out)
{
    ++d->calls, ++d->creates;
    *out = NULL;
    if (d->failCreate || d->lost) return E_OUTOFMEMORY;
    (void)use;
    *out = NewTex((int)w, (int)h, (int)lv, (int)fmt, (int)pool, d->id);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE DvSetVp(Dev *d, Viewport8 *v) { ++d->calls; d->s.vp = *v; return S_OK; }
static HRESULT STDMETHODCALLTYPE DvGetVp(Dev *d, Viewport8 *v) { *v = d->s.vp; return S_OK; }
static HRESULT STDMETHODCALLTYPE DvSetRs(Dev *d, DWORD i, DWORD v) { ++d->calls; if (i > 255) ++g_badUse; else d->s.rs[i] = v; return S_OK; }
static HRESULT STDMETHODCALLTYPE DvGetRs(Dev *d, DWORD i, DWORD *v) { if (d->failGetRs) return E_FAIL; *v = d->s.rs[i]; return S_OK; }
static HRESULT STDMETHODCALLTYPE DvGetTex(Dev *d, DWORD i, void **t) { *t = d->s.tex[i]; if (*t) ++d->s.tex[i]->refs; return S_OK; }
static HRESULT STDMETHODCALLTYPE DvSetTex(Dev *d, DWORD i, Tex *t)
{
    ++d->calls;
    if (t && (t->dead || t->dev != d->id)) ++g_badUse;
    if (t) ++t->refs;
    if (d->s.tex[i]) TxRelease(d->s.tex[i]);
    d->s.tex[i] = t;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE DvGetTss(Dev *d, DWORD s, DWORD i, DWORD *v) { *v = d->s.tss[s][i]; return S_OK; }
static HRESULT STDMETHODCALLTYPE DvSetTss(Dev *d, DWORD s, DWORD i, DWORD v) { ++d->calls; if (s > 7 || i > 31) ++g_badUse; else d->s.tss[s][i] = v; return S_OK; }
static HRESULT STDMETHODCALLTYPE DvSetStream(Dev *d, UINT i, Tex *vb, UINT st)
{
    ++d->calls;
    if (i) ++g_badUse;
    if (vb) ++vb->refs;
    if (d->s.vb) TxRelease(d->s.vb);
    d->s.vb = vb, d->s.stride = st;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE DvGetStream(Dev *d, UINT i, void **vb, UINT *st) { (void)i; *vb = d->s.vb; if (*vb) ++d->s.vb->refs; *st = d->s.stride; return S_OK; }
static HRESULT STDMETHODCALLTYPE DvDrawUp(Dev *d, DWORD type, UINT n, const void *v, UINT stride)
{
    Draw *r = &g_dr[d->draws & 255];
    ++d->calls;
    if (d->faultDraw) RaiseException(0xE0000002, 0, 0, NULL);
    if (type != 4 || stride != 28 || !n || d->lost) ++g_badUse;
    if (d->failDraw) return E_FAIL;
    r->n = (int)n, r->stencil = (int)d->s.rs[52], r->src = (int)d->s.rs[19], r->dst = (int)d->s.rs[20], r->blend = (int)d->s.rs[27];
    r->z = (int)(d->s.rs[7] | d->s.rs[14] | d->s.rs[15]), r->fog = (int)d->s.rs[28], r->fvf = (int)d->s.vs, r->shade = (int)d->s.rs[9];
    r->op = (int)d->s.tss[0][1], r->arg1 = (int)d->s.tss[0][2], r->aop = (int)d->s.tss[0][4], r->mip = (int)d->s.tss[0][18];
    r->ps = d->s.ps, r->tex = d->s.tex[0], r->u0 = ((const float *)v)[5];
    ++d->draws;
    DvSetStream(d, 0, NULL, 0);  // as Direct3D 8
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE DvSetVs(Dev *d, DWORD v) { ++d->calls; d->s.vs = v; return S_OK; }
static HRESULT STDMETHODCALLTYPE DvGetVs(Dev *d, DWORD *v) { *v = d->s.vs; return S_OK; }
static HRESULT STDMETHODCALLTYPE DvSetPs(Dev *d, DWORD v) { ++d->calls; d->s.ps = v; return S_OK; }
static HRESULT STDMETHODCALLTYPE DvGetPs(Dev *d, DWORD *v) { *v = d->s.ps; return S_OK; }
static HRESULT STDMETHODCALLTYPE DvCreatePs(Dev *d, const DWORD *code, DWORD *h)
{
    ++d->calls;
    *h = 0;
    if (d->failPs || code[0] != 0xFFFF0101u) return E_FAIL;
    *h = 0x500 + (DWORD)++d->psMade;
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE DvSetPsc(Dev *d, DWORD i, const void *p, DWORD n) { ++d->calls; memcpy(d->s.psc[i], p, 16 * n); return S_OK; }
static HRESULT STDMETHODCALLTYPE DvGetPsc(Dev *d, DWORD i, void *p, DWORD n) { if (d->failGetPsc) return E_FAIL; memcpy(p, d->s.psc[i], 16 * n); return S_OK; }
__declspec(dllimport) UINT WINAPI timeBeginPeriod(UINT);
static HRESULT STDMETHODCALLTYPE DvSetIx(Dev *d, void *b, UINT n) { (void)d, (void)b, (void)n; return S_OK; }
static HRESULT STDMETHODCALLTYPE DvGetIx(Dev *d, void **b, UINT *n) { (void)d; *b = NULL, *n = 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE DvNone(void) { printf("an unexpected device call\n"); ExitProcess(3); }

static Dev g_devs[64];
static int g_devN;
static Dev *NewDev(void)
{
    Dev *d = &g_devs[g_devN++];
    int i, j;
    for (i = 0; i < 128; ++i) if (!g_devVt[i]) g_devVt[i] = (void *)DvNone;
    for (i = 0; i < 32; ++i) if (!g_texVt[i]) g_texVt[i] = (void *)DvNone;
    g_devVt[3] = (void *)DvTcl, g_devVt[20] = (void *)DvCreateTex, g_devVt[40] = (void *)DvSetVp, g_devVt[41] = (void *)DvGetVp;
    g_devVt[50] = (void *)DvSetRs, g_devVt[51] = (void *)DvGetRs, g_devVt[60] = (void *)DvGetTex, g_devVt[61] = (void *)DvSetTex;
    g_devVt[62] = (void *)DvGetTss, g_devVt[63] = (void *)DvSetTss, g_devVt[72] = (void *)DvDrawUp, g_devVt[76] = (void *)DvSetVs;
    g_devVt[85] = (void *)DvSetIx, g_devVt[86] = (void *)DvGetIx;  // v3.93.1 PASS: FxRestore names the indices again
    g_devVt[77] = (void *)DvGetVs, g_devVt[83] = (void *)DvSetStream, g_devVt[84] = (void *)DvGetStream, g_devVt[87] = (void *)DvCreatePs;
    g_devVt[88] = (void *)DvSetPs, g_devVt[89] = (void *)DvGetPs, g_devVt[91] = (void *)DvSetPsc, g_devVt[92] = (void *)DvGetPsc;
    g_texVt[1] = (void *)TxAddRef, g_texVt[2] = (void *)TxRelease, g_texVt[16] = (void *)TxLock, g_texVt[17] = (void *)TxUnlock;
    memset(d, 0, sizeof *d);
    d->vt = g_devVt, d->id = g_devN;
    // every state gets a value of its own, so a state we set and forget shows
    for (i = 0; i < 256; ++i) d->s.rs[i] = 0x10000u + (DWORD)i;
    for (i = 0; i < 8; ++i) for (j = 0; j < 32; ++j) d->s.tss[i][j] = 0x20000u + (DWORD)(i * 100 + j);
    for (i = 0; i < 8; ++i) for (j = 0; j < 4; ++j) d->s.psc[i][j] = (float)(i * 4 + j) + 0.5f;
    for (i = 0; i < 4; ++i) d->s.tex[i] = NewTex(4, 4, 1, 21, 1, d->id);
    d->s.vb = NewTex(4, 4, 1, 21, 1, d->id), d->s.stride = 40;
    d->s.vs = 0x1234, d->s.ps = 0x77;
    d->s.vp.w = 1920, d->s.vp.h = 1080, d->s.vp.maxZ = 1.0f;
    return d;
}

// ---------------------------------------------------------------- helpers
typedef struct { State s; int refs[6]; } Snap;
static void Take(const Dev *d, Snap *o)
{
    int i;
    memset(o, 0, sizeof *o);
    o->s = d->s;
    for (i = 0; i < 4; ++i) o->refs[i] = d->s.tex[i] ? d->s.tex[i]->refs : 0;
    o->refs[4] = d->s.vb ? d->s.vb->refs : 0;
}
static int Same(const Dev *d, const Snap *a) { Snap b; Take(d, &b); return !memcmp(a, &b, sizeof b); }
static void WhatDiffers(const Dev *d, const Snap *a)
{
    int i, j;
    for (i = 0; i < 256; ++i) if (d->s.rs[i] != a->s.rs[i]) printf("   render state %d: %lX, was %lX\n", i, d->s.rs[i], a->s.rs[i]);
    for (i = 0; i < 8; ++i) for (j = 0; j < 32; ++j) if (d->s.tss[i][j] != a->s.tss[i][j]) printf("   stage %d state %d\n", i, j);
    if (d->s.ps != a->s.ps || d->s.vs != a->s.vs) printf("   a shader\n");
    if (memcmp(d->s.psc, a->s.psc, sizeof d->s.psc)) printf("   a shader constant\n");
}
static void EndFrame(void) { InterlockedIncrement(&g_fxFrame); g_frameTexN = 0; g_now += 16; }
static int Frame(Dev *d, int hud, int menu, int style)  // both callers, in the order of a frame; the last HstReady
{
    int r;
    HstWant(HSU_HUD, hud, style);
    HstReady(d);
    HstWant(HSU_MENU, menu, style);
    r = HstReady(d);
    EndFrame();
    Sleep(1);
    return r;
}
static int Until(Dev *d, int style, int bits, int max)  // frames until the bits are there; -1 = not in max
{
    int i;
    for (i = 0; i < max; ++i) if ((Frame(d, 1, 1, style) & bits) == bits) return i + 1;
    return -1;
}
static void UntilY(Dev *d, int hud, int style, int y)  // frames until the atlas bake for this style has uploaded y rows (the gate holds it there)
{
    int i;
    for (i = 0; i < 6000 && !(g_hstJob.kind == HSD_ATLAS && g_hstJob.style == style && g_hstJob.y >= y); ++i) Frame(d, hud, 1, style);
}
static void WaitDone(void) { int i; for (i = 0; g_hstJob.kind && !g_hstJob.done && i < 5000; ++i) Sleep(1); }
static Dev *Fresh(void)  // the module as at the start, a new device
{
    g_gate = 4096;
    HsdCancel();
    WaitDone();
    if (g_hstJob.kind) HsdJobEnd();
    memset(&g_hstJob, 0, sizeof g_hstJob);
    g_hstEnable = 1, g_hstOff = 0;
    memset(g_hstWant, 0, sizeof g_hstWant);
    g_hstLast = g_hstLowAt = 0;
    g_hstDev = g_hstTex[0] = g_hstTex[1] = g_hstNext = NULL;
    g_hstTexStyle = 0, g_hstTexKey[0] = 0;
    memset(g_hstFail, 0, sizeof g_hstFail);
    memset(&g_hstFont, 0, sizeof g_hstFont);
    g_hstFontSeen = NULL, g_hstUpFrame = -1;
    memset(g_hstPs, 0, sizeof g_hstPs), memset(g_hstPsBad, 0, sizeof g_hstPsBad);
    g_hstPsLogged = g_hstLowLogged = g_hstFontLogged = g_hstDrawLogged = 0;
    g_vaMb = 1500, g_rowFault = 0, g_fnState = 0, g_now += 60000;
    g_logText[0] = 0, g_logN = 0, g_frameTexN = 0, g_frameMax = 0;
    g_cur = NewDev();
    g_devPtr = g_cur;
    return g_cur;
}
static HstVtx g_v[HST_VTX_HUD], g_v2[HST_VTX_HUD];
static void Shapes(HstBatch *b, HstVtx *mem, Tex *icon)  // a plain shape, a sprite, an icon in colour and in grey, a letter
{
    const HstCol c = 0xFF804020u;
    int i;
    HstBegin(b, mem, HST_VTX_HUD, 1920, 1080);
    HstRect(b, 10, 10, 50, 50, c, c);
    HstGlow(b, 100, 100, 20, 20, c);
    HstUserQuad(b, icon, 0, 200, 200, 248, 248, 0, 0, 1, 1, c);
    HstUserQuad(b, icon, 1, 300, 200, 348, 248, 0, 0, 1, 1, c);
    b->seg[b->nseg].tex = HST_FONT, b->seg[b->nseg].user = NULL, b->seg[b->nseg].grey = 0, b->seg[b->nseg].first = b->n, ++b->nseg;
    for (i = 0; i < 3; ++i, ++b->n) memset(&b->v[b->n], 0, sizeof *b->v), b->v[b->n].u = 0.1f * (float)i, b->v[b->n].rhw = 1.0f;
}
static int RowsBad(const Tex *a, int style, int step)  // rows of level 0 that are not the atlas's
{
    static unsigned row[1024];
    int y, bad = 0;
    for (y = 0; y < 1024; y += step) HstAtlasRow(style, y, row), bad += memcmp(a->px[0] + y * (4096 + 32), row, 4096) != 0;
    return bad;
}
static unsigned TNib(const FnFont *f, int x, int y)  // the sheet's coverage 0..15
{
    const size_t j = (size_t)y * FN_SHEET_W + (size_t)x;
    return (j & 1) ? (unsigned)(f->pix[j >> 1] >> 4) : (unsigned)(f->pix[j >> 1] & 15);
}
static int Tris(const HstBatch *b, int seg, int plain)  // the triangles of a segment (plain: those on one texel)
{
    const int end = seg + 1 < b->nseg ? b->seg[seg + 1].first : b->n;
    int i, n = 0;
    for (i = b->seg[seg].first; i + 2 < end; i += 3)
        n += !plain || (b->v[i].u == b->v[i + 1].u && b->v[i].u == b->v[i + 2].u && b->v[i].v == b->v[i + 1].v && b->v[i].v == b->v[i + 2].v);
    return n;
}
static int Count(const char *hay, const char *needle) { int n = 0; while ((hay = strstr(hay, needle)) != NULL) ++n, ++hay; return n; }

int main(int argc, char **argv)
{
    static BYTE font[0x1D0];
    static HstBatch b, b2;
    static FxSaved sv;
    HstLook look;
    Snap s0, s1;
    Dev *d, *d2;
    Tex *icon;
    BYTE *sheet;
    DWORD got = 0, handles0 = 0, handles1 = 0;
    FnSheet fs;
    HANDLE f;
    int i, x, y, n, base;
    g_mainTid = GetCurrentThreadId();
    setvbuf(stdout, NULL, _IONBF, 0);
    timeBeginPeriod(1);  // (a frame below sleeps 1 ms)

    // the sheet with the checksum of our own font table (the real one is in the game's data)
    for (i = 0; i < 0xE0; ++i) font[0x10 + i] = (BYTE)(8 + i % 13), font[0xF0 + i] = (BYTE)(i % 3);
    sheet = VirtualAlloc(NULL, FN_FILE_BYTES, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    f = CreateFileA(argc > 1 ? argv[1] : "..\\fonts\\EBGaramond.sh4font", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE || !ReadFile(f, sheet, FN_FILE_BYTES, &got, NULL) || got != FN_FILE_BYTES) { printf("no sheet\n"); return 2; }
    CloseHandle(f);
    CHECK(FnSheetParse(sheet, FN_FILE_BYTES, &fs) == NULL, "the shipped sheet parses");
    for (i = 0; i < 2; ++i) {
        BYTE *h = sheet + FN_HDR + i * (FN_FONTHDR + FN_SHEET_BYTES);
        if (FnRd32(h) == 0) *(DWORD *)(h + 12) = FnMetricsCrc(font);
    }
    strcpy_s(g_tSheet, sizeof g_tSheet, "out\\hudstyle_test.sh4font");
    f = CreateFileA(g_tSheet, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    WriteFile(f, sheet, FN_FILE_BYTES, &got, NULL);
    CloseHandle(f);
    FnSheetParse(sheet, FN_FILE_BYTES, &fs);
    g_tFont = font;

    for (i = HSS_GLASS; i < HSS_N; ++i) {  // how long a bake takes here (one thread)
        static unsigned row[1024];
        LARGE_INTEGER q0, q1, qf;
        QueryPerformanceFrequency(&qf), QueryPerformanceCounter(&q0);
        for (y = 0; y < 1024; ++y) HstAtlasRow(i, y, row);
        QueryPerformanceCounter(&q1);
        printf("%s%s %.0f ms", i == HSS_GLASS ? "the rows of an atlas: " : ", ", kHsdStyleName[i], 1000.0 * (double)(q1.QuadPart - q0.QuadPart) / (double)qf.QuadPart);
    }
    printf("\n");

    // 1. nothing wanted: no thread, no device call
    d = Fresh();
    HstInstall();
    CHECK(g_hstEnable == 1 && !g_logN, "on without a key, nothing said");
    base = d->calls;
    for (i = 0; i < 5; ++i) CHECK(Frame(d, 0, 0, HSS_GLASS) == 0, "not ready");
    CHECK(!g_hstEvt && !g_hstJob.kind && d->calls == base && !g_rows, "nothing runs while nobody wants it");
    CHECK(HstFontNow() && !HstFontNow()->ready, "a font pointer always");
    CHECK(HstDraw(NULL, &b, NULL) == 0 && HstReady(NULL) == 0, "no device");

    // 2. both textures come, one texture a frame, right texels, the strips freed
    base = g_alive;
    n = Until(d, HSS_STOCK, HSD_ATLAS, 6000);
    CHECK(n > 0, "the atlas came");
    CHECK(HstShownStyle() == HSS_GLASS, "Stock is taken as Glass");
    i = Until(d, HSS_STOCK, HSD_ATLAS | HSD_FONT, 6000);
    CHECK(i > 0, "the font came");
    printf("frames to the atlas %d, to the font %d more\n", n, i);
    CHECK(g_frameMax == 1, "at most one texture a frame (%d)", g_frameMax);
    CHECK(!g_rowsMain && g_rows == 1024, "every row baked once, on the worker (%ld)", g_rows);
    CHECK(!g_hstJob.kind && !g_hstJob.mem && !g_hstNext && !g_lockLeft && !g_badUse, "nothing left over");
    CHECK(g_alive == base + 2 && d->creates == 2 && !g_logN, "two textures, no log line");
    {
        const Tex *a = g_hstTex[0], *t = g_hstTex[1];
        int bad = 0, bad1 = 0, l;
        CHECK(a->w == 1024 && a->levels == 6 && a->fmt == 21 && a->pool == 1, "the atlas's format");
        CHECK(t->w == 1024 && t->levels == 3 && t->fmt == 26 && t->pool == 1, "the font's format");
        bad = RowsBad(a, HSS_GLASS, 1);
        CHECK(!bad, "level 0 is the atlas (%d rows differ)", bad);
        for (l = 1; l < 6; ++l)
            for (y = 0; y < 1024 >> l; ++y)
                for (x = 0; x < 1024 >> l; ++x) {
                    const DWORD *p0 = (const DWORD *)(a->px[l - 1] + 2 * y * ((1024 >> (l - 1)) * 4 + 32)) + 2 * x;
                    const DWORD *p1 = (const DWORD *)((const BYTE *)p0 + (1024 >> (l - 1)) * 4 + 32);
                    const DWORD q = ((const DWORD *)(a->px[l] + y * ((1024 >> l) * 4 + 32)))[x];
                    int s;
                    for (s = 0; s < 32; s += 8) bad1 += (q >> s & 255) != ((p0[0] >> s & 255) + (p0[1] >> s & 255) + (p1[0] >> s & 255) + (p1[1] >> s & 255) + 2) / 4;
                }
        CHECK(!bad1, "every smaller level is the 2 x 2 mean (%d differ)", bad1);
        bad = 0;
        for (y = 0; y < FN_SHEET_ROWS * HST_FT_CH; ++y)
            for (x = 0; x < FN_SHEET_COLS * HST_FT_CW; ++x) {
                const FnFont *F = &fs.font[0];
                const int s = (int)(TNib(F, 2 * x, 2 * y) + TNib(F, 2 * x + 1, 2 * y) + TNib(F, 2 * x, 2 * y + 1) + TNib(F, 2 * x + 1, 2 * y + 1));
                const int q = ((const WORD *)(t->px[0] + y * (2048 + 32)))[x];
                bad += q % 0x1111 != 0 || abs(4 * (q & 15) - s) > 2;
            }
        CHECK(!bad, "the letters at half size (%d differ)", bad);
        for (bad1 = 0, l = 1; l < 3; ++l)
            for (y = 0; y < 1024 >> l; ++y)
                for (x = 0; x < 1024 >> l; ++x) {
                    const WORD *p0 = (const WORD *)(t->px[l - 1] + 2 * y * ((1024 >> (l - 1)) * 2 + 32)) + 2 * x;
                    const WORD *p1 = (const WORD *)((const BYTE *)p0 + (1024 >> (l - 1)) * 2 + 32);
                    bad1 += ((const WORD *)(t->px[l] + y * ((1024 >> l) * 2 + 32)))[x] != ((p0[0] & 15) + (p0[1] & 15) + (p1[0] & 15) + (p1[1] & 15) + 2) / 4 * 0x1111;
                }
        CHECK(!bad1, "the letters' smaller levels (%d differ)", bad1);
        CHECK(((const WORD *)(t->px[0] + (HST_FT_WY + 32) * 2080))[HST_FT_WX + 32] == 0xFFFF && ((const WORD *)(t->px[2] + (HST_FT_WY + 32) / 4 * (512 + 32)))[(HST_FT_WX + 32) / 4] == 0xFFFF,
              "the font's white texel, in the smallest level too");
        CHECK(g_hstFont.ready && g_hstFont.lineH == 32.0f && g_hstFont.width[5] == font[0x15] && g_hstFont.kern[7] == font[0xF7], "the font's metrics");
        CHECK(g_hstFont.base > 16 && g_hstFont.base < 30 && g_hstFont.cap > 10 && g_hstFont.cap < g_hstFont.base, "baseline %.2f, capitals %.2f", g_hstFont.base, g_hstFont.cap);
        printf("font: line %.0f, baseline %.2f, capitals %.2f layout units\n", g_hstFont.lineH, g_hstFont.base, g_hstFont.cap);
    }

    // 3. a draw: the right states in every segment, every state back
    icon = NewTex(8, 8, 1, 21, 1, d->id);
    for (i = 0; i < 2; ++i) {
        const Draw *r = &g_dr[0];
        int k;
        memset(&look, 0, sizeof look);
        look.style = HSS_GLASS, look.cells = 1, look.grey = i;
        Shapes(&b, g_v, icon);
        Take(d, &s0);
        d->draws = 0, n = Tris(&b, 0, 0);
        CHECK(b.nseg == 4, "four segments (%d)", b.nseg);
        CHECK(HstDraw(d, &b, &look) == 1, "drawn");
        CHECK(Same(d, &s0), "every state as before (grey %d)", i); WhatDiffers(d, &s0);
        CHECK(!b.n && !b.nseg, "the batch is empty");
        CHECK(d->draws == 4, "four draws (%d)", d->draws);
        for (k = 0; k < d->draws; ++k)
            CHECK(!r[k].stencil && !r[k].z && !r[k].fog && r[k].blend == 1 && r[k].src == 2 && r[k].dst == 6 && r[k].fvf == 0x144 && r[k].shade == 2 && r[k].op == 4 &&
                  r[k].aop == 4 && r[k].mip == 2, "states of draw %d", k);
        CHECK(r[0].tex == g_hstTex[0] && r[0].n == n && (r[0].ps != 0) == i, "the atlas, grey under a vision");
        CHECK(r[1].tex == icon && r[1].ps && r[2].tex == icon && r[2].ps && r[1].ps != r[2].ps, "the icon, its two shaders");
        CHECK(r[3].tex == g_hstTex[1] && !r[3].ps, "the letter");
    }
    CHECK(d->psMade == 3 && !g_logN, "three shaders, made once");
    HstBegin(&b, g_v, HST_VTX_HUD, 1920, 1080);
    base = d->calls;
    CHECK(HstDraw(d, &b, &look) == 1 && d->calls == base + 1, "an empty batch is no failure and touches nothing");

    // 4. a smaller viewport and a stencil test of the game: put back too; a failed query changes nothing
    d->s.vp.x = 100, d->s.vp.w = 640, d->s.rs[52] = 1;
    Take(d, &s0);
    Shapes(&b, g_v, icon);
    CHECK(HstDraw(d, &b, &look) == 1 && Same(d, &s0), "with a viewport of the game's");
    for (i = 0; i < 2; ++i) {
        if (i) d->failGetPsc = 1; else d->failGetRs = 1;
        Shapes(&b, g_v, icon);
        d->draws = 0;
        CHECK(HstDraw(d, &b, &look) == 0 && Same(d, &s0) && !d->draws && !b.n, "a state that cannot be read: nothing drawn or changed (%d)", i);
        d->failGetPsc = d->failGetRs = 0;
    }
    CHECK(g_logN == 2, "said once each (FxSave's line and ours: %d)", g_logN);

    // 5. nested, and two callers in one frame
    Take(d, &s0);
    CHECK(FxSave(d, &sv, 0), "the caller's own save");
    FxBase(d);
    DvSetPs(d, 0x99), DvSetTex(d, 0, icon), DvSetRs(d, 9, 1), DvSetRs(d, 27, 1);
    Take(d, &s1);
    Shapes(&b, g_v, icon);
    CHECK(HstDraw(d, &b, &look) == 1 && Same(d, &s1), "HstDraw inside a caller's save: the caller's states as they were"); WhatDiffers(d, &s1);
    Shapes(&b, g_v, icon), Shapes(&b2, g_v2, icon);
    d->draws = 0;
    CHECK(HstDrawIn(d, &b, &look) == 1 && HstDrawIn(d, &b2, &look) == 1 && d->draws == 8, "HstDrawIn twice");
    CHECK(d->s.rs[9] == 2 && d->s.rs[27] == 0 && !d->s.ps && !d->s.tex[0] && d->s.rs[52] == 0, "HstDrawIn leaves FxBase's states");
    FxRestore(d, &sv);
    CHECK(Same(d, &s0), "after the caller's restore"); WhatDiffers(d, &s0);
    Shapes(&b, g_v, icon), Shapes(&b2, g_v2, icon);
    CHECK(HstDraw(d, &b, &look) == 1 && HstDraw(d, &b2, &look) == 1 && Same(d, &s0), "two callers in one frame");

    // 6. another style while a bake runs: the old one stays, the middle one never shows
    {
        HstPick p;
        int sawGrunge = 0, old = 0;
        const Tex *was = g_hstTex[0];
        memset(&p, 0, sizeof p);
        base = g_alive;
        g_gate = 512;
        UntilY(d, 1, HSS_GRUNGE, 512);
        CHECK(g_hstJob.kind == HSD_ATLAS && g_hstJob.style == HSS_GRUNGE && g_hstJob.y == 512, "half of Grunge is up (%d)", g_hstJob.y);
        CHECK(HstReady(d) == (HSD_OLD | HSD_FONT) && g_hstTex[0] == was, "the old atlas is still there");
        p.style = HSS_GRUNGE;
        CHECK(HstCells(d, &p) == 1 && p.style == HSS_GLASS, "HstCells: draw the old style meanwhile");
        Frame(d, 1, 1, HSS_ABSTRACT);
        CHECK(g_hstJob.cancel == 1, "the bake is cancelled");
        g_gate = 4096;
        for (i = 0; i < 6000 && !(HstReady(d) & HSD_ATLAS); ++i) {
            sawGrunge |= HstShownStyle() == HSS_GRUNGE, old += HstShownStyle() == HSS_GLASS;
            Frame(d, 1, 1, HSS_ABSTRACT);
        }
        CHECK(HstShownStyle() == HSS_ABSTRACT && !sawGrunge && old > 3, "Abstract came, Grunge never showed");
        y = RowsBad(g_hstTex[0], HSS_ABSTRACT, 1);
        CHECK(!y, "all of it Abstract (%d rows not)", y);
        CHECK(g_alive == base && was->dead && !g_badUse, "the old texture is released");
        g_gate = 512;  // there and back: the shown one stays, the half-made one goes
        UntilY(d, 1, HSS_FLAT, 512);
        CHECK(g_hstNext != NULL, "Flat has begun");
        Frame(d, 1, 1, HSS_ABSTRACT);
        g_gate = 4096;
        WaitDone();
        for (i = 0; i < 5; ++i) x = Frame(d, 1, 1, HSS_ABSTRACT);
        CHECK((x & HSD_ATLAS) && !g_hstNext && !g_hstJob.kind && g_alive == base, "back to the style on screen: nothing baked");
        CHECK(g_frameMax == 1, "still one texture a frame");
        look.style = HSS_GLASS;  // cells laid out for another style are not drawn from this atlas, plain shapes are
        Shapes(&b, g_v, icon), d->draws = 0, n = Tris(&b, 0, 1);
        CHECK(n >= 2 && n == Tris(&b, 0, 0) - 2, "a rectangle and one sprite in the first segment");
        HstDraw(d, &b, &look);
        CHECK(g_dr[0].n == n && !g_dr[0].tex && g_dr[0].op == 3 && g_dr[0].aop == 3 && !g_dr[0].ps, "cells of another style: the plain shapes only");
        look.style = HSS_ABSTRACT;
    }

    // 7. a lost device: nothing drawn, nothing made, all kept
    d->lost = 1;
    Take(d, &s0);
    Shapes(&b, g_v, icon), d->draws = 0, base = d->creates;
    CHECK(HstDraw(d, &b, &look) == 0 && !b.n && !d->draws && Same(d, &s0), "lost: nothing drawn");
    for (i = 0; i < 40; ++i) x = Frame(d, 1, 1, HSS_FLAT);
    CHECK(x == (HSD_OLD | HSD_FONT) && d->creates == base && !g_hstJob.y, "lost: the textures are kept, none is made");
    d->lost = 0;
    CHECK(Until(d, HSS_FLAT, HSD_ATLAS | HSD_FONT, 6000) > 0 && !g_badUse, "after the reset it goes on");

    // 8. a new device, in the middle of a bake and at rest: the old handles are dropped, not released
    g_gate = 512;
    UntilY(d, 1, HSS_GLASS, 512);
    {
        Tex *o0 = g_hstTex[0], *o1 = g_hstTex[1], *o2 = g_hstNext;
        d2 = NewDev();
        g_cur = d2, g_devPtr = d2;
        x = HstReady(d2);
        CHECK(!x && !g_hstTex[0] && !g_hstTex[1] && !g_hstNext && !g_hstFont.ready, "nothing on the new device yet");
        g_gate = 4096;
        i = Until(d2, HSS_GLASS, HSD_ATLAS | HSD_FONT, 6000);
        CHECK(i > 0 && o0->refs == 1 && o1->refs == 1 && o2->refs == 1 && !g_badUse, "made again, the old device's not touched");
        y = RowsBad(g_hstTex[0], HSS_GLASS, 1);
        CHECK(!y, "whole again from the first row (%d rows not)", y);
        icon = NewTex(8, 8, 1, 21, 1, d2->id);
        look.style = HSS_GLASS, look.grey = 1;
        Shapes(&b, g_v, icon), d2->draws = 0;
        Take(d2, &s0);
        CHECK(HstDraw(d2, &b, &look) == 1 && d2->psMade == 3 && Same(d2, &s0), "its own shaders");
    }

    // 8b. many calls in one frame: the second texture waits for the next frame; a free after the device went releases nothing
    d = Fresh();
    g_gate = 1024 - 64;
    UntilY(d, 1, HSS_GLASS, 960);
    CHECK(g_hstJob.kind == HSD_ATLAS && g_hstJob.y == 960, "one strip is left (%d)", g_hstJob.y);
    g_gate = 4096;
    WaitDone();
    for (i = 0; i < 100; ++i) HstWant(HSU_HUD, 1, HSS_GLASS), HstReady(d), Sleep(1);
    CHECK(g_frameMax == 1 && HstShownStyle() == HSS_GLASS && g_hstJob.kind == HSD_FONT && !g_hstJob.y, "a hundred calls in one frame: the atlas is done, the font waits");
    CHECK(Until(d, HSS_GLASS, HSD_ATLAS | HSD_FONT, 6000) > 0, "and then the rest");
    {
        Tex *o0 = g_hstTex[0], *o1 = g_hstTex[1];
        d2 = NewDev(), g_devPtr = d2;  // (the game made a new one; nobody has drawn with it yet)
        g_now += 11000;
        HstWant(HSU_HUD, 0, 0);
        CHECK(!g_hstTex[0] && !g_hstTex[1] && o0->refs == 1 && o1->refs == 1, "freed after a device change: only forgotten");
        g_cur = d2;
        CHECK(Until(d2, HSS_GLASS, HSD_ATLAS | HSD_FONT, 6000) > 0, "made again");
    }

    // 9. nobody wants it for 10 s: the textures go; half-made ones too; wanted again: made again
    base = g_alive;
    for (i = 0; i < 600; ++i) { HstWant(HSU_HUD, 0, 0), HstWant(HSU_MENU, 0, 0), EndFrame(); }  // 9.6 s
    CHECK(g_hstTex[0] && g_hstTex[1], "kept for ten seconds");
    for (i = 0; i < 60; ++i) { HstWant(HSU_HUD, 0, 0), EndFrame(); }
    CHECK(!g_hstTex[0] && !g_hstTex[1] && g_alive == base - 2 && !g_hstFont.ready && !g_badUse, "then released");
    CHECK(HstReady(d2) == 0, "not ready");
    g_gate = 512;
    UntilY(d2, 0, HSS_GLASS, 512);
    CHECK(g_hstNext && g_hstJob.mem, "a bake on the way");
    sheet = g_hstJob.mem;
    for (i = 0; i < 700; ++i) { HstWant(HSU_MENU, 0, 0), EndFrame(); }
    CHECK(!g_hstNext && g_hstJob.cancel, "cancelled when nobody wants it any more");
    g_gate = 4096;
    WaitDone();
    HstWant(HSU_MENU, 0, 0);
    {
        MEMORY_BASIC_INFORMATION mb;
        VirtualQuery(sheet, &mb, sizeof mb);
        CHECK(!g_hstJob.kind && !g_hstJob.mem && mb.State == MEM_FREE && g_alive == base - 2, "its memory is freed");
    }
    CHECK(Until(d2, HSS_GLASS, HSD_ATLAS | HSD_FONT, 6000) > 0, "wanted again");
    g_now += 20000;  // a long load: no frame at all; the first call afterwards must not free them
    CHECK((Frame(d2, 1, 0, HSS_GLASS) & HSD_ATLAS) && g_hstTex[1], "a long pause without frames frees nothing");

    // 10. a texture that cannot be made: plain shapes, one line, three tries
    d = Fresh();
    d->failCreate = 1;
    icon = NewTex(8, 8, 1, 21, 1, d->id);
    for (i = 0; i < 4000; ++i) { Frame(d, 1, 1, HSS_FLAT); if (i > 200) g_now += 100; if (g_hstFail[0].n == 3 && g_hstFail[1].n == 3) break; }
    CHECK(d->creates == 6 && Count(g_logText, "could not be made") == 2, "each tried three times, one line each (%d creates, %d lines)", d->creates, Count(g_logText, "could not be made"));
    for (i = 0; i < 200; ++i) { Frame(d, 1, 1, HSS_FLAT); g_now += 1000; }
    CHECK(d->creates == 6 && !g_hstJob.kind && !g_hstJob.mem, "then no more");
    memset(&look, 0, sizeof look);
    look.style = HSS_FLAT;
    Shapes(&b, g_v, icon), d->draws = 0, n = Tris(&b, 0, 1);
    Take(d, &s0);
    CHECK(HstDraw(d, &b, &look) == 1 && Same(d, &s0) && d->draws == 3, "plain shapes drawn (%d)", d->draws);
    CHECK(!g_dr[0].tex && g_dr[0].n == n && g_dr[0].op == 3 && g_dr[0].aop == 3 && g_dr[1].tex == icon, "without the sprite and the letter");
    d = Fresh();
    d->failLock = 1;
    for (i = 0; i < 100; ++i) Frame(d, 1, 1, HSS_FLAT);
    CHECK(!HstReady(d) && !g_hstNext && !g_lockLeft && Count(g_logText, "LockRect failed") == 2, "a lock that fails");
    d->failLock = 0;
    for (i = 0; i < 60; ++i) g_now += 200, Frame(d, 1, 1, HSS_FLAT);
    CHECK(Until(d, HSS_FLAT, HSD_ATLAS | HSD_FONT, 6000) > 0, "and works at the next try");

    // 11. shaders that cannot be made: the fixed stage, one line
    d->failPs = 1;
    icon = NewTex(8, 8, 1, 21, 1, d->id);
    look.style = HSS_FLAT, look.cells = 1, look.grey = 1, g_logText[0] = 0;
    Shapes(&b, g_v, icon), d->draws = 0;
    Take(d, &s0);
    CHECK(HstDraw(d, &b, &look) == 1 && Same(d, &s0) && d->draws == 4, "drawn without shaders");
    CHECK(g_dr[0].arg1 == 0x22 && g_dr[0].src == 2 && g_dr[1].arg1 == 2 && g_dr[1].src == 5 && g_dr[2].arg1 == 0x22 && g_dr[3].arg1 == 2 && g_dr[3].src == 2 &&
          !g_dr[0].ps && !g_dr[1].ps && !g_dr[2].ps, "the shape in its colour, the icon with the usual blend");
    CHECK(Count(g_logText, "CreatePixelShader") == 1, "one line");
    d->failDraw = 1;
    for (i = 0; i < 3; ++i) { Shapes(&b, g_v, icon); CHECK(HstDraw(d, &b, &look) == 0 && Same(d, &s0), "a failed draw is told"); }
    CHECK(Count(g_logText, "a draw or a state query failed") == 1, "one line");
    d->failDraw = 0;

    // 12. little address space: nothing made without a texture to use again; a style change uses the old one's
    d = Fresh();
    g_vaMb = 60;
    for (i = 0; i < 100; ++i) Frame(d, 1, 1, HSS_GLASS);
    CHECK(!d->creates && !g_hstJob.kind && !g_hstJob.mem && Count(g_logText, "address space") == 1, "nothing made, one line");
    g_vaMb = 1500;
    CHECK(Until(d, HSS_GLASS, HSD_ATLAS, 100) < 0, "asked again only after ten seconds");
    CHECK(Until(d, HSS_GLASS, HSD_ATLAS | HSD_FONT, 2000) > 0, "made when there is room");
    g_vaMb = 60, base = d->creates;
    Frame(d, 1, 1, HSS_GRUNGE);
    CHECK(!(HstReady(d) & (HSD_ATLAS | HSD_OLD)), "the old atlas leaves the screen");
    CHECK(Until(d, HSS_GRUNGE, HSD_ATLAS | HSD_FONT, 6000) > 0 && d->creates == base && !g_badUse, "Grunge in the same texture");

    // 13. the font: another sheet of the Font row, no sheet, a font the sheet was not made for
    d = Fresh();
    CHECK(Until(d, HSS_GLASS, HSD_ATLAS | HSD_FONT, 6000) > 0, "EB Garamond");
    CopyFileA(g_tSheet, "out\\hudstyle_test2.sh4font", FALSE);
    strcpy_s(g_fnSrc, sizeof g_fnSrc, "out\\hudstyle_test2.sh4font");
    g_fnState = 1;
    base = d->creates;
    for (i = 0; i < 6000 && !(d->creates > base && !g_hstJob.kind); ++i) Frame(d, 1, 1, HSS_GLASS);
    CHECK(!strcmp(g_hstTexKey, g_fnSrc) && (HstReady(d) & HSD_FONT) && d->creates == base + 1, "the Font row's sheet, once");
    g_tFont = NULL, HstReady(d);
    CHECK(!(HstReady(d) & HSD_FONT) && !HstFontNow()->ready && !g_logN, "the game's font is away");
    g_tFont = font;
    CHECK(HstReady(d) & HSD_FONT, "and back");
    {
        static BYTE other[0x1D0];
        memcpy(other, font, sizeof other), ++other[0x20], g_tFont = other;
        for (i = 0; i < 5; ++i) x = Frame(d, 1, 1, HSS_GLASS);
        CHECK(!(x & HSD_FONT) && Count(g_logText, "not the one the sheet was made for") == 1, "another font: no letters from the sheet, one line");
        g_tFont = font;
    }
    d = Fresh();
    strcpy_s(g_tSheet, sizeof g_tSheet, "out\\none.sh4font");
    CHECK(Until(d, HSS_GLASS, HSD_ATLAS, 6000) > 0, "the atlas without a sheet");
    for (i = 0; i < 50; ++i) Frame(d, 1, 1, HSS_GLASS);
    CHECK(Count(g_logText, "font sheet could not be made (no .sh4font found)") == 1 && !(HstReady(d) & HSD_FONT), "no sheet: one line");
    strcpy_s(g_tSheet, sizeof g_tSheet, "hudstyle_dev_test.c");
    d = Fresh();
    for (i = 0; i < 6000 && !g_hstFail[1].n; ++i) Frame(d, 1, 1, HSS_GLASS);
    CHECK(Count(g_logText, "wrong file size") == 1, "not a sheet");
    strcpy_s(g_tSheet, sizeof g_tSheet, "out\\hudstyle_test.sh4font");

    // 14. faults: the worker's is a failed bake; one in a draw puts the states back and turns the module off
    d = Fresh();
    g_rowFault = 1;
    for (i = 0; i < 6000 && !g_hstFail[0].n; ++i) Frame(d, 1, 1, HSS_GLASS);
    CHECK(Count(g_logText, "the bake faulted") == 1 && !g_hstOff && !g_hstNext, "a fault on the worker");
    d = Fresh();
    CHECK(Until(d, HSS_GLASS, HSD_ATLAS | HSD_FONT, 6000) > 0, "ready");
    icon = NewTex(8, 8, 1, 21, 1, d->id);
    look.style = HSS_GLASS;
    d->faultDraw = 1;
    Shapes(&b, g_v, icon);
    Take(d, &s0);
    CHECK(HstDraw(d, &b, &look) == 0 && Same(d, &s0) && !b.n, "a fault in a draw: the states are put back"); WhatDiffers(d, &s0);
    base = d->calls;
    Shapes(&b, g_v, icon);
    CHECK(g_hstOff && !HstReady(d) && !HstDraw(d, &b, &look) && !Frame(d, 1, 1, HSS_FLAT) && d->calls == base && Count(g_logText, "fault") == 1, "off for the session, one line");

    // 15. the frame counter stands still: the clock lets it go on
    d = Fresh();
    for (i = 0; i < 6000 && !(HstReady(d) & HSD_ATLAS); ++i) HstWant(HSU_HUD, 1, HSS_GLASS), g_now += 16, Sleep(1);
    CHECK(HstReady(d) & HSD_ATLAS, "ready without a frame counter");

    // 16. start and stop many times at random: nothing leaks, it always settles
    d = Fresh();
    srand(386);
    Until(d, HSS_GLASS, HSD_ATLAS | HSD_FONT, 6000);
    GetProcessHandleCount(GetCurrentProcess(), &handles0);
    base = g_alive;
    for (n = 0; n < 40; ++n) {
        const int style = 1 + rand() % 4, frames = rand() % 14;
        for (i = 0; i < frames; ++i) { x = Frame(d, rand() % 4 != 0, 1, style); CHECK(!((x & HSD_ATLAS) && (x & HSD_OLD)), "one or the other"); }
        CHECK(HstShownStyle() >= HSS_GLASS, "there is always one on screen");
        if (n % 13 == 12) {  // and a new device now and then
            d = NewDev(), g_cur = d, g_devPtr = d;
            HstReady(d);
            for (i = 0; i < 6000 && !(HstReady(d) & HSD_ATLAS); ++i) Frame(d, 1, 1, style);
        }
    }
    CHECK(Until(d, HSS_FLAT, HSD_ATLAS | HSD_FONT, 6000) > 0 && !g_hstNext && !g_hstJob.kind, "settled");
    y = RowsBad(g_hstTex[0], HSS_FLAT, 1);
    CHECK(!y && !g_badUse && !g_lockLeft && g_frameMax == 1 && !g_rowsMain, "whole, no bad use of the device (%d)", g_badUse);
    Sleep(50);
    GetProcessHandleCount(GetCurrentProcess(), &handles1);
    CHECK(handles1 <= handles0 + 2, "no handle leaks (%lu, was %lu)", handles1, handles0);

    // 17. the end: at process exit nothing is touched; an unload with no bake closes the event; the shaders as Direct3D sees them
    HstDetach(1);
    CHECK(g_hstOff && g_hstEvt && g_hstTex[0], "process exit touches nothing");
    HstDetach(0);
    CHECK(!g_hstEvt, "unload");
    {
        typedef HRESULT(WINAPI * Validate_t)(const DWORD *, const void *, BOOL, char **);
        const HMODULE m = LoadLibraryA("d3d8.dll");
        const Validate_t v = m ? (Validate_t)(void *)GetProcAddress(m, "ValidatePixelShader") : NULL;
        const DWORD *const kPs[3] = { kHsdPsGrey, kHsdPsUser, kHsdPsUserGrey };
        static const DWORD kBad[] = { PS_VER, PS_TEX(0), I_MUL, D_R(0), S_T(0), S_T(5), PS_END };
        char *e = NULL;
        if (v && FAILED(v(kBad, NULL, TRUE, &e))) {  // (a validator that refuses a bad one)
            for (i = 0; i < 3; ++i) {
                e = NULL;
                CHECK(SUCCEEDED(v(kPs[i], NULL, TRUE, &e)), "shader %d: %s", i, e ? e : "refused");
            }
            printf("shaders checked by d3d8.dll's validator\n");
        } else printf("no shader validator here: shaders not checked\n");
    }
    DeleteFileA("out\\hudstyle_test.sh4font"), DeleteFileA("out\\hudstyle_test2.sh4font");
    printf("%s: %d checks, %d failed\n", g_fail ? "FAILED" : "all passed", g_ok + g_fail, g_fail);
    return g_fail != 0;
}
