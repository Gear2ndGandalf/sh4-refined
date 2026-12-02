// v3.66 CO366: native test of src\collision_sim.h (the player <-> companion collision at 60 / 120 / 180,
// staging\v365_next\collision\DESIGN.md r1 cause A and group C). x86 only (the ramp cave is x87 inline asm).
//   1. the stock exe (GOG v7, whole-file MD5 15a85581 by stockhash_sim.h): the 8 sites, the instructions around them,
//      the constants they read; v3.66 FIX1 CO366-002: every number the models of 5 and 6 use, read from the exe here
//      (her state 8 start speeds / deltas / caps / floors, the push-apart's 80 and 0.9, the player's clamp 25), and
//      v3.66 FIX1 CO366-001: the task layout and the companion pointers the carry's checks read (set / cleared where)
//   2. the shove threshold per rate (15.0 bit-exact at 30)
//   3. the ramp cave's own text against `fadd [esi+194h]`: bit-exact at g_cs = 1, x g_cs otherwise, the x87 stack kept
//   4. the push carry (shares, clamp, every drop rule); 4b (FIX1 CO366-001): a carry dies with her task: freed,
//      replaced, parked, the pointer cleared, and on every lifecycle edge CoCarryLife knows (audit R11: + a door
//      start, a screen fade, a script holding the player)
//   5. "can push": a run starts the shove and a walk does not at every rate; her slide within 2 % (shove) / 3 % (gentle
//      steps) of 30's (shove_sim.py's model), the stock add N/30 times off (a negative case). FIX1 CO366-002: the ramp
//      step is the dll's own cave text (3), the numbers are the exe's (1); the rest is a MODEL (labelled below)
//   6. "blocked": block_sim.py's 1-D model (her back to a wall) for every gate setting x rate x gait x delay: the
//      nearest centre distance never more than 2 u below 30's and the player never through her; the stock gate 1 at 60
//      run must fail it (the bug, kept as a negative case). FIX1 CO366-002: the push and clamp numbers are the exe's
//      (1), the carry runs through the header's CoTaskActive / CoCarryTake / CoCarryNext / CoCarryGateExit as
//      collision.inc calls them; the gate rhythm and the contact distance are a MODEL (labelled below)
// Usage: out\collision_sim_test.exe [path of the stock sh4.exe] (default SH4Decomp orig\sh4.exe)
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/collision_sim.h"
#include "../src/stockhash_sim.h"  // the whole-file check of the stock exe (length + MD5, no bytes in the source)

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static unsigned char *g_exe;
static long g_exeN;
static unsigned char *ReadAll(const char *path, long *n)
{
    FILE *f = fopen(path, "rb");
    unsigned char *b;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *n = ftell(f);
    fseek(f, 0, SEEK_SET);
    b = (unsigned char *)malloc(*n + 1);
    if (b && fread(b, 1, *n, f) != (size_t)*n) { free(b); b = NULL; }
    fclose(f);
    return b;
}
// the stock exe's sections (GOG v7): .text VA 0x401000 at file 0x200, .rdata VA 0x5B7000 at 0x1B5600
static const unsigned char *Va(unsigned long va)
{
    if (!g_exe) return NULL;
    if (va >= 0x401000 && va < 0x401000 + 0x1B5294) return g_exe + (va - 0x400E00);
    if (va >= 0x5B7000 && va < 0x5B7000 + 0x1D302) return g_exe + (va - 0x5B7000 + 0x1B5600);
    return NULL;
}
static int Is(unsigned long va, const unsigned char *b, int n) { const unsigned char *p = Va(va); return p && !memcmp(p, b, n); }
static float F32(unsigned long va) { float f = 0.0f; if (Va(va)) memcpy(&f, Va(va), 4); return f; }
static unsigned long U32(const unsigned char *p) { unsigned long u; memcpy(&u, p, 4); return u; }
static unsigned long Rel(unsigned long va) { long r; memcpy(&r, Va(va + 1), 4); return (unsigned long)(va + 5 + r); }

// v3.66 FIX1 CO366-002: decoders of the few instruction forms the checks read: the opcode, the ModRM fields and the
// operand are named, the exe's bytes are never copied into the source
// `op /reg m32` with an absolute operand (ModRM mod 00, rm 101: disp32): its address
static int MemOp(unsigned long va, unsigned char op, int reg, unsigned long *addr)
{
    const unsigned char *p = Va(va);
    if (!p || p[0] != op || p[1] != (unsigned char)(reg << 3 | 5)) return 0;
    *addr = U32(p + 2);
    return 1;
}
// the float an x87 `op /reg m32` reads (D8 /2 fcom, D8 /4 fsub, D8 /5 fsubr, D8 /1 fmul, D9 /0 fld)
static int FpuConst(unsigned long va, unsigned char op, int reg, float *f)
{
    unsigned long a;
    if (!MemOp(va, op, reg, &a) || !Va(a)) return 0;
    *f = F32(a);
    return 1;
}
// `mov dword ptr [esi+disp32], imm32` (C7 /0, ModRM mod 10 rm 110): the imm32 as a float
static int MovEsiImm(unsigned long va, unsigned long disp, float *f)
{
    const unsigned char *p = Va(va);
    if (!p || p[0] != 0xC7 || p[1] != 0x86 || U32(p + 2) != disp) return 0;
    memcpy(f, p + 6, 4);
    return 1;
}
// `mov dword ptr [esi+disp32], r32` (89 /r, ModRM mod 10 rm 110)
static int MovEsiReg(unsigned long va, unsigned long disp, int reg)
{
    const unsigned char *p = Va(va);
    return p && p[0] == 0x89 && p[1] == (unsigned char)(0x86 | reg << 3) && U32(p + 2) == disp;
}
// `mov r32, imm32` (B8+r): the imm32 as a float
static int MovRegImm(unsigned long va, int reg, float *f)
{
    const unsigned char *p = Va(va);
    if (!p || p[0] != 0xB8 + reg) return 0;
    memcpy(f, p + 1, 4);
    return 1;
}
// `mov dword ptr [disp32], imm32` (C7 /0, ModRM 05) with imm32 = 0: the address cleared
static int MovAbsZero(unsigned long va, unsigned long *addr)
{
    const unsigned char *p = Va(va);
    if (!p || p[0] != 0xC7 || p[1] != 0x05 || U32(p + 6) != 0) return 0;
    *addr = U32(p + 2);
    return 1;
}
// `push imm32` (68)
static int PushImm(unsigned long va, unsigned long *imm)
{
    const unsigned char *p = Va(va);
    if (!p || p[0] != 0x68) return 0;
    *imm = U32(p + 1);
    return 1;
}
// a `call rel32` to target in [lo, hi)
static int CallsIn(unsigned long lo, unsigned long hi, unsigned long target)
{
    unsigned long va;
    for (va = lo; va + 5 <= hi; ++va)
        if (Va(va) && *Va(va) == 0xE8 && Rel(va) == target) return 1;
    return 0;
}
enum { R_EAX, R_ECX, R_EDX, R_EBX, R_ESP, R_EBP, R_ESI, R_EDI };

// ---------------------------------------------------------------- the model's numbers (5, 6)
// Defaults = DESIGN.md section 1.2 / 1.1; TestExe replaces each with the exe's own and checks they agree, so the models
// run on the game's numbers whenever the stock exe is there.
typedef struct {
    const char *what;
    float v0, d0;      // her start speed [esi+190h] and speed delta [esi+194h] (set when the step starts)
    float c;           // the delta's decrement per tick (a table row; 0 = none: the gentle steps)
    float cap;         // gentle: the speed cap (fcom right after the ramp site); 0 = a shove: floored at 0 there
    float tol;         // allowed slide difference from 30's
} SlideCase;
static SlideCase g_slide[4] = {
    { "shove front", 15.0f, -0.25f, 0.1f, 0.0f, 0.02f },
    { "shove back", 10.0f, -0.15f, 0.005f, 0.0f, 0.02f },
    { "gentle back", 1.0f, 0.5f, 0.0f, 8.0f, 0.03f },
    { "gentle forward", 1.0f, 1.0f, 0.0f, 10.0f, 0.03f },
};
static float g_pushReach = 80.0f, g_pushK = 0.9f;  // the push-apart: k x (reach - d) when the centres are closer than reach
static float g_clamp30 = CO_PUSH30;                // the player's builder: the push clamp per 30 Hz tick

// ---------------------------------------------------------------- 1. the stock exe
static void TestExe(const char *path)
{
    static const unsigned char kFldPrev[] = { 0xD9, 0x86, 0xD0, 0x01, 0x00, 0x00 };  // fld dword ptr [esi+1D0h] (prev_speed)
    static const unsigned char kAddEsp4[] = { 0x83, 0xC4, 0x04 };
    static const unsigned char kPushFn[] = { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x08 };  // push ebp; mov ebp,esp; mov eax,[ebp+8]
    static const unsigned char kMove[] = { 0x68, 0x90, 0x0F, 0x0A, 0x01 };  // 0x448203 push 10A0F90 (gPlayer[0].prev_pos)
    static const unsigned char kMove2[] = { 0x68, 0x70, 0x0F, 0x0A, 0x01 };  // 0x44820C push 10A0F70 (gPlayer[0].draw_pos)
    static const unsigned char kRow1[] = { 0xD8, 0x25, 0xC8, 0x7D, 0x5B, 0x00 };  // 0x44839F fsub [5B7DC8] (0.1, a table row)
    static const unsigned char kRow2[] = { 0xD8, 0x25, 0x7C, 0x74, 0x5B, 0x00 };  // 0x4484EF fsub [5B747C] (0.005, a table row)
    // her state 8 (0x448150): where each step sets its start speed / delta, and the ramp site whose next instruction is
    // the cap (gentle) or the floor at 0 (shove); the shove's decrement row
    static const struct { unsigned long v0At, d0At, siteAt, rowAt; } kStep[4] = {
        { 0x44833F, 0x448335, 0x448378, 0x44839F },  // shove front (the "shove forward ramp" site)
        { 0x448481, 0x44848B, 0x4484C8, 0x4484EF },  // shove back
        { 0x4482C7, 0x4482BD, 0x4482E4, 0 },         // gentle step back
        { 0, 0, 0x4483ED, 0 },                       // gentle step forward: 0x4483B2 mov ebx, 1.0 -> both (0x4483CE / 0x4483D4)
    };
    // the push-apart's `fsubr [80.0]` and `fmul [0.9]`: Eileen 0x4498B0 (SH4Decomp EileenPushApart), Cynthia 0x4ECEB0
    static const unsigned long kReach[2] = { 0x4499A7, 0x4ECF99 }, kK[2] = { 0x4499BD, 0x4ECFAF };
    int i, w;
    g_exe = ReadAll(path, &g_exeN);
    if (!g_exe) {
        printf("NOTE: %s not found: the exe checks are skipped, the models run on DESIGN.md's numbers\n", path);
        return;
    }
    CHECK(StockHashOk(g_exe, (int)g_exeN, "15a85581eca3d0664089c440b0acada1"), "the exe is the stock GOG v7 sh4.exe (md5 15a85581)");
    for (i = 0; i < CO_NSITE_A; ++i)
        CHECK(Is(kCoSiteA[i].va, kCoSiteA[i].stock, kCoSiteA[i].len), "group A site %08lX (%s) as the stock exe", kCoSiteA[i].va, kCoSiteA[i].what);
    for (i = 1; i < CO_NSITE_A; ++i)  // every ramp site has only prev_speed on the x87 stack (the cave needs one more slot)
        CHECK(Is(kCoSiteA[i].va - 6, kFldPrev, 6), "%08lX: `fld [esi+1D0h]` right before the add", kCoSiteA[i].va);
    for (i = 0; i < CO_NSITE_C; ++i) {
        CHECK(Is(kCoSiteC[i].va, kCoSiteC[i].stock, kCoSiteC[i].len), "group C site %08lX (%s) as the stock exe", kCoSiteC[i].va, kCoSiteC[i].what);
        CHECK(Rel(kCoSiteC[i].va) == CO_PUSH_FN, "%08lX calls 5307B0 (%08lX)", kCoSiteC[i].va, Rel(kCoSiteC[i].va));
        CHECK(Is(kCoSiteC[i].va + 5, kAddEsp4, 3), "%08lX: the caller pops one argument (cdecl)", kCoSiteC[i].va);
    }
    CHECK(Is(CO_PUSH_FN, kPushFn, 6), "5307B0 reads one stack argument (the move vector)");
    CHECK(F32(CO_THR_CONST) == CO_THR30, "[5B7EE0] = 15.0 (%g)", F32(CO_THR_CONST));
    CHECK(Is(0x448203, kMove, 5) && Is(0x44820C, kMove2, 5), "0x448203: the shove measures |draw_pos - prev_pos| (one tick)");
    CHECK(Is(0x44839F, kRow1, 6) && F32(0x5B7DC8) == 0.1f, "0x44839F: the shove front delta's decrement 0.1 (a table row)");
    CHECK(Is(0x4484EF, kRow2, 6) && F32(0x5B747C) == 0.005f, "0x4484EF: the shove back delta's decrement 0.005 (a table row)");

    // ---- v3.66 FIX1 CO366-002: the models' numbers, from the exe (each must agree with DESIGN.md's)
    for (i = 0; i < 4; ++i) {
        SlideCase *const s = &g_slide[i];
        float v0 = 0.0f, d0 = 0.0f, lim = -1.0f, c = 0.0f;
        int ok;
        if (kStep[i].v0At) {
            ok = MovEsiImm(kStep[i].v0At, 0x190, &v0) && MovEsiImm(kStep[i].d0At, 0x194, &d0);
        } else {  // gentle forward: one register (ebx = 1.0) stored as both
            ok = MovRegImm(0x4483B2, R_EBX, &v0) && MovEsiReg(0x4483CE, 0x194, R_EBX) && MovEsiReg(0x4483D4, 0x190, R_EBX);
            d0 = v0;
        }
        ok = ok && FpuConst(kStep[i].siteAt + 6, 0xD8, 2, &lim);  // fcom right after the ramp site: the cap / the floor
        if (kStep[i].rowAt) ok = ok && FpuConst(kStep[i].rowAt, 0xD8, 4, &c);  // fsub: the decrement row
        CHECK(ok && v0 == s->v0 && d0 == s->d0 && c == s->c && (s->cap > 0.0f ? lim == s->cap : lim == 0.0f),
              "%s: start speed %g, delta %g, decrement %g, %s %g as the exe sets them", s->what, v0, d0, c,
              s->cap > 0.0f ? "cap" : "floor", lim);
        if (ok) s->v0 = v0, s->d0 = d0, s->c = c, s->cap = s->cap > 0.0f ? lim : 0.0f;
    }
    for (w = 0; w < 2; ++w) {
        float reach = 0.0f, k = 0.0f;
        const int ok = FpuConst(kReach[w], 0xD8, 5, &reach) && FpuConst(kK[w], 0xD8, 1, &k);
        CHECK(ok && reach == 80.0f && k == 0.9f, "%s's push-apart: 0.9 x (80 - d) (%08lX fsubr %g, %08lX fmul %g)",
              w ? "Cynthia" : "Eileen", kReach[w], reach, kK[w], k);
        CHECK(Rel(kCoSiteC[w].va) == CO_PUSH_FN && kReach[w] < kCoSiteC[w].va && kCoSiteC[w].va - kReach[w] < 0x60,
              "%s: the push the carry takes (%08lX) is that 0.9 x (80 - d)", w ? "Cynthia" : "Eileen", kCoSiteC[w].va);
        if (ok && !w) g_pushReach = reach, g_pushK = k;
    }
    {
        float clamp = 0.0f, slow = 0.0f;
        const int ok = FpuConst(0x52F387, 0xD9, 0, &clamp) && FpuConst(0x52F37F, 0xD9, 0, &slow);
        CHECK(ok && clamp == CO_PUSH30 && slow == 5.0f, "0x52F260: the player's push clamp 25 a tick (%g; 5 while P+0x228: %g) = CO_PUSH30",
              clamp, slow);
        if (ok) g_clamp30 = clamp;
    }

    // ---- v3.66 FIX1 CO366-001: what the carry's liveness check reads
    {
        unsigned long a = 0, imm = 0;
        const unsigned char *p = Va(0x553859), *q = Va(0x553869), *r = Va(0x55386F), *g = Va(0x5538FD), *z = Va(0x553AC3);
        // SystemTaskRunGroup 0x553850: esi = gTasks + 0x404 (update); `test byte [esi+28h],1`; `movsx ecx,word [esi+2Ah]`
        CHECK(p && p[0] == 0xBE && U32(p + 1) == 0x11B6020UL + CO_TASK_FN, "0x553859: the task loop walks Task.update at +0x404");
        CHECK(q && q[0] == 0xF6 && q[1] == 0x46 && q[2] == CO_TASK_FLAGS - CO_TASK_FN && q[3] == 1,
              "0x553869: the loop skips a task with flags (+0x42C) bit 0");
        CHECK(r && r[0] == 0x0F && r[1] == 0xBF && r[2] == 0x4E && r[3] == CO_TASK_GROUP - CO_TASK_FN,
              "0x55386F: the loop runs a group's tasks (+0x42E, a short)");
        CHECK(g && g[0] == 0x66 && g[1] == 0x89 && g[2] == 0x88 && U32(g + 3) == CO_TASK_GROUP,
              "0x5538F0 SystemTaskSetGroup writes +0x42E");
        CHECK(z && z[0] == 0xB9 && U32(z + 1) * 4 == 0x430 && Va(0x553AC8) && Va(0x553ACA)[0] == 0xF3 && Va(0x553ACA)[1] == 0xAB,
              "0x553AA0 SystemTaskFree zeroes the whole 0x430-byte slot (update = 0) after its destroy");
        // the pointers: set by the spawns / inits, cleared by the destroys
        CHECK(PushImm(0x44B5C1, &imm) && imm == kCoFnE[0] && MemOp(0x44B5CF, 0x89, R_ESI, &a) && a == CO_EILEEN_TASK,
              "0x44B5B0 EileenSpawn: a task of 0x44ADE0 into gEileenTask");
        CHECK(MemOp(0x44ABCF, 0x89, R_EDI, &a) && a == CO_EILEEN_TASK, "0x44ABB0 EileenTaskInit: gEileenTask = the task");
        CHECK(PushImm(0x4ED1C1, &imm) && imm == kCoFnC[0] && MemOp(0x4ED1CF, 0x89, R_ESI, &a) && a == CO_CYNTHIA_TASK,
              "0x4ED1B0 CynthiaTaskEnsure: a task of 0x4ED000 into gCynthiaTask");
        CHECK(MemOp(0x4ED5E0, 0x89, R_EBX, &a) && a == CO_CYNTHIA_TASK, "0x4ED4F0 CynthiaScriptedTask: gCynthiaTask = the task");
        // audit R11: 0x4F06D0 stores the exit the player takes into gGame.exit (the door start CoCarryLife reads)
        CHECK(MemOp(0x4F07CA, 0x89, R_ESI, &a) && a == 0xFD5C3CUL, "0x4F06D0: gGame.exit [0xFD5C3C] = the exit taken");
        CHECK(MovAbsZero(0x449A41, &a) && a == CO_EILEEN_TASK && MovAbsZero(0x445BC0, &a) && a == CO_EILEEN_TASK,
              "EileenTaskDestroy 0x449A10 / 0x445BC0 clear gEileenTask");
        CHECK(MovAbsZero(0x4EB94B, &a) && a == CO_CYNTHIA_TASK && MovAbsZero(0x4EB7B0, &a) && a == CO_CYNTHIA_TASK,
              "CynthiaTaskDestroy 0x4EB920 / 0x4EB7B0 clear gCynthiaTask");
        for (i = 0; i < CO_NFN_E; ++i)  // the first 0x40 bytes of each of her updates call EileenTaskInit
            CHECK(CallsIn(kCoFnE[i], kCoFnE[i] + 0x40, 0x44ABB0), "%08lX (Eileen's update) calls EileenTaskInit: it sets gEileenTask",
                  kCoFnE[i]);
    }
}

// ---------------------------------------------------------------- 2. the threshold
static void TestThreshold(void)
{
    const float f15 = 15.0f;
    float t = CoShoveThr(30);
    CHECK(!memcmp(&t, &f15, 4), "30: the stock 15.0 bit for bit");
    CHECK(CoShoveThr(60) == 7.5f && CoShoveThr(120) == 3.75f && CoShoveThr(180) == 2.5f, "60 / 120 / 180: 15 x 30 / N");
    CHECK(CoShoveThr(0) == 15.0f && CoShoveThr(25) == 15.0f && CoShoveThr(1001) == 15.0f && CoShoveThr(-5) == 15.0f,
          "out of range: 15.0");
}

// ---------------------------------------------------------------- 3. the ramp cave (the dll's own asm text)
static float g_cs = 1.0f;
static __declspec(naked) void Cave(void) { CO_RAMP_CAVE(g_cs) }
static float RunCave(const unsigned char *work, float prev, int times)
{
    float res = 0.0f;
    __asm {
        push esi
        mov esi, work
        fld prev
        mov ecx, times
    again:
        call Cave
        dec ecx
        jnz again
        fstp res
        pop esi
    }
    return res;
}
static float RunStock(const unsigned char *work, float prev, int times)
{
    float res = 0.0f;
    __asm {
        push esi
        mov esi, work
        fld prev
        mov ecx, times
    again:
        fadd dword ptr [esi + 194h]
        dec ecx
        jnz again
        fstp res
        pop esi
    }
    return res;
}
static void TestCave(void)
{
    static const float kPrev[] = { 0.0f, 1.0f, 15.0f, 8.0f, 0.3333333f, 9.999999f, -0.0f, 1e-7f };
    static const float kDelta[] = { 0.5f, -0.25f, 1.0f, -0.15f, 0.2f, -0.1234567f, 0.005f, 3.0e-5f };
    unsigned char work[0x200];
    int i, j, same = 1;
    memset(work, 0, sizeof work);
    g_cs = 1.0f;
    for (i = 0; i < 8; ++i)
        for (j = 0; j < 8; ++j) {
            float a, b;
            memcpy(work + 0x194, &kDelta[j], 4);
            a = RunCave(work, kPrev[i], 1);
            b = RunStock(work, kPrev[i], 1);
            if (memcmp(&a, &b, 4)) same = 0;
            a = RunCave(work, kPrev[i], 20);  // 20 in a row: a cave that left a value on the x87 stack would overflow it
            b = RunStock(work, kPrev[i], 20);
            if (memcmp(&a, &b, 4)) same = 0;
        }
    CHECK(same, "g_cs = 1: the cave = `fadd [esi+194h]` bit for bit (64 pairs, once and 20 times in a row)");
    g_cs = 0.5f;
    {
        float d = -0.25f, r;
        memcpy(work + 0x194, &d, 4);
        r = RunCave(work, 15.0f, 1);
        CHECK(r == 14.875f, "60: 15 + (-0.25 x 0.5) = 14.875 (%g)", r);
        CHECK(r == CoRampStep(15.0f, d, 0.5f), "the cave = CoRampStep (%g)", r);
        r = RunCave(work, 15.0f, 20);
        CHECK(r == 12.5f && _finite(r), "60: 20 adds in a row 12.5, the stack kept (%g)", r);
    }
    g_cs = 1.0f / 6.0f;
    {
        float d = 0.5f, r;
        memcpy(work + 0x194, &d, 4);
        r = RunCave(work, 1.0f, 6);
        CHECK(r > 1.4999f && r < 1.5001f, "180: six ticks add one 30 Hz delta (%g)", r);
    }
    g_cs = 1.0f;
}

// ---------------------------------------------------------------- task slots for 4, 4b, 6 (the pool's 0x430 bytes)
typedef struct { unsigned char b[0x430]; } Slot;
static void SlotSet(Slot *s, unsigned long fn, short flags, short group)
{
    memset(s, 0, sizeof *s);
    memcpy(s->b + CO_TASK_FN, &fn, 4);
    memcpy(s->b + CO_TASK_FLAGS, &flags, 2);
    memcpy(s->b + CO_TASK_GROUP, &group, 2);
}
// collision.inc's CoPushCarryC: which pointer names the pushing task (ptr[who] = what gEileenTask / gCynthiaTask hold),
// -1 when none or the frame is not one a carry lives in
static int PushWho(Slot *const ptr[2], const void *task, int life, int *group)
{
    int who;
    const void *active = NULL;
    for (who = CO_EILEEN; who <= CO_CYNTHIA && (active = CoTaskActive(ptr[who] ? ptr[who]->b : NULL, 1, who, group)) != task; ++who) {}
    return active == task && life ? who : -1;
}
// collision.inc's CoFrameEnd: the next share with her task checked as the dll checks it
static int FrameNext(CoCarry *c, float *out, int rate, unsigned room, int life, Slot *const ptr[2])
{
    int group;
    const void *active;
    if (c->left <= 0) return 0;
    active = c->who == CO_EILEEN || c->who == CO_CYNTHIA ? CoTaskActive(ptr[c->who] ? ptr[c->who]->b : NULL, 1, c->who, &group) : NULL;
    if (!active) group = -1;
    return CoCarryNext(c, out, rate, room, life, active, group);
}

// ---------------------------------------------------------------- 4. the carry
static void TestCarry(void)
{
    CoCarry c;
    float v[3], out[3], sum[3];
    int i, r, k;
    const int task = 1, other = 2;
    memset(&c, 0, sizeof c);
    CHECK(CoCarryShares(30) == 0 && CoCarryShares(20) == 0 && CoCarryShares(1001) == 0, "no carry at or under 30, above 1000");
    CHECK(CoCarryShares(60) == 2 && CoCarryShares(120) == 4 && CoCarryShares(180) == 6, "2 / 4 / 6 shares at 60 / 120 / 180");
    CHECK(CoCarryShares(31) == 1 && CoCarryShares(45) == 2 && CoCarryShares(144) == 5 && CoCarryShares(1000) == 33, "rounded");
    v[0] = 3.0f, v[1] = 0.0f, v[2] = -4.0f;  // length 5
    CHECK(!CoCarryTake(&c, v, 30, 0x20005, &task, CO_EILEEN, 2), "30: the stock call");
    CHECK(CoCarryTake(&c, v, 180, 0x20005, &task, CO_EILEEN, 2) && c.left == 6 && c.v[0] == 3.0f && c.v[2] == -4.0f,
          "180: taken whole (5 < 25)");
    sum[0] = sum[1] = sum[2] = 0.0f;
    for (k = 0; (r = CoCarryNext(&c, out, 180, 0x20005, 1, &task, 2)) > 0; ++k)
        for (i = 0; i < 3; ++i) sum[i] += out[i];
    CHECK(k == 6 && r == 0 && fabsf(sum[0] - 3.0f) < 1e-5f && fabsf(sum[2] + 4.0f) < 1e-5f && c.left == 0,
          "180: six shares of 1/6 add up to the push (%d, %g %g)", k, sum[0], sum[2]);
    CHECK(CO_PUSH30 / 6.0f <= g_clamp30 * 30.0f / 180.0f && CO_PUSH30 / 2.0f <= g_clamp30 * 30.0f / 60.0f,
          "a share (at most 25 / n) always fits the builder's clamp 25 x 30 / N");
    v[0] = 0.0f, v[1] = 0.0f, v[2] = 50.0f;
    CoCarryTake(&c, v, 60, 0x20005, &task, CO_EILEEN, 2);
    CHECK(c.v[2] == 25.0f && c.left == 2, "a push over 25 is clamped to 25 (the 30 Hz clamp) (%g)", c.v[2]);
    CHECK(CoCarryNext(&c, out, 60, 0x20005, 1, &task, 2) == 1 && out[2] == 12.5f, "60: a share 12.5 = the builder's clamp 25 x 30 / 60");
    CHECK(CoCarryNext(&c, out, 120, 0x20005, 1, &task, 2) == -1 && c.left == 0, "a rate switch drops it");
    CoCarryTake(&c, v, 60, 0x20005, &task, CO_EILEEN, 2);
    CHECK(CoCarryNext(&c, out, 60, 0x20006, 1, &task, 2) == -1 && c.left == 0, "a room change drops it");
    CoCarryTake(&c, v, 60, 0x20005, &task, CO_EILEEN, 2);
    CHECK(CoCarryNext(&c, out, 60, 0x20005, 0, &task, 2) == -1 && c.left == 0, "a menu / cut-scene / front end drops it");
    CoCarryTake(&c, v, 120, 0x20005, &task, CO_EILEEN, 2);
    CHECK(!CoCarryGateExit(&c, &other, 0) && c.left == 4, "another companion's tick without a push keeps it");
    CHECK(!CoCarryGateExit(&c, &task, 1) && c.left == 4, "her tick with a push keeps it (the new one)");
    CHECK(CoCarryGateExit(&c, &task, 0) && c.left == 0, "her next 30 Hz tick without contact drops it (as at 30)");
    CHECK(CoCarryNext(&c, out, 120, 0x20005, 1, &task, 2) == 0, "nothing left: nothing fed");
    {
        volatile float z = 0.0f;
        v[0] = z / z, v[1] = 0.0f, v[2] = 0.0f;
    }
    CHECK(!CoCarryTake(&c, v, 60, 0x20005, &task, CO_EILEEN, 2) && c.left == 0, "a push that is no number: the stock call");
}

// ---------------------------------------------------------------- 4b. v3.66 FIX1 CO366-001: the carry dies with her task
static void TestCarryLife(void)
{
    static const int kN[] = { 60, 120, 180 };
    static Slot eileen, cynthia;
    Slot *ptr[2];
    CoCarry c;
    float v[3] = { 0.0f, 0.0f, 20.0f }, out[3], sum;
    const int hp = 0x42C80000;  // 100.0f
    const float neg = -1.0f;
    int negBits, g, k, n, r, who, fed;
    memcpy(&negBits, &neg, 4);
    memset(&c, 0, sizeof c);

    // CoCarryLife: every edge alone stops it
    CHECK(CoCarryLife(1, 0, 0, 0, hp, 0, 0, 0), "gameplay, no movie, no load, nothing pending, HP 100, no door / fade / "
          "script hold: a carry lives");
    CHECK(!CoCarryLife(0, 0, 0, 0, hp, 0, 0, 0), "a menu / cut-scene phase / front end (not mode 6 phase 0)");
    CHECK(!CoCarryLife(1, 1, 0, 0, hp, 0, 0, 0), "a movie ([0xECB1B4])");
    CHECK(!CoCarryLife(1, 0, 1, 0, hp, 0, 0, 0), "a save load or Quick Load running ([0xFD5A74])");
    CHECK(!CoCarryLife(1, 0, 0, 1, hp, 0, 0, 0), "a stage / room change pending ([0xFD5AA0] / [0xFD5AA4])");
    CHECK(!CoCarryLife(1, 0, 0, 0, hp, 1, 0, 0), "audit R11: a door start (gGame.exit [0xFD5C3C])");
    CHECK(!CoCarryLife(1, 0, 0, 0, hp, 0, 1, 0), "audit R11: a screen fade ([0x137F98C] / [0x137F990]: a door's / scene's start)");
    CHECK(!CoCarryLife(1, 0, 0, 0, hp, 0, 0, 1), "audit R11: a script holds the player ([0x10A1E98]: a scripted move / warp)");
    CHECK(!CoCarryLife(1, 0, 0, 0, 0, 0, 0, 0) && !CoCarryLife(1, 0, 0, 0, (int)0x80000000, 0, 0, 0) &&
          !CoCarryLife(1, 0, 0, 0, negBits, 0, 0, 0),
          "the player dead: HP 0, -0, below 0");

    // CoTaskActive: the pointer's task while it runs her update, not skipped
    SlotSet(&eileen, kCoFnE[0], 0, 2);
    CHECK(CoTaskActive(eileen.b, 1, CO_EILEEN, &g) == eileen.b && g == 2, "Eileen's task in group 2: active");
    for (k = 0; k < CO_NFN_E; ++k) {
        SlotSet(&eileen, kCoFnE[k], 0, 2);
        CHECK(CoTaskActive(eileen.b, 1, CO_EILEEN, &g) == eileen.b && !CoTaskActive(eileen.b, 1, CO_CYNTHIA, &g),
              "%08lX is Eileen's update, not Cynthia's", kCoFnE[k]);
    }
    for (k = 0; k < CO_NFN_C; ++k) {
        SlotSet(&cynthia, kCoFnC[k], 0, 2);
        CHECK(CoTaskActive(cynthia.b, 1, CO_CYNTHIA, &g) == cynthia.b && !CoTaskActive(cynthia.b, 1, CO_EILEEN, &g),
              "%08lX is Cynthia's update, not Eileen's", kCoFnC[k]);
    }
    SlotSet(&eileen, 0, 0, 0);
    CHECK(!CoTaskActive(eileen.b, 1, CO_EILEEN, &g) && g == -1, "a freed slot (SystemTaskFree zeroes it): none");
    SlotSet(&eileen, 0x487650, 0, 2);
    CHECK(!CoTaskActive(eileen.b, 1, CO_EILEEN, &g), "the slot reused by a monster: none");
    SlotSet(&eileen, kCoFnE[0], 1, 2);
    CHECK(!CoTaskActive(eileen.b, 1, CO_EILEEN, &g), "skipped by the task loop (flags bit 0): none");
    SlotSet(&eileen, kCoFnE[0], 0, 2);
    CHECK(!CoTaskActive(eileen.b, 0, CO_EILEEN, &g) && !CoTaskActive(NULL, 1, CO_EILEEN, &g) && !CoTaskActive(eileen.b, 1, -1, &g),
          "not a pool slot, a NULL pointer, no companion: none");

    // the take: only the task a pointer names, in a frame a carry lives in
    ptr[CO_EILEEN] = &eileen, ptr[CO_CYNTHIA] = NULL;
    who = PushWho(ptr, eileen.b, 1, &g);
    CHECK(who == CO_EILEEN && g == 2 && CoCarryTake(&c, v, 120, 0x20005, eileen.b, who, g) && c.who == CO_EILEEN && c.group == 2,
          "Eileen's own push: carried as hers, group 2");
    who = PushWho(ptr, cynthia.b, 1, &g);
    CHECK(who == -1 && !CoCarryTake(&c, v, 120, 0x20005, cynthia.b, who, g) && c.task == eileen.b,
          "a companion task no pointer names: the stock call, the carry untouched");
    who = PushWho(ptr, eileen.b, 0, &g);
    CHECK(who == -1 && !CoCarryTake(&c, v, 120, 0x20005, eileen.b, who, g), "a frame a carry does not live in: the stock call");
    CHECK(!CoCarryTake(&c, v, 120, 0x20005, NULL, CO_EILEEN, 2), "no task: the stock call");

    // each edge in the middle of a carry, at each rate: the shares before it are fed, none after
    for (n = 0; n < 3; ++n) {
        const int N = kN[n], shares = CoCarryShares(N);
        int edge;
        for (edge = 0; edge < 12; ++edge) {
            static const char *const kWhat[12] = { "her task freed (death / despawn: SystemTaskFree)", "gEileenTask cleared (her destroy)",
                                                  "the slot re-made as Cynthia's (Eileen <-> Cynthia)", "gEileenTask names a new task",
                                                  "parked (group 2 -> 0x20, 0x44A0F0)", "skipped by the task loop", "a save load / Quick Load",
                                                  "a cut-scene / movie", "the player died", "a door start (R11)",
                                                  "a screen fade (R11)", "a script holds the player (R11)" };
            Slot other;
            int life = 1;
            ptr[CO_EILEEN] = &eileen, ptr[CO_CYNTHIA] = NULL;
            SlotSet(&eileen, kCoFnE[0], 0, 2);
            who = PushWho(ptr, eileen.b, 1, &g);
            CoCarryTake(&c, v, N, 0x20005, eileen.b, who, g);
            sum = 0.0f;
            fed = 0;
            if ((r = FrameNext(&c, out, N, 0x20005, 1, ptr)) > 0) sum += out[2], ++fed;  // one share before the edge
            switch (edge) {
            case 0: SlotSet(&eileen, 0, 0, 0); break;
            case 1: ptr[CO_EILEEN] = NULL; break;
            case 2: SlotSet(&eileen, kCoFnC[0], 0, 2); ptr[CO_CYNTHIA] = &eileen; break;  // gEileenTask left on the slot
            case 3: SlotSet(&other, kCoFnE[0], 0, 2); ptr[CO_EILEEN] = &other; break;
            case 4: SlotSet(&eileen, kCoFnE[0], 0, 0x20); break;
            case 5: SlotSet(&eileen, kCoFnE[0], 1, 2); break;
            case 6: life = CoCarryLife(1, 0, 1, 0, hp, 0, 0, 0); break;
            case 7: life = CoCarryLife(1, 1, 0, 0, hp, 0, 0, 0); break;
            case 8: life = CoCarryLife(1, 0, 0, 0, 0, 0, 0, 0); break;
            case 9: life = CoCarryLife(1, 0, 0, 0, hp, 1, 0, 0); break;
            case 10: life = CoCarryLife(1, 0, 0, 0, hp, 0, 1, 0); break;
            default: life = CoCarryLife(1, 0, 0, 0, hp, 0, 0, 1); break;
            }
            r = FrameNext(&c, out, N, 0x20005, life, ptr);
            CHECK(r == -1 && c.left == 0 && fed == 1 && fabsf(sum - 20.0f / (float)shares) < 1e-5f, "%d, %s: dropped at the next frame end "
                  "(1 of %d shares fed: %g)", N, kWhat[edge], shares, sum);
            CHECK(FrameNext(&c, out, N, 0x20005, 1, ptr) == 0, "%d, %s: nothing fed after", N, kWhat[edge]);
        }
    }
    // no edge: the carry is fed whole (the checks never stop a live one)
    ptr[CO_EILEEN] = &eileen, ptr[CO_CYNTHIA] = NULL;
    SlotSet(&eileen, kCoFnE[1], 0, 2);  // the final boss walk is hers too
    who = PushWho(ptr, eileen.b, 1, &g);
    CoCarryTake(&c, v, 180, 0x20005, eileen.b, who, g);
    for (sum = 0.0f, fed = 0; (r = FrameNext(&c, out, 180, 0x20005, 1, ptr)) > 0; ++fed) sum += out[2];
    CHECK(fed == 6 && r == 0 && fabsf(sum - 20.0f) < 1e-4f, "180, nothing happens: all 6 shares fed (%d, %g)", fed, sum);
    ptr[CO_EILEEN] = NULL, ptr[CO_CYNTHIA] = &cynthia;
    SlotSet(&cynthia, kCoFnC[1], 0, 2);  // Cynthia's scripted variant
    who = PushWho(ptr, cynthia.b, 1, &g);
    CoCarryTake(&c, v, 120, 0x20005, cynthia.b, who, g);
    for (sum = 0.0f, fed = 0; (r = FrameNext(&c, out, 120, 0x20005, 1, ptr)) > 0; ++fed) sum += out[2];
    CHECK(who == CO_CYNTHIA && fed == 4 && fabsf(sum - 20.0f) < 1e-4f, "120, Cynthia: all 4 shares fed (%d, %g)", fed, sum);
    // 30 fps and CompanionGate=0 never take one, so nothing is fed and out is never written (the stock result)
    out[0] = out[1] = out[2] = 7.0f;
    memset(&c, 0, sizeof c);
    CHECK(!CoCarryTake(&c, v, 30, 0x20005, eileen.b, CO_EILEEN, 2) && FrameNext(&c, out, 30, 0x20005, 1, ptr) == 0 &&
          out[0] == 7.0f && out[2] == 7.0f, "30: no carry, nothing fed, nothing written");
}

// ---------------------------------------------------------------- 5. can push (shove_sim.py's model)
// Her travel until she stops (shove) or in the first 1 s (gentle; DESIGN section 6); fixed = the dll's cave at g_cs =
// 30 / N, else the stock `fadd`. Shared with the dll: the ramp step itself (CO_RAMP_CAVE's text, section 3) and the
// numbers (section 1 reads start speed, delta, cap / floor and decrement from the exe).
// MODEL (game behaviour, not shared code, kept as shove_sim.py has it): the order per tick (ramp, cap or floor at 0,
// then the shove's delta minus its decrement row c x 30 / N, Refined's table rows), her walk integrator moving
// speed x 30 / N a tick (0x441AE0 with Refined's H1 hooks), and g_cs = 30 / N (sh4windowmod.c's FrameMode 0 scale).
static float Slide(int N, const SlideCase *k, int fixed)
{
    const float s = 30.0f / (float)N, cs = k->c * s;
    unsigned char work[0x200];
    float speed = k->v0, delta = k->d0, dist = 0.0f;
    int t = 0;
    memset(work, 0, sizeof work);
    g_cs = fixed ? s : 1.0f;
    for (;;) {
        memcpy(work + 0x194, &delta, 4);  // [esi+194h]: speed_delta, as the ramp sites read it
        speed = fixed ? RunCave(work, speed, 1) : RunStock(work, speed, 1);
        if (k->cap > 0.0f) {
            if (speed > k->cap) speed = k->cap;
        } else {
            if (speed < 0.0f) speed = 0.0f;
            delta -= cs;
        }
        dist += speed * s;
        ++t;
        if (k->cap > 0.0f) {
            if (t >= N) break;  // the first second
        } else if (speed <= 0.0f) {
            break;
        }
        if (t > 100000) break;
    }
    g_cs = 1.0f;
    return dist;
}
static void TestCanPush(void)
{
    static const int kN[] = { 30, 60, 120, 180 };
    int i, k;
    for (k = 0; k < 4; ++k) {
        const int N = kN[k];
        // MODEL: Henry's measured speeds (KB section 63), u per tick; the threshold is the dll's CoShoveThr
        const float run = 663.0f / (float)N, walk = 175.5f / (float)N;
        CHECK(run > CoShoveThr(N) && walk < CoShoveThr(N), "%d: a run shoves her (%.2f > %.2f), a walk does not (%.2f)", N, run,
              CoShoveThr(N), walk);
    }
    CHECK(!(663.0f / 60.0f > CO_THR30), "stock 60: a run (11.05 u a tick) never shoves her (the bug)");
    for (i = 0; i < 4; ++i) {
        const SlideCase *const sc = &g_slide[i];
        const float d30 = Slide(30, sc, 1);
        CHECK(Slide(30, sc, 0) == d30, "%s: 30 is the stock slide", sc->what);
        for (k = 1; k < 4; ++k) {
            const float f = Slide(kN[k], sc, 1);
            const float now = Slide(kN[k], sc, 0);
            CHECK(fabsf(f - d30) <= sc->tol * d30, "%s at %d: %.1f u, 30's %.1f (within %.0f %%)", sc->what, kN[k], f, d30,
                  sc->tol * 100.0f);
            if (sc->cap == 0.0f)
                CHECK(fabsf(now - d30) > 0.25f * d30, "%s at %d, stock add: %.1f u, far from 30's %.1f (the bug)", sc->what, kN[k],
                      now, d30);
        }
    }
}

// ---------------------------------------------------------------- 6. blocked (block_sim.py's model, the carry from the header)
// 1-D, d = the centre distance, her back to a wall (she cannot move).
// Shared with the dll: the carry (CoTaskActive -> CoCarryTake at her push, CoCarryGateExit after her update, CoTaskActive
// -> CoCarryNext at each frame end, exactly as collision.inc's CoPushCarryC / CoGateExit / CoFrameEnd call them, on a task
// slot of the real layout), CoCarryShares, CO_PUSH30; from the exe (section 1): the push-apart's 0.9 x (80 - d) and the
// builder's clamp 25.
// MODEL (game behaviour, not shared code): contact when d_seen < 44 (her and the player's shapes overlap; d_seen = d L
// ticks ago); her ticks: every tick at gate 0, else the 30 Hz rhythm of sh4windowmod.c's GateAdvance (acc += 30, a tick
// when acc >= N); the builder clamping the push to 25 x 30 / N per tick (Refined's row 0x52F387).
enum { G0, G1_STOCK, G1_CARRY };
static float Block(int N, float v30, int gate, int L, float *dEnd)
{
    const float s = 30.0f / (float)N, step = v30 * s, clamp = g_clamp30 * s;
    float d = 120.0f, hist[2048], dmin = d;
    int acc = 0, k, nt = 3 * N;
    static Slot her;
    Slot *ptr[2];
    CoCarry c;
    memset(&c, 0, sizeof c);
    SlotSet(&her, kCoFnE[0], 0, 2);
    ptr[CO_EILEEN] = &her, ptr[CO_CYNTHIA] = NULL;
    for (k = 0; k <= L; ++k) hist[k] = d;
    for (k = 0; k < nt; ++k) {
        const int h = k + L;  // hist[h] = d now, hist[h - L] = d L ticks ago
        int gtick = 1;
        float push = 0.0f, share[3];
        if (gate != G0) {
            acc += 30;
            gtick = acc >= N;
            if (gtick) acc -= N;
        }
        if (gtick) {
            const float ds = hist[h - L];
            const float p = ds < 44.0f ? g_pushK * (g_pushReach - ds) : 0.0f;
            int pushed = 0;
            if (p > 0.0f) {
                float v[3];
                int g;
                const int who = PushWho(ptr, her.b, 1, &g);
                v[0] = p, v[1] = 0.0f, v[2] = 0.0f;
                if (gate == G1_CARRY && CoCarryTake(&c, v, N, 1, her.b, who, g))
                    pushed = 1;
                else
                    push += p;
            }
            if (gate == G1_CARRY) CoCarryGateExit(&c, her.b, pushed);
        }
        if (gate == G1_CARRY && FrameNext(&c, share, N, 1, 1, ptr) > 0) push += share[0];
        if (push > clamp) push = clamp;
        d = d - step + push;
        hist[h + 1] = d;
        if (d < dmin) dmin = d;
    }
    *dEnd = d;
    return dmin;
}
static void TestBlocked(void)
{
    static const int kN[] = { 30, 60, 120, 180 };
    static const struct { const char *what; float v30; } kG[] = { { "walk", 175.5f / 30.0f }, { "run", 663.0f / 30.0f } };
    int g, L, k, gate;
    float e, e30;
    for (g = 0; g < 2; ++g)
        for (L = 1; L <= 2; ++L) {
            const float m30 = Block(30, kG[g].v30, G0, L, &e30);
            char line[256];
            int at = sprintf(line, "  %-4s L=%d: 30 %.0f", kG[g].what, L, m30);
            CHECK(Block(30, kG[g].v30, G1_CARRY, L, &e) == m30 && Block(30, kG[g].v30, G1_STOCK, L, &e) == m30,
                  "%s L=%d: at 30 every gate setting is the stock result", kG[g].what, L);
            for (k = 1; k < 4; ++k)
                for (gate = G0; gate <= G1_CARRY; gate += 2) {
                    const float m = Block(kN[k], kG[g].v30, gate, L, &e);
                    at += sprintf(line + at, " | %d %s %.0f", kN[k], gate == G0 ? "g0" : "g1+carry", m);
                    CHECK(m >= m30 - 2.0f && e >= m30 - 2.0f, "%s L=%d at %d %s: nearest %.1f (end %.1f), 30's %.1f: blocked",
                          kG[g].what, L, kN[k], gate == G0 ? "gate 0" : "gate 1 + carry", m, e, m30);
                }
            printf("%s\n", line);
        }
    {
        const float m30 = Block(30, kG[1].v30, G0, 1, &e30), m = Block(60, kG[1].v30, G1_STOCK, 1, &e);
        CHECK(m < m30 - 100.0f && e < -100.0f, "stock gate 1 at 60, run: through her (nearest %.0f, end %.0f; the bug)", m, e);
    }
    {
        const float m30 = Block(30, kG[0].v30, G0, 1, &e30), m = Block(180, kG[0].v30, G1_STOCK, 1, &e);
        CHECK(m < m30 - 2.0f, "stock gate 1 at 180, walk: deeper than 30 (nearest %.0f vs %.0f; the bug)", m, m30);
    }
}

int main(int argc, char **argv)
{
    TestExe(argc > 1 ? argv[1] : "sh4.exe");
    TestThreshold();
    TestCave();
    TestCarry();
    TestCarryLife();
    TestCanPush();
    TestBlocked();
    printf("collision_sim_test: %d checks, %d failures\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
