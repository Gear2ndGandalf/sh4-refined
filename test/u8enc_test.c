// v3.75 unit E (B3-10, E3-08, B3-08): native test of src\u8enc_sim.h and its users.
//   B3-10: OwnIniState (ownfolder.inc) reads a UTF-16 LE / UTF-16 BE / UTF-8-BOM SH4Refined.ini as a valid one, converts it once
//          to UTF-8 without BOM in place (a copy SH4Refined.ini.utf16.bak first); binary garbage is still BAD and untouched.
//   E3-08: a [Textures] Folder / PokeDir with accents or CJK (UTF-8 in the ini) opens through the W helpers of u8path.inc
//          (attributes, enumeration, file open) on a folder the test makes inside test\work\ (removed afterwards).
//   B3-08: the report text mixes ACP bytes (the game folder) and UTF-8 (pack names): U8MixedFromAcp keeps UTF-8 as it is.
// build: test\build_u8enc_test.cmd
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
static int fails, checks;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)
static void Say(const char *pre, const char *fmt, va_list ap) { printf("    %s", pre); vprintf(fmt, ap); printf("\n"); }
static void Log(const char *fmt, ...) { va_list ap; va_start(ap, fmt); Say("", fmt, ap); va_end(ap); }
static void LogV(const char *fmt, ...) { va_list ap; va_start(ap, fmt); Say("[v] ", fmt, ap); va_end(ap); }
static void LogAnomaly(const char *area, const char *fmt, ...) { va_list ap; va_start(ap, fmt); printf("    ANOMALY: %s: ", area); Say("", fmt, ap); va_end(ap); }
static char g_dir[MAX_PATH];
#include "..\src\file_names.inc"
#include "..\src\logrotate_sim.h"
#include "..\src\logrotate.inc"
#include "..\src\ownfolder.inc"
#include "..\src\u8path.inc"

static char g_work[MAX_PATH];  // test\work\u8enc_scratch\ (ends with a backslash)

static void Put(const char *name, const void *data, size_t n)
{
    char p[MAX_PATH]; FILE *f;
    sprintf_s(p, sizeof p, "%s%s", g_work, name);
    if (fopen_s(&f, p, "wb") || !f) { printf("    (could not write %s)\n", p); return; }
    fwrite(data, 1, n, f); fclose(f);
}
static size_t Get(const char *name, char *out, size_t cap)  // bytes of the file (0 = none)
{
    char p[MAX_PATH]; FILE *f; size_t n;
    sprintf_s(p, sizeof p, "%s%s", g_work, name);
    if (fopen_s(&f, p, "rb") || !f) return 0;
    n = fread(out, 1, cap - 1, f); fclose(f); out[n] = 0;
    return n;
}
static void Rm(const char *name) { char p[MAX_PATH]; sprintf_s(p, sizeof p, "%s%s", g_work, name); DeleteFileA(p); }
static int Same(const char *name, const void *data, size_t n)
{
    static char b[4096];
    return Get(name, b, sizeof b) == n && !memcmp(b, data, n);
}

// the ini text, as UTF-16 LE / BE (with BOM) built here from ASCII + one CJK char (U+65E5) in a Folder value
static const char kIniA[] = "; SH4 Refined\r\n[Window]\r\nEnable=1\r\n[Textures]\r\nFolder=";
static const char kIniTail[] = "\r\n";
static size_t BuildUtf16(unsigned char *o, int be)
{
    static const unsigned short cjk = 0x65E5;
    size_t n = 0, i;
    unsigned short u[256]; size_t m = 0;
    u[m++] = 0xFEFF;
    for (i = 0; kIniA[i]; ++i) u[m++] = (unsigned char)kIniA[i];
    u[m++] = cjk;
    for (i = 0; kIniTail[i]; ++i) u[m++] = (unsigned char)kIniTail[i];
    for (i = 0; i < m; ++i) { o[n++] = be ? (unsigned char)(u[i] >> 8) : (unsigned char)u[i]; o[n++] = be ? (unsigned char)u[i] : (unsigned char)(u[i] >> 8); }
    return n;
}
static const char kUtf8Ini[] = "; SH4 Refined\r\n[Window]\r\nEnable=1\r\n[Textures]\r\nFolder=\xE6\x97\xA5\r\n";

static void TestIni(int be)
{
    unsigned char raw[512]; char path[MAX_PATH]; char b[1024];
    const size_t n = BuildUtf16(raw, be);
    const char *name = be ? "ini_be.ini" : "ini_le.ini";
    char bak[64];
    sprintf_s(path, sizeof path, "%s%s", g_work, name);
    sprintf_s(bak, sizeof bak, "%s.utf16.bak", name);
    Rm(bak);
    Put(name, raw, n);
    CHECK(OwnIniState(path) == OWNI_VALID);
    CHECK(strstr(g_ownIniEnc, be ? "UTF-16 BE" : "UTF-16 LE") != NULL);  // one log line, flushed by OwnIniEncNote
    g_ownIniEnc[0] = 0;
    CHECK(Same(name, kUtf8Ini, sizeof kUtf8Ini - 1));       // converted in place: UTF-8, no BOM, CRLF kept
    CHECK(Same(bak, raw, n));                                // the original, kept beside it
    CHECK(OwnIniState(path) == OWNI_VALID);                  // the second look changes nothing
    CHECK(Same(name, kUtf8Ini, sizeof kUtf8Ini - 1));
    CHECK(Get(bak, b, sizeof b) == n);
}
// SH4-375-103: the one-time rewrite keeps the original safe: snapshot, verified backup (numbered when a different one is there),
// unchanged-since-read check, temp file + atomic replace; any failure leaves the original bytes as they were.
static int g_hookStage, g_hookRan;
static char g_hookPath[MAX_PATH];
static void HookCorrupt(int stage, const char *path)   // stage 1 (after the backup write): damage the backup
{
    FILE *f;
    if (stage != g_hookStage) return;
    g_hookRan = 1;
    if (!fopen_s(&f, path, "wb") && f) { fputs("damaged", f); fclose(f); }
}
static void HookChange(int stage, const char *path)    // stage 2 (before the replace): the user saves the ini meanwhile
{
    FILE *f;
    if (stage != g_hookStage) return;
    g_hookRan = 1;
    if (!fopen_s(&f, path, "ab") && f) { fputs("\r\nJunk=1", f); fclose(f); }
}
static int NoTemp(const char *name)
{
    WIN32_FIND_DATAA fd; char pat[MAX_PATH]; HANDLE h; int none;
    sprintf_s(pat, sizeof pat, "%s%s.sh4r-enc-*.tmp", g_work, name);
    h = FindFirstFileA(pat, &fd);
    none = h == INVALID_HANDLE_VALUE;
    if (!none) FindClose(h);
    return none;
}
static void TestRecodeSafety(void)
{
    unsigned char raw[512]; char path[MAX_PATH], p[MAX_PATH]; char b[1024];
    const size_t n = BuildUtf16(raw, 0);
    // an existing DIFFERENT backup: kept; the snapshot goes to .utf16.1.bak
    sprintf_s(path, sizeof path, "%sini_nb.ini", g_work);
    Put("ini_nb.ini", raw, n); Put("ini_nb.ini.utf16.bak", "OLD", 3);
    CHECK(OwnIniState(path) == OWNI_VALID);
    g_ownIniEnc[0] = 0;
    CHECK(Same("ini_nb.ini.utf16.bak", "OLD", 3));
    CHECK(Same("ini_nb.ini.utf16.1.bak", raw, n));
    CHECK(Same("ini_nb.ini", kUtf8Ini, sizeof kUtf8Ini - 1));
    // an existing backup holding the SAME bytes is used as it is (no numbered copy)
    sprintf_s(path, sizeof path, "%sini_nb2.ini", g_work);
    Put("ini_nb2.ini", raw, n); Put("ini_nb2.ini.utf16.bak", raw, n);
    CHECK(OwnIniState(path) == OWNI_VALID);
    g_ownIniEnc[0] = 0;
    CHECK(Same("ini_nb2.ini", kUtf8Ini, sizeof kUtf8Ini - 1) && Get("ini_nb2.ini.utf16.1.bak", b, sizeof b) == 0);
    // all ten backup names taken by other bytes: not converted
    {
        int k; char nm[64];
        Put("ini_nb3.ini", raw, n); Put("ini_nb3.ini.utf16.bak", "OLD", 3);
        for (k = 1; k <= 9; ++k) { sprintf_s(nm, sizeof nm, "ini_nb3.ini.utf16.%d.bak", k); Put(nm, "OLD", 3); }
        sprintf_s(path, sizeof path, "%sini_nb3.ini", g_work);
        CHECK(OwnIniState(path) == OWNI_VALID);
        CHECK(g_ownIniEnc[0] != 0 && Same("ini_nb3.ini", raw, n) && NoTemp("ini_nb3.ini"));
        g_ownIniEnc[0] = 0;
        for (k = 1; k <= 9; ++k) { sprintf_s(nm, sizeof nm, "ini_nb3.ini.utf16.%d.bak", k); Rm(nm); }
        Rm("ini_nb3.ini.utf16.bak");
    }
    // the backup does not read back equal: the original stays
    sprintf_s(path, sizeof path, "%sini_vf.ini", g_work);
    Put("ini_vf.ini", raw, n);
    g_ownIniHook = HookCorrupt; g_hookStage = 1; g_hookRan = 0;
    CHECK(OwnIniState(path) == OWNI_VALID);                  // the settings are still read from the converted text in memory
    g_ownIniHook = NULL;
    CHECK(g_hookRan && Same("ini_vf.ini", raw, n) && NoTemp("ini_vf.ini") && g_ownIniEnc[0] != 0);
    g_ownIniEnc[0] = 0;
    // the ini changed between the read and the replace: not converted this start
    sprintf_s(path, sizeof path, "%sini_ch.ini", g_work);
    Put("ini_ch.ini", raw, n);
    g_ownIniHook = HookChange; g_hookStage = 2; g_hookRan = 0;
    CHECK(OwnIniState(path) == OWNI_VALID);
    g_ownIniHook = NULL;
    {
        static char want[600]; size_t w = n;
        memcpy(want, raw, n); memcpy(want + w, "\r\nJunk=1", 8); w += 8;
        CHECK(g_hookRan && Same("ini_ch.ini", want, w) && NoTemp("ini_ch.ini") && g_ownIniEnc[0] != 0);
    }
    g_ownIniEnc[0] = 0;
    // a read-only ini: not replaced, original bytes the same, no temp file left
    sprintf_s(path, sizeof path, "%sini_ro.ini", g_work);
    Put("ini_ro.ini", raw, n);
    SetFileAttributesA(path, FILE_ATTRIBUTE_READONLY);
    CHECK(OwnIniState(path) == OWNI_VALID);
    CHECK(Same("ini_ro.ini", raw, n) && NoTemp("ini_ro.ini") && g_ownIniEnc[0] != 0);
    g_ownIniEnc[0] = 0;
    SetFileAttributesA(path, FILE_ATTRIBUTE_NORMAL);
    (void)p; (void)g_hookPath;
}
static void TestBom(void)
{
    static const char ini[] = "[Window]\r\nEnable=1\r\n";  // [Window] on line 1: the BOM sits in front of the section header
    char path[MAX_PATH]; char data[64];
    memcpy(data, "\xEF\xBB\xBF", 3); memcpy(data + 3, ini, sizeof ini - 1);
    sprintf_s(path, sizeof path, "%sini_bom.ini", g_work);
    Put("ini_bom.ini", data, 3 + sizeof ini - 1);
    CHECK(OwnIniState(path) == OWNI_VALID);
    CHECK(Same("ini_bom.ini", ini, sizeof ini - 1));  // BOM dropped (GetPrivateProfileString would not find line 1's section)
}
static void TestGarbage(void)
{
    char path[MAX_PATH]; unsigned char g[200]; int i;
    for (i = 0; i < 200; ++i) g[i] = (unsigned char)((i * 37 + 11) | 1);
    g[0] = 0xFF; g[1] = 0xFE;  // even a BOM-looking start: no [Window] after the conversion
    sprintf_s(path, sizeof path, "%sini_junk.ini", g_work);
    Put("ini_junk.ini", g, sizeof g);
    CHECK(OwnIniState(path) == OWNI_BAD);
    CHECK(Same("ini_junk.ini", g, sizeof g));                // untouched
    {
        char b[8]; CHECK(Get("ini_junk.ini.utf16.bak", b, sizeof b) == 0);
    }
    g[0] = 0; g[1] = 1;  // plain junk
    Put("ini_junk2.ini", g, sizeof g);
    sprintf_s(path, sizeof path, "%sini_junk2.ini", g_work);
    CHECK(OwnIniState(path) == OWNI_BAD);
}

#define FOLDER_U8 "caf\xC3\xA9_\xE6\x97\xA5\xE6\x9C\xAC"   // "cafe-acute_" + two CJK characters
#define FOLDER_W L"caf\u00e9_\u65e5\u672c"
static void TestFolder(void)
{
    char dir[MAX_PATH], pat[MAX_PATH], file[MAX_PATH], tmp[MAX_PATH], nm[MAX_PATH], line[64];
    WCHAR wd[MAX_PATH], wf[MAX_PATH];
    WIN32_FIND_DATAW fd; HANDLE h; FILE *f = NULL; DWORD put;
    U8JoinDir(dir, sizeof dir, g_work, FOLDER_U8);           // base = the ACP game folder, rel = the ini's UTF-8 value
    CHECK(U8Valid(dir, strlen(dir)));
    swprintf_s(wd, MAX_PATH, L"%S%s", g_work, FOLDER_W);
    CreateDirectoryW(wd, NULL);
    swprintf_s(wf, MAX_PATH, L"%s\\0123456789abcdef.dds", wd);
    h = CreateFileW(wf, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL); WriteFile(h, "DDS ", 4, &put, NULL); CloseHandle(h);
    swprintf_s(wf, MAX_PATH, L"%s\\exclude.txt", wd);
    h = CreateFileW(wf, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL); WriteFile(h, "abc\n", 4, &put, NULL); CloseHandle(h);
    { DWORD a = U8GetAttr(dir); CHECK(a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY)); }        // existence test
    sprintf_s(pat, sizeof pat, "%s\\*.dds", dir);
    h = U8FindFirst(pat, &fd);                                                                                   // enumeration
    CHECK(h != INVALID_HANDLE_VALUE);
    if (h != INVALID_HANDLE_VALUE) { CHECK(U8FromW(fd.cFileName, -1, nm, sizeof nm) && !strcmp(nm, "0123456789abcdef.dds")); FindClose(h); }
    sprintf_s(file, sizeof file, "%s\\0123456789abcdef.dds", dir);
    h = U8CreateFile(file, GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING, 0);                                      // file open
    CHECK(h != INVALID_HANDLE_VALUE); if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    sprintf_s(file, sizeof file, "%s\\exclude.txt", dir);
    CHECK(!U8Fopen(&f, file, L"r") && f && fgets(line, sizeof line, f) && !strncmp(line, "abc", 3)); if (f) fclose(f);
    sprintf_s(file, sizeof file, "%s\\session.ini.tmp", dir);                                                    // write chain
    sprintf_s(tmp, sizeof tmp, "%s\\session.ini", dir);
    h = U8CreateFile(file, GENERIC_WRITE, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL);
    CHECK(h != INVALID_HANDLE_VALUE); if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    CHECK(U8MoveFileEx(file, tmp, MOVEFILE_REPLACE_EXISTING));
    { WIN32_FILE_ATTRIBUTE_DATA a; CHECK(U8GetAttrEx(tmp, &a)); }
    CHECK(U8DeleteFile(tmp));
    sprintf_s(file, sizeof file, "%s\\app", dir);
    CHECK(U8CreateDir(file) && (U8GetAttr(file) & FILE_ATTRIBUTE_DIRECTORY));
    {   // removed afterwards (W API)
        WCHAR w[MAX_PATH];
        swprintf_s(w, MAX_PATH, L"%s\\app", wd); RemoveDirectoryW(w);
        swprintf_s(w, MAX_PATH, L"%s\\0123456789abcdef.dds", wd); DeleteFileW(w);
        swprintf_s(w, MAX_PATH, L"%s\\exclude.txt", wd); DeleteFileW(w);
        RemoveDirectoryW(wd);
        CHECK(GetFileAttributesW(wd) == INVALID_FILE_ATTRIBUTES);
    }
}
static void TestReportText(void)
{
    static const char txt[] = "game=C:\\caf\xE9\\ pack=\xD0\x9F\xD0\xB0\xD0\xBA \xE6\x97\xA5 ascii\r\n";
    char out[256]; size_t r = U8MixedFromAcp(txt, sizeof txt - 1, out, sizeof out);
    CHECK(r != (size_t)-1 && r == strlen(out));
    CHECK(U8Valid(out, r));
    CHECK(strstr(out, " pack=\xD0\x9F\xD0\xB0\xD0\xBA \xE6\x97\xA5 ascii\r\n") != NULL);   // the UTF-8 names untouched, not double-encoded
    CHECK(!strstr(out, "\xC3\x90"));                                                                  // (double encoding of U+041F's lead byte)
    CHECK(U8MixedFromAcp(txt, sizeof txt - 1, out, 8) == (size_t)-1);
}

int main(void)
{
    char exe[MAX_PATH], *sl;
    GetModuleFileNameA(NULL, exe, MAX_PATH);
    if ((sl = strrchr(exe, '\\')) != NULL) *sl = 0;          // ...\test\out
    if ((sl = strrchr(exe, '\\')) != NULL) *sl = 0;          // ...\test
    {
        char t[MAX_PATH];
        sprintf_s(t, sizeof t, "%s\\work", exe); CreateDirectoryA(t, NULL);
        sprintf_s(t, sizeof t, "%s\\work\\u8enc_scratch", exe); CreateDirectoryA(t, NULL);
        sprintf_s(g_work, sizeof g_work, "%s\\", t);
    }
    TestIni(0);
    TestIni(1);
    TestRecodeSafety();
    TestBom();
    TestGarbage();
    TestFolder();
    TestReportText();
    {   // clean up
        static const char *k[] = { "ini_le.ini", "ini_le.ini.utf16.bak", "ini_be.ini", "ini_be.ini.utf16.bak", "ini_bom.ini", "ini_bom.ini.utf8bom.bak", "ini_junk.ini", "ini_junk2.ini",
            "ini_nb.ini", "ini_nb.ini.utf16.bak", "ini_nb.ini.utf16.1.bak", "ini_nb2.ini", "ini_nb2.ini.utf16.bak", "ini_nb3.ini",
            "ini_vf.ini", "ini_vf.ini.utf16.bak", "ini_ch.ini", "ini_ch.ini.utf16.bak", "ini_ro.ini", "ini_ro.ini.utf16.bak" };
        char t[MAX_PATH]; size_t i;
        for (i = 0; i < sizeof k / sizeof *k; ++i) Rm(k[i]);
        sprintf_s(t, sizeof t, "%s", g_work); t[strlen(t) - 1] = 0; RemoveDirectoryA(t);
    }
    printf("%d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
