// v3.72 UN372: native test of src\u8name_sim.h (the pure UTF-8 name rules for the user content layer) together with custom_sim.h's
// load_order.txt / pack.txt parsers on the bytes Content Manager writes: a Russian pack name, a 63-byte and a 64-byte name, a
// cp1251-mojibake line, invalid UTF-8, '?' names, a leftover _cmtmp_ folder, CRLF / LF, a BOM, font stems.
// build: test\build_u8name_test.cmd (x86 /O2 /W3 as build.cmd).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/wideart_sim.h"
#include "../src/custom_sim.h"
#include "../src/font_sim.h"

static int g_checks, g_fails;
#define CHECK(c, ...)                                                                                                  \
    do {                                                                                                               \
        ++g_checks;                                                                                                    \
        if (!(c)) {                                                                                                    \
            ++g_fails;                                                                                                 \
            printf("FAIL line %d: ", __LINE__);                                                                        \
            printf(__VA_ARGS__);                                                                                       \
            printf("\n");                                                                                              \
        }                                                                                                              \
    } while (0)

#define PAK "\xD0\x9F\xD0\xB0\xD0\xBA"                      // "Pak" in Cyrillic (6 bytes)

static void TestValid(void)
{
    CHECK(U8Valid("", 0) && U8Valid("abc", 3), "ascii");
    CHECK(U8Valid(PAK, 6), "Cyrillic");
    CHECK(U8Valid("\xEF\xBB\xBF", 3), "a BOM is valid UTF-8");
    CHECK(U8Valid("\xF0\x9F\x98\x80", 4), "4-byte (emoji)");
    CHECK(!U8Valid("\xD0", 1) && !U8Valid("\xD0\x9F\xD0", 3), "a cut sequence");
    CHECK(!U8Valid("\x80", 1) && !U8Valid("a\xBFz", 3), "a stray continuation byte");
    CHECK(!U8Valid("\xC0\xAF", 2) && !U8Valid("\xE0\x80\xAF", 3), "overlong forms");
    CHECK(!U8Valid("\xED\xA0\x80", 3), "a surrogate");
    CHECK(!U8Valid("\xF4\x90\x80\x80", 4) && !U8Valid("\xFF", 1), "past U+10FFFF / 0xFF");
    // the ACP bytes of a Russian name (cp1251 "Pak": CF E0 EA) are not UTF-8: the dll then reads the file as the ACP
    CHECK(!U8Valid("\xCF\xE0\xEA", 3), "cp1251 bytes are not UTF-8");
}

static void TestCut(void)
{
    CHECK(U8CutPartial("ab", 2) == 2 && U8CutPartial("", 0) == 0, "ascii");
    CHECK(U8CutPartial(PAK, 6) == 6, "complete");
    CHECK(U8CutPartial(PAK, 5) == 4 && U8CutPartial(PAK, 3) == 2 && U8CutPartial(PAK, 1) == 0, "cut Cyrillic");
    CHECK(U8CutPartial("a\xE2\x82", 3) == 1 && U8CutPartial("a\xE2\x82\xAC", 4) == 4, "3-byte");
    CHECK(U8CutPartial("a\xF0\x9F\x98", 4) == 1, "4-byte cut");
}

static void TestTemp(void)
{
    CHECK(U8IsTempName("x.cmtmp") && U8IsTempName("x.CMOLD") && U8IsTempName("0123456789abcdef wall.dds.cmtmp"), "suffixes");
    CHECK(U8IsTempName("_cmtmp_0a1b2c3d") && U8IsTempName("_CMTMP_x"), "_cmtmp_ folder");
    CHECK(!U8IsTempName("_cmtmp") && !U8IsTempName("cmtmp") && !U8IsTempName("x.cmtmpx") && !U8IsTempName(PAK) && !U8IsTempName("_Old"),
          "real names are not temp names");
    CHECK(!U8IsTempName("") && !U8IsTempName(".cmtm"), "short names");
}

static void TestNames(void)
{
    char n63[80], n64[80], n65[80], i;
    n63[0] = 0;
    for (i = 0; i < 31; ++i) strcat_s(n63, sizeof n63, "\xD0\xB0");
    strcat_s(n63, sizeof n63, "x");
    strcpy_s(n64, sizeof n64, n63);
    strcpy_s(n64 + 62, sizeof n64 - 62, "\xD0\xB1");  // 31 x 2 + 2 = 64 (replace the "x" and add a letter)
    memset(n65, 'q', 65), n65[65] = 0;
    CHECK(strlen(n63) == 63 && strlen(n64) == 64 && strlen(n65) == 65, "sizes %d %d %d", (int)strlen(n63), (int)strlen(n64), (int)strlen(n65));
    CHECK(U8NameOk(PAK) && U8NameOk(n63) && U8NameOk(n64), "Cyrillic, 63 and 64 bytes are fine");
    CHECK(!U8NameOk(n65) && !U8NameOk(""), "65 bytes / empty are not");
    CHECK(!U8NameOk("P??") && !U8NameOk("a*b") && !U8NameOk("a\\b") && !U8NameOk("\xCF\xE0\xEA"), "'?' names, wildcards, paths, cp1251 bytes");
    CHECK(sizeof(((CuOrder *)0)->name[0]) == 65 && CU_NAME_MAX == U8_NAME_BYTES + 1, "the name buffers hold 64 bytes + 0");
    CHECK(U8PathFits(100, 64, 260) && U8PathFits(194, 64, 260) && !U8PathFits(195, 64, 260) && !U8PathFits(259, 0, 260), "path length rule");
}

static void TestOrder(void)
{
    CuOrder o;
    char text[600], names[4][CU_NAME_MAX];
    int why[4], out[4], k, bad;
    char n64[80];
    // UTF-8, no BOM, CRLF: a Russian name, "-" off, a 64-byte name
    memset(n64, 0, sizeof n64);
    { int i; for (i = 0; i < 32; ++i) strcat_s(n64, sizeof n64, "\xD0\xB0"); }
    sprintf_s(text, sizeof text, "%s\r\n-%s\r\n# note\r\n%s\r\n", PAK, PAK " 2", n64);
    bad = CuOrderParse(text, &o);
    CHECK(!bad && o.n == 3 && !strcmp(o.name[0], PAK) && !o.off[0] && !strcmp(o.name[1], PAK " 2") && o.off[1] && !strcmp(o.name[2], n64),
          "CRLF lines: n=%d bad=%d", o.n, bad);
    // LF only + a BOM
    sprintf_s(text, sizeof text, "\xEF\xBB\xBF%s\n%s\n", PAK, "Latin Pack");
    CuOrderParse(text, &o);
    CHECK(o.n == 2 && !strcmp(o.name[0], PAK) && !strcmp(o.name[1], "Latin Pack"), "BOM + LF: %d", o.n);
    // a 65-byte line is refused, never cut
    { char big[100]; memset(big, 'z', 65), big[65] = 0; sprintf_s(text, sizeof text, "%s\r\n%s\r\n", big, PAK); bad = CuOrderParse(text, &o); }
    CHECK(bad == 1 && o.n == 1 && !strcmp(o.name[0], PAK), "65-byte line refused: bad=%d n=%d", bad, o.n);
    // the order of real folders: the listed Russian pack first, "-" off, a leftover _cmtmp_ folder never a pack (the scan drops it earlier)
    strcpy_s(names[0], CU_NAME_MAX, "Zeta");
    strcpy_s(names[1], CU_NAME_MAX, PAK);
    strcpy_s(names[2], CU_NAME_MAX, PAK " 2");
    strcpy_s(names[3], CU_NAME_MAX, "_cmtmp_0a1b");
    sprintf_s(text, sizeof text, "%s\r\n-%s\r\n", PAK, PAK " 2");
    CuOrderParse(text, &o);
    k = CuOrderPacks(names, 4, &o, out, 31, why);
    CHECK(k == 2 && out[0] == 1 && out[1] == 0 && why[2] == CU_PACK_OFF && why[3] == CU_PACK_UNDERSCORE, "order: %d (%d %d) why %d %d", k, out[0], out[1], why[2], why[3]);
    // cp1251 mojibake of the UTF-8 bytes (what an ANSI read of the file gave): it names no folder, nothing faults
    {
        const char *moj = "\xD0\x9F\xD0\xB0\xD0\xBA";  // the UTF-8 bytes...
        char m[64];
        sprintf_s(m, sizeof m, "%s", "\xD0\x9F\xD0\xB0\xD0\xBA");
        (void)moj;
        // the cp1251 -> UTF-8 re-encoding of those 6 bytes: P-with-bar etc. = "\xD0\xA0\xD1\x9F\xD0\xA0\xC2\xB0..." (double encoding)
        sprintf_s(text, sizeof text, "\xD0\xA0\xD1\x9F\xD0\xA0\xC2\xB0\xD0\xA0\xC2\xBA\r\n");
        CuOrderParse(text, &o);
        strcpy_s(names[0], CU_NAME_MAX, PAK);
        k = CuOrderPacks(names, 1, &o, out, 31, why);
        CHECK(o.n == 1 && U8Valid(o.name[0], strlen(o.name[0])) && strcmp(o.name[0], PAK) != 0, "mojibake line is a different (valid) name");
        CHECK(k == 1 && out[0] == 0 && why[0] == CU_PACK_USED, "the pack is still used (A..Z), not matched by the mojibake line");
    }
    // invalid UTF-8 in a line (a cp1251 file): the parser keeps bytes; the dll turns the whole file into UTF-8 first (u8path.inc), here
    // it only must not fault and its name is not valid UTF-8
    sprintf_s(text, sizeof text, "\xCF\xE0\xEA\r\n");
    CuOrderParse(text, &o);
    CHECK(o.n == 1 && !U8Valid(o.name[0], strlen(o.name[0])), "invalid UTF-8 line parsed without a fault");
    // a name with '?' (what the A calls showed)
    CHECK(!U8NameOk("???"), "'?' name rejected");
}

static void TestPackTxt(void)
{
    CuPackInfo p;
    char text[400];
    int i;
    char longName[200];
    longName[0] = 0;
    for (i = 0; i < 40; ++i) strcat_s(longName, sizeof longName, "\xD0\xB0");  // 80 bytes: cut at 64 -> must not split a letter
    sprintf_s(text, sizeof text, "name=%s\nauthor=%s\n", PAK, longName);
    CuPackTxtParse(text, &p);
    CHECK(!strcmp(p.name, PAK), "Russian name kept");
    CHECK(strlen(p.author) == 64 && U8Valid(p.author, strlen(p.author)), "a long UTF-8 author is cut at a letter: %d", (int)strlen(p.author));
    sprintf_s(text, sizeof text, "name=x%s\n", longName);  // 1 + 80 bytes: cut at 64 would split a letter (63 bytes + half)
    CuPackTxtParse(text, &p);
    CHECK(U8Valid(p.name, strlen(p.name)) && strlen(p.name) <= 64, "odd cut: %d", (int)strlen(p.name));
}

static void TestFontStem(void)
{
    char st[FN_STEM_MAX], cu[FN_STEM_MAX];
    const char *ru = "\xD0\xA8\xD1\x80\xD0\xB8\xD1\x84\xD1\x82";  // a Russian stem
    CHECK(FnIniName(ru, st, sizeof st) && !strcmp(st, ru), "Russian stem: %s", st);
    CHECK(FnRowOfIni(ru, cu, sizeof cu) == FN_ROW_CUSTOM && !strcmp(cu, ru), "Russian stem is the Custom row");
    CHECK(!FnIniName("\xD0", st, sizeof st) && !st[0], "a cut letter is no name");
    CHECK(!FnIniName("\xCF\xE0\xEA", st, sizeof st), "bytes that are not UTF-8 are no name (the dll turns an ACP value into UTF-8 first)");
    CHECK(!FnIniName("..\\\xD0\xA8", st, sizeof st) && !FnIniName("\xD0\xA8.x", st, sizeof st), "paths and dots still refused");
    CHECK(FnIniName("EB Garamond", st, sizeof st) && !strcmp(st, "EBGaramond"), "ASCII unchanged");
    CHECK(FnIniName("\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0\xD0\xB0", st, sizeof st) &&
              strlen(st) <= 62 + 32 && U8Valid(st, strlen(st)), "a 32-letter stem fits and stays valid");
}

int main(void)
{
    TestValid();
    TestCut();
    TestTemp();
    TestNames();
    TestOrder();
    TestPackTxt();
    TestFontStem();
    printf("u8name_test: %d checks, %d failed\n", g_checks, g_fails);
    return g_fails ? 1 : 0;
}
