// v3.94.0 CAM: the game's memory for a native test of ebody_cam.inc: one uninitialized array over 0x400000 .. 0x13E1000, so
// the code under test runs with its real addresses. Link with GAME_LINK of test\build_ebody_cam_test.cmd
// (/BASE:0x340000 /FIXED /DYNAMICBASE:NO: the test's own code and data end below 0x400000).
#ifndef EBODY_CAM_GAME_H
#define EBODY_CAM_GAME_H
#include <windows.h>
#include <stdio.h>
static unsigned char g_gameMem[0x13E1000 - 0x340000];
static void GameJump(unsigned at, void *to)  // the game function `at` = a stand-in of the test
{
    unsigned char *p = (unsigned char *)(ULONG_PTR)at;
    p[0] = 0xE9;
    *(int *)(p + 1) = (int)((ULONG_PTR)to - (at + 5));
}
static int GameMemInit(void)
{
    const ULONG_PTR a = (ULONG_PTR)g_gameMem;
    DWORD old;
    if (a > 0x400000 || a + sizeof g_gameMem < 0x13E1000) {
        printf("FAIL the game's memory: the array lies at %p .. %p (link flags?)\n", (void *)a, (void *)(a + sizeof g_gameMem));
        return 0;
    }
    if (!VirtualProtect((void *)(ULONG_PTR)0x400000, 0x200000, PAGE_EXECUTE_READWRITE, &old)) {
        printf("FAIL the game's memory: no execute right (%lu)\n", GetLastError());
        return 0;
    }
    return 1;
}
#define GF(a) (*(float *)(ULONG_PTR)(a))
#define GI(a) (*(int *)(ULONG_PTR)(a))
#define GPL 0x10A0F20
#endif
