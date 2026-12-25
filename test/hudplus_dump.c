// v3.86 U3: pictures of what src\hudplus_sim.h draws, made offline from the dll's own vertices and atlas texels (built by
// test\build_hudplus_test.cmd). Usage: hudplus_dump.exe <out.bin> <stock preview .dds>; then tools\hudplus_render.py makes the sheets.
// The file: tiles, each: sheet[24] label[40] row col w h (32-bit), w x h x 3 bytes.
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hudstyle_sim.h"
#include "hudplus_sim.h"
#include "hudplus_raster.h"

static FILE *g_o;
static RTex g_tex[HSS_N];
static unsigned char *g_pic;                          // 1280 x 360, B G R A
static HstVtx g_v[HST_VTX_HUD];
static int g_peak;
static const char *const kStyle[HSS_N] = { "Stock", "Glass", "Grunge", "Abstract", "Flat" };
static const char *const kLook[8] = { "No filter", "Thermal", "Spirit", "Night Vision", "Night Mono", "Infrared", "Memo Sketch", "?" };

static void Backdrop(RImg *im, float scale, int vision)   // a game picture through a rough stand-in for the filter
{
    int x, y;
    for (y = 0; y < im->h; ++y)
        for (x = 0; x < im->w; ++x) {
            const int sx = 260 + (int)((float)x / scale), sy = 40 + (int)((float)y / scale);
            const unsigned char *q = g_pic + ((sy < 359 ? sy : 359) * 1280 + (sx < 1279 ? sx : 1279)) * 4;
            float *d = im->p + (y * im->w + x) * 3, r = q[2] / 150.0f, g = q[1] / 150.0f, b = q[0] / 150.0f, m = (r + g + b) / 3.0f;
            switch (vision) {
            case HBT_THERMAL: r = 0.35f * m, g = 0.45f * m, b = 0.20f + 1.3f * m; break;
            case HBT_SPIRIT: r = 0.75f * m, g = 0.95f * m, b = 1.15f * m; break;
            case HBT_NV: r = 0.54f * m, g = 1.8f * m, b = 0.72f * m; break;
            case HBT_MONO: r = g = b = 1.8f * m; break;
            case HBT_IR: r = 1.9f * m, g = 1.75f * m, b = 2.0f * m; break;
            case HBT_SKETCH: m = m * 1.4f > 0.75f ? 0.45f : m * 0.84f, r = 0.95f - m, g = 0.90f - m, b = 0.80f - m; break;
            }
            d[0] = HplSat(r), d[1] = HplSat(g), d[2] = HplSat(b);
        }
}
static HstLook Look(int style, int col, int line, int vision)
{
    HstPick p;
    HstLook l;
    p.style = style, p.colMain = col, p.colLine = p.colRing = line, p.opacity = 1.0f, p.bright = 0.70f;
    HstLookMake(&l, &p, vision, 1.0f), l.cells = 1;
    return l;
}
static void Tile(const char *sheet, const char *label, int row, int col, const HstLook *l, const HplIn *in, int W, int H, int x0, int y0, int w, int h, const float *box)
{
    HstBatch b;
    RImg im;
    char s[24] = { 0 }, t[40] = { 0 };
    int i, k[4];
    im.w = w, im.h = h, im.p = (float *)malloc((size_t)w * h * 12);
    Backdrop(&im, (float)H / 360.0f, l->vision);
    HstBegin(&b, g_v, HST_VTX_HUD, (float)W, (float)H);
    if (box) HstPanel(&b, l, HSP_WINDOW, box[0] - 8, box[1] - 8, box[2] + 8, box[3] + 8, 0.0f), HplSample(&b, l, box[0], box[1], box[2], box[3], in);
    else HplDraw(&b, l, in);
    if (b.lost) printf("%s %s: %d triangles LOST\n", sheet, label, b.lost);
    if (b.n > g_peak) g_peak = b.n;
    RDraw(&im, &b, &g_tex[l->style], l->grey, x0, y0);
    strncpy(s, sheet, 23), strncpy(t, label, 39), k[0] = row, k[1] = col, k[2] = w, k[3] = h;
    fwrite(s, 24, 1, g_o), fwrite(t, 40, 1, g_o), fwrite(k, 16, 1, g_o);
    for (i = 0; i < w * h * 3; ++i) fputc((int)(im.p[i] * 255.0f + 0.5f), g_o);
    free(im.p);
}
static void Run(HplState *s, int style, int regen, int regenOn, float from, float to, float sec, float charge, float tail)  // health from -> to within sec, then tail
{
    HplTick k;
    float t;
    k.dt = 1.0f / 60.0f, k.maxHp = 100.0f, k.charge = charge, k.style = style, k.chargeMode = HPL_CHARGE_ALWAYS, k.regenMode = regen, k.regenOn = regenOn;
    for (t = 0.0f; t < sec + tail; t += k.dt) k.health = sec > 0.0f ? from + (to - from) * HplMin(t / sec, 1.0f) : to, HplStep(s, &k);
}
int main(int argc, char **argv)
{
    static const float kHp[5] = { 1.0f, 0.5f, 0.15f, 0.01f, 0.0f };
    static const char *const kTag[4] = { "CLEAR", "HAUNTED", "CURSED", "POSSESSED" };
    static const float kCurse[4] = { 0.12f, 0.40f, 0.78f, 1.0f };
    static HplState S;
    FILE *f;
    HstLook l;
    HplIn in;
    char t[64];
    int st, v, i, j;
    if (argc < 3 || (f = fopen(argv[2], "rb")) == NULL || (g_o = fopen(argv[1], "wb")) == NULL) { printf("usage: hudplus_dump out.bin preview.dds\n"); return 1; }
    g_pic = (unsigned char *)calloc(1280 * 360, 4), fseek(f, 128, SEEK_SET), i = (int)fread(g_pic, 4, 1280 * 360, f), fclose(f);
    for (st = 1; st < HSS_N; ++st) RAtlas(&g_tex[st], st);
    for (st = 1; st < HSS_N; ++st)
        for (i = 0; i < 5; ++i) {                     // 1: styles x health, 1440 lines
            sprintf(t, "%s %d%%", kStyle[st], (int)(kHp[i] * 100.0f + 0.5f)), l = Look(st, HSC_PINK, HSC_PINK, HBT_STOCK), HplRest(&in, kHp[i], i == 0 ? 0.0f : i == 1 ? 0.4f : 1.0f), in.secs = 0.75f;
            Tile("1_styles", t, st - 1, i, &l, &in, 2560, 1440, 60, 60, 330, 330, NULL);
        }
    for (v = 0; v < 7; ++v)
        for (st = 1; st < HSS_N; ++st)
            for (i = 0; i < 3; ++i) {                 // 2: every style under every look (720 lines, doubled by the renderer)
                char sh[24];
                sprintf(sh, "2_looks_%s", kStyle[st]), sprintf(t, "%s %d%%", kLook[v], (int)(kHp[i] * 100.0f + 0.5f)), l = Look(st, HSC_PINK, HSC_PINK, v), HplRest(&in, kHp[i], i == 1 ? 0.6f : (float)(i / 2)), in.secs = 0.40f;
                Tile(sh, t, i, v, &l, &in, 1920, 1080, 44, 44, 250, 250, NULL);
            }
    for (st = 1; st < HSS_N; ++st)
        for (v = 0; v < 7; v += v == 0 ? 1 : 1) {     // 3: in motion: a hit, a regen, Always, at each look
            static const char *const kM[4] = { "hit", "regen", "always", "low" };
            for (i = 0; i < 4; ++i) {
                char sh[24];
                memset(&S, 0, sizeof S);
                if (i == 0) Run(&S, st, 1, 0, 0.9f, 0.9f, 0.5f, 0.0f, 0.0f), Run(&S, st, 1, 0, 0.55f, 0.55f, 0.0f, 0.0f, 0.13f);
                if (i == 1) Run(&S, st, 1, 1, 0.30f, 0.45f, 2.2f, 0.3f, 0.0f);
                if (i == 2) Run(&S, st, 2, 0, 0.70f, 0.70f, 4.0f, 1.0f, 0.0f);
                if (i == 3) Run(&S, st, 1, 0, 0.10f, 0.10f, 1.79f, 0.0f, 0.0f);
                HplRest(&in, 1.0f, 0.0f), HplTake(&in, &S), l = Look(st, HSC_PINK, HSC_PINK, v);
                sprintf(sh, "3_motion_%s", kStyle[st]), sprintf(t, "%s %s", kLook[v], kM[i]);
                Tile(sh, t, i, v, &l, &in, 1920, 1080, 44, 44, 250, 250, NULL);
            }
        }
    for (v = 0; v < 7; ++v)
        for (i = 0; i < 4; ++i) {                     // 4: the player's curse ring
            l = Look(HSS_GLASS, HSC_PINK, HSC_PINK, v), HplRest(&in, 1.0f, 0.0f), in.curseOn = 1, in.curse = kCurse[i], in.curseStage = i, in.curseTag = "PLAYER", in.curseName = kTag[i], in.curseLabelA = 1.0f;
            in.squeeze = 1920.0f / 1080.0f * 0.75f, in.secs = 0.07f;
            sprintf(t, "%s %s", kLook[v], kTag[i]), Tile("4_curse", t, i, v, &l, &in, 1920, 1080, 1420, 30, 200, 170, NULL);
        }
    for (i = 0; i < 3; ++i)                           // 5: the sample in a box: 480, 720, 1440 lines; with and without the ring; no atlas
        for (j = 0; j < 4; ++j) {
            static const int kW[3] = { 640, 1280, 2560 }, kH[3] = { 480, 720, 1440 };
            const float u = (float)kH[i] / 720.0f, box[4] = { 20 * u, 20 * u, 20 * u + (j == 1 ? 230 * u : 150 * u), 170 * u };
            l = Look(j == 3 ? HSS_FLAT : HSS_GLASS, HSC_RED, HSC_SILVER, HBT_STOCK), HplRest(&in, 0.72f, 0.45f), in.curseOn = j == 1, in.curse = 0.78f, in.curseStage = 2, in.curseTag = "PLAYER", in.curseName = "CURSED", in.curseLabelA = 1.0f;
            l.cells = j != 2;
            sprintf(t, "%d lines %s", kH[i], j == 0 ? "" : j == 1 ? "+ curse" : j == 2 ? "no atlas" : "Flat Red/Silver"), Tile("5_sample", t, i, j, &l, &in, kW[i], kH[i], 0, 0, (int)(270 * u), (int)(190 * u), box);
        }
    for (st = 1; st < HSS_N; ++st)
        for (i = 0; i < HSC_N; ++i) {                 // 6: the six colours at 480 lines and size 100 %
            static const char *const kC[HSC_N] = { "Pink", "Cyan", "Gold", "Red", "Green", "Silver" };
            l = Look(st, i, i, HBT_STOCK), HplRest(&in, 0.62f, 0.35f), sprintf(t, "%s %s", kStyle[st], kC[i]), Tile("6_colours_480", t, st - 1, i, &l, &in, 640, 480, 15, 15, 120, 120, NULL);
        }
    for (v = 0; v < 7; ++v)                           // 7: the user's own HUD: Flat, Health Red, Outline Silver, Ring Silver
        for (i = 0; i < 5; ++i) {
            static const char *const kM[5] = { "100%", "50% charging", "15% full charge", "hit", "regen" };
            memset(&S, 0, sizeof S), l = Look(HSS_FLAT, HSC_RED, HSC_SILVER, v);
            if (i < 3) HplRest(&in, i == 0 ? 1.0f : i == 2 ? 0.15f : 0.5f, i == 1 ? 0.6f : i == 2 ? 1.0f : 0.0f), in.secs = 0.40f;
            if (i == 3) Run(&S, HSS_FLAT, 1, 0, 0.9f, 0.9f, 0.5f, 0.0f, 0.0f), Run(&S, HSS_FLAT, 1, 0, 0.55f, 0.55f, 0.0f, 0.0f, 0.13f);
            if (i == 4) Run(&S, HSS_FLAT, 1, 1, 0.30f, 0.62f, 2.2f, 0.3f, 0.0f);
            if (i > 2) HplRest(&in, 1.0f, 0.0f), HplTake(&in, &S);
            sprintf(t, "%s %s", kLook[v], kM[i]), Tile("7_flat_red_silver", t, i, v, &l, &in, 1920, 1080, 44, 44, 250, 250, NULL);
        }
    fclose(g_o), printf("vertex peak %d\n", g_peak);
    return 0;
}
