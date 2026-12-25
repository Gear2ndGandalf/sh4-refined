// v3.86 U1: dumps what src\hudstyle_sim.h draws (built by test\build_hudstyle_test.cmd), so the sheets of tools\hudstyle_render.py are the
// dll's own shapes, text and atlas texels, drawn offline the way Direct3D 8 draws them.
// Usage: hudstyle_dump.exe <out.bin> <font.sh4font> <fontdata_kr.bin> <what>   what: a | b | c | all
//   The game's fontdata is read for its widths and kerning only and never copied.
// The file: "HSTD", then records: 'A' style, 1024 x 1024 x 4 bytes; 'F' 1024 x 1024 bytes; 'I' an image: name[32] w h batches back, then per
//   batch: style vision grey x0 y0 x1 y1 nseg n, segments {tex first grey}, vertices (28 bytes each); all ints 32-bit.
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/hudstyle_sim.h"

static FILE *g_o;
static HstVtx g_v[200000];
static HstFont g_f;
static int g_peak;
static const char *const kStyle[HSS_N] = { "Stock", "Glass", "Grunge", "Abstract", "Flat" };
static const char *const kCol[HSC_N] = { "Pink", "Cyan", "Gold", "Red", "Green", "Silver" };

static void I32(int v) { fwrite(&v, 4, 1, g_o); }
static void Image(const char *name, int w, int h, int batches, int back)
{
    char n[32];
    memset(n, 0, sizeof n), strncpy(n, name, 31);
    fputc('I', g_o), fwrite(n, 32, 1, g_o), I32(w), I32(h), I32(batches), I32(back);
}
static void Batch(const HstBatch *b, const HstLook *l, int x0, int y0, int x1, int y1)
{
    int i;
    I32(l->style), I32(l->vision), I32(l->grey), I32(x0), I32(y0), I32(x1), I32(y1), I32(b->nseg), I32(b->n);
    for (i = 0; i < b->nseg; ++i) I32(b->seg[i].tex), I32(b->seg[i].first), I32(b->seg[i].grey);
    fwrite(b->v, sizeof(HstVtx), (size_t)b->n, g_o);
    if (b->lost) printf("  %d triangles LOST\n", b->lost);
    if (b->n > g_peak) g_peak = b->n;
}
static void Look(HstLook *l, int style, int col, int vision, float fsK)
{
    HstPick p;
    p.style = style, p.colMain = p.colLine = p.colRing = col, p.opacity = 1.0f, p.bright = 0.70f;
    HstLookMake(l, &p, vision, fsK), l->cells = 1;
}

// the plus as the HUD unit will draw it (Playable Eileen's HudBuild, one still moment)
static void Strip(HstBatch *b, HstCell k, const HstXf *t, float y0, float y1, HstCol c0, HstCol c1)
{
    const float xa[3] = { -30, 30, -30 }, ya[3] = { y0, y0, y1 }, xb[3] = { 30, 30, -30 }, yb[3] = { y0, y1, y1 };
    const HstCol ca[3] = { c0, c0, c1 }, cb[3] = { c0, c1, c1 };
    HstCellTri(b, k, t, xa, ya, ca), HstCellTri(b, k, t, xb, yb, cb);
}
static void Plus(HstBatch *b, const HstLook *l, float cx, float cy, float s, float hp, float charge)
{
    HstXf t;
    const HstCell body = HstCellOf(l->style, HSA_BODY, 0), fill = HstCellOf(l->style, HSA_FILL, 0), over = HstCellOf(l->style, HSA_OVER, 0), ring = HstCellOf(l->style, HSA_RING, 0);
    const float top = 26.3f - 52.6f * hp, S = l->bright;
    const unsigned c = HstValueRgb(l, hp), cs = HbtScale(c, S);
    int i;
    t.ox = cx, t.oy = cy, t.s = s;
    if (l->style == HSS_FLAT) HstCellQuad(b, body, &t, -32, -32, 32, 32, HstC(l, HbtScale(l->glass, 0.14f), 0.62f));
    else HstCellQuad(b, body, &t, -32, -32, 32, 32, HstC(l, l->glass, 1.0f));
    if (l->style == HSS_GRUNGE) Strip(b, fill, &t, top, 31, HstC(l, HstMix(0xFFFFFFu, c, l->grey ? 1.0f : 0.35f), 1), HstC(l, HstMix(0xFFFFFFu, c, l->grey ? 1.0f : 0.35f), 1));
    else if (l->style == HSS_ABSTRACT) Strip(b, fill, &t, top, 31, HstC(l, c, 1), HstC(l, c, 1));
    else if (l->style == HSS_FLAT) {
        Strip(b, fill, &t, top, 31, HstC(l, HbtScale(cs, l->grey ? 1.0f : 0.72f), 1), HstC(l, HbtScale(cs, l->grey ? 1.0f : 0.72f), 1));
        Strip(b, HstCellOf(l->style, HSA_EXTRA, 5), &t, top, 31, HstAdd(l, HstMix(cs, 0x8CD1FFu, 0.5f), 0.6f), HstAdd(l, HstMix(cs, 0x8CD1FFu, 0.5f), 0.6f));
    } else {
        Strip(b, fill, &t, top, 31, HstC(l, cs, 1), HstC(l, HbtScale(cs, 0.8f), 1));
        Strip(b, fill, &t, top, top + 1.8f, HstAdd(l, l->hi, 0.6f), HstAdd(l, l->hi, 0));
    }
    HstCellQuad(b, over, &t, -32, -32, 32, 32, HstC(l, l->outline, 1));
    for (i = 0; i < 48; ++i) {
        const float a = 2.0f * HST_PI * (float)i / 48.0f, e = 2.0f * HST_PI * (float)(i + 1) / 48.0f, R = 46.2f;
        const float x[3] = { 0, R * sinf(a), R * sinf(e) }, y[3] = { 0, -R * cosf(a), -R * cosf(e) };
        const HstCol k = (float)i < charge * 48.0f ? HstC(l, l->ringFill, 1) : HstC(l, l->ringEmpty, 0.65f);
        const HstCol kk[3] = { k, k, k };
        HstCellTri(b, ring, &t, x, y, kk);
    }
    if (l->style == HSS_GRUNGE) {
        const HstXf e = { cx, cy, s };
        HstCellQuad(b, HstCellOf(l->style, HSA_EXTRA, 0), &e, -32, -32, 0, 0, HstAdd(l, HstMap(l, 0xFF9040u, HSR_FILL), 0.5f));
    }
}

static HstVal Val(float u, float mark, float from, float focus, float press, int off) { HstVal v; v.u = u, v.mark = mark, v.from = from, v.focus = focus, v.press = press, v.off = off; return v; }

// one column of everything: cells, ring, dials, bars, switches, chips, fields, icons, key caps, text
static void Column(HstBatch *b, const HstLook *l, float x, float y, float w, float h, float u, const char *title, float time)
{
    const float x0 = x + 10 * u, x1 = x + w - 10 * u;
    float cy, q;
    HstVal v;
    int i;
    static const char *const kKeys[5] = { "A", "Y", "F8", "LB", "Esc" };
    HstPanel(b, l, HSP_WINDOW, x, y, x + w, y + h, 0);
    HstText(b, l, &g_f, x + 0.5f * w, y + 8 * u, 24 * u, HSL_CENTRE, title, l->text, 1);
    HstGlow(b, x + 0.27f * w, y + 78 * u, 30 * u, 30 * u, HstAdd(l, l->beat, 0.3f));
    Plus(b, l, x + 0.27f * w, y + 82 * u, 0.92f * u, 0.70f, 0.6f), Plus(b, l, x + 0.73f * w, y + 82 * u, 0.92f * u, 0.18f, 1.0f);
    cy = y + 178 * u, q = 34 * u;
    v = Val(0.72f, 0.5f, 0, 1, 0, 0), HstDial(b, l, x + 0.25f * w, cy, q, &v), HstText(b, l, &g_f, x + 0.25f * w, cy - HstTextMid(&g_f, 20 * u), 20 * u, HSL_CENTRE, "72 %", l->text, 1);
    v = Val(0.30f, 0.5f, 0.5f, 0, 0, 0), HstDial(b, l, x + 0.75f * w, cy, q, &v), HstText(b, l, &g_f, x + 0.75f * w, cy - HstTextMid(&g_f, 20 * u), 20 * u, HSL_CENTRE, "-20", l->text, 1);
    HstText(b, l, &g_f, x + 0.25f * w, cy + 36 * u, 18 * u, HSL_CENTRE, "Damage", l->text, 1), HstText(b, l, &g_f, x + 0.75f * w, cy + 36 * u, 18 * u, HSL_CENTRE, "Two-sided", l->textDim, 1);
    cy = y + 252 * u;
    for (i = 0; i < 3; ++i, cy += 30 * u) {
        const float rf = i == 1 ? 1.0f : 0.0f;
        HstPanel(b, l, HSP_ROW, x0 - 4 * u, cy - 15 * u, x1 + 4 * u, cy + 15 * u, rf);
        HstText(b, l, &g_f, x0 + 6 * u, cy - HstTextMid(&g_f, 18 * u), 18 * u, HSL_LEFT, i == 0 ? "Health" : i == 1 ? "Chosen" : "Greyed", i == 2 ? l->textOff : l->text, 1);
        v = Val(i == 0 ? 0.62f : i == 1 ? 0.35f : 0.8f, i == 0 ? 1.0f : 0.5f, 0, rf, 0, i == 2);
        HstBar(b, l, x0 + 74 * u, HstRound(cy - 3.5f * u), x1 - 14 * u, HstRound(cy + 3.5f * u), 1, &v);
    }
    cy += 2 * u;
    HstSwitch(b, l, x0 + 4 * u, cy - 11 * u, 22 * u, 1, 0, 0), HstSwitch(b, l, x0 + 60 * u, cy - 11 * u, 22 * u, 0, 0, 0), HstSwitch(b, l, x0 + 116 * u, cy - 11 * u, 22 * u, 1, 1, 0);
    HstSwitch(b, l, x0 + 172 * u, cy - 11 * u, 22 * u, 1, 0, 1);
    cy += 30 * u;
    HstPanel(b, l, HSP_CHIP, x0, cy - 12 * u, x0 + 62 * u, cy + 12 * u, 0), HstText(b, l, &g_f, x0 + 31 * u, cy - HstTextMid(&g_f, 17 * u), 17 * u, HSL_CENTRE, "Chip", l->textDim, 1);
    HstPanel(b, l, HSP_CHIP_ON, x0 + 68 * u, cy - 12 * u, x0 + 130 * u, cy + 12 * u, 0), HstText(b, l, &g_f, x0 + 99 * u, cy - HstTextMid(&g_f, 17 * u), 17 * u, HSL_CENTRE, "On", l->onAccent, 1);
    HstPanel(b, l, HSP_FIELD, x0 + 136 * u, cy - 12 * u, x1, cy + 12 * u, 0), HstArrow(b, l, x0 + 146 * u, cy, 13 * u, -1, 0, 0), HstArrow(b, l, x1 - 10 * u, cy, 13 * u, 1, 1, 0);
    HstText(b, l, &g_f, 0.5f * (x0 + 136 * u + x1), cy - HstTextMid(&g_f, 17 * u), 17 * u, HSL_CENTRE, "Near", l->text, 1);
    cy += 34 * u;
    for (i = 0; i < HSI_N; ++i) HstIcon(b, i, x0 + 14 * u + (float)(i & 7) * (w - 48 * u) / 7.0f, cy + (float)(i >> 3) * 30 * u, 22 * u, HstC(l, i == 2 ? l->accent : l->text, 1));
    cy += 62 * u;
    for (q = x0 + 12 * u, i = 0; i < 5; ++i) { const float kw = HstKeyCapW(&g_f, 21 * u, kKeys[i]); HstKeyCap(b, l, &g_f, q + 0.5f * kw, cy, 21 * u, kKeys[i]), q += kw + 9 * u; }
    cy += 16 * u;
    HstText(b, l, &g_f, x0, cy, 18 * u, HSL_LEFT, "good", l->good, 1), HstText(b, l, &g_f, x0 + 46 * u, cy, 18 * u, HSL_LEFT, "careful", l->warn, 1), HstText(b, l, &g_f, x0 + 104 * u, cy, 18 * u, HSL_LEFT, "danger", l->danger, 1);
    HstStroke(b, l, x1, cy + 5 * u, 9 * u, HSL_RIGHT, "PLAYER", l->text, 1);
    cy += 20 * u;
    HstText(b, l, &g_f, x0, cy, 11 * u, HSL_LEFT, "small: 5 x 7, 100 %", l->text, 1);
    HstText(b, l, &g_f, x0, cy + 13 * u, 16 * u, HSL_LEFT, "secondary words 0123", l->textDim, 1);
    HstPanel(b, l, HSP_TIP, x1 - 62 * u, cy + 1 * u, x1, cy + 27 * u, 0), HstText(b, l, &g_f, x1 - 31 * u, cy + 14 * u - HstTextMid(&g_f, 16 * u), 16 * u, HSL_CENTRE, "Tip", l->text, 1);
    HstOverlay(b, l, x, y, x + w, y + h, time);
}

// (c) the mocked menu page: the numbers of the menu plan (INV_MHOST.md section 6, MfLayout)
static void Menu(int W, int H, int style, int col, int vision, const char *name)
{
    static const int kIcon[9] = { HSI_HEART, HSI_ITEMS, HSI_ENEMY, HSI_CAMERA, HSI_PICTURE, HSI_TRAVEL, HSI_HAND, HSI_FRIEND, HSI_SETTINGS };
    static const char *const kRow[8] = { "Health", "Full health", "Game speed", "No damage", "Invisible", "Regeneration", "Size", "Stamina" };
    static const char *const kVal[8] = { "72 %", "100", "85 %", "", "", "Slow", "x 1.2", "" };
    HstBatch b;
    HstLook l;
    HstVal v;
    const float u = (float)H / 720.0f, m = 16 * u, ww = 500 * u, wh = 652 * u, x0 = floorf((float)W - m - ww + 0.5f), y0 = floorf(((float)H - wh) * 0.5f + 0.5f), x1 = x0 + ww, y1 = y0 + wh;
    const float th = 24 * u, cx0 = x0 + 78 * u, cx1 = x1 - 20 * u;
    float y, x;
    int i;
    Look(&l, style, col, vision, 1.0f);
    HstBegin(&b, g_v, HST_VTX_MENU, (float)W, (float)H);
    HstPanel(&b, &l, HSP_WINDOW, x0, y0, x1, y1, 0), HstPanel(&b, &l, HSP_RAIL, x0 + 2 * u, y0 + 2 * u, x0 + 58 * u, y1 - 2 * u, 0);
    for (i = 0; i < 9; ++i) {
        const float iy = y0 + (36 + 50 * (float)i) * u;
        if (i == 0) HstPanel(&b, &l, HSP_ROW, x0 + 7 * u, iy - 21 * u, x0 + 53 * u, iy + 21 * u, 1);
        HstIcon(&b, kIcon[i], x0 + 30 * u, iy, 24 * u, HstC(&l, i == 0 ? l.text : l.textDim, 1));
    }
    HstText(&b, &l, &g_f, cx0, y0 + 11 * u, 35 * u, HSL_LEFT, "Henry", l.text, 1);
    x = HstText(&b, &l, &g_f, cx1 - 30 * u, y0 + 20 * u, 20 * u, HSL_RIGHT, "paused", l.textDim, 1);
    HstIcon(&b, HSI_CLOSE, cx1 - 8 * u, y0 + 32 * u, 18 * u, HstC(&l, l.textDim, 1));
    y = y0 + (56 + 56) * u;
    for (i = 0; i < 2; ++i) {
        const float cx = cx0 + (cx1 - cx0) * (i ? 0.73f : 0.27f);
        v = Val(i ? 0.17f : 0.62f, i ? 0.33f : 0.33f, 0, 0, 0, 0), HstDial(&b, &l, cx, y, 44 * u, &v);
        HstText(&b, &l, &g_f, cx, y - HstTextMid(&g_f, 27 * u), 27 * u, HSL_CENTRE, i ? "x 0.5" : "x 1.75", l.text, 1);
        HstTextFit(&b, &l, &g_f, cx, y + 46 * u, 23 * u, HSL_CENTRE, i ? "Damage taken" : "Damage dealt", l.text, 1, 150 * u);
    }
    y = y0 + 196 * u;
    HstClip(&b, x0, y, x1, y1 - 84 * u);
    for (i = 0; i < 8; ++i, y += 42 * u) {
        const int sel = i == 0, off = i == 7;
        const float cy = y + 21 * u, ty = cy - HstTextMid(&g_f, th);
        const unsigned tc = off ? l.textOff : l.text;
        HstPanel(&b, &l, HSP_ROW, cx0 - 8 * u, y, cx1 + 8 * u, y + 42 * u, sel ? 1.0f : 0.0f);
        HstTextFit(&b, &l, &g_f, cx0 + 4 * u, ty, th, HSL_LEFT, kRow[i], tc, 1, i == 7 ? 300 * u : 138 * u);
        if (i < 3 || i == 6) {
            v = Val(i == 0 ? 0.72f : i == 1 ? 0.5f : i == 2 ? 0.38f : 0.44f, i == 0 ? 1.0f : i == 1 ? 0.5f : i == 2 ? 0.45f : 0.4f, 0, sel ? 1.0f : 0.0f, 0, 0);
            HstBar(&b, &l, cx0 + 148 * u, HstRound(cy - 4 * u), cx1 - 74 * u, HstRound(cy + 4 * u), 1, &v);
            HstText(&b, &l, &g_f, cx1, ty, th, HSL_RIGHT, kVal[i], tc, 1);
        } else if (i == 3 || i == 4) HstSwitch(&b, &l, cx1 - 48 * u, cy - 12 * u, 24 * u, i == 3 ? 1.0f : 0.0f, 0, 0);
        else if (i == 5) {
            const float w = HstTextW(&g_f, kVal[i], th);
            HstArrow(&b, &l, cx1 - 7 * u, cy, 15 * u, 1, 0, 0), HstText(&b, &l, &g_f, cx1 - 22 * u, ty, th, HSL_RIGHT, kVal[i], l.text, 1), HstArrow(&b, &l, cx1 - 22 * u - w - 15 * u, cy, 15 * u, -1, 0, 0);
        } else {
            HstIcon(&b, HSI_LOCK, cx1 - 62 * u, cy, 17 * u, HstC(&l, l.textOff, 1)), HstSwitch(&b, &l, cx1 - 48 * u, cy - 12 * u, 24 * u, 0, 0, 1);
        }
    }
    HstClipOff(&b);
    y = y1 - 84 * u;
    HstRect(&b, cx0 - 8 * u, HstRound(y), cx1 + 8 * u, HstRound(y) + HstRound(b.px), HstC(&l, l.line, 0.7f), HstC(&l, l.line, 0.7f));
    HstTextFit(&b, &l, &g_f, cx0, y + 7 * u, 21 * u, HSL_LEFT, "Drag the bar, or use left and right. Works at once.", l.textDim, 1, cx1 - cx0);
    for (x = cx0, i = 0; i < 4; ++i) {
        static const char *const kK[4] = { "A", "Y", "LB", "B" }, *const kT[4] = { "Change", "Reset", "Page", "Close" };
        const float kh = 22 * u, kw = HstKeyCapW(&g_f, kh, kK[i]), cy = y1 - 27 * u;
        HstKeyCap(&b, &l, &g_f, x + 0.5f * kw, cy, kh, kK[i]);
        x += kw + 6 * u, x += HstText(&b, &l, &g_f, x, cy - HstTextMid(&g_f, 20 * u), 20 * u, HSL_LEFT, kT[i], l.text, 1) + 16 * u;
    }
    HstOverlay(&b, &l, x0, y0, x1, y1, 2.2f);
    Plus(&b, &l, 62 * u, 66 * u, 1.05f * u, 0.72f, 0.45f);
    Image(name, W, H, 1, vision), Batch(&b, &l, 0, 0, W, H);
    printf("%-24s %4d x %4d: %d vertices, %d segments, lost %d\n", name, W, H, b.n, b.nseg, b.lost);
}

int main(int argc, char **argv)
{
    static unsigned row[1024];
    static unsigned char cov[1024];
    unsigned char *font, *fd;
    const char *what = argc > 4 ? argv[4] : "all";
    FILE *f;
    int s, c, y, n;
    char nm[32];
    if (argc < 4 || (g_o = fopen(argv[1], "wb")) == NULL) return 2;
    font = malloc(8000000), fd = malloc(8000000);
    if (!font || !fd || !(f = fopen(argv[2], "rb"))) return 3;
    n = (int)fread(font, 1, 8000000, f), fclose(f);
    if (n < 64 || memcmp(font, "SH4F", 4) || !(f = fopen(argv[3], "rb"))) return 4;
    fread(fd, 1, 8000000, f), fclose(f);
    HstFontMeasure(font + 64 + 240, &g_f);           // font 0 comes first: header 64, its own header 240 (16 + 224)
    memcpy(g_f.width, fd + *(unsigned *)(fd + 4) + 0x10, 0xE0), memcpy(g_f.kern, fd + *(unsigned *)(fd + 4) + 0xF0, 0xE0);
    printf("font: ready %d, base %.2f, cap %.2f\n", g_f.ready, g_f.base, g_f.cap);
    fwrite("HSTD", 4, 1, g_o), fputc('F', g_o);
    for (y = 0; y < 1024; ++y) HstFontRow(font + 64 + 240, y, cov), fwrite(cov, 1, 1024, g_o);
    for (s = 1; s < HSS_N; ++s) {
        fputc('A', g_o), I32(s);
        for (y = 0; y < 1024; ++y) HstAtlasRow(s, y, row), fwrite(row, 4, 1024, g_o);
    }
    if (strchr(what, 'a'))
        for (s = 1; s < HSS_N; ++s) {
            sprintf(nm, "a_%s_6colours", kStyle[s]), Image(nm, 1560, 600, HSC_N, 0);
            for (c = 0; c < HSC_N; ++c) {
                HstBatch b;
                HstLook l;
                char t[32];
                Look(&l, s, c, HBT_STOCK, 1), HstBegin(&b, g_v, 200000, 1560, 600);
                sprintf(t, "%s %s", kStyle[s], kCol[c]), b.h = 720, HstClipOff(&b);
                Column(&b, &l, (float)(c * 260 + 14), 12, 232, 576, 1, t, 0);
                Batch(&b, &l, c * 260, 0, c * 260 + 260, 600);
            }
        }
    if (strchr(what, 'b'))
        for (s = 1; s < HSS_N; ++s) {
            static const char *const kN[8] = { "Stock", "Thermal", "Spirit", "Night Vision", "Night Mono", "Infrared", "Memo Sketch", "Red Remains" };
            sprintf(nm, "b_%s_8looks", kStyle[s]), Image(nm, 2080, 600, 8, 0);
            for (c = 0; c < 8; ++c) {
                HstBatch b;
                HstLook l;
                Look(&l, s, HSC_PINK, c == 7 ? HBT_MONO : c, 1), HstBegin(&b, g_v, 200000, 2080, 600);
                b.h = 720, HstClipOff(&b);
                Column(&b, &l, (float)(c * 260 + 14), 12, 232, 576, 1, kN[c], 1.7f);
                if (c == 7) l.vision = 7;             // (the renderer's backdrop only)
                Batch(&b, &l, c * 260, 0, c * 260 + 260, 600);
            }
        }
    if (strchr(what, 'c')) {
        Menu(1280, 720, HSS_GLASS, HSC_PINK, 0, "c_menu_glass_pink_720"), Menu(2560, 1440, HSS_GLASS, HSC_PINK, 0, "c_menu_glass_pink_1440");
        Menu(640, 480, HSS_GLASS, HSC_PINK, 0, "c_menu_glass_pink_480");
    }
    if (strchr(what, 'd')) {                          // beyond the brief: the page in the other styles and under every look
        Menu(1280, 720, HSS_GRUNGE, HSC_RED, 0, "d_menu_grunge_red_720"), Menu(1280, 720, HSS_ABSTRACT, HSC_CYAN, 0, "d_menu_abstract_cyan_720");
        Menu(1280, 720, HSS_FLAT, HSC_GOLD, 0, "d_menu_flat_gold_720"), Menu(1280, 720, HSS_GLASS, HSC_PINK, HBT_THERMAL, "d_menu_thermal_720");
        Menu(1280, 720, HSS_GLASS, HSC_PINK, HBT_SPIRIT, "d_menu_spirit_720"), Menu(1280, 720, HSS_GLASS, HSC_PINK, HBT_NV, "d_menu_nv_720");
        Menu(1280, 720, HSS_GLASS, HSC_PINK, HBT_MONO, "d_menu_mono_720"), Menu(1280, 720, HSS_GLASS, HSC_PINK, HBT_SKETCH, "d_menu_sketch_720");
        Menu(640, 480, HSS_GRUNGE, HSC_SILVER, HBT_MONO, "d_menu_grunge_mono_480"), Menu(1280, 720, HSS_GLASS, HSC_PINK, HBT_IR, "d_menu_ir_720");
    }
    fputc('E', g_o), fclose(g_o);
    printf("peak %d vertices\n", g_peak);
    return 0;
}
