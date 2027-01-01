// v3.106.0 CHP: native test of src/chpwin_sim.h, the window beside the rows of the three Chances pages.
//   chpwin_test.exe [fontdata_kr.bin]                          the test (without the game's font: the two texts in its letters are not checked)
//   chpwin_test.exe --pic N W H BACK.bmp OUT.bmp FONT          example N over a 24-bit picture of W x H, and the two big texts' places as a line of text
// 1. geometry at nine screen shapes: round, inside the window, clockwise, nothing lost, each slice's area = its part of the whole
// 2. the chosen slice: pulled out from 1 degree up, only the pointer below; the whole pie, none, 0, NaN, sums over and under 1, absurd counts
// 3. every small text stays in its place: all enemies' head lines, double length words, one to eight lines, all foots
// 4. the game's letters: the 39 items, the 21 enemies, the same twice as long, every "1 in N" to 9999999: never over the edge
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <windows.h>
#include "../src/weights_sim.h"
#include "../src/droptable_sim.h"
#include "../src/graph_sim.h"
#include "../src/chances_sim.h"
#include "../src/wordfit_sim.h"
#include "../src/chpwin_sim.h"

static int g_fail, g_checks;
#define CHECK(c, ...) do { ++g_checks; if (!(c)) { ++g_fail; if (g_fail <= 40) printf("FAIL line %d: %s: ", __LINE__, #c), printf(__VA_ARGS__), printf("\n"); } } while (0)
static GrVtx g_v[CHPW_MAX_VTX + 3];
static ChpwLayout g_l;
static const unsigned char *g_font[2];

static void Encode(BYTE *out, size_t n, const char *s)  // sh4windowmod.c
{
    size_t k = 0;
    out[k++] = 0x00, out[k++] = 0x80;
    for (; *s && k + 2 < n; ++s) out[k++] = *s == ' ' ? 0 : (BYTE)(0x100 - (BYTE)*s);
    out[k++] = 0xFF, out[k] = 0xFF;
}
static GrMap MapOf(int w, int h)  // graph.inc GraphMap with the squeeze of a screen of this shape
{
    const float S = (float)w / h > 4.0f / 3.0f + 0.001f ? (float)w / h / (4.0f / 3.0f) : 1.0f;
    GrMap m;
    m.sx = w / (512.0f * S), m.sy = h / 448.0f, m.ox = 0.5f * w - 256.0f * m.sx, m.oy = 0.0f;
    return m;
}
static double Area(const GrVtx *v) { return 0.5 * ((v[1].x - v[0].x) * (double)(v[2].y - v[0].y) - (v[1].y - v[0].y) * (double)(v[2].x - v[0].x)); }
static int Build(const ChpWinIn *in, const GrMap *m, const char *what)
{
    int lost = 0, i, n;
    const float x0 = m->ox + CHPW_ROWS_X0 * m->sx - 1.01f, x1 = m->ox + CHPW_X1 * m->sx + 0.01f, y0 = m->oy + CHPW_Y0 * m->sy - 1.01f, y1 = m->oy + CHPW_Y1 * m->sy + 0.01f;
    int bad = 0, turned = 0;
    n = ChpwBuild(in, m, &g_l, g_v, CHPW_MAX_VTX, &lost);
    CHECK(n > 5 && n % 3 == 0 && lost == 0, "%s: %d vertices, %d lost", what, n, lost);
    for (i = 0; i < n; ++i) bad += !(g_v[i].x >= x0 && g_v[i].x <= x1 && g_v[i].y >= y0 && g_v[i].y <= y1);
    for (i = 0; i < n; i += 3) turned += !(Area(&g_v[i]) >= -1e-3);
    CHECK(!bad && !turned, "%s: %d vertices outside, %d triangles turned", what, bad, turned);
    for (i = 0; i < g_l.nText; ++i) {
        const ChpwSmall *t = &g_l.text[i];
        CHECK(t->x >= CHPW_X0 + 1.0f && t->x + t->w <= CHPW_X1 - 1.0f && t->y >= CHPW_HEAD_Y - 8.0f && t->y + 7.0f * t->s <= CHPW_Y1 - 1.0f, "%s: \"%s\" at %.1f .. %.1f, y %.1f", what, t->t, t->x, t->x + t->w, t->y);
        CHECK(t->s >= CHPW_SMALL_MIN - 1e-4f && t->adv >= 5.0f * t->s, "%s: \"%s\" size %.2f, advance %.2f", what, t->t, t->s, t->adv);
    }
    for (i = 0; i < g_l.nText; ++i) {  // no two texts on each other
        int k;
        for (k = i + 1; k < g_l.nText; ++k) {
            const ChpwSmall *a = &g_l.text[i], *b = &g_l.text[k];
            CHECK(a->x + a->w <= b->x || b->x + b->w <= a->x || a->y + 7.0f * a->s <= b->y + 0.01f || b->y + 7.0f * b->s <= a->y + 0.01f, "%s: \"%s\" and \"%s\" meet", what, a->t, b->t);
        }
    }
    return n;
}
// the solid triangles that start at the pie's middle (or the pulled tip): area by colour, and the pie's extent
static double PieArea(int n, unsigned c, float cx, float cy, float reach)
{
    double a = 0.0;
    int i;
    for (i = 0; i < n; i += 3)
        if (g_v[i].c == c && g_v[i + 1].c == c && g_v[i + 2].c == c && fabsf(g_v[i].x + 0.5f - cx) <= reach && fabsf(g_v[i].y + 0.5f - cy) <= reach) a += Area(&g_v[i]);
    return a;
}
static int HasPointer(int n)
{
    int i, k = 0;
    for (i = 0; i < n; i += 3) k += g_v[i].c == GR_PICK && g_v[i + 1].c == GR_PICK && g_v[i + 2].c == GR_PICK && Area(&g_v[i]) > 1.0;
    return k;
}
static void Geometry(void)
{
    static const int kSize[][2] = { { 640, 480 }, { 1024, 768 }, { 1280, 1024 }, { 1280, 720 }, { 1920, 1080 }, { 1920, 1200 }, { 2560, 1080 }, { 3840, 2160 }, { 5120, 1440 } };
    int s, e, k, most = 0;
    char what[80];
    for (s = 0; s < (int)(sizeof kSize / sizeof kSize[0]); ++s) {
        const GrMap m = MapOf(kSize[s][0], kSize[s][1]);
        for (e = 1; e <= CHPW_EXAMPLES; ++e) {
            ChpWinIn in;
            int n;
            sprintf_s(what, sizeof what, "%dx%d example %d", kSize[s][0], kSize[s][1], e);
            ChpwExample(e, &in);
            n = Build(&in, &m, what);
            if (n > most) most = n;
            CHECK(HasPointer(n) == 1, "%s: %d pointers", what, HasPointer(n));
            CHECK(fabsf((g_l.bx1 - g_l.bx0) * m.sx - (g_l.by1 - g_l.by0) * m.sy) < 0.01f && fabsf(g_l.pw * m.sx - g_l.ph * m.sy) < 0.01f, "%s: the picture's frame is not square", what);
        }
        for (k = 0; k < 2; ++k) {  // 24 equal slices of colours that name them, one pulled out in the second round
            ChpWinIn in;
            const float cx = m.ox + CHPW_CX * m.sx, cy = m.oy + CHPW_PIE_CY * m.sy;
            float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f, r;
            double full, sum = 0.0;
            int i, n, q;
            memset(&in, 0, sizeof in);
            in.pic = -1, in.nSlice = 24;
            for (i = 0; i < 24; ++i) in.slice[i].frac = (float)(i + 1) / 300.0f, in.slice[i].rgb = 0x203040 + (unsigned)i * 0x050301, in.slice[i].sel = k && i == 11;
            sprintf_s(what, sizeof what, "%dx%d 24 slices, %d", kSize[s][0], kSize[s][1], k);
            n = Build(&in, &m, what);
            r = g_l.R * m.sy - 0.5f, full = 3.14159265358979 * r * r;
            for (i = 0; i < 24; ++i) {
                const unsigned c = k && i == 11 ? GrEntryRgb(0xFF000000u | (unsigned)in.slice[i].rgb, 0, 1) : 0xFF000000u | (unsigned)in.slice[i].rgb;
                const double a = PieArea(n, c, cx, cy, k && i == 11 ? 4.5f * m.sy : 0.6f);
                sum += a;
                CHECK(fabs(a / full - in.slice[i].frac) < 0.0004, "%s: slice %d has %.5f of the circle, not %.5f", what, i, a / full, in.slice[i].frac);
            }
            CHECK(fabs(sum / full - 1.0) < 0.004, "%s: the slices are %.5f of the circle", what, sum / full);
            for (i = 0; i < n; i += 3)
                if (g_v[i].c >> 24 == 255 && g_v[i + 1].c == g_v[i].c && g_v[i + 2].c == g_v[i].c && (g_v[i].c & 0xFF) >= 0x40 && g_v[i].c != GR_PICK && fabsf(g_v[i].x + 0.5f - cx) < 0.6f && fabsf(g_v[i].y + 0.5f - cy) < 0.6f)
                    for (q = 1; q < 3; ++q) {
                        const GrVtx *v = &g_v[i + q];
                        if (v->x < x0) x0 = v->x;
                        if (v->x > x1) x1 = v->x;
                        if (v->y < y0) y0 = v->y;
                        if (v->y > y1) y1 = v->y;
                    }
            CHECK(fabsf((x1 - x0) - (y1 - y0)) < 1.0f && fabsf(x1 - x0 - 2.0f * r) < 1.0f, "%s: the pie is %.1f x %.1f px, 2 r = %.1f", what, x1 - x0, y1 - y0, 2.0f * r);
        }
    }
    printf("geometry: at most %d of %d vertices\n", most, CHPW_MAX_VTX);
}
static void Chosen(void)
{
    const GrMap m = MapOf(1920, 1080);
    ChpWinIn in;
    ChpwPieA p;
    GrWork w;
    int n, i;
    float f;
    ChpwExample(1, &in);
    for (i = 0; i < 2; ++i) {  // around 1 degree = 0.2778 %
        in.slice[5].frac = i ? 0.00279f : 0.00276f, in.slice[in.nSlice - 1].frac = 0.0f, f = 0.0f;
        for (n = 0; n < in.nSlice; ++n) f += in.slice[n].frac;
        in.slice[in.nSlice - 1].frac = 1.0f - f;
        ChpwPieOf(&in, &p, &w);
        CHECK(p.sel == 5 && p.pull == i, "%.3f %%: pulled %d", 100.0f * in.slice[5].frac, p.pull);
        n = Build(&in, &m, "one degree");
        CHECK(HasPointer(n) == 1, "%d pointers", HasPointer(n));
    }
    in.slice[5].frac = 0.0f;
    n = Build(&in, &m, "a slice of 0"); CHECK(HasPointer(n) == 1, "a slice of 0 has its pointer");
    in.slice[5].sel = 0;
    n = Build(&in, &m, "none chosen"); CHECK(HasPointer(n) == 0, "none chosen: no pointer");
    memset(&in, 0, sizeof in), in.nSlice = 1, in.slice[0].frac = 1.0f, in.slice[0].rgb = 0x3CBE50, in.slice[0].sel = 1;
    ChpwPieOf(&in, &p, &w); CHECK(!p.pull && p.sel == 0, "the whole pie is not pulled");
    n = Build(&in, &m, "the whole pie"); CHECK(HasPointer(n) == 1, "the whole pie has its pointer");
    memset(&in, 0, sizeof in);
    n = Build(&in, &m, "nothing at all"); CHECK(PieArea(n, GR_TRACK, m.ox + CHPW_CX * m.sx, m.oy + CHPW_PIE_CY * m.sy, 0.6f) > 1000.0, "the empty track");
    in.nSlice = 3, in.slice[0].frac = 0.2f, in.slice[1].frac = 0.3f, in.slice[1].sel = 1, in.slice[2].frac = 0.1f;
    ChpwPieOf(&in, &p, &w); CHECK(fabsf(p.a1[2] - 0.6f * 2.0f * GR_PI) < 0.001f && w.rest > 0.399, "60 %% of a circle");
    in.slice[2].frac = 0.9f;
    ChpwPieOf(&in, &p, &w); CHECK(fabsf(p.a1[2] - 2.0f * GR_PI) < 0.001f && w.rest == 0.0, "a sum of 1.4 fills the circle");
    in.slice[0].frac = (float)sqrt(-1.0), in.slice[1].frac = -5.0f, in.slice[2].frac = 1e30f;
    Build(&in, &m, "NaN and the like");
    in.nSlice = 100000, in.nLine = 100000, in.pic = 9999, in.line[2].pct = (float)sqrt(-1.0), in.line[3].pct = 1e20f;
    Build(&in, &m, "absurd counts");
    in.nSlice = in.nLine = -7;
    Build(&in, &m, "negative counts");
    memset(&in, 0, sizeof in), in.nSlice = 5;  // neighbours of one colour in turns; another colour starts again
    for (i = 0; i < 5; ++i) in.slice[i].frac = 0.2f, in.slice[i].rgb = i < 3 ? 0x3CBE50 : 0x2F6AEE;
    ChpwPieOf(&in, &p, &w);
    CHECK(p.c[0] == 0xFF3CBE50u && p.c[1] == GrScale(0xFF3CBE50u, 0.82f) && p.c[2] == p.c[0] && p.c[3] == 0xFF2F6AEEu && p.c[4] != p.c[3], "shaded in turns");
}
static void Texts(void)
{
    const GrMap m = MapOf(1920, 1080);
    ChpWinIn in;
    int i, k, f, a, tiny = 0;
    char what[80];
    for (i = 0; i < WT_N_ENEMIES; ++i) {
        ChpwExample(1, &in);
        sprintf_s(in.head, sizeof in.head, "WHAT %s LEAVES", kCnEnemyName[i]);
        Build(&in, &m, in.head);
        tiny += g_l.text[0].s < 1.0f;
        CHECK(!strcmp(g_l.text[0].t, in.head), "the head line is whole: \"%s\"", g_l.text[0].t);
    }
    printf("head lines: %d of %d in smaller letters\n", tiny, WT_N_ENEMIES);
    for (k = 0; k <= 47; ++k) {  // head lines of every length, with and without spaces
        for (a = 0; a < 2; ++a) {
            ChpwExample(1, &in);
            for (i = 0; i < k; ++i) in.head[i] = a && i % 7 == 6 ? ' ' : 'W';
            in.head[k] = 0, sprintf_s(what, sizeof what, "head of %d, %d", k, a);
            Build(&in, &m, what);
        }
    }
    for (k = 0; k <= CHPW_LINES; ++k)
        for (f = 0; f < 6; ++f)
            for (a = 1; a <= 23; ++a) {  // k lines with names of a letters, each kind of foot
                static const char *const kF[6][2] = { { "", "" }, { "ALL WEAPONS", "1.35 %" }, { "MONSTERS : VICTIMS", "1.5 : 1" }, { "ALLE WAFFEN ZUSAMMEN AB", "100.00 %" }, { "", "12345678901234567890123" }, { "12345678901234567890123", "12345678901234567890123" } };
                ChpwExample(1, &in);
                in.nLine = k;
                for (i = 0; i < k; ++i) memset(in.line[i].name, 'M', (size_t)a), in.line[i].name[a] = 0, in.line[i].pct = i & 1 ? 100.0f : 3.25f, in.line[i].arrow = i % 3 - 1;
                strcpy_s(in.footName, 24, kF[f][0]), strcpy_s(in.footText, 24, kF[f][1]);
                sprintf_s(what, sizeof what, "%d lines, names of %d, foot %d", k, a, f);
                Build(&in, &m, what);
                for (i = 0; i < g_l.nText; ++i)
                    if (g_l.text[i].t[0] == 'M' && g_l.text[i].t[1] == 'M' && a > 1 && k) CHECK(g_l.text[i].x + g_l.text[i].w <= CHPW_ARROW_X, "%s: a name under the arrow", what);
            }
    for (k = 0; k <= CHPW_LINES; ++k)  // v4.0.0 HUNDRED: the rows under the gap with names of every length, over each kind of foot
        for (f = 0; f < 2 * CHPW_MORE + 2; ++f)
            for (a = 1; a <= 31; ++a) {
                ChpwExample(f & 1 ? 9 : 7, &in);
                in.nLine = k, in.nMore = f / 2;
                for (i = 0; i < CHPW_MORE; ++i) memset(in.more[i].name, 'M', (size_t)a), in.more[i].name[a] = 0, strcpy_s(in.more[i].text, 24, "100.00 %"), in.more[i].rgb = i ? 0 : 0xFF6A5A;
                sprintf_s(what, sizeof what, "%d lines, %d more, names of %d", k, in.nMore, a);
                Build(&in, &m, what);
            }
    ChpwExample(7, &in), ChpwLayOut(&in, 6.0f / 7.0f, &g_l);
    CHECK(g_l.nText == 1 + 10 + 4 + 2 && !strcmp(g_l.text[11].t, "TOTAL") && g_l.text[11].c == 0xFFFF6A5Au && g_l.text[12].c == 0xFFFF6A5Au && g_l.text[13].c != 0xFFFF6A5Au, "TOTAL stands red under the gap (%d texts)", g_l.nText);
    ChpwExample(4, &in), ChpwLayOut(&in, 6.0f / 7.0f, &g_l);
    CHECK(g_l.nText == 1 + 6 + 2 && g_l.text[8].y > g_l.text[7].y + 8.0f && !strcmp(g_l.text[7].t, "MONSTERS : VICTIMS") && g_l.text[7].s == 1.0f, "the ratio stands whole in the row under its name");
    ChpwExample(2, &in), ChpwLayOut(&in, 6.0f / 7.0f, &g_l);
    CHECK(g_l.nText == 1 + 12 + 2 && g_l.text[13].y == g_l.text[14].y && g_l.text[13].c == GR_TEXT2 && g_l.text[3].c == GR_TEXT, "the foot in one row, dim beside bright lines");
}
static ChpwBig BigOf(int font, const char *s, float *drawn, char *shown)  // as chpwin.inc ChpwBigText: the width drawn
{
    BYTE e[256], c[256];
    ChpwBig b;
    int n = (int)strlen(s);
    float w;
    Encode(e, sizeof e, s);
    ChpwFitBig(&b, WfWidth(e, g_font[font], 2.5f, 128), n, 2.5f, CHPW_BIG_ROOM);
    if (shown) strcpy_s(shown, 128, s);
    if (b.cut) {
        CHECK(WfCut(e, g_font[font], b.sp, CHPW_BIG_ROOM / b.s, c, sizeof c, &w), "\"%s\" cannot be cut", s);
        memcpy(e, c, sizeof e);
        if (shown) {
            int i;
            for (i = 2; !(c[i] == 0xFF && c[i + 1] == 0xFF); ++i) shown[i - 2] = c[i] ? (char)(0x100 - c[i]) : ' ';
            shown[i - 2] = 0;
        }
        b.w = w * b.s;
    }
    *drawn = WfWidth(e, g_font[font], b.sp, 128) * b.s;
    CHECK(fabsf(*drawn - b.w) < 0.05f, "\"%s\": %.2f wide, not %.2f", s, *drawn, b.w);
    CHECK(*drawn <= CHPW_BIG_ROOM + 0.05f && b.s >= CHPW_BIG_MIN && b.s <= 1.0f && b.sp >= CHPW_BIG_SP - 1e-4f && b.sp <= 2.5f, "\"%s\": %.1f wide, size %.2f, spacing %.2f", s, *drawn, b.s, b.sp);
    return b;
}
static void Big(void)
{
    static const char *const kSuf[4] = { "kills", "pickups", "enemies", "getoeteten Gegnern" };
    char t[128];
    float d;
    int i, k, n, closer = 0, smaller = 0;
    if (!g_font[0]) {
        printf("no fontdata_kr.bin: the game's letters are NOT checked\n");
        return;
    }
    for (i = 0; i < WT_N_ITEMS + WT_N_ENEMIES; ++i) {
        const char *s = i < WT_N_ITEMS ? kCnItemName[i] : kCnEnemyName[i - WT_N_ITEMS];
        const ChpwBig b = BigOf(0, s, &d, NULL);
        CHECK(!b.cut, "\"%s\" is cut", s);
        closer += b.sp < 2.5f, smaller += b.s < 1.0f;
        if (b.s < 1.0f) printf("  %-20s spacing %.2f, size %.2f\n", s, b.sp, b.s);
        sprintf_s(t, sizeof t, "%s %s", s, s);
        BigOf(0, t, &d, NULL);
    }
    printf("names: %d of %d with closer letters, %d of them smaller\n", closer, WT_N_ITEMS + WT_N_ENEMIES, smaller);
    for (k = 0; k < 4; ++k) {  // every number: a digit's width does not depend on its neighbours, so the widths are summed
        BYTE e[128];
        float dig[10], rest, lowS = 1.0f, lowSp = 2.5f;
        int len;
        for (i = 0; i < 10; ++i) { const unsigned char c = (unsigned char)(0x100 - ('0' + i)); dig[i] = WfStep(&c, g_font[1], 2.5f, &len) / 1.25f; }
        sprintf_s(t, sizeof t, "1 in  %s", kSuf[k]), Encode(e, sizeof e, t), rest = WfWidth(e, g_font[1], 2.5f, 128);
        for (n = 1; n <= 9999999; ++n) {
            ChpwBig b;
            float w = rest;
            int q, c = 0;
            for (q = n; q; q /= 10) w += dig[q % 10], ++c;
            ChpwFitBig(&b, w, c + 6 + (int)strlen(kSuf[k]), 2.5f, CHPW_BIG_ROOM);
            if (b.w > CHPW_BIG_ROOM + 0.01f || (k < 3 && b.cut)) CHECK(0, "1 in %d %s: %.1f wide, cut %d", n, kSuf[k], b.w, b.cut);
            if (b.s < lowS) lowS = b.s;
            if (b.sp < lowSp) lowSp = b.sp;
        }
        ++g_checks;
        for (n = 1; n <= 9999999; n = n * 10 + 9) sprintf_s(t, sizeof t, "1 in %d %s", n, kSuf[k]), BigOf(1, t, &d, NULL);
        printf("odds \"%s\": spacing down to %.2f, size down to %.2f\n", kSuf[k], lowSp, lowS);
    }
}

// ---------------------------------------------------------------- the pictures: the triangles as Direct3D draws them (a pixel's middle at whole numbers), no smoothing
static unsigned char *g_pic;
static int g_pw, g_ph;
static void Raster(const GrVtx *v)
{
    const double A = 2.0 * Area(v);
    int x, y, k, x0, x1, y0, y1;
    if (!(A > 1e-9)) return;
    x0 = (int)floorf(min(v[0].x, min(v[1].x, v[2].x))), x1 = (int)ceilf(max(v[0].x, max(v[1].x, v[2].x)));
    y0 = (int)floorf(min(v[0].y, min(v[1].y, v[2].y))), y1 = (int)ceilf(max(v[0].y, max(v[1].y, v[2].y)));
    for (y = max(y0, 0); y <= min(y1, g_ph - 1); ++y)
        for (x = max(x0, 0); x <= min(x1, g_pw - 1); ++x) {
            double w[3], a = 0.0, ch[3] = { 0, 0, 0 };
            unsigned char *p = g_pic + 3 * ((size_t)y * g_pw + x);
            for (k = 0; k < 3; ++k) {
                const GrVtx *p0 = &v[(k + 1) % 3], *p1 = &v[(k + 2) % 3];
                const double dx = p1->x - p0->x, dy = p1->y - p0->y;
                w[k] = dx * (y - p0->y) - dy * (x - p0->x);
                if (w[k] < 0.0 || (w[k] == 0.0 && !(dy < 0.0 || (dy == 0.0 && dx > 0.0)))) break;  // the top-left rule
            }
            if (k < 3) continue;
            for (k = 0; k < 3; ++k) {
                a += w[k] / A * (v[k].c >> 24) / 255.0;
                ch[0] += w[k] / A * (v[k].c & 255), ch[1] += w[k] / A * (v[k].c >> 8 & 255), ch[2] += w[k] / A * (v[k].c >> 16 & 255);
            }
            for (k = 0; k < 3; ++k) p[k] = (unsigned char)(p[k] + (ch[k] - p[k]) * a + 0.5);
        }
}
static int Picture(int ex, int w, int h, const char *in, const char *out)
{
    BITMAPFILEHEADER fh;
    BITMAPINFOHEADER ih;
    const GrMap m = MapOf(w, h);
    const int pitch = (w * 3 + 3) & ~3;
    ChpWinIn c;
    FILE *f = fopen(in, "rb");
    unsigned char *row = malloc((size_t)pitch);
    char shown[2][128];
    float d;
    int y, n, i;
    if (!f || fread(&fh, sizeof fh, 1, f) != 1 || fread(&ih, sizeof ih, 1, f) != 1 || ih.biWidth != w || ih.biHeight != h || ih.biBitCount != 24) return printf("cannot read %s\n", in), 1;
    g_pic = malloc((size_t)w * h * 3), g_pw = w, g_ph = h;
    fseek(f, (long)fh.bfOffBits, SEEK_SET);
    for (y = h - 1; y >= 0; --y) fread(row, 1, (size_t)pitch, f), memcpy(g_pic + (size_t)y * w * 3, row, (size_t)w * 3);
    fclose(f);
    ChpwExample(ex, &c);
    n = ChpwBuild(&c, &m, &g_l, g_v, CHPW_MAX_VTX, &i);
    for (i = 0; i < n; i += 3) Raster(&g_v[i]);
    if (fopen_s(&f, out, "wb")) return 1;
    fh.bfOffBits = sizeof fh + sizeof ih, ih.biSize = sizeof ih, ih.biClrUsed = 0, ih.biSizeImage = (DWORD)(pitch * h), fh.bfSize = fh.bfOffBits + ih.biSizeImage;
    fwrite(&fh, sizeof fh, 1, f), fwrite(&ih, sizeof ih, 1, f);
    memset(row, 0, (size_t)pitch);
    for (y = h - 1; y >= 0; --y) memcpy(row, g_pic + (size_t)y * w * 3, (size_t)w * 3), fwrite(row, 1, (size_t)pitch, f);
    fclose(f);
    for (i = 0; i < 2; ++i) {  // font, x, y, spacing, size, colour, text (tools: the compose script draws them)
        const ChpwBig b = BigOf(i, i ? c.odds : c.name, &d, shown[i]);
        printf("B\t%d\t%d\t%.3f\t%.3f\t%.3f\t%06lX\t%s\n", i, (int)(CHPW_CX - 0.5f * b.w + 0.5f), (float)((i ? CHPW_ODDS_Y : CHPW_NAME_Y) + ChpwBigDown(i, b.s)), b.sp, b.s, i ? 0xFFFFFFul : c.nameRgb, shown[i]);
    }
    printf("P\t%d\t%d\t%.3f\t%.3f\t%.3f\t%.3f\n", c.kind, c.pic, m.ox + g_l.px * m.sx, m.oy + g_l.py * m.sy, g_l.pw * m.sx, g_l.ph * m.sy);
    return 0;
}
static void Font(const char *path)  // fontdata_kr.bin: a table of places, fonts 0 and 1
{
    FILE *f = path ? fopen(path, "rb") : NULL;
    long n;
    unsigned char *b;
    if (!f) return;
    fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
    b = malloc((size_t)n);
    if (fread(b, 1, (size_t)n, f) == (size_t)n && n > 4096) g_font[0] = b + ((DWORD *)b)[1], g_font[1] = b + ((DWORD *)b)[2];
    fclose(f);
}
int main(int argc, char **argv)
{
    if (argc == 8 && !strcmp(argv[1], "--pic")) return Font(argv[7]), Picture(atoi(argv[2]), atoi(argv[3]), atoi(argv[4]), argv[5], argv[6]);
    Font(argc > 1 ? argv[1] : NULL);
    Geometry();
    Chosen();
    Texts();
    Big();
    printf("chpwin_test: %d checks, %d failed\n", g_checks, g_fail);
    return g_fail != 0;
}
