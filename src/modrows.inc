// ================================================================ v3.68 C: Gameplay > Your Content and Log Detail
// The Options Layout session's v3.68 proposal (staging\options_layout\V365_LAYOUT.md "v3.68 proposal", layout_data.py
// v3.68; the user asked for both): two rows on Gameplay after Blood Colour, before About (Gameplay 11 rows, the maximum).
// Both are value rows with no origin page: layout.inc OlSrcNew builds them from the handlers below (as Map Shortcut).
// - Your Content Off / On* = [Custom] Enabled (custom.inc CuSetEnabled): live. Every custom lookup answers "none" at once
//   (Off), the custom folder is read again at the next frame end (custom Wide Art released and read again from the next
//   layer, the font sheet chosen again); bank textures already made from custom\ stay until the game loads them again, and
//   with no custom texture / Wide Art file at the start, or Your Content Off at the start (v3.68 FIX1 R8), custom textures
//   and own-centre 4:3 pictures wait for a restart (the re-read logs which). So the row keeps its live line (no "Next
//   start." line).
// - Log Detail Normal / Detailed* / Every Step / Deep = [Log] Level 1 .. 4 (logcore.inc LogLevelSet): live, one log line.
//   [Log] Keep stays ini-only.
// Texts: MSG_V66 + 96 .. 127 (v3.66's X-CO 96 .. 111 and X-PK 112 .. 127 reserved, never used: merge366 MERGE_NOTES
// section 4), routed by MsgText. Options' No at the exit puts both back (gameplay.inc GpDiscard -> MrDiscard).
#define MR_ID0 (MSG_V66 + 96)
enum {
    MRM_CU_D0, MRM_CU_D1,                         // Your Content: the Off / On lines
    MRM_LD_V0,                                    // Log Detail: the four value words
    MRM_LD_D0 = MRM_LD_V0 + LOG_ROW_N,            // Log Detail: the four value lines
    MRM_N = MRM_LD_D0 + LOG_ROW_N };
// v3.69 P5: Gameplay > Your Content > Your Cheats (cheats.inc CheSetEnabled): its two lines at MSG_V66 + 122 / 123 (P5's block 122 .. 127),
// 124 / 125 are the titles of the pages Wide Screen / Your Content (layout_sim.h V66_TITLE38; look.inc answers them), 126 the grey reason
// "Needs Your Content on." (look.inc LK65_CHEATS)
#define CH_ID0 (MSG_V66 + 122)
#define CH_GREY_ID (MSG_V66 + 126)
enum { CHM_D0, CHM_D1, CHM_GREY, CHM_N };
static BYTE g_txtCh[CHM_N][64];
static int g_mrSnapCh;
typedef char MrTextsFit[MRM_N <= 32 && MSG_V66 + 128 <= MSG_END ? 1 : -1];
static BYTE g_txtMr[MRM_N][64];
static DWORD g_mrLdIds[LOG_ROW_N];  // Log Detail's value table (layout.inc OlSrcNew)
static int g_mrSnapCu = 1, g_mrSnapLd = LOG_LEVEL_DEFAULT;

static const BYTE *MrText(int id)  // MsgText: MSG_V66 + 96 .. 127
{
    const int i = id - MR_ID0;
    if (id >= CH_ID0 && id < CH_ID0 + CHM_D1 + 1) return g_txtCh[id - CH_ID0];  // v3.69 P5
    if (id == CH_GREY_ID) return g_txtCh[CHM_GREY];  // v3.69: the grey reason's own id (look.inc LkGrey65's fallback)
    return g_txtMr[i >= 0 && i < MRM_N ? i : MRM_CU_D1];
}
static void MrTexts(void)
{
    static const char *const kWord[LOG_ROW_N] = { OLW_GAMEPLAY_LOG_DETAIL_V_NORMAL, OLW_GAMEPLAY_LOG_DETAIL_V_DETAILED,
                                                   OLW_GAMEPLAY_LOG_DETAIL_V_EVERY_STEP, OLW_GAMEPLAY_LOG_DETAIL_V_DEEP };
    static const char *const kLine[LOG_ROW_N] = { OLW_GAMEPLAY_LOG_DETAIL_VD_NORMAL, OLW_GAMEPLAY_LOG_DETAIL_VD_DETAILED,
                                                   OLW_GAMEPLAY_LOG_DETAIL_VD_EVERY_STEP, OLW_GAMEPLAY_LOG_DETAIL_VD_DEEP };
    int v;
    // v3.74 PACKS374: the Your Content / Your Cheats rows are gone (no page holds them); their texts stay empty
    (void)g_txtCh;
    for (v = 0; v < LOG_ROW_N; ++v) {
        Encode(g_txtMr[MRM_LD_V0 + v], sizeof g_txtMr[0], kWord[v]);
        Encode(g_txtMr[MRM_LD_D0 + v], sizeof g_txtMr[0], kLine[v]);
        g_mrLdIds[v] = MR_ID0 + MRM_LD_V0 + v;
    }
}

// ---- Your Content
static int __cdecl CuRowIn(BYTE *cfg, int count)
{
    int v;
    (void)cfg;
    (void)count;
    v = StepValue(g_cuEnabled != 0, 2);
    if (v >= 0) CuSetEnabled(v, "Options");
    return 0;
}
static int __cdecl CuRowGet(void) { return g_cuEnabled != 0; }
static int __cdecl CuRowDesc(void) { return MR_ID0 + (g_cuEnabled ? MRM_CU_D1 : MRM_CU_D0); }

// ---- v3.69 P5: Your Cheats (greyed while Your Content is Off: look.inc LK65_CHEATS thunks the input and the line)
static int __cdecl ChRowIn(BYTE *cfg, int count)
{
    int v;
    (void)cfg;
    (void)count;
    // v3.74 MENU374B: combo-shaped. Enter or a click on the label opens "your own files"' cheats (page 43) when
    // custom\cheats\cheats.ini lists one; else Enter switches the row as before (the arrows / value column always switch it)
    if (g_subScreenOn && FcComboOk() && CpHasCheats("")) return CpOpen(LP_YC_PACK, -1, "");
    v = StepValue(g_cheEnabled != 0, 2);
    if (v >= 0) CheSetEnabled(v, "Options");
    return 0;
}
static int __cdecl ChRowGet(void) { return g_cheEnabled != 0; }
static int __cdecl ChRowDesc(void) { return CH_ID0 + (g_cheEnabled ? CHM_D1 : CHM_D0); }

// ---- Log Detail
static int __cdecl LdRowIn(BYTE *cfg, int count)
{
    int v;
    (void)cfg;
    (void)count;
    v = StepValue(LogRowOfLevel(g_logLevel), LOG_ROW_N);
    if (v >= 0) LogLevelSet(LogLevelOfRow(v), "Options");
    return 0;
}
static int __cdecl LdRowGet(void) { return LogRowOfLevel(g_logLevel); }
static int __cdecl LdRowDesc(void) { return MR_ID0 + MRM_LD_D0 + LogRowOfLevel(g_logLevel); }

// ---- the Options' snapshot / change / No (gameplay.inc GpSnapshot / GpChanged / GpDiscard)
static void MrSnapshot(void)
{
    g_mrSnapCu = g_cuEnabled != 0;
    g_mrSnapCh = g_cheEnabled != 0;  // v3.69 P5
    g_mrSnapLd = g_logLevel;
    PkSnapshot();  // v3.73 P3  // v3.74 PACKS374: the active pack and whether [Content] Pack existed (packrows.inc)
    CpSnapshot();  // v3.74 MENU374B: no cheat switched from a pack page yet (packrows.inc)
}
static int MrCuChanged(void) { return g_snapOn && (g_cuEnabled != 0) != g_mrSnapCu; }  // v3.70.1 P4: the rows' own yellow (layout.inc OlSrcChanged)
static int MrChChanged(void) { return g_snapOn && (g_cheEnabled != 0) != g_mrSnapCh; }
static int MrLdChanged(void) { return g_snapOn && g_logLevel != g_mrSnapLd; }
static int MrChanged(void) { return g_snapOn && (g_logLevel != g_mrSnapLd || PkChanged() || CpChanged()); }  // v3.74 PACKS374: Your Content / Your Cheats are gone (A5: their keys are ignored)  // v3.74 MENU374B: + the cheats switched on a pack page  // v3.69 P5: + Your Cheats  // v3.73 P3: + the pack rows (CONTRACT 2.1 step 5)
static void MrDiscard(void)
{
    if (!g_snapOn) return;
    PkDiscard();  // v3.74 PACKS374: the pack of the Options' open again, with its settings (packrows.inc)
    CpDiscard();  // v3.74 MENU374B: each cheat switched on a pack page: its on= line back (packrows.inc)
    // v3.74 PACKS374: no CuSetEnabled / CheSetEnabled here: [Custom] Enabled / Cheats are left in the ini untouched (A5)
    LogLevelSet(g_mrSnapLd, "Options: No at the exit");
}

static void MrInstall(void)  // Init (DllMain), before the Options tables are built
{
    MrTexts();
    LogV("options: Gameplay > Custom Content (the pack in use: %s) and Log Detail ([Log] Level %d): live rows, texts MSG_V66 + 96 .. %d",
         g_cuActive[0] ? g_cuActive : "none", g_logLevel, 96 + MRM_N - 1);
}
