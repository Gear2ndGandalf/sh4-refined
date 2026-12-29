// v3.105.0 PLACES: native test of a pack's place lists. The program lies at 0x400000 and its big array covers the game's data
// (.data 0x615000.. and the few cells of the running game), so src\places.inc, src\custom.inc's re-read and the real pieces of
// rzmon.inc / rzlooks.inc (test\places_slice.py) work on the stock exe's bytes at their own addresses.
// Covers: a good file; every kind of bad file (cut, another exe, wrong old bytes, outside, pointer / code / type / tag words, NaN,
// huge, 10 MB, a million lines, UTF-16, lines twice ..); random files; taken back to the byte; Spawn Site Off and On, Enemies;
// the pack changed while a room is loaded. build: test\build_places_test.cmd (needs places_slice.py's output).
#define PLC_TEST  // custom.inc: PlcReload at the re-read
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "../src/wideart_sim.h"

// ---- the dll's parts custom.inc uses (stubs)
#define OWN_DIR "SH4Refined"
static HMODULE g_exe = (HMODULE)0x400000;  // (cheats.inc checks it: the game exe)
static HMODULE g_self;  // v3.69 fix 1 (CHE-001): Refined's own dll (cheats.inc CheDeny); NULL until the test sets it
static char g_dir[MAX_PATH], g_iniPath[MAX_PATH], g_wartDir[MAX_PATH];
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
static int g_rsGen;  //  // v3.69 fix 2: randomizer.inc's restart generation (cheats.inc re-arms its value cheats when it moves)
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
#include "../src/u8path.inc"  // v3.72 MERGE: custom.inc / cheats.inc open by UTF-8 path (UN372)
#include "../src/custom_sim.h"
#include "../src/custom.inc"
// v3.70 P2: handshake.inc's hooks are not under test here (test\handshake_test.c: the formats)
static void HsNotesReset(void) {}
static void HsNote(const char *kind, int layer, const char *key, const char *path, unsigned long long size, long long mtime, const char *result, const char *detail) { (void)kind; (void)layer; (void)key; (void)path; (void)size; (void)mtime; (void)result; (void)detail; }
static void HsNoteOffPack(const char *name, const char *why) { (void)name; (void)why; }
static long long HsUnixOf(const FILETIME *ft) { (void)ft; return 0; }
static void HsScanDone(void) {}
static void HsMarkRefused(const char *path, unsigned long long size, long long mtime, const char *why) { (void)path; (void)size; (void)mtime; (void)why; }  // v3.70 MERGE
static void HsNoteFile(const char *kind, int layer, const char *key, const char *path, const char *result, const char *detail) { (void)kind; (void)layer; (void)key; (void)path; (void)result; (void)detail; }  // v3.70 MERGE
#include "../src/cheats.inc"
// ---- the game: its data at its own addresses (this array lies over them), the Randomizer's rules
#include <math.h>
#include "../src/spawnsite_sim.h"
#include "../src/rzlooks_sim.h"
#include "../src/rzmon_sim.h"
static __declspec(align(4096)) unsigned char g_image[0x1000000];
static char g_exePath[MAX_PATH] = "sh4.exe";
#define LogAnomaly(area, ...) (Log("ANOMALY: " area ": " __VA_ARGS__))
static RzPatchStack g_rzStack;
static unsigned RzScript(int stage, int visit) { return *(const DWORD *)(ULONG_PTR)((visit ? 0x6553D8u : 0x6553A4u) + 4u * (unsigned)stage); }
#define PLC_TEST_EXE g_exePath
#include "../src/places.inc"
static const RzWin *RzWindow(void)
{
    static RzWin w;
    w.base = (const unsigned char *)(ULONG_PTR)RZ_DATA_LO, w.lo = RZ_DATA_LO, w.hi = RZ_SCRIPT_HI;
    return &w;
}
// ---- what the slices call (the floor is where the point is; a site is always found, at kSite)
#define ENM_STAGE g_stage
#define ENM_DOGS_AWAKE 1
#define RZ_PERVISIT_ON() 0
static int g_stage, g_ssOnT, g_sites, g_recMoves;
static const float kSite[3] = { 111.0f, 5.0f, 222.0f };
static RmScan g_rmScan[2];
static RmPatchStack g_rmStack;
static int g_rmLeft, g_ssRmMoved, g_ssRmKept, g_ssGhostsOk;
static volatile LONG g_rmQuotaAnom, g_rzgQuota, g_rzgQuotaAnom, g_rzgMode = RZG_SPOTS, g_rzSeed = 7;
static int g_rzlFirstSaid = 1, g_rzgCtSaid, g_rzgRooms, g_rzgVictims, g_rzgMoved, g_rzgFar, g_rzgRecMoved, g_rzgKept, g_rzgRecKept, g_rzgLeft, g_rzgFail, g_ecVicAtSave;
static int SsOn(void) { return g_ssOnT; }
static int EnmFinite3(const float *p) { return _finite(p[0]) && _finite(p[1]) && _finite(p[2]); }
static int EnmSpotTest(const float *base, float *cand, int how, float f) { (void)base, (void)cand, (void)how, (void)f; return ENM_SPOT_OK; }
static BYTE *RmRecLive(unsigned id) { (void)id; return NULL; }
static int SsMonSite(int stage, int half, int room, const RmSlot *s, int type, int bossRoom, int released, int away, float hover, float *site, int *keep)
{
    (void)stage, (void)half, (void)room, (void)s, (void)type, (void)bossRoom, (void)released, (void)away, (void)hover;
    *keep = 0, ++g_sites, ++g_ssRmMoved;
    memcpy(site, kSite, 12);
    return 1;
}
static int SsMonRecMove(unsigned id, int stage, int room, int type, int variant, const float *site) { (void)id, (void)stage, (void)room, (void)type, (void)variant, (void)site; return ++g_recMoves; }
static void SsMonRoomSay(int stage, int room) { (void)stage, (void)room; }
static int RzlFnsOk(void) { return 1; }
static void RzlFirstLoad(int stage, int room) { (void)stage, (void)room; }
static int RzlCt7700(void) { return 0; }
static void EnmPlayerPos(float *pp, int atLoad) { (void)atLoad; pp[0] = pp[1] = pp[2] = 0.0f; }
static unsigned RzVisitSalt(int stage, int room) { (void)stage, (void)room; return 0; }
enum { WV_FIRST, WV_LOAD };
static int WvKind(void) { return WV_FIRST; }
static int RzlGhostRec(unsigned id, int stage, int room, const float *spot, int move, float *keptAt) { (void)id, (void)stage, (void)room, (void)spot, (void)move, (void)keptAt; return RZG_REC_NONE; }
static int RzlFloorAt(const float *pos, float *y) { *y = pos[1]; return 1; }
static int EcVictimRecAt(unsigned id, int stage, int room, float *at) { (void)id, (void)stage, (void)room, (void)at; return 0; }
static int RzlSpotTest(void *ctx, const float *base, float *cand) { (void)ctx, (void)base, (void)cand; return 1; }
static void SsTake(const float *p) { (void)p; }
static int SsGhostSite(int stage, int half, int room, int n, int kind, const float *base, float hover, const float (*ghosts)[3], int nGhosts, float *out, int *why)
{
    (void)stage, (void)half, (void)room, (void)n, (void)kind, (void)base, (void)hover, (void)ghosts, (void)nGhosts, (void)why;
    memcpy(out, kSite, 12);
    return 1;
}
static int RzAddPatch(int d, unsigned va, unsigned stock, unsigned now) { return RzStackAdd(&g_rzStack, d, (unsigned *)(ULONG_PTR)va, stock, now); }
#include "out/places_slice.inc"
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
#define CHECK(c, ...) \
    (++g_checks, (c) ? (void)0 : (void)(++g_fails, printf("FAIL line %d: ", __LINE__), printf(__VA_ARGS__), printf("\n")))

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
static int Has(const char *s) { return strstr(g_logBuf, s) != NULL; }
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

// ---------------------------------------------------------------- the stock exe's data, a copy of it, the files
#define DLO 0x618000u
#define DN (0x6A7000u - DLO)
static BYTE g_stock[DN], g_was[DN];
static BYTE *g_exe0;
static unsigned g_exeN;
static PlcU64 g_exeH;
static BYTE *At(unsigned va) { return (BYTE *)(ULONG_PTR)va; }
static float F(unsigned va) { float x; memcpy(&x, At(va), 4); return x; }
static unsigned U(unsigned va) { unsigned x; memcpy(&x, At(va), 4); return x; }
static int Same(const BYTE *with) { return !memcmp(At(DLO), with, DN); }
static int LoadStock(void)
{
    HANDLE f = CreateFileA(g_exePath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    DWORD n = 0;
    unsigned pe, i, so, ns;
    if (f == INVALID_HANDLE_VALUE) return 0;
    g_exeN = GetFileSize(f, NULL), g_exe0 = (BYTE *)malloc(g_exeN);
    ReadFile(f, g_exe0, g_exeN, &n, NULL), CloseHandle(f);
    g_exeH = PlcFnv(PLC_FNV0, g_exe0, g_exeN);
    if ((ULONG_PTR)g_image > DLO || (ULONG_PTR)g_image + sizeof g_image < 0x13D8200u) return printf("the array does not cover the game's data (%p)\n", g_image), 0;
    memcpy(&pe, g_exe0 + 0x3C, 4), ns = *(WORD *)(g_exe0 + pe + 6), so = pe + 24 + *(WORD *)(g_exe0 + pe + 20);
    for (i = 0; i < ns; ++i) {
        const IMAGE_SECTION_HEADER *s = (const IMAGE_SECTION_HEADER *)(g_exe0 + so + 40 * i);
        const unsigned va = 0x400000u + s->VirtualAddress, sz = s->SizeOfRawData;
        if (!memcmp(s->Name, ".data\0", 6) && va < DLO && va + sz > DLO) memcpy(At(DLO), g_exe0 + s->PointerToRawData + (DLO - va), va + sz - DLO);
    }
    memcpy(g_stock, At(DLO), DN);
    return U(0x6553A4u) == 0x655420u;
}
static char g_txt[8 << 20];
static unsigned g_txtN;
static const char kHead[] = "sh4patch 1\nexe 2793472 4e657c292036af18\n";
static void Seal(void)  // the end line of what stands in g_txt
{
    unsigned i, lines = 0;
    for (i = 0; i < g_txtN; ++i) lines += g_txt[i] == '\n';
    g_txtN += sprintf_s(g_txt + g_txtN, 64, "end %u %016llx\n", lines, PlcFnv(PLC_FNV0, (const BYTE *)g_txt, g_txtN));
}
static void Text(const char *lines)  // a whole file with these lines between the head and the end
{
    strcpy_s(g_txt, sizeof g_txt, kHead), strcat_s(g_txt, sizeof g_txt, lines);
    g_txtN = (unsigned)strlen(g_txt);
    Seal();
}
static char g_ln[8][256];
static int g_lnI;
static const char *Ln(unsigned va, float now, float was)  // one line for one number
{
    char *s = g_ln[g_lnI++ & 7];
    const BYTE *a = (const BYTE *)&now, *b = (const BYTE *)&was;
    sprintf_s(s, 256, "%08X 04 %02X%02X%02X%02X %02X%02X%02X%02X\n", va, a[0], a[1], a[2], a[3], b[0], b[1], b[2], b[3]);
    return s;
}
static const char *LnU(unsigned va, unsigned now) { float a; memcpy(&a, &now, 4); return Ln(va, a, F(va)); }
static void Save(const char *rel)  // g_txt into the scratch root
{
    static int s_t;
    char p[MAX_PATH];
    HANDLE f;
    DWORD w;
    FILETIME ft = { 0, 0x01DC0000 };
    ft.dwLowDateTime = (DWORD)++s_t * 10000000u;  // (a time of its own for every write)
    sprintf_s(p, sizeof p, "%s%s", g_root, rel);
    f = CreateFileA(p, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) {
        CHECK(0, "cannot write %s", p);
        return;
    }
    WriteFile(f, g_txt, g_txtN, &w, NULL), SetFileTime(f, NULL, NULL, &ft), CloseHandle(f);
}
static void Del(const char *rel) { char p[MAX_PATH]; sprintf_s(p, sizeof p, "%s%s", g_root, rel); DeleteFileA(p); }
static void Pack(const char *name)  // Options > Custom Content > Packs, then the next frame end
{
    WritePrivateProfileStringA("Content", "Pack", name, g_iniPath);
    WritePrivateProfileStringA(NULL, NULL, NULL, g_iniPath);
    g_logLen = 0, g_logBuf[0] = 0;
    g_cuRescanAsk = 2;
    CuRescanNow(), g_cuStartSync = 0;  // (as the real re-read's end)
}
#define A1 "SH4Refined\\custom\\Pack A\\places\\one.patch.txt"
#define A2 "SH4Refined\\custom\\Pack A\\places\\two.patch.txt"
#define B1 "SH4Refined\\custom\\Pack B\\places\\b.patch.txt"
// SH4 Unreal's own file of step 0 (its example mod 03: the first dog of the ticket hall, 2:4), byte for byte
static const char kDog[] = "sh4patch 1\nexe 2793472 4e657c292036af18\n# 03_small_changes: room/subway/ticket_hall objects[2].place.value\n"
    "# 03_small_changes: room/subway/ticket_hall objects[2].turn\n0067FFE6 02 8CC2 48C3\n0067FFED 03 803B45 006144\n0067FFF8 04 DB0F4940 C3F5C83F\nend 7 ca3f792b0637c873\n";
#define DOG 0x67FFE4u   // its x word; y, z behind it, its turn at 0x67FFF8
static void Dog(void) { memcpy(g_txt, kDog, g_txtN = sizeof kDog - 1); }

// ---------------------------------------------------------------- the rules alone
static PlcMap *g_m;
static PlcWord g_w[20000];
static int Judge(PlcResult *r) { return PlcParse((const BYTE *)g_txt, g_txtN, g_exeN, g_exeH, PLC_MEM, g_m, g_w, 20000, r); }
static void Bad(const char *what, int why)  // g_txt is refused for this reason, by the rules and by the reader; not one byte is written
{
    PlcResult r;
    CHECK(!Judge(&r) && r.why == why && !r.n, "%s: refused as %d, got %d (line %d)", what, why, r.why, r.line);
    Save(A1);
    Pack("Pack A");
    CHECK(Has("refused, nothing of it is written") && Has(kPlcWhy[why]) && Count("one.patch.txt") == 1, "%s: one plain line: %s", what, g_logBuf);
    CHECK(Same(g_stock) && !g_plcN && !g_plcMap && !g_plcW, "%s: nothing written, nothing kept", what);
}
static void TestMap(void)
{
    unsigned start[PLC_STARTS], va;
    int i, v, n = 0, bad = 0, slots = 0;
    static RmScan sc;
    for (i = 0; i < PLC_STARTS; ++i) start[i] = RzScript(i % 13, i / 13);
    g_m = (PlcMap *)malloc(sizeof *g_m);
    CHECK(PlcMapMake(g_m, PLC_MEM, start, PLC_STARTS), "the stock scripts are walked");
    for (va = PLC_LO; va < PLC_HI; va += 4) {
        const int f = PlcField(g_m, va);
        if (!f) continue;
        ++n;
        if (f & 1) bad += U(va - 4) != 0x00010009u;
        else bad += U(va - 4) != 0x00040008u && U(va - 8) != 0x00040008u && U(va - 12) != 0x00040008u;
        bad += !_finite(F(va)) || fabsf(F(va)) > (f & 1 ? PLC_TURN_MAX : PLC_PLACE_MAX);
    }
    CHECK(!bad && n == 3 * g_m->places + g_m->turns, "every field stands behind its tag and the game's own numbers are inside the limits (%d bad of %d)", bad, n);
    for (i = 2; i <= 8; ++i)
        for (v = 0; v < 2; ++v) {
            int k;
            RmScanScript2(RzWindow(), RzScript(i, v), i, 1, &sc);
            for (k = 0; k < sc.n; ++k, ++slots) bad += !PlcField(g_m, sc.s[k].yVa) || PlcField(g_m, sc.s[k].yVa) != PlcField(g_m, sc.s[k].yVa - 4);
        }
    CHECK(slots > 200 && !bad, "every enemy placement of the Randomizer's scan is a place here (%d)", slots);
    start[3] = 0x5B7000u;
    CHECK(!PlcMapMake(g_m, PLC_MEM, start, PLC_STARTS), "a table entry outside the scripts: no map");
    start[3] = RzScript(3, 0);
    PlcMapMake(g_m, PLC_MEM, start, PLC_STARTS);
    printf("room scripts: %d objects, %d places, %d turns\n", g_m->objects, g_m->places, g_m->turns);
}
static void TestBad(void)
{
    static const unsigned kOut[] = { 0x00401000u, 0x006182F4u, 0x006553A4u, 0x0065541Cu, 0x00655584u, 0x00694B78u, 0x10A0A78u, 0xFFFFFFFCu, 0u };
    PlcResult r;
    char s[300];
    unsigned i, k;
    Dog(), g_txtN -= 23, Bad("cut: no end line", PLC_CUT);
    Dog(), g_txtN -= 26, Bad("cut in the last change", PLC_CUT);
    Dog(), g_txtN -= 1, Bad("cut: the last line feed", PLC_CUT);
    Dog(), g_txtN = 130, Bad("cut in the middle", PLC_CUT);
    g_txtN = 0, Bad("empty", PLC_HEAD);
    Dog(), g_txt[9] = '2', Bad("another version", PLC_HEAD);
    Dog(), g_txt[15] = '3', Bad("another exe size", PLC_EXE);
    Dog(), g_txt[24] = '5', Bad("another exe mark", PLC_EXE);
    Dog(), g_txt[14] = 'x', Bad("no exe size", PLC_EXELINE);
    Dog(), g_txt[60] = 'x', Bad("changed after it was written", PLC_SUM);
    Dog(), memcpy(strstr(g_txt, "end 7"), "end 8", 5), Bad("a wrong count", PLC_COUNT);
    Dog(), memcpy(strstr(g_txt, "end 7"), "end x", 5), Bad("no count", PLC_ENDLINE);
    Dog(), memcpy(g_txt + g_txtN, "# more\n", 7), g_txtN += 7, Bad("a line behind the end", PLC_BEHIND);
    Dog(), g_txt[60] = 0, Bad("a zero byte", PLC_ZERO);
    // UTF-16 (with and without its mark), CR LF
    Dog();
    for (i = g_txtN; i-- > 0;) g_txt[2 * i] = g_txt[i], g_txt[2 * i + 1] = 0;
    g_txtN *= 2, Bad("UTF-16", PLC_HEAD);
    memmove(g_txt + 2, g_txt, g_txtN), memcpy(g_txt, "\xFF\xFE", 2), g_txtN += 2, Bad("UTF-16 with its mark", PLC_HEAD);
    for (i = k = 0; i < sizeof kDog - 1; ++i) {
        if (kDog[i] == '\n') g_txt[k++] = '\r';
        g_txt[k++] = kDog[i];
    }
    g_txtN = k, Bad("CR LF", PLC_HEAD);
    // addresses
    for (i = 0; i < sizeof kOut / sizeof kOut[0]; ++i) {
        sprintf_s(s, sizeof s, "%08X 04 00000000 00000000\n", kOut[i]);
        Text(s), Bad(s, PLC_FIELD);
    }
    Text(LnU(DOG - 4, 0x00040008u ^ 1u)), Bad("the tag word of a place", PLC_FIELD);
    Text(LnU(DOG + 12, 0)), Bad("the fourth word of a place", PLC_FIELD);
    for (i = 0, k = 0; i < PLC_HI - PLC_LO && k < 7; i += 4) {  // the numbers behind the other commands
        static const unsigned kTag[7] = { 0x00010001u, 0x00010002u, 0x00010007u, 0x0001000Bu, 0x00010018u, 0x0001001Bu, 0x00030015u };
        if (U(PLC_LO + i) != kTag[k]) continue;
        sprintf_s(s, sizeof s, "behind command %08X", kTag[k]);
        Text(LnU(PLC_LO + i + 4, U(PLC_LO + i + 4) ^ 1u)), Bad(s, PLC_FIELD);
        ++k, i = 0;
    }
    CHECK(k == 7, "seven other commands were tried");
    sprintf_s(s, sizeof s, "%s%08X 08 0000000000000000 000061440000803F\n", LnU(DOG, 0xC28C0000u), DOG + 8);
    Text(s), Bad("a good line, then one that runs out of its field", PLC_FIELD);
    // forms
    Text("0067FFE4 4 00000000 000048C3\nx\n"), Bad("a line that is nothing", PLC_FORM);
    Text("0067FFE4 04 000000 000048C3\n"), Bad("too few bytes", PLC_FORM);
    Text("0067FFE4 00  \n"), Bad("no bytes", PLC_FORM);
    Text("0067FFE4 1001 00 00\n"), Bad("too long", PLC_FORM);
    Text("0067FFE4 04 0000000G 000048C3\n"), Bad("no hex", PLC_FORM);
    Text("67FFE4 04 00000000 000048C3\n"), Bad("a short address", PLC_FORM);
    Text("0067FFE4 04 00000000 000048C3 \n"), Bad("something behind the bytes", PLC_FORM);
    // numbers
    Text(LnU(DOG, 0x7FC00000u)), Bad("NaN", PLC_NUMBER);
    Text(LnU(DOG, 0xFF800000u)), Bad("minus infinity", PLC_NUMBER);
    Text("0067FFE7 01 7F C3\n0067FFFB 01 7F 3F\n"), Bad("infinity by its last byte", PLC_FAR);
    Text("0067FFE6 02 807F 48C3\n"), Bad("infinity by its last two bytes", PLC_NUMBER);
    Text(Ln(DOG, 100001.0f, -200.0f)), Bad("a place outside the world", PLC_FAR);
    Text(Ln(DOG + 8, -1e30f, 900.0f)), Bad("a huge place", PLC_FAR);
    Text(LnU(DOG + 20, 0x43340000u)), Bad("a turn of 180 (radians)", PLC_FAR);
    // old bytes, lines twice, order
    Text(Ln(DOG, -70.0f, -201.0f)), Bad("other old bytes", PLC_OLD);
    sprintf_s(s, sizeof s, "%s%s", Ln(DOG, -70.0f, -200.0f), Ln(DOG + 8, 3000.0f, 901.0f));
    Text(s), Bad("a good line, then other old bytes", PLC_OLD);
    sprintf_s(s, sizeof s, "%s%s", Ln(DOG, -70.0f, -200.0f), Ln(DOG, -70.0f, -200.0f));
    Text(s), Bad("a line twice", PLC_ORDER);
    Text("0067FFE4 04 00008CC2 000048C3\n0067FFE6 02 8CC2 48C3\n"), Bad("lines that overlap", PLC_ORDER);
    sprintf_s(s, sizeof s, "%s%s", Ln(DOG + 8, 3000.0f, 900.0f), Ln(DOG, -70.0f, -200.0f));
    Text(s), Bad("not in order", PLC_ORDER);
    // size
    strcpy_s(g_txt, sizeof g_txt, kHead);
    for (g_txtN = (unsigned)strlen(g_txt), i = 0; i < 1000000; ++i) g_txt[g_txtN++] = '#', g_txt[g_txtN++] = '\n';
    Seal(), CHECK(g_txtN < PLC_FILE_MAX, "(under the size limit)"), Bad("a million lines", PLC_LINES);
    memset(g_txt, '#', sizeof g_txt), memcpy(g_txt, kHead, sizeof kHead - 1), g_txtN = PLC_FILE_MAX + 1, Bad("one byte over 2 MB", PLC_BIG);
    {   // 10 MB: never read (nobody may open it here: a reader that tried would say so)
        char p[MAX_PATH];
        HANDLE f;
        Save(A1), sprintf_s(p, sizeof p, "%s%s", g_root, A1);
        f = CreateFileA(p, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        SetFilePointer(f, 10 << 20, NULL, FILE_BEGIN), SetEndOfFile(f), FlushFileBuffers(f), CloseHandle(f);
        f = CreateFileA(p, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
        Pack("Pack A");
        CloseHandle(f);
        CHECK(Has(kPlcWhy[PLC_BIG]) && Same(g_stock), "10 MB: %s", g_logBuf);
    }
    Text("# nothing\n"), CHECK(Judge(&r) && r.n == 0, "a file without a change is good and does nothing");
}
static void TestRandom(void)  // files made of the good one with a few bytes changed (sealed again), and of made-up lines
{
    static BYTE mem[PLC_HI - PLC_LO], was[PLC_HI - PLC_LO];
    unsigned seed = 12345, t, i, good = 0, wrong = 0;
    PlcResult r;
#define RND(n) ((seed = seed * 1664525u + 1013904223u) >> 8, (seed >> 8) % (unsigned)(n))
    memcpy(was, PLC_MEM, sizeof was);
    for (t = 0; t < 60000; ++t) {
        static PlcMap m2;
        if (t & 1) {
            Dog(), g_txtN -= 23;
            for (i = 1 + RND(4); i; --i) g_txt[126 + RND(g_txtN - 126)] = "0123456789ABCDEF \n#"[RND(3) ? RND(16) : RND(19)];
        } else {
            unsigned va = PLC_LO + RND(sizeof was - 64);
            memcpy(g_txt, kHead, g_txtN = sizeof kHead - 1);
            for (i = 1 + RND(3); i; --i) {
                unsigned l = 1 + RND(6), j;
                while (RND(8) && va < PLC_HI - 16 && !PlcField(g_m, va & ~3u)) ++va;
                g_txtN += sprintf_s(g_txt + g_txtN, 64, "%08X %02X ", va, l);
                for (j = 0; j < l; ++j) g_txtN += sprintf_s(g_txt + g_txtN, 64, "%02X", RND(256));
                g_txt[g_txtN++] = ' ';
                for (j = 0; j < l; ++j) g_txtN += sprintf_s(g_txt + g_txtN, 64, "%02X", va + j < PLC_HI ? was[va + j - PLC_LO] : 0);
                g_txt[g_txtN++] = '\n', va += l + RND(9);
            }
        }
        Seal();
        if (!Judge(&r)) continue;
        ++good;
        memcpy(mem, was, sizeof mem), m2 = *g_m;
        PlcWrite(mem, &m2, g_w, r.n);
        for (i = 0; i < sizeof mem; i += 4)
            if (memcmp(mem + i, was + i, 4)) {
                float x;
                memcpy(&x, mem + i, 4);
                wrong += !PlcField(g_m, PLC_LO + i) || !_finite(x) || fabsf(x) > PLC_PLACE_MAX;
            }
        wrong += PlcBack(mem, g_w, r.n) != 0 || memcmp(mem, was, sizeof mem);
    }
    CHECK(good > 2000 && !wrong, "%u random files taken of %u: only places, finite, in the world, and back to the byte (%u wrong)", good, t, wrong);
    printf("random files: %u of %u taken\n", good, t);
}

// ---------------------------------------------------------------- the reader: a pack On, Off, changed
static int DogMoved(void) { return F(DOG) == -70.0f && F(DOG + 4) == 0.0f && F(DOG + 8) == 3000.0f && U(DOG + 20) == 0x40490FDBu; }
static int OnlyDog(void)  // everything else as in the stock exe
{
    memcpy(g_was, At(DLO), DN);
    memcpy(g_was + (DOG - DLO), g_stock + (DOG - DLO), 12), memcpy(g_was + (DOG + 20 - DLO), g_stock + (DOG + 20 - DLO), 4);
    return !memcmp(g_was, g_stock, DN);
}
static void TestPack(void)
{
    char s[400];
    Del(A1);
    Pack("Pack A");
    CHECK(!Has("places:") && !g_plcMap && !g_plcW && !g_plcKey && Same(g_stock) && !PlcHolds(DOG), "no file: not a line, not a byte: %s", g_logBuf);
    CHECK(F(DOG) == -200.0f && F(DOG + 8) == 900.0f, "the dog's stock place");
    Dog(), Save(A1), Pack("Pack A");
    CHECK(Has("Pack A\\places\\one.patch.txt: taken: 3 number(s) of 1 thing(s) changed") && Count("places:") == 1, "taken, one line: %s", g_logBuf);
    CHECK(DogMoved() && OnlyDog(), "the dog stands at its new place, nothing else changed");
    CHECK(PlcHolds(DOG) && PlcHolds(DOG + 4) && !PlcHolds(DOG - 4) && !PlcHolds(0x655438u), "the dog is held, others are not");
    Pack("Pack A");
    CHECK(!Has("places:") && DogMoved(), "the same files again: nothing read, no line");
    Pack("");
    CHECK(Has("places: taken back (the pack was changed): 3 number(s)") && Same(g_stock) && !g_plcMap, "the pack Off: back to the byte: %s", g_logBuf);
    Pack("Pack A"), CHECK(DogMoved(), "On again");
    // the file itself is changed; then it is bad; then it is gone
    Text(Ln(DOG, 50.0f, -200.0f)), Save(A1), Pack("Pack A");
    CHECK(F(DOG) == 50.0f && F(DOG + 8) == 900.0f && Has("taken back") && Has("taken: 1 number"), "the new file over the stock places: %s", g_logBuf);
    Text(Ln(DOG, 60.0f, 50.0f)), Save(A1), Pack("Pack A");
    CHECK(Same(g_stock) && Has(kPlcWhy[PLC_OLD]), "a file made for our own changed bytes is refused: the old one is taken back first");
    Dog(), Save(A1), Pack("Pack A"), CHECK(DogMoved(), "good again");
    Del(A1), Pack("Pack A"), CHECK(Same(g_stock), "the file is gone: back to the byte");
    // another pack; two files in one pack
    Dog(), Save(A1), Pack("Pack A");
    Text(Ln(DOG + 8, 500.0f, 900.0f)), Save(B1), Pack("Pack B");
    CHECK(F(DOG) == -200.0f && F(DOG + 8) == 500.0f && F(DOG + 20) != 3.1415927f, "another pack: the first one's places are gone, the second one's are in");
    sprintf_s(s, sizeof s, "%s", Ln(0x67FFE4u, -71.0f, -70.0f));
    Text(s), Save(A2), Pack("Pack A");
    CHECK(DogMoved() && Has("two.patch.txt: refused") && Has(kPlcWhy[PLC_TAKEN]), "two files of a pack for one place: the first A..Z holds: %s", g_logBuf);
    Del(A2);
    // another writer
    Pack("Pack A"), CHECK(DogMoved() && OnlyDog(), "one file again");
    *(float *)At(DOG) = 1234.0f;
    Pack("");
    CHECK(F(DOG) == 1234.0f && F(DOG + 8) == 900.0f && U(DOG + 20) == 0x3FC8F5C3u && Has("2 number(s); some were changed by another writer"), "another writer's word stays, the rest goes back: %s", g_logBuf);
    Pack("Pack A");
    CHECK(F(DOG) == 1234.0f && F(DOG + 8) == 900.0f && Has(kPlcWhy[PLC_OLD]), "and the file is refused whole over it");
    *(float *)At(DOG) = -200.0f;
    Pack(""), CHECK(Same(g_stock), "stock again");
    // while a room is being built nothing is touched; the frame after it is
    g_rzStack.depth = 1, Pack("Pack A");
    CHECK(Same(g_stock) && g_cuRescanAsk == 1, "a room under construction: later");
    g_rzStack.depth = 0, CuRescanNow(), CHECK(DogMoved(), "at the next frame end");
    // the dll's end; the exe is not stock
    PlcEnd(), CHECK(Same(g_stock) && !g_plcN, "the dll's end: back to the byte");
    PlcTakeBack();  // (the real end leaves the memory to Windows)
    g_plcKey = 1, Pack("");
    *(unsigned *)At(0x6553A4u + 8u) = 0x5B7000u;
    Pack("Pack A"), CHECK(Has("the room tables are not the game's own") && F(DOG) == -200.0f && !g_plcMap, "a table of another mod: not read: %s", g_logBuf);
    *(unsigned *)At(0x6553A4u + 8u) = 0x67EF60u;
    Pack(""), CHECK(Same(g_stock), "stock at the end");
}

// ---------------------------------------------------------------- the Randomizer over a pack's places
static int DogSlot(int *room, int *idx, int *m)  // the dog's slot in the scan; it and eight more of the stage (its room has only the dog)
{
    int i, at = -1;
    for (i = 0; i < g_rmScan[0].n; ++i)
        if (g_rmScan[0].s[i].yVa == DOG + 4u) at = i;
    if (at < 0) return -1;
    *room = g_rmScan[0].s[at].room, *m = 0;
    for (i = 0; i < g_rmScan[0].n; ++i)
        if (i == at || (i < at ? *m < 4 : *m < 9)) idx[(*m)++] = i;
    return at;
}
static int AtSite(unsigned va) { return !memcmp(At(va), kSite, 12); }
static void TestSites(void)
{
    int idx[RM_ROOM_MAX], m = 0, room = 0, at, k, d, others = 0;
    static RmPick pick[RM_ROOM_MAX];
    static RmRec rec[RM_ROOM_MAX];
    unsigned char floorOk[RM_ROOM_MAX] = { 0 }, sited[RM_ROOM_MAX];
    float floorY[RM_ROOM_MAX] = { 0 }, site[RM_ROOM_MAX][3];
    static RmPlanIn in;
    const RmSlot *dog;
    g_stage = 2;
    RmScanScript2(RzWindow(), RzScript(2, 0), 2, 1, &g_rmScan[0]);  // the scan stands before the pack comes (the room is loaded)
    RmScanScript2(RzWindow(), RzScript(2, 1), 2, 1, &g_rmScan[1]);
    at = DogSlot(&room, idx, &m);
    CHECK(at >= 0 && room == 4 && m > 1, "the dog of 2:4 is a source of the Randomizer (%d of %d in room %d)", at, m, room);
    if (at < 0) return;
    dog = &g_rmScan[0].s[at];
    // Spawn Site without a pack: every enemy at a site; back to the byte
    d = RmStackPush(&g_rmStack), RmSitesStock(2, 0, room, d, 0, idx, m);
    CHECK(AtSite(DOG) && g_sites == m, "no pack: Spawn Site moves them all, the dog too");
    CHECK(!RmStackPop(&g_rmStack, d) && Same(g_stock), "and puts all back");
    // the pack comes while the room is loaded
    Dog(), Save(A1), Pack("Pack A");
    CHECK(DogMoved() && dog->pos[0] == -70.0f && dog->pos[2] == 3000.0f, "the scan in hand knows the pack's place at once");
    memcpy(g_was, At(DLO), DN);
    g_sites = g_recMoves = 0, g_logLen = 0, g_logBuf[0] = 0;
    d = RmStackPush(&g_rmStack), RmSitesStock(2, 0, room, d, 0, idx, m);
    CHECK(DogMoved() && g_sites == m - 1 && g_recMoves == m - 1, "Spawn Site On (Enemies Off): the pack's dog stays, the other %d move", m - 1);
    for (k = 0; k < m; ++k) others += idx[k] != at && AtSite(g_rmScan[0].s[idx[k]].yVa - 4u);
    CHECK(others == m - 1 && Has("room 2:4: 1 enemy(ies) placed by a pack") && !Has("ANOMALY"), "the others are at their sites: %s", g_logBuf);
    CHECK(!RmStackPop(&g_rmStack, d) && Same(g_was), "back to the pack's bytes, not the stock ones");
    // Enemies On: another enemy at the dog's place; Spawn Site Off, then On
    for (g_ssOnT = 0; g_ssOnT < 2; ++g_ssOnT) {
        int n, ok = 1, dk = 0;
        memset(pick, 0, sizeof pick), memset(rec, 0, sizeof rec), memset(sited, 0, sizeof sited);
        for (k = 0; k < m; ++k) pick[k].type = 0x08, rec[k].type = -1, dk = idx[k] == at ? k : dk;
        SiteBlock(2, 0, room, 0, idx, m, pick, rec, floorOk, floorY, in, site, sited);
        for (k = 0, n = 0; k < m; ++k) n += sited[k];
        CHECK(!sited[dk] && n == (g_ssOnT ? m - 1 : 0), "Enemies On, Spawn Site %s: no site for the pack's place (%d sites)", g_ssOnT ? "On" : "Off", n);
        d = RmStackPush(&g_rmStack);
        for (k = 0; k < m; ++k) {
            const RmSlot *s = &g_rmScan[0].s[idx[k]];
            ok &= RmPosWords(d, s, sited[k] ? site[k] : s->pos) && RmStackAdd(&g_rmStack, d, (unsigned *)At(s->typeVa), s->type, pick[k].type);
        }
        CHECK(ok && DogMoved() && U(dog->typeVa) == 0x08u, "another enemy stands at the pack's place");
        CHECK(!RmStackPop(&g_rmStack, d) && Same(g_was), "and all goes back to the pack's bytes");
    }
    {   // a walker at a spot whose height changes (a Hummer's): the pack's word is the old one, never "another mod"
        float want[3];
        memcpy(want, dog->pos, 12), want[1] = 40.0f;
        d = RmStackPush(&g_rmStack);
        CHECK(RmPosWords(d, dog, want) && F(DOG + 4) == 40.0f && !RmStackPop(&g_rmStack, d) && Same(g_was), "its height may be put on the floor");
    }
    Pack("");
    CHECK(Same(g_stock) && dog->pos[0] == -200.0f && dog->pos[2] == 900.0f, "the pack Off while the room is loaded: the scan knows the stock place");
    d = RmStackPush(&g_rmStack), RmSitesStock(2, 0, room, d, 0, idx, m);
    CHECK(AtSite(DOG) && !RmStackPop(&g_rmStack, d) && Same(g_stock), "and Spawn Site moves the dog again");
}
static void TestVictims(void)  // rzlooks.inc: the victims' ghosts
{
    int st, room, v, done = 0;
    for (st = 2; st <= 8 && !done; ++st)
        for (v = 0; v < 2 && !done; ++v) {
            static RzScan rs;
            RzScanScript(RzWindow(), RzScript(st, v), &rs);
            for (room = 1; room < RZ_ROOMS && !done; ++room) {
                RzgRoom R;
                int d;
                if (!rs.roomStart[room] || !RzgScanRoom(RzWindow(), rs.roomStart[room], &R) || !R.nm) continue;
                done = 1, g_stage = st;
                *(unsigned *)At(0x10A0A78u + 4u * (unsigned)room) = rs.roomStart[room];
                d = RzStackPush(&g_rzStack), RzlGhostsBeforeC(room, d);
                CHECK(AtSite(R.m[0].posVa), "a victim (%d:%d) without a pack: at a site", st, room);
                CHECK(!RzStackPop(&g_rzStack, d) && Same(g_stock), "back");
                Text(Ln(R.m[0].posVa, 12.5f, F(R.m[0].posVa))), Save(A1), Pack("Pack A");
                d = RzStackPush(&g_rzStack), RzlGhostsBeforeC(room, d);
                CHECK(F(R.m[0].posVa) == 12.5f && Has("placed by a pack"), "with a pack: it stays there: %s", g_logBuf);
                RzStackPop(&g_rzStack, d), Pack("");
                CHECK(Same(g_stock), "stock");
            }
        }
    CHECK(done, "a room with a victim was found");
}
int main(int argc, char **argv)
{
    char full[MAX_PATH];
    if (argc > 1) strcpy_s(g_exePath, sizeof g_exePath, argv[1]);
    if (!LoadStock()) return printf("FAIL: the stock exe %s could not be used\n", g_exePath), 1;
    GetFullPathNameA("out\\places_scratch\\", sizeof full, full, NULL);
    strcpy_s(g_root, sizeof g_root, full);
    full[strlen(full) - 1] = 0;
    Wipe(full), CreateDirectoryA(full, NULL);
    strcpy_s(g_dir, sizeof g_dir, g_root);
    sprintf_s(g_iniPath, sizeof g_iniPath, "%sSH4Refined.ini", g_root);
    sprintf_s(g_ownBuf, sizeof g_ownBuf, "%sSH4Refined\\", g_root);
    sprintf_s(g_wartDir, sizeof g_wartDir, "%sSH4Refined\\data\\widescreen\\", g_root);
    Mk("SH4Refined\\custom\\Pack A\\places"), Mk("SH4Refined\\custom\\Pack B\\places");
    CuInit();
    CHECK(!g_plcN && !Has("places:"), "nothing at the start (DllMain)");
    TestMap(), TestBad(), TestRandom(), TestPack(), TestSites(), TestVictims();
    Wipe(full);
    printf("places_test: %d checks, %d failed\n", g_checks, g_fails);
    return g_fails ? 1 : 0;
}
