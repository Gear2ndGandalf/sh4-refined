// spots_sim.h - v4.1.0 SPOTS: paint on one single spot, pure rules (test\spots_sim_test.c). No Windows, no device, no game address.
//
// The format (SH4TextureStudio\docs\SINGLE_SPOT_SPEC.md, agreed): <bank>.spot = head (16 bytes), records (40 bytes each), corners (12 bytes each).
// A record is one spot on one mesh of the room: whole triangles of that mesh, each corner by its number in the mesh, with a place in the spot's own picture.
// Nothing of the game's own data is in the file: place, colour and normal are copied from the mesh in memory, so a spot always lies exactly on its wall.
//   SptCheck  the whole file against the room file: head, limits, the part's CRC-32, list, mesh and corner numbers, every triangle one of the wall's own.
//            One wrong number = the whole file is left out. The files come from anywhere: every size is checked before it is used.
//   SptBuild  one record as a part in the game's own form (part, registers, ResMesh, corners, normals, strip): what draws or cuts a part of the
//            room can take ours (dark_mesh.inc, lantern_pass.inc).
#ifndef SPOTS_SIM_H
#define SPOTS_SIM_H
#include <string.h>

typedef unsigned __int64 SptU64;
enum { SPT_HEAD = 16, SPT_REC = 40, SPT_COR = 12 };
#define SPT_SPOTS 64            // different pictures in a file
#define SPT_CORNERS 4096        // corners of a spot in one part of the room file
#define SPT_TRIS (SPT_CORNERS / 3)
#define SPT_RECS 1024           // a spot has one record for each mesh it lies on
#define SPT_SIDE 2048           // a picture's side
#define SPT_FILE_MAX (16u << 20)
#define SPT_ENTRIES 16          // different parts of the room file in one spot file
#define SPT_PARTS 4096          // meshes in a list (the most in the game: 235 in a room)
#define SPT_MAGIC 0xFC030001u
enum { SPT_REGS = 0x40, SPT_MESH = 0x80, SPT_DATA = 0x100 };  // our block: the part at 0, its box at 20, the registers, the ResMesh, the corners

typedef struct { SptU64 key; unsigned entry, list, mesh, first, n, crc; } SptRec;
typedef struct {               // a mesh of the room; places are counted from the start of its part of the room file
    unsigned part, regs, box, res, idx, vtx, nrm;  // box, nrm: 0 = none
    int nv, ni;
} SptWall;
typedef struct {               // working space
    short head[4096], next[SPT_TRIS + 1];
    unsigned short t[SPT_TRIS + 1][3];
    unsigned char mark[8192];
    int at[SPT_TRIS + 1], ord[SPT_TRIS + 1];  // where each triangle of the record begins in the wall's strip; its number among the strip's triangles
} SptFind;

static unsigned SptU(const unsigned char *p) { unsigned v; memcpy(&v, p, 4); return v; }
static unsigned SptW(const unsigned char *p) { return p[0] | (unsigned)p[1] << 8; }
static int SptIn(unsigned size, SptU64 at, SptU64 n) { return at <= size && n <= size - at; }
static unsigned SptCrc(const unsigned char *p, unsigned n)  // zlib's crc32
{
    static unsigned s_t[4][256];
    unsigned c = 0xFFFFFFFFu, i, k;
    if (!s_t[3][255]) {
        for (i = 0; i < 256; ++i) { for (c = i, k = 0; k < 8; ++k) c = c & 1 ? c >> 1 ^ 0xEDB88320u : c >> 1; s_t[0][i] = c; }
        for (i = 0; i < 256; ++i) for (k = 1; k < 4; ++k) s_t[k][i] = s_t[k - 1][i] >> 8 ^ s_t[0][s_t[k - 1][i] & 255];
        c = 0xFFFFFFFFu;
    }
    for (; n >= 4; n -= 4, p += 4) c ^= SptU(p), c = s_t[3][c & 255] ^ s_t[2][c >> 8 & 255] ^ s_t[1][c >> 16 & 255] ^ s_t[0][c >> 24];
    for (; n; --n) c = c >> 8 ^ s_t[0][(c ^ *p++) & 255];
    return ~c;
}
// ---------------------------------------------------------------- the room file
static int SptEntry(const unsigned char *room, unsigned size, unsigned e, unsigned *at, unsigned *len)  // part e of the file: from its place to the next one's (or the end)
{
    unsigned n, end;
    if (size < 8 || (n = SptU(room)) == 0 || n > (size - 4) / 4 || e >= n) return 0;
    *at = SptU(room + 4 + 4 * e), end = e + 1 < n ? SptU(room + 8 + 4 * e) : size;
    if (*at < 4 + 4 * n || end > size || end <= *at || end - *at < 0x20) return 0;
    *len = end - *at;
    return 1;
}
static unsigned SptList(const unsigned char *b, unsigned len, unsigned list, unsigned *n)  // the first mesh of a list; 0 = none
{
    unsigned o;
    if (len < 0x18 || SptU(b) != SPT_MAGIC || list > 2 || !(o = SptU(b + 8 + 4 * list)) || !SptIn(len, o, 8)) return 0;
    if ((*n = SptU(b + o)) == 0 || *n > SPT_PARTS) return 0;
    return SptIn(len, (SptU64)o + SptU(b + o + 4), 0x20) ? o + SptU(b + o + 4) : 0;
}
static unsigned SptNext(const unsigned char *b, unsigned len, unsigned p)  // the mesh behind p; 0 = none (as the game's loop: a distance)
{
    const unsigned d = SptU(b + p);
    return d && SptIn(len, (SptU64)p + d, 0x20) ? p + d : 0;
}
static int SptWallOf(const unsigned char *b, unsigned len, unsigned list, unsigned mesh, SptWall *w)  // 0 = no such mesh, or not one we can read
{
    unsigned n, p = SptList(b, len, list, &n);
    SptU64 r;
    if (!p || mesh >= n) return 0;
    for (; mesh; --mesh) if (!(p = SptNext(b, len, p))) return 0;
    memset(w, 0, sizeof *w);
    r = (SptU64)p + SptU(b + p + 8);
    if (!SptU(b + p + 8) || !SptIn(len, r, 0x80) || !SptIn(len, (SptU64)p + SptU(b + p + 4), 0x40) || (SptU(b + p + 0x14) && !SptIn(len, (SptU64)p + SptU(b + p + 0x14), 32))) return 0;
    w->part = p, w->res = (unsigned)r, w->regs = p + SptU(b + p + 4), w->box = SptU(b + p + 0x14) ? p + SptU(b + p + 0x14) : 0;
    if (SptU(b + w->res + 0x20) - 3 > (1u << 20) || SptU(b + w->res + 0x24) - 3 > 65533u || SptU(b + w->res + 0x68) != 24) return 0;
    w->ni = (int)SptU(b + w->res + 0x20), w->nv = (int)SptU(b + w->res + 0x24);
    if (!SptIn(len, r + SptU(b + w->res + 0x74), 2 * (SptU64)w->ni) || !SptIn(len, r + 0x28 + SptU(b + w->res + 0x78), 24 * (SptU64)w->nv)) return 0;
    w->idx = w->res + SptU(b + w->res + 0x74), w->vtx = w->res + 0x28 + SptU(b + w->res + 0x78);
    if (SptU(b + w->res + 0x7C)) {
        if (SptU(b + w->res + 0x6C) != 12 || !SptIn(len, r + 0x48 + SptU(b + w->res + 0x7C), 12 * (SptU64)w->nv)) return 0;
        w->nrm = w->res + 0x48 + SptU(b + w->res + 0x7C);
    }
    return 1;
}
// the three words of a mesh that the game fills at its first draw (index buffer, corners, normals): 0 in every file
static void SptClear(unsigned char *b, unsigned len)
{
    unsigned l, n, p;
    for (l = 0; l < 3; ++l)
        for (p = SptList(b, len, l, &n); p && n; --n, p = n ? SptNext(b, len, p) : 0) {
            const SptU64 r = (SptU64)p + SptU(b + p + 8);
            if (r > p && SptIn(len, r, 0x80)) memset(b + r + 0x1C, 0, 4), memset(b + r + 0x44, 0, 4), memset(b + r + 0x64, 0, 4);
        }
}
// ---------------------------------------------------------------- the spot file
static void SptRecAt(const unsigned char *f, unsigned i, SptRec *r)
{
    const unsigned char *const p = f + SPT_HEAD + SPT_REC * i;
    memcpy(&r->key, p, 8);
    r->entry = SptU(p + 8), r->list = SptU(p + 12), r->mesh = SptU(p + 16), r->first = SptU(p + 20), r->n = SptU(p + 24), r->crc = SptU(p + 28);
}
static unsigned SptRecs(const unsigned char *f) { return SptU(f + 8); }
static const unsigned char *SptCorner(const unsigned char *f, const SptRec *r) { return f + SPT_HEAD + SPT_REC * SptRecs(f) + SPT_COR * r->first; }
static const char *SptHead(const unsigned char *f, unsigned size, unsigned roomSize)  // the file by itself; NULL = right, else what is wrong
{
    SptU64 key[SPT_SPOTS];
    unsigned n, i, j, keys = 0, corners;
    if (size < SPT_HEAD || memcmp(f, "SH4S", 4)) return "not a spot file";
    if (SptU(f + 4) != 1) return "its version is not 1";
    n = SptRecs(f);
    if (n > SPT_RECS || !SptIn(size, SPT_HEAD, (SptU64)SPT_REC * n)) return "cut off, or more records than fit";
    if ((size - SPT_HEAD - SPT_REC * n) % SPT_COR) return "cut off";
    if (SptU(f + 12) != roomSize) return "made for a room file of another size";
    corners = (size - SPT_HEAD - SPT_REC * n) / SPT_COR;
    for (i = 0; i < n; ++i) {
        SptRec r, q;
        unsigned sum;
        SptRecAt(f, i, &r), sum = r.n;
        if (r.key >> 48 != 0x5B07) return "a picture's key that is no spot's";  // (5b07.. is never a texture of the game)
        if (r.list > 2) return "a list that is none";
        if (r.n < 3 || r.n % 3 || r.n > SPT_CORNERS) return "a number of corners that cannot be";
        if (r.first > corners || r.n > corners - r.first) return "corners past the end of the file";
        if (SptU(f + SPT_HEAD + SPT_REC * i + 32)) return "a flag we do not know";
        for (j = 0; j < keys && key[j] != r.key; ++j) {}
        if (j == keys) {
            if (keys == SPT_SPOTS) return "more than 64 spots";
            key[keys++] = r.key;
        }
        for (j = 0; j < i; ++j) if (SptRecAt(f, j, &q), q.key == r.key && q.entry == r.entry) sum += q.n;
        if (sum > SPT_CORNERS) return "a spot of more than 4096 corners";
    }
    return NULL;
}
static int SptSame(const unsigned short *a, const unsigned short *b) { return a[0] == b[0] && a[1] == b[1] && a[2] == b[2]; }
static void SptTurn(unsigned a, unsigned b, unsigned c, unsigned short *o)  // the smallest number first, the turning as it was
{
    if (b < a && b < c) o[0] = (unsigned short)b, o[1] = (unsigned short)c, o[2] = (unsigned short)a;
    else if (c < a && c < b) o[0] = (unsigned short)c, o[1] = (unsigned short)a, o[2] = (unsigned short)b;
    else o[0] = (unsigned short)a, o[1] = (unsigned short)b, o[2] = (unsigned short)c;
}
static unsigned SptSlot(const unsigned short *t) { return ((t[0] * 2654435761u ^ t[1] * 2246822519u) + t[2] * 3266489917u) >> 20; }
static int SptSolid(const unsigned char *v)  // three numbers that are some (walls_world.inc StwStripNext counts the strip's triangles by the same rule)
{
    float p[3], s;
    memcpy(p, v, 12), s = p[0] + p[1] + p[2];
    return s - s == 0.0f;
}
// Each triangle of a record in the wall's own strip, the same way round. NULL = all found (w->at, w->ord), else what is wrong
static const char *SptTris(SptFind *w, const unsigned char *b, const SptWall *m, const unsigned char *cor, int n)
{
    const int nt = n / 3;
    int i, k, ord = -1, left = nt;
    memset(w->head, 0, sizeof w->head), memset(w->mark, 0, sizeof w->mark);
    for (i = 0; i < n; ++i) {
        float t[2];
        const unsigned c = SptU(cor + SPT_COR * i);
        if (c >= (unsigned)m->nv) return "a corner the mesh has not";
        memcpy(t, cor + SPT_COR * i + 4, 8);
        if (!(t[0] > -1e4f && t[0] < 1e4f && t[1] > -1e4f && t[1] < 1e4f)) return "a place in the picture that cannot be";
        w->mark[c >> 3] |= 1 << (c & 7);
    }
    for (i = 1; i <= nt; ++i) {
        const unsigned char *const c = cor + SPT_COR * 3 * (i - 1);
        const unsigned x = SptU(c), y = SptU(c + SPT_COR), z = SptU(c + 2 * SPT_COR);
        unsigned h;
        if (x == y || y == z || x == z) return "a triangle that is none";
        SptTurn(x, y, z, w->t[i]), h = SptSlot(w->t[i]), w->next[i] = w->head[h], w->head[h] = (short)i, w->at[i - 1] = -1;
    }
    for (i = 0; i + 2 < m->ni && left; ++i) {
        const unsigned char *const s = b + m->idx + 2 * i;
        const unsigned x = SptW(s), y = SptW(s + 2), z = SptW(s + 4), nv = (unsigned)m->nv;
        unsigned short t[3];
        if (x == y || y == z || x == z || x >= nv || y >= nv || z >= nv) continue;
        if (!SptSolid(b + m->vtx + 24 * x) || !SptSolid(b + m->vtx + 24 * y) || !SptSolid(b + m->vtx + 24 * z)) continue;
        ++ord;
        if (!(w->mark[x >> 3] >> (x & 7) & w->mark[y >> 3] >> (y & 7) & w->mark[z >> 3] >> (z & 7) & 1)) continue;
        if (i & 1) SptTurn(y, x, z, t); else SptTurn(x, y, z, t);
        for (k = w->head[SptSlot(t)]; k; k = w->next[k]) if (w->at[k - 1] < 0 && SptSame(w->t[k], t)) w->at[k - 1] = i, w->ord[k - 1] = ord, --left;
    }
    return left ? "a triangle that is none of the wall's" : NULL;
}
enum { SPT_OK, SPT_BAD, SPT_BADCRC };
// The whole file against the room file in memory. tmp: room for the room file's largest part. disk (may be NULL): the room file as it lies on the disk, asked when
// the sum in memory is another one (something may have been moved there): then the wall's strip and places must be the same in both
static int SptCheck(const unsigned char *f, unsigned size, const unsigned char *room, unsigned roomSize, const unsigned char *disk, unsigned char *tmp, SptFind *w, const char **why)
{
    unsigned e[SPT_ENTRIES], crc[SPT_ENTRIES], n, i, k, en = 0;
    if ((*why = SptHead(f, size, roomSize)) != NULL) return SPT_BAD;
    n = SptRecs(f);
    for (i = 0; i < n; ++i) {
        unsigned at, len;
        SptRec r;
        SptWall m;
        SptRecAt(f, i, &r);
        if (!SptEntry(room, roomSize, r.entry, &at, &len) || SptU(room + at) != SPT_MAGIC) return *why = "a part the room file has not", SPT_BAD;
        for (k = 0; k < en && e[k] != r.entry; ++k) {}
        if (k == en) {
            if (en == SPT_ENTRIES) return *why = "too many parts of the room file", SPT_BAD;
            if (disk) crc[en] = SptCrc(disk + at, len);
            else memcpy(tmp, room + at, len), SptClear(tmp, len), crc[en] = SptCrc(tmp, len);
            e[en++] = r.entry;
        }
        if (crc[k] != r.crc) return *why = "made for another room file (its sum is another one)", SPT_BADCRC;
        if (!SptWallOf(room + at, len, r.list, r.mesh, &m)) return *why = "a mesh the room has not", SPT_BAD;
        if (disk) {
            SptWall d;
            int j;
            if (!SptWallOf(disk + at, len, r.list, r.mesh, &d) || memcmp(&d, &m, sizeof d) || memcmp(disk + at + d.idx, room + at + m.idx, 2 * (size_t)m.ni)) return *why = "the room in memory is another one than on the disk", SPT_BAD;
            for (j = 0; j < m.nv; ++j) if (memcmp(disk + at + d.vtx + 24 * j, room + at + m.vtx + 24 * j, 12)) return *why = "the room in memory is another one than on the disk", SPT_BAD;
        }
        if ((*why = SptTris(w, room + at, &m, SptCorner(f, &r), (int)r.n)) != NULL) return SPT_BAD;
    }
    return SPT_OK;
}
// ---------------------------------------------------------------- our part
static unsigned SptRoom(int corners) { return SPT_DATA + 36u * (unsigned)corners + 2u * 6u * (unsigned)(corners / 3) + 16u; }  // bytes SptBuild may need
static void SptPut(unsigned char *p, unsigned v) { memcpy(p, &v, 4); }
static void SptIx(unsigned char *o, int *n, int v) { o[2 * *n] = (unsigned char)v, o[2 * *n + 1] = (unsigned char)(v >> 8), ++*n; }
// One record (SptCheck and then SptTris went over it: w->at stands) as a part in the game's own form. Returns its bytes.
// The drawers draw a strip. Each triangle begins at a place of the same parity as in the wall's strip, with the same corner first: the device gets the very
// numbers it got for the wall, so the depth is the wall's to the bit, and the turning too. Between two triangles two or three corners are doubled.
static unsigned SptBuild(const unsigned char *b, const SptWall *m, const unsigned char *cor, int n, const SptFind *w, unsigned char *o)
{
    unsigned char *const r = o + SPT_MESH, *const v = o + SPT_DATA, *const nv = v + 24 * n, *const ix = nv + (m->nrm ? 12 * n : 0);
    int i, k, j, ni = 0, last = 0;
    memset(o, 0, SPT_DATA);
    memcpy(o + 0x18, b + m->part + 0x18, 4);  // the matrix number, the cull flag; next, texture and palette stay 0
    SptPut(o + 4, SPT_REGS), SptPut(o + 8, SPT_MESH);
    if (m->box) SptPut(o + 0x14, 0x20), memcpy(o + 0x20, b + m->box, 32);
    memcpy(o + SPT_REGS, b + m->regs, 0x40);
    memcpy(r, b + m->res, 0x80);
    SptPut(r + 0x1C, 0), SptPut(r + 0x44, 0), SptPut(r + 0x64, 0);
    SptPut(r + 0x24, (unsigned)n), SptPut(r + 0x78, SPT_DATA - SPT_MESH - 0x28);
    SptPut(r + 0x7C, m->nrm ? SPT_DATA - SPT_MESH - 0x48 + 24u * (unsigned)n : 0), SptPut(r + 0x74, (unsigned)(ix - r));
    for (i = 0; i < n; ++i) {
        const unsigned c = SptU(cor + SPT_COR * i);
        memcpy(v + 24 * i, b + m->vtx + 24 * c, 16), memcpy(v + 24 * i + 16, cor + SPT_COR * i + 4, 8);
        if (m->nrm) memcpy(nv + 12 * i, b + m->nrm + 12 * c, 12);
    }
    for (i = 0; i < n / 3; ++i) {
        const int at = w->at[i], odd = at & 1;
        int t[3] = { 3 * i, 3 * i + 1, 3 * i + 2 };
        for (k = 0; k < 3; ++k) for (j = 0; j < 3; ++j) if (SptU(cor + SPT_COR * (3 * i + j)) == SptW(b + m->idx + 2 * (at + k))) t[k] = 3 * i + j;
        if (ni) SptIx(ix, &ni, last), SptIx(ix, &ni, t[0]);
        if ((ni & 1) != odd) SptIx(ix, &ni, t[0]);
        for (k = 0; k < 3; ++k) SptIx(ix, &ni, t[k]);
        last = t[2];
    }
    SptPut(r + 0x20, (unsigned)ni);
    return (unsigned)(ix - o) + 2u * (unsigned)ni;
}
#endif
