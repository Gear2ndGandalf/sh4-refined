// v3.64 HS364: native test of src\stockhash_sim.h (test\build_stockhash_test.cmd): the MD5 (RFC 1321's test strings), the
// check's refusals (one changed byte, a wrong length, no hash, a malformed hash), and every hashed byte check in src\
// (a Site written `{ 0xVA, { 0 }, len, "md5" }`) against the stock exe: the hash is the stock bytes', and one changed
// byte there fails it. Fade In's whole-function check (fadein_sim.h FI_SEE_*) is tested by test\fadein_sim_test.c.
// Usage: out\stockhash_sim_test.exe [path of the stock sh4.exe] (default SH4Decomp orig\sh4.exe, read only)
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include "../src/stockhash_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void Md5Hex(const void *p, size_t n, char hex[33])
{
    LhMd5 m;
    unsigned char d[16];
    LhMd5Init(&m);
    LhMd5Update(&m, p, n);
    LhMd5Final(&m, d);
    LhHex(d, 16, hex);
}

static void TestMd5(void)
{
    static const struct { const char *s, *md5; } k[] = {   // RFC 1321 A.5
        { "", "d41d8cd98f00b204e9800998ecf8427e" },
        { "a", "0cc175b9c0f1b6a831c399e269772661" },
        { "abc", "900150983cd24fb0d6963f7d28e17f72" },
        { "message digest", "f96b697d7cb7938d525a2f31aaf161d0" },
        { "abcdefghijklmnopqrstuvwxyz", "c3fcd3d76192e4007dfb496cca67e13b" },
        { "12345678901234567890123456789012345678901234567890123456789012345678901234567890", "57edf4a22be3c955ac49da2e2107b67a" },
    };
    int i;
    char hex[33];
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) {
        Md5Hex(k[i].s, strlen(k[i].s), hex);
        CHECK(!strcmp(hex, k[i].md5), "MD5(\"%s\") = %s (got %s)", k[i].s, k[i].md5, hex);
        if (k[i].s[0]) CHECK(StockHashOk(k[i].s, (int)strlen(k[i].s), k[i].md5), "StockHashOk(\"%s\")", k[i].s);
    }
}

static void TestRefusals(void)
{
    const char *s = "message digest", *h = "f96b697d7cb7938d525a2f31aaf161d0";
    char c[32];
    int k, bad = 0;
    for (k = 0; k < 14; ++k) {
        memcpy(c, s, 14);
        c[k] ^= 0x20;
        bad += StockHashOk(c, 14, h);
    }
    CHECK(bad == 0, "any one changed byte fails (%d passed)", bad);
    CHECK(!StockHashOk(s, 13, h) && !StockHashOk(s, 15, h), "a wrong length fails");
    CHECK(!StockHashOk(NULL, 14, h) && !StockHashOk(s, 0, h) && !StockHashOk(s, -1, h), "no bytes / no length fails");
    CHECK(!StockHashOk(s, 14, NULL) && !StockHashOk(s, 14, "") && !StockHashOk(s, 14, "f96b697d7cb7938d525a2f31aaf161d"),
          "no hash or a short one fails");
    CHECK(!StockHashOk(s, 14, "f96b697d7cb7938d525a2f31aaf161d00") && !StockHashOk(s, 14, "F96B697D7CB7938D525A2F31AAF161D0"),
          "a long or upper-case hash fails (the source writes 32 lower-case digits)");
}

// ---------------------------------------------------------------- the stock exe (sections at their VAs)
static unsigned char *g_exe;
static long g_exeLen;
static const unsigned char *ExeAt(unsigned long va, int n)
{
    unsigned pe, nsec, opt, k;
    if (!g_exe || n <= 0) return NULL;
    memcpy(&pe, g_exe + 0x3C, 4);
    nsec = (unsigned)(g_exe[pe + 6] | g_exe[pe + 7] << 8);
    opt = (unsigned)(g_exe[pe + 20] | g_exe[pe + 21] << 8);
    for (k = 0; k < nsec; ++k) {
        const unsigned char *s = g_exe + pe + 24 + opt + 40 * k;
        unsigned sva, rs, rp;
        memcpy(&sva, s + 12, 4), memcpy(&rs, s + 16, 4), memcpy(&rp, s + 20, 4);
        if (va >= 0x400000ul + sva && va + (unsigned long)n <= 0x400000ul + sva + rs && (long)(rp + rs) <= g_exeLen)
            return g_exe + rp + (va - 0x400000ul - sva);
    }
    return NULL;
}
static int LoadExe(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    g_exeLen = ftell(f);
    fseek(f, 0, SEEK_SET);
    g_exe = (unsigned char *)malloc((size_t)g_exeLen);
    if (!g_exe || fread(g_exe, 1, (size_t)g_exeLen, f) != (size_t)g_exeLen) {
        fclose(f);
        free(g_exe), g_exe = NULL;
        return 0;
    }
    fclose(f);
    return 1;
}

// every `{ 0xVA, { 0 }, len, "md5" }` in one source file: the stock bytes have that MD5; one changed byte fails
static int CheckFile(const char *path)
{
    FILE *f = fopen(path, "rb");
    char *t, *p;
    long n;
    int found = 0;
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    t = (char *)calloc((size_t)n + 1, 1);
    if (!t || fread(t, 1, (size_t)n, f) != (size_t)n) {
        fclose(f);
        free(t);
        CHECK(0, "%s could not be read", path);
        return 0;
    }
    fclose(f);
    for (p = strstr(t, "{ 0x"); p; p = strstr(p + 1, "{ 0x")) {
        unsigned long va;
        int len;
        char md5[40];
        const unsigned char *b;
        if (sscanf(p, "{ 0x%lx, { 0 }, %d, \"%39[^\"]\" }", &va, &len, md5) != 3) continue;
        ++found;
        b = ExeAt(va, len);
        CHECK(strlen(md5) == STOCK_MD5_LEN, "%s: %08lX: the hash has 32 digits (%s)", path, va, md5);
        CHECK(len > 0 && len <= 4096 && b, "%s: %08lX + %d is inside the exe", path, va, len);
        if (b && len > 0 && len <= 4096) {
            unsigned char c[4096];
            char hex[33];
            Md5Hex(b, (size_t)len, hex);
            CHECK(StockHashOk(b, len, md5), "%s: %08lX, %d bytes: the stock MD5 is %s (the source says %s)", path, va, len, hex, md5);
            memcpy(c, b, (size_t)len);
            c[len / 2] ^= 0x01;
            CHECK(!StockHashOk(c, len, md5), "%s: %08lX: a changed byte fails", path, va);
            printf("hashed check %08lX, %d bytes, md5 %s: %s (%s)\n", va, len, md5, StockHashOk(b, len, md5) ? "stock" : "DIFFERS", path);
        }
    }
    free(t);
    return found;
}

static int CheckSources(void)
{
    static const char *const kGlob[] = { "..\\src\\*.inc", "..\\src\\*.c", "..\\src\\*.h" };
    int g, found = 0;
    for (g = 0; g < 3; ++g) {
        struct _finddata_t fd;
        intptr_t h = _findfirst(kGlob[g], &fd);
        if (h == -1) continue;
        do {
            char path[512];
            sprintf(path, "..\\src\\%s", fd.name);
            found += CheckFile(path);
        } while (_findnext(h, &fd) == 0);
        _findclose(h);
    }
    return found;
}

int main(int argc, char **argv)
{
    const char *exe = argc > 1 ? argv[1] : "sh4.exe";
    TestMd5();
    TestRefusals();
    if (!LoadExe(exe)) {
        CHECK(0, "the stock exe %s could not be read", exe);
    } else {
        const int n = CheckSources();
        // hitpool.inc 00561441 / 005614B0, sound.inc 0040AB4E (v3.64 HS364); a later one adds to the count
        CHECK(n >= 3, "the hashed checks in src\\ were found (%d)", n);
        printf("src\\: %d hashed byte check(s), all against %s\n", n, exe);
    }
    printf("%s: %d checks, %d failed\n", g_fail ? "FAIL" : "ok", g_n, g_fail);
    return g_fail ? 1 : 0;
}
