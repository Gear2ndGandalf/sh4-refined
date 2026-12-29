// v3.78 GR378: the five graph styles of the Chances pages (staging\v378\PLAN_RANDOMIZER_378.md section 6) as pure geometry.
// No Windows, no game memory, no drawing: GrBuild turns a list of values into coloured triangles and small text labels inside
// a rectangle; a later unit draws them (untextured triangles as hudbars.inc HbQuad / perfhud.inc, text as perfhud_sim.h's
// 5 x 7 font). test\graph_sim_test.c checks it; test\graph_dump.c + tools\render_graph.py turn it into pictures.
//
// Units: the rectangle and every output coordinate are pixels of ONE coordinate space the caller chooses (the game's 512 x
// 448 menu canvas, or the back buffer). A value is a PERCENT (0 .. 100: a chance per kill, or a share of its list); "1 in N"
// is 100 / value. Triangles are clockwise on a y-down screen (each quad = 2 triangles), every vertex inside the rectangle.
// The first triangle pair is the dark panel (the only alpha below 255); the rest is opaque.
// Text: perfhud_sim.h's font, upper case only (a lower case letter draws as its capital). A glyph is 5 x 7 font pixels, the
// advance 6, a line pitch 9; scale u = the font pixel in coordinate units (1, 2 or 3). Characters of that font: 0-9 A-Z . % /
// : - > and space. Missing for the item / enemy names and the page: ' (Richard's Revolver) and ( ) , + < = * # ?  (see
// NOTES_S2A.md); a missing glyph draws as an empty cell, so a name keeps its width.
#ifndef GRAPH_SIM_H
#define GRAPH_SIM_H
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "perfhud_sim.h"

#define GR_BARS 0
#define GR_PIE 1
#define GR_STRIP 2
#define GR_TILES 3
#define GR_ODDS 4
#define GR_STYLES 5          // the styles the Graph rows offer
#define GR_TABLE 5           // v3.80 G3: the preset overview (LAYOUT_380 section 4); NOT a Graph row value, so GR_STYLES stays 5
#define GR_TABLE_LINES 12    // its lines (v3.85 PS: was 8; twelve fit only at single size)

#define GR_MAX_IN 64         // entries
#define GR_GROUPS 6          // group ids 0 .. 5
#define GR_MAX_ROWS 26       // the matrix (Tiles): rows x columns
#define GR_MAX_COLS 39     // v3.105.0 EILEEN WPN: was 34
#define GR_MAX_TRI 2304      // v3.105.0 EILEEN WPN: was 2048. Worst case: 26 x 39 tiles = 1014 quads = 2028 triangles + the panel, frames, markers (about 30)
#define GR_MAX_LABEL 40      // worst case: the matrix's 26 row names + title + picked line + legend (about 6)
#define GR_LABEL_CHARS 70    // a label's text (v3.84 RM item 10: was 47; Enemy Drops' title "Tough Sniffer  C 23.854 U 1.042 ..." is up to 59; the box holds about 71; text[71])
#define GR_DIM 1             // cannot appear now: drawn at a third of the brightness
#define GR_HAND 2            // set by hand: a dot over its bar (v3.81 G3: and a bright outline round it, Bars)
#define GR_SECTS 4           // v3.81 G3: Bars' section headers
#define GR_ODDS_LINES 8      // entry lines of the Odds list around the picked one (the rest line comes on top)
#define GR_PI 3.14159265358979f
// a bounded printf: cuts instead of calling the invalid-parameter handler (names come from outside)
#define GrPrintf(dst, n, ...) _snprintf_s((dst), (size_t)(n), _TRUNCATE, __VA_ARGS__)

typedef struct {
    double v;                // percent, >= 0 (NaN / negative / inf = 0 / 0 / 1e12)
    int group;               // 0 .. 5 (out of range = 0)
    unsigned flags;          // GR_DIM | GR_HAND
    const char *name;        // may be NULL
} GrEntry;

typedef struct {
    int style;               // GR_BARS .. GR_ODDS
    int n;                   // entries, 0 .. 64 (more = cut to 64)
    GrEntry e[GR_MAX_IN];    // matrix mode: the COLUMNS' group / name / flags (e[c] for column c)
    int sel;                 // the picked entry, -1 none (out of range = none)
    double rest;             // the "no drop" part (percent; 0 = none): Pie / Strip draw it dark grey, Odds lists it
    const char *restName;    // NULL = "NO DROP"
    const char *title;       // NULL = none
    const char *groupName[GR_GROUPS];  // NULL = that group has no legend entry
    int legLast;                       // v3.103.0 CH: this group + 1 is named last in the legend (0 = the groups in their order)
    // v3.80 G3, GR_TABLE only: n lines (name = the line name, group = its marker colour, GR_HAND = it changes, GR_DIM = it stays);
    // cellA = the NOW text, cellB = the text after the change (NULL = one cell); head = the two column names. Cells: 9 characters.
    const char *cellA[GR_MAX_IN], *cellB[GR_MAX_IN], *head[2];
    // v3.81 G3, GR_BARS only: nSect (0 .. GR_SECTS) section headers under the floor: sect[k] starts at entry sectAt[k] (ascending) and runs to
    // the next one; a thin divider marks each start after the first
    const char *sect[GR_SECTS];
    int sectAt[GR_SECTS], nSect;
    int rev;                 // the caller's revision of those texts: they are pointers, and GraphSet (graph.inc) rebuilds only when the input differs byte for byte
    int pair;                // v3.83 DS (R3), GR_PIE only: 1 = a second, drops-only pie beside the first (GrPie2; Item Rarity, Enemy Drops)
    int pal;                 // v3.85 COL: GR_PAL_STD (0, every other page) or GR_PAL_RARITY: the five rarity colours + a darker No Drop (Item Rarity, Enemy Drops, Fine Tune)
    float x, y, w, h;        // the rectangle (pixels)
    int scale;               // the text's font pixel size: 1, 2 or 3
    // Tiles in matrix mode (rows > 0 and cols > 0): rows x cols percents; selRow / selCol the picked cell (-1 none)
    int rows, cols, selRow, selCol;
    const char *rowName[GR_MAX_ROWS];
    double m[GR_MAX_ROWS][GR_MAX_COLS];
} GrIn;

typedef struct { float x[3], y[3]; unsigned c; short ent; } GrTri;   // ent: the entry it belongs to (n = the rest), -1 = decoration
typedef struct { char text[GR_LABEL_CHARS + 1]; float x, y; int scale; unsigned c; } GrLabel;  // (x, y) = the top-left
// where an entry sits (hit tests, the tests): bars / strip / tiles a rectangle; pie its angles (radians, 0 = 12 o'clock,
// clockwise) and a rectangle round the slice
typedef struct { float x0, y0, x1, y1; float a0, a1; } GrEnt;

typedef struct {
    GrTri *tri; int triCap, nTri;      // the caller's arrays and their caps; nTri = written
    GrLabel *lab; int labCap, nLab;
    int overflow;                      // 1 = something over a cap was dropped
    int empty;                         // 1 = nothing to show (the "NOTHING TO SHOW" label)
    GrEnt ent[GR_MAX_IN + 1];          // [n] = the rest
    int nEnt;
    double gsum[GR_GROUPS];            // the group totals (percent)
    double total;                      // sum of the values + rest
    float px0, py0, px1, py1;          // the plot area the style used
    float barH;                        // Bars: the height of the tallest bar
    int cols, rowsShown;               // Tiles: the grid
    // v3.83 DS (R3), the pie pair (pair = 1 only when both pies were drawn): ent = the first pie (with the rest) as always, ent2 the
    // second (drops only, ent2[n] unused); pieR / pieCx / pieCy / pieCapY the layout (GrPie2Layout), legX the legend's left edge
    int pair, pieCap;
    GrEnt ent2[GR_MAX_IN + 1];
    float pieR, pieCx[2], pieCy, pieCapY, legX;
} GrOut;

// ---------------------------------------------------------------- colours (0xAARRGGBB)
#define GR_PANEL  0xD0101018u        // the panel (the only alpha under 255)
#define GR_TRACK  0xFF1C1C26u        // an empty tile / the bar floor
#define GR_REST   0xFF4A4A58u        // the "no drop" part
#define GR_TEXT   0xFFE8E4DCu
#define GR_TEXT2  0xFFA8A8B8u        // the unpicked Odds lines
#define GR_TEXTD  0xFF686878u        // dim entries' text
#define GR_PICK   0xFFFFFFFFu
#define GR_HOLD   0xFFFFF0A0u        // the hand-set dot, the matrix cell frame
#define GR_ROWFR  0xFFB8B8D0u        // the matrix row frame
// per group: orange, sky blue, pink, green, yellow, lavender (an Okabe-Ito like set: apart for the common colour blindnesses)
static const unsigned kGrGroup[GR_GROUPS] = { 0xFFF0A030u, 0xFF4CB4F0u, 0xFFE06AAEu, 0xFF74C858u, 0xFFF0E050u, 0xFFA890F0u };
// v3.85 COL (the user's words): Common white, Uncommon green, Rare blue, Legendary yellow, Mythic purple; group 3 (Weapons, the by-share class,
// not a rarity) light pink. Rare is the dark blue and Mythic the light lilac so protan / deutan eyes still part them (lightness, not hue). Used
// only when GrIn.pal = GR_PAL_RARITY; kGrGroup above stays every other page's palette.
#define GR_PAL_STD 0
#define GR_PAL_RARITY 1
#define GR_REST_RARITY 0xFF34343Eu   // No Drop on the rarity pages: darker than GR_REST (0xFF4A4A58) so white Common reads beside it
static const unsigned kGrRarity[GR_GROUPS] = { 0xFFF4F4F4u, 0xFF3CBE50u, 0xFF2F6AEEu, 0xFFFF9AA8u, 0xFFFFD52Au, 0xFFC98CFFu };

// v3.86 LT: a graph colour (0xAARRGGBB, 255 = full) as the game's text colour (0x556A90: 0x00BBGGRR, 0x80 = full, so each channel
// halved). v3.85 handed the word colours over as 0xRRGGBB: Rare read orange, Legendary light blue
static unsigned GrTextBgr(unsigned c)
{
    return (c >> 1 & 0x7Fu) << 16 | (c >> 9 & 0x7Fu) << 8 | (c >> 17 & 0x7Fu);
}
static unsigned GrScale(unsigned c, float f)   // brightness x f (alpha kept 255)
{
    int r = (int)((float)(c >> 16 & 255u) * f + 0.5f), g = (int)((float)(c >> 8 & 255u) * f + 0.5f), b = (int)((float)(c & 255u) * f + 0.5f);
    r = r > 255 ? 255 : r < 0 ? 0 : r, g = g > 255 ? 255 : g < 0 ? 0 : g, b = b > 255 ? 255 : b < 0 ? 0 : b;
    return 0xFF000000u | (unsigned)r << 16 | (unsigned)g << 8 | (unsigned)b;
}
static unsigned GrMix(unsigned a, unsigned b, float t)   // a -> b
{
    int k, o[3];
    for (k = 0; k < 3; ++k) {
        const float p = (float)(a >> (16 - 8 * k) & 255u), q = (float)(b >> (16 - 8 * k) & 255u);
        o[k] = (int)(p + (q - p) * t + 0.5f);
    }
    return 0xFF000000u | (unsigned)o[0] << 16 | (unsigned)o[1] << 8 | (unsigned)o[2];
}
static unsigned GrGroupRgb(int g) { return kGrGroup[g < 0 || g >= GR_GROUPS ? 0 : g]; }
static unsigned GrPalRgb(const GrIn *in, int g)   // v3.85 COL: the group's colour under the page's palette
{
    return in && in->pal == GR_PAL_RARITY ? kGrRarity[g < 0 || g >= GR_GROUPS ? 0 : g] : GrGroupRgb(g);
}
static unsigned GrRestRgb(const GrIn *in) { return in && in->pal == GR_PAL_RARITY ? GR_REST_RARITY : GR_REST; }   // the No Drop part (not the floor / divider lines)

// ---------------------------------------------------------------- the format helpers
// "11.45 %", "0.5 %", "0.013 %", "12 %", "100 %": 2 decimals from 0.1, 3 under 0.1, 4 under 0.001; trailing zeros dropped;
// under 0.00005 or not a number: "0 %"
static void GrFormatPct(double v, char *out, int n)
{
    char b[40];
    int len, dec;
    if (n < 1) return;
    if (!(v > 0.00005)) v = 0.0;
    if (v > 1e9) v = 1e9;
    dec = v >= 0.1 ? 2 : v >= 0.001 ? 3 : 4;
    GrPrintf(b, sizeof b, "%.*f", dec, v);
    len = (int)strlen(b);
    if (strchr(b, '.')) {
        while (len > 0 && b[len - 1] == '0') b[--len] = 0;
        if (len > 0 && b[len - 1] == '.') b[--len] = 0;
    }
    GrPrintf(out, (size_t)n, "%s %%", b);
}
// "1 in 8", "1 in 8000", "never" (0, NaN, negative, or more than 1 in 99 999 999)
static void GrFormatOdds(double pct, char *out, int n)
{
    double d;
    if (n < 1) return;
    if (!(pct > 0.0) || !(100.0 / pct < 99999999.5)) {
        GrPrintf(out, (size_t)n, "never");
        return;
    }
    d = 100.0 / pct;
    GrPrintf(out, (size_t)n, "1 in %.0f", d < 1.0 ? 1.0 : d);
}

// ---------------------------------------------------------------- the writer
typedef struct {
    GrOut *o;
    float x0, y0, x1, y1;    // the rectangle
    int u;
} GrCtx;

static float GrClampF(float v, float lo, float hi) { return !(v == v) ? lo : v < lo ? lo : v > hi ? hi : v; }
static void GrTriAdd(GrCtx *c, float ax, float ay, float bx, float by, float cx, float cy, unsigned col, int ent)
{
    GrOut *o = c->o;
    GrTri *t;
    if (o->nTri >= o->triCap) {
        o->overflow = 1;
        return;
    }
    t = &o->tri[o->nTri++];
    t->x[0] = GrClampF(ax, c->x0, c->x1), t->y[0] = GrClampF(ay, c->y0, c->y1);
    t->x[1] = GrClampF(bx, c->x0, c->x1), t->y[1] = GrClampF(by, c->y0, c->y1);
    t->x[2] = GrClampF(cx, c->x0, c->x1), t->y[2] = GrClampF(cy, c->y0, c->y1);
    t->c = col;
    t->ent = (short)ent;
}
static void GrQuad(GrCtx *c, float x0, float y0, float x1, float y1, unsigned col, int ent)
{
    x0 = GrClampF(x0, c->x0, c->x1), x1 = GrClampF(x1, c->x0, c->x1);
    y0 = GrClampF(y0, c->y0, c->y1), y1 = GrClampF(y1, c->y0, c->y1);
    if (!(x1 > x0) || !(y1 > y0)) return;
    if (c->o->nTri + 2 > c->o->triCap) {
        c->o->overflow = 1;
        return;
    }
    GrTriAdd(c, x0, y0, x1, y0, x1, y1, col, ent);
    GrTriAdd(c, x0, y0, x1, y1, x0, y1, col, ent);
}
static void GrFrame(GrCtx *c, float x0, float y0, float x1, float y1, float t, unsigned col)  // a frame inside (x0..x1, y0..y1)
{
    GrQuad(c, x0, y0, x1, y0 + t, col, -1);
    GrQuad(c, x0, y1 - t, x1, y1, col, -1);
    GrQuad(c, x0, y0 + t, x0 + t, y1 - t, col, -1);
    GrQuad(c, x1 - t, y0 + t, x1, y1 - t, col, -1);
}
// the most characters that fit maxW pixels (n * 6u - u <= maxW)
static int GrCharsFor(int u, float maxW) { return maxW < (float)(5 * u) ? 0 : (int)((maxW + (float)u) / (float)(PERF_ADV * u)); }
// src cut to at most maxChars (and 47): "NAME.." when it was longer; returns the length
static int GrFit(char *dst, const char *src, int maxChars)
{
    int len = src ? (int)strlen(src) : 0, k;
    if (maxChars > GR_LABEL_CHARS) maxChars = GR_LABEL_CHARS;
    if (maxChars < 1) {
        dst[0] = 0;
        return 0;
    }
    if (len <= maxChars) {
        memcpy(dst, src ? src : "", (size_t)len);
        dst[len] = 0;
        return len;
    }
    k = maxChars >= 4 ? maxChars - 2 : maxChars;
    memcpy(dst, src, (size_t)k);
    while (k > 1 && dst[k - 1] == ' ') --k;
    if (maxChars >= 4) dst[k++] = '.', dst[k++] = '.';
    dst[k] = 0;
    return k;
}
// a label at (x, y) = its top-left, at most maxW wide (<= 0: to the rectangle's edge), kept inside the rectangle
static void GrText(GrCtx *c, const char *s, float x, float y, unsigned col, float maxW)
{
    GrOut *o = c->o;
    const int u = c->u;
    float room;
    int n;
    GrLabel *l;
    if (!s || !s[0]) return;
    x = GrClampF(x, c->x0, c->x1), y = GrClampF(y, c->y0, c->y1 - (float)(7 * u));
    room = c->x1 - x;
    if (maxW > 0.0f && maxW < room) room = maxW;
    n = GrCharsFor(u, room);
    if (n < 1) return;
    if (o->nLab >= o->labCap) {
        o->overflow = 1;
        return;
    }
    l = &o->lab[o->nLab++];
    GrFit(l->text, s, n);
    l->x = x, l->y = y, l->scale = u, l->c = col;
}
static float GrTextW(const char *s, int u) { return s && *s ? (float)((int)strlen(s) * PERF_ADV * u - u) : 0.0f; }
// v3.85 COL: Enemy Drops' title "<Enemy>  C 11.45 U 0.5 R 0.05 L 0 M 0" under the rarity palette: the five letters C U R L M take their
// rarity's colour (the rest GR_TEXT), each piece its own label on the title's character grid. 1 = drawn; 0 = not that title (or no label
// room for the 11 pieces): the caller draws the one label as before.
static int GrRarityTitle(GrCtx *c, const GrIn *in, const char *t, float x, float y, float maxW)
{
    static const char kLet[5] = { 'C', 'U', 'R', 'L', 'M' };
    static const int kGrp[5] = { 0, 1, 2, 4, 5 };   // the rarity groups (3 = Weapons)
    int at[5], k, len, from = 0, prev;
    const int u = c->u;
    if (!in || in->pal != GR_PAL_RARITY || !t) return 0;
    len = (int)strlen(t);
    for (k = 0; k < 5; ++k) {
        int i;
        for (i = from; i + 2 < len; ++i)
            if (t[i] == ' ' && t[i + 1] == kLet[k] && t[i + 2] == ' ') break;
        if (i + 2 >= len) return 0;
        at[k] = i + 1, from = i + 3;
    }
    if (c->o->nLab + 11 > c->o->labCap) return 0;
    for (prev = 0, k = 0; k <= 5; ++k) {
        char seg[GR_LABEL_CHARS + 2];
        const int end = k < 5 ? at[k] : len;
        if (end > prev) {   // the plain run before the letter (the last: after M)
            const int n = end - prev > GR_LABEL_CHARS ? GR_LABEL_CHARS : end - prev;
            memcpy(seg, t + prev, (size_t)n), seg[n] = 0;
            GrText(c, seg, x + (float)(prev * PERF_ADV * u), y, GR_TEXT, maxW - (float)(prev * PERF_ADV * u));
        }
        if (k < 5) {
            seg[0] = t[at[k]], seg[1] = 0;
            GrText(c, seg, x + (float)(at[k] * PERF_ADV * u), y, kGrRarity[kGrp[k]], maxW - (float)(at[k] * PERF_ADV * u));
            prev = at[k] + 1;
        }
    }
    return 1;
}

// ---------------------------------------------------------------- the pieces the styles share
typedef struct { char t[GR_LABEL_CHARS + 1]; unsigned c; } GrItem;
// one legend item per group that has entries and a name, then the rest; showTotals: "COMMON 11.45 %"
static int GrItems(const GrIn *in, const double *gs, const int *gcount, int showTotals, double rest, GrItem *it)
{
    int n = 0, g, j;
    const int last = in->legLast > 0 && in->legLast <= GR_GROUPS ? in->legLast - 1 : -1;  // v3.103.0 CH
    char p[32];
    for (j = 0; j < GR_GROUPS; ++j) {
        g = last < 0 || j < last ? j : j == GR_GROUPS - 1 ? last : j + 1;
        if (!gcount[g] || !in->groupName[g]) continue;
        if (showTotals) {
            GrFormatPct(gs[g], p, sizeof p);
            GrPrintf(it[n].t, sizeof it[n].t, "%s %s", in->groupName[g], p);
        } else {
            GrFit(it[n].t, in->groupName[g], GR_LABEL_CHARS);
        }
        it[n++].c = GrPalRgb(in, g);
    }
    if (rest > 0.0) {
        const char *nm = in->restName ? in->restName : "NO DROP";
        if (showTotals) {
            GrFormatPct(rest, p, sizeof p);
            GrPrintf(it[n].t, sizeof it[n].t, "%s %s", nm, p);
        } else {
            GrFit(it[n].t, nm, GR_LABEL_CHARS);
        }
        it[n++].c = GrRestRgb(in);
    }
    return n;
}
// the items in rows (swatch, text, 4u gap), wrapping at maxW; returns the height used
static float GrLegendRow(GrCtx *c, const GrItem *it, int n, float x, float y, float maxW)
{
    const int u = c->u;
    float cx = x, cy = y;
    int i;
    for (i = 0; i < n; ++i) {
        const float w = (float)(6 * u) + GrTextW(it[i].t, u);
        if (cx > x && cx + w > x + maxW) cx = x, cy += (float)(PERF_LINE_H * u);
        GrQuad(c, cx, cy, cx + (float)(5 * u), cy + (float)(7 * u), it[i].c, -1);
        GrText(c, it[i].t, cx + (float)(7 * u), cy, GR_TEXT, x + maxW - cx - (float)(7 * u));
        cx += w + (float)(5 * u);
    }
    return n ? cy + (float)(PERF_LINE_H * u) - y : 0.0f;
}
// the picked entry's line: "NAME  3.82 %  1 IN 26", at most maxChars characters: the NAME is cut first (with ".."), the numbers stay.
// name2 (matrix: the column) is joined as "NAME / NAME2", cut first
static void GrPickedLine(char *dst, int n, const char *name, const char *name2, double v, int maxChars)
{
    char p[32], q[32], tail[72], head[GR_LABEL_CHARS + 1], h2[GR_LABEL_CHARS + 1];
    int avail, l1;
    GrFormatPct(v, p, sizeof p);
    GrFormatOdds(v, q, sizeof q);
    GrPrintf(tail, sizeof tail, "  %s  %s", p, q);
    if (maxChars > GR_LABEL_CHARS) maxChars = GR_LABEL_CHARS;
    avail = maxChars - (int)strlen(tail);
    if (avail < 4) {   // no room for the odds: the percent alone, else the name alone
        GrPrintf(tail, sizeof tail, "  %s", p);
        avail = maxChars - (int)strlen(tail);
        if (avail < 4) tail[0] = 0, avail = maxChars;
    }
    if (avail < 1) avail = 1;
    GrFit(head, name && name[0] ? name : "-", avail);
    if (name2) {
        l1 = (int)strlen(head);
        GrFit(h2, name && name[0] ? name : "-", avail > 13 ? avail / 2 : avail);
        l1 = (int)strlen(h2);
        GrFit(head, name2[0] ? name2 : "-", avail - l1 - 3 > 3 ? avail - l1 - 3 : 3);
        GrPrintf(dst, (size_t)n, "%s / %s%s", h2, head, tail);
        return;
    }
    GrPrintf(dst, (size_t)n, "%s%s", head, tail);
}
// the brightness of an entry's colour: dim = a third, the picked one lifted toward white
static unsigned GrEntryRgb(unsigned base, unsigned flags, int picked)
{
    if (picked) return GrMix(base, GR_PICK, 0.45f);
    return (flags & GR_DIM) ? GrScale(base, 0.33f) : base;
}
static double GrSane(double v) { return !(v > 0.0) ? 0.0 : v > 1e12 ? 1e12 : v; }

// ---------------------------------------------------------------- the styles
typedef struct {
    int n, sel, u;
    double v[GR_MAX_IN];
    int grp[GR_MAX_IN];
    int par[GR_MAX_IN];       // the entry's rank inside its group (alternate shading keeps neighbours of one group apart)
    int gcount[GR_GROUPS];
    double sum, rest, vmax;
} GrWork;

static void GrBars(GrCtx *c, const GrIn *in, const GrWork *w, float px0, float py0, float px1, float py1)
{
    GrOut *o = c->o;
    const int u = w->u;
    const int nSect = in->nSect < 0 ? 0 : in->nSect > GR_SECTS ? GR_SECTS : in->nSect;
    const float dotRow = (float)(5 * u), markRow = (float)(6 * u) + (nSect ? (float)(8 * u) : 0.0f);   // v3.81 G3: + the header row
    const float base = py1 - markRow, hmax = base - (py0 + dotRow);
    const float slot = (px1 - px0) / (float)w->n, gap = slot >= 4.0f ? 1.0f : 0.0f;
    int i;
    if (!(hmax > 4.0f)) return;
    o->barH = hmax;
    GrQuad(c, px0, base, px1, base + 1.0f, GR_REST, -1);   // the floor line
    for (i = 0; i < w->n; ++i) {
        const float x0 = px0 + slot * (float)i + gap * 0.5f, x1 = px0 + slot * (float)(i + 1) - gap * 0.5f;
        float h = (float)(w->v[i] / w->vmax) * hmax;
        const int pk = i == w->sel;
        const unsigned col = GrEntryRgb(GrPalRgb(in, w->grp[i]), in->e[i].flags, pk);
        o->ent[i].x0 = x0, o->ent[i].x1 = x1, o->ent[i].y0 = o->ent[i].y1 = base;
        if (w->v[i] > 0.0 && h < 2.0f) h = 2.0f;   // a non-zero bar is always seen
        if (h > 0.0f) {
            GrQuad(c, x0, base - h, x1, base, col, i);
            o->ent[i].y0 = base - h;
        } else {
            GrQuad(c, x0, base - 1.0f, x1, base, GrScale(GrPalRgb(in, w->grp[i]), 0.33f), -1);   // a zero: its slot is marked
        }
        if (in->e[i].flags & GR_HAND) {
            const float mx = 0.5f * (x0 + x1), t = h > 0.0f ? base - h : base;
            GrQuad(c, mx - 1.5f, t - 4.0f, mx + 1.5f, t - 1.0f, GR_HOLD, -1);
            {   // v3.81 G3: a bright outline round the bar (at least 3 high: a zero bar's slot too)
                const float yt = base - (h > 3.0f ? h : 3.0f) - 1.0f, yb = base + 1.0f;
                GrQuad(c, x0 - 1.0f, yt, x1 + 1.0f, yt + 1.0f, GR_HOLD, -1);
                GrQuad(c, x0 - 1.0f, yb - 1.0f, x1 + 1.0f, yb, GR_HOLD, -1);
                GrQuad(c, x0 - 1.0f, yt, x0, yb, GR_HOLD, -1);
                GrQuad(c, x1, yt, x1 + 1.0f, yb, GR_HOLD, -1);
            }
        }
        if (pk) {   // the marker: a triangle under the bar's foot
            const float mx = 0.5f * (x0 + x1), hh = (float)(4 * u);
            GrTriAdd(c, mx, base + 2.0f, mx + hh, base + 2.0f + hh, mx - hh, base + 2.0f + hh, GR_PICK, -1);
        }
    }
    for (i = 0; i < nSect; ++i) {   // v3.81 G3: the section headers (HEAL / AMMO / ..) in the row under the floor, a divider where one starts
        const int a = in->sectAt[i] < 0 ? 0 : in->sectAt[i] > w->n ? w->n : in->sectAt[i];
        const int b = i + 1 < nSect ? (in->sectAt[i + 1] > w->n ? w->n : in->sectAt[i + 1]) : w->n;
        const float xa = px0 + slot * (float)a, xb = px0 + slot * (float)b, ty = py1 - (float)(7 * u);
        if (a > 0) GrQuad(c, xa, base + 1.0f, xa + 1.0f, py1, GR_REST, -1);
        if (b > a && in->sect[i]) GrText(c, in->sect[i], xa + 2.0f, ty, GR_TEXT2, xb - xa - 3.0f);
    }
}

static void GrPie(GrCtx *c, const GrIn *in, const GrWork *w, const double *gs, float px0, float py0, float px1, float py1)
{
    GrOut *o = c->o;
    const int u = w->u;
    const float pull = 4.0f, step = 2.0f * GR_PI / 96.0f;
    GrItem it[GR_GROUPS + 1];
    int ni, i, k;
    float lw = 0.0f, R, cx, cy, a = 0.0f;
    int below;
    const double total = w->sum + w->rest;
    ni = GrItems(in, gs, w->gcount, 1, w->rest, it);
    for (i = 0; i < ni; ++i) {
        const float tw = (float)(7 * u) + GrTextW(it[i].t, u);
        if (tw > lw) lw = tw;
    }
    if (lw > 0.55f * (px1 - px0)) lw = 0.55f * (px1 - px0);
    below = (px1 - px0 - lw - (float)(4 * u)) < 0.7f * (py1 - py0);   // a narrow rectangle: the legend goes under the pie
    if (below) {
        lw = px1 - px0;
        py1 -= (float)(ni * 10 * u + 2 * u);
        R = 0.5f * (py1 - py0);
        if (0.5f * (px1 - px0) < R) R = 0.5f * (px1 - px0);
    } else {
        R = 0.5f * (py1 - py0);
        if (0.5f * (px1 - px0 - lw - (float)(4 * u)) < R) R = 0.5f * (px1 - px0 - lw - (float)(4 * u));
    }
    R -= pull + 6.0f;   // room for the pulled-out slice and the pointer
    cx = below ? 0.5f * (px0 + px1) : px0 + R + pull + 6.0f, cy = 0.5f * (py0 + py1);
    if (R >= 6.0f) {
        for (k = 0; k <= w->n; ++k) {   // k == n: the rest
            const double val = k < w->n ? w->v[k] : w->rest;
            const float span = (float)(val / total) * 2.0f * GR_PI;
            int segs, s;
            float mid, ox = 0.0f, oy = 0.0f;
            unsigned col;
            const int pk = k == w->sel && k < w->n;
            if (k < w->n) o->ent[k].a0 = a, o->ent[k].a1 = a + span;
            else o->ent[w->n].a0 = a, o->ent[w->n].a1 = a + span;
            if (!(val > 0.0) || !(span > 0.0f)) continue;
            col = k >= w->n ? GrRestRgb(in) : GrEntryRgb(GrScale(GrPalRgb(in, w->grp[k]), (w->par[k] & 1) ? 0.82f : 1.0f), in->e[k].flags, pk);
            mid = a + 0.5f * span;
            if (pk) ox = pull * sinf(mid), oy = -pull * cosf(mid);
            segs = (int)ceilf(span / step);
            if (segs < 1) segs = 1;
            for (s = 0; s < segs; ++s) {
                const float b0 = a + span * (float)s / (float)segs, b1 = a + span * (float)(s + 1) / (float)segs;
                GrTriAdd(c, cx + ox, cy + oy, cx + ox + R * sinf(b0), cy + oy - R * cosf(b0), cx + ox + R * sinf(b1), cy + oy - R * cosf(b1), col, k);
            }
            o->ent[k].x0 = cx + ox - R, o->ent[k].y0 = cy + oy - R, o->ent[k].x1 = cx + ox + R, o->ent[k].y1 = cy + oy + R;
            if (pk) {   // a pointer outside the slice (a thin slice is hard to find): tip toward the centre
                const float dx = sinf(mid), dy = -cosf(mid), tx = cx + ox + (R + 1.0f) * dx, ty = cy + oy + (R + 1.0f) * dy;
                const float bx = cx + ox + (R + 7.0f) * dx, by = cy + oy + (R + 7.0f) * dy, px = -dy * 3.0f, py = dx * 3.0f;
                const float cr = (bx + px - tx) * (by - py - ty) - (by + py - ty) * (bx - px - tx);
                if (cr >= 0.0f) GrTriAdd(c, tx, ty, bx + px, by + py, bx - px, by - py, GR_PICK, -1);
                else GrTriAdd(c, tx, ty, bx - px, by - py, bx + px, by + py, GR_PICK, -1);
            }
            a += span;
        }
    }
    {   // the legend: one line per group, beside the pie
        const float lx = below ? px1 - lw : GrClampF(cx + R + pull + 6.0f + (float)(12 * u), px0, px1 - lw), ly = below ? py1 + (float)(2 * u) : cy - (float)(ni * 5 * u) + (float)(u);
        for (i = 0; i < ni; ++i) {
            const float y = ly + (float)(i * 10 * u);
            GrQuad(c, lx, y, lx + (float)(5 * u), y + (float)(7 * u), it[i].c, -1);
            GrText(c, it[i].t, lx + (float)(7 * u), y, GR_TEXT, lw - (float)(7 * u));
        }
    }
}

// ---------------------------------------------------------------- v3.83 DS (R3): the drops-only second pie (Item Rarity, Enemy Drops)
// Pie 1 = what GrPie shows (the entries + the rest, grey); pie 2 = the same entries without the rest, rescaled to the whole circle, so
// the split between the items reads when the rest (No Drop) is 75 % or more. Side by side in the same rectangle, one shared legend at
// the right (GrPie's text: the group totals with the rest), a caption under each pie when a text row still leaves R >= GR_PIE2_CAPMIN.
// No room for two (R < GR_PIE2_RMIN, the legend taller than the plot) or nothing for pie 2 (every value 0): GrPie, the one pie, as
// before. (GrBuild already shows "NO DROP 100 %" as text when every value is 0, so pie 2 is never an empty ring: it is absent.)
#define GR_PIE_MARGIN 10.0f    // round each pie: the pulled-out slice (4) + the pointer (6), as GrPie's R -= pull + 6
#define GR_PIE_REACH 11.5f     // the farthest any of a pie's triangles gets from its centre (pull 4 + the pointer's base at R + 7, half 3 wide)
#define GR_PIE2_RMIN 20.0f     // a smaller pair: the one pie instead
#define GR_PIE2_CAPMIN 40.0f   // the captions cost a text row: shown only when R stays >= this (v3.84 RM: 50 -> 40 so Fine Tune's smaller pair (R about 41) keeps them)
#define GR_PIE2_CAP1 "OVERVIEW"    // under pie 1 (the rest included)
#define GR_PIE2_CAP2 "ZOOMED VIEW"  // under pie 2
typedef struct { float R, cx[2], cy, capY, lx, ly, lw; int caption, ok; } GrPie2L;
// the pair's layout in the plot area (px0..px1, py0..py1); lw = the legend's widest line, ni its lines (10u each)
static GrPie2L GrPie2Layout(float px0, float py0, float px1, float py1, int u, float lw, int ni)
{
    GrPie2L L;
    const float W = px1 - px0, H = py1 - py0, M = GR_PIE_MARGIN, gap = (float)(6 * u), lgap = (float)(12 * u), capH = (float)(9 * u);
    const float legH = (float)(ni * 10 * u);
    float Rw, Rc, Rn, R, blockH, top;
    memset(&L, 0, sizeof L);
    if (!(W > 0.0f) || !(H > 0.0f) || u < 1 || ni < 0) return L;
    if (!(lw >= 0.0f)) lw = 0.0f;
    if (lw > 0.40f * W) lw = 0.40f * W;   // a long legend line is cut (GrText) rather than the pies shrunk
    if (legH > H) return L;
    Rw = 0.25f * (W - lw - lgap - gap) - M;
    Rc = 0.5f * (H - capH) - M, Rn = 0.5f * H - M;
    R = Rc < Rw ? Rc : Rw, L.caption = 1;
    if (!(R >= GR_PIE2_CAPMIN)) R = Rn < Rw ? Rn : Rw, L.caption = 0;
    if (!(R >= GR_PIE2_RMIN)) return L;
    blockH = 2.0f * (R + M) + (L.caption ? capH : 0.0f);
    top = py0 + 0.5f * (H - blockH);
    L.R = R, L.cy = top + M + R;
    L.cx[0] = px0 + M + R, L.cx[1] = L.cx[0] + 2.0f * (R + M) + gap;
    L.capY = L.cy + R + M + (float)(2 * u);   // the text's top: 7u tall, ends at the block's bottom
    L.lx = L.cx[1] + R + M + lgap, L.lw = px1 - L.lx;
    if (L.lw > lw) L.lw = lw;
    L.ly = GrClampF(L.cy - (float)(ni * 5 * u) + (float)u, py0, py1 - legH);
    L.ok = 1;
    return L;
}
// the angles of the n values (+ the rest when withRest) on one disc: a0[k] .. a1[k] radians from 12 o'clock, clockwise, k = 0 .. n
// (n = the rest). Double sums; the last non-zero slice ends at exactly 2 pi (no gap, no overlap: each a1 is the next a0). Returns the
// non-zero slices; 0 (total 0 / NaN) = nothing, every angle 0: no divide by zero.
static int GrPieAngles(const double *v, int n, double rest, int withRest, float *a0, float *a1)
{
    double total = 0.0, cum = 0.0;
    int k, last = -1, cnt = 0;
    if (n < 0) n = 0;
    if (n > GR_MAX_IN) n = GR_MAX_IN;
    for (k = 0; k <= n; ++k) {
        const double val = k < n ? GrSane(v[k]) : withRest ? GrSane(rest) : 0.0;
        a0[k] = a1[k] = 0.0f;
        total += val;
        if (val > 0.0) last = k;
    }
    if (!(total > 0.0) || last < 0) return 0;
    for (k = 0; k <= n; ++k) {
        const double val = k < n ? GrSane(v[k]) : withRest ? GrSane(rest) : 0.0;
        a0[k] = k > 0 ? a1[k - 1] : 0.0f;
        cum += val;
        a1[k] = k == last ? 2.0f * GR_PI : k > last ? a0[k] : (float)(2.0 * 3.14159265358979 * (cum / total));
        if (a1[k] < a0[k]) a1[k] = a0[k];
        if (val > 0.0) ++cnt;
    }
    return cnt;
}
// one disc at (cx, cy), radius R: GrPie's slices, colours, pulled-out picked slice and pointer; ent gets the angles and boxes
static void GrPieDisc(GrCtx *c, const GrIn *in, const GrWork *w, float cx, float cy, float R, int withRest, GrEnt *ent)
{
    const float pull = 4.0f, step = 2.0f * GR_PI / 96.0f;
    float a0[GR_MAX_IN + 1], a1[GR_MAX_IN + 1];
    int k, s, segs;
    if (!GrPieAngles(w->v, w->n, w->rest, withRest, a0, a1)) return;
    for (k = 0; k <= w->n; ++k) {
        const double val = k < w->n ? w->v[k] : withRest ? w->rest : 0.0;
        const float a = a0[k], span = a1[k] - a0[k];
        const int pk = k == w->sel && k < w->n;
        float mid, ox = 0.0f, oy = 0.0f;
        unsigned col;
        ent[k].a0 = a, ent[k].a1 = a1[k];
        if (!(val > 0.0) || !(span > 0.0f)) continue;
        col = k >= w->n ? GrRestRgb(in) : GrEntryRgb(GrScale(GrPalRgb(in, w->grp[k]), (w->par[k] & 1) ? 0.82f : 1.0f), in->e[k].flags, pk);
        mid = a + 0.5f * span;
        if (pk) ox = pull * sinf(mid), oy = -pull * cosf(mid);
        segs = (int)ceilf(span / step);
        if (segs < 1) segs = 1;
        for (s = 0; s < segs; ++s) {
            const float b0 = a + span * (float)s / (float)segs, b1 = a + span * (float)(s + 1) / (float)segs;
            GrTriAdd(c, cx + ox, cy + oy, cx + ox + R * sinf(b0), cy + oy - R * cosf(b0), cx + ox + R * sinf(b1), cy + oy - R * cosf(b1), col, k);
        }
        ent[k].x0 = cx + ox - R, ent[k].y0 = cy + oy - R, ent[k].x1 = cx + ox + R, ent[k].y1 = cy + oy + R;
        if (pk) {   // GrPie's pointer
            const float dx = sinf(mid), dy = -cosf(mid), tx = cx + ox + (R + 1.0f) * dx, ty = cy + oy + (R + 1.0f) * dy;
            const float bx = cx + ox + (R + 7.0f) * dx, by = cy + oy + (R + 7.0f) * dy, px = -dy * 3.0f, py = dx * 3.0f;
            const float cr = (bx + px - tx) * (by - py - ty) - (by + py - ty) * (bx - px - tx);
            if (cr >= 0.0f) GrTriAdd(c, tx, ty, bx + px, by + py, bx - px, by - py, GR_PICK, -1);
            else GrTriAdd(c, tx, ty, bx - px, by - py, bx + px, by + py, GR_PICK, -1);
        }
    }
}
static void GrPie2(GrCtx *c, const GrIn *in, const GrWork *w, const double *gs, float px0, float py0, float px1, float py1)
{
    GrOut *o = c->o;
    const int u = w->u;
    GrItem it[GR_GROUPS + 1];
    GrPie2L L;
    float lw = 0.0f;
    int ni, i, j;
    ni = GrItems(in, gs, w->gcount, 1, w->rest, it);
    for (i = 0; i < ni; ++i) {
        const float tw = (float)(7 * u) + GrTextW(it[i].t, u);
        if (tw > lw) lw = tw;
    }
    L = GrPie2Layout(px0, py0, px1, py1, u, lw, ni);
    if (!L.ok || !(w->sum > 0.0)) {   // no room for two, or nothing for the second: the one pie
        GrPie(c, in, w, gs, px0, py0, px1, py1);
        return;
    }
    o->pair = 1, o->pieCap = L.caption, o->pieR = L.R, o->pieCx[0] = L.cx[0], o->pieCx[1] = L.cx[1], o->pieCy = L.cy, o->pieCapY = L.capY, o->legX = L.lx;
    GrPieDisc(c, in, w, L.cx[0], L.cy, L.R, 1, o->ent);
    GrPieDisc(c, in, w, L.cx[1], L.cy, L.R, 0, o->ent2);
    if (L.caption) {
        for (j = 0; j < 2; ++j) {
            const char *t = j ? GR_PIE2_CAP2 : GR_PIE2_CAP1;
            const float half = L.R + GR_PIE_MARGIN, tw = GrTextW(t, u);
            GrText(c, t, L.cx[j] - (tw < 2.0f * half ? 0.5f * tw : half), L.capY, GR_TEXT2, 2.0f * half);
        }
    }
    for (i = 0; i < ni; ++i) {   // the shared legend
        const float y = L.ly + (float)(i * 10 * u);
        GrQuad(c, L.lx, y, L.lx + (float)(5 * u), y + (float)(7 * u), it[i].c, -1);
        GrText(c, it[i].t, L.lx + (float)(7 * u), y, GR_TEXT, L.lw - (float)(7 * u));
    }
}

// one band of segments between top and bot over px0 .. px1: the values / total of the width, the rest (withRest) at the end; tag:
// the band owns the entries' rectangles and tags (the zoom band under it is decoration); the picked one gets a bracket over it
static void GrBand(GrCtx *c, const GrIn *in, const GrWork *w, float top, float bot, float px0, float px1, double total, int withRest, int tag)
{
    GrOut *o = c->o;
    const int u = w->u;
    double cum = 0.0;
    float prev = px0;
    int k;
    for (k = 0; k <= w->n; ++k) {   // k == n: the rest
        const double val = k < w->n ? w->v[k] : withRest ? w->rest : 0.0;
        const float x1 = k == w->n ? (withRest ? px1 : prev) : px0 + (float)((cum + val) / total) * (px1 - px0);
        const int pk = k == w->sel && k < w->n;
        cum += val;
        if (tag) o->ent[k].x0 = prev, o->ent[k].x1 = x1, o->ent[k].y0 = top, o->ent[k].y1 = bot;
        if (x1 > prev && val > 0.0) {
            const unsigned col = k >= w->n ? GrRestRgb(in) : GrEntryRgb(GrScale(GrPalRgb(in, w->grp[k]), (w->par[k] & 1) ? 0.80f : 1.0f), in->e[k].flags, pk);
            GrQuad(c, prev, top, x1, bot, col, tag ? k : -1);
        }
        if (pk) {   // the bracket over the segment (at least 4 wide)
            float b0 = prev, b1 = x1 > prev + 4.0f ? x1 : prev + 4.0f;
            const float t = (float)u * 1.5f > 1.5f ? (float)u * 1.5f : 1.5f;
            if (b1 > px1) b0 -= b1 - px1, b1 = px1;
            GrQuad(c, b0, top - (float)(5 * u), b1, top - (float)(5 * u) + t, GR_PICK, -1);
            GrQuad(c, b0, top - (float)(5 * u), b0 + t, top - 1.0f, GR_PICK, -1);
            GrQuad(c, b1 - t, top - (float)(5 * u), b1, top - 1.0f, GR_PICK, -1);
        }
        prev = x1;
    }
}
// the 100 % band; with a rest, a second band under it with the items alone stretched to the width (they are a thin slice of the first)
static void GrStrip(GrCtx *c, const GrIn *in, const GrWork *w, const double *gs, float px0, float py0, float px1, float py1)
{
    const int u = w->u;
    const double total = w->sum + w->rest;
    const int zoom = w->rest > 0.0 && w->sum > 0.0;
    const float bh = GrClampF(0.2f * (py1 - py0), 8.0f, (float)(30 * u));
    const float need = (float)(6 * u) + bh + (zoom ? (float)(3 * u) + (float)(9 * u) + (float)(6 * u) + bh : 0.0f) + (float)(6 * u + 18 * u);
    const float slack = py1 - py0 - need;
    const float top = py0 + (float)(6 * u) + 0.3f * (slack > 0.0f ? slack : 0.0f), bot = top + bh;
    float y = bot;
    GrItem it[GR_GROUPS + 1];
    int ni;
    GrBand(c, in, w, top, bot, px0, px1, total, 1, 1);
    GrQuad(c, px0, bot, px1, bot + 1.0f, GR_TRACK, -1);
    if (zoom) {
        const float t2 = bot + (float)(3 * u) + (float)(9 * u) + (float)(6 * u);
        GrText(c, "ZOOMED VIEW", px0, bot + (float)(3 * u), GR_TEXT2, px1 - px0);
        GrBand(c, in, w, t2, t2 + bh, px0, px1, w->sum, 0, 0);
        y = t2 + bh;
    }
    ni = GrItems(in, gs, w->gcount, 1, w->rest, it);   // the group totals under the band(s)
    GrLegendRow(c, it, ni, px0, y + (float)(6 * u), px1 - px0);
}

// the ramp: 0 = the empty tile; a value 3 decades under the largest is still 0.18 above it (log, so 0.0125 differs from 0)
static float GrRamp(double v, double vmax)
{
    float t;
    if (!(v > 0.0) || !(vmax > 0.0)) return 0.0f;
    t = (float)(log10(v / vmax) + 3.0) / 3.0f;
    t = GrClampF(t, 0.0f, 1.0f);
    return 0.18f + 0.82f * t;
}
static unsigned GrTileRgb(unsigned base, unsigned flags, double v, double vmax, int picked)
{
    const float t = GrRamp(v, vmax);
    unsigned col = GrMix(GR_TRACK, base, t > 0.0f ? t : 0.07f);   // a zero keeps a faint tint of its group
    if (flags & GR_DIM) col = GrScale(col, 0.45f);
    if (picked) col = GrMix(col, GR_PICK, 0.30f);
    return col;
}

static void GrTilesList(GrCtx *c, const GrIn *in, const GrWork *w, float px0, float py0, float px1, float py1)
{
    GrOut *o = c->o;
    const float pw = px1 - px0, ph = py1 - py0;
    int cols, rows, bc = 1, i;
    float best = 0.0f, t, gap;
    for (cols = 1; cols <= w->n; ++cols) {
        const int r = (w->n + cols - 1) / cols;
        const float s = pw / (float)cols < ph / (float)r ? pw / (float)cols : ph / (float)r;
        if (s > best + 0.01f) best = s, bc = cols;
    }
    cols = bc, rows = (w->n + cols - 1) / cols, t = best;
    gap = t >= 6.0f ? 2.0f : t >= 3.0f ? 1.0f : 0.0f;
    o->cols = cols, o->rowsShown = rows;
    for (i = 0; i < w->n; ++i) {
        const float x0 = px0 + t * (float)(i % cols), y0 = py0 + t * (float)(i / cols);
        const int pk = i == w->sel;
        GrQuad(c, x0 + gap * 0.5f, y0 + gap * 0.5f, x0 + t - gap * 0.5f, y0 + t - gap * 0.5f, GrTileRgb(GrPalRgb(in, w->grp[i]), in->e[i].flags, w->v[i], w->vmax, pk), i);
        o->ent[i].x0 = x0 + gap * 0.5f, o->ent[i].y0 = y0 + gap * 0.5f, o->ent[i].x1 = x0 + t - gap * 0.5f, o->ent[i].y1 = y0 + t - gap * 0.5f;
    }
    if (w->sel >= 0) {
        const GrEnt *e = &o->ent[w->sel];
        GrFrame(c, e->x0, e->y0, e->x1, e->y1, (float)w->u * 1.5f > 2.0f ? (float)w->u * 1.5f : 2.0f, GR_PICK);
    }
}

static void GrTilesMatrix(GrCtx *c, const GrIn *in, const GrWork *w, int rows, int cols, float px0, float py0, float px1, float py1)
{
    GrOut *o = c->o;
    const int u = w->u;
    double vmax = 0.0;
    int r, k, showAll;
    float lw = 0.0f, cw, rh, gap, fw;
    const int ncap = (py1 - py0) / (float)rows < (float)(9 * u) ? 12 : 18;   // tight rows: names of 12 characters ("TOUGH SNIFF..")
    for (r = 0; r < rows; ++r) {
        const char *nm = in->rowName[r];
        const int len = nm ? (int)strlen(nm) : 0;
        const float tw = (float)((len > ncap ? ncap : len) * PERF_ADV * u);
        if (tw > lw) lw = tw;
        for (k = 0; k < cols; ++k) {
            const double v = GrSane(in->m[r][k]);
            if (v > vmax) vmax = v;
        }
    }
    rh = (py1 - py0) / (float)rows;
    showAll = rh >= (float)(7 * u) + 0.4f;   // a row of 7.4 holds a 7 high name (the wide panel's 21 rows)
    if (!showAll) lw = (float)(ncap * PERF_ADV * u) < 0.3f * (px1 - px0) ? (float)(ncap * PERF_ADV * u) : 0.3f * (px1 - px0);
    if (lw > 0.35f * (px1 - px0)) lw = 0.35f * (px1 - px0);
    lw += (float)(2 * u);
    cw = (px1 - px0 - lw) / (float)cols;
    gap = cw >= 4.0f && rh >= 4.0f ? 1.0f : 0.0f;
    fw = (float)u * 1.5f > 1.5f ? (float)u * 1.5f : 1.5f;
    o->cols = cols, o->rowsShown = rows;
    for (r = 0; r < rows; ++r) {
        const float y0 = py0 + rh * (float)r;
        const int pr = r == in->selRow;
        if (in->rowName[r] && (showAll || pr))
            GrText(c, in->rowName[r], px0, y0 + 0.5f * (rh - (float)(7 * u)), pr ? GR_PICK : GR_TEXT2, lw - (float)(2 * u));
        for (k = 0; k < cols; ++k) {
            const float x0 = px0 + lw + cw * (float)k;
            const unsigned fl = k < in->n ? in->e[k].flags : 0u;
            const int grp = k < in->n ? in->e[k].group : 0;
            GrQuad(c, x0 + gap * 0.5f, y0 + gap * 0.5f, x0 + cw - gap * 0.5f, y0 + rh - gap * 0.5f,
                   GrTileRgb(GrPalRgb(in, grp), fl, GrSane(in->m[r][k]), vmax, 0), -1);
        }
    }
    if (in->selRow >= 0 && in->selRow < rows)
        GrFrame(c, px0 + lw, py0 + rh * (float)in->selRow, px1, py0 + rh * (float)(in->selRow + 1), fw, GR_ROWFR);
    if (in->selRow >= 0 && in->selRow < rows && in->selCol >= 0 && in->selCol < cols)
        GrFrame(c, px0 + lw + cw * (float)in->selCol, py0 + rh * (float)in->selRow, px0 + lw + cw * (float)(in->selCol + 1),
                py0 + rh * (float)(in->selRow + 1), fw * 1.2f, GR_HOLD);
}

static void GrOdds(GrCtx *c, const GrIn *in, const GrWork *w, float px0, float py0, float px1, float py1)
{
    const int u = w->u;
    const int avail0 = GrCharsFor(u, px1 - px0 - (float)(8 * u)), avail = avail0 > GR_LABEL_CHARS ? GR_LABEL_CHARS : avail0;   // a line is one label: 47 at most
    const float room = (py1 - py0) / (float)(GR_ODDS_LINES + 1);   // the lines spread over the plot (at least 11u apart, at most 20u)
    const float pitch = room < (float)(11 * u) ? (float)(11 * u) : room > (float)(20 * u) ? (float)(20 * u) : room;
    int first = w->sel >= 0 ? w->sel - 3 : 0, last, i, nameCh;
    float y = py0;
    char p[32], q[32], line[96], nm[GR_LABEL_CHARS + 1];
    if (first + GR_ODDS_LINES > w->n) first = w->n - GR_ODDS_LINES;
    if (first < 0) first = 0;
    last = first + GR_ODDS_LINES < w->n ? first + GR_ODDS_LINES : w->n;
    nameCh = avail - 2 - 7 - 2 - 12;   // name, 2 apart, "100.00 %" (7 + the %), 2 apart, "1 IN 99999999"
    if (nameCh < 6) nameCh = avail - 2 - 7;
    for (i = first; i <= last; ++i) {   // i == last: the rest line (when there is one)
        const int isRest = i == last;
        const int pk = !isRest && i == w->sel;
        const double v = isRest ? w->rest : w->v[i];
        unsigned sw, tc;
        if (isRest && !(w->rest > 0.0)) break;
        if (y + (float)(7 * u) > py1) break;
        GrFormatPct(v, p, sizeof p);
        GrFormatOdds(v, q, sizeof q);
        GrFit(nm, isRest ? (in->restName ? in->restName : "NO DROP") : in->e[i].name ? in->e[i].name : "-", nameCh > 0 ? nameCh : 1);
        if (nameCh >= 6 && avail >= nameCh + 2 + 8 + 2 + 12 - 1)
            GrPrintf(line, sizeof line, "%-*s  %7s  %s", nameCh, nm, p, q);
        else
            GrPrintf(line, sizeof line, "%-*s  %s", nameCh > 0 ? nameCh : 1, nm, p);
        sw = isRest ? GrRestRgb(in) : GrEntryRgb(GrPalRgb(in, w->grp[i]), in->e[i].flags, pk);
        tc = pk ? GR_PICK : (!isRest && (in->e[i].flags & GR_DIM)) ? GR_TEXTD : GR_TEXT2;
        if (pk) GrQuad(c, px0, y - 2.0f, px1, y + (float)(7 * u) + 2.0f, 0xFF30304Au, -1);
        GrQuad(c, px0 + 1.0f, y, px0 + 1.0f + (float)(5 * u), y + (float)(7 * u), sw, isRest ? w->n : i);
        GrText(c, line, px0 + (float)(8 * u), y, tc, px1 - px0 - (float)(8 * u));
        y += pitch;
    }
}

// ---------------------------------------------------------------- v3.80 G3: the preset overview (GR_TABLE)
// LAYOUT_380 section 4. A title, two column heads and up to eight lines at the text scale u (2: advance 12, pitch 18). Columns (in
// font pixels, so x + 24 / 204 / 324 / 348 at u = 2): the line name, cell A (NOW / BEFORE), then "> " and cell B in ONE label (so a
// line is three labels: 3 + 8 x 3 = 27). A line that changes (GR_HAND) is bright and has an 8 x 8 marker quad in its group colour; a
// line that stays (GR_DIM) is dim, shows cell A only, and has no marker. Every text is cut to its column (name 14, cells 9).
// The rectangle should be 472 wide: cell B starts at x + 348 and 9 cells + "> " need 130 more pixels.
#define GR_TBL_NAME 12   // the columns in font pixels
#define GR_TBL_A 102   // v3.80 Z: was 108: a nine-letter cell A touched the ">" (one letter of air on both sides now)
#define GR_TBL_ARROW 162
#define GR_TBL_NAME_CHARS 14
#define GR_TBL_CELL_CHARS 9
static void GrTable(GrCtx *c, const GrIn *in, int u)
{
    GrOut *o = c->o;
    const float pitch = (float)(PERF_LINE_H * u), x = c->x0;
    float ly = c->y0 + 1.0f;
    int n = in->n < 0 ? 0 : in->n > GR_TABLE_LINES ? GR_TABLE_LINES : in->n, i;
    {   // v3.81 G1: the lines that fit between the heads and the rectangle's bottom (a short rectangle drops the last lines, never overruns)
        const int room = (int)((c->y1 - (ly + 2.0f * pitch) + 0.01f) / pitch);
        if (c->y1 > c->y0 && room < n) n = room < 0 ? 0 : room;
    }
    o->empty = 0, o->nEnt = n;
    if (in->title && in->title[0]) GrText(c, in->title, x + (float)(4 * u), ly, GR_TEXT, 0.0f);
    ly += pitch;
    if (in->head[0]) GrText(c, in->head[0], x + (float)(GR_TBL_A * u), ly, GR_TEXT2, (float)(GR_TBL_CELL_CHARS * PERF_ADV * u - u));
    if (in->head[1]) GrText(c, in->head[1], x + (float)((GR_TBL_ARROW + 2 * PERF_ADV) * u), ly, GR_TEXT2, (float)(GR_TBL_CELL_CHARS * PERF_ADV * u - u));
    ly += pitch;
    for (i = 0; i < n; ++i, ly += pitch) {
        const int changed = (in->e[i].flags & GR_HAND) != 0, dim = (in->e[i].flags & GR_DIM) != 0 && !changed;
        const unsigned tc = changed ? GR_TEXT : dim ? GR_TEXTD : GR_TEXT2;
        if (changed) {   // the marker square, centred on the text's height
            const float my = ly + (float)(7 * u - 4 * u) * 0.5f;
            GrQuad(c, x + (float)(4 * u), my, x + (float)(8 * u), my + (float)(4 * u), GrGroupRgb(in->e[i].group), i);
        }
        GrText(c, in->e[i].name, x + (float)(GR_TBL_NAME * u), ly, tc, (float)(GR_TBL_NAME_CHARS * PERF_ADV * u - u));
        GrText(c, in->cellA[i], x + (float)(GR_TBL_A * u), ly, changed ? GR_TEXT2 : tc, (float)(GR_TBL_CELL_CHARS * PERF_ADV * u - u));
        if (in->cellB[i]) {   // v3.81 G1: a changed line "> value" (bright); a line that stays "  value" (dim; the font has no "="): both columns are real values
            char b[GR_LABEL_CHARS + 1], cut[GR_TBL_CELL_CHARS + 1];
            GrFit(cut, in->cellB[i], GR_TBL_CELL_CHARS);
            GrPrintf(b, sizeof b, changed ? "> %s" : "  %s", cut);
            GrText(c, b, x + (float)(GR_TBL_ARROW * u), ly, changed ? GR_TEXT : tc, 0.0f);
        }
    }
}

// ---------------------------------------------------------------- GrBuild
static void GrBuild(const GrIn *in, GrOut *o)
{
    GrCtx cx;
    GrWork w;
    GrItem it[GR_GROUPS + 1];
    char buf[96];
    float x, y, rw, rh, pad, top, bot, px0, py0, px1, py1;
    int u, i, matrix, rows = 0, cols = 0, empty;
    double msum = 0.0;
    o->nTri = o->nLab = o->overflow = o->nEnt = 0;
    o->empty = 1, o->total = 0.0, o->barH = 0.0f, o->cols = o->rowsShown = 0;
    o->px0 = o->py0 = o->px1 = o->py1 = 0.0f;
    memset(o->gsum, 0, sizeof o->gsum);
    memset(o->ent, 0, sizeof o->ent);
    memset(o->ent2, 0, sizeof o->ent2);  // v3.83 DS
    o->pair = o->pieCap = 0, o->pieR = o->pieCx[0] = o->pieCx[1] = o->pieCy = o->pieCapY = o->legX = 0.0f;
    if (!in || !o->tri || !o->lab) return;
    x = in->x, y = in->y, rw = in->w, rh = in->h;
    if (!(x == x) || !(y == y) || !(rw == rw) || !(rh == rh) || !(rw > 0.0f) || !(rh > 0.0f)) return;   // no rectangle: nothing
    x = GrClampF(x, -16384.0f, 16384.0f), y = GrClampF(y, -16384.0f, 16384.0f);
    rw = GrClampF(rw, 0.0f, 8192.0f), rh = GrClampF(rh, 0.0f, 8192.0f);
    u = in->scale < 1 ? 1 : in->scale > 3 ? 3 : in->scale;
    cx.o = o, cx.x0 = x, cx.y0 = y, cx.x1 = x + rw, cx.y1 = y + rh, cx.u = u;
    GrQuad(&cx, x, y, x + rw, y + rh, GR_PANEL, -1);
    pad = (float)(3 * u);
    if (rw < (float)(30 * u) || rh < (float)(26 * u)) return;   // too small for anything but the panel
    if (in->style == GR_TABLE) {   // v3.80 G3: the preset overview has its own layout
        GrTable(&cx, in, u);
        return;
    }

    memset(&w, 0, sizeof w);
    w.u = u;
    w.n = in->n < 0 ? 0 : in->n > GR_MAX_IN ? GR_MAX_IN : in->n;
    w.sel = in->sel >= 0 && in->sel < w.n ? in->sel : -1;
    w.rest = GrSane(in->rest);
    matrix = in->style == GR_TILES && in->rows > 0 && in->cols > 0;
    if (matrix) rows = in->rows > GR_MAX_ROWS ? GR_MAX_ROWS : in->rows, cols = in->cols > GR_MAX_COLS ? GR_MAX_COLS : in->cols;
    for (i = 0; i < w.n; ++i) {
        const int g = in->e[i].group < 0 || in->e[i].group >= GR_GROUPS ? 0 : in->e[i].group;
        w.v[i] = GrSane(in->e[i].v), w.grp[i] = g, w.par[i] = w.gcount[g]++;
        w.sum += w.v[i];
        o->gsum[g] += w.v[i];
        if (w.v[i] > w.vmax) w.vmax = w.v[i];
    }
    if (matrix) {
        int r, k;
        memset(w.gcount, 0, sizeof w.gcount);
        for (k = 0; k < cols && k < w.n; ++k) ++w.gcount[w.grp[k]];
        for (r = 0; r < rows; ++r)
            for (k = 0; k < cols; ++k) msum += GrSane(in->m[r][k]);
    }
    o->total = w.sum + w.rest;
    o->nEnt = w.n + 1;
    empty = matrix ? !(msum > 0.0) : !(w.sum > 0.0);
    o->empty = empty;

    top = y + pad;
    if (in->title && in->title[0] && !(matrix && (rh - 2.0f * pad - (float)(10 * u) - (float)(PERF_LINE_H * u)) / (float)rows < (float)(7 * u) + 1.5f)) {   // (a tight matrix has no title row: the picked line names the cell)
        if (matrix || !GrRarityTitle(&cx, in, in->title, x + pad, top, rw - 2.0f * pad)) GrText(&cx, in->title, x + pad, top, GR_TEXT, rw - 2.0f * pad);
        top += (float)(PERF_LINE_H * u);
    }
    bot = y + rh - pad;
    if (!matrix && w.sel >= 0) {
        GrPickedLine(buf, sizeof buf, in->e[w.sel].name, NULL, w.v[w.sel], GrCharsFor(u, rw - 2.0f * pad));
        bot -= (float)(7 * u);
        GrText(&cx, buf, x + pad, bot, GR_PICK, rw - 2.0f * pad);
        bot -= (float)(3 * u);
    } else if (matrix && in->selRow >= 0 && in->selRow < rows && in->selCol >= 0 && in->selCol < cols) {
        const char *rn = in->rowName[in->selRow], *cn = in->selCol < w.n ? in->e[in->selCol].name : NULL;
        const double v = GrSane(in->m[in->selRow][in->selCol]);
        GrPickedLine(buf, sizeof buf, rn, cn ? cn : "-", v, GrCharsFor(u, rw - 2.0f * pad));
        bot -= (float)(7 * u);
        GrText(&cx, buf, x + pad, bot, GR_PICK, rw - 2.0f * pad);
        bot -= (float)(3 * u);
    }
    px0 = x + pad, px1 = x + rw - pad, py0 = top + (float)u, py1 = bot;
    o->px0 = px0, o->py0 = py0, o->px1 = px1, o->py1 = py1;
    if (empty) {
        if (!matrix && w.n > 0 && w.rest > 0.0) {   // v3.78 GR378-R1: entries, every value 0, with a rest (an enemy that drops nothing): the rest as text, no geometry
            char p[32];
            GrFormatPct(w.rest, p, sizeof p);
            GrPrintf(buf, sizeof buf, "%s %s", in->restName ? in->restName : "NO DROP", p);
            GrText(&cx, buf, px0, py0 + 0.5f * (py1 - py0 - (float)(7 * u)), GR_TEXT2, px1 - px0);
            return;
        }
        GrText(&cx, "NOTHING TO SHOW", px0, py0 + 0.5f * (py1 - py0 - (float)(7 * u)), GR_TEXT2, px1 - px0);
        return;
    }
    if (!(py1 - py0 > (float)(12 * u)) || !(px1 - px0 > (float)(12 * u))) return;
    switch (in->style) {
    case GR_BARS: {   // the legend in the title's row's place (above the bars), the largest value at the right
        const int ni = GrItems(in, o->gsum, w.gcount, 0, 0.0, it);
        char p[32];
        float lh, tw;
        GrFormatPct(w.vmax, p, sizeof p);
        GrPrintf(buf, sizeof buf, "TOP %s", p);
        tw = GrTextW(buf, u);
        lh = GrLegendRow(&cx, it, ni, px0, py0, px1 - px0 - tw - (float)(6 * u));
        GrText(&cx, buf, px1 - tw, py0, GR_TEXT2, 0.0f);
        if (lh < (float)(PERF_LINE_H * u)) lh = (float)(PERF_LINE_H * u);
        GrBars(&cx, in, &w, px0, py0 + lh + (float)(2 * u), px1, py1);
        break;
    }
    case GR_PIE:
        if (in->pair) GrPie2(&cx, in, &w, o->gsum, px0, py0, px1, py1);  // v3.83 DS (R3): + the drops-only pie (falls back to this one pie)
        else GrPie(&cx, in, &w, o->gsum, px0, py0, px1, py1);
        break;
    case GR_STRIP:
        GrStrip(&cx, in, &w, o->gsum, px0, py0, px1, py1);
        break;
    case GR_TILES:
        if (matrix) {
            GrTilesMatrix(&cx, in, &w, rows, cols, px0, py0, px1, py1);
        } else {
            const int ni = GrItems(in, o->gsum, w.gcount, 0, 0.0, it);
            const float lh = GrLegendRow(&cx, it, ni, px0, py0, px1 - px0);
            GrTilesList(&cx, in, &w, px0, py0 + lh + (float)(2 * u), px1, py1);
        }
        break;
    case GR_ODDS:
        GrOdds(&cx, in, &w, px0, py0, px1, py1);
        break;
    default:
        break;
    }
}

// ---------------------------------------------------------------- v3.78 GR378 (S2b): canvas units -> back buffer pixels
// GrToPixels turns a built GrOut into pre-transformed vertices (x, y, z, rhw, diffuse, u, v: the layout of the game's SpVtx,
// asserted in graph.inc). Triangles map as they are (pixel = o + canvas * s, then the -0.5 of every pre-transformed
// draw in this mod); every label's font pixels become rectangles (PerfTextRects) whose four edges are rounded to whole
// pixels first (a rectangle is at least 1 pixel wide and tall; neighbours share edges, so no gap), so the 5 x 7 text stays
// crisp at a fractional factor such as 2.41. Never writes past cap vertices; *dropped (may be NULL) counts what did not fit.
#define GR_MAX_VTX 24576   // 8192 triangles (the 2048 of GrOut + the text rectangles); drawn in batches of GR_BATCH_VTX
#define GR_BATCH_VTX 6144  // a multiple of 3
typedef struct { float x, y, z, rhw; unsigned c; float u, v; } GrVtx;
typedef struct { float ox, oy, sx, sy; } GrMap;   // pixel x = ox + canvas x * sx, pixel y = oy + canvas y * sy
static void GrPutVtx(GrVtx *v, float x, float y, unsigned c)
{
    v->x = x, v->y = y, v->z = 0.0f, v->rhw = 1.0f, v->c = c, v->u = v->v = 0.0f;
}
// v3.79 R2: the graph belongs to the page it was built for and fades with it. GrShown: drawn only while it is on AND the page shown is the page
// it was set for (grLp < 0 = never set). GrFadeA256: the alpha factor (0 .. 256) from the game's global fade level ([0x137F98C], 0 = clear,
// 0x80 = black; out of range clamps). GrScaleAlpha: dst = src with the alpha byte of the colour times a256 / 256 (a256 >= 256: a copy).
static int GrShown(int on, int grLp, int curLp) { return on && grLp >= 0 && grLp == curLp; }
static int GrFadeA256(int level) { return level <= 0 ? 256 : level >= 0x80 ? 0 : (0x80 - level) * 2; }
static void GrScaleAlpha(GrVtx *dst, const GrVtx *src, int n, int a256)
{
    int i;
    if (a256 < 0) a256 = 0;
    for (i = 0; i < n; ++i) {
        const unsigned a = src[i].c >> 24;
        dst[i] = src[i];
        if (a256 < 256) dst[i].c = (src[i].c & 0x00FFFFFFu) | ((((unsigned)a * (unsigned)a256 + 128u) >> 8) << 24);
    }
}
static int GrToPixels(const GrOut *o, const GrMap *m, GrVtx *out, int cap, int *dropped)
{
    static PerfRect rc[1024];
    int n = 0, i, k, lost = 0;
    if (!o || !m || !out || cap < 6 || !o->tri || !o->lab) return 0;
    if (!(m->sx > 0.0f && m->sx < 1e4f) || !(m->sy > 0.0f && m->sy < 1e4f) || !(fabsf(m->ox) < 1e6f) || !(fabsf(m->oy) < 1e6f)) return 0;
    for (i = 0; i < o->nTri && i < o->triCap; ++i) {
        const GrTri *t = &o->tri[i];
        if (n + 3 > cap) {
            lost += o->nTri - i;
            break;
        }
        for (k = 0; k < 3; ++k) GrPutVtx(&out[n++], m->ox + t->x[k] * m->sx - 0.5f, m->oy + t->y[k] * m->sy - 0.5f, t->c);
    }
    for (i = 0; i < o->nLab && i < o->labCap; ++i) {
        const GrLabel *l = &o->lab[i];
        const float u = (float)(l->scale < 1 ? 1 : l->scale > 3 ? 3 : l->scale);
        int nr, d = 0;
        nr = PerfTextRects(l->text, l->x, l->y, u, rc, 1024, &d);
        lost += d;
        for (k = 0; k < nr; ++k) {
            float xa = floorf(m->ox + rc[k].x * m->sx + 0.5f), xb = floorf(m->ox + (rc[k].x + rc[k].w) * m->sx + 0.5f);
            float ya = floorf(m->oy + rc[k].y * m->sy + 0.5f), yb = floorf(m->oy + (rc[k].y + rc[k].h) * m->sy + 0.5f);
            if (!(xb > xa)) xb = xa + 1.0f;
            if (!(yb > ya)) yb = ya + 1.0f;
            if (n + 6 > cap) {
                lost += nr - k;
                break;
            }
            xa -= 0.5f, xb -= 0.5f, ya -= 0.5f, yb -= 0.5f;
            GrPutVtx(&out[n++], xa, ya, l->c), GrPutVtx(&out[n++], xb, ya, l->c), GrPutVtx(&out[n++], xb, yb, l->c);
            GrPutVtx(&out[n++], xa, ya, l->c), GrPutVtx(&out[n++], xb, yb, l->c), GrPutVtx(&out[n++], xa, yb, l->c);
        }
    }
    if (dropped) *dropped += lost;
    return n;
}

#endif
