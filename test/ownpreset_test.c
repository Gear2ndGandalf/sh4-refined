// v3.103.0 CH: the player's own five presets, run with the REAL presets.inc + ownpreset.inc + dtstore.inc on a real ini and real files in a
// folder of the test's own: "save, load Vanilla (every built-in one), load My Preset 1" gives back every key's text; a save or a load that
// fails changes nothing; broken files; the kept name; the lines. Stubs: the reread of [Gameplay] and of the share lists (the ini is the truth).
// Build and run: test\build_ownpreset_test.cmd.
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>
static int g_fail, g_n, g_quiet;
#define CHECK(c) do { ++g_n; if (!(c)) { ++g_fail; if (g_fail < 50) printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
// the ini writes, one of which can be made to fail (g_failAt = its number from now, 0 = none; g_failAll = every one from there)
static int g_failAt, g_writes, g_failAll;
static int Refuse(void) { ++g_writes; if (g_failAt && (g_writes == g_failAt || (g_failAll && g_writes > g_failAt))) { SetLastError(ERROR_ACCESS_DENIED); return 1; } return 0; }
static BOOL TWs(const char *s, const char *k, const char *v, const char *f) { return Refuse() ? FALSE : (WritePrivateProfileStringA)(s, k, v, f); }
static BOOL TWx(const char *s, const char *v, const char *f) { return Refuse() ? FALSE : (WritePrivateProfileSectionA)(s, v, f); }
#undef WritePrivateProfileStringA
#undef WritePrivateProfileSectionA
#define WritePrivateProfileStringA(a, b, c, d) TWs(a, b, c, d)
#define WritePrivateProfileSectionA(a, b, c) TWx(a, b, c)
#include "../src/chances_sim.h"
#include "../src/wtstore_sim.h"
#include "../src/ownpath_sim.h"
#define OWN_DIR "SH4Refined"
#define WTP_TILT 0x08u
static char g_dir[MAX_PATH], g_dirU[MAX_PATH], g_iniPath[MAX_PATH], g_cuDir[MAX_PATH], g_cuActive[65], g_log[1 << 20];
static char g_cuOn[31][65];  // v3.117.0 PACKS
static int g_cuOnN, g_cuPackKeySet = 1;
static int g_iniFallback, g_snapOn, g_cuInitDone, g_snapShine;
static LONG g_sparkleOn;
static FILETIME g_gpIniTime, g_spIniTime;
static CRITICAL_SECTION g_cs;
static void GpLock(void) { EnterCriticalSection(&g_cs); }
static void GpUnlock(void) { LeaveCriticalSection(&g_cs); }
static void Log(const char *f, ...) { char b[700]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); if (strlen(g_log) + strlen(b) + 2 < sizeof g_log) strcat(g_log, b), strcat(g_log, "\n"); }
#define LogV Log
static void LogAnomaly(const char *w, const char *f, ...) { (void)w; (void)f; }
static unsigned g_wtS[WT_LISTS][WT_N_MAX];
static int g_wtTilt = 1;  // v3.119.0 PRE
static int g_wtDirty[WT_LISTS], g_wtUnsaved[WT_LISTS];
static int WtSupplyShares(unsigned *s) { memcpy(s, g_wtS[WT_SUPPLY], sizeof(unsigned) * WT_N_SUPPLY); return WTP_TILT; }
static void WtCopy(int l, unsigned *s) { memcpy(s, g_wtS[l], sizeof g_wtS[l]); }  // v3.106.0 CHP: (dtstore.inc DtResetItemOn)
#include "../src/dtstore.inc"
static void WtRead(void)  // the share lists as the game reads them
{
    static char sect[8192];
    int l;
    for (l = 0; l < WT_LISTS; ++l) {
        WtParseInfo wi;
        const DWORD n = GetPrivateProfileSectionA(kWtSect[l], sect, sizeof sect, g_iniPath);
        memset(&wi, 0, sizeof wi);
        memcpy(g_wtS[l], WtDefaults(l), sizeof(unsigned) * WtListN(l));
        if (n) WtParse(l, sect, n, g_wtS[l], &wi);
    }
}
static void WtFlush(int force)
{
    int l;
    for (l = 0; l < WT_LISTS; ++l)
        if (g_wtDirty[l]) {
            char b[4096];
            const unsigned n = WtSectBuild(l, g_wtS[l], 1, 0, b, sizeof b);
            g_wtDirty[l] = 0;
            g_wtUnsaved[l] = !(n && WritePrivateProfileSectionA(kWtSect[l], b, g_iniPath));
        }
    DtFlush(force);
}
static void GpIniReread(void) { int l, d = 0; for (l = 0; l < WT_LISTS; ++l) d |= g_wtDirty[l]; if (!d) WtRead(); GpLock(); DtIniReread(); GpUnlock(); }
static void SpReadIni(void) {}
static void OwnNoteOld(int id) { (void)id; }
#include "../src/u8path.inc"
static const char *CuRel(const char *p) { const size_t n = strlen(g_dir); return !_strnicmp(p, g_dir, n) ? p + n : p; }
static int CuJoin(char *out, size_t cap, const char *a, const char *b) { return _snprintf_s(out, cap, _TRUNCATE, "%s\\%s", a, b) > 0; }
static int CuReadRaw(const char *path, char *buf, DWORD cap, DWORD *len)  // custom.inc's
{
    HANDLE f = U8CreateFile(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL);
    DWORD size, got = 0;
    *len = 0, buf[0] = 0;
    if (f == INVALID_HANDLE_VALUE) return GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_PATH_NOT_FOUND ? 0 : -2;
    size = GetFileSize(f, NULL);
    if (size >= cap) { CloseHandle(f); return -1; }
    if (size && (!ReadFile(f, buf, size, &got, NULL) || got != size)) { CloseHandle(f); return -2; }
    CloseHandle(f);
    buf[got] = 0, *len = got;
    return 1;
}
static int CuReadText(const char *path, char *out, DWORD cap) { DWORD n; return CuReadRaw(path, out, cap, &n) == 1; }
#include "../src/packs_sim.h"
#include "../src/presets.inc"

// ---------------------------------------------------------------- helpers
static char g_all[2][400000];
static int CmpStr(const void *a, const void *b) { return strcmp(*(const char *const *)a, *(const char *const *)b); }
static void Dump(char *out)  // the whole ini, "[sect] key=value" sorted: a section with no key counts as absent
{
    static char names[4096], sect[65536], pool[400000];
    static char *line[6000];
    int n = 0, i;
    size_t pp = 0;
    const char *s, *k;
    out[0] = 0;
    GetPrivateProfileSectionNamesA(names, sizeof names, g_iniPath);
    for (s = names; *s; s += strlen(s) + 1) {
        const DWORD l = GetPrivateProfileSectionA(s, sect, sizeof sect, g_iniPath);
        for (k = sect; l && *k; k += strlen(k) + 1) {
            if (*k == ';') continue;
            line[n++] = pool + pp;
            pp += (size_t)sprintf(pool + pp, "[%s] %s", s, k) + 1;
        }
    }
    qsort(line, (size_t)n, sizeof line[0], CmpStr);
    for (i = 0, pp = 0; i < n; ++i) pp += (size_t)sprintf(out + pp, "%s\n", line[i]);
}
static int Same(void)  // the two dumps; says the first different line
{
    const char *a = g_all[0], *b = g_all[1];
    size_t i;
    if (!strcmp(a, b)) return 1;
    for (i = 0; a[i] && a[i] == b[i]; ++i) {}
    while (i && a[i - 1] != '\n') --i;
    if (!g_quiet) printf("   first difference:\n    was %.70s\n    now %.70s\n", a + i, b + i);
    return 0;
}
static void Put(const char *s, const char *k, const char *v) { (WritePrivateProfileStringA)(s, k, v, g_iniPath); }
static void Reread(void) { WtRead(); DtReadIni(); }
static void Path(int slot, char *p) { OpsPath(slot, p, MAX_PATH, 0); }
static void PutFile(const char *p, const void *d, size_t n) { FILE *f = fopen(p, "wb"); CHECK(f != NULL); if (f) fwrite(d, 1, n, f), fclose(f); }
static size_t GetFile(const char *p, char *b, size_t cap) { FILE *f = fopen(p, "rb"); size_t n = 0; if (f) n = fread(b, 1, cap - 1, f), fclose(f); b[n] = 0; return n; }
static void FreshIni(void) { DeleteFileA(g_iniPath); g_failAt = g_failAll = 0; memset(g_wtDirty, 0, sizeof g_wtDirty); memset(g_wtUnsaved, 0, sizeof g_wtUnsaved); }
static unsigned g_r = 20261228u;
static unsigned Rnd(void) { g_r = g_r * 1664525u + 1013904223u; return g_r >> 8; }
static void RandomIni(int odd)  // a player's ini: every key of the scope set, own rarities and Fine Tune cells, things beside them
{
    static const char *const kW[OPS_WORDS][4] = { { "Off", "Rare", "Abundant", "Very Rare" }, { "Off", "x2", "x3", "x4" }, { "Off", "By Room", "By World", "Off" },
        { "Off", "Monsters", "Victims", "Monsters + Victims" }, { "Forgetful", "Normal", "Relentless", "Normal" }, { "Off", "Same World", "All Worlds", "Off" },
        { "Off", "On", "On", "Off" }, { "Off", "Same World", "All Worlds", "Off" }, { "Off", "On", "Off", "On" }, { "Off", "By World", "By Room", "Off" },
        { "Off", "On", "Off", "On" }, { "Off", "Safe", "Off", "Safe" }, { "0", "1", "0", "1" } };
    int i, l, r;
    char v[96];
    FreshIni();
    for (i = 0; i < OPS_WORDS; ++i) {
        strcpy(v, kW[i][Rnd() % 4]);
        if (odd && Rnd() % 3 == 0) CharLowerA(v);
        Put(kOpsWord[i][0], kOpsWord[i][1], v);
    }
    for (l = 0; l < WT_LISTS; ++l) {
        unsigned long long w[WT_N_MAX];
        unsigned s[WT_N_MAX];
        for (i = 0; i < WtListN(l); ++i) w[i] = Rnd() % 5 ? 1 + Rnd() % 900 : 0;
        WtApportion64(WT_TOTAL, w, WtListN(l), s);
        for (i = 0; i < WtListN(l); ++i) {
            WtFormatValue(s[i], v, sizeof v);
            if (odd && strchr(v, '.') && Rnd() % 4 == 0 && strlen(v) - (strchr(v, '.') - v) < 3) strcat(v, "0");
            Put(kWtSect[l], WtKey(l, i), v);
        }
    }
    for (r = 0; r < DT_ROWS; ++r) {
        unsigned n[5];
        for (i = 0; i < 5; ++i) n[i] = (Rnd() % 400) * 50u;
        if (r >= DT_ROWS_PAGE && Rnd() % 2) continue;  // the ini-only rows: there or not
        DtFormatRow(n, v, sizeof v);
        if (odd && Rnd() % 4 == 0) strcpy(v, "11.450, 0.50, 0.050, 0, 0");
        Put("DropTable", DtRowKey(r), v);
    }
    for (i = 0; i < WT_N_ITEMS; ++i)
        if (Rnd() % 3 == 0) {
            const int g = (int)(Rnd() % (unsigned)CnRarCount(i));
            if (g != kWtItems[i].drop) Put("DropRarity", WtKey(WT_ITEMS, i), kDtRarWord[g]);
        }
    for (i = 0; i < 25; ++i) {
        sprintf(v, "%s.%s", DtRowKey((int)(Rnd() % DT_ROWS_PAGE)), DtItemKey((int)(Rnd() % DT_CELLS)));
        { char x[24]; DtFormatCell((int)(Rnd() % 900) * 10, x, sizeof x); Put("DropFine", v, x); }
    }
    Put("SupplyWeights", "ClassTilt", "1");
    Put("Randomizer", "Seed", "12345678"), Put("Randomizer", "GraphRarity", "Odds"), Put("Randomizer", "EileenOutfit", "Random");
    Put("ScreenEffects", "Fog", "High"), Put("Gameplay", "MoveSpeed", "x1.25"), Put("Camera", "Enable", "1");
    Reread();
}

// ---------------------------------------------------------------- B: save, load another, load it back
static void TestRound(void)
{
    int trial, k, slot;
    for (trial = 0; trial < 12; ++trial) {
        RandomIni(trial & 1);
        slot = trial % OPS_N;
        Dump(g_all[0]);
        CHECK(OpsSave(slot) == 1);
        Dump(g_all[1]);
        CHECK(Same());                       // a save does not touch the ini
        CHECK(g_ops[slot].state == OPS_OK && (OpsMask() >> slot & 1u));
        for (k = 0; k < CN_PRESET_N; ++k) {
            if (trial > 1 && k != trial % CN_PRESET_N) continue;
            CHECK(PsLoadPreset(k) == 1);
            Dump(g_all[1]);
            g_quiet = 1;
            CHECK(!Same());
            g_quiet = 0;
            CHECK(OpsLoad(slot) == 1);
            Dump(g_all[1]);
            CHECK(Same());                   // every key's text, the rarities, the cells, and nothing beside them moved
        }
        {   // the table: the own preset against the settings in use: nothing would change
            CnSet cur, after;
            int j;
            CnSetDefault(&cur);
            for (j = 0; j < CN_RZ_N; ++j) GetPrivateProfileStringA("Randomizer", kCnRzKey[j], "", cur.rz[j], sizeof cur.rz[j], g_iniPath);
            strcpy(cur.rz[2], "All Worlds");
            CHECK(OpsCheck(g_ops[slot].text, g_ops[slot].len, &g_opsPf) && g_opsPf.exact);
            CnPresetApply(&cur, &g_opsPf, &after);
            GetPrivateProfileStringA("Randomizer", "Enemies", "", cur.rz[2], sizeof cur.rz[2], g_iniPath);
            for (j = 0; j < CN_RZ_N; ++j) CHECK(CnWordEq(after.rz[j], cur.rz[j]));
            CHECK(DtSameData(&after.dt, &g_dtT));
            CHECK(!memcmp(after.sI, g_wtS[WT_ITEMS], sizeof(unsigned) * WT_N_ITEMS) && !memcmp(after.sE, g_wtS[WT_ENEMIES], sizeof(unsigned) * WT_N_ENEMIES) &&
                  !memcmp(after.sS, g_wtS[WT_SUPPLY], sizeof(unsigned) * WT_N_SUPPLY));
        }
    }
}
static void TestExact(void)  // Same World comes back over All Worlds (a built-in preset keeps All Worlds: Nightmare's rule)
{
    char b[64];
    RandomIni(0);
    Put("Randomizer", "Enemies", "Same World");
    CHECK(OpsSave(0) == 1);
    Put("Randomizer", "Enemies", "All Worlds");
    CHECK(PsLoadPreset(9) == 1);
    GetPrivateProfileStringA("Randomizer", "Enemies", "", b, sizeof b, g_iniPath);
    CHECK(!strcmp(b, "All Worlds"));
    CHECK(OpsLoad(0) == 1);
    GetPrivateProfileStringA("Randomizer", "Enemies", "", b, sizeof b, g_iniPath);
    CHECK(!strcmp(b, "Same World"));
}
static void TestMissing(void)  // an ini without the keys (never edited), and one with refused values: what the game made of them is saved
{
    unsigned s0[WT_LISTS][WT_N_MAX];
    DtTable t0;
    char b[64];
    int i;
    FreshIni();
    Put("Camera", "Enable", "1");
    Reread();
    memcpy(s0, g_wtS, sizeof s0), t0 = g_dtT;
    CHECK(OpsSave(1) == 1 && PsLoadPreset(8) == 1);
    CHECK(memcmp(s0, g_wtS, sizeof s0) && !DtSameData(&t0, &g_dtT));
    CHECK(OpsLoad(1) == 1 && !memcmp(s0, g_wtS, sizeof s0) && DtSameData(&t0, &g_dtT));
    for (i = 0; i < OPS_WORDS; ++i) {
        GetPrivateProfileStringA(kOpsWord[i][0], kOpsWord[i][1], "?", b, sizeof b, g_iniPath);
        CHECK(!strcmp(b, kOpsWord[i][2]));
    }
    RandomIni(0);
    Put("RandomizerItems", "Drink", "lots"), Put("DropTable", "Hummer", "a, b"), Put("Gameplay", "EnemyFollow", "Onn"), Put("DropRarity", "Kit", "Shiny");
    Put("RandomizerEnemies", "Hummer", NULL);
    Reread();
    memcpy(s0, g_wtS, sizeof s0), t0 = g_dtT;
    CHECK(OpsSave(1) == 1 && PsLoadPreset(0) == 1 && OpsLoad(1) == 1);
    CHECK(!memcmp(s0, g_wtS, sizeof s0) && DtSameData(&t0, &g_dtT));
}
static void TestWaiting(void)  // edits inside their 500 ms: they are in the save, and a load wins over them
{
    RandomIni(0);
    g_wtS[WT_ITEMS][0] += g_wtS[WT_ITEMS][1], g_wtS[WT_ITEMS][1] = 0, g_wtDirty[WT_ITEMS] = 1;
    {
        const int was = (int)g_dtT.num[0][0], got = DtEditNum(0, 0, was > 5000 ? was - 3000 : was + 3000);
        CHECK(got >= 0 && got != was);
    }
    CHECK(g_dtT.dirty);
    CHECK(OpsSave(2) == 1);
    Dump(g_all[0]);
    {   // both edits are in the ini, and so in the file
        const DtTable t = g_dtT;
        unsigned s0[WT_N_MAX];
        memcpy(s0, g_wtS[WT_ITEMS], sizeof s0);
        Reread();
        CHECK(DtSameData(&t, &g_dtT) && !memcmp(s0, g_wtS[WT_ITEMS], sizeof(unsigned) * WT_N_ITEMS));
    }
    g_wtS[WT_ITEMS][2] += g_wtS[WT_ITEMS][0], g_wtS[WT_ITEMS][0] = 0, g_wtDirty[WT_ITEMS] = 1;
    DtEditNum(0, 0, 3000);
    CHECK(OpsLoad(2) == 1);
    WtFlush(1);
    Dump(g_all[1]);
    CHECK(Same());
}
static void TestLoadFails(void)  // every single write refused once: what was is put back, the old undo record too
{
    char u[MAX_PATH], b0[4000], b1[4000];
    int n, own, total;
    PsUndoPlace(u, sizeof u, 0, 0);
    for (own = 0; own < 2; ++own) {
        RandomIni(0);
        CHECK(OpsSave(0) == 1);
        RandomIni(1);
        CHECK(PsEnsureParent(u));
        PutFile(u, "[PresetUndo]\r\nPreset=x\r\nPack=x\r\nMd5=1\r\n", 39);
        GetFile(u, b0, sizeof b0);
        Dump(g_all[0]);
        for (n = 1, total = 0; n < 400; n += n < 6 ? 1 : 9) {  // (a write takes some ms: not every place)
            g_writes = 0, g_failAt = n;
            {
                const int r = own ? OpsLoad(0) : PsLoadPreset(8);
                const int hit = g_writes >= n;
                g_failAt = 0;
                if (!hit) { CHECK(r == 1); break; }
                ++total;
                CHECK(r == -1);
            }
            Dump(g_all[1]);
            CHECK(Same());
            GetFile(u, b1, sizeof b1);
            CHECK(!strcmp(b0, b1));
        }
        CHECK(total > 12);
        printf("  a load with one refused write, %s: %d places, all put back\n", own ? "My Preset 1" : "Brutal", total);
    }
    // every write refused: nothing changes
    RandomIni(0);
    Dump(g_all[0]);
    g_writes = 0, g_failAt = 1, g_failAll = 1;
    CHECK(OpsLoad(0) == -1);
    g_failAt = g_failAll = 0;
    Dump(g_all[1]);
    CHECK(Same());
    DeleteFileA(u);
}
static void TestSaveFails(void)
{
    char p[MAX_PATH], t[MAX_PATH], d[MAX_PATH], cmd[2 * MAX_PATH + 40];
    static char b0[70000], b1[70000];
    size_t n0;
    RandomIni(0);
    CHECK(OpsSave(3) == 1);
    Path(3, p);
    n0 = GetFile(p, b0, sizeof b0);
    RandomIni(0);
    Dump(g_all[0]);
    SetFileAttributesA(p, FILE_ATTRIBUTE_READONLY);           // the old file cannot be replaced
    CHECK(OpsSave(3) == 0);
    SetFileAttributesA(p, FILE_ATTRIBUTE_NORMAL);
    CHECK(GetFile(p, b1, sizeof b1) == n0 && !memcmp(b0, b1, n0));
    OpsPath(3, t, sizeof t, 1);
    CHECK(GetFileAttributesA(t) == INVALID_FILE_ATTRIBUTES);  // no temp left
    CreateDirectoryA(t, NULL);                                // the temp cannot be written
    CHECK(OpsSave(3) == 0 && GetFile(p, b1, sizeof b1) == n0 && !memcmp(b0, b1, n0));
    RemoveDirectoryA(t);
    g_iniFallback = 1;                                        // the ini is not writable: neither saved nor loaded
    CHECK(OpsSave(3) == 0 && OpsLoad(3) == -1);
    g_iniFallback = 0;
    g_wtDirty[0] = 1, g_failAt = 1, g_writes = 0;             // a waiting edit that cannot be written: the ini is not what is set
    CHECK(OpsSave(3) == 0 && GetFile(p, b1, sizeof b1) == n0 && !memcmp(b0, b1, n0));
    g_failAt = 0, g_wtUnsaved[0] = 0;
    Path(4, p), DeleteFileA(p);
    CreateDirectoryA(p, NULL);                                // a folder of that name
    OpsScan();
    CHECK(g_ops[4].state == OPS_BAD && OpsSave(4) == 0 && OpsLoad(4) == -1);
    RemoveDirectoryA(p);
    // the folder is a link: nothing is written through it
    sprintf(d, "%sSH4Refined\\presets", g_dir), sprintf(t, "%selsewhere", g_dir), sprintf(b1, "%sSH4Refined\\presets_real", g_dir);
    CreateDirectoryA(t, NULL);
    CHECK(MoveFileA(d, b1));
    sprintf(cmd, "cmd /c mklink /J \"%s\" \"%s\" >nul", d, t);
    system(cmd);
    CHECK(GetFileAttributesA(d) != INVALID_FILE_ATTRIBUTES && (GetFileAttributesA(d) & FILE_ATTRIBUTE_REPARSE_POINT));
    CHECK(OpsSave(0) == 0);
    sprintf(cmd, "%s\\My Preset 1.ini", t);
    CHECK(GetFileAttributesA(cmd) == INVALID_FILE_ATTRIBUTES);
    RemoveDirectoryA(d);
    CHECK(MoveFileA(b1, d));
    RemoveDirectoryA(t);
    Dump(g_all[1]);
    CHECK(Same());
}
static void TestBroken(void)
{
    static char good[PS_FILE_MAX + 100], b[PS_FILE_MAX + 100];
    static const char kForeign[] = "[Video]\r\nWidth=1920\r\n", kPack[] = "\xEF\xBB\xBF[Preset]\r\nName=Hard  *Mode*, by a friend\r\n[ScreenEffects]\r\nFog=Low\r\n[Gameplay]\r\nEnemyCopies=x3\r\nMoveSpeed=x2\r\n[DropFine]\r\nHummer.Drink=5\r\n";
    char p[MAX_PATH], v[64];
    size_t n, i;
    int cuts = 0;
    RandomIni(0);
    CHECK(OpsSave(0) == 1);
    Path(0, p);
    n = GetFile(p, good, sizeof good);
    CHECK(n > 3000 && n < 16000);
    RandomIni(0);
    Dump(g_all[0]);
    for (i = 0; i + 3 < n; i += i < 200 || i + 40 > n ? 1 : 37) {   // cut short anywhere (but for the last line's end)
        PutFile(p, good, i);
        OpsScan();
        CHECK(g_ops[0].state == OPS_BAD);
        if (g_ops[0].state != OPS_BAD) { printf("   cut at %u of %u\n", (unsigned)i, (unsigned)n); break; }
        CHECK(OpsLoad(0) == -1);
        ++cuts;
    }
    printf("  cut short at %d places: never used\n", cuts);
    PutFile(p, kForeign, sizeof kForeign - 1), OpsScan(); CHECK(g_ops[0].state == OPS_BAD && OpsLoad(0) == -1);
    memcpy(b, good, n), memset(b + n, ' ', sizeof b - n);
    PutFile(p, b, 65536), OpsScan(); CHECK(g_ops[0].state == OPS_BAD && OpsLoad(0) == -1);
    PutFile(p, b, 65535), OpsScan(); CHECK(g_ops[0].state == OPS_OK);
    for (i = 0; i < 5000; ++i) b[i] = (char)Rnd();
    PutFile(p, b, 5000), OpsScan(); CHECK(g_ops[0].state == OPS_BAD && OpsLoad(0) == -1);
    for (i = 0; i < n; ++i) b[2 * i] = good[i], b[2 * i + 1] = 0;   // UTF-16
    PutFile(p, b, 2 * n), OpsScan(); CHECK(g_ops[0].state == OPS_BAD);
    Dump(g_all[1]);
    CHECK(Same());
    CHECK(strstr(g_log, "My Preset 1.ini is not used: it is 64 KB or more") && strstr(g_log, "it is not a whole preset file"));
    // one from a person / a pack: only the keys of the Chances presets are taken; its name is kept when the slot is saved again
    PutFile(p, kPack, sizeof kPack - 1), OpsScan();
    CHECK(g_ops[0].state == OPS_OK && !strcmp(g_ops[0].name, "Hard Mode by"));
    CHECK(OpsLoad(0) == 1);
    GetPrivateProfileStringA("ScreenEffects", "Fog", "", v, sizeof v, g_iniPath); CHECK(!strcmp(v, "High"));
    GetPrivateProfileStringA("Gameplay", "MoveSpeed", "", v, sizeof v, g_iniPath); CHECK(!strcmp(v, "x1.25"));
    GetPrivateProfileStringA("Gameplay", "EnemyCopies", "", v, sizeof v, g_iniPath); CHECK(!strcmp(v, "x3"));
    CHECK(DtCellCount(&g_dtT, 0) == 1);
    CHECK(OpsSave(0) == 1 && !strcmp(g_ops[0].name, "Hard Mode by"));
    CHECK(OpsLoad(0) == 1);
    DeleteFileA(p), OpsScan();
    CHECK(g_ops[0].state == OPS_EMPTY && OpsLoad(0) == -1 && !(OpsMask() & 1u));
}
static void TestLines(void)
{
    char b[96];
    int m, h, k, id;
    size_t w = 0;
    for (k = 0; k < 3; ++k)
        for (m = 1; m <= 12; ++m)
            for (h = 0; h < 24; ++h) {
                int q;
                for (q = 0; q < 4; ++q) {
                    OpsSlotLine(k, q & 1 ? "MMMMMMMMMMMMM" : "", q >> 1, 2026, m, 28, h, 59, b, sizeof b);
                    if (strlen(b) > w) w = strlen(b);
                    CHECK((strstr(b, "F2: rename.") != NULL) == (k == OPS_OK && q >> 1));  // only where a preset is, and where F2 works
                }
            }
    CHECK(w <= PS_LINE_MAX);
    OpsSlotLine(OPS_OK, "", 0, 2026, 12, 28, 0, 5, b, sizeof b); CHECK(!strcmp(b, "Saved Dec 28, 2026, 12:05 AM. Enter replaces it."));
    OpsSlotLine(OPS_OK, "", 1, 2026, 12, 28, 22, 40, b, sizeof b); CHECK(!strcmp(b, "Saved Dec 28, 2026, 10:40 PM. F2: rename."));
    OpsSlotLine(OPS_OK, "Fog Run", 1, 2026, 12, 28, 22, 40, b, sizeof b); CHECK(!strcmp(b, "Fog Run: saved Dec 28, 2026. F2: rename."));
    CHECK(strlen("Press Enter again to replace .") + OPS_NAME_MAX <= PS_LINE_MAX && strlen(" could not be loaded. See the log.") + OPS_NAME_MAX <= PS_LINE_MAX);
    // the scope's words are the table's: chances_sim.h's eight switches
    for (k = 0; k < CN_RZ_N; ++k) {
        int j, f = 0;
        for (j = 0; j < OPS_WORDS; ++j) f += !strcmp(kOpsWord[j][0], "Randomizer") && !strcmp(kOpsWord[j][1], kCnRzKey[k]) && !strcmp(kOpsWord[j][2], kCnRzDef[k]);
        CHECK(f == 1);
    }
    // the list: absent slots are passed over, both ways round, from anywhere
    for (m = 0; m < 32; ++m) {
        int seen = 0, bits = 0;
        for (k = 0; k < OPS_N; ++k) bits += m >> k & 1;
        for (id = 0, k = 0; k < CN_PRESET_N + bits; ++k) {
            const int nx = OpsListStep(id, 1, CN_PRESET_N, (unsigned)m);
            CHECK(OpsListOk(nx, CN_PRESET_N, (unsigned)m) && OpsListStep(nx, -1, CN_PRESET_N, (unsigned)m) == id);
            id = nx, seen |= 1 << id;
        }
        CHECK(id == 0 && seen == ((1 << CN_PRESET_N) - 1 | m << CN_PRESET_N));
    }
}
// ---------------------------------------------------------------- v3.106.0 CHP: typing a name, the file change
static void Type(OpsEdit *e, const char *s) { for (; *s; ++s) OpsEditChar(e, (unsigned char)*s); }
static void TestTyping(void)
{
    OpsEdit e;
    unsigned c;
    int i, k;
    memset(&e, 0, sizeof e);
    CHECK(OpsEditChar(&e, 'a') == OPE_NONE && OpsEditKey(&e, 0x0D, 0) == OPE_NONE && !e.n);  // nothing is typed: nothing happens
    OpsEditStart(&e, 2, "", "My Preset 3");
    CHECK(e.on && e.slot == 2 && !strcmp(e.s, "My Preset 3") && !*OpsEditName(&e, "My Preset 3"));  // Enter at once: still no name
    CHECK(OpsEditKey(&e, 0x0D, 1) == OPE_NONE && OpsEditKey(&e, 0x0D, 0) == OPE_KEEP);        // the Enter still held from the save is no answer
    CHECK(OpsEditKey(&e, 0x1B, 1) == OPE_NONE && OpsEditKey(&e, 0x1B, 0) == OPE_LEAVE);
    CHECK(OpsEditChar(&e, ' ') == OPE_REFUSED && OpsEditChar(&e, 0xE4) == OPE_REFUSED && !strcmp(e.s, "My Preset 3"));
    Type(&e, "Fog"); CHECK(!strcmp(e.s, "Fog"));                                             // the first letter takes the place of "My Preset 3"
    Type(&e, "  Run "); CHECK(!strcmp(e.s, "Fog Run "));                                     // one space at a time
    CHECK(OpsEditKey(&e, 0x0D, 0) == OPE_KEEP && !strcmp(OpsEditName(&e, "My Preset 3"), "Fog Run"));
    OpsEditStart(&e, 0, "", "My Preset 1");
    CHECK(OpsEditKey(&e, 0x08, 0) == OPE_TYPED && !strcmp(e.s, "My Preset "));               // Backspace keeps the rest
    Type(&e, "X"); CHECK(!strcmp(e.s, "My Preset X"));
    OpsEditStart(&e, 0, "Night", "My Preset 1");
    Type(&e, " 2"); CHECK(!strcmp(e.s, "Night 2"));                                          // a name of its own is gone on with
    for (i = 0; i < 7; ++i) CHECK(OpsEditKey(&e, 0x08, i > 0) == OPE_TYPED);
    CHECK(!e.n && OpsEditKey(&e, 0x08, 0) == OPE_REFUSED && OpsEditKey(&e, 0x08, 1) == OPE_NONE && !*OpsEditName(&e, "My Preset 1"));
    Type(&e, "ABCDEFGHIJKLMNOP"); CHECK(!strcmp(e.s, "ABCDEFGHIJKLM") && OpsEditChar(&e, 'N') == OPE_REFUSED);
    for (c = 0; c < 256; ++c) {                                                              // every character of a code page
        const int ok = c < 0x80 && (isalnum((int)c) || c == '.' || c == '-');
        OpsEditStart(&e, 0, "A", "My Preset 1");
        k = OpsEditChar(&e, c);
        CHECK(k == (ok || c == ' ' ? OPE_TYPED : c < 0x20 || c == 0x7F ? OPE_NONE : OPE_REFUSED) && e.n == 1 + (k == OPE_TYPED));
    }
    for (c = 0; c < 256; ++c)                                                                // F keys, arrows, letters as keys: nothing
        if (c != 0x08 && c != 0x0D && c != 0x1B) CHECK(OpsEditKey(&e, c, 0) == OPE_NONE);
    for (i = 0; i < 200000; ++i) {                                                           // anything typed is a name the file gives back
        char t[64], b[OPS_NAME_MAX + 1];
        const char *nm;
        if (i % 20 == 0) OpsEditStart(&e, 1, "", "My Preset 2");
        if (Rnd() % 6 == 0) OpsEditKey(&e, 8, 0);
        else OpsEditChar(&e, Rnd() % 3 ? "ab Z9.-  "[Rnd() % 9] : Rnd() % 256);
        if (i % 20 != 19) continue;
        OpsEditKey(&e, 0x0D, 0), nm = OpsEditName(&e, "My Preset 2");
        sprintf(t, "[Preset]\r\nName=%s\r\n", nm);
        OpsName(t, strlen(t), b, sizeof b);
        if (strcmp(b, nm)) { CHECK(!"the typed name does not read back"); printf("   \"%s\" \"%s\"\n", nm, b); break; }
    }
}
static int Ren(const char *a, const char *name, const char *want)
{
    char o[400], b[OPS_NAME_MAX + 1];
    const int n = OpsRename(a, strlen(a), name, o, sizeof o);
    if (n != (int)strlen(want) || strcmp(o, want)) { printf("   got \"%s\"\n", o); return 0; }
    OpsName(o, (size_t)n, b, sizeof b);
    return !strcmp(b, name);
}
static void TestRename(void)
{
    static char a[PS_FILE_MAX + 100], b[PS_FILE_MAX + 100], o[PS_FILE_MAX + 100];
    char p[MAX_PATH], t[MAX_PATH];
    WIN32_FILE_ATTRIBUTE_DATA d0, d1;
    size_t n, m;
    int i, rev;
    CHECK(Ren("; a\r\n[Preset]\r\nName=Old one\r\nEnds=1\r\n", "New", "; a\r\n[Preset]\r\nName=New\r\nEnds=1\r\n"));
    CHECK(Ren("[preset]\n  name =\t Old one  \nx=1", "New", "[preset]\n  name =\t New  \nx=1"));           // blanks, case and line ends stay
    CHECK(Ren("[Preset]\r\nName=\r\nEnds=1\r\n", "New", "[Preset]\r\nName=New\r\nEnds=1\r\n"));
    CHECK(Ren("[Preset]\r\nName=Old\r\nEnds=1\r\n", "", "[Preset]\r\nName=\r\nEnds=1\r\n"));
    CHECK(Ren("[Preset]\r\nEnds=1\r\n", "New", "[Preset]\r\nName=New\r\nEnds=1\r\n"));
    CHECK(Ren("[Preset]\r\nEnds=1\r\n", "", "[Preset]\r\nEnds=1\r\n"));
    CHECK(Ren("[Preset]\nEnds=1\n", "New", "[Preset]\nName=New\nEnds=1\n"));                          // the file's own line ends
    CHECK(Ren("[Preset]", "New", "[Preset]\r\nName=New\r\n"));
    CHECK(Ren("[Gameplay]\r\nName=x\r\nEnemyCopies=x3", "New", "[Gameplay]\r\nName=x\r\nEnemyCopies=x3\r\n[Preset]\r\nName=New\r\n"));
    CHECK(Ren("[Gameplay]\nEnemyCopies=x3\n", "New", "[Gameplay]\nEnemyCopies=x3\n[Preset]\nName=New\n"));
    CHECK(Ren("\xEF\xBB\xBF[Preset]\r\nName=Hard  *Mode*, by a friend\r\n[A]\r\nName=y\r\n", "New", "\xEF\xBB\xBF[Preset]\r\nName=New\r\n[A]\r\nName=y\r\n"));
    CHECK(Ren("[Preset]\r\nEnds=1\r\n[A]\r\nk=1\r\n[Preset]\r\nName=Old\r\nName=Older\r\n", "New", "[Preset]\r\nEnds=1\r\n[A]\r\nk=1\r\n[Preset]\r\nName=New\r\nName=Older\r\n"));
    CHECK(OpsRename("[Preset]\r\nName=A\r\n", 18, "BB", o, 18) == -1 && OpsRename("[Preset]\r\nName=A\r\n", 18, "BB", o, 20) == 19);
    // the real file: only the one line differs, byte for byte, its date stays, a load of it sets what it set before
    RandomIni(0);
    Path(2, p), DeleteFileA(p), OpsScan();
    CHECK(OpsNameSet(2, "Fog") == 0 && GetFileAttributesA(p) == INVALID_FILE_ATTRIBUTES);    // an empty slot has nothing to rename
    CHECK(OpsSave(2) == 1);
    {   // (a date of its own: yesterday)
        HANDLE h = CreateFileA(p, FILE_WRITE_ATTRIBUTES, 0, NULL, OPEN_EXISTING, 0, NULL);
        FILETIME ft = { 0x12345678, 31060000 };
        CHECK(SetFileTime(h, NULL, NULL, &ft)); CloseHandle(h);
    }
    n = GetFile(p, a, sizeof a), GetFileAttributesExA(p, GetFileExInfoStandard, &d0);
    rev = g_opsRev;
    CHECK(OpsNameSet(2, "Fog Run 2.0-b") == 1 && !strcmp(g_ops[2].name, "Fog Run 2.0-b") && g_opsRev != rev);
    m = GetFile(p, b, sizeof b), GetFileAttributesExA(p, GetFileExInfoStandard, &d1);
    CHECK(m == n + 20 && !memcmp(&d0.ftLastWriteTime, &d1.ftLastWriteTime, sizeof(FILETIME)));
    {
        const char *q = strstr(b, "Name=Fog Run 2.0-b\r\n");
        CHECK(q && !strncmp(q - 10, "[Preset]\r\n", 10) && !memcmp(a, b, q - b) && !strcmp(q + 20, a + (q - b)));
    }
    OpsPath(2, t, sizeof t, 1);
    CHECK(GetFileAttributesA(t) == INVALID_FILE_ATTRIBUTES);
    CHECK(OpsNameSet(2, "Fog Run 2.0-b") == 2);                                              // the same name: nothing written
    CHECK(OpsNameSet(2, "") == 1 && !g_ops[2].name[0]);
    Dump(g_all[0]);
    CHECK(OpsLoad(2) == 1);
    Dump(g_all[1]);
    CHECK(Same());
    CHECK(OpsNameSet(2, "Kept") == 1 && OpsSave(2) == 1 && !strcmp(g_ops[2].name, "Kept"));  // saving again keeps it
    CHECK(OpsSave(3) == 1 && OpsNameSet(3, "Kept") == 1);                                    // two of the same name
    CHECK(!strcmp(g_ops[2].name, g_ops[3].name));
    // refused: nothing changes on the disk
    n = GetFile(p, a, sizeof a);
    SetFileAttributesA(p, FILE_ATTRIBUTE_READONLY);
    CHECK(OpsNameSet(2, "No") == 0 && GetFile(p, b, sizeof b) == n && !memcmp(a, b, n) && GetFileAttributesA(t) == INVALID_FILE_ATTRIBUTES);
    SetFileAttributesA(p, FILE_ATTRIBUTE_NORMAL);
    PutFile(p, a, n / 2);                                                                    // cut short behind the page's back: it cannot be used, so not renamed
    CHECK(OpsNameSet(2, "No") == 0 && g_ops[2].state == OPS_BAD && GetFile(p, b, sizeof b) == n / 2 && !memcmp(a, b, n / 2));
    memcpy(b, a, n), memset(b + n, ' ', 65535 - n);
    PutFile(p, b, 65535), OpsScan(); CHECK(g_ops[2].state == OPS_OK);
    CHECK(OpsNameSet(2, "Kept longer") == 0 && GetFile(p, o, sizeof o) == 65535 && !memcmp(o, b, 65535));   // no room for a longer one
    CHECK(OpsNameSet(-1, "x") == 0 && OpsNameSet(OPS_N, "x") == 0);
    DeleteFileA(p), Path(3, p), DeleteFileA(p), OpsScan();
    // the table: a name of thirteen letters stands whole in the column's head and in the title, inside the rectangle
    {
        static GrTri tri[GR_MAX_TRI];
        static GrLabel lab[GR_MAX_LABEL];
        static CnDiff df;
        GrOut g;
        GrIn in;
        char title[64];
        int head = 0, whole = 0;
        memset(&g, 0, sizeof g);
        g.tri = tri, g.triCap = GR_MAX_TRI, g.lab = lab, g.labCap = GR_MAX_LABEL;
        CnFillTable(&in, &df, 0, "WWWWWWWWWWWWW", CN_TABLE_X, 278.0f, CN_TABLE_W, 138.0f, title, sizeof title, 1);
        GrBuild(&in, &g);
        for (i = 0; i < g.nLab; ++i) {
            CHECK(lab[i].x >= CN_TABLE_X && lab[i].x + GrTextW(lab[i].text, lab[i].scale) <= CN_TABLE_X + CN_TABLE_W);
            head += !strcmp(lab[i].text, "WWWWWWWWWWWWW"), whole += strstr(lab[i].text, "WWWWWWWWWWWWW ") != NULL;
        }
        CHECK(head == 1 && whole == 1 && !g.overflow);
        in.scale = 2, in.h = 300.0f;                                                         // twice the size: nine letters, as before
        GrBuild(&in, &g);
        for (i = 0; i < g.nLab; ++i) CHECK(lab[i].x + GrTextW(lab[i].text, lab[i].scale) <= CN_TABLE_X + CN_TABLE_W + 0.5f);
    }
}
// v3.117.0 PACKS: PsPackSync over a list of mods: the first settings.ini counts, its undo record names its mod
static void ModFile(const char *mod, const char *text)
{
    char d[MAX_PATH], p[MAX_PATH];
    CreateDirectoryA(g_cuDir, NULL), sprintf(d, "%s\\%s", g_cuDir, mod), CreateDirectoryA(d, NULL), sprintf(p, "%s\\settings.ini", d);
    if (text) PutFile(p, text, strlen(text));
    else DeleteFileA(p);
}
static void Sync(const char *a, const char *b, const char *c)  // these mods on, the first one wins
{
    const char *m[3] = { a, b, c };
    for (g_cuOnN = 0; g_cuOnN < 3 && m[g_cuOnN]; ++g_cuOnN) strcpy(g_cuOn[g_cuOnN], m[g_cuOnN]);
    strcpy(g_cuActive, a ? a : ""), g_log[0] = 0, PsPackSync("a test");
}
static int Dist(const char *want) { char v[40]; GetPrivateProfileStringA("Camera", "Distance", "-", v, sizeof v, g_iniPath); return !strcmp(v, want); }
static int Rec(const char *want)  // the mod in the undo record
{
    static char t[PS_FILE_MAX + 2];
    char p[MAX_PATH], pack[65] = "", md[40];
    if (PsUndoPath(p, sizeof p, 0) && CuReadText(p, t, sizeof t)) PkUndoRecord(t, pack, sizeof pack, md, sizeof md);
    return !strcmp(pack, want);
}
static void TestMods(void)
{
    static char big[PS_FILE_MAX + 100];
    char p[MAX_PATH];
    FreshIni(), Put("Camera", "Distance", "7"), Reread();
    if (PsUndoPath(p, sizeof p, 0)) DeleteFileA(p);
    sprintf(g_cuDir, "%sSH4Refined\\custom", g_dir), g_cuInitDone = 1;
    ModFile("None", NULL), ModFile("One", "[Camera]\r\nDistance=1\r\n"), ModFile("Two", "[Camera]\r\nDistance=2\r\nHeight=5\r\n");
    Sync("None", "One", "Two"); CHECK(Dist("1") && Rec("One") && strstr(g_log, "the settings.ini of \"Two\" not applied") && strstr(g_log, "that of \"One\""));
    Sync("None", "One", "Two"); CHECK(Dist("1") && Rec("One") && !strstr(g_log, "2 set") && strstr(g_log, "nothing to do"));  // the same again
    Put("Camera", "Distance", "4"); Sync("Two2", "One", NULL); CHECK(Dist("4") && Rec("One") && !strstr(g_log, "not applied"));  // the player's own change stays, whatever stands above
    Sync("Two", "One", "None"); CHECK(Dist("2") && Rec("Two") && strstr(g_log, "the settings.ini of \"One\" not applied"));
    Sync("None", NULL, NULL); CHECK(Dist("7") && Rec(""));  // back to the player's
    Sync(NULL, NULL, NULL); CHECK(Dist("7") && Rec(""));
    memset(big, ';', sizeof big - 1), ModFile("Big", big);
    Sync("Big", "One", NULL); CHECK(Dist("7") && Rec("") && strstr(g_log, "64 KB or more") && strstr(g_log, "\"One\" not applied"));  // too big counts too: none is applied
    g_cuPackKeySet = 0; Sync("None", "One", NULL); CHECK(Dist("7") && Rec(""));  // without the keys only the first pack's, as before
    Sync("One", "Two", NULL); CHECK(Dist("1") && Rec("One"));
    g_cuPackKeySet = 1; Sync(NULL, NULL, NULL); CHECK(Dist("7"));
    g_cuInitDone = 0, g_cuDir[0] = 0;
}
int main(int argc, char **argv)
{
    InitializeCriticalSection(&g_cs);
    if (argc < 2) return 2;
    sprintf(g_dir, "%s\\", argv[1]), strcpy(g_dirU, g_dir);
    sprintf(g_iniPath, "%sSH4Refined\\SH4Refined.ini", g_dir);
    { char d[MAX_PATH]; sprintf(d, "%sSH4Refined", g_dir); CreateDirectoryA(argv[1], NULL), CreateDirectoryA(d, NULL); }
    setvbuf(stdout, NULL, _IONBF, 0);
    { DWORD t0 = GetTickCount();
#define RUN(f) f(), printf("  %-14s %6lu ms, %d failed\n", #f, GetTickCount() - t0, g_fail)
    RUN(TestTyping), RUN(TestLines), RUN(TestExact), RUN(TestRename), RUN(TestMissing), RUN(TestWaiting), RUN(TestSaveFails), RUN(TestBroken), RUN(TestRound), RUN(TestLoadFails), RUN(TestMods); }
    printf("ownpreset: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
