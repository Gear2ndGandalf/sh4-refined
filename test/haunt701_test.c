// v3.70.1 P1 HAUNT60: native test of src\haunt701_sim.h and of the tables in src\sh4windowmod.c / src\fps_tail_table.h.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/haunt701_sim.h"
static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); ++fails; } } while (0)
static char *slurp(const char *p, long *n)
{
    FILE *f = fopen(p, "rb");
    char *b;
    if (!f) { printf("FAIL cannot open %s\n", p); ++fails; return NULL; }
    fseek(f, 0, SEEK_END); *n = ftell(f); fseek(f, 0, SEEK_SET);
    b = (char *)malloc(*n + 1); fread(b, 1, *n, f); b[*n] = 0; fclose(f);
    return b;
}
int main(void)
{
    int g, c, h, k, rate, i;
    // H7Kind: a haunt row follows HauntRate only; monsters / companions follow their ini as before
    for (g = 0; g < 2; ++g) for (c = 0; c < 2; ++c) for (h = 0; h < 2; ++h) {
        CHECK(H7Kind(H7_HAUNT, g, c, h) == (h ? H7_HAUNT : H7_NONE));
        CHECK(H7Kind(H7_MONSTER, g, c, h) == (g ? H7_MONSTER : H7_NONE));
        CHECK(H7Kind(H7_COMPANION, g, c, h) == (c ? H7_COMPANION : H7_NONE));
        CHECK(H7Kind(H7_NONE, g, c, h) == H7_NONE);
    }
    // the draw callbacks' tick: 30 per second at 60 / 120 / 180 (and 90, 144), always 1 at <= 30, never over 1 a frame
    for (k = 0; k < 7; ++k) {
        static const int rates[7] = { 30, 25, 60, 90, 120, 144, 180 };
        int acc = 0, ticks = 0;
        rate = rates[k];
        for (i = 0; i < rate * 10; ++i) {
            int t = H7CountStep(rate, acc, &acc);
            CHECK(t == 0 || t == 1);
            ticks += t;
        }
        CHECK(ticks == (rate <= 30 ? rate * 10 : 300));
        CHECK(rate <= 30 || acc == 0);
    }
    // the sofa's fade-in (0 -> 0x80, one tick each) takes 128 ticks = the same seconds at every rate
    for (k = 0; k < 4; ++k) {
        static const int rates[4] = { 30, 60, 120, 180 };
        int acc = 0, v = 0, frames = 0;
        rate = rates[k];
        while (v < 0x80) { v += H7CountStep(rate, acc, &acc); ++frames; }
        CHECK(frames * 30 == 128 * rate || (frames * 30 > 128 * rate - 30 && frames * 30 <= 128 * rate + 30));
    }
    // the sources: 16 GK_HAUNT rows in kGateFn (== NHAUNTTASK), no duplicate address among all rows, the table rows of R2
    {
        long n, m;
        char *src = slurp("../src/sh4windowmod.c", &n), *tab = slurp("../src/fps_tail_table.h", &m);
        if (src && tab) {
            char *p = src, *end;
            int cnt = 0, total = 0;
            unsigned long seen[200];
            char *a = strstr(src, "static const struct { DWORD fn; int kind; } kGateFn[] = {");
            CHECK(a != NULL);
            end = a ? strstr(a, "};") : NULL;
            for (p = a; p && end && (p = strstr(p, "{ 0x")) && p < end; p += 4) {
                unsigned long va = strtoul(p + 2, NULL, 16);
                char *q = strchr(p, '}');
                if (!q || q > end) break;
                if (strstr(p, "GK_HAUNT") && strstr(p, "GK_HAUNT") < q) ++cnt;
                for (i = 0; i < total; ++i) CHECK(seen[i] != va);
                seen[total++] = va;
            }
            CHECK(cnt == 16);
            CHECK(strstr(src, "#define NHAUNTTASK 16") != NULL);
            CHECK(strstr(tab, "{ 0x4E04E1, 2, RT_PTR, 6, { 0xD8, 0x15, 0x1C, 0xD3, 0x5B, 0x00 }, { 16.625f, 16.3125f, 16.2083333f }, 0 },") != NULL);
            CHECK(strstr(tab, "{ 0x4E04FE, 2, RT_PTR, 6, { 0xD8, 0x1D, 0x18, 0xD3, 0x5B, 0x00 }, { 48.625f, 48.3125f, 48.2083333f }, 0 },") != NULL);
            // Jasper's window (start + 1.25 x 30 / N frames wide) holds one tick at the clip's step 30 / N: step <= w <= 2 x step
            {
                static const int rates[3] = { 60, 120, 180 };
                static const float up[3] = { 16.625f, 16.3125f, 16.2083333f };
                for (i = 0; i < 3; ++i) {
                    float step = 30.0f / rates[i], w = up[i] - 16.0f;
                    CHECK(w >= step - 1e-4f && w <= 2.0f * step);
                    CHECK(w > step * 1.24f && w < step * 1.26f);
                }
            }
        }
        free(src); free(tab);
    }
    printf(fails ? "haunt701_test: %d FAILED\n" : "haunt701_test: all passed\n", fails);
    return fails != 0;
}
