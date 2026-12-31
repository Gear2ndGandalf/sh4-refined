// rows391_test.c: v3.91 ROWS: the 29 rows that came from Options into the floating menu. The whole mod source is compiled in with the REAL
// row inputs and setters (menurows_test.c's set-up: the ini is memory, the game's block is blank; the pad says "Right" on every call).
// For each row: the menu writes the same [section] key=text as the Options row, shows the same words in the same order, and reads what
// Options set. Game-byte rows compare the byte. Then the grey reasons, the two volume calls and Menu Size under the pointer. Names no
// new symbol of the mod, so it compiles on the base and fails there.
#define main MenuRowsMain
#include "menurows_test.c"
#undef main

static void Stub(DWORD at, DWORD eax)  // mov eax, imm32; ret
{
    BYTE *p = (BYTE *)(ULONG_PTR)at;
    p[0] = 0xB8, *(DWORD *)(p + 1) = eax, p[5] = 0xC3;
}
static float f_vol[2];
static int f_volN[2];
static void Volume(DWORD at, int k)  // inc dword [n]; mov eax, [esp+4]; mov [v], eax; ret
{
    BYTE *p = (BYTE *)(ULONG_PTR)at;
    p[0] = 0xFF, p[1] = 0x05, *(DWORD *)(p + 2) = (DWORD)(ULONG_PTR)&f_volN[k];
    p[6] = 0x8B, p[7] = 0x44, p[8] = 0x24, p[9] = 0x04;
    p[10] = 0xA3, *(DWORD *)(p + 11) = (DWORD)(ULONG_PTR)&f_vol[k], p[15] = 0xC3;
}
static const MfRow *Row(int page, const char *label)
{
    int i;
    MfPageBuild(page);
    for (i = 0; i < MfRowCount(page); ++i)
        if (!strcmp(MfRowAt(page, i)->label, label) && MfRowAt(page, i)->kind != MF_HEAD) return MfRowAt(page, i);
    CK(0, "no row %s on tab %d", label, page);
    return NULL;
}
static void LensR(void) { FxrIn6(NULL, 5); }
static void LensStrR(void) { FxrIn7(NULL, 3); }
static void CopiesR(void) { GpInCopies(NULL, 4); }
static void ReviveR(void) { GpInRevive(NULL, 3); }
static void ObR(void) { ObRowIn(NULL, 2); }
static void ObRevR(void) { ObRevRowIn(NULL, 3); }
static void InclR(void) { RzInR302(NULL, 2); }
static void SiteR(void) { RzlInGhosts(NULL, 2); }
static void OneR(void) { RzInOneWpn(NULL, 2); }
static void LimR(void) { RzInLimits(NULL, 2); }
static void OutfitR(void) { RzlInOutfit(NULL, 2); }
static void RerollR(void) { RzInPerVisit(NULL, 3); }
static void ZoomR(void) { CamRefreshRows(); CamPauseStep(CAMR_WALL, 1, 1); }
static void MarginR(void) { CamRefreshRows(); CamPauseStep(CAMR_MARGIN, 1, 1); }
static void TypeR(void) { FxIn1(NULL, 6); }
static void ColourR(void) { FxIn2(NULL, 8); }
static void PlaceR(void) { HbxRowIn(HBX_PLACE); }
static void WidthR(void) { SndWidthIn(NULL, 11); }
static void RevR(void) { SndRevIn(NULL, 3); }
static void EdgeR(void) { SubIn2(NULL, 4); }
static void BoxR(void) { SubIn3(NULL, 3); }
static void AnalogR(void) { OmIn(NULL, 2); }
static void DurR(void) { SkInDur(NULL, 5); }
static void CoolR(void) { SkInCool(NULL, 5); }

typedef struct {
    int page; const char *label, *sect, *key; void (*right)(void);
    int n; const char *const *word, *const *ini;  // in the order shown; word NULL = a switch or a number, ini NULL = the number itself
} Case;
static const char *const kOff[] = { "Off", "On" }, *const k01[] = { "0", "1" };
static const char *const kRevW[] = { "Hidden", "Shown", "Ghostly" };
static const char *const kEchoW[] = { "Off", "On", "Strong" };  // v3.119.0 REVSTR
static const char *const kCopI[] = { "Off", "x2", "x3", "x4" }, *const kBackI[] = { "Off", "By Room", "By World" };
static const char *const kLimW[] = { "Off", "Safe" };
static const char *const kOutW[] = { "Off", "Random" };
static const char *const kRerollW[] = { "Off", "By World", "By Room" }, *const kRerollI[] = { "Off", "By World", "By Room" };
static const char *const kPlaceW[] = { "Enemy", "HUD" };
static const char *const kEdgeW[] = { "None", "Shadow", "Outline", "Both" }, *const kEdgeI[] = { "None", "Shadow", "Outline", "Outline+Shadow" };
static const char *const kBoxW[] = { "None", "Translucent", "Solid" };

static void Walk391(const Case *c)
{
    const MfRow *r = Row(c->page, c->label);
    char want[32], w[64];
    int i, p, count;
    if (!r) return;
    count = r->kind == MF_CHOICE ? r->count : (int)((r->hi - r->lo) / r->step + 1.5f);
    if (c->n) CK(count == c->n, "%s: %d values, wanted %d", c->label, count, c->n);
    g_expSect = c->sect, g_expKey = c->key;
    // the floating menu: every value writes the key's text and shows its word
    for (p = 0; p < count; ++p) {
        const float v = r->lo + r->step * (float)p;
        if (c->ini) strcpy_s(want, sizeof want, c->ini[p]); else sprintf_s(want, sizeof want, "%d", (int)v);
        g_wVal[0] = 0;
        r->set(r->arg, v, 1);
        CK(!strcmp(g_wVal, want), "%s: value %g wrote [%s] %s=%s, wanted %s", c->label, v, c->sect, c->key, g_wVal, want);
        CK(r->get(r->arg) == v, "%s: set %g reads %g", c->label, v, r->get(r->arg));
        if (c->word) {
            strcpy_s(w, sizeof w, r->names ? r->names[p] : "-");
            CK(!strcmp(w, c->word[p]), "%s: place %d shows %s, wanted %s", c->label, p, w, c->word[p]);
        }
    }
    // Options: Right through every value; the menu reads it and the text is the same
    r->set(r->arg, r->lo, 1);
    for (i = 1; i <= count; ++i) {
        const float v = r->lo + r->step * (float)(i % count);
        if (c->ini) strcpy_s(want, sizeof want, c->ini[i % count]); else sprintf_s(want, sizeof want, "%d", (int)v);
        g_wVal[0] = 0;
        c->right();
        CK(!strcmp(g_wVal, want), "%s: Options wrote %s, wanted %s", c->label, g_wVal, want);
        CK(r->get(r->arg) == v, "%s: after Options the menu reads %g, wanted %g", c->label, r->get(r->arg), v);
    }
    g_expKey = NULL;
}
static void GameByte(int page, const char *label, int at, const char *off, const char *on)
{
    const MfRow *r = Row(page, label);
    int v, writes;
    if (!r) return;
    CK(strlen(r->help) <= 60 && strstr(r->help, "Kept with your next save."), "%s: help '%s'", label, r->help);
    if (off) CK(r->names && r->count == 2 && !strcmp(r->names[0], off) && !strcmp(r->names[1], on), "%s: words", label);
    for (v = 0; v <= 1; ++v) {
        writes = g_writes;
        r->set(r->arg, (float)v, 1);
        CK(CFG[at] == v && r->get(r->arg) == (float)v && g_writes == writes, "%s: byte %02X is %d for %d, %d ini writes", label, at, CFG[at], v, g_writes - writes);
        CFG[at] = (BYTE)(1 - v);
        CK(r->get(r->arg) == (float)(1 - v), "%s: the game's row changed the byte, the menu reads %g", label, r->get(r->arg));
    }
    CFG[at] = (BYTE)r->def;
}
static void Volumes(void)
{
    static const char *const kName[2] = { "Music Volume", "SFX Volume" };
    int k, v, n;
    Volume(0x56D3A0, 0), Volume(0x56C470, 1);
    { static const BYTE fild[5] = { 0xDB, 0x44, 0x24, 0x04, 0xC3 }; memcpy((void *)0x524250, fild, 5); }  // the level as a float
    for (k = 0; k < 2; ++k) {
        const MfRow *r = Row(MFP_SOUND, kName[k]);
        if (!r) continue;
        CK(r->kind == MF_DIAL && r->lo == 0 && r->hi == 100 && r->step == 10 && r->def == 100, "%s: the dial", kName[k]);
        CFG[0x0D + k] = 10;
        for (v = 90; v >= 0; v -= 10) {
            const int other = f_volN[1 - k];
            r->set(r->arg, (float)v, 0);
            CK(CFG[0x0D + k] == v / 10 && f_vol[k] == (float)(v / 10) && f_volN[1 - k] == other && r->get(r->arg) == (float)v,
               "%s %d: byte %d, set to %g, reads %g", kName[k], v, CFG[0x0D + k], f_vol[k], r->get(r->arg));
            n = f_volN[k];
            r->set(r->arg, (float)v, 1);
            CK(f_volN[k] == n, "%s %d: called again with nothing changed", kName[k], v);
        }
        CFG[0x0D + k] = 10;
    }
}
static void Greys(void)
{
    static const struct { int page; const char *label; int *flag; int off; const char *why; } G[] = {
        { MFP_ENEMIES, "Extra Enemies", &g_enmCopiesReady, 0, NULL }, { MFP_ENEMIES, "Enemies Return", &g_enmReviveReady, 0, NULL },
        { MFP_SOUND, "Stereo Width", &g_sndPanOn, 0, NULL }, { MFP_SOUND, "Room Reverb", &g_sndRevOn, 0, NULL },
        { MFP_SETTINGS, "Analog Movement", &g_omReady, 0, NULL } };
    const MfRow *r, *ob;
    int i;
    for (i = 0; i < (int)(sizeof G / sizeof G[0]); ++i) {
        const int was = *G[i].flag;
        if (!(r = Row(G[i].page, G[i].label))) continue;
        CK(!r->why(r->arg), "%s: grey with its hook in: %s", G[i].label, r->why(r->arg));
        *G[i].flag = G[i].off;
        CK(r->why(r->arg) != NULL, "%s: not grey without its hook", G[i].label);
        *G[i].flag = was;
    }
    ob = Row(MFP_ENEMIES, "Obscure Victims");
    if (ob) {
        ob->set(ob->arg, 0, 1);
        if ((r = Row(MFP_ENEMIES, "Seen in Visions")) != NULL) CK(r->why(r->arg) && strstr(r->why(r->arg), "Obscure Victims"), "Seen in Visions: not grey");
        ob->set(ob->arg, 1, 1);
        if ((r = Row(MFP_ENEMIES, "Seen in Visions")) != NULL) CK(!r->why(r->arg), "Seen in Visions: grey with Obscure Victims on");
    }
    if ((r = Row(MFP_SETTINGS, "Vision Duration")) != NULL) {
        g_skVal[0] = 0;
        CK(r->why(r->arg) && !strcmp(r->why(r->arg), "Needs Toggle Vision on."), "Vision Duration: not grey with the key Off");
        g_skVal[0] = 1;
        CK(!r->why(r->arg), "Vision Duration: grey with the key on");
    }
}
// Menu Size: the window changes at once and stays under the pointer
static void MenuSize(void)
{
    static const int pic[][2] = { { 1280, 1024 }, { 960, 720 }, { 1280, 960 }, { 1920, 1080 }, { 3440, 1440 }, { 1024, 576 } };
    static const float spot[][2] = { { 0.5f, 0.5f }, { 0.05f, 0.05f }, { 0.95f, 0.95f }, { 0.9f, 0.3f } };
    static const float at[][2] = { { 0.0f, 0.0f }, { 0.5f, 0.5f }, { 1.0f, 1.0f } };
    static const char *const kWord[4] = { "Auto", "100 %", "125 %", "150 %" }, *const kIni[4] = { "0", "100", "125", "150" };
    const MfSt st = g_mhSt;
    const int on = g_mhOn;
    const MfRow *r = Row(MFP_SETTINGS, "Menu Size");
    int s, a, b, q, p, n = 0, grew = 0;
    if (!r) return;
    CK(r->count == 4, "Menu Size: %d values", r->count);
    for (a = 0; a < 4 && a < r->count; ++a) CK(!strcmp(r->names[a], kWord[a]), "Menu Size: place %d shows %s", a, r->names[a]);
    g_mhOn = 1, g_mhSt.st = MFS_OPEN;
    CK(MfOpen(), "the menu is not open");
    for (s = 0; s < (int)(sizeof pic / sizeof pic[0]); ++s) {
        *(int *)0x5D524C = pic[s][0], *(int *)0x5D5250 = pic[s][1];
        for (a = 0; a < 4; ++a) for (b = 0; b < 4; ++b) for (q = 0; q < 4; ++q) for (p = 0; p < 3; ++p) {
            MfGeo was, now;
            g_mhSize = MfSizeSet(atoi(kIni[a])), g_mhUi.px = at[p][0], g_mhUi.py = at[p][1];
            if (!MhGeo(&was)) continue;
            g_mhIn.mx = was.win.x + spot[q][0] * was.win.w, g_mhIn.my = was.win.y + spot[q][1] * was.win.h;
            r->set(r->arg, (float)b, 0);
            MhGeo(&now);
            ++n, grew += now.u != was.u;
            CK(g_mhSize == atoi(kIni[b]) && r->get(r->arg) == (float)b, "Menu Size %s: in force %d", kWord[b], g_mhSize);
            CK(MfIn(&now.win, g_mhIn.mx, g_mhIn.my), "%dx%d %s -> %s spot %d place %d: the pointer %g,%g is off the window %g,%g %gx%g", pic[s][0], pic[s][1],
               kWord[a], kWord[b], q, p, g_mhIn.mx, g_mhIn.my, now.win.x, now.win.y, now.win.w, now.win.h);
        }
    }
    CK(grew > 100, "only %d changes of %d altered the window", grew, n);
    // the file: the size, and the place when the pointer moved it; a pointer elsewhere leaves the place alone
    *(int *)0x5D524C = 1920, *(int *)0x5D5250 = 1080;
    g_mhSize = 100, g_mhUi.px = g_mhUi.py = 0.5f;
    {
        MfGeo was;
        float px, py;
        MhGeo(&was);
        g_mhIn.mx = was.win.x + 0.9f * was.win.w, g_mhIn.my = was.win.y + 0.9f * was.win.h;
        g_expSect = "Menu", g_expKey = "Size";
        g_wVal[0] = 0;
        r->set(r->arg, 3, 0);
        CK(!g_wVal[0], "Menu Size: a live step wrote %s", g_wVal);
        r->set(r->arg, 3, 1);
        CK(!strcmp(g_wVal, "150"), "Menu Size 150: the file says %s", g_wVal);
        g_expKey = "PosX", g_wVal[0] = 0;
        r->set(r->arg, 2, 1);
        CK(g_wVal[0] && atoi(g_wVal) == (int)(g_mhUi.px * 1000.0f + 0.5f), "Menu Size: PosX %s for %g", g_wVal, g_mhUi.px);
        g_mhIn.mx = g_mhIn.my = -1.0f, px = g_mhUi.px, py = g_mhUi.py, g_wVal[0] = 0;
        r->set(r->arg, 1, 1);
        CK(g_mhUi.px == px && g_mhUi.py == py && !g_wVal[0], "Menu Size by keys: the place moved");
        g_expKey = NULL;
    }
    g_mhSt = st, g_mhOn = on, g_mhSize = 0;
    printf("  Menu Size: %d changes, the pointer on the window after each\n", n);
}
static int Run(void)
{
    const Case c[] = {
        { MFP_ENEMIES, "Extra Enemies", "Gameplay", kGpIniKey[GP_COPIES], CopiesR, 4, NULL, kCopI },
        { MFP_ENEMIES, "Enemies Return", "Gameplay", kGpIniKey[GP_REVIVE], ReviveR, 3, NULL, kBackI },
        { MFP_ENEMIES, "Obscure Victims", "Gameplay", "ObscureVictims", ObR, 2, NULL, kOff },
        { MFP_ENEMIES, "Seen in Visions", "Gameplay", "ObscureReveal", ObRevR, 3, kRevW, kRevW },
        { MFP_RANDOM, "Room 302 Items", "Randomizer", "IncludeRoom", InclR, 2, NULL, kOff },
        { MFP_RANDOM, "Spawn Site", "Randomizer", "SpawnSite", SiteR, 2, NULL, kOff },
        { MFP_RANDOM, "One Weapon Mode", "Randomizer", "OneWeaponWeapons", OneR, 2, NULL, kOff },
        { MFP_RANDOM, "Weapon Limits", "Randomizer", "WeaponLimits", LimR, 2, kLimW, kLimW },
        { MFP_RANDOM, "Random Outfit", "Randomizer", "EileenOutfit", OutfitR, 2, kOutW, kOutW },
        { MFP_RANDOM, "Reroll", "Randomizer", "Reroll", RerollR, 3, kRerollW, kRerollI },
        { MFP_CAMERA, "Wall Zoom", "Camera", "WallZoom", ZoomR, 2, NULL, k01 },
        { MFP_CAMERA, "Wall Margin", "Camera", "WallMargin", MarginR, 21, NULL, NULL },
        { MFP_PICTURE, "Grain Type", "ScreenEffects", "NoiseType", TypeR, 6, kFxName[FX_NTYPE], kFxName[FX_NTYPE] },
        { MFP_PICTURE, "Grain Colour", "ScreenEffects", "NoiseColour", ColourR, 8, kFxName[FX_NCOLOUR], kFxName[FX_NCOLOUR] },
        { MFP_PICTURE, "Lens Effect", "ScreenEffects", "LensEffect", LensR, 5, kLensName, kLensName },  // v3.93 LENS
        { MFP_PICTURE, "Lens Strength", "ScreenEffects", "LensStrength", LensStrR, 3, kLensStrName, kLensStrName },
        { MFP_HUD, "Bar Place", "Gameplay", "HealthBarPlacement", PlaceR, 2, kPlaceW, kPlaceW },
        { MFP_SOUND, "Stereo Width", "Sound", "Width", WidthR, 11, NULL, NULL },
        { MFP_SOUND, "Room Reverb", "Sound", "Reverb", RevR, 3, kEchoW, kEchoW },
        { MFP_SOUND, "Subtitle Edge", "Subtitles", "Edge", EdgeR, 4, kEdgeW, kEdgeI },
        { MFP_SOUND, "Subtitle Box", "Subtitles", "Box", BoxR, 3, kBoxW, kBoxW },
        { MFP_SETTINGS, "Analog Movement", "Input", "OmniMove", AnalogR, 2, NULL, kOff },
        { MFP_SETTINGS, "Vision Duration", "Gameplay", "SpiritDuration", DurR, 5, NULL, kSkDurIni },
        { MFP_SETTINGS, "Vision Cooldown", "Gameplay", "SpiritCooldown", CoolR, 5, NULL, kSkCoolIni },
    };
    int i;
    Stub(0x5542C0, 8), Stub(0x4F84A0, 0), Stub(0x405490, 0), Stub(0x56CC40, 0);
    *(int *)0x1092214 = *(int *)0x1092218 = 0;
    g_enmCopiesReady = g_enmReviveReady = g_enmInstalled = 1, g_rzFail = 0, g_rzoFail = g_rzgFail = 0, eo_api[0] = 0x32564F45u;
    g_sndPanOn = g_sndRevOn = 1, g_sndRevProbe = 1, g_subOn = 1, g_omReady = 1, g_skReadsOk = g_qsTickOn = g_fxOn = 1, g_skVal[0] = 1;
    MfRowsInit();
    CamTexts();
    for (i = 0; i < (int)(sizeof c / sizeof c[0]); ++i) {
        const MfRow *first;  // what the Options row itself needs before it takes a step
        if (!strcmp(c[i].label, "Seen in Visions") && (first = Row(MFP_ENEMIES, "Obscure Victims")) != NULL) first->set(first->arg, 1, 1);
        if (!strcmp(c[i].label, "Lens Strength") && (first = Row(MFP_PICTURE, "Lens Effect")) != NULL) first->set(first->arg, 1, 1);  // v3.93 LENS
        if (!strcmp(c[i].label, "Bar Place") && (first = Row(MFP_HUD, "Health Bars")) != NULL) first->set(first->arg, 1, 1);
        Walk391(&c[i]);
    }
    printf("  %d rows walked against their Options rows\n", i);
    GameByte(MFP_HUD, "Health Gauge", 0x09, "Always", "Auto Hide");
    GameByte(MFP_HUD, "Item Icons", 0x0A, "Always", "Auto Hide");
    GameByte(MFP_SOUND, "Subtitles", 0x12, NULL, NULL);
    GameByte(MFP_SETTINGS, "Default Speed", 0x18, "Walk", "Run");
    Volumes();
    Greys();
    MenuSize();
    printf("rows391_test: %d checks, %d bad\n", g_n, g_bad);
    return g_bad != 0;
}
// the set-up is menurows_test.c's main (its child gets the block at 0x400000); this program's child then runs Run()
int main(int argc, char **argv)
{
    int k;
    if (argc < 2) {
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
            return (int)rc;
        }
        return printf("the block at 0x400000 is not free\n"), 1;
    }
    memset((void *)0x401000, 0xC3, 0x1BE000);
    *(int *)0x1236D4C = 6; *(int *)0xFD5A84 = 2; *(int *)0xFD5A90 = 4; *(int *)0xFD5AA0 = 0;
    CFG[0x10] = 4; CFG[0x15] = 4; CFG[0x0B] = 1; CFG[0x14] = 1; CFG[0x19] = 1;
    strcpy_s(g_iniPath, sizeof g_iniPath, "X:\\none\\SH4Refined.ini");
    g_camOwner = CAM_OWN_REFINED; g_camHooked = 1;
    for (k = 0; k < CAMK_N; ++k) CamFmt(g_camTxt[k], sizeof g_camTxt[k], kCamDefault[k]);
    CamApply("test");
    (void)MenuRowsMain;
    return Run();
}
