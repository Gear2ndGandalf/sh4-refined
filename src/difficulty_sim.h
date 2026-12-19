// difficulty_sim.h - v3.81 R2: the pure logic of Gameplay > Combat > Difficulty (difficulty.inc reads / writes the game).
// The game's level: int gGame.difficulty at 0xFD5A84 (state 0xFD5A60 + 0x24), 1 Easy / 2 Normal / 3 Hard; the title's list
// sets 1, 2, 3 from top to bottom (title_527a50.c D_005C5B44), DifficultySet 0x4F7620 clamps anything else to 2. Some
// readers index tables 0..4 (0x46C3C0), but the game itself only ever stores 1..3: the row writes only 1..3.
// Row model: Left / Right / an arrow click pick a level (only shown, nothing written); Enter applies the picked level; a
// pick not applied is dropped when the cursor leaves the row (no description / input call for DIF_FOCUS_MS) or the
// game's level changes underneath (a save loaded). Not stored: no ini key (the level lives in the save).
// Test: test\difficulty_test.c (build_difficulty_test.cmd).
#ifndef DIFFICULTY_SIM_H
#define DIFFICULTY_SIM_H

#define DIF_LEVELS 3
#define DIF_FOCUS_MS 400u  // the description is drawn every frame for the cursor row only: a longer gap = the cursor left

// the row's value index (0 Easy, 1 Normal, 2 Hard) of a game value; -1 = not one of the game's own (never shown / written)
static int DifIdxOfGame(int raw) { return raw >= 1 && raw <= 3 ? raw - 1 : -1; }
// the game value of an index; 0 = none (the caller writes nothing)
static int DifGameOfIdx(int idx) { return idx >= 0 && idx < DIF_LEVELS ? idx + 1 : 0; }

typedef struct {
    int pick;          // the picked index not applied yet, -1 = none
    int base;          // the game's index when the pick was made
    unsigned focusMs;  // the last description / input call of the row (tick)
    int faulted;       // a read / write faulted: off for the session
} DifState;

enum { DIFA_NONE, DIFA_BUZZ, DIFA_PICK, DIFA_APPLY };              // what an input frame does
enum { DIFL_GREY, DIFL_FAULT, DIFL_ODD, DIFL_PRESS, DIFL_NOW };     // which line the row shows

static void DifInit(DifState *s) { s->pick = -1; s->base = -1; s->focusMs = 0; s->faulted = 0; }

// usable: in a game (engine top mode 6), not faulted, and the game's value is one of its own
static int DifUsable(const DifState *s, int inGame, int raw) { return inGame && !s->faulted && DifIdxOfGame(raw) >= 0; }

// drops a stale pick: the cursor left the row, the game's level changed, or the row is not usable
static void DifExpire(DifState *s, int inGame, int raw, unsigned now)
{
    if (s->pick < 0) return;
    if (!DifUsable(s, inGame, raw) || DifIdxOfGame(raw) != s->base || now - s->focusMs > DIF_FOCUS_MS) s->pick = -1, s->base = -1;
}

// the index shown: the pick, else the game's level (outside a game the last value read, Normal when not one of the game's)
static int DifShown(DifState *s, int inGame, int raw, unsigned now)
{
    const int g = DifIdxOfGame(raw);
    DifExpire(s, inGame, raw, now);
    if (s->pick >= 0) return s->pick;
    return g >= 0 ? g : 1;
}

// the row's line (and *idx = the picked level for DIFL_PRESS); counts as focus
static int DifLine(DifState *s, int inGame, int raw, unsigned now, int *idx)
{
    DifExpire(s, inGame, raw, now);
    s->focusMs = now;
    *idx = -1;
    if (s->faulted) return DIFL_FAULT;
    if (!inGame) return DIFL_GREY;
    if (DifIdxOfGame(raw) < 0) return DIFL_ODD;
    if (s->pick >= 0 && s->pick != DifIdxOfGame(raw)) { *idx = s->pick; return DIFL_PRESS; }
    return DIFL_NOW;
}

// grey (inert, a press buzzes): outside a game, faulted, or the game's value not its own
static int DifGrey(const DifState *s, int inGame, int raw) { return !DifUsable(s, inGame, raw); }

// one input frame. left / right: pad or arrow click; enter: confirm alone (an arrow click that also reads as confirm counts
// as the arrow). Returns DIFA_*; *write = the game value to write for DIFA_APPLY (always 1..3), else 0.
static int DifInput(DifState *s, int inGame, int raw, unsigned now, int left, int right, int enter, int *write)
{
    const int g = DifIdxOfGame(raw);
    int cur;
    *write = 0;
    DifExpire(s, inGame, raw, now);
    s->focusMs = now;
    if (!left && !right && !enter) return DIFA_NONE;
    if (!DifUsable(s, inGame, raw)) return DIFA_BUZZ;
    cur = s->pick >= 0 ? s->pick : g;
    if (left || right) {
        s->pick = left ? (cur + DIF_LEVELS - 1) % DIF_LEVELS : (cur + 1) % DIF_LEVELS;
        s->base = g;
        return DIFA_PICK;
    }
    if (s->pick < 0 || s->pick == g) { s->pick = -1, s->base = -1; return DIFA_NONE; }  // Enter on the level in force: nothing
    *write = DifGameOfIdx(s->pick);
    s->pick = -1, s->base = -1;
    return *write ? DIFA_APPLY : DIFA_NONE;
}

#endif
