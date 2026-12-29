// v3.106.0 CHP: native test of src\chpics.inc (test\build_chpics_host_test.cmd) on a Direct3D 8 stand-in that counts its textures: asked, read, made, drawn, given back;
// leaving the page while a file is still being read; more pictures than places; a device reset, another device, a device that refuses; no file, a file cut short, damaged.
//   chpics_host_test <enemy_pics.dat> <item_l.bin> <"SILENT HILL 4.exe">        (the files are copied into test\out\chp\ and spoilt there)
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/weights_sim.h"
static int bad, n, g_lines, g_anoms, g_tex, g_draws, g_refuse, g_saves, g_boom, g_fade, g_copy, g_locked;
static char g_last[900];
static void Log(const char *f, ...) { va_list a; ++g_lines; va_start(a, f), _vsnprintf_s(g_last, sizeof g_last, _TRUNCATE, f, a), va_end(a); }
static void LogV(const char *f, ...) { (void)f; }
static void LogAnomaly(const char *w, const char *f, ...) { (void)w, (void)f; ++g_anoms; }
static int LogQuota(volatile LONG *q, LONG max) { return InterlockedIncrement(q) <= max; }
#define T(c) (++n, (c) ? 0 : (++bad, printf("FAIL line %d: %s   (last log: %s)\n", __LINE__, #c, g_last)))
static void *g_dev;
#define DEV g_dev
#define VT(o, i) ((*(void ***)(o))[i])
#define VT_RELEASE 2
typedef ULONG(STDMETHODCALLTYPE *Release_t)(void *);
typedef HRESULT(STDMETHODCALLTYPE *WartCreateTex_t)(void *, UINT, UINT, UINT, DWORD, DWORD, DWORD, void **);
typedef HRESULT(STDMETHODCALLTYPE *WartLock_t)(void *, UINT, int *, const RECT *, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *WartUnlock_t)(void *, UINT);
typedef HRESULT(STDMETHODCALLTYPE *SpSetDW_t)(void *, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpSetRS_t)(void *, DWORD, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpSetTSS_t)(void *, DWORD, DWORD, DWORD);
enum { WARTV_CREATETEX = 20, SPV_SETRS = 50, SPV_SETTSS = 63, SPV_SETVS = 76, SPV_SETPS = 88 };
typedef struct { void **vt; unsigned side, fmt; BYTE *bits; int live; } Tex;
static ULONG STDMETHODCALLTYPE TRel(void *p) { Tex *t = (Tex *)p; T(t->live == 1); t->live = 0, free(t->bits), t->bits = NULL, --g_tex; return 0; }  // (the shell stays: a second Release is seen)
static HRESULT STDMETHODCALLTYPE TLock(void *p, UINT l, int *lr, const RECT *r, DWORD f) { Tex *t = (Tex *)p; (void)l, (void)r, (void)f; lr[0] = (int)(t->side / 4 * 16 + 64), *(BYTE **)&lr[1] = t->bits; ++g_locked; return 0; }
static HRESULT STDMETHODCALLTYPE TUnlock(void *p, UINT l) { (void)p, (void)l; --g_locked; return 0; }
static void *g_tvt[32];
static HRESULT STDMETHODCALLTYPE DCreate(void *d, UINT w, UINT h, UINT lv, DWORD use, DWORD fmt, DWORD pool, void **out)
{
    Tex *t;
    (void)d;
    *out = NULL;
    if (g_refuse) return E_FAIL;
    T(w == h && !(w & (w - 1)) && lv == 1 && !use && pool == 1);
    t = (Tex *)calloc(1, sizeof *t), t->vt = g_tvt, t->side = w, t->fmt = fmt, t->bits = (BYTE *)malloc((w / 4 * 16 + 64) * (w / 4)), t->live = 1, ++g_tex;
    memset(t->bits, 0xEE, (w / 4 * 16 + 64) * (w / 4));
    *out = t;
    return 0;
}
static HRESULT STDMETHODCALLTYPE D2(void *d, DWORD a) { (void)d, (void)a; return 0; }
static HRESULT STDMETHODCALLTYPE D3(void *d, DWORD a, DWORD b) { (void)d, (void)a, (void)b; return 0; }
static HRESULT STDMETHODCALLTYPE D4(void *d, DWORD a, DWORD b, DWORD c) { (void)d, (void)a, (void)b, (void)c; return 0; }
static void *g_dvt[100], **g_devA = g_dvt, **g_devB = g_dvt;
typedef struct { int x; } FxSaved;
static float g_w = 1920, g_h = 1080, g_r[8];
static DWORD g_c;
static Tex *g_bound;
static float FxW(void) { return g_w; }
static float FxH(void) { return g_h; }
static float SH4WM_Scale2D(void) { return g_w / g_h / (4.0f / 3.0f); }
static int FxOnBackBuffer(void *d) { (void)d; return 1; }
static int FxSave(void *d, FxSaved *s, int k) { (void)d, (void)s, (void)k; ++g_saves; return 1; }
static void FxRestore(void *d, FxSaved *s) { (void)d, (void)s; --g_saves; }
static void FxBase(void *d) { (void)d; }
static void FxPanel(void *d, float a, float b, float c, float e) { (void)d, (void)a, (void)b, (void)c, (void)e; }
static void FxSampler(void *d, void *t, int w, int p) { (void)d, (void)w, (void)p; g_bound = (Tex *)t; T(g_bound && g_bound->live == 1); }
static void FxRect(void *d, DWORD c, float a, float b, float e, float f, float u0, float v0, float u1, float v1)
{
    (void)d;
    if (g_boom) *(volatile int *)0 = 0;
    ++g_draws, g_c = c, g_r[0] = a, g_r[1] = b, g_r[2] = e, g_r[3] = f, g_r[4] = u0, g_r[5] = v0, g_r[6] = u1, g_r[7] = v1;
}
static int GrFadeA256(int level) { return level <= 0 ? 256 : level >= 0x80 ? 0 : (0x80 - level) * 2; }
static char g_dir[MAX_PATH] = "out\\chp\\", g_iniPath[MAX_PATH] = "out\\chp\\none.ini";
static int g_iniFallback, g_lpage;
enum { LP_CHANCES = 45 };
static const char *OwnShip(char *s, size_t k) { strcpy_s(s, k, "out\\chp\\ship\\"); return s; }
static volatile LONG g_opened, g_hold;
static HANDLE U8CreateFile(const char *p, DWORD a, DWORD s, DWORD c, DWORD f)
{
    HANDLE h;
    InterlockedIncrement(&g_opened);
    while (g_hold) Sleep(1);  // (a slow disk)
    h = CreateFileA(p, a, s, NULL, c, f, NULL);
    return h;
}
static signed char g_table[121 * 5];
#define CHP_FADE g_fade
#define CHP_PAUSE_COPY g_copy
#define CHP_OWN_LOADED 0
#define CHP_TABLE g_table
#include "../src/chpics.inc"

static BYTE *Load(const char *p, DWORD *k) { FILE *f = fopen(p, "rb"); BYTE *b; if (!f) return NULL; fseek(f, 0, SEEK_END), *k = (DWORD)ftell(f), rewind(f), b = (BYTE *)malloc(*k), *k = (DWORD)fread(b, 1, *k, f), fclose(f); return b; }
static void Put(const char *p, const BYTE *b, DWORD k) { FILE *f = fopen(p, "wb"); fwrite(b, 1, k, f), fclose(f); }
static int Item(int i) { return ChpPicItem(i, 405.7f, 97.5f, 59.7f, 69.7f, 1); }
static int Enemy(int i, float s) { return ChpPicEnemy(i, 372, 180, 59.7f * s, 69.7f * s, 1); }
static int Until(int kind, int i, float s)  // frames until it is there, -1 = never
{
    int k;
    for (k = 0; k < 400; ++k) {
        if (kind ? Enemy(i, s) : Item(i)) return k;
        ChpFrameEnd(), Sleep(1);
    }
    return -1;
}
static int Empty(void) { int i, m = 0; for (i = 0; i < CHP_PICS; ++i) m += g_chpPic[i].state != CHP_NONE || g_chpPic[i].tex || g_chpPic[i].buf; return !m && !g_tex && !g_chp.live; }
static void Settle(void) { int k; for (k = 0; k < 400 && !Empty(); ++k) ChpFrameEnd(), Sleep(1); }
#define DATP "out\\chp\\ship\\data\\enemy_pics.dat"
#define ITMP "out\\chp\\data\\item_l.bin"
int main(int ac, char **av)
{
    static const signed char first[10] = { 0, 0, 0, 0, 0, 1, 10, 1, 1, 0 };
    BYTE *dat, *itm, *exe, s;
    DWORD nd, ni, ne, i, k;
    int a, b, l0;
    if (ac < 4 || !(dat = Load(av[1], &nd)) || !(itm = Load(av[2], &ni)) || !(exe = Load(av[3], &ne))) return printf("chpics_host_test: the three files are wanted\n"), 2;
    for (i = 0x1B0000; i + 700 < ne; ++i) if (!memcmp(exe + i, first, 10)) { memcpy(g_table, exe + i, sizeof g_table); break; }
    CreateDirectoryA("out\\chp", NULL), CreateDirectoryA("out\\chp\\data", NULL), CreateDirectoryA("out\\chp\\ship", NULL), CreateDirectoryA("out\\chp\\ship\\data", NULL);
    Put(DATP, dat, nd), Put(ITMP, itm, ni);
    for (i = 0; i < 100; ++i) g_dvt[i] = (void *)D2;
    g_dvt[WARTV_CREATETEX] = (void *)DCreate, g_dvt[SPV_SETRS] = (void *)D3, g_dvt[SPV_SETTSS] = (void *)D4;
    g_tvt[2] = (void *)TRel, g_tvt[16] = (void *)TLock, g_tvt[17] = (void *)TUnlock;
    T(!Item(11) && !g_chp.live);                                          // no device
    g_dev = &g_devA;
    ChpFrameEnd(), ChpPicEnd(), T(Empty() && !g_opened);                  // nothing was asked for: nothing is done
    // every picture: right bytes in the corner, clear blocks round it
    for (i = 0; i < WT_N_ITEMS; ++i) {
        unsigned t, c, r, x, off, m = 0;
        T(Until(0, kWtItems[i].item, 1) >= 0 && g_bound->side == 128 && g_bound->fmt == CHP_DXT3);
        T(!ChpItemCell(g_table, 121, kWtItems[i].item, &t, &c));
        off = 0x480 + t * 0x55580 + c / 5 * 24 * 2048 + c % 5 * 24 * 16;    // the sheets lie 0x55580 apart
        for (r = 0; r < 32; ++r)
            for (x = 0; x < 512; ++x) m += g_bound->bits[r * (512 + 64) + x] != (r < 24 && x < 384 ? itm[off + r * 2048 + x] : 0);
        T(!m);
        T(g_r[2] - g_r[0] == 168 && g_r[3] - g_r[1] == 168 && fabsf(g_r[4] - .5f / 128) < 1e-6f && fabsf(g_r[6] - 95.5f / 128) < 1e-6f && g_c == 0xFFFFFFFF);
    }
    for (i = 0; i < WT_N_ENEMIES; ++i)
        for (k = 1; k < 3; ++k) {
            const unsigned side = k == 1 ? 192 : 384, ts = k == 1 ? 256 : 512;
            unsigned r, x, m = 0, off = ChpRd(dat + 64 + 48 * i + (k == 1 ? 28 : 16));
            T(Until(1, i, (float)k) >= 0 && g_bound->side == ts && g_bound->fmt == CHP_DXT5);
            for (r = 0; r < ts / 4; ++r)
                for (x = 0; x < ts * 4; ++x) m += g_bound->bits[r * (ts * 4 + 64) + x] != (r < side / 4 && x < side * 4 ? dat[off + r * side * 4 + x] : 0);
            T(!m);
        }
    T(g_tex <= CHP_PICS && !g_saves && !g_locked && !g_lines);
    a = g_chp.reads, T(Enemy(20, 2) && Enemy(20, 2) && g_chp.reads == a);  // there already: not read again
    g_fade = 0x40, T(Enemy(20, 2) && g_c == 0x80FFFFFF), b = g_draws, g_fade = 0x80, T(Enemy(20, 2) && g_draws == b), g_fade = 0, g_copy = 1, T(Enemy(20, 2) && g_draws == b), g_copy = 0;  // the page's fade; black; the pause copy
    ChpPicEnd(), T(Empty()), T(!Item(-1) && !Item(256) && !Enemy(-1, 1) && !Enemy(21, 1) && Empty());
    // left while the file is still being read; opened again before it is there
    for (i = 0; i < 30; ++i) { g_hold = 1, Item(11), Enemy(i % 21, 1), ChpFrameEnd(), ChpPicEnd(), T(g_chp.live == 2), g_hold = 0, Settle(), T(Empty()); }
    g_hold = 1, Item(11), ChpPicEnd(), T(!Item(11)), g_hold = 0, T(Until(0, 11, 1) >= 0), ChpFrameEnd(), T(g_tex == 1);
    for (i = 0; i < 9; ++i) g_hold = 1, T(!Enemy(i, 1));                  // more than there are places, all still being read
    a = 0; for (i = 0; i < CHP_PICS; ++i) a += g_chpPic[i].state == CHP_READING; T(a == CHP_PICS); g_hold = 0; for (i = 0; i < 9; ++i) T(Until(1, i, 1) >= 0); T(g_tex <= CHP_PICS);
    Sleep(CHP_KEEP_MS + 50), ChpFrameEnd(), Settle(), T(Empty());         // ChpPicEnd was forgotten
    // a device reset; another device; a device that refuses
    T(Until(0, 11, 1) >= 0 && Until(1, 5, 1) >= 0), ChpBeforeReset(), T(!g_tex), ChpFrameEnd(), g_w = 3840, g_h = 2160, T(Until(1, 5, 1) >= 0 && g_bound->side == 512 && Until(0, 11, 1) >= 0 && g_r[3] - g_r[1] == 336), g_w = 1920, g_h = 1080;
    g_dev = &g_devB, T(!Item(11)), T(Until(0, 11, 1) >= 0 && Until(1, 5, 1) >= 0), ChpPicEnd(), T(Empty());
    g_refuse = 1, l0 = g_lines, T(Until(0, 11, 1) < 0 && g_lines == l0 + 1 && !g_tex), g_refuse = 0, ChpPicEnd(), T(Empty() && Until(0, 11, 1) >= 0), ChpPicEnd();
    // the files: missing, cut short, damaged: no picture, one line, not read again and again; the other kind is not touched; good again: there again
    for (k = 0; k < 6; ++k) {
        l0 = g_lines, a = g_chp.reads;
        if (k == 0) DeleteFileA(DATP);
        if (k == 1) Put(DATP, dat, nd / 2);
        if (k == 2) Put(DATP, dat, 40);
        if (k == 3) s = dat[70], dat[70] ^= 1, Put(DATP, dat, nd), dat[70] = s;
        if (k == 4) i = ChpRd(dat + 64 + 48 * 5 + 28) + 500, s = dat[i], dat[i] ^= 1, Put(DATP, dat, nd), dat[i] = s;
        if (k == 5) Put(DATP, dat, 0);
        T(Until(1, 5, 1) < 0 && g_lines == l0 + 1 && g_chp.reads == a + 1), T(Until(0, 11, 1) >= 0);
        if (k == 4) T(Until(1, 6, 1) >= 0);                               // one damaged picture: the others are there
        ChpPicEnd(), Settle(), T(Empty()), Put(DATP, dat, nd), T(Until(1, 5, 1) >= 0), ChpPicEnd(), T(Empty());
    }
    for (k = 0; k < 3; ++k) {
        l0 = g_lines;
        if (k == 0) DeleteFileA(ITMP); else Put(ITMP, itm, k == 1 ? 1000 : ni / 2);
        T(Until(0, 0x84, 1) < 0 && g_lines == l0 + 1), T(Until(1, 5, 1) >= 0), ChpPicEnd(), Settle(), T(Empty());
    }
    Put(ITMP, itm, ni), l0 = g_lines, T(Until(0, 80, 1) < 0 && g_lines == l0 + 1), T(Until(0, 11, 1) >= 0), ChpPicEnd(), T(Empty());  // an item with no small picture
    g_boom = 1, T(Until(0, 11, 1) < 0 && g_anoms == 1 && !g_saves && g_chp.dead), g_boom = 0, T(!Item(11)), Sleep(CHP_KEEP_MS + 50), ChpFrameEnd(), T(Empty());  // a fault in the draw: off, the state put back, nothing kept
    DeleteFileA(DATP), DeleteFileA(ITMP), RemoveDirectoryA("out\\chp\\ship\\data"), RemoveDirectoryA("out\\chp\\ship"), RemoveDirectoryA("out\\chp\\data"), RemoveDirectoryA("out\\chp");
    printf("chpics_host_test: %d checks, %d failed\n", n, bad);
    return bad != 0;
}
