// v4.7.0 HDBAR: pictures of what src\stockbar_sim.h draws, made offline from the dll's own vertices (test\build_stockbar_test.cmd dump).
// Usage: stockbar_dump.exe <out.bin> <gauge.bgra>. The file: tiles, each: sheet[24] label[40] w h (32-bit), w x h x 3 bytes; the game's own gauge
// (its picture through the numbers of its draw) is the tile "game". Then tools\stockbar_sheets.py makes the sheets.
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hudstyle_sim.h"
#include "hudplus_sim.h"
#include "hudplus_raster.h"
#include "hudbox_sim.h"
#include "stockbar_sim.h"

static FILE *g_o;
static HstVtx g_v[HST_VTX_HUD];
static unsigned char g_tex[256 * 256 * 4];
static int g_peak, g_lost;
static const char *const kFx[STBF_N] = { "Off", "Glowing Frame", "Lit Marks", "Surge", "Hot Metal" };
static const char *const kCol[STBC_N] = { "Original", "Pink", "Cyan", "Gold", "Red", "Green", "Silver" };
static const char *const kLook[5] = { "No filter", "Thermal", "Spirit", "Night Vision", "Night Mono" };

static void Ground(RImg *im, int vision)
{
    int x, y;
    for (y = 0; y < im->h; ++y)
        for (x = 0; x < im->w; ++x) {
            const float n = 0.085f + 0.05f * HplHash2(x / 3, y / 3, 3u) + 0.16f * (float)x / (float)im->w;
            float *d = im->p + (y * im->w + x) * 3;
            d[0] = n * 1.04f, d[1] = n, d[2] = n * 0.94f;
            if (vision == HBT_THERMAL) d[0] = 0.3f * n, d[1] = 0.4f * n, d[2] = 0.18f + 1.2f * n;
            if (vision == HBT_SPIRIT) d[0] = 0.8f * n, d[1] = n, d[2] = 1.3f * n;
            if (vision == HBT_NV) d[0] = 0.5f * n, d[1] = 1.8f * n, d[2] = 0.7f * n;
            if (vision == HBT_MONO) d[0] = d[1] = d[2] = 1.8f * n;
        }
}
static void Out(const char *sheet, const char *label, const RImg *im)
{
    char a[24] = { 0 }, b[40] = { 0 };
    int i;
    strncpy(a, sheet, 23), strncpy(b, label, 39);
    fwrite(a, 1, 24, g_o), fwrite(b, 1, 40, g_o), fwrite(&im->w, 4, 1, g_o), fwrite(&im->h, 4, 1, g_o);
    for (i = 0; i < im->w * im->h * 3; ++i) { const float v = im->p[i] < 0.0f ? 0.0f : im->p[i] > 1.0f ? 1.0f : im->p[i]; fputc((int)(v * 255.0f + 0.5f), g_o); }
}
static void Rest(StbIn *in, float W, float H, float size)
{
    memset(in, 0, sizeof *in);
    StbPlace(in, W, H, HwSqueeze((int)W, (int)H), 0.0f, 0.0f, 0.0f, size);
    in->a = in->vis = in->dial = 1.0f, in->hp = 0.8f;
}
static void Draw(RImg *im, const StbIn *in, int vision, float W, float H, int offX, int offY)
{
    HstPick pick = { HSS_GLASS, 0, 0, 0, 1.0f, 0.7f };
    HstLook l;
    HstBatch b;
    HstLookMake(&l, &pick, vision, 1.0f);
    HstBegin(&b, g_v, HST_VTX_HUD, W, H);
    StbDraw(&b, &l, in);
    if (b.n > g_peak) g_peak = b.n;
    g_lost += b.lost;
    RDraw(im, &b, NULL, 0, offX, offY);
}
static void Quad(RImg *im, float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, const float c[4], int offX, int offY)  // the game's sprite, as it draws it: linear, straight alpha
{
    int x, y, i, k;
    for (y = 0; y < im->h; ++y)
        for (x = 0; x < im->w; ++x) {
            const float px = (float)(x + offX) + 0.5f, py = (float)(y + offY) + 0.5f;
            float u, v, fx, fy, t[4] = { 0 }, *d = im->p + (y * im->w + x) * 3;
            int tx, ty;
            if (px < x0 || px >= x1 || py < y0 || py >= y1) continue;
            u = u0 + (u1 - u0) * (px - x0) / (x1 - x0) - 0.5f, v = v0 + (v1 - v0) * (py - y0) / (y1 - y0) - 0.5f;
            tx = (int)floorf(u), ty = (int)floorf(v), fx = u - (float)tx, fy = v - (float)ty;
            for (i = 0; i < 4; ++i) {
                const unsigned char *q = g_tex + (((ty + (i >> 1)) & 255) * 256 + ((tx + (i & 1)) & 255)) * 4;
                const float w = (i & 1 ? fx : 1.0f - fx) * (i >> 1 ? fy : 1.0f - fy) / 255.0f;
                t[0] += w * q[2], t[1] += w * q[1], t[2] += w * q[0], t[3] += w * q[3];
            }
            for (k = 0; k < 3; ++k) { const float a = t[3] * c[3]; d[k] = d[k] * (1.0f - a) + t[k] * c[k] * a; }
        }
}
static void Game(RImg *im, float W, float H, float hp, int offX, int offY)
{
    StbIn in;
    float f[4], c[4] = { 1.0f, 1.0f, 1.0f, 0.4375f };
    const unsigned rgb = StbOwnRgb(hp, 0, 0.0f);
    Rest(&in, W, H, 1.0f);
    f[0] = (float)(rgb >> 16) / 255.0f, f[1] = (float)(rgb >> 8 & 255) / 255.0f, f[2] = (float)(rgb & 255) / 255.0f, f[3] = 0.7f;
    Quad(im, in.x + 19.0f * in.kx, in.y + 22.0f * in.ky, in.x + (19.0f + 134.0f * hp) * in.kx, in.y + 27.0f * in.ky, 248, 49, 256, 54, f, offX, offY);
    Quad(im, in.x, in.y, in.x + 200.0f * in.kx, in.y + 47.0f * in.ky, 0, 0, 200, 47, c, offX, offY);
}
static RImg Img(int w, int h, int vision) { RImg im; im.w = w, im.h = h, im.p = (float *)calloc((size_t)w * h * 3, sizeof(float)); Ground(&im, vision); return im; }
static void Crop(const StbIn *in, int *ox, int *oy, int *w, int *h)
{
    *ox = (int)(in->x - 4.0f * in->kx), *oy = (int)(in->y + 2.0f * in->ky), *w = (int)(208.0f * in->kx), *h = (int)(44.0f * in->ky);
}
int main(int argc, char **argv)
{
    static const int kS[5][2] = { { 1280, 720 }, { 1920, 1080 }, { 2560, 1440 }, { 3840, 2160 }, { 1024, 768 } };
    static const float kQ[4] = { 0.35f, 0.80f, 1.0f, 1.0f };
    static const char *const kAt[4] = { "35 %", "80 %", "flash", "pulse" };
    FILE *t = argc > 2 ? fopen(argv[2], "rb") : NULL;
    int i, k, v, ox, oy, w, h;
    char s[64], n[40];
    StbIn in;
    RImg im;
    if (!t || fread(g_tex, 1, sizeof g_tex, t) != sizeof g_tex || !(g_o = fopen(argv[1], "wb"))) return printf("usage: stockbar_dump out.bin gauge.bgra\n"), 1;
    for (i = 0; i < 5; ++i) {                          // the place and the size: the game's own and ours, pixel for pixel
        const float W = (float)kS[i][0], H = (float)kS[i][1];
        sprintf(s, "size%d", kS[i][1]);
        for (k = 0; k < 3; ++k) {
            Rest(&in, W, H, 1.0f), Crop(&in, &ox, &oy, &w, &h);
            im = Img(w, h, 0);
            in.hp = 0.62f;
            if (k == 0) Game(&im, W, H, in.hp, ox, oy);
            if (k == 2) in.fx = STBF_FRAME, in.charge = 0.8f;
            if (k) Draw(&im, &in, 0, W, H, ox, oy);
            sprintf(n, "%dx%d %s", kS[i][0], kS[i][1], k == 0 ? "the game's" : k == 1 ? "HD" : "HD, charging"), Out(s, n, &im), free(im.p);
        }
    }
    for (v = 0; v < 5; ++v)                            // the effects, under no filter and the four
        for (i = STBF_FRAME; i < STBF_N; ++i)
            for (k = 0; k < 4; ++k) {
                Rest(&in, 1920.0f, 1080.0f, 1.0f), Crop(&in, &ox, &oy, &w, &h);
                in.fx = i, in.charge = kQ[k], in.flash = k == 2 ? 0.85f : 0.0f, in.t = 7.53f, in.run = 0.3f, in.hp = 0.8f, in.col = v ? 0 : i == 1 ? 4 : i == 2 ? 3 : i == 3 ? 2 : 1;
                im = Img(w, h, v), Draw(&im, &in, v, 1920.0f, 1080.0f, ox, oy);
                sprintf(s, "fx_%d", v), sprintf(n, "%s, %s", kFx[i], kAt[k]), Out(s, n, &im), free(im.p);
            }
    for (i = 0; i < STBC_N; ++i)                       // the colours: fill, line and dial
        for (k = 0; k < 3; ++k) {
            Rest(&in, 1920.0f, 1080.0f, 1.0f), Crop(&in, &ox, &oy, &w, &h);
            in.col = in.ring = i, in.line = k == 1 ? i : 0, in.charge = k ? 0.55f : 0.0f, in.hp = k == 0 ? 1.0f : k == 1 ? 0.55f : 0.22f, in.lost = k == 2 ? 0.2f : 0.0f, in.gain = k == 1 ? 0.12f : 0.0f;
            im = Img(w, h, 0), Draw(&im, &in, 0, 1920.0f, 1080.0f, ox, oy);
            sprintf(n, "%s%s", kCol[i], k == 0 ? ", full" : k == 1 ? " + line, a heal" : ", low, after a hit"), Out("colours", n, &im), free(im.p);
        }
    for (i = 0; i < 6; ++i) {                          // the sizes of the row, the regen light, a fade
        static const float kZ[6] = { 0.5f, 1.0f, 2.0f, 1.0f, 1.0f, 1.0f };
        Rest(&in, 1920.0f, 1080.0f, kZ[i]), Crop(&in, &ox, &oy, &w, &h);
        if (i == 3) in.regen = 1.0f, in.t = 1.0f;
        if (i == 4) in.a = 0.35f;
        if (i == 5) in.dial = 0.0f, in.hp = 0.02f;
        im = Img(w, h, 0), Draw(&im, &in, 0, 1920.0f, 1080.0f, ox, oy);
        Out("rows", i == 0 ? "50 %" : i == 1 ? "100 %" : i == 2 ? "200 %" : i == 3 ? "Regen" : i == 4 ? "Opacity 35 %" : "no dial, health 2 %", &im), free(im.p);
    }
    for (i = 0; i < 6; ++i) {                          // the samples of the Options pages (menupv_sim.h PvwStock's place and size): 720p, 1080p, 4K; Size 50 %, 200 %
        static const int kW[6] = { 1280, 1920, 3840, 1920, 1920, 1024 }, kH[6] = { 720, 1080, 2160, 1080, 1080, 768 };
        const float size = i == 3 ? 0.5f : i == 4 ? 2.0f : 1.0f, S_ = HwSqueeze(kW[i], kH[i]), sx = 0.5f * (float)kW[i] / (512.0f * S_), sy = 0.5f * (float)kH[i] / 448.0f, z = 0.96f * (size < 1.0f ? 0.4f + 0.4f * size : 0.56f + 0.24f * size);
        Rest(&in, (float)kW[i], (float)kH[i], 1.0f);
        w = (int)(212.0f * sx), h = (int)(50.0f * sy), in.x = 0.5f * (float)w - 100.0f * sx * z, in.y = 0.5f * (float)h - 24.0f * sy * z, in.kx = sx * z, in.ky = sy * z;
        in.fx = STBF_FRAME, in.charge = 0.6f, im = Img(w, h, 0), Draw(&im, &in, 0, (float)w, (float)h, 0, 0);
        sprintf(n, "%dx%d, Size %.0f %%", kW[i], kH[i], size * 100.0f), Out("samples", n, &im), free(im.p);
    }
    fclose(g_o);
    return printf("peak %d of %d vertices, %d lost\n", g_peak, HST_VTX_HUD, g_lost), g_lost != 0;
}
