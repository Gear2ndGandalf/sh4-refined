// v3.66 PK366: tests src\ownfolder.inc (the mod's own folder SH4Refined\: the write probe, the root layout fallback, the
// first-start migration, the ini copy and quarantine, the readers' fallbacks) and file_names.inc's v2.1 names, on scratch
// game folders under %TEMP% (never the game's). Build: test\build_ownfolder_test.cmd
// Cases (staging\v365_next\misc\DESIGN.md r2 3.3, Codex R2C-001 / -002 / R2C-PKG-001 .. -003):
//   1 a new install; 2 an update from the v3.65 root layout (ini, logs, logs\ with more archives than Keep, the mute marker,
//   the F7 set, preview.dds) + LogRotate after it; 3 the same start again (nothing moves); 4 clashes (a downgrade and back);
//   5 a picture set that cannot move (rolled back, read from the game folder); 6 an invalid sub ini + a valid root ini;
//   7 an invalid sub ini, no root ini; 8 both valid; 9 a file named SH4Refined; 10 SH4Refined\ not writable (deny ACL) with
//   an invalid ini there (the compatibility failure) and with a valid one; 11 a temp left over; 12 an empty root ini;
//   13 v2.1's SH4WindowMod.* names; 14 a locked root ini and a locked mute marker.
// v3.66 fix round 2 (Codex pass 2): 11 + 15 PK366-001 (only an exact SH4Refined.ini.sh4r-copy-<pid>.tmp is removed);
//   16 PK366-002 (the write probe never truncates or deletes a file it did not make); 17 PK366-003 (a mute marker left in
//   SH4Refined\ is handed over in the root layout: moved, or copied once with a record when SH4Refined\ is read-only).
// v3.66 fix round 3 (Codex confirm of fix 2): 11 / 15 / 18 REV366-001 (an exact temp name is removed only when its bytes are
//   the game folder's ini's first bytes); 19 REV366-002 (the record names a marker by size, times and a digest of its bytes).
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
static char g_dir[MAX_PATH];  // the scratch game folder (sh4windowmod.c's global)
#include "..\src\file_names.inc"
#include "..\src\logrotate_sim.h"
#include "..\src\logrotate.inc"
#include "..\src\ownfolder.inc"

static const char kOwnLog[] = "08:00:00.000 SH4 Refined v3.65.0 loading (winmm.dll proxy, game base 00400000)\r\n"
                              "08:00:00.001 log: started 2026-11-20 08:00:00 (local time)\r\n";
static const char kIni[] = "; SH4 Refined\r\n[Window]\r\nEnable=1\r\n[Input]\r\nOmniMove=Off\r\n";
static const char kHalf[] = "; SH4 Refined\r\n[Win";  // the first bytes of kIni (an unfinished copy of it; REV366-001)
static char note[8192], anom[4096];

static void P(char *o, const char *rel) { sprintf_s(o, MAX_PATH, "%s%s", g_dir, rel); }
static void Put(const char *rel, const char *text)
{
    char p[MAX_PATH]; FILE *f;
    P(p, rel);
    if (fopen_s(&f, p, "wb") || !f) { printf("    (could not write %s)\n", p); return; }
    fputs(text, f); fclose(f);
}
static int Has(const char *rel, const char *text)  // 1 = the file is there (with exactly text, unless NULL)
{
    char p[MAX_PATH]; static char b[4096]; FILE *f; size_t n;
    P(p, rel);
    if (GetFileAttributesA(p) == INVALID_FILE_ATTRIBUTES || fopen_s(&f, p, "rb") || !f) return 0;
    n = fread(b, 1, sizeof b - 1, f); fclose(f); b[n] = 0;
    return !text || !strcmp(b, text);
}
static void Dir(const char *rel) { char p[MAX_PATH]; P(p, rel); CreateDirectoryA(p, NULL); }
static int Count(const char *relPat)  // files matching a pattern
{
    char p[MAX_PATH]; WIN32_FIND_DATAA fd; HANDLE h; int n = 0;
    P(p, relPat);
    h = FindFirstFileA(p, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) ++n; while (FindNextFileA(h, &fd));
    FindClose(h);
    return n;
}
static void Wipe(const char *path)  // the scratch folder only
{
    char pat[MAX_PATH], p[MAX_PATH]; WIN32_FIND_DATAA fd; HANDLE h;
    sprintf_s(pat, sizeof pat, "%s\\*", path);
    h = FindFirstFileA(pat, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, "..")) continue;
            sprintf_s(p, sizeof p, "%s\\%s", path, fd.cFileName);
            SetFileAttributesA(p, FILE_ATTRIBUTE_NORMAL);
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) Wipe(p); else DeleteFileA(p);
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    RemoveDirectoryA(path);
}
static void Fresh(void)
{
    char base[MAX_PATH];
    strcpy_s(base, sizeof base, g_dir);
    base[strlen(base) - 1] = 0;
    Wipe(base);
    CreateDirectoryA(base, NULL);
}
// One start's file work, in sh4windowmod.c Init's order; ini = the settings file chosen
static int Start(char *ini)
{
    int layout;
    note[0] = anom[0] = 0;
    layout = OwnDirInit(g_dir, g_own, sizeof g_own, note, sizeof note, anom, sizeof anom);
    g_ownLayout = layout;
    OldNamesMove(g_dir, g_own, note, sizeof note);
    OwnIniQuarantine(g_dir, note, sizeof note, anom, sizeof anom);
    if (layout) OwnMigrate(g_dir, g_own, note, sizeof note);
    OwnSettingsPath(g_dir, layout, ini, MAX_PATH, note, sizeof note, anom, sizeof anom);
    printf("  layout %d, moved %d, ini %s\n    note: %s\n    anomaly: %s\n", layout, g_ownMoved, ini + strlen(g_dir), note, anom);
    return layout;
}
static int Same(const char *ini, const char *rel) { char p[MAX_PATH]; P(p, rel); return !_stricmp(ini, p); }
static void Deny(const char *rel, int on)  // SH4Refined\ not writable: Everyone denied "add file / add folder" (and back)
{
    char p[MAX_PATH], cmd[MAX_PATH + 96];
    P(p, rel);
    if (on) sprintf_s(cmd, sizeof cmd, "icacls \"%s\" /deny *S-1-1-0:(WD,AD) >nul", p);
    else sprintf_s(cmd, sizeof cmd, "icacls \"%s\" /remove:d *S-1-1-0 >nul", p);
    system(cmd);
}
// PK366-003: SH4Refined\ read-only for real: no new file, no delete of a file in it, no move out (the folder denies add file /
// add folder / delete child, the marker denies delete), and back
static void DenyRo(const char *folderRel, const char *fileRel, int on)
{
    char p[MAX_PATH], f[MAX_PATH], cmd[2 * MAX_PATH + 96];
    P(p, folderRel); P(f, fileRel);
    if (on) sprintf_s(cmd, sizeof cmd, "icacls \"%s\" /deny *S-1-1-0:(WD,AD,DC) >nul && icacls \"%s\" /deny *S-1-1-0:(DE) >nul", p, f);
    else sprintf_s(cmd, sizeof cmd, "icacls \"%s\" /remove:d *S-1-1-0 >nul & icacls \"%s\" /remove:d *S-1-1-0 >nul", f, p);
    system(cmd);
}
// REV366-002: the file's bytes replaced in place (same size) and both its times put back as they were
static int Rewrite(const char *rel, const char *text)
{
    char p[MAX_PATH]; HANDLE h; FILETIME c, a, w; DWORD n = 0; int ok;
    P(p, rel);
    h = CreateFileA(p, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    ok = GetFileTime(h, &c, &a, &w) && WriteFile(h, text, (DWORD)strlen(text), &n, NULL) && n == strlen(text);
    CloseHandle(h);
    h = CreateFileA(p, FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    ok = ok && SetFileTime(h, &c, NULL, &w);
    CloseHandle(h);
    return ok;
}

// v3.76 L3: a listing of everything under a folder: "<rel>\" for a folder, "<rel>|<size>|<fnv of the bytes>" for a file (a link is not entered)
static void Tree(const char *abs, const char *rel, char *out, size_t cap)
{
    char pat[MAX_PATH], p[MAX_PATH], r[MAX_PATH], line[MAX_PATH + 48];
    WIN32_FIND_DATAA fd; HANDLE h;
    if (!*rel) out[0] = 0;
    sprintf_s(pat, sizeof pat, "%s\\*", abs);
    if (!*rel && abs[strlen(abs) - 1] == '\\') sprintf_s(pat, sizeof pat, "%s*", abs);
    h = FindFirstFileA(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, "..")) continue;
        sprintf_s(p, sizeof p, "%s%s%s", abs, abs[strlen(abs) - 1] == '\\' ? "" : "\\", fd.cFileName);
        sprintf_s(r, sizeof r, "%s%s%s", rel, *rel ? "\\" : "", fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            sprintf_s(line, sizeof line, "%s\\\n", r); strcat_s(out, cap, line);
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) Tree(p, r, out, cap);
        } else {
            FILE *f; unsigned long long hv = 1469598103934665603ull; size_t n, i; static unsigned char b[8192]; unsigned long long sz = 0;
            if (!fopen_s(&f, p, "rb") && f) {
                while ((n = fread(b, 1, sizeof b, f)) > 0) { sz += n; for (i = 0; i < n; ++i) hv = (hv ^ b[i]) * 1099511628211ull; }
                fclose(f);
            }
            sprintf_s(line, sizeof line, "%s|%llu|%llx\n", r, sz, hv); strcat_s(out, cap, line);
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
}
static int Lost(const char *before, const char *after)  // 1 = a file's (size|bytes) of before is not in after under any name
{
    const char *l = before;
    while (*l) {
        const char *e = strchr(l, '\n'), *bar = (const char *)memchr(l, '|', e ? (size_t)(e - l) : strlen(l));
        if (bar) {
            char key[96]; size_t n = (size_t)((e ? e : l + strlen(l)) - bar);
            if (n >= sizeof key) n = sizeof key - 1;
            memcpy(key, bar, n); key[n] = 0;
            if (!strstr(after, key)) { printf("    LOST: %.*s\n", (int)(e ? e - l : 0), l); return 1; }
        }
        if (!e) break;
        l = e + 1;
    }
    return 0;
}
static void StampOf(const char *path, FILETIME *w, char *bytes, size_t n)  // the write time and the bytes of a file
{
    HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    DWORD got = 0;
    memset(w, 0, sizeof *w); bytes[0] = 0;
    if (h == INVALID_HANDLE_VALUE) return;
    GetFileTime(h, NULL, NULL, w);
    if (ReadFile(h, bytes, (DWORD)n - 1, &got, NULL)) bytes[got] = 0;
    CloseHandle(h);
}

int main(void)
{
    char ini[MAX_PATH], p[MAX_PATH], q[MAX_PATH], nm[64], rot[2048], ra[512];
    int i;
    {   // v3.76 L1: the work folder is test\out\ownfolder_work\ beside this exe (inside the project; was %TEMP%)
        char *sl;
        GetModuleFileNameA(NULL, g_dir, MAX_PATH);
        sl = strrchr(g_dir, '\\');
        if (sl) sl[1] = 0;
        strcat_s(g_dir, MAX_PATH, "ownfolder_work\\");
        CreateDirectoryA(g_dir, NULL);
    }

    printf("1. a new install\n");
    Fresh();
    CHECK(Start(ini) == 1);
    CHECK(Same(ini, "SH4Refined\\SH4Refined.ini")); CHECK(!Has("SH4Refined\\SH4Refined.ini", NULL));  // (CreateIni writes it)
    CHECK(Count("SH4Refined\\.write_probe*") == 0); CHECK(strstr(note, "SH4Refined\\ made") != NULL); CHECK(!anom[0]);
    CHECK(Has("SH4Refined\\preview\\", NULL) == 0); P(p, "SH4Refined\\preview"); CHECK(OwnIsDir(p));
    OwnPreviewFile(q, sizeof q, "SH4Refined_preview_stock.dds"); CHECK(Same(q, "SH4Refined\\data\\preview\\SH4Refined_preview_stock.dds"));  // v3.76 L1: the new place
    OwnMutedPath(q, sizeof q); CHECK(Same(q, "SH4Refined\\data\\SH4Refined.muted"));  // v3.76 L1: written at the new place (data\ made)
    OwnMutedReadPath(q, sizeof q); CHECK(Same(q, "SH4Refined\\data\\SH4Refined.muted")); OwnMutedPath(q, sizeof q); P(p, "SH4Refined\\data"); CHECK(OwnIsDir(p));  // (the write place makes data\ when it is used)

    printf("2. an update from the v3.65 root layout (12 archives > Keep 8, a foreign file, a look-alike)\n");
    Fresh();
    Put("SH4Refined.ini", kIni); Put("SH4Refined.log", kOwnLog); Put("SH4Refined.prev.log", kOwnLog);
    Put("SH4Refined.muted", "# marker\r\n"); Put("SH4Refined_preview_mine.dds", "mine"); Put("SH4Refined_preview_mine.heat", "h");
    Put("SH4Refined_preview_mine.spirit", "s"); Put("preview.dds", "pic"); Put("SH4Refined_preview_stock.dds", "oldstock");
    Dir("logs");
    for (i = 1; i <= 12; ++i) { sprintf_s(nm, sizeof nm, "logs\\SH4Refined 2026-11-%02d 0800 v3.64.0.log", i); Put(nm, kOwnLog); }
    Put("logs\\notes.txt", "mine"); Put("logs\\SH4Refined 2026-11-13 0800 v3.64.0.log", "not a log");
    CHECK(Start(ini) == 1);
    CHECK(Same(ini, "SH4Refined\\SH4Refined.ini")); CHECK(Has("SH4Refined\\SH4Refined.ini", kIni)); CHECK(Has("SH4Refined.ini", kIni));
    CHECK(Count("SH4Refined\\SH4Refined.ini.mig*") == 0); CHECK(Count("SH4Refined\\SH4Refined.ini.sh4r-copy-*") == 0);
    CHECK(Count("SH4Refined\\logs\\moved-from-root\\SH4Refined *.log") == 12);
    CHECK(Has("logs\\notes.txt", "mine")); CHECK(Has("logs\\SH4Refined 2026-11-13 0800 v3.64.0.log", "not a log"));
    CHECK(Count("logs\\SH4Refined 2026-11-0*") == 0);
    CHECK(Has("SH4Refined\\logs\\SH4Refined.log", kOwnLog)); CHECK(Has("SH4Refined\\logs\\SH4Refined.prev.log", kOwnLog));  // v3.76 L3: moved from SH4Refined\ into logs\ (the folder)
    CHECK(!Has("SH4Refined\\SH4Refined.log", NULL)); CHECK(!Has("SH4Refined.log", NULL)); CHECK(Has("SH4Refined\\SH4Refined.muted", "# marker\r\n")); CHECK(!Has("SH4Refined.muted", NULL));
    CHECK(Has("SH4Refined\\custom\\preview\\SH4Refined_preview_mine.dds", "mine")); CHECK(Has("SH4Refined\\custom\\preview\\SH4Refined_preview_mine.heat", "h"));
    CHECK(Has("SH4Refined\\custom\\preview\\SH4Refined_preview_mine.spirit", "s")); CHECK(!Has("SH4Refined_preview_mine.dds", NULL));
    CHECK(Has("SH4Refined\\custom\\preview\\preview.dds", "pic"));
    CHECK(Has("SH4Refined_preview_stock.dds", "oldstock"));  // the shipped one is the installer's: not moved
    OwnPreviewFile(q, sizeof q, "SH4Refined_preview_stock.dds"); CHECK(Same(q, "SH4Refined_preview_stock.dds"));  // read where it is
    OwnPreviewFile(q, sizeof q, "SH4Refined_preview_mine.dds"); CHECK(Same(q, "SH4Refined\\custom\\preview\\SH4Refined_preview_mine.dds"));
    OwnMutedReadPath(q, sizeof q); CHECK(Same(q, "SH4Refined\\SH4Refined.muted"));  // v3.76 L1: read where it is (the old place)
    // + LogRotate on SH4Refined\ (Keep 8) with 10 own archives there: those are pruned, the 12 moved ones never
    Dir("SH4Refined\\logs");
    for (i = 1; i <= 10; ++i) { sprintf_s(nm, sizeof nm, "SH4Refined\\logs\\SH4Refined 2026-10-%02d 0800 v3.65.0.log", i); Put(nm, kOwnLog); }
    LogRotate(g_own, 8, rot, sizeof rot, ra, sizeof ra);
    printf("    rotate: %s / %s\n", rot, ra);
    CHECK(Count("SH4Refined\\logs\\moved-from-root\\SH4Refined *.log") == 12);
    CHECK(Count("SH4Refined\\logs\\SH4Refined *.log") == 8);
    RenameOldFiles(g_own, note, sizeof note);  // the shift of the OLD place: nothing there any more (v3.76 L3 moved them into logs\)
    CHECK(!Has("SH4Refined\\SH4Refined.prev.log", NULL)); CHECK(!Has("SH4Refined\\SH4Refined.log", NULL));

    printf("3. the next start: nothing moves, nothing changes\n");
    Put("SH4Refined.ini", "; edited by v3.65 after the copy\r\n[Window]\r\n");  // the root copy is not read any more
    CHECK(Start(ini) == 1); CHECK(g_ownMoved == 0); CHECK(!anom[0]);
    CHECK(Same(ini, "SH4Refined\\SH4Refined.ini")); CHECK(Has("SH4Refined\\SH4Refined.ini", kIni));
    CHECK(Count("SH4Refined\\logs\\moved-from-root\\SH4Refined *.log") == 12);

    printf("4. clashes (v3.65 ran again after an update)\n");
    Put("SH4Refined.log", kOwnLog); Put("SH4Refined\\SH4Refined.log", kOwnLog);
    Put("SH4Refined_preview_mine.dds", "rootmine");  // SH4Refined\preview\ has its own set: left
    CHECK(Start(ini) == 1);
    CHECK(Has("SH4Refined\\logs\\moved-from-root\\SH4Refined.log", kOwnLog)); CHECK(!Has("SH4Refined.log", NULL));
    // v3.76 L3: the root set moves to SH4Refined\preview\ (no set there now), then is refused on to custom\preview\ (it has its own set): stays there, whole
    CHECK(Has("SH4Refined\\preview\\SH4Refined_preview_mine.dds", "rootmine")); CHECK(Has("SH4Refined\\custom\\preview\\SH4Refined_preview_mine.dds", "mine"));
    CHECK(strstr(note, "left in SH4Refined\\preview\\ (custom\\preview\\ has") != NULL);
    OwnPreviewFile(q, sizeof q, "SH4Refined_preview_mine.dds"); CHECK(Same(q, "SH4Refined\\custom\\preview\\SH4Refined_preview_mine.dds"));

    printf("5. a picture set that cannot move: put back, read from the game folder (R2C-PKG-001)\n");
    Fresh();
    Put("SH4Refined_preview_mine.dds", "mine"); Put("SH4Refined_preview_mine.heat", "h"); Put("SH4Refined_preview_mine.spirit", "s");
    {
        HANDLE h;
        P(p, "SH4Refined_preview_mine.spirit");
        h = CreateFileA(p, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);  // no FILE_SHARE_DELETE: no move
        CHECK(Start(ini) == 1);
        CloseHandle(h);
    }
    CHECK(Has("SH4Refined_preview_mine.dds", "mine")); CHECK(Has("SH4Refined_preview_mine.heat", "h")); CHECK(Has("SH4Refined_preview_mine.spirit", "s"));
    CHECK(Count("SH4Refined\\preview\\SH4Refined_preview_mine.*") == 0);
    OwnPreviewFile(q, sizeof q, "SH4Refined_preview_mine.dds"); CHECK(Same(q, "SH4Refined_preview_mine.dds"));
    OwnPreviewFile(q, sizeof q, "preview.dds"); CHECK(Same(q, "SH4Refined\\custom\\preview\\preview.dds"));  // (neither: the new place, v3.76 L1)
    CHECK(Start(ini) == 1);  // unlocked: it moves at the next start
    CHECK(Has("SH4Refined\\custom\\preview\\SH4Refined_preview_mine.spirit", "s")); CHECK(!Has("SH4Refined_preview_mine.dds", NULL));

    printf("6. an invalid SH4Refined\\SH4Refined.ini + a valid root ini (R2C-002)\n");
    Fresh();
    Put("SH4Refined.ini", kIni); Dir("SH4Refined"); Put("SH4Refined\\SH4Refined.ini", "");
    CHECK(Start(ini) == 1); CHECK(!g_ownIniCompat);
    CHECK(Count("SH4Refined\\logs\\retired\\SH4Refined.ini.invalid-*") == 1); CHECK(Has("SH4Refined\\SH4Refined.ini", kIni));
    CHECK(Same(ini, "SH4Refined\\SH4Refined.ini")); CHECK(strstr(note, "quarantined") != NULL);

    printf("7. an invalid SH4Refined\\SH4Refined.ini (no [Window]), no root ini\n");
    Fresh();
    Dir("SH4Refined"); Put("SH4Refined\\SH4Refined.ini", "[Input]\r\nOmniMove=On\r\n");
    CHECK(Start(ini) == 1);
    CHECK(Count("SH4Refined\\logs\\retired\\SH4Refined.ini.invalid-*") == 1); CHECK(!Has("SH4Refined\\SH4Refined.ini", NULL));
    CHECK(Same(ini, "SH4Refined\\SH4Refined.ini"));  // CreateIni writes a fresh one there

    printf("8. both valid: SH4Refined\\'s is read, nothing touched\n");
    Fresh();
    Put("SH4Refined.ini", "[Window]\r\nWidth=1\r\n"); Dir("SH4Refined"); Put("SH4Refined\\SH4Refined.ini", kIni);
    CHECK(Start(ini) == 1); CHECK(Same(ini, "SH4Refined\\SH4Refined.ini"));
    CHECK(Has("SH4Refined.ini", "[Window]\r\nWidth=1\r\n")); CHECK(Has("SH4Refined\\SH4Refined.ini", kIni));
    CHECK(Count("SH4Refined\\SH4Refined.ini.invalid-*") == 0);

    printf("9. a file named SH4Refined: the root layout (R2C-001)\n");
    Fresh();
    Put("SH4Refined", "a file"); Put("SH4Refined.ini", kIni); Put("SH4Refined.log", kOwnLog);
    CHECK(Start(ini) == 0); CHECK(!strcmp(g_own, g_dir)); CHECK(strstr(anom, "root layout") != NULL);
    CHECK(Same(ini, "SH4Refined.ini")); CHECK(Has("SH4Refined.log", kOwnLog)); CHECK(Has("SH4Refined", "a file"));
    OwnPreviewFile(q, sizeof q, "SH4Refined_preview_mine.dds"); CHECK(Same(q, "SH4Refined_preview_mine.dds"));
    OwnMutedPath(q, sizeof q); CHECK(Same(q, "SH4Refined.muted"));

    printf("10. SH4Refined\\ not writable (deny ACL): the root layout; an invalid ini there = the compatibility failure (R2C-PKG-003)\n");
    Fresh();
    Put("SH4Refined.ini", kIni); Put("SH4Refined.log", kOwnLog); Dir("SH4Refined"); Put("SH4Refined\\SH4Refined.ini", "");
    Deny("SH4Refined", 1);
    CHECK(Start(ini) == 0); CHECK(strstr(anom, "root layout") != NULL);
    CHECK(g_ownIniCompat == 1); CHECK(strstr(anom, "compatibility") != NULL);
    CHECK(Same(ini, "SH4Refined.ini")); CHECK(Has("SH4Refined.log", kOwnLog)); CHECK(Has("SH4Refined\\SH4Refined.ini", ""));
    CHECK(Count("SH4Refined\\.write_probe*") == 0);
    Deny("SH4Refined", 0);
    P(p, "SH4Refined\\SH4Refined.ini"); DeleteFileA(p); Put("SH4Refined\\SH4Refined.ini", kIni);
    Deny("SH4Refined", 1);
    CHECK(Start(ini) == 0); CHECK(!g_ownIniCompat);
    CHECK(Same(ini, "SH4Refined\\SH4Refined.ini"));  // a valid one is read (Playable Eileen reads it too)
    Deny("SH4Refined", 0);
    CHECK(Start(ini) == 1);  // writable again: used, the logs move
    CHECK(Has("SH4Refined\\logs\\SH4Refined.log", kOwnLog));  // (v3.76 L3: the root log moved to S\, on into logs\)

    printf("10b. the root layout still reads the SHIPPED folders under SH4Refined\\ (v3.76 review: as v3.66 .. v3.75 did)\n");
    Fresh();
    Put("SH4Refined.ini", kIni); Dir("SH4Refined"); Dir("SH4Refined\\data"); Dir("SH4Refined\\data\\widescreen"); Dir("SH4Refined\\Texture Studio");
    Dir("SH4Refined\\fonts"); Dir("SH4Refined\\data\\preview"); Put("SH4Refined\\data\\preview\\SH4Refined_preview_stock.dds", "s");
    Deny("SH4Refined", 1);
    CHECK(Start(ini) == 0); CHECK(!strcmp(g_own, g_dir));
    CHECK(OwnFindShipDir(OWNP_WIDE, NULL, q, sizeof q) == 0); CHECK(Same(q, "SH4Refined\\data\\widescreen"));
    CHECK(OwnFindShipDir(OWNP_TS, NULL, q, sizeof q) == 1); CHECK(Same(q, "SH4Refined\\Texture Studio"));
    CHECK(OwnFindShipDir(OWNP_FONTS, NULL, q, sizeof q) == 1); CHECK(Same(q, "SH4Refined\\fonts"));
    CHECK(OwnFindShipFile(OWNP_PREVIEW_STOCK, "SH4Refined_preview_stock.dds", q, sizeof q) == 0);
    CHECK(Same(q, "SH4Refined\\data\\preview\\SH4Refined_preview_stock.dds"));
    CHECK(OwnFindDir(OWNP_WIDE, NULL, q, sizeof q) < 0);  // (the dll's own-folder reader looks under the game folder here: the reason for the Ship readers)
    Deny("SH4Refined", 0);

    printf("11. an unfinished copy left over (our own exact temp name only is removed; PK366-001)\n");
    Fresh();
    Put("SH4Refined.ini", kIni); Dir("SH4Refined"); Put("SH4Refined\\SH4Refined.ini.sh4r-copy-999.tmp", kHalf);  // (REV366-001: a copy's first bytes)
    Put("SH4Refined\\SH4Refined.ini.sh4r-copy-998.tmp", "the user's");  // (REV366-001: the exact name, other bytes: kept)
    Put("SH4Refined\\SH4Refined.ini.mig.txt", "the user's"); Put("SH4Refined\\SH4Refined.ini.mig999.tmp", "the user's");
    CHECK(Start(ini) == 1);
    CHECK(!Has("SH4Refined\\SH4Refined.ini.sh4r-copy-999.tmp", NULL)); CHECK(Has("SH4Refined\\SH4Refined.ini.mig.txt", "the user's"));
    CHECK(Has("SH4Refined\\SH4Refined.ini.mig999.tmp", "the user's"));  // (the pre-fix pattern: not ours any more, kept)
    CHECK(strstr(note, "unfinished copy SH4Refined.ini.sh4r-copy-999.tmp removed") != NULL);
    CHECK(Has("SH4Refined\\SH4Refined.ini.sh4r-copy-998.tmp", "the user's")); CHECK(strstr(note, "sh4r-copy-998.tmp kept") != NULL);
    CHECK(Has("SH4Refined\\SH4Refined.ini", kIni));

    printf("12. an empty root ini: left alone, a new one in SH4Refined\\\n");
    Fresh();
    Put("SH4Refined.ini", "");
    CHECK(Start(ini) == 1); CHECK(Same(ini, "SH4Refined\\SH4Refined.ini")); CHECK(Has("SH4Refined.ini", ""));
    CHECK(!Has("SH4Refined\\SH4Refined.ini", NULL));

    printf("13. v2.1's SH4WindowMod.* names: the ini renamed, the logs moved (never deleted)\n");
    Fresh();
    Put("SH4WindowMod.ini", kIni); Put("SH4WindowMod.log", "oldlog"); Put("SH4WindowMod.prev.log", "oldprev");
    CHECK(Start(ini) == 1);
    CHECK(Has("SH4Refined\\logs\\legacy\\SH4WindowMod.log", "oldlog")); CHECK(Has("SH4Refined\\logs\\legacy\\SH4WindowMod.prev.log", "oldprev"));
    CHECK(Has("SH4Refined.ini", kIni)); CHECK(Has("SH4Refined\\SH4Refined.ini", kIni)); CHECK(Same(ini, "SH4Refined\\SH4Refined.ini"));
    Put("SH4WindowMod.log", "again");  // a clash: .legacy
    CHECK(Start(ini) == 1); CHECK(Has("SH4Refined\\logs\\legacy\\SH4WindowMod.log.legacy", "again"));

    printf("14. a locked root ini (never replaced by a fresh one) and a locked mute marker (read where it is)\n");
    Fresh();
    Put("SH4Refined.ini", kIni); Put("SH4Refined.muted", "m");
    {
        HANDLE h, hm;
        P(p, "SH4Refined.ini");
        h = CreateFileA(p, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
        P(q, "SH4Refined.muted");
        hm = CreateFileA(q, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
        CHECK(Start(ini) == 1); CHECK(Same(ini, "SH4Refined.ini")); CHECK(g_ownIniFromRoot == 1);
        CHECK(!Has("SH4Refined\\SH4Refined.ini", NULL));
        OwnMutedReadPath(q, sizeof q); CHECK(Same(q, "SH4Refined.muted"));  // v3.76 L1: read from the game folder (only it has one)
        CloseHandle(h); CloseHandle(hm);
    }
    CHECK(Start(ini) == 1); CHECK(Same(ini, "SH4Refined\\SH4Refined.ini")); CHECK(Has("SH4Refined\\SH4Refined.ini", kIni));
    OwnMutedReadPath(q, sizeof q); CHECK(Same(q, "SH4Refined\\SH4Refined.muted"));  // v3.76 L1: read where it is (the old place)

    printf("15. PK366-001: only an exact SH4Refined.ini.sh4r-copy-<pid>.tmp is an unfinished copy\n");
    CHECK(OwnIniTmpName("SH4Refined.ini.sh4r-copy-999.tmp")); CHECK(OwnIniTmpName("SH4REFINED.INI.SH4R-COPY-4294967295.TMP"));
    CHECK(OwnIniTmpName("SH4Refined.ini.sh4r-copy-1.tmp"));
    CHECK(!OwnIniTmpName("SH4Refined.ini.sh4r-copy-.tmp")); CHECK(!OwnIniTmpName("SH4Refined.ini.sh4r-copy-0999.tmp"));
    CHECK(!OwnIniTmpName("SH4Refined.ini.sh4r-copy-0.tmp")); CHECK(!OwnIniTmpName("SH4Refined.ini.sh4r-copy-4294967296.tmp"));
    CHECK(!OwnIniTmpName("SH4Refined.ini.sh4r-copy-12345678901.tmp")); CHECK(!OwnIniTmpName("SH4Refined.ini.sh4r-copy-12x.tmp"));
    CHECK(!OwnIniTmpName("SH4Refined.ini.sh4r-copy-notes.tmp")); CHECK(!OwnIniTmpName("SH4Refined.ini.sh4r-copy-12.tmp.tmp"));
    CHECK(!OwnIniTmpName("SH4Refined.ini.sh4r-copy-12.tmpx")); CHECK(!OwnIniTmpName("SH4Refined.ini.migration-notes.tmp"));
    CHECK(!OwnIniTmpName("SH4Refined.ini.mig999.tmp")); CHECK(!OwnIniTmpName("x SH4Refined.ini.sh4r-copy-12.tmp"));
    CHECK(!OwnIniTmpName("")); CHECK(!OwnIniTmpName(NULL));
    Fresh();
    Put("SH4Refined.ini", kIni); Dir("SH4Refined");
    Put("SH4Refined\\SH4Refined.ini.migration-notes.tmp", "u1");    // Codex's example: kept
    Put("SH4Refined\\SH4Refined.ini.sh4r-copy-notes.tmp", "u2");    // the new prefix, not a process id: kept
    Put("SH4Refined\\SH4Refined.ini.sh4r-copy-0999.tmp", "u3");     // a leading 0: kept
    Put("SH4Refined\\SH4Refined.ini.sh4r-copy-4294967296.tmp", "u4");  // above 2^32 - 1: kept
    Put("SH4Refined\\SH4Refined.ini.sh4r-copy-12x.tmp", "u5");      // kept
    Dir("SH4Refined\\SH4Refined.ini.sh4r-copy-77.tmp");              // a folder of the exact name: kept
    Put("SH4Refined\\SH4REFINED.INI.SH4R-COPY-4294967295.TMP", kHalf);  // exact (any case), a copy: an unfinished copy, removed
    Put("SH4Refined\\SH4Refined.ini.sh4r-copy-8.tmp", kIni);
    CHECK(Start(ini) == 1);
    CHECK(Has("SH4Refined\\SH4Refined.ini.migration-notes.tmp", "u1")); CHECK(Has("SH4Refined\\SH4Refined.ini.sh4r-copy-notes.tmp", "u2"));
    CHECK(Has("SH4Refined\\SH4Refined.ini.sh4r-copy-0999.tmp", "u3")); CHECK(Has("SH4Refined\\SH4Refined.ini.sh4r-copy-4294967296.tmp", "u4"));
    CHECK(Has("SH4Refined\\SH4Refined.ini.sh4r-copy-12x.tmp", "u5"));
    P(p, "SH4Refined\\SH4Refined.ini.sh4r-copy-77.tmp"); CHECK(OwnIsDir(p));
    CHECK(!Has("SH4Refined\\SH4Refined.ini.sh4r-copy-4294967295.tmp", NULL)); CHECK(!Has("SH4Refined\\SH4Refined.ini.sh4r-copy-8.tmp", NULL));
    CHECK(Has("SH4Refined\\SH4Refined.ini", kIni)); CHECK(Same(ini, "SH4Refined\\SH4Refined.ini"));
    sprintf_s(nm, sizeof nm, "SH4Refined\\SH4Refined.ini.sh4r-copy-%lu.tmp", GetCurrentProcessId());
    CHECK(!Has(nm, NULL));  // this start's own temp: renamed into place, none left
    CHECK(Start(ini) == 1);  // again: the kept ones stay
    CHECK(Has("SH4Refined\\SH4Refined.ini.migration-notes.tmp", "u1")); CHECK(Has("SH4Refined\\SH4Refined.ini.sh4r-copy-0999.tmp", "u3"));

    printf("16. PK366-002: the write probe never truncates or deletes a file it did not make\n");
    Fresh();
    Dir("SH4Refined");
    sprintf_s(nm, sizeof nm, "SH4Refined\\.write_probe%lu.tmp", GetCurrentProcessId());
    Put(nm, "the user's probe-named file");
    CHECK(Start(ini) == 1); CHECK(!anom[0]);  // the next name was used
    CHECK(Has(nm, "the user's probe-named file")); CHECK(Count("SH4Refined\\.write_probe*") == 1);
    for (i = 2; i <= OWN_PROBE_TRIES; ++i) {  // every probe name taken: the root layout, each file kept
        sprintf_s(nm, sizeof nm, "SH4Refined\\.write_probe%lu-%d.tmp", GetCurrentProcessId(), i);
        Put(nm, "taken");
    }
    CHECK(Start(ini) == 0); CHECK(strstr(anom, "every probe name is taken") != NULL); CHECK(!strcmp(g_own, g_dir));
    CHECK(Count("SH4Refined\\.write_probe*") == OWN_PROBE_TRIES);
    sprintf_s(nm, sizeof nm, "SH4Refined\\.write_probe%lu.tmp", GetCurrentProcessId());
    CHECK(Has(nm, "the user's probe-named file"));
    sprintf_s(nm, sizeof nm, "SH4Refined\\.write_probe%lu-%d.tmp", GetCurrentProcessId(), OWN_PROBE_TRIES);
    CHECK(Has(nm, "taken"));
    P(p, nm); DeleteFileA(p);  // one name free again: the own layout, the others kept
    CHECK(Start(ini) == 1); CHECK(Count("SH4Refined\\.write_probe*") == OWN_PROBE_TRIES - 1);

    printf("17. PK366-003: a mute marker an earlier start left in SH4Refined\\, SH4Refined\\ not writable now\n");
    {
        static const char kMark[] = "# marker\r\n1700000000\tmuted\t{0.0.0.00000000}.{x}|game\r\n";
        static const char kMark2[] = "# marker\r\n1700000500\tmuted\t{0.0.0.00000000}.{yy}|game\r\n";  // (another size: a
        // delete and re-make within the same clock tick can keep both times, file tunnelling keeps the creation time)
        // a. the folder takes no new file, but its marker can move out: moved to the game folder (no record)
        Fresh();
        Dir("SH4Refined"); Put("SH4Refined\\SH4Refined.muted", kMark);
        Deny("SH4Refined", 1);
        CHECK(Start(ini) == 0);
        CHECK(Has("SH4Refined.muted", kMark)); CHECK(!Has("SH4Refined\\SH4Refined.muted", NULL)); CHECK(!Has("SH4Refined.muted.adopted", NULL));
        CHECK(strstr(note, "moved to the game folder") != NULL);
        OwnMutedPath(q, sizeof q); CHECK(Same(q, "SH4Refined.muted"));  // the sound code reads (and unmutes) it there (root layout: the game folder)
        Deny("SH4Refined", 0);
        // b. read-only for real (no move, no delete): copied once, a record names it
        Fresh();
        Dir("SH4Refined"); Put("SH4Refined\\SH4Refined.muted", kMark);
        DenyRo("SH4Refined", "SH4Refined\\SH4Refined.muted", 1);
        CHECK(Start(ini) == 0);
        CHECK(Has("SH4Refined.muted", kMark)); CHECK(Has("SH4Refined\\SH4Refined.muted", kMark));
        CHECK(Has("SH4Refined.muted.adopted", NULL)); CHECK(strstr(note, "copied to the game folder") != NULL); CHECK(!strstr(anom, "Volume Mixer"));
        OwnMutedPath(q, sizeof q); CHECK(Same(q, "SH4Refined.muted"));
        P(p, "SH4Refined.muted"); DeleteFileA(p);  // the sound code unmuted the sessions and removed its marker (nothing named)
        CHECK(Start(ini) == 0);  // the next start: the same marker is not copied again (no loop, no re-read)
        CHECK(!Has("SH4Refined.muted", NULL)); CHECK(Has("SH4Refined\\SH4Refined.muted", kMark));
        CHECK(strstr(note, "not read again") != NULL);
        CHECK(Start(ini) == 0); CHECK(!Has("SH4Refined.muted", NULL));  // and the one after
        Put("SH4Refined.muted", "root");  // a root-layout session's own marker (an abnormal exit): read first, both untouched
        CHECK(Start(ini) == 0); CHECK(Has("SH4Refined.muted", "root")); CHECK(Has("SH4Refined\\SH4Refined.muted", kMark));
        CHECK(strstr(note, "waits") != NULL);
        // c. a newer marker in SH4Refined\ (another v3.66 session wrote it while the folder was writable): handed over again
        P(p, "SH4Refined.muted"); DeleteFileA(p);
        DenyRo("SH4Refined", "SH4Refined\\SH4Refined.muted", 0);
        P(p, "SH4Refined\\SH4Refined.muted"); DeleteFileA(p); Put("SH4Refined\\SH4Refined.muted", kMark2);
        DenyRo("SH4Refined", "SH4Refined\\SH4Refined.muted", 1);
        CHECK(Start(ini) == 0); CHECK(Has("SH4Refined.muted", kMark2)); CHECK(strstr(note, "copied to the game folder") != NULL);
        P(p, "SH4Refined.muted"); DeleteFileA(p);
        CHECK(Start(ini) == 0); CHECK(!Has("SH4Refined.muted", NULL));  // (the record names the newer one now)
        // d. writable again with a root-layout marker in the game folder: the handed-over one is removed with its record, and
        //    the game folder's moves in (it is not hidden by the old one)
        Put("SH4Refined.muted", "root");
        DenyRo("SH4Refined", "SH4Refined\\SH4Refined.muted", 0);
        CHECK(Start(ini) == 1);
        CHECK(Has("SH4Refined\\SH4Refined.muted", "root")); CHECK(!Has("SH4Refined.muted", NULL)); CHECK(!Has("SH4Refined.muted.adopted", NULL));
        CHECK(strstr(note, "handed over to the game folder at an earlier start) removed") != NULL);
        OwnMutedReadPath(q, sizeof q); CHECK(Same(q, "SH4Refined\\SH4Refined.muted"));  // v3.76 L1: read where it is (the old place)
        // e. own layout, a record naming another marker: only the record is removed, the marker stays (read there)
        Put("SH4Refined.muted.adopted", "");  // (not ours: no signature) left as it is
        CHECK(Start(ini) == 1); CHECK(Has("SH4Refined.muted.adopted", "")); CHECK(Has("SH4Refined\\SH4Refined.muted", "root"));
        P(p, "SH4Refined.muted.adopted"); DeleteFileA(p);
        {
            OwnFileIdT other = { 0, 1, 2, 3, 4, 5 };
            P(p, "SH4Refined.muted.adopted"); CHECK(OwnAdoptWrite(p, 0, &other));
        }
        CHECK(Start(ini) == 1); CHECK(!Has("SH4Refined.muted.adopted", NULL)); CHECK(Has("SH4Refined\\SH4Refined.muted", "root"));
        // f. read-only, a file of the record's name that is not SH4 Refined's: the marker is still copied (unmuted this start),
        //    that file is left as it is, an ANOMALY says it may be copied again
        Fresh();
        Dir("SH4Refined"); Put("SH4Refined\\SH4Refined.muted", kMark); Put("SH4Refined.muted.adopted", "the user's");
        DenyRo("SH4Refined", "SH4Refined\\SH4Refined.muted", 1);
        CHECK(Start(ini) == 0);
        CHECK(Has("SH4Refined.muted", kMark)); CHECK(Has("SH4Refined.muted.adopted", "the user's"));
        CHECK(strstr(anom, "is another file (left as it is)") != NULL);
        DenyRo("SH4Refined", "SH4Refined\\SH4Refined.muted", 0);
        // g. the record's own round trip (what it reads back is what it wrote)
        {
            OwnFileIdT a = { 0x1, 0x2345, 0xABCDEF01, 0x23456789, 0xFFFFFFFF, 0, 1, 0xFEDCBA9876543210ull }, b;
            P(p, "SH4Refined.muted.adopted"); DeleteFileA(p);
            CHECK(OwnAdoptWrite(p, 0, &a)); CHECK(OwnAdoptRead(p, &b) == 1); CHECK(OwnSameId(&a, &b));
            CHECK(!OwnAdoptWrite(p, 0, &a));  // CREATE_NEW: never over a file there unless it is ours (ours = 1)
            CHECK(OwnAdoptWrite(p, 1, &a)); CHECK(OwnAdoptRead(p, &b) == 1); CHECK(OwnSameId(&a, &b));
            CHECK(b.hasDig == 1 && b.dig == 0xFEDCBA9876543210ull);
            DeleteFileA(p); CHECK(OwnAdoptRead(p, &b) == 0);
        }
    }

    printf("18. REV366-001: an exact temp name is removed only when its bytes are the game folder's ini's (first bytes)\n");
    {
        static const char kLonger[] = "; SH4 Refined\r\n[Window]\r\nEnable=1\r\n[Input]\r\nOmniMove=Off\r\nmore\r\n";  // kIni + more
        char badLast[sizeof kHalf];
        strcpy_s(badLast, sizeof badLast, kHalf); badLast[sizeof kHalf - 2] = 'X';  // a copy's length, its last byte another
        Fresh();
        Put("SH4Refined.ini", kIni); Dir("SH4Refined"); Put("SH4Refined\\SH4Refined.ini", kIni);  // (the copy done: only the scan)
        Put("SH4Refined\\SH4Refined.ini.sh4r-copy-101.tmp", kIni);          // a whole copy: removed
        Put("SH4Refined\\SH4Refined.ini.sh4r-copy-102.tmp", kHalf);         // a partial copy: removed
        Put("SH4Refined\\SH4Refined.ini.sh4r-copy-103.tmp", "my own notes about the ini\r\n");  // other bytes: kept
        Put("SH4Refined\\SH4Refined.ini.sh4r-copy-104.tmp", "");            // empty: no evidence, kept
        Put("SH4Refined\\SH4Refined.ini.sh4r-copy-105.tmp", kLonger);       // longer than the ini: kept
        Put("SH4Refined\\SH4Refined.ini.sh4r-copy-106.tmp", badLast);       // the copy's start but one byte differs: kept
        Put("SH4Refined\\SH4Refined.ini.sh4r-copy-107.tmp", kHalf);         // a copy, but opened by another program now: kept
        {
            HANDLE h;
            P(p, "SH4Refined\\SH4Refined.ini.sh4r-copy-107.tmp");
            h = CreateFileA(p, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);  // (no FILE_SHARE_DELETE)
            CHECK(h != INVALID_HANDLE_VALUE);
            CHECK(Start(ini) == 1);
            CloseHandle(h);
        }
        CHECK(!Has("SH4Refined\\SH4Refined.ini.sh4r-copy-101.tmp", NULL)); CHECK(!Has("SH4Refined\\SH4Refined.ini.sh4r-copy-102.tmp", NULL));
        CHECK(Has("SH4Refined\\SH4Refined.ini.sh4r-copy-103.tmp", "my own notes about the ini\r\n"));
        CHECK(Has("SH4Refined\\SH4Refined.ini.sh4r-copy-104.tmp", ""));
        CHECK(Has("SH4Refined\\SH4Refined.ini.sh4r-copy-105.tmp", kLonger));
        CHECK(Has("SH4Refined\\SH4Refined.ini.sh4r-copy-106.tmp", badLast)); CHECK(Has("SH4Refined\\SH4Refined.ini.sh4r-copy-107.tmp", kHalf));
        CHECK(strstr(note, "sh4r-copy-101.tmp removed") != NULL); CHECK(strstr(note, "sh4r-copy-102.tmp removed") != NULL);
        CHECK(strstr(note, "5 such file(s) kept in all") != NULL); CHECK(Has("SH4Refined.ini", kIni)); CHECK(Has("SH4Refined\\SH4Refined.ini", kIni));
        CHECK(Start(ini) == 1);  // the next start: the copy no longer opened elsewhere is removed, the others stay
        CHECK(!Has("SH4Refined\\SH4Refined.ini.sh4r-copy-107.tmp", NULL)); CHECK(Count("SH4Refined\\SH4Refined.ini.sh4r-copy-*") == 4);
        // the game folder's ini edited since (or gone): a leftover is no longer provably a copy of it: kept
        Put("SH4Refined\\SH4Refined.ini.sh4r-copy-108.tmp", kHalf);
        Put("SH4Refined.ini", "; edited later\r\n[Window]\r\n");
        CHECK(Start(ini) == 1); CHECK(Has("SH4Refined\\SH4Refined.ini.sh4r-copy-108.tmp", kHalf));
        P(p, "SH4Refined.ini"); DeleteFileA(p);
        CHECK(Start(ini) == 1); CHECK(Has("SH4Refined\\SH4Refined.ini.sh4r-copy-108.tmp", kHalf));
        // the rule itself: no source file = kept; a source it is the start of = removed
        {
            DWORD e;
            P(p, "SH4Refined\\SH4Refined.ini.sh4r-copy-108.tmp"); P(q, "no such.ini");
            CHECK(OwnIniTmpDrop(p, q, &e) == 0); CHECK(Has("SH4Refined\\SH4Refined.ini.sh4r-copy-108.tmp", kHalf));
            Put("other.ini", kIni); P(q, "other.ini");
            CHECK(OwnIniTmpDrop(p, q, &e) == 1); CHECK(!Has("SH4Refined\\SH4Refined.ini.sh4r-copy-108.tmp", NULL));
            CHECK(Has("other.ini", kIni));
        }
    }

    printf("19. REV366-002: the adoption record names a marker by size, times AND a digest of its bytes\n");
    {
        static const char kM1[] = "# marker\r\n1700000000\tmuted\t{0.0.0.00000000}.{a}|game\r\n";
        static const char kM2[] = "# marker\r\n1700000000\tmuted\t{0.0.0.00000000}.{b}|game\r\n";  // same size, other bytes
        static const char kM3[] = "# marker\r\n1700000000\tmuted\t{0.0.0.00000000}.{c}|game\r\n";
        OwnFileIdT x, y, rid;
        char rec[MAX_PATH];
        Fresh();
        P(rec, "SH4Refined.muted.adopted");
        // a. the digest: equal bytes = equal digest; same size, other bytes = another
        Put("d1", kM1); Put("d2", kM1); Put("d3", kM2);
        P(p, "d1"); CHECK(OwnFileId(p, &x) == 1); P(p, "d2"); CHECK(OwnFileId(p, &y) == 1);
        CHECK(x.hasDig && y.hasDig && x.dig == y.dig);
        P(p, "d3"); CHECK(OwnFileId(p, &y) == 1); CHECK(y.hasDig && y.dig != x.dig && y.sizeLo == x.sizeLo);
        // b. read-only: kM1 handed over with a record (with a digest), not copied again while unchanged
        Dir("SH4Refined"); Put("SH4Refined\\SH4Refined.muted", kM1);
        DenyRo("SH4Refined", "SH4Refined\\SH4Refined.muted", 1);
        CHECK(Start(ini) == 0); CHECK(Has("SH4Refined.muted", kM1)); CHECK(strstr(note, "copied to the game folder") != NULL);
        CHECK(OwnAdoptRead(rec, &rid) == 1); CHECK(rid.hasDig == 1);
        P(p, "SH4Refined\\SH4Refined.muted"); CHECK(OwnFileId(p, &x) == 1); CHECK(OwnSameId(&x, &rid));
        P(p, "SH4Refined.muted"); DeleteFileA(p);
        CHECK(Start(ini) == 0); CHECK(!Has("SH4Refined.muted", NULL)); CHECK(strstr(note, "not read again") != NULL);
        // c. Codex's case: the same size and both times, other bytes: handed over again
        DenyRo("SH4Refined", "SH4Refined\\SH4Refined.muted", 0);
        CHECK(Rewrite("SH4Refined\\SH4Refined.muted", kM2));
        P(p, "SH4Refined\\SH4Refined.muted"); CHECK(OwnFileId(p, &y) == 1); CHECK(Has("SH4Refined\\SH4Refined.muted", kM2));
        CHECK(y.sizeHi == rid.sizeHi && y.sizeLo == rid.sizeLo && y.wHi == rid.wHi && y.wLo == rid.wLo && y.cHi == rid.cHi &&
              y.cLo == rid.cLo);  // (all the metadata the fix-2 record compared: equal)
        CHECK(!OwnSameId(&y, &rid));
        DenyRo("SH4Refined", "SH4Refined\\SH4Refined.muted", 1);
        CHECK(Start(ini) == 0); CHECK(Has("SH4Refined.muted", kM2)); CHECK(strstr(note, "copied to the game folder") != NULL);
        CHECK(OwnAdoptRead(rec, &rid) == 1); CHECK(OwnSameId(&y, &rid));  // the record names the new bytes now
        P(p, "SH4Refined.muted"); DeleteFileA(p);
        CHECK(Start(ini) == 0); CHECK(!Has("SH4Refined.muted", NULL)); CHECK(strstr(note, "not read again") != NULL);
        // d. a record without a digest (fix 2's format) names no marker: handed over again, the record rewritten with one
        DeleteFileA(rec);
        y.hasDig = 0, y.dig = 0; CHECK(OwnAdoptWrite(rec, 0, &y));
        CHECK(OwnAdoptRead(rec, &rid) == 1); CHECK(rid.hasDig == 0); CHECK(!OwnSameId(&rid, &rid));
        CHECK(Start(ini) == 0); CHECK(Has("SH4Refined.muted", kM2)); CHECK(strstr(note, "copied to the game folder") != NULL);
        CHECK(OwnAdoptRead(rec, &rid) == 1); CHECK(rid.hasDig == 1);
        P(p, "SH4Refined.muted"); DeleteFileA(p);
        // e. own layout, the record's size and times but other bytes: that marker is NOT removed (the record alone is)
        DenyRo("SH4Refined", "SH4Refined\\SH4Refined.muted", 0);
        CHECK(Rewrite("SH4Refined\\SH4Refined.muted", kM3));
        P(p, "SH4Refined\\SH4Refined.muted"); CHECK(OwnFileId(p, &y) == 1); CHECK(y.wLo == rid.wLo && y.cLo == rid.cLo);
        CHECK(Start(ini) == 1);
        CHECK(Has("SH4Refined\\SH4Refined.muted", kM3)); CHECK(!Has("SH4Refined.muted.adopted", NULL));
        CHECK(strstr(note, "earlier start) removed") == NULL);
        // f. own layout, the record's marker (all equal) but its bytes cannot be read now: both kept; next start: removed
        P(p, "SH4Refined\\SH4Refined.muted"); CHECK(OwnFileId(p, &x) == 1); CHECK(OwnAdoptWrite(rec, 0, &x));
        {
            HANDLE h = CreateFileA(p, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);  // (no sharing: not readable by another)
            CHECK(h != INVALID_HANDLE_VALUE);
            CHECK(Start(ini) == 1);
            CloseHandle(h);
        }
        CHECK(Has("SH4Refined\\SH4Refined.muted", kM3)); CHECK(Has("SH4Refined.muted.adopted", NULL));
        CHECK(strstr(note, "cannot be read now") != NULL);
        CHECK(Start(ini) == 1);
        CHECK(!Has("SH4Refined\\SH4Refined.muted", NULL)); CHECK(!Has("SH4Refined.muted.adopted", NULL));
        CHECK(strstr(note, "earlier start) removed") != NULL);
    }

    printf("20. v3.76 L1: the path table: the mute marker, the pictures, the retired folder\n");
    {
        char np[MAX_PATH], op[MAX_PATH];
        // a. own layout, the marker only at the OLD place (SH4Refined\): read there; the write goes to data\ and the old copy goes
        Fresh();
        Dir("SH4Refined"); Put("SH4Refined\\SH4Refined.muted", "old");
        CHECK(Start(ini) == 1); g_ownOldSeen = 0;
        OwnMutedReadPath(q, sizeof q); CHECK(Same(q, "SH4Refined\\SH4Refined.muted"));
        OwnMutedPath(q, sizeof q); CHECK(Same(q, "SH4Refined\\data\\SH4Refined.muted"));  // (the write place; data\ made)
        CHECK(g_ownOldSeen & (1u << OWNP_MUTED));
        P(np, "SH4Refined\\data\\SH4Refined.muted"); P(op, "SH4Refined\\SH4Refined.muted");
        CHECK(OwnWriteBytes(np, "new", 3, CREATE_ALWAYS));  // (what SdMarkerWriteNow does)
        OwnMutedOldDrop();
        CHECK(Has("SH4Refined\\data\\SH4Refined.muted", "new")); CHECK(!Has("SH4Refined\\SH4Refined.muted", NULL));
        OwnMutedReadPath(q, sizeof q); CHECK(Same(q, "SH4Refined\\data\\SH4Refined.muted"));
        // b. the game folder's marker that could not move (locked): still read there; data\ is where the next write goes
        Fresh();
        Put("SH4Refined.muted", "m");
        {
            HANDLE hm; P(q, "SH4Refined.muted");
            hm = CreateFileA(q, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
            CHECK(Start(ini) == 1);
            CloseHandle(hm);
        }
        OwnMutedReadPath(q, sizeof q); CHECK(Same(q, "SH4Refined.muted"));
        OwnMutedPath(q, sizeof q); CHECK(Same(q, "SH4Refined\\data\\SH4Refined.muted"));
        // c. the old-layout note: one line, names the items, once
        {
            unsigned seen = g_ownOldSeen;
            CHECK(seen & (1u << OWNP_MUTED));
        }
        // d. pictures: the stock one at the old place SH4Refined\preview\ is read there; a new F7 set goes to custom\preview
        Fresh();
        Dir("SH4Refined"); Dir("SH4Refined\\preview"); Put("SH4Refined\\preview\\SH4Refined_preview_stock.dds", "s");
        CHECK(Start(ini) == 1);
        OwnPreviewFile(q, sizeof q, "SH4Refined_preview_stock.dds"); CHECK(Same(q, "SH4Refined\\preview\\SH4Refined_preview_stock.dds"));
        OwnPreviewFile(q, sizeof q, "SH4Refined_preview_mine.dds"); CHECK(Same(q, "SH4Refined\\custom\\preview\\SH4Refined_preview_mine.dds"));
        CHECK(OwnPreviewDir()); P(p, "SH4Refined\\custom\\preview"); CHECK(OwnIsDir(p));
        Dir("SH4Refined\\data"); Dir("SH4Refined\\data\\preview"); Put("SH4Refined\\data\\preview\\SH4Refined_preview_stock.dds", "n");
        OwnPreviewFile(q, sizeof q, "SH4Refined_preview_stock.dds"); CHECK(Same(q, "SH4Refined\\data\\preview\\SH4Refined_preview_stock.dds"));  // (new first)
        Put("SH4Refined\\custom\\preview\\SH4Refined_preview_mine.dds", "m");
        OwnPreviewFile(q, sizeof q, "SH4Refined_preview_mine.dds"); CHECK(Same(q, "SH4Refined\\custom\\preview\\SH4Refined_preview_mine.dds"));
        // e. a bad ini is set aside into logs\retired\ (made); a FILE named retired in logs\ = it cannot be made: beside the ini, as before
        Fresh();
        Dir("SH4Refined"); Put("SH4Refined\\SH4Refined.ini", "");
        CHECK(Start(ini) == 1);
        CHECK(Count("SH4Refined\\logs\\retired\\SH4Refined.ini.invalid-*") == 1); CHECK(Count("SH4Refined\\SH4Refined.ini.invalid-*") == 0);
        Fresh();
        Dir("SH4Refined"); Dir("SH4Refined\\logs"); Put("SH4Refined\\logs\\retired", "a file"); Put("SH4Refined\\SH4Refined.ini", "");
        CHECK(Start(ini) == 1);
        CHECK(Count("SH4Refined\\SH4Refined.ini.invalid-*") == 1); CHECK(Has("SH4Refined\\logs\\retired", "a file"));
        CHECK(!g_ownIniCompat);
        // f. a UTF-16 ini: converted in place, its .bak copy goes to logs\retired\ (and beside the ini when that cannot be made)
        Fresh();
        Dir("SH4Refined");
        {
            static const unsigned char u16[] = { 0xFF, 0xFE, '[', 0, 'W', 0, 'i', 0, 'n', 0, 'd', 0, 'o', 0, 'w', 0, ']', 0, '\r', 0, '\n', 0 };
            FILE *f; P(p, "SH4Refined\\SH4Refined.ini");
            if (!fopen_s(&f, p, "wb") && f) { fwrite(u16, 1, sizeof u16, f); fclose(f); }
        }
        CHECK(Start(ini) == 1);
        CHECK(Count("SH4Refined\\logs\\retired\\SH4Refined.ini.utf16*.bak") == 1); CHECK(Count("SH4Refined\\SH4Refined.ini.utf16*.bak") == 0);
        CHECK(Has("SH4Refined\\SH4Refined.ini", "[Window]\r\n"));
    }

    printf("21. v3.76 L3: the dll's own moves into layout 2, in the starting states, each started TWICE\n");
    {
        static char t1[65536], t2[65536];
        FILETIME w1, w2;
        char b1[256], b2[256];
        const char *const kSetN[4] = { "SH4Refined_preview_mine", "SH4Refined_preview_mine_new", "SH4Refined_preview_mine_old", "preview" };
        int j;
        // a. fresh: nothing there, nothing moves, nothing is made but the own folder
        Fresh();
        CHECK(Start(ini) == 1); Tree(g_dir, "", t1, sizeof t1);
        CHECK(g_l3N == 0); CHECK(strstr(note, "layout 2") == NULL);
        CHECK(Start(ini) == 1); Tree(g_dir, "", t2, sizeof t2);
        CHECK(!strcmp(t1, t2)); CHECK(g_ownMoved == 0); CHECK(strstr(note, "layout 2") == NULL);
        // b. the v3.65 root layout: the root files go to SH4Refined\ (the existing steps) and on into layout 2 in the same start
        Fresh();
        Put("SH4Refined.ini", kIni); Put("SH4Refined.log", "c:root-log"); Put("SH4Refined.prev.log", "c:root-prev");
        Put("SH4Refined_preview_mine.dds", "c:root-mine"); Put("SH4Refined_preview_mine.heat", "c:root-heat"); Put("preview.dds", "c:root-pic");
        Tree(g_dir, "", t1, sizeof t1);
        CHECK(Start(ini) == 1);
        CHECK(Has("SH4Refined\\logs\\SH4Refined.log", "c:root-log")); CHECK(Has("SH4Refined\\logs\\SH4Refined.prev.log", "c:root-prev"));
        CHECK(Has("SH4Refined\\custom\\preview\\SH4Refined_preview_mine.dds", "c:root-mine")); CHECK(Has("SH4Refined\\custom\\preview\\SH4Refined_preview_mine.heat", "c:root-heat"));
        CHECK(Has("SH4Refined\\custom\\preview\\preview.dds", "c:root-pic")); CHECK(!Has("SH4Refined\\SH4Refined.log", NULL));
        CHECK(strstr(note, "layout 2: moved 4 item(s) into logs\\ / data\\ / custom\\preview\\ (logs, F7 pictures)") != NULL);
        Tree(g_dir, "", t2, sizeof t2); CHECK(!Lost(t1, t2));
        CHECK(Start(ini) == 1); Tree(g_dir, "", t1, sizeof t1); CHECK(!strcmp(t1, t2)); CHECK(g_ownMoved == 0); CHECK(strstr(note, "layout 2") == NULL);

        // c. the v3.75 player layout with every item of points 1 to 7; shipped folders, .cmbak and *.tmp stay
        Fresh();
        Dir("SH4Refined"); Dir("SH4Refined\\logs"); Dir("SH4Refined\\preview"); Dir("SH4Refined\\presets"); Dir("SH4Refined\\custom_dump");
        Dir("SH4Refined\\widescreen_dump"); Dir("SH4Refined\\diag"); Dir("SH4Refined\\fonts"); Dir("SH4Refined\\widescreen"); Dir("SH4Refined\\tools");
        Put("SH4Refined\\SH4Refined.ini", kIni); Put("SH4Refined\\SH4Refined.log", "c:log"); Put("SH4Refined\\SH4Refined.prev.log", "c:prev");
        Put("SH4Refined\\winmm_start.txt", "c:start-old"); Put("SH4Refined\\logs\\winmm_start.txt", "c:start-this-start");
        for (j = 0; j < 4; ++j) { sprintf_s(nm, sizeof nm, "SH4Refined\\preview\\%s.dds", kSetN[j]); Put(nm, nm); }
        Put("SH4Refined\\preview\\SH4Refined_preview_mine.heat", "c:heat"); Put("SH4Refined\\preview\\SH4Refined_preview_stock.dds", "c:stock");
        Put("SH4Refined\\presets\\a.ini", "c:preset"); Put("SH4Refined\\presets_undo.ini", "c:undo");
        Put("SH4Refined\\SH4Refined.ini.invalid-20260101-000000", "c:inv"); Put("SH4Refined\\SH4Refined.ini.utf16.bak", "c:u16");
        Put("SH4Refined\\SH4Refined.ini.utf8bom-2.bak", "c:u8"); Put("SH4Refined\\SH4Refined.ini.cmbak", "c:cm");
        Put("SH4Refined\\SH4Refined.ini.invalid-20260102-000000.tmp", "c:tmp"); Put("SH4Refined\\SH4Refined.ini.sh4r-copy-77.tmp", "c:tmp2");
        Put("SH4Refined\\custom_dump\\a.txt", "c:cd"); Put("SH4Refined\\widescreen_dump\\b.txt", "c:wd"); Put("SH4Refined\\diag\\c.txt", "c:dg");
        Put("SH4Refined\\fonts\\f.sh4font", "c:font"); Put("SH4Refined\\widescreen\\w.dds", "c:wide"); Put("SH4Refined\\tools\\preset_keys.txt", "c:keys");
        P(p, "SH4Refined\\SH4Refined.ini"); StampOf(p, &w1, b1, sizeof b1);
        Tree(g_dir, "", t1, sizeof t1);
        CHECK(Start(ini) == 1);
        CHECK(Has("SH4Refined\\logs\\SH4Refined.log", "c:log")); CHECK(Has("SH4Refined\\logs\\SH4Refined.prev.log", "c:prev"));
        CHECK(!Has("SH4Refined\\SH4Refined.log", NULL)); CHECK(!Has("SH4Refined\\SH4Refined.prev.log", NULL));
        CHECK(Has("SH4Refined\\logs\\retired\\winmm_start.txt", "c:start-old")); CHECK(!Has("SH4Refined\\winmm_start.txt", NULL));
        CHECK(Has("SH4Refined\\logs\\winmm_start.txt", "c:start-this-start"));
        for (j = 0; j < 4; ++j) {
            sprintf_s(nm, sizeof nm, "SH4Refined\\preview\\%s.dds", kSetN[j]); sprintf_s(q, sizeof q, "SH4Refined\\custom\\preview\\%s.dds", kSetN[j]);
            CHECK(Has(q, nm)); CHECK(!Has(nm, NULL));
        }
        CHECK(Has("SH4Refined\\custom\\preview\\SH4Refined_preview_mine.heat", "c:heat"));
        CHECK(Has("SH4Refined\\preview\\SH4Refined_preview_stock.dds", "c:stock"));  // the stock picture is the installer's
        CHECK(Has("SH4Refined\\logs\\retired\\presets\\a.ini", "c:preset")); P(p, "SH4Refined\\presets"); CHECK(!OwnIsDir(p));
        CHECK(Has("SH4Refined\\data\\presets_undo.ini", "c:undo")); CHECK(!Has("SH4Refined\\presets_undo.ini", NULL));
        CHECK(Has("SH4Refined\\logs\\retired\\SH4Refined.ini.invalid-20260101-000000", "c:inv")); CHECK(Has("SH4Refined\\logs\\retired\\SH4Refined.ini.utf16.bak", "c:u16"));
        CHECK(Has("SH4Refined\\logs\\retired\\SH4Refined.ini.utf8bom-2.bak", "c:u8"));
        CHECK(Has("SH4Refined\\SH4Refined.ini.cmbak", "c:cm")); CHECK(Has("SH4Refined\\SH4Refined.ini.invalid-20260102-000000.tmp", "c:tmp"));  // (not ours to move)
        CHECK(Has("SH4Refined\\SH4Refined.ini.sh4r-copy-77.tmp", "c:tmp2") || !Has("SH4Refined\\SH4Refined.ini.sh4r-copy-77.tmp", NULL));  // (the existing temp rule may drop it: not a copy of the root ini)
        CHECK(Has("SH4Refined\\logs\\custom_dump\\a.txt", "c:cd")); CHECK(Has("SH4Refined\\logs\\widescreen_dump\\b.txt", "c:wd")); CHECK(Has("SH4Refined\\logs\\diag\\c.txt", "c:dg"));
        P(p, "SH4Refined\\custom_dump"); CHECK(!OwnIsDir(p)); P(p, "SH4Refined\\diag"); CHECK(!OwnIsDir(p));
        CHECK(Has("SH4Refined\\fonts\\f.sh4font", "c:font")); CHECK(Has("SH4Refined\\widescreen\\w.dds", "c:wide")); CHECK(Has("SH4Refined\\tools\\preset_keys.txt", "c:keys"));
        CHECK(strstr(note, "layout 2: moved") != NULL);
        P(p, "SH4Refined\\SH4Refined.ini"); StampOf(p, &w2, b2, sizeof b2); CHECK(!memcmp(&w1, &w2, sizeof w1)); CHECK(!strcmp(b1, b2)); CHECK(Has("SH4Refined\\SH4Refined.ini", kIni));
        Tree(g_dir, "", t2, sizeof t2); CHECK(!Lost(t1, t2));
        CHECK(Start(ini) == 1); Tree(g_dir, "", t1, sizeof t1); CHECK(!strcmp(t1, t2)); CHECK(g_ownMoved == 0);
        CHECK(strstr(note, "layout 2") == NULL); CHECK(strstr(note, " -> ") == NULL);
        P(p, "SH4Refined\\SH4Refined.ini"); StampOf(p, &w2, b2, sizeof b2); CHECK(!memcmp(&w1, &w2, sizeof w1));
        // the probe in OwnOldNote: the shipped old folders are named, the moved items are not
        g_ownOldSeen = 0; OwnOldProbe();
        CHECK(g_ownOldSeen & (1u << OWNP_FONTS)); CHECK(g_ownOldSeen & (1u << OWNP_WIDE)); CHECK(g_ownOldSeen & (1u << OWNP_PREVIEW_STOCK));
        CHECK(!(g_ownOldSeen & (1u << OWNP_LOG))); CHECK(!(g_ownOldSeen & (1u << OWNP_CUSTOM_DUMP))); CHECK(!(g_ownOldSeen & (1u << OWNP_PRESETS_UNDO)));
        CHECK(!(g_ownOldSeen & (1u << OWNP_PREVIEW_MINE))); CHECK(!(g_ownOldSeen & (1u << OWNP_START)));
        g_ownOldSeen = 0;

        // v3.103.0 CH: the folder is in use again: with one of the player's own presets in it it stays, every start; without one it is the dead one
        for (j = 1; j <= 5; ++j) {
            Fresh(); Dir("SH4Refined"); Dir("SH4Refined\\presets"); Put("SH4Refined\\SH4Refined.ini", kIni);
            sprintf_s(nm, sizeof nm, "SH4Refined\\presets\\%s %d.ini", j & 1 ? "My Preset" : "my preset", j); Put(nm, "c:own"); Put("SH4Refined\\presets\\a.ini", "c:other");
            CHECK(Start(ini) == 1); CHECK(Has(nm, "c:own")); CHECK(Has("SH4Refined\\presets\\a.ini", "c:other")); CHECK(!Has("SH4Refined\\logs\\retired\\presets\\a.ini", NULL));
            CHECK(Start(ini) == 1); CHECK(Has(nm, "c:own"));
        }
        Fresh(); Dir("SH4Refined"); Dir("SH4Refined\\presets"); Put("SH4Refined\\SH4Refined.ini", kIni); Put("SH4Refined\\presets\\My Preset 6.ini", "c:old");
        CHECK(Start(ini) == 1); CHECK(Has("SH4Refined\\logs\\retired\\presets\\My Preset 6.ini", "c:old"));
        Fresh();
        // d. the same with every target already there: nothing replaced; the logs go to logs\retired\ with a free -<n>; all else stays
        Fresh();
        Dir("SH4Refined"); Dir("SH4Refined\\logs"); Dir("SH4Refined\\logs\\retired"); Dir("SH4Refined\\logs\\retired\\presets"); Dir("SH4Refined\\logs\\custom_dump");
        Dir("SH4Refined\\logs\\widescreen_dump"); Dir("SH4Refined\\logs\\diag"); Dir("SH4Refined\\preview"); Dir("SH4Refined\\custom"); Dir("SH4Refined\\custom\\preview");
        Dir("SH4Refined\\presets"); Dir("SH4Refined\\custom_dump"); Dir("SH4Refined\\widescreen_dump"); Dir("SH4Refined\\diag"); Dir("SH4Refined\\data");
        Put("SH4Refined\\SH4Refined.ini", kIni);
        Put("SH4Refined\\SH4Refined.log", "o:log"); Put("SH4Refined\\SH4Refined.prev.log", "o:prev"); Put("SH4Refined\\winmm_start.txt", "o:start");
        Put("SH4Refined\\logs\\SH4Refined.log", "n:log"); Put("SH4Refined\\logs\\SH4Refined.prev.log", "n:prev"); Put("SH4Refined\\logs\\winmm_start.txt", "n:start");
        Put("SH4Refined\\logs\\retired\\winmm_start.txt", "n:rstart"); Put("SH4Refined\\logs\\retired\\SH4Refined-1.log", "n:r1");
        Put("SH4Refined\\presets\\a.ini", "o:preset"); Put("SH4Refined\\logs\\retired\\presets\\a.ini", "n:preset");
        Put("SH4Refined\\presets_undo.ini", "o:undo"); Put("SH4Refined\\data\\presets_undo.ini", "n:undo");
        Put("SH4Refined\\SH4Refined.ini.invalid-1", "o:inv"); Put("SH4Refined\\logs\\retired\\SH4Refined.ini.invalid-1", "n:inv");
        Put("SH4Refined\\custom_dump\\a.txt", "o:cd"); Put("SH4Refined\\logs\\custom_dump\\a.txt", "n:cd");
        Put("SH4Refined\\widescreen_dump\\a.txt", "o:wd"); Put("SH4Refined\\diag\\a.txt", "o:dg");
        for (j = 0; j < 4; ++j) {
            sprintf_s(nm, sizeof nm, "SH4Refined\\preview\\%s.dds", kSetN[j]); Put(nm, nm);
            sprintf_s(nm, sizeof nm, "SH4Refined\\custom\\preview\\%s.dds", kSetN[j]); Put(nm, "n:pic");
        }
        Tree(g_dir, "", t1, sizeof t1);
        CHECK(Start(ini) == 1);
        CHECK(Has("SH4Refined\\logs\\SH4Refined.log", "n:log")); CHECK(Has("SH4Refined\\logs\\SH4Refined.prev.log", "n:prev"));
        CHECK(Has("SH4Refined\\logs\\retired\\SH4Refined-1.log", "n:r1")); CHECK(Has("SH4Refined\\logs\\retired\\SH4Refined-2.log", "o:log"));
        CHECK(Has("SH4Refined\\logs\\retired\\SH4Refined.prev-1.log", "o:prev")); CHECK(!Has("SH4Refined\\SH4Refined.log", NULL));
        CHECK(Has("SH4Refined\\winmm_start.txt", "o:start")); CHECK(Has("SH4Refined\\logs\\retired\\winmm_start.txt", "n:rstart"));
        CHECK(Has("SH4Refined\\presets\\a.ini", "o:preset")); CHECK(Has("SH4Refined\\logs\\retired\\presets\\a.ini", "n:preset"));
        CHECK(Has("SH4Refined\\presets_undo.ini", "o:undo")); CHECK(Has("SH4Refined\\data\\presets_undo.ini", "n:undo"));
        CHECK(Has("SH4Refined\\SH4Refined.ini.invalid-1", "o:inv")); CHECK(Has("SH4Refined\\logs\\retired\\SH4Refined.ini.invalid-1", "n:inv"));
        CHECK(Has("SH4Refined\\custom_dump\\a.txt", "o:cd")); CHECK(Has("SH4Refined\\logs\\custom_dump\\a.txt", "n:cd"));
        CHECK(Has("SH4Refined\\widescreen_dump\\a.txt", "o:wd")); CHECK(Has("SH4Refined\\diag\\a.txt", "o:dg"));
        for (j = 0; j < 4; ++j) {
            sprintf_s(nm, sizeof nm, "SH4Refined\\preview\\%s.dds", kSetN[j]); CHECK(Has(nm, nm));
            sprintf_s(nm, sizeof nm, "SH4Refined\\custom\\preview\\%s.dds", kSetN[j]); CHECK(Has(nm, "n:pic"));
        }
        CHECK(strstr(note, "exists (it stays where it is") != NULL);
        Tree(g_dir, "", t2, sizeof t2); CHECK(!Lost(t1, t2));
        CHECK(Start(ini) == 1); Tree(g_dir, "", t1, sizeof t1); CHECK(!strcmp(t1, t2)); CHECK(g_ownMoved == 0); CHECK(strstr(note, "layout 2: moved") == NULL);
        CHECK(Has("SH4Refined\\SH4Refined.ini", kIni));

        // e. half-moved: one picture of a set is at the target already: the set stays whole at the source; the other sets move
        Fresh();
        Dir("SH4Refined"); Dir("SH4Refined\\preview"); Dir("SH4Refined\\custom"); Dir("SH4Refined\\custom\\preview");
        Put("SH4Refined\\preview\\SH4Refined_preview_mine.dds", "s:dds"); Put("SH4Refined\\preview\\SH4Refined_preview_mine.heat", "s:heat");
        Put("SH4Refined\\preview\\SH4Refined_preview_mine.spirit", "s:spirit"); Put("SH4Refined\\custom\\preview\\SH4Refined_preview_mine.heat", "t:heat");
        Put("SH4Refined\\preview\\preview.dds", "s:pic");
        Tree(g_dir, "", t1, sizeof t1);
        CHECK(Start(ini) == 1);
        CHECK(Has("SH4Refined\\preview\\SH4Refined_preview_mine.dds", "s:dds")); CHECK(Has("SH4Refined\\preview\\SH4Refined_preview_mine.heat", "s:heat"));
        CHECK(Has("SH4Refined\\preview\\SH4Refined_preview_mine.spirit", "s:spirit")); CHECK(Has("SH4Refined\\custom\\preview\\SH4Refined_preview_mine.heat", "t:heat"));
        CHECK(!Has("SH4Refined\\custom\\preview\\SH4Refined_preview_mine.dds", NULL)); CHECK(!Has("SH4Refined\\custom\\preview\\SH4Refined_preview_mine.spirit", NULL));
        CHECK(Has("SH4Refined\\custom\\preview\\preview.dds", "s:pic"));
        Tree(g_dir, "", t2, sizeof t2); CHECK(!Lost(t1, t2));
        CHECK(Start(ini) == 1); Tree(g_dir, "", t1, sizeof t1); CHECK(!strcmp(t1, t2)); CHECK(g_ownMoved == 0);

        // f. logs\retired cannot be made (a FILE in its place): the sources that need it stay, the notes say so, the rest moves
        Fresh();
        Dir("SH4Refined"); Dir("SH4Refined\\logs"); Dir("SH4Refined\\presets"); Put("SH4Refined\\logs\\retired", "c:a file");
        Put("SH4Refined\\SH4Refined.ini", kIni); Put("SH4Refined\\SH4Refined.prev.log", "o:prev"); Put("SH4Refined\\logs\\SH4Refined.prev.log", "n:prev");
        Put("SH4Refined\\SH4Refined.log", "o:log"); Put("SH4Refined\\winmm_start.txt", "o:start"); Put("SH4Refined\\logs\\winmm_start.txt", "n:start");
        Put("SH4Refined\\presets\\a.ini", "o:preset"); Put("SH4Refined\\SH4Refined.ini.invalid-1", "o:inv"); Put("SH4Refined\\presets_undo.ini", "o:undo");
        Tree(g_dir, "", t1, sizeof t1);
        CHECK(Start(ini) == 1);
        CHECK(Has("SH4Refined\\logs\\retired", "c:a file")); CHECK(Has("SH4Refined\\SH4Refined.prev.log", "o:prev")); CHECK(Has("SH4Refined\\winmm_start.txt", "o:start"));
        CHECK(Has("SH4Refined\\presets\\a.ini", "o:preset")); CHECK(Has("SH4Refined\\SH4Refined.ini.invalid-1", "o:inv"));
        CHECK(Has("SH4Refined\\logs\\SH4Refined.log", "o:log")); CHECK(Has("SH4Refined\\data\\presets_undo.ini", "o:undo"));  // (these needed no retired folder)
        CHECK(strstr(note, "logs\\retired\\ could not be made") != NULL);
        CHECK(Has("SH4Refined\\SH4Refined.ini", kIni));
        Tree(g_dir, "", t2, sizeof t2); CHECK(!Lost(t1, t2));
        CHECK(Start(ini) == 1); Tree(g_dir, "", t1, sizeof t1); CHECK(!strcmp(t1, t2)); CHECK(g_ownMoved == 0);

        // g. a file, and a junction, in the way of logs\custom_dump / logs\widescreen_dump: the sources stay, the targets are untouched
        Fresh();
        Dir("SH4Refined"); Dir("SH4Refined\\logs"); Dir("SH4Refined\\custom_dump"); Dir("SH4Refined\\widescreen_dump"); Dir("SH4Refined\\diag");
        Put("SH4Refined\\SH4Refined.ini", kIni); Put("SH4Refined\\custom_dump\\a.txt", "o:cd"); Put("SH4Refined\\widescreen_dump\\a.txt", "o:wd"); Put("SH4Refined\\diag\\a.txt", "o:dg");
        Put("SH4Refined\\logs\\custom_dump", "c:a file"); Dir("jtarget"); Put("jtarget\\x.txt", "c:jt");
        {
            char cmd[2 * MAX_PATH + 64], l[MAX_PATH], t[MAX_PATH];
            P(l, "SH4Refined\\logs\\widescreen_dump"); P(t, "jtarget");
            sprintf_s(cmd, sizeof cmd, "mklink /J \"%s\" \"%s\" >nul 2>nul", l, t);
            system(cmd);
            CHECK(OwnIsDir(l));  // (the junction was made; else this case proves nothing about it)
        }
        Tree(g_dir, "", t1, sizeof t1);
        CHECK(Start(ini) == 1);
        CHECK(Has("SH4Refined\\custom_dump\\a.txt", "o:cd")); CHECK(Has("SH4Refined\\widescreen_dump\\a.txt", "o:wd")); CHECK(Has("SH4Refined\\logs\\custom_dump", "c:a file"));
        CHECK(Has("jtarget\\x.txt", "c:jt")); CHECK(Count("SH4Refined\\logs\\widescreen_dump\\*") == 1);  // (the junction's target: only its own file)
        CHECK(Has("SH4Refined\\logs\\diag\\a.txt", "o:dg"));  // the free one moves
        CHECK(strstr(note, "SH4Refined\\custom_dump not moved") != NULL);
        CHECK(strstr(note, "SH4Refined\\widescreen_dump not moved") != NULL);
        Tree(g_dir, "", t2, sizeof t2); CHECK(!Lost(t1, t2));
        CHECK(Start(ini) == 1); Tree(g_dir, "", t1, sizeof t1); CHECK(!strcmp(t1, t2)); CHECK(g_ownMoved == 0);

        // h. the root layout (SH4Refined is a FILE: the own folder cannot be made): nothing moves, nothing is lost
        Fresh();
        Put("SH4Refined", "c:a file"); Put("SH4Refined.ini", kIni); Put("SH4Refined.log", "c:root-log"); Put("SH4Refined_preview_mine.dds", "c:root-mine");
        Tree(g_dir, "", t1, sizeof t1); g_ownMoved = 0;
        CHECK(Start(ini) == 0); CHECK(g_ownMoved == 0); CHECK(strstr(note, "layout 2") == NULL);
        Tree(g_dir, "", t2, sizeof t2); CHECK(!strcmp(t1, t2));
        CHECK(Start(ini) == 0); Tree(g_dir, "", t2, sizeof t2); CHECK(!strcmp(t1, t2));
        CHECK(Has("SH4Refined.log", "c:root-log")); CHECK(Has("SH4Refined_preview_mine.dds", "c:root-mine")); CHECK(Has("SH4Refined", "c:a file"));
    }

    {
        char base[MAX_PATH];
        strcpy_s(base, sizeof base, g_dir);
        base[strlen(base) - 1] = 0;
        Wipe(base);
        RemoveDirectoryA(base);
    }
    printf("ownfolder_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
