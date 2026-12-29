// stalecomp_test.c: v3.100.1 SPIRIT: a companion pointer that outlived its task. The figure that waits in the subway
// (0x4ED4F0) writes [0xFD5A50] and her destroy function (0x4ED4C0) does not clear it; the next task in her slot (a Sniffer
// Dog, a ghost) was taken for Cynthia: a person's soul fire, and its work's first floats read as pointers to her health
// (C0000005, read of C3C80000 = -400.0). The functions are the shipped ones (stalecomp_extract.py). The game's own
// addresses lie inside this exe's image: it is linked at 0x400000, /FIXED, and g_space is a 17 MB array.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <float.h>
#include "../src/pools_sim.h"
#include "../src/collision_sim.h"
#include "../src/depthfix_sim.h"
#include "../src/spiritfire_sim.h"
static int g_n, g_bad;
#define CK(c, w) (++g_n, (c) ? 0 : (++g_bad, printf("FAIL line %d: %s: %s\n", __LINE__, w, #c)))
static BYTE g_space[0x1100000];

// ---- what the extracted code needs
enum { GVK_ACTOR, GVK_WALL, GVK_ROOM302 };
enum { SV_SOUL_PLAYER = 0x40, SV_SOUL_NPC = 0x41, GV_MAX = 8 };
typedef struct { const BYTE *task; BYTE *model; short type; float heat, age; } SvSoul;
typedef struct { const BYTE *task, *rec; BYTE *model, *recModel; DWORD fn; short type; BYTE kind; } GvEnt;
typedef struct { BYTE *model; const BYTE *task; int kind; } DfxEnt;
typedef struct { int x; } FiEnt;
enum { FI_PD_PLAIN };
static FiEnt g_fiAny;
static GvEnt g_gv[GV_MAX];
static int g_gvN, g_soulN, g_note;
static SvSoul g_soul;
static BYTE g_svNoSoul[0x13], g_thermGhost[0x13], g_thermCold[0x13];
static float g_soulFadeS = 6.0f, g_dfAge = -1.0f;
static void Log(const char *f, ...) { (void)f; }
static void ThermNote(int cls, int type, DWORD fn) { (void)cls, (void)type, (void)fn; }
static void GvFrameBegin(void) {}
static void GvNote(int kind, int type, DWORD fn) { (void)kind, (void)type, (void)fn; }
static int McInvHides(const BYTE *m) { (void)m; return 0; }
static int ThermLiving(const BYTE *t, const BYTE *m) { (void)t, (void)m; return 0; }
static void SvNpcNote(int which, DWORD fn) { (void)fn, g_note = which; }
static float DfHeat(const BYTE *task, float T) { (void)task, (void)T; g_dfAge = 1.5f; return 0.75f; }  // dead for 1.5 s
static void SvSoulAdd(const BYTE *task, BYTE *model, int type, float heat, float age)
{
    g_soul.task = task, g_soul.model = model, g_soul.type = (short)type, g_soul.heat = heat, g_soul.age = age, ++g_soulN;
}
static int GtFadeFixNow(void) { return -1; }
static int PaIsMe(const void *t) { (void)t; return 0; }  // v3.102.0 PLAYAS
static BYTE *DfxPeWeapon(void) { return NULL; }
static void FiFrameTick(void) {}
#include "out/stalecomp_code.h"

static volatile LONG g_faults;
static ULONG_PTR g_faultAt;
static LONG CALLBACK Watch(EXCEPTION_POINTERS *e)  // the fault watch: a fault that a __try swallows counts too
{
    if (e->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && !g_faults++) g_faultAt = e->ExceptionRecord->ExceptionInformation[1];
    return EXCEPTION_CONTINUE_SEARCH;
}
#define DW(p) (*(DWORD *)(p))
#define FL(p) (*(float *)(p))
#define PT(p) (*(const void **)(p))
static __declspec(align(16)) BYTE g_work[0x400], g_model[0x100], g_rec[0x40], g_hpRec[0x40];
static float g_hp, g_hpMax;
static BYTE *Slot(int i, DWORD fn, int type)  // a task in slot i, all blocks clean, its model at (-400, 0, 65)
{
    BYTE *t = TaskSlotAt(i);
    memset(t, 0, TP_REC), memset(g_work, 0, sizeof g_work), memset(g_model, 0, sizeof g_model), memset(g_rec, 0, sizeof g_rec);
    DW(t + 0x404) = fn, PT(t + 0x408) = g_work, PT(t + 0x41C) = g_rec, *(short *)(t + 0x414) = (short)type;
    PT(g_rec + 0x14) = g_model;
    FL(g_model + 0x10) = -400.0f, FL(g_model + 0x18) = 65.0f;
    return t;
}
static BYTE *Enemy(int i, DWORD fn, int type)  // an enemy's work: its position first, its type at +0x20, its health at +0x34
{
    BYTE *t = Slot(i, fn, type);
    FL(g_work) = -400.0f, FL(g_work + 4) = -300.0f, FL(g_work + 8) = 65.0f;  // read as pointers: C3C80000, C3960000
    *(short *)(g_work + 0x20) = (short)type, PT(g_work + 0x34) = g_hpRec;
    FL(g_hpRec) = 30.0f, FL(g_hpRec + 4) = 120.0f;
    return t;
}
static BYTE *Companion(int i, DWORD fn)  // an EileenWork: two pointers to floats first
{
    BYTE *t = Slot(i, fn, 0);
    g_hp = 50.0f, g_hpMax = 200.0f;
    PT(g_work) = &g_hp, PT(g_work + 4) = &g_hpMax, PT(g_work + 0x18) = g_model;
    return t;
}
static float Hp(void)  // SfReadHp of the soul collected last
{
    SfFire f;
    SfIn in;
    memset(&f, 0, sizeof f), memset(&in, 0, sizeof in);
    in.hp = -1.0f;
    SfReadHp(&g_soul, &f, &in);
    return in.hp;
}
static void Collect(const BYTE *t) { g_soulN = g_gvN = 0, g_note = -1, memset(&g_soul, 0, sizeof g_soul), GvCollect(t, g_model); }
static void Stale(DWORD at, const char *who)  // the pointer at `at` names slot 7, which has another task now
{
    const int k = at == 0xFCE6B4 ? 1 : 2;
    int type, kind, pd;
    float p[3], own;
    DfxEnt e;
    BYTE *t = Enemy(7, 0x492C00, 0x0A);
    DW(0xFCE6B4) = DW(0xFD5A50) = 0, DW(at) = (DWORD)(ULONG_PTR)t;
    g_faults = 0;
    CK(ThermClassify(t, 0, &kind, &type) == 1 && type == 0x0A, who);  // hot as the dog it is: it cools when it is dead
    Collect(t);
    CK(g_soulN == 1 && g_soul.type == 0x0A && g_note == -1, who);     // a monster's fire, no "Cynthia"
    CK(g_soul.heat == 0.75f && g_soul.age == 1.5f, who);              // it goes out after its death
    CK(Hp() == 0.25f, who);                                           // its own health
    g_soul.type = SV_SOUL_NPC;                                        // (whatever the list says: her work is not read from a dog's)
    CK(Hp() == -1.0f, who);
    CK(!TpPos(k, p), who);                                            // no heeled prints under a dog
    CK(FiSeeHead(t, &pd, &own) != NULL, who);                         // Fade In knows it
    CK(DfxKindNow(t, g_model) == -1, who);
    e.model = g_model, e.task = t, e.kind = k == 1 ? DFK_EILEEN : DFK_CYNTHIA;
    CK(!DfxStill(&e), who);
    if (g_faults) printf("%s: %ld fault(s), the first a read of %08lX\n", who, g_faults, (DWORD)g_faultAt);
    CK(!g_faults, who);
    t = Enemy(7, 0x4B2C30, 0x0C);                                     // a ghost in her slot: hidden / glowing, no soul fire
    CK(ThermClassify(t, 0, &kind, &type) == 2 && type == 0x0C, who);
    Collect(t);
    CK(g_soulN == 0 && g_gvN == 1, who);
    t = Slot(7, 0, 0);                                                // the freed slot
    CK(!TpPos(k, p), who);
    t = Slot(7, 0x401000, 0);                                         // any other task without a type: nobody
    CK(ThermClassify(t, 0, &kind, &type) == 0, who);
    Collect(t);
    CK(g_soulN == 0, who);
}
static void Live(DWORD at, DWORD fn, const char *who)  // she herself: as in v3.100.0
{
    const int k = at == 0xFCE6B4 ? 1 : 2;
    int type, kind, pd;
    float p[3], own;
    DfxEnt e;
    BYTE *t = Companion(9, fn);
    DW(0xFCE6B4) = DW(0xFD5A50) = 0, DW(at) = (DWORD)(ULONG_PTR)t;
    g_faults = 0;
    CK(ThermClassify(t, 0, &kind, &type) == 1 && type == 0, who);
    Collect(t);
    CK(g_soulN == 1 && g_soul.type == SV_SOUL_NPC && g_soul.heat == 1.0f && g_soul.age == -1.0f && g_note == k - 1, who);
    CK(Hp() == 0.25f, who);
    CK(TpPos(k, p) && p[0] == -400.0f, who);
    CK(FiSeeHead(t, &pd, &own) == NULL, who);
    CK(DfxKindNow(t, g_model) == (k == 1 ? DFK_EILEEN : DFK_CYNTHIA), who);
    e.model = g_model, e.task = t, e.kind = k == 1 ? DFK_EILEEN : DFK_CYNTHIA;
    CK(DfxStill(&e), who);
    CK(!g_faults, who);
}
int main(void)
{
    const ULONG_PTR a = (ULONG_PTR)g_space;
    if (a > 0xE00000 || a + sizeof g_space < TpEnd(TP_MAX_N) || (ULONG_PTR)GetModuleHandleA(NULL) != 0x400000) {
        printf("FAIL: the game's addresses are not inside this exe (%p)\n", (void *)g_space);
        return 2;
    }
    g_thermGhost[0x0C] = 1;
    AddVectoredExceptionHandler(1, Watch);
    Live(0xFCE6B4, 0x44ADE0, "Eileen"), Live(0xFCE6B4, 0x44B110, "Eileen, the last fight"), Live(0xFCE6B4, 0x44B3D0, "Eileen, idle");
    Live(0xFD5A50, 0x4ED000, "Cynthia"), Live(0xFD5A50, 0x4ED4F0, "Cynthia, the figure that waits");
    Stale(0xFD5A50, "a dog in Cynthia's slot"), Stale(0xFCE6B4, "a dog in Eileen's slot");
    printf("stalecomp: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
