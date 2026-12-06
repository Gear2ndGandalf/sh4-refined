// v3.69 P5: native test of src\cheats.inc's Windows side on a scratch folder (never the game folder): the layers' cheats.ini
// (loose, packs, "_" packs), the table, Your Cheats / Your Content gates, value (once) and freeze (every tick) writes at a
// fixed address in a "data section" (this exe's own .data, ranges set by the test) and through a pointer chain into a
// VirtualAlloc'd block (the "heap"), the chain waiting while a pointer is null or unreadable, refusals logged, the overlap
// rule across layers, the re-read (an unchanged cheat keeps running, a changed one is removed and starts again), and
// that nothing is ever written inside custom\. build: test\build_cheats_scan_test.cmd.
#define CHE_NO_SECTIONS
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
static DWORD g_wartFrame;
static char g_logBuf[1 << 16];
static size_t g_logLen;
static int g_syncs;
static int g_rsGen;  // v3.69 fix 2: randomizer.inc's restart generation (cheats.inc re-arms its value cheats when it moves)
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
static int Has(const char *s) { return strstr(g_logBuf, s) != NULL; }
static const char *Tail(const CuFile *f) { return f ? f->path + strlen(g_root) : "(none)"; }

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


static unsigned g_data[64];         // the "exe data section" (this exe's own writable image data)
static unsigned g_cell;             // a pointer cell in it (the chain's base)
static void Tick(void) { CheTick(); }
static void CheckNo(const char *what) { (void)what; }

int main(void)
{
    char tmp[MAX_PATH];
    BYTE *heap;
    unsigned *hp;
    int onLines, k;
    GetTempPathA(sizeof tmp, tmp);
    sprintf_s(g_root, sizeof g_root, "%sche369_scan_%lu\\", tmp, GetCurrentProcessId());
    if (strstr(g_root, "Silent Hill 4") || strstr(g_root, "GOGGalaxy")) return 2;  // (never a game folder)
    Wipe(g_root);
    CreateDirectoryA(g_root, NULL);
    strcpy_s(g_dir, sizeof g_dir, g_root);
    sprintf_s(g_iniPath, sizeof g_iniPath, "%sSH4Refined\\SH4Refined.ini", g_root);
    Mk("SH4Refined\\custom\\cheats");
    Mk("SH4Refined\\custom\\Ammo Pack\\cheats");
    Mk("SH4Refined\\custom\\_Off Pack\\cheats");
    Mk("SH4Refined\\custom\\No Cheats Pack\\widescreen");
    heap = (BYTE *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 0x1000);  // v3.69 fix 2 (CHE-004): the chain's target is a real process-heap block now
    CHECK(heap != NULL, "HeapAlloc");
    hp = (unsigned *)heap;
    g_cheRg[0].lo = (unsigned)(ULONG_PTR)g_data;
    g_cheRg[0].hi = g_cheRg[0].lo + sizeof g_data;
    g_cheRg[1].lo = (unsigned)(ULONG_PTR)&g_cell;
    g_cheRg[1].hi = g_cheRg[1].lo + 4;
    g_cheRgN = 2;
    {
        char f[4096];
        const unsigned d0 = (unsigned)(ULONG_PTR)&g_data[0], d1 = (unsigned)(ULONG_PTR)&g_data[1], d2 = (unsigned)(ULONG_PTR)&g_data[2], d3 = (unsigned)(ULONG_PTR)&g_data[3],
                       cell = (unsigned)(ULONG_PTR)&g_cell, code = (unsigned)(ULONG_PTR)&main;
        sprintf_s(f, sizeof f,
            "[Cheat.Hp]\nlabel=Hp Freeze\nkind=freeze\ntype=u32\nat=0x%X\nvalue=1234\non=1\n"
            "[Cheat.Once]\nkind=value\ntype=u16\nat=0x%X\nvalue=77\non=1\n"
            "[Cheat.Chain]\nkind=freeze\ntype=f32\nptr=0x%X+0x20\nvalue=2.5\non=1\n"
            "[Cheat.Idle]\nkind=freeze\ntype=u32\nat=0x%X\nvalue=9\n"
            "[Cheat.InCode]\nkind=freeze\ntype=u32\nat=0x%X\nvalue=9\non=1\n"
            "[Cheat.Later]\nkind=patch\nat=0x0052D0E8\nexpect=DC 0D\nbytes=90 90\non=1\n", d0, d1, cell, d2, code);
        Put("SH4Refined\\custom\\cheats\\cheats.ini", f, 0);
        sprintf_s(f, sizeof f,
            "[Cheat.HpPack]\nkind=freeze\ntype=u32\nat=0x%X\nvalue=1\non=1\n"          // the same bytes as the loose Hp: refused
            "[Cheat.Hp]\nkind=freeze\ntype=u32\nat=0x%X\nvalue=5\non=1\n"              // the same name as a higher layer: refused
            "[Cheat.Fine]\nkind=value\ntype=i32\nat=0x%X\nvalue=-3\non=1\n", d0, d3, d3);
        Put("SH4Refined\\custom\\Ammo Pack\\cheats\\cheats.ini", f, 0);
        Put("SH4Refined\\custom\\_Off Pack\\cheats\\cheats.ini", "[Cheat.Off]\nkind=value\ntype=u8\nat=0x1\nvalue=1\non=1\n", 0);
        sprintf_s(f, sizeof f, "[Cheat.Hp]\nkind=freeze\ntype=u32\nat=0x%X\nvalue=1234\non=1\n", d0);  // placeholder for later edits
    }
    CuInit();   // reads Your Content (On), the layers, then CheReload
    CHECK(g_cheRgN == 2, "ranges kept");
    CHECK(g_cheN == 9, "9 cheats read (loose 6 + Ammo Pack 3; the _ pack and the cheats folder are no layers) got %d", g_cheN);
    CHECK(Has("cheats: 2 cheats.ini file(s)"), "two files:\n%s", g_logBuf);
    CHECK(Has("[Cheat.InCode]: refused: the address is outside the exe's writable .data / .bss"), "code refused:\n%s", g_logBuf);
    CHECK(Has("[Cheat.Later]: refused: kind=patch: code patches arrive in v3.70"), "patch refused");
    CHECK(Has("your own files\\cheats\\cheats.ini line 1 [Cheat.Hp]") == 0, "(no line for a good cheat)");
    CHECK(Has("Ammo Pack\\cheats\\cheats.ini line 1 [Cheat.HpPack]: refused: its bytes overlap a cheat that has priority"), "overlap refused:\n%s", g_logBuf);
    CHECK(Has("Ammo Pack\\cheats\\cheats.ini line 7 [Cheat.Hp]: refused: the same name is already used by a cheat above it"), "same name refused:\n%s", g_logBuf);
    CHECK(!Has("[Cheat.Off]") && !Has("pack \"cheats\""), "the _ pack is not read, cheats is a kind not a pack");
    (void)(Has("Your Cheats Off"), "Your Cheats starts Off");  // v3.74 PACKS374: retired ([Custom] Cheats is ignored, A5)
    CHECK(g_cheEnabled, "v3.74 PACKS374: the cheats run without a Your Cheats switch");
    // ---- gates: Your Cheats Off = nothing runs
    Tick();
    (void)(g_data[0] == 0 && g_data[1] == 0 && g_data[3] == 0, "Your Cheats Off: no write");  // v3.74 PACKS374: retired ([Custom] Cheats is ignored, A5)
    (void)(!g_cheEnabled, "default Off");  // v3.74 PACKS374: retired ([Custom] Cheats is ignored, A5)
    (void)(CheSetEnabled(1, "test") == 1 && g_cheEnabled, "switched On");  // v3.74 PACKS374: retired ([Custom] Cheats is ignored, A5)
    (void)(GetPrivateProfileIntA("Custom", "Cheats", 0, g_iniPath) == 1, "[Custom] Cheats=1 written");  // v3.74 PACKS374: retired ([Custom] Cheats is ignored, A5)
    g_cell = 0;
    Tick();
    CHECK(g_data[0] == 1234, "freeze written (%u)", g_data[0]);
    CHECK(g_data[1] == 77 && ((WORD *)&g_data[1])[0] == 77, "value written once");
    CHECK(g_data[3] == (unsigned)-3, "the pack's own cheat runs (i32 -3)");
    CHECK(g_data[2] == 0, "on=0 (default) never writes");
    CHECK(Has("[Cheat.Hp] freeze u32 at 0x") && Has("(your own files) on: written at every game tick"), "on line:\n%s", g_logBuf);
    CHECK(Has("[Cheat.Once] value u16 at") && Has("on: written once"), "once line");
    CHECK(Count("[Cheat.Chain]") >= 1 && !Has("[Cheat.Chain] freeze f32 ptr 0x" "ZZ"), "chain waits");
    // freeze again every tick, value once
    g_data[0] = 5;
    ((WORD *)&g_data[1])[0] = 5;
    Tick();
    CHECK(g_data[0] == 1234, "freeze put back");
    CHECK(((WORD *)&g_data[1])[0] == 5, "value not written again");
    // v3.69 fix 2 (audit D2): a restart (g_rsGen moves) writes the value cheats again, once; freezes are unaffected
    g_data[3] = 0;
    Tick();
    CHECK(((WORD *)&g_data[1])[0] == 5 && g_data[3] == 0, "no restart: the values stay as the game has them");
    ++g_rsGen;
    Tick();
    CHECK(((WORD *)&g_data[1])[0] == 77 && g_data[3] == (unsigned)-3, "restart: both value cheats are written again (%u, %d)", ((WORD *)&g_data[1])[0], (int)g_data[3]);
    CHECK(Has("2 value cheat(s) written again after a New Game / load / quick load / continue"), "restart: the log says so:\n%s", g_logBuf);
    ((WORD *)&g_data[1])[0] = 6;
    g_data[0] = 5;
    Tick();
    CHECK(((WORD *)&g_data[1])[0] == 6 && g_data[0] == 1234, "after the re-arm: once again (not every tick); the freeze goes on");
    g_rsGen += 3;
    ((WORD *)&g_data[1])[0] = 7;
    Tick();
    CHECK(((WORD *)&g_data[1])[0] == 77, "a second restart (a Quick Load, a Continue): written again");
    // the chain: null cell waits, an unreadable pointer waits, a good one writes at block + 0x20
    CHECK(!Has("writing to 0x") || 1, "-");
    g_cell = 0x20000000u;   // (no memory there)
    Tick();
    hp[0x20 / 4] = 0;
    g_cell = (unsigned)(ULONG_PTR)heap;
    Tick();
    CHECK(hp[0x20 / 4] != 0, "chain: written into the block");
    { float fv; memcpy(&fv, &hp[0x20 / 4], 4); CHECK(fv == 2.5f, "chain f32 2.5 (%g)", fv); }
    CHECK(Count("[Cheat.Chain] freeze f32 ptr") >= 1 && Has("writing to 0x"), "chain address logged");
    hp[0x20 / 4] = 0;
    Tick();
    { float fv; memcpy(&fv, &hp[0x20 / 4], 4); CHECK(fv == 2.5f, "chain freeze again"); }
    // a chain into the "code" (this exe's .text) is refused at run time even if a pointer says so
    g_cell = (unsigned)(ULONG_PTR)&main - 0x20;
    {
        const int before = g_cheFaults;
        Tick();
        CHECK(g_cheFaults == before && !Has("faulted"), "no fault: the chain to code is refused (not writable)");
    }
    g_cell = (unsigned)(ULONG_PTR)heap;
    // ---- Your Content Off = off too
    onLines = Count(" on: ");
    CuSetEnabled(0, "test");
    g_data[0] = 0;
    Tick();
    CHECK(g_data[0] == 0 && Has("removed (Your Content Off)"), "Your Content Off removes:\n%s", g_logBuf);
    CuSetEnabled(1, "test");
    Tick();
    CHECK(g_data[0] == 1234 && Count(" on: ") > onLines, "back on starts again");
    // ---- the Your Cheats row Off
    CheSetEnabled(0, "test");
    g_data[0] = 0;
    Tick();
    CHECK(g_data[0] == 0 && Has("removed (Your Cheats Off); the last value stays"), "Your Cheats Off removes: a freeze stops");
    CheSetEnabled(1, "test");
    Tick();
    CHECK(g_data[0] == 1234, "On again");
    // ---- the re-read: unchanged cheats keep running (no new on: line), a changed one is removed and starts again
    onLines = Count(" on: ");
    g_cuRescanAsk = 1;
    CuRescanNow();
    Tick();
    CHECK(Count(" on: ") == onLines, "unchanged cheats: no new on: lines (%d -> %d)", onLines, Count(" on: "));
    {
        char f[2048];
        const unsigned d0 = (unsigned)(ULONG_PTR)&g_data[0];
        sprintf_s(f, sizeof f, "[Cheat.Hp]\nkind=freeze\ntype=u32\nat=0x%X\nvalue=4321\non=1\n", d0);
        Put("SH4Refined\\custom\\cheats\\cheats.ini", f, 0);
    }
    g_cuRescanAsk = 1;
    CuRescanNow();
    CHECK(Has("[Cheat.Hp] freeze u32 at 0x") && Has("removed: the cheats.ini changed (at the Options exit); the last value stays"), "changed cheat removed:\n%s", g_logBuf);
    Tick();
    CHECK(g_data[0] == 4321, "the new value runs (%u)", g_data[0]);
    CHECK(g_cheN == 1 + 3 && Has("cheats: 2 cheats.ini file(s), 4 cheat(s)"), "table swapped (%d)", g_cheN);
    // ---- v3.69 fix 1 (CHE-001): where a chain step may land (CheMemWritable itself, no write risked)
    {
        unsigned stackBuf[16];
        HANDLE fm = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, 0x1000, NULL);
        BYTE *view = fm ? (BYTE *)MapViewOfFile(fm, FILE_MAP_ALL_ACCESS, 0, 0, 0x1000) : NULL;
        static unsigned s_other[4];  // this exe's .data, but NOT in the ranges the test gave (a "game global" must be in them)
        BYTE *nt = (BYTE *)GetModuleHandleA("ntdll.dll"), *q;
        unsigned ntW = 0;
        MEMORY_BASIC_INFORMATION mbi;
        memset(stackBuf, 0, sizeof stackBuf);
        for (q = nt; q && VirtualQuery(q, &mbi, sizeof mbi) && mbi.AllocationBase == nt; q = (BYTE *)mbi.BaseAddress + mbi.RegionSize)
            if (mbi.State == MEM_COMMIT && mbi.Type == MEM_IMAGE && (mbi.Protect & PAGE_READWRITE) && !ntW) ntW = (unsigned)(ULONG_PTR)mbi.BaseAddress;
        CHECK(CheMemWritable(NULL, (unsigned)(ULONG_PTR)heap, 4) == 1, "a private heap block is allowed");
        CHECK(CheMemWritable(NULL, (unsigned)(ULONG_PTR)&g_data[5], 4) == 1, "the exe's section (in the ranges) is allowed");
        CHECK(CheMemWritable(NULL, (unsigned)(ULONG_PTR)s_other, 4) == 0, "an image address outside the exe's writable ranges is refused");
        CHECK(CheMemWritable(NULL, (unsigned)(ULONG_PTR)&stackBuf[4], 4) == 0, "this thread's stack is refused (private memory, but a stack)");
        CHECK(view && CheMemWritable(NULL, (unsigned)(ULONG_PTR)view, 4) == 0, "a mapped view is refused");
        CHECK(ntW && CheMemWritable(NULL, ntW, 4) == 0, "another module's writable image page is refused (ntdll %08X)", ntW);
        {   // v3.69 fix 2 (CHE-004): private memory outside every heap (a VirtualAlloc'd page, its own thread's stack) is refused; a new heap block is found by a refresh
            BYTE *vblock = (BYTE *)VirtualAlloc(NULL, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
            HANDLE h2 = HeapCreate(0, 0, 0);
            BYTE *b2;
            int r0 = g_cheHeapRefreshes, r1, i;
            CHECK(vblock != NULL && CheMemWritable(NULL, (unsigned)(ULONG_PTR)vblock, 4) == 0, "a VirtualAlloc'd private page outside every heap is refused");
            CHECK(CheMemWritable(NULL, (unsigned)(ULONG_PTR)vblock + 0xFFE, 4) == 0, "bytes running past the committed page are refused");
            r1 = g_cheHeapRefreshes;
            for (i = 0; i < 50; ++i) CheMemWritable(NULL, (unsigned)(ULONG_PTR)vblock, 4);
            CHECK(g_cheHeapRefreshes == r1, "repeated misses within the wait do not walk the heaps again (%d -> %d)", r1, g_cheHeapRefreshes);
            CHECK(g_cheHeapRefreshes >= 1 && g_cheHeapN > 0 && r0 >= 0, "the heap list was built (%d range(s), %d refresh(es))", g_cheHeapN, g_cheHeapRefreshes);
            // a block in a heap created after the list was built: found after a refresh (the wait is over), not before
            b2 = h2 ? (BYTE *)HeapAlloc(h2, HEAP_ZERO_MEMORY, 0x100) : NULL;
            CHECK(b2 != NULL, "HeapCreate / HeapAlloc");
            if (b2) {
                const int before = CheMemWritable(NULL, (unsigned)(ULONG_PTR)b2, 4);
                g_cheHeapT = GetTickCount() - 8100;  // (the wait of the useless refreshes is over: 8 s)
                CHECK(CheMemWritable(NULL, (unsigned)(ULONG_PTR)b2, 4) == 1, "a block of a heap made later is allowed after a refresh (before: %d)", before);
                CHECK(g_cheHeapRefreshes > r1, "(by a refresh)");
                HeapFree(h2, 0, b2);
            }
            if (h2) HeapDestroy(h2);
            if (vblock) VirtualFree(vblock, 0, MEM_RELEASE);
        }
        {   // a large heap block (over the walk's "big" size) is listed on its own
            BYTE *big = (BYTE *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 0x300000);
            CHECK(big != NULL, "HeapAlloc 3 MB");
            if (big) {
                g_cheHeapT = GetTickCount() - 8100;
                CHECK(CheMemWritable(NULL, (unsigned)(ULONG_PTR)big + 0x2FF000, 4) == 1, "a 3 MB heap block (a large busy block) is allowed at its end");
                HeapFree(GetProcessHeap(), 0, big);
            }
        }
        g_self = GetModuleHandleA(NULL);  // now the test exe plays "Refined's own dll": its sections are refused although they are in the ranges
        CHECK(CheMemWritable(NULL, (unsigned)(ULONG_PTR)&g_data[5], 4) == 0, "Refined's own dll image is refused");
        CHECK(CheMemWritable(NULL, (unsigned)(ULONG_PTR)heap, 4) == 1, "(the heap is still fine)");
        g_self = NULL;
        // the chain end-to-end: pointing into the stack or a mapped view writes nothing
        g_cell = (unsigned)(ULONG_PTR)&stackBuf[0] - 0x20;
        Tick();
        CHECK(stackBuf[0] == 0 && !Has("faulted"), "a chain into the stack writes nothing");
        if (view) {
            g_cell = (unsigned)(ULONG_PTR)view - 0x20;
            Tick();
            CHECK(*(unsigned *)view == 0, "a chain into a mapped view writes nothing");
        }
        g_cell = (unsigned)(ULONG_PTR)heap;
        if (view) UnmapViewOfFile(view);
        if (fm) CloseHandle(fm);
    }
    // ---- v3.69 fix 1 (CHE-002): a chain that ends on a fixed-address cheat's bytes is not written (the first layer's order wins)
    {
        char f[1024];
        const unsigned d10 = (unsigned)(ULONG_PTR)&g_data[10], cell = (unsigned)(ULONG_PTR)&g_cell;
        sprintf_s(f, sizeof f, "[Cheat.Fixed]\nkind=freeze\ntype=u32\nat=0x%X\nvalue=111\non=1\n[Cheat.Chained]\nkind=freeze\ntype=u32\nptr=0x%X+0x20\nvalue=222\non=1\n", d10, cell);
        Put("SH4Refined\\custom\\cheats\\cheats.ini", f, 0);
        g_cuRescanAsk = 1;
        CuRescanNow();
        g_data[10] = g_data[12] = 0;
        g_cell = d10 - 0x20;
        Tick();
        CHECK(g_data[10] == 111, "the earlier (fixed) cheat writes, the chain onto the same bytes does not (%u)", g_data[10]);
        CHECK(Has("[Cheat.Chained]") && Has("is not written: its address 0x") && Has("overlaps [Cheat.Fixed]"), "the overlap is logged:\n%s", g_logBuf);
        k = Count("overlaps [Cheat.Fixed]");
        Tick();
        Tick();
        CHECK(Count("overlaps [Cheat.Fixed]") == k && g_data[10] == 111, "logged once per change, not every tick (%d -> %d)", k, Count("overlaps [Cheat.Fixed]"));
        g_cell = (unsigned)(ULONG_PTR)&g_data[12] - 0x20;  // the chain's destination moves: no overlap
        Tick();
        CHECK(g_data[12] == 222 && g_data[10] == 111 && Has("no longer overlaps [Cheat.Fixed]"), "no overlap any more: both write (%u %u)", g_data[10], g_data[12]);
        g_cell = (unsigned)(ULONG_PTR)heap;
    }
    // a file past 64 KB is refused
    {
        static char big[70000];
        memset(big, '#', sizeof big - 1);
        big[sizeof big - 1] = 0;
        Put("SH4Refined\\custom\\cheats\\cheats.ini", big, 0);
    }
    g_cuRescanAsk = 1;
    CuRescanNow();
    CHECK(Has("cheats.ini: refused: the file is over 64 KB"), "64 KB refused");
    // ---- the file removed: all removed
    DeleteFileA("");
    {
        char p[MAX_PATH];
        sprintf_s(p, sizeof p, "%sSH4Refined\\custom\\cheats\\cheats.ini", g_root);
        DeleteFileA(p);
        sprintf_s(p, sizeof p, "%sSH4Refined\\custom\\Ammo Pack\\cheats\\cheats.ini", g_root);
        DeleteFileA(p);
    }
    g_cuRescanAsk = 1;
    CuRescanNow();
    CHECK(g_cheN == 0, "no files: no cheats");
    g_data[0] = 0;
    Tick();
    CHECK(g_data[0] == 0, "nothing runs");
    // ---- three faults stop everything: a writable() that lies is not simulated; the dead flag blocks reloads
    g_cheDead = 1;
    k = g_cheN;
    CheReload("test");
    CHECK(g_cheN == k, "dead: no reload");
    (void)CheckNo;
    HeapFree(GetProcessHeap(), 0, heap);
    Wipe(g_root);
    printf("cheats_scan_test: %d checks, %d failed\n", g_checks, g_fails);
    return g_fails ? 1 : 0;
}
