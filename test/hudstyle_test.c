// v3.86 U1: native test of src\hudstyle_sim.h (build_hudstyle_test.cmd). No game, no Direct3D.
//   1 the batch: counted losses, segments, the white texel, the clip, NaN and empty shapes   2 the looks: contrast on what is really
//   drawn, six colours apart, value shapes   3 text   4 widgets: hit tests, budgets   5 the atlas and the font sheet   6 the pure rule
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../src/hudstyle_sim.h"

static int g_bad, g_n;
static void Ok(int c, const char *what, double a, double b)
{
    ++g_n;
    if (!c && ++g_bad <= 40) printf("  FAIL %s (%g, %g)\n", what, a, b);
}
#define OK(c) Ok(!!(c), #c, 0, 0)
#define OK2(c, a, b) Ok(!!(c), #c, a, b)

static HstVtx g_v[60000];
static HstFont g_f;
static unsigned *g_atlas[HSS_N];
static const char *const kS[HSS_N] = { "Stock", "Glass", "Grunge", "Abstract", "Flat" };
static const char *const kL[HBT_N] = { "stock", "thermal", "spirit", "nv", "mono", "ir", "sketch" };

static void Look(HstLook *l, int style, int col, int vision)
{
    HstPick p;
    p.style = style, p.colMain = p.colLine = p.colRing = col, p.opacity = 1.0f, p.bright = 0.70f;
    HstLookMake(l, &p, vision, 1.0f), l->cells = 1;
}
static HstVal Val(float u, float mark, float from, float focus, float press, int off) { HstVal v; v.u = u, v.mark = mark, v.from = from, v.focus = focus, v.press = press, v.off = off; return v; }
static void FontMake(void)                            // stand-in metrics (the game's are read at run time only)
{
    int i;
    g_f.ready = 1, g_f.lineH = 32, g_f.base = 26.25f, g_f.cap = 15.25f;
    for (i = 0; i < 0xE0; ++i) g_f.width[i] = (unsigned char)(8 + i * 7 % 10), g_f.kern[i] = (unsigned char)(i % 5 == 0 ? 0xF1 : 0);
}
static int Sound(const HstBatch *b)                   // the batch's own rules
{
    int i;
    if (b->n % 3 || b->n > b->max || b->nseg > HST_SEG_MAX || (b->n > 0) != (b->nseg > 0)) return 0;
    for (i = 0; i < b->nseg; ++i) {
        const int end = i + 1 < b->nseg ? b->seg[i + 1].first : b->n;
        if (b->seg[i].first % 3 || b->seg[i].first >= end || (i == 0 && b->seg[i].first)) return 0;
        if (b->seg[i].tex < 0 || b->seg[i].tex >= HST_N) return 0;
    }
    for (i = 0; i < b->n; ++i) {
        const HstVtx *v = &b->v[i];
        if (!HstFin(v->x) || !HstFin(v->y) || !HstFin(v->u) || !HstFin(v->v) || v->rhw != 1.0f) return 0;
        if (v->x < b->cx0 - 0.51f || v->x > b->cx1 - 0.49f || v->y < b->cy0 - 0.51f || v->y > b->cy1 - 0.49f) return 0;
    }
    return 1;
}

// what the triangles leave at one pixel over a background: the real blend, nearest texel
static void Under(const HstBatch *b, const HstLook *l, float px, float py, float rgb[3])
{
    int i, s, k;
    for (s = 0; s < b->nseg; ++s) {
        const int end = s + 1 < b->nseg ? b->seg[s + 1].first : b->n;
        for (i = b->seg[s].first; i < end; i += 3) {
            const HstVtx *a = &b->v[i], *c = a + 1, *d = a + 2;
            float ar, wa, wc, wd, t[4] = { 1, 1, 1, 1 }, q[4];
            if ((a->x > px && c->x > px && d->x > px) || (a->x < px && c->x < px && d->x < px) || (a->y > py && c->y > py && d->y > py) || (a->y < py && c->y < py && d->y < py)) continue;
            ar = (c->x - a->x) * (d->y - a->y) - (c->y - a->y) * (d->x - a->x);
            if (fabsf(ar) < 1e-6f) continue;
            wc = ((px - a->x) * (d->y - a->y) - (py - a->y) * (d->x - a->x)) / ar, wd = ((c->x - a->x) * (py - a->y) - (c->y - a->y) * (px - a->x)) / ar, wa = 1 - wc - wd;
            if (wa < 0 || wc <= 0 || wd <= 0) continue;
            if (b->seg[s].tex == HST_ATLAS && g_atlas[l->style]) {
                const int u = (int)HstClampF((wa * a->u + wc * c->u + wd * d->u) * 1024.0f, 0, 1023), v = (int)HstClampF((wa * a->v + wc * c->v + wd * d->v) * 1024.0f, 0, 1023);
                const unsigned x = g_atlas[l->style][v * 1024 + u];
                t[0] = (x >> 16 & 255) / 255.0f, t[1] = (x >> 8 & 255) / 255.0f, t[2] = (x & 255) / 255.0f, t[3] = (x >> 24) / 255.0f;
                if (l->grey) t[0] = t[1] = t[2] = 0.299f * t[0] + 0.587f * t[1] + 0.114f * t[2];
            }
            for (k = 0; k < 4; ++k) {
                const int sh = k == 0 ? 16 : k == 1 ? 8 : k == 2 ? 0 : 24;
                q[k] = (wa * (a->c >> sh & 255) + wc * (c->c >> sh & 255) + wd * (d->c >> sh & 255)) / 255.0f * t[k];
            }
            for (k = 0; k < 3; ++k) rgb[k] = HstSat(q[k] + rgb[k] * (1 - q[3]));
        }
    }
}
static unsigned Rgb(const float c[3]) { return (unsigned)(c[0] * 255 + .5f) << 16 | (unsigned)(c[1] * 255 + .5f) << 8 | (unsigned)(c[2] * 255 + .5f); }
static void Lab(unsigned c, float o[3])
{
    const float r = HstLin(c >> 16), g = HstLin(c >> 8), b = HstLin(c);
    float x = (0.4124f * r + 0.3576f * g + 0.1805f * b) / 0.9505f, y = 0.2126f * r + 0.7152f * g + 0.0722f * b, z = (0.0193f * r + 0.1192f * g + 0.9505f * b) / 1.089f;
    x = x > 0.008856f ? powf(x, 1 / 3.0f) : 7.787f * x + 16 / 116.0f, y = y > 0.008856f ? powf(y, 1 / 3.0f) : 7.787f * y + 16 / 116.0f, z = z > 0.008856f ? powf(z, 1 / 3.0f) : 7.787f * z + 16 / 116.0f;
    o[0] = 116 * y - 16, o[1] = 500 * (x - y), o[2] = 200 * (y - z);
}
static float DE(unsigned a, unsigned b)
{
    float p[3], q[3];
    Lab(a, p), Lab(b, q);
    return sqrtf((p[0] - q[0]) * (p[0] - q[0]) + (p[1] - q[1]) * (p[1] - q[1]) + (p[2] - q[2]) * (p[2] - q[2]));
}

static void TestBatch(void)
{
    HstBatch b;
    HstLook l;
    int i, before;
    const float nan = sqrtf(-1.0f), big = -logf(0.0f);
    HstVal v = Val(0.5f, 0.5f, 0, 1, 1, 0);
    Look(&l, HSS_GLASS, 0, 0);
    HstBegin(&b, g_v, 300, 1280, 720);
    g_v[300].x = 12345.0f;
    OK(b.n == 0 && b.nseg == 0 && b.lost == 0 && b.px == 1.0f && b.cx1 == 1280 && b.cy1 == 720);
    for (i = 0; i < 40; ++i) HstPanel(&b, &l, HSP_WINDOW, 100, 100, 500, 500, 1);
    OK(b.n <= 300 && b.n > 290 && b.lost > 0 && Sound(&b)), OK(g_v[300].x == 12345.0f);
    HstBegin(&b, g_v, 60000, 1280, 720), OK(b.lost == 0);
    for (i = 0; i < 300; ++i) HstUserQuad(&b, &g_v[i], 0, 10, 10, 30, 30, 0, 0, 1, 1, 0xFFFFFFFFu);   // a new texture each time
    OK2(b.nseg == HST_SEG_MAX && b.lost == (300 - HST_SEG_MAX) * 2, b.nseg, b.lost), OK(Sound(&b));
    HstBegin(&b, g_v, 60000, 1280, 720);
    HstIcon(&b, HSI_HEART, 50, 50, 24, 0xFFFFFFFFu), HstRect(&b, 5, 5, 20, 20, 0xFFFFFFFFu, 0xFFFFFFFFu), OK(b.nseg == 1);       // plain: the atlas's white
    HstText(&b, &l, &g_f, 100, 100, 24, HSL_LEFT, "abc", 0xFFFFFF, 1), HstRect(&b, 5, 5, 20, 20, 0xFFFFFFFFu, 0xFFFFFFFFu), OK2(b.nseg == 2, b.nseg, 0), OK(Sound(&b));
    i = b.n - 1, OK(g_v[i].u * 1024 >= HST_FT_WX && g_v[i].v * 1024 < 64);                                                    // and the font sheet's
    // nothing to draw
    HstBegin(&b, g_v, 60000, 1280, 720);
#define NONE(e) do { before = b.n; e; Ok(b.n == before, "draws nothing: " #e, b.n - before, 0); } while (0)
    NONE(HstRect(&b, nan, 0, 10, 10, ~0u, ~0u)); NONE(HstRect(&b, 0, 0, 10, nan, ~0u, ~0u)); NONE(HstRect(&b, 10, 10, 10, 20, ~0u, ~0u)); NONE(HstRect(&b, 20, 10, 10, 20, ~0u, ~0u));
    NONE(HstRRect(&b, 0, 0, big, 10, 4, ~0u, ~0u)); NONE(HstRRect(&b, 10, 10, 10, 10, 4, ~0u, ~0u)); NONE(HstDisc(&b, nan, 5, 5, ~0u, ~0u)); NONE(HstDisc(&b, 5, 5, 0, ~0u, ~0u)); NONE(HstDisc(&b, 5, 5, nan, ~0u, ~0u));
    NONE(HstRing(&b, 50, 50, 10, 20, 1, 1, ~0u, ~0u)); NONE(HstRing(&b, 50, 50, 10, nan, 0, 1, ~0u, ~0u)); NONE(HstRing(&b, 50, 50, 10, 20, nan, 1, ~0u, ~0u)); NONE(HstLine(&b, 5, 5, nan, 5, 2, ~0u, ~0u));
    NONE(HstLine(&b, 5, 5, 5, 5, 2, ~0u, ~0u)); NONE(HstGlow(&b, nan, 5, 5, 5, ~0u)); NONE(HstGlow(&b, 5, 5, 0, 5, ~0u)); NONE(HstIcon(&b, -1, 50, 50, 24, ~0u)); NONE(HstIcon(&b, HSI_N, 50, 50, 24, ~0u));
    NONE(HstIcon(&b, 0, nan, 50, 24, ~0u)); NONE(HstUserQuad(&b, NULL, 0, 0, 0, 9, 9, 0, 0, 1, 1, ~0u)); NONE(HstPanel(&b, &l, HSP_WINDOW, 0, 0, nan, 50, 0)); NONE(HstPanel(&b, &l, HSP_ROW, 50, 0, 50, 50, 1));
    NONE(HstDial(&b, &l, nan, 50, 40, &v)); NONE(HstDial(&b, &l, 50, 50, nan, &v)); NONE(HstBar(&b, &l, nan, 5, 50, 9, 1, &v)); NONE(HstSwitch(&b, &l, 5, nan, 20, 1, 0, 0)); NONE(HstArrow(&b, &l, nan, 5, 12, 1, 0, 0));
    NONE(HstKeyCap(&b, &l, &g_f, nan, 5, 20, "A")); NONE(HstKeyCap(&b, &l, &g_f, 50, 50, 20, NULL)); NONE(HstText(&b, &l, &g_f, 50, 50, 20, 0, NULL, 0, 1)); NONE(HstText(&b, &l, &g_f, 50, 50, 20, 0, "", 0, 1));
    NONE(HstText(&b, &l, &g_f, nan, 50, 20, 0, "a", 0, 1)); NONE(HstText(&b, &l, &g_f, 50, 50, nan, 0, "a", 0, 1)); NONE(HstStroke(&b, &l, 50, nan, 9, 0, "A", 0, 1)); NONE(HstStroke(&b, &l, 50, 50, 9, 0, NULL, 0, 1));
    NONE(HstOverlay(&b, &l, 0, 0, 50, 50, 1)); NONE(HstTextFit(&b, &l, &g_f, 50, 50, 20, 0, "abc", 0, 1, 0));
    v.u = nan, v.mark = nan, v.focus = nan, v.press = nan, v.from = nan;
    HstDial(&b, &l, 50, 50, 40, &v), HstBar(&b, &l, 5, 5, 90, 12, 1, &v), HstSwitch(&b, &l, 5, 5, 20, nan, nan, 0), OK(Sound(&b) && b.n > 0);
    // the clip cuts everything
    for (i = HSS_GLASS; i < HSS_N; ++i) {
        int k;
        for (k = 0; k < HBT_N; ++k) {
            float full;
            Look(&l, i, k % HSC_N, k), v = Val(0.6f, 0.4f, 0, 1, 1, 0);
            HstBegin(&b, g_v, 60000, 1280, 720), HstClip(&b, 200.5f, 150, 420, 333.25f);
            HstPanel(&b, &l, HSP_WINDOW, 100, 100, 600, 600, 0), HstDial(&b, &l, 210, 160, 44, &v), HstBar(&b, &l, 150, 320, 500, 340, 1, &v), HstSwitch(&b, &l, 400, 200, 24, 1, 1, 0);
            HstText(&b, &l, &g_f, 150, 320, 30, HSL_LEFT, "Everything is cut here", l.text, 1), HstIcon(&b, 3, 420, 250, 40, ~0u), HstKeyCap(&b, &l, &g_f, 200, 240, 24, "LB"), HstOverlay(&b, &l, 100, 100, 600, 600, 3);
            HstStroke(&b, &l, 190, 210, 30, HSL_LEFT, "PLAYER", l.text, 1);
            Ok(Sound(&b) && b.n > 0 && !b.lost, "clip", i, k);
            full = b.cx0, HstClip(&b, 700, 700, 600, 600), before = b.n, HstRect(&b, 0, 0, 1280, 720, ~0u, ~0u), OK(b.n == before && full == 200.5f), HstClipOff(&b);
        }
    }
    HstClip(&b, -50, -50, 5000, 5000), OK(b.cx0 == 0 && b.cy0 == 0 && b.cx1 == 1280 && b.cy1 == 720);
    // a rectangle on whole pixels is exactly itself
    { float c[3] = { 0, 0, 0 }, d[3] = { 0, 0, 0 };
      Look(&l, HSS_FLAT, 0, 0), HstBegin(&b, g_v, 60000, 1280, 720), HstRect(&b, 10, 10, 20, 20, 0xFFFFFFFFu, 0xFFFFFFFFu), HstRRect(&b, 40, 10, 60, 30, 6, 0xFFFFFFFFu, 0xFFFFFFFFu);
      l.style = HSS_STOCK, Under(&b, &l, 10, 10, c), Under(&b, &l, 9, 12, d), OK2(c[0] > 0.99f && d[0] < 0.01f, c[0], d[0]);
      c[0] = d[0] = 0, Under(&b, &l, 40.01f, 20, c), Under(&b, &l, 40, 10, d), OK2(c[0] > 0.97f && d[0] < 0.2f, c[0], d[0]); }
}

static void TestLooks(void)
{
    HstBatch b;
    HstLook l;
    int s, c, k, i, j, w;
    float lo[8] = { 99, 99, 99, 99, 99, 99, 99, 99 };
    static const char *const kW[8] = { "text on the window", "second text", "text on the chosen row", "text on a field", "text in a tip", "second text on a chip", "text on a lit chip", "icons on the rail" };
    for (s = HSS_GLASS; s < HSS_N; ++s) for (k = 0; k < HBT_N; ++k) for (c = 0; c < (k ? 1 : HSC_N); ++c) {
        float m[8] = { 99, 99, 99, 99, 99, 99, 99, 99 };
        Look(&l, s, c, k);
        for (w = 0; w < 8; ++w) {
            HstBegin(&b, g_v, 60000, 1280, 720);
            if (w != 4) HstPanel(&b, &l, HSP_WINDOW, 700, 34, 1200, 686, 0);
            if (w == 2) for (i = 0; i < 13; ++i) HstPanel(&b, &l, HSP_ROW, 720, 100.0f + 42 * i, 1180, 142.0f + 42 * i, 1);
            if (w == 3) HstPanel(&b, &l, HSP_FIELD, 720, 100, 1180, 660, 0);
            if (w == 4) HstPanel(&b, &l, HSP_TIP, 700, 34, 1200, 686, 0);
            if (w == 5) HstPanel(&b, &l, HSP_CHIP, 720, 100, 1180, 660, 0);
            if (w == 6) HstPanel(&b, &l, HSP_CHIP_ON, 720, 100, 1180, 660, 0);
            if (w == 7) HstPanel(&b, &l, HSP_RAIL, 720, 60, 1180, 660, 0);
            for (i = 0; i < 24; ++i) for (j = 0; j < 24; ++j) {
                float d[3], e[3] = { 0, 0, 0 };
                const float x = 736 + (w < 2 || w == 4 ? -24.0f : 16.0f) + i * (w < 2 || w == 4 ? 20.4f : 17.6f), y = (w < 2 || w == 4 ? 52.0f : 116.0f) + j * (w < 2 || w == 4 ? 26.7f : 22.9f);
                const unsigned t = w == 1 || w == 5 || w == 7 ? l.textDim : w == 6 ? l.onAccent : l.text;
                float q;
                d[0] = d[1] = d[2] = 1.0f, Under(&b, &l, x, y, d), Under(&b, &l, x, y, e);
                q = HstMinF(HstContrast(t, Rgb(d)), HstContrast(t, Rgb(e)));
                if (q < m[w]) m[w] = q;
            }
            if (m[w] < (w == 7 ? 3.0f : 4.5f)) { char z[96]; sprintf(z, "contrast %s, %s %s colour %d", kW[w], kS[s], kL[k], c), Ok(0, z, m[w], 4.5); } else ++g_n;
            if (m[w] < lo[w]) lo[w] = m[w];
        }
        // the fill apart from the empty track, the chosen row apart from the others, greyed words apart from normal ones
        Ok(HstContrast(l.accent, l.track) >= 1.9f, "fill on track", s * 100 + k * 10 + c, HstContrast(l.accent, l.track));
        Ok(HstLight(l.text) != HstLight(l.textOff) && HstContrast(l.text, l.panel1) / HstContrast(l.textOff, l.panel1) >= 2.0f, "greyed words", s * 100 + k, HstContrast(l.text, l.textOff));
        Ok(HstContrast(l.textOff, HstMix(l.panel0, l.panel1, 0.5f)) >= 1.9f, "greyed words still there", s * 100 + k, HstContrast(l.textOff, HstMix(l.panel0, l.panel1, 0.5f)));
        for (i = 0; i < 3; ++i) { const unsigned z = i == 0 ? l.good : i == 1 ? l.warn : l.danger; Ok(HstContrast(z, HstMix(l.panel0, l.panel1, 0.5f)) >= 4.0f, "state words", s * 100 + k * 10 + i, HstContrast(z, HstMix(l.panel0, l.panel1, 0.5f))); }
        Ok(l.style == s && l.vision == k && l.grey == (k != 0) && l.a == 1.0f, "look", s, k);
        Ok(k ? HstMap(&l, 0xFF0000, HSR_FILL) != 0xFF0000 : HstMap(&l, 0x123456, HSR_FILL) == 0x123456 && HstMap(&l, 0xAABBCC, HSR_TEXT) == 0xAABBCC, "HstMap", s, k);
        if (k == HBT_MONO) for (i = 0; i < 5; ++i) { const unsigned z = HstMap(&l, 0x40FF20u >> i, i); Ok((z >> 16) == (z >> 8 & 255) && (z & 255) == (z >> 8 & 255), "mono is grey", z, i); }
    }
    for (w = 0; w < 8; ++w) printf("  lowest contrast, %-24s %5.2f : 1\n", kW[w], lo[w]);
    for (s = HSS_GLASS; s < HSS_N; ++s) {
        HstLook q[HSC_N];
        float da = 999, dr = 999, df = 999;
        for (c = 0; c < HSC_N; ++c) Look(&q[c], s, c, 0);
        for (c = 0; c < HSC_N; ++c) for (i = 0; i < c; ++i) da = HstMinF(da, DE(q[c].accent, q[i].accent)), dr = HstMinF(dr, DE(q[c].ringFill, q[i].ringFill)), df = HstMinF(df, DE(q[c].full, q[i].full));
        printf("  %-8s the two nearest of six colours: accent dE %.0f, ring %.0f, liquid %.0f\n", kS[s], da, dr, df);
        Ok(da >= 20 && dr >= 15 && df >= 15, "six colours apart", da, dr);
    }
    { HstPick p = { 99, -4, 77, 3, 7.0f, 0.0f }; HstLookMake(&l, &p, 99, 1), OK(l.style == HSS_GLASS && l.vision == HBT_STOCK && l.a == 1 && l.bright == 0.2f), HstLookMake(&l, NULL, 0, 1), OK(l.style == HSS_GLASS); }
    Look(&l, HSS_GLASS, 0, 0), OK(HstValueRgb(&l, 1) == l.full && HstValueRgb(&l, 0.5f) == l.half && HstValueRgb(&l, 0) == l.low && HstValueRgb(&l, 0.15f) == l.low && HstValueRgb(&l, 9) == l.full);
    OK(HstC(&l, 0xFF8040, 1) == 0xFFFF8040u && HstC(&l, 0xFF8040, 0) == 0 && (HstAdd(&l, 0xFF8040, 1) >> 24) == 0 && HstC(&l, 0xFFFFFF, 0.5f) >> 24 == (HstC(&l, 0xFFFFFF, 0.5f) & 255));
    Look(&l, HSS_GLASS, 0, HBT_SKETCH), OK((HstAdd(&l, 0xFF8040, 1) >> 24) > 0);      // ink on paper
}

static void TestText(void)
{
    static const char *const kT[] = { "Health", "x 1.75", "Drag the bar, or use left and right. Works at once.", "\xC4\xD6\xDC \xE9\xE8", "i", " a b ", "\x01\x02 z\x7F" };
    HstBatch b;
    HstLook l;
    int i, r;
    float h;
    Look(&l, HSS_GLASS, 0, 0);
    for (r = 0; r < 2; ++r) for (h = 7; h < 60; h += 6.5f) for (i = 0; i < 7; ++i) {
        float w, x0 = 1e9f, x1 = -1e9f;
        int k;
        g_f.ready = r;
        HstBegin(&b, g_v, 60000, 1280, 720), w = HstTextW(&g_f, kT[i], h);
        Ok(fabsf(HstText(&b, &l, &g_f, 600, 100, h, HSL_LEFT, kT[i], 0xFFFFFF, 1) - w) < 1e-3f && Sound(&b), "HstText returns HstTextW", i, h);
        for (k = 0; k < b.n; ++k) x0 = HstMinF(x0, g_v[k].x), x1 = HstMaxF(x1, g_v[k].x);
        Ok(b.n == 0 || (x0 >= 600 - 0.25f * h - 2 && x1 <= 600 + w + 0.35f * h + 3), "ink inside its width", x0 - 600, x1 - 600 - w);
        HstBegin(&b, g_v, 60000, 1280, 720), HstText(&b, &l, &g_f, 600, 100, h, HSL_RIGHT, kT[i], 0xFFFFFF, 1);
        for (x1 = -1e9f, k = 0; k < b.n; ++k) x1 = HstMaxF(x1, g_v[k].x);
        Ok(b.n == 0 || x1 <= 600 + 0.35f * h + 3, "right aligned", x1, h);
    }
    for (r = 0; r < 2; ++r) for (h = 11; h < 50; h += 9) {
        g_f.ready = r;
        for (i = 20; i < 700; i += 17) {
            float w;
            HstBegin(&b, g_v, 60000, 1280, 720), w = HstTextFit(&b, &l, &g_f, 10, 10, h, HSL_LEFT, kT[2], 0xFFFFFF, 1, (float)i);
            Ok(w <= (float)i + 0.01f && Sound(&b), "HstTextFit keeps its width", w, i);
        }
        { const float w = HstTextW(&g_f, "Health", h); HstBegin(&b, g_v, 60000, 1280, 720); Ok(fabsf(HstTextFit(&b, &l, &g_f, 10, 10, h, 0, "Health", 0, 1, w + 1) - w) < 0.01f, "fits: left alone", w, h); }
    }
    g_f.ready = 1;
    OK(HstTextW(NULL, "abc", 20) > 0 && HstTextW(&g_f, NULL, 20) == 0 && HstTextW(&g_f, "", 20) == 0);
    HstBegin(&b, g_v, 60000, 1280, 720), OK(HstText(&b, &l, NULL, 5, 5, 20, 0, "abc", 0, 1) > 0 && b.n > 0);
    l.cells = 0, HstBegin(&b, g_v, 60000, 1280, 720), HstText(&b, &l, NULL, 5, 5, 20, 0, "abc", 0xFFFFFF, 1);
    OK(b.n > 0), OK(Sound(&b));
    for (r = 1, i = 0; i < b.n; i += 3) if (g_v[i].u != g_v[i + 1].u || g_v[i].v != g_v[i + 1].v) r = 0;
    OK(r);                                            // without the atlas the 5 x 7 font is drawn from plain boxes
    HstBegin(&b, g_v, 60000, 1280, 720), HstStroke(&b, &l, 100, 100, 9, HSL_LEFT, "PLAYER EILEEN CLEAR", 0xFFFFFF, 1), OK(b.n > 0 && Sound(&b));
}

static void TestWidgets(void)
{
    HstBatch b;
    HstLook l;
    float u, prev;
    int i, k, s;
    OK(HstDialHit(100, 100, 40, 100, 60) && HstDialHit(100, 100, 40, 100, 100) && !HstDialHit(100, 100, 40, 200, 100) && !HstDialHit(100, 100, 40, sqrtf(-1.0f), 100));
    for (u = 0; u <= 1.0f; u += 0.01f) { const float a = HST_DIAL_A0 + HST_DIAL_SPAN * u; OK2(fabsf(HstDialAt(100, 100, 100 + 40 * sinf(a), 100 - 40 * cosf(a), u) - u) < 1e-3f, u, 0); }
    prev = 0.98f;                                     // round the dial and over the gap, both ways: held at the end it came from
    for (i = 0; i < 200; ++i) { const float a = HST_DIAL_A0 + HST_DIAL_SPAN + i * 0.01f; prev = HstDialAt(0, 0, 40 * sinf(a), -40 * cosf(a), prev); }
    OK2(prev == 1.0f, prev, 0);
    for (prev = 0.02f, i = 0; i < 200; ++i) { const float a = HST_DIAL_A0 - i * 0.01f; prev = HstDialAt(0, 0, 40 * sinf(a), -40 * cosf(a), prev); }
    OK2(prev == 0.0f, prev, 0), OK(HstDialAt(0, 0, 0, 0, 0.4f) == 0.4f && HstDialAt(0, 0, sqrtf(-1.0f), 0, 0.4f) == 0.4f), OK(HstDialAt(0, 0, -40, 0, -1) < 0.3f && HstDialAt(0, 0, 40, 0, -1) > 0.7f);
    OK(HstBarHit(100, 50, 200, 58, 150, 54) && !HstBarHit(100, 50, 200, 58, 150, 100) && HstBarAt(100, 200, 150) == 0.5f && HstBarAt(100, 200, 0) == 0 && HstBarAt(100, 200, 900) == 1 && HstBarAt(100, 100, 5) == 0);
    // the shape alone says the value: the bright end of a bar and the handle move with u in Night Mono
    for (s = HSS_GLASS; s < HSS_N; ++s) {
        Look(&l, s, 0, HBT_MONO);
        for (i = 1; i < 10; i += 2) {
            HstVal v = Val(0.1f * i, -1, 0, 0, 0, 0);
            float a[3] = { 0, 0, 0 }, c[3] = { 0, 0, 0 };
            HstBegin(&b, g_v, 60000, 1280, 720), HstBar(&b, &l, 100, 100, 400, 108, 0, &v);
            Under(&b, &l, 100 + 300 * (0.1f * i - 0.052f), 103, a), Under(&b, &l, 100 + 300 * (0.1f * i + 0.048f), 103, c);
            Ok(HstContrast(Rgb(a), Rgb(c)) >= 2.0f, "bar end in Night Mono", s * 10 + i, HstContrast(Rgb(a), Rgb(c)));
        }
    }
    // budgets: a full page of every kind at every size (menu 24576), with room to spare
    { static const int kH[4] = { 480, 720, 1440, 2160 }; int peak = 0, most[4] = { 0 }, who[4] = { 0 };
      for (s = HSS_GLASS; s < HSS_N; ++s) for (k = 0; k < HBT_N; ++k) for (i = 0; i < 4; ++i) {
          const float H = (float)kH[i], q = H / 720;
          int r;
          Look(&l, s, 0, k), HstBegin(&b, g_v, 60000, H * 16 / 9, H);
          HstPanel(&b, &l, HSP_WINDOW, 700 * q, 34 * q, 1200 * q, 686 * q, 0), HstPanel(&b, &l, HSP_RAIL, 702 * q, 36 * q, 758 * q, 684 * q, 0), HstPanel(&b, &l, HSP_ROW, 710 * q, 50 * q, 750 * q, 90 * q, 1);
          for (r = 0; r < 9; ++r) HstIcon(&b, r, 730 * q, (70 + 50 * r) * q, 24 * q, ~0u);
          HstText(&b, &l, &g_f, 780 * q, 45 * q, 35 * q, 0, "Henry", l.text, 1), HstText(&b, &l, &g_f, 1100 * q, 45 * q, 20 * q, 0, "paused", l.text, 1);
          for (r = 0; r < 2; ++r) { HstVal v = Val(r ? 0.8f : 0.95f, 0.33f, 0, r ? 0.0f : 1.0f, 0, 0); HstDial(&b, &l, (870 + 190 * r) * q, 145 * q, 44 * q, &v), HstText(&b, &l, &g_f, 870 * q, 130 * q, 27 * q, 1, "x 1.75", l.text, 1), HstText(&b, &l, &g_f, 870 * q, 190 * q, 23 * q, 1, "Damage taken", l.text, 1); }
          for (r = 0; r < 9; ++r) { HstVal v = Val(0.9f, 0.5f, 0, r ? 0.0f : 1.0f, 0, 0); const float y = (230 + 42 * r) * q;
              HstPanel(&b, &l, HSP_ROW, 770 * q, y, 1190 * q, y + 42 * q, r ? 0.0f : 1.0f), HstText(&b, &l, &g_f, 780 * q, y, 24 * q, 0, "Regeneration", l.text, 1);
              if (r < 5) HstBar(&b, &l, 930 * q, y + 17 * q, 1110 * q, y + 25 * q, 1, &v), HstText(&b, &l, &g_f, 1190 * q, y, 24 * q, 2, "100 %", l.text, 1); else HstSwitch(&b, &l, 1130 * q, y + 9 * q, 24 * q, 1, 0, 0); }
          HstText(&b, &l, &g_f, 780 * q, 610 * q, 21 * q, 0, "Drag the bar, or use left and right. Works at once.", l.textDim, 1);
          for (r = 0; r < 4; ++r) HstKeyCap(&b, &l, &g_f, (790 + 90 * r) * q, 660 * q, 22 * q, "LB"), HstText(&b, &l, &g_f, (810 + 90 * r) * q, 650 * q, 20 * q, 0, "Change", l.text, 1);
          HstOverlay(&b, &l, 700 * q, 34 * q, 1200 * q, 686 * q, 1.3f);
          Ok(b.n <= HST_VTX_MENU && Sound(&b), "a full page fits the menu's buffer", s * 100 + k * 10 + i, b.n);
          if (b.n > peak) peak = b.n;
          if (b.n > most[i]) most[i] = b.n, who[i] = s * 10 + k;
      }
      for (i = 0; i < 4; ++i) printf("  a full page at %4d lines, the most: %d (%s, %s)\n", kH[i], most[i], kS[who[i] / 10], kL[who[i] % 10]);
      printf("  a full page, the most: %d of %d vertices\n", peak, HST_VTX_MENU); }
}

static void TestAtlas(void)
{
    int s, y, x, i, bad = 0;
    unsigned char *pix = calloc(1, 832 * 1904), cov[1024];
    for (s = HSS_GLASS; s < HSS_N; ++s) {
        const clock_t t = clock();
        if (!(g_atlas[s] = malloc(4 << 20))) exit(3);
        for (y = 0; y < 1024; ++y) HstAtlasRow(s, y, g_atlas[s] + y * 1024);
        printf("  atlas %-8s %.0f ms\n", kS[s], 1000.0 * (clock() - t) / CLOCKS_PER_SEC);
        for (i = 0; i < 4000; ++i) { const int a = (int)(HstRnd(i * 2 + 1) * 1024), c = (int)(HstRnd(i * 2 + 2) * 1024); if (HstAtlasTexel(s, a, c) != g_atlas[s][c * 1024 + a]) ++bad; }
        for (y = 0; y < 32; ++y) for (x = 0; x < 32; ++x) if (g_atlas[s][y * 1024 + x] != 0xFFFFFFFFu) ++bad;
        for (i = 0; i < 1024 * 1024; ++i) { const unsigned c = g_atlas[s][i], a = c >> 24; if ((c >> 16 & 255) > a + 1 || (c >> 8 & 255) > a + 1 || (c & 255) > a + 1) { if (s != HSS_FLAT && s != HSS_GRUNGE) ++bad; } }
        for (i = 0; i < HSA_N; ++i) for (x = 0; x < (i == HSA_EXTRA ? 16 : 1); ++x) { const HstCell k = HstCellOf(s, i, x); if (k.size && (k.x < 0 || k.y < 0 || k.x + k.size > 1024 || k.y + k.size > 1024 || !(k.rng > 0))) ++bad; }
        for (i = 0; i < HSI_N; ++i) { int ink = 0; for (y = 0; y < 64; ++y) for (x = 0; x < 64; ++x) { const unsigned a = g_atlas[s][(512 + i / 8 * 64 + y) * 1024 + 512 + i % 8 * 64 + x] >> 24; ink += a > 127; if (a && (x < 2 || y < 2 || x > 61 || y > 61)) ++bad; } if (ink < 300 || ink > 2600) printf("  icon %d ink %d\n", i, ink), ++bad; }
    }
    OK2(bad == 0, bad, 0), OK(HstAtlasTexel(1, -1, 0) == 0 && HstAtlasTexel(1, 0, 1024) == 0 && HstAtlasTexel(0, 5, 5) == 0xFFFFFFFFu);
    // the font sheet: half size of the .sh4font sheet, the white block, an H of known size measured
    for (y = 136 * 2 + 20; y < 136 * 2 + 104; ++y) for (x = 8 * 104 + 20; x < 8 * 104 + 60; ++x) pix[y * 832 + x / 2] |= (x & 1) ? 0xF0 : 0x0F;   // 'H' = index 40: row 2, column 8
    HstFontRow(pix, 2 * HST_FT_CH + 30, cov), OK(cov[8 * HST_FT_CW + 20] == 255 && cov[8 * HST_FT_CW + 5] == 0 && cov[7 * HST_FT_CW + 20] == 0);
    HstFontRow(pix, 5, cov), OK(cov[HST_FT_WX + 5] == 255 && cov[HST_FT_WX + 63] == 255);
    { HstFont f = { 0 }; HstFontMeasure(pix, &f), OK2(f.ready && f.lineH == 32 && fabsf(f.cap - 21) < 0.01f && fabsf(f.base - 26) < 0.01f, f.cap, f.base), HstFontMeasure(NULL, &f), OK(!f.ready); }
    free(pix);
}

int main(void)
{
    FontMake();
    TestAtlas(), TestBatch(), TestLooks(), TestText(), TestWidgets();
    printf("hudstyle_test: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
