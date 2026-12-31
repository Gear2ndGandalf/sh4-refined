// v3.85.0 RST (staging\v385in\PLAN_385.md "ONE-TIME RESET", the user 2026-12-20: "reset all my randomization options to your new
// calibrated defaults ... for other users for this update"; scope "All chances"): the pure part of the one-time reset of the Chances
// pages' numbers in SH4Refined.ini (no ini API, no game memory; test\chreset_test.c runs it). src\chreset.inc does the file work.
// ChrTransform takes the WHOLE file's bytes and returns the new bytes:
//   - the FIRST copy of each of the six sections [DropTable] [DropFine] [DropRarity] [SupplyWeights] (incl. ClassTilt)
//     [RandomizerItems] [RandomizerEnemies] gets the built-in defaults, written by the store's own formatters (DtFormatTableSect,
//     DtFormatFineSect, DtFormatRaritySect, WtSectBuild with WtDefaults), so the text equals what the menu writes for the defaults;
//   - inside such a section: the header line stays byte for byte; every line of a known key is replaced; a line with a key of no entry
//     (or with no '=') is KEPT (the stores ignore it; the menu's writers keep the drop table's and drop the weights' as before);
//     comment / blank lines among the keys are dropped (the formatter writes its one note); comment / blank lines AFTER the last key
//     (the next section's notes stand there) are kept byte for byte, except a copy of one of the six dll notes (v3.84 piled copies of
//     the [DropRarity] note at the end of [DropTable]);
//   - the marker [Randomizer] ChancesReset=385 goes into the same text (one file write: never "reset, no marker" nor "marker, no reset");
//   - every other byte of the file stays as it was (other sections, the switches in [Randomizer], comments, key order, line endings);
//     a later copy of a reset section is left alone (GetPrivateProfileSectionA / GetPrivateProfileStringA read the FIRST copy only,
//     even for a key the first copy lacks: host-tested in chreset_test.c, so a later copy cannot win);
//   - v3.85 fix 1: a UTF-8 BOM is kept and parsed past; a line that LOOKS like a reset section's header but is not read as one
//     (ChrLooseSect: a stray byte before '[') = CHR_UNSURE: no write, no marker (said; tried at the next start). The marker is
//     written only when every reset section found was rewritten;
//   - v3.85 fix 2: UTF-16 (a BOM FF FE / FE FF, or a NUL byte in the first 64 bytes) or text with no section header at all =
//     CHR_UNREAD: no write, no marker (said; tried at the next start). An empty file, or one of blank / comment lines only, gets the marker;
//   - new lines take the line ending of the section's first body line (else its header's; else CRLF if the file has any, else LF).
// The marker already >= CHR_MARK: nothing to do (info->marked, no output).
#ifndef CHRESET_SIM_H
#define CHRESET_SIM_H
#include <stdlib.h>
#include <string.h>
#include "droptable_sim.h"
#include "wtstore_sim.h"

#define CHR_MARK 385
#define CHR_MARK_S "385"
#define CHR_MARK_SECT "Randomizer"
#define CHR_MARK_KEY "ChancesReset"
#define CHR_FILE_MAX (4u << 20)  // a bigger SH4Refined.ini is not touched (said once per start)
enum { CHR_S_TABLE, CHR_S_FINE, CHR_S_RAR, CHR_S_SUPPLY, CHR_S_ITEMS, CHR_S_ENEMIES, CHR_S_N };
static const char *const kChrSect[CHR_S_N] = { "DropTable", "DropFine", "DropRarity", "SupplyWeights", "RandomizerItems", "RandomizerEnemies" };
static const int kChrList[CHR_S_N] = { -1, -1, -1, WT_SUPPLY, WT_ITEMS, WT_ENEMIES };
enum { CHR_FAIL = 0, CHR_OK = 1, CHR_MARKED = 2, CHR_UNSURE = 3, CHR_UNREAD = 4 };  // CHR_UNSURE (fix 1): a line looks like a reset section's header the parser would miss: no write
// CHR_UNREAD (fix 2): the file is not text the parser can read as sections (UTF-16, or text with no section header at all): no write, no marker
enum { CHR_RESET = 0, CHR_MARK_ONLY = 1 };  // ChrTransform's mode: the reset + marker, or the marker alone

typedef struct {
    int marked;                  // the marker was there already (CHR_MARKED)
    unsigned present;            // bit per CHR_S_*: the section is in the file
    unsigned changed;            // bit per CHR_S_*: its text changed (0 = nothing to copy, nothing to tell)
    int unknownKept[CHR_S_N];    // lines with a key of no entry, kept
    int dropped[CHR_S_N];        // comment / blank lines among the keys and dll-note copies after them, dropped
    int dupSect;                 // later copies of a reset section, left alone
    int markWhere;               // 1 = a line added to [Randomizer], 2 = an old ChancesReset line rewritten, 3 = [Randomizer] appended
    int bom;                     // v3.85 fix 1: the file starts with a UTF-8 BOM (kept in the output, parsed past)
    int unsure;                  // v3.85 fix 1: lines that look like a reset section's header but are not read as one (CHR_UNSURE)
    int unread;                  // v3.85 fix 2 (CHR_UNREAD): 1 = UTF-16 LE BOM, 2 = UTF-16 BE BOM, 3 = a NUL in the first 64 bytes (UTF-16 without a BOM),
                                 //   4 = text lines but no section header at all
} ChrInfo;

typedef struct { const char *p; size_t len; size_t eol; } ChrLine;  // the line's bytes without its end, the end's length (0, 1, 2)
typedef struct { char *p; size_t n, cap; int fail; } ChrBuf;

static void ChrPut(ChrBuf *b, const char *d, size_t n)
{
    if (b->fail || !n) return;
    if (b->n + n + 1 > b->cap) {
        size_t c = b->cap ? b->cap : 4096;
        char *q;
        while (c < b->n + n + 1) c *= 2;
        q = (char *)realloc(b->p, c);
        if (!q) {
            b->fail = 1;
            return;
        }
        b->p = q, b->cap = c;
    }
    memcpy(b->p + b->n, d, n);
    b->n += n;
    b->p[b->n] = 0;
}
static void ChrPutS(ChrBuf *b, const char *s) { ChrPut(b, s, strlen(s)); }

// the line as a C string (cut at 255: keys are short); trimmed of spaces / tabs at both ends
static void ChrLineStr(const ChrLine *l, char *b, size_t cap)
{
    const char *p = l->p, *e = l->p + l->len;
    size_t n;
    while (p < e && (*p == ' ' || *p == '\t')) ++p;
    while (e > p && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r')) --e;
    n = (size_t)(e - p);
    if (n >= cap) n = cap - 1;
    memcpy(b, p, n);
    b[n] = 0;
}
// "[Name]" (spaces around the name ignored, text after ']' ignored as the ini API does): 1 and the name
static int ChrHeader(const ChrLine *l, char *name, size_t cap)
{
    char s[256];
    const char *a, *z;
    size_t n;
    ChrLineStr(l, s, sizeof s);
    if (s[0] != '[' || !(z = strchr(s, ']'))) return 0;
    for (a = s + 1; a < z && (*a == ' ' || *a == '\t'); ++a) {}
    while (z > a && (z[-1] == ' ' || z[-1] == '\t')) --z;
    n = (size_t)(z - a);
    if (n >= cap) n = cap - 1;
    memcpy(name, a, n);
    name[n] = 0;
    return 1;
}
static int ChrICmp(const char *a, const char *b)
{
    for (;; ++a, ++b) {
        char x = *a, y = *b;
        if (x >= 'A' && x <= 'Z') x = (char)(x - 'A' + 'a');
        if (y >= 'A' && y <= 'Z') y = (char)(y - 'A' + 'a');
        if (x != y) return x - y;
        if (!x) return 0;
    }
}
// v3.85 fix 1 (Codex pass 1, finding 3): a LOOSE look at a line for a reset section's header: bytes >= 0x80 (a BOM in the middle,
// another encoding's mark), spaces and tabs before '[' are skipped, the name compared without case, spaces inside the brackets allowed.
// The section index, else -1. A line this finds that ChrHeader does not read as the same section = CHR_UNSURE (no write, no marker).
static int ChrLooseSect(const ChrLine *l)
{
    const unsigned char *p = (const unsigned char *)l->p, *e = p + l->len;
    int s;
    while (p < e && (*p == ' ' || *p == '\t' || *p >= 0x80)) ++p;
    if (p >= e || *p != '[') return -1;
    for (++p; p < e && (*p == ' ' || *p == '\t'); ++p) {}
    for (s = 0; s < CHR_S_N; ++s) {
        const char *k = kChrSect[s];
        const unsigned char *q = p;
        for (; *k && q < e; ++k, ++q) {
            unsigned char x = *q, y = (unsigned char)*k;
            if (x >= 'A' && x <= 'Z') x = (unsigned char)(x - 'A' + 'a');
            if (y >= 'A' && y <= 'Z') y = (unsigned char)(y - 'A' + 'a');
            if (x != y) break;
        }
        if (*k) continue;
        while (q < e && (*q == ' ' || *q == '\t')) ++q;
        if (q < e && *q == ']') return s;
    }
    return -1;
}
static int ChrIsComment(const char *s) { return !s[0] || s[0] == ';' || s[0] == '#'; }  // (blank counts with the comments)

// a key line of section s that the reset regenerates (else it is an unknown line and is kept)
static int ChrKnownKey(int s, const char *line)
{
    const char *eq = strchr(line, '='), *v;
    char k[64], sq[64];
    size_t kl;
    int i, row, item;
    if (!eq) return 0;
    kl = (size_t)(eq - line);
    if (kl >= sizeof k) return 0;
    memcpy(k, line, kl), k[kl] = 0;
    switch (s) {
    case CHR_S_TABLE: return DtSqueeze(k, sq, sizeof sq) && DtRowFind(sq, strlen(sq)) >= 0;
    case CHR_S_FINE: return DtCellKey(k, &row, &item);
    case CHR_S_RAR: return DtSqueeze(k, sq, sizeof sq) && DtItemFind(sq, strlen(sq)) >= 0;
    default: {
        const int list = kChrList[s];
        for (i = 0; i < WtListN(list); ++i)
            if (WtLineKey(line, WtKey(list, i), &v)) return 1;
        if (list == WT_SUPPLY && WtLineKey(line, "ClassTilt", &v)) return 1;
        if (list == WT_ENEMIES && (WtLineKey(line, "Mush", &v) || WtLineKey(line, "Victims", &v))) return 1;  // (pre-release keys)
        return 0;
    }
    }
}

// the default section text of s ("line\0line\0\0" as the formatters write it); 0 = did not fit (not expected)
static unsigned ChrDefaultSect(int s, int tiltKeep, char *buf, unsigned size)
{
    DtTable t;
    DtInit(&t);
    switch (s) {
    case CHR_S_TABLE: return DtFormatTableSect(&t, NULL, 0, buf, size);
    case CHR_S_FINE: return DtFormatFineSect(&t, NULL, 0, buf, size);
    case CHR_S_RAR: return DtFormatRaritySect(&t, NULL, 0, buf, size);
    default: return WtSectBuild(kChrList[s], WtBase(kChrList[s]) /* v3.119.0 PRE: as DtInit: v3.85's own numbers, whole */, 1, tiltKeep, buf, size);
    }
}
static int ChrIsDllNote(const char *s)  // one of the six notes the dll writes (the first line of each default text)
{
    char b[8192];
    int k;
    if (s[0] != ';') return 0;
    for (k = 0; k < CHR_S_N; ++k)
        if (ChrDefaultSect(k, 0, b, sizeof b) && !strcmp(b, s)) return 1;
    return 0;
}

// in / n: the file. mode CHR_RESET or CHR_MARK_ONLY. *out (malloc, the caller frees) / *outN: the new file (CHR_OK only).
static int ChrTransform(const char *in, size_t n, int mode, char **out, size_t *outN, ChrInfo *info)
{
    ChrLine *ln = NULL;
    int *sectOf = NULL, nl = 0, cap = 0, i, j, s, firstHdr[CHR_S_N], rzHdr = -1, anyCrlf = 0, rc = CHR_FAIL;
    int markLine = -1, markAnchor = -1, anyHdr = 0, anyText = 0;
    unsigned doneBits = 0;
    size_t bom;
    ChrBuf b = { NULL, 0, 0, 0 };
    char name[128], str[256];
    const char *p = in, *e = in + n;
    ChrInfo dummy;
    if (!info) info = &dummy;
    memset(info, 0, sizeof *info);
    *out = NULL, *outN = 0;
    if (n > CHR_FILE_MAX) return CHR_FAIL;
    {   // v3.85 fix 2 (Codex pass 2): UTF-16 (BOM FF FE / FE FF, or a NUL byte in the first bytes): the byte parser would see no section
        // and write the marker alone, skipping the reset for good: refused in either mode (no write, no marker; tried at the next start)
        const unsigned char *u = (const unsigned char *)in;
        size_t k, lim = n < 64 ? n : 64;
        if (n >= 2 && u[0] == 0xFF && u[1] == 0xFE) info->unread = 1;
        else if (n >= 2 && u[0] == 0xFE && u[1] == 0xFF) info->unread = 2;
        else for (k = 0; k < lim && !info->unread; ++k) if (!u[k]) info->unread = 3;
        if (info->unread) return CHR_UNREAD;
    }
    bom = n >= 3 && !memcmp(in, "\xEF\xBB\xBF", 3) ? 3u : 0u;  // v3.85 fix 1: a UTF-8 BOM: kept byte for byte, the first line parsed after it
    info->bom = bom != 0;
    p = in + bom;
    while (p < e) {  // the lines
        const char *q = (const char *)memchr(p, '\n', (size_t)(e - p));
        ChrLine L;
        if (nl == cap) {
            ChrLine *x;
            cap = cap ? cap * 2 : 256;
            x = (ChrLine *)realloc(ln, sizeof *ln * (size_t)cap);
            if (!x) goto done;
            ln = x;
        }
        L.p = p;
        if (q) {
            L.eol = (q > p && q[-1] == '\r') ? 2 : 1;
            L.len = (size_t)(q - p) + 1 - L.eol;
            p = q + 1;
        } else {
            L.eol = 0;
            L.len = (size_t)(e - p);
            p = e;
        }
        anyCrlf |= L.eol == 2;
        ln[nl++] = L;
    }
    sectOf = (int *)malloc(sizeof(int) * (size_t)(nl + 1));
    if (!sectOf) goto done;
    for (s = 0; s < CHR_S_N; ++s) firstHdr[s] = -1;
    for (i = 0, j = -1; i < nl; ++i) {  // which reset section (first copy) each line is in; -1 = another
        const int loose = ChrLooseSect(&ln[i]);
        if (loose >= 0 && !(ChrHeader(&ln[i], name, sizeof name) && !ChrICmp(name, kChrSect[loose]))) ++info->unsure;
        if (ChrHeader(&ln[i], name, sizeof name)) {
            anyHdr = 1;
            j = -1;
            for (s = 0; s < CHR_S_N; ++s)
                if (!ChrICmp(name, kChrSect[s])) {
                    if (firstHdr[s] < 0) firstHdr[s] = i, j = s, info->present |= 1u << s;
                    else ++info->dupSect;
                }
            if (!ChrICmp(name, CHR_MARK_SECT)) {
                if (rzHdr < 0) rzHdr = i, j = 100;  // (100: the first [Randomizer])
                else if (j < 0) j = -2;
            }
            if (j == 100) markAnchor = i;
            sectOf[i] = -1;
            continue;
        }
        if (!anyText) {  // (fix 2: a line other than blank / comment)
            ChrLineStr(&ln[i], str, sizeof str);
            anyText = !ChrIsComment(str);
        }
        sectOf[i] = j >= 0 && j < CHR_S_N ? j : -1;
        if (j == 100) {
            ChrLineStr(&ln[i], str, sizeof str);
            if (!ChrIsComment(str)) {
                const char *v;
                markAnchor = i;
                if (markLine < 0 && WtLineKey(str, CHR_MARK_KEY, &v)) {
                    markLine = i;
                    if (atoi(v) >= CHR_MARK) {
                        info->marked = 1;
                        rc = CHR_MARKED;
                        goto done;
                    }
                }
            }
        }
    }
    if (anyText && !anyHdr) {  // v3.85 fix 2: text the parser cannot see as sections at all (another encoding?): no write, no marker
        info->unread = 4;
        rc = CHR_UNREAD;
        goto done;
    }
    if (info->unsure && mode == CHR_RESET) {  // v3.85 fix 1: a reset section the parser would miss: no write at all (no marker); next start
        rc = CHR_UNSURE;
        goto done;
    }
    ChrPut(&b, in, bom);
    {
        const char *dEol = anyCrlf || !nl ? "\r\n" : "\n";
        for (i = 0; i < nl; ++i) {
            const int sh = (int)(ChrHeader(&ln[i], name, sizeof name) ? 1 : 0);
            int sec = -1;
            if (sh) for (s = 0; s < CHR_S_N; ++s) if (firstHdr[s] == i) sec = s;
            if (sec >= 0 && mode == CHR_RESET) {  // a reset section: header, defaults, unknown lines, trailing notes
                static char def[8192];
                const char *eol;
                size_t eolN;
                int end = i + 1, lastKey = i, tiltKeep = 0, k;
                ChrBuf nb = { NULL, 0, 0, 0 };
                while (end < nl && sectOf[end] == sec) ++end;
                for (k = i + 1; k < end; ++k) {
                    ChrLineStr(&ln[k], str, sizeof str);
                    if (!ChrIsComment(str)) {
                        const char *v;
                        lastKey = k;
                        if (sec == CHR_S_SUPPLY && WtLineKey(str, "ClassTilt", &v)) tiltKeep = 1;
                    }
                }
                if (i + 1 < end && ln[i + 1].eol) eol = ln[i + 1].eol == 2 ? "\r\n" : "\n";
                else if (ln[i].eol) eol = ln[i].eol == 2 ? "\r\n" : "\n";
                else eol = dEol;
                eolN = strlen(eol);
                ChrPut(&nb, ln[i].p, ln[i].len);
                ChrPut(&nb, ln[i].eol ? ln[i].p + ln[i].len : eol, ln[i].eol ? ln[i].eol : eolN);
                if (!ChrDefaultSect(sec, tiltKeep, def, sizeof def)) {
                    free(nb.p);
                    goto done;
                }
                {
                    const char *d;
                    for (d = def; *d; d += strlen(d) + 1) ChrPutS(&nb, d), ChrPut(&nb, eol, eolN);
                }
                for (k = i + 1; k <= lastKey; ++k) {  // among the keys: unknown lines kept, the rest regenerated / dropped
                    ChrLineStr(&ln[k], str, sizeof str);
                    if (ChrIsComment(str) || ChrKnownKey(sec, str)) {
                        info->dropped[sec] += ChrIsComment(str);
                        continue;
                    }
                    ChrPut(&nb, ln[k].p, ln[k].len), ChrPut(&nb, eol, eolN);
                    ++info->unknownKept[sec];
                }
                for (k = lastKey + 1; k < end; ++k) {  // after the last key: kept byte for byte (but the dll's own note copies)
                    if (k == i) continue;
                    ChrLineStr(&ln[k], str, sizeof str);
                    if (ChrIsDllNote(str)) {
                        ++info->dropped[sec];
                        continue;
                    }
                    ChrPut(&nb, ln[k].p, ln[k].len + ln[k].eol);
                }
                if (nb.fail) {
                    free(nb.p);
                    goto done;
                }
                {
                    const size_t oldN = (size_t)((end < nl ? ln[end].p : e) - ln[i].p);
                    if (oldN != nb.n || memcmp(ln[i].p, nb.p, oldN)) info->changed |= 1u << sec;
                }
                ChrPut(&b, nb.p, nb.n);
                free(nb.p);
                doneBits |= 1u << sec;
                i = end - 1;
                continue;
            }
            if (i == markLine) {  // an old / bad ChancesReset line: rewritten in place
                const char *eol = ln[i].eol == 2 ? "\r\n" : ln[i].eol ? "\n" : "";
                ChrPutS(&b, CHR_MARK_KEY "=" CHR_MARK_S), ChrPutS(&b, eol);
                info->markWhere = 2;
                continue;
            }
            ChrPut(&b, ln[i].p, ln[i].len + ln[i].eol);
            if (i == markAnchor && markLine < 0) {  // after [Randomizer]'s last key (or its header)
                const char *eol = ln[i].eol == 2 ? "\r\n" : ln[i].eol ? "\n" : dEol;
                if (!ln[i].eol) ChrPutS(&b, eol);
                ChrPutS(&b, CHR_MARK_KEY "=" CHR_MARK_S), ChrPutS(&b, eol);
                info->markWhere = 1;
            }
        }
        if (rzHdr < 0) {  // no [Randomizer]: appended at the end
            if (nl && ln[nl - 1].eol == 0) ChrPutS(&b, dEol);
            ChrPutS(&b, "[" CHR_MARK_SECT "]"), ChrPutS(&b, dEol), ChrPutS(&b, CHR_MARK_KEY "=" CHR_MARK_S), ChrPutS(&b, dEol);
            info->markWhere = 3;
        }
    }
    if (b.fail) goto done;
    if (mode == CHR_RESET && doneBits != info->present) goto done;  // v3.85 fix 1: every reset section found was rewritten, else no write
    *out = b.p ? b.p : (char *)calloc(1, 1);
    *outN = b.n;
    b.p = NULL;
    rc = *out ? CHR_OK : CHR_FAIL;
done:
    free(b.p);
    free(ln);
    free(sectOf);
    return rc;
}
#endif
