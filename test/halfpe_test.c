// v3.122.0 HALFPE: src\halfpe.inc HlfHalf on a scratch folder: said only when her body is there and her program is not.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#define HLF_SIM_ONLY
#include "../src/halfpe.inc"
static int g_fail, g_n;
static char g_d[MAX_PATH];
static void Put(const char *rel, int size)  // size 0 = the file goes
{
    char p[MAX_PATH + 80]; HANDLE h; DWORD w; char c[64]; memset(c, 'x', sizeof c);
    sprintf_s(p, sizeof p, "%s%s", g_d, rel); DeleteFileA(p); if (!size) return;
    h = CreateFileA(p, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL); WriteFile(h, c, size, &w, NULL); CloseHandle(h);
}
static void Is(const char *what, int want) { const int r = HlfHalf(g_d); ++g_n; if (r != want) ++g_fail; printf("%s  %s: %d\n", r == want ? "PASS" : "FAIL", what, r); }
#define VAN "PlayableEileen_Uninstall\\vanilla\\data\\henry01.bin"
int main(void)
{
    static const char *const kDir[] = { "", "data", "PlayableEileen_Uninstall", "PlayableEileen_Uninstall\\vanilla", "PlayableEileen_Uninstall\\vanilla\\data" };
    char p[MAX_PATH + 80]; int k;
    GetFullPathNameA("out\\halfpe_dir\\", sizeof g_d, g_d, NULL);
    for (k = 0; k < 5; ++k) { sprintf_s(p, sizeof p, "%s%s", g_d, kDir[k]); CreateDirectoryA(p, NULL); }
    Put(VAN, 0), Put("dsound.dll", 0), Put("data\\henry01.bin", 20); Is("never had her: no uninstall copy", 0);
    Put(VAN, 20); Is("taken out properly: the game's own body", 0);
    Put("data\\henry01.bin", 30); Is("taken out properly, a body mod since: no other file of hers", 0);
    Put("data\\eileen_hd.manifest", 5); Is("her body without her program", 1);
    Put("data\\eileen_hd.manifest", 0), Put("data\\henry01_healthy_dress_clean.bin", 5); Is("the same, only her banks left", 1);
    Put("dsound.dll", 10); Is("whole", 0);
    Put("data\\henry01.bin", 20); Is("her program, the game's body", 0);
    Put("dsound.dll", 0), Put("data\\henry01.bin", 0); Is("no body at all: another fault, not ours to say", 0);
    Put("data\\henry01_healthy_dress_clean.bin", 0);
    printf("halfpe: %d passed, %d failed\n", g_n - g_fail, g_fail); return g_fail != 0;
}
