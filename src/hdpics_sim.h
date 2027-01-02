// hdpics_sim.h - v4.8.0 HDPIC: HD pictures (maps, memos, menu backgrounds, item icons), the pure part (hdpics.inc does the game and the
// device; test\hdpics_sim_test.c). The files: <game>\SH4Refined\data\hdpics\manifest.tsv and <key>.dds, made by tools\hdpics_pack.py.
//
// A picture is known by its key, the first 16 hex digits of the MD5 of the game's own level 0 (texpack_core.h TpKeyOf). Its file is <scale> times
// as large as the art it holds. Two shapes: "wide" (the art goes on to the left and right of the game's 4:3 picture, whose first column is
// centre_x0) and "plain" (the same cut as the game's sheet). In both, rows 0 .. rows of the game's sheet are there; a sprite that shows something
// below them keeps the game's picture.
// A place in the picture is asked for in the game's own texels: the game divides them by the size in the texture's header (0x42AE20), so for
// the draw the header says art_w x rows and every u is moved by centre_x0. The scale and the level do not come into it.
#ifndef HDPICS_SIM_H
#define HDPICS_SIM_H
#include "texpack_core.h"  // TpKey, TpHexKey
#include <stdio.h>
#include <string.h>

enum { HDP_MAPS, HDP_MEMOS, HDP_MENUS, HDP_ICONS, HDP_KINDS };
static const char *const kHdpKey[HDP_KINDS] = { "Maps", "Memos", "Menus", "Icons" };   // the ini's keys ([HDPictures])
static const char *const kHdpKind[HDP_KINDS] = { "map", "memo", "menu", "icon" };      // the manifest's words
static const char *const kHdpVal[2] = { "HD", "Original" };                            // a row's values and the ini's words
#define HDP_MAX 128              // pictures in a manifest
#define HDP_LEVELS 14
#define HDP_DIM 8192             // the largest side of a file
#define HDP_FILE_MAX 0x6000000u  // 96 MB: a larger file is not ours
#define HDP_DXT1 0x31545844u
#define HDP_DXT5 0x35545844u
#define HDP_CANVAS 448.0         // the rows of the game's 2D canvas: what the screen's height shows

typedef struct { TpKey key; char name[32]; int kind, scale, artW, x0, centreW, rows, origW, origH; } HdpInfo;
static int HdpIsWide(const HdpInfo *m) { return m->artW > m->origW; }

static const char *HdpInfoCheck(const HdpInfo *m)  // NULL = fine
{
    if (m->scale < 2 || m->scale > 8) return "scale is not 2 to 8";
    if (m->origW < 8 || m->origH < 8 || m->origW > 4096 || m->origH > 4096) return "the original's size is out of range";
    if (m->centreW != m->origW) return "centre_w is not the original's width";
    if (m->rows < 1 || m->rows > m->origH) return "rows is out of range";
    if (m->x0 + m->centreW > m->artW) return "the centre does not fit in the art";
    if (m->artW * m->scale > HDP_DIM || m->rows * m->scale > HDP_DIM) return "the picture is larger than 8192";
    if ((m->artW * m->scale) % 4 || (m->rows * m->scale) % 4) return "its size is not in whole blocks of 4";
    return NULL;
}
static int HdpField(const char **p, char *out, size_t n)  // the next field of a line; 0 = none, or too long
{
    const char *s = *p;
    size_t k = 0;
    if (!*s || *s == '\r' || *s == '\n') return 0;
    for (; *s && *s != '\t' && *s != '\r' && *s != '\n'; ++s)
        if (k + 1 < n) out[k++] = *s;
        else return 0;
    out[k] = 0;
    *p = *s == '\t' ? s + 1 : s;
    return 1;
}
static int HdpNum(const char **p, int *v)
{
    char b[8];
    int i;
    if (!HdpField(p, b, sizeof b) || !b[0]) return 0;
    for (*v = i = 0; b[i]; ++i) {
        if (b[i] < '0' || b[i] > '9') return 0;
        *v = *v * 10 + b[i] - '0';
    }
    return 1;
}
// One line of the manifest: NULL = a picture (m filled), "" = nothing to read (empty, a # comment), else what is wrong with it.
static const char *HdpLine(const char *s, HdpInfo *m)
{
    char key[20], kind[8];
    int i;
    memset(m, 0, sizeof *m);
    if (!*s || *s == '\r' || *s == '\n' || *s == '#') return "";
    if (!HdpField(&s, key, sizeof key) || strlen(key) != 16) return "the key is not 16 hex digits";
    for (i = 0; i < 16; ++i) {
        const char c = key[i];
        const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (d < 0) return "the key is not 16 hex digits";
        m->key = m->key << 4 | (TpKey)d;
    }
    if (!HdpField(&s, m->name, sizeof m->name)) return "the name is missing or too long";
    for (i = 0; i < 32 && m->name[i]; ++i) if (m->name[i] < 32 || m->name[i] > 126 || m->name[i] == '%') m->name[i] = '_';
    if (!HdpField(&s, kind, sizeof kind)) return "the kind is missing";
    for (m->kind = 0; m->kind < HDP_KINDS && strcmp(kind, kHdpKind[m->kind]); ++m->kind) {}
    if (m->kind == HDP_KINDS) return "the kind is not map, memo, menu or icon";
    if (!HdpNum(&s, &m->scale) || !HdpNum(&s, &m->artW) || !HdpNum(&s, &m->x0) || !HdpNum(&s, &m->centreW) || !HdpNum(&s, &m->rows) ||
        !HdpNum(&s, &m->origW) || !HdpNum(&s, &m->origH)) return "a number is missing or is none";
    return HdpInfoCheck(m);
}
// The whole text (0 at its end). The pictures into out (at most max); *bad = lines refused, *why / *whyLine = the first of them. -1 = not a manifest of ours.
static int HdpManifest(const char *t, HdpInfo *out, int max, int *bad, const char **why, int *whyLine)
{
    static const char kHead[] = "format\t1";
    int n = 0, line = 1, i, first = 1;
    *bad = 0, *why = NULL, *whyLine = 0;
    if (!strncmp(t, "\xEF\xBB\xBF", 3)) t += 3;
    if (strncmp(t, kHead, sizeof kHead - 1) || (t[sizeof kHead - 1] != '\r' && t[sizeof kHead - 1] != '\n')) return -1;
    for (;;) {
        const char *e = strchr(t, '\n'), *w;
        HdpInfo m;
        if (!e) break;
        t = e + 1, ++line;
        if (!*t) break;
        if (*t == '#') continue;
        if (first) {  // the header line
            first = 0;
            if (!strncmp(t, "key\t", 4)) continue;
        }
        if ((w = HdpLine(t, &m)) == NULL) {
            for (i = 0; i < n && out[i].key != m.key; ++i) {}
            if (i < n) w = "the key is there twice";
            else if (n >= max) w = "too many pictures";
            else out[n++] = m;
        }
        if (w && *w) {
            if (!(*bad)++) *why = w, *whyLine = line;
        }
    }
    return n;
}

// ---------------------------------------------------------------- the file
typedef struct { unsigned w, h, fmt, block; int levels; unsigned off[HDP_LEVELS + 1], lw[HDP_LEVELS], lh[HDP_LEVELS]; } HdpDds;  // off[levels] = the end
static unsigned HdpRd(const unsigned char *p) { return p[0] | (unsigned)p[1] << 8 | (unsigned)p[2] << 16 | (unsigned)p[3] << 24; }
static unsigned HdpRowBytes(const HdpDds *f, int l) { return (f->lw[l] + 3) / 4 * f->block; }
static unsigned HdpRows(const HdpDds *f, int l) { return (f->lh[l] + 3) / 4; }
// The 128 bytes of the header and the file's size, against the manifest's line. NULL = usable.
static const char *HdpHeader(const unsigned char *d, unsigned long long size, const HdpInfo *m, HdpDds *f)
{
    unsigned long long at = 128;
    unsigned n, w, h;
    memset(f, 0, sizeof *f);
    if (size < 128 || memcmp(d, "DDS ", 4) || HdpRd(d + 4) != 124 || HdpRd(d + 76) != 32) return "it is not a DDS picture";
    if (size > HDP_FILE_MAX) return "it is larger than 96 MB";
    f->fmt = HdpRd(d + 84);
    if (!(HdpRd(d + 80) & 4) || (f->fmt != HDP_DXT1 && f->fmt != HDP_DXT5)) return "it is neither DXT1 nor DXT5";
    if (HdpRd(d + 112) & 0x200200u) return "it is a cube map or a volume";
    f->block = f->fmt == HDP_DXT1 ? 8 : 16;
    f->h = h = HdpRd(d + 12), f->w = w = HdpRd(d + 16);
    if (w != (unsigned)(m->artW * m->scale) || h != (unsigned)(m->rows * m->scale)) return "its size is not the manifest's";
    n = (HdpRd(d + 8) & 0x20000u) ? HdpRd(d + 28) : 1;
    if (!n) n = 1;
    if (n > HDP_LEVELS) return "it has too many levels";
    for (; f->levels < (int)n; ++f->levels) {
        if (f->levels && f->lw[f->levels - 1] == 1 && f->lh[f->levels - 1] == 1) return "it has too many levels";
        f->off[f->levels] = (unsigned)at, f->lw[f->levels] = w, f->lh[f->levels] = h;
        at += (unsigned long long)((w + 3) / 4) * ((h + 3) / 4) * f->block;
        if (at > size) return "it ends too early";
        w = w > 1 ? w / 2 : 1, h = h > 1 ? h / 2 : 1;
    }
    f->off[f->levels] = (unsigned)at;
    return NULL;
}
// The level to begin with: the smallest that still has a texel for every row of the screen (one texel of the game's sheet is one of the canvas's 448
// rows). A level can be the first one only when its sides are whole blocks; maxW / maxH: the device's largest texture. -1 = none fits.
static int HdpLevelOf(const HdpDds *f, int scale, int screenH, unsigned maxW, unsigned maxH)
{
    int l, pick = 0;
    for (l = 0; l < f->levels && !(f->lw[l] % 4) && !(f->lh[l] % 4); ++l)
        if ((double)scale / (1 << l) >= screenH / HDP_CANVAS - 0.01) pick = l;
    for (l = pick; l < f->levels; ++l)
        if (!(f->lw[l] % 4) && !(f->lh[l] % 4) && f->lw[l] <= maxW && f->lh[l] <= maxH) return l;
    return -1;
}
static unsigned HdpBytes(const HdpDds *f, int level) { return f->off[f->levels] - f->off[level]; }

// Is the picture see-through beside the centre (DXT5, level l at d)? At least 1 % of the blocks there hold a texel under half (wideart_sim.h WartSideAlpha's rule).
static int HdpAlphaLow(const unsigned char *b)  // an alpha block: a texel under 128
{
    int i, k;
    unsigned long long x = 0;
    for (i = 0; i < 6; ++i) x |= (unsigned long long)b[2 + i] << 8 * i;
    for (i = 0; i < 16; ++i, x >>= 3) {
        k = (int)(x & 7);
        if (b[0] > b[1]) k = k == 0 ? b[0] : k == 1 ? b[1] : ((8 - k) * b[0] + (k - 1) * b[1]) / 7;
        else k = k == 0 ? b[0] : k == 1 ? b[1] : k == 6 ? 0 : k == 7 ? 255 : ((6 - k) * b[0] + (k - 1) * b[1]) / 5;
        if (k < 128) return 1;
    }
    return 0;
}
static int HdpSideAlpha(const HdpInfo *m, const HdpDds *f, int l, const unsigned char *d)
{
    const unsigned bw = (f->lw[l] + 3) / 4, bh = HdpRows(f, l);
    unsigned x, y, all = 0, low = 0;
    if (f->fmt != HDP_DXT5 || !HdpIsWide(m)) return 0;
    for (y = 0; y < bh; ++y)
        for (x = 0; x < bw; ++x) {
            const double at = (x + 0.5) * m->artW / bw;
            if (at >= m->x0 && at < m->x0 + m->centreW) continue;
            ++all, low += HdpAlphaLow(d + ((size_t)y * bw + x) * 16);
        }
    return all && low * 100 >= all;
}

// ---------------------------------------------------------------- the draw
// May this part of the game's sheet (its own texels) be drawn from our picture? The rows have to be there; in a wide one the columns too.
static int HdpPartOk(const HdpInfo *m, float u0, float v0, float u1, float v1)
{
    const float a = u0 < u1 ? u0 : u1, b = u0 < u1 ? u1 : u0, c = v0 < v1 ? v0 : v1, d = v0 < v1 ? v1 : v0;
    if (!(a >= -1.0f) || !(c >= -1.0f) || !(d <= m->rows + 1.0f)) return 0;
    return b <= m->origW + 1.0f;
}

// ---------------------------------------------------------------- who is in memory
#define HDP_IDLE_MS 30000u       // a picture not drawn for this long is given back
#define HDP_BUSY_MS 500u         // one drawn so lately is never put out for another
typedef struct { int live, kind; unsigned use; } HdpLive;
static int HdpGroup(int kind) { return kind == HDP_MEMOS || kind == HDP_MENUS ? 1 : kind == HDP_ICONS ? 2 : 0; }
static const int kHdpCap[3] = { 6, 3, 16 };  // maps (a world's sheets and the paper) | memos and menus together | icons (the belt's and the item box's sheets)
enum { HDP_ROOM = -1, HDP_WAIT = -2 };
static int HdpRoom(const HdpLive *v, int n, int kind, unsigned now)  // HDP_ROOM, HDP_WAIT (all of them are being drawn: the game's picture meanwhile) or the one that goes
{
    int i, count = 0, pick = -1;
    for (i = 0; i < n; ++i) {
        if (!v[i].live || HdpGroup(v[i].kind) != HdpGroup(kind)) continue;
        ++count;
        if (now - v[i].use > HDP_BUSY_MS && (pick < 0 || now - v[i].use > now - v[pick].use)) pick = i;
    }
    return count < kHdpCap[HdpGroup(kind)] ? HDP_ROOM : pick >= 0 ? pick : HDP_WAIT;
}
static int HdpGone(unsigned use, unsigned now, int kindOn) { return !kindOn || now - use > HDP_IDLE_MS; }  // asked at a frame's end
#endif
