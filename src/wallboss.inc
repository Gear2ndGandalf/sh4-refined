// v3.72 WB372 (SH4 Refined v3.72.0): the Wall Boss fight may not be skipped (wallboss_sim.h has the cause and the rule).
// No exe patch: a tick on the 0x4EF982 dispatcher (quicksave.inc QsTick, beside EnmTick / GtTick), which runs at the start of
// every game tick, before the step that calls 0x4FA370. Hidden [Gameplay] WallBossGuard=0 turns it off.
// The count's hold is not gated by cut-scenes / movies / menus: 0x4FA370 counts in every tick RoomFrameUpdate runs (the A91
// movie included, the very window the heads are not yet counted), and 31 is the count's own stopped value, read by 0x4FA370
// only (SH4Decomp stage07_4fa360.c). The repair (story flags) runs in gameplay ticks only (RzOwnTick's gates).
#include "wallboss_sim.h"
static int g_wbOn = 1;          // [Gameplay] WallBossGuard (hidden, default 1)
static int g_wbExe;             // 0 not checked yet, 1 the bytes are stock, -1 not stock: off for the session
static int g_wbFault;
static int g_wbVisit;           // in stage 11 room 7 (this visit)
static int g_wbRepaired;        // the repair was done in this visit (since the last load: v3.72 FIX (R372-002))
static unsigned g_wbHeld;       // count writes in this visit (the visit's line)
static volatile LONG g_wbQs;    // the session's log quota
static int WbExeOk(void)
{
    // 0x4FA370: cmp dword [0xFD5A94], 7 / jne / mov eax, [0x107C084] / sub eax, 0x1E / je / dec eax / je / inc [0x107C084] / ret /
    // push 0 / call 0x43F8E0; 0x4FA360: mov dword [0x107C084], 0 / ret; the stage table 0x62CDF8 entry 11 = 0x4FA370
    static const Site kTick = { 0x4FA370, { 0x83, 0x3D, 0x94, 0x5A, 0xFD, 0x00, 0x07, 0x75, 0x3C, 0xA1, 0x84, 0xC0, 0x07, 0x01, 0x83, 0xE8,
                                            0x1E, 0x74, 0x0A, 0x48, 0x74, 0x2F, 0xFF, 0x05, 0x84, 0xC0, 0x07, 0x01, 0xC3, 0x6A, 0x00, 0xE8 }, 32 };
    static const Site kReset = { 0x4FA360, { 0xC7, 0x05, 0x84, 0xC0, 0x07, 0x01, 0x00, 0x00, 0x00, 0x00, 0xC3 }, 11 };
    static const Site kTable = { 0x62CDF8 + 4 * WB_STAGE, { 0x70, 0xA3, 0x4F, 0x00 }, 4 };
    return SiteOk(&kTick) && SiteOk(&kReset) && SiteOk(&kTable);
}
static void WbTickC(void)
{
    const int stage = *(volatile int *)0xFD5A90, room = *(volatile int *)0xFD5A94;  // (0x4FA370 compares the whole dword)
    const int rate = *(volatile int *)0x5D5248;
    WbIn in;
    int r;
    if (stage != WB_STAGE || room != WB_ROOM) {
        if (g_wbVisit && g_wbHeld)
            LogV("wall boss guard: left stage 11 room 7: the frame count was kept at %d in %u tick(s) (the frame-30 unlock never fired)",
                 WB_COUNT_STOP, g_wbHeld);
        g_wbVisit = g_wbRepaired = 0, g_wbHeld = 0;
        return;
    }
    if (!g_wbExe) {
        g_wbExe = WbExeOk() ? 1 : -1;
        if (g_wbExe < 0) Log("wall boss guard: 004FA370 / 004FA360 / the stage table are not stock (another mod?): off for this session");
        else LogV("wall boss guard: 004FA370's frame-30 unlock found stock: the guard is on for stage 11 room 7");
    }
    if (g_wbExe < 0) return;
    g_wbVisit = 1;
    // v3.72 FIX (R372-002): a load (a Quick Load of a skipped-fight save while already in this room too) clears the repair
    // latch: the loaded state gets its own repair in its first gameplay tick (the visit's hold tally g_wbHeld is a log line only: kept)
    g_wbRepaired = WbLatch(g_wbRepaired, 1, g_qsLoading || *(volatile int *)0xFD5A74 != 0);
    in.on = g_wbOn;
    in.stage = stage, in.room = room;
    in.f741 = (*(volatile BYTE *)WB_FLAG_BYTE_740 & 2) != 0, in.f740 = (*(volatile BYTE *)WB_FLAG_BYTE_740 & 1) != 0;
    in.counter = *(volatile int *)WB_COUNT_ADDR;
    in.playing = *(volatile int *)0xFD5C20 == 0 && *(volatile int *)0xECB1B4 == 0 && *(volatile int *)0xFD5A74 == 0 &&
                 *(volatile int *)0xFD5AA0 == 0 && !g_qsLoading && rate >= 1 && rate <= 240 && *(void *volatile *)0xFD5BA0;
    in.repaired = g_wbRepaired;
    r = WbDecide(&in);
    if (r & WB_BADCOUNT) {
        static int s_bad;
        if (!s_bad++) LogAnomaly("wall boss guard", "the frame count 0x107C084 holds %d (0x4FA370 makes 0 .. 31): not written", in.counter);
        return;
    }
    if (r & WB_HOLD) {
        if (!g_wbHeld && LogQuota(&g_wbQs, 20))
            LogV("wall boss guard: stage 11 room 7, the real head alive (#741 clear): the frame count kept at %d (was %d): the exit "
                 "opens only after the real head dies, as at 30 fps", WB_COUNT_STOP, in.counter);
        *(volatile int *)WB_COUNT_ADDR = WB_COUNT_STOP;
        ++g_wbHeld;
    }
    if (r & WB_REPAIR) {
        static int s_said;
        *(volatile BYTE *)WB_FLAG_BYTE_740 = WbRepair740(*(volatile BYTE *)WB_FLAG_BYTE_740);
        *(volatile BYTE *)WB_FLAG_BYTE_73F = WbRepair73F(*(volatile BYTE *)WB_FLAG_BYTE_73F);
        g_wbRepaired = 1;
        if (!s_said++)
            Log("wall boss guard: the Wall Boss exit was unlocked without the fight (an earlier skip): locked again until the real "
                "head dies (story flags #740 and #73F cleared)");
    }
}
static void WbTick(void)  // the 0x4EF982 dispatcher (quicksave.inc QsTick)
{
    if (g_wbFault) return;
    __try {
        WbTickC();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_wbFault = 1;
        LogAnomaly("wall boss guard", "faulted (code %08lX): off for this session", GetExceptionCode());
    }
}
// [Gameplay] WallBossGuard (hidden; gameplay.inc GpReadIni / GpIniReread)
static void WbReadIni(void)
{
    g_wbOn = g_iniFallback ? 1 : GetPrivateProfileIntA("Gameplay", "WallBossGuard", 1, g_iniPath) != 0;
    if (!g_wbOn) Log("wall boss guard: [Gameplay] WallBossGuard=0: off (the v3.71 behaviour: the fight can be skipped at 60+ fps)");
}
static void WbIniReread(void)
{
    const int was = g_wbOn;
    if (g_iniFallback) return;
    g_wbOn = GetPrivateProfileIntA("Gameplay", "WallBossGuard", 1, g_iniPath) != 0;
    if (g_wbOn != was) Log("gameplay: [Gameplay] WallBossGuard read again: %s", g_wbOn ? "on" : "off");
}
