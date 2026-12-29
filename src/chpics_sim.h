// chpics_sim.h - v3.106.0 CHP: the pictures of the Chances pages, the pure part (chpics.inc does the game, the files and the device; test\chpics_sim_test.c).
// Items: the game's own data\item_l.bin (its item box: 0x513940 HudSlotSetIconBig): a bank at 0x80 with five 512 x 512 DXT3 sheets, cells of 96 x 96, five in a
// row; which sheet and cell: the game's table at 0x5C0120 (121 rows of five signed bytes: item, cell, texture, clut, flag). 96 is 24 whole blocks, so a cell
// is copied as it is. Enemies: SH4Refined\data\enemy_pics.dat (tools\make_enemy_pics.py: the format is written there), DXT5, 384 and 192 a side.
#ifndef CHPICS_SIM_H
#define CHPICS_SIM_H
#include <string.h>
#define CHP_DXT3 0x33545844u
#define CHP_DXT5 0x35545844u
#define CHP_ITEM_TABLE 0x5C0120
#define CHP_ITEM_ROWS 121
#define CHP_ITEM_CELL 96u
#define CHP_ITEM_HEAD 0x480u           // the bank's header, its records and parts: everything before the first sheet
#define CHP_ITEM_SHEETS 5u
#define CHP_DAT_ROW 48u
#define CHP_DAT_MAX 64u                // pictures in a file, at most
#define CHP_DAT_HEAD (64u + CHP_DAT_ROW * CHP_DAT_MAX)
#define CHP_SIZES 2
typedef struct {                       // where one picture's blocks lie in its file
    unsigned fmt, side;                // DXT3 / DXT5; the picture's side in texels (a multiple of 4)
    unsigned at, span;                 // the first byte and the bytes to read in one go
    unsigned pitch, row, rows;         // from one row of blocks to the next, the row's own bytes, the rows
    int hasCrc;
    unsigned crc;
} ChpCut;

static unsigned ChpRd(const unsigned char *p) { return p[0] | (unsigned)p[1] << 8 | (unsigned)p[2] << 16 | (unsigned)p[3] << 24; }
static unsigned ChpCrc32(const unsigned char *p, size_t n)  // zlib's
{
    unsigned c = 0xFFFFFFFFu;
    int k;
    for (; n; --n)
        for (c ^= *p++, k = 0; k < 8; ++k) c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1)));
    return ~c;
}
static unsigned ChpTexSide(unsigned side)  // the texture that holds it: the next power of two (what every device takes)
{
    unsigned t = 4;
    while (t < side) t *= 2;
    return t;
}

// ---------------------------------------------------------------- an item
// The sheet and the cell of an item, from the game's own table (signed bytes: 0x80 .. 0x84 are negative there). NULL = found.
static const char *ChpItemCell(const signed char *tab, int rows, int item, unsigned *tex, unsigned *cell)
{
    int i;
    for (i = 0; i < rows; ++i, tab += 5)
        if ((tab[0] & 255) == item) {
            if (tab[1] < 0 || tab[1] > 24 || tab[2] < 0 || (unsigned)tab[2] >= CHP_ITEM_SHEETS) return "the game has no small picture of this item";
            *cell = (unsigned)tab[1], *tex = (unsigned)tab[2];
            return NULL;
        }
    return "the game's table does not have this item";
}
// d: the file's first CHP_ITEM_HEAD bytes; size: the whole file's. NULL = c is filled, else what is wrong with the file.
static const char *ChpItemCut(const unsigned char *d, unsigned n, unsigned long long size, unsigned tex, unsigned cell, ChpCut *c)
{
    const unsigned char *b = d + 0x80, *p;
    unsigned count, rec, rel, off, w, h, x = cell % 5 * CHP_ITEM_CELL, y = cell / 5 * CHP_ITEM_CELL;
    unsigned long long sheet;
    memset(c, 0, sizeof *c);
    if (n < CHP_ITEM_HEAD || size < CHP_ITEM_HEAD || size > 0x4000000u) return "its size is out of range";
    count = b[0] | (unsigned)b[1] << 8;
    if (ChpRd(d) != 1 || ChpRd(d + 4) != 0x80 || count < CHP_ITEM_SHEETS || count > 32 || (b[2] | (unsigned)b[3] << 8) != count) return "it is not the game's picture bank";
    if (tex >= count || tex >= CHP_ITEM_SHEETS) return "it has no such sheet";
    rec = ChpRd(b + 0x10 + 4 * (count + tex));                    // (as 0x42ABD0: the record of the same number)
    if (rec > CHP_ITEM_HEAD - 0x80 - 0x10) return "a record lies outside its header";
    rel = ChpRd(b + rec + 0xC);
    if (!ChpRd(b + rec + 4) || rel > CHP_ITEM_HEAD || rec + rel > CHP_ITEM_HEAD - 0x80 - 0x70) return "a record lies outside its header";
    p = b + rec + rel;                                             // the Direct3D part: +20 w, +24 h, +28 format, +30 level 0's bytes, +50 where they are
    w = ChpRd(p + 0x20), h = ChpRd(p + 0x24), off = ChpRd(p + 0x50);
    if ((ChpRd(p + 0x28) != CHP_DXT3 && ChpRd(p + 0x28) != CHP_DXT5) || w != 512 || h != 512 || ChpRd(p + 0x30) != 512 * 512) return "a sheet is not 512 x 512 DXT3";
    if (x + CHP_ITEM_CELL > w || y + CHP_ITEM_CELL > h) return "a cell lies outside its sheet";
    sheet = (unsigned long long)(p - d) + off;
    if (sheet < CHP_ITEM_HEAD || sheet + 512 * 512 > size) return "it ends too early";
    c->fmt = ChpRd(p + 0x28), c->side = CHP_ITEM_CELL, c->pitch = 512 / 4 * 16, c->row = CHP_ITEM_CELL / 4 * 16, c->rows = CHP_ITEM_CELL / 4;
    c->at = (unsigned)sheet + y / 4 * c->pitch + x / 4 * 16, c->span = c->pitch * (c->rows - 1) + c->row;
    return NULL;
}

// ---------------------------------------------------------------- an enemy
static int ChpLevelOf(float px) { return px > 0.0f && px <= 192.0f * 1.03f ? 1 : 0; }  // the size for a picture px pixels high: never blown up by more than 3 % where a larger one is there
// d: the file's first n bytes (min of its size and CHP_DAT_HEAD). NULL = c is filled; *file: the reason is the whole file's (1) or this picture's (0).
static const char *ChpDatCut(const unsigned char *d, unsigned n, unsigned long long size, const char *key, int level, ChpCut *c, int *file)
{
    unsigned count, i, side, bytes, at;
    const unsigned char *r;
    memset(c, 0, sizeof *c);
    *file = 1;
    if (n < 64 || size < 64 || memcmp(d, "SH4EPIC1", 8)) return "it is not a file of enemy pictures";
    count = ChpRd(d + 8);
    if (ChpRd(d + 12) != CHP_SIZES || ChpRd(d + 24) != CHP_DXT5 || !count || count > CHP_DAT_MAX) return "it is of another version";
    if (ChpRd(d + 28) != size) return "it is not whole";
    if (n < 64 + CHP_DAT_ROW * count) return "it ends too early";
    if (ChpCrc32(d + 64, CHP_DAT_ROW * count) != ChpRd(d + 32)) return "its table is damaged";
    if (level < 0 || level >= CHP_SIZES) level = 0;
    side = ChpRd(d + 16 + 4 * level);
    if (side < 4 || side > 512 || side % 4) return "its pictures are of another size";
    *file = 0;
    for (i = 0, r = d + 64; i < count; ++i, r += CHP_DAT_ROW)
        if (!strncmp((const char *)r, key, 16)) {
            at = ChpRd(r + 16 + 12 * level), bytes = ChpRd(r + 20 + 12 * level);
            if (bytes != side * side || at < 64 + CHP_DAT_ROW * count || (unsigned long long)at + bytes > size) return "a picture lies outside it";
            c->fmt = CHP_DXT5, c->side = side, c->at = at, c->span = bytes, c->pitch = c->row = side / 4 * 16, c->rows = side / 4;
            c->hasCrc = 1, c->crc = ChpRd(r + 24 + 12 * level);
            return NULL;
        }
    return "it has no picture of this enemy";
}

// After the read: the check sum, then the rows moved together (b: c->span bytes; afterwards rows x row bytes at its start). NULL = good.
static const char *ChpPack(unsigned char *b, const ChpCut *c)
{
    unsigned r;
    if (c->hasCrc && ChpCrc32(b, c->span) != c->crc) return "a picture in it is damaged";
    if (c->pitch != c->row)
        for (r = 1; r < c->rows; ++r) memmove(b + r * c->row, b + r * c->pitch, c->row);
    return NULL;
}

// ---------------------------------------------------------------- where it stands
// The box x, y, w, h (page units: 512 x 448, over the 4:3 part of a screen of W x H; S = SH4WM_Scale2D, as graph.inc GraphMap) in pixels, and in its middle the
// largest square of whole pixels: a picture keeps its shape whatever the page is stretched to. 1 = px (left, top, right, bottom) is filled.
static int ChpFit(float W, float H, float S, float x, float y, float w, float h, float px[4])
{
    const float s = S > 0.0f ? S : 1.0f, sx = W / (512.0f * s), sy = H / 448.0f;
    float a, b;
    int side;
    if (!(W >= 64.0f) || !(H >= 64.0f) || W > 16384.0f || H > 16384.0f || !(s < 8.0f) || !(w > 0.0f) || !(h > 0.0f) || !(w <= 2048.0f) || !(h <= 2048.0f)) return 0;
    if (!(x > -4096.0f && x < 4096.0f && y > -4096.0f && y < 4096.0f)) return 0;
    a = w * sx, b = h * sy;
    side = (int)((a < b ? a : b) + 0.5f);
    if (side < 1) return 0;
    a = 0.5f * W + (x + 0.5f * w - 256.0f) * sx - 0.5f * side, b = (y + 0.5f * h) * sy - 0.5f * side;
    px[0] = (float)(int)(a + 4096.5f) - 4096.0f, px[1] = (float)(int)(b + 4096.5f) - 4096.0f;  // (rounded, also left of the screen's edge)
    px[2] = px[0] + side, px[3] = px[1] + side;
    return 1;
}
static unsigned ChpDiffuse(float alpha, int a256)  // white with the caller's alpha times the page's fade (0 .. 256)
{
    const float a = alpha > 0.0f ? alpha < 1.0f ? alpha : 1.0f : 0.0f;
    const int f = a256 < 0 ? 0 : a256 > 256 ? 256 : a256;
    return (unsigned)(a * 255.0f * f / 256.0f + 0.5f) << 24 | 0xFFFFFFu;
}
#endif
