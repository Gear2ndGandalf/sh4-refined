// offfirst_test.c: v3.91 ORDER (the user, 2026-12-25): Off / None first, then in between, then full, in Options, the pause menu
// and the floating menu. SHOWN order only: the ini text of every shown word is v3.90's. The whole mod source is compiled in
// with the REAL row inputs and setters (menurows_test.c's set-up: the ini is memory, the game's block is blank; the pad says
// "Right" on every call). Names nothing new, so it compiles on v3.90 and fails there. offfirst_layout_test.py checks the
// layout's words of every Options row.
#define main MenuRowsMain
#include "menurows_test.c"
#undef main

static void Stub(DWORD at, DWORD eax)  // mov eax, imm32; ret
{
    BYTE *p = (BYTE *)(ULONG_PTR)at;
    p[0] = 0xB8, *(DWORD *)(p + 1) = eax, p[5] = 0xC3;
}
static const char *Shown(const BYTE *t) { static char b[64]; return VlWord(t, b, sizeof b); }
// press Right from the first place: word / ini of each place in turn, against v3.90's ini word for that word
static void Walk(const char *what, int (*get)(void), void (*right)(void), const char *(*word)(int place), const char *const *w,
                 const char *const *ini, int n)
{
    int i, k;
    for (k = 0; k < n && get() != 0; ++k) right();
    CK(get() == 0, "%s: no first place", what);
    for (i = 0; i <= n; ++i) {
        const int p = i % n;
        if (i) right();
        CK(get() == p, "%s: after %d steps the place is %d", what, i, get());
        CK(!strcmp(word(get()), w[p]), "%s: place %d shows %s, wanted %s", what, p, word(get()), w[p]);
        if (i) CK(!strcmp(g_wVal, ini[p]), "%s: %s wrote [%s] %s=%s, wanted %s", what, w[p], g_wSect, g_wKey, g_wVal, ini[p]);
    }
    printf("  Options: %s walked\n", what);
}
static const char *const *g_w;
static const char *ByList(int p) { return g_w[p]; }  // rows whose value ids are made inside ApplyAspectMenu (scanned by the .py)
static void SubR(void) { SubIn2(NULL, 4); }
static void FxR(void) { FxIn4(NULL, 2); }
static void CurseR(void) { HbIn1(NULL, 0); }
static const char *CurseW(int p) { return Shown(MsgText((int)g_hbIds[HB_K_CURSE][p])); }
static DWORD g_row[7];
static int PurGet(void) { return ((int(__cdecl *)(void))(ULONG_PTR)g_row[1])(); }  // the value getter FillRow was given
static void PurR(void) { EfIn(NULL, 0); }
static const char *PurW(int p) { return Shown(MsgText((int)g_efIds[p])); }
static int LimGet(void) { return RzGetLimits(); }
static void LimR(void) { RzInLimits(NULL, 2); }
static const char *LimW(int p) { return Shown(MsgText((int)g_rzIdsLimits[p])); }
static int g_cr;
static int CamG(void) { CamRefreshRows(); return g_camIdx[g_cr]; }
static void CamR(void) { CamRefreshRows(); CamPauseStep(g_cr, 1, 1); }  // the pause page and Controls > Camera step here
static const char *CamW(int p) { (void)p; return Shown(CamPauseValue(g_cr)); }

static int Run(void)
{
    int i, p, v, k, n = 0;
    Stub(0x5542C0, 8), Stub(0x4F84A0, 0), Stub(0x405490, 0), Stub(0x56CC40, 0);
    *(int *)0x1092214 = *(int *)0x1092218 = 0;
    // ---- the floating menu: every list row
    MfRowsInit();
    for (p = 0; p < MFP_N; ++p)
        for (i = 0; i < g_mrCount[p]; ++i) {
            const MfRow *r = MfRowAt(p, i);
            if (r->kind != MF_CHOICE || !r->names) continue;
            ++n;
            for (v = 1; v < r->count; ++v)
                CK(strcmp(r->names[v], "Off") && strcmp(r->names[v], "None"), "floating %s: %s is at place %d", r->label, r->names[v], v);
        }
    printf("  floating: %d list rows\n", n);
    {
        static const char *const kCur[3] = { "Off", "With Curse", "Always" }, *const kPur[3] = { "Forgetful", "Normal", "Relentless" };
        const struct { int o; const char *label, *const *w; } T[2] = { { MO(MOG_HB, HB_K_CURSE), "Curse Meter", kCur }, { MO_PURSUIT, "Pursuit", kPur } };
        for (k = 0; k < 2; ++k) {
            const MfRow *r = NULL;
            for (p = 0; p < MFP_N; ++p)
                for (i = 0; i < g_mrCount[p]; ++i)
                    if (!strcmp(MfRowAt(p, i)->label, T[k].label)) r = MfRowAt(p, i);
            CK(r && r->count == 3 && r->names, "no floating row %s", T[k].label);
            if (!r || !r->names) continue;
            for (v = 0; v < 3; ++v) {
                char b[32];
                const char *t = MrIniText(T[k].o, (float)v, b, sizeof b);
                CK(!strcmp(r->names[v], T[k].w[v]), "floating %s: place %d shows %s", T[k].label, v, r->names[v]);
                CK(t && !strcmp(t, T[k].w[v]), "floating %s: %s is written as %s", T[k].label, T[k].w[v], t ? t : "-");
                MrSet(T[k].o, (float)v, 1);
                CK(!strcmp(g_wVal, T[k].w[v]) && MrIdx(MrGet(T[k].o)) == v, "floating %s: set %s wrote %s, reads place %g", T[k].label,
                   T[k].w[v], g_wVal, MrGet(T[k].o));
            }
            {
                char b[32];
                const char *t = MrIniText(T[k].o, r->def, b, sizeof b);
                CK(t && !strcmp(t, k ? "Normal" : "Always"), "floating %s: the normal value is %s", T[k].label, t ? t : "-");
            }
        }
    }
    // ---- Options and the pause menu: the six rows and Camera Mode
    {
        static const char *const kEdge[4] = { "None", "Shadow", "Outline", "Both" }, *const kEdgeIni[4] = { "None", "Shadow", "Outline", "Outline+Shadow" };
        static const char *const kCut[2] = { "Off", "On" };
        static const char *const kCur[3] = { "Off", "With Curse", "Always" }, *const kPur[3] = { "Forgetful", "Normal", "Relentless" };
        static const char *const kLim[2] = { "Off", "Safe" }, *const kOnOff[2] = { "Off", "On" }, *const k01[2] = { "0", "1" };
        static const char *const kMode[2] = { OLW_CAMERA_CAMERA_MODE_V_GAME, OLW_CAMERA_CAMERA_MODE_V_SHOULDER };
        g_w = kEdge;
        Walk("Subtitle Edge", SubGet2, SubR, ByList, kEdge, kEdgeIni, 4);
        g_w = kCut;
        Walk("Cutscene Filter", FxGet4, FxR, ByList, kCut, kCut, 2);
        HbInit();
        Walk("Curse Meter", HbGet1, CurseR, CurseW, kCur, kCur, 3);
        EfTexts();
        EfPursuitFillRow(g_row);
        g_enmPursuit = EF_PURSUIT_NORMAL;
        Walk("Pursuit", PurGet, PurR, PurW, kPur, kPur, 3);
        PsWlTexts();
        Walk("Weapon Limits", LimGet, LimR, LimW, kLim, kLim, 2);
        CamTexts();
        g_cr = CAMR_WALL;
        Walk("Wall Zoom", CamG, CamR, CamW, kOnOff, k01, 2);
        g_cr = CAMR_ENABLE;
        Walk("Camera Mode (pause)", CamG, CamR, CamW, kMode, k01, 2);
    }
    printf("offfirst_test: %d checks, %d bad\n", g_n, g_bad);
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
    g_enmFollowReady = 1;
    (void)MenuRowsMain;
    return Run();
}
