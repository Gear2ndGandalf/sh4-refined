// fxpage_sim.h - v3.82 FX: which Options pages show the Effects preview backdrop (layout.inc OlFxPage; NOTES_FX A).
// Effects and its children except Shadows (its own preview, shadows.inc ShPageShown). v3.82: + Effects > Setup, where the
// Preview and Darkness rows live (it was left out when v3.80 L0 moved Setup under Effects). Needs layout_sim.h (LP_*).
// test\fx382_test.c checks it against the page tree: exactly Effects plus every page under it but Shadows.
#ifndef FXPAGE_SIM_H
#define FXPAGE_SIM_H
static int OlFxPreviewPage(int lp) { return lp == LP_EFFECTS || lp == LP_GRAIN || lp == LP_DOF || lp == LP_FXSETUP || lp == LP_FOG; }  // v3.84 PAGE: + Environment > Fog
#endif
