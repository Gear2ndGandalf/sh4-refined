// fxrows.inc - v3.81 L0: the two enum rows with no origin page, Effects > Environment > Darkness and Effects > Environment > Complex Fog (v3.83 EN: was Setup / Depth of Field > Fog Style)
// ([ScreenEffects] Darkness, FogStyle). L0 owns the ROWS (ini read, step, write, yellow mark, "No" at the exit, texts); the draw is
// the lanes': unit E3's Darkness pass reads FxrDark(), unit F2's complex fog reads FxrFogStyle() (both 0 = the default: Off, Simple).
// Neutral until they do: choosing a value only writes the ini key. Built by layout.inc OlSrcNew (OLS_DARK, OLS_FOGSTYLE); the
// words are the layout data's (ol_words.h OLW_SETUP_DARKNESS_*, OLW_SETUP_COMPLEX_FOG_*), pooled by layout.inc's Ol4Add.
// Included before screenfx.inc, so post.inc (E3) and dof.inc (F2) can call the getters.
#define FXR_DARK 0
#define FXR_STYLE 1
#define FXR_N 2
enum { FXR_DARK_OFF, FXR_DARK_LOW, FXR_DARK_HIGH, FXR_DARK_PITCH, FXR_DARK_N };  // [ScreenEffects] Darkness
enum { FXR_STYLE_SIMPLE, FXR_STYLE_COMPLEX, FXR_STYLE_N };                       // [ScreenEffects] FogStyle
static const char *const kFxrDarkName[FXR_DARK_N] = { "Off", "Low", "High", "Pitch Black" };
static const char *const kFxrStyleName[FXR_STYLE_N] = { "Simple", "Complex" };
static const char *const *const kFxrWords[FXR_N] = { kFxrDarkName, kFxrStyleName };
static const int kFxrCount[FXR_N] = { FXR_DARK_N, FXR_STYLE_N };
static const char *const kFxrKey[FXR_N] = { "Darkness", "FogStyle" };
static int Ol4Add(const char *s);  // layout.inc: the layout's text pool
static volatile LONG g_fxr[FXR_N];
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
static void FxrReadIni(void)
{
    int r;
    for (r = 0; r < FXR_N; ++r) {
        char b[32];
        int v;
        IniStr("ScreenEffects", kFxrKey[r], b, sizeof b);
        v = FxrParse(r, b);
        if (v < 0) {
            if (b[0]) Log("fxrows: [ScreenEffects] %s=%s is not a value: %s", kFxrKey[r], b, kFxrWords[r][0]);
            v = 0;
        }
        g_fxr[r] = v;
    }
    g_fxrRead = 1;
    Log("fxrows: Darkness %s, Fog Style %s", kFxrDarkName[g_fxr[FXR_DARK]], kFxrStyleName[g_fxr[FXR_STYLE]]);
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
        { OLW_SETUP_COMPLEX_FOG_V_OFF, OLW_SETUP_COMPLEX_FOG_V_ON } };
    static const char *const kL[FXR_N][FXR_DARK_N] = {
        { OLW_SETUP_DARKNESS_VD_OFF, OLW_SETUP_DARKNESS_VD_LOW, OLW_SETUP_DARKNESS_VD_HIGH, OLW_SETUP_DARKNESS_VD_PITCH_BLACK },
        { OLW_SETUP_COMPLEX_FOG_VD_OFF, OLW_SETUP_COMPLEX_FOG_VD_ON } };
    static const char *const kD[FXR_N] = { OLW_SETUP_DARKNESS_D, OLW_SETUP_COMPLEX_FOG_D };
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
static int FxrRowIn(int r)
{
    int v;
    if (r == FXR_STYLE && FogOffNow()) return GreyRowBuzz();  // v3.82 fix MENU-01: grey while Fog is Off, like Fog Density / Colour / Scatter
    v = StepValue(FxrGet(r), kFxrCount[r]);
    if (v >= 0) FxrSet(r, v, 1);
    return 0;
}
static int FxrRowDesc(int r) { FxrIdsMake(); if (r == FXR_STYLE && FogOffNow()) return FogGreyLine(); return (int)g_fxrLine[r][FxrGet(r)]; }
#define FXR_ROWFN(n) \
    static int __cdecl FxrIn##n(BYTE *c, int k) { (void)c; (void)k; return FxrRowIn(n); } \
    static int __cdecl FxrGet##n(void) { return FxrGet(n); } \
    static int __cdecl FxrDesc##n(void) { return FxrRowDesc(n); }
FXR_ROWFN(0) FXR_ROWFN(1)
// layout.inc OlSrcNew: row r (FXR_DARK / FXR_STYLE) into the page's record r7, label = its text id
static void FxrFillRow(int r, DWORD *r7, int label)
{
    static const void *const kIn[FXR_N] = { FxrIn0, FxrIn1 }, *const kGet[FXR_N] = { FxrGet0, FxrGet1 }, *const kDesc[FXR_N] = { FxrDesc0, FxrDesc1 };
    FxrIdsMake();
    FillRow(r7, kIn[r], kGet[r], g_fxrIds[r], kFxrCount[r], label, kDesc[r]);
}
// the Options snapshot / changed / discard paths (as Frame Pacing): the key is written at once, "No" at the exit puts it back
static void FxrSnapshot(void) { int r; if (!g_fxrRead) FxrReadIni(); for (r = 0; r < FXR_N; ++r) g_fxrSnap[r] = g_fxr[r]; }  // ResetPages
static int FxrRowChanged(int r) { return g_snapOn && (unsigned)r < (unsigned)FXR_N && g_fxr[r] != g_fxrSnap[r]; }              // layout.inc OlSrcChanged
static int FxrChanged(void) { return FxrRowChanged(FXR_DARK) || FxrRowChanged(FXR_STYLE); }                                    // PadChanged
static void FxrDiscard(void) { int r; for (r = 0; r < FXR_N; ++r) if (g_snapOn && g_fxr[r] != g_fxrSnap[r]) FxrSet(r, (int)g_fxrSnap[r], 1); }  // DiscardOwn ("No")
