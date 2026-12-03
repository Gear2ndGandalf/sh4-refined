// v3.70.1 P1 HAUNT60: the pure rules of the Room 302 haunting gate (test\haunt701_test.c).
// H7Kind: which gate kind a task of the kGateFn table gets. A GK_HAUNT row follows only the hidden [Window] HauntRate (not
// EntityGate / CompanionGate); monster and companion rows follow their own ini as before. sh4windowmod.c defines GK_* from H7_*.
// H7CountStep: what the draw callbacks add where the stock code did `inc` (sofa fade-in, picture fade): the gate tick (0 / 1).
#ifndef HAUNT701_SIM_H
#define HAUNT701_SIM_H
#define H7_NONE 0
#define H7_MONSTER 1
#define H7_COMPANION 2
#define H7_HAUNT 3
static int H7Kind(int tableKind, int gateIni, int compIni, int hauntOn)
{
    if (tableKind == H7_HAUNT) return hauntOn ? H7_HAUNT : H7_NONE;
    if (tableKind == H7_COMPANION) return compIni ? H7_COMPANION : H7_NONE;
    if (tableKind == H7_MONSTER) return gateIni ? H7_MONSTER : H7_NONE;
    return H7_NONE;
}
static int H7CountStep(int rate, int accIn, int *accOut)  // the 30 Hz accumulator of GateAdvance: 1 on a gate frame
{
    int tick;
    if (rate <= 30 || rate > 1000) { *accOut = 0; return 1; }
    accIn += 30;
    tick = accIn >= rate;
    if (tick) accIn -= rate;
    *accOut = accIn;
    return tick;
}
#endif
