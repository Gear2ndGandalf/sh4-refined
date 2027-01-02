// lantern_test.c: v3.91 LANT: the lantern (lantern.inc) and its row, over the whole mod source; SH4Refined.ini is a list in memory. The game's
// memory 0x400000..0x1400000 is a block with the stock exe's sections in it (the program starts itself a second time to get it), so the shadow code
// is the game's own: ModelDrawShadow 0x55C860, the light choice 0x55D500 with its sorting, the composite's gate 0x55F660. Stand-ins in the exe:
// 0x55C090 (the figure's place: read from model + 0x10), 0x424E80 (the volume: notes light and length), 0x55F757 (the composite: counts).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
static BOOL TestWpps(const char *sect, const char *key, const char *val, const char *path);
static DWORD TestGpps(const char *sect, const char *key, const char *def, char *out, DWORD n, const char *path);
static UINT TestGpi(const char *sect, const char *key, int def, const char *path);
#define GetPrivateProfileIntA TestGpi
#undef WritePrivateProfileStringA
#undef GetPrivateProfileStringA
#define WritePrivateProfileStringA TestWpps
#define GetPrivateProfileStringA TestGpps
#include "../src/sh4windowmod.c"

static int g_bad, g_n;
#define CK(c, ...) do { ++g_n; if (!(c)) { ++g_bad; if (g_bad < 60) { printf("BAD line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)
static struct { char s[32], k[48], v[128]; int on; } g_ini[600];
static int IniAt(const char *s, const char *k)
{
    int i;
    for (i = 0; i < 600; ++i)
        if (g_ini[i].on && !_stricmp(g_ini[i].s, s) && !_stricmp(g_ini[i].k, k)) return i;
    return -1;
}
static BOOL TestWpps(const char *sect, const char *key, const char *val, const char *path)
{
    int i;
    (void)path;
    if (!sect) return TRUE;
    if (!key) { for (i = 0; i < 600; ++i) if (g_ini[i].on && !_stricmp(g_ini[i].s, sect)) g_ini[i].on = 0; return TRUE; }
    i = IniAt(sect, key);
    if (!val) { if (i >= 0) g_ini[i].on = 0; return TRUE; }
    if (i < 0) for (i = 0; i < 599 && g_ini[i].on; ++i) {}
    g_ini[i].on = 1, strcpy_s(g_ini[i].s, 32, sect), strcpy_s(g_ini[i].k, 48, key), strncpy_s(g_ini[i].v, 128, val, _TRUNCATE);
    return TRUE;
}
static DWORD TestGpps(const char *sect, const char *key, const char *def, char *out, DWORD n, const char *path)
{
    const int i = sect && key ? IniAt(sect, key) : -1;
    (void)path;
    strncpy_s(out, n, i >= 0 ? g_ini[i].v : def ? def : "", _TRUNCATE);
    return (DWORD)strlen(out);
}
static const char *Ini(const char *k) { const int i = IniAt("ScreenEffects", k); return i < 0 ? "(none)" : g_ini[i].v; }
static void SetKey(const char *k, const char *v) { TestWpps("ScreenEffects", k, v, ""); }

static UINT TestGpi(const char *sect, const char *key, int def, const char *path) { const int i = IniAt(sect, key); (void)path; return i < 0 ? (UINT)def : (UINT)atoi(g_ini[i].v); }
static BYTE __declspec(align(16)) g_mod[4][0x100];
static float __declspec(align(16)) g_mats[36][16];
static BYTE g_skel[0x40];
static int g_vols, g_comps;
static DWORD g_volLight, g_volLen;
static void __cdecl Volume(void *sh) { (void)sh; g_volLight = *(DWORD *)0xF2A850, g_volLen = *(DWORD *)0xF2A86C; if (g_volLight) ++g_vols; }
static float Len(void) { float f; memcpy(&f, &g_volLen, 4); return f; }
#define P 0x10A0F20
#define D(a) (*(DWORD *)(ULONG_PTR)(a))
#define F(a) ((float *)(ULONG_PTR)(a))
static void Bone(int i, float x, float up, float z) { g_mats[i][12] = F(0x10A0F60)[0] + x, g_mats[i][13] = F(0x10A0F60)[1] - up, g_mats[i][14] = F(0x10A0F60)[2] + z; }
static void Body(float w)  // standing, her left at -x
{
    Bone(8, 0, 190, 0), Bone(9, 0, 230, 0), Bone(11, 0, 285, 0), Bone(5, -w / 2, 165, 0), Bone(6, -w / 2, 80, 0), Bone(7, -w / 2, 10, 0), Bone(2, w / 2, 165, 0), Bone(3, w / 2, 80, 0);
    Bone(4, w / 2, 10, 0), Bone(19, -34, 200, 0), Bone(20, -36, 154, 0), Bone(21, -36, 140, 0), Bone(14, 34, 200, 0), Bone(15, 36, 154, 0), Bone(16, 36, 140, 0);
}
static void NewModel(int i, float x, float y, float z)
{
    BYTE *m = g_mod[i];
    memset(m, 0, 0x100);
    F(m + 0x10)[0] = x, F(m + 0x10)[1] = y, F(m + 0x10)[2] = z;
    D(m + 0xB4) = 1, D(m + 0xC0) = (DWORD)(ULONG_PTR)g_mats, D(m + 0xD4) = (DWORD)(ULONG_PTR)g_skel, D(m + 0xE0) = (DWORD)(ULONG_PTR)g_skel;
}
static void Shadow(int i) { g_volLight = 0xDEAD; ((void(__cdecl *)(void *))0x55C860)(g_mod[i]); }
static void Composite(void) { ((void(__cdecl *)(void))0x55F660)(); }
static void Next(int pics) { while (pics--) { ++g_fxFrame; g_drkF.frame = g_fxFrame, g_drkF.act = 1, g_drkCarry.on = 0; LanFrame(); } }
static int StockSites(void) { return !memcmp((void *)0x55C8A3, kLanSite[0].stock, 5) && !memcmp((void *)0x55C9DF, kLanSite[1].stock, 5) && !memcmp((void *)0x55F666, kLanSite[2].stock, 5); }
// v4.7.0 BARS: the row of v4.6 and earlier: Short or Long
static void LanRow(int k) { FxrSet(FXR_LRANGE, k == LAN_LONG ? LAN_RANGE_LONG : LAN_RANGE_SHORT, 1), FxrSet(FXR_LANT, LAN_ON, 1); }
static void Lit(void) { g_lan.on = 1; g_lan.reach = LanReachOf((int)g_lanRange); Next(1); }

static void TestRow(void)
{
    const MfRow *r = NULL;
    int i, at = -1, dark = -1;
    CK(FxrGet(FXR_LANT) == 0, "default Off");
    for (i = 0; i < MfRowCount(MFP_PICTURE); ++i) {
        if (!strcmp(MfRowAt(MFP_PICTURE, i)->label, "Lantern")) r = MfRowAt(MFP_PICTURE, i), at = i;
        if (!strcmp(MfRowAt(MFP_PICTURE, i)->label, "Darkness")) dark = i;
    }
    CK(r && at == dark + 1, "right under Darkness (%d, %d)", at, dark);
    if (!r) return;
    CK(strlen(r->help) <= 60 && strstr(r->help, "Monsters"), "help: %s", r->help);
    CK(r->why(r->arg) && !strcmp(r->why(r->arg), "Turn Darkness on first."), "grey while Darkness is Off: %s", r->why(r->arg) ? r->why(r->arg) : "(not)");
    CK(FxrRowOfFn((DWORD)(ULONG_PTR)FxrIn5) == FXR_LANT, "Options greys it too");
    FxrSet(FXR_DARK, DS_HIGH, 1);
    CK(!r->why(r->arg), "Darkness on: %s", r->why(r->arg) ? r->why(r->arg) : "");
    r->set(r->arg, 1.0f, 1);
    CK(r->kind == MF_SWITCH && r->get(r->arg) == 1.0f && g_lanStep == LAN_ON && !strcmp(Ini("Lantern"), "On"), "live and kept: %d %s", (int)g_lanStep, Ini("Lantern"));
    CK(g_lanShIn == 7 && !StockSites(), "the three calls stand (%d)", g_lanShIn);
    FxrSet(FXR_DARK, DS_OFF, 1);
    CK(StockSites() && !g_lanShIn && FxrGet(FXR_LANT) == 1, "Darkness Off: the game's bytes, the choice is kept (%d)", FxrGet(FXR_LANT));
    FxrSet(FXR_DARK, DS_HIGH, 1);
    r->set(r->arg, 0.0f, 1);
    CK(StockSites() && !strcmp(Ini("Lantern"), "Off"), "Off: the game's bytes");
    SetKey("Lantern", "short"), LanReadIni(0);
    CK(FxrGet(FXR_LANT) == 1 && g_lanStep == LAN_ON && LanReachOf((int)g_lanRange) == 750 && g_lanShIn == 7, "an edit of the ini: the row follows");
    SetKey("Lantern", "torch"), LanReadIni(0);
    CK(FxrGet(FXR_LANT) == 0 && StockSites(), "nonsense: Off");
    SetKey("LanternShadow", "0"), SetKey("LanternFlicker", "250"), SetKey("Lantern", "Long"), LanReadIni(0);
    CK(StockSites() && g_lanFlick == 100, "LanternShadow=0: nothing patched");
    SetKey("LanternShadow", NULL), SetKey("LanternFlicker", "0"), LanReadIni(0);
    CK(g_lanShIn == 7 && g_lanFlick == 0, "and back");
    FxrSet(FXR_LANT, 0, 1), FxrSet(FXR_DARK, DS_PITCH < kFxrCount[FXR_DARK] ? DS_PITCH : DS_ULTRA, 1);
    InterlockedExchange(&g_drkLevel, DS_PITCH), LanRowSet();
    CK(g_lanShIn == 7, "Pitch Black without the lantern: the rooms' lamps throw no shadow");
    FxrSet(FXR_DARK, DS_HIGH, 1);
    CK(StockSites(), "High again: the game's");
    *(BYTE *)0x55C9E0 ^= 1, FxrSet(FXR_LANT, 1, 1);
    CK(!g_lanShIn && g_lanShOff && *(BYTE *)0x55C8A4 == 0x18, "foreign bytes: nothing patched at all");
    *(BYTE *)0x55C9E0 ^= 1, g_lanShOff = 0, FxrSet(FXR_LANT, 0, 1);
}
// v3.112.0 LSH: Options > Effects > Environment > Lantern Shadows ([ScreenEffects] LanternPass=0|1)
static int g_lsDir, g_lsSnd;
static int __cdecl LsDirs(int k) { (void)k; return g_lsDir; }
static int __cdecl NoKey(int a, int b) { (void)a; (void)b; return 0; }
static void __cdecl Sound(int id) { g_lsSnd = id; }
static int PressLs(int dir) { g_lsSnd = 0, g_lsDir = dir, FxrIn9(NULL, 2), g_lsDir = 0; return FxrGet(FXR_LPASS); }
static int LineLs(const char *s)
{
    char o[80];
    const BYTE *const t = MsgText(FxrRowDesc(FXR_LPASS));
    int i;
    for (i = 0; i < 79 && t[2 + i] != 0xFF; ++i) o[i] = t[2 + i] ? (char)(0x100 - t[2 + i]) : ' ';
    o[i] = 0;
    return !strcmp(o, s) ? 1 : (printf("line: \"%s\"\n", o), 0);
}
static int GreyLs(const char *s) { const int v = FxrGet(FXR_LPASS); return FxrFogWhy(FXR_LPASS) && FogLkGrey(LP_FXSETUP, 0) && LineLs(s) && PressLs(8) == v && g_lsSnd == 0x9C44; }  // drawn grey, its line, a press only buzzes
// v4.7.0 BARS: Darkness, Lantern Range and Lantern Brightness by the keys of Options and by the floating menu
static int PressBar(int r, int dir)  // 8 right, 4 left: one frame of it; 1: the step sounded
{
    static int(__cdecl *const kIn[3])(BYTE *, int) = { FxrIn0, FxrIn10, FxrIn11 };
    g_lsSnd = 0, g_lsDir = dir, kIn[r == FXR_DARK ? 0 : r - FXR_LRANGE + 1](NULL, kFxrCount[r]), g_lsDir = 0;
    return g_lsSnd == 0x9C45;
}
static int TextIs(int id, const char *s)
{
    char o[80];
    const BYTE *const t = MsgText(id);
    int i;
    for (i = 0; i < 79 && t[2 + i] != 0xFF; ++i) o[i] = t[2 + i] ? (char)(0x100 - t[2 + i]) : ' ';
    o[i] = 0;
    return !strcmp(o, s) ? 1 : (printf("text: \"%s\", wanted \"%s\"\n", o, s), 0);
}
static void TestBars(void)
{
    static const DWORD kAt[4] = { 0x4F85A0, 0x4F84A0, 0x56CC40, 0x5542C0 };
    const void *const kTo[4] = { LsDirs, NoKey, Sound, LsDirs };
    static const int kRow[3] = { FXR_DARK, FXR_LRANGE, FXR_LBRIGHT };
    static const char *const kLab[3] = { "Darkness", "Lantern Range", "Lantern Brightness" }, *const kKey[3] = { "DarkLevel", "LanternRange", "LanternBright" };
    BYTE was[4][5];
    int i, k, n;
    for (i = 0; i < 4; ++i) {
        const DWORD rel = (DWORD)(ULONG_PTR)kTo[i] - (kAt[i] + 5);
        memcpy(was[i], (void *)(ULONG_PTR)kAt[i], 5), *(BYTE *)(ULONG_PTR)kAt[i] = 0xE9, memcpy((void *)(ULONG_PTR)(kAt[i] + 1), &rel, 4);
    }
    SetKey("LanternRange", NULL), SetKey("LanternBright", NULL), SetKey("Lantern", "Off"), SetKey("DarkLevel", "Off"), g_fxrRead = 0;
    CK(FxrGet(FXR_LRANGE) == LAN_RANGE_SHORT && FxrGet(FXR_LBRIGHT) == LAN_BRIGHT_DEF && !strcmp(Ini("LanternRange"), "(none)") && !strcmp(Ini("LanternBright"), "(none)"), "no keys: 4 m, 100 %%, and nothing is written (%s, %s)", Ini("LanternRange"), Ini("LanternBright"));
    SetKey("Lantern", "Long"), g_fxrRead = 0;
    CK(FxrGet(FXR_LANT) == LAN_ON && LanReachOf(FxrGet(FXR_LRANGE)) == 1300 && !strcmp(Ini("Lantern"), "Long") && !strcmp(Ini("LanternRange"), "(none)"), "a Long of before: On, 1300, the file as it was");
    SetKey("LanternRange", "9.5"), g_fxrRead = 0; CK(LanMetres(FxrGet(FXR_LRANGE)) == 9.5f, "its own range wins");
    SetKey("LanternRange", "banana"), SetKey("LanternBright", "banana"), SetKey("Lantern", "On"), g_fxrRead = 0; CK(FxrGet(FXR_LRANGE) == LAN_RANGE_SHORT && FxrGet(FXR_LBRIGHT) == LAN_BRIGHT_DEF, "nonsense: 4 m, 100 %%");
    CK(FxrParse(FXR_LRANGE, "3m") == LanRangeAt(3) && FxrParse(FXR_LRANGE, " 9.5 m ") == LanRangeAt(9.5f) && FxrParse(FXR_LBRIGHT, "45 %") == LanBrightAt(45) && FxrParse(FXR_LBRIGHT, "45") == LanBrightAt(45), "its own unit may stand behind the number");
    CK(FxrParse(FXR_LRANGE, "3x") < 0 && FxrParse(FXR_LRANGE, "3%") < 0 && FxrParse(FXR_LBRIGHT, "45junk") < 0 && FxrParse(FXR_LBRIGHT, "45m") < 0 && FxrParse(FXR_LBRIGHT, "") < 0, "junk behind it: no value");
    SetKey("LanternRange", "99"), SetKey("LanternBright", "1"), g_fxrRead = 0; CK(FxrGet(FXR_LRANGE) == LAN_RANGE_N - 1 && FxrGet(FXR_LBRIGHT) == 0, "past the ends: the ends");
    FxrSet(FXR_DARK, DS_OFF, 1), FxrSet(FXR_LANT, LAN_ON, 1);
    CK(FxrFogWhy(FXR_LRANGE) && FxrFogWhy(FXR_LBRIGHT) && !FxrFogWhy(FXR_DARK), "grey while Darkness is Off");
    FxrSet(FXR_DARK, DS_HIGH, 1), FxrSet(FXR_LANT, LAN_OFF, 1);
    k = FxrGet(FXR_LRANGE);
    CK(FxrFogWhy(FXR_LRANGE) && !strcmp(FxrFogWhy(FXR_LRANGE), "Turn the Lantern on first.") && !PressBar(FXR_LRANGE, 4) && FxrGet(FXR_LRANGE) == k && g_lsSnd == 0x9C44, "grey while the Lantern is Off: a press only buzzes");
    FxrSet(FXR_LANT, LAN_ON, 1);
    for (i = 0; i < 3; ++i) {
        const int r = kRow[i], top = kFxrCount[r] - 1;
        const MfRow *m = NULL;
        for (k = 0; k < MfRowCount(MFP_PICTURE); ++k) if (!strcmp(MfRowAt(MFP_PICTURE, k)->label, kLab[i])) m = MfRowAt(MFP_PICTURE, k);
        FxrSet(r, 0, 1);
        for (n = 0; n < top; ++n) CK((i == 0 || !FxrFogWhy(r)) && PressBar(r, 8) && FxrGet(r) == n + 1, "%s: Right, step %d of %d", kLab[i], n + 1, top);
        CK(!PressBar(r, 8) && !g_lsSnd && FxrGet(r) == top, "%s: it stops at the top, no sound", kLab[i]);
        for (n = top; n > 0; --n) CK(PressBar(r, 4) && FxrGet(r) == n - 1, "%s: Left, step %d", kLab[i], n - 1);
        CK(!PressBar(r, 4) && !g_lsSnd && FxrGet(r) == 0, "%s: it stops at the bottom", kLab[i]);
        CK(m && m->kind == MF_BAR, "%s: a bar of the floating menu", kLab[i]);
        if (m) for (n = 0; n <= top; ++n) {
            const float x = m->lo + m->step * n;
            char w[24];
            m->set(m->arg, x, 1), strcpy_s(w, sizeof w, Ini(kKey[i]));
            CK(m->get(m->arg) == x && FxrGet(r) == n && x <= m->hi, "%s: %g there is step %d", kLab[i], x, FxrGet(r));
            g_fxrRead = 0;
            CK(FxrGet(r) == n && !strcmp(w, Ini(kKey[i])), "%s=%s reads back as step %d, not %d", kKey[i], w, n, FxrGet(r));
        }
        CK(m && m->lo + m->step * top == m->hi, "%s: the same ends", kLab[i]);
        if (i == 0) FxrSet(FXR_DARK, DS_HIGH, 1);
    }
    FxrSet(FXR_DARK, 9, 1), FxrSet(FXR_LRANGE, LanRangeAt(6.5f), 1), FxrSet(FXR_LBRIGHT, LanBrightAt(85), 1), FxrIdsMake();
    CK(TextIs(MSG_BAR0, "45 %") && TextIs(MSG_BAR0 + 1, "6.5 m") && TextIs(MSG_BAR0 + 2, "85 %") && TextIs(MSG_BAR0 + 3, "45 %: " OLW_BAR_DARK_MEDIUM) && TextIs(MSG_BAR0 + 4, "6.5 m: " OLW_BAR_LANTERN_RANGE) && TextIs(MSG_BAR0 + 5, "85 %: " OLW_BAR_LANTERN_BRIGHT), "the numbers and the lines");
    CK((int)g_drkLevel == 9 && LanReachOf((int)g_lanRange) == 1218.75f && !strcmp(Ini("DarkLevel"), "45%") && !strcmp(Ini("LanternRange"), "6.5") && !strcmp(Ini("LanternBright"), "85"), "live and kept: %s %s %s", Ini("DarkLevel"), Ini("LanternRange"), Ini("LanternBright"));
    SetKey("LanternRange", NULL), SetKey("LanternBright", NULL), SetKey("Lantern", "Off"), SetKey("DarkLevel", "Off"), g_fxrRead = 0, FxrSet(FXR_LBRIGHT, LAN_BRIGHT_DEF, 0), FxrSet(FXR_LRANGE, LAN_RANGE_SHORT, 0), FxrSet(FXR_LANT, LAN_OFF, 1), FxrSet(FXR_DARK, DS_OFF, 1);
    for (i = 0; i < 4; ++i) memcpy((void *)(ULONG_PTR)kAt[i], was[i], 5);
}
static void TestShadowsRow(void)
{
    static const DWORD kAt[3] = { 0x5542C0, 0x4F84A0, 0x56CC40 };
    const void *const kTo[3] = { LsDirs, NoKey, Sound };
    static DWORD rec[7];
    DWORD *const tab = g_lpTable[LP_FXSETUP];
    const int tabN = g_lpCount[LP_FXSETUP], snap = g_snapOn;
    BYTE was[3][5];
    int i;
    for (i = 0; i < 3; ++i) {
        const DWORD rel = (DWORD)(ULONG_PTR)kTo[i] - (kAt[i] + 5);
        memcpy(was[i], (void *)(ULONG_PTR)kAt[i], 5), *(BYTE *)(ULONG_PTR)kAt[i] = 0xE9, memcpy((void *)(ULONG_PTR)(kAt[i] + 1), &rel, 4);
    }
    CK(!FxrGet(FXR_LPASS) && !g_lpaOn && !g_lpaIn && SiteOk(&kLpaSite), "default Off, the game's bytes at 4EF760");
    CK(OlRowNth(kOlPage[LP_FXSETUP].rows, 1, 5)->src == OLS_LANPASS && OlSrcNew(OLS_LANPASS, rec, OlRowNth(kOlPage[LP_FXSETUP].rows, 1, 5)) && rec[0] == (DWORD)(ULONG_PTR)FxrIn9 && FxrRowOfFn(rec[0]) == FXR_LPASS, "the row's record; Options greys it by the same rule");
    g_lpTable[LP_FXSETUP] = rec, g_lpCount[LP_FXSETUP] = 1;
    // grey, and what the line says
    FxrSet(FXR_DARK, DS_OFF, 1), LanRow(LAN_LONG); CK(GreyLs("Turn Darkness on first."), "Darkness Off");
    FxrSet(FXR_DARK, DS_HIGH, 1), FxrSet(FXR_LANT, LAN_OFF, 1); CK(GreyLs("Turn the Lantern on first."), "Lantern Off");
    LanRow(LAN_LONG); CK(!FxrFogWhy(FXR_LPASS) && !FogLkGrey(LP_FXSETUP, 0) && LineLs("Off: it shines through thin walls. Costs least."), "both on: the row is free");
    // a press: at once, kept in the file
    FxrSnapshot(), g_snapOn = 1;
    CK(PressLs(8) == 1 && g_lsSnd == 0x9C43 && g_lpaOn && g_lpaIn && LpaOurs() && !g_lpaOff && !strcmp(Ini("LanternPass"), "1"), "On: the pass is in, LanternPass=%s (%d %d %d)", Ini("LanternPass"), g_lpaOn, g_lpaIn, g_lpaOff);
    CK(LineLs("On: walls and figures stop it. Costs graphics power.") && OlSrcChanged(OLS_LANPASS) && !FxrFogWhy(FXR_LPASS), "its line, its mark");
    CK(PressLs(8) == 0 && !g_lpaOn && !g_lpaIn && SiteOk(&kLpaSite) && !strcmp(Ini("LanternPass"), "0") && !OlSrcChanged(OLS_LANPASS), "Off: the game's bytes, LanternPass=%s", Ini("LanternPass"));
    CK(PressLs(4) == 1 && LpaOurs() && !g_lpaOff, "On again in the same session");
    FxrDiscard(); CK(!FxrGet(FXR_LPASS) && !g_lpaIn && SiteOk(&kLpaSite) && !strcmp(Ini("LanternPass"), "0"), "No at the exit: Off again");
    g_snapOn = snap;
    // Lantern and Darkness take it out and bring it back; the choice stays
    FxrSet(FXR_LPASS, 1, 1), FxrSet(FXR_LANT, LAN_OFF, 1); CK(!g_lpaIn && SiteOk(&kLpaSite) && FxrGet(FXR_LPASS) == 1, "Lantern Off: out, the choice stays");
    LanRow(LAN_SHORT); CK(g_lpaIn && LpaOurs(), "Lantern on: in"); FxrSet(FXR_DARK, DS_OFF, 1); CK(!g_lpaIn && SiteOk(&kLpaSite), "Darkness Off: out");
    FxrSet(FXR_DARK, DS_HIGH, 1); CK(g_lpaIn, "and in");
    // the file, by hand
    SetKey("LanternPass", "0"), LanReadIni(0); CK(!FxrGet(FXR_LPASS) && !g_lpaOn && !g_lpaIn, "an edit of the file: the row follows");
    SetKey("LanternPass", "1"), g_fxrRead = 0, LanReadIni(1); CK(FxrGet(FXR_LPASS) == 1 && g_lpaOn && g_lpaIn && !strcmp(Ini("LanternPass"), "1"), "a player who had set the hidden key keeps it");
    SetKey("LanternPass", "2"), LanReadIni(0); CK(FxrGet(FXR_LPASS) == 1 && g_lpaOn, "any number but 0 is On, as before v3.112.0");
    SetKey("LanternPass", "banana"), LanReadIni(0); CK(!FxrGet(FXR_LPASS) && !g_lpaOn && !g_lpaIn, "nonsense: Off");
    // given up for this session
    FxrSet(FXR_LPASS, 1, 1), LpaDie("the test");
    CK(g_lpaOff && GreyLs("Off this session. See SH4Refined.log.") && !strcmp(Ini("LanternPass"), "1"), "the pass gave up: grey, the choice stays for the next start");
    FxrSet(FXR_LANT, LAN_OFF, 1); CK(!g_lpaIn && SiteOk(&kLpaSite) && GreyLs("Off this session. See SH4Refined.log."), "also with Lantern Off; the game's bytes"); LanRow(LAN_LONG); CK(!g_lpaIn, "for good");
    g_lpaOff = 0, g_lanFault = 1; CK(GreyLs("Off this session. See SH4Refined.log."), "the lantern itself gave up"); g_lanFault = 0;
    g_ppResetHook = 0, g_ppOn = 0, i = g_drkInstalled, g_drkInstalled = 1; CK(GreyLs("PostEffects=0 in SH4Refined.ini."), "PostEffects=0"); g_drkInstalled = i, g_ppResetHook = g_ppOn = 1;
    FxrSet(FXR_LPASS, 0, 1), FxrSet(FXR_LANT, LAN_OFF, 1);
    CK(SiteOk(&kLpaSite) && StockSites(), "the test leaves the game's bytes");
    g_lpTable[LP_FXSETUP] = tab, g_lpCount[LP_FXSETUP] = tabN;
    for (i = 0; i < 3; ++i) memcpy((void *)(ULONG_PTR)kAt[i], was[i], 5);
}
static void TestLight(void)
{
    float d[3];
    int i;
    FxrSet(FXR_DARK, DS_HIGH, 1), LanRow(LAN_LONG), g_lanFlick = 0;
    Lit(), Next(3);
    for (i = 0; i < 3; ++i) d[i] = g_drkCarry.p[i] - F(0x10A0F60)[i];
    CK(g_drkCarry.on && fabsf(d[0] + 45) < 4 && fabsf(d[1] + 219.5f) < 3 && fabsf(d[2] - 115) < 3 && fabsf(g_drkCarry.r - 1300) < 1, "before her: %f %f %f, reach %f", d[0], d[1], d[2], g_drkCarry.r);
    CK(fabsf(g_drkCarry.rgb[0] - kLanGain[LAN_LONG] * kLanRgb[0]) < .01f, "its colour %f", g_drkCarry.rgb[0]);
    D(0xFD5C20) = 1;
    for (i = 0; i < 4 && g_drkCarry.on; ++i) Sleep(110), Next(1);
    CK(g_drkCarry.on, "a cutscene without her figure: it goes out softly (still there after 0.4 s)");
    for (i = 0; i < 4; ++i) Sleep(110), Next(1);
    CK(!g_drkCarry.on, "and is out");
    D(0xFD5C20) = 0, D(0xFD5A90) = 1;  // Room 302: from the eye
    F(0xFD5AC0)[8] = 1, F(0xFD5AC0)[10] = 0, F(0xFD5AC0)[12] = 10, F(0xFD5AC0)[13] = -300, F(0xFD5AC0)[14] = 20;
    Lit();
    CK(fabsf(g_drkCarry.p[0] - 70) < 1 && fabsf(g_drkCarry.p[1] + 240) < 1 && fabsf(fabsf(g_drkCarry.p[2] - 20) - 30) < 1, "Room 302: %f %f %f", g_drkCarry.p[0], g_drkCarry.p[1], g_drkCarry.p[2]);
    CK(!LanSheCasts(), "no shadow of her there");
    D(0xFD5A90) = 5, Lit();
}
static void LightAt(int i, float x, float y, float z, float r, float len)  // a shadow light of the room
{
    BYTE *s = (BYTE *)(ULONG_PTR)(0x12E5A80 + 0xC0 * i);
    memset(s, 0, 0xC0);
    F(s)[0] = F(s)[1] = F(s)[2] = 1, F(s + 0x20)[0] = x, F(s + 0x20)[1] = y, F(s + 0x20)[2] = z, F(s + 0x20)[3] = 1;
    D(s + 0x30) = 3, F(s + 0x38)[0] = r, F(s + 0x54)[0] = len, D(s + 0xB4) = 0x80000000u | i, s[0xB8] = 1, s[0xBA] = 1;
}
static void TestShadow(void)
{
    const DWORD room = 0x12E5A80;
    DWORD cfg = 0x1091AD0;
    float d, *l = F(g_lanLight + 0x20);
    int i;
    for (i = 0; i < 32; ++i) D(0x12E74B0 + 4 * i) = 0x80000000u | i;
    LightAt(0, 100, -300, 400, 1000, 0);
    NewModel(0, F(0x10A0F60)[0], F(0x10A0F60)[1], F(0x10A0F60)[2]), NewModel(1, 60, -150, 20), NewModel(2, 300, 0, 300), NewModel(3, 5000, 0, 5000);
    D(P + 0x1B0) = (DWORD)(ULONG_PTR)g_mod[0], D(P + 0x340) = (DWORD)(ULONG_PTR)g_mod[1];
    ((BYTE *)(ULONG_PTR)cfg)[0x19] = 1, D(0x699C30) = 0;
    // the game alone
    FxrSet(FXR_LANT, 0, 1), Next(1);
    Shadow(0); CK(g_volLight == room && Len() == 2000, "stock: her shadow from the room's light (%lX, %f)", g_volLight, Len());
    // the lantern
    LanRow(LAN_LONG), Lit();
    Shadow(0);
    d = sqrtf((l[0] - g_drkCarry.p[0]) * (l[0] - g_drkCarry.p[0]) + (l[2] - g_drkCarry.p[2]) * (l[2] - g_drkCarry.p[2]));
    CK(g_volLight == (DWORD)(ULONG_PTR)g_lanLight && fabsf(Len() - (g_drkCarry.r * 1.2f < 2000 ? g_drkCarry.r * 1.2f : 2000)) < 2, "hers from the lantern (%lX, %f)", g_volLight, Len());
    CK(d < 40 && l[1] == g_drkCarry.p[1] && D(g_lanLight + 0x30) == 3 && l[3] == 1, "from its place, clear of her arm (moved %f)", d);
    CK(hypotf(l[0] - g_mats[20][12], l[2] - g_mats[20][14]) >= 19.9f, "not inside her hand");
    Shadow(1); CK(g_volLight == (DWORD)(ULONG_PTR)g_lanLight, "the weapon in her hand too");
    Shadow(2); CK(g_volLight == room && Len() == 2000, "another figure: the game's light, its length (%lX, %f)", g_volLight, Len());
    Shadow(0), Shadow(3); CK(*F(0xF2A86C) == 2000 && g_volLight == 0, "a figure without a light: none, and the length is back (%f)", *F(0xF2A86C));
    Shadow(0); CK(*F(0xF2A86C) != 2000, "(ours again)"); Composite(); CK(*F(0xF2A86C) == 2000, "back before the composite");
    LightAt(0, 100, -300, 400, 1000, 777), Shadow(0), Shadow(2); CK(Len() == 777, "a light with a length of its own keeps it: %f", Len());
    LightAt(0, 100, -300, 400, 1000, 0);
    g_lan.on = .4f, Shadow(0); CK(g_volLight == room, "coming on: the game's light until the half"); g_lan.on = 1;
    D(0xFD5C20) = 1, g_lanIn.scene = 1, Shadow(0); CK(g_volLight == room, "a cutscene without her figure: the game's"); D(0xFD5C20) = 0, g_lanIn.scene = 0;
    g_drkF.act = 0, Shadow(0); CK(g_volLight == room, "a picture without the darkness (Night Vision): the game's"); g_drkF.act = 1;
    {   // v3.99.0 JOIN: after Playable Eileen's street the lantern is whole and at its place in the first picture, as after a cut
        const LanSt was = g_lan;
        g_lan.on = .2f, g_lan.k = .5f, g_drkDayOver = 1, Next(1);
        CK(g_lan.on == 1.0f && !g_drkDayOver && g_drkCarry.on, "daylight over: whole at once (%f)", g_lan.on);
        g_lan.on = .2f, Next(1); CK(g_lan.on < 1.0f, "only then (%f)", g_lan.on);
        g_lan = was, Next(1);
    }
    // Realtime Shadow Off
    ((BYTE *)(ULONG_PTR)cfg)[0x19] = 0, D(0xFD5A90) = 5;
    FxrSet(FXR_LANT, 0, 1), Next(1), g_vols = g_comps = 0, Shadow(0), Shadow(2), Composite();
    CK(!g_vols && !g_comps, "the switch Off, no lantern: no shadow (%d, %d)", g_vols, g_comps);
    LanRow(LAN_LONG), Lit(), g_vols = g_comps = 0;
    Shadow(2), Composite(); CK(!g_vols && !g_comps, "others: none, and no composite (%d, %d)", g_vols, g_comps);
    Shadow(0), Shadow(1), Shadow(2), Composite();
    CK(g_vols == 2 && g_comps == 1 && LanForced(), "she and her weapon throw one, and it is drawn (%d, %d)", g_vols, g_comps);
    CK(((BYTE *)(ULONG_PTR)cfg)[0x19] == 0, "the option itself was never touched");
    Next(1), Composite(); CK(g_comps == 1 && !LanForced(), "only in that picture");
    ((BYTE *)(ULONG_PTR)cfg)[0x19] = 1;
    // Pitch Black
    g_drkNow = kDsLook[DS_PITCH], g_drkLevel = DS_PITCH;
    Shadow(2); CK(g_volLight == (DWORD)(ULONG_PTR)g_lanLight && l[0] == g_drkCarry.p[0], "Pitch Black: a figure in reach takes the lantern (%lX)", g_volLight);
    LightAt(1, 5000, -300, 5000, 1000, 0), Shadow(3); CK(g_volLight == 0, "one far away takes none, the lamp is out (%lX)", g_volLight);
    g_drkNow.pitch = .4f, Shadow(3); CK(g_volLight == room + 0xC0, "not there yet: the game's");
    // strength
    {
        LanMix m;
        const float stock = ShStockAlpha(0x3C / 255.0f) * .85f;
        g_drkNow = kDsLook[DS_HIGH], g_drkF.n = 0;
        LanShade(0x3C000000, stock, .85f, &m); CK(m.on && fabsf(m.A - .75f) < .001f, "75 %%: %f", m.A);
        g_drkF.n = 1, memcpy(g_drkF.lamp[0].p, g_drkCarry.p, 12), g_drkF.lamp[0].r = 500, g_drkF.lamp[0].s = 1, g_drkF.lamp[0].own = 0;
        LanShade(0x3C000000, stock, .85f, &m); CK(m.A < .5f, "less by a lamp: %f", m.A);
        g_drkF.lamp[0].own = 1, LanShade(0x3C000000, stock, .85f, &m); CK(m.A > .74f, "her own candle is no lamp");
        g_drkNow = kDsLook[DS_PITCH], LanShade(0x2D204060, stock, .85f, &m); CK(m.A > .94f && m.col == 0, "Pitch Black: %f, no colour of the stage (%f)", m.A, m.col);
        g_lan.on = 0, g_drkCarry.on = 0, LanShade(0x2D204060, stock, .85f, &m); CK(m.on && m.A == stock && m.col == 0, "without the lantern: only the colour goes");
        g_drkNow = kDsLook[DS_ULTRA], LanShade(0x2D204060, stock, .85f, &m); CK(!m.on, "Ultra without the lantern: as before");
        g_drkNow = kDsLook[DS_HIGH], g_drkF.n = 0, Lit();
    }
}
// a Direct3D 8 stand-in with the few methods the composite uses
static struct { void **vt; } g_dev;
static void *g_vt[100];
static DWORD g_rs[256], g_ts[8][32], g_at[4];
static float g_psc[8][4];
static int g_dps, g_ups;
static HRESULT __stdcall DSetRs(void *d, DWORD s, DWORD v) { (void)d; if (s < 256) g_rs[s] = v; return 0; }
static HRESULT __stdcall DGetRs(void *d, DWORD s, DWORD *v) { (void)d; *v = g_rs[s & 255]; return 0; }
static HRESULT __stdcall DSetTs(void *d, DWORD s, DWORD t, DWORD v) { (void)d; g_ts[s & 7][t & 31] = v; return 0; }
static HRESULT __stdcall DGetTs(void *d, DWORD s, DWORD t, DWORD *v) { (void)d; *v = g_ts[s & 7][t & 31]; return 0; }
static HRESULT __stdcall DDp(void *d, DWORD t, UINT a, UINT b) { (void)d, (void)t, (void)a, (void)b; ++g_dps, g_at[0] = g_rs[60], g_at[1] = g_ts[0][4], g_at[2] = g_ts[0][5], g_at[3] = g_ts[0][2]; return 0; }
static HRESULT __stdcall D2(void *d, DWORD a) { (void)d, (void)a; return 0; }
static HRESULT __stdcall D3_(void *d, DWORD a, DWORD b) { (void)d, (void)a, (void)b; return 0; }
static HRESULT __stdcall DPsc(void *d, DWORD r, const float *v, DWORD c) { (void)d; memcpy(g_psc[r], v, 16 * c); return 0; }
static HRESULT __stdcall DUp(void *d, DWORD a, UINT b, const void *c, UINT e) { (void)d, (void)a, (void)b, (void)c, (void)e; ++g_ups; return 0; }
static float Inside(void)  // of the last composite the device drew (the game's two copies)
{
    const float a = (g_at[0] >> 24) / 255.0f * (0x3C / 255.0f) * (g_at[1] == 4 ? 1 : g_at[1] == 5 ? 2 : 4);
    return 1 - (1 - a) * (1 - a);
}
static void TestDraw(void)
{
    static ShPlan pl;
    HRESULT hr;
    DWORD was[2][32];
    g_dev.vt = g_vt, g_vt[SPV_SETRS] = DSetRs, g_vt[SPV_GETRS] = DGetRs, g_vt[SPV_SETTSS] = DSetTs, g_vt[SPV_GETTSS] = DGetTs, g_vt[SHV_DP] = DDp;
    g_vt[SPV_SETVS] = g_vt[SPV_SETPS] = D2, g_vt[SPV_SETTEX] = D3_, g_vt[FXV_SETPSC] = DPsc, g_vt[SPV_DRAWUP] = DUp;
    g_rs[60] = 0x3C000000, g_ts[0][1] = 4, g_ts[0][2] = 0, g_ts[0][3] = 2, g_ts[0][4] = 4, g_ts[0][5] = 0, g_ts[0][6] = 2;
    memcpy(was, g_ts, sizeof was), g_shEdge = SH_STOCK, g_shMenu = 0, g_shDark = 85;
    g_drkNow = kDsLook[DS_HIGH], g_drkF.n = 0, LanRow(LAN_LONG), Lit();
    hr = ShDrawHook(&g_dev, 4, 0, 4);
    CK(!hr && g_dps == 1 && fabsf(Inside() - .75f) < .01f && g_at[2] == 3 && g_at[3] == 3, "the game's edge: inside %f (factor %08lX, op %lu)", Inside(), g_at[0], g_at[1]);
    CK(!memcmp(was, g_ts, sizeof was) && g_rs[60] == 0x3C000000 && !g_shLan.on, "its states are back");
    g_shDark = 100, ShDrawHook(&g_dev, 4, 0, 4); CK(Inside() > .85f && Inside() < .9f, "Shadow Darkness 100 %%: %f", Inside());
    g_shDark = 85, g_lan.on = 0, g_drkCarry.on = 0, FxrSet(FXR_LANT, 0, 1), Next(1);
    ShDrawHook(&g_dev, 4, 0, 4);
    CK(g_at[1] == 4 && g_at[0] >> 24 == ShStockDarkByte(0x3C, .85f) && g_at[3] == 0, "no lantern: as before (%08lX)", g_at[0]);
    g_shDark = 100, ShDrawHook(&g_dev, 4, 0, 4); CK(g_at[2] == 0 && g_at[0] == 0x3C000000, "and the game's own draw at 100 %%");
    // Soft: the composite's constant
    g_shDark = 85, pl.nsteps = 1, pl.step[0].kind = SHS_COMP;
    ShCompose(&g_dev, &pl, NULL, 0x3C204060, 640, 480, -1e9f, 1e9f, 15, 85, NULL);
    CK(g_psc[1][3] == ShCompC1(0x3C, 85) && fabsf(g_psc[2][2] - 0x60 / 255.0f) < 1e-6f, "Soft without it: as before");
    g_shLan.on = 1, g_shLan.A = .75f, g_shLan.col = .5f;
    ShCompose(&g_dev, &pl, NULL, 0x3C204060, 640, 480, -1e9f, 1e9f, 15, 85, NULL), g_shLan.on = 0;
    CK(fabsf(g_psc[1][3] * ShCore(ShNormT(0x3C / 255.0f, ShNormC(0x3C / 255.0f))) - .75f) < 1e-4f && fabsf(g_psc[2][2] - .5f * 0x60 / 255.0f) < 1e-6f, "Soft: inside %f", g_psc[1][3]);
}
// v3.91.1 (the user, 2026-12-26: "upon entering the next room it ceased to work"): a door. The room's number changes at once; for about 0.1 s the
// game does not draw the room ([FD6C78] 0), its collision is still the old file's place, and the new file is read over it. The game's own wall test
// 0x561CD0 runs here, over a tree whose links lead nowhere
static __declspec(align(16)) BYTE g_coll[0x200];
static void Coll(DWORD link)  // a file with one tree: a plane beside her, both sides empty (link 0) or leading to link
{
    float *const n = (float *)(g_coll + 0x100);
    memset(g_coll, 0, sizeof g_coll);
    *(WORD *)g_coll = 0xFF11, g_coll[2] = 2, D(g_coll + 4) = 0x80, D(g_coll + 8) = 0x100;
    n[0] = 1, n[3] = 1e6f, D(n + 4) = D(n + 5) = link;
    D(0x12F6D70) = (DWORD)(ULONG_PTR)g_coll, D(0x12F6D74) = (DWORD)(ULONG_PTR)g_coll + 0x80, D(0x12F6D78) = (DWORD)(ULONG_PTR)g_coll + 0x100;
}
static int AtHer(void) { const float x = g_drkCarry.p[0] - F(0x10A0F60)[0], z = g_drkCarry.p[2] - F(0x10A0F60)[2]; return g_drkCarry.on && x * x + z * z < 126 * 126; }
static void TestDoor(void)
{
    const float x0 = F(0x10A0F60)[0];
    int i, lit = 0;
    float d;
    g_lanFault = 0, g_lanRay = -1, D(0xFD5A90) = 2, D(0xFD5A94) = 1, D(0xFD6C78) = 1, FxrSet(FXR_DARK, DS_HIGH, 1), LanRow(LAN_LONG), Coll(0), Lit(), Next(3);
    CK(AtHer() && g_lanRay == 1 && !g_lanRayBad, "lit in the first room, the walls are asked");
    D(0xFD5A94) = 2, D(0xFD6C78) = 0, Coll(0x36000000);  // through the door
    for (i = 0; i < 6; ++i) Next(1), lit += g_drkCarry.on;
    CK(lit == 6 && !g_lanFault && !g_lanBad && !g_lanRayBad, "while the next room is read the old walls are left alone (lit in %d of 6, faults %d %d)", lit, g_lanBad, g_lanRayBad);
    CK(g_drkCarry.on && fabsf(g_drkCarry.p[0] - x0) < 126, "and the flame stands still");
    F(0x10A0F60)[0] = x0 + 5000, Body(24), D(0xFD6C78) = 1, Coll(0), Next(1);
    CK(AtHer() && !g_lanFault, "in the next room it is with her in the first picture (%.0f away)", g_drkCarry.p[0] - F(0x10A0F60)[0]);
    *(WORD *)g_coll = 0, D(g_coll + 0x110) = D(g_coll + 0x114) = 0x36000000, Next(3);
    CK(AtHer() && !g_lanRayBad, "a file that is no whole one is not asked either");
    // a bad read all the same: never the end of the lantern
    Coll(0x36000000), Next(1);
    CK(AtHer() && g_lanRayBad == 1 && !g_lanFault, "a fault in the walls: lit, only not pulled back (%d)", g_lanRayBad);
    Coll(0), Next(2);
    CK(AtHer() && g_lanRayBad == 1 && g_lanRay == 1, "the next room's walls are asked again");
    Coll(0x36000000), Next(LAN_BAD_MAX + 5);
    CK(AtHer() && g_lanRayBad == LAN_BAD_MAX && !g_lanRay && !g_lanFault, "always: the walls are left out, the lantern burns (%d)", g_lanRayBad);
    Coll(0), g_lanRay = -1, d = g_lan.on;
    D(g_mod[0] + 0xC0) = 0xFFFF0000u, Next(1);
    CK(!g_drkCarry.on && !g_lanFault && g_lanBad == 1, "her bones cannot be read: dark for that picture");
    D(g_mod[0] + 0xC0) = (DWORD)(ULONG_PTR)g_mats, Next(1);
    CK(AtHer() && g_lan.on >= d - 0.05f, "and lit again in the next, at full strength (%.2f)", g_lan.on);
    D(0xFD6C78) = 0, g_lan.have = 0, D(g_mod[0] + 0xC0) = 0xFFFF0000u, Next(1);
    CK(!g_drkCarry.on && g_lanBad == 1, "a game that is being loaded: nothing is read");
    D(g_mod[0] + 0xC0) = (DWORD)(ULONG_PTR)g_mats, D(0xFD6C78) = 1, D(0x12F6D70) = D(0x12F6D74) = D(0x12F6D78) = 0, F(0x10A0F60)[0] = x0, Body(24), Next(1);
    CK(AtHer(), "a room without walls to ask");
    g_lanBad = g_lanRayBad = 0, g_lanRay = -1;
}
// v3.91.2 LANT2 (the user: "Make the lantern show in cutscenes"). The scene's own list of figures, two of them; the game's own 0x418440 works out the
// bones (world places, set as the scene's track sets them). The model's matrices stay those of the picture before until it is drawn, as in the game
static BYTE __declspec(align(16)) g_sbone[2][24][0x70];
static BYTE __declspec(align(16)) g_smod[2][0x100];
static float __declspec(align(16)) g_smat[2][24][16];
static BYTE g_sskel[2][0x44], g_stask[2][0x410];
static DWORD g_sarena[2];
static void Stand(int f, float x, float z, float yaw)  // its bones for this picture
{
    static const struct { BYTE b; short side, up; } k[] = { { 2, 18, 172 }, { 3, 18, 85 }, { 4, 18, 10 }, { 5, -18, 172 }, { 6, -18, 85 }, { 7, -18, 10 }, { 8, 0, 195 }, { 9, 0, 240 }, { 11, 0, 292 },
                                                            { 14, 40, 210 }, { 15, 42, 160 }, { 16, 42, 145 }, { 19, -40, 210 }, { 20, -42, 160 }, { 21, -42, 145 } };
    int i;
    for (i = 0; i < 24; ++i) {
        BYTE *b = g_sbone[f][i];
        memset(b, 0, 0x70), F(b)[3] = F(b + 0x30)[3] = 1, F(b + 0x20)[0] = F(b + 0x20)[1] = F(b + 0x20)[2] = 1;
        F(b + 0x40)[0] = x, F(b + 0x40)[1] = -180, F(b + 0x40)[2] = z, F(b + 0x40)[3] = 1, *(WORD *)(b + 0x5E) = 0x1E;
    }
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) {
        float *p = F(g_sbone[f][k[i].b] + 0x40);
        p[0] = x + (float)k[i].side * cosf(yaw), p[1] = -(float)k[i].up, p[2] = z - (float)k[i].side * sinf(yaw), memcpy(g_sbone[f][k[i].b] + 0x10, p, 12);
    }
}
static void Figure(int f, int id)
{
    BYTE *m = g_smod[f];
    memset(m, 0, 0x100), D(m + 0xB4) = 1, D(m + 0xC0) = (DWORD)(ULONG_PTR)g_smat[f], D(m + 0xD4) = (DWORD)(ULONG_PTR)g_sskel[f], D(m + 0xE0) = (DWORD)(ULONG_PTR)g_sskel[f], D(m + 0xF0) = id;
    D(g_sskel[f] + 0x10) = (DWORD)(ULONG_PTR)g_sbone[f], D(g_sskel[f] + 0x14) = 24;
    g_sarena[f] = (DWORD)(ULONG_PTR)m, D(g_stask[f] + 0x400) = (DWORD)(ULONG_PTR)&g_sarena[f], D(0x1077460 + 4 * f) = (DWORD)(ULONG_PTR)g_stask[f];
}
static void Drawn(int f) { ((void(__cdecl *)(void *, void *))0x418440)(g_sskel[f], g_smat[f]); }  // the model's draw: its matrices are this picture's
static void Cam(float x, float z, float lx, float lz) { F(0xFD5AC0)[8] = lx, F(0xFD5AC0)[9] = 0, F(0xFD5AC0)[10] = lz, F(0xFD5AC0)[12] = x, F(0xFD5AC0)[13] = -250, F(0xFD5AC0)[14] = z; }
static int Before(float x, float z, float yaw)  // v3.95.1 FRONT: the lantern before a figure there: 49 beside, 115 ahead, 225 up
{
    const float a = g_drkCarry.p[0] - (x - 49 * cosf(yaw) + 115 * sinf(yaw)), b = g_drkCarry.p[1] + 224.8f, c = g_drkCarry.p[2] - (z + 49 * sinf(yaw) + 115 * cosf(yaw));
    return g_drkCarry.on && a * a + b * b + c * c < 4;
}
// by the time the lantern counts (one picture never for more than LAN_DT_MAX), not by the clock: on a busy PC a picture may take longer than that
static void Secs(float s) { float a = FxSecs(), b; int n = 2000; while (s > 0.0f && n--) Sleep(40), Next(1), b = FxSecs(), s -= b - a < LAN_DT_MAX ? b - a : LAN_DT_MAX, a = b; }
static void TestCutscene(void)
{
    const float full = kLanGain[LAN_LONG] * kLanRgb[0];
    int i, k;
    g_lanFault = g_lanBad = 0, g_lanFlick = 0, g_drkNow = kDsLook[DS_HIGH], g_drkF.n = 0, D(0xFD5A90) = 1, D(0xFD5A94) = 1;  // Room 302, seen through her eyes in play
    D(0x12F6D70) = D(0x12F6D74) = D(0x12F6D78) = 0, FxrSet(FXR_DARK, DS_HIGH, 1), LanRow(LAN_LONG), Lit();
    CK(g_drkCarry.on && g_lan.eye, "play: from the eye");
    for (k = 0; k < 2; ++k) {  // Henry's scene model, then the model of play in a scene (13D)
        D(0xFD5C20) = 1, D(0x10774B4) = 0, D(0x10774A8) = 0, D(0x10774B8) = 2 + k, Next(2);  // the scene is read, the screen is black
        Figure(0, 0x133), Figure(1, k ? 0x13D : 0x12C), Stand(0, 900, 900, 0), Stand(1, 400, -200, 1), Drawn(0), Drawn(1), Cam(0, 0, 0, 1);
        D(0x10774A8) = 2, D(0x10774B4) = 3, Next(1);
        CK(Before(400, -200, 1) && fabsf(g_drkCarry.rgb[0] - full) < .01f, "scene %d: before the player's figure in the first picture, at full: %d %.0f %.0f %.0f, %f", k, g_drkCarry.on, g_drkCarry.p[0], g_drkCarry.p[1], g_drkCarry.p[2], g_drkCarry.rgb[0]);
        CK(g_drkCarrier == g_smod[1] && LanWho(g_smod[1]) && !LanWho(g_smod[0]), "the others know who carries it");
        CK(LanSheCasts(), "and it throws its shadow");
        Drawn(1), Secs(.7f); CK(Before(400, -200, 1) && g_lan.on == 1, "it stays");
        // a cut: the game moves the figure, the camera follows one picture later; the matrices are still those of the shot before
        Stand(1, 440, -170, 2.5f), Next(1); CK(Before(440, -170, 2.5f), "a cut: with the figure in the same picture (%.0f %.0f)", g_drkCarry.p[0], g_drkCarry.p[2]);
        Drawn(1), Cam(300, 50, 1, 0), Next(1); CK(Before(440, -170, 2.5f) && g_lan.on == 1, "and the camera's turn changes nothing");
        Stand(1, 450, -170, 2.7f), Cam(0, 0, 0, 1), Next(1); CK(Before(450, -170, 2.7f), "a small change across a cut of the camera: no easing");
        // its shadow, by the game's own code
        NewModel(2, 430, 0, -100), D(0x699C30) = 0, ((BYTE *)(ULONG_PTR)0x1091AD0)[0x19] = 1, LightAt(0, 100, -300, 400, 3000, 0);
        D(g_smod[1] + 0xC0) = (DWORD)(ULONG_PTR)g_smat[1], Drawn(1), g_volLight = 0xDEAD, ((void(__cdecl *)(void *))0x55C860)(g_smod[1]);
        CK(g_volLight == (DWORD)(ULONG_PTR)g_lanLight && fabsf(Len() - (g_drkCarry.r * 1.2f < 2000 ? g_drkCarry.r * 1.2f : 2000)) < 2, "its shadow falls away from the lantern (%lX)", g_volLight);
        Shadow(2); CK(g_volLight == 0x12E5A80, "another figure's from the scene's light (%lX)", g_volLight);
        // a movie: nothing, and nothing eased behind it
        D(0xECB1B4) = 1, Next(1); CK(!g_drkCarry.on && !g_drkCarrier, "a movie: nothing"); D(0xECB1B4) = 0, Next(1); CK(Before(450, -170, 2.7f), "there again");
        // hidden, or without bones: out, softly
        *(WORD *)(g_smod[1] + 0xE4) = 4, Next(1); CK(g_drkCarry.on && !g_drkCarrier && !LanSheCasts(), "hidden: not at once"); Secs(.7f); CK(!g_drkCarry.on, "but out");
        *(WORD *)(g_smod[1] + 0xE4) = 0, Next(1); CK(Before(450, -170, 2.7f), "shown again");
        D(g_smod[1] + 0xE0) = 0, Secs(.7f); CK(!g_drkCarry.on && !g_lanBad, "no bones: out, no fault (%d)", g_lanBad);
        // a pause of the scene does not light it
        D(0xFD5C20) = 2, Secs(.3f); CK(!g_drkCarry.on, "a pause: still out"); D(0xFD5C20) = 1, D(g_smod[1] + 0xE0) = (DWORD)(ULONG_PTR)g_sskel[1], Next(1); CK(Before(450, -170, 2.7f), "and back");
        // the scene ends: play, from the eye, at once
        D(0x10774B4) = 4, D(0x10774A8) = 0, Next(1), D(0xFD5C20) = 0, Next(1);
        CK(g_drkCarry.on && g_lan.eye && g_lan.on == 1 && fabsf(g_drkCarry.p[1] + 190) < 2, "play again: from the eye, at full (%f %f)", g_lan.on, g_drkCarry.p[1]);
    }
    // a scene without the player's figure, one whose list leads nowhere
    D(0xFD5C20) = 1, D(0x10774B4) = 3, D(0x10774B8) = 9, Figure(0, 0x133), Figure(1, 0x12D), D(0x10774A8) = 2, Next(1); i = g_drkCarry.on, Secs(.7f);
    CK(i && !g_drkCarry.on, "a scene without the player's figure: out, softly");
    Figure(1, 0x12C), Stand(1, 0, 0, 0), D(0x1077464) = 0x36000000, Next(1); CK(!g_drkCarry.on && g_lanBad == 1 && !g_lanFault, "a list that leads nowhere: dark, no more (%d)", g_lanBad);
    D(0x1077464) = (DWORD)(ULONG_PTR)g_stask[1], Next(1); CK(Before(0, 0, 0), "and there in the next picture");
    *(BYTE *)0x418444 ^= 1, g_lanPoseOk = -1, Next(1); CK(g_drkCarry.on && !g_lanPoseOk, "foreign bytes at 418440: the drawn bones do"); *(BYTE *)0x418444 ^= 1, g_lanPoseOk = -1;
    D(0xFD5C20) = 0, D(0x10774B4) = 0, D(0x10774A8) = 0, D(0xFD5A90) = 5, g_lanBad = 0, Next(1);
}
// v3.93.1 BODY: the game's own cutscenes: 60 pictures of each of the 60 that have the player's figure (test\lantern_scenes.py reads them from its tracks)
typedef struct { float eye[3], fwd[3], b[22][3], o[6][3]; } Pic;
static float Reached(const float *p) { return DrbCarryPool(&g_drkCarry, p) * g_drkCarry.rgb[0] / kLanRgb[0]; }
static void TestScenes(void)
{
    static Pic v[60];
    static int s_in, s_face;
    FILE *h = NULL;
    int n = 0, i, k, j, c, dark = 0;
    if (GetFileAttributesA("lantern_scenes.py") == INVALID_FILE_ATTRIBUTES && GetFileAttributesA("test\\lantern_scenes.py") == INVALID_FILE_ATTRIBUTES) {
        printf("the 60 scenes: left out, the script that reads them from the game is not here\n");
        return;
    }
    if (fopen_s(&h, "out\\scenes.bin", "rb") && fopen_s(&h, "test\\out\\scenes.bin", "rb")) h = NULL;
    CK(h != NULL, "out\\scenes.bin is not there (py -3 -I lantern_scenes.py out\\scenes.bin)");
    if (!h) return;
    fread(&n, 4, 1, h); CK(n == 60, "%d scenes", n);
    g_lanFault = g_lanBad = 0, g_lanFlick = 0, D(0xFD5A90) = 5, D(0xFD5A94) = 1, D(0x12F6D70) = D(0x12F6D74) = D(0x12F6D78) = 0;
    FxrSet(FXR_DARK, DS_HIGH, 1), LanRow(LAN_LONG), Lit();
    for (i = 0; i < n; ++i) {
        int q[4], on = 0, hip = 0, m = 0, low = 0, face = 0;
        double look = 0, other = 0;
        float first = -1;
        fread(q, 4, 4, h), fread(v, sizeof(Pic), (size_t)q[2], h);
        D(0xFD5C20) = 1, D(0x10774B4) = 0, D(0x10774A8) = 0, D(0x10774B8) = q[0], Next(1);  // read, nothing drawn yet
        Figure(0, 0x133), Figure(1, q[1]), Stand(0, 9000, 9000, 0);
        for (k = 0; k < q[2]; ++k) {
            const Pic *const p = &v[k];
            float t[3];
            Stand(1, p->b[0][0], p->b[0][2], 0);
            for (j = 0; j < 22; ++j) memcpy(g_sbone[1][j] + 0x40, p->b[j], 12), memcpy(g_sbone[1][j] + 0x10, p->b[j], 12);
            Cam(p->eye[0], p->eye[2], p->fwd[0], p->fwd[2]), F(0xFD5AC0)[9] = p->fwd[1], F(0xFD5AC0)[13] = p->eye[1];
            D(0x10774A8) = 2, D(0x10774B4) = 3, g_lanIn.cut = 1, Next(1);
            if (!g_drkCarry.on || g_drkCarrier != g_smod[1]) continue;
            ++on;
#ifdef LAN_SEEN  // v3.95.1 FRONT: the others as they are drawn: of them the track's first joint is known, here with a body over and under it
            for (g_lanSeen.n = j = 0; j < 6; ++j) for (c = -3; c <= 3 && p->o[j][0] == p->o[j][0]; ++c)
                if (hypotf(p->o[j][0] - g_lan.feet[0], p->o[j][2] - g_lan.feet[2]) < 250) memcpy(g_lanSeen.p[g_lanSeen.n], p->o[j], 12), g_lanSeen.p[g_lanSeen.n++][1] += 30 * c;
            g_lanSeen.frame = g_fxFrame, Next(1);
#endif
            {
                const float x = g_drkCarry.p[0] - g_lan.feet[0], z = g_drkCarry.p[2] - g_lan.feet[2];
                face += x * sinf(g_lan.yaw) + z * cosf(g_lan.yaw) > 80;
                for (j = 0; j < 6; ++j) if (fabsf(p->o[j][1] - g_drkCarry.p[1]) < 120) s_in += hypotf(p->o[j][0] - g_drkCarry.p[0], p->o[j][2] - g_drkCarry.p[2]) < 25;
            }
            for (c = 0; c < 3; ++c) t[c] = g_drkCarry.p[c] - .5f * (p->b[2][c] + p->b[5][c]);
            hip += hypotf(t[0], t[2]) < 186 && fabsf(t[1]) < 110;  // (nearer to his face where somebody is before him; 125, and up to 60 with a head bent forward)
            for (c = 0; c < 3; ++c) t[c] = p->eye[c] + 300 * p->fwd[c];
            look += Reached(t), low += Reached(t) < .1f;
            for (j = 0; j < 6; ++j) if (p->o[j][0] == p->o[j][0]) { const float r = Reached(p->o[j]); other += r, ++m; if (first < 0) first = r; }
        }
        CK(on == q[2] && hip == on, "scene %X: the lantern burns in %d of %d pictures, with him in %d", q[0], on, q[2], hip);
        s_face += face;
        printf("  scene %2X (%X): lit in %2d of %d; the light where the camera looks %.2f on average, under a tenth in %2d; on the others %.2f\n", q[0], q[1], on, q[2], on ? look / on : 0, low, m ? other / m : 0);
        dark += low;
        if (q[0] == 2) CK(first > .5f, "scene 2, the first shot: Cynthia, ten steps from him, stands in its light: %.2f", first);
    }
    fclose(h);
    printf("  the 60 scenes: before his body in %d of 3600 pictures, inside another figure in %d, does not reach what the camera looks at in %d\n", s_face, s_in, dark);
    CK(s_face > 3300, "the flame is before his body in %d of 3600", s_face);
    CK(s_in <= 5, "the flame is inside another figure in %d pictures (v3.95.0: 5)", s_in);
    CK(dark < 260, "pictures in which the light does not reach what the camera looks at: %d of 3600 (v3.93: 461)", dark);
    D(0xFD5C20) = 0, D(0x10774B4) = 0, D(0x10774A8) = 0, Next(1);
}
// v3.95.1 FRONT: somebody stands where the flame would hang; what is in her hand passes through it; the light on herself
static void TestBefore(void)
{
#ifdef LAN_SEEN
    static __declspec(align(16)) BYTE file[2][0x200];
    static float bone[20][16], rod[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
    float *const at = F(0x10A0F60), p[3], d;
    const DWORD wasHeld = D(0x10A0F20 + 0x340);
    LanCap c;
    int i;
    g_lanFlick = 0, Lit(), Next(3);
    CK(g_drkCarry.her == LAN_HER, "she is lit like anybody before the flame: %f", g_drkCarry.her);
    // a monster of 20 joints 110 before her, a little to the lantern's side
    D(file[0] + 12) = 20, NewModel(1, at[0] - 40, at[1], at[2] + 110), D(g_mod[1] + 0xB4) = (DWORD)(ULONG_PTR)file[0], D(g_mod[1] + 0xC0) = (DWORD)(ULONG_PTR)bone;
    for (i = 0; i < 20; ++i) bone[i][12] = at[0] - 40, bone[i][13] = at[1] - 15 * i, bone[i][14] = at[2] + 110;
    d = hypotf(g_drkCarry.p[0] - bone[0][12], g_drkCarry.p[2] - bone[0][14]);
    CK(d < 15, "the flame would be inside it: %f", d);
    for (i = 0; i < 40; ++i) LanSeen(g_mod[1]), Sleep(16), Next(1);
    for (d = 999, i = 0; i < 20; ++i) { const float x = g_drkCarry.p[0] - bone[i][12], y = g_drkCarry.p[1] - bone[i][13], z = g_drkCarry.p[2] - bone[i][14], q = sqrtf(x * x + y * y + z * z); d = q < d ? q : d; }
    CK(g_lanSeen.n >= 15 && d > 24 && AtHer(), "it keeps clear of the monster: %f (%d joints)", d, g_lanSeen.n);
    for (i = 0; i < 60; ++i) Sleep(16), Next(1);
    CK(!g_lan.pick && hypotf(g_drkCarry.p[0] - bone[0][12], g_drkCarry.p[2] - bone[0][14]) < 15, "it is gone: before her again");
    // a rod in her hand, right through the flame
    D(file[1] + 12) = 1, D(file[1] + 0x60) = 0x100;
    for (i = 0; i < 8; ++i) F(file[1] + 0x100)[4 * i] = i & 1 ? 2.0f : -2.0f, F(file[1] + 0x100)[4 * i + 1] = i & 2 ? 2.0f : -2.0f, F(file[1] + 0x100)[4 * i + 2] = i & 4 ? 130.0f : 0.0f;
    rod[12] = g_drkCarry.p[0] + 1, rod[13] = g_drkCarry.p[1], rod[14] = g_drkCarry.p[2] - 60;
    NewModel(2, 0, 0, 0), D(g_mod[2] + 0xB4) = (DWORD)(ULONG_PTR)file[1], D(g_mod[2] + 0xC0) = (DWORD)(ULONG_PTR)rod;
    CK(LanHeld(g_mod[2], &c) && fabsf(c.a[2] - rod[14]) < .1f && fabsf(c.b[2] - rod[14] - 130) < .1f && c.r == 8, "the rod: %f .. %f, %f", c.a[2], c.b[2], c.r);
    D(0x10A0F20 + 0x340) = (DWORD)(ULONG_PTR)g_mod[2], LanFlame(p);
    CK(hypotf(p[0] - rod[12], p[1] - rod[13]) > 7.9f && hypotf(p[0] - g_drkCarry.p[0], p[2] - g_drkCarry.p[2]) < 12, "the shadows' light is moved out of it: %f %f", p[0] - rod[12], p[1] - rod[13]);
    D(0x10A0F20 + 0x340) = wasHeld, g_lanSeen.n = 0, NewModel(1, 0, 0, 0), NewModel(2, 0, 0, 0);
#else
    CK(0, "the flame knows nobody before her");
#endif
}
// ... and in Pitch Black a scene's figures and doors are lit where they stand: their models stay at 0 0 0, the tracks move the bones
static void TestPlace(void)
{
#ifdef LAN_MARK
    static __declspec(align(16)) BYTE file[2][0x200];
    const float *p;
    int i;
    D(0xFD5C20) = 1, Figure(0, 0x12D), Figure(1, 0x258), Stand(0, -2100, -10755, .5f), Drawn(0);
    D(0x10774A8) = 2, D(0x10774B4) = 3, D(g_smod[0] + 0xB4) = (DWORD)(ULONG_PTR)file[0], D(g_smod[1] + 0xB4) = (DWORD)(ULONG_PTR)file[1];
    D(file[0] + 12) = 24, D(file[1] + 12) = 1, D(file[1] + 0x60) = 0x100;
    for (i = 0; i < 8; ++i) F(file[1] + 0x100)[4 * i] = i & 1 ? 0.0f : -425.0f, F(file[1] + 0x100)[4 * i + 1] = i & 2 ? 167.0f : -7.0f, F(file[1] + 0x100)[4 * i + 2] = i & 4 ? 86.0f : -87.0f;
    memset(g_smat[1], 0, 64), g_smat[1][0][0] = g_smat[1][0][5] = g_smat[1][0][10] = g_smat[1][0][15] = 1, g_smat[1][0][12] = -560, g_smat[1][0][13] = -423, g_smat[1][0][14] = -4904;
    memset((void *)0x12E73A0, 0, 16);
    p = DrbPlace(g_smod[0]); CK(fabsf(p[0] + 2100) < 1 && fabsf(p[1] + 10) < 1 && fabsf(p[2] + 10755) < 1, "a person: over the feet: %f %f %f", p[0], p[1], p[2]);
    p = DrbPlace(g_smod[1]); CK(fabsf(p[0] + 772.5f) < 1 && fabsf(p[1] - DRB_MID + 343) < 1 && fabsf(p[2] + 4904.5f) < 1, "a door: its middle, not its hinge: %f %f %f", p[0], p[1], p[2]);
    CK(DrbPlace(g_mod[0]) == (const float *)0x12E73A0, "a model that is not the scene's: as the game says");
    D(0xFD5C20) = 0; CK(DrbPlace(g_smod[0]) == (const float *)0x12E73A0, "play: as the game says"); D(0xFD5C20) = 1;
    g_drkNow = kDsLook[DS_PITCH], g_drkCarry.on = 1, g_drkCarry.p[0] = -2500, g_drkCarry.p[1] = -150, g_drkCarry.p[2] = -10600, g_drkCarry.r = 1300, g_drkF.act = 1, g_drkF.frame = g_fxFrame, g_lanShIn = 7;
    CK(LanTake(g_smod[0]) == 1 && *(void **)0xF2A850 == (void *)g_lanLight, "Pitch Black: her companion throws a shadow from the lantern");
    LanLenBack(), LanShApply();
    D(0xFD5C20) = 0, D(0x10774B4) = 0, D(0x10774A8) = 0, D(0xFD5A90) = 5, g_lanBad = 0, g_drkNow = kDsLook[DS_HIGH], Next(1);
#else
    CK(0, "no place of a scene's figure");
#endif
}
// v3.92 JOIN913: a being is played: the lantern hangs at Henry's hip, inside its body. It is lit as the one who carries it and throws no shadow from it
static void TestPlayed(void)
{
    static __declspec(align(16)) BYTE play[0x120], task[0x430], work[0x80], rec[0x40], mesh[0x20];
    const DWORD room = 0x12E5A80;
    int figs;
    LightAt(0, 100, -300, 400, 1000, 0);
    NewModel(0, 100, 0, 50), NewModel(2, 110, 0, 60), NewModel(3, 110, 0, 60);
    D(g_mod[3] + 0x50) = (DWORD)(ULONG_PTR)g_mod[2];  // (a part that hangs on the being)
    D(play) = 1, D(play + 4) = (DWORD)(ULONG_PTR)task, D(task + 0x408) = (DWORD)(ULONG_PTR)work, D(task + 0x41C) = (DWORD)(ULONG_PTR)rec, D(rec + 0x2C) = 77;
    D(work + 0x30) = (DWORD)(ULONG_PTR)g_mod[2], g_paMeWork = work, g_paMeId = 77;
    D(0xFD5A90) = 5, ((BYTE *)(ULONG_PTR)0x1091AD0)[0x19] = 1, D(0x699C30) = 0;
    g_drkNow = kDsLook[DS_PITCH], g_drkLevel = DS_PITCH, g_drkF.n = 0, LanRow(LAN_LONG), Lit();
    CK(!PaIsMyModel(g_mod[2]) && !PaIsMyModel(NULL) && !DrbIsPlayer(g_mod[2]), "nobody is played: an enemy like any other");
    Shadow(2); CK(g_volLight == (DWORD)(ULONG_PTR)g_lanLight, "nobody is played: its shadow from the lantern (%lX)", g_volLight);
    g_paPlay = play;
    CK(PaIsMyModel(g_mod[2]) && PaIsMyModel(g_mod[3]) && !PaIsMyModel(g_mod[0]) && !PaIsMyModel(NULL), "its body and what hangs on it, nobody else's");
    CK(DrbIsPlayer(g_mod[2]) && DrbIsPlayer(g_mod[3]) && DrbIsPlayer(g_mod[0]), "lit as the one who carries the lantern");
    Shadow(2); CK(g_volLight == 0, "Pitch Black: no shadow from a flame inside its own body (%lX)", g_volLight);
    Shadow(3); CK(g_volLight == 0, "nor from what hangs on it (%lX)", g_volLight);
    g_drkNow = kDsLook[DS_HIGH], Shadow(2); CK(g_volLight == room, "High: the lamps' shadow, as any figure's (%lX)", g_volLight);
    // the lantern's own light pass writes the figures down that throw one from the lantern
    D(mesh) = 0x0FC07000, D(mesh + 0x14) = 1, D(g_mod[2] + 0xD4) = (DWORD)(ULONG_PTR)mesh, D(g_mod[2] + 0xD8) = (DWORD)(ULONG_PTR)g_mats, D(g_mod[2] + 0xDC) = 0;
    g_drkCarryOut = 1, g_lpa.frame = g_fxFrame, g_lpa.passed = g_fxFrame - 1, g_lpa.figs = 0;
    CK(LpaOwed(), "(the pass is at work)");
    LanTake(g_mod[2]), figs = g_lpa.figs; CK(figs == 0, "the light pass: not written down (%d)", figs);
    g_paPlay = NULL, F(0x12E73A0)[0] = 110, F(0x12E73A0)[1] = 0, F(0x12E73A0)[2] = 60;
    LanTake(g_mod[2]), figs = g_lpa.figs; CK(figs == 1, "nobody is played: written down (%d)", figs);
    g_drkCarryOut = 0, g_lpa.frame = -1, g_lpa.figs = 0;
    // a made one, before the block has noted it; another task under the old address; a work without a body
    g_paPlay = play, D(play + 4) = 0, g_paBorn = task; CK(PaIsMyModel(g_mod[2]), "made a moment ago");
    g_paBorn = NULL; CK(!PaIsMyModel(g_mod[2]), "nobody yet");
    D(play + 4) = (DWORD)(ULONG_PTR)task, g_paMeId = 78; CK(!PaIsMyModel(g_mod[2]), "another enemy at the old address"); g_paMeId = 77;
    D(work + 0x30) = 0; CK(!PaIsMyModel(g_mod[2]) && !PaIsMyModel(NULL), "a being without a body");
    g_paPlay = NULL, g_paMeWork = NULL, g_paMeId = 0;
}
static void TestFault(void)
{
    g_drkNow = kDsLook[DS_HIGH], g_drkF.n = 0, D(0xFD5A90) = 5, LanRow(LAN_LONG), Lit();
    D(g_mod[0] + 0xC0) = 0xFFFF0000u;  // her bones cannot be read
    Shadow(0);
    CK(g_lanShOff && g_volLight == 0x12E5A80 && *F(0xF2A86C) == 2000, "a fault: the game's light and length, off for the session (%lX, %f)", g_volLight, *F(0xF2A86C));
    FxrSet(FXR_LANT, 0, 1); CK(StockSites() && !g_lanShIn, "and the bytes are back at the next change");
    FxrSet(FXR_LANT, 1, 1); CK(StockSites(), "for good");
    g_lanFault = g_lanBad = 0, Lit(), Next(3); CK(!g_lanFault && !g_drkCarry.on, "the light itself: dark while her place cannot be read (%d)", g_lanBad);
    Next(LAN_BAD_MAX); CK(g_lanFault && !g_drkCarry.on && FxrGet(FXR_LANT) == 1 && !g_drkFault, "ten times: out for the session, not the darkness");
}
static int LoadExe(void)
{
    static BYTE b[8 << 20];
    FILE *h = fopen("sh4.exe", "rb");
    size_t n;
    unsigned pe, i;
    if (!h) return 0;
    n = fread(b, 1, sizeof b, h), fclose(h);
    pe = *(unsigned *)(b + 0x3C);
    for (i = 0; n && i < *(unsigned short *)(b + pe + 6); ++i) {
        const unsigned *s = (const unsigned *)(b + pe + 24 + *(unsigned short *)(b + pe + 20) + 40 * i + 8);
        if (s[1] < 0x1000000) memcpy((void *)(ULONG_PTR)(0x400000 + s[1]), b + s[3], s[2] < s[0] || !s[0] ? s[2] : s[0]);
    }
    return n > 0;
}

int main(int argc, char **argv)
{
    if (argc < 2 || strcmp(argv[1], "child")) {
        int tries;
        for (tries = 0; tries < 20; ++tries) {
            char exe[MAX_PATH], cmd[MAX_PATH + 32];
            STARTUPINFOA si = { sizeof si };
            PROCESS_INFORMATION pi;
            DWORD rc = 1;
            GetModuleFileNameA(NULL, exe, sizeof exe);
            sprintf_s(cmd, sizeof cmd, "\"%s\" child", exe);
            if (!CreateProcessA(exe, cmd, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi)) return printf("cannot start myself\n"), 1;
            if (!VirtualAllocEx(pi.hProcess, (void *)0x400000, 0x1000000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)) {
                TerminateProcess(pi.hProcess, 9); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); continue;
            }
            ResumeThread(pi.hThread);
            WaitForSingleObject(pi.hProcess, 120000);
            GetExitCodeProcess(pi.hProcess, &rc);
            CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
            if (rc != 0 && rc != 1) printf("dark_row_test: the child ended with %08lX\n", rc);
            return (int)rc;
        }
        return printf("the block at 0x400000 is not free\n"), 1;
    }
    setvbuf(stdout, NULL, _IONBF, 0);
    if (!LoadExe()) return printf("the stock exe is not there\n"), 1;
    {
        static const BYTE place[] = { 0x8B, 0x48, 0x10, 0x89, 0x0F, 0x8B, 0x48, 0x14, 0x89, 0x4F, 0x04, 0x8B, 0x48, 0x18, 0x89, 0x4F, 0x08, 0xC7, 0x47, 0x0C, 0, 0, 0x80, 0x3F, 0xC3 };
        BYTE comp[] = { 0xFF, 0x05, 0, 0, 0, 0, 0x5E, 0x83, 0xC4, 0x3C, 0xC3 }, jmp[5] = { 0xE9 };
        const DWORD at = (DWORD)(ULONG_PTR)&g_comps, rel = (DWORD)(ULONG_PTR)Volume - 0x424E85;
        memcpy((void *)0x55C090, place, sizeof place), memcpy(comp + 2, &at, 4), memcpy((void *)0x55F757, comp, sizeof comp);
        memcpy(jmp + 1, &rel, 4), memcpy((void *)0x424E80, jmp, 5);
        ((void(__cdecl *)(void))0x402400)();
    }
    strcpy_s(g_iniPath, sizeof g_iniPath, "X:\\none\\SH4Refined.ini");
    if (!g_fxQf.QuadPart) QueryPerformanceFrequency(&g_fxQf);
    *(int *)(g_skel + 0x14) = 30, g_ppResetHook = 1, g_ppOn = 1, g_drkIn = 3;
    D(0xFD5A90) = 5, D(0xFD5A94) = 1, F(0x10A0F60)[0] = 100, F(0x10A0F60)[1] = 0, F(0x10A0F60)[2] = 50, *F(0xF2A86C) = 2000;
    Body(24), NewModel(0, 100, 0, 50), D(P + 0x1B0) = (DWORD)(ULONG_PTR)g_mod[0];
    MfRowsInit();
    D(0xFD6C78) = 1;  // the room is drawn
    TestRow();
    TestBars();
    TestShadowsRow();  // v3.112.0 LSH
    TestLight();
    TestShadow();
    TestDraw();
    TestDoor();
    TestCutscene(); TestScenes(); TestPlace(); TestBefore();
    TestPlayed(), TestFault();
    printf("lantern_test: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
