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
    if (v < 0 && !_stricmp(s, "Infrared Vision")) return FXF_IRFILM;  // v3.81 E1: the alias (screenfx.inc; no rewrite)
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
        OLW_EFFECTS_FILTER_V_RED_REMAINS, OLW_EFFECTS_FILTER_V_CRT,
        OLW_EFFECTS_FILTER_V_OLD_FILM, OLW_EFFECTS_FILTER_V_RUST, OLW_EFFECTS_FILTER_V_MEMO_SKETCH,
        OLW_EFFECTS_FILTER_V_NIGHT_VISION, OLW_EFFECTS_FILTER_V_NIGHT_MONO, OLW_EFFECTS_FILTER_V_THERMAL_VISION,
        OLW_EFFECTS_FILTER_V_SPIRIT_VISION, OLW_EFFECTS_FILTER_V_INFRARED_VISION };  // v3.81 E1: Infrared Vision last
    int seen[FX_FILTERS] = { 0 }, p, f, i;
    for (p = 0; p < FX_FILTERS; ++p) {
        f = FxOrderAt(p);
        CHECK(f >= 0 && f < FX_FILTERS, "position %d: filter %d in range", p, f);
        if (f >= 0 && f < FX_FILTERS) ++seen[f];
        CHECK(FxOrderPos(f) == p, "position %d -> filter %d -> position %d", p, f, FxOrderPos(f));
        CHECK(!strcmp(OlShow(OLM_EFFECTS_FILTER, kWords[f]), kLay[p]), "position %d shows %s, the layout says %s", p,
              OlShow(OLM_EFFECTS_FILTER, kWords[f]), kLay[p]);
        CHECK((int)strlen(OlShow(OLM_EFFECTS_FILTER, kWords[f])) <= 15, "the screen word %s fits", OlShow(OLM_EFFECTS_FILTER, kWords[f]));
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
    CHECK(FxOrderStep(FXF_NONE, -1) == FXF_IRFILM && FxOrderStep(FXF_IRFILM, 1) == FXF_NONE, "the list wraps None <-> Infrared Vision (v3.81 E1: last)");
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
    CHECK(Parse("Infrared Vision") == FXF_IRFILM && Parse("infrared film") == FXF_IRFILM, "v3.81: Infrared Vision reads as Infrared Film, both words work");
    CHECK(FxOrderAt(FX_FILTERS - 1) == FXF_IRFILM && !strcmp(kWords[FxOrderAt(FX_FILTERS - 1)], "Infrared Film"), "Infrared Vision last, the stored word unchanged");
    CHECK(Parse("Rust") == FXF_NONE,"the screen word Rust is not an ini word (reads None, as any unknown word)");
    CHECK(Parse("Otherworld") == 0 && Parse("") == 0 && Parse("Red") == 0 && Parse("Infrared") == 0, "unknown words read as None");
}

static void TestTables(void)
{
    CHECK(!PpWith(kPpGradeWith, FXF_REDREM) && !PpWith(kPpGradeWith, FXF_IRFILM) && !PpWith(kPpGradeWith, FXF_SKETCH) &&
          PpWith(kPpGradeWith, FXF_RUST), "grading: not under the colour-replacing three, under Rust");
    CHECK(PpWith(kPpBloomWith, FXF_REDREM) && !PpWith(kPpBloomWith, FXF_IRFILM) && PpWith(kPpBloomWith, FXF_RUST) &&
          PpWith(kPpBloomWith, FXF_SKETCH), "bloom under Red Remains / Rust / Memo Sketch, not under Infrared Vision (v3.81 E1: special; its own glow)");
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
        CHECK(fabsf(o[0] - o[1]) < 0.01f && fabsf(o[2] - o[0]) < 0.01f, "RR: the wall is grey (v3.81 E4: neutral, the cold cast went to the ghost) (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        FxRrPixel(skin, 1.0f, o);
        CHECK(o[0] - o[1] < 0.01f, "RR: shaded skin grey (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        FxRrPixel(grey, 1.0f, o);
        CHECK(o[0] > 0.5f && o[0] < 0.56f && fabsf(o[2] - o[0]) < 1e-4f, "RR: grey 0.5 a touch lifted (v3.81 E4: neutral) (%.3f %.3f)", o[0], o[2]);
        FxRrPixel(orange, 1.0f, o);
        FxRrPixel(orange, 1.35f, o2);
        CHECK(o2[0] - o2[2] > o[0] - o[2], "RR Ultra (v3.80 E3): an orange-red more saturated (%.3f > %.3f)", o2[0] - o2[2], o[0] - o[2]);
        FxRrPixel(red, 1.35f, o2);
        FxRrPixel(red, 1.0f, o);
        CHECK(o2[0] - o2[1] > o[0] - o[1], "RR Ultra: the book's red stronger (%.3f > %.3f)", o2[0] - o2[1], o[0] - o[1]);
        FxRrPixel(wall, 1.35f, o2);
        CHECK(o2[0] - o2[1] < 0.01f, "RR Ultra: the wall still grey (%.3f %.3f)", o2[0], o2[1]);
    }
    {   // v3.81 E4: the lifted mask, the red ghost, the heartbeat
        static const float dull[3] = { 0.20f, 0.14f, 0.12f }, red[3] = { 0.30f, 0.19f, 0.14f }, grey[3] = { 0.3f, 0.3f, 0.3f };
        static const float blood[3] = { 0.45f, 0.06f, 0.06f };
        float o2[3], c2[8][4], ph, pmax = 0.0f, pmin = 1.0f, quiet = 0.0f;
        int n, beats = 0, was = 0, ok = 1;
        static const float lamp[3] = { 0.98f, 0.78f, 0.47f };
        FxRrPixel(dull, 1.0f, o);
        CHECK(o[0] - o[1] > 0.008f, "RR E4: a dull brown-red (0.20 / 0.14 / 0.12) keeps a trace (as v3.80; %.3f %.3f)", o[0], o[1]);
        FxRrPixel(lamp, 1.0f, o);
        CHECK(o[0] - o[2] < 0.25f * (lamp[0] - lamp[2]), "RR E4: a yellow lamp shade stays mostly grey (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        FxRrPixel(blood, 1.0f, o);
        CHECK(o[0] > blood[0] * 1.05f && o[1] < 0.03f, "RR E4: clear blood more vivid than the game's (%.3f %.3f)", o[0], o[1]);
        FxRrConsts(1.0f, c2);
        FxRrPixelC(red, grey, c2, o);   // the ghost lands on grey: no red added from it beyond the mask's own
        FxRrPixelC(red, blood, c2, o2); // the ghost lands on blood: its red is added (red only)
        CHECK(o2[0] > o[0] + 0.02f && fabsf(o2[1] - o[1]) < 1e-5f && fabsf(o2[2] - o[2]) < 1e-5f,
              "RR E4: the ghost adds red only (%.3f > %.3f; g %.3f = %.3f)", o2[0], o[0], o2[1], o[1]);
        FxRrPixelC(grey, blood, c2, o);
        CHECK(fabsf(o[0] - o[1]) < 0.03f, "RR E4: no ghost outside the mask (%.3f %.3f)", o[0], o[1]);
        for (i = 0; i < 2; ++i) {   // the beat keeps every constant in -1..1 and only lifts
            float cb[8][4];
            FxRrConsts(k[i], c2), FxRrConsts(k[i], cb), FxRrBeat(cb, 1.0f);
            for (r = 0; r < 8; ++r) for (j = 0; j < 4; ++j) {
                if (cb[r][j] < -1.0f || cb[r][j] > 1.0f || cb[r][j] < c2[r][j] - 1e-6f) ok = 0;
            }
        }
        CHECK(ok, "RR E4: the beat's constants in -1..1, never below the calm ones");
        FxRrConsts(1.0f, c2), FxRrBeat(c2, 1.0f);
        FxRrPixelC(red, red, c2, o2);
        FxRrPixel(red, 1.0f, o);
        CHECK(o2[0] > o[0] + 0.02f, "RR E4: a beat makes the red stand out (%.3f > %.3f)", o2[0], o[0]);
        FxRrPixelC(grey, grey, c2, o2);
        CHECK(fabsf(o2[0] - o2[1]) < 1e-4f, "RR E4: the beat leaves grey grey (%.3f %.3f)", o2[0], o2[1]);
        CHECK(fabsf(RrBpm(100.0f, 100.0f) - 60.0f) < 1e-3f && fabsf(RrBpm(5.0f, 100.0f) - 110.0f) < 1e-3f &&
              RrBpm(30.0f, 100.0f) > 60.0f && RrBpm(30.0f, 100.0f) < 110.0f && RrBpm(0, 0) == 60.0f && RrBpm(50, -1) == 60.0f &&
              RrBpm(500.0f, 100.0f) == 60.0f, "RR E4: 60 bpm calm, 110 near death, insane HP pairs calm");
        for (n = 0, ph = 0.0f; n < 60 * 10; ++n) {  // 10 s at 60 fps, 60 bpm: 10 lub peaks, bounded, quiet between
            const float p = RrPulse(ph);
            if (p > pmax) pmax = p;
            if (p < pmin) pmin = p;
            if (p > 0.9f && !was) ++beats;
            was = p > 0.9f;
            if (ph > 0.45f && p > quiet) quiet = p;
            ph = RrStep(ph, 1.0f / 60.0f, 60.0f);
        }
        CHECK(beats == 10 && pmax <= 1.0f && pmin >= 0.0f && quiet == 0.0f, "RR E4: one lub-dub a second (%d beats, %.2f .. %.2f, "
              "rest %.2f)", beats, pmin, pmax, quiet);
        CHECK(RrStep(0.9f, 5.0f, 60.0f) < 0.16f && RrStep(0.5f, -1.0f, 60.0f) == 0.5f, "RR E4: a hitch steps 0.25 s at most");
        CHECK(PsLint(kPsRedRem, 64, &at, &why) == PSL_OK && kPsRedRem[4] == (0xB00F0000u | 1), "RR E4: two stages, proven forms");
    }
    {   // Infrared Film: foliage pale and warm, sky darker than the input, white not above 1, shadows teal
        static const float leaf[3] = { 0.25f, 0.40f, 0.15f }, dark[3] = { 0.08f, 0.08f, 0.08f };
        // v3.81 E2: Infrared Vision: a grey-white reflectance picture (the IR weights, the lamp's lift, the highlights' shine)
        static const float white[3] = { 1, 1, 1 }, water[3] = { 0.10f, 0.20f, 0.45f }, wet[3] = { 0.65f, 0.65f, 0.65f };
        static const float mid[3] = { 0.55f, 0.55f, 0.55f };
        float h[3];
        FxIrPixel(leaf, 1.0f, o);
        CHECK(o[0] > 0.45f && fabsf(o[0] - o[2]) < 0.06f && o[2] > o[0], "IR: foliage bright grey-white, cool (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        FxIrPixel(water, 1.0f, h);
        CHECK(h[1] < o[1] && h[1] < 0.35f, "IR: blue water darker than foliage (%.3f < %.3f)", h[1], o[1]);
        FxIrPixel(dark, 1.0f, o);
        CHECK(o[1] < 0.2f && fabsf(o[0] - o[2]) < 0.03f, "IR: shadows stay dark and grey (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        FxIrPixel(white, 1.0f, o);
        CHECK(o[0] >= 0.99f && o[1] >= 0.99f && o[2] >= 0.99f, "IR: white stays white (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        FxIrPixel(wet, 1.0f, o);
        FxIrPixel(mid, 1.0f, h);
        CHECK(o[1] - h[1] > 0.12f, "IR: a wet highlight shines back (0.65 -> %.3f, 0.55 -> %.3f)", o[1], h[1]);
        for (i = 0, r = 1; i < 20; ++i) {  // monotonic in the grey level (no banding inversion)
            const float a[3] = { i / 20.0f, i / 20.0f, i / 20.0f }, b[3] = { (i + 1) / 20.0f, (i + 1) / 20.0f, (i + 1) / 20.0f };
            float oa[3], ob[3];
            FxIrPixel(a, 1.0f, oa), FxIrPixel(b, 1.0f, ob);
            if (ob[1] < oa[1]) r = 0;
        }
        CHECK(r, "IR: brighter in -> brighter out");
        FxIrPixel(leaf, 1.35f, o);
        FxIrPixel(leaf, 1.0f, h);
        CHECK(o[1] > h[1], "IR Ultra: the lamp lifts more (%.3f > %.3f)", o[1], h[1]);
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
            if (C[0] < 0.35f) ++stained;  // v3.81 E4: pits deep enough to let rust through on a flat dark surface
            if (fabsf(C[1] - C[0]) > 1e-6f || fabsf(C[2] - C[0]) > 1e-6f) ++redBad;  // the pits are grey
            Texel3(p, pc);
            for (j = 0; j < 3; ++j) { if (pc[j] > pmax) pmax = pc[j]; if (pc[j] < pmin) pmin = pc[j]; }
        }
    CHECK(alphaOk, "both textures opaque");
    CHECK(!redBad, "v3.81 E4: every pit texel grey (%d are not)", redBad);
    CHECK(stained > 256 * 256 / 20 && stained < 256 * 256 / 2, "v3.81 E4: deep pits 5 .. 50 %% of the tile (%.1f %%)", 100.0f * stained / 65536.0f);
    {   // v3.81 E4: no blob: the pits' largest feature is small (autocorrelation at 16 texels, ~5 px on screen, is weak)
        double m = 0, v = 0, cv = 0;
        for (y = 0; y < 256; ++y) for (x = 0; x < 256; ++x) m += FxRuPit(x, y);
        m /= 65536.0;
        for (y = 0; y < 256; ++y) for (x = 0; x < 256; ++x) {
            const double a = FxRuPit(x, y) - m, b = FxRuPit((x + 16) & 255, y) - m;
            v += a * a, cv += a * b;
        }
        CHECK(cv / v < 0.5, "v3.81 E4: the pits are fine grain, not blobs (correlation at 16 texels %.2f)", cv / v);
    }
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
    {   // v3.81 E4: Rust corrodes the picture: lamps stay clean, dark edges rust, texture and light survive, no flat colour
        static const float lit[3] = { 0.85f, 0.82f, 0.78f }, dark[3] = { 0.12f, 0.12f, 0.13f }, dark2[3] = { 0.06f, 0.06f, 0.065f };
        static const float blue[3] = { 0.10f, 0.14f, 0.30f };
        float o2[3], o3[3];
        FxRuPixel(1.0f, 1.0f, lit, 0.5f, 1.0f, o);
        CHECK(fabsf(o[0] - lit[0]) < 0.12f && fabsf(o[2] - lit[2]) < 0.20f, "Rust: a lit edge stays nearly clean (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        FxRuPixel(0.0f, 0.0f, lit, 0.5f, 1.0f, o);
        CHECK(fabsf(o[0] - lit[0]) < 1e-4f, "Rust: a lit flat surface is untouched (%.3f)", o[0]);
        FxRuPixel(1.0f, 0.0f, dark, 0.5f, 1.0f, o);
        CHECK(o[0] > o[1] * 1.4f && o[1] > o[2] * 1.4f, "Rust: a dark edge rusts brown (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        FxRuPixel(1.0f, 0.0f, dark2, 0.5f, 1.0f, o2);
        CHECK(o2[0] < o[0], "Rust: a darker texel stays darker (the picture's light shows through: %.3f < %.3f)", o2[0], o[0]);
        FxRuPixel(0.0f, 0.0f, dark, 0.15f, 1.0f, o2);
        FxRuPixel(0.0f, 0.0f, dark, 0.85f, 1.0f, o3);
        CHECK(o2[0] - o2[2] > o3[0] - o3[2] + 0.01f && fabsf(o3[0] - dark[0]) < 0.01f,
              "Rust: the pits break flat darks into grain (deep %.3f, shallow %.3f)", o2[0] - o2[2], o3[0] - o3[2]);
        FxRuPixel(0.0f, 1.0f, dark, 0.5f, 1.0f, o2);
        FxRuPixel(0.0f, 0.0f, dark, 0.5f, 1.0f, o3);
        CHECK(o2[0] - o2[2] > o3[0] - o3[2] + 0.01f, "Rust: it runs off below an edge (%.3f > %.3f)", o2[0] - o2[2], o3[0] - o3[2]);
        FxRuPixel(1.0f, 1.0f, blue, 0.0f, 1.35f, o);
        CHECK(o[0] < 0.5f && o[0] + o[1] + o[2] < 3.0f * (blue[0] + blue[1] + blue[2]) * 1.2f,
              "Rust: full rust keeps the picture's brightness, no bright paint (%.3f %.3f %.3f)", o[0], o[1], o[2]);
        FxRuPixel(1.0f, 0.0f, dark, 0.5f, 1.35f, o2);
        FxRuPixel(1.0f, 0.0f, dark, 0.5f, 1.0f, o3);
        FxRuPixel(0.0f, 0.0f, dark, 0.4f, 1.35f, o);
        FxRuPixel(0.0f, 0.0f, dark, 0.4f, 1.0f, o2);
        CHECK(o[0] - o[2] > o2[0] - o2[2], "Rust Ultra: further into the flat darks (%.3f > %.3f)", o[0] - o[2], o2[0] - o2[2]);
        CHECK(PsLint(kPsRust, 64, &at, &why) == PSL_OK && kPsRust[8] == (0xB00F0000u | 3), "Rust E4: four stages, proven forms");
    }
    {   // Memo Sketch: never above the paper; a line darkens; a dark scene is a darker wash
        static const float white[3] = { 1, 1, 1 }, black[3] = { 0, 0, 0 }, pp[3] = { 0.65f, 0.59f, 0.48f };
        float o2[3], o3[3];
        FxMsPixel(0.0f, white, pp, 1.0f, o);
        CHECK(o[0] <= pp[0] + 1e-4 && o[0] > 0.6f, "Sketch: white is the bare paper, no brighter (%.3f)", o[0]);
        FxMsPixel(0.0f, black, pp, 1.0f, o2);
        CHECK(o2[0] < o[0] * 0.6f && o2[0] > 0.2f, "Sketch: black is a grey-brown wash (%.3f)", o2[0]);
        FxMsPixel(1.0f, white, pp, 1.0f, o2);
        CHECK(o2[0] < 0.3f * o[0] + 0.01f && o2[2] < o2[1] && o2[1] < o2[0], "Sketch: a full line is dark brown ink (%.3f %.3f %.3f)", o2[0], o2[1], o2[2]);
        // v3.81 E4: Ultra = High stronger: the paper never darker, the line darker against it, the ink still brown
        for (i = 0, r = 1; i <= 20; ++i) {
            const float g[3] = { i / 20.0f, i / 20.0f, i / 20.0f };
            FxMsPixel(0.0f, g, pp, 1.35f, o), FxMsPixel(0.0f, g, pp, 1.0f, o2);
            if (o[0] < o2[0] - 1e-5f) r = 0;
        }
        CHECK(r, "Sketch Ultra: the paper / wash never darker than High's at any grey");
        FxMsPixel(1.0f, black, pp, 1.35f, o), FxMsPixel(0.0f, black, pp, 1.35f, o2);
        FxMsPixel(1.0f, black, pp, 1.0f, o3), FxMsPixel(0.0f, black, pp, 1.0f, C);
        CHECK(o[0] / o2[0] < o3[0] / C[0], "Sketch Ultra: a line darker against its paper (%.3f < %.3f)", o[0] / o2[0], o3[0] / C[0]);
        FxMsConsts(1.35f, c);
        CHECK(c[2][0] < c[2][1] && c[2][1] < c[2][2] && c[2][2] < 1.0f, "Sketch Ultra: the ink brown, below 1 (%.3f %.3f %.3f)",
              c[2][0], c[2][1], c[2][2]);
        CHECK(c[3][0] > 0.05f, "Sketch Ultra: the paper grain is on (%.3f)", c[3][0]);
        FxMsConsts(1.0f, c);
        CHECK(c[3][0] == 0.0f && fabsf(c[1][0] - 0.5f) < 1e-6f && fabsf(c[2][0] - MS_INK_R) < 1e-6f, "Sketch High: v3.80's High exactly");
        FxMsPixelN(0.0f, white, pp, 0.0f, 1.35f, o), FxMsPixelN(0.0f, white, pp, 1.0f, 1.35f, o2);
        FxMsPixelN(0.0f, white, pp, 0.5f, 1.35f, o3);
        CHECK(o2[0] - o[0] > 0.05f && fabsf(o3[0] - pp[0]) < 0.01f, "Sketch Ultra: grain around the paper's own mean (%.3f .. %.3f, mean %.3f)",
              o[0], o2[0], o3[0]);
        CHECK(PsLint(kPsSketch, 64, &at, &why) == PSL_OK, "Sketch E4: proven forms (%s at %d)", why, at);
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
    case 2: FxRuPixel((float)(n % 4) / 3.0f, (float)(n % 3) / 2.0f, in, C[0], k, o); break;  // v3.81 E4: mask, run-off, pits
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

// v3.83 FL (E2): the paper has no foxing blotches (no lattice of darker blobs), and Ultra's edges reach darker steps
static void TestSketchFar(void)
{
    // Spirit Vision's own constants (screenfx.inc GV_LIFT / GV_THRESH; Memo Sketch's Ultra: x MS_THRESH_U, + MS_LIFT2_U)
    const float L = 0.35f, T = 0.20f, Tu = T * MS_THRESH_U, T382 = T * 0.75f;
    double bm[8][8] = { { 0 } }, mean = 0, lo = 1e9, hi = -1e9;
    int x, y, i, j;
    for (y = 0; y < 256; ++y)
        for (x = 0; x < 256; ++x) {
            float p[3];
            FxMsPaper(x, y, p);
            bm[y >> 5][x >> 5] += (0.299 * p[0] + 0.587 * p[1] + 0.114 * p[2]) / 1024.0;
        }
    for (i = 0; i < 8; ++i) for (j = 0; j < 8; ++j) { mean += bm[i][j] / 64.0; if (bm[i][j] < lo) lo = bm[i][j]; if (bm[i][j] > hi) hi = bm[i][j]; }
    // v3.82's foxing made 32 x 32 blocks differ by 6.4 % of the mean (blobs at its 4 x 4 lattice); fibres and grain alone: 1.15 %
    CHECK((hi - lo) / mean < 0.015, "v3.83 FL: the paper's 32-texel blocks within 1.5 %% (%.2f %%): no foxing blotches", 100.0 * (hi - lo) / mean);
    // far, dark steps: none drew at v3.82's Ultra; now they do
    CHECK(FxMsLineStep(0.05f, 0.10f, L, 0, T382) < 0.05f && FxMsLineStep(0.05f, 0.10f, L, MS_LIFT2_U, Tu) > 0.95f, "a 0.05 -> 0.10 step: no line -> a full line");
    CHECK(FxMsLineStep(0.10f, 0.15f, L, 0, T382) < 0.05f && FxMsLineStep(0.10f, 0.15f, L, MS_LIFT2_U, Tu) > 0.95f, "a 0.10 -> 0.15 step: no line -> a full line");
    CHECK(FxMsLineStep(0.08f, 0.12f, L, 0, T382) < 0.05f && FxMsLineStep(0.08f, 0.12f, L, MS_LIFT2_U, Tu) > 0.5f, "a 0.08 -> 0.12 step: no line -> a line");
    CHECK(FxMsLineStep(0.03f, 0.06f, L, MS_LIFT2_U, Tu) > 0.1f, "a 0.03 -> 0.06 step (near black) starts to draw");
    // the dither / grain of a dark frame draws nothing (2 .. 3 / 255 steps)
    for (i = 0; i < 40; ++i) {
        const float a = 0.005f * (float)i;
        CHECK(FxMsLineStep(a, a + 3.0f / 255.0f, L, MS_LIFT2_U, Tu) == 0.0f, "a 3 / 255 step at %.3f draws no line", a);
    }
    // near, plain steps still draw
    CHECK(FxMsLineStep(0.15f, 0.22f, L, MS_LIFT2_U, Tu) > 0.95f && FxMsLineStep(0.30f, 0.38f, L, MS_LIFT2_U, Tu) > 0.95f, "near steps still draw");
    CHECK(FxMsLineStep(0.40f, 0.50f, L, MS_LIFT2_U, Tu) > 0.5f, "a mid step 0.4 -> 0.5 still draws");
    CHECK(FxMsLineStep(0.10f, 0.15f, L, 0, T) == 0.0f, "Spirit Vision's own constants unchanged (no line at 0.10 -> 0.15)");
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
    TestSketchFar();      // v3.83 FL (E2)
    printf("fxorder: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
