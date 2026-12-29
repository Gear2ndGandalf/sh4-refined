// optbg_sim.h - v3.103.0 OPTBG: the Options picture "Somebody outside", the pure part (optbg.inc does the game and the device; test\optbg_host_test.c).
// The file: one DDS, DXT1, 32:9 (7680 x 2160), with its two half sizes (3840 x 1080, 1920 x 540) behind it. Of it only what this screen shows is
// read: the smallest size that still has a row for every row of the screen, and of that the columns between the screen's edges.
#define OBG_KEY 0xa42d8d319a17db0bULL  // snap_option.bin's picture (wideart.inc's key: the MD5 of its level 0)
#define OBG_LEVELS 4
#define OBG_FILE_MAX 0x4000000u        // 64 MB: a larger file is not ours
#define OBG_FADE_MS 250u               // the picture comes out of the black in this time when it was not there yet
typedef struct { unsigned w, h; int levels; unsigned off[OBG_LEVELS], lw[OBG_LEVELS], lh[OBG_LEVELS]; } ObgFile;
typedef struct { int level; unsigned x, w, h; float u0, v0, u1, v1; } ObgCut;  // the columns x .. x + w of a level (whole blocks), and where the screen's edges lie in them

static unsigned ObgRd(const unsigned char *p) { return p[0] | (unsigned)p[1] << 8 | (unsigned)p[2] << 16 | (unsigned)p[3] << 24; }
// The 128 bytes of the header and the file's size. NULL = usable, else why not.
static const char *ObgHeader(const unsigned char *d, unsigned long long size, ObgFile *f)
{
    unsigned long long at = 128;
    unsigned w, h, n;
    memset(f, 0, sizeof *f);
    if (size < 128 || memcmp(d, "DDS ", 4) || ObgRd(d + 4) != 124) return "it is not a DDS picture";
    if (size > OBG_FILE_MAX) return "it is larger than 64 MB";
    if (!(ObgRd(d + 80) & 4) || ObgRd(d + 84) != 0x31545844u) return "it is not DXT1";
    if (ObgRd(d + 112) & 0x200200u) return "it is a cube map or a volume";
    h = ObgRd(d + 12), w = ObgRd(d + 16), n = (ObgRd(d + 8) & 0x20000u) ? ObgRd(d + 28) : 1;
    if (w < 64 || h < 64 || w > 16384 || h > 8192 || w % 4 || h % 4) return "its size is out of range";
    f->w = w, f->h = h;
    for (; f->levels < OBG_LEVELS && (unsigned)f->levels < (n ? n : 1) && w >= 64 && h >= 64 && !(w % 4) && !(h % 4); w /= 2, h /= 2) {
        const unsigned long long bytes = (unsigned long long)(w / 4) * (h / 4) * 8;
        if (at + bytes > size) break;  // (the sizes that are there in full)
        f->off[f->levels] = (unsigned)at, f->lw[f->levels] = w, f->lh[f->levels] = h, ++f->levels;
        at += bytes;
    }
    return f->levels ? NULL : "it ends too early";
}
// The part of the picture that covers a screen of sw x sh from the middle, nothing stretched: a screen narrower than the picture loses its sides, a
// wider one its top and bottom. maxW / maxH: the device's largest texture. NULL = c is filled.
static const char *ObgCutOf(const ObgFile *f, int sw, int sh, unsigned maxW, unsigned maxH, ObgCut *c)
{
    double a, b, su, sv;
    int l;
    if (sw < 1 || sh < 1) return "the screen has no size";
    a = (double)sw / sh, b = (double)f->w / f->h;
    su = a < b ? a / b : 1.0, sv = a > b ? b / a : 1.0;
    for (l = f->levels - 1; l > 0 && f->lh[l] * sv < sh - 0.01; --l) {}
    for (; l < f->levels; ++l) {
        const double w = f->lw[l], x0 = w * (1 - su) / 2, x1 = w - x0;
        unsigned lo = x0 > 1 ? (unsigned)((x0 - 1) / 4) * 4 : 0, hi = ((unsigned)(x1 + 1) / 4 + 1) * 4;  // one texel more each side, whole blocks
        if (hi > f->lw[l]) hi = f->lw[l];
        if (hi - lo > maxW || f->lh[l] > maxH) continue;  // (a smaller size may still fit)
        c->level = l, c->x = lo, c->w = hi - lo, c->h = f->lh[l];
        c->u0 = (float)((x0 - lo) / c->w), c->u1 = (float)((x1 - lo) / c->w);
        c->v0 = (float)((1 - sv) / 2), c->v1 = (float)(1 - (1 - sv) / 2);
        return NULL;
    }
    return "this device's largest texture is too small";
}
static unsigned ObgBytes(const ObgCut *c) { return c->w / 4 * (c->h / 4) * 8; }
// The vertex colour of one of the grid's two layers (its alpha is the cross-fade; 0x563F40 has made 0 .. 255 of the PS2's 0 .. 128) and how far the picture has come out of the
// black (0 .. 1), as the diffuse of one rectangle that is multiplied with the picture.
static unsigned ObgDiffuse(unsigned layer, float up)
{
    const unsigned v = up <= 0.0f ? 0 : up >= 1.0f ? 255 : (unsigned)(up * 255.0f + 0.5f);
    return (layer & 0xFF000000u) | v << 16 | v << 8 | v;
}
