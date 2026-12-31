// v3.73 P3 (U1): native test of src\packs_sim.h, the pure rules of the pack rows: pack.ini, the pack state, the "-Name"
// line flip of load_order.txt (design b), the [CustomPacks] key rules (design a), the per-layer counts, the row's label
// and help line, the word limits. build: test\build_packs_test.cmd (x86 /O2 /W3 as build.cmd).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/packs_sim.h"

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

// ---------------------------------------------------------------- pack.ini
static void TestIni(void)
{
    CuPackInfo p;
    CuPackExtra x;
    char big[70000];
    int r, i;
    size_t n;
    const char *cm =
        "; sample\r\n[Pack]\r\nname = Brighter Menus\r\nauthor = Sample Author\r\nversion = 1.2\r\n"
        "description = Menu art, redrawn\r\ncode = 1\r\nrequires = 3.70.0\r\nid = brighter-menus\r\n\r\n[Files]\r\nname = nope\r\n";
    r = CuPackIniParse(cm, &p, &x);
    CHECK(r == 1 && !strcmp(p.name, "Brighter Menus") && !strcmp(p.author, "Sample Author") && !strcmp(p.version, "1.2"), "cm sample: %s|%s|%s", p.name, p.author, p.version);
    CHECK(!strcmp(p.desc, "Menu art, redrawn") && x.code == 1 && !strcmp(x.requires, "3.70.0") && !strcmp(x.id, "brighter-menus") && x.hasIni == 1, "cm sample rest");
    r = CuPackIniParse("\xEF\xBB\xBF[Pack]\nname=Bom\n", &p, &x);
    CHECK(r == 1 && !strcmp(p.name, "Bom"), "bom + LF only");
    r = CuPackIniParse("[PACK]\nid=z\nversion=2\nname=N\nAUTHOR=A\n", &p, &x);
    CHECK(r == 1 && !strcmp(p.name, "N") && !strcmp(p.author, "A") && !strcmp(p.version, "2") && !strcmp(x.id, "z"), "other order, case ignored");
    r = CuPackIniParse("[Pack]\n  Name   =    x   \n", &p, &x);
    CHECK(!strcmp(p.name, "x"), "blanks around '=' trimmed: '%s'", p.name);
    r = CuPackIniParse("[Pack]\nname=first\nname=second\n", &p, &x);
    CHECK(!strcmp(p.name, "first"), "first of two name= wins");
    r = CuPackIniParse("[files]\nname=before\n[Pack]\nauthor=A\n", &p, &x);
    CHECK(r == 1 && p.name[0] == 0 && !strcmp(p.author, "A"), "[files] before [Pack] ignored");
    r = CuPackIniParse("[Pack]\nauthor=A\n[Files]\nname=after\n[Pack]\nname=again\n", &p, &x);
    CHECK(p.name[0] == 0 && !strcmp(p.author, "A"), "stops at the next section header");
    r = CuPackIniParse("[Pack]\n# c\n; c\nname=x ;c\nauthor=x;c\nversion=y #c\nurl=a#b\n", &p, &x);
    CHECK(!strcmp(p.name, "x") && !strcmp(p.author, "x;c") && !strcmp(p.version, "y") && !strcmp(p.url, "a#b"), "inline comments: '%s' '%s' '%s' '%s'", p.name, p.author, p.version, p.url);
    r = CuPackIniParse("[Pack]\ncode=0\n", &p, &x);
    CHECK(x.code == 0, "code=0");
    r = CuPackIniParse("[Pack]\ncode=\n", &p, &x);
    CHECK(x.code == 0, "code=");
    r = CuPackIniParse("[Pack]\ncode=2\n", &p, &x);
    CHECK(x.code == 0, "code=2 is 0");
    r = CuPackIniParse("[Pack]\nname=x\n", &p, &x);
    CHECK(x.code == 0 && x.id[0] == 0, "no code: 0");
    r = CuPackIniParse("name=x\n[Other]\nname=y\n", &p, &x);
    CHECK(r == 0 && p.name[0] == 0 && p.author[0] == 0 && p.desc[0] == 0, "no [Pack]: returns 0, fields empty");
    r = CuPackIniParse(NULL, &p, &x);
    CHECK(r == 0, "NULL text");
    // the 300-byte description: ASCII cut to 127
    {
        char t[600];
        memset(big, 0, sizeof big);
        strcpy(t, "[Pack]\ndescription=");
        n = strlen(t);
        memset(t + n, 'd', 300);
        t[n + 300] = 0;
        strcat(t, "\n");
        r = CuPackIniParse(t, &p, &x);
        CHECK(strlen(p.desc) == 127, "desc cut to 127: %d", (int)strlen(p.desc));
        // a 3-byte character straddling the cut: 126 ASCII + E2 82 AC (bytes 127..129) -> dropped whole
        strcpy(t, "[Pack]\ndescription=");
        n = strlen(t);
        memset(t + n, 'd', 126);
        memcpy(t + n + 126, "\xE2\x82\xAC", 3);
        memset(t + n + 129, 'e', 100);
        t[n + 229] = 0;
        r = CuPackIniParse(t, &p, &x);
        CHECK(strlen(p.desc) == 126 && p.desc[125] == 'd', "straddling 3-byte char dropped whole: %d", (int)strlen(p.desc));
        // a 3-byte character fully inside the limit stays
        strcpy(t, "[Pack]\ndescription=");
        n = strlen(t);
        memset(t + n, 'd', 124);
        memcpy(t + n + 124, "\xE2\x82\xAC", 3);
        memset(t + n + 127, 'e', 50);
        t[n + 177] = 0;
        r = CuPackIniParse(t, &p, &x);
        CHECK(strlen(p.desc) == 127 && (unsigned char)p.desc[124] == 0xE2 && (unsigned char)p.desc[126] == 0xAC, "whole char inside the cut kept");
    }
    {
        char t[400];
        strcpy(t, "[Pack]\nname=");
        memset(t + 12, 'n', 100);
        strcpy(t + 112, "\nauthor=");
        memset(t + 120, 'a', 100);
        strcpy(t + 220, "\nversion=");
        memset(t + 229, 'v', 100);
        t[329] = 0;
        r = CuPackIniParse(t, &p, &x);
        CHECK(strlen(p.name) == 63 && strlen(p.author) == 63 && strlen(p.version) == 23, "name 63 / author 63 / version 23: %d %d %d", (int)strlen(p.name), (int)strlen(p.author), (int)strlen(p.version));
        strcpy(t, "[Pack]\nid=");
        memset(t + 10, 'i', 60);
        strcpy(t + 70, "\nrequires=");
        memset(t + 80, 'r', 60);
        t[140] = 0;
        r = CuPackIniParse(t, &p, &x);
        CHECK(strlen(x.id) == 32 && strlen(x.requires) == 15, "id 32 / requires 15");
    }
    r = CuPackIniParse("[Pack]\nname=a\tb\x01" "c\n", &p, &x);
    CHECK(!strcmp(p.name, "a b c"), "control bytes -> blank: '%s'", p.name);
    // a 64 KB text with [Pack] first parses
    strcpy(big, "[Pack]\nname=Late\nauthor=B\n");
    n = strlen(big);
    for (i = 0; n + 40 < 65536; ++i) n += (size_t)sprintf_s(big + n, sizeof big - n, "; filler line number %d xxxxxxxx\n", i);
    big[n] = 0;
    r = CuPackIniParse(big, &p, &x);
    CHECK(r == 1 && !strcmp(p.name, "Late") && !strcmp(p.author, "B") && n >= 65000, "64 KB text parses (%d bytes)", (int)n);
}

// ---------------------------------------------------------------- CuPackState
static void TestState(void)
{
    int u, o, v;
    for (u = 0; u < 2; ++u)
        for (o = 0; o < 2; ++o)
            for (v = -1; v <= 1; ++v) {
                int want, s = CuPackState(u, 0, o, v);
                if (u) want = CU_PS_OFF_FOLDER;
                else if (v == 1) want = o ? CU_PS_ON_INI : CU_PS_ON;
                else if (v == 0) want = o ? CU_PS_OFF_ORDER : CU_PS_OFF_INI;
                else want = o ? CU_PS_OFF_ORDER : CU_PS_ON;
                CHECK(s == want, "state u%d o%d v%d: %d want %d", u, o, v, s, want);
            }
    CHECK(CuPackState(0, 1, 0, -1) == CU_PS_OFF_TOOMANY && CuPackState(0, 1, 1, 1) == CU_PS_OFF_TOOMANY, "too many");
    CHECK(CuPackState(1, 1, 0, -1) == CU_PS_OFF_FOLDER, "underscore beats too many");
}

// ---------------------------------------------------------------- CuOrderFlip
static int Flip(const char *in, const char *name, int on, char *out, size_t cap, size_t *n)
{
    return CuOrderFlip(in, in ? strlen(in) : 0, name, on, out, cap, n);
}
#define FLIP_IS(in, name, on, want)                                                                                    \
    do {                                                                                                               \
        char o_[512];                                                                                                  \
        size_t n_;                                                                                                     \
        const int r_ = Flip(in, name, on, o_, sizeof o_, &n_);                                                         \
        o_[n_ < sizeof o_ ? n_ : sizeof o_ - 1] = 0;                                                                   \
        CHECK(r_ == CU_FLIP_WRITE && !strcmp(o_, want), "flip %s: r %d '%s' want '%s'", name, r_, o_, want);           \
    } while (0)
#define FLIP_RC(in, name, on, want)                                                                                    \
    do {                                                                                                               \
        char o_[512];                                                                                                  \
        size_t n_;                                                                                                     \
        const int r_ = Flip(in, name, on, o_, sizeof o_, &n_);                                                         \
        CHECK(r_ == (want), "flip %s rc %d want %d", (name) ? (const char *)(name) : "(null)", r_, (int)(want));                                           \
    } while (0)

static void TestFlip(void)
{
    char o[2048], in[2048];
    size_t n;
    int r, i;
    FLIP_IS("A\r\nB\r\nC\r\n", "B", 0, "A\r\n-B\r\nC\r\n");
    FLIP_RC("A\r\n-B\r\nC\r\n", "B", 0, CU_FLIP_SAME);
    FLIP_IS("A\r\n-  B\r\nC\r\n", "B", 1, "A\r\nB\r\nC\r\n");
    FLIP_IS("A\n-\tB\nC\n", "b", 1, "A\nB\nC\n");
    FLIP_RC("A\r\nB\r\n", "B", 1, CU_FLIP_SAME);
    FLIP_RC("A\r\nB\r\n", "Z", 1, CU_FLIP_SAME);
    FLIP_RC(NULL, "Z", 1, CU_FLIP_SAME);
    // appending
    FLIP_IS("A\r\nB\r\n", "Z", 0, "A\r\nB\r\n-Z\r\n");
    FLIP_IS("A\nB\n", "Z", 0, "A\nB\n-Z\n");
    FLIP_IS("A\r\nB", "Z", 0, "A\r\nB\r\n-Z\r\n");
    FLIP_IS("A\nB", "Z", 0, "A\nB\n-Z\n");
    FLIP_IS("A", "Z", 0, "A\r\n-Z\r\n");
    FLIP_IS("", "Z", 0, "-Z\r\n");
    FLIP_IS(NULL, "Z", 0, "-Z\r\n");
    FLIP_IS("A\nB\r\n", "Z", 0, "A\nB\r\n-Z\n");  // the first line end decides
    // BOM kept, first line matched
    FLIP_IS("\xEF\xBB\xBF" "A\r\nB\r\n", "A", 0, "\xEF\xBB\xBF-A\r\nB\r\n");
    FLIP_IS("\xEF\xBB\xBF-A\r\nB\r\n", "A", 1, "\xEF\xBB\xBF" "A\r\nB\r\n");
    FLIP_IS("\xEF\xBB\xBF", "Z", 0, "\xEF\xBB\xBF\r\n-Z\r\n");
    // a note is not matched
    FLIP_IS("#A\r\nB\r\n", "A", 0, "#A\r\nB\r\n-A\r\n");
    FLIP_RC("# A\r\n", "A", 1, CU_FLIP_SAME);
    // case ignored
    FLIP_IS("Hd Memos\r\n", "hD mEMOS", 0, "-Hd Memos\r\n");
    // the first of two matches changes
    FLIP_IS("A\r\nB\r\nA\r\n", "A", 0, "-A\r\nB\r\nA\r\n");
    FLIP_IS("-A\r\nA\r\n", "A", 1, "A\r\nA\r\n");
    // a leading-blank line keeps its blanks
    FLIP_IS("A\r\n  \tB  \r\n", "B", 0, "A\r\n  \t-B  \r\n");
    FLIP_IS("  - B\r\n", "B", 1, "  B\r\n");
    // trailing blanks / CR do not hinder the match
    FLIP_IS("B \t\r\nC", "B", 0, "-B \t\r\nC");
    // a name inside a longer line is not a match
    FLIP_IS("AB\r\n", "A", 0, "AB\r\n-A\r\n");
    // 64 names + a new one: FULL; 63: appended
    in[0] = 0;
    for (i = 0; i < 64; ++i) sprintf_s(in + strlen(in), sizeof in - strlen(in), "p%d\r\n", i);
    r = Flip(in, "NEW", 0, o, sizeof o, &n);
    CHECK(r == CU_FLIP_FULL && n == 0, "64 names: FULL (%d)", r);
    r = Flip(in, "p5", 0, o, sizeof o, &n);
    CHECK(r == CU_FLIP_WRITE && n == strlen(in) + 1 && !memcmp(o, in, 20) && o[20] == '-', "64 names, an existing one still flips (%d)", r);
    in[0] = 0;
    for (i = 0; i < 63; ++i) sprintf_s(in + strlen(in), sizeof in - strlen(in), "p%d\r\n", i);
    r = Flip(in, "NEW", 0, o, sizeof o, &n);
    CHECK(r == CU_FLIP_WRITE && n == strlen(in) + 6 && !strcmp(o + strlen(in), "-NEW\r\n"), "63 names: appended");
    // the same name listed twice counts once; "-X" lines count
    in[0] = 0;
    for (i = 0; i < 63; ++i) sprintf_s(in + strlen(in), sizeof in - strlen(in), "%sp%d\r\n", i % 2 ? "-" : "", i);
    strcat(in, "P0\r\n");
    r = Flip(in, "NEW", 0, o, sizeof o, &n);
    CHECK(r == CU_FLIP_WRITE, "63 distinct + a duplicate: appended (%d)", r);
    // cap too small
    {
        char small[8];
        r = CuOrderFlip("A\r\n", 3, "Z", 0, small, 5, &n);
        CHECK(r == CU_FLIP_BIG, "BIG on append (%d)", r);
        r = CuOrderFlip("A\r\n", 3, "A", 0, small, 3, &n);
        CHECK(r == CU_FLIP_BIG, "BIG on insert (%d)", r);
        r = CuOrderFlip("A\r\n", 3, "A", 0, small, 4, &n);
        CHECK(r == CU_FLIP_WRITE && n == 4 && !memcmp(small, "-A\r\n", 4), "exact cap fits (%d)", r);
    }
    // BAD
    r = CuOrderFlip("A\0B\r\n", 5, "Z", 0, o, sizeof o, &n);
    CHECK(r == CU_FLIP_BAD, "NUL in the input");
    FLIP_RC("A\r\n", "Z\r", 0, CU_FLIP_BAD);
    FLIP_RC("A\r\n", "Z\nY", 0, CU_FLIP_BAD);
    FLIP_RC("A\r\n", "", 0, CU_FLIP_BAD);
    FLIP_RC("A\r\n", NULL, 0, CU_FLIP_BAD);
    {
        char nm[CU_NAME_MAX + 4];
        memset(nm, 'n', sizeof nm - 1);
        nm[CU_NAME_MAX] = 0;
        FLIP_RC("A\r\n", nm, 0, CU_FLIP_BAD);
        nm[CU_NAME_MAX - 1] = 0;
        FLIP_RC("A\r\n", nm, 0, CU_FLIP_WRITE);
    }
    // round trips: off then on gives the original back (the line had no '-')
    {
        static const char *const files[] = { "A\r\nB\r\nC\r\n", "A\nB\nC", "\xEF\xBB\xBF" "B\r\n", "  \tB  \r\nA\r\n", "#n\r\nB\r\n#B\r\n" };
        int f;
        for (f = 0; f < 5; ++f) {
            char o2[512];
            size_t n2;
            const size_t l = strlen(files[f]);
            r = CuOrderFlip(files[f], l, "B", 0, o, sizeof o, &n);
            if (r == CU_FLIP_WRITE) r = CuOrderFlip(o, n, "B", 1, o2, sizeof o2, &n2);
            CHECK(r == CU_FLIP_WRITE && n2 == l && !memcmp(o2, files[f], l), "round trip file %d (%d)", f, r);
        }
    }
    // every byte outside the changed line is equal (insert: one byte more at the line's first non-blank)
    {
        const char *src = "# head\r\n\xEF\xBB\xBF-odd\r\n  Target  \r\nTail\n";
        const size_t l = strlen(src), at = (size_t)(strstr(src, "Target") - src);
        r = CuOrderFlip(src, l, "Target", 0, o, sizeof o, &n);
        CHECK(r == CU_FLIP_WRITE && n == l + 1 && !memcmp(o, src, at) && o[at] == '-' && !memcmp(o + at + 1, src + at, l - at), "bytes outside the line equal");
    }
}

// ---------------------------------------------------------------- (a) the key rules
static void TestKeys(void)
{
    char key[8][CU_NAME_MAX];
    int val[8], n, w, i;
    static const char sect[] = "A=1\0b=0\0c=x\0A=0\0\0";
    CuOrder o;
    int out[CU_LAYER_MAX], why[8], k;
    char names[4][CU_NAME_MAX];
    CHECK(CuIniKeyOk("Sample Pack") && CuIniKeyOk("a-b_c.d (2)") && CuIniKeyOk("A"), "plain names are keys");
    CHECK(!CuIniKeyOk("a=b") && !CuIniKeyOk("[x]") && !CuIniKeyOk(";x") && !CuIniKeyOk("#x") && !CuIniKeyOk(" x") && !CuIniKeyOk("\tx"), "reserved starts and '='");
    CHECK(!CuIniKeyOk("caf\xC3\xA9") && !CuIniKeyOk("") && !CuIniKeyOk(NULL) && !CuIniKeyOk("a\x7F"), "non-ASCII / empty");
    CHECK(CuIniKeyOk("a;b") && CuIniKeyOk("a[b") && CuIniKeyOk("a b"), "inner ; [ and blanks are fine");
    // CuIniKeyFor: the 8 cases
    for (i = 0; i < 8; ++i) {
        const int u = i & 1, oo = (i >> 1) & 1, want = (i >> 2) & 1;
        int wv = -9, r = CuIniKeyFor(u, oo, want, &wv);
        if (u) CHECK(r == CU_KEY_REFUSE, "refuse (u%d o%d w%d)", u, oo, want);
        else if (want == !oo) CHECK(r == CU_KEY_DELETE, "delete (o%d w%d)", oo, want);
        else CHECK(r == CU_KEY_SET && wv == want, "set (o%d w%d) -> %d", oo, want, wv);
    }
    // the section text
    n = CuPackKeysParse(sect, sizeof sect - 1, key, val, 8);
    CHECK(n == 2 && !strcmp(key[0], "A") && val[0] == 1 && !strcmp(key[1], "b") && val[1] == 0, "keys: n %d", n);
    n = CuPackKeysParse(sect, sizeof sect - 1, key, val, 1);
    CHECK(n == 1, "max respected");
    n = CuPackKeysParse("x = 1\0 Y=0 \0a=1\0\0", 18, key, val, 8);
    CHECK(n == 3 && !strcmp(key[0], "x") && val[0] == 1 && !strcmp(key[1], "Y") && val[1] == 0, "blanks around key / value: n %d", n);
    n = CuPackKeysParse("a=2\0b=\0=1\0noeq\0;c=1\0\0", 21, key, val, 8);
    CHECK(n == 0, "bad entries ignored: n %d", n);
    n = CuPackKeysParse("a=1\0A=0\0\0", 9, key, val, 8);
    CHECK(n == 1 && val[0] == 1, "case-ignored duplicate: first counts");
    n = CuPackKeysParse(NULL, 0, key, val, 8);
    CHECK(n == 0, "NULL section");
    // CuOrderApplyKeys then CuOrderPacks
    CuOrderParse("A\r\n-B\r\nC\r\n", &o);
    strcpy(key[0], "b"), val[0] = 1;  // clears B's '-'
    strcpy(key[1], "a"), val[1] = 0;  // sets A's '-'
    strcpy(key[2], "Zed"), val[2] = 0;  // not listed: appended off
    strcpy(key[3], "Nope"), val[3] = 1;  // not listed, on: nothing
    w = CuOrderApplyKeys(&o, key, val, 4);
    CHECK(w == 0 && o.n == 4 && !o.off[1] && o.off[0] && !o.off[2] && !strcmp(o.name[3], "Zed") && o.off[3], "keys applied: n %d", o.n);
    strcpy(names[0], "A"), strcpy(names[1], "B"), strcpy(names[2], "C"), strcpy(names[3], "Zed");
    k = CuOrderPacks(names, 4, &o, out, CU_LAYER_MAX, why);
    CHECK(k == 2 && out[0] == 1 && out[1] == 2, "order B, C: k %d", k);
    CHECK(why[0] == CU_PACK_OFF && why[1] == CU_PACK_USED && why[2] == CU_PACK_USED && why[3] == CU_PACK_OFF, "why: %d %d %d %d", why[0], why[1], why[2], why[3]);
    // a full order: a key 0 past the end is ignored and counted
    memset(&o, 0, sizeof o);
    for (i = 0; i < CU_ORDER_MAX; ++i) sprintf_s(o.name[i], CU_NAME_MAX, "p%d", i);
    o.n = CU_ORDER_MAX;
    strcpy(key[0], "New"), val[0] = 0;
    strcpy(key[1], "p3"), val[1] = 0;
    w = CuOrderApplyKeys(&o, key, val, 2);
    CHECK(w == 1 && o.n == CU_ORDER_MAX && o.off[3] == 1, "a key past the order is ignored and counted");
}

// ---------------------------------------------------------------- CuLayerCounts
static void TestCounts(void)
{
    // layers 0, 1, 2; keys 10 (layers 0, 1), 20 (layers 0, 1, 2), 30 (layer 2 only, two files), 40 (layer 1)
    CuEnt e[16];
    int n = 0, files[3] = { 0 }, conf[3] = { 0 };
#define ADD(k, l, rk) (e[n].key = (k), e[n].layer = (l), e[n].rank = (rk), e[n].file = n, ++n)
    ADD(30, 2, 1), ADD(10, 1, 0), ADD(20, 2, 0), ADD(10, 0, 0), ADD(40, 1, 0), ADD(20, 0, 0), ADD(20, 1, 0), ADD(30, 2, 0);
#undef ADD
    CuResolveSort(e, n);
    CuLayerCounts(e, n, 3, files, conf);
    CHECK(files[0] == 2 && files[1] == 3 && files[2] == 3, "files %d %d %d", files[0], files[1], files[2]);
    CHECK(conf[0] == 2 && conf[1] == 2 && conf[2] == 1, "conflicts %d %d %d", conf[0], conf[1], conf[2]);
    memset(files, 0, sizeof files), memset(conf, 0, sizeof conf);
    CuLayerCounts(e, 0, 3, files, conf);
    CHECK(!files[0] && !conf[0], "no entries");
}

// ---------------------------------------------------------------- label and line
static void Line(const char *ver, const char *aut, const char *desc, int state, int f, int c, char *out)
{
    CuPackInfo p;
    memset(&p, 0, sizeof p);
    strcpy_s(p.version, sizeof p.version, ver);
    strcpy_s(p.author, sizeof p.author, aut);
    strcpy_s(p.desc, sizeof p.desc, desc);
    CuPackLine(&p, state, f, c, out, 64);
}
#define LINE_IS(ver, aut, desc, st, f, c, want)                                                                        \
    do {                                                                                                               \
        char l_[64];                                                                                                   \
        Line(ver, aut, desc, st, f, c, l_);                                                                            \
        CHECK(!strcmp(l_, want), "line '%s' want '%s'", l_, want);                                                     \
        CHECK(strlen(l_) <= PK_LINE_MAX, "line over 52: '%s'", l_);                                                    \
    } while (0)

static void TestLine(void)
{
    CuPackInfo p;
    char l[64], a[64];
    int r;
    LINE_IS("1.2", "Sample Author", "", CU_PS_ON, 14, 1, "v1.2 by Sample Author - 14 files, 1 conflict");
    LINE_IS("1.2", "Sample Author", "", CU_PS_ON_INI, 1, 0, "v1.2 by Sample Author - 1 file, 0 conflicts");
    LINE_IS("1.2", "Sample Author", "", CU_PS_ON, 0, 2, "v1.2 by Sample Author - 0 files, 2 conflicts");
    LINE_IS("", "", "", CU_PS_ON, 14, 1, "14 files, 1 conflict");
    LINE_IS("2", "", "", CU_PS_ON, 3, 0, "v2 - 3 files, 0 conflicts");
    LINE_IS("", "Me", "", CU_PS_ON, 3, 0, "by Me - 3 files, 0 conflicts");
    LINE_IS("1.0", "Me", "", CU_PS_OFF_ORDER, 0, 0, "v1.0 by Me - switched off");
    LINE_IS("1.0", "Me", "", CU_PS_OFF_INI, 0, 0, "v1.0 by Me - switched off in game");
    LINE_IS("1.0", "Me", "", CU_PS_OFF_FOLDER, 0, 0, "v1.0 by Me - folder name starts with _");
    LINE_IS("1.0", "Me", "", CU_PS_OFF_TOOMANY, 0, 0, "v1.0 by Me - over 31 packs: not loaded");
    LINE_IS("", "", "", CU_PS_OFF_ORDER, 0, 0, "Switched off");
    LINE_IS("", "", "", CU_PS_OFF_INI, 0, 0, "Switched off in game");
    LINE_IS("", "", "", CU_PS_OFF_FOLDER, 0, 0, "Folder name starts with _");
    LINE_IS("", "", "", CU_PS_OFF_TOOMANY, 0, 0, "Over 31 packs: not loaded");
    LINE_IS("vV1", "", "", CU_PS_ON, 2, 0, "vV1 - 2 files, 0 conflicts");
    LINE_IS("V1", "A", "", CU_PS_ON, 2, 0, "V1 by A - 2 files, 0 conflicts");
    LINE_IS("v1", "A", "", CU_PS_ON, 2, 0, "v1 by A - 2 files, 0 conflicts");
    // a 63-byte author: cut so the line is 52 with the tail whole
    {
        char au[64];
        memset(au, 'A', 63);
        au[63] = 0;
        Line("1.2", au, "", CU_PS_ON, 14, 1, l);
        CHECK(strlen(l) == 52 && !strcmp(l + strlen(l) - strlen(" - 14 files, 1 conflict"), " - 14 files, 1 conflict") && !strncmp(l, "v1.2 by AAAA", 12), "63-byte author cut: '%s' (%d)", l, (int)strlen(l));
        Line("1.2", au, "", CU_PS_OFF_TOOMANY, 0, 0, l);
        CHECK(strlen(l) == 52 && !strcmp(l + strlen(l) - strlen(" - over 31 packs: not loaded"), " - over 31 packs: not loaded"), "cut with a long tail: '%s'", l);
    }
    // author gone, then the version cut
    {
        char ve[24];
        memset(ve, '9', 23);
        ve[23] = 0;
        Line(ve, "Somebody", "", CU_PS_OFF_TOOMANY, 0, 0, l);
        CHECK(strlen(l) <= 52 && strstr(l, "over 31 packs: not loaded") && !strstr(l, "by "), "version kept, author dropped: '%s'", l);
        Line("1.2", "Somebody", "", CU_PS_ON, 100000, 100000, l);  // 22 chars of tail + 3: fits whole with a short head
        CHECK(strlen(l) <= 52 && strstr(l, "100000 files, 100000 conflicts"), "long numbers: '%s'", l);
    }
    // a non-ASCII author -> '?'
    LINE_IS("1", "Ren\xC3\xA9" "e", "", CU_PS_ON, 1, 1, "v1 by Ren?e - 1 file, 1 conflict");
    LINE_IS("1", "\xE2\x82\xAC\xE2\x82\xAC", "", CU_PS_ON, 1, 1, "v1 by ?? - 1 file, 1 conflict");  // one '?' per sequence
    // decision 2: the description wins when it is not empty
    LINE_IS("1.2", "Sample Author", "Menu art, redrawn", CU_PS_ON, 14, 1, "Menu art, redrawn");
    LINE_IS("", "", "Menu art, redrawn", CU_PS_OFF_ORDER, 0, 0, "Menu art, redrawn");
    {
        char d[128];
        memset(d, 'd', 127);
        d[127] = 0;
        Line("1", "A", d, CU_PS_ON, 1, 1, l);
        CHECK(strlen(l) == 52 && l[51] == 'd', "description cut to 52: %d", (int)strlen(l));
        memset(d, 'd', 52);
        d[52] = 0;
        Line("1", "A", d, CU_PS_ON, 1, 1, l);
        CHECK(strlen(l) == 52, "52-byte description kept");
    }
    LINE_IS("1", "A", "Caf\xC3\xA9 art", CU_PS_ON, 1, 1, "Caf? art");
    // CuPackLine into a small buffer never overruns
    memset(&p, 0, sizeof p);
    strcpy(p.desc, "abcdefghij");
    memset(a, 'Z', sizeof a);
    r = CuPackLine(&p, CU_PS_ON, 1, 1, a, 5);
    CHECK(r == 4 && !strcmp(a, "abcd") && a[5] == 'Z', "small cap");
    // labels
    memset(&p, 0, sizeof p);
    strcpy(p.name, "Brighter Menus");
    r = CuPackLabel(&p, "folder-name", l, 19);
    CHECK(r == 14 && !strcmp(l, "Brighter Menus"), "name over folder");
    p.name[0] = 0;
    r = CuPackLabel(&p, "folder-name", l, 19);
    CHECK(!strcmp(l, "folder-name"), "folder when no name");
    memset(p.name, 'n', 30);
    p.name[30] = 0;
    r = CuPackLabel(&p, "f", l, 19);
    CHECK(r == 18 && strlen(l) == 18, "30-byte name cut at 18");
    strcpy(p.name, "Caf\xC3\xA9 Pack \xE2\x82\xAC");
    r = CuPackLabel(&p, "f", l, 19);
    CHECK(!strcmp(l, "Caf? Pack ?"), "non-ASCII label: '%s'", l);
    r = CuPackLabel(NULL, "Raw\xFF" "x", l, 19);
    CHECK(!strcmp(l, "Raw?x"), "stray byte: '%s'", l);
    // CuAsciiOnly
    r = CuAsciiOnly("a\tb\xF0\x9F\x98\x80" "c", l, sizeof l);
    CHECK(r == 5 && !strcmp(l, "a?b?c"), "ascii only: '%s'", l);
    r = CuAsciiOnly("abcdef", l, 4);
    CHECK(r == 3 && !strcmp(l, "abc"), "ascii only cap");
}

// ---------------------------------------------------------------- word limits
static void TestWords(void)
{
    char b[96];
    static const struct { const char *s; size_t max; const char *what; } w[] = {
        { PK_W_VALUE_FOLDER, PK_VALUE_MAX, "value folder" },
        { PK_W_RELOAD_LABEL, PK_LABEL_MAX, "reload label" },
        { PK_W_RELOAD_LINE, PK_LINE_MAX, "reload line" },
        { PK_W_RELOAD_BUSY, PK_LINE_MAX, "reload busy" },
        { PK_W_NEEDS_CONTENT, PK_LINE_MAX, "needs content" },
        { PK_W_FAIL_ORDER, PK_LINE_MAX, "fail order" },
        { PK_W_FAIL_INI, PK_LINE_MAX, "fail ini" },
        { PK_W_FULL, PK_LINE_MAX, "full" },
        { PK_W_TOOBIG, PK_LINE_MAX, "too big" },
        { PK_W_LINK, PK_LINE_MAX, "link" },
        { PK_W_TAIL_OFF_ORDER, PK_LINE_MAX, "tail order" },
        { PK_W_TAIL_OFF_INI, PK_LINE_MAX, "tail ini" },
        { PK_W_TAIL_OFF_FOLDER, PK_LINE_MAX, "tail folder" },
        { PK_W_TAIL_OFF_TOOMANY, PK_LINE_MAX, "tail toomany" },
    };
    size_t i;
    for (i = 0; i < sizeof w / sizeof w[0]; ++i) CHECK(strlen(w[i].s) <= w[i].max, "%s: %d > %d", w[i].what, (int)strlen(w[i].s), (int)w[i].max);
    sprintf_s(b, sizeof b, PK_W_RELOAD_DONE_FMT, 15, 15);
    CHECK(strlen(b) <= PK_LINE_MAX && !strcmp(b, "Read again: 15 packs, 15 on."), "reload done: '%s'", b);
    sprintf_s(b, sizeof b, PK_W_RELOAD_DONE_FMT, 999, 999);
    CHECK(strlen(b) <= PK_LINE_MAX, "reload done, large numbers");
    CHECK(PK_LABEL_MAX == 18 && PK_VALUE_MAX == 13 && PK_LINE_MAX == 52, "limits as gen_ol_words.py");
    CHECK(CU_PACK_SWITCH == CU_SWITCH_ORDER || CU_PACK_SWITCH == CU_SWITCH_INI, "switch macro");
}

// ---------------------------------------------------------------- v3.74 PACKS374: one active pack
static void TestPacks374(void)
{
    static char names[8][CU_NAME_MAX] = { "zeta", "Alpha", "widescreen", "_hidden", "Beta", "gamma", "cheats", "Delta" };
    int out[8], n;
    char pk[CU_NAME_MAX], md[40], hx[33];
    // the cycle: listed (no "-") in the file's order, then the unlisted A..Z; kind folders and "_" names never
    n = PkCycleOrder(names, 8, "gamma\r\n-Beta\r\nzeta\r\nnope\r\n", out, 31);
    CHECK(n == 4 && out[0] == 5 && out[1] == 0 && out[2] == 1 && out[3] == 7, "cycle with load_order: %d: %d %d %d %d", n, out[0], out[1], out[2], out[3]);
    n = PkCycleOrder(names, 8, NULL, out, 31);
    CHECK(n == 5 && out[0] == 1 && out[1] == 4 && out[2] == 7 && out[3] == 5 && out[4] == 0, "cycle A..Z without load_order: %d", n);
    n = PkCycleOrder(names, 8, "-zeta\n-Alpha\n-Beta\n-gamma\n-Delta\n", out, 31);
    CHECK(n == 0, "every pack hidden: none offered (%d)", n);
    n = PkCycleOrder(names, 8, "\xEF\xBB\xBF" "Delta\n", out, 2);
    CHECK(n == 2 && out[0] == 7 && out[1] == 1, "max 2: Delta then Alpha (%d)", n);
    // v3.75 A2-08: the Packs row with no pack offered changes nothing (-1); else 0 = Off, 1 .. n = the packs, Left wraps to the last
    CHECK(PkStepIndex(0, 0, 0) == -1 && PkStepIndex(0, 0, 2) == -1, "no pack offered: Left / Right change nothing");
    CHECK(PkStepIndex(3, 0, 2) == 1 && PkStepIndex(3, 3, 2) == 0 && PkStepIndex(3, 0, 0) == 3 && PkStepIndex(3, 2, 0) == 1, "the cycle of 3 packs");
    // the settings at a start / a switch (A1)
    CHECK(PkSyncAction(0, "", "", "", "") == PK_SYNC_NONE, "no undo, Off: nothing");
    CHECK(PkSyncAction(0, "", "", "Alpha", "") == PK_SYNC_NONE, "no undo, a pack without settings.ini: nothing");
    CHECK(PkSyncAction(0, "", "", "Alpha", "abc") == PK_SYNC_APPLY, "no undo, a pack with settings: apply");
    CHECK(PkSyncAction(1, "Alpha", "abc", "alpha", "ABC") == PK_SYNC_NONE, "the same pack and file: nothing (case ignored)");
    CHECK(PkSyncAction(1, "Alpha", "abc", "Alpha", "abd") == (PK_SYNC_UNDO | PK_SYNC_APPLY), "the file edited: undo, apply");
    CHECK(PkSyncAction(1, "Alpha", "abc", "Beta", "fff") == (PK_SYNC_UNDO | PK_SYNC_APPLY), "another pack: undo, apply");
    CHECK(PkSyncAction(1, "Alpha", "abc", "Beta", "") == PK_SYNC_UNDO, "another pack without settings: undo only");
    CHECK(PkSyncAction(1, "Alpha", "abc", "", "") == PK_SYNC_UNDO, "Off: undo only");
    CHECK(PkSyncAction(1, "", "", "", "") == PK_SYNC_NONE, "an old preset's undo (no Pack=), Off: left alone");
    CHECK(PkSyncAction(1, "", "", "Beta", "fff") == PK_SYNC_APPLY, "an old preset's undo, a pack: apply (its undo replaced)");
    // the record lines
    CHECK(PkUndoRecord("; x\r\n[PresetUndo]\r\nPreset=Alpha\r\nPack = Alpha \r\nMd5=0123abcd\r\n[Gameplay]\r\nPack=no\r\n", pk, sizeof pk, md, sizeof md) == 1 &&
          !strcmp(pk, "Alpha") && !strcmp(md, "0123abcd"), "record: %s / %s", pk, md);
    CHECK(PkUndoRecord("[PresetUndo]\nPreset=My preset 1\n[Gameplay]\nPack=x\n", pk, sizeof pk, md, sizeof md) == 0 && !pk[0] && !md[0], "an old preset's undo: no record");
    CHECK(PkUndoRecord(NULL, pk, sizeof pk, md, sizeof md) == 0, "no text");
    // md5 (RFC 1321's test suite)
    PkMd5Hex((const unsigned char *)"", 0, hx);
    CHECK(!strcmp(hx, "d41d8cd98f00b204e9800998ecf8427e"), "md5 empty: %s", hx);
    PkMd5Hex((const unsigned char *)"abc", 3, hx);
    CHECK(!strcmp(hx, "900150983cd24fb0d6963f7d28e17f72"), "md5 abc: %s", hx);
    PkMd5Hex((const unsigned char *)"abcdefghijklmnopqrstuvwxyz", 26, hx);
    CHECK(!strcmp(hx, "c3fcd3d76192e4007dfb496cca67e13b"), "md5 a..z: %s", hx);
    PkMd5Hex((const unsigned char *)"12345678901234567890123456789012345678901234567890123456789012345678901234567890", 80, hx);
    CHECK(!strcmp(hx, "57edf4a22be3c955ac49da2e2107b67a"), "md5 80 digits: %s", hx);
    PkMd5Hex((const unsigned char *)"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789", 62, hx);
    CHECK(!strcmp(hx, "d174ab98d277d9f5a5611c2c9f419d9f"), "md5 62: %s", hx);
}

// ---------------------------------------------------------------- v3.117.0 PACKS: several mods at once
static char g_l[CU_PACKS_MAX][CU_NAME_MAX];
static const char *Joined(int n) { static char s[4096]; PkListJoin(g_l, n, s, sizeof s); return s; }
#define LIST(value, want) CHECK((n = PkListParse(value, g_l, CU_PACKS_MAX), !strcmp(Joined(n), want)), "list '%s': '%s'", value ? value : "NULL", Joined(n))
#define CHOICE(packs, pack, why, want) CHECK((n = PkListChoice(packs, pack, g_l, CU_PACKS_MAX, &how), how == why && !strcmp(Joined(n), want)), "choice '%s' / '%s': %d '%s'", packs ? packs : "-", pack ? pack : "-", how, Joined(n))
static void TestList(void)
{
    char big[8192], off[CU_NAME_MAX], cut[12];
    const char *f[5] = { "Alpha", NULL, "Beta", "gamma", "Delta" };
    static char ask[4][CU_NAME_MAX] = { "GAMMA", "Gone", "alpha", "_hidden" };
    static char lA[2][CU_NAME_MAX] = { "a", "b" }, lB[3][CU_NAME_MAX] = { "A", "B", "c" }, lC[2][CU_NAME_MAX] = { "b", "a" };
    unsigned char gone[4];
    int n, how, i, ord[5];
    CHECK(CU_PACKS_MAX == 31, "31 mods");
    LIST("My Edit 1|Blue Memos|HD Fonts", "My Edit 1|Blue Memos|HD Fonts");
    LIST(" \t A b \t|| | B|", "A b|B");
    LIST("One|two|ONE|Two|three|one", "One|two|three");
    LIST("a/b|..|.|c\\d|e:f|g*|h?|\"i\"|<j>|good", "good");
    LIST("", ""); LIST(NULL, ""); LIST("|||", "");
    LIST("\xD0\x98\xD0\xB2|x", "\xD0\x98\xD0\xB2|x");
    memset(big, 'n', 64), strcpy(big + 64, "|ok"); LIST(big, big);  // 64 bytes: the longest name
    memset(big, 'n', 65), strcpy(big + 65, "|ok"); LIST(big, "ok");  // never a cut name
    for (big[0] = 0, i = 0; i < 40; ++i) sprintf_s(big + strlen(big), sizeof big - strlen(big), "%s%064d", i ? "|" : "", i);
    n = PkListParse(big, g_l, CU_PACKS_MAX);
    CHECK(n == 31 && atoi(g_l[30]) == 30 && strlen(Joined(31)) == 31 * 64 + 30 && !strncmp(big, Joined(31), 31 * 64 + 30), "31 of 40 long names, and back: %d", n);
    PkListParse("abc|def|ghi", g_l, 31); PkListJoin(g_l, 3, cut, 8); CHECK(!strcmp(cut, "abc|def"), "just fits: '%s'", cut);
    PkListJoin(g_l, 3, cut, 7); CHECK(!strcmp(cut, "abc"), "a name that does not fit is left out whole: '%s'", cut);
    // which key counts
    CHOICE(NULL, NULL, PK_LIST_NONE, "");
    CHOICE(NULL, "Beta", PK_LIST_PACK, "Beta");
    CHOICE(NULL, "", PK_LIST_PACK, "");
    CHOICE(NULL, "a|b", PK_LIST_PACK, "");
    CHOICE("A|B|C", "a", PK_LIST_PACKS, "A|B|C");
    CHOICE(" A |B", "A", PK_LIST_PACKS, "A|B");
    CHOICE("A|B", NULL, PK_LIST_PACKS, "A|B");
    CHOICE("", "", PK_LIST_PACKS, "");
    CHOICE("", NULL, PK_LIST_PACKS, "");
    CHOICE("A|B", "C", PK_LIST_OLDER, "C");
    CHOICE("A|B", "B", PK_LIST_OLDER, "B");
    CHOICE("A|B", "", PK_LIST_OLDER, "");
    CHOICE("", "C", PK_LIST_OLDER, "C");
    CHOICE("Ab|B", "A", PK_LIST_OLDER, "A");
    CHOICE("a/b|B", "a/b", PK_LIST_PACKS, "B");  // a first name that cannot be one is the first all the same: the others work
    // where the folders are
    n = PkListPlace(ask, 4, f, 5, ord, gone);
    CHECK(n == 2 && ord[0] == 3 && ord[1] == 0 && !gone[0] && gone[1] && !gone[2] && gone[3], "the list's own order, the others passed over (%d)", n);
    // the same list
    CHECK(PkListSame(lA, 2, lB, 2) && !PkListSame(lA, 2, lB, 3) && !PkListSame(lA, 2, lC, 2) && PkListSame(lA, 0, lB, 0), "the same mods in the same order");
    // to the front (a save in the editor)
    n = PkListFront(g_l, PkListParse("a|b|c", g_l, 31), "C", off); CHECK(!strcmp(Joined(n), "C|a|b") && !off[0], "one of the list: '%s'", Joined(n));
    n = PkListFront(g_l, n, "new", off); CHECK(!strcmp(Joined(n), "new|C|a|b") && !off[0], "a new one: '%s'", Joined(n));
    n = PkListDrop(g_l, PkListParse("a|b|c", g_l, 31), "B"); CHECK(!strcmp(Joined(n), "a|c"), "one out: '%s'", Joined(n));
    n = PkListDrop(g_l, n, "C"), n = PkListDrop(g_l, n, "not there"); CHECK(!strcmp(Joined(n), "a") && !PkListDrop(g_l, n, "a"), "the last one out: '%s'", Joined(n));
    n = PkListFront(g_l, 0, "x", off); CHECK(n == 1 && !strcmp(g_l[0], "x"), "into an empty list");
    n = PkListFront(g_l, PkListParse(big, g_l, 31), "x", off); CHECK(n == 31 && !strcmp(g_l[0], "x") && atoi(g_l[30]) == 29 && atoi(off) == 30, "a 32nd falls off the end: %s", off);
    // the row: Off, the list, the single mods
    CHECK(PkRowAt(1, 3, -1) == 1 && PkRowAt(1, 1, 0) == 2 && PkRowAt(0, 1, 0) == 1 && PkRowAt(1, 0, -1) == 0 && PkRowAt(1, 1, -1) == 0, "where the row stands");
}

int main(void)
{
    TestIni();
    TestState();
    TestFlip();
    TestKeys();
    TestCounts();
    TestLine();
    TestWords();
    TestPacks374();  // v3.74 PACKS374
    TestList();  // v3.117.0 PACKS
    printf("packs_sim_test: %d checks, %d failed\n", g_checks, g_fails);
    return g_fails ? 1 : 0;
}
