// v3.72 HS372: native test of the REAL src\handshake.inc HsScanDone (the other scan tests stub every Hs* function). It builds
// SH4Refined\custom\ trees in a scratch folder under %TEMP% (never the game folder), runs CuInit() (which calls HsScanDone) and reads
// logs\custom_report.txt: one line per file, the result (used / conflict / duplicate), the key, "# scan 1". Case 1 (ONE loose Wide
// Art file, the name Content Manager writes) crashed the game start (0xc0000142) with the old loop that used `count` before
// CuRunInfo had set it; CuInit runs under __try/__except so a crash is reported as a failed check. build: test\build_hsscan_test.cmd
// (the old-file variant: cl /DHS_TEST_OLD="path" ... , never set by the .cmd).
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "../src/wideart_sim.h"

#define OWN_DIR "SH4Refined"
#define SH4R_LOG "SH4Refined.log"
#define SH4WM_VERSION "3.72.0-test"
static HMODULE g_exe = (HMODULE)0x400000;
static HMODULE g_self;
static char g_dir[MAX_PATH], g_iniPath[MAX_PATH], g_wartDir[MAX_PATH], g_ownBuf[MAX_PATH];
static const char *g_own = g_ownBuf;
static int g_iniFallback;
#include "../src/ownpath_sim.h"  // v3.76 L2: the path table (custom.inc's stock font places)
static void OwnNoteOld(int id) { (void)id; }
static int OwnWriteDir(int id, char *out, size_t n) { (void)id, (void)out, (void)n; return 0; }
static DWORD g_wartFrame;
static char g_logBuf[1 << 16];
static size_t g_logLen;
static int g_syncs;
static void Log(const char *fmt, ...)
{
    va_list a;
    int n;
    va_start(a, fmt);
    n = _vsnprintf_s(g_logBuf + g_logLen, sizeof g_logBuf - g_logLen, _TRUNCATE, fmt, a);
    va_end(a);
    if (n > 0) g_logLen += (size_t)n;
    if (g_logLen + 2 < sizeof g_logBuf) g_logBuf[g_logLen++] = '\n', g_logBuf[g_logLen] = 0;
}
#define LogV Log
static void LogAnomaly(const char *what, const char *msg) { Log("anomaly %s: %s", what, msg); }
static int LogQuota(volatile LONG *n, LONG max) { return InterlockedIncrement(n) <= max * 100; }
typedef struct { const BYTE *hdr; BYTE *d3d; const BYTE *l0; DWORD n; unsigned w, h, fmt; } WartOrig;
static int WartOrigOf(const BYTE *hdr, const BYTE *rec, int sel, const void *bound, WartOrig *o, char *why, size_t whyN)
{
    (void)hdr, (void)rec, (void)sel, (void)bound, (void)o, (void)why, (void)whyN;
    return 0;
}
static const char *MwWhat(DWORD site) { (void)site; return "test"; }
static int g_failAlloc;
static void *TestRealloc(void *p, size_t n) { return g_failAlloc ? NULL : realloc(p, n); }
#define CU_REALLOC TestRealloc
#include "../src/u8path.inc"
#include "../src/custom_sim.h"
#include "../src/custom.inc"
// ---- what handshake.inc reads from the rest of the dll (stubs)
static int RzInGame(void) { return 0; }
static int g_lhInPause;
static int SubMovie(void) { return 0; }
static int g_tpkPokeIni, g_tpkOn;
static const char *g_tpkDir = "";
static char g_fnIni[64], g_fnSrc[MAX_PATH];
static int g_fnState;
#define FN_FILE_BYTES 3000000
typedef struct { int dummy; } FnSheet;
static const char *FnSheetParse(const unsigned char *b, size_t n, FnSheet *s) { (void)b, (void)n, (void)s; return "stub"; }
#ifdef HS_TEST_OLD
#include HS_TEST_OLD
#else
#include "../src/handshake.inc"
#endif
static void WartCuSync(int quiet) { (void)quiet; ++g_syncs; }
static void FnCustomChanged(void) {}

static int g_checks, g_fails;
#define CHECK(c, ...)                                                                                                  \
    do {                                                                                                               \
        ++g_checks;                                                                                                    \
        if (!(c)) {                                                                                                    \
            ++g_fails;                                                                                                 \
            printf("FAIL line %d: ", __LINE__);                                                                        \
            printf(__VA_ARGS__);                                                                                       \
            printf("\n");                                                                                              \
        }                                                                                                              \
    } while (0)

static char g_root[MAX_PATH];
static void Mk(const char *rel)
{
    char p[MAX_PATH], *s;
    sprintf_s(p, sizeof p, "%s%s", g_root, rel);
    for (s = p + strlen(g_root); *s; ++s)
        if (*s == '\\') {
            *s = 0;
            CreateDirectoryA(p, NULL);
            *s = '\\';
        }
    CreateDirectoryA(p, NULL);
}
static void Put(const char *rel, const char *text, DWORD extra)
{
    char p[MAX_PATH];
    HANDLE f;
    DWORD w;
    sprintf_s(p, sizeof p, "%s%s", g_root, rel);
    f = CreateFileA(p, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) {
        printf("cannot write %s\n", p);
        return;
    }
    WriteFile(f, text, (DWORD)strlen(text), &w, NULL);
    if (extra) {
        SetFilePointer(f, (LONG)extra, NULL, FILE_CURRENT);
        SetEndOfFile(f);
    }
    CloseHandle(f);
}
static void Wipe(const char *dir)
{
    char p[MAX_PATH];
    WIN32_FIND_DATAA fd;
    HANDLE h;
    sprintf_s(p, sizeof p, "%s\\*", dir);
    if ((h = FindFirstFileA(p, &fd)) != INVALID_HANDLE_VALUE) {
        do {
            if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, "..")) continue;
            sprintf_s(p, sizeof p, "%s\\%s", dir, fd.cFileName);
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) Wipe(p);
            else DeleteFileA(p);
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    RemoveDirectoryA(dir);
}
static char *ReadReport(void)  // the whole custom_report.txt (malloc'd, NULL = missing)
{
    char p[MAX_PATH], *b;
    HANDLE h;
    DWORD sz, got = 0;
    sprintf_s(p, sizeof p, "%slogs\\custom_report.txt", g_own);
    h = CreateFileA(p, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return NULL;
    sz = GetFileSize(h, NULL);
    b = (char *)calloc(sz + 1, 1);
    ReadFile(h, b, sz, &got, NULL);
    CloseHandle(h);
    return b;
}
static int Lines(const char *rep, const char *kind)  // data lines (not "# ") of that kind
{
    int n = 0;
    const char *p = rep;
    size_t kl = strlen(kind);
    while (*p) {
        if (!strncmp(p, kind, kl) && p[kl] == '\t') ++n;
        p = strchr(p, '\n');
        if (!p) break;
        ++p;
    }
    return n;
}
static int LineHas(const char *rep, const char *kind, const char *key, const char *result)  // a data line: kind TAB key ... TAB result
{
    const char *p = rep;
    size_t kl = strlen(kind), ke = strlen(key);
    while (*p) {
        const char *e = strchr(p, '\n');
        size_t len = e ? (size_t)(e - p) : strlen(p);
        if (len > kl + ke && !strncmp(p, kind, kl) && p[kl] == '\t' && !strncmp(p + kl + 1, key, ke) && p[kl + 1 + ke] == '\t') {
            char tab[16], ln[1500];
            sprintf_s(tab, sizeof tab, "\t%s\t", result);
            memcpy(ln, p, len < sizeof ln - 1 ? len : sizeof ln - 1);
            ln[len < sizeof ln - 1 ? len : sizeof ln - 1] = 0;
            if (strstr(ln, tab)) return 1;
        }
        if (!e) break;
        p = e + 1;
    }
    return 0;
}

static int g_crashed;
static void RunScan(void)  // CuInit (-> HsScanDone), a crash = a failed check
{
    g_crashed = 0;
    __try {
        CuInit();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_crashed = 1;
    }
}
static void NewCase(const char *name)
{
    char logs[MAX_PATH];
    Wipe(g_root);
    CreateDirectoryA(g_root, NULL);
    strcpy_s(g_dir, sizeof g_dir, g_root);
    sprintf_s(g_ownBuf, sizeof g_ownBuf, "%sSH4Refined\\", g_root);
    sprintf_s(g_iniPath, sizeof g_iniPath, "%sSH4Refined\\SH4Refined.ini", g_root);
    Mk("SH4Refined\\custom");
    sprintf_s(logs, sizeof logs, "SH4Refined\\logs");
    Mk(logs);
    // fresh session state per case (the dll's statics)
    g_hsSessionPath[0] = 0;
    g_hsScan = 0;
    g_logLen = 0;
    g_logBuf[0] = 0;
    printf("-- case: %s\n", name);
}
static const char *kDds = "DDS fake";

int main(void)
{
    char tmp[MAX_PATH], *rep;
    GetTempPathA(sizeof tmp, tmp);
    sprintf_s(g_root, sizeof g_root, "%shsscan372_%lu\\", tmp, GetCurrentProcessId());
    if (strstr(g_root, "Silent Hill 4") || strstr(g_root, "GOGGalaxy")) return 2;  // (never a game folder)

    // (1) ONE loose Wide Art file, a Content Manager name
    NewCase("1 one loose widescreen file");
    Mk("SH4Refined\\custom\\widescreen");
    Put("SH4Refined\\custom\\widescreen\\038ac0584929d18d title.dds", kDds, 200);
    RunScan();
    CHECK(!g_crashed, "case 1: CuInit crashed (access violation in the scan)");
    rep = g_crashed ? NULL : ReadReport();
    CHECK(rep != NULL, "case 1: custom_report.txt missing");
    if (rep) {
        CHECK(strstr(rep, "# scan 1") != NULL, "case 1: no '# scan 1'\n%s", rep);
        CHECK(Lines(rep, "widescreen") == 1, "case 1: widescreen lines = %d\n%s", Lines(rep, "widescreen"), rep);
        CHECK(LineHas(rep, "widescreen", "038ac0584929d18d", "used"), "case 1: key / used\n%s", rep);
        CHECK(Lines(rep, "textures") == 0, "case 1: no texture line");
        free(rep);
    }

    // (2) ONE loose texture
    NewCase("2 one loose texture");
    Mk("SH4Refined\\custom\\textures");
    Put("SH4Refined\\custom\\textures\\0123456789abcdef.dds", kDds, 200);
    RunScan();
    CHECK(!g_crashed, "case 2: CuInit crashed");
    rep = g_crashed ? NULL : ReadReport();
    CHECK(rep != NULL, "case 2: custom_report.txt missing");
    if (rep) {
        CHECK(strstr(rep, "# scan 1") != NULL, "case 2: no '# scan 1'");
        CHECK(Lines(rep, "textures") == 1, "case 2: texture lines = %d\n%s", Lines(rep, "textures"), rep);
        CHECK(LineHas(rep, "textures", "0123456789abcdef", "used"), "case 2: key / used\n%s", rep);
        free(rep);
    }

    // (3) two keys with two layers each (a pack + loose) and a duplicate in one folder
    NewCase("3 two keys, two layers, a duplicate");
    Mk("SH4Refined\\custom\\textures");
    Mk("SH4Refined\\custom\\Pack A\\textures");
    Put("SH4Refined\\custom\\textures\\1111111111111111.dds", kDds, 200);
    Put("SH4Refined\\custom\\Pack A\\textures\\1111111111111111.dds", kDds, 201);
    Put("SH4Refined\\custom\\textures\\2222222222222222.dds", kDds, 202);
    Put("SH4Refined\\custom\\textures\\2222222222222222 b.dds", kDds, 203);  // the same key, same folder: a duplicate
    Put("SH4Refined\\custom\\Pack A\\textures\\2222222222222222.dds", kDds, 204);
    RunScan();
    CHECK(!g_crashed, "case 3: CuInit crashed");
    rep = g_crashed ? NULL : ReadReport();
    CHECK(rep != NULL, "case 3: custom_report.txt missing");
    if (rep) {
        CHECK(strstr(rep, "# scan 1") != NULL, "case 3: no '# scan 1'");
        CHECK(Lines(rep, "textures") == 5, "case 3: texture lines = %d (want 5)\n%s", Lines(rep, "textures"), rep);
        CHECK(LineHas(rep, "textures", "1111111111111111", "used") && LineHas(rep, "textures", "1111111111111111", "conflict"), "case 3: key 1 used + conflict\n%s", rep);
        CHECK(LineHas(rep, "textures", "2222222222222222", "used") && LineHas(rep, "textures", "2222222222222222", "duplicate") &&
              LineHas(rep, "textures", "2222222222222222", "conflict"), "case 3: key 2 used + duplicate + conflict\n%s", rep);
        free(rep);
    }

    // (4) empty custom folder
    NewCase("4 empty custom");
    RunScan();
    CHECK(!g_crashed, "case 4: CuInit crashed");
    rep = g_crashed ? NULL : ReadReport();
    CHECK(rep != NULL, "case 4: custom_report.txt missing");
    if (rep) {
        CHECK(strstr(rep, "# scan 1") != NULL, "case 4: no scan 1\n%s", rep);
        CHECK(Lines(rep, "widescreen") == 0 && Lines(rep, "textures") == 0, "case 4: no file lines\n%s", rep);
        free(rep);
    }

    // (5) v3.115.0 X1: a pack with a cheats.ini alone: one "ignored" line, no [Cheats] section, the kind's name still in kinds=
    NewCase("5 a pack with a cheats.ini alone");
    Mk("SH4Refined\\custom\\My Trainer\\cheats");
    Put("SH4Refined\\custom\\My Trainer\\cheats\\cheats.ini", "[Cheat.A]\nkind=freeze\n", 0);
    RunScan();
    CHECK(!g_crashed, "case 5: CuInit crashed");
    rep = g_crashed ? NULL : ReadReport();
    CHECK(rep != NULL, "case 5: custom_report.txt missing");
    if (rep) {
        CHECK(Lines(rep, "cheats") == 1 && LineHas(rep, "cheats", "cheats.ini", "ignored") && strstr(rep, "use the editor in the game"), "case 5: one ignored line\n%s", rep);
        free(rep);
    }
    {
        char ses[4096];
        HsSession s = g_hs;
        s.state = s.pokeDir = s.menuFont = s.menuFontFile = "";
        CHECK(HsFormatSession(ses, sizeof ses, &s) && !strstr(ses, "[Cheats]") && strstr(ses, "preview,cheats,spots\r\n") && strstr(ses, "\r\nignored=1\r\n") && strstr(ses, "\r\npacks=1\r\n"),
              "case 5: the session file\n%s", ses);
    }

    Wipe(g_root);
    printf("hsscan_test: %d checks, %d failed\n", g_checks, g_fails);
    return g_fails ? 1 : 0;
}
