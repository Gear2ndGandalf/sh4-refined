// v3.78 V378-001: native test of the drop table store (src\dtstore.inc) against a real ini file: a preset loaded inside the 500 ms settle of
// a drop table edit. The preset's writes here are the ones presets.inc makes (WritePrivateProfileString of its keys, then DtIniReread through
// GpIniReread). Build and run: test\build_dtstore_test.cmd (-DNO_PREPARE leaves out the DtPresetPrepare call = the v3.78.0 behaviour).
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "../src/weights_sim.h"
#define WTP_TILT 0x08u
static int g_iniFallback, g_snapOn;
static char g_iniPath[MAX_PATH];
static CRITICAL_SECTION g_cs;
static void GpLock(void) { EnterCriticalSection(&g_cs); }
static void GpUnlock(void) { LeaveCriticalSection(&g_cs); }
static void Log(const char *f, ...) { (void)f; }
static void LogAnomaly(const char *w, const char *f, ...) { (void)w; (void)f; }
static int WtSupplyShares(unsigned *s) { (void)s; return 0; }
#include "../src/dtstore.inc"

static int g_fail, g_n;
static void Say(const char *what, int ok) { ++g_n; printf("%s  %s\n", ok ? "ok  " : "FAIL", what); if (!ok) ++g_fail; }
static int IniNum(const char *key)  // the first number of a [DropTable] row in the file, thousandths of a percent
{
    char b[64];
    GetPrivateProfileStringA("DropTable", key, "", b, sizeof b, g_iniPath);
    return (int)(atof(b) * 1000.0 + 0.5);
}
static void Preset(void)  // what PsApplyCore does to the drop table: Hummer 20, 1, 1 into the file, then the reread
{
#ifndef NO_PREPARE
    DtPresetPrepare();
#endif
    WritePrivateProfileStringA("DropTable", "Hummer", "20, 1, 1", g_iniPath);
    WritePrivateProfileStringA("DropTable", "Cynthia", "6, 5, 4", g_iniPath);
    GpLock();
    DtIniReread();
    GpUnlock();
}
int main(int argc, char **argv)
{
    int e;
    InitializeCriticalSection(&g_cs);
    if (argc < 2) return 2;
    strcpy(g_iniPath, argv[1]);
    DeleteFileA(g_iniPath);
    WritePrivateProfileStringA("DropTable", "Hummer", "11.45, 0.5, 0.05", g_iniPath);
    DtReadIni();
    Say("the start reads the file: Hummer 11.45", g_dtT.num[0][0] == 11450 && !g_dtT.dirty);
    e = DtEditNum(0, 0, 8000);  // an edit in Options: dirty, waiting for its 500 ms
    Say("an edit makes the table dirty and waits", e == 8000 && g_dtT.dirty && IniNum("Hummer") == 11450);
    Preset();  // inside the settle
    Say("a preset inside the settle: the in-memory Hummer is the preset's 20", g_dtT.num[0][0] == 20000);
    Say("a preset inside the settle: Cynthia is the preset's 6", g_dtT.num[DtRowFind("Cynthia", 7)][0] == 6000);
    Say("a preset inside the settle: nothing is left pending", !g_dtT.dirty);
    Sleep(DT_SETTLE_MS + 50);
    DtFlush(0);  // the poll's flush after the deadline
    Say("the later flush does not write the old table over the preset", IniNum("Hummer") == 20000 && g_dtT.num[0][0] == 20000);
    {   // the undo / "No" path: an edit, then the undo record's values back
        DtEditNum(DtRowFind("Cynthia", 7), 0, 3000);
        Say("a second edit waits", g_dtT.dirty);
        DtPresetPrepare();
        Say("DtPresetPrepare writes the waiting edit at once (the undo record reads the file after it)", !g_dtT.dirty && IniNum("Cynthia") == 3000);
        WritePrivateProfileStringA("DropTable", "Hummer", "11.45, 0.5, 0.05", g_iniPath);
        GpLock();
        DtIniReread();
        GpUnlock();
        Say("the undo's values back are read: Hummer 11.45, the pending edit was written first", g_dtT.num[0][0] == 11450);
    }
    DeleteFileA(g_iniPath);
    printf("\ndtstore_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
