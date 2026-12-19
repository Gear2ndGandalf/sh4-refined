// v3.81 R2: test of Gameplay > Combat > Difficulty's pure logic: src\difficulty_sim.h (parse, clamp, grey states, the pick,
// apply only on Enter, the stale pick dropped). Build: test\build_difficulty_test.cmd
#include <stdio.h>
#include <string.h>
#include "..\src\difficulty_sim.h"
static int fails, checks;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)
int main(void)
{
    DifState s;
    int raw, w, idx, a, l, r, e, g, t;
    // parse / clamp: only the game's own 1..3, both ways
    for (raw = -5; raw <= 10; ++raw) {
        CHECK(DifIdxOfGame(raw) == (raw >= 1 && raw <= 3 ? raw - 1 : -1));
        if (DifIdxOfGame(raw) >= 0) CHECK(DifGameOfIdx(DifIdxOfGame(raw)) == raw);
    }
    for (idx = -3; idx <= 5; ++idx) CHECK(DifGameOfIdx(idx) == (idx >= 0 && idx <= 2 ? idx + 1 : 0));
    CHECK(DifIdxOfGame(0) < 0 && DifIdxOfGame(4) < 0);  // the debug levels 0 / 4 of some tables: never shown, never written

    // grey states: outside a game, odd value, faulted
    DifInit(&s);
    CHECK(DifGrey(&s, 0, 2) && !DifGrey(&s, 1, 2) && DifGrey(&s, 1, 0) && DifGrey(&s, 1, 4));
    CHECK(DifLine(&s, 0, 2, 100, &idx) == DIFL_GREY && idx == -1);
    CHECK(DifLine(&s, 1, 7, 100, &idx) == DIFL_ODD);
    CHECK(DifLine(&s, 1, 3, 100, &idx) == DIFL_NOW);
    CHECK(DifShown(&s, 1, 3, 100) == 2 && DifShown(&s, 0, 1, 100) == 0 && DifShown(&s, 0, 9, 100) == 1);
    CHECK(DifInput(&s, 0, 2, 110, 0, 1, 0, &w) == DIFA_BUZZ && w == 0 && s.pick == -1);  // grey: a press buzzes, no pick
    CHECK(DifInput(&s, 1, 0, 110, 0, 0, 1, &w) == DIFA_BUZZ && w == 0);
    CHECK(DifInput(&s, 0, 2, 110, 0, 0, 0, &w) == DIFA_NONE);
    s.faulted = 1;
    CHECK(DifGrey(&s, 1, 2) && DifLine(&s, 1, 2, 120, &idx) == DIFL_FAULT && DifInput(&s, 1, 2, 120, 1, 0, 0, &w) == DIFA_BUZZ && w == 0);

    // pick only shows; Enter applies; Enter on the level in force does nothing
    DifInit(&s);
    CHECK(DifInput(&s, 1, 2, 1000, 0, 1, 0, &w) == DIFA_PICK && w == 0 && s.pick == 2);   // Normal -> Hard picked
    CHECK(DifShown(&s, 1, 2, 1010) == 2);
    CHECK(DifLine(&s, 1, 2, 1020, &idx) == DIFL_PRESS && idx == 2);
    CHECK(DifInput(&s, 1, 2, 1030, 0, 0, 0, &w) == DIFA_NONE && w == 0 && s.pick == 2);   // idle frames: nothing written
    CHECK(DifInput(&s, 1, 2, 1040, 0, 0, 1, &w) == DIFA_APPLY && w == 3 && s.pick == -1); // Enter: write 3
    CHECK(DifLine(&s, 1, 3, 1050, &idx) == DIFL_NOW && DifShown(&s, 1, 3, 1050) == 2);
    CHECK(DifInput(&s, 1, 3, 1060, 0, 0, 1, &w) == DIFA_NONE && w == 0);                  // Enter again: nothing
    CHECK(DifInput(&s, 1, 3, 1070, 0, 1, 0, &w) == DIFA_PICK && s.pick == 0);             // wraps Hard -> Easy
    CHECK(DifInput(&s, 1, 3, 1080, 1, 0, 0, &w) == DIFA_PICK && s.pick == 2);             // back to Hard (= in force)
    CHECK(DifLine(&s, 1, 3, 1090, &idx) == DIFL_NOW);                                     // picking the level in force: no prompt
    CHECK(DifInput(&s, 1, 3, 1100, 0, 0, 1, &w) == DIFA_NONE && w == 0 && s.pick == -1);
    CHECK(DifInput(&s, 1, 1, 1110, 1, 0, 0, &w) == DIFA_PICK && s.pick == 2);             // Easy, Left wraps to Hard
    CHECK(DifInput(&s, 1, 1, 1120, 1, 1, 1, &w) == DIFA_PICK && s.pick == 1);             // arrow + confirm together: the arrow

    // stale picks dropped: the cursor left (no focus call), the game's level changed (a load), leaving the game
    DifInit(&s);
    DifInput(&s, 1, 2, 5000, 1, 0, 0, &w);
    CHECK(s.pick == 0 && DifShown(&s, 1, 2, 5000 + DIF_FOCUS_MS) == 0);
    CHECK(DifShown(&s, 1, 2, 5001 + DIF_FOCUS_MS) == 1 && s.pick == -1);                  // cursor gone: the game's level again
    CHECK(DifInput(&s, 1, 2, 9000, 0, 0, 1, &w) == DIFA_NONE && w == 0);                  // and Enter later writes nothing
    DifInput(&s, 1, 2, 9100, 1, 0, 0, &w);
    CHECK(DifShown(&s, 1, 3, 9110) == 2 && s.pick == -1);                                 // a save loaded with Hard: pick gone
    DifInput(&s, 1, 2, 9200, 0, 1, 0, &w);
    CHECK(DifLine(&s, 0, 2, 9210, &idx) == DIFL_GREY && s.pick == -1);                    // back at the title: gone
    CHECK(DifInput(&s, 1, 2, 9220, 0, 0, 1, &w) == DIFA_NONE && w == 0);
    // tick wrap-around (GetTickCount after 49.7 days)
    DifInit(&s);
    DifInput(&s, 1, 2, 0xFFFFFF00u, 0, 1, 0, &w);
    CHECK(DifInput(&s, 1, 2, 0x00000010u, 0, 0, 1, &w) == DIFA_APPLY && w == 3);

    // exhaustive: no input sequence ever asks to write a value outside 1..3, or writes without Enter
    for (raw = -1; raw <= 5; ++raw)
        for (g = 0; g < 2; ++g)
            for (t = 0; t < 64; ++t) {
                DifInit(&s);
                for (a = 0; a < 6; ++a) {
                    const int k = (t >> a) & 1 ? (a % 3) : 3;
                    l = k == 0, r = k == 1, e = k == 2;
                    {
                        const int act = DifInput(&s, g, raw, 100u * (unsigned)a, l, r, e, &w);
                        CHECK(act != DIFA_APPLY || (e && !l && !r && w >= 1 && w <= 3 && w != raw));
                        CHECK(act == DIFA_APPLY || w == 0);
                        CHECK(!(act == DIFA_PICK || act == DIFA_APPLY) || (g && raw >= 1 && raw <= 3));
                    }
                }
            }
    printf("difficulty_test: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
