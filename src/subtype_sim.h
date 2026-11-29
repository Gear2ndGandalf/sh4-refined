// v3.61 FR361: the Typewriter's pace (subtitles.inc; test\fr361_test.c). Pure: the callers pass the game's values in.
// USER_FEEDBACK_v360 Issue 3: "Make type writer in subtitles faster since we do not always get to see the whole message
// sometimes." Decision: each line is typed much faster, the whole line shown by about a third of its time on screen at
// the latest, never slower than v3.21 - v3.60 (14 letters a second), the same at every frame rate (the clock is real
// seconds, the game's pause-aware subtitle clock).
// * The line's time on screen comes from the game: a cut-scene line from the scene's subtitle table (0x650B48: rows
//   {bits: scene id 0..9, bank 10..15, line 16..25, flag 26; frames: start 0..15, end 16..31}, 30 Hz stream frames
//   counted from the scene's start, TextSubtitleTableRead 0x509890), a gameplay voice line from its voice list
//   (EventVoiceLine {short bank, short id, float seconds}, the list at [0xFD1A94], the line [0xFD1A98]).
// * Unknown (a movie, a message box): the speech pace of the game's own lines (about 15 letters a second, at least
//   1.5 s), so a line is still whole by a third of the time it would be spoken.
#ifndef SUBTYPE_SIM_H
#define SUBTYPE_SIM_H

#define SUBT_MIN_RATE 14.0f    // letters a second: v3.21 - v3.60 (never slower)
#define SUBT_MAX_RATE 400.0f   // a bound (a 1-frame line)
#define SUBT_SHARE 3.0f        // the whole line by 1 / 3 of its time on screen
#define SUBT_EST_PACE 15.0f    // unknown time on screen: n / 15 s ...
#define SUBT_EST_MIN 1.5f      // ... at least 1.5 s
#define SUBT_DUR_MIN 0.2f      // a time on screen out of [0.2, 120] s is no time (unknown)
#define SUBT_DUR_MAX 120.0f

// letters a second for a line of n glyphs shown durS seconds (<= 0: unknown)
static float SubTypeRate(int n, float durS)
{
    float r;
    if (n <= 0) return SUBT_MIN_RATE;
    if (!(durS >= SUBT_DUR_MIN && durS <= SUBT_DUR_MAX)) {
        durS = (float)n / SUBT_EST_PACE;
        if (durS < SUBT_EST_MIN) durS = SUBT_EST_MIN;
    }
    r = SUBT_SHARE * (float)n / durS;
    return r < SUBT_MIN_RATE ? SUBT_MIN_RATE : r > SUBT_MAX_RATE ? SUBT_MAX_RATE : r;
}

// The time on screen of the cut-scene line that started at stream frame `frame` (gCutscene.frame, from the scene's
// start) of scene `id`: the row of this scene whose start is the latest at or before the frame (half a frame of slack)
// and whose end is still ahead. rows = the table's {bits, frames} pairs, ended by a row with no scene id; max = a bound.
// Returns seconds, 0 = no row.
static float SubCutLineDur(const unsigned *rows, int max, int id, float frame)
{
    int i, bestS = -1, bestE = 0;
    if (!rows || id <= 0) return 0.0f;
    for (i = 0; i < max && (rows[2 * i] & 0x3FF); ++i) {
        const int s = (int)(rows[2 * i + 1] & 0xFFFF), e = (int)(rows[2 * i + 1] >> 16);
        if ((int)(rows[2 * i] & 0x3FF) != id || e <= s) continue;
        if ((float)s <= frame + 0.5f && frame < (float)e && s > bestS) bestS = s, bestE = e;
    }
    return bestS < 0 ? 0.0f : (float)(bestE - bestS) / 30.0f;
}
#endif
