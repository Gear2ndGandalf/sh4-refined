// v3.95.0 KEYS (PLAN_WORDS W2): the pure part of translated menu words: a pack's text\refined.txt (UTF-8, "KEY = text")
// into a table; English in, translation out; no translation = the English pointer itself. No Windows calls, no heap:
// the caller owns the table. Text is Windows-1252 (the game's one-byte letters). Test: test\words_sim_test.c
// v4.2.0 CYR: a table with cyr = 1 also takes Cyrillic letters, as the one-byte codes of cyr_sim.h. Test: test\cyr_sim_test.c
#ifndef WORDS_SIM_H
#define WORDS_SIM_H
#include <string.h>
#include "cyr_sim.h"

typedef struct { const char *key, *en; char kind; unsigned char best; const char *arg; } WdKey;  // kind: L V D T S N; arg: a pattern's marks: w l x
#include "ol_keys.inc"  // WD_KEYS_N, kWdKeys (tools\gen_words_keys.py)

#define WD_FILE_MAX (512 * 1024)
#define WD_LINE_MAX 1024       // raw bytes of one line; a longer one is skipped whole
#define WD_TEXT_MAX 250        // bytes of one translated text (and of an English text looked up)
#define WD_POOL (256 * 1024)   // every translation twice (C string + game bytes; a fake language 30 % longer needs ~110 KB), the made texts last
// v3.95.0 TEXTS: texts put together: a filled pattern ("Seed 12"), two texts in one ("Needs Shadows on. How dark ..."), a text with the
// game's control codes. Their translation is made once at the first look-up and kept: WD_MADE places, the oldest given away
#define WD_MADE 64
#define WD_MADE_MAX 508        // bytes of one made text
#define WD_MADE_SIZE (WD_MADE_MAX + WD_MADE_MAX + 8)
#define WD_FULL (WD_POOL - WD_MADE * WD_MADE_SIZE)  // where the translations end
#define WD_ARGS 6              // marks of a pattern
#define WD_NOKEY 48            // texts noted that have no key
#define WD_NOKEY_SAY 12        // of them named in the log
typedef unsigned long long WdU64;
#define WD_HASH 8192           // open addressing over the English; a power of two, over twice WD_KEYS_N
typedef char WdHashBigEnough[WD_KEYS_N * 2 < WD_HASH ? 1 : -1];

enum { WD_OK, WD_FILE_BIG, WD_FILE_UTF16 };
typedef struct {
    int used;       // translations held
    int unknown;    // lines with a key this version does not have
    int doubled;    // a key given twice in one file (the first wins)
    int empty;      // "KEY =" : English
    int badline;    // no "=", broken UTF-8, a NUL or control byte, a line over WD_LINE_MAX
    int letters;    // a letter that cannot be drawn
    int marks;      // % marks differ from the English
    int toolong;    // over WD_TEXT_MAX (or the pool is full)
    int longer;     // used, but over the best length of its kind (may wrap or be cut)
} WdCount;
typedef struct {
    WdCount count;
    int pooled, files;
    short slot[WD_HASH];            // key index + 1
    int off[WD_KEYS_N];             // pool offset + 1 of the C string; its game bytes follow it
    unsigned char file[WD_KEYS_N];  // the WdRead call that gave it
    char pool[WD_POOL];
    short pat[128];                 // the patterns' key indexes, the most letters first
    int patN, madeN, nokeyN;
    WdU64 made[WD_MADE], none[512], nokey[WD_NOKEY];  // hashes: of the made texts, of texts that stay as they are, of those without a key
    char nokeyT[WD_NOKEY_SAY][64];
    int cyr;      // v4.2.0 CYR: 1 = this table's texts may hold borrowed codes: set between WdClear and WdRead
    int cyrSeen;  // read with cyr 0: a key's text was refused for a Cyrillic letter
} WdTable;

static unsigned WdHashStr(const char *s)  // FNV-1a
{
    unsigned h = 2166136261u;
    while (*s) h = (h ^ (unsigned char)*s++) * 16777619u;
    return h;
}

static void WdClear(WdTable *t)
{
    int i;
    memset(t, 0, sizeof *t);
    for (i = 0; i < WD_KEYS_N; ++i) {
        unsigned h = WdHashStr(kWdKeys[i].en) & (WD_HASH - 1);
        while (t->slot[h]) h = (h + 1) & (WD_HASH - 1);
        t->slot[h] = (short)(i + 1);
        if (kWdKeys[i].arg && t->patN < (int)(sizeof t->pat / sizeof t->pat[0])) {  // v3.95.0 TEXTS: "%s: %s blood." before "%s blood."
            int k = t->patN++;
            for (; k > 0 && strlen(kWdKeys[t->pat[k - 1]].en) < strlen(kWdKeys[i].en); --k) t->pat[k] = t->pat[k - 1];
            t->pat[k] = (short)i;
        }
    }
}

static int WdFind(const WdTable *t, const char *english)  // key index, or -1
{
    unsigned h = WdHashStr(english) & (WD_HASH - 1);
    for (; t->slot[h]; h = (h + 1) & (WD_HASH - 1))
        if (!strcmp(kWdKeys[t->slot[h] - 1].en, english)) return t->slot[h] - 1;
    return -1;
}

// the game's byte-mode string, as sh4windowmod.c Encode writes it (00 80, space = 0, else 0x100 - c, FF FF); -> length
static size_t WdEncode(unsigned char *out, size_t n, const char *s)
{
    size_t k = 0;
    if (n < 4) return 0;
    out[k++] = 0x00;
    out[k++] = 0x80;
    for (; *s && k + 2 < n; ++s) out[k++] = *s == ' ' ? 0 : (unsigned char)(0x100 - (unsigned char)*s);
    out[k++] = 0xFF;
    out[k] = 0xFF;
    return k + 1;
}

// ---- reading
// one UTF-8 letter -> code point and its length; 0 = broken (overlong, surrogate, cut off)
static int WdUtf8(const unsigned char *p, size_t n, unsigned *cp)
{
    unsigned c = p[0], v, min;
    int len, i;
    if (c < 0x80) { *cp = c; return 1; }
    if ((c & 0xE0) == 0xC0) len = 2, v = c & 0x1F, min = 0x80;
    else if ((c & 0xF0) == 0xE0) len = 3, v = c & 0x0F, min = 0x800;
    else if ((c & 0xF8) == 0xF0) len = 4, v = c & 0x07, min = 0x10000;
    else return 0;
    if ((size_t)len > n) return 0;
    for (i = 1; i < len; ++i) {
        if ((p[i] & 0xC0) != 0x80) return 0;
        v = v << 6 | (p[i] & 0x3F);
    }
    if (v < min || v > 0x10FFFF || (v >= 0xD800 && v <= 0xDFFF)) return 0;
    *cp = v;
    return len;
}

// the base letters of U+0100 .. U+017F (Polish, Czech, Hungarian, Turkish, Baltic ...); '.' = handled by name
static const char kWdLatinA[] =
    "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIi..JjKkkLlLlLlLlLlNnNnNnnNnOoOoOo..RrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";
typedef char WdLatinAFull[sizeof kWdLatinA == 0x80 + 1 ? 1 : -1];

// a code point -> Windows-1252 letters appended to out (at most 3); 0 = no such letter in the game's fonts
// v4.2.0 CYR: cyr: Cyrillic letters are their one-byte codes, and a sign whose own code is borrowed never comes out as that code
static int WdLetter(unsigned cp, char *out, int cyr)
{
    const char *s = NULL;
    if (cyr && CyrIsCp(cp)) { out[0] = (char)CyrCode(cp); return out[0] != 0; }
    if (cyr && cp == 0x2116) s = "No";
    else if (cyr && cp <= 0xFF && CyrOwnIndex(cp) >= 0) s = CyrPlain(cp);
    else if (cp == '\t' || cp == 0xA0 || cp == 0x202F) s = " ";
    else if (cp >= 0x20 && cp <= 0x7E) { out[0] = (char)cp; return 1; }
    else if (cp >= 0xA1 && cp <= 0xFF) { out[0] = (char)cp; return 1; }
    else if (cp == 0x2018 || cp == 0x2019 || cp == 0x201A || cp == 0x2032) s = "'";  // typographic marks: plain ones
    else if (cp == 0x201C || cp == 0x201D || cp == 0x201E) s = "\"";
    else if (cp == 0x2010 || cp == 0x2011 || cp == 0x2013 || cp == 0x2014 || cp == 0x2212) s = "-";
    else if (cp == 0x2026) s = "...";
    else if (cp == 0x20AC) s = "EUR";
    else if (cp == 0x0152) s = "OE";
    else if (cp == 0x0153) s = "oe";
    else if (cp == 0x0132) s = "IJ";
    else if (cp == 0x0133) s = "ij";
    else if (cp == 0x0178) s = "\x59";  // Y
    else if (cp >= 0x0100 && cp <= 0x017F) { out[0] = kWdLatinA[cp - 0x100]; return 1; }
    else if (cp == 0x0218) s = "S";
    else if (cp == 0x0219) s = "s";
    else if (cp == 0x021A) s = "T";
    else if (cp == 0x021B) s = "t";
    if (!s) return 0;
    memcpy(out, s, strlen(s) + 1);
    return (int)strlen(s);
}

// a combining mark after a plain letter (files saved in decomposed form): one 1252 letter; 0 = keep the plain letter
static unsigned char WdCompose(unsigned mark, char base, int cyr)
{
    static const struct { unsigned mark; const char *base; unsigned char to[14]; } kC[] = {
        { 0x300, "AEIOUaeiou", { 0xC0, 0xC8, 0xCC, 0xD2, 0xD9, 0xE0, 0xE8, 0xEC, 0xF2, 0xF9 } },
        { 0x301, "AEIOUYaeiouy", { 0xC1, 0xC9, 0xCD, 0xD3, 0xDA, 0xDD, 0xE1, 0xE9, 0xED, 0xF3, 0xFA, 0xFD } },
        { 0x302, "AEIOUaeiou", { 0xC2, 0xCA, 0xCE, 0xD4, 0xDB, 0xE2, 0xEA, 0xEE, 0xF4, 0xFB } },
        { 0x303, "ANOano", { 0xC3, 0xD1, 0xD5, 0xE3, 0xF1, 0xF5 } },
        { 0x308, "AEIOUaeiouy", { 0xC4, 0xCB, 0xCF, 0xD6, 0xDC, 0xE4, 0xEB, 0xEF, 0xF6, 0xFC, 0xFF } },
        { 0x30A, "Aa", { 0xC5, 0xE5 } },
        { 0x327, "Cc", { 0xC7, 0xE7 } } };
    int i;
    if (cyr && mark == 0x306)  // v4.2.0 CYR: the short i (Yo and Yi come from the table below: their bases are the Latin letters)
        return (unsigned char)base == CyrCode(0x438) ? CyrCode(0x439) : (unsigned char)base == CyrCode(0x418) ? CyrCode(0x419) : 0;
    for (i = 0; i < (int)(sizeof kC / sizeof kC[0]); ++i)
        if (kC[i].mark == mark) {
            const char *p = base ? strchr(kC[i].base, base) : NULL;
            return p ? kC[i].to[p - kC[i].base] : 0;
        }
    return 0;
}

// the next % mark from *s: its length (0 = no more). "%%", a printf conversion (no space flag, so "50 % of" is a bare
// mark, not "% o"), or a bare "%"
static int WdMark(const char **s)
{
    const char *p = strchr(*s, '%'), *q;
    if (!p) return 0;
    *s = p;
    if (p[1] == '%') return 2;
    q = p + 1;
    while (*q && strchr("-+#0123456789.*hlLzjtI", *q)) ++q;
    return *q && strchr("diouxXeEfFgGaAcCsSpn", *q) ? (int)(q - p) + 1 : 1;
}

static int WdSameMarks(const char *en, const char *tr)  // the same marks in the same order: anything else could crash
{
    for (;;) {
        const int a = WdMark(&en), b = WdMark(&tr);
        if (a != b || (a && memcmp(en, tr, (size_t)a))) return 0;
        if (!a) return 1;
        en += a;
        tr += b;
    }
}

static void WdLine(WdTable *t, const unsigned char *p, size_t n)
{
    char key[64], text[WD_TEXT_MAX + 8], full[WD_TEXT_MAX + 8];
    size_t i = 0, k = 0, len = 0, lead, tail, enLen;
    const char *en;
    int idx;
    while (n && (p[n - 1] == ' ' || p[n - 1] == '\t')) --n;
    while (i < n && (p[i] == ' ' || p[i] == '\t')) ++i;
    if (i == n || p[i] == '#') return;
    for (; i < n && p[i] != '=' && p[i] != ' ' && p[i] != '\t'; ++i, ++k)
        if (k < sizeof key - 1) key[k] = p[i] >= 'a' && p[i] <= 'z' ? (char)(p[i] - 32) : (char)p[i];
    while (i < n && (p[i] == ' ' || p[i] == '\t')) ++i;
    if (!k || i == n || p[i] != '=') { ++t->count.badline; return; }
    ++i;
    while (i < n && (p[i] == ' ' || p[i] == '\t')) ++i;
    if (k >= sizeof key) { ++t->count.unknown; return; }
    key[k] = 0;
    for (idx = 0; idx < WD_KEYS_N && strcmp(kWdKeys[idx].key, key); ++idx) {}
    if (idx == WD_KEYS_N) { ++t->count.unknown; return; }
    if (i == n) { ++t->count.empty; return; }
    if (t->file[idx]) {  // already given: by an earlier file (it wins, silently) or twice in this one
        if (t->file[idx] == t->files) ++t->count.doubled;
        return;
    }
    while (i < n) {
        unsigned cp;
        char add[8];
        int used = WdUtf8(p + i, n - i, &cp), got;
        if (!used || (cp < 0x20 && cp != '\t') || (cp >= 0x7F && cp <= 0x9F)) { ++t->count.badline; return; }
        i += (size_t)used;
        if (cp >= 0x300 && cp <= 0x36F && len) {
            const unsigned char c = WdCompose(cp, text[len - 1], t->cyr);
            if (c) text[len - 1] = (char)c;
            continue;
        }
        if (t->cyr && cp == 0xAD) continue;  // v4.2.0 CYR: a soft hyphen is not seen
        got = WdLetter(cp, add, t->cyr);
        if (!got) {
            if (!t->cyr && CyrIsCp(cp)) t->cyrSeen = 1;  // v4.2.0 CYR
            ++t->count.letters;
            return;
        }
        if (len + (size_t)got > WD_TEXT_MAX) { ++t->count.toolong; return; }
        memcpy(text + len, add, (size_t)got);
        len += (size_t)got;
    }
    text[len] = 0;
    en = kWdKeys[idx].en;
    if (!WdSameMarks(en, text)) { ++t->count.marks; return; }
    enLen = strlen(en);
    for (lead = 0; en[lead] == ' '; ++lead) {}  // an added sentence starts with a space the file cannot show
    for (tail = 0; tail < enLen - lead && en[enLen - 1 - tail] == ' '; ++tail) {}
    if (lead + len + tail > WD_TEXT_MAX) { ++t->count.toolong; return; }
    memset(full, ' ', lead);
    memcpy(full + lead, text, len);
    memset(full + lead + len, ' ', tail);
    len += lead + tail;
    full[len] = 0;
    if ((size_t)t->pooled + 2 * len + 6 > WD_FULL) { ++t->count.toolong; return; }
    t->off[idx] = t->pooled + 1;
    t->file[idx] = (unsigned char)t->files;
    memcpy(t->pool + t->pooled, full, len + 1);
    t->pooled += (int)len + 1;
    t->pooled += (int)WdEncode((unsigned char *)t->pool + t->pooled, len + 4, full);
    ++t->count.used;
    if (len - lead - tail > kWdKeys[idx].best) ++t->count.longer;
}

// Adds a file's lines to a cleared table. Read the language's own file first, then the plain one: the first wins.
static int WdRead(WdTable *t, const void *data, size_t n)
{
    const unsigned char *p = (const unsigned char *)data, *end = p + n;
    if (n > WD_FILE_MAX) return WD_FILE_BIG;
    if (n >= 2 && ((p[0] == 0xFF && p[1] == 0xFE) || (p[0] == 0xFE && p[1] == 0xFF))) return WD_FILE_UTF16;
    if (n >= 3 && p[0] == 0xEF && p[1] == 0xBB && p[2] == 0xBF) p += 3;
    if (t->files < 255) ++t->files;
    while (p < end) {
        const unsigned char *e = p;
        while (e < end && *e != '\n' && *e != '\r') ++e;
        if ((size_t)(e - p) > WD_LINE_MAX) ++t->count.badline;
        else if (e > p) WdLine(t, p, (size_t)(e - p));
        p = e < end ? e + 1 : e;
    }
    return WD_OK;
}

// ---- v3.95.0 TEXTS: texts that are put together. Nothing is sprintf'd with a pack's words: the filled English is matched against the
// English pattern and the found pieces are copied into the translated one
typedef struct { const char *p; int n; } WdPiece;
typedef struct { char s[WD_MADE_MAX + 1]; int n, hit, over; } WdOut;  // hit: a translation is in it
static void WdPut(WdOut *o, const char *s, int n)
{
    if (o->n + n > WD_MADE_MAX) { o->over = 1; return; }
    memcpy(o->s + o->n, s, (size_t)n);
    o->n += n;
    o->s[o->n] = 0;
}
static int WdMatch(const char *en, const char *s, int n, WdPiece *arg, int k)  // s[0 .. n) is en with its marks filled: their number, or -1
{
    while (*en) {
        const char *m = en;
        const int len = *en == '%' ? WdMark(&m) : 0;
        if (len > 1 && en[1] != '%') {
            const char c = en[len - 1];
            int i = 0, r;
            if (k >= WD_ARGS) return -1;
            for (;; ++i) {  // the shortest piece that lets the rest fit
                if ((i || c == 's') && (r = WdMatch(en + len, s + i, n - i, arg, k + 1)) >= 0) {
                    arg[k].p = s, arg[k].n = i;
                    return r;
                }
                if (i >= n || (c != 's' && !strchr("0123456789+-.eE", s[i]))) return -1;
            }
        }
        if (len == 2) ++en;  // "%%" is drawn as one %
        if (!n || *s != *en) return -1;
        ++en, ++s, --n;
    }
    return n ? -1 : k;
}
static int WdFindN(const WdTable *t, const char *s, int n)
{
    char b[WD_TEXT_MAX + 1];
    if (n <= 0 || n > WD_TEXT_MAX) return -1;
    memcpy(b, s, (size_t)n);
    b[n] = 0;
    return WdFind(t, b);
}
static char WdLower(char c) { const unsigned char u = (unsigned char)c; return (u >= 'A' && u <= 'Z') || (u >= 0xC0 && u <= 0xDE && u != 0xD7) ? (char)(u + 32) : c; }
// v4.2.0 CYR: a translation in small letters. A word is Cyrillic when it holds a borrowed code, or only letters that Russian has too
// ("BCE" -> small ve, es, ie); any other word is Latin, as before
static void WdPutLower(const WdTable *t, const char *tr, WdOut *o)
{
    while (*tr) {
        int n = 0, own = 0, latin = 0, i;
        for (; tr[n]; ++n) {
            const unsigned char u = (unsigned char)tr[n];
            const int mine = t->cyr && CyrOwnIndex(u) >= 0;
            if (!mine && !((u | 32) >= 'a' && (u | 32) <= 'z') && !(u >= 0xC0 && u != 0xD7 && u != 0xF7)) break;
            own |= mine, latin |= !CyrIsLetter(u);
        }
        for (i = 0; i < n; ++i) {
            const char c = t->cyr && (own || !latin) ? (char)CyrSmall((unsigned char)tr[i]) : WdLower(tr[i]);
            WdPut(o, &c, 1);
        }
        tr += n;
        if (*tr) WdPut(o, tr++, 1);
    }
}
static int WdOne(const WdTable *t, const char *s, int n, WdOut *o);
static void WdArg(const WdTable *t, const WdPiece *a, char how, WdOut *o)  // a mark's piece: w a menu word, l one in small letters, x as it is
{
    if (how == 'w' && WdOne(t, a->p, a->n, o)) return;
    if (how == 'l') {
        int i, k;
        for (i = 0; i < WD_KEYS_N; ++i) {
            const char *en = kWdKeys[i].en;
            if (!t->off[i]) continue;
            for (k = 0; k < a->n && en[k] && WdLower(en[k]) == a->p[k]; ++k) {}
            if (k < a->n || en[k]) continue;
            WdPutLower(t, t->pool + t->off[i] - 1, o);
            return;
        }
    }
    WdPut(o, a->p, a->n);
}
static int WdOne(const WdTable *t, const char *s, int n, WdOut *o)  // one whole text or one filled pattern: 1 = it has a key, o holds it
{
    WdPiece arg[WD_ARGS];
    int i = WdFindN(t, s, n), k, a;
    if (i >= 0) {
        const char *tr = t->off[i] ? t->pool + t->off[i] - 1 : NULL;
        if (tr) o->hit = 1, WdPut(o, tr, (int)strlen(tr));
        else WdPut(o, s, n);
        return 1;
    }
    for (k = 0; k < t->patN; ++k) {
        const WdKey *key = &kWdKeys[t->pat[k]];
        const char *p, *m;
        if (WdMatch(key->en, s, n, arg, 0) != (int)strlen(key->arg)) continue;
        if (!t->off[t->pat[k]]) {  // its words are not translated: all of it stays English
            WdPut(o, s, n);
            return 1;
        }
        o->hit = 1;
        for (p = t->pool + t->off[t->pat[k]] - 1, a = 0; *p;) {
            int len;
            m = p;
            len = WdMark(&m);
            if (!len) { WdPut(o, p, (int)strlen(p)); break; }
            WdPut(o, p, (int)(m - p));
            if (len > 1 && m[1] != '%' && a < WD_ARGS) WdArg(t, &arg[a], key->arg[a], o), ++a;
            else WdPut(o, "%", 1);
            p = m + len;
        }
        return 1;
    }
    return 0;
}
static int WdIsOurs(const WdTable *t, const char *s, int n)  // a piece of a translation (look.inc puts a row's translated line behind its English reason)
{
    char b[WD_TEXT_MAX + 1];
    int i, k = 0;
    if (n > WD_TEXT_MAX) return 0;
    if (n > 3 && !memcmp(s + n - 3, "...", 3)) n -= 3;
    memcpy(b, s, (size_t)n);
    b[n] = 0;
    for (i = 0; i < n; ++i) k += (b[i] & 0x80) != 0 || ((b[i] | 32) >= 'a' && (b[i] | 32) <= 'z');
    for (i = 0; i < WD_KEYS_N && k > 1; ++i)
        if (t->off[i] && strstr(t->pool + t->off[i] - 1, b)) return 1;
    return 0;
}
static int WdRun(const WdTable *t, const char *s, int n, WdOut *o)  // a text without control codes: whole, a pattern, else two or more texts in one: 1 = known
{
    static const char *const kSep[] = { "", " ", ": ", ", ", " > " };  // ("": an added sentence brings its own space)
    const WdOut was = *o;
    int i, k;
    if (WdOne(t, s, n, o)) return 1;
    for (i = n - 1; i > 0; --i) {  // the longest first half
        if (s[i] != ' ' && s[i] != ':' && s[i] != ',') continue;
        for (k = 0; k < 5; ++k) {
            const int len = (int)strlen(kSep[k]), rest = i + len;
            int l, r;
            if (rest >= n || memcmp(s + i, kSep[k], (size_t)len) || (!k && s[i] != ' ')) continue;
            *o = was;
            l = WdOne(t, s, i, o);
            if (!l && k != 4) continue;
            if (!l && !(l = WdIsOurs(t, s, i))) continue;
            if (l && k == 4 && o->n == was.n) WdPut(o, s, i);
            WdPut(o, kSep[k], len);
            r = WdRun(t, s + rest, n - rest, o);
            if (r) return 1;
            if ((s[i - 1] == '.' || k == 4) && WdIsOurs(t, s + rest, n - rest)) {
                WdPut(o, s + rest, n - rest);
                return 1;
            }
        }
    }
    *o = was;
    return 0;
}
static int WdTwoLetters(const char *s, int n)
{
    int i;
    for (i = 1; i < n; ++i)
        if ((s[i] | 32) >= 'a' && (s[i] | 32) <= 'z' && (s[i - 1] | 32) >= 'a' && (s[i - 1] | 32) <= 'z') return 1;
    return 0;
}
static void WdNoKey(WdTable *t, WdU64 h, const char *s, int n)  // for the translators: a text on the screen that no key names
{
    int i;
    if (t->nokeyN >= WD_NOKEY || !WdTwoLetters(s, n) || WdIsOurs(t, s, n)) return;
    for (i = 0; i < t->nokeyN; ++i)
        if (t->nokey[i] == h) return;
    if (t->nokeyN < WD_NOKEY_SAY) {
        const int m = n < 63 ? n : 63;
        memcpy(t->nokeyT[t->nokeyN], s, (size_t)m);
        t->nokeyT[t->nokeyN][m] = 0;
    }
    t->nokey[t->nokeyN++] = h;
}
static int WdCtl(const unsigned char *p) { return *p == 0xE0 ? 3 : *p > 0xE0 ? 2 : 0; }  // a control code's bytes; 0 = a letter
// The made translation of a text that is not a key by itself: its place in the pool (a C string; the game's bytes stand WD_MADE_MAX + 2
// behind it), or NULL. msg: the game string it came from, or NULL (s is the text)
static const char *WdMake(WdTable *t, const unsigned char *msg, const char *s)
{
    WdU64 h = 14695981039346656037ull;
    WdOut o;
    unsigned char raw[WD_MADE_MAX + 4];
    int n = 0, i, k, end = 0;
    char *to;
    if (msg) {
        for (i = 2; !(msg[i] == 0xFF && msg[i + 1] == 0xFF); ++i) {  // (FF FF as the second byte of a code does not occur)
            k = WdCtl(msg + i);
            if (i > WD_TEXT_MAX + 40) return NULL;  // (no text of ours is that long)
            if (k) h = (h ^ msg[i]) * 1099511628211ull, h = (h ^ msg[i + 1]) * 1099511628211ull, i += k - 1;
            else h = (h ^ (msg[i] ? 0x100u - msg[i] : ' ')) * 1099511628211ull;
        }
        end = i;
    } else {
        for (; s[n]; ++n) h = (h ^ (unsigned char)s[n]) * 1099511628211ull;
        if (n > WD_TEXT_MAX) return NULL;
    }
    h |= 1;
    if (t->none[h >> 8 & 511] == h) return NULL;
    for (i = 0; i < WD_MADE; ++i)
        if (t->made[i] == h) return t->pool + WD_FULL + i * WD_MADE_SIZE;
    o.n = o.hit = o.over = 0, o.s[0] = 0;
    k = 0;
    if (!msg) {
        if (!WdRun(t, s, n, &o)) WdNoKey(t, h, s, n);
    } else {
        for (i = 2; i < end;) {  // the text between two control codes is one text; the codes (a glyph, a new line, Yes / No) stay
            char b[WD_MADE_MAX + 4];
            const int c = WdCtl(msg + i);
            int m = 0, lead = 0;
            if (c) {
                if (k + c + 4 > WD_MADE_MAX) { o.over = 1; break; }
                memcpy(raw + k, msg + i, (size_t)c);
                k += c, i += c;
                continue;
            }
            for (; i < end && !WdCtl(msg + i); ++i) b[m++] = msg[i] ? (char)(unsigned char)(0x100 - msg[i]) : ' ';
            b[m] = 0;
            o.n = 0, o.s[0] = 0;
            if (!WdRun(t, b, m, &o)) {
                while (b[lead] == ' ') ++lead;  // (the space behind a glyph)
                o.n = 0, o.s[0] = 0;
                WdPut(&o, b, lead);
                if (!lead || !WdRun(t, b + lead, m - lead, &o)) {
                    o.n = 0;
                    WdPut(&o, b, m);
                    WdNoKey(t, h, b, m);
                }
            }
            if (k + o.n + 4 > WD_MADE_MAX) o.over = 1;
            for (m = 0; m < o.n && !o.over; ++m) raw[k++] = o.s[m] == ' ' ? 0 : (unsigned char)(0x100 - (unsigned char)o.s[m]);
        }
    }
    if (!o.hit || o.over) {
        t->none[h >> 8 & 511] = h;
        return NULL;
    }
    i = t->madeN++ % WD_MADE;
    t->made[i] = h;
    to = t->pool + WD_FULL + i * WD_MADE_SIZE;
    memcpy(to, o.s, (size_t)o.n + 1);
    to += WD_MADE_MAX + 2;
    if (msg) {
        to[0] = 0x00, to[1] = (char)0x80;
        memcpy(to + 2, raw, (size_t)k);
        to[2 + k] = to[3 + k] = (char)0xFF;
    } else WdEncode((unsigned char *)to, WD_MADE_MAX + 4, o.s);
    return to - (WD_MADE_MAX + 2);
}

// ---- look-up. t NULL (no table) or no translation: the pointer that came in
static const char *WdText(WdTable *t, const char *english)
{
    const char *m;
    int i;
    if (!t || !english) return english;
    i = WdFind(t, english);
    if (i >= 0) return t->off[i] ? t->pool + t->off[i] - 1 : english;
    m = WdMake(t, NULL, english);
    return m ? m : english;
}

static const unsigned char *WdShow(WdTable *t, const unsigned char *msg)  // a game string (MsgText's answer)
{
    char en[WD_TEXT_MAX + 1];
    const char *s;
    int i, n;
    if (!t || !msg || msg[0] != 0x00 || msg[1] != 0x80) return msg;
    for (n = 0; n < WD_TEXT_MAX && !WdCtl(msg + 2 + n); ++n) en[n] = msg[2 + n] ? (char)(unsigned char)(0x100 - msg[2 + n]) : ' ';
    en[n] = 0;
    if (msg[2 + n] == 0xFF && msg[3 + n] == 0xFF) {  // (another code: the text goes on, or a question ends in FF F6 / FF F7)
        if (!n) return msg;
        i = WdFind(t, en);
        if (i >= 0) {
            if (!t->off[i]) return msg;
            s = t->pool + t->off[i] - 1;
            return (const unsigned char *)s + strlen(s) + 1;
        }
    }
    s = WdMake(t, msg, NULL);
    return s ? (const unsigned char *)s + WD_MADE_MAX + 2 : msg;
}
#endif
