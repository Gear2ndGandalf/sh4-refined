// v3.75 IV375: the ONE small reader for ini values (plain C, no Windows calls; the dll and test\inival_test.c include it).
// The common defect it ends: a misspelt, empty or "On"-instead-of-"1" value silently became Off / the first value /
// 0, in places live within a second of saving the ini (GpIniPoll). The rules:
//   - a switch accepts On / Off / 1 / 0 / Yes / No / True / False, any letter case, surrounding spaces ignored;
//   - a word list accepts its words in any letter case (and a number where the old code accepted one);
//   - an integer accepts a decimal number (clamped by the caller's range, as the old code clamped);
//   - an EMPTY or UNKNOWN value keeps the CURRENT value (at start: the default); *ok = 0 tells the caller, which
//     logs ONE line per key per session (IvFirst gives the once-only gate).
#ifndef INIVAL_SIM_H
#define INIVAL_SIM_H
#include <stdlib.h>
#include <string.h>
#include <limits.h>

static int IvLow(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
static int IvSp(int c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }
// v3.75 SH4-375-102: where the value ends: at the first ';' that starts the text or follows a space / tab (an ini comment,
// "Off ; comment"); anyWord: at ANY ';' ("On;comment": no switch word, number or listed word contains one). Every Iv* reader
// goes through here; none reads free text (names / paths use GetPrivateProfileString), so a ';' inside a word never matters.
static const char *IvEnd(const char *s, int anyWord)
{
    const char *p;
    for (p = s; *p; ++p)
        if (*p == ';' && (anyWord || p == s || p[-1] == ' ' || p[-1] == '\t')) break;
    return p;
}
// s trimmed of spaces on both sides (and of a ; comment), case-insensitively equal to w
static int IvEq(const char *s, const char *w)
{
    const char *e;
    if (!s || !w) return 0;
    while (IvSp((unsigned char)*s)) ++s;
    e = IvEnd(s, 1);
    while (e > s && IvSp((unsigned char)e[-1])) --e;
    while (s < e && *w && IvLow((unsigned char)*s) == IvLow((unsigned char)*w)) ++s, ++w;
    return s == e && !*w;
}
// a decimal number (optional sign) before any ; comment: 1 and *out (saturated to int), else 0. lenient: anything may follow
// the digits ("30fps" = 30, what GetPrivateProfileInt read); strict: only spaces
static int IvNum(const char *s, int *out, int lenient)
{
    long long v = 0;
    int neg = 0, digits = 0;
    const char *e;
    if (!s) return 0;
    while (IvSp((unsigned char)*s)) ++s;
    e = IvEnd(s, 1);
    if (s < e && (*s == '-' || *s == '+')) neg = *s++ == '-';
    for (; s < e && *s >= '0' && *s <= '9'; ++s, ++digits)
        if (v < 100000000000LL) v = v * 10 + (*s - '0');
    while (s < e && IvSp((unsigned char)*s)) ++s;
    if (!digits || (!lenient && s < e)) return 0;
    if (neg) v = -v;
    *out = v > INT_MAX ? INT_MAX : v < INT_MIN ? INT_MIN : (int)v;
    return 1;
}
// the whole value is a decimal number (strict: for word-or-number keys, where "autoo" and "1 2" are not numbers)
static int IvNumber(const char *s, int *out) { return IvNum(s, out, 0); }
// a switch: 0 / 1; *ok = 0 (and cur) for an empty or unknown value
static int IvSwitch(const char *s, int cur, int *ok)
{
    static const char *const kOn[] = { "On", "1", "Yes", "True" };
    static const char *const kOff[] = { "Off", "0", "No", "False" };
    int i;
    for (i = 0; i < 4; ++i) {
        if (IvEq(s, kOn[i])) return *ok = 1, 1;
        if (IvEq(s, kOff[i])) return *ok = 1, 0;
    }
    return *ok = 0, cur;
}
// a word list: the index of the word; a two-word Off / On list is a switch (its aliases read too); numOk: a number n
// in 0..count-1 is the index n; else *ok = 0 and cur
static int IvWord(const char *s, const char *const *w, int n, int cur, int numOk, int *ok)
{
    int i, num;
    for (i = 0; i < n; ++i)
        if (w[i] && w[i][0] && IvEq(s, w[i])) return *ok = 1, i;
    if (n == 2 && IvEq(w[0], "Off") && IvEq(w[1], "On")) return IvSwitch(s, cur, ok);
    if (numOk && IvNumber(s, &num) && num >= 0 && num < n) return *ok = 1, num;
    return *ok = 0, cur;
}
// an integer clamped to lo..hi (as the old code clamped); *ok = 0 and cur for an empty or non-number
static int IvInt(const char *s, int lo, int hi, int cur, int *ok)
{
    int v;
    if (!IvNum(s, &v, 1)) return *ok = 0, cur;   // v3.75 SH4-375-102: integer keys only read leading digits as before ("30fps" = 30)
    return *ok = 1, v < lo ? lo : v > hi ? hi : v;
}
// an integer that must be one of set[0..n-1] (a frame rate); anything else = cur
static int IvIntIn(const char *s, const int *set, int n, int cur, int *ok)
{
    int v, i;
    if (IvNum(s, &v, 1))
        for (i = 0; i < n; ++i)
            if (set[i] == v) return *ok = 1, v;
    return *ok = 0, cur;
}
// a decimal number clamped to lo..hi (3, 0.5, -1.25); *ok = 0 and cur for an empty or non-number
static double IvDouble(const char *s, double lo, double hi, double cur, int *ok)
{
    char *end;
    double v;
    char tmp[64];
    size_t n;
    if (!s) return *ok = 0, cur;
    while (IvSp((unsigned char)*s)) ++s;
    n = (size_t)(IvEnd(s, 1) - s);   // v3.75 SH4-375-102: a ; comment is cut (strtod needs a terminated copy)
    if (n >= sizeof tmp) return *ok = 0, cur;
    memcpy(tmp, s, n), tmp[n] = 0, s = tmp;
    if (!*s || !(*s == '-' || *s == '+' || *s == '.' || (*s >= '0' && *s <= '9'))) return *ok = 0, cur;
    v = strtod(s, &end);
    if (end == s) return *ok = 0, cur;
    while (IvSp((unsigned char)*end)) ++end;
    if (*end || v != v) return *ok = 0, cur;
    return *ok = 1, v < lo ? lo : v > hi ? hi : v;
}
// a list of hex numbers ("0B, 0C"; separated by commas / spaces): sets set[v] = on for every whole token with lo <= v <= hi
// (a token out of range is ignored as before). Returns how many tokens are NOT hex numbers ("none" read as 0E before).
static int IvHexList(const char *s, unsigned char *set, int on, int lo, int hi)
{
    int bad = 0;
    const char *stop = s ? IvEnd(s, 0) : s;   // v3.75 SH4-375-102: "0B, 0C ; comment" (a ';' after a space / tab; "0e;xx" stays a separator)
    while (s && s < stop) {
        const char *b;
        long v = 0;
        int nd = 0, isHex = 1;
        while (s < stop && (*s == ',' || *s == ';' || IvSp((unsigned char)*s))) ++s;
        if (s >= stop) break;
        for (b = s; s < stop && *s != ',' && *s != ';' && !IvSp((unsigned char)*s); ++s) {
            const int c = IvLow((unsigned char)*s);
            const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
            if (d < 0) isHex = 0;
            else if (nd < 8) v = v * 16 + d, ++nd;
        }
        (void)b;
        if (!isHex) ++bad;
        else if (v >= lo && v <= hi) set[v] = (unsigned char)on;
    }
    return bad;
}
// once-only gate for the "not understood" line: 1 the first time a section / key pair is asked, 0 after (a small table)
static int IvFirst(const char *section, const char *key)
{
    static char seen[96][48];
    char id[48];
    int i, n = 0;
    while (*section && n < 20) id[n++] = (char)IvLow((unsigned char)*section++);
    id[n++] = '/';
    while (*key && n < 46) id[n++] = (char)IvLow((unsigned char)*key++);
    id[n] = 0;
    for (i = 0; i < 96 && seen[i][0]; ++i)
        if (!strcmp(seen[i], id)) return 0;
    if (i < 96) memcpy(seen[i], id, (size_t)n + 1);
    return 1;
}
#endif
