// v3.106.0 CHP: chpwalk_test's stand-in for the window (chpwin.inc): keeps the last input chances.inc handed over, and its page.
#include "../src/chpwin_sim.h"
static ChpWinIn g_chpStubIn;    // the last input
static int g_chpStubLp = -1;    // its page, -1 = off
static void ChpWinSet(const ChpWinIn *in, int lp) { g_chpStubIn = *in, g_chpStubLp = lp; }
static void ChpWinOff(void) { g_chpStubLp = -1; }
