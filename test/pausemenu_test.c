// pausemenu_test.c: v3.119.0: the pause menu's two lists (src\extramenu.inc), the whole mod source over a blank block at 0x400000 (code = ret), as
// menurows_test.c: the order, what each switch of Interface > Pause Menu takes away, the highlight's place, the drawing. No game, no file.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "../src/sh4windowmod.c"

static int g_bad, g_n;
#define CK(c, ...) do { ++g_n; if (!(c)) { ++g_bad; if (g_bad < 60) { printf("BAD line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)
static int __cdecl PeOpen(void) { return 1; }
static PeMenuApi g_api = { 0x4D504853, 1, 1, 0, PeOpen, 0 };

static const char *Name(int id)
{
    static const struct { int id; const char *n; } k[] = { { PM_RESUME, "Resume" }, { PM_EXTRA, "Submenu" }, { PM_OPTIONS, "Options" }, { PM_MAP, "Map" }, { PM_SCRAP, "Scrap" },
        { PM_QUIT, "Quit" }, { PM_CHEST, "Chest" }, { PM_SAVE, "Save" }, { PM_LOAD, "Load" }, { PM_EILEEN, "EILEEN" }, { PM_BACK, "Back" }, { PM_QSAVE, "QSave" },
        { PM_QLOAD, "QLoad" }, { PM_PE, "PE" }, { PM_CAMERA, "Camera" }, { PM_FLOAT, "Float" } };
    int i;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) if (k[i].id == id) return k[i].n;
    return "?";
}
static const char *List(void)
{
    static char b[256];
    int i;
    pm_layout();
    for (b[0] = 0, i = 0; i < pm_n; ++i) { if (i) strcat_s(b, sizeof b, " "); strcat_s(b, sizeof b, Name(pm_vis[i])); }
    return b;
}
#define LIST(want) do { const char *l = List(); CK(!strcmp(l, want), "%s\n    wanted %s", l, want); } while (0)
static const char *At(void) { return (unsigned)EM_CUR < (unsigned)pm_n ? Name(pm_vis[EM_CUR]) : "outside"; }
static void Go(int id) { int i; pm_layout(); for (i = 0; i < pm_n; ++i) if (pm_vis[i] == id) EM_CUR = i; g_emJmp = 0; pm_dispatch_body(); pm_layout(); }
static void All(int on) { int i; for (i = 0; i < EM_N; ++i) g_emOn[i] = on; }

// what is drawn: each text's id (a string of ours) with its y and colour
static struct { int bank, id, x, y; DWORD col; } g_d[64];
static int g_dn;
static DWORD g_col;
static void __cdecl FakeText(int bank, int id, int x, int y, int al, int z) { (void)al, (void)z; if (g_dn < 64) g_d[g_dn].bank = bank, g_d[g_dn].id = id, g_d[g_dn].x = x, g_d[g_dn].y = y, g_d[g_dn++].col = g_col; }
static void __cdecl FakeCol(DWORD c) { g_col = c; }
static void Jmp(DWORD at, void *to) { *(BYTE *)(ULONG_PTR)at = 0xE9; *(DWORD *)(ULONG_PTR)(at + 1) = (DWORD)(ULONG_PTR)to - at - 5; }
static int Drawn(const BYTE *s) { int i; for (i = 0; i < g_dn; ++i) if (g_d[i].bank == -1 && g_d[i].id == EM_RAW(s)) return i; return -1; }
static int IsText(const BYTE *enc, const char *s) { BYTE b[64]; Encode(b, sizeof b, s); return !memcmp(enc, b, 2 * strlen(s) < sizeof b ? strlen(s) : 8); }

static void Orders(void)
{
    int i;
    LIST("Resume Submenu Options QSave QLoad Map Scrap Quit");
    CK(pm_n == 8 && pm_step == 0x1C && pm_y0 == 0xB6 - 7 * 0x1C / 2 && pm_my0 == pm_y0 + 8, "the middle with 8 rows: %d %d", (int)pm_n, pm_y0);
    pm_pe_api = &g_api;
    LIST("Resume PE Submenu Options QSave QLoad Map Scrap Quit");
    CK(pm_y0 == 0xB6 - 8 * 0x1C / 2 && pm_y0 > 0 && pm_y0 + 8 * 0x1C < 392, "9 rows: from %d, above the message line", pm_y0);
    pm_pe_api = NULL;
    Go(PM_EXTRA);
    CK(pm_sub == 1 && g_emJmp == EM_EPI && !strcmp(At(), "Save"), "the Submenu opens on its first row: %s", At());
    LIST("Save Load Float Chest Camera Back");
    // the row Eileen: an ini that has it on shows nothing, in both lists
    CK(g_emOn[EM_EILEEN], "it is on here");
    g_emOn[EM_EILEEN] = 0; LIST("Save Load Float Chest Camera Back"); g_emOn[EM_EILEEN] = 1;
    // the switches of Interface > Pause Menu
    g_emOn[EM_SAVE] = 0; LIST("Load Float Chest Camera Back"); g_emOn[EM_LOAD] = 0; LIST("Float Chest Camera Back"); g_emOn[EM_CHEST] = 0; LIST("Float Camera Back");
    Go(PM_BACK); CK(!pm_sub && !strcmp(At(), "Submenu"), "Back: on %s", At());
    Go(PM_EXTRA); CK(pm_sub == 1 && EM_CUR == 0 && !strcmp(At(), "Float"), "no Save Game: the first row there is: %s", At());
    g_mhOn = 0; g_camOwner = CAM_OWN_PE;
    LIST("Resume Options QSave QLoad Map Scrap Quit");  // it became empty under us
    CK(!pm_sub && !strcmp(At(), "Resume"), "an empty Submenu drops to Resume: %s", At());
    g_emOn[EM_QSAVE] = 0; LIST("Resume Options QLoad Map Scrap Quit");
    g_emOn[EM_QLOAD] = 0; LIST("Resume Options Map Scrap Quit");
    CK(pm_y0 == 0x7E && pm_my0 == 0x86 && pm_step == 0x1C, "nothing of ours: the game's own places");
    for (i = 0; i < 5; ++i) { EM_CUR = i; *(DWORD *)(ULONG_PTR)(0x4F90F0 + 4 * i) = 0x1000 + i; }
    for (i = 0; i < 5; ++i) { EM_CUR = i; pm_dispatch_body(); CK(g_emJmp == (DWORD)(0x1000 + i), "the game's own row %d", i); }
    All(1), g_emOn[EM_QSAVE] = 0; g_mhOn = 1; g_camOwner = CAM_OWN_REFINED;
    LIST("Resume Submenu Options QLoad Map Scrap Quit");
    All(1);
    for (i = 0; i < 8; ++i) { EM_CUR = i; pm_layout(); if (pm_vis[i] == PM_OPTIONS || pm_vis[i] >= PM_MAP && pm_vis[i] <= PM_QUIT) { pm_dispatch_body(); CK(g_emJmp == (DWORD)(0x1000 + pm_vis[i] - 1), "%s leads to the game's own", At()); } }
}
static void Places(void)  // where the highlight stands afterwards
{
    EM_SUB = 2, EM_PEND = 0, pm_sub = 0;
    Go(PM_QSAVE); CK(!pm_sub && g_emJmp == EM_EPI && !strcmp(At(), "QSave"), "Quick Save not possible: the pause stays on it: %s", At());
    Go(PM_QLOAD); CK(!pm_sub && g_emJmp == EM_EPI && !strcmp(At(), "QLoad"), "Quick Load not possible: %s", At());
    EmToPause(PM_QLOAD, 0); LIST("Resume Submenu Options QSave QLoad Map Scrap Quit"); CK(!strcmp(At(), "QLoad"), "back from a refused Quick Load: %s", At());
    EmToPause(PM_CHEST, 0); LIST("Save Load Float Chest Camera Back"); CK(!strcmp(At(), "Chest"), "back from the chest: %s", At());
    EmToPause(PM_LOAD, 0); pm_layout(); CK(pm_sub == 1 && !strcmp(At(), "Load"), "back from the list: %s", At());
    EmToPause(0, 0); pm_layout(); CK(!pm_sub && !strcmp(At(), "Submenu"), "no row: %s", At());
    pm_ret_row = PM_SAVE; pm_reopen(); pm_layout(); CK(pm_sub == 1 && !strcmp(At(), "Save"), "reopened: %s", At()); pm_ret_row = 0;
    EM_SUB = 2, EM_PEND = 0;
    pm_leave_sub(); pm_layout(); CK(!pm_sub && !strcmp(At(), "Submenu"), "left from the Submenu: %s", At());
    Go(PM_QLOAD); pm_leave_sub(); pm_layout(); CK(!strcmp(At(), "Resume"), "left by Quick Load: the next pause opens on %s", At());
    Go(PM_EXTRA); Go(PM_CAMERA); CK(pm_sub == 2 && pm_n == CAMR_N + 1, "the camera's page"); pm_cancel_c(); pm_layout(); CK(pm_sub == 1 && !strcmp(At(), "Camera"), "and back: %s", At());
    pm_cancel_c(); pm_layout(); CK(!pm_sub && !strcmp(At(), "Submenu") && g_emJmp == EM_EPI, "and back again: %s", At());
    pm_cancel_c(); CK(g_emJmp == EM_RESUME, "Cancel in the pause's own list closes it");
}
static void Drawing(void)
{
    int a, b;
    EM_SUB = 2, EM_PEND = 0, pm_sub = 0, EM_CUR = 0;
    g_dn = 0; pm_draw_body();
    a = Drawn(pm_str_qsave), b = Drawn(pm_str_qload);
    CK(a >= 0 && b >= 0 && g_d[b].y == g_d[a].y + 0x1C && g_d[a].y == pm_y0 + 3 * 0x1C && g_d[a].x == 0x100, "Quick Save, Quick Load in the pause's own list");
    CK(a >= 0 && g_d[a].col == 0x101010 && g_d[b].col == 0x101010, "not possible now: grey");
    CK(g_emQsOpen == 1, "their state is asked here");
    CK(Drawn(pm_str_cheats) >= 0 && IsText(pm_str_cheats, "Submenu") && g_dn == 8, "%d texts", g_dn);
    Go(PM_EXTRA); g_dn = 0; pm_draw_body();
    a = Drawn(pm_str_cheats), b = Drawn(pm_str_save);
    CK(a >= 0 && b >= 0 && g_d[b].y - g_d[a].y == 0x2A && g_dn == 7, "the header over the first row, %d texts", g_dn);
    CK(Drawn(pm_str_qsave) < 0 && Drawn(pm_str_camera) >= 0 && IsText(pm_str_camera, "Camera Settings") && !g_emQsOpen, "no Quick Save here");
    pm_sub = 0;
}
int main(int argc, char **argv)
{
    int i;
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
            if (!VirtualAllocEx(pi.hProcess, (void *)0x400000, 0x1000000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)) { TerminateProcess(pi.hProcess, 9); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); continue; }
            ResumeThread(pi.hThread);
            WaitForSingleObject(pi.hProcess, 120000);
            GetExitCodeProcess(pi.hProcess, &rc);
            CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
            return (int)rc;
        }
        return printf("the block at 0x400000 is not free\n"), 1;
    }
    memset((void *)0x401000, 0xC3, 0x1BE000);
    Jmp(0x50B5B0, FakeText), Jmp(0x556A90, FakeCol);
    strcpy_s(g_iniPath, sizeof g_iniPath, "X:\\none\\SH4Refined.ini");
    strcpy_s(g_qsDir, sizeof g_qsDir, "X:\\none\\");
    g_iniFallback = 1, pm_pe_tried = 1, g_mhOn = 1, g_camOwner = CAM_OWN_REFINED, g_camHooked = 1;
    All(1);
    EmTexts();
    for (i = 0; i < PM_IDS; ++i) CK(i == PM_EILEEN || i >= PM_CAMR0 && i <= PM_CAMBACK || pm_rows[i][0] == 0 || *(const WORD *)(ULONG_PTR)pm_rows[i][1], "row %d has no word", i);
    Orders(), Places(), Drawing();
    printf("pausemenu: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
