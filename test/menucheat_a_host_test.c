// menucheat_a_host_test.c: v3.91 CHA: src\menucheat_a.inc itself, run against the clean exe laid out at its own addresses in this process (read from the
// file, nothing of the game runs but the few small functions the unit calls): the hook in its place, the list walk, sizes, hits, faults, "off = stock bytes".
#include <windows.h>
#include <stdarg.h>
#include "../src/menucheat_sim.h"
static int g_n, g_bad, g_logs, g_open, g_fpsGate = 1;
static char g_say[80], g_ini[MAX_PATH], g_last[512];
#define CK(c) (++g_n, (c) ? 0 : (++g_bad, printf("FAIL line %d: %s   [%s]\n", __LINE__, #c, g_last)))
// ---- what the unit takes from the rest of Refined
#include "../src/echo_sim.h"
#define MC_I(a) (*(volatile int *)(a))
#define MC_F(a) (*(volatile float *)(a))
typedef struct { const char *key; float lo, hi, def; int cheat; } McSpec;
static const char kMcFault[] = "Stopped after an error", kMcOther[] = "Used by another mod", kMcNoGame[] = "Not in a game", kMcHere[] = "Not here",
                  kMcNow[] = "Not right now", kMcBoss[] = "Not in a boss fight";
enum { MC_STAND, MC_N };
static float g_mcV[MC_N];
static int g_mcFault, g_qsLoading, g_iniFallback;
static const char *g_iniPath = g_ini;
static McQueue g_mcQ;
static struct { int on; } g_cam;
static int McPtr(const void *p) { return (ULONG_PTR)p >= 0x10000; }
static int McPlay(void) { return MC_I(0x1236D4C) == 6 && !MC_I(0xFD5C20); }
static int McInGame(void) { return MC_I(0x1236D4C) == 6 && MC_F(0x10A0F28) > 0.0f && MC_I(0x10A1C34) != 0x0A; }
static int MfOpen(void) { return g_open; }
static void MfSay(const char *t) { strcpy_s(g_say, sizeof g_say, t); }
static int LogQuota(LONG *q, int n) { return ++*q <= n; }
static void Log(const char *f, ...) { va_list v; va_start(v, f); vsprintf_s(g_last, sizeof g_last, f, v); va_end(v); ++g_logs; }
#define LogV Log
static void LogAnomaly(const char *w, const char *f, ...) { va_list v; (void)w; va_start(v, f); vsprintf_s(g_last, sizeof g_last, f, v); va_end(v); ++g_logs; }
static int McRd(unsigned long va, unsigned char *o, int n) { memcpy(o, (void *)va, n); return 1; }
static int Poke(DWORD va, const void *b, int n) { memcpy((void *)va, b, n); FlushInstructionCache(GetCurrentProcess(), (void *)va, n); return 1; }
static void RateWrite(DWORD va, const void *b, int n) { Poke(va, b, n); }
#define SLOT(i) ((BYTE *)0x11B6020 + 0x430 * (i))
static int TaskSlotOk(const void *p) { const DWORD d = (DWORD)(ULONG_PTR)p - 0x11B6020; return d < 0x430 * 300 && d % 0x430 == 0; }
#define SHAPE(i) ((BYTE *)0x12F1C30 + 0xD0 * (i))
static int HpShapeInPool(const BYTE *s) { const DWORD d = (DWORD)(ULONG_PTR)s - 0x12F1C30; return d < 0xD0 * 100 && d % 0xD0 == 0; }
static int DpUpdatesNow(const BYTE *t) { (void)t; return g_fpsGate; }
static void EchoAim(const BYTE *w, float p[3]) { memcpy(p, w + 0x10, 12); }
#include "../src/menucheat_a.inc"

static BYTE *g_file, g_arena[0x1400000];  // (linked at 0x10000: the block covers the game's addresses)
static int Setup(const char *path)
{
    FILE *f = fopen(path, "rb");
    long n;
    IMAGE_NT_HEADERS32 *h;
    IMAGE_SECTION_HEADER *s;
    DWORD old;
    int i;
    if (!f) return 0;
    fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
    g_file = malloc(n);
    if (fread(g_file, 1, n, f) != (size_t)n) return 0;
    fclose(f);
    h = (IMAGE_NT_HEADERS32 *)(g_file + ((IMAGE_DOS_HEADER *)g_file)->e_lfanew);
    if ((ULONG_PTR)g_arena > 0x400000 || (ULONG_PTR)g_arena + sizeof g_arena < 0x400000 + h->OptionalHeader.SizeOfImage) return 0;
    if (!VirtualProtect((void *)0x400000, h->OptionalHeader.SizeOfImage, PAGE_EXECUTE_READWRITE, &old)) return 0;
    s = IMAGE_FIRST_SECTION(h);
    for (i = 0; i < h->FileHeader.NumberOfSections; ++i)
        memcpy((BYTE *)0x400000 + s[i].VirtualAddress, g_file + s[i].PointerToRawData, min(s[i].SizeOfRawData, h->OptionalHeader.SizeOfImage - s[i].VirtualAddress));
    return 1;
}
static BYTE g_recs[64][0x54];
static int g_recN, g_asked;
static void *__cdecl HeapGive(int n) { ++g_asked; return n == 0x54 && g_recN < 64 ? g_recs[g_recN++] : NULL; }  // for the game's allocator 0x551E90
static int g_boneCalls;
static float g_boneTo;
static void __cdecl BoneScale(void *an, float k) { (void)an, ++g_boneCalls, g_boneTo = k; }
static void Jmp(DWORD at, void *to) { BYTE b[5] = { 0xE9 }; *(DWORD *)(b + 1) = (DWORD)(ULONG_PTR)to - at - 5; Poke(at, b, 5); }

static BYTE g_work[310][0xA0], g_info[310][0x80], g_model[0xF0];
static float g_hp[310][12];
static BYTE g_mover[310][0xA0];
static void Reset(void)
{
    memset((void *)0x11B6020, 0, 0x430 * 300), memset(g_work, 0, sizeof g_work), memset(g_info, 0, sizeof g_info), memset(g_mover, 0, sizeof g_mover);
    memset((void *)0x12F1C30, 0, 0xD0 * 100);
    memset((void *)0xFCE8B0, 0, 12), MC_I(0xFCE8B4) = 0x50;
    g_recN = 0;
    MC_I(0xFCEFC0) = 0;
    MC_I(0x1236D4C) = 6, MC_I(0xFD5C20) = 0, MC_F(0x10A0F28) = 100.0f, MC_I(0x10A1C34) = 0, MC_I(0xFD5A90) = 3, MC_I(0xFD5A94) = 5;
    MC_F(0x10A0F60) = 0, MC_F(0x10A0F68) = 0;
}
static void Being(int i, int type, float size)  // task slot i, last in the list
{
    BYTE *t = SLOT(i), *w = g_work[i], *sh = SHAPE(i % 100), **tail = (BYTE **)0xFCEFC0;
    *(BYTE **)(t + 0x408) = w, *(BYTE **)(t + 0x41C) = g_info[i], *(short *)(t + 0x414) = (short)type;
    *(int *)(w + 0x20) = type, *(int *)(w + 0x40) = 1, *(int *)(w + 0x3C) = 1, *(float *)(w + 0x60) = size, *(BYTE **)(w + 0x30) = g_model;
    *(float *)(w + 0x10) = 300.0f, *(float *)(w + 0x18) = 400.0f;
    g_hp[i][0] = g_hp[i][1] = 80.0f, *(float **)(w + 0x34) = g_hp[i];
    *(BYTE **)(w + 0x38) = g_mover[i], g_mover[i][0x3C] = 1, *(BYTE **)(g_mover[i] + 0x24) = sh;
    sh[0xA0] = 2, *(void **)(sh + 0xA8) = g_model, *(float *)(sh + 0x60) = 100.0f * size;
    while (*tail) tail = (BYTE **)(*(BYTE **)(*tail + 0x408) + 0x2C);
    *tail = t;
}
#define SIZE(i) (*(float *)(g_work[i] + 0x60))
#define RAD(i) (*(float *)(SHAPE((i) % 100) + 0x60))
static int Stock(void)
{
    int i;
    for (i = 0; i < MCAP_ALL; ++i)
        if (memcmp((void *)g_mcaP[i].va, g_mcaP[i].stock, g_mcaP[i].len)) return 0;
    return 1;
}
// from 0x52FAF2 (aim held) as the game runs it: esi = the player's record, edi = 1; at 0x52FB0D a ret stands
static BYTE g_pl[0x400];
static __declspec(naked) void Input(void)
{
    __asm {
        push ebx
        push esi
        push edi
        push ebp
        mov esi, offset g_pl
        mov edi, 1
        mov eax, 52FAF2h
        call eax
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}
static int Step(int act, int held, int attack)
{
    static int prev;
    MC_I(0x10A1134) = act, MC_I(0x10A1A58) = prev, MC_I(0x10A1A54) = held, MC_I(0x10A1A34) = attack, MC_I(0x10A1A50) = 0;
    prev = held;
    Input();
    return MC_I(0x10A1A34);
}
int main(int argc, char **argv)
{
    static BYTE junk[0x500];
    int i, k;
    BYTE save[16];
    if (argc < 2 || !Setup(argv[1])) return printf("the exe could not be laid out at 00400000\n"), 1;
    GetFullPathNameA("out\\mca_host.ini", sizeof g_ini, g_ini, NULL);
    DeleteFileA(g_ini);
    *(void **)(g_model + 0xE0) = junk;
    Jmp(0x551E90, HeapGive), Jmp(0x44DEF0, BoneScale);
    Reset();
    McaLoad(), McaInstall();
    CK(Stock() && !McaWhy(MCA_FIRE) && !McaWhy(MCA_HITEACH) && !McaWhy(MCA_ESIZE) && !McaWhy(MCA_CAMDIST));

    // ---- Hold to Fire, in its place in the game's function
    memcpy(save, (void *)0x52FB0D, 1), *(BYTE *)0x52FB0D = 0xC3;
    MC_I(0x10A1164) = 0x10;
    CK(Step(2, 1, 0) == 0 && MC_I(0x10A1A50) == 1);             // off: the game's own
    McaSet(MCA_FIRE, 1, 0);
    CK(McaGet(MCA_FIRE) == 1 && *(BYTE *)0x52FAFC == 0xE9);
    CK(Step(2, 0, 0) == 0 && Step(2, 1, 0) == 1 && MC_I(0x10A1A50) == 1 && Step(3, 1, 0) == 1 && Step(3, 0, 1) == 0 && MC_I(0x10A1A50) == 1);
    MC_I(0x10A1164) = 0x0C;
    CK(Step(2, 1, 0) == 0 && Step(2, 0, 1) == 1);               // melee
    McaSet(MCA_FIRE, 0, 0);
    CK(Stock() && Step(2, 1, 0) == 0);
    memcpy((void *)0x52FB0D, save, 1);

    // ---- Game Cam Distance
    *(float *)(g_pl + 0x6C) = 800.0f, *(float *)(g_pl + 0x70) = 200.0f;
    memcpy(save, (void *)0x5029A7, 1), *(BYTE *)0x5029A7 = 0xC3;
    McaSet(MCA_CAMDIST, 250, 0);
    CK(McaGet(MCA_CAMDIST) == 250);
    *(BYTE *)0x5029A7 = 0xC3;
    {
        float d1, d2;
        DWORD e;
        __asm {
            mov eax, offset g_pl
            mov ecx, 5029A1h
            call ecx
            fstp d1
            mov e, eax
        }
        CK(d1 == 2000.0f && e == *(DWORD *)(g_pl + 0x70));
        g_cam.on = 1, McaTick();
        CK(McaWhy(MCA_CAMDIST) && strlen(McaWhy(MCA_CAMDIST)) <= 40);
        __asm {
            mov eax, offset g_pl
            mov ecx, 5029A1h
            call ecx
            fstp d2
        }
        CK(d2 == 800.0f);                                       // under the shoulder camera: the game's
        g_cam.on = 0;
    }
    McaSet(MCA_CAMDIST, 100, 0);
    memcpy((void *)0x5029A7, save, 1);
    CK(Stock());

    // ---- Enemy Size: own sizes, shapes, exact way back, the kinds left alone, a list that is broken or endless
    Being(3, 8, 0.75f), Being(4, 2, 0.6431f), Being(5, 16, 2.0f), Being(6, 9, 0.5f), Being(7, 7, 1.0f), Being(8, 5, 2.0f);
    *(int *)(g_info[8] + 0x40) = 8;
    McaSet(MCA_ESIZE, 200, 0), McaTick(), McaTick(), McaTick();
    CK(SIZE(3) == 1.5f && SIZE(4) == 0.6431f * 2 && SIZE(5) == 2.0f && SIZE(6) == 0.5f && SIZE(7) == 2.0f && SIZE(8) == 2.0f);
    CK(RAD(3) == 150.0f && RAD(7) == 200.0f && RAD(6) == 50.0f && (*(int *)(g_work[7] + 0x5C) & 8) && *(float *)(g_mover[7] + 0x7C) == 100.0f);
    SIZE(4) = 0.7f, McaTick();                                  // the game gives it its size only now
    CK(SIZE(4) == 1.4f && RAD(4) == 0.6431f * 100 * 2);         // its shape was not made anew: our factor is in it once, not twice
    SIZE(4) = 0.6f, RAD(4) = 60.0f, McaTick();                  // size and shape made anew
    CK(SIZE(4) == 0.6f * 2 && RAD(4) == 120.0f);
    SIZE(4) = 0.7f, McaTick();
    *(int *)(g_work[3] + 0x3C) = 0x0B, g_boneCalls = 0;         // one died
    McaSet(MCA_ESIZE, 100, 0), McaTick();
    CK(SIZE(4) == 0.7f && SIZE(7) == 1.0f && RAD(7) == 100.0f && !(*(int *)(g_work[7] + 0x5C) & 8) && g_boneCalls == 1 && g_boneTo == 1.0f);
    CK(SIZE(3) == 1.5f && g_mcaSzN == 1);                       // the dead one stays as it lies
    *(int *)(g_work[3] + 0x3C) = 1, McaTick();                  // (and gets its own back if it rises)
    CK(SIZE(3) == 0.75f && g_mcaSzN == 0);
    McaSet(MCA_ESIZE, 50, 0), McaTick();
    Reset(), Being(20, 8, 1.0f), McaTick();                     // another room
    CK(SIZE(20) == 0.5f && g_mcaSzN == 1);
    *(BYTE **)(g_work[20] + 0x2C) = SLOT(20), McaTick();        // a list that bites its tail
    CK(!g_mcaFault && SIZE(20) == 0.5f && McaList() == 300);
    *(BYTE **)(g_work[20] + 0x2C) = junk, McaTick();            // no task
    CK(!g_mcaFault && McaList() == 1);
    MC_I(0xFCEFC0) = 0x7FFF0000, McaTick();
    CK(!g_mcaFault && McaList() == 0);
    McaSet(MCA_ESIZE, 100, 0), McaTick();

    // the same place of the task table, another being: Walter where a monster of double size was, the same room; then the same kind in another room
    Reset(), Being(9, 8, 1.0f), McaSet(MCA_ESIZE, 200, 0), McaTick();
    CK(SIZE(9) == 2.0f);
    Reset(), Being(9, 16, 1.0f), McaTick(), McaTick();
    CK(SIZE(9) == 1.0f && g_mcaSzN == 0);
    Reset(), Being(9, 8, 1.0f), McaTick();
    CK(SIZE(9) == 2.0f);
    Reset(), Being(9, 8, 2.0f), MC_I(0xFD5A94) = 6, MC_I(0xFD5AA0) = 1, McaTick();
    CK(SIZE(9) == 2.0f);                                        // while the room changes: nothing
    MC_I(0xFD5AA0) = 0, McaTick();
    CK(SIZE(9) == 4.0f);                                        // (2.0 is the new one's own size here)
    McaSet(MCA_ESIZE, 100, 0), McaTick();
    CK(SIZE(9) == 2.0f && RAD(9) == 200.0f);

    // ---- Hit Each Other: out in a boss fight, back after it
    Reset(), Being(1, 8, 1.0f);
    McaSet(MCA_HITEACH, 1, 0), McaTick();
    CK(*(BYTE *)0x44F8AE == 3 && *(BYTE *)0x44F8CA == 3 && *(BYTE *)0x44F8D2 == 3 && *(BYTE *)0x44F8CB == 2 && *(BYTE *)0x44F8AD == 3);
    Being(2, 16, 1.0f), McaTick();
    CK(Stock() && McaWhy(MCA_HITEACH) && McaGet(MCA_HITEACH) == 1);
    Reset(), Being(1, 8, 1.0f), McaTick();
    CK(*(BYTE *)0x44F8AE == 3 && !McaWhy(MCA_HITEACH));
    MC_I(0xFD5A90) = 9, McaTick();
    CK(Stock());
    McaSet(MCA_HITEACH, 0, 0), McaTick();
    CK(Stock());

    // ---- Defeat All
    Reset();
    CK(McaActWhy(MCAQ_DEFEAT, 0) && !McaAct(MCAQ_DEFEAT, 0, 0) && strlen(McaActWhy(MCAQ_DEFEAT, 0)) <= 40);   // nobody
    Being(1, 8, 1.0f), Being(2, 11, 1.0f), Being(3, 13, 1.0f), Being(4, 16, 1.0f), Being(5, 10, 1.0f), Being(6, 12, 1.0f);
    *(int *)(g_work[6] + 0x40) = 0;                             // Cynthia's ghost
    *(int *)(g_work[5] + 0x3C) = 0x0B;                          // dead already
    CK(!McaActWhy(MCAQ_DEFEAT, 0) && McaActAsk(MCAQ_DEFEAT, 0) && strlen(McaActAsk(MCAQ_DEFEAT, 0)) <= 60);
    g_mcV[MC_STAND] = 1;
    CK(McaActWhy(MCAQ_DEFEAT, 0));
    g_mcV[MC_STAND] = 0, g_open = 1;
    CK(McaAct(MCAQ_DEFEAT, 0, 0) && !McaAct(MCAQ_DEFEAT, 0, 0));
    McaTick(), McaTick();
    CK(g_recN == 0 && g_mcaQ.act);                              // the menu is open
    g_open = 0, McaTick();
    CK(!g_mcaQ.act && g_mcaFN == 2 && g_recN == 0);
    g_fpsGate = 0, McaTick();
    CK(g_recN == 0);                                            // not on a tick on which nobody reads it
    g_fpsGate = 1, McaTick();
    CK(g_recN == 2 && *(int *)0xFCE8B0 == (int)(ULONG_PTR)g_recs[0] && MC_I(0xFCE8B8) == 2);
    for (i = 0; i < 2; ++i) {
        const float *r = (const float *)g_recs[i];
        CK(*(int *)&r[8] == 0x25 && *(int *)&r[9] == 0x0D && *(BYTE **)&r[16] == SLOT(i + 1) && *(DWORD *)&r[17] == 0 && r[11] == (i ? 1.0f : 100000.0f));
        CK(fabsf(r[4] - 0.6f) < 1e-6f && r[5] == 0 && fabsf(r[6] - 0.8f) < 1e-6f);
        CK(*(int *)&g_hp[i + 1][8] == 0x25 && *(int *)&g_hp[i + 1][7] == 0);   // the kill's number; never the serial
    }
    McaTick();
    CK(g_recN == 2);                                            // ten ticks between two hits
    g_hp[1][0] = 0.0f, *(int *)(g_work[2] + 0x3C) = 0x0A, McaTick();
    CK(g_mcaFN == 0 && g_mcaFell == 2 && g_recN == 2);
    // the room changes, a load, death: over at once, nothing more is posted
    for (k = 0; k < 4; ++k) {
        Reset(), Being(1, 8, 1.0f), g_say[0] = 0;
        CK(McaAct(MCAQ_DEFEAT, 0, 0));
        if (k == 3) g_qsLoading = 1, McaTick(), g_qsLoading = 0;
        else {
            McaTick();
            if (k == 0) MC_I(0xFD5A94) = 6;
            if (k == 1) MC_F(0x10A0F28) = 0.0f;
            if (k == 2) MC_I(0xFCEFC0) = 0;
        }
        McaTick();
        CK(g_mcaFN == 0 && !g_mcaQ.act && g_recN == 0);
    }
    Reset(), Being(1, 8, 1.0f), McaAct(MCAQ_DEFEAT, 0, 0), MC_I(0xFCE8B4) = 0, g_asked = 0, McaTick(), McaTick();
    CK(g_recN == 0 && !g_asked && !g_mcaFault);                             // the game's list is not set up

    // ---- Keep Cheats, the ini, foreign bytes
    Reset();
    McaSet(MCA_ESIZE, 150, 1), McaSet(MCA_HITEACH, 1, 0);
    CK(GetPrivateProfileIntA("Menu", "EnemySize", 0, g_ini) == 150 && GetPrivateProfileIntA("Menu", "HitEachOther", 7, g_ini) == 7);
    McaKeep();
    CK(GetPrivateProfileIntA("Menu", "HitEachOther", 7, g_ini) == 1 && GetPrivateProfileIntA("Menu", "HoldToFire", 7, g_ini) == 7);
    McaSet(MCA_HITEACH, 0, 0), McaSet(MCA_ESIZE, 100, 0);
    McaLoad();
    CK(McaGet(MCA_ESIZE) == 100);                               // Keep Cheats is off
    WritePrivateProfileStringA("Menu", "KeepCheats", "1", g_ini), McaLoad();
    CK(McaGet(MCA_ESIZE) == 150 && McaGet(MCA_HITEACH) == 1 && Stock());
    McaTick();
    CK(*(BYTE *)0x44F8AE == 3 && !g_mcaPend[MCA_HITEACH]);
    *(BYTE *)0x52FB01 = 0xCC, *(BYTE *)0x5029A6 = 0xCC;
    CK(McaWhy(MCA_FIRE) && McaWhy(MCA_CAMDIST));
    McaSet(MCA_FIRE, 1, 0), McaSet(MCA_CAMDIST, 200, 0);
    CK(McaGet(MCA_FIRE) == 0 && McaGet(MCA_CAMDIST) == 100 && *(BYTE *)0x52FAFC == 0x89 && *(BYTE *)0x5029A1 == 0xD9);
    *(BYTE *)0x52FB01 = 0x01, *(BYTE *)0x5029A6 = 0x70;

    // ---- a fault: everything back, off for the session, said once
    McaSet(MCA_FIRE, 1, 0), McaSet(MCA_CAMDIST, 200, 0);
    Being(1, 8, 1.0f), Being(2, 8, 1.0f), McaTick();
    CK(SIZE(1) == 1.5f && !Stock());
    *(BYTE **)(SLOT(2) + 0x408) = (BYTE *)0x7FFF0000;
    McaTick();
    CK(g_mcaFault && Stock() && McaWhy(MCA_ESIZE) && McaActWhy(MCAQ_DEFEAT, 0) && McaGet(MCA_FIRE) == 0);
    k = g_logs;
    McaTick(), McaSet(MCA_FIRE, 1, 0);
    CK(g_logs == k && Stock());
    DeleteFileA(g_ini);
    printf("menucheat_a_host_test: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
