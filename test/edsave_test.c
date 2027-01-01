// v3.110.0 EDITOR E6: the test of the editor's writer: src\edsave_sim.h against the real reader (src\places_sim.h, unchanged:
// v3.105.0 .. v3.108.0's) on the stock exe's bytes, and src\edsave.inc on real files in test\out\edsave_scratch with every disk
// call made to fail. build: test\build_edsave_test.cmd
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- the fake layer: call number g_at fails (once, or with every later write when g_full)
static int g_call, g_at, g_full, g_fired, g_corrupt, g_flushes, g_dead;  // g_dead: from call g_at on nothing works any more (a crash)
static DWORD g_err = ERROR_DISK_FULL;
static int Trip(int writes)
{
    ++g_call;
    if (!g_at || g_call < g_at || (g_call > g_at && !g_dead && !(g_full && writes))) return 0;
    g_fired = 1;
    SetLastError(g_err);
    return 1;
}
static HANDLE T_CreateFile(LPCWSTR p, DWORD a, DWORD s, LPSECURITY_ATTRIBUTES sa, DWORD d, DWORD f, HANDLE t)
{
    return Trip(d == CREATE_NEW) ? INVALID_HANDLE_VALUE : CreateFileW(p, a, s, sa, d, f, t);
}
static BOOL T_WriteFile(HANDLE f, LPCVOID b, DWORD n, LPDWORD put, LPOVERLAPPED o)
{
    if (Trip(1)) {
        WriteFile(f, b, n / 2, put, o);  // (half of it stands there)
        SetLastError(g_err);
        return FALSE;
    }
    return WriteFile(f, b, n, put, o);
}
static BOOL T_Flush(HANDLE f) { ++g_flushes; return Trip(1) ? FALSE : FlushFileBuffers(f); }
static BOOL T_ReadFile(HANDLE f, LPVOID b, DWORD n, LPDWORD got, LPOVERLAPPED o)
{
    BOOL ok;
    if (Trip(0)) return FALSE;
    ok = ReadFile(f, b, n, got, o);
    if (ok && g_corrupt && *got > 20 && !--g_corrupt) ((char *)b)[20] ^= 1;
    return ok;
}
static BOOL T_Close(HANDLE f)
{
    const int t = Trip(0);
    CloseHandle(f);
    if (t) SetLastError(g_err);
    return !t;
}
static BOOL T_Move(LPCWSTR a, LPCWSTR b, DWORD fl) { return Trip(0) ? FALSE : MoveFileExW(a, b, fl); }
static BOOL T_MkDir(LPCWSTR p, LPSECURITY_ATTRIBUTES sa) { return Trip(1) ? FALSE : CreateDirectoryW(p, sa); }
static BOOL T_Delete(LPCWSTR p) { return Trip(0) ? FALSE : DeleteFileW(p); }
static BOOL T_RmDir(LPCWSTR p) { return Trip(0) ? FALSE : RemoveDirectoryW(p); }
#define EDW_CreateFile T_CreateFile
#define EDW_WriteFile T_WriteFile
#define EDW_Flush T_Flush
#define EDW_ReadFile T_ReadFile
#define EDW_Close T_Close
#define EDW_Move T_Move
#define EDW_MkDir T_MkDir
#define EDW_Delete T_Delete
#define EDW_RmDir T_RmDir
static WORD g_day = 30;  // v3.117.0 PACKS
static void T_Today(SYSTEMTIME *t) { memset(t, 0, sizeof *t), t->wYear = 2026, t->wMonth = 2, t->wDay = g_day; }
#define EDW_Today T_Today
#define SH4WM_VERSION "3.117.0"
#include "../src/edsave.inc"
#include "../src/packs_sim.h"  // (the reader of a pack.ini)
#include "edsave_golden.h"

static int g_bad, g_checks;
#define CHECK(x, ...) do { ++g_checks; if (!(x)) { if (++g_bad <= 40) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)

// ---- the stock exe as it lies in memory
static unsigned char *g_img;
static unsigned g_exeSize, g_start[PLC_STARTS];
static PlcU64 g_exeMark;
static PlcMap g_map;
static unsigned *g_words;  // the place and turn words
static int g_nWords;
#define MEM (g_img + (PLC_LO - 0x400000u))
static int LoadExe(const char *path)
{
    FILE *f = fopen(path, "rb");
    unsigned char *b;
    const IMAGE_NT_HEADERS32 *nt;
    const IMAGE_SECTION_HEADER *s;
    int i, k;
    if (!f) return 0;
    b = (unsigned char *)malloc(64u << 20);
    g_exeSize = (unsigned)fread(b, 1, 64u << 20, f);
    fclose(f);
    g_exeMark = PlcFnv(PLC_FNV0, b, g_exeSize);
    nt = (const IMAGE_NT_HEADERS32 *)(b + ((const IMAGE_DOS_HEADER *)b)->e_lfanew);
    g_img = (unsigned char *)calloc(1, nt->OptionalHeader.SizeOfImage);
    s = IMAGE_FIRST_SECTION(nt);
    for (i = 0; i < nt->FileHeader.NumberOfSections; ++i)
        memcpy(g_img + s[i].VirtualAddress, b + s[i].PointerToRawData, s[i].SizeOfRawData);
    free(b);
    for (k = 0; k < PLC_STARTS; ++k) memcpy(&g_start[k], g_img + ((k >= 13 ? 0x6553D8u : 0x6553A4u) - 0x400000u) + 4 * (k % 13), 4);
    if (!PlcMapMake(&g_map, MEM, g_start, PLC_STARTS)) return 0;
    g_words = (unsigned *)malloc(PLC_WORDS * sizeof *g_words);
    for (i = 0; i < PLC_WORDS; ++i)
        if (PLK_OF(g_map.f[i]) == PLK_PLACE || PLK_OF(g_map.f[i]) == PLK_TURN) g_words[g_nWords++] = PLC_LO + 4u * i;
    return 1;
}

static unsigned g_rnd = 12345;
static unsigned Rnd(unsigned n) { g_rnd = g_rnd * 1103515245u + 12345u; return (g_rnd >> 8) % n; }

static EdsChange Ch(unsigned va, int len, int kind, unsigned now, unsigned old)
{
    EdsChange c;
    memset(&c, 0, sizeof c);
    c.va = va, c.len = (unsigned char)len, c.kind = (unsigned char)kind;
    memcpy(c.now, &now, len), memcpy(c.old, &old, len);
    return c;
}
// a place / turn change that the real reader must take: the stock word, its low bytes moved
static EdsChange Real(unsigned va)
{
    unsigned old, now, off = Rnd(8) == 0 ? Rnd(2) : 0, len = off || Rnd(10) == 0 ? 1 + Rnd(2) : 4;
    float v;
    EdsChange c;
    memcpy(&old, MEM + (va - PLC_LO), 4);
    if (len == 4) v = (PLK_OF(g_map.f[(va - PLC_LO) / 4]) == PLK_TURN) ? Rnd(628) / 100.0f - 3.14f : (int)Rnd(20000) - 10000.0f, memcpy(&now, &v, 4);
    else now = old ^ (Rnd(65535) + 1);
    c = Ch(va + off, (int)len, (PLK_OF(g_map.f[(va - PLC_LO) / 4]) == PLK_TURN) ? EDS_TURN : EDS_PLACE, now >> (8 * off), old >> (8 * off));
    if (Rnd(3) == 0) snprintf(c.what, sizeof c.what, "Sniffer dog %u:%u \xC3\xA9", Rnd(13), Rnd(30));
    return c;
}

// this test's own reading of a patch file: the bytes it writes, into out (address -> byte); -1 = lines not ascending
typedef struct { unsigned va; unsigned char now, old; } Byte;
static int Decode(const EdsText *t, Byte *out)
{
    const char *s = (const char *)t->b;
    unsigned last = 0;
    int n = 0, line = 0;
    for (; s && *s; s = strchr(s, '\n'), s = s ? s + 1 : NULL) {
        unsigned va, len, i, x, y;
        const char *p;
        if (++line <= 2 || !strncmp(s, "end ", 4)) continue;
        if (sscanf(s, "%8X %X", &va, &len) != 2 || len < 1 || len > EDS_JOIN_MAX || va < last) return -1;
        p = strchr(strchr(s, ' ') + 1, ' ') + 1;
        for (i = 0; i < len; ++i) {
            sscanf(p + 2 * i, "%2X", &x), sscanf(p + 2 * len + 1 + 2 * i, "%2X", &y);
            out[n].va = va + i, out[n].now = (unsigned char)x, out[n++].old = (unsigned char)y;
        }
        last = va + len;
    }
    return n;
}
static int FrameGood(const EdsText *t)  // the real reader gets past head, exe, end line, line count and sum
{
    static PlcWord w[1];
    PlcResult r;
    return PlcParse(t->b, t->len, g_exeSize, g_exeMark, MEM, &g_map, w, 0, &r) || r.why >= PLC_FORM;
}

// one list: everything built is what the list says
static void CheckList(const EdsChange *c, int n, int it)
{
    static PlcWord w[40000];
    static Byte got[2][170000];
    static EdsChange back[EDS_CHANGES_MAX];
    static unsigned char mem2[PLC_HI - PLC_LO];
    EdsPack p;
    EdsList l;
    PlcResult r;
    int i, k, m1 = 0, m2 = 0, d1, d2 = 0, why = EdsBuild(&p, c, n, g_exeSize, g_exeMark, "Test", "me", "a line");
    CHECK(!why, "list %d: build %d", it, why);
    if (why) return;
    // file 1: the real reader takes it and writes exactly the place and turn changes
    CHECK(PlcParse(p.f[0].b, p.f[0].len, g_exeSize, g_exeMark, MEM, &g_map, w, 40000, &r), "list %d: reader refuses file 1: %s", it, kPlcWhy[r.why]);
    memcpy(mem2, MEM, sizeof mem2);
    for (i = 0; i < r.n; ++i) memcpy(mem2 + (w[i].va - PLC_LO), &w[i].now, 4);
    for (i = 0; i < n; ++i)
        if (EdsFileOf(c[i].kind) == 1) {
            CHECK(!memcmp(mem2 + (c[i].va - PLC_LO), c[i].now, c[i].len), "list %d: change %d not as written", it, i);
            memcpy(mem2 + (c[i].va - PLC_LO), MEM + (c[i].va - PLC_LO), c[i].len);
            m1 += c[i].len;
        } else
            m2 += c[i].len;
    CHECK(!memcmp(mem2, MEM, sizeof mem2), "list %d: file 1 writes more than the list", it);
    d1 = Decode(&p.f[0], got[0]);
    CHECK(d1 == m1, "list %d: file 1 has %d bytes, list %d", it, d1, m1);
    CHECK((p.f[1].len != 0) == (m2 != 0), "list %d: file 2 there %d, other bytes %d", it, p.f[1].len != 0, m2);
    if (p.f[1].len) {
        d2 = Decode(&p.f[1], got[1]);
        CHECK(d2 == m2 && FrameGood(&p.f[1]), "list %d: file 2: %d bytes, list %d", it, d2, m2);
    }
    for (i = 0; i < n; ++i) {  // every byte in the right file, new and old
        const int f = EdsFileOf(c[i].kind) - 1, nb = f ? d2 : d1;
        int lo = 0, hi = nb;
        while (lo < hi) { const int mid = (lo + hi) / 2; if (got[f][mid].va < c[i].va) lo = mid + 1; else hi = mid; }
        for (k = 0; k < c[i].len; ++k)
            if (lo + k >= nb || got[f][lo + k].va != c[i].va + k || got[f][lo + k].now != c[i].now[k] || got[f][lo + k].old != c[i].old[k]) break;
        CHECK(k == c[i].len, "list %d: change %d missing from file %d", it, i, f + 1);
    }
    why = EdsReadList(p.f[3].b, p.f[3].len, g_exeSize, g_exeMark, back, EDS_CHANGES_MAX, &l);
    CHECK(!why && l.n == n, "list %d: the editor's list reads %d, %d of %d", it, why, l.n, n);
    for (i = 0; i < l.n && i < n; ++i)
        CHECK(back[i].va == c[i].va && back[i].len == c[i].len && back[i].kind == c[i].kind && !memcmp(back[i].now, c[i].now, 4) &&
                  !memcmp(back[i].old, c[i].old, 4) && !strcmp(back[i].what, c[i].what[0] ? c[i].what : kEdsWords[c[i].kind]),
              "list %d: change %d reads back differently", it, i);
    CHECK(l.rec[0].has && l.rec[0].size == p.f[0].len && l.rec[0].sum == PlcFnv(PLC_FNV0, p.f[0].b, p.f[0].len) && l.rec[2].has &&
              l.rec[1].has == (p.f[1].len != 0), "list %d: the records of the files", it);
    EdsFree(&p);
}

static void TestLists(void)
{
    static EdsChange c[2000];
    static unsigned char used[0x100000];
    int it;
    for (it = 0; it < 2000; ++it) {
        int n = 0, want = 1 + (int)Rnd(it % 50 ? 40 : 1500), tries;
        memset(used, 0, sizeof used);
        for (tries = 0; tries < want; ++tries) {
            EdsChange e;
            const int what = (int)Rnd(8);
            if (what < 5) {
                const int at = (int)Rnd(g_nWords - 4);
                int run = Rnd(3) ? 1 : 3, k;  // (runs: neighbours)
                for (k = 0; k < run && n < 2000; ++k) {
                    const unsigned va = g_words[at + k];
                    if (used[(va - 0x5B0000) / 4]) continue;
                    used[(va - 0x5B0000) / 4] = 1;
                    c[n++] = Real(va);
                }
                continue;
            }
            {
                const int kind = EDS_GONE + (int)Rnd(4);
                unsigned va = (kind == EDS_STAT ? 0x5B8D80u : 0x634200u) + 4u * Rnd(2000);
                if (used[(va - 0x5B0000) / 4]) continue;
                used[(va - 0x5B0000) / 4] = 1;
                e = Ch(va, 1 + (int)Rnd(4), kind, Rnd(1u << 30), Rnd(1u << 30));
                if (Rnd(2) == 0) e.len = 4;
                c[n++] = e;
            }
        }
        CheckList(c, n, it);
    }
    CheckList(c, 0, -1);  // the empty list
    {   // empty: the two-line frame, zero changes
        EdsPack p;
        PlcResult r;
        static PlcWord w[1];
        CHECK(!EdsBuild(&p, c, 0, g_exeSize, g_exeMark, "E", "", ""), "empty builds");
        CHECK(PlcParse(p.f[0].b, p.f[0].len, g_exeSize, g_exeMark, MEM, &g_map, w, 0, &r) && r.n == 0 && !p.f[1].len, "empty: %s", kPlcWhy[r.why]);
        CHECK(!strcmp((char *)p.f[2].b, "[Pack]\nname=E\n"), "empty pack.ini: %s", p.f[2].b);
        EdsFree(&p);
    }
    {   // neighbours: same kind one line, different kinds two; at most EDS_JOIN_MAX
        EdsChange j[20];
        EdsPack p;
        Byte b[200];
        int i, lines = 0;
        const unsigned char *s;
        j[0] = Ch(PLC_LO + 0x100, 4, EDS_PLACE, 1, 2), j[1] = Ch(PLC_LO + 0x104, 4, EDS_PLACE, 3, 4), j[2] = Ch(PLC_LO + 0x108, 4, EDS_TURN, 5, 6);
        for (i = 0; i < 12; ++i) j[3 + i] = Ch(0x634200u + 4u * i, 4, EDS_LOCK, i, i);
        j[15] = Ch(0x634200u + 48, 4, EDS_ITEM, 1, 2);
        CHECK(!EdsBuild(&p, j, 16, 1, 2, "a", "", ""), "join builds");
        CHECK(strstr((char *)p.f[0].b, " 8 0100000003000000 ") && strstr((char *)p.f[0].b, " 4 05000000 "), "file 1 joins by kind: %s", p.f[0].b);
        for (s = p.f[1].b; *s; ++s) lines += *s == '\n';
        CHECK(lines == 6 && Decode(&p.f[1], b) == 52, "file 2: 32 + 16 + 4 bytes in three lines (%d lines)", lines);
        EdsFree(&p);
    }
}

static void TestLimits(void)
{
    static EdsChange c[EDS_CHANGES_MAX + 1];
    EdsPack p;
    int i, why;
    for (i = 0; i <= EDS_CHANGES_MAX; ++i) c[i] = Ch(PLC_LO + 2u * i, 1, EDS_PLACE, 1, 2);
    why = EdsBuild(&p, c, PLC_LINE_MAX - 3, g_exeSize, g_exeMark, "a", "", "");
    CHECK(!why, "%d changes: %d", PLC_LINE_MAX - 3, why);
    if (!why) {
        static EdsList l;
        CHECK(FrameGood(&p.f[0]), "the real reader takes a file of 40000 lines");
        CHECK(!EdsReadList(p.f[3].b, p.f[3].len, 0, 0, NULL, 0, &l) && l.n == PLC_LINE_MAX - 3, "its list reads (%d)", l.n);
        EdsFree(&p);
    }
    why = EdsBuild(&p, c, PLC_LINE_MAX - 2, g_exeSize, g_exeMark, "a", "", "");
    CHECK(why == EDS_LINES, "40001 lines refused: %d", why);
    if (!why) EdsFree(&p);
    why = EdsBuild(&p, c, EDS_CHANGES_MAX + 1, g_exeSize, g_exeMark, "a", "", "");
    CHECK(why == EDS_COUNT, "over the count: %d", why);
    for (i = 0; i <= EDS_CHANGES_MAX; ++i) c[i] = Ch(0x700000u + 8u * i, 4, EDS_STAT, 1, 2);
    why = EdsBuild(&p, c, EDS_CHANGES_MAX, g_exeSize, g_exeMark, "a", "", "");
    CHECK(why == EDS_LINES, "file 2 over the line limit: %d", why);
    if (!why) EdsFree(&p);
}

static void TestRefused(void)
{
    static const struct { EdsChange c[2]; int n, why; } *t;
    EdsChange a[2];
    EdsPack p;
    EdsList l;
    int i, why;
#define BAD(want, n) do { why = EdsBuild(&p, a, n, 1, 2, "a", "", ""); CHECK(why == want, "refusal %d, got %d", want, why); if (!why) EdsFree(&p); } while (0)
    (void)t;
    a[0] = Ch(PLC_LO, 4, EDS_PLACE, 1, 2), a[1] = a[0];
    BAD(EDS_TWICE, 2);
    a[1] = Ch(PLC_LO + 3, 1, EDS_STAT, 1, 2);
    BAD(EDS_TWICE, 2);  // one byte, the two files
    a[0].len = 0;
    BAD(EDS_BADCHANGE, 1);
    a[0].len = 5;
    BAD(EDS_BADCHANGE, 1);
    a[0] = Ch(PLC_LO, 4, EDS_KINDS, 1, 2);
    BAD(EDS_BADCHANGE, 1);
    a[0] = Ch(PLC_LO - 4, 4, EDS_PLACE, 1, 2);
    BAD(EDS_BADCHANGE, 1);
    a[0] = Ch(PLC_HI - 2, 4, EDS_TURN, 1, 2);
    BAD(EDS_BADCHANGE, 1);
    // texts
    a[0] = Ch(PLC_LO, 4, EDS_PLACE, 1, 2);
    strcpy(a[0].what, "two\nlines");
    CHECK(!EdsBuild(&p, a, 1, 1, 2, "n\nx=1", "au ;th", "say # it\r\n[Pack]"), "texts build");
    CHECK(!strcmp((char *)p.f[2].b, "[Pack]\nname=n x=1\nauthor=au ,th\ndescription=say , it  [Pack]\n"), "pack.ini: %s", p.f[2].b);
    CHECK(!EdsReadList(p.f[3].b, p.f[3].len, 1, 2, NULL, 0, &l), "words with a line feed still read");
    CHECK(EdsReadList(p.f[3].b, p.f[3].len, 1, 3, NULL, 0, &l) == EDS_EXE, "another exe");
    // the strict reader: every cut, every changed byte, more behind the end
    {
        unsigned char m[2048];
        const unsigned n = p.f[3].len;
        int bad = 0;
        for (i = 0; i < (int)n; ++i) bad += !EdsReadList(p.f[3].b, i, 0, 0, NULL, 0, &l);
        CHECK(!bad, "%d cut lists accepted", bad);
        for (bad = 0, i = 0; i < (int)n; ++i) {
            memcpy(m, p.f[3].b, n);
            m[i] ^= 1;
            bad += !EdsReadList(m, n, 1, 2, NULL, 0, &l);
        }
        CHECK(!bad, "%d changed lists accepted", bad);
        memcpy(m, p.f[3].b, n), m[n] = '\n';
        CHECK(EdsReadList(m, n + 1, 0, 0, NULL, 0, &l), "a line behind the end");
    }
    EdsFree(&p);
    {   // a list with a right sum and two changes of one byte, or without records
        static const char *const body[3] = { "change 00655420 4 01000000 02000000 place a\nchange 00655422 1 01 02 turn b\n",
                                             "change 00655420 5 01000000 02000000 place a\n", "change 00655420 4 010000 02000000 place a\n" };
        for (i = 0; i < 4; ++i) {
            EdsText s = { 0 };
            EdsStr(&s, "sh4edit 1\nexe 1 0000000000000002\n");
            if (i < 3) EdsStr(&s, "file places1 1 0000000000000001\nfile packini 1 0000000000000001\n"), EdsStr(&s, body[i]);
            EdsEnd(&s, i == 0 ? 6 : i == 3 ? 2 : 5);
            CHECK(EdsReadList(s.b, s.len, 0, 0, NULL, 0, &l), "bad list %d accepted", i);
            free(s.b);
        }
    }
}

static void TestNames(void)
{
    static const char *const t[][2] = {  // typed, folder ("" = nothing left)
        { "CON", "My CON" }, { "con", "My con" }, { "Con.txt", "My Con.txt" }, { "PRN", "My PRN" }, { "aux ", "My aux" }, { "NUL.a.b", "My NUL.a.b" },
        { "COM1", "My COM1" }, { "lpt9", "My lpt9" }, { "COM\xC2\xB9", "My COM\xC2\xB9" }, { "CONIN$", "My CONIN$" }, { "clock$", "My clock$" },
        { "textures", "My textures" }, { "Widescreen", "My Widescreen" }, { "fonts", "My fonts" }, { "presets", "My presets" },
        { "preview", "My preview" }, { "cheats", "My cheats" }, { "Spots", "My Spots" }, { "Off", "My Off" },
        { "a.", "a" }, { "a . . ", "a" }, { "..", "" }, { ".", "" }, { "   ", "" }, { "", "" }, { "-x", "x" }, { "- -x", "x" }, { "_x", "x" },
        { ".hidden", "hidden" }, { "#x", "x" }, { ";x", "x" }, { "..\\..\\x", "x" }, { "a/b", "a_b" }, { "a\\b", "a_b" }, { "a:b", "a_b" },
        { "a*?\"<>|b", "a______b" }, { "a=b[1]", "a_b_1_" }, { "a\tb\nc", "a b c" }, { "'q'", "q" }, { "a\xFF" "b", "a b" },
        { "\xED\xA0\x80z", "z" }, { "x.cmtmp", "x_cmtmp" }, { "x.CMOLD", "x_CMOLD" }, { "Dogs \xC3\xA9 2", "Dogs \xC3\xA9 2" },
        { "COM10", "COM10" }, { "Console", "Console" } };
    char out[EDS_NAME_BYTES + 1], lng[200];
    int i;
    for (i = 0; i < (int)(sizeof t / sizeof *t); ++i) {
        const int ok = EdsSafeName(t[i][0], out);
        CHECK(ok ? !strcmp(out, t[i][1]) : !t[i][1][0], "name %d \"%s\" -> \"%s\"", i, t[i][0], ok ? out : "");
        CHECK(!ok || (U8NameOk(out) && !U8IsTempName(out) && !EdsReserved(out)), "name %d unsafe: %s", i, out);
    }
    memset(lng, 'a', 150), lng[150] = 0;
    CHECK(EdsSafeName(lng, out) && strlen(out) == 64, "long name %u", (unsigned)strlen(out));
    lng[63] = '.';
    CHECK(EdsSafeName(lng, out) && strlen(out) == 63, "a cut that ends in a dot %u", (unsigned)strlen(out));
    lng[63] = (char)0xC3, lng[64] = (char)0xA9;
    CHECK(EdsSafeName(lng, out) && strlen(out) == 63 && U8NameOk(out), "no half character %u", (unsigned)strlen(out));
}

// ---------------------------------------------------------------- the disk
static char g_root[MAX_PATH], g_custom[MAX_PATH];
static char *g_snap;
static size_t g_snapLen, g_snapCap;
static void Wipe(const char *dir)  // only below the scratch folder; a link is removed, never entered
{
    char p[MAX_PATH];
    WIN32_FIND_DATAA fd;
    HANDLE h;
    if (strncmp(dir, g_root, strlen(g_root))) return;
    snprintf(p, sizeof p, "%s\\*", dir);
    h = FindFirstFileA(p, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, "..")) continue;
        snprintf(p, sizeof p, "%s\\%s", dir, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_READONLY) SetFileAttributesA(p, FILE_ATTRIBUTE_NORMAL);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) Wipe(p);
            RemoveDirectoryA(p);
        } else
            DeleteFileA(p);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
}
static void Add(const void *p, size_t n)
{
    if (g_snapLen + n + 1 > g_snapCap) g_snap = (char *)realloc(g_snap, g_snapCap = (g_snapLen + n + 1) * 2);
    memcpy(g_snap + g_snapLen, p, n), g_snapLen += n, g_snap[g_snapLen] = 0;
}
static void Walk(const char *dir)
{
    char p[MAX_PATH];
    WIN32_FIND_DATAA fd;
    HANDLE h;
    snprintf(p, sizeof p, "%s\\*", dir);
    h = FindFirstFileA(p, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {  // (NTFS: A..Z)
        if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, "..")) continue;
        snprintf(p, sizeof p, "%s\\%s", dir, fd.cFileName);
        Add(p + strlen(g_custom), strlen(p + strlen(g_custom))), Add("\n", 1);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) Walk(p);
        else {
            FILE *f = fopen(p, "rb");
            char b[4096];
            size_t n;
            while (f && (n = fread(b, 1, sizeof b, f)) > 0) Add(b, n);
            if (f) fclose(f);
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
}
static char *Snap(void)
{
    g_snapLen = 0;
    Add("", 0);
    Walk(g_custom);
    return _strdup(g_snap);
}
static void Put(const char *rel, const char *text)
{
    char p[MAX_PATH];
    FILE *f;
    snprintf(p, sizeof p, "%s\\%s", g_custom, rel);
    f = fopen(p, "wb");
    if (f) fputs(text, f), fclose(f);
}
static int Has(const char *rel)
{
    char p[MAX_PATH];
    snprintf(p, sizeof p, "%s\\%s", g_custom, rel);
    return GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES;
}
static void Dir(const char *rel)
{
    char p[MAX_PATH];
    snprintf(p, sizeof p, "%s\\%s", g_custom, rel);
    CreateDirectoryA(p, NULL);
}
static EdsChange g_a[2], g_b[2], g_cc[1];
static int Save(const char *name, int add, const EdsChange *c, int n, EdwResult *r)
{
    return EdwSave(g_custom, name, add, "me", "a line", c, n, 100, 200, 0x5E1A09C3u, r);
}
static void Fresh(void)
{
    g_at = g_full = g_call = g_fired = g_corrupt = g_dead = 0;
    Wipe(g_custom);
    CreateDirectoryA(g_custom, NULL);
}
// every disk call of one save made to fail: the old state stands, no temp is left
static void Faults(const char *what, const EdsChange *before, int nb, const EdsChange *after, int na, int full, DWORD err)
{
    int at, fails = 0, calls = 0;
    for (at = 1; at < 400; ++at) {
        EdwResult r;
        char *old, *now, *want;
        int ok;
        Fresh();
        if (before) {
            CHECK(Save("P", 0, before, nb, &r), "%s: setup %s", what, r.why);
            Put("P\\mine.txt", "the player's own");
        }
        old = Snap();
        g_call = 0, g_at = at, g_full = full, g_fired = 0, g_err = err;
        ok = Save("P", before != NULL, after, na, &r);
        calls = g_call, g_at = 0;
        now = Snap();
        if (!g_fired) {
            CHECK(ok, "%s: without a fault: %s", what, r.why);
            free(old), free(now);
            break;
        }
        if (!ok) {
            ++fails;
            CHECK(!strcmp(old, now), "%s: fault at call %d changed the pack:\n%s", what, at, now);
            CHECK(r.code == EDW_FAILED && r.why[0], "%s: call %d: code %d", what, at, r.code);
            if (err == ERROR_DISK_FULL && full) CHECK(strstr(r.why, "full") || strstr(r.why, "cannot be read"), "%s: call %d says: %s", what, at, r.why);
        } else {  // (only the clearing away afterwards may fail without failing the save)
            want = now;
            CHECK(!strstr(want, ".edtmp") && !strstr(want, "_edtmp_"), "%s: call %d: saved, a temp left", what, at);
        }
        free(old), free(now);
    }
    printf("  %s%s: %d calls, %d faults that stopped the save\n", what, full ? " (disk stays full)" : "", calls, fails);
    CHECK(fails > 5 && at < 400, "%s: only %d faults", what, fails);
}
// v3.111.0: the game or the PC dies at every disk call of one save: opened again, the pack is wholly the old or wholly the new one
static void Crashes(const char *what, const EdsChange *before, int nb, const EdsChange *after, int na)
{
    char *old, *new_, *now;
    int at, olds = 0, news = 0, mended = 0, mixed = 0;
    EdwResult r;
    Fresh(), Save("P", 0, before, nb, &r), Put("P\\mine.txt", "the player's own"), old = Snap();
    CHECK(Save("P", 1, after, na, &r), "%s", r.why);
    new_ = Snap();
    for (at = 1; at < 400; ++at) {
        Fresh(), Save("P", 0, before, nb, &r), Put("P\\mine.txt", "the player's own"), Put("P\\places\\1 places.patch.txt.note.edold", "not ours"), Put("P\\places\\1 places.patch.txt.1_2_3.edold.txt", "nor this");
        g_call = 0, g_at = at, g_dead = 1, g_fired = 0, g_err = ERROR_NOT_READY;
        Save("P", 1, after, na, &r);
        g_at = g_dead = 0;
        CHECK(Has("P\\places\\1 places.patch.txt.note.edold") && Has("P\\places\\1 places.patch.txt.1_2_3.edold.txt"), "a file that is not ours");
        now = Snap(), mixed += strstr(now, "edtmp") || strstr(now, "_1.edold") || !Has("P\\places\\1 places.patch.txt"), free(now);
        mended += EdwMend(g_custom, "P");
        CHECK(Has("P\\places\\1 places.patch.txt.note.edold") && Has("P\\places\\1 places.patch.txt.1_2_3.edold.txt"), "call %d: the mending took a file that is not ours", at);
        { char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\P\\places\\1 places.patch.txt.note.edold", g_custom), DeleteFileA(p); snprintf(p, sizeof p, "%s\\P\\places\\1 places.patch.txt.1_2_3.edold.txt", g_custom), DeleteFileA(p); }
        now = Snap();
        olds += !strcmp(now, old), news += !strcmp(now, new_);
        CHECK(!strcmp(now, old) || !strcmp(now, new_), "%s: dead at call %d: neither the old nor the new pack:\n%s", what, at, now);
        CHECK(!EdwMend(g_custom, "P"), "nothing left to mend");
        free(now);
        if (!g_fired) break;
    }
    printf("  %s, dead at every call: %d calls, %d left a mix, %d files put back; the old pack %d times, the new one %d\n", what, at, mixed, mended, olds, news);
    CHECK(at < 400 && mixed > 5 && mended > 2 && olds > 5 && news >= 1, "%s: the crash trial did not reach the renames", what);
    free(old), free(new_);
}

static void TestDisk(void)
{
    EdwResult r;
    char *s, *s2, p[MAX_PATH * 3];
    static EdsChange back[8];
    static EdsList l;
    int i;
    g_a[0] = Ch(PLC_LO, 4, EDS_PLACE, 1, 2), g_a[1] = Ch(0x5B8D80, 4, EDS_STAT, 3, 4);  // two files
    g_b[0] = Ch(PLC_LO + 8, 4, EDS_TURN, 5, 6), g_b[1] = Ch(0x5B8D90, 4, EDS_STAT, 7, 8);
    g_cc[0] = Ch(PLC_LO, 4, EDS_PLACE, 9, 2);                                           // one file
    Fresh();
    Wipe(g_custom), RemoveDirectoryA(g_custom);  // (custom\ itself is made)
    CHECK(Save("My Pack", 0, g_a, 2, &r) && !strcmp(r.name, "My Pack") && !strcmp(EdwPackName(), "My Pack"), "new: %s", r.why);
    CHECK(Has("My Pack\\pack.ini") && Has("My Pack\\places\\1 places.patch.txt") && Has("My Pack\\places\\2 more.patch.txt") &&
              Has("My Pack\\editor\\changes.txt"), "the four files");
    CHECK(!EdwLoad(g_custom, "My Pack", 100, 200, back, 8, &l) && l.n == 2 && back[1].va == 0x5B8D80, "loaded again");
    s = Snap();
    CHECK(!strstr(s, "tmp") && !strstr(s, "edold"), "temps left: %s", s);
    CHECK(!Save("My Pack", 0, g_b, 2, &r) && r.code == EDW_OURS && r.why[0], "ours, not asked to add: %d", r.code);
    CHECK(!Save("my pack", 0, g_b, 2, &r) && r.code == EDW_OURS, "case: %d", r.code);
    s2 = Snap();
    CHECK(!strcmp(s, s2), "a refused save changed something");
    free(s), free(s2);
    g_flushes = 0;
    CHECK(Save("My Pack", 1, g_cc, 1, &r), "again: %s", r.why);
    CHECK(g_flushes == 3, "every file written is flushed (%d of 3)", g_flushes);
    s = Snap();
    CHECK(!strstr(s, "tmp") && !strstr(s, "edold"), "old files left after writing again: %s", s);
    free(s);
    CHECK(!Has("My Pack\\places\\2 more.patch.txt"), "the second file goes when nothing is in it");
    CHECK(Save("My Pack", 1, g_a, 2, &r) && Has("My Pack\\places\\2 more.patch.txt"), "and comes again: %s", r.why);
    // names on the disk
    Fresh();
    CHECK(Save("", 0, g_cc, 1, &r) && !strcmp(r.name, "My Edit 1"), "no name: %s", r.name);
    CHECK(Save("..", 1, g_cc, 1, &r) && !strcmp(r.name, "My Edit 2"), "no name again, never added to: %s", r.name);
    for (i = 3; i <= 99; ++i) snprintf(p, sizeof p, "My Edit %d%s", i, i % 2 ? ".zip" : ""), i % 2 ? Put(p, "z") : Dir(p);
    CHECK(!Save("", 0, g_cc, 1, &r) && r.code == EDW_FAILED, "99 taken: %d %s", r.code, r.name);
    Dir("Other"), Put("Other\\x.txt", "x"), Put("Arc.zip", "z"), Put("Seven.7z", "z"), Put("Ra.rar", "z"), Put("Plain", "a file");
    Dir("Fake"), Dir("Fake\\editor"), Put("Fake\\editor\\changes.txt", "sh4edit 2\nmine\n");
    Dir("Empty");
    s = Snap();
    {
        static const char *const taken[7] = { "Other", "Arc", "Seven", "Ra", "Plain", "Fake", "Empty" };
        for (i = 0; i < 7; ++i) CHECK(!Save(taken[i], 1, g_cc, 1, &r) && r.code == EDW_TAKEN, "%s is taken: %d", taken[i], r.code);
    }
    s2 = Snap();
    CHECK(!strcmp(s, s2), "a taken name changed something");
    free(s), free(s2);
    // by hand
    Fresh();
    Save("P", 0, g_a, 2, &r);
    Put("P\\pack.ini", "[Pack]\nname=P\nurl=http://x\n");
    CHECK(Save("P", 1, g_b, 2, &r), "pack.ini edited: %s", r.why);
    s = Snap();
    CHECK(strstr(s, "url=http://x"), "the edited pack.ini stays");
    free(s);
    Put("P\\places\\1 places.patch.txt", "my own list\n");
    s = Snap();
    CHECK(!Save("P", 1, g_a, 2, &r) && strstr(r.why, "hand"), "edited list: %s", r.why);
    s2 = Snap();
    CHECK(!strcmp(s, s2), "edited list: nothing changed");
    free(s), free(s2);
    Fresh();
    Save("P", 0, g_cc, 1, &r);
    Put("P\\places\\2 more.patch.txt", "not the editor's\n");
    s = Snap();
    CHECK(!Save("P", 1, g_cc, 1, &r), "a second file the editor did not write (none wanted)");
    CHECK(!Save("P", 1, g_a, 2, &r), "a second file the editor did not write (one wanted)");
    s2 = Snap();
    CHECK(!strcmp(s, s2), "it stays");
    free(s), free(s2);
    Fresh();
    Save("P", 0, g_a, 2, &r);
    Put("P\\editor\\changes.txt", "sh4edit 1\nbroken\n");
    s = Snap();
    CHECK(!Save("P", 1, g_b, 2, &r) && strstr(r.why, "damaged"), "damaged list: %s", r.why);
    s2 = Snap();
    CHECK(!strcmp(s, s2), "damaged: nothing changed");
    free(s), free(s2);
    // read-only
    for (i = 0; i < 4; ++i) {
        Fresh();
        Save("P", 0, g_a, 2, &r);
        snprintf(p, sizeof p, "%s\\P\\%s", g_custom, kEdwFile[i]);
        SetFileAttributesA(p, FILE_ATTRIBUTE_READONLY);
        s = Snap();
        CHECK(!Save("P", 1, g_b, 2, &r) && strstr(r.why, "read-only"), "read-only %s: %s", kEdwFile[i], r.why);
        s2 = Snap();
        CHECK(!strcmp(s, s2), "read-only %s: nothing changed", kEdwFile[i]);
        free(s), free(s2);
    }
    {   // never over a file that is there; a folder where a file belongs; places\ made for a save that fails goes again
        EdsText t = { 0 };
        Fresh();
        Put("there", "mine");
        EdsStr(&t, "new");
        snprintf(p, sizeof p, "%s\\there", g_custom);
        s = Snap();
        CHECK(!EdwWriteNew(p, &t), "written over a file");
        s2 = Snap();
        CHECK(!strcmp(s, s2), "the file changed");
        free(s), free(s2), free(t.b);
        Save("P", 0, g_cc, 1, &r);
        Dir("P\\places\\2 more.patch.txt");
        s = Snap();
        CHECK(!Save("P", 1, g_a, 2, &r) && strstr(r.why, "folder"), "a folder in a file's place: %s", r.why);
        s2 = Snap();
        CHECK(!strcmp(s, s2), "the folder stays");
        free(s), free(s2);
        Fresh();
        Save("P", 0, g_cc, 1, &r);
        snprintf(p, sizeof p, "%s\\P\\places\\1 places.patch.txt", g_custom), DeleteFileA(p);
        snprintf(p, sizeof p, "%s\\P\\places", g_custom), RemoveDirectoryA(p);
        s = Snap();
        g_corrupt = 6;  // (the list four times, pack.ini's record, then the new file read back)
        CHECK(!Save("P", 1, g_a, 2, &r) && strstr(r.why, "read back"), "read back wrong: %s", r.why);
        s2 = Snap();
        CHECK(!strcmp(s, s2), "places\\ made and left:\n%s", s2);
        free(s), free(s2);
    }
    // what is read back is not what was written
    for (i = 1; i <= 4; ++i) {
        Fresh();
        g_corrupt = i;
        CHECK(!Save("P", 0, g_a, 2, &r) && strstr(r.why, "read back"), "file %d read back wrong: %s", i, r.why);
        s = Snap();
        CHECK(!s[0], "something left: %s", s);
        free(s);
    }
    // links (junctions): the pack folder, places\, editor\ 
    for (i = 0; i < 3; ++i) {
        static const char *const sub[3] = { "", "\\places", "\\editor" };
        char out[MAX_PATH];
        Fresh();
        snprintf(out, sizeof out, "%s\\outside", g_root);
        Wipe(out), RemoveDirectoryA(out);
        Save("P", 0, g_a, 2, &r);
        snprintf(p, sizeof p, "cmd /c \"move \"%s\\P%s\" \"%s\" >nul && mklink /J \"%s\\P%s\" \"%s\" >nul\"", g_custom, sub[i], out, g_custom,
                 sub[i], out);
        CHECK(!system(p), "junction %d made", i);
        s = Snap();
        CHECK(!Save("P", 1, g_b, 2, &r), "link%s: written through it", sub[i]);
        s2 = Snap();
        CHECK(!strcmp(s, s2), "link%s: the target changed", sub[i]);
        free(s), free(s2);
        snprintf(p, sizeof p, "%s\\P%s", g_custom, sub[i]);
        RemoveDirectoryA(p);
        Wipe(out), RemoveDirectoryA(out);
    }
    // a path too long
    {
        char lng[MAX_PATH];
        Fresh();
        snprintf(lng, sizeof lng, "%s\\", g_custom);
        while (strlen(lng) < 205) strcat(lng, "d");
        CreateDirectoryA(lng, NULL);
        CHECK(!EdwSave(lng, "A name of forty characters, about so.....x", 0, "", "", g_cc, 1, 100, 200, 1, &r) && strstr(r.why, "too long"), "long path: %s", r.why);
    }
    // every call fails once
    Faults("new pack", NULL, 0, g_a, 2, 0, ERROR_DISK_FULL);
    Faults("new pack", NULL, 0, g_a, 2, 1, ERROR_DISK_FULL);
    Faults("new pack, denied", NULL, 0, g_a, 2, 0, ERROR_ACCESS_DENIED);
    Faults("written again, two files", g_a, 2, g_b, 2, 0, ERROR_DISK_FULL);
    Faults("written again, two files", g_a, 2, g_b, 2, 1, ERROR_DISK_FULL);
    Faults("second file goes", g_a, 2, g_cc, 1, 0, ERROR_ACCESS_DENIED);
    Faults("second file comes", g_cc, 1, g_a, 2, 0, ERROR_SHARING_VIOLATION);
    Crashes("written again", g_a, 2, g_b, 2);
    Crashes("the second file goes", g_a, 2, g_cc, 1);
    Crashes("the second file comes", g_cc, 1, g_a, 2);
    Fresh();
    g_at = 1, g_err = ERROR_ACCESS_DENIED;
    CHECK(!Save("P", 0, g_a, 2, &r) && strstr(r.why, "does not allow"), "denied says: %s", r.why);
    g_at = 0;
}

// ---------------------------------------------------------------- v3.113.0: new enemies and pickups
static void TestGolden(void)
{
    // made with v3.112.0's src\edsave_sim.h: places1, places2, pack.ini, changes.txt
    static const PlcU64 want[4] = { 0x8D56BE8745521AB5ull, 0x7AB0D45E8196B780ull, 0x5740E142AB137D25ull, 0xD9E409CF1C8828D1ull };
    PlcU64 sum[4];
    int built, f;
    GoldSums(sum, &built);
    CHECK(built == 500, "golden lists built %d", built);
    for (f = 0; f < 4; ++f) CHECK(sum[f] == want[f], "golden file %d: %016llX", f, sum[f]);
}
// the words of one new thing
static int NewWords(EdsChange *c, int sort, int world, int room, int slot, int what, int visit, int x, int y, int z, int turn)
{
    const int v[EDN_NUMS] = { what, visit, x, y, z, turn };
    int k, n = 0;
    for (k = 0; k < EDN_NUMS; ++k)
        if (v[k]) c[n++] = Ch(EdnVa(sort, world, room, slot, k), 4, EDS_NEW, (unsigned)v[k], 0);
    return n;
}
static int Alike(const EdsText *a, const EdsText *b) { return a->len == b->len && (!a->len || !memcmp(a->b, b->b, a->len)); }
static void Unusable(const EdsChange *c, int n, const char *what)
{
    EdsPack p;
    const int why = EdsBuildNew(&p, c, n, g_exeSize, g_exeMark, "a", "", "", 7);
    CHECK(why == EDS_BADCHANGE || why == EDS_BADNEW || why == EDS_TWICE, "%s: %d", what, why);
    CHECK(!p.f[0].len && !p.f[EDS_F_THINGS].len && !p.f[EDS_F_LIST].len, "%s: something was kept", what);
    if (!why) EdsFree(&p);
}
static void TestThings(void)
{
    static EdsChange c[2000], only[2000], back[EDS_CHANGES_MAX];
    static NthList l;
    EdsPack p, q, o;
    EdsList list;
    NthResult r;
    int it, n, m, i, stock, closedW = 0, closedR = 0, why;
    for (i = 0; i < EDS_KINDS; ++i) CHECK(kEdsKind[i] && kEdsWords[i], "kind %d has words", i);
    for (i = 1; i < EDS_N; ++i) CHECK(kEdsWhy[i] && strlen(kEdsWhy[i]) > 10, "reason %d", i);
    CHECK(!strcmp(kEdsKind[EDS_NEW], "new"), "the kind word");
    // old and new together: the old files are what they are without the new
    for (it = 0; it < 300; ++it) {
        stock = it % 3 == 0 ? 0 : 1 + (int)Rnd(30);
        for (i = 0, n = 0; i < stock; ++i) {
            EdsChange e = i % 2 ? Real(g_words[i * 37 + (int)Rnd(20)]) : Ch(0x5B8D80u + 4u * (unsigned)i, 4, EDS_STAT, Rnd(100000), 1);
            if (it % 5 == 1) { if (!(i % 2)) continue; }  // (places only: no second file)
            c[n++] = e;
        }
        m = n;
        for (i = 0; i < 1 + (int)Rnd(5); ++i) {
            n += NewWords(c + n, NTH_ENEMY, 2, 6, i + 1, EDN_WHAT_OF(10, 0), (int)Rnd(3), (int)Rnd(9000) - 4000, -1250, 0, (int)Rnd(360));
            if (Rnd(2)) n += NewWords(c + n, NTH_ITEM, 7, 1, i + 1, 9, 0, 0, 0, (int)Rnd(100), 0);
        }
        why = EdsBuildNew(&p, c, n, g_exeSize, g_exeMark, "Test", "me", "a line", 0x5E1A09C3u);
        CHECK(!why, "it %d: build %d", it, why);
        if (why) continue;
        CHECK(!EdsBuild(&q, c, m, g_exeSize, g_exeMark, "Test", "me", "a line"), "it %d: the old ones build", it);
        CHECK(Alike(&p.f[0], &q.f[0]) && Alike(&p.f[1], &q.f[1]) && Alike(&p.f[2], &q.f[2]), "it %d: files 1, 2 or pack.ini differ (%u %u)", it, p.f[1].len, q.f[1].len);
        CHECK(p.n1 == q.n1 && p.n2 == q.n2 && p.nNew == n - m && !q.nNew && !q.f[EDS_F_THINGS].len, "it %d: counts %d %d %d", it, p.n1, p.n2, p.nNew);
        CHECK(NthRead(p.f[EDS_F_THINGS].b, p.f[EDS_F_THINGS].len, &l, &r) && l.id == 0x5E1A09C3u, "it %d: the things file: %s", it, kNthWhy[r.why]);
        for (i = 0; i < l.n; ++i) {
            int k, num;
            for (num = 0; num < EDN_NUMS; ++num) {
                const unsigned va = EdnVa(l.t[i].sort, l.t[i].world, l.t[i].room, l.t[i].slot, num), v = EdnValue(&l.t[i], num);
                for (k = m; k < n && c[k].va != va; ++k) {}
                CHECK(v ? k < n && !memcmp(c[k].now, &v, 4) : k == n, "it %d: thing %d number %d", it, i, num);
            }
        }
        why = EdsReadList(p.f[EDS_F_LIST].b, p.f[EDS_F_LIST].len, g_exeSize, g_exeMark, back, EDS_CHANGES_MAX, &list);
        CHECK(!why && list.n == n, "it %d: list %d n %d/%d", it, why, list.n, n);
        for (i = 0; i < n && !why; ++i)
            CHECK(back[i].va == c[i].va && back[i].kind == c[i].kind && back[i].len == c[i].len && !memcmp(back[i].now, c[i].now, 4) && !memcmp(back[i].old, c[i].old, 4), "it %d: change %d", it, i);
        CHECK(list.rec[EDS_R_THINGS].has && list.rec[EDS_R_THINGS].size == p.f[EDS_F_THINGS].len &&
              list.rec[EDS_R_THINGS].sum == PlcFnv(PLC_FNV0, p.f[EDS_F_THINGS].b, p.f[EDS_F_THINGS].len), "it %d: the record", it);
        CHECK(!EdsBuildNew(&o, back, list.n, g_exeSize, g_exeMark, "Test", "me", "a line", l.id), "it %d: again", it);
        for (i = 0; i < EDS_ALL; ++i) CHECK(Alike(&p.f[i], &o.f[i]), "it %d: written again file %d differs", it, i);
        EdsFree(&p), EdsFree(&q), EdsFree(&o);
    }
    // no new things: no record of a third file
    n = 0, c[n++] = Ch(0x5B8D80u, 4, EDS_STAT, 5, 1);
    CHECK(!EdsBuildNew(&p, c, n, g_exeSize, g_exeMark, "a", "", "", 9) && !p.f[EDS_F_THINGS].len && !strstr((char *)p.f[EDS_F_LIST].b, "things"), "no things");
    CHECK(!EdsReadList(p.f[EDS_F_LIST].b, p.f[EDS_F_LIST].len, 0, 0, NULL, 0, &list) && !list.rec[EDS_R_THINGS].has, "no record");
    EdsFree(&p);
    CHECK(EdsRecOf(EDS_F_THINGS) == EDS_R_THINGS && EdsRecOf(EDS_F_PACKINI) == 2 && !strcmp(kEdsRec[EDS_R_THINGS], "things"), "records");
    // only new things: the first file is as for nothing, no second
    n = NewWords(only, NTH_ITEM, 2, 6, 1, 9, 0, 1, 2, 3, 4);
    CHECK(!EdsBuildNew(&p, only, n, g_exeSize, g_exeMark, "a", "", "", 9) && !EdsBuild(&q, only, 0, g_exeSize, g_exeMark, "a", "", ""), "only new");
    CHECK(Alike(&p.f[0], &q.f[0]) && !p.f[1].len && p.f[EDS_F_THINGS].len && strstr((char *)p.f[EDS_F_LIST].b, " new "), "only new: files");
    CHECK(!strstr((char *)p.f[EDS_F_LIST].b, "file places2"), "no second file named");
    EdsFree(&p), EdsFree(&q);
    CHECK(EdsBuild(&p, only, n, g_exeSize, g_exeMark, "a", "", "") == EDS_BADNEW && !p.f[0].len, "without an id");
    CHECK(EdsBuildNew(&p, only, n, g_exeSize, g_exeMark, "a", "", "", 0) == EDS_BADNEW, "id 0");
    // what cannot be saved
    memcpy(c, only, n * sizeof *c), c[0].va = 0x5B8D80u;
    Unusable(c, n, "a new word at a game address");
    memcpy(c, only, n * sizeof *c), c[0].kind = EDS_STAT;
    Unusable(c, n, "another kind at an invented address");
    memcpy(c, only, n * sizeof *c), c[0].len = 2;
    Unusable(c, n, "two bytes");
    memcpy(c, only, n * sizeof *c), c[n] = c[n - 1], c[n].va += 1u << 18;
    Unusable(c, n + 1, "a bit between the fields");
    memcpy(c, only, n * sizeof *c), c[n] = c[n - 1], c[n].va = EdnVa(NTH_ITEM, 2, 6, 1, 6);
    Unusable(c, n + 1, "number 6");
    memcpy(c, only, n * sizeof *c), c[0].va = EdnVa(NTH_ITEM, 2, 6, 9, 0);
    Unusable(c, n, "slot 9");
    memcpy(c, only, n * sizeof *c);
    Unusable(c + 1, n - 1, "no 'what'");
    c[n] = c[0];
    Unusable(c, n + 1, "one word twice");
    n = NewWords(c, NTH_ITEM, 2, 6, 1, 6, 0, 1, 2, 3, 4);
    Unusable(c, n, "item 6");
    n = NewWords(c, NTH_ITEM, 2, 6, 1, 0x109, 0, 1, 2, 3, 4);
    Unusable(c, n, "item too big for its field");
    n = NewWords(c, NTH_ENEMY, 2, 6, 1, 0x10A00, 0, 1, 2, 3, 4);
    Unusable(c, n, "kind too big");
    n = NewWords(c, NTH_ENEMY, 2, 6, 1, EDN_DEF_ENEMY, 0x100, 1, 2, 3, 4);
    Unusable(c, n, "visit too big");
    n = NewWords(c, NTH_ENEMY, 2, 6, 1, EDN_DEF_ENEMY, 0, 1, 2, 3, 360);
    Unusable(c, n, "turn 360");
    n = NewWords(c, NTH_ENEMY, 2, 6, 1, EDN_DEF_ENEMY, 0, 100001, 2, 3, 4);
    Unusable(c, n, "outside");
    for (i = 1; i < NTH_ROOMS && !closedR; ++i)
        for (it = 2; it <= 8 && !closedR; ++it)
            if (NthRoomOk(it, i, 0) && !NthEnemyRoomOk(it, i, 0)) closedW = it, closedR = i;
    n = NewWords(c, NTH_ENEMY, closedW, closedR, 1, EDN_DEF_ENEMY, 0, 1, 2, 3, 4);
    Unusable(c, n, "a closed room");
    // the list's reader: every byte of a list with new things counts
    n = NewWords(c, NTH_ENEMY, 2, 6, 1, EDN_DEF_ENEMY, 1, -5, 2, 3, 4);
    CHECK(!EdsBuildNew(&p, c, n, 1, 2, "a", "", "", 0xABCDu), "build");
    for (i = 10; i < (int)p.f[EDS_F_LIST].len; ++i) {
        const unsigned char was = p.f[EDS_F_LIST].b[i];
        p.f[EDS_F_LIST].b[i] ^= 1;
        CHECK(EdsReadList(p.f[EDS_F_LIST].b, p.f[EDS_F_LIST].len, 1, 2, NULL, 0, &list), "byte %d turned still reads", i);
        p.f[EDS_F_LIST].b[i] = was;
    }
    CHECK(EdnIdOfFile(p.f[EDS_F_THINGS].b, p.f[EDS_F_THINGS].len) == 0xABCDu && !EdnIdOfFile(p.f[EDS_F_THINGS].b, p.f[EDS_F_THINGS].len - 1), "the id of the file");
    EdsFree(&p);
}

// v3.113.0: the third file on the disk: it comes, goes, changes, and the game dies at every call of that
static void TestThingsDisk(void)
{
    static EdsChange x[40], y[40], z[40];
    static NthList l;
    EdwResult r;
    char *s, *s2, p[MAX_PATH];
    int nx = 0, ny = 0, nz = 0;
    g_a[0] = Ch(PLC_LO, 4, EDS_PLACE, 1, 2), g_a[1] = Ch(0x5B8D80, 4, EDS_STAT, 3, 4), g_cc[0] = Ch(PLC_LO, 4, EDS_PLACE, 9, 2);
    x[nx++] = g_a[0], x[nx++] = g_a[1], nx += NewWords(x + nx, NTH_ENEMY, 2, 4, 1, EDN_DEF_ENEMY, 0, 5, 6, 7, 8), nx += NewWords(x + nx, NTH_ITEM, 2, 4, 1, 9, 1, 5, 6, 7, 8);
    y[ny++] = g_cc[0], ny += NewWords(y + ny, NTH_ENEMY, 2, 4, 1, EDN_DEF_ENEMY, 0, 5, 6, 70, 8);
    nz = NewWords(z, NTH_ITEM, 7, 1, 2, 10, 0, 1, 2, 3, 4);
    Fresh();
    CHECK(Save("P", 0, x, nx, &r) && Has("P\\places\\new.things.txt") && Has("P\\places\\2 more.patch.txt"), "new, with things: %s", r.why);
    CHECK(EdwThings(g_custom, "P", &l) && l.n == 2 && l.id == 0x5E1A09C3u && l.t[0].z == 7 && l.t[1].item == 9 && l.t[1].visit == 1, "read again: %d", l.n);
    CHECK(Save("P", 1, y, ny, &r) && EdwThings(g_custom, "P", &l) && l.n == 1 && l.t[0].z == 70, "changed: %s", r.why);
    CHECK(Save("P", 1, g_cc, 1, &r) && !Has("P\\places\\new.things.txt"), "it goes with the last thing: %s", r.why);
    CHECK(EdwThings(g_custom, "P", &l) && !l.n, "none is no fault");
    s = Snap();
    CHECK(!strstr(s, "edold") && !strstr(s, "edtmp") && !strstr(s, "file things"), "something of it is left: %s", s);
    free(s);
    CHECK(Save("P", 1, z, nz, &r) && EdwThings(g_custom, "P", &l) && l.n == 1 && l.t[0].world == 7, "only things: %s", r.why);
    // by hand: nothing is written
    Put("P\\places\\new.things.txt", "sh4things 1\nid 00000001\nmine\n");
    CHECK(!EdwThings(g_custom, "P", &l) && !l.n, "a damaged one is no list");
    s = Snap();
    CHECK(!Save("P", 1, x, nx, &r) && r.code == EDW_HAND, "edited, things wanted: %d %s", r.code, r.why);
    CHECK(!Save("P", 1, g_cc, 1, &r) && r.code == EDW_HAND, "edited, none wanted: %d %s", r.code, r.why);
    s2 = Snap();
    CHECK(!strcmp(s, s2), "an edited things file: nothing changed");
    free(s), free(s2);
    Fresh();
    Save("P", 0, g_a, 2, &r), Put("P\\places\\new.things.txt", "somebody's\n");
    s = Snap();
    CHECK(!Save("P", 1, g_a, 2, &r) && r.code == EDW_HAND && !Save("P", 1, x, nx, &r) && r.code == EDW_HAND, "a things file the editor did not write: %s", r.why);
    s2 = Snap();
    CHECK(!strcmp(s, s2), "it stays");
    free(s), free(s2);
    Fresh();
    Save("P", 0, x, nx, &r), snprintf(p, sizeof p, "%s\\P\\places\\new.things.txt", g_custom), SetFileAttributesA(p, FILE_ATTRIBUTE_READONLY);
    s = Snap();
    CHECK(!Save("P", 1, y, ny, &r) && strstr(r.why, "read-only"), "read-only: %s", r.why);
    s2 = Snap();
    CHECK(!strcmp(s, s2), "read-only: nothing changed");
    free(s), free(s2);
    Fresh();
    CHECK(!EdwSave(g_custom, "P", 0, "", "", x, nx, 100, 200, 0, &r) && !Has("P"), "without a number for the pack");
    Faults("new pack with things", NULL, 0, x, nx, 0, ERROR_DISK_FULL);
    Faults("things come", g_cc, 1, x, nx, 0, ERROR_ACCESS_DENIED);
    Faults("things go", x, nx, g_cc, 1, 0, ERROR_ACCESS_DENIED);
    Faults("things change", x, nx, y, ny, 1, ERROR_DISK_FULL);
    Crashes("things come", g_cc, 1, x, nx);
    Crashes("things go", x, nx, g_cc, 1);
    Crashes("things change", x, nx, y, ny);
    Fresh();
}

// ================================================================ v3.117.0 PACKS: pack.ini says by what, when, and from which SH4 Refined on
static const char *IniOf(const char *name)
{
    static char t[4096];
    char p[MAX_PATH];
    unsigned len = 0;
    unsigned char *b;
    snprintf(p, sizeof p, "%s\\%s\\pack.ini", g_custom, name);
    b = EdwRead(p, sizeof t - 1, &len), t[0] = 0;
    if (b) memcpy(t, b, len), t[len] = 0;
    free(b);
    return t;
}
static int RecFits(const char *name)  // the list's record of pack.ini is the file that stands there
{
    static EdsChange back[64];
    EdsList l;
    const char *const t = IniOf(name);
    return !EdwLoad(g_custom, name, 100, 200, back, 64, &l) && l.rec[2].has && l.rec[2].size == strlen(t) && l.rec[2].sum == PlcFnv(PLC_FNV0, (const unsigned char *)t, l.rec[2].size);
}
static void TestPackIni(void)
{
    static EdsChange c[64];
    static const struct { int sort, what; const char *v; } kNew[] = {
        { NTH_ITEM, 9, "3.113.0" }, { NTH_ENEMY, EDN_WHAT_OF(10, 0), "3.113.0" }, { NTH_ENEMY, EDN_WHAT_OF(7, 0), "3.113.0" }, { NTH_ENEMY, EDN_WHAT_OF(8, 1), "3.113.0" },
        { NTH_ENEMY, EDN_WHAT_OF(5, 0), "3.115.0" }, { NTH_ENEMY, EDN_WHAT_OF(6, 0), "3.115.0" }, { NTH_ENEMY, EDN_WHAT_OF(7, 1), "3.115.0" }, { NTH_ENEMY, EDN_WHAT_OF(9, 0), "3.115.0" },
        { NTH_ENEMY, EDN_WHAT_OF(11, 0), "3.120.0" }, { NTH_ENEMY, EDN_WHAT_OF(12, 1), "3.120.0" }, { NTH_ENEMY, EDN_WHAT_OF(13, 1), "3.120.0" },  // GHOST
        { NTH_ENEMY, EDN_WHAT_OF(12, 0), "3.121.0" }, { NTH_ENEMY, EDN_WHAT_OF(13, 0), "3.121.0" }, { NTH_ENEMY, EDN_WHAT_OF(15, 0), "3.121.0" },  // NAMED
        { NTH_ENEMY, EDN_WHAT_OF(14, 0), "3.122.0" } };  // ANYGHOST
    static const unsigned char kOther[4] = { EDS_GONE, EDS_ITEM, EDS_STAT, EDS_LOCK };
    EdwResult r;
    CuPackInfo info;
    CuPackExtra x;
    int i, n, k;
    char want[400];
    // the version: places and turns; any other change; new things; one of the four kinds of v3.115.0, wherever it stands in the list
    c[0] = Ch(PLC_LO, 4, EDS_PLACE, 1, 2), c[1] = Ch(PLC_LO + 8, 4, EDS_TURN, 5, 6);
    CHECK(!strcmp(EdsRequires(c, 0), "3.105.0") && !strcmp(EdsRequires(c, 1), "3.105.0") && !strcmp(EdsRequires(c + 1, 1), "3.105.0") && !strcmp(EdsRequires(c, 2), "3.105.0"), "places and turns: %s", EdsRequires(c, 2));
    for (i = 0; i < 4; ++i) {
        c[2] = Ch(PLC_LO + 16, 4, kOther[i], 1, 2);
        CHECK(!strcmp(EdsRequires(c, 3), "3.110.0") && !strcmp(EdsRequires(c + 2, 1), "3.110.0"), "kind %d: %s", kOther[i], EdsRequires(c, 3));
    }
    for (i = 0; i < 15; ++i) {
        n = 2 + NewWords(c + 2, kNew[i].sort, 2, 6, 1, kNew[i].what, 0, 0x0905, 0x0600, 0x0701, 5);  // (places whose bytes look like a kind)
        CHECK(!strcmp(EdsRequires(c, n), kNew[i].v), "new %d/%X: %s", kNew[i].sort, kNew[i].what, EdsRequires(c, n));
        c[n++] = Ch(0x5B8D80, 4, EDS_STAT, 3, 4);
        CHECK(!strcmp(EdsRequires(c, n), kNew[i].v), "and another change behind it");
    }
    for (i = k = 0; i < NTH_KINDS; ++i) n = NewWords(c, NTH_ENEMY, 2, 6, 1, EDN_WHAT_OF(kNthKinds[i].type, kNthKinds[i].look), 0, 0, 0, 0, 0), k += !strcmp(EdsRequires(c, n), "3.115.0") ? 1 : !strcmp(EdsRequires(c, n), "3.120.0") ? 100 : !strcmp(EdsRequires(c, n), "3.121.0") ? 10000 : !strcmp(EdsRequires(c, n), "3.122.0") ? 1000000 : 0;
    CHECK(k == 1030604 && NTH_KINDS == 21, "a kind was added (%d, %d of v3.115.0, v3.120.0, v3.121.0 and v3.122.0): EdsRequires must know its version", NTH_KINDS, k);
    // written, and read by our own reader
    Fresh(), g_day = 5;
    c[0] = Ch(PLC_LO, 4, EDS_PLACE, 1, 2), c[1] = Ch(0x5B8D80, 4, EDS_STAT, 3, 4);
    CHECK(Save("P", 0, c, 1, &r), "saved: %s", r.why);
    CHECK(strstr(IniOf("P"), "\ngenerator=SH4 Refined 3.117.0\nmade=2026-02-05\nrequires=3.105.0\n") && !strncmp(IniOf("P"), "[Pack]\nname=P\n", 14) && RecFits("P"), "the three lines: %s", IniOf("P"));
    CHECK(CuPackIniParse(IniOf("P"), &info, &x) && !strcmp(info.name, "P") && !strcmp(x.requires, "3.105.0") && !x.code && !x.id[0] && !info.version[0] && !info.url[0], "our reader: %s / %s", info.name, x.requires);
    // saved again: anew
    g_day = 17;
    CHECK(Save("P", 1, c, 2, &r) && strstr(IniOf("P"), "\nmade=2026-02-17\nrequires=3.110.0\n") && !strstr(IniOf("P"), "2026-02-05") && RecFits("P"), "again: %s", IniOf("P"));
    // by hand: it stays to the byte, also at the save after the next
    snprintf(want, sizeof want, "%surl=http://x\n", IniOf("P")), Put("P\\pack.ini", want), g_day = 18;
    for (i = 0; i < 2; ++i) CHECK(Save("P", 1, c, 1 + i, &r) && !strcmp(IniOf("P"), want) && !RecFits("P"), "changed by hand, save %d: %s", i, IniOf("P"));
    CHECK(EdwNameState(g_custom, "P") == EDW_NAME_OURS, "and the pack is still the editor's");
    // one of an older SH4 Refined (without the three lines), not touched since: it gets them
    {
        EdsPack p;
        char q[MAX_PATH];
        static char list[1 << 16];
        Fresh();
        CHECK(!EdsBuildNew(&p, c, 1, 100, 200, "Old", "", "", 0) && !strstr((char *)p.f[EDS_F_PACKINI].b, "generator") && !strstr((char *)p.f[EDS_F_PACKINI].b, "requires"), "without a version: as before");
        Dir("Old"), Dir("Old\\places"), Dir("Old\\editor");
        for (i = 0; i < EDS_FILES; ++i) if (p.f[i].len) snprintf(q, sizeof q, "Old\\%s", kEdwFile[i]), memcpy(list, p.f[i].b, p.f[i].len), list[p.f[i].len] = 0, Put(q, list);
        EdsFree(&p);
        CHECK(RecFits("Old") && Save("Old", 1, c, 2, &r) && strstr(IniOf("Old"), "\nrequires=3.110.0\n") && RecFits("Old"), "an older pack: %s", IniOf("Old"));
    }
    // EdwAsWritten: what the editor counts on when the game has fewer numbers than the pack
    {
        static EdsChange back[64];
        EdsList l;
        CHECK(!EdwLoad(g_custom, "Old", 100, 200, back, 64, &l) && EdwAsWritten(g_custom, "Old", &l), "as written");
        Put("Old\\places\\2 more.patch.txt", "x\n");
        CHECK(!EdwAsWritten(g_custom, "Old", &l), "a list changed by hand");
        CHECK(Save("One", 0, c, 1, &r) && !EdwLoad(g_custom, "One", 100, 200, back, 64, &l) && EdwAsWritten(g_custom, "One", &l), "one file");
        Put("One\\places\\2 more.patch.txt", "x\n");
        CHECK(!EdwAsWritten(g_custom, "One", &l), "a list that is not the editor's");
    }
    Fresh();
}

int main(int argc, char **argv)
{
    if (!LoadExe(argc > 1 ? argv[1] : "sh4.exe")) {
        printf("no stock exe\n");
        return 1;
    }
    GetFullPathNameA("out\\edsave_scratch", sizeof g_root, g_root, NULL);
    CreateDirectoryA(g_root, NULL);
    snprintf(g_custom, sizeof g_custom, "%s\\custom", g_root);
#ifndef THINGS_DISK_ONLY  // (scratch\\n3b\\mutate.py)
    TestLists();
    TestLimits();
    TestRefused();
    TestNames();
    TestDisk();
    TestGolden();
    TestThings();
#endif
    TestThingsDisk();
    TestPackIni();
    Wipe(g_root);
    RemoveDirectoryA(g_root);
    printf("edsave_test: %d checks, %d failed\n", g_checks, g_bad);
    return g_bad != 0;
}
