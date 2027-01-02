// ================================================================ v3.54 OL34: the Options layout, rounds R3 + R4
// Spec: staging/options_layout/PLAN.md (sections 2, 4, 5, 6, 9), its data tools/layout_data.py and R0_REPORT.md (every
// move GO; R4's code changes 1-7); brief staging/v354_layout/BRIEF.md. The data is layout_sim.h (test\layout_sim_test.c).
//   R3  Option 5 becomes Gameplay: Player, Combat, Items, Enemies, Powers, Randomizer (Refined's rows only); Curse Meter and
//       Enemy Health go to Interface, Supply Drops to Items.
//   R4  Option 4's rows go to Display (Aspect Ratio, Display Mode, Monitor, Frame Rate) and Controls > Camera / Room 302
//       (the Fields of View, Room 302's rows); Option 6 becomes Interface > Menus with Menu Font and Start-Up; Controls >
//       Camera holds the pause camera's settings, Steering the third level; Screen Effects becomes the top page Effects
//       with Film Grain > and Shadows >; v3.52's Sound page is top page 3 (Exit, no parent; Sound Mode lost its Enter).
//   The stock rows stay on their stock pages until R5 (the sound three, the first-person three, the Subtitles / Noise /
//   Shadow switches, Blood Colour): PLAN section 4's fallbacks keep every page at 11 rows at most (Renderer moves to
//   Effects; Menu Font and Start-Up into the Pause Menu folder, renamed Menus).
// How: the v3.53 builders still build their pages, as origin pages (OP_*, g_opTable). OlLayoutBuild copies each record the
// plan places (found by its own input function: R0 R4-4, never by index) into the live page's table and keeps its origin
// page / row: RowChangedDraw, the greys, the long values and the arrow rules (sh4windowmod.c) ask in origin terms, so a
// moved row keeps every v3.53 answer (and a stock record answers with its own cfg byte: R0 R4-2). New rows: the folders
// (value-less, opening their page through REQ_OPEN), Back (REQ_BACK), Exit (the game's), the camera settings (the pause
// Extra Menu > Camera's own steps, camera.inc CamRowStep). No exe site of its own; every ini key and written word stays.
// v3.55 OL56 (rounds R5 + R6; staging/v355_layout/BRIEF.md, R0_REPORT.md's R5 list): the stock moves. layout_sim.h gives
// every row a mode; the hidden [Options] StockMoves (default 1) picks the layout:
//   1  every page is the plan's section 5 page: the sound three on Sound (Music / Effects Volume by name: the one exe patch
//      at 0x525672, volbar_sim.h, makes the bar test ask the record's input), Invert Look / Head Bob / Left / Right in
//      Controls > Room 302, the Subtitles / Film Grain / Shadows switches row 0 of their folders (the stock inputs: Enter
//      flips them, as the game's own On / Off rows), Interface's Subtitles a pure folder, Blood Colour on Gameplay,
//      Renderer on Display, Menu Font / Start-Up on Interface, the folder "Pause Menu" again;
//   0  v3.54's interim layout, row for row (no exe patch). Also the fallback when the sub-screen fade is not in place (the
//      folders that hold the three switches need it).
// The moved stock records keep their origin (page, row): the yellow (StockRowChangedAt: the record's own cfg byte), the
// exit scan 0x523D20 and the discard 0x526B6F are the game's, by byte (R0 R5-3 / R5-4); g_stockView is 7 on every page
// (R4-1), so no stock page / row / language case of the 13 page reads fires on a moved record.

typedef char OlCamRowsMatch[OL_CAM_ENABLE == CAMR_ENABLE && OL_CAM_DIST == CAMR_DIST && OL_CAM_SIDE == CAMR_SIDE &&
                            OL_CAM_HEIGHT == CAMR_HEIGHT && OL_CAM_TILT == CAMR_TILT && OL_CAM_TURN == CAMR_TURN &&
                            OL_CAM_TILTSPD == CAMR_TILTSPD && OL_CAM_INVX == CAMR_INVX && OL_CAM_INVY == CAMR_INVY &&
                            OL_CAM_WALL == CAMR_WALL && OL_CAM_MARGIN == CAMR_MARGIN && OL_CAM_FIXED == CAMR_FIXED &&
                            OL_CAM_N == CAMR_N ? 1 : -1];
typedef char OlIdsFit[LP_MAX <= 50 && OL_ROWS <= 16 && WT_ARG_N <= 255 ? 1 : -1];  // look.inc's per-page arrays hold LP_MAX; BYTE kinds / args  // v3.65 RZ365A: 24 -> 40 (LP_MAX 38; a weight row's arg is a BYTE)  // v3.73: 43 (the dynamic pages 40 .. 42)

// ---------------------------------------------------------------- the text block MSG_V54 + 0 .. 127 (handed out in order)
// v3.55 OL56: + MSG_V55 + 0 .. 63 (MSG_V55 = MSG_V54 + 128: one pool of 192 ids handed out in order; the test counts each
// layout's texts)
// v3.65 RZ365A: + MSG_V65 + 256 .. 319 (DESIGN 8: the 16 new pages' titles, folders and Back lines; 192 -> 256). The pool's
// index i answers id MSG_V54 + i below 192 and MSG_V65 + 256 + (i - 192) from there (Ol4Id / Ol4Text)
// v3.81.1: + MSG_V64 + 0 .. 111 (that block was never used: 256 -> 368). v3.81.0 handed out more than 256 texts (the units
// outside this file pool their words too) and every text past the end showed text 0 (the Monitor row's grey line).
// v3.91 LANT: + MSG_V91 + 0 .. 31 (368 -> 400: the lantern's seven texts left 3 free)
// v3.94.0 MENU: MSG_V91 + 0 .. 63 (400 -> 432: Eileen's Body left 4 free)
#define OL4_N 432
#define OL4_LOW 192  // MSG_V54 + 0 .. 127 and MSG_V55 + 0 .. 63: one run of ids
#define OL4_MID 256  // MSG_V65 + 256 .. 319
#define OL4_TOP 368  // MSG_V64 + 0 .. 111; from here MSG_V91
typedef char Ol4PoolFits[MSG_V55 == MSG_V54 + 128 && MSG_V56 == MSG_V55 + 64 && OL4_LOW == 128 + 64 && OL4_MID == OL4_LOW + 64 &&
                         V65_OL4X0 + (OL4_MID - OL4_LOW) == 320 && MSG_V65 == MSG_V64 + 112 && OL4_TOP == OL4_MID + 112 && MSG_END - MSG_V91 == OL4_N - OL4_TOP ? 1 : -1];
static BYTE g_txtOl4[OL4_N][112];  // v3.66 PK366: 112 (was 96: 92 characters; Gameplay > About's line has about 100, wrapped by descfit.inc)
static const char *g_ol4Src[OL4_N];
static int g_ol4Used, g_ol4Full;
static const BYTE g_ol4Empty[4] = { 0x00, 0x80, 0xFF, 0xFF };  // an id of the block not handed out: an empty text
static int Ol4Id(int i) { return i < OL4_LOW ? MSG_V54 + i : i < OL4_MID ? MSG_V65 + V65_OL4X0 + (i - OL4_LOW) : i < OL4_TOP ? MSG_V64 + (i - OL4_MID) : MSG_V91 + (i - OL4_TOP); }
static const BYTE *Ol4Text(int id)
{
    const int i = id >= MSG_V91 && id < MSG_END ? OL4_TOP + (id - MSG_V91)
                : id >= MSG_V64 && id < MSG_V65 ? OL4_MID + (id - MSG_V64)
                : id >= MSG_V65 + V65_OL4X0 && id < MSG_V65 + V65_OL4X0 + (OL4_MID - OL4_LOW) ? OL4_LOW + id - (MSG_V65 + V65_OL4X0)
                : id >= MSG_V54 && id < MSG_V54 + OL4_LOW ? id - MSG_V54 : -1;
    return i >= 0 && i < g_ol4Used ? g_txtOl4[i] : g_ol4Empty;
}
static int Ol4Add(const char *s)  // the id of text s (the same text: the same id)
{
    int i;
    if (!s) s = "";
    for (i = 0; i < g_ol4Used; ++i)
        if (g_ol4Src[i] == s || !strcmp(g_ol4Src[i], s)) return Ol4Id(i);  // v3.65 RZ365A: Ol4Id (was MSG_V54 + i)
    if (g_ol4Used >= OL4_N) {
        if (!g_ol4Full++) LogAnomaly("options", "the text pool is full (%d texts): \"%.40s\" and later texts show empty", OL4_N, s);
        return MSG_V65 + 80;  // a reserved id with no text (MsgText: the blank text), never text 0 (was MSG_V54)
    }
    g_ol4Src[g_ol4Used] = s;
    Encode(g_txtOl4[g_ol4Used], sizeof g_txtOl4[0], s);
    return Ol4Id(g_ol4Used++);
}

#include "vlines.inc"  // v3.56 MN356: every value its own line (VlWrapRow / VlBuilt)
#include "wtrows.inc"  // v3.65 RZ365A: the weight rows (WtRowFill, the thunks, the hold repeat, the texts)
#include "dynrows.inc"  // v3.73 P3 / P4 (CONTRACT_P3P4.md 2.1): the dynamic rows (DyRowFill, the 35 thunk sets, the texts)

// ---------------------------------------------------------------- the per-row tables of the live pages
static DWORD g_olLive[LP_MAX][OL_ROWS * 7 + 1];
static signed char g_olOp[LP_MAX][OL_ROWS], g_olOr[LP_MAX][OL_ROWS];  // the origin page / row (-1: a new row)
static BYTE g_olKind[LP_MAX][OL_ROWS], g_olArg[LP_MAX][OL_ROWS];
static BYTE g_olSrc[LP_MAX][OL_ROWS];  // v3.70.1 P4: the row's source (OLS_*; OLS_NONE for folders / Back / Exit): RowChangedDraw asks OlSrcChanged for a row with no origin
static int g_olPlaced, g_olMissing, g_olFolders;
static char g_olMissed[400];
// v3.55 OL56: the layout ([Options] StockMoves: 1 the plan's places of the stock rows, 0 v3.54's interim places) and why
static int g_olMoves;
static const char *g_olMovesWhy = "";
static int g_vbOn;  // 0x525672 asks the record's input (Music / Effects Volume have the plan's names)

static int OlRowAt(int page, int row, int *op, int *orow, int *arg)
{
    *arg = 0;
    if (!g_olOn) {  // the stock pages only (no Refined pages): identity
        *op = page, *orow = row;
        return OLK_VALUE;
    }
    if ((unsigned)page >= LP_MAX || (unsigned)row >= (unsigned)g_lpCount[page] || row >= OL_ROWS) {
        *op = *orow = -1;
        return OLK_END;
    }
    *op = g_olOp[page][row], *orow = g_olOr[page][row], *arg = g_olArg[page][row];
    return g_olKind[page][row];
}
static int OlBlue(int page, int row)
{
    if (!g_olOn) return (page == 0 && (row == 1 || row == 2)) || (page == 1 && row == 0);  // the stock pages: Brightness, Gamma, Button Config
    if ((unsigned)page < LP_MAX && (unsigned)row < (unsigned)g_lpCount[page] && row < OL_ROWS && g_olKind[page][row] == OLK_DYN &&
        g_olArg[page][row] < DY_N && g_dy[g_olArg[page][row]].role == DYR_PEFOLDER)
        return 1;  // v3.97.0 OPTIONS: Player > Eileen is a folder to the player (blue)
    return (unsigned)page < LP_MAX && (unsigned)row < (unsigned)g_lpCount[page] && row < OL_ROWS && OlBlueKind(g_olKind[page][row]);
}
#include "fxpage_sim.h"  // v3.82 FX: OlFxPreviewPage (the page list; test\fx382_test.c)
static int OlFxPage(int lp) { return g_olOn && OlFxPreviewPage(lp); }  // v3.58 PV358: + Effects > Depth of Field  // v3.82 FX: + Effects > Setup

// ---------------------------------------------------------------- thunks: a folder's input, fixed lines, the camera rows
#define OL_OPEN(n) static int __cdecl OlOpen##n(BYTE *c, int k) { (void)c; (void)k; return GpOpen(n); }
OL_OPEN(6) OL_OPEN(7) OL_OPEN(8) OL_OPEN(9) OL_OPEN(10) OL_OPEN(11) OL_OPEN(12) OL_OPEN(13) OL_OPEN(14) OL_OPEN(15) OL_OPEN(16)  // v3.58 PV358: + 14
OL_OPEN(17) OL_OPEN(18) OL_OPEN(19) OL_OPEN(20) OL_OPEN(21)  // v3.62 HY362: + 17 (Henry's Body)  // v3.64 OL364: + 20 (Spirit Key)
OL_OPEN(22) OL_OPEN(23) OL_OPEN(24) OL_OPEN(25) OL_OPEN(26) OL_OPEN(27) OL_OPEN(28) OL_OPEN(29)  // v3.65 RZ365A: L365-0's ids 22 .. 37
OL_OPEN(30) OL_OPEN(31) OL_OPEN(32) OL_OPEN(33) OL_OPEN(34) OL_OPEN(35) OL_OPEN(36) OL_OPEN(37)
OL_OPEN(38) OL_OPEN(39)  // v3.69: Display > Wide Screen, Gameplay > Your Content
OL_OPEN(40) OL_OPEN(41) OL_OPEN(42)  // v3.73 P3 / P4: More Packs, Presets, More Presets
OL_OPEN(45) OL_OPEN(46) OL_OPEN(47) OL_OPEN(48) OL_OPEN(49)  // v3.78 CH378b: + Item Spawns (47), Fine Tune (48), Enemy Spawns (49); v3.78 CH378: Randomizer > Chances, Chances > Enemy Drops, Enemy Drops > Fine Tune
OL_OPEN(43) OL_OPEN(44)  // (unused pages since v3.115.0 X1)
static const void *OlOpenFn(int lp)
{
    static const void *const k365[] = { OlOpen22, OlOpen23, OlOpen24, OlOpen25, OlOpen26, OlOpen27, OlOpen28, OlOpen29,
                                                   OlOpen30, OlOpen31, OlOpen32, OlOpen33, OlOpen34, OlOpen35, OlOpen36, OlOpen37,
                                                   OlOpen38, OlOpen39, OlOpen40, OlOpen41, OlOpen42, OlOpen43, OlOpen44,
                                                   OlOpen45, OlOpen46, OlOpen47, OlOpen48, OlOpen49 };  // v3.74: + 43, 44
    typedef char OlOpenFits[sizeof k365 / sizeof k365[0] == LP_MAX - 22 ? 1 : -1];  // v3.74 MENU374B: one thunk per id 22 .. LP_MAX - 1 (unsized: a short list is a compile error)  // v3.65 RZ365A  // v3.69: + 38, 39  // v3.73: + 40 .. 42
    if (lp >= 22 && lp < LP_MAX) return k365[lp - 22];  // v3.65 RZ365A
    switch (lp) {
    case 6: return OlOpen6;
    case 7: return OlOpen7;
    case 8: return OlOpen8;
    case 9: return OlOpen9;
    case 10: return OlOpen10;
    case 11: return OlOpen11;
    case 12: return OlOpen12;
    case 13: return OlOpen13;
    case 14: return OlOpen14;  // v3.58 PV358: Effects > Depth of Field
    case 15: return OlOpen15;
    case 16: return OlOpen16;
    case 17: return OlOpen17;  // v3.62 HY362: Room 302 > Henry's Body
    case 18: return OlOpen18;
    case 19: return OlOpen19;
    case 20: return OlOpen20;  // v3.64 OL364: Powers > Spirit Key (OA1-3)
    case 21: return OlOpen21;
    }
    return NULL;
}
// v3.64 OL364: OL_FIX_N (32, was 24) is in layout_sim.h: test\layout_sim_test.c counts the lines of each layout against it
static DWORD g_olFixId[OL_FIX_N];
static int g_olFixUsed;
#define OL_FD(n) static int __cdecl OlFd##n(void) { return (int)g_olFixId[n]; }
OL_FD(0) OL_FD(1) OL_FD(2) OL_FD(3) OL_FD(4) OL_FD(5) OL_FD(6) OL_FD(7) OL_FD(8) OL_FD(9) OL_FD(10) OL_FD(11)
OL_FD(12) OL_FD(13) OL_FD(14) OL_FD(15) OL_FD(16) OL_FD(17) OL_FD(18) OL_FD(19) OL_FD(20) OL_FD(21) OL_FD(22) OL_FD(23)
OL_FD(24) OL_FD(25) OL_FD(26) OL_FD(27) OL_FD(28) OL_FD(29) OL_FD(30) OL_FD(31)  // v3.64 OL364
OL_FD(32) OL_FD(33) OL_FD(34) OL_FD(35) OL_FD(36) OL_FD(37) OL_FD(38) OL_FD(39) OL_FD(40) OL_FD(41) OL_FD(42) OL_FD(43)  // v3.65 RZ365A
OL_FD(44) OL_FD(45) OL_FD(46) OL_FD(47) OL_FD(48) OL_FD(49) OL_FD(50) OL_FD(51) OL_FD(52) OL_FD(53) OL_FD(54) OL_FD(55)
OL_FD(56) OL_FD(57) OL_FD(58) OL_FD(59) OL_FD(60) OL_FD(61) OL_FD(62) OL_FD(63)  // v3.73: OL_FIX_N 56 -> 64 (57 lines with the dynamic pages)
static const void *const kOlFd[OL_FIX_N] = { OlFd0, OlFd1, OlFd2, OlFd3, OlFd4, OlFd5, OlFd6, OlFd7, OlFd8, OlFd9, OlFd10, OlFd11,
                                             OlFd12, OlFd13, OlFd14, OlFd15, OlFd16, OlFd17, OlFd18, OlFd19, OlFd20, OlFd21, OlFd22, OlFd23,
                                             OlFd24, OlFd25, OlFd26, OlFd27, OlFd28, OlFd29, OlFd30, OlFd31,  // v3.64 OL364
                                             OlFd32, OlFd33, OlFd34, OlFd35, OlFd36, OlFd37, OlFd38, OlFd39, OlFd40, OlFd41, OlFd42, OlFd43,
                                             OlFd44, OlFd45, OlFd46, OlFd47, OlFd48, OlFd49, OlFd50, OlFd51, OlFd52, OlFd53, OlFd54, OlFd55,  // v3.65 RZ365A
                                             OlFd56, OlFd57, OlFd58, OlFd59, OlFd60, OlFd61, OlFd62, OlFd63 };  // v3.73
typedef char OlFixFits[sizeof kOlFd / sizeof kOlFd[0] == OL_FIX_N ? 1 : -1];  // v3.64 OL364: one thunk per id
static const void *OlFixDesc(const char *s)  // a description getter that answers the text s
{
    const DWORD id = (DWORD)Ol4Add(s);
    int i;
    for (i = 0; i < g_olFixUsed; ++i)
        if (g_olFixId[i] == id) return kOlFd[i];
    if (g_olFixUsed >= OL_FIX_N) return kOlFd[0];  // (cannot happen: the test counts the lines; 25 with StockMoves=1)  // v3.64 OL364  // v3.65 RZ365A: 47 of both layouts
    g_olFixId[g_olFixUsed] = id;
    return kOlFd[g_olFixUsed++];
}

// the camera's settings in Options (Controls > Camera / Steering): the pause Extra Menu > Camera's rows, its steps and words
static int g_olCamD[OL_CAM_N], g_olCamFixD[2], g_olCamSwD[2];
static DWORD g_olCamSwIds[4];  // Game, Shoulder, Eileen, Unavailable (the plan's order: the default first)
static int OlCamGrey(int r)
{
    if ((unsigned)r >= OL_CAM_N) return 0;
    if (r == OL_CAM_ENABLE) return 0;  // the switch: its origin grey (camera.inc CamRowGrey)
    return !CamOurs() || LkCamRowGrey(r) >= 0;
}
static int OlCamIn(int r)
{
    int enter, dir;
    if (OlCamGrey(r)) {  // inert: the buzzer on a press (as Room 302's grey rows)
        if (((Fn2)0x4F84A0)(0, 0x11) || (((Fn1)0x5542C0)(0) & 0x0C)) ((Fn1)0x56CC40)(0x9C44);
        return 0;
    }
    dir = CamDir(&enter);
    if (dir) CamRowStep(r, enter ? 1 : dir, enter);  // Left / Right step (a range clamps at its ends); Enter steps up and wraps
    return 0;
}
static int OlCamGet(int r) { return (unsigned)g_camIdx[r] <= (unsigned)g_camN[r] ? g_camIdx[r] : 0; }
static int OlCamDesc(int r)
{
    if (!CamOurs()) return MSG_CAM0 + (g_camOwner == CAM_OWN_PE || g_camOwner == CAM_OWN_WAIT ? CAMT_ROWD_PE : CAMT_ROWD_NA);
    {
        const int g = LkCamRowGrey(r);  // the reason first ("Needs the Shoulder camera.", "Needs Wall Zoom on.")
        if (g >= 0) return MSG_V53 + LK_R0 + g;
    }
    if (r == OL_CAM_FIXED) return g_olCamFixD[OlCamGet(r) == 1];
    return g_olCamD[r];
}
#define OL_CAMROW(n) \
    static int __cdecl OlCamIn##n(BYTE *c, int k) { (void)c; (void)k; return OlCamIn(n); } \
    static int __cdecl OlCamGet##n(void) { return OlCamGet(n); } \
    static int __cdecl OlCamDesc##n(void) { return OlCamDesc(n); }
OL_CAMROW(1) OL_CAMROW(2) OL_CAMROW(3) OL_CAMROW(4) OL_CAMROW(5) OL_CAMROW(6) OL_CAMROW(7) OL_CAMROW(8) OL_CAMROW(9)
OL_CAMROW(10) OL_CAMROW(11)
static const void *const kOlCamIn[OL_CAM_N] = { NULL, OlCamIn1, OlCamIn2, OlCamIn3, OlCamIn4, OlCamIn5, OlCamIn6, OlCamIn7, OlCamIn8,
                                                OlCamIn9, OlCamIn10, OlCamIn11 };
static const void *const kOlCamGet[OL_CAM_N] = { NULL, OlCamGet1, OlCamGet2, OlCamGet3, OlCamGet4, OlCamGet5, OlCamGet6, OlCamGet7,
                                                 OlCamGet8, OlCamGet9, OlCamGet10, OlCamGet11 };
static const void *const kOlCamDesc[OL_CAM_N] = { NULL, OlCamDesc1, OlCamDesc2, OlCamDesc3, OlCamDesc4, OlCamDesc5, OlCamDesc6,
                                                  OlCamDesc7, OlCamDesc8, OlCamDesc9, OlCamDesc10, OlCamDesc11 };
static int __cdecl OlCamSwGet(void) { const int v = CamRow6Get(); return v == 0 ? 1 : v == 1 ? 0 : v; }  // CamRow6Get: 0 Shoulder, 1 Game
static int __cdecl OlCamSwDesc(void)  // a line per value (the settings are on this page now: no "Settings: pause > ..." part)
{
    if (CamOurs()) return g_olCamSwD[g_cam.on ? 1 : 0];
    return CamRow6Desc();
}

// v3.66 PK366: Gameplay > About (L365-8, the user's in-game credits): Enter / a click does nothing (no sound: nothing changed);
// the row is there for its line, built once from the plan's words with the build's version (about_sim.h).
static int __cdecl OlAboutIn(BYTE *cfg, int count)
{
    (void)cfg;
    (void)count;
    return 0;
}
static void OlAboutInit(void)
{
    if (!AboutBuild(g_olAboutDesc, sizeof g_olAboutDesc, OLW_GAMEPLAY_ABOUT_D, SH4WM_VERSION, OLW_ABOUT_TESTERS))
        LogAnomaly("options", "Gameplay > About: its line did not fit %u bytes: the plan's line 1 alone", (unsigned)sizeof g_olAboutDesc);
    if (strlen(g_olAboutDesc) + 4 > sizeof g_txtOl4[0])  // (Encode keeps sizeof - 4 characters)
        LogAnomaly("options", "Gameplay > About: its line has %u characters, the text pool keeps %u", (unsigned)strlen(g_olAboutDesc),
                   (unsigned)(sizeof g_txtOl4[0] - 4));
}

// ---------------------------------------------------------------- the sources (each record by its own input function)
static void OlSrcIn(int s, const void **a, const void **b)
{
    *a = *b = NULL;
    switch (s) {
    case OLS_RES: *a = (const void *)0x525030; break;
    case OLS_ASPECT: *a = AspectInput; break;
    case OLS_DISPMODE: *a = DispInput; break;
    case OLS_MONITOR: *a = MonInput; break;
    case OLS_FPS: *a = FpsInput; break;
    case OLS_BRIGHT: *a = (const void *)0x524900; break;
    case OLS_GAMMA: *a = (const void *)0x525100; break;
    case OLS_SNDMODE: *a = SndRowIn, *b = (const void *)0x524B60; break;
    case OLS_BGM: *a = (const void *)0x524C00; break;
    case OLS_SE: *a = (const void *)0x524CD0; break;
    case OLS_RENDERER: *a = RendIn; break;
    case OLS_BUTTONS: *a = (const void *)0x524940; break;
    case OLS_DEFSPEED: *a = (const void *)0x524EB0; break;
    case OLS_VIB: *a = VibIn, *b = (const void *)0x524980; break;
    case OLS_OMNI: *a = OmIn; break;
    case OLS_HEADBOB: *a = (const void *)0x524690; break;
    case OLS_LEFTRIGHT: *a = (const void *)0x525140; break;
    case OLS_INVLOOK: *a = (const void *)0x5251E0; break;
    case OLS_FOV: *a = FovInput; break;
    case OLS_FOVFP: *a = FovFpInput; break;
    case OLS_CAMSW: *a = CamRow6In; break;
    case OLS_R3_DOWN: *a = R3In0; break;
    case OLS_R3_UP: *a = R3In1; break;
    case OLS_R3_FEEL: *a = R3In2; break;
    case OLS_R3_WALK: *a = R3In3; break;
    case OLS_LANG: *a = (const void *)0x524A20; break;
    case OLS_SUBTITLES: *a = SubRowInput, *b = (const void *)0x524AF0; break;
    case OLS_HGAUGE: *a = (const void *)0x524760; break;
    case OLS_ICONS: *a = (const void *)0x524830; break;
    case OLS_GRAIN_SW: *a = FxRowInput, *b = (const void *)0x524E40; break;
    case OLS_SHADOW_SW: *a = ShRowInput, *b = (const void *)0x524F20; break;
    case OLS_BLOOD: *a = BldIn, *b = (const void *)0x524DA0; break;
    case OLS_ENEMYHP: *a = HbIn0; break;
    case OLS_CURSE: *a = HbIn1; break;
    case OLS_EM0: *a = EmIn0; break;
    case OLS_EM1: *a = EmIn1; break;
    case OLS_EM2: *a = EmIn2; break;
    case OLS_EM3: *a = EmIn3; break;
    case OLS_EM4: *a = EmIn4; break;
    case OLS_EM5: *a = EmIn5; break;
    case OLS_SAVEBANKS: *a = SbOnIn; break;
    case OLS_MENUFONT: *a = FnIn; break;
    case OLS_STARTUP: *a = OpIn; break;
    case OLS_SUB0: *a = SubIn0; break;
    case OLS_SUB1: *a = SubIn1; break;
    case OLS_SUB2: *a = SubIn2; break;
    case OLS_SUB3: *a = SubIn3; break;
    case OLS_SUB4: *a = SubIn4; break;
    case OLS_SUB5: *a = SubIn5; break;
    case OLS_WIDTH: *a = SndWidthIn; break;
    case OLS_REVERB: *a = SndRevIn; break;
    case OLS_NIGHT: *a = SndNightIn; break;
    case OLS_SNDBG: *a = SndBgIn; break;  // v3.56 SD356
    case OLS_SNDDEV: *a = SdvIn; break;  // v3.60 SD360: Sound > Audio Device (sndfollow.inc)
    case OLS_VOICE: *a = SndVoiceIn; break;  // v3.73 P1: Sound > Voice Volume (sound.inc)
    case OLS_FILTER: *a = FxIn3; break;
    case OLS_CUT: *a = FxIn4; break;
    case OLS_BLOOM: *a = PpIn0; break;
    case OLS_GRADE: *a = PpIn1; break;
    case OLS_LENS: *a = PpIn2; break;
    case OLS_DOF: *a = DofPlayIn; break;  // v3.71 DF371: In Play (was DofModeIn)
    case OLS_BLUR: *a = DofCutIn; break;  // v3.71 DF371: In Cutscenes (was DofStrIn)
    case OLS_NSTR: *a = FxIn0; break;
    case OLS_NTYPE: *a = FxIn1; break;
    case OLS_NCOL: *a = FxIn2; break;
    case OLS_SHEDGE: *a = ShEdgeIn; break;
    case OLS_SHDARK: *a = ShDarkIn; break;
    case OLS_FSTR: *a = PvFsIn; break;  // v3.58 PV358
    case OLS_PREVIEW: *a = PvModeIn; break;  // v3.58 PV358
    case OLS_MOVE: *a = kGpIn[GP_MOVE]; break;
    case OLS_REGEN: *a = kGpIn[GP_REGEN]; break;
    case OLS_MED: *a = kGpIn[GP_MED]; break;
    case OLS_GRAB: *a = kPcIn[PC_GRAB]; break;
    case OLS_NOCLIP: *a = NcIn; break;
    case OLS_OHK: *a = kGpIn[GP_OHK]; break;
    case OLS_PACT: *a = kPcIn[PC_PACT]; break;
    case OLS_QC: *a = kPcIn[PC_QC]; break;
    case OLS_STEAL: *a = kPcIn[PC_STEAL]; break;
    case OLS_AMMO: *a = kPcIn[PC_AMMO]; break;
    case OLS_SHINE: *a = ItemInput; break;
    case OLS_TOOLBELT: *a = InvTbIn; break;
    case OLS_STACKS: *a = InvStIn; break;
    case OLS_DROPS: *a = kGpIn[GP_DROP]; break;
    case OLS_COPIES: *a = kGpIn[GP_COPIES]; break;
    case OLS_FOLLOW: *a = kGpIn[GP_FOLLOW]; break;
    case OLS_PURSUIT: *a = EfIn; break;
    case OLS_REVIVE: *a = kGpIn[GP_REVIVE]; break;
    case OLS_FADEIN: *a = FiIn; break;
    case OLS_DP: *a = kGpIn[GP_DP]; break;
    case OLS_AI: *a = kGpIn[GP_AI]; break;
    case OLS_ECHO: *a = kGpIn[GP_ECHO]; break;
    case OLS_ECHON: *a = kGpIn[GP_ECHON]; break;
    case OLS_GT: *a = GtIn; break;
    case OLS_RZ_ITEMS: *a = RzInItems; break;
    case OLS_RZ_R302: *a = RzInR302; break;  // v3.65 RZ365A: Include Room (W-R's record; - OLS_RZ_KEEP, Special Items retired)
    case OLS_RZ_MON: *a = RmInMon; break;
    case OLS_RZ_GHOSTS: *a = RzlInGhosts; break;
    case OLS_RZ_OUTFIT: *a = RzlInOutfit; break;
    case OLS_RZ_PERVISIT: *a = RzInPerVisit; break;  // v3.56 RI356: Reroll Visits (OLS_RZ_KEEP = Specials); Seed / New Seed gone
    case OLS_LOCKWALK: *a = LwIn; break;  // v3.59 CT359: Lock-On Walk (omnilatch.inc)
    case OLS_SPKEY: *a = SkInKey; break;  // v3.62 SK362: Gameplay > Powers > Spirit Key (spiritkey.inc, the Special origin page)
    case OLS_SPDUR: *a = SkInDur; break;  // v3.62 SK362
    case OLS_SPCOOL: *a = SkInCool; break;  // v3.62 SK362
    case OLS_CUTVIEW: *a = WsIn; break;  // v3.61 WS361: Display > Cut-scene View (widescreen.inc, the Presentation origin page)
    case OLS_HB_BODY: *a = HyIn0; break;  // v3.62 HY362: Room 302 > Henry's Body (hbody.inc, the Room 302 origin page)
    case OLS_HB_HEAD: *a = HyIn1; break;
    case OLS_HB_EYE: *a = HyIn2; break;
    case OLS_HB_BACK: *a = HyIn3; break;
    case OLS_HB_DOWN: *a = HyIn4; break;
    case OLS_HB_NEAR: *a = HyIn5; break;
    case OLS_EB_BODY: *a = EyIn0; break;  // v3.94.0 MENU: Room 302 > Eileen's Body (ebody_rows.inc, the Room 302 origin page)
    case OLS_EB_HEAD: *a = EyIn1; break;
    case OLS_EB_EYE: *a = EyIn2; break;
    case OLS_EB_AHEAD: *a = EyIn3; break;
    case OLS_EB_FEEL: *a = EyIn4; break;
    case OLS_EB_ARM: *a = EyIn5; break;  // v3.98.0 ARM: her reaching hand
    case OLS_EB_ARMNEAR: *a = EyIn6; break;
    case OLS_EB_ARMDELAY: *a = EyIn7; break;
    case OLS_EB_PAD: *a = EyIn8; break;  // v3.98.0 MOVE
    case OLS_HB_HAND: *a = HyIn6; break;  // v3.100.0 HENRY: Room 302 > Henry's Body > Henry's Hand
    case OLS_CUTSIDES: *a = WsSidesIn; break;  // v3.62 WS362: Display > Cut-scene Sides (widescreen.inc, the Presentation origin page)
    // v3.63.3 HW3633: OLS_HUDW (HUD Width, hudbox.inc HwIn) removed: the row is hidden
    // v3.65 RZ365A: the Randomizer round's rows (W-R's One Weapon Mode and action inputs, W-E's two cheats)
    case OLS_RZ_ONEWPN_I: case OLS_RZ_ONEWPN_S: *a = RzInOneWpn; break;  // one setting, two rows (Item Types, Supply Weights)
    case OLS_RZ_LIMITS_I: case OLS_RZ_LIMITS_S: *a = RzInLimits; break;  // v3.69 P4
    case OLS_RZ_GHOSTSAPPEAR: *a = RzInGhosts; break;  // v3.70 P4: Story Ghosts > Ghosts Appear
    case OLS_RZ_ROLLNOW: *a = RzInRollNow; break;
    case OLS_UNBREAK: *a = UbIn; break;   // Gameplay > Combat > Unbreakable (unbreakable.inc, the Special origin page)
    case OLS_DISCARD: *a = DcIn; break;   // Gameplay > Items > Discard Broken (discard.inc, the Special origin page)
    case OLS_MAPSC: *a = MpIn; break;     // v3.66 IN366: Controls > Map Shortcut (mapprompt.inc; no origin page)
    case OLS_ABOUT: *a = OlAboutIn; break;  // v3.66 PK366: Gameplay > About (an action row that does nothing)
    case OLS_CUSTOM: *a = CuRowIn; break;   // v3.68 C YC368: Gameplay > Your Content (modrows.inc; no origin page)
    case OLS_LOGDETAIL: *a = LdRowIn; break;  // v3.68 C LD368: Gameplay > Log Detail (modrows.inc; no origin page)
    case OLS_MOVIES: *a = MvRowIn; break;  // v3.69 P1 I3: Display > Wide Screen > Movies (movies.inc; no origin page)
    case OLS_PACING: *a = FpcRowIn; break;  // v3.70 P5: Display > Frame Pacing (pacediag.inc; no origin page)
    case OLS_FOG: *a = FogIn0; break;      // v3.80 E4: Effects > Depth of Field > Fog .. Fog Scatter (dof.inc; no origin page)
    case OLS_FOGDEN: *a = FogIn1; break;
    case OLS_FOGCOL: *a = FogIn2; break;
    case OLS_FOGSCAT: *a = FogIn3; break;
    case OLS_DARK: *a = FxrIn0; break;      // v3.81 L0: Effects > Setup > Darkness (fxrows.inc; no origin page)
    case OLS_FOGSTYLE: *a = FxrIn1; break;  // v3.81 L0: Effects > Depth of Field > Fog Style (fxrows.inc)
    case OLS_DIFF: *a = DifIn; break;       // v3.81 L0: Gameplay > Combat > Difficulty (difficulty.inc)
    case OLS_MENUWORDS: *a = WdRowIn; break;  // v3.95.0 LOAD: Interface > Menu Words (words.inc; no origin page)
    case OLS_OBSCURE: *a = ObRowIn; break;  // v3.83 OV: Gameplay > Enemies > Obscure Victims (obscure.inc; no origin page)
    case OLS_OBREVEAL: *a = ObRevRowIn; break;  // v3.84 OB: Gameplay > Enemies > Seen in Visions (obscure.inc; no origin page)
    case OLS_HBOPAC: *a = HbxIn0; break;    // v3.83 HB: Interface > Health Bars > Opacity (hudbars.inc; no origin page)
    case OLS_HBPLACE: *a = HbxIn1; break;   // v3.83 HB: Interface > Health Bars > Placement
    case OLS_FOGWISP: *a = FxrIn2; break;   // v3.84 PAGE: Effects > Environment > Fog > Wisps, Ground Fog, In Cutscenes (fxrows.inc)
    case OLS_FOGGROUND: *a = FxrIn3; break;
    case OLS_FOGCUT: *a = FxrIn4; break;
    case OLS_DOFRAD: *a = FxrIn8; break;    // v3.100.0 FOCUS: Effects > Depth of Field > Focus Radius (fxrows.inc)
    case OLS_LENSFX: *a = FxrIn6; break;    // v3.93 LENS: Effects > Film Grain > Lens Effect, Lens Strength (fxrows.inc)
    case OLS_LENSSTR: *a = FxrIn7; break;
    case OLS_LANTERN: *a = FxrIn5; break;   // v3.91 LANT: Effects > Environment > Lantern (fxrows.inc)
    case OLS_MOUSECAM: *a = CmIn0; break;   // v3.84 MC: Controls > Camera > Steering > Mouse Camera / Sensitivity (camera.inc)
    case OLS_MOUSESENS: *a = CmIn1; break;
    case OLS_RZ_MUSIC: *a = McbOlMusicIn; break;  // v3.106.0 SFX
    case OLS_RZ_SOUNDS: *a = McbOlSoundsIn; break;
    case OLS_LANRANGE: *a = FxrIn10; break;  // v4.7.0 BARS
    case OLS_LANBRIGHT: *a = FxrIn11; break;
    case OLS_LANPASS: *a = FxrIn9; break;   // v3.112.0 LSH: Effects > Environment > Lantern Shadows (fxrows.inc)
    case OLS_HERREGEN: *a = RhRowIn; break;  // v3.117.0 REGEN: Player > Eileen > Eileen's Regen (regen.inc; no origin page)
    case OLS_HDBAR: *a = HstIn13; break;  // v4.7.0 HDBAR (hudset.inc)
    case OLS_HUDSFX: *a = HstIn14; break;
    case OLS_HDMAPS: *a = HdpIn0; break;  // v4.8.0 HDPIC (hdpics.inc)
    case OLS_HDMEMOS: *a = HdpIn1; break;
    case OLS_HDMENUS: *a = HdpIn2; break;
    case OLS_HDICONS: *a = HdpIn3; break;
    case OLS_TITLEMENU: *a = TtmRowIn; break;  // v3.112.0 TITLE: Interface > Title Menu (title.inc; no origin page)
    case OLS_SEETHRU: *a = StwIn; break;     // v3.89 W: Controls > Camera > Steering > See Through Walls (walls.inc)
    case OLS_HUDSTYLE: *a = HstIn0; break;  // v3.86 U6: Interface > HUD, HUD > Colours (hudset.inc; no origin page)
    case OLS_HUDCOLOUR: *a = HstIn1; break;
    case OLS_HUDLINE: *a = HstIn2; break;
    case OLS_HUDRING: *a = HstIn3; break;
    case OLS_HUDSIZE: *a = HstIn4; break;
    case OLS_HUDOPAC: *a = HstIn5; break;
    case OLS_HUDCHARGE: *a = HstIn6; break;
    case OLS_HUDREGEN: *a = HstIn7; break;
    case OLS_HUDBELT: *a = HstIn8; break;
    case OLS_HUDEYE: *a = HstIn9; break;
    case OLS_HUDWCUR: *a = HstIn10; break;  // v3.91 LOOK
    case OLS_HUDICUR: *a = HstIn11; break;
    case OLS_HUDLOOK: *a = HstIn12; break;
    }
}
// v3.65 RZ365A: a value row whose record no origin page holds (yet): built here from its owner's functions, so the row is
// there whichever page its owner fills (W-R may keep One Weapon Mode off the Randomizer origin page; W-E's rows are on the
// Special page). Off / On: One-Hit Kill's value texts (as omnilatch.inc LwFillRow). A row built here has no origin: no yellow
static DWORD g_olOnOffIds[2];
static int OlSrcNew(int s, DWORD *r, const OlRowDef *d)
{
    const int label = Ol4Add(d->label ? d->label : d->pn);
    switch (s) {
    case OLS_RZ_ONEWPN_I: case OLS_RZ_ONEWPN_S: FillRow(r, RzInOneWpn, RzGetOneWpn, g_olOnOffIds, 2, label, RzDescOneWpn); return 1;
    case OLS_RZ_LIMITS_I: case OLS_RZ_LIMITS_S: FillRow(r, RzInLimits, RzGetLimits, g_rzIdsLimits, 2, label, RzDescLimits); return 1;  // v3.69 P4
    case OLS_RZ_GHOSTSAPPEAR: FillRow(r, RzInGhosts, RzGetGhosts, g_rzIdsGhosts, 2, label, RzDescGhosts); return 1;  // v3.70 P4
    case OLS_UNBREAK: FillRow(r, UbIn, UbGet, g_olOnOffIds, 2, label, UbDesc); return 1;
    case OLS_DISCARD: FillRow(r, DcIn, DcGet, g_olOnOffIds, 2, label, DcDesc); return 1;
    case OLS_MAPSC: FillRow(r, MpIn, MpGet, g_olOnOffIds, 2, label, MpDesc); return 1;  // v3.66 IN366
    case OLS_CUSTOM: FillRow(r, CuRowIn, CuRowGet, g_olOnOffIds, 2, label, CuRowDesc); return 1;  // v3.68 C YC368
    case OLS_LOGDETAIL: FillRow(r, LdRowIn, LdRowGet, g_mrLdIds, LOG_ROW_N, label, LdRowDesc); return 1;  // v3.68 C LD368
    case OLS_MOVIES: FillRow(r, MvRowIn, MvRowGet, g_mvIds, MV_N, label, MvRowDesc); return 1;  // v3.69 P1 I3
    case OLS_PACING: FillRow(r, FpcRowIn, FpcRowGet, g_fpcIds, 2, label, FpcRowDesc); return 1;  // v3.70 P5
    case OLS_FOG: case OLS_FOGDEN: case OLS_FOGCOL: case OLS_FOGSCAT: FogFillRow(s - OLS_FOG, r, label); return 1;  // v3.80 E4 (dof.inc)
    case OLS_DARK: FxrFillRow(FXR_DARK, r, label); return 1;  // v3.81 L0 (fxrows.inc)
    case OLS_FOGSTYLE: FxrFillRow(FXR_STYLE, r, label); return 1;
    case OLS_DIFF: DifFillRow(r, label); return 1;  // v3.81 L0 (difficulty.inc)
    case OLS_MENUWORDS: WdFillRow(r, label); return 1;  // v3.95.0 LOAD (words.inc)
    case OLS_HERREGEN: FillRow(r, RhRowIn, RhRowGet, g_olOnOffIds, 2, label, RhRowDesc); return 1;  // v3.117.0 REGEN (regen.inc)
    case OLS_HDBAR: case OLS_HUDSFX: HstFillRow(HUDR_BAR + s - OLS_HDBAR, r, label); return 1;  // v4.7.0 HDBAR
    case OLS_HDMAPS: case OLS_HDMEMOS: case OLS_HDMENUS: case OLS_HDICONS: HdpFillRow(s - OLS_HDMAPS, r, label); return 1;  // v4.8.0 HDPIC
    case OLS_TITLEMENU: TtmFillRow(r, label); return 1;  // v3.112.0 TITLE (title.inc)
    case OLS_OBSCURE: ObFillRow(r, label); return 1;  // v3.83 OV (obscure.inc)
    case OLS_OBREVEAL: ObRevFillRow(r, label); return 1;  // v3.84 OB (obscure.inc)
    case OLS_HBOPAC: HbxFillRow(HBX_OPAC, r, label); return 1;  // v3.83 HB (hudbars.inc)
    case OLS_HBPLACE: HbxFillRow(HBX_PLACE, r, label); return 1;
    case OLS_FOGWISP: FxrFillRow(FXR_WISPS, r, label); return 1;  // v3.84 PAGE (fxrows.inc)
    case OLS_FOGGROUND: FxrFillRow(FXR_GROUND, r, label); return 1;
    case OLS_FOGCUT: FxrFillRow(FXR_CUT, r, label); return 1;
    case OLS_DOFRAD: FxrFillRow(FXR_FOCUS, r, label); return 1;  // v3.100.0 FOCUS
    case OLS_LENSFX: FxrFillRow(FXR_LENS, r, label); return 1;  // v3.93 LENS
    case OLS_LENSSTR: FxrFillRow(FXR_LENSSTR, r, label); return 1;
    case OLS_LANTERN: FxrFillRow(FXR_LANT, r, label); return 1;  // v3.91 LANT
    case OLS_LANRANGE: FxrFillRow(FXR_LRANGE, r, label); return 1;  // v4.7.0 BARS
    case OLS_LANBRIGHT: FxrFillRow(FXR_LBRIGHT, r, label); return 1;
    case OLS_LANPASS: FxrFillRow(FXR_LPASS, r, label); return 1;  // v3.112.0 LSH
    case OLS_MOUSECAM: CmFillRow(0, r, label); return 1;   // v3.84 MC (camera.inc)
    case OLS_MOUSESENS: CmFillRow(1, r, label); return 1;
    case OLS_RZ_MUSIC: case OLS_RZ_SOUNDS: McbOlFillRow(s == OLS_RZ_SOUNDS, r, label); return 1;  // v3.106.0 SFX
    case OLS_SEETHRU: StwFillRow(r, label); return 1;       // v3.89 W (walls.inc)
    case OLS_HUDSTYLE: case OLS_HUDCOLOUR: case OLS_HUDLINE: case OLS_HUDRING: case OLS_HUDSIZE: HstFillRow(s - OLS_HUDSTYLE, r, label); return 1;  // v3.86 U6 (hudset.inc; the order of HUDR_*)
    case OLS_HUDOPAC: case OLS_HUDCHARGE: case OLS_HUDREGEN: case OLS_HUDBELT: case OLS_HUDEYE: HstFillRow(s - OLS_HUDSTYLE, r, label); return 1;
    case OLS_HUDWCUR: case OLS_HUDICUR: case OLS_HUDLOOK: HstFillRow(s - OLS_HUDSTYLE, r, label); return 1;  // v3.91 LOOK
    }
    return 0;
}
// v3.70.1 P4 (QUEUE item 6): the yellow mark of a row OlSrcNew built (no origin page row: RowChangedDraw's `op < 0` used to
// answer 0 for it, so Movies, Log Detail, Your Content, Your Cheats (and Frame Pacing, Weapon Limits, Ghosts Appear) never
// turned yellow although the exit scan (PadChanged / GpChanged) saw them). The rule is the same as every other row's: the
// value against the Options-open snapshot of its owner (the snapshots live with the owners; nothing is copied here, so a
// changed default, e.g. P3's Movies / Menus Full Width, needs no edit here). One case per OlSrcNew case: test\yellow_rows_test.c
// scans both lists and fails when a built-here source has no answer.
// Returns -1 = not a built-here source (the caller keeps its answer)
static int OlSrcChanged(int s)
{
    switch (s) {
    case OLS_RZ_ONEWPN_I: case OLS_RZ_ONEWPN_S: return g_snapOn && g_rzOneWpn != g_rzSnap[RZS_ONEWPN];
    case OLS_RZ_LIMITS_I: case OLS_RZ_LIMITS_S: return g_snapOn && g_rzLimits != g_rzSnap[RZS_LIMITS];
    case OLS_RZ_GHOSTSAPPEAR: return g_snapOn && g_rzGhosts != g_rzSnap[RZS_GHOSTS];
    case OLS_UNBREAK: return UbRowChanged();
    case OLS_DISCARD: return DcRowChanged();
    case OLS_MAPSC: return MpChanged();
    case OLS_CUSTOM: return MrCuChanged();
    case OLS_LOGDETAIL: return MrLdChanged();
    case OLS_MOVIES: return MvChanged();
    case OLS_PACING: return FpcChanged();
    case OLS_FOG: case OLS_FOGDEN: case OLS_FOGCOL: case OLS_FOGSCAT: return FogRowChanged(s - OLS_FOG);  // v3.80 E4
    case OLS_DARK: return FxrRowChanged(FXR_DARK);  // v3.81 L0
    case OLS_FOGSTYLE: return FxrRowChanged(FXR_STYLE);
    case OLS_DIFF: return DifRowChanged();
    case OLS_MENUWORDS: return WdChanged();  // v3.95.0 LOAD
    case OLS_HERREGEN: return RhRowChanged();  // v3.117.0 REGEN
    case OLS_HDBAR: case OLS_HUDSFX: return HstRowChanged(HUDR_BAR + s - OLS_HDBAR);  // v4.7.0 HDBAR
    case OLS_HDMAPS: case OLS_HDMEMOS: case OLS_HDMENUS: case OLS_HDICONS: return HdpRowChanged(s - OLS_HDMAPS);  // v4.8.0 HDPIC
    case OLS_TITLEMENU: return TtmChanged();  // v3.112.0 TITLE
    case OLS_OBSCURE: return ObRowChanged();  // v3.83 OV
    case OLS_OBREVEAL: return ObRevRowChanged();  // v3.84 OB
    case OLS_HBOPAC: return HbxRowChanged(HBX_OPAC);  // v3.83 HB
    case OLS_FOGWISP: return FxrRowChanged(FXR_WISPS);  // v3.84 PAGE
    case OLS_FOGGROUND: return FxrRowChanged(FXR_GROUND);
    case OLS_FOGCUT: return FxrRowChanged(FXR_CUT);
    case OLS_DOFRAD: return FxrRowChanged(FXR_FOCUS);  // v3.100.0 FOCUS
    case OLS_LENSFX: return FxrRowChanged(FXR_LENS);  // v3.93 LENS
    case OLS_LENSSTR: return FxrRowChanged(FXR_LENSSTR);
    case OLS_LANTERN: return FxrRowChanged(FXR_LANT);  // v3.91 LANT
    case OLS_LANRANGE: return FxrRowChanged(FXR_LRANGE);  // v4.7.0 BARS
    case OLS_LANBRIGHT: return FxrRowChanged(FXR_LBRIGHT);
    case OLS_LANPASS: return FxrRowChanged(FXR_LPASS);  // v3.112.0 LSH
    case OLS_MOUSECAM: return CmRowChanged(0);   // v3.84 MC
    case OLS_MOUSESENS: return CmRowChanged(1);
    case OLS_RZ_MUSIC: case OLS_RZ_SOUNDS: return McbOlRowChanged(s == OLS_RZ_SOUNDS);  // v3.106.0 SFX
    case OLS_SEETHRU: return StwRowChanged();     // v3.89 W
    case OLS_HUDSTYLE: case OLS_HUDCOLOUR: case OLS_HUDLINE: case OLS_HUDRING: case OLS_HUDSIZE: return HstRowChanged(s - OLS_HUDSTYLE);  // v3.86 U6 (hudset.inc)
    case OLS_HUDOPAC: case OLS_HUDCHARGE: case OLS_HUDREGEN: case OLS_HUDBELT: case OLS_HUDEYE: return HstRowChanged(s - OLS_HUDSTYLE);
    case OLS_HUDWCUR: case OLS_HUDICUR: case OLS_HUDLOOK: return HstRowChanged(s - OLS_HUDSTYLE);  // v3.91 LOOK
    case OLS_HBPLACE: return HbxRowChanged(HBX_PLACE);
    }
    return -1;
}
static int OlSrcChangedAt(int page, int row)
{
    if ((unsigned)page >= LP_MAX || (unsigned)row >= OL_ROWS) return -1;
    if (g_olKind[page][row] == OLK_DYN) return DyRowChanged(g_olArg[page][row]);  // v3.73 P3 / P4: the provider's yellow (CONTRACT 2.1 step 5)
    return OlSrcChanged(g_olSrc[page][row]);
}
static const DWORD g_olActIds[2] = { 0, 0 };  // v3.65 RZ365A: an action row's value table (id 0 draws nothing; not look.inc's folder table)
#include "chances.inc"  // v3.78 CH378: the Chances pages' rows (CnRowFill, the thunks, the value texts, the graph call)
static int OlFindSrc(int s, int *op, int *orow)  // the origin record of source s (first match over the origin pages)
{
    const void *a, *b;
    int p, i;
    OlSrcIn(s, &a, &b);
    if (!a) return 0;
    for (p = 0; p < OP_MAX; ++p) {
        const DWORD *t = g_opTable[p];
        if (!t || g_opCount[p] <= 0 || g_opCount[p] > 40) continue;
        for (i = 0; i < g_opCount[p]; ++i)
            if (t[7 * i] == (DWORD)(ULONG_PTR)a || (b && t[7 * i] == (DWORD)(ULONG_PTR)b)) {
                *op = p, *orow = i;
                return 1;
            }
    }
    return 0;
}

// ---------------------------------------------------------------- building
static void OlMiss(int lp, const OlRowDef *d, const char *why)
{
    char s[96];
    ++g_olMissing;
    sprintf_s(s, sizeof s, "%s%s (%s)", g_olMissed[0] ? ", " : "", d->pn ? d->pn : "?", why);
    if (strlen(g_olMissed) + strlen(s) < sizeof g_olMissed - 4) strcat_s(g_olMissed, sizeof g_olMissed, s);
    LogV("options layout: page %d (%s): no %s row: %s", lp, kOlPage[lp].title, d->pn ? d->pn : "?", why);
}
static int OlBuildPage(int lp, const DWORD *stockExit)
{
    const OlPageDef *pd = &kOlPage[lp];
    DWORD *const t = g_olLive[lp];
    const OlRowDef *d;
    int n = 0, i;
    for (i = 0; (d = OlRowNth(pd->rows, g_olMoves, i)) != NULL && n < OL_ROWS - 1; ++i) {  // v3.55 OL56: the rows of this layout
        DWORD *const r = t + 7 * n;
        int kind = d->kind, op = -1, orow = -1, arg = d->arg;
        switch (kind) {
        case OLK_VALUE: case OLK_SCREEN: case OLK_COMBO: case OLK_CAMSW:
            if (!OlFindSrc(d->src, &op, &orow)) {
                if (kind == OLK_VALUE && OlSrcNew(d->src, r, d)) {  // v3.65 RZ365A: no origin record: built here
                    LogV("options layout: page %d (%s): %s built here (no origin record)", lp, kOlPage[lp].title, d->pn);
                    break;
                }
                OlMiss(lp, d, "not built this session");
                continue;
            }
            memcpy(r, g_opTable[op] + 7 * orow, 7 * 4);
            if (d->label && (d->src == OLS_BGM || d->src == OLS_SE) && !g_vbOn) {  // v3.55 OL56: no 0x525672 patch: the bar
                LogV("options layout: page %d: %s keeps its stock label (the bar is drawn by label id without the 0x525672 patch)",
                     lp, d->pn);
            } else if (d->label) {
                r[5] = (DWORD)Ol4Add(d->label);
            }
            if (d->desc) r[6] = (DWORD)(ULONG_PTR)OlFixDesc(d->desc);
            if (d->src == OLS_GRAIN_SW && r[0] == (DWORD)(ULONG_PTR)FxRowInput) r[0] = g_fxStockIn;  // a plain switch (R5 moves it)
            if (d->src == OLS_SHADOW_SW && r[0] == (DWORD)(ULONG_PTR)ShRowInput) r[0] = g_shStockIn;
            if (kind == OLK_VALUE && d->src == OLS_SUBTITLES) {  // v3.55 OL56 (R5): Interface > Subtitles' row 0, the stock switch
                r[0] = 0x524AF0;                               // (SubRowInput's Enter opened the page it is on now)
                r[6] = (DWORD)(ULONG_PTR)OlSubDesc;
            }
            if (kind == OLK_COMBO && (r[0] != (DWORD)(ULONG_PTR)SubRowInput || !g_subScreenOn || !g_lpCount[arg])) {
                kind = OLK_VALUE, arg = 0;  // no Subtitles page: the stock switch with its own line
                r[0] = 0x524AF0;
                r[6] = (DWORD)(ULONG_PTR)OlSubDesc;
            }
            if (kind == OLK_CAMSW) {
                r[1] = (DWORD)(ULONG_PTR)OlCamSwGet;
                r[3] = (DWORD)(ULONG_PTR)g_olCamSwIds;
                r[4] = 4;
                r[6] = (DWORD)(ULONG_PTR)OlCamSwDesc;
            }
            break;
        case OLK_FOLDER:
            if (!g_subScreenOn || (unsigned)arg >= LP_MAX || g_lpCount[arg] <= 0 || !OlOpenFn(arg)) {
                OlMiss(lp, d, g_subScreenOn ? "its page has no row" : "no sub-screen fade");
                continue;
            }
            FillRow(r, OlOpenFn(arg), (const void *)0x51EB10, (const DWORD *)0x654C54, 1, Ol4Add(d->label),
                    d->desc ? OlFixDesc(d->desc) : (const void *)R3DescFolder);  // (a copy of Button Config's shape: value-less, "Press")
            ++g_olFolders;
            break;
        case OLK_CHANCE:  // v3.78 CH378: a Chances row (chances.inc)
            if (!CnRowFill(r, d, g_olActIds)) {
                OlMiss(lp, d, "not a Chances row");
                continue;
            }
            break;
        case OLK_CAM:
            if (arg <= OL_CAM_ENABLE || arg >= OL_CAM_N || g_camN[arg] <= 0) {
                OlMiss(lp, d, "no camera texts");
                continue;
            }
            g_olCamD[arg] = Ol4Add(d->desc);
            FillRow(r, kOlCamIn[arg], kOlCamGet[arg], g_camIds[arg], g_camN[arg] + (g_camCust[arg] >= 0 ? 1 : 0), Ol4Add(d->label),
                    kOlCamDesc[arg]);
            break;
        case OLK_WEIGHT:  // v3.65 RZ365A: a weight row (wtrows.inc): its thunks, its share, label and line ids
            if (!WtRowFill(r, d)) {
                OlMiss(lp, d, "not a weight row");
                continue;
            }
            break;
        case OLK_DYN:  // v3.73 P3 / P4 (CONTRACT_P3P4.md 2.1 step 1): a dynamic slot's record (dynrows.inc), always built (the template)
            if (!DyRowFill(r, d)) {
                OlMiss(lp, d, "not a dynamic row");
                continue;
            }
            break;
        case OLK_ACTION: {  // v3.65 RZ365A: value-less, Enter acts (its owner's input); white, no triangle (OlBlueKind)
            const void *a, *b;
            OlSrcIn(d->src, &a, &b);
            if (!a) {
                OlMiss(lp, d, "no input");
                continue;
            }
            FillRow(r, a, (const void *)0x51EB10, g_olActIds, 1, Ol4Add(d->label), OlFixDesc(d->desc));  // (Button Config's shape)
            break;
        }
        case OLK_BACK:
            memcpy(r, stockExit, 7 * 4);  // Exit's record with Back's input / label / line (as gameplay.inc GpBackRow)
            r[0] = (DWORD)(ULONG_PTR)GpBackIn;
            r[5] = (DWORD)Ol4Add(d->label);
            r[6] = (DWORD)(ULONG_PTR)OlFixDesc(d->desc);
            CnBackRow(lp, r, (int)Ol4Add(d->desc));  // v3.119.0: the Chances pages' own
            break;
        case OLK_EXIT:
            memcpy(r, lp < 3 && g_opTable[lp] && g_opCount[lp] > 0 ? g_opTable[lp] + 7 * (g_opCount[lp] - 1) : stockExit, 7 * 4);
            break;
        default:
            continue;
        }
        VlWrapRow(r, kind, d);  // v3.56 MN356: the plan's value line where the row's code answers the row's line
        r[2] = 0;
        g_olOp[lp][n] = (signed char)op, g_olOr[lp][n] = (signed char)orow;
        g_olKind[lp][n] = (BYTE)kind, g_olArg[lp][n] = (BYTE)arg, g_olSrc[lp][n] = (BYTE)d->src;  // v3.70.1 P4: + the source
        if (kind != OLK_BACK && kind != OLK_EXIT && !(kind == OLK_DYN && arg >= PEO_S0 && arg <= PEO_FOLDER) /* v3.97.0 OPTIONS */) ++g_olPlaced;
        ++n;
    }
    if (lp >= LP_N && n <= 1) n = 0;  // a folder with Back alone: no page (its folder row is left out)
    t[7 * n] = 0;
    g_lpTable[lp] = n ? t : NULL;
    g_lpCount[lp] = n;
    g_lpTitle[lp] = lp == 0 ? MSG_V53 + OLT_T_DISPLAY : lp == 1 ? MSG_V53 + OLT_T_CONTROLS : lp == 2 ? MSG_V53 + OLT_T_INTERFACE
                                                     : (DWORD)Ol4Add(OlTitle(lp, g_olMoves));  // v3.55 OL56: Pause Menu / Menus
    return n;
}
// v3.55 OL56 (R0 R5-1): the volume bars by record. 0x525672 `mov eax,[ecx+14h]; cmp eax,25h` (6 bytes) -> `call VbLabelCmp;
// nop` (volbar_sim.h): BGM / SE Volume's inputs draw as bars whatever their label, every other record as the game decides.
// Byte-checked against the stock exe, listed in SH4WM_Patches (Poke), rolled back if the write does not read back; with
// [Options] StockMoves=0 never written. Without it the two rows keep their stock labels (BGM / SE Volume) and still draw.
static int __cdecl OlBarGrey(void) { return OlGreyDrawn(0) || LkRowGrey(g_drawSlot, g_drawRow); }  // v4.7.0 BARS: as the row's value (RowValue1)
static void VbGreyInstall(void)  // v4.7.0 BARS: without it a grey row's bar keeps its colour, nothing else
{
    static const Site kDraw = { VB_DRAW, { 0xE8, 0x4D, 0xE2, 0xFF, 0xFF }, VB_DRAW_LEN };
    g_vbGrey = OlBarGrey;
    if (SiteOk(&kDraw) && PokeBranch(VB_DRAW, 0xE8, VbBarDraw, VB_DRAW_LEN)) Log("options layout: a grey row's bar is drawn dim (0x52569E)");
}
static void VbInstall(void)
{
    static const Site kSite = { VB_SITE, { 0x8B, 0x41, 0x14, 0x83, 0xF8, 0x25 }, VB_LEN };
    BYTE want[VB_LEN];
    const BYTE *const at = (const BYTE *)(ULONG_PTR)VB_SITE;
    if (memcmp(kSite.stock, kVbStock, VB_LEN)) return;  // (one list of the stock bytes: volbar_sim.h)
    VbPatchBytes(VB_SITE, (unsigned long)(ULONG_PTR)VbLabelCmp, want);
    if (!memcmp(at, want, VB_LEN)) {  // (already ours: a second build in this session)
        g_vbOn = 1;
        g_vbExtraIn = (unsigned long)(ULONG_PTR)SndVoiceIn;  // v3.74 BARS374: Voice Volume draws the stock gauge too (volbar_sim.h)
        FxrBarsSet();  // v4.7.0 BARS
        return;
    }
    if (!SiteOk(&kSite)) {
        Log("options layout: 0x525672 is %02X %02X %02X %02X %02X %02X, not the stock 8B 41 14 83 F8 25 (another mod?): the volume bars "
            "stay by label id; Music / Effects Volume keep the names BGM / SE Volume", at[0], at[1], at[2], at[3], at[4], at[5]);
        return;
    }
    if (Poke(VB_SITE, want, VB_LEN) && !memcmp(at, want, VB_LEN)) {
        g_vbOn = 1;
        g_vbExtraIn = (unsigned long)(ULONG_PTR)SndVoiceIn;  // v3.74 BARS374: Voice Volume draws the stock gauge too (volbar_sim.h)
        FxrBarsSet();  // v4.7.0 BARS: Darkness, Lantern Range, Lantern Brightness
        VbGreyInstall();
        Log("options layout: the volume bars by record (0x525672, 6 bytes: a call to the stub; BGM / SE Volume's inputs 0x524C00 / "
            "0x524CD0; v3.74 BARS374: + Voice Volume's): Music Volume and Effects Volume have the plan's names");
        return;
    }
    if (memcmp(at, kSite.stock, VB_LEN)) Poke(VB_SITE, kSite.stock, VB_LEN);  // roll back whatever was written
    LogAnomaly("options", "layout: writing 0x525672 failed (%s): rolled back; Music / Effects Volume keep the names BGM / SE Volume",
               memcmp(at, kSite.stock, VB_LEN) ? "the stock bytes did not come back either" : "the stock bytes are back");
}
// ---------------------------------------------------------------- v3.73 P3 / P4: the dynamic pages (CONTRACT_P3P4.md 2.1 steps 2 - 4)
// The template of each page 39 .. 42: its rows as OlLayoutBuild built them (every dynamic slot, the More / Presets folders)
typedef struct {
    DWORD rec[OL_ROWS * 7];
    BYTE kind[OL_ROWS], arg[OL_ROWS], src[OL_ROWS];
    signed char op[OL_ROWS], orow[OL_ROWS];
    int n;
} OlDyTpl;
static OlDyTpl g_olTpl[LP_PRESETS_MORE - LP_YCONTENT + 1];  // v3.115.0 X1: 4 (was 6: + the pack pages 43 / 44)
typedef char OlDyTplFits[sizeof g_olTpl / sizeof g_olTpl[0] == 4 && LP_YC_MORE == LP_YCONTENT + 1 && LP_PEILEEN == LP_YCONTENT + 2 /* v3.97.0 OPTIONS */ &&
                         LP_PRESETS_MORE == LP_YCONTENT + 3 ? 1 : -1];
static int g_olTplOk;
static void OlDyTplSave(void)  // the end of OlLayoutBuild (after the tree)
{
    int k;
    for (k = 0; k < (int)(sizeof g_olTpl / sizeof g_olTpl[0]); ++k) {
        const int lp = LP_YCONTENT + k, n = g_lpCount[lp] > 0 && g_lpCount[lp] < OL_ROWS ? g_lpCount[lp] : 0;
        OlDyTpl *const tp = &g_olTpl[k];
        tp->n = n;
        if (!n) continue;
        memcpy(tp->rec, g_olLive[lp], 7 * 4 * n);
        memcpy(tp->kind, g_olKind[lp], n), memcpy(tp->arg, g_olArg[lp], n), memcpy(tp->src, g_olSrc[lp], n);
        memcpy(tp->op, g_olOp[lp], n), memcpy(tp->orow, g_olOr[lp], n);
    }
    g_olTplOk = 1;
}
// Recompose page lp (39 .. 42; anything else returns) from its template: the providers bind their slots first, then a row is
// kept when it is not a dynamic row or a folder, a folder to 41 always, to 40 / 42 when PkShownMore / PsShownMore, a dynamic
// row when its slot is shown. Run only where the page is not on screen (ResetPages; SubScreen before LoadSlot, screen black):
// a page's row count never changes while it is shown. Each child page's parent row follows its folder (-1 when left out:
// the page is then unreachable, its g_lpParent kept)
static void OlDyRefill(int lp)
{
    OlDyTpl *tp;
    DWORD *const t = (unsigned)lp < LP_MAX ? g_olLive[lp] : NULL;
    int i, n = 0, c;
    if (lp == LP_PEILEEN) return;  // v3.97.0 OPTIONS: page 41 is peopt.inc's (PeoRefill)
    if (!g_olOn || !g_olTplOk || lp < LP_YCONTENT || lp > LP_PRESETS_MORE) return;
    tp = &g_olTpl[lp - LP_YCONTENT];
    if (tp->n <= 0) return;  // (the page was not built: its folder is left out, nothing opens it)
    if (lp <= LP_YC_MORE) PkBindPage(lp);  // v3.74 PACKS374: pages 40 and 42 are unused (only their Back row): nothing to bind
    for (c = LP_YC_MORE; c <= LP_PRESETS_MORE; ++c)
        if (g_lpParent[c] == lp) g_lpParentRow[c] = -1;
    for (i = 0; i < tp->n && n < OL_ROWS - 1; ++i) {
        const int kind = tp->kind[i], arg = tp->arg[i];
        const int keep = kind == OLK_DYN ? arg < DY_N && g_dy[arg].shown
                       : kind == OLK_FOLDER ? (arg == LP_YC_MORE ? PkShownMore() : arg == LP_PRESETS_MORE ? 0 : 1)
                       : 1;
        if (!keep) continue;
        memcpy(t + 7 * n, tp->rec + 7 * i, 7 * 4);
        g_olKind[lp][n] = (BYTE)kind, g_olArg[lp][n] = (BYTE)arg, g_olSrc[lp][n] = tp->src[i];
        g_olOp[lp][n] = tp->op[i], g_olOr[lp][n] = tp->orow[i];
        if (kind == OLK_FOLDER && arg >= LP_YC_MORE && arg <= LP_PRESETS_MORE && g_lpParent[arg] == lp) g_lpParentRow[arg] = n;
        ++n;
    }
    t[7 * n] = 0;
    g_lpTable[lp] = t;
    g_lpCount[lp] = n;
    if (g_lcursor[lp] >= n) g_lcursor[lp] = n - 1;
    if (g_lcursor[lp] < 0) g_lcursor[lp] = 0;
    {
        static LONG s_q;
        if (LogQuota(&s_q, 64)) LogV("options layout: page %d (%s) recomposed: %d of %d rows", lp, kOlPage[lp].title, n, tp->n);
    }
}
#include "peopt.inc"  // v3.97.0 OPTIONS: Playable Eileen's settings (pages 10 and 41)
// ApplyAspectMenu, after every install that reads or changes the origin pages (OlStockRows last)
static void OlLayoutBuild(void)
{
    static const DWORD kExitAt = 0x654CC0 + 6 * 7 * 4;  // Option 1's stock Exit record (row 6)
    int i, lp, over = 0, pages = 0;
    if (!g_pagesOn) {
        Log("options layout: no Options pages (see above): the game's own three pages");
        return;
    }
    {   // v3.55 OL56: the layout (the hidden [Options] StockMoves; the folders that hold the stock switches need the fade route)
        const int ini = GetPrivateProfileIntA("Options", "StockMoves", 1, g_iniPath) != 0;
        g_olMoves = ini && g_subScreenOn;
        g_olMovesWhy = g_olMoves ? "" : !ini ? " ([Options] StockMoves=0: v3.54's places)" : " (no sub-screen fade: v3.54's places)";
        if (g_olMoves) VbInstall();
    }
    g_olCamSwIds[0] = MSG_CAM0 + CAMT_ROWV0 + 1, g_olCamSwIds[1] = MSG_CAM0 + CAMT_ROWV0 + 0;  // Game, Shoulder
    g_olCamSwIds[2] = MSG_CAM0 + CAMT_ROWV0 + 2, g_olCamSwIds[3] = MSG_CAM0 + CAMT_ROWV0 + 3;
    g_olCamSwD[0] = Ol4Add(OLW_CAMERA_CAMERA_MODE_VD_GAME), g_olCamSwD[1] = Ol4Add(OLW_CAMERA_CAMERA_MODE_VD_SHOULDER);  // v3.64 OL364
    g_olCamFixD[0] = Ol4Add(OLW_CAMERA_FIXED_ANGLES_VD_OFF), g_olCamFixD[1] = Ol4Add(OLW_CAMERA_FIXED_ANGLES_VD_ON);
    g_olOnOffIds[0] = MSG_GP0 + GPM_V0 + GP_OHK * GP_VMAX + 0;  // v3.65 RZ365A: Off / On (One-Hit Kill's value texts)
    g_olOnOffIds[1] = MSG_GP0 + GPM_V0 + GP_OHK * GP_VMAX + 1;
    WtTexts();  // v3.65 RZ365A: the weight rows' grey reasons
    CnTexts();  // v3.78 CH378: Enemy Drops' grey reason
    DyInit(g_olOnOffIds);  // v3.73 P3 / P4: the dynamic slots' roles and value tables (pack rows: Off / On)
    for (lp = 0; lp < LP_MAX; ++lp) {
        g_lpTable[lp] = NULL, g_lpCount[lp] = 0, g_lpTitle[lp] = 0;
        g_lpParent[lp] = -1, g_lpParentRow[lp] = -1;
        memset(g_olOp[lp], -1, sizeof g_olOp[lp]);
        memset(g_olOr[lp], -1, sizeof g_olOr[lp]);
        memset(g_olSrc[lp], 0, sizeof g_olSrc[lp]);  // v3.70.1 P4 (OLS_NONE is 0)
    }
    OlAboutInit();  // v3.66 PK366: Gameplay > About's line before its row is built
    for (i = 0; i < OL_PAGES; ++i) OlBuildPage(kOlBuildOrder[i], (const DWORD *)(ULONG_PTR)kExitAt);  // v3.58 PV358: OL_PAGES (was LP_MAX - 3)  // v3.64 OL364: LP_MAX (all 22)
    for (lp = LP_N; lp < LP_MAX; ++lp) {  // the tree: a page's parent and the row that opens it (Back lands there)
        const int par = OlParent(lp, g_olMoves);  // v3.69: Wide Screen's parent is Sound with StockMoves=0
        int r;
        if (!g_lpCount[lp] || par < 0) continue;
        if (OlDynOpened(lp)) {  // (no folder row: the row is set at each opening)
            g_lpParent[lp] = par, g_lpParentRow[lp] = -1;
            continue;
        }
        for (r = 0; r < g_lpCount[par] && r < OL_ROWS; ++r)
            if (OlOpensKind(g_olKind[par][r]) && g_olArg[par][r] == lp) {
                g_lpParent[lp] = par, g_lpParentRow[lp] = r;
                break;
            }
        if (g_lpParent[lp] < 0) {  // (cannot happen: the folder row is built from this page)
            LogAnomaly("options", "layout: page %d (%s) has rows but no row of page %d opens it", lp, kOlPage[lp].title, par);
            g_lpCount[lp] = 0, g_lpTable[lp] = NULL;
        }
    }
    OlDyTplSave();  // v3.73 P3 / P4: pages 39 .. 42 as built (every slot, both folders) are the templates OlDyRefill composes from
    PeoTplSave();  // v3.97.0 OPTIONS
    for (lp = 0; lp < LP_MAX; ++lp) {
        if (g_lpCount[lp] > OL_MAX_ROWS) ++over;
        if (g_lpCount[lp]) ++pages;
    }
    g_olOn = 1;
    VlBuilt();  // v3.56 MN356
    SetLogicalPage(0);  // (g_stockView 7 from here on: R0 R4-1)
    {   // shadows.inc: its page is in with its own rows (its changed / preview tests ask)  // v3.55 OL56: + its own rows (the
        int r, own = 0;                                                                     // switch alone is not its page)
        for (r = 0; r < g_lpCount[LP_SHADOWS] && r < OL_ROWS; ++r) own |= g_olOp[LP_SHADOWS][r] == OP_SHD;
        if (own && g_lpParent[LP_SHADOWS] >= 0) g_shMenu = 1;
    }
    Log("options layout: R5 + R6 (OL56), stock moves %s%s: the cycle Display, Controls, Interface, Sound, Effects, Gameplay; %d pages "  // v3.55 OL56
        "(folders: Subtitles, %s, Film Grain, Depth of Field, Shadows, Player, Camera, Room 302, Combat, Enemies, Items, Powers, Randomizer, Steering, Henry's Body, Spirit Key, "  // v3.58 PV358: + Depth of Field  // v3.62 HY362: + Henry's Body  // v3.64 OL364: + Spirit Key
        "Item Types, Enemy Types, Supply Weights and their 13 group pages); "  // v3.65 RZ365A
        "%d rows placed, %d folder rows, %d left out%s%s; %d of %d texts%s",  // (tools\logcheck.py LYL_IN reads this line: its end stays)
        g_olMoves ? "on" : "off", g_olMovesWhy, pages, OlTitle(LP_MENUS, g_olMoves), g_olPlaced, g_olFolders, g_olMissing,
        g_olMissing ? ": " : "", g_olMissed, g_ol4Used, OL4_N, over || g_ol4Full || g_wtLineFull ? " (OVER A LIMIT)" : "");
    Log("options layout: v3.73 dynamic rows: %d rows built over %d slots; page 39 recomposed at each opening (packs %s, presets %s)",
        g_dyRowsBuilt, DY_N, V373_HAVE_PACKS ? "in" : "not in this build", V373_HAVE_PRESETS ? "in" : "not in this build");
    Log("options layout: v3.65 weight rows: %d of %d built (Item Types 34, Enemy Types 21, Supply Weights 34), %d of %d lines; the "
        "hold repeat by the row input, the row draw if that stops", g_wtRowsBuilt, WT_ARG_N, g_wtLineN, V65_LINE_N);  // v3.65 RZ365A
    if (over || g_ol4Full || g_wtLineFull)
        LogAnomaly("options", "layout: %d page(s) over %d rows, %d text(s) over the block, %d weight line(s) over theirs", over, OL_MAX_ROWS,
                   g_ol4Full, g_wtLineFull);  // v3.65 RZ365A: + the weight lines
}

// ---------------------------------------------------------------- the line at every Options opening (ResetPages, verbose)
static void OlOpenLog(void)
{
    static LONG s_q;
    char s[2600];  // v3.65 RZ365A: 1400 -> 2600 (38 pages, ~60 characters each)
    int lp, n = 0;
    if (!g_olOn || !LogQuota(&s_q, 200)) return;
    s[0] = 0;
    for (lp = 0; lp < LP_MAX && n < (int)sizeof s - 80; ++lp) {
        if (!g_lpCount[lp]) continue;
        if (lp < LP_N)
            n += sprintf_s(s + n, sizeof s - n, "%s%d %s %d", n ? ", " : "", lp, kOlPage[lp].title, g_lpCount[lp]);
        else  // v3.55 OL56: the titles of this layout (Pause Menu / Menus)
            n += sprintf_s(s + n, sizeof s - n, ", %d %s > %s %d (from %d row %d)", lp, OlTitle(g_lpParent[lp] >= 0 ? g_lpParent[lp] : 0, g_olMoves),
                           OlTitle(lp, g_olMoves), g_lpCount[lp], g_lpParent[lp], g_lpParentRow[lp]);
    }
    LogV("options layout: open: the cycle %s, %s, %s, %s, %s, %s; pages: %s", kOlPage[0].title, kOlPage[1].title, kOlPage[2].title,
         kOlPage[3].title, kOlPage[4].title, kOlPage[5].title, s);
}
