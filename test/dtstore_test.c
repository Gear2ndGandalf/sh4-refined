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
static char g_log[4096];  // v3.80 G3: what the store said (the [DropRarity] counts)
static void Log(const char *f, ...)
{
    char b[400];
    va_list a;
    va_start(a, f);
    vsnprintf(b, sizeof b, f, a);
    va_end(a);
    if (strlen(g_log) + strlen(b) + 2 < sizeof g_log) strcat(g_log, b), strcat(g_log, "\n");
}
static void LogAnomaly(const char *w, const char *f, ...) { (void)w; (void)f; }
static unsigned g_wtS[WT_LISTS][WT_N_MAX];  // v3.119.0 PRE: (all 0: a hand-set supply list, so the file is read as one somebody changed)
static int g_wtTilt = 1;
static int WtSupplyShares(unsigned *s) { (void)s; return 0; }
static void WtCopy(int l, unsigned *s) { (void)l; memset(s, 0, sizeof(unsigned) * WT_N_MAX); }  // v3.106.0 CHP: (dtstore.inc DtResetItemOn)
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
static int RarLines(char *out, size_t cap)  // the [DropRarity] item lines of the file as "Item=Word;Item=Word;" (notes left out)
{
    char sect[2048];
    const char *p;
    int n = 0;
    DWORD len = GetPrivateProfileSectionA("DropRarity", sect, sizeof sect, g_iniPath);
    out[0] = 0;
    for (p = sect; (DWORD)(p - sect) < len && *p; p += strlen(p) + 1)
        if (*p != ';' && strchr(p, '=')) strcat_s(out, cap, p), strcat_s(out, cap, ";"), ++n;
    return n;
}
// v3.80 G3: the [DropRarity] FILE read and write through the real store code (dtstore.inc): non-default lines only, a supply given Weapon or a
// word that is none falls back and is counted, a line of no item is kept, and a preset's / pack's section replaces the whole allocation
static void RarityFile(void)
{
    char lines[600];
    const int kit = DtItemFind("Kit", 3), amp = DtItemFind("Ampoule", 7), drink = DtItemFind("Drink", 5), saw = DtItemFind("Chainsaw", 8);
    int n;
    DeleteFileA(g_iniPath);
    g_log[0] = 0;
    WritePrivateProfileStringA("DropRarity", "Kit", "Legendary", g_iniPath);
    WritePrivateProfileStringA("DropRarity", "Chainsaw", "Mythic", g_iniPath);
    WritePrivateProfileStringA("DropRarity", "Drink", "Weapon", g_iniPath);    // a supply given Weapon
    WritePrivateProfileStringA("DropRarity", "Ampoule", "Shiny", g_iniPath);   // a word that is none
    WritePrivateProfileStringA("DropRarity", "Bogus", "Rare", g_iniPath);      // an item that does not exist
    WritePrivateProfileStringA("DropRarity", "Pistol", "Uncommon", g_iniPath); // the default (v3.85 CAL: Uncommon): not a change
    DtReadIni();
    Say("[DropRarity] read: Kit Legendary, Chainsaw Mythic", g_dtT.rar[kit] == WTD_LEGENDARY && g_dtT.rar[saw] == WTD_MYTHIC);
    Say("a supply given Weapon and a word that is none fall back to their default", g_dtT.rar[drink] == kWtItems[drink].drop && g_dtT.rar[amp] == kWtItems[amp].drop);
    Say("... and are counted (2 bad lines, 1 of no item)", strstr(g_log, "2 line(s) with a rarity") && strstr(g_log, "1 line(s) of no item"));
    Say("the allocation is not the default now; nothing is waiting to be written", !DtAllocIsDefault() && !g_dtT.dirty);
    Say("a supply cannot be given Weapon by an edit either", DtEditRar(drink, WTD_WEAPON) == -1 && g_dtT.rar[drink] == kWtItems[drink].drop && !g_dtT.dirty);
    Say("an edit: Ampoule to Mythic", DtEditRar(amp, WTD_MYTHIC) == WTD_MYTHIC && g_dtT.dirty);
    DtFlush(1);
    n = RarLines(lines, sizeof lines);
    Say("written: non-default lines only (Ampoule, Chainsaw, Kit) and the line of no item kept",
        n == 4 && strstr(lines, "Ampoule=Mythic;") && strstr(lines, "Kit=Legendary;") && strstr(lines, "Chainsaw=Mythic;") && strstr(lines, "Bogus=Rare;") &&
        !strstr(lines, "Drink=") && !strstr(lines, "Pistol="));
    Say("the same file reads back the same allocation", (DtReadIni(), g_dtT.rar[amp] == WTD_MYTHIC && g_dtT.rar[kit] == WTD_LEGENDARY && g_dtT.rar[saw] == WTD_MYTHIC));
    // a preset / pack with a [DropRarity] section replaces the WHOLE allocation (decision D4): the section cleared, its lines written, the reread
    DtPresetPrepare();
    WritePrivateProfileStringA("DropRarity", NULL, NULL, g_iniPath);
    WritePrivateProfileStringA("DropRarity", "Kit", "Rare", g_iniPath);
    GpLock();
    DtIniReread();
    GpUnlock();
    Say("replaced as a whole: Kit Rare, Ampoule and Chainsaw back at their defaults", g_dtT.rar[kit] == WTD_RARE && g_dtT.rar[amp] == kWtItems[amp].drop && g_dtT.rar[saw] == kWtItems[saw].drop);
    DtFlush(1);
    n = RarLines(lines, sizeof lines);
    Say("... and nothing is written back over the preset", n == 1 && !strcmp(lines, "Kit=Rare;"));
    // an empty section (Classic's) = every item at its default
    DtPresetPrepare();
    WritePrivateProfileStringA("DropRarity", NULL, NULL, g_iniPath);
    GpLock();
    DtIniReread();
    GpUnlock();
    Say("an empty section: every item at its default", DtAllocIsDefault() && RarLines(lines, sizeof lines) == 0);
    // Reset: an edit then the reset writes no item line
    DtEditRar(kit, WTD_MYTHIC);
    DtFlush(1);
    Say("an edit is written", RarLines(lines, sizeof lines) == 1 && !strcmp(lines, "Kit=Mythic;"));
    DtEditResetRar();
    DtFlush(1);
    n = RarLines(lines, sizeof lines);  // v3.119.0 PRE: the default is two classes away from what a missing line means
    Say("Reset: only the two items of the default classes have a line", n == 2 && strstr(lines, "Chainsaw=Rare;") && strstr(lines, "StunGun=Rare;") && g_dtT.rar[kit] == DtDefRar(kit));
}
int main(int argc, char **argv)
{
    int e;
    InitializeCriticalSection(&g_cs);
    if (argc < 2) return 2;
    strcpy(g_iniPath, argv[1]);
    DeleteFileA(g_iniPath);
    WritePrivateProfileStringA("DropTable", "Hummer", "11.45, 0.5, 0.06", g_iniPath);
    DtReadIni();
    Say("the start reads the file: Hummer 11.45 (hand-set: 0.06; the old default 0.05 would read as the new default, v3.83 DS)", g_dtT.num[0][0] == 11450 && !g_dtT.dirty);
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
        WritePrivateProfileStringA("DropTable", "Hummer", "11.45, 0.5, 0.06", g_iniPath);
        GpLock();
        DtIniReread();
        GpUnlock();
        Say("the undo's values back are read: Hummer 11.45, the pending edit was written first", g_dtT.num[0][0] == 11450);
    }
    RarityFile();  // v3.80 G3
    DeleteFileA(g_iniPath);
    printf("\ndtstore_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
