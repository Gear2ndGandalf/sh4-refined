// invbody_sim.h: v3.90 BODY: Invisible Body: whose the two bits of a model's word +0xE4 are (menucheat.inc McInvisible,
// McInvDraw; test\invbody_test.c). Pure: no game address.
// The word: bit 1 (2) = no shadow (the shadow pass 0x55C860), bit 2 (4) = not drawn (the model draw 0x55C650). For the
// player's body and weapon in hand it is written by: the game's ModelCreate 0x55CA00, which clears the whole model (a door,
// a load, a weapon change, a broken weapon, the sword, Playable Eileen's switch of the body: all of them inside the game's
// step, after our tick); hbody.inc and Playable Eileen's own Room 302 body, which hide and show it (also after our tick);
// Playable Eileen's weapon object, which hides and shows the rigid weapon. v3.87 set the bits once a tick, before all of
// them: what they made or showed was drawn until the next tick.
// Now the bits are only lent: taken right before the actors are drawn (InvHold, 0x52AEB5: every picture of the world goes
// through it: play, the photo of a pause, the menu's living picture), and given back before the game's next step
// (InvRelease, the tick), so every writer works on the true word and "off" gives back exactly what we took.
#ifndef INVBODY_SIM_H
#define INVBODY_SIM_H

#define INV_WORD 0xE4   // the model's flags
#define INV_FILE 0xB4   // the model file it was made from (0 after ModelFree 0x55C2D0)
#define INV_BITS 6      // 2 = no shadow, 4 = not drawn

typedef struct { unsigned char *m; const void *file; unsigned short took; } InvSlot;  // took: the bits that were clear and are set by us

static void InvHold(InvSlot *s, unsigned char *m)  // hidden from here on (again and again: cheap); m NULL = there is none
{
    unsigned short *f, miss;
    const void *file;
    if (!m) {
        s->m = 0;
        return;
    }
    f = (unsigned short *)(m + INV_WORD), file = *(const void **)(m + INV_FILE);
    if (s->m != m || s->file != file) s->m = m, s->file = file, s->took = 0;  // another model: what we took is gone with the old one
    miss = (unsigned short)(~*f & INV_BITS);
    if (miss) s->took |= miss, *f |= miss;
}
static void InvRelease(InvSlot *s, unsigned char *m)  // the true word again (the same model only)
{
    if (m && m == s->m && s->file == *(const void **)(m + INV_FILE)) *(unsigned short *)(m + INV_WORD) &= (unsigned short)~s->took;
    s->m = 0, s->file = 0, s->took = 0;
}
// the tick, right before the game's step: 1 = give the bits back for this step (its draws take them again). Only while the
// world runs (phase 0: writers, then draws) and only when the draw's hook has been seen to run; else they stay (as v3.87)
static int InvLend(int phase, int hookSeen) { return phase == 0 && hookSeen; }
#endif
