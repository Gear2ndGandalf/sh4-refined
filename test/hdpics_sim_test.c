// v4.8.0 HDPIC: the pure part of the HD pictures (src\hdpics_sim.h): the manifest and the DDS files with broken input, the level by the screen's
// height, the place of every texel in both shapes against the 1x ways, who stays in memory. test\build_hdpics_sim_test.cmd. `hdpics_sim_test
// <folder>`: a folder made by tools\hdpics_pack.py is read too (every file of its manifest).
#define _CRT_SECURE_NO_WARNINGS
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/wideart_sim.h"
#include "../src/hdpics_sim.h"
static int n, bad;
#define T(c, ...) ((void)(++n, (c) ? 0 : ++bad >= 30 ? 0 : (printf("FAIL line %d: %s: ", __LINE__, #c), printf(__VA_ARGS__), printf("\n"))))
static void Wr(unsigned char *p, unsigned v) { p[0] = (unsigned char)v, p[1] = (unsigned char)(v >> 8), p[2] = (unsigned char)(v >> 16), p[3] = (unsigned char)(v >> 24); }
static void Hdr(unsigned char *d, unsigned w, unsigned h, unsigned levels, unsigned four)
{
    memset(d, 0, 128), memcpy(d, "DDS ", 4), Wr(d + 4, 124), Wr(d + 8, 0xA1007), Wr(d + 12, h), Wr(d + 16, w), Wr(d + 28, levels), Wr(d + 76, 32), Wr(d + 80, 4), Wr(d + 84, four), Wr(d + 108, 0x401008);
}
static unsigned long long Size(unsigned w, unsigned h, int levels, int block)
{
    unsigned long long s = 128;
    for (; levels--; w = w > 1 ? w / 2 : 1, h = h > 1 ? h / 2 : 1) s += (unsigned long long)((w + 3) / 4) * ((h + 3) / 4) * block;
    return s;
}
static const HdpInfo kWide = { 1, "wide", HDP_MENUS, 4, 1366, 427, 512, 448, 512, 512 }, kPlain = { 2, "plain", HDP_ICONS, 4, 256, 0, 256, 256, 256, 256 };

static void TestManifest(void)
{
    static const struct { const char *line, *why; } kBad[] = {
        { "2fa80955ef5651c\tx\tmap\t4\t256\t0\t256\t256\t256\t256\n", "hex" }, { "2fa80955ef5651cg\tx\tmap\t4\t256\t0\t256\t256\t256\t256\n", "hex" }, { "2fa80955ef5651ca\n", "name" },
        { "2fa80955ef5651ca\tx\tmaps\t4\t256\t0\t256\t256\t256\t256\n", "kind" }, { "2fa80955ef5651ca\tx\tmap\t1\t256\t0\t256\t256\t256\t256\n", "scale" }, { "2fa80955ef5651ca\tx\tmap\t9\t256\t0\t256\t256\t256\t256\n", "scale" },
        { "2fa80955ef5651ca\tx\tmap\t4\t256\t0\t256\t256\t256\n", "number" }, { "2fa80955ef5651ca\tx\tmap\t4\t-256\t0\t256\t256\t256\t256\n", "number" }, { "2fa80955ef5651ca\tx\tmap\t4\t256\t1\t256\t256\t256\t256\n", "centre" },
        { "2fa80955ef5651ca\tx\tmap\t4\t256\t0\t255\t256\t256\t256\n", "centre_w" }, { "2fa80955ef5651ca\tx\tmap\t4\t256\t0\t256\t257\t256\t256\n", "rows" }, { "2fa80955ef5651ca\tx\tmap\t4\t256\t0\t256\t0\t256\t256\n", "rows" },
        { "2fa80955ef5651ca\tx\tmap\t8\t1366\t427\t512\t448\t512\t512\n", "8192" }, { "2fa80955ef5651ca\tx\tmap\t3\t1366\t427\t512\t448\t512\t512\n", "blocks" }, { "2fa80955ef5651ca\tx\tmap\t4\t99999999999\t0\t256\t256\t256\t256\n", "number" },
        { "2fa80955ef5651ca\tx\tmap\t4\t256\t0\t4\t4\t4\t4\n", "size" } };
    static const char kGood[] = "format\t1\r\nkey\tname\tkind\tscale\tart_w\tcentre_x0\tcentre_w\trows\torig_w\torig_h\r\n# a comment\r\n\r\n2FA80955ef5651ca\tmap paper\tmap\t4\t1366\t427\t512\t448\t512\t512\r\n"
                                "40858121974fd14c\ttray\tmemo\t4\t1366\t427\t512\t448\t512\t512\r\n2fa80955ef5651ca\ttwice\tmap\t4\t256\t0\t256\t256\t256\t256\r\njunk\r\n038ac0584929d18d\ta%sb\ticon\t2\t256\t0\t256\t256\t256\t256";
    static HdpInfo out[HDP_MAX];
    static char big[40000];
    const char *why;
    HdpInfo m;
    int i, k, b, line;
    for (i = 0; i < (int)(sizeof kBad / sizeof kBad[0]); ++i) why = HdpLine(kBad[i].line, &m), T(why && strstr(why, kBad[i].why), "%d: %s", i, why ? why : "taken");
    k = HdpManifest(kGood, out, HDP_MAX, &b, &why, &line);
    T(k == 3 && b == 2 && line == 7 && strstr(why, "twice"), "%d pictures, %d bad, line %d", k, b, line);
    T(out[0].key == 0x2fa80955ef5651caULL && !strcmp(out[0].name, "map paper") && out[0].kind == HDP_MAPS && out[0].artW == 1366 && out[0].x0 == 427 && HdpIsWide(&out[0]), "the first");
    T(out[1].kind == HDP_MEMOS && out[2].kind == HDP_ICONS && out[2].scale == 2 && !HdpIsWide(&out[2]) && !strchr(out[2].name, '%'), "the others; no %% for the log");
    T(HdpManifest("", out, HDP_MAX, &b, &why, &line) == -1 && HdpManifest("format\t2\n", out, HDP_MAX, &b, &why, &line) == -1 && HdpManifest("format\t10\n", out, HDP_MAX, &b, &why, &line) == -1, "not ours");
    T(HdpManifest("format\t1", out, HDP_MAX, &b, &why, &line) == -1 && HdpManifest("format\t1\n", out, HDP_MAX, &b, &why, &line) == 0, "empty");
    strcpy(big, "format\t1\n");
    for (i = 0; i < HDP_MAX + 5; ++i) sprintf(big + strlen(big), "%016x\tn\tmap\t4\t256\t0\t256\t256\t256\t256\n", i + 1);
    T(HdpManifest(big, out, HDP_MAX, &b, &why, &line) == HDP_MAX && b == 5, "too many: %d left out", b);
    srand(5);
    for (i = 0; i < 20000; ++i) {  // noise in a good text: never out of bounds, never an impossible picture
        char t[sizeof kGood];
        memcpy(t, kGood, sizeof t);
        for (k = rand() % 6; k >= 0; --k) t[9 + rand() % (sizeof t - 10)] = (char)(rand() % 255 + 1);
        for (k = HdpManifest(t, out, HDP_MAX, &b, &why, &line); k > 0; --k) if (HdpInfoCheck(&out[k - 1]) || (unsigned)out[k - 1].kind >= HDP_KINDS) { T(0, "noise %d", i); return; }
    }
    ++n;
}
static void TestDds(void)
{
    unsigned char d[128];
    HdpDds f;
    const unsigned long long full = Size(5464, 1792, 11, 8), fullA = Size(1024, 1024, 9, 16);
    const char *w;
    int i;
    Hdr(d, 5464, 1792, 11, HDP_DXT1);
    T(!HdpHeader(d, full, &kWide, &f) && f.levels == 11 && f.off[0] == 128 && f.off[1] == 128 + 1366 * 448 * 8 && f.off[11] == full && f.lw[2] == 1366 && f.lh[2] == 448 && HdpRowBytes(&f, 2) == 342 * 8, "the wide file: %u", f.off[11]);
    T(!HdpHeader(d, full + 7, &kWide, &f), "bytes after the end");
    T((w = HdpHeader(d, full - 1, &kWide, &f)) != NULL && strstr(w, "early"), "cut by a byte");
    T(HdpHeader(d, 127, &kWide, &f) != NULL, "no header");
    T((w = HdpHeader(d, full, &kPlain, &f)) != NULL && strstr(w, "manifest"), "another picture's size");
    T((w = HdpHeader(d, 0x7000000, &kWide, &f)) != NULL && strstr(w, "96"), "too large");
    Hdr(d, 5464, 1792, 15, HDP_DXT1), T(HdpHeader(d, full + 999, &kWide, &f) != NULL, "15 levels");
    Hdr(d, 5464, 1792, 14, HDP_DXT1), T(HdpHeader(d, full + 999, &kWide, &f) != NULL, "a level after 1x1");
    Hdr(d, 5464, 1792, 0, HDP_DXT1), T(!HdpHeader(d, full, &kWide, &f) && f.levels == 1, "no chain: one level");
    Hdr(d, 5464, 1792, 11, 0x33545844), T((w = HdpHeader(d, full * 2, &kWide, &f)) != NULL && strstr(w, "neither"), "DXT3");
    Hdr(d, 5464, 1792, 11, HDP_DXT1), d[0] = 'd', T(HdpHeader(d, full, &kWide, &f) != NULL, "no DDS");
    Hdr(d, 5464, 1792, 11, HDP_DXT1), Wr(d + 112, 0x200), T(HdpHeader(d, full, &kWide, &f) != NULL, "a cube");
    Hdr(d, 1024, 1024, 9, HDP_DXT5), T(!HdpHeader(d, fullA, &kPlain, &f) && f.block == 16 && HdpRows(&f, 0) == 256, "the plain file");
    srand(9);
    for (i = 0; i < 200000; ++i) {  // noise in the header: what is taken stays inside the file
        int k = rand() % 5;
        Hdr(d, 1024, 1024, 9, HDP_DXT5);
        for (; k >= 0; --k) d[rand() % 128] = (unsigned char)rand();
        if (!HdpHeader(d, fullA, &kPlain, &f) && (f.off[f.levels] > fullA || f.levels < 1 || f.levels > HDP_LEVELS || f.lw[0] != 1024)) { T(0, "noise %d", i); return; }
    }
    ++n;
}
static void TestLevel(void)
{
    static const struct { int h, scale, want; } k[] = { { 448, 4, 2 }, { 720, 4, 1 }, { 768, 4, 1 }, { 896, 4, 1 }, { 900, 4, 1 }, { 1080, 4, 0 }, { 1440, 4, 0 }, { 2160, 4, 0 }, { 4320, 4, 0 }, { 720, 2, 0 }, { 720, 8, 2 }, { 1440, 8, 1 } };
    unsigned char d[128];
    HdpDds f;
    int i, h;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) {
        HdpInfo m = { 1, "p", HDP_MAPS, k[i].scale, 512, 0, 512, 512, 512, 512 };
        Hdr(d, 512 * k[i].scale, 512 * k[i].scale, 9, HDP_DXT1);
        T(!HdpHeader(d, Size(512 * k[i].scale, 512 * k[i].scale, 9, 8), &m, &f), "the file");
        T(HdpLevelOf(&f, k[i].scale, k[i].h, 16384, 16384) == k[i].want, "%d rows at %dx: level %d", k[i].h, k[i].scale, HdpLevelOf(&f, k[i].scale, k[i].h, 16384, 16384));
    }
    Hdr(d, 5464, 1792, 11, HDP_DXT1), T(!HdpHeader(d, Size(5464, 1792, 11, 8), &kWide, &f), "wide");
    for (h = 200; h < 5000; h += 7) {
        const int l = HdpLevelOf(&f, 4, h, 16384, 16384);
        T(l == 0 || l == 1, "%d: level %d (1366 is not in whole blocks)", h, l);
        T(l == 0 || 4.0 / (1 << l) >= h / 448.0 - .011, "%d: level %d is too small", h, l);
    }
    T(HdpLevelOf(&f, 4, 2160, 4096, 4096) == 1 && HdpLevelOf(&f, 4, 2160, 2048, 2048) == -1 && HdpBytes(&f, 1) == f.off[11] - f.off[1], "the device's limit");
}
// The place in the picture, in the art's own texels, that the game's code makes of a sprite's corner (0x564F00) and of a batch's (0x564210).
static double SprU(int u, double off, double hdrW, double artW) { return (u + off) / hdrW * artW; }
static void TestPlace(void)
{
    static const int kScreen[][2] = { { 1440, 1080 }, { 1920, 1080 }, { 2560, 1440 }, { 2560, 1080 }, { 1280, 720 }, { 3840, 2160 } };
    int i, u, s;
    for (u = 0; u <= 512; ++u) {
        const double stock = SprU(u, .5, 512, 512), stockR = SprU(u, -.5, 512, 512);  // the texel of the game's sheet
        T(fabs(SprU(u + kWide.x0, .5, kWide.artW, kWide.artW) - kWide.x0 - stock) < 1e-6 && fabs(SprU(u + kWide.x0, -.5, kWide.artW, kWide.artW) - kWide.x0 - stockR) < 1e-6, "wide, u %d", u);
        if (u <= 448) T(fabs(SprU(u, -.5, kWide.rows, kWide.rows) - stockR) < 1e-6, "wide, v %d", u);
    }
    // a batch with its sides: the 1x texture is 2048 wide or 1366, ours says 1366: the same place of the art
    for (u = 0; u <= 1366; ++u) {
        const double a = (WartBatchU((float)u, 512.0f, 2048)) / 512 * 2048, b = (WartBatchU((float)u, 512.0f, 1366)) / 512 * 1366;
        T(fabs(a - b) < .01, "batch u %d: 1x at %.3f, HD at %.3f", u, a, b);
        if (u <= 448) {
            const double c = (WartBatchV((float)u, 512.0f, 512)) / 512 * 512, e = (WartBatchV((float)u, 512.0f, 448)) / 512 * 448;
            T(fabs(c - e) < .01, "batch v %d: 1x at %.3f, HD at %.3f", u, c, e);
        }
    }
    // the picture's pixels: the same texel under the same pixel for every screen's shape (the canvas is 512 x 448, drawn H / 448 high)
    for (s = 0; s < 6; ++s)
        for (i = 0; i < kScreen[s][0]; i += 13) {
            const double scale = kScreen[s][1] / 448.0, canvas = (i - kScreen[s][0] / 2.0) / (scale * 7 / 6) + 256, uStock = canvas, uHd = (canvas + kWide.x0) / kWide.artW * (kWide.artW * kWide.scale);
            T(fabs(uHd / kWide.scale - kWide.x0 - uStock) < .5, "%dx%d x %d", kScreen[s][0], kScreen[s][1], i);
        }
    T(HdpPartOk(&kWide, 0, 0, 512, 448) && HdpPartOk(&kWide, 512, 448, 0, 0) && !HdpPartOk(&kWide, 0, 0, 512, 512) && !HdpPartOk(&kWide, 0, 460, 32, 490) && !HdpPartOk(&kWide, 500, 0, 540, 32), "rows and columns that are there");
    T(HdpPartOk(&kPlain, 208, 208, 256, 256) && !HdpPartOk(&kPlain, 208, 208, 304, 256) && !HdpPartOk(&kPlain, -32, 0, 0, 32), "a sheet's cells");
    { const float nan = (float)sqrt(-1.0); T(!HdpPartOk(&kPlain, nan, 0, 48, 48) && !HdpPartOk(&kPlain, 0, 0, nan, 48), "no number"); }
}
static void TestRoom(void)
{
    HdpLive v[30] = { 0 };
    int i;
    for (i = 0; i < 3; ++i) v[i].live = 1, v[i].kind = i == 1 ? HDP_MEMOS : HDP_MENUS, v[i].use = 1000 + i;
    T(HdpRoom(v, 2, HDP_MENUS, 1100) == HDP_ROOM, "two: room for a third");
    T(HdpRoom(v, 3, HDP_MEMOS, 1100) == HDP_WAIT, "three being drawn: wait");
    T(HdpRoom(v, 3, HDP_MEMOS, 9000) == 0, "the one drawn longest ago goes");
    v[0].use = 8990, T(HdpRoom(v, 3, HDP_MEMOS, 9000) == 1, "not the one being drawn");
    T(HdpRoom(v, 3, HDP_MAPS, 9000) == HDP_ROOM && HdpRoom(v, 3, HDP_ICONS, 9000) == HDP_ROOM, "the other kinds have their own room");
    for (i = 0; i < 16; ++i) v[i].live = 1, v[i].kind = HDP_ICONS, v[i].use = 100;
    T(HdpRoom(v, 15, HDP_ICONS, 9000) == HDP_ROOM && HdpRoom(v, 16, HDP_ICONS, 9000) == 0 && HdpRoom(v, 16, HDP_MAPS, 9000) == HDP_ROOM, "icons");
    v[0].use = 0xFFFFFF00u, v[1].use = 0xFFFFF000u, T(HdpRoom(v, 2, HDP_ICONS, 50) == HDP_ROOM, "over the clock's turn");
    T(!HdpGone(1000, 31000, 1) && HdpGone(1000, 31001, 1) && HdpGone(1000, 1000, 0) && !HdpGone(0xFFFFFFF0u, 100, 1), "30 s, at once when switched off");
}
static void TestSides(void)
{
    static unsigned char d[342 * 112 * 16];
    HdpDds f = { 1366, 448, HDP_DXT5, 16, 1, { 0 }, { 1366 }, { 448 } };
    int i;
    for (i = 0; i < 342 * 112; ++i) d[i * 16] = d[i * 16 + 1] = 255;
    T(!HdpSideAlpha(&kWide, &f, 0, d), "opaque");
    for (i = 0; i < 112; ++i) d[(i * 342 + 170) * 16] = d[(i * 342 + 170) * 16 + 1] = 0;
    T(!HdpSideAlpha(&kWide, &f, 0, d), "see-through in the centre only");
    for (i = 0; i < 112; ++i) { int x; for (x = 0; x < 5; ++x) d[(i * 342 + x) * 16] = d[(i * 342 + x) * 16 + 1] = 0; }
    T(HdpSideAlpha(&kWide, &f, 0, d), "see-through sides");
    f.fmt = HDP_DXT1, T(!HdpSideAlpha(&kWide, &f, 0, d), "DXT1 is opaque");
    { const unsigned char a[8] = { 200, 100, 0x3F, 0, 0, 0, 0, 0 }, b[8] = { 200, 130, 0, 0, 0, 0, 0, 0 }, c[8] = { 130, 200, 6, 0, 0, 0, 0, 0 }; T(HdpAlphaLow(a) && !HdpAlphaLow(b) && HdpAlphaLow(c), "the block's rule"); }
}
static int Folder(const char *dir)
{
    static HdpInfo m[HDP_MAX];
    static char t[0x40000];
    char p[600];
    const char *why;
    int k, b, line, i;
    FILE *f;
    sprintf(p, "%s\\manifest.tsv", dir), f = fopen(p, "rb");
    if (!f) { T(0, "no %s", p); return 0; }
    t[fread(t, 1, sizeof t - 1, f)] = 0, fclose(f);
    k = HdpManifest(t, m, HDP_MAX, &b, &why, &line);
    T(k > 0 && !b, "%s: %d pictures, %d bad (%s, line %d)", p, k, b, why ? why : "", line);
    for (i = 0; i < k; ++i) {
        unsigned char h[128];
        HdpDds d;
        long size;
        sprintf(p, "%s\\%016llx.dds", dir, (unsigned long long)m[i].key), f = fopen(p, "rb");
        if (!f) { T(0, "no %s", p); continue; }
        fseek(f, 0, SEEK_END), size = ftell(f), fseek(f, 0, SEEK_SET), fread(h, 1, 128, f), fclose(f);
        why = HdpHeader(h, size, &m[i], &d);
        T(!why, "%s: %s", p, why);
        if (!why) T(d.off[d.levels] == (unsigned)size && (d.lw[d.levels - 1] <= 4 || d.lh[d.levels - 1] <= 4) && HdpLevelOf(&d, m[i].scale, 1080, 8192, 8192) >= 0, "%s: %d levels, %u of %ld bytes", p, d.levels, d.off[d.levels], size);
    }
    return k;
}
int main(int argc, char **argv)
{
    TestManifest(), TestDds(), TestLevel(), TestPlace(), TestRoom(), TestSides();
    if (argc > 1) printf("%s: %d pictures\n", argv[1], Folder(argv[1]));
    printf("hdpics_sim_test: %d checks, %d failed\n", n, bad);
    return bad != 0;
}
