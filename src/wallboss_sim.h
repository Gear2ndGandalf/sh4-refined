// v3.72 WB372 (SH4 Refined v3.72.0): the Wall Boss fight (stage 11 room 7) may not be skipped. Pure rule, no game access
// (wallboss.inc reads and writes; test\wallboss_test.c).
// Vanilla: the room's exit (examine object 14, ev_4e6e00.c func_004E6F60) needs story flag #740; event C5F sets #740 once #73F
// is set; #73F is set by the exit parts (en_49e9a0.c) after the real head dies (#741). But the stage's per-tick hook
// 0x4FA370 (table 0x62CDF8 entry 11, from RoomFrameUpdate 0x4F0C50) counts FRAMES in dword 0x107C084 (reset to 0 by
// 0x4FA360 at each room load) and on frame 30 in room 7 sets #73F unless EileenDangerCompute(0) counts an enemy; the count
// stops at 31. The heads only become targets once the A91 movie ends (#742); at 60+ fps frame 30 comes in 0.5 s, nothing is
// counted yet, #73F is set and C5F opens the exit without a fight.
// The guard: while in stage 11 room 7 with #741 clear, the count is kept at its own stopped value 31 (frame 30 never comes;
// after the real kill vanilla's parts set #73F as usual). A save already broken by it (#740 set, #741 clear, in that room, in
// gameplay) gets #740 and #73F cleared once a visit (the exit locked again until the real head dies).
#ifndef WALLBOSS_SIM_H
#define WALLBOSS_SIM_H

#define WB_STAGE 11
#define WB_ROOM 7
#define WB_COUNT_STOP 31            // 0x4FA370's stopped value (its case 31: nothing)
#define WB_COUNT_ADDR 0x107C084u    // its frame count
#define WB_FLAG_BYTE_73F 0x13D8187u // gStoryFlags (0x13D80A0) + 0x73F / 8, bit 7
#define WB_FLAG_BYTE_740 0x13D8188u // + 0x740 / 8: bit 0 #740 (the exit open), bit 1 #741 (the real head died), bit 2 #742 (A91 ended)

typedef struct {
    int on;        // [Gameplay] WallBossGuard (default 1) and the exe's bytes stock
    int stage, room;
    int f741, f740;
    int counter;   // *(int *)0x107C084
    int playing;   // a gameplay tick (no cut-scene / movie / menu / load): the repair's gate
    int repaired;  // the repair was done in this visit
} WbIn;
enum { WB_HOLD = 1, WB_REPAIR = 2, WB_BADCOUNT = 4 };

// the tick's decision: WB_HOLD = write WB_COUNT_STOP to the count; WB_REPAIR = clear #740 and #73F; WB_BADCOUNT = the count
// holds a value 0x4FA370 never makes (not 0 .. 31): nothing is written (someone else owns it)
static int WbDecide(const WbIn *in)
{
    int r = 0;
    if (!in->on || in->stage != WB_STAGE || in->room != WB_ROOM || in->f741) return 0;
    if (in->counter < 0 || in->counter > WB_COUNT_STOP) return WB_BADCOUNT;
    if (in->counter != WB_COUNT_STOP) r |= WB_HOLD;
    if (in->playing && in->f740 && !in->repaired) r |= WB_REPAIR;
    return r;
}
// v3.72 FIX (R372-002): the per-visit repair latch (WbIn.repaired) for the next tick: cleared outside stage 11 room 7 (as
// before) and in every tick a load runs (a Quick Load, g_qsLoading, or the world start 0xFD5A74 = 1, also into the same
// room), so the newly loaded state is evaluated once in its first gameplay tick (the repair itself waits for `playing`)
static int WbLatch(int repaired, int inRoom, int loading) { return (!inRoom || loading) ? 0 : repaired; }
// the flags byte after a repair (bit 0 #740 cleared; #741 / #742 and the rest kept) and the #73F byte (bit 7 cleared)
static unsigned char WbRepair740(unsigned char b) { return (unsigned char)(b & ~1u); }
static unsigned char WbRepair73F(unsigned char b) { return (unsigned char)(b & 0x7Fu); }

#endif
