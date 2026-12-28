// v3.98.0 ARM: native test of src\earm_sim.h and src\earm.inc (test\build_earm_test.cmd): her reaching hand in Room 302, the door that waits for it.
// The real files run against a stand-in for the game at the game's own addresses (linked at 0x200000, a block behind the code; the four sites hold the
// game's own bytes and are called as code). Checked: the arm against Playable Eileen's own numbers (earm_data.h, and all of them with an argument:
// earm_test.exe full.bin), her sixteen scenes of a wait frame by frame, every rule of her list, Henry, another mod's jump at a site, a fault.
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#pragma bss_seg(".zgame")
__declspec(align(4096)) static BYTE g_arena[0x1200000];
#pragma bss_seg()
#define MD(a) (*(volatile DWORD *)(ULONG_PTR)(a))
#define MF(a) (*(volatile float *)(ULONG_PTR)(a))
#define P0 0x10A0F20u
static int g_bad, g_n, g_anom;
static char g_lastLog[700], g_all[20000];
static void Check(int ok, int line, const char *what) { ++g_n; if (!ok) ++g_bad, printf("FAIL line %d: %s   (last log: %s)\n", line, what, g_lastLog); }
#define T(c) Check((c) != 0, __LINE__, #c)
static void LogV0(const char *f, va_list a)
{
    _vsnprintf_s(g_lastLog, sizeof g_lastLog, _TRUNCATE, f, a);
    if (strlen(g_all) + strlen(g_lastLog) + 2 < sizeof g_all) strcat(g_all, g_lastLog), strcat(g_all, "\n");
}
static void Log(const char *f, ...) { va_list a; va_start(a, f); LogV0(f, a); va_end(a); }
static void LogAnomaly(const char *w, const char *f, ...) { va_list a; (void)w; ++g_anom; va_start(a, f); LogV0(f, a); va_end(a); }
static int LogQuota(volatile LONG *q, LONG m) { return InterlockedIncrement(q) <= m; }
static int Said(const char *s) { return strstr(g_all, s) != NULL; }
// what earm.inc finds around it in the dll
typedef int(__cdecl *Fn0)(void);
typedef int(__cdecl *Fn2)(int, int);
typedef struct { DWORD va; BYTE stock[8]; int len; } Site;
typedef struct { DWORD va; int len; BYTE b[8], stock[8]; } GpPatch;
static int g_failSite = -1;
static void GpBranch(GpPatch *p, DWORD va, BYTE op, const void *to, int len)
{
    const DWORD rel = (DWORD)(ULONG_PTR)to - (va + 5);
    p->va = va, p->len = len, memcpy(p->stock, (void *)(ULONG_PTR)va, len), p->b[0] = op, memcpy(p->b + 1, &rel, 4);
}
static int GpApplyAll(const GpPatch *p, int n, const char *w)  // (as gameplay.inc: a failed write puts everything back)
{
    int i;
    (void)w;
    for (i = 0; i < n; ++i) {
        if (i == g_failSite) { while (i-- > 0) memcpy((void *)(ULONG_PTR)p[i].va, p[i].stock, p[i].len); return 0; }
        memcpy((void *)(ULONG_PTR)p[i].va, p[i].b, p[i].len);
    }
    return 1;
}
#include "../src/r302_sim.h"
#include "../src/ebody_rows_sim.h"
#include "../src/earm_sim.h"
static R3Export g_ours;
static R3PeYield g_hers;
#define SH4R_Room302 g_ours
static const R3PeYield *g_r3Yield;
#define HY_P ((BYTE *)(ULONG_PTR)0x10A0F20)
#define HY_OBJ (HY_P + 0xC0)
#define HY_STAGE (*(volatile const DWORD *)(ULONG_PTR)0xFD5A90)
#define HY_DRAWN ((const float *)(ULONG_PTR)0xFD5AC0)
#ifndef R3_EBODY
#define R3_EBODY 8u
#endif
static int HyFinite(float v) { return v - v == 0.0f; }
static float HyRateK(int fps) { return fps >= 10 && fps <= 240 && fps != 30 ? 30.0f / (float)fps : 1.0f; }
enum { HY_WHO_HENRY, HY_WHO_EILEEN };  // v3.100.0 HENRY: whose body it is, his row, his host, his three pointers
enum { HYK_HAND, HYK_N }; enum { HY_HOST_WAIT, HY_HOST_PE, HY_HOST_NATIVE };
static struct { int built, hidden, who; float fx, fz; } g_hy;
static int g_hyIdx[HYK_N], g_hyHost, g_hyNative, g_hyHandNo, g_r3Decided; static HMODULE g_r3Pe; static DWORD g_r3PeVer;
static void (*g_hyArmTick)(void), (*g_hyArmEnd)(int go), (*g_hyArmDraw)(const BYTE *mdl, float *mats);
typedef struct { DWORD d[4]; } EbPeState;
enum { EB_PART_OK = 0, EB_PART_BAD = 1 };
#define EB_PE_MAGIC 1u
#define EB_VARIANT_MAGIC 2u
static int g_partBad;
#define g_mine g_hy.built  // (her body stands)
static int EbPart(const char *n, unsigned m, unsigned s, const void **out) { (void)n, (void)m, (void)s; *out = NULL; return g_partBad ? EB_PART_BAD : EB_PART_OK; }
static long g_ebSerial = 1;
static void (*g_ebArmTick)(void), (*g_ebArmEnd)(int go), (*g_ebArmDraw)(const BYTE *mdl, float *mats);
static float g_val[EYK_N];
static float EyVal(int k) { return g_val[k]; }
static double g_now;
#define EA_NOW g_now
#include "../src/earm.inc"
#include "earm_data.h"

// ---------------------------------------------------------------- the game
static int g_started, g_callback, g_asked; static DWORD g_exitAtStart, g_ediSeen;
static int __cdecl G_Change(void) { ++g_started; g_exitAtStart = MD(0xFD5C3C); return 1; }
static int __cdecl G_Door(int a, int b) { (void)a, (void)b; ++g_asked; return g_callback; }
static __declspec(naked) void G_Turned(void) { __asm { mov g_ediSeen, edi
    mov eax, [edi]
    ret } }
static void Jump(DWORD va, void *f) { BYTE *p = (BYTE *)(ULONG_PTR)va; p[0] = 0xE9; *(int *)(p + 1) = (int)((BYTE *)f - (p + 5)); }
static void Stock(void)  // the four sites with the game's own bytes, each followed by a return
{
    int i;
    for (i = 0; i < 4; ++i) memcpy((void *)(ULONG_PTR)kEaSites[i].va, kEaSites[i].stock, 5), *(BYTE *)(ULONG_PTR)(kEaSites[i].va + 5) = 0xC3;
    Jump(0x4F72F0, G_Change), Jump(0x4FFD60, G_Turned), Jump(0x4FCFA0, G_Door), Jump(0x44BDD0, G_Door), Jump(0x4FD010, G_Door);
}
static int g_regsBad;
static DWORD ExitRead(void)
{
    DWORD r, c, d;
    __asm {
        mov ecx, 0x11223344
        mov edx, 0x55667788
        mov eax, 0x4F7452
        call eax
        mov r, eax
        mov c, ecx
        mov d, edx
    }
    if (c != 0x11223344 || d != 0x55667788) ++g_regsBad;
    return r;
}
static int Gate(void) { return ((Fn0)0x4F745B)(); }
static int Pending(void) { return ((Fn0)0x4F72D0)(); }
static int g_turn;
static int Turned(int v)
{
    int r;
    g_turn = v;
    __asm {
        push edi
        lea edi, g_turn
        mov eax, 0x4FFF21
        call eax
        pop edi
        mov r, eax
    }
    return r;
}
typedef struct { BYTE o[0x430], d[0x40], node[0x10]; } Obj;
static Obj g_thing;
static BYTE g_st[0x40], g_room[4 + 2 * 0x38], g_pairs[8], g_inst[0x60], g_ev[0x10]; static DWORD g_cbs[4]; static BYTE *g_ent[2];
static void Fresh(void)  // the game's memory, our state and the install, all new
{
    int i; float *a; BYTE *e = g_room + 4;
    memset((void *)(ULONG_PTR)0xFD0000, 0, 0x10000), memset((void *)(ULONG_PTR)0x10A0000, 0, 0x10000), memset((void *)(ULONG_PTR)0x13D0000, 0, 0x10000), memset((void *)(ULONG_PTR)0x620000, 0, 0x20000);
    Stock();
    MD(0x5D5248) = 60, MD(0xFD5A90) = 1, MD(0xFD5A94) = 1;
    memset(&g_thing, 0, sizeof g_thing);
    *(BYTE **)(g_thing.o + 0x41C) = g_thing.d, g_thing.d[0xC] = 1, *(WORD *)(g_thing.d + 6) = 9, *(BYTE **)(g_thing.node + 4) = g_thing.o;
    a = (float *)(g_thing.d + 0x30), a[0] = 399.9f, a[1] = -74.6f, a[2] = -206.4f;
    *(DWORD *)g_st = 5, *(DWORD *)(g_st + 4) = 4, *(BYTE **)(g_st + 8) = g_pairs, *(DWORD **)(g_st + 0xC) = g_cbs, *(BYTE **)(g_st + 0x10) = g_room;
    for (i = 0; i < 4; ++i) g_pairs[2 * i] = 1, g_pairs[2 * i + 1] = (BYTE)(2 + i), g_cbs[i] = 0x4FCFA0;
    memset(g_room, 0, sizeof g_room), g_room[0] = 2, a = (float *)e;
    a[0] = 426.4f, a[1] = -419.4f, a[2] = 405, e[0xC] = 3, e[0xD] = 1, a[4] = 426.4f, a[5] = -1.3f, a[6] = 557.8f;
    e += 0x38, a = (float *)e, a[0] = -900, a[2] = 100, a[4] = -900, a[6] = 250, e[0xC] = 2, e[0xD] = 1;
    MD(0x630000) = (DWORD)(ULONG_PTR)g_st, MD(0x13D8200) = (DWORD)(ULONG_PTR)g_thing.node;
    g_callback = 1, g_started = g_asked = 0, g_exitAtStart = 0;
    memset(&g_eaArm, 0, sizeof g_eaArm), memset(&g_eaHold, 0, sizeof g_eaHold);
    g_eaHold.lastExitT = -9, g_eaPending = 0, g_eaTaken = g_eaFault = g_eaSaid = 0, g_eaModelOf = NULL, g_eaSpeed = 0, g_eaBody = 0;
    g_eaLogs = g_eaFaultLogs = 0, g_all[0] = 0, g_anom = 0, g_failSite = -1, g_partBad = 0;
    g_ebArmTick = NULL, g_ebArmEnd = NULL, g_ebArmDraw = NULL;
    g_hy.built = 1, g_hy.who = HY_WHO_EILEEN, g_hyIdx[HYK_HAND] = 0, g_hyNative = g_hyHandNo = g_eaHisTried = g_eaHisSaid = 0, g_hyHost = HY_HOST_PE, g_r3Pe = (HMODULE)1, g_r3Decided = 1, g_hyArmTick = NULL, g_hyArmEnd = NULL, g_hyArmDraw = NULL, g_hy.hidden = 0, g_hy.fx = 1, g_hy.fz = 0, g_ebSerial = 1;
    memset(&g_ours, 0, sizeof g_ours), memset(&g_hers, 0, sizeof g_hers);
    g_ours.offer = 1 | 2 | 4 | 8 | 16, g_hers.version = 2, *(unsigned *)&g_hers.yield = 8 | 16, *(LONG *)&g_hers.decided = 1, g_r3Yield = &g_hers;
    g_val[EYK_ARM] = 1, g_val[EYK_ARMNEAR] = 0.35f, g_val[EYK_ARMDELAY] = 0.5f;
    g_now = 100;
}
static void Place(float ex, float ez, float step)
{
    float *q = (float *)HY_OBJ;
    MF(0xFD5AC0 + 48) = ex, MF(0xFD5AC0 + 52) = -322, MF(0xFD5AC0 + 56) = ez;
    MF(P0 + 0x40) = ex, MF(P0 + 0x44) = -15, MF(P0 + 0x48) = ez, MF(P0 + 0x70) = ex - step, MF(P0 + 0x78) = ez;
    q[0] = 0, q[1] = 0.70710678f, q[2] = 0, q[3] = 0.70710678f, q[4] = ex - 20, q[5] = 0, q[6] = ez;
}
#define DOOR1 ((DWORD)(ULONG_PTR)(g_room + 4))
#define DOOR2 (DOOR1 + 0x38)
static int Frame(DWORD press)  // one frame at the door, in the game's order; 1 = the room change starts in it
{
    const int was = g_started;
    g_now += 1.0 / (double)MD(0x5D5248);
    MD(0xFD5C3C) = MD(0x10A1914) ? 0 : press;
    if (g_ebArmTick) g_ebArmTick();
    if (ExitRead()) Gate();
    MD(0xFD5C3C) = 0;
    return g_started - was;
}
static void AtDoor(void) { int i; Fresh(), EaInstall(0, "test"), Place(321.4f, 470.0f, 0); for (i = 0; i < 20; ++i) Frame(0); }

// ---------------------------------------------------------------- the arm against her numbers
static float g_worst[4];
static BYTE g_mdl[0x4000];
static const BYTE *Model(int n, const unsigned char *par, const float *bind16)
{
    memset(g_mdl, 0, sizeof g_mdl);
    *(DWORD *)g_mdl = 0xFFFF0003u, *(DWORD *)(g_mdl + 0xC) = n, *(DWORD *)(g_mdl + 0x10) = 0x40, *(DWORD *)(g_mdl + 8) = 0x200;
    memcpy(g_mdl + 0x40, par, n), memcpy(g_mdl + 0x200 + 16 * 64, bind16, 64);
    return g_mdl;
}
static void Worst(int k, float d) { d = fabsf(d); if (!(d <= g_worst[k])) g_worst[k] = d; }
static int SolveOne(const EaModel *md, const float *pose, const float *r)  // one row of arm_solve.csv; 1 = the answer is hers
{
    static const int at[5] = { 12, 13, 14, 15, 25 };
    static float m[128 * 16];
    EaSolved s;
    int i, k, ok;
    memset(&s, 0, sizeof s), memcpy(m, pose, md->n * 64);
    ok = EaSolve(md, m, r + 2, r[1], r[5], r[6], r[7] != 0 ? r + 8 : NULL, r[0], &s);
    if (ok != (int)r[11]) return 0;
    for (i = 0; i < 5; ++i) for (k = 0; k < 3; ++k) Worst(0, m[at[i] * 16 + 12 + k] - r[12 + i * 3 + k]);
    for (i = 0; i < 3; ++i) for (k = 0; k < 3; ++k) Worst(1, m[16 * 16 + i * 4 + k] - r[27 + i * 3 + k]);
    if (ok) Worst(2, s.elbowDeg - r[36]), Worst(2, s.twistDeg - r[37]), Worst(3, s.goalGap - r[38]);
    return 1;
}
static void WorstCheck(const char *what, int n)
{
    printf("%s: %d solves, worst: joints %.5f units, hand %.6f, angles %.4f deg, gap %.4f\n", what, n, g_worst[0], g_worst[1], g_worst[2], g_worst[3]);
    T(g_worst[0] < 0.01f && g_worst[1] < 0.001f && g_worst[2] < 0.05f && g_worst[3] < 0.02f);
    memset(g_worst, 0, sizeof g_worst);
}
static void Arms(const char *full)
{
    static float pose[128 * 16], row[39];
    EaModel md;
    int p, i, n = 0;
    for (p = 0; p < 3; ++p) {
        T(EaModelMake(&md, kPose[p].par, kPose[p].bones, kPose[p].bind16));
        for (i = 0; i < kPose[p].solves; ++i, ++n) if (!SolveOne(&md, kPose[p].mats[0], kPose[p].solve[i])) T(!"the solve's answer is hers");
    }
    WorstCheck("arm", n);
    if (full) {
        FILE *f = fopen(full, "rb");
        DWORD np, h[2]; BYTE par[128]; float bind[16];
        T(f != NULL);
        if (!f) return;
        n = 0, fread(&np, 4, 1, f);
        while (np--) {
            fread(h, 4, 2, f), fread(par, 1, 128, f), fread(bind, 4, 16, f), fread(pose, 64, h[0], f);
            T(EaModelMake(&md, par, h[0], bind));
            while (h[1]--) { fread(row, 4, 39, f), ++n; if (!SolveOne(&md, pose, row)) T(!"the solve's answer is hers (full)"); }
        }
        fclose(f);
        T(n == 800);
        WorstCheck("arm, all of her data", n);
    }
    // not a body with an arm chain; a point that is no number; no weight: nothing is touched
    { BYTE par[128]; memcpy(par, kPose[0].par, 36), par[15] = 13; T(!EaModelMake(&md, par, kPose[0].bones, kPose[0].bind16) && !md.ok); }
    EaModelMake(&md, kPose[0].par, kPose[0].bones, kPose[0].bind16);
    memcpy(pose, kPose[0].mats[0], md.n * 64);
    { float bad[3] = { 1, 2, 0 }, good[3] = { 300, -200, 0 }; bad[2] = sqrtf(-1.0f);
      T(!EaSolve(&md, pose, bad, 1, 1, 0, NULL, EA_PALM, NULL) && !EaSolve(&md, pose, good, 0, 1, 0, NULL, EA_PALM, NULL) && !memcmp(pose, kPose[0].mats[0], md.n * 64)); }
}
static void Springs(void)  // the spring is exact for any step: one long step is two short ones; it never overshoots; half a second is enough
{
    float a = 0, va = 0, b = 0, vb = 0, worst = 0; int i, k, n = sizeof kSpring / sizeof kSpring[0];
    for (k = 0; k < n; ++k) {  // hers (springs.csv): the four springs at three step lengths; the rates are ours, not the table's
        const float *r = kSpring[k], om = r[1] == 100 ? EA_POINT : r[2] == 1 ? EA_FALL : r[0] == 12 ? EA_RISE_HOLD : EA_RISE;
        float x = r[2], v = 0;
        for (i = 1; i <= (int)r[4]; ++i) EaSpring(&x, &v, r[1], om, r[3] == 0 ? 1 / 30.f : r[3] == 1 ? 1 / 60.f : i % 3 ? 1 / 144.f : 0.05f);
        worst = max(worst, fabsf(x - r[5]) / (r[1] == 100 ? 100 : 1));
        if (r[1] != 100) worst = max(worst, fabsf(EaEased(x) - r[7]));
        T(om == r[0] && fabsf(v - r[6]) < 0.001f * (r[1] == 100 ? 100 : 1));
    }
    printf("springs: %d of her rows, worst %.6f of the way\n", n, worst);
    T(n == 72 && worst < 1e-4f);
    for (i = 0; i < 30; ++i) {
        EaSpring(&a, &va, 1, EA_RISE_HOLD, 1 / 30.f), EaSpring(&b, &vb, 1, EA_RISE_HOLD, 1 / 60.f), EaSpring(&b, &vb, 1, EA_RISE_HOLD, 1 / 60.f);
        T(fabsf(a - b) < 1e-4f && a <= 1.0f);
        if (i == 14) T(EaEased(a) >= EA_FULL);
    }
    T(EaDt(10, 9.98) > 0.019f && EaDt(10, 5) == 0.1f && EaDt(5, 10) == 1.0f / 30.0f);
}

// ---------------------------------------------------------------- her sixteen scenes of a wait, frame by frame (as her spec_host.cpp drives them)
enum { S_DOOR = 1, S_THING = 2, S_HIDE = 4, S_REFUSE = 8, S_LOCKED = 16, S_GIVEUP = 32, S_WALK = 64, S_UNKNOWN = 128, S_NOPRESS = 256, S_REBUILD = 1024 };
static const struct { const char *n; int f, kind; float delay; } kScene[] = {
    { "door", S_DOOR, 0, .5f }, { "door_delay_short", S_DOOR, 0, .2f }, { "door_delay_0", S_DOOR, 0, 0 }, { "door_refuses", S_DOOR | S_REFUSE, 0, .5f },
    { "door_unknown_callback", S_DOOR | S_UNKNOWN, 0, .5f }, { "door_lock_already_set_by_an_event", S_DOOR | S_LOCKED, 0, .5f }, { "door_body_hides", S_DOOR | S_HIDE, 0, .5f },
    { "door_new_body_while_it_waits", S_DOOR | S_REBUILD, 0, .5f }, { "trigger", S_THING, 9, .5f }, { "trigger_given_up", S_THING | S_GIVEUP, 9, .5f }, { "examine", S_THING, 7, .5f },
    { "near_thing_standing", S_THING | S_NOPRESS, 7, .5f }, { "near_thing_walking", S_THING | S_NOPRESS | S_WALK, 7, .5f }, { "near_door_standing", S_DOOR | S_NOPRESS, 0, .5f } };
static void Scene(int h)
{
    const int fps = kHold[h].fps;
    int i, s = 0, k, n = 4 * fps, press = fps / 2, latch = 0, event = 0, lock0 = -1, lock1 = -1, change = -1, evAt = -1, late = -1, lockBad = 0;
    float turned = 0, evLeft = 0, dt = 1.0f / fps, sum = 0, most = 0;
    while (s < (int)(sizeof kScene / sizeof kScene[0]) && strcmp(kScene[s].n, kHold[h].name)) ++s;
    T(s < (int)(sizeof kScene / sizeof kScene[0]));
    Fresh();
    MD(0x5D5248) = fps, g_val[EYK_ARMDELAY] = kScene[s].delay;
    EaInstall(0, "test");
    T(EaTaken() == 16 && g_ebArmTick);
    if (!g_ebArmTick) return;
    *(WORD *)(g_thing.d + 6) = (WORD)kScene[s].kind;
    g_room[0] = 1;
    if (kScene[s].f & S_UNKNOWN) for (i = 0; i < 4; ++i) g_cbs[i] = 0x4FCF00;
    if (kScene[s].f & S_REFUSE) g_callback = -1;
    if (!(kScene[s].f & S_DOOR)) MD(0x630000) = 0;
    if (kScene[s].f & S_LOCKED) MD(0x10A1914) = 1;
    for (k = 0; k < n; ++k) {
        const int f = kScene[s].f, pressed = k == press && !(f & S_NOPRESS), looks = (f & S_THING) && !event;
        int stock = 0, given = 0, was = g_started;
        g_now = 100 + k * (double)dt;
        if ((f & S_HIDE) && k == press + (int)(.1f * fps)) g_hy.hidden = 1;
        if ((f & S_REBUILD) && k == press + (int)(.1f * fps)) g_ebArmEnd(1), ++g_ebSerial;  // release(2) in her tick, the new body in the same tick
        Place(f & S_DOOR ? 321.4f : 285.0f, f & S_DOOR ? 470.0f : -206.4f, f & S_WALK ? 10.5f * 30 / fps : 0);
        MD(0xFD5C3C) = pressed && (f & S_DOOR) ? DOOR1 : 0;
        MD(0x13D7B08) = looks ? (DWORD)(ULONG_PTR)g_thing.o : 0;
        g_ent[1] = g_thing.o, MD(0x13D7B00) = looks ? (DWORD)(ULONG_PTR)g_ent : 0;
        if (pressed && looks) latch = 1, turned = 0;
        if ((f & S_GIVEUP) && k == press + (int)(.3f * fps)) latch = 0;
        if (latch) turned += dt, stock = turned >= .2f, given = Turned(stock);
        MD(0x13D7B14) = latch, MD(0x13D7B18) = given == 1;
        if (given == 1) {
            latch = 0, event = 1, evLeft = 1, evAt = evAt < 0 ? k : evAt;
            *(BYTE **)(g_inst + 0x5C) = g_thing.node, *(BYTE **)(g_ev + 8) = g_inst, MD(0xFD1990) = (DWORD)(ULONG_PTR)g_ev;
        } else if (event && (evLeft -= dt) <= 0) event = 0, MD(0xFD1990) = 0;
        g_ebArmTick();
        if (ExitRead()) Gate();
        MD(0xFD5C3C) = 0;
        if (g_eaPending) lock0 = lock0 < 0 ? k : lock0, lock1 = k;
        lockBad += (int)MD(0x10A1914) != (g_eaPending || (f & S_LOCKED));
        lockBad += Pending() != (g_eaPending ? 1 : 0);
        if (g_started != was) { if (change < 0) change = k; late = k; T(g_exitAtStart == DOOR1); }
        sum += EaEased(g_eaArm.w), most = max(most, EaEased(g_eaArm.w));
    }
    T(!lockBad && late == change && g_started == (change >= 0));
    if (kScene[s].f & S_REBUILD) {  // the one planned difference (her spec's rule 3): the door goes with the outfit change, not half a second later
        T(kHold[h].lock1 == 59 && lock0 == 30 && lock1 == 35 && change == 36);
        return;
    }
    if (lock0 != kHold[h].lock0 || lock1 != kHold[h].lock1 || change != kHold[h].change || evAt != kHold[h].event || fabsf(sum - kHold[h].sum) > 0.02f || fabsf(most - kHold[h].most) > 0.001f)
        printf("scene %s at %d: lock %d..%d change %d event %d sum %.4f most %.5f; hers %d..%d %d %d %.4f %.5f\n", kHold[h].name, fps, lock0, lock1, change, evAt, sum, most,
               kHold[h].lock0, kHold[h].lock1, kHold[h].change, kHold[h].event, kHold[h].sum, kHold[h].most), T(!"the scene is hers");
}

// ---------------------------------------------------------------- the rules of her list, one by one
static void Rules(void)
{
    int i, n, at;
    // rule 1: the gate counts, not the tick: the arm's tick stops, the door still opens after ArmReachDelay
    AtDoor();
    T(!Frame(DOOR1) && g_eaPending);
    g_ebArmTick = NULL;
    for (i = 1; i < 100 && !Frame(0); ++i) {}
    T(i >= 29 && i <= 32 && !g_eaPending && g_started == 1 && g_exitAtStart == DOOR1);
    // rule 1: a paused game does not use the time up (at most 0.1 s a frame)
    AtDoor(), Frame(DOOR1), g_now += 30;
    T(!Frame(0) && g_eaPending);
    // rule 2: the lock is [0x10A1914] = 1, given back only if it was ours and is still 1
    AtDoor(), T(MD(0x10A1914) == 0), Frame(DOOR1), T(MD(0x10A1914) == 1);
    for (i = 0; i < 60 && !Frame(0); ++i) {}
    T(MD(0x10A1914) == 0 && i < 30);
    AtDoor(), Frame(DOOR1), MD(0x10A1914) = 2;
    for (i = 0; i < 60 && !Frame(0); ++i) {}
    T(MD(0x10A1914) == 2 && g_started == 1);
    AtDoor(), MD(0x10A1914) = 1, MD(0xFD5C3C) = DOOR1, Gate(), T(g_eaPending == 1);
    for (i = 0; i < 60 && !Frame(0); ++i) {}
    T(MD(0x10A1914) == 1 && g_started == 1);
    // rule 3: every end of her body ends the wait in that call: Off and a room left forget the press; another outfit lets the door go in this frame
    for (n = 0; n < 2; ++n) {
        AtDoor(), Frame(DOOR1), Frame(0), T(g_eaPending == 1);
        g_ebArmEnd(n);
        T(!g_eaPending && MD(0x10A1914) == 0 && Pending() == 0 && g_eaArm.w == 0);
        if (!n) g_mine = 0;
        T(Frame(0) == n && Frame(0) == 0 && g_started == n);
        if (n) T(g_exitAtStart == DOOR1 && MD(0xFD5C3C) == 0);
    }
    AtDoor(), Frame(DOOR1), g_ebArmEnd(1), g_now += 1;  // ... in this frame, or never; not in another room; not over the game's own press
    T(!Frame(0) && !g_started);
    AtDoor(), Frame(DOOR1), g_ebArmEnd(1), MD(0xFD5A94) = 2, T(!Frame(0));
    AtDoor(), Frame(DOOR1), g_ebArmEnd(1), Frame(DOOR2);
    T(g_eaHold.exit == DOOR2 || g_exitAtStart == DOOR2);
    AtDoor(), Frame(DOOR1), g_val[EYK_ARM] = 0;  // the row Off
    T(Frame(0) == 1 && MD(0x10A1914) == 0 && !g_eaPending && g_eaArm.w == 0);
    AtDoor(), Frame(DOOR1), g_ebArmEnd(0), T(EaHoldStep(&g_eaHold, 0, g_now, 0.5f) >= 0 && g_eaHold.kind == EAH_NONE);
    // ... a held thing too: its event may start at once
    AtDoor(), g_ent[1] = g_thing.o, MD(0x13D7B00) = (DWORD)(ULONG_PTR)g_ent, MD(0x13D7B14) = 1;
    T(Turned(1) == 0 && g_eaHold.kind == EAH_THING && Turned(0) == 0 && Turned(-1) == -1);
    g_ebArmEnd(0), T(g_eaHold.kind == EAH_NONE && Turned(1) == 1);
    // ... and a fault: the door goes, the hand rests for good, said once, the game's own answers from then on
    AtDoor(), Frame(DOOR1), Frame(0), MD(0x13D7B08) = 8, MD(0x13D8200) = 8;
    T(Frame(0) == 1 && g_eaFault && g_anom == 1 && !g_eaPending && MD(0x10A1914) == 0 && g_exitAtStart == DOOR1);
    T(Frame(DOOR1) == 1 && g_started == 2 && g_anom == 1 && Said("faulted"));
    AtDoor(), Frame(DOOR1), *(BYTE **)(g_st + 0x10) = (BYTE *)8;  // (the tick reads the exits)
    T(Frame(0) == 1 && g_eaFault && !g_eaPending && MD(0x10A1914) == 0);
    // rule 4: no wait when she is not shown; hidden in the middle: the door goes in that frame
    AtDoor(), g_hy.hidden = 1, T(Frame(DOOR1) == 1 && MD(0x10A1914) == 0);
    AtDoor(), Frame(DOOR1), Frame(0), g_hy.hidden = 1, T(Frame(0) == 1 && !g_eaPending && MD(0x10A1914) == 0);
    // rule 5 (the moves are unit MOVE's): a press while she lies is refused by Playable Eileen itself; a door that waits keeps the lock her fall waits for
    AtDoor(), Frame(DOOR1);
    for (i = 0, at = 1; i < 10; ++i) if (!Frame(0)) at &= MD(0x10A1914) == 1;
    T(at);
    // rule 6: "a room change is pending" while a door waits, and only then; the game's own answer else
    AtDoor(), T(Pending() == 0), MD(0xFD5AA0) = 7, T(Pending() == 7), MD(0xFD5AA0) = 0, Frame(DOOR1), T(Pending() == 1);
    // rule 7: the exit lives one frame: ours is handed back every frame and written again before the stock call
    AtDoor(), Frame(DOOR1), T(MD(0xFD5C3C) == 0 && ExitRead() == DOOR1 && !g_regsBad);
    for (i = 0; i < 200 && !Frame(0); ++i) {}
    T(i < 200 && g_exitAtStart == DOOR1 && ExitRead() == 0);
    // rule 8: the same exit within 0.3 s goes straight to the game; after that it waits again
    AtDoor(), g_callback = -1, T(Frame(DOOR1) == 1), g_callback = 1, T(Frame(DOOR1) == 1 && !g_eaPending);
    g_now += 0.4, T(Frame(DOOR1) == 0 && g_eaPending);
    // rule 9: another body or another room: the hand starts at rest
    AtDoor(), Frame(DOOR1), Frame(0), Frame(0), T(g_eaArm.w > 0.01f && g_eaArm.phase == 2);
    ++g_ebSerial, g_eaHold.kind = 0, Frame(0), T(g_eaArm.phase == 0 && g_eaArm.w < 0.05f && g_eaArm.body == g_ebSerial);
    AtDoor(), Frame(DOOR1), Frame(0), MD(0xFD5A94) = 2, EaTick(), T(g_eaArm.phase == 0 && g_eaArm.room == 2);
    // rule 10: everything finite: a speed or a point that is no number moves nothing
    AtDoor(), MD(P0 + 0x40) = 0x7FC00000, MD(P0 + 0x70) = 0;
    for (i = 0; i < 5; ++i) Frame(0);
    T(HyFinite(g_eaSpeed) && g_eaSpeed == 0 && HyFinite(g_eaArm.w));
    AtDoor(), MD(0x13D7B08) = (DWORD)(ULONG_PTR)g_thing.o, *(DWORD *)(g_thing.d + 0x34) = 0x7FC00000, MD(0x13D7B14) = 1, Frame(0), T(g_eaArm.phase == 0 && HyFinite(g_eaArm.w) && !g_eaFault);
    // a door that cannot be asked, one whose asking queues a message, a door without a line in the table
    AtDoor(), g_cbs[2] = 0x4FCFD0, T(Frame(DOOR1) == 1 && !g_asked);
    AtDoor(), g_cbs[2] = 0x4FCFD0, MD(0x13D815C) = 1, T(Frame(DOOR1) == 0 && !g_asked);
    AtDoor(), g_cbs[2] = 0, T(Frame(DOOR1) == 0 && !g_asked);
    AtDoor(), g_room[4 + 0xC] = 9, T(Frame(DOOR1) == 1);
}
static void Others(void)
{
    int i, k;
    static float m[36 * 16];
    // Henry is played (or no body of ours): the four sites answer as the game does, at once
    for (k = 0; k < 2; ++k) {  // v3.100.0 HENRY: his body stands and his row is Off; no body
    AtDoor(), g_hy.who = HY_WHO_HENRY, g_hy.built = !k;
    T(Frame(DOOR1) == 1 && g_exitAtStart == DOOR1 && !g_eaPending && MD(0x10A1914) == 0 && Pending() == 0 && Turned(1) == 1 && Turned(0) == 0 && Turned(5) == 5);
    T(g_ediSeen == (DWORD)(ULONG_PTR)&g_turn && !g_regsBad && g_eaArm.phase == 0);
    }
    AtDoor(), MD(0xFD5A90) = 3, T(Frame(DOOR1) == 1 && !g_eaPending);  // not in Room 302
    // who has the hand: all four sites or none; hers stay as they are when she keeps it, when she is older, when she is not there
    for (k = 0; k < 10; ++k) {
        BYTE was[4][5];
        Fresh();
        if (k == 0) g_r3Yield = NULL;
        if (k == 1) *(unsigned *)&g_hers.yield = 8;
        if (k == 2) *(unsigned *)&g_hers.yield = 16;
        if (k == 3) *(LONG *)&g_hers.decided = 0;
        if (k == 4) g_partBad = 1;
        if (k == 5) g_failSite = 2;
        if (k >= 6) Jump(kEaSites[k - 6].va, G_Change);  // her jump is still there
        for (i = 0; i < 4; ++i) memcpy(was[i], (void *)(ULONG_PTR)kEaSites[i].va, 5);
        EaInstall(0, "test");
        T(EaTaken() == 0 && !g_ebArmTick && !g_ebArmEnd && !g_ebArmDraw);
        for (i = 0; i < 4; ++i) T(!memcmp(was[i], (void *)(ULONG_PTR)kEaSites[i].va, 5));
        T(g_anom == (k == 2 || k >= 4));
        T((g_ours.offer & 16) != 0);
    }
    Fresh(), *(LONG *)&g_hers.decided = 0, Jump(0x4F72D0, G_Change), EaInstall(0, "test"), T(!(g_ours.offer & 16) && (g_ours.offer & 15) == 15);  // not ours to offer
    Fresh(), EaInstall(0, "test"), T(EaTaken() == 16), EaInstall(1, "again"), T(EaTaken() == 16 && !g_anom);
    // the draw: nothing at rest or hidden; the arm chain only; the same arm as the solve's
    for (k = 0; k < 4; ++k) {
        const BYTE *md = Model(kPose[0].bones, kPose[0].par, kPose[0].bind16);
        int moved = 0, other = 0;
        AtDoor();
        if (k) Frame(DOOR1), Frame(0), Frame(0), Frame(0), Frame(0), Frame(0);
        else memset(&g_eaArm, 0, sizeof g_eaArm);
        if (k == 1) g_hy.hidden = 1;
        if (k == 2) g_val[EYK_ARM] = 0;
        memcpy(m, kPose[0].mats[0], kPose[0].bones * 64);
        g_ebArmDraw(md, m);
        for (i = 0; i < kPose[0].bones; ++i) {
            int b = i, hops = 0;
            while (b != 12 && b != 255 && hops++ < 64) b = kPose[0].par[b];
            if (memcmp(m + i * 16, kPose[0].mats[i], 64)) { if (b == 12) ++moved; else ++other; }
        }
        T(!other && (k == 3) == (moved > 3) && !g_eaFault);
    }
    AtDoor(), Frame(DOOR1), Frame(0), Frame(0), g_ebArmDraw((const BYTE *)8, m), T(g_eaFault && !g_eaPending && MD(0x10A1914) == 0);  // a fault in the draw ends the wait too
    // the text of the values: her words, her limits
    T(kEyDefault[EYK_ARM] == 1 && kEyDefault[EYK_ARMNEAR] == 0.35f && kEyDefault[EYK_ARMDELAY] == 0.5f && EyClamp(EYK_ARMDELAY, 9) == 1.5f && EyClamp(EYK_ARMNEAR, -1) == 0 && EyClamp(EYK_ARM, 5) == 1);
}
int main(int c, char **v)
{
    int i;
    if ((BYTE *)0x401000 < g_arena || (BYTE *)0x13E0000 > g_arena + sizeof g_arena) return printf("the block is not at the game's addresses\n"), 3;
    Arms(c > 1 ? v[1] : NULL);
    Springs();
    for (i = 0; i < (int)(sizeof kHold / sizeof kHold[0]); ++i) Scene(i);
    Rules();
    Others();
    printf("earm_test: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
