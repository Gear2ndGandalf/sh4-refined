// v4.2.0 CYR: the Cyrillic letters' widths and pictures, pure logic (src\font.inc; native test test\cyrfont_test.c,
// test\build_cyrfont_test.cmd). Codes: cyr_sim.h. Plan: staging\v420in\PLAN_420.md.
//
// .sh4cyr (tools\font\sh4font_make.py --cyr): a 64-byte header ('SH4C', version 1, scale 4, nfonts 2, cell 104 x 136, count 46,
// CRC32 of everything behind the header, name[32]), the 46 codes padded to 48, then per font: index, glyph w / h, CRC32 of the
// stock font's metrics, 46 widths, 46 kerning bytes, 46 cells of 104 x 136 at 4 bits a texel (low nibble = even x).
//
// In the mode the game's own layout code reads OUR widths and kerning from the live font structs (font_sim.h: widths +0x10,
// kerning +0xF0), so the stock bytes of the 46 places are kept here and put back when the mode ends; whatever wants the font's
// fingerprint asks CyrStockMetrics / CyrStockCrc, never the live bytes. A glyph is painted into the game's 4-bit page in the place
// of TextDecodeGlyph 0x556BC0 (CyrDecodeWith); every other code goes to the game's function.
#ifndef CYRFONT_SIM_H
#define CYRFONT_SIM_H

#include "font_sim.h"
#include "cyr_sim.h"

#define CYF_CELL_BYTES (FN_HCW * FN_HCH / 2)                              // 7072
#define CYF_FONT_BYTES (16 + 2 * CYR_OWN + CYR_OWN * CYF_CELL_BYTES)
#define CYF_FILE_BYTES (FN_HDR + 48 + FN_NFONTS * CYF_FONT_BYTES)         // 650952
#define CYF_NOCODE 0xFFFFu                                                // a cache cell that holds no glyph (no font has this code)

typedef struct {
    unsigned int crc;              // the stock font the widths were made for (only told in the log)
    const unsigned char *width;    // CYR_OWN each, the order of kCyrOwnCode
    const unsigned char *kern;
    const unsigned char *pix;      // CYR_OWN cells
} CyrFont;
typedef struct { char name[32]; CyrFont font[FN_NFONTS]; } CyrFile;

static const int kCyfMaxW[FN_NFONTS] = { 24, 20 };  // the glyph quads' widths (0x6999B4)

// Checks a .sh4cyr image and points s at its parts. NULL = good, else why not.
static const char *CyrFileParse(const unsigned char *b, size_t n, CyrFile *s)
{
    int f, i;
    memset(s, 0, sizeof *s);
    if (!b || n < FN_HDR) return "shorter than its header";
    if (memcmp(b, "SH4C", 4)) return "not a .sh4cyr (magic)";
    if (FnRd32(b + 4) != 1) return "version is not 1";
    if (FnRd32(b + 8) != FN_SCALE || FnRd32(b + 12) != FN_NFONTS || FnRd32(b + 16) != FN_HCW || FnRd32(b + 20) != FN_HCH ||
        FnRd32(b + 24) != CYR_OWN)
        return "scale, fonts, cell or letter count is not 4, 2, 104 x 136, 46";
    if (n != CYF_FILE_BYTES) return "wrong file size";
    if (FnCrc32(b + FN_HDR, n - FN_HDR, 0) != FnRd32(b + 28)) return "damaged (checksum)";
    if (memcmp(b + FN_HDR, kCyrOwnCode, CYR_OWN)) return "made for other letter codes";
    memcpy(s->name, b + 32, 31);
    for (i = 0; s->name[i]; ++i)
        if ((unsigned char)s->name[i] < 0x20 || (unsigned char)s->name[i] > 0x7E) s->name[i] = '?';
    for (f = 0; f < FN_NFONTS; ++f) {
        const unsigned char *p = b + FN_HDR + 48 + (size_t)f * CYF_FONT_BYTES;
        if (FnRd32(p) != (unsigned int)f) return "fonts out of order";
        s->font[f].crc = FnRd32(p + 12);
        s->font[f].width = p + 16;
        s->font[f].kern = p + 16 + CYR_OWN;
        s->font[f].pix = p + 16 + 2 * CYR_OWN;
        for (i = 0; i < CYR_OWN; ++i)
            if (!p[16 + i] || p[16 + i] > kCyfMaxW[f]) return "a letter's width is out of range";
    }
    return NULL;
}

// ---------------------------------------------------------------- widths and kerning in the live font structs
typedef struct {
    unsigned char *at;             // the live struct that shows our letters now (NULL = none)
    int have;                      // w / k hold stock bytes
    unsigned char w[CYR_OWN], k[CYR_OWN];
} CyrLive;
typedef struct {
    int on;                        // the mode as it is drawn
    const CyrFile *met;            // the widths, and the 1x pictures (EB Garamond's file)
    CyrLive live[FN_NFONTS];
} CyrState;

static int CyfHolds(const unsigned char *font, const CyrFont *c)  // the struct has our bytes in all 46 places
{
    int i;
    for (i = 0; i < CYR_OWN; ++i) {
        const int g = kCyrOwnCode[i] - 0x20;
        if (font[0x10 + g] != c->width[i] || font[0xF0 + g] != c->kern[i]) return 0;
    }
    return 1;
}
static int CyfIsFont(const unsigned char *font)  // looks like a font of the game: no width over a cell's, every Latin letter has one
{
    int i;
    for (i = 0; i < FN_NGLYPH; ++i)
        if (font[0x10 + i] > FN_CW) return 0;
    for (i = 0; i < 26; ++i)
        if (!font[0x10 + 'A' - 0x20 + i] || !font[0x10 + 'a' - 0x20 + i]) return 0;
    return 1;
}
// Brings the live struct of font f (NULL = not loaded) in line with `on`. 1 = bytes were written, 0 = nothing to do, -1 = not a font
// this can be done in (left alone). A struct that moved, was loaded again in its place or comes back with our bytes in it is right
// after every call; an address the game no longer uses is never written to.
static int CyfSync(CyrState *s, int f, unsigned char *font, int on)
{
    CyrLive *l = &s->live[f];
    const CyrFont *c = &s->met->font[f];
    int i, ours;
    if (!font) {
        l->at = NULL;
        return 0;
    }
    ours = l->have && CyfHolds(font, c);
    if (on ? ours : !ours) {
        l->at = on ? font : NULL;
        return 0;
    }
    l->at = NULL;
    if (on && !CyfIsFont(font)) return -1;
    for (i = 0; i < CYR_OWN; ++i) {
        unsigned char *const w = font + 0x10 + kCyrOwnCode[i] - 0x20, *const k = font + 0xF0 + kCyrOwnCode[i] - 0x20;
        if (on) l->w[i] = *w, l->k[i] = *k, *w = c->width[i], *k = c->kern[i];
        else *w = l->w[i], *k = l->k[i];
    }
    if (on) l->have = 1, l->at = font;
    return 1;
}
// The font's own widths and kerning (FN_NGLYPH each), whatever the mode. s->met may be NULL (never asked for).
static void CyrStockMetrics(const CyrState *s, int f, const unsigned char *font, unsigned char *w, unsigned char *k)
{
    int i;
    memcpy(w, font + 0x10, FN_NGLYPH);
    memcpy(k, font + 0xF0, FN_NGLYPH);
    if (!s->met || !s->live[f].have || !CyfHolds(font, &s->met->font[f])) return;
    for (i = 0; i < CYR_OWN; ++i) w[kCyrOwnCode[i] - 0x20] = s->live[f].w[i], k[kCyrOwnCode[i] - 0x20] = s->live[f].k[i];
}
static unsigned int CyrStockCrc(const CyrState *s, int f, const unsigned char *font)  // FnMetricsCrc of the stock bytes
{
    unsigned char w[FN_NGLYPH], k[FN_NGLYPH];
    CyrStockMetrics(s, f, font, w, k);
    return FnCrc32(k, FN_NGLYPH, FnCrc32(w, FN_NGLYPH, 0));
}

// ---------------------------------------------------------------- the pictures
// A cached code -> the letter's place in the file, when the mode draws it (*font set); -1 = the game's glyph
static int CyrPick(const CyrState *s, unsigned int code, int *font)
{
    int glyph;
    if (!s->on || !FnCodeGlyph(code, font, &glyph) || !s->live[*font].at) return -1;
    return CyrOwnIndex((unsigned int)glyph + 0x20);
}
// Letter j into cell c of the game's 4-bit page (512 x 512, low nibble = even x), as TextDecodeGlyph leaves it: the cell's 34 rows
// of 13 bytes, palette steps 0 to 6 (alpha 0, 5F, 7F .. FF). 4 x 4 mean; a little more weight, as the stock letters are
// drawn to the texel and have full strokes (measured by eye on the previews: 1.6 for font 0, 1.2 for the thinner font 1).
static void CyrPaintCell(unsigned char *page, int c, const CyrFont *t, int f, int j)
{
    static const int kGain[FN_NFONTS] = { 16, 12 };
    const unsigned char *pix = t->pix + (size_t)j * CYF_CELL_BYTES;
    int cx, cy, x, y, p, q;
    if (!FnCellXY(c, &cx, &cy)) return;
    for (y = 0; y < FN_CH; ++y)
        for (x = 0; x < FN_CW; ++x) {
            unsigned char *const d = page + ((size_t)(cy + y) * FN_PAGE + (size_t)(cx + x)) / 2;
            int a = 0, v;
            for (q = 0; q < FN_SCALE; ++q)
                for (p = 0; p < FN_SCALE; ++p) {
                    const int i = (y * FN_SCALE + q) * FN_HCW + x * FN_SCALE + p;
                    a += (i & 1) ? pix[i >> 1] >> 4 : pix[i >> 1] & 15;
                }
            a = a * 17 * kGain[f] / 160;                    // 0 .. 255 and over
            v = a < 0x30 ? 0 : (a - 0x3F + 16) / 32;        // the nearest step: alpha 0x3F + 32 v
            if (a >= 0x30 && v < 1) v = 1;
            if (v > 6) v = 6;
            *d = (unsigned char)((x & 1) ? (*d & 0x0F) | (v << 4) : (*d & 0xF0) | v);
        }
}
// The same letter at 4x into the HD page's cell (as FnFillSheetCell)
static void CyrFillCell(unsigned int *dst, int pitch, const CyrFont *t, int j)
{
    const unsigned char *pix = t->pix + (size_t)j * CYF_CELL_BYTES;
    int x, y;
    for (y = 0; y < FN_HCH; ++y)
        for (x = 0; x < FN_HCW; ++x) {
            const int i = y * FN_HCW + x;
            const unsigned int a = (i & 1) ? (unsigned int)(pix[i >> 1] >> 4) : (unsigned int)(pix[i >> 1] & 15);
            dst[(size_t)y * (size_t)pitch + (size_t)x] = a ? ((a * 17u) << 24) | 0xFFFFFFu : FN_WHITE0;
        }
}
// TextDecodeGlyph(code, cell): our letter, or the game's own function
typedef int(__cdecl *CyrDecode_t)(unsigned int code, int cell);
static int CyrDecodeWith(const CyrState *s, unsigned char *page, unsigned int code, int cell, CyrDecode_t game)
{
    int f, j = CyrPick(s, code & 0xFFFF, &f);
    if (j < 0) return game(code, cell);
    CyrPaintCell(page, cell, &s->met->font[f], f, j);
    return 1;
}
// The mode began or ended for font f: its cached borrowed glyphs are forgotten (TextCacheGlyph finds no such code and decodes
// the letter again; the cell is used again as the oldest one). Glyphs already queued keep their picture. hd = g_fnCell.
static int CyrForget(unsigned char *cache, unsigned int *hd, int f)
{
    int c, n = 0;
    for (c = 0; c < FN_CELLS; ++c) {
        unsigned short *const code = (unsigned short *)(cache + 6 * c + 4);
        int font, glyph;
        if (!FnCodeGlyph(*code, &font, &glyph) || font != f || CyrOwnIndex((unsigned int)glyph + 0x20) < 0) continue;
        *code = CYF_NOCODE;
        hd[c] = 0xFFFFFFFFu;
        ++n;
    }
    return n;
}
// All of it: the live fonts and the cache follow `on`. Returns the number of fonts that show our letters; *wrote = bytes written.
static int CyrSyncAll(CyrState *s, unsigned char *const *fonts, unsigned char *cache, unsigned int *hd, int on, int *wrote)
{
    int f, n = 0;
    *wrote = 0;
    for (f = 0; f < FN_NFONTS; ++f) {
        const int was = s->on && s->live[f].at;
        int now;
        if (CyfSync(s, f, fonts[f], on) > 0) *wrote = 1;
        now = on && s->live[f].at;
        if (was != now) CyrForget(cache, hd, f);
        n += now;
    }
    s->on = on;
    return n;
}
#endif
