// v3.80 E2: tests src\fxorder_sim.h (the Filter row's screen order and words) and src\fxlook_sim.h (Red Remains,
// Infrared Film: proven shader forms, the constants' range, a few colours through the float model).
// v3.80 E3: + Rust and Memo Sketch (shaders, constants, the stain / paper textures, sample colours) and the strength
// order of all four new looks: further from the game's picture at Low < Medium < High < Ultra. `fxorder_test dump` also
// writes out\rust.raw / out\paper.raw (256 x 256 BGRA) for tools\filter_mockup.py's check.
// Build: test\build_fxorder_test.cmd (run from test\: it reads ..\src\screenfx.inc for the FXF enum)
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../src/ol_words.h"
#include "../src/spiritkey_sim.h"  // kSkTargetFx: Toggle Vision's four visions
#include "../src/post_sim.h"       // PS_* tokens, PsLint, the With tables
#include "../src/fxorder_sim.h"
#include "../src/fxlook_sim.h"

static int fails, checks;
#define CHECK(c, ...) do { ++checks; if (!(c)) { ++fails; printf("FAIL %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// screenfx.inc's enum, as the source writes it (checked below against the file)
enum { FXF_NONE, FXF_CRT, FXF_VIVID, FXF_SEPIA, FXF_OLDFILM, FXF_NV, FXF_NVMONO, FXF_THERMAL, FXF_GHOST,
       FXF_VIGNETTE, FXF_REDREM, FXF_IRFILM, FXF_RUST, FXF_SKETCH, FXF_N };
static const char *const kWords[FX_FILTERS] = { FX_FILTER_WORDS };

// screenfx.inc's [ScreenEffects] Filter read: the last word that matches, case-blind; none = None (kFxStock)
static int Parse(const char *s)
{
    int v;
    for (v = FX_FILTERS - 1; v >= 0 && _stricmp(s, kWords[v]); --v) {}
    return v >= 0 ? v : 0;
}

static void TestEnum(void)
{
    FILE *f = fopen("../src/screenfx.inc", "rb");
    static char src[1 << 20];
    size_t n = 0;
    CHECK(f != NULL, "../src/screenfx.inc readable (run from test\\)");
    if (f) { n = fread(src, 1, sizeof src - 1, f); fclose(f); }
    src[n] = 0;
    CHECK(strstr(src, "enum { FXF_NONE, FXF_CRT, FXF_VIVID, FXF_SEPIA, FXF_OLDFILM, FXF_NV, FXF_NVMONO, FXF_THERMAL, FXF_GHOST,\n"
                      "       FXF_VIGNETTE, FXF_REDREM, FXF_IRFILM, FXF_RUST, FXF_SKETCH, FXF_N };") != NULL,
          "screenfx.inc's FXF enum is this test's (the four new ones appended)");
    CHECK(FXF_N == FX_FILTERS && PP_FILTERS == FX_FILTERS, "14 filters everywhere (FXF_N %d, PP_FILTERS %d)", FXF_N, PP_FILTERS);
}

static void TestOrder(void)
{
    static const char *const kLay[FX_FILTERS] = {  // the layout's Filter values, in their screen order
        OLW_EFFECTS_FILTER_V_NONE, OLW_EFFECTS_FILTER_V_VIVID, OLW_EFFECTS_FILTER_V_VIGNETTE, OLW_EFFECTS_FILTER_V_SEPIA,
        OLW_EFFECTS_FILTER_V_RED_REMAINS, OLW_EFFECTS_FILTER_V_INFRARED_FILM, OLW_EFFECTS_FILTER_V_CRT,
        OLW_EFFECTS_FILTER_V_OLD_FILM, OLW_EFFECTS_FILTER_V_RUST, OLW_EFFECTS_FILTER_V_MEMO_SKETCH,
        OLW_EFFECTS_FILTER_V_NIGHT_VISION, OLW_EFFECTS_FILTER_V_NIGHT_MONO, OLW_EFFECTS_FILTER_V_THERMAL_VISION,
        OLW_EFFECTS_FILTER_V_SPIRIT_VISION };
    int seen[FX_FILTERS] = { 0 }, p, f, i;
    for (p = 0; p < FX_FILTERS; ++p) {
        f = FxOrderAt(p);
        CHECK(f >= 0 && f < FX_FILTERS, "position %d: filter %d in range", p, f);
        if (f >= 0 && f < FX_FILTERS) ++seen[f];
        CHECK(FxOrderPos(f) == p, "position %d -> filter %d -> position %d", p, f, FxOrderPos(f));
        CHECK(!strcmp(OlShow(OLM_EFFECTS_FILTER, kWords[f]), kLay[p]), "position %d shows %s, the layout says %s", p,
              OlShow(OLM_EFFECTS_FILTER, kWords[f]), kLay[p]);
        CHECK((int)strlen(OlShow(OLM_EFFECTS_FILTER, kWords[f])) <= 14, "the screen word %s fits", OlShow(OLM_EFFECTS_FILTER, kWords[f]));
    }
    for (f = 0; f < FX_FILTERS; ++f) CHECK(seen[f] == 1, "filter %d appears once in the order (%d)", f, seen[f]);
    CHECK(FxOrderAt(0) == FXF_NONE, "None first");
    for (i = 1; i < SKV_N; ++i)  // the four specials last, in Toggle Vision's order
        CHECK(FxOrderAt(FX_FILTERS - (SKV_N - 1) + i - 1) == kSkTargetFx[i], "special %d at the end in Toggle Vision's order", i);
    CHECK(FxOrderPos(-1) == 0 && FxOrderPos(FX_FILTERS) == 0 && FxOrderAt(-1) == 0 && FxOrderAt(FX_FILTERS) == 0, "outside: None");
    for (f = 0; f < FX_FILTERS; ++f) {  // one step right then left comes back; 14 steps go round once
        int g = f, k;
        CHECK(FxOrderStep(FxOrderStep(f, 1), -1) == f, "filter %d: right then left", f);
        for (k = 0; k < FX_FILTERS; ++k) g = FxOrderStep(g, 1);
        CHECK(g == f, "filter %d: 14 steps round", f);
    }
    CHECK(FxOrderStep(FXF_NONE, -1) == FXF_GHOST && FxOrderStep(FXF_GHOST, 1) == FXF_NONE, "the list wraps None <-> Spirit Vision");
}

static void TestWords(void)
{
    static const char *const kOld[10] = { "None", "CRT", "Vivid", "Sepia", "Old Film", "Night Vision", "Night Vision Mono",
                                          "Thermal", "Spirit Vision", "Vignette" };  // v3.79's words keep their numbers
    char low[32];
    int f, i;
    for (f = 0; f < 10; ++f) CHECK(!strcmp(kWords[f], kOld[f]), "filter %d stays %s", f, kOld[f]);
    CHECK(!strcmp(kWords[FXF_REDREM], "Red Remains") && !strcmp(kWords[FXF_IRFILM], "Infrared Film") &&
          !strcmp(kWords[FXF_RUST], "Otherworld Rust") && !strcmp(kWords[FXF_SKETCH], "Memo Sketch"), "the four new ini words");
    for (f = 0; f < FX_FILTERS; ++f) {
        CHECK(Parse(kWords[f]) == f, "%s round-trips (%d)", kWords[f], Parse(kWords[f]));
        for (i = 0; kWords[f][i] && i < 31; ++i) low[i] = (char)(kWords[f][i] | 0x20);
        low[i] = 0;
        CHECK(Parse(low) == f, "%s reads case-blind", low);
        CHECK(!strcmp(OlIni(OLM_EFFECTS_FILTER, OlShow(OLM_EFFECTS_FILTER, kWords[f])), kWords[f]), "%s: screen word leads back", kWords[f]);
    }
    CHECK(Parse("Rust") == FXF_NONE, "the screen word Rust is not an ini word (reads None, as any unknown word)");
    CHECK(Parse("Otherworld") == 0 && Parse("") == 0 && Parse("Red") == 0 && Parse("Infrared") == 0, "unknown words read as None");
}

static void TestTables(void)
{
    CHECK(!PpWith(kPpGradeWith, FXF_REDREM) && !PpWith(kPpGradeWith, FXF_IRFILM) && !PpWith(kPpGradeWith, FXF_SKETCH) &&
          PpWith(kPpGradeWith, FXF_RUST), "grading: not under the colour-replacing three, under Rust");
    CHECK(PpWith(kPpBloomWith, FXF_REDREM) && PpWith(kPpBloomWith, FXF_IRFILM) && PpWith(kPpBloomWith, FXF_RUST) &&
          PpWith(kPpBloomWith, FXF_SKETCH), "bloom under the four new ones");
    CHECK(PpWith(kPpLensWith, FXF_REDREM) && PpWith(kPpLensWith, FXF_IRFILM) && PpWith(kPpLensWith, FXF_RUST) &&
          PpWith(kPpLensWith, FXF_SKETCH), "the lens under the four new ones");
}

static void TestLooks(void)
{
    static const float k[2] = { 1.0f, 1.35f };
    float c[8][4], o[3];
    int at, i, r, j;
    const char *why;
    CHECK(PsLint(kPsRedRem, 64, &at, &why) == PSL_OK, "Red Remains: proven forms only (%s at %d)", why, at);
    CHECK(PsLint(kPsIrFilm, 64, &at, &why) == PSL_OK, "Infrared Film: proven forms only (%s at %d)", why, at);
    for (i = 0; i < 2; ++i) {
        FxRrConsts(k[i], c);
        for (r = 0; r < 8; ++r) for (j = 0; j < 4; ++j) CHECK(c[r][j] >= -1.0f && c[r][j] <= 1.0f, "RR k %.2f c%d.%d in -1..1", k[i], r, j);
        FxIrConsts(k[i], c);
        for (r = 0; r < 8; ++r) for (j = 0; j < 4; ++j) CHECK(c[r][j] >= -1.0f && c[r][j] <= 1.0f, "IR k %.2f c%d.%d in -1..1", k[i], r, j);
    }
    {   // Red Remains: a red keeps its colour, grey stays grey, a brown wall and shaded skin go grey
        static const float red[3] = { 0.30f, 0.19f, 0.14f }, wall[3] = { 0.236f, 0.214f, 0.189f }, skin[3] = { 0.147f, 0.119f, 0.102f };
        static const float grey[3] = { 0.5f, 0.5f, 0.5f }, orange[3] = { 0.60f, 0.38f, 0.20f };
        float o2[3];
        FxRrPixel(red, 1.0f, o);
        CHECK(o[0] - o[1] > 0.08f, "RR: the book's red stays (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        FxRrPixel(wall, 1.0f, o);
        CHECK(o[0] - o[1] < 0.01f && o[2] >= o[0], "RR: the wall is a cold grey (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        FxRrPixel(skin, 1.0f, o);
        CHECK(o[0] - o[1] < 0.01f, "RR: shaded skin grey (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        FxRrPixel(grey, 1.0f, o);
        CHECK(o[0] > 0.5f && o[0] < 0.56f && o[2] > o[0], "RR: grey 0.5 a touch lifted and cold (%.3f %.3f)", o[0], o[2]);
        FxRrPixel(orange, 1.0f, o);
        FxRrPixel(orange, 1.35f, o2);
        CHECK(o2[0] - o2[2] > o[0] - o[2], "RR Ultra (v3.80 E3): an orange-red more saturated (%.3f > %.3f)", o2[0] - o2[2], o[0] - o[2]);
        FxRrPixel(red, 1.35f, o2);
        FxRrPixel(red, 1.0f, o);
        CHECK(o2[0] - o2[1] > o[0] - o[1], "RR Ultra: the book's red stronger (%.3f > %.3f)", o2[0] - o2[1], o[0] - o[1]);
        FxRrPixel(wall, 1.35f, o2);
        CHECK(o2[0] - o2[1] < 0.01f, "RR Ultra: the wall still grey (%.3f %.3f)", o2[0], o2[1]);
    }
    {   // Infrared Film: foliage pale and warm, sky darker than the input, white not above 1, shadows teal
        static const float leaf[3] = { 0.25f, 0.40f, 0.15f }, sky[3] = { 0.45f, 0.60f, 0.80f }, dark[3] = { 0.08f, 0.08f, 0.08f };
        static const float white[3] = { 1, 1, 1 };
        FxIrPixel(leaf, 1.0f, o);
        CHECK(o[0] > 0.5f && o[0] > o[1] && o[0] > o[2], "IR: foliage pale pink (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        FxIrPixel(sky, 1.0f, o);
        CHECK(o[2] < 0.5f && o[0] < 0.35f, "IR: the sky goes dark (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        FxIrPixel(dark, 1.0f, o);
        CHECK(o[2] > o[0] && o[1] > o[0], "IR: shadows teal (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        FxIrPixel(white, 1.0f, o);
        CHECK(o[0] <= 1.0f && o[1] < 1.0f && o[2] < 1.0f, "IR: white no brighter (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        FxIrPixel(leaf, 1.35f, o);
        {
            float h[3];
            FxIrPixel(leaf, 1.0f, h);
            CHECK(o[0] > h[0], "IR Ultra: foliage paler still (%.3f > %.3f)", o[0], h[0]);
        }
    }
}

// ---------------------------------------------------------------- v3.80 E3
static void Texel3(unsigned long t, float c[3])
{
    c[0] = (float)(t >> 16 & 255) / 255.0f, c[1] = (float)(t >> 8 & 255) / 255.0f, c[2] = (float)(t & 255) / 255.0f;
}
static void TestRustSketch(void)
{
    static const float k[2] = { 1.0f, 1.35f };
    float c[8][4], o[3], C[3];
    int at, i, r, j, x, y, stained = 0, alphaOk = 1, redBad = 0;
    const char *why;
    float pmax = 0.0f, pmin = 1.0f, seam = 0.0f, inner = 0.0f;
    CHECK(PsLint(kPsRust, 64, &at, &why) == PSL_OK, "Rust: proven forms only (%s at %d)", why, at);
    CHECK(PsLint(kPsSketch, 64, &at, &why) == PSL_OK, "Memo Sketch: proven forms only (%s at %d)", why, at);
    for (i = 0; i < 2; ++i) {
        FxRuConsts(k[i], c);
        for (r = 0; r < 8; ++r) for (j = 0; j < 4; ++j) CHECK(c[r][j] >= -1.0f && c[r][j] <= 1.0f, "Rust k %.2f c%d.%d in -1..1", k[i], r, j);
        FxMsConsts(k[i], c);
        for (r = 0; r < 8; ++r) for (j = 0; j < 4; ++j) CHECK(c[r][j] >= -1.0f && c[r][j] <= 1.0f, "Sketch k %.2f c%d.%d in -1..1", k[i], r, j);
    }
    for (y = 0; y < 256; ++y)
        for (x = 0; x < 256; ++x) {
            const unsigned long t = FxRuTexel(x, y), p = FxMsTexel(x, y);
            float pc[3];
            Texel3(t, C);
            if ((t >> 24) != 255 || (p >> 24) != 255) alphaOk = 0;
            if (C[0] > 0.05f) ++stained;
            if (C[1] > C[0] + 0.004f || C[2] > C[0] + 0.004f) ++redBad;
            Texel3(p, pc);
            for (j = 0; j < 3; ++j) { if (pc[j] > pmax) pmax = pc[j]; if (pc[j] < pmin) pmin = pc[j]; }
        }
    CHECK(alphaOk, "both textures opaque");
    CHECK(!redBad, "every stain texel's red leads (C.r = d / 2; %d do not)", redBad);
    CHECK(stained > 256 * 256 / 20 && stained < 256 * 256 / 2, "the stain covers 5 .. 50 %% of the tile (%.1f %%)", 100.0f * stained / 65536.0f);
    CHECK(pmax <= MS_PAPER_MAX + 0.01f && pmin > 0.30f, "the paper stays a mid beige (%.3f .. %.3f)", pmin, pmax);
    for (y = 0; y < 256; ++y) {  // tileable: the step across the seam (column 255 -> 0) is like a step inside the tile
        float a[3], b[3];
        Texel3(FxRuTexel(255, y), a), Texel3(FxRuTexel(0, y), b);
        seam += (float)fabs(a[0] - b[0]);
        for (x = 0; x < 255; ++x) {
            Texel3(FxRuTexel(x, y), a), Texel3(FxRuTexel(x + 1, y), b);
            inner += (float)fabs(a[0] - b[0]) / 255.0f;
        }
    }
    CHECK(seam < 2.0f * inner, "the stain wraps without a seam (%.2f vs %.2f a column inside)", seam, inner);
    {   // Rust: a lit pixel in the middle is untouched; a dark one in a corner under a stain takes the stain's colour
        static const float lit[3] = { 0.70f, 0.66f, 0.60f }, dark[3] = { 0.06f, 0.06f, 0.07f };
        static const float st[3] = { 0.45f, 0.18f, 0.07f }, clean[3] = { 0, 0, 0 };
        FxRuPixel(lit, st, 0.5f, 1.0f, o);
        CHECK(fabs(o[0] - lit[0]) < 1e-4 && fabs(o[2] - lit[2]) < 1e-4, "Rust: the lit middle stays clean (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        FxRuPixel(dark, st, 0.0f, 1.0f, o);
        CHECK(o[0] > dark[0] + 0.15f && o[0] > o[1] && o[1] > o[2], "Rust: a dark corner rusts (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        FxRuPixel(dark, clean, 0.0f, 1.0f, o);
        CHECK(fabs(o[0] - dark[0]) < 1e-4, "Rust: a clean texel leaves the picture (%.3f)", o[0]);
    }
    {   // Memo Sketch: never above the paper; a line darkens; a dark scene is a darker wash; Ultra darker
        static const float white[3] = { 1, 1, 1 }, black[3] = { 0, 0, 0 }, pp[3] = { 0.65f, 0.59f, 0.48f };
        float o2[3];
        FxMsPixel(0.0f, white, pp, 1.0f, o);
        CHECK(o[0] <= pp[0] + 1e-4 && o[0] > 0.6f, "Sketch: white is the bare paper, no brighter (%.3f)", o[0]);
        FxMsPixel(0.0f, black, pp, 1.0f, o2);
        CHECK(o2[0] < o[0] * 0.6f && o2[0] > 0.2f, "Sketch: black is a grey-brown wash (%.3f)", o2[0]);
        FxMsPixel(1.0f, white, pp, 1.0f, o2);
        CHECK(o2[0] < 0.3f * o[0] + 0.01f && o2[2] < o2[1] && o2[1] < o2[0], "Sketch: a full line is dark brown ink (%.3f %.3f %.3f)", o2[0], o2[1], o2[2]);
        FxMsPixel(0.5f, black, pp, 1.35f, o);
        FxMsPixel(0.5f, black, pp, 1.0f, o2);
        CHECK(o[0] < o2[0], "Sketch Ultra: heavier ink, deeper wash (%.3f < %.3f)", o[0], o2[0]);
    }
}

// The strength order (the user's v3.80 E2 stills: Red Remains' Ultra drew closer to the game than High): the mean distance
// from the game's picture over a spread of colours rises Low < Medium < High < Ultra for every new look. Low / Medium are
// the plain picture laid back at 1 - k (preview.inc PvFsMix), High k 1, Ultra the constants at k 1.35.
static float Dist(int look, const float in[3], int n, float k)
{
    float o[3], C[3];
    Texel3(FxRuTexel((n * 37) & 255, (n * 91) & 255), C);
    switch (look) {
    case 0: FxRrPixel(in, k, o); break;
    case 1: FxIrPixel(in, k, o); break;
    case 2: FxRuPixel(in, C, 0.5f * (float)(n % 5) / 4.0f, k, o); break;
    default: { static const float pp[3] = { 0.65f, 0.59f, 0.48f }; FxMsPixel((float)(n % 4) / 3.0f, in, pp, k, o); break; }
    }
    return (float)(fabs(o[0] - in[0]) + fabs(o[1] - in[1]) + fabs(o[2] - in[2]));
}
static void TestStrengthOrder(void)
{
    static const char *const kName[4] = { "Red Remains", "Infrared Film", "Rust", "Memo Sketch" };
    static const float kLv[4] = { 0.35f, 0.65f, 1.0f, 1.35f };
    int look, lv, n;
    for (look = 0; look < 4; ++look) {
        float d[4] = { 0, 0, 0, 0 };
        for (n = 0; n < 6 * 6 * 6; ++n) {  // a 6 x 6 x 6 colour grid, darks weighted (SH4's pictures are dark)
            float in[3];
            in[0] = (float)(n % 6) / 5.0f, in[1] = (float)(n / 6 % 6) / 5.0f, in[2] = (float)(n / 36) / 5.0f;
            in[0] *= in[0], in[1] *= in[1], in[2] *= in[2];
            for (lv = 0; lv < 4; ++lv)
                d[lv] += lv < 2 ? kLv[lv] * Dist(look, in, n, 1.0f) : Dist(look, in, n, kLv[lv]);
        }
        CHECK(d[0] < d[1] && d[1] < d[2] && d[2] < d[3], "%s: further from the game's picture at each strength (Low %.1f, Medium %.1f, "
              "High %.1f, Ultra %.1f)", kName[look], d[0], d[1], d[2], d[3]);
        printf("strength %-13s Low %6.1f  Medium %6.1f  High %6.1f  Ultra %6.1f\n", kName[look], d[0], d[1], d[2], d[3]);
        CHECK(d[3] > d[2] * 1.02f, "%s: Ultra clearly stronger than High (%.1f vs %.1f)", kName[look], d[3], d[2]);
    }
}

static void Dump(void)
{
    FILE *f = fopen("out\\rust.raw", "wb"), *g = fopen("out\\paper.raw", "wb");
    int x, y;
    for (y = 0; y < 256; ++y)
        for (x = 0; x < 256; ++x) {
            const unsigned long a = FxRuTexel(x, y), b = FxMsTexel(x, y);
            if (f) fwrite(&a, 4, 1, f);
            if (g) fwrite(&b, 4, 1, g);
        }
    if (f) fclose(f);
    if (g) fclose(g);
    printf("dumped out\\rust.raw, out\\paper.raw\n");
}

int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "dump")) Dump();
    TestEnum();
    TestOrder();
    TestWords();
    TestTables();
    TestLooks();
    TestRustSketch();     // v3.80 E3
    TestStrengthOrder();  // v3.80 E3
    printf("fxorder: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
