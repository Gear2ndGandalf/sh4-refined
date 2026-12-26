// wake_flags.h - v3.88 MERGE: the one list of story flags that mean "the opening nightmare in Room 302 is over".
// 5E2 = Henry has woken up (cut-scene 4A sets it, nothing clears it). The others come later in the story (the hole, a world or the hospital done): a
// journey out of the nightmare, possible before v3.88, leaves 5E2 clear for good in that save, and it must count as awake all the same.
// Used by menucheat_sim.h McAsleep (no journey yet) and hbody_sim.h HyJoseph (no first-person body): both ask the same question.
#ifndef WAKE_FLAGS_H
#define WAKE_FLAGS_H
static const unsigned short kWakeFlag[] = { 0x5E2, 0x5E9, 0x5EC, 0x5EE, 0x13B, 0x20A, 0x2CE, 0x38F, 0x46A, 0x51F };
#define WAKE_FLAG_N ((int)(sizeof kWakeFlag / sizeof kWakeFlag[0]))
#endif
