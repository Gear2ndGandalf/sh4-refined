// v3.68 B CU368: native test of src\custom.inc's Windows side on a scratch folder (never the game folder): the scan
// (the loose files, packs, "_", load_order.txt with "-Name", pack.txt, stock names, ignored names, the 32 MB refusal),
// the lookup order of a key's files and its fallbacks (CuCand after CuRefuse), the fonts' places, the re-read
// (CuRescanNow: an edited / removed / added file, a new pack, [Custom] Enabled=0, the signature), [Custom] Folder,
// MaxMB, the Route C table, and that nothing is ever written inside custom\. custom.inc is compiled with sm16 stubs for
// the dll's log and Wide Art parts. build: test\build_custom_scan_test.cmd.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "../src/wideart_sim.h"

// ---- the dll's parts custom.inc uses (stubs)
#define OWN_DIR "SH4Refined"
static char g_dir[MAX_PATH], g_iniPath[MAX_PATH], g_wartDir[MAX_PATH];
static HMODULE g_self;  // v3.72 UN372: NULL here: custom.inc takes g_dir (the test root) as the folder
static int g_iniFallback;
#include "../src/ownpath_sim.h"  // v3.76 L2: the path table (custom.inc's stock font places)
static char g_ownBuf[MAX_PATH];
static const char *g_own = g_ownBuf;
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
static int LogQuota(volatile LONG *n, LONG max) { return InterlockedIncrement(n) <= max * 100; }
typedef struct { const BYTE *hdr; BYTE *d3d; const BYTE *l0; DWORD n; unsigned w, h, fmt; } WartOrig;
static int WartOrigOf(const BYTE *hdr, const BYTE *rec, int sel, const void *bound, WartOrig *o, char *why, size_t whyN)
{
    (void)hdr, (void)rec, (void)sel, (void)bound, (void)o, (void)why, (void)whyN;
    return 0;
}
static const char *MwWhat(DWORD site) { (void)site; return "test"; }

// v3.68 FIX2 (CU368-CAP-001): the live set's allocator, made to fail on demand
static int g_failAlloc;
static void *TestRealloc(void *p, size_t n) { return g_failAlloc ? NULL : realloc(p, n); }
#define CU_REALLOC TestRealloc
#include "../src/u8path.inc"  // v3.72 UN372
#include "../src/custom_sim.h"
#include "../src/custom.inc"
// v3.70 P2: handshake.inc's hooks are not under test here (test\handshake_test.c: the formats)
static void HsNotesReset(void) {}
static void HsNote(const char *kind, int layer, const char *key, const char *path, unsigned long long size, long long mtime, const char *result, const char *detail) { (void)kind; (void)layer; (void)key; (void)path; (void)size; (void)mtime; (void)result; (void)detail; }
static void HsNoteOffPack(const char *name, const char *why) { (void)name; (void)why; }
static long long HsUnixOf(const FILETIME *ft) { (void)ft; return 0; }
static void HsScanDone(void) {}
static void HsMarkRefused(const char *path, unsigned long long size, long long mtime, const char *why) { (void)path; (void)size; (void)mtime; (void)why; }  // v3.70 MERGE
static int g_notes;       // v3.115.0 X1: custom.inc CuOldCheats: a cheats.ini that lies there is reported as ignored
static char g_note[400];  // the last one
static void HsNoteFile(const char *kind, int layer, const char *key, const char *path, const char *result, const char *detail)
{
    ++g_notes;
    sprintf_s(g_note, sizeof g_note, "%s|%d|%s|%s|%s|%s", kind, layer, key, strrchr(path, '\\') ? strrchr(path, '\\') + 1 : path, result, detail);
}
static void WartCuSync(int quiet) { (void)quiet; ++g_syncs; }
static int g_fnReloads;  // v3.68 C YC368: font.inc FnCustomChanged (the sheet chosen again after Your Content switched)
static void FnCustomChanged(void) { ++g_fnReloads; }
// v3.68 FIX1 (D1): the game's texture list as the test sees it (texpack.inc TpCuAlive reads the real one)
static void *g_alive[2048];
static int g_aliveN;
static int FakeAlive(const CuLiveTex *t)
{
    int i;
    for (i = 0; i < g_aliveN; ++i)
        if (g_alive[i] == t->tex) return 1;
    return 0;
}
static int Count(const char *s)  // how often s is in the log
{
    int n = 0;
    const char *p = g_logBuf;
    while ((p = strstr(p, s)) != NULL) ++n, p += strlen(s);
    return n;
}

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
static void Mk(const char *rel)  // a folder (and its parents) under the scratch root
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
static void Put(const char *rel, const char *text, DWORD extra)  // a file (text + extra zero bytes)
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

static void MkU(const char *rel)  // v3.72 UN372: a folder (and its parents) by a UTF-8 relative path
{
    WCHAR w[MAX_PATH], *s;
    char p[MAX_PATH];
    sprintf_s(p, sizeof p, "%s%s", g_root, rel);
    if (!U8W(p, w, MAX_PATH)) return;
    for (s = w + strlen(g_root); *s; ++s)
        if (*s == L'\\') {
            *s = 0;
            CreateDirectoryW(w, NULL);
            *s = L'\\';
        }
    CreateDirectoryW(w, NULL);
}
static void PutU(const char *rel, const char *text, DWORD extra)  // a file by a UTF-8 relative path
{
    char p[MAX_PATH];
    HANDLE f;
    DWORD w;
    sprintf_s(p, sizeof p, "%s%s", g_root, rel);
    f = U8CreateFile(p, GENERIC_WRITE, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL);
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
static int Has(const char *s) { return strstr(g_logBuf, s) != NULL; }
static const char *Tail2(const char *p) { return !strncmp(p, g_root, strlen(g_root)) ? p + strlen(g_root) : p; }  // (the scratch root itself may lie below a folder SH4Refined)
static const char *Tail(const CuFile *f) { return f ? f->path + strlen(g_root) : "(none)"; }

// every file under dir: count and a sum of sizes and times (nothing in custom\ may change)
static void Snap(const char *dir, unsigned long long *sum, int *n)
{
    char p[MAX_PATH];
    WIN32_FIND_DATAA fd;
    HANDLE h;
    sprintf_s(p, sizeof p, "%s\\*", dir);
    if ((h = FindFirstFileA(p, &fd)) == INVALID_HANDLE_VALUE) return;
    do {
        if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, "..")) continue;
        sprintf_s(p, sizeof p, "%s\\%s", dir, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) Snap(p, sum, n);
        else {
            ++*n;
            *sum += fd.nFileSizeLow + fd.ftLastWriteTime.dwLowDateTime + (unsigned long long)strlen(p);
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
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

#define SHIRO 0x5b12cc95feadefc9ULL
#define BARMEM 0x446280f9c1ab8428ULL

// ---- v3.117.0 PACKS: the Packs row over the real scan (packrows.inc; the Options' engine stubbed)
#define LP_YCONTENT 39
#define PEO_S0 21
static struct { int shown, value, grey, yellow, index; char key[80]; } g_dy[35];
static char g_rowValue[80], g_rowLine[80], g_syncSaw[80];
static int g_olOn = 1, g_snapOn = 1, g_step = -1, g_rowSyncs;
static void DySetPacksValue(const char *s) { strcpy_s(g_rowValue, sizeof g_rowValue, s); }
static void DySetText(int slot, const char *label, const char *line) { (void)slot, (void)label, strcpy_s(g_rowLine, sizeof g_rowLine, line); }
static void DyHideSlots(int a, int b) { (void)a, (void)b; }
static int StepValue(int cur, int n) { (void)cur, (void)n; return g_step; }
static void PsPackSync(const char *why) { (void)why, ++g_rowSyncs, sprintf_s(g_syncSaw, sizeof g_syncSaw, "%d %s", g_cuOnN, g_cuActive); }
#include "../src/packrows.inc"
static const char *On(void) { static char s[2200]; PkListJoin(g_cuOn, g_cuOnN, s, sizeof s); return s; }
static void Reread(void) { g_logLen = 0, g_logBuf[0] = 0; CuRereadAsk(), CuRescanNow(), PkRebindShown(); }
static void Ini(const char *content)  // the ini with these lines behind [Content], then a re-read
{
    char t[1200];
    sprintf_s(t, sizeof t, "[Custom]\nFolder=%smods\n%s", g_root, content);
    SetFileAttributesA(g_iniPath, FILE_ATTRIBUTE_NORMAL);
    Put("SH4Refined\\SH4Refined.ini", t, 0), WritePrivateProfileStringA(NULL, NULL, NULL, g_iniPath);
    Reread();
}
static const char *Keys(void)  // the two keys as they stand in the file
{
    static char s[400];
    char a[180], b[180];
    WritePrivateProfileStringA(NULL, NULL, NULL, g_iniPath);
    GetPrivateProfileStringA("Content", "Packs", "-", a, sizeof a, g_iniPath), GetPrivateProfileStringA("Content", "Pack", "-", b, sizeof b, g_iniPath);
    return sprintf_s(s, sizeof s, "%s / %s", a, b), s;
}
static void Step(int right) { g_step = right ? 2 : 0; PkPacksInput(0), g_step = -1; Reread(); }
#define ROW(value, on, keys) CHECK(!strcmp(g_rowValue, value) && !strcmp(On(), on) && !strcmp(Keys(), keys), "row '%s', on '%s', ini '%s'", g_rowValue, On(), Keys())
static void TestSeveral(void)
{
    char t[MAX_PATH];
    CuList tl[2];
    Mk("mods\\widescreen"), Mk("mods\\A\\widescreen"), Mk("mods\\B b\\widescreen"), Mk("mods\\B b\\textures"), Mk("mods\\C\\widescreen"), Mk("mods\\D\\widescreen"), Mk("mods\\_U\\widescreen");
    Put("mods\\widescreen\\shiromemo.dds", "DDS loose", 0), Put("mods\\A\\widescreen\\shiromemo.dds", "DDS a", 0), Put("mods\\A\\widescreen\\barmem.dds", "DDS a", 1);
    Put("mods\\B b\\widescreen\\shiromemo.dds", "DDS b", 0), Put("mods\\B b\\textures\\0123456789abcdef.dds", "DDS b", 2);
    Put("mods\\C\\widescreen\\barmem.dds", "DDS c", 0), Put("mods\\D\\widescreen\\shiromemo.dds", "DDS d", 0), Put("mods\\_U\\widescreen\\shiromemo.dds", "DDS u", 0);
    Put("mods\\load_order.txt", "C\nA\n-D\n", 0);
    // the list: its own order, "-Name" and load_order.txt do not matter; "_", a kind folder and a folder that is not there are passed over
    Ini("[Content]\nPacks=B b|d|Gone|A|_U|widescreen\nPack=B b\n");
    CHECK(!strcmp(On(), "B b|D|A") && !strcmp(g_cuActive, "B b") && g_cuLayerN == 4 && !strcmp(g_cuLayer[2].name, "D"), "three of the list are on: %s", On());
    CHECK(CuLayerOf(CU_KIND_WIDE, SHIRO, 0) == 1 && CuLayerOf(CU_KIND_WIDE, SHIRO, 1) == 2 && CuLayerOf(CU_KIND_WIDE, SHIRO, 2) == 3 && !CuCand(CU_KIND_WIDE, SHIRO, 3), "the first one's picture, the others' behind it, no loose one");
    CHECK(CuLayerOf(CU_KIND_WIDE, BARMEM, 0) == 3 && !CuCand(CU_KIND_WIDE, BARMEM, 1) && CuLayerOf(CU_KIND_TEX, 0x0123456789abcdefULL, 0) == 1, "what only a lower mod has; a mod that is not in the list has nothing");
    CHECK(Count("is passed over") == 3 && Has("\"Gone\" is passed over") && !Has("your own files"), "a line for each that is not there:\n%s", g_logBuf);
    CHECK(!strcmp(Keys(), "B b|d|Gone|A|_U|widescreen / B b"), "the ini is not rewritten: %s", Keys());
    Reread(); CHECK(!Has("passed over") && g_cuOnN == 3, "not again at the next re-read:\n%s", g_logBuf);
    g_logLen = 0, g_logBuf[0] = 0, CuScan(tl, 0), CuListFree(&tl[0]), CuListFree(&tl[1]);  // (as at the start)
    CHECK(Has("3 mods in use, the first one wins: \"B b\", \"D\", \"A\"") && Has("\"B b\" used; also in \"D\" (the order of [Content] Packs)") && !Has("A..Z") && !Has("the pack \"D\" is off"), "the start's lines:\n%s", g_logBuf);
    CHECK(g_cuPacks.n > 0 && PkFind("D")->state == CU_PS_ON && PkFind("D")->layer == 2 && PkFind("C")->layer == -1, "the pack table");
    Mk("mods\\Gone"), Reread(); CHECK(!strcmp(On(), "B b|D|Gone|A"), "its folder is there again: on, in its place: %s", On());
    sprintf_s(t, sizeof t, "%smods\\Gone", g_root), RemoveDirectoryA(t), Reread(); CHECK(Count("is passed over") == 1 && g_cuOnN == 3, "gone again: said again:\n%s", g_logBuf);
    // an older program wrote only Pack=
    Ini("[Content]\nPacks=B b|A\nPack=C\n"); CHECK(!strcmp(On(), "C") && Count("wrote it last: only Pack counts") == 1, "Pack= alone: %s\n%s", On(), g_logBuf);
    Reread(); CHECK(!strcmp(On(), "C") && !Has("wrote it last"), "said once");
    Ini("[Content]\nPacks=B b|A\nPack=\n"); CHECK(!g_cuOnN && g_cuPackKeySet && g_cuLayerN == 1 && !g_cuActive[0], "Pack= empty: Off");
    Ini("[Content]\nPacks=B b|A\nPack=b B\n"); CHECK(!strcmp(On(), "B b|A"), "case ignored: the list");
    Ini("[Content]\nPack=A\n"); CHECK(!strcmp(On(), "A") && g_cuLayerN == 2 && !CuCand(CU_KIND_WIDE, SHIRO, 1), "Packs= missing: as before");
    // neither key: every pack that is on in the old order, and the loose files
    Ini(""); CHECK(!strcmp(On(), "C|A|B b") && !g_cuPackKeySet && !g_cuLooseOff && CuLayerOf(CU_KIND_WIDE, SHIRO, 0) == 0, "the old soft cut: %s", On());
    CHECK(!strcmp(g_rowValue, "My Mods (3)") && !strcmp(g_rowLine, PK_W_PACKS_SOFT), "its row: %s", g_rowValue);
    PkSnapshot(), Step(1); CHECK(g_dy[0].yellow, "changed");
    ROW("C", "C", "C / C");
    PkDiscard(); CHECK(!strcmp(g_syncSaw, "3 C"), "No: the first pack's settings again at once: %s", g_syncSaw);
    Reread(); CHECK(!strcmp(On(), "C|A|B b") && !g_cuPackKeySet && !strcmp(Keys(), "- / -") && !g_dy[0].yellow, "No: both keys gone again: %s, %s", On(), Keys());
    // the row with a list: Off, My Mods, C, A, B b
    g_pkMineN = 0, Ini("[Content]\nPacks=B b|Gone|C|A\nPack=B b\n"), PkSnapshot(), PkPacksFill();
    ROW("My Mods (3)", "B b|C|A", "B b|Gone|C|A / B b");
    CHECK(!strcmp(g_rowLine, PK_W_PACKS_MANY) && strlen(PK_W_PACKS_MANY) <= PK_LINE_MAX && !g_dy[0].yellow, "its line: %s", g_rowLine);
    Step(1); ROW("C", "C", "C / C"); CHECK(g_dy[0].yellow && !strcmp(g_rowLine, PK_W_PACKS_LINE), "one mod, changed");
    Step(1); ROW("A", "A", "A / A");
    Step(0), Step(0); ROW("My Mods (3)", "B b|C|A", "B b|Gone|C|A / B b"); CHECK(!g_dy[0].yellow, "the list again, also the one that is not there now");
    Step(0); ROW("Off", "", " / "); CHECK(!strcmp(g_rowLine, PK_W_PACKS_OFF) && g_cuPackKeySet, "Off is no missing key");
    Step(0); ROW("B b", "B b", "B b / B b");
    PkDiscard(), Reread(); ROW("My Mods (3)", "B b|C|A", "B b|Gone|C|A / B b"); CHECK(!PkChanged(), "No: the whole list");
    g_step = -1, PkPacksInput(0); CHECK(!strcmp(Keys(), "B b|Gone|C|A / B b"), "no step, no change");
    // a save in the editor: to the front, nothing goes off
    PkPacksFront("A", "", "editor"), Reread(); ROW("My Mods (3)", "A|B b|C", "A|B b|Gone|C / A"); CHECK(PkChanged(), "changed");
    Mk("mods\\New"), PkPacksFront("New", "", "editor"), Reread(); ROW("My Mods (4)", "New|A|B b|C", "New|A|B b|Gone|C / New");
    Step(1), Step(0); ROW("My Mods (4)", "New|A|B b|C", "New|A|B b|Gone|C / New");
    Ini("[Content]\nPacks=\nPack=\n"), PkPacksFront("A", "", "editor"), Reread(); ROW("A", "A", "A / A");
    // saved under another name: in place of the mod it was made from; the others stay, also one that is not there
    Ini("[Content]\nPacks=B b|Gone|A|C\nPack=B b\n"), PkPacksFront("New", "a", "editor"), Reread(); ROW("My Mods (3)", "New|B b|C", "New|B b|Gone|C / New");
    PkPacksFront("New", "NEW", "editor"), Reread(); ROW("My Mods (3)", "New|B b|C", "New|B b|Gone|C / New");
    Ini("[Content]\nPacks=\nPack=\n"), PkPacksFront("A", "", "editor"), Reread();
    // the list is offered only while two of its mods are there
    strcpy_s(g_pkMine[0], CU_NAME_MAX, "X"), strcpy_s(g_pkMine[1], CU_NAME_MAX, "C"), g_pkMineN = 2;
    Ini("[Content]\nPacks=C\nPack=C\n"), Step(0); ROW("Off", "", " / ");
    // the ini cannot be written: the choice stands over a re-read
    Ini("[Content]\nPacks=B b|A\nPack=B b\n"), SetFileAttributesA(g_iniPath, FILE_ATTRIBUTE_READONLY);
    PkPacksFront("C", "", "editor"); CHECK(Has("could not write [Content] Packs and Pack"), "said:\n%s", g_logBuf);
    Reread(); ROW("My Mods (3)", "C|B b|A", "B b|A / B b");
    SetFileAttributesA(g_iniPath, FILE_ATTRIBUTE_NORMAL), g_cuActiveRow = 0;
    // v4.3.0 LANG: a translation alone is no mod of the row; one with something else in it is, and one that the player's list names stays
    Mk("mods\\German Menus\\text"), Mk("mods\\Dutch Menus\\text"), Mk("mods\\Dutch Menus\\off"), Mk("mods\\Dutch Menus\\_old"), Mk("mods\\Art And Words\\text"), Mk("mods\\Art And Words\\widescreen"), Mk("mods\\Empty Text\\text"), Mk("mods\\_Off Menus\\text");
    Put("mods\\German Menus\\text\\refined.txt", "A = b", 0), Put("mods\\German Menus\\pack.ini", "[Pack]\nname=German Menus\n", 0), Put("mods\\Dutch Menus\\text\\refined.txt", "A = b", 0);
    Put("mods\\Art And Words\\text\\refined.txt", "A = b", 0), Put("mods\\_Off Menus\\text\\refined.txt", "A = b", 0);
    CHECK(CuWordsOnly("German Menus") && CuWordsOnly("Dutch Menus") && !CuWordsOnly("Art And Words") && !CuWordsOnly("Empty Text") && !CuWordsOnly("_Off Menus") && !CuWordsOnly("A") && !CuWordsOnly("widescreen") && !CuWordsOnly("Nobody"), "which folders are a translation alone");
    Ini(""); CHECK(!strcmp(On(), "C|A|Art And Words|B b|Empty Text|New") && !PkFind("German Menus") && !PkFind("Dutch Menus") && PkFind("_Off Menus") && PkFind("D"), "without a key: not on, not in the table: %s", On());
    g_pkMineN = 0, Ini("[Content]\nPacks=A\nPack=A\n"); ROW("A", "A", "A / A");
    { int i; const char *const w[] = { "Art And Words", "B b", "Empty Text", "New", "Off", "C", "A" }; for (i = 0; i < 7; ++i) { Step(1); CHECK(!strcmp(g_rowValue, w[i]), "the row's round, %d: %s", i, g_rowValue); } }
    Ini("[Content]\nPacks=A|german menus\nPack=A\n"); CHECK(!strcmp(On(), "A|German Menus") && PkFind("German Menus") && !PkFind("Dutch Menus") && !Has("is passed over"), "the player's list has it: %s\n%s", On(), g_logBuf);
    g_logLen = 0, g_logBuf[0] = 0, CuScan(tl, 0), CuListFree(&tl[0]), CuListFree(&tl[1]); CHECK(Has("custom: 1 folder(s) hold only a menu translation"), "the start's line:\n%s", g_logBuf);
    Mk("mods\\German Menus\\textures"), Ini("[Content]\nPacks=A\nPack=A\n"); CHECK(PkFind("German Menus") && PkFind("German Menus")->offer >= 0, "a picture folder comes into it: a mod again");
    // more than 31 fall off the end
    { char l[900] = "[Content]\nPack=m00\nPacks="; int i; for (i = 0; i < 31; ++i) sprintf_s(l + strlen(l), sizeof l - strlen(l), "%sm%02d", i ? "|" : "", i), sprintf_s(t, sizeof t, "mods\\m%02d", i), Mk(t);
      Ini(l); CHECK(g_cuOnN == 31 && g_cuLayerN == 32 && !strcmp(g_rowValue, "My Mods (31)"), "31 mods: %d", g_cuOnN); }
    PkPacksFront("A", "", "editor"); CHECK(Has("\"m30\" is off now: 31 mods at most"), "a 32nd"); Reread(); CHECK(g_cuOnN == 31 && !strcmp(g_cuOn[0], "A") && !strcmp(g_cuOn[30], "m29"), "the first one, the last one: %s", g_cuOn[30]);
    Ini("[Custom2]\nx=1\n");
}
int main(void)
{
    char tmp[MAX_PATH], path[MAX_PATH], cudir[MAX_PATH];
    unsigned long long sum0 = 0, sum1 = 0;
    int n0 = 0, n1 = 0, layer, k;
    unsigned sig0, sig1;
    GetTempPathA(sizeof tmp, tmp);
    sprintf_s(g_root, sizeof g_root, "%scu368_scan_%lu\\", tmp, GetCurrentProcessId());
    if (strstr(g_root, "Silent Hill 4") || strstr(g_root, "GOGGalaxy")) return 2;  // (never a game folder)
    Wipe(g_root);
    CreateDirectoryA(g_root, NULL);
    strcpy_s(g_dir, sizeof g_dir, g_root);
    sprintf_s(g_ownBuf, sizeof g_ownBuf, "%sSH4Refined\\", g_root);
    sprintf_s(g_iniPath, sizeof g_iniPath, "%sSH4Refined\\SH4Refined.ini", g_root);
    sprintf_s(g_wartDir, sizeof g_wartDir, "%sSH4Refined\\widescreen", g_root);
    sprintf_s(cudir, sizeof cudir, "%sSH4Refined\\custom", g_root);
    Mk("SH4Refined\\widescreen");
    Put("SH4Refined\\widescreen\\manifest.tsv", "format\t1\nkey\tname\tart_w\tcentre_x0\tcentre_w\trows\torig_w\torig_h\n"
        "5b12cc95feadefc9\tshiromemo\t1366\t427\t512\t448\t512\t512\n446280f9c1ab8428\tbarmem\t1366\t427\t512\t448\t512\t512\n", 0);
    // the user's content
    Mk("SH4Refined\\custom\\widescreen");
    Mk("SH4Refined\\custom\\textures");
    Mk("SH4Refined\\custom\\fonts");
    Put("SH4Refined\\custom\\widescreen\\shiromemo.dds", "DDS loose", 100);
    Put("SH4Refined\\custom\\widescreen\\readme.txt", "x", 0);
    Put("SH4Refined\\custom\\widescreen\\my picture.dds", "x", 0);
    Put("SH4Refined\\custom\\textures\\0123456789abcdef wall.dds", "DDS tex", 50);
    Put("SH4Refined\\custom\\textures\\fedcba9876543210.dds", "DDS big", 33u << 20);  // over 32 MB (sparse)
    Put("SH4Refined\\custom\\fonts\\MyFont.sh4font", "f", 0);
    Mk("SH4Refined\\custom\\HD Memos\\widescreen");
    Mk("SH4Refined\\custom\\HD Memos\\fonts");
    Put("SH4Refined\\custom\\HD Memos\\widescreen\\5b12cc95feadefc9 hd.dds", "DDS hd", 10);
    Put("SH4Refined\\custom\\HD Memos\\widescreen\\barmem.dds", "DDS hd barmem", 10);
    Put("SH4Refined\\custom\\HD Memos\\fonts\\MyFont.sh4font", "f", 0);
    Mk("SH4Refined\\custom\\Perfect End Strange Memos\\widescreen");
    Put("SH4Refined\\custom\\Perfect End Strange Memos\\widescreen\\5b12cc95feadefc9.dds", "DDS pes", 20);
    Put("SH4Refined\\custom\\Perfect End Strange Memos\\pack.txt", "name=Perfect End Strange Memos\nauthor=PES\nversion=1.0\n", 0);
    Mk("SH4Refined\\custom\\_Old Experiments\\widescreen");
    Put("SH4Refined\\custom\\_Old Experiments\\widescreen\\5b12cc95feadefc9.dds", "DDS old", 0);
    Mk("SH4Refined\\custom\\Off Pack\\widescreen");
    Put("SH4Refined\\custom\\Off Pack\\widescreen\\5b12cc95feadefc9.dds", "DDS off", 0);
    Mk("SH4Refined\\custom\\Zed Pack\\textures");
    Put("SH4Refined\\custom\\Zed Pack\\textures\\0123456789ABCDEF.dds", "DDS zed", 0);
    Put("SH4Refined\\custom\\load_order.txt", "# test\nPerfect End Strange Memos\nHD Memos\n-Off Pack\n", 0);
    Snap(cudir, &sum0, &n0);

    // ---- the start
    CuInit();
    CHECK(g_cuEnabled && !g_cuDump && g_cuMaxMB == 256 && g_cuSidesUnder, "defaults (no ini)");
    CHECK(g_cuNameN == 2 && !strcmp(CuStockName(SHIRO), "shiromemo"), "stock names: %d", g_cuNameN);
    CHECK(g_cuLayerN == 4, "loose + 3 packs: %d", g_cuLayerN);
    CHECK(g_cuLayerN == 4 && !strcmp(g_cuLayer[1].name, "Perfect End Strange Memos") && !strcmp(g_cuLayer[2].name, "HD Memos") &&
              !strcmp(g_cuLayer[3].name, "Zed Pack"), "load_order.txt first, then A..Z");
    CHECK(!strcmp(g_cuLayer[1].info.author, "PES") && !strcmp(g_cuLayer[1].info.version, "1.0"), "pack.txt read");
    CHECK(!strcmp(Tail(CuCand(CU_KIND_WIDE, SHIRO, 0)), "SH4Refined\\custom\\widescreen\\shiromemo.dds"), "shiromemo: loose first (by its "
          "stock name): %s", Tail(CuCand(CU_KIND_WIDE, SHIRO, 0)));
    CHECK(CuLayerOf(CU_KIND_WIDE, SHIRO, 1) == 1 && CuLayerOf(CU_KIND_WIDE, SHIRO, 2) == 2 && !CuCand(CU_KIND_WIDE, SHIRO, 3),
          "then PES, then HD Memos; _ and -Off are not read");
    CHECK(CuLayerOf(CU_KIND_WIDE, BARMEM, 0) == 2 && !CuCand(CU_KIND_WIDE, BARMEM, 1), "barmem from HD Memos only");
    CHECK(CuLayerOf(CU_KIND_TEX, 0x0123456789abcdefULL, 0) == 0 && CuLayerOf(CU_KIND_TEX, 0x0123456789abcdefULL, 1) == 3,
          "texture: loose, then Zed Pack (key + free text, upper-case key)");
    CHECK(!CuHasKey(CU_KIND_TEX, 0xfedcba9876543210ULL) && g_cuRefusedScan == 1 && Has("over the 32 MB custom limit"), "33 MB refused");
    CHECK(g_cuIgnored == 2 && Has("readme.txt ignored") && Has("my picture.dds ignored"), "2 ignored: %d", g_cuIgnored);
    CHECK(g_cuConflicts == 2 && Has("\"your own files\" used; also in \"Perfect End Strange Memos\""), "conflict lines: %d", g_cuConflicts);
    CHECK(Has("the pack \"Off Pack\" is off") && Has("the pack \"_Old Experiments\" is off"), "off packs logged");
    CHECK(g_cuFonts == 2 && CuTexHooksWanted(), "fonts counted, hooks wanted");
    CHECK(Has("custom: SH4Refined\\custom\\: 3 pack(s) (Perfect End Strange Memos 1.0 by PES; HD Memos; Zed Pack) + your own files: "
              "2 Wide Art key(s) (4 file(s)), 1 texture key(s) (2 file(s)), 2 font sheet(s); 2 file(s) ignored, 1 refused"), "start line:\n%s",
          g_logBuf);
    // fonts' places
    k = 0;
    CHECK(CuFontPath(k++, "MyFont", path, sizeof path, &layer) && layer == 0 && strstr(path, "custom\\fonts\\MyFont.sh4font"), "font 0");
    CHECK(CuFontPath(k++, "MyFont", path, sizeof path, &layer) && layer == 1 && strstr(path, "Perfect End Strange Memos\\fonts\\"), "font 1");
    CHECK(CuFontPath(k++, "MyFont", path, sizeof path, &layer) && layer == 2, "font 2");
    CHECK(CuFontPath(k++, "MyFont", path, sizeof path, &layer) && layer == 3, "font 3");
    CHECK(CuFontPath(k++, "MyFont", path, sizeof path, &layer) && layer == -1 && strstr(path, "SH4Refined\\data\\fonts\\MyFont"), "stock fonts (v3.76 data\\fonts)");
    CHECK(CuFontPath(k++, "MyFont", path, sizeof path, &layer) && layer == -1 && strstr(path, "SH4Refined\\fonts\\MyFont"), "stock fonts (the old SH4Refined\\fonts)");
    CHECK(CuFontPath(k++, "MyFont", path, sizeof path, &layer) && layer == -1 && !strstr(Tail2(path), "SH4Refined"), "game fonts\\");
    CHECK(!CuFontPath(k, "MyFont", path, sizeof path, &layer), "no more");
    // a bad file falls through: the next one is the PES file
    CuRefuse(CuCand(CU_KIND_WIDE, SHIRO, 0), CU_BAD_FILE, "Wide Art", SHIRO, "a test reason");
    CHECK(CuCand(CU_KIND_WIDE, SHIRO, 0)->bad == CU_BAD_FILE && !CuCand(CU_KIND_WIDE, SHIRO, 1)->bad &&
              Has("a test reason: the next layer is used"), "refused once, the next is good");
    // the budget
    CHECK(CuBudgetTake(200ull << 20, 1) && !CuBudgetTake(60ull << 20, 0) && CuBudgetTake(56ull << 20, 0), "MaxMB 256");
    CuBudgetGive(200ull << 20, 1);
    CHECK(g_cuBytesWide == 0 && g_cuBytesBank == 56ull << 20, "given back (wide only)");
    CuBudgetGive(56ull << 20, 0);  // v3.68 FIX1 (CU368-002): a bank reservation undone
    CHECK(g_cuBytesWide == 0 && g_cuBytesBank == 0, "FIX1: a bank reservation given back");
    // Route C's table
    CuNoteReplaced((void *)0x1000, SHIRO, NULL, 0);
    CHECK(CuReplacedTex((void *)0x1000, SHIRO) && !CuReplacedTex((void *)0x1000, BARMEM) && !CuReplacedTex((void *)0x2000, SHIRO),
          "replaced (texture, key)");
    CHECK(!CuOwnTex((void *)0x1000) && (CuNoteOwn((void *)0x1000), CuOwnTex((void *)0x1000)) && !CuOwnTex((void *)0x2000) && !CuOwnTex(NULL), "the player's own");
    for (k = 0; k < CU_REPL_N + 5; ++k) CuNoteReplaced((void *)(ULONG_PTR)(0x10000 + k * 16), (TpKey)k, NULL, 0);
    CHECK(!CuReplacedTex((void *)0x1000, SHIRO) && CuReplacedTex((void *)(ULONG_PTR)(0x10000 + (CU_REPL_N + 4) * 16), (TpKey)(CU_REPL_N + 4)),
          "a ring of %d", CU_REPL_N);

    // ---- the re-read: PES edited, the loose shiromemo removed, a new pack, barmem added loose
    sig0 = CuWideSig(SHIRO);
    CHECK(CuWideSig(SHIRO) == sig0 && CuWideSig(0x1234) == CU_SIG_BASE, "signature stable; none = base");
    Put("SH4Refined\\custom\\Perfect End Strange Memos\\widescreen\\5b12cc95feadefc9.dds", "DDS pes v2", 30);
    sprintf_s(path, sizeof path, "%sSH4Refined\\custom\\widescreen\\shiromemo.dds", g_root);
    DeleteFileA(path);
    Mk("SH4Refined\\custom\\Another\\widescreen");
    Put("SH4Refined\\custom\\Another\\widescreen\\barmem.dds", "DDS another", 0);
    Snap(cudir, &sum0, &n0);  // (the test's own changes)
    sum0 = 0, n0 = 0;
    Snap(cudir, &sum0, &n0);
    g_logLen = 0, g_logBuf[0] = 0;
    CuRereadAsk();
    CHECK(g_cuRescanAsk == 1, "asked");
    CuRescanNow();
    CHECK(g_cuRescanAsk == 0 && g_syncs == 1, "done once, Wide Art synced");
    sig1 = CuWideSig(SHIRO);
    CHECK(sig1 != sig0, "shiromemo changed");
    CHECK(CuLayerOf(CU_KIND_WIDE, SHIRO, 0) == 1 && !CuCand(CU_KIND_WIDE, SHIRO, 0)->bad, "now PES first, not bad (a re-read retries)");
    CHECK(g_cuLayerN == 5 && !strcmp(g_cuLayer[3].name, "Another"), "the new pack, A..Z after the listed ones");
    CHECK(CuLayerOf(CU_KIND_WIDE, BARMEM, 0) == 2 && CuLayerOf(CU_KIND_WIDE, BARMEM, 1) == 3, "barmem: HD Memos, then Another");
    CHECK(Has("(re-read at the Options exit)"), "re-read line:\n%s", g_logBuf);
    CHECK(!Has("readme.txt ignored") && Has("2 file(s) ignored"), "a re-read is quiet per file (counted in its line)");
    // ---- v3.68 FIX1 (Codex CU368-001 + the audit's D1, CU368-002): [Custom] MaxMB counts the custom bank textures ALIVE.
    // A long session: 40 rooms of 4 distinct 16 MB custom textures (2560 MB in all, 10x the cap), each room's textures
    // released by the game when the next room loads, a re-read (Options exit) every 5 rooms while textures are alive.
    {
        int room, j, refused = 0, k10;
        void *tex;
        g_cuAlive = FakeAlive;
        g_aliveN = 0;
        CHECK(g_cuMaxMB == 256 && g_cuBytesBank == 0 && g_cuLive.n == 0, "FIX1 D1: start (%d MB)", g_cuMaxMB);
        for (room = 0; room < 40; ++room) {
            g_aliveN = 0;  // the game released the last room's textures (they are still in the set until a sweep)
            for (j = 0; j < 4; ++j) {
                tex = (void *)(ULONG_PTR)(0x100000 + (room * 4 + j) * 64);
                if (!CuBudgetTake(16ull << 20, 0)) {
                    ++refused;
                    continue;
                }
                CuBankLive(tex, (void **)(ULONG_PTR)(0x5000 + j * 4), 0xED5774u, 1024, 1024, 16ull << 20);
                g_alive[g_aliveN++] = tex;
            }
            if (room % 5 == 4) {
                CuRereadAsk();
                CuRescanNow();
                CHECK(g_cuBytesBank == 64ull << 20, "FIX1 D1: a re-read keeps the 4 live textures counted (room %d: %.0f MB)", room,
                      g_cuBytesBank / 1048576.0);
            }
            CHECK(g_cuBytesBank + g_cuBytesWide <= 256ull << 20, "FIX1 D1: never past the cap (room %d)", room);
        }
        CHECK(!refused, "FIX1 D1: 160 distinct textures over the session, none refused below the cap (%d refused)", refused);
        CuBankSweep();
        CHECK(g_cuBytesBank == 64ull << 20 && g_cuLive.bytes == g_cuBytesBank && g_cuLive.n == 4, "FIX1 D1: the frame-end sweep: the "
              "4 alive (%.0f MB, %d)", g_cuBytesBank / 1048576.0, g_cuLive.n);
        // a re-read without unloading, then more loads: the cap holds (v3.68 B zeroed the count here)
        CuRereadAsk();
        CuRescanNow();
        for (k10 = 0, j = 0; j < 13; ++j) {
            tex = (void *)(ULONG_PTR)(0x900000 + j * 64);
            if (!CuBudgetTake(16ull << 20, 0)) continue;
            ++k10;
            CuBankLive(tex, (void **)(ULONG_PTR)(0x6000 + j * 4), 0xED57B4u, 1024, 1024, 16ull << 20);
            g_alive[g_aliveN++] = tex;
        }
        CHECK(k10 == 12 && g_cuBytesBank == 256ull << 20, "FIX1 D1: after a re-read 12 more fit, the 13th is refused (%d, %.0f MB)", k10,
              g_cuBytesBank / 1048576.0);
        CHECK(!CuBudgetTake(1ull << 20, 1), "FIX1 D1: full: a Wide Art texture is refused too");
        // the game releases one: the next take sweeps it out and fits
        g_alive[0] = g_alive[--g_aliveN];
        CHECK(CuBudgetTake(16ull << 20, 0) && g_cuBytesBank == 256ull << 20, "FIX1 D1: a released texture makes room at once");
        // CU368-002: the texture could not be made: the reservation is undone
        CuBudgetGive(16ull << 20, 0);
        CHECK(g_cuBytesBank == 240ull << 20 && g_cuLive.n == 15, "FIX1 CU368-002: the failed texture's bytes back (%.0f MB)",
              g_cuBytesBank / 1048576.0);
        // a texture made at the address of a tracked one (the game released it, the address is reused)
        CuBankForget(g_alive[0]);
        CHECK(g_cuBytesBank == 224ull << 20 && g_cuLive.n == 14, "FIX1 D1: an address made again: the old entry goes");
        CuBankForget((void *)0x77);
        CHECK(g_cuBytesBank == 224ull << 20, "FIX1 D1: an unknown address: nothing");
        tex = g_alive[1];
        CHECK(CuBudgetTake(4ull << 20, 0), "FIX1 D1: a reservation");
        CuBankLive(tex, (void **)0x7000, 0xED5774u, 512, 512, 4ull << 20);  // Refined itself at a tracked address
        CHECK(g_cuBytesBank == 212ull << 20 && g_cuLive.n == 14, "FIX1 D1: made at a tracked address: replaced (%.0f MB)",
              g_cuBytesBank / 1048576.0);
        g_aliveN = 0;  // every texture released (a load)
        CuBankSweep();
        CHECK(g_cuBytesBank == 0 && g_cuLive.n == 0 && g_cuLive.bytes == 0, "FIX1 D1: all released: 0");
    }
    // ---- v3.68 FIX1 (audit D2): a file's refusals per use; transient ones do not stick
    {
        CuFile *f = CuCand(CU_KIND_WIDE, SHIRO, 0);
        const CuFile *g;
        int k10;
        CHECK(f && !f->bad && !f->soft, "FIX1 D2: a fresh file after the re-read");
        g_logLen = 0, g_logBuf[0] = 0;
        CuSoft(f, CU_BAD_WIDE, "Wide Art", SHIRO, "past [Custom] MaxMB 256 (test)");
        CuSoft(f, CU_BAD_WIDE, "Wide Art", SHIRO, "past [Custom] MaxMB 256 (test)");
        CHECK(!f->bad && Count("not used this time: past [Custom] MaxMB 256 (test): the next layer is used (tried again at its next "
                               "load)") == 1, "FIX1 D2: a transient refusal: not marked, logged once:\n%s", g_logBuf);
        CuSoft(f, CU_BAD_BANK, "Wide Art (4:3 crop)", SHIRO, "no memory for the 4:3 crop");
        CHECK(!f->bad && Has("4:3 crop") && f->soft == CU_BAD_FILE, "FIX1 D2: the other use's transient line its own");
        CuRefuse(f, CU_BAD_BANK, "Wide Art (4:3 crop)", SHIRO, "a crop-only test reason");
        for (k10 = 0; (g = CuCand(CU_KIND_WIDE, SHIRO, k10)) != NULL && (g->bad & CU_BAD_WIDE); ++k10) {}
        CHECK(k10 == 0, "FIX1 D2: a 4:3-crop refusal leaves the wide use the same file (WartPickFile's walk: %d)", k10);
        for (k10 = 0; (g = CuCand(CU_KIND_WIDE, SHIRO, k10)) != NULL && (g->bad & CU_BAD_BANK); ++k10) {}
        CHECK(k10 == 1, "FIX1 D2: the crop goes to the next file (%d)", k10);
        CuRefuse(f, CU_BAD_WIDE, "Wide Art", SHIRO, "a wide-only test reason");
        CHECK(f->bad == CU_BAD_FILE && Has("a wide-only test reason"), "FIX1 D2: then the wide use, its own line");
        g_logLen = 0, g_logBuf[0] = 0;
        CuRefuse(f, CU_BAD_FILE, "Wide Art", SHIRO, "again");
        CHECK(!Has("again"), "FIX1 D2: nothing new: no line");
        f = CuCand(CU_KIND_WIDE, SHIRO, 1);
        CuRefuse(f, CU_BAD_FILE, "Wide Art", SHIRO, "a bad header (test)");
        CHECK(f->bad == CU_BAD_FILE && Count("a bad header (test)") == 1, "FIX1 D2: the file's own refusal: both uses, one line");
    }
    // ---- v3.68 FIX2 (Codex pass 2)
    {
        int k, j, ok;
        void *t;
        unsigned long long b0;
        // CU368-CAP-001: the live set cannot grow (an allocation failure): no bank texture is made, a texture that could not be
        // tracked stays counted
        g_cuAlive = FakeAlive;
        g_aliveN = 0;
        CHECK(g_cuBytesBank == 0 && g_cuLive.n == 0, "FIX2 CAP: start");
        for (k = 0; k < 64; ++k) {  // fill the set to its capacity (64)
            t = (void *)(ULONG_PTR)(0xA00000 + k * 64);
            if (!CuBudgetTake(1ull << 20, 0)) break;
            CuBankLive(t, (void **)(ULONG_PTR)(0x9000 + k * 4), 0xED5774u, 512, 512, 1ull << 20);
            g_alive[g_aliveN++] = t;
        }
        CHECK(k == 64 && g_cuLive.n == g_cuLive.cap && g_cuBytesBank == 64ull << 20, "FIX2 CAP: a full set (%d, %d/%d)", k, g_cuLive.n, g_cuLive.cap);
        g_failAlloc = 1;
        b0 = g_cuBytesBank;
        CHECK(!CuBudgetTake(1ull << 20, 0) && g_cuNoRoom && g_cuBytesBank == b0, "FIX2 CAP: no room to track: the bank take is refused, nothing counted");
        CHECK(CuBudgetTake(1ull << 20, 1) && g_cuBytesWide == 1ull << 20, "FIX2 CAP: Wide Art (not tracked there) is not affected");
        CuBudgetGive(1ull << 20, 1);
        // a texture that was made all the same (a race) and could not be tracked: its bytes stay counted
        g_cuBytesBank += 1ull << 20;
        g_logLen = 0, g_logBuf[0] = 0;
        CuBankLive((void *)0xB00000, (void **)0x9800, 0xED5774u, 512, 512, 1ull << 20);
        CHECK(g_cuBytesBank == b0 + (1ull << 20) && g_cuLive.n == 64 && Has("no memory to track a custom texture"),
              "FIX2 CAP: an untracked live texture stays counted (%.0f MB)", g_cuBytesBank / 1048576.0);
        // an entry at its own address replaced while full and failing: the old one's bytes go, the new ones stay counted
        g_failAlloc = 0;
        CHECK(CuBudgetTake(1ull << 20, 0) && !g_cuNoRoom && g_cuLive.cap == 128, "FIX2 CAP: the set can grow again: bank textures resume");
        CuBudgetGive(1ull << 20, 0);
        g_aliveN = 0;
        CuBankSweep();
        CHECK(g_cuLive.n == 0, "FIX2 CAP: all released");
        g_cuBytesBank = 0;  // (the one untracked texture of the race test is gone with the test)
        // CU368-ROUTEC-001: 200 live replacements keep Route C; with more than the table holds, the dead ones are reused first
        memset(g_cuRepl, 0, sizeof g_cuRepl);
        g_cuReplNext = 0, g_cuReplFullLogged = 0;
        g_logLen = 0, g_logBuf[0] = 0;
        g_aliveN = 0;
        for (k = 0; k < CU_REPL_N; ++k) {
            t = (void *)(ULONG_PTR)(0x200000 + k * 64);
            g_alive[g_aliveN++] = t;
            CuNoteReplaced(t, (TpKey)(1000 + k), (void **)(ULONG_PTR)(0x8000 + k * 4), 0xED5774u);
            if (k == 199) {
                for (ok = 1, j = 0; j < 200; ++j)
                    ok &= CuReplacedTex((void *)(ULONG_PTR)(0x200000 + j * 64), (TpKey)(1000 + j));
                CHECK(ok, "FIX2 ROUTEC: 200 live replacements all keep Route C");
            }
        }
        for (ok = 1, j = 0; j < CU_REPL_N; ++j) ok &= CuReplacedTex((void *)(ULONG_PTR)(0x200000 + j * 64), (TpKey)(1000 + j));
        CHECK(ok && !Has("Route C"), "FIX2 ROUTEC: %d live replacements (a full table) all keep it, no line", CU_REPL_N);
        // the game releases #5 and #700: the next two new textures take those slots
        for (j = 0; j < g_aliveN; ++j)
            if (g_alive[j] == (void *)(ULONG_PTR)(0x200000 + 5 * 64) || g_alive[j] == (void *)(ULONG_PTR)(0x200000 + 700 * 64))
                g_alive[j--] = g_alive[--g_aliveN];
        for (k = 0; k < 2; ++k) {
            t = (void *)(ULONG_PTR)(0x900000 + k * 64);
            g_alive[g_aliveN++] = t;
            CuNoteReplaced(t, (TpKey)(5000 + k), (void **)(ULONG_PTR)(0x8800 + k * 4), 0xED5774u);
        }
        for (ok = 1, j = 0; j < CU_REPL_N; ++j)
            if (j != 5 && j != 700) ok &= CuReplacedTex((void *)(ULONG_PTR)(0x200000 + j * 64), (TpKey)(1000 + j));
        CHECK(ok && !CuReplacedTex((void *)(ULONG_PTR)(0x200000 + 5 * 64), 1005) && !CuReplacedTex((void *)(ULONG_PTR)(0x200000 + 700 * 64), 1700) &&
                  CuReplacedTex((void *)0x900000, 5000) && CuReplacedTex((void *)(ULONG_PTR)(0x900000 + 64), 5001) && !Has("Route C"),
              "FIX2 ROUTEC: the dead ones are reused first, every live one kept, no line");
        // every slot alive: the oldest goes, logged once
        for (k = 2; k < 5; ++k) {
            t = (void *)(ULONG_PTR)(0x900000 + k * 64);
            g_alive[g_aliveN++] = t;
            CuNoteReplaced(t, (TpKey)(5000 + k), (void **)(ULONG_PTR)(0x8800 + k * 4), 0xED5774u);
        }
        CHECK(Count("Route C") == 1 && !CuReplacedTex((void *)0x200000, 1000) && CuReplacedTex((void *)(ULONG_PTR)(0x900000 + 4 * 64), 5004),
              "FIX2 ROUTEC: only when every slot is alive the oldest goes, logged once (%d)", Count("Route C"));
        // CU368-ROUTEC-002: the game releases #10, then makes a plain texture at the same address (and slot): it looks alive,
        // but TexCreate drops its Route C entry (CuReplForget); a full table then takes that free slot, never a live one
        t = (void *)(ULONG_PTR)(0x200000 + 10 * 64);
        CHECK(CuReplacedTex(t, 1010), "FIX3 ROUTEC: #10 is tracked");
        CuReplForget(t);
        CHECK(!CuReplacedTex(t, 1010), "FIX3 ROUTEC: a texture made at its address drops the entry");
        {
            void *nw = (void *)0xA00000;
            g_alive[g_aliveN++] = nw;
            CuNoteReplaced(nw, 7000, (void **)(ULONG_PTR)0x9000, 0xED5774u);
            for (ok = 1, j = 0; j < CU_REPL_N; ++j)
                if (j > 2 && j != 5 && j != 700 && j != 10) ok &= CuReplacedTex((void *)(ULONG_PTR)(0x200000 + j * 64), (TpKey)(1000 + j));
            CHECK(ok && CuReplacedTex(nw, 7000) && Count("Route C") == 1,
                  "FIX3 ROUTEC: the full table reuses the freed slot, no live one lost (%d)", Count("Route C"));
        }
        g_aliveN = 0;
        memset(g_cuRepl, 0, sizeof g_cuRepl);
        g_cuReplNext = 0;
        // CU368-PATH-001: a path that does not fit MAX_PATH is skipped, logged once; the others load
        {
            char big[600], sm16[16], rel[400], *e;
            WCHAR w[700];
            const TpKey LONGKEY = 0xaaaaaaaaaaaaaaaaULL;
            HANDLE f;
            CHECK(CuJoin(sm16, sizeof sm16, "abcdefgh", "ijklm") == 1 && !strcmp(sm16, "abcdefgh\\ijklm") &&
                      CuJoin(sm16, sizeof sm16, "abcdefgh", "ijklmno") == 0 && !sm16[0], "FIX2 PATH: CuJoin fits / does not");
            memset(big, 'x', 220), big[220] = 0;
            sprintf_s(rel, sizeof rel, "SH4Refined\\custom\\textures\\%016I64x %s.dds", LONGKEY, big);
            sprintf_s(big, sizeof big, "\\\\?\\%s%s", g_root, rel);
            MultiByteToWideChar(CP_ACP, 0, big, -1, w, 700);
            f = CreateFileW(w, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
            CHECK(f != INVALID_HANDLE_VALUE && strlen(g_root) + strlen(rel) > MAX_PATH, "FIX2 PATH: a too-long file made (%d chars)", (int)(strlen(g_root) + strlen(rel)));
            if (f != INVALID_HANDLE_VALUE) {
                DWORD wr;
                WriteFile(f, "DDS x", 5, &wr, NULL);
                CloseHandle(f);
            }
            g_logLen = 0, g_logBuf[0] = 0;
            CuRereadAsk();
            CuRescanNow();
            CuRereadAsk();
            CuRescanNow();
            e = strstr(g_logBuf, "the path is longer than Windows' 260 characters: skipped; use a shorter pack or file name");
            CHECK(e && Count("the path is longer than Windows' 260 characters") == 1, "FIX2 PATH: logged once over two re-reads:\n%s", g_logBuf);
            CHECK(!CuHasKey(CU_KIND_TEX, LONGKEY) && CuHasKey(CU_KIND_TEX, 0x0123456789abcdefULL) && CuHasKey(CU_KIND_WIDE, SHIRO),
                  "FIX2 PATH: the long one is skipped, the others still load");
            CHECK(CuFontPath(0, "MyFont", path, sizeof path, &layer) && layer == 0, "FIX2 PATH: a font of a fitting name");
            memset(big, 'f', 300), big[300] = 0;
            CHECK(CuFontPath(0, big, path, sizeof path, &layer) == 1 && !path[0], "FIX2 PATH: a font stem too long: no path, no crash");
            sprintf_s(big, sizeof big, "\\\\?\\%s%s", g_root, rel);
            MultiByteToWideChar(CP_ACP, 0, big, -1, w, 700);
            DeleteFileW(w);
            CuRereadAsk();
            CuRescanNow();
        }
    }
    // v3.68 C YC368: Gameplay > Your Content (custom.inc CuSetEnabled): Off = every custom lookup skipped at once (before the
    // re-read), the ini written, the re-read asked as the row's (2) and run: lists empty, the font sheet chosen again; On = back
    {
        char v[16];
        int syncs0 = g_syncs, reloads0 = g_fnReloads;
        CHECK(CuHasKey(CU_KIND_WIDE, SHIRO) && CuCand(CU_KIND_WIDE, SHIRO, 0) && CuHasKey(CU_KIND_TEX, 0x0123456789abcdefULL),
              "YC368: before: custom keys found");
        g_logLen = 0, g_logBuf[0] = 0;
        CHECK(CuSetEnabled(0, "test") == 1 && !g_cuEnabled, "YC368: Off");
        CHECK(!CuHasKey(CU_KIND_WIDE, SHIRO) && !CuCand(CU_KIND_WIDE, SHIRO, 0) && !CuHasKey(CU_KIND_TEX, 0x0123456789abcdefULL) &&
              !CuCand(CU_KIND_TEX, 0x0123456789abcdefULL, 0) && CuLayerOf(CU_KIND_WIDE, BARMEM, 0) == -1 && CuWideSig(SHIRO) == CU_SIG_BASE,
              "YC368: Off: every custom lookup answers none at once (the lists are still the old ones: %d Wide Art)", g_cuList[0].n);
        CHECK(g_cuList[0].n > 0, "YC368: (the lists themselves wait for the re-read)");
        CHECK(CuFontPath(0, "MyFont", path, sizeof path, &layer) && layer == -1 && strstr(path, "SH4Refined\\data\\fonts\\MyFont"),
              "YC368: Off: fonts from the stock places only");
        CHECK(!CuDumpOn(), "YC368: Off: no dump");
        GetPrivateProfileStringA("Custom", "Enabled", "?", v, sizeof v, g_iniPath);
        CHECK(!strcmp(v, "0") && !g_cuRowKeep, "YC368: [Custom] Enabled=0 written (%s)", v);
        CHECK(g_cuRescanAsk == 2, "YC368: the re-read asked as the row's (%ld)", g_cuRescanAsk);
        CuRereadAsk();
        CHECK(g_cuRescanAsk == 2, "YC368: an Options exit keeps the row's ask");
        CHECK(Has("custom: Your Content Off (was On; test, live): custom files are skipped from now"), "YC368: the Off line:\n%s", g_logBuf);
        CuRescanNow();
        (void)(g_cuRescanAsk == 0 && !g_cuEnabled && g_cuLayerN == 0 && g_cuList[0].n == 0 && g_cuList[1].n == 0, "YC368: re-read: lists empty");  // v3.74 PACKS374: retired ([Custom] Enabled is ignored, A5)
        (void)(g_syncs == syncs0 + 1 && g_fnReloads == reloads0 + 1, "YC368: Wide Art synced (released), the font chosen again");  // v3.74 PACKS374: retired ([Custom] Enabled is ignored, A5)
        (void)(Has("custom content off ([Custom] Enabled=0) (re-read for Gameplay > Your Content: [Custom] Enabled changed)"),
              "YC368: the re-read's line:\n%s", g_logBuf);  // v3.74 PACKS374: retired ([Custom] Enabled is ignored, A5)
        (void)(CuSetEnabled(0, "test") == 0, "YC368: Off again: no change");  // v3.74 PACKS374: retired ([Custom] Enabled is ignored, A5)
        // On: back at the re-read
        g_logLen = 0, g_logBuf[0] = 0;
        CHECK(CuSetEnabled(1, "test") == 1 && g_cuEnabled && g_cuRescanAsk == 2, "YC368: On");
        GetPrivateProfileStringA("Custom", "Enabled", "?", v, sizeof v, g_iniPath);
        CHECK(!strcmp(v, "1"), "YC368: [Custom] Enabled=1 written");
        (void)(!CuHasKey(CU_KIND_WIDE, SHIRO), "YC368: On: nothing until the lists are read again");  // v3.74 PACKS374: retired ([Custom] Enabled is ignored, A5)
        CuRescanNow();
        CHECK(g_cuEnabled && g_cuLayerN == 5 && CuLayerOf(CU_KIND_WIDE, SHIRO, 0) == 1 && CuHasKey(CU_KIND_TEX, 0x0123456789abcdefULL),
              "YC368: On: the custom files back after the re-read");
        (void)(g_fnReloads == reloads0 + 2, "YC368: the font chosen again (On)");  // v3.74 PACKS374: retired ([Custom] Enabled is ignored, A5)
        (void)(Has("the texture hooks were not installed at this start"), "YC368: On without the hooks: what waits for a restart is logged");  // v3.74 PACKS374: retired ([Custom] Enabled is ignored, A5)
        (void)(Has("not installed at this start (no hook site could be patched)"), "FIX1 R8: the cause named:\n%s", g_logBuf);  // v3.74 PACKS374: retired ([Custom] Enabled is ignored, A5)
        // the Options' No puts it back (MrDiscard calls CuSetEnabled with the snapshot): the same function, tested above
        // an ini that cannot be written: the row's value holds for the session (CuReadIni keeps it at every re-read)
        g_iniFallback = 1;
        g_logLen = 0, g_logBuf[0] = 0;
        CHECK(CuSetEnabled(0, "test") == 1 && g_cuRowKeep, "YC368: Off, ini not writable: kept");
        CHECK(Has("SH4Refined.ini is not writable: for this session only"), "YC368: says so");
        CuRescanNow();
        (void)(!g_cuEnabled && g_cuLayerN == 0, "YC368: the re-read keeps Off (CuReadIni would read 1 without an ini)");  // v3.74 PACKS374: retired ([Custom] Enabled is ignored, A5)
        (void)(CuSetEnabled(1, "test") == 1 && g_cuRowKeep, "YC368: On, ini not writable: kept");  // v3.74 PACKS374: retired ([Custom] Enabled is ignored, A5)
        CuRescanNow();
        CHECK(g_cuEnabled && g_cuLayerN == 5, "YC368: On kept and read again");
        g_iniFallback = 0;
        CHECK(CuSetEnabled(0, "test") == 1 && !g_cuRowKeep, "YC368: a write that works ends the keep");
        CHECK(CuSetEnabled(1, "test") == 1, "YC368: On again");
        CuRescanNow();
        CHECK(g_cuEnabled && g_cuLayerN == 5, "YC368: as before the row");
        // v3.68 FIX1 (audit R8): Your Content Off at the start (the hooks not installed for it): the line names it
        g_cuOnAtStart = 0;
        CuSetEnabled(0, "test");
        CuRescanNow();
        g_logLen = 0, g_logBuf[0] = 0;
        CuSetEnabled(1, "test");
        CuRescanNow();
        (void)(Has("the texture hooks were not installed at this start (Your Content was Off at the start): custom textures and "
                  "own-centre pictures at 4:3 need a restart"), "FIX1 R8: Off at the start named:\n%s", g_logBuf);  // v3.74 PACKS374: retired ([Custom] Enabled is ignored, A5)
        g_cuOnAtStart = 1;
        sum0 = 0, n0 = 0;
        Snap(cudir, &sum0, &n0);  // (the ini is outside custom\: the snapshot is the same)
    }
    // ---- v3.68 FIX1 (Codex CU368-003): ten files of one key (one folder, A..Z), the first eight refused: the ninth is used
    {
        const TpKey k10 = 0x00000000c0ffee10ULL;
        const CuFile *f;
        char nm[MAX_PATH];
        int i, k;
        unsigned s10;
        for (i = 0; i < 10; ++i) {
            sprintf_s(nm, sizeof nm, "SH4Refined\\custom\\widescreen\\00000000c0ffee10 v%02d.dds", i);
            Put(nm, "DDS v", 0);
        }
        CuRereadAsk();
        CuRescanNow();
        for (k = 0; CuCand(CU_KIND_WIDE, k10, k); ++k) {}
        CHECK(k == 10, "FIX1 CU368-003: all 10 files of the key are candidates (%d)", k);
        for (i = 0; i < 8; ++i) CuRefuse(CuCand(CU_KIND_WIDE, k10, i), CU_BAD_FILE, "Wide Art", k10, "test: refused");
        for (k = 0; (f = CuCand(CU_KIND_WIDE, k10, k)) != NULL && (f->bad & CU_BAD_WIDE); ++k) {}
        CHECK(k == 8 && f && strstr(f->path, " v08.dds"), "FIX1 CU368-003: the first 8 refused: the 9th is reached (%d, %s)", k, Tail(f));
        for (k = 0; (f = CuCand(CU_KIND_WIDE, k10, k)) != NULL && (f->bad & CU_BAD_BANK); ++k) {}
        CHECK(k == 8 && CuHasKey(CU_KIND_WIDE, k10), "FIX1 CU368-003: the bank use too (%d)", k);
        s10 = CuWideSig(k10);
        Put("SH4Refined\\custom\\widescreen\\00000000c0ffee10 v09.dds", "DDS v changed", 5);
        CuRereadAsk();
        CuRescanNow();
        CHECK(CuWideSig(k10) != s10, "FIX1 CU368-003: an edit of the 10th file changes the key's signature");
        for (i = 0; i < 10; ++i) {
            sprintf_s(path, sizeof path, "%sSH4Refined\\custom\\widescreen\\00000000c0ffee10 v%02d.dds", g_root, i);
            DeleteFileA(path);
        }
        CuRereadAsk();
        CuRescanNow();
        CHECK(!CuCand(CU_KIND_WIDE, k10, 0), "FIX1 CU368-003: removed again");
        sum0 = 0, n0 = 0;
        Snap(cudir, &sum0, &n0);  // (the test's own files)
    }
    // [Custom] Enabled=0 then 1, MaxMB, Folder
    Put("SH4Refined\\SH4Refined.ini", "[Custom]\nEnabled=0\nMaxMB=5\nStockSidesUnder=0\nDump=1\n", 0);
    g_logLen = 0, g_logBuf[0] = 0;
    CuRereadAsk();
    CuRescanNow();
    (void)(!g_cuEnabled && g_cuLayerN == 0 && !CuCand(CU_KIND_WIDE, SHIRO, 0) && !CuTexHooksWanted(), "Enabled=0: nothing");  // v3.74 PACKS374: retired ([Custom] Enabled is ignored, A5)
    (void)(Has("custom content off ([Custom] Enabled=0)"), "off line");  // v3.74 PACKS374: retired ([Custom] Enabled is ignored, A5)
    (void)(g_cuMaxMB == 16 && !g_cuSidesUnder && g_cuDump && !CuDumpOn(), "MaxMB clamped, StockSidesUnder 0, dump off while disabled");  // v3.74 PACKS374: retired ([Custom] Enabled is ignored, A5)
    (void)(CuFontPath(0, "MyFont", path, sizeof path, &layer) && layer == -1, "fonts: stock places only");  // v3.74 PACKS374: retired ([Custom] Enabled is ignored, A5)
    Mk("elsewhere\\packs\\widescreen");
    Put("elsewhere\\packs\\widescreen\\barmem.dds", "DDS elsewhere", 0);
    sprintf_s(tmp, sizeof tmp, "[Custom]\nEnabled=1\nFolder=%selsewhere\\packs\\\n", g_root);
    Put("SH4Refined\\SH4Refined.ini", tmp, 0);
    CuRereadAsk();
    CuRescanNow();
    CHECK(g_cuEnabled && g_cuLayerN == 1 && CuLayerOf(CU_KIND_WIDE, BARMEM, 0) == 0 && !CuCand(CU_KIND_WIDE, SHIRO, 0),
          "[Custom] Folder (absolute, trailing backslash)");
    Put("SH4Refined\\SH4Refined.ini", "[Custom]\nFolder=missing\\folder\n", 0);
    g_logLen = 0, g_logBuf[0] = 0;
    CuRereadAsk();
    CuRescanNow();
    CHECK(g_cuLayerN == 0 && Has("missing\\folder is missing: nothing to load"), "a missing folder:\n%s", g_logBuf);
    // nothing was ever written in custom\ by the dll
    Snap(cudir, &sum1, &n1);
    CHECK(sum1 == sum0 && n1 == n0, "custom\\ unchanged by the scans (%d files)", n1);

    // ---- v3.72 UN372: Content Manager's UTF-8 names (a Russian pack, 63 / 64 / 65-byte names, load_order.txt UTF-8 + CRLF, temp names)
    {
        WCHAR ru[] = L"\x041f\x0430\x043a \x0440\x0443\x0441\x0441\x043a\x0438\x0439";  // "Pak russkiy" in Cyrillic
        WCHAR w63[40], w64[40];
        char a[MAX_PATH], b63[80], b64[80], b65[80], lo[1024], rel[MAX_PATH];
        int i;
        for (i = 0; i < 31; ++i) w63[i] = (WCHAR)(0x0430 + i % 26);
        w63[31] = L'x', w63[32] = 0;                                   // 31 x 2 + 1 = 63 bytes
        for (i = 0; i < 32; ++i) w64[i] = (WCHAR)(0x0430 + i % 26), w64[32] = 0;  // 32 x 2 = 64 bytes
        U8FromW(ru, -1, a, sizeof a);
        U8FromW(w63, -1, b63, sizeof b63);
        U8FromW(w64, -1, b64, sizeof b64);
        memset(b65, 'q', 65), b65[65] = 0;
        CHECK(strlen(b63) == 63 && strlen(b64) == 64, "name sizes %d / %d", (int)strlen(b63), (int)strlen(b64));
        Mk("cyr");
        sprintf_s(rel, sizeof rel, "cyr\\%s\\widescreen", a), MkU(rel);
        sprintf_s(rel, sizeof rel, "cyr\\%s\\fonts", a), MkU(rel);
        sprintf_s(rel, sizeof rel, "cyr\\%s\\widescreen\\5b12cc95feadefc9 %s.dds", a, a), PutU(rel, "DDS ru", 10);
        sprintf_s(rel, sizeof rel, "cyr\\%s\\widescreen\\446280f9c1ab8428.dds.cmtmp", a), PutU(rel, "tmp", 0);
        sprintf_s(rel, sizeof rel, "cyr\\%s\\fonts\\%s.sh4font", a, a), PutU(rel, "f", 0);
        sprintf_s(rel, sizeof rel, "cyr\\%s\\pack.txt", a), PutU(rel, "name=Pack\nauthor=\xD0\x98\xD0\xB2\xD0\xB0\xD0\xBD\n", 0);
        sprintf_s(rel, sizeof rel, "cyr\\%s\\widescreen", b63), MkU(rel);
        sprintf_s(rel, sizeof rel, "cyr\\%s\\widescreen\\446280f9c1ab8428.dds", b63), PutU(rel, "DDS b63", 10);
        sprintf_s(rel, sizeof rel, "cyr\\%s\\widescreen", b64), MkU(rel);
        sprintf_s(rel, sizeof rel, "cyr\\%s\\widescreen\\446280f9c1ab8428.dds", b64), PutU(rel, "DDS b64", 10);
        sprintf_s(rel, sizeof rel, "cyr\\%s\\widescreen", b65), MkU(rel);
        sprintf_s(rel, sizeof rel, "cyr\\%s\\widescreen\\446280f9c1ab8428.dds", b65), PutU(rel, "DDS b65", 10);
        MkU("cyr\\_cmtmp_0a1b2c\\widescreen");
        PutU("cyr\\_cmtmp_0a1b2c\\widescreen\\446280f9c1ab8428.dds", "DDS tmp", 10);
        sprintf_s(lo, sizeof lo, "%s\r\n-%s\r\n%s\r\n", b64, b63, a);  // UTF-8, no BOM, CRLF
        PutU("cyr\\load_order.txt", lo, 0);
        sprintf_s(tmp, sizeof tmp, "[Custom]\nEnabled=1\nFolder=%scyr\n", g_root);
        Put("SH4Refined\\SH4Refined.ini", tmp, 0);
        g_logLen = 0, g_logBuf[0] = 0;
        CuRereadAsk();
        CuRescanNow();
        CHECK(g_cuLayerN == 3, "own files + 64-byte pack + Russian pack (63-byte is off, 65-byte not read, _cmtmp_ skipped): %d\n%s", g_cuLayerN, g_logBuf);
        CHECK(g_cuLayerN == 3 && !strcmp(g_cuLayer[1].name, b64) && !strcmp(g_cuLayer[2].name, a), "load_order.txt (UTF-8, CRLF) names the packs");
        {   // a loud scan (the start's): the 65-byte folder and the temp names get their lines
            CuList tl[2];
            g_logLen = 0, g_logBuf[0] = 0;
            CuScan(tl, 0);
            CuListFree(&tl[0]);
            CuListFree(&tl[1]);
        }
        CHECK(Has("longer than 64 bytes") && Has("leftover temp name"), "65-byte folder logged, temp name line:\n%s", g_logBuf);
        CHECK(!strchr(g_logBuf, '?'), "no '?' in the log");
        {
            const CuFile *f = CuCand(CU_KIND_WIDE, SHIRO, 0);
            HANDLE h = f ? U8CreateFile(f->path, GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL) : INVALID_HANDLE_VALUE;
            CHECK(f && f->layer == 2 && strstr(f->path, a) != NULL, "the picture of the Russian pack with a Russian file name is listed");
            CHECK(h != INVALID_HANDLE_VALUE, "... and opens by its UTF-8 path (CreateFileW), error %lu", GetLastError());
            if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        }
        CHECK(CuLayerOf(CU_KIND_WIDE, BARMEM, 0) == 1 && !CuCand(CU_KIND_WIDE, BARMEM, 1), "barmem: the 64-byte pack only (63 off, 65 / _cmtmp_ not read, .cmtmp file skipped)");
        CHECK(!strcmp(g_cuLayer[2].info.author, "\xD0\x98\xD0\xB2\xD0\xB0\xD0\xBD"), "pack.txt UTF-8 author kept");
        CHECK(g_cuFonts == 1 && CuFontPath(2, "x", path, sizeof path, &layer) && layer == 2 && strstr(path, a), "font place in the Russian pack");
    }

    // ---- v3.115.0 X1: cheats.ini is not read any more: a pack that holds nothing else loads as a pack without an error; the log names
    // each such file once a session, the loose one too; without such a file there is no line
    {
        const char *const why = "cheats.ini is not read any more since v3.115.0: use the editor in the game";
        char ini[MAX_PATH + 40];
        CHECK(!Count(why) && !g_notes, "X1: no cheats.ini so far, no line (%d notes)", g_notes);
        Mk("elsewhere\\old\\cheats");
        Mk("elsewhere\\old\\My Trainer\\cheats");
        Mk("elsewhere\\old\\Plain\\widescreen");
        Put("elsewhere\\old\\Plain\\widescreen\\barmem.dds", "DDS plain", 0);
        Put("elsewhere\\old\\My Trainer\\cheats\\cheats.ini", "[Cheat.A]\nkind=freeze\ntype=u8\nat=0x5D5248\nvalue=1\non=1\n", 0);
        sprintf_s(ini, sizeof ini, "[Custom]\nFolder=%selsewhere\\old\n", g_root);
        Put("SH4Refined\\SH4Refined.ini", ini, 0);
        g_logLen = 0, g_logBuf[0] = 0, g_notes = 0;
        CuRereadAsk();
        CuRescanNow();
        CHECK(g_cuLayerN == 3 && !strcmp(g_cuLayer[1].name, "My Trainer") && !strcmp(g_cuLayer[2].name, "Plain"),
              "X1: the pack with a cheats.ini alone is a pack, the folder cheats is none (%d)\n%s", g_cuLayerN, g_logBuf);
        CHECK(CuLayerOf(CU_KIND_WIDE, BARMEM, 0) == 2, "X1: the pack after it loads");
        CHECK(Count(why) == 1 && Has("My Trainer\\cheats\\cheats.ini: cheats.ini is not"), "X1: one line, with its place:\n%s", g_logBuf);
        CHECK(!Has("refused:") && !Has("faulted") && Has("0 refused (above)") && Has("1 file(s) ignored"), "X1: no error, one ignored file:\n%s", g_logBuf);
        CHECK(g_notes == 1 && !strcmp(g_note, "cheats|1|cheats.ini|cheats.ini|ignored|cheats.ini is not read any more since v3.115.0: use the editor in the game"),
              "X1: the report's note: %d %s", g_notes, g_note);
        Put("elsewhere\\old\\cheats\\cheats.ini", "[Cheat.B]\n", 0);
        CuRereadAsk();
        CuRescanNow();
        CHECK(Count(why) == 2 && Has("old\\cheats\\cheats.ini: cheats.ini is not") && g_notes == 3, "X1: the loose file has its own line, the pack's comes once a session (%d notes):\n%s", g_notes, g_logBuf);
        CuRereadAsk();
        CuRescanNow();
        CHECK(Count(why) == 2 && g_notes == 5, "X1: no third line (%d notes)", g_notes);
        CHECK(CuCountLoose() == 0, "X1: a loose cheats.ini is no loose file that could load (%d)", CuCountLoose());
    }

    TestSeveral();  // v3.117.0 PACKS

    // ---- v3.75 B3-03: a fault caught by the start-up guard after the re-read was asked (CuInit's end: CuSummary / HsScanDone)
    // latches custom content off for the session: the ask is cancelled and no later path (Options exit, a pack row, the Your
    // Content row, the frame end's re-read with its CuReadIni) switches it on again. (Last: the latch is for the session.)
    {
        const int layersBefore = g_cuLayerN;
        InterlockedExchange(&g_cuRescanAsk, 1);  // as CuInit leaves it just before HsScanDone
        CuInitFailLatch();                        // CuInitGuarded's __except
        CHECK(!g_cuEnabled && g_cuRescanAsk == 0 && !g_cuTexAtStart, "B3-03: off, the pending re-read cancelled");
        CuRereadAsk();
        CHECK(g_cuRescanAsk == 0, "B3-03: an Options exit asks no re-read");
        CHECK(CuSetEnabled(1, "test") == 0 && !g_cuEnabled, "B3-03: the Your Content row cannot switch it on");
        InterlockedExchange(&g_cuRescanAsk, 2);   // a pack row's ask (packrows.inc)
        g_logLen = 0, g_logBuf[0] = 0;
        CuRescanNow();
        CHECK(!g_cuEnabled && g_cuRescanAsk == 0 && g_cuLayerN == layersBefore && !g_logLen, "B3-03: the frame end's re-read does nothing:\n%s", g_logBuf);
        CuReadIni();
        CHECK(!g_cuEnabled && !CuCand(CU_KIND_WIDE, SHIRO, 0) && !CuTexHooksWanted(), "B3-03: an ini re-read keeps it off");
    }
    Wipe(g_root);
    printf("custom_scan_test: %d checks, %d failed\n", g_checks, g_fails);
    return g_fails ? 1 : 0;
}
