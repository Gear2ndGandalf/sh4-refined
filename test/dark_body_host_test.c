// v3.91 BODY: native test of src\dark_body.inc (test\build_dark_body_host_test.cmd): the game's OWN figure draw (the stock exe's sections at their
// own addresses: ModelDraw 0x55C650, the light table, the draw module with its choice of lights, the part lists, the shaders' constants) draws a
// real figure of the game's data (Walter: he has parts of all four kinds, a self-lit one too) with our calls in it, on a Direct3D 8 stand-in
// that writes every call down and runs the vertex shaders. Linked at 0x10000 with a 20 MB block for the game, as dark_host_test.
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#pragma bss_seg(".zgame")
__declspec(align(4096)) static BYTE g_arena[0x1400000];
#pragma bss_seg()
#define M(a) (*(volatile DWORD *)(ULONG_PTR)(a))
#define MF(a) ((float *)(ULONG_PTR)(a))
static int bad, n, g_anoms;
static char g_last[700], g_lastV[700];
static void Log(const char *f, ...) { va_list a; va_start(a, f), _vsnprintf_s(g_last, sizeof g_last, _TRUNCATE, f, a), va_end(a); }
static void LogV(const char *f, ...) { va_list a; va_start(a, f), _vsnprintf_s(g_lastV, sizeof g_lastV, _TRUNCATE, f, a), va_end(a); }
static void LogAnomaly(const char *w, const char *f, ...) { va_list a; (void)w; ++g_anoms; va_start(a, f), _vsnprintf_s(g_last, sizeof g_last, _TRUNCATE, f, a), va_end(a); }
static int LogQuota(volatile LONG *q, LONG max) { return InterlockedIncrement(q) <= max * 50; }
static void Chk(int ok, int line, const char *what, const char *f, ...)
{
    va_list a;
    ++n;
    if (ok || ++bad >= 40) return;
    printf("FAIL line %d: %s: ", line, what);
    va_start(a, f), vprintf(f, a), va_end(a), printf("   (last log: %s)\n", g_last);
}
#define T(c, ...) Chk((c) != 0, __LINE__, #c, __VA_ARGS__)

// ---- what the mod gives dark.inc and dark_body.inc
#define DEV (*(void **)0x6E7D94)
#define VT(o, i) ((*(void ***)(o))[i])
typedef struct { DWORD va; BYTE stock[32]; int len; const char *md5; } Site;
static int SiteOk(const Site *s) { return !memcmp((const void *)(ULONG_PTR)s->va, s->stock, s->len); }
static DWORD g_failPoke;
static int Poke(DWORD va, const void *b, int len) { if (va == g_failPoke) return 0; memcpy((void *)(ULONG_PTR)va, b, len); FlushInstructionCache(GetCurrentProcess(), (void *)(ULONG_PTR)va, len); return 1; }
static int PokeBranch(DWORD va, BYTE op, const void *to, int len) { BYTE b[6]; const DWORD rel = (DWORD)(ULONG_PTR)to - (va + 5); b[0] = op, memcpy(b + 1, &rel, 4), b[5] = 0x90; return Poke(va, b, len); }
#include "../src/post_sim.h"
#include "../src/fq_sim.h"
#include "../src/ol_words.h"
static volatile LONG g_fxFrame = 5, g_gvGlow, g_thMode;
static void(__cdecl *volatile g_fxDipOvr)(void *dev);
static int g_play = 1, g_filter, g_cutOff, g_mfOpen, g_ppResetHook = 1, g_ppOn = 1;
static float g_secs = 10.0f;
static char g_iniPath[8] = "x", g_ini[32];
static int FxGameplay(void) { return g_play; }
static int FxCutOff(void) { return g_cutOff; }
static int PpFilterNow(void) { return g_filter; }
static int MfOpen(void) { return g_mfOpen; }
static DWORD MfCbAddr(void) { return 0x1234; }
static DWORD DcAskFrameAddr(void) { return 0x5678; }
static float FxSecs(void) { return g_secs; }
static void FxrDarkShow(int v) { (void)v; }
static DWORD IniGet(const char *s, const char *k, const char *d, char *o, DWORD c, const char *p) { (void)s, (void)p, (void)d; strcpy_s(o, c, strcmp(k, "DarkLevel") ? "" : g_ini); return (DWORD)strlen(o); }
#undef GetPrivateProfileStringA
#define GetPrivateProfileStringA IniGet
#include "../src/dark.inc"
#include "../src/dark_body.inc"
static DsCarry g_lantern;
static int g_marks, g_marksOff;  // v3.93.1 BODY: lantern.inc's part: here only counted
static int LanWho(const BYTE *m) { (void)m; return 0; }
static void LanMark(int spared) { g_marks += spared; }
static void StwFigBefore(const BYTE *m) { (void)m; }  // v3.95.1 WALL2: walls_fig.inc
static void StwFigAfter(void) {}
static void LanMarkEnd(void) { ++g_marksOff; }
static void LanMarkShade(const BYTE *m) { (void)m; }  // v3.99.0 SHADE2
static void LanSeen(const BYTE *m) { (void)m; }  // v3.95.1 FRONT
static void LanFrame(void) { g_drkCarry = g_lantern; }

// ---- the device
typedef struct { int m; DWORD a[4]; } Call;
static Call g_call[30000], g_ref[30000];
static int g_calls, g_refN;
typedef struct Buf { void **vt; BYTE *p; UINT size; } Buf;
static Buf g_buf[4000];
static int g_bufN, g_made;
static void *g_devVt[100], *g_bufVt[20];
static struct { void **vt; } g_devObj;
static const DWORD *g_code[400];
static DWORD g_vs, g_tf;
static float g_c[96][4];
typedef struct { DWORD vs, tf, pos; int mode, at, nv; } Draw;
static Draw g_draw[600], g_refDraw[600];
static int g_draws, g_refDraws, g_outN;
#define OUT_MAX 60000
static float g_out[OUT_MAX][4], g_refOut[OUT_MAX][4], g_tmp[OUT_MAX][4];
static Buf *g_vb;
static DWORD Sum(DWORD h, const void *p, size_t l) { const BYTE *b = (const BYTE *)p; while (l--) h = (h ^ *b++) * 16777619u; return h; }
static void Put(int m, DWORD a, DWORD b, DWORD c, DWORD d) { Call *k = &g_call[g_calls < 29999 ? g_calls++ : 29999]; k->m = m, k->a[0] = a, k->a[1] = b, k->a[2] = c, k->a[3] = d; }
#include <intrin.h>
static HRESULT __stdcall DTrap(void *d) { (void)d; printf("FAIL: a device method the test does not know, called before %p\n", _ReturnAddress()); exit(2); }
static HRESULT __stdcall DCoop(void *d) { (void)d; return 0; }
static HRESULT __stdcall D3(void *d, DWORD s, DWORD v) { (void)d; Put(50, s, v, 0, 0); if (s == 60) g_tf = v; return 0; }
static HRESULT __stdcall DTss(void *d, DWORD s, DWORD t, DWORD v) { (void)d; Put(63, s, t, v, 0); return 0; }
static HRESULT __stdcall DTex(void *d, DWORD s, void *t) { (void)d; Put(61, s, (DWORD)(ULONG_PTR)t, 0, 0); return 0; }
static HRESULT __stdcall DStream(void *d, DWORD s, Buf *b, DWORD st) { (void)d; Put(83, s, (DWORD)(ULONG_PTR)b, st, 0); if (!s) g_vb = b; return 0; }
static HRESULT __stdcall DIdx(void *d, Buf *b, DWORD base) { (void)d; Put(85, (DWORD)(ULONG_PTR)b, base, 0, 0); return 0; }
static HRESULT __stdcall DVs(void *d, DWORD h) { (void)d; Put(76, h, 0, 0, 0); g_vs = h; return 0; }
static HRESULT __stdcall DPs(void *d, DWORD h) { (void)d; Put(88, h, 0, 0, 0); return 0; }
static HRESULT __stdcall DGetVs(void *d, DWORD *h) { (void)d; *h = g_vs; return 0; }
static HRESULT __stdcall DMakeVs(void *d, const DWORD *decl, const DWORD *code, DWORD *h, DWORD use) { (void)d, (void)decl, (void)use; g_code[g_made] = code, *h = 100 + (DWORD)g_made++; return 0; }
static HRESULT __stdcall DVsc(void *d, DWORD r, const float *f, DWORD c) { (void)d; Put(79, r, c, Sum(2166136261u, f, 16 * c), 0); T(r + c <= 96, "constants"); memcpy(g_c[r], f, 16 * c); return 0; }
static HRESULT __stdcall DMakeVb(void *d, UINT size, DWORD u, DWORD fvf, DWORD pool, Buf **o) { (void)d, (void)u, (void)fvf, (void)pool; g_buf[g_bufN].vt = g_bufVt, g_buf[g_bufN].size = size, g_buf[g_bufN].p = (BYTE *)malloc(size), *o = &g_buf[g_bufN++]; return 0; }
static HRESULT __stdcall BLock(Buf *b, UINT o, UINT s, BYTE **p, DWORD f) { (void)s, (void)f; *p = b->p + o; return 0; }
static HRESULT __stdcall BUnlock(Buf *b) { (void)b; return 0; }

// vs.1.1 with what the figures' shaders use on top of dark_vs11.h's: a0, the matrix macros. 0 = an instruction we do not know
static int Skin(const unsigned *p, const float in[5][4], float pos[4], float d0[4])
{
    float r[12][4] = { 0 }, x[4][4] = { 0 };  // x: oPos, oD0, others
    int a0 = 0;
    if (*p++ != 0xFFFE0101u) return 0;
    for (; *p != 0xFFFFu;) {
        const unsigned op = *p & 0xFFFFu, d = p[1], dt = d >> 28 & 7, dn = d & 0x1FFF;
        const int ns = op == 4 ? 3 : op == 1 || op == 6 || op == 7 ? 1 : 2;
        float s[3][4], v[4] = { 0 }, *w;
        int i, c, k;
        if (op == 0xFFFEu) { p += 1 + (*p >> 16 & 0x7FFF); continue; }
        for (i = 0; i < ns; ++i) {
            const unsigned t = p[2 + i], ty = t >> 28 & 7, nr = (t & 0x7FF) + (t & 0x2000 ? (unsigned)a0 : 0u);
            const float *f = ty == 0 && nr < 12 ? r[nr] : ty == 1 && nr < 5 ? in[nr] : ty == 2 && nr < 96 ? g_c[nr] : NULL;
            if (!f) return 0;
            for (c = 0; c < 4; ++c) s[i][c] = f[t >> 16 >> (2 * c) & 3] * ((t >> 24 & 15) == 1 ? -1.0f : 1.0f);
            if (i == 1 && op >= 20 && op <= 23) {
                const int rows = op == 20 || op == 22 ? 4 : 3, cols = op == 20 || op == 21 ? 4 : 3;
                if (ty != 2 || nr + rows > 96) return 0;
                for (c = 0; c < rows; ++c) for (k = 0; k < cols; ++k) v[c] += s[0][k] * g_c[nr + c][k];
            }
        }
        if (dt == 3) { a0 = (int)floorf(s[0][0]), p += 2 + ns; continue; }
        for (c = 0; c < 4; ++c) switch (op) {
            case 1: v[c] = s[0][c]; break;
            case 2: v[c] = s[0][c] + s[1][c]; break;
            case 4: v[c] = s[0][c] * s[1][c] + s[2][c]; break;
            case 5: v[c] = s[0][c] * s[1][c]; break;
            case 6: v[c] = s[0][3] != 0.0f ? 1.0f / s[0][3] : 1e30f; break;
            case 7: v[c] = s[0][3] != 0.0f ? 1.0f / sqrtf(fabsf(s[0][3])) : 1e30f; break;
            case 8: v[c] = s[0][0] * s[1][0] + s[0][1] * s[1][1] + s[0][2] * s[1][2]; break;
            case 9: v[c] = s[0][0] * s[1][0] + s[0][1] * s[1][1] + s[0][2] * s[1][2] + s[0][3] * s[1][3]; break;
            case 10: v[c] = s[0][c] < s[1][c] ? s[0][c] : s[1][c]; break;
            case 11: v[c] = s[0][c] >= s[1][c] ? s[0][c] : s[1][c]; break;
            case 20: case 21: case 22: case 23: break;
            default: return 0;
        }
        w = dt == 0 && dn < 12 ? r[dn] : dt == 4 && dn == 0 ? x[0] : dt == 5 && dn == 0 ? x[1] : dt == 4 || dt == 6 || dt == 5 ? x[2] : NULL;
        if (!w) return 0;
        for (c = 0; c < 4; ++c) if (d >> 16 >> c & 1) w[c] = v[c];
        p += 2 + ns;
    }
    memcpy(pos, x[0], 16), memcpy(d0, x[1], 16);
    return 1;
}
static int g_mode;  // the kind of the part that is being drawn (from the shader's group)
static int ModeOf(DWORD h) { static const DWORD at[4] = { 0x5EBBF0, 0x5F0640, 0x5F5410, 0x5FA1E0 }; int m, i; for (m = 0; m < 4; ++m) for (i = 0; i < 20; ++i) if (M(at[m] + 16 * i) == h && (m || i < 4)) return m + 1; for (i = 0; i < 20; ++i) if (M(0x5FF0A0 + 16 * i) == h) return 5; return 0; }
static void Shade(const BYTE *v, UINT nv, UINT st)
{
    Draw *w = &g_draw[g_draws < 599 ? g_draws++ : 599];
    UINT i;
    w->vs = g_vs, w->mode = ModeOf(g_vs), w->tf = g_tf, w->at = g_outN, w->nv = (int)nv, w->pos = 2166136261u;
    for (i = 0; i < nv; ++i, v += st) {
        const float *f = (const float *)v;
        const float in[5][4] = { { f[0], f[1], f[2], 1 }, { f[3], f[4], f[5], 1 }, { f[6], f[7], 0, 1 }, { f[8], f[9], f[10], f[11] }, { f[12], f[13], f[14], f[15] } };
        float pos[4], d0[4];
        if (!Skin((const unsigned *)g_code[g_vs - 100], in, pos, d0)) { T(0, "the shader ran wrong"); return; }
        w->pos = Sum(w->pos, pos, 16);
        if (g_outN < OUT_MAX) memcpy(g_out[g_outN++], d0, 16);
    }
}
static HRESULT __stdcall DDip(void *d, DWORD prim, UINT mn, UINT nv, UINT st, UINT cnt) { (void)d; Put(71, prim, mn, nv, cnt); (void)st; Shade(g_vb->p, nv, 64); return 0; }
static HRESULT __stdcall DDipUp(void *d, DWORD prim, UINT mn, UINT nv, UINT cnt, const void *idx, DWORD fmt, const void *v, UINT st) { (void)d, (void)idx, (void)fmt; Put(73, prim, mn, nv, cnt); Shade((const BYTE *)v, nv, st); return 0; }

// ---- the game
static BYTE *Load(const char *f, unsigned *len)
{
    FILE *h = fopen(f, "rb");
    BYTE *p;
    long l;
    if (!h) return NULL;
    fseek(h, 0, SEEK_END), l = ftell(h), fseek(h, 0, SEEK_SET), p = (BYTE *)_aligned_malloc((size_t)l + 64, 64);
    if (fread(p, 1, (size_t)l, h) != (size_t)l) l = 0;
    fclose(h), *len = (unsigned)l;
    return p;
}
static LONG WINAPI Crash(EXCEPTION_POINTERS *e)
{
    const CONTEXT *c = e->ContextRecord;
    printf("FAIL: fault %08lX at %08lX (eax %08lX ecx %08lX edx %08lX esi %08lX edi %08lX)\n", e->ExceptionRecord->ExceptionCode, c->Eip, c->Eax, c->Ecx, c->Edx, c->Esi, c->Edi);
    fflush(stdout);
    ExitProcess(3);
}
typedef struct { __declspec(align(16)) BYTE m[0x100]; } Fig;
static __declspec(align(16)) Fig g_fig, g_weapon;
static BYTE *g_file, *g_data;
static __declspec(align(16)) float g_mtx[200][16], g_pair[200][16], g_morph[64], g_bank[64];
static void Place(Fig *f, float x, float y, float z)
{
    const int nb = DsI(g_data + 12), np = DsI(g_data + 20);
    int i, a, b, k;
    memcpy(g_mtx, g_data + DsI(g_data + 8), 64 * (size_t)nb);
    for (i = 0; i < nb; ++i) g_mtx[i][12] += x, g_mtx[i][13] += y, g_mtx[i][14] += z;
    for (i = 0; i < np; ++i) {
        const float *s = (const float *)(g_data + DsI(g_data + 28)) + 16 * i, *w = g_mtx[(g_data + DsI(g_data + 24))[2 * i + 1]];
        for (a = 0; a < 4; ++a) for (b = 0; b < 4; ++b) for (g_pair[i][4 * a + b] = 0, k = 0; k < 4; ++k) g_pair[i][4 * a + b] += s[4 * a + k] * w[4 * k + b];
    }
    memset(f, 0, sizeof *f);
    *(float *)(f->m + 0x40) = x, *(float *)(f->m + 0x44) = y, *(float *)(f->m + 0x48) = z, *(float *)(f->m + 0x4C) = 1, f->m[0x5E] = 0x18;
    *(void **)(f->m + 0xB4) = g_data, *(void **)(f->m + 0xB8) = g_bank, *(void **)(f->m + 0xC0) = g_mtx, *(void **)(f->m + 0xC4) = g_pair, *(void **)(f->m + 0xC8) = g_morph;
    M(0x12E4170) = (DWORD)(ULONG_PTR)g_bank;
}
static void Fig1(Fig *f) { ((void(__cdecl *)(void *))0x55C650)(f->m); }
static void Frame(Fig *f) { ++g_fxFrame, g_secs += 1.0f / 30, g_calls = g_draws = g_outN = 0; Fig1(f); }
static void Ref(void) { g_refN = g_calls, memcpy(g_ref, g_call, sizeof g_ref), g_refDraws = g_draws, memcpy(g_refDraw, g_draw, sizeof g_draw), memcpy(g_refOut, g_out, sizeof g_out); }
static int Same(void) { return g_calls == g_refN && !memcmp(g_call, g_ref, sizeof(Call) * (size_t)g_refN) && g_draws == g_refDraws && !memcmp(g_out, g_refOut, 16 * (size_t)g_outN); }
static void Set(const char *w) { int i; strcpy(g_ini, w), DrkReadIni(0); for (i = 0; i < 3; ++i) g_secs += .6f, ++g_fxFrame, DrkPicture(); }
static int Slots(void) { int i, k = 0; for (i = 0; i < 8; ++i) k += M(0xF8D620 + 16 * i) == 1; for (i = 8; i < 16; ++i) T(!M(0xF3DA20 + 0xA0 * i), "a light of ours is left in the draw module"); return k; }
static float LampRgb(int i) { return MF(0xF3DA80 + 0xA0 * M(0xF8D618 + 16 * M(0x12E4280 + 0xC0 * i + 0xB0)))[0]; }
static BYTE *Lamp(int i, float x, float y, float z, float c, float range)
{
    float *s = MF(0x12E4280 + 0xC0 * i);
    if ((int)M(0x12E4280 + 0xC0 * i + 0xB0) >= 0) ((void(__cdecl *)(int))0x42A800)((int)M(0x12E4280 + 0xC0 * i + 0xB0));  // (as the game takes a light away)
    s[0] = c, s[1] = c * .8f, s[2] = c * .6f, s[3] = 1, s[8] = x, s[9] = y, s[10] = z, s[11] = 1, *(int *)(s + 12) = 3, s[13] = range * .2f, s[14] = range, M(0x12E4280 + 0xC0 * i + 0xB0) = 0xFFFFFFFF, ((BYTE *)s)[0xB8] = c > 0, ((BYTE *)s)[0xBA] = 1;
    return (BYTE *)s;
}
static void Candle(int on, float x, float y, float z) { BYTE *e = (BYTE *)0x10A28E0; *(int *)e = on ? 2 : 0, *(float *)(e + 16) = x, *(float *)(e + 20) = y, *(float *)(e + 24) = z, M(0x10A1EB4) = on ? 1 : 0; }
static double Mean(int ch) { double s = 0; int k, i, c = 0; for (k = 0; k < g_draws; ++k) if (g_draw[k].mode >= 2) for (i = 0; i < g_draw[k].nv; ++i, ++c) s += g_out[g_draw[k].at + i][ch]; return c ? s / c : 0; }
// v3.91.3 FILL: the light from the lantern itself without what comes from all sides alike: every part less its darkest vertex. And the darkest places: the side away
// from it (the mean of the darkest vertex of each part)
static double Aimed(int back) { double s = 0; int k, i, c = 0; for (k = 0; k < g_draws; ++k) if (g_draw[k].mode >= 2) { const float (*const o)[4] = (const float (*)[4])g_out + g_draw[k].at; float m = 9; for (i = 0; i < g_draw[k].nv; ++i) if (o[i][0] < m) m = o[i][0]; if (back) s += m, ++c; else for (i = 0; i < g_draw[k].nv; ++i, ++c) s += o[i][0] - m; } return c ? s / c : 0; }
static double Most(void) { double s = 0; int k, i, c; for (k = 0; k < g_draws; ++k) for (i = 0; i < g_draw[k].nv; ++i) for (c = 0; c < 3; ++c) if (g_out[g_draw[k].at + i][c] > s) s = g_out[g_draw[k].at + i][c]; return s; }
// every vertex: this picture = the game's x f (self-lit parts x shine)
static void Scaled(float f, float shine, int line, const char *what)
{
    int k, i, c;
    float worst = 0;
    Chk(g_draws == g_refDraws, line, what, "%d draws, the game's %d", g_draws, g_refDraws);
    for (k = 0; k < g_draws; ++k) {
        const float w = g_draw[k].mode == 1 ? shine : f;
        Chk(g_draw[k].pos == g_refDraw[k].pos, line, what, "draw %d: the place is the game's", k);
        for (i = 0; i < g_draw[k].nv; ++i) for (c = 0; c < 3; ++c) { const float e = fabsf(g_out[g_draw[k].at + i][c] - g_refOut[g_draw[k].at + i][c] * w); if (!(e <= worst)) worst = e; }
        for (c = 0; g_draw[k].mode == 4 && c < 3; ++c) { const int a = g_draw[k].tf >> 8 * c & 255, b = g_refDraw[k].tf >> 8 * c & 255; Chk(abs(a - (int)(b * shine)) <= 1, line, what, "draw %d: the round highlight %d of %d", k, a, b); }
        if (g_draw[k].mode == 3) for (i = 0; i < g_draw[k].nv; ++i) { const float e = fabsf(g_out[g_draw[k].at + i][3] - g_refOut[g_draw[k].at + i][3] * shine); if (e > 1e-3f) { Chk(0, line, what, "draw %d: the highlight in the alpha %f of %f", k, g_out[g_draw[k].at + i][3], g_refOut[g_draw[k].at + i][3]); break; } }
    }
    Chk(worst < 2e-3f, line, what, "off by %f", worst);
}
#define SCALED(f, s, w) Scaled(f, s, __LINE__, w)

// a model as the game makes it (its own ModelCreate), drawn by the game's own draw of the things that lie in a room (EventObjectDraw)
static __declspec(align(16)) Fig g_thing;
static __declspec(align(16)) BYTE g_task[0x430], g_obj[0x50], g_rec[0x40];
static void Make(BYTE *file, float x, float y, float z)
{
    static __declspec(align(16)) float at[4];
    int k, j;
    *(int *)(file + 0x60) = 0, *(int *)(file + 0x44) = 0;  // no view cull, no morph
    for (k = 0; k < 2; ++k) { BYTE *q = file + DsI(file + 0x24 + 8 * k); for (j = DsI(file + 0x20 + 8 * k); j > 0; --j, q += DsI(q)) *(int *)(q + 0x14) = 0; }
    ((void(__cdecl *)(void *, void *, void *))0x55CA00)(g_thing.m, file, g_bank);
    at[0] = x, at[1] = y, at[2] = z, at[3] = 1, ((void(__cdecl *)(void *, float *))0x55C360)(g_thing.m, at);
    memset(g_task, 0, sizeof g_task), memset(g_obj, 0, sizeof g_obj), memset(g_rec, 0, sizeof g_rec);
    *(WORD *)(g_rec + 6) = 4, g_rec[0xC] = 1, *(void **)(g_task + 0x41C) = g_rec, *(void **)(g_task + 0x408) = g_obj;  // an item's record, enabled
    *(void **)(g_obj + 0x40) = g_thing.m, *(short *)(g_obj + 0x22) = 1;
}
static void FrameObj(void) { ++g_fxFrame, g_secs += 1.0f / 30, g_calls = g_draws = g_outN = 0, M(0x12E4170) = (DWORD)(ULONG_PTR)g_bank; ((void(__cdecl *)(void *))0x4CF350)(g_task); }
static int g_peDraws;
static void __cdecl PeDraw(void *data) { ++g_peDraws, ((void(__cdecl *)(void *))0x429FA0)(data); }
int main(void)
{
    unsigned len, i;
    int k, have[6] = { 0 };
    double a, b, c, d, e;
    BYTE *exe = Load("sh4.exe", &len), before[4][6];
    DWORD fileSum;
    if ((ULONG_PTR)g_arena > 0x400000 || (ULONG_PTR)g_arena + sizeof g_arena < 0x13E0000) { printf("FAIL: the block for the game lies at %p\n", (void *)g_arena); return 1; }
    g_arena[0] = 1;
    SetUnhandledExceptionFilter(Crash);
    if (!exe) { printf("FAIL: the stock exe is not there\n"); return 1; }
    {
        const unsigned pe = *(unsigned *)(exe + 0x3C), ns = *(unsigned short *)(exe + pe + 6), oh = *(unsigned short *)(exe + pe + 20);
        for (i = 0; i < ns; ++i) {
            const unsigned *s = (const unsigned *)(exe + pe + 24 + oh + 40 * i + 8);
            memcpy((void *)(ULONG_PTR)(0x400000 + s[1]), exe + s[3], s[2] < s[0] || !s[0] ? s[2] : s[0]);
        }
    }
    memcpy((void *)0x416B80, "\xC2\x08\x00", 3);  // the game's book of its buffers (a C++ map)
    *(BYTE *)0x428430 = 0xC3, *(BYTE *)0x42B1D0 = 0xC3;  // the choice of textures (they need a whole running game)
    ((void(__cdecl *)(void))0x402400)(), ((void(__cdecl *)(void))0x575B40)();
    for (i = 0; i < 100; ++i) g_devVt[i] = (void *)DTrap;
    for (i = 0; i < 20; ++i) g_bufVt[i] = (void *)DTrap;
    g_devVt[3] = DCoop, g_devVt[23] = DMakeVb, g_devVt[24] = DMakeVb, g_devVt[50] = D3, g_devVt[61] = DTex, g_devVt[63] = DTss, g_devVt[71] = DDip, g_devVt[73] = DDipUp, g_devVt[75] = DMakeVs;
    g_devVt[76] = DVs, g_devVt[77] = DGetVs, g_devVt[79] = DVsc, g_devVt[83] = DStream, g_devVt[85] = DIdx, g_devVt[88] = DPs;
    g_bufVt[11] = BLock, g_bufVt[12] = BUnlock, g_devObj.vt = g_devVt, DEV = &g_devObj;
    ((void(__cdecl *)(void))0x4050D0)();  // the game makes its shaders
    ((void(__cdecl *)(void))0x429800)(), ((void(__cdecl *)(void))0x427DF0)(), ((void(__cdecl *)(void))0x4287D0)(), ((void(__cdecl *)(void))0x42A240)();
    for (i = 0; i < 4; ++i) MF(0xF8D590)[5 * i] = 1, MF(0xF8D510)[5 * i] = 1;  // the camera: none (the world as it is)
    memset(g_c[1], 0, 16), g_c[1][0] = g_c[1][1] = g_c[1][2] = g_c[1][3] = 1;     // c1 as 0x40525A leaves it
    T(MF(0x5FF24C)[0] == 1 && MF(0x5FF24C)[3] == 1, "c1's own value in the exe");
    ((void(__cdecl *)(void))0x55CCB0)(), ((void(__cdecl *)(void))0x55C0E0)();     // the light table empty, the three fixed lights
    for (i = 0; i < 32; ++i) M(0x12E7430 + 4 * i) = i;
    for (i = 0; i < 3; ++i) T(((int(__cdecl *)(void *))0x42A280)((void *)(ULONG_PTR)(0x12E4180u + 0x50u * i)) == (int)i, "directions and highlight in the draw module (as the camera light)");
    M(0x12E7390) = 0xFF;                                                             // (no camera light of the table)
    MF(0x13D6224)[0] = .30f, MF(0x13D6224)[1] = .28f, MF(0x13D6224)[2] = .35f, MF(0x13D6224)[3] = 1;
    g_file = Load("data\\enemy_killer.bin", &len);
    if (!g_file) { printf("FAIL: the game's enemy_killer.bin is not there\n"); return 1; }
    g_data = g_file + 0x5AF80;
    T(M(g_data) == 0xFFFF0003, "Walter's model");
    *(int *)(g_data + 0x60) = 0, *(int *)(g_data + 0x44) = 0;  // no view cull, no face morph
    for (k = 0; k < 2; ++k) { BYTE *p = g_data + DsI(g_data + 0x24 + 8 * k); int j; for (j = DsI(g_data + 0x20 + 8 * k); j > 0; --j, p += DsI(p)) *(int *)(p + 0x14) = 0; }
    M(0xFD5A90) = 5, M(0xFD5A94) = 1, M(0xFD5C20) = 0, M(0xFD6C78) = 1;  // (the room is drawn)
    Place(&g_fig, 0, 0, 0);
    for (i = 0; i < 4; ++i) memcpy(before[i], (void *)(ULONG_PTR)kDrbCall[i].va, 6);

    // 1. the game's own picture; then our calls, Off: the same calls
    Frame(&g_fig), Frame(&g_fig), Ref();
    for (k = 0; k < g_draws; ++k) ++have[g_draw[k].mode];
    T(g_draws >= 80 && have[1] && have[2] && have[3] && have[4] && Most() > .3, "Walter is drawn: %d draws, self-lit %d, plain %d, highlight %d, round highlight %d; brightest %f", g_draws, have[1], have[2], have[3], have[4], Most());
    printf("  %d draws, %d vertices; self-lit %d, plain %d, highlight %d, round highlight %d\n", g_draws, g_outN, have[1], have[2], have[3], have[4]);
    M(0x55C7C9) ^= 0xFF00, DrbInstall();
    for (i = 0; i < 4; ++i) T(i == 1 || !memcmp(before[i], (void *)(ULONG_PTR)kDrbCall[i].va, 6), "foreign bytes: nothing written (%u)", i);
    T(!g_drbIn && g_anoms == 1, "... and said"), M(0x55C7C9) ^= 0xFF00;
    g_failPoke = 0x429553, DrbInstall(), g_failPoke = 0;
    for (i = 0; i < 4; ++i) T(!memcmp(before[i], (void *)(ULONG_PTR)kDrbCall[i].va, 6), "one place cannot be written: all or nothing (%u)", i);
    T(!g_drbIn && g_anoms == 2, "... and said"), g_drbFault = 0;
    DrbInstall(), g_ini[0] = 0, DrkInstall();
    T(g_drbIn && memcmp(before[0], (void *)0x55C7BB, 6), "in: %s", g_last);
    T(!memcmp((void *)0x55C7C1, "\xE8\xDA\xD7\xEC\xFF", 5), "the draw's own call is the game's (Playable Eileen asks for these bytes)");
    fileSum = Sum(1, g_data, 0x9D000);
    Frame(&g_fig), T(Same(), "Off: every call the game's");

    // 2. the steps, away from every light: ambient, directions, highlight and self-lit parts sink alike; nothing stays behind
    {
        static const struct { const char *w; float f; } s[4] = { { "Low", .60f }, { "Medium", .32f }, { "High", .14f }, { "Ultra", .03f } };
        for (i = 0; i < 4; ++i) Set(s[i].w), Frame(&g_fig), SCALED(s[i].f, s[i].f, s[i].w);
        T(MF(0xF4E6D0)[0] == .30f && Slots() == 3 && g_c[1][0] == 1 && g_c[1][3] == 1 && Sum(1, g_data, 0x9D000) == fileSum, "ambient, draw module, c1 and the model are as they were");
        DrkTake(DS_PITCH, 0);
        for (i = 0; i < 40; ++i) g_secs += .1f, ++g_fxFrame, DrkPicture();
        Frame(&g_fig), T(g_drkNow.pitch == 1 && Most() == 0, "Pitch Black: nothing at all: %f", Most());
        for (k = 0; k < g_draws; ++k) T(g_draw[k].mode != 4 || !(g_draw[k].tf & 0xFFFFFF), "no round highlight either");
    }
    // 3. a room lamp: its pool lifts the figure, its point light is the game's at Low .. Ultra and goes at Pitch Black
#define STEP(l) (DrkTake(l, 0), g_secs += 1, ++g_fxFrame, DrkPicture(), g_secs += 1, ++g_fxFrame, DrkPicture())
    Lamp(0, 150, -300, 60, .8f, 900);
    STEP(DS_OFF), Frame(&g_fig), T(Slots() == 4, "one lamp in the draw module"), Ref(), a = Mean(0);
    STEP(DS_ULTRA), Frame(&g_fig), b = Mean(0);
    T(b > .1 && b < a, "Ultra beside a lamp: lit by it: %f, the game %f", b, a);
    T(g_drb.f > .2f && g_drb.f <= .30001f, "... the rest x %f", g_drb.f);
    STEP(DS_PITCH), Frame(&g_fig), T(Most() == 0 && LampRgb(0) == .8f && Slots() == 4, "Pitch Black: the lamp is out for figures too: %f", Most());
    DrkTake(DS_ULTRA, 0), STEP(DS_ULTRA);  // the way down is smooth
    DrkTake(DS_PITCH, 0), c = b;
    for (i = 0; i < 20; ++i) { Frame(&g_fig), a = Mean(0); T(a <= c + 1e-6 && c - a < b * .13, "picture %u of the change: %f after %f", i, a, c); c = a; }
    T(c == 0, "... to nothing");
    // 4. her own: the Torch in the game's list stays, the lamp beside it goes; a placed candle
    Lamp(1, -120, -120, 40, .7f, 600), M(0x10A5090) = 0x10A5040, M(0x10A5094) = 1;
    Frame(&g_fig), T(Mean(0) > .05 && Slots() == 5, "Pitch Black: the Torch lights him: %f", Mean(0));
    T(fabs(Mean(1) / Mean(0) - .8) < .01, "... with its own colour and no other light: %f", Mean(1) / Mean(0));
    M(0x10A5090) = 0, Lamp(1, 0, 0, 0, 0, 0);
    Candle(1, 100, -10, 80), Frame(&g_fig), a = Mean(0);
    T(a > .03 && fabs(Mean(1) / a - .725) < .01 && Slots() == 4, "Pitch Black: a candle lights him: %f, green %f", a, Mean(1) / a);
    Candle(1, 1000, -10, 80), Frame(&g_fig), T(Most() == 0, "... not from afar");
    Lamp(0, 0, 0, 0, 0, 0), STEP(DS_OFF), Frame(&g_fig), Ref();
    Candle(1, 40, -80, 40), STEP(DS_HIGH), Frame(&g_fig), SCALED(1, 1, "High beside a candle: the game's full light");
    Candle(0, 0, 0, 0);
    // 5. the carried light: added at every step, 55 % on who carries it and on the weapon in the hand, never in the table
    M(0x10A0F20 + 0x1B0) = 0;
    g_lantern.on = 1, g_lantern.p[0] = 60, g_lantern.p[1] = -95, g_lantern.p[2] = 120, g_lantern.r = 700, g_lantern.rgb[0] = .8f, g_lantern.rgb[1] = .6f, g_lantern.rgb[2] = .5f;
    STEP(DS_PITCH), Frame(&g_fig), a = Mean(0), d = Aimed(0), e = Aimed(1);
    T(a > .1 && fabs(Mean(1) / a - .75) < .01 && Slots() == 3, "Pitch Black: the lantern lights a monster: %f", a);
    M(0x10A0F20 + 0x1B0) = (DWORD)(ULONG_PTR)&g_fig, Frame(&g_fig), T(fabs(Aimed(0) / d - DRB_SELF) < .005, "... her own body %f of that", Aimed(0) / d);
    // v3.91.3 FILL: seen from behind nobody who carries the lantern is black; the figure beside her a little less bright there; her lit side stays the brighter one
    b = Aimed(1), T(b > .05 && b < .6 * Mean(0) + .4 * Most(), "the side away from the lantern: %f (all of her %f, the brightest %f)", b, Mean(0), Most());
    T(e > .02 && e < .75 * b, "... of another figure in the same light: %f of %f", e, b);
    T(MF(0xF4E6D0)[0] == .30f && MF(0xF4E6D0)[1] == .28f && MF(0xF4E6D0)[2] == .35f, "the ambient is the game's again"), Ref(), Frame(&g_fig), T(Same(), "... and the next picture the same");
    g_lantern.rgb[0] *= .5f, g_lantern.rgb[1] *= .5f, g_lantern.rgb[2] *= .5f, Frame(&g_fig), T(fabs(Aimed(1) / b - .5) < .02, "half the flame, half of it: %f", Aimed(1) / b), g_lantern.rgb[0] *= 2, g_lantern.rgb[1] *= 2, g_lantern.rgb[2] *= 2;
    g_lantern.on = 0, Frame(&g_fig), T(Most() == 0, "the lantern out: black: %f", Most()), g_lantern.on = 1;
    g_lantern.p[2] = 2000, Frame(&g_fig), T(Most() == 0, "far from the light: black: %f", Most()), g_lantern.p[2] = 120;
    STEP(DS_OFF), Frame(&g_fig), Ref();
    for (k = DS_ULTRA; k >= DS_LOW; --k) { STEP(k), Frame(&g_fig), T(Aimed(1) >= b - 1e-6, "step %d is not darker there than Pitch Black: %f, %f", k, Aimed(1), b); }
    STEP(DS_PITCH), MF(0x13D6224)[0] = MF(0x13D6224)[1] = MF(0x13D6224)[2] = .05f, Frame(&g_fig), c = Aimed(1), i = (unsigned)g_outN, memcpy(g_tmp, g_out, sizeof g_out);
    MF(0x13D6224)[0] = MF(0x13D6224)[1] = MF(0x13D6224)[2] = .30f, Frame(&g_fig), T(c > .05 && Aimed(1) == c && i == (unsigned)g_outN && !memcmp(g_tmp, g_out, 16 * (size_t)i), "the same in a dim room (ambient .05) as in a bright one (.30): %f, %f", c, Aimed(1));
    MF(0x13D6224)[1] = .28f, MF(0x13D6224)[2] = .35f, Frame(&g_fig);
    Place(&g_weapon, 0, 0, 0), *(void **)(g_weapon.m + 0x50) = &g_fig, Frame(&g_weapon), T(fabs(Aimed(0) / d - DRB_SELF) < .005 && fabs(Aimed(1) - b) < 1e-3, "... and what hangs on it %f", Aimed(0) / d);
    g_drkCarrier = g_fig.m, M(0x10A0F20 + 0x1B0) = (DWORD)(ULONG_PTR)&g_weapon, Frame(&g_fig);  // v3.91.2 LANT2: a cutscene: the scene's figure carries it
    T(fabs(Aimed(0) / d - DRB_SELF) < .005 && fabs(Aimed(1) - b) < 1e-3, "a cutscene: who carries it there %f", Aimed(0) / d);
    g_drkCarrier = NULL, Frame(&g_fig); T(fabs(Mean(0) / a - 1) < .005, "... play again: another figure is another figure %f", Mean(0) / a);
    M(0x10A0F20 + 0x1B0) = 0;
    for (i = 0; i < 32; ++i) T(!((BYTE *)0x12E4280)[0xC0 * i + 0xB8], "nothing in the game's table");
    STEP(DS_HIGH), Frame(&g_fig), b = Mean(0), g_lantern.on = 0, Frame(&g_fig), c = Mean(0);
    T(b - c < 1.01 * a && b - c > .7 * a && b > a, "High: the same light on top, what comes back from the room only as far as it is missing: %f + %f = %f", c, a, b);
    SCALED(.14f, .14f, "High without it again");
    g_lantern.on = 1, g_lantern.p[0] = 900, Frame(&g_fig), SCALED(.14f, .14f, "out of its reach: as without it"), g_lantern.p[0] = 60;
    for (i = 0; i < 12; ++i) Lamp((int)i, 200.0f + 10 * i, -250, 100, .1f, 900);  // a full draw module
    STEP(DS_ULTRA), Frame(&g_fig), b = Mean(0), k = Slots(), g_lantern.on = 0, Frame(&g_fig);
    T(b - Mean(0) > .7 * a && k == Slots(), "twelve lamps: the lantern still finds a place: %f more", b - Mean(0));
    T(M(0xF3DA20 + 0xA0 * 3) == 2 || M(0xF3DA20 + 0xA0 * 7) == 2, "a lamp without an owner is in the draw module (the game's own way)");
    STEP(DS_PITCH), Frame(&g_fig), T(Most() == 0, "twelve lamps at Pitch Black: nothing: %f", Most());
    Lamp(12, 420, -200, 300, .7f, 900), M(0x10A5090) = 0x10A5040, M(0x10A5094) = 12, Frame(&g_fig);  // the Torch is farther than they are
    T(Mean(0) > .01 && fabs(Mean(1) / Mean(0) - .8) < .01, "... but her Torch, the farthest of thirteen: %f", Mean(0));
    M(0x10A5090) = 0, Lamp(12, 0, 0, 0, 0, 0), g_lantern.on = 1;
    // v3.93.1 BODY: a cutscene: its models stay at 0 0 0 and the tracks move the bones: a person and a door are lit where they are to be seen
    {
        static BYTE task[0x410];
        static void *arena;
        BYTE *const was = g_data, *const d = Load("data\\sb02.bin", &len);
        const DsCarry keep = g_lantern;
        for (i = 0; i < 12; ++i) Lamp((int)i, 0, 0, 0, 0, 0);
        for (i = 3; i < 16; ++i) M(0xF3DA20 + 0xA0 * i) = 0;
        *(void **)(task + 0x400) = &arena, arena = g_fig.m, M(0x1077460) = (DWORD)(ULONG_PTR)task, M(0x10774A8) = 1;
        STEP(DS_SCENE_MOST), Place(&g_fig, 0, 0, 0), Frame(&g_fig), a = Mean(0);  // v3.101.1 SCENE: the darkest step a scene draws: play and scene alike there
        g_lantern.p[0] += 3000, g_lantern.p[1] -= 400, g_lantern.p[2] -= 5000;
        Place(&g_fig, 3000, -400, -5000), Frame(&g_fig), T(fabs(Mean(0) / a - 1) < .01, "play, far from 0 0 0: the same light %f of %f", Mean(0), a);
        memset(g_fig.m + 0x40, 0, 12), M(0xFD5C20) = 1, Frame(&g_fig);
        T(fabs(Mean(0) / a - 1) < .1, "a cutscene's person: %f, in play %f", Mean(0), a);
        g_lantern.on = 0, Frame(&g_fig), T(Mean(0) < .8 * a, "... and that is her lantern's light: %f without it", Mean(0)), g_lantern.on = 1, Frame(&g_fig);  // v3.101.1 SCENE
        T(d != NULL, "sb02.bin");
        for (k = 9; d && k < 11; ++k) {
            g_data = d + M(d + 4 + 4 * k), M(g_data + DsI(g_data + 0x60) + 12) = 0;  // (no view cull)
            Place(&g_fig, 0, 0, 0), g_lantern.p[0] = -200, g_lantern.p[1] = 60, g_lantern.p[2] = 260, M(0xFD5C20) = 0, Frame(&g_fig), b = Mean(0);
            Place(&g_fig, -560, -423, -4904), memset(g_fig.m + 0x40, 0, 12), g_lantern.p[0] -= 560, g_lantern.p[1] -= 423, g_lantern.p[2] -= 4904, M(0xFD5C20) = 1, Frame(&g_fig);
            printf("  a door of scene 3: %d parts, %f; the same door in play at 0 0 0: %f\n", g_draws, Mean(0), b);
            T(g_draws && Mean(0) > .05, "a cutscene's door in the lantern's light: %f", Mean(0));
        }
        T(g_marks > 0 && g_marksOff > 0, "people are handed on to be marked (%d, %d)", g_marks, g_marksOff);
        M(0xFD5C20) = 0, M(0x10774A8) = 0, M(0x1077460) = 0, g_data = was, g_lantern = keep, Place(&g_fig, 0, 0, 0), STEP(DS_HIGH), Frame(&g_fig), a = .8 * .4;
        STEP(DS_PITCH), Frame(&g_fig), a = Mean(0);
    }
    // 6. the game's four kinds of figures without the room's lights (flags), each as dark as the room and still lit by the lantern
    for (i = 0; i < 12; ++i) Lamp((int)i, 0, 0, 0, 0, 0);
    for (i = 3; i < 16; ++i) M(0xF3DA20 + 0xA0 * i) = 0;  // (and the one without an owner)
    for (k = 0; k < 4; ++k) {
        static const BYTE fl[4] = { 1, 8, 0x10, 0x20 };
        g_fig.m[0xE4] = fl[k], g_lantern.on = 0, STEP(DS_OFF), Frame(&g_fig), Ref(), i = (unsigned)Slots();
        STEP(DS_HIGH), Frame(&g_fig), SCALED(.14f, .14f, "a figure with flags");
        T(Slots() == (int)i, "flags %X: the draw module as the game leaves it", fl[k]);
        c = Mean(0), g_lantern.on = 1, Frame(&g_fig), T(Mean(0) - c > .8 * a, "flags %X: the lantern lights it: %f more", fl[k], Mean(0) - c);
    }
    g_fig.m[0xE4] = 4, Frame(&g_fig), T(!g_draws && !g_calls, "a hidden figure (Invisible Body): not drawn"), g_fig.m[0xE4] = 0;
    // 7. the gates: then every call is the game's
    STEP(DS_OFF), Frame(&g_fig), Ref(), STEP(DS_HIGH);
    for (i = 0; i < 14; ++i) { g_filter = (int)i, Frame(&g_fig); if (DkGate((int)i)) T(!Same(), "filter %u keeps the darkness", i); else T(Same(), "filter %u lifts it, the lantern too", i); }
    g_filter = 0;
    M(0xFD5C20) = 2, Frame(&g_fig), T(Same(), "a figure or an item in a menu stays lit");
    M(0xFD5C20) = 1, Frame(&g_fig), T(!Same(), "a cut-scene is as dark as play"), M(0xFD5C20) = 0;
    g_gvGlow = 1, Frame(&g_fig), T(Same(), "Refined's glow redraw"), g_gvGlow = 0, g_thMode = 1, Frame(&g_fig), T(Same(), "... its heat redraw"), g_thMode = 0;
    g_fxDipOvr = (void(__cdecl *)(void *))DrbBefore, Frame(&g_fig), T(Same(), "... Echo Doubles, depth"), g_fxDipOvr = NULL;
    Frame(&g_fig), T(!Same(), "the darkness again");
    // Playable Eileen's call in the place of the draw's: the same picture; and a draw that never came back leaves nothing for the next
    Ref(), PokeBranch(0x55C7C1, 0xE8, (const void *)PeDraw, 5), Frame(&g_fig), T(Same() && g_peDraws == 1, "with Playable Eileen's call");
    DrbBefore(g_fig.m), T(g_drb.on && g_drb.n == 1 && M(0xF3DA20 + 0xA0 * 8) == 2, "our lantern waits in the draw module"), Frame(&g_fig), T(Same() && Slots() == 3, "a draw that never came back");
    g_lantern.on = 0, Frame(&g_fig), Ref(), g_lantern.on = 1, ++g_fxFrame, DrbBefore(g_fig.m), T(g_drb.n == 1, "(the lantern is in)"), g_lantern.on = 0, Frame(&g_fig), T(Same() && Slots() == 3, "... nor does its lantern stay when it is out"), g_lantern.on = 1, Frame(&g_fig), Ref();
    k = g_drbIn, g_drbIn = 0, Poke(0x55C7BB, before[0], 6), Poke(0x55C7C9, before[1], 5), Poke(0x4296F0, before[2], 5), Poke(0x429553, before[3], 5), DrbInstall(), T(g_drbIn && k, "in behind Playable Eileen too");
    Frame(&g_fig), T(Same(), "... the same picture"), Poke(0x55C7C1, "\xE8\xDA\xD7\xEC\xFF", 5);
    STEP(DS_OFF), Frame(&g_fig), Ref(), STEP(DS_HIGH);
    // 9. the pick-ups that lie in a room: every item and weapon model of the game, by the game's own draw of them
    PokeBranch(0x577560, 0xE9, (const void *)_aligned_malloc, 5), PokeBranch(0x57754B, 0xE9, (const void *)_aligned_free, 5);  // the game's memory
    {
        static const char *const files[3] = { "wp_model.bin", "item_model.bin", "item_model2.bin" };
        char name[200];
        int things = 0, sum = 0;
        for (k = 0; k < 3; ++k) {
            BYTE *const d = (sprintf(name, "data\\%s", files[k]), Load(name, &len));
            unsigned o;
            if (!d) { printf("FAIL: %s is not there\n", name); return 1; }
            for (o = 0; o + 0x80 < len; o += 16) {
                if (M(d + o) != 0xFFFF0003 || (DWORD)DsI(d + o + 12) - 1 > 8) continue;
                Make(d + o, 0, 0, 0), ++things;
                g_lantern.on = 0, STEP(DS_OFF), FrameObj(), Ref(), sum += g_draws;
                T(g_draws && g_thing.m[0xE4] == 8 && Mean(0) > .02, "%s %X is drawn: %d parts, %f", files[k], o, g_draws, Mean(0));
                STEP(DS_HIGH), FrameObj(), SCALED(.14f, .14f, files[k]);
                M(0xFD5C20) = 2, FrameObj(), T(Same(), "%s %X in an item view: the game's light", files[k], o), M(0xFD5C20) = 0;
                Lamp(0, 100, -100, 60, .8f, 900), STEP(DS_HIGH), FrameObj(), a = Mean(0);
                Lamp(0, 0, 0, 0, 0, 0), STEP(DS_HIGH), FrameObj(), T(a > Mean(0) * 2, "%s %X in a lamp's pool: %f of %f", files[k], o, a, Mean(0));
                STEP(DS_PITCH), FrameObj(), T(Most() == 0, "%s %X at Pitch Black: %f", files[k], o, Most());
                g_lantern.on = 1, STEP(DS_PITCH), FrameObj(), T(Mean(0) > .01, "%s %X in the lantern's light at Pitch Black: %f", files[k], o, Mean(0));
            }
        }
        T(things >= 55, "only %d pick-ups", things), printf("  %d pick-ups, %d parts\n", things, sum);
    }
    // 10. an object that is lit by itself (a haunting, event_rl01.bin: eight such parts) x DrkGlow(0), beside a lamp too; Walter's own small part as he is
    {
        BYTE *const d = Load("data\\event_rl01.bin", &len);
        static const float kOld[7] = { 1, .88f, .68f, .48f, .30f, 0, 0 };  // v4.7.0 BARS: every 5 %
        float want[DS_N];
        for (k = 0; k < DS_N; ++k) want[k] = kOld[k / DS_WAS] + .25f * (k % DS_WAS) * (kOld[k / DS_WAS + 1] - kOld[k / DS_WAS]);
        T(d && len > 0x17000, "event_rl01.bin"), Make(d + 0x16300, 0, 0, 0), g_lantern.on = 0, STEP(DS_OFF), FrameObj(), Ref();
        for (k = 0; k < g_draws; ++k) T(g_draw[k].mode == 1, "self-lit");
        T(g_draws == 8 && Most() == 1, "%d parts, %f", g_draws, Most());
        for (k = 1; k < DS_N; ++k) {
            STEP(k), FrameObj(), T(fabs(Most() - want[k]) < 1e-3, "step %d: %f, the lamps' own glow %f", k, Most(), want[k]);
            Candle(1, 20, -80, 20), STEP(k), FrameObj(), T(fabs(Most() - want[k]) < 1e-3, "step %d beside a candle: %f, not %f", k, Most(), want[k]), Candle(0, 0, 0, 0);
            T(g_c[1][0] == 1, "c1 is white again");
        }
        g_lantern.on = 1, M(0x12E4170) = (DWORD)(ULONG_PTR)g_bank, Place(&g_fig, 0, 0, 0), STEP(DS_OFF), Frame(&g_fig), Ref(), STEP(DS_HIGH);
    }
    // v3.91.3 FILL: a fault while her ambient light is ours: it is put back
    {
        static __declspec(align(16)) float dir[12];
        MF(0xF4E6D0)[0] = MF(0xF4E6D0)[1] = MF(0xF4E6D0)[2] = .30f, ++g_fxFrame, DrbBefore(g_fig.m), DrbDir(dir, 0);
        T(g_drb.on && MF(0xF4E6D0)[0] != .30f, "(ours: %f)", MF(0xF4E6D0)[0]), DrbDie("in the test"), T(MF(0xF4E6D0)[0] == .30f && MF(0xF4E6D0)[2] == .30f && !g_drb.on, "a fault: the ambient is back"), g_drbFault = 0;
    }
    // 8. a fault of ours: said once, the game's drawing from then on
    M(0x10A0F20 + 0x1B0) = 1, *(DWORD *)(g_fig.m + 0x50) = 0x44, k = g_anoms;
    ++g_fxFrame, DrbBefore(g_fig.m), T(g_drbFault == 1 && g_anoms == k + 1 && !g_drb.on, "a fault: %s", g_last);
    *(DWORD *)(g_fig.m + 0x50) = 0, Frame(&g_fig), T(Same() && g_anoms == k + 1, "... and the game's light");
    printf("%s: %d checks, %d failed\n", bad ? "FAIL" : "OK", n, bad);
    return bad != 0;
}
