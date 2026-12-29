// v3.106.0 CHP: native test of src\chpics_sim.h (test\build_chpics_test.cmd): the cell of an item in item_l.bin, the file of enemy pictures (whole, cut short,
// damaged, of another version), the size chosen, the place on screen at every shape.
//   chpics_sim_test [enemy_pics.dat [item_l.bin ["SILENT HILL 4.exe"]]]    with the real files: all 21 enemies at both sizes, all 39 items by the game's own table
#define _CRT_SECURE_NO_WARNINGS
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../src/chpics_sim.h"
#include "../src/weights_sim.h"
static int bad, n;
#define T(c) (++n, (c) ? 0 : (++bad, printf("FAIL line %d: %s\n", __LINE__, #c)))
static void Wr(unsigned char *p, unsigned v) { p[0] = (unsigned char)v, p[1] = (unsigned char)(v >> 8), p[2] = (unsigned char)(v >> 16), p[3] = (unsigned char)(v >> 24); }
static unsigned char *Load(const char *path, unsigned *size)
{
    FILE *f = fopen(path, "rb");
    unsigned char *b;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END), *size = (unsigned)ftell(f), rewind(f);
    b = (unsigned char *)malloc(*size + 1);
    if (fread(b, 1, *size, f) != *size) *size = 0;
    fclose(f);
    return b;
}
static const char *Dat(const unsigned char *b, unsigned size, const char *key, int level, ChpCut *c, int *file)
{
    return ChpDatCut(b, size < CHP_DAT_HEAD ? size : CHP_DAT_HEAD, size, key, level, c, file);
}
static unsigned char *MakeDat(unsigned *size)  // three pictures of 8 and 4 texels a side
{
    static const char *const k[3] = { "Hummer", "GumHead", "GumHead2" };
    unsigned at = 64 + 3 * 48, i, l, j;
    unsigned char *b = (unsigned char *)calloc(1, 1024);
    memcpy(b, "SH4EPIC1", 8), Wr(b + 8, 3), Wr(b + 12, 2), Wr(b + 16, 8), Wr(b + 20, 4), Wr(b + 24, CHP_DXT5);
    for (i = 0; i < 3; ++i) {
        unsigned char *r = b + 64 + 48 * i;
        strcpy((char *)r, k[i]);
        for (l = 0; l < 2; ++l) {
            const unsigned m = l ? 16 : 64;
            for (j = 0; j < m; ++j) b[at + j] = (unsigned char)(i * 100 + l * 50 + j);
            Wr(r + 16 + 12 * l, at), Wr(r + 20 + 12 * l, m), Wr(r + 24 + 12 * l, ChpCrc32(b + at, m)), at += m;
        }
    }
    Wr(b + 28, at), Wr(b + 32, ChpCrc32(b + 64, 3 * 48));
    *size = at;
    return b;
}
static void TestDat(void)
{
    unsigned size, i;
    unsigned char *b = MakeDat(&size), s;
    ChpCut c;
    int f, l;
    T(ChpCrc32((const unsigned char *)"123456789", 9) == 0xCBF43926u);
    for (l = 0; l < 2; ++l) T(!Dat(b, size, "GumHead", l, &c, &f) && b[c.at] == 100 + 50 * l && c.span == (l ? 16u : 64u) && c.side == (l ? 4u : 8u) && c.rows == c.side / 4 && !ChpPack(b + c.at, &c));
    T(!Dat(b, size, "GumHead2", 0, &c, &f) && b[c.at] == 200);  // (not the shorter name)
    T(Dat(b, size, "Gum", 0, &c, &f) && !f);                     // this picture only
    T(!Dat(b, size, "Hummer", 7, &c, &f) && c.side == 8);
    for (i = 0; i < size; ++i) T(Dat(b, i, "GumHead", 0, &c, &f) && f);  // cut short anywhere: the whole file is refused
    for (i = 0; i < 64 + 3 * 48; ++i) {                          // one byte of the header or the table wrong: refused, or it changes nothing (the zero bytes at the header's end)
        s = b[i], b[i] ^= 0x5A;
        if (i < 36 && !(i >= 16 && i < 24)) T(Dat(b, size, "GumHead", 0, &c, &f) && f);
        else if (i >= 64) T(Dat(b, size, "GumHead", 0, &c, &f) && f);
        else if (!Dat(b, size, "GumHead", 0, &c, &f)) T((unsigned long long)c.at + c.span <= size);
        b[i] = s;
    }
    T(!Dat(b, size, "GumHead", 0, &c, &f));
    b[c.at + 63] ^= 1;
    T(ChpPack(b + c.at, &c) != NULL);                             // a wrong byte in the picture
    b[c.at + 63] ^= 1;
    Wr(b + 64 + 48 + 16, size - 8), Wr(b + 32, ChpCrc32(b + 64, 3 * 48));  // a sound table that points past the end
    T(Dat(b, size, "GumHead", 0, &c, &f) && !f);
    Wr(b + 64 + 48 + 16, 0xFFFFFFF0u), Wr(b + 32, ChpCrc32(b + 64, 3 * 48));
    T(Dat(b, size, "GumHead", 0, &c, &f) && !f);
    free(b);
}
static unsigned char *MakeBank(unsigned *size)  // item_l.bin's shape: the header of six pictures, sheet t's block row r, block x holds t, r, x
{
    unsigned char *b = (unsigned char *)calloc(1, *size = 0x480 + 5 * 0x40000);
    unsigned t, r, x;
    Wr(b, 1), Wr(b + 4, 0x80), Wr(b + 0x80, 0x60006);
    for (t = 0; t < 6; ++t) {
        const unsigned rec = 0xA0 + 0x10 * t, rel = 0x60 + 0x60 * t;
        unsigned char *p = b + 0x80 + rec + rel;
        Wr(b + 0x90 + 4 * t, 0x40 + 0x10 * t), Wr(b + 0x90 + 4 * (6 + t), rec), Wr(b + 0x80 + rec + 4, 1), Wr(b + 0x80 + rec + 0xC, rel);
        Wr(p + 0x20, 512), Wr(p + 0x24, 512), Wr(p + 0x28, CHP_DXT3), Wr(p + 0x30, 0x40000), Wr(p + 0x50, 0x480 + t * 0x40000 - (0x80 + rec + rel));
    }
    for (t = 0; t < 5; ++t)
        for (r = 0; r < 128; ++r)
            for (x = 0; x < 128; ++x) { unsigned char *q = b + 0x480 + t * 0x40000 + r * 2048 + x * 16; q[0] = (unsigned char)t, q[1] = (unsigned char)r, q[2] = (unsigned char)x; }
    return b;
}
static void TestItem(void)
{
    static const signed char tab[] = { 0, 0, 0, 0, 0, 11, 8, 1, 1, 0, 80, -1, 5, 5, 0, -124, 24, 4, 4, 0, 7, 3, 5, 5, 0 };
    unsigned size, t = 9, k = 9, i, r;
    unsigned char *b = MakeBank(&size), *w = (unsigned char *)malloc(0x40000), s;
    ChpCut c;
    T(!ChpItemCell(tab, 5, 11, &t, &k) && t == 1 && k == 8);
    T(!ChpItemCell(tab, 5, 0x84, &t, &k) && t == 4 && k == 24);  // signed bytes
    T(ChpItemCell(tab, 5, 80, &t, &k) != NULL);                  // a whole picture, no cell
    T(ChpItemCell(tab, 5, 7, &t, &k) != NULL);                   // the sixth sheet is another one
    T(ChpItemCell(tab, 5, 12, &t, &k) != NULL);
    for (t = 0; t < 5; ++t)
        for (k = 0; k < 25; ++k) {
            T(!ChpItemCut(b, CHP_ITEM_HEAD, size, t, k, &c) && c.side == 96 && c.rows == 24 && c.row == 384 && c.at + c.span <= size);
            memcpy(w, b + c.at, c.span);
            T(!ChpPack(w, &c));
            for (r = 0, i = 0; r < 24 * 24; ++r) i += w[r * 16] != t || w[r * 16 + 1] != k / 5 * 24 + r / 24 || w[r * 16 + 2] != k % 5 * 24 + r % 24;
            T(i == 0);
        }
    T(ChpItemCut(b, CHP_ITEM_HEAD, size, 0, 25, &c) != NULL);   // below the sheet's last row
    T(ChpItemCut(b, CHP_ITEM_HEAD, size, 5, 0, &c) != NULL);
    T(ChpItemCut(b, CHP_ITEM_HEAD, size - 1, 4, 0, &c) != NULL && !ChpItemCut(b, CHP_ITEM_HEAD, size - 1, 3, 0, &c));
    for (i = 0; i < CHP_ITEM_HEAD; ++i) T(ChpItemCut(b, i, i, 1, 8, &c) != NULL);
    for (i = 0; i < CHP_ITEM_HEAD; ++i)                          // any byte of the header wrong, four ways: refused, or a cut inside the file
        for (r = 0; r < 4; ++r) {
            static const unsigned char x[4] = { 0xFF, 0x80, 0x01, 0x40 };
            s = b[i], b[i] ^= x[r];
            if (!ChpItemCut(b, CHP_ITEM_HEAD, size, 1, 8, &c)) T((unsigned long long)c.at + c.span <= size && c.span <= 0x40000 && c.row * c.rows == 9216);
            b[i] = s;
        }
    free(b), free(w);
}
static void TestFit(void)
{
    static const float scr[][3] = { { 1920, 1080, 1.3333334f }, { 1440, 1080, 1 }, { 3840, 2160, 1.3333334f }, { 2560, 1440, 1.3333334f }, { 3440, 1440, 1.7916666f }, { 1280, 1024, 0.9375f },
                                    { 1920, 1200, 1.2f }, { 640, 480, 1 }, { 720, 1080, 0.5f }, { 5120, 1440, 2.6666667f }, { 1920, 1080, 1 } };
    int i;
    float r[4];
    for (i = 0; i < (int)(sizeof scr / sizeof scr[0]); ++i) {
        const float W = scr[i][0], H = scr[i][1], S = scr[i][2], sx = W / (512 * S), sy = H / 448, x0 = W / 2 + (405.7f - 256) * sx, y0 = 97.5f * sy;
        T(ChpFit(W, H, S, 405.7f, 97.5f, 59.7f, 69.7f, r));
        T(r[2] - r[0] == r[3] - r[1] && r[0] == floorf(r[0]) && r[1] == floorf(r[1]));                                  // a square of whole pixels
        T(r[0] >= x0 - 1.01f && r[2] <= x0 + 59.7f * sx + 1.01f && r[1] >= y0 - 1.01f && r[3] <= y0 + 69.7f * sy + 1.01f);  // inside its box
        T(fabsf((r[0] + r[2]) / 2 - (x0 + 59.7f * sx / 2)) <= .51f && fabsf((r[1] + r[3]) / 2 - (y0 + 69.7f * sy / 2)) <= .51f);  // in its middle
        T(fabsf((r[3] - r[1]) - (59.7f * sx < 69.7f * sy ? 59.7f * sx : 69.7f * sy)) <= .51f);                          // as large as it can be
    }
    T(ChpFit(1920, 1080, 1.3333334f, 405.7f, 97.5f, 59.7f, 69.7f, r) && r[3] - r[1] == 168);
    T(ChpFit(3840, 2160, 1.3333334f, 405.7f, 97.5f, 59.7f, 69.7f, r) && r[3] - r[1] == 336 && ChpLevelOf(336) == 0);
    T(ChpFit(1920, 1080, 1.3333334f, -200, 0, 60, 70, r) && r[2] - r[0] == r[3] - r[1] && r[0] < 0);
    T(!ChpFit(0, 0, 1, 0, 0, 10, 10, r) && !ChpFit(1920, 1080, 1, 0, 0, 0, 10, r) && !ChpFit(1920, 1080, 1, 0, 0, 10, sqrtf(-1.0f), r) && !ChpFit(1920, 1080, 1, sqrtf(-1.0f), 0, 10, 10, r) && !ChpFit(1920, 1080, 1, 1e30f, 0, 10, 10, r) && !ChpFit(1920, 1080, 1, 0, 0, .1f, .1f, r));
    T(ChpLevelOf(168) == 1 && ChpLevelOf(192) == 1 && ChpLevelOf(227) == 0 && ChpLevelOf(0) == 0);
    T(ChpTexSide(96) == 128 && ChpTexSide(384) == 512 && ChpTexSide(192) == 256 && ChpTexSide(256) == 256);
    T(ChpDiffuse(1, 256) == 0xFFFFFFFFu && ChpDiffuse(1, 128) == 0x80FFFFFFu && ChpDiffuse(.5f, 256) == 0x80FFFFFFu && ChpDiffuse(0, 256) == 0xFFFFFFu && ChpDiffuse(7, 999) == 0xFFFFFFFFu && ChpDiffuse(sqrtf(-1.0f), 256) == 0xFFFFFFu);
}
static int Clear(const unsigned char *b, const ChpCut *c)  // blocks of a packed picture whose alpha is not zero throughout
{
    unsigned i, m = 0;
    for (i = 0; i < c->rows * c->row; i += 16) m += c->fmt == CHP_DXT5 ? b[i] || b[i + 1] : ChpRd(b + i) || ChpRd(b + i + 4);
    return (int)m;
}
static void TestReal(int ac, char **av)
{
    unsigned size, i, t, k;
    int l, f, seen = 0;
    ChpCut c;
    unsigned char *b, *w = (unsigned char *)malloc(0x80000), *exe;
    if (ac > 1) {
        T((b = Load(av[1], &size)) != NULL);
        if (b) {
            for (i = 0; i < WT_N_ENEMIES; ++i)
                for (l = 0; l < 2; ++l) {
                    T(!Dat(b, size, kWtEnemies[i].key, l, &c, &f) && c.side == (l ? 192u : 384u));
                    memcpy(w, b + c.at, c.span);
                    T(!ChpPack(w, &c) && Clear(w, &c) > (int)(c.rows * c.rows / 20) && Clear(w, &c) < (int)(c.rows * c.rows * 9 / 10)), ++seen;
                }
            free(b);
        }
    }
    if (ac > 3) {
        T((b = Load(av[2], &size)) != NULL && (exe = Load(av[3], &i)) != NULL && i > 0x1C1000);
        if (b && exe) {  // the exe's table: .rdata / .data lie in the file as in memory here, found by its first rows
            static const signed char first[10] = { 0, 0, 0, 0, 0, 1, 10, 1, 1, 0 };
            const signed char *tab = NULL;
            for (t = 0x1B0000; t + 700 < i && !tab; ++t) if (!memcmp(exe + t, first, 10)) tab = (const signed char *)exe + t;
            T(tab != NULL);
            for (i = 0; tab && i < WT_N_ITEMS; ++i) {
                T(!ChpItemCell(tab, CHP_ITEM_ROWS, kWtItems[i].item, &t, &k) && !ChpItemCut(b, CHP_ITEM_HEAD, size, t, k, &c));
                memcpy(w, b + c.at, c.span);
                T(!ChpPack(w, &c) && Clear(w, &c) > 20 && Clear(w, &c) < 560), ++seen;
            }
        }
    }
    printf("real files: %d pictures read\n", seen);
    free(w);
}
int main(int ac, char **av)
{
    TestDat(), TestItem(), TestFit(), TestReal(ac, av);
    printf("chpics_sim_test: %d checks, %d failed\n", n, bad);
    return bad != 0;
}
