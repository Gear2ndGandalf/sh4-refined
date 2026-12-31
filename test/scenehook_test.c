// v3.102.0 VOX: src\sndscene.inc over the GAME'S OWN code: the pages of the stock exe that work out a stream's and a film's volume
// are put at their addresses, first as they are, then with Refined's sites, and their functions are called. What leaves the game
// (0x569860 stream volume, 0x413130 film volume and the rest of the driver) is caught. The streams' own hook is then asked as
// ApplyVolume asks it (attenuation, Night Mode, Voice Volume), so a "loudness" below is what DirectSound would get.
// Usage: out\scenehook_test.exe [path of the stock sh4.exe]
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/sound_sim.h"
#include "../src/stockhash_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { if (++g_fail < 40) { printf("FAIL %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)

// ---- what sound.inc and sh4windowmod.c give the file
typedef struct { DWORD va; BYTE stock[32]; int len; const char *md5; } Site;
typedef struct { DWORD va; int len; BYTE b[12], stock[12]; } SndPatch;
static volatile LONG g_sndVoice = 100;
static int g_sndVoiceTrace, g_sndVolOn = 1, g_sndVoiceStrOk = 1, g_sndSceneOn;
static void Log(const char *f, ...) { (void)f; }
static int SiteOk(const Site *s) { return !memcmp((const void *)(ULONG_PTR)s->va, s->stock, s->len); }
static void SndCall(SndPatch *p, DWORD va, BYTE op, const void *to, int len, const BYTE *stock)
{
    const DWORD rel = (DWORD)(ULONG_PTR)to - (va + 5);
    p->va = va, p->len = len;
    memcpy(p->stock, stock, len);
    memset(p->b, 0x90, sizeof p->b);
    p->b[0] = op;
    memcpy(p->b + 1, &rel, 4);
}
static int SndApplySet(const SndPatch *p, int n, const char *what)
{
    int i;
    (void)what;
    for (i = 0; i < n; ++i) if (memcmp((const void *)(ULONG_PTR)p[i].va, p[i].stock, p[i].len)) return 0;
    for (i = 0; i < n; ++i) memcpy((void *)(ULONG_PTR)p[i].va, p[i].b, p[i].len);
    return 1;
}
#include "../src/sndscene.inc"

// ---- the game's pages
static const DWORD kChunk[] = { 0x410000, 0x520000, 0x560000, 0x5B0000, 0x5C0000, 0x600000, 0x690000, 0xEC0000, 0x13C0000, 0x13D0000 };
static BYTE *g_exe;
static void LoadPages(void)  // .text at 401000 (file 200h), .rdata 5B7000 (file 1B5600h), .data 5D5000 (file 1D2A00h; the rest is zero)
{
    int i;
    DWORD a;
    for (i = 0; i < (int)(sizeof kChunk / sizeof kChunk[0]); ++i)
        for (a = kChunk[i]; a < kChunk[i] + 0x10000; ++a) {
            BYTE b = 0;
            if (a < 0x5B7000) b = g_exe[a - 0x401000 + 0x200];
            else if (a < 0x5D5000) b = a - 0x5B7000 < 119554 ? g_exe[a - 0x5B7000 + 1791488] : 0;
            else if (a - 0x5D5000 < 863606) b = g_exe[a - 0x5D5000 + 1911296];
            *(BYTE *)(ULONG_PTR)a = b;
        }
}
static int g_vol[2], g_volN, g_film, g_filmN;
static void __cdecl StreamVol(int stream, int tenths) { g_vol[stream & 1] = tenths; ++g_volN; }
static int __cdecl Nothing(void) { return 0; }
static int __cdecl One(void) { return 1; }
static void __cdecl FilmVol(void *m, long db) { (void)m; g_film = db; ++g_filmN; }
static void Jump(DWORD va, const void *to)
{
    const DWORD rel = (DWORD)(ULONG_PTR)to - (va + 5);
    *(BYTE *)(ULONG_PTR)va = 0xE9;
    memcpy((void *)(ULONG_PTR)(va + 1), &rel, 4);
}
static void Game(int refined)
{
    LoadPages();
    g_sndSceneOn = g_sndFilmOn = 0;
    if (refined) {
        SndSceneInstall();
        CHECK(g_sndSceneOn && g_sndFilmOn, "the sites did not go in (%d %d)", g_sndSceneOn, g_sndFilmOn);
    }
    Jump(0x569860, StreamVol), Jump(0x569870, Nothing), Jump(0x5698B0, Nothing), Jump(0x569880, Nothing), Jump(0x414190, One);
    Jump(0x56B240, Nothing), Jump(0x56D0E0, Nothing), Jump(0x413130, FilmVol);
}
#define F(va) (*(volatile float *)(va))
#define I(va) (*(volatile int *)(va))
static void Options(int music, int sfx)  // as 0x524320 hands them on; the music's setter is the game's own
{
    ((void(__cdecl *)(float))0x56D3A0)(music * 0.1f);
    F(0x13CDBD4) = sfx * 0.1f;
}
static float X87Left(void)  // the x87 stack must be empty again: a leak shows as an invalid load after eight
{
    float r;
    __asm {
        fninit
        fld1
        fstp r
    }
    return r;
}
static int Tag(void) { short e[14]; __asm { fnstenv e } __asm { fldenv e } return (unsigned short)e[4]; }  // FFFF = empty

enum { START, FRAME, SCENE, HOLD };  // the four ways a scene's stream gets its volume
static int Level(int how, int sound, float fade, float master)
{
    F(0x13CDBDC) = master;
    g_volN = 0;
    I(0x13D6760) = 0;
    if (how == START) ((void(__cdecl *)(int, int, int, int, float))0x56CF30)(sound, 1, 1, 0, fade);
    else if (how == FRAME) I(0x13CD798 + 0x50) = sound, ((void(__cdecl *)(int, float))0x56D1A0)(1, fade);
    else if (how == HOLD) ((void(__cdecl *)(int, int))0x568760)(sound, 1);
    else {
        I(0x13D6760) = 1, I(0x13D6768) = 1, I(0x13CD798 + 0x50) = sound;
        ((void(__cdecl *)(float))0x568B00)(fade);
    }
    CHECK(g_volN == 1, "way %d, sound %d: %d volume calls", how, sound, g_volN);
    CHECK(Tag() == 0xFFFF, "way %d, sound %d: the x87 stack is not empty (%04X)", how, sound, Tag());
    return g_vol[1] * 10;
}
static int Loud(int raw, int id, int night)  // what DirectSound gets for a stream
{
    const int g = SndGameAtt2D(raw);
    if (SndZeroStream(raw, raw, g) != g) return SND_VOL_MIN;
    return SndStreamRule(night ? SndNightDb(g, SND_CLIP_STREAM, SND_NP_2D, night) : g, (int)g_sndVoice, id, g_sndSceneOn);
}

// one sound of each class: the game's number, its stream's id, 1 = a cutscene
static const struct { int sound, id, scene; const char *what; } kS[] = {
    { 1, 100001, 1, "a full scene" }, { 102, 110102, 1, "scene 315's track" }, { 79, 100079, 1, "scene 83, the radio alone" },
    { 55, 200055, 1, "a scene of Playable Eileen's pack" }, { 30205, 205, 1, "scene 300, a talk" }, { 30204, 204, 1, "scene 317, a talk with knocks" },
    { 30258, 258, 1, "scene 327, a talk with blows" }, { 30064, 64, 0, "Eileen's line" }, { 30216, 216, 0, "the diary" },
    { 30259, 259, 0, "the station's speakers" }, { 30260, 260, 0, "the telephone's noise" }, { 10008, 8, 0, "a piece of music" },
    { 10053, 53, 0, "the radio" }, { 20110, 10110, 0, "the cassette" }, { 20042, 10042, 0, "a room's noise" },
};
#define N(a) ((int)(sizeof a / sizeof a[0]))
static int g_stock[N(kS)][4][11][3][3];  // [sound][way][music][fade][master]
static const float kFade[3] = { 1.0f, 0.5f, 0.0f }, kMaster[3] = { 1.0f, 0.6f, 0.2f };

static void TestStreams(void)
{
    int s, how, m, f, a, pct, night, sfx;
    Game(0);
    for (s = 0; s < N(kS); ++s) for (how = 0; how < 4; ++how) for (m = 0; m <= 10; ++m) for (f = 0; f < 3; ++f) for (a = 0; a < 3; ++a)
        Options(m, 10), g_stock[s][how][m][f][a] = Level(how, kS[s].sound, kFade[f], kMaster[a]);
    Game(1);
    for (s = 0; s < N(kS); ++s) for (how = 0; how < 4; ++how) for (m = 0; m <= 10; ++m) for (f = 0; f < 3; ++f) for (a = 0; a < 3; ++a) {
        const int want = g_stock[s][how][kS[s].scene ? 10 : m][f][a];
        int got;
        Options(m, 10);
        got = Level(how, kS[s].sound, kFade[f], kMaster[a]);
        CHECK(got == want, "%s, way %d, Music %d, fade %.1f, master %.1f: %d, not %d", kS[s].what, how, m * 10, kFade[f], kMaster[a], got, want);
        CHECK(F(0x13CDBD8) == F(0x13CDBD0), "the game's own scene volume was written");
        if (f == 0 && a == 0) for (night = 0; night < SND_NIGHT_N; ++night) for (pct = 0; pct <= 100; pct += 10) {
            int base, l;
            g_sndVoice = 100, base = Loud(want, kS[s].id, night);
            g_sndVoice = pct, l = Loud(got, kS[s].id, night);
            if (pct == 100) CHECK(l == base, "%s at 100 %%: %d, not %d", kS[s].what, l, base);
            else if (kS[s].scene) CHECK(l == SndVoiceDb(base, pct), "%s, Music %d, Voice %d: %d", kS[s].what, m * 10, pct, l);
            g_sndVoice = 100;
        }
    }
    // SFX Volume: no part in a scene
    for (s = 0; s < N(kS); ++s) if (kS[s].scene) for (how = 0; how < 4; ++how) for (sfx = 0; sfx <= 10; ++sfx) {
        Options(10, sfx);
        CHECK(Level(how, kS[s].sound, 1.0f, 1.0f) == g_stock[s][how][10][0][0], "%s: SFX Volume %d changed it", kS[s].what, sfx * 10);
    }
    // the getter for other callers (Playable Eileen's endings): 1.0 in a scene, the game's own without one
    Options(3, 10);
    I(0x13D6760) = 1, I(0x13D6768) = 1, I(0x13CD798 + 0x50) = 55;
    CHECK(((float(__cdecl *)(void))0x56C4D0)() == 1.0f, "the getter in a scene");
    I(0x13CD798 + 0x50) = 30064;
    CHECK(fabs(((float(__cdecl *)(void))0x56C4D0)() - 0.3f) < 1e-6, "the getter with Eileen's line");
    I(0x13D6760) = 0, I(0x13CD798 + 0x50) = 55;
    CHECK(fabs(((float(__cdecl *)(void))0x56C4D0)() - 0.3f) < 1e-6, "the getter without a scene");
    I(0x13D6760) = 1, I(0x13D6768) = 7;
    CHECK(fabs(((float(__cdecl *)(void))0x56C4D0)() - 0.3f) < 1e-6, "the getter with a stream that is none");
}
static int Film(int film, int fading, float level)  // through the call in the film's own frame, 0x412DCD
{
    const DWORD to = 0x412DD2 + *(DWORD *)0x412DCE;
    SND_FILM_ID = film, g_filmN = 0;
    ((void(__cdecl *)(int, float))(ULONG_PTR)to)(fading, level);
    CHECK(g_filmN == 1 && Tag() == 0xFFFF, "film %d: %d volume calls, x87 %04X", film, g_filmN, Tag());
    return g_film;
}
static void TestFilms(void)
{
    static int st[11][2][257];
    int film, m, i, fd, pct;
    Game(0);
    for (m = 0; m <= 10; ++m) for (fd = 0; fd < 2; ++fd) for (i = 0; i <= 256; ++i) Options(m, 10), st[m][fd][i] = Film(2, fd, i / 256.0f);
    CHECK(st[10][0][0] == 0 && st[10][1][256] == 0 && st[0][0][0] == -9600, "the game's own film volume: %d %d %d", st[10][0][0], st[10][1][256], st[0][0][0]);
    Game(1);
    for (film = -1; film <= 14; ++film) for (m = 0; m <= 10; m += 5) for (pct = 0; pct <= 100; pct += 10) for (fd = 0; fd < 2; ++fd) for (i = 0; i <= 256; ++i) {
        int l;
        Options(m, 5);
        g_sndVoice = pct;
        l = Film(film, fd, i / 256.0f);
        if (SndFilmRuled(film)) CHECK(l == SndVoiceDb(st[10][fd][i], pct), "film %d, Music %d, Voice %d, fade %d %d: %d", film, m * 10, pct, fd, i, l);
        else CHECK(l == st[m][fd][i], "film %d (music alone), Music %d, Voice %d: %d", film, m * 10, pct, l);
    }
    g_sndVoice = 100;
    for (film = 2; film <= 5; ++film) CHECK(SndFilmRuled(film), "film %d has subtitles and does not follow Voice Volume", film);
    CHECK(!SndFilmRuled(6) && !SndFilmRuled(1) && !SndFilmRuled(-1) && !SndFilmRuled(14), "music alone, or no film");
}
static void TestOtherCode(void)  // another mod at one site: none of the scenes' sites is written, the films' stands by itself
{
    static const DWORD kSite[6] = { 0x56C4D0, 0x56877F, 0x56CF43, 0x56D1BD, 0x56CFEE, 0x56D265 };
    int i, j;
    for (i = 0; i < 6; ++i) {
        LoadPages(), g_sndSceneOn = g_sndFilmOn = 0;
        *(BYTE *)(ULONG_PTR)kSite[i] = 0xCC;
        SndSceneInstall();
        CHECK(!g_sndSceneOn && g_sndFilmOn, "site %d: scenes %d, films %d", i, g_sndSceneOn, g_sndFilmOn);
        for (j = 0; j < 6; ++j) if (j != i) CHECK(*(BYTE *)(ULONG_PTR)kSite[j] == g_exe[kSite[j] - 0x401000 + 0x200], "site %d was written", j);
        CHECK(SndStreamRule(-1398, 50, 100001, g_sndSceneOn) == -1398, "a scene was lowered without the game's side");
    }
    LoadPages(), g_sndSceneOn = g_sndFilmOn = 0, g_sndVoiceStrOk = 0;
    SndSceneInstall();
    CHECK(!g_sndSceneOn, "in without the streams' hook: nothing would lower a scene");
    g_sndVoiceStrOk = 1;
}

static LONG WINAPI Fault(EXCEPTION_POINTERS *e)
{
    printf("FAIL: fault %08lX at %p, address %08lX\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress,
           (unsigned long)e->ExceptionRecord->ExceptionInformation[1]);
    fflush(stdout);
    ExitProcess(1);
}

int main(int argc, char **argv)
{
    const char *path = "sh4.exe";
    FILE *f;
    long n = 0;
    int i, child = 0;
    for (i = 1; i < argc; ++i) if (!strcmp(argv[i], "child")) child = 1; else path = argv[i];
    if (!child) {  // the game's addresses are free only before Windows sets a process up: taken in a copy of this test that has not started yet
        char cmd[1024], self[MAX_PATH];
        int t;
        GetModuleFileNameA(NULL, self, MAX_PATH);
        sprintf(cmd, "\"%s\" child \"%s\"", self, path);
        for (t = 0; t < 40; ++t) {
            STARTUPINFOA si = { sizeof si };
            PROCESS_INFORMATION pi;
            DWORD code = 1;
            si.dwFlags = STARTF_USESTDHANDLES;
            si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE), si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
            if (!CreateProcessA(NULL, cmd, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi)) break;
            for (i = 0; i < N(kChunk); ++i)
                if (!VirtualAllocEx(pi.hProcess, (void *)(ULONG_PTR)kChunk[i], 0x10000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)) break;
            if (i < N(kChunk)) {
                TerminateProcess(pi.hProcess, 1);
                continue;
            }
            ResumeThread(pi.hThread);
            WaitForSingleObject(pi.hProcess, INFINITE);
            GetExitCodeProcess(pi.hProcess, &code);
            return (int)code;
        }
        printf("FAIL: no room at the game's addresses\n");
        return 1;
    }
    SetUnhandledExceptionFilter(Fault);
    f = fopen(path, "rb");
    if (f) {
        fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
        g_exe = (BYTE *)malloc(n + 1);
        if (g_exe && fread(g_exe, 1, n, f) != (size_t)n) n = 0;
        fclose(f);
    }
    if (!g_exe || !StockHashOk(g_exe, (int)n, "15a85581eca3d0664089c440b0acada1")) { printf("FAIL: %s is not the stock exe (GOG v7)\n", path); return 1; }
    CHECK(X87Left() == 1.0f, "x87");
    TestStreams();
    TestFilms();
    TestOtherCode();
    printf("scenehook_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
