// v3.65 CH365E: native test of src\gpspecial_sim.h (test\build_gps_test.cmd; DESIGN.md r4 13.0, R365-P4-001). (1) the
// constants; (2) a source check, as GpBuildPages has no harness: the fills between gameplay.inc's two markers
// (`// GPS: the Special rows` / `// GPS: end`) add up to GP_SPECIAL_ROWS, in the enum's order; the two arrays are declared
// on the constants (no literal size), the Back row's sentinel is written before `GpBackRow(special`, the run-time count
// check is there; (3) a model fill of the block's order into a row map of GP_SPECIAL_MAP_N between canary words: 10 rows,
// the sentinel at index 10, the canaries intact; v3.64's g_gpSpecialRow[8] reports the overflow (the regression case).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/gpspecial_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static char *ReadAll(const char *path)
{
    FILE *f = fopen(path, "rb");
    long n;
    char *b;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    b = (char *)malloc(n + 1);
    if (b && fread(b, 1, n, f) != (size_t)n) { free(b); b = NULL; }
    if (b) b[n] = 0;
    fclose(f);
    return b;
}
static int Count(const char *a, const char *b, const char *w)  // occurrences of w in [a, b)
{
    int n = 0;
    const size_t k = strlen(w);
    for (; a && (a = strstr(a, w)) != NULL && a + k <= b; a += k) ++n;
    return n;
}

static void TestConstants(void)
{
    CHECK(GPS_N == 10 && GP_SPECIAL_ROWS == 10, "10 rows (%d)", GPS_N);
    CHECK(GP_SPECIAL_MAP_N == 11, "the row map: 10 rows + Back's sentinel = 11 (%d)", GP_SPECIAL_MAP_N);
    CHECK(GP_SPECIAL_TAB_N == 78, "the table: (10 + 1) * 7 + 1 = 78 (%d)", GP_SPECIAL_TAB_N);
    CHECK(GP_SPECIAL_ROWS + 1 <= OL_MAX_ROWS, "10 + Back fit the page maximum %d", OL_MAX_ROWS);
    CHECK(7 * (GP_SPECIAL_ROWS + 1) < GP_SPECIAL_TAB_N, "GpBackRow's end mark t[7 * (n + 1)] is inside the table");
    CHECK(GPS_UNBREAK == 8 && GPS_DISCARD == 9, "Unbreakable and Discard Broken are the last two rows");
}

static void TestSource(void)
{
    char *g = ReadAll("..\\src\\gameplay.inc"), *w = ReadAll("..\\src\\sh4windowmod.c"), *sk = ReadAll("..\\src\\spiritkey.inc");
    const char *a, *b, *p;
    int skRows = 0, sum, gp, gt, ub, dc, skf;
    CHECK(g && w && sk, "gameplay.inc, sh4windowmod.c and spiritkey.inc are readable");
    if (!g || !w || !sk) return;
    p = strstr(sk, "#define SK_ROWS ");
    if (p) skRows = atoi(p + strlen("#define SK_ROWS "));
    CHECK(skRows == 3, "spiritkey.inc SK_ROWS = 3 (%d)", skRows);
    a = strstr(g, "// GPS: the Special rows");
    b = a ? strstr(a, "// GPS: end") : NULL;
    CHECK(a && b && Count(g, g + strlen(g), "// GPS: the Special rows") == 1 && Count(g, g + strlen(g), "// GPS: end") == 1,
          "the block's two markers, once each");
    if (!a || !b) return;
    gp = Count(a, b, "GpPageRow(special");
    gt = Count(a, b, "GtFillRow(special");
    skf = Count(a, b, "SkFillRows(");
    ub = Count(a, b, "UbFillRow(");
    dc = Count(a, b, "DcFillRow(");
    sum = gp + gt + skf * skRows + ub + dc;
    CHECK(gp == 4 && gt == 1 && skf == 1 && ub == 1 && dc == 1, "fills: GpPageRow 4, GtFillRow 1, SkFillRows 1, UbFillRow 1, DcFillRow 1 "
          "(%d %d %d %d %d)", gp, gt, skf, ub, dc);
    CHECK(sum == GP_SPECIAL_ROWS, "the fills add up to GP_SPECIAL_ROWS (%d)", sum);
    CHECK(Count(a, b, "if (") == 0 && Count(a, b, "? ") == 0, "every fill in the block is unconditional");
    {   // the enum's order
        const char *o[6];
        o[0] = strstr(a, "GP_ECHON);"), o[1] = strstr(a, "GtFillRow(special"), o[2] = strstr(a, "SkFillRows("), o[3] = strstr(a, "UbFillRow(");
        o[4] = strstr(a, "DcFillRow("), o[5] = b;
        CHECK(o[0] && o[0] < o[1] && o[1] < o[2] && o[2] < o[3] && o[3] < o[4] && o[4] < o[5], "the order: Echo Count, Ghost Teleport, Spirit, "
              "Unbreakable, Discard Broken");
    }
    {   // after the block: the count, the sentinel, then Back
        const char *n = strstr(b, "g_gpSpecialN = nS;"), *s = strstr(b, "g_gpSpecialRow[nS] = -1;"), *bk = strstr(b, "GpBackRow(special");
        const char *chk = strstr(b, "if (nS != GP_SPECIAL_ROWS)");
        CHECK(n && s && bk && n < s && s < bk, "g_gpSpecialN, then the Back row's sentinel, then GpBackRow(special");
        CHECK(chk && bk && chk > bk && chk - bk < 600, "the run-time count check follows the block (LogAnomaly)");
    }
    CHECK(strstr(g, "static int g_gpSpecialRow[GP_SPECIAL_MAP_N]") != NULL, "gameplay.inc declares g_gpSpecialRow[GP_SPECIAL_MAP_N]");
    CHECK(strstr(g, "g_gpSpecialRow[8]") == NULL, "no literal size left for g_gpSpecialRow");
    CHECK(strstr(g, "typedef char GpSpecialFits[GP_SPECIAL_TAB_N <= sizeof g_rowsSpecial / sizeof g_rowsSpecial[0] ? 1 : -1];") != NULL,
          "GpSpecialFits is on GP_SPECIAL_TAB_N");
    CHECK(strstr(g, "typedef char GpSpecialMapFits[sizeof g_gpSpecialRow / sizeof g_gpSpecialRow[0] >= GP_SPECIAL_MAP_N ? 1 : -1];") != NULL,
          "the row map's size assert");
    CHECK(strstr(w, "static DWORD g_rowsSpecial[GP_SPECIAL_TAB_N];") != NULL, "sh4windowmod.c declares g_rowsSpecial[GP_SPECIAL_TAB_N]");
    CHECK(strstr(w, "g_rowsSpecial[9 * 7 + 1]") == NULL, "no literal size left for g_rowsSpecial");
    {
        const char *inc = strstr(w, "#include \"gpspecial_sim.h\""), *tab = strstr(w, "static DWORD g_rowsSpecial[");
        const char *lay = strstr(w, "#include \"layout_sim.h\""), *gpi = strstr(w, "#include \"gameplay.inc\"");
        CHECK(inc && tab && lay && gpi && lay < inc && inc < tab && tab < gpi, "gpspecial_sim.h after layout_sim.h, right above g_rowsSpecial, "
              "before gameplay.inc");
    }
    free(g);
    free(w);
    free(sk);
}

// GpBuildPages' order as a model, into a map of `cap` entries between canary words
static int ModelFill(int cap, int *outN, int *sentinelAt)
{
    int buf[1 + 16 + 1], *map = buf + 1, n = 0, over = 0, i;
    for (i = 0; i < 18; ++i) buf[i] = 0x5A5A5A5A;
    for (i = 0; i < cap; ++i) map[i] = 0x7777;
    GpsMapPut(map, cap, &n, 4, &over);   // GP_DP
    GpsMapPut(map, cap, &n, 5, &over);   // GP_AI
    GpsMapPut(map, cap, &n, 6, &over);   // GP_ECHO
    GpsMapPut(map, cap, &n, 7, &over);   // GP_ECHON
    GpsMapPut(map, cap, &n, -1, &over);  // Ghost Teleport
    for (i = 0; i < 3; ++i) GpsMapPut(map, cap, &n, -1, &over);  // the Spirit rows
    GpsMapPut(map, cap, &n, -1, &over);  // Unbreakable
    GpsMapPut(map, cap, &n, -1, &over);  // Discard Broken
    *outN = n;
    *sentinelAt = n;
    GpsMapPut(map, cap, &n, -1, &over);  // the Back row's sentinel
    CHECK(buf[0] == 0x5A5A5A5A && buf[1 + cap] == 0x5A5A5A5A, "cap %d: the canaries are intact (the bounded writer)", cap);
    return over;
}
static void TestModel(void)
{
    int n, at, over;
    over = ModelFill(GP_SPECIAL_MAP_N, &n, &at);
    CHECK(over == 0 && n == GP_SPECIAL_ROWS && at == 10, "GP_SPECIAL_MAP_N: 10 rows, the sentinel at 10, no overflow (%d %d %d)", over, n, at);
    over = ModelFill(8, &n, &at);
    CHECK(over == 3, "v3.64's g_gpSpecialRow[8]: the 9th, 10th rows and the sentinel overflow (%d reported)", over);
    over = ModelFill(GP_SPECIAL_ROWS, &n, &at);
    CHECK(over == 1, "a map without the Back slot: the sentinel overflows (%d)", over);
}

int main(void)
{
    TestConstants();
    TestSource();
    TestModel();
    printf("gpspecial_test: %d checks, %d failures\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
