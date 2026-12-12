// ================================================================ v3.69 P5: your data cheats (custom\cheats\cheats.ini), the pure rules
// PLATFORM_DESIGN.md 3.7. No Windows calls: the parser, the validator and the pointer-chain resolver, so test\cheats_sim_test.c
// checks every rule natively. cheats.inc (the dll) reads the files, holds the table and writes from the game tick.
//
// The format (one file per layer: custom\cheats\cheats.ini and custom\<pack>\cheats\cheats.ini; UTF-8, a BOM is skipped,
// at most 64 KB; "; text" after whitespace and whole lines starting with ; or # are comments; keys are case-insensitive):
//   [Cheat.<Name>]       Name: letters, digits, _ - . (1 .. 32); other sections are ignored
//   label=More Ammo      the name for the row of the pack page (v3.70+): at most 18 characters, printable ASCII; default Name
//   desc=Pistol ...      at most 52 characters, printable ASCII; default empty
//   kind=freeze          value (written once when the cheat starts) | freeze (written at every game tick) | patch (v3.70)
//   type=u16             u8 | u16 | u32 | i32 | f32 (the size written: 1, 2, 4, 4, 4 bytes)
//   at=0x01234567        a fixed address in the exe's writable .data / .bss (checked against the image's sections)
//   ptr=0x00FD5A00+0x230+0x10   or a chain: the first number is the address of a pointer in .data / .bss; every number but the
//                        last is added to the pointer and read as the next pointer; the last is added to the final pointer to
//                        make the address (1 .. 5 numbers after the first). Each step is checked (not null, readable).
//                        v3.69 fix 1 (CHE-001): the chain must START at a game global (the first number inside the exe's writable
//                        .data / .bss: refused at parse time otherwise, CHE_PTR_BASE), and every step (each pointer cell read and the
//                        final address) must land in committed writable memory that is MEM_PRIVATE or the exe's own writable
//                        sections: never another module's image, never mapped memory, never a thread's stack, never Refined's own
//                        dll (CheTargetOk, the run time's CheMemWritable in cheats.inc); a step that fails waits (logged once).
//                        v3.75 F-07: MEM_PRIVATE means a LIVE block of the game's own CRT heap only (no freed block, no other heap).
//   value=15             decimal or 0x hex (floats: 1.5); must fit the type
//   on=1                 0 / 1, default 0: the cheat runs only with on=1 (and Your Cheats On, Your Content On)
//   when=...             reserved (pack menus, v3.70): a cheat that has it is refused in v3.69
//   expect= / bytes=     kind=patch only: hex bytes, 1 .. 64, the same count (parsed and checked, then refused: v3.70)
// Every refusal names the cheat, the line and the reason (CheReason); the other cheats of the file still load.
#ifndef CHEATS_SIM_H
#define CHEATS_SIM_H
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#ifdef _MSC_VER
#define _strnicmp_che _strnicmp
#define _snprintf_che(b, n, ...) _snprintf_s(b, n, _TRUNCATE, __VA_ARGS__)
#else
#include <strings.h>
#define _strnicmp_che strncasecmp
#define _snprintf_che snprintf
#endif

#define CHE_FILE_MAX 65536   // bytes of one cheats.ini
#define CHE_VAL_MAX 256      // bytes of one value
#define CHE_NAME_MAX 33      // 32 + NUL
#define CHE_LABEL_MAX 18
#define CHE_DESC_MAX 52
#define CHE_PTR_MAX 5        // offsets after the base
#define CHE_PATCH_MAX 64
#define CHE_PER_FILE 64
#define CHE_TOTAL 128        // all layers

enum { CHEK_NONE, CHEK_VALUE, CHEK_FREEZE, CHEK_PATCH };
enum { CHET_NONE, CHET_U8, CHET_U16, CHET_U32, CHET_I32, CHET_F32 };
enum {
    CHE_OK,
    CHE_BAD_NAME,        // the section name
    CHE_DUP_NAME,        // the same name in this file or a higher layer
    CHE_TOO_LONG,        // a value over 256 bytes
    CHE_BAD_LABEL,       // over 18 characters, or not printable ASCII
    CHE_BAD_DESC,        // over 52 characters, or not printable ASCII
    CHE_NO_KIND,         // kind missing or unknown
    CHE_PATCH_LATER,     // kind=patch: code patches arrive in v3.70 (parsed and checked first)
    CHE_BAD_PATCH,       // kind=patch with a bad at / expect / bytes
    CHE_NO_TYPE,         // type missing or unknown
    CHE_NO_ADDR,         // neither at nor ptr
    CHE_BOTH_ADDR,       // both at and ptr
    CHE_BAD_ADDR,        // at / ptr cannot be read as numbers, or a chain of the wrong length
    CHE_ADDR_RANGE,      // at (or the ptr base) outside the exe's writable .data / .bss
    CHE_NO_VALUE,        // value missing
    CHE_BAD_VALUE,       // value is not a number of the type, or does not fit it
    CHE_BAD_ON,          // on is not 0 or 1
    CHE_WHEN_LATER,      // when=: pack menus come in v3.70
    CHE_OVERLAP,         // its bytes overlap a cheat of a higher layer (or an earlier one of this file)
    CHE_TOO_MANY,        // past 64 cheats a file or 128 in all
    CHE_PTR_BASE,         // v3.69 fix 1 (CHE-001): a ptr chain must start at the address of a pointer in the exe's writable .data / .bss (a game global)
    CHE_REASON_N
};
typedef struct {
    int kind, type, size;           // size: bytes of the type
    char name[CHE_NAME_MAX];
    char label[CHE_LABEL_MAX + 1];  // = the name when absent
    char desc[CHE_DESC_MAX + 1];
    int on;
    int usePtr, nOff;               // usePtr: the chain form
    unsigned at;                    // the address (at) or the pointer's address (the chain's first number)
    unsigned off[CHE_PTR_MAX];
    unsigned char bytes[4];         // the value encoded (little endian)
    int status;                     // CHE_OK or the refusal
    int line;                       // the section's line number (1-based)
    int layer;                      // set by the caller (0 = loose, then the packs in order)
    int nPatch;                     // kind=patch: the byte count (parsed)
} CheCheat;
typedef struct { unsigned lo, hi; } CheRange;   // [lo, hi): a writable data range of the exe image

static const char *CheReason(int c)
{
    static const char *const k[CHE_REASON_N] = {
        "ok", "the section name needs 1 to 32 letters, digits, _ - .", "the same name is already used by a cheat above it",
        "a value is longer than 256 bytes", "label: at most 18 printable ASCII characters", "desc: at most 52 printable ASCII characters",
        "kind must be value, freeze or patch", "kind=patch: code patches arrive in v3.70", "kind=patch needs at, expect and bytes of the same length (1 to 64)",
        "type must be u8, u16, u32, i32 or f32", "at or ptr is needed", "use at or ptr, not both",
        "at / ptr is not a valid address (ptr: a base and 1 to 5 offsets, joined with +)",
        "the address is outside the exe's writable .data / .bss", "value is needed", "value is not a number that fits the type",
        "on must be 0 or 1", "when= comes with the pack menus in v3.70", "its bytes overlap a cheat that has priority", "more than 64 cheats in the file or 128 in all",
        "ptr must start at the address of a pointer in the exe's writable .data / .bss (a game global)"
    };
    return c >= 0 && c < CHE_REASON_N ? k[c] : "?";
}

// ---------------------------------------------------------------- small helpers
static void CheCopy(char *dst, size_t cap, const char *src)  // a bounded copy (always ends in NUL)
{
    size_t n = strlen(src);
    if (n >= cap) n = cap - 1;
    memcpy(dst, src, n);
    dst[n] = 0;
}
static int CheLower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
static int CheEqI(const char *a, const char *b)
{
    for (; *a && *b; ++a, ++b)
        if (CheLower((unsigned char)*a) != CheLower((unsigned char)*b)) return 0;
    return !*a && !*b;
}
static int CheNameOk(const char *s)
{
    size_t n = strlen(s), i;
    if (n < 1 || n > 32) return 0;
    for (i = 0; i < n; ++i) {
        const int c = (unsigned char)s[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '-' || c == '.')) return 0;
    }
    return 1;
}
static int ChePrintable(const char *s, size_t max)  // printable ASCII, at most max characters
{
    size_t n = strlen(s), i;
    if (n > max) return 0;
    for (i = 0; i < n; ++i)
        if ((unsigned char)s[i] < 0x20 || (unsigned char)s[i] > 0x7E) return 0;
    return 1;
}
// an unsigned number: decimal or 0x hex, the whole string, at most 0xFFFFFFFF
static int CheNum(const char *s, unsigned *out)
{
    unsigned long long v = 0;
    int any = 0;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        s += 2;
        for (; *s; ++s) {
            int d;
            if (*s >= '0' && *s <= '9') d = *s - '0';
            else if (*s >= 'a' && *s <= 'f') d = *s - 'a' + 10;
            else if (*s >= 'A' && *s <= 'F') d = *s - 'A' + 10;
            else return 0;
            v = v * 16 + d;
            any = 1;
            if (v > 0xFFFFFFFFull) return 0;
        }
    } else {
        for (; *s; ++s) {
            if (*s < '0' || *s > '9') return 0;
            v = v * 10 + (*s - '0');
            any = 1;
            if (v > 0xFFFFFFFFull) return 0;
        }
    }
    if (!any) return 0;
    *out = (unsigned)v;
    return 1;
}
static void CheTrim(char *s)
{
    char *p = s;
    size_t n;
    while (*p == ' ' || *p == '\t') ++p;
    if (p != s) memmove(s, p, strlen(p) + 1);
    n = strlen(s);
    while (n && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r')) s[--n] = 0;
}
static int CheTypeSize(int t) { return t == CHET_U8 ? 1 : t == CHET_U16 ? 2 : t >= CHET_U32 ? 4 : 0; }
static const char *CheTypeName(int t)
{
    static const char *const k[] = { "?", "u8", "u16", "u32", "i32", "f32" };
    return t >= 0 && t <= CHET_F32 ? k[t] : "?";
}
static const char *CheKindName(int k)
{
    static const char *const n[] = { "?", "value", "freeze", "patch" };
    return k >= 0 && k <= CHEK_PATCH ? n[k] : "?";
}
// value text -> the bytes (little endian) for the type; 0 = not a number of the type / does not fit
static int CheEncode(int type, const char *s, unsigned char out[4])
{
    if (!*s) return 0;
    if (type == CHET_F32) {
        char *end;
        double d;
        float f;
        if ((s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) || strpbrk(s, "nNiI")) return 0;  // no hex, nan, inf
        d = strtod(s, &end);
        if (*end || d != d || fabs(d) > 3.4e38) return 0;
        f = (float)d;
        memcpy(out, &f, 4);
        return 1;
    } else {
        long long v;
        unsigned u;
        if (s[0] == '-') {
            if (type != CHET_I32 || !CheNum(s + 1, &u) || u > 0x80000000u) return 0;
            v = -(long long)u;
        } else {
            if (!CheNum(s, &u)) return 0;
            v = u;
        }
        if (type == CHET_U8 && v > 255) return 0;
        if (type == CHET_U16 && v > 65535) return 0;
        // u32 and i32 (decimal up to 2147483647, or 0x hex up to 0xFFFFFFFF = the bit pattern)
        if (type == CHET_I32 && v > 2147483647ll && !(s[1] == 'x' || s[1] == 'X')) return 0;
        u = (unsigned)v;
        memcpy(out, &u, 4);
        return 1;
    }
}
// "a+b+c" -> numbers; 0 = not 2..CHE_PTR_MAX+1 numbers
static int CheChain(const char *s, unsigned *base, unsigned *off, int *nOff)
{
    char tmp[CHE_VAL_MAX], *p, *q;
    int n = 0;
    unsigned v;
    if (strlen(s) >= sizeof tmp) return 0;
    CheCopy(tmp, sizeof tmp, s);
    p = tmp;
    for (;;) {
        q = strchr(p, '+');
        if (q) *q = 0;
        CheTrim(p);
        if (!CheNum(p, &v)) return 0;
        if (n == 0) *base = v;
        else if (n > CHE_PTR_MAX) return 0;
        else off[n - 1] = v;
        ++n;
        if (!q) break;
        p = q + 1;
    }
    if (n < 2) return 0;
    *nOff = n - 1;
    return 1;
}
static int CheInRanges(const CheRange *r, int n, unsigned va, unsigned len)  // [va, va + len) inside one range
{
    int i;
    if (va + len < va) return 0;
    for (i = 0; i < n; ++i)
        if (va >= r[i].lo && va + len <= r[i].hi) return 1;
    return 0;
}
// the hex bytes of expect= / bytes=: "DC 0D 60" -> count (0 = bad)
static int CheHexBytes(const char *s, unsigned char *out, int max)
{
    int n = 0;
    while (*s) {
        unsigned v = 0;
        int d = 0;
        while (*s == ' ' || *s == '\t') ++s;
        if (!*s) break;
        for (; *s && *s != ' ' && *s != '\t'; ++s) {
            int x;
            if (*s >= '0' && *s <= '9') x = *s - '0';
            else if (*s >= 'a' && *s <= 'f') x = *s - 'a' + 10;
            else if (*s >= 'A' && *s <= 'F') x = *s - 'A' + 10;
            else return 0;
            v = v * 16 + x;
            ++d;
        }
        if (d < 1 || d > 2 || n >= max) return 0;
        out[n++] = (unsigned char)v;
    }
    return n;
}

// ---------------------------------------------------------------- the parser
typedef struct {
    char kind[CHE_VAL_MAX], type[CHE_VAL_MAX], at[CHE_VAL_MAX], ptr[CHE_VAL_MAX], value[CHE_VAL_MAX], on[CHE_VAL_MAX];
    char label[CHE_VAL_MAX], desc[CHE_VAL_MAX], expect[CHE_VAL_MAX], bytes[CHE_VAL_MAX];
    unsigned has;      // bits: CHEH_*
    int longVal;       // a value over 256 bytes (cut)
} CheRaw;
enum { CHEH_KIND = 1, CHEH_TYPE = 2, CHEH_AT = 4, CHEH_PTR = 8, CHEH_VALUE = 16, CHEH_ON = 32, CHEH_WHEN = 64, CHEH_LABEL = 128,
       CHEH_DESC = 256, CHEH_EXPECT = 512, CHEH_BYTES = 1024 };

// judges one collected section: fills c (c->name and c->line are set) and returns its status
static int CheJudge(CheCheat *c, const CheRaw *r, const CheRange *rg, int nRg)
{
    unsigned base = 0;
    memset(c->bytes, 0, sizeof c->bytes);
    c->kind = c->type = c->size = c->on = c->usePtr = c->nOff = c->nPatch = 0;
    c->at = 0;
    memset(c->off, 0, sizeof c->off);
    if (r->longVal) return c->status = CHE_TOO_LONG;
    CheCopy(c->label, sizeof c->label, c->name[0] && strlen(c->name) <= CHE_LABEL_MAX ? c->name : "");
    c->desc[0] = 0;
    if (r->has & CHEH_LABEL) {
        if (!ChePrintable(r->label, CHE_LABEL_MAX) || !r->label[0]) return c->status = CHE_BAD_LABEL;
        CheCopy(c->label, sizeof c->label, r->label);
    }
    if (r->has & CHEH_DESC) {
        if (!ChePrintable(r->desc, CHE_DESC_MAX)) return c->status = CHE_BAD_DESC;
        CheCopy(c->desc, sizeof c->desc, r->desc);
    }
    if (!(r->has & CHEH_KIND)) return c->status = CHE_NO_KIND;
    c->kind = CheEqI(r->kind, "value") ? CHEK_VALUE : CheEqI(r->kind, "freeze") ? CHEK_FREEZE : CheEqI(r->kind, "patch") ? CHEK_PATCH : 0;
    if (!c->kind) return c->status = CHE_NO_KIND;
    if (r->has & CHEH_ON) {
        if (strcmp(r->on, "0") && strcmp(r->on, "1")) return c->status = CHE_BAD_ON;
        c->on = r->on[0] == '1';
    }
    if (c->kind == CHEK_PATCH) {  // checked fully, then refused: v3.70 brings the switch
        unsigned char e[CHE_PATCH_MAX], b[CHE_PATCH_MAX];
        int ne, nb;
        unsigned a;
        if (!(r->has & CHEH_AT) || (r->has & CHEH_PTR) || !CheNum(r->at, &a) || !(r->has & CHEH_EXPECT) || !(r->has & CHEH_BYTES))
            return c->status = CHE_BAD_PATCH;
        ne = CheHexBytes(r->expect, e, CHE_PATCH_MAX);
        nb = CheHexBytes(r->bytes, b, CHE_PATCH_MAX);
        if (ne < 1 || ne != nb) return c->status = CHE_BAD_PATCH;
        c->at = a;
        c->nPatch = ne;
        return c->status = CHE_PATCH_LATER;
    }
    if (!(r->has & CHEH_TYPE)) return c->status = CHE_NO_TYPE;
    c->type = CheEqI(r->type, "u8") ? CHET_U8 : CheEqI(r->type, "u16") ? CHET_U16 : CheEqI(r->type, "u32") ? CHET_U32
            : CheEqI(r->type, "i32") ? CHET_I32 : CheEqI(r->type, "f32") ? CHET_F32 : 0;
    if (!c->type) return c->status = CHE_NO_TYPE;
    c->size = CheTypeSize(c->type);
    if (!(r->has & (CHEH_AT | CHEH_PTR))) return c->status = CHE_NO_ADDR;
    if ((r->has & CHEH_AT) && (r->has & CHEH_PTR)) return c->status = CHE_BOTH_ADDR;
    if (r->has & CHEH_AT) {
        if (!CheNum(r->at, &c->at) || !c->at) return c->status = CHE_BAD_ADDR;
        if (!CheInRanges(rg, nRg, c->at, (unsigned)c->size)) return c->status = CHE_ADDR_RANGE;
    } else {
        if (!CheChain(r->ptr, &base, c->off, &c->nOff)) return c->status = CHE_BAD_ADDR;
        c->usePtr = 1;
        c->at = base;
        if (!base || !CheInRanges(rg, nRg, base, 4)) return c->status = CHE_PTR_BASE;  // v3.69 fix 1 (CHE-001): a chain starts at a game global
    }
    if (!(r->has & CHEH_VALUE)) return c->status = CHE_NO_VALUE;
    if (!CheEncode(c->type, r->value, c->bytes)) return c->status = CHE_BAD_VALUE;
    if (r->has & CHEH_WHEN) return c->status = CHE_WHEN_LATER;
    return c->status = CHE_OK;
}

static void CheSet(char *dst, const char *v, int *longVal)
{
    if (strlen(v) >= CHE_VAL_MAX) {
        *longVal = 1;
        dst[0] = 0;
    } else CheCopy(dst, CHE_VAL_MAX, v);
}

// Reads one file's text; appends to t[*n ..] (the cheats of the layers above are already there: a repeated name is refused).
// ranges: the exe's writable data ranges. A cheat that is refused stays in the table with its status (the report lists it).
// Returns the cheats added. layer is stored in each. *dropped counts the cheats past 64 a file or the table's max (CHE_TOO_MANY).
static int CheParse(const char *text, size_t len, int layer, CheCheat *t, int *n, int max, const CheRange *rg, int nRg, int *dropped)
{
    int added = 0, lineNo = 0, inCheat = 0, perFile = 0;
    size_t i = 0;
    CheRaw raw;
    CheCheat cur;
    char line[CHE_VAL_MAX + 64];
#define CHE_FLUSH() do { if (inCheat) { \
        if (cur.status == CHE_OK || cur.status == 0) CheJudge(&cur, &raw, rg, nRg); \
        if (cur.status == CHE_OK) { int q; for (q = 0; q < *n; ++q) if (CheEqI(t[q].name, cur.name)) { cur.status = CHE_DUP_NAME; break; } } \
        if (*n < max && perFile < CHE_PER_FILE) { cur.layer = layer; t[(*n)++] = cur; ++perFile; ++added; } else ++*dropped; \
        inCheat = 0; } } while (0)
    if (len > CHE_FILE_MAX) len = CHE_FILE_MAX;
    if (len >= 3 && (unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF) i = 3;
    while (i < len) {
        size_t k = 0;
        char *p, *eq, *cm;
        ++lineNo;
        while (i < len && text[i] != '\n') {
            if (k + 1 < sizeof line) line[k++] = text[i];
            ++i;
        }
        if (i < len) ++i;
        line[k] = 0;
        CheTrim(line);
        if (!line[0] || line[0] == ';' || line[0] == '#') continue;
        for (cm = line; *cm; ++cm)  // a comment: ";" after whitespace
            if (*cm == ';' && cm > line && (cm[-1] == ' ' || cm[-1] == '\t')) {
                *cm = 0;
                break;
            }
        CheTrim(line);
        if (line[0] == '[') {
            p = strchr(line, ']');
            CHE_FLUSH();
            if (!p) continue;
            *p = 0;
            if (_strnicmp_che(line + 1, "Cheat.", 6)) continue;  // another section: ignored
            memset(&raw, 0, sizeof raw);
            memset(&cur, 0, sizeof cur);
            cur.line = lineNo;
            inCheat = 1;
            if (strlen(line + 7) > 32 || !CheNameOk(line + 7)) {
                cur.status = CHE_BAD_NAME;
                CheCopy(cur.name, sizeof cur.name, line + 7);
                {  // keep the file's text out of a bad name: shown cleaned
                    char *q;
                    for (q = cur.name; *q; ++q)
                        if ((unsigned char)*q < 0x20 || (unsigned char)*q > 0x7E) *q = '?';
                }
            } else CheCopy(cur.name, sizeof cur.name, line + 7);
            continue;
        }
        if (!inCheat) continue;
        eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        CheTrim(line);
        CheTrim(eq + 1);
        if (CheEqI(line, "kind")) CheSet(raw.kind, eq + 1, &raw.longVal), raw.has |= CHEH_KIND;
        else if (CheEqI(line, "type")) CheSet(raw.type, eq + 1, &raw.longVal), raw.has |= CHEH_TYPE;
        else if (CheEqI(line, "at")) CheSet(raw.at, eq + 1, &raw.longVal), raw.has |= CHEH_AT;
        else if (CheEqI(line, "ptr")) CheSet(raw.ptr, eq + 1, &raw.longVal), raw.has |= CHEH_PTR;
        else if (CheEqI(line, "value")) CheSet(raw.value, eq + 1, &raw.longVal), raw.has |= CHEH_VALUE;
        else if (CheEqI(line, "on")) CheSet(raw.on, eq + 1, &raw.longVal), raw.has |= CHEH_ON;
        else if (CheEqI(line, "label")) CheSet(raw.label, eq + 1, &raw.longVal), raw.has |= CHEH_LABEL;
        else if (CheEqI(line, "desc")) CheSet(raw.desc, eq + 1, &raw.longVal), raw.has |= CHEH_DESC;
        else if (CheEqI(line, "expect")) CheSet(raw.expect, eq + 1, &raw.longVal), raw.has |= CHEH_EXPECT;
        else if (CheEqI(line, "bytes")) CheSet(raw.bytes, eq + 1, &raw.longVal), raw.has |= CHEH_BYTES;
        else if (CheEqI(line, "when")) raw.has |= CHEH_WHEN;
    }
    CHE_FLUSH();
#undef CHE_FLUSH
    return added;
}

// A cheat's byte range [lo, hi) when it has a fixed address (the ptr form: its pointer cell only is known)
static int CheOverlap(const CheCheat *a, const CheCheat *b)
{
    unsigned alo, ahi, blo, bhi;
    if (a->usePtr != b->usePtr) return 0;
    if (a->usePtr) {  // the same chain (cell and offsets) writing overlapping bytes
        int k;
        if (a->at != b->at || a->nOff != b->nOff) return 0;
        for (k = 0; k < a->nOff - 1; ++k)
            if (a->off[k] != b->off[k]) return 0;
        alo = a->off[a->nOff - 1], blo = b->off[b->nOff - 1];
    } else alo = a->at, blo = b->at;
    ahi = alo + (unsigned)a->size, bhi = blo + (unsigned)b->size;
    return alo < bhi && blo < ahi;
}
// The layers' priority: a cheat that overlaps an OK cheat earlier in the table (a higher layer, or earlier in its file) is
// refused. Run after the parse of every file. Returns the refusals made.
static int CheResolveOverlaps(CheCheat *t, int n)
{
    int i, j, k = 0;
    for (i = 0; i < n; ++i) {
        if (t[i].status != CHE_OK) continue;
        for (j = 0; j < i; ++j)
            if (t[j].status == CHE_OK && CheOverlap(&t[j], &t[i])) {
                t[i].status = CHE_OVERLAP;
                ++k;
                break;
            }
    }
    return k;
}

// ---------------------------------------------------------------- the pointer chain at run time (the memory behind callbacks)
typedef struct {
    int (*read32)(void *ctx, unsigned va, unsigned *out);   // 1 = read
    int (*writable)(void *ctx, unsigned va, unsigned len);  // 1 = [va, va + len) is committed, writable data (no code) of the game
    void *ctx;
} CheMem;
enum { CHER_OK, CHER_NULL, CHER_UNREADABLE, CHER_NOT_WRITABLE, CHER_BAD };
// v3.69 fix 1 (CHE-001): the memory class a chain step may land in. memType: the region's Type (private heap / the module images / mapped
// views / other); [va, va + len) in a deny range (any thread's stack that is known, Refined's own dll image) is never allowed;
// MEM_PRIVATE is; a module image only when it is the exe's own writable section (exe: the ranges CheReadSections made); mapped views never.
enum { CHEM_PRIVATE, CHEM_IMAGE, CHEM_MAPPED, CHEM_OTHER };
#define CHE_HEAP_MAX 2048          // heap ranges kept (regions + large busy blocks of every process heap); more are not kept: those addresses are refused
#define CHE_HEAP_BIG 0x40000u      // a busy block of this size or more is listed by itself (it may lie outside every heap region)
// v3.69 fix 2 (CHE-004): when the heap list may be built again after a miss: at most once a second; after refreshes that did not help (the address
// stays outside every heap) the wait doubles (2, 4, 8 s), so a chain that keeps pointing at non-heap memory costs a heap walk every 8 s at most.
// last = the tick count of the last refresh (0 = never), useless = the refreshes in a row that did not turn the miss into a hit
static int CheHeapDue(unsigned now, unsigned last, int useless)
{
    const unsigned wait = 1000u << (useless < 0 ? 0 : useless > 3 ? 3 : useless);
    return !last || now - last >= wait;
}
// v3.75 SH4-375-101: the live-block check (cheats.inc CheLiveBlock) walks the game's heap from its start under the heap's lock; a stale pointer used
// to walk all of it on every tick. Now a tick walks at most CHE_WALK_TICK entries over all chain cheats together (test\cheats_scan_test measures
// the worst of three full walks of a 32 000-entry heap with the low-fragmentation front end: about 70 ns an entry, so at most about 0.07 ms a tick);
// a target not confirmed within its share waits (no write) for that tick.
#define CHE_WALK_TICK 1024u
// the entries the next chain cheat may walk this tick: an equal share of what is left among the chain cheats still to run (left, this one
// included); what one leaves unused passes on, so a stale pointer early in the list cannot starve the cheats after it
static unsigned CheWalkShare(unsigned budget, unsigned walked, int left)
{
    return walked >= budget ? 0 : left < 1 ? budget - walked : (budget - walked) / (unsigned)left;
}
// v3.69 fix 2 (CHE-004): MEM_PRIVATE is allowed only inside a committed range of one of the process's heaps (heap[]: the regions and the large busy
// blocks HeapWalk lists, cheats.inc CheHeapRefresh): so no thread stack, no VirtualAlloc'd buffer (a driver's, the game's own pools outside a heap)
// is ever written. v3.75 F-07: the run time passes heap[] = the one live block of the game's CRT heap that holds [va, va + len) (cheats.inc
// CheLiveBlock), so a freed block, another heap or a heap header never reaches here as allowed; CHE_HEAP_MAX / BIG and CheHeapDue are unused since.
static int CheTargetOk(int memType, unsigned va, unsigned len, const CheRange *exe, int nExe, const CheRange *deny, int nDeny, const CheRange *heap, int nHeap)
{
    const unsigned end = va + len;
    int i;
    if (!len || end < va) return 0;
    for (i = 0; i < nDeny; ++i)
        if (va < deny[i].hi && deny[i].lo < end) return 0;
    if (memType == CHEM_PRIVATE) return CheInRanges(heap, nHeap, va, len);
    return memType == CHEM_IMAGE && CheInRanges(exe, nExe, va, len);
}
// v3.69 fix 2 (audit D2): the restart generation (randomizer.inc g_rsGen: +1 at the first gameplay tick after a New Game / Load Game / Quick Load /
// Continue) moved since the cheats last looked: 1 = write the running value cheats again (a loaded save overwrote the globals), and the generation seen
static int CheRearmDue(int gen, int *seen)
{
    if (gen == *seen) return 0;
    *seen = gen;
    return 1;
}
// v3.69 fix 1 (CHE-002): the destinations of the cheats that write this tick (dest[j] when live[j]), in priority order (the layers' order);
// cheat i about to write [at, at + size): returns the 1-based index of the first higher-priority cheat whose bytes it overlaps, else 0
// (the cheat is then refused while the overlap lasts; this also covers a chain against a fixed address, which CheOverlap cannot compare)
static int CheDestClash(const CheRange *dest, const unsigned char *live, int i, unsigned at, unsigned size)
{
    int j;
    for (j = 0; j < i; ++j)
        if (live[j] && at < dest[j].hi && dest[j].lo < at + size) return j + 1;
    return 0;
}
static const char *CheResolveWhy(int r)
{
    return r == CHER_OK ? "ok" : r == CHER_NULL ? "a pointer in the chain is null (not loaded yet)"
         : r == CHER_UNREADABLE ? "a pointer in the chain points to unreadable memory" : r == CHER_NOT_WRITABLE ? "the address is not writable game data" : "bad cheat";
}
// at: the address (the fixed form or the chain's end). Returns CHER_*.
static int CheResolve(const CheCheat *c, const CheMem *m, unsigned *at)
{
    unsigned p, a;
    int k;
    if (c->size < 1) return CHER_BAD;
    if (!c->usePtr) {
        a = c->at;
    } else {
        if (c->nOff < 1) return CHER_BAD;
        if (!m->writable(m->ctx, c->at, 4) || !m->read32(m->ctx, c->at, &p)) return CHER_UNREADABLE;  // v3.69 fix 1 (CHE-001): the base cell (a game global) is a step too
        for (k = 0; k < c->nOff - 1; ++k) {
            if (!p) return CHER_NULL;
            if (p < 0x10000 || p >= 0x7FFE0000u || p + c->off[k] < p) return CHER_UNREADABLE;
            if (!m->writable(m->ctx, p + c->off[k], 4)) return CHER_NOT_WRITABLE;  // v3.69 fix 1 (CHE-001): every pointer cell must be writable game memory
            if (!m->read32(m->ctx, p + c->off[k], &p)) return CHER_UNREADABLE;
        }
        if (!p) return CHER_NULL;
        if (p < 0x10000 || p >= 0x7FFE0000u || p + c->off[c->nOff - 1] < p) return CHER_UNREADABLE;
        a = p + c->off[c->nOff - 1];
    }
    if (a < 0x10000 || a >= 0x7FFE0000u || a + (unsigned)c->size < a) return CHER_UNREADABLE;
    if (!m->writable(m->ctx, a, (unsigned)c->size)) return CHER_NOT_WRITABLE;
    *at = a;
    return CHER_OK;
}

// ---------------------------------------------------------------- the report line of one cheat (the log and the tests)
static void CheDescribe(const CheCheat *c, char *out, size_t cap)
{
    char a[160];
    if (c->usePtr) {
        int k, w = _snprintf_che(a, sizeof a, "ptr 0x%08X", c->at);
        for (k = 0; k < c->nOff && w > 0 && w < (int)sizeof a - 14; ++k) w += _snprintf_che(a + w, sizeof a - w, "+0x%X", c->off[k]);
    } else _snprintf_che(a, sizeof a, "at 0x%08X", c->at);
    if (c->kind == CHEK_PATCH) _snprintf_che(out, cap, "[Cheat.%s] kind=patch at 0x%08X, %d byte(s)", c->name, c->at, c->nPatch);
    else if (c->type == CHET_F32) {
        float f;
        memcpy(&f, c->bytes, 4);
        _snprintf_che(out, cap, "[Cheat.%s] %s %s %s = %g", c->name, CheKindName(c->kind), CheTypeName(c->type), a, (double)f);
    } else {
        unsigned u = 0;
        memcpy(&u, c->bytes, (size_t)(c->size > 0 ? c->size : 0));
        if (c->type == CHET_I32) _snprintf_che(out, cap, "[Cheat.%s] %s %s %s = %d", c->name, CheKindName(c->kind), CheTypeName(c->type), a, (int)u);
        else _snprintf_che(out, cap, "[Cheat.%s] %s %s %s = %u", c->name, CheKindName(c->kind), CheTypeName(c->type), a, u);
    }
}

// ---------------------------------------------------------------- v3.74 MENU374B: a cheat switched from the Options (its on= line)
// The pack page's cheat rows (packrows.inc) write the cheat's own on= key in its cheats.ini, nothing else: CheSetOnText makes the
// new file text from the old one. The lines are read exactly as CheParse reads them (split at '\n', trimmed, ';' / '#' lines
// and "; text" after whitespace are comments, a line starting with '[' ends a section). The FIRST [Cheat.<name>] section (case
// ignored, as CheParse's duplicate rule: a later one is refused) is the cheat; in it the LAST on= line is the one CheParse keeps,
// and only its value (the characters between the '=' plus its blanks and the comment / blanks / line end) becomes "0" or "1".
// Every other byte is kept: BOM, comments, order, CRLF / LF, a missing final newline. A section without an on= line gets
// "on=<d>" as the line right after its header, with the header's own line ending (a header that ends the file: the file's
// first line ending, else CRLF; the file still has no final newline). Off for a cheat with no on= line is already true.
// CHE_SET_WRITE: out / *outLen hold the new text; CHE_SET_SAME: the file already says it (nothing to write); CHE_SET_NONE: no
// such cheat; CHE_SET_BIG: over CHE_FILE_MAX or over cap; CHE_SET_BAD: a NUL byte in the text or a name CheParse never accepts.
enum { CHE_SET_BAD = -3, CHE_SET_BIG = -2, CHE_SET_NONE = -1, CHE_SET_WRITE = 1, CHE_SET_SAME = 2 };
static int CheIsBlank(char c) { return c == ' ' || c == '\t' || c == '\r'; }
static int CheSetOnText(const char *text, size_t len, const char *name, int on, char *out, size_t cap, size_t *outLen)
{
    size_t i = 0, hdrNext = 0, hdrEnd = 0, vs = 0, ve = 0, nl = name ? strlen(name) : 0;
    int inSect = 0, found = 0, haveOn = 0;
    const char dg = on ? '1' : '0';
    *outLen = 0;
    if (!text || !name || nl < 1 || nl > 32 || !CheNameOk(name)) return CHE_SET_BAD;
    if (len > CHE_FILE_MAX) return CHE_SET_BIG;
    if (len && memchr(text, 0, len)) return CHE_SET_BAD;
    if (len >= 3 && (unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF) i = 3;
    while (i < len) {
        size_t ls = i, le, a, b, c;
        const char *eq;
        while (i < len && text[i] != '\n') ++i;
        le = i;
        if (i < len) ++i;  // past the '\n'
        a = ls, b = le;
        while (a < b && CheIsBlank(text[a])) ++a;
        while (b > a && CheIsBlank(text[b - 1])) --b;
        if (a == b || text[a] == ';' || text[a] == '#') continue;
        for (c = a + 1; c < b; ++c)  // a comment: ";" after whitespace
            if (text[c] == ';' && (text[c - 1] == ' ' || text[c - 1] == '\t')) {
                b = c;
                break;
            }
        while (b > a && CheIsBlank(text[b - 1])) --b;
        if (text[a] == '[') {
            const char *close;
            if (inSect) break;  // the cheat's section ends here
            if (found) continue;  // (a second section of the same name: CheParse refuses it)
            close = (const char *)memchr(text + a, ']', b - a);
            if (close && (size_t)(close - text) >= a + 7 && !_strnicmp_che(text + a + 1, "Cheat.", 6) &&
                (size_t)(close - text) - (a + 7) == nl && !_strnicmp_che(text + a + 7, name, nl)) {
                inSect = found = 1;
                hdrEnd = le, hdrNext = i;
            }
            continue;
        }
        if (!inSect) continue;
        eq = (const char *)memchr(text + a, '=', b - a);
        if (!eq) continue;
        {
            size_t k0 = a, k1 = (size_t)(eq - text);
            while (k1 > k0 && CheIsBlank(text[k1 - 1])) --k1;
            if (k1 - k0 != 2 || CheLower((unsigned char)text[k0]) != 'o' || CheLower((unsigned char)text[k0 + 1]) != 'n') continue;
        }
        vs = (size_t)(eq - text) + 1;
        while (vs < b && CheIsBlank(text[vs])) ++vs;
        ve = b < vs ? vs : b;
        haveOn = 1;  // (the last on= line of the section wins, as in CheParse)
    }
    if (!found) return CHE_SET_NONE;
    if (haveOn) {
        if (ve - vs == 1 && text[vs] == dg) return CHE_SET_SAME;
        if (len - (ve - vs) + 1 > cap) return CHE_SET_BIG;
        memcpy(out, text, vs);
        out[vs] = dg;
        memcpy(out + vs + 1, text + ve, len - ve);
        *outLen = len - (ve - vs) + 1;
        return CHE_SET_WRITE;
    }
    if (!on) return CHE_SET_SAME;  // no on= line: the cheat is off already
    {
        char ins[8];
        size_t n = 0, at;
        if (hdrNext > hdrEnd) {  // the header's line has its '\n': "on=1" + the same line ending, right after it
            at = hdrNext;
            ins[n++] = 'o', ins[n++] = 'n', ins[n++] = '=', ins[n++] = dg;
            if (hdrEnd > 0 && text[hdrEnd - 1] == '\r') ins[n++] = '\r';
            ins[n++] = '\n';
        } else {  // the header ends the file: a line ending, then "on=1" (still no final newline)
            const char *f = len ? (const char *)memchr(text, '\n', len) : NULL;
            at = len;
            if (len && text[len - 1] == '\r') ins[n++] = '\n';
            else {
                if (!f || (f > text && f[-1] == '\r')) ins[n++] = '\r';
                ins[n++] = '\n';
            }
            ins[n++] = 'o', ins[n++] = 'n', ins[n++] = '=', ins[n++] = dg;
        }
        if (len + n > cap) return CHE_SET_BIG;
        memcpy(out, text, at);
        memcpy(out + at, ins, n);
        memcpy(out + at + n, text + at, len - at);
        *outLen = len + n;
        return CHE_SET_WRITE;
    }
}
#endif
