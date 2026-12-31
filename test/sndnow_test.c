// v3.119.0 SND3119: Refined's volume and reverb code (cut out of src\sound.inc and src\sndfollow.inc by sndnow_cut.py) on the
// GAME'S OWN sound code: the stock exe's pages are put at their addresses, the sites patched as SndInstall patches them, and
// Play2D 0x409530, Play3D 0x409A30, PlayMusic 0x40A080, SetVolumePan 0x409040 and SetVolume3D 0x409230 are called with the
// clips of the game's sound.pac / seq0.pac. The sound device is a silent stand-in (snddummy_sim.h) that remembers volume, pan,
// effect and place. With "real SCENE" it is the PC's DirectSound, 52 dB lower (staging\v3119in\meas: the recordings).
// Usage: out\sndnow_test.exe [real reverb|night|live]      env SH4EXE, SH4SOUND: the stock exe, the game's sound folder
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <intrin.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/sound_sim.h"
#include "../src/snddummy_sim.h"
#include "../src/sndfollow_sim.h"

static int g_fail, g_n, g_real, g_say;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { if (++g_fail < 40) { printf("FAIL %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)
static BYTE CFG[64];
static char g_line[600];
static void Log(const char *f, ...) { va_list a; va_start(a, f); vsnprintf(g_line, sizeof g_line, f, a); va_end(a); if (g_say) printf("  log: %s\n", g_line); }
#define LogV Log
static int LogQuota(LONG *q, int n) { return ++*q <= n; }
static int IsStandIn(const void *p) { return g_real && SdbIs(p); }  // (the test's device is made of them)
#define SdbIs IsStandIn
#include "out/sndnow_cut.inc"
#undef SdbIs

// ---- the game's pages
static BYTE *ReadAll(const char *p, DWORD *n)
{
    FILE *f = fopen(p, "rb"); BYTE *b;
    if (!f) { printf("no file %s\n", p); exit(2); }
    fseek(f, 0, SEEK_END), *n = (DWORD)ftell(f), rewind(f);
    b = (BYTE *)VirtualAlloc(NULL, *n, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!b || fread(b, 1, *n, f) != *n) exit(2);
    fclose(f);
    return b;
}
// the game's addresses, taken in a second run of this program before anything else in it runs (heaps lie there otherwise)
static int Outer(void)
{
    static const DWORD r[][2] = { { 0x400000, 0x6B0000 }, { 0x6E0000, 0x6F0000 }, { 0xEC0000, 0xEE0000 }, { 0x13D0000, 0x13E0000 } };  // (the last: the C library's SSE2 flag 0x13DD574)
    STARTUPINFOA si = { sizeof si };
    PROCESS_INFORMATION pi;
    DWORD rc = 3;
    int i;
    SetEnvironmentVariableA("SNDNOW_INNER", "1");
    if (!CreateProcessA(NULL, GetCommandLineA(), NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi)) return 3;
    for (i = 0; i < 4; ++i)
        if (!VirtualAllocEx(pi.hProcess, (void *)(ULONG_PTR)r[i][0], r[i][1] - r[i][0], MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE)) {
            printf("address %08lX is taken (error %lu)\n", r[i][0], GetLastError()), TerminateProcess(pi.hProcess, 3);
            return 3;
        }
    ResumeThread(pi.hThread), WaitForSingleObject(pi.hProcess, 120000), GetExitCodeProcess(pi.hProcess, &rc);
    return (int)rc;
}
static void LoadGame(const char *exe)
{
    DWORD n, a;
    BYTE *f = ReadAll(exe, &n);
    const IMAGE_NT_HEADERS32 *h = (const IMAGE_NT_HEADERS32 *)(f + *(DWORD *)(f + 0x3C));
    const IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(h);
    int i;
    for (i = 0; i < h->FileHeader.NumberOfSections; ++i)
        for (a = 0; a < s[i].SizeOfRawData; ++a) {
            const DWORD va = 0x400000 + s[i].VirtualAddress + a;
            if (va < 0x6B0000) *(BYTE *)(ULONG_PTR)va = f[s[i].PointerToRawData + a];
        }
    {   // kernel32's imports
        const IMAGE_IMPORT_DESCRIPTOR *d = (const void *)(ULONG_PTR)(0x400000 + h->OptionalHeader.DataDirectory[1].VirtualAddress);
        for (; d->Name; ++d) {
            DWORD *t = (DWORD *)(ULONG_PTR)(0x400000 + d->FirstThunk);
            const DWORD *o = d->OriginalFirstThunk ? (const DWORD *)(ULONG_PTR)(0x400000 + d->OriginalFirstThunk) : t;
            HMODULE m;
            if (_stricmp((char *)(ULONG_PTR)(0x400000 + d->Name), "KERNEL32.dll")) continue;
            for (m = GetModuleHandleA("kernel32"); *o; ++o, ++t)
                if (!(*o & 0x80000000)) *t = (DWORD)(ULONG_PTR)GetProcAddress(m, (char *)(ULONG_PTR)(0x400000 + *o + 2));
        }
    }
    VirtualFree(f, 0, MEM_RELEASE);
}
static int Bytes(DWORD va, const char *hex) { int i, b; for (i = 0; sscanf(hex + 2 * i, "%2x", &b) == 1; ++i) if (*(BYTE *)(ULONG_PTR)(va + i) != b) return 0; return 1; }
static void Put(DWORD va, int len, const void *to)
{
    const DWORD rel = (DWORD)(ULONG_PTR)to - (va + 5);
    memset((void *)(ULONG_PTR)va, 0x90, len);
    *(BYTE *)(ULONG_PTR)va = 0xE8, memcpy((void *)(ULONG_PTR)(va + 1), &rel, 4);
}
static void Sites(void)
{
    const DWORD cls = (DWORD)(ULONG_PTR)&g_sndCpuClass;
    CHECK(Bytes(0x4090A6, "5051FF523C") && Bytes(0x409285, "5056FF573C") && Bytes(0x40A01F, "5056FF573C") && Bytes(0x4090BD, "83C1C169C99C000000"), "not the stock sound code");
    CHECK(*(DWORD *)0x409AD2 == 0xED4F40 && *(DWORD *)0x409C65 == 0xED4F40, "not the stock reverb reads");
    Put(0x4090A6, 5, hkSndVol2D), Put(0x409285, 5, hkSndVol3D), Put(0x40A01F, 5, hkSndVolP3D), Put(0x4090BD, 9, hkSndPan2D);
    *(DWORD *)0x409AD2 = cls, *(DWORD *)0x409C65 = cls;
    *(BYTE *)0x409601 = *(BYTE *)0x409B04 = *(BYTE *)0x40A151 = 0x80;  // Background Play's flag: heard with another window in front
    g_sndVolOn = g_sndPanOn = g_sndRevOn = g_sndBgOn = 1, g_sndZero2DOk = 1, g_sndStarted = 1, g_sndRevProbe = 1;
}
// ---- the sound device
// (a stand-in says "no effect"; this one has them, on a buffer made for it that does not play, as DirectSound rules)
static const void *g_fxVt[24];
static int g_fxRefuse;  // the sound card says no to the echo
static HRESULT __stdcall FakeFx(void *b, DWORD n, const void *fx, DWORD *res)
{
    DWORD c[5] = { sizeof c }, st = 0;
    SdbGetCaps(b, c), SdbGetStatus(b, &st);
    CHECK(!n || ((c[1] & 0x200) && !(st & 1)), "SetFX on a buffer that %s", st & 1 ? "plays" : "was not made for it");
    (void)fx;
    if (n && g_fxRefuse) return E_FAIL;
    if (res) *res = 2;  // DSFXR_LOCSOFTWARE
    return n && !(c[1] & 0x200) ? E_FAIL : S_OK;
}
static HRESULT __stdcall FakeCreate(void *self, const SdbDesc *d, void **out, void *u)
{
    (void)self, (void)u;
    if (!(*out = SdbMake(d))) return E_FAIL;
    memcpy((void *)g_fxVt, kSdbVtbl, sizeof g_fxVt), g_fxVt[21] = (const void *)FakeFx;
    ((SdbBuf *)*out)->vtbl = g_fxVt;
    return S_OK;
}
static const void *g_fakeVt[12] = { 0, 0, 0, (const void *)FakeCreate };
static const void *g_fake = g_fakeVt;
#define QUIET 5200
static SndSetL_t g_setVol; static SdfGetL_t g_getVol;
static HRESULT __stdcall QuietSet(void *b, LONG v) { return g_setVol(b, v - QUIET < -10000 ? -10000 : v - QUIET); }
static HRESULT __stdcall QuietGet(void *b, LONG *v) { const HRESULT h = g_getVol(b, v); if (SUCCEEDED(h)) *v = *v <= -10000 ? *v : *v + QUIET; return h; }
static void *RealDevice(void)
{
    typedef HRESULT(WINAPI *Create_t)(const GUID *, void **, void *);
    static SndWfx w = { 1, 1, 22050, 44100, 2, 16, 0 };
    SndDesc d = { sizeof d, 0x80 | 0x40 | 0x8000, 44100, 0, &w };
    void *ds = NULL, *b = NULL, *b8 = NULL, **vt; DWORD old;
    HWND hw = CreateWindowA("STATIC", "sndnow", WS_POPUP, 0, 0, 8, 8, NULL, NULL, NULL, NULL);
    Create_t c = (Create_t)GetProcAddress(LoadLibraryA("dsound.dll"), "DirectSoundCreate8");
    if (!c || FAILED(c(NULL, &ds, NULL)) || FAILED(((SdfCoop_t)SND_VTC(ds, 6))(ds, hw, 2)) || FAILED(((SndCreate_t)SND_VTC(ds, 3))(ds, &d, &b, NULL)) ||
        FAILED(((SndQi_t)SND_VTC(b, 0))(b, &kSndIidBuf8, &b8))) { printf("no sound device\n"); exit(2); }
    vt = *(void ***)b8;  // every buffer 52 dB lower, whatever sets its volume: the person at the PC must hear nothing
    g_setVol = (SndSetL_t)vt[15], g_getVol = (SdfGetL_t)vt[6];
    if (!VirtualProtect(vt, 96, PAGE_READWRITE, &old)) exit(2);
    vt[15] = (void *)QuietSet, vt[6] = (void *)QuietGet;
    {
        LONG v = 1; void *t = NULL;
        ((SndSetL_t)SND_VTC(b8, 15))(b8, 0), g_getVol(b8, &v);
        if (v != -QUIET) { printf("the quiet step does not work (%ld)\n", v); exit(2); }
        (void)t;
    }
    {   // the listener, as the game takes it from the primary buffer
        SndDesc p = { sizeof p, 0x1 | 0x10, 0, 0, NULL }; void *pb = NULL, *l = NULL;
        if (SUCCEEDED(((SndCreate_t)SND_VTC(ds, 3))(ds, &p, &pb, NULL)) && SUCCEEDED(((SndQi_t)SND_VTC(pb, 0))(pb, (const GUID *)0x5D2264, &l))) SDF_LISTENER = l;
        if (!SDF_LISTENER) { static const GUID li = { 0x279AFA84, 0x4981, 0x11CE, { 0xA5, 0x21, 0x00, 0x20, 0xAF, 0x0B, 0xE5, 0x60 } }; ((SndQi_t)SND_VTC(pb, 0))(pb, &li, &l), SDF_LISTENER = l; }
        ((SndPlay_t)SND_VTC(pb, 12))(pb, 0, 0, 1);
    }
    return ds;
}
// ---- the pack and the calls
typedef struct { float x, y, z; } V3;
static const float kNear = 1.0f;
static void Pack(const char *dir, void *ds)
{
    char p[300]; DWORD n; BYTE *d;
    ((void *(__fastcall *)(void *))0x40A4B0)(SND_PACK);
    sprintf(p, "%s/sound.pac", dir), d = ReadAll(p, &n);
    memcpy(SND_PACK, d + 8, 355 * 12), *(BYTE **)(SND_PACK + 0x10EC) = d;
    sprintf(p, "%s/seq0.pac", dir), d = ReadAll(p, &n);
    memcpy(SND_PACK + 0x10A4, d + 8, 6 * 12), *(BYTE **)(SND_PACK + 0x10F0) = d;
    *(int *)(SND_PACK + 0x1FF8) = 355, *(int *)(SND_PACK + 0x1FFC) = 2, *(float *)(SND_PACK + 0x2000) = 1e-7f;
    SDF_PDEV = ds, SND_DEV = ds, *(int *)0x6018D8 = 1;
}
static int g_reqs;
static void Req(int slot, int id, int cls, int is3d)  // the request the game would hold for it
{
    BYTE *r = SDF_MGR + 0x7DE598 + 0x100 * g_reqs++;
    memset(r, 0, 0x100);
    r[0] = 1, *(int *)(r + 8) = slot, *(int *)(r + 0x64) = id, *(int *)(r + 0x84) = 1, *(int *)(r + 0xF4) = cls, r[0xD4] = (BYTE)is3d, *(int *)(r + 0x40) = 1;
    *(float *)(r + 0xE4) = 1.0f, *(float *)(r + 0xE8) = 1e9f;
    *(int *)(SDF_MGR + 0x7E2198) = g_reqs;
}
static int Rate(int e) { const BYTE *d = *(BYTE **)(SND_PACK + 0x10EC) + SND_ENTRIES[e].offset; return *(const int *)(d + 0x18); }
typedef long(__fastcall *P2D_t)(void *, int, int, int, int, int, int, int *, int, int);
typedef long(__fastcall *P3D_t)(void *, int, int, int, int, V3, int, int *, float, float, float, float, __int64, int);
static int Play2D(int e, int loop, int vol, int pan, int cls)
{
    int s = -1;
    ((P2D_t)0x409530)(SND_PACK, 0, e, loop, vol, pan, Rate(e), &s, g_sndCpuClass > 1 && cls > 0, 1);  // (the flag as SoundPlayRequest works it out)
    if (s >= 0) Req(s, 0x9000 + e, cls, 0);
    return s;
}
static int Play3D(int e, int loop, int vol)
{
    const V3 p = { 0.0f, 0.0f, kNear }; int s = -1;
    ((P3D_t)0x409A30)(SND_PACK, 0, e, loop, vol, p, Rate(e), &s, 1.0f, 1e9f, 1.0f, 1.0f, 0, 1);
    if (s >= 0) Req(s, 0x9000 + e, 1, 1);
    return s;
}
static int Music(int k, int vol)
{
    int s = -1;
    ((long(__fastcall *)(void *, int, int, int, int, int *))0x40A080)(SND_PACK, 0, k, 1, vol, &s);
    if (s >= 0) Req(s, 0xA7F8, 0, 0);
    return s;
}
static void Set2D(int s, int vol, int pan) { ((long(__fastcall *)(void *, int, int, int, int))0x409040)(SND_PACK, 0, s, vol, pan); }
static void Set3D(int s, int vol) { ((long(__fastcall *)(void *, int, int, int))0x409230)(SND_PACK, 0, s, vol); }
static void *Buf(int s) { return *(void **)(SDF_SLOT(s) + 4); }
static int Vol(int s) { LONG v = 1; ((SdfGetL_t)SND_VTC(Buf(s), 6))(Buf(s), &v); return v; }
static int Pan(int s) { LONG v = 99999; ((SdfGetL_t)SND_VTC(Buf(s), 7))(Buf(s), &v); return v; }
static DWORD Caps(int s) { DWORD c[5] = { sizeof c }; ((SndCaps_t)SND_VTC(Buf(s), 3))(Buf(s), c); return c[1]; }
static DWORD Pos(int s) { DWORD a = 0, b; ((SdfPos_t)SND_VTC(Buf(s), 4))(Buf(s), &a, &b); return a; }
static int Playing(int s) { DWORD t = 0; ((SndStatus_t)SND_VTC(Buf(s), 9))(Buf(s), &t); return t & 1; }
static void Stop(void)  // all slots free
{
    int i;
    for (i = 0; i < 60; ++i) if (SDF_SLOT(i)[0]) ((SdfNone_t)SND_VTC(Buf(i), 18))(Buf(i)), SDF_SLOT(i)[0] = 0;
    *(int *)(SND_PACK + 0x10F4) = 0, g_reqs = 0, *(int *)(SDF_MGR + 0x7E2198) = 0;
}
static void Reverb(int on) { SdfCount c; g_sndReverb = on, g_sndCpuClass = on ? 2 : 0; SdfRevAgain(&c); if (g_say) printf("  made again: rev %d play %d fails %d\n", c.rev, c.play, c.fails); }
static void Night(int n) { g_sndNight = n; SndRedoAsk("Night Mode"); if (InterlockedExchange(&g_sndRedo, 0)) SndRedoAll(); }
static DWORD g_clock = 1000;
static DWORD Clock(void) { return g_clock; }

enum { PISTOL, STEP, CHEST, SHOTS };
static int g_entry[SHOTS + 1];

static void TestLive(void)
{
    static const int sfx[] = { 104, 88, 100, 30, 307, 10, 1, 50, 150, 200, 250, 300, 340 };
    int i, k, n = 0, s[40], raw[40], pan[40], is3d[40], base[40], bpan[40], lvl, dn = 0, up = 0;
    // what the game alone gives (Night Mode Off, the pan law in): the reference
    for (i = 0; i < 13; ++i) {
        if (SND_ENTRIES[sfx[i]].size < 100) continue;
        raw[n] = i % 5 ? -300 * (i % 7) : 0, pan[n] = 10 * i, is3d[n] = i & 1;
        s[n] = is3d[n] ? Play3D(sfx[i], 1, raw[n]) : Play2D(sfx[i], 1, raw[n], pan[n], 0);
        CHECK(s[n] >= 0, "sound %d did not start", i);
        ++n;
    }
    for (i = 0; i < 6; ++i, ++n) raw[n] = i == 5 ? -10000 : -200 * i, pan[n] = 63, is3d[n] = 0, s[n] = Music(i, raw[n]);
    for (i = 0; i < n; ++i) {
        base[i] = Vol(s[i]), bpan[i] = is3d[i] ? 0 : Pan(s[i]);
        CHECK(base[i] == (is3d[i] ? SndGameAtt3D(raw[i]) : raw[i] <= SND_ZERO_RAW ? SND_VOL_MIN : SndGameAtt2D(raw[i])), "Off: sound %d has %d, the game gives %d", i, base[i], is3d[i] ? SndGameAtt3D(raw[i]) : SndGameAtt2D(raw[i]));
    }
    {   // what the measuring costs: once per clip, for the music once per seq*.pac, on the game's thread
        LARGE_INTEGER a, b, f;
        QueryPerformanceFrequency(&f), QueryPerformanceCounter(&a), SndClipOfSlot((unsigned)s[n - 1]), QueryPerformanceCounter(&b);
        printf("the six music layers measured in %.2f ms", 1000.0 * (b.QuadPart - a.QuadPart) / f.QuadPart);
        QueryPerformanceCounter(&a);
        for (i = 0; i < n - 6; ++i) SndClipOfSlot((unsigned)s[i]);
        QueryPerformanceCounter(&b), printf(", %d sounds in %.2f ms\n", n - 6, 1000.0 * (b.QuadPart - a.QuadPart) / f.QuadPart);
    }
    for (i = 0; i < n; ++i) {  // each clip was found and measured: the loudest 0.1 s worked out the slow way from what is in its buffer's pack
        const int mus = i >= n - 6;
        const SndPackEnt *e = mus ? SND_MUSIC : SND_ENTRIES + SndSlotEntry((unsigned)s[i], SND_ENTRIES, SND_PACK_ENTRIES);
        double best = 0;
        int j, x, w;
        for (j = 0; j < (mus ? 6 : 1); ++j, ++e) {
            const BYTE *d = *(BYTE **)(SND_PACK + (mus ? 0x10F0 : 0x10EC)) + e->offset;
            const short *q = (const short *)(d + 0x2C);
            const int m = (int)(e->size - 0x2C) / 2;
            w = *(const int *)(d + 0x18) * *(const WORD *)(d + 0x16) / 10;
            for (x = 0; x + w <= m; x += w) { double t = 0; int y; for (y = 0; y < w; ++y) t += (double)q[x + y] * q[x + y]; if (t / w > best) best = t / w; }
        }
        k = SndClipOfSlot((unsigned)s[i]), j = best > 0 ? (int)(1000 * log10(best / 1073741824.0)) - (mus ? SND_CLIP_MUSIC : 0) : -1300;
        if (getenv("SHOW")) printf("sound %d (%s): measured %d, exactly %d\n", i, mus ? "music" : is3d[i] ? "3D" : "2D", k, j);
        CHECK(abs(k - j) <= 60, "the loudness of sound %d: %d, not %d", i, k, j);
    }
    for (k = 0; k < 6; ++k) {  // changes while they play, in every order: never from an already changed volume
        static const int seq[] = { 2, 1, 2, 2, 1, 0 };
        lvl = seq[k];
        Night(lvl);
        for (i = 0; i < n; ++i) {
            const int clip = SndClipOfSlot((unsigned)s[i]), want = base[i] <= SND_SILENT ? base[i] : SndNightDb(base[i], clip, is3d[i] ? SND_NP_3D : SND_NP_2D, lvl);
            CHECK(Vol(s[i]) == want, "Night %d: sound %d has %d, not %d (the game's %d, clip %d)", lvl, i, Vol(s[i]), want, base[i], clip);
            if (lvl == 2) dn += want < base[i] - 300, up += want > base[i] + 100;
        }
    }
    CHECK(dn > 6 && up > 0, "High changes too little here (%d clearly down, %d up)", dn, up);
    for (i = 0; i < n; ++i) CHECK(Vol(s[i]) == base[i] && (is3d[i] || Pan(s[i]) == bpan[i]), "Off again: sound %d has %d, the game's is %d", i, Vol(s[i]), base[i]);
    // the game goes on setting volumes in between: the same answer by either way
    Night(2);
    Set2D(s[0], -700, 100), Set3D(s[1], -900);
    k = Vol(s[0]), i = Vol(s[1]);
    Night(2);
    CHECK(Vol(s[0]) == k && Vol(s[1]) == i, "the hook and the pass differ: %d / %d, %d / %d", k, Vol(s[0]), i, Vol(s[1]));
    Night(0);
    CHECK(Vol(s[0]) == SndGameAtt2D(-700) && Vol(s[1]) == SndGameAtt3D(-900), "Off after the game's own change: %d %d", Vol(s[0]), Vol(s[1]));
    // Play3D's first volume under Night Mode; a second pass changes nothing
    Stop();
    g_sndNight = 2;
    s[0] = Play3D(g_entry[PISTOL], 0, 0), s[1] = Play3D(g_entry[STEP], 0, -1400);
    CHECK(Vol(s[0]) <= -1200 && Vol(s[1]) > SndGameAtt3D(-1400), "the first 3D volume: a shot %d, a step %d (the game's 0 and %d)", Vol(s[0]), Vol(s[1]), SndGameAtt3D(-1400));
    k = Vol(s[0]), Night(2);
    CHECK(Vol(s[0]) == k, "a second pass moved it: %d -> %d", k, Vol(s[0]));
    Night(0);
    CHECK(Vol(s[0]) == 0 && Vol(s[1]) == SndGameAtt3D(-1400), "Off: the game's first volume again (%d %d)", Vol(s[0]), Vol(s[1]));
    // a slot used again: the new sound's volume, not the old one's
    Stop();
    s[0] = Play2D(30, 0, -1000, 63, 0), Stop(), s[1] = Play2D(30, 0, -100, 63, 0);
    CHECK(s[0] == s[1], "another slot"); Night(1), Night(0);
    CHECK(Vol(s[1]) == SndGameAtt2D(-100), "the slot kept the old sound's volume (%d)", Vol(s[1]));
    // Stereo Width and Headphones move the place of what plays
    Set2D(s[1], -100, 110), g_sndMode = SND_MODE_STEREO;
    k = Pan(s[1]), g_sndWidth = 50, SndRebuild();
    CHECK(g_sndRedo == 1, "Stereo Width asks for no pass"); g_sndRedo = 0, SndRedoAll();
    CHECK(k == SndPanSmooth(SndPos2D(110), 100, 0) && Pan(s[1]) == SndPanSmooth(SndPos2D(110), 50, 0), "Width 100 -> 50: %d -> %d", k, Pan(s[1]));
    g_sndWidth = 100, SndRebuild(), g_sndRedo = 0, SndRedoAll();
    CHECK(Pan(s[1]) == k, "Width back: %d, was %d", Pan(s[1]), k);
    // Voice Volume on a voice that plays
    Stop();
    CHECK(SndVoiceBuild(&g_sndVmA, SND_ENTRIES, SND_PACK_ENTRIES) > 0, "no voices"); g_sndVmap = &g_sndVmA;
    s[0] = Play3D(g_sndVmA.entry[0], 0, -300), s[1] = Play3D(g_entry[PISTOL], 0, -300);
    k = Vol(s[0]), g_sndVoice = 50, SndRedoAll();
    CHECK(Vol(s[0]) == k + kSndVoiceOff[50] && Vol(s[1]) == k, "Voice Volume 50 %%: the voice %d -> %d, the shot %d", k, Vol(s[0]), Vol(s[1]));
    g_sndVoice = 100, SndRedoAll();
    CHECK(Vol(s[0]) == k, "Voice Volume 100 %%: %d, was %d", Vol(s[0]), k);
    Stop();
}
static void TestReverb(void)
{
    int a, b, c, m, i;
    DWORD p;
    void *was[4];
    LONG got = 0;
    memset((void *)g_sndRevC, 0, sizeof g_sndRevC), memset((void *)g_sndRevEnv, 0, sizeof g_sndRevEnv), g_sndRevFirst = 0;
    *(int *)(SND_PACK + 0x2008) = 3;
    g_sndCpuClass = 0;
    a = Play3D(30, 1, -500), b = Play2D(30, 1, -500, 80, 1), c = Play2D(104, 1, 0, 63, 0), m = Music(0, 0);
    CHECK(!(Caps(a) & 0x200) && !(Caps(b) & 0x200), "Off: a buffer with the effect");
    CHECK(g_sndRevC[1][SND_RS_OFF] == 1 && g_sndRevC[0][SND_RS_OFF] == 2 && g_sndRevC[0][SND_RS_MUSIC] == 1, "Off: the counts %ld %ld %ld", g_sndRevC[1][SND_RS_OFF], g_sndRevC[0][SND_RS_OFF], g_sndRevC[0][SND_RS_MUSIC]);
    g_sndNight = 2, SndRedoAll();
    g_clock += 700;  // (they play for 0.7 s)
    was[0] = Buf(a), was[1] = Buf(b), was[2] = Buf(c), was[3] = Buf(m), i = Vol(a), p = Pos(a);
    CHECK(p > 20000, "it does not play (%lu)", p);
    Reverb(1);
    CHECK((Caps(a) & 0x200) && (Caps(b) & 0x200) && *(void **)(SDF_SLOT(a) + 0x3C) && *(void **)(SDF_SLOT(b) + 0x3C), "On: the playing sounds have no effect");
    CHECK(Buf(a) != was[0] && Buf(b) != was[1] && Buf(c) == was[2] && Buf(m) == was[3], "On: the wrong buffers were made again");
    CHECK(Pos(a) == p && Playing(a) && Vol(a) == i && *(void **)(SDF_SLOT(a) + 0x38), "On: place %lu (was %lu), playing %d, volume %d (%d)", Pos(a), p, Playing(a), Vol(a), i);
    Night(0);
    CHECK(Vol(a) == SndGameAtt3D(-500) && Vol(b) == SndGameAtt2D(-500), "Night Mode Off after the change: %d %d", Vol(a), Vol(b));
    i = Play3D(30, 0, 0);
    CHECK((Caps(i) & 0x200) && g_sndRevC[1][SND_RS_GOT] == 1 && g_sndRevEnv[3] == 1 && g_sndRevFirst == 311, "On: a new 3D sound is not counted (%ld %ld %ld)", g_sndRevC[1][SND_RS_GOT], g_sndRevEnv[3], g_sndRevFirst);
    i = Play2D(104, 0, 0, 63, 0);
    CHECK(!(Caps(i) & 0x200) && g_sndRevC[0][SND_RS_FLAT] == 1, "a menu sound got the effect");
    Reverb(0);
    CHECK(!(Caps(a) & 0x200) && !*(void **)(SDF_SLOT(a) + 0x3C) && !(Caps(b) & 0x200) && Playing(a) && Vol(a) == SndGameAtt3D(-500), "Off: not dry again");
    was[0] = Buf(a), Reverb(0);
    CHECK(Buf(a) == was[0], "Off twice made it again");
    *(int *)(SDF_MGR + 0x7DE598 + 0x3C) = 1;  // the game paused it: made again, not played
    ((SdfNone_t)SND_VTC(Buf(a), 18))(Buf(a)), Reverb(1);
    CHECK((Caps(a) & 0x200) && !Playing(a), "a paused sound was started");
    if (!g_real) {  // the echo refused: the old buffer plays on, nothing is put in the slot
        SdfCount cn;
        Reverb(0), *(int *)(SDF_MGR + 0x7DE598 + 0x3C) = 0;
        was[0] = Buf(b), p = Pos(b), g_fxRefuse = 1, g_sndReverb = 1, g_sndCpuClass = 2, SdfRevAgain(&cn);
        CHECK(Buf(b) == was[0] && Playing(b) && Pos(b) == p && !*(void **)(SDF_SLOT(b) + 0x3C) && cn.fails > 0 && !cn.rev && !cn.play, "a refused echo: the buffer %s, %d refused, %d made again", Buf(b) == was[0] ? "stays" : "was changed", cn.fails, cn.play);
        g_fxRefuse = 0, SdfRevAgain(&cn);
        CHECK(Buf(b) != was[0] && *(void **)(SDF_SLOT(b) + 0x3C) && !cn.fails, "the echo did not come at the next try");
    }
    (void)got;
    SndMinuteNew();
    CHECK(strstr(g_line, "area preset 3 x 1") && strstr(g_line, "1 menu"), "the minute's line: %s", g_line);
    Stop();
    {   // a flat sound that has the echo by its call alone (0x56EF60's flag: the storage chest), through On, Strong, Off, On; a menu sound beside it stays dry
        int e = -1, f;
        BYTE *r;
        g_sndCpuClass = 2, g_sndReverb = 1;
        ((P2D_t)0x409530)(SND_PACK, 0, 30, 1, -500, 63, Rate(30), &e, 1, 1), Req(e, 0x9000 + 30, 0, 0), r = SDF_MGR + 0x7DE598 + 0x100 * (g_reqs - 1), r[0xF8] = 1;
        f = Play2D(104, 1, 0, 63, 0);
        CHECK(e >= 0 && *(void **)(SDF_SLOT(e) + 0x3C), "a flat sound with the flag got no echo");
        Reverb(2);
        CHECK(*(void **)(SDF_SLOT(e) + 0x3C) && r[0xF8] == 1 && !*(void **)(SDF_SLOT(f) + 0x3C), "On -> Strong: the flat sound lost its echo");
        Reverb(0);
        CHECK(!*(void **)(SDF_SLOT(e) + 0x3C) && !r[0xF8] && Playing(e), "Strong -> Off: the flat sound kept it");
        Reverb(0), Reverb(1);
        CHECK(*(void **)(SDF_SLOT(e) + 0x3C) && r[0xF8] == 1 && Playing(e) && !*(void **)(SDF_SLOT(f) + 0x3C), "Off -> On: the flat sound's echo did not come back");
        Reverb(0);
    }
    Stop(), g_sndCpuClass = 0;
}
// ---- the recordings (staging\v3119in\meas\sound_bench.py): each step with its QueryPerformanceCounter time
static void Mark(const char *what) { LARGE_INTEGER t, f; QueryPerformanceCounter(&t), QueryPerformanceFrequency(&f); printf("@ %.6f %s\n", (double)t.QuadPart / f.QuadPart, what); fflush(stdout); }
static void Real(const char *scene)
{
    static const char *nm[] = { "pistol", "step", "chest" };
    char w[80];
    int i, k, r;
    Sleep(1200);  // (the recorder starts)
    if (getenv("MIX")) for (i = 0; i < 12; ++i) *(float *)(ULONG_PTR)(0x601818 + 16 * i + 4) = (float)atof(getenv("MIX"));  // (how strong could it be)
    if (!strcmp(scene, "reverb"))
        for (k = 0; k < 3; ++k) {
            static const int env[] = { 2, 1, 3 };
            *(int *)(SND_PACK + 0x2008) = env[k];
            for (r = 0; r < 4; ++r) {
                g_sndReverb = r & 1, g_sndCpuClass = r & 1 ? 2 : 0;
                sprintf(w, "chest_preset%d %s", env[k], r & 1 ? "On" : "Off"), Mark(w);
                Play3D(g_entry[CHEST], 0, 0), Sleep(2600), Stop(), Sleep(120);
            }
        }
    else if (!strcmp(scene, "night"))
        for (k = 0; k < 6; ++k)
            for (r = 0; r < 4; ++r) {
                g_sndNight = r & 1 ? 2 : 0;
                sprintf(w, "%s_%s %s", nm[k / 2], k & 1 ? "2D" : "3D", r & 1 ? "On" : "Off"), Mark(w);
                i = k / 2 == STEP ? -1404 : 0;
                if (k & 1) Play2D(g_entry[k / 2], 0, i, 63, 1); else Play3D(g_entry[k / 2], 0, i);
                Sleep(900), Stop(), Sleep(100);
            }
    else {  // changes while a loop plays
        int s;
        for (i = 0; i < 6; ++i) Music(i, 0);
        for (r = 0; r < 4; ++r) Night(r & 1 ? 2 : 0), Mark(r & 1 ? "music On" : "music Off"), Sleep(1500);
        Stop(), Night(0), Sleep(200), g_sndCpuClass = 0, *(int *)(SND_PACK + 0x2008) = 2;
        s = Play3D(g_entry[CHEST], 1, 0);
        for (r = 0; r < 4; ++r) Mark(r & 1 ? "loop3D On" : "loop3D Off"), Sleep(2000), Reverb(!(r & 1));
        Mark("end"), (void)s;
    }
    Stop(), Sleep(300);
}
static LONG WINAPI Fell(EXCEPTION_POINTERS *e)
{
    const DWORD *st = (const DWORD *)(ULONG_PTR)e->ContextRecord->Esp;
    printf("FAULT %08lX at %p (address %08lX); stack %08lX %08lX %08lX %08lX\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress,
           (DWORD)e->ExceptionRecord->ExceptionInformation[1], st[0], st[1], st[2], st[3]);
    ExitProcess(4);
}
int main(int argc, char **argv)
{
    const char *exe = getenv("SH4EXE"), *dir = getenv("SH4SOUND");
    setvbuf(stdout, NULL, _IONBF, 0);
    if (!getenv("SNDNOW_INNER")) return Outer();
    SetUnhandledExceptionFilter(Fell);
    g_real = argc > 2 && !strcmp(argv[1], "real");
    LoadGame(exe ? exe : "sh4.exe");
    Sites();
    g_sdbClock = Clock;
    Pack(dir ? dir : "sound", g_real ? RealDevice() : (void *)&g_fake);
    SndRebuild(), g_sndRedo = 0;
    g_entry[PISTOL] = 54, g_entry[STEP] = 81, g_entry[CHEST] = 30;
    if (getenv("ENTRIES")) sscanf(getenv("ENTRIES"), "%d,%d", &g_entry[PISTOL], &g_entry[STEP]);
    if (g_real) { printf("pid %lu\n", GetCurrentProcessId()); g_say = 1, Real(argv[2]); return g_fail != 0; }
    TestLive();
    TestReverb();
    printf("sndnow: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
