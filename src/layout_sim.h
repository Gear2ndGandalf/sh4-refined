// v3.54 OL34: the Options layout of the plan's rounds R3 + R4 as data (staging/options_layout/PLAN.md sections 2, 4, 5,
// 6 and 9; its tools/layout_data.py). The page ids and the page tree, and every page's rows in order, each with the
// source it is built from and the plan's key for it (page id, row name). layout.inc builds the Options tables from this;
// test\layout_sim_test.c checks it against the plan's own pages and rows (OL_PLAN_* in ol_words.h, generated from
// layout_data.py): the tree, the slots, Back / Exit, every plan row placed once, and the interim places (R5's stock rows
// and PLAN section 4's fallbacks) named one by one.
// v3.55 OL56 (rounds R5 + R6; staging/v355_layout/BRIEF.md): the stock moves. Every row has a mode: both, StockMoves=1 only
// (the plan's own place of a stock row, R5) or StockMoves=0 only (v3.54's interim place). With [Options] StockMoves=1
// (the default) every page is the plan's section 5 page, row for row; with 0 it is v3.54's interim layout, row for row.
// The test checks both.
#ifndef LAYOUT_SIM_H
#define LAYOUT_SIM_H
#include "ol_words.h"

// ---------------------------------------------------------------- the page ids (PLAN section 6)
// Logical page L lives in physical slot L mod 3. Pages 0-2 are the game's stock pages (its special cases read these ids);
// 3-5 are Refined's top pages; the cycle is 0 .. LP_N - 1 (6: a cycle of 4 or 7 would put the wrap pair in one slot). A
// hidden page's slot differs from its parent's. Ids 14, 17 and 20 stay free.  // v3.58 PV358: 14 is Effects > Depth of Field
// (slot 2; Effects is slot 1); 17 and 20 stay free.  // v3.62 HY362: 17 is Room 302 > Henry's Body (slot 2; Room 302 is
// slot 0); 20 stays free.  // v3.64 OL364: 20 is Powers > Spirit Key (slot 2; Powers is slot 0; OA1-3): no id is free now
// (a new folder page needs LP_MAX raised)
enum {
    LP_DISPLAY, LP_CONTROLS, LP_INTERFACE, LP_SOUND, LP_EFFECTS, LP_GAMEPLAY,
    LP_SUBT,     // Interface > Subtitles (was LP_SUB 6)
    LP_MENUS,    // Interface > Menus (the plan's Pause Menu; PLAN section 4's Interface fallback renames it)
    LP_GRAIN,    // Effects > Film Grain
    LP_SHADOWS,  // Effects > Shadows
    LP_PLAYER,   // Gameplay > Player
    LP_CAMERA,   // Controls > Camera
    LP_R302,     // Controls > Room 302
    LP_COMBAT,   // Gameplay > Combat
    LP_DOF,      // Effects > Depth of Field  // v3.58 PV358 (was LP_FREE14)
    LP_ENEMIES,  // Gameplay > Enemies
    LP_ITEMS,    // Gameplay > Items
    LP_HBODY,    // Room 302 > Henry's Body (the third level)  // v3.62 HY362 (was LP_FREE17)
    LP_POWERS,   // Gameplay > Powers
    LP_RANDO,    // Gameplay > Randomizer
    LP_FXSETUP,  // 20 Effects > Setup (slot 2; Effects is slot 1)  // v3.80 L0: was Powers > Spirit Key (v3.64 OL364, OA1-3; LP_SPIRITKEY)
    LP_STEER,    // Camera > Steering (the third level)
    // v3.65 RZ365A (V365_LAYOUT.md L365-0: LP_MAX 22 -> 38): the Randomizer's Item Types / Enemy Types, Items > Supply Weights
    // and their group pages (the fourth level: Gameplay > Randomizer > Item Types > Supplies). Each id's slot (id mod 3)
    // differs from its parent's
    // v3.80 L0 (LAYOUT_380 section 2): Item Types, Enemy Types, Supply Weights and their 13 group pages are gone. Id 23 is Chances > Item
    // Rarity (slot 2; Chances, id 45, is slot 0): unit G2 fills its rows. The other 15 ids (22, 24 .. 37) are Back-only shells (OlUnusedPage),
    // as 40, 41, 42 and 44 since v3.74: no id is renumbered, LP_MAX stays 50; slots 0 / 1 / 2 five times each for later folders
    LP_HEALTHBARS,   // 22 HUD > Health Bars (slot 1; HUD is slot 0)  // v3.86 U6: was Interface > Health Bars  // v3.83 HB: was LP_FREE22 (unused; was Item Types > Supplies)
    LP_RARITY,       // 23 Chances > Item Rarity (was Items > Supply Weights)
    LP_FOG,          // 24 Effects > Environment > Fog (slot 0; Environment is slot 2)  // v3.84 PAGE: was LP_FREE24 (unused)
    LP_EBODY,        // 25 Room 302 > Eileen's Body (slot 1; Room 302 is slot 0)  // v3.94.0 MENU: was LP_FREE25 (unused)
    LP_FREE26,
    LP_HUD,          // 27 Interface > HUD (slot 0; Interface is slot 2)  // v3.86 U6: was LP_FREE27 (unused)
    LP_HUDCOL,       // 28 HUD > Colours (slot 1; HUD is slot 0)          // v3.86 U6: was LP_FREE28 (unused)
    LP_FREE29, LP_FREE30, LP_FREE31, LP_FREE32, LP_FREE33, LP_FREE34,
    LP_FREE35, LP_FREE36, LP_FREE37,  // 25 .. 37 (but 27, 28) unused (were Item Types, Enemy Types, Supply Weights and their group pages)
    // v3.69 (the Options Layout session's v369 layout, LP_MAX 38 -> 40): the two new folder pages
    LP_WIDESCREEN,   // 38 Display > Wide Screen (slot 2; Display is slot 0): Cut-scene View, Movies, Menu Sides, Back
    LP_YCONTENT,     // 39 Gameplay > Your Content (slot 0; Gameplay is slot 2): Your Content, Your Cheats, packs 1-5, More Packs, Presets, Reload Now, Back
    // v3.73 P3 / P4 (CONTRACT_P3P4.md 1.1, LP_MAX 40 -> 43): the dynamic pages (dynrows.inc)
    LP_YC_MORE,      // 40 Your Content > More Packs (slot 1; Your Content is slot 0): packs 6-15, Back
    LP_PEILEEN,      // 41 Player > Eileen (slot 2; Player is slot 1): Playable Eileen's settings (peopt.inc)  // v3.97.0 OPTIONS (was LP_PRESETS, unused since v3.74)
    LP_PRESETS_MORE, // 42 Presets > More Presets (slot 0; Presets is slot 2): presets 8-17, Back
    // v3.74 MENU374B (NOTES_MENU374.md Part C item 2, LP_MAX 43 -> 45): a pack's own page with its cheats (dynamic slots 35 .. 44,
    // shared: the two pages are never on screen together). No folder row opens them: a pack row / Your Cheats does (OlDynOpened)
    LP_YC_PACK,      // 43 Your Content > <pack> (slot 1; Your Content is slot 0): opened by packs 1-5 and Your Cheats
    LP_YC_PACK2,     // 44 More Packs > <pack> (slot 2; More Packs is slot 1): opened by packs 6-15
    // v3.78 CH378 (LP_MAX 45 -> 50): the Chances pages (the table pages' graph sits below their rows). A page never shares its slot
    // (id mod 3) with its parent (SubScreen loads the child into its own slot): 45 / 46 / 47 / 48 / 49 = slots 0 / 1 / 2 / 0 / 1
    LP_CHANCES,      // 45 Randomizer > Chances (slot 0; Randomizer is slot 1): Preset, the four shares, Enemy Drops, Item Spawns, Enemy Spawns
    LP_DROPS,        // 46 Chances > Enemy Drops (slot 1; Chances is slot 0): a table page
    LP_ITEMSP,       // 47 Chances > Item Spawns (slot 2; Chances is slot 0): a table page (v3.78 CH378b)
    LP_FINETUNE,     // 48 Enemy Drops > Fine Tune (slot 0; Enemy Drops is slot 1): a table page
    LP_ENEMYSP,      // 49 Chances > Enemy Spawns (slot 1; Chances is slot 0): a table page (v3.78 CH378b)
    LP_MAX };
#define LP_V74_END 45  // v3.78 CH378: the first id after the v3.74 pages (the V73 title / slot ranges below stay pinned to 40 .. 44)
#define LP_N 6
typedef char OlCycleOk[LP_N % 3 != 1 && LP_MAX == 50 && LP_MAX == LP_V74_END + 5 && LP_CHANCES % 3 != LP_DROPS % 3 && LP_RARITY % 3 != LP_CHANCES % 3 && LP_FXSETUP % 3 != LP_EFFECTS % 3 && LP_HEALTHBARS % 3 != LP_HUD % 3 && LP_HUD % 3 != LP_INTERFACE % 3 && LP_HUDCOL % 3 != LP_HUD % 3 /* v3.83 HB; v3.86 U6 */ && LP_CHANCES % 3 != LP_ITEMSP % 3 && LP_CHANCES % 3 != LP_ENEMYSP % 3 && LP_DROPS % 3 != LP_FINETUNE % 3 ? 1 : -1];  // v3.74 MENU374B: 45 (+ the two pack pages)  // v3.73: 43 (+ More Packs, Presets, More Presets)  // v3.69: 40 (was 38; v3.65 RZ365A: 38, was 22)
#define OL_ROWS 12      // the most rows a page's table holds (the end mark after it)
#define OL_MAX_ROWS 11  // PLAN section 4: 11 rows at most (pitch 24: the last row ends at y 360, where the description starts)
// v3.64 OL364: the fixed description getters layout.inc hands out (OlFixDesc: one per distinct line of a folder, a Back or a
// value row with a line of its own; test\layout_sim_test.c counts each layout's lines): 25 with StockMoves=1 now (+ the
// Spirit Key folder's line and "Back to Powers."), so 24 -> 32
// v3.65 RZ365A: + the new folders', action rows' and Back rows' lines (test\layout_sim_test.c: 47 of both layouts): 32 -> 56
// v3.73 P3 / P4: + the dynamic pages' folder and Back lines (test\layout_sim_test.c: 57 of both layouts): 56 -> 64
#define OL_FIX_N 64

// v3.65 RZ365A: W-A's texts in the MSG_V65 block (DESIGN 8; offsets from MSG_V65; sh4windowmod.c MsgText routes them). The
// block's other owners: W-R 32 .. 79, W-B 80 .. 85, W-C 86 .. 90, W-D 91 .. 95, W-E 320 .. 335 (Unbreakable, Discard Broken)
#define V65_TITLE0 0     // 0 .. 15     look.inc: "Parent > Page" of pages 22 .. 37 (LP_MAX - 22 = 16); v3.80 L0: only page 23's (Item Rarity) is read of them, the shells never show (IDS_380.md)
#define V65_WHY0 16      // 16 .. 31    wtrows.inc: the grey reasons, weights_sim.h WTW_* - 1 (WtWhyTextOffset); v3.67 WP367: 30, 31 used (was 16 .. 29)
#define V65_LABEL0 96    // 96 .. 150   the weight rows' labels: Item Types' 34, then Enemy Types' 21 (Supply Weights' rows use
#define V65_LABEL_N 55   //             Item Types' labels: the same 34 names)
#define V65_VALUE0 151   // 151 .. 239  a share text ("21.2 %") per weight row (its arg 0 .. 88)
#define V65_LINE0 240    // 240 .. 252  the weight rows' lines (12 distinct today)
#define V65_LINE_N 13
#define V65_GREY 253     // look.inc: the cursor row's grey line (its reason, then its own line); 254, 255 free
#define V65_OL4X0 256    // 256 .. 319  layout.inc's text pool, continued (OL4_N 192 -> 256)
// v3.69: pages 38 and 39 (Wide Screen, Your Content) do not fit V65's 16 title ids (22 .. 37): their titles are MSG_V66 + V66_TITLE38 / + 1
// (X-PK's reserved block, free: P1 112 .. 115, P4 116 .. 121, P5 122 / 123; MSG_END unchanged)
#define V66_TITLE38 124
typedef char V65IdsFit[V65_LABEL0 + V65_LABEL_N == V65_VALUE0 && V65_VALUE0 + 89 == V65_LINE0 && V65_LINE0 + V65_LINE_N == V65_GREY &&
                       V65_GREY < V65_OL4X0 && V65_OL4X0 + 64 == 320 && 38 - 22 <= 16 && LP_MAX == 50 && V66_TITLE38 + 2 <= 128 ? 1 : -1];  // v3.73: LP_MAX 43 (was LP_MAX - 38 <= 2):
// pages 38 / 39 keep MSG_V66 + 124 / 125; pages 40 .. 42's titles are MSG_V73 + DY_TITLE40 + 0 .. 2 (dynrows.inc)
// v3.73 (CONTRACT_P3P4.md 1.2 item 11): the V66 title range is PINNED to pages 38 / 39 (offsets 124, 125). It must never
// follow LP_MAX: with 43 it would take 126 (modrows.inc CH_GREY_ID, Your Cheats' grey line), 127 and 128 (rzmon.inc's first
// text, Ghosts Appear). look.inc LkText and sh4windowmod.c MsgText both ask OlV66TitleLp; test\layout_sim_test.c checks it
#define V66_TITLE_END (V66_TITLE38 + 2)
static int OlV66TitleLp(int k) { return k >= V66_TITLE38 && k < V66_TITLE_END ? 38 + (k - V66_TITLE38) : -1; }  // MSG_V66 + k: a title's page, or -1
// v3.73 P3 / P4 (CONTRACT_P3P4.md 1.4): the MSG_V73 block (128 ids; sh4windowmod.c's enum MSG_V73 = MSG_V66 + 160), by offset
#define DY_LABEL0 0     // 0 .. 34     the label of dynamic slot k (dynrows.inc g_dyTxt[k][0])
#define DY_LINE0 35     // 35 .. 69    the line of dynamic slot k (g_dyTxt[k][1])
#define DY_VFOLDER 70   // 70          the value word "Off (folder)"
#define DY_TITLE40 71   // 71 .. 73    "Parent > Page" of pages 40, 41, 42 (look.inc)
#define V73_N 128       // 98 .. 127 free
// v3.74 MENU374B (NOTES_MENU374.md Part C item 2): titles 74 / 75 (pages 43 / 44: DY_TITLE40 + 3 / + 4), then a second run of
// slot texts for slots 35 .. 44 (the first run 0 .. 69 cannot grow in place: 70 .. 73 are taken), and two fixed words
#define DY_N0 35        //             the first run's slots (0 .. 34)
#define DY_LABEL1 76    // 76 .. 85    the label of dynamic slot 35 + j
#define DY_LINE1 86     // 86 .. 95    the line of dynamic slot 35 + j
#define DY_CHGREY 96    // 96          "Needs Your Cheats on." (packrows.inc: a cheat row's grey reason)
#define DY_MORE 97      // 97          "N more: switch them in Content Manager." (the words; the row's own line carries N)
#define DY_END1 98      //             the end of the v3.74 run (sh4windowmod.c MsgText: DyText answers 76 .. 97)
// v3.78 CH378: the Chances pages' texts in the free end of the block: titles of pages 45 .. 47 (look.inc), the value texts of the
// 18 value rows (chances.inc CnText), Enemy Drops' grey reason "Never dies." and Fine Tune's folder line
#define CN_TITLE0 98     // 98 .. 100   "Parent > Page" of pages 45, 46, 47
// v3.80 G2: 101 .. 111 and 116 .. 122 are free (the value texts moved to MSG_V65 + CN_V65_VAL0 + row, IDS_380.md: G2's range 96 .. 150)
#define CN_WHY0 112      // 112         "Never dies."
#define CN_LINE0 113     // 113         Fine Tune's folder line with its count
#define CN_TITLE1 114    // 114 .. 115  "Parent > Page" of pages 48, 49 (CnTitleOff)
#define CN_WHY1 116      // 116         v3.80 G2: "No item has this rarity."
#define CN_LINE1 123     // 123         the Preset row's line while its confirm waits
#define CN_END 124
#define CN_V65_VAL0 V65_LABEL0  // v3.80 G2: the value text of Chances row r (r < CNR_VALN) is MSG_V65 + 96 + r (chances.inc CnText; sh4windowmod.c MsgText)
// the title text id (offset from MSG_V73) of page lp 45 .. 49, and its inverse (-1 = not a title id)
static int CnTitleOff(int lp) { return lp - LP_V74_END < 3 ? CN_TITLE0 + (lp - LP_V74_END) : CN_TITLE1 + (lp - LP_V74_END - 3); }
static int CnTitleLp(int k) { return k >= CN_TITLE0 && k < CN_TITLE0 + 3 ? LP_V74_END + (k - CN_TITLE0) : k >= CN_TITLE1 && k < CN_TITLE1 + 2 ? LP_V74_END + 3 + (k - CN_TITLE1) : -1; }
typedef char V73IdsFit[DY_LINE0 == DY_LABEL0 + DY_N0 && DY_VFOLDER == DY_LINE0 + DY_N0 && DY_TITLE40 == DY_VFOLDER + 1 &&
                       DY_TITLE40 + (LP_V74_END - 40) == DY_LABEL1 && DY_LINE1 == DY_LABEL1 + 10 && DY_CHGREY == DY_LINE1 + 10 &&
                       DY_MORE == DY_CHGREY + 1 && DY_END1 == DY_MORE + 1 && DY_END1 <= V73_N ? 1 : -1];

// ---------------------------------------------------------------- the row kinds
enum {
    OLK_END,     // the end of a page's list
    OLK_VALUE,   // a copy of an existing record (a setting, a volume bar, the Seed, New Seed)
    OLK_SCREEN,  // a copy of a value-less stock record that opens the game's own screen (Brightness, Gamma, Buttons): drawn as a folder
    OLK_COMBO,   // a copy of a record with a value whose Enter opens page arg (Subtitles until R5)
    OLK_FOLDER,  // a new value-less row that opens page arg
    OLK_CAMSW,   // the camera switch: Option 6's Camera record, its values in the plan's order (Game first)
    OLK_CAM,     // a new camera setting row: arg = the camera's row (OL_CAM_*), the same settings as the pause Extra Menu > Camera
    OLK_BACK,    // the last row of a hidden page
    OLK_EXIT,    // the last row of a top page (the game's Exit)
    // v3.65 RZ365A (DESIGN 8): a weight row (arg = weights_sim.h WT_ARG_*: its list and entry; wtrows.inc's thunks, its value
    // a share "21.2 %"; built new, no origin record) and an action row (value-less, Enter acts: Roll Now; its
    // input the source's function, built new; no folder triangle)
    OLK_WEIGHT,
    OLK_ACTION,
    // v3.73 P3 / P4 (CONTRACT_P3P4.md 1.3): a dynamic row: its label, value and line come from dynrows.inc; arg = its dynamic
    // slot 0 .. DY_N - 1 (35). Drawn white with no triangle (not an OlBlueKind); the page is recomposed at Options open
    OLK_DYN,
    // v3.78 CH378: a Chances row (arg = CHR_*; chances.inc: its thunks, its value text, its line)
    OLK_CHANCE
};
// the Chances rows' args (chances.inc). 0 .. 4 = chances_sim.h's CNG_* (the group-step rows: All Ghosts / All Weapons on Item Spawns / All Weapons on Item
// Rarity; 1 and 2 are the retired Healing / Ammo Share). v3.80 G2: Enemy Drops' Rarity picker + Chance, Item Rarity's six rows
enum { CNR_GHOST, CNR_HEAL, CNR_AMMO, CNR_WEAPON, CNR_RWEAPON, CNR_ENEMY, CNR_DRARITY, CNR_DCHANCE, CNR_GRAPH, CNR_ITEM, CNR_CHANCE,
       CNR_PRESET, CNR_ISITEM, CNR_ISSHARE, CNR_ISGRAPH, CNR_ESITEM, CNR_ESSHARE, CNR_ESGRAPH,  // v3.78 CH378b
       CNR_RITEM, CNR_RRARITY, CNR_RSHARE, CNR_RGRAPH,  // v3.80 G2: Item Rarity
       CNR_FENEMY, CNR_FILTER, CNR_TUNING,  // v3.82 FT: Fine Tune's Enemy, Item Filter and Tuning
       CNR_SAVEP,  // v3.103.0 CH: Chances > Save Preset (the rows with a value text end here)
       CNR_FOLLOW, CNR_RESET, CNR_ISRESET, CNR_ESRESET, CNR_RRESET, CNR_N };
#define CNR_VALN 26  // the rows with a value text (v3.103.0 CH: + 1; 0 .. 25: MSG_V65 + CN_V65_VAL0 + r; v3.82 FT: + 3)
#define CN_CAND_MAX 768  // v3.105.0 EILEEN WPN: 21 + 18 x 39 = 723 (was 640)  // v3.82 FT: valbox.inc VbxChancesWidest asks at most this many candidates per row (Fine Tune's Enemy row has 21 + 16 x 34 = 565)
typedef char CnrFit[CNR_RWEAPON == 4 && CNR_SAVEP == CNR_VALN - 1 && CNR_TUNING == CNR_SAVEP - 1 && CNR_RGRAPH == CNR_FENEMY - 1 && CNR_N == 31 && CN_V65_VAL0 + CNR_VALN <= V65_VALUE0 ? 1 : -1];
// the camera's rows (camera.inc CAMR_*, checked equal in layout.inc)
#define OL_CAM_ENABLE   0
#define OL_CAM_DIST     1
#define OL_CAM_SIDE     2
#define OL_CAM_HEIGHT   3
#define OL_CAM_TILT     4
#define OL_CAM_TURN     5
#define OL_CAM_TILTSPD  6
#define OL_CAM_INVX     7
#define OL_CAM_INVY     8
#define OL_CAM_WALL     9
#define OL_CAM_MARGIN   10
#define OL_CAM_FIXED    11
#define OL_CAM_N        12

// ---------------------------------------------------------------- the sources (layout.inc finds each record by its input)
enum {
    OLS_NONE,
    // Display (stock page 0 and Option 4)
    OLS_RES, OLS_ASPECT, OLS_DISPMODE, OLS_MONITOR, OLS_FPS, OLS_BRIGHT, OLS_GAMMA, OLS_SNDMODE, OLS_BGM, OLS_SE, OLS_RENDERER,
    // Controls (stock page 1, Option 4's FOVs, Room 302)
    OLS_BUTTONS, OLS_DEFSPEED, OLS_VIB, OLS_OMNI, OLS_HEADBOB, OLS_LEFTRIGHT, OLS_INVLOOK, OLS_FOV, OLS_FOVFP, OLS_CAMSW,
    OLS_R3_DOWN, OLS_R3_UP, OLS_R3_FEEL, OLS_R3_WALK,
    // Interface (stock page 2, Option 5's Curse Meter / Enemy Health, Option 6, Menu Font, Start-Up, Subtitle Style)
    OLS_LANG, OLS_SUBTITLES, OLS_HGAUGE, OLS_ICONS, OLS_GRAIN_SW, OLS_SHADOW_SW, OLS_BLOOD, OLS_ENEMYHP, OLS_CURSE,
    OLS_EM0, OLS_EM1, OLS_EM2, OLS_EM3, OLS_EM4, OLS_EM5, OLS_SAVEBANKS, OLS_MENUFONT, OLS_STARTUP,
    OLS_SUB0, OLS_SUB1, OLS_SUB2, OLS_SUB3, OLS_SUB4, OLS_SUB5,
    // Sound (v3.52's Sound page)
    OLS_WIDTH, OLS_REVERB, OLS_NIGHT,
    OLS_SNDBG,  // v3.56 SD356: Sound > Background
    OLS_SNDDEV,  // v3.60 SD360: Sound > Audio Device (sndfollow.inc SdvIn)
    OLS_MENUWORDS,  // v3.95.0 LOAD: Interface > Menu Words ([Options] MenuWords; words.inc WdFillRow; no origin page: OlSrcNew)
    OLS_VOICE,  // v3.73 P1: Sound > Voice Volume (sound.inc SndVoiceIn)
    // Effects (the Screen Effects page, the Shadows page)
    OLS_FILTER, OLS_CUT, OLS_BLOOM, OLS_GRADE, OLS_LENS, OLS_DOF, OLS_BLUR, OLS_NSTR, OLS_NTYPE, OLS_NCOL, OLS_SHEDGE, OLS_SHDARK,
    OLS_FSTR, OLS_PREVIEW,  // v3.58 PV358: Effects > Filter Strength, Preview (preview.inc PvFsIn / PvModeIn)
    // Gameplay (Option 5 and its folders)
    OLS_MOVE, OLS_REGEN, OLS_MED, OLS_GRAB, OLS_NOCLIP, OLS_OHK, OLS_PACT, OLS_QC, OLS_STEAL, OLS_AMMO,
    OLS_SHINE, OLS_TOOLBELT, OLS_STACKS, OLS_DROPS, OLS_COPIES, OLS_FOLLOW, OLS_PURSUIT, OLS_REVIVE, OLS_FADEIN,
    OLS_DP, OLS_AI, OLS_ECHO, OLS_ECHON, OLS_GT,
    OLS_RZ_ITEMS, OLS_RZ_R302, OLS_RZ_MON, OLS_RZ_GHOSTS, OLS_RZ_OUTFIT, OLS_RZ_PERVISIT,  // v3.56 RI356: PERVISIT = Reroll Visits; - SEED, NEW (the rows are gone)  // v3.65 RZ365A: R302 = Include Room; - KEEP (Special Items retired, L365-1)
    OLS_LOCKWALK,  // v3.59 CT359: Gameplay > Combat > Lock-On Walk (omnilatch.inc LwIn, on the Player origin page)
    OLS_CUTVIEW,  // v3.61 WS361: Display > Cut-scene View (widescreen.inc WsIn, on the Presentation origin page)
    OLS_CUTSIDES,  // v3.62 WS362: Display > Cut-scene Sides (widescreen.inc WsSidesIn, on the Presentation origin page)  // v3.62 MERGE: right after OLS_CUTVIEW (WS362's note), then SK362's and HY362's sources
    OLS_SPKEY, OLS_SPDUR, OLS_SPCOOL,  // v3.62 SK362: Gameplay > Powers > Spirit Key / Duration / Cooldown (spiritkey.inc, the Special origin page)
    OLS_HB_BODY, OLS_HB_HEAD, OLS_HB_EYE, OLS_HB_BACK, OLS_HB_DOWN, OLS_HB_NEAR,  // v3.62 HY362: Henry's Body (hbody.inc HyIn0 .. 5, on OP_R302)
    OLS_EB_BODY, OLS_EB_HEAD, OLS_EB_EYE, OLS_EB_AHEAD, OLS_EB_FEEL,  // v3.94.0 MENU: Eileen's Body (ebody_rows.inc EyIn0 .. 4)
    // v3.63.3 HW3633: OLS_HUDW (v3.63 HW363, the last source) removed: HUD Width is hidden, every source must be placed once
    // v3.65 RZ365A: One Weapon Mode on Item Types and on Supply Weights (one setting, two rows: W-R's RzInOneWpn), the action
    // rows (W-R's RzInRollNow; v3.77.1: the two Roll Weights rows are gone), Combat > Unbreakable (W-E's UbIn) and Items > Discard Broken
    // (W-E's DcIn; DISCARD_DESIGN.md 9, was OLS_PUTDOWN)
    OLS_RZ_ONEWPN_I, OLS_RZ_ONEWPN_S, OLS_RZ_ROLLNOW, OLS_UNBREAK, OLS_DISCARD,
    OLS_MAPSC,  // v3.66 IN366: Controls > Map Shortcut (mapprompt.inc MpIn; no origin page: built by layout.inc OlSrcNew)
    OLS_ABOUT,  // v3.66 PK366: Gameplay > About (L365-8, the in-game credits; layout.inc OlAboutIn: an action that does nothing)
    // v3.68 C (the Options Layout session's v3.68 proposal, V365_LAYOUT.md): Gameplay > Your Content ([Custom] Enabled; custom.inc
    // CuSetEnabled) and Log Detail ([Log] Level; logcore.inc LogLevelSet); modrows.inc's handlers, no origin page (OlSrcNew)
    OLS_RZ_LIMITS_I, OLS_RZ_LIMITS_S,
    OLS_RZ_GHOSTSAPPEAR,  // v3.70 P4: Enemy Types > Story Ghosts > Ghosts Appear ([Randomizer] StoryGhosts; no origin page: OlSrcNew)
    // (v3.69 P4, the two above: Randomizer > Item Types / Items > Supply Weights > Weapon Limits (one setting, two rows; no origin page)
    OLS_SEETHRU,  // v3.89 W: Controls > Camera > Steering > See Through Walls ([Camera] SeeThrough; walls.inc StwFillRow; no origin page: OlSrcNew)
    OLS_LENSFX, OLS_LENSSTR,  // v3.93 LENS: Effects > Film Grain > Lens Effect, Lens Strength (fxrows.inc FxrFillRow; no origin page: OlSrcNew)
    OLS_LANTERN,  // v3.91 LANT: Effects > Environment > Lantern (fxrows.inc FxrFillRow; no origin page: OlSrcNew)
    OLS_CUSTOM, OLS_LOGDETAIL,
    OLS_MOVIES,  // v3.69 P1 I3: Display > Wide Screen > Movies (movies.inc; no origin page, built in OlSrcNew)
    OLS_CHEATS,  // v3.69 P5: Gameplay > Your Content > Your Cheats ([Custom] Cheats; cheats.inc CheSetEnabled; modrows.inc CheRowIn; no origin page: built by OlSrcNew)
    OLS_PACING,  // v3.70 P5: Display > Frame Pacing (pacediag.inc FpcRowIn; no origin page: built by OlSrcNew)
    // v3.80 L0: reserved for unit E4 (Effects > Depth of Field > Fog, Fog Density, Fog Colour, Fog Scatter): no row yet, so no source is
    // placed (test\layout_sim_test.c exempts them as OLS_CUSTOM / OLS_CHEATS); E4 adds the rows to kOlDof and the layout.inc cases
    OLS_FOG, OLS_FOGDEN, OLS_FOGCOL, OLS_FOGSCAT,
    // v3.81 L0: Effects > Setup > Darkness (fxrows.inc; E3's pass reads g_fxDark), Effects > Depth of Field > Fog Style (fxrows.inc; F2 reads
    // g_fxFogStyle), Gameplay > Combat > Difficulty (difficulty.inc; R2): built by layout.inc OlSrcNew, no origin page
    OLS_DARK, OLS_FOGSTYLE, OLS_DIFF,
    OLS_OBSCURE,  // v3.83 OV: Gameplay > Enemies > Obscure Victims ([Gameplay] ObscureVictims; obscure.inc; no origin page: OlSrcNew)
    // v3.83 HB: Interface > Health Bars > Opacity, Placement (hudbars.inc HbxFillRow; no origin page: OlSrcNew)
    OLS_HBOPAC, OLS_HBPLACE,
    // v3.84 PAGE: Effects > Environment > Fog > Wisps, Ground Fog, In Cutscenes (fxrows.inc FxrFillRow; no origin page: OlSrcNew)
    OLS_FOGWISP, OLS_FOGGROUND, OLS_FOGCUT,
    // v3.84 MC: Controls > Camera > Steering > Mouse Camera, Mouse Sensitivity (camera.inc CmFillRow; no origin page: OlSrcNew)
    OLS_MOUSECAM, OLS_MOUSESENS,
    OLS_OBREVEAL,  // v3.84 OB: Gameplay > Enemies > Seen in Visions ([Gameplay] ObscureReveal; obscure.inc ObRevFillRow; no origin page: OlSrcNew)
    // v3.86 U6: Interface > HUD and HUD > Colours ([HUD]; hudset.inc HstFillRow; no origin page: OlSrcNew), in the order of
    // hudset_fwd.h's HUDR_*: OLS_HUDSTYLE + r is row r
    OLS_HUDSTYLE, OLS_HUDCOLOUR, OLS_HUDLINE, OLS_HUDRING, OLS_HUDSIZE, OLS_HUDOPAC, OLS_HUDCHARGE, OLS_HUDREGEN, OLS_HUDBELT, OLS_HUDEYE,
    OLS_HUDWCUR, OLS_HUDICUR, OLS_HUDLOOK,  // v3.91 LOOK: still HUDR_*'s order
    OLS_EB_ARM, OLS_EB_ARMNEAR, OLS_EB_ARMDELAY,  // v3.98.0 ARM: her reaching hand (ebody_rows.inc EyIn5 .. 7); at the end: no other source's number moves
    OLS_EB_PAD,  // v3.98.0 MOVE: Analog Walk (EyIn8)
    OLS_DOFRAD,  // v3.100.0 FOCUS: Effects > Depth of Field > Focus Radius (fxrows.inc FxrFillRow; no origin page: OlSrcNew)
    OLS_HB_HAND,  // v3.100.0 HENRY: his reaching hand (hbody.inc HyIn6); at the end: no other source's number moves
    OLS_N };

// one row: its kind, source (OLS_*), argument (a folder's / combo's page; a camera row), a label / line of its own (NULL =
// the record's), and the plan's key: page id and row name in layout_data.py (pp2 / pn2: a second plan row it also stands
// for, the combo row until R5). A key on another page than the row's own is an interim place (kOlInterim).
// v3.55 OL56: + the row's mode (OLM_*): in both layouts, only with StockMoves=1 (R5's places), only with StockMoves=0
// (v3.54's interim places)
enum { OLM_BOTH, OLM_MOVES, OLM_STOCK };
typedef struct {
    unsigned char kind, src, arg;
    const char *label, *desc;
    const char *pp, *pn, *pp2, *pn2;
    unsigned char mode;  // v3.55 OL56
} OlRowDef;
#define OLX(mode, kind, src, arg, label, desc, pp, pn) { kind, src, arg, label, desc, pp, pn, 0, 0, mode }  // v3.55 OL56
#define OLR(kind, src, arg, label, desc, pp, pn) OLX(OLM_BOTH, kind, src, arg, label, desc, pp, pn)
#define OLV(src, pp, pn) OLR(OLK_VALUE, src, 0, 0, 0, pp, pn)
#define OLF(page, label, desc, pp, pn) OLR(OLK_FOLDER, OLS_NONE, page, label, desc, pp, pn)
#define OLC(cam, label, desc, pp, pn) OLR(OLK_CAM, OLS_NONE, cam, label, desc, pp, pn)
// v3.55 OL56: a row of one layout only (_M: StockMoves=1, R5's place; _S: StockMoves=0, v3.54's interim place)
#define OLR_M(kind, src, arg, label, desc, pp, pn) OLX(OLM_MOVES, kind, src, arg, label, desc, pp, pn)
#define OLR_S(kind, src, arg, label, desc, pp, pn) OLX(OLM_STOCK, kind, src, arg, label, desc, pp, pn)
#define OLV_M(src, pp, pn) OLR_M(OLK_VALUE, src, 0, 0, 0, pp, pn)
#define OLV_S(src, pp, pn) OLR_S(OLK_VALUE, src, 0, 0, 0, pp, pn)
#define OLF_M(page, label, desc, pp, pn) OLR_M(OLK_FOLDER, OLS_NONE, page, label, desc, pp, pn)
#define OLF_S(page, label, desc, pp, pn) OLR_S(OLK_FOLDER, OLS_NONE, page, label, desc, pp, pn)
#define OL_BACK(line) OLR(OLK_BACK, OLS_NONE, 0, OLW_BACK, line, 0, 0)
#define OL_EXIT OLR(OLK_EXIT, OLS_NONE, 0, 0, 0, 0, 0)
#define OL_END OLR(OLK_END, OLS_NONE, 0, 0, 0, 0, 0)
// v3.65 RZ365A: an action row (its own label and line) and a weight row (from ol_words.h's OL_PLAN_W_<PAGE>: the arg, the plan's
// page id and row name; its label is the row name, its line the plan's; layout.inc gives them their MSG_V65 ids, not the pool's)
#define OLA(src, label, desc, pp, pn) OLR(OLK_ACTION, src, 0, label, desc, pp, pn)
#define OLWT(arg, pp, pn, line, sect, key) OLR(OLK_WEIGHT, OLS_NONE, arg, 0, line, pp, pn),
// v3.73 (CONTRACT_P3P4.md 1.3): a dynamic row (slot = its dynamic slot; no source: each source stays placed once)
#define OLDYN(slot, pp, pn) OLR(OLK_DYN, OLS_NONE, slot, 0, 0, pp, pn)
#define DY_N 45  // the dynamic slots (dynrows.inc's table: 0 .. 4 packs 1-5, 5 Reload Now, 6 .. 15 packs 6-15, 16 Undo, 17 Save,
                 // 18 .. 24 presets 1-7, 25 .. 34 presets 8-17; v3.74 MENU374B: 35 the pack's switch, 36 .. 44 cheats 1-9: pages 43 / 44)
// v3.66 PK366: Gameplay > About's line: the plan's line 1 with the build's version, then the testers (about_sim.h
// AboutBuild; layout.inc OlAboutInit fills it before the rows are built). Until then: the plan's line 1.
static char g_olAboutDesc[160] = OLW_GAMEPLAY_ABOUT_D;

static const OlRowDef kOlDisplay[] = {
    OLV(OLS_RES, "display", "Resolution"),  // row 0 (R0: the exit scan's page 0 row 0 call carries Aspect Ratio / Display Mode / Monitor)
    OLV(OLS_ASPECT, "display", "Aspect Ratio"),
    OLV(OLS_DISPMODE, "display", "Display Mode"),
    OLV(OLS_MONITOR, "display", "Monitor"),
    OLV(OLS_FPS, "display", "Frame Rate"),
    OLV_M(OLS_PACING, "display", "Frame Pacing"),  // v3.70 P5 (Display 11; StockMoves=0: on Sound, as Renderer)
    OLV_M(OLS_RENDERER, "display", "Renderer"),  // v3.77 BLUE377: before the blue folders (one block: Wide Screen, Brightness, Gamma)  // v3.55 OL56: back on Display (R5 moved the sound rows off it)
    OLF_M(LP_WIDESCREEN, OLW_DISPLAY_WIDE_SCREEN_L, OLW_DISPLAY_WIDE_SCREEN_D, "display", "Wide Screen"),  // v3.69: the folder holding Cut-scene View, Movies and Menu Sides (Display 10; StockMoves=0: on Sound, as Renderer)
    OLR(OLK_SCREEN, OLS_BRIGHT, 0, 0, 0, "display", "Brightness"),
    OLR(OLK_SCREEN, OLS_GAMMA, 0, 0, 0, "display", "Gamma"),
    OLV_S(OLS_SNDMODE, "sound", "Sound Mode"),  // interim (StockMoves=0): value-only, no Enter
    OLV_S(OLS_BGM, "sound", "Music Volume"),     // interim (StockMoves=0): still "BGM Volume" (the bar is drawn by label id 0x25)
    OLV_S(OLS_SE, "sound", "SFX Volume"),    // interim (StockMoves=0): still "SE Volume" (0x26)
    OL_EXIT, OL_END };
static const OlRowDef kOlControls[] = {
    OLV(OLS_DEFSPEED, "controls", "Default Speed"),
    OLV(OLS_VIB, "controls", "Vibration"),
    OLV(OLS_OMNI, "controls", "Analog Movement"),
    OLV_S(OLS_HEADBOB, "room302", "Head Bob"),        // interim (StockMoves=0): above Camera (PLAN section 4)
    OLV_S(OLS_LEFTRIGHT, "room302", "Turn or Strafe"),  // interim (StockMoves=0)  // v3.57 OLP1: the plan's name (was Left / Right)
    OLV_S(OLS_INVLOOK, "room302", "Invert Look"),     // interim (StockMoves=0)
    // v3.64 OL364: OA1-1 both FOV rows on Controls, side by side, above their folders (StockMoves=0: on Camera, FALLBACK_RELIEF)
    OLR_M(OLK_VALUE, OLS_FOV, 0, OLW_CONTROLS_WORLD_FOV_L, 0, "controls", "World FOV"),  // v3.64 OL364
    OLR_M(OLK_VALUE, OLS_FOVFP, 0, OLW_CONTROLS_ROOM_302_FOV_L, 0, "controls", "Room 302 FOV"),  // v3.64 OL364
    OLV_M(OLS_MAPSC, "controls", "Map Shortcut"),  // v3.66 IN366: (StockMoves=0: on Camera, FALLBACK_RELIEF)  // v3.77 BLUE377: above the blue folders (was the last row)
    OLR(OLK_SCREEN, OLS_BUTTONS, 0, 0, 0, "controls", "Buttons"),  // v3.77 BLUE377: with Camera and Room 302 as one blue block (was row 0)
    OLF(LP_CAMERA, OLW_CONTROLS_CAMERA_L, OLW_CONTROLS_CAMERA_D, "controls", "Camera"),
    OLF_S(LP_R302, OLW_CONTROLS_ROOM_302_L, 0, "controls", "Room 302"),  // (its line: room302.inc R3DescFolder, Playable Eileen's)
    OLF_M(LP_R302, OLW_CONTROLS_ROOM_302_L, OLW_CONTROLS_ROOM_302_D, "controls", "Room 302"),  // v3.55 OL56: the plan's line (the folder
                                                                                              // holds rows Playable Eileen never owns now)
    OL_EXIT, OL_END };
static const OlRowDef kOlCamera[] = {
    // v3.64 OL364: OA1-1's fallback (StockMoves=0: Room 302's three stock rows stay on Controls): both FOV rows here, together
    OLR_S(OLK_VALUE, OLS_FOV, 0, OLW_CONTROLS_WORLD_FOV_L, 0, "controls", "World FOV"),  // v3.64 OL364
    OLR_S(OLK_VALUE, OLS_FOVFP, 0, OLW_CONTROLS_ROOM_302_FOV_L, 0, "controls", "Room 302 FOV"),  // v3.64 OL364
    OLV_S(OLS_MAPSC, "controls", "Map Shortcut"),  // v3.66 IN366: FALLBACK_RELIEF with the FOVs (StockMoves=0: Camera 11)
    OLR(OLK_CAMSW, OLS_CAMSW, OL_CAM_ENABLE, 0, 0, "camera", "Camera Mode"),  // v3.64 OL364: OA1-2 (was Camera)
    OLC(OL_CAM_DIST, OLW_CAMERA_DISTANCE_L, OLW_CAMERA_DISTANCE_D, "camera", "Distance"),
    OLC(OL_CAM_SIDE, OLW_CAMERA_SIDE_L, OLW_CAMERA_SIDE_D, "camera", "Side"),
    OLC(OL_CAM_HEIGHT, OLW_CAMERA_HEIGHT_L, OLW_CAMERA_HEIGHT_D, "camera", "Height"),
    OLC(OL_CAM_TILT, OLW_CAMERA_TILT_DOWN_L, OLW_CAMERA_TILT_DOWN_D, "camera", "Tilt Down"),
    OLC(OL_CAM_FIXED, OLW_CAMERA_FIXED_ANGLES_L, OLW_CAMERA_FIXED_ANGLES_D, "camera", "Fixed Angles"),
    OLF(LP_STEER, OLW_CAMERA_STEERING_L, OLW_CAMERA_STEERING_D, "camera", "Steering"),
    OL_BACK(OLW_BACK_CONTROLS), OL_END };
static const OlRowDef kOlSteer[] = {
    OLC(OL_CAM_TURN, OLW_STEERING_TURN_SPEED_L, OLW_STEERING_TURN_SPEED_D, "steering", "Turn Speed"),
    OLC(OL_CAM_TILTSPD, OLW_STEERING_TILT_SPEED_L, OLW_STEERING_TILT_SPEED_D, "steering", "Tilt Speed"),
    OLC(OL_CAM_INVX, OLW_STEERING_INVERT_TURN_L, OLW_STEERING_INVERT_TURN_D, "steering", "Invert Turn"),
    OLC(OL_CAM_INVY, OLW_STEERING_INVERT_TILT_L, OLW_STEERING_INVERT_TILT_D, "steering", "Invert Tilt"),
    OLV(OLS_MOUSECAM, "steering", "Mouse Camera"),          // v3.84 MC
    OLV(OLS_MOUSESENS, "steering", "Mouse Sensitivity"),    // v3.84 MC
    OLC(OL_CAM_WALL, OLW_STEERING_WALL_ZOOM_L, OLW_STEERING_WALL_ZOOM_D, "steering", "Wall Zoom"),
    OLV(OLS_SEETHRU, "steering", "See Through Walls"),      // v3.89 W
    OLC(OL_CAM_MARGIN, OLW_STEERING_WALL_MARGIN_L, OLW_STEERING_WALL_MARGIN_D, "steering", "Wall Margin"),
    OL_BACK(OLW_BACK_CAMERA), OL_END };
static const OlRowDef kOlR302[] = {
    // v3.64 OL364: Field of View moved to Controls as Room 302 FOV (OA1-1)
    OLV(OLS_R3_DOWN, "room302", "Look Down"),
    OLV(OLS_R3_UP, "room302", "Look Up"),
    OLV(OLS_R3_FEEL, "room302", "Look Smoothing"),
    OLV_M(OLS_INVLOOK, "room302", "Invert Look"),     // v3.55 OL56 (R5): the stock First Person Camera record (cfg+0x16)
    OLV_M(OLS_HEADBOB, "room302", "Head Bob"),        // the stock Head Motion record (cfg+0x08)
    OLV_M(OLS_LEFTRIGHT, "room302", "Turn or Strafe"),  // the stock First Person Movement record (cfg+0x17)  // v3.57 OLP1
    OLV(OLS_R3_WALK, "room302", "Walk Speed"),
    OLF(LP_HBODY, OLW_ROOM302_HENRY_S_BODY_L, OLW_ROOM302_HENRY_S_BODY_D, "room302", "Henry's Body"),  // v3.62 HY362
    OLF(LP_EBODY, OLW_ROOM302_EILEEN_S_BODY_L, OLW_ROOM302_EILEEN_S_BODY_D, "room302", "Eileen's Body"),  // v3.94.0 MENU
    OL_BACK(OLW_BACK_CONTROLS), OL_END };
static const OlRowDef kOlHBody[] = {  // v3.62 HY362: Room 302 > Henry's Body (hbody.inc's records on the Room 302 origin page)
    OLV(OLS_HB_BODY, "henrybody", "Show Body" /* v3.64 OL364: OA1-7 (was First Person Body) */), OLV(OLS_HB_HEAD, "henrybody", "Hide Head"),
    OLV(OLS_HB_EYE, "henrybody", "Eye Height"), OLV(OLS_HB_BACK, "henrybody", "Camera Ahead"),
    OLV(OLS_HB_DOWN, "henrybody", "Body Down"), OLV(OLS_HB_NEAR, "henrybody", "Near Clip"),
    OLV(OLS_HB_HAND, "henrybody", "Henry's Hand"),  // v3.100.0 HENRY
    OL_BACK(OLW_BACK_ROOM_302), OL_END };
static const OlRowDef kOlEBody[] = {  // v3.94.0 MENU: Room 302 > Eileen's Body (ebody_rows.inc's records on the Room 302 page)
    OLV(OLS_EB_BODY, "eileenbody", "Show Body"), OLV(OLS_EB_HEAD, "eileenbody", "Hide Head"),
    OLV(OLS_EB_EYE, "eileenbody", "Eye Height"), OLV(OLS_EB_AHEAD, "eileenbody", "Camera Ahead"),
    OLV(OLS_EB_FEEL, "eileenbody", "Camera Feel"),
    OLV(OLS_EB_ARM, "eileenbody", "Arm Reach"), OLV(OLS_EB_ARMNEAR, "eileenbody", "Arm Reach Near"),  // v3.98.0 ARM
    OLV(OLS_EB_ARMDELAY, "eileenbody", "Arm Reach Delay"),
    OLV(OLS_EB_PAD, "eileenbody", "Analog Walk"),  // v3.98.0 MOVE
    OL_BACK(OLW_BACK_ROOM_302), OL_END };
static const OlRowDef kOlInterface[] = {
    OLV(OLS_LANG, "interface", "Language"),
    OLV(OLS_MENUWORDS, "interface", "Menu Words"),  // v3.95.0 LOAD
    // v3.64 OL364: Subtitles moved down to the folders (OA1-5, L1: a page's folder rows together, after its value rows)
    OLV(OLS_HGAUGE, "interface", "Health Gauge"),
    OLV(OLS_ICONS, "interface", "Item Icons"),
    OLR_S(OLK_VALUE, OLS_GRAIN_SW, 0, 0, OLW_GRAIN_SWITCH_D, "grain", "Film Grain"),  // interim (StockMoves=0): a plain switch (stock input)
    OLR_S(OLK_VALUE, OLS_SHADOW_SW, 0, 0, OLW_SHADOWS_SWITCH_D, "shadows", "Shadows"),  // interim (StockMoves=0)
    OLV_S(OLS_BLOOD, "gameplay", "Blood Colour"),  // interim (StockMoves=0)
    OLF(LP_HUD, OLW_INTERFACE_HUD_L, OLW_INTERFACE_HUD_D, "interface", "HUD"),  // v3.86 U6: a folder in the place of Health Bars > and Curse Meter (Interface 9 / 10 rows)
    // v3.63.3 HW3633: HUD Width hidden (Interface back to 10)
    OLV_M(OLS_MENUFONT, "interface", "Menu Font"),  // v3.55 OL56: back on Interface (R5 freed its rows)
    OLV_M(OLS_STARTUP, "interface", "Start-Up"),
    OLF_M(LP_SUBT, OLW_INTERFACE_SUBTITLES_L, OLW_INTERFACE_SUBTITLES_D, "interface", "Subtitles"),  // v3.55 OL56 (R5, Q2): a pure folder  // v3.64 OL364: OA1-5
    { OLK_COMBO, OLS_SUBTITLES, LP_SUBT, 0, 0, "interface", "Subtitles", "subtitles", "Subtitles", OLM_STOCK },  // the combo row (StockMoves=0)  // v3.64 OL364: OA1-5
    OLF_M(LP_MENUS, OLW_INTERFACE_PAUSE_MENU_L, OLW_INTERFACE_PAUSE_MENU_D, "interface", "Pause Menu"),  // v3.55 OL56: Pause Menu again
    OLF_S(LP_MENUS, OLW_MENUS_L, OLW_MENUS_D, "interface", "Pause Menu"),  // PLAN section 4's fallback (StockMoves=0): renamed Menus
    OL_EXIT, OL_END };
static const OlRowDef kOlSubt[] = {
    OLV_M(OLS_SUBTITLES, "subtitles", "Subtitles"),  // v3.55 OL56 (R5): the stock switch (cfg+0x12), the stock input 0x524AF0
    OLV(OLS_SUB0, "subtitles", "Size"), OLV(OLS_SUB1, "subtitles", "Colour"), OLV(OLS_SUB2, "subtitles", "Edge"),
    OLV(OLS_SUB3, "subtitles", "Box"), OLV(OLS_SUB4, "subtitles", "Appear"), OLV(OLS_SUB5, "subtitles", "Vanish"),
    OL_BACK(OLW_BACK_INTERFACE), OL_END };
static const OlRowDef kOlHealthBars[] = {  // v3.83 HB: HUD > Health Bars (page id 22; V383_LAYOUT.md section 2)  // v3.86 U6: was Interface > Health Bars
    OLV(OLS_ENEMYHP, "healthbars", "Health Bars"),  // [Gameplay] EnemyHealthBars (key and words kept; shown Off / Target / All)
    OLV(OLS_HBOPAC, "healthbars", "Opacity"),       // [Gameplay] HealthBarOpacity (grey while Health Bars is Off)
    OLV(OLS_HBPLACE, "healthbars", "Placement"),    // [Gameplay] HealthBarPlacement (grey while Health Bars is Off)
    OL_BACK(OLW_BACK_HUD), OL_END };
static const OlRowDef kOlHud[] = {  // v3.86 U6: Interface > HUD (page id 27; hudset.inc; Curse Meter: hudbars.inc)
    OLV(OLS_HUDLOOK, "hud", "HUD Look"),  // v3.91 LOOK
    OLV(OLS_HUDSTYLE, "hud", "HUD Style"),
    OLF(LP_HUDCOL, OLW_HUD_COLOURS_L, OLW_HUD_COLOURS_D, "hud", "Colours"),
    OLV(OLS_HUDSIZE, "hud", "Size"),            // these four are grey with HUD Style Stock
    OLV(OLS_HUDOPAC, "hud", "Opacity"),
    OLV(OLS_HUDCHARGE, "hud", "Charge Ring"),
    OLV(OLS_HUDREGEN, "hud", "Regen Effect"),
    OLV(OLS_CURSE, "hud", "Curse Meter"),       // was Interface > Curse Meter
    OLV(OLS_HUDEYE, "hud", "Examine Icon"),
    OLF(LP_HEALTHBARS, OLW_HUD_HEALTH_BARS_L, OLW_HUD_HEALTH_BARS_D, "hud", "Health Bars"),
    OL_BACK(OLW_BACK_INTERFACE), OL_END };
static const OlRowDef kOlHudCol[] = {  // v3.86 U6: HUD > Colours (page id 28)
    OLV(OLS_HUDCOLOUR, "hudcolours", "Health"),  // these three are grey with HUD Style Stock; the word is drawn in its colour
    OLV(OLS_HUDLINE, "hudcolours", "Outline"),
    OLV(OLS_HUDRING, "hudcolours", "Ring"),
    OLV(OLS_HUDBELT, "hudcolours", "Belt Colours"),
    OLV(OLS_HUDWCUR, "hudcolours", "Weapon Cursor"),  // v3.91 LOOK: these two are grey with Belt Colours Stock
    OLV(OLS_HUDICUR, "hudcolours", "Item Cursor"),
    OL_BACK(OLW_BACK_HUD), OL_END };
static const OlRowDef kOlMenus[] = {
    OLV(OLS_EM0, "pause", "Storage Chest"), OLV(OLS_EM1, "pause", "Save Game"), OLV(OLS_EM2, "pause", "Load Game"),
    OLV(OLS_EM3, "pause", "Quick Save"), OLV(OLS_EM4, "pause", "Quick Load"), OLV(OLS_EM5, "pause", "Eileen"),  // v3.56 MN356: was "Eileen Outfit"
    OLV(OLS_SAVEBANKS, "pause", "Save Banks"),
    OLV_S(OLS_MENUFONT, "interface", "Menu Font"),  // interim (StockMoves=0): PLAN section 4's Interface fallback (13 -> 11 rows)
    OLV_S(OLS_STARTUP, "interface", "Start-Up"),    // interim (StockMoves=0): the same
    // v3.63.3 HW3633: HUD Width hidden (Menus back to 10 with StockMoves=0)
    OL_BACK(OLW_BACK_INTERFACE), OL_END };
static const OlRowDef kOlSound[] = {
    OLV_M(OLS_SNDMODE, "sound", "Sound Mode"),  // v3.55 OL56 (R5): the stock Sound record (SndRowIn, cfg+0x0C), value-only
    OLV(OLS_WIDTH, "sound", "Stereo Width"),  // v3.64 OL364: OA1-6 under Sound Mode (it greys with Mono; a live page's order is free: the stock records keep their origin row)
    OLR_M(OLK_VALUE, OLS_BGM, 0, OLW_SOUND_MUSIC_VOLUME_L, 0, "sound", "Music Volume"),      // the stock BGM Volume record: its bar
    OLR_M(OLK_VALUE, OLS_SE, 0, OLW_SOUND_SFX_VOLUME_L, 0, "sound", "SFX Volume"),  // by its input (0x525672, volbar_sim.h)
    OLV(OLS_VOICE, "sound", "Voice Volume"),  // v3.73 P1: after SFX Volume (sound.inc SndVoiceIn)
    OLV(OLS_REVERB, "sound", "Room Reverb"), OLV(OLS_NIGHT, "sound", "Night Mode"),  // v3.64 OL364: - Stereo Width (OA1-6)
    OLV(OLS_SNDBG, "sound", "Background"),  // v3.56 SD356: Mute / Play (sound.inc SndBgIn)
    OLV(OLS_SNDDEV, "sound", "Audio Device"),  // v3.60 SD360: Default / the output devices (sndfollow.inc SdvIn)
    OLV_S(OLS_RENDERER, "display", "Renderer"),  // v3.58 PV358: interim (StockMoves=0): PLAN section 4's Display fallback (the sound
                                                 // rows stay: 12 -> 11); Effects holds 11 of its own now, so Renderer comes here (was Effects)
    OLF_S(LP_WIDESCREEN, OLW_DISPLAY_WIDE_SCREEN_L, OLW_DISPLAY_WIDE_SCREEN_D, "display", "Wide Screen"),  // v3.69: interim (StockMoves=0): the Display fallback, as Renderer (FALLBACK_RELIEF display: Renderer, Wide Screen)  // v3.62 WS362 / v3.61 WS361: was the Cut-scene View and Menu Sides rows
    OLV_S(OLS_PACING, "display", "Frame Pacing"),  // v3.70 P5: interim (StockMoves=0): the Display fallback, as Renderer (FALLBACK_RELIEF display)
    OL_EXIT, OL_END };
static const OlRowDef kOlEffects[] = {  // v3.80 L0 (LAYOUT_380 section 5): Toggle Vision under Filter Strength; Cutscene Filter and Preview moved to Setup
    OLV(OLS_FILTER, "effects", "Filter"), OLV(OLS_FSTR, "effects", "Filter Strength"), OLV(OLS_SPKEY, "effects", "Toggle Vision"),
    OLV(OLS_BLOOM, "effects", "Bloom"), OLV(OLS_GRADE, "effects", "Colour Grade"), OLV(OLS_LENS, "effects", "Otherworld Lens"),
    OLF(LP_GRAIN, OLW_EFFECTS_FILM_GRAIN_L, OLW_EFFECTS_FILM_GRAIN_D, "effects", "Film Grain"),  // v3.64 OL364: was row 0
    OLF(LP_DOF, OLW_EFFECTS_DEPTH_OF_FIELD_L, OLW_EFFECTS_DEPTH_OF_FIELD_D, "effects", "Depth of Field"),  // v3.58 PV358
    OLF(LP_SHADOWS, OLW_EFFECTS_SHADOWS_L, OLW_EFFECTS_SHADOWS_D, "effects", "Shadows"),
    OLF(LP_FXSETUP, OLW_EFFECTS_ENVIRONMENT_L, OLW_EFFECTS_ENVIRONMENT_D, "effects", "Environment"),  // v3.80 L0; v3.83 EN: renamed (was Setup)
    OL_EXIT, OL_END };
static const OlRowDef kOlFxSetup[] = {  // v3.80 L0: Effects > Setup (id 20; the records stay on their origin pages)
    OLF(LP_FOG, OLW_SETUP_FOG_L, OLW_SETUP_FOG_D, "setup", "Fog"),  // v3.84 PAGE: the five fog rows (v3.83 EN) moved to the Fog page (id 24); this folder is first
    OLV(OLS_DARK, "setup", "Darkness"),  // v3.81 L0: the Effects page is full (11 rows): Darkness sits here; v3.83 EN: above the timers
    OLV(OLS_LANTERN, "setup", "Lantern"),  // v3.91 LANT
    OLV(OLS_SPDUR, "setup", "Vision Duration"), OLV(OLS_SPCOOL, "setup", "Vision Cooldown"),  // v3.62 SK362 (was Powers > Spirit Key > Duration / Cooldown)
    OLV(OLS_CUT, "setup", "Cutscene Filter"), OLV(OLS_PREVIEW, "setup", "Preview"),  // v3.58 PV358 (were Effects rows)
    OL_BACK(OLW_BACK_EFFECTS), OL_END };
static const OlRowDef kOlFog[] = {  // v3.84 PAGE: Effects > Environment > Fog (id 24; built by layout.inc OlSrcNew: no origin page)
    OLV(OLS_FOG, "fog", "Fog"), OLV(OLS_FOGDEN, "fog", "Density"), OLV(OLS_FOGCOL, "fog", "Colour"), OLV(OLS_FOGSTYLE, "fog", "Complex Fog"),
    OLV(OLS_FOGSCAT, "fog", "Scatter"), OLV(OLS_FOGWISP, "fog", "Wisps"), OLV(OLS_FOGGROUND, "fog", "Ground Fog"), OLV(OLS_FOGCUT, "fog", "In Cutscenes"),
    OL_BACK(OLW_BACK_ENVIRONMENT), OL_END };
static const OlRowDef kOlDof[] = {  // v3.58 PV358: Effects > Depth of Field (the records keep their ini keys and lines)
    OLV(OLS_DOF, "dof", "In Play"), OLV(OLS_BLUR, "dof", "In Cutscenes"),  // v3.71 DF371: In Play / In Cutscenes (was Depth of Field + Strength)
    OLV(OLS_DOFRAD, "dof", "Focus Radius"),  // v3.100.0 FOCUS
    // v3.83 EN: the five fog rows left for Effects > Environment ("setup")
    OL_BACK(OLW_BACK_EFFECTS), OL_END };
static const OlRowDef kOlGrain[] = {
    OLR_M(OLK_VALUE, OLS_GRAIN_SW, 0, 0, OLW_GRAIN_FILM_GRAIN_D, "grain", "Film Grain"),  // v3.55 OL56 (R5): the stock Noise Effect switch
    OLR(OLK_VALUE, OLS_NSTR, 0, OLW_GRAIN_STRENGTH_L, 0, "grain", "Strength"), OLV(OLS_NTYPE, "grain", "Grain Type"),
    OLV(OLS_NCOL, "grain", "Grain Colour"),
    OLV(OLS_LENSFX, "grain", "Lens Effect"), OLV(OLS_LENSSTR, "grain", "Lens Strength"),  // v3.93 LENS
    OL_BACK(OLW_BACK_EFFECTS), OL_END };
static const OlRowDef kOlShadows[] = {
    OLR_M(OLK_VALUE, OLS_SHADOW_SW, 0, 0, OLW_SHADOWS_SHADOWS_D, "shadows", "Shadows"),  // v3.55 OL56 (R5): the stock Realtime Shadow switch
    OLV(OLS_SHEDGE, "shadows", "Edge"), OLV(OLS_SHDARK, "shadows", "Darkness"), OL_BACK(OLW_BACK_EFFECTS), OL_END };
static const OlRowDef kOlGameplay[] = {
    OLF(LP_PLAYER, OLW_GAMEPLAY_PLAYER_L, OLW_GAMEPLAY_PLAYER_D, "gameplay", "Player"),
    OLF(LP_COMBAT, OLW_GAMEPLAY_COMBAT_L, OLW_GAMEPLAY_COMBAT_D, "gameplay", "Combat"),
    OLF(LP_ITEMS, OLW_GAMEPLAY_ITEMS_L, OLW_GAMEPLAY_ITEMS_D, "gameplay", "Items"),
    OLF(LP_ENEMIES, OLW_GAMEPLAY_ENEMIES_L, OLW_GAMEPLAY_ENEMIES_D, "gameplay", "Enemies"),
    OLF(LP_POWERS, OLW_GAMEPLAY_POWERS_L, OLW_GAMEPLAY_POWERS_D, "gameplay", "Powers"),
    OLF(LP_RANDO, OLW_GAMEPLAY_RANDOMIZER_L, OLW_GAMEPLAY_RANDOMIZER_D, "gameplay", "Randomizer"),
    OLF(LP_YCONTENT, OLW_GAMEPLAY_CUSTOM_CONTENT_L, OLW_GAMEPLAY_CUSTOM_CONTENT_D, "gameplay", "Custom Content"),  // v3.74 PACKS374: renamed (was Your Content)  // v3.69: the folder (was v3.68 C YC368's switch row): after Blood Colour, before About (Gameplay 11, the maximum)
    OLV_M(OLS_BLOOD, "gameplay", "Blood Colour"),  // v3.55 OL56 (R5): the stock Blood Colour record (BldIn, cfg+0x13)
    OLV(OLS_LOGDETAIL, "gameplay", "Log Detail"),  // v3.68 C LD368: the same (StockMoves=0: 10, Blood Colour on Interface)
    OLA(OLS_ABOUT, OLW_GAMEPLAY_ABOUT_L, g_olAboutDesc, "gameplay", "About"),  // v3.66 PK366: L365-8, last before Exit
    OL_EXIT, OL_END };
static const OlRowDef kOlWideScreen[] = {  // v3.69: Display > Wide Screen (page 38): how a 4:3 picture meets a wide screen
    OLV(OLS_CUTVIEW, "widescreen", "Cutscenes"),  // v3.61 WS361 (widescreen.inc WsIn)  // v3.70.1 P3: was Cut-scene View
    OLV(OLS_MOVIES, "widescreen", "Movies"),  // v3.69 P1 I3 (movies.inc MvRowIn; no origin page: built by OlSrcNew)
    OLV(OLS_CUTSIDES, "widescreen", "Menus"),  // v3.70.1 P3: was Menu Sides  // v3.62 WS362 / v3.64 OL364 (widescreen.inc WsSidesIn)
    OLR_M(OLK_BACK, OLS_NONE, 0, OLW_BACK, OLW_BACK_DISPLAY, 0, 0),
    OLR_S(OLK_BACK, OLS_NONE, 0, OLW_BACK, OLW_BACK_SOUND, 0, 0),  // StockMoves=0: the folder is on Sound (the Display fallback)
    OL_END };
static const OlRowDef kOlYContent[] = {  // v3.69: Gameplay > Your Content (page 39)  // v3.74 PACKS374: Gameplay > Custom Content
    // v3.74 PACKS374 (staging/v374/PACKS374_SPEC.md): Packs (dynamic slot 0: Off / each pack, packrows.inc PkPacksInput) and
    // Cheats (slot 1: drawn blue as a folder, opens page 43 bound to the active pack). Gone: Your Content, Your Cheats, the
    // pack rows, More Packs, Presets, Reload Now
    OLDYN(0, "ycontent", "Packs"), OLDYN(1, "ycontent", "Cheats"),
    OL_BACK(OLW_BACK_GAMEPLAY), OL_END };
// v3.74 PACKS374: pages 40, 41, 42 and 44 are UNUSED (their ids stay so no other page is renumbered): no row opens them
// (OlUnusedPage), each holds only its Back row
static const OlRowDef kOlYcMore[] = { OL_BACK(OLW_BACK_YOUR_CONTENT), OL_END };
static const OlRowDef kOlPEileen[] = {  // v3.97.0 OPTIONS: Player > Eileen (page 41): dynamic slots 26 .. 33 (peopt.inc); no row and no page without Playable Eileen
    OLDYN(26, "peileen", "Outfit"), OLDYN(27, "peileen", "Blood"), OLDYN(28, "peileen", "Condition"), OLDYN(29, "peileen", "Grace Period"),
    OLDYN(30, "peileen", "Eileen"), OLDYN(31, "peileen", "Eileen In Scenes"), OLDYN(32, "peileen", "Eileen In Endings"), OLDYN(33, "peileen", "Fits"),
    OL_BACK(OLW_BACK_PLAYER), OL_END };
static const OlRowDef kOlPresetsMore[] = { OL_BACK(OLW_BACK_GAMEPLAY), OL_END };  // v3.97.0 OPTIONS: its parent id 41 is another page now
// v3.74 MENU374B: a pack's page (43): cheats 1-9 (slots 36 .. 44)  // v3.74 PACKS374: the active pack's; no "This Pack" row (slot 35 unused)
#define OL_PACK_ROWS(pp) OLDYN(36, pp, "Cheat 1"), OLDYN(37, pp, "Cheat 2"), OLDYN(38, pp, "Cheat 3"),     OLDYN(39, pp, "Cheat 4"), OLDYN(40, pp, "Cheat 5"), OLDYN(41, pp, "Cheat 6"), OLDYN(42, pp, "Cheat 7"), OLDYN(43, pp, "Cheat 8"),     OLDYN(44, pp, "Cheat 9")
static const OlRowDef kOlPack[] = { OL_PACK_ROWS("pack"), OL_BACK(OLW_BACK_YOUR_CONTENT), OL_END };
static const OlRowDef kOlPackMore[] = { OL_BACK(OLW_BACK_MORE_PACKS), OL_END };
static const OlRowDef kOlPlayer[] = {
    OLV(OLS_MOVE, "player", "Move Speed"), OLV(OLS_REGEN, "player", "Regeneration"),  // v3.64 OL364: - Medallion (OA1-4: to Items)
    OLV(OLS_GRAB, "player", "Grab Escape"), OLV(OLS_NOCLIP, "player", "No Clip"),
    OLDYN(22, "player", "Play As"), OLDYN(34, "player", "Eileen"), OLDYN(23, "player", "Skip Scenes"), OLDYN(24, "player", "Skip Movies"),  // v3.97.0 OPTIONS: only with Playable Eileen (peopt.inc)
    OLDYN(25, "player", "Skip Peepholes"),
    OL_BACK(OLW_BACK_GAMEPLAY), OL_END };
static const OlRowDef kOlCombat[] = {
    OLV(OLS_DIFF, "combat", "Difficulty"),  // v3.81 L0: row 1 (difficulty.inc; not stored)
    OLV(OLS_OHK, "combat", "One-Hit Kill"), OLV(OLS_PACT, "combat", "Dark Pact"), OLV(OLS_QC, "combat", "Quick Charge"),
    OLV(OLS_STEAL, "combat", "Life Steal"), OLV(OLS_AMMO, "combat", "Ammo Saver"),
    OLV(OLS_UNBREAK, "combat", "Unbreakable"),  // v3.65 RZ365A: L365-6 (W-E's record on the Special origin page)
    OLV(OLS_MED, "combat", "Medallion"),  // v3.80 L0: next to Unbreakable (was Items; the record stays on the Player origin page)
    OLV(OLS_LOCKWALK, "combat", "Lock-On Walk"),  // v3.59 CT359
    OL_BACK(OLW_BACK_GAMEPLAY), OL_END };
static const OlRowDef kOlItems[] = {
    OLV(OLS_SHINE, "items", "Item Shine"), OLV(OLS_TOOLBELT, "items", "Toolbelt"), OLV(OLS_STACKS, "items", "Item Stacks"),
    OLV(OLS_DISCARD, "items", "Discard Broken"),  // v3.65 RZ365A: L365-7 (W-E's record on the Special origin page)
    OL_BACK(OLW_BACK_GAMEPLAY), OL_END };  // v3.80 L0: - Supply Drops (to Enemy Drops as Drop Rate), - Medallion (to Combat), - Supply Weights (Chances > Item Rarity)
static const OlRowDef kOlEnemies[] = {
    OLV(OLS_COPIES, "enemies", "Extra Enemies"), OLV(OLS_FOLLOW, "enemies", "Door Chase"), OLV(OLS_PURSUIT, "enemies", "Pursuit"),
    OLV(OLS_REVIVE, "enemies", "Enemies Return"), OLV(OLS_FADEIN, "enemies", "Reveal Method"), OLV(OLS_OBSCURE, "enemies", "Obscure Victims"), OLV(OLS_OBREVEAL, "enemies", "Seen in Visions"), OL_BACK(OLW_BACK_GAMEPLAY), OL_END };  // v3.84 OB: + Seen in Visions (row 6)  // v3.83 OV: + Obscure Victims (row 5)  // v3.58 MN358: Reveal Method (was Fade In)
static const OlRowDef kOlPowers[] = {
    OLV(OLS_DP, "powers", "Death Presence"), OLV(OLS_AI, "powers", "After Shock"), OLV(OLS_ECHO, "powers", "Echo Doubles"),
    OLV(OLS_ECHON, "powers", "Echo Count"), OLV(OLS_GT, "powers", "Ghost Teleport"),  // v3.80 L0: - the Spirit Key folder (Effects > Toggle Vision, Setup)
    OL_BACK(OLW_BACK_GAMEPLAY), OL_END };
static const OlRowDef kOlRando[] = {  // v3.56 RI356: no Seed / New Seed rows (the seed is drawn under the line)  // v3.56 RE356: Monsters -> Enemies, Ghosts -> Spawn Site
    // v3.80 L0 (LAYOUT_380 section 5): Item Types and Enemy Types are gone; One Weapon Mode and Weapon Limits (one row each, the
    // Item Types records) come after Reroll (11 rows)
    OLV(OLS_RZ_ITEMS, "rando", "Items"), OLV(OLS_RZ_R302, "rando", "Include Room"),
    OLV(OLS_RZ_MON, "rando", "Enemies"), OLV(OLS_RZ_GHOSTS, "rando", "Spawn Site"), OLV(OLS_RZ_OUTFIT, "rando", "Eileen Outfit"),
    OLV(OLS_RZ_PERVISIT, "rando", "Reroll"),  // v3.57 OLP1: the plan's name (was Reroll Visits)
    OLV(OLS_RZ_ONEWPN_I, "rando", "One Weapon Mode"),  // v3.80 L0: was Item Types / Supply Weights (OLS_RZ_ONEWPN_S is retired, its id kept)
    OLV(OLS_RZ_LIMITS_I, "rando", "Weapon Limits"),  // v3.80 L0: the same (OLS_RZ_LIMITS_S retired)
    OLF(LP_CHANCES, OLW_RANDO_CHANCES_L, OLW_RANDO_CHANCES_D, "rando", "Chances"),  // v3.78 CH378: the third blue folder
    OLA(OLS_RZ_ROLLNOW, OLW_RANDO_ROLL_NOW_L, OLW_RANDO_ROLL_NOW_D, "rando", "Roll Now"),  // v3.65 RZ365A
    OL_BACK(OLW_BACK_GAMEPLAY), OL_END };
// v3.80 L0: the 15 unused ids (22, 24 .. 37): a Back row only, like pages 40, 41, 42 and 44 (OlUnusedPage); layout.inc builds no page for a folder with Back alone
static const OlRowDef kOlUnused[] = { OL_BACK(OLW_BACK_GAMEPLAY), OL_END };

// v3.78 CH378: Randomizer > Chances (45), Chances > Enemy Drops (46), Enemy Drops > Fine Tune (47). v3.80 L0: LAYOUT_380 section 5's rows
#define OLCH(arg, label, desc, pp, pn) OLR(OLK_CHANCE, OLS_NONE, arg, label, desc, pp, pn)
// v3.80 G2: Chances > Item Rarity (id 23): Item, Rarity, Share, All Weapons, Graph, Reset This Page, Back (a table page: OlTablePage; it needs OLCH below)
static const OlRowDef kOlRarity[] = {
    OLCH(CNR_RITEM, OLW_RARITY_ITEM_L, OLW_RARITY_ITEM_D, "rarity", "Item"),
    OLCH(CNR_RRARITY, OLW_RARITY_RARITY_L, OLW_RARITY_RARITY_D, "rarity", "Rarity"),
    OLCH(CNR_RSHARE, OLW_RARITY_SHARE_L, OLW_RARITY_SHARE_D, "rarity", "Share"),
    OLCH(CNR_RWEAPON, OLW_RARITY_ALL_WEAPONS_L, OLW_RARITY_ALL_WEAPONS_D, "rarity", "All Weapons"),
    OLCH(CNR_RGRAPH, OLW_RARITY_GRAPH_L, OLW_RARITY_GRAPH_D, "rarity", "Graph"),
    OLCH(CNR_RRESET, OLW_RARITY_RESET_THIS_PAGE_L, OLW_RARITY_RESET_THIS_PAGE_D, "rarity", "Reset This Page"),
    OL_BACK(OLW_BACK_CHANCES), OL_END };
static const OlRowDef kOlChances[] = {
    OLCH(CNR_PRESET, OLW_CHANCES_PRESET_L, OLW_CHANCES_PRESET_D, "chances", "Preset"),
    OLCH(CNR_SAVEP, OLW_CHANCES_SAVE_PRESET_L, OLW_CHANCES_SAVE_PRESET_D, "chances", "Save Preset"),  // v3.103.0 CH
    OLF(LP_DROPS, OLW_CHANCES_ENEMY_DROPS_L, OLW_CHANCES_ENEMY_DROPS_D, "chances", "Enemy Drops"),
    OLF(LP_RARITY, OLW_CHANCES_ITEM_RARITY_L, OLW_CHANCES_ITEM_RARITY_D, "chances", "Item Rarity"),
    OLF(LP_ITEMSP, OLW_CHANCES_ITEM_SPAWNS_L, OLW_CHANCES_ITEM_SPAWNS_D, "chances", "Item Spawns"),
    OLF(LP_ENEMYSP, OLW_CHANCES_ENEMY_SPAWNS_L, OLW_CHANCES_ENEMY_SPAWNS_D, "chances", "Enemy Spawns"),
    OL_BACK(OLW_BACK_RANDOMIZER), OL_END };  // v3.80 L0: - Ghost / Healing / Ammo / Weapon Share (the ghost and weapon shares moved to the spawn pages)
static const OlRowDef kOlDrops[] = {
    OLV(OLS_DROPS, "drops", "Drop Rate"),  // v3.80 L0: was Items > Supply Drops (an OLK_VALUE row on a table page: pitch 22)
    OLCH(CNR_ENEMY, OLW_DROPS_ENEMY_L, OLW_DROPS_ENEMY_D, "drops", "Enemy"),
    OLCH(CNR_DRARITY, OLW_DROPS_RARITY_L, OLW_DROPS_RARITY_D, "drops", "Rarity"),  // v3.80 G2: a picker (not stored)
    OLCH(CNR_DCHANCE, OLW_DROPS_CHANCE_L, OLW_DROPS_CHANCE_D, "drops", "Chance"),  // v3.80 G2: the picked rarity's number (was Common / Uncommon / Rare)
    OLCH(CNR_GRAPH, OLW_DROPS_GRAPH_L, OLW_DROPS_GRAPH_D, "drops", "Graph"),
    OLF(LP_FINETUNE, OLW_DROPS_FINE_TUNE_L, OLW_DROPS_FINE_TUNE_D, "drops", "Fine Tune"),  // v3.80 L0: after Graph
    OL_BACK(OLW_BACK_CHANCES), OL_END };
static const OlRowDef kOlItemSp[] = {  // v3.78 CH378b
    OLCH(CNR_ISITEM, OLW_ITEMSPAWNS_ITEM_L, OLW_ITEMSPAWNS_ITEM_D, "itemspawns", "Item"),
    OLCH(CNR_ISSHARE, OLW_ITEMSPAWNS_SHARE_L, OLW_ITEMSPAWNS_SHARE_D, "itemspawns", "Share"),
    OLCH(CNR_WEAPON, OLW_ITEMSPAWNS_ALL_WEAPONS_L, OLW_ITEMSPAWNS_ALL_WEAPONS_D, "itemspawns", "All Weapons"),  // v3.80 L0: was Chances > Weapon Share
    OLCH(CNR_ISGRAPH, OLW_ITEMSPAWNS_GRAPH_L, OLW_ITEMSPAWNS_GRAPH_D, "itemspawns", "Graph"),
    OLCH(CNR_ISRESET, OLW_ITEMSPAWNS_RESET_THIS_PAGE_L, OLW_ITEMSPAWNS_RESET_THIS_PAGE_D, "itemspawns", "Reset This Page"),
    OL_BACK(OLW_BACK_CHANCES), OL_END };
static const OlRowDef kOlEnemySp[] = {  // v3.78 CH378b
    OLCH(CNR_ESITEM, OLW_ENEMYSPAWNS_ENEMY_L, OLW_ENEMYSPAWNS_ENEMY_D, "enemyspawns", "Enemy"),
    OLCH(CNR_ESSHARE, OLW_ENEMYSPAWNS_SHARE_L, OLW_ENEMYSPAWNS_SHARE_D, "enemyspawns", "Share"),
    OLCH(CNR_GHOST, OLW_ENEMYSPAWNS_ALL_VICTIMS_L, OLW_ENEMYSPAWNS_ALL_VICTIMS_D, "enemyspawns", "All Victims"),  // v3.80 L0: was Chances > Ghost Share
    OLV(OLS_RZ_GHOSTSAPPEAR, "enemyspawns", "Ghosts Appear"),  // v3.80 L0: was Enemy Types > Story Ghosts (an OLK_VALUE row on a table page)
    OLCH(CNR_ESGRAPH, OLW_ENEMYSPAWNS_GRAPH_L, OLW_ENEMYSPAWNS_GRAPH_D, "enemyspawns", "Graph"),
    OLCH(CNR_ESRESET, OLW_ENEMYSPAWNS_RESET_THIS_PAGE_L, OLW_ENEMYSPAWNS_RESET_THIS_PAGE_D, "enemyspawns", "Reset This Page"),
    OL_BACK(OLW_BACK_CHANCES), OL_END };
static const OlRowDef kOlFineTune[] = {
    OLCH(CNR_FENEMY, OLW_FINETUNE_ENEMY_L, OLW_FINETUNE_ENEMY_D, "finetune", "Enemy"),  // v3.82 FT: the same enemy as Enemy Drops' (g_cnEnemy)
    OLCH(CNR_FILTER, OLW_FINETUNE_ITEM_FILTER_L, OLW_FINETUNE_ITEM_FILTER_D, "finetune", "Item Filter"),  // v3.82 FT: not stored
    OLCH(CNR_ITEM, OLW_FINETUNE_ITEM_L, OLW_FINETUNE_ITEM_D, "finetune", "Item"),
    OLCH(CNR_CHANCE, OLW_FINETUNE_CHANCE_L, OLW_FINETUNE_CHANCE_D, "finetune", "Chance"),
    OLCH(CNR_FOLLOW, OLW_FINETUNE_RESET_ITEM_L, OLW_FINETUNE_RESET_ITEM_D, "finetune", "Reset Item"),  // v3.81 G3: renamed (was Follow Rarity): clears the hand-set chance of this item
    OLCH(CNR_TUNING, OLW_FINETUNE_TUNING_L, OLW_FINETUNE_TUNING_D, "finetune", "Tuning"),  // v3.82 FT: Copy / Paste Here / Paste to Family on Enter
    OLCH(CNR_RESET, OLW_FINETUNE_RESET_THIS_ENEMY_L, OLW_FINETUNE_RESET_THIS_ENEMY_D, "finetune", "Reset This Enemy"),
    OL_BACK(OLW_BACK_ENEMY_DROPS), OL_END };

// the page tree: parent (-1 = a top page; -2 = a free id), the title (a hidden page's leaf: look.inc draws "Parent > Page"),
// the plan's page id, the rows
typedef struct { int parent; const char *title, *plan; const OlRowDef *rows; const char *titleStock; int parentStock; } OlPageDef;  // v3.55 OL56: + the
                                                                                                         // title with StockMoves=0 (0 = the same)  // v3.69: + the parent with StockMoves=0 (0 = the same; Wide Screen: Sound)
static const OlPageDef kOlPage[LP_MAX] = {
    { -1, OLW_T_DISPLAY, "display", kOlDisplay },
    { -1, OLW_T_CONTROLS, "controls", kOlControls },
    { -1, OLW_T_INTERFACE, "interface", kOlInterface },
    { -1, OLW_T_SOUND, "sound", kOlSound },
    { -1, OLW_T_EFFECTS, "effects", kOlEffects },
    { -1, OLW_T_GAMEPLAY, "gameplay", kOlGameplay },
    { LP_INTERFACE, OLW_T_SUBTITLES, "subtitles", kOlSubt },
    { LP_INTERFACE, OLW_T_PAUSE, "pause", kOlMenus, OLW_T_MENUS },  // v3.55 OL56: Pause Menu again (StockMoves=0: Menus)
    { LP_EFFECTS, OLW_T_GRAIN, "grain", kOlGrain },
    { LP_EFFECTS, OLW_T_SHADOWS, "shadows", kOlShadows },
    { LP_GAMEPLAY, OLW_T_PLAYER, "player", kOlPlayer },
    { LP_CONTROLS, OLW_T_CAMERA, "camera", kOlCamera },
    { LP_CONTROLS, OLW_T_ROOM302, "room302", kOlR302 },
    { LP_GAMEPLAY, OLW_T_COMBAT, "combat", kOlCombat },
    { LP_EFFECTS, OLW_T_DOF, "dof", kOlDof },  // v3.58 PV358 (was a free id)
    { LP_GAMEPLAY, OLW_T_ENEMIES, "enemies", kOlEnemies },
    { LP_GAMEPLAY, OLW_T_ITEMS, "items", kOlItems },
    { LP_R302, OLW_T_HENRYBODY, "henrybody", kOlHBody },  // v3.62 HY362 (was a free id)
    { LP_GAMEPLAY, OLW_T_POWERS, "powers", kOlPowers },
    { LP_GAMEPLAY, OLW_T_RANDO, "rando", kOlRando },
    { LP_EFFECTS, OLW_T_SETUP, "setup", kOlFxSetup },  // v3.80 L0: Effects > Setup (was Powers > Spirit Key, v3.64 OL364)
    { LP_CAMERA, OLW_T_STEERING, "steering", kOlSteer },
    // v3.80 L0: ids 22 .. 37: id 23 Chances > Item Rarity, the other 15 unused (Back only)
    { LP_HUD, OLW_T_HEALTH_BARS, "healthbars", kOlHealthBars },  // v3.83 HB: id 22 (was the unused shell free22)  // v3.86 U6: under HUD (was Interface)
    { LP_CHANCES, OLW_T_ITEM_RARITY, "rarity", kOlRarity },
    { LP_FXSETUP, OLW_T_FOG, "fog", kOlFog },  // v3.84 PAGE: id 24 (was the unused shell free24)
    { LP_R302, OLW_T_EILEENBODY, "eileenbody", kOlEBody },  // v3.94.0 MENU: id 25 (was the unused shell free25)
    { LP_GAMEPLAY, OLW_T_UNUSED, "free26", kOlUnused },
    { LP_INTERFACE, OLW_T_HUD, "hud", kOlHud },          // v3.86 U6: id 27 (was the unused shell free27)
    { LP_HUD, OLW_T_COLOURS, "hudcolours", kOlHudCol },  // v3.86 U6: id 28 (was the unused shell free28)
    { LP_GAMEPLAY, OLW_T_UNUSED, "free29", kOlUnused },
    { LP_GAMEPLAY, OLW_T_UNUSED, "free30", kOlUnused },
    { LP_GAMEPLAY, OLW_T_UNUSED, "free31", kOlUnused },
    { LP_GAMEPLAY, OLW_T_UNUSED, "free32", kOlUnused },
    { LP_GAMEPLAY, OLW_T_UNUSED, "free33", kOlUnused },
    { LP_GAMEPLAY, OLW_T_UNUSED, "free34", kOlUnused },
    { LP_GAMEPLAY, OLW_T_UNUSED, "free35", kOlUnused },
    { LP_GAMEPLAY, OLW_T_UNUSED, "free36", kOlUnused },
    { LP_GAMEPLAY, OLW_T_UNUSED, "free37", kOlUnused },
    // v3.69: ids 38, 39
    { LP_DISPLAY, OLW_T_WIDE_SCREEN, "widescreen", kOlWideScreen, 0, LP_SOUND },  // v3.69: StockMoves=0: its folder row sits on Sound (Display is full there)
    { LP_GAMEPLAY, OLW_T_YOUR_CONTENT, "ycontent", kOlYContent },
    // v3.73 P3 / P4: ids 40 .. 42 (the dynamic pages)
    { LP_YCONTENT, OLW_T_MORE_PACKS, "ycontent_more", kOlYcMore },
    { LP_PLAYER, OLW_PLAYER_EILEEN_L, "peileen", kOlPEileen },  // v3.97.0 OPTIONS (was the unused shell presets)
    { LP_GAMEPLAY /* v3.97.0 OPTIONS: was 41 */, OLW_T_MORE_PRESETS, "presets_more", kOlPresetsMore },
    // v3.74 MENU374B: ids 43, 44 (a pack's cheats; the title's leaf is the pack's name at run time: packrows.inc)
    { LP_YCONTENT, OLW_T_CHEATS, "pack", kOlPack },
    { LP_YC_MORE, OLW_T_CHEATS, "pack_more", kOlPackMore },
    // v3.78 CH378: ids 45 .. 47
    { LP_RANDO, OLW_T_CHANCES, "chances", kOlChances },
    { LP_CHANCES, OLW_T_ENEMY_DROPS, "drops", kOlDrops },
    { LP_CHANCES, OLW_T_ITEM_SPAWNS, "itemspawns", kOlItemSp },  // v3.78 CH378b: id 47
    { LP_DROPS, OLW_T_FINE_TUNE, "finetune", kOlFineTune },
    { LP_CHANCES, OLW_T_ENEMY_SPAWNS, "enemyspawns", kOlEnemySp },  // v3.78 CH378b: id 49
};
// v3.74 MENU374B: the pages opened by a dynamic row (a pack row, Your Cheats) instead of a folder row: their parent row is the
// row that opened them (set at each opening), and no row of the parent names them
static int OlDynOpened(int lp) { return lp == LP_YC_PACK || lp == LP_PEILEEN /* v3.97.0 OPTIONS: the Player page's folder row, slot 34 */; }  // v3.74 PACKS374: 43 only (opened by the Cheats row, a dynamic slot)
// v3.74 PACKS374: the unused page ids (no row opens them; only their Back row)
static int OlUnusedPage(int lp) { return lp == LP_YC_MORE || lp == LP_PRESETS_MORE || lp == LP_YC_PACK2 ||
                                         (lp >= LP_FREE26 && lp <= LP_FREE37 && lp != LP_HUD && lp != LP_HUDCOL); }  // v3.80 L0: + 22, 24 .. 37  // v3.83 HB: - 22 (Health Bars)  // v3.84 PAGE: - 24 (Fog)  // v3.86 U6: - 27, 28 (HUD, Colours)
// the order layout.inc builds the pages in: children before their parents (a folder row needs its page built)
#define OL_PAGES LP_MAX  // v3.58 PV358: 20 pages (was LP_MAX - 3: 19); ids 17 and 20 stay free  // v3.62 HY362: 21 (17 = Henry's Body)  // v3.64 OL364: all 22 (20 = Spirit Key)  // v3.65 RZ365A: all 38
static const int kOlBuildOrder[OL_PAGES] = {
    // v3.80 L0: children before their parents: Item Rarity (23) before Chances (45), Setup (20) before Effects (4); the 15 unused ids anywhere
    LP_FINETUNE, LP_DROPS, LP_ITEMSP, LP_ENEMYSP, LP_RARITY /* v3.80 */, LP_CHANCES /* v3.78 CH378 / CH378b */,
    LP_HEALTHBARS /* v3.83 HB: before HUD */, LP_HUDCOL, LP_HUD /* v3.86 U6: before Interface */, LP_FOG /* v3.84 PAGE: before Environment */, LP_EBODY /* v3.94.0 MENU: before Room 302 */, LP_FREE26, LP_FREE29, LP_FREE30, LP_FREE31, LP_FREE32, LP_FREE33, LP_FREE34,
    LP_FREE35, LP_FREE36, LP_FREE37,
    LP_WIDESCREEN /* v3.69 */, LP_YC_PACK2, LP_YC_PACK /* v3.74 */, LP_YC_MORE, LP_PRESETS_MORE, LP_PEILEEN /* v3.97.0 OPTIONS (was LP_PRESETS) */, LP_YCONTENT /* v3.69 */, LP_STEER, LP_CAMERA, LP_HBODY /* v3.62 HY362 */, LP_R302, LP_SUBT, LP_MENUS, LP_GRAIN, LP_DOF /* v3.58 PV358 */, LP_SHADOWS, LP_PLAYER,
                                               LP_COMBAT, LP_ITEMS, LP_ENEMIES, LP_FXSETUP /* v3.80 L0 (was LP_SPIRITKEY, v3.64 OL364) */, LP_POWERS, LP_RANDO, LP_DISPLAY, LP_CONTROLS,
                                               LP_INTERFACE, LP_SOUND, LP_EFFECTS, LP_GAMEPLAY };

// the interim places of R3 + R4 (a plan row on another page than the plan's, until R5 moves the stock rows; PLAN section 4's
// fallbacks): the plan's page and row, the page (plan id) it is on now, why. v3.55 OL56: StockMoves=0 only (with StockMoves=1
// every row is on its plan page: none)
typedef struct { const char *pp, *pn, *now, *why; } OlInterim;
static const OlInterim kOlInterim[] = {
    { "sound", "Sound Mode", "display", "R5 moves the stock Sound row; until then value-only on Display (no Enter)" },
    { "sound", "Music Volume", "display", "R5 (still BGM Volume: the bar is drawn by its stock label id)" },
    { "sound", "SFX Volume", "display", "R5 (still SE Volume)" },
    { "display", "Renderer", "sound", "PLAN 4 fallback: the sound rows stay on Display and Effects is full, so Renderer goes to Sound" },  // v3.58 PV358: was Effects
    { "display", "Frame Pacing", "sound", "PLAN 4 fallback: the same as Renderer (v3.70 P5; FALLBACK_RELIEF display: Renderer, Wide Screen, Frame Pacing)" },
    { "display", "Wide Screen", "sound", "PLAN 4 fallback: the same as Renderer (Display keeps 11; FALLBACK_RELIEF display: Renderer, Wide Screen)" },  // v3.69 (was the Cut-scene View and Menu Sides rows: v3.61 WS361 / v3.62 WS362)
    { "room302", "Head Bob", "controls", "R5 moves the first-person three; until then above Camera" },
    // v3.64 OL364: FALLBACK_RELIEF controls (OA1-1): with the first-person three on Controls it would hold 12, so both FOVs go
    { "controls", "World FOV", "camera", "PLAN 4 fallback: Room 302's three stock rows stay on Controls; both FOV rows to Camera" },
    { "controls", "Room 302 FOV", "camera", "PLAN 4 fallback: the same, side by side" },
    { "controls", "Map Shortcut", "camera", "PLAN 4 fallback: the same (FALLBACK_RELIEF), after the FOVs" },  // v3.66 IN366
    { "room302", "Turn or Strafe", "controls", "R5" },  // v3.57 OLP1
    { "room302", "Invert Look", "controls", "R5" },
    { "subtitles", "Subtitles", "interface", "R5 makes the combo row a folder; until then the switch is Interface's row" },
    { "grain", "Film Grain", "interface", "R5 moves the stock Noise Effect switch" },
    { "shadows", "Shadows", "interface", "R5 moves the stock Realtime Shadow switch" },
    { "gameplay", "Blood Colour", "interface", "R5 moves the stock Blood Colour row" },
    { "interface", "Menu Font", "pause", "PLAN 4 fallback: Interface 13 -> 11, Menu Font into Menus" },
    { "interface", "Start-Up", "pause", "PLAN 4 fallback: the same" },
    // v3.63.3 HW3633: HUD Width hidden (no interim place)
};
#define OL_INTERIM_N ((int)(sizeof kOlInterim / sizeof kOlInterim[0]))
// the renames of PLAN section 4's fallbacks: a new row's or page's own word that is not the plan's (v3.55 OL56: StockMoves=0 only)
typedef struct { const char *pp, *pn, *now; } OlRename;
static const OlRename kOlRenames[] = {
    { "interface", "Pause Menu", "Menus" },  // the folder row
    { "pause", "", "Menus" },                // the page's title
};
#define OL_RENAME_N ((int)(sizeof kOlRenames / sizeof kOlRenames[0]))

// a row count's pitch (sh4windowmod.c SlotRowStep) and the y the last row ends at (rows from y 96, 24 high)
static int OlPitch(int n) { return n <= 8 ? 32 : n == 9 ? 28 : n == 10 ? 26 : n == 11 ? 24 : 22; }
// v3.78 CH378: the two table pages (Enemy Drops, Fine Tune) keep the 12-row pitch 22 whatever their row count (the graph sits below the
// rows) and their description one line lower (descfit.inc DescShift)
#define OL_TABLE_DESC_SHIFT 60
static int OlTablePage(int lp) { return lp == LP_DROPS || lp == LP_FINETUNE || lp == LP_ITEMSP || lp == LP_ENEMYSP || lp == LP_RARITY || lp == LP_CHANCES; }  // v3.78 CH378b: + the two spawn pages; v3.80 G2: + Item Rarity; G3: + Chances (the preset overview below its rows)
static int OlPitchFor(int lp, int n) { return OlTablePage(lp) ? 22 : OlPitch(n); }
static int OlLastRowEnd(int n) { return n > 0 ? 96 + OlPitch(n) * (n - 1) + 24 : 96; }
// v3.55 OL56: a row is in the layout of moves (1 = StockMoves=1)
static int OlRowOn(const OlRowDef *d, int moves)
{
    return d->mode == OLM_BOTH || (d->mode == OLM_MOVES) == (moves != 0);
}
// the rows of a page's list in the layout of moves: the i-th row (NULL past the end) and the count
static const OlRowDef *OlRowNth(const OlRowDef *r, int moves, int i)
{
    int k;
    for (k = 0; r && r[k].kind != OLK_END; ++k)
        if (OlRowOn(&r[k], moves) && i-- == 0) return &r[k];
    return 0;
}
static int OlRowCount(const OlRowDef *r, int moves)
{
    int n = 0;
    while (OlRowNth(r, moves, n)) ++n;
    return n;
}
// a page's title in the layout of moves (the leaf; look.inc draws "Parent > Page")
static const char *OlTitle(int lp, int moves)
{
    if (lp < 0 || lp >= LP_MAX) return 0;
    return !moves && kOlPage[lp].titleStock ? kOlPage[lp].titleStock : kOlPage[lp].title;
}
// v3.69: a page's parent in the layout of moves (Wide Screen: Display, or Sound with StockMoves=0, where Display is full)
static int OlParent(int lp, int moves)
{
    return lp >= 0 && lp < LP_MAX ? (!moves && kOlPage[lp].parentStock ? kOlPage[lp].parentStock : kOlPage[lp].parent) : -1;
}
static int OlBlueKind(int kind) { return kind == OLK_SCREEN || kind == OLK_COMBO || kind == OLK_FOLDER; }  // drawn blue
static int OlOpensKind(int kind) { return kind == OLK_COMBO || kind == OLK_FOLDER; }  // Enter opens page arg
// the top page of lp (walks the tree; -1 = none within 4 levels)
static int OlTopOf(int lp)
{
    int i;
    for (i = 0; i < 4 && lp >= LP_N && lp < LP_MAX; ++i) lp = kOlPage[lp].parent;
    return lp >= 0 && lp < LP_N ? lp : -1;
}
// v3.75 Z (V-D1-N01 / D1-03): a grey row's buzzer is once per PRESS. The page input calls a row's input every frame while Left / Right
// is held (options_523080.c:1846), so a row must not buzz on the call, only on the press signals StepValue reads: confirm
// (0x4F84A0), a click, or the pad's Left / Right press bits (0x5542C0 & 0x0C: one per press, not per frame).
static int OlGreyBuzz(int grey, int confirm, int click, int padBits) { return grey && (confirm || click || (padBits & 0x0C)); }
#endif
