// v3.84 RM (item 4): native test of src/chances_sim.h's Graph-key words: Pie is the default of every chart page; a missing key and the stored
// word Bars both read as Pie; a deliberately chosen bar chart is stored as Strips; the other words are kept; the writer/reader round trip.
// Build and run: test\build_graphdefault_test.cmd (cl /O2 x86, as build.cmd).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/chances_sim.h"

static int g_fail, g_checks;
#define CHECK(c) do { ++g_checks; if (!(c)) { ++g_fail; if (g_fail <= 40) printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

int main(void)
{
    int st;
    static const char *const kOld[] = { "Bars", "bars", "BARS", "", "Banana", "Pies", " Pie" };
    unsigned i;
    CHECK(GR_STYLES == 5 && GR_PIE == 1 && GR_BARS == 0);
    CHECK(CnStyleFromIni(NULL) == GR_PIE);                          // a key never written (an ini made before v3.78 / v3.80): Pie
    CHECK(CnStyleFromIni("Bars") == GR_PIE);                        // the stored old default (also what a chosen Bars wrote before v3.84): Pie
    CHECK(CnStyleFromIni("bars") == GR_PIE && CnStyleFromIni("") == GR_PIE && CnStyleFromIni("Banana") == GR_PIE);
    CHECK(CnStyleFromIni("Strips") == GR_BARS && CnStyleFromIni("strips") == GR_BARS);  // the deliberate bar chart
    CHECK(CnStyleFromIni("Pie") == GR_PIE && CnStyleFromIni("Strip") == GR_STRIP && CnStyleFromIni("Tiles") == GR_TILES && CnStyleFromIni("Odds") == GR_ODDS);
    for (i = 0; i < sizeof kOld / sizeof kOld[0]; ++i) CHECK(CnStyleFromIni(kOld[i]) == GR_PIE || !_stricmp(kOld[i], "Strips"));
    for (st = 0; st < GR_STYLES; ++st) CHECK(CnStyleFromIni(CnIniStyleWord(st)) == st);  // writer -> reader round trip for every style
    CHECK(!strcmp(CnIniStyleWord(GR_BARS), "Strips") && !strcmp(CnIniStyleWord(GR_PIE), "Pie"));
    CHECK(strcmp(CnIniStyleWord(GR_BARS), "Bars") != 0);            // Bars is never written again (it would read back as Pie)
    CHECK(!strcmp(CnIniStyleWord(-1), "Pie") && !strcmp(CnIniStyleWord(99), "Pie"));  // out of range: the default
    printf("graphdefault_test: %d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
