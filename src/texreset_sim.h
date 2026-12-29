// ================================================================ v3.69.1 TR3691: Pool=1 replacements across the game's moves and resets
// The crash of 2026-12-03 01:07:04 (staging\v369_qa\crash_0106\TRIAGE.md): a [Textures] Pool=1 replacement (D3DPOOL_DEFAULT)
// in a file the game had moved (park 0x417330 / unpark 0x416540 re-address the slot in the game's list; the texture stays)
// was called dead by TpDefLive (`node->val != e->pp`: our slot address was the one at creation), so TpBeforeReset held no
// reference on it; the game's reset release 0x417680 (0x417170: GetLevelDesc, Pool 0 -> Release + erase) freed it and left
// the record's slot pointing at the freed object; the next draw bound it (ori_d3d8+93E2).
// Pure rules (no game memory, no D3D): texpack.inc reads the game's list and the slot and asks these; test\fix3691_test.c.
#ifndef TEXRESET_SIM_H
#define TEXRESET_SIM_H

typedef unsigned long TrsAddr;  // an address (32-bit process)

// 1. Is a tracked replacement still the game's? The game's list holds it under some slot (nodeFound, nodeVal) and that slot
//    still points at it (slotVal = *nodeVal). Where the slot is now does not matter: the game moves it with its file. On 1 the
//    caller's slot address is brought to the list's (*pp = nodeVal). 0 = released (no node) or the slot holds another object.
#define TRS_DEAD 0
#define TRS_LIVE 1        // the list's slot is the one we had
#define TRS_LIVE_MOVED 2  // the game moved it: *pp updated
static int TrsLive(int nodeFound, TrsAddr nodeVal, TrsAddr slotVal, TrsAddr tex, TrsAddr *pp)
{
    if (!nodeFound || !nodeVal || !tex || slotVal != tex) return TRS_DEAD;
    if (nodeVal == *pp) return TRS_LIVE;
    *pp = nodeVal;
    return TRS_LIVE_MOVED;
}

// 2. Before the game's reset release: a node whose slot is to be cleared after it, if the release takes the texture. Only a
//    DEFAULT texture (the release takes nothing else) that we do not hold, whose slot lies in the file arena (a bank record
//    of a loaded or parked file: the game's own DEFAULT objects, render targets, have their slots outside it) and whose
//    record is a texture record (+0x20 w, +0x24 h, +0x2C levels as the bank's: 1..4096, 1..13). In the stock game every bank
//    texture is MANAGED, so this names only DEFAULT replacements (ours, untracked: TpDefAdd without memory, or a list read
//    that faulted).
static int TrsNullCandidate(int isDefault, int heldByUs, TrsAddr slot, TrsAddr arenaLo, TrsAddr arenaHi, unsigned w,
                            unsigned h, unsigned levels)
{
    if (!isDefault || heldByUs) return 0;
    if (!arenaLo || arenaHi <= arenaLo || slot < arenaLo || slot + 4 > arenaHi || (slot & 3)) return 0;
    if (!w || !h || w > 4096 || h > 4096 || !levels || levels > 13) return 0;
    return 1;
}

// 3. After the release: clear the slot only when the release really took the texture (no node any more) and the slot still
//    names it. A NULL slot is the game's "not created yet": every reader makes the texture again at its next use (0x42AAC0,
//    0x42ABF0, 0x42ACD0, 0x417900; the draw refills its slot table each model, RenderModelDraw 0x4272E0 -> 0x428430 -> 0x428300 -> 0x428190), and the list's own
//    walks (0x4172C0 / 0x417330 / 0x416540 / 0x417170) work on nodes, never on slots.
static int TrsShouldNull(int nodeStillThere, TrsAddr slotVal, TrsAddr tex)
{
    return !nodeStillThere && tex && slotVal == tex;
}

// 4. v3.101.0 POOL: after a FAILED Reset (row = failures one after the other, this one counted). The device was lost again while it
//    was reset (D3DERR_DEVICELOST, or DEVICENOTRESET): nothing is wrong with the textures; the game skips its frames and tries
//    again, so they are kept for the Reset that works. Any other answer (INVALIDCALL: something DEFAULT is still alive; out of
//    video memory; a driver error), or too many failures in a row: ours must go, so that they cannot be what stops the next try.
#define TRS_FAIL_KEEP 0
#define TRS_FAIL_GIVE 1
#define TRS_FAIL_ROW_MAX 300
static int TrsFailRule(unsigned long hr, unsigned row)
{
    return (hr == 0x88760868ul || hr == 0x88760869ul) && row <= TRS_FAIL_ROW_MAX ? TRS_FAIL_KEEP : TRS_FAIL_GIVE;
}
// The game tries again every frame: the first three failures in a row are logged, then every 600th.
static int TrsFailSay(unsigned row) { return row <= 3 || row % 600 == 0; }

#endif
