// v3.68 B CU368: native test of src\custom_sim.h, the user content layer's pure rules (custom.inc, wideart.inc,
// texpack.inc, font.inc): the packs' order (load_order.txt, "-Name", "_", the kind names, A..Z, the cap), the file
// names (key, free text, stock names, other extensions), the lookup order of one key's files (layers, A..Z, conflicts),
// the re-read's signature, pack.txt, the Wide Art geometry (1x / 2x, refusals), the three modes (locked / fill / own
// centre) with the fill paste and the 4:3 crop, the 2x texture's u / v (the header width trick of WartSpriteDraw and
// WartFlushArt), the R8G8B8A8 swap, the limits (MaxMB, the clamp), the dump's template and names.
// build: test\build_custom_test.cmd (x86 /O2 /W3 as build.cmd).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/wideart_sim.h"
// v3.68 FIX2 (CU368-CAP-001): the live set's allocator, made to fail on demand
static int g_failAlloc;
static void *TestRealloc(void *p, size_t n) { return g_failAlloc ? NULL : realloc(p, n); }
#define CU_REALLOC TestRealloc
#include "../src/custom_sim.h"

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

// ---------------------------------------------------------------- packs
static void TestKinds(void)
{
    CHECK(CuKindOf("widescreen") == CU_KIND_WIDE, "widescreen");
    CHECK(CuKindOf("TEXTURES") == CU_KIND_TEX, "textures, case ignored");
    CHECK(CuKindOf("Fonts") == CU_KIND_FONT, "fonts");
    CHECK(CuKindOf("presets") == CU_KIND_PRESETS && CuKindOf("preview") == CU_KIND_PREVIEW && CuKindOf("Cheats") == CU_KIND_CHEATS /* v3.69 P5 */ && CuKindOf("Spots") == CU_KIND_SPOTS /* v4.1.0 */, "reserved later kinds");
    CHECK(CuKindOf("Perfect End Strange Memos") == CU_KIND_NONE, "a pack");
    CHECK(CuKindOf("widescreen2") == CU_KIND_NONE, "not a kind");
    CHECK(CuStrICmp("abc", "ABC") == 0 && CuStrICmp("abc", "abd") < 0 && CuStrICmp("b", "A") > 0, "stricmp");
}

static void TestLoadOrder(void)
{
    CuOrder o;
    int bad;
    char big[CU_NAME_MAX + 20];
    char text[8192];
    int i;
    bad = CuOrderParse("\xEF\xBB\xBF# notes\r\n  HD Memos  \r\n\r\nPerfect End Strange Memos\n-Old Experiments\n - Spaced Off \nhd memos\n", &o);
    CHECK(bad == 0 && o.n == 4, "4 lines (BOM, note, blank, duplicate skipped): n %d bad %d", o.n, bad);
    CHECK(!strcmp(o.name[0], "HD Memos") && !o.off[0], "trimmed first: '%s'", o.name[0]);
    CHECK(!strcmp(o.name[1], "Perfect End Strange Memos") && !o.off[1], "second");
    CHECK(!strcmp(o.name[2], "Old Experiments") && o.off[2], "-Name = off");
    CHECK(!strcmp(o.name[3], "Spaced Off") && o.off[3], "- Name with blanks = off: '%s'", o.name[3]);
    memset(big, 'x', sizeof big - 1);
    big[sizeof big - 1] = 0;
    bad = CuOrderParse(big, &o);
    CHECK(bad == 1 && o.n == 0, "a name too long refused");
    text[0] = 0;
    for (i = 0; i < CU_ORDER_MAX + 5; ++i) sprintf_s(text + strlen(text), sizeof text - strlen(text), "p%d\n", i);
    bad = CuOrderParse(text, &o);
    CHECK(o.n == CU_ORDER_MAX && bad == 5, "past CU_ORDER_MAX: n %d bad %d", o.n, bad);
    bad = CuOrderParse(NULL, &o);
    CHECK(bad == 0 && o.n == 0, "no file");
    bad = CuOrderParse("-\n#x\n", &o);
    CHECK(o.n == 0, "a bare '-' line skipped");
}

static void TestPacks(void)
{
    char names[8][CU_NAME_MAX] = { "zeta", "_Old Experiments", "HD Memos", "widescreen", "Perfect End Strange Memos", "alpha",
                                   "Off Pack", "Beta" };
    int out[8], why[8], n;
    CuOrder o;
    // no load_order.txt: A..Z, "_" off, kind names are not packs
    n = CuOrderPacks(names, 8, NULL, out, 8, why);
    CHECK(n == 6, "6 packs: %d", n);
    CHECK(n == 6 && !strcmp(names[out[0]], "alpha") && !strcmp(names[out[1]], "Beta") && !strcmp(names[out[2]], "HD Memos") &&
              !strcmp(names[out[3]], "Off Pack") && !strcmp(names[out[4]], "Perfect End Strange Memos") && !strcmp(names[out[5]], "zeta"),
          "A..Z, case ignored");
    CHECK(why[1] == CU_PACK_UNDERSCORE && why[3] == CU_PACK_KIND && why[0] == CU_PACK_USED, "why: _ / kind / used");
    // load_order.txt: listed first in its order, "-Name" off, an unknown name ignored, the rest A..Z
    CuOrderParse("Perfect End Strange Memos\nnot here\nzeta\n-Off Pack\n_Old Experiments\n", &o);
    n = CuOrderPacks(names, 8, &o, out, 8, why);
    CHECK(n == 5, "5 packs: %d", n);
    CHECK(n == 5 && !strcmp(names[out[0]], "Perfect End Strange Memos") && !strcmp(names[out[1]], "zeta") &&
              !strcmp(names[out[2]], "alpha") && !strcmp(names[out[3]], "Beta") && !strcmp(names[out[4]], "HD Memos"),
          "listed first, then A..Z: %s %s %s", names[out[0]], names[out[1]], names[out[2]]);
    CHECK(why[6] == CU_PACK_OFF, "-Off Pack is off");
    CHECK(why[1] == CU_PACK_UNDERSCORE, "a listed _ folder stays off");
    CHECK(why[4] == CU_PACK_USED && why[0] == CU_PACK_USED, "placed ones are USED");
    // the cap
    n = CuOrderPacks(names, 8, &o, out, 3, why);
    CHECK(n == 3 && why[7] == CU_PACK_TOOMANY && why[2] == CU_PACK_TOOMANY, "cap 3: n %d", n);
    CHECK(!strcmp(names[out[0]], "Perfect End Strange Memos") && !strcmp(names[out[2]], "alpha"), "cap keeps the top");
}

static void TestPackTxt(void)
{
    CuPackInfo p;
    CuPackTxtParse("\xEF\xBB\xBF# a pack\nName = Perfect End Strange Memos\nauthor: PES\nVERSION=1.0\nurl=https://example.org/x\n"
                   "description=Hand-painted memo sides\tfor GOG v7 English\nunknown=1\n", &p);
    CHECK(!strcmp(p.name, "Perfect End Strange Memos"), "name '%s'", p.name);
    CHECK(!strcmp(p.author, "PES") && !strcmp(p.version, "1.0"), "author / version");
    CHECK(!strcmp(p.url, "https://example.org/x"), "url");
    CHECK(!strcmp(p.desc, "Hand-painted memo sides for GOG v7 English"), "tab cleaned: '%s'", p.desc);
    CuPackTxtParse("version=0123456789012345678901234567890\n", &p);
    CHECK(strlen(p.version) == sizeof p.version - 1, "cut to its field");
    CuPackTxtParse(NULL, &p);
    CHECK(!p.name[0], "no file");
}

// ---------------------------------------------------------------- names and keys
static void TestNames(void)
{
    TpKey k;
    char stem[64];
    char names[3][24] = { "shiromemo", "barmem", "" };
    TpKey keys[3] = { 0x5b12cc95feadefc9ULL, 0x446280f9c1ab8428ULL, 0x1ULL };
    CHECK(CuKeyOfName("5b12cc95feadefc9.dds", ".dds", &k, stem, sizeof stem) == 1 && k == 0x5b12cc95feadefc9ULL, "key name");
    CHECK(CuKeyOfName("5B12CC95FEADEFC9 - shiromemo v2.DDS", ".dds", &k, stem, sizeof stem) == 1 && k == 0x5b12cc95feadefc9ULL,
          "key + free text, case ignored");
    CHECK(CuKeyOfName("5b12cc95feadefc9my memo.dds", ".dds", &k, stem, sizeof stem) == 1, "free text right after the key");
    CHECK(CuKeyOfName("5b12cc95feadefc9a.dds", ".dds", &k, stem, sizeof stem) == 0 && !strcmp(stem, "5b12cc95feadefc9a"),
          "17 hex digits: not a key name");
    CHECK(CuKeyOfName("shiromemo.dds", ".dds", &k, stem, sizeof stem) == 0 && !strcmp(stem, "shiromemo"), "stock name stem");
    CHECK(CuNameKey(names, keys, 3, "ShiroMemo", &k) == 1 && k == 0x5b12cc95feadefc9ULL, "stock name -> key");
    CHECK(CuNameKey(names, keys, 3, "nothere", &k) == 0, "unknown name");
    CHECK(CuNameKey(names, keys, 3, "", &k) == 0, "an empty name never matches");
    CHECK(CuKeyOfName("shiromemo.png", ".dds", &k, stem, sizeof stem) == -1, "other extension");
    CHECK(CuKeyOfName(".dds", ".dds", &k, stem, sizeof stem) == -1, "only the extension");
    CHECK(CuKeyOfName("5b12cc95.dds", ".dds", &k, stem, sizeof stem) == 0, "short hex: a name");
    CHECK(CuKeyOfName("EBGaramond.sh4font", ".sh4font", &k, stem, sizeof stem) == 0 && !strcmp(stem, "EBGaramond"), "font stem");
}

// ---------------------------------------------------------------- the lookup order of one key's files
static void TestResolve(void)
{
    // key A in: loose (layer 0) "b", pack 1 "a", pack 2; key B in pack 2 twice (two files in one folder); key C only in pack 1
    CuEnt e[7] = { { 0xB, 2, 5, 0 }, { 0xA, 1, 0, 1 }, { 0xA, 0, 3, 2 }, { 0xC, 1, 1, 3 }, { 0xB, 2, 1, 4 }, { 0xA, 2, 0, 5 },
                   { 0xD, 0, 0, 6 } };
    int i, count, same, layers, runs = 0;
    CuResolveSort(e, 7);
    for (i = 1; i < 7; ++i) CHECK(CuEntCmp(&e[i - 1], &e[i]) <= 0, "sorted at %d", i);
    i = CuFind(e, 7, 0xA);
    CHECK(i == 0 && e[0].layer == 0 && e[0].file == 2, "A: the loose file first");
    CHECK(e[1].layer == 1 && e[2].layer == 2, "A: then pack 1, pack 2");
    CHECK(CuRunInfo(e, 7, 0, &count, &same, &layers) == 3 && count == 3 && !same && layers == 3, "A run: 3 files, 3 layers");
    i = CuFind(e, 7, 0xB);
    CHECK(i == 3 && e[3].file == 4 && e[4].file == 0, "B: A..Z inside the layer (rank 1 before 5)");
    CuRunInfo(e, 7, i, &count, &same, &layers);
    CHECK(count == 2 && same && layers == 1, "B: two in one folder, no conflict");
    CHECK(CuFind(e, 7, 0xC) == 5 && CuFind(e, 7, 0xD) == 6 && CuFind(e, 7, 0xE) == -1 && CuFind(e, 0, 0xA) == -1, "find");
    for (i = 0; i < 7; i = CuRunInfo(e, 7, i, &count, &same, &layers)) ++runs;
    CHECK(runs == 4, "4 keys: %d", runs);
    {   // many entries (shell sort, binary search)
        CuEnt *m = (CuEnt *)malloc(5000 * sizeof *m);
        int ok = 1;
        for (i = 0; i < 5000; ++i) m[i].key = (TpKey)((i * 7919) % 2500), m[i].layer = i % 3, m[i].rank = i, m[i].file = i;
        CuResolveSort(m, 5000);
        for (i = 1; i < 5000; ++i) ok &= CuEntCmp(&m[i - 1], &m[i]) <= 0;
        CHECK(ok, "5000 sorted");
        CHECK(CuFind(m, 5000, 1234) >= 0 && m[CuFind(m, 5000, 1234)].key == 1234 && (CuFind(m, 5000, 1234) == 0 ||
              m[CuFind(m, 5000, 1234) - 1].key != 1234), "first of its run");
        free(m);
    }
}

// The re-read: a key's signature changes when its files do, not when another key's do
static void TestReread(void)
{
    CuEnt a[3] = { { 0xA, 0, 0, 0 }, { 0xA, 1, 0, 1 }, { 0xB, 0, 1, 2 } };
    CuEnt b[3];
    unsigned fs[3], fs2[3], sA, sB;
    fs[0] = CuFileSig("C:\\g\\SH4Refined\\custom\\widescreen\\shiromemo.dds", 2797696, 100, 1);
    fs[1] = CuFileSig("C:\\g\\SH4Refined\\custom\\Pack\\widescreen\\5b12cc95feadefc9.dds", 2797696, 50, 1);
    fs[2] = CuFileSig("C:\\g\\SH4Refined\\custom\\widescreen\\barmem.dds", 2797696, 70, 1);
    CuResolveSort(a, 3);
    sA = CuKeySig(a, 3, 0xA, fs);
    sB = CuKeySig(a, 3, 0xB, fs);
    CHECK(CuKeySig(a, 3, 0xA, fs) == sA, "stable");
    CHECK(CuKeySig(a, 3, 0xC, fs) == CU_SIG_BASE, "no files: the base");
    memcpy(fs2, fs, sizeof fs);
    fs2[0] = CuFileSig("C:\\g\\SH4Refined\\custom\\widescreen\\shiromemo.dds", 2797696, 101, 1);  // saved again
    CHECK(CuKeySig(a, 3, 0xA, fs2) != sA && CuKeySig(a, 3, 0xB, fs2) == sB, "an edit changes only its key");
    CHECK(CuFileSig("C:\\G\\sh4refined\\CUSTOM\\widescreen\\shiromemo.dds", 2797696, 100, 1) == fs[0], "path case ignored");
    CHECK(CuFileSig("C:\\g\\SH4Refined\\custom\\widescreen\\shiromemo.dds", 2797697, 100, 1) != fs[0], "size counts");
    memcpy(b, a, sizeof a);
    b[0].layer = 2;  // the loose file moved into a pack below
    CuResolveSort(b, 3);
    CHECK(CuKeySig(b, 3, 0xA, fs) != sA, "a move to another layer changes it");
    CHECK(CuKeySig(a, 2, 0xA, fs) != CuKeySig(a, 1, 0xA, fs), "a file removed changes it");
    {   // v3.68 FIX1 (CU368-003): the whole run counts (was the first 8): a change to a key's 10th file changes its signature
        CuEnt r[12];
        unsigned f12[12], s0;
        int i;
        for (i = 0; i < 12; ++i) r[i].key = 0xD, r[i].layer = i / 4, r[i].rank = i, r[i].file = i, f12[i] = 1000u + (unsigned)i;
        CuResolveSort(r, 12);
        s0 = CuKeySig(r, 12, 0xD, f12);
        f12[9] = 77;
        CHECK(CuKeySig(r, 12, 0xD, f12) != s0, "FIX1: the 10th file of a key is in its signature");
        CHECK(CuKeySig(r, 9, 0xD, f12) != CuKeySig(r, 10, 0xD, f12), "FIX1: a 10th file added changes it");
    }
}

// ---------------------------------------------------------------- Wide Art: geometry, modes
static unsigned char *Pic(unsigned w, unsigned h, unsigned seed)  // BGRA, opaque, a pattern
{
    unsigned char *p = (unsigned char *)malloc((size_t)w * h * 4);
    unsigned i;
    for (i = 0; i < w * h; ++i) {
        p[i * 4] = (unsigned char)(i * 7 + seed), p[i * 4 + 1] = (unsigned char)(i * 13 + seed * 3), p[i * 4 + 2] = (unsigned char)(i >> 4);
        p[i * 4 + 3] = 255;
    }
    return p;
}

static void TestGeom(void)
{
    CuGeom g;
    char why[160];
    CHECK(!CuGeomOf(1366, 512, 512, 512, &g, why, sizeof why) && g.scale == 1 && g.artW == 1366 && g.x0 == 427, "1x stock shape");
    CHECK(!CuGeomOf(2732, 1024, 512, 512, &g, why, sizeof why) && g.scale == 2 && g.artW == 1366 && g.x0 == 427 && g.w == 2732,
          "2x: art 1366, x0 427");
    CHECK(!CuGeomOf(683, 512, 512, 512, &g, why, sizeof why) && g.x0 == 85, "16:9 only (683): x0 85");
    CHECK(!CuGeomOf(921, 512, 512, 512, &g, why, sizeof why) && g.x0 == 204, "odd side: floor");
    CHECK(CuGeomOf(1366, 448, 512, 512, &g, why, sizeof why) && strstr(why, "must be 512"), "448 rows refused: %s", why);
    CHECK(CuGeomOf(1366, 2048, 512, 512, &g, why, sizeof why) != NULL, "4x refused");
    CHECK(CuGeomOf(2733, 1024, 512, 512, &g, why, sizeof why) != NULL, "odd width at 2x refused");
    CHECK(CuGeomOf(512, 512, 512, 512, &g, why, sizeof why) && strstr(why, "textures\\"), "as wide as the original: textures\\");
    CHECK(CuGeomOf(1024, 1024, 512, 512, &g, why, sizeof why) != NULL, "a 2x 4:3 picture: not wide art");
    CHECK(CuGeomOf(5000, 512, 512, 512, &g, why, sizeof why) && strstr(why, "wider than"), "over 4096");
    CHECK(CuGeomOf(1366, 512, 0, 0, &g, why, sizeof why) != NULL, "unknown original");
}

static void TestModes(void)
{
    const unsigned ow = 16, oh = 8, aw = 40;  // a small original and art (x0 = 12)
    CuGeom g, g2;
    char why[160];
    unsigned char *orig = Pic(ow, oh, 1), *art = Pic(aw, oh, 9), *art2 = Pic(aw * 2, oh * 2, 5), *crop;
    unsigned y, x, ok;
    CHECK(!CuGeomOf(aw, oh, ow, oh, &g, why, sizeof why) && g.x0 == 12, "small geometry");
    // locked: the centre is the original
    for (y = 0; y < oh; ++y) memcpy(art + ((size_t)y * aw + 12) * 4, orig + (size_t)y * ow * 4, ow * 4);
    CHECK(CuWideMode(art, aw * 4, &g, orig, ow, oh) == CU_MODE_LOCKED, "locked");
    CHECK(CuWideMode(art, aw * 4, &g, NULL, ow, oh) == CU_MODE_OWN, "unknown original: not locked");
    // own centre: one texel differs
    art[(3 * aw + 20) * 4 + 1] ^= 1;
    CHECK(CuWideMode(art, aw * 4, &g, orig, ow, oh) == CU_MODE_OWN, "own centre (one texel)");
    // fill: the centre's alpha 0 everywhere; then the original pasted in
    for (y = 0; y < oh; ++y)
        for (x = 12; x < 12 + ow; ++x) art[((size_t)y * aw + x) * 4 + 3] = 0, art[((size_t)y * aw + x) * 4] = 0x55;
    CHECK(CuWideMode(art, aw * 4, &g, orig, ow, oh) == CU_MODE_FILL, "fill");
    CuFillCentre(art, aw * 4, &g, orig, ow, oh);
    for (ok = 1, y = 0; y < oh; ++y) ok &= !memcmp(art + ((size_t)y * aw + 12) * 4, orig + (size_t)y * ow * 4, ow * 4);
    CHECK(ok, "fill pasted the original byte for byte");
    CHECK(CuWideMode(art, aw * 4, &g, orig, ow, oh) == CU_MODE_LOCKED, "after the paste it is the original");
    // one opaque texel in the centre: not fill
    art[((size_t)2 * aw + 13) * 4 + 3] = 0;
    for (y = 0; y < oh; ++y)
        for (x = 12; x < 12 + ow; ++x) art[((size_t)y * aw + x) * 4 + 3] = (y == 7 && x == 27) ? 1 : 0;
    CHECK(CuWideMode(art, aw * 4, &g, orig, ow, oh) == CU_MODE_OWN, "alpha 1 somewhere: own centre");
    // a pitch wider than the row
    {
        unsigned char *pit = (unsigned char *)calloc((size_t)(aw * 4 + 32) * oh, 1);
        for (y = 0; y < oh; ++y) memcpy(pit + (size_t)y * (aw * 4 + 32) + 12 * 4, orig + (size_t)y * ow * 4, ow * 4);
        CHECK(CuWideMode(pit, aw * 4 + 32, &g, orig, ow, oh) == CU_MODE_LOCKED, "pitch respected");
        free(pit);
    }
    // 2x: fill (nearest 2x of the original), own; never locked
    CHECK(!CuGeomOf(aw * 2, oh * 2, ow, oh, &g2, why, sizeof why) && g2.scale == 2 && g2.x0 == 12, "2x small");
    for (y = 0; y < oh * 2; ++y)
        for (x = 24; x < 24 + ow * 2; ++x) art2[((size_t)y * aw * 2 + x) * 4 + 3] = 0;
    CHECK(CuWideMode(art2, aw * 8, &g2, orig, ow, oh) == CU_MODE_FILL, "2x fill");
    CuFillCentre(art2, aw * 8, &g2, orig, ow, oh);
    for (ok = 1, y = 0; y < oh * 2; ++y)
        for (x = 0; x < ow * 2; ++x) ok &= !memcmp(art2 + ((size_t)y * aw * 2 + 24 + x) * 4, orig + ((size_t)(y / 2) * ow + x / 2) * 4, 4);
    CHECK(ok, "2x fill: each texel 2 x 2");
    CHECK(CuWideMode(art2, aw * 8, &g2, orig, ow, oh) == CU_MODE_OWN, "2x with the original: own centre (no locked at 2x)");
    // the 4:3 crop of an own centre (2x: 32 x 16)
    crop = (unsigned char *)malloc((size_t)ow * 2 * oh * 2 * 4);
    CuCropCentre(crop, art2, aw * 8, &g2, ow);
    for (ok = 1, y = 0; y < oh * 2; ++y) ok &= !memcmp(crop + (size_t)y * ow * 2 * 4, art2 + ((size_t)y * aw * 2 + 24) * 4, ow * 2 * 4);
    CHECK(ok, "crop: the centre columns, every row");
    free(crop), free(orig), free(art), free(art2);
}

// The 2x texture through the game's own normalisation (WartSpriteDraw writes texW / scale into the header's width;
// WartFlushArt divides by texW / scale and texH / scale): every u lands on the same picture point as at 1x.
static void TestTwoX(void)
{
    const unsigned art = 1366, w1 = WartPow2(art), w2 = WartPow2(art * 2), h1 = 512, h2 = 1024;
    float u;
    CHECK(w1 == 2048 && w2 == 4096 && w2 / 2 == w1, "texW: 2048 / 4096 (logical 2048)");
    for (u = 0.0f; u <= 1366.0f; u += 97.5f) {
        const float n1 = u / (float)w1, n2 = (u * 2.0f) / (float)w2;  // the point in texture space, 1x and 2x
        CHECK(n1 - n2 < 1e-6f && n2 - n1 < 1e-6f, "u %.1f: %f vs %f", u, n1, n2);
        CHECK(WartBatchU(u, 512.0f, w2 / 2) == WartBatchU(u, 512.0f, w1), "batch u with texW / 2");
    }
    CHECK(WartBatchV(448.0f, 512.0f, h2 / 2) == WartBatchV(448.0f, 512.0f, h1), "batch v with texH / 2");
    CHECK(WartPow2(2732) == 4096 && CU_WIDE_W_MAX == 4096, "the widest 2x art (2048 logical) fits a 4096 texture");
}

// ---------------------------------------------------------------- editors
static void Hdr(unsigned char *d, unsigned w, unsigned h, unsigned r, unsigned g, unsigned b, unsigned a)
{
    unsigned v[32], i;
    memset(v, 0, sizeof v);
    v[0] = 0x20534444u, v[1] = 124, v[2] = 0x100F, v[3] = h, v[4] = w, v[5] = w * 4, v[7] = 1, v[19] = 32, v[20] = 0x41, v[22] = 32;
    v[23] = r, v[24] = g, v[25] = b, v[26] = a, v[27] = 0x1000;
    for (i = 0; i < 32; ++i) memcpy(d + i * 4, &v[i], 4);
}
static void TestSwizzle(void)
{
    unsigned char f[128 + 16], g[148 + 8];
    TpDds t;
    Hdr(f, 2, 2, 0xFF, 0xFF00, 0xFF0000, 0xFF000000u);  // R8G8B8A8 (legacy masks)
    f[128] = 1, f[129] = 2, f[130] = 3, f[131] = 4;
    CHECK(TpDdsParse(f, sizeof f, &t) != NULL, "RGBA not parsed as is");
    CHECK(CuDdsSwizzle(f, sizeof f) == 1, "swizzled");
    CHECK(TpDdsParse(f, sizeof f, &t) == NULL && t.fmt == TP_FMT_A8R8G8B8, "then B8G8R8A8");
    CHECK(f[128] == 3 && f[129] == 2 && f[130] == 1 && f[131] == 4, "R and B swapped");
    CHECK(CuDdsSwizzle(f, sizeof f) == 0, "a BGRA file is left");
    // DX10 R8G8B8A8_UNORM (28)
    memset(g, 0, sizeof g);
    Hdr(g, 1, 2, 0, 0, 0, 0);
    g[80] = 4, g[81] = g[82] = g[83] = 0;
    memcpy(g + 84, "DX10", 4);
    g[128] = 28, g[132] = 3, g[140] = 1;
    g[148] = 9, g[149] = 8, g[150] = 7, g[151] = 6;
    CHECK(CuDdsSwizzle(g, sizeof g) == 1 && g[128] == 87, "DX10 28 -> 87");
    CHECK(TpDdsParse(g, sizeof g, &t) == NULL && t.fmt == TP_FMT_A8R8G8B8 && g[148] == 7 && g[150] == 9, "DX10 swapped");
    CHECK(CuDdsSwizzle((unsigned char *)"not a dds file at all, just text............................................................................................................", 140) == 0, "not a DDS");
}

// ---------------------------------------------------------------- limits, dump
static void TestLimits(void)
{
    CHECK(CU_FILE_BYTES == 32u * 1024 * 1024 && CU_SCALE_MAX == 2 && CU_MAXMB_DEF == 256, "the design's limits");
    CHECK(CuBudgetOk(0, 16u << 20, 256), "16 MB fits");
    CHECK(CuBudgetOk(240ull << 20, 16u << 20, 256) && !CuBudgetOk(241ull << 20, 16u << 20, 256), "the edge");
    CHECK(!CuBudgetOk(0, 300ull << 20, 256), "one file over all");
    CHECK(CuBudgetOk(0, 16u << 20, 0) && !CuBudgetOk(250ull << 20, 16u << 20, 0), "0 = the default");
    CHECK(CuMaxMBClamp(1) == 16 && CuMaxMBClamp(5000) == 1024 && CuMaxMBClamp(256) == 256, "clamp");
    CHECK(CU_LAYER_MAX == 32, "layers (v3.68 FIX1: no cap on one key's fallbacks)");
}

// ---------------------------------------------------------------- v3.68 FIX1: the live bank textures, the refusal bits
static void *g_alive[64];
static int g_aliveN;
static int FakeAlive(const CuLiveTex *t)
{
    int i;
    for (i = 0; i < g_aliveN; ++i)
        if (g_alive[i] == t->tex) return 1;
    return 0;
}
static void TestLive(void)
{
    CuLiveSet s;
    CuLiveTex t;
    unsigned long long gone = 0;
    int i;
    memset(&s, 0, sizeof s);
    memset(&t, 0, sizeof t);
    for (i = 0; i < 100; ++i) {  // more than the first block (64): the set grows
        t.tex = (void *)(size_t)(0x1000 + i * 16), t.bytes = 1000;
        CHECK(CuLiveAdd(&s, &t, &gone) && !gone, "add %d", i);
    }
    CHECK(s.n == 100 && s.bytes == 100000, "100 tracked: %d, %llu", s.n, s.bytes);
    t.tex = (void *)0x1000, t.bytes = 500;  // a new texture at a tracked address: the old one was released
    CHECK(CuLiveAdd(&s, &t, &gone) && gone == 1000 && s.n == 100 && s.bytes == 99500, "same address: replaced (%llu)", gone);
    CHECK(CuLiveForget(&s, (void *)0x1010) == 1000 && s.n == 99 && CuLiveForget(&s, (void *)0x1010) == 0, "forget once");
    CHECK(CuLiveForget(&s, NULL) == 0 && CuLiveSweep(&s, NULL) == 0 && s.n == 99, "NULL: nothing");
    g_aliveN = 0;
    g_alive[g_aliveN++] = (void *)0x1000;
    g_alive[g_aliveN++] = (void *)(size_t)(0x1000 + 50 * 16);
    CHECK(CuLiveSweep(&s, FakeAlive) == 98500 - 1500 && s.n == 2 && s.bytes == 1500, "sweep keeps the alive ones: %d %llu",
          s.n, s.bytes);
    t.tex = NULL;
    CHECK(!CuLiveAdd(&s, &t, &gone) && s.n == 2, "no texture: not tracked");
    CuLiveFree(&s);
    {  // CU368-CAP-001: an allocation failure while the set is full: no room, nothing changed; it grows again afterwards
        CuLiveSet f;
        unsigned long long g2;
        int i2;
        memset(&f, 0, sizeof f);
        for (i2 = 0; i2 < 64; ++i2) {
            CuLiveTex u = { (void *)(size_t)(0x4000 + i2 * 16), NULL, 0, 1, 1, 10 };
            CHECK(CuLiveAdd(&f, &u, &g2), "FIX2 CAP: add %d", i2);
        }
        g_failAlloc = 1;
        {
            CuLiveTex u = { (void *)0x9990, NULL, 0, 1, 1, 10 };
            CHECK(!CuLiveRoom(&f) && !CuLiveAdd(&f, &u, &g2) && f.n == 64 && f.cap == 64 && f.bytes == 640,
                  "FIX2 CAP: full + allocation failure: no room, the set unchanged (%d, %llu)", f.n, f.bytes);
            g_failAlloc = 0;
            CHECK(CuLiveRoom(&f) && f.cap == 128 && CuLiveAdd(&f, &u, &g2) && f.n == 65, "FIX2 CAP: it grows again");
        }
        CuLiveFree(&f);
    }
    CHECK(!s.n && !s.e && !s.bytes, "freed");
    // refusal bits (D2)
    CHECK(CuBadAdds(0, CU_BAD_WIDE) && CuBadAdds(CU_BAD_WIDE, CU_BAD_BANK) && !CuBadAdds(CU_BAD_WIDE, CU_BAD_WIDE), "per use");
    CHECK(CuBadAdds(CU_BAD_BANK, CU_BAD_FILE) && !CuBadAdds(CU_BAD_FILE, CU_BAD_WIDE) && !CuBadAdds(CU_BAD_FILE, CU_BAD_FILE),
          "the file's own: both uses");
}

static void TestDump(void)
{
    unsigned char *orig = Pic(16, 4, 3), *t;
    unsigned w, y, ok;
    char n[96];
    CHECK(CuTemplateW(512, 1366) == 1366, "stock width");
    CHECK(CuTemplateW(512, 0) == 1366, "512 -> 1366");
    CHECK(CuTemplateW(640, 0) == 1708 && ((1708 - 640) & 1) == 0, "640 -> 1708: %u", CuTemplateW(640, 0));
    CHECK(CuTemplateW(256, 0) == 684, "256 -> 684: %u", CuTemplateW(256, 0));
    w = 40;
    t = (unsigned char *)malloc((size_t)w * 4 * 4);
    memset(t, 0xAA, (size_t)w * 4 * 4);
    CuTemplate(t, w, orig, 16, 4);
    for (ok = 1, y = 0; y < 4; ++y) {
        unsigned x;
        ok &= !memcmp(t + ((size_t)y * w + 12) * 4, orig + (size_t)y * 16 * 4, 16 * 4);
        for (x = 0; x < 12; ++x) ok &= !t[((size_t)y * w + x) * 4 + 3] && !t[((size_t)y * w + x) * 4];
        for (x = 28; x < 40; ++x) ok &= !t[((size_t)y * w + x) * 4 + 3];
    }
    CHECK(ok, "template: transparent sides, the original in the middle");
    CuDumpName(n, sizeof n, 0x5b12cc95feadefc9ULL, "shiromemo", "original");
    CHECK(!strcmp(n, "5b12cc95feadefc9 shiromemo original.dds"), "%s", n);
    CuDumpName(n, sizeof n, 0x5b12cc95feadefc9ULL, "a/b:c*?", "template");
    CHECK(!strcmp(n, "5b12cc95feadefc9 abc template.dds"), "name cleaned: %s", n);
    CuDumpName(n, sizeof n, 0x1ULL, "", "wide");
    CHECK(!strcmp(n, "0000000000000001 wide.dds"), "no name: %s", n);
    CuDumpName(n, sizeof n, 0x1ULL, NULL, "wide");
    CHECK(!strcmp(n, "0000000000000001 wide.dds"), "NULL name");
    free(orig), free(t);
}

int main(void)
{
    TestKinds();
    TestLoadOrder();
    TestPacks();
    TestPackTxt();
    TestNames();
    TestResolve();
    TestReread();
    TestGeom();
    TestModes();
    TestTwoX();
    TestSwizzle();
    TestLimits();
    TestLive();  // v3.68 FIX1
    TestDump();
    printf("custom_sim_test: %d checks, %d failed\n", g_checks, g_fails);
    return g_fails ? 1 : 0;
}
