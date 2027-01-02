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
#define FXR_LANT 5      // v3.91 LANT: Lantern (lantern.inc)
#define FXR_LENS 6      // v3.93 LENS: Effects > Film Grain > Lens Effect, Lens Strength (lens.inc)
#define FXR_LENSSTR 7
#define FXR_FOCUS 8    // v3.100.0 FOCUS: Effects > Depth of Field > Focus Radius (dof.inc reads it each frame)
#define FXR_LPASS 9    // v3.112.0 LSH: Effects > Environment > Lantern Shadows ([ScreenEffects] LanternPass=0|1; lantern_pass.inc)
#define FXR_LRANGE 10   // v4.7.0 BARS: Lantern Range, Lantern Brightness ([ScreenEffects] LanternRange in metres, LanternBright in percent; lantern.inc)
#define FXR_LBRIGHT 11
#define FXR_N 12
#define FXR_VMAX 36     // the most values of a row
#include "dof_sim.h"     // v3.100.0 FOCUS: the row's words are the radius presets' names (kDofRadPresetName)
static const char *DofRadRowWhy(void);  // v3.100.0 FOCUS: dof.inc: why the row is grey (NULL: it is not)
#include "dark_sim.h"      // v3.91 DROW: the row's words are the true Darkness' steps (DS_*)
#define FXR_DARK_N DS_N    // v3.91 DROW: [ScreenEffects] DarkLevel (the key Darkness of v3.90 and earlier is read once)
static int DrkIniLevel(int *old);   // v3.91 DROW: dark.inc: the step the ini holds (without DarkLevel: the old row's)
static void DrkRowSet(int v);       // ... the row changed: the drawing follows
static const char *DrkRowWhy(void);  // ... why the row is grey (NULL: it is not)
#include "lantern_sim.h"   // v3.91 LANT: the Lantern row's words (LAN_*)
static void LanRowSet(void);        // v3.91 LANT: lantern.inc: the Lantern, the Lantern Shadows or the Darkness row changed
static int g_lanFault, g_lpaOff;    // v3.112.0 LSH: lantern.inc, lantern_pass.inc: off for this session (the same; tentative)
#include "lens_sim.h"      // v3.93 LENS: the rows' words (LENS_*, LENSS_*)
static void LensRowSet(void);       // v3.93 LENS: lens.inc: one of the two rows changed
static int g_fxOn;                  // screenfx.inc (the same; tentative)
enum { FXR_STYLE_SIMPLE, FXR_STYLE_COMPLEX, FXR_STYLE_N };                       // [ScreenEffects] FogStyle
static const char *const kFxrStyleName[FXR_STYLE_N] = { "Simple", "Complex" };
enum { FXR_LH_OFF, FXR_LH_LOW, FXR_LH_HIGH, FXR_LH_N };                          // [ScreenEffects] FogWisps, FogGround: Off / Low / High
enum { FXR_OO_OFF, FXR_OO_ON, FXR_OO_N };                                       // [ScreenEffects] FogCutscenes: Off / On
static const char *const kFxrLhName[FXR_LH_N] = { "Off", "Low", "High" };
static const char *const kFxrOoName[FXR_OO_N] = { "Off", "On" };
static const char *const kFxr01Name[FXR_OO_N] = { "0", "1" };                    // v3.112.0 LSH: [ScreenEffects] LanternPass (the hidden key of v3.91.3 keeps its values)
static const char *const kFxrMetre[LAN_RANGE_N] = { "2", "2.5", "3", "3.5", "4", "4.5", "5", "5.5", "6", "6.5", "7", "7.5", "8", "8.5", "9", "9.5", "10", "10.5", "11", "11.5", "12" };
static const char *const kFxrPercent[LAN_BRIGHT_N] = { "25", "30", "35", "40", "45", "50", "55", "60", "65", "70", "75", "80", "85", "90", "95", "100", "105", "110", "115", "120",
                                                       "125", "130", "135", "140", "145", "150", "155", "160", "165", "170", "175", "180", "185", "190", "195", "200" };
static const char *const *const kFxrWords[FXR_N] = { kDsName, kFxrStyleName, kFxrLhName, kFxrLhName, kFxrOoName, kLanName, kLensName, kLensStrName, kDofRadPresetName, kFxr01Name, kFxrMetre, kFxrPercent };
static const int kFxrCount[FXR_N] = { FXR_DARK_N, FXR_STYLE_N, FXR_LH_N, FXR_LH_N, FXR_OO_N, LAN_N, LENS_N, LENSS_N, DOFRP_N, FXR_OO_N, LAN_RANGE_N, LAN_BRIGHT_N };
static const int kFxrDef[FXR_N] = { 0, 0, FXR_LH_LOW, FXR_LH_LOW, FXR_OO_OFF, LAN_OFF, LENS_OFF, LENSS_NORMAL, DOFRP_NORMAL, FXR_OO_OFF, LAN_RANGE_SHORT, LAN_BRIGHT_DEF };  // Wisps and Ground Fog default Low (the user, 2026-12-20); the rest Off
static const char *const kFxrKey[FXR_N] = { "DarkLevel", "FogStyle", "FogWisps", "FogGround", "FogCutscenes", "Lantern", "LensEffect", "LensStrength", "FocusRadius", "LanternPass", "LanternRange", "LanternBright" };
static volatile LONG g_fogWisps = FXR_LH_LOW, g_fogGround = FXR_LH_LOW, g_fogCutscenes = FXR_OO_OFF;  // v3.84 PAGE: for the fog's draw units (Off 0, Low 1, High 2; Cutscenes Off 0, On 1)
static volatile LONG g_fxr[FXR_N] = { 0, 0, FXR_LH_LOW, FXR_LH_LOW, FXR_OO_OFF, LAN_OFF, LENS_OFF, LENSS_NORMAL, DOFRP_NORMAL, FXR_OO_OFF, LAN_RANGE_SHORT, LAN_BRIGHT_DEF };
static int Ol4Add(const char *s);  // layout.inc: the layout's text pool
static LONG g_fxrSnap[FXR_N];
static int g_fxrRead;
static DWORD g_fxrIds[FXR_N][FXR_VMAX], g_fxrLine[FXR_N][FXR_VMAX];
static int g_fxrIdsMade;
static int FxrParse(int r, const char *s)  // the value by its ini word (case-insensitive); -1 = not a value
{
    int i;
    if (!s) return -1;
    if (r == FXR_DARK) return DsParse(s);  // v4.7.0 BARS
    if (r == FXR_LRANGE || r == FXR_LBRIGHT) {  // v4.7.0 BARS: any number, at the nearest step
        char *end;
        const double v = strtod(s, &end);
        if (end == s || !(v > -1.0e6 && v < 1.0e6)) return -1;
        for (; *end == ' ' || *end == '\t'; ++end) { }
        if (*end == (r == FXR_LRANGE ? 'm' : '%')) ++end;  // its own unit may stand there; anything else is no value
        for (; *end == ' ' || *end == '\t'; ++end) { }
        if (*end) return -1;
        return r == FXR_LRANGE ? LanRangeAt((float)v) : LanBrightAt((float)v);
    }
    if (r == FXR_LANT && (!_stricmp(s, "Short") || !_stricmp(s, "Long"))) return LAN_ON;  // v4.7.0 BARS: the words of v3.91 .. v4.6 (their range: FxrLanRead)
    if (r == FXR_LPASS && s[0] >= '0' && s[0] <= '9') return atoi(s) != 0;  // v3.112.0 LSH: any number, as the hidden key was read
    for (i = 0; i < kFxrCount[r]; ++i)
        if (!_stricmp(s, kFxrWords[r][i])) return i;
    if (r == FXR_LENSSTR && !_stricmp(s, LENS_STR_WAS)) return LENSS_NORMAL;  // v3.93.1 NAMES
    return -1;
}
static void FxrMirror(void)  // v3.84 PAGE: the globals the fog's draw code reads
{
    g_fogWisps = g_fxr[FXR_WISPS];
    g_fogGround = g_fxr[FXR_GROUND];
    g_fogCutscenes = g_fxr[FXR_CUT];
}
// v3.91 DROW: the Darkness row at the start. Without DarkLevel the old row's choice is taken over once, at its matching step, and written as
// DarkLevel; the old key stays as it is, so an older version still finds its own
static int FxrDarkRead(void)
{
    char b[8];
    int old = 0;
    const int v = DrkIniLevel(&old);
    GetPrivateProfileStringA("ScreenEffects", "DarkLevel", "", b, sizeof b, g_iniPath);
    if (!b[0] && !g_iniFallback && !WritePrivateProfileStringA("ScreenEffects", "DarkLevel", kDsName[v], g_iniPath))
        Log("fxrows: [ScreenEffects] DarkLevel=%s could not be written to SH4Refined.ini (error %lu): tried again at the next start",
            kDsName[v], GetLastError());
    if (old && v) Log("fxrows: the Darkness row of v3.90 and earlier becomes the new Darkness at %s; [ScreenEffects] Darkness stays in the ini", kDsName[v]);
    return v;
}
// v3.93 LENS: Rain was a Grain Type up to v3.91.3. An ini that still says NoiseType=Rain is read once as NoiseType=Fine and LensEffect=Rain,
// LensStrength from its NoiseStrength; keys of the new rows that stand there already win. Called before either key is read (screenfx.inc,
// FxrReadIni). *kind / *str: what this start uses, also when the ini cannot be written; -1 = the ini's own
static int g_lensOldKind = -1, g_lensOldStr = -1;
static void LensOldIni(void)
{
    char t[32], e[32], s[32], n[32];
    if (g_iniFallback) return;
    GetPrivateProfileStringA("ScreenEffects", "NoiseType", "", t, sizeof t, g_iniPath);
    if (_stricmp(t, "Rain")) return;
    GetPrivateProfileStringA("ScreenEffects", "LensEffect", "", e, sizeof e, g_iniPath);
    GetPrivateProfileStringA("ScreenEffects", "LensStrength", "", s, sizeof s, g_iniPath);
    GetPrivateProfileStringA("ScreenEffects", "NoiseStrength", "", n, sizeof n, g_iniPath);
    if (!e[0]) {
        g_lensOldKind = LENS_RAIN;
        if (!s[0]) {  // (the strength first, NoiseType last: a start that is cut off in between is finished by the next one; review 393-3)
            g_lensOldStr = LensStrFromNoise(n);
            WritePrivateProfileStringA("ScreenEffects", "LensStrength", kLensStrName[g_lensOldStr], g_iniPath);
        }
        WritePrivateProfileStringA("ScreenEffects", "LensEffect", kLensName[LENS_RAIN], g_iniPath);
    }
    if (!WritePrivateProfileStringA("ScreenEffects", "NoiseType", "Fine", g_iniPath))
        Log("lens: the settings of the old Grain Type Rain could not be written to SH4Refined.ini (error %lu): tried again at the next start", GetLastError());
    Log("lens: [ScreenEffects] NoiseType=Rain is now Fine%s%s", e[0] ? "; LensEffect was there already: " : " and LensEffect=Rain, LensStrength=",
        e[0] ? e : g_lensOldStr >= 0 ? kLensStrName[g_lensOldStr] : s);
}
// v4.7.0 BARS: the two bars of the Lantern. A key that is not there is not written (only the row writes it): the range is then the one of the old
// word in [ScreenEffects] Lantern, Long 7 metres, else 4; the brightness 100 %
static int FxrLanRead(int r)
{
    char b[32];
    int v;
    GetPrivateProfileStringA("ScreenEffects", kFxrKey[r], "", b, sizeof b, g_iniPath);
    v = FxrParse(r, b);
    if (v >= 0) return v;
    if (b[0]) Log("fxrows: [ScreenEffects] %s=%s is not a value: as if it were not there", kFxrKey[r], b);
    if (r == FXR_LRANGE) {
        GetPrivateProfileStringA("ScreenEffects", "Lantern", "", b, sizeof b, g_iniPath);
        if (!_stricmp(b, "Long")) return LAN_RANGE_LONG;
    }
    return kFxrDef[r];
}
static void FxrReadIni(void)
{
    int r;
    LensOldIni();  // v3.93 LENS
    for (r = 0; r < FXR_N; ++r) {
        char b[32];
        int v;
        if (r == FXR_DARK) { g_fxr[r] = FxrDarkRead(); continue; }  // v3.91 DROW
        if (r == FXR_LRANGE || r == FXR_LBRIGHT) { g_fxr[r] = FxrLanRead(r); continue; }  // v4.7.0 BARS
        IniStr("ScreenEffects", kFxrKey[r], b, sizeof b);
        v = FxrParse(r, b);
        if (v < 0) {
            if (b[0]) Log("fxrows: [ScreenEffects] %s=%s is not a value: %s", kFxrKey[r], b, kFxrWords[r][kFxrDef[r]]);
            v = kFxrDef[r];
        }
        if (r == FXR_LENSSTR && !g_iniFallback && !_stricmp(b, LENS_STR_WAS))  // v3.93.1 NAMES: the ini says today's word from now on
            WritePrivateProfileStringA("ScreenEffects", kFxrKey[r], kFxrWords[r][v], g_iniPath);
        if (r == FXR_LENS && g_lensOldKind >= 0) v = g_lensOldKind;  // v3.93 LENS
        if (r == FXR_LENSSTR && g_lensOldStr >= 0) v = g_lensOldStr;
        g_fxr[r] = v;
    }
    g_fxrRead = 1;
    FxrMirror();
    Log("fxrows: Darkness %s, Fog Style %s, Wisps %s, Ground Fog %s, In Cutscenes %s", kDsName[g_fxr[FXR_DARK]], kFxrStyleName[g_fxr[FXR_STYLE]],
        kFxrLhName[g_fxr[FXR_WISPS]], kFxrLhName[g_fxr[FXR_GROUND]], kFxrOoName[g_fxr[FXR_CUT]]);
}
static int FxrGet(int r)
{
    int v;
    if (!g_fxrRead) FxrReadIni();
    v = (int)g_fxr[r];
    return v >= 0 && v < kFxrCount[r] ? v : 0;
}
static int FxrDark(void) { return FxrGet(FXR_DARK); }          // v3.91 DROW: DS_* (v4.7.0 BARS: 0 .. 20, steps of 5 %)
// v4.7.0 BARS: the three rows that are bars, and what they show: percent, metres, percent
static int FxrBar(int r) { return r == FXR_DARK || r == FXR_LRANGE || r == FXR_LBRIGHT; }
static float FxrBarShown(int r, int v) { return r == FXR_DARK ? (float)(DS_PCT * v) : r == FXR_LRANGE ? LanMetres(v) : (float)LanPercent(v); }
static int FxrBarAt(int r, float x)  // the nearest step
{
    if (r == FXR_DARK) return x >= 100.0f ? DS_PITCH : x > 0.0f ? (int)(x / DS_PCT + 0.5f) : 0;
    return r == FXR_LRANGE ? LanRangeAt(x) : LanBrightAt(x);
}
static void FxrBarNum(int r, char *out, size_t n)
{
    if (r == FXR_LRANGE) sprintf_s(out, n, "%s m", kFxrMetre[FxrGet(r)]);
    else sprintf_s(out, n, "%d %%", (int)FxrBarShown(r, FxrGet(r)));
}
static void FxrDarkShow(int v)  // v3.91 DROW: the ini was edited outside the game: the row and its snapshot follow (dark.inc DrkReadIni)
{
    if (g_fxrRead && v >= 0 && v < FXR_DARK_N && v != g_fxr[FXR_DARK]) g_fxrSnap[FXR_DARK] = v, InterlockedExchange(&g_fxr[FXR_DARK], v);
}
static void FxrLanternShow(void)  // v3.91 LANT: the same for the Lantern row and Lantern Shadows (v3.112.0) (lantern.inc LanReadIni)
{
    static const int kR[] = { FXR_LANT, FXR_LPASS, FXR_LRANGE, FXR_LBRIGHT };  // v4.7.0 BARS: + the two bars
    char b[32];
    int i, v;
    if (!g_fxrRead) return;
    for (i = 0; i < 4; ++i) {
        const int r = kR[i];
        if (i < 2) IniStr("ScreenEffects", kFxrKey[r], b, sizeof b);
        v = i < 2 ? FxrParse(r, b) : FxrLanRead(r);
        if (v < 0) v = kFxrDef[r];
        if (v != g_fxr[r]) g_fxrSnap[r] = v, InterlockedExchange(&g_fxr[r], v);
    }
}
static int FxrFogStyle(void) { return FxrGet(FXR_STYLE); }     // for unit F2: 0 Simple, 1 Complex
static void FxrSet(int r, int v, int save)
{
    if (r < 0 || r >= FXR_N || v < 0 || v >= kFxrCount[r] || v == FxrGet(r)) return;
    InterlockedExchange(&g_fxr[r], v);
    FxrMirror();
    if (save && !g_iniFallback) {
        static volatile LONG s_q;
        if (r == FXR_LANT) {  // v4.7.0 BARS: the old word goes (Long): its range must not go with it
            char b[32];
            GetPrivateProfileStringA("ScreenEffects", kFxrKey[FXR_LRANGE], "", b, sizeof b, g_iniPath);
            if (!b[0] && FxrGet(FXR_LRANGE) != kFxrDef[FXR_LRANGE])
                WritePrivateProfileStringA("ScreenEffects", kFxrKey[FXR_LRANGE], kFxrWords[FXR_LRANGE][FxrGet(FXR_LRANGE)], g_iniPath);
        }
        if (!WritePrivateProfileStringA("ScreenEffects", kFxrKey[r], kFxrWords[r][v], g_iniPath) && LogQuota(&s_q, 5))
            Log("fxrows: [ScreenEffects] %s=%s could not be written to SH4Refined.ini (error %lu): it applies for this session only",
                kFxrKey[r], kFxrWords[r][v], GetLastError());
    }
    if (r == FXR_DARK) DrkRowSet(v);  // v3.91 DROW: live
    if (r == FXR_LANT || r == FXR_DARK || r == FXR_LPASS || r == FXR_LRANGE || r == FXR_LBRIGHT) LanRowSet();  // v3.91 LANT: live
    if (r == FXR_LENS || r == FXR_LENSSTR) LensRowSet();  // v3.93 LENS
    LogV("fxrows: %s %s", kFxrKey[r], kFxrWords[r][v]);
}
// v4.7.0 BARS: a bar's own two texts, made when asked for: MSG_BAR0 + k its number (beside the bar, or in its place without the bars' stub), + 3 + k its line,
// which begins with the number as every value's line does
static int FxrBarK(int r) { return r == FXR_DARK ? 0 : r == FXR_LRANGE ? 1 : 2; }
static const char *FxrBarLine(int r)
{
    const int v = FxrGet(r);
    if (r == FXR_LRANGE) return OLW_BAR_LANTERN_RANGE;
    if (r == FXR_LBRIGHT) return LanPercent(v) > 110 ? OLW_BAR_LANTERN_FAR : OLW_BAR_LANTERN_BRIGHT;  // (from 115 % on LanBrighter lets it go further)
    return v == DS_OFF ? OLW_BAR_DARK_OFF : v == DS_PITCH ? OLW_BAR_DARK_PITCH : v < DS_MEDIUM - 1 ? OLW_BAR_DARK_LOW : v < DS_HIGH - 1 ? OLW_BAR_DARK_MEDIUM :
           v < DS_ULTRA - 1 ? OLW_BAR_DARK_HIGH : OLW_BAR_DARK_ULTRA;
}
static const BYTE *FxrBarText(int k)  // MsgText: MSG_BAR0 + k
{
    static const int kR[3] = { FXR_DARK, FXR_LRANGE, FXR_LBRIGHT };
    static BYTE s_t[6][96];
    char num[16], t[160];
    const int r = kR[(unsigned)k % 3];
    k = (unsigned)k < 6 ? k : 0;
    FxrBarNum(r, num, sizeof num);
    if (k >= 3) _snprintf_s(t, sizeof t, _TRUNCATE, "%s: %s", num, WdWord(FxrBarLine(r)));  // (the line in the menu's language)
    Encode(s_t[k], sizeof s_t[0], k >= 3 ? t : num);
    return s_t[k];
}
static void FxrIdsMake(void)  // v3.91 PITCH: the rows' general lines are not pooled any more (nothing read them: a value line always shows; the pool is short)
{
    static const char *const kV[FXR_N][FXR_VMAX] = {
        { NULL },  // v4.7.0 BARS: a bar: FxrBarText
        { OLW_FOG_COMPLEX_FOG_V_OFF, OLW_FOG_COMPLEX_FOG_V_ON },
        { OLW_FOG_WISPS_V_OFF, OLW_FOG_WISPS_V_LOW, OLW_FOG_WISPS_V_HIGH },
        { OLW_FOG_GROUND_FOG_V_OFF, OLW_FOG_GROUND_FOG_V_LOW, OLW_FOG_GROUND_FOG_V_HIGH },
        { OLW_FOG_IN_CUTSCENES_V_OFF, OLW_FOG_IN_CUTSCENES_V_ON },
        { OLW_SETUP_LANTERN_V_OFF, OLW_SETUP_LANTERN_V_ON },
        { OLW_GRAIN_LENS_EFFECT_V_OFF, OLW_GRAIN_LENS_EFFECT_V_RAIN, OLW_GRAIN_LENS_EFFECT_V_FROST, OLW_GRAIN_LENS_EFFECT_V_BREATH, OLW_GRAIN_LENS_EFFECT_V_CRACKS },  // v3.93 LENS
        { OLW_GRAIN_LENS_STRENGTH_V_LOW, OLW_GRAIN_LENS_STRENGTH_V_MEDIUM, OLW_GRAIN_LENS_STRENGTH_V_HIGH },
        { OLW_DOF_FOCUS_RADIUS_V_NARROW, OLW_DOF_FOCUS_RADIUS_V_NORMAL, OLW_DOF_FOCUS_RADIUS_V_WIDE },
        { OLW_SETUP_LANTERN_SHADOWS_V_OFF, OLW_SETUP_LANTERN_SHADOWS_V_ON } };  // v3.91 LANT  // v3.100.0 FOCUS
    static const char *const kL[FXR_N][FXR_VMAX] = {
        { NULL },
        { OLW_FOG_COMPLEX_FOG_VD_OFF, OLW_FOG_COMPLEX_FOG_VD_ON },
        { OLW_FOG_WISPS_VD_OFF, OLW_FOG_WISPS_VD_LOW, OLW_FOG_WISPS_VD_HIGH },
        { OLW_FOG_GROUND_FOG_VD_OFF, OLW_FOG_GROUND_FOG_VD_LOW, OLW_FOG_GROUND_FOG_VD_HIGH },
        { OLW_FOG_IN_CUTSCENES_VD_OFF, OLW_FOG_IN_CUTSCENES_VD_ON },
        { OLW_SETUP_LANTERN_VD_OFF, OLW_SETUP_LANTERN_VD_ON },
        { OLW_GRAIN_LENS_EFFECT_VD_OFF, OLW_GRAIN_LENS_EFFECT_VD_RAIN, OLW_GRAIN_LENS_EFFECT_VD_FROST, OLW_GRAIN_LENS_EFFECT_VD_BREATH, OLW_GRAIN_LENS_EFFECT_VD_CRACKS },  // v3.93 LENS
        { OLW_GRAIN_LENS_STRENGTH_VD_LOW, OLW_GRAIN_LENS_STRENGTH_VD_MEDIUM, OLW_GRAIN_LENS_STRENGTH_VD_HIGH },
        { OLW_DOF_FOCUS_RADIUS_VD_NARROW, OLW_DOF_FOCUS_RADIUS_VD_NORMAL, OLW_DOF_FOCUS_RADIUS_VD_WIDE },
        { OLW_SETUP_LANTERN_SHADOWS_VD_OFF, OLW_SETUP_LANTERN_SHADOWS_VD_ON } };  // v3.91 LANT  // v3.100.0 FOCUS
    int r, v;
    if (g_fxrIdsMade) return;
    for (r = 0; r < FXR_N; ++r) {
        for (v = 0; v < kFxrCount[r]; ++v) {
            if (FxrBar(r)) { g_fxrIds[r][v] = MSG_BAR0 + FxrBarK(r), g_fxrLine[r][v] = MSG_BAR0 + 3 + FxrBarK(r); continue; }  // v4.7.0 BARS: one id each: the value now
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
    if (r == FXR_DARK) return DrkRowWhy();  // v3.91 DROW: PostEffects=0, or off for this session
    if (r == FXR_LANT) return DrkRowWhy() ? DrkRowWhy() : FxrDark() == DS_OFF ? OLW_DARK_FIRST : NULL;  // v3.91 LANT
    if (r == FXR_LRANGE || r == FXR_LBRIGHT)  // v4.7.0 BARS
        return DrkRowWhy() ? DrkRowWhy() : g_lanFault ? OLW_OFF_SESSION : FxrDark() == DS_OFF ? OLW_DARK_FIRST : FxrGet(FXR_LANT) == LAN_OFF ? OLW_LANTERN_FIRST : NULL;
    if (r == FXR_LPASS)  // v3.112.0 LSH: the pass or the lantern gave up for this session (its line is in the log); then as the Lantern row; then the lantern itself
        return DrkRowWhy() ? DrkRowWhy() : g_lpaOff || g_lanFault ? OLW_OFF_SESSION : FxrDark() == DS_OFF ? OLW_DARK_FIRST : FxrGet(FXR_LANT) == LAN_OFF ? OLW_LANTERN_FIRST : NULL;
    if (r == FXR_LENS || r == FXR_LENSSTR)  // v3.93 LENS
        return !g_fxOn ? OLW_OFF_SESSION : r == FXR_LENSSTR && FxrGet(FXR_LENS) == LENS_OFF ? OLW_LENS_FIRST : NULL;
    if (r == FXR_FOCUS) return DofRadRowWhy();  // v3.100.0 FOCUS
    if (r == FXR_CUT) return FogOffNow() ? OLW_DOF_FOG_GREY : NULL;
    return FogCustomNow() ? NULL : OLW_DOF_FOG_CUSTOM;
}
static int FxrRowIn(int r)
{
    int v;
    if (FxrFogWhy(r)) return GreyRowBuzz();  // v3.82 fix MENU-01: grey while Fog is Off, like Fog Density / Colour; v3.89 FB: or not Custom
    v = FxrBar(r) ? VbBarIn(FxrGet(r), kFxrCount[r] - 1) : StepValue(FxrGet(r), kFxrCount[r]);  // v4.7.0 BARS: a bar stops at its ends
    if (v >= 0) FxrSet(r, v, 1);
    return 0;
}
static int PvvLine(int dof);  // v3.86 PV2 (pvlive.inc): the row's line when the page's picture cannot follow the fog (0: it does)
static int FxrRowDesc(int r)
{
    FxrIdsMake();
    if (r == FXR_DARK && FxrFogWhy(r))  // v3.91 DROW (both names written out: tools\ol4_budget.py counts them)
        return Ol4Add(!strcmp(FxrFogWhy(r), OLW_OFF_SESSION) ? OLW_OFF_SESSION : OLW_DARK_NOPOST);
    if ((r == FXR_LPASS || r == FXR_LRANGE || r == FXR_LBRIGHT) && FxrFogWhy(r) && !strcmp(FxrFogWhy(r), OLW_LANTERN_FIRST)) return Ol4Add(OLW_LANTERN_FIRST);  // v3.112.0 LSH
    if ((r == FXR_LANT || r == FXR_LPASS || r == FXR_LRANGE || r == FXR_LBRIGHT) && FxrFogWhy(r))  // v3.91 LANT
        return Ol4Add(!strcmp(FxrFogWhy(r), OLW_DARK_FIRST) ? OLW_DARK_FIRST : !strcmp(FxrFogWhy(r), OLW_OFF_SESSION) ? OLW_OFF_SESSION : OLW_DARK_NOPOST);
    if ((r == FXR_LENS || r == FXR_LENSSTR) && FxrFogWhy(r))  // v3.93 LENS
        return Ol4Add(!strcmp(FxrFogWhy(r), OLW_LENS_FIRST) ? OLW_LENS_FIRST : OLW_OFF_SESSION);
    if (r == FXR_FOCUS && FxrFogWhy(r))  // v3.100.0 FOCUS
        return Ol4Add(!strcmp(FxrFogWhy(r), OLW_DOF_FOCUS_FIRST) ? OLW_DOF_FOCUS_FIRST : !strcmp(FxrFogWhy(r), OLW_DOF_FOCUS_INIOFF) ? OLW_DOF_FOCUS_INIOFF : OLW_OFF_SESSION);
    if (FxrFogWhy(r)) return r == FXR_CUT ? FogGreyLine() : FogCustomLine();
    if (r == FXR_STYLE || r == FXR_WISPS || r == FXR_GROUND) { const int n = PvvLine(0); if (n) return n; }  // v3.86 merge
    return (int)g_fxrLine[r][FxrGet(r)];
}  // v3.84 PAGE: all rows but Darkness grey at Fog Off
// v4.7.0 BARS: what the row's record answers: a bar that is drawn as one its lit segments (volbar_sim.h), else the value's place
static int FxrRowShown(int r, DWORD fn) { return FxrBar(r) && VbMore(fn) ? VbSegOf(FxrGet(r), kFxrCount[r] - 1) : FxrGet(r); }
#define FXR_ROWFN(n) \
    static int __cdecl FxrIn##n(BYTE *c, int k) { (void)c; (void)k; return FxrRowIn(n); } \
    static int __cdecl FxrGet##n(void) { return FxrRowShown(n, (DWORD)(ULONG_PTR)FxrIn##n); } \
    static int __cdecl FxrDesc##n(void) { return FxrRowDesc(n); }
FXR_ROWFN(0) FXR_ROWFN(1) FXR_ROWFN(2) FXR_ROWFN(3) FXR_ROWFN(4) FXR_ROWFN(5) FXR_ROWFN(6) FXR_ROWFN(7) FXR_ROWFN(8) FXR_ROWFN(9) FXR_ROWFN(10) FXR_ROWFN(11)
// layout.inc OlSrcNew: row r (FXR_DARK / FXR_STYLE) into the page's record r7, label = its text id
static void FxrFillRow(int r, DWORD *r7, int label)
{
    static const void *const kIn[FXR_N] = { FxrIn0, FxrIn1, FxrIn2, FxrIn3, FxrIn4, FxrIn5, FxrIn6, FxrIn7, FxrIn8, FxrIn9, FxrIn10, FxrIn11 }, *const kGet[FXR_N] = { FxrGet0, FxrGet1, FxrGet2, FxrGet3, FxrGet4, FxrGet5, FxrGet6, FxrGet7, FxrGet8, FxrGet9, FxrGet10, FxrGet11 },
                             *const kDesc[FXR_N] = { FxrDesc0, FxrDesc1, FxrDesc2, FxrDesc3, FxrDesc4, FxrDesc5, FxrDesc6, FxrDesc7, FxrDesc8, FxrDesc9, FxrDesc10, FxrDesc11 };
    FxrIdsMake();
    FillRow(r7, kIn[r], kGet[r], g_fxrIds[r], kFxrCount[r], label, kDesc[r]);
}
static void FxrBarsSet(void)  // v4.7.0 BARS: layout.inc VbInstall, once the bars' stub is in
{
    g_vbMore[0] = (unsigned long)(ULONG_PTR)FxrIn0, g_vbMore[1] = (unsigned long)(ULONG_PTR)FxrIn10, g_vbMore[2] = (unsigned long)(ULONG_PTR)FxrIn11;
}
// the Options snapshot / changed / discard paths (as Frame Pacing): the key is written at once, "No" at the exit puts it back
static void FxrSnapshot(void) { int r; if (!g_fxrRead) FxrReadIni(); for (r = 0; r < FXR_N; ++r) g_fxrSnap[r] = g_fxr[r]; }  // ResetPages
static int FxrRowChanged(int r) { return g_snapOn && (unsigned)r < (unsigned)FXR_N && g_fxr[r] != g_fxrSnap[r]; }              // layout.inc OlSrcChanged
static int FxrChanged(void) { int r; for (r = 0; r < FXR_N; ++r) if (FxrRowChanged(r)) return 1; return 0; }                                    // PadChanged
static void FxrDiscard(void) { int r; for (r = 0; r < FXR_N; ++r) if (g_snapOn && g_fxr[r] != g_fxrSnap[r]) FxrSet(r, (int)g_fxrSnap[r], 1); }  // DiscardOwn ("No")
// v3.84 PAGE: dof.inc FogLkGrey: which row a record's Enter function is (-1: none of these)
static int FxrRowOfFn(DWORD fn)
{
    return fn == (DWORD)(ULONG_PTR)FxrIn0 ? FXR_DARK : fn == (DWORD)(ULONG_PTR)FxrIn1 ? 1 :  // v3.91 DROW
            fn == (DWORD)(ULONG_PTR)FxrIn2 ? 2 : fn == (DWORD)(ULONG_PTR)FxrIn3 ? 3 : fn == (DWORD)(ULONG_PTR)FxrIn4 ? 4 :
            fn == (DWORD)(ULONG_PTR)FxrIn5 ? FXR_LANT :  // v3.91 LANT
            fn == (DWORD)(ULONG_PTR)FxrIn10 ? FXR_LRANGE : fn == (DWORD)(ULONG_PTR)FxrIn11 ? FXR_LBRIGHT :  // v4.7.0 BARS
            fn == (DWORD)(ULONG_PTR)FxrIn9 ? FXR_LPASS :  // v3.112.0 LSH
            fn == (DWORD)(ULONG_PTR)FxrIn6 ? FXR_LENS : fn == (DWORD)(ULONG_PTR)FxrIn7 ? FXR_LENSSTR :
            fn == (DWORD)(ULONG_PTR)FxrIn8 ? FXR_FOCUS : -1;  // v3.100.0 FOCUS  // v3.93 LENS
}
