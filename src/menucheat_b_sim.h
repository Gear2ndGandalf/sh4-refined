// menucheat_b_sim.h: v3.91 CHB: the pure rules of menucheat_b.inc (Safe Room 302, Drinks / Ampoules / Med Kits per Find, Hide HUD,
// Random Music, Choose Ending, Unlock Extras, Copy My Save). Random Sounds: sndrand_sim.h.
#ifndef MENUCHEAT_B_SIM_H
#define MENUCHEAT_B_SIM_H

enum { MCB_SAFE302, MCB_DRINKS, MCB_AMPOULES, MCB_HIDEHUD, MCB_MUSIC, MCB_ENDING, MCB_SOUNDS, MCB_MEDKITS, MCB_N };  // v3.119.0: + MCB_MEDKITS  // McbGet / McbSet / McbWhy
enum { MCBQ_NONE, MCBQ_UNLOCK, MCBQ_COPY };                                                  // McbActWhy / McbActAsk / McbAct
enum { MCBE_PLAYED, MCBE_ESCAPE, MCBE_MOTHER, MCBE_DEATH, MCBE_SACRAMENTS, MCBE_N };         // Choose Ending's words
#define MCB_SAVE_SIZE 694288
#define MCB_COPIES_MAX 10

// v3.119.0: the three "per Find" rows: which find (0 drinks, 1 ampoules, 2 med kits; -1 = another row) and its item in the game
#define MCB_FINDS 3
static const unsigned char kMcbFindRow[MCB_FINDS] = { MCB_DRINKS, MCB_AMPOULES, MCB_MEDKITS }, kMcbFindItem[MCB_FINDS] = { 0x09, 0x0A, 0x0B };
static int McbFindOf(int row) { int i; for (i = 0; i < MCB_FINDS; ++i) if (kMcbFindRow[i] == row) return i; return -1; }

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

// Random Music: seven rows, each belongs to a world: {world, piece 43000 + row, the group of each of its 16 layers}.
// v3.106.0 SFX (mended; before, every world fell silent): the game keeps ONE music file in memory, chosen by the world alone (0x4114D0),
// and refuses a piece whose file is another one. So the file goes with the piece now (menucheat_b.inc McbMusicLoad). The rules of a deal:
// * no world plays its own piece, also not under another number: piece 43003 has no file on the PC (the name is empty), the game
//   plays the file of 43001 for it, so to the ear rows 1 and 3 are one piece;
// * a room turns groups of layers on and off by number, by the zones of its world. A piece without the groups a world needs would be silent
//   there: its layers are dealt anew to the groups of that world (McbMusicGroups). The Subway needs four, the Forest's piece has three layers.
#define MCB_MUSIC_N 7
#define MCB_MUSIC_SALT 0x4D555343u
static const unsigned long kMcbWorld[MCB_MUSIC_N] = { 4, 6, 7, 8, 3, 5, 2 };  // the stock first words
static const signed char kMcbLayer[MCB_MUSIC_N][7] = {  // the stock groups of layers 1 .. 6 (-1 = no layer)
    { -1, 0, 1, 2, 2, 3, 4 }, { -1, 0, 1, 1, 2, -1, -1 }, { -1, 0, 0, 1, 2, 3, -1 }, { -1, 0, 0, 1, 2, -1, -1 },
    { -1, 0, 1, 1, -1, -1, -1 }, { -1, 0, 1, 1, 2, -1, -1 }, { -1, 0, 1, 2, 3, 3, 4 } };
// the groups that the zones of worlds 2 .. 8 name alone or that otherwise leave a place silent (demo\*.sdb), those first, then the others
static const struct { signed char need, n, g[5]; } kMcbNeed[7] = { { 4, 5, { 0, 1, 2, 4, 3 } }, { 1, 5, { 0, 1, 2, 3, 4 } },
    { 1, 4, { 0, 1, 2, 3 } }, { 3, 5, { 0, 1, 2, 3, 4 } }, { 2, 2, { 0, 2 } }, { 2, 4, { 0, 3, 1, 2 } }, { 2, 2, { 0, 1 } } };
static unsigned McbMix(unsigned h)
{
    h ^= h >> 16, h *= 0x7FEB352Du;
    h ^= h >> 15, h *= 0x846CA68Bu;
    return h ^ (h >> 16);
}
static int McbMusicFile(int row) { return row == 3 ? 1 : row; }  // seqN.pac
static int McbMusicRow(const unsigned long *w, int world)         // the row that belongs to a world, -1 = none
{
    int k;
    for (k = 0; k < MCB_MUSIC_N; ++k)
        if (w[k] == (unsigned long)world) return k;
    return -1;
}
static int McbMusicLayers(int row)
{
    int j, n = 0;
    for (j = 1; j < 7; ++j) n += kMcbLayer[row][j] >= 0;
    return n;
}
static int McbMusicFits(int row, int world)
{
    return McbMusicFile(row) != McbMusicFile(McbMusicRow(kMcbWorld, world)) && McbMusicLayers(row) >= kMcbNeed[world - 2].need;
}
static void McbMusicGroups(int row, int world, int *out16)  // the 16 group words of a row while it belongs to `world`
{
    int j, i, ok = 1;
    for (j = 0; j < 16; ++j) out16[j] = j == 15 ? 0 : j < 7 ? kMcbLayer[row][j] : -1;
    if (kMcbWorld[row] == (unsigned long)world) return;
    for (i = 0; i < kMcbNeed[world - 2].need; ++i) {
        for (j = 1; j < 7 && out16[j] != kMcbNeed[world - 2].g[i]; ++j) {}
        ok &= j < 7;
    }
    for (j = 1; !ok && j <= McbMusicLayers(row); ++j) out16[j] = kMcbNeed[world - 2].g[(j - 1) % kMcbNeed[world - 2].n];
}
static void McbMusicDeal(unsigned seed, unsigned long *out)
{
    static const unsigned long kSafe[MCB_MUSIC_N] = { 6, 4, 8, 2, 5, 3, 7 };  // (never needed so far: the test counts it)
    int i, t;
    for (t = 0; t < 400; ++t) {
        for (i = 0; i < MCB_MUSIC_N; ++i) out[i] = kMcbWorld[i];
        for (i = MCB_MUSIC_N - 1; i > 0; --i) {
            const int j = (int)(McbMix(McbMix(seed ^ MCB_MUSIC_SALT) + (unsigned)(t * 8 + i) * 0x9E3779B9u) % (unsigned)(i + 1));
            const unsigned long s = out[i];
            out[i] = out[j], out[j] = s;
        }
        for (i = 0; i < MCB_MUSIC_N && McbMusicFits(i, (int)out[i]); ++i) {}
        if (i == MCB_MUSIC_N) return;
    }
    for (i = 0; i < MCB_MUSIC_N; ++i) out[i] = kSafe[i];
}
#endif
