// v3.106.0 CHP: native test of "one kind of chart": the pie. (Was v3.84 RM item 4: the words of the four Graph keys, their default and their round
// trip; the rows and the keys are gone.) No source reads or writes the four keys any more, and no preset sets them, so a line left in an old ini
// changes nothing; the fillers the window uses still give a pie.
// Build and run: test\build_graphdefault_test.cmd (cl /O2 x86, as build.cmd).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/chances_sim.h"

static int g_fail, g_checks;
#define CHECK(c) do { ++g_checks; if (!(c)) { ++g_fail; if (g_fail <= 40) printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
static char g_file[4 << 20];
static int Holds(const char *path, const char *word)  // -1 = no such file
{
    FILE *f = fopen(path, "rb");
    size_t n;
    if (!f) return -1;
    n = fread(g_file, 1, sizeof g_file - 1, f), g_file[n] = 0;
    fclose(f);
    return n > 1000 && strstr(g_file, word) != NULL;
}
int main(void)
{
    static const char *const kKey[] = { "GraphDrops", "GraphItems", "GraphEnemies", "GraphRarity" };
    static const char *const kSrc[] = { "../src/sh4windowmod.c", "../src/chances.inc", "../src/randomizer.inc", "../src/wtstore.inc", "../src/chances_sim.h", "../src/chances_presets.h",
                                        "../src/layout_sim.h", "../src/wtrows.inc" };
    static GrIn g;
    DtTable t;
    unsigned i, k;
    char title[96];
    for (i = 0; i < sizeof kSrc / sizeof kSrc[0]; ++i)
        for (k = 0; k < 4; ++k) CHECK(Holds(kSrc[i], kKey[k]) == 0);
    CHECK(Holds("../src/chances.inc", "ChpFillDrops") == 1);  // (the search finds what is there)
    CHECK(GR_PIE == 1);
    DtInit(&t);
    CnFillRarityGraph(&g, &t, kWtDefSupply, 1, 5, GR_PIE, 36.0f, 256.0f, 440.0f, 160.0f, title, sizeof title, 1.0f);
    CHECK(g.style == GR_PIE && g.n == WT_N_ITEMS && g.sel == 5);
    printf("graphdefault_test: %d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
