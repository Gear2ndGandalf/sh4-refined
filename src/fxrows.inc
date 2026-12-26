// fxrows.inc - v3.81 L0: the two enum rows with no origin page, Effects > Environment > Darkness and Effects > Environment > Complex Fog (v3.83 EN: was Setup / Depth of Field > Fog Style)
// ([ScreenEffects] Darkness, FogStyle). L0 owns the ROWS (ini read, step, write, yellow mark, "No" at the exit, texts); the draw is
// the lanes': unit E3's Darkness pass reads FxrDark(), unit F2's complex fog reads FxrFogStyle() (both 0 = the default: Off, Simple).
// Neutral until they do: choosing a value only writes the ini key. Built by layout.inc OlSrcNew (OLS_DARK, OLS_FOGSTYLE); the
// words are the layout data's (ol_words.h OLW_SETUP_DARKNESS_*, OLW_FOG_COMPLEX_FOG_*), pooled by layout.inc's Ol4Add.
// v3.84 PAGE: + three rows of Effects > Environment > Fog (FogWisps, FogGround, FogCutscenes; the Fog page, id 24): their draw is other units' work,
// they read g_fogWisps / g_fogGround / g_fogCutscenes (mirrors of the rows, set at the ini read and at every change; 0 = Off).
// Included before screenfx.inc, so post.inc (E3) and dof.inc (F2) can call the getters.
#define FXR_DARK 0
#define FXR_STYLE 1
#define FXR_WISPS 2
#define FXR_GROUND 3
#define FXR_CUT 4
#define FXR_N 5
enum { FXR_DARK_OFF, FXR_DARK_LOW, FXR_DARK_HIGH, FXR_DARK_PITCH, FXR_DARK_N };  // [ScreenEffects] Darkness
enum { FXR_STYLE_SIMPLE, FXR_STYLE_COMPLEX, FXR_STYLE_N };                       // [ScreenEffects] FogStyle
static const char *const kFxrDarkName[FXR_DARK_N] = { "Off", "Low", "High", "Pitch Black" };
static const char *const kFxrStyleName[FXR_STYLE_N] = { "Simple", "Complex" };
enum { FXR_LH_OFF, FXR_LH_LOW, FXR_LH_HIGH, FXR_LH_N };                          // [ScreenEffects] FogWisps, FogGround: Off / Low / High
enum { FXR_OO_OFF, FXR_OO_ON, FXR_OO_N };                                       // [ScreenEffects] FogCutscenes: Off / On
static const char *const kFxrLhName[FXR_LH_N] = { "Off", "Low", "High" };
static const char *const kFxrOoName[FXR_OO_N] = { "Off", "On" };
static const char *const *const kFxrWords[FXR_N] = { kFxrDarkName, kFxrStyleName, kFxrLhName, kFxrLhName, kFxrOoName };
static const int kFxrCount[FXR_N] = { FXR_DARK_N, FXR_STYLE_N, FXR_LH_N, FXR_LH_N, FXR_OO_N };
static const int kFxrDef[FXR_N] = { 0, 0, FXR_LH_LOW, FXR_LH_LOW, FXR_OO_OFF };  // Wisps and Ground Fog default Low (the user, 2026-12-20); the rest Off
static const char *const kFxrKey[FXR_N] = { "Darkness", "FogStyle", "FogWisps", "FogGround", "FogCutscenes" };
static volatile LONG g_fogWisps = FXR_LH_LOW, g_fogGround = FXR_LH_LOW, g_fogCutscenes = FXR_OO_OFF;  // v3.84 PAGE: for the fog's draw units (Off 0, Low 1, High 2; Cutscenes Off 0, On 1)
static volatile LONG g_fxr[FXR_N] = { 0, 0, FXR_LH_LOW, FXR_LH_LOW, FXR_OO_OFF };
static int Ol4Add(const char *s);  // layout.inc: the layout's text pool
static LONG g_fxrSnap[FXR_N];
static int g_fxrRead;
static DWORD g_fxrIds[FXR_N][FXR_DARK_N], g_fxrLine[FXR_N][FXR_DARK_N], g_fxrRowD[FXR_N];
static int g_fxrIdsMade;
static int FxrParse(int r, const char *s)  // the value by its ini word (case-insensitive); -1 = not a value
{
    int i;
    if (!s) return -1;
    for (i = 0; i < kFxrCount[r]; ++i)
        if (!_stricmp(s, kFxrWords[r][i])) return i;
    return -1;
}
static void FxrMirror(void)  // v3.84 PAGE: the globals the fog's draw code reads
{
    g_fogWisps = g_fxr[FXR_WISPS];
    g_fogGround = g_fxr[FXR_GROUND];
    g_fogCutscenes = g_fxr[FXR_CUT];
}
static void FxrReadIni(void)
{
    int r;
    for (r = 0; r < FXR_N; ++r) {
        char b[32];
        int v;
        IniStr("ScreenEffects", kFxrKey[r], b, sizeof b);
        v = FxrParse(r, b);
        if (v < 0) {
            if (b[0]) Log("fxrows: [ScreenEffects] %s=%s is not a value: %s", kFxrKey[r], b, kFxrWords[r][kFxrDef[r]]);
            v = kFxrDef[r];
        }
        g_fxr[r] = v;
    }
    g_fxrRead = 1;
    FxrMirror();
    Log("fxrows: Darkness %s, Fog Style %s, Wisps %s, Ground Fog %s, In Cutscenes %s", kFxrDarkName[g_fxr[FXR_DARK]], kFxrStyleName[g_fxr[FXR_STYLE]],
        kFxrLhName[g_fxr[FXR_WISPS]], kFxrLhName[g_fxr[FXR_GROUND]], kFxrOoName[g_fxr[FXR_CUT]]);
}
static int FxrGet(int r)
{
    int v;
    if (!g_fxrRead) FxrReadIni();
    v = (int)g_fxr[r];
    return v >= 0 && v < kFxrCount[r] ? v : 0;
}
static int FxrDark(void) { return FxrGet(FXR_DARK); }          // for unit E3: 0 Off, 1 Low, 2 High, 3 Pitch Black
static int FxrFogStyle(void) { return FxrGet(FXR_STYLE); }     // for unit F2: 0 Simple, 1 Complex
static void FxrSet(int r, int v, int save)
{
    if (r < 0 || r >= FXR_N || v < 0 || v >= kFxrCount[r] || v == FxrGet(r)) return;
    InterlockedExchange(&g_fxr[r], v);
    FxrMirror();
    if (save && !g_iniFallback) {
        static volatile LONG s_q;
        if (!WritePrivateProfileStringA("ScreenEffects", kFxrKey[r], kFxrWords[r][v], g_iniPath) && LogQuota(&s_q, 5))
            Log("fxrows: [ScreenEffects] %s=%s could not be written to SH4Refined.ini (error %lu): it applies for this session only",
                kFxrKey[r], kFxrWords[r][v], GetLastError());
    }
    LogV("fxrows: %s %s", kFxrKey[r], kFxrWords[r][v]);
}
static void FxrIdsMake(void)
{
    static const char *const kV[FXR_N][FXR_DARK_N] = {
        { OLW_SETUP_DARKNESS_V_OFF, OLW_SETUP_DARKNESS_V_LOW, OLW_SETUP_DARKNESS_V_HIGH, OLW_SETUP_DARKNESS_V_PITCH_BLACK },
        { OLW_FOG_COMPLEX_FOG_V_OFF, OLW_FOG_COMPLEX_FOG_V_ON },
        { OLW_FOG_WISPS_V_OFF, OLW_FOG_WISPS_V_LOW, OLW_FOG_WISPS_V_HIGH },
        { OLW_FOG_GROUND_FOG_V_OFF, OLW_FOG_GROUND_FOG_V_LOW, OLW_FOG_GROUND_FOG_V_HIGH },
        { OLW_FOG_IN_CUTSCENES_V_OFF, OLW_FOG_IN_CUTSCENES_V_ON } };
    static const char *const kL[FXR_N][FXR_DARK_N] = {
        { OLW_SETUP_DARKNESS_VD_OFF, OLW_SETUP_DARKNESS_VD_LOW, OLW_SETUP_DARKNESS_VD_HIGH, OLW_SETUP_DARKNESS_VD_PITCH_BLACK },
        { OLW_FOG_COMPLEX_FOG_VD_OFF, OLW_FOG_COMPLEX_FOG_VD_ON },
        { OLW_FOG_WISPS_VD_OFF, OLW_FOG_WISPS_VD_LOW, OLW_FOG_WISPS_VD_HIGH },
        { OLW_FOG_GROUND_FOG_VD_OFF, OLW_FOG_GROUND_FOG_VD_LOW, OLW_FOG_GROUND_FOG_VD_HIGH },
        { OLW_FOG_IN_CUTSCENES_VD_OFF, OLW_FOG_IN_CUTSCENES_VD_ON } };
    static const char *const kD[FXR_N] = { OLW_SETUP_DARKNESS_D, OLW_FOG_COMPLEX_FOG_D, OLW_FOG_WISPS_D, OLW_FOG_GROUND_FOG_D, OLW_FOG_IN_CUTSCENES_D };
    int r, v;
    if (g_fxrIdsMade) return;
    for (r = 0; r < FXR_N; ++r) {
        g_fxrRowD[r] = (DWORD)Ol4Add(kD[r]);
        for (v = 0; v < kFxrCount[r]; ++v) {
            g_fxrIds[r][v] = (DWORD)Ol4Add(kV[r][v]);
            g_fxrLine[r][v] = (DWORD)Ol4Add(kL[r][v]);
        }
    }
    g_fxrIdsMade = 1;
}
static int FogOffNow(void);      // dof.inc: Fog is Off (Fog Style is grey then; v3.82 fix MENU-01)
static int FogGreyLine(void);    // dof.inc: the id of "Needs Fog on."
static int FogCustomNow(void);   // v3.89 FB: dof.inc: Fog is Custom: only then these rows' values draw
static int FogCustomLine(void);  // ... the id of "Only with Custom."
// v3.89 FB: why row r is grey (NULL: it is not): Style, Wisps and Ground Fog belong to Custom; In Cutscenes to every fog
static const char *FxrFogWhy(int r)
{
    if (r == FXR_DARK) return NULL;
    if (r == FXR_CUT) return FogOffNow() ? OLW_DOF_FOG_GREY : NULL;
    return FogCustomNow() ? NULL : OLW_DOF_FOG_CUSTOM;
}
static int FxrRowIn(int r)
{
    int v;
    if (FxrFogWhy(r)) return GreyRowBuzz();  // v3.82 fix MENU-01: grey while Fog is Off, like Fog Density / Colour; v3.89 FB: or not Custom
    v = StepValue(FxrGet(r), kFxrCount[r]);
    if (v >= 0) FxrSet(r, v, 1);
    return 0;
}
static int PvvLine(int dof);  // v3.86 PV2 (pvlive.inc): the row's line when the page's picture cannot follow the fog (0: it does)
static int FxrRowDesc(int r)
{
    FxrIdsMake();
    if (FxrFogWhy(r)) return r == FXR_CUT ? FogGreyLine() : FogCustomLine();
    if (r == FXR_STYLE || r == FXR_WISPS || r == FXR_GROUND) { const int n = PvvLine(0); if (n) return n; }  // v3.86 merge
    return (int)g_fxrLine[r][FxrGet(r)];
}  // v3.84 PAGE: all rows but Darkness grey at Fog Off
#define FXR_ROWFN(n) \
    static int __cdecl FxrIn##n(BYTE *c, int k) { (void)c; (void)k; return FxrRowIn(n); } \
    static int __cdecl FxrGet##n(void) { return FxrGet(n); } \
    static int __cdecl FxrDesc##n(void) { return FxrRowDesc(n); }
FXR_ROWFN(0) FXR_ROWFN(1) FXR_ROWFN(2) FXR_ROWFN(3) FXR_ROWFN(4)
// layout.inc OlSrcNew: row r (FXR_DARK / FXR_STYLE) into the page's record r7, label = its text id
static void FxrFillRow(int r, DWORD *r7, int label)
{
    static const void *const kIn[FXR_N] = { FxrIn0, FxrIn1, FxrIn2, FxrIn3, FxrIn4 }, *const kGet[FXR_N] = { FxrGet0, FxrGet1, FxrGet2, FxrGet3, FxrGet4 },
                             *const kDesc[FXR_N] = { FxrDesc0, FxrDesc1, FxrDesc2, FxrDesc3, FxrDesc4 };
    FxrIdsMake();
    FillRow(r7, kIn[r], kGet[r], g_fxrIds[r], kFxrCount[r], label, kDesc[r]);
}
// the Options snapshot / changed / discard paths (as Frame Pacing): the key is written at once, "No" at the exit puts it back
static void FxrSnapshot(void) { int r; if (!g_fxrRead) FxrReadIni(); for (r = 0; r < FXR_N; ++r) g_fxrSnap[r] = g_fxr[r]; }  // ResetPages
static int FxrRowChanged(int r) { return g_snapOn && (unsigned)r < (unsigned)FXR_N && g_fxr[r] != g_fxrSnap[r]; }              // layout.inc OlSrcChanged
static int FxrChanged(void) { int r; for (r = 0; r < FXR_N; ++r) if (FxrRowChanged(r)) return 1; return 0; }                                    // PadChanged
static void FxrDiscard(void) { int r; for (r = 0; r < FXR_N; ++r) if (g_snapOn && g_fxr[r] != g_fxrSnap[r]) FxrSet(r, (int)g_fxrSnap[r], 1); }  // DiscardOwn ("No")
// v3.84 PAGE: dof.inc FogLkGrey: which row a record's Enter function is (-1: none of these)
static int FxrRowOfFn(DWORD fn)
{
    return fn == (DWORD)(ULONG_PTR)FxrIn1 ? 1 : fn == (DWORD)(ULONG_PTR)FxrIn2 ? 2 : fn == (DWORD)(ULONG_PTR)FxrIn3 ? 3 : fn == (DWORD)(ULONG_PTR)FxrIn4 ? 4 : -1;
}
