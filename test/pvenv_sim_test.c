// v3.86 PV: src\pvenv_sim.h: which filter the Environment pages' preview shows: every row x filter x fog / Complex / Darkness
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include "../src/layout_sim.h"
#include "../src/fxpage_sim.h"
#include "../src/post_sim.h"
#include "../src/pvenv_sim.h"
static int g_n, g_fail;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static int RowSrc(int src) { return PvEnvRowOf(src, -1); }
int main(void)
{
    static const int kPlain[] = { OLS_SPDUR, OLS_SPCOOL, OLS_CUT, OLS_PREVIEW, OLS_FOGCUT, OLS_NONE };
    static const int kFog[] = { OLS_FOG, OLS_FOGDEN, OLS_FOGSTYLE, OLS_FOGGROUND };
    static const int kDkF[PVEF_N] = { 0, VG_F_NV, VG_F_IR, DK_F_THERMAL, 8 };  // a Filter id of each column (post_sim.h's numbers)
    int lp, i, f, lv, cx, dk, r;
    for (lp = 0; lp < LP_MAX; ++lp) {
        CHECK(PvEnvPage(lp) == (lp == LP_FXSETUP || lp == LP_FOG), "the two Environment pages only (page %d)", lp);
        CHECK(!PvEnvPage(lp) || OlFxPreviewPage(lp), "an Environment page shows the preview (page %d)", lp);
    }
    CHECK(PvEnvLp(LP_FXSETUP, -1, 0) == LP_FXSETUP && PvEnvLp(LP_EFFECTS, LP_FXSETUP, 1) == LP_FXSETUP && PvEnvLp(LP_FOG, LP_FXSETUP, 1) == LP_FXSETUP &&
          PvEnvLp(LP_FXSETUP, LP_SOUND, 0) == LP_FXSETUP && PvEnvLp(LP_EFFECTS, LP_SOUND, 0) == LP_EFFECTS, "the page the preview belongs to while one slides");
    CHECK(PvEnvRowOf(OLS_NONE, LP_FOG) == PVER_FOG && PvEnvRowOf(OLS_NONE, LP_SHADOWS) == PVER_OTHER, "the Fog folder row is a fog row");
    for (i = 0; i < (int)(sizeof kPlain / sizeof *kPlain); ++i) CHECK(RowSrc(kPlain[i]) == PVER_OTHER, "a plain row %d", i);
    for (i = 0; i < (int)(sizeof kFog / sizeof *kFog); ++i) CHECK(RowSrc(kFog[i]) == PVER_FOG, "a fog row %d", i);
    CHECK(RowSrc(OLS_FOGSCAT) == PVER_LIT && RowSrc(OLS_FOGWISP) == PVER_LIT && RowSrc(OLS_FOGCOL) == PVER_COLOUR && RowSrc(OLS_DARK) == PVER_DARK,
          "Scatter, Wisps, Colour, Darkness");
    for (r = -1; r <= PVER_N; ++r)
        for (f = -1; f <= PVEF_N; ++f)
            for (lv = 0; lv < 6; ++lv)
                for (cx = 0; cx < 2; ++cx)
                    for (dk = 0; dk < 4; ++dk) {
                        int want = 0;
                        if (r == PVER_FOG && lv) want = f == PVEF_NV || f == PVEF_IR || f == PVEF_THERMAL || (f == PVEF_SPIRIT && cx);
                        if (r == PVER_LIT && lv) want = f == PVEF_NV || f == PVEF_IR;
                        if (r == PVER_DARK && dk) want = f == PVEF_SPIRIT;
                        CHECK(PvEnvShows(r, f, lv, cx, dk) == want, "row %d filter %d fog %d complex %d dark %d", r, f, lv, cx, dk);
                    }
    // the plain filters and Memo Sketch have the column NONE: never shown. The Darkness row shows no filter that lifts the darkness
    for (r = 0; r < PVER_N; ++r) CHECK(kPvEnv[r][PVEF_NONE] == PVEC_PLAIN, "no plain filter on row %d", r);
    for (f = 1; f < PVEF_N; ++f)
        CHECK(!PvEnvShows(PVER_DARK, f, 5, 1, 3) || DkGate(kDkF[f]), "the Darkness row shows only a filter that keeps the darkness (%d)", f);
    CHECK(!DkGate(DK_F_THERMAL) && kPvEnv[PVER_DARK][PVEF_THERMAL] == PVEC_PLAIN, "Thermal ignores Darkness: play and the page agree");
    printf("%s: %d checks, %d failed\n", g_fail ? "FAILED" : "PASS", g_n, g_fail);
    return g_fail != 0;
}
