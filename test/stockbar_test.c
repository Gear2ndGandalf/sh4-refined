// v4.7.0 HDBAR: src\stockbar_sim.h: place and size against the numbers of the game's own draw (fill 41, 44, 134 x 5; frame picture 22, 22; pie
// 206, 47 on the 512 x 448 canvas), on every window shape; room in the buffer; odd values. test\build_stockbar_test.cmd
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hudstyle_sim.h"
#include "hudplus_sim.h"
#include "hudplus_raster.h"
#include "hudbox_sim.h"
#include "stockbar_sim.h"
static int g_n, g_bad;
#define CK(c, ...) do { ++g_n; if (!(c)) ++g_bad, printf("BAD %d: ", __LINE__), printf(__VA_ARGS__), printf("\n"); } while (0)
static HstVtx g_v[HST_VTX_HUD];
static HstLook g_l;
static HstBatch g_b;
static void Rest(StbIn *in, float W, float H, float size)
{
    memset(in, 0, sizeof *in);
    StbPlace(in, W, H, HwSqueeze((int)W, (int)H), 0.0f, 0.0f, 0.0f, size);
    in->a = in->vis = in->dial = 1.0f, in->hp = 1.0f;
}
static void Draw(const StbIn *in, float W, float H) { HstBegin(&g_b, g_v, HST_VTX_HUD, W, H); StbDraw(&g_b, &g_l, in); }
static void Box(float o[4]) { int i; o[0] = o[1] = 1e9f, o[2] = o[3] = -1e9f; for (i = 0; i < g_b.n; ++i) { const HstVtx *v = &g_v[i]; if (v->x < o[0]) o[0] = v->x; if (v->y < o[1]) o[1] = v->y; if (v->x > o[2]) o[2] = v->x; if (v->y > o[3]) o[3] = v->y; } }
int main(void)
{
    static const int kS[9][2] = { { 1280, 720 }, { 1920, 1080 }, { 2560, 1440 }, { 3840, 2160 }, { 1024, 768 }, { 640, 480 }, { 2560, 1080 }, { 5120, 1440 }, { 1280, 1024 } };
    HstPick pick = { HSS_GLASS, 0, 0, 0, 1.0f, 0.7f };
    StbIn in;
    int i, k, x, y, peak = 0;
    HstLookMake(&g_l, &pick, 0, 1.0f);
    for (i = 0; i < 9; ++i) {
        const float W = (float)kS[i][0], H = (float)kS[i][1], S = W / H * 0.75f > 1.0f ? W / H * 0.75f : 1.0f, sx = W / (512.0f * S), sy = H / 448.0f;
        const float fx = 0.5f * W + (41.0f - 256.0f) * sx, fy = 44.0f * sy, px = 0.5f * W + (206.0f - 256.0f) * sx, py = 47.0f * sy;
        float o[4], lo = 1e9f, hi = -1e9f, top = 1e9f, bot = -1e9f, dl = 1e9f, dr = -1e9f, dt = 1e9f, db = -1e9f;
        RImg im;
        Rest(&in, W, H, 1.0f), in.col = 4, in.ring = 2, in.charge = 0.9999f, in.hp = 0.75f;   // a red fill, a cyan dial
        Draw(&in, W, H), Box(o);
        CK(o[0] >= 0.5f * W + (22.0f - 256.0f) * sx - 1.0f && o[2] <= 0.5f * W + (222.0f - 256.0f) * sx + 1.0f && o[1] >= 22.0f * sy - 1.0f && o[3] <= 70.0f * sy + 1.0f,
           "%gx%g: outside the game's picture (%g %g %g %g)", W, H, o[0], o[1], o[2], o[3]);
        im.w = (int)(px + 20 * sx), im.h = (int)(75 * sy), im.p = (float *)calloc((size_t)im.w * im.h * 3, sizeof(float));
        RDraw(&im, &g_b, NULL, 0, 0, 0);
        for (y = 0; y < im.h; ++y)
            for (x = 0; x < im.w; ++x) {
                const float *p = im.p + (y * im.w + x) * 3;
                if (p[0] > 0.35f && p[0] > 2.2f * p[1]) { if (x < lo) lo = (float)x; if (x + 1 > hi) hi = (float)x + 1; if (y < top) top = (float)y; if (y + 1 > bot) bot = (float)y + 1; }
                if (x > px - 13 * sx && p[2] > 0.35f && p[2] > 1.5f * p[0]) { if (x < dl) dl = (float)x; if (x + 1 > dr) dr = (float)x + 1; if (y < dt) dt = (float)y; if (y + 1 > db) db = (float)y + 1; }
            }
        CK(fabsf(lo - fx) <= 1.01f && fabsf(hi - (fx + 0.75f * 134.0f * sx)) <= 1.01f, "%gx%g: the fill runs %g .. %g, the game's %g .. %g", W, H, lo, hi, fx, fx + 0.75f * 134.0f * sx);
        CK(fabsf(0.5f * (top + bot) - (fy + 2.5f * sy)) <= 0.7f * sy + 1.0f && bot - top >= 4.0f * sy - 1.0f && bot - top <= 7.0f * sy + 1.0f, "%gx%g: the fill's rows %g .. %g, the game's %g .. %g", W, H, top, bot, fy, fy + 5 * sy);
        CK(fabsf(0.5f * (dl + dr) - px) <= 1.0f * sx + 1.0f && fabsf(0.5f * (dt + db) - py) <= 1.3f * sy + 1.0f, "%gx%g: the dial's middle %g %g, the game's %g %g", W, H, 0.5f * (dl + dr), 0.5f * (dt + db), px, py);
        printf("  %5gx%-5g fill %7.1f .. %7.1f (game %7.1f .. %7.1f), rows %5.1f .. %5.1f (game %5.1f .. %5.1f), dial %.1f %.1f (game %.1f %.1f)\n", W, H, lo, hi, fx, fx + 0.75f * 134.0f * sx, top, bot, fy, fy + 5 * sy,
               0.5f * (dl + dr), 0.5f * (dt + db), px, py);
        free(im.p);
        for (k = 0; k < STBF_N * 7 * 3; ++k) {             // the most triangles: 200 %, every effect, every look, charging / full
            HstLook l;
            const int f = k % STBF_N, v = k / STBF_N % 7, q = k / STBF_N / 7;
            HstLookMake(&l, &pick, v, 1.0f);
            Rest(&in, W, H, 2.0f), in.fx = f, in.charge = q ? 1.0f : 0.8f, in.flash = q == 2 ? 1.0f : 0.0f, in.regen = 1.0f, in.lost = 0.2f, in.hp = 0.8f, in.gain = 0.1f, in.t = 3.3f;
            HstBegin(&g_b, g_v, HST_VTX_HUD, W, H), StbDraw(&g_b, &l, &in);
            CK(!g_b.lost && g_b.n > 0, "%gx%g effect %d look %d: %d vertices, %d lost", W, H, f, v, g_b.n, g_b.lost);
            if (g_b.n > peak) peak = g_b.n;
            for (x = 0; x < g_b.n; ++x) if (!(g_v[x].x > -1e5f && g_v[x].x < 1e5f && g_v[x].y > -1e5f && g_v[x].y < 1e5f)) { CK(0, "a wild vertex"); break; }
        }
    }
    // it moves with the shake and out to the side with HUD Width; the size grows from its corner
    { StbIn a, b; Rest(&a, 1920, 1080, 1.0f), memset(&b, 0, sizeof b), StbPlace(&b, 1920, 1080, 4.0f / 3.0f, 10.0f, 2.0f, -3.0f, 2.0f);
      CK(fabsf(b.x - a.x + 8.0f * 2.8125f) < 0.01f && fabsf(a.y - b.y - 3.0f * 1080 / 448) < 0.01f && fabsf(b.kx - 2 * a.kx) < 1e-4f, "shake, shift and size"); }
    // odd numbers: nothing, or the nearest sense
    Rest(&in, 1920, 1080, 1.0f), in.a = 0.0f, Draw(&in, 1920, 1080); CK(g_b.n == 0, "faded out: nothing");
    Rest(&in, 1920, 1080, 1.0f), in.x = sqrtf(-1.0f), Draw(&in, 1920, 1080); CK(g_b.n == 0, "no place: nothing");
    Rest(&in, 1920, 1080, 1.0f), in.hp = -3.0f, in.charge = 9.0f, in.col = 99, in.line = -1, in.fx = 77, Draw(&in, 1920, 1080); CK(g_b.n > 0 && !g_b.lost, "odd values are clamped");
    Rest(&in, 1920, 1080, 1.0f), in.hp = 0.0f, Draw(&in, 1920, 1080); CK(g_b.n > 0, "dead: the empty frame");
    CK(StbBeat(0.7f, 0, 9) == 0.0f && StbBeat(1.0f, 1, 16) > 15.0f && StbBeat(0.2f, 0, 4) > 63.0f && StbBeat(0.4f, 0, 6) > 47.0f, "the pulse: full slowly, under a half, under 0.3 hard");
    CK(StbOwnRgb(1.0f, 1, 0.0f) != StbOwnRgb(0.5f, 0, 0.0f) && (StbOwnRgb(0.1f, 0, 0.0f) >> 16) > (StbOwnRgb(0.1f, 0, 0.0f) & 255), "the game's colour by the level");
    printf("stockbar_test: %d checks, %d bad; peak %d of %d vertices\n", g_n, g_bad, peak, HST_VTX_HUD);
    return g_bad != 0;
}
