// v3.80 E2: the Filter list's words and its screen order (pure; sh4windowmod.c includes it before kFxName; test\fxorder_test.c)
//
// The ini stores a filter by its word, and every table of the dll is indexed by the filter's number (screenfx.inc FXF_*:
// kFxLook, post_sim.h's With tables, the preview's families, the bars' themes, the names). v3.80 appends four filters to
// that enum (Red Remains 10, Infrared Film 11, Otherworld Rust 12, Memo Sketch 13), so no stored word and no table entry
// changes its meaning. The Options row shows the fourteen in family order instead (LAYOUT_380 3.10): None; the colour
// looks; the surface looks; the four special visions last, in Toggle Vision's order (spiritkey_sim.h kSkTargetFx). Only
// the Filter row's step and its value text use the order (FxIn3 / FxGet3 / g_fxFilterIds); everything else keeps the number.
#ifndef FXORDER_SIM_H
#define FXORDER_SIM_H

#define FX_FILTERS 14
// the ini words by filter number (= kFxName[FX_FILTER]; the screen shows OlShow(OLM_EFFECTS_FILTER, word): Night Mono,
// Thermal Vision, Rust)
#define FX_FILTER_WORDS "None", "CRT", "Vivid", "Sepia", "Old Film", "Night Vision", "Night Vision Mono", "Thermal", \
                        "Spirit Vision", "Vignette", "Red Remains", "Infrared Film", "Otherworld Rust", "Memo Sketch"
// the screen order: position -> filter number. None; Vivid, Vignette, Sepia, Red Remains (colour); CRT, Old Film, Rust,
// Memo Sketch (surface); Night Vision, Night Mono, Thermal Vision, Spirit Vision, Infrared Vision (special; v3.81 E1: the
// ini word stays "Infrared Film", number 11)
static const unsigned char kFxOrder[FX_FILTERS] = { 0, 2, 9, 3, 10, 1, 4, 12, 13, 5, 6, 7, 8, 11 };
// filter number -> screen position (0 for a number outside the list: None's place)
static int FxOrderPos(int f)
{
    int p;
    for (p = 0; p < FX_FILTERS; ++p)
        if (kFxOrder[p] == f) return p;
    return 0;
}
// screen position -> filter number (None for a position outside the list)
static int FxOrderAt(int p) { return p >= 0 && p < FX_FILTERS ? kFxOrder[p] : 0; }
// the filter one step left (dir < 0) or right of f in the screen order, wrapping as StepValue does
static int FxOrderStep(int f, int dir)
{
    const int p = FxOrderPos(f);
    return FxOrderAt(dir < 0 ? (p + FX_FILTERS - 1) % FX_FILTERS : (p + 1) % FX_FILTERS);
}

#endif
