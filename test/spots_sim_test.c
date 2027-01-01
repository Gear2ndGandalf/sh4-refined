// spots_sim_test.c - v4.1.0 SPOTS: the rules of src\spots_sim.h over the Studio's real spot files and the game's own rooms (read only), and over broken ones.
// Every file, room and result lies against a page that may not be touched: a read or a write past an end is a fault here.
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <float.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/spots_sim.h"
#include "../src/dark_mesh_sim.h"
#define DATA "data"
#define SPOTS "spots_test_files"

static int g_n, g_bad;
static void Chk(int ok, int line, const char *what, const char *f, ...)
{
    va_list a;
    ++g_n;
    if (ok || ++g_bad >= 40) return;
    printf("FAIL line %d: %s: ", line, what);
    va_start(a, f), vprintf(f, a), va_end(a), printf("\n");
}
#define T(c, ...) Chk((c) != 0, __LINE__, #c, __VA_ARGS__)
typedef struct { BYTE *base, *p; unsigned n; } Wall;  // n bytes that end where the forbidden page begins
static Wall Guard(unsigned n)
{
    Wall w;
    const unsigned all = (n + 4095) & ~4095u;
    DWORD old;
    w.base = (BYTE *)VirtualAlloc(NULL, all + 4096, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!w.base) { printf("FAIL: no memory\n"); exit(1); }
    VirtualProtect(w.base + all, 4096, PAGE_NOACCESS, &old);
    w.p = w.base + all - n, w.n = n;
    return w;
}
static void Free(Wall *w) { VirtualFree(w->base, 0, MEM_RELEASE); memset(w, 0, sizeof *w); }
static Wall Load(const char *dir, const char *name)
{
    char path[MAX_PATH];
    FILE *f;
    long n;
    Wall w = { 0 };
    sprintf(path, "%s\\%s", dir, name);
    if (!(f = fopen(path, "rb"))) return w;
    fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
    w = Guard((unsigned)n);
    if (fread(w.p, 1, (size_t)n, f) != (size_t)n) printf("FAIL: %s not read\n", path), exit(1);
    fclose(f);
    return w;
}
static unsigned g_seed = 1;
static unsigned Rnd(unsigned n) { g_seed = g_seed * 1664525u + 1013904223u; return (g_seed >> 8) % n; }
static SptFind g_find;
static unsigned Longest(const Wall *room)
{
    unsigned i, at, len, most = 0;
    for (i = 0; i < SptU(room->p); ++i) if (SptEntry(room->p, room->n, i, &at, &len) && len > most) most = len;
    return most;
}
// SptCheck; what passes is built as well. The working space ends at a forbidden page, too
static int Check(const BYTE *f, unsigned n, const Wall *room, const Wall *disk, Wall *tmp, const char **why, int build)
{
    static Wall s_o;
    const int r = SptCheck(f, n, room->p, room->n, disk ? disk->p : NULL, tmp->p, &g_find, why);
    unsigned i, at, len;
    if (r != SPT_OK || !build) return r;
    if (!s_o.p) s_o = Guard(SptRoom(SPT_CORNERS));
    for (i = 0; i < SptRecs(f); ++i) {
        SptRec q;
        SptWall m;
        unsigned b;
        BYTE *o;
        SptRecAt(f, i, &q);
        if (!SptEntry(room->p, room->n, q.entry, &at, &len) || !SptWallOf(room->p + at, len, q.list, q.mesh, &m) || SptTris(&g_find, room->p + at, &m, SptCorner(f, &q), (int)q.n)) { T(0, "passed, but not found again"); return r; }
        o = s_o.p + s_o.n - SptRoom((int)q.n);
        b = SptBuild(room->p + at, &m, SptCorner(f, &q), (int)q.n, &g_find, o);
        if (b > SptRoom((int)q.n)) T(0, "%u bytes, %u thought", b, SptRoom((int)q.n));
    }
    return r;
}
// ---- one real spot, piece by piece
static DmJob J;
typedef struct { float p[9]; } Tri;
static Tri *g_t[2];
static int CmpTri(const void *a, const void *b) { return memcmp(a, b, sizeof(Tri)); }
static int Fine(const BYTE *part, Tri **o)  // the part as the Darkness cuts it (every place in reach), its pieces sorted; each begins with its smallest corner
{
    int i, n = 0, st;
    DmStart(&J, part);
    while ((st = DmStep(&J, 1000000)) < DMS_DONE) {}
    if (st == DMS_BAD) return 1 << 30;
    *o = (Tri *)malloc(sizeof(Tri) * (size_t)((st == DMS_DONE ? J.ni : J.ni0) + 1));
    for (i = 0; i + 2 < (st == DMS_DONE ? J.ni : J.ni0); ++i) {
        const unsigned short *const q = (st == DMS_DONE ? J.ix : J.idx) + i;
        const int c[3] = { q[i & 1], q[~i & 1], q[2] };
        float p[3][3];
        int k, f = 0;
        if (q[0] == q[1] || q[1] == q[2] || q[0] == q[2]) continue;
        for (k = 0; k < 3; ++k) if (st == DMS_DONE) memcpy(p[k], J.v[c[k]].p, 12); else memcpy(p[k], J.vtx + 24 * c[k], 12);
        for (k = 1; k < 3; ++k) if (memcmp(p[k], p[f], 12) < 0) f = k;
        for (k = 0; k < 3; ++k) memcpy((*o)[n].p + 3 * k, p[(f + k) % 3], 12);
        ++n;
    }
    qsort(*o, (size_t)n, sizeof(Tri), CmpTri);
    return st == DMS_DONE ? n : -n;
}
static int g_pieces, g_spots, g_finer, g_lit, g_odd;
static void Real(const char *name, const BYTE *f, const Wall *room)
{
    unsigned i, at, len;
    for (i = 0; i < SptRecs(f); ++i) {
        static BYTE o[SPT_DATA + 36 * SPT_CORNERS + 12 * SPT_CORNERS];
        const BYTE *cor, *b, *r;
        const char *why;
        SptRec q;
        SptWall m;
        DsMesh e;
        int k, n, w, s;
        SptRecAt(f, i, &q), cor = SptCorner(f, &q);
        T(SptEntry(room->p, room->n, q.entry, &at, &len) && SptWallOf(room->p + at, len, q.list, q.mesh, &m), "%s record %u", name, i);
        b = room->p + at, why = SptTris(&g_find, b, &m, cor, (int)q.n);
        T(!why, "%s record %u: %s", name, i, why);
        SptBuild(b, &m, cor, (int)q.n, &g_find, o);
        T(DsMeshOf(o, &e) && e.nv == (int)q.n, "the Darkness cannot read it");
        T(!DsI(o) && !*(short *)(o + 12) && !memcmp(o + 0x18, b + m.part + 0x18, 3) && DsI(o + 4) == SPT_REGS && !memcmp(o + SPT_REGS, b + m.regs, 0x40), "the part's head");
        T(m.box && !memcmp(o + DsI(o + 0x14), b + m.box, 32), "the box is the wall's");
        r = o + DsI(o + 8);
        T(!DsI(r + 0x1C) && !DsI(r + 0x44) && !DsI(r + 0x64), "no buffers yet");
        T((DsI(r + 0x7C) != 0) == (m.nrm != 0), "normals where the wall has them"), g_lit += m.nrm != 0;
        for (k = 0; k < (int)q.n; ++k) {
            const unsigned c = SptU(cor + 12 * k);
            T(!memcmp(e.vtx + 24 * k, b + m.vtx + 24 * c, 16) && !memcmp(e.vtx + 24 * k + 16, cor + 12 * k + 4, 8), "%s record %u corner %d", name, i, k);
            if (m.nrm) T(!memcmp(r + 0x48 + DsI(r + 0x7C) + 12 * k, b + m.nrm + 12 * c, 12), "a normal");
        }
        for (k = n = 0; k + 2 < e.ni; ++k) {  // the strip's turning against the list: the same triangles in the same order; and as the wall's strip has them, to the place
            const unsigned short *const x = e.idx + k;
            const BYTE *const y = b + m.idx + 2 * (unsigned)g_find.at[n < (int)q.n / 3 ? n : 0];
            const int t[3] = { x[k & 1], x[~k & 1], x[2] };
            int j, turn = 0;
            if (x[0] == x[1] || x[1] == x[2] || x[0] == x[2]) continue;
            if (n >= (int)q.n / 3) { T(0, "%s: a triangle too many", name); break; }
            for (j = 0; j < 3; ++j) turn |= t[0] == 3 * n + j && t[1] == 3 * n + (j + 1) % 3 && t[2] == 3 * n + (j + 2) % 3;
            T(turn, "%s record %u triangle %d: %d %d %d", name, i, n, t[0], t[1], t[2]);
            T((k & 1) == (g_find.at[n] & 1), "the other parity"), g_odd += k & 1;
            for (j = 0; j < 3; ++j) T(SptU(cor + 12 * x[j]) == SptW(y + 2 * j), "%s: not the wall's order", name);
            ++n;
        }
        T(n == (int)q.n / 3, "%s record %u: %d triangles of %u", name, i, n, q.n / 3), g_pieces += n, ++g_spots;
        w = Fine(b + m.part, &g_t[0]), s = Fine(o, &g_t[1]);  // the Darkness's cuts: each piece of the spot is a piece of the wall, to the bit
        T(w != 1 << 30 && s != 1 << 30 && (s < 0 || w > 0), "cut: wall %d, spot %d", w, s), g_finer += s > 0;
        for (k = 0; k < abs(s); ++k) T(bsearch(&g_t[1][k], g_t[0], (size_t)abs(w), sizeof(Tri), CmpTri), "%s record %u: a finer piece that the wall has not", name, i);
        free(g_t[0]), free(g_t[1]);
    }
}
// ---- every room of the game
static void Put(BYTE *p, unsigned v) { memcpy(p, &v, 4); }
static struct { char name[64]; unsigned entry, list, mesh; int ni; } g_long;  // the mesh with the longest strip in the game
// The slowest file that passes the head: 1024 records on the game's longest strip, each with the last triangle of it
static void Slowest(void)
{
    Wall room = Load(DATA, g_long.name), tmp = Guard(Longest(&room));
    const unsigned size = SPT_HEAD + SPT_RECS * (SPT_REC + 3 * SPT_COR);
    BYTE *const f = (BYTE *)calloc(1, size), *cor = f + SPT_HEAD + SPT_RECS * SPT_REC;
    unsigned at, len, i, k, c[3] = { 0 };
    int j, r;
    const char *why = NULL;
    const SptU64 key = 0x5B07000000000001ull;
    LARGE_INTEGER fr, a, z;
    SptWall m;
    double ms[2];
    SptEntry(room.p, room.n, g_long.entry, &at, &len), SptWallOf(room.p + at, len, g_long.list, g_long.mesh, &m);
    for (j = m.ni - 3; j >= 0; --j) {
        const BYTE *const s = room.p + at + m.idx + 2 * j;
        c[0] = SptW(s + 2 * (j & 1)), c[1] = SptW(s + 2 * (~j & 1)), c[2] = SptW(s + 4);
        if (c[0] != c[1] && c[1] != c[2] && c[0] != c[2]) break;
    }
    memcpy(f, "SH4S", 4), Put(f + 4, 1), Put(f + 8, SPT_RECS), Put(f + 12, room.n);
    for (i = 0; i < SPT_RECS; ++i) {
        BYTE *const p = f + SPT_HEAD + SPT_REC * i;
        memcpy(p, &key, 8), Put(p + 8, g_long.entry), Put(p + 12, g_long.list), Put(p + 16, g_long.mesh), Put(p + 20, 3 * i), Put(p + 24, 3), Put(p + 28, SptCrc(room.p + at, len));
        for (k = 0; k < 3; ++k) Put(cor + SPT_COR * (3 * i + k), c[k]);
    }
    QueryPerformanceFrequency(&fr);
    for (k = 0; k < 2; ++k) QueryPerformanceCounter(&a), r = Check(f, size, &room, k ? &room : NULL, &tmp, &why, 0), QueryPerformanceCounter(&z), ms[k] = 1e3 * (double)(z.QuadPart - a.QuadPart) / (double)fr.QuadPart, T(r == SPT_OK, "%s", why);
    printf("the slowest file: 1024 records on %s part %u mesh %u, %d numbers, %d corners: %.0f ms, with the file on the disk beside it %.0f ms\n", g_long.name, g_long.entry, g_long.mesh, m.ni, m.nv, ms[0], ms[1]);
    memset(f + SPT_HEAD + 6, 0, 2), T(Check(f, size, &room, NULL, &tmp, &why, 0) == SPT_BAD && strstr(why, "no spot's"), "a texture's key: %s", why);
    free(f), Free(&room), Free(&tmp);
}
static void Rooms(void)
{
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(DATA "\\*.bin", &fd);
    int rooms = 0, meshes = 0, unread = 0, nrm = 0;
    if (h == INVALID_HANDLE_VALUE) { printf("FAIL: the game's data is not there\n"); exit(1); }
    do {
        Wall r = Load(DATA, fd.cFileName);
        unsigned i, l, k, n, at, len, p;
        int model = 0;
        for (i = 0; r.p && r.n > 8 && i < SptU(r.p) && i < 5000; ++i) {
            BYTE *c;
            if (!SptEntry(r.p, r.n, i, &at, &len) || SptU(r.p + at) != SPT_MAGIC || SptU(r.p + at + 4) != 3) continue;
            model = 1;
            c = (BYTE *)malloc(len), memcpy(c, r.p + at, len), SptClear(c, len);
            T(!memcmp(c, r.p + at, len), "%s part %u: the words for the buffers are not 0 in the file", fd.cFileName, i);
            for (l = 0; l < 3; ++l) for (p = SptList(c, len, l, &n), k = 0; p && k < n; ++k) {
                SptWall m;
                ++meshes;
                if (SptWallOf(c, len, l, k, &m) && m.ni > g_long.ni) strcpy(g_long.name, fd.cFileName), g_long.entry = i, g_long.list = l, g_long.mesh = k, g_long.ni = m.ni;
                if (!SptWallOf(c, len, l, k, &m)) { if (l < 2) ++unread, printf("  (not readable: %s part %u list %u mesh %u)\n", fd.cFileName, i, l, k); }
                else nrm += m.nrm != 0;
            }
            for (k = 0; k + 4 <= len; k += 4) if (!SptU(c + k)) {}
            free(c);
        }
        rooms += model;
        if (r.p) Free(&r);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    T(rooms > 200 && unread == 0, "%d rooms, %d meshes not readable", rooms, unread);
    printf("%d files with a model, %d meshes (%d with normals): all readable, the three words are 0 in every file\n", rooms, meshes, nrm);
}
int main(void)
{
    static const struct { const char *bank; int recs, keys, entries; } kF[] = { { "rl00a", 4, 3, 1 }, { "fr09", 1, 1, 1 }, { "fr06", 2, 1, 1 }, { "mz24", 2, 1, 2 }, { "mz08", 0, 1, 0 } };
    Wall f[5], room[5], live[5], tmp[5];
    const char *why = NULL;
    unsigned i, k, at, len;
    int j;
    LARGE_INTEGER fr, a, z;
    QueryPerformanceFrequency(&fr);
    T(SptCrc((const BYTE *)"123456789", 9) == 0xCBF43926u, "the sum");
    T(kF[0].recs == 4, "-");
    for (i = 0; i < 5; ++i) {
        char s[64];
        SptRec q, q0;
        sprintf(s, "%s.spot", kF[i].bank), f[i] = Load(SPOTS, s), sprintf(s, "%s.bin", kF[i].bank), room[i] = Load(DATA, s);
        if (!f[i].p || !room[i].p) { printf("FAIL: %s is not there\n", s); return 1; }
        tmp[i] = Guard(Longest(&room[i]));
        QueryPerformanceCounter(&a), j = Check(f[i].p, f[i].n, &room[i], NULL, &tmp[i], &why, 1), QueryPerformanceCounter(&z);
        T(j == SPT_OK, "%s: %s", kF[i].bank, why);
        printf("%s: %u record(s), %u bytes, room %u bytes: %.2f ms\n", kF[i].bank, SptRecs(f[i].p), f[i].n, room[i].n, 1e3 * (double)(z.QuadPart - a.QuadPart) / (double)fr.QuadPart);
        if (kF[i].recs) T(SptRecs(f[i].p) == (unsigned)kF[i].recs, "%s: %u records", kF[i].bank, SptRecs(f[i].p));
        SptRecAt(f[i].p, 0, &q0);
        for (k = j = 0; k < SptRecs(f[i].p); ++k) SptRecAt(f[i].p, k, &q), j |= q.entry != q0.entry;
        if (kF[i].entries) T(j == (kF[i].entries > 1), "%s: its parts", kF[i].bank);
        Real(kF[i].bank, f[i].p, &room[i]);
        // the room as it lies in the running game: the buffers' words are filled
        live[i] = Guard(room[i].n), memcpy(live[i].p, room[i].p, room[i].n);
        for (k = 0; k < SptU(room[i].p); ++k) {
            unsigned l, n, m;
            if (!SptEntry(room[i].p, room[i].n, k, &at, &len) || SptU(room[i].p + at) != SPT_MAGIC) continue;
            for (l = 0; l < 3; ++l) if (SptList(room[i].p + at, len, l, &n)) for (m = 0; m < n; ++m) {
                SptWall w;
                if (SptWallOf(room[i].p + at, len, l, m, &w)) Put(live[i].p + at + w.res + 0x1C, 0x12345678 + m), Put(live[i].p + at + w.res + 0x44, 0x0BADF00D), Put(live[i].p + at + w.res + 0x64, m);
            }
        }
        T(Check(f[i].p, f[i].n, &live[i], NULL, &tmp[i], &why, 1) == SPT_OK, "%s in the running game: %s", kF[i].bank, why);
    }
    {   // mz24: one key in two parts; the same places, other colours
        SptRec q[2];
        SptWall m[2];
        unsigned p[2];
        int diff = 0;
        for (k = 0; k < 2; ++k) SptRecAt(f[3].p, k, &q[k]), SptEntry(room[3].p, room[3].n, q[k].entry, &p[k], &len), T(SptWallOf(room[3].p + p[k], len, q[k].list, q[k].mesh, &m[k]), "mz24");
        T(q[0].key == q[1].key && q[0].entry != q[1].entry && q[0].n == q[1].n, "mz24: one key, two parts");
        for (k = 0; k < q[0].n; ++k) {
            const BYTE *const x = room[3].p + p[0] + m[0].vtx + 24 * SptU(SptCorner(f[3].p, &q[0]) + 12 * k), *const y = room[3].p + p[1] + m[1].vtx + 24 * SptU(SptCorner(f[3].p, &q[1]) + 12 * k);
            diff += memcmp(x + 12, y + 12, 4) != 0;
        }
        T(diff > 0, "mz24: the two parts have other colours");
    }
    // changed in memory, right on the disk: the file on the disk decides; but the wall itself must be the same
    live[0].p[SptU(live[0].p + 4) + 0x20] ^= 1;
    {
        SptRec q;
        SptWall m;
        SptRecAt(f[0].p, 0, &q), SptEntry(live[0].p, live[0].n, q.entry, &at, &len), SptWallOf(live[0].p + at, len, q.list, q.mesh, &m);
        live[0].p[at + m.vtx + 12] ^= 0x40;  // (a colour)
        T(Check(f[0].p, f[0].n, &live[0], NULL, &tmp[0], &why, 1) == SPT_BADCRC, "changed in memory: the sum");
        T(Check(f[0].p, f[0].n, &live[0], &room[0], &tmp[0], &why, 1) == SPT_OK, "changed in memory, the disk is right: %s", why);
        live[0].p[at + m.vtx + 2] ^= 0x40;  // (a place)
        T(Check(f[0].p, f[0].n, &live[0], &room[0], &tmp[0], &why, 1) == SPT_BAD, "another wall than on the disk");
    }
    {   // wrong numbers, one at a time
        static const struct { int at; unsigned v; int rel; const char *what; } kW[] = {
            { 0, 0x41414141, 0, "the head" }, { 4, 2, 0, "version 2" }, { 4, 0, 0, "version 0" }, { 8, 5, 0, "a record more" }, { 8, 0xFFFFFFFF, 0, "wild number of records" }, { 8, 3, 0, "a record less" }, { 12, 1, 1, "the size" },
            { 16 + 8, 1, 1, "the part" }, { 16 + 8, 0xFFFFFFFF, 0, "a wild part" }, { 16 + 12, 1, 0, "the list" }, { 16 + 12, 3, 0, "list 3" }, { 16 + 12, 0x80000000, 0, "a wild list" }, { 16 + 16, 1, 1, "the mesh" }, { 16 + 16, 100000, 0, "a wild mesh" },
            { 16 + 20, 0xFFFFFFF0, 0, "a wild first corner" }, { 16 + 20, 1, 1, "the first corner" }, { 16 + 24, 1, 1, "corners not by three" }, { 16 + 24, 0, 0, "no corners" }, { 16 + 24, 4098, 0, "4098 corners" }, { 16 + 24, 0xFFFFFFFF, 0, "wild corners" },
            { 16 + 28, 1, 1, "the sum" }, { 16 + 32, 1, 0, "a flag" }, { 16 + 160, 0xFFFF, 0, "a corner's number" }, { 16 + 160, 1, 1, "another corner" }, { 16 + 160 + 4, 0x7FC00000, 0, "u is no number" }, { 16 + 160 + 8, 0x7F800000, 0, "v without end" } };
        BYTE *const g = (BYTE *)malloc(f[0].n);
        for (i = 0; i < sizeof kW / sizeof kW[0]; ++i) {
            memcpy(g, f[0].p, f[0].n), Put(g + kW[i].at, kW[i].rel ? SptU(g + kW[i].at) + kW[i].v : kW[i].v), why = "-";
            j = Check(g, f[0].n, &room[0], NULL, &tmp[0], &why, 1);
            T(j != SPT_OK && why && why[0] != '-', "%s passed", kW[i].what);
            T((j == SPT_BADCRC) == (kW[i].at == 16 + 28), "%s: %s", kW[i].what, why);
        }
        free(g);
        T(Check(f[0].p, f[0].n, &room[1], NULL, &tmp[1], &why, 1) == SPT_BAD, "another room");
        T(Check(f[0].p, f[0].n, &room[0], NULL, &tmp[0], &why, 1) == SPT_OK, "and still right");
    }
    for (i = 0; i < 5; ++i) {  // cut off at every length
        for (k = 0; k < f[i].n; ++k) {
            Wall c = Guard(k ? k : 1);
            memcpy(c.p, f[i].p, k), j = Check(k ? c.p : c.p + 1, k, &room[i], NULL, &tmp[i], &why, 1);
            T(j == SPT_BAD, "%s cut off at %u passed", kF[i].bank, k);
            Free(&c);
        }
    }
    QueryPerformanceCounter(&a);
    for (i = 0, j = 0; i < 20000; ++i) {  // random bytes of the spot file
        const int w = (int)(i % 5);
        static BYTE s_keep[1 << 16];
        int c = 1 + (int)Rnd(8), all = Rnd(4) == 0;
        memcpy(s_keep, f[w].p, f[w].n);
        while (c--) f[w].p[Rnd(all || f[w].n < 200 ? f[w].n : 200)] = (BYTE)(Rnd(3) ? Rnd(256) : Rnd(2) ? 0xFF : 0);
        j += Check(f[w].p, f[w].n, &room[w], NULL, &tmp[w], &why, 1) == SPT_OK;
        memcpy(f[w].p, s_keep, f[w].n), ++g_n;
    }
    QueryPerformanceCounter(&z);
    printf("20000 spot files with random bytes: %d still right (a place in the picture, or the byte it was), no fault, %.1f s\n", j, (double)(z.QuadPart - a.QuadPart) / (double)fr.QuadPart);
    for (i = 0, j = 0; i < 6000; ++i) {  // a wild room under a file that believes in it: the sum is made right, so that everything behind it is reached
        const int w = 1 + (int)(i % 4);
        static BYTE s_f[1 << 16];
        int c = 1 + (int)Rnd(6), q;
        unsigned n;
        SptRec r;
        SptWall m;
        memcpy(live[w].p, room[w].p, room[w].n), memcpy(s_f, f[w].p, f[w].n);
        SptRecAt(s_f, 0, &r), SptEntry(room[w].p, room[w].n, r.entry, &at, &len), SptWallOf(room[w].p + at, len, r.list, r.mesh, &m);
        while (c--) {
            const unsigned kAt[6] = { 0, SptU(room[w].p + at + 8), m.part, m.res, m.res + 0x60, m.idx }, o = kAt[Rnd(6)] + 4 * Rnd(8);
            if (o + 4 <= len) Put(live[w].p + at + o, Rnd(3) ? Rnd(1 << 20) << Rnd(12) : Rnd(2) ? 0xFFFFFFFFu : SptU(live[w].p + at + o) + 4 * Rnd(64));
        }
        memcpy(tmp[w].p, live[w].p + at, len), SptClear(tmp[w].p, len), n = SptCrc(tmp[w].p, len);
        for (q = 0; q < (int)SptRecs(s_f); ++q) if (SptU(s_f + 16 + 40 * q + 8) == r.entry) Put(s_f + 16 + 40 * q + 28, n);
        j += Check(s_f, f[w].n, &live[w], NULL, &tmp[w], &why, 1) == SPT_OK, ++g_n;
    }
    printf("6000 wild rooms: %d with a wall that can still be read, no fault\n", j);
    Rooms();
    T(g_odd > 0 && g_finer > 0 && g_lit > 0, "nothing odd (%d), nothing cut (%d) or nothing lit (%d) was among them", g_odd, g_finer, g_lit);
    printf("%d records, %d triangles (%d at odd places), %d cut finer by the Darkness, %d with normals\n", g_spots, g_pieces, g_odd, g_finer, g_lit);
    Slowest();
    printf("%s: %d checks, %d failed\n", g_bad ? "FAILED" : "passed", g_n, g_bad);
    return g_bad != 0;
}
