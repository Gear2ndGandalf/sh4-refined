// obscure_sim.h - v3.83 OV: Gameplay > Enemies > Obscure Victims, the pure part (obscure.inc does the game reads; test\obscure_sim_test.c).
// The hide decision for one draw: hidden only while the row is On, in play or the pause (phase 0xFD5C20 == 0 / 2; a cut-scene
// draws them as the game does), for a victim type 0x0B..0x0F (veil_sim.h LvVeiledType: victims, Cynthia, Jasper, Andrew,
// Richard; not Walter 0x10, not the Patient 0x11 that shares Richard's code) that is either an enemy actor ghost (ThermClassify
// class 2, GVK_ACTOR, its work's own type agrees) or the arriving placeholder (task update 0x486030, same rule as the veil).
// Anything unknown (a faulted read: phase < 0) shows the ghost: the game's own draw is the fail-closed answer.
#ifndef OBSCURE_SIM_H
#define OBSCURE_SIM_H

#define OB_PH_FAULT (-1)   // the phase could not be read

// The ini word (Off / On, also 0 / 1, No / Yes, case-insensitive): 1 = On, 0 = Off; *known = 0 for an empty or unknown word (Off)
static int ObIeq(const char *a, const char *b)  // ASCII case-insensitive equality
{
    for (;; ++a, ++b) {
        const char x = (char)(*a >= 'A' && *a <= 'Z' ? *a + 32 : *a), y = (char)(*b >= 'A' && *b <= 'Z' ? *b + 32 : *b);
        if (x != y) return 0;
        if (!x) return 1;
    }
}
static int ObOfText(const char *s, int *known)
{
    static const char *const kOff[] = { "Off", "0", "No" }, *const kOn[] = { "On", "1", "Yes" };
    int i;
    if (known) *known = 0;
    if (!s || !s[0]) return 0;
    for (i = 0; i < 3; ++i) {
        if (ObIeq(s, kOff[i])) { if (known) *known = 1; return 0; }
        if (ObIeq(s, kOn[i])) { if (known) *known = 1; return 1; }
    }
    return 0;
}

static int ObVictimType(int type) { return type >= 0x0B && type <= 0x0F; }

// on: the row; phase: *(int *)0xFD5C20 (OB_PH_FAULT = unread); type: task+0x414; workTypeOk: the work's +0x20 short == type
// (a valid work pointer); cls / actor: ThermClassify's class and kind == GVK_ACTOR; placeholder: task+0x404 == 0x486030.
// 1 = skip this draw (and every cue of it).
static int ObHideDecide(int on, int phase, int type, int workTypeOk, int cls, int actor, int placeholder)
{
    if (!on) return 0;
    if (phase != 0 && phase != 2) return 0;  // a cut-scene / event / unread phase: the game's draw
    if (!ObVictimType(type) || !workTypeOk) return 0;
    if (placeholder) return 1;
    return cls == 2 && actor;
}

#endif
