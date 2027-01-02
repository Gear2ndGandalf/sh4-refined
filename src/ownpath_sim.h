// v3.76 L1: the path table of "layout 2" (staging\v376\LAYOUT2_SPEC.md sections 2 and 4). One row per item: its NEW place
// (where the dll writes) and its OLD places in read order. Pure C, no Windows calls: test\ownpath_test.c includes this file;
// ownfolder.inc wraps it (OwnFind) with g_dir, g_own and a real existence test.
// Each place is a root ('S' = the own folder <game>\SH4Refined\, 'G' = the game folder) and a path relative to it; "" = the root
// itself. dir and own both end with a backslash (g_dir, g_own). In the ROOT layout (own == dir: the own folder could not be made)
// every 'S' place resolves under dir, so an old place that comes out as the same path as an earlier one is skipped by OwnPathFind
// (never asked twice, never reported twice).
#ifndef OWNPATH_SIM_H
#define OWNPATH_SIM_H
#include <string.h>
#include <stddef.h>

enum {  // the items of layout 2 (LAYOUT2_SPEC.md section 2)
    OWNP_LOG,            // file  SH4Refined.log          (new logs\, then S\, then G\: the log's own fallbacks)
    OWNP_PREVLOG,        // file  SH4Refined.prev.log
    OWNP_START,          // file  winmm_start.txt
    OWNP_MUTED,          // file  SH4Refined.muted
    OWNP_RETIRED,        // dir   logs\retired            (new only: quarantined / converted ini copies, presets)
    OWNP_FONTS,          // dir   data\fonts, then fonts, then <game>\fonts
    OWNP_WIDE,           // dir   data\widescreen, then widescreen
    OWNP_DGV,            // dir   data\dgVoodoo, then dgVoodoo, then <game>\dgVoodoo_variants
    OWNP_PREVIEW_STOCK,  // dir   data\preview, then preview, then <game>
    OWNP_PREVIEW_MINE,   // dir   custom\preview, then preview, then <game>
    OWNP_TS,             // dir   Tools\Texture Studio, then Texture Studio
    OWNP_CUSTOM_DUMP,    // dir   logs\custom_dump   (old: custom_dump)
    OWNP_WIDE_DUMP,      // dir   logs\widescreen_dump (old: widescreen_dump)
    OWNP_DIAG,           // dir   logs\diag (old: diag)
    OWNP_PRESETS_UNDO,   // file  data\presets_undo.ini (old: presets_undo.ini; v3.76 L3: ALIVE, the pack start-sync reads and writes it)
    OWNP_HDPICS,         // dir   data\hdpics (v4.8.0 HDPIC; new place only)
    OWNP_N
};
typedef struct { char root; const char *rel; } OwnPlace;
typedef struct { int isDir; OwnPlace place[4]; } OwnItem;  // place[0] = new; then the old places in read order; rel == NULL ends

static const OwnItem kOwnItems[OWNP_N] = {
    /* LOG          */ { 0, { { 'S', "logs\\SH4Refined.log" }, { 'S', "SH4Refined.log" }, { 'G', "SH4Refined.log" }, { 0, NULL } } },
    /* PREVLOG      */ { 0, { { 'S', "logs\\SH4Refined.prev.log" }, { 'S', "SH4Refined.prev.log" }, { 'G', "SH4Refined.prev.log" }, { 0, NULL } } },
    /* START        */ { 0, { { 'S', "logs\\winmm_start.txt" }, { 'S', "winmm_start.txt" }, { 0, NULL }, { 0, NULL } } },
    /* MUTED        */ { 0, { { 'S', "data\\SH4Refined.muted" }, { 'S', "SH4Refined.muted" }, { 'G', "SH4Refined.muted" }, { 0, NULL } } },
    /* RETIRED      */ { 1, { { 'S', "logs\\retired" }, { 0, NULL }, { 0, NULL }, { 0, NULL } } },
    /* FONTS        */ { 1, { { 'S', "data\\fonts" }, { 'S', "fonts" }, { 'G', "fonts" }, { 0, NULL } } },
    /* WIDE         */ { 1, { { 'S', "data\\widescreen" }, { 'S', "widescreen" }, { 0, NULL }, { 0, NULL } } },
    /* DGV          */ { 1, { { 'S', "data\\dgVoodoo" }, { 'S', "dgVoodoo" }, { 'G', "dgVoodoo_variants" }, { 0, NULL } } },
    /* PREVIEW_STOCK*/ { 1, { { 'S', "data\\preview" }, { 'S', "preview" }, { 'G', "" }, { 0, NULL } } },
    /* PREVIEW_MINE */ { 1, { { 'S', "custom\\preview" }, { 'S', "preview" }, { 'G', "" }, { 0, NULL } } },
    /* TS           */ { 1, { { 'S', "Tools\\Texture Studio" }, { 'S', "Texture Studio" }, { 0, NULL }, { 0, NULL } } },
    /* CUSTOM_DUMP  */ { 1, { { 'S', "logs\\custom_dump" }, { 'S', "custom_dump" }, { 0, NULL }, { 0, NULL } } },
    /* WIDE_DUMP    */ { 1, { { 'S', "logs\\widescreen_dump" }, { 'S', "widescreen_dump" }, { 0, NULL }, { 0, NULL } } },
    /* DIAG         */ { 1, { { 'S', "logs\\diag" }, { 'S', "diag" }, { 0, NULL }, { 0, NULL } } },
    /* PRESETS_UNDO */ { 0, { { 'S', "data\\presets_undo.ini" }, { 'S', "presets_undo.ini" }, { 0, NULL }, { 0, NULL } } },
    /* HDPICS       */ { 1, { { 'S', "data\\hdpics" }, { 0, NULL }, { 0, NULL }, { 0, NULL } } },
};
// short names for the one "old layout files found" line
static const char *const kOwnNames[OWNP_N] = {
    "log", "previous log", "winmm_start.txt", "mute marker", "retired files", "fonts", "widescreen art", "dgVoodoo variants",
    "stock preview", "F7 pictures", "Texture Studio", "custom dump", "widescreen dump", "diag", "presets undo file", "HD pictures"
};

// Place k of an item (0 = new) built from dir / own, with leaf appended when the item is a folder and leaf is not NULL.
// 1 = there is such a place and it fits (out written); 0 = no such place or too small (out[0] = 0 when n > 0; never a byte past n).
static int OwnPathAtLeaf(int id, int k, const char *dir, const char *own, char *out, size_t n, const char *leaf)
{
    const OwnItem *it;
    const char *base, *rel;
    size_t lb, lr, ll = 0, need;
    int sep;
    if (n) out[0] = 0;
    if (id < 0 || id >= OWNP_N || k < 0 || k > 3 || !dir || !own || !out || !n) return 0;
    it = &kOwnItems[id];
    if (!it->place[k].rel) return 0;
    base = it->place[k].root == 'G' ? dir : own;
    rel = it->place[k].rel;
    lb = strlen(base), lr = strlen(rel);
    if (it->isDir && leaf && leaf[0]) ll = strlen(leaf);
    sep = ll && lr;  // "<place>\<leaf>"; the root itself ("") takes the leaf straight after its own backslash
    need = lb + lr + (sep ? 1 : 0) + ll + 1;
    if (need > n) return 0;
    memcpy(out, base, lb);
    memcpy(out + lb, rel, lr);
    if (sep) out[lb + lr] = '\\';
    if (ll) memcpy(out + lb + lr + (sep ? 1 : 0), leaf, ll);
    out[need - 1] = 0;
    return 1;
}
// place k of an item (0 = new): 1 = there is such a place and it fits
static int OwnPathAt(int id, int k, const char *dir, const char *own, char *out, size_t n)
{
    return OwnPathAtLeaf(id, k, dir, own, out, n, NULL);
}
// the NEW place of an item (where the dll writes): 1 = fits in out
static int OwnPathNew(int id, const char *dir, const char *own, char *out, size_t n)
{
    return OwnPathAtLeaf(id, 0, dir, own, out, n, NULL);
}
static int OwnPathSame(const char *a, const char *b)  // the same path (case-insensitive, '/' = '\')
{
    for (; *a && *b; ++a, ++b) {
        char x = *a == '/' ? '\\' : *a, y = *b == '/' ? '\\' : *b;
        if (x >= 'A' && x <= 'Z') x = (char)(x + 32);
        if (y >= 'A' && y <= 'Z') y = (char)(y + 32);
        if (x != y) return 0;
    }
    return !*a && !*b;
}
// The first place where the item exists according to exists() (a folder item: "<place>\<leaf>" when leaf is not NULL, else the
// place itself): returns its index (0 = new, 1.. = an old place) and fills out; -1 = nowhere (out = the NEW place, with the leaf;
// out[0] = 0 when even that does not fit). An old place that is the same path as an earlier one (root layout) is skipped.
static int OwnPathFind(int id, const char *leaf, const char *dir, const char *own, char *out, size_t n,
                       int (*exists)(const char *path))
{
    char seen[4][1040], p[1040];
    int k, j, ns = 0;
    for (k = 0; k < 4; ++k) {
        int dup = 0;
        if (!OwnPathAtLeaf(id, k, dir, own, p, sizeof p, leaf)) {
            if (id < 0 || id >= OWNP_N || !kOwnItems[id].place[k].rel) break;
            continue;  // (too long for the scratch buffer: not a place that can exist)
        }
        for (j = 0; j < ns; ++j)
            if (OwnPathSame(seen[j], p)) { dup = 1; break; }
        if (dup) continue;
        memcpy(seen[ns++], p, strlen(p) + 1);
        if (exists && exists(p)) {
            if (n) {
                if (strlen(p) + 1 > n) { out[0] = 0; return -1; }
                memcpy(out, p, strlen(p) + 1);
            }
            return k;
        }
    }
    if (n) OwnPathAtLeaf(id, 0, dir, own, out, n, leaf);
    return -1;
}
// v3.76 L2: place k of an item as a path RELATIVE to the game folder ('S' places start with ownRel, e.g. "SH4Refined\\"): the form
// renderer.inc keeps (its files are named "<dir>\<rel>\<file>"). 1 = there is such a place and it fits.
static int OwnPathRelAt(int id, int k, const char *ownRel, char *out, size_t n)
{
    const OwnItem *it;
    const char *pre;
    size_t lp, lr;
    if (n) out[0] = 0;
    if (id < 0 || id >= OWNP_N || k < 0 || k > 3 || !ownRel || !out || !n) return 0;
    it = &kOwnItems[id];
    if (!it->place[k].rel) return 0;
    pre = it->place[k].root == 'G' ? "" : ownRel;
    lp = strlen(pre), lr = strlen(it->place[k].rel);
    if (lp + lr + 1 > n) return 0;
    memcpy(out, pre, lp);
    memcpy(out + lp, it->place[k].rel, lr + 1);
    return 1;
}
// The place (relative form, see OwnPathRelAt) of a FOLDER item that holds `marker` (a file name inside it), tried new first through the
// old places; none holds it = the LAST place (today's old-name default, so a missing pack reads as "<old folder>\\<marker> missing").
// Returns the index chosen (0 = new). hasFile(relPath) asks about "<rel>\\<marker>".
static int OwnPathPickRel(int id, const char *marker, const char *ownRel, char *out, size_t n, int (*hasFile)(const char *rel))
{
    char rel[260], full[300];
    int k, last = -1;
    for (k = 0; k < 4 && OwnPathRelAt(id, k, ownRel, rel, sizeof rel); ++k) {
        size_t lr = strlen(rel);
        const size_t lm = strlen(marker);
        last = k;
        if (lr + lm + 2 > sizeof full) continue;
        memcpy(full, rel, lr);
        if (lr) full[lr++] = '\\';
        memcpy(full + lr, marker, lm + 1);
        if (hasFile(full)) return OwnPathRelAt(id, k, ownRel, out, n) ? k : -1;
    }
    if (last < 0) return -1;
    OwnPathRelAt(id, last, ownRel, out, n);
    return last;
}
#endif
