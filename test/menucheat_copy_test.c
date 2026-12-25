// menucheat_copy_test.c: v3.87 M4: McSaveCopyOnce on real files in the folder given as the argument (made and cleared by the script).
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
static char g_iniPath[MAX_PATH], g_dir[MAX_PATH];
static int g_iniFallback, sb_active = 1, g_said, g_n, g_bad;
static void Log(const char *f, ...) { (void)f; }
#define LogV Log
static void MfSay(const char *t) { ++g_said, (void)t; }
#include "../src/chreset.inc"
#include "../src/menucheat_copy.inc"
#define CK(c) (++g_n, (c) ? 0 : (++g_bad, printf("FAIL line %d: %s\n", __LINE__, #c)))
#define SZ 694288
static void Put(const char *name, int size, int seed)
{
    char p[MAX_PATH];
    char *b = malloc(size + 1);
    FILE *f;
    int i;
    for (i = 0; i < size; ++i) b[i] = (char)(i * 31 + seed + (i >> 9));
    sprintf_s(p, sizeof p, "%ssave\\%s", g_dir, name);
    f = fopen(p, "wb"), fwrite(b, 1, size, f), fclose(f), free(b);
}
static int Count(const char *pat, char *first)
{
    char p[MAX_PATH];
    WIN32_FIND_DATAA fd;
    HANDLE h;
    int n = 0;
    sprintf_s(p, sizeof p, "%ssave\\%s", g_dir, pat);
    if ((h = FindFirstFileA(p, &fd)) == INVALID_HANDLE_VALUE) return 0;
    do {
        if (!n++ && first) strcpy(first, fd.cFileName);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    return n;
}
static int Same(const char *a, const char *b)
{
    char p[MAX_PATH], q[MAX_PATH];
    char *x = NULL;
    size_t n = 0;
    DWORD e = 0;
    int r;
    sprintf_s(p, sizeof p, "%ssave\\%s", g_dir, a), sprintf_s(q, sizeof q, "%ssave\\%s", g_dir, b);
    if (!ChrReadFile(p, &x, &n, &e)) return 0;
    r = McCopySame(q, x, n);
    free(x);
    return r;
}
int main(int argc, char **argv)  // argv[2] = the case: each is a fresh game start
{
    char nm[MAX_PATH] = "", c = argc > 2 ? argv[2][0] : '?';
    sprintf_s(g_dir, sizeof g_dir, "%s\\", argv[1]);
    if (c == 'a') {  // no save: allowed, nothing made; then a save appears: copied, once
        CK(McSaveCopyOnce() == 1 && Count("*", NULL) == 2 && !g_said && !McSaveThere());
        Put("sh4.sav", SZ, 1);
        CK(McSaveThere());
        CK(McSaveCopyOnce() == 1 && Count("sh4_backup_*.sav", nm) == 1 && Same("sh4.sav", nm) && Count("*.tmp", NULL) == 0);
        CK(McSaveCopyOnce() == 1 && Count("sh4_backup_*.sav", NULL) == 1);
        Sleep(40);
        Put("sh4.sav", SZ, 2);  // v3.87 CR2: the game saved again: that state is copied too
        CK(McSaveCopyOnce() == 1 && Count("sh4_backup_*.sav", NULL) == 2 && Count("*.tmp", NULL) == 0);
        CK(McSaveCopyOnce() == 1 && Count("sh4_backup_*.sav", NULL) == 2);
    } else if (c == 'b') {  // the next start, the same save: no second copy; bank 2: its own
        CK(McSaveCopyOnce() == 1 && Count("sh4_backup_*.sav", NULL) == 2);
        Put("sh4_bank2.sav", SZ, 5);
        sb_active = 2;
        CK(McSaveCopyOnce() == 1 && Count("sh4_backup_*_bank2.sav", nm) == 1 && Same("sh4_bank2.sav", nm) && Count("sh4_backup_*.sav", NULL) == 3);
    } else if (c == 'c') {  // a changed save: a new copy beside the old ones
        Sleep(1100);
        Put("sh4.sav", SZ, 9);
        CK(McSaveCopyOnce() == 1 && Count("sh4_backup_*.sav", NULL) == 4);
    } else if (c == 'd') {  // a wrong size: refused and said, nothing made
        Put("sh4.sav", SZ - 1, 9);
        CK(McSaveCopyOnce() == 0 && g_said == 1 && Count("sh4_backup_*.sav", NULL) == 4 && Count("*.tmp", NULL) == 0);
    } else if (c == 'e') {  // the file is held by another program: refused
        char p[MAX_PATH];
        HANDLE h;
        Put("sh4.sav", SZ, 11);
        sprintf_s(p, sizeof p, "%ssave\\sh4.sav", g_dir);
        h = CreateFileA(p, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        CK(McSaveCopyOnce() == 0 && g_said == 1);
        CloseHandle(h);
        CK(McSaveCopyOnce() == 1 && Count("sh4_backup_*.sav", NULL) == 5);
    } else if (c == 'f') {  // v3.87 CR2: the names of this second and the next two are taken: the copy gets a letter, nothing is written over
        SYSTEMTIME t;
        FILETIME ft;
        ULARGE_INTEGER u;
        int i;
        while (Count("sh4_backup_*.sav", nm)) {  // (the copies of the cases before)
            char p[MAX_PATH];
            sprintf_s(p, sizeof p, "%ssave\\%s", g_dir, nm);
            DeleteFileA(p);
        }
        GetLocalTime(&t), SystemTimeToFileTime(&t, &ft);
        u.LowPart = ft.dwLowDateTime, u.HighPart = ft.dwHighDateTime;
        for (i = 0; i < 3; ++i, u.QuadPart += 10000000) {
            ft.dwLowDateTime = u.LowPart, ft.dwHighDateTime = u.HighPart, FileTimeToSystemTime(&ft, &t);
            sprintf_s(nm, sizeof nm, "sh4_backup_%04d%02d%02d_%02d%02d%02d.sav", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
            Put(nm, 10, 1);
        }
        i = Count("sh4_backup_*.sav", NULL);
        Put("sh4.sav", SZ, 77);
        CK(McSaveCopyOnce() == 1 && !g_said && Count("sh4_backup_*.sav", NULL) == i + 1 && Count("sh4_backup_*b.sav", nm) == 1 && Same("sh4.sav", nm));
    }
    printf("menucheat_copy_test %c: %d checks, %d failed\n", c, g_n, g_bad);
    return g_bad != 0;
}
