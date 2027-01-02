// dark_row_test.c: v3.91 DROW: the Darkness row drives the true darkness (dark.inc). The whole mod source is compiled in; SH4Refined.ini is a
// list in memory, the game's memory 0x400000..0x1400000 a blank block (the program starts itself a second time to get it, as menurows_test
// does). Checks: the row's five words and one key, the move from the old key, the drawing follows the row, the grey reason without the post
// effects, presets and undo records with the old key, the pause picture that has the darkness in it. The game is never touched.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
static BOOL TestWpps(const char *sect, const char *key, const char *val, const char *path);
static DWORD TestGpps(const char *sect, const char *key, const char *def, char *out, DWORD n, const char *path);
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

static const char *const kStep[6] = { "Off", "Low", "Medium", "High", "Ultra", "Pitch Black" };  // v3.91 PITCH: + the last

static int Is(int id, const char *s) { BYTE b[128]; Encode(b, sizeof b, s); return !memcmp(MsgText(id), b, strlen(s) + 4); }
static void TestRow(void)
{
    static const struct { const char *old, *now; int step; } kMove[] = {
        { "Off", "Off", 0 }, { "Low", "Low", DS_LOW }, { "High", "Medium", DS_MEDIUM }, { "Pitch Black", "Ultra", DS_ULTRA }, { "pitch black", "Ultra", DS_ULTRA }, { "nonsense", "Off", 0 }, { NULL, "Off", 0 } };
    int i;
    CK(FXR_DARK_N == 21, "steps of 5 %% (%d)", FXR_DARK_N);
    for (i = 0; i < 6 && i < FXR_DARK_N; ++i) CK(!strcmp(kFxrWords[FXR_DARK][i * DS_WAS], kStep[i]), "word %d: %s", i, kFxrWords[FXR_DARK][i * DS_WAS]);
    CK(!strcmp(kFxrKey[FXR_DARK], "DarkLevel"), "the row's key: %s", kFxrKey[FXR_DARK]);
    for (i = 0; i < (int)(sizeof kMove / sizeof kMove[0]); ++i) {  // a first start with the old row's word
        SetKey("DarkLevel", NULL), SetKey("Darkness", kMove[i].old), g_fxrRead = 0, g_fxr[FXR_DARK] = 0;
        CK(FxrDark() == kMove[i].step && !strcmp(Ini("DarkLevel"), kMove[i].now), "old %s: row %d, DarkLevel=%s", kMove[i].old ? kMove[i].old : "(none)", FxrDark(), Ini("DarkLevel"));
        CK(!strcmp(Ini("Darkness"), kMove[i].old ? kMove[i].old : "(none)"), "the old key stays as it was: %s", Ini("Darkness"));
    }
    SetKey("DarkLevel", "Low"), SetKey("Darkness", "Pitch Black"), g_fxrRead = 0;
    CK(FxrDark() == DS_LOW && !strcmp(Ini("DarkLevel"), "Low"), "DarkLevel wins: %d", FxrDark());
    g_iniFallback = 1, SetKey("DarkLevel", NULL), SetKey("Darkness", "High"), g_fxrRead = 0;
    CK(FxrDark() == DS_MEDIUM && !strcmp(Ini("DarkLevel"), "(none)"), "an ini that cannot be written: moved for this start, nothing written (%d)", FxrDark());
    g_iniFallback = 0;
}
static void TestDraw(void)  // the row drives dark.inc
{
    int i;
    const MfRow *r = NULL;
    SetKey("Darkness", "Off"), SetKey("DarkLevel", "Off"), g_fxrRead = 0, g_drkRefused = 0;
    for (i = DS_PITCH; i >= 0; --i) {
        char pc[8];
        sprintf_s(pc, sizeof pc, "%d%%", 5 * i);
        FxrSet(FXR_DARK, i, 1);
        CK((int)g_drkLevel == i && !strcmp(Ini("DarkLevel"), i % DS_WAS ? pc : kStep[i / DS_WAS]), "row %d: the drawing %d, DarkLevel=%s", i, (int)g_drkLevel, Ini("DarkLevel"));
        g_drkRefused = 0;
    }
    CK(!strcmp(Ini("Darkness"), "Off"), "the old key is never written by the row: %s", Ini("Darkness"));
    // v3.91 PITCH: the last step: written as two words, read back in any case; Options shows its name and its line
    SetKey("DarkLevel", "pitch black"), g_fxrRead = 0;
    CK(FxrDark() == DS_PITCH && !strcmp(Ini("DarkLevel"), "pitch black"), "DarkLevel=pitch black: row %d", FxrDark());
    SetKey("DarkLevel", "PitchBlack"), DrkReadIni(0);
    CK(FxrDark() == DS_PITCH && (int)g_drkLevel == DS_PITCH, "an edit to PitchBlack: %d, %d", FxrDark(), (int)g_drkLevel); g_drkRefused = 0;
    FxrIdsMake(), i = FxrRowDesc(FXR_DARK);
    CK(i == MSG_BAR0 + 3 && g_fxrIds[FXR_DARK][0] == MSG_BAR0 && g_fxrIds[FXR_DARK][DS_PITCH] == MSG_BAR0 && Is(i, "100 %: only your own light, like a candle.") && Is(MSG_BAR0, "100 %"), "its own number and line in Options");
    CK(strstr(OLW_BAR_DARK_PITCH, "only your own light") && strlen(OLW_BAR_DARK_PITCH) <= 68, "says what is left");
    SetKey("DarkLevel", "High"), DrkReadIni(0);
    CK(FxrDark() == DS_HIGH && (int)g_drkLevel == DS_HIGH, "an edit of the ini: the row follows (%d, %d)", FxrDark(), (int)g_drkLevel);
    for (i = 0; i < MfRowCount(MFP_PICTURE); ++i)
        if (!strcmp(MfRowAt(MFP_PICTURE, i)->label, "Darkness")) r = MfRowAt(MFP_PICTURE, i);
    CK(r != NULL, "the floating menu has the row");
    if (r) {
        g_drkRefused = 0;
        r->set(r->arg, 80.0f, 1);
        CK(r->get(r->arg) == 80.0f && (int)g_drkLevel == DS_ULTRA, "the floating menu's row is live (%.0f, %d)", r->get(r->arg), (int)g_drkLevel);
        CK(strlen(r->help) <= 60, "help: %s", r->help);
        r->set(r->arg, 35.0f, 1);
        CK(r->kind == MF_BAR && r->lo == 0 && r->hi == 100 && r->step == 5 && r->get(r->arg) == 35.0f && (int)g_drkLevel == 7 && !strcmp(Ini("DarkLevel"), "35%"), "between two old steps (%.0f, %s)", r->get(r->arg), Ini("DarkLevel"));
        r->set(r->arg, 300.0f, 0), r->set(r->arg, 100.0f, 1);  // v3.91 PITCH
        CK(r->get(r->arg) == 100.0f && (int)g_drkLevel == DS_PITCH && !strcmp(Ini("DarkLevel"), "Pitch Black"), "the floating menu's last value (%.0f, %s)", r->get(r->arg), Ini("DarkLevel")); g_drkRefused = 0;
        r->set(r->arg, 0.0f, 1);
    }
}
static void TestGrey(void)
{
    const char *w;
    SetKey("DarkLevel", "Off"), g_fxrRead = 0, g_drkLevel = 0, g_drkRefused = g_drkFault = 0;
    g_ppResetHook = 0, g_ppOn = 0;  // PostEffects=0: PpInstall returns before both
    DrkInstall();
    w = FxrFogWhy(FXR_DARK);
    CK(w && strstr(w, "PostEffects=0") && strlen(w) <= 40, "PostEffects=0: the row is grey with its reason (%s)", w ? w : "(not grey)");
    CK(FxrRowOfFn((DWORD)(ULONG_PTR)FxrIn0) == FXR_DARK, "Options greys the row too");
    g_ppResetHook = 1, g_ppOn = 1;
    CK(!FxrFogWhy(FXR_DARK), "with the post effects: not grey");
}
static void TestPreset(void)
{
    static const char kOld[] = "[ScreenEffects]\r\nDarkness=High\r\n";
    static const char kPitch[] = "[ScreenEffects]\r\nDarkLevel=Pitch Black\r\n";  // v3.91 PITCH
    static const char kBoth[] = "[ScreenEffects]\r\nDarkness=Pitch Black\r\nDarkLevel=Low\r\n";
    static char undo[4000], path[MAX_PATH], dir[MAX_PATH], tmp[MAX_PATH];
    static PsFile pf;
    const char *cur[4];
    int k, len;
    SetKey("Darkness", "Off"), SetKey("DarkLevel", "Off");
    PsApplyCore("", "t", "the preset \"t\"", "", NULL, "test", kOld, (unsigned)strlen(kOld), 0);
    CK(!strcmp(Ini("DarkLevel"), "Medium") && !strcmp(Ini("Darkness"), "Off"), "a preset of v3.90: DarkLevel=%s, Darkness=%s", Ini("DarkLevel"), Ini("Darkness"));
    PsUndoApply("t", "test");
    CK(!strcmp(Ini("DarkLevel"), "Off"), "... and undone: %s", Ini("DarkLevel"));
    PsApplyCore("", "t", "the preset \"t\"", "", NULL, "test", kBoth, (unsigned)strlen(kBoth), 0);
    CK(!strcmp(Ini("DarkLevel"), "Low") && !strcmp(Ini("Darkness"), "Off"), "a file for both versions: DarkLevel=%s, Darkness=%s", Ini("DarkLevel"), Ini("Darkness"));
    PsUndoApply("t", "test");
    PsApplyCore("", "t", "the preset \"t\"", "", NULL, "test", kPitch, (unsigned)strlen(kPitch), 0);
    CK(!strcmp(Ini("DarkLevel"), "Pitch Black") && !strcmp(Ini("Darkness"), "Off"), "a preset with the last step: DarkLevel=%s", Ini("DarkLevel"));
    PsUndoApply("t", "test");
    CK(!strcmp(Ini("DarkLevel"), "Off"), "... and undone: %s", Ini("DarkLevel"));
    {   // v4.7.0 BARS: a percent in a preset, and the Lantern of v4.6
        static const char kPct[] = "[ScreenEffects]\r\nDarkLevel=45%\r\nLantern=Long\r\n", kNew[] = "[ScreenEffects]\r\nDarkLevel=40%\r\nLantern=Short\r\nLanternRange=9.5\r\n";
        SetKey("Lantern", "Off"), SetKey("LanternRange", NULL);
        PsApplyCore("", "t", "the preset \"t\"", "", NULL, "test", kPct, (unsigned)strlen(kPct), 0);
        CK(!strcmp(Ini("DarkLevel"), "45%") && !strcmp(Ini("Lantern"), "On") && !strcmp(Ini("LanternRange"), "7"), "a preset: %s, %s, %s", Ini("DarkLevel"), Ini("Lantern"), Ini("LanternRange"));
        PsUndoApply("t", "test");
        CK(!strcmp(Ini("DarkLevel"), "Off") && !strcmp(Ini("Lantern"), "Off") && !strcmp(Ini("LanternRange"), "(none)"), "... and undone: %s, %s, %s", Ini("DarkLevel"), Ini("Lantern"), Ini("LanternRange"));
        PsApplyCore("", "t", "the preset \"t\"", "", NULL, "test", kNew, (unsigned)strlen(kNew), 0);
        CK(!strcmp(Ini("DarkLevel"), "40%") && !strcmp(Ini("Lantern"), "On") && !strcmp(Ini("LanternRange"), "9.5"), "its own range wins: %s, %s, %s", Ini("DarkLevel"), Ini("Lantern"), Ini("LanternRange"));
        PsUndoApply("t", "test");
    }
    for (k = 0; k < 2; ++k) {  // an undo record v3.90 wrote: the key was there (Off), or was not
        SetKey("Darkness", "High"), SetKey("DarkLevel", "Medium");
        PsParse(kOld, strlen(kOld), &pf, NULL, NULL);
        cur[0] = k ? NULL : "Off";
        len = PsUndoTextFR(&pf, cur, "", NULL, NULL, undo, sizeof undo);
        CK(len > 0 && PsOwnDir(dir, sizeof dir) && PsEnsureDir(dir) && PsUndoPlace(path, sizeof path, 0, 0) && PsUndoPlace(tmp, sizeof tmp, 1, 0) &&
           PsEnsureParent(path) && PsWriteFile(path, tmp, undo, (DWORD)len, 1) == 1, "the old record is written (%d)", len);
        PsUndoApply("t", "test");
        CK(!strcmp(Ini("DarkLevel"), "Off"), "an old record (%s): DarkLevel=%s", k ? "no key before" : "Off before", Ini("DarkLevel"));
        CK(!k || !strcmp(Ini("Darkness"), "(none)"), "... the key that was not there is removed: %s", Ini("Darkness"));
    }
}
#ifdef OLW_DARK_NOPOST  // (names that came with the change: the rest of this test also builds on the tree without it)
static void TestPicture(void)
{
    g_ppOn = 1, g_fxPausePicSeq = 7, g_drkF.act = 1;
    PpSceneB(1);
    CK(PvPicDark(), "the pause picture taken from a darkened picture is noted");
    g_fxPausePicSeq = 8;
    CK(!PvPicDark(), "another pause picture is not");
    g_drkF.act = 0;
    PpSceneB(1);
    CK(!PvPicDark(), "a picture without darkness is not");
}
#endif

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
    memset((void *)0x401000, 0xC3, 0x1BE000);
    {   // a folder of this test for the preset undo record
        char *s;
        GetModuleFileNameA(NULL, g_dir, sizeof g_dir);
        s = strrchr(g_dir, '\\');
        if (s) s[1] = 0;
        strcat_s(g_dir, sizeof g_dir, "drow\\");
        CreateDirectoryA(g_dir, NULL);
    }
    strcpy_s(g_iniPath, sizeof g_iniPath, "X:\\none\\SH4Refined.ini");
    MfRowsInit();
    TestRow();
    TestDraw();
    TestGrey();
    TestPreset();
#ifdef OLW_DARK_NOPOST
    TestPicture();
#endif
    printf("dark_row_test: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
