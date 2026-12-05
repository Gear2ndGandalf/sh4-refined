// v3.72 UN372: pure name rules for the user content layer when Content Manager writes UTF-8 names (a Russian pack folder, a
// font stem, load_order.txt). No Windows headers; native test: test\u8name_test.c (test\build_u8name_test.cmd).
// Inside the dll every custom\ path / name is UTF-8 (char); the W APIs (FindFirstFileW / CreateFileW / GetFileAttributesW)
// are called with the UTF-16 of it (u8path.inc). Equal UTF-8 byte strings are equal UTF-16 strings, so name compares stay
// byte compares (custom_sim.h CuStrICmp folds ASCII only: Cyrillic names compare exactly, as Content Manager writes them).
#ifndef U8NAME_SIM_H
#define U8NAME_SIM_H
#include <stddef.h>
#include <string.h>

#define U8_NAME_BYTES 64  // a pack folder name: at most 64 UTF-8 bytes (the manager allows 63; an old zip import 64)

// 1 = s[0..n) is strictly valid UTF-8 (what MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS) accepts: no overlong forms,
// no surrogates, nothing above U+10FFFF, no stray continuation byte, no cut sequence).
static int U8Valid(const char *s, size_t n)
{
    size_t i = 0;
    while (i < n) {
        const unsigned char c = (unsigned char)s[i];
        size_t k;
        unsigned cp;
        if (c < 0x80) { ++i; continue; }
        if (c >= 0xC2 && c <= 0xDF) k = 1, cp = c & 0x1F;
        else if (c >= 0xE0 && c <= 0xEF) k = 2, cp = c & 0x0F;
        else if (c >= 0xF0 && c <= 0xF4) k = 3, cp = c & 0x07;
        else return 0;
        {
            size_t j;
            for (j = 1; j <= k; ++j) {
                if (i + j >= n || ((unsigned char)s[i + j] & 0xC0) != 0x80) return 0;
                cp = (cp << 6) | ((unsigned char)s[i + j] & 0x3F);
            }
        }
        if ((k == 2 && cp < 0x800) || (k == 3 && cp < 0x10000) || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) return 0;
        i += k + 1;
    }
    return 1;
}

// The length of s[0..n) without a cut UTF-8 sequence at its end (a text read in a capped buffer, a value cut to a buffer).
static size_t U8CutPartial(const char *s, size_t n)
{
    size_t i = n, back = 0;
    while (i > 0 && back < 4 && ((unsigned char)s[i - 1] & 0xC0) == 0x80) --i, ++back;  // continuation bytes at the end
    if (i == 0) return n;
    {
        const unsigned char c = (unsigned char)s[i - 1];
        const size_t need = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;  // continuation bytes the lead wants
        if (need > back) return i - 1;  // a lead whose sequence is cut: drop it
        if (c >= 0xC0) return n;        // complete
    }
    return n;  // ASCII last (any continuation bytes before it are not a tail)
}

// The names Content Manager leaves behind while it writes (swap files and its temp folder): never content.
static int U8IsTempName(const char *name)
{
    const size_t n = strlen(name);
    static const char *const sfx[2] = { ".cmtmp", ".cmold" };
    int k;
    for (k = 0; k < 2; ++k) {
        const size_t l = strlen(sfx[k]);
        size_t i;
        if (n < l) continue;
        for (i = 0; i < l; ++i) {
            const int c = (unsigned char)name[n - l + i];
            if ((c >= 'A' && c <= 'Z' ? c + 32 : c) != sfx[k][i]) break;
        }
        if (i == l) return 1;
    }
    {
        static const char pre[] = "_cmtmp_";
        size_t i;
        for (i = 0; pre[i]; ++i) {
            const int c = (unsigned char)name[i];
            if (!c || (c >= 'A' && c <= 'Z' ? c + 32 : c) != pre[i]) return 0;
        }
        return 1;
    }
}

// 1 = a pack folder name that can be used: 1..U8_NAME_BYTES bytes, valid UTF-8, no '?' / '*' (wildcards; a name the ANSI
// calls could not show), no path characters.
static int U8NameOk(const char *name)
{
    const size_t n = strlen(name);
    size_t i;
    if (!n || n > U8_NAME_BYTES || !U8Valid(name, n)) return 0;
    for (i = 0; i < n; ++i)
        if (name[i] == '?' || name[i] == '*' || name[i] == '\\' || name[i] == '/') return 0;
    return 1;
}

// 1 = dir "\" name fits in cap bytes (the terminator included); never a truncated, different name. UTF-8 bytes are never
// fewer than the UTF-16 units, so this also keeps the wide path inside MAX_PATH.
static int U8PathFits(size_t dirLen, size_t nameLen, size_t cap) { return dirLen + 1 + nameLen < cap; }

#endif
