// v3.91 GLOW: the light grid's lamps and haze, the game's fog colour writes and the grid's copy for Scatter under the Darkness.
// The shipped code (dark_glow_slice.py); the fog colour sites are compared with the stock exe (argv[1], default SH4Decomp orig\sh4.exe)
#include <windows.h>
#include <math.h>
#include <float.h>
#include <stdio.h>
#include <string.h>
#include "../src/fog_sim.h"
#include "../src/foglit_sim.h"
static int g_n, g_fail;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)
typedef struct { DWORD va; BYTE b[32]; int n; } Site;
static void Log(const char *f, ...) { (void)f; }
static void LogV(const char *f, ...) { (void)f; }
static int LogQuota(volatile LONG *n, LONG m) { return InterlockedIncrement(n) <= m; }
// the darkness as the test sets it
static int g_act;
static float g_k = 1.0f, g_pitch, g_fog = 1.0f;
static int DrkPicture(void) { return g_act; }
static float DrkPitch(void) { return g_act ? g_pitch : 0.0f; }
static float DrkGlow(int own) { return g_act && !own ? g_k : 1.0f; }
static float DrkFog(void) { return g_act ? g_fog : 1.0f; }
// the game
static BYTE g_rec[FOG_GRID_N * FOG_GRID_REC], g_slots[32 * 0xC0];
static BYTE *g_recPtr = g_rec;
static DWORD g_ownPtr, g_ownSlot;
static float g_lamp[3];
static void __cdecl GameLamp(const float *pos, float s, const void *u, float r, float g, float b) { (void)pos, (void)s, (void)u, g_lamp[0] = r, g_lamp[1] = g, g_lamp[2] = b; }
static LONG g_fxFrame = 5, g_fogGridStamp;
static int g_fogGridOn = 1, g_fogGridFault, g_fogGridHave, g_fogLampOn = 1, g_fogLampFault, g_fogStockOn;
static FogGridArmT g_fogGridArm = { -1 };
static FogLampStatT g_fogLampStat;
static FogGridCopyT g_fogGridCopy;
static float g_fogGridDimN = 1.0f, g_fogGridDimF = 1.0f, g_fogLampP = 2.0f;
static unsigned g_fogGridDimmedN;
static DWORD g_fogRoom;
static float g_T = 1.0f;
static float FogLampTNow(const float *p) { (void)p; return g_T; }
static void PvvLamp(const float *p, float s, float r, float g, float b) { (void)p, (void)s, (void)r, (void)g, (void)b; }
static BYTE g_exe[8 << 20];
static const BYTE *At(DWORD va)  // the exe file bytes of a virtual address (the section table)
{
    const IMAGE_NT_HEADERS32 *nt = (const IMAGE_NT_HEADERS32 *)(g_exe + ((const IMAGE_DOS_HEADER *)g_exe)->e_lfanew);
    const IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    DWORD i, rva = va - nt->OptionalHeader.ImageBase;
    for (i = 0; i < nt->FileHeader.NumberOfSections; ++i)
        if (rva >= s[i].VirtualAddress && rva < s[i].VirtualAddress + s[i].SizeOfRawData) return g_exe + s[i].PointerToRawData + (rva - s[i].VirtualAddress);
    return g_exe;
}
static int TestPtrOk(unsigned long p) { return p != 0; }
static int g_sites, g_pokes;
static DWORD g_pokeVa[4];
static int SiteOk(const Site *s)  // against the stock exe
{
    ++g_sites;
    return memcmp(At(s->va), s->b, s->n) == 0;
}
static int PokeBranch(DWORD va, BYTE op, const void *to, int len)
{
    CHECK(op == 0xE8 && len == 6 && to, "a 6 byte call");
    g_pokeVa[g_pokes++ & 3] = va;
    return 1;
}
#include "out/dark_glow_slice.h"
static DWORD g_set[3];
static HRESULT __stdcall DevSetRS(void *d, DWORD s, DWORD v) { g_set[0] = (DWORD)(ULONG_PTR)d, g_set[1] = s, g_set[2] = v; return 7; }
static void Fill(void)
{
    int i, ch;
    for (i = 0; i < FOG_GRID_N; ++i)
        for (ch = 0; ch < 3; ++ch) g_rec[i * FOG_GRID_REC + FOG_GRID_RGB1 + ch] = 100, g_rec[i * FOG_GRID_REC + FOG_GRID_RGB0 + ch] = 200;
}
#define NEARB g_rec[FOG_GRID_REC * 7 + FOG_GRID_RGB1]
#define FARB g_rec[FOG_GRID_REC * 7 + FOG_GRID_RGB0]
int main(int argc, char **argv)
{
    static const float place[4] = { 10.0f, 20.0f, 30.0f, 1.0f }, other[4] = { 10.0f, 20.0f, 31.0f, 1.0f };
    FILE *f = fopen(argc > 1 ? argv[1] : "sh4.exe", "rb");
    void *vt[64] = { 0 }, **dev = vt;
    DWORD r;
    CHECK(f && fread(g_exe, 1, sizeof g_exe, f) > 0x200000, "the stock exe");
    if (f) fclose(f);
    // strength 0: nothing changes, whatever the numbers say
    g_act = 0, g_k = 0.0f, g_fog = 0.0f;
    Fill(), FogGridC();
    CHECK(NEARB == 100 && FARB == 200, "off: the grid's bytes are the game's (%d, %d)", NEARB, FARB);
    hkFogGridLamp(place, 1.0f, NULL, 0.8f, 0.6f, 0.4f);
    CHECK(g_lamp[0] == 0.8f && g_lamp[2] == 0.4f, "off: the lamp as given");
    // the lamps: glow^2 on the colour (the grid takes the root); the player's own keeps all
    g_act = 1, g_k = 0.3f, g_fog = 0.06f;
    hkFogGridLamp(place, 1.0f, NULL, 0.8f, 0.6f, 0.4f);
    CHECK(fabsf(sqrtf(g_lamp[0] / 0.8f) - 0.3f) < 1e-4f && fabsf(g_lamp[1] - 0.6f * 0.09f) < 1e-5f, "a room lamp: x glow on screen (%f)", g_lamp[0]);
    g_ownPtr = 0x10A5040, g_ownSlot = 4, memcpy(g_slots + 4 * 0xC0 + 0x20, place, 12);
    hkFogGridLamp(place, 1.0f, NULL, 0.8f, 0.6f, 0.4f);
    CHECK(g_lamp[0] == 0.8f, "the player's own light keeps its glow (%f)", g_lamp[0]);
    hkFogGridLamp(other, 1.0f, NULL, 0.8f, 0.6f, 0.4f);
    CHECK(g_lamp[0] < 0.1f, "another lamp does not (%f)", g_lamp[0]);
    g_T = 0.5f, g_k = 1.0f, hkFogGridLamp(other, 1.0f, NULL, 0.8f, 0.6f, 0.4f);
    CHECK(fabsf(g_lamp[0] - 0.2f) < 1e-6f, "the fog's own dimming as before");
    g_T = 1.0f, g_k = 0.3f;
    // the haze: lamps already x glow, the far sum gets the rest of the way to x fog; Scatter's copy keeps the glow's strength
    Fill(), FogGridC();
    CHECK(NEARB == 100 && FARB == FogGridScaleByte(200, 0.2f), "lamp hook on: near left, far x fog / glow (%d, %d)", NEARB, FARB);
    CHECK(g_fogGridCopy.far_[7][0] == 200 && g_fogGridCopy.near_[7][0] == 100, "Scatter's copy before the haze (%d)", g_fogGridCopy.far_[7][0]);
    g_fogLampOn = 0, Fill(), FogGridC(), g_fogLampOn = 1;
    CHECK(NEARB == FogGridScaleByte(100, 0.3f) && abs(FARB - (int)(200 * 0.06f)) <= 2, "no lamp hook: near x glow, far x fog (%d, %d)", NEARB, FARB);
    g_k = 0.0f, g_fog = 0.0f, g_pitch = 1.0f, Fill(), FogGridC();
    CHECK(FARB == 0, "Pitch Black: no haze (%d)", FARB);
#ifndef HAS_HOOKS_EARLY
    CHECK(0, "FogFrame does not place the hooks before its early returns");
#endif
#if defined(HAS_STOCK) && defined(HAS_INSTALL)
    // the game's fog colour writes
    FogStockInstall();
    CHECK(g_fogStockOn == 1 && g_pokes == 2 && g_pokeVa[0] == 0x42264A && g_pokeVa[1] == 0x4272D6, "both writes, on the stock bytes (%d, %d)", g_fogStockOn, g_pokes);
    CHECK(!memcmp(At(0x42264A), "\xFF\x92\xC8\0\0\0", 6) && !memcmp(At(0x4272D6), "\xFF\x91\xC8\0\0\0", 6), "the 6 bytes are `call [reg+0xC8]`");
    vt[50] = (void *)DevSetRS;
    g_act = 0, r = (DWORD)hkStockFogColor(&dev, 34, 0xFF806040);
    CHECK(r == 7 && g_set[1] == 34 && g_set[2] == 0xFF806040 && g_set[0] == (DWORD)(ULONG_PTR)&dev, "off: passed on as it is");
    g_act = 1, g_fog = 0.5f, hkStockFogColor(&dev, 34, 0xFF806040);
    CHECK(g_set[2] == 0xFF403020, "x the fog factor (%08lX)", g_set[2]);
    g_fog = 0.0f, hkStockFogColor(&dev, 34, 0xFF806040);
    CHECK(g_set[2] == 0xFF000000, "Pitch Black: black (%08lX)", g_set[2]);
#else
    CHECK(0, "does not compile: hkStockFogColor / FogStockInstall");
#endif
    printf("dark_glow_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
