// v3.73 P1: the sound.pac entries that are VOICES (Sound > Voice Volume scales these and nothing else).
// An entry is the index into sound.pac's table (SDPA, 355 entries; the catalog 0x6019D0 maps a sound id to an entry).
// Sorted ascending and unique (test\sound_sim_test.c checks it), every entry below the pack's count (355).
// Whose voice: P = the player (Henry; with Playable Eileen her clips sit in these entries), E = Eileen's own vanilla clips.
// Sources: [R] staging\research_sound\REPORT.md section 3, row "Voice volume" (line 165); [K] the knowledge base
// SH4_MODDING_KNOWLEDGE.md section 32 (the sound id -> entry map: "Player voices", "Eileen's vanilla voices");
// [C] SH4PlayableEileen\staging\s41_voice\data\catalog_eileen.md (one row per voice entry, with the calling code).
// Playable Eileen's [Voice] pools rewrite catalog records (0x6019D0); her s41 pack also replaces entry 274 (listed, v3.75 D4-08).
// Her other clips sit in the entries above.
// Not voices (left out on purpose): 228 (0xF03C, a Twin Victim sound), 105 / 87 / 45 (her weapon whooshes and rattle),
// every footstep, hit, door, ambient and monster sound.
#ifndef VOICE_ENTRIES_H
#define VOICE_ENTRIES_H

static const unsigned short kSndVoiceEntries[] = {
    0,    // P 0x9C56 death yell (state 98, 0x535B90)  [R][K][C]
    2,    // E 0x9CC6 possessed sequence, 2.2 s (0x449700)  [R][C]
    3,    // P 0x9C55 quiet breath / hiss (0x535AB0, gain 15)  [C only: not in the REPORT's list]
    16,   // E 0x9CC5 breathy moan (0x448740 / 0x4494B0 / 0x449700)  [R][C]
    23,   // P 0x9C60 hurt, damage kind 8  [R][K][C]
    40,   // P 0x9C57 light attack  [R][K][C]
    41,   // P 0x9C5D hurt, kind 12  [R][K][C]
    47,   // E 0x9CB9 moan, table-driven  [R][K][C]
    48,   // E 0x9CBB hit cry (0x44A940)  [R][K][C]
    53,   // E 0x9CBD purse-swing grunt (0x442D70)  [R][K][C]
    55,   // P 0x9C59 full-charge attack  [R][K][C]
    56,   // P 0x9C5A grab voice (grab types 2-5)  [R][K][C]
    57,   // P 0x9C5F hurt, kind 7  [R][K][C]
    58,   // E 0x9CC3 spoken word (event code 0x4ECBF0)  [R][K][C]
    66,   // P 0x9C58 light attack  [R][K][C]
    69,   // P 0x9C5E hurt, kind 6  [R][K][C]
    77,   // E 0x9CB8 effort, table-driven  [R][K][C]
    78,   // E 0x9CB7 "AH" (possession 0x4494B0)  [R][K][C]
    84,   // E 0x9CB5 cry (possession)  [R][K][C]
    86,   // E 0x9CC2 hit "uh" (0x44A940)  [R][K][C]
    89,   // E 0x9CB6 shriek (possession)  [R][K][C]
    94,   // E 0x9CBA gasp (possession)  [R][K][C]
    96,   // E 0x9CC4 breath (0x448540)  [R][C]
    106,  // E 0x9CC8 tiny breath / click (possession opener)  [R][C]
    257,  // E 0xC4E4 long scream (Apartment World event 0x4E1EB0)  [R][K][C]
    274,  // P 0x9CC3 Playable Eileen's voice (her s41 sound.pac replaces this entry; her [Voice] pools play it)  [K 9418-9421] v3.75 D4-08
    331,  // P 0xA813 held grab voice, looping (grab types 2-5)  [R][K]
    332,  // P 0xA814 held grab voice, looping (ghost / victim touch grab)  [R][K]
};
#define SND_VOICE_ENTRIES_N ((int)(sizeof kSndVoiceEntries / sizeof kSndVoiceEntries[0]))

#endif
