// v3.91 ORDER (the user, 2026-12-25): Off / None first, then in between, then full. SHOWN order only: the stored value and
// the ini word of a row never change. Each turns a stored value into its place on screen and back (its own inverse).
// Pure (test\offfirst_test.c).
#ifndef OFFFIRST_SIM_H
#define OFFFIRST_SIM_H
static int OfSubEdge(int v) { return v == 0 ? 1 : v == 1 ? 0 : v; }  // None, Shadow, Outline, Both (stored: Shadow 0, None 1)
static int OfCurse(int v) { return v == 1 ? 2 : v == 2 ? 1 : v; }    // Off, With Curse, Always (stored: Always 1, With Curse 2)
static int OfFlip(int v, int n) { return n - 1 - v; }                // Cutscene Filter, Weapon Limits, Pursuit: end to end
#endif
