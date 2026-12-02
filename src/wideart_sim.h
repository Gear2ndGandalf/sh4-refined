// v3.63 WA363: pure rules of Wide Art (wideart.inc). Native test: test\wideart_sim_test.c (test\build_wa_test.cmd);
// tools\wa363_dump.c prints the plans below for the mock-up sheet (tools\wa363_mockup.py), so the sheet shows what
// the code draws. No game, no Windows headers.
//
// The user (2026-11-29, staging/aspect_research/REPORT.md stage 2): "I approve as it looks pretty incredible so far."
// Wide Art = a full-screen picture extended offline into a wider picture whose middle is the original, byte for byte
// (staging/aspect_research/wideart/: outpainting with the centre locked). The pack (PACK_FORMAT.md, made by
// tools\wideart_pack.py) holds one <key>.dds per picture, keyed like [Textures] Pack (texpack_core.h TpKeyOf: the first
// 16 hex digits of the MD5 of the original's level 0 as stored in the bank), and manifest.tsv:
//   format<TAB>1
//   key<TAB>name<TAB>art_w<TAB>centre_x0<TAB>centre_w<TAB>rows<TAB>orig_w<TAB>orig_h      (a header line, skipped)
//   a42d8d319a17db0b<TAB>option<TAB>1366<TAB>427<TAB>512<TAB>448<TAB>512<TAB>512
// The DDS is art_w x orig_h, A8R8G8B8, one level: columns centre_x0 .. centre_x0 + centre_w - 1 are the original's
// whole level 0 (every row, alpha too); the columns beside it are the new art, 1 texel = 1 canvas unit, as the original.
//
// Drawing (wideart.inc): the picture is drawn ONCE with the wide texture, in the interface set (4:3 proportions), so
// the original's texels land exactly where the game puts them and the new art continues them at the same density:
// - a batch (the title / Options / Button Config grid 0x552FA0, the Load Game screen): every vertex's u moves by
//   centre_x0 (the wobbling grid keeps its wobble in the middle) and a side quad is added on each side, from the
//   picture's edge to the screen edge (WartBatchSides), in the same flush with the same vertex colour and alpha;
// - a sprite (memos, Scrap Book, map, item box, close-ups, Game Over, results, opening pictures, the save screen): the
//   sprite is widened by whole texels on each side with the game's own u(x) kept (WartSpritePlan, the +0.5 rule of
//   0x564F00), and the game draws it with the wide texture.
// The art's texels continue the original's at the original's own scale on screen (1 texel = 1 canvas unit on the 512
// canvas, where every stock picture is drawn; 640 / 512 units on the 640 canvas), so the picture must be WHOLE (u 0 ..
// centre_w); its scale only has to be plausible.
// Anything that does not fit (not the whole picture at 1 : 1, the art narrower than the screen, a bad file): the
// caller keeps Black's sides (w4's WS363 look).
#ifndef WIDEART_SIM_H
#define WIDEART_SIM_H
#include "texpack_core.h"  // TpKey, TpHexKey, TpDdsParse (pure)
#include <stdarg.h>  // v3.63.1 WF363: WartWhy
#include <stdio.h>

#define WART_MAX 64                  // pictures in a manifest (the census has 49)
#define WART_FORMAT 1                // manifest.tsv "format<TAB>1"
#define WART_MAX_W 4096u             // art width limit (texels); the texture is the next power of two
#define WART_PAD_PX 2.0f             // a side quad runs this many pixels past the screen edge (as MW_PAST_PX)
#define WART_SHORT_PX 0.5f           // the art may miss the screen edge by this much (else: too narrow for the shape)
#define WART_SLOPE_MIN 0.25f         // texels per canvas unit: a picture drawn between 4x and 1 / 4x (the sides continue it at its own scale)
#define WART_SLOPE_MAX 4.0f
#define WART_EDGE_TOL 0.5f           // the picture's u at its edges: 0 and centre_w within half a texel
#define WART_CLIP_MARGIN_PX 0.5f     // the 4:3 clip leaves half a pixel beyond the box (nothing of the menu is cut)

typedef struct {
    TpKey key;
    char name[24];
    int artW, x0, centreW, rows, origW, origH;
} WartInfo;

static int WartAtoi(const char *s, const char **end)  // a non-negative decimal (at most 7 digits), -1 when none
{
    int v = 0, n = 0;
    while (*s >= '0' && *s <= '9' && n < 8) v = v * 10 + (*s++ - '0'), ++n;
    *end = s;
    return n && n < 8 ? v : -1;
}

// The size rules of one manifest entry. NULL = fine, else the reason.
static const char *WartInfoCheck(const WartInfo *m)
{
    if (m->origW < 8 || m->origH < 8 || m->origW > 4096 || m->origH > 4096) return "the original's size is out of range";
    if (m->centreW != m->origW) return "centre_w is not the original's width";
    if (m->rows < 1 || m->rows > m->origH) return "rows out of range";
    if (m->x0 < 0 || m->x0 + m->centreW > m->artW) return "the centre does not fit in the art";
    if (m->artW <= m->centreW || (unsigned)m->artW > WART_MAX_W) return "art_w out of range";
    return NULL;
}

// One line of manifest.tsv (no line end needed). Returns NULL for a data line (m filled), "" for a line to skip
// (blank, # comment, the header, the format line: *format set), else the reason it is refused.
static const char *WartParseLine(const char *s, WartInfo *m, int *format)
{
    const char *e;
    int i, v[6];
    memset(m, 0, sizeof *m);
    if (!s) return "";
    while (*s == ' ') ++s;
    if (!*s || *s == '\r' || *s == '\n' || *s == '#') return "";
    if (!strncmp(s, "format\t", 7)) {
        *format = WartAtoi(s + 7, &e);
        return "";
    }
    if (!strncmp(s, "key\t", 4)) return "";
    if (!TpHexKey(s, &m->key) || s[16] != '\t') return "the key is not 16 hex digits";
    s += 17;
    for (i = 0; *s && *s != '\t' && i < (int)sizeof m->name - 1; ++i) m->name[i] = *s++;
    m->name[i] = 0;
    if (*s != '\t') return "the name is missing or too long";
    for (i = 0; i < 6; ++i) {
        if (*s++ != '\t') return "a number is missing";
        if ((v[i] = WartAtoi(s, &e)) < 0) return "a number is not a whole number";
        s = e;
    }
    if (*s && *s != '\r' && *s != '\n' && *s != '\t') return "junk after the numbers";
    m->artW = v[0], m->x0 = v[1], m->centreW = v[2], m->rows = v[3], m->origW = v[4], m->origH = v[5];
    return WartInfoCheck(m);
}

static unsigned WartPow2(unsigned x)  // the smallest power of two >= x (x >= 1)
{
    unsigned p = 1;
    while (p < x && p < 0x80000000u) p <<= 1;
    return p;
}

// ---------------------------------------------------------------- v3.66 WP366 (WA365): DXT originals
// The map's paper backdrop (DXT3), the Scrap Book tray (DXT1), the key / code pads and the dark code-pad memo (DXT3) are
// DXT pictures; v3.63 .. v3.65 refused them ("not A8R8G8B8"). Their key stays TpKeyOf of level 0 as stored (the bytes
// [Textures] Pack keys a DXT texture by); the art stays A8R8G8B8 and its centre is compared, exactly, with the
// original's level 0 decoded by the rules below, the same rules tools\wideart_pack.py pastes there (dxt_decode; the
// golden vectors of test\wideart_sim_test.c and the converter's selftest are the same bytes):
// 565 -> 888 by bit replication; colours 2 / 3 = (2a + b + 1) / 3, (a + 2b + 1) / 3; DXT1 with c0 <= c1: (a + b) / 2
// and transparent black; DXT3 / DXT5 colour blocks always four colours; DXT3 alpha x 17; DXT5 alpha ((7 - i) a0 + i a1
// + 3) / 7 (a0 > a1, eight values) or ((5 - i) a0 + i a1 + 2) / 5 with 0 / 255 (six values).
// The bounds (Codex R2B-002): a DXT original is at most WART_DXT_MAX on a side (every DXT picture of the census is
// 512 x 512) and at least 4; level 0 must be exactly its block bytes; the output buffer's capacity is checked before
// anything is written; every product is in size_t after the size rule (<= 1 MB in, <= 4 MB out).
#define WART_DXT_MAX 1024u
static int WartIsDxt(unsigned fmt) { return fmt == TP_FMT_DXT1 || fmt == TP_FMT_DXT3 || fmt == TP_FMT_DXT5; }

// The sizes of a DXT picture: *need = level 0's bytes, *outNeed = the BGRA decode's. NULL = fine, else the reason.
static const char *WartDxtSizes(unsigned fmt, unsigned w, unsigned h, size_t *need, size_t *outNeed)
{
    size_t bw, bh;
    *need = *outNeed = 0;
    if (!WartIsDxt(fmt)) return "not DXT1 / DXT3 / DXT5";
    if (w < 4 || h < 4 || w > WART_DXT_MAX || h > WART_DXT_MAX) return "a DXT size outside 4 .. 1024";
    bw = ((size_t)w + 3) / 4;
    bh = ((size_t)h + 3) / 4;
    *need = bw * bh * (fmt == TP_FMT_DXT1 ? 8u : 16u);
    *outNeed = (size_t)w * h * 4;
    return NULL;
}

static void WartDxtColour(unsigned c, unsigned out[3])  // 565 -> 888 by bit replication: r, g, b
{
    const unsigned r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
    out[0] = (r << 3) | (r >> 2);
    out[1] = (g << 2) | (g >> 4);
    out[2] = (b << 3) | (b >> 2);
}

// Decodes level 0 of a DXT1 / DXT3 / DXT5 picture of w x h into out (BGRA bytes, w x h x 4, the A8R8G8B8 layout in
// memory). NULL = decoded; else the reason, and nothing was written. n must be level 0's exact size, outCap at least
// w x h x 4. Edge blocks of a size not a multiple of 4 write only their texels inside w x h.
static const char *WartDxtDecode(unsigned fmt, const unsigned char *l0, size_t n, unsigned w, unsigned h, unsigned char *out,
                                 size_t outCap)
{
    size_t need, outNeed, bx, by, bw;
    const size_t bs = fmt == TP_FMT_DXT1 ? 8u : 16u;
    const char *why = WartDxtSizes(fmt, w, h, &need, &outNeed);
    if (why) return why;
    if (!l0 || n != need) return "level 0 is not the picture's block bytes";
    if (!out || outCap < outNeed) return "the decode buffer is too small";
    bw = ((size_t)w + 3) / 4;
    for (by = 0; by < ((size_t)h + 3) / 4; ++by)
        for (bx = 0; bx < bw; ++bx) {
            const unsigned char *b = l0 + (by * bw + bx) * bs, *cb = b + (bs - 8);
            const unsigned c0 = cb[0] | (unsigned)cb[1] << 8, c1 = cb[2] | (unsigned)cb[3] << 8;
            const unsigned idx = cb[4] | (unsigned)cb[5] << 8 | (unsigned)cb[6] << 16 | (unsigned)cb[7] << 24;
            unsigned pal[4][4], a[3], c[3], k, alpha[8];
            unsigned long long abits = 0;
            int i;
            WartDxtColour(c0, a);
            WartDxtColour(c1, c);
            for (k = 0; k < 3; ++k) {
                pal[0][k] = a[k], pal[1][k] = c[k];
                if (fmt != TP_FMT_DXT1 || c0 > c1) {
                    pal[2][k] = (2 * a[k] + c[k] + 1) / 3;
                    pal[3][k] = (a[k] + 2 * c[k] + 1) / 3;
                } else {
                    pal[2][k] = (a[k] + c[k]) / 2;
                    pal[3][k] = 0;
                }
            }
            pal[0][3] = pal[1][3] = pal[2][3] = 255;
            pal[3][3] = (fmt != TP_FMT_DXT1 || c0 > c1) ? 255 : 0;
            if (fmt == TP_FMT_DXT5) {
                const unsigned a0 = b[0], a1 = b[1];
                alpha[0] = a0, alpha[1] = a1;
                for (i = 1; i <= 6; ++i) alpha[i + 1] = a0 > a1 ? ((7 - i) * a0 + i * a1 + 3) / 7 : 0;
                if (a0 <= a1) {
                    for (i = 1; i <= 4; ++i) alpha[i + 1] = ((5 - i) * a0 + i * a1 + 2) / 5;
                    alpha[6] = 0, alpha[7] = 255;
                }
                for (i = 0; i < 6; ++i) abits |= (unsigned long long)b[2 + i] << (8 * i);
            }
            for (i = 0; i < 16; ++i) {
                const size_t x = bx * 4 + (size_t)(i & 3), y = by * 4 + (size_t)(i >> 2);
                const unsigned *p = pal[(idx >> (2 * i)) & 3];
                unsigned char *o;
                unsigned al = p[3];
                if (x >= w || y >= h) continue;  // an edge block's texels outside the picture
                if (fmt == TP_FMT_DXT3) al = ((b[i >> 1] >> ((i & 1) * 4)) & 15) * 17;
                else if (fmt == TP_FMT_DXT5) al = alpha[(abits >> (3 * i)) & 7];
                o = out + (y * w + x) * 4;
                o[0] = (unsigned char)p[2], o[1] = (unsigned char)p[1], o[2] = (unsigned char)p[0], o[3] = (unsigned char)al;
            }
        }
    return NULL;
}

// A pack file against its manifest entry and the original (level 0 as stored: A8R8G8B8 rows of origW * 4 bytes, or
// (v3.66 WP366) DXT1 / DXT3 / DXT5 blocks, decoded into scratch: at least origW x origH x 4 bytes, the caller's).
// NULL = usable (t filled), else the reason. The centre must be the original byte for byte, every row: so a file under
// the wrong key, a resized or recompressed file, or another picture of the same size is refused.
static const char *WartCheckArt(const unsigned char *d, size_t n, const WartInfo *m, const unsigned char *orig, size_t origN,
                              unsigned origFmt, unsigned origW, unsigned origH, unsigned char *scratch, size_t scratchCap,
                              TpDds *t)
{
    const char *err;
    unsigned r;
    if ((err = WartInfoCheck(m)) != NULL) return err;
    if (origFmt != TP_FMT_A8R8G8B8 && !WartIsDxt(origFmt)) return "the original is not A8R8G8B8 or DXT1 / DXT3 / DXT5";
    if (origW != (unsigned)m->origW || origH != (unsigned)m->origH) return "the original's size is not the manifest's";
    if (!orig) return "the original's level 0 is short";
    if (WartIsDxt(origFmt)) {  // v3.66 WP366: decoded once per check (the caller's scratch, exactly w x h x 4)
        if ((err = WartDxtDecode(origFmt, orig, origN, origW, origH, scratch, scratchCap)) != NULL) return err;
        orig = scratch;
    } else if (origN < (size_t)origW * origH * 4)
        return "the original's level 0 is short";
    if ((err = TpDdsParse(d, n, t)) != NULL) return err;
    if (t->fmt != TP_FMT_A8R8G8B8) return "the file is not A8R8G8B8";
    if (t->w != (unsigned)m->artW || t->h != origH) return "the file's size is not art_w x orig_h";
    for (r = 0; r < origH; ++r)
        if (memcmp(d + t->off[0] + (size_t)r * t->rowBytes[0] + (size_t)m->x0 * 4, orig + (size_t)r * origW * 4,
                   (size_t)origW * 4))
            return "its centre is not the original picture (wrong key, or the file was changed)";
    return NULL;
}

// ---------------------------------------------------------------- v3.66 WP366 (WA365): see-through sides
// MISSING_ART ask 2: a picture whose art has see-through sides (cordmz: a memo page on full transparency; rinjin: a
// slab transparent below its diagonal) gets no black under them, so the game shows beside the page as around it. Both
// must hold: the key is in kWartSeeThrough (the user's OK for each, Q3 of the design: these two only) AND the art's
// sides are see-through: at least 1 % of the side texels of the drawn rows (rows < m->rows: the rows past them are the
// original's, never drawn) have alpha < 128. (The design's "half the centre's most common alpha" is 0 for cordmz, whose
// centre is 93 % transparent: measured on the pack of 2026-12-01, every opaque art has no side texel under 255 in its
// drawn rows, cordmz 100 %, rinjin 38 %; BUILD_NOTES.) px = the art's rows (BGRA), pitch bytes apart.
static int WartSideAlpha(const unsigned char *px, size_t pitch, unsigned artW, unsigned x0, unsigned centreW, unsigned rows)
{
    unsigned long long low = 0, all = 0;
    unsigned x, y;
    if (!px || !rows || x0 + centreW > artW || pitch < (size_t)artW * 4) return 0;
    for (y = 0; y < rows; ++y)
        for (x = 0; x < artW; ++x) {
            if (x >= x0 && x < x0 + centreW) continue;
            ++all;
            low += px[(size_t)y * pitch + (size_t)x * 4 + 3] < 128;
        }
    return all && low * 100 >= all;
}
static const TpKey kWartSeeThrough[] = { 0x9c4aa3cee7cc87d6ULL /* cordmz */, 0xe691568cc26b5065ULL /* rinjin */ };
static int WartSeeThroughKey(TpKey k)
{
    unsigned i;
    for (i = 0; i < sizeof kWartSeeThrough / sizeof kWartSeeThrough[0]; ++i)
        if (kWartSeeThrough[i] == k) return 1;
    return 0;
}

// ---------------------------------------------------------------- v3.66 WP366 (WA365, Codex R2B-WA-001): pinned arts
// The title / Options / Load Game arts (the grid's and the Load Game screen's) are pinned: read early, never released
// for idling, never evicted for room. Before one more texture is made with WART_LIVE_MAX alive, the least recently drawn
// UNPINNED live one goes. When every live one is pinned the new one waits (black for that picture, its file kept read;
// logged once): the pinned set (3) is smaller than WART_LIVE_MAX (5), so this is a guard, not a case of the game.
// Returns -1 (no room needed), -2 (all live pinned: wait), else the index to release.
// v3.66 audit R6 (MODES_CUTSCENES_AUDIT_366.md): the pinned arts no longer eat the in-game slots. v3.66.0 counted them in
// one pool of 5, so with the 3 pinned live the in-game pictures shared 2 textures (v3.65: 3) and Map + Scrap Book + a memo
// evicted one that was read from disk again on return (black sides meanwhile). Now an unpinned picture asks for one of
// gameSlots (3, as v3.65), counting only unpinned live textures; a pinned one has its own place (kWartPinned: 3). liveMax
// (6 = 3 + 3) stays a hard cap over all, so the total is bounded whatever the list holds. reqPinned: the asking art.
#define WART_LIVE_MAX 6    // wide textures alive at once (2048 x 512 x 4 = 4 MB each, MANAGED: plus D3D's system copy)
                           // v3.66 WP366: 5 (v3.65: 3); audit R6: 6 = the 3 pinned + WART_GAME_SLOTS
#define WART_GAME_SLOTS 3  // v3.66 audit R6: unpinned (in-game) textures alive at once, as v3.65's 3; pinned ones not counted
#define WART_EVICT_NONE (-1)
#define WART_EVICT_WAIT (-2)
static int WartEvictPick(const int *live, const unsigned *lastUse, const int *pinned, int n, int gameSlots, int liveMax, int reqPinned)
{
    int i, count = 0, unpinned = 0, pick = -1;
    for (i = 0; i < n; ++i) {
        if (!live[i]) continue;
        ++count;
        if (pinned[i]) continue;
        ++unpinned;
        if (pick < 0 || lastUse[i] < lastUse[pick]) pick = i;
    }
    if (count < liveMax && (reqPinned || unpinned < gameSlots)) return WART_EVICT_NONE;
    return pick >= 0 ? pick : WART_EVICT_WAIT;
}
static const TpKey kWartPinned[] = { 0x038ac0584929d18dULL /* title */, 0xa42d8d319a17db0bULL /* option */,
                                     0xdc61497f877c08b4ULL /* save (Load Game) */ };
static int WartPinnedKey(TpKey k)
{
    unsigned i;
    for (i = 0; i < sizeof kWartPinned / sizeof kWartPinned[0]; ++i)
        if (kWartPinned[i] == k) return 1;
    return 0;
}

// ---------------------------------------------------------------- v3.66 WP366 (WA365): the census dump
// [Window] WideArtDump=1 (hidden): once per key, a full-screen picture drawn without Wide Art is written as <key>.dds
// (its level 0 exactly as stored, DXT kept) under a legacy DDS header, and one line of dump.tsv.
// The header (128 bytes) of one level of fmt (A8R8G8B8 or DXT1 / 3 / 5), w x h. 0 = a format it does not write.
static int WartDdsHeader(unsigned char hdr[128], unsigned fmt, unsigned w, unsigned h)
{
    unsigned v[32];
    int i;
    memset(v, 0, sizeof v);
    if (!w || !h || (fmt != TP_FMT_A8R8G8B8 && !WartIsDxt(fmt))) return 0;
    v[0] = 0x20534444u;  // "DDS "
    v[1] = 124;
    v[2] = 0x1007u | (WartIsDxt(fmt) ? 0x80000u : 0x8u);  // CAPS HEIGHT WIDTH PIXELFORMAT + LINEARSIZE / PITCH
    v[3] = h;
    v[4] = w;
    v[5] = WartIsDxt(fmt) ? ((w + 3) / 4) * ((h + 3) / 4) * (fmt == TP_FMT_DXT1 ? 8u : 16u) : w * 4;
    v[7] = 1;   // one level
    v[19] = 32; // pixel format size
    if (WartIsDxt(fmt)) {
        v[20] = 0x4;  // FOURCC
        v[21] = fmt;
    } else {
        v[20] = 0x41;  // RGB | ALPHAPIXELS
        v[22] = 32, v[23] = 0xFF0000u, v[24] = 0xFF00u, v[25] = 0xFFu, v[26] = 0xFF000000u;
    }
    v[27] = 0x1000u;  // TEXTURE
    for (i = 0; i < 32; ++i)
        hdr[i * 4] = (unsigned char)v[i], hdr[i * 4 + 1] = (unsigned char)(v[i] >> 8), hdr[i * 4 + 2] = (unsigned char)(v[i] >> 16),
        hdr[i * 4 + 3] = (unsigned char)(v[i] >> 24);
    return 1;
}
#define WART_DUMP_HEAD "key\tw\th\tformat\tsite\tname\troute\twhy\tstage\troom\ttime\n"
// One line of dump.tsv (tabs and line ends in the free text become blanks). Returns the length (0 = did not fit).
static int WartDumpLine(char *out, size_t cap, TpKey key, unsigned w, unsigned h, unsigned fmt, unsigned long site,
                        const char *name, const char *route, const char *why, int stage, int room, const char *when)
{
    char clean[3][160];
    const char *src[3];
    int i, n;
    src[0] = name ? name : "", src[1] = route ? route : "", src[2] = why && *why ? why : "-";
    for (i = 0; i < 3; ++i) {
        size_t k;
        for (k = 0; src[i][k] && k < sizeof clean[i] - 1; ++k)
            clean[i][k] = (src[i][k] == '\t' || src[i][k] == '\r' || src[i][k] == '\n') ? ' ' : src[i][k];
        clean[i][k] = 0;
    }
    n = snprintf(out, cap, "%016llx\t%u\t%u\t%s\t%08lX\t%s\t%s\t%s\t%X\t%X\t%s\n", (unsigned long long)key, w, h, TpFmtName(fmt),
                 site, clean[0], clean[1], clean[2], stage, room, when ? when : "");
    return n > 0 && (size_t)n < cap ? n : 0;
}
// v3.66 WP366-001: a line made before its key was known (key 0) gets the key the worker hashed: the first 16 characters
// (lower-case hex) rewritten. 0 = not such a line (16 hex digits and a tab).
static int WartDumpKeyHex(char *line, TpKey key)
{
    static const char kHex[] = "0123456789abcdef";
    int i;
    for (i = 0; i < 16; ++i)
        if (!((line[i] >= '0' && line[i] <= '9') || (line[i] >= 'a' && line[i] <= 'f'))) return 0;
    if (line[16] != '\t') return 0;
    for (i = 0; i < 16; ++i) line[i] = kHex[(unsigned)(key >> (60 - 4 * i)) & 15u];
    return 1;
}

// ---------------------------------------------------------------- v3.66 WP366-001 (Codex pass 1): the dump's game-thread cost
// The census dump ran on the render path: v3.66.0 hashed a new picture's whole level 0 (TpKeyOf, MD5) on the game thread
// before it checked the 16 MB limit, and copied an accepted picture (up to 16 MB) there too. Now, per draw of a picture
// without Wide Art: (1) the per-source cache (the source's identity: header, level 0, size, width, height, format; then
// its 16-word fingerprint WartFingerprint, so a new bank loaded at the same address counts as new) answers "seen" for
// every draw after the first; (2) the gate refuses for good (cached) what is too big, has no DDS header, or comes after
// WART_DUMP_MAX keys, before anything is read; (3) the copy is budgeted: WART_DUMP_FRAME_BYTES a frame (always the first
// picture of a frame, so one picture up to WART_DUMP_BYTES is copied once, never in pieces), and at most
// WART_DUMP_FLIGHT_BYTES waiting for the worker threads; a picture over budget is not cached and goes on a later frame.
// The key (MD5) of a picture with none yet is hashed by the worker thread over its copy, which also writes the files.
// So each source is copied at most once a start, the hash never runs on the game thread, and with WideArtDump=0 none of
// this runs.
#define WART_DUMP_BYTES 0x1000000u         // a picture's level 0 at most (16 MB)
#define WART_DUMP_FRAME_BYTES 0x400000u    // copied on the game thread a frame (4 MB; the first picture of a frame always)
#define WART_DUMP_FLIGHT_BYTES 0x4000000u  // copies not yet written by the worker threads (64 MB)
#define WART_SRC_N 256                     // sources remembered (as many as the keys a start, WART_DUMP_MAX)
enum { WART_DUMP_GO, WART_DUMP_LATER, WART_DUMP_NEVER, WART_DUMP_SEEN };
typedef struct { const void *hdr, *l0; unsigned n, w, h, fmt, fp; } WartSrc;
typedef struct { WartSrc e[WART_SRC_N]; unsigned next; } WartSrcCache;  // all zero = empty (a source has l0 != NULL)

// The entry of the same source identity (the fingerprint not compared), -1 = none.
static int WartSrcFind(const WartSrcCache *c, const WartSrc *s)
{
    int i;
    for (i = 0; i < WART_SRC_N; ++i) {
        const WartSrc *e = &c->e[i];
        if (e->l0 == s->l0 && e->hdr == s->hdr && e->n == s->n && e->w == s->w && e->h == s->h && e->fmt == s->fmt && e->l0) return i;
    }
    return -1;
}
// Remembers s: over the entry of the same identity (its new fingerprint), else over the oldest one.
static void WartSrcPut(WartSrcCache *c, const WartSrc *s)
{
    const int i = WartSrcFind(c, s);
    if (i >= 0) c->e[i] = *s;
    else c->e[c->next++ % WART_SRC_N] = *s;
}
// The gate (nothing read yet): n level-0 bytes, header = a DDS header can be made, keysFull = WART_DUMP_MAX keys taken,
// frameUsed = bytes copied this frame, inFlight = bytes waiting for the worker threads.
static int WartDumpGate(unsigned n, int header, int keysFull, unsigned frameUsed, unsigned inFlight)
{
    if (!n || n > WART_DUMP_BYTES || !header || keysFull) return WART_DUMP_NEVER;
    if (inFlight > WART_DUMP_FLIGHT_BYTES - n) return WART_DUMP_LATER;               // (n <= 16 MB: no wrap)
    if (frameUsed && (frameUsed > WART_DUMP_FRAME_BYTES || n > WART_DUMP_FRAME_BYTES - frameUsed)) return WART_DUMP_LATER;
    return WART_DUMP_GO;
}
// One draw of source s (fingerprint filled): SEEN (the same source, the same bytes: nothing), NEVER (remembered: never
// looked at again), LATER (not remembered: a later frame), GO (remembered, n added to *frameUsed: the caller copies it).
static int WartDumpDecide(WartSrcCache *c, const WartSrc *s, int header, int keysFull, unsigned *frameUsed, unsigned inFlight)
{
    const int i = WartSrcFind(c, s);
    int g;
    if (i >= 0 && c->e[i].fp == s->fp) return WART_DUMP_SEEN;
    g = WartDumpGate(s->n, header, keysFull, *frameUsed, inFlight);
    if (g == WART_DUMP_LATER) return g;
    WartSrcPut(c, s);
    if (g == WART_DUMP_GO) *frameUsed += s->n;
    return g;
}
// The keys dumped this start (worker threads and the game thread: the caller holds the lock). 1 = key taken now; 0 = it
// was taken already, the list is full, or key 0.
static int WartKeyClaim(TpKey *list, int *n, int max, TpKey key)
{
    int i;
    if (!key) return 0;
    for (i = 0; i < *n; ++i)
        if (list[i] == key) return 0;
    if (*n >= max) return 0;
    list[(*n)++] = key;
    return 1;
}

// One row of the texture: the art's row, then the art's last texel repeated to the power-of-two width (never sampled
// on screen: only the half texel past the art's edge under bilinear filtering sees it).
static void WartPadRow(unsigned int *dst, const unsigned int *src, unsigned artW, unsigned texW)
{
    unsigned x;
    memcpy(dst, src, (size_t)artW * 4);
    for (x = artW; x < texW; ++x) dst[x] = src[artW - 1];
}

// The screen in canvas units under the interface set: a canvas of width cw (512, or 640) is drawn 4:3 in the middle,
// so the screen spans cw / 2 -+ cw / 2 * S. *unit = canvas units per pixel.
static void WartScreen(float cw, float s, int wpx, float *scrL, float *scrR, float *unit)
{
    *scrL = cw * 0.5f - cw * 0.5f * s;
    *scrR = cw * 0.5f + cw * 0.5f * s;
    *unit = cw * s / (float)wpx;
}

// A side quad of a batch: its x span (canvas units) and the wide texture's u (texels) at x0 / x1.
typedef struct { float x0, x1, uL, uR; } WartSide;

// The batch's side quads. The picture spans x ex0 .. ex1 with u uAt0 (at ex0) .. uAt1 (at ex1) in the original's texels;
// the wide u is u + m->x0. Returns the sides drawn (1 left, 2 right; 0 = the picture reaches both screen edges), or -1
// with *why when the art cannot be used (the caller keeps Black's sides).
static int WartBatchSides(const WartInfo *m, float ex0, float ex1, float uAt0, float uAt1, float scrL, float scrR, float unit,
                        WartSide *l, WartSide *r, const char **why)
{
    float slope, xMin, xMax, want;
    int mask = 0;
    *why = NULL;
    if (!(ex1 - ex0 > 1.0f) || !(ex1 - ex0 < 1.0e5f) || !(scrR > scrL) || !(unit > 0.0f && unit < 100.0f) ||
        !(uAt0 > -1.0e5f && uAt0 < 1.0e5f) || !(uAt1 > -1.0e5f && uAt1 < 1.0e5f)) {
        *why = "implausible numbers";
        return -1;
    }
    if (!(uAt0 > -WART_EDGE_TOL && uAt0 < WART_EDGE_TOL) || !(uAt1 > m->centreW - WART_EDGE_TOL && uAt1 < m->centreW + WART_EDGE_TOL)) {
        *why = "not the whole picture";
        return -1;
    }
    slope = (uAt1 - uAt0) / (ex1 - ex0);
    if (!(slope > WART_SLOPE_MIN && slope < WART_SLOPE_MAX)) {
        *why = "an implausible scale";
        return -1;
    }
    xMin = ex0 - ((float)m->x0 + uAt0) / slope;                      // the art's left edge on the screen
    xMax = ex1 + ((float)(m->artW - m->x0) - uAt1) / slope;          // and its right edge
    if (scrL < xMin - WART_SHORT_PX * unit || scrR > xMax + WART_SHORT_PX * unit) {
        *why = "the art is narrower than this shape";
        return -1;
    }
    if (ex0 > scrL) {
        want = scrL - WART_PAD_PX * unit;
        l->x0 = want > xMin ? want : xMin;
        l->x1 = ex0;
        l->uL = (float)m->x0 + uAt0 + (l->x0 - ex0) * slope;
        l->uR = (float)m->x0 + uAt0;
        mask |= 1;
    }
    if (ex1 < scrR) {
        want = scrR + WART_PAD_PX * unit;
        r->x0 = ex1;
        r->x1 = want < xMax ? want : xMax;
        r->uL = (float)m->x0 + uAt1;
        r->uR = (float)m->x0 + uAt1 + (r->x1 - ex1) * slope;
        mask |= 2;
    }
    return mask;
}

// A batch vertex's texture coordinates for the flush with the wide texture bound: the flush divides u by wn and v by hn
// (its width / height arguments, else the header's size: 0x564210), so the wide texel (u + x0) of a texW x texH
// texture is passed as (u + x0) * wn / texW.
static float WartBatchU(float uWide, float wn, unsigned texW) { return uWide * wn / (float)texW; }
static float WartBatchV(float v, float hn, unsigned texH) { return v * hn / (float)texH; }

// A sprite (type 2, unrotated, scale > 0) drawn over x0 .. x1 with whole-texel u0 .. u1: the game puts u0 + 0.5 at x0 and
// u1 - 0.5 at x1 (0x564F00). The widened sprite keeps that u(x) exactly, shifted by m->x0 into the wide texture, and is
// extended by k (left) / k2 (right) whole texels until it passes each screen edge by WART_PAD_PX (or the art ends there).
// 1 = *nx0 / *nx1 / *nu0 / *nu1 set; 0 = nothing to add (the picture reaches both edges); -1 = refused (*why).
static int WartSpritePlan(const WartInfo *m, float x0, float x1, int u0, int u1, float scrL, float scrR, float unit,
                        float *nx0, float *nx1, int *nu0, int *nu1, const char **why)
{
    float s, needL, needR;
    int k = 0, k2 = 0, kMax, k2Max;
    *why = NULL;
    if (!(x1 - x0 > 1.0f) || !(x1 - x0 < 1.0e5f) || !(scrR > scrL) || !(unit > 0.0f && unit < 100.0f)) {
        *why = "implausible numbers";
        return -1;
    }
    if (u0 != 0 || u1 != m->centreW) {
        *why = "not the whole picture";
        return -1;
    }
    s = ((float)u1 - 0.5f - ((float)u0 + 0.5f)) / (x1 - x0);  // texels per canvas unit (511 / 512 for the stock pictures)
    if (!(s > WART_SLOPE_MIN && s < WART_SLOPE_MAX)) {
        *why = "an implausible scale";
        return -1;
    }
    kMax = m->x0 + u0;                 // texels of art left of the picture
    k2Max = m->artW - (m->x0 + u1);    // and right of it
    needL = (x0 - scrL) * s;           // texels between the screen's left edge and the picture
    needR = (scrR - x1) * s;
    if (needL > (float)kMax + WART_SHORT_PX * unit * s || needR > (float)k2Max + WART_SHORT_PX * unit * s) {
        *why = "the art is narrower than this shape";
        return -1;
    }
    if (needL > 0.0f) {
        const float want = needL + WART_PAD_PX * unit * s;
        k = (int)want + ((float)(int)want < want ? 1 : 0);
        if (k > kMax) k = kMax;
    }
    if (needR > 0.0f) {
        const float want = needR + WART_PAD_PX * unit * s;
        k2 = (int)want + ((float)(int)want < want ? 1 : 0);
        if (k2 > k2Max) k2 = k2Max;
    }
    if (!k && !k2) return 0;
    *nu0 = u0 + m->x0 - k;
    *nu1 = u1 + m->x0 + k2;
    *nx0 = x0 - (float)k / s;
    *nx1 = x1 + (float)k2 / s;
    return 1;
}

// The 4:3 clip (REPORT 3.4 point 4): two user clip planes in clip space (a vertex shader is bound, so D3D takes them in
// clip space), keeping clip x inside the 4:3 box of the interface set, [-1 / S, 1 / S] moved by the 2D edge alignment
// dx (views_sim.h VwAlignNdc), plus WART_CLIP_MARGIN_PX on each side. Plane (a, b, c, d) keeps a x + b y + c z + d w >= 0.
static void WartClipPlanes(float s, float dx, int wpx, float p[2][4])
{
    const float m = 2.0f * WART_CLIP_MARGIN_PX / (float)wpx, xl = -1.0f / s + dx - m, xr = 1.0f / s + dx + m;
    p[0][0] = 1.0f, p[0][1] = 0.0f, p[0][2] = 0.0f, p[0][3] = -xl;  // x >= xl w
    p[1][0] = -1.0f, p[1][1] = 0.0f, p[1][2] = 0.0f, p[1][3] = xr;  // x <= xr w
}

// v3.64 WS364: the frames the 4:3 clip runs in. The title / Options / Button Config backdrop (the grid, flush 0x553286)
// is the first thing such a frame draws (decomp OptionsMenuRoot 0x526A50: OptionsDrawPageFrame, then the page, whose
// slide OptionsPageSlide 0x526210 moves by up to a canvas width); so for the rest of a frame (frame = WartFrameEnd's
// count) in which the backdrop got its Wide Art (artFrame, WA363, [Window] WideArtClip = artIni) or its black side
// strips (blackFrame, WS364, [Window] BlackSidesClip = blackIni), what is drawn past the 4:3 box is cut at it. Before the
// first frame end every count is 0: never.
static int WartClipFrameWanted(unsigned frame, int artIni, unsigned artFrame, int blackIni, unsigned blackFrame)
{
    if (!frame) return 0;
    return (artIni && artFrame == frame) || (blackIni && blackFrame == frame);
}

// A cheap fingerprint of a picture's level 0 (16 words spread over it): a cached key is reused only while the bytes
// at the same address still give the same fingerprint (a new bank loaded where an old one was is hashed again).
static unsigned int WartFingerprint(const unsigned char *p, unsigned int n)
{
    unsigned int h = 2166136261u, i, w;
    if (n < 64) return h ^ n;
    for (i = 0; i < 16; ++i) {
        const unsigned int at = (unsigned int)(((unsigned __int64)(n - 4) * i) / 15) & ~3u;
        memcpy(&w, p + at, 4);
        h = (h ^ w) * 16777619u;
    }
    return h ^ n;
}

// ---------------------------------------------------------------- v3.63.1 WF363: from a picture's header to its pixels
// The user (2026-11-29 12:36, v3.63.0): "The Wall Art is not being applied for any of the wide screen aspects." The
// pointer the 2D path holds (the flush's tex, the sprite's +0x18) is a bank's texture HEADER (decomp SgTexHeader,
// model_428170.h): u16 width +0, u16 height +4 (0x42AE20 reads only these), psm +8, dpsm +9, +0x0B, +0x0C an offset
// that is 0 in all 3210 headers of the 791 banks in data\*.bin. v3.63.0 read +0x0C as the offset of a Direct3D part
// (0x42AAC0's reading), found 0 and gave up ("not a plain A8R8G8B8 picture"). 0x42AAC0 does find nothing there: the
// log shows the title / Options / Load Game pictures created at 0x42AD2D (0x42ACD0), never at 0x42AB0B (0x42AAC0).
// The pixels are in the bank's RECORD of the same index (decomp SgTexRecord, sg_42ae40.h: +4 the count of 0x70-byte
// Direct3D parts, +0xC their offset from the record; SgTexD3D: +0x1C the texture, +0x20 w, +0x24 h, +0x28 format,
// +0x30 level sizes, +0x50 level offsets from the part), bound by 0x42ACD0 (record, stage, sel: sel >= count -> part
// 0). The callers take both from one file: 0x524010 (Options) GfxFileGetTexture (file + offsets[i]) / GfxFileGetClut
// (0x42ABD0: file + offsets[n + i]); 0x570490 (Load Game) the same with i = 0; a sprite keeps the record at +0x20 and
// sel at +0x24 (0x563960).
// A bank (NN00NN00): u16 n, u16 n; +0x10 u32 offsets[2n] from the bank; header i at 0x10 + 8n + 0x10 i (right after
// the table, in every bank), record i at offsets[n + i]. A batch has only the header: the bank is found by walking
// back from it (WartBankOf; in all 3210 headers the first match is the header's own bank).
#define WART_BANK_MAXN 512u  // headers in a bank (the data has at most 33)
#define WART_BANK_SPAN (0x10u + 8u * WART_BANK_MAXN + 0x10u * (WART_BANK_MAXN - 1u))  // the farthest a header sits from its bank
#define WART_PARTS_MAX 64u   // Direct3D parts in a record (as the extractor)
#define WART_REC_MAX 0x4000000u  // an offset inside a bank (64 MB)

static unsigned WartRd16(const unsigned char *p) { return (unsigned)p[0] | (unsigned)p[1] << 8; }

static const char *WartWhy(char *why, size_t whyN, const char *fmt, ...)  // the reason, formatted into why; returns why
{
    va_list a;
    va_start(a, fmt);
    vsnprintf(why, whyN, fmt, a);
    va_end(a);
    return why;
}

// The bank holding header hdr (*idx = the header's index, *n = the bank's count), or NULL. Reads only [lo, hdr).
static const unsigned char *WartBankOf(const unsigned char *hdr, const unsigned char *lo, unsigned *idx, unsigned *n)
{
    unsigned d;
    if (!hdr || !lo || lo > hdr) return NULL;
    for (d = 0x18; d <= WART_BANK_SPAN && d <= (unsigned)(hdr - lo); d += 8) {
        const unsigned char *b = hdr - d;
        const unsigned k = WartRd16(b);
        if (!k || k > WART_BANK_MAXN || WartRd16(b + 2) != k || d < 0x10 + 8 * k || (d - 0x10 - 8 * k) % 0x10) continue;
        if ((d - 0x10 - 8 * k) / 0x10 >= k || TpRd32(b + 0x10 + 4 * ((d - 0x10 - 8 * k) / 0x10)) != d) continue;
        *idx = (d - 0x10 - 8 * k) / 0x10;
        *n = k;
        return b;
    }
    return NULL;
}

// The record of header idx of a bank of n (as 0x42ABD0), or NULL (why: the failed check).
static const unsigned char *WartBankRecord(const unsigned char *bank, unsigned idx, unsigned n, char *why, size_t whyN)
{
    const unsigned off = TpRd32(bank + 0x10 + 4 * (n + idx));
    if (off < 0x10 + 0x18 * n || off >= WART_REC_MAX) {  // past the table and the n headers, inside the bank
        WartWhy(why, whyN, "bank record %u of %u: its offset %08X is out of range", idx, n, off);
        return NULL;
    }
    return bank + off;
}

typedef struct {
    const unsigned char *part, *l0;  // the Direct3D part, its level 0
    unsigned w, h, n, sel, count;    // the part's size, level 0's bytes, the part's number, the record's parts
    unsigned fmt;                    // v3.66 WP366: TP_FMT_A8R8G8B8 or TP_FMT_DXT1 / 3 / 5
} WartPart;

// The Direct3D part that is drawn for header hdr through record rec, checked as a plain A8R8G8B8 picture of the
// header's size. sel >= 0: the part asked for (a sprite's +0x24; 0x42ACD0's rule: sel >= count -> part 0); sel < 0:
// not known (a batch): the record's only part, or the part whose texture is `bound` (the texture the game bound).
// NULL = fine (p filled); else the failed check and its value. The caller checks that level 0 is readable.
static const char *WartPartOf(const unsigned char *hdr, const unsigned char *rec, int sel, const void *bound, WartPart *p,
                              char *why, size_t whyN)
{
    const unsigned count = TpRd32(rec + 4), rel = TpRd32(rec + 0xC), hw = WartRd16(hdr), hh = WartRd16(hdr + 4);
    unsigned fmt, off0, i;
    const unsigned char *d;
    memset(p, 0, sizeof *p);
    if (count < 1 || count > WART_PARTS_MAX) return WartWhy(why, whyN, "the record has %u Direct3D parts", count);
    if (!rel || rel >= WART_REC_MAX) return WartWhy(why, whyN, "the record's part offset %08X is out of range", rel);
    if (sel >= 0) p->sel = (unsigned)sel < count ? (unsigned)sel : 0;
    else if (count == 1) p->sel = 0;
    else {
        for (i = 0; i < count; ++i) {
            const void *t;
            memcpy(&t, rec + rel + 0x70 * i + 0x1C, sizeof t);
            if (bound && t == bound) break;
        }
        if (i == count) return WartWhy(why, whyN, "none of the record's %u parts is the bound texture", count);
        p->sel = i;
    }
    p->count = count;
    d = p->part = rec + rel + 0x70 * p->sel;
    p->w = TpRd32(d + 0x20), p->h = TpRd32(d + 0x24), fmt = TpRd32(d + 0x28), p->n = TpRd32(d + 0x30), off0 = TpRd32(d + 0x50);
    p->fmt = fmt;  // v3.66 WP366
    if (WartIsDxt(fmt)) {  // v3.66 WP366: DXT1 / 3 / 5 up to WART_DXT_MAX, level 0 exactly its block bytes
        size_t need, outNeed;
        if (p->w > WART_DXT_MAX || p->h > WART_DXT_MAX || p->w < 4 || p->h < 4)
            return WartWhy(why, whyN, "part %u: DXT %ux%u outside 4 .. 1024: no Wide Art", p->sel, p->w, p->h);
        WartDxtSizes(fmt, p->w, p->h, &need, &outNeed);
        if (hw != p->w || hh != p->h)
            return WartWhy(why, whyN, "part %u of %u is %ux%u, the header %ux%u", p->sel, count, p->w, p->h, hw, hh);
        if ((size_t)p->n != need)
            return WartWhy(why, whyN, "part %u of %u: level 0 is %u bytes, not the %u of %s %ux%u", p->sel, count, p->n,
                           (unsigned)need, TpFmtName(fmt), p->w, p->h);
    } else {
        if (fmt != TP_FMT_A8R8G8B8)
            return WartWhy(why, whyN, "part %u of %u: format %08X, not A8R8G8B8 or DXT1 / 3 / 5", p->sel, count, fmt);
        if (p->w < 8 || p->h < 8 || p->w > 4096 || p->h > 4096)
            return WartWhy(why, whyN, "part %u of %u: size %ux%u out of range", p->sel, count, p->w, p->h);
        if (hw != p->w || hh != p->h)
            return WartWhy(why, whyN, "part %u of %u is %ux%u, the header %ux%u", p->sel, count, p->w, p->h, hw, hh);
        if (p->n != p->w * p->h * 4)
            return WartWhy(why, whyN, "part %u of %u: level 0 is %u bytes, not %ux%ux4", p->sel, count, p->n, p->w, p->h);
    }
    if (!off0 || off0 >= WART_REC_MAX)
        return WartWhy(why, whyN, "part %u of %u: level 0's offset %08X is out of range", p->sel, count, off0);
    {
        const void *t;
        memcpy(&t, d + 0x1C, sizeof t);
        if (!t) return WartWhy(why, whyN, "part %u of %u has no texture yet", p->sel, count);
    }
    p->l0 = d + off0;
    return NULL;
}

#endif
