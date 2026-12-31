// v3.85.0 RST: native test of the one-time reset of the Chances numbers (test\build_chreset_test.cmd): src\chreset_sim.h (the text
// transform) and src\chreset.inc (the file steps: copy, one replace, marker, the failure paths) on scratch files in test\out\, read back
// through the real GetPrivateProfileSectionA and the stores' own parsers. Optional argument: a COPY of a real SH4Refined.ini (it is
// copied again into test\out\ and only that copy is touched). Spec: staging\v385in\PLAN_385.md "ONE-TIME RESET", NOTES_RST.md.
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>

static char g_iniPath[MAX_PATH];
static int g_iniFallback;
static char g_log[8192];
static int g_logN;
static void Log(const char *f, ...)
{
    va_list a;
    va_start(a, f);
    vsnprintf(g_log, sizeof g_log, f, a);
    va_end(a);
    ++g_logN;
}
// v3.85 fix 1: the race windows and a copy fault, through chreset.inc's CHR_TEST_HOOK (1 = after the read, 2 = before the replace)
static int g_hookMs, g_hookDirAt1;
static char g_hookDir[MAX_PATH + 64];
static void TestHook(int st, const char *copyTmp)
{
    if (g_hookMs) Sleep((DWORD)g_hookMs);
    if (st == 1 && g_hookDirAt1) strcpy(g_hookDir, copyTmp), CreateDirectoryA(copyTmp, NULL);  // the copy's temp name taken: the copy fails
}
#define CHR_TEST_HOOK(st, ct) TestHook(st, ct)
#include "../src/chreset.inc"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static char g_dir[MAX_PATH];
static void PathOf(char *b, const char *name) { sprintf(b, "%s%s", g_dir, name); }
static void Put(const char *path, const char *d, size_t n)
{
    FILE *f = fopen(path, "wb");
    if (f) fwrite(d, 1, n, f), fclose(f);
}
static char *Get(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    char *b;
    long l;
    *n = 0;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END), l = ftell(f), fseek(f, 0, SEEK_SET);
    b = (char *)malloc((size_t)l + 1);
    *n = fread(b, 1, (size_t)l, f);
    b[*n] = 0;
    fclose(f);
    return b;
}
// the reset's temps of ini (<copy>.<pid>_<tick>.tmp, <ini>.rst.<pid>_<tick>.tmp; files or folders): counted, deleted when del
static int Temps(const char *ini, int del)
{
    static const char *const kPat[2] = { "%s" CHR_COPY_SUFFIX ".*.tmp", "%s.rst.*.tmp" };
    char pat[MAX_PATH + 64], p[MAX_PATH + 64];
    WIN32_FIND_DATAA fd;
    int k, cnt = 0;
    for (k = 0; k < 2; ++k) {
        HANDLE h;
        sprintf(pat, kPat[k], ini);
        h = FindFirstFileA(pat, &fd);
        if (h == INVALID_HANDLE_VALUE) continue;
        do {
            ++cnt;
            if (del) sprintf(p, "%s%s", g_dir, fd.cFileName), RemoveDirectoryA(p), DeleteFileA(p);
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    return cnt;
}
static void Clean(const char *ini)  // the ini, its copy and every temp
{
    char p[MAX_PATH + 64];
    SetFileAttributesA(ini, FILE_ATTRIBUTE_NORMAL);
    DeleteFileA(ini);
    sprintf(p, "%s" CHR_COPY_SUFFIX, ini), DeleteFileA(p);
    Temps(ini, 1);
}
static void Run(const char *ini)
{
    strcpy(g_iniPath, ini);
    g_chrSayPending = 0, g_chrResetThisStart = 0, g_logN = 0, g_log[0] = 0;
    ChrRunAtStart();
}

// the raw bytes of the first section `name` (header to the next header), or the preamble (name NULL); "" when absent
static void SectRaw(const char *t, const char *name, char *out, size_t cap)
{
    const char *p = t, *start = NULL, *end = NULL;
    char nm[128];
    out[0] = 0;
    while (*p) {
        const char *q = strchr(p, '\n');
        ChrLine L;
        const char *nx = q ? q + 1 : p + strlen(p);
        L.p = p, L.len = (size_t)(nx - p), L.eol = 0;
        if (ChrHeader(&L, nm, sizeof nm)) {
            if (start && !end) end = p;
            if (name && !start && !ChrICmp(nm, name)) start = p;
        } else if (!name && !start) start = t;
        p = nx;
    }
    if (!name && !start) return;
    if (!start) return;
    if (!name) {  // the preamble: up to the first header
        const char *h = t;
        p = t;
        while (*p) {
            const char *q = strchr(p, '\n'), *nx = q ? q + 1 : p + strlen(p);
            ChrLine L;
            L.p = p, L.len = (size_t)(nx - p), L.eol = 0;
            if (ChrHeader(&L, nm, sizeof nm)) break;
            p = nx;
        }
        end = p, start = h;
    }
    if (!end) end = start + strlen(start);
    if ((size_t)(end - start) >= cap) end = start + cap - 1;
    memcpy(out, start, (size_t)(end - start));
    out[end - start] = 0;
}
static int IsResetSect(const char *nm)
{
    int s;
    for (s = 0; s < CHR_S_N; ++s) if (!ChrICmp(nm, kChrSect[s])) return 1;
    return 0;
}
// every section that is not reset is byte-equal; [Randomizer] = the old one plus exactly the marker line; the preamble equal
static void CheckOthersKept(const char *oldT, const char *newT, const char *what)
{
    static char a[200000], b[200000];
    const char *p = oldT;
    char nm[128];
    SectRaw(oldT, NULL, a, sizeof a), SectRaw(newT, NULL, b, sizeof b);
    CHECK(!strcmp(a, b), "%s: the text before the first section is kept", what);
    while (*p) {
        const char *q = strchr(p, '\n'), *nx = q ? q + 1 : p + strlen(p);
        ChrLine L;
        L.p = p, L.len = (size_t)(nx - p), L.eol = 0;
        if (ChrHeader(&L, nm, sizeof nm) && !IsResetSect(nm)) {
            SectRaw(oldT, nm, a, sizeof a), SectRaw(newT, nm, b, sizeof b);
            if (!ChrICmp(nm, CHR_MARK_SECT)) {
                char *m = strstr(b, CHR_MARK_KEY "=" CHR_MARK_S);
                CHECK(m != NULL, "%s: the marker is in [Randomizer]", what);
                if (m) {
                    char *z = m + strlen(CHR_MARK_KEY "=" CHR_MARK_S);
                    if (*z == '\r') ++z;
                    if (*z == '\n') ++z;
                    memmove(m, z, strlen(z) + 1);
                }
                {   // an old ChancesReset line in a: drop it too
                    char *o = strstr(a, CHR_MARK_KEY "=");
                    if (o && strncmp(o, CHR_MARK_KEY "=" CHR_MARK_S, strlen(CHR_MARK_KEY "=" CHR_MARK_S))) {
                        char *z = strchr(o, '\n');
                        memmove(o, z ? z + 1 : o + strlen(o), strlen(z ? z + 1 : o + strlen(o)) + 1);
                    }
                }
                if (!strstr(oldT, "\n" CHR_MARK_KEY "=")) {  // (a section that ended without a line end got one)
                    size_t la = strlen(a);
                    CHECK(!strcmp(a, b) || (la && a[la - 1] != '\n' && !strncmp(a, b, la)), "%s: [Randomizer] kept but the marker", what);
                }
            } else {
                CHECK(!strcmp(a, b), "%s: [%s] kept byte for byte", what, nm);
            }
        }
        p = nx;
    }
}
// read back through the real ini API and the stores' parsers: a fresh install's values
static void CheckDefaults(const char *ini, const char *what)
{
    static char sT[65536], sF[65536], sR[65536], w[65536];
    DtTable t, d;
    DtParseInfo pi;
    DtRarInfo ri;
    unsigned lT = GetPrivateProfileSectionA("DropTable", sT, sizeof sT, ini);
    unsigned lF = GetPrivateProfileSectionA("DropFine", sF, sizeof sF, ini);
    unsigned lR = GetPrivateProfileSectionA("DropRarity", sR, sizeof sR, ini);
    int list;
    char tilt[16];
    DtParseSections(&t, lT ? sT : NULL, lT, lF ? sF : NULL, lF, &pi);
    DtParseRarity(&t, lR ? sR : NULL, lR, &ri);
    DtInit(&d);
    CHECK(DtSameData(&t, &d), "%s: the drop table reads as the defaults", what);
    CHECK(!pi.bad && !pi.scaled && !pi.migrated && !pi.lmDefault && !pi.badCells && !ri.bad, "%s: no read rule / fault bites", what);
    for (list = 0; list < WT_LISTS; ++list) {
        unsigned s[WT_N_MAX];
        WtParseInfo wi;
        unsigned l = GetPrivateProfileSectionA(kWtSect[list], w, sizeof w, ini);
        WtParse(list, l ? w : NULL, l, s, &wi);
        CHECK(!memcmp(s, l ? WtBase(list) : WtDefaults(list), sizeof(unsigned) * (size_t)WtListN(list)), "%s: [%s] reads as v3.85.0's own numbers"  /* v3.119.0 PRE: not today's defaults; those where the file has no such section */, what, kWtSect[list]);
        CHECK(!wi.oldDefault && !wi.bad && !wi.splits && !wi.allZero, "%s: [%s] no read rule", what, kWtSect[list]);
    }
    GetPrivateProfileStringA("SupplyWeights", "ClassTilt", "1", tilt, sizeof tilt, ini);
    CHECK(!strcmp(tilt, "1"), "%s: ClassTilt 1 (got %s)", what, tilt);
    CHECK(GetPrivateProfileIntA(CHR_MARK_SECT, CHR_MARK_KEY, 0, ini) == CHR_MARK, "%s: the marker reads 385", what);
}
static int MixedEol(const char *t, int *crlf, int *lf)
{
    const char *p;
    *crlf = *lf = 0;
    for (p = t; *p; ++p) if (*p == '\n') (p > t && p[-1] == '\r') ? ++*crlf : ++*lf;
    return *crlf && *lf;
}

// a file shaped as a v3.84 player's (mixed line ends as the dll's section writes leave them)
static const char kUser[] =
    "; SH4WindowMod settings\n; comment\n\n[Window]\nEnable=1\n[Randomizer]\nItems=All Worlds\nEnemies=All Worlds\nSeed=42\n"
    "GraphDrops=Odds\r\nSeedPinned=1\r\n[Gameplay]\nSupplyDrops=Abundant\nExtraEnemies=On\nDoorChase=On\n"
    "[SupplyWeights]\n; Supply Weights (old note)\r\nDrink=91.35\r\nAmpoule=0.01\r\nSteelPipe=4.17\r\nWineBottle=4.17\r\nClassTilt=0\r\nBar=2\r\n"
    "[RandomizerItems]\n; Item Types note\r\nDrink=27.9\r\nKit=17.17\r\n"
    "[RandomizerEnemies]\n; Enemy Types note\r\nJasper=98.61\r\nHummer=0.01\r\nMush=3\r\n"
    "; LOG\n; about the log\n[Log]\nLevel=3\n[Custom]\nEnabled=1\n[Content]\r\nPack=\r\n"
    "[DropTable]\r\n; chance per kill on Supply Drops Normal, in percent: common, uncommon, rare\r\nHummer=21.25, 3, 0.6, 0.1, 0.05\r\n"
    "SnifferDog=23, 1.563, 0.208\r\nWhitestool=0, 0, 0\r\nFoo=1\r\nWalter=14.584, 12.499, 4.166\r\n"
    "; optional: the rarity of an item (Common, Uncommon, Rare, Legendary, Mythic, Weapon); a missing line = its default\r\n"
    "; optional: the rarity of an item (Common, Uncommon, Rare, Legendary, Mythic, Weapon); a missing line = its default\r\n"
    "[DropRarity]\r\n; optional: the rarity of an item (Common, Uncommon, Rare, Legendary, Mythic, Weapon); a missing line = its default\r\n"
    "Drink=Mythic\r\n"
    "[DropFine]\r\nHummer.Drink=5\r\n; my own note at the end\r\n";

static void TestTransform(void)
{
    char *o = NULL, *o2 = NULL;
    size_t on = 0, on2 = 0;
    ChrInfo in;
    int rc = ChrTransform(kUser, sizeof kUser - 1, CHR_RESET, &o, &on, &in), s;
    CHECK(rc == CHR_OK && o, "transform ok");
    if (!o) return;
    CHECK(in.present == 0x3Fu && in.changed == 0x3Fu, "all six sections found and changed (%x %x)", in.present, in.changed);
    CHECK(in.unknownKept[CHR_S_TABLE] == 1 && in.unknownKept[CHR_S_SUPPLY] == 1 && in.unknownKept[CHR_S_ENEMIES] == 0,
          "unknown lines kept: Foo in [DropTable], Bar in [SupplyWeights]; Mush (pre-release key) regenerated away");
    CHECK(strstr(o, "\r\nFoo=1\r\n") && strstr(o, "\r\nBar=2\r\n"), "the unknown lines are in the new text");
    CHECK(strstr(o, "; my own note at the end\r\n") != NULL, "a comment after the last key is kept");
    CHECK(in.dropped[CHR_S_TABLE] == 3, "the old note among the keys and the two piled [DropRarity] note copies after [DropTable]'s keys are dropped (%d)", in.dropped[CHR_S_TABLE]);
    CHECK(strstr(o, "ClassTilt=1\r\n") && !strstr(o, "ClassTilt=0"), "ClassTilt kept as a key, reset to 1");
    CHECK(!strstr(o, "Drink=Mythic") && !strstr(o, "Hummer.Drink") && !strstr(o, "Drink=91.35") && !strstr(o, "Jasper=98.61"), "no old number left");
    CHECK(strstr(o, "Hummer=21.25, 3, 0.6, 0.1, 0.05\r\nSnifferDog=") != NULL, "rows written with five numbers, CRLF as the section");
    CHECK(strstr(o, "SeedPinned=1\r\n" CHR_MARK_KEY "=" CHR_MARK_S "\r\n[Gameplay]") != NULL && in.markWhere == 1, "marker after [Randomizer]'s last key");
    CHECK(strstr(o, "[SupplyWeights]\n") && strstr(o, "; LOG\n; about the log\n[Log]"), "headers and the next section's notes kept byte for byte");
    CheckOthersKept(kUser, o, "user-shaped");
    rc = ChrTransform(o, on, CHR_RESET, &o2, &on2, &in);
    CHECK(rc == CHR_MARKED && !o2 && in.marked, "second run: marked, nothing to write");
    free(o2), o2 = NULL;
    rc = ChrTransform(kUser, sizeof kUser - 1, CHR_MARK_ONLY, &o2, &on2, &in);
    CHECK(rc == CHR_OK && in.changed == 0 && on2 == sizeof kUser - 1 + strlen(CHR_MARK_KEY "=" CHR_MARK_S "\r\n"), "mark only: the file plus one line");
    free(o2), o2 = NULL;
    {   // the default text is a fixed point: a second reset of a reset file (marker removed) changes nothing
        char *m = strstr(o, CHR_MARK_KEY "=" CHR_MARK_S "\r\n");
        memmove(m, m + strlen(CHR_MARK_KEY "=" CHR_MARK_S "\r\n"), strlen(m + strlen(CHR_MARK_KEY "=" CHR_MARK_S "\r\n")) + 1);
        rc = ChrTransform(o, strlen(o), CHR_RESET, &o2, &on2, &in);
        CHECK(rc == CHR_OK && in.changed == 0, "the defaults' text is stable (changed %x)", in.changed);
    }
    for (s = 0; s < CHR_S_N; ++s) (void)s;
    free(o), free(o2);
}

// v3.85 CAL2 / PS merge: the switches a preset writes ([Randomizer] Enemies, [Gameplay] EnemyFollow / EnemyPursuit) are not Chances numbers: the reset leaves
// them (and Drop Rate, Door Chase) byte for byte, while the numbers around them are the new defaults (Drink 9.18 % = 918 bp of 10000, a weapon 0.20 %).
static void TestSwitchesKept(void)
{
    static const char kIn[] = "[Randomizer]\nItems=All Worlds\nEnemies=Same World\nSeed=7\n[Gameplay]\nSupplyDrops=Abundant\nEnemyFollow=Always\nEnemyPursuit=Relentless\nDoorChase=On\n"
                              "[SupplyWeights]\nDrink=50\nSteelPipe=3\n[DropTable]\nHummer=40, 5, 1, 0.5, 0.1\n";
    char *o = NULL;
    size_t on = 0;
    ChrInfo in;
    const int rc = ChrTransform(kIn, sizeof kIn - 1, CHR_RESET, &o, &on, &in);
    CHECK(rc == CHR_OK && o, "switches fixture: transform ok");
    if (!o) return;
    CHECK(strstr(o, "\nEnemies=Same World\n") && strstr(o, "\nItems=All Worlds\n") && strstr(o, "\nEnemyFollow=Always\n") && strstr(o, "\nEnemyPursuit=Relentless\n") &&
          strstr(o, "\nSupplyDrops=Abundant\n") && strstr(o, "\nDoorChase=On\n") && strstr(o, "\nSeed=7\n"), "the preset's switches (Enemies, EnemyFollow, EnemyPursuit) and Drop Rate / Door Chase stay as the player had them");
    CHECK(!strstr(o, "Drink=50") && !strstr(o, "SteelPipe=3\n") && !strstr(o, "Hummer=40") && strstr(o, "Hummer=21.25, 3, 0.6, 0.1, 0.05"), "the numbers around them are the defaults");
    CHECK(strstr(o, "Drink=9.18\n") != NULL && strstr(o, "SteelPipe=0.2\n") != NULL, "the v3.85 CAL2 shares are written: Drink 9.18, a weapon 0.2");
    free(o);
}
static void TestEolAndEdges(void)
{
    static const char kLf[] = "[Randomizer]\nItems=Off\n[SupplyWeights]\nDrink=50\n[DropTable]\nHummer=1, 1, 1\n";
    static const char kCrlf[] = "[Randomizer]\r\nItems=Off\r\n[SupplyWeights]\r\nDrink=50\r\n[DropTable]\r\nHummer=1, 1, 1";  // (no end at EOF)
    static const char kNew[] = "[Window]\r\nEnable=1\r\n";
    static const char kOldMark[] = "[Randomizer]\nChancesReset=1\nItems=Off\n[DropRarity]\nDrink=Mythic\n";
    char *o = NULL;
    size_t on = 0;
    ChrInfo in;
    int c, l;
    CHECK(ChrTransform(kLf, sizeof kLf - 1, CHR_RESET, &o, &on, &in) == CHR_OK && !MixedEol(o, &c, &l) && !c, "an LF file stays LF");
    free(o), o = NULL;
    CHECK(ChrTransform(kCrlf, sizeof kCrlf - 1, CHR_RESET, &o, &on, &in) == CHR_OK, "a CRLF file: ok");
    CHECK(o && !MixedEol(o, &c, &l) && c && !l && in.changed == ((1u << CHR_S_TABLE) | (1u << CHR_S_SUPPLY)), "CRLF: the two sections changed, no LF");
    free(o), o = NULL;
    CHECK(ChrTransform(kNew, sizeof kNew - 1, CHR_RESET, &o, &on, &in) == CHR_OK && !in.present && !in.changed && in.markWhere == 3 &&
          !strcmp(o, "[Window]\r\nEnable=1\r\n[Randomizer]\r\nChancesReset=385\r\n"), "a new install: [Randomizer] appended with the marker only");
    free(o), o = NULL;
    CHECK(ChrTransform(kOldMark, sizeof kOldMark - 1, CHR_RESET, &o, &on, &in) == CHR_OK && in.markWhere == 2 &&
          !strncmp(o, "[Randomizer]\nChancesReset=385\nItems=Off\n[DropRarity]\n", 53) && !strstr(o, "Drink=Mythic"), "an old marker value: rewritten in place, reset runs");
    free(o), o = NULL;
    CHECK(ChrTransform("", 0, CHR_RESET, &o, &on, &in) == CHR_OK && !strcmp(o, "[Randomizer]\r\nChancesReset=385\r\n"), "an empty file: the marker");
    free(o), o = NULL;
    {   // huge / malformed: 20000 cells, junk lines, a broken header, a second [DropTable] (left alone)
        size_t cap = 2u << 20, n = 0;
        char *big = (char *)malloc(cap), dup[256];
        int i;
        n += (size_t)sprintf(big + n, "[Log]\nLevel=3\n[DropTable\nxx\n[DropFine]\n");
        for (i = 0; i < 20000; ++i) n += (size_t)sprintf(big + n, "%s.%s=%d\r\n", DtRowKey(i % DT_ROWS), DtItemKey(i % DT_CELLS), i % 90);
        n += (size_t)sprintf(big + n, "garbage without equals\n\x01\x02=\xff\n[DropTable]\nHummer=9,9,9\n[Randomizer]\nItems=Off\n[DropTable]\nHummer=7,7,7\n");
        CHECK(ChrTransform(big, n, CHR_RESET, &o, &on, &in) == CHR_OK, "huge section: ok");
        CHECK(o && in.dupSect == 1 && strstr(o, "[DropTable]\nHummer=7,7,7\n") && !strstr(o, "Hummer=9,9,9") && strstr(o, "[DropTable\nxx\n"),
              "the first [DropTable] reset, the second left alone, the broken header is a plain line of [Log]");
        CHECK(o && in.unknownKept[CHR_S_FINE] == 2 && strstr(o, "garbage without equals") && on < 4096, "junk lines kept, 20000 cells gone (%u bytes)", (unsigned)on);
        sprintf(dup, "x");
        free(o), o = NULL;
        CHECK(ChrTransform(big, CHR_FILE_MAX + 1u, CHR_RESET, &o, &on, &in) == CHR_FAIL && !o, "over 4 MB: refused");
        free(big);
    }
}

static void TestFiles(void)
{
    char ini[MAX_PATH], copy[MAX_PATH + 64], tmpc[MAX_PATH + 64], tmp[MAX_PATH + 64];
    char *a, *b, *c;
    size_t an, bn, cn;
    PathOf(ini, "chreset_a.ini");
    sprintf(copy, "%s" CHR_COPY_SUFFIX, ini), sprintf(tmpc, "%s.tmp", copy), sprintf(tmp, "%s.rst.tmp", ini);
    (void)tmp;
    // the first start: copy, reset, marker, notice once
    Clean(ini), Put(ini, kUser, sizeof kUser - 1);
    {   // the dll reads [Log] Level before ReadIni: the ini API has seen the old file; it must see the new one after the replace
        static char warm[4096];
        CHECK(GetPrivateProfileIntA("Log", "Level", 0, ini) == 3 && GetPrivateProfileSectionA("SupplyWeights", warm, sizeof warm, ini) > 0 &&
              strstr(warm, "91.35"), "the old file read through the ini API before the reset");
    }
    Run(ini);
    a = Get(ini, &an), c = Get(copy, &cn);
    CHECK(c && cn == sizeof kUser - 1 && !memcmp(c, kUser, cn), "the copy holds the old file byte for byte");
    CHECK(!Temps(ini, 0), "no temp left");
    CHECK(g_chrResetThisStart && strstr(g_log, "your old settings: ") && strstr(g_log, CHR_COPY_SUFFIX), "the log line names the copy: %s", g_log);
    CHECK(ChrSayTake() && !ChrSayTake() && !ChrSayTake(), "the notice once, then never");
    CheckDefaults(ini, "first start");
    if (a) CheckOthersKept(kUser, a, "file");
    // the second start: byte-equal, no notice, nothing logged
    Run(ini);
    b = Get(ini, &bn);
    CHECK(a && b && an == bn && !memcmp(a, b, an) && !g_logN && !ChrSayTake(), "second start: the file byte for byte, silent");
    free(a), free(b), free(c);
    // the player puts the old file back (the copy exists): kept, marker only
    Put(ini, kUser, sizeof kUser - 1);
    Run(ini);
    a = Get(ini, &an);
    CHECK(a && strstr(a, "Drink=91.35") && strstr(a, CHR_MARK_KEY "=" CHR_MARK_S) && an == sizeof kUser - 1 + 18 && !ChrSayTake() &&
          strstr(g_log, "put back by hand"), "a restored file (copy present) is not reset again; marker only");
    c = Get(copy, &cn);
    CHECK(c && cn == sizeof kUser - 1 && !memcmp(c, kUser, cn), "the existing copy is never overwritten");
    free(a), free(c);
    // read-only: nothing; then writable: reset
    Clean(ini), Put(ini, kUser, sizeof kUser - 1), SetFileAttributesA(ini, FILE_ATTRIBUTE_READONLY);
    Run(ini);
    a = Get(ini, &an);
    CHECK(a && an == sizeof kUser - 1 && !memcmp(a, kUser, an) && !ChrExists(copy) && !Temps(ini, 0) && strstr(g_log, "read-only"),
          "read-only: unchanged, no copy, said");
    free(a);
    SetFileAttributesA(ini, FILE_ATTRIBUTE_NORMAL);
    Run(ini);
    CHECK(ChrExists(copy) && g_chrResetThisStart, "writable again: reset at the next start");
    // the copy cannot be made (its temp name is a folder): nothing
    Clean(ini), Put(ini, kUser, sizeof kUser - 1), g_hookDirAt1 = 1;
    Run(ini);
    g_hookDirAt1 = 0, RemoveDirectoryA(g_hookDir);
    a = Get(ini, &an);
    CHECK(a && an == sizeof kUser - 1 && !memcmp(a, kUser, an) && !ChrExists(copy) && strstr(g_log, "NOT reset") && !Temps(ini, 0), "copy failure: unchanged, said");
    free(a);
    // fallback (the ini cannot be written this start): nothing
    Clean(ini), Put(ini, kUser, sizeof kUser - 1), g_iniFallback = 1;
    Run(ini);
    g_iniFallback = 0;
    a = Get(ini, &an);
    CHECK(a && an == sizeof kUser - 1 && !ChrExists(copy), "g_iniFallback: unchanged");
    free(a);
    // a crash after the replace, before the copy's rename: the next start names it
    Clean(ini), Put(ini, kUser, sizeof kUser - 1);
    Run(ini);
    sprintf(tmpc, "%s.123_456.tmp", copy), MoveFileExA(copy, tmpc, 0);
    Run(ini);
    CHECK(ChrExists(copy) && !ChrExists(tmpc) && !Temps(ini, 0), "a leftover copy temp gets its name at the next start");
    {   // fix 2: the leftover's rename keeps failing (the temp held open without delete sharing): said every start with the temp's full name
        HANDLE h;
        int r;
        MoveFileExA(copy, tmpc, 0);
        h = CreateFileA(tmpc, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
        for (r = 0; r < 2; ++r) {
            Run(ini);
            CHECK(h != INVALID_HANDLE_VALUE && ChrExists(tmpc) && !ChrExists(copy) && strstr(g_log, "could not be renamed") && strstr(g_log, tmpc),
                  "leftover rename fails (start %d): logged with the temp's full name (%s)", r + 1, g_log);
        }
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        Run(ini);
        CHECK(ChrExists(copy) && !ChrExists(tmpc) && strstr(g_log, "got its name"), "... named once the temp is free");
    }
    // a new install (CreateIni's sections only): marker, no copy, no notice
    Clean(ini), Put(ini, "; new\r\n[Window]\r\nEnable=1\r\n[Randomizer]\r\nItems=Off\r\n", 52);
    Run(ini);
    a = Get(ini, &an);
    CHECK(a && !strcmp(a, "; new\r\n[Window]\r\nEnable=1\r\n[Randomizer]\r\nItems=Off\r\nChancesReset=385\r\n") && !ChrExists(copy) && !ChrSayTake(),
          "a new install: the marker only");
    free(a);
    Clean(ini);
}

static void TestReal(const char *src)
{
    char ini[MAX_PATH], copy[MAX_PATH + 64];
    char *o, *a;
    size_t on, an;
    PathOf(ini, "chreset_real.ini");
    sprintf(copy, "%s" CHR_COPY_SUFFIX, ini);
    Clean(ini);
    if (!CopyFileA(src, ini, FALSE)) {
        CHECK(0, "the real ini copy %s could not be copied", src);
        return;
    }
    o = Get(ini, &on);
    Run(ini);
    a = Get(ini, &an);
    printf("real ini: %s\n", g_log);
    CHECK(g_chrResetThisStart && ChrExists(copy), "real: reset with a copy");
    CheckDefaults(ini, "real");
    if (o && a) CheckOthersKept(o, a, "real");
    free(a);
    Run(ini);
    {
        char *b = Get(ini, &on);
        a = Get(copy, &an);
        CHECK(!g_logN && a && o && an == strlen(o) && !memcmp(a, o, an), "real: second start silent, the copy is the original");
        free(b);
    }
    free(a), free(o);
    // (the reset file and its copy stay in test\out\ for the diff; deleted at the next run)
}

// ---- v3.85 fix 1 (Codex pass 1, findings 2 to 4)
// finding 3: a UTF-8 BOM, header spellings, a header the parser would miss, duplicates (and what the ini API reads of them)
static void TestBomAndHeaders(void)
{
    static const char kBomCrlf[] = "\xEF\xBB\xBF[DropTable]\r\nHummer=40, 5, 1\r\n[Randomizer]\r\nItems=Off\r\n";
    static const char kBomLf[] = "\xEF\xBB\xBF[DropRarity]\nDrink=Mythic\n[Window]\nEnable=1\n";
    static const char kBomMarked[] = "\xEF\xBB\xBF[Randomizer]\r\nChancesReset=385\r\n[DropTable]\r\nHummer=40, 5, 1\r\n";
    static const char kSpell[] = "[DropTable]   \n Hummer=40, 5, 1\n[droptable]\nHummer=7,7,7\n[ DropRarity ]\t\nDrink=Mythic\n[SUPPLYWEIGHTS]\nDrink=50\n";
    static const char kStray[] = "[Randomizer]\nItems=Off\n[DropTable]\nHummer=40, 5, 1\n\xEF\xBB\xBF[DropFine]\nHummer.Drink=5\n";
    static const char kStray2[] = "[Randomizer]\nItems=Off\n\xA0[SupplyWeights]\nDrink=50\n";
    char *o = NULL;
    size_t on = 0;
    ChrInfo in;
    int c, l, rc;
    rc = ChrTransform(kBomCrlf, sizeof kBomCrlf - 1, CHR_RESET, &o, &on, &in);
    CHECK(rc == CHR_OK && o && in.bom && in.changed == (1u << CHR_S_TABLE) && !memcmp(o, "\xEF\xBB\xBF[DropTable]\r\n", 16) && !strstr(o, "Hummer=40, 5, 1") &&
          strstr(o, "Hummer=21.25, 3, 0.6, 0.1, 0.05\r\n") && strstr(o, "Items=Off\r\nChancesReset=385\r\n") && !MixedEol(o, &c, &l) && c && !l,
          "BOM + CRLF: the BOM kept, the first section after it reset, the marker written, CRLF kept");
    free(o), o = NULL;
    rc = ChrTransform(kBomLf, sizeof kBomLf - 1, CHR_RESET, &o, &on, &in);
    CHECK(rc == CHR_OK && o && in.bom && in.changed == (1u << CHR_S_RAR) && !memcmp(o, "\xEF\xBB\xBF[DropRarity]\n", 16) && !strstr(o, "Drink=Mythic") &&
          strstr(o, "[Randomizer]\nChancesReset=385\n") && !MixedEol(o, &c, &l) && !c, "BOM + LF: the BOM kept, the first section reset, the marker appended, LF kept");
    free(o), o = NULL;
    CHECK(ChrTransform(kBomMarked, sizeof kBomMarked - 1, CHR_RESET, &o, &on, &in) == CHR_MARKED && !o, "BOM + the marker in the first section: done before");
    free(o), o = NULL;
    rc = ChrTransform(kSpell, sizeof kSpell - 1, CHR_RESET, &o, &on, &in);
    CHECK(rc == CHR_OK && o && in.changed == ((1u << CHR_S_TABLE) | (1u << CHR_S_RAR) | (1u << CHR_S_SUPPLY)) && in.dupSect == 1 && !in.unsure &&
          strstr(o, "[DropTable]   \n") && strstr(o, "[ DropRarity ]\t\n") && strstr(o, "[SUPPLYWEIGHTS]\n") && !strstr(o, "Hummer=40") && !strstr(o, "Drink=Mythic") &&
          !strstr(o, "Drink=50\n") && strstr(o, "[droptable]\nHummer=7,7,7\n"),
          "a header with trailing spaces, spaces inside the brackets or another case is reset; the later [droptable] copy is left as it is");
    free(o), o = NULL;
    rc = ChrTransform(kStray, sizeof kStray - 1, CHR_RESET, &o, &on, &in);
    CHECK(rc == CHR_UNSURE && !o && in.unsure == 1, "a BOM in the middle before [DropFine]: CHR_UNSURE, nothing to write (no marker)");
    free(o), o = NULL;
    rc = ChrTransform(kStray2, sizeof kStray2 - 1, CHR_RESET, &o, &on, &in);
    CHECK(rc == CHR_UNSURE && !o, "a stray 0xA0 before [SupplyWeights]: CHR_UNSURE");
    free(o), o = NULL;
    CHECK(ChrTransform(kStray, sizeof kStray - 1, CHR_MARK_ONLY, &o, &on, &in) == CHR_OK && o, "(the marker-only form is not blocked: it resets nothing)");
    free(o), o = NULL;
    {   // fix 2 (Codex pass 2): UTF-16 / no section header at all: CHR_UNREAD in both modes, nothing to write (no marker)
        static const char kText[] = "[DropTable]\r\nHummer=40, 5, 1\r\n[Randomizer]\r\nItems=Off\r\n";
        static const char kNoHdr[] = "Hummer=40, 5, 1\r\nDrink=50\r\n";
        static const char kNotes[] = "; only notes\r\n\r\n# and a blank line\r\n";
        static const char kBomOnly[] = "\xEF\xBB\xBF";
        char u[2 * sizeof kText + 2];
        size_t k, un;
        int m;
        for (m = 0; m < 3; ++m) {  // 0 = LE with BOM, 1 = BE with BOM, 2 = LE without BOM
            static const char *const kWhat[3] = { "UTF-16 LE with BOM", "UTF-16 BE with BOM", "UTF-16 LE without BOM" };
            un = 0;
            if (m == 0) u[un++] = '\xFF', u[un++] = '\xFE';
            if (m == 1) u[un++] = '\xFE', u[un++] = '\xFF';
            for (k = 0; k < sizeof kText - 1; ++k) {
                if (m == 1) u[un++] = 0, u[un++] = kText[k];
                else u[un++] = kText[k], u[un++] = 0;
            }
            rc = ChrTransform(u, un, CHR_RESET, &o, &on, &in);
            CHECK(rc == CHR_UNREAD && !o && on == 0 && in.unread == m + 1 && !in.present, "%s: CHR_UNREAD, nothing to write (rc %d, unread %d)", kWhat[m], rc, in.unread);
            free(o), o = NULL;
            rc = ChrTransform(u, un, CHR_MARK_ONLY, &o, &on, &in);
            CHECK(rc == CHR_UNREAD && !o, "%s: the marker-only form refused too", kWhat[m]);
            free(o), o = NULL;
        }
        rc = ChrTransform(kNoHdr, sizeof kNoHdr - 1, CHR_RESET, &o, &on, &in);
        CHECK(rc == CHR_UNREAD && !o && in.unread == 4, "key lines but no section header: CHR_UNREAD (unread %d)", in.unread);
        free(o), o = NULL;
        rc = ChrTransform(kNotes, sizeof kNotes - 1, CHR_RESET, &o, &on, &in);
        CHECK(rc == CHR_OK && o && !strcmp(o, "; only notes\r\n\r\n# and a blank line\r\n[Randomizer]\r\nChancesReset=385\r\n"), "notes and blank lines only: the marker (as an empty file)");
        free(o), o = NULL;
        rc = ChrTransform(kBomOnly, sizeof kBomOnly - 1, CHR_RESET, &o, &on, &in);
        CHECK(rc == CHR_OK && o && !strcmp(o, "\xEF\xBB\xBF[Randomizer]\r\nChancesReset=385\r\n"), "a UTF-8 BOM alone: the marker");
        free(o), o = NULL;
    }
}
// finding 3 on files: a BOM file is reset (the copy is the original); an unsure file is left byte for byte without a marker, every start
static void TestBomFiles(void)
{
    static const char kBomUser[] = "\xEF\xBB\xBF[DropTable]\r\nHummer=40, 5, 1\r\n[SupplyWeights]\r\nDrink=50\r\n[Randomizer]\r\nItems=Off\r\n";
    static const char kStray[] = "[Randomizer]\r\nItems=Off\r\n[DropTable]\r\nHummer=40, 5, 1\r\n \xEF\xBB\xBF[DropFine]\r\nHummer.Drink=5\r\n";
    char ini[MAX_PATH], copy[MAX_PATH + 64], *a, *b;
    size_t an, bn;
    PathOf(ini, "chreset_bom.ini");
    sprintf(copy, "%s" CHR_COPY_SUFFIX, ini);
    Clean(ini), Put(ini, kBomUser, sizeof kBomUser - 1);
    Run(ini);
    a = Get(ini, &an), b = Get(copy, &bn);
    CHECK(a && b && g_chrResetThisStart && !memcmp(a, "\xEF\xBB\xBF[DropTable]\r\n", 16) && !strstr(a, "Hummer=40") && !strstr(a, "Drink=50\r\n") &&
          strstr(a, "ChancesReset=385") && bn == sizeof kBomUser - 1 && !memcmp(b, kBomUser, bn), "BOM file: reset, BOM kept, the copy is the original");
    free(a), free(b);
    Clean(ini), Put(ini, kStray, sizeof kStray - 1);
    Run(ini);
    a = Get(ini, &an);
    CHECK(a && an == sizeof kStray - 1 && !memcmp(a, kStray, an) && !ChrExists(copy) && !Temps(ini, 0) && !g_chrResetThisStart && strstr(g_log, "cannot be read as one"),
          "a header the parser would miss: the file byte for byte, no marker, no copy, said");
    free(a);
    Run(ini);
    CHECK(strstr(g_log, "tried again at the next start") && !g_chrResetThisStart, "... and the next start says it again (no marker was written)");
    {   // fix 2: a UTF-16 LE file (BOM) on disk: byte for byte, no marker, no copy, said; again at the next start
        static const char kText[] = "[DropTable]\r\nHummer=40, 5, 1\r\n";
        char u[2 * sizeof kText + 2];
        size_t k, un = 0;
        u[un++] = '\xFF', u[un++] = '\xFE';
        for (k = 0; k < sizeof kText - 1; ++k) u[un++] = kText[k], u[un++] = 0;
        Clean(ini), Put(ini, u, un);
        Run(ini);
        a = Get(ini, &an);
        CHECK(a && an == un && !memcmp(a, u, un) && !ChrExists(copy) && !Temps(ini, 0) && !g_chrResetThisStart && g_logN == 1 && strstr(g_log, "UTF-16") &&
              strstr(g_log, "no marker"), "UTF-16 file: byte for byte, no marker, no copy, one log line (%s)", g_log);
        free(a);
        Run(ini);
        a = Get(ini, &an);
        CHECK(a && an == un && !memcmp(a, u, un) && strstr(g_log, "UTF-16") && strstr(g_log, "tried again at the next start"), "... and the next start says it again");
        free(a);
    }
    Clean(ini);
}
// duplicates: the Windows ini API reads the FIRST copy of a section only, even for a key the first copy lacks, so a later copy
// left as it is cannot bring old numbers back (the reset rewrites the first copy)
static void TestDupApi(void)
{
    static const char kDup[] = "[DropTable]\r\nHummer=40, 5, 1\r\n[DropFine]\r\nWalter.Drink=9\r\n[Randomizer]\r\nItems=Off\r\n"
                               "[DropFine]\r\nHummer.Drink=5\r\n[SupplyWeights]\r\nClassTilt=0\r\nDrink=50\r\n[DropTable]\r\nHummer=70, 5, 1\r\nWalter=50, 1, 1\r\n";
    char ini[MAX_PATH], v[64];
    static char sec[8192];
    PathOf(ini, "chreset_dup.ini");
    Clean(ini), Put(ini, kDup, sizeof kDup - 1);
    Run(ini);
    CHECK(g_chrResetThisStart && strstr(g_log, "later copy"), "duplicates: reset, the later copies said in the log");
    CheckDefaults(ini, "duplicates (later copies ignored by the ini API)");
    GetPrivateProfileStringA("DropFine", "Hummer.Drink", "none", v, sizeof v, ini);
    CHECK(!strcmp(v, "none"), "a key only in the later [DropFine] copy is not read (got %s)", v);
    GetPrivateProfileStringA("DropTable", "Walter", "none", v, sizeof v, ini);
    CHECK(strcmp(v, "50, 1, 1") != 0, "the later [DropTable] copy's Walter row is not read (got %s)", v);
    CHECK(GetPrivateProfileSectionA("SupplyWeights", sec, sizeof sec, ini) > 0 && !strstr(sec, "Drink=50"), "[SupplyWeights] (one copy) reads the reset text");
    Clean(ini);
}
// finding 2: two game processes start together on one ini (this exe as children, each widening its read-to-replace window)
static int Child(const char *ini, int ms)
{
    strcpy(g_iniPath, ini);
    g_hookMs = ms;
    GetFullPathNameA(ini, sizeof g_dir, g_dir, NULL);
    ChrRunAtStart();
    printf("child %lu: %s\n", GetCurrentProcessId(), g_log);
    return g_chrResetThisStart ? 10 : 11;
}
static HANDLE Spawn(const char *ini, int ms)
{
    char exe[MAX_PATH], cmd[3 * MAX_PATH];
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    GetModuleFileNameA(NULL, exe, sizeof exe);
    sprintf(cmd, "\"%s\" --child \"%s\" %d", exe, ini, ms);
    memset(&si, 0, sizeof si), si.cb = sizeof si;
    if (!CreateProcessA(exe, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) return NULL;
    CloseHandle(pi.hThread);
    return pi.hProcess;
}
static void TestRace(void)
{
    char ini[MAX_PATH], copy[MAX_PATH + 64], *a, *b, *want = NULL;
    size_t an, bn, wn = 0;
    int it, okAll = 1, oneReset = 1, copyOk = 1, iniOk = 1, noTmp = 1;
    PathOf(ini, "chreset_race.ini");
    sprintf(copy, "%s" CHR_COPY_SUFFIX, ini);
    ChrTransform(kUser, sizeof kUser - 1, CHR_RESET, &want, &wn, NULL);
    for (it = 0; it < 6; ++it) {
        HANDLE h[2];
        DWORD x0 = 0, x1 = 0;
        Clean(ini), Put(ini, kUser, sizeof kUser - 1);
        h[0] = Spawn(ini, 150), h[1] = Spawn(ini, 150);
        if (!h[0] || !h[1]) {
            okAll = 0;
            break;
        }
        WaitForMultipleObjects(2, h, TRUE, 20000);
        GetExitCodeProcess(h[0], &x0), GetExitCodeProcess(h[1], &x1);
        CloseHandle(h[0]), CloseHandle(h[1]);
        oneReset &= (x0 == 10) + (x1 == 10) == 1 && (x0 == 11 || x1 == 11);
        a = Get(ini, &an), b = Get(copy, &bn);
        copyOk &= b && bn == sizeof kUser - 1 && !memcmp(b, kUser, bn);
        iniOk &= a && want && an == wn && !memcmp(a, want, an);
        noTmp &= !Temps(ini, 0);
        free(a), free(b);
    }
    CHECK(okAll, "race: the child processes started");
    CHECK(oneReset, "race: of two processes starting together exactly one resets, the other finds the marker (it waited for the lock)");
    CHECK(copyOk, "race: the copy %s is the ORIGINAL file byte for byte every time", CHR_COPY_SUFFIX);
    CHECK(iniOk && noTmp, "race: the ini is the one reset text, no temp left");
    {   // the lock held by another start for longer than CHR_LOCK_WAIT_MS: this start does nothing, the next one resets
        DWORD how = 0, x = 0, t0;
        HANDLE m, h;
        Clean(ini), Put(ini, kUser, sizeof kUser - 1);
        m = ChrLock(ini, &how);
        t0 = GetTickCount();
        h = Spawn(ini, 0);
        if (h) WaitForSingleObject(h, 20000), GetExitCodeProcess(h, &x), CloseHandle(h);
        a = Get(ini, &an);
        CHECK(m && x == 11 && GetTickCount() - t0 >= CHR_LOCK_WAIT_MS - 100 && a && an == sizeof kUser - 1 && !memcmp(a, kUser, an) && !ChrExists(copy) && !Temps(ini, 0),
              "race: a start that cannot take the lock in time changes nothing (exit %lu)", x);
        free(a);
        if (m) ReleaseMutex(m), CloseHandle(m);
        Run(ini);
        CHECK(g_chrResetThisStart && ChrExists(copy), "race: the next start (lock free) resets");
    }
    {   // the file changed between the read and the replace (a program without the lock): nothing, the copy deleted
        HANDLE h;
        Clean(ini), Put(ini, kUser, sizeof kUser - 1);
        h = Spawn(ini, 1500);
        Sleep(700);
        a = NULL;
        Put(ini, "[Randomizer]\r\nItems=Off\r\n[DropTable]\r\nHummer=1, 1, 1\r\n", 54);
        if (h) WaitForSingleObject(h, 20000), CloseHandle(h);
        a = Get(ini, &an);
        CHECK(a && an == 54 && !strstr(a, "ChancesReset") && !ChrExists(copy) && !Temps(ini, 0), "race: a file changed under the reset is left as the other writer made it, no copy");
        free(a);
    }
    free(want);
    Clean(ini);
}
// finding 4: the notice's clock (chances.inc CnRstNotice = ChrNoticeStep + the description line): shown for 12 s from the first ask, once
static void TestNotice(void)
{
    int st = 0;
    DWORD end = 0;
    g_chrSayPending = 1;
    CHECK(ChrNoticeStep(&st, &end, 1000) && st == 1, "notice: the first ask after a reset shows it");
    CHECK(!g_chrSayPending && !ChrSayTake(), "notice: ChrSayTake was used up by it (returns once, then never)");
    CHECK(ChrNoticeStep(&st, &end, 1000 + CHR_SAY_MS - 1), "notice: still shown at 11.999 s");
    CHECK(!ChrNoticeStep(&st, &end, 1000 + CHR_SAY_MS) && st == 2, "notice: gone at 12 s");
    g_chrSayPending = 1;  // (even if something set it again, the clock never asks twice)
    CHECK(!ChrNoticeStep(&st, &end, 1000 + CHR_SAY_MS + 5) && !ChrNoticeStep(&st, &end, 5000000) && g_chrSayPending, "notice: never again in this process");
    g_chrSayPending = 0, st = 0;
    CHECK(!ChrNoticeStep(&st, &end, 0xFFFFF000u) && st == 2, "notice: no reset this start: never shown");
    g_chrSayPending = 1, st = 0;
    CHECK(ChrNoticeStep(&st, &end, 0xFFFFF000u) && ChrNoticeStep(&st, &end, 0xFFFFF000u + 4000u) && !ChrNoticeStep(&st, &end, 0xFFFFF000u + CHR_SAY_MS),
          "notice: the 12 s survive GetTickCount's wrap");
    g_chrSayPending = 0;
}

int main(int argc, char **argv)
{
    char *s;
    if (argc > 3 && !strcmp(argv[1], "--child")) return Child(argv[2], atoi(argv[3]));
    GetFullPathNameA("out\\", sizeof g_dir, g_dir, NULL);
    CreateDirectoryA(g_dir, NULL);
    s = g_dir + strlen(g_dir);
    if (s > g_dir && s[-1] != '\\') strcat(g_dir, "\\");
    CHECK(strlen(CHR_SAY) <= 52, "the notice fits the help line budget (%u)", (unsigned)strlen(CHR_SAY));
    TestTransform();
    TestEolAndEdges();
    TestSwitchesKept();
    TestFiles();
    TestBomAndHeaders();
    TestBomFiles();
    TestDupApi();
    TestRace();
    TestNotice();
    if (argc > 1) TestReal(argv[1]);
    printf("chreset_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
