// v3.62 FR362: pure logic of the drawn height's follow on stairs (true60_final.inc hkStrRunK; test\fr362_test.c).
// No game addresses here: the callers pass the game's values in.
//
// PlayerRoomTaskUpdate 0x534AE0 (outside rooms 7:8 and 2:0D, decomp src/player/pl_534590.c) moves the drawn height
// draw_pos.y toward the collision height pos.y each tick:
//   k = run x forward (0x534E78; the game: 1 while grabbed or in state 0x15)
//   step = dt x (k + 1) x 280 (0x534E81..0x534E96, dt = 1 / rate from 0x55AE60)
//   gap = pos.y - draw.y: |gap| under step or over 100 -> draw.y = pos.y (a snap), else draw.y moves one step toward pos.y.
// forward is a per-TICK amount (the builders 0x52FF52 / 0x52F222: amount x dt x 30), so at N it is 30 / N of the stock and
// so is k: a full run follows at 560 u/s at 30, 420 / 350 / 327 u/s at 60 / 120 / 180 (v3.61). StrRunK puts the rate back.
#ifndef STAIRSRUN_SIM_H
#define STAIRSRUN_SIM_H
#include <math.h>

#define STR_SPEED 280.0f  // u/s of the follow at k = 0 (0x5BF7C8)
#define STR_SNAP 100.0f   // a gap over this snaps (0x5B7E0C)

// k of the follow: run x forward as the game has it (fixed = 0, v3.61), or x rate / 30 (fixed = 1, the cave: exactly the
// stock product at 30, since 30 / 30 is 1)
static float StrRunK(float run, float forwardTick, int rate, int fixed)
{
    const float k = run * forwardTick;
    if (!fixed || rate <= 0) return k;
    return k * ((float)rate / 30.0f);
}
// one tick of the game's follow (dt = 1 / rate); *snapped = 1 when the gap was over STR_SNAP (the pop)
static float StrFollowTick(float drawY, float posY, float k, float dt, int *snapped)
{
    const float step = dt * ((k + 1.0f) * STR_SPEED), gap = posY - drawY, a = fabsf(gap);
    if (snapped) *snapped = 0;
    if (!(a < step) && !(a > STR_SNAP)) return drawY < posY ? drawY + step : drawY - step;  // NaN moves, as the exe's jnp
    if (a > STR_SNAP && snapped) *snapped = 1;
    return posY;
}
#endif
