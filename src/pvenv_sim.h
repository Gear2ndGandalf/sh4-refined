// ================================================================ v3.86 PV: the Environment pages' preview without the filters (pure)
// The user (2025-12-25): "Special effects carry over into our environment sub menu which shouldn't be the case unless fog and
// darkness directly affect those special filters." Effects > Environment and Environment > Fog show the picture plain: no bloom,
// grade, lens, grain, depth of field and no plain filter, whatever the Effects page holds. A special filter (Night Vision / Mono,
// Infrared, Thermal, Spirit Vision) comes back only while the cursor is on a row that changes THAT filter's picture: the fog rows
// draw their fog before the filter, with the filter's own colour and strength (fog_sim.h FogColour, kFogSpecK, kFogCplxSpecK;
// foglit_sim.h kFogLitSpecK; fogwisp_sim.h kWspSpecMul). The rule is the table below, in data. Pure C (no D3D, no game reads):
// included by preview.inc (after layout_sim.h) and by test\pvenv_sim_test.c.
#ifndef PVENV_SIM_H
#define PVENV_SIM_H
#include "layout_sim.h"  // LP_*, OLS_*

// ONE-LINE CHANGE 1, "never a filter here": 0 = both pages always plain (the table is not asked)
#define PVENV_FILTERS 1

enum { PVEF_NONE, PVEF_NV, PVEF_IR, PVEF_THERMAL, PVEF_SPIRIT, PVEF_N };            // the filter, as the table's column (NONE: never shown)
enum { PVER_OTHER, PVER_FOG, PVER_LIT, PVER_COLOUR, PVER_DARK, PVER_N };            // the cursor's row, as the table's line
enum { PVEC_PLAIN, PVEC_SHOWN, PVEC_COMPLEX };                                       // plain; the filter; the filter with Complex Fog On only

static const unsigned char kPvEnv[PVER_N][PVEF_N] = {
    //              none        NV / Mono    Infrared     Thermal      Spirit Vision
    /* other   */ { PVEC_PLAIN, PVEC_PLAIN,  PVEC_PLAIN,  PVEC_PLAIN,  PVEC_PLAIN },    // Vision Duration / Cooldown, Cutscene Filter, Preview, In Cutscenes, Back
    /* fog     */ { PVEC_PLAIN, PVEC_SHOWN,  PVEC_SHOWN,  PVEC_SHOWN,  PVEC_COMPLEX },  // the Fog folder row, Fog, Density, Complex Fog, Ground Fog
    /* lit     */ { PVEC_PLAIN, PVEC_SHOWN,  PVEC_SHOWN,  PVEC_PLAIN,  PVEC_PLAIN },    // Scatter, Wisps (no lamp term under Thermal / Spirit Vision)
    /* colour  */ { PVEC_PLAIN, PVEC_PLAIN,  PVEC_PLAIN,  PVEC_PLAIN,  PVEC_PLAIN },    // the special filters have their own fog colour
    // the user, 2026-12-25: "Yes, ignore Darkness": Thermal is plain here, with post_sim.h DkGate (the test holds the two together)
    /* dark    */ { PVEC_PLAIN, PVEC_PLAIN,  PVEC_PLAIN,  PVEC_PLAIN,  PVEC_SHOWN },    // Darkness: the play rule (DkGate: lifted under the night visions and Thermal)
};
static int PvEnvPage(int lp) { return lp == LP_FXSETUP || lp == LP_FOG; }
// the page the preview belongs to: the one sliding in when it shows a preview (pendFx), else the one shown (an Environment page
// left for a page without a preview stays plain to its last frame)
static int PvEnvLp(int shown, int pending, int pendFx) { return pending >= 0 && pendFx ? pending : shown; }
// the row under the cursor: its source (OLS_*) or, for a folder row, the page it opens
static int PvEnvRowOf(int src, int folderTo)
{
    if (folderTo == LP_FOG) return PVER_FOG;
    switch (src) {
    case OLS_FOG: case OLS_FOGDEN: case OLS_FOGSTYLE: case OLS_FOGGROUND: return PVER_FOG;
    case OLS_FOGSCAT: case OLS_FOGWISP: return PVER_LIT;
    case OLS_FOGCOL: return PVER_COLOUR;
    case OLS_DARK: return PVER_DARK;
    }
    return PVER_OTHER;
}
// 1 = the filter is shown on this row. fogLv: the Fog row (0 Off); complexOn: Complex Fog; dark: the Darkness row (0 Off)
static int PvEnvShows(int row, int filter, int fogLv, int complexOn, int dark)
{
    int c;
    if (!PVENV_FILTERS || row <= PVER_OTHER || row >= PVER_N || filter <= PVEF_NONE || filter >= PVEF_N) return 0;
    if (row == PVER_DARK ? dark <= 0 : fogLv <= 0) return 0;  // (the row's effect is Off: it changes no filter's picture)
    c = kPvEnv[row][filter];
    return c == PVEC_SHOWN || (c == PVEC_COMPLEX && complexOn);
}
#endif
