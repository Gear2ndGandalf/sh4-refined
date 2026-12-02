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
// 6. v3.63.1 WF363: a picture's header -> its bank (the walk back) -> the record of its index -> the Direct3D part the
//    game binds -> level 0 and its key, on a synthetic bank laid out as the decomp says, the refusals each named; and on
//    the real snap_option.bin when the game is on this machine (the key a42d8d319a17db0b).
// 7. v3.64 WS364: the frames the 4:3 clip runs in (Wide Art or black strips drawn in the frame, each behind its own hidden
//    switch), and the Options page slide at every wide size: the 4:3 box kept, nothing a pixel past it.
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

// ---------------------------------------------------------------- v3.63.1 WF363: header -> bank record -> part -> key
// A synthetic texture bank laid out as the decomp and the data say (wideart_sim.h): u16 n, n; +0x10 offsets[2n];
// header i at 0x10 + 8n + 0x10 i (u16 w +0, u16 h +4, psm 0x13 +8, +0x0B 1, +0x0C 0, as every stock header); record i at
// offsets[n + i] (+4 count, +0xC the parts' offset); part j at record + rel + 0x70 j (+0x1C texture, +0x20 w, +0x24 h,
// +0x28 format, +0x2C levels, +0x30 size, +0x50 level 0's offset from the part).
static unsigned char g_bank[0x20000];
static void Wr32(unsigned char *p, unsigned v) { memcpy(p, &v, 4); }
static void Wr16(unsigned char *p, unsigned v) { p[0] = (unsigned char)v, p[1] = (unsigned char)(v >> 8); }
// Bank at g_bank + at: n headers of w x h, record i with parts[i] parts, each part's level 0 filled with seed + part.
// Returns the bank. The fake texture pointers are 0x1000 + 0x10 * (record * 8 + part).
static unsigned char *MakeBank(size_t at, unsigned n, const unsigned *parts, unsigned w, unsigned h)
{
    unsigned char *b = g_bank + at;
    unsigned i, j, cur = 0x10 + 0x18 * n, pix;
    memset(b, 0, 0x10 + 0x18 * n);
    Wr16(b, n), Wr16(b + 2, n);
    for (i = 0; i < n; ++i) {
        unsigned char *a = b + 0x10 + 8 * n + 0x10 * i;
        Wr32(b + 0x10 + 4 * i, 0x10 + 8 * n + 0x10 * i);
        Wr16(a, w), Wr16(a + 4, h), a[8] = 0x13, a[0x0B] = 1;
    }
    for (i = 0; i < n; ++i) {  // the records right after the headers, then their parts
        Wr32(b + 0x10 + 4 * (n + i), cur);
        memset(b + cur, 0, 0x10);
        Wr32(b + cur + 4, parts[i]);
        Wr32(b + cur + 0xC, 0);  // the parts' offset: set below, once every record is placed
        cur += 0x10;
    }
    for (i = 0; i < n; ++i) {
        unsigned char *r = b + TpRd32(b + 0x10 + 4 * (n + i));
        Wr32(r + 0xC, (unsigned)(b + cur - r));
        for (j = 0; j < parts[i]; ++j, cur += 0x70) {
            unsigned char *d = b + cur;
            const void *t = (const void *)(size_t)(0x1000 + 0x10 * (i * 8 + j));
            memset(d, 0, 0x70);
            memcpy(d + 0x1C, &t, sizeof t);
            Wr32(d + 0x20, w), Wr32(d + 0x24, h), Wr32(d + 0x28, TP_FMT_A8R8G8B8), Wr32(d + 0x2C, 1);
            Wr32(d + 0x30, w * h * 4);
        }
    }
    for (i = 0; i < n; ++i) {  // level 0 of each part after all parts
        unsigned char *r = b + TpRd32(b + 0x10 + 4 * (n + i));
        for (j = 0; j < parts[i]; ++j) {
            unsigned char *d = r + TpRd32(r + 0xC) + 0x70 * j;
            Wr32(d + 0x50, (unsigned)(b + cur - d));
            for (pix = 0; pix < w * h * 4; ++pix) b[cur + pix] = (unsigned char)(pix * 7 + i * 31 + j * 101);
            cur += w * h * 4;
        }
    }
    return b;
}

static void TestHeader(void)
{
    static const unsigned kOne[1] = { 1 }, kThree[3] = { 1, 2, 1 };
    unsigned idx, n, i;
    char why[160];
    WartPart p;
    const unsigned char *bk, *rec;
    unsigned char *b1, *b3;
    // an unrelated bank in front, then the one under test (the walk must stop at the nearest bank)
    MakeBank(0x100, 1, kOne, 16, 16);
    b3 = MakeBank(0x2000, 3, kThree, 16, 8);
    for (i = 0; i < 3; ++i) {
        const unsigned char *hdr = b3 + 0x10 + 8 * 3 + 0x10 * i;
        bk = WartBankOf(hdr, g_bank, &idx, &n);
        Check(bk == b3 && idx == i && n == 3, "header: the walk back finds the header's own bank and index");
        rec = WartBankRecord(bk, idx, n, why, sizeof why);
        Check(rec == b3 + TpRd32(b3 + 0x10 + 4 * (3 + i)), "header: the record of the same index (0x42ABD0's offsets[n + i])");
    }
    {   // a record of one part: a batch (sel unknown) and any sel take part 0 (0x42ACD0's clamp)
        const unsigned char *hdr = b3 + 0x10 + 8 * 3;
        rec = WartBankRecord(b3, 0, 3, why, sizeof why);
        Check(!WartPartOf(hdr, rec, -1, NULL, &p, why, sizeof why) && p.sel == 0 && p.w == 16 && p.h == 8 && p.n == 16 * 8 * 4 &&
              p.l0 && p.l0[1] == 7, "part: a batch's record of one part: part 0, its level 0");
        Check(!WartPartOf(hdr, rec, 5, NULL, &p, why, sizeof why) && p.sel == 0, "part: sel >= count gives part 0");
        Check(TpKeyOf(p.l0, p.n) == TpKeyOf(rec + TpRd32(rec + 0xC) + TpRd32(rec + TpRd32(rec + 0xC) + 0x50), 16 * 8 * 4),
              "part: the key is the MD5 of the part's level 0 as stored (texpack's key)");
    }
    {   // a record of two parts: the sprite's sel picks; a batch needs the bound texture
        const unsigned char *hdr = b3 + 0x10 + 8 * 3 + 0x10;
        const void *t1 = (const void *)(size_t)(0x1000 + 0x10 * (1 * 8 + 1));
        rec = WartBankRecord(b3, 1, 3, why, sizeof why);
        Check(!WartPartOf(hdr, rec, 1, NULL, &p, why, sizeof why) && p.sel == 1 && p.count == 2 && p.l0[0] == (unsigned char)(31 + 101),
              "part: a sprite's sel 1 is part 1");
        Check(!WartPartOf(hdr, rec, -1, t1, &p, why, sizeof why) && p.sel == 1, "part: a batch's part is the bound texture's");
        Check(WartPartOf(hdr, rec, -1, (const void *)0x5555, &p, why, sizeof why) && strstr(why, "bound texture"),
              "part: a batch with two parts and neither bound is refused");
    }
    {   // refusals, each naming its check
        unsigned char *hdr = b3 + 0x10 + 8 * 3, *d;
        unsigned char keep[0x70];
        rec = WartBankRecord(b3, 0, 3, why, sizeof why);
        d = (unsigned char *)rec + TpRd32(rec + 0xC);
        memcpy(keep, d, 0x70);
        Wr32(d + 0x28, 0x31545844u);  // DXT1
        Check(WartPartOf(hdr, rec, 0, NULL, &p, why, sizeof why) && strstr(why, "format 31545844"), "refused: a DXT1 part, named");
        memcpy(d, keep, 0x70);
        Wr16(hdr, 32);
        Check(WartPartOf(hdr, rec, 0, NULL, &p, why, sizeof why) && strstr(why, "is 16x8, the header 32x8"), "refused: header size differs");
        Wr16(hdr, 16);
        Wr32(d + 0x30, 100);
        Check(WartPartOf(hdr, rec, 0, NULL, &p, why, sizeof why) && strstr(why, "level 0 is 100 bytes"), "refused: level 0 size");
        memcpy(d, keep, 0x70);
        memset(d + 0x1C, 0, sizeof(void *));
        Check(WartPartOf(hdr, rec, 0, NULL, &p, why, sizeof why) && strstr(why, "no texture yet"), "refused: no texture yet");
        memcpy(d, keep, 0x70);
        Wr32((unsigned char *)rec + 4, 0);
        Check(WartPartOf(hdr, rec, 0, NULL, &p, why, sizeof why) && strstr(why, "0 Direct3D parts"), "refused: a record of no parts");
        Wr32((unsigned char *)rec + 4, 1);
        Check(!WartPartOf(hdr, rec, 0, NULL, &p, why, sizeof why), "restored: accepted again");
    }
    {   // the walk: not past lo; nothing that is not a bank; a header that is not in its bank's table
        b1 = MakeBank(0x10000, 1, kOne, 16, 16);
        Check(WartBankOf(b1 + 0x18, b1, &idx, &n) == b1 && idx == 0 && n == 1, "walk: a bank of one, header at +0x18");
        Check(!WartBankOf(b1 + 0x18, b1 + 1, &idx, &n), "walk: never reads below lo");
        Wr32(b1 + 0x10, 0x20);
        Check(!WartBankOf(b1 + 0x18, b1, &idx, &n), "walk: the table must point at the header");
        Wr32(b1 + 0x10, 0x18);
        Wr32(b1 + 0x14, 0x8);  // the record inside the table: refused
        Check(!WartBankRecord(b1, 0, 1, why, sizeof why) && strstr(why, "out of range"), "record: an offset inside the table is refused");
        memset(g_bank + 0x18000, 0, 0x4000);
        Check(!WartBankOf(g_bank + 0x1A000, g_bank + 0x18000, &idx, &n), "walk: zeros are no bank");
    }
}

// The real Options backdrop (snap_option.bin, read only when the game is on this machine): its header at bank + 0x18
// leads to the record's part and the key a42d8d319a17db0b (the pack's key; texpack logs the same at 0x42AD2D).
static void TestRealOption(void)
{
    static const char *const kPaths[] = { "data\\snap_option.bin", NULL };  /* from the data folder of your Silent Hill 4 install (skipped if absent) */
    FILE *f = NULL;
    unsigned char *d;
    long len;
    unsigned idx, n;
    char why[160];
    WartPart p;
    const unsigned char *bank, *hdr, *rec;
    int i;
    for (i = 0; kPaths[i] && !(f = fopen(kPaths[i], "rb")); ++i) {}
    if (!f) {
        printf("note  snap_option.bin not found: the real-bank check is skipped\n");
        return;
    }
    fseek(f, 0, SEEK_END);
    len = ftell(f);
    fseek(f, 0, SEEK_SET);
    d = (unsigned char *)malloc((size_t)len);
    if (!d || fread(d, 1, (size_t)len, f) != (size_t)len) {
        fclose(f);
        free(d);
        Check(0, "real: snap_option.bin read");
        return;
    }
    fclose(f);
    hdr = d + TpRd32(d + 4) + 0x18;  // the container's entry 0 (offset at +4), its header 0
    Check(WartRd16(hdr) == 512 && WartRd16(hdr + 4) == 512 && TpRd32(hdr + 0xC) == 0,
          "real: the header is 512 x 512 and its +0xC is 0 (v3.63.0 gave up there)");
    bank = WartBankOf(hdr, d, &idx, &n);
    rec = bank ? WartBankRecord(bank, idx, n, why, sizeof why) : NULL;
    Check(bank == d + TpRd32(d + 4) && idx == 0 && n == 1 && rec, "real: the walk finds the bank and its record");
    if (rec) {
        const unsigned char *t = rec + TpRd32(rec + 0xC);
        void *fake = (void *)0x1234;
        memcpy((unsigned char *)t + 0x1C, &fake, sizeof fake);  // (the file has no texture; the game's part has one)
        Check(!WartPartOf(hdr, rec, -1, NULL, &p, why, sizeof why) && TpKeyOf(p.l0, p.n) == 0xa42d8d319a17db0bull,
              "real: the part's level 0 hashes to a42d8d319a17db0b (the pack's key)");
    }
    free(d);
}

// ---------------------------------------------------------------- v3.64 WS364: the clip's frames, and the page slide
// 1. WartClipFrameWanted: Wide Art (WA363) or black strips (WS364) drawn in this frame, each behind its own hidden switch;
//    never before the first frame end, never a frame later; with BlackSidesClip off exactly v3.63.3's rule.
// 2. The Options page slide (decomp OptionsPageSlide 0x526210: x = 512 (1 - n / 10) * -dir, and the faint copies at
//    +-512 n / 10; rows from x + 0x8C) at every wide size of the Aspect Ratio row, in the interface set (canvas 0 .. 512
//    = clip x -1 / S .. 1 / S, moved by the edge alignment -1 / w): every canvas x inside the 4:3 box is kept, every one
//    a screen pixel or more outside it is clipped, so no slide position lands in the black strips; and the slide does
//    reach the strips (without the clip it would show there: the user's report).
static void TestClipFrames(void)
{
    unsigned f, af, bf;
    int ai, a, i, bad = 0, reach = 0, kept = 0, n, dir;
    char msg[200];
    float p[2][4];
    Check(!WartClipFrameWanted(0, 1, 0, 1, 0), "clip frames: none before the first frame end (every count still 0)");
    Check(WartClipFrameWanted(5, 1, 5, 1, 0), "clip frames: Wide Art drawn in this frame");
    Check(!WartClipFrameWanted(5, 0, 5, 1, 0), "clip frames: WideArtClip=0: not for Wide Art");
    Check(WartClipFrameWanted(5, 1, 4, 1, 5), "clip frames: black strips drawn in this frame (WS364)");
    Check(!WartClipFrameWanted(5, 1, 4, 0, 5), "clip frames: BlackSidesClip=0: not for black strips");
    Check(WartClipFrameWanted(5, 0, 5, 1, 5), "clip frames: WideArtClip=0 does not turn off the black strips' clip");
    Check(!WartClipFrameWanted(6, 1, 5, 1, 5), "clip frames: a frame later: none (each frame arms it again with its backdrop)");
    for (f = 0; f < 4; ++f)
        for (af = 0; af < 4; ++af)
            for (bf = 0; bf < 4; ++bf)
                for (ai = 0; ai < 2; ++ai)
                    if (WartClipFrameWanted(f, ai, af, 0, bf) != (ai && f && af == f)) ++bad;
    Check(!bad, "clip frames: BlackSidesClip=0 is exactly v3.63.3's rule (WideArtClip && frame && artFrame == frame)");
    for (a = 0; a < 5; ++a)
        for (i = 0; i < 6; ++i) {
            const int w = kSizes[a][i][0], h = kSizes[a][i][1];
            const float s = (float)w / (float)h * 0.75f, dx = -1.0f / (float)w;
            const double unitsPerPx = 512.0 * s / w;  // canvas units a screen pixel (the 4:3 box is w / S pixels wide)
            double x;
            if (s <= 1.001f) continue;
            bad = 0;
            WartClipPlanes(s, dx, w, p);
            for (x = -520.0; x <= 1032.0; x += 0.25) {  // every canvas x a slide reaches (glyph corners included)
                const double ndc = (x - 256.0) / 256.0 / s + dx;
                const int in = p[0][0] * ndc + p[0][3] >= 0.0 && p[1][0] * ndc + p[1][3] >= 0.0;
                if (x >= 0.0 && x <= 512.0 && !in) ++bad;                                           // the box cut
                if ((x <= -unitsPerPx || x >= 512.0 + unitsPerPx) && in) ++bad;                     // shows in a strip
                kept += in;
            }
            for (n = 0; n <= 10; ++n)
                for (dir = -1; dir <= 1; dir += 2) {
                    const int sx = (int)(512.0f * (1.0f - 0.1f * (float)n) * (float)-dir), g = (int)(512.0f * (float)dir * 0.1f * (float)n);
                    const double xs[3] = { sx + 0x8C, sx + 0x8C - g, sx + 0x8C + g };  // a row's label; its faint copies
                    int k;
                    for (k = 0; k < 3; ++k) {
                        const double ndc = (xs[k] - 256.0) / 256.0 / s + dx;
                        if ((ndc > -1.0 && ndc < -1.0 / s + dx) || (ndc < 1.0 && ndc > 1.0 / s + dx)) ++reach;  // in a strip
                    }
                }
            sprintf(msg, "slide: %dx%d (S %.3f): the 4:3 box kept, nothing a pixel past it", w, h, s);
            Check(!bad, msg);
        }
    sprintf(msg, "slide: the page slide does reach the strips (%d positions on the screen beside the 4:3 box)", reach);
    Check(reach > 0 && kept > 0, msg);
}

int main(void)
{
    TestManifest();
    TestPack();
    TestBatch();
    TestSprite();
    TestMisc();
    TestHeader();      // v3.63.1 WF363
    TestRealOption();  // v3.63.1 WF363
    TestClipFrames();  // v3.64 WS364
    printf("wideart_sim_test: %d checks, %d failure(s)\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
