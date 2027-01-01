// v3.68 B (CU368): pure rules of the user content layer SH4Refined\custom\ (custom.inc, wideart.inc, texpack.inc,
// font.inc). Native test: test\custom_sim_test.c (test\build_custom_test.cmd). No game, no Windows headers.
//
// The user (2026-12-02): "Allow users to easily add their own content to our mod. Ex. A user named Perfect End Strange
// wants to add their custom art to one of the game's menus (A memo). Their custom additions will always take priority
// over our stock mod so they survive updates seamlessly." Design: staging\v368\USER_CONTENT_DESIGN.md (section 3).
//
// The folder (read only: the dll never writes, moves or deletes anything in it):
//   SH4Refined\custom\
//     load_order.txt                optional: pack folder names, the top line wins; "-Name" = off; "#" = a note
//     widescreen\ textures\ fonts\  your own loose files: the TOP layer
//     <any other folder>\           a pack: the same kind folders inside, plus an optional pack.txt
//     _<name>\                      a folder starting with "_" is off
// Layers, top first: the loose files, the packs in load_order.txt order, the other packs A..Z; then the stock mod
// (SH4Refined\widescreen\, [Textures] Folder, SH4Refined\fonts\ and fonts\), then the game. Per key (per file), never
// per pack as a whole: a bad file falls through to the next layer.
#ifndef CUSTOM_SIM_H
#define CUSTOM_SIM_H
#include "texpack_core.h"  // TpKey, TpHexKey, TpDds, TpDdsParse, TP_FMT_*
#include <stdio.h>
#include <stdlib.h>  // v3.68 FIX1: realloc / free (CuLiveSet)

#define CU_LAYER_MAX 32                // layers (the loose files + 31 packs); the rest of the packs are not read (logged)
#define CU_PACKS_MAX (CU_LAYER_MAX - 1)  // v3.117.0 PACKS: mods on at once ([Content] Packs)
#define CU_NAME_MAX 65                 // a pack folder name: 64 UTF-8 bytes + the terminator (v3.72 UN372: was 64; longer: not read, logged)
#define CU_ORDER_MAX 64                // load_order.txt lines used
#define CU_FILE_BYTES (32u << 20)      // a custom file at most (32 MB)
#define CU_SCALE_MAX 2                 // custom Wide Art: 1x or 2x
#define CU_WIDE_W_MAX 4096u            // a custom Wide Art file's width at most (the texture: the next power of two)
#define CU_MAXMB_DEF 256               // [Custom] MaxMB: the custom textures alive / made at most (MB)
// v3.68 FIX1 (CU368-003): no cap on one key's files any more (was CU_CAND_MAX 8): every file of a key is a fallback, so the
// next usable layer is always reached (CuCand, CuKeySig, texpack.inc TpCuNext walk the whole run).

enum { CU_KIND_NONE = -1, CU_KIND_WIDE, CU_KIND_TEX, CU_KIND_FONT, CU_KIND_PRESETS, CU_KIND_PREVIEW, CU_KIND_CHEATS /* v3.115.0 X1: a reserved name only, nothing in it is read */, CU_KIND_SPOTS /* v4.1.0: read by spots.inc, never a pack */, CU_KINDS };
static const char *const kCuKindDir[CU_KINDS] = { "widescreen", "textures", "fonts", "presets", "preview", "cheats", "spots" };

static int CuLower(int c) { return c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c; }
static int CuStrICmp(const char *a, const char *b)  // case-insensitive (ASCII) compare, as _stricmp
{
    for (;; ++a, ++b) {
        const int x = CuLower((unsigned char)*a), y = CuLower((unsigned char)*b);
        if (x != y) return x < y ? -1 : 1;
        if (!x) return 0;
    }
}

// The kind a folder name reserves (widescreen / textures / fonts / presets / preview / cheats / spots), else CU_KIND_NONE (a pack).
static int CuKindOf(const char *folder)
{
    int k;
    for (k = 0; k < CU_KINDS; ++k)
        if (!CuStrICmp(folder, kCuKindDir[k])) return k;
    return CU_KIND_NONE;
}

// ---------------------------------------------------------------- load_order.txt
typedef struct {
    char name[CU_ORDER_MAX][CU_NAME_MAX];
    int off[CU_ORDER_MAX];  // "-Name": the pack is off
    int n;
} CuOrder;

// One line: spaces / tabs trimmed at both ends, a line end dropped. Returns the trimmed length.
static size_t CuTrim(const char *s, size_t n, const char **out)
{
    while (n && (*s == ' ' || *s == '\t')) ++s, --n;
    while (n && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r' || s[n - 1] == '\n')) --n;
    *out = s;
    return n;
}

// Parses the whole text of load_order.txt (a UTF-8 BOM skipped). Blank lines and "#" notes skipped; a name listed twice:
// the first line counts. Returns the lines refused (too long, past CU_ORDER_MAX).
static int CuOrderParse(const char *text, CuOrder *o)
{
    const char *s = text, *e, *t;
    int refused = 0, i, off;
    size_t n;
    memset(o, 0, sizeof *o);
    if (!s) return 0;
    if ((unsigned char)s[0] == 0xEF && (unsigned char)s[1] == 0xBB && (unsigned char)s[2] == 0xBF) s += 3;
    for (; *s; s = *e ? e + 1 : e) {
        for (e = s; *e && *e != '\n'; ++e) {}
        n = CuTrim(s, (size_t)(e - s), &t);
        if (!n || *t == '#') continue;
        off = *t == '-';
        if (off) {
            ++t, --n;
            n = CuTrim(t, n, &t);
            if (!n) continue;
        }
        if (n >= CU_NAME_MAX || o->n >= CU_ORDER_MAX) {
            ++refused;
            continue;
        }
        {
            char nm[CU_NAME_MAX];
            memcpy(nm, t, n);
            nm[n] = 0;
            for (i = 0; i < o->n && CuStrICmp(o->name[i], nm); ++i) {}
            if (i < o->n) continue;  // listed twice: the first line counts
            strcpy_s(o->name[o->n], CU_NAME_MAX, nm);
            o->off[o->n++] = off;
        }
    }
    return refused;
}

// ---------------------------------------------------------------- the packs' order
enum { CU_PACK_USED, CU_PACK_UNDERSCORE, CU_PACK_OFF, CU_PACK_KIND, CU_PACK_TOOMANY };
// names: the sub-folders of custom\ (n of them, any order). out: the packs' indices in priority order (top first);
// why[i]: CU_PACK_* for each folder. Packs in load_order.txt (not off) first, in its order; the others A..Z (case
// ignored). At most maxOut packs (the rest CU_PACK_TOOMANY). Returns the count in out.
static int CuOrderPacks(char (*names)[CU_NAME_MAX], int n, const CuOrder *o, int *out, int maxOut, int *why)
{
    int i, j, k = 0, cand[256], nc = 0;
    for (i = 0; i < n; ++i) {
        why[i] = names[i][0] == '_' ? CU_PACK_UNDERSCORE : CuKindOf(names[i]) != CU_KIND_NONE ? CU_PACK_KIND : CU_PACK_USED;
        if (why[i] == CU_PACK_USED && o)
            for (j = 0; j < o->n; ++j)
                if (o->off[j] && !CuStrICmp(o->name[j], names[i])) why[i] = CU_PACK_OFF;
    }
    if (o)  // the listed ones, in the file's order
        for (j = 0; j < o->n; ++j) {
            if (o->off[j]) continue;
            for (i = 0; i < n; ++i)
                if (why[i] == CU_PACK_USED && !CuStrICmp(o->name[j], names[i])) {
                    if (k < maxOut) out[k++] = i, why[i] = -1;  // (-1: placed; set back to CU_PACK_USED below)
                    else why[i] = CU_PACK_TOOMANY;
                    break;
                }
        }
    for (i = 0; i < n && nc < 256; ++i)
        if (why[i] == CU_PACK_USED) cand[nc++] = i;
    for (i = 1; i < nc; ++i)  // A..Z (insertion sort: a handful of packs)
        for (j = i; j > 0 && CuStrICmp(names[cand[j - 1]], names[cand[j]]) > 0; --j) {
            const int t = cand[j];
            cand[j] = cand[j - 1];
            cand[j - 1] = t;
        }
    for (i = 0; i < nc; ++i) {
        if (k < maxOut) out[k++] = cand[i];
        else why[cand[i]] = CU_PACK_TOOMANY;
    }
    for (i = 0; i < n; ++i)
        if (why[i] == -1) why[i] = CU_PACK_USED;
    return k;
}

// ---------------------------------------------------------------- pack.txt (optional, logged)
typedef struct { char name[CU_NAME_MAX], author[CU_NAME_MAX], version[24], url[128], desc[128]; } CuPackInfo;
static void CuPackTxtParse(const char *text, CuPackInfo *p)
{
    static const char *const keys[5] = { "name", "author", "version", "url", "description" };
    const char *s = text, *e, *t;
    size_t n;
    memset(p, 0, sizeof *p);
    if (!s) return;
    if ((unsigned char)s[0] == 0xEF && (unsigned char)s[1] == 0xBB && (unsigned char)s[2] == 0xBF) s += 3;
    for (; *s; s = *e ? e + 1 : e) {
        int k;
        for (e = s; *e && *e != '\n'; ++e) {}
        n = CuTrim(s, (size_t)(e - s), &t);
        if (!n || *t == '#') continue;
        for (k = 0; k < 5; ++k) {
            const size_t kl = strlen(keys[k]);
            char *dst;
            size_t cap, i, vn, at = kl;
            const char *v;
            if (n <= kl) continue;
            while (at < n && (t[at] == ' ' || t[at] == '\t')) ++at;  // "name = x" or "name: x"
            if (at >= n || (t[at] != '=' && t[at] != ':')) continue;
            {
                char kb[16];
                memcpy(kb, t, kl);
                kb[kl] = 0;
                if (CuStrICmp(kb, keys[k])) continue;
            }
            vn = CuTrim(t + at + 1, n - at - 1, &v);
            dst = k == 0 ? p->name : k == 1 ? p->author : k == 2 ? p->version : k == 3 ? p->url : p->desc;
            cap = k == 0 || k == 1 ? sizeof p->name : k == 2 ? sizeof p->version : sizeof p->url;
            if (vn >= cap) {  // v3.72 UN372: never cut a UTF-8 sequence (v[vn] = the first byte left out)
                vn = cap - 1;
                while (vn && ((unsigned char)v[vn] & 0xC0) == 0x80) --vn;
            }
            for (i = 0; i < vn; ++i) dst[i] = (v[i] == '\t' || (unsigned char)v[i] < 32) ? ' ' : v[i];
            dst[vn] = 0;
            break;
        }
    }
}

// ---------------------------------------------------------------- file names
// A file of a key folder: <16 hex digits>[free text].<ext>, or <stock name>.<ext> (the shipped name table).
// 1 = *key from the name; 0 = not a key name (*stem = the name without the extension: the caller looks it up in the
// name table); -1 = another extension (ignored).
static int CuKeyOfName(const char *fname, const char *ext, TpKey *key, char *stem, size_t stemN)
{
    const size_t n = strlen(fname), el = strlen(ext);
    size_t sl;
    *key = 0;
    if (stemN) stem[0] = 0;
    if (n <= el || CuStrICmp(fname + n - el, ext)) return -1;
    sl = n - el;
    if (sl >= 16 && TpHexKey(fname, key)) {
        const char c = fname[16];
        const int hex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
        if (sl == 16 || !hex) return 1;
        *key = 0;
    }
    if (stemN) {
        if (sl >= stemN) sl = stemN - 1;
        memcpy(stem, fname, sl);
        stem[sl] = 0;
    }
    return 0;
}

// The key of a stock name (case ignored) in a table of n names; 1 = found.
static int CuNameKey(char (*names)[24], const TpKey *keys, int n, const char *stem, TpKey *key)
{
    int i;
    for (i = 0; i < n; ++i)
        if (names[i][0] && !CuStrICmp(names[i], stem)) {
            *key = keys[i];
            return 1;
        }
    return 0;
}

// ---------------------------------------------------------------- the order of one key's files
// Every file found: its key, its layer (0 = the top) and its place A..Z in that layer's folder (rank). CuResolveSort
// puts them in lookup order (key, then layer, then rank): a key's files are then one run, the first is the one used,
// the rest are its fallbacks. CuRunInfo says, for the run at e[i], how many files, whether one layer holds two
// (the first A..Z is used, the other logged) and whether more than one layer has it (a conflict, logged once).
typedef struct { TpKey key; int layer, rank, file; } CuEnt;
static int CuEntCmp(const CuEnt *a, const CuEnt *b)
{
    if (a->key != b->key) return a->key < b->key ? -1 : 1;
    if (a->layer != b->layer) return a->layer < b->layer ? -1 : 1;
    return a->rank < b->rank ? -1 : a->rank > b->rank;
}
static void CuResolveSort(CuEnt *e, int n)  // a shell sort (no CRT qsort: the test and the dll share it)
{
    int gap, i, j;
    for (gap = n / 2; gap > 0; gap /= 2)
        for (i = gap; i < n; ++i) {
            const CuEnt t = e[i];
            for (j = i; j >= gap && CuEntCmp(&e[j - gap], &t) > 0; j -= gap) e[j] = e[j - gap];
            e[j] = t;
        }
}
// The run of key e[i].key starting at i (sorted): *count files, *sameLayer = a layer holding two or more, *layers = the
// layers that have it. Returns the index after the run.
static int CuRunInfo(const CuEnt *e, int n, int i, int *count, int *sameLayer, int *layers)
{
    int j = i;
    *sameLayer = 0;
    *layers = 0;
    for (; j < n && e[j].key == e[i].key; ++j) {
        if (j == i || e[j].layer != e[j - 1].layer) ++*layers;
        else *sameLayer = 1;
    }
    *count = j - i;
    return j;
}
// The first index of key k in the sorted entries (binary search), -1 = none.
static int CuFind(const CuEnt *e, int n, TpKey k)
{
    int lo = 0, hi = n;
    while (lo < hi) {
        const int mid = (lo + hi) / 2;
        if (e[mid].key < k) lo = mid + 1;
        else hi = mid;
    }
    return lo < n && e[lo].key == k ? lo : -1;
}

// ---------------------------------------------------------------- the re-read (Options exit): what changed
// A file's identity (path, case ignored; size; last-write time) and a key's: its files in lookup order. A re-read
// releases a key whose signature changed (a file edited, added, removed, or moved to another layer or place).
#define CU_SIG_BASE 2166136261u
static unsigned CuSigAdd(unsigned h, unsigned v) { return (h ^ v) * 16777619u; }
static unsigned CuFileSig(const char *path, unsigned size, unsigned tLo, unsigned tHi)
{
    unsigned h = CU_SIG_BASE;
    for (; *path; ++path) h = CuSigAdd(h, (unsigned)CuLower((unsigned char)*path));
    return CuSigAdd(CuSigAdd(CuSigAdd(h, size), tLo), tHi);
}
// The signature of key k's run in sorted entries (fileSig[e.file] per file); CU_SIG_BASE when it has none.
static unsigned CuKeySig(const CuEnt *e, int n, TpKey k, const unsigned *fileSig)
{
    unsigned h = CU_SIG_BASE;
    int i = n ? CuFind(e, n, k) : -1;
    for (; i >= 0 && i < n && e[i].key == k; ++i)  // v3.68 FIX1 (CU368-003): the whole run (was the first 8)
        h = CuSigAdd(CuSigAdd(h, (unsigned)e[i].layer), fileSig[e[i].file]);
    return h;
}

// ---------------------------------------------------------------- custom Wide Art: geometry and mode
enum { CU_MODE_NONE, CU_MODE_LOCKED, CU_MODE_FILL, CU_MODE_OWN };
static const char *const kCuModeName[4] = { "?", "locked (sides only, the centre is the original)",
                                             "fill (sides only, the game's centre pasted in)",
                                             "own centre (replaces the picture)" };
typedef struct { int scale, artW, x0, w, h; } CuGeom;  // artW, x0 in the original's texels; w, h the file's

// The geometry of a custom wide file of w x h for an original of origW x origH. NULL = fine.
// height = origH x s (s = 1 or 2), width = artW x s, the centre at x0 = (artW - origW) / 2 (no manifest needed).
static const char *CuGeomOf(unsigned w, unsigned h, unsigned origW, unsigned origH, CuGeom *g, char *why, size_t whyN)
{
    unsigned s;
    memset(g, 0, sizeof *g);
    if (!origW || !origH) return "the original's size is not known";
    if (h == origH) s = 1;
    else if (h == origH * 2) s = 2;
    else {
        snprintf(why, whyN, "size %ux%u: the height must be %u (the original's) or %u (2x)", w, h, origH, origH * 2);
        return why;
    }
    if (w % s) {
        snprintf(why, whyN, "size %ux%u: at 2x the width must be even", w, h);
        return why;
    }
    if (w > CU_WIDE_W_MAX) {
        snprintf(why, whyN, "size %ux%u: wider than %u", w, h, CU_WIDE_W_MAX);
        return why;
    }
    if (w / s <= origW) {
        snprintf(why, whyN, "size %ux%u: not wider than the original (%u at %ux): a 4:3 picture goes in textures\\", w, h,
                 origW * s, s);
        return why;
    }
    g->scale = (int)s;
    g->artW = (int)(w / s);
    g->x0 = (int)((w / s - origW) / 2);
    g->w = (int)w;
    g->h = (int)h;
    return NULL;
}

// The mode of a custom wide file by its centre (px: level 0, BGRA rows pitch bytes apart; orig: the original decoded,
// BGRA, origW x origH, or NULL when not known): FILL = every centre texel has alpha 0; LOCKED = 1x and the centre is
// the original byte for byte; OWN = anything else.
static int CuWideMode(const unsigned char *px, size_t pitch, const CuGeom *g, const unsigned char *orig, unsigned origW,
                      unsigned origH)
{
    const unsigned s = (unsigned)g->scale, cx = (unsigned)g->x0 * s, cw = origW * s;
    unsigned x, y, zero = 1;
    for (y = 0; y < (unsigned)g->h && zero; ++y)
        for (x = cx; x < cx + cw; ++x)
            if (px[(size_t)y * pitch + (size_t)x * 4 + 3]) {
                zero = 0;
                break;
            }
    if (zero) return CU_MODE_FILL;
    if (s == 1 && orig && (unsigned)g->h == origH) {
        for (y = 0; y < origH; ++y)
            if (memcmp(px + (size_t)y * pitch + (size_t)cx * 4, orig + (size_t)y * origW * 4, (size_t)origW * 4)) break;
        if (y == origH) return CU_MODE_LOCKED;
    }
    return CU_MODE_OWN;
}

// FILL: the original (BGRA origW x origH) pasted into the centre (2x: each texel 2 x 2).
static void CuFillCentre(unsigned char *px, size_t pitch, const CuGeom *g, const unsigned char *orig, unsigned origW,
                         unsigned origH)
{
    const unsigned s = (unsigned)g->scale, cx = (unsigned)g->x0 * s;
    unsigned x, y;
    for (y = 0; y < origH * s && y < (unsigned)g->h; ++y) {
        const unsigned char *src = orig + (size_t)(y / s) * origW * 4;
        unsigned char *dst = px + (size_t)y * pitch + (size_t)cx * 4;
        if (s == 1) memcpy(dst, src, (size_t)origW * 4);
        else
            for (x = 0; x < origW * s; ++x) memcpy(dst + (size_t)x * 4, src + (size_t)(x / s) * 4, 4);
    }
}

// OWN at 4:3: the centre columns (origW x s by origH x s) copied out as the picture's own texture (dst: tight rows).
static void CuCropCentre(unsigned char *dst, const unsigned char *px, size_t pitch, const CuGeom *g, unsigned origW)
{
    const unsigned s = (unsigned)g->scale, cx = (unsigned)g->x0 * s, cw = origW * s;
    unsigned y;
    for (y = 0; y < (unsigned)g->h; ++y) memcpy(dst + (size_t)y * cw * 4, px + (size_t)y * pitch + (size_t)cx * 4, (size_t)cw * 4);
}

// ---------------------------------------------------------------- editors: R8G8B8A8 files
// Some editors save RGBA (DXGI R8G8B8A8, or legacy masks R 0xFF, G 0xFF00, B 0xFF0000). The header is rewritten as
// B8G8R8A8 and every pixel's R and B swapped, in place (the buffer is ours). 1 = converted; 0 = not such a file.
static int CuDdsSwizzle(unsigned char *d, size_t n)
{
    unsigned at = 128, i;
    if (n < 128 || memcmp(d, "DDS ", 4) || TpRd32(d + 4) != 124) return 0;
    if ((TpRd32(d + 80) & 0x4) && TpRd32(d + 84) == 0x30315844u) {  // DX10
        const unsigned dxgi = n >= 148 ? TpRd32(d + 128) : 0;
        if (dxgi != 28 && dxgi != 29) return 0;
        d[128] = dxgi == 28 ? 87 : 91;  // B8G8R8A8_UNORM / _SRGB
        d[129] = d[130] = d[131] = 0;
        at = 148;
    } else if ((TpRd32(d + 80) & 0x40) && TpRd32(d + 88) == 32 && TpRd32(d + 92) == 0xFFu && TpRd32(d + 96) == 0xFF00u &&
               TpRd32(d + 100) == 0xFF0000u) {
        d[92] = 0, d[93] = 0, d[94] = 0xFF, d[95] = 0;  // R mask 0xFF0000
        d[100] = 0xFF, d[101] = 0, d[102] = 0, d[103] = 0;  // B mask 0xFF
    } else
        return 0;
    for (i = at; i + 4 <= n; i += 4) {
        const unsigned char t = d[i];
        d[i] = d[i + 2];
        d[i + 2] = t;
    }
    return 1;
}

// ---------------------------------------------------------------- limits
// 1 = add more bytes fits under maxMB (MB) with used already counted.
static int CuBudgetOk(unsigned long long used, unsigned long long add, int maxMB)
{
    const unsigned long long cap = (unsigned long long)(maxMB > 0 ? maxMB : CU_MAXMB_DEF) << 20;
    return add <= cap && used <= cap - add;
}
static int CuMaxMBClamp(int v) { return v < 16 ? 16 : v > 1024 ? 1024 : v; }

// ---------------------------------------------------------------- v3.68 FIX1 (CU368-001 / audit D1): bank textures ALIVE
// [Custom] MaxMB counts the bank textures made from custom\ while they are alive (was: every file ever used, zeroed at a
// re-read). The set holds each texture Refined made (its pointer, the record slot the game keeps it in, the game's list,
// its size, its bytes). A sweep asks `alive` for each entry and drops the ones the game has released (texpack.inc
// TpCuAlive reads the game's own texture list and the record's slot, never the texture object); a texture made at the
// address of an entry is a new object (the old one was released): the entry goes (CuLiveForget, CuLiveAdd).
typedef struct { void *tex; void **pp; unsigned map, w, h; unsigned long long bytes; } CuLiveTex;
typedef struct { CuLiveTex *e; int n, cap; unsigned long long bytes; } CuLiveSet;
typedef int (*CuAliveFn)(const CuLiveTex *t);  // 1 = the game still holds it
#ifndef CU_REALLOC
#define CU_REALLOC realloc  // (a test swaps in an allocator that fails: CU368-CAP-001)
#endif
// v3.68 FIX2 (CU368-CAP-001): 1 = one more entry fits (the set grown now when full). Asked BEFORE a bank texture is made
// (custom.inc CuBudgetTake): a texture is never made that the set could not track, so a live texture is never uncounted.
static int CuLiveRoom(CuLiveSet *s)
{
    if (s->n < s->cap) return 1;
    {
        const int nc = s->cap ? s->cap * 2 : 64;
        CuLiveTex *p = (CuLiveTex *)CU_REALLOC(s->e, (size_t)nc * sizeof *p);
        if (!p) return 0;
        s->e = p;
        s->cap = nc;
    }
    return 1;
}

// t's entry dropped when there is one (*gone: its bytes). Returns 1 when one was there.
static int CuLiveDrop(CuLiveSet *s, const void *tex, unsigned long long *gone)
{
    int i;
    for (i = 0; i < s->n; ++i)
        if (s->e[i].tex == tex) {
            *gone += s->e[i].bytes;
            s->bytes -= s->e[i].bytes;
            s->e[i] = s->e[--s->n];
            return 1;
        }
    return 0;
}
// A texture just made: tracked. An entry of the same pointer is an older texture released (its address reused): it goes,
// its bytes in *gone. 1 = tracked; 0 = no memory (the caller keeps t's bytes COUNTED: a live untracked texture is never uncounted, CU368-CAP-001).
static int CuLiveAdd(CuLiveSet *s, const CuLiveTex *t, unsigned long long *gone)
{
    *gone = 0;
    if (!t->tex) return 0;
    CuLiveDrop(s, t->tex, gone);
    if (!CuLiveRoom(s)) return 0;
    s->e[s->n++] = *t;
    s->bytes += t->bytes;
    return 1;
}
// A texture made at address tex (by the game or Refined): an entry of that address is gone. Returns its bytes (0: none).
static unsigned long long CuLiveForget(CuLiveSet *s, const void *tex)
{
    unsigned long long gone = 0;
    if (tex) CuLiveDrop(s, tex, &gone);
    return gone;
}
// Every entry the game no longer holds is dropped. Returns the bytes freed.
static unsigned long long CuLiveSweep(CuLiveSet *s, CuAliveFn alive)
{
    unsigned long long gone = 0;
    int i;
    if (!alive) return 0;
    for (i = 0; i < s->n;)
        if (!alive(&s->e[i])) {
            gone += s->e[i].bytes;
            s->bytes -= s->e[i].bytes;
            s->e[i] = s->e[--s->n];
        } else
            ++i;
    return gone;
}
static void CuLiveFree(CuLiveSet *s)
{
    free(s->e);
    memset(s, 0, sizeof *s);
}

// ---------------------------------------------------------------- v3.68 FIX1 (audit D2): a file's refusals, per use
// A custom Wide Art file has two uses: the wide picture (wideart.inc) and the 4:3 crop of its own centre (texpack.inc);
// a textures\ file one (the bank texture). A PERMANENT refusal is per use; one about the file itself (its header, size,
// format or geometry) holds for both (CU_BAD_FILE). A TRANSIENT one (the MaxMB budget, out of memory, CreateTexture, a
// read that failed) is no refusal: the next layer is used this time and the file is tried again at the next load.
enum { CU_BAD_WIDE = 1, CU_BAD_BANK = 2, CU_BAD_FILE = CU_BAD_WIDE | CU_BAD_BANK };
// 1 = the refusal (bits) adds a use not refused yet (so it is logged once per use).
static int CuBadAdds(unsigned have, unsigned bits) { return (bits & ~have & CU_BAD_FILE) != 0; }

// ---------------------------------------------------------------- [Custom] Dump: the template
// The width of the paint template of an original origW wide: the stock art's width when it has one, else the stock
// shape (1366 for 512: every shape up to 32:9), the sides equal.
static unsigned CuTemplateW(unsigned origW, unsigned stockArtW)
{
    unsigned w;
    if (stockArtW > origW) return stockArtW;
    w = (origW * 1366u + 256u) / 512u;
    if ((w - origW) & 1) ++w;
    return w;
}
// The template: transparent sides, the original (BGRA origW x h) in the middle. dst: w x h, tight rows.
static void CuTemplate(unsigned char *dst, unsigned w, const unsigned char *orig, unsigned origW, unsigned h)
{
    const unsigned x0 = (w - origW) / 2;
    unsigned y;
    memset(dst, 0, (size_t)w * h * 4);
    for (y = 0; y < h; ++y) memcpy(dst + ((size_t)y * w + x0) * 4, orig + (size_t)y * origW * 4, (size_t)origW * 4);
}
// A dump file's name: "<key> <name> <what>.dds" (the name only letters, digits, "_" and "-"; none: "<key> <what>.dds").
static void CuDumpName(char *out, size_t cap, TpKey key, const char *name, const char *what)
{
    char nm[32];
    size_t i, k = 0;
    for (i = 0; name && name[i] && k < sizeof nm - 1; ++i) {
        const char c = name[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-') nm[k++] = c;
    }
    nm[k] = 0;
    if (k) snprintf(out, cap, "%016llx %s %s.dds", (unsigned long long)key, nm, what);
    else snprintf(out, cap, "%016llx %s.dds", (unsigned long long)key, what);
}
#define CU_DUMP_HEAD "key\tname\twhere\tw\th\tformat\tstock_wide\ttemplate_w\tstage\troom\ttime\n"

#endif
