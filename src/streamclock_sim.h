// v3.63.3 RD3633: pure logic of the stream clock that Room 302's radio is timed by (true60_final.inc hkRdClock;
// test\rd3633_test.c). No game addresses are read here: the callers pass the game's values in.
//
// The sound manager's per-tick update SndMgr::FrameUpdate 0x410700 (decomp src/sound/sndmgr_40c0c0.cpp) counts, for each
// of the two stream kinds, recLevel[kind] (0xEC5510 + 4 x kind) up by ONE a tick while the kind's stream plays
// (`inc dword ptr [edx]` at 0x410939), holds it while it is paused and zeroes it while the kind has no stream (0x410941).
// The getter 0x40D390 turns it into hundredths of a second as level x 100 / 30 (a 30 Hz tick), and
// func_0056C2D0 -> EvVoiceAmbSync 0x4D9D70 seeks the radio's subtitle sequence to that time (EventVoiceSeek 0x4D2040);
// once the time passes the sequence's last line the sequence ends and its stream is faded out (SndStreamStop fade 7).
// At a true rate N the level counts N ticks a second, so the clock runs N / 30 times too fast and the broadcast stops
// after 30 / N of its length (5 s of a 30 s broadcast at 180). RdClockStep keeps the level in 30 Hz ticks of real time:
// each tick adds 30 / rate of one through a remainder kept in RD_UNIT parts of a 30 Hz tick (a unit that does not change
// with the rate, so a rate switch in the middle of a tick keeps the part counted): exact for every rate that divides
// 30 x RD_UNIT = 151200 (30, 60, 90, 100, 120, 144, 180, 240 ...), within half a part a tick for any other.
#ifndef STREAMCLOCK_SIM_H
#define STREAMCLOCK_SIM_H

#define RD_RATE_MIN 30    // a rate below this (or none) counts as the stock 30: one level a tick
#define RD_RATE_MAX 1000  // a rate above this is not a game rate: the stock step too
#define RD_UNIT 5040      // parts of a 30 Hz tick in the remainder

// The parts of a 30 Hz tick that one tick at rate is (RD_UNIT at 30 and for a rate out of range: the stock tick)
static int RdClockParts(int rate)
{
    if (rate < RD_RATE_MIN || rate > RD_RATE_MAX) rate = RD_RATE_MIN;
    return (30 * RD_UNIT + rate / 2) / rate;
}
// One tick of a playing stream kind. level = recLevel[kind] before the tick, *acc = the kind's remainder (0 <= *acc <
// RD_UNIT between ticks), rate = the tick rate in force ([0x5D5248]: the ticks of this second). Returns the new level.
// At 30 (and for a rate out of range) it is the stock `inc`: level + 1, *acc 0.
static int RdClockStep(int level, int *acc, int rate)
{
    if (*acc < 0 || *acc >= RD_UNIT) *acc = 0;  // never seen; a bad remainder only drops a part of a tick
    *acc += RdClockParts(rate);
    if (*acc >= RD_UNIT) {  // one step is at most RD_UNIT parts: at most one 30 Hz tick a tick
        *acc -= RD_UNIT;
        ++level;
    }
    return level;
}
// The tick of a kind that is not playing: state 0 (no stream of that kind; the game zeroes its level) starts the
// remainder anew; state 2 (paused, or another state) holds it, as the game holds the level.
static void RdClockIdle(int *acc, int state)
{
    if (state == 0) *acc = 0;
}
// The time the game reads (0x40D390, then func_0056C2D0's x 0.01): level x 100 / 30 in integers (truncated), seconds
static float RdClockSeconds(int level)
{
    return (float)(level * 100 / 30) * 0.01f;
}
#endif
