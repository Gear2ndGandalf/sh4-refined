// v3.116.0 STICK: the pure rules of stickfix.inc (test\stickfix_test.c). The game turns a pad's axis (-1000 .. 1000) into a press past 300 to either
// side (AxisEvent 0x406F50) and lets go of a side only when the axis is seen between the two.
#ifndef STICKFIX_SIM_H
#define STICKFIX_SIM_H
#define SF_BAND 300
#define R3_STICK 64u              // SH4R_Room302's offer bit: SH4 Refined mends it, for both persons and every room (taken back when 0x406F50 is another's on the first game tick)

// 1 = the axis went from one side to the other between two polls: the old side must be let go first
static int SfCrossed(long last, long now)
{
    return (last > 0 && now < -SF_BAND) || (last < 0 && now > SF_BAND);
}

// Who repairs it. Without Playable Eileen: ours, at the start. With her (any version: v1.59.0 still brings her own and does not know the bit): nothing is
// written at the start, for she would find a changed byte; the bit is offered (from the start of the dll on: her Init runs before ours), and on the first game tick ours goes in when she left the place as it was.
enum { SF_NO, SF_IN, SF_WAIT };
static int SfDecideRule(int stock, int pe, int atTick)
{
    if (!atTick && pe) return SF_WAIT;
    return stock ? SF_IN : SF_NO;
}
#endif
