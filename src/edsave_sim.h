// v3.110.0 EDITOR E6: the pure rules of what the in-game editor saves (src\edsave.inc; test\edsave_test.c). No Windows calls, no
// globals of the mod. From a list of changes: pack.ini, places\1 places.patch.txt (places and turns only: v3.105.0 on reads it),
// places\2 more.patch.txt (the other kinds; only when there are some) and editor\changes.txt (the editor's own list, with its
// strict reader here). Also the folder name a typed name becomes. The patch lines, header and end line are places_sim.h's.
//
// editor\changes.txt ('\n' line ends, nothing behind the end line):
//   sh4edit 1                                       (the mark: only a folder whose file begins so is written into again)
//   exe <size> <mark, 16 hex>
//   file places1 <size> <fnv1a64>                   (what was written, to know an edit by hand)
//   file places2 <size> <fnv1a64>                   (only when written)
//   file packini <size> <fnv1a64>
//   file things <size> <fnv1a64>                    (v3.113.0: only with new things; then places\new.things.txt is written)
//   change <address, 8 hex> <len 1..4> <new> <old> <kind word> <plain words>     (in the caller's order)
//   end <number of the lines before it> <fnv1a64 of everything before it>
#ifndef EDSAVE_SIM_H
#define EDSAVE_SIM_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "places_sim.h"
#include "u8name_sim.h"
#include "ednew_sim.h"           // v3.113.0 new enemies and pickups

#define EDS_WHAT 48                  // bytes of the plain words, the terminator included
#define EDS_CHANGES_MAX 40000        // changes in one list
#define EDS_LIST_MAX (8u << 20)      // bytes of editor\changes.txt
#define EDS_JOIN_MAX 32              // bytes of one patch line at most (a lock row)
#define EDS_NAME_BYTES 64            // a folder name (CU_NAME_MAX - 1)

enum { EDS_PLACE, EDS_TURN, EDS_GONE, EDS_ITEM, EDS_STAT, EDS_LOCK, EDS_NEW, EDS_KINDS };  // PLACE, TURN: file 1; NEW (ednew_sim.h): the things file; the rest: file 2
static const char *const kEdsKind[EDS_KINDS] = { "place", "turn", "gone", "item", "stat", "lock", "new" };
static const char *const kEdsWords[EDS_KINDS] = { "moved", "turned", "taken away", "other item", "enemy number changed", "door lock changed", "added" };

typedef struct {
    unsigned va;
    unsigned char len, kind;          // len 1..4
    unsigned char now[4], old[4];
    char what[EDS_WHAT];              // plain words, "" = the kind's own
} EdsChange;

enum { EDS_OK, EDS_COUNT, EDS_BADCHANGE, EDS_TWICE, EDS_LINES, EDS_MEMORY, EDS_HEAD, EDS_EXE, EDS_CUT, EDS_FORM, EDS_SUM, EDS_BIG, EDS_BADNEW, EDS_N };
static const char *const kEdsWhy[EDS_N] = {
    "", "There are too many changes for one pack.", "One of the changes is not usable.", "Two changes are for the same place in the game.",
    "There are too many changes for one pack.", "There is not enough memory to save.", "The editor's list is not one of this editor.",
    "The editor's list was made for another game file.", "The editor's list is cut short.", "The editor's list is damaged.",
    "The editor's list is damaged.", "The editor's list is too large.", "The new things cannot be saved." };

// ---------------------------------------------------------------- texts
typedef struct { unsigned char *b; unsigned len, cap; int bad; } EdsText;
static void EdsPut(EdsText *t, const void *p, unsigned n)
{
    if (t->bad) return;
    if (t->len + n + 1u > t->cap) {
        unsigned cap = t->cap ? t->cap : 4096u;
        unsigned char *b;
        while (cap < t->len + n + 1u) cap *= 2u;
        b = (unsigned char *)realloc(t->b, cap);
        if (!b) { t->bad = 1; return; }
        t->b = b, t->cap = cap;
    }
    memcpy(t->b + t->len, p, n);
    t->len += n, t->b[t->len] = 0;
}
static void EdsStr(EdsText *t, const char *s) { EdsPut(t, s, (unsigned)strlen(s)); }
static void EdsHexBytes(EdsText *t, const unsigned char *p, int n)
{
    static const char d[] = "0123456789ABCDEF";
    int i;
    for (i = 0; i < n; ++i) {
        char two[2];
        two[0] = d[p[i] >> 4], two[1] = d[p[i] & 15];
        EdsPut(t, two, 2);
    }
}
static void EdsExeLine(EdsText *t, unsigned size, PlcU64 mark)
{
    char l[64];
    snprintf(l, sizeof l, "exe %u %016llX\n", size, mark);
    EdsStr(t, l);
}
static void EdsEnd(EdsText *t, unsigned lines)
{
    char l[64];
    if (t->bad) return;
    snprintf(l, sizeof l, "end %u %016llX\n", lines, PlcFnv(PLC_FNV0, t->b, t->len));
    EdsStr(t, l);
}

// in -> out: control characters and bytes that are no UTF-8 become a blank, blanks at both ends go, at most cap - 1 bytes,
// never half a character
static void EdsClean(const char *in, char *out, unsigned cap)
{
    const size_t n = in ? strlen(in) : 0;
    size_t i = 0;
    unsigned w = 0;
    while (i < n) {
        const unsigned char c = (unsigned char)in[i];
        unsigned k = c < 0x80 ? 1u : c >= 0xC2 && c <= 0xDF ? 2u : c >= 0xE0 && c <= 0xEF ? 3u : c >= 0xF0 && c <= 0xF4 ? 4u : 0u;
        if (!k || i + k > n || !U8Valid(in + i, k)) k = 0;
        if (w + (k ? k : 1u) >= cap) break;
        if (!k || c < 32 || c == 127) {
            if (w) out[w++] = ' ';
            i += k ? k : 1u;
        } else {
            if (c != ' ' || w) memcpy(out + w, in + i, k), w += k;
            i += k;
        }
    }
    while (w && out[w - 1] == ' ') --w;
    out[w] = 0;
}

// ---------------------------------------------------------------- the folder name
static int EdsSame(const char *a, const char *b, unsigned n)  // the first n bytes of a are the word b (ASCII, case ignored)
{
    unsigned i;
    if (strlen(b) != n) return 0;
    for (i = 0; i < n; ++i)
        if (((a[i] >= 'A' && a[i] <= 'Z') ? a[i] + 32 : a[i]) != b[i]) return 0;
    return 1;
}
static int EdsReserved(const char *s)  // a name Windows or SH4 Refined keeps for itself
{
    static const char *const dev[] = { "con", "prn", "aux", "nul", "conin$", "conout$", "clock$" };
    static const char *const own[] = { "widescreen", "textures", "fonts", "presets", "preview", "cheats", "spots", "off" };  // (custom_sim.h kCuKindDir)
    unsigned n = 0, i;
    while (s[n] && s[n] != '.') ++n;
    while (n && s[n - 1] == ' ') --n;
    for (i = 0; i < sizeof dev / sizeof *dev; ++i)
        if (EdsSame(s, dev[i], n)) return 1;
    if (n >= 4 && (EdsSame(s, "com", 3) || EdsSame(s, "lpt", 3))) {
        const unsigned char *d = (const unsigned char *)s + 3;
        if (n == 4 && d[0] >= '0' && d[0] <= '9') return 1;
        if (n == 5 && d[0] == 0xC2 && (d[1] == 0xB9 || d[1] == 0xB2 || d[1] == 0xB3)) return 1;  // (superscript 1 2 3)
    }
    for (i = 0; i < sizeof own / sizeof *own; ++i)
        if (EdsSame(s, own[i], (unsigned)strlen(s))) return 1;
    return 0;
}
static int EdsBadEnd(const char *s, size_t n) { return n && (s[n - 1] == '.' || s[n - 1] == ' ' || s[n - 1] == '\''); }
// The typed name as a folder name (out: EDS_NAME_BYTES + 1). 0 = nothing is left of it ("My Edit n" is taken instead)
static int EdsSafeName(const char *in, char *out)
{
    char t[256], *s = t;
    size_t n, i;
    EdsClean(in, t, sizeof t);
    for (i = 0; t[i]; ++i)
        if (strchr("<>:\"/\\|?*=[]", t[i])) t[i] = '_';
    // (a leading "-" is "off" in load_order.txt, "_" is "off" as a folder, ";" "#" are comments, "." hides or climbs)
    while (*s && strchr(" .-_;#'", *s)) ++s;
    n = strlen(s);
    if (!n) return 0;
    out[0] = 0;
    if (EdsReserved(s)) memcpy(out, "My ", 4);
    {
        const size_t h = strlen(out);
        size_t k = n;
        if (k > EDS_NAME_BYTES - h) {
            k = EDS_NAME_BYTES - h;
            while (k && ((unsigned char)s[k] & 0xC0) == 0x80) --k;
        }
        memcpy(out + h, s, k), out[h + k] = 0;
        k += h;
        while (EdsBadEnd(out, k)) out[--k] = 0;
        if (U8IsTempName(out)) out[k - 6] = '_';  // (".cmtmp" / ".cmold": the dot goes)
    }
    return 1;
}

// ---------------------------------------------------------------- the changes
static const EdsChange *g_edsSort;  // (qsort's only way to its array; set and used within EdsOrder)
static int EdsCmp(const void *a, const void *b)
{
    const unsigned x = g_edsSort[*(const int *)a].va, y = g_edsSort[*(const int *)b].va;
    return x < y ? -1 : x > y ? 1 : 0;
}
// every change usable and no byte twice; *idx (malloc) = the changes in address order
static int EdsOrder(const EdsChange *c, int n, int **idx)
{
    int i, *v;
    *idx = NULL;
    if (n < 0 || n > EDS_CHANGES_MAX) return EDS_COUNT;
    for (i = 0; i < n; ++i) {
        if (c[i].len < 1 || c[i].len > 4 || c[i].kind >= EDS_KINDS || c[i].va > 0xFFFFFFFFu - 4u) return EDS_BADCHANGE;
        {   // a new thing's number: at an invented address, a whole word; nothing else stands there
            NthThing key;
            int num;
            if ((c[i].kind == EDS_NEW) != EDN_IN(c[i].va) || (c[i].kind == EDS_NEW && (c[i].len != 4 || !EdnParts(c[i].va, &key, &num)))) return EDS_BADCHANGE;
        }
        if ((c[i].kind == EDS_PLACE || c[i].kind == EDS_TURN) && (c[i].va < PLC_LO || c[i].va + c[i].len > PLC_HI)) return EDS_BADCHANGE;
    }
    v = (int *)malloc((size_t)(n + 1) * sizeof *v);
    if (!v) return EDS_MEMORY;
    for (i = 0; i < n; ++i) v[i] = i;
    g_edsSort = c;
    qsort(v, (size_t)n, sizeof *v, EdsCmp);
    for (i = 1; i < n; ++i)
        if (c[v[i - 1]].va + c[v[i - 1]].len > c[v[i]].va) {
            free(v);
            return EDS_TWICE;
        }
    *idx = v;
    return EDS_OK;
}
static int EdsFileOf(int kind) { return kind == EDS_PLACE || kind == EDS_TURN ? 1 : kind == EDS_NEW ? 3 : 2; }
// one patch file; neighbours of the same kind share a line
static int EdsPatch(EdsText *t, const EdsChange *c, const int *idx, int n, int file, unsigned exeSize, PlcU64 exeMark, int *count)
{
    unsigned lines = 2;
    int i = 0;
    *count = 0;
    EdsStr(t, "sh4patch 1\n");
    EdsExeLine(t, exeSize, exeMark);
    while (i < n) {
        const EdsChange *a = &c[idx[i]];
        unsigned char now[EDS_JOIN_MAX], old[EDS_JOIN_MAX];
        unsigned len = 0;
        char head[32];
        if (EdsFileOf(a->kind) != file) { ++i; continue; }
        for (; i < n; ++i) {
            const EdsChange *b = &c[idx[i]];
            if (b->kind != a->kind || b->va != a->va + len || len + b->len > EDS_JOIN_MAX) break;
            memcpy(now + len, b->now, b->len), memcpy(old + len, b->old, b->len);
            len += b->len, ++*count;
        }
        snprintf(head, sizeof head, "%08X %X ", a->va, len);
        EdsStr(t, head);
        EdsHexBytes(t, now, (int)len);
        EdsStr(t, " ");
        EdsHexBytes(t, old, (int)len);
        EdsStr(t, "\n");
        ++lines;
    }
    EdsEnd(t, lines);
    if (t->bad) return EDS_MEMORY;
    return lines + 1u > PLC_LINE_MAX || t->len > PLC_FILE_MAX ? EDS_LINES : EDS_OK;
}
static void EdsIniLine(EdsText *t, const char *key, const char *value, unsigned cap)
{
    char v[128];
    unsigned i;
    EdsClean(value, v, cap);
    for (i = 1; v[i]; ++i)  // (pack.ini: ";" or "#" behind a blank begins a comment)
        if ((v[i] == ';' || v[i] == '#') && v[i - 1] == ' ') v[i] = ',';
    if (!v[0]) return;
    EdsStr(t, key), EdsStr(t, "="), EdsStr(t, v), EdsStr(t, "\n");
}

// EDS_FILES: the files every pack of the editor may have. The things file stands behind them (EDS_ALL: all of them)
enum { EDS_F_PLACES1, EDS_F_PLACES2, EDS_F_PACKINI, EDS_F_LIST, EDS_FILES, EDS_F_THINGS = EDS_FILES, EDS_ALL };
enum { EDS_R_THINGS = 3, EDS_RECS };                 // the list's "file" records: 0..2 as EDS_F_*, then the things file
static int EdsRecOf(int file) { return file == EDS_F_THINGS ? EDS_R_THINGS : file; }  // (not for EDS_F_LIST: it has none)
typedef struct { EdsText f[EDS_ALL]; int n1, n2, nNew; } EdsPack;  // f[x].len == 0: there is no such file. nNew: new things' numbers
static void EdsFree(EdsPack *p)
{
    int i;
    for (i = 0; i < EDS_ALL; ++i) free(p->f[i].b);
    memset(p, 0, sizeof *p);
}
static void EdsRecLine(EdsText *t, const char *word, const EdsText *f)
{
    char l[64];
    snprintf(l, sizeof l, "file %s %u %016llX\n", word, f->len, PlcFnv(PLC_FNV0, f->b, f->len));
    EdsStr(t, l);
}
static const char *const kEdsRec[EDS_RECS] = { "places1", "places2", "packini", "things" };
static void EdsGet(const void *src, int i, unsigned *va, unsigned *v)
{
    const EdsChange *c = (const EdsChange *)src + i;
    *va = c->va, *v = 0;
    memcpy(v, c->now, c->len);
}
// places\new.things.txt of the changes' new things into t
static int EdsThings(EdsText *t, const EdsChange *c, int n, unsigned id)
{
    NthList l;
    NthResult r;
    unsigned char *out;
    unsigned len;
    l.id = id;
    if (!id || !EdnFrom(EdsGet, c, n, &l) || !l.n) return EDS_BADNEW;
    out = (unsigned char *)malloc(NTH_FILE_MAX);
    if (!out) return EDS_MEMORY;
    len = NthWrite(&l, out, NTH_FILE_MAX, &r);
    if (len) EdsPut(t, out, len);
    free(out);
    return t->bad ? EDS_MEMORY : len ? EDS_OK : EDS_BADNEW;
}
// v3.117.0 PACKS: the oldest SH4 Refined that can take a pack of these changes whole (pack.ini "requires"; the Content Manager reads it).
// Another kind of change later: its version goes in here
static const char *EdsRequires(const EdsChange *c, int n)
{
    static const char *const ver[7] = { "3.105.0", "3.110.0", "3.113.0", "3.115.0", "3.120.0", "3.121.0", "3.122.0" };  // places and turns; other changes; new things; a kind of v3.115.0 X3; a ghost; one of the three of v3.121.0 NAMED; Andrew
    int i, need = 0;
    for (i = 0; i < n; ++i) {
        NthThing key;
        int num, k = c[i].kind == EDS_PLACE || c[i].kind == EDS_TURN ? 0 : c[i].kind == EDS_NEW ? 2 : 1;
        if (k == 2 && EdnParts(c[i].va, &key, &num) && key.sort == NTH_ENEMY && num == EDN_WHAT) {
            const int look = c[i].now[0], type = c[i].now[1];
            if (type == 5 || type == 6 || (type == 7 && look == 1) || type == 9) k = 3;  // Wall Man, Wheelchair, Thief Gum Head, Tremer (kNthKinds)
            if (NthGhostKind(type)) k = 4;  // v3.120.0 GHOST
            if (NthNamedKind(type, look)) k = type == 14 ? 6 : 5;  // v3.121.0 NAMED; v3.122.0 ANYGHOST
        }
        if (k > need) need = k;
    }
    return ver[need];
}
// Everything a save writes, in memory. 0 = built (EdsFree it), else EDS_* (nothing is kept). name: the folder's (safe)
// id: the pack's number for its new things (EdnId); with none of them it is not used
// v3.117.0 PACKS: ver = this SH4 Refined ("3.117.0"), made = the day ("2026-12-30"): pack.ini says so, with EdsRequires; NULL = without these three lines
static int EdsBuildPack(EdsPack *p, const EdsChange *c, int n, unsigned exeSize, PlcU64 exeMark, const char *name, const char *author,
                        const char *text, unsigned id, const char *ver, const char *made)
{
    int *idx, i, why;
    unsigned lines;
    EdsText *list = &p->f[EDS_F_LIST];
    memset(p, 0, sizeof *p);
    why = EdsOrder(c, n, &idx);
    if (why) return why;
    why = EdsPatch(&p->f[EDS_F_PLACES1], c, idx, n, 1, exeSize, exeMark, &p->n1);
    for (i = 0; !why && i < n; ++i) p->nNew += c[i].kind == EDS_NEW;
    if (!why && p->n1 + p->nNew < n) why = EdsPatch(&p->f[EDS_F_PLACES2], c, idx, n, 2, exeSize, exeMark, &p->n2);
    free(idx);
    if (!why && p->nNew) why = EdsThings(&p->f[EDS_F_THINGS], c, n, id);
    if (why) { EdsFree(p); return why; }
    EdsStr(&p->f[EDS_F_PACKINI], "[Pack]\n");
    EdsIniLine(&p->f[EDS_F_PACKINI], "name", name, 64);
    EdsIniLine(&p->f[EDS_F_PACKINI], "author", author, 64);
    EdsIniLine(&p->f[EDS_F_PACKINI], "description", text, 128);
    if (ver) {
        char by[48];
        snprintf(by, sizeof by, "SH4 Refined %s", ver);
        EdsIniLine(&p->f[EDS_F_PACKINI], "generator", by, sizeof by);
        EdsIniLine(&p->f[EDS_F_PACKINI], "made", made, 16);
        EdsIniLine(&p->f[EDS_F_PACKINI], "requires", EdsRequires(c, n), 16);
    }
    EdsStr(list, "sh4edit 1\n");
    EdsExeLine(list, exeSize, exeMark);
    lines = 2;
    for (i = 0; i < 3; ++i)
        if (p->f[i].len) EdsRecLine(list, kEdsRec[i], &p->f[i]), ++lines;
    if (p->f[EDS_F_THINGS].len) EdsRecLine(list, kEdsRec[EDS_R_THINGS], &p->f[EDS_F_THINGS]), ++lines;
    for (i = 0; i < n; ++i) {
        char head[32], what[EDS_WHAT], raw[EDS_WHAT];
        memcpy(raw, c[i].what, EDS_WHAT), raw[EDS_WHAT - 1] = 0;
        EdsClean(raw, what, EDS_WHAT);
        snprintf(head, sizeof head, "change %08X %X ", c[i].va, c[i].len);
        EdsStr(list, head);
        EdsHexBytes(list, c[i].now, c[i].len);
        EdsStr(list, " ");
        EdsHexBytes(list, c[i].old, c[i].len);
        EdsStr(list, " "), EdsStr(list, kEdsKind[c[i].kind]), EdsStr(list, " ");
        EdsStr(list, what[0] ? what : kEdsWords[c[i].kind]);
        EdsStr(list, "\n");
        ++lines;
    }
    EdsEnd(list, lines);
    if (p->f[EDS_F_PACKINI].bad || list->bad) { EdsFree(p); return EDS_MEMORY; }
    return EDS_OK;
}

static int EdsBuildNew(EdsPack *p, const EdsChange *c, int n, unsigned exeSize, PlcU64 exeMark, const char *name, const char *author,
                       const char *text, unsigned id)
{
    return EdsBuildPack(p, c, n, exeSize, exeMark, name, author, text, id, NULL, NULL);
}
// no new things (else EDS_BADNEW): the trial and the saver before v3.113.0's wiring
static int EdsBuild(EdsPack *p, const EdsChange *c, int n, unsigned exeSize, PlcU64 exeMark, const char *name, const char *author,
                    const char *text)
{
    return EdsBuildNew(p, c, n, exeSize, exeMark, name, author, text, 0);
}

// ---------------------------------------------------------------- reading the editor's list
typedef struct {
    int n;
    unsigned exeSize;
    PlcU64 exeMark;
    struct { int has; unsigned size; PlcU64 sum; } rec[EDS_RECS];  // kEdsRec
} EdsList;
static int EdsIsMine(const unsigned char *b, unsigned len) { return len >= 10 && !memcmp(b, "sh4edit 1\n", 10); }
static int EdsDecU(PlcCur *c, unsigned *v) { return PlcDec(c, v); }
// Strict: one wrong byte refuses all of it. exeSize 0 = any exe. out may be NULL (only the records and the count)
static int EdsReadList(const unsigned char *b, unsigned len, unsigned exeSize, PlcU64 exeMark, EdsChange *out, int cap, EdsList *l)
{
    unsigned i = 0, line = 0, size, count;
    EdsChange *v = out;
    PlcU64 x, sum;
    int why = EDS_OK, stage = 0, room = cap, *idx = NULL, k;
    memset(l, 0, sizeof *l);
    if (len > EDS_LIST_MAX) return EDS_BIG;
    if (!EdsIsMine(b, len)) return EDS_HEAD;
    if (memchr(b, 0, len)) return EDS_FORM;
    if (!v) {
        v = (EdsChange *)malloc(EDS_CHANGES_MAX * sizeof *v);
        if (!v) return EDS_MEMORY;
        room = EDS_CHANGES_MAX;
    }
    for (;;) {
        PlcCur c;
        const unsigned char *q = i < len ? (const unsigned char *)memchr(b + i, '\n', len - i) : NULL;
        if (!q) { why = EDS_CUT; break; }
        ++line;
        c.b = b, c.i = i, c.end = (unsigned)(q - b);
        if (line == 1) {
        } else if (line == 2) {
            if (!PlcIs(&c, "exe ") || !EdsDecU(&c, &l->exeSize) || !PlcIs(&c, " ") || !PlcHex(&c, 16, 16, &l->exeMark) || c.i != c.end) { why = EDS_FORM; break; }
            if (exeSize && (l->exeSize != exeSize || l->exeMark != exeMark)) { why = EDS_EXE; break; }
        } else if (PlcIs(&c, "end ")) {
            if (!EdsDecU(&c, &count) || !PlcIs(&c, " ") || !PlcHex(&c, 16, 16, &sum) || c.i != c.end || count != line - 1u ||
                c.end + 1u != len || !l->rec[0].has || !l->rec[2].has) { why = EDS_FORM; break; }
            if (sum != PlcFnv(PLC_FNV0, b, i)) why = EDS_SUM;
            break;
        } else if (stage == 0 && PlcIs(&c, "file ")) {
            for (k = 0; k < EDS_RECS && !PlcIs(&c, kEdsRec[k]); ++k) {}
            if (k == EDS_RECS || l->rec[k].has || !PlcIs(&c, " ") || !EdsDecU(&c, &size) || !PlcIs(&c, " ") || !PlcHex(&c, 16, 16, &x) || c.i != c.end) { why = EDS_FORM; break; }
            l->rec[k].has = 1, l->rec[k].size = size, l->rec[k].sum = x;
        } else if (PlcIs(&c, "change ")) {
            EdsChange *e;
            PlcU64 at, n;
            unsigned m;
            stage = 1;
            if (l->n >= room) { why = EDS_COUNT; break; }
            e = &v[l->n];
            memset(e, 0, sizeof *e);
            if (!PlcHex(&c, 8, 8, &at) || !PlcIs(&c, " ") || !PlcHex(&c, 1, 1, &n) || n < 1 || n > 4 || !PlcIs(&c, " ")) { why = EDS_FORM; break; }
            e->va = (unsigned)at, e->len = (unsigned char)n;
            for (k = 0; k < (int)n && PlcHex(&c, 2, 2, &x); ++k) e->now[k] = (unsigned char)x;
            if (k < (int)n || !PlcIs(&c, " ")) { why = EDS_FORM; break; }
            for (k = 0; k < (int)n && PlcHex(&c, 2, 2, &x); ++k) e->old[k] = (unsigned char)x;
            if (k < (int)n || !PlcIs(&c, " ")) { why = EDS_FORM; break; }
            for (k = 0; k < EDS_KINDS && !PlcIs(&c, kEdsKind[k]); ++k) {}
            if (k == EDS_KINDS || !PlcIs(&c, " ")) { why = EDS_FORM; break; }
            e->kind = (unsigned char)k;
            m = c.end - c.i;
            if (!m || m >= EDS_WHAT || !U8Valid((const char *)b + c.i, m)) { why = EDS_FORM; break; }
            memcpy(e->what, b + c.i, m);
            ++l->n;
        } else {
            why = EDS_FORM;
            break;
        }
        i = c.end + 1u;
    }
    if (!why) why = EdsOrder(v, l->n, &idx);
    free(idx);
    if (!out) free(v);
    if (why) l->n = 0;
    return why;
}
#endif
