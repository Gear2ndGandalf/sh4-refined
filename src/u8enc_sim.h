// v3.75 unit E (B3-10, B3-08): text-encoding rules that need no game state (test\u8enc_test.c).
//   IniEncKind / IniEncToUtf8: a settings file saved by Notepad as "Unicode" (UTF-16 LE / BE with a BOM) or "UTF-8 with BOM" is
//     turned into the UTF-8 without BOM that the rest of the dll reads (GetPrivateProfileStringA keeps the raw bytes; U8Normalize).
//   U8MixedFromAcp: a text that mixes UTF-8 (custom\ pack and file names) with ACP bytes (the game folder's path from the A APIs)
//     becomes UTF-8 throughout: every valid UTF-8 sequence is kept as it is, only the other high bytes are read as the ACP.
// Needs <windows.h> (the ACP conversion) and u8name_sim.h (U8Valid).
#pragma once
#include "u8name_sim.h"

enum { INIENC_NONE = 0, INIENC_U16LE = 1, INIENC_U16BE = 2, INIENC_U8BOM = 3 };
static int IniEncKind(const unsigned char *b, size_t n)
{
    if (n >= 2 && b[0] == 0xFF && b[1] == 0xFE) return INIENC_U16LE;
    if (n >= 2 && b[0] == 0xFE && b[1] == 0xFF) return INIENC_U16BE;
    if (n >= 3 && b[0] == 0xEF && b[1] == 0xBB && b[2] == 0xBF) return INIENC_U8BOM;
    return INIENC_NONE;
}
// The UTF-8 (no BOM, no terminator) of the file bytes in[0..n) of the kind IniEncKind named. Returns the length written, or
// (size_t)-1 when out (cap bytes; cap >= n * 3 / 2 + 4 always fits) is too small. An unpaired surrogate becomes U+FFFD; a last odd
// byte is dropped.
static size_t IniEncToUtf8(int kind, const unsigned char *in, size_t n, char *out, size_t cap)
{
    size_t o = 0, i;
    if (kind == INIENC_U8BOM) {
        if (n < 3 || n - 3 > cap) return (size_t)-1;
        memcpy(out, in + 3, n - 3);
        return n - 3;
    }
    if (kind != INIENC_U16LE && kind != INIENC_U16BE) return (size_t)-1;
    for (i = 2; i + 1 < n; i += 2) {
        unsigned c = kind == INIENC_U16LE ? (unsigned)(in[i] | in[i + 1] << 8) : (unsigned)(in[i] << 8 | in[i + 1]);
        if (c >= 0xD800 && c < 0xDC00 && i + 3 < n) {  // a high surrogate: its low half follows
            const unsigned d = kind == INIENC_U16LE ? (unsigned)(in[i + 2] | in[i + 3] << 8) : (unsigned)(in[i + 2] << 8 | in[i + 3]);
            if (d >= 0xDC00 && d < 0xE000) {
                c = 0x10000 + ((c - 0xD800) << 10) + (d - 0xDC00);
                i += 2;
            } else c = 0xFFFD;
        } else if (c >= 0xD800 && c < 0xE000) c = 0xFFFD;
        if (o + 4 > cap) return (size_t)-1;
        if (c < 0x80) out[o++] = (char)c;
        else if (c < 0x800) out[o++] = (char)(0xC0 | c >> 6), out[o++] = (char)(0x80 | (c & 63));
        else if (c < 0x10000) out[o++] = (char)(0xE0 | c >> 12), out[o++] = (char)(0x80 | (c >> 6 & 63)), out[o++] = (char)(0x80 | (c & 63));
        else out[o++] = (char)(0xF0 | c >> 18), out[o++] = (char)(0x80 | (c >> 12 & 63)), out[o++] = (char)(0x80 | (c >> 6 & 63)),
             out[o++] = (char)(0x80 | (c & 63));
    }
    return o;
}

// 1 when s[i..] starts a valid UTF-8 sequence of 2..4 bytes (*len = its length).
static int U8SeqAt(const char *s, size_t n, size_t i, size_t *len)
{
    const unsigned char c = (unsigned char)s[i];
    const size_t l = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 0;
    if (!l || i + l > n || !U8Valid(s + i, l)) return 0;
    *len = l;
    return 1;
}
// s[0..n) -> out (cap bytes, terminated). Returns the length, or (size_t)-1 when it does not fit (cap >= n * 3 + 1 always does).
static size_t U8MixedFromAcp(const char *s, size_t n, char *out, size_t cap)
{
    size_t i = 0, o = 0, l;
    while (i < n) {
        if ((unsigned char)s[i] < 0x80) {
            if (o + 2 > cap) return (size_t)-1;
            out[o++] = s[i++];
        } else if (U8SeqAt(s, n, i, &l)) {
            if (o + l + 1 > cap) return (size_t)-1;
            memcpy(out + o, s + i, l), o += l, i += l;
        } else {  // a run of ACP bytes up to the next ASCII byte or valid sequence
            WCHAR w[512];
            size_t j = i, m;
            int wn, un;
            while (j < n && j - i < 256 && (unsigned char)s[j] >= 0x80 && !(j > i && U8SeqAt(s, n, j, &m))) ++j;
            wn = MultiByteToWideChar(CP_ACP, 0, s + i, (int)(j - i), w, 512);
            un = wn > 0 ? WideCharToMultiByte(CP_UTF8, 0, w, wn, out + o, (int)(cap - o - 1), NULL, NULL) : 0;
            if (un <= 0) return (size_t)-1;
            o += (size_t)un, i = j;
        }
    }
    if (o + 1 > cap) return (size_t)-1;
    out[o] = 0;
    return o;
}
