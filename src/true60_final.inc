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
#include "stairsrun_sim.h"  // v3.62 FR362: StrRunK / StrFollowTick (the cave hkStrRunK is StrRunK in x87; test\fr362_test.c)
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
static void T60StrRunFrame(void);  // v3.62 FR362 (below)
static int g_strRunIn;
static struct { float lag; unsigned snaps, over; float lastGap; } g_strRoom;  // v3.62 FR362: the room line's trailing figures
// v3.61 FR361: the frame end (ratephase.inc CrFrameEnd): the deepest drawn-height offset in each room's play (the
// game's offset 0x10A1B04, negative = down); a room line when it dipped over 4 u. Stock: at most 40 at every rate.
// v3.62 FR362: + how far the drawn height trailed the collision height (and its snaps); a line also when it trailed over 24 u.
static void T60StairsFrameEnd(void)
{
    const DWORD key = *(volatile DWORD *)0xFD5A90 << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF);
    float off;
    if (*(volatile int *)0x1236D4C != 6) return;  // the game only
    if (key != g_t60sRoom.key) {
        if (g_t60sRoom.key != 0xFFFFFFFFu && (g_t60sRoom.most > 4.0f || g_strRoom.lag > 24.0f || g_strRoom.snaps) &&
            LogQuota(&g_t60sLogQ, 200))
            LogV("frame rate: stairs: stage %X room %02X: the player's drawn height dipped at most %.0f u (%u frame(s) over 8 u) at %d "
                 "(the game's limit 40 at every rate; v3.61 FR361: the smoother's gain %s); v3.62: it trailed the steps by at most "
                 "%.0f u (%u frame(s) over 24 u), %u snap(s) (its follow while running %s)", g_t60sRoom.key >> 16, g_t60sRoom.key & 0xFFFF,
                 g_t60sRoom.most, g_t60sRoom.over, *(volatile int *)0x5D5248, g_t60sIn ? "follows the rate" : "NOT in",
                 g_strRoom.lag, g_strRoom.over, g_strRoom.snaps, g_strRunIn ? "follows the rate" : "NOT in");  // v3.62 FR362
        g_t60sRoom.key = key;
        g_t60sRoom.most = 0.0f;
        g_t60sRoom.over = 0;
        memset(&g_strRoom, 0, sizeof g_strRoom);  // v3.62 FR362
        return;  // v3.62 FR362: the room change's frame is not measured (the player is placed anew)
    }
    if (*(volatile int *)0xFD5C20 != 0) {  // play frames only (no cut-scene, no overlay)
        g_strRoom.lastGap = 0.0f;  // v3.62 FR362: no snap counted across a scene or an overlay
        return;
    }
    T60StrRunFrame();  // v3.62 FR362
    off = fabsf(*(volatile float *)0x10A1B04);  // the size of the offset (the feet's drops are negative, y is down)
    if (!(off < 1e6f)) return;
    if (off > g_t60sRoom.most) g_t60sRoom.most = off;
    if (off > 8.0f) ++g_t60sRoom.over;
    if (off > 41.0f && g_t60sIn && LogQuota(&g_t60sAnomQ, 3))
        LogAnomaly("frame", "the player's drawn height offset is %.0f u at %d (stage %X room %X): past the game's own limit 40",
                   off, *(volatile int *)0x5D5248, key >> 16, key & 0xFFFF);
}

// ---------------------------------------------------------------- v3.62 FR362: the drawn height's follow speed while running
// USER_FEEDBACK_v361 QA 10: "Henry jitters up when running down the stairs, and then jitters down to pop up through the
// stairs on the way back up" at 120 / 180 (60 passes; 21:44 in the 2026-11-28 log, where the 0x530C60 offset never passed
// 4 u: LOGCHECK_v361 2.4). The cause: PlayerRoomTaskUpdate 0x534AE0 moves the drawn height draw_pos.y (0x10A0F74) toward the
// collision height pos.y (0x10A0F64) by step = dt x (k + 1) x 280 a tick (0x534E81..0x534E96, dt from 0x55AE60: rate-
// correct), snapping when the gap is under one step or over 100 u, with k = run x forward (0x534E78 `fld [ebx+4Ch]; fmul
// [ebx]`). But forward (+0x00 of the move input 0x10A1A00) is the stick amount x dt x 30 (both builders, 0x52FF52 /
// 0x52F222: a per-TICK move), so k is 30 / N of the stock: the follow speed while running falls from 560 u/s (30) to 420 /
// 350 / 327 u/s at 60 / 120 / 180. Running down or up a flight faster than that, the body trails the steps (floats above
// them going down, sinks into them going up) until the gap passes 100 u and it snaps: the jitter and the pop. Here
// k = run x forward x [0x5D5248] / 30 (the rate the builder used this tick; exactly the stock product at 30): the stock
// 30 Hz follow speed at every rate (stairsrun_sim.h, test\fr362_test.c). The site: 9 bytes `D9 43 4C D8 0B D9 5C 24 14`
// (checked against orig\sh4.exe) -> jmp to hkStrRunK + 4 nops, put back on a failed write, listed by Poke; installed with
// the tail (FrameMode 0); hidden [Window] StairsRunRate (1; 0 = v3.61). Not a Playable Eileen hook nor a cheat-table site.
static const Site kStrRunSite = { 0x534E78, { 0xD9, 0x43, 0x4C, 0xD8, 0x0B, 0xD9, 0x5C, 0x24, 0x14 }, 9 };
static const float g_strRun30 = 30.0f;
static const DWORD g_strRunBack = 0x534E81;
static __declspec(naked) void hkStrRunK(void)  // 534E78: was `fld [ebx+4Ch]; fmul [ebx]; fstp [esp+14h]` (ebx = the input)
{
    __asm {
        fld dword ptr [ebx + 4Ch]         // run
        fmul dword ptr [ebx]              // x forward (per tick: the stick amount x 30 / rate)
        fild dword ptr ds:[05D5248h]      // the rate in force (the builders' 0x55AE60 read it this tick)
        fdiv dword ptr [g_strRun30]       // rate / 30: exactly 1 at 30
        fmulp st(1), st                   // k = run x the stick amount (the stock 30 Hz product)
        fstp dword ptr [esp + 14h]
        jmp dword ptr [g_strRunBack]
    }
}
static void T60StrRunInstall(void)
{
    if (!GetPrivateProfileIntA("Window", "StairsRunRate", 1, g_iniPath)) {  // hidden switch (1; 0 = v3.61)
        Log("true 60: the running height follow site is off (hidden [Window] StairsRunRate=0): it follows at 30 / N of its "
            "stock speed while running (327 u/s at 180, 560 at 30)");
        return;
    }
    if (!SiteOk(&kStrRunSite)) {
        Log("true 60: 00534E78 (the drawn height's follow speed while running) is not stock: left (327 u/s at 180, 560 at 30)");
        return;
    }
    if (!PokeBranch(kStrRunSite.va, 0xE9, hkStrRunK, kStrRunSite.len)) {
        Poke(kStrRunSite.va, kStrRunSite.stock, kStrRunSite.len);  // a failed write: the stock bytes again
        Log("true 60: 00534E78 could not be written: put back (the drawn height follows at 30 / N while running)");
        return;
    }
    g_strRunIn = 1;
    Log("true 60: the drawn height follows the steps at its 30 Hz speed while running (0x534E78: k = run x forward x rate / 30; "
        "up to 560 u/s at every rate, v3.61: 420 / 350 / 327 at 60 / 120 / 180; v3.62 FR362)");
}
// v3.62 FR362: per play frame, how far the drawn height trails the collision height and the snaps (a gap over 100 u
// closed at once by the game, or one over 60 u gone in a frame); called from T60StairsFrameEnd
static void T60StrRunFrame(void)
{
    const float y = *(volatile float *)0x10A0F64, dy = *(volatile float *)0x10A0F74;  // gPlayer[0].pos.y, .draw_pos.y
    const float gap = fabsf(y - dy);
    if (!(gap < 1e6f)) return;
    if (gap > g_strRoom.lag) g_strRoom.lag = gap;
    if (gap > 24.0f) ++g_strRoom.over;
    if (g_strRoom.lastGap > 60.0f && gap < 1.0f) ++g_strRoom.snaps;
    g_strRoom.lastGap = gap;
}

// ---------------------------------------------------------------- v3.63.3 RD3633: the stream clock of Room 302's radio
// USER_FEEDBACK_v3632 issue 1: "On higher 60/120/180FPS the room 302 radio cuts off too quickly." The radio (the object
// 0x655BF4, model 0xF017, switched by sound 0xC356) plays a broadcast: a voice sequence (EvVoiceAmb, decomp
// src/event/ev_4d9770.c: the six random ones 0x61B95C .. 0x61B9F4 and the records 0x61BA98 / 0x61BB10) whose stream
// (0x273F .. 0x2745, 0x274C, 0x274D) the subtitles are synced to every tick: EvVoiceAmbSync 0x4D9D70 reads the stream's
// time (func_0056C2D0 -> 0x40D390: recLevel[kind] x 100 / 30, a count of 30 Hz ticks) and seeks the lines to it
// (EventVoiceSeek 0x4D2040); past the last line the sequence ends and its stream fades out (SndStreamStop fade 7). But
// recLevel is counted up once a TICK (SndMgr::FrameUpdate, `inc dword ptr [edx]` at 0x410939): at a true rate N it runs
// N / 30 too fast and the broadcast stops after 30 / N of its length (a 30.2 s one after 5 s at 180). No table row has it
// (fps_tail.json: none). Here the increment counts 30 / rate of a tick (streamclock_sim.h RdClockStep, exact with a
// remainder in 1 / 5040 parts of a tick; exactly the stock +1 at 30): the clock follows real time at every rate, the getter and its
// x 100 / 30 stay stock. The site: 6 bytes `75 04 FF 02 EB 06` (jne / inc / jmp after the stock `cmp ecx, 1`; checked
// against orig\sh4.exe) -> jmp to hkRdClock + a nop; installed with the tail (FrameMode 0 only: with FrameMode 1 the logic
// runs at 30); put back on a failed write; listed by Poke; hidden [Window] StreamClockRate (1; 0 = v3.63.2). Not a
// Playable Eileen hook nor a cheat-table site (ct_conflicts.py --span 0x410930-0x410945: none). The radio's static
// (EvRadio 0x4D4660, stream 0x4E7C) has no tick count: it plays until its story flag ends it, as at 30.
#include "streamclock_sim.h"  // RdClockStep / RdClockIdle / RdClockSeconds (test\rd3633_test.c)
static const Site kRdClockSite = { 0x410937, { 0x75, 0x04, 0xFF, 0x02, 0xEB, 0x06 }, 6 };
static const DWORD g_rdBackDone = 0x410943;  // after the stock `inc` (its `jmp 410943`)
static const DWORD g_rdBackElse = 0x41093D;  // the stock `test ecx, ecx; jne; mov [edx], ecx` (0 = no stream: level 0)
static int g_rdAcc[2];                       // per stream kind: the part of a 30 Hz tick counted, in RD_UNIT parts
static int g_rdClockIn;
static struct { int run; int level0; double real; LONGLONG last; } g_rdRun[2];  // the run's figures for its log line
static volatile LONG g_rdRunLogQ;
static double RdQpcGap(LONGLONG *last)  // seconds since the previous call (0 the first time)
{
    static LONGLONG f;
    LARGE_INTEGER q;
    double d = 0.0;
    if (!f) {
        LARGE_INTEGER fq;
        QueryPerformanceFrequency(&fq);
        f = fq.QuadPart > 0 ? fq.QuadPart : 1;
    }
    QueryPerformanceCounter(&q);
    if (*last) d = (double)(q.QuadPart - *last) / (double)f;
    *last = q.QuadPart;
    return d > 0.0 && d < 1.0 ? d : 0.0;  // a hitch over 1 s (a load) is not counted
}
// The game thread, once a tick for each stream kind: level = &recLevel[kind], state = the kind's state this tick (1 a
// stream plays, 0 none, 2 paused / another state; the stock `cmp ecx, 1` follows in the cave).
static void __cdecl RdClockTick(int *level, int kind, int state)
{
    const int k = kind & 1;
    const double gap = RdQpcGap(&g_rdRun[k].last);
    if (state == 1) {
        if (!g_rdRun[k].run) {
            g_rdRun[k].run = 1;
            g_rdRun[k].level0 = *level;
            g_rdRun[k].real = 0.0;
        } else {
            g_rdRun[k].real += gap;
        }
        *level = RdClockStep(*level, &g_rdAcc[k], *(volatile int *)0x5D5248);  // the rate in force this tick
        return;
    }
    RdClockIdle(&g_rdAcc[k], state);
    if (state == 0 && g_rdRun[k].run) {  // the kind's stream has gone: one line for the run (level 2)
        g_rdRun[k].run = 0;
        if (*level > g_rdRun[k].level0 + 30 && LogQuota(&g_rdRunLogQ, 60))
            LogV("frame rate: stream clock: kind %d played %.1f s by its clock, %.1f s of real time at %d (v3.63.3 RD3633: "
                 "the radio's subtitles and its stop follow this clock)", k, RdClockSeconds(*level - g_rdRun[k].level0),
                 g_rdRun[k].real, *(volatile int *)0x5D5248);
    }
}
static __declspec(naked) void hkRdClock(void)  // 410937: was `jne 41093D; inc [edx]; jmp 410943` (eax = kind, edx = &level)
{
    __asm {
        push eax
        push ecx
        push edx
        push ecx                          // the kind's state this tick (the stock compared it with 1)
        push eax                          // the kind (0 / 1)
        push edx                          // &recLevel[kind] (0xEC5510 + 4 x kind)
        call RdClockTick
        add esp, 12
        pop edx
        pop ecx
        pop eax
        cmp ecx, 1
        je rd_done
        jmp dword ptr [g_rdBackElse]      // not playing: the stock zero / hold
    rd_done:
        jmp dword ptr [g_rdBackDone]      // playing: the level is counted (RdClockTick)
    }
}
static void RdClockInstall(void)
{
    if (!GetPrivateProfileIntA("Window", "StreamClockRate", 1, g_iniPath)) {  // hidden switch (1; 0 = v3.63.2)
        Log("true 60: the radio's stream clock is off (hidden [Window] StreamClockRate=0): it counts ticks, so the radio's "
            "broadcasts stop after 30 / N of their length (1 / 6 at 180)");
        return;
    }
    if (!SiteOk(&kRdClockSite)) {
        Log("true 60: 00410937 (the stream clock's count, SndMgr::FrameUpdate) is not stock: left (the radio's broadcasts stop "
            "after 30 / N of their length)");
        return;
    }
    if (!PokeBranch(kRdClockSite.va, 0xE9, hkRdClock, kRdClockSite.len)) {
        Poke(kRdClockSite.va, kRdClockSite.stock, kRdClockSite.len);  // a failed write: the stock bytes again
        Log("true 60: 00410937 could not be written: put back (the radio's broadcasts stop after 30 / N of their length)");
        return;
    }
    g_rdClockIn = 1;
    Log("true 60: the stream clock follows real time (0x410937: 30 / rate of a 30 Hz tick a tick, the stock +1 at 30; Room 302's "
        "radio broadcasts and their subtitles play their whole length at every rate, v3.63.2: 1 / 2, 1 / 4, 1 / 6 at 60 / 120 / "
        "180; v3.63.3 RD3633)");
}

#include "stepgates.inc"  // v3.96.0 GATES: the ready stance's and the dodge's stick gates

// ri = RateIndex (0 / 1 / 2 = 60 / 120 / 180; -1 = 30 or a rate not in the tables: the stock values). Plain stores: it also
// runs around every gated entity update (TailWrite).
static void T60FinalRate(int ri)
{
    int i;
    T60StairsRate(ri);  // v3.61 FR361: the stairs site (its own install state)
    StepGatesRate(ri);  // v3.96.0 GATES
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
    T60StrRunInstall();  // v3.62 FR362: the drawn height's follow speed while running (its own site, all or none)
    RdClockInstall();  // v3.63.3 RD3633: the stream clock of Room 302's radio (its own site, all or none)
    StepGatesInstall();  // v3.96.0 GATES (its own sites, all or none)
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
