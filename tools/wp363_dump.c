// v3.63 WP363: prints the window frame's five batches as winpanes.inc leaves them (src/winpanes_sim.h), as JSON, for
// tools/wp363_mockup.py (the mock-up is drawn from the numbers the game code uses). The stock batches are built as
// EventDraw2DFrame 0x54C690 queues them (decomp src/haunting/evlook_54b9e0.c; the same builder as test\wp363_test.c).
// Usage: wp363_dump W H YAW PITCH        (canvas units, pre-offset: the screen spans x 256 -+ 256 S, y 0 .. 448)
#include <stdio.h>
#include <stdlib.h>
#include "../src/winpanes_sim.h"

static void Vtx(float *p, float x, float y, float u, float v)
{
    p[0] = x, p[1] = y, p[2] = 0.0f, p[3] = 1.0f, p[4] = 0.0f, p[5] = u, p[6] = v;
}

int main(int argc, char **argv)
{
    float g[WP_GLASS_OUT * WP_VSTRIDE], st[WP_GLASS_N * WP_VSTRIDE], p[5][WP_POST_N * WP_VSTRIDE];
    int w, h, n = WP_GLASS_N, i, k, part, armed;
    float yaw, pitch, S, E, sxf, sy, px, py, x0, x1, y0, y1, yt, yb, xl, xr, gx0 = 0.0f;
    const char *why = 0;
    if (argc < 5) {
        fprintf(stderr, "usage: wp363_dump W H YAW PITCH\n");
        return 2;
    }
    w = atoi(argv[1]), h = atoi(argv[2]);
    yaw = (float)atof(argv[3]), pitch = (float)atof(argv[4]);
    S = (3.0f * (float)w) / (4.0f * (float)h);
    E = WpExtra(S);
    sxf = 256.0f, sy = 288.0f;
    px = 1536.0f - sxf * yaw, py = 1536.0f - sy * pitch;
    x0 = (px * 16.0f - 8.0f) * 0.0625f - 2048.0f + 256.0f;
    y0 = (py * 16.0f - 8.0f) * 0.0625f - 2048.0f + 224.0f;
    x1 = ((px + 1024.0f) * 16.0f - 8.0f) * 0.0625f - 2048.0f + 256.0f;
    y1 = ((py + 1024.0f) * 16.0f - 8.0f) * 0.0625f - 2048.0f + 224.0f;
    yt = y0 + 512.0f, yb = y1 - 512.0f, xl = x0 + 128.0f, xr = x1 - 128.0f;
    Vtx(st + 0, x0, y0, 0, 0), Vtx(st + 7, x1, y0, 1, 0), Vtx(st + 14, x0, y1, 0, 1);
    Vtx(st + 21, x1, y0, 1, 0), Vtx(st + 28, x1, y1, 1, 1), Vtx(st + 35, x0, y1, 0, 1);
    Vtx(p[1] + 0, x0, y0, 255, 0), Vtx(p[1] + 7, x0, yt, 0, 0), Vtx(p[1] + 14, xl, yt, 0, 63), Vtx(p[1] + 21, xl, y0, 256, 63);
    Vtx(p[2] + 0, x0, y1, 0, 64), Vtx(p[2] + 7, x0, yb, 255, 64), Vtx(p[2] + 14, xl, yb, 255, 127), Vtx(p[2] + 21, xl, y1, 0, 127);
    Vtx(p[3] + 0, x1, y0, 255, 0), Vtx(p[3] + 7, x1, yt, 0, 0), Vtx(p[3] + 14, xr, yt, 0, 63), Vtx(p[3] + 21, xr, y0, 256, 63);
    Vtx(p[4] + 0, x1, y1, 0, 64), Vtx(p[4] + 7, x1, yb, 255, 64), Vtx(p[4] + 14, xr, yb, 255, 127), Vtx(p[4] + 21, xr, y1, 0, 127);
    for (i = 0; i < WP_GLASS_N * WP_VSTRIDE; ++i) g[i] = st[i];
    armed = E > 0.0f;  // winpanes.inc WpArm: S > 1.001
    if (armed && (why = WpGlassCheck(st, WP_GLASS_N, &gx0)) == 0) {
        WpGlassWrite(st, g, gx0, E);
        n = WP_GLASS_OUT;
        for (part = WP_PART_LT; part <= WP_PART_RB && !why; ++part)
            if ((why = WpPostCheck(p[part], WP_POST_N, part, gx0)) == 0) WpPostWrite(p[part], WP_POST_N, part, E);
    }
    printf("{\"w\":%d,\"h\":%d,\"yaw\":%.4f,\"pitch\":%.4f,\"S\":%.6f,\"E\":%.4f,\"armed\":%d,\"why\":\"%s\",\"glass\":[", w, h,
           yaw, pitch, S, E, armed, why ? why : "");
    for (i = 0; i < n; ++i)
        printf("%s[%.4f,%.4f,%.6f,%.6f]", i ? "," : "", g[i * 7], g[i * 7 + 1], g[i * 7 + 5], g[i * 7 + 6]);
    printf("],\"posts\":[");
    for (part = WP_PART_LT; part <= WP_PART_RB; ++part) {
        printf("%s[", part > WP_PART_LT ? "," : "");
        for (k = 0; k < WP_POST_N; ++k)
            printf("%s[%.4f,%.4f,%.4f,%.4f]", k ? "," : "", p[part][k * 7], p[part][k * 7 + 1], p[part][k * 7 + 5], p[part][k * 7 + 6]);
        printf("]");
    }
    printf("]}\n");
    return why ? 1 : 0;
}
