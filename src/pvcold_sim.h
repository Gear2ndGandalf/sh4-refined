// ================================================================ v3.61 PV361: the preview picture without its ghosts (pure)
// staging/v361_feedback/w1_preview/PLAN.md (USER_FEEDBACK_v360 issue 6: "Ghost in our preview is not invisible in Thermal
// Vision"). In play Thermal Vision hides a ghost (screenfx.inc ThermHidesBody: its draw is skipped, the wall behind it
// shows). A preview picture (F7's, the shipped one, a pause's) holds the ghost's own pixels, so Thermal's palette drew it
// as a cold figure. The cold layer replaces those pixels with the background around them, filled in from all four sides;
// the Effects page draws it over the picture before the Thermal pass, so the ghost is gone as in play. Pure C (no D3D, no
// files): included through preview_sim.h by preview.inc and by test/preview_sim_test.c.
//
// 1. PvcMask: the ghosts' pixels. The source is the ghosts alone drawn over black (preview.inc: Spirit Vision's ghost
//    redraw GvRedraw, copied before the auras, veins and fires; its glow never drops under ~40 / 255: GV_GLOW_FLOOR x the
//    pulse), any channel >= PVC_LIT. Then closed (gaps up to 2 x PVC_CLOSE px between limbs) and grown by PVC_EDGE px
//    (the soft edge the ghost leaves on the picture).
// 2. PvcFill: each masked pixel = the inverse-distance mean of the four nearest unmasked samples left / right / up / down
//    (each sample the mean of up to PVC_TAP pixels beyond the mask's edge), then one 3 x 3 smoothing of the filled pixels
//    (the seams between the row and the column estimates). A replacement that comes out exactly black is stored as
//    0x010101 (a black pixel is a run in the layer file: "keep the picture").
// 3. PvShotShadows (issue 7): whether F7's frame held the game's real-time shadows (the game's Shadows switch Off: none).
#ifndef PVCOLD_SIM_H
#define PVCOLD_SIM_H
#include <stdlib.h>
#include <string.h>
#include "pvlayer_sim.h"

#define PVC_LIT 16u   // a ghost pixel in the ghosts-alone frame: any channel at least this
#define PVC_CLOSE 5   // px: gaps up to twice this between the ghost's parts are closed (veins crossing it, a hand)
#define PVC_EDGE 4    // px: the mask grown by this around the ghost (its soft edge; the redraw can sit a few px off the
                      // picture's figure: the user's 17:33 shot, about 4 px at 1280 x 720)
#define PVC_TAP 3     // px: a side's sample is the mean of up to this many unmasked pixels beyond the edge

static int PvcLit(PvlU32 p)
{
    return (p & 0xFFu) >= PVC_LIT || (p >> 8 & 0xFFu) >= PVC_LIT || (p >> 16 & 0xFFu) >= PVC_LIT;
}
// one pass of a square structuring element along rows (vert 0) or columns (vert 1): dilate (erode 0: any set within r) or
// erode (erode 1: all set within r; outside the picture counts as set, so the picture's border does not eat the mask)
static void PvcMorph(const unsigned char *in, unsigned char *out, int w, int h, int r, int vert, int erode)
{
    const int lines = vert ? w : h, len = vert ? h : w, step = vert ? w : 1, lstep = vert ? 1 : w;
    int l, i;
    for (l = 0; l < lines; ++l) {
        const unsigned char *a = in + (size_t)l * lstep;
        unsigned char *o = out + (size_t)l * lstep;
        int n = 0;  // set pixels inside the window [i - r, i + r] (within the line)
        for (i = 0; i < r && i < len; ++i) n += a[(size_t)i * step] != 0;
        for (i = 0; i < len; ++i) {
            const int in0 = i + r, out0 = i - r - 1;
            int win, inside;
            if (in0 < len) n += a[(size_t)in0 * step] != 0;
            if (out0 >= 0) n -= a[(size_t)out0 * step] != 0;
            inside = (in0 < len ? in0 : len - 1) - (i - r > 0 ? i - r : 0) + 1;
            win = 2 * r + 1;
            o[(size_t)i * step] = (unsigned char)(erode ? n + (win - inside) == win : n > 0);
        }
    }
}
// the ghosts-alone frame (w x h BGRX) -> mask (w x h bytes, 1 = a ghost's pixel); tmp: w x h bytes. Returns the masked count
static size_t PvcMask(const PvlU32 *ghost, int w, int h, unsigned char *mask, unsigned char *tmp)
{
    const size_t n = (size_t)w * h;
    size_t i, c = 0;
    for (i = 0; i < n; ++i) mask[i] = (unsigned char)PvcLit(ghost[i]);
    PvcMorph(mask, tmp, w, h, PVC_CLOSE + PVC_EDGE, 0, 0);
    PvcMorph(tmp, mask, w, h, PVC_CLOSE + PVC_EDGE, 1, 0);
    PvcMorph(mask, tmp, w, h, PVC_CLOSE, 0, 1);
    PvcMorph(tmp, mask, w, h, PVC_CLOSE, 1, 1);
    for (i = 0; i < n; ++i) c += mask[i];
    return c;
}
typedef struct { float r, g, b, w; } PvcAcc;
// a side's sample from (x, y) on, stepping (dx, dy), at most PVC_TAP unmasked pixels before the next masked one or the edge
static int PvcSample(const PvlU32 *pic, const unsigned char *mask, int w, int h, int x, int y, int dx, int dy, float rgb[3])
{
    int t, k = 0;
    rgb[0] = rgb[1] = rgb[2] = 0.0f;
    for (t = 0; t < PVC_TAP; ++t, x += dx, y += dy) {
        PvlU32 p;
        if (x < 0 || y < 0 || x >= w || y >= h || mask[(size_t)y * w + x]) break;
        p = pic[(size_t)y * w + x];
        rgb[0] += (float)(p >> 16 & 0xFFu), rgb[1] += (float)(p >> 8 & 0xFFu), rgb[2] += (float)(p & 0xFFu);
        ++k;
    }
    if (!k) return 0;
    rgb[0] /= (float)k, rgb[1] /= (float)k, rgb[2] /= (float)k;
    return 1;
}
static void PvcAdd(PvcAcc *a, const float rgb[3], int d)
{
    const float k = 1.0f / (float)d;
    a->r += rgb[0] * k, a->g += rgb[1] * k, a->b += rgb[2] * k, a->w += k;
}
static PvlU32 PvcPix(float r, float g, float b)
{
    const PvlU32 R = (PvlU32)(r < 0.0f ? 0.0f : r > 255.0f ? 255.0f : r + 0.5f), G = (PvlU32)(g < 0.0f ? 0.0f : g > 255.0f ? 255.0f : g + 0.5f),
                 B = (PvlU32)(b < 0.0f ? 0.0f : b > 255.0f ? 255.0f : b + 0.5f);
    const PvlU32 p = R << 16 | G << 8 | B;
    return p ? p : 0x010101u;  // (black is a run in the file: "keep the picture")
}
// pic (w x h BGRX) and its mask -> out (w x h BGRX, zeroed here): 0 where the picture stays, the fill where it was masked.
// Returns the filled pixels; 0 also when the work memory could not be had (out stays all 0: nothing replaced)
static size_t PvcFill(const PvlU32 *pic, const unsigned char *mask, int w, int h, PvlU32 *out)
{
    int x, y, x0 = w, y0 = h, x1 = -1, y1 = -1, bw, bh;
    size_t filled = 0;
    PvcAcc *acc, all = { 0, 0, 0, 0 };
    memset(out, 0, (size_t)w * h * 4);
    for (y = 0; y < h; ++y)
        for (x = 0; x < w; ++x)
            if (mask[(size_t)y * w + x]) {
                if (x < x0) x0 = x;
                if (x > x1) x1 = x;
                if (y < y0) y0 = y;
                if (y > y1) y1 = y;
            }
    if (x1 < 0) return 0;
    bw = x1 - x0 + 1, bh = y1 - y0 + 1;
    if ((acc = (PvcAcc *)calloc((size_t)bw * bh, sizeof *acc)) == NULL) return 0;
    for (y = y0; y <= y1; ++y)  // rows: each run of masked pixels takes its left and right samples
        for (x = x0; x <= x1;) {
            int a = x, b, i, hl, hr;
            float L[3], R[3];
            if (!mask[(size_t)y * w + x]) { ++x; continue; }
            for (b = a; b < w && mask[(size_t)y * w + b]; ++b) {}
            hl = PvcSample(pic, mask, w, h, a - 1, y, -1, 0, L), hr = PvcSample(pic, mask, w, h, b, y, 1, 0, R);
            if (hl) all.r += L[0], all.g += L[1], all.b += L[2], all.w += 1.0f;
            if (hr) all.r += R[0], all.g += R[1], all.b += R[2], all.w += 1.0f;
            for (i = a; i < b; ++i) {
                PvcAcc *c = &acc[(size_t)(y - y0) * bw + (i - x0)];
                if (hl) PvcAdd(c, L, i - a + 1);
                if (hr) PvcAdd(c, R, b - i);
            }
            x = b;
        }
    for (x = x0; x <= x1; ++x)  // columns: up and down
        for (y = y0; y <= y1;) {
            int a = y, b, i, hu, hd;
            float U[3], D[3];
            if (!mask[(size_t)y * w + x]) { ++y; continue; }
            for (b = a; b < h && mask[(size_t)b * w + x]; ++b) {}
            hu = PvcSample(pic, mask, w, h, x, a - 1, 0, -1, U), hd = PvcSample(pic, mask, w, h, x, b, 0, 1, D);
            for (i = a; i < b; ++i) {
                PvcAcc *c = &acc[(size_t)(i - y0) * bw + (x - x0)];
                if (hu) PvcAdd(c, U, i - a + 1);
                if (hd) PvcAdd(c, D, b - i);
            }
            y = b;
        }
    for (y = y0; y <= y1; ++y)  // the estimate (no sample on any side: the mean of every edge sample, else mid grey)
        for (x = x0; x <= x1; ++x) {
            const PvcAcc *c = &acc[(size_t)(y - y0) * bw + (x - x0)];
            if (!mask[(size_t)y * w + x]) continue;
            if (c->w > 0.0f) out[(size_t)y * w + x] = PvcPix(c->r / c->w, c->g / c->w, c->b / c->w);
            else if (all.w > 0.0f) out[(size_t)y * w + x] = PvcPix(all.r / all.w, all.g / all.w, all.b / all.w);
            else out[(size_t)y * w + x] = 0x808080u;
            ++filled;
        }
    for (y = y0; y <= y1; ++y)  // one 3 x 3 smoothing of the filled pixels (masked neighbours: the fill; others: the picture)
        for (x = x0; x <= x1; ++x) {
            float s[3] = { 0, 0, 0 };
            int k = 0, i, j;
            if (!mask[(size_t)y * w + x]) continue;
            for (j = -1; j <= 1; ++j)
                for (i = -1; i <= 1; ++i) {
                    const int u = x + i, v = y + j;
                    PvlU32 p;
                    if (u < 0 || v < 0 || u >= w || v >= h) continue;
                    p = mask[(size_t)v * w + u] ? out[(size_t)v * w + u] : pic[(size_t)v * w + u];
                    s[0] += (float)(p >> 16 & 0xFFu), s[1] += (float)(p >> 8 & 0xFFu), s[2] += (float)(p & 0xFFu), ++k;
                }
            acc[(size_t)(y - y0) * bw + (x - x0)].r = s[0] / (float)k;  // (kept apart: the pass reads the unsmoothed fill)
            acc[(size_t)(y - y0) * bw + (x - x0)].g = s[1] / (float)k;
            acc[(size_t)(y - y0) * bw + (x - x0)].b = s[2] / (float)k;
        }
    for (y = y0; y <= y1; ++y)
        for (x = x0; x <= x1; ++x) {
            const PvcAcc *c = &acc[(size_t)(y - y0) * bw + (x - x0)];
            if (mask[(size_t)y * w + x]) out[(size_t)y * w + x] = PvcPix(c->r, c->g, c->b);
        }
    free(acc);
    return filled;
}
// the whole step: the picture (w x h BGRX) and the ghosts-alone frame of the same size -> out (w x h BGRX: the cold layer's
// pixels, 0 = keep). *masked: the pixels replaced. Returns 1 when done (0: no memory; out not to be used)
static int PvcMake(const PvlU32 *pic, const PvlU32 *ghost, int w, int h, PvlU32 *out, size_t *masked)
{
    unsigned char *mask, *tmp;
    *masked = 0;
    if (!pic || !ghost || !out || w < (int)PVL_MIN_SIDE || h < (int)PVL_MIN_SIDE || !PvlSizeOk((PvlU32)w, (PvlU32)h)) return 0;
    mask = (unsigned char *)malloc((size_t)w * h), tmp = (unsigned char *)malloc((size_t)w * h);
    if (!mask || !tmp) {
        free(mask), free(tmp);
        return 0;
    }
    if (PvcMask(ghost, w, h, mask, tmp)) {
        *masked = PvcFill(pic, mask, w, h, out);
        if (!*masked) {  // (masked, but no memory for the fill)
            free(mask), free(tmp);
            return 0;
        }
    } else {
        memset(out, 0, (size_t)w * h * 4);
    }
    free(mask), free(tmp);
    return 1;
}

// ---------------------------------------------------------------- 3. F7's frame and the game's real-time shadows (issue 7)
// hooks: SH4 Refined's shadow hook is in (shadows.inc g_shOn: it sees every composite); drew: a composite ran in the shot's
// frame (it runs before the scene slot 0x4EFBFD, so the picture holds it); on: the game's Realtime Shadow switch
// (cfg+0x19, 0x1091AE9); kept: the game keeps this room's shadows with the switch Off (shadows_sim.h ShStockDraws)
enum { PVSS_DRAWN, PVSS_OFF, PVSS_NONE, PVSS_UNKNOWN, PVSS_N };
static const char *const kPvssWord[PVSS_N] = {
    "yes (the game drew them in that frame)",
    "none: the game's Shadows are Off (Effects > Shadows > Shadows On, then F7 again for a picture with them)",
    "none drawn in that frame (this room or this view has none)",
    "not known (SH4 Refined's shadow hook is not in); the game's Shadows are On" };
static int PvShotShadows(int hooks, int drew, int on, int kept)
{
    if (hooks && drew) return PVSS_DRAWN;
    if (!on && !kept) return PVSS_OFF;
    return hooks ? PVSS_NONE : PVSS_UNKNOWN;
}
#endif
