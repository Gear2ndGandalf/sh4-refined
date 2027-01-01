// v3.91 DARK: native test of src\dark.inc (test\build_dark_host_test.cmd): the game's OWN draw loop (the stock exe's sections at their own
// addresses: 0x424830, 0x424580, 0x404EA0, the matrix product, Direct3D's transpose, the buffers) draws a real room of the game's data with our
// hook in it, on a Direct3D 8 stand-in that writes every call down and runs the vertex shaders (dark_vs11.h). Stand-ins in the exe: the
// texture binding, the box test, the light choice and the book of the buffers (they need a whole running game). Linked at 0x10000 with a 20 MB block for the game.
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <float.h>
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
static int bad, n, g_logs, g_anoms;
static char g_last[700], g_lastV[700];
static void Log(const char *f, ...) { va_list a; ++g_logs; va_start(a, f), _vsnprintf_s(g_last, sizeof g_last, _TRUNCATE, f, a), va_end(a); }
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

// ---- what the mod gives dark.inc
#define DEV (*(void **)0x6E7D94)
#define VT(o, i) ((*(void ***)(o))[i])
typedef struct { DWORD va; BYTE stock[32]; int len; const char *md5; } Site;
static int SiteOk(const Site *s) { return !memcmp((const void *)(ULONG_PTR)s->va, s->stock, s->len); }
static int g_pokes;
static DWORD g_failPoke;  // the place that cannot be written
static DWORD g_oncePoke; static int g_onceN;  // v3.91 DFIX: the place that can be written once, then no more
static int Poke(DWORD va, const void *b, int len) { if (va == g_failPoke || (g_onceN && va == g_oncePoke)) return 0; if (va == g_oncePoke) ++g_onceN; ++g_pokes; memcpy((void *)(ULONG_PTR)va, b, len); FlushInstructionCache(GetCurrentProcess(), (void *)(ULONG_PTR)va, len); return 1; }
static int PokeBranch(DWORD va, BYTE op, const void *to, int len) { BYTE b[5]; const DWORD rel = (DWORD)(ULONG_PTR)to - (va + 5); (void)len; b[0] = op, memcpy(b + 1, &rel, 4); return Poke(va, b, 5); }
#include "../src/post_sim.h"
#include "../src/fq_sim.h"
#include "../src/ol_words.h"  // v3.91 DROW: the grey reasons
static volatile LONG g_fxFrame = 5;
static int g_play = 1, g_filter, g_cutOff, g_mfOpen, g_ppResetHook = 1, g_ppOn = 1, g_shown = -1;
static float g_secs = 10.0f;
static char g_iniPath[8] = "x", g_ini[32], g_oldIni[32];
static int FxGameplay(void) { return g_play; }
static int FxCutOff(void) { return g_cutOff; }
static int PpFilterNow(void) { return g_filter; }
static int MfOpen(void) { return g_mfOpen; }
static DWORD MfCbAddr(void) { return 0x1234; }
static DWORD DcAskFrameAddr(void) { return 0x5678; }
static float FxSecs(void) { return g_secs; }
static void FxrDarkShow(int v) { g_shown = v; }  // v3.91 DROW: the row follows the ini
static DWORD IniGet(const char *s, const char *k, const char *d, char *o, DWORD c, const char *p) { (void)p, (void)d; T(!strcmp(s, "ScreenEffects") && (!strcmp(k, "DarkLevel") || !strcmp(k, "Darkness")), "%s %s", s, k); strcpy_s(o, c, strcmp(k, "Darkness") ? g_ini : g_oldIni); return (DWORD)strlen(o); }
#undef GetPrivateProfileStringA
#define GetPrivateProfileStringA IniGet
// v3.99.0 JOIN: Playable Eileen's dll (g_dayPe: 0 none, 1 an older one, 2 with SH4PE_Daylight)
static int g_dayPe, g_day, g_dayAsks, g_dayNames, g_dayFault;
static DWORD g_dayTick = 5000;
static int __cdecl DayFn(void) { ++g_dayAsks; if (g_dayFault) RaiseException(0xC0000005, 0, 0, NULL); return g_day; }
static HMODULE DayMod(const char *s) { ++g_dayNames; return !strcmp(s, "dsound.dll") && g_dayPe ? (HMODULE)(ULONG_PTR)0x77770000 : NULL; }
static FARPROC DayProc(HMODULE m, const char *s) { (void)m; return !strcmp(s, "SH4PE_Patches") || (g_dayPe == 2 && !strcmp(s, "SH4PE_Daylight")) ? (FARPROC)DayFn : NULL; }
static DWORD DayTick(void) { return g_dayTick; }
#undef GetModuleHandleA
#define GetModuleHandleA DayMod
#define GetProcAddress DayProc
#define GetTickCount DayTick
#include "../src/dark.inc"
#undef GetModuleHandleA
#undef GetProcAddress
#undef GetTickCount
static DsCarry g_lan;  // v3.91 PITCH: the lantern of the test (lantern.inc fills g_drkCarry in the game)
static int g_lanAsked;
static void LanFrame(void) { ++g_lanAsked; g_drkCarry = g_lan; }
#include "dark_vs11.h"

// ---- the device: every call into a list; a draw runs the shader that is set over the vertices of its buffer
typedef struct { int m; DWORD a[5]; } Call;
static Call g_call[40000];
static int g_calls, g_lost, g_failMake, g_failConst, g_shade = 1, g_made, g_deleted;
typedef struct Buf { void **vt; BYTE *p; UINT size; } Buf;
static Buf g_buf[40000];
static int g_bufN, g_released, g_failBuf, g_failBind;  // v3.91 MESH: the last three
static void *g_devVt[100], *g_bufVt[20];
static struct { void **vt; } g_devObj;
static const DWORD *g_code[400];
static DWORD g_vs, g_firstMade;
static float g_c[96][4];
static Buf *g_vb, *g_ib, *g_nb;
typedef struct { DWORD vs, sum; int nv; unsigned posSum; } Draw;
static Draw g_draw[600];
static int g_draws;
static float *g_out;  // the last picture's colours, 3 floats a vertex, draw after draw
static int g_outN;
#define OUT_MAX 400000
static DWORD Sum(DWORD h, const void *p, size_t l) { const BYTE *b = (const BYTE *)p; while (l--) h = (h ^ *b++) * 16777619u; return h; }
static void Put(int m, DWORD a, DWORD b, DWORD c, DWORD d, DWORD e) { Call *k = &g_call[g_calls < 39999 ? g_calls++ : 39999]; k->m = m, k->a[0] = a, k->a[1] = b, k->a[2] = c, k->a[3] = d, k->a[4] = e; }
static HRESULT __stdcall DTrap(void *d) { (void)d; printf("FAIL: a device method the test does not know\n"); exit(2); }
static HRESULT __stdcall DCoop(void *d) { (void)d; return g_lost ? (HRESULT)0x88760868 : 0; }
static HRESULT __stdcall D3(void *d, DWORD s, DWORD v) { (void)d; Put(50, s, v, 0, 0, 0); return 0; }
static HRESULT __stdcall DTss(void *d, DWORD s, DWORD t, DWORD v) { (void)d; Put(63, s, t, v, 0, 0); return 0; }
static HRESULT __stdcall DTex(void *d, DWORD s, void *t) { (void)d; Put(61, s, (DWORD)(ULONG_PTR)t, 0, 0, 0); return 0; }
static HRESULT __stdcall DStream(void *d, DWORD s, Buf *b, DWORD st) { (void)d; Put(83, s, (DWORD)(ULONG_PTR)b, st, 0, 0); if (!s) g_vb = b; else g_nb = b; return 0; }
static HRESULT __stdcall DIdx(void *d, Buf *b, DWORD base) { (void)d; if (g_failBind && b >= g_buf + g_failBind) return E_FAIL; Put(85, (DWORD)(ULONG_PTR)b, base, 0, 0, 0); g_ib = b; return 0; }
static DWORD g_badVs;  // v3.91 DFIX: a shader of the device before: this one does not know it
static HRESULT __stdcall DVs(void *d, DWORD h) { (void)d; Put(76, h, 0, 0, 0, 0); if (g_badVs && h == g_badVs) return E_FAIL; g_vs = h; return 0; }
static HRESULT __stdcall DGetVs(void *d, DWORD *h) { (void)d; *h = g_vs; return 0; }
static HRESULT __stdcall DDelVs(void *d, DWORD h) { (void)d; T(h != g_vs && h >= 100 && g_code[h - 100], "a shader deleted while it is bound, or twice"); g_code[h - 100] = NULL, ++g_deleted; return 0; }
static HRESULT __stdcall DMakeVs(void *d, const DWORD *decl, const DWORD *code, DWORD *h, DWORD use)
{
    (void)d, (void)decl, (void)use;
    if (g_failMake || g_lost) return E_FAIL;
    {   // (the caller's buffer is its own again after this)
        DWORD len = 1, *own;
        while (code[len++] != 0xFFFF) {}
        own = (DWORD *)malloc(4 * len), memcpy(own, code, 4 * len), code = own;
    }
    g_code[g_made] = code, *h = 100 + (DWORD)g_made++;
    return 0;
}
static HRESULT __stdcall DVsc(void *d, DWORD r, const float *f, DWORD c)
{
    (void)d;
    Put(79, r, c, Sum(2166136261u, f, 16 * c), 0, 0);
    if (g_failConst && r >= DS_C0) return E_FAIL;
    T(r + c <= 96, "constants %lu + %lu", r, c);
    memcpy(g_c[r], f, 16 * c);
    return 0;
}
static HRESULT __stdcall DMakeVb(void *d, UINT size, DWORD u, DWORD fvf, DWORD pool, Buf **o)
{
    (void)d, (void)u, (void)fvf, (void)pool;
    if (g_failBuf || g_bufN >= 39999) return E_FAIL;  // v3.91 MESH
    g_buf[g_bufN].vt = g_bufVt, g_buf[g_bufN].size = size, g_buf[g_bufN].p = (BYTE *)malloc(size), *o = &g_buf[g_bufN++];
    return 0;
}
static HRESULT __stdcall BLock(Buf *b, UINT o, UINT s, BYTE **p, DWORD f) { (void)s, (void)f; *p = b->p + o; return 0; }

static HRESULT __stdcall BRelease(Buf *b) { T(b->p != NULL, "a buffer given back twice"); free(b->p), b->p = NULL, ++g_released; return 0; }
static HRESULT __stdcall BUnlock(Buf *b) { (void)b; return 0; }
static HRESULT __stdcall DDip(void *d, DWORD prim, UINT mn, UINT nv, UINT st, UINT cnt)
{
    Draw *w = &g_draw[g_draws < 599 ? g_draws++ : 599];
    UINT i;
    (void)d;
    Put(71, prim, mn, nv, st, cnt);
    if (!g_shade) return 0;
    w->vs = g_vs, w->nv = (int)nv, w->sum = w->posSum = 2166136261u;
    for (i = 0; i < nv; ++i) {
        const BYTE *v = g_vb->p + 24 * i;
        float in[4][4] = { { 0, 0, 0, 1 }, { v[14] / 255.0f, v[13] / 255.0f, v[12] / 255.0f, v[15] / 255.0f }, { 0, 0, 0, 1 } };
        VsOut o;
        memcpy(in[0], v, 12), memcpy(in[2], v + 16, 8);
        if (g_nb && g_nb->size >= 12 * (i + 1)) memcpy(in[3], g_nb->p + 12 * i, 12);
        VsRun((const unsigned *)g_code[g_vs - 100], g_c, in, &o);
        if (o.bad) { T(0, "the shader ran wrong (%d)", o.bad); return 0; }
        w->sum = Sum(w->sum, o.d0, 16), w->posSum = Sum(Sum(Sum(Sum(w->posSum, o.pos, 16), o.fog, 4), o.t0, 16), o.d0 + 3, 4);  // (with the alpha: the alpha test, and dof.inc's depth pass, go by it)
        if (g_outN < OUT_MAX) memcpy(g_out + 3 * g_outN++, o.d0, 12);
    }
    return 0;
}

// ---- the game: the stock exe at its own addresses
static BYTE *Load(const char *f, unsigned *len)
{
    FILE *h = fopen(f, "rb");
    BYTE *p;
    long l;
    if (!h) return NULL;
    fseek(h, 0, SEEK_END), l = ftell(h), fseek(h, 0, SEEK_SET), p = (BYTE *)calloc(1, (size_t)l + 64);
    if (fread(p, 1, (size_t)l, h) != (size_t)l) l = 0;
    fclose(h), *len = (unsigned)l;
    return p;
}
static BYTE *g_room, *g_door;
static int g_lit;  // the mode SgEmSetLightMode gives a room that the game lights itself (3)
static BYTE *FindModel(BYTE *d, unsigned len, int k)
{
    unsigned o;
    for (o = 0; o + 0x40 < len; o += 4)
        if (*(DWORD *)(d + o) == DS_MAGIC && DsI(d + o + 4) == 3 && (unsigned)DsI(d + o + 8) < len - o && !k--) return d + o;
    return NULL;
}
static float g_bone[16];
static const float kPart[16] = { 1, 0, 0, 0, 0, .8f, .6f, 0, 0, -.6f, .8f, 0, 15, -25, 35, 1 };  // the door's own matrix (number 1): a tilt and a shift
static const float kCam[16] = { .9f, .1f, .2f, .21f, -.1f, 1.4f, .1f, .12f, -.2f, .3f, .95f, .96f, 30, 40, 700, 710 };
static void Model(BYTE *m, int bone)  // as SgEmDraw 0x422BA0 leaves the renderer for this model, then its two lists
{
    int k;
    float w[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
    float *draw = MF(0xED8510);
    int i, j, l;
    if (bone) memcpy(w, g_bone, 64);
    w[15] = 1;
    for (i = 0; i < 4; ++i) for (j = 0; j < 4; ++j) { float v = 0; for (l = 0; l < 4; ++l) v += w[4 * i + l] * kCam[4 * l + j]; draw[4 * i + j] = v; }
    M(0xED8400) = bone;
    if (bone) memcpy(MF(0xED8490), g_bone, 64);  // (no bone: what the last object left stays there, as in the game)
    M(0xED882C) = (DWORD)(ULONG_PTR)(m + DsI(m + 0x14)), M(0xED8408) = DsI(m + 0x1C) & 1 ? (DWORD)g_lit : 0;  // v4.5.0 SECOND: (as 0x422940)
    ((void(__cdecl *)(void))0x424820)();
    for (k = 0; k < 2; ++k) {
        const int o = DsI(m + 8 + 4 * k);
        if (o && DsI(m + o) > 0) ((void(__cdecl *)(void *))0x424830)(m + o + DsI(m + o + 4));
    }
}
static void Picture(void) { ++g_fxFrame, g_secs += 1.0f / 30, g_calls = g_draws = g_outN = 0; Model(g_room, 0); if (g_door) Model(g_door, 1); }
static Call g_ref[40000];
static int SameAsGame(void);
static void Set(const char *v);
static float s_dayDark[3 * 4000];
static void DayDark(int line, const char *what)  // the picture is the dark one from before, at its whole step
{
    int k, wrong = 0;
    for (k = 0; k < 3 * g_outN && k < 3 * 4000; ++k) wrong += fabsf(g_out[k] - s_dayDark[k]) > 1e-5f;
    Chk(g_drkF.ours == g_draws && g_drkT == 1.0f && !wrong, line, "dark, whole step", "%s: %d of %d parts ours, %d colours differ", what, g_drkF.ours, g_draws, wrong);
}
static void Daylight(void)  // v3.99.0 JOIN: her street is drawn as the game draws it, and both ends are at once
{
    const int m = g_outN < 4000 ? g_outN : 4000;
    int i;
    Set("Pitch Black"); for (i = 0; i < 40; ++i) Picture();
    T(g_drkF.ours == g_draws && g_drkT == 1.0f, "dark before it"), memcpy(s_dayDark, g_out, 12 * m);
    g_day = 1, g_dayPe = 0, g_dayTick += 2000, Picture(), DayDark(__LINE__, "no Playable Eileen");
    g_dayNames = 0; for (i = 0; i < 50; ++i) Picture();
    T(!g_dayNames, "not looked for in every picture (%d)", g_dayNames);
    g_dayPe = 1, g_dayTick += 2000, Picture(), DayDark(__LINE__, "an older one");
    T(g_drkDayKnown && !g_drkDayFn && !g_dayAsks, "known: she cannot");
    g_drkDayKnown = 0, g_dayPe = 2, g_day = 0, g_dayTick += 2000, Picture(), DayDark(__LINE__, "she can, no street");
    T(g_dayAsks == 1 && SH4R_Daylight == 1, "asked once a picture (%d)", g_dayAsks);
    g_dayNames = 0, g_day = 1, Picture(), T(SameAsGame() && !DrkPicture() && DrkPitch() == 0 && DrkGlow(0) == 1 && DrkFog() == 1, "the street: the game's own in its first picture");
    for (i = 0; i < 300; ++i) Picture(), T(SameAsGame(), "... and in every one");
    T(!g_dayNames && g_drkLevel == DS_PITCH && !g_drkDayOver, "found by name once; the player's step stays");
    g_day = 0, Picture(), DayDark(__LINE__, "the first picture after it");
    T(g_drkDayOver == 1, "the lantern is told"), g_drkDayOver = 0;
    g_day = 1, Picture(), g_secs += 600.0f, g_day = 0, Picture(), DayDark(__LINE__, "after ten minutes without a picture");
    // a step chosen in the street, and one still on its way as the street begins
    Set("Low"), g_day = 1, Picture(), T(SameAsGame(), "in mid-ease: the game's own");
    Set("Pitch Black"), Picture(), T(SameAsGame(), "a new step in the street: still"), g_day = 0, Picture(), DayDark(__LINE__, "the new step");
    g_day = 1, Picture(), Set("Off"), Picture(), Picture(), T(SameAsGame() && !g_drkIn, "Off in the street: the hook goes out");
    g_day = 0, Set("Pitch Black"); for (i = 0; i < 40; ++i) Picture();
    DayDark(__LINE__, "on again after the street");
    // a fault
    g_anoms = 0, g_day = 1, g_dayFault = 1, Picture(), DayDark(__LINE__, "a fault in her answer"), g_dayAsks = 0, Picture(), DayDark(__LINE__, "... and after it");
    T(g_anoms == 1 && !g_dayAsks, "said once, not asked again");
    g_anoms = g_day = g_dayPe = g_dayFault = 0, g_drkDayOver = 0;
}
static int g_refN, g_refDraws;
static Draw g_refDraw[600];
static float *g_refOut;
static int SameAsGame(void) { return g_calls == g_refN && !memcmp(g_call, g_ref, sizeof(Call) * (size_t)g_refN) && g_draws == g_refDraws && !memcmp(g_draw, g_refDraw, sizeof(Draw) * (size_t)g_draws); }
static int StockSite(void) { return !memcmp((void *)0x424681, "\xE8\x1A\x08\xFE\xFF", 5) && !memcmp((void *)0x4247C5, "\xE8\xD6\x06\xFE\xFF", 5); }
static void Set(const char *w) { strcpy(g_ini, w), DrkReadIni(0); }
static double Us(int pictures) { LARGE_INTEGER a, z, f; int i; QueryPerformanceFrequency(&f), QueryPerformanceCounter(&a); for (i = 0; i < pictures; ++i) Picture(); QueryPerformanceCounter(&z); return 1e6 * (double)(z.QuadPart - a.QuadPart) / (double)f.QuadPart / pictures; }

// v3.91 MESH: the finer floors on the game's own draw loop. A room file: its first model and its collision file
static BYTE *RoomFile(const char *name, BYTE **coll)
{
    char p[300];
    unsigned len, i;
    BYTE *f;
    sprintf_s(p, sizeof p, "data\\%s", name);
    *coll = NULL;
    if (!(f = Load(p, &len))) return NULL;
    for (i = 0; i < *(DWORD *)f && i < 5000 && 8 + 4 * i < len; ++i) {
        const DWORD o = ((DWORD *)f)[1 + i];
        if (o + 16 <= len && *(WORD *)(f + o) == 0xFF11 && DsI(f + o + 4) >= 8 && DsI(f + o + 4) <= 4096) { *coll = f + o; break; }
    }
    return FindModel(f, len, 0);
}
static void Coll(const BYTE *c) { M(0x12F6D70) = (DWORD)(ULONG_PTR)c, M(0x12F6D74) = (DWORD)(ULONG_PTR)c + *(const DWORD *)(c + 4), M(0x12F6D78) = c[2] & 2 ? (DWORD)(ULONG_PTR)c + *(const DWORD *)(c + 8) : 0; }  // as 0x561A20
static void Quick(int n0) { int i; g_shade = 0; for (i = 0; n0 < 0 ? i < -n0 && g_drm.state != DRM_READY : i < n0 - 1; ++i) Picture(); g_shade = 1, Picture(); }  // pictures nobody looks at, then one
// v3.109.0 WALLS: what walls.inc asks: where the lantern is while it has its own light pass; how much of a wall that looks away from it stays: nothing in Pitch Black
static int CaFrame(void *dev) { (void)dev; return 1; }
static void Carry(void)
{
    static const char *const kStep[3] = { "Low", "High", "Pitch Black" };
    int k, i;
    g_drkFault = g_drkFails = g_drkRefused = g_anoms = g_failMake = 0;
    memset(&g_lan, 0, sizeof g_lan), g_lan.on = 1, g_lan.r = 900, g_lan.p[0] = 40, g_lan.p[1] = -150, g_lan.p[2] = 30, g_lan.rgb[0] = .5f, g_lan.rgb[1] = .4f, g_lan.rgb[2] = .3f;
    for (k = 0; k < 3; ++k) {
        Set(kStep[k]);
        for (i = 0; i < 60; ++i) Picture();
        g_drkLpFrame = CaFrame, Picture(), g_drkLpFrame = NULL;
        T(DrkLampAt() == g_drkCarry.p, "%s: with the pass the lantern is where it is", kStep[k]), Picture();  // and a picture without the pass again
        T(!DrkLampAt() && DrkPane(1) == 1.0f && DrkPane(0) == (k == 2 ? 0.0f : 1.0f) && DrkPane(.5f) == (k == 2 ? .5f : 1.0f), "%s: the pane", kStep[k]);
    }
    g_lan.on = 0, Picture(), T(DrkPane(1) == 0.0f && !DrkLampAt(), "Pitch Black without a lantern: no pane at all");
}
static void Mesh(void)
{
    static float light[2][16];
    static const struct { const char *f; int stage, lit; } kR[] = { { "sb16.bin", 4, 0 }, { "sb18.bin", 4, 0 }, { "fr02.bin", 3, 0 }, { "fr02.bin", 3, 3 } };
    BYTE *coll, *const room0 = g_room, *const door0 = g_door;
    static Draw was[600];
    float *sOut = (float *)malloc(12 * OUT_MAX);
    int i, j, k, r, n0, made0, wrong;
    const int bufs0 = g_bufN - g_released;
    g_drkFault = g_drkFails = g_drkRefused = g_anoms = g_failMake = 0, InterlockedExchange(&g_drkLevel, 0), g_door = NULL, memset(&g_lan, 0, sizeof g_lan);
    for (r = 0; r < 4; ++r) {
        g_room = RoomFile(kR[r].f, &coll);
        T(g_room && coll, "%s and its floors", kR[r].f);
        if (!g_room || !coll) return;
        M(0x12F6D70) = 0, M(0xFD6C5C) = (DWORD)(ULONG_PTR)g_room, M(0xFD5A90) = (DWORD)kR[r].stage, M(0xFD5A94) = 1, g_lit = kR[r].lit;
        for (i = 0; i < 2; ++i) { for (j = 0; j < 16; ++j) light[i][j] = .4f; M(0xF28EE0 + 4 * i) = (DWORD)(ULONG_PTR)light[i]; }
        M(0xF28EF0) = g_lit ? 2 : 0, M(0xED8610) = g_lit != 0;
        Coll(coll), Set("Off"); Quick(40);
        made0 = g_bufN - g_released;
        T(g_drm.state == DRM_NONE && StockSite(), "Off: nothing is made");
        g_refN = g_calls, memcpy(g_ref, g_call, sizeof g_ref), g_refDraws = g_draws, memcpy(g_refDraw, g_draw, sizeof g_draw);
        Set("Ultra"), Picture();
        g_shade = 0; for (i = 0; i < 400 && g_drm.state != DRM_READY; ++i) { Picture(); T(!g_drm.use, "not used before all are ready"); } g_shade = 1;
        T(g_drm.state == DRM_READY && g_drm.n > 0 && !g_drm.use, "%s: %d finer parts, ready after %d pictures (%s)", kR[r].f, g_drm.n, i, g_last);
        Quick(20);
        for (k = 0, wrong = 0; k < g_draws; ++k) wrong += g_draw[k].nv != g_refDraw[k].nv;
        T(!wrong && g_draws == g_refDraws, "Ultra without a light of hers: the game's own mesh");
        memcpy(was, g_draw, sizeof was), n0 = g_outN, memcpy(sOut, g_out, 12 * (size_t)g_outN);
        // the lantern far away: every colour of the game's own corners stays, the finer copy draws
        g_lan.on = 1, g_lan.r = 450, g_lan.p[0] = 9e5f, g_lan.rgb[0] = g_lan.rgb[1] = g_lan.rgb[2] = .5f, Picture();
        T(g_drm.use && g_drm.drawn == g_drm.n && g_drm.n > 0, "the finer copies draw: %d of %d", g_drm.drawn, g_drm.n);
        T(g_outN == n0 + g_drm.is - g_drm.was, "vertices %d, were %d", g_outN, n0);
        for (k = j = i = wrong = 0; k < g_draws; j += was[k].nv, i += g_draw[k++].nv) wrong += memcmp(g_out + 3 * i, sOut + 3 * j, 12 * (size_t)was[k].nv) != 0 || g_draw[k].vs != was[k].vs;
        T(!wrong, "the game's own corners: the same bits, the same shader (%d parts differ)", wrong);
        for (i = 0, k = -1, wrong = 0; i < g_calls; ++i) if (g_call[i].m == 71) {  // each draw: a strip within its buffers
            const Call *const c = &g_call[i];
            int s = i;
            const WORD *x;
            ++k;
            while (s > 0 && g_call[s].m != 85) --s;
            x = (const WORD *)((Buf *)(ULONG_PTR)g_call[s].a[0])->p;
            wrong += c->a[0] != 5 || c->a[1] || c->a[3] || c->a[4] + 2 != ((Buf *)(ULONG_PTR)g_call[s].a[0])->size / 2;
            for (j = 0; j < (int)c->a[4] + 2; ++j) if (x[j] >= c->a[2]) { ++wrong; break; }
            for (s = i; g_lit && s > 0 && !(g_call[s].m == 83 && g_call[s].a[0] == 1); --s) {}
            wrong += g_lit && ((Buf *)(ULONG_PTR)g_call[s].a[1])->size != 12 * c->a[2];  // (the normals are this mesh's too)
        }
        T(k + 1 == g_draws && !wrong, "every draw a strip of its own buffers, whole");
        // the floor under her: the finer copy has a corner near by that is lit, the game's own has none
        if (r < 2) {
            static const float kAt[2][3] = { { 1599, -187, -4223 }, { 1599, -194, -673 } };
            float a = 0, b = 0;
            memcpy(g_lan.p, kAt[r], 12), Set("Pitch Black");
            Quick(40);
            T(g_drm.use && DrkPitch() == 1, "Pitch Black");
            for (i = 0; i < 3 * g_outN; ++i) a += g_out[i];
            g_drmOff = 1, Picture();  // (a picture without them)
            for (i = 0; i < 3 * g_outN; ++i) b += g_out[i];
            g_drmOff = 0;
            T(a > b, "%s: more lit corners: %g, without %g", kR[r].f, a, b);
            Set("Ultra"); Quick(40);
        }
        // a vision that lifts the darkness: the game's calls
        g_filter = DK_F_THERMAL, Picture(), T(SameAsGame(), "Thermal: every call the game's"), g_filter = 0;
        // the pool goes: back to the game's own mesh at once, to the bit
        g_lan.on = 0, Picture(), T(!g_drm.use && g_outN == n0 && !memcmp(g_out, sOut, 12 * (size_t)n0), "the lantern out: the picture as before, to the bit");
        g_lan.on = 1, Picture(), T(g_drm.drawn == g_drm.n, "and on");
        // a lost device
        DrkBeforeReset(), T(g_drm.state == DRM_NONE && g_bufN - g_released == made0, "a device reset: all buffers are back first");
        g_lost = 1, Picture(), T(SameAsGame() && g_drm.state == DRM_NONE, "a lost device: the game's drawing"), g_lost = 0;
        Quick(-400);
        Picture(), T(g_drm.n > 0 && g_drm.drawn == g_drm.n, "made again");
        // read again at the same place (Quick Load): the game has new buffers
        { int *const vb = (int *)(g_drm.part[0].part + DsI(g_drm.part[0].part + 8) + 0x44); *vb = 0; Picture(); T(g_drm.stale && g_drm.drawn == g_drm.n - 1, "a part read again: the game's mesh for it"); Picture(); T(!g_drm.stale && !g_drm.use, "and all made anew"); }
        Quick(-400);
        Picture(), T(g_drm.n > 0 && g_drm.drawn == g_drm.n, "used again");
        // a door in the middle of the building, and the row
        DrkBeforeReset(); for (i = 0; i < 6; ++i) Picture();
        T(g_drm.state == DRM_WORK || g_drm.state == DRM_READY, "at work"), M(0xFD5A94) = 2, Picture();
        T(g_drm.state <= DRM_REACH_1 && g_bufN - g_released == made0 + 1, "another room: everything back (%d), begun again", g_bufN - g_released - made0);
        Quick(-400);
        Set("Off"); Quick(40);
        T(g_drm.state == DRM_NONE && !g_drm.w && g_bufN - g_released == made0 + 1 && StockSite() && g_calls == g_refN && !memcmp(g_draw, g_refDraw, sizeof(Draw) * (size_t)g_draws), "the row Off: everything back, the game's calls");
        g_lan.on = 0;
    }
    // the device has no more buffers: the room stays the game's, nothing is lost; a refused bind: the game's own buffers, off, said once
    n0 = g_bufN - g_released, g_lan.on = 1, Set("Ultra"), g_failBuf = 1;
    Quick(60);
    T(g_drm.state == DRM_READY && !g_drm.n && !g_drm.use && !g_drm.w && !g_drmOff && g_bufN - g_released == n0 && g_drkF.ours == g_draws, "no buffer: the game's mesh, the darkness goes on");
    g_failBuf = 0, DrkBeforeReset(); Quick(-400);
    Picture(), T(g_drm.drawn == g_drm.n && g_drm.n, "again");
    for (i = 0; i < g_bufN && &g_buf[i] != (Buf *)g_drm.part[0].vb; ++i) {}
    g_failBind = i, g_anoms = 0, Picture(), g_failBind = 0;
    for (k = wrong = 0; k < g_draws; ++k) wrong += g_draw[k].nv != g_refDraw[k].nv;
    T(g_drmOff && g_anoms == 1 && !wrong && !g_drkFault && g_drkF.ours == g_draws && g_bufN - g_released == n0, "a buffer refused in the draw: the game's own, off, said once (%d)", g_anoms);
    // a fault while it is made
    g_drmOff = g_anoms = 0, M(0x12F6D70) = 0x10, Picture();
    T(!g_drmOff && !g_anoms && !g_drm.use && !g_drkFault && g_drkF.ours == g_draws, "v3.91.1: a wrong pointer: caught, the game's own mesh, nothing is off yet");
    Coll(coll), Quick(-400), Picture();
    T(!g_drmOff && g_drm.n && g_drm.drawn == g_drm.n, "v3.91.1: and the finer floors are back with the right one");
    // a door (v3.91.1): the number is the new room's, the old file is read over: nothing is looked at, nothing is thrown away until the room stands
    {
        BYTE keep[16];
        DWORD old;
        memcpy(keep, coll, 16), VirtualProtect(coll, 16, PAGE_READWRITE, &old);
        M(0xFD6C78) = 0, M(0xFD5A94) = 3, memset(coll, 0xCD, 16);
        for (i = 0; i < 5; ++i) DrkFrame();
        T(!g_drmOff && !g_anoms && !g_drkFault && !g_drm.use && (g_drkRoom.room & 0xFFFF) != 3, "a room being read: its numbers are not taken (room %lX)", g_drkRoom.room);
        memcpy(coll, keep, 16), M(0xFD6C78) = 1, Picture(), Quick(-400), Picture();
        T((g_drkRoom.room & 0xFFFF) == 3 && !g_drmOff && g_drm.n && g_drm.drawn == g_drm.n, "it stands: its finer floors are made");
        M(0xFD5A94) = 1, Picture(), Quick(-400), Picture();
    }
    for (M(0x12F6D70) = 0x10, i = 0; i < 12; ++i) Picture();
    T(g_drmOff && g_anoms == 1 && !g_drkFault && g_drkF.ours == g_draws, "always: only the finer floors stop: %s", g_last);
    // foreign bytes behind our call
    g_drmOff = g_anoms = 0, Coll(coll), *(BYTE *)0x42469A ^= 1, Picture(), *(BYTE *)0x42469A ^= 1;
    T(g_drmOff && g_anoms == 1 && !g_drkFault, "another mod in the drawer: %s", g_last), g_drmOff = 0;
    // every room of the game: made, how long, how much
    {
        WIN32_FIND_DATAA fd;
        HANDLE h = FindFirstFileA("data\\*.bin", &fd);
        double worst = 0, over = 0, all = 0, perMs;
        int rooms = 0, pics = 0, parts = 0, left = 0;
        unsigned bytes = 0;
        char wn[64] = "";
        ULONG64 c0, c1;
        {   // the thread's own cycles: what other programs take of the processor is not ours
            LARGE_INTEGER a, z, f;
            QueryPerformanceFrequency(&f), QueryPerformanceCounter(&a), QueryThreadCycleTime(GetCurrentThread(), &c0);
            do QueryPerformanceCounter(&z); while (z.QuadPart - a.QuadPart < f.QuadPart / 20);
            QueryThreadCycleTime(GetCurrentThread(), &c1), perMs = (double)(c1 - c0) / 50.0;
        }
        do {
            BYTE *const m = RoomFile(fd.cFileName, &coll);
            if (!m || !coll) continue;
            memset(&g_drkRoom, 0, sizeof g_drkRoom), g_drkRoom.model[0] = m, g_drkRoom.room = (DWORD)++rooms, Coll(coll);
            for (i = 0; i < 4000; ++i) {
                double ms;
                const int st = g_drm.state;
                QueryThreadCycleTime(GetCurrentThread(), &c0), DrmFrame(DEV), QueryThreadCycleTime(GetCurrentThread(), &c1), ms = (double)(c1 - c0) / perMs;
                if (i) { if (ms > worst) worst = ms, strcpy_s(wn, sizeof wn, fd.cFileName); if (ms > 1.6) printf("   %s: %.2f ms in step %d\n", fd.cFileName, ms, st); over += ms > 2.0, ++all; }  // (the first gives the room before back)
                if (g_drm.state == DRM_READY && !g_drm.w) break;
            }
            T(g_drm.state == DRM_READY && !g_drmOff && !g_drm.w && (g_drm.n || strstr(g_lastV, "for 0 part")), "%s: %s", fd.cFileName, g_lastV);
            left += !g_drm.n, pics = g_drm.pictures > pics ? g_drm.pictures : pics, parts = g_drm.n > parts ? g_drm.n : parts, bytes = g_drm.bytes > bytes ? g_drm.bytes : bytes;
            DrmDrop();
        } while (FindNextFileA(h, &fd));
        FindClose(h);
        T(g_bufN - g_released == n0, "nothing is left behind");
        T(rooms > 200 && !over, "at most 2 ms a picture (%g of %g pictures over it)", over, all);
        printf("  finer floors: %d rooms (%d need none), at most %d pictures, %d parts, %.2f MB; one picture at most %.2f ms (%s), %g of %g over 2 ms\n", rooms, left, pics, parts, bytes / 1048576.0, worst, wn, over, all);
    }
    g_room = room0, g_door = door0, M(0x12F6D70) = M(0x12F6D74) = M(0x12F6D78) = 0, free(sOut);
}

static LONG WINAPI Crash(EXCEPTION_POINTERS *e)  // (a crash of the test says where: an address of the game or of this exe, out\\dark_host_test.map)
{
    const CONTEXT *c = e->ContextRecord;
    printf("FAIL: fault %08lX at %08lX (eax %08lX ecx %08lX edx %08lX esi %08lX edi %08lX)\n", e->ExceptionRecord->ExceptionCode, c->Eip, c->Eax, c->Ecx, c->Edx, c->Esi, c->Edi);
    fflush(stdout);
    ExitProcess(3);
}
int main(void)
{
    static const BYTE ret0[] = { 0x31, 0xC0, 0x31, 0xD2, 0xC3 };
    unsigned len, i, k, roomParts;
    BYTE *exe = Load("sh4.exe", &len), *f;
    BYTE txt[0x2000];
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
    memcpy((void *)0x4232B0, ret0, 5), memcpy((void *)0x422E40, ret0, 5), memcpy((void *)0x423210, ret0, 5);
    memcpy((void *)0x416B80, "\xC2\x08\x00", 3);  // the game's book of its buffers (a C++ map)
    ((void(__cdecl *)(void))0x402400)();  // the engine chooses its matrix functions ([ED4F50] 0: those without SSE, which take any address)
    for (i = 0; i < 100; ++i) g_devVt[i] = (void *)DTrap;
    for (i = 0; i < 20; ++i) g_bufVt[i] = (void *)DTrap;
    g_devVt[3] = DCoop, g_devVt[23] = DMakeVb, g_devVt[24] = DMakeVb, g_devVt[50] = D3, g_devVt[61] = DTex, g_devVt[63] = DTss, g_devVt[71] = DDip, g_devVt[75] = DMakeVs;
    g_devVt[76] = DVs, g_devVt[77] = DGetVs, g_devVt[78] = DDelVs, g_devVt[79] = DVsc, g_devVt[83] = DStream, g_devVt[85] = DIdx;
    g_bufVt[2] = BRelease, g_bufVt[11] = BLock, g_bufVt[12] = BUnlock, g_devObj.vt = g_devVt, DEV = &g_devObj;
    g_out = (float *)malloc(12 * OUT_MAX), g_refOut = (float *)malloc(12 * OUT_MAX);
    ((void(__cdecl *)(void))0x4050D0)();  // the game makes its shaders
    T(g_made > 100 && M(0x5EAFD0) >= 100, "the game's own shaders are made: %d", g_made);
    f = Load("data\\hs01.bin", &len);
    if (!f || !(g_room = FindModel(f, len, 0))) { printf("FAIL: the game's hs01.bin is not there\n"); return 1; }
    {   // a door: a flat grey prop with a bone (a quarter turn), made from the room's first part
        const int o = DsI(g_room + 8), p = o + DsI(g_room + o + 4), r = p + DsI(g_room + p + 8), end = r + 0x28 + DsI(g_room + r + 0x78) + 24 * DsI(g_room + r + 0x24), ie = r + DsI(g_room + r + 0x74) + 2 * DsI(g_room + r + 0x20);
        const int size = (end > ie ? end : ie) + 64, mo = DsI(g_room + 0x14);
        g_door = (BYTE *)calloc(1, (size_t)size + 64 + 1024);
        memcpy(g_door, g_room, (size_t)size);
        *(int *)(g_door + o) = 1, *(int *)(g_door + p) = 0, *(int *)(g_door + 0xC) = 0, *(int *)(g_door + 0x14) = size, memcpy(g_door + size, g_room + mo, 64), memcpy(g_door + size + 64, kPart, 64), *(short *)(g_door + p + 0x18) = 1;
        for (i = 0; (int)i < DsI(g_door + r + 0x24); ++i) *(DWORD *)(g_door + r + 0x28 + DsI(g_door + r + 0x78) + 24 * i + 12) = 0xFFC0C0C0;
        g_bone[2] = 1, g_bone[5] = 1, g_bone[8] = -1, g_bone[12] = 120, g_bone[13] = -10, g_bone[14] = 60, g_bone[15] = 0;
    }
    M(0xFD6C5C) = (DWORD)(ULONG_PTR)g_room, M(0xFD5A90) = 5, M(0xFD5A94) = 1, M(0xFD5C20) = 0, M(0xFD6C78) = 1;  // (the room is drawn)
    roomParts = (unsigned)(DsI(g_room + DsI(g_room + 8)) + (DsI(g_room + 0xC) ? DsI(g_room + DsI(g_room + 0xC)) : 0));

    // 1. Off: not one byte, and the picture to compare with
    memcpy(txt, (void *)0x424000, sizeof txt);
    g_ini[0] = 0, DrkInstall();
    T(StockSite() && !g_pokes && !g_logs && !g_anoms, "missing key: nothing patched, nothing said");
    Picture(), Picture();  // (the first makes the buffers)
    g_refN = g_calls, memcpy(g_ref, g_call, sizeof g_ref), g_refDraws = g_draws, memcpy(g_refDraw, g_draw, sizeof g_draw), memcpy(g_refOut, g_out, 12 * (size_t)g_outN);
    T(g_draws == (int)roomParts + 1 && g_outN > 1000, "the game's loop drew the room and the door: %d of %u parts, %d vertices", g_draws, roomParts + 1, g_outN);
    for (i = 0; (int)i < g_draws; ++i) T(g_draw[i].vs == M(0x5EAFD0), "with the game's shader");
    Set("Off"), Picture();
    T(StockSite() && !g_pokes && SameAsGame(), "Off: the same calls");
    Set("dim"), Picture();
    T(StockSite() && !g_pokes && SameAsGame() && strstr(g_last, "not a value"), "nonsense: Off, and said");

    // 2. a step, eased in; every part through ours, place / fog / texture to the bit the game's, the colour the rule's
    Set("High");
    T(!StockSite() && DrkSiteOurs(0) && DrkSiteOurs(1) && g_pokes == 2 && g_drkIn, "High: our two calls");
    Picture();
    T(g_drkF.ours == g_draws, "all parts through ours: %d of %d", g_drkF.ours, g_draws);
    T(!memcmp(g_out, g_refOut, 12 * (size_t)g_outN), "the ease starts at the game's own light");
    for (i = 0; i < 5; ++i) Picture();
    T(g_drkNow.b < .9f && g_drkNow.b > .5f, "on its way (%f)", g_drkNow.b);
    for (i = 0; i < 40; ++i) Picture();
    T(!memcmp(&g_drkNow, &kDsLook[DS_HIGH], sizeof g_drkNow), "there after half a second");
    T(strstr(g_lastV, "stage 5 room 1") && strstr(g_lastV, "median"), "the room's line: %s", g_lastV);
    printf("  %s\n", g_lastV);
    {
        int at = 0, others = 0, j;
        float worst = 0;
        for (i = 0; (int)i < g_calls; ++i) if (g_call[i].m != 76 && !(g_call[i].m == 79 && g_call[i].a[0] == DS_C0)) T(!memcmp(&g_call[i], &g_ref[i - (unsigned)others], sizeof(Call)) || g_call[i].m == 76, "call %u is the game's", i); else if (g_call[i].m == 79) ++others;
        T(others == g_draws && g_calls == g_refN + others, "one more call a part: our constants (%d for %d parts)", others, g_draws);
        for (k = 0; (int)k < g_draws; ++k) {
            T(g_draw[k].vs == g_drkVs && g_draw[k].posSum == g_refDraw[k].posSum, "part %u: place, fog, texture place and alpha are the game's", k);
            if ((int)k == g_draws - 1) break;
            for (j = 0; j < g_draw[k].nv; ++j, ++at) {
                const float *r = g_refOut + 3 * at, *o = g_out + 3 * at, m = DsMax3(r[0], r[1], r[2]), w = DsFactor(&kDsLook[DS_HIGH], DsCurve(&g_drkRoom.st, m), 0);
                for (i = 0; i < 3; ++i) if (fabsf(o[i] - r[i] * w) > worst) worst = fabsf(o[i] - r[i] * w);
            }
        }
        T(worst < 1.0f / 1024, "the room's colours are the rule's (%f)", worst);
        T(g_out[3 * at] == g_refOut[3 * at] * .14f, "the door's one flat grey does not shine: %f, the game's %f", g_out[3 * at], g_refOut[3 * at]);
    }
    // 3. a listed lamp by the door (flat: it counts), a candle in the room (counts everywhere, full light)
    {
        float *s = MF(0x12E4280 + 0xC0 * 3);
        BYTE *e = (BYTE *)0x10A28E0;
        const BYTE *r = g_door + DsI(g_door + 8);
        const BYTE *p = r + DsI(r + 4), *dr = p + DsI(p + 8), *v = dr + 0x28 + DsI(dr + 0x78);
        float at[3], q[3];
        int doorAt = 0;
        for (k = 0; (int)k < g_draws - 1; ++k) doorAt += g_draw[k].nv;
        for (i = 0; i < 3; ++i) q[i] = DsF(v) * kPart[i] + DsF(v + 4) * kPart[4 + i] + DsF(v + 8) * kPart[8 + i] + kPart[12 + i];
        for (i = 0; i < 3; ++i) at[i] = q[0] * g_bone[i] + q[1] * g_bone[4 + i] + q[2] * g_bone[8 + i] + g_bone[12 + i];  // the door's first corner in the world
        {   // our first three rows take a corner to the same world as the game's own matrix (c7 .. c10 = part x world x camera)
            float w[4] = { 0, 0, 0, 1 }, c;
            for (i = 0; i < 3; ++i) w[i] = DsF(v) * g_c[DS_C0 + i][0] + DsF(v + 4) * g_c[DS_C0 + i][1] + DsF(v + 8) * g_c[DS_C0 + i][2] + g_c[DS_C0 + i][3], T(fabsf(w[i] - at[i]) < .01f, "world %u: %f, should be %f", i, w[i], at[i]);
            for (i = 0; i < 4; ++i) {
                c = w[0] * kCam[i] + w[1] * kCam[4 + i] + w[2] * kCam[8 + i] + w[3] * kCam[12 + i];
                T(fabsf(c - (DsF(v) * g_c[7 + i][0] + DsF(v + 4) * g_c[7 + i][1] + DsF(v + 8) * g_c[7 + i][2] + g_c[7 + i][3])) < .05f, "the game's own matrix agrees, row %u", i);
            }
        }
        s[0] = s[1] = s[2] = 1, memcpy(s + 8, at, 12), *(int *)(s + 12) = 3, s[14] = 900, ((BYTE *)s)[0xB8] = 1;
        Picture();
        T(g_drkF.lamps == 1 && g_drkF.most == 1 && fabsf(g_out[3 * doorAt] - g_refOut[3 * doorAt] * .48f) < 1e-3f, "the lamp lights the turned door where it hangs: %f of %f", g_out[3 * doorAt], g_refOut[3 * doorAt]);
        ((BYTE *)s)[0xB8] = 0, Picture();
        T(!g_drkF.lamps && g_out[3 * doorAt] == g_refOut[3 * doorAt] * .14f, "an event takes the lamp away: dark at once");
        *(int *)e = 2, memcpy(e + 0x10, at, 12), M(0x10A1EB4) = 1, Picture();
        T(g_drkF.candles == 1 && fabsf(g_out[3 * doorAt] - g_refOut[3 * doorAt]) < 1e-3f, "a candle there: the game's full light: %f", g_out[3 * doorAt]);
        T(g_drkF.most == 1 && memcmp(g_out, g_refOut, 12 * (size_t)g_outN), "... and only there");
        *(const BYTE **)(e + 4) = (const BYTE *)4, Picture();
        T(!g_drkF.candles && !g_drkFault, "a candle whose owner is gone is left out");
        *(int *)e = 0, *(DWORD *)(e + 4) = 0, M(0x10A1EB4) = 0;
        // round 2: the same light as the player's burning Torch: full light at every step, in a room with baked light too
        ((BYTE *)s)[0xB8] = 1, Picture();
        for (k = 0, i = 0; (int)k < doorAt; ++k) i += g_out[3 * k] > g_refOut[3 * k] * .49f && g_refOut[3 * k] > .1f && DsCurve(&g_drkRoom.st, DsMax3(g_refOut[3 * k], g_refOut[3 * k + 1], g_refOut[3 * k + 2])) < .5f;
        T(i == 0 && g_drkF.lamps == 1 && !g_drkF.own, "a room lamp gives a baked room no pool");
        M(0x10A5090) = 0x10A5040, M(0x10A5094) = 3, Picture();
        T(g_drkF.own == 1 && !g_drkF.lamps && fabsf(g_out[3 * doorAt] - g_refOut[3 * doorAt]) < 1e-3f, "a burning Torch by the door: the game's full light: %f of %f", g_out[3 * doorAt], g_refOut[3 * doorAt]);
        {   // ... and on a dark vertex of the room itself, which has baked light
            const int o = DsI(g_room + 8), q = o + DsI(g_room + o + 4), rm = q + DsI(g_room + q + 8);
            const BYTE *const rv = g_room + rm + 0x28 + DsI(g_room + rm + 0x78);
            for (k = 0; (int)k < g_draw[0].nv && !(g_refOut[3 * k] > .1f && DsCurve(&g_drkRoom.st, DsMax3(g_refOut[3 * k], g_refOut[3 * k + 1], g_refOut[3 * k + 2])) < .1f); ++k) {}
            T((int)k < g_draw[0].nv, "a dark vertex"), memcpy(s + 8, rv + 24 * k, 12), Picture();
            T(fabsf(g_out[3 * k] - g_refOut[3 * k]) < 1e-3f, "the Torch lights a room with baked light: %f of %f", g_out[3 * k], g_refOut[3 * k]);
            M(0x10A5094) = 5, Picture();
            T(g_out[3 * k] < g_refOut[3 * k] * .2f, "a room lamp there does not: %f of %f", g_out[3 * k], g_refOut[3 * k]);
        }
        M(0x10A5094) = 5, Picture();
        T(!g_drkF.own && g_drkF.lamps == 1, "another number in the list: that one is a room lamp");
        M(0x10A5090) = 0, M(0x10A5094) = 3, Picture();
        T(!g_drkF.own && g_drkF.lamps == 1, "the Torch is out: no light of the player's own");
        ((BYTE *)s)[0xB8] = 0, M(0x10A5094) = 0;
    }
    {  // v3.99.0 JOIN: (the step before it back again)
        const int step = g_drkLevel;
        const LONG q = g_drkQ;
        Daylight(), DrkTake(step, 1), g_drkQ = q, Picture();
    }
    // 4. the gates: then every call is the game's
    for (i = 0; i < 14; ++i) {
        g_filter = (int)i, Picture();
        if (DkGate((int)i)) T(g_drkF.ours == g_draws, "filter %u keeps the darkness", i); else T(SameAsGame(), "filter %u lifts it", i);
    }
    g_filter = 0;
    T(!DkGate(DK_F_THERMAL), "Thermal is among them");
    M(0xFD5C20) = 1, Picture(), T(g_drkF.ours == g_draws, "a cut-scene is as dark as play");
    g_filter = DK_F_THERMAL, g_cutOff = 1, Picture(), T(g_drkF.ours == g_draws, "a cut-scene without filters too"), g_filter = g_cutOff = 0;
    M(0xFD5C20) = 2, Picture(), T(SameAsGame(), "a 3D view in a menu stays lit");
    M(0x107BF54) = 1, M(0x107BF5C) = 0x1234, Picture(), T(SameAsGame(), "an overlay we do not know: lit");
    g_mfOpen = 1, Picture(), T(g_drkF.ours == g_draws, "the world behind the floating menu");
    g_mfOpen = 0, M(0x107BF5C) = 0x50A5A0, Picture(), T(g_drkF.ours == g_draws, "... behind a message");
    M(0x107BF54) = 0, M(0xFD5C20) = 0, g_play = 0, Picture(), T(SameAsGame(), "outside the running game: lit"), g_play = 1;
    {  // 4a. v3.101.1 SCENE: a cutscene is no darker than Low, from its first picture to its last
        const int step = g_drkLevel;
        const LONG q = g_drkQ;
        int v;
        for (v = DS_OFF; v < DS_N; ++v) {
            const DsLook *const in = &kDsLook[v > DS_LOW ? DS_LOW : v];
            DrkTake(v, 1), Picture(), T(!memcmp(&g_drkNow, &kDsLook[v], sizeof(DsLook)), "play: %s as chosen", kDsName[v]);
            M(0xFD5C20) = 1, Picture(), T(!memcmp(&g_drkNow, in, sizeof *in) && (v ? g_drkF.ours == g_draws : SameAsGame()), "%s: the scene's first picture", kDsName[v]);
            M(0xFD5C20) = 2, M(0x107BF54) = 1, M(0x107BF5C) = 0x50A5A0, Picture(), T(!memcmp(&g_drkNow, in, sizeof *in), "%s: the pause over the scene", kDsName[v]);
            M(0x107BF54) = 0, M(0xFD5C20) = 1, Picture(), T(!memcmp(&g_drkNow, in, sizeof *in), "%s: the scene goes on", kDsName[v]);
            M(0xFD5C20) = 0, Picture(), T(!memcmp(&g_drkNow, &kDsLook[v], sizeof(DsLook)), "%s: play again, at once", kDsName[v]);
        }
        M(0xFD5C20) = 1, DrkTake(DS_PITCH, 1), Picture(), DrkTake(DS_OFF, 0);
        for (v = 0; v < 30; ++v) Picture();
        T(!memcmp(&g_drkNow, &kDsLook[DS_OFF], sizeof(DsLook)), "the row still works in a scene");
        M(0xFD5C20) = 0, Picture(), T(!memcmp(&g_drkNow, &kDsLook[DS_OFF], sizeof(DsLook)), "and stays after it");
        DrkTake(step, 1), g_drkQ = q, Picture();
    }
    // 4b. round 2: a room the game lights itself (the forest after the Apartment World): 0x4246D0 with point lights, its own shaders
    {
        static float light[2][16];
        BYTE *const hsRoom = g_room, *const door = g_door;
        int at = 0, vtx = 0, j;
        float worst = 0, lamp = 0;
        BYTE *fr = Load("data\\fr02.bin", &len);
        T(fr && (g_room = FindModel(fr, len, 0)) && (g_room[0x1C] & 1), "a forest room with the lit flag");
        M(0xFD6C5C) = (DWORD)(ULONG_PTR)g_room, M(0xFD5A90) = 3, g_door = NULL, g_lit = 3;
        for (i = 0; i < 2; ++i) { for (j = 0; j < 16; ++j) light[i][j] = .4f; M(0xF28EE0 + 4 * i) = (DWORD)(ULONG_PTR)light[i]; }
        M(0xF28EF0) = 2, M(0xED8610) = 1;
        Set("Off"); for (i = 0; i < 40; ++i) Picture();
        T(StockSite() && g_draws > 3 && g_draw[0].vs != M(0x5EAFD0) && g_draw[0].vs >= 100, "the game's own lit shader draws %d parts", g_draws);
        g_refN = g_calls, memcpy(g_ref, g_call, sizeof g_ref), g_refDraws = g_draws, memcpy(g_refDraw, g_draw, sizeof g_draw), memcpy(g_refOut, g_out, 12 * (size_t)g_outN), vtx = g_outN;
        Set("High"); for (i = 0; i < 40; ++i) Picture();
        T(g_drkF.lit == g_draws && g_drkF.ours == g_draws && g_outN == vtx, "all lit parts through ours: %d of %d", g_drkF.ours, g_draws);
        for (k = 0; (int)k < g_draws; ++k) {
            const BYTE *vb = g_buf[0].p; (void)vb;
            T(g_draw[k].vs != g_refDraw[k].vs && g_draw[k].posSum == g_refDraw[k].posSum, "lit part %u: place, fog, texture place and alpha are the game's", k);
        }
        for (at = 0; at < vtx; ++at) for (j = 0; j < 3; ++j) {
            const float o = g_out[3 * at + j], q = g_refOut[3 * at + j];
            if (o > q * .4801f + 1e-4f || o < q * .1399f - 1e-4f) worst = 1;
        }
        T(!worst, "what the game lit lies between the room's and the lamps' share");
        {   // a lamp of the list where the first vertex is: it counts, for its light is in the picture
            float *s = MF(0x12E4280);
            const int o = DsI(g_room + 8), p = o + DsI(g_room + o + 4), dr = p + DsI(g_room + p + 8);
            const BYTE *v = g_room + dr + 0x28 + DsI(g_room + dr + 0x78);
            s[0] = s[1] = s[2] = 1, memcpy(s + 8, v, 12), *(int *)(s + 12) = 3, s[14] = 900, ((BYTE *)s)[0xB8] = 1, Picture();
            lamp = g_out[0] / g_refOut[0];
            T(!g_drkRoom.st.flat && fabsf(lamp - .48f) < .002f, "a lamp in a lit room keeps the lamps' share: %f", lamp);
            ((BYTE *)s)[0xB8] = 0;
        }
        g_filter = DK_F_THERMAL, Picture(), T(SameAsGame(), "Thermal: the game's calls"), g_filter = 0;
        g_failMake = 1, DrkBeforeReset(), Picture(), T(SameAsGame(), "no shader: the game's picture"), g_failMake = 0, g_drkFails = 0;
        Set("Off"); for (i = 0; i < 40; ++i) Picture();
        T(StockSite() && SameAsGame() && !memcmp(txt, (void *)0x424000, sizeof txt), "Off: every byte and every call the game's");
        // 4c. Room 302's living room: two windows, the street outside
        fr = Load("data\\rl00a.bin", &len);
        T(fr && (g_room = FindModel(fr, len, 0)), "Room 302"), M(0xFD6C5C) = (DWORD)(ULONG_PTR)g_room, M(0xFD5A90) = 1, M(0xFD5A94) = 1, g_lit = 0;
        for (i = 0; i < 2; ++i) Picture();
        memcpy(g_refOut, g_out, 12 * (size_t)g_outN), Set("Ultra"); for (i = 0; i < 40; ++i) Picture();
        T(g_drkRoom.st.flat && g_drkRoom.view >= 4 && g_drkF.windows == 2 && g_drkF.ours == g_draws, "its windows: %d, parts of the street: %d", g_drkF.windows, g_drkRoom.view);
        printf("  %s\n", g_lastV);
        for (at = 0, worst = 0, i = 0; at < g_outN; ++at) { const float q = g_refOut[3 * at] > .02f ? g_out[3 * at] / g_refOut[3 * at] : 0; if (q > worst) worst = q; i += q > .299f; }
        T(worst < .3003f && i > 300, "Ultra: nothing above 30 %% of what the game draws (%f); %u vertices of street and window at 30 %%", worst, i);
        {   // the street itself, part by part (list 0, then list 1, as drawn): the lamps' share everywhere, not only near a window
            int streets = 0, dim = 0;
            for (k = 0, at = 0, j = 0; j < 2; ++j) {
                const int o = DsI(g_room + 8 + 4 * j);
                const BYTE *p = o ? g_room + o + DsI(g_room + o + 4) : NULL;
                int left = o ? DsI(g_room + o) : 0;
                for (; left > 0; --left, p += DsI(p), at += g_draw[k++].nv) {
                    const float *bx = (const float *)(p + DsI(p + 0x14));
                    if (!DsI(p + 0x14) || !DsOutside(DsHomeOf(1, 1), bx, bx + 4)) continue;
                    for (++streets, i = 0; (int)i < g_draw[k].nv; ++i) dim += fabsf(g_out[3 * (at + (int)i)] - g_refOut[3 * (at + (int)i)] * .30f) > 1e-3f;
                }
            }
            T((int)k == g_draws && streets == g_drkRoom.view && streets >= 4 && !dim, "the street in the window: %d parts, %d vertices not at the lamps' share", streets, dim);
        }
        for (j = 1; j <= 10; j += 9) {  // v3.102.0 SC302: Room 302's own cutscenes (stage 1 and 0x0A): dark at most as Low, whatever Cutscene Filter says
            M(0xFD5A90) = (DWORD)j, Picture(), Picture();
            for (g_cutOff = 0; g_cutOff < 2; ++g_cutOff) {
                M(0xFD5C20) = 1, Picture(), T(!memcmp(&g_drkNow, &kDsLook[DS_LOW], sizeof(DsLook)) && g_drkF.ours == g_draws, "stage %d, Cutscene Filter %d: a cutscene at Low", (int)j, !g_cutOff);
                g_filter = DK_F_THERMAL, Picture(), T(g_cutOff ? g_drkF.ours == g_draws : !memcmp(g_refOut, g_out, 12 * (size_t)g_outN), "stage %d, Cutscene Filter %d: under Thermal Vision", (int)j, !g_cutOff), g_filter = 0;
                M(0xFD5C20) = 0, Picture(), T(!memcmp(&g_drkNow, &kDsLook[DS_ULTRA], sizeof(DsLook)) && g_drkF.ours == g_draws, "stage %d: play again", (int)j);
            }
            g_cutOff = 0;
        }
        M(0xFD5A90) = 1, Picture(), Picture();
        for (i = 0; i < 7; ++i) { float *s = MF(0x12E4280 + 0xC0 * i); s[0] = 1, s[8] = 300 + 100.0f * i, s[9] = -300, s[10] = 0, *(int *)(s + 12) = 3, s[14] = 900, ((BYTE *)s)[0xB8] = 1; }
        Picture(), T(g_drkF.lamps == 7 && g_drkF.windows == 2 && g_drkF.most == 8, "seven lamps and two windows: eight pools for a part that spans the flat, not four (%d)", g_drkF.most);
        for (i = 0; i < 7; ++i) ((BYTE *)MF(0x12E4280 + 0xC0 * i))[0xB8] = 0;
        M(0xFD5A94) = 3, Picture(), T(!g_drkF.windows && !g_drkRoom.view, "another room: no window");
        // back to the hospital room
        g_room = hsRoom, g_door = door, M(0xFD6C5C) = (DWORD)(ULONG_PTR)g_room, M(0xFD5A90) = 5, M(0xFD5A94) = 1, M(0xF28EF0) = 0, M(0xED8610) = 0;
        Set("Off"); for (i = 0; i < 40; ++i) Picture();
        g_refN = g_calls, memcpy(g_ref, g_call, sizeof g_ref), g_refDraws = g_draws, memcpy(g_refDraw, g_draw, sizeof g_draw), memcpy(g_refOut, g_out, 12 * (size_t)g_outN);
        Set("High"); for (i = 0; i < 40; ++i) Picture();
    }
    // 5. a device reset: freed, made again
    DrkBeforeReset(), Picture(), k = (unsigned)g_made, g_deleted = 0, DrkBeforeReset();
    T(g_deleted == 1 && !g_drkVs, "freed before the reset"), DrkBeforeReset(), T(g_deleted == 1, "... once");
    g_lost = 1, Picture(), T(SameAsGame() && !g_drkFails && !g_drkFault, "a lost device: the game's drawing, no failure counted");
    g_lost = 0, Picture(), T(g_made == (int)k + 1 && g_drkF.ours == g_draws, "made again");
    // 5b. v3.91 DFIX: another device at the same address, without a reset: one picture is the game's, then ours again
    g_badVs = g_drkVs, Picture();
    for (k = 0; (int)k < g_draws; ++k) T(g_draw[k].vs == M(0x5EAFD0) && g_draw[k].sum == g_refDraw[k].sum, "a shader the device does not know: the game's part");
    k = (unsigned)g_made;
    T(g_drkFails == 1 && !g_drkFault && !g_drkVs, "a device that does not know our shader: the game's picture, one failure (%d)", g_drkFails);
    for (i = 0; i < 4; ++i) Picture();
    T(g_made == (int)k + 1 && g_drkF.ours == g_draws && g_drkFails == 1 && !g_drkFault, "... then made anew and used (%d failures)", g_drkFails);
    g_badVs = 0, g_drkFails = 0;
    // 6. Off again: eased out, then the game's bytes and calls
    Set("Off"), Picture();
    T(!StockSite() && g_drkF.ours == g_draws, "still fading");
    for (i = 0; i < 40; ++i) Picture();
    T(StockSite() && !memcmp(txt, (void *)0x424000, sizeof txt) && SameAsGame() && !g_drkIn, "Off: every byte back, every call the game's");
    // 7. the price (no shading in the stand-in, the loop itself)
    g_shade = 0;
    {
        double off = 1e9, on = 1e9, scan, u;
        LARGE_INTEGER a, z, q;
        for (i = 0; i < 9; ++i) if ((u = Us(400)) < off) off = u;
        Set("Ultra");
        for (i = 0; i < 6; ++i) { float *s = MF(0x12E4280 + 0xC0 * i); s[0] = 1, s[8] = 200.0f * i, *(int *)(s + 12) = 3, s[14] = 900, ((BYTE *)s)[0xB8] = 1; }
        for (i = 0; i < 9; ++i) if ((u = Us(400)) < on) on = u;
        T(g_drkF.ours == g_draws, "bench: ours");
        QueryPerformanceFrequency(&q), QueryPerformanceCounter(&a), memset(&g_drkRoom, 0, sizeof g_drkRoom), DrkRoom(), QueryPerformanceCounter(&z), scan = 1000.0 * (double)(z.QuadPart - a.QuadPart) / (double)q.QuadPart;
        printf("  price: %d parts, %.1f us a picture without, %.1f with: %.2f us a part; the statistics of a room %.2f ms once (%d triangles)\n", g_draws, off, on, (on - off) / g_draws, scan, g_drkRoom.h.tris);
        T((on - off) / g_draws < 5.0, "under 5 us a part: %f", (on - off) / g_draws);
        for (i = 0; i < 6; ++i) ((BYTE *)MF(0x12E4280 + 0xC0 * i))[0xB8] = 0;
    }
    g_shade = 1;
    // 8. the device refuses: the game's drawing at once, off after three times, said
    g_failConst = 1, g_logs = g_anoms = 0;
    for (i = 0; i < 4; ++i) {
        Picture();
        for (k = 0; (int)k < g_draws; ++k) T(g_draw[k].vs == M(0x5EAFD0) && g_draw[k].sum == g_refDraw[k].sum, "refused constants: the game's part");
    }
    T(g_drkFault && g_anoms == 1 && StockSite() && SameAsGame(), "off for the session, the bytes back, one line: %d", g_anoms);
    g_failConst = 0, g_drkFault = g_drkFails = 0;
    DrkBeforeReset(), g_failMake = 1, g_anoms = 0, InterlockedExchange(&g_drkLevel, 0), Set("Low");
    for (i = 0; i < 4; ++i) Picture(), T(SameAsGame(), "no shader: the game's picture");
    T(g_drkFault && g_anoms == 1 && StockSite(), "off for the session, said once");
    // 9. a fault in ours: the game draws on
    g_failMake = 0, g_drkFault = g_drkFails = g_anoms = 0, InterlockedExchange(&g_drkLevel, 0), Set("Low"), Picture();
    T(!g_drkFault && g_drkF.ours == g_draws, "on again");
    M(0xFD6C5C) = 0x10, Picture();
    T(g_drkFault && g_anoms == 1 && strstr(g_last, "fault") && StockSite() && SameAsGame(), "a wrong pointer: caught, off, the picture the game's");
    M(0xFD6C5C) = (DWORD)(ULONG_PTR)g_room;
    // 10. foreign bytes, no reset hook: nothing is written
    g_drkFault = g_anoms = 0, InterlockedExchange(&g_drkLevel, 0), M(0x424682) += 0x10, k = (unsigned)g_pokes, Set("Low");
    T(g_drkRefused && g_anoms == 1 && (int)k == g_pokes && !g_drkIn, "another mod's call there: left alone, said once"), M(0x424682) -= 0x10;
    g_drkRefused = g_anoms = 0, InterlockedExchange(&g_drkLevel, 0), M(0x4247C6) += 0x10, Set("Low");
    T(g_drkRefused && g_anoms == 1 && (int)k == g_pokes && !g_drkIn, "... at the lit rooms' call: the same"), M(0x4247C6) -= 0x10;
    g_drkRefused = g_anoms = 0, InterlockedExchange(&g_drkLevel, 0), g_failPoke = 0x4247C5, Set("Low");
    T(g_drkRefused && g_anoms == 1 && StockSite() && !g_drkIn, "the second place cannot be written: the first is the game's again");
    // v3.91 DFIX: ... and the first cannot be put back either: it stays ours, passes the game's choice on, is not called done, and is tried again
    g_drkRefused = g_anoms = 0, InterlockedExchange(&g_drkLevel, 0), g_oncePoke = 0x424681, Set("Low");
    T(g_drkRefused && g_anoms == 1 && g_drkIn == 1 && DrkSiteOurs(0) && !strstr(g_last, "bytes are back"), "no way back for the first place: said as it is (%d): %s", g_drkIn, g_last);
    for (i = 0; i < 3; ++i) Picture(), T(!g_drkF.ours && SameAsGame(), "refused: the game's picture through our call");
    g_oncePoke = 0, g_onceN = 0, Picture(), T(StockSite() && !g_drkIn && g_anoms == 1, "put back as soon as it can be");
    g_drkRefused = g_anoms = 0, InterlockedExchange(&g_drkLevel, 0), g_failPoke = 0, Set("Low");
    T(DrkSiteOurs(0) && DrkSiteOurs(1), "both ours"), g_failPoke = 0x4247C5, Set("Off");
    for (i = 0; i < 40; ++i) Picture();
    T(g_drkIn == 2 && !DrkSiteOurs(0) && DrkSiteOurs(1) && !g_anoms && !g_drkRefused, "one place cannot be put back now: tried again, nobody blamed");
    T(!strstr(g_last, "is back"), "... and not called done: %s", g_last);
    ++g_fxFrame, g_failPoke = 0, DrkFrame(), T(StockSite() && !g_drkIn && !g_anoms && !g_drkRefused && strstr(g_last, "is back"), "the next part drawn there: done");
    Set("Low"), g_failPoke = 0x4247C5, Set("Off");
    for (i = 0; i < 40; ++i) Picture();
    T(g_drkIn == 2, "once more"), g_failPoke = 0, Set("Low"), T(g_drkIn == 3 && DrkSiteOurs(0) && DrkSiteOurs(1) && !g_anoms, "on again: both places, not one");
    Set("Off");
    for (i = 0; i < 40; ++i) Picture();
    T(StockSite() && !g_drkIn, "and out");
    k = (unsigned)g_pokes;  // (from here on nothing may be written)
    g_drkRefused = g_anoms = 0, InterlockedExchange(&g_drkLevel, 0), g_ppResetHook = 0, Set("Low");
    T(g_drkRefused && g_anoms == 1 && (int)k == g_pokes && StockSite(), "no reset hook: not started"), g_ppResetHook = 1;
    // 11. the game's room shader is another one
    g_drkRefused = g_anoms = 0, DrkBeforeReset(), InterlockedExchange(&g_drkLevel, 0), M(0x5D5968) = 0xFFFE0100, g_shade = 0, Set("Low"), Picture(), M(0x5D5968) = 0xFFFE0101, g_shade = 1;
    T(g_drkFault && g_anoms == 1 && StockSite(), "a shader we do not know: off, said once"), Picture(), T(SameAsGame(), "the game's picture");
    // 12. a start with a step in the ini is dark from the first picture
    g_drkFault = 0, InterlockedExchange(&g_drkLevel, 0), strcpy(g_ini, "4"), DrkInstall(), Picture();
    T(g_drkF.ours == g_draws && !memcmp(&g_drkNow, &kDsLook[DS_ULTRA], sizeof g_drkNow), "no flash of light at the start");
    // v3.91 DROW: one key. No DarkLevel: the old row's word at its matching step; DarkLevel wins; the row is told; its own change drives
    { static const char *const kO[4] = { "Off", "Low", "High", "Pitch Black" }; static const int kW[4] = { DS_OFF, DS_LOW, DS_MEDIUM, DS_ULTRA };
      int i; for (i = 0; i < 4; ++i) { strcpy(g_oldIni, kO[i]), Set(""); T(g_drkLevel == kW[i] && g_shown == kW[i], "old %s -> %s (%d, %d)", kO[i], kDsName[kW[i]], (int)g_drkLevel, g_shown); } }
    Set("High"), T(g_drkLevel == DS_HIGH, "DarkLevel wins over the old key"), g_oldIni[0] = 0;
    DrkRowSet(DS_LOW), T(g_drkLevel == DS_LOW, "the row drives the drawing");
    T(!DrkRowWhy(), "not grey");
    g_ppResetHook = 0, g_ppOn = 0, T(DrkRowWhy() && strstr(DrkRowWhy(), "PostEffects=0") && strlen(DrkRowWhy()) <= 40, "PostEffects=0: grey, with its reason");
    g_ppOn = 1, T(DrkRowWhy() && strstr(DrkRowWhy(), "Off this session"), "the hook could not be placed: grey"), g_ppResetHook = 1;
    // 13. v3.91 PITCH: the carried light at every step, and Pitch Black
    {
        static float s_a[3 * 100000], s_b[3 * 100000];
        const BYTE *const pr = g_door + DsI(g_door + 8), *const pp = pr + DsI(pr + 4), *const dr = pp + DsI(pp + 8), *const v = dr + 0x28 + DsI(dr + 0x78);
        float at[3], q[3], worst;
        int j, doorAt = 0, lv, with, wrong, made;
        BYTE *const e = (BYTE *)0x10A28E0;
        float *const s = MF(0x12E4280 + 0xC0 * 3);
        g_drkFault = g_drkFails = g_drkRefused = g_anoms = 0, InterlockedExchange(&g_drkLevel, 0), Set("Ultra");
        for (i = 0; i < 40; ++i) Picture();
        for (k = 0; (int)k < g_draws - 1; ++k) doorAt += g_draw[k].nv;
        for (i = 0; i < 3; ++i) q[i] = DsF(v) * kPart[i] + DsF(v + 4) * kPart[4 + i] + DsF(v + 8) * kPart[8 + i] + kPart[12 + i];
        for (i = 0; i < 3; ++i) at[i] = q[0] * g_bone[i] + q[1] * g_bone[4 + i] + q[2] * g_bone[8 + i] + g_bone[12 + i];
        T(g_outN < 100000 && g_lanAsked > 0, "the lantern is asked for");
        for (lv = DS_LOW; lv < DS_PITCH; ++lv) {
            Set(kDsName[lv]), memset(&g_lan, 0, sizeof g_lan);
            for (i = 0; i < 40; ++i) Picture();
            for (i = 0, wrong = 0; (int)i < g_calls; ++i) wrong += g_call[i].m == 79 && g_call[i].a[0] >= 40 && (g_call[i].a[0] != 74 || g_call[i].a[1] != 18);
            T(!wrong && g_drkF.ours == g_draws, "%s without a lantern: the same one upload, c74 to c91", kDsName[lv]);
            memcpy(s_a, g_out, 12 * (size_t)g_outN);
            g_lan.on = 1, g_lan.r = 450, memcpy(g_lan.p, at, 12), g_lan.rgb[0] = .8f, g_lan.rgb[1] = .6f, g_lan.rgb[2] = .4f, g_lanAsked = 0, Picture();
            T(g_lanAsked == 1, "once a picture");
            T(fabsf(g_out[3 * doorAt] - s_a[3 * doorAt] - .8f) < 1e-3f && fabsf(g_out[3 * doorAt + 2] - s_a[3 * doorAt + 2] - .4f) < 1e-3f, "%s: the lantern at the door adds its colour: %f to %f", kDsName[lv], g_out[3 * doorAt], s_a[3 * doorAt]);
            for (i = 0, with = 0, wrong = 0; (int)i < g_calls; ++i) if (g_call[i].m == 79 && g_call[i].a[0] >= 40) with += g_call[i].a[1] == 20, wrong += g_call[i].a[0] != 74 || (g_call[i].a[1] != 20 && g_call[i].a[1] != 18);
            T(with > 0 && with < g_draws && !wrong, "only the parts it reaches: %d of %d", with, g_draws);
            for (i = 0, wrong = 0; (int)i < 3 * g_outN; ++i) wrong += g_out[i] < s_a[i];
            for (k = 0; (int)k < g_draws; ++k) T(g_draw[k].posSum == g_refDraw[k].posSum, "part %u: place, fog, texture place, alpha the game's", k);
            T(!wrong && !g_drkFault, "never darker");
            for (k = 0, j = 0; (int)k < g_draws; j += g_draw[k++].nv) if (g_draw[k].vs == g_drkVsA[0]) T(!memcmp(g_out + 3 * j, s_a + 3 * j, 12 * (size_t)g_draw[k].nv), "a part out of its reach: the same bits");
        }
        // Pitch Black: in steps from Ultra, no jump; then exactly black everywhere
        memset(&g_lan, 0, sizeof g_lan), Set("Ultra");
        for (i = 0; i < 40; ++i) Picture();
        *(int *)e = 2, memcpy(e + 0x10, at, 12), M(0x10A1EB4) = 1, Picture(), memcpy(s_a, g_out, 12 * (size_t)g_outN), Set("Pitch Black");
        T(g_drkLevel == DS_PITCH && g_shown == DS_PITCH && strstr(g_last, "Pitch Black"), "DarkLevel=Pitch Black: %s", g_last);
        for (i = 0, worst = 0; i < 40; ++i) {
            Picture();
            for (j = 0; j < 3 * g_outN; ++j) if (fabsf(g_out[j] - s_a[j]) > worst) worst = fabsf(g_out[j] - s_a[j]);
            memcpy(s_a, g_out, 12 * (size_t)g_outN);
        }
        T(worst < .16f, "half a second at 30 a second: no picture changes a corner by more than %f", worst);
        T(DrkPitch() == 1 && DrkGlow(0) == 0 && DrkGlow(1) == 1 && DrkFog() == 0 && DrkPicture(), "what the other units are told");
        T(fabsf(g_out[3 * doorAt] - kDsCandleRgb[0]) < 1e-3f && fabsf(g_out[3 * doorAt + 2] - kDsCandleRgb[2]) < 1e-3f, "a candle at the door: its own colour: %f %f", g_out[3 * doorAt], g_out[3 * doorAt + 2]);
        for (i = 0, wrong = 0; (int)i < g_calls; ++i) wrong += g_call[i].m == 79 && g_call[i].a[0] >= 40 && (g_call[i].a[0] != 72 || g_call[i].a[1] != 22);
        T(!wrong && g_drkF.ours == g_draws, "one upload a part, c72 to c93");
        for (k = 0; (int)k < g_draws; ++k) T(g_draw[k].posSum == g_refDraw[k].posSum, "part %u: place, fog, texture place, alpha the game's", k);
        // nine lamps of the room round the door do not take a weaker candle's place
        for (i = 0; i < 9; ++i) { float *u = MF(0x12E4280 + 0xC0 * (4 + i)); u[0] = u[1] = u[2] = 1, memcpy(u + 8, at, 12), *(int *)(u + 12) = 3, u[14] = 900, ((BYTE *)u)[0xB8] = 1; }
        for (k = 0, wrong = 0, with = 0; k < 6; ++k) {  // the candle on each side of the door: with and without the lamps the same picture
            memcpy(e + 0x10, at, 12), ((float *)(e + 0x10))[k / 2] += k & 1 ? 350.0f : -350.0f, Picture(), memcpy(s_a, g_out, 12 * (size_t)g_outN);
            T(g_drkF.lamps == 9 && g_drkF.candles == 1, "nine lamps, a candle");
            for (i = 0; i < 9; ++i) ((BYTE *)MF(0x12E4280 + 0xC0 * (4 + i)))[0xB8] = 0;
            Picture(), wrong += memcmp(s_a, g_out, 12 * (size_t)g_outN) != 0, with += g_out[3 * doorAt] > .01f;
            for (i = 0; i < 9; ++i) ((BYTE *)MF(0x12E4280 + 0xC0 * (4 + i)))[0xB8] = 1;
        }
        // ... nor the place of a Torch that is going out (its pool is weaker than any of theirs)
        *(int *)e = 0, M(0x10A1EB4) = 0, s[0] = s[1] = s[2] = .1f, memcpy(s + 8, at, 12), *(int *)(s + 12) = 3, s[14] = 900, ((BYTE *)s)[0xB8] = 1, M(0x10A5090) = 0x10A5040, M(0x10A5094) = 3, Picture();
        T(g_drkF.lamps == 9 && g_drkF.own == 1 && fabsf(g_out[3 * doorAt] - .1f) < 1e-3f, "nine lamps and a Torch going out: its light: %f", g_out[3 * doorAt]);
        ((BYTE *)s)[0xB8] = 0, M(0x10A5090) = M(0x10A5094) = 0, *(int *)e = 2, M(0x10A1EB4) = 1;
        T(!wrong && with == 6, "the lamps change nothing at Pitch Black (%d of 6 differ, %d with the candle's light)", wrong, with);
        for (i = 0; i < 9; ++i) ((BYTE *)MF(0x12E4280 + 0xC0 * (4 + i)))[0xB8] = 0;
        *(int *)e = 0, M(0x10A1EB4) = 0;
        s[0] = .5f, s[1] = .4f, s[2] = .2f, memcpy(s + 8, at, 12), *(int *)(s + 12) = 3, s[14] = 900, ((BYTE *)s)[0xB8] = 1, Picture();
        for (i = 0, wrong = 0; (int)i < 3 * g_outN; ++i) wrong += g_out[i] != 0;
        T(g_drkF.lamps == 1 && !wrong, "a lamp of the room is out: every corner exactly black (%d are not)", wrong);
        M(0x10A5090) = 0x10A5040, M(0x10A5094) = 3, Picture();
        T(fabsf(g_out[3 * doorAt] - .5f) < 1e-3f && fabsf(g_out[3 * doorAt + 2] - .2f) < 1e-3f, "the same as the burning Torch: its live colour: %f %f", g_out[3 * doorAt], g_out[3 * doorAt + 2]);
        g_lan.on = 1, g_lan.r = 700, memcpy(g_lan.p, at, 12), g_lan.rgb[0] = .3f, g_lan.rgb[1] = .2f, g_lan.rgb[2] = .1f, Picture();
        T(fabsf(g_out[3 * doorAt] - .8f) < 1e-3f, "and the lantern on top: %f", g_out[3 * doorAt]);
        ((BYTE *)s)[0xB8] = 0, M(0x10A5090) = M(0x10A5094) = 0, Picture();
        T(fabsf(g_out[3 * doorAt] - .3f) < 1e-3f, "the lantern alone: %f", g_out[3 * doorAt]);
        memset(&g_lan, 0, sizeof g_lan);
        for (i = 0; i < 14; ++i) { g_filter = (int)i, Picture(); if (DkGate((int)i)) { for (j = 0, wrong = 0; j < 3 * g_outN; ++j) wrong += g_out[j] != 0; T(!wrong, "filter %u: black", i); } else T(SameAsGame() && !DrkPitch() && DrkGlow(0) == 1 && DrkFog() == 1, "filter %u lifts Pitch Black", i); }
        g_filter = 0;
        // the forest room the game lights itself: black, and lit by the player's own
        {
            static float light[2][16];
            BYTE *const hsRoom = g_room, *const door = g_door, *const fr = Load("data\\fr02.bin", &len);
            g_room = FindModel(fr, len, 0), g_door = NULL, g_lit = 3, M(0xFD6C5C) = (DWORD)(ULONG_PTR)g_room, M(0xFD5A90) = 3;
            for (i = 0; i < 2; ++i) { for (j = 0; j < 16; ++j) light[i][j] = .4f; M(0xF28EE0 + 4 * i) = (DWORD)(ULONG_PTR)light[i]; }
            M(0xF28EF0) = 2, M(0xED8610) = 1, Picture(), Picture();
            for (j = 0, wrong = 0; j < 3 * g_outN; ++j) wrong += g_out[j] != 0;
            T(g_drkF.lit == g_draws && g_drkF.ours == g_draws && !wrong, "a room the game lights itself: every corner exactly black (%d are not)", wrong);
            {
                const int o = DsI(g_room + 8), p = o + DsI(g_room + o + 4), d2 = p + DsI(g_room + p + 8);
                memcpy(g_lan.p, g_room + d2 + 0x28 + DsI(g_room + d2 + 0x78), 12), g_lan.on = 1, g_lan.r = 450, g_lan.rgb[0] = .3f, g_lan.rgb[1] = .2f, g_lan.rgb[2] = .1f, Picture();
                T(fabsf(g_out[0] - .3f) < 1e-4f && fabsf(g_out[2] - .1f) < 1e-4f, "the lantern there: %f", g_out[0]);
                Set("High"); for (i = 0; i < 40; ++i) Picture();
                memcpy(s_b, g_out, 12), g_lan.on = 0, Picture();
                T(fabsf(s_b[0] - g_out[0] - .3f) < 1e-3f && g_drkF.lit == g_drkF.ours, "... at High it is added to the game's: %f, %f", s_b[0], g_out[0]);
            }
            g_room = hsRoom, g_door = door, g_lit = 0, M(0xFD6C5C) = (DWORD)(ULONG_PTR)g_room, M(0xFD5A90) = 5, M(0xF28EF0) = 0, M(0xED8610) = 0;
        }
        // every program is freed before a reset, and made again; one that cannot be made: the game's picture
        for (i = 0, made = 0; i < DS_K_N * DRK_VS; ++i) made += g_drkVsA[i] != 0;
        T(made >= 6, "the programs in use: %d", made), g_deleted = 0, DrkBeforeReset();
        for (i = 0, wrong = 0; i < DS_K_N * DRK_VS; ++i) wrong += g_drkVsA[i] != 0;
        T(g_deleted == made && !wrong, "all freed: %d of %d", g_deleted, made);
        Set("Pitch Black"); for (i = 0; i < 40; ++i) Picture();
        T(g_drkF.ours == g_draws && !g_drkFault, "made again");
        // the other units' questions: 0 as soon as it has stopped, in the same picture too; with Off no work and no second line
        T(DrkPicture() == 1 && DrkPitch() == 1, "drawn"), g_drkFault = 1;
        T(!DrkPicture() && DrkPitch() == 0 && DrkGlow(0) == 1 && DrkFog() == 1, "a fault: nothing, in this picture too"), g_drkFault = 0, g_drkRefused = 1;
        T(!DrkPicture() && DrkPitch() == 0, "refused: the same"), g_drkRefused = 0;
        DrkPicture(), DrkDie("a test's fault"), T(!DrkPicture() && !DrkDrawn() && g_drkF.frame == g_fxFrame, "a real one in the middle of a picture: the same");
        g_drkFault = g_anoms = 0, InterlockedExchange(&g_drkLevel, 0), Set("Off"), Set("Low"), Set("Off");
        for (i = 0; i < 40; ++i) ++g_fxFrame, g_secs += 1.0f / 30, DrkPicture();
        T(StockSite() && !g_drkIn && strstr(g_last, "is back"), "Off, asked by others only: eased out and gone: %s", g_last);
        g_logs = 0, k = (unsigned)g_pokes, g_drkF.frame = -5;
        for (i = 0; i < 1000; ++i) ++g_fxFrame, g_secs += 1.0f / 30, T(!DrkPicture() && DrkPitch() == 0 && DrkGlow(0) == 1 && DrkFog() == 1, "Off: nothing");
        T(!g_logs && (int)k == g_pokes && g_drkF.frame == -5, "a thousand pictures with Off: no line, nothing written, no work (%d lines)", g_logs);
        DrkFrame(), DrkFrame(), T(!g_logs, "nor when the picture is begun by hand");
        Set("Pitch Black"); for (i = 0; i < 40; ++i) Picture();
        T(DrkPicture() && DrkPitch() == 1, "on again");
        g_drkVsA[DS_K_PITCH * DRK_VS] = 0, g_failMake = 1, g_drkFails = g_anoms = 0;
        for (i = 0; i < 4; ++i) Picture(), T(SameAsGame(), "Pitch Black's program cannot be made: the game's picture");
        T(g_drkFault && g_anoms == 1 && StockSite(), "... off for the session, said once"), g_failMake = 0;
    }
    Carry();  // v3.109.0 WALLS
    Mesh();  // v3.91 MESH
    printf("dark_host_test: %d checks, %d failed (%d parts, %d vertices a picture)\n", n, bad, g_refDraws, g_outN);
    return bad != 0;
}
