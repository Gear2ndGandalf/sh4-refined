// ================================================================ v3.81 V2: Item Shine's looks under two world-changing filters
// (pure: no game, no D3D). The user (2026-12-19, decision 10): the enemy bars and Item Shine get their own designs under
// Infrared Vision and Memo Sketch ("both strongly change the world view like Thermal and Spirit Vision"). Item Shine is drawn
// before the scene filter, so every other filter (Night Vision, Night Mono, Thermal, Spirit, Red Remains, Rust...) keeps
// painting today's shine itself (SHT_STOCK: v3.80's sizes, alphas and warm tint exactly).
//   Infrared Vision: a bigger, brighter, pure white glint (the film's white phosphor blooms the light: it must survive the
//                    filter's dark world as the brightest thing on screen).
//   Memo Sketch:     an ink star with a white core: the star and a faint wash drawn as dark sepia ink (alpha-blended, not
//                    added), then a small additive white core in its centre; the paper filter then draws it as ink lines.
// items.inc SpDrawThemed applies it to SparkleFrameC's two points an item (layer 0 the soft glow, 1 the star);
// items_draw.inc SparkleDrawList draws a list additive (ink 0) or as ink (ink 1). test\shtheme_sim_test.c (build_sht_test.cmd).
#ifndef SHTHEME_SIM_H
#define SHTHEME_SIM_H

enum { SHT_STOCK, SHT_IR, SHT_SKETCH, SHT_N };
static const char *const kShtName[SHT_N] = { "the stock shine", "Infrared Vision's white glint", "Memo Sketch's ink star" };

#define SHT_STOCK_TINT 0xFFF0C8u  // v3.80's warm white (items.inc SparkleFrameC)

typedef struct {
    float sizeK[2], alphaK[2];  // the additive pass: [layer 0 glow, 1 star] size x, alpha x
    unsigned tint;              // its colour (0xRRGGBB, additive: the colour carries the strength)
    int ink;                    // 1 = an ink pass first (alpha-blended, darkens the picture)
    float inkSizeK[2], inkA[2]; // the ink pass: size x, alpha x per layer (0 = that layer has no ink)
    unsigned inkRgb;            // the ink's colour
} ShTheme;

static const ShTheme kShTheme[SHT_N] = {
    // stock: v3.80 exactly (one additive pass, the warm tint, sizes and alphas as computed)
    { { 1.0f, 1.0f }, { 1.0f, 1.0f }, SHT_STOCK_TINT, 0, { 0.0f, 0.0f }, { 0.0f, 0.0f }, 0x000000u },
    // Infrared Vision: 1.4 x the glow, 1.35 x the star, alpha x 1.6 / 1.5 (clamped at 1 a point), pure white
    { { 1.4f, 1.35f }, { 1.6f, 1.5f }, 0xFFFFFFu, 0, { 0.0f, 0.0f }, { 0.0f, 0.0f }, 0x000000u },
    // Memo Sketch: the additive pass is the white core only (the glow layer 0.30 x as a faint paper shine, the star
    // 0.42 x its size); the ink: the star 1.15 x (the whole star in dark sepia), the glow a light wash (0.25)
    { { 0.30f, 0.42f }, { 0.35f, 1.0f }, 0xFFFFFFu, 1, { 0.9f, 1.15f }, { 0.25f, 0.95f }, 0x2A1A0Eu },
};

static float ShtSat(float v) { return v > 0.0f ? (v < 1.0f ? v : 1.0f) : 0.0f; }  // (NaN -> 0)
static const ShTheme *ShtGet(int look) { return &kShTheme[look > SHT_STOCK && look < SHT_N ? look : SHT_STOCK]; }

// one point of one pass: pass 0 = the additive pass, 1 = the ink pass; layer 0 glow, 1 star. *size / *alpha in and out
// (the alpha clamped 0..1; a NaN or negative size draws nothing: 0). 1 = draw it, 0 = skip (no ink on that layer: both 0).
static int ShtPoint(int look, int pass, int layer, float *size, float *alpha)
{
    const ShTheme *t = ShtGet(look);
    float ks, ka;
    if (!size || !alpha) return 0;
    layer = layer ? 1 : 0;
    if (pass) {
        if (!t->ink || !(t->inkA[layer] > 0.0f)) {
            *size = *alpha = 0.0f;  // (no ink on this layer: nothing to draw)
            return 0;
        }
        ks = t->inkSizeK[layer], ka = t->inkA[layer];
    } else
        ks = t->sizeK[layer], ka = t->alphaK[layer];
    *size = *size > 0.0f ? *size * ks : 0.0f;
    *alpha = ShtSat(*alpha * ka);
    return *size > 0.0f && *alpha > 0.0f;
}
// the vertex colour (0xAARRGGBB) of a point: additive = the tint x alpha, alpha 255 (v3.80's rule); ink = the ink colour,
// the alpha in the alpha byte (SRCALPHA / INVSRCALPHA)
static unsigned ShtColour(int look, int pass, float alpha)
{
    const ShTheme *t = ShtGet(look);
    const float a = ShtSat(alpha);
    if (pass) return (unsigned)(a * 255.0f + 0.5f) << 24 | (t->inkRgb & 0xFFFFFFu);
    return (unsigned)(((t->tint >> 16) & 0xFF) * a) << 16 | (unsigned)(((t->tint >> 8) & 0xFF) * a) << 8 |
           (unsigned)((t->tint & 0xFF) * a) | 0xFF000000u;
}

#endif
