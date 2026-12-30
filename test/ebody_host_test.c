// v3.94.0 CORE: native test of src\ebody.inc and src\hbody.inc, one first-person body record for two people (test\build_ebody_host_test.cmd).
// The real files run against a small stand-in for the game that lies at the game's own addresses (this exe is linked at 0x200000 with a block
// behind its code, so 0x401000 .. 0x13E0000 are its own memory; the functions there are jumps to the fakes below), and against a stand-in
// Playable Eileen that decides, publishes its two blocks and calls the two tables in the order of the contract (2.0). The eye, walk and
// fold parts of her body have their own tests: here stand-ins say that they were called, when, and with what.
//   ebody_host_test.exe                the checks
//   ebody_host_test.exe trace <file>   Henry's scripted visits, every game call, log line and value (compare two builds of hbody.inc)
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
#define MI(a) (*(volatile int *)(ULONG_PTR)(a))
#define MD(a) (*(volatile DWORD *)(ULONG_PTR)(a))
#define MF(a) (*(volatile float *)(ULONG_PTR)(a))
#define P0 0x10A0F20u
#define OBJ0 (P0 + 0xC0u)
#ifndef HB_FILE
#define HB_FILE "../src/hbody.inc"
#endif
static int g_bad, g_n;
static void Check(int ok, int line, const char *what);
#define T(c) Check((c) != 0, __LINE__, #c)
static char g_lastLog[700], g_allLog[60000];
static void Check(int ok, int line, const char *what) { ++g_n; if (!ok) ++g_bad, printf("FAIL line %d: %s   (last log: %s)\n", line, what, g_lastLog); }
static FILE *g_tr;
static DWORD g_now = 100000;
static int g_calls, g_anom;
static char g_seq[4000];                                      // the short names of what ran, in order
static void Seq(const char *s) { if (strlen(g_seq) + strlen(s) + 2 < sizeof g_seq) strcat(g_seq, s), strcat(g_seq, " "); }
static void Tr(const char *f, ...) { va_list a; if (!g_tr) return; va_start(a, f); vfprintf(g_tr, f, a); va_end(a); }
static void Call(const char *name, const char *f, ...)        // one call of the game
{
    va_list a;
    ++g_calls, Seq(name);
    if (!g_tr) return;
    fprintf(g_tr, "%s ", name);
    va_start(a, f), vfprintf(g_tr, f, a), va_end(a);
    fputc('\n', g_tr);
}
static void LogV0(const char *f, va_list a)
{
    _vsnprintf_s(g_lastLog, sizeof g_lastLog, _TRUNCATE, f, a);
    if (strlen(g_allLog) + strlen(g_lastLog) + 2 < sizeof g_allLog) strcat(g_allLog, g_lastLog), strcat(g_allLog, "\n");
    Tr("LOG %s\n", g_lastLog);
}
static void Log(const char *f, ...) { va_list a; va_start(a, f); LogV0(f, a); va_end(a); }
static void LogAnomaly(const char *w, const char *f, ...) { va_list a; (void)w; ++g_anom; va_start(a, f); LogV0(f, a); va_end(a); }
static int Said(const char *s) { return strstr(g_allLog, s) != NULL; }
static int LogQuota(volatile LONG *q, LONG m) { return InterlockedIncrement(q) <= m; }
static DWORD FakeTick(void) { return g_now; }
#define GetTickCount FakeTick
// what hbody.inc finds around it in the dll
static int FovViewNow(void) { return 0; }  // v3.114.0 (HyViewTaken: a look through the window or the peephole)
typedef int(__cdecl *Fn0)(void);
typedef int(__cdecl *Fn1)(int);
typedef int(__cdecl *Fn2)(int, int);
typedef struct { DWORD va; BYTE stock[8]; int len; } Site;
#ifdef HENRY_HAND                                             // v3.100.0 HENRY: test\henryhand_test.c includes this file: the hand's four sites are really written
typedef struct { DWORD va; int len; BYTE b[8], stock[8]; } GpPatch;
static int g_failSite = -1;
static void GpBranch(GpPatch *p, DWORD va, BYTE op, const void *to, int len) { const DWORD rel = (DWORD)(ULONG_PTR)to - (va + 5); p->va = va, p->len = len, p->b[0] = op, memcpy(p->b + 1, &rel, 4), memcpy(p->stock, (void *)(ULONG_PTR)va, 5); }
static int GpApplyAll(const GpPatch *p, int n, const char *w)
{
    int i;
    if (strcmp(w, "room 302 reaching hand")) return 1;
    for (i = 0; i < n; ++i) {
        if (i == g_failSite) { while (i-- > 0) memcpy((void *)(ULONG_PTR)p[i].va, p[i].stock, 5); return 0; }
        memcpy((void *)(ULONG_PTR)p[i].va, p[i].b, 5);
    }
    return 1;
}
#else
typedef struct { DWORD va; } GpPatch;
#endif
static int SiteOk(const Site *s) { (void)s; return 1; }
#ifndef HENRY_HAND
static void GpBranch(GpPatch *p, DWORD va, BYTE op, const void *to, int len) { p->va = va; (void)op, (void)to, (void)len; }
#endif
static void GpData(GpPatch *p, DWORD va, const void *d, int len) { p->va = va; (void)d, (void)len; }
#ifndef HENRY_HAND
static int GpApplyAll(const GpPatch *p, int n, const char *w) { (void)p, (void)n, (void)w; return 1; }
#endif
static int StepValue(int v, int n) { (void)v, (void)n; return -1; }
static void FillRow(DWORD *t, const void *a, const void *b, const DWORD *c, int d, int e, const void *f) { (void)t, (void)a, (void)b, (void)c, (void)d, (void)e, (void)f; }
static void McSizeMats(void *s, float *m) { (void)s, (void)m; }
static int g_iniFallback = 1, g_snapOn;
static char g_iniPath[8];
#include "../src/ol_words.h"
#include "../src/r302_sim.h"
R3Export SH4R_Room302;
static HMODULE g_r3Pe;
static const R3PeYield *g_r3Yield;
static DWORD g_r3PeVer = (1u << 16) | 42u;
static int g_expState, g_expVar;                              // what the stand-in Playable Eileen exports
static struct { unsigned magic, version, size; volatile long inOk; volatile float inF, inS; volatile long collapse; volatile float drop; unsigned r[2]; } g_peState;
static struct { unsigned magic, version; long skip[9], cur[3]; char file[48]; } g_peVar;
static int FakeHas(HMODULE m, const char *n) { (void)m; return !strcmp(n, "SH4PE_Room302Eileen") ? g_expState : !strcmp(n, "SH4PE_Variant") ? g_expVar : 0; }
static void *FakeProc(HMODULE m, const char *n) { (void)m; return !strcmp(n, "SH4PE_Room302Eileen") ? (void *)&g_peState : (void *)&g_peVar; }
#define HasExport FakeHas
#define GetProcAddress FakeProc
#include HB_FILE
static int Ol4Add(const char *s) { (void)s; return 0; }

#ifndef HB_OLD
// ---------------------------------------------------------------- stand-ins for the other parts of her body
#ifdef HENRY_HAND  // v3.100.0 HENRY
#include "../src/ebody_rows_sim.h"
#define kEy kEyDefault
#else
enum { EYK_BODY, EYK_HEAD, EYK_EYE, EYK_AHEAD, EYK_FEEL, EYK_FOLLOW, EYK_DOWN, EYK_NEAR, EYK_PLAYBACK, EYK_SIDESTEP, EYK_N };
static const float kEy[EYK_N] = { 1, 1, 322, 0, 1, 0.75f, 0, 5, 1, 1 };
#endif
static float g_ey[EYK_N];
static int g_eyTicks, g_boom;                                 // g_boom: this part raises a fault once
enum { B_NONE, B_EYE, B_PUSH, B_ECTICK, B_EWTICK, B_ARM, B_FOLD, B_ANIM };
static void Boom(int w) { if (g_boom == w) { g_boom = 0; RaiseException(0xE0000001, 0, 0, NULL); } }
static float EyVal(int k) { return g_ey[k]; }
static int EyRowOn(void) { return g_ey[EYK_BODY] != 0; }
static void EyTick(void) { ++g_eyTicks; }
static struct { float eye[3], p[2], f[2]; } g_ring[4];
static unsigned g_ringN;
static float g_eyeP[2], g_ecLast[4], g_ewLast[5], g_foldF[2];
static EbEnv g_ebSeen;
static int g_resets;
static void EcReset(void) { ++g_resets; }
static void EcTick(float fx, float fz, float dx, float dz) { Boom(B_ECTICK); Seq("EcTick"); g_ecLast[0] = fx, g_ecLast[1] = fz, g_ecLast[2] = dx, g_ecLast[3] = dz; Tr("feel %.9g %.9g %.9g %.9g yaw %.9g\nwall %.6f %.6f\n", fx, fz, dx, dz, g_eb.yawRate, g_hy.vx, g_hy.vz); }
static int EcEye(float *e) { Boom(B_EYE); if (!(EyVal(EYK_EYE) > 0)) return 0; Seq("EcEye"); g_eyeP[0] = MF(P0 + 0x40), g_eyeP[1] = MF(P0 + 0x48); e[1] = MF(P0 + 0x44) + 15 - EyVal(EYK_EYE); if (g_hy.built) e[0] += 2, e[2] += 3; return 1; }
static int EcPush(const float *m, float *o)
{
    const unsigned i = g_ringN++ & 3;
    float l = sqrtf(m[8] * m[8] + m[10] * m[10]);
    Boom(B_PUSH); Seq("EcPush");
    memcpy(o, m, 64), o[13] += 0.25f + 0.05f * i;             // (a feel of ours; no two of the last four alike)
    memcpy(g_ring[i].eye, o + 12, 12), memcpy(g_ring[i].p, g_eyeP, 8), g_ring[i].f[0] = m[8] / l, g_ring[i].f[1] = m[10] / l;
    return 1;
}
static int EcDrawn(const float *c, float *p, float *f)
{
    unsigned i;
    for (i = 1; i <= 4; ++i) {
        const int k = (g_ringN - i) & 3;
        if (fabsf(g_ring[k].eye[0] - c[12]) < 0.01f && fabsf(g_ring[k].eye[1] - c[13]) < 0.01f && fabsf(g_ring[k].eye[2] - c[14]) < 0.01f) { memcpy(p, g_ring[k].p, 8), memcpy(f, g_ring[k].f, 8); return 1; }
    }
    return 0;
}
static float EcBobMul(void) { return EyVal(EYK_FEEL) > 0 && !g_hy.hidden ? 0.0f : HY_STOCK_BOBMUL; }
static int EcFold(float *m, unsigned n, float fx, float fz, float s[HY_FOLD_N][16])
{
    int k, c;
    const float *h = m + 11 * 16 + 12, *nk = m + 10 * 16 + 12;
    const float x = h[0] + 0.3f * (nk[0] - h[0]) - 8.0f * fx, y = h[1] + 0.3f * (nk[1] - h[1]), z = h[2] + 0.3f * (nk[2] - h[2]) - 8.0f * fz;  // 2.8 C7
    Boom(B_FOLD); Seq("EcFold");
    g_foldF[0] = fx, g_foldF[1] = fz;
    c = HyFoldDraw(m, n, 0, 0, 1, s, NULL);
    for (k = 0; k < HY_FOLD_N; ++k) if ((unsigned)kHyFoldBones[k] < n) m[kHyFoldBones[k] * 16 + 12] = x, m[kHyFoldBones[k] * 16 + 13] = y, m[kHyFoldBones[k] * 16 + 14] = z;
    return c;
}
static void EwReset(void) { ++g_resets; }
static void EwTick(float fx, float fz, float dx, float dz, float d) { Boom(B_EWTICK); Seq("EwTick"); g_ebSeen = g_eb; g_ewLast[0] = fx, g_ewLast[1] = fz, g_ewLast[2] = dx, g_ewLast[3] = dz, g_ewLast[4] = d; Tr("walk %.9g %.9g %.9g %.9g %.9g\n", fx, fz, dx, dz, d); }
static void EwOutArm(const BYTE *mdl, float *m, unsigned n) { Boom(B_ARM); Seq("EwOutArm"); (void)mdl, (void)n; m[14 * 16 + 13] += 1; }
#include "../src/ebody.inc"
#endif
#ifdef HENRY_HAND  // v3.100.0 HENRY
#include "../src/earm_sim.h"
static double g_clock = 100;
static int g_r3Decided = 1, g_knows16;
#define EA_NOW g_clock
#include "../src/earm.inc"
static void HandLook(void), HandPress(void), HandRequests(void), HandMats(float *m, unsigned n), HandDrawn(const float *m);
#else
static int EaHisOut(void) { return 0; }  // (hbody.inc HyNearSet: without the hand's file his hand is never out)
#endif

// ---------------------------------------------------------------- the stand-in game
#define POOL 0xA00000u                                        // tasks, entries, channels, banks: fixed places, so two builds' traces compare
typedef struct { DWORD count; DWORD *body, *tex, *shd; short *clip2; } Bank;
static Bank g_bankV, g_bankE, g_bankI, *g_bank;               // Henry's, hers healthy, hers injured; the resident one
static DWORD *g_bankFile[3];
static int g_alloc, g_tasks, g_chans, g_models, g_double, g_full, g_idle = 1, g_req, g_noDraw = 1, g_noShadow, g_cached, g_noTask;
static float g_near = 50, g_rot[4], g_pos[4];
static BYTE *Slot(void) { BYTE *t = (BYTE *)(ULONG_PTR)(POOL + 0x800 * (g_alloc++ % 64)); memset(t, 0, 0x800); return t; }
static void *__cdecl G_Resolve(unsigned key)
{
    Call("Resolve", "%08X", key);
    if (!g_bank) return NULL;
    return key == 0xF0AAF20Au ? (void *)g_bank->body : key == 0xF0ABF20Au ? (void *)g_bank->tex : key == 0xF0ACF20Au ? (void *)g_bank->shd : key == 0xF002F20Au ? (void *)g_bank->clip2 : NULL;
}
static float __cdecl G_NearGet(void) { Seq("NearGet"); ++g_calls; return g_near; }
static int __cdecl G_NearSet(float v) { Call("NearSet", "%g", v); g_near = v; return 0; }
static void *__cdecl G_TaskNew(void) { BYTE *t; if (g_noTask) { Call("TaskNew", "none"); return NULL; } t = Slot(); ++g_tasks; Call("TaskNew", "%p", t); return t; }
static int __cdecl G_TaskInit(BYTE *t, int f) { Call("TaskInit", "%p %X", t, f); *(int *)(t + 0x404) = f; return 0; }
static int __cdecl G_TaskFree(BYTE *t) { Call("TaskFree", "%p", t); --g_tasks; *(int *)(t + 0x404) = 0; return 0; }
static int __cdecl G_Bind(BYTE *o, void *m, void *x) { Call("Bind", "%p %p %p", o, m, x); ++g_models; *(void **)(o + 0xB4) = m; *(DWORD *)(o + 0xC0) = 0x900000; return 0; }
static int __cdecl G_Shd(BYTE *o, void *s) { Call("Shd", "%p %p", o, s); return 0; }
static int __cdecl G_Record(BYTE *t, int kind) { BYTE *e; Call("Record", "%p %d", t, kind); if (g_full) return 0; e = Slot(); *(BYTE **)(t + 0x41C) = e, *(BYTE **)(e + 0x10) = t; return 1; }
static int __cdecl G_SetModel(BYTE *t, void *o) { Call("SetModel", "%p %p", t, o); return 0; }
static int __cdecl G_Pre(BYTE *t, void *f) { Call("Pre", "%p", t); *(void **)(*(BYTE **)(t + 0x41C) + 0x24) = f; return 0; }
static int __cdecl G_Post(BYTE *t, void *f) { Call("Post", "%p", t); *(void **)(*(BYTE **)(t + 0x41C) + 0x28) = f; return 0; }
static int __cdecl G_NoDraw(void *o, int f) { Call("NoDraw", "%p %d", o, f); g_noDraw = f; return 0; }
static int __cdecl G_NoShadow(void *o, int f) { Call("NoShadow", "%p %d", o, f); g_noShadow = f; return 0; }
static int __cdecl G_AnimInit(BYTE *p, int s)
{
    Boom(B_ANIM);
    BYTE *c = Slot();
    Call("AnimInit", "%p %d", p, s);
    ++g_chans;
    *(BYTE **)(p + 0x3C0) = c, *(int *)(p + 0x3C4) = 0, *(int *)(p + 0x3B8) = 0, *(int *)(p + 0x3BC) = 0, *(BYTE **)(p + 0x1B8) = c + 0x700;
    *(int *)(c + 0x404) = 0x401000, *(int *)(c + 0x408) = g_alloc, *(DWORD *)(c + 0x84) = OBJ0;
    return 0;
}
static int __cdecl G_ActorDestroy(BYTE *t) { Call("ActorDestroy", "%p", t); if (!*(int *)(t + 0x404)) ++g_double; else --g_tasks; **(DWORD **)(t + 0x41C) = 0, *(DWORD *)(*(BYTE **)(t + 0x41C) + 0x10) = 0, *(int *)(t + 0x404) = 0; return 0; }
static int __cdecl G_ChanFree(BYTE *c) { Call("ChanFree", "%p", c); if (!*(int *)(c + 0x404)) ++g_double; else --g_chans; *(int *)(c + 0x404) = 0; MI(P0 + 0x3C0) = 0; return 0; }
static int __cdecl G_ModelFree(BYTE *o) { Call("ModelFree", "%p", o); if (!*(DWORD *)(o + 0xB4)) ++g_double; else --g_models; *(DWORD *)(o + 0xB4) = 0; return 0; }
static int __cdecl G_Hands(int a, int b) { Call("Hands", "%d %d", a, b); return 0; }
static int __cdecl G_Idle(int w) { Call("QueueIdle", "%d", w); return g_idle; }
static int __cdecl G_Quat(float *q, const void *axis, float a) { Call("Quat", "%p %.9g", axis, a); q[0] = 0, q[1] = sinf(a / 2), q[2] = 0, q[3] = cosf(a / 2); return 0; }
static int __cdecl G_Rot(void *o, float *q) { Call("Rot", "%p %.9g %.9g", o, q[1], q[3]); memcpy(g_rot, q, 16); return 0; }
static int __cdecl G_Pos(void *o, float *q) { Call("Pos", "%p %.9g %.9g %.9g %g", o, q[0], q[1], q[2], q[3]); memcpy(g_pos, q, 16); return 0; }
static int __cdecl G_Advance(BYTE *p) { Call("Advance", "st %d var %d play %.9g", *(int *)(p + 0x3B8), *(int *)(p + 0x3BC), *(float *)(p + 0x3D0)); *(float *)(p + 0x3D0) = 0; return 0; }
static int __cdecl G_State(BYTE *p, int s) { Call("State", "%d", s); *(int *)(p + 0x3B8) = s, *(int *)(p + 0x3BC) = 0; return 0; }
static int __cdecl G_StateVar(BYTE *p, int s, int v) { Call("StateVar", "%d %d", s, v); *(int *)(p + 0x3B8) = s, *(int *)(p + 0x3BC) = v; return 0; }
static int __cdecl G_StateMix(BYTE *p, int s, int v, float w) { Call("StateMix", "%d %d %.9g", s, v, w); *(int *)(p + 0x3B8) = s, *(int *)(p + 0x3BC) = v; return 0; }
static int __cdecl G_Cross(void *c, float s) { Call("Cross", "%p %g", c, s); return 0; }
static int __cdecl G_Status(void) { return 7; }
static int __cdecl G_Mats(void *skel, float *m)               // 0x418440: 30 / 36 bones about the root
{
    unsigned b, n = (*(DWORD **)(OBJ0 + 0xB4))[3];
    int k;
    (void)skel;
    for (b = 0; b < n; ++b) {
        for (k = 0; k < 16; ++k) m[b * 16 + k] = k % 5 == 0 ? 1.0f : 0.0f;
        m[b * 16 + 12] = g_pos[0] + (float)b, m[b * 16 + 13] = g_pos[1] - 28.0f * (float)b, m[b * 16 + 14] = g_pos[2] + 0.5f * (float)b;
    }
#ifdef HENRY_HAND
    HandMats(m, n);
#endif
    return 3;
}
static void *__cdecl G_Cached(unsigned k) { Call("Cached", "%08X", k); return g_cached ? (void *)1 : NULL; }
static int __cdecl G_Request(unsigned k) { Call("Request", "%08X", k); ++g_req; return 0; }
static int __cdecl G_CamSet(const float *m) { Call("CamSet", "%.9g %.9g %.9g", m[12], m[13], m[14]); memcpy((void *)0xFD5B00, m, 64); return 0; }
static void Jump(DWORD va, void *f) { BYTE *p = (BYTE *)(ULONG_PTR)va; p[0] = 0xE9; *(int *)(p + 1) = (int)((BYTE *)f - (p + 5)); }
static void MakeBank(int i, Bank *b, DWORD bones, DWORD slots, int oneShot)
{
    DWORD *m = (DWORD *)(ULONG_PTR)(0xB00000u + 0x10000u * i);
    b->body = m, m[0] = 0xFFFF0003u, m[3] = bones, b->tex = m + 16, b->shd = m + 32, b->clip2 = (short *)(m + 48);
    m[48] = 0xFF010001u, b->clip2[2] = 24, b->clip2[3] = (short)!oneShot;
    g_bankFile[i] = m + 64, m[64] = b->count = slots;
}
static void Setup(void)
{
    static const struct { DWORD va; void *f; } k[] = {
        { 0x5736D0, G_Resolve }, { 0x55C050, G_NearGet }, { 0x55C010, G_NearSet }, { 0x553A50, G_TaskNew }, { 0x5538A0, G_TaskInit }, { 0x553AA0, G_TaskFree },
        { 0x55CA00, G_Bind }, { 0x55C830, G_Shd }, { 0x52B2C0, G_Record }, { 0x52AD30, G_SetModel }, { 0x52ACB0, G_Pre }, { 0x52ACD0, G_Post },
        { 0x55C420, G_NoDraw }, { 0x55C440, G_NoShadow }, { 0x52E3C0, G_AnimInit }, { 0x52B020, G_ActorDestroy }, { 0x55B220, G_ChanFree },
        { 0x55C2D0, G_ModelFree }, { 0x5309F0, G_Hands }, { 0x573370, G_Idle }, { 0x421B30, G_Quat }, { 0x55C330, G_Rot }, { 0x55C360, G_Pos },
        { 0x52E980, G_Advance }, { 0x52E740, G_State }, { 0x52E770, G_StateVar }, { 0x52E7A0, G_StateMix }, { 0x55BB40, G_Cross }, { 0x532990, G_Status },
        { 0x418440, G_Mats }, { 0x572E00, G_Cached }, { 0x573470, G_Request }, { 0x4F7080, G_CamSet } };
    DWORD old;
    int i;
    if ((ULONG_PTR)g_arena > 0x400000 || (ULONG_PTR)g_arena + sizeof g_arena < 0x13E0000) printf("the block does not cover the game (%p)\n", g_arena), exit(2);
    VirtualProtect(g_arena, sizeof g_arena, PAGE_EXECUTE_READWRITE, &old);
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) Jump(k[i].va, k[i].f);
    *(BYTE *)0x401000 = 0xC3;
    MakeBank(0, &g_bankV, 30, 173, 1), MakeBank(1, &g_bankE, 36, 230, 1), MakeBank(2, &g_bankI, 36, 200, 0);
    for (i = 0; i < 16; ++i) MF(0x694C08 + 16 * i + 4) = 1.15f, MD(0x694C08 + 16 * i) = 0xF000F20Au | (DWORD)i << 16;
    MD(0x11B6008) = 0x8000000, MF(0x5B8064) = 300, MF(0x5B79E4) = 3, MI(0x5D5248) = 60;
}

// ---------------------------------------------------------------- the stand-in Playable Eileen, and a frame
static HyPeYield2 g_y;
static int g_on, g_offer8 = 1, g_handOver = 1, g_structs = 1, g_knows8 = 1, g_native;
static float g_yaw, g_pitch, g_vx, g_vz, g_drawnHead[3], g_eyeGot[3];
static int g_newer;                                          // the draw sees the camera pushed in this frame
static int g_scene, g_drew, g_eyeOurs;
static void Bankset(Bank *b) { g_bank = b, g_y.henryBank = !b ? NULL : b == &g_bankV ? g_bankFile[0] : b == &g_bankE ? g_bankFile[1] : g_bankFile[2], ++g_y.bankSerial; g_peVar.cur[0] = b == &g_bankI, g_peVar.cur[1] = 1; }
static void PeInit(void)                                      // its DllMain (section 1, points 3 and 4)
{
    long y = g_handOver ? 3 | 4 : 0;
#ifndef HB_OLD
    const EbTable *t = &SH4R_Room302Eileen;
    if (y && g_knows8 && g_offer8 && t->magic == 0x42453352 && t->version >= 1 && t->size >= 72 && t->stageList && t->afterUpdate && t->destroy && t->buildMats && t->camPush && t->release && t->eye) y |= 8;
#endif
#ifdef HENRY_HAND
    if (g_knows16 && (y & 8)) y |= 16;
#endif
    g_y.henryBody = y & 4 ? 1 : 0, g_y.yield = y;
    g_y.decided = 1;
}
static void PeImage(int structs)                              // its image as mapped
{
    memset(&g_y, 0, sizeof g_y), g_y.magic = 0x32303352, g_y.version = 2;
    g_expState = g_structs = structs, g_expVar = 1;
    g_peState.magic = 0x45503352, g_peState.version = 1, g_peState.size = 40, g_peState.inOk = 1, g_peState.collapse = 0, g_peState.drop = 0;
    g_peVar.magic = 0x56504853, g_peVar.version = 1;
    g_r3Pe = (HMODULE)1, g_r3Yield = (const R3PeYield *)&g_y;
}
static HyTable *HisT(void) { return &SH4R_Room302Body; }
static void After(void)
{
    if (g_native) HyNatAfterUpdate();
    else if (!g_on) HisT()->afterUpdate();
#ifndef HB_OLD
    else if (g_y.yield & 8) SH4R_Room302Eileen.afterUpdate();
#endif
}
static void Frame(void)
{
    float *v = (float *)0x10834D0, *dc = (float *)0xFD5AC0, e[3], out[16], ey;
    BYTE *t;
    float cy = cosf(g_yaw), sy = sinf(g_yaw), cp = cosf(g_pitch), sp = sinf(g_pitch);
    int i;
    g_now += 16;
    memcpy(dc, (void *)0xFD5B00, 64), memcpy((void *)0x12E3E30, dc, 64);
    if (g_scene) MF(0x12E3E30 + 48) += 100;
    HyTick();
#ifdef HENRY_HAND
    HandLook();
#endif
    // the camera task
    SH4R_Room302.lookTicks++;
    v[0] = cy, v[1] = 0, v[2] = -sy, v[4] = -sy * sp, v[5] = cp, v[6] = -cy * sp, v[8] = sy * cp, v[9] = sp, v[10] = cy * cp, v[15] = 1;
    e[0] = MF(P0 + 0x40), e[1] = -300, e[2] = MF(P0 + 0x48), ey = g_native || !g_on ? HisT()->eyeY : -300;
    g_eyeOurs = 0;
#ifndef HB_OLD
    if (g_on && !g_native && MD(0xFD5A90) == 1 && (g_y.yield & 8)) { g_eyeOurs = SH4R_Room302Eileen.eye(e); ey = g_eyeOurs ? e[1] : SH4R_Room302Eileen.eyeY; }
#endif
    v[12] = e[0], v[13] = ey, v[14] = e[2];
    memcpy(g_eyeGot, v + 12, 12);
    i = 0;
    if (g_native) HyNatCamPush(v), i = -1;
    else if (!g_on) i = HisT()->camPush(v, out);
#ifndef HB_OLD
    else if (g_y.yield & 8) i = SH4R_Room302Eileen.camPush(v, out);
#endif
    if (i >= 0) G_CamSet(i == 1 ? out : v);
    // the player task
    MF(P0 + 0x70) = MF(P0 + 0x40), MF(P0 + 0x78) = MF(P0 + 0x48);
    MF(P0 + 0x40) += g_vx, MF(P0 + 0x48) += g_vz;
#ifdef HENRY_HAND
    HandPress();
#endif
    After();
#ifdef HENRY_HAND
    HandRequests();
#endif
    // the draw list
    if (g_newer) memcpy(dc, (void *)0xFD5B00, 64);
    g_drew = 0;
    t = (BYTE *)(ULONG_PTR)MD(P0 + 0x3C0);
#define ENTRY (*(BYTE **)(g_hy.task + 0x41C))
    if (g_hy.built && !g_noDraw) {
        void *pre = *(void **)(ENTRY + 0x24), *post = *(void **)(ENTRY + 0x28);
        float *m = (float *)0x900000;
        BYTE *task = g_hy.task;
        ((void(__cdecl *)(void *))pre)(task);
        if (g_native) HyNatBuildMats((void *)(OBJ0 + 0x70), m);
        else {
            G_Mats(NULL, m);
            if (!g_on) HisT()->buildMats((BYTE *)OBJ0, m);
#ifndef HB_OLD
            else SH4R_Room302Eileen.buildMats((BYTE *)OBJ0, m);
#endif
        }
        g_drew = 1;
        memcpy(g_drawnHead, m + 11 * 16 + 12, 12);
#ifdef HENRY_HAND
        HandDrawn(m);
#endif
        if (g_tr) for (i = 0; i < 30; ++i) Tr("m%d %.9g %.9g %.9g %.9g\n", i, m[i * 16], m[i * 16 + 12], m[i * 16 + 13], m[i * 16 + 14]);
        ((void(__cdecl *)(void *))post)(task);
        if (g_tr) Tr("after %.9g %.9g\n", m[11 * 16], m[11 * 16 + 12]);
    }
    Tr("v %.9g %.9g %.9g near %g\n", HisT()->eyeY, HisT()->eyeSub, HisT()->bobMul, g_near);
}
static void Frames(int n) { while (n-- > 0) Frame(); }
static void Room(int stage)                                   // a stage begins: the player stands at rest, the file list is asked for
{
    BYTE *p = (BYTE *)(ULONG_PTR)P0;
    memset(p, 0, 0x420);
    MI(0xFD5A90) = stage, MI(0xFD5AB0) = 2, *(DWORD *)(p + 0x1B0) = OBJ0;
    MF(P0 + 0x40) = MF(P0 + 0x70) = 100, MF(P0 + 0x44) = -15, MF(P0 + 0x48) = MF(P0 + 0x78) = 200;
    memset((void *)0x13D80A0, 0, 0x140), MI(0xFD5C20) = 0;
    g_yaw = 0.3f, g_pitch = 0.2f, g_vx = g_vz = 0, g_scene = 0;
    if (g_native) HyNatStageListC(stage);
    else if (stage == 1 && !g_on) HisT()->stageList(1);
#ifndef HB_OLD
    else if (stage == 1 && (g_y.yield & 8)) SH4R_Room302Eileen.stageList(1);
#endif
}
static void Leave(void)                                       // Room 302's player destroy; the game frees what is left
{
    if (g_native) HyNatDestroyC();
    else if (!g_on) HisT()->destroy();
#ifndef HB_OLD
    else if (g_y.yield & 8) SH4R_Room302Eileen.destroy();
#endif
}
static void Forgotten(void) { g_tasks = g_chans = g_models = 0; MD(OBJ0 + 0xB4) = 0, MD(P0 + 0x3C0) = 0; }  // the game's own teardown
static int Clean(void) { return !g_tasks && !g_chans && !g_models && !g_double && g_near == 50.0f && !g_hy.built; }
static void Walk(float f) { g_vx = sinf(g_yaw) * f, g_vz = cosf(g_yaw) * f; }

// ---------------------------------------------------------------- Henry's visits, for the trace
static void HenryVisits(void)
{
    static const int kFps[3] = { 30, 60, 180 };
    int r, i, k;
    for (r = 0; r < 3; ++r) {
        const float s = 30.0f / kFps[r];
        MI(0x5D5248) = kFps[r];
        Tr("== %d a second, native %d\n", kFps[r], g_native);
        Room(1), g_idle = 0, Frames(3), g_idle = 1, Frames(5);
        for (k = 0; k < 6; ++k) {
            g_hyIdx[HYK_HEAD] = k != 2, g_hyIdx[HYK_EYE] = k == 4 ? 0 : 3, g_hyIdx[HYK_BACK] = k == 3 ? 4 : 0, g_hyIdx[HYK_NEAR] = k == 1 ? 0 : 3, g_hyIdx[HYK_DOWN] = k == 5 ? 4 : 2;
            for (i = 0; i < 60; ++i) g_yaw += 0.02f * s * (k & 1), g_pitch = 1.2f * sinf(0.1f * i), Walk((i < 40 ? 7.0f : 0) * s * (k == 5 ? -1 : k == 4 ? 2 : 1)), Frame();
        }
        g_vx = g_vz = 0;
        g_scene = 1, Frames(3), g_scene = 0, Frames(3);
        MI(0xFD5C20) = 1, Frames(3), MI(0xFD5C20) = 0, Frames(2);
        MI(P0 + 0x214) = 78, Frames(2), MI(P0 + 0x214) = 120, Frames(2), MI(P0 + 0x214) = 0, MI(P0 + 0x218) = 1, Frames(2), MI(P0 + 0x218) = 0, Frames(2);
        MF(P0 + 0x40) += 500, Frames(4);
        g_near = 77, Frames(2);
        g_hyIdx[HYK_BODY] = 0, Frames(3), g_hyIdx[HYK_BODY] = 1, Frames(4);
        if (!g_native) {
            HisT()->release(2), Bankset(&g_bankV), Frames(4);
            Bankset(&g_bankV), Frames(4);
            HisT()->release(1), Frames(3);
        }
        MI(P0 + 0x3C0) = 0, Frames(4);                        // a lost channel
        MI(0xFD5AB0) = 30, Frames(3), MI(0xFD5AB0) = 2, Frames(3);
        g_full = 1, Leave(), Room(1), Frames(2), g_full = 0, g_noTask = 1, Frames(2), g_noTask = 0, Frames(2);
        g_y.henryBank = g_native ? g_y.henryBank : NULL, Frames(3), Bankset(&g_bankV), Frames(3);
        Leave(), Room(0x10), Frames(2), Room(1), Frames(5);
        if (!g_native) HisT()->release(3); else MI(0xFD5A90) = 0x12;
        Frames(2), MI(0xFD5A90) = 0x12, Frames(2), Room(1), Frames(3), Leave();
    }
}
static int Trace(const char *path)
{
    g_tr = fopen(path, "wb");
    if (!g_tr) return 1;
    SH4R_Room302.offer = 7;                                   // (the one number that differs on purpose: the offer in the host line)
    PeImage(1), g_knows8 = 0, PeInit(), Bankset(&g_bankV);
    HyInstall(), HenryVisits();
    g_native = 1, g_r3Pe = NULL, g_r3Yield = NULL, g_hyHost = HY_HOST_WAIT, HyDecide(1, "native"), HenryVisits();
    fclose(g_tr);
    return 0;
}

#ifndef HB_OLD
// ---------------------------------------------------------------- section 1: who draws her
static void Hosts(void)
{
    // the rows of the contract's table: Playable Eileen, SH4 Refined's offer, HandOver -> who; both orders of the two DllMains
    static const struct { const char *what; int mapped, structs, knows8, handOver, host; } k[] = {
        { "up to v1.41", 1, 0, 0, 1, EB_HOST_OLD_PE }, { "new", 1, 1, 1, 1, EB_HOST_US }, { "new, HandOver=0", 1, 1, 1, 0, EB_HOST_PE_NO }, { "none", 0, 0, 0, 0, EB_HOST_NO_PE } };
    EbHostIn in;
    int i, late;
    for (i = 0; i < 4; ++i)
        for (late = 0; late < 2; ++late) {
            g_ebHost = EB_HOST_WAIT, g_ebHostSaid = -1, g_ebFirst = 0, g_eyTicks = 0, g_anom = 0;
            PeImage(k[i].structs), g_knows8 = k[i].knows8, g_handOver = k[i].handOver;
            if (!k[i].mapped) g_r3Pe = NULL, g_r3Yield = NULL;
            if (!late) PeInit();
            EbInstall();
            T(g_ebHost == (late && k[i].mapped ? EB_HOST_WAIT : k[i].host));
            if (late) PeInit();
            EbTick(), EbTick();
            T(g_ebHost == k[i].host && !g_anom && g_eyTicks == (k[i].host == EB_HOST_US));
            T(SH4R_Room302Eileen.wanted == (k[i].host == EB_HOST_US));
        }
    // broken partners: never half a body
    for (i = 0; i < 5; ++i) {
        g_ebHost = EB_HOST_WAIT, g_ebHostSaid = -1, g_anom = 0;
        PeImage(1), g_knows8 = g_handOver = 1, PeInit();
        if (i == 0) g_expState = 0; else if (i == 1) g_peState.magic = 5; else if (i == 2) g_peState.size = 36; else if (i == 3) g_expVar = 0; else g_y.version = 1;
        EbTick();
        T(g_ebHost == EB_HOST_NONE && g_anom == 1 && SH4R_Room302Eileen.wanted == 0);
        EbTick();
        T(g_anom == 1);
    }
    memset(&in, 0, sizeof in), in.peMapped = in.yieldExp = 1, in.yieldVersion = 2, in.state = in.variant = EB_PART_OK;
    T(EbDecideHost(&in) == EB_HOST_WAIT);
    in.atTick = 1; T(EbDecideHost(&in) == EB_HOST_PE_NO);
    in.state = EB_PART_NONE; T(EbDecideHost(&in) == EB_HOST_OLD_PE);
    in.decided = 1, in.yieldMask = 7; T(EbDecideHost(&in) == EB_HOST_OLD_PE);
    in.yieldExp = 0; T(EbDecideHost(&in) == EB_HOST_OLD_PE);
    T(R3_EBODY == 8 && sizeof SH4R_Room302Eileen == 72 && SH4R_Room302Eileen.magic == 0x42453352);
}
static void Partner(int structs)                              // a fresh session with this Playable Eileen, Eileen played
{
    memset(&g_hy, 0, sizeof g_hy), memset(&g_hyV, 0, sizeof g_hyV), memset(&g_hyNear, 0, sizeof g_hyNear);
    memcpy(g_ey, kEy, sizeof g_ey);
    g_allLog[0] = 0, g_anom = g_double = g_ebFault = g_hyFault = g_boom = g_eyTicks = 0, g_near = 50, g_noDraw = 1, g_full = g_noTask = 0, g_idle = 1;
    memset((void *)g_hyLogEnd, 0, sizeof g_hyLogEnd), memset((void *)g_hyLogFault, 0, sizeof g_hyLogFault), memset((void *)g_hyLogRel, 0, sizeof g_hyLogRel);
    Forgotten();
    g_ebHost = EB_HOST_WAIT, g_ebHostSaid = -1, g_ebFirst = 0, g_hyHost = HY_HOST_WAIT, g_hyHostSaid = -1, g_native = 0;
    SH4R_Room302.offer = 15, SH4R_Room302.yawRate = 0.01f;
    g_knows8 = g_handOver = structs, g_handOver = 1, PeImage(structs), PeInit(), Bankset(&g_bankE), g_on = 1, MI(0x5D5248) = 60;
    HyInstall(), EbTick();
}
static long g_wasBuilt;
static int Stands(int bones) { return g_hy.built && g_hy.who == HY_WHO_EILEEN && (int)g_hy.bones == bones && SH4R_Room302Eileen.built > 0 && g_tasks == 1 && g_chans == 1 && g_models == 1 && !g_double; }
static int Stock(void) { return SH4R_Room302Eileen.eyeY == -300 && SH4R_Room302Eileen.eyeSub == 300 && SH4R_Room302Eileen.bobMul == 3; }
static int Gone(void) { return SH4R_Room302Eileen.built == 0 && SH4R_Room302Eileen.shown == 0; }
static void Events(void)
{
    // Room 302 loads, she stands on the first tick and is seen from the second camera on; it ends
    Partner(1), Room(1);
    T(Stock() && Gone());
    g_seq[0] = 0, Frame();
    T(Stands(36) && !strstr(g_seq, "QueueIdle") && g_eyeOurs && g_eyeGot[0] == 100 && g_eyeGot[1] == -322);  // her height before she stands
    Frames(3);
    T(!g_hy.hidden && SH4R_Room302Eileen.shown == 1 && g_near == 5.0f && g_noShadow == 1 && g_eyeOurs && g_drew);
    // v3.114.0 B1: the editor is open: not drawn, whoever closes it twice; the body's own state is not touched; hidden for another reason it stays hidden
    HyStandAside(1); T(g_noDraw == 1 && !g_hy.hidden); HyStandAside(1); HyStandAside(0); T(g_noDraw == 0); g_noDraw = 7; HyStandAside(0); T(g_noDraw == 7); g_noDraw = 0;
    g_hy.hidden = 1; HyStandAside(1); T(g_noDraw == 0 && !g_hyAside); g_hy.hidden = 0; HyStandAside(1); g_hy.hidden = 1; HyStandAside(0); T(g_noDraw == 1 && !g_hyAside); g_hy.hidden = 0, g_noDraw = 0;
    MI(0xFD5A90) = 2; HyStandAside(1); T(g_noDraw == 0 && !g_hyAside); MI(0xFD5A90) = 1;
    T(SH4R_Room302Eileen.eyeY == -322 && SH4R_Room302Eileen.eyeSub == 322 && SH4R_Room302Eileen.bobMul == 0 && SH4R_Room302Eileen.feel == 1);
    T(g_eyeGot[0] == 102 && g_eyeGot[1] == -322 && g_eyeGot[2] == 203);
    Leave(); T(Clean() && Gone() && Stock());
    Leave(); T(Clean() && !g_double);
    // another outfit: released, the new bank, built again in the same tick, another number
    Room(1), Frames(4), g_wasBuilt = SH4R_Room302Eileen.built;
    SH4R_Room302Eileen.release(2); T(Clean() && Gone() && Stock());
    Bankset(&g_bankI), g_idle = 0, Frame();
    T(Stands(36) && SH4R_Room302Eileen.built != g_wasBuilt && g_ebSeen.injured == 1 && g_ebSeen.slots == 200 && !g_ebSeen.startClip);
    g_idle = 1, Bankset(&g_bankE), g_bank = &g_bankE;         // a bank that changed without its release: gone now, there again next tick
    Frame(); T(!g_hy.built && Gone() && SH4R_Room302Eileen.eyeY == -322 && Said("eileen's body: released (the bank changed)"));
    Forgotten(), Frame(); T(Stands(36) && !g_ebSeen.injured && g_ebSeen.slots == 230 && g_ebSeen.startClip == 1);
    // the same bank read again at the same address
    ++g_y.bankSerial, Frame(); T(!g_hy.built);
    Forgotten(), g_near = 50, Frame(); T(Stands(36));
    // On -> Off -> On in the room, the other one stands in the same tick
    SH4R_Room302Eileen.release(1); T(Clean() && Gone() && Stock() && Said("eileen's body: released (release(1): the switch Off in Room 302)"));
    Bankset(&g_bankV), g_on = 0, Frame();
    T(g_hy.built && g_hy.who == HY_WHO_HENRY && g_hy.bones == 30 && g_tasks == 1 && Gone() && SH4R_Room302Body.eyeY == -332);
    Frames(3); T(!g_hy.hidden && g_near == 12.0f && g_drew);
    SH4R_Room302Body.release(1); T(Clean());
    Bankset(&g_bankE), g_on = 1, Frame(); T(Stands(36));
    Frames(3); T(g_near == 5.0f && SH4R_Room302Eileen.shown);
    // his tick while hers still stands, and the other way round: the old one ends first
    g_on = 0, Frame(); T(g_hy.built && g_hy.who == HY_WHO_HENRY && g_tasks == 1 && g_chans == 1 && g_models == 1 && !g_double && Gone() && Stock());
    T(Said("eileen's body: still built when a call for Henry came"));
    g_on = 1, Frame(); T(Stands(36) && Said("henry's body: still built when a call for Eileen came") && SH4R_Room302Body.eyeY == -300);
    // a table's draw and camera calls for the other's body do nothing
    { float m[16] = { 0 }, o[16]; T(SH4R_Room302Body.camPush((const float *)0x10834D0, o) == 0); g_seq[0] = 0; SH4R_Room302Body.buildMats((BYTE *)OBJ0, (float *)0x900000); T(!g_seq[0]); T(SH4R_Room302Eileen.camPush(m, o) == 0); }
    // Room 302 left without its destroy: nothing of the game's is touched
    Frames(3), g_calls = 0, SH4R_Room302Eileen.release(3); T(g_calls == 0 && !g_hy.built && Gone() && Stock());
    Forgotten(), g_near = 50, Room(1), Frames(3); T(Stands(36));
    MI(0xFD5A90) = 0x12, g_calls = 0, HyTick(); T(g_calls == 0 && !g_hy.built && Gone() && Said("eileen's body: visit"));
    Forgotten(), g_near = 50, Room(1), Frames(2);
    g_calls = 0, SH4R_Room302Eileen.stageList(1); T(!g_hy.built && g_calls == 0);  // a load on top of it
    Forgotten(), g_near = 50, Room(0x0A), g_calls = 0, SH4R_Room302Eileen.afterUpdate(); T(g_calls == 0 && !g_hy.built && Stock());  // the crawl
    // no bank: waits, says why once
    Room(1), Bankset(NULL), Frames(3); T(!g_hy.built && Said("not built yet this visit: Playable Eileen has no henry01 resident for her") && SH4R_Room302Eileen.wanted);
    Bankset(&g_bankE), Frame(); T(Stands(36));
    Leave();
    T(g_anom == 0);
}
static void RowsAndScenes(void)
{
    Partner(1), Room(1), Frames(4);
    g_ey[EYK_BODY] = 0, HyTick(); T(SH4R_Room302Eileen.wanted == 0);
    Frame(); T(Clean() && Gone() && Stock());                 // Show Body Off
    Frames(2); T(!g_eyeOurs && !g_hy.built);
    g_ey[EYK_BODY] = 1, Frame(); T(Stands(36) && SH4R_Room302Eileen.wanted == 1);
    g_ey[EYK_EYE] = 0, Frames(3); T(Stands(36) && !g_eyeOurs && SH4R_Room302Eileen.eyeY == -300 && SH4R_Room302Eileen.bobMul == 0);  // Eye Height Game
    g_ey[EYK_EYE] = 322, g_ey[EYK_NEAR] = 0, Frames(2); T(g_near == 50);
    g_ey[EYK_NEAR] = 5, g_ey[EYK_FEEL] = 0, Frames(2); T(g_near == 5 && SH4R_Room302Eileen.bobMul == 3 && SH4R_Room302Eileen.feel == 0);
    g_ey[EYK_FEEL] = 1;
    // a cutscene, a scene camera, an event, scripted; a collapse keeps her shown
    MI(0xFD5C20) = 1, Frame(); T(g_hy.hidden && !SH4R_Room302Eileen.shown && SH4R_Room302Eileen.built && g_near == 50 && SH4R_Room302Eileen.bobMul == 3 && !g_drew);
    MI(0xFD5C20) = 0, Frame(); T(!g_hy.hidden && g_near == 5);
    MI(0xFD5BE8) = 1, Frame(); T(g_hy.hidden && g_hy.why == HYH_SCENECAM && !SH4R_Room302Eileen.shown && g_near == 50 && !g_drew);  // v3.112.0 PEEP: a look through a peephole
    MI(0xFD5BE8) = 0, Frame(); T(!g_hy.hidden && g_near == 5);
    g_scene = 1, Frame(); T(g_hy.why == HYH_SCENECAM); g_scene = 0;
    MI(P0 + 0x214) = 100, Frame(); T(g_hy.why == HYH_STATE);
    MI(P0 + 0x214) = 78, g_peState.collapse = 2, g_peState.drop = 24.5f, MF(P0 + 0x44) += 24.5f, Frame();
    T(!g_hy.hidden && SH4R_Room302Eileen.shown && g_ebSeen.collapse == 2 && g_ebSeen.drop == 24.5f && g_pos[1] == 24.5f && SH4R_Room302Eileen.eyeY == 24.5f - 322);
    MI(P0 + 0x214) = 0, g_peState.collapse = 0, MF(P0 + 0x44) = -15, MI(P0 + 0x218) = 1, Frame(); T(g_hy.why == HYH_SCRIPT);
    MI(P0 + 0x218) = 0, Frame(); T(!g_hy.hidden);
    // how far the camera may be: 96 + Camera Ahead + 0.8 x what Eye Height is below hers
    MF(0xFD5AC0 + 48) = MF(0x12E3E30 + 48) = MF(P0 + 0x40) + 95, MF(0xFD5AC0 + 56) = MF(0x12E3E30 + 56) = MF(P0 + 0x48), After(); T(!g_hy.hidden);
    MF(0xFD5AC0 + 48) = MF(0x12E3E30 + 48) = MF(P0 + 0x40) + 97, After(); T(g_hy.why == HYH_AWAY && Said("eileen's body: hidden: the camera away from her"));
    g_ey[EYK_AHEAD] = 2, After(); T(!g_hy.hidden);
    g_ey[EYK_AHEAD] = 0, g_ey[EYK_EYE] = 312, After(); T(!g_hy.hidden);
    g_ey[EYK_EYE] = 322, Frames(2);
    // the opening nightmare: none, the game's eye, before her tick too
    MI(0xFD5AB0) = 30, HyTick();
    { float e[3] = { 1, 2, 3 }; T(SH4R_Room302Eileen.eye(e) == 0 && e[0] == 1 && e[1] == 2); }
    Frames(2); T(Clean() && Gone() && Stock() && Said("eileen's body: held back: the opening nightmare"));
    *(BYTE *)(0x13D80A0 + 0x5E2 / 8) |= 1 << (0x5E2 & 7), Frame(); T(Stands(36));  // Henry woke up later on: it is not the nightmare
    MI(0xFD5AB0) = 2;
    // a lost channel: she ends, then stands again
    MI(P0 + 0x3C0) = 0, Frame(); T(!g_hy.built && Said("released (lost"));
    Forgotten(), Frame(); T(Stands(36));
    // the draw list full, no task slot: no leak
    Leave(), g_full = 1, Room(1), Frames(2); T(!g_hy.built && !g_tasks && !g_models && Gone()); g_full = 0;
    g_noTask = 1, Frame(); T(!g_hy.built && !g_models); g_noTask = 0;
    Frame(); T(Stands(36)); Leave(); T(Clean() && !g_anom);
}
// the pose against the formula of the contract (2.2), the order of the calls, the draw
static void PoseAndDraw(void)
{
    static const int kFps[3] = { 30, 60, 180 };
    float worst = 0;
    int r, i;
    for (r = 0; r < 6; ++r) {
        const float s = 30.0f / kFps[r % 3], feel = r < 3 ? 1.0f : 0.5f;
        float by = 0, sp = 0;
        int ok = 0;
        Partner(1);
        if (r & 1) Bankset(&g_bankI);
        g_ey[EYK_FEEL] = feel, g_ey[EYK_DOWN] = 3, MI(0x5D5248) = kFps[r % 3], Room(1), g_yaw = 3.0f, Frames(3);
        by = g_hy.bodyYaw, sp = g_hy.speed;
        for (i = 0; i < 200; ++i) {
            float yaw, e, lag = 0.1745f * feel, px, pz, d;
            g_yaw += (i % 50 < 25 ? 0.12f : -0.05f) * s, g_pitch = sinf(0.1f * i), Walk(i % 40 < 30 ? 7 * s : 0);
            px = g_ring[(g_ringN - 1) & 3].p[0], pz = g_ring[(g_ringN - 1) & 3].p[1];                   // the drawn camera of this frame is the last push
            yaw = atan2f(g_ring[(g_ringN - 1) & 3].f[0], g_ring[(g_ringN - 1) & 3].f[1]);
            g_seq[0] = 0, Frame();
            for (e = yaw - by; e > 3.1415927f;) e -= 6.2831853f;
            while (e < -3.1415927f) e += 6.2831853f;
            e *= expf(-(1.0f / kFps[r % 3]) / (0.07f * feel)), e = e > lag ? lag : e < -lag ? -lag : e, by = yaw - e;
            d = sqrtf(g_vx * g_vx + g_vz * g_vz), sp = 0.5f * (sp + d);
            ok += fabsf(g_pos[0] - (px - 23 * sinf(by))) < 1e-3f && fabsf(g_pos[2] - (pz - 23 * cosf(by))) < 1e-3f && g_pos[1] == 3.0f && fabsf(g_hy.speed - sp) < 1e-3f;
            if (fabsf(g_pos[0] - (px - 23 * sinf(by))) > worst) worst = fabsf(g_pos[0] - (px - 23 * sinf(by)));
            if (i == 10) {
                T(strstr(g_seq, "EcEye EcPush CamSet Quat Rot Pos EwTick Advance EcTick ") != NULL && strstr(g_seq, "EwOutArm EcFold") != NULL);
                T(g_ecLast[0] == g_hy.fx && g_ecLast[1] == g_hy.fz && g_ecLast[2] == g_ewLast[2] && fabsf(g_ewLast[4] - 7 * s) < 1e-3f);
                T(g_ebSeen.fps == kFps[r % 3] && g_ebSeen.k30 == HyRateK(kFps[r % 3]) && g_ebSeen.yawRate == 0.01f && g_ebSeen.inOk == 1 && g_ebSeen.injured == (r & 1) && g_ebSeen.outfit == 1);
                // the draw: the pose moved under the drawn camera's own point, then the fold at her facing, then the head back
                T(g_drew && fabsf(g_drawnHead[0] - (g_pos[0] + 10.7f - 8 * g_hy.fx)) < 1e-3f && g_foldF[0] == g_hy.fx);
                T(MF(0x900000 + 11 * 64) == 1.0f && fabsf(MF(0x900000 + 11 * 64 + 48) - (g_pos[0] + 11)) < 1e-3f);
            }
        }
        T(ok == 200);
        Leave(), T(Clean());
    }
    printf("  pose: largest difference to the formula %.6f\n", worst);
    // a camera one push newer at the draw: everything moves with it; the redraw's copy closes the neck as her own draw does
    Partner(1), Room(1), Frames(4);
    {
        static float copy[R3_FOLD_MAX * 16];
        float *m = (float *)0x900000, *dc = (float *)0xFD5AC0, x;
        Walk(6), g_pitch = 0.4f, Frame(), Frame();
        memcpy(dc, (void *)0xFD5B00, 64);
        G_Mats(NULL, m), x = m[20 * 16 + 12];
        HyPreDraw(g_hy.task), SH4R_Room302Eileen.buildMats((BYTE *)OBJ0, m);
        T(fabsf(m[20 * 16 + 12] - x - g_vx) < 1e-3f && m[11 * 16] == 0.001f);
        x = m[11 * 16 + 12], HyPostDraw(g_hy.task);
        T(m[11 * 16] == 1.0f && HyRedrawFolds() && EbRedrawFold(m, copy, 36) == 6 && copy[11 * 16 + 12] == x && m[11 * 16] == 1.0f);
        T(EbRedrawFold(m, copy, 30) == 0);
        // v3.94.0 WHOLE: a second bone build in one draw starts from fresh matrices: the same picture, and the head put back is moved once
        G_Mats(NULL, m), HyPreDraw(g_hy.task), SH4R_Room302Eileen.buildMats((BYTE *)OBJ0, m), G_Mats(NULL, m), SH4R_Room302Eileen.buildMats((BYTE *)OBJ0, m);
        T(m[11 * 16 + 12] == x && m[11 * 16] == 0.001f), HyPostDraw(g_hy.task);
        T(fabsf(m[11 * 16 + 12] - (g_pos[0] + 11 + g_vx)) < 1e-3f && m[11 * 16] == 1.0f);
        g_ey[EYK_HEAD] = 0, T(!HyRedrawFolds());
        g_seq[0] = 0, Frame(); T(strstr(g_seq, "EwOutArm") && !strstr(g_seq, "EcFold") && g_drawnHead[1] == g_pos[1] - 28 * 11);
        g_seq[0] = 0, SH4R_Room302Eileen.buildMats((BYTE *)OBJ0, m); T(!strstr(g_seq, "EwOutArm"));  // not in her own draw: left alone
    }
    // v3.94.0 WHOLE: an outfit change with the stick held: no input on the tick of the build, from the next one on it counts
    Walk(6), g_peState.inOk = 1, g_peState.inF = 0.5f, Frame(), T(g_ebSeen.inOk && g_ebSeen.inF == 0.5f);
    SH4R_Room302Eileen.release(2), Bankset(&g_bankE), Frame(), T(g_hy.built && !g_ebSeen.inOk && g_ebSeen.inF == 0), Frame(), T(g_ebSeen.inOk && g_ebSeen.inF == 0.5f);
    // no movement ran: no input; no look of ours: the game's own turn
    g_peState.inOk = 0, g_peState.inF = 0.5f, SH4R_Room302.lookTicks--, MF(P0 + 0x64) = 0.02f, Frame(); T(!g_ebSeen.inOk && g_ebSeen.inF == 0 && g_ebSeen.yawRate == 0.02f);
    Leave();
}
static void Faults(void)
{
    int b;
    for (b = B_EYE; b <= B_FOLD; ++b) {
        Partner(1), Room(1), Frames(4), T(Stands(36));
        g_boom = b, Frame();
        T(!g_boom && !g_hy.built && g_ebFault && g_ebHost == EB_HOST_NONE && Gone() && Stock() && !SH4R_Room302Eileen.wanted && g_anom == 1 && g_near == 50);
        g_calls = 0, SH4R_Room302Eileen.afterUpdate(); T(g_calls == 0 && !g_hy.built && Stock());
        // Henry's goes on
        Forgotten(), Bankset(&g_bankV), g_on = 0, Frames(3); T(g_hy.built && g_hy.who == HY_WHO_HENRY && !g_hyFault);
        Leave(); T(Clean());
    }
}
static void FaultInBuild(void)                               // the game's own call fails half way through a build (Codex 394-2)
{
    Partner(1), Room(1), g_noDraw = 0, g_boom = B_ANIM, Frames(3);
    T(!g_boom && !g_hy.built && g_ebFault && g_noDraw == 1 && Stock() && g_anom == 1 && g_near == 50);  // the half-made body is not drawn
    g_calls = 0, Frames(3); T(g_calls == 3 && !g_hy.built && g_noDraw == 1);                            // and nothing touches it again (3: the game's own camera, one a frame)
    Forgotten(), Bankset(&g_bankV), g_on = 0, Frames(3); T(g_hy.built && g_hy.who == HY_WHO_HENRY && !g_hyFault);
    Leave(); T(Clean());
}
static BYTE *g_snap;
static void TodaysPe(void)                                    // a Playable Eileen without bit 8: not one call, not one write
{
    float xyz[3] = { 1, 2, 3 }, o[16];
    Partner(0), Room(1), Frames(2);
    T(g_ebHost == EB_HOST_OLD_PE && !g_eyTicks && !g_hy.built && !SH4R_Room302Eileen.wanted);
    g_snap = malloc(sizeof g_arena), memcpy(g_snap, g_arena, sizeof g_arena), g_calls = 0, g_seq[0] = 0;
    HyTick();
    SH4R_Room302Eileen.stageList(1), SH4R_Room302Eileen.afterUpdate(), SH4R_Room302Eileen.buildMats((BYTE *)OBJ0, (float *)0x900000);
    T(SH4R_Room302Eileen.camPush((const float *)0x10834D0, o) == 0 && SH4R_Room302Eileen.eye(xyz) == 0 && xyz[0] == 1);
    SH4R_Room302Eileen.release(1), SH4R_Room302Eileen.release(3), SH4R_Room302Eileen.destroy(), HyTick();
    T(g_calls == 0 && !g_seq[0] && !memcmp(g_snap, g_arena, sizeof g_arena) && Stock() && Gone());
    Bankset(&g_bankV), g_on = 0, Frames(3); T(g_hy.built && g_hy.who == HY_WHO_HENRY && g_drew);  // Henry's as ever
    Leave(); T(Clean() && !g_anom);
}
#endif
#ifndef HENRY_HAND
int main(int n, char **v)
{
    Setup();
    if (n > 2 && !strcmp(v[1], "trace")) return Trace(v[2]);
#ifndef HB_OLD
    memcpy(g_ey, kEy, sizeof g_ey);
    Hosts(), Events(), RowsAndScenes(), PoseAndDraw(), Faults(), FaultInBuild(), TodaysPe();
    printf("ebody host: %d checks, %d failed\n", g_n, g_bad);
#endif
    return g_bad != 0;
}
#endif
