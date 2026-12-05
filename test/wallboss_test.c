// v3.72 WB372: native test of src/wallboss_sim.h (the Wall Boss fight may not be skipped).
#include <stdio.h>
#include <string.h>
#include "../src/wallboss_sim.h"
static int fails, checks;
#define CHECK(c) do { ++checks; if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); ++fails; } } while (0)
static WbIn Fight(int counter)
{
    WbIn in;
    memset(&in, 0, sizeof in);
    in.on = 1, in.stage = WB_STAGE, in.room = WB_ROOM, in.counter = counter, in.playing = 1;
    return in;
}
int main(void)
{
    WbIn in;
    int c, frames, set73F;
    // the fight running (#741 clear): the count is held at its stopped value, whatever it was (0 .. 30), in any tick
    for (c = 0; c < WB_COUNT_STOP; ++c) {
        in = Fight(c);
        CHECK(WbDecide(&in) == WB_HOLD);
        in.playing = 0;  // a movie / menu / load tick: still held (0x4FA370 counts there too)
        CHECK(WbDecide(&in) == WB_HOLD);
    }
    in = Fight(WB_COUNT_STOP);
    CHECK(WbDecide(&in) == 0);  // already stopped: nothing to write
    // 0x4FA370 simulated at 60 / 120 / 180 ticks a second over 10 s with the guard ticking first: frame 30 never comes
    for (frames = 0, set73F = 0, c = 0; frames < 1800; ++frames) {
        in = Fight(c);
        if (WbDecide(&in) & WB_HOLD) c = WB_COUNT_STOP;
        if (c == 30) set73F = 1, ++c; else if (c != 31) ++c;
        if (frames == 0) c = 0;  // the room load's reset (0x4FA360) after the first tick
    }
    CHECK(!set73F && c == WB_COUNT_STOP);
    // #741 set (the real head died): no-op (vanilla's parts set #73F)
    in = Fight(5), in.f741 = 1;
    CHECK(WbDecide(&in) == 0);
    in.f740 = 1;
    CHECK(WbDecide(&in) == 0);
    // a broken save (#740 set, #741 clear) in gameplay: repaired once a visit (and the count held)
    in = Fight(WB_COUNT_STOP), in.f740 = 1;
    CHECK(WbDecide(&in) == WB_REPAIR);
    in.repaired = 1;
    CHECK(WbDecide(&in) == 0);
    in = Fight(3), in.f740 = 1;
    CHECK(WbDecide(&in) == (WB_HOLD | WB_REPAIR));
    in.playing = 0;  // not in gameplay (cut-scene / movie / menu / load): the flags wait
    CHECK(WbDecide(&in) == WB_HOLD);
    CHECK(WbRepair740(0x07) == 0x06 && WbRepair740(0x02) == 0x02 && WbRepair73F(0xFF) == 0x7F && WbRepair73F(0x80) == 0x00);
    // other rooms / stages: no-op
    in = Fight(3), in.room = 6, in.f740 = 1;
    CHECK(WbDecide(&in) == 0);
    in = Fight(3), in.stage = 7, in.f740 = 1;
    CHECK(WbDecide(&in) == 0);
    in = Fight(3), in.room = WB_ROOM | 0x10000;  // (0x4FA370 compares the whole dword)
    CHECK(WbDecide(&in) == 0);
    // off ([Gameplay] WallBossGuard=0 or the exe not stock): no-op
    in = Fight(3), in.on = 0, in.f740 = 1;
    CHECK(WbDecide(&in) == 0);
    // a count 0x4FA370 never makes: nothing written
    in = Fight(32), in.f740 = 1;
    CHECK(WbDecide(&in) == WB_BADCOUNT);
    in = Fight(-1);
    CHECK(WbDecide(&in) == WB_BADCOUNT);
    // v3.72 FIX (R372-002): repair, a Quick Load of the same broken save in the same room, repair again once
    {
        unsigned char b740 = 0x05, b73F = 0x80;  // broken save: #740 + #742 set, #741 clear; #73F set
        int repaired = 0, repairs = 0, t, r;
        struct { int loading, playing; } seq[] = {
            { 0, 0 },  // the room's first tick (movie): nothing yet
            { 0, 1 }, { 0, 1 }, { 0, 1 },  // gameplay: one repair
            { 1, 0 }, { 1, 0 },  // Quick Load running (g_qsLoading / 0xFD5A74): the latch goes, no repair during the load
            { 0, 1 }, { 0, 1 }, { 0, 1 },  // the loaded state: one repair again
        };
        for (t = 0; t < (int)(sizeof seq / sizeof seq[0]); ++t) {
            if (t == 4) b740 = 0x05, b73F = 0x80;  // the quick load writes the same broken flags back
            repaired = WbLatch(repaired, 1, seq[t].loading);
            in = Fight(WB_COUNT_STOP), in.f740 = b740 & 1, in.f741 = (b740 & 2) != 0, in.playing = seq[t].playing, in.repaired = repaired;
            r = WbDecide(&in);
            if (r & WB_REPAIR) b740 = WbRepair740(b740), b73F = WbRepair73F(b73F), repaired = 1, ++repairs;
            if (t == 3) CHECK(repairs == 1 && b740 == 0x04 && b73F == 0x00 && repaired == 1);
            if (t == 5) CHECK(repairs == 1 && repaired == 0 && b740 == 0x05);  // loading: latch cleared, the flags wait
            if (t == 6) CHECK(repairs == 2 && b740 == 0x04 && b73F == 0x00);
        }
        CHECK(repairs == 2 && repaired == 1);
        // the v3.72 bug for contrast: the latch kept over the load = no second repair
        CHECK(WbLatch(1, 1, 0) == 1 && WbLatch(1, 1, 1) == 0 && WbLatch(1, 0, 0) == 0 && WbLatch(0, 1, 0) == 0);
        // a load into a fixed save (#740 clear) or after the real kill (#741 set): the cleared latch repairs nothing
        repaired = WbLatch(1, 1, 1);
        in = Fight(WB_COUNT_STOP), in.repaired = repaired;
        CHECK(WbDecide(&in) == 0);
        in.f740 = 1, in.f741 = 1;
        CHECK(WbDecide(&in) == 0);
    }
    // the addresses (verified against the GOG v7 exe and SH4Decomp, 2026-12-04)
    CHECK(WB_COUNT_ADDR == 0x107C084u && WB_FLAG_BYTE_740 == 0x13D80A0u + 0x740 / 8 && WB_FLAG_BYTE_73F == 0x13D80A0u + 0x73F / 8);
    CHECK((0x73F & 7) == 7 && (0x740 & 7) == 0 && (0x741 & 7) == 1);
    printf("wallboss_test: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
