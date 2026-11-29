// v3.61 DF361: native test of src\dofpic_sim.h (test\build_dofpic_test.cmd): the Effects preview's depth for a still
// picture. A subject (the largest body) stays sharp at every strength, the background above her gets every strength's
// whole far blur, the floor eases from her feet, other bodies take the floor's depth at their own feet, the guess without
// a layer, the triangle mask (the title scene), and the v3.60 card's fault on the user's framing (her legs blurred).
//   dofpic_sim_test.exe                      the checks
//   dofpic_sim_test.exe --dump <pic.dds> <out.idx>      (--dump-guess: as if the picture had no heat layer)
//       the map for a real F7 set (its .heat beside it; checked as the game checks it), for tools\dof_preview_sheet.py:
//       "DFPI", width, height, subject (-1 guess), then width x height band indices, then height card indices (v3.60's).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../src/dofpic_sim.h"
#include "../src/pvlayer_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// the far / near code a band index gets at a strength (as the page marks it from the map: dof_sim.h DofBandEmulate)
static int CodeAt(int idx, int strength, int side)
{
    DofPlanT pl;
    DofPlanCodes(strength, &pl);
    return DofBandEmulate(&pl.side[side], side, DfpAlpha(idx));
}
static int Sharp(int idx)
{
    int s;
    for (s = 0; s < DOFS_N; ++s)
        if (CodeAt(idx, s, DOF_FAR) || CodeAt(idx, s, DOF_NEAR)) return 0;
    return 1;
}
static int FullFar(int idx)  // every strength's last far code
{
    int s;
    for (s = 0; s < DOFS_N; ++s)
        if (CodeAt(idx, s, DOF_FAR) != DofRampN(s, DOF_FAR)) return 0;
    return 1;
}

#define W 320
#define H 180
static unsigned char g_mask[W * H], g_idx[W * H];
static int g_work[W * H];  // (more than DfpWorkInts)
static void Rect(int x0, int y0, int x1, int y1)
{
    int x, y;
    for (y = y0; y < y1; ++y)
        for (x = x0; x < x1; ++x) g_mask[y * W + x] = 1;
}
static int At(int x, int y) { return g_idx[y * W + x]; }

static void TestRule(void)
{
    float y, last = -1e9f;
    CHECK(DfpRowG(100.0f, 100.0f, 50.0f) == 0.0f, "the foot line is the focus");
    CHECK(DfpRowG(100.0f - DFP_EASE * 50.0f, 100.0f, 50.0f) == DFP_BG_G, "the background DFP_EASE body heights up");
    CHECK(DfpRowG(0.0f, 100.0f, 50.0f) == DFP_BG_G, "the top: the background");
    CHECK(DfpRowG(125.0f, 100.0f, 50.0f) < 0.0f && DfpRowG(1000.0f, 100.0f, 50.0f) == DFP_NEAR_MIN, "below the feet: nearer, bounded");
    for (y = 200.0f; y >= 0.0f; y -= 1.0f) {  // farther up the screen = farther away (never nearer)
        const float g = DfpRowG(y, 100.0f, 50.0f);
        CHECK(g >= last, "monotone at row %.0f", y);
        last = g;
    }
    CHECK(DfpIdx(-1000.0f) == 0 && DfpIdx(1000.0f) > 0 && FullFar(DfpIdx(DFP_BG_G)), "the background is every strength's whole far blur");
    CHECK(Sharp(DfpIdx(0.0f)), "the focus is sharp at every strength");
    CHECK(DFP_BG_G > 44.0f, "past the last far slice of any strength (Medium's 44)");
}

static void TestSubject(void)
{
    DfpInfo in;
    int x;
    memset(g_mask, 0, sizeof g_mask);
    Rect(150, 80, 172, 173);  // the subject (her feet at row 173 of 180, as the user's 693 of 720)
    Rect(110, 120, 116, 140); // someone far behind her (feet at 140: higher up the screen)
    Rect(20, 172, 24, 175);   // a footprint near her feet's line (smaller than DFP_SUBJ_MIN cells? it is 1 cell)
    CHECK(DfpWorkInts(W, H) <= (size_t)(W * H), "the scratch fits");
    CHECK(DfpBuild(g_mask, W, H, g_work, g_idx, &in), "built");
    CHECK(in.blobs == 3 && in.subject >= 0 && in.s.x0 == 150 && in.s.x1 == 172 && in.s.y0 == 80 && in.s.y1 == 173,
          "the subject is the largest body (%d bodies, %d..%d x %d..%d)", in.blobs, in.s.x0, in.s.x1, in.s.y0, in.s.y1);
    CHECK(Sharp(At(160, 100)) && Sharp(At(151, 172)) && Sharp(At(171, 81)), "her body is sharp at every strength");
    CHECK(FullFar(At(160, 20)) && FullFar(At(5, 5)) && FullFar(At(300, 40)), "the background above her: every strength's whole far blur");
    CHECK(FullFar(At(149, 50)) && FullFar(At(173, 50)), "right beside her chest: the background (an edge, as in play)");
    CHECK(CodeAt(At(113, 130), DOFS_HIGH, DOF_FAR) > 0 && CodeAt(At(113, 130), DOFS_ULTRA, DOF_FAR) > 0,
          "the body behind her blurs (High %d, Ultra %d)", CodeAt(At(113, 130), DOFS_HIGH, DOF_FAR), CodeAt(At(113, 130), DOFS_ULTRA, DOF_FAR));
    CHECK(Sharp(At(22, 173)), "a footprint at her feet's line is at her depth (sharp)");
    for (x = 0; x < W; x += 16) CHECK(Sharp(At(x, 173)), "the floor at her feet's row is sharp (x %d)", x);
    CHECK(At(5, 179) <= At(5, 173), "below her feet: nearer (or the same)");
    {   // v3.60's card on the same framing: her legs (82 .. 96 % of the height) were blurred as the near side
        int legs = 0, k;
        for (k = 0; k < DOFS_N; ++k) legs += CodeAt(DofCardBand(165.0f / (float)H), k, DOF_NEAR) > 0;
        CHECK(legs > 0, "v3.60's card blurred her legs (the bug: %d strengths)", legs);
        CHECK(Sharp(DofCardBand(0.6f)), "v3.60's card kept 60 %% of the height (the corridor behind her) sharp");
    }
}

static void TestGuessAndScene(void)
{
    DfpInfo in;
    static const float kTri[6] = { 100.0f, 20.0f, 220.0f, 20.0f, 160.0f, 160.0f };  // (in a 640 x 360 space: halved here)
    int n = 0, i;
    CHECK(DfpBuild(NULL, W, H, g_work, g_idx, &in) && in.subject < 0 && in.blobs == 0, "no layer: the guess");
    CHECK(Sharp(At(W / 2, (int)(0.66f * H))), "the guess's middle is sharp");
    CHECK(FullFar(At(5, 5)) && FullFar(At(W - 5, 10)), "its corners blur fully");
    memset(g_mask, 0, sizeof g_mask);
    DfpTriMask(kTri, 3, 640.0f, 360.0f, g_mask, W, H);
    for (i = 0; i < W * H; ++i) n += g_mask[i];
    CHECK(n > 2000 && n < 2200, "the triangle's texels (%d; its area 2100 at half size)", n);
    CHECK(g_mask[30 * W + 80] && !g_mask[5 * W + 5] && !g_mask[75 * W + 50], "inside / outside");
    CHECK(DfpBuild(g_mask, W, H, g_work, g_idx, &in) && in.subject == 0, "the figure is the subject");
    CHECK(Sharp(At(80, 30)) && FullFar(At(5, 5)), "the figure sharp, the room behind it blurred");
    memset(g_mask, 0, sizeof g_mask);
    Rect(0, 0, 2, 2);  // a speck (under DFP_SUBJ_MIN cells): no subject, the guess
    CHECK(DfpBuild(g_mask, W, H, g_work, g_idx, &in) && in.subject < 0 && in.blobs == 1, "a speck is not a subject");
    CHECK(!DfpBuild(g_mask, 8, 8, g_work, g_idx, &in), "too small: refused");
}

static void TestHeatMask(void)
{
    static unsigned int px[4] = { 0x00000000u, 0x00180000u, 0x00190000u, 0x00000040u };
    unsigned char m[4];
    DfpMaskFromHeat(px, 4, 1, m);
    CHECK(!m[0] && !m[1] && m[2] && m[3], "a body texel: a channel above %d", DFP_LIT);
}

// --dump: the map of a real set (the picture's stamp checked against its .heat as the game does)
static int Dump(const char *pic, const char *out, int noLayer)
{
    unsigned char hdr[128], *buf = NULL, *mask = NULL, *idx = NULL;
    unsigned int *px = NULL;
    PvlU32 w = 0, h = 0, stamp;
    char lay[1024];
    FILE *f = fopen(pic, "rb");
    size_t n;
    long sz;
    int *work, y, src = -1;
    DfpInfo in;
    if (!f || fread(hdr, 1, sizeof hdr, f) != sizeof hdr) return printf("cannot read %s\n", pic), 2;
    fclose(f);
    stamp = PvlPicStamp(hdr, sizeof hdr, &w, &h);
    if (!w || !h || !PvlPath(pic, PVLK_HEAT, lay, sizeof lay)) return printf("not a picture: %s\n", pic), 2;
    f = noLayer ? NULL : fopen(lay, "rb");
    if (f) {
        fseek(f, 0, SEEK_END), sz = ftell(f), fseek(f, 0, SEEK_SET);
        buf = (unsigned char *)malloc((size_t)sz);
        n = fread(buf, 1, (size_t)sz, f);
        fclose(f);
        if (n == (size_t)sz && PvlCheck(buf, n, PVLK_HEAT, w, h, stamp) == PVLR_OK) {
            px = (unsigned int *)malloc((size_t)w * h * 4u);
            mask = (unsigned char *)malloc((size_t)w * h);
            if (PvlDecode(buf, n, (unsigned char *)px, (int)(w * 4u))) DfpMaskFromHeat(px, (int)w, (int)h, mask), src = 0;
            else free(mask), mask = NULL;
        }
    }
    idx = (unsigned char *)malloc((size_t)w * h);
    work = (int *)malloc(DfpWorkInts((int)w, (int)h) * sizeof(int));
    if (!DfpBuild(mask, (int)w, (int)h, work, idx, &in)) return printf("not built\n"), 1;
    printf("%s: %ux%u, %s: %d bodies, the subject %d..%d x %d..%d, feet at %.1f %% of the height\n", pic, w, h,
           src == 0 ? "the heat layer" : "no usable heat layer (the guess)", in.blobs, in.s.x0, in.s.x1, in.s.y0, in.s.y1, 100.0f * in.footY / (float)h);
    f = fopen(out, "wb");
    if (!f) return printf("cannot write %s\n", out), 2;
    {
        const int hd[4] = { 0x49504644 /* "DFPI" */, (int)w, (int)h, in.subject };
        fwrite(hd, sizeof hd, 1, f);
    }
    fwrite(idx, 1, (size_t)w * h, f);
    for (y = 0; y < (int)h; ++y) {
        const unsigned char c = (unsigned char)DofCardBand(((float)y + 0.5f) / (float)h);
        fwrite(&c, 1, 1, f);
    }
    fclose(f);
    free(buf), free(px), free(mask), free(idx), free(work);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 4 && !strcmp(argv[1], "--dump")) return Dump(argv[2], argv[3], 0);
    if (argc == 4 && !strcmp(argv[1], "--dump-guess")) return Dump(argv[2], argv[3], 1);  // (as if it had no heat layer)
    TestRule();
    TestSubject();
    TestGuessAndScene();
    TestHeatMask();
    printf("dofpic_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
