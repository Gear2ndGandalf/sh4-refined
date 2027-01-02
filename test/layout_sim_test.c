// v3.54 OL34: native test of src\layout_sim.h (test\build_layout_test.cmd), the Options layout of rounds R3 + R4.
// v3.55 OL56: every check runs for both layouts: StockMoves=1 (R5: every stock row on its plan page) and StockMoves=0
// (v3.54's interim layout), plus an exact check of each one.
// 1. The page tree (PLAN section 6): six top pages in the cycle (LP_N 6: not 4 or 7), the ids of the plan's table, every
//    hidden page's parent a page and its slot (id mod 3) not its parent's, every hidden page reachable from a top page
//    through exactly one folder (or combo) row of its parent, at most three levels (Controls > Camera > Steering), the
//    ids 14 / 17 / 20 the folder pages that took them (v3.64 OL364: 20 = Powers > Spirit Key; no id is free); no row opens a top page (the Sound page, v3.52's LP_SND, is top page 3: never hidden).
// 2. Back / Exit: every hidden page ends with Back (its line "Back to <parent>."), every top page with Exit, no other row
//    of either kind; at most 11 rows a page (PLAN section 4), 11 only on the pages the fallbacks name (StockMoves=0), at
//    most 10 with StockMoves=1 (PLAN section 5); the last row ends above the description (y 360).
// 3. The row placement against the plan (layout_data.py through ol_words.h's OL_PLAN_*): every plan row but Back / Exit
//    placed exactly once; every row's key is a plan row; a row on its plan page in the plan's order; a row on another
//    page only as a listed interim place (StockMoves=0 only), each listed place used; a folder row where the plan has a
//    folder, a value row where it has a value; each source used once; the titles the plan's (one listed rename with
//    StockMoves=0), "Parent > Page" within 28 characters; the new texts fit the MSG_V54 + MSG_V55 pool (192).
// 4. v3.55 OL56, exact: with StockMoves=1 every live page IS its plan page (the same rows in the same order, the same kinds,
//    each folder opening the plan's page, Back / Exit last); with StockMoves=0 every page is v3.54's interim page (the
//    table below, from staging/v354_layout/PLAN.md "The pages").
// 5. v3.65 RZ365A (V365_LAYOUT.md L365-0 .. L365-7, staging/v365_rando/DESIGN.md sections 8 and 10): LP_MAX 38 (ids 22 .. 37,
//    each id's slot apart from its parent's, the group pages the fourth level), the plan's totals (38 pages, 287 rows),
//    Monsters 11 rows (the page maximum), Combat 8, Items 8, Randomizer 10; every weight row's arg (weights_sim.h WT_ARG_*)
//    once, its ini key the entry's (WtKey), Supply Weights' labels the Item Types' ones (they share the label ids); the
//    action row (Roll Now; v3.77.1: no Roll Weights rows) and both One Weapon Mode rows placed once; the pool, the fixed lines.
// Usage: out\layout_sim_test.exe
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/layout_sim.h"
#include "../src/hudset_fwd.h"  // v3.86 U6: HUDR_* (the ten HUD sources stand in their order)
#include "../src/weights_sim.h"  // v3.65 RZ365A: WT_ARG_*, WtArgList, WtKey (the weight rows' args)

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

typedef struct { const char *id, *title, *parent; } PlanPage;
typedef struct { const char *page, *name; char kind; const char *opens; } PlanRow;
#define PP_X(i, t, p) { i, t, p },
#define PR_X(p, n, k, o) { p, n, k, o },
#define PT_X(i) i,
static const PlanPage kPlanPages[] = { OL_PLAN_PAGES(PP_X) };
static const PlanRow kPlanRows[] = { OL_PLAN_ROWS(PR_X) };
static const char *const kPlanTop[] = { OL_PLAN_TOP(PT_X) };
#define NPP ((int)(sizeof kPlanPages / sizeof kPlanPages[0]))
#define NPR ((int)(sizeof kPlanRows / sizeof kPlanRows[0]))
#define NPT ((int)(sizeof kPlanTop / sizeof kPlanTop[0]))
#define OL_POOL 432  // v3.94.0 MENU: 400 -> 432; layout.inc OL4_N. v3.91 LANT: + MSG_V91 + 0 .. 31 (368 -> 400). v3.81.1: + MSG_V64 + 0 .. 111 (256 -> 368)
#include "ol4_extra.h"  // v3.84 PAGE: the distinct strings the other units pool (tools\ol4_budget.py --write); replaces OL_EXTRA (a count of OLW names, no dedup: 371 > 368 although the real pool dedups)

static int PlanPageIx(const char *id)
{
    int i;
    for (i = 0; id && i < NPP; ++i)
        if (!strcmp(kPlanPages[i].id, id)) return i;
    return -1;
}
static int PlanRowIx(const char *page, const char *name)
{
    int i;
    for (i = 0; page && name && i < NPR; ++i)
        if (!strcmp(kPlanRows[i].page, page) && !strcmp(kPlanRows[i].name, name)) return i;
    return -1;
}
static int LiveOfPlan(const char *id)  // the live page that stands for plan page id
{
    int lp;
    for (lp = 0; lp < LP_MAX; ++lp)
        if (kOlPage[lp].plan && id && !strcmp(kOlPage[lp].plan, id)) return lp;
    return -1;
}
static const char *Leaf(const char *t)
{
    const char *s = strstr(t, " > ");
    return s ? s + 3 : t;
}
static int Renamed(int moves, const char *pp, const char *pn, const char *now)
{
    int i;
    if (moves) return 0;  // v3.55 OL56: the renames are the fallbacks' (StockMoves=0)
    for (i = 0; i < OL_RENAME_N; ++i)
        if (!strcmp(kOlRenames[i].pp, pp) && !strcmp(kOlRenames[i].pn, pn) && !strcmp(kOlRenames[i].now, now)) return 1;
    return 0;
}
#define ROW(lp, r) OlRowNth(kOlPage[lp].rows, moves, r)
#define OL_DYN_PAGE(lp) ((lp) >= LP_YCONTENT && (lp) <= LP_PRESETS_MORE)  // v3.73: the four dynamic pages (11 rows each)

static void TestTree(int moves)
{
    int lp, top, i;
    CHECK(LP_N == 6 && LP_N % 3 != 1 && LP_MAX == 50, "the cycle: LP_N %d, LP_MAX %d", LP_N, LP_MAX);  // v3.73: 43 (+ More Packs, Presets, More Presets)  // v3.69: 40 (+ Wide Screen, Your Content)  // v3.65 RZ365A: 38 (was 22)
    CHECK(NPT == LP_N, "the plan's cycle has %d pages", NPT);
    for (top = 0; top < LP_N && top < NPT; ++top) {
        CHECK(kOlPage[top].parent == -1 && kOlPage[top].plan && !strcmp(kOlPage[top].plan, kPlanTop[top]),
              "top page %d is the plan's %s (%s)", top, kPlanTop[top], kOlPage[top].plan ? kOlPage[top].plan : "-");
    }
    // PLAN section 6's id table
    {
        static const struct { int id; const char *plan; int parent; } kIds[] = {
            { 6, "subtitles", 2 }, { 7, "pause", 2 }, { 8, "grain", 4 }, { 9, "shadows", 4 }, { 10, "player", 5 }, { 11, "camera", 1 },
            { 12, "room302", 1 }, { 13, "combat", 5 }, { 14, "dof", 4 } /* v3.58 PV358 */, { 15, "enemies", 5 }, { 16, "items", 5 }, { 18, "powers", 5 }, { 19, "rando", 5 },
            { 21, "steering", 11 }, { 17, "henrybody", 12 } /* v3.62 HY362 */, { 20, "setup", 4 } /* v3.80 L0: Effects > Setup */,
            // v3.80 L0: Chances > Item Rarity, and the 15 unused ids (Back only; LAYOUT_380 section 2)
            { 23, "free23", 5 } /* v3.106.0 CHP: was Item Rarity */, { 22, "healthbars", 27 } /* v3.83 HB; v3.86 U6: under HUD (was Interface, 2) */, { 24, "fog", 20 } /* v3.84 PAGE: Environment > Fog */, { 25, "eileenbody", 12 } /* v3.94.0 MENU */, { 26, "free26", 5 }, { 27, "hud", 2 } /* v3.86 U6: Interface > HUD */,
            { 28, "hudcolours", 27 } /* v3.86 U6: HUD > Colours */, { 29, "free29", 5 }, { 30, "free30", 5 }, { 31, "hdpictures", 38 } /* v4.7.0 HDBAR */, { 32, "free32", 5 }, { 33, "free33", 5 },
            { 34, "free34", 5 }, { 35, "free35", 5 }, { 36, "free36", 5 }, { 37, "free37", 5 },
            // v3.69: the Options Layout session's v369 layout (Display > Wide Screen, Gameplay > Your Content)
            { 38, "widescreen", 0 }, { 39, "ycontent", 5 },
            // v3.73 P3 / P4 (CONTRACT_P3P4.md 1.1): the dynamic pages
            { 40, "ycontent_more", 39 }, { 41, "peileen", 10 } /* v3.97.0 OPTIONS: Player > Eileen */, { 42, "presets_more", 5 },
            { 43, "free43", 5 }, { 44, "free44", 5 },  // v3.115.0 X1: unused
            // v3.78 CH378: the Chances pages
            { 45, "chances", 19 }, { 46, "drops", 45 }, { 47, "itemspawns", 45 }, { 48, "free48", 5 } /* v3.106.0 CHP: was Fine Tune */, { 49, "enemyspawns", 45 } };
        for (i = 0; i < (int)(sizeof kIds / sizeof kIds[0]); ++i)
            CHECK(kOlPage[kIds[i].id].plan && !strcmp(kOlPage[kIds[i].id].plan, kIds[i].plan) && kOlPage[kIds[i].id].parent == kIds[i].parent,
                  "page %d is %s under %d (PLAN section 6)", kIds[i].id, kIds[i].plan, kIds[i].parent);
        for (i = 0; i < LP_MAX; ++i)  // v3.64 OL364: id 20 is Powers > Spirit Key (OA1-3): every id is a page now (was "id 20 stays free")
            CHECK(kOlPage[i].parent != -2 && kOlPage[i].rows, "id %d is a page", i);
        CHECK(OL_PAGES == LP_MAX, "all %d ids are built (OL_PAGES %d)", LP_MAX, OL_PAGES);
        for (i = 0; i < LP_MAX; ++i) {
            int k, found = 0;
            for (k = 0; k < OL_PAGES; ++k) found += kOlBuildOrder[k] == i;
            CHECK(found == 1, "page %d is in kOlBuildOrder %d time(s)", i, found);
        }
        for (i = 0; i < OL_PAGES; ++i) {  // a folder's page is built before the page that holds the folder row
            int k;
            if (kOlPage[kOlBuildOrder[i]].parent >= 0) {
                int pk = -1;
                for (k = 0; k < OL_PAGES; ++k) if (kOlBuildOrder[k] == kOlPage[kOlBuildOrder[i]].parent) pk = k;
                CHECK(pk > i, "page %d is built before its parent %d", kOlBuildOrder[i], kOlPage[kOlBuildOrder[i]].parent);
            }
        }
    }
    for (lp = LP_N; lp < LP_MAX; ++lp) {
        const int par = OlParent(lp, moves);  // v3.69: Wide Screen's parent is Sound with StockMoves=0 (the plan's: Display)
        int opens = 0, depth = 0, p = lp, r;
        const OlRowDef *d;
        if (par == -2) continue;
        CHECK(par >= 0 && par < LP_MAX && kOlPage[par].parent != -2, "page %d: its parent %d is a page", lp, par);
        if (par < 0 || par >= LP_MAX) continue;
        CHECK(lp % 3 != par % 3 || OlUnusedPage(lp), "page %d (slot %d): its parent %d is in slot %d", lp, lp % 3, par, par % 3);  // v3.80 L0: an unused shell is never opened (its slot may equal Gameplay's)
        for (r = 0; (d = ROW(par, r)) != 0; ++r)
            if (OlOpensKind(d->kind) && d->arg == lp) ++opens;
        CHECK(opens == (OlDynOpened(lp) || OlUnusedPage(lp) ? 0 : 1), "moves %d: page %d: %d row(s) of page %d open it", moves, lp, opens, par);  // v3.74 MENU374B: 43 / 44 by a dynamic row
        while (p >= LP_N && depth < 8) p = kOlPage[p].parent, ++depth;
        CHECK(p >= 0 && p < LP_N && depth <= 4 && OlTopOf(lp) == p, "page %d reaches top page %d in %d level(s)", lp, p, depth);  // v3.65 RZ365A: the group pages are 3 hops down
        CHECK(kPlanPages[PlanPageIx(kOlPage[lp].plan)].parent && LiveOfPlan(kPlanPages[PlanPageIx(kOlPage[lp].plan)].parent) == kOlPage[lp].parent,
              "page %d's parent %d is the plan's (%s)", lp, par, kPlanPages[PlanPageIx(kOlPage[lp].plan)].parent);
    }
    CHECK(kOlPage[LP_STEER].parent == LP_CAMERA && kOlPage[LP_CAMERA].parent == LP_CONTROLS && OlTopOf(LP_STEER) == LP_CONTROLS,
          "the third level: Controls > Camera > Steering");
    // no row opens a top page (Sound is top page 3: no request names it as a hidden page)
    for (lp = 0; lp < LP_MAX; ++lp) {
        int r;
        const OlRowDef *d;
        if (!kOlPage[lp].rows) continue;
        for (r = 0; (d = ROW(lp, r)) != 0; ++r)
            if (OlOpensKind(d->kind))
                CHECK(d->arg >= LP_N && d->arg < LP_MAX && OlParent(d->arg, moves) == lp,
                      "moves %d: page %d row %d opens page %d (a hidden child of this page)", moves, lp, r, d->arg);
    }
    // every plan page has its live page
    for (i = 0; i < NPP; ++i) CHECK(LiveOfPlan(kPlanPages[i].id) >= 0, "plan page %s is built", kPlanPages[i].id);
}

static void TestRows(int moves)
{
    int lp;
    for (lp = 0; lp < LP_MAX; ++lp) {
        const OlRowDef *last, *d;
        int n, r, backs = 0, exits = 0;
        if (!kOlPage[lp].rows) continue;
        n = OlRowCount(kOlPage[lp].rows, moves);
        CHECK((n >= 2 || (n == 1 && (OlUnusedPage(lp)))) && n <= OL_MAX_ROWS && n < OL_ROWS, "moves %d: page %d (%s): %d rows", moves, lp, kOlPage[lp].title, n);
        if (moves)  // v3.55 OL56: PLAN section 5's counts (10 rows at most: pitch 26)  // v3.58 PV358: Effects 11 (the session's decision)
            CHECK(n <= 10 || ((lp == LP_INTERFACE /* v3.112.0: + Title Menu */ || lp == LP_EFFECTS || lp == LP_FXSETUP /* v3.83 EN: Environment, 11 with the fog rows */ || lp == LP_HUD /* v3.91 LOOK: + HUD Look (the user) */ || lp == LP_DISPLAY || lp == LP_GAMEPLAY /* v3.68 C: + Your Content, Log Detail (the v3.68 proposal: Gameplay 11, the maximum) */ || OL_DYN_PAGE(lp) /* v3.73 */ || lp == LP_RANDO /* v3.78 CH378: + Chances */ || lp == LP_PLAYER /* v3.108.0: + Companion, only with Playable Eileen */) && n == OL_MAX_ROWS),  // v3.63.3 HW3633: Interface back to 10 (HUD Width hidden)  // v3.62 WS362: + Display 11 (Cut-scene Sides; the pitch Effects' 11 already uses)  // v3.63 HW363: + Interface 11 (HUD Width)
                  "moves 1: page %d (%s): %d rows (the plan's ceiling is 10; Effects, Display, Monsters and Gameplay 11)", lp, kOlPage[lp].title, n);
        else
            CHECK(n <= 10 || lp == LP_DISPLAY || lp == LP_INTERFACE || lp == LP_MENUS /* v3.112.0: + Title Menu */ || lp == LP_EFFECTS || lp == LP_FXSETUP /* v3.83 EN */ || lp == LP_HUD /* v3.91 LOOK */ || lp == LP_CAMERA /* v3.66 IN366: + Map Shortcut (FALLBACK_RELIEF with the FOVs) */ || OL_DYN_PAGE(lp) /* v3.73 */ || lp == LP_RANDO /* v3.78 CH378 */ || lp == LP_PLAYER /* v3.108.0 */,  // v3.63.3 HW3633: Menus back to 10 (HUD Width hidden)  // v3.63 HW363: + Menus (HUD Width, the Interface fallback)
                  "moves 0: page %d: 11 rows only where PLAN section 4's fallbacks put them (Display, Interface, Effects)", lp);
        CHECK(OlLastRowEnd(n) <= 360, "page %d: the last row ends at y %d (the description starts at 360)", lp, OlLastRowEnd(n));
        for (r = 0; r < n; ++r) {
            backs += ROW(lp, r)->kind == OLK_BACK;
            exits += ROW(lp, r)->kind == OLK_EXIT;
        }
        last = ROW(lp, n - 1);
        if (lp < LP_N) {
            CHECK(last->kind == OLK_EXIT && exits == 1 && !backs, "moves %d: top page %d ends with its one Exit", moves, lp);
        } else {
            char want[64];
            CHECK(last->kind == OLK_BACK && backs == 1 && !exits, "moves %d: page %d ends with its one Back", moves, lp);
            sprintf(want, "Back to %s.", Leaf(OlTitle(OlParent(lp, moves), moves)));
            CHECK(last->desc && !strcmp(last->desc, want) && last->label && !strcmp(last->label, "Back"),
                  "page %d: its Back says \"%s\" (has \"%s\")", lp, want, last->desc ? last->desc : "-");
        }
        for (r = 0; r < n; ++r) {
            d = ROW(lp, r);
            if (d->kind == OLK_FOLDER || d->kind == OLK_CAM) CHECK(d->label && d->desc ? 1 : d->label && d->kind == OLK_FOLDER && d->arg == LP_R302 && !moves,
                                                                   "moves %d: page %d row %d: a new row has its words", moves, lp, r);
            if (d->kind == OLK_VALUE || d->kind == OLK_SCREEN || d->kind == OLK_COMBO || d->kind == OLK_CAMSW)
                CHECK(d->src > OLS_NONE && d->src < OLS_N, "page %d row %d: a copied row has a source", lp, r);
            if (d->kind == OLK_CAM) CHECK(d->arg > OL_CAM_ENABLE && d->arg < OL_CAM_N, "page %d row %d: a camera setting", lp, r);
            if (d->kind == OLK_ACTION)  // v3.65 RZ365A: an action row has its words and its input's source
                CHECK(d->label && d->desc && d->src > OLS_NONE && d->src < OLS_N, "page %d row %d: an action row's words and source", lp, r);
            if (d->kind == OLK_DYN)  // v3.73: a dynamic row: its slot, no source, no words of the pool (dynrows.inc fills them)
                CHECK(d->arg < DY_N && d->pn && !d->label && !d->desc && d->src == OLS_NONE, "page %d row %d: a dynamic row", lp, r);
            if (d->kind == OLK_WEIGHT)  // v3.65 RZ365A: a weight row: its arg, its line; no source, no label of the pool
                CHECK(d->arg < WT_ARG_N && d->desc && d->pn && !d->label && d->src == OLS_NONE, "page %d row %d: a weight row", lp, r);
            CHECK(d->mode <= OLM_STOCK, "page %d row %d: a mode", lp, r);
        }
    }
    {   // each source once
        int used[OLS_N] = { 0 }, s;
        for (lp = 0; lp < LP_MAX; ++lp) {
            int r;
            const OlRowDef *d;
            if (!kOlPage[lp].rows) continue;
            for (r = 0; (d = ROW(lp, r)) != 0; ++r) if (d->src) ++used[d->src];
        }
        for (s = 1; s < OLS_N; ++s) CHECK(used[s] == (s == OLS_CUSTOM || s == OLS_EM5 /* v3.119.0 */ || s == OLS_FREE_CH /* v3.115.0 X1 */ || s == OLS_RZ_ONEWPN_S || s == OLS_RZ_LIMITS_S /* v3.80 L0: one row each */ ? 0 : 1), "moves %d: source %d is placed %d time(s)", moves, s, used[s]);  // v3.74 PACKS374: Your Content retired (its id kept)
    }
    {   // each camera setting once (with the switch: the pause page's twelve rows)
        int used[OL_CAM_N] = { 0 }, c;
        for (lp = 0; lp < LP_MAX; ++lp) {
            int r;
            const OlRowDef *d;
            if (!kOlPage[lp].rows) continue;
            for (r = 0; (d = ROW(lp, r)) != 0; ++r)
                if (d->kind == OLK_CAM || d->kind == OLK_CAMSW) ++used[d->arg];
        }
        for (c = 0; c < OL_CAM_N; ++c) CHECK(used[c] == 1, "camera row %d is placed %d time(s)", c, used[c]);
    }
}

// v3.64 OL364: layout.inc's fixed description getters (OlFixDesc): one per distinct line of a folder row, a Back row or a copied
// row with a line of its own (d->desc). The ids are never handed back, so both layouts' lines together must fit OL_FIX_N.
static int FixLines(void)
{
    const char *seen[80];  // v3.73: 64 -> 80 (OL_FIX_N 64)
    int n = 0, moves, lp, r, i;
    for (moves = 0; moves < 2; ++moves)
        for (lp = 0; lp < LP_MAX; ++lp) {
            const OlRowDef *d;
            if (!kOlPage[lp].rows) continue;
            for (r = 0; (d = ROW(lp, r)) != 0; ++r) {
                int dup = 0;
                if (!d->desc || d->kind == OLK_CAM || d->kind == OLK_WEIGHT || d->kind == OLK_CHANCE /* v3.78 CH378: its line goes through Ol4Add */) continue;  // (a camera row's line goes through Ol4Add alone; v3.65 RZ365A: a weight row's has its own id)
                for (i = 0; i < n; ++i) dup |= !strcmp(seen[i], d->desc);
                if (!dup && n < 80) seen[n++] = d->desc;
            }
        }
    return n;
}

// v3.80: rows that a later unit owns (v3.80 G2 placed Enemy Drops' Rarity / Chance and the Item Rarity rows)
static int PendingRow(const char *page, const char *name)
{
    if (!strcmp(page, "pause") && !strcmp(name, "Eileen")) return 1;  // v3.119.0: off the page (its words and its ini key stay)
    return 0;  // v3.80 Z: G2 placed the Rarity / Chance / Item Rarity rows and E4 the four Fog rows: no row is waited for
}
static void TestPlacement(int moves)
{
    int placed[512] = { 0 }, interimUsed[64] = { 0 }, lp, i;
    CHECK(NPR < 512 && OL_INTERIM_N < 64, "the plan has %d rows", NPR);
    for (lp = 0; lp < LP_MAX; ++lp) {
        int r, lastOwn = -1;
        const OlRowDef *d;
        if (!kOlPage[lp].rows) continue;
        for (r = 0; (d = ROW(lp, r)) != 0; ++r) {
            int k;
            for (k = 0; k < 2; ++k) {
                const char *pp = k ? d->pp2 : d->pp, *pn = k ? d->pn2 : d->pn;
                int ix, j, listed = -1;
                if (!pp) continue;
                ix = PlanRowIx(pp, pn);
                CHECK(ix >= 0, "page %d row %d: \"%s / %s\" is a plan row", lp, r, pp, pn);
                if (ix < 0) continue;
                ++placed[ix];
                if (!strcmp(pp, kOlPage[lp].plan)) {  // on its own page: in the plan's order
                    if (!k) {
                        CHECK(ix > lastOwn, "moves %d: page %d row %d: %s comes in the plan's order", moves, lp, r, pn);
                        lastOwn = ix;
                    }
                } else {
                    for (j = 0; !moves && j < OL_INTERIM_N; ++j)  // v3.55 OL56: no interim place with StockMoves=1
                        if (!strcmp(kOlInterim[j].pp, pp) && !strcmp(kOlInterim[j].pn, pn) && !strcmp(kOlInterim[j].now, kOlPage[lp].plan)) listed = j;
                    CHECK(listed >= 0, "moves %d: page %d row %d: %s / %s sits on %s: not a listed interim place", moves, lp, r, pp, pn,
                          kOlPage[lp].plan);
                    if (listed >= 0) ++interimUsed[listed];
                }
                if (!k) {  // the row's kind as the plan's (a folder where the plan has one; the combo stands for a folder)
                    const char pk = kPlanRows[ix].kind;
                    if (d->kind == OLK_FOLDER) CHECK(pk == 'f', "page %d row %d (%s): a folder where the plan has one", lp, r, pn);
                    if (d->kind == OLK_SCREEN) CHECK(pk == 's', "page %d row %d (%s): a sub-screen row", lp, r, pn);
                    if (d->kind == OLK_COMBO) CHECK(!moves && (pk == 'f' || pk == 'c'), "moves %d: page %d row %d (%s): the combo for a folder",
                                                    moves, lp, r, pn);
                    if (d->kind == OLK_VALUE || d->kind == OLK_CAM || d->kind == OLK_CAMSW)
                        CHECK(pk == 'v' || pk == 'b' || pk == 'a' || pk == 'i', "page %d row %d (%s): a value row where the plan has one (%c)", lp, r, pn, pk);
                    if (d->kind == OLK_WEIGHT) CHECK(pk == 'v', "page %d row %d (%s): a weight row where the plan has a value (%c)", lp, r, pn, pk);  // v3.65 RZ365A
                    if (d->kind == OLK_DYN || pk == 'd')  // v3.73: the plan's kind 'd' only for a dynamic row, and back
                        CHECK(d->kind == OLK_DYN && pk == 'd', "page %d row %d (%s): a dynamic row where the plan has one (%c)", lp, r, pn, pk);
                    if (d->kind == OLK_ACTION)  // v3.65 RZ365A
                        CHECK(pk == 'a' && d->label && !strcmp(d->label, pn), "page %d row %d (%s): an action row where the plan has one (%c)", lp, r, pn, pk);
                    if (d->kind == OLK_FOLDER || d->kind == OLK_CAM)  // a new row's own label: the plan's word (or a listed rename)
                        CHECK(d->label && (!strcmp(d->label, pn) || Renamed(moves, pp, pn, d->label)), "moves %d: page %d row %d: label \"%s\" for %s",
                              moves, lp, r, d->label ? d->label : "-", pn);
                    if ((d->kind == OLK_VALUE) && d->label) CHECK(!strcmp(d->label, pn), "page %d row %d: its new label is the plan's %s", lp, r, pn);
                }
            }
        }
    }
    for (i = 0; i < NPR; ++i) CHECK(placed[i] == 1 || (placed[i] == 0 && PendingRow(kPlanRows[i].page, kPlanRows[i].name)), "moves %d: plan row %s / %s placed %d time(s)", moves, kPlanRows[i].page, kPlanRows[i].name, placed[i]);
    for (i = 0; i < OL_INTERIM_N; ++i)
        CHECK(interimUsed[i] == (moves ? 0 : 1), "moves %d: interim place %s / %s on %s used %d time(s)", moves, kOlInterim[i].pp, kOlInterim[i].pn,
              kOlInterim[i].now, interimUsed[i]);
}

// v3.73 (CONTRACT_P3P4.md 6.3): pages 39 .. 42 hold only rows of their own page's dynamic slots (39: 0 .. 5, 40: 6 .. 15,
// 41: 16 .. 24, 42: 25 .. 34), each slot placed once over all pages, DY_N 35; no dynamic row anywhere else
// v3.109.0 OPT: on every page and in both layouts no blue row stands below a row that is not blue (Player > Eileen, slot 34, is drawn blue
// too: layout.inc OlBlue)
static void TestBlueFirst(int moves)
{
    int lp, r;
    const OlRowDef *d;
    for (lp = 0; lp < LP_MAX; ++lp) {
        int white = -1;
        if (!kOlPage[lp].rows) continue;
        for (r = 0; (d = ROW(lp, r)) != 0; ++r) {
            const int blue = OlBlueKind(d->kind) || (d->kind == OLK_DYN && d->arg == 34);
            if (!blue && white < 0) white = r;
            CHECK(!blue || white < 0, "v3.109.0 OPT: moves %d: page %d (%s): blue row %d (%s) below the row %d that is not blue", moves, lp, kOlPage[lp].title, r, d->pn ? d->pn : "-", white);
        }
    }
}
static void TestDyn(int moves)
{
    static const int kLo[4] = { 0, 0, 0, 0 }, kHi[4] = { 0, -1, -1, -1 };  // v3.115.0 X1: 39 Packs alone; 40 .. 42 none
    int used[DY_N] = { 0 }, lp, r, k;
    const OlRowDef *d;
    CHECK(DY_N == 35, "DY_N %d (want 35)", DY_N);
    for (lp = 0; lp < LP_MAX; ++lp) {
        if (!kOlPage[lp].rows) continue;
        for (r = 0; (d = ROW(lp, r)) != 0; ++r) {
            if (d->kind != OLK_DYN) continue;
            if (lp == LP_PLAYER || lp == LP_PEILEEN) {  // v3.97.0 OPTIONS: Playable Eileen's slots 21 .. 34 on pages 10 and 41
                CHECK(lp == LP_PLAYER ? d->arg == 34 || (d->arg >= 21 && d->arg <= 25) : d->arg >= 26 && d->arg <= 33, "page %d row %d: slot %d", lp, r, d->arg);
                ++used[d->arg];
                continue;
            }
            CHECK(OL_DYN_PAGE(lp), "moves %d: page %d row %d: a dynamic row outside pages 39 .. 42", moves, lp, r);
            if (!OL_DYN_PAGE(lp) || d->arg >= DY_N) continue;
            k = lp - LP_YCONTENT;
            CHECK(d->arg >= kLo[k] && d->arg <= kHi[k], "moves %d: page %d row %d: slot %d is not this page's (%d .. %d)", moves, lp, r, d->arg, kLo[k], kHi[k]);
            ++used[d->arg];
        }
    }
    for (k = 0; k < DY_N; ++k) CHECK(used[k] == (k == 0 || (k >= 21 && k <= 34) /* v3.97.0 OPTIONS; v3.108.0: + 21 */ ? 1 : 0), "moves %d: dynamic slot %d placed %d time(s)", moves, k, used[k]);  // v3.115.0 X1: 0 and 21 .. 34 once
    for (lp = 0; lp < LP_MAX; ++lp) CHECK(OlDynOpened(lp) == (lp == LP_PEILEEN /* v3.97.0 OPTIONS */) && (!OlDynOpened(lp) || OL_DYN_PAGE(lp)) && OlUnusedPage(lp) == (lp == LP_YC_MORE || lp == LP_FREE23 || lp == LP_FREE48 /* v3.106.0 CHP */ || lp == LP_PRESETS_MORE || lp == LP_FREE43 /* v3.115.0 X1 */ || lp == LP_FREE44 || (lp >= LP_FREE26 && lp <= LP_FREE37 && lp != LP_HUD && lp != LP_HUDCOL /* v3.86 U6 */ && lp != LP_HDPICS /* v4.7.0 HDBAR */)),  /* v3.83 HB: 22 is Health Bars; v3.84 PAGE: 24 is Fog */
                                          "page %d: opened by a dynamic row only if 41; unused only if 40, 42, 43, 44 or 22, 24 .. 37 (v3.80 L0)", lp);
    // the title-range catch (CONTRACT 1.2 item 11): look.inc LkText and sh4windowmod.c MsgText answer MSG_V66 + k as a page
    // title only for k 124 / 125 (pages 38 / 39). Never 126, 127, or 128
    // (rzmon.inc's first text, Ghosts Appear): a range that followed LP_MAX (43) would take them
    for (k = 0; k < 160; ++k)
        CHECK(OlV66TitleLp(k) == (k == 124 ? 38 : k == 125 ? 39 : -1), "MSG_V66 + %d: answered as the title of page %d (want %d)", k,
              OlV66TitleLp(k), k == 124 ? 38 : k == 125 ? 39 : -1);
    CHECK(V66_TITLE38 == 124 && V66_TITLE_END == 126 && OlV66TitleLp(126) < 0 && OlV66TitleLp(128) < 0, "V66 titles 124 .. %d: 126 and 128 are not titles",
          V66_TITLE_END - 1);
    // pages 40 .. 44's titles in MSG_V73 (offsets 71 .. 75); v3.115.0 X1: 76 .. 97 are free
    CHECK(DY_TITLE40 == 71 && DY_TITLE40 + (LP_V74_END - 40) == 76 && DY_LINE0 == DY_LABEL0 + DY_N0 && DY_VFOLDER == DY_LINE0 + DY_N0 && V73_N == 128 && DY_N0 == DY_N,
          "MSG_V73: labels 0 .. 34, lines 35 .. 69, Off (folder) 70, titles 71 .. %d", DY_TITLE40 + LP_V74_END - 40 - 1);
}

static int TestTitles(int moves)
{
    int lp, texts = 0, i;
    const char *seen[700];  // v3.65 RZ365A: 220 -> 300; v3.84 PAGE: 700 (+ the other units' strings)
    for (lp = 0; lp < LP_MAX; ++lp) {
        const int ix = PlanPageIx(kOlPage[lp].plan);
        const char *title = OlTitle(lp, moves);
        char crumb[96];
        int r;
        const OlRowDef *d;
        if (!kOlPage[lp].rows) continue;
        CHECK(ix >= 0, "page %d: plan page %s", lp, kOlPage[lp].plan);
        if (ix < 0) continue;
        CHECK(!strcmp(Leaf(kPlanPages[ix].title), title) || Renamed(moves, kOlPage[lp].plan, "", title),
              "moves %d: page %d: title \"%s\" (the plan: \"%s\")", moves, lp, title, kPlanPages[ix].title);
        if (lp >= LP_N) {
            sprintf(crumb, "%s > %s", Leaf(OlTitle(OlParent(lp, moves), moves)), title);
            CHECK(strlen(crumb) <= 28, "page %d: \"%s\" within 28", lp, crumb);
        }
        // the texts layout.inc hands out (titles of pages 3+, new rows' labels and lines, the camera's value lines): count them
        if (lp >= 3) seen[texts++] = title;
        for (r = 0; (d = ROW(lp, r)) != 0; ++r) {
            const char *s2[2];
            int k;
            s2[0] = d->label, s2[1] = d->desc;
            if (d->kind == OLK_WEIGHT) continue;  // v3.65 RZ365A: a weight row's label and line have MSG_V65 ids of their own (wtrows.inc)
            for (k = 0; k < 2; ++k) {
                int dup = 0;
                if (!s2[k]) continue;
                for (i = 0; i < texts; ++i) dup |= !strcmp(seen[i], s2[k]);
                if (!dup && texts < 290) seen[texts++] = s2[k];  // v3.65 RZ365A: 210 -> 290
            }
        }
    }
    {   // v3.84 PAGE: the distinct total (Ol4Add dedups by string): the layout's texts + the camera's value lines + the other units' strings
        int layoutOnly, i2, j2, total;
        const char *cam[4];
        cam[0] = OLW_CAMERA_CAMERA_MODE_VD_GAME, cam[1] = OLW_CAMERA_CAMERA_MODE_VD_SHOULDER, cam[2] = OLW_CAMERA_FIXED_ANGLES_VD_OFF, cam[3] = OLW_CAMERA_FIXED_ANGLES_VD_ON;
        layoutOnly = texts;
        for (i2 = 0; i2 < 4 + OL4_EXTRA_N; ++i2) {
            const char *x = i2 < 4 ? cam[i2] : kOl4Extra[i2 - 4];
            int dup = 0;
            for (j2 = 0; j2 < texts && !dup; ++j2) dup = !strcmp(seen[j2], x);
            if (!dup && texts < 690) seen[texts++] = x;
        }
        total = texts;
        CHECK(total <= OL_POOL, "moves %d: %d distinct texts (layout %d + others) fit layout.inc's pool of %d", moves, total, layoutOnly, OL_POOL);
        CHECK(OL_POOL - total >= 10, "moves %d: at least 10 free (%d free)", moves, OL_POOL - total);
        printf("text pool (StockMoves=%d): %d distinct of %d (layout %d, free %d)\n", moves, total, OL_POOL, layoutOnly, OL_POOL - total);
        return total;
    }
    return texts + 4;
}

// ---------------------------------------------------------------- v3.55 OL56: exact
// StockMoves=1: each live page is its plan page, row for row
static void TestExactPlan(void)
{
    const int moves = 1;
    int p;
    for (p = 0; p < NPP; ++p) {
        const int lp = LiveOfPlan(kPlanPages[p].id);
        int r = 0, i, n;
        if (lp < 0) continue;  // v3.80 Z: G2 filled rarity / drops and E4 the Fog rows: every page is checked again
        n = OlRowCount(kOlPage[lp].rows, moves);
        for (i = 0; i < NPR; ++i) {
            const OlRowDef *d;
            const char pk = kPlanRows[i].kind;
            if (strcmp(kPlanRows[i].page, kPlanPages[p].id) || PendingRow(kPlanRows[i].page, kPlanRows[i].name)) continue;
            d = ROW(lp, r);
            CHECK(d && d->pp && !strcmp(d->pp, kPlanRows[i].page) && !strcmp(d->pn, kPlanRows[i].name) && !d->pp2,
                  "exact: %s row %d is the plan's %s (has %s / %s)", kPlanPages[p].id, r, kPlanRows[i].name, d && d->pp ? d->pp : "-",
                  d && d->pn ? d->pn : "-");
            if (d) {
                const int kindOk = pk == 'f' ? d->kind == OLK_FOLDER : pk == 's' ? d->kind == OLK_SCREEN :
                                   pk == 'a' ? (d->kind == OLK_ACTION || d->kind == OLK_CHANCE /* v3.78 CH378 */) :  // v3.65 RZ365A
                                   pk == 'd' ? d->kind == OLK_DYN :  // v3.73
                                   (d->kind == OLK_VALUE || d->kind == OLK_CAM || d->kind == OLK_CAMSW || d->kind == OLK_WEIGHT || d->kind == OLK_CHANCE /* v3.78 CH378 */);
                CHECK(kindOk, "exact: %s row %d (%s): kind %d for the plan's '%c'", kPlanPages[p].id, r, kPlanRows[i].name, d->kind, pk);
                if (pk == 'f')
                    CHECK(d->arg < LP_MAX && kOlPage[d->arg].plan && !strcmp(kOlPage[d->arg].plan, kPlanRows[i].opens),
                          "exact: %s row %d (%s) opens the plan's %s", kPlanPages[p].id, r, kPlanRows[i].name, kPlanRows[i].opens);
                if (pk == 'b') CHECK(d->src == OLS_BGM || d->src == OLS_SE || d->src == OLS_VOICE || d->src == OLS_DARK || d->src == OLS_LANRANGE || d->src == OLS_LANBRIGHT, "exact: %s row %d (%s): a bar (v3.74 BARS374: + Voice Volume; v4.7.0 BARS: + Darkness, the Lantern's two)", kPlanPages[p].id, r, kPlanRows[i].name);
            }
            ++r;
        }
        CHECK(r == n - 1, "exact: %s has %d rows + %s (live %d)", kPlanPages[p].id, r, lp < LP_N ? "Exit" : "Back", n);
        CHECK(ROW(lp, n - 1) && ROW(lp, n - 1)->kind == (lp < LP_N ? OLK_EXIT : OLK_BACK), "exact: %s ends with %s", kPlanPages[p].id,
              lp < LP_N ? "Exit" : "Back");
    }
}
// StockMoves=0: v3.54's interim pages (staging/v354_layout/PLAN.md "The pages"), each row by its plan key ("page/row";
// "+" = Exit / Back)
typedef struct { int lp; const char *rows[12]; } Interim54;
static const Interim54 kV354[] = {
    { LP_DISPLAY, { /* v3.109.0 OPT: blue first */ "display/Brightness", "display/Gamma", "display/Resolution", "display/Aspect Ratio", "display/Display Mode", "display/Monitor", "display/Frame Rate",
                    "sound/Sound Mode", "sound/Music Volume", "sound/SFX Volume", "+" } },
    { LP_CONTROLS, { /* v3.109.0 OPT: blue first */ "controls/Buttons", "controls/Camera", "controls/Room 302", "controls/Default Speed", "controls/Vibration", "controls/Analog Movement", "room302/Head Bob",
                     "room302/Turn or Strafe", "room302/Invert Look", "+" } },  // v3.57 OLP1: Turn or Strafe (was Left / Right)
    { LP_CAMERA, { /* v3.109.0 OPT: blue first */ "camera/Steering", "controls/World FOV", "controls/Room 302 FOV", "controls/Map Shortcut" /* v3.66 IN366 */, "camera/Camera Mode", "camera/Distance", "camera/Side", "camera/Height",
                   "camera/Tilt Down", "camera/Fixed Angles", "+" } },  // v3.64 OL364: OA1-1's fallback (both FOVs here), OA1-2 Camera Mode
    { LP_STEER, { "steering/Turn Speed", "steering/Tilt Speed", "steering/Invert Turn", "steering/Invert Tilt", "steering/Mouse Camera", "steering/Mouse Sensitivity" /* v3.84 MC */, "steering/Wall Zoom", "steering/See Through Walls" /* v3.89 W */,
                  "steering/Wall Margin", "+" } },
    { LP_R302, { /* v3.109.0 OPT: blue first */ "room302/Henry's Body", "room302/Eileen's Body", /* v3.64 OL364: - Field of View (OA1-1) */ "room302/Look Down", "room302/Look Up", "room302/Look Smoothing", "room302/Walk Speed",
                 "+" } },  // v3.62 HY362: + Henry's Body; v3.94.0 MENU: + Eileen's
    { LP_HBODY, { "henrybody/Show Body" /* v3.64 OL364: OA1-7 */, "henrybody/Hide Head", "henrybody/Eye Height", "henrybody/Camera Ahead",
                  "henrybody/Body Down", "henrybody/Near Clip", "henrybody/Henry's Hand" /* v3.100.0 HENRY */, "+" } },  // v3.62 HY362
    { LP_EBODY, { "eileenbody/Show Body", "eileenbody/Hide Head", "eileenbody/Eye Height", "eileenbody/Camera Ahead",
                  "eileenbody/Camera Feel", "eileenbody/Arm Reach", "eileenbody/Arm Reach Near",
                  "eileenbody/Arm Reach Delay", "eileenbody/Analog Walk" /* v3.98.0 MOVE */, "+" } },  // v3.94.0 MENU; v3.98.0 ARM: + the hand
    { LP_INTERFACE, { /* v3.109.0 OPT: blue first */ "interface/HUD", "interface/Subtitles", "interface/Pause Menu", "interface/Language", "interface/Menu Words" /* v3.95.0 LOAD */, "interface/Health Gauge", "interface/Item Icons", "grain/Film Grain",
                      "shadows/Shadows", "gameplay/Blood Colour", 
                      "+" } },  // v3.64 OL364: Subtitles by the folders (OA1-5)
    { LP_SUBT, { "subtitles/Size", "subtitles/Colour", "subtitles/Edge", "subtitles/Box", "subtitles/Appear", "subtitles/Vanish", "+" } },
    { LP_MENUS, { "pause/Save Game", "pause/Load Game", "pause/Storage Chest", "pause/Quick Save", "pause/Quick Load", /* v3.119.0: - Eileen */
                  "pause/Save Banks", "interface/Menu Font", "interface/Title Menu" /* v3.112.0 TITLE */, "interface/Start-Up", "+" } },  // v3.63.3 HW3633: - HUD Width (hidden)  // v3.56 MN356: "pause/Eileen" (was Eileen Outfit)  // v3.63 HW363: + HUD Width
    { LP_SOUND, { /* v3.109.0 OPT: blue first */ "display/Wide Screen", "sound/Stereo Width", "sound/Voice Volume" /* v3.73 P1 */, "sound/Room Reverb", "sound/Night Mode", "sound/Background", "sound/Audio Device", "display/Renderer", "display/Frame Pacing" /* v3.70 P5 */, "+" }  /* v3.62 MERGE: Wide Sides */  /* v3.64 OL364: Menu Sides */ },  // v3.62 WS362: + Cut-scene Sides  // v3.61 WS361: + Cut-scene View (the Display fallback, as Renderer)  // v3.60 SD360: + Audio Device  // v3.56 SD356: + Background  // v3.58 PV358: + Renderer (was on Effects)
    { LP_EFFECTS, { /* v3.109.0 OPT: blue first */ "effects/Film Grain", "effects/Depth of Field", "effects/Shadows", "effects/Environment", "effects/Filter", "effects/Filter Strength", "effects/Toggle Vision", "effects/Bloom", "effects/Colour Grade",
                    "effects/Otherworld Lens", "+" } },  // v3.80 L0: Toggle Vision (was Powers > Spirit Key), Setup (Cutscene Filter, Preview moved)
    { LP_FOG, { "fog/Fog", "fog/Density", "fog/Colour", "fog/Complex Fog", "fog/Scatter", "fog/Wisps", "fog/Ground Fog", "fog/In Cutscenes", "+" } },  // v3.84 PAGE
    { LP_FXSETUP, { "setup/Fog" /* v3.84 PAGE: the folder to the Fog page */, "setup/Darkness", "setup/Lantern" /* v3.91 LANT */, "setup/Lantern Range", "setup/Lantern Brightness" /* v4.7.0 BARS */, "setup/Lantern Shadows" /* v3.112.0 LSH */, "setup/Vision Duration", "setup/Vision Cooldown", "setup/Cutscene Filter", "setup/Preview", "+" } },  // v3.84 PAGE: the Fog folder first (the five fog rows moved to the Fog page; v3.83 EN had them here)
     // v3.80 L0; v3.81 L0: + Darkness
    { LP_DOF, { "dof/In Play", "dof/In Cutscenes", "dof/Focus Radius" /* v3.100.0 FOCUS */, "+" } },  // v3.83 EN: the fog rows left for Environment
     // v3.58 PV358  // v3.71 DF371: In Play / In Cutscenes
    { LP_GRAIN, { "grain/Strength", "grain/Grain Type", "grain/Grain Colour", "grain/Lens Effect", "grain/Lens Strength" /* v3.93 LENS */, "+" } },
    { LP_SHADOWS, { "shadows/Edge", "shadows/Darkness", "+" } },
    { LP_GAMEPLAY, { "gameplay/Player", "gameplay/Combat", "gameplay/Items", "gameplay/Enemies", "gameplay/Powers", "gameplay/Randomizer",
                     "gameplay/Custom Content", "gameplay/Log Detail" /* v3.68 C */, "gameplay/About", "+" } },  // v3.66 PK366: + About (L365-8)
    { LP_PLAYER, { /* v3.109.0 OPT: blue first */ "player/Eileen", "player/Move Speed", "player/Regeneration", "player/Grab Escape", "player/No Clip",
                   "player/Play As", "player/Companion" /* v3.108.0 */, "player/Skip Scenes", "player/Skip Movies", "player/Skip Peepholes" /* v3.97.0 OPTIONS: only with Playable Eileen */, "+" } },  // v3.64 OL364: - Medallion (OA1-4)
    { LP_COMBAT, { "combat/Difficulty" /* v3.81 L0 */, "combat/One-Hit Kill", "combat/Dark Pact", "combat/Quick Charge", "combat/Life Steal", "combat/Ammo Saver",
                   "combat/Unbreakable" /* v3.65 RZ365A */, "combat/Medallion" /* v3.80 L0 */, "combat/Lock-On Walk", "+" } },  // v3.59 CT359: + Lock-On Walk
    { LP_ITEMS, { "items/Item Shine", "items/Toolbelt", "items/Item Stacks", "items/Discard Broken" /* v3.65 RZ365A */, "+" } },  // v3.80 L0: - Supply Drops, Medallion, Supply Weights
    { LP_ENEMIES, { "enemies/Extra Enemies", "enemies/Door Chase", "enemies/Pursuit", "enemies/Enemies Return", "enemies/Reveal Method", "enemies/Obscure Victims", "enemies/Seen in Visions", "+" } },  // v3.58 MN358: Reveal Method (was Fade In)  // v3.83 OV: + Obscure Victims
    { LP_POWERS, { "powers/Death Presence", "powers/After Shock", "powers/Echo Doubles", "powers/Echo Count", "powers/Ghost Teleport", "+" } },  // v3.80 L0: - the Spirit Key folder
    { LP_RANDO, { /* v3.109.0 OPT: blue first */ "rando/Chances", "rando/Items", "rando/Include Room", "rando/Enemies", "rando/Spawn Site",
                  "rando/Eileen Outfit", "rando/Reroll", "rando/Random Music", "rando/Random Sounds" /* v3.106.0 SFX */, "rando/Roll Now", "+" } },  // v3.80 L0: - Item Types, Enemy Types
    // v3.69: the two new folder pages (the same in both layouts)
    { LP_WIDESCREEN, { "widescreen/HD Pictures" /* v4.7.0 HDBAR */, "widescreen/Cutscenes", "widescreen/Movies", "widescreen/Menus", "+" } },
    { LP_YCONTENT, { "ycontent/Packs", "+" } },  // v3.74 PACKS374: Custom Content (dynamic rows)
    // v3.74 PACKS374: 40, 42, 43 (v3.115.0 X1) and 44 unused (only their Back row)
    { LP_CHANCES, { /* v3.109.0 OPT: blue first */ "chances/Item Drops", "chances/World Items", "chances/Enemy Spawns", "chances/Preset", "chances/Save Preset", "chances/One Weapon Mode", "chances/Weapon Limits", "+" } },  // v3.106.0 CHP
    { LP_DROPS, { "drops/Drop Rate", "drops/Item", "drops/Rarity", "drops/Enemy", "drops/Chance", "drops/Reset This Item", "drops/Apply", "drops/Reset This Page", "+" } },  // v3.106.0 CHP
    { LP_ITEMSP, { "itemspawns/Item", "itemspawns/Rarity", "itemspawns/Chance", "itemspawns/Reset This Item", "itemspawns/Apply", "itemspawns/Reset This Page", "+" } },  // v3.106.0 CHP
    { LP_ENEMYSP, { "enemyspawns/Enemy", "enemyspawns/Chance", "enemyspawns/Ghosts Appear", "enemyspawns/Apply", "enemyspawns/Reset This Page", "+" } },  // v3.106.0 CHP
    { LP_FREE48, { "+" } }, { LP_FREE23, { "+" } },  // v3.106.0 CHP: Fine Tune and Item Rarity went, their slots are reserves
    { LP_YC_MORE, { "+" } },
    { LP_PEILEEN, { "peileen/Outfit", "peileen/Blood", "peileen/Condition", "peileen/Grace Period", "peileen/Eileen's Regen" /* v3.117.0 REGEN */, "peileen/Eileen", "peileen/Eileen In Scenes",
                    "peileen/Eileen In Endings", "peileen/Fits", "+" } },  // v3.97.0 OPTIONS (was LP_PRESETS, unused)
    { LP_PRESETS_MORE, { "+" } },
    { LP_FREE43, { "+" } }, { LP_FREE44, { "+" } },
    { LP_HEALTHBARS, { "healthbars/Health Bars", "healthbars/Opacity", "healthbars/Placement", "+" } },  /* v3.83 HB */
    { LP_HUD, { /* v3.109.0 OPT: blue first */ "hud/Colours", "hud/Health Bars", "hud/HUD Look", "hud/HUD Style", "hud/Size", "hud/Opacity", "hud/Charge Ring", "hud/Regen Effect", "hud/Curse Meter", "hud/Examine Icon",
                "+" } },  // v3.86 U6
    { LP_HUDCOL, { "hudcolours/Health", "hudcolours/Outline", "hudcolours/Ring", "hudcolours/Charge Effect" /* v4.7.0 HDBAR */, "hudcolours/Belt Colours", "hudcolours/Weapon Cursor", "hudcolours/Item Cursor", "+" } },  // v3.86 U6
    { LP_FREE26, { "+" } }, { LP_FREE29, { "+" } }, { LP_FREE30, { "+" } }, { LP_HDPICS, { "hdpictures/Health Bar", "hdpictures/Maps", "hdpictures/Memos", "hdpictures/Menu Backgrounds", "hdpictures/Item Pictures", "+" } } /* v4.7.0 HDBAR; v4.8.0 HDPIC */, { LP_FREE32, { "+" } }, { LP_FREE33, { "+" } }, { LP_FREE34, { "+" } }, { LP_FREE35, { "+" } }, { LP_FREE36, { "+" } }, { LP_FREE37, { "+" } },  // v3.80 L0: the unused ids
};
static void TestExactV354(void)
{
    const int moves = 0;
    int i, pages = 0, lp;
    for (i = 0; i < (int)(sizeof kV354 / sizeof kV354[0]); ++i) {
        const int p = kV354[i].lp;
        int r, n = OlRowCount(kOlPage[p].rows, moves);
        ++pages;
        for (r = 0; r < 12 && kV354[i].rows[r]; ++r) {
            const OlRowDef *d = ROW(p, r);
            char key[96];
            if (!strcmp(kV354[i].rows[r], "+")) {
                CHECK(d && (d->kind == OLK_EXIT || d->kind == OLK_BACK) && r == n - 1, "v3.54: page %d ends at row %d (has %d rows)", p, r, n);
                break;
            }
            sprintf(key, "%s/%s", d && d->pp ? d->pp : "-", d && d->pn ? d->pn : "-");
            CHECK(!strcmp(key, kV354[i].rows[r]), "v3.54: page %d row %d is %s (has %s)", p, r, kV354[i].rows[r], key);
        }
    }
    for (lp = 0, i = 0; lp < LP_MAX; ++lp) i += kOlPage[lp].rows != 0;
    CHECK(pages == i && pages == 50, "v3.54: all %d pages listed (%d)", i, pages);  // v3.74 MENU374B: 45 (+ the two pack pages)  // v3.73: 43 (+ the three dynamic pages)  // v3.69: 40 (+ Wide Screen, Your Content)  // v3.65 RZ365A: 38 (+ the 16 L365 pages)  // v3.64 OL364: 22 (+ Spirit Key)  // v3.58 PV358: 20 (+ Depth of Field)  // v3.62 HY362: 21 (+ Henry's Body)
    // the combo row and the fallback names
    CHECK(ROW(LP_INTERFACE, 1)->kind == OLK_COMBO && ROW(LP_INTERFACE, 1)->arg == LP_SUBT /* v3.109.0 OPT: row 1 (blue first) */, "v3.54: Interface's Subtitles is the combo row");  // v3.86 U6: row 7  // v3.64 OL364: row 8 (OA1-5; was 1)
    CHECK(!strcmp(OlTitle(LP_MENUS, 0), "Menus") && !strcmp(OlTitle(LP_MENUS, 1), "Pause Menu"), "the Pause Menu folder: Menus with StockMoves=0");
}

// ---------------------------------------------------------------- v3.80 L0: no weight rows any more; the plan's totals
static void TestWeights(void)
{
    int lp, moves, rows = 0;
    for (moves = 0; moves < 2; ++moves)  // no OLK_WEIGHT row is placed (the Share rows are OLK_CHANCE rows that borrow a weight arg)
        for (lp = 0; lp < LP_MAX; ++lp) {
            int r;
            const OlRowDef *d;
            for (r = 0; (d = ROW(lp, r)) != 0; ++r) CHECK(d->kind != OLK_WEIGHT, "moves %d: page %d row %d: a weight row (the weight pages are gone)", moves, lp, r);
        }
    // v3.80 L0: the plan's totals (LAYOUT_380: 50 pages, 247 rows of the plan's data; the live count differs by the Back / Exit rows and the rows G2 adds)
    for (lp = 0; lp < LP_MAX; ++lp) rows += OlRowCount(kOlPage[lp].rows, 1);
    CHECK(NPP == 50 && rows == 302, "the plan: %d pages, %d live rows (want 50 / 302 (v4.8.0: +4, HD Pictures: Maps, Memos, Menu Backgrounds, Item Pictures; v4.7.0: +3, HD Pictures, Health Bar, Charge Effect; BARS: +2, Lantern Range, Lantern Brightness; v3.119.0: -1, Pause Menu > Eileen, +3, Apply; v3.117.0: +1, Eileen's Regen; v3.115.0 X1: -10, Cheats and its page; v3.112.0: +2, Title Menu, Lantern Shadows; v3.108.0: +1, Companion; v3.106.0 SFX: +2, Random Music, Random Sounds; v3.106.0 CHP: -15, the Chances pages rebuilt; v3.103.0 CH: +1, Save Preset; v3.100.0 JOIN: FOCUS and HENRY, one row each; v3.100.0 HENRY: +1, Henry's Hand; v3.98.0 MOVE: +1, Analog Walk; v3.98.0 ARM: +3, her reaching hand; v3.97.0 OPTIONS: +13, Playable Eileen; v3.95.0 LOAD: +1 row, Menu Words; v3.94.0 MENU: +6, Eileen's Body (5 rows + Back + its folder, the free25 shell -1); v3.93 LENS: +2 rows, Lens Effect, Lens Strength; v3.91 LANT: +1 row, Lantern; v3.91 LOOK: +3 rows; v3.89 W: +1 row, See Through Walls; v3.86 U6: +12 rows: HUD 10, Colours 5, Interface -1, two shells -2; v3.84 OB: +1 row, Seen in Visions; v3.84 MC: +2 rows, Steering 7 -> 9; v3.84 PAGE: +4 rows: Environment -4, Fog +9, the free24 shell -1; v3.83 OV: +1 row; v3.83 HB: +3 rows, the Health Bars page; v3.82 FT: +3 rows; v3.81 L0: +3 rows): 247 plan rows + 15 Back rows of the shells - Back / Exit rows)", NPP, rows);
    CHECK(OlRowCount(kOlPage[LP_COMBAT].rows, 1) == 10 && OlRowCount(kOlPage[LP_ITEMS].rows, 1) == 5 && OlRowCount(kOlPage[LP_RANDO].rows, 1) == 11 /* v3.106.0 CHP: two rows moved to Chances; SFX: + Random Music, Random Sounds */ &&
          OlRowCount(kOlPage[LP_EFFECTS].rows, 1) == 11 && OlRowCount(kOlPage[LP_FXSETUP].rows, 1) == 11 /* v4.7.0 BARS: + two;  v3.91 LANT: + Lantern; v3.112.0 LSH: + Lantern Shadows */ && OlRowCount(kOlPage[LP_FOG].rows, 1) == 9,
          "Combat 10, Items 5, Randomizer 11, Effects 11, Environment 11 (v3.84 PAGE: was 11), Fog 9 rows");
    for (lp = LP_N; lp < LP_MAX; ++lp)  // the walk to the top (look.inc LkTopOf, layout_sim.h OlTopOf): 4 hops allowed
        CHECK(OlTopOf(lp) >= 0, "page %d reaches a top page within 4 hops", lp);
    CHECK(OlTopOf(LP_ITEMSP) == LP_GAMEPLAY && OlTopOf(LP_FXSETUP) == LP_EFFECTS && OlTopOf(LP_FREE37) == LP_GAMEPLAY,
          "World Items is Gameplay's (Randomizer > Chances > World Items: three hops), Setup is Effects'");
    printf("the plan %d pages / %d live rows\n", NPP, rows);
}

// v3.106.0 CHP: the Chances pages' rows (was v3.80 G2: Enemy Drops, Item Rarity's six, Fine Tune)
static void TestChancesG2(void)
{
    static const struct { int lp, n, row[8]; } kPg[3] = {  // -2 = Drop Rate, -4 = Ghosts Appear (OLK_VALUE)
        { LP_DROPS, 8, { -2, CNR_DITEM, CNR_DRARITY, CNR_DENEMY, CNR_DCHANCE, CNR_DRESETI, CNR_DAPPLY, CNR_DRESETP } },
        { LP_ITEMSP, 6, { CNR_WITEM, CNR_WRARITY, CNR_WCHANCE, CNR_WRESETI, CNR_WAPPLY, CNR_WRESETP } },
        { LP_ENEMYSP, 5, { CNR_EENEMY, CNR_ECHANCE, -4, CNR_EAPPLY, CNR_ERESETP } },
    };
    int moves, lp, r, i, seen[CNR_N];
    const OlRowDef *d;
    for (moves = 0; moves < 2; ++moves) {
        for (i = 0; i < 3; ++i) {
            for (r = 0; r < kPg[i].n; ++r) {
                const int want = kPg[i].row[r];
                d = ROW(kPg[i].lp, r);
                CHECK(d && ((want == -2 && d->kind == OLK_VALUE && d->src == OLS_DROPS) || (want == -4 && d->kind == OLK_VALUE) || (want >= 0 && d->kind == OLK_CHANCE && d->arg == want)),
                      "moves %d: page %d row %d is the plan's (arg %d)", moves, kPg[i].lp, r, d ? d->arg : -1);
            }
            d = ROW(kPg[i].lp, r);
            CHECK(d && d->kind == OLK_BACK && !ROW(kPg[i].lp, r + 1), "moves %d: page %d ends with Back", moves, kPg[i].lp);
        }
        for (lp = 0; lp < LP_MAX; ++lp) {  // every Chances row: a valid arg, once per page; value rows have a text id, actions do not
            memset(seen, 0, sizeof seen);
            for (r = 0; (d = ROW(lp, r)) != 0; ++r) {
                if (d->kind != OLK_CHANCE) continue;
                CHECK(d->arg >= 0 && d->arg < CNR_N && !seen[d->arg], "moves %d: page %d row %d: Chances arg %d valid and once", moves, lp, r, d->arg);
                if (d->arg >= 0 && d->arg < CNR_N) seen[d->arg] = 1;
                CHECK(d->label && d->desc, "moves %d: page %d row %d has words", moves, lp, r);
            }
        }
    }
    CHECK(OlTablePage(LP_ITEMSP) && OlTablePage(LP_DROPS) && OlTablePage(LP_ENEMYSP) && OlTablePage(LP_CHANCES) && OlPitchFor(LP_ITEMSP, 6) == 22, "the four are table pages (pitch 22)");
    CHECK(OlRowCount(kOlPage[LP_FREE23].rows, 1) == 1 && OlRowCount(kOlPage[LP_FREE48].rows, 1) == 1 && !OlTablePage(LP_FREE23) && !OlTablePage(LP_FREE48), "the two reserves are empty");
    CHECK(CNR_VALN == 11 && CNR_ECHANCE == CNR_VALN - 1 && CNR_DRESETI == CNR_VALN && CNR_EAPPLY == CNR_N - 1 && CNR_N == 19, "the value rows come first, then the eight actions");
    CHECK(CN_V65_VAL0 >= V65_LABEL0 && CN_V65_VAL0 + CNR_VALN <= V65_LABEL0 + 55 && CN_V65_VAL0 + CNR_VALN <= 150, "the Chances value texts sit in G2's V65 range 96 .. 150");
    // the three folders that grey (look.inc LK65: Items Off, Enemies Off, Drop Rate Off) are the Chances page's rows
    for (i = 0, r = 0; (d = ROW(LP_CHANCES, r)) != 0; ++r) i += d->kind == OLK_FOLDER && (d->arg == LP_ITEMSP || d->arg == LP_ENEMYSP || d->arg == LP_DROPS);
    CHECK(i == 3, "Chances holds the Item Drops, World Items and Enemy Spawns folders (%d)", i);
    CHECK(ROW(LP_CHANCES, 0)->arg == LP_DROPS && ROW(LP_CHANCES, 1)->arg == LP_ITEMSP && ROW(LP_CHANCES, 2)->arg == LP_ENEMYSP && ROW(LP_CHANCES, 4)->arg == CNR_SAVEP, "v3.109.0 OPT: Item Drops, World Items, Enemy Spawns first, then Preset, Save Preset");
}

// v3.75 Z: a grey row buzzes once per press (V-D1-N01 / D1-03): the page input calls the row every frame of a hold, so the buzz asks the
// press edge (confirm, click, pad Left / Right press bits), never the row call itself.
static void TestGreyBuzz(void)
{
    CHECK(OlGreyBuzz(1, 0, 0, 0) == 0, "grey, held (no press edge): no buzz");
    CHECK(OlGreyBuzz(1, 0, 0, 0x03) == 0, "grey, non-direction pad bits: no buzz");
    CHECK(OlGreyBuzz(1, 1, 0, 0) == 1 && OlGreyBuzz(1, 0, 1, 0) == 1, "grey, confirm / click press: one buzz");
    CHECK(OlGreyBuzz(1, 0, 0, 4) == 1 && OlGreyBuzz(1, 0, 0, 8) == 1, "grey, Left / Right press: one buzz");
    CHECK(OlGreyBuzz(0, 1, 1, 0x0C) == 0, "not grey: never the grey buzz");
}

int main(void)
{
    int lp, moves, t[2];
    for (moves = 1; moves >= 0; --moves) {
        TestTree(moves);
        TestRows(moves);
        TestDyn(moves), TestBlueFirst(moves);  // v3.73
        TestGreyBuzz();  // v3.75 Z
        TestPlacement(moves);
        t[moves] = TestTitles(moves);
        for (lp = 0; lp < LP_MAX; ++lp)
            if (kOlPage[lp].rows)
                printf("  StockMoves=%d page %2d %-12s slot %d parent %2d: %2d rows\n", moves, lp, OlTitle(lp, moves), lp % 3, kOlPage[lp].parent,
                       OlRowCount(kOlPage[lp].rows, moves));
    }
    TestExactPlan();
    TestExactV354();
    {   // v3.68 C: Gameplay > Blood Colour, Your Content, Log Detail, About, Exit (StockMoves=1: 11 rows, the maximum); both new
        // rows value rows built by layout.inc OlSrcNew (no origin page), in both layouts
        const OlRowDef *bc = OlRowNth(kOlPage[LP_GAMEPLAY].rows, 1, 7), *yc = OlRowNth(kOlPage[LP_GAMEPLAY].rows, 1, 6),  /* v3.77 BLUE377: Custom Content (6) before Blood Colour (7) */
                       *ld = OlRowNth(kOlPage[LP_GAMEPLAY].rows, 1, 8), *ab = OlRowNth(kOlPage[LP_GAMEPLAY].rows, 1, 9);
        CHECK(bc && bc->src == OLS_BLOOD && yc && yc->kind == OLK_FOLDER && yc->arg == LP_YCONTENT && !strcmp(yc->pn, "Custom Content") &&  /* v3.69: the folder (was the switch row) */
              ld && ld->src == OLS_LOGDETAIL && ld->kind == OLK_VALUE && !strcmp(ld->pn, "Log Detail") && ab && ab->src == OLS_ABOUT,
              "v3.68 C: Gameplay: Blood Colour, Your Content, Log Detail, About");
        CHECK(OlRowCount(kOlPage[LP_GAMEPLAY].rows, 1) == OL_MAX_ROWS, "v3.68 C: Gameplay holds 11 rows (the maximum)");
        CHECK(OlRowNth(kOlPage[LP_GAMEPLAY].rows, 0, 6) && OlRowNth(kOlPage[LP_GAMEPLAY].rows, 0, 6)->kind == OLK_FOLDER && OlRowNth(kOlPage[LP_GAMEPLAY].rows, 0, 6)->arg == LP_YCONTENT &&
              OlRowNth(kOlPage[LP_GAMEPLAY].rows, 0, 7) && OlRowNth(kOlPage[LP_GAMEPLAY].rows, 0, 7)->src == OLS_LOGDETAIL,
              "v3.68 C: StockMoves=0: the two rows after Randomizer (Blood Colour on Interface)");
        CHECK(OLS_HDICONS == OLS_N - 1 && OLS_HDMENUS == OLS_N - 2 && OLS_HDMEMOS == OLS_N - 3 && OLS_HDMAPS == OLS_N - 4 /* v4.8.0 HDPIC */ && OLS_HUDSFX == OLS_N - 5 && OLS_HDBAR == OLS_N - 6 /* v4.7.0 HDBAR */ && OLS_LANBRIGHT == OLS_N - 7 && OLS_LANRANGE == OLS_N - 8 /* v4.7.0 BARS */ && OLS_HERREGEN == OLS_N - 9 /* v3.117.0 REGEN */ && OLS_LANPASS == OLS_N - 10 /* v3.112.0 LSH */ && OLS_TITLEMENU == OLS_N - 11 /* v3.112.0 TITLE */ && OLS_RZ_SOUNDS == OLS_N - 12 && OLS_RZ_MUSIC == OLS_N - 13 /* v3.106.0 SFX */ && OLS_HB_HAND == OLS_N - 14 /* v3.100.0 HENRY */ && OLS_DOFRAD == OLS_N - 15 /* v3.100.0 JOIN */ && OLS_EB_PAD == OLS_N - 16 /* v3.98.0 MOVE */ && OLS_EB_ARMDELAY == OLS_N - 17 /* v3.98.0 ARM: her hand after them */ && OLS_HUDLOOK == OLS_EB_ARM - 1 && OLS_HUDSTYLE + HUDR_LOOK == OLS_HUDLOOK && OLS_HUDSTYLE + HUDR_WCUR == OLS_HUDWCUR /* v3.91 LOOK: + 3 */ && OLS_HUDSTYLE == OLS_EB_ARM - 13 && OLS_HUDEYE == OLS_EB_ARM - 4 && OLS_HUDSTYLE + HUDR_OPAC == OLS_HUDOPAC && OLS_HUDSTYLE + HUDR_BELT == OLS_HUDBELT /* v3.86 U6: the order of HUDR_* */ && OLS_OBREVEAL == OLS_EB_ARM - 14 /* v3.84 OB */ && OLS_MOUSESENS == OLS_EB_ARM - 15 && OLS_MOUSECAM == OLS_EB_ARM - 16 /* v3.84 MC */ && OLS_FOGCUT == OLS_EB_ARM - 17 && OLS_FOGGROUND == OLS_EB_ARM - 18 && OLS_FOGWISP == OLS_EB_ARM - 19 /* v3.84 PAGE */ && OLS_HBPLACE == OLS_EB_ARM - 20 && OLS_HBOPAC == OLS_EB_ARM - 21 && OLS_OBSCURE == OLS_EB_ARM - 22 && OLS_DIFF == OLS_EB_ARM - 23 && OLS_FOGSTYLE == OLS_EB_ARM - 24 && OLS_DARK == OLS_EB_ARM - 25 && OLS_FOGSCAT == OLS_EB_ARM - 26 && OLS_PACING == OLS_EB_ARM - 30 && OLS_FREE_CH == OLS_EB_ARM - 31 && OLS_MOVIES == OLS_EB_ARM - 32 && OLS_LOGDETAIL == OLS_EB_ARM - 33 && OLS_CUSTOM == OLS_EB_ARM - 34,  /* v3.83 HB: + Opacity, Placement */ /* v3.83 OV: + Obscure Victims */  // v3.81 L0: + Darkness, Fog Style, Difficulty
              "v3.68 C / v3.69 P1, P5 / v3.70 P5: the five sources are the last (Your Content, Log Detail, Movies, one unused, Frame Pacing)");
    }
    {   // v3.69: Gameplay > Your Content is a folder (page 39) holding Packs and Back; Display > Wide Screen (page 38)
        const OlRowDef *yc = OlRowNth(kOlPage[LP_GAMEPLAY].rows, 1, 6), *ws = OlRowNth(kOlPage[LP_DISPLAY].rows, 1, 0);  /* v3.109.0 OPT: Wide Screen is the first row */  // v3.70 P5: row 6 (Frame Pacing is row 5)
        CHECK(yc && yc->kind == OLK_FOLDER && yc->arg == LP_YCONTENT && !strcmp(yc->pn, "Custom Content"), "v3.69: Gameplay row 8 is the Your Content folder");
        CHECK(OlRowCount(kOlPage[LP_YCONTENT].rows, 1) == 2 && OlRowNth(kOlPage[LP_YCONTENT].rows, 1, 0)->kind == OLK_DYN && OlRowNth(kOlPage[LP_YCONTENT].rows, 1, 0)->arg == 0 &&
              OlRowNth(kOlPage[LP_YCONTENT].rows, 1, 1)->kind == OLK_BACK,
              "v3.115.0 X1: Custom Content: Packs, Back (both layouts)");
        CHECK(OlRowCount(kOlPage[LP_YCONTENT].rows, 0) == 2 && OlRowNth(kOlPage[LP_GAMEPLAY].rows, 0, 6) && OlRowNth(kOlPage[LP_GAMEPLAY].rows, 0, 6)->kind == OLK_FOLDER,
              "v3.69: StockMoves=0: Your Content is the folder after Randomizer");
        CHECK(ws && ws->kind == OLK_FOLDER && ws->arg == LP_WIDESCREEN && !strcmp(ws->pn, "Wide Screen") && OlRowCount(kOlPage[LP_DISPLAY].rows, 1) == 11,
              "v3.69 / v3.70 P5: Display row 0 is the Wide Screen folder (Display 11 rows with Frame Pacing)");
        CHECK(OlRowNth(kOlPage[LP_DISPLAY].rows, 1, 8) && OlRowNth(kOlPage[LP_DISPLAY].rows, 1, 8)->src == OLS_PACING &&
              OlRowNth(kOlPage[LP_DISPLAY].rows, 1, 7)->src == OLS_FPS, "v3.70 P5: Frame Pacing right under Frame Rate (StockMoves=1)");
        CHECK(OlRowCount(kOlPage[LP_WIDESCREEN].rows, 1) == 5 && OlRowCount(kOlPage[LP_WIDESCREEN].rows, 0) == 5 && OlRowNth(kOlPage[LP_WIDESCREEN].rows, 1, 0)->arg == LP_HDPICS &&
              OlRowNth(kOlPage[LP_WIDESCREEN].rows, 1, 1)->src == OLS_CUTVIEW && OlRowNth(kOlPage[LP_WIDESCREEN].rows, 1, 2)->src == OLS_MOVIES &&
              OlRowNth(kOlPage[LP_WIDESCREEN].rows, 1, 3)->src == OLS_CUTSIDES && OlRowNth(kOlPage[LP_WIDESCREEN].rows, 1, 4)->kind == OLK_BACK,
              "v3.69: Wide Screen: Cut-scene View, Movies, Menu Sides, Back (both layouts)");
        CHECK(OlParent(LP_WIDESCREEN, 1) == LP_DISPLAY && OlParent(LP_WIDESCREEN, 0) == LP_SOUND && OlParent(LP_YCONTENT, 0) == LP_GAMEPLAY &&
              OlTopOf(LP_WIDESCREEN) == LP_DISPLAY && OlTopOf(LP_YCONTENT) == LP_GAMEPLAY && LP_WIDESCREEN % 3 != LP_DISPLAY % 3 &&
              LP_WIDESCREEN % 3 != LP_SOUND % 3 && LP_YCONTENT % 3 != LP_GAMEPLAY % 3,
              "v3.69: the parents (Wide Screen: Display, or Sound with StockMoves=0) and the slots");
        CHECK(OlRowCount(kOlPage[LP_SOUND].rows, 1) == 10 && OlRowCount(kOlPage[LP_SOUND].rows, 0) == 10, "v3.69: Sound 10 / 10 rows (no Movies there any more; v3.70 P5: + Frame Pacing with StockMoves=0; v3.73 P1: + Voice Volume)");
    }
    TestWeights();  // v3.65 RZ365A
    TestChancesG2();  // v3.80 G2
    {   // v3.64 OL364
        const int fx = FixLines();
        CHECK(fx <= OL_FIX_N, "layout.inc's fixed lines: %d of both layouts > OL_FIX_N %d", fx, OL_FIX_N);
        printf("fixed description lines (both layouts): %d of %d\n", fx, OL_FIX_N);
    }
    // the counts of PLAN section 5 (StockMoves=1) and of v3.54 (StockMoves=0)
    {
        // v3.56 RI356: the Randomizer (page 19) 10 -> 8 rows (no Seed / New Seed rows) in both layouts; v3.56 SD356: Sound 7 -> 8 / 4 -> 5
        // v3.58 PV358: Effects 10 -> 11 (+ Filter Strength, Preview; Depth of Field > holds Depth of Field / Strength), page 14
        // Depth of Field 3; StockMoves=0: Effects stays 11 (Renderer to Sound: 5 -> 6)
        // v3.64 OL364 (OA1): Controls (1) 7 -> 9 (+ both FOVs), Camera (11) 9 -> 8 (- World FOV), Player (10) 6 -> 5, Room 302 (12) 10 -> 9, Items (16) 5 -> 6, Powers
        // (18) 9 -> 7, Spirit Key (20) 4; StockMoves=0: Player 5, Camera (11) 9 -> 10 (+ both FOVs), Room 302 6, Items 6, Powers 7, Spirit Key 4
        // v3.65 RZ365A: Combat (13) 7 -> 8 (+ Unbreakable), Items (16) 6 -> 8 (+ Discard Broken, Supply Weights >), Randomizer (19)
        // 8 -> 10 (+ Item Types >, Enemy Types >, Roll Now; - Special Items), the 16 new pages 22 .. 37 (the same with StockMoves=0)
        // v3.66 PK366: Gameplay (5) 8 -> 9 (+ About, L365-8); StockMoves=0: 7 -> 8  (v3.66 MERGE: with IN366's Map Shortcut)
        // v3.106.0 CHP: Randomizer (19) 11 -> 9, Chances (45) 7 -> 8, Item Drops (46) 7 -> 8, Enemy Spawns (49) 7 -> 5; Item Rarity (23) and Fine Tune (48) are empty reserves
        // v3.106.0 SFX: Randomizer (19) 9 -> 11 (+ Random Music, Random Sounds)
        static const int kPlanN[LP_MAX] = { 11 /* v3.69: Cut-scene View, Menu Sides to Wide Screen, + the folder; v3.70 P5: + Frame Pacing */, 10 /* v3.66 IN366: + Map Shortcut */, 11 /* v3.86 U6: - Health Bars >, Curse Meter, + HUD >; v3.95.0 LOAD: + Menu Words; v3.112.0: + Title Menu */, 10 /* v3.73 P1: Sound + Voice Volume */, 11, 11 /* v3.66 PK366: 9; v3.68 C: + Your Content, Log Detail */, 8, 7 /* v3.119.0: - Eileen */, 7 /* v3.93 LENS: + Lens Effect, Lens Strength */, 4, 11 /* v3.97.0 OPTIONS; v3.108.0: + Companion */, 8, 10 /* v3.94.0 MENU */, 10 /* v3.80 L0: + Medallion; v3.81 L0: + Difficulty */, 4 /* v3.83 EN: the fog rows moved to Environment; v3.100.0 JOIN: FOCUS, + Focus Radius */, 8 /* v3.84 OB: + Seen in Visions; v3.83 OV: Enemies + Obscure Victims */, 5 /* v3.80 L0: Items */, 8 /* v3.100.0 HENRY: 7 + Henry's Hand */, 6 /* v3.80 L0: Powers */, 11, 11 /* v4.7.0 BARS: + two; v3.91 LANT: + Lantern; v3.112.0 LSH: + Lantern Shadows */ /* v3.84 PAGE: Environment: the Fog folder + 5 rows + Back (v3.83 EN: 11 with the five fog rows) */, 10 /* v3.84 MC: Steering + Mouse Camera, Mouse Sensitivity; v3.89 W: + See Through Walls */,
                                            4 /* v3.83 HB: 22 Health Bars (3 rows + Back) */, 1 /* v3.80 G2: 22 unused, 23 Item Rarity (6 rows + Back), 24 .. 37 unused */, 9 /* v3.84 PAGE: 24 is the Fog page (8 rows + Back) */, 10 /* v3.94.0 MENU: 6; v3.98.0 ARM: + the hand, 3; MOVE: + Analog Walk */, 1, 11 /* v3.86 U6: 27 HUD; v3.91 LOOK: + HUD Look */, 8 /* v4.7.0 HDBAR */ /* v3.86 U6: 28 HUD > Colours; v3.91 LOOK: + the two cursors */, 1, 1, 6 /* v4.7.0 HDBAR; v4.8.0 HDPIC */, 1, 1, 1, 1, 1, 1, 5 /* v4.7.0 HDBAR */ /* v3.69: Wide Screen */, 2 /* v3.115.0 X1: Packs + Back */ /* v3.69: Your Content (v3.73: 3 -> 11; v3.74 PACKS374: Custom Content, 3) */, 1, 10 /* v3.117.0 REGEN: + Eileen's Regen; v3.97.0 OPTIONS */, 1 /* v3.74 PACKS374: unused */, 1 /* v3.115.0 X1: 43 unused */, 1 /* v3.74: the cheats page; 44 unused */ , 8 /* v3.103.0 CH: + Save Preset */ /* v3.80 L0: Preset, 4 folders, Back */, 9 /* v3.119.0: + Apply */ /* v3.80 G2: Drop Rate, Enemy, Rarity, Chance, Graph, Fine Tune, Back */, 7 /* v3.119.0: + Apply */ /* v3.80 L0: + All Weapons */, 1 /* Fine Tune (48); v3.82 FT: + Enemy, Item Filter, Tuning */, 6 /* v3.119.0: + Apply */ /* v3.80 L0: + All Ghosts, Ghosts Appear */ };  // v3.69 W1: Supply Weights 8, Item Types 9 (+ Weapon Limits)  // v3.63.3 HW3633: Interface (2) 11 -> 10 (HUD Width hidden)  // v3.63 HW363: Interface (2) 10 -> 11 (+ HUD Width)  // v3.62 MERGE: WS362 Display (0) 10 -> 11 (+ Wide Sides), SK362 Powers (18) 6 -> 9, HY362 Room 302 (12) 9 -> 10, Henry's Body (17) 7  // v3.59 CT359: Combat (13) 6 -> 7 (+ Lock-On Walk)  // v3.60 SD360: Sound (3) 8 -> 9 (+ Audio Device)  // v3.61 WS361: Display (0) 9 -> 10 (+ Cut-scene View)
        static const int kV354N[LP_MAX] = { 11, 10, 11 /* v3.86 U6: - Health Bars >, Curse Meter, + HUD >; v3.95.0 LOAD: + Menu Words */, 10 /* v3.69: Renderer, Wide Screen (was Renderer, Cut-scene View, Menu Sides); v3.70 P5: + Frame Pacing; v3.73 P1: + Voice Volume */, 11, 10 /* v3.66 PK366: 8; v3.68 C: + Your Content, Log Detail */, 7, 10 /* v3.112.0: + Title Menu; v3.119.0: - Eileen */, 6 /* v3.93 LENS */, 3, 11 /* v3.97.0 OPTIONS; v3.108.0: + Companion */, 11 /* v3.66 IN366: Camera + Map Shortcut */, 7 /* v3.94.0 MENU */, 10 /* v3.80 L0: + Medallion; v3.81 L0: + Difficulty */, 4 /* v3.83 EN: the fog rows moved to Environment; v3.100.0 JOIN: FOCUS, + Focus Radius */, 8 /* v3.84 OB: + Seen in Visions; v3.83 OV: Enemies + Obscure Victims */, 5 /* v3.80 L0: Items */, 8 /* v3.100.0 HENRY: 7 + Henry's Hand */, 6 /* v3.80 L0: Powers */, 11, 11 /* v4.7.0 BARS: + two; v3.91 LANT: + Lantern; v3.112.0 LSH: + Lantern Shadows */ /* v3.84 PAGE: Environment: the Fog folder + 5 rows + Back (v3.83 EN: 11 with the five fog rows) */, 10 /* v3.84 MC: Steering + Mouse Camera, Mouse Sensitivity; v3.89 W: + See Through Walls */,
                                            4 /* v3.83 HB: 22 Health Bars (3 rows + Back) */, 1 /* v3.80 G2: 22 unused, 23 Item Rarity (6 rows + Back), 24 .. 37 unused */, 9 /* v3.84 PAGE: 24 is the Fog page (8 rows + Back) */, 10 /* v3.94.0 MENU: 6; v3.98.0 ARM: + the hand, 3; MOVE: + Analog Walk */, 1, 11 /* v3.86 U6: 27 HUD; v3.91 LOOK: + HUD Look */, 8 /* v4.7.0 HDBAR */ /* v3.86 U6: 28 HUD > Colours; v3.91 LOOK: + the two cursors */, 1, 1, 6 /* v4.7.0 HDBAR; v4.8.0 HDPIC */, 1, 1, 1, 1, 1, 1, 5 /* v4.7.0 HDBAR */ /* v3.69: Wide Screen */, 2 /* v3.115.0 X1: Packs + Back */ /* v3.69: Your Content (v3.73: 3 -> 11; v3.74 PACKS374: Custom Content, 3) */, 1, 10 /* v3.117.0 REGEN: + Eileen's Regen; v3.97.0 OPTIONS */, 1 /* v3.74 PACKS374: unused */, 1 /* v3.115.0 X1: 43 unused */, 1 /* v3.74: the cheats page; 44 unused */ , 8 /* v3.103.0 CH: + Save Preset */ /* v3.80 L0: Preset, 4 folders, Back */, 9 /* v3.119.0: + Apply */ /* v3.80 G2: Drop Rate, Enemy, Rarity, Chance, Graph, Fine Tune, Back */, 7 /* v3.119.0: + Apply */ /* v3.80 L0: + All Weapons */, 1 /* Fine Tune (48); v3.82 FT: + Enemy, Item Filter, Tuning */, 6 /* v3.119.0: + Apply */ /* v3.80 L0: + All Ghosts, Ghosts Appear */ };  // v3.69 W1: Supply Weights 8, Item Types 9 (+ Weapon Limits)  // v3.65 RZ365A  // v3.63.3 HW3633: Menus (7) 11 -> 10 (HUD Width hidden)  // v3.63 HW363: Menus (7) 10 -> 11 (+ HUD Width, the Interface fallback)  // v3.62 MERGE: WS362 Sound 8 -> 9 (+ Wide Sides, the Display fallback), SK362 Powers 6 -> 9, HY362 Room 302 6 -> 7, Henry's Body 7  // v3.59 CT359: Combat 6 -> 7  // v3.60 SD360: Sound 6 -> 7  // v3.61 WS361: Sound 7 -> 8 (+ Cut-scene View, the Display fallback)
        for (lp = 0; lp < LP_MAX; ++lp) {
            CHECK(OlRowCount(kOlPage[lp].rows, 1) == kPlanN[lp], "StockMoves=1: page %d has %d rows (PLAN section 5: %d)", lp,
                  OlRowCount(kOlPage[lp].rows, 1), kPlanN[lp]);
            CHECK(OlRowCount(kOlPage[lp].rows, 0) == kV354N[lp], "StockMoves=0: page %d has %d rows (v3.54: %d)", lp,
                  OlRowCount(kOlPage[lp].rows, 0), kV354N[lp]);
        }
    }
    (void)t;
    printf("%s: %d checks, %d failed\n", g_fail ? "FAILED" : "OK", g_n, g_fail);
    return g_fail ? 1 : 0;
}
