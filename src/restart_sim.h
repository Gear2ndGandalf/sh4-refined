// v3.69 fix 2 (WL-P2-002 / audit D3, audit D2): the game-restart watch. A restart is a New Game, a Load Game (the title's or the in-game
// menu's), a Quick Load or a Continue after a death: the game builds a new world from a save image or from scratch. Pure rule
// (test\restart_sim_test.c); randomizer.inc RsTick feeds it from the 0x4EF982 dispatcher tick and counts a generation: a consumer
// (the bathroom's weapon, the cheats' written-once values) compares its own copy of the generation and starts afresh when it moved.
// Signals, as Supply Drops' roll seed uses them (drops.inc DropSeedStep): the world-reset hook's flag (enemies.inc 0x419830), the rising edge
// of "a load is in progress" ([0xFD5A74] set or Refined's quick load), and the game time going back or jumping ahead more than RS_JUMP ticks (it grows by
// one a dispatcher tick, whatever the menus do). The restart is reported on the first GAMEPLAY tick after the signal, when the new
// world's globals are in place and the save image has been applied.
#ifndef SH4_RESTART_SIM_H
#define SH4_RESTART_SIM_H
#define RS_JUMP 2
typedef struct { int have, lastTime, wasLoading, pending; } RsWatch;
// one dispatcher tick: returns 1 on the first playing tick after a restart signal (the watch then waits for the next one)
static int RsStep(RsWatch *w, int time, int loading, int worldReset, int playing)
{
    if (worldReset) w->pending = 1;
    if (loading && !w->wasLoading) w->pending = 1;
    w->wasLoading = loading != 0;
    if (w->have && (time < w->lastTime || time - w->lastTime > RS_JUMP)) w->pending = 1;
    w->have = 1;
    w->lastTime = time;
    if (!w->pending || !playing) return 0;
    w->pending = 0;
    return 1;
}
#endif
