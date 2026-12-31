// ================================================================ v3.116.0 STICK: a quick flick of a stick no longer freezes it
// The game asks the pad once a tick. A stick thrown from one side to the other in that time was never seen in the middle, so AxisEvent 0x406F50
// presses the new side while the old one is still held: both cancel out and the axis reads as centred until the stick is let go. [code: GOG v7]
// Playable Eileen has mended this since v0.64 (her PadAxis, for both persons). Input is SH4 Refined's, so it is here now and a later version
// of hers leaves it to us (agreed 2026-12-30; v1.59.0 still brings her own). The rule: on a crossing the game's own function first gets a 0 (it lets go of both sides and forgets the old
// value), then the real one. Everything else is the game's own code: the band, the codes, the bindings.
//   0x406F50  mov eax, [esp + 4] / push ebx  ->  jmp SfAxis; SfStock runs these two and goes on at 0x406F55.
// All four axes come this way (0x407B15, 0x407B28 through omni.inc's captures, 0x407B3B, 0x407B4E), only from the pad's poll on the game thread.
// SH4R_Room302.offer bit 64 (R3_STICK) = SH4 Refined mends it; stickfix_sim.h SfDecideRule: who does it. Hidden [Fixes] StickFlick=0: the game's own code.
// Test: test\stickfix_test.c runs the game's own functions.
#include "stickfix_sim.h"

static const Site kSfSite = { 0x406F50, { 0x8B, 0x44, 0x24, 0x04, 0x53, 0x56, 0x57, 0x8B, 0xF9, 0x33, 0xC9 }, 11 };
static const DWORD g_sfBack = 0x406F55;
static int g_sfState = SF_NO;
static volatile DWORD g_sfFlicks[4];  // game thread: crossings mended; lX, lY, lRx, lRy

static __declspec(naked) void SfStock(void)  // AxisEvent as it was: this = ecx; value, &last, axis; ret 0Ch
{
    __asm {
        mov eax, [esp + 4]
        push ebx
        jmp dword ptr [g_sfBack]
    }
}
typedef void(__fastcall *SfAxisFn)(void *input, void *edx, long v, long *last, DWORD axis);  // (a __thiscall with an unused edx)
static void __fastcall SfAxis(void *input, void *edx, long v, long *last, DWORD axis)
{
    const SfAxisFn stock = (SfAxisFn)(ULONG_PTR)SfStock;
    if (SfCrossed(*last, v)) {
        const BYTE id = (BYTE)axis;
        ++g_sfFlicks[id == 0 ? 0 : id == 4 ? 1 : id == 0x14 ? 2 : 3];
        stock(input, edx, 0, last, axis);
    }
    stock(input, edx, v, last, axis);
}

static void SfDecide(int atTick)  // room302.inc: R3Install (after its probe), then R3Tick while it waits
{
    const int stock = !memcmp((const void *)(ULONG_PTR)kSfSite.va, kSfSite.stock, kSfSite.len);  // (a plain compare: her hook there is expected)
    if (!atTick && !GetPrivateProfileIntA("Fixes", "StickFlick", 1, g_iniPath)) {
        InterlockedAnd((volatile LONG *)&SH4R_Room302.offer, ~(LONG)R3_STICK);  // v3.117.0: (offered since the dll was loaded)
        Log("stick: the repair of a quick flick is off ([Fixes] StickFlick=0): the game's own code%s", g_r3Pe ? ", or Playable Eileen's repair" : "");
        return;
    }
    g_sfState = SfDecideRule(stock, g_r3Pe != NULL, atTick);
    if (g_sfState == SF_WAIT) {
        if (!stock) InterlockedAnd((volatile LONG *)&SH4R_Room302.offer, ~(LONG)R3_STICK);  // v3.117.0: offered since the dll was loaded (room302.inc: her
        return;                                                                            // Init runs before ours; one of hers that knows it left the place alone)
    }
    InterlockedAnd((volatile LONG *)&SH4R_Room302.offer, ~(LONG)R3_STICK);  // set again below when ours is in
    if (g_sfState == SF_IN && !PokeBranch(kSfSite.va, 0xE9, SfAxis, 5)) {
        g_sfState = SF_NO;
        LogAnomaly("install", "stick: the repair of a quick flick could not be written (00406F50): as in the stock game");
        return;
    }
    if (g_sfState == SF_IN) {
        InterlockedOr((volatile LONG *)&SH4R_Room302.offer, (LONG)R3_STICK);
        Log("stick: a quick flick from one side to the other no longer freezes the stick (00406F50, %s; both sticks, Henry and Eileen); hidden "
            "[Fixes] StickFlick=0 turns it off", atTick ? "on the first game tick" : "at start");
    } else if (g_r3Pe && R3PeLists(kSfSite.va, 5))
        Log("stick: the repair of a quick flick is Playable Eileen's (v%lu.%lu)", g_r3PeVer >> 16, g_r3PeVer & 0xFFFF);
    else
        Log("stick: 00406F50 is not the GOG v7 code (another mod?): the repair of a quick flick is not in");
}
static void SfSessionLine(void)  // loghealth.inc LhSessionEndC
{
    if (g_sfState == SF_IN && (g_sfFlicks[0] | g_sfFlicks[1] | g_sfFlicks[2] | g_sfFlicks[3]))
        Log("stick session: quick flicks mended: left stick %lu sideways, %lu up and down; right stick %lu and %lu", g_sfFlicks[0], g_sfFlicks[1],
            g_sfFlicks[2], g_sfFlicks[3]);
}
