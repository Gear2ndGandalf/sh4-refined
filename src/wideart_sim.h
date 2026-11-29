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

// A pack file against its manifest entry and the original (level 0 as stored: A8R8G8B8 rows of origW * 4 bytes).
// NULL = usable (t filled), else the reason. The centre must be the original byte for byte, every row: so a file under
// the wrong key, a resized or recompressed file, or another picture of the same size is refused.
static const char *WartCheckArt(const unsigned char *d, size_t n, const WartInfo *m, const unsigned char *orig, size_t origN,
                              unsigned origFmt, unsigned origW, unsigned origH, TpDds *t)
{
    const char *err;
    unsigned r;
    if ((err = WartInfoCheck(m)) != NULL) return err;
    if (origFmt != TP_FMT_A8R8G8B8) return "the original is not A8R8G8B8";
    if (origW != (unsigned)m->origW || origH != (unsigned)m->origH) return "the original's size is not the manifest's";
    if (!orig || origN < (size_t)origW * origH * 4) return "the original's level 0 is short";
    if ((err = TpDdsParse(d, n, t)) != NULL) return err;
    if (t->fmt != TP_FMT_A8R8G8B8) return "the file is not A8R8G8B8";
    if (t->w != (unsigned)m->artW || t->h != origH) return "the file's size is not art_w x orig_h";
    for (r = 0; r < origH; ++r)
        if (memcmp(d + t->off[0] + (size_t)r * t->rowBytes[0] + (size_t)m->x0 * 4, orig + (size_t)r * origW * 4,
                   (size_t)origW * 4))
            return "its centre is not the original picture (wrong key, or the file was changed)";
    return NULL;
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

#endif
