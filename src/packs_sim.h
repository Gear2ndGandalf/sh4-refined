// v3.73 P3 (U1): pure rules of the pack rows (Your Content > packs): the pack table types, the state of a pack, the two
// switch designs ((b) the "-Name" line flip of custom\load_order.txt, (a) the [CustomPacks] keys of SH4Refined.ini), the
// pack.ini parser, the per-layer counts, the row's label and help line. Native test: test\packs_sim_test.c
// (test\build_packs_test.cmd). No game, no Windows headers, no globals; every function is static so the dll's single
// translation unit (custom.inc, packrows.inc) and the test share it. Contract: staging\v373\CONTRACT_P3P4.md section 3.
#ifndef PACKS_SIM_H
#define PACKS_SIM_H
#include <string.h>
#include "custom_sim.h"  // CuPackInfo, CuOrder, CuEnt, CuRunInfo, CuStrICmp, CuTrim, CU_NAME_MAX, CU_ORDER_MAX (reused, not redefined)

// ---------------------------------------------------------------- the pack table (3.1)
#define CU_PACKROW_MAX 64
enum { CU_PS_ON, CU_PS_ON_INI, CU_PS_OFF_ORDER, CU_PS_OFF_INI, CU_PS_OFF_FOLDER, CU_PS_OFF_TOOMANY };
typedef struct { int code; char id[33], requires[16]; int hasIni; } CuPackExtra;
typedef struct {
    char folder[CU_NAME_MAX];  // the identity (CM: the folder name)
    CuPackInfo info;
    CuPackExtra x;
    int state, layer;          // layer: 1.. for a placed pack, -1 off
    int files, conflicts;      // placed packs only
    int orderOff;              // a "-Name" line is in load_order.txt (for the switch rules)
} CuPackRow;
typedef struct { CuPackRow r[CU_PACKROW_MAX]; int n, dropped; } CuPackTable;

// ---------------------------------------------------------------- the words (3.2 / 3.3 / 3.4), limits: label 18, value 13, line 52
#define PK_LABEL_MAX 18
#define PK_VALUE_MAX 13
#define PK_LINE_MAX 52
#define PK_W_VALUE_FOLDER "Off (folder)"
#define PK_W_RELOAD_LABEL "Reload Now"
#define PK_W_RELOAD_LINE "Read your content folder again now."
#define PK_W_RELOAD_BUSY "Reading again at the next frame..."
#define PK_W_RELOAD_DONE_FMT "Read again: %d packs, %d on."
#define PK_W_NEEDS_CONTENT "Needs Your Content on."
#define PK_W_FAIL_ORDER "Could not write load_order.txt: see the log."
#define PK_W_FAIL_INI "Could not save SH4Refined.ini: see the log."
#define PK_W_FULL "load_order.txt is full (64 names)."
#define PK_W_TOOBIG "load_order.txt is too large."
#define PK_W_LINK "load_order.txt is a link: use Content Manager."  // (contract text "switch it in Content Manager." is 55: over 52)
#define PK_W_TAIL_OFF_ORDER "switched off"
#define PK_W_TAIL_OFF_INI "switched off in game"
#define PK_W_TAIL_OFF_FOLDER "folder name starts with _"
#define PK_W_TAIL_OFF_TOOMANY "over 31 packs: not loaded"

// ---------------------------------------------------------------- the state (3.3, both designs)
#define CU_SWITCH_ORDER 1  // (b) the dll flips "-Name" in custom\load_order.txt (CM's vote)
#define CU_SWITCH_INI 2    // (a) [CustomPacks] <folder>=0|1 in SH4Refined.ini
#ifndef CU_PACK_SWITCH
#define CU_PACK_SWITCH CU_SWITCH_ORDER /* THE ONE SWITCH: set by the lead after the user's answer */
#endif

// iniVal: -1 = no key (always, under (b)), 0 / 1 = the key's value.
static int CuPackState(int underscore, int tooMany, int orderOff, int iniVal)
{
    if (underscore) return CU_PS_OFF_FOLDER;
    if (tooMany) return CU_PS_OFF_TOOMANY;
    if (iniVal == 1) return orderOff ? CU_PS_ON_INI : CU_PS_ON;
    if (iniVal == 0) return orderOff ? CU_PS_OFF_ORDER : CU_PS_OFF_INI;
    return orderOff ? CU_PS_OFF_ORDER : CU_PS_ON;
}

// ---------------------------------------------------------------- (b) the "-Name" line flip of load_order.txt
enum { CU_FLIP_WRITE, CU_FLIP_SAME, CU_FLIP_FULL, CU_FLIP_BIG, CU_FLIP_BAD };

static int PkBlank(char c) { return c == ' ' || c == '\t'; }

// How many distinct names CuOrderParse would take from in[0..len) (no NUL inside): a name of CU_NAME_MAX bytes or more is
// refused and not counted; at most CU_ORDER_MAX.
static int PkOrderCount(const char *in, size_t len)
{
    CuOrder o;
    size_t pos = 0, le, i;
    int k;
    o.n = 0;
    if (len >= 3 && (unsigned char)in[0] == 0xEF && (unsigned char)in[1] == 0xBB && (unsigned char)in[2] == 0xBF) pos = 3;
    while (pos < len) {
        const char *t;
        size_t n;
        for (le = pos; le < len && in[le] != '\n'; ++le) {}
        n = CuTrim(in + pos, le - pos, &t);
        pos = le < len ? le + 1 : len;
        if (!n || *t == '#') continue;
        if (*t == '-') {
            ++t, --n;
            n = CuTrim(t, n, &t);
            if (!n) continue;
        }
        if (n >= CU_NAME_MAX || o.n >= CU_ORDER_MAX) continue;
        for (k = 0; k < o.n; ++k) {
            if (strlen(o.name[k]) != n) continue;
            for (i = 0; i < n && CuLower((unsigned char)o.name[k][i]) == CuLower((unsigned char)t[i]); ++i) {}
            if (i == n) break;
        }
        if (k < o.n) continue;
        memcpy(o.name[o.n], t, n);
        o.name[o.n][n] = 0;
        ++o.n;
    }
    return o.n;
}

// Flips the "-Name" mark of `name` in the text of load_order.txt (in[0..len), raw bytes; NULL / 0 = no file). On
// CU_FLIP_WRITE the new text is out[0..*outLen) (no terminator). Every other byte is copied unchanged. Other results:
// *outLen = 0, out untouched.
static int CuOrderFlip(const char *in, size_t len, const char *name, int on, char *out, size_t cap, size_t *outLen)
{
    size_t nl, pos = 0, le, i;
    size_t mT = 0, mDash = 0, mDashEnd = 0;  // the matched line: first non-blank, the '-', the end of the blanks after it
    int found = 0, hasDash = 0;
    if (outLen) *outLen = 0;
    if (!in) len = 0;
    if (!name || !name[0]) return CU_FLIP_BAD;
    nl = strlen(name);
    if (nl >= CU_NAME_MAX) return CU_FLIP_BAD;
    for (i = 0; i < nl; ++i)
        if (name[i] == '\r' || name[i] == '\n') return CU_FLIP_BAD;
    for (i = 0; i < len; ++i)
        if (!in[i]) return CU_FLIP_BAD;
    if (len >= 3 && (unsigned char)in[0] == 0xEF && (unsigned char)in[1] == 0xBB && (unsigned char)in[2] == 0xBF) pos = 3;
    while (pos < len && !found) {
        size_t ts, te, rs;
        for (le = pos; le < len && in[le] != '\n'; ++le) {}
        ts = pos;
        while (ts < le && PkBlank(in[ts])) ++ts;
        te = le;
        while (te > ts && (PkBlank(in[te - 1]) || in[te - 1] == '\r')) --te;
        if (te > ts && in[ts] != '#') {
            int d = in[ts] == '-';
            rs = ts;
            if (d) {
                rs = ts + 1;
                while (rs < te && PkBlank(in[rs])) ++rs;
            }
            if (te - rs == nl) {
                for (i = 0; i < nl && CuLower((unsigned char)in[rs + i]) == CuLower((unsigned char)name[i]); ++i) {}
                if (i == nl) {
                    found = 1, hasDash = d, mT = ts, mDash = ts, mDashEnd = rs;
                }
            }
        }
        pos = le < len ? le + 1 : len;
    }
    if (found) {
        size_t total;
        if (!on) {
            if (hasDash) return CU_FLIP_SAME;
            total = len + 1;
            if (total > cap) return CU_FLIP_BIG;
            memcpy(out, in, mT);
            out[mT] = '-';
            memcpy(out + mT + 1, in + mT, len - mT);
            *outLen = total;
            return CU_FLIP_WRITE;
        }
        if (!hasDash) return CU_FLIP_SAME;
        total = len - (mDashEnd - mDash);
        if (total > cap) return CU_FLIP_BIG;
        memcpy(out, in, mDash);
        memcpy(out + mDash, in + mDashEnd, len - mDashEnd);
        *outLen = total;
        return CU_FLIP_WRITE;
    }
    if (on) return CU_FLIP_SAME;
    if (PkOrderCount(in, len) >= CU_ORDER_MAX) return CU_FLIP_FULL;
    {
        const char *eol = "\r\n";
        size_t el = 2, total, w = 0;
        int needEol = len > 0 && in[len - 1] != '\n';
        for (i = 0; i < len && in[i] != '\n'; ++i) {}
        if (i < len && !(i > 0 && in[i - 1] == '\r')) eol = "\n", el = 1;  // a '\n' without '\r': LF; none: CRLF
        total = len + (needEol ? el : 0) + 1 + nl + el;
        if (total > cap) return CU_FLIP_BIG;
        if (len) memcpy(out, in, len);
        w = len;
        if (needEol) memcpy(out + w, eol, el), w += el;
        out[w++] = '-';
        memcpy(out + w, name, nl);
        w += nl;
        memcpy(out + w, eol, el);
        w += el;
        *outLen = w;
        return CU_FLIP_WRITE;
    }
}

// ---------------------------------------------------------------- (a) the [CustomPacks] key rules
// 1 = plain printable ASCII 0x20..0x7E, no '=', not starting with '[' ';' '#' or a blank.
static int CuIniKeyOk(const char *folder)
{
    const char *s;
    if (!folder || !folder[0]) return 0;
    if (folder[0] == '[' || folder[0] == ';' || folder[0] == '#' || folder[0] == ' ' || folder[0] == '\t') return 0;
    for (s = folder; *s; ++s)
        if ((unsigned char)*s < 0x20 || (unsigned char)*s > 0x7E || *s == '=') return 0;
    return 1;
}

enum { CU_KEY_REFUSE, CU_KEY_DELETE, CU_KEY_SET };
// underscore -> REFUSE; want == !orderOff -> DELETE (the files already say it); else SET, *writeVal = want.
static int CuIniKeyFor(int underscore, int orderOff, int want, int *writeVal)
{
    if (underscore) return CU_KEY_REFUSE;
    if ((want ? 1 : 0) == (orderOff ? 0 : 1)) return CU_KEY_DELETE;
    if (writeVal) *writeVal = want ? 1 : 0;
    return CU_KEY_SET;
}

// sect: GetPrivateProfileSectionA text "k=v\0k=v\0\0" (len bytes). Values 0 / 1 only (other text: the entry is ignored);
// the first valid occurrence of a key (case ignored) counts. Returns the keys stored (at most max).
static int CuPackKeysParse(const char *sect, size_t len, char (*key)[CU_NAME_MAX], int *val, int max)
{
    size_t pos = 0;
    int n = 0, j;
    if (!sect) return 0;
    while (pos < len && sect[pos] && n < max) {
        const char *e = sect + pos, *eq, *k, *v;
        size_t el = 0, kn, vn;
        while (pos + el < len && e[el]) ++el;
        pos += el + 1;
        eq = (const char *)memchr(e, '=', el);
        if (!eq || e[0] == ';') continue;
        kn = CuTrim(e, (size_t)(eq - e), &k);
        vn = CuTrim(eq + 1, el - (size_t)(eq + 1 - e), &v);
        if (!kn || kn >= CU_NAME_MAX || vn != 1 || (v[0] != '0' && v[0] != '1')) continue;
        for (j = 0; j < n; ++j)
            if (strlen(key[j]) == kn) {
                size_t i;
                for (i = 0; i < kn && CuLower((unsigned char)key[j][i]) == CuLower((unsigned char)k[i]); ++i) {}
                if (i == kn) break;
            }
        if (j < n) continue;
        memcpy(key[n], k, kn);
        key[n][kn] = 0;
        val[n] = v[0] - '0';
        ++n;
    }
    return n;
}

// Before CuOrderPacks: a key 1 clears the "-" of its listed name; a key 0 sets it, or appends the name with off = 1 when it
// is not listed and o->n < CU_ORDER_MAX. Returns the keys ignored for lack of room (the contract's "counted"; the contract
// signature is void, a caller may drop the value).
static int CuOrderApplyKeys(CuOrder *o, char (*key)[CU_NAME_MAX], const int *val, int nk)
{
    int i, j, ignored = 0;
    for (i = 0; i < nk; ++i) {
        for (j = 0; j < o->n && CuStrICmp(o->name[j], key[i]); ++j) {}
        if (j < o->n) {
            o->off[j] = val[i] ? 0 : 1;
        } else if (!val[i]) {
            if (o->n < CU_ORDER_MAX) {
                strcpy_s(o->name[o->n], CU_NAME_MAX, key[i]);
                o->off[o->n++] = 1;
            } else {
                ++ignored;
            }
        }
    }
    return ignored;
}

// ---------------------------------------------------------------- pack.ini (3.4)
static size_t PkCut(const char *v, size_t vn, size_t maxBytes)  // vn cut to maxBytes, never inside a UTF-8 sequence
{
    if (vn <= maxBytes) return vn;
    vn = maxBytes;
    while (vn && ((unsigned char)v[vn] & 0xC0) == 0x80) --vn;
    return vn;
}

static void PkPut(char *dst, const char *v, size_t vn, size_t maxBytes)
{
    size_t i;
    vn = PkCut(v, vn, maxBytes);
    for (i = 0; i < vn; ++i) dst[i] = ((unsigned char)v[i] < 32 || v[i] == 0x7F) ? ' ' : v[i];
    dst[vn] = 0;
}

static int PkKeyIs(const char *k, size_t kn, const char *word)
{
    size_t i;
    if (strlen(word) != kn) return 0;
    for (i = 0; i < kn; ++i)
        if (CuLower((unsigned char)k[i]) != word[i]) return 0;
    return 1;
}

// Returns 1 when a [Pack] section was found. x->hasIni = 1 whenever this is called (the file exists). Fields stay empty
// without a [Pack] section.
static int CuPackIniParse(const char *text, CuPackInfo *p, CuPackExtra *x)
{
    static const char *const keys[8] = { "name", "author", "version", "url", "description", "code", "id", "requires" };
    const char *s = text, *e, *t;
    int seen[8] = { 0 }, inPack = 0, found = 0;
    size_t n;
    memset(p, 0, sizeof *p);
    memset(x, 0, sizeof *x);
    x->hasIni = 1;
    if (!s) return 0;
    if ((unsigned char)s[0] == 0xEF && (unsigned char)s[1] == 0xBB && (unsigned char)s[2] == 0xBF) s += 3;
    for (; *s; s = *e ? e + 1 : e) {
        const char *eq, *k, *v;
        size_t kn, vn, rawStart, c;
        int ki;
        for (e = s; *e && *e != '\n'; ++e) {}
        n = CuTrim(s, (size_t)(e - s), &t);
        if (!n || *t == ';' || *t == '#') continue;
        if (*t == '[') {
            const char *nm;
            size_t nn;
            if (inPack) break;  // the first section header after [Pack] ends it
            if (t[n - 1] != ']') continue;
            nn = CuTrim(t + 1, n - 2, &nm);
            if (PkKeyIs(nm, nn, "pack")) {
                inPack = 1;
                found = 1;
            }
            continue;
        }
        if (!inPack) continue;
        eq = (const char *)memchr(t, '=', n);
        if (!eq) continue;
        kn = CuTrim(t, (size_t)(eq - t), &k);
        for (ki = 0; ki < 8 && !PkKeyIs(k, kn, keys[ki]); ++ki) {}
        if (ki == 8 || seen[ki]) continue;
        seen[ki] = 1;
        // the value: an inline comment starts at ';' or '#' that follows a blank or tab
        rawStart = (size_t)(eq + 1 - t);
        for (c = rawStart; c < n; ++c)
            if ((t[c] == ';' || t[c] == '#') && PkBlank(t[c - 1])) break;
        vn = CuTrim(t + rawStart, c - rawStart, &v);
        switch (ki) {
        case 0: PkPut(p->name, v, vn, 63); break;
        case 1: PkPut(p->author, v, vn, 63); break;
        case 2: PkPut(p->version, v, vn, 23); break;
        case 3: PkPut(p->url, v, vn, 127); break;
        case 4: PkPut(p->desc, v, vn, 127); break;
        case 5: x->code = (vn == 1 && v[0] == '1') ? 1 : 0; break;
        case 6: PkPut(x->id, v, vn, 32); break;
        default: PkPut(x->requires, v, vn, 15); break;
        }
    }
    return found;
}

// ---------------------------------------------------------------- counts (3.4)
// e: the entries sorted by CuResolveSort. Per layer 0..layers-1: files += 1 per entry; conflicts += 1 per key run that
// has more than one layer and includes this layer (once per run). Adds to the arrays (the caller zeroes them).
static void CuLayerCounts(const CuEnt *e, int n, int layers, int *files, int *conflicts)
{
    int i = 0, k, cnt, same, lay;
    for (k = 0; k < n; ++k)
        if (e[k].layer >= 0 && e[k].layer < layers) ++files[e[k].layer];
    while (i < n) {
        const int j = CuRunInfo(e, n, i, &cnt, &same, &lay);
        if (lay > 1)
            for (k = i; k < j; ++k)
                if ((k == i || e[k].layer != e[k - 1].layer) && e[k].layer >= 0 && e[k].layer < layers) ++conflicts[e[k].layer];
        i = j;
    }
}

// ---------------------------------------------------------------- words of a row (3.2 / 3.4)
// 0x20..0x7E kept, one '?' per other UTF-8 sequence (a lead byte with its continuation bytes, or a stray byte). Returns
// the length written (cap - 1 at most); out is always terminated when cap > 0.
static int CuAsciiOnly(const char *in, char *out, size_t cap)
{
    size_t w = 0;
    if (!cap) return 0;
    if (in)
        while (*in && w + 1 < cap) {
            const unsigned char c = (unsigned char)*in++;
            if (c >= 0x20 && c <= 0x7E) {
                out[w++] = (char)c;
            } else {
                out[w++] = '?';
                while (((unsigned char)*in & 0xC0) == 0x80) ++in;
            }
        }
    out[w] = 0;
    return (int)w;
}

// The label: info.name if not empty, else the folder name; ASCII only; at most PK_LABEL_MAX bytes. cap >= 19.
static int CuPackLabel(const CuPackInfo *p, const char *folder, char *out, size_t cap)
{
    char tmp[CU_NAME_MAX + 8];
    int n;
    if (!cap) return 0;
    CuAsciiOnly(p && p->name[0] ? p->name : folder, tmp, sizeof tmp);
    n = (int)strlen(tmp);
    if (n > PK_LABEL_MAX) n = PK_LABEL_MAX;
    if ((size_t)n >= cap) n = (int)cap - 1;
    memcpy(out, tmp, (size_t)n);
    out[n] = 0;
    return n;
}

// head = [v<version>] [by <author>] built from ver[0..vl) and aut[0..al); returns the length
static int PkHead(char *b, const char *ver, int vl, const char *aut, int al)
{
    int w = 0;
    if (vl > 0) {
        if (ver[0] != 'v' && ver[0] != 'V') b[w++] = 'v';
        memcpy(b + w, ver, (size_t)vl), w += vl;
    }
    if (al > 0) {
        if (w) b[w++] = ' ';
        memcpy(b + w, "by ", 3), w += 3;
        memcpy(b + w, aut, (size_t)al), w += al;
    }
    b[w] = 0;
    return w;
}

// The help line of a pack row (limit PK_LINE_MAX, out cap >= 53). Decision 2: the description (CuPackInfo.desc), ASCII
// only and cut to the limit, when it is not empty; else head + " - " + tail (head = v<version> by <author>; tail by state;
// the author is cut first, then the version, never the tail). Returns the length.
static int CuPackLine(const CuPackInfo *p, int state, int files, int conflicts, char *out, size_t cap)
{
    char desc[PK_LINE_MAX + 4], ver[32], aut[CU_NAME_MAX + 8], head[160], tail[64], line[PK_LINE_MAX + 200];
    int vFull, aFull, vl, al, hl, w;
    if (!cap) return 0;
    CuAsciiOnly(p->desc, desc, sizeof desc);  // (the description can be up to 127; sizeof desc cuts it at 55, then at 52)
    if (desc[0]) {
        int dn = (int)strlen(desc);
        if (dn > PK_LINE_MAX) dn = PK_LINE_MAX;
        if ((size_t)dn >= cap) dn = (int)cap - 1;
        memcpy(out, desc, (size_t)dn);
        out[dn] = 0;
        return dn;
    }
    CuAsciiOnly(p->version, ver, sizeof ver);
    CuAsciiOnly(p->author, aut, sizeof aut);
    vFull = (int)strlen(ver);
    aFull = (int)strlen(aut);
    switch (state) {
    case CU_PS_ON:
    case CU_PS_ON_INI:
        sprintf_s(tail, sizeof tail, "%d file%s, %d conflict%s", files, files == 1 ? "" : "s", conflicts, conflicts == 1 ? "" : "s");
        break;
    case CU_PS_OFF_ORDER: strcpy_s(tail, sizeof tail, PK_W_TAIL_OFF_ORDER); break;
    case CU_PS_OFF_INI: strcpy_s(tail, sizeof tail, PK_W_TAIL_OFF_INI); break;
    case CU_PS_OFF_FOLDER: strcpy_s(tail, sizeof tail, PK_W_TAIL_OFF_FOLDER); break;
    default: strcpy_s(tail, sizeof tail, PK_W_TAIL_OFF_TOOMANY); break;
    }
    vl = vFull;
    al = aFull;
    for (;;) {
        hl = PkHead(head, ver, vl, aut, al);
        if ((hl ? hl + 3 : 0) + (int)strlen(tail) <= PK_LINE_MAX) break;
        if (al > 0) --al;                 // the author first, from its end
        else if (vl > 0) --vl;            // then the version
        else break;                       // nothing left to cut but the tail (never cut)
    }
    if (hl) sprintf_s(line, sizeof line, "%s - %s", head, tail);
    else {
        strcpy_s(line, sizeof line, tail);
        if (line[0] >= 'a' && line[0] <= 'z') line[0] = (char)(line[0] - 'a' + 'A');
    }
    w = (int)strlen(line);
    if ((size_t)w >= cap) w = (int)cap - 1;
    memcpy(out, line, (size_t)w);
    out[w] = 0;
    return w;
}

#endif  // PACKS_SIM_H
