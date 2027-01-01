// v4.2.0 CYR: native test of src\cyrfont_sim.h (test\build_cyrfont_test.cmd): the .sh4cyr parser refuses damaged files, the painter
// writes only its own cell, widths and kerning come back byte for byte (off, struct moved, loaded again in place), the
// fingerprint stays the stock one, every borrowed code has a width and a picture, off = the game's function for every code.
// Uses the shipped fonts\*.sh4cyr, and the game's own data\fontdata_kr.bin when the read-only test copy is there.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/cyrfont_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static unsigned char *Load(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    unsigned char *b;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *n = (size_t)ftell(f);
    fseek(f, 0, SEEK_SET);
    b = (unsigned char *)malloc(*n + 1);
    if (fread(b, 1, *n, f) != *n) { free(b); b = NULL; }
    fclose(f);
    return b;
}
static void Wr32(unsigned char *p, unsigned int v) { p[0] = (unsigned char)v, p[1] = (unsigned char)(v >> 8), p[2] = (unsigned char)(v >> 16), p[3] = (unsigned char)(v >> 24); }
static void Seal(unsigned char *b, size_t n) { Wr32(b + 28, FnCrc32(b + FN_HDR, n - FN_HDR, 0)); }

static void TestParse(const unsigned char *good, size_t n)
{
    unsigned char *b = (unsigned char *)malloc(n + 1);
    CyrFile s;
    size_t i;
    static const int kHdr[] = { 0, 3, 4, 8, 12, 16, 20, 24, 28 };
    CHECK(!CyrFileParse(good, n, &s), "the good file is refused: %s", CyrFileParse(good, n, &s));
    CHECK(CyrFileParse(NULL, 0, &s) != NULL, "no file");
    for (i = 0; i < n; i += i < 70 ? 1 : 9973) CHECK(CyrFileParse(good, i, &s) != NULL, "cut to %u bytes", (unsigned)i);
    memcpy(b, good, n);
    b[n] = 0;
    CHECK(CyrFileParse(b, n + 1, &s) != NULL, "a byte too long");
    for (i = 0; i < sizeof kHdr / sizeof kHdr[0]; ++i) {
        b[kHdr[i]] ^= 0x10;
        CHECK(CyrFileParse(b, n, &s) != NULL, "header byte %d changed", kHdr[i]);
        b[kHdr[i]] ^= 0x10;
    }
    for (i = FN_HDR; i < n; i += 7919) {  // any byte behind the header: the checksum
        b[i] ^= 1;
        CHECK(CyrFileParse(b, n, &s) != NULL, "body byte %u changed", (unsigned)i);
        b[i] ^= 1;
    }
#define SEALED(at, val, what) do { const unsigned char old = b[at]; b[at] = (unsigned char)(val); Seal(b, n); \
        CHECK(CyrFileParse(b, n, &s) != NULL, "%s (good checksum)", what); b[at] = old; Seal(b, n); } while (0)
    SEALED(FN_HDR + 25, 0x9C, "another letter code");
    SEALED(FN_HDR + 48, 1, "fonts out of order");
    SEALED(FN_HDR + 48 + 16 + 3, 0, "width 0");
    SEALED(FN_HDR + 48 + 16 + 3, 25, "width 25 in font 0");
    SEALED(FN_HDR + 48 + CYF_FONT_BYTES + 16 + 45, 21, "width 21 in font 1");
    CHECK(!CyrFileParse(b, n, &s), "the copy is good again");
    free(b);
}

static void TestLetters(const CyrFile *s, const CyrFile *ref)
{
    int f, i, x, y;
    static unsigned int hd[FN_HCW * FN_HCH];
    for (f = 0; f < FN_NFONTS; ++f) {
        CHECK(!memcmp(s->font[f].width, ref->font[f].width, 2 * CYR_OWN), "%s font %d: not the one width table", s->name, f);
        for (i = 0; i < CYR_OWN; ++i) {
            int ink = 0, out = 0, lit = 0;
            const int w = s->font[f].width[i] * FN_SCALE, h = (f ? 26 : 32) * FN_SCALE;
            CyrFillCell(hd, FN_HCW, &s->font[f], i);
            for (y = 0; y < FN_HCH; ++y)
                for (x = 0; x < FN_HCW; ++x) {
                    const unsigned int c = hd[y * FN_HCW + x];
                    if ((c & 0xFFFFFF) != 0xFFFFFF) ++out;
                    if (!(c >> 24)) continue;
                    ++ink;
                    lit += (int)(c >> 24);
                    if (x > w || y >= h) ++out;  // (the weight of a bold family may touch one 1/4 texel)
                }
            CHECK(ink > 100 && lit > 100 * 200, "%s font %d U+%04X: an empty picture (%d)", s->name, f, kCyrOwnCp[i], ink);
            CHECK(!out, "%s font %d U+%04X: %d texels outside its width or height", s->name, f, kCyrOwnCp[i], out);
        }
    }
}

static unsigned char g_page[FN_PAGE * FN_PAGE / 2], g_page0[FN_PAGE * FN_PAGE / 2], g_cache[6 * FN_CELLS], g_font[3][0x400];
static unsigned int g_hd[FN_CELLS], g_gameCode;
static int g_gameCell, g_gameN;
static int __cdecl Game(unsigned int code, int cell) { g_gameCode = code, g_gameCell = cell, ++g_gameN; return 77; }

static int Nib(const unsigned char *p, int x, int y) { const size_t j = (size_t)y * FN_PAGE + (size_t)x; return (j & 1) ? p[j >> 1] >> 4 : p[j >> 1] & 15; }

static void TestPaint(const CyrFile *s)
{
    static const int kCell[] = { 0, 1, 18, 19, 150, 284 };
    int f, j, k, x, y, cx, cy;
    for (f = 0; f < FN_NFONTS; ++f)
        for (j = 0; j < CYR_OWN; ++j)
            for (k = 0; k < 6; ++k) {
                int bad = 0, ink = 0, high = 0;
                if (k && j % 9 != k) continue;
                memset(g_page, k & 1 ? 0xFF : 0x5A, sizeof g_page);
                memcpy(g_page0, g_page, sizeof g_page);
                CyrPaintCell(g_page, kCell[k], &s->font[f], f, j);
                FnCellXY(kCell[k], &cx, &cy);
                for (y = 0; y < FN_PAGE; ++y)
                    for (x = 0; x < FN_PAGE; ++x) {
                        const int v = Nib(g_page, x, y);
                        if (x < cx || x >= cx + FN_CW || y < cy || y >= cy + FN_CH) { bad += v != Nib(g_page0, x, y); continue; }
                        if (v > 6) ++high;
                        if (v) {  // the nibble stands where the 4x picture has ink
                            const unsigned char *p = s->font[f].pix + (size_t)j * CYF_CELL_BYTES;
                            int q, r, any = 0;
                            ++ink;
                            for (q = 0; q < 4; ++q)
                                for (r = 0; r < 4; ++r) {
                                    const int i = ((y - cy) * 4 + q) * FN_HCW + (x - cx) * 4 + r;
                                    any |= (i & 1) ? p[i >> 1] >> 4 : p[i >> 1] & 15;
                                }
                            if (!any) ++bad;
                        }
                    }
                CHECK(!bad && !high && ink > 12, "font %d U+%04X cell %d: %d texels wrong, %d over step 6, %d ink", f, kCyrOwnCp[j], kCell[k], bad, high, ink);
            }
    memcpy(g_page0, g_page, sizeof g_page);
    CyrPaintCell(g_page, -1, &s->font[0], 0, 0);
    CyrPaintCell(g_page, FN_CELLS, &s->font[0], 0, 0);
    CHECK(!memcmp(g_page, g_page0, sizeof g_page), "a cell that does not exist was painted");
}

static void MakeFont(unsigned char *p, int seed)  // widths and kerning as a font of the game; 0 where the stock one has 0
{
    int i;
    for (i = 0; i < 0x400; ++i) p[i] = (unsigned char)(i * 7 + seed);
    for (i = 0; i < FN_NGLYPH; ++i) p[0x10 + i] = (unsigned char)(4 + (i * 5 + seed) % 20);
    p[0x10 + 0x60] = p[0x10 + 0x61] = p[0x10 + 0x6E] = 0;
}
static void SetCode(int c, unsigned int code) { *(unsigned short *)(g_cache + 6 * c + 4) = (unsigned short)code; g_hd[c] = code; }
static unsigned int Code(int c) { return *(unsigned short *)(g_cache + 6 * c + 4); }

static void TestMode(const CyrFile *s)
{
    static unsigned char stock[3][0x400], other[0x400];
    unsigned char *fonts[FN_NFONTS] = { NULL, NULL };
    CyrState st;
    unsigned int crc[3], code;
    int i, f, wrote, n;
    for (i = 0; i < 3; ++i) MakeFont(g_font[i], 3 * i + 1), memcpy(stock[i], g_font[i], 0x400), crc[i] = FnMetricsCrc(g_font[i]);
    memset(&st, 0, sizeof st);
    CHECK(CyrStockCrc(&st, 0, g_font[0]) == crc[0], "the fingerprint before anything was asked for");
    for (code = 0; code < 0x10000; ++code) {  // never asked for: every code is the game's
        g_gameN = 0;
        if (CyrDecodeWith(&st, g_page, code, 5, Game) != 77 || g_gameN != 1 || g_gameCode != code || g_gameCell != 5) break;
    }
    CHECK(code == 0x10000, "not asked for: code %X did not reach the game", code);
    st.met = s;
    CHECK(CyrSyncAll(&st, fonts, g_cache, g_hd, 1, &wrote) == 0 && !wrote, "on, the fonts are not loaded yet");
    CHECK(CyrPick(&st, 0x60, &f) < 0, "drawn without a font");
    fonts[0] = g_font[0], fonts[1] = g_font[1];
    SetCode(3, 0x80 - 0x20);                    // borrowed, font 0
    SetCode(4, 'A' - 0x20);                     // a Latin letter
    SetCode(5, FN_CODES + 0xBE - 0x20);         // borrowed, font 1
    SetCode(6, 2 * FN_CODES + 0x60);            // font 2
    SetCode(7, 0x9C - 0x20);                    // oe: the game's own, drawn for the byte 0x7C too
    n = CyrSyncAll(&st, fonts, g_cache, g_hd, 1, &wrote);
    CHECK(n == 2 && wrote, "on: %d fonts", n);
    CHECK(Code(3) == CYF_NOCODE && Code(5) == CYF_NOCODE && g_hd[3] == 0xFFFFFFFF && g_hd[5] == 0xFFFFFFFF, "borrowed cells not forgotten");
    CHECK(Code(4) == 'A' - 0x20 && Code(6) == 2 * FN_CODES + 0x60 && Code(7) == 0x7C && g_hd[4] == Code(4), "a cell of the game was forgotten");
    for (f = 0; f < 2; ++f) {
        int diff = 0;
        for (i = 0; i < 0x400; ++i) {
            const int g = i >= 0xF0 ? i - 0xF0 : i - 0x10, own = i >= 0x10 && i < 0x1D0 ? CyrOwnIndex((unsigned)g + 0x20) : -1;
            if (own < 0) diff += g_font[f][i] != stock[f][i];
            else diff += g_font[f][i] != (i >= 0xF0 ? s->font[f].kern : s->font[f].width)[own];
        }
        CHECK(!diff, "font %d: %d bytes are not what they should be", f, diff);
        for (i = 0; i < CYR_OWN; ++i) CHECK(g_font[f][0x10 + kCyrOwnCode[i] - 0x20] > 0, "font %d code %02X: width 0", f, kCyrOwnCode[i]);
        CHECK(CyrStockCrc(&st, f, g_font[f]) == crc[f] && FnMetricsCrc(g_font[f]) != crc[f], "font %d: the fingerprint in the mode", f);
    }
    CHECK(CyrStockCrc(&st, 0, g_font[2]) == crc[2], "another struct's fingerprint");
    for (code = 0, n = 0; code < 0x10000; ++code) {  // on: the 92 borrowed glyphs are ours, all others the game's
        const int own = code < 2 * FN_CODES && code % FN_CODES < FN_NGLYPH && CyrOwnIndex(code % FN_CODES + 0x20) >= 0;
        int r;
        g_gameN = 0;
        r = CyrDecodeWith(&st, g_page, code | 0xABCD0000u, 5, Game);
        if (own ? r != 1 || g_gameN : r != 77 || g_gameN != 1) break;
        n += own;
    }
    CHECK(code == 0x10000 && n == 2 * CYR_OWN, "on: code %X, %d of ours", code, n);
    CHECK(CyrSyncAll(&st, fonts, g_cache, g_hd, 1, &wrote) == 2 && !wrote, "on again writes nothing");
    memcpy(g_font[0], stock[0], 0x400);  // loaded again in its place
    SetCode(3, 0x60);
    CHECK(CyrSyncAll(&st, fonts, g_cache, g_hd, 1, &wrote) == 2 && wrote && CyfHolds(g_font[0], &s->font[0]), "loaded again in place");
    CHECK(Code(3) == 0x60, "the letters stay in the cache when only the struct was loaded again");
    memcpy(other, g_font[0], 0x400);
    fonts[0] = g_font[2];                // moved
    CHECK(CyrSyncAll(&st, fonts, g_cache, g_hd, 1, &wrote) == 2 && wrote && !memcmp(other, g_font[0], 0x400), "moved: the old place was written to");
    CHECK(CyrStockCrc(&st, 0, g_font[2]) == crc[2], "moved: the fingerprint");
    CyrSyncAll(&st, fonts, g_cache, g_hd, 0, &wrote);
    CHECK(wrote && !memcmp(g_font[2], stock[2], 0x400) && !memcmp(g_font[1], stock[1], 0x400), "off: the stock bytes are not back");
    CHECK(Code(3) == CYF_NOCODE && g_hd[3] == 0xFFFFFFFF, "off: our letter stays in the cache");
    for (code = 0; code < 0x10000; ++code) {
        g_gameN = 0;
        if (CyrDecodeWith(&st, g_page, code, 5, Game) != 77 || g_gameN != 1) break;
    }
    CHECK(code == 0x10000, "off: code %X did not reach the game", code);
    for (i = 0; i < 20; ++i) CyrSyncAll(&st, fonts, g_cache, g_hd, !(i & 1), &wrote);  // on and off ten times
    CHECK(!memcmp(g_font[2], stock[2], 0x400) && !memcmp(g_font[1], stock[1], 0x400), "ten times on and off");
    CyrSyncAll(&st, fonts, g_cache, g_hd, 1, &wrote);
    fonts[0] = NULL;                     // gone for a while, and back with our bytes in it, the mode off meanwhile
    CHECK(CyrSyncAll(&st, fonts, g_cache, g_hd, 1, &wrote) == 1, "one font is gone");
    CyrSyncAll(&st, fonts, g_cache, g_hd, 0, &wrote);
    fonts[0] = g_font[2];
    CyrSyncAll(&st, fonts, g_cache, g_hd, 0, &wrote);
    CHECK(wrote && !memcmp(g_font[2], stock[2], 0x400), "a struct that comes back after the mode ended keeps our bytes");
    memset(other, 0xEE, sizeof other);   // not a font
    fonts[0] = other;
    CHECK(CyrSyncAll(&st, fonts, g_cache, g_hd, 1, &wrote) == 1 && other[0x70] == 0xEE, "something that is no font was written to");
    CHECK(CyrPick(&st, 0x60, &f) < 0 && CyrPick(&st, FN_CODES + 0x60, &f) == 0, "only font 1 is ours then");
}

static void TestGameFont(const CyrFile *s)
{
    size_t n;
    unsigned char *d = Load("fontdata_kr.bin", &n);
    int f;
    if (!d) { printf("(no fontdata_kr.bin here: the real fonts are not checked)\n"); return; }
    for (f = 0; f < 2; ++f) {
        unsigned char *p = d + FnRd32(d + 4 + 4 * f), was[0x1D0];
        CyrState st;
        memset(&st, 0, sizeof st);
        st.met = s;
        memcpy(was, p, sizeof was);
        CHECK(FnMetricsCrc(p) == s->font[f].crc, "font %d: the letters were made for another font", f);
        CHECK(CyfSync(&st, f, p, 1) == 1 && CyrStockCrc(&st, f, p) == s->font[f].crc, "font %d: the real font, on", f);
        CHECK(CyfSync(&st, f, p, 0) == 1 && !memcmp(was, p, sizeof was), "font %d: the real font, off", f);
    }
    free(d);
}

int main(void)
{
    static const char *const kName[2] = { "../fonts/EBGaramond.sh4cyr", "../fonts/CormorantGaramond.sh4cyr" };
    CyrFile s[2];
    size_t n[2];
    unsigned char *b[2];
    int i;
    CHECK(CYF_FILE_BYTES == 650952, "file bytes %d", (int)CYF_FILE_BYTES);
    for (i = 0; i < 2; ++i) {
        const char *why;
        b[i] = Load(kName[i], &n[i]);
        why = b[i] ? CyrFileParse(b[i], n[i], &s[i]) : "not there";
        CHECK(!why, "%s: %s", kName[i], why);
        if (why) return printf("cyrfont_test: FAILED\n"), 1;
    }
    TestParse(b[0], n[0]);
    for (i = 0; i < 2; ++i) TestLetters(&s[i], &s[0]);
    TestPaint(&s[0]);
    TestMode(&s[0]);
    TestGameFont(&s[0]);
    {   // what the painter leaves, for the eye: out\cyrfont_page.pgm (cells 0 to 45 font 0, 57 on font 1)
        FILE *f = fopen("out/cyrfont_page.pgm", "wb");
        memset(g_page, 0, sizeof g_page);
        for (i = 0; i < CYR_OWN; ++i) CyrPaintCell(g_page, i, &s[0].font[0], 0, i), CyrPaintCell(g_page, 57 + i, &s[0].font[1], 1, i);
        if (f) {
            int x, y;
            fprintf(f, "P5 512 204 255\n");
            for (y = 0; y < 204; ++y)
                for (x = 0; x < 512; ++x) { const int v = Nib(g_page, x, y); fputc(v ? 0x3F + 32 * v : 0, f); }
            fclose(f);
        }
    }
    printf("cyrfont_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
