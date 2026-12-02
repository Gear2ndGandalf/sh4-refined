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
typedef char MrTextsFit[MRM_N <= 32 && MSG_V66 + 128 <= MSG_END ? 1 : -1];
static BYTE g_txtMr[MRM_N][64];
static DWORD g_mrLdIds[LOG_ROW_N];  // Log Detail's value table (layout.inc OlSrcNew)
static int g_mrSnapCu = 1, g_mrSnapLd = LOG_LEVEL_DEFAULT;

static const BYTE *MrText(int id)  // MsgText: MSG_V66 + 96 .. 127
{
    const int i = id - MR_ID0;
    return g_txtMr[i >= 0 && i < MRM_N ? i : MRM_CU_D1];
}
static void MrTexts(void)
{
    static const char *const kWord[LOG_ROW_N] = { OLW_GAMEPLAY_LOG_DETAIL_V_NORMAL, OLW_GAMEPLAY_LOG_DETAIL_V_DETAILED,
                                                   OLW_GAMEPLAY_LOG_DETAIL_V_EVERY_STEP, OLW_GAMEPLAY_LOG_DETAIL_V_DEEP };
    static const char *const kLine[LOG_ROW_N] = { OLW_GAMEPLAY_LOG_DETAIL_VD_NORMAL, OLW_GAMEPLAY_LOG_DETAIL_VD_DETAILED,
                                                   OLW_GAMEPLAY_LOG_DETAIL_VD_EVERY_STEP, OLW_GAMEPLAY_LOG_DETAIL_VD_DEEP };
    int v;
    Encode(g_txtMr[MRM_CU_D0], sizeof g_txtMr[0], OLW_GAMEPLAY_YOUR_CONTENT_VD_OFF);
    Encode(g_txtMr[MRM_CU_D1], sizeof g_txtMr[0], OLW_GAMEPLAY_YOUR_CONTENT_VD_ON);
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
    g_mrSnapLd = g_logLevel;
}
static int MrChanged(void) { return g_snapOn && ((g_cuEnabled != 0) != g_mrSnapCu || g_logLevel != g_mrSnapLd); }
static void MrDiscard(void)
{
    if (!g_snapOn) return;
    CuSetEnabled(g_mrSnapCu, "Options: No at the exit");
    LogLevelSet(g_mrSnapLd, "Options: No at the exit");
}

static void MrInstall(void)  // Init (DllMain), before the Options tables are built
{
    MrTexts();
    LogV("options: Gameplay > Your Content ([Custom] Enabled %d) and Log Detail ([Log] Level %d): live rows, texts MSG_V66 + 96 .. %d",
         g_cuEnabled != 0, g_logLevel, 96 + MRM_N - 1);
}
