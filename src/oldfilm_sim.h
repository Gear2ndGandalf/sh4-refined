// v3.77.0: Old Film's slow brightness drift (staging\v377\NOTES_F.md section 2). Pure C: test\oldfilm_test.c includes this file;
// screenfx.inc's FxConsts calls it. The v3.76 look added a NEW random value to every pixel EVERY 30 Hz tick (a +-0.035 pulse);
// this is value noise (smoothstep between two lattice values) on a lattice of `hz` per second: smooth, no step faster than a swell,
// and a pure function of the tick (no rand() state, so a paused or stock preview shows the same calm look).
#ifndef OLDFILM_SIM_H
#define OLDFILM_SIM_H
#include <math.h>

typedef float (*OfRndFn)(unsigned long);   // 0..1 hash of a number (screenfx.inc passes FxRnd; DWORD is unsigned long)

// tick = the 30 Hz clock; the result is -1..1 (multiply by the amplitude)
static float OfDrift(unsigned long tick, float hz, OfRndFn rnd)
{
    const float x = (float)tick * (hz / 30.0f), fi = floorf(x), f = x - fi, s = f * f * (3.0f - 2.0f * f);
    const unsigned long i0 = (unsigned long)fi;
    const float a = rnd(i0 * 0x51ED27ul + 11ul) * 2.0f - 1.0f, b = rnd((i0 + 1ul) * 0x51ED27ul + 11ul) * 2.0f - 1.0f;
    return a + (b - a) * s;
}
#endif
