// v3.66 WP366 (PP365): prints the Water Prison peep's black rects as PrisonMaskSides draws them (src/views_sim.h
// VwMaskRects / VwMaskSpan / VwMaskWidths), as one JSON line, for tools/wp366_mockup.py (the mock-up is drawn from the
// numbers the game code uses). The mask sprite as 0x4E8A90 builds it and 0x4E8950 places it (decomp src/event/ev_4e8670.c):
// w = (512 + 96) x 0.8928572, h = 448 + 96, pivot (int) half, scale 1.4, centred on the canvas centre moved by MX / MY.
// Usage: wp366_dump W H MX MY        (MX / MY in canvas units)
#include <stdio.h>
#include <stdlib.h>
#include "../src/views_sim.h"

int main(int argc, char **argv)
{
    const float sw = (512.0f + 96.0f) * 0.8928572f, sh = 448.0f + 96.0f;
    float S, x0, x1, y0, y1, mx, my;
    double px[4];
    VwIRect r[4];
    int w, h, n, i, l, rt, t, b, pl = 0, pr = 0;
    if (argc < 5) {
        fprintf(stderr, "usage: wp366_dump W H MX MY\n");
        return 2;
    }
    w = atoi(argv[1]), h = atoi(argv[2]);
    mx = (float)atof(argv[3]), my = (float)atof(argv[4]);
    S = (3.0f * (float)w) / (4.0f * (float)h);
    x0 = 256.0f + mx - (float)(int)(sw * 0.5f) * 1.4f;
    x1 = x0 + sw * 1.4f;
    y0 = 224.0f + my - (float)(int)(sh * 0.5f) * 1.4f;
    y1 = y0 + sh * 1.4f;
    n = S > 1.001f ? VwMaskRects(w, h, S, 0.0f, x0, x1, y0, y1, r) : 0;
    VwMaskSpan(w, h, S < 1.0f ? 1.0f : S, 0.0f, x0, x1, y0, y1, px);
    VwPillars(w, h, &pl, &pr);
    VwMaskWidths(w, h, r, n < 0 ? 0 : n, &l, &rt, &t, &b);
    printf("{\"w\": %d, \"h\": %d, \"S\": %.6f, \"sprite\": [%.4f, %.4f, %.4f, %.4f], \"pillars\": [%d, %d], \"n\": %d, "
           "\"widths\": [%d, %d, %d, %d], \"rects\": [", w, h, S, px[0], px[1], px[2], px[3], pl, pr, n, l, rt, t, b);
    for (i = 0; i < n; ++i) printf("%s[%d, %d, %d, %d]", i ? ", " : "", r[i].x0, r[i].y0, r[i].x1, r[i].y1);
    printf("]}\n");
    return 0;
}
