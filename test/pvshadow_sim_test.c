// v3.62 PV362: native test of src\pvshadow_sim.h (test\build_pvshadow_test.cmd): the shadows drawn on a still preview
// picture from its heat layer, the picture's record of the game's own shadows (its DDS header), why a shadow is drawn
// or not, and the Effects preview's depth of field following the Depth of Field setting (QA 16).
//   pvshadow_sim_test.exe                         the checks (+ the shipped set's, where it lies: see ShippedPath)
//   pvshadow_sim_test.exe --dump <pic.dds> <out.cov>
//       the coverage map for a real F7 set (its .heat beside it, checked as the game checks it), for
//       staging\v362_feedback\w4_preview\tools362\pv362_sheet.py: "PVSD", width, height, casters, then width x height
//       bytes (255 = shadow); then the darkness numbers the game uses (shadows_sim.h) as text lines in <out.cov>.txt
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../src/pvshadow_sim.h"
#include "../src/shadows_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

#define W 320
#define H 240
#define CANARY 0xA5
static unsigned char g_body[W * H];
static unsigned char g_out[W * H + 64];  // (+ a canary tail: nothing is written past w x h)
static int g_work[W * H];                // (more than PvsdWorkInts)
static void Clear(void) { memset(g_body, 0, sizeof g_body); }
static void Rect(int x0, int y0, int x1, int y1)
{
    int x, y;
    for (y = y0; y < y1; ++y)
        for (x = x0; x < x1; ++x) g_body[y * W + x] = 1;
}
static int Out(int x, int y) { return g_out[y * W + x]; }
static int Build(float len, float lean, PvsdInfo *info)
{
    memset(g_out + W * H, CANARY, 64);
    return PvsdBuild(g_body, W, H, len, lean, g_work, g_out, info);
}
static int CanaryOk(void)
{
    int i;
    for (i = 0; i < 64; ++i)
        if (g_out[W * H + i] != CANARY) return 0;
    return 1;
}

// a standing body: a 20 x 100 column, its feet on row 199
static void TestShape(void)
{
    PvsdInfo in;
    int n, x, y, rowsLit = 0, below = 0, inBody = 0, right = 0;
    Clear();
    Rect(150, 100, 170, 200);
    n = Build(PVSD_LEN, PVSD_LEAN, &in);
    CHECK(n == 1 && in.casters == 1 && in.blobs == 1, "one caster (%d, %d blobs)", n, in.blobs);
    CHECK(in.footY == 199 && in.bodyH == 100, "the foot row 199, height 100 (%d, %d)", in.footY, in.bodyH);
    for (y = 0; y < H; ++y)
        for (x = 0; x < W; ++x) {
            if (!Out(x, y)) continue;
            if (y > 199) ++below;
            if (g_body[y * W + x]) ++inBody;
            if (x >= 170) ++right;
        }
    CHECK(below == 0, "nothing below the foot line (%d)", below);
    CHECK(inBody == 0, "the body's own texels are not shadow (%d)", inBody);
    CHECK(right == 0, "the lean is to the left: nothing right of the body (%d)", right);
    // the head (99 texels above the foot) lands 0.15 x 99 = 15 rows up, 0.35 x 99 = 35 texels left
    CHECK(in.y0 == 199 - PvsdRound(PVSD_LEN * 99.0f), "the shadow's top row %d", in.y0);
    CHECK(in.x0 == 150 + PvsdRound(PVSD_LEAN * 99.0f), "the shadow's left end %d", in.x0);
    CHECK(Out(150 + PvsdRound(PVSD_LEAN * 99.0f), 199 - PvsdRound(PVSD_LEAN * 0.0f + PVSD_LEN * 99.0f)), "the head's shadow is drawn");
    for (y = in.y0; y <= 199; ++y) {  // no row of the run is skipped (len <= 1)
        int any = 0;
        for (x = 0; x < W; ++x) any |= Out(x, y) != 0;
        rowsLit += any;
    }
    CHECK(rowsLit == 199 - in.y0 + 1, "every row from the top to the foot has shadow (%d of %d)", rowsLit, 199 - in.y0 + 1);
    CHECK(Out(140, 195), "beside the feet, to the left: shadow");
    CHECK(!Out(160, 199) && !Out(160, 150), "under / behind the body: hidden by it");
    CHECK(in.lit > 0 && in.x1 <= 150 && in.y1 == 200, "the bounds (%d..%d x %d..%d, %d lit)", in.x0, in.x1, in.y0, in.y1, in.lit);
    CHECK(CanaryOk(), "nothing written past the map");
    {   // the other way (a positive lean) mirrors it
        PvsdInfo m;
        Build(PVSD_LEN, -PVSD_LEAN, &m);
        CHECK(m.lit == in.lit && m.x0 == 170 && m.x1 == 170 - PvsdRound(PVSD_LEAN * 99.0f), "mirrored (%d %d..%d)", m.lit, m.x0, m.x1);
    }
}

// footprints (Thermal's prints in the heat layer) and other flat or small things cast nothing; two bodies cast two
static void TestCasters(void)
{
    PvsdInfo in;
    int n;
    Clear();
    Rect(20, 220, 30, 224);   // a footprint (4 rows)
    Rect(40, 226, 52, 229);   // another
    n = Build(PVSD_LEN, PVSD_LEAN, &in);
    CHECK(n == 0 && in.blobs == 2 && in.lit == 0 && in.footY == -1, "prints: no caster (%d, %d blobs, %d lit)", n, in.blobs, in.lit);
    Rect(200, 120, 216, 200);  // a body (80 rows: a third of the picture)
    Rect(260, 60, 290, 150);   // another, farther (feet higher)
    n = Build(PVSD_LEN, PVSD_LEAN, &in);
    CHECK(n == 2 && in.blobs == 4, "two casters among four bodies (%d, %d)", n, in.blobs);
    CHECK(in.footY == 149 && in.bodyH == 90, "the tallest caster's feet and height (%d, %d)", in.footY, in.bodyH);
    CHECK(!Out(25, 221) && !Out(25, 219), "no shadow at the prints");
    CHECK(Out(255, 147) && Out(195, 197), "each body's own shadow at its own feet");
    Clear();
    Rect(100, 200, 140, 218);  // a short thing: 18 rows < 8 % of 240 (19.2)
    CHECK(Build(PVSD_LEN, PVSD_LEAN, &in) == 0, "under PVSD_MIN_H: no caster");
    Clear();
    Rect(100, 180, 108, 220);  // 40 rows but 8 texels wide: 12 cells (>= 4)
    CHECK(Build(PVSD_LEN, PVSD_LEAN, &in) == 1, "a thin standing body casts");
}

// the picture's edges: nothing written outside, no fault; the clamps
static void TestEdges(void)
{
    PvsdInfo in;
    int n;
    Clear();
    Rect(0, 0, 12, 240);  // a body down the whole left edge: the lean takes its shadow off the picture
    n = Build(PVSD_LEN, PVSD_LEAN, &in);
    CHECK(n == 1 && CanaryOk(), "a body at the left edge (%d)", n);
    CHECK(in.lit >= 0 && (in.lit == 0 || in.x0 >= 0), "clipped (%d lit)", in.lit);
    Clear();
    Rect(300, 0, 320, 240);
    n = Build(1.0f, 1.0f, &in);
    CHECK(n == 1 && CanaryOk() && in.lit == 0, "the right edge, leaning right: all off the picture (%d lit)", in.lit);
    Clear();
    Rect(150, 100, 170, 200);
    n = Build(5.0f, -9.0f, &in);  // clamped to 1 / -1
    CHECK(n == 1 && in.y0 == 199 - 99 && in.x0 == 150 - 99 && CanaryOk(), "clamped len 1, lean -1 (%d, %d)", in.y0, in.x0);
    {   // a NaN light: the smallest run, the most leftward lean
        volatile float z = 0.0f;
        n = Build(z / z, z / z, &in);
    }
    CHECK(n == 1 && in.y0 >= 198 && CanaryOk(), "a NaN light: the smallest run (%d)", in.y0);
    n = Build(0.0f, -0.5f, &in);
    CHECK(n == 1 && in.y1 == 200 && CanaryOk(), "len 0: clamped (%d)", in.y1);
    CHECK(PvsdBuild(NULL, W, H, PVSD_LEN, PVSD_LEAN, g_work, g_out, &in) == 0 && in.casters == 0, "no mask: nothing");
    CHECK(PvsdBuild(g_body, 8, 8, PVSD_LEN, PVSD_LEAN, g_work, g_out, &in) == 0, "too small: nothing");
    Clear();
    CHECK(Build(PVSD_LEN, PVSD_LEAN, &in) == 0 && in.lit == 0 && in.blobs == 0, "an empty layer: nothing");
    CHECK(PvsdRound(2.5f) == 3 && PvsdRound(-2.5f) == -3 && PvsdRound(-0.4f) == 0 && PvsdRound(0.49f) == 0, "rounding");
}

static void TestTag(void)
{
    unsigned char hdr[128];
    int s;
    memset(hdr, 0, sizeof hdr);
    memcpy(hdr, "DDS ", 4);
    PvlWr32(hdr + 4, 124);
    CHECK(PvsdTagRead(hdr, sizeof hdr) == PVSD_NOREC, "no tag: no record");
    PvlPicTag(hdr, 0x12345678u);
    for (s = 0; s < PVSS_N; ++s) {
        PvsdTagWrite(hdr, s);
        CHECK(PvsdTagRead(hdr, sizeof hdr) == s, "state %d read back", s);
        CHECK(PvlPicStamp(hdr, sizeof hdr, NULL, NULL) == 0x12345678u, "the stamp is kept (state %d)", s);
    }
    PvsdTagWrite(hdr, 99);
    CHECK(PvsdTagRead(hdr, sizeof hdr) == PVSS_UNKNOWN, "a bad state is written as unknown");
    PvlWr32(hdr + 44, 7);
    CHECK(PvsdTagRead(hdr, sizeof hdr) == PVSD_NOREC, "a bad state read: no record");
    PvsdTagWrite(hdr, PVSS_DRAWN);
    CHECK(PvsdTagRead(hdr, 127) == PVSD_NOREC && PvsdTagRead(NULL, 128) == PVSD_NOREC, "a short header: no record");
    hdr[0] = 'X';
    CHECK(PvsdTagRead(hdr, sizeof hdr) == PVSD_NOREC, "not a DDS: no record");
    CHECK(PVSD_TAG == 0x48535650u && !memcmp("PVSH", "\x50\x56\x53\x48", 4), "the tag reads PVSH");
}

static void TestWhy(void)
{
    CHECK(PvsdWhy(0, 1, PVSD_NOREC, 1, 1, 1) == PVSDW_DRAW, "the shipped picture (no record): drawn");
    CHECK(PvsdWhy(0, 1, PVSS_OFF, 1, 1, 1) == PVSDW_DRAW, "taken with Shadows Off: drawn");
    CHECK(PvsdWhy(0, 1, PVSS_NONE, 1, 1, 1) == PVSDW_DRAW, "none in that frame: drawn");
    CHECK(PvsdWhy(0, 1, PVSS_UNKNOWN, 1, 1, 1) == PVSDW_DRAW, "not known: drawn");
    CHECK(PvsdWhy(0, 1, PVSS_DRAWN, 1, 1, 1) == PVSDW_REAL, "the picture has them: not a second one");
    CHECK(PvsdWhy(0, 0, PVSD_NOREC, 1, 1, 1) == PVSDW_OFF, "Shadows Off: none");
    CHECK(PvsdWhy(1, 1, PVSD_NOREC, 1, 1, 1) == PVSDW_FAILED, "failed: none");
    CHECK(PvsdWhy(0, 1, PVSD_NOREC, 0, 0, 1) == PVSDW_NOLAYER, "no layer");
    CHECK(PvsdWhy(0, 1, PVSD_NOREC, 1, 0, 1) == PVSDW_NOBODY, "no body");
    CHECK(PvsdWhy(0, 1, PVSD_NOREC, 1, 2, 0) == PVSDW_MEMORY, "low address space");
    CHECK(PvsdWhy(1, 0, PVSS_DRAWN, 0, 0, 0) == PVSDW_FAILED && PvsdWhy(0, 0, PVSS_DRAWN, 0, 0, 0) == PVSDW_OFF, "the order");
    {
        int i;
        for (i = 0; i < PVSDW_N; ++i) CHECK(kPvsdWhy[i] && strlen(kPvsdWhy[i]) < 120, "reason %d worded", i);
    }
    CHECK(PvsdTf(0) == PVSD_DARK_DEF && PvsdTf(0x00FFFFFFu) == PVSD_DARK_DEF && PvsdTf(0x4B000000u) == 0x4B000000u, "the darkness colour");
}

static void TestDof(void)
{
    int demo;
    for (demo = 0; demo <= 1; ++demo) {  // v3.64 DP364: + the hidden DofCutDemo switch
        CHECK(!PvDofPrevOn(DOF_OFF, 0, demo) && !PvDofPrevOn(DOF_OFF, 1, demo), "Off: no blur anywhere");
        CHECK(PvDofPrevOn(DOF_ALWAYS, 0, demo) && PvDofPrevOn(DOF_ALWAYS, 1, demo), "Always: everywhere");
        CHECK(!PvDofPrevOn(DOF_CUT, 0, demo), "Cut-scenes: none over the gameplay picture of Effects / Film Grain (QA 16)");
        CHECK(!PvDofPrevOn(-1, 1, demo) && !PvDofPrevOn(DOF_MODE_N, 1, demo), "out of range: none");
    }
    CHECK(!PvDofPrevOn(DOF_CUT, 1, 0), "v3.64 DP364 (QA 12): Cut-scenes: no blur on the Depth of Field page either (the default)");
    CHECK(PvDofPrevOn(DOF_CUT, 1, 1), "v3.64 DP364: DofCutDemo=1: the Depth of Field page shows it again (v3.62's rule)");
}

// ---------------------------------------------------------------- the shipped set (the user's 17:33 F7 shot)
static unsigned char *ReadAll(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    unsigned char *b = NULL;
    long sz;
    *n = 0;
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) == 0 && (sz = ftell(f)) > 0 && fseek(f, 0, SEEK_SET) == 0 && (b = (unsigned char *)malloc((size_t)sz)) != NULL) {
        if (fread(b, 1, (size_t)sz, f) == (size_t)sz) *n = (size_t)sz;
        else free(b), b = NULL;
    }
    fclose(f);
    return b;
}
// the picture's body mask, decoded as the game does (dof.inc DofPicHeatMask); NULL: none usable. *rec: its record
static unsigned char *SetMask(const char *pic, PvlU32 *w, PvlU32 *h, int *rec)
{
    char hp[512];
    size_t n = 0, hn = 0;
    unsigned char *d = ReadAll(pic, &n), *heat = NULL, *mask = NULL;
    unsigned int *px = NULL;
    PvlU32 stamp;
    *w = *h = 0, *rec = PVSD_NOREC;
    if (!d) return NULL;
    stamp = PvlPicStamp(d, n, w, h);
    *rec = PvsdTagRead(d, n);
    free(d);
    if (!stamp || !PvlPath(pic, PVLK_HEAT, hp, sizeof hp) || (heat = ReadAll(hp, &hn)) == NULL) return NULL;
    if (PvlCheck(heat, hn, PVLK_HEAT, *w, *h, stamp) == PVLR_OK && (px = (unsigned int *)malloc((size_t)*w * *h * 4)) != NULL &&
        PvlDecode(heat, hn, (unsigned char *)px, (int)(*w * 4)) && (mask = (unsigned char *)malloc((size_t)*w * *h)) != NULL)
        DfpMaskFromHeat(px, (int)*w, (int)*h, mask);
    free(heat), free(px);
    return mask;
}
static const char *const kShipped[] = {
    "..\\staging\\github_release\\sh4-refined\\Install\\SH4Refined_preview_stock.dds",              // the real tree (test\)
    "..\\..\\..\\..\\github_release\\sh4-refined\\Install\\SH4Refined_preview_stock.dds",          // a worker's sandbox\test
    "..\\..\\..\\..\\..\\github_release\\sh4-refined\\Install\\SH4Refined_preview_stock.dds" };
static void TestShipped(void)
{
    PvlU32 w, h;
    int rec, k, n, x, y, inBody = 0, below = 0;
    unsigned char *mask = NULL, *out;
    int *work;
    PvsdInfo in;
    const char *found = NULL;
    for (k = 0; k < (int)(sizeof kShipped / sizeof kShipped[0]) && !mask; ++k)
        if ((mask = SetMask(kShipped[k], &w, &h, &rec)) != NULL) found = kShipped[k];
    if (!mask) {
        printf("(the shipped set was not found: its checks skipped)\n");
        return;
    }
    out = (unsigned char *)malloc((size_t)w * h);
    work = (int *)malloc(PvsdWorkInts((int)w, (int)h) * sizeof(int));
    if (!out || !work) {
        CHECK(0, "memory");
        free(mask), free(out), free(work);
        return;
    }
    n = PvsdBuild(mask, (int)w, (int)h, PVSD_LEN, PVSD_LEAN, work, out, &in);
    CHECK(w == 1280 && h == 720, "the shipped picture 1280x720 (%ux%u)", w, h);
    CHECK(rec == PVSD_NOREC, "the shipped picture has no record (taken with v3.60): treated as no shadows (%d)", rec);
    CHECK(PvsdWhy(0, 1, rec, 1, n, 1) == PVSDW_DRAW, "its shadow is drawn with Shadows On");
    CHECK(n == 1 && in.blobs == 1, "Eileen alone casts (%d casters of %d bodies)", n, in.blobs);
    CHECK(in.footY == 693 && in.bodyH == 377, "her feet on row 693, 377 tall (%d, %d)", in.footY, in.bodyH);
    for (y = 0; y < (int)h; ++y)
        for (x = 0; x < (int)w; ++x) {
            if (!out[(size_t)y * w + x]) continue;
            inBody += mask[(size_t)y * w + x] != 0;
            below += y > 693;
        }
    CHECK(inBody == 0 && below == 0, "none on her, none below her feet (%d, %d)", inBody, below);
    CHECK(in.lit > 2000 && in.x0 >= 589 - 140 && in.x1 <= 692 && in.y0 >= 693 - 60, "beside her feet, to the left, low on the floor "
          "(%d lit, %d..%d x %d..%d)", in.lit, in.x0, in.x1, in.y0, in.y1);
    printf("the shipped set (%s): %d caster(s), %d shadow texels at %d..%d x %d..%d\n", found, n, in.lit, in.x0, in.x1, in.y0, in.y1);
    free(mask), free(out), free(work);
}

static int Dump(const char *pic, const char *outPath)
{
    PvlU32 w, h;
    int rec, n, d;
    unsigned char *mask = SetMask(pic, &w, &h, &rec), *out = NULL;
    int *work = NULL;
    PvsdInfo in;
    FILE *f;
    char tp[600];
    if (!mask) {
        printf("%s: no usable heat layer\n", pic);
        return 1;
    }
    out = (unsigned char *)malloc((size_t)w * h);
    work = (int *)malloc(PvsdWorkInts((int)w, (int)h) * sizeof(int));
    if (!out || !work) return 1;
    n = PvsdBuild(mask, (int)w, (int)h, PVSD_LEN, PVSD_LEAN, work, out, &in);
    f = fopen(outPath, "wb");
    if (!f) return 1;
    fwrite("PVSD", 1, 4, f);
    fwrite(&w, 4, 1, f), fwrite(&h, 4, 1, f), fwrite(&n, 4, 1, f);
    fwrite(out, 1, (size_t)w * h, f);
    fclose(f);
    sprintf(tp, "%s.txt", outPath);
    f = fopen(tp, "w");
    if (!f) return 1;
    // the numbers the composite uses: per Darkness value, the stock copies' alpha byte (ShStockDarkByte) and Soft's c1
    // (ShCompC1), at stage 1's darkness 0x32 and at 0x4B (stage 1 x Playable Eileen's ShadowDarkness 150, the user's)
    fprintf(f, "record %d casters %d lit %d bounds %d %d %d %d foot %d height %d len %.3f lean %.3f\n", rec, n, in.lit, in.x0, in.x1,
            in.y0, in.y1, in.footY, in.bodyH, PVSD_LEN, PVSD_LEAN);
    for (d = 0; d < SH_DARK_N; ++d) {
        const int pct = kShDarkPct[d];
        fprintf(f, "dark %d a32 %u %.6f a4B %u %.6f\n", pct, ShStockDarkByte(0x32, ShDarkD(pct)), ShCompC1(0x32, pct),
                ShStockDarkByte(0x4B, ShDarkD(pct)), ShCompC1(0x4B, pct));
    }
    fclose(f);
    printf("dumped %s (%ux%u, %d caster(s), %d texels) and %s\n", outPath, w, h, n, in.lit, tp);
    free(mask), free(out), free(work);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 4 && !strcmp(argv[1], "--dump")) return Dump(argv[2], argv[3]);
    TestShape();
    TestCasters();
    TestEdges();
    TestTag();
    TestWhy();
    TestDof();
    TestShipped();
    printf("pvshadow_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
