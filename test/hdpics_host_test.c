// v4.8.0 HDPIC: native test of src\hdpics.inc (test\build_hdpics_host_test.cmd): the game's OWN sprite draw (0x565840, type 2) and its own title
// background (0x5240E0, the flush 0x564210) run from the stock exe's sections at their addresses, on a Direct3D 8 stand-in that keeps every state and
// every draw, with our hooks in front as in the mod. Each picture is drawn twice, the game's and ours: same place, same texel of the art.
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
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
static void LogV(const char *f, ...) { (void)f; }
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

// ---- what the mod gives hdpics.inc
#include "../src/wideart_sim.h"
#include "../src/layout_sim.h"
#include "../src/ol_words.h"
#include "../src/hdpics_sim.h"
#define DEV (*(void **)0x6E7D94)
#define VT(o, i) ((*(void ***)(o))[i])
#define VT_RELEASE 2
#define MW_SITE_GRID 0x553286
#define MW_SITE_LOAD 0x570584
#define BATCH_SLOTS 2
#define BATCH_USED(b) (*(DWORD *)(0x12F6DC4 + (b) * 12))
#define BATCH_COUNT(b) (*(DWORD *)(0x12F6DC8 + (b) * 12))
#define BATCH_VERTS(b) ((const float *)(0x12F6DE0 + (b) * 280000))
typedef ULONG(STDMETHODCALLTYPE *Release_t)(void *);
typedef HRESULT(STDMETHODCALLTYPE *WartCreateTex_t)(void *, UINT, UINT, UINT, DWORD, DWORD, DWORD, void **);
typedef HRESULT(STDMETHODCALLTYPE *WartLock_t)(void *, UINT, int *, const RECT *, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *WartUnlock_t)(void *, UINT);
typedef HRESULT(STDMETHODCALLTYPE *WartGetTex_t)(void *, DWORD, void **);
typedef HRESULT(STDMETHODCALLTYPE *WartSetTex_t)(void *, DWORD, void *);
enum { WARTV_CREATETEX = 20, WARTV_GETTEX = 60, WARTV_SETTEX = 61 };
typedef struct { int a0, a1, a2, a3, a4, a5, a6; void *tex; int a8, a9; void *tex2; int a11, a12, mode; } MwFlushArgs;
typedef struct { const BYTE *hdr; BYTE *d3d; const BYTE *l0; DWORD n; unsigned w, h, fmt; } WartOrig;
typedef struct { DWORD va; BYTE stock[32]; int len; const char *md5; } Site;
// a picture of the game: its header, its record with one Direct3D part, its level 0
typedef struct { WORD w, p0, h, p1; BYTE hpad[56]; struct { DWORD z, count, z2, rel; } rec; struct { BYTE a[0x1C]; void *tex; DWORD w, h, fmt, levels, n; BYTE b[0x1C]; DWORD off0; BYTE c[0x1C]; } part; BYTE l0[64]; TpKey key; } Pic;
static Pic g_pic[40];
static int g_hashes, g_origFault;
static const void *g_hdrAt;  // a header by itself, for picture 0
static int WartOrigOf(const BYTE *hdr, const BYTE *rec, int sel, const void *bound, WartOrig *o, char *why, size_t whyN)
{
    Pic *p = hdr == g_hdrAt ? &g_pic[0] : (Pic *)hdr;
    (void)why, (void)whyN;
    if (g_origFault) RaiseException(0xC0000005, 0, 0, NULL);
    if (rec) T(rec == (const BYTE *)&p->rec && sel == 0, "the sprite's own record");
    else if (bound != p->part.tex) return 0;
    if (!p->part.tex) return 0;
    o->hdr = hdr, o->d3d = (BYTE *)&p->part, o->l0 = p->l0, o->n = sizeof p->l0, o->w = p->w, o->h = p->h;
    return 1;
}
static TpKey HKey(const void *p, unsigned len) { (void)len; ++g_hashes; return ((const Pic *)((const BYTE *)p - offsetof(Pic, l0)))->key; }
#define TpKeyOf HKey
enum { CU_KIND_WIDE, CU_KIND_TEX, OWNP_WIDE = 7, OWNP_HDPICS = 8 };
static int g_custom[2], g_replaced, g_door;
static int CuHasKey(int kind, TpKey key) { return key == 0x11 && g_custom[kind]; }
static int CuReplacedTex(const void *tex, TpKey key) { return tex && key == 0x11 && g_replaced; }
static char g_dirT[MAX_PATH], g_iniPath[MAX_PATH];
static int OwnFindShipFile(int id, const char *leaf, char *out, size_t len)
{
    if (id == OWNP_WIDE) return g_door ? 0 : -1;
    sprintf_s(out, len, "%s\\%s", g_dirT, leaf);
    return GetFileAttributesA(out) == INVALID_FILE_ATTRIBUTES ? -1 : 0;
}
static int OwnIsFile(const char *p) { return GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES; }
static HANDLE g_hold;
static HANDLE U8CreateFile(const char *path, DWORD acc, DWORD share, DWORD disp, DWORD fl) { if (g_hold && strstr(path, ".dds")) WaitForSingleObject(g_hold, 10000); return CreateFileA(path, acc, share, NULL, disp, fl, NULL); }
static DWORD g_tick = 100000, g_wartFrame = 64;
static DWORD Tick(void) { return g_tick; }
static int g_iniFallback, g_snapOn, g_step = -1, g_buzz, g_odd;
static void IniStr(const char *s, const char *k, char *out, DWORD c) { GetPrivateProfileStringA(s, k, "HD", out, c, g_iniPath); }
static void IniNotUnderstood(const char *s, const char *k, const char *v, const char *keep) { (void)s, (void)k, (void)v, (void)keep; ++g_odd; }
static int StepValue(int v, int count) { (void)v, (void)count; return g_step; }
static int GreyRowBuzz(void) { ++g_buzz; return 0; }
static const char *g_words[64];
static int g_wordN;
static int Ol4Add(const char *s) { g_words[g_wordN] = s; return g_wordN++; }
static DWORD g_row[LP_MAX][7 * 12], *g_lpTable[LP_MAX];
static int g_lpCount[LP_MAX];
static void FillRow(DWORD *r, const void *input, const void *get, const DWORD *ids, int count, int label, const void *desc) { (void)get, (void)ids, (void)count, (void)label, (void)desc; r[0] = (DWORD)(ULONG_PTR)input; }
static int SiteOk(const Site *s) { return !memcmp((void *)(ULONG_PTR)s->va, s->stock, s->len); }
static int PokeBranch(DWORD va, BYTE op, const void *to, int len) { const DWORD rel = (DWORD)(ULONG_PTR)to - (va + 5); (void)len; *(BYTE *)(ULONG_PTR)va = op, memcpy((void *)(ULONG_PTR)(va + 1), &rel, 4); return 1; }
typedef int(__cdecl *Spr40_t)(void *, int);
static Spr40_t g_spr40Tramp;
static int g_faultDraw;
static int HbltSpriteDraw(void *o, int type, DWORD site) { (void)site; return g_spr40Tramp(o, type); }

// ---- the device
typedef struct { DWORD rs[256], tss[8][32], vs; void *tex[8]; } State;
typedef struct Tex { void **vt; int refs, w, h, levels, locked; DWORD fmt; BYTE *p[14]; } Tex;
typedef struct { int prim, count, stride; float v[600][7]; State s; } DrawT;
static State g_s;
static DrawT g_d[8];
static int g_draws, g_texLive, g_texMade, g_failTex, g_failLock;
static DWORD g_maxW = 16384, g_texCaps = 0;
static void *g_dv[100], *g_tv[20];
static struct { void **vt; } g_dev = { g_dv }, g_dev2 = { g_dv };
static Tex g_gameTex[40];
static HRESULT __stdcall DTrap(void *d) { (void)d; printf("FAIL: a device method the test does not know\n"); exit(2); }
static HRESULT __stdcall DCaps(void *d, DWORD *c) { (void)d; memset(c, 0, 212), c[15] = g_texCaps, c[22] = c[23] = g_maxW; return 0; }
static HRESULT __stdcall DSetRs(void *d, DWORD s, DWORD v) { (void)d; if (s < 256) g_s.rs[s] = v; return 0; }
static HRESULT __stdcall DGetRs(void *d, DWORD s, DWORD *v) { (void)d; *v = s < 256 ? g_s.rs[s] : 0; return 0; }
static HRESULT __stdcall DSetTss(void *d, DWORD s, DWORD t, DWORD v) { (void)d; g_s.tss[s & 7][t & 31] = v; return 0; }
static HRESULT __stdcall DGetTss(void *d, DWORD s, DWORD t, DWORD *v) { (void)d; *v = g_s.tss[s & 7][t & 31]; return 0; }
static HRESULT __stdcall DSetTex(void *d, DWORD s, void *t) { (void)d; g_s.tex[s & 7] = t; return 0; }
static HRESULT __stdcall DGetTex(void *d, DWORD s, void **t) { (void)d; *t = g_s.tex[s & 7]; if (*t) ++((Tex *)*t)->refs; return 0; }
static HRESULT __stdcall DSetVs(void *d, DWORD v) { (void)d; g_s.vs = v; return 0; }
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
static ULONG __stdcall XRel(Tex *t) { int i; T(t->refs > 0, "released once too often"); if (--t->refs) return t->refs; T(!t->locked && g_s.tex[0] != t, "released while locked or bound"), --g_texLive; for (i = 0; i < t->levels; ++i) free(t->p[i]); free(t); return 0; }
static HRESULT __stdcall XLock(Tex *t, UINT l, struct { int pitch; BYTE *bits; } *r, const RECT *q, DWORD f)
{
    const int w = max(1, t->w >> l);
    (void)q, (void)f;
    T(l < (UINT)t->levels, "level %u", l);
    if (g_failLock && (int)l == g_failLock - 1) return E_FAIL;
    t->locked = 1, r->pitch = (w + 3) / 4 * (t->fmt == HDP_DXT1 ? 8 : 16) + 32, r->bits = t->p[l];
    return 0;
}
static HRESULT __stdcall XUnlock(Tex *t, UINT l) { (void)l; t->locked = 0; return 0; }
static HRESULT __stdcall DMake(void *d, UINT w, UINT h, UINT lv, DWORD use, DWORD fmt, DWORD pool, Tex **o)
{
    Tex *t;
    UINT l;
    (void)d;
    T(!use && (fmt == HDP_DXT1 || fmt == HDP_DXT5) && pool == 1 && !(w % 4) && !(h % 4) && lv > 1, "CreateTexture %ux%u levels %u usage %lu format %08lX pool %lu", w, h, lv, use, fmt, pool);
    T(w <= g_maxW && h <= g_maxW, "past the device's limit: %ux%u", w, h);
    if (g_failTex) return *o = NULL, 0x8876017C;
    t = calloc(1, sizeof *t), t->vt = g_tv, t->refs = 1, t->w = w, t->h = h, t->levels = lv, t->fmt = fmt, *o = t, ++g_texLive, ++g_texMade;
    for (l = 0; l < lv; ++l) t->p[l] = calloc((max(1, h >> l) + 3) / 4, (max(1, w >> l) + 3) / 4 * 16 + 32);
    return 0;
}
#define GetTickCount Tick
#include "../src/hdpics.inc"
#undef GetTickCount

typedef int(__cdecl *Flush_t)(int, int, int, int, int, int, int, void *, int, int, void *, int, int, int);
static Flush_t g_tramp;
static int g_ours;
static int __cdecl Flush(int a0, int a1, int a2, int a3, int a4, int a5, int a6, void *tex, int a8, int a9, void *tex2, int a11, int a12, int mode)
{
    const MwFlushArgs fa = { a0, a1, a2, a3, a4, a5, a6, tex, a8, a9, tex2, a11, a12, mode };
    const int hd = HdpFlushIn((DWORD)(ULONG_PTR)_ReturnAddress(), &fa);
    int r;
    g_ours += hd;
    r = g_tramp(a0, a1, a2, a3, a4, a5, a6, tex, a8, a9, tex2, a11, a12, mode);
    if (hd) HdpFlushOut();
    return r;
}
static void Jmp(DWORD at, const void *to) { PokeBranch(at, 0xE9, to, 5); }
static void __cdecl GameBind(const Pic *p, int s) { DSetTex(DEV, s, p->part.tex); }
static void *__cdecl GameClut(DWORD id, int i) { (void)id, (void)i; return NULL; }
static int __cdecl GameRand(void) { static unsigned x = 5; x = x * 214013 + 2531011; return x >> 16 & 0x7FFF; }
static float __cdecl Stick(int p) { (void)p; return 0.0f; }

// the game's matrix helpers go through a table its start fills (0x13DC3C4 ..): the same sums here
static void __cdecl MCopy(float *d, const float *s) { memmove(d, s, 64); }
static void __cdecl MMul(float *o, const float *a, const float *q) { float r[16]; int i, k; for (i = 0; i < 4; ++i) for (k = 0; k < 4; ++k) r[i * 4 + k] = q[i * 4] * a[k] + q[i * 4 + 1] * a[4 + k] + q[i * 4 + 2] * a[8 + k] + q[i * 4 + 3] * a[12 + k]; memcpy(o, r, 64); }
static void __cdecl QAxis(float *o, const float *ax, float t) { const float s = sinf(t / 2); o[0] = ax[0] * s, o[1] = ax[1] * s, o[2] = ax[2] * s, o[3] = cosf(t / 2); }
static void __cdecl QRot(float *o, const float *q, const float *m) { const float c = 1 - 2 * q[2] * q[2], s = 2 * q[2] * q[3]; float r[16] = { c, s, 0, 0, -s, c, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 }; MMul(o, r, m); }

static void Dds(TpKey key, int w, int h, DWORD four, long cut)  // levels down to 4 texels; each block says its level and place
{
    DWORD hd[32] = { 0x20534444, 124, 0x21007, 0 };
    char p[MAX_PATH];
    const int words = four == HDP_DXT1 ? 4 : 8;
    int l, x, y, a = w, b = h, levels = 1;
    FILE *f;
    while (a > 4 && b > 4) a /= 2, b /= 2, ++levels;
    sprintf_s(p, sizeof p, "%s\\%016I64x.dds", g_dirT, key), f = fopen(p, "wb");
    hd[3] = h, hd[4] = w, hd[7] = levels, hd[19] = 32, hd[20] = 4, hd[21] = four, hd[27] = 0x401008;
    fwrite(hd, 4, 32, f);
    for (l = 0; l < levels; ++l, w = max(1, w / 2), h = max(1, h / 2)) for (y = 0; y < (h + 3) / 4; ++y) for (x = 0; x < (w + 3) / 4; ++x) { const WORD q[8] = { (WORD)l, (WORD)x, (WORD)y, 0x5A5A }; fwrite(q, 2, words, f); }
    if (cut) fseek(f, 0, SEEK_END), fflush(f), _chsize(_fileno(f), ftell(f) - cut);
    fclose(f);
}
static void MakePic(int i, int w, int h, TpKey key) { Pic *p = &g_pic[i]; p->w = (WORD)w, p->h = (WORD)h, p->key = key, p->rec.count = 1, p->rec.rel = offsetof(Pic, part) - offsetof(Pic, rec), p->part.tex = &g_gameTex[i], p->part.w = w, p->part.h = h, p->part.levels = 1, p->l0[5] = (BYTE)key, p->l0[9] = (BYTE)i; }
static BYTE g_o[0x80];
static void Spr(int i, float x, float y, float w, float h, int u0, int v0, int u1, int v1, float angle, float scale)
{
    memset(g_o, 0, sizeof g_o);
    *(void **)(g_o + 0x18) = &g_pic[i], *(int *)(g_o + 0x1C) = 1, *(void **)(g_o + 0x20) = &g_pic[i].rec, *(int *)(g_o + 0x2C) = 1;
    *(float *)(g_o + 0x30) = x, *(float *)(g_o + 0x34) = y, *(float *)(g_o + 0x38) = w, *(float *)(g_o + 0x3C) = h;
    *(int *)(g_o + 0x40) = u0, *(int *)(g_o + 0x44) = v0, *(int *)(g_o + 0x48) = u1, *(int *)(g_o + 0x4C) = v1;
    *(DWORD *)(g_o + 0x50) = *(DWORD *)(g_o + 0x54) = *(DWORD *)(g_o + 0x58) = *(DWORD *)(g_o + 0x5C) = 0x80808080;
    *(float *)(g_o + 0x60) = angle, *(float *)(g_o + 0x64) = *(float *)(g_o + 0x68) = scale;
}
static void Frame(void) { ++g_wartFrame, g_tick += 16, HdpFrameEnd(); }
static void WaitRead(void) { int i; for (i = 0; i < 1000 && g_hdpReading; ++i) Sleep(2); T(!g_hdpReading, "the read did not end"); }
static int Ours(void) { int i; for (i = 0; i < g_hdpN; ++i) if (g_d[0].s.tex[0] && g_d[0].s.tex[0] == g_hdp[i].tex) return i + 1; return 0; }
static int Once(void)  // the sprite drawn once as the mod does it; 0 = the game's picture, else 1 + the picture's place in the manifest
{
    BYTE was[0x80];
    Pic pw, *p = *(Pic **)(g_o + 0x18);
    memcpy(was, g_o, sizeof was), pw = *p, g_draws = 0;
    HdpSpriteDraw(g_o, 2, 0x51E200);
    T(g_draws == 1 && !memcmp(was, g_o, sizeof was) && !memcmp(&pw, p, sizeof pw), "drawn once, the sprite and its picture as before (%d)", g_draws);
    T(g_s.tex[0] == p->part.tex && !g_s.tss[0][18] && !g_s.tss[0][19], "the game's texture and filter again: mip %lu, bias %lX", g_s.tss[0][18], g_s.tss[0][19]);
    return Ours();
}
static int Ready(void) { int i, r = 0; for (i = 0; i < 4 && !r; ++i) r = Once(), WaitRead(), Frame(); return r; }
static void Reload(void)  // as after a new start with other files
{
    int i;
    WaitRead();
    for (i = 0; i < g_hdpN; ++i) HdpFree(&g_hdp[i]);
    T(!g_texLive, "%d textures left", g_texLive);
    memset(g_hdpMemo, 0, sizeof g_hdpMemo), memset(g_hdpHave, 0, sizeof g_hdpHave), g_hdpScanned = g_hdpN = g_hdpSizeN = g_hdpDead = 0, g_hdpLogQ = g_hdpFaultQ = 0, g_hdpCapsDev = NULL;
}
static void Same(const char *what, int i, float x, float y, float w, float h, int u0, int v0, int u1, int v1, float angle, float scale)  // the game's draw against ours
{
    static DrawT d;
    const Pic *p = &g_pic[i];
    const HdpInfo *m;
    const Tex *t;
    float bias;
    int k, r;
    Spr(i, x, y, w, h, u0, v0, u1, v1, angle, scale);
    g_draws = 0, g_spr40Tramp(g_o, 2), d = g_d[0];
    T(d.s.tex[0] == p->part.tex && !d.s.tss[0][18], "%s: the game's", what);
    r = Ready();
    T(r, "%s: not in HD", what);
    if (!r) return;
    m = &g_hdp[r - 1].m, t = g_hdp[r - 1].tex, memcpy(&bias, &g_d[0].s.tss[0][19], 4);
    T(m->key == p->key && g_d[0].s.tss[0][16] == 2 && g_d[0].s.tss[0][17] == 2 && g_d[0].s.tss[0][18] == 2 && bias == -.5f && g_d[0].s.tss[0][13] == 3 && g_d[0].s.tss[0][14] == 3, "%s: smooth between the levels, clamped", what);
    T(!memcmp(g_d[0].s.rs, d.s.rs, sizeof d.s.rs) && g_d[0].s.vs == d.s.vs, "%s: the other states", what);
    for (k = 0; k < 4; ++k) {
        const double su = d.v[k][5] * p->w, sv = d.v[k][6] * p->h, hu = (double)g_d[0].v[k][5] * t->w, hv = (double)g_d[0].v[k][6] * t->h, tex = (double)t->w / m->artW;
        T(!memcmp(d.v[k], g_d[0].v[k], 20), "%s: corner %d stands elsewhere, or has another colour", what, k);
        T(fabs(hu / tex - m->x0 - su) < 1e-3 && fabs(hv / tex - sv) < 1e-3, "%s: corner %d: the game's texel %.3f %.3f, ours %.3f %.3f", what, k, su, sv, hu / tex - m->x0, hv / tex);
    }
}
static void Falls(const char *what, const char *why)
{
    const int l = g_logs;
    int i, r = 0;
    for (i = 0; i < 5; ++i) r |= Once(), WaitRead(), Frame();
    T(!r && g_logs == l + 1 && strstr(g_last, why), "%s: %d, %d lines, wanted \"%s\"", what, r, g_logs - l, why);
}

static LONG WINAPI Crash(EXCEPTION_POINTERS *e)
{
    printf("FAIL: fault %08lX at %p (address %p), esp %08lX, after %d checks\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress, (void *)e->ExceptionRecord->ExceptionInformation[1], e->ContextRecord->Esp, n);
    { DWORD *s = (DWORD *)(ULONG_PTR)e->ContextRecord->Esp; int i; for (i = 0; i < 24; ++i) printf("%08lX ", s[i]); printf("\n"); }
    fflush(stdout), ExitProcess(3);
}
int main(void)
{
    static BYTE tr[16];
    static const TpKey kKeys[8] = { 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88 };
    BYTE *exe;
    FILE *f = fopen("sh4.exe", "rb");
    char p[MAX_PATH], b[64];
    unsigned i, len;
    int k, a;
    if ((ULONG_PTR)g_arena > 0x400000 || (ULONG_PTR)g_arena + sizeof g_arena < 0x13E0000 || !f) { printf("FAIL: the block for the game lies at %p, or no exe\n", (void *)g_arena); return 1; }
    fseek(f, 0, SEEK_END), len = ftell(f), fseek(f, 0, SEEK_SET), exe = malloc(len), len = (unsigned)fread(exe, 1, len, f), fclose(f), g_arena[0] = 1;
    {
        const unsigned pe = *(unsigned *)(exe + 0x3C), ns = *(unsigned short *)(exe + pe + 6), oh = *(unsigned short *)(exe + pe + 20);
        for (i = 0; i < ns; ++i) { const unsigned *q = (const unsigned *)(exe + pe + 24 + oh + 40 * i + 8); memcpy((void *)(ULONG_PTR)(0x400000 + q[1]), exe + q[3], q[2] < q[0] || !q[0] ? q[2] : q[0]); }
    }
    SetUnhandledExceptionFilter(Crash);
    for (i = 0; i < 100; ++i) g_dv[i] = (void *)DTrap;
    for (i = 0; i < 20; ++i) g_tv[i] = (void *)DTrap;
    g_dv[7] = DCaps, g_dv[20] = DMake, g_dv[50] = DSetRs, g_dv[51] = DGetRs, g_dv[60] = DGetTex, g_dv[61] = DSetTex, g_dv[62] = DGetTss, g_dv[63] = DSetTss, g_dv[72] = DUp, g_dv[76] = DSetVs, g_dv[79] = DConst, g_dv[88] = DSetVs;
    g_tv[2] = XRel, g_tv[16] = XLock, g_tv[17] = XUnlock;
    DEV = &g_dev;
    for (i = 0; i < 40; ++i) g_gameTex[i].vt = g_tv, g_gameTex[i].refs = 1000000;
    Jmp(0x421710, MCopy), Jmp(0x421730, MMul), Jmp(0x421B30, QAxis), Jmp(0x421A80, QRot);
    Jmp(0x5645D0, GameClut), Jmp(0x42ABA0, GameBind), Jmp(0x5771A6, GameRand), Jmp(0x4F86B0, Stick), Jmp(0x4F8700, Stick);
    memcpy(tr, (void *)0x564210, 5), g_tramp = (Flush_t)(void *)tr;
    { const DWORD rel = 0x564215 - ((DWORD)(ULONG_PTR)tr + 10); DWORD old; tr[5] = 0xE9, memcpy(tr + 6, &rel, 4), VirtualProtect(tr, 16, PAGE_EXECUTE_READWRITE, &old); }
    Jmp(0x564210, Flush);
    M(0x5D5248) = 60, M(0x5D524C) = 1920, M(0x5D5250) = 1080;
    GetModuleFileNameA(NULL, g_dirT, MAX_PATH), *strrchr(g_dirT, '\\') = 0, strcat_s(g_dirT, MAX_PATH, "\\hdpics_files"), CreateDirectoryA(g_dirT, NULL);
    sprintf_s(g_iniPath, sizeof g_iniPath, "%s\\t.ini", g_dirT), DeleteFileA(g_iniPath);
    sprintf_s(p, sizeof p, "%s\\manifest.tsv", g_dirT), DeleteFileA(p);
    MakePic(0, 512, 512, 0x11), MakePic(1, 256, 256, 0x22), MakePic(2, 512, 512, 0x33), MakePic(3, 512, 512, 0x44), MakePic(4, 512, 512, 0x55), MakePic(5, 512, 512, 0x66), MakePic(6, 512, 512, 0x77), MakePic(7, 512, 512, 0x99), MakePic(8, 64, 64, 0xAA);
    g_spr40Tramp = (Spr40_t)0x565840;

    // 1. nothing installed: the game's own, every row grey with its reason
    Spr(0, 0, 0, 512, 448, 0, 0, 512, 448, 0, 1);
    HdpInstall(), T(g_hdpMip, "the vertex shader's call is ours");
    T(!Once() && !g_hashes && strstr(g_last, "none installed"), "nothing installed");
    for (k = 0; k < 4; ++k) T(HdpWhy(k) && !strcmp(HdpWhy(k), OLW_HDPICTURES_GREY), "row %d is grey", k);
    g_step = 1, HdpIn0(NULL, 0), T(g_buzz == 1 && HdpGet(0) == 0, "a grey row does not turn"), g_step = -1;
    g_door = 1, Reload(), T(!HdpWhy(HDP_MENUS) && HdpWhy(HDP_MAPS), "the Options picture alone: Menu Backgrounds can be used"), g_door = 0, Reload();

    // 2. the files
    f = fopen(p, "wb"), fprintf(f, "format\t1\nkey\tname\tkind\tscale\tart_w\tcentre_x0\tcentre_w\trows\torig_w\torig_h\n");
    for (k = 0; k < 8; ++k) {
        static const char *const kind[8] = { "menu", "icon", "memo", "menu", "memo", "map", "map", "icon" };
        if (k == 1) fprintf(f, "%016I64x\tp%d\t%s\t4\t256\t0\t256\t256\t256\t256\n", kKeys[k], k, kind[k]), Dds(kKeys[k], 1024, 1024, HDP_DXT5, 0);
        else if (k == 6) fprintf(f, "%016I64x\tp%d\t%s\t4\t512\t0\t512\t512\t512\t512\n", kKeys[k], k, kind[k]), Dds(kKeys[k], 2048, 2048, HDP_DXT5, 0);
        else fprintf(f, "%016I64x\tp%d\t%s\t4\t1366\t427\t512\t448\t512\t512\n", kKeys[k], k, kind[k]), Dds(kKeys[k], 5464, 1792, HDP_DXT1, 0);
    }
    fclose(f), DeleteFileA((sprintf_s(b, sizeof b, "x"), sprintf_s(p, sizeof p, "%s\\%016I64x.dds", g_dirT, 0x88ULL), p));  // the last: listed, its file missing
    HdpScan(), T(g_hdpN == 8 && g_hdpHave[0] == 2 && g_hdpHave[1] == 2 && g_hdpHave[2] == 2 && g_hdpHave[3] == 1 && g_hdpSizeN == 2, "%s", g_last);
    for (k = 0; k < 4; ++k) T(!HdpWhy(k), "row %d", k);

    // 3. the same place, for both shapes, at three screens
    for (a = 0; a < 3; ++a) {
        static const int scr[3][2] = { { 1280, 720 }, { 1920, 1080 }, { 3840, 2160 } };
        M(0x5D524C) = scr[a][0], M(0x5D5250) = scr[a][1];
        Same("a full picture", 0, 0, 0, 512, 448, 0, 0, 512, 448, 0, 1);
        T(((Tex *)g_hdp[0].tex)->w == (a ? 5464 : 2732) && ((Tex *)g_hdp[0].tex)->levels == (a ? 10 : 9), "%dx%d: %d wide, %d levels", scr[a][0], scr[a][1], ((Tex *)g_hdp[0].tex)->w, ((Tex *)g_hdp[0].tex)->levels);
        Same("an icon", 1, 30, 400, 48, 48, 96, 48, 144, 96, 0, 1);
        Same("an icon at the sheet's corner", 1, 30, 400, 48, 48, 208, 208, 256, 256, 0, 1);
        Same("a door, turned and scaled", 6, 200, 200, 32, 32, 480, 0, 512, 32, .7f, .6f);
        Same("a map piece", 6, 100, 50, 130, 77, 3, 401, 133, 478, 0, 1);
    }
    {   // what the texture holds: every level from the one chosen, whole rows
        const Tex *t = g_hdp[0].tex;
        int l, x, y, wrong = 0;
        for (l = 0; l < t->levels; ++l) for (y = 0; y < (max(1, t->h >> l) + 3) / 4; ++y) for (x = 0; x < (max(1, t->w >> l) + 3) / 4; ++x) { const WORD *q = (const WORD *)(t->p[l] + y * ((max(1, t->w >> l) + 3) / 4 * 8 + 32) + x * 8); wrong += q[0] != l || q[1] != x || q[2] != y; }
        T(!wrong, "%d blocks from another place", wrong);
    }
    a = g_hashes, k = g_texMade, Spr(0, 0, 0, 512, 448, 0, 0, 512, 448, 0, 1);
    for (i = 0; i < 300; ++i) T(Once() == 1, "frame %u", i), Frame();
    T(g_hashes == a && g_texMade == k, "hashed and made once");

    // 4. not ours: a part below the rows, another picture, a small one, a file of the player's, a texture not made yet
    Spr(0, 0, 0, 32, 32, 0, 470, 32, 502, 0, 1), T(!Once(), "below the picture's rows");
    Spr(7, 0, 0, 512, 448, 0, 0, 512, 448, 0, 1), T(!Ready(), "a picture we have not"), a = g_hashes, Once(), T(a == g_hashes, "a stranger is hashed once");
    Spr(8, 0, 0, 64, 64, 0, 0, 64, 64, 0, 1), T(!Once() && a == g_hashes, "another size is not even hashed");
    Spr(0, 0, 0, 512, 448, 0, 0, 512, 448, 0, 1);
    for (k = 0; k < 2; ++k) g_custom[k] = 1, T(!Once(), "the player's own file (%d) goes first", k), g_custom[k] = 0;
    g_replaced = 1, T(!Once(), "a texture of the player's pack goes first"), g_replaced = 0, T(Once() == 1, "ours again");

    // 5. the rows: at once, kept in the ini, given back; the snapshot and its way back
    HdpSnapshot(), g_snapOn = 1, g_step = 1, HdpIn2(NULL, 0), g_step = -1;
    GetPrivateProfileStringA("HDPictures", "Menus", "", b, sizeof b, g_iniPath);
    T(HdpGet(HDP_MENUS) == 1 && !strcmp(b, "Original") && HdpChanged() && HdpRowChanged(2) && !HdpRowChanged(0), "Menu Backgrounds Original: %s", b);
    k = g_texLive, T(!Once(), "the game's picture at once"), Frame(), T(g_texLive == k - 1 && !g_hdp[0].tex, "given back at the frame's end: %d, %d", k, g_texLive);
    Spr(1, 30, 400, 48, 48, 96, 48, 144, 96, 0, 1), T(Once() == 2, "the icons stay HD");
    HdpDiscard(), T(HdpGet(HDP_MENUS) == 0 && !HdpChanged(), "No at the exit"), Spr(0, 0, 0, 512, 448, 0, 0, 512, 448, 0, 1), T(Ready() == 1, "HD again");
    WritePrivateProfileStringA("HDPictures", "Icons", "original", g_iniPath), WritePrivateProfileStringA("HDPictures", "Maps", "what", g_iniPath), HdpIniRead(1);
    T(HdpGet(3) == 1 && HdpGet(0) == 0 && g_odd == 1 && !HdpRowChanged(3), "the ini read again"), HdpSet(3, 0, 1, "test");
    T(HdpDesc2() >= 0 && !strcmp(g_words[HdpDesc2()], OLW_HDPICTURES_MENU_BACKGROUNDS_VD_HD), "the line under the row");
    g_lpTable[5] = g_row[5], g_lpCount[5] = 4; for (k = 0; k < 4; ++k) HdpFillRow(k, &g_row[5][7 * k], 0);
    T(!HdpLkGrey(5, 1) && !HdpLkGrey(5, 9) && !HdpLkGrey(LP_MAX, 0), "not grey");

    // 6. never black, never held up: the game's picture while it is read
    HdpFree(&g_hdp[0]), g_hold = CreateEventA(NULL, TRUE, FALSE, NULL);
    for (i = 0; i < 5; ++i) T(!Once() && g_d[0].s.tex[0] == g_pic[0].part.tex, "the game's while it is read"), Frame();
    HdpSet(2, 1, 0, "test"), Frame(), T(g_hdp[0].state == HDP_LOADING, "switched off during the read"), SetEvent(g_hold), WaitRead(), g_wartFrame |= 31, Frame();
    T(g_hdp[0].state == HDP_IDLE && !g_hdp[0].buf, "and dropped after it"), CloseHandle(g_hold), g_hold = NULL, HdpSet(2, 0, 0, "test");

    // 7. who stays: three menus and memos; 30 s
    for (k = 0; k < 4; ++k) { static const int s[4] = { 0, 2, 3, 4 }; Spr(s[k], 0, 0, 512, 448, 0, 0, 512, 448, 0, 1), T(Ready() == s[k] + 1, "picture %d", k), g_tick += 600; }
    T(!g_hdp[0].tex && g_hdp[2].tex && g_hdp[3].tex && g_hdp[4].tex, "the fourth puts out the first");
    for (i = 0; i < 40; ++i) for (k = 0; k < 4; ++k) { static const int s[4] = { 0, 2, 3, 4 }; Spr(s[k], 0, 0, 512, 448, 0, 0, 512, 448, 0, 1), Once(); if (k == 3) WaitRead(), Frame(); }
    a = g_texMade; for (i = 0; i < 20; ++i) for (k = 0; k < 4; ++k) { static const int s[4] = { 0, 2, 3, 4 }; Spr(s[k], 0, 0, 512, 448, 0, 0, 512, 448, 0, 1), Once(); if (k == 3) Frame(); }
    T(a == g_texMade, "four at once: no endless reading (%d made)", g_texMade - a);
    g_tick += 29000, g_wartFrame |= 31, Frame(), T(g_texLive > 0, "29 s"), g_tick += 2000, g_wartFrame |= 31, Frame(), T(!g_texLive, "31 s: all given back, %d left", g_texLive);

    // 8. another device, a device that cannot, broken files
    Spr(0, 0, 0, 512, 448, 0, 0, 512, 448, 0, 1), T(Ready() == 1, "again"), DEV = &g_dev2, T(Ready() == 1 && g_hdp[0].dev == &g_dev2 && g_texLive == 1, "another device"), DEV = &g_dev, T(Ready() == 1, "and back");
    Reload(), g_maxW = 4096, T(Ready() == 1 && ((Tex *)g_hdp[0].tex)->w == 2732, "a limit of 4096: the half size"), Reload(), g_maxW = 16384;
    HdpScan(), g_texCaps = 2, Falls("powers of two only", "powers of two"), g_texCaps = 0;
    Reload(), HdpScan(), g_failTex = 1, Falls("no texture", "made no 5464x1792 DXT1"), g_failTex = 0, g_tick += 11000, T(Ready() == 1, "tried again after 10 s");
    Reload(), HdpScan(), g_failLock = 3, Falls("no lock of the third level", "made no"), g_failLock = 0, T(!g_texLive, "nothing left");
    Reload(), HdpScan(), Dds(0x11, 5464, 1792, HDP_DXT1, 1), Falls("cut by a byte", "ends too early");
    Reload(), HdpScan(), Dds(0x11, 2732, 896, HDP_DXT1, 0), Falls("another size", "manifest");
    Reload(), HdpScan(), sprintf_s(p, sizeof p, "%s\\%016I64x.dds", g_dirT, 0x11ULL), f = fopen(p, "wb"), fclose(f), Falls("empty", "not a DDS");
    Reload(), HdpScan(), Dds(0x11, 5464, 1792, HDP_DXT1, 0), DeleteFileA(p), Falls("gone since the start", "cannot be opened"), Dds(0x11, 5464, 1792, HDP_DXT1, 0);

    // 9. Wide Art asks for the picture with its sides
    {
        WartOrig o = { (BYTE *)&g_pic[0], (BYTE *)&g_pic[0].part, g_pic[0].l0, 64, 512, 512, 0 }, q = { (BYTE *)&g_pic[6], (BYTE *)&g_pic[6].part, g_pic[6].l0, 64, 512, 512, 0 };
        WartInfo m;
        void *tex = NULL;
        int see = 7;
        Reload(), T(!HdpWide(&o, &m, &tex, &see), "not read yet: the 1x one"), WaitRead(), Frame();
        T(HdpWide(&o, &m, &tex, &see) && tex == g_hdp[0].tex && !see && m.key == 0x11 && m.artW == 1366 && m.x0 == 427 && m.rows == 448 && m.origH == 512 && !strcmp(m.name, "p0"), "the HD one");
        T(!HdpWide(&q, &m, &tex, &see) && !HdpWide(&q, &m, &tex, &see), "a picture without sides is not for Wide Art"), WaitRead();
        HdpSet(2, 1, 0, "test"), T(!HdpWide(&o, &m, &tex, &see), "Original: the 1x one"), HdpSet(2, 0, 0, "test");
    }

    // 10. the title's background: the game's own two layers of 64 cells
    {
        static DrawT s[2];
        int v, wrong = 0;
        ((void(__cdecl *)(void))0x5240B0)();
        Reload(), HdpScan();
        for (i = 0; i < 6; ++i) g_draws = g_ours = 0, g_s.rs[0] = 0x55, ((void(__cdecl *)(void *, void *))0x5240E0)(&g_pic[0], NULL), WaitRead(), Frame();
        { float u0 = 9e9f, u1 = -9e9f, v0 = 9e9f, v1 = -9e9f; for (v = 0; v < 384; ++v) u0 = min(u0, g_d[0].v[v][5]), u1 = max(u1, g_d[0].v[v][5]), v0 = min(v0, g_d[0].v[v][6]), v1 = max(v1, g_d[0].v[v][6]); printf("title: u %.2f .. %.2f, v %.2f .. %.2f (of 512)\n", u0 * 512, u1 * 512, v0 * 512, v1 * 512); }
        T(g_draws == 2 && g_ours == 2 && Ours() == 1, "the title in HD: %d draws, %d ours", g_draws, g_ours);
        T(g_d[0].s.tss[0][18] == 2 && !g_s.tss[0][18] && g_s.tex[0] == g_pic[0].part.tex && g_pic[0].w == 512 && g_pic[0].h == 512, "its filter, and all put back");
        memcpy(s, g_d, sizeof s), HdpSet(2, 1, 0, "test"), g_draws = g_ours = 0, ((void(__cdecl *)(void *, void *))0x5240E0)(&g_pic[0], NULL);
        T(g_draws == 2 && !g_ours && g_d[0].count == s[0].count, "the game's title");
        for (v = 0; v < 384; ++v) wrong += fabs(s[0].v[v][5] * 1366.0 - 427 - g_d[0].v[v][5] * 512.0) > .5 || fabs(s[0].v[v][6] * 448.0 - g_d[0].v[v][6] * 512.0) > .5;
        T(!wrong, "%d corners show another texel (half a texel is allowed; the picture itself moves with the clock)", wrong), HdpSet(2, 0, 0, "test");
    }

    // 10b. a fault half way through the swap (the width can be written, the height cannot): all of it is taken back
    {
        BYTE *const pg = VirtualAlloc(NULL, 8192, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        WORD *const hd = (WORD *)(pg + 4096 - 4);
        void *const stock = g_pic[0].part.tex;
        const int an = g_anoms;
        DWORD old;
        Spr(0, 0, 0, 512, 448, 0, 0, 512, 448, 0, 1), T(Ready() == 1, "HD");
        memcpy(hd, &g_pic[0], 8), VirtualProtect(pg + 4096, 4096, PAGE_READONLY, &old), *(void **)(g_o + 0x18) = hd, g_hdrAt = hd;
        g_draws = 0, HdpSpriteDraw(g_o, 2, 0x51E200);
        T(g_draws == 1 && g_hdpDead && g_anoms == an + 1, "the fault is seen: %d draws, dead %d, %d reports", g_draws, g_hdpDead, g_anoms - an);
        T(g_pic[0].part.tex == stock && hd[0] == g_pic[0].w && hd[2] == g_pic[0].h && *(int *)(g_o + 0x40) == 0 && *(int *)(g_o + 0x48) == 512, "the picture, its size and the sprite as before");
        T(g_d[0].s.tex[0] == stock, "the game's own picture is drawn");
        VirtualFree(pg, 0, MEM_RELEASE), g_hdrAt = NULL, g_anoms = 0, Reload();
    }
    // 11. a fault while we look: the game's for the rest of the start
    Spr(0, 0, 0, 512, 448, 0, 0, 512, 448, 0, 1), T(Ready() == 1, "HD"), g_origFault = 1, T(!Once() && g_anoms == 1 && g_hdpDead, "a fault"), g_origFault = 0, T(!Once() && HdpWhy(0), "the game's from now on, the rows grey");
    Reload();
    for (k = 0; k < 8; ++k) sprintf_s(p, sizeof p, "%s\\%016I64x.dds", g_dirT, kKeys[k]), DeleteFileA(p);
    sprintf_s(p, sizeof p, "%s\\manifest.tsv", g_dirT), DeleteFileA(p), DeleteFileA(g_iniPath), RemoveDirectoryA(g_dirT);
    printf("%s: hdpics_host_test: %d checks, %d failed\n", bad ? "FAIL" : "ok", n, bad);
    return bad != 0;
}
