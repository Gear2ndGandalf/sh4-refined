// v3.60 HB360: dumps the triangles src\hbdraw_sim.h draws for a list of bars (built by test\build_hbd_test.cmd), so the
// mockup sheet (tools\hudbars_mockup.py --v360) is the dll's own drawing code, rasterised offline.
// Usage: hbdraw_dump.exe <spec in> <triangles out>
//   spec: one bar a line: look fsK H now x y a shown trail heat guard rise revA revFrac seal flash ghost locked boss id
//   out:  "B <triangles>" a bar, then one vertex a line: "x y AARRGGBB" (pixel centres as D3D: the - 0.5 of HbdTri kept)
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include "../src/hbdraw_sim.h"

int main(int argc, char **argv)
{
    static HbdVtx v[4096];
    FILE *fi, *fo;
    char line[512];
    int bars = 0;
    if (argc < 3 || (fi = fopen(argv[1], "r")) == NULL) return 2;
    if ((fo = fopen(argv[2], "w")) == NULL) return 3;
    while (fgets(line, sizeof line, fi)) {
        HbdIn d;
        HbdLook l;
        HbdSink s;
        int look, ghost, locked, boss, n, i;
        unsigned id;
        float fsK, H, now;
        memset(&d, 0, sizeof d);
        if (line[0] == '#' || sscanf(line, "%d %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %d %d %d %u", &look, &fsK, &H, &now, &d.x, &d.y,
                                     &d.a, &d.shown, &d.trail, &d.heat, &d.guard, &d.rise, &d.revA, &d.revFrac, &d.seal, &d.flash, &ghost,
                                     &locked, &boss, &id) != 20)
            continue;
        d.ghost = ghost, d.locked = locked, d.boss = boss, d.id = id;
        HbdLookSet(look, fsK, &l);
        s.v = v, s.n = 0, s.max = 4096;
        n = HbdBar(&s, &d, &l, H, now);
        fprintf(fo, "B %d\n", n);
        for (i = 0; i < s.n; ++i) fprintf(fo, "%.3f %.3f %08X\n", v[i].x, v[i].y, v[i].c);
        ++bars;
    }
    fclose(fi);
    fclose(fo);
    printf("hbdraw_dump: %d bar(s)\n", bars);
    return 0;
}
