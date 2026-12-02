// v3.63 WA363: prints the loader's own numbers for the Wide Art mock-up (tools\wa363_mockup.py builds and runs it).
//   wa363_dump.exe PACKDIR ORIGINAL.raw W H [W H ...]
// ORIGINAL.raw: the original's level 0 as stored (A8R8G8B8, orig_w x orig_h; the mock-up script extracts it from the
// game's data folder). For every manifest line: WartParseLine, WartCheckArt (the file against the original, the loader's
// check); then for each screen size the batch plan (the title / Options grid: a 0 .. 512 batch, u 0 .. 512) and the
// sprite plan (a 512-canvas picture, u0 0 / u1 512), as "key=value" lines.
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/wideart_sim.h"

static unsigned char *ReadAll(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    unsigned char *b;
    long s;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    s = ftell(f);
    fseek(f, 0, SEEK_SET);
    b = (unsigned char *)malloc(s > 0 ? (size_t)s : 1);
    *n = b ? fread(b, 1, (size_t)s, f) : 0;
    fclose(f);
    return b;
}

int main(int argc, char **argv)
{
    char path[512], line[512];
    FILE *f;
    int fmt = -1, k;
    size_t on = 0;
    unsigned char *orig;
    if (argc < 5) {
        printf("usage: wa363_dump PACKDIR ORIGINAL.raw W H [W H ...]\n");
        return 2;
    }
    orig = ReadAll(argv[2], &on);
    sprintf(path, "%s\\manifest.tsv", argv[1]);
    if (!orig || (f = fopen(path, "r")) == NULL) {
        printf("error=cannot read the original or %s\n", path);
        return 1;
    }
    while (fgets(line, sizeof line, f)) {
        WartInfo m;
        const char *r = WartParseLine(line, &m, &fmt), *why;
        unsigned char *d;
        size_t n = 0;
        TpDds t;
        if (r && !*r) continue;
        if (fmt != WART_FORMAT || r) {
            printf("manifest_refused=%s\n", r ? r : "format");
            continue;
        }
        sprintf(path, "%s\\%016I64x.dds", argv[1], m.key);
        d = ReadAll(path, &n);
        why = d ? WartCheckArt(d, n, &m, orig, on, TP_FMT_A8R8G8B8, (unsigned)m.origW, (unsigned)m.origH, NULL, 0, &t)  /* v3.66 WP366: + scratch (A8R8G8B8 needs none) */ : "no file";
        printf("art key=%016I64x name=%s art_w=%d x0=%d centre_w=%d rows=%d orig=%dx%d tex_w=%u check=%s\n", m.key, m.name, m.artW,
               m.x0, m.centreW, m.rows, m.origW, m.origH, WartPow2((unsigned)m.artW), why ? why : "ok");
        for (k = 3; k + 1 < argc; k += 2) {
            const int w = atoi(argv[k]), h = atoi(argv[k + 1]);
            const float s = (3.0f * w) / (4.0f * h);
            float scrL, scrR, unit, nx0 = 0, nx1 = 0;
            int nu0 = 0, nu1 = 0, mask, plan;
            WartSide L, R;
            const char *bw, *sw;
            memset(&L, 0, sizeof L);
            memset(&R, 0, sizeof R);
            WartScreen(512.0f, s, w, &scrL, &scrR, &unit);
            mask = WartBatchSides(&m, 0.0f, 512.0f, 0.0f, 512.0f, scrL, scrR, unit, &L, &R, &bw);
            plan = WartSpritePlan(&m, 0.0f, 512.0f, 0, 512, scrL, scrR, unit, &nx0, &nx1, &nu0, &nu1, &sw);
            printf("size w=%d h=%d s=%.6f scrL=%.4f scrR=%.4f unit=%.6f mask=%d L=%.4f,%.4f,%.4f,%.4f R=%.4f,%.4f,%.4f,%.4f why=%s "
                   "sprite=%d nx0=%.4f nx1=%.4f nu0=%d nu1=%d swhy=%s\n", w, h, s, scrL, scrR, unit, mask, L.x0, L.x1, L.uL, L.uR, R.x0,
                   R.x1, R.uL, R.uR, bw ? bw : "-", plan, nx0, nx1, nu0, nu1, sw ? sw : "-");
        }
        free(d);
    }
    fclose(f);
    free(orig);
    return 0;
}
