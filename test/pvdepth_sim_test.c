// v3.86 PV: src\pvdepth_sim.h: the .depth layer's codes, file and fog map, checked against the live fog functions.
// argv: [1] the shipped picture (.dds), [2] its .depth (both optional: without them the shipped set is not checked)
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/pvdepth_sim.h"
#include "../src/fogwisp_sim.h"
static int g_n, g_fail;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
enum { W = 96, H = 64 };
static unsigned short g_code[W * H], g_dec[W * H];
static unsigned char g_f[PVD_OPS + W * H * 4 + 64], g_map[W * H * 4], g_map2[W * H * 4];
static unsigned char *Slurp(const char *p, long *n)
{
    FILE *f = fopen(p, "rb");
    unsigned char *b = NULL;
    *n = 0;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END), *n = ftell(f), fseek(f, 0, SEEK_SET);
    if (*n > 0 && (b = (unsigned char *)malloc((size_t)*n)) != NULL && fread(b, 1, (size_t)*n, f) != (size_t)*n) free(b), b = NULL;
    fclose(f);
    return b;
}
static void Info(PvdInfo *in)
{
    int i;
    memset(in, 0, sizeof *in);
    in->pw = 590.0f, in->tanY = 0.484f, in->pitch = -0.0618f, in->eyeH = 245.6f, in->stage = 2;
    in->foot[0] = in->head[0] = 0.5f, in->foot[1] = 358.0f / 360.0f, in->head[1] = 0.4f;
    for (i = 0; i < FOG_GRID_N; ++i) in->grid.near_[i][0] = (unsigned char)i, in->grid.far_[i][2] = (unsigned char)(255 - i);
}
static void Reseal(size_t n) { PvlWr32(g_f + 28, PvlCrc32(g_f + PVL_HDR, n - PVL_HDR)); }
static void TestFile(void)
{
    const unsigned st = 0x01D6F9A8u;
    PvdInfo in, out;
    size_t n, i;
    int c;
    for (c = 0; c < PVD_CODES; ++c) CHECK(PvdWCode(PvdCodeW(c)) == c, "code %d reads back", c);
    CHECK(PvdWCode(0.0f) == 0 && PvdWCode(-5.0f) == 0 && PvdWCode(1e9f) == PVD_CODES - 1 && fabsf(PvdCodeW(0) - PVD_W0) < 0.01f &&
          fabsf(PvdCodeW(PVD_CODES - 1) - PVD_W1) < 5.0f, "the ends of the scale");
    Info(&in);
    for (i = 0; i < W * H; ++i) {   // a floor (rows alike), a wall (columns alike), noise, a flat body
        const int x = (int)(i % W), y = (int)(i / W);
        g_code[i] = (unsigned short)(y > 40 ? 900 - 8 * y : x < 30 ? 300 + x : x > 80 ? (x * 7919 + y * 104729) % PVD_CODES : 402);
    }
    n = PvdEncode(&in, g_code, W, H, st, g_f, sizeof g_f);
    CHECK(n > PVD_OPS && n <= PvdMaxBytes(W, H), "encoded (%u bytes)", (unsigned)n);
    CHECK(PvdCheck(g_f, n, W, H, st) == PVLR_OK && PvdDecode(g_f, n, &out, g_dec) && !memcmp(g_code, g_dec, sizeof g_code), "the codes read back");
    CHECK(!memcmp(&in, &out, sizeof in), "her depth, the camera, the lamps read back");
    CHECK(PvdCheck(g_f, n, W, H, st ^ 1) == PVLR_STAMP && PvdCheck(g_f, n, W, H, 0) == PVLR_NOSTAMP && PvdCheck(g_f, n, W, H + 1, st) == PVLR_SIZE,
          "another picture's: refused");
    CHECK(PvdCheck(g_f, n - 1, W, H, st) == PVLR_DATA && PvdCheck(g_f, 20, W, H, st) == PVLR_HEADER && PvdCheck(NULL, 0, W, H, st) == PVLR_HEADER,
          "cut short: refused");
    CHECK(PvlCheck(g_f, n, PVLK_HEAT, W, H, st) == PVLR_KIND && PvlCheck(g_f, n, PVLK_DEPTH, W, H, st) == PVLR_KIND, "not read as a BGRX layer");
    PvlWr32(g_f + 8, PVLK_HEAT);
    CHECK(PvdCheck(g_f, n, W, H, st) == PVLR_KIND, "a heat layer: refused");
    PvlWr32(g_f + 8, PVLK_DEPTH);
    for (i = PVL_HDR; i < n; i += 7) {
        g_f[i] ^= 0x40;
        CHECK(PvdCheck(g_f, n, W, H, st) == PVLR_CRC, "a flipped byte at %u: damaged", (unsigned)i);
        g_f[i] ^= 0x40;
    }
    // a file whose CRC fits but whose facts or runs do not: refused, never read out of bounds
    PvdWrF(g_f + PVL_HDR + 4, 0.0f), Reseal(n);
    CHECK(PvdCheck(g_f, n, W, H, st) == PVLR_DATA, "no depth of hers: refused");
    PvlWr32(g_f + PVL_HDR + 4, 0x7FC00000u), Reseal(n);
    CHECK(PvdCheck(g_f, n, W, H, st) == PVLR_DATA, "a NaN: refused");
    PvdWrF(g_f + PVL_HDR + 4, in.pw);
    for (i = PVD_OPS; i + 1 < n; i += 2) {
        const unsigned v = PvdRd16(g_f + i);
        static const unsigned kBad[4] = { 0x0000u, 0xC001u, 0xBFFFu, 0x3FFFu };
        for (c = 0; c < 4; ++c) {
            int r;
            PvdWr16(g_f + i, kBad[c]), Reseal(n);
            r = PvdCheck(g_f, n, W, H, st);  // (a literal's code may take the value; an op must refuse)
            CHECK(r == PVLR_DATA || r == PVLR_OK, "a bad word at %u: %d", (unsigned)i, r);
            if (i == PVD_OPS) CHECK(r == PVLR_DATA, "a bad first op %04X: refused", kBad[c]);
        }
        PvdWr16(g_f + i, v);
    }
    in.eyeH = 1e9f;
    CHECK(!PvdEncode(&in, g_code, W, H, st, g_f, sizeof g_f), "bad facts: not written");
    Info(&in);
    CHECK(!PvdEncode(&in, g_code, W, H, st, g_f, PvdMaxBytes(W, H) - 1), "a small buffer: not written");
}
static void TestMap(void)
{
    static const int kSpec[5] = { FOGX_NONE, FOGX_NV, FOGX_THERMAL, FOGX_SPIRIT, FOGX_IR };
    PvdInfo in;
    PvdLookT L, G;
    int lv, d, c, s, i, worst = 0, x, y, cx;
    float step = 0.0f, mean = 0.0f;
    static unsigned short code[PVD_CODES * 4];
    static unsigned char map[PVD_CODES * 4 * 4];
    static unsigned char noise[FOG_NOISE_N * FOG_NOISE_N];
    static float work[FOG_NOISE_N * FOG_NOISE_N];
    Info(&in);
    for (i = 0; i < PVD_CODES * 4; ++i) code[i] = (unsigned short)(i % PVD_CODES);
    for (s = 0; s < 5; ++s)
        for (lv = 0; lv < FOG_N; ++lv)
            for (d = 0; d < FOGD_N; ++d) {
                float k = 1.0f, prev = 0.0f;
                FogCurveT cv;
                const int on = PvdLook(&in, 0, 1, lv, d, FOG_GR_OFF, kSpec[s], &L);
                k = kSpec[s] == FOGX_SPIRIT ? 0.0f : FogVisionK(kSpec[s], FogWeightOld(0, lv, d).level);  // v3.89 FB: each density its own share under a filter (was one share)
                CHECK(L.fog == (lv > 0 && k > 0.0f) && on == (L.fog || kSpec[s] == FOGX_IR) && L.lamp == (kSpec[s] == FOGX_IR) && L.passes == 1,
                      "drawn as in play (filter %d, Fog %d, Density %d)", s, lv, d);
                if (!L.fog) continue;
                FogCurveMake(0, lv, d, in.pw, sinf(in.pitch), k, &cv);
                PvdMap(&L, code, PVD_CODES, 4, 0, map, PVD_CODES * 4);
                for (c = 0; c < PVD_CODES; ++c) {
                    const float a = FogCurveAt(&cv, PvdCodeW(c));
                    const int e = abs((int)map[c * 4 + 3] - (int)(a * 255.0f + 0.5f));
                    if (e > worst) worst = e;
                    if (a - prev > step) step = a - prev;
                    prev = a;
                }
                CHECK(map[4 * PVD_CODES * 3 + 4 * 700 + 3] == map[4 * 700 + 3] && map[0] == 255 && map[1] == 255 && map[2] == 255, "every row; white");
                CHECK(map[4 * PvdWCode(in.pw) + 3] <= (int)(FOG_VEIL_MAX * 255.0f + 1.5f), "never more than the light veil on her");
            }
    CHECK(worst <= 1, "Simple: the map is the live curve within 1 / 255 (%d)", worst);
    CHECK(step < 0.03f, "one code's step stays below 0.03 of alpha (%.4f)", step);
    // Complex: the passes at the noise's mean give the live curve at that mean
    FogNoiseFill(FOG_NOISE_SEED, noise, work);
    for (i = 0; i < FOG_NOISE_N * FOG_NOISE_N; ++i) mean += noise[i] / 255.0f;
    mean /= (float)(FOG_NOISE_N * FOG_NOISE_N);
    CHECK(fabsf(mean * mean - PVD_CPLX_MEAN) < 0.01f, "the noise stages' mean is %.4f (PVD_CPLX_MEAN %.4f)", mean * mean, PVD_CPLX_MEAN);
    for (lv = 1; lv < FOG_N; ++lv) {
        FogPlanT pl;
        float e = 0.0f;
        CHECK(PvdLook(&in, 1, 1, lv, FOGD_CLOSEST, FOG_GR_OFF, FOGX_NONE, &L) && L.passes == PVD_CPLX_PASSES, "Complex: %d passes", L.passes);
        PvdMap(&L, code, PVD_CODES, 4, 0, map, PVD_CODES * 4);
        FogCurvePlan(&L.c, 0, &pl);
        for (c = 0; c < PVD_CODES; ++c) {
            const float a = 1.0f - powf(1.0f - map[c * 4 + 3] / 255.0f * PVD_CPLX_MEAN, (float)PVD_CPLX_PASSES);
            const float w = FogCplxAlphaAt(&pl, PvdCodeW(c), PVD_CPLX_MEAN);  // (v3.89 FA: beyond the closing slice both are the top)
            if (fabsf(a - w) > e) e = fabsf(a - w);
        }
        CHECK(e < 0.035f, "Complex, Fog %d: the passes give play's strips at the noise's mean (off by %.3f, a strip's step is 0.03)", lv, e);
    }
    CHECK(PvdLook(&in, 1, 0, FOG_HIGH, FOGD_MEDIUM, FOG_GR_OFF, FOGX_NONE, &L) && L.passes == 1 && L.mean == 1.0f, "no noise texture: one flat pass");
    CHECK(PvdLook(&in, 1, 1, FOG_HIGH, FOGD_MEDIUM, FOG_GR_LOW, FOGX_SPIRIT, &L) && !PvdLook(&in, 0, 1, FOG_HIGH, FOGD_MEDIUM, FOG_GR_LOW, FOGX_SPIRIT, &L),
          "Spirit Vision: only with Complex Fog");
    for (i = 0; i < PVD_CPLX_PASSES; ++i) CHECK(PvdCplxSlice(i) >= 0 && PvdCplxSlice(i) < FOG_CRV_N && (!i || PvdCplxSlice(i) > PvdCplxSlice(i - 1)), "strip %d", i);
    {   // v3.91 STAIRS: a paused scene with her on a stair: the layer lies on its own floor, her figure is still checked at her feet
        PvdLookT U;
        CHECK(PvdLook(&in, 0, 1, FOG_HIGH, FOGD_HIGH, FOG_GR_HIGH, FOGX_NONE, &G) && G.ground && G.g.floorY == 0.0f, "her feet");
        in.lay = 400.0f;
        CHECK(PvdLook(&in, 0, 1, FOG_HIGH, FOGD_HIGH, FOG_GR_HIGH, FOGX_NONE, &U) && U.ground && U.g.floorY == 400.0f, "400 under them (%g)", U.g.floorY);
        in.lay = 0.0f, in.layOpen = 1;
        CHECK(PvdLook(&in, 0, 1, FOG_HIGH, FOGD_HIGH, FOG_GR_HIGH, FOGX_NONE, &U) && U.ground && U.g.floorY == 0.0f && U.g.fl.open == 1.0f, "an upper floor");
        in.layOpen = 0;
    }
    // Ground Fog: against the live layers added up one by one (a code each), Simple and Complex
    for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) g_code[y * W + x] = (unsigned short)(300 + x * 5);
    for (s = FOG_GR_LOW; s < FOG_GR_N; ++s)
        for (cx = 0; cx < 2; ++cx) {
            int w8 = 0, more = 0, less = 0;
            CHECK(PvdLook(&in, cx, 1, FOG_HIGH, FOGD_HIGH, s, FOGX_NONE, &G) && G.ground, "Ground Fog %d: the camera is usable", s);
            CHECK(fabsf(FogGroundHeight(&G.g, in.pw, 0.5f, in.foot[1])) < 12.0f, "the height at her soles is 0 (%.1f)", FogGroundHeight(&G.g, in.pw, 0.5f, in.foot[1]));
            CHECK(FogGroundHeight(&G.g, in.pw, 0.5f, in.head[1]) > 250.0f, "... and her head is above them");
            PvdLook(&in, cx, 1, FOG_HIGH, FOGD_HIGH, FOG_GR_OFF, FOGX_NONE, &L);
            PvdMap(&G, g_code, W, H, 0, g_map, W * 4), PvdMap(&L, g_code, W, H, 0, g_map2, W * 4);
            for (y = 0; y < H; ++y) {
                const float yf = ((float)y + 0.5f) / (float)H;
                for (x = 0; x < W; ++x) {  // v3.89 FA: the live product (fog_sim.h FogRayAt) at the pixel's own ray and depth
                    FogRayT ray;
                    float a;
                    int m, e;
                    FogGroundT gg = G.g;
                    gg.p0 = 1.0f / (in.tanY * (float)W / (float)H), gg.f[0] = (2.0f * in.foot[0] - 1.0f) / gg.p0 * in.pw;
                    FogRayMake(&gg, ((float)x + 0.5f) / (float)W, yf, &ray);
                    a = FogRayAt(&G.c, &gg, &ray, PvdCodeW(g_code[y * W + x]));
                    a = PvdPassA(&G, -logf(1.0f - (a > 0.9999999f ? 0.9999999f : a)));
                    m = g_map[(y * W + x) * 4 + 3], e = abs(m - (int)(a * 255.0f + 0.5f));
                    if (e > w8) w8 = e;
                    if (m > g_map2[(y * W + x) * 4 + 3] + 2) ++more;
                    if (m < g_map2[(y * W + x) * 4 + 3] - 2) ++less;
                }
            }
            CHECK(w8 <= 2, "Ground Fog %d, Complex %d: the map follows the live layer (off by %d / 255)", s, cx, w8);
            CHECK(more > 100 && less == 0, "thicker at the floor, never clearer (%d up, %d down)", more, less);
        }
    // Infrared Vision's lamp: inside the slices' steps, rising, near clear on her
    CHECK(PvdLook(&in, 0, 1, FOG_OFF, FOGD_MEDIUM, FOG_GR_OFF, FOGX_IR, &L) && L.lamp && !L.fog, "the lamp with Fog Off");
    for (c = 1, i = 0; c < PVD_CODES; ++c) {
        const float a = PvdLampAt(&L.pl, PvdCodeW(c));
        if (a < PvdLampAt(&L.pl, PvdCodeW(c - 1)) - 1e-6f || fabsf(a - FogAlphaAt(&L.pl, PvdCodeW(c))) > 0.07f) ++i;
    }
    CHECK(i == 0 && PvdLampAt(&L.pl, in.pw) < 0.02f && PvdLampAt(&L.pl, 9000.0f) > 0.9f, "the lamp follows the live plan (%d off)", i);
    PvdMap(&L, code, PVD_CODES, 4, 1, map, PVD_CODES * 4);
    CHECK(map[4 * PvdWCode(in.pw) + 3] < 6 && map[4 * PvdWCode(9000.0f) + 3] > 229, "the lamp's map");
    // the crop, the wisps behind the picture
    {
        float u0, v0, u1, v1;
        PvdCrop(1920, 1080, 1280, 360, &u0, &v0, &u1, &v1);
        CHECK(fabsf(u0 - 0.25f) < 1e-4f && fabsf(u1 - 0.75f) < 1e-4f && v0 == 0.0f && v1 == 1.0f, "16:9 shows the middle half of a 32:9 picture");
        PvdCrop(5120, 1440, 1280, 720, &u0, &v0, &u1, &v1);
        CHECK(u0 == 0.0f && u1 == 1.0f && fabsf(v0 - 0.25f) < 1e-4f && fabsf(v1 - 0.75f) < 1e-4f, "32:9 shows the middle half of a 16:9 picture");
    }
    CHECK(PvdWispVis(600, 500) == 0.0f && PvdWispVis(600, 600) == 0.0f && PvdWispVis(600, 1200) == 1.0f && PvdWispVis(600, 624) > 0.4f &&
          PvdWispVis(600, 624) < 0.6f, "a wisp behind the picture is not drawn, softly cut near it");
    CHECK(PvdCodeAt(g_code, W, H, 0.0f, 0.0f) == 300 && PvdCodeAt(g_code, W, H, 5.0f, -3.0f) == 300 + (W - 1) * 5, "a point outside: the edge's");
}
static void TestShipped(const char *dds, const char *dep)
{
    long nd, np;
    unsigned char *d = Slurp(dep, &nd), *p = Slurp(dds, &np);
    PvlU32 w = 0, h = 0, st = 0;
    PvdInfo in;
    PvdLookT L;
    unsigned short *code;
    CHECK(d && p && (st = PvlPicStamp(p, (size_t)np, &w, &h)) != 0, "the shipped picture and its depth are there (%s)", dep);
    if (!d || !p) return;
    CHECK(PvdCheck(d, (size_t)nd, w, h, st) == PVLR_OK, "the shipped depth fits the shipped picture: %s", kPvlWhy[PvdCheck(d, (size_t)nd, w, h, st)]);
    code = (unsigned short *)malloc((size_t)w * h * 2);
    CHECK(code && PvdDecode(d, (size_t)nd, &in, code), "decoded");
    CHECK(PvdLook(&in, 0, 1, FOG_LOW, FOGD_MEDIUM, FOG_GR_HIGH, FOGX_NONE, &L) && L.ground, "its camera works with Ground Fog");
    CHECK(abs((int)code[(h - 8) * w + 648] - PvdWCode(in.pw)) < 12, "the floor at her soles is at her depth");
    CHECK(PvdCodeW(code[200 * w + 640]) == PvdCodeW(PvdWCode(in.pw)), "her body is at her depth");
    CHECK(PvdCodeW(code[200 * w + 600]) > 2.5f * in.pw && PvdCodeW(code[200 * w + 900]) < in.pw, "the far wall is far, the pillar near");
    free(code), free(d), free(p);
}
int main(int argc, char **argv)
{
    TestFile();
    TestMap();
    if (argc > 2) TestShipped(argv[1], argv[2]);
    else printf("(the shipped set was not given: not checked)\n");
    printf("%s: %d checks, %d failed\n", g_fail ? "FAILED" : "PASS", g_n, g_fail);
    return g_fail != 0;
}
