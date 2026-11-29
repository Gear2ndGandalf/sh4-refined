// v3.62 WS362: prints src/ws_sim.h's plans as JSON for tools/ws362_preview.py (the mock-ups are drawn from the numbers the
// game code uses). Usage: ws362_dump amb W H LEFT RIGHT | look W H YAW | cut W H BARS (BARS 1 = the game's bars, 0 = none)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/ws_sim.h"

static void Amb(int w, int h, int l, int r)
{
    WsQuad q[WS_AMB_QMAX];
    int p, i, n;
    printf("{\"w\":%d,\"h\":%d,\"left\":%d,\"right\":%d,\"passes\":[", w, h, l, r);
    for (p = 0; p < WS_AMB_PASSES; ++p) {
        n = WsAmbPass(w, h, l, r, p, q, WS_AMB_QMAX);
        printf("%s[", p ? "," : "");
        for (i = 0; i < n; ++i)
            printf("%s[%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.6f,%d]", i ? "," : "", q[i].dx0, q[i].dx1, q[i].dy0,
                   q[i].dy1, q[i].sx0, q[i].sx1, q[i].sy0, q[i].sy1, q[i].a, q[i].tap);
        printf("]");
    }
    printf("],\"gx\":[");
    for (i = 0; i <= WS_AMB_GX; ++i) printf("%s%.6f", i ? "," : "", WsAmbGridT(i));
    printf("],\"gy\":%d,\"K\":[", WS_AMB_GY);  // WsAmbShade at the grid's vertices: K[row][column]
    for (p = 0; p <= WS_AMB_GY; ++p) {
        printf("%s[", p ? "," : "");
        for (i = 0; i <= WS_AMB_GX; ++i)
            printf("%s%.6f", i ? "," : "", WsAmbShade(WsAmbGridT(i), -1.0f + 2.0f * (float)p / (float)WS_AMB_GY));
        printf("]");
    }
    printf("]}\n");
}
static void Look(int w, int h, float yaw)
{
    WsTile t[WS_LOOK_TMAX];
    const float S = ((float)w / (float)h) / (4.0f / 3.0f);
    float a, b;
    int i, n, cl, cr;
    n = WsLookExtend(w, S, yaw, t, WS_LOOK_TMAX, &cl, &cr);
    WsLookPicture(w, S > 1.0f ? S : 1.0f, yaw, &a, &b);
    printf("{\"w\":%d,\"h\":%d,\"S\":%.6f,\"yaw\":%.4f,\"pic\":[%.4f,%.4f],\"k\":%.6f,\"covL\":%d,\"covR\":%d,\"L361\":%.4f,"
           "\"tiles\":[", w, h, S, yaw, a, b, WsCanvasK(w, S > 1.0f ? S : 1.0f), cl, cr, WsLookYawLimit(S, w));
    for (i = 0; i < n; ++i)
        printf("%s[%.4f,%.4f,%.4f,%.4f,%.4f,%.4f]", i ? "," : "", t[i].dx0, t[i].dx1, t[i].sx0, t[i].sx1, t[i].k0, t[i].k1);
    printf("]}\n");
}
static void Cut(int w, int h, int bars)
{
    float f, c, y0, y1, wide;
    WsCut o;
    WsVanillaPicture(bars, WS_BAR_TOP, WS_BAR_BOT, WS_NOBARS_PILLARS, &f, &c);
    WsCutFrame(WsShape(w, h), WS_CUT_VANILLA, 1, f, c, &o);
    WsCutShows(WsShape(w, h), &o, &y0, &y1, &wide);
    printf("{\"w\":%d,\"h\":%d,\"zoom\":%.6f,\"shift\":%.6f,\"pillar\":%d,\"row0\":%.3f,\"row1\":%.3f,\"wide\":%.4f}\n", w, h,
           o.zoom, o.shift, WsPillarPx(w, o.pillar), 224.0f * (1.0f + y0), 224.0f * (1.0f + y1), wide);
}
int main(int argc, char **argv)
{
    if (argc >= 6 && !strcmp(argv[1], "amb")) Amb(atoi(argv[2]), atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));
    else if (argc >= 5 && !strcmp(argv[1], "look")) Look(atoi(argv[2]), atoi(argv[3]), (float)atof(argv[4]));
    else if (argc >= 5 && !strcmp(argv[1], "cut")) Cut(atoi(argv[2]), atoi(argv[3]), atoi(argv[4]));
    else {
        fprintf(stderr, "usage: ws362_dump amb W H LEFT RIGHT | look W H YAW | cut W H BARS\n");
        return 2;
    }
    return 0;
}
