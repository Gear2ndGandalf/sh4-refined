// v3.110.0 EDITOR E1: + an enemy taken out, a pickup's item, the enemy table, the door locks; the Randomizer's scans and draws and
// Supply Drops' tiers over them; the examples of the README.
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
static HMODULE g_exe = (HMODULE)0x400000;  // (the game exe)
static HMODULE g_self;  // Refined's own dll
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
#include "../src/u8path.inc"  // v3.72 MERGE: custom.inc opens by UTF-8 path (UN372)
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
// v3.110.0 EDITOR E1: sh4windowmod.c Poke, its writing part; the enemy table's pages are read-only here too (LoadStock)
static int g_pokes, g_pokeFailAt;
static int Poke(DWORD va, const void *bytes, int len)
{
    DWORD old;
    if (++g_pokes == g_pokeFailAt || !VirtualProtect((void *)(ULONG_PTR)va, len, PAGE_READWRITE, &old)) return 0;
    memcpy((void *)(ULONG_PTR)va, bytes, len);
    return VirtualProtect((void *)(ULONG_PTR)va, len, old, &old) != 0;
}
#define DROP_PURE_ONLY
#include "../src/drops.inc"
#undef DROP_PURE_ONLY
static int g_dropInstalled;
static unsigned char g_dropTier[0x13][8];
static float g_dropG[0x13][8];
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
// v3.110.0 EDITOR E1: the state of the two scans of a stage
static int g_rmScanStage = -1, g_rmScanHas1, g_rmVisitOk[2], g_rmBadSaid[RZ_STAGES][2], g_rmHanging = 1, g_rmCopyRoom;
static unsigned g_rmTypes;
static unsigned char g_rmCurT[2][RM_VMAX], g_rmCurV[2][RM_VMAX], g_rmCopyT[2];
static RzScan g_rzScan[2];
static int g_rzScanStage = -1, g_rzScanHas1, g_rzVisitOk[2], g_rzBadSaid[RZ_STAGES][2], g_rzBathPlanOk;
static WtMask g_rzScanMask;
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
#define SLO 0x5B8000u  // v3.110.0 EDITOR E1: the pages of the enemy table and its counts (0x5B8BA0)
#define SN 0x3000u
static BYTE g_stockS[SN];
static BYTE *g_exe0;
static unsigned g_exeN;
static PlcU64 g_exeH;
static BYTE *At(unsigned va) { return (BYTE *)(ULONG_PTR)va; }
static float F(unsigned va) { float x; memcpy(&x, At(va), 4); return x; }
static unsigned U(unsigned va) { unsigned x; memcpy(&x, At(va), 4); return x; }
static int SameS(void) { return !memcmp(At(SLO), g_stockS, SN); }
static int Same(const BYTE *with) { return !memcmp(At(DLO), with, DN) && (with != g_stock || SameS()); }
static int LoadStock(void)
{
    HANDLE f = CreateFileA(g_exePath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    DWORD n = 0;
    unsigned pe, i, so, ns;
    if (f == INVALID_HANDLE_VALUE) return 0;
    g_exeN = GetFileSize(f, NULL), g_exe0 = (BYTE *)malloc(g_exeN);
    ReadFile(f, g_exe0, g_exeN, &n, NULL), CloseHandle(f);
    g_exeH = PlcFnv(PLC_FNV0, g_exe0, g_exeN);
    if ((ULONG_PTR)g_image > SLO || (ULONG_PTR)g_image + sizeof g_image < 0x13D8200u) return printf("the array does not cover the game's data (%p)\n", g_image), 0;
    memcpy(&pe, g_exe0 + 0x3C, 4), ns = *(WORD *)(g_exe0 + pe + 6), so = pe + 24 + *(WORD *)(g_exe0 + pe + 20);
    for (i = 0; i < ns; ++i) {
        const IMAGE_SECTION_HEADER *s = (const IMAGE_SECTION_HEADER *)(g_exe0 + so + 40 * i);
        const unsigned va = 0x400000u + s->VirtualAddress, sz = s->SizeOfRawData;
        if (!memcmp(s->Name, ".data\0", 6) && va < DLO && va + sz > DLO) memcpy(At(DLO), g_exe0 + s->PointerToRawData + (DLO - va), va + sz - DLO);
        if (va <= SLO && va + sz >= SLO + SN) memcpy(At(SLO), g_exe0 + s->PointerToRawData + (SLO - va), SN);
    }
    memcpy(g_stockS, At(SLO), SN);
    if (!VirtualProtect(At(SLO), SN, PAGE_READONLY, &n)) return 0;  // as .rdata in the game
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
static const char *g_pmPacks;  // v3.117.0 PACKS: [Content] Packs
static void Pack(const char *name)  // Options > Custom Content > Packs, then the next frame end
{
    WritePrivateProfileStringA("Content", "Packs", g_pmPacks, g_iniPath);  // (NULL = not there)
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
        const int f = PLK_OF(PlcField(g_m, va)) <= PLK_TURN ? PLK_OF(PlcField(g_m, va)) : 0;
        if (!f) continue;
        ++n;
        if (f == PLK_TURN) bad += U(va - 4) != 0x00010009u;
        else bad += U(va - 4) != 0x00040008u && U(va - 8) != 0x00040008u && U(va - 12) != 0x00040008u;
        bad += !_finite(F(va)) || fabsf(F(va)) > (f == PLK_TURN ? PLC_TURN_MAX : PLC_PLACE_MAX);
    }
    CHECK(!bad && n == 3 * g_m->places + g_m->turns, "every field stands behind its tag and the game's own numbers are inside the limits (%d bad of %d)", bad, n);
    for (i = 2; i <= 8; ++i)
        for (v = 0; v < 2; ++v) {
            int k;
            RmScanScript2(RzWindow(), RzScript(i, v), i, 1, &sc);
            for (k = 0; k < sc.n; ++k, ++slots) bad += !PlcField(g_m, sc.s[k].yVa) || PlcField(g_m, sc.s[k].yVa) != PlcField(g_m, sc.s[k].yVa - 4) || (PLK_OF(PlcField(g_m, sc.s[k].diffVa)) != PLK_THERE && PLK_OF(PlcField(g_m, sc.s[k].diffVa)) != PLK_WAITS);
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
static int PutPlain(unsigned char *at, unsigned va, unsigned v) { (void)va; memcpy(at, &v, 4); return 1; }
// v3.110.0 EDITOR E1: the test's own reading of the rules (from the Randomizer's scans and the exe's tables, not from places_sim.h)
typedef struct { unsigned va; int stage, room, taken, half; } TItem;
static TItem g_item[256];
static int g_itemN;
typedef struct { unsigned va; int stage, door, type, story; } TLock;
static TLock g_lock[256];
static int g_lockN;
static unsigned g_there[1024];
static int g_thereN;
typedef struct { unsigned va; int stage, room, type, flagN, flagB, shared, mode, stay; unsigned needVa; } TEnemy;  // (beside g_there, the same order)
static TEnemy g_en[1024];
static int Stays(const TEnemy *e)  // the decision of 2026-12-29: Walter, One Truth, the helper, a flag, a shared number, an event mode; of the ghosts Andrew's in the prison
{
    if (e->type == 0x10 || e->type == 0x12) return 1;
    if (e->type == 0x0E && e->stage == 4) return 1;
    if (e->type >= 0x0B && e->type <= 0x0F) return 0;
    return e->flagN || e->flagB || e->shared || e->mode;
}
static unsigned MU(const BYTE *mem, unsigned va) { unsigned x; memcpy(&x, mem + (int)(va - PLC_LO), 4); return x; }
static int Shut(unsigned type, unsigned a0) { return (type == 4 && a0 == 0x618B40u) || (type == 3 && (a0 == 0x618B28u || a0 == 0x618B40u)); }
static int Fine(const BYTE *mem, const BYTE *was, unsigned va)  // the changed word at va is one a list may change so
{
    const unsigned now = MU(mem, va);
    float x, w;
    int i, k;
    memcpy(&x, mem + (int)(va - PLC_LO), 4), memcpy(&w, was + (int)(va - PLC_LO), 4);
    for (i = 0; i < g_thereN; ++i)
        if (g_there[i] == va) return !now && !g_en[i].stay;
    for (i = 0; i < g_itemN; ++i) {
        if (g_item[i].va != va) continue;
        for (k = 0; k < g_itemN; ++k)
            if (g_item[k].stage == g_item[i].stage && g_item[k].room == g_item[i].room && g_item[k].taken == g_item[i].taken && MU(mem, g_item[k].va) != now) return 0;
        return RzIsConsumable((int)now);
    }
    for (i = 0; i < g_lockN; ++i) {
        const TLock *l = &g_lock[i];
        int all = 1, shut;
        if (va < l->va || va >= l->va + 32) continue;
        shut = Shut(MU(mem, l->va + 4), MU(mem, l->va + 8));
        if (va == l->va || (va > l->va + 8 && now)) return 0;
        for (k = 0; k < g_lockN; ++k)  // (a doorway of the story: every door of it has a shut row)
            if (l->story && g_lock[k].story == l->story) {
                int j, one = 0;
                for (j = 0; j < g_lockN; ++j)
                    one |= g_lock[j].story == l->story && g_lock[j].door == g_lock[k].door && Shut(MU(mem, g_lock[j].va + 4), MU(mem, g_lock[j].va + 8));
                all &= one;
            }
        if (shut) return all;
        return !l->story && l->type != 3 && l->type != 4 && MU(mem, l->va + 4) == 5 && !MU(mem, l->va + 8) && !MU(mem, l->va + 16) && !MU(mem, l->va + 24);
    }
    if (va < 0x5BA810u) {
        const unsigned c = (va - 0x5B8D80u) % 200 / 4;
        return c >= 10 && c < 40 && _finite(x) && (c % 10 == 0 ? x >= 1 && x <= 100000 : c % 10 >= 3 && c % 10 <= 7 && x >= 0 && x <= 10.01f * w);
    }
    return _finite(x) && fabsf(x) <= PLC_PLACE_MAX && (U(va - 4) == 0x00010009u || U(va - 4) == 0x00040008u || U(va - 8) == 0x00040008u || U(va - 12) == 0x00040008u);
}
static int CmpLine(const void *a, const void *b) { return strncmp((const char *)a, (const char *)b, 8); }
static char g_rows[40][40];  // lines to sort by address
static int g_rowN;
static void Row(unsigned va, unsigned now, unsigned was)
{
    int i;
    for (i = 0; i < g_rowN; ++i)
        if (!strncmp(g_rows[i], (sprintf_s(g_rows[39], 40, "%08X", va), g_rows[39]), 8)) return;
    if (g_rowN < 38) sprintf_s(g_rows[g_rowN++], 40, "%08X 04 %08X %08X\n", va, _byteswap_ulong(now), _byteswap_ulong(was));
}
static void RowsOpen(void)  // a file of them, without its end line
{
    int i;
    qsort(g_rows, g_rowN, sizeof g_rows[0], CmpLine);
    memcpy(g_txt, kHead, g_txtN = sizeof kHead - 1);
    for (i = 0; i < g_rowN; ++i) memcpy(g_txt + g_txtN, g_rows[i], strlen(g_rows[i])), g_txtN += (unsigned)strlen(g_rows[i]);
    g_rowN = 0;
}
static void Rows(void) { RowsOpen(), Seal(); }
static unsigned Rnd(unsigned *s, unsigned n) { *s = *s * 1664525u + 1013904223u; return (*s >> 8) % n; }
static void RandomNew(unsigned *seed, const BYTE *was)
{
    int n = 1 + Rnd(seed, 3), k;
    while (n--) {
        const unsigned kind = Rnd(seed, 4);
        if (kind == 0) {
            const unsigned va = g_there[Rnd(seed, g_thereN)];
            Row(va, Rnd(seed, 4) ? 0 : Rnd(seed, 32), MU(was, va));
        } else if (kind == 1) {
            const TItem *a = &g_item[Rnd(seed, g_itemN)];
            const unsigned it = Rnd(seed, 14), both = Rnd(seed, 4);
            for (k = 0; k < g_itemN; ++k)
                if (&g_item[k] == a || (both && g_item[k].stage == a->stage && g_item[k].room == a->room && g_item[k].taken == a->taken)) Row(g_item[k].va, it, MU(was, g_item[k].va));
        } else if (kind == 2) {
            static const float kT[8] = { 0.0f, 0.5f, 1.0f, 2.0f, 9.9f, 10.0f, 11.0f, -1.0f };
            const unsigned va = 0x5B8D80u + 4 * Rnd(seed, 1700);
            float w;
            unsigned x;
            memcpy(&w, was + (int)(va - PLC_LO), 4), w *= kT[Rnd(seed, 8)], memcpy(&x, &w, 4);
            Row(va, x, MU(was, va));
        } else {
            const TLock *l = &g_lock[Rnd(seed, g_lockN)];
            const unsigned how = Rnd(seed, 8), all = Rnd(seed, 4);
            for (k = 0; k < g_lockN; ++k) {
                const unsigned v = g_lock[k].va;
                if (&g_lock[k] != l && !(all && l->story && g_lock[k].story == l->story)) continue;
                if (how < 3) Row(v + 4, 4, MU(was, v + 4)), Row(v + 8, 0x618B40u, MU(was, v + 8));
                else if (how < 6) Row(v + 4, 5, MU(was, v + 4)), Row(v + 8, 0, MU(was, v + 8)), Row(v + 16, 0, MU(was, v + 16)), Row(v + 24, how == 5, MU(was, v + 24));
                else Row(v + 4, Rnd(seed, 7), MU(was, v + 4));
            }
        }
    }
    RowsOpen();
}
static void TestRandom(void)  // files made of the good one with a few bytes changed (sealed again), and of made-up lines
{
    static BYTE all[PLC_HI - PLC_STAT_LO], was0[PLC_HI - PLC_STAT_LO];  // v3.110.0 EDITOR E1: the whole span
    BYTE *const mem = all + (PLC_LO - PLC_STAT_LO), *const was = was0 + (PLC_LO - PLC_STAT_LO);
    unsigned seed = 12345, t, i, good = 0, wrong = 0, kinds[PLK_N] = { 0 };
    PlcResult r;
#define RND(n) ((seed = seed * 1664525u + 1013904223u) >> 8, (seed >> 8) % (unsigned)(n))
    memcpy(was0 + (SLO + SN > PLC_STAT_LO ? 0 : 0), At(PLC_STAT_LO), SLO + SN - PLC_STAT_LO), memcpy(was0 + (DLO - PLC_STAT_LO), At(DLO), PLC_HI - DLO);
    for (t = 0; t < 60000; ++t) {
        static PlcMap m2;
        if (t % 3 == 2) {  // v3.110.0 EDITOR E1: the new fields, with numbers that may be right
            RandomNew(&seed, was);
        } else if (t & 1) {
            Dog(), g_txtN -= 23;
            for (i = 1 + RND(4); i; --i) g_txt[126 + RND(g_txtN - 126)] = "0123456789ABCDEF \n#"[RND(3) ? RND(16) : RND(19)];
        } else {
            unsigned va = PLC_LO + RND(PLC_HI - PLC_LO - 64);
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
        memcpy(all, was0, sizeof all), m2 = *g_m;
        wrong += !PlcWrite(mem, &m2, g_w, r.n, PutPlain);
        for (i = 0; i < sizeof all; i += 4)
            if (memcmp(all + i, was0 + i, 4)) ++kinds[PLK_OF(PlcField(g_m, PLC_STAT_LO + i))], wrong += !Fine(mem, was, PLC_STAT_LO + i);
        wrong += PlcBack(mem, g_w, r.n, PutPlain) != 0 || memcmp(all, was0, sizeof all);
    }
    CHECK(good > 2000 && !wrong, "%u random files taken of %u: only what a list may change, in its limits, and back to the byte (%u wrong)", good, t, wrong);
    CHECK(!kinds[0] && kinds[PLK_THERE] > 50 && kinds[PLK_ITEM] > 50 && kinds[PLK_STAT] > 50 && kinds[PLK_LOCK] > 50, "every new kind was among them (%u %u %u %u)",
          kinds[PLK_THERE], kinds[PLK_ITEM], kinds[PLK_STAT], kinds[PLK_LOCK]);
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
    CHECK(PlcHolds(DOG) && PlcHolds(DOG + 4) && PlcHolds(DOG - 4) && !PlcHolds(g_there[0]) && !PlcHolds(0x655438u), "the dog is held, others are not");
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
// ---------------------------------------------------------------- v3.110.0 EDITOR E1: the new fields
#define STAT(row, level, col) (0x5B8D80u + 200u * (row) + 40u * (level) + 4u * (col))
static const unsigned kExits[9] = { 0, 0x63B190u, 0x63B3B0u, 0x636E80u, 0x639CC0u, 0x6341C0u, 0x638C70u, 0x637B10u, 0x635AA0u };  // the exit tables by stage
static int TwoRooms(int stage, int door)  // the door joins two rooms (the exit table's pairs)
{
    const signed char *p = (const signed char *)At(U(kExits[stage] + 8) + 2u * (unsigned)(door - 1));
    return p[0] > 0 && p[1] > 0;
}
static TLock *Lock(int stage, int door)
{
    int i;
    for (i = 0; i < g_lockN; ++i)
        if (g_lock[i].stage == stage && g_lock[i].door == door) return &g_lock[i];
    return NULL;
}
static void TestTables(void)  // the test's own lists, and the fields against them
{
    int st, v, i, k, n = 0, bad = 0, one = 0, spots = 0, groups = 0, twins = 0, weapons = 0, stay = 0;
    unsigned va;
    static RzScan rs;
    for (st = 0; st < 13; ++st)
        for (v = 0; v < (RzScript(st, 1) == RzScript(st, 0) ? 1 : 2); ++v) {
            unsigned p = RzScript(st, v), w, kind = 0;
            for (i = 0; i < st && RzScript(i, 0) != p; ++i) {}
            if (i < st) continue;
            {
                TEnemy e = { 0 };
                int room = 0;
                for (;; p += 4 * ((w >> 16) + 1)) {
                    w = U(p);
                    if (w == 0xF0F0F0F0u || (w & 0xFFFF) <= 1) {
                        if (kind == 2) e.stay = Stays(&e), e.stage = st, e.room = room, bad += !e.va, g_there[g_thereN] = e.va, g_en[g_thereN++] = e;
                        if (w == 0xF0F0F0F0u) break;
                        kind = (w & 0xFFFF) == 1 ? U(p + 4) : 0;
                        if (!(w & 0xFFFF)) room = (int)U(p + 4);
                        memset(&e, 0, sizeof e), e.stage = st;
                    }
                    if (w == 0x0001000Cu) e.va = p + 4, bad += kind == 2 && U(p + 4) != 0x1F;
                    if (w == 0x00010007u) e.type = (int)U(p + 4);
                    if (w == 0x0001000Bu) e.mode = (int)(U(p + 4) & 15);
                    if (w == 0x00010019u && U(p + 4)) e.flagN = (int)U(p + 4), e.needVa = p;
                    if (w == 0x00010026u) e.flagB = (int)U(p + 4);
                    if (w == 0x00010029u) e.shared = 1;
                }
            }
            RzScanScript(RzWindow(), RzScript(st, v), &rs);
            for (k = 0; k < rs.n; ++k) {
                TItem *t = &g_item[g_itemN];
                if (rs.s[k].kind != RZK_PLAIN) {
                    ++weapons, bad += PlcField(g_m, rs.s[k].va) != 0;
                    continue;
                }
                t->va = rs.s[k].va, t->stage = st, t->half = v, t->room = rs.s[k].room, t->taken = rs.s[k].taken, ++g_itemN;
            }
        }
    CHECK(!bad && g_thereN == 782 && g_itemN == 137 && weapons == 27, "782 enemies, 137 plain pickups, 27 weapon spots that are no field (%d %d %d, %d bad)", g_thereN, g_itemN, weapons, bad);
    for (va = PLC_LO; va < PLC_HI; va += 4) {
        const unsigned f = PLK_OF(PlcField(g_m, va));
        if (f == PLK_THERE || f == PLK_WAITS) {
            for (i = 0; i < g_thereN && g_there[i] != va; ++i) {}
            ++n, bad += i == g_thereN || g_en[i].stay != (f == PLK_WAITS), stay += f == PLK_WAITS;
        }
        if (f == PLK_ITEM) {
            for (i = 0; i < g_itemN && g_item[i].va != va; ++i) {}
            ++spots, bad += i == g_itemN;
        }
    }
    CHECK(!bad && n == g_thereN && spots == g_itemN, "the map has the same ones (%d %d)", n, spots);
    CHECK(stay == 138 && g_m->waits == 138 && g_m->enemies == 782, "138 enemies must stay (%d %d)", stay, g_m->waits);
    for (i = 0; i < g_itemN; ++i)
        for (k = 0; k < g_itemN; ++k)
            if (k != i && g_item[k].stage == g_item[i].stage && g_item[k].room == g_item[i].room && g_item[k].taken == g_item[i].taken) ++twins, bad += g_item[k].half == g_item[i].half || U(g_item[k].va) != U(g_item[i].va);
    CHECK(!bad && twins == 48, "24 of them stand in both halves of their world, with the same item (%d)", twins);
    for (st = 0; st < 14; ++st)
        if ((va = U(0x634188u + 4 * st)) != 0)
            for (; U(va) != 0xFFFFFFFFu; va += 32) g_lock[g_lockN].va = va, g_lock[g_lockN].stage = st, g_lock[g_lockN].door = (int)U(va), g_lock[g_lockN++].type = (int)U(va + 4);
    // a door that joins no two rooms has a row of type 3 or 4 only: what "never opens" may not be opened covers them
    for (i = 0; i < g_lockN; ++i)
        if (!TwoRooms(g_lock[i].stage, g_lock[i].door)) ++one, bad += g_lock[i].type != 3 && g_lock[i].type != 4;
    CHECK(!bad && g_lockN == 186 && g_m->locks == 186 && one == 62, "186 lock rows, 62 of doors with nothing behind them, all of a type that never opens (%d %d)", g_lockN, one);
    // the doorways with two or more doors, counted in the exit tables, are kPlcStory
    for (st = 1; st <= 8; ++st)
        for (k = 0; k < (int)U(kExits[st]); ++k) {
            const unsigned p = U(kExits[st] + 16 + 4 * k);
            int a, b, c, N = p ? *At(p) : 0;
            for (a = 0; a < N; ++a) {
                int d[4], nd = 1;
                const unsigned ea = p + 4 + 56 * a;
                d[0] = *At(ea + 12);
                for (b = 0; b < N; ++b) {
                    const unsigned eb = p + 4 + 56 * b;
#define R40(v) rint(F(v) / 40)
                    const int same = (R40(ea) == R40(eb) && R40(ea + 8) == R40(eb + 8) && R40(ea + 16) == R40(eb + 16) && R40(ea + 24) == R40(eb + 24)) ||
                                     (R40(ea) == R40(eb + 16) && R40(ea + 8) == R40(eb + 24) && R40(ea + 16) == R40(eb) && R40(ea + 24) == R40(eb + 8));
                    if (b == a || !same || rint(F(ea + 20) / 100) != rint(F(eb + 20) / 100) || *At(eb + 12) == d[0]) continue;
                    if (b < a) nd = 9;
                    else if (nd < 4) d[nd++] = *At(eb + 12);
                }
                if (nd < 2 || nd > 4) continue;
                ++groups;
                for (c = 0; c < nd; ++c) {
                    const unsigned char *g = PlcStory(st, d[c]);
                    bad += !g || g != PlcStory(st, d[0]) || (nd == 2) != !g[3] || !Lock(st, d[c]);
                }
            }
        }
    CHECK(!bad && groups == 22, "22 doorways with a door for each part of the story, the ones of the list (%d, %d bad)", groups, bad);
    for (i = 0; i < g_lockN; ++i) {
        const unsigned char *g = PlcStory(g_lock[i].stage, g_lock[i].door);
        g_lock[i].story = g ? (int)(g - kPlcStory[0]) + 1 : 0;
    }
    for (n = 0, va = 0x5B8000u; va < 0x5BB000u; va += 4) n += PlcField(g_m, va) != 0;
    CHECK(n == 34 * 18, "the enemy table: 6 numbers of 3 levels of 34 rows (%d)", n);
    for (n = 0, va = 0x632000u; va < 0x634200u; va += 4) n += PlcField(g_m, va) != 0;
    CHECK(n == 186 * 7, "the lock rows without their door numbers (%d)", n);
}
static unsigned g_dogOut;       // the level word of the dog of 2:4
static const TItem *g_twinA, *g_twinB, *g_single;
static void Bad1(const char *what, int why) { Rows(), Bad(what, why); }
static void Chg(unsigned va, unsigned now) { Row(va, now, U(va)); }
static void ChgF(unsigned va, float now) { unsigned x; memcpy(&x, &now, 4), Chg(va, x); }
static void Good(const char *what, int kind, int n)
{
    PlcResult r;
    Rows();
    CHECK(Judge(&r) && r.num[kind] == n, "%s: good (%s, line %d; %d)", what, kPlcWhy[r.why], r.line, r.num[kind]);
}
static void TestNew(void)
{
    const TLock *l, *l2;
    int i, k;
    unsigned va;
    char s[200];
    for (va = DOG; U(va) != 0x0001000Cu; va += 4) {}
    g_dogOut = va + 4;
    for (i = 0; i < g_itemN; ++i)
        for (k = 0; k < g_itemN; ++k)
            if (!g_twinA && k != i && g_item[k].stage == g_item[i].stage && g_item[k].stage > 1 && g_item[k].room == g_item[i].room && g_item[k].taken == g_item[i].taken && !g_item[i].half) g_twinA = &g_item[i], g_twinB = &g_item[k];
    for (i = 0; i < g_itemN && !g_single; ++i) {
        for (k = 0; k < g_itemN && (k == i || g_item[k].stage != g_item[i].stage || g_item[k].room != g_item[i].room || g_item[k].taken != g_item[i].taken); ++k) {}
        if (k == g_itemN && g_item[i].stage == 2) g_single = &g_item[i];
    }
    CHECK(g_twinA && g_twinB && g_single, "a pickup of both halves and one of a single half");
    // an enemy taken out
    Chg(g_dogOut, 0), Good("the dog taken out", PLK_THERE, 1);
    Chg(g_dogOut, 1), Bad1("an enemy only at one level", PLC_LEVELS);
    Chg(g_dogOut, 0x3F), Bad1("an enemy with other levels", PLC_LEVELS);
    {   // one enemy for each reason to stay, which has no other reason; every one of the ghosts but Andrew's in the prison may go
        int walter = 0, truth = 0, helper = 0, andrew = 0, flag = 0, shared = 0, mode = 0, ghosts = 0, plain = 0, wrong = 0;
        for (i = 0; i < g_thereN; ++i) {
            const TEnemy *e = &g_en[i];
            const int ghost = e->type >= 0x0B && e->type <= 0x0F, flags = e->flagN || e->flagB, one = flags + e->shared + (e->mode != 0);
            int *n = NULL;
            if (e->type == 0x10 && !one) n = &walter;
            if (e->type == 0x05 && e->mode == 8) n = &truth;
            if (e->type == 0x12) n = &helper;
            if (e->type == 0x0E && e->stage == 4) n = &andrew;
            if (!ghost && e->type < 0x10 && one == 1 && flags) n = &flag;
            if (!ghost && e->type < 0x10 && one == 1 && e->shared) n = &shared;
            if (!ghost && e->type < 0x10 && one == 1 && e->mode && e->mode != 8) n = &mode;
            if (n) {
                if (!(*n)++) sprintf_s(s, sizeof s, "taken out: kind %X of %d:%d", e->type, e->stage, e->room), Chg(e->va, 0), Bad1(s, PLC_WAITS);
            } else if (!e->stay) {
                PlcResult r;
                Chg(e->va, 0), Rows(), wrong += !Judge(&r) || r.num[PLK_THERE] != 1;
                ++*(ghost ? &ghosts : &plain);
            }
        }
        CHECK(walter && truth == 12 && helper == 1 && andrew == 4 && flag && shared && mode, "each reason was tried (%d %d %d %d %d %d %d)", walter, truth, helper, andrew, flag, shared, mode);
        CHECK(!wrong && ghosts == 63 && plain == 581, "63 ghosts and 581 others may go (%d %d, %d wrong)", ghosts, plain, wrong);
        for (i = 0; !g_en[i].stay; ++i) {}
        Chg(g_dogOut, 0), Chg(g_en[i].va, 0), Bad1("a dog that may go and one that must stay", PLC_WAITS);
        Chg(g_en[i].va, 1), Bad1("one that must stay, at one level only", PLC_WAITS);
    }
    {   // the stock exe has no command 12 on another kind of thing and no plain pickup with a weapon's or key's number: made in a copy
        static BYTE all[PLC_HI - PLC_STAT_LO];
        BYTE *const mem = all + (PLC_LO - PLC_STAT_LO);
        static PlcMap m2;
        unsigned start[PLC_STARTS], kind = 0, p;
        const unsigned three = 3, key = 0x41, weapon = 0x12;
        memcpy(all, At(PLC_STAT_LO), SLO + SN - PLC_STAT_LO), memcpy(mem, At(PLC_LO), PLC_HI - PLC_LO);
        memcpy(mem + (0x632000u - PLC_LO), At(0x632000u), 0x2200u);
        for (k = 0; k < PLC_STARTS; ++k) start[k] = RzScript(k % 13, k / 13);
        for (p = RzScript(2, 0); p < g_dogOut; p += 4 * ((U(p) >> 16) + 1))
            if ((U(p) & 0xFFFF) == 1) kind = p + 4;
        CHECK(PlcMapMake(&m2, mem, start, PLC_STARTS) && m2.enemies == 782 && m2.spots == 137 && U(kind) == 2, "the copy has the same fields (%d %d)", m2.enemies, m2.spots);
        for (k = 0; !g_en[k].flagN || g_en[k].type > 0x0A || g_en[k].flagB || g_en[k].shared || g_en[k].mode; ++k) {}
        p = 0x00010026u, memcpy(mem + (g_en[k].needVa - PLC_LO), &p, 4);
        CHECK(PlcMapMake(&m2, mem, start, PLC_STARTS) && m2.waits == 138 && PLK_OF(PlcField(&m2, g_en[k].va)) == PLK_WAITS, "a flag that keeps an enemy away counts too (%d)", m2.waits);
        p = 0, memcpy(mem + (g_en[k].needVa + 4 - PLC_LO), &p, 4);
        CHECK(PlcMapMake(&m2, mem, start, PLC_STARTS) && m2.waits == 137 && PLK_OF(PlcField(&m2, g_en[k].va)) == PLK_THERE, "flag 0 is none (%d)", m2.waits);
        memcpy(mem + (kind - PLC_LO), &three, 4);
        CHECK(PlcMapMake(&m2, mem, start, PLC_STARTS) && m2.enemies == 781 && !PlcField(&m2, g_dogOut), "command 12 of another kind of thing is no field (%d)", m2.enemies);
        memcpy(mem + (g_item[0].va - PLC_LO), &key, 4), memcpy(mem + (g_item[1].va - PLC_LO), &weapon, 4);
        CHECK(PlcMapMake(&m2, mem, start, PLC_STARTS) && m2.spots == 135 && !PlcField(&m2, g_item[0].va) && !PlcField(&m2, g_item[1].va), "a pickup that holds a key item or a weapon is no field (%d)", m2.spots);
    }
    // an item
    Chg(g_single->va, 9), Good("an item of one half", PLK_ITEM, 1);
    Chg(g_twinA->va, 5), Chg(g_twinB->va, 5), Good("an item of both halves", PLK_ITEM, 2);
    Chg(g_twinA->va, 5), Bad1("the first half only", PLC_HALF);
    Chg(g_twinB->va, 5), Bad1("the second half only", PLC_HALF);
    Chg(g_twinA->va, 5), Chg(g_twinB->va, 4), Bad1("two halves, two items", PLC_HALF);
    for (k = 0; k < 5; ++k) {
        static const unsigned kNo[5] = { 0, 6, 7, 12, 0x12 };
        sprintf_s(s, sizeof s, "item %u", kNo[k]);
        Chg(g_single->va, kNo[k]), Bad1(s, PLC_ITEM);
    }
    {   // a pickup with a record of its own (weapons, keys), and what is given by it
        static RzScan rs;
        RzScanScript(RzWindow(), RzScript(2, 0), &rs);
        for (k = 0; k < rs.n && rs.s[k].kind != RZK_WEAPON; ++k) {}
        Chg(rs.s[k].va, 9), Bad1("a weapon's item", PLC_FIELD);
        Chg(rs.s[k].recVa, 0), Bad1("a weapon's record", PLC_FIELD);
        for (va = RzScript(2, 0), i = k = 0; U(va) != 0xF0F0F0F0u; va += 4 * ((U(va) >> 16) + 1)) {
            if ((U(va) & 0xFFFF) == 1) i = (int)U(va + 4);
            if ((U(va) & 0xFFFF) != 0x0F || i != 4 || U(va + 4) < 0x40u || k++ >= 3) continue;  // (three key things)
            Chg(va + 4, 9), Bad1("a key item", PLC_FIELD);
        }
        CHECK(k > 0, "a key item was tried (%d)", k);
    }
    // the enemy table
    ChgF(STAT(15, 2, 0), 60.0f), ChgF(STAT(15, 2, 5), 100.0f), ChgF(STAT(3, 1, 3), 0.0f), ChgF(STAT(3, 3, 4), 15000.0f), ChgF(STAT(3, 3, 6), 0.5f), ChgF(STAT(3, 3, 7), 40.0f),
        Good("health, speeds and damages", PLK_STAT, 6);
    ChgF(STAT(15, 1, 0), 1.0f), ChgF(STAT(15, 3, 0), 100000.0f), Good("the least and the most health", PLK_STAT, 2);
    ChgF(STAT(15, 2, 0), 0.5f), Bad1("health under 1", PLC_STAT);
    ChgF(STAT(15, 2, 0), 100001.0f), Bad1("health over 100000", PLC_STAT);
    ChgF(STAT(3, 2, 3), 10100.0f), Bad1("speed over ten times", PLC_STAT);
    ChgF(STAT(15, 2, 5), -1.0f), Bad1("damage under 0", PLC_STAT);
    Chg(STAT(15, 2, 5), 0x7FC00000u), Bad1("damage NaN", PLC_NUMBER);
    Chg(STAT(15, 2, 0), 0x7F800000u), Bad1("health without end", PLC_NUMBER);
    ChgF(STAT(15, 0, 0), 60.0f), Bad1("level 0", PLC_FIELD);
    ChgF(STAT(15, 4, 0), 60.0f), Bad1("level 4", PLC_FIELD);
    ChgF(STAT(15, 2, 1), 60.0f), Bad1("the gauge", PLC_FIELD);
    ChgF(STAT(15, 2, 2), 1.0f), Bad1("the healing", PLC_FIELD);
    ChgF(STAT(17, 2, 8), 1.0f), Bad1("the aura", PLC_FIELD);
    ChgF(STAT(17, 2, 9), 0.1f), Bad1("the aura's strength", PLC_FIELD);
    Chg(0x5B8BA0u, 2), Bad1("the counts before the table", PLC_FIELD);
    Chg(0x5B8D80u + 6800u, 0), Bad1("behind the table", PLC_FIELD);
    // locks
    for (l = g_lock; l->type != 1 || l->story; ++l) {}
    va = l->va;
    Chg(va + 4, 4), Chg(va + 8, 0x618B40u), Good("a key door locked for good", PLK_LOCK, 1);
    Chg(va + 4, 3), Chg(va + 8, 0x618B28u), Good("the same as type 3 with its message", PLK_LOCK, 1);
    Chg(va + 4, 3), Chg(va + 8, 0x618B40u), Good("type 3 with the other message", PLK_LOCK, 1);
    Chg(va + 4, 5), Chg(va + 8, 0), Chg(va + 16, 0), Chg(va + 24, 0), Good("a key door always open", PLK_LOCK, 1);
    for (k = 2; k < 8; ++k) Chg(va + 4 * k, 0);
    Chg(va + 4, 5), Good("the same with every argument 0", PLK_LOCK, 1);
    Chg(va + 4, 4), Bad1("half a pair: type 4 with a story flag as its message", PLC_LOCK);
    Chg(va + 4, 3), Bad1("half a pair: type 3 with a story flag as its message", PLC_LOCK);
    Chg(va + 8, 0x618B40u), Bad1("half a pair: the message alone", PLC_LOCK);
    Chg(va + 4, 4), Chg(va + 8, 0x618B28u), Bad1("type 4 with the message of type 3", PLC_LOCK);
    Chg(va + 4, 4), Chg(va + 8, 0x628050u), Bad1("another message", PLC_LOCK);
    Chg(va + 4, 5), Chg(va + 8, 0), Bad1("always open with half of its flags", PLC_LOCK);
    Chg(va + 4, 5), Chg(va + 8, 0), Chg(va + 16, 0), Bad1("always open with one flag left", PLC_LOCK);
    Chg(va + 4, 0), Bad1("another type", PLC_LOCK);
    Chg(va + 4, U(va + 4)), Good("a row written as it is", PLK_LOCK, 1);
    // the row that takes the unchanged exe down when only its type is written (played: a read of 0x846 at 0x50AD2B)
    l2 = Lock(2, 1);
    CHECK(l2 && U(l2->va + 8) == 0x846u, "stage 2 door 1 asks story flag 0x846");
    Chg(l2->va + 4, 4), Bad1("stage 2 door 1, type 4 alone", PLC_LOCK);
    Chg(l2->va + 4, 3), Bad1("stage 2 door 1, type 3 alone", PLC_LOCK);
    Chg(l2->va + 4, 4), Chg(l2->va + 8, 0x618B40u), Good("stage 2 door 1 locked for good", PLK_LOCK, 1);
    // the one stock row of type 3 with a message of its own: only as it is
    for (l2 = g_lock; l2->type != 3 || U(l2->va + 8) != 0x628050u; ++l2) {}
    Chg(l2->va + 4, 3), Good("the row with message 628050 as it is", PLK_LOCK, 1);
    Chg(l2->va + 4, 4), Bad1("message 628050 with type 4", PLC_LOCK);
    Chg(l2->va + 12, U(l2->va + 12) ? 0 : 1), Bad1("message 628050 with another argument", PLC_LOCK);
    Chg(va + 4, 7), Chg(va + 8, 0x618B40u), Bad1("a type that is none", PLC_LOCK);
    Chg(va + 4, 4), Chg(va + 8, 0x618B40u), Chg(va + 28, 0x99), Bad1("a new number where nobody reads", PLC_LOCK);
    Chg(va, 1), Bad1("a row for another door", PLC_FIELD);
    Chg(0x634188u + 8, 0), Bad1("the pointer of the lock tables", PLC_FIELD);
    for (l2 = g_lock; l2->type != 4 || TwoRooms(l2->stage, l2->door); ++l2) {}
    Chg(l2->va + 4, 5), Chg(l2->va + 8, 0), Chg(l2->va + 16, 0), Chg(l2->va + 24, 0), Bad1("a one-room door opened", PLC_SHUT);
    for (l2 = g_lock; l2->type != 3; ++l2) {}
    Chg(l2->va + 4, 5), Chg(l2->va + 8, 0), Bad1("a type 3 door opened", PLC_SHUT);
    for (l2 = g_lock; l2->type != 4 || !TwoRooms(l2->stage, l2->door); ++l2) {}
    Chg(l2->va + 4, 5), Chg(l2->va + 8, 0), Bad1("a never door between two rooms opened", PLC_SHUT);
    l = Lock(2, 4);
    Chg(l->va + 8, 0), Bad1("a door of the story opened", PLC_STORY);
    Chg(l->va + 4, 4), Chg(l->va + 8, 0x618B40u), Bad1("one of three doors of the story locked", PLC_STORY);
    Chg(l->va + 4, 4), Chg(l->va + 8, 0x618B40u), l = Lock(2, 50), Chg(l->va + 4, 4), Chg(l->va + 8, 0x618B40u), Bad1("two of three", PLC_STORY);
    for (k = 0; k < 3; ++k) l = Lock(2, k == 0 ? 4 : k == 1 ? 50 : 62), Chg(l->va + 4, 4), Chg(l->va + 8, 0x618B40u);
    Good("all three locked", PLK_LOCK, 3);
    // a good change of every kind, then one bad line: nothing of it
    Chg(g_dogOut, 0), Chg(g_single->va, 9), ChgF(STAT(15, 2, 0), 60.0f), ChgF(DOG, 5.0f), ChgF(DOG + 8, 1e9f), Bad1("four good lines, one bad", PLC_FAR);
}
static void AllKinds(void)  // one change of each kind, and the dog's place
{
    const TLock *l;
    Chg(g_dogOut, 0), Chg(g_twinA->va, 5), Chg(g_twinB->va, 5), ChgF(STAT(15, 2, 0), 240.0f), ChgF(STAT(15, 2, 5), 20.0f), ChgF(DOG, 5.0f);
    for (l = g_lock; l->type != 1 || l->story; ++l) {}
    Chg(l->va + 4, 4), Chg(l->va + 8, 0x618B40u);
    Rows();
}
static void TestNewPack(void)
{
    BYTE tier0;
    float g0;
    int i;
    AllKinds(), Save(A1), g_pokes = 0, Pack("Pack A");
    CHECK(g_plcN == 8 && g_pokes == 2 && Has("taken: 8 number(s) of 5 thing(s) changed (places 1, turns 0, enemies taken out 1, pickups 2, enemy kinds' numbers 2, door locks 1)") &&
          Count("places:") == 1 && !U(g_dogOut) && U(g_twinA->va) == 5 && F(STAT(15, 2, 0)) == 240.0f && F(DOG) == 5.0f, "one of each kind is in: %s", g_logBuf);
    CHECK(PlcOut(g_dogOut) && !PlcOut(DOG) && PlcItemHeld(g_twinA->va) && !PlcItemHeld(g_single->va) && PlcHolds(DOG) && PlcHolds(g_twinB->va) && !PlcHolds(g_single->va), "what is held");
    Pack(""), CHECK(Same(g_stock) && !g_plcMap && !g_rzWas && !PlcOut(g_dogOut), "the pack Off: back to the byte, the read-only table too: %s", g_logBuf);
    // another writer's number of the enemy table stays
    Pack("Pack A");
    {
        const float x = 7.0f, w = 10.0f;
        Poke(STAT(15, 2, 5), &x, 4), Pack("");
        CHECK(F(STAT(15, 2, 5)) == 7.0f && F(STAT(15, 2, 0)) == 120.0f && Has("changed by another writer"), "another writer's damage stays: %s", g_logBuf);
        Poke(STAT(15, 2, 5), &w, 4);
    }
    CHECK(Same(g_stock), "stock");
    // the table cannot be written: nothing of the file stays, the next file is judged against the stock numbers
    for (i = 1; i <= 2; ++i) {
        g_pokes = 0, g_pokeFailAt = i, Pack("Pack B"), Pack("Pack A"), g_pokeFailAt = 0;
        CHECK(Same(g_stock) && !g_plcN && Has("refused, nothing of it is written") && Has(kPlcWhy[PLC_PAGE]), "write %d of the table fails: %s", i, g_logBuf);
        g_plcKey = 1, Pack("");
    }
    // a second file of the pack at the same lock row, item or number
    Pack("Pack A"), AllKinds(), Save(A2);
    for (i = 0; i < 2; ++i) {
        const TLock *l;
        Pack("");
        for (l = g_lock; l->type != 1 || l->story; ++l) {}
        if (!i) Chg(l->va + 28, 0);
        else ChgF(STAT(15, 2, 5), 20.0f);
        Rows();
        if (i) memcpy(strstr(g_txt, " 0000A041 ") + 10, "0000A041", 8), g_txtN -= (unsigned)(g_txt + g_txtN - strstr(g_txt, "end ")), Seal();  // (its old bytes are the first file's new ones)
        Save(A2), Pack("Pack A");
        CHECK(Has("two.patch.txt: refused") && Has(kPlcWhy[PLC_TAKEN]) && g_plcN == 8, "two files, one %s: the first holds: %s", i ? "number" : "lock row", g_logBuf);
    }
    Del(A2);
    // Supply Drops' tiers follow the table
    Pack(""), g_logLen = 0, g_logBuf[0] = 0;
    DropBuildTiers(), g0 = g_dropG[0x0A][0], tier0 = g_dropTier[0x0A][0];
    ChgF(STAT(15, 2, 0), 5000.0f), Rows(), Save(A1), Pack("Pack A");
    CHECK(g_dropG[0x0A][0] == g0 && !Has("gauges"), "Supply Drops not in: nothing made");
    Pack(""), g_dropInstalled = 1, Pack("Pack A");
    CHECK(g_dropG[0x0A][0] > g0 && g_dropTier[0x0A][0] != tier0 && Has("gauges"), "a stronger dog has a higher tier (%g > %g)", g_dropG[0x0A][0], g0);
    Pack(""), CHECK(g_dropG[0x0A][0] == g0 && g_dropTier[0x0A][0] == tier0 && Has("gauges"), "and its own again without the pack");
    Dog(), Save(A1), Pack("Pack A"), CHECK(!Has("gauges"), "a list of places alone makes no tiers"), Pack("");
    g_dropInstalled = 0;
    // the dll's end
    AllKinds(), Save(A1), Pack("Pack A"), CHECK(!Same(g_stock), "in"), PlcEnd(), CHECK(Same(g_stock), "the dll's end: all back");
    PlcTakeBack(), g_plcKey = 1, Pack("");
}
// the Randomizer's two scans of every world with a pack as without it
static int MayGo(unsigned va)
{
    int i;
    for (i = 0; i < g_thereN && g_there[i] != va; ++i) {}
    return i < g_thereN && !g_en[i].stay;
}
static void TestScans(void)
{
    static RmScan rm0[2];
    static RzScan rz0[2];
    int st, i, k, n = 0, bad = 0, src = 0, held = 0, any = 0, idx[RM_ROOM_MAX], idx2[RM_ROOM_MAX], out, m, m2, first;
    for (st = 0; st < 13; ++st) {
        unsigned took[3] = { 0 }, item[2] = { 0 };
        int nt = 0, room = 0;
        Pack(""), g_logLen = 0, g_logBuf[0] = 0;
        g_rmScanHas1 = g_rzScanHas1 = 0, memset(g_rmScan, 0, sizeof g_rmScan), memset(g_rzScan, 0, sizeof g_rzScan);
        RmScanStage(st), RzScanStage(st);
        memcpy(rm0, g_rmScan, sizeof rm0), memcpy(rz0, g_rzScan, sizeof rz0);
        // out: the first source that may go, the last enemy of any sort of this world that may; the item: its first plain pickup with its twin
        for (first = 0; first < rm0[0].n && !MayGo(rm0[0].s[first].diffVa); ++first) {}
        if (first < rm0[0].n) took[nt++] = rm0[0].s[first].diffVa, room = rm0[0].s[first].room;
        for (i = 0, k = -1; i < g_thereN; ++i)
            if (g_en[i].stage == st && !g_en[i].stay) k = i;
        if (k >= 0 && g_there[k] != took[0]) took[nt++] = g_there[k];
        for (i = 0; i < nt; ++i) Chg(took[i], 0);
        for (i = 0; i < g_itemN; ++i)
            if (g_item[i].stage == st && (!item[0] || (g_item[i].room == (int)item[1] >> 8 && g_item[i].taken == (int)(item[1] & 255)))) {
                if (!item[0]) item[0] = g_item[i].va, item[1] = (unsigned)g_item[i].room << 8 | (unsigned)g_item[i].taken;
                Chg(g_item[i].va, U(g_item[i].va) == 9 ? 11 : 9);
            }
        if (!g_rowN) continue;  // (5 worlds hold neither an enemy that may go nor a plain pickup of their own)
        Rows(), Save(A1), Pack("Pack A");
        CHECK(g_plcN && !Has("refused, nothing"), "world %d: a list is in: %s", st, g_logBuf);
        // the scan in hand (the pack came while the stage was loaded), then a new scan
        RzHeldMarks();
        if (rm0[0].n) {
            m2 = 0;
            for (i = 0; i < rm0[0].n; ++i)
                if (rm0[0].s[i].room == room) idx2[m2++] = i;
            m = RmRoomIdx(0, room, idx, &out);
            for (i = 0; i < m && idx[i] != first; ++i) {}
            CHECK(out >= 1 && m == m2 - out && i == m, "world %d room %d: the enemy taken out is no source (%d of %d)", st, room, m, m2), ++src;
        }
        for (k = 0; k < 2; ++k) {
            for (i = 0; i < g_rzScan[0].n; ++i) held += g_rzScan[0].s[i].held == (RZ_HELD_ITEM | RZ_HELD_ANY), any += g_rzScan[0].s[i].va == item[0];
            for (i = 0; i < 2; ++i) {
                int j;
                for (j = 0; j < RZ_VMAX; ++j) g_rzScan[i].s[j].held = 0;
            }
            bad += memcmp(rm0, g_rmScan, sizeof rm0) != 0 || memcmp(rz0, g_rzScan, sizeof rz0) != 0;
            g_rmScanHas1 = g_rzScanHas1 = 0, memset(g_rmScan, 0, sizeof g_rmScan), memset(g_rzScan, 0, sizeof g_rzScan);
            RmScanStage(st), RzScanStage(st), RzHeldMarks();
        }
        CHECK(!bad && !Has("ANOMALY") && g_rmVisitOk[0] && g_rzVisitOk[0], "world %d: scanned with a pack as without it: %s", st, g_logBuf);
        ++n;
    }
    CHECK(n == 8 && src == 6 && held && held == any, "%d worlds; %d with a source; the marks (%d of %d)", n, src, held, any);
    Pack("");
    // (the check itself: without the game's own numbers the world is not known)
    Chg(g_dogOut, 0), Chg(g_single->va, U(g_single->va) == 9 ? 11 : 9), Rows(), Save(A1), Pack("Pack A");
    g_rzWas = NULL, g_logLen = 0, g_logBuf[0] = 0, memset(g_rmBadSaid, 0, sizeof g_rmBadSaid), memset(g_rzBadSaid, 0, sizeof g_rzBadSaid);
    RmScanStage(2), RzScanStage(2);
    CHECK(Count("ANOMALY") >= 2, "without them both scans leave the world alone");
    Pack(""), CHECK(Same(g_stock), "stock");
}
// the draw: a changed pickup keeps the pack's item, the others are drawn as without the pack; nothing promised on a held pickup
static RzWeapons g_wt;
static unsigned g_ans[256];
static void Plan(unsigned seed, int st, int v, unsigned char *out, unsigned char *pool, RzPlanStat *s)
{
    static unsigned e[WT_N_ITEMS], rec[RZ_VMAX];
    RzPlanIn in;
    int i;
    memset(&in, 0, sizeof in);
    for (i = 0; i < WT_N_ITEMS; ++i) e[i] = 100;
    in.mode = RZP_ALL, in.seed = seed, in.wt = &g_wt, in.E = WT_ALL(WT_N_ITEMS), in.e = e, in.hersE = e, in.spotShare = 50, in.hersOn = 1, in.hersShare = 31;
    RzPlanVisit(&in, st, v, &g_rzScan[v], out, pool, rec, s);
}
static void TestPromise(void)
{
    unsigned char o0[RZ_VMAX], o1[RZ_VMAX], p0[RZ_VMAX], p1[RZ_VMAX];
    RzPlanStat s0, s1;
    unsigned seed;
    int i, k, moved = 0, same = 0, bad = 0, h, spare = 0;
    RzWeaponsInit(RzWindow(), &g_wt), RzHookAnswers(RzWindow(), g_ans);
    CHECK(RzHersAnswers(RzWindow(), g_ans) == 5, "her five weapons are known"), RzWeaponsSetHook(&g_wt, g_ans);
    RzScanStage(8), RzHeldMarks();
    for (seed = 1; seed < 400; ++seed) {
        Plan(seed, 8, 0, o0, p0, &s0);
        for (k = 0; k < WT_N_HERS; ++k) {
            if (s0.hersHow[k] != RZH_PROMISED) continue;
            h = s0.hersSlot[k];
            g_rzScan[0].s[h].held = RZ_HELD_ANY;  // (its place is a pack's)
            Plan(seed, 8, 0, o1, p1, &s1);
            bad += s1.hersSlot[k] == h && s1.hersHow[k] != RZH_DRAWN;
            for (i = 0; i < WT_N_HERS; ++i) bad += s1.hersSlot[i] == h && (s1.hersHow[i] == RZH_PROMISED || s1.hersHow[i] == RZH_SPARE);
            bad += s1.hersHow[k] == RZH_NOSLOT || s1.hersSlot[k] < 0;
            ++moved, g_rzScan[0].s[h].held = 0;
        }
    }
    CHECK(moved > 300 && !bad, "a promised weapon goes to another pickup when a pack holds its own (%d times, %d wrong)", moved, bad);
    for (seed = 1; seed < 60; ++seed) {  // all but two pickups held: the last way out too
        for (i = 0; i < g_rzScan[0].n; ++i) g_rzScan[0].s[i].held = i > 1 ? RZ_HELD_ANY : 0;
        Plan(seed, 8, 0, o1, p1, &s1);
        for (k = 0; k < WT_N_HERS; ++k) bad += (s1.hersHow[k] == RZH_PROMISED || s1.hersHow[k] == RZH_SPARE) && s1.hersSlot[k] > 1, spare += s1.hersHow[k] == RZH_NOSLOT;
    }
    CHECK(!bad && spare, "and nowhere when a pack holds nearly all (%d wrong, %d without a place)", bad, spare);
    // a changed item, through the reader
    RzScanStage(2), RzHeldMarks();
    for (h = 0; h < g_rzScan[g_single->half].n && g_rzScan[g_single->half].s[h].va != g_single->va; ++h) {}
    for (seed = 1; seed < 40; ++seed) {
        Pack(""), RzHeldMarks(), Plan(seed, 2, g_single->half, o0, p0, &s0);
        Chg(g_single->va, 5), Rows(), Save(A1), Pack("Pack A"), RzHeldMarks(), Plan(seed, 2, g_single->half, o1, p1, &s1);
        bad += !p0[h] || p1[h] || o1[h] != g_stock[g_single->va - DLO] || U(g_single->va) != 5;
        for (i = 0; i < WT_N_HERS; ++i) bad += s1.hersSlot[i] == h;
        for (i = 0; i < g_rzScan[g_single->half].n; ++i) same += i != h && o0[i] == o1[i], moved += i != h && o0[i] != o1[i] && !WtIsHers(o0[i]) && !WtIsHers(o1[i]) && g_rzScan[g_single->half].s[i].room != g_single->room;
    }
    CHECK(!bad && same > 500, "a changed pickup is out of the draw and keeps the pack's item, the others are drawn as before (%d wrong, %d the same)", bad, same);
    Pack(""), RzHeldMarks(), CHECK(Same(g_stock) && !g_rzScan[g_single->half].s[h].held, "and in the draw again without the pack");
}
// the examples of the README, made here, so that their sums are right
static void Example(int k, const char *note)
{
    static char rm[4 << 20], all[4096];
    PlcResult r;
    FILE *f;
    size_t n;
    char *e = g_txt + sizeof kHead - 1, p[64];
    Rows();
    g_txtN -= (unsigned)(g_txt + g_txtN - strstr(g_txt, "end ")), g_txt[g_txtN] = 0;
    sprintf_s(all, sizeof all, "%s# %s\n%s", kHead, note, e);
    strcpy_s(g_txt, sizeof g_txt, all), g_txtN = (unsigned)strlen(g_txt), Seal(), g_txt[g_txtN] = 0;
    CHECK(Judge(&r), "example %d is good: %s", k, kPlcWhy[r.why]);
    sprintf_s(p, sizeof p, "out\\example%d.patch.txt", k);
    if (!fopen_s(&f, p, "wb")) fwrite(g_txt, 1, g_txtN, f), fclose(f);
    if (fopen_s(&f, "..\\README.md", "rb")) {
        CHECK(0, "no README");
        return;
    }
    n = fread(rm, 1, sizeof rm - 1, f), fclose(f), rm[n] = 0;
    CHECK(strstr(rm, g_txt) != NULL, "example %d stands in the README word for word (test\\%s)", k, p);
}
// ---------------------------------------------------------------- v3.117.0 PACKS: several mods at once
static void PmOn(const char *list, const char *first) { g_pmPacks = list, Pack(first), g_pmPacks = NULL; }
#define PM_AB "Pack A|Pack B"
#define PM_BA "Pack B|Pack A"
#define PM_SHUTALL(type, msg) { int k_; for (k_ = 1; k_ < 4 && kPlcStory[0][k_]; ++k_) { const TLock *s_ = Lock(kPlcStory[0][0], kPlcStory[0][k_]); Chg(s_->va + 4, type), Chg(s_->va + 8, msg); } }
static int g_pmNA, g_pmNB;
static unsigned g_pmOwn;               // the x of an enemy or thing only B moves
static const TLock *g_pmL1, *g_pmL2;     // two ordinary doors
static void PmFileA(void)
{
    ChgF(DOG, 5.0f), Chg(g_twinA->va, 5), Chg(g_twinB->va, 5), ChgF(STAT(15, 2, 0), 240.0f), Chg(g_pmL1->va + 4, 4), Chg(g_pmL1->va + 8, 0x618B40u);
    PM_SHUTALL(4, 0x618B40u);
    g_pmNA = g_rowN, Rows(), Save(A1);
}
static void PmFileB(void)  // other numbers of A's things, and some of its own
{
    ChgF(DOG + 8, 500.0f), Chg(g_dogOut, 0), Chg(g_twinA->va, 11), Chg(g_twinB->va, 11), ChgF(STAT(15, 1, 0), 77.0f), ChgF(STAT(15, 2, 5), 20.0f);
    Chg(g_pmL1->va + 4, 5), Chg(g_pmL1->va + 8, 0), Chg(g_pmL1->va + 16, 0), Chg(g_pmL1->va + 24, 0);
    PM_SHUTALL(3, 0x618B28u);
    ChgF(g_pmOwn, F(g_pmOwn) + 1.0f), ChgF(STAT(16, 2, 0), 99.0f), Chg(g_pmL2->va + 4, 4), Chg(g_pmL2->va + 8, 0x618B40u);
    g_pmNB = g_rowN, Rows(), Save(B1);
}
static int PmDogIs(float x, float z, unsigned level) { return F(DOG) == x && F(DOG + 8) == z && U(g_dogOut) == level; }
static int PmStoryIs(unsigned type) { int k, ok = 1; for (k = 1; k < 4 && kPlcStory[0][k]; ++k) ok &= U(Lock(kPlcStory[0][0], kPlcStory[0][k])->va + 4) == type; return ok; }
static int PmA(void) { return PmDogIs(5.0f, 900.0f, 0x1Fu) && U(g_twinA->va) == 5 && U(g_twinB->va) == 5 && F(STAT(15, 2, 0)) == 240.0f && F(STAT(15, 1, 0)) != 77.0f && F(STAT(15, 2, 5)) == 10.0f && U(g_pmL1->va + 4) == 4 && PmStoryIs(4); }
static int PmB(void) { return PmDogIs(-200.0f, 500.0f, 0) && U(g_twinA->va) == 11 && U(g_twinB->va) == 11 && F(STAT(15, 2, 0)) == 120.0f && F(STAT(15, 1, 0)) == 77.0f && F(STAT(15, 2, 5)) == 20.0f && U(g_pmL1->va + 4) == 5 && !U(g_pmL1->va + 8) && PmStoryIs(3); }
static int PmBOwn(void) { float w; memcpy(&w, g_stock + (g_pmOwn - DLO), 4); return F(g_pmOwn) == w + 1.0f && F(STAT(16, 2, 0)) == 99.0f && U(g_pmL2->va + 4) == 4; }
static unsigned PmStock(unsigned va) { unsigned x; memcpy(&x, va >= DLO ? g_stock + (va - DLO) : g_stockS + (va - SLO), 4); return x; }
static int PmWords(const char *mod, PlcWord *w, int want, int wantOut)  // all of a mod's words: in address order, none twice, the game's own numbers in was
{
    const int m = PlcModOf(mod), few = PlcWordsOf(m, w, want - 1), n = m < 0 ? -1 : PlcWordsOf(m, w, 200);
    int i, bad = 0, out = 0;
    for (i = 0; i < n; ++i) bad += (i && w[i].va <= w[i - 1].va) || w[i].was != PmStock(w[i].va) || w[i].mod != m || (!w[i].out && U(w[i].va) != w[i].now), out += w[i].out;
    if (n != want || bad || out != wantOut) return printf("  %s: %d words (%d), %d out (%d), %d bad\n", mod, n, want, out, wantOut, bad), 0;
    return few == -1;  // (one too many for the room)
}
static void TestSeveralMods(void)
{
    static PlcWord wa[200], wb[200], w2[200];
    unsigned va, tw;
    int i, k, bad = 0;
    char rel[MAX_PATH];
    Pack(""), Del(A1), Del(A2), Del(B1), CHECK(Same(g_stock), "stock at the start");
    for (i = 0; i < g_m->spots; ++i) bad += g_m->spot[i].twin >= 0 && g_m->spot[g_m->spot[i].twin].twin != i;
    CHECK(!bad, "a pickup's other half knows it too (%d)", bad);
    for (g_pmL1 = g_lock; g_pmL1->type != 1 || g_pmL1->story; ++g_pmL1) {}
    for (g_pmL2 = g_pmL1 + 1; (g_pmL2->type != 1 && g_pmL2->type != 2) || g_pmL2->story || (g_pmL2->stage == g_pmL1->stage && g_pmL2->door == g_pmL1->door); ++g_pmL2) {}
    for (g_pmOwn = 0, va = DOG + 40; !g_pmOwn; va += 4)
        if (PLK_OF(PlcField(g_m, va)) == PLK_PLACE && PLC_THING(PlcField(g_m, va)) != PLC_THING(PlcField(g_m, DOG))) g_pmOwn = va;
    PmFileA(), PmFileB();
    Pack("Pack A"), CHECK(PmA() && g_plcN == g_pmNA && !g_plcLostN, "A alone: %s", g_logBuf);
    Pack("Pack B"), CHECK(PmB() && PmBOwn() && g_plcN == g_pmNB, "B alone: %s", g_logBuf);
    // both: every thing of the first; of the second what the first does not touch, never a number of a thing the first has
    PmOn(PM_AB, "Pack A");
    CHECK(PmA() && PmBOwn() && !Has(": refused"), "A first: %s", g_logBuf);
    CHECK(Has("one.patch.txt: taken") && Has("b.patch.txt: taken: 4 number(s) of 3 thing(s)") && Has("number(s) of it are not in force: a mod above it"), "the lines: %s", g_logBuf);
    CHECK(g_plcN == g_pmNA + 4 && g_plcLostN == g_pmNB - 4 && PmWords("Pack A", wa, g_pmNA, 0) && PmWords("pack b", wb, g_pmNB, g_pmNB - 4), "whose words: %d in, %d not", g_plcN, g_plcLostN);
    CHECK(PlcModOf("Pack A") == 0 && PlcModOf("Pack B") == 1 && PlcModOf("Pack C") == -1, "their numbers");
    CHECK(PlcHolds(DOG) && !PlcOut(g_dogOut) && PlcItemHeld(g_twinA->va) && PlcWas(g_twinA->va, &tw) && tw == PmStock(g_twinA->va), "what the Randomizer asks: the dog is there");
    PmOn(PM_AB, "Pack A"), CHECK(!Has("places:") && PmA(), "the same again: nothing read");
    // turned round
    PmOn(PM_BA, "Pack B");
    CHECK(PmB() && PmBOwn() && g_plcN == g_pmNB && g_plcLostN == g_pmNA && Has("taken back") && PlcOut(g_dogOut), "B first: nothing of A is left: %s", g_logBuf);
    CHECK(PmWords("Pack B", w2, g_pmNB, 0) && PmWords("Pack A", wa, g_pmNA, g_pmNA), "whose words");
    for (i = bad = 0; i < g_pmNB; ++i) bad += w2[i].va != wb[i].va || w2[i].now != wb[i].now || w2[i].was != wb[i].was;
    CHECK(!bad, "a mod's words are the same wherever it stands");
    Pack(""), CHECK(Same(g_stock) && !g_plcMap && !g_plcLost && !g_plcLostN && !g_rzWas, "Off: back to the byte: %s", g_logBuf);
    // the first one's number of ONE half (its place) holds the pickup in both
    for (va = g_twinA->va; PLK_OF(PlcField(g_m, va)) != PLK_PLACE; va -= 4) {}
    CHECK(PLC_THING(PlcField(g_m, va)) == PLC_THING(PlcField(g_m, g_twinA->va)), "(its own place)");
    ChgF(va, F(va) + 2.0f), Rows(), Save(A1), PmOn(PM_AB, "Pack A");
    CHECK(U(g_twinA->va) == PmStock(g_twinA->va) && U(g_twinB->va) == PmStock(g_twinB->va) && PmDogIs(-200.0f, 500.0f, 0) && PmBOwn() && g_plcLostN == 2, "a pickup moved in one half: B's item stays out in both: %s", g_logBuf);
    // a broken file of one mod leaves the other alone
    Pack(""), PmFileA(), Text(Ln(DOG + 8, 1e9f, 900.0f)), Save(B1), PmOn(PM_AB, "Pack A");
    CHECK(PmA() && Has("b.patch.txt: refused") == 0 && g_plcN == g_pmNA, "a bad number of a thing A has is not judged: %s", g_logBuf);
    Pack(""), Text(Ln(g_pmOwn, 1e9f, F(g_pmOwn))), Save(B1), PmOn(PM_AB, "Pack A");
    CHECK(PmA() && Has("b.patch.txt: refused") && Has(kPlcWhy[PLC_FAR]) && g_plcN == g_pmNA && !g_plcLostN, "the second one's file is bad: %s", g_logBuf);
    Pack(""), PmFileB(), Text("x\n"), Save(A1), PmOn(PM_AB, "Pack A");
    CHECK(PmB() && PmBOwn() && Has("one.patch.txt: refused") && g_plcN == g_pmNB && !g_plcLostN, "the first one's file is bad: B has everything: %s", g_logBuf);
    // old bytes that are not the game's: also where another mod's number stands
    Pack(""), Dog(), Save(A1), Text(Ln(DOG, 1.0f, -70.0f)), Save(B1), PmOn(PM_AB, "Pack A");
    CHECK(DogMoved() && OnlyDog() && Has("b.patch.txt: refused") && Has(kPlcWhy[PLC_OLD]), "a file made over another mod's numbers is refused: %s", g_logBuf);
    // two files of ONE mod for one number: the second is refused, also when a mod above has the thing
    Pack(""), Del(A1), Text(Ln(DOG, 1.0f, -200.0f)), Save(B1), Text(Ln(DOG, 2.0f, -200.0f)), Save("SH4Refined\\custom\\Pack B\\places\\c.patch.txt"), PmOn(PM_AB, "Pack A");
    CHECK(F(DOG) == 1.0f && Has("c.patch.txt: refused") && Has(kPlcWhy[PLC_TAKEN]) && PmWords("Pack B", wb, 1, 0), "the first of the two holds: %s", g_logBuf);
    Pack(""), Dog(), Save(A1), PmOn(PM_AB, "Pack A");
    CHECK(DogMoved() && Has("c.patch.txt: refused") && Has(kPlcWhy[PLC_TAKEN]) && PmWords("Pack B", wb, 1, 1) && F(DOG) == -70.0f, "and the same below another mod: %s", g_logBuf);
    Pack(""), Del("SH4Refined\\custom\\Pack B\\places\\c.patch.txt"), Del(A1), Del(B1);
    // more than 8 files, one thing each
    for (k = 0, va = g_pmOwn; k < 24; va += 4) {
        if (PLK_OF(PlcField(g_m, va)) != PLK_PLACE || (k && PLC_THING(PlcField(g_m, va)) == PLC_THING(PlcField(g_m, w2[k - 1].va)))) continue;
        w2[k].va = va, sprintf_s(rel, sizeof rel, "SH4Refined\\custom\\Pack %c\\places\\n%02d.patch.txt", k & 1 ? 'B' : 'A', k);
        Text(Ln(va, F(va) + 3.0f, F(va))), Save(rel), ++k;
    }
    PmOn(PM_AB, "Pack A");
    for (k = bad = 0; k < 24; ++k) { float x; memcpy(&x, g_stock + (w2[k].va - DLO), 4), bad += F(w2[k].va) != x + 3.0f; }
    CHECK(!bad && g_plcN == 24 && Count(": taken:") == 24, "24 files of two mods, all in (%d not)", bad);
    // the first write into the table fails: nothing of that mod, the other one stands
    Pack(""), CHECK(Same(g_stock), "stock");
    for (k = 0; k < 24; ++k) sprintf_s(rel, sizeof rel, "SH4Refined\\custom\\Pack %c\\places\\n%02d.patch.txt", k & 1 ? 'B' : 'A', k), Del(rel);
    PmFileA(), PmFileB(), g_pokes = 0, g_pokeFailAt = 1, PmOn(PM_AB, "Pack A"), g_pokeFailAt = 0;
    CHECK(PmB() && PmBOwn() && Has("one.patch.txt: refused") && !g_plcLostN, "A cannot be written: B has everything: %s", g_logBuf);
    Pack(""), g_pokes = 0, g_pokeFailAt = 2, PmOn(PM_AB, "Pack A"), g_pokeFailAt = 0;
    CHECK(PmA() && !PmBOwn() && F(g_pmOwn) != 0 && Has("b.patch.txt: refused") && !g_plcLostN && g_plcN == g_pmNA, "B cannot be written: only A, nothing kept of B: %s", g_logBuf);
    PlcEnd(), CHECK(Same(g_stock), "the dll's end"), PlcTakeBack(), g_plcKey = 1, Pack(""), Del(A1), Del(B1);
}
static void TestReadme(void)
{
    const TLock *l;
    Chg(g_dogOut, 0), Example(1, "the dog of the ticket hall (Subway World) is not there");
    Chg(g_twinA->va, 11), Chg(g_twinB->va, 11), Example(2, "Blocked street exit (Subway World), both halves: a Portable Medical Kit for the Pistol Bullets");
    ChgF(STAT(15, 2, 0), 240.0f), ChgF(STAT(15, 2, 5), 15.0f), Example(3, "Sniffer Dog, first look, Normal: health 120 to 240, damage 10 to 15");
    for (l = g_lock; l->type != 1 || l->story; ++l) {}
    Chg(l->va + 4, 4), Chg(l->va + 8, 0x618B40u), Example(4, "the later Ticket hall to the Station office (Subway World): locked for good");
    Chg(l->va + 4, 5), Chg(l->va + 8, 0), Chg(l->va + 16, 0), Chg(l->va + 24, 0), Example(5, "the same door always open");
    printf("examples: pickup %d:%d bit %d, item %u; door %d of stage %d\n", g_twinA->stage, g_twinA->room, g_twinA->taken, U(g_twinA->va), l->door, l->stage);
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
    TestMap(), TestTables(), TestBad(), TestNew(), TestRandom(), TestPack(), TestNewPack(), TestSites(), TestVictims(), TestScans(), TestPromise(), TestSeveralMods(), TestReadme();
    Wipe(full);
    printf("places_test: %d checks, %d failed\n", g_checks, g_fails);
    return g_fails ? 1 : 0;
}
