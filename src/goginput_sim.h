// v3.71 P3: GOG's controller layer diagnostic, the pure rules (padwatch.inc PwGogDiag; test\goginput_sim_test.c).
// The Xbox Series X report (a tester, 2026-12-03): their dinput8.dll was an older GOG build and the pad had no goginput.ini
// section; a repair of the install fixed it. The log now says so by itself: dinput8.dll size + md5 (+ file version, read by
// the caller), and whether goginput.ini has a section whose guid = PPPPVVVV-0000-0000-0000-504944564944 names the open pad.
// All pure: text in, answers out (the file reads are padwatch.inc's, once, on a short-lived thread).
#ifndef GOGINPUT_SIM_H
#define GOGINPUT_SIM_H

#include <string.h>
#include <stdio.h>

#define GG_DINPUT_SIZE 608256ul
#define GG_DINPUT_MD5 "47f41841eb0c06a884db0b3f3c657c50"

// ---- md5 (RFC 1321), enough for a 600 KB file
typedef struct { unsigned long a, b, c, d; unsigned long long n; unsigned char buf[64]; unsigned fill; } GgMd5;
#define GG_ROL(x, s) ((((x) << (s)) | ((x) >> (32 - (s)))) & 0xFFFFFFFFul)
static void GgMd5Block(GgMd5 *m, const unsigned char *p)
{
    static const unsigned long K[64] = {
        0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501, 0x698098d8, 0x8b44f7af,
        0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821, 0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa,
        0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8, 0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8,
        0x676f02d9, 0x8d2a4c8a, 0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
        0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665, 0xf4292244, 0x432aff97,
        0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1, 0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1,
        0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391 };
    static const unsigned char S[64] = { 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 5, 9, 14, 20, 5, 9, 14, 20,
        5, 9, 14, 20, 5, 9, 14, 20, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 6, 10, 15, 21, 6, 10, 15, 21,
        6, 10, 15, 21, 6, 10, 15, 21 };
    unsigned long w[16], a = m->a, b = m->b, c = m->c, d = m->d;
    int i;
    for (i = 0; i < 16; ++i) w[i] = p[i * 4] | (unsigned long)p[i * 4 + 1] << 8 | (unsigned long)p[i * 4 + 2] << 16 | (unsigned long)p[i * 4 + 3] << 24;
    for (i = 0; i < 64; ++i) {
        unsigned long f, t;
        int g;
        if (i < 16) f = (b & c) | (~b & d), g = i;
        else if (i < 32) f = (d & b) | (~d & c), g = (5 * i + 1) & 15;
        else if (i < 48) f = b ^ c ^ d, g = (3 * i + 5) & 15;
        else f = c ^ (b | (~d & 0xFFFFFFFFul)), g = (7 * i) & 15;
        t = d, d = c, c = b;
        b = (b + GG_ROL((a + f + K[i] + w[g]) & 0xFFFFFFFFul, S[i])) & 0xFFFFFFFFul;
        a = t;
    }
    m->a = (m->a + a) & 0xFFFFFFFFul, m->b = (m->b + b) & 0xFFFFFFFFul, m->c = (m->c + c) & 0xFFFFFFFFul, m->d = (m->d + d) & 0xFFFFFFFFul;
}
static void GgMd5Init(GgMd5 *m) { m->a = 0x67452301ul, m->b = 0xefcdab89ul, m->c = 0x98badcfeul, m->d = 0x10325476ul, m->n = 0, m->fill = 0; }
static void GgMd5Add(GgMd5 *m, const void *data, unsigned long len)
{
    const unsigned char *p = (const unsigned char *)data;
    m->n += len;
    while (len) {
        unsigned take = 64 - m->fill;
        if (take > len) take = (unsigned)len;
        memcpy(m->buf + m->fill, p, take);
        m->fill += take, p += take, len -= take;
        if (m->fill == 64) GgMd5Block(m, m->buf), m->fill = 0;
    }
}
static void GgMd5Hex(GgMd5 *m, char out[33])  // 32 lower-case hex characters + NUL
{
    unsigned long long bits = m->n * 8;
    unsigned char pad = 0x80, z = 0, len[8];
    unsigned long v[4];
    int i, j;
    GgMd5Add(m, &pad, 1);
    while (m->fill != 56) GgMd5Add(m, &z, 1);
    for (i = 0; i < 8; ++i) len[i] = (unsigned char)(bits >> (8 * i));
    GgMd5Add(m, len, 8);
    v[0] = m->a, v[1] = m->b, v[2] = m->c, v[3] = m->d;
    for (i = 0; i < 4; ++i) for (j = 0; j < 4; ++j) snprintf(out + i * 8 + j * 2, 3, "%02x", (unsigned)((v[i] >> (8 * j)) & 0xFF));
    out[32] = 0;
}

// ---- goginput.ini
static int GgLower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
// Does the text hold a section ([name], not [general]) with "guid = PPPPVVVV-0000-0000-0000-504944564944" for this pad?
// (the same key buttoncfg.inc's PadListed searches for; here a real section line is required, comments are skipped)
static int GgHasPadSection(const char *text, unsigned long vid, unsigned long pid)
{
    char key[40];
    const char *p = text;
    int inSec = 0;
    if (!text) return 0;
    snprintf(key, sizeof key, "%04lx%04lx-0000-0000-0000-504944564944", pid & 0xFFFF, vid & 0xFFFF);
    while (*p) {
        const char *e = p, *q;
        while (*e && *e != '\n') ++e;
        q = p;
        while (q < e && (*q == ' ' || *q == '\t')) ++q;
        if (q < e && *q == '[') {
            const char *r = q + 1, *s = r;
            while (s < e && *s != ']') ++s;
            inSec = s < e && !((s - r) == 7 && !_strnicmp(r, "general", 7));
        } else if (inSec && q < e && *q != ';' && *q != '#') {
            if (e - q >= 4 && !_strnicmp(q, "guid", 4)) {
                const char *v = q + 4;
                while (v < e && (*v == ' ' || *v == '\t')) ++v;
                if (v < e && *v == '=') {
                    size_t i = 0;
                    ++v;
                    while (v < e && (*v == ' ' || *v == '\t')) ++v;
                    while (i < 36 && v + i < e && GgLower((unsigned char)v[i]) == key[i]) ++i;
                    if (i == 36 && key[i] == 0 && (v + i == e || v[i] == ' ' || v[i] == '\t' || v[i] == '\r' || v[i] == ';')) return 1;
                }
            }
        }
        p = *e ? e + 1 : e;
    }
    return 0;
}
// 1 when GOG's own dinput8.dll build (size and md5 both match)
static int GgDinputCurrent(unsigned long size, const char *md5hex) { return size == GG_DINPUT_SIZE && md5hex && !_stricmp(md5hex, GG_DINPUT_MD5); }
// the verdict: 0 = fine (current dll, the pad has a section or no pad is open), 1 = say the repair line
// padKnown = 0 when no pad's VID/PID was found (then only the dll decides); iniRead = 0 when goginput.ini could not be read
static int GgNeedsRepair(int dllRead, int dllCurrent, int padKnown, int iniRead, int padHasSection)
{
    if (dllRead && !dllCurrent) return 1;
    if (padKnown && iniRead && !padHasSection) return 1;
    return 0;
}
#define GG_REPAIR_LINE "GOG's controller layer is not the current one: repair the install (GOG Galaxy > Manage installation > Verify / Repair), then Button Config > Default"

#endif
