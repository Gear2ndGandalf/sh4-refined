// v3.91 DECAL: native test of src\dark_decal.inc and dark_decal_sim.h (test\build_dark_decal_test.cmd): the game's OWN drawing of a blood pool
// (0x477340, three coats), of a veil (0x4336F0) and its batch flush, from the stock exe's sections at their own addresses (as dark_host_test.c),
// on a Direct3D 8 stand-in that keeps every vertex drawn. BASE on the command line: without our install (v3.91 b3), to see the test fail.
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
#include "../src/dark.inc"
static void LanFrame(void) {}
static float g_fogK;  // v3.91.3 SKY: fog.inc's
#include "../src/dark_decal.inc"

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
static LONG WINAPI Crash(EXCEPTION_POINTERS *e)  // (a crash of the test says where: an address of the game or of this exe, out\\dark_host_test.map)
{
    const CONTEXT *c = e->ContextRecord;
    printf("FAIL: fault %08lX at %08lX (eax %08lX ecx %08lX edx %08lX esi %08lX edi %08lX)\n", e->ExceptionRecord->ExceptionCode, c->Eip, c->Eax, c->Ecx, c->Edx, c->Esi, c->Edi);
    fflush(stdout);
    ExitProcess(3);
}

typedef struct { float x, y, z, w; DWORD c; float u, v; } Vtx;
static struct { int n; Vtx v[64]; } g_draw[64], g_ref[64];
static int g_draws, g_refs;
static void *g_vt[100];
static struct { void **vt; } g_dev;
static HRESULT __stdcall Trap(void *d) { (void)d; printf("FAIL: a device method the test does not know\n"); exit(2); }
static HRESULT __stdcall A1(void *d, DWORD a) { (void)d, (void)a; return 0; }
static HRESULT __stdcall A2(void *d, DWORD a, DWORD b) { (void)d, (void)a, (void)b; return 0; }
static HRESULT __stdcall A3(void *d, DWORD a, DWORD b, DWORD c) { (void)d, (void)a, (void)b, (void)c; return 0; }
static HRESULT __stdcall Coop(void *d) { (void)d; return 0; }
static HRESULT __stdcall MakeVs(void *d, const DWORD *q, const DWORD *c, DWORD *o, DWORD u) { static DWORD s = 100; (void)d, (void)q, (void)c, (void)u; *o = s++; return 0; }
static HRESULT __stdcall DrawUp(void *d, DWORD prim, UINT cnt, const Vtx *v, UINT stride)
{
    const int nv = prim == 4 ? (int)cnt * 3 : (int)cnt + 2;
    (void)d;
    T(stride == 28 && nv <= 64 && g_draws < 64, "a draw of %d vertices", nv);
    g_draw[g_draws].n = nv, memcpy(g_draw[g_draws].v, v, 28 * (size_t)nv), ++g_draws;
    return 0;
}

// ---- the game's drawing
static __declspec(align(16)) float g_cam[0x400];
static __declspec(align(16)) float kNormal[4] = { 0.1f, -1.0f, 0.05f, 0 }, g_pos[4] = { 150, 20, 900, 1 };
static float g_view[16];
static BYTE g_red[4] = { 0x60, 0x18, 0x10, 0x70 };  // (r, g, b, a: 0x80 = full)
static __declspec(naked) void __cdecl PoolCall(float *pos, void *tex, unsigned __int64 blend, float angle, float size, float centre, float rim, int mode)  // the compiler gave it two arguments in registers
{
    (void)pos, (void)tex, (void)blend, (void)angle, (void)size, (void)centre, (void)rim, (void)mode;
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push esi
        push edi
        mov ecx, 9
        lea esi, [ebp + 40]
again:  push dword ptr [esi]
        sub esi, 4
        dec ecx
        jnz again
        lea eax, kNormal
        lea ebx, g_red
        mov edx, 0x477340
        call edx
        add esp, 36
        pop edi
        pop esi
        pop ebx
        pop ebp
        ret
    }
}
static void Pool(unsigned blend) { PoolCall(g_pos, (void *)0x1000, blend, 0.7f, 120.0f, 1.0f, 0.5f, 0); }
static void Veil(void) { ((int(__cdecl *)(int, int, int, int, unsigned, unsigned __int64, unsigned __int64))0x4336F0)(0x40, 0x30, 0x20, 0, 1000, 0x4000000064ull, 0x53003); }
static void Picture(void) { ++g_fxFrame, g_secs += 1.0f / 30, g_draws = 0; }
static void Settle(const char *w) { int i; strcpy(g_ini, w), DrkReadIni(0); for (i = 0; i < 40; ++i) Picture(), DrkPicture(); }
static void Corner(int i, float p[3])  // the pool's six points as 0x477340 places them (the test's own arithmetic)
{
    const float s = sinf(0.7f) * 120.0f * 1.414f, c = cosf(0.7f) * 120.0f * 1.414f;
    const float a = -((c * kNormal[2] + s * kNormal[0]) / kNormal[1]), b = -((c * kNormal[0] - s * kNormal[2]) / kNormal[1]);
    const float d[5][3] = { { 0, -4, 0 }, { s, a, c }, { c, b, -s }, { -s, -a, -c }, { -c, -b, s } };
    int k;
    for (k = 0; k < 3; ++k) p[k] = g_pos[k] + d[i == 5 ? 1 : i][k];
}
static int SamePlaces(void)  // everything but the colours' red, green and blue
{
    int i, k;
    if (g_draws != g_refs) return 0;
    for (i = 0; i < g_draws; ++i) {
        if (g_draw[i].n != g_ref[i].n) return 0;
        for (k = 0; k < g_draw[i].n; ++k) {
            const Vtx *a = &g_draw[i].v[k], *b = &g_ref[i].v[k];
            if (memcmp(a, b, 16) || memcmp(&a->u, &b->u, 8) || (a->c ^ b->c) >> 24) return 0;
        }
    }
    return 1;
}
static int Same(void) { return g_draws == g_refs && !memcmp(g_draw, g_ref, sizeof g_draw[0] * (size_t)g_draws); }
static void Three(void) { Picture(), Pool(0x42), Pool(0x44), Pool(0x48); }
static void Rgb(int draw, DWORD want)  // all vertices of a drawing have this colour, whatever the alpha
{
    int k;
    for (k = 0; k < g_draw[draw].n; ++k) T((g_draw[draw].v[k].c & 0xFFFFFF) == want, "draw %d vertex %d: %08lX, wanted %06lX", draw, k, g_draw[draw].v[k].c, want);
}
static float Pool1(const float *p, const float *l, float r) { float q = 1 - ((p[0] - l[0]) * (p[0] - l[0]) + (p[1] - l[1]) * (p[1] - l[1]) + (p[2] - l[2]) * (p[2] - l[2])) / (r * r); return q > 0 ? q * q : 0; }
static void Lit(float pitch, const float *own, float r, const DsCarry *c)  // draws 1 and 2 (0x44, 0x48) against the rule at the true places; draw 0 (0x42) untouched
{
    int d, k, j;
    T(SamePlaces(), "places, texture and alpha are the game's");
    T(!memcmp(&g_draw[0], &g_ref[0], sizeof g_draw[0]), "the coat that takes light away keeps its colour");
    for (d = 1; d < 3; ++d)
        for (k = 0; k < g_draw[d].n; ++k) {
            float p[3], q = 0;
            Corner(k, p);
            if (own) q = Pool1(p, own, r) * 1.6f, q = q > 1 ? 1 : q;
            for (j = 0; j < 3; ++j) {
                float f = q + (c ? c->rgb[j] * Pool1(p, c->p, c->r) : 0);
                const int s = 16 - 8 * j, was = (int)(g_ref[d].v[k].c >> s & 255), is = (int)(g_draw[d].v[k].c >> s & 255);
                f = 1 - pitch + pitch * (f > 1 ? 1 : f);
                T(fabsf(is - was * f) <= 0.8f, "draw %d vertex %d colour %d: %d of %d, wanted x %.3f", d, k, j, is, was, f);
            }
        }
}
static int Calls(void)  // the game's own `call 564210`
{
    int i, k = 0;
    for (i = 0x401000; i < 0x5B7000; ++i) k += DrcStock((DWORD)i);
    return k;
}
static void Batch(DWORD c) { ((void(__cdecl *)(void))0x563BA0)(), ((void(__cdecl *)(int, float, float, float, float, float, DWORD))0x563C10)(0, 10, 20, 5000, 0, 0, c); }
static DWORD As(DWORD call, unsigned blend, int space) { Batch(0x40404040), DrcFlush(call + 5, blend, space); return M(0x12F6DF0); }

int main(int argc, char **argv)
{
    static const char *const kStep[] = { "Off", "Low", "Medium", "High", "Ultra" };
    static BYTE before[0x1B6000];
    const int base = argc > 1 && !strcmp(argv[1], "BASE");
    unsigned len, i;
    BYTE *exe = Load("sh4.exe", &len);
    const float candle[3] = { 190, 10, 850 };
    float place[3], real[3];
    double inv[16];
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
    for (i = 0; i < 100; ++i) g_vt[i] = (void *)Trap;
    g_vt[3] = Coop, g_vt[50] = A2, g_vt[61] = A2, g_vt[63] = A3, g_vt[72] = DrawUp, g_vt[75] = MakeVs, g_vt[76] = A1, g_vt[79] = A3, g_vt[88] = A1;
    g_dev.vt = g_vt, DEV = &g_dev;
    ((void(__cdecl *)(void))0x402400)(), ((void(__cdecl *)(void))0x4050D0)();  // the matrix functions; the shaders
    *(BYTE *)0x41D0D0 = 0xC3, memcpy((void *)0x55E4F0, "\x31\xC0\xC3", 3);  // the camera's own update; the fog's alpha
    {   // a camera: view x projection in the game's record, the PS2 screen matrix behind it. x / w and y / w within the screen, z grows with the distance
        static const float vp[16] = { .98f, 0, 0, .17f, 0, 1.3f, 0, .05f, -.17f, 0, -60.0f, .98f, 30, 40, 1.6e7f, 25 };
        static const float scr[16] = { 420, 0, 0, 0, 0, 420, 0, 0, 0, 0, 1, 0, 2048, 2048, 100, 1 };
        memcpy(g_cam + 0x80, vp, 64), M(0x12E4160) = (DWORD)(ULONG_PTR)g_cam, memcpy(MF(0x12E40C0), scr, 64), M(0x12E415C) = 0;
    }
    M(0xFD5A90) = 5, M(0xFD5A94) = 1, M(0xFD5C20) = 0, M(0xFD6C78) = 1;  // (the room is drawn)
    ((void(__cdecl *)(float *))0x55BF50)(g_view);

    // 1. the stock drawing, to compare with
    Three(), Veil();
    T(g_draws == 4 && g_draw[0].n == 6 && g_draw[3].n == 34 && g_draw[1].v[0].c == 0xE0C03020, "the game drew pool x 3 and veil: %d draws, %08lX", g_draws, g_draw[1].v[0].c);
    memcpy(g_ref, g_draw, sizeof g_draw), g_refs = 3;
    T(Calls() == 98, "calls of the flush in the exe: %d", Calls());
    memcpy(before, (void *)0x401000, sizeof before);

    // 2. in: the 28 places and nothing else; one that is not the game's stays, and is named
    g_ini[0] = 0, DrkInstall();
    if (!base) {
        *(BYTE *)0x439B66 = 0xE9;
        DrcInstall();
        T(g_anoms == 1 && strstr(g_last, "1 of 28") && strstr(g_last, "00439B66") && *(BYTE *)0x439B66 == 0xE9 && Calls() == 98 - 28, "a strange place: left alone (%d)", Calls());
        *(BYTE *)0x439B66 = 0xE8, DrcInstall();  // (again: only what is stock is taken)
        g_anoms = 0;
        T(Calls() == 98 - 28 && g_drcIn == (1u << 28) - 1, "all 28: %d left, %08X", Calls(), g_drcIn);
        for (i = 0; i < sizeof before; ++i) {
            const DWORD va = 0x401000 + i;
            int k, in = 0;
            if (before[i] == *(BYTE *)(ULONG_PTR)va) continue;
            for (k = 0; k < DD_SITES; ++k) in |= va > kDdSite[k].call && va < kDdSite[k].call + 5;
            T(in, "%08lX changed, not one of ours", va);
        }
    }

    // 3. Off to Ultra: bit for bit the game's, with every light there is
    g_drkCarry.on = 0;
    M(0x10A1EB4) = 1, M(0x10A28E0) = 2, memcpy((void *)0x10A28F0, candle, 12);  // a placed candle (its record is not there: skipped by the lamps' guard or fresh)
    M(0x10A28E4) = 0;
    for (i = 0; i < 5; ++i) {
        Settle(kStep[i]), Three();
        T(Same(), "%s: the game's colours", kStep[i]);
        T(g_drkF.act == (i > 0), "%s: drawn %d", kStep[i], g_drkF.act);
    }

    // 4. Pitch Black (b3's parser wants the step's number)
    M(0x10A1EB4) = 0;
    Settle("5");
    T(g_drkNow.pitch == 1.0f && DrkPicture(), "Pitch Black: %.2f", g_drkNow.pitch);
    Three(), Lit(1, NULL, 0, NULL), Rgb(1, 0), Rgb(2, 0);
    Veil(), Rgb(3, 0);
    M(0x10A1EB4) = 1;
    Three(), Lit(1, candle, DS_CANDLE_R, NULL);  // a fresh candle beside it
    T(g_draw[1].v[0].c != g_draw[1].v[3].c || g_ref[1].v[0].c != g_ref[1].v[3].c, "a gradient over the pool");
    T((g_draw[1].v[0].c & 0xFFFFFF) == (g_ref[1].v[0].c & 0xFFFFFF), "at the candle: the full colour %08lX", g_draw[1].v[0].c);
    // the lantern, coloured, further off; written in LanFrame's place
    M(0x10A1EB4) = 0;
    Picture(), DrkPicture();
    g_drkCarry.on = 1, g_drkCarry.r = 450, g_drkCarry.p[0] = 0, g_drkCarry.p[1] = -80, g_drkCarry.p[2] = 700, g_drkCarry.rgb[0] = 1.0f, g_drkCarry.rgb[1] = .7f, g_drkCarry.rgb[2] = .4f;
    g_draws = 0, Pool(0x42), Pool(0x44), Pool(0x48), Lit(1, NULL, 0, &g_drkCarry);
    T((g_draw[1].v[0].c & 0xFFFFFF) != 0 && (g_draw[1].v[0].c & 0xFFFFFF) != (g_ref[1].v[0].c & 0xFFFFFF), "the lantern lights it a little: %08lX", g_draw[1].v[0].c);
    // v3.91.3 SKY: dust and the Water Prison's rain in the lantern's light: all of it with Fog Off, a quarter under a fog of ours; blood keeps its own
    {
        static const DWORD kAir[2] = { 0x437ED9, 0x43CD6F };
        float at[3], h[4], w[3];  // the pool's first corner on the PS2's screen, as a batch holds it
        int m;
        Corner(0, w);
        for (m = 0; m < 4; ++m) h[m] = w[0] * g_view[m] + w[1] * g_view[4 + m] + w[2] * g_view[8 + m] + g_view[12 + m];
        for (m = 0; m < 3; ++m) at[m] = h[m] / h[3];
        at[0] -= (float)(0x800 - ((int(__cdecl *)(void))0x55A0C0)() / 2), at[1] -= (float)(0x800 - ((int(__cdecl *)(void))0x55A0D0)() / 2);
        for (i = 0; i < 2; ++i) {
            DWORD all, q, h, ref;
            int j;
#define AIR(site, k) (g_fogK = (k), Batch(0x40606060), memcpy((void *)0x12F6DE0, at, 12), DrcFlush((site) + 5, 0x44, 2), M(0x12F6DF0))
            all = AIR(kAir[i], 0), h = AIR(kAir[i], .5f), q = AIR(kAir[i], 1), ref = AIR(0x43043A, 1), g_fogK = 0;
            T(all == ref && (all & 0xFFFFFF), "%06lX: with Fog Off as the blood there: %08lX, %08lX", kAir[i], all, ref);
            for (j = 0; j < 24; j += 8) {
                const int a = (int)(all >> j & 255), b = (int)(q >> j & 255), c = (int)(h >> j & 255);
                T(abs(4 * b - a) <= 4 && abs(8 * c - 5 * a) <= 8, "%06lX under a fog: %d of %d, half way %d", kAir[i], b, a, c);
            }
            T(q >> 24 == 0x80, "how much it covers stays");
        }
    }
    // a torch in her hand, far away: black
    {
        BYTE *s = (BYTE *)0x12E4280;
        ((float *)s)[0] = 1, ((float *)s)[1] = .6f, ((float *)s)[2] = .3f, ((float *)s)[8] = 100, ((float *)s)[9] = -50, ((float *)s)[10] = 800, *(int *)(s + 0x30) = 3, *(float *)(s + 0x38) = 500, s[0xB8] = 1;
        M(0x10A5090) = 0x10A5040, M(0x10A5094) = 0;
        Three();
        { const float t[3] = { 100, -50, 800 }; Lit(1, t, 500 * DS_REACH, NULL); }
        ((float *)s)[8] = 5000, Three(), Rgb(1, 0);
        M(0x10A5090) = 0, ((float *)s)[8] = 150, Three(), Rgb(1, 0);  // the same light as a lamp of the room: gives nothing
        s[0xB8] = 0;
    }

    // 5. lifted, faults, half way
    g_filter = 0;
    for (i = 1; i < 32; ++i) {
        g_filter = (int)i, Three();
        if (DkGate((int)i)) Rgb(1, 0);
        else T(Same(), "filter %u lifts the Darkness: the game's colours", i);
    }
    g_filter = 0;
    g_drkFault = 1, Three(), T(Same(), "the rooms are the game's again after a fault: so is the blood"), g_drkFault = 0;
    g_drkRefused = 1, Three(), T(Same(), "refused: the game's"), g_drkRefused = 0;
    strcpy(g_ini, "Off"), DrkReadIni(0);
    {
        int half = 0, last = 0;
        for (i = 0; i < 25; ++i) {
            int c;
            Three(), c = (int)(g_draw[1].v[0].c >> 16 & 255);
            T(c >= last, "back to the light without a step down: %d after %d", c, last);
            half += c > 8 && c < 180, last = c;
            Lit(DrkPitch(), NULL, 0, NULL);
        }
        T(base || half > 4, "it eases (%d pictures between)", half);
        T(Same(), "Off again: the game's colours");
    }

    // JOIN: dust under a fog of ours at Low .. Ultra: less, the darker the sky is there; Fog Off and blood: the game's
    for (i = 1; i < DS_PITCH && !base; ++i) {
        char w[8] = { 0 };
        static const DWORD kAir[2] = { 0x437ED9, 0x43CD6F };
        int j, k;
        sprintf(w, "%u%%", DS_PCT * (unsigned)i), Settle(w), Picture();  // v4.7.0 BARS: every 5 %
        for (j = 0; j < 2; ++j) for (k = 0; k < 3; ++k) {
            const float fog = .5f * (float)k, want = 200 * (1 - .75f * fog * (1 - kDsLook[i].fog));
            DWORD c;
            g_fogK = fog, Batch(0x40646464), DrcFlush(kAir[j] + 5, 0x44, 2), c = M(0x12F6DF0);
            T(c >> 24 == 0x80 && fabsf((float)(c & 255) - want) <= 1 && (k || c == 0x80C8C8C8), "step %u, %06lX, fog %.1f: %08lX, wanted %.0f", i, kAir[j], fog, c, want);
            Batch(0x40646464), DrcFlush(0x43043A + 5, 0x44, 2);
            T(M(0x12F6DF0) == 0x80C8C8C8, "step %u: blood stays the game's: %08lX", i, M(0x12F6DF0));
        }
        g_fogK = 0;
    }

    // 6. the lamps outside the window: every step; a blend or a space we do not know: left alone
    for (i = 0; i <= DS_PITCH && !base; ++i) {
        char w[8] = { 0 };
        const DWORD want = (DWORD)(128 * (i ? kDsLook[i].k : 1.0f) + 0.5f);
        sprintf(w, "%u%%", DS_PCT * (unsigned)i), Settle(w), Picture();  // v4.7.0 BARS: every 5 %
        T(As(0x54DEF1, 0x48, 0) == (0x80000000 | want << 16 | want << 8 | want), "lamp at step %u: %08lX, wanted %02lX", i, M(0x12F6DF0), want);
        T(As(0x546593, 0x48, 0) == 0x80808080 && As(0x460B04, 0x48, 0) == 0x80808080 && As(0x443838, 0x88, 3) == 0x80808080, "muzzle flash, flames, curse marks: never");
        T(As(0x54C892, 0x44, 0) == (i == DS_PITCH ? 0x80000000 : 0x80808080), "the window frame at step %u: %08lX", i, M(0x12F6DF0));
        T(As(0x45EBD2, 0x41, 2) == 0x80808080, "a blend we do not know");
    }
    // a place back from the screen, near and far
    T(DdInvert(g_view, inv), "the game's matrix has an inverse");
    for (i = 0; i < 200; ++i) {
        float h[4];
        int j;
        for (j = 0; j < 3; ++j) real[j] = (float)((int)(i * (37 + 11 * j) % 800) - 400) + (j == 2 ? 150.0f + 18.0f * i : 0);
        for (j = 0; j < 4; ++j) h[j] = real[0] * g_view[j] + real[1] * g_view[4 + j] + real[2] * g_view[8 + j] + g_view[12 + j];
        if (h[3] < 60) continue;
        T(DdWorld(inv, h[0] / h[3], h[1] / h[3], h[2] / h[3], place) && fabsf(place[0] - real[0]) + fabsf(place[1] - real[1]) + fabsf(place[2] - real[2]) < 8.0f,
          "(%.0f %.0f %.0f) came back as (%.1f %.1f %.1f)", real[0], real[1], real[2], place[0], place[1], place[2]);
    }
    { static const float z[16]; T(!DdInvert(z, inv), "no inverse of nothing"); }
    // the matrix is gone: a fault, once, and the colours stay whole
    if (!base) {
        Settle("5"), M(0x10A1EB4) = 1, Picture(), g_anoms = 0;
        M(0x12E4160) = 8;
        T(As(0x45EBD2, 0x44, 2) == 0x80808080 && g_drcFault && g_anoms == 1, "a fault: said once, the colour as it was: %08lX", M(0x12F6DF0));
        T(As(0x45EBD2, 0x44, 2) == 0x80808080 && g_anoms == 1, "and off from then on");
    }
    printf("%s: %d checks, %d failed\n", bad ? "FAIL" : "PASS", n, bad);
    return bad != 0;
}
