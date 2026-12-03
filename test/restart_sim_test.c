// v3.69 fix 2: restart_sim.h native test: the game-restart watch (New Game / Load Game / Quick Load / Continue) used by the story nets
// (g_rzBathItem reset) and the cheats (a written-once value is written again).
#include <stdio.h>
#include "../src/restart_sim.h"
static int g_fail, g_n;
#define CHECK(ok, what) do { ++g_n; if (!(ok)) { ++g_fail; printf("FAIL  %s\n", what); } } while (0)
int main(void)
{
    RsWatch w = { 0, 0, 0, 0 };
    int t, r, n;
    // plain play: time grows by one a tick, no signal: never a restart (the very first tick has no history)
    for (t = 100, n = 0; t < 400; ++t) n += RsStep(&w, t, 0, 0, 1);
    CHECK(n == 0, "steady play: no restart");
    // a world reset (New Game / the title's Load): reported on the first playing tick after, once
    r = RsStep(&w, 400, 0, 1, 0);
    CHECK(r == 0, "the reset signal while not playing (menus / loading): not yet");
    r = RsStep(&w, 401, 0, 0, 0);
    CHECK(r == 0, "still not playing: not yet");
    r = RsStep(&w, 402, 0, 0, 1);
    CHECK(r == 1, "the first playing tick after the world reset: one restart");
    r = RsStep(&w, 403, 0, 0, 1);
    CHECK(r == 0, "and only once");
    // a Quick Load: the loading flag rises (Refined's g_qsLoading), the world start clears it, play resumes
    r = RsStep(&w, 404, 1, 0, 0);
    CHECK(r == 0, "quick load starting: not yet");
    r = RsStep(&w, 405, 1, 0, 0);
    CHECK(r == 0, "loading: not yet");
    r = RsStep(&w, 406, 0, 0, 1);
    CHECK(r == 1, "quick load done, gameplay: one restart");
    r = RsStep(&w, 407, 0, 0, 1);
    CHECK(r == 0, "no second");
    // Load Game of a save with another game time (backwards / far ahead): even with no other signal
    r = RsStep(&w, 50, 0, 0, 1);
    CHECK(r == 1, "the game time went back (a load of an older save): restart");
    r = RsStep(&w, 51, 0, 0, 1);
    CHECK(r == 0, "steady again");
    r = RsStep(&w, 5000, 0, 0, 1);
    CHECK(r == 1, "the game time jumped ahead (a load of a later save): restart");
    r = RsStep(&w, 5000 + RS_JUMP, 0, 0, 1);
    CHECK(r == 0, "a step of RS_JUMP ticks is not a restart");
    r = RsStep(&w, 5000 + RS_JUMP + RS_JUMP + 1, 0, 0, 1);
    CHECK(r == 1, "a step of more than RS_JUMP ticks is");
    // a Continue after a death: the title / load flow raises the loading flag again
    r = RsStep(&w, 6000, 0, 0, 0);
    CHECK(r == 1 || r == 0, "(the time jump is held until play)");
    r = RsStep(&w, 6001, 0, 0, 1);
    CHECK(r == 1, "the jump signalled during menus is reported at the first playing tick");
    // two signals before play (reset + loading): one restart
    r = RsStep(&w, 6002, 1, 1, 0);
    r += RsStep(&w, 6003, 0, 0, 0);
    r += RsStep(&w, 6004, 0, 0, 1);
    CHECK(r == 1, "a reset and a load before play: one restart");
    // a restart signalled on a playing tick is reported at once
    r = RsStep(&w, 6005, 0, 1, 1);
    CHECK(r == 1, "a signal on a playing tick: reported at once");
    // loading flag still high on the first call: a rising edge (no history needed)
    {
        RsWatch v = { 0, 0, 0, 0 };
        CHECK(RsStep(&v, 10, 1, 0, 1) == 1, "the very first tick with a load in progress");
    }
    printf("restart_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
