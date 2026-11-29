// v3.63 WA363: wideart_sim.h native test (staging/v363_feedback/w7_wideart/PLAN.md; aspect_research REPORT stage 2d).
// 1. manifest.tsv lines: a good line, the format / header / comment lines, refusals (key, numbers, sizes, junk).
// 2. The pack file check (WartCheckArt) on a synthetic original and pack file: accepted; refused for bad sizes, the wrong
//    key (the centre is another picture), one changed byte, a truncated file, a DXT1 file, a non-ARGB original.
// 3. The batch quads (WartBatchSides) at all 30 sizes of the Aspect Ratio row (4:3 .. 32:9) for the 32:9 art of the proof
//    (art 1366, centre at 427): at every wide size both sides; each side starts exactly at the picture's edge with the
//    picture's edge u (no seam, the centre unmoved); 1 texel = 1 canvas unit (a scaled picture: its own scale); each runs past its screen edge by
//    WART_PAD_PX (or to the art's edge) and never samples outside the art; at 4:3 none. A 48:9 screen is refused (the art
//    is narrower), so is a picture that is not whole, at an implausible scale, or NaN.
// 4. The sprite plan (WartSpritePlan) on the 512 and the 640 canvas at every size: the widened sprite keeps the game's
//    u(x) (+0.5 / -0.5 rule) shifted by centre_x0 at x 0 / 256 / 512 (the centre unmoved), reaches past both screen edges
//    (or the art's edge), never leaves the art; refusals.
// 5. The batch u / v pre-scale, WartPow2 / WartPadRow, the fingerprint, the 4:3 clip planes (the picture's edge pixel kept,
//    one pixel beyond it clipped).
// Build and run: test\build_wa_test.cmd (cl /O2 x86, as build.cmd).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "../src/wideart_sim.h"

static int g_fail, g_n;
static void Check(int ok, const char *what)
{
    ++g_n;
    if (!ok) {
        ++g_fail;
        printf("FAIL  %s\n", what);
    }
}

static const int kSizes[5][6][2] = {  // sh4windowmod.c kSizes (the Aspect Ratio row's sizes)
    { { 640, 480 }, { 1024, 768 }, { 1280, 960 }, { 1600, 1200 }, { 2048, 1536 }, { 2880, 2160 } },
    { { 768, 480 }, { 1280, 800 }, { 1440, 900 }, { 1920, 1200 }, { 2560, 1600 }, { 3840, 2400 } },
    { { 854, 480 }, { 1280, 720 }, { 1366, 768 }, { 1920, 1080 }, { 2560, 1440 }, { 3840, 2160 } },
    { { 1720, 720 }, { 1920, 800 }, { 2560, 1080 }, { 3440, 1440 }, { 3840, 1600 }, { 5120, 2160 } },
    { { 1920, 540 }, { 2560, 720 }, { 3200, 900 }, { 3840, 1080 }, { 5120, 1440 }, { 7680, 2160 } },
};
static const WartInfo kOption = { 0xa42d8d319a17db0bull, "option", 1366, 427, 512, 448, 512, 512 };

static void TestManifest(void)
{
    WartInfo m;
    int fmt = 0;
    const char *r;
    r = WartParseLine("a42d8d319a17db0b\toption\t1366\t427\t512\t448\t512\t512", &m, &fmt);
    Check(r == NULL && m.key == 0xa42d8d319a17db0bull && !strcmp(m.name, "option") && m.artW == 1366 && m.x0 == 427 &&
          m.centreW == 512 && m.rows == 448 && m.origW == 512 && m.origH == 512, "manifest: the option line");
    Check(WartParseLine("A42D8D319A17DB0B\topening:1\t1366\t427\t512\t448\t512\t512\r\n", &m, &fmt) == NULL &&
          m.key == 0xa42d8d319a17db0bull && !strcmp(m.name, "opening:1"), "manifest: upper-case key, CRLF, a colon in the name");
    Check(WartParseLine("a42d8d319a17db0b\toption\t1366\t427\t512\t448\t512\t512\tnote", &m, &fmt) == NULL, "manifest: a trailing column is ignored");
    Check(*WartParseLine("format\t1", &m, &fmt) == 0 && fmt == 1, "manifest: the format line");
    Check(*WartParseLine("key\tname\tart_w\tcentre_x0\tcentre_w\trows\torig_w\torig_h", &m, &fmt) == 0, "manifest: the header line");
    Check(*WartParseLine("# a comment", &m, &fmt) == 0 && *WartParseLine("", &m, &fmt) == 0 && *WartParseLine("\r\n", &m, &fmt) == 0,
          "manifest: comments and blank lines");
    Check((r = WartParseLine("a42d8d319a17db0\toption\t1366\t427\t512\t448\t512\t512", &m, &fmt)) && *r, "manifest: a 15-digit key refused");
    Check((r = WartParseLine("a42d8d319a17db0g\toption\t1366\t427\t512\t448\t512\t512", &m, &fmt)) && *r, "manifest: a non-hex key refused");
    Check((r = WartParseLine("a42d8d319a17db0b\toption\t1366\t427\t512\t448\t512", &m, &fmt)) && *r, "manifest: a number missing");
    Check((r = WartParseLine("a42d8d319a17db0b\toption\t1366\t-427\t512\t448\t512\t512", &m, &fmt)) && *r, "manifest: a negative number");
    Check((r = WartParseLine("a42d8d319a17db0b\toption\t1366\t427x\t512\t448\t512\t512", &m, &fmt)) && *r, "manifest: junk in a number");
    Check((r = WartParseLine("a42d8d319a17db0b\toption\t1366\t900\t512\t448\t512\t512", &m, &fmt)) && *r, "manifest: the centre past the art");
    Check((r = WartParseLine("a42d8d319a17db0b\toption\t1366\t427\t500\t448\t512\t512", &m, &fmt)) && *r, "manifest: centre_w not the original's width");
    Check((r = WartParseLine("a42d8d319a17db0b\toption\t9000\t427\t512\t448\t512\t512", &m, &fmt)) && *r, "manifest: art_w over 4096");
    Check((r = WartParseLine("a42d8d319a17db0b\toption\t512\t0\t512\t448\t512\t512", &m, &fmt)) && *r, "manifest: no art beside the centre");
    Check((r = WartParseLine("a42d8d319a17db0b\toption\t1366\t427\t512\t600\t512\t512", &m, &fmt)) && *r, "manifest: rows over the height");
    Check((r = WartParseLine("a42d8d319a17db0b\taveryveryverylongpicturename\t1366\t427\t512\t448\t512\t512", &m, &fmt)) && *r,
          "manifest: a name over 23 characters");
}

// ---- section 2: a synthetic original (512 x 512 ARGB) and its pack file (1366 x 512)
static unsigned char *MakeDds(unsigned w, unsigned h, unsigned fmtFourcc, size_t *n)
{
    const size_t data = fmtFourcc ? (size_t)((w + 3) / 4) * ((h + 3) / 4) * 8 : (size_t)w * h * 4;
    unsigned char *d = (unsigned char *)calloc(1, 128 + data);
    unsigned int *u = (unsigned int *)d;
    memcpy(d, "DDS ", 4);
    u[1] = 124; u[2] = 0x100F; u[3] = h; u[4] = w; u[5] = w * 4;
    u[19] = 32;
    if (fmtFourcc) { u[20] = 0x4; u[21] = fmtFourcc; }
    else { u[20] = 0x41; u[22] = 32; u[23] = 0xff0000; u[24] = 0xff00; u[25] = 0xff; u[26] = 0xff000000u; }
    u[27] = 0x1000;
    *n = 128 + data;
    return d;
}

static void TestPack(void)
{
    const unsigned ow = 512, oh = 512;
    unsigned char *orig = (unsigned char *)malloc(ow * oh * 4), *other = (unsigned char *)malloc(ow * oh * 4), *d, *bad;
    size_t n, nb, i;
    unsigned r, x;
    TpDds t;
    const char *why;
    srand(363);
    for (i = 0; i < (size_t)ow * oh * 4; ++i) orig[i] = (unsigned char)rand(), other[i] = (unsigned char)rand();
    d = MakeDds(1366, 512, 0, &n);
    for (r = 0; r < oh; ++r) {
        unsigned char *row = d + 128 + (size_t)r * 1366 * 4;
        for (x = 0; x < 1366; ++x) row[x * 4] = (unsigned char)(x + r), row[x * 4 + 3] = 255;
        memcpy(row + 427 * 4, orig + (size_t)r * ow * 4, ow * 4);
    }
    why = WartCheckArt(d, n, &kOption, orig, ow * oh * 4, TP_FMT_A8R8G8B8, ow, oh, &t);
    Check(why == NULL && t.w == 1366 && t.h == 512 && t.off[0] == 128, "pack: a good file is accepted");
    why = WartCheckArt(d, n - 1, &kOption, orig, ow * oh * 4, TP_FMT_A8R8G8B8, ow, oh, &t);
    Check(why && strstr(why, "truncated"), "pack: a truncated file is refused");
    why = WartCheckArt(d, 100, &kOption, orig, ow * oh * 4, TP_FMT_A8R8G8B8, ow, oh, &t);
    Check(why != NULL, "pack: a 100-byte file is refused");
    why = WartCheckArt(d, n, &kOption, other, ow * oh * 4, TP_FMT_A8R8G8B8, ow, oh, &t);
    Check(why && strstr(why, "not the original"), "pack: the wrong key (another picture of the same size) is refused");
    d[128 + (size_t)511 * 1366 * 4 + (427 + 511) * 4 + 3] ^= 1;  // the last texel of the centre's last row, its alpha
    why = WartCheckArt(d, n, &kOption, orig, ow * oh * 4, TP_FMT_A8R8G8B8, ow, oh, &t);
    Check(why && strstr(why, "not the original"), "pack: one changed byte in the centre (alpha, the last row) is refused");
    d[128 + (size_t)511 * 1366 * 4 + (427 + 511) * 4 + 3] ^= 1;
    {
        WartInfo m = kOption;
        m.artW = 1365;
        why = WartCheckArt(d, n, &m, orig, ow * oh * 4, TP_FMT_A8R8G8B8, ow, oh, &t);
        Check(why && strstr(why, "size"), "pack: art_w not the file's width is refused");
        m = kOption;
        m.origH = 448;
        why = WartCheckArt(d, n, &m, orig, ow * oh * 4, TP_FMT_A8R8G8B8, ow, oh, &t);
        Check(why != NULL, "pack: orig_h not the original's height is refused");
    }
    why = WartCheckArt(d, n, &kOption, orig, ow * oh * 4, TP_FMT_DXT1, ow, oh, &t);
    Check(why && strstr(why, "A8R8G8B8"), "pack: a DXT1 original is refused");
    why = WartCheckArt(d, n, &kOption, orig, ow * oh * 4 - 4, TP_FMT_A8R8G8B8, ow, oh, &t);
    Check(why && strstr(why, "short"), "pack: a short original is refused");
    bad = MakeDds(1366, 448, 0, &nb);
    why = WartCheckArt(bad, nb, &kOption, orig, ow * oh * 4, TP_FMT_A8R8G8B8, ow, oh, &t);
    Check(why && strstr(why, "size"), "pack: a file 448 rows high (not the original's 512) is refused");
    free(bad);
    bad = MakeDds(1368, 512, TP_FMT_DXT1, &nb);
    why = WartCheckArt(bad, nb, &kOption, orig, ow * oh * 4, TP_FMT_A8R8G8B8, ow, oh, &t);
    Check(why && strstr(why, "A8R8G8B8"), "pack: a DXT1 file is refused");
    free(bad);
    free(d);
    free(orig);
    free(other);
}

// ---- section 3 / 4
static double PxOf(float cw, float s, int w, double x) { return w / 2.0 + (x - cw * 0.5) * w / (cw * s); }  // interface set

static void TestBatch(void)
{
    int a, i, wide = 0, bad = 0;
    char msg[300];
    for (a = 0; a < 5; ++a)
        for (i = 0; i < 6; ++i) {
            const int w = kSizes[a][i][0], h = kSizes[a][i][1];
            const float s = (3.0f * w) / (4.0f * h);
            float scrL, scrR, unit;
            WartSide L, R;
            const char *why;
            int m;
            WartScreen(512.0f, s, w, &scrL, &scrR, &unit);
            memset(&L, 0, sizeof L);
            memset(&R, 0, sizeof R);
            m = WartBatchSides(&kOption, 0.0f, 512.0f, 0.0f, 512.0f, scrL, scrR, unit, &L, &R, &why);
            if (s <= 1.001f) {
                sprintf(msg, "batch %dx%d: 4:3 or narrower: no side (m %d)", w, h, m);
                Check(m == 0, msg);
                continue;
            }
            ++wide;
            sprintf(msg, "batch %dx%d: both sides (m %d, %s)", w, h, m, why ? why : "-");
            Check(m == 3, msg);
            if (m != 3) { ++bad; continue; }
            sprintf(msg, "batch %dx%d: each side starts at the picture's edge with its edge texel (%.3f %.3f | %.3f %.3f)", w, h,
                    L.x1, L.uR, R.x0, R.uL);
            Check(L.x1 == 0.0f && L.uR == 427.0f && R.x0 == 512.0f && R.uL == 427.0f + 512.0f, msg);
            sprintf(msg, "batch %dx%d: 1 texel a canvas unit (%.4f, %.4f)", w, h, (L.uR - L.uL) / (L.x1 - L.x0), (R.uR - R.uL) / (R.x1 - R.x0));
            Check(fabs((L.uR - L.uL) / (L.x1 - L.x0) - 1.0) < 1e-4 && fabs((R.uR - R.uL) / (R.x1 - R.x0) - 1.0) < 1e-4, msg);
            sprintf(msg, "batch %dx%d: inside the art (u %.2f .. %.2f)", w, h, L.uL, R.uR);
            Check(L.uL >= -1e-3f && R.uR <= 1366.0f + 1e-3f, msg);
            sprintf(msg, "batch %dx%d: past the screen edges (%.2f px, %.2f px) or to the art's edge", w, h,
                    PxOf(512, s, w, L.x0), PxOf(512, s, w, R.x1) - w);
            Check((PxOf(512, s, w, L.x0) <= -1.0 || L.uL < 1e-3f) && (PxOf(512, s, w, R.x1) >= w + 1.0 || R.uR > 1366.0f - 1e-3f) &&
                      PxOf(512, s, w, L.x0) <= 0.5 && PxOf(512, s, w, R.x1) >= w - 0.5, msg);
            sprintf(msg, "batch %dx%d: the visible slice grows with the shape (left %.1f units)", w, h, -L.x0);
            Check(-L.x0 >= 256.0f * (s - 1.0f) - 0.5f && -L.x0 <= 256.0f * (s - 1.0f) + WART_PAD_PX * unit + 1e-3f, msg);
        }
    sprintf(msg, "batch: %d wide sizes (expect 24), %d bad", wide, bad);
    Check(wide == 24 && !bad, msg);
    {   // refusals
        float scrL, scrR, unit;
        WartSide L, R;
        const char *why;
        const float nan = (float)sqrt(-1.0);
        WartScreen(512.0f, 4.0f, 7680, &scrL, &scrR, &unit);  // 48:9
        Check(WartBatchSides(&kOption, 0, 512, 0, 512, scrL, scrR, unit, &L, &R, &why) == -1 && why && strstr(why, "narrower"),
              "batch: 48:9 is wider than the 32:9 art: refused (black)");
        WartScreen(512.0f, 1.7778f, 2560, &scrL, &scrR, &unit);
        Check(WartBatchSides(&kOption, 0, 512, 0, 256, scrL, scrR, unit, &L, &R, &why) == -1 && why && strstr(why, "whole"),
              "batch: half the picture: refused");
        Check(WartBatchSides(&kOption, 0, 100, 0, 512, scrL, scrR, unit, &L, &R, &why) == -1 && why && strstr(why, "scale"),
              "batch: 512 texels over 100 units (an implausible scale): refused");
        Check(WartBatchSides(&kOption, -64, 576, 0, 512, scrL, scrR, unit, &L, &R, &why) == 3 && fabs(L.uR - 427.0f) < 1e-4 &&
              fabs((L.uR - L.uL) / (L.x1 - L.x0) - 0.8f) < 1e-4, "batch: a picture drawn 1.25 x: the sides continue it at its scale");
        Check(WartBatchSides(&kOption, 0, 512, 0.3f, 512.2f, scrL, scrR, unit, &L, &R, &why) == 3, "batch: u within half a texel of the edges: drawn");
        Check(WartBatchSides(&kOption, nan, 512, 0, 512, scrL, scrR, unit, &L, &R, &why) == -1 &&
              WartBatchSides(&kOption, 0, 512, nan, 512, scrL, scrR, unit, &L, &R, &why) == -1 &&
              WartBatchSides(&kOption, 0, 512, 0, 512, scrL, scrR, nan, &L, &R, &why) == -1, "batch: NaN refused");
        WartScreen(512.0f, 1.0f, 1920, &scrL, &scrR, &unit);
        Check(WartBatchSides(&kOption, 0, 512, 0, 512, scrL, scrR, unit, &L, &R, &why) == 0, "batch: 4:3: nothing to add");
    }
}

// u of a sprite at canvas x (0x564F00: u0 + 0.5 at x0, u1 - 0.5 at x1, linear between)
static double SprU(double x0, double x1, int u0, int u1, double x) { return (u0 + 0.5) + (x - x0) * ((u1 - 0.5) - (u0 + 0.5)) / (x1 - x0); }

static void TestSprite(void)
{
    static const float kCw[2] = { 512.0f, 640.0f };
    int a, i, c, wide = 0, bad = 0;
    char msg[300];
    for (c = 0; c < 2; ++c)
        for (a = 0; a < 5; ++a)
            for (i = 0; i < 6; ++i) {
                const int w = kSizes[a][i][0], h = kSizes[a][i][1];
                const float s = (3.0f * w) / (4.0f * h), cw = kCw[c];
                float scrL, scrR, unit, nx0 = 0, nx1 = 0;
                int nu0 = 0, nu1 = 0, k, r;
                const char *why;
                WartScreen(cw, s, w, &scrL, &scrR, &unit);
                r = WartSpritePlan(&kOption, 0.0f, cw, 0, 512, scrL, scrR, unit, &nx0, &nx1, &nu0, &nu1, &why);
                if (s <= 1.001f) {
                    sprintf(msg, "sprite %.0f %dx%d: 4:3: nothing (r %d)", cw, w, h, r);
                    Check(r == 0, msg);
                    continue;
                }
                ++wide;
                sprintf(msg, "sprite %.0f %dx%d: widened (r %d, %s)", cw, w, h, r, why ? why : "-");
                Check(r == 1, msg);
                if (r != 1) { ++bad; continue; }
                for (k = 0; k <= 2; ++k) {  // the centre unmoved: the same u at x 0, cw / 2, cw, shifted by 427
                    const double x = cw * 0.5 * k, u = SprU(0, cw, 0, 512, x) + 427.0, un = SprU(nx0, nx1, nu0, nu1, x);
                    sprintf(msg, "sprite %dx%d: u at x %.0f: %.4f, was %.4f + 427", w, h, x, un, u - 427.0);
                    Check(fabs(un - u) < 2e-3, msg);
                }
                sprintf(msg, "sprite %dx%d: inside the art (u0 %d u1 %d)", w, h, nu0, nu1);
                Check(nu0 >= 0 && nu1 <= 1366 && nu0 < 427 && nu1 > 939, msg);
                sprintf(msg, "sprite %dx%d: past the screen edges (%.2f px, %.2f px) or to the art's edge", w, h,
                        PxOf(cw, s, w, nx0), PxOf(cw, s, w, nx1) - w);
                Check((PxOf(cw, s, w, nx0) <= -1.0 || nu0 == 0) && (PxOf(cw, s, w, nx1) >= w + 1.0 || nu1 == 1366) &&
                          PxOf(cw, s, w, nx0) <= 0.5 && PxOf(cw, s, w, nx1) >= w - 0.5, msg);
            }
    sprintf(msg, "sprite: %d wide size x canvas cases (expect 48), %d bad", wide, bad);
    Check(wide == 48 && !bad, msg);
    {
        float scrL, scrR, unit, nx0, nx1;
        int nu0, nu1;
        const char *why;
        WartScreen(512.0f, 4.0f, 7680, &scrL, &scrR, &unit);
        Check(WartSpritePlan(&kOption, 0, 512, 0, 512, scrL, scrR, unit, &nx0, &nx1, &nu0, &nu1, &why) == -1 && strstr(why, "narrower"),
              "sprite: 48:9: refused (black)");
        WartScreen(512.0f, 1.7778f, 2560, &scrL, &scrR, &unit);
        Check(WartSpritePlan(&kOption, 0, 512, 0, 448, scrL, scrR, unit, &nx0, &nx1, &nu0, &nu1, &why) == -1, "sprite: part of the picture: refused");
        Check(WartSpritePlan(&kOption, -400.0f, 912.0f, 0, 512, scrL, scrR, unit, &nx0, &nx1, &nu0, &nu1, &why) == 0,
              "sprite: a picture zoomed 2.6 x (past both edges): nothing to add");
        Check(WartSpritePlan(&kOption, 0, 100, 0, 512, scrL, scrR, unit, &nx0, &nx1, &nu0, &nu1, &why) == -1, "sprite: an implausible scale: refused");
        Check(WartSpritePlan(&kOption, 512, 0, 0, 512, scrL, scrR, unit, &nx0, &nx1, &nu0, &nu1, &why) == -1, "sprite: mirrored: refused");
    }
}

static void TestMisc(void)
{
    unsigned int row[1366], out[2048];
    unsigned char pic[4096];
    float p[2][4];
    int i;
    Check(WartPow2(1366) == 2048 && WartPow2(512) == 512 && WartPow2(1) == 1 && WartPow2(513) == 1024, "WartPow2");
    for (i = 0; i < 1366; ++i) row[i] = (unsigned)i;
    WartPadRow(out, row, 1366, 2048);
    Check(out[0] == 0 && out[1365] == 1365 && out[1366] == 1365 && out[2047] == 1365, "WartPadRow: the art, then its last texel");
    Check(fabs(WartBatchU(427.0f, 512.0f, 2048) - 106.75f) < 1e-4 && fabs(WartBatchU(939.0f, 512.0f, 2048) / 512.0f - 939.0f / 2048.0f) < 1e-6 &&
          WartBatchV(448.0f, 512.0f, 512) == 448.0f, "the batch pre-scale: the flush's u / 512 lands on the wide texel");
    for (i = 0; i < 4096; ++i) pic[i] = (unsigned char)(i * 7);
    {
        const unsigned int f = WartFingerprint(pic, 4096);
        pic[4096 - 4] ^= 1;
        Check(WartFingerprint(pic, 4096) != f, "fingerprint: the last word counts");
        pic[4096 - 4] ^= 1;
        pic[0] ^= 1;
        Check(WartFingerprint(pic, 4096) != f, "fingerprint: the first word counts");
        pic[0] ^= 1;
        Check(WartFingerprint(pic, 4096) == f && WartFingerprint(pic, 4092) != f, "fingerprint: same bytes same value; the size counts");
    }
    {   // the clip at 2560x1440 (S 1.3333; the 4:3 box is pixels 320 .. 2240) with the edge alignment -1 / w
        const int w = 2560;
        const float s = 2560.0f / 1440.0f * 0.75f, dx = -1.0f / 2560.0f;
        double edgeNdc = -1.0 / s + dx, onePx = 2.0 / w;
        WartClipPlanes(s, dx, w, p);
        Check(p[0][0] * edgeNdc + p[0][3] >= 0 && p[1][0] * (-edgeNdc + 2 * dx) + p[1][3] >= 0, "clip: the picture's edges are kept");
        Check(p[0][0] * (edgeNdc - onePx) + p[0][3] < 0 && p[1][0] * (-edgeNdc + 2 * dx + onePx) + p[1][3] < 0,
              "clip: one pixel beyond the 4:3 box is clipped");
        Check(fabs(((-p[0][3]) + 1.0) * w / 2.0 - 319.0) < 1.01, "clip: the left plane sits at pixel 319..320");
    }
}

int main(void)
{
    TestManifest();
    TestPack();
    TestBatch();
    TestSprite();
    TestMisc();
    printf("wideart_sim_test: %d checks, %d failure(s)\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
