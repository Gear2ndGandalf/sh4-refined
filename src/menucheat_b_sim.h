// menucheat_b_sim.h: v3.91 CHB: the pure rules of menucheat_b.inc (Safe Room 302, Drinks / Ampoules per Find, Hide HUD,
// Random Music, Choose Ending, Unlock Extras, Copy My Save).
#ifndef MENUCHEAT_B_SIM_H
#define MENUCHEAT_B_SIM_H

enum { MCB_SAFE302, MCB_DRINKS, MCB_AMPOULES, MCB_HIDEHUD, MCB_MUSIC, MCB_ENDING, MCB_N };  // McbGet / McbSet / McbWhy
enum { MCBQ_NONE, MCBQ_UNLOCK, MCBQ_COPY };                                                  // McbActWhy / McbActAsk / McbAct
enum { MCBE_PLAYED, MCBE_ESCAPE, MCBE_MOTHER, MCBE_DEATH, MCBE_SACRAMENTS, MCBE_N };         // Choose Ending's words
#define MCB_SAVE_SIZE 694288
#define MCB_COPIES_MAX 10

// Choose Ending: what the game's two questions answer. which 0 = "Eileen has reached Walter" (0x44C6A0),
// 1 = "enough hauntings cleared" (0x547380)
static int McbEndingAnswer(int ending, int which)
{
    static const unsigned char k[MCBE_N][2] = { { 0, 0 }, { 0, 1 }, { 0, 0 }, { 1, 1 }, { 1, 0 } };
    return ending > 0 && ending < MCBE_N ? k[ending][which != 0] : 0;
}
static void McbEndingBytes(int answer, unsigned char *b5)  // push answer; pop eax; ret; nop
{
    b5[0] = 0x6A, b5[1] = (unsigned char)(answer != 0), b5[2] = 0x58, b5[3] = 0xC3, b5[4] = 0x90;
}

// Random Music: seven rows, each belongs to a world. Sattolo's shuffle: one cycle, so no world keeps its own row.
#define MCB_MUSIC_N 7
#define MCB_MUSIC_SALT 0x4D555343u
static const unsigned long kMcbWorld[MCB_MUSIC_N] = { 4, 6, 7, 8, 3, 5, 2 };  // the stock first words
static unsigned McbMix(unsigned h)
{
    h ^= h >> 16, h *= 0x7FEB352Du;
    h ^= h >> 15, h *= 0x846CA68Bu;
    return h ^ (h >> 16);
}
static void McbMusicDeal(unsigned seed, unsigned long *out)
{
    int i;
    for (i = 0; i < MCB_MUSIC_N; ++i) out[i] = kMcbWorld[i];
    for (i = MCB_MUSIC_N - 1; i > 0; --i) {
        const int j = (int)(McbMix(McbMix(seed ^ MCB_MUSIC_SALT) + (unsigned)i * 0x9E3779B9u) % (unsigned)i);
        const unsigned long t = out[i];
        out[i] = out[j], out[j] = t;
    }
}
#endif
