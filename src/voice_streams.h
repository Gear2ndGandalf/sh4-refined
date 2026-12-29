// v3.94.0 VOICE: the streams (demo\*.sh4) that hold SPEECH and nothing else: Sound > Voice Volume lowers these too.
// A stream is told by the id the game gives its channel (SndVoiceCh +0x1C, SndMgr::SoundBankIdLookupB 0x40C990 `sample`):
// bgm.sh4 = the entry, se.sh4 = 10000 + the entry, a world's own pack = its base + the entry (rl.sh4: 100000). The world packs'
// moved entries are empty in their own pack, and the GOG build asks bgm.sh4 / se.sh4 straight away (MainIsSdBinOff 0x414190 is
// always 1; its table 0x60B580 never matches), so one number names a sound however it was asked for.  // v3.99.0 VOICE: corrected
// How the list was made: every entry of bgm.sh4 and se.sh4 and every scene's stream was decoded and measured (level in the
// pauses, left against right, pitch, spectrogram beside the subtitle times); nothing was taken from a name.
// Left alone on purpose, because the same track also holds music, noise or effects:
//   (v3.99.0 VOICE: looked at again for the wish "cut-scene dialogue": a scene has one sound stream, so its speech cannot be lowered
//   without its music and noises. The scenes: 1 2 3 5 6 8 12 14 17 18 19 21-30 32 33 35 36 37 39 41 42 44 45 49 50 52 54 57 58 59 61
//   63 65 69 72-77 79 101 315 317. Which stream a scene plays is checked against the exe's tables by test\scenevoice_test.c.)
//   the full cut-scenes (50 with subtitles: one mixed track each, speech over music, steps or room noise) and all 14 films (the
//   same, one track); the two radio pieces under static (60, 61); the telephone (10216, 10219: clicks and tones; 260: line noise); the voices behind the peephole (10100:
//   room noise); the calls over the station's speakers (259: ends in feedback and a crash); four talks in the rooms
//   (202, 204: rustling, knocks; 258: blows); the singing ghost (10109: an enemy, not speech). 249 / 250: nobody plays them.
#ifndef VOICE_STREAMS_H
#define VOICE_STREAMS_H

typedef struct { int lo, hi; } SndIdRange;
static const SndIdRange kSndVoiceStreams[] = {  // sorted, no overlap (test\sound_sim_test.c)
    { 47, 56 },          // Room 302's radio: weather, news, the advert
    { 64, 189 },         // Eileen's lines while she walks with him (calls, pain, story, possessed)
    { 191, 193 },        // talks in the rooms: scenes 304 .. 306
    { 195, 196 },        // scenes 308, 309
    { 198, 201 },        // scenes 311 .. 314
    { 205, 209 },        // scenes 300 .. 302, 323, 324
    { 211, 212 },        // scenes 319, 320
    { 214, 248 },        // the walking man; the diary read aloud
    { 251, 257 },        // the whispers in the walls; the child's voice in the Apartment World
    { 10110, 10111 },    // the cassette; the child's voice again
    { 100079, 100079 },  // scene 83: the radio alone
    { 100081, 100081 },  // scene 86: the radio alone
};
#define SND_VOICE_STREAMS_N ((int)(sizeof kSndVoiceStreams / sizeof kSndVoiceStreams[0]))

// v3.102.0 VOX: a CUTSCENE's one track follows Voice Volume as a whole, music and noises with it (the user, 2026-12-28), and no
// longer Music Volume (sndscene.inc). Every cutscene, also one without subtitles: no lines does not mean no voices (scenes 83 and
// 86, film 10), and two cutscenes in a row must not jump in loudness.
//   full scenes: an entry of the world's own pack, the game's sound numbers below 10000 = stream ids from 20000 up (only a scene
//   asks for one); the talks in the rooms: the rows of the game's table 0x650A90, all of them bgm.sh4 entries (the game's 30000 +
//   the entry). test\scenevoice_test.c compares both with the stock exe's tables.
#define SND_WORLD_PACKS 20000  // stream ids from here up: a world's own pack (SoundGetDemoBankOffset 0x40C300)
static const SndIdRange kSndSceneTalks[] = {  // bgm.sh4 entries, sorted, no overlap
    { 191, 193 }, { 195, 196 }, { 198, 202 }, { 204, 209 }, { 211, 212 }, { 258, 258 },
};
#define SND_SCENE_TALKS_N ((int)(sizeof kSndSceneTalks / sizeof kSndSceneTalks[0]))
// The films movie\m_NN.pac, by number: 1 = Voice Volume. 2 .. 5 (the endings) have subtitled speech. The others were judged by a
// spectrogram, nobody listened: 0, 10 and 13 show voices without subtitles; 7, 8, 9, 11 and 12 show noises and go with the
// cutscenes; 1 and 6 (the credits) show music alone and stay with Music Volume.
#define SND_FILMS 14
static const unsigned char kSndFilmVoice[SND_FILMS] = { 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1 };

#endif
