// v3.65 CH365E: Discard Broken's pure rules (DISCARD_DESIGN.md, Codex-approved; discard.inc runs them, native test
// test\discard_test.c). Using one of the 12 broken golf clubs on the belt (the game refuses it silently) opens the game's
// own blue Yes/No box "It's broken. Discard?" with No first; Yes removes one through the game's HudBeltRemoveAt 0x516E30.
// Pure: no game memory.
#ifndef DISCARD_SIM_H
#define DISCARD_SIM_H

// ---------------------------------------------------------------- which items
// A broken item is its own id (ItemPocketBreak 0x4F6A30 writes gItemBrokenIds 0x5BF298 = the breakable id + 1): 16 Broken
// Driver .. 2C Broken Putter (the 12 clubs, even ids) and 2E Broken Wine Bottle. The 12 clubs have attack {0, 0}
// (pl_weapon.c gWeaponAttackId), so PlayerWeaponIsBroken 0x544D80 is always 1 for them: they can never be used. The Broken
// Wine Bottle still stabs: no prompt for it (the user's answer to Q1).
#define DC_BROKEN_FIRST 0x16
#define DC_BROKEN_LAST 0x2C
#define DC_BROKEN_BOTTLE 0x2E
static int DcIsBroken(int id) { return id >= DC_BROKEN_FIRST && id <= DC_BROKEN_LAST && !(id & 1); }  // the 12 clubs
static int DcIsBrokenAny(int id) { return DcIsBroken(id) || id == DC_BROKEN_BOTTLE; }                 // + the bottle (logs)

// ---------------------------------------------------------------- the prompt's text
// A byte-mode game string (sh4windowmod.c Encode's form: 00 80 = word 0x8000, byte mode; a space is 0, any other
// character c is 0x100 - c, never above 0xE0 for c >= 0x20) whose last word before the end 0xFFFF is 0xFFF6: the
// message box's Yes/No page with the default answer 1 = No (text_556770.c:1170-1173; 0xFFF7 would default to Yes). In
// byte mode a byte above 0xE0 is the high half of a word (TextNext), so FF F6 FF FF = 0xFFF6, 0xFFFF.
// Returns the bytes written (0: the text does not fit, out[0..1] = an empty string 00 80 FF FF when n >= 4).
#define DC_ASK_TAIL 4
static int DcAskBytes(unsigned char *out, int n, const char *s)
{
    int k = 0, len = 0;
    while (s && s[len]) ++len;
    if (!out || n < 2 + len + DC_ASK_TAIL) {
        if (out && n >= 4) out[0] = 0x00, out[1] = 0x80, out[2] = 0xFF, out[3] = 0xFF;
        return 0;
    }
    out[k++] = 0x00;
    out[k++] = 0x80;
    for (; *s; ++s) out[k++] = *s == ' ' ? 0 : (unsigned char)(0x100 - (unsigned char)*s);
    out[k++] = 0xFF;
    out[k++] = 0xF6;
    out[k++] = 0xFF;
    out[k++] = 0xFF;
    return k;
}

// ---------------------------------------------------------------- the pending request (DcTick, game thread)
// A request is the slot and the item the use hook saw. It runs once the world is at rest: no sub-mode and no request
// for one (0x107BF54 / 0x107BF58), game phase 0 (0xFD5C20), the belt idle (gHudBelt state 0x108EC8C, request 0x108EC98)
// and no message box up (gMsgBox.state 0x108CF60); the slot must still hold the item. A busy world is waited for up to
// DC_REQ_MS (by the clock, so the same at 30 / 60 / 120 / 180 fps); then the request is dropped (nothing changes: the
// player uses the club again).
#define DC_REQ_MS 1000u
#define DC_BELT_SLOTS 10  // the belt's visible pocket entries 0..9 (the Extended Toolbelt swaps page 2 into the same 10)
// v3.65 FIX1 P1C-DISCARD-001: the page shown is always entries 0..9 at 0x13D7B60 (gInventory.pockets, what the game's belt
// draws and PlayerItemUse reads: ItemPocketGetId(cursor)). A flip (inventory_cave.inc pk_do_swap, from pk_nav and pk_frame)
// writes the new visible page's items there and the old ones to the hidden page at 0x13D7FA0, then counts the flip
// (INV_PK_COUNT). So a club used on page 2 is at 0x13D7B60[slot] when the hook fires (test\inventory_test.c pins it). The
// request and the box keep the flip count of the use: a flip in between drops them (nothing removed from the other page).
typedef struct {
    int on;          // [Gameplay] DiscardBroken On
    int avail;       // the hooks are in, the dispatcher runs, no fault this session
    int slot, item;  // the request
    int slotItem;    // the id the pocket entry `slot` holds now
    int moved;       // the stage or room differs from the request's (a door, a load, a Quick Load)
    int flipped;     // v3.65 FIX1 P1C-DISCARD-001: the Extended Toolbelt flipped its page since the use (its flip count changed)
    int subMode, subReq, phase, beltState, beltReq, boxState;
    unsigned ageMs;  // since the request
} DcReqState;
enum {
    DCW_OK,       // open the box now
    DCW_OFF,      // drop: the row is Off or Discard is not available
    DCW_SLOT,     // drop: not a belt slot
    DCW_GONE,     // drop: the slot no longer holds that item
    DCW_NOTBROKEN,  // drop: the item is not one of the 12 broken clubs
    DCW_MOVED,    // drop: another room or stage since the use
    DCW_FLIPPED,  // drop: the belt page flipped since the use (v3.65 FIX1 P1C-DISCARD-001)
    DCW_MENU,     // wait: a sub-mode (pause, map, overlay ...) runs or is requested
    DCW_PHASE,    // wait: not gameplay (a cut-scene, a load)
    DCW_BELT,     // wait: the belt animates
    DCW_BOX,      // wait: the message box is in use
    DCW_N
};
static int DcWhyIsWait(int why) { return why >= DCW_MENU && why < DCW_N; }
static int DcWhy(const DcReqState *s)
{
    if (!s->on || !s->avail) return DCW_OFF;
    if (s->slot < 0 || s->slot >= DC_BELT_SLOTS) return DCW_SLOT;
    if (!DcIsBroken(s->item)) return DCW_NOTBROKEN;
    if (s->slotItem != s->item) return DCW_GONE;
    if (s->moved) return DCW_MOVED;
    if (s->flipped) return DCW_FLIPPED;  // v3.65 FIX1 P1C-DISCARD-001
    if (s->subMode != 0 || s->subReq != 0) return DCW_MENU;
    if (s->phase != 0) return DCW_PHASE;
    if (s->beltState != 0 || s->beltReq != 0) return DCW_BELT;
    if (s->boxState != 0) return DCW_BOX;
    return DCW_OK;
}
// The step DcTick takes: 1 = open the box, 0 = keep waiting, -1 = drop the request (why says which)
static int DcStep(const DcReqState *s, int *why)
{
    *why = DcWhy(s);
    if (*why == DCW_OK) return 1;
    if (DcWhyIsWait(*why) && s->ageMs <= DC_REQ_MS) return 0;
    return -1;
}

// ---------------------------------------------------------------- Room 302 (hook 2 at 0x53046B)
// In Room 302 (stage 1) PlayerItemUse refuses class 4 at its stage test (0x530470), before the world hook's site. The
// hook asks this before the stock test: the 12 clubs, and the four busy words of the world path zero ([p+0x220],
// [p+0x218], [p+0x228], [p+0x3B0], the gates 0x530482-0x5304B4 that follow the stage test in the worlds).
static int DcR302Wants(int on, int stage, int item, int w220, int w218, int w228, int w3b0)
{
    return on && stage == 1 && DcIsBroken(item) && !w220 && !w218 && !w228 && !w3b0;
}

// ---------------------------------------------------------------- the box (DcAskFrame, the overlay callback)
// MsgBox.state (0x108CF60): 0 none, 1 page, 2 closed, 3 a page with answers, 4 answered. Answer 0 = Yes, 1 = No.
#define DC_BOX_MS 2000u  // a box that never reaches state 3 / 4 within 2 s: left as No (logged)
enum { DCB_WAIT, DCB_YES, DCB_NO, DCB_LOST, DCB_STUCK };
static int DcBoxStep(int boxState, int answer, unsigned ms)
{
    if (boxState == 4) return answer == 0 ? DCB_YES : DCB_NO;
    if (boxState == 0 || boxState == 2) return DCB_LOST;  // someone cleared it: No
    if (boxState != 3 && ms > DC_BOX_MS) return DCB_STUCK;
    return DCB_WAIT;
}

// ---------------------------------------------------------------- v3.65 FIX2 CH365E-DISCARD-001: one club of a stack
// With Stackable Items On broken clubs stack (inventory_cave.inc st_brkh -> st_addone). Yes removes ONE: HudBeltRemoveAt
// 0x516E30 rebuilds the belt (0x514C40), then ItemPocketConsume 0x4F5D90 takes one (count - 1; Stackable Items' st_use at
// 0x4F5DB2 writes that count and keeps the entry while it is above 0); only at 0 is the entry emptied, the belt closes the
// gap and 0x516E30 animates the slot (gHudBelt.request 2, requestSlot = the slot). What the slot shows after the call:
// DCR_ONE_LEFT (a stack: the same club, count - 1, no animation: discard.inc rebuilds the belt so the count drawn is the
// new one), DCR_LAST (the last one: emptied, animated), DCR_WRONG (anything else: logged as an anomaly).
enum { DCR_ONE_LEFT, DCR_LAST, DCR_WRONG };
static int DcAfterRemove(int item, int nBefore, int idAfter, int nAfter, int animated)
{
    if (nBefore > 1) return !animated && idAfter == item && nAfter == nBefore - 1 ? DCR_ONE_LEFT : DCR_WRONG;
    if (nBefore == 1) return animated ? DCR_LAST : DCR_WRONG;
    return DCR_WRONG;
}
#endif
