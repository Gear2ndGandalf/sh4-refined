// fx382_test.c - v3.82 FX: the Effects preview's page list (src\fxpage_sim.h) and the lens preview's pure maths
// (src\pvlens_sim.h: the cold layer's lit box, the aspect-fill map, the glow box quads, the veil along the page's cycle).
// test\build_fx382_test.cmd. Optional argument: the shipped stock set's .cold file (its victim's box is checked).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../src/layout_sim.h"
#include "../src/fxpage_sim.h"
#include "../src/post_sim.h"    // LnPreviewDist (the page's distance cycle)
#include "../src/pvlens_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static int Near(float a, float b, float e) { return fabsf(a - b) <= e; }

// 1. the page list: exactly Effects and every page under it but Shadows (its own preview)
static void TestPages(void)
{
    int lp, n = 0;
    for (lp = 0; lp < LP_MAX; ++lp) {
        const int want = OlTopOf(lp) == LP_EFFECTS && lp != LP_SHADOWS;
        CHECK(OlFxPreviewPage(lp) == want, "page %d: OlFxPreviewPage %d, the tree says %d (parent %d)", lp, OlFxPreviewPage(lp), want,
              lp >= LP_N ? kOlPage[lp].parent : -1);
        n += want;
    }
    CHECK(OlFxPreviewPage(LP_FXSETUP) && OlFxPreviewPage(LP_EFFECTS) && OlFxPreviewPage(LP_GRAIN) && OlFxPreviewPage(LP_DOF), "the four pages (v3.84 PAGE: + Fog)");
    CHECK(!OlFxPreviewPage(LP_SHADOWS) && !OlFxPreviewPage(-1) && !OlFxPreviewPage(LP_MAX), "Shadows and out of range");
    CHECK(n == 5, "%d preview pages (expected 5: v3.84 PAGE + Fog)", n);
}

// a w x h cold layer with a filled rectangle (x0..x1, y0..y1 inclusive), encoded
static unsigned char *MakeLayer(unsigned w, unsigned h, int x0, int y0, int x1, int y1, size_t *n)
{
    PvlU32 *px = (PvlU32 *)calloc((size_t)w * h, 4);
    const size_t cap = PvlMaxBytes(w, h);
    unsigned char *out = (unsigned char *)malloc(cap);
    int x, y;
    for (y = y0; y <= y1; ++y)
        for (x = x0; x <= x1; ++x) px[(size_t)y * w + x] = 0x00406080u;
    *n = PvlEncode(px, w, h, PVLK_COLD, 0x1234u, out, cap, NULL);
    free(px);
    return out;
}
// 2. the lit box
static void TestBox(const char *shipped)
{
    PvlBox b;
    size_t n;
    unsigned char *f = MakeLayer(320, 90, 100, 20, 129, 59, &n);
    CHECK(n && PvlCheck(f, n, PVLK_COLD, 320, 90, 0x1234u) == PVLR_OK, "the synthetic layer checks");
    CHECK(PvlLitBox(f, n, &b) && b.ok, "a box");
    CHECK(b.x0 == 100 && b.x1 == 129 && b.y0 == 20 && b.y1 == 59 && b.n == 30 * 40, "box %u-%u %u-%u n %u", b.x0, b.x1, b.y0, b.y1, b.n);
    CHECK(Near(b.cu, 115.0f / 320.0f, 1e-4f) && Near(b.cv, 40.0f / 90.0f, 1e-4f), "centroid %.4f %.4f", b.cu, b.cv);
    CHECK(Near(b.au, b.cu, 1e-6f) && Near(b.av, (20.0f + 0.35f * 40.0f) / 90.0f, 1e-4f), "aim %.4f %.4f", b.au, b.av);
    CHECK(!PvlLitBox(f, n - 4, &b) && !b.ok, "a short file: no box");
    CHECK(!PvlLitBox(f, 20, &b) && !b.ok && !PvlLitBox(NULL, 0, &b), "a header cut / no file: no box");
    free(f);
    f = MakeLayer(320, 90, 0, 0, -1, -1, &n);  // empty (no ghost on screen)
    CHECK(n && !PvlLitBox(f, n, &b) && !b.ok && b.n == 0, "an empty layer: no box");
    free(f);
    f = MakeLayer(320, 90, 5, 5, 7, 7, &n);  // 9 pixels: a stray, not a ghost
    CHECK(!PvlLitBox(f, n, &b) && b.n == 9, "a stray blob: no box (%u)", b.n);
    free(f);
    f = MakeLayer(320, 90, 300, 80, 319, 89, &n);  // in the corner (the last pixel lit)
    CHECK(PvlLitBox(f, n, &b) && b.x1 == 319 && b.y1 == 89, "a corner box");
    free(f);
    if (shipped) {  // the shipped stock set's victim (NOTES_FX C: x509-564 y171-250, centroid 0.421 0.578)
        FILE *fp = fopen(shipped, "rb");
        if (!fp) {
            CHECK(0, "cannot open %s", shipped);
            return;
        }
        fseek(fp, 0, SEEK_END), n = (size_t)ftell(fp), fseek(fp, 0, SEEK_SET);
        f = (unsigned char *)malloc(n);
        CHECK(fread(f, 1, n, fp) == n, "read");
        fclose(fp);
        CHECK(PvlCheck(f, n, PVLK_COLD, PvlRd32(f + 12), PvlRd32(f + 16), PvlRd32(f + 20)) == PVLR_OK, "the shipped .cold checks");
        CHECK(PvlLitBox(f, n, &b) && b.w == 1280 && b.h == 360, "the shipped box");
        CHECK(b.x0 >= 505 && b.x0 <= 513 && b.x1 >= 560 && b.x1 <= 568 && b.y0 >= 167 && b.y0 <= 175 && b.y1 >= 246 && b.y1 <= 254,
              "shipped box x %u-%u y %u-%u", b.x0, b.x1, b.y0, b.y1);
        CHECK(Near(b.cu, 0.421f, 0.01f) && Near(b.cv, 0.578f, 0.01f), "shipped centroid %.3f %.3f", b.cu, b.cv);
        CHECK(b.x1 + PVLB_DILATE < 603.0f, "the dilated glow box stays clear of Henry (x 603+): %u", b.x1);
        printf("shipped .cold: box x %u-%u y %u-%u, %u px, centroid %.3f %.3f, aim %.3f %.3f\n", b.x0, b.x1, b.y0, b.y1, b.n, b.cu, b.cv, b.au, b.av);
        free(f);
    }
}
// 3. the aspect-fill map (the notes' numbers: the victim at screen u 0.34 at 16:9, 0.29 at 4:3, 0.38 at 21:9)
static void TestMap(void)
{
    float su, sv, pu, pv;
    int i;
    CHECK(PvPicToScreen(0.421f, 0.552f, 1280, 360, 1920, 1080, &su, &sv) && Near(su, 0.342f, 0.002f) && Near(sv, 0.552f, 1e-5f), "16:9 %.3f %.3f", su, sv);
    CHECK(PvPicToScreen(0.421f, 0.552f, 1280, 360, 1024, 768, &su, &sv) && Near(su, 0.289f, 0.002f), "4:3 %.3f", su);
    CHECK(PvPicToScreen(0.421f, 0.552f, 1280, 360, 2560, 1080, &su, &sv) && Near(su, 0.379f, 0.003f), "21:9 %.3f", su);
    CHECK(!PvPicToScreen(0.05f, 0.5f, 1280, 360, 1024, 768, &su, &sv) && su == 0.0f, "cropped off: clamped, 0");
    CHECK(PvPicToScreen(0.5f, 0.3f, 640, 640, 1920, 1080, &su, &sv) && Near(su, 0.5f, 1e-5f) && Near(sv, 0.5f - 0.2f * 1920.0f / 1080.0f, 1e-4f),
          "a tall picture: top / bottom cropped (%.4f)", sv);
    for (i = 0; i <= 10; ++i) {  // round trip
        const float u = 0.3f + 0.04f * (float)i, v = 0.1f + 0.08f * (float)i;
        PvScreenToPic(u * 0.5f + 0.25f, v, 1280, 360, 1600, 900, &pu, &pv);
        CHECK(PvPicToScreen(pu, pv, 1280, 360, 1600, 900, &su, &sv) && Near(su, u * 0.5f + 0.25f, 1e-5f) && Near(sv, v, 1e-5f), "round trip %d", i);
    }
    CHECK(!PvPicToScreen(0.5f, 0.5f, 1280, 360, 0.0f, 0.0f, &su, &sv) || (su >= 0.0f && su <= 1.0f), "a zero screen: no NaN");
}
// 4. the glow box quads tile the screen; her quad covers her dilated box
static void TestQuads(void)
{
    PvlBox b;
    PvBoxQuad q[5];
    size_t n;
    unsigned char *f = MakeLayer(1280, 360, 509, 171, 564, 250, &n);
    float area = 0.0f;
    int nq, i, inner = -1;
    CHECK(PvlLitBox(f, n, &b), "box");
    nq = PvBoxQuads(&b, PVLB_DILATE, 1920.0f, 1080.0f, q);
    CHECK(nq == 5, "5 quads (%d)", nq);
    for (i = 0; i < nq; ++i) {
        float pu, pv;
        area += (q[i].x1 - q[i].x0) * (q[i].y1 - q[i].y0);
        if (q[i].inner) inner = i;
        PvScreenToPic(q[i].x0 / 1920.0f, q[i].y0 / 1080.0f, 1280, 360, 1920, 1080, &pu, &pv);
        CHECK(Near(pu, q[i].u0, 1e-4f) && Near(pv, q[i].v0, 1e-4f), "quad %d uv follows the fill", i);
    }
    CHECK(Near(area, 1920.0f * 1080.0f, 1.0f), "the quads cover the screen once (%.0f)", area);
    CHECK(inner >= 0 && Near(q[inner].u0 * 1280.0f, 509.0f - PVLB_DILATE, 0.05f) && Near(q[inner].u1 * 1280.0f, 565.0f + PVLB_DILATE, 0.05f) &&
          Near(q[inner].v0 * 360.0f, 171.0f - PVLB_DILATE, 0.05f), "her quad = the dilated box");
    free(f);
    f = MakeLayer(1280, 360, 0, 0, 40, 359, &n);  // a full-height box at the left edge (cropped off at 16:9): fewer quads, still a tiling
    CHECK(PvlLitBox(f, n, &b), "edge box");
    nq = PvBoxQuads(&b, PVLB_DILATE, 1920.0f, 1080.0f, q);
    for (area = 0.0f, i = 0; i < nq; ++i) area += (q[i].x1 - q[i].x0) * (q[i].y1 - q[i].y0);
    CHECK(nq >= 1 && nq < 5 && Near(area, 1920.0f * 1080.0f, 1.0f), "edge: %d quads, area %.0f", nq, area);
    b.ok = 0;
    CHECK(PvBoxQuads(&b, PVLB_DILATE, 1920.0f, 1080.0f, q) == 0 && PvBoxQuads(NULL, 0, 1, 1, q) == 0, "no box: no quads (the plain draw)");
    free(f);
}
// 5. the veil along the page's cycle (60 frames a second over two cycles)
static void TestVeil(void)
{
    PvVeilSt s;
    float t, maxVis = 0.0f, visAt0 = -1.0f, visAt4 = -1.0f, visAt8 = -1.0f;
    int k, bad = 0;
    PvVeilReset(&s);
    CHECK(s.vis == 0.0f && s.drawn == 0.0f && s.t < 0.0f, "reset: unseen");
    for (k = 0; k <= 16 * 60; ++k) {
        float d;
        t = (float)k / 60.0f;
        d = LnPreviewDist(t);
        PvVeilStep(&s, t, d);
        if (!(s.drawn >= 0.0f && s.drawn <= 1.0f && s.drawn <= s.vis + 1e-6f)) ++bad;
        if (s.vis > maxVis) maxVis = s.vis;
        if (k == 0) visAt0 = s.vis;
        if (k == 4 * 60) visAt4 = s.vis;
        if (k == 8 * 60) visAt8 = s.vis;
    }
    CHECK(!bad, "%d frame(s) out of range", bad);
    CHECK(visAt0 == 0.0f, "far at t 0: unseen (%.3f)", visAt0);
    CHECK(visAt4 > 0.99f, "nearest at t 4: seen (%.3f)", visAt4);
    CHECK(visAt8 == 0.0f, "far again at t 8: unseen (%.3f)", visAt8);
    CHECK(maxVis <= 1.0f, "max %.3f", maxVis);
    PvVeilReset(&s);  // a hitch: one step moves at most a quarter second's ease
    PvVeilStep(&s, 0.0f, 400.0f);
    PvVeilStep(&s, 10.0f, 400.0f);
    CHECK(s.vis <= 0.25f / LV_IN_S + 1e-4f, "a 10 s hitch eases a quarter second (%.3f)", s.vis);
    CHECK(PvColdAlpha(1, 0, 0.3f) == 1.0f && PvColdAlpha(1, 1, 1.0f) == 1.0f, "Thermal: hidden always");
    CHECK(Near(PvColdAlpha(0, 1, 0.25f), 0.75f, 1e-6f) && PvColdAlpha(0, 1, 1.0f) == 0.0f && PvColdAlpha(0, 1, 0.0f) == 1.0f, "veil: 1 - vis");
    CHECK(PvColdAlpha(0, 0, 0.5f) == 0.0f, "no veil, not Thermal: not drawn");
}
int main(int argc, char **argv)
{
    TestPages();
    TestBox(argc > 1 ? argv[1] : NULL);
    TestMap();
    TestQuads();
    TestVeil();
    printf("fx382_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
