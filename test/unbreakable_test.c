// v3.65 CH365E: native test of src\unbreakable_sim.h and Unbreakable's site (test\build_ub_test.cmd; DESIGN.md 13.6).
// UbWear for Off / On x the items (the Medallion never), UbOfText's words, and the stock exe (read only): the 5 bytes at
// 0x4F6B0A (call 4F5C60), ItemGetWear's 69 bytes by length + MD5 (the same check unbreakable.inc's Site makes), that
// 0x4F6B0A is the lookup's ONLY caller, its edx / Medallion contract and the break test behind the call, and that
// unbreakable.inc's two Site lines are these bytes.
// Usage: out\unbreakable_test.exe [path of the stock sh4.exe] (default SH4Decomp orig\sh4.exe)
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/stockhash_sim.h"
#include "../src/unbreakable_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static unsigned char *g_exe;
static long g_exeN;
static unsigned char *ReadAll(const char *path, long *n)
{
    FILE *f = fopen(path, "rb");
    unsigned char *b;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *n = ftell(f);
    fseek(f, 0, SEEK_SET);
    b = (unsigned char *)malloc(*n + 1);
    if (b && fread(b, 1, *n, f) != (size_t)*n) { free(b); b = NULL; }
    if (b) b[*n] = 0;
    fclose(f);
    return b;
}
static const unsigned char *Va(unsigned long va) { return g_exe + (va - 0x400E00); }  // .text: file = VA - 0x400E00

static void TestRule(void)
{
    int on, item, bad = 0;
    for (on = 0; on <= 1; ++on)
        for (item = 0; item <= 0xFF; ++item) {
            const int want = on && item != 8;
            if (UbWear(on, item) != want) ++bad;
        }
    CHECK(bad == 0, "UbWear(on, item) == on && item != 8 for 0..FF (%d wrong)", bad);
    CHECK(!UbWear(1, 8) && !UbWear(0, 8), "the Medallion takes the stock lookup in both");
    for (item = 0x15; item <= 0x2D; item += 2) CHECK(UbWear(1, item) && !UbWear(0, item), "club / bottle %02X: On 0.0, Off stock", item);
    CHECK(UbWear(1, 0) && UbWear(1, 0x2E), "item 0 and the Broken Wine Bottle 2E (no wear in the game anyway): On gives 0.0");
}

static void TestWords(void)
{
    static const struct { const char *s; int def, v, known; } k[] = {
        { "On", 0, 1, 1 }, { "on", 0, 1, 1 }, { "ON", 0, 1, 1 }, { "1", 0, 1, 1 }, { "Yes", 0, 1, 1 }, { "  On\t", 0, 1, 1 },
        { "Off", 1, 0, 1 }, { "off", 1, 0, 1 }, { "0", 1, 0, 1 }, { "No", 1, 0, 1 }, { " no ", 1, 0, 1 },
        { "", 0, 0, 1 }, { "", 1, 1, 1 }, { "   ", 1, 1, 1 },
        { "Maybe", 0, 0, 0 }, { "Maybe", 1, 1, 0 }, { "Onn", 0, 0, 0 }, { "O", 1, 1, 0 }, { "2", 0, 0, 0 }, { "On Off", 0, 0, 0 },
    };
    int i, known;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) {
        const int v = UbOfText(k[i].s, k[i].def, &known);
        CHECK(v == k[i].v && known == k[i].known, "UbOfText(\"%s\", %d) = %d known %d (want %d / %d)", k[i].s, k[i].def, v, known, k[i].v,
              k[i].known);
    }
    CHECK(UbOfText(NULL, 1, &known) == 1 && known, "NULL = the default");
}

static int CountCallers(unsigned long target)  // direct E8 / E9 rel32 into target from .text
{
    const unsigned long lo = 0x401000, hi = 0x401000 + 0x1B5294;
    unsigned long va;
    int n = 0;
    for (va = lo; va + 5 <= hi; ++va) {
        const unsigned char *p = Va(va);
        if ((p[0] == 0xE8 || p[0] == 0xE9) && va + 5 + *(const int *)(p + 1) == target) ++n;
    }
    return n;
}

static void TestExe(const char *path)
{
    static const unsigned char kCall[5] = { 0xE8, 0x51, 0xF1, 0xFF, 0xFF };
    static const unsigned char kHead[9] = { 0x83, 0xFA, 0x08, 0xD9, 0x05, 0x64, 0xE0, 0x5C, 0x00 };  // cmp edx, 8; fld [5CE064] (0.0)
    static const unsigned char kAfter[7] = { 0xD8, 0x2C, 0xF5, 0x60, 0x7B, 0x3D, 0x01 };  // fsubr [esi*8+13D7B60] (the condition)
    const unsigned char *p;
    g_exe = ReadAll(path, &g_exeN);
    CHECK(g_exe != NULL && g_exeN > 0x1B6000, "the stock exe %s is readable", path);
    if (!g_exe) return;
    p = Va(0x4F6B0A);
    CHECK(!memcmp(p, kCall, 5), "0x4F6B0A = E8 51 F1 FF FF");
    CHECK(0x4F6B0A + 5 + *(const int *)(p + 1) == 0x4F5C60, "the call's target is ItemGetWear 0x4F5C60");
    CHECK(StockHashOk(Va(0x4F5C60), 69, "bf1d942e2b8c6518408df1b812d29ce0"), "ItemGetWear's 69 bytes match unbreakable.inc's MD5");
    CHECK(Va(0x4F5C60)[68] == 0xC3, "ItemGetWear ends with its ret at 0x4F5CA4 (69 bytes)");
    CHECK(!memcmp(Va(0x4F5C60), kHead, sizeof kHead), "ItemGetWear starts `cmp edx, 8` (the item is edx; the Medallion's branch)");
    CHECK(!memcmp(Va(0x4F6B0F), kAfter, sizeof kAfter), "behind the call: fsubr [condition] (wear 0.0 leaves it as it is)");
    CHECK(CountCallers(0x4F5C60) == 1, "0x4F6B0A is ItemGetWear's only direct caller (%d found)", CountCallers(0x4F5C60));
    {   // a changed byte fails the hashed check (the Site refuses another mod's code)
        unsigned char c[69];
        memcpy(c, Va(0x4F5C60), 69);
        c[0x16] ^= 1;  // the `je 4F5CA4` at 0x4F5C76 (the archive cheat table's patch site)
        CHECK(!StockHashOk(c, 69, "bf1d942e2b8c6518408df1b812d29ce0"), "one changed byte fails the check");
    }
}

static void TestSource(void)
{
    long n;
    char *s = (char *)ReadAll("..\\src\\unbreakable.inc", &n), *t;
    int i, j;
    CHECK(s != NULL, "src\\unbreakable.inc is readable");
    if (!s) return;
    for (i = j = 0; s[i]; ++i)
        if (s[i] != ' ' && s[i] != '\t' && s[i] != '\r' && s[i] != '\n') s[j++] = s[i];
    s[j] = 0;
    t = s;
    CHECK(strstr(t, "{0x4F6B0A,{0xE8,0x51,0xF1,0xFF,0xFF},5}") != NULL, "unbreakable.inc's call Site is these 5 bytes");
    CHECK(strstr(t, "{0x4F5C60,{0},69,\"bf1d942e2b8c6518408df1b812d29ce0\"}") != NULL, "unbreakable.inc's ItemGetWear Site is this MD5");
    CHECK(strstr(t, "GpBranch(&one,0x4F6B0A,0xE8,hkUbWear,5)") != NULL, "the hook is a 5-byte call at 0x4F6B0A");
    CHECK(strstr(t, "cmpedx,UB_ITEM_MEDALLION") != NULL, "the stub passes the Medallion to the stock lookup");
    free(s);
}

int main(int argc, char **argv)
{
    TestRule();
    TestWords();
    TestExe(argc > 1 ? argv[1] : "sh4.exe");
    TestSource();
    printf("unbreakable_test: %d checks, %d failures\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
