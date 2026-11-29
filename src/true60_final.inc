// ================================================================ v3.56 FR356: the final room's per-tick leftovers
// USER_FEEDBACK_v355 issue 7: "In the final boss room ... the strange metal contraption used to defeat Eileen in the blood
// pool spins faster the higher our frame rate setting is. Super fast at 180fps." Stage 9 room 2's room script (0x655420
// object list, the kind-3 object at the room's origin: init 0x4E4B10, update 0x4E4C50, model 0xF005F18F) turns five bones
// of the contraption every tick: bone 0 by -dt (0x55AE60: rate-correct, 1 rad a second at every rate), bones 2 / 4 / 6 / 8
// by angle += 0.0785 x sin(phase), the phase itself advancing by dt (rate-correct) but the 0.0785 added per TICK
// (`fmul qword ptr [5BD3B8h]` at 0x4E4CCE): the parts' swing is N / 30 times as wide in the same time, 6x at 180. The v3.0
// research row (research\framerate\v5\true60_companions.json, 0x4E4CCE, kind float_scale, operand ptr_f64) was never
// installed: tools\gen_true60.py turns only f32 / i8 / i16 / i32 / ptr_f32 rows into table rows and listed this double as
// "by hand". Here: its disp32 points at a double of this dll, 0.0785 x 30 / N (the stock double at 30).
// The same room's audit (BUILD_NOTES: the Walter final form 0x4A4E20.., the Conjoined Bodies 0x4A93E0.., the spears
// 0x541FB0.., the ambient motes 0x4378C0, the rings 0x431220, Eileen's walk 0x44B110 (table rows 0x44B214 / 0x44B292)):
// one more per-tick step, Henry's step onto a spear spot (0x5424F0, mode 1 of the spear handler: draw_pos += (spot - pos)
// x 0.2 a tick, x at 0x542529 and z at 0x54253F through the shared float 0x5B7460, read by 103 functions: never changed in place): 1 - 0.8^(30 / N).
// Like the table's RT_PTR rows: installed once with the tail (TailInstall, FrameMode 0, every site byte-checked, all or
// none, a failed write puts the written ones back), the values set at every rate switch (TailApply) and around a gated
// entity update (TailWrite(-1) = the stock values). Listed in SH4WM_Patches by Poke.
#include "t60final_sim.h"  // T60F_SCALE / T60F_APPROACH, T60fValue (test\fr356_test.c)
static const struct { DWORD va; BYTE orig[6]; int dbl, kind; const char *what; } kT60Final[] = {
    { 0x4E4CCE, { 0xDC, 0x0D, 0xB8, 0xD3, 0x5B, 0x00 }, 1, T60F_SCALE, "the final room's contraption: its parts' swing step a tick (0.0785)" },
    { 0x542529, { 0xD8, 0x0D, 0x60, 0x74, 0x5B, 0x00 }, 0, T60F_APPROACH, "the final room's spear spot: Henry's step onto it, x (0.2 of the way a tick)" },
    { 0x54253F, { 0xD8, 0x0D, 0x60, 0x74, 0x5B, 0x00 }, 0, T60F_APPROACH, "the final room's spear spot: Henry's step onto it, z (0.2 of the way a tick)" },
};
#define NT60F ((int)(sizeof kT60Final / sizeof kT60Final[0]))
static double g_t60fD[NT60F], g_t60fD30[NT60F];  // the double the instruction reads now, the stock one (dbl rows)
static float g_t60fF[NT60F], g_t60fF30[NT60F];   // the same for float rows
static double g_t60fV[3][NT60F];                 // the values at 60 / 120 / 180 (made once at install)
static int g_t60fIn;

// ---------------------------------------------------------------- v3.61 FR361: the player's height on stairs
// USER_FEEDBACK_v360 Issue 2: "When player character runs up the stairs, their animation and model glitches at 60fps and
// up. Makes player go side the stairs a bit. This seems to only happen to Henry" (vanilla Henry, Playable Eileen Off,
// stage 5 room 6, 18:05 - 18:07 in the 1804 log). The player's drawn height (the model's y at 0x5352A3) gets an offset
// from PlayerHeightOffsetSmoothTick 0x530C60: off = 0.9 x off + 0.1 x v a tick, v = the sum of this tick's impulses
// (clamped to +-40, cleared each tick): the lower foot's drop below the floor from PlayerStepImpulseUpdate 0x531BF0 (walk,
// stance, aim) and the slope tilt 0x53BA70 (knock-downs). v is a LEVEL handed in again every tick (an approach target),
// not a per-tick delta: the v2 research row (fps_tail.md: "Keep the 0.1 impulse gain") converted only the 0.9 (table row
// 0x530CA2: 0.9^s) and kept the 0.1, so the offset settled at 0.1 / (1 - 0.9^s) x v: 1.95 x at 60, 3.85 x at 120, 5.74 x at
// 180 (up to 230 u instead of 40 at 180): the body sank into the steps, popped at every tread and the leg IK bent to reach.
// Here the gain's operand (0x530CAA `fmul dword ptr [5B7DC8h]`, 0.1 shared by 119 instructions: never changed in place)
// points at a float of this dll, 1 - 0.9^s, so 0.9^s + gain = 1 at every rate: the stock 30 Hz response per second.
// Installed with the final-room sites (same rules: byte-checked, all or none, set at every rate switch); its own line.
static const struct { DWORD va; BYTE orig[6]; const char *what; } kT60Stairs[] = {
    { 0x530CAA, { 0xD8, 0x0D, 0xC8, 0x7D, 0x5B, 0x00 }, "the player's drawn-height smoother on stairs: its gain (0.1 of the way a tick)" },
};
#define NT60S ((int)(sizeof kT60Stairs / sizeof kT60Stairs[0]))
static float g_t60sF[NT60S], g_t60sF30[NT60S];
static double g_t60sV[3][NT60S];
static int g_t60sIn;
static struct { DWORD key; float most; unsigned over; } g_t60sRoom = { 0xFFFFFFFFu, 0.0f, 0 };  // the stairs line's room figures
static volatile LONG g_t60sLogQ, g_t60sAnomQ;
static void T60StairsRate(int ri)
{
    int i;
    if (!g_t60sIn) return;
    for (i = 0; i < NT60S; ++i) g_t60sF[i] = ri < 0 || ri > 2 ? g_t60sF30[i] : (float)g_t60sV[ri][i];
}
static void T60StairsInstall(void)
{
    int i, r, keep = -1;
    if (!GetPrivateProfileIntA("Window", "StairsHeightRate", 1, g_iniPath)) {  // hidden switch (1; 0 = v3.60: 0.1 kept)
        Log("true 60: the stairs site is off (hidden [Window] StairsHeightRate=0): the height offset stays %.1f x at 180", 5.74);
        return;
    }
    for (i = 0; i < NTAIL; ++i)  // the gain goes with the table's 0.9^s row (0x530CA2): alone it would weaken the offset
        if (kTail[i].va == 0x530CA2) keep = i;
    if (keep < 0 || !g_tailOk[keep]) {
        Log("true 60: the stairs site waits for the table's 00530CA2 row, which is not in: both stay at their 30 Hz values");
        return;
    }
    for (i = 0; i < NT60S; ++i)
        if (memcmp((const void *)(ULONG_PTR)kT60Stairs[i].va, kT60Stairs[i].orig, 6)) {
            Log("true 60: %08lX (%s) is not stock: the stairs site is not used (the height offset stays %.1f x at 180)",
                kT60Stairs[i].va, kT60Stairs[i].what, 5.74);
            return;
        }
    for (i = 0; i < NT60S; ++i) {
        const DWORD from = *(const DWORD *)(ULONG_PTR)(kT60Stairs[i].va + 2);
        g_t60sF30[i] = g_t60sF[i] = *(const float *)(ULONG_PTR)from;
        for (r = 0; r < 3; ++r) g_t60sV[r][i] = T60fValue((double)g_t60sF30[i], T60F_APPROACH, r);
    }
    for (i = 0; i < NT60S; ++i) {
        const DWORD to = (DWORD)(ULONG_PTR)&g_t60sF[i];
        if (!Poke(kT60Stairs[i].va + 2, &to, 4)) {
            int j;
            for (j = 0; j < i; ++j) Poke(kT60Stairs[j].va + 2, kT60Stairs[j].orig + 2, 4);
            Log("true 60: %08lX could not be written: the stairs site is put back (the height offset stays %.1f x at 180)",
                kT60Stairs[i].va, 5.74);
            return;
        }
    }
    g_t60sIn = 1;
    Log("true 60: %d/%d stairs site follows the rate (the player's drawn-height smoother 0x530C60: its gain %.2f a tick at 30, "
        "%.4f / %.4f / %.4f at 60 / 120 / 180 with the table's 0.9^s, the stock 30 Hz response; v3.61 FR361)", NT60S, NT60S,
        g_t60sF30[0], g_t60sV[0][0], g_t60sV[1][0], g_t60sV[2][0]);
}
// v3.61 FR361: the frame end (ratephase.inc CrFrameEnd): the deepest drawn-height offset in each room's play (the
// game's offset 0x10A1B04, negative = down); a room line when it dipped over 4 u. Stock: at most 40 at every rate.
static void T60StairsFrameEnd(void)
{
    const DWORD key = *(volatile DWORD *)0xFD5A90 << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF);
    float off;
    if (*(volatile int *)0x1236D4C != 6) return;  // the game only
    if (key != g_t60sRoom.key) {
        if (g_t60sRoom.key != 0xFFFFFFFFu && g_t60sRoom.most > 4.0f && LogQuota(&g_t60sLogQ, 200))
            LogV("frame rate: stairs: stage %X room %02X: the player's drawn height dipped at most %.0f u (%u frame(s) over 8 u) at %d "
                 "(the game's limit 40 at every rate; v3.61 FR361: the smoother's gain %s)", g_t60sRoom.key >> 16, g_t60sRoom.key & 0xFFFF,
                 g_t60sRoom.most, g_t60sRoom.over, *(volatile int *)0x5D5248, g_t60sIn ? "follows the rate" : "NOT in");
        g_t60sRoom.key = key;
        g_t60sRoom.most = 0.0f;
        g_t60sRoom.over = 0;
    }
    if (*(volatile int *)0xFD5C20 != 0) return;  // play frames only (no cut-scene, no overlay)
    off = fabsf(*(volatile float *)0x10A1B04);  // the size of the offset (the feet's drops are negative, y is down)
    if (!(off < 1e6f)) return;
    if (off > g_t60sRoom.most) g_t60sRoom.most = off;
    if (off > 8.0f) ++g_t60sRoom.over;
    if (off > 41.0f && g_t60sIn && LogQuota(&g_t60sAnomQ, 3))
        LogAnomaly("frame", "the player's drawn height offset is %.0f u at %d (stage %X room %X): past the game's own limit 40",
                   off, *(volatile int *)0x5D5248, key >> 16, key & 0xFFFF);
}

// ri = RateIndex (0 / 1 / 2 = 60 / 120 / 180; -1 = 30 or a rate not in the tables: the stock values). Plain stores: it also
// runs around every gated entity update (TailWrite).
static void T60FinalRate(int ri)
{
    int i;
    T60StairsRate(ri);  // v3.61 FR361: the stairs site (its own install state)
    if (!g_t60fIn) return;
    for (i = 0; i < NT60F; ++i) {
        if (kT60Final[i].dbl) g_t60fD[i] = ri < 0 || ri > 2 ? g_t60fD30[i] : g_t60fV[ri][i];  // at 30 the stock bits themselves
        else g_t60fF[i] = ri < 0 || ri > 2 ? g_t60fF30[i] : (float)g_t60fV[ri][i];
    }
}

static void T60FinalInstall(void)
{
    int i, bad = 0;
    T60StairsInstall();  // v3.61 FR361: the stairs site (all or none on its own; the final-room sites below as before)
    for (i = 0; i < NT60F; ++i)
        if (memcmp((const void *)(ULONG_PTR)kT60Final[i].va, kT60Final[i].orig, 6)) {
            ++bad;
            Log("true 60: %08lX (%s) is not stock: none of the %d final-room sites is used", kT60Final[i].va, kT60Final[i].what, NT60F);
        }
    if (bad) return;
    for (i = 0; i < NT60F; ++i) {  // the stock constants, read through the instructions' own operands
        const DWORD from = *(const DWORD *)(ULONG_PTR)(kT60Final[i].va + 2);
        int r;
        if (kT60Final[i].dbl) g_t60fD30[i] = g_t60fD[i] = *(const double *)(ULONG_PTR)from;
        else g_t60fF30[i] = g_t60fF[i] = *(const float *)(ULONG_PTR)from;
        for (r = 0; r < 3; ++r)
            g_t60fV[r][i] = T60fValue(kT60Final[i].dbl ? g_t60fD30[i] : (double)g_t60fF30[i], kT60Final[i].kind, r);
    }
    for (i = 0; i < NT60F; ++i) {
        const DWORD to = kT60Final[i].dbl ? (DWORD)(ULONG_PTR)&g_t60fD[i] : (DWORD)(ULONG_PTR)&g_t60fF[i];
        if (!Poke(kT60Final[i].va + 2, &to, 4)) {
            int j;
            for (j = 0; j < i; ++j) Poke(kT60Final[j].va + 2, kT60Final[j].orig + 2, 4);
            Log("true 60: %08lX could not be written: the final-room sites are put back (stock 30 Hz steps)", kT60Final[i].va);
            return;
        }
    }
    g_t60fIn = 1;
    Log("true 60: %d/%d final-room sites follow the rate (stage 9 room 2: the contraption's swing %.4f a tick at 30, the spear "
        "spot's step %.2f)", NT60F, NT60F, g_t60fD30[0], g_t60fF30[1]);
}
