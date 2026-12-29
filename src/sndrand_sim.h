// sndrand_sim.h: v3.106.0 SFX: Random Sounds, the pure rules (sndrand.inc uses them; test\sndrand_test.c).
// The game's list of sound effects 0x6019D0: 369 rows of 27 words {id, volume, layers, clip[6], delay[6], pan[6], rate[6]} in 29 groups; a clip number
// counts from the first clip of the row's group. A row's sound is everything behind its id. The same rules as the decompilation's cheat table
// (cheat_table/lua/random.lua `sounds`): a sound changes only with one of its own group that has as many layers and also runs on, or also ends (the
// thousands of the id: odd = runs on). Speech, films and music are streams: they are not in this list at all.
#ifndef SNDRAND_SIM_H
#define SNDRAND_SIM_H
enum { SNR_OFF, SNR_WORLD, SNR_ALL, SNR_N };  // [Menu] RandomSounds
#define SNR_AT 0x6019D0u
#define SNR_ROWS 369
#define SNR_WORDS 27
#define SNR_GROUPS 29
#define SNR_SUM 0x01B20FAAu      // SnrSum of the game's list (the cheat table compares the same sum)
#define SNR_SUM_HERS 0x5AE08A9Cu  // the same without the words Playable Eileen writes
#define SNR_SALT 0x53465852u
static const unsigned char kSnrCount[SNR_GROUPS] = { 140, 11, 8, 2, 6, 6, 4, 6, 11, 9, 6, 8, 6, 15, 15, 10, 4, 11, 5, 3, 4, 8, 12, 12, 11, 10, 1, 1, 24 };  // 0x601958

static int SnrGroup(int row)
{
    int g = 0;
    while (row >= kSnrCount[g]) row -= kSnrCount[g++];
    return g;
}
static int SnrSetKey(int row, const unsigned long *w)  // only rows of one key change places
{
    return SnrGroup(row) << 8 | (int)(w[0] / 1000 % 2) << 4 | (int)w[2];
}
// Playable Eileen lends Henry's ten voice rows her own cries while she is played (volume, clip and rate; her plugin's kVsVoice) ...
static int SnrLent(unsigned long id) { return (id >= 0x9C55 && id <= 0x9C5A) || (id >= 0x9C5D && id <= 0x9C60); }
// ... and takes them from her own rows, which are also her weapons'; her two cries while held lie in the clips of A813 / A814
static int SnrHers(unsigned long id) { return SnrLent(id) || (id >= 0x9CB5 && id <= 0x9CC8 && id != 0x9CBC) || id == 0xA813 || id == 0xA814; }
// rows that keep their own sound
static int SnrHeld(int row, unsigned long id, int mode, int pe)
{
    if (mode == SNR_ALL) return pe && SnrHers(id);
    if (row < kSnrCount[0]) return 1;  // Henry, Eileen, weapons, doors, menus, the pain near a ghost (EF42)
    switch (id) {
    case 0xCEA5:                                                    // a warning: the pain of the hauntings in Room 302
    case 0x9C47: case 0x9C49: case 0xA411: case 0xA472:             // menus
    case 0xA474: case 0xA476: case 0xA813: case 0xA814: return 1;  // Henry: a weapon taken, a healing item, held
    }
    return 0;
}
static unsigned SnrSum(const unsigned long *w, int withoutLent)
{
    unsigned s = 0;
    int r, i;
    for (r = 0; r < SNR_ROWS; ++r, w += SNR_WORDS)
        for (i = 0; i < SNR_WORDS; ++i)
            if (!withoutLent || !SnrLent(w[0]) || (i != 1 && i != 3 && i != 21)) s = s * 31u + (unsigned)w[i];
    return s;
}
static unsigned SnrMix(unsigned h)
{
    h ^= h >> 16, h *= 0x7FEB352Du;
    h ^= h >> 15, h *= 0x846CA68Bu;
    return h ^ (h >> 16);
}
// from[row] = the row whose sound it gets. In each set one round (Sattolo), so every sound of a set of two or more is another row's.
static void SnrDeal(const unsigned long *w, int mode, int pe, unsigned seed, short *from)
{
    static short set[SNR_ROWS];
    static unsigned char done[SNR_ROWS];
    int r, i, n;
    for (r = 0; r < SNR_ROWS; ++r) from[r] = (short)r, done[r] = (unsigned char)(mode == SNR_OFF || SnrHeld(r, w[r * SNR_WORDS], mode, pe));
    for (r = 0; r < SNR_ROWS; ++r) {
        const int key = SnrSetKey(r, w + r * SNR_WORDS);
        const unsigned h = SnrMix(SnrMix(seed ^ SNR_SALT) + (unsigned)key * 0x9E3779B9u);
        if (done[r]) continue;
        for (n = 0, i = r; i < SNR_ROWS; ++i)
            if (!done[i] && SnrSetKey(i, w + i * SNR_WORDS) == key) set[n++] = (short)i, done[i] = 1;
        for (i = n - 1; i > 0; --i) {
            const int j = (int)(SnrMix(h + (unsigned)i * 0x9E3779B9u) % (unsigned)i);
            const short t = from[set[i]];
            from[set[i]] = from[set[j]], from[set[j]] = t;
        }
    }
}
// the list as it is to be: rows that stay are left as they are in `out` (another writer's words in them too)
static void SnrBuild(const unsigned long *stock, const short *from, unsigned long *out)
{
    int r, i;
    for (r = 0; r < SNR_ROWS; ++r)
        for (i = 1; i < SNR_WORDS && from[r] != r; ++i) out[r * SNR_WORDS + i] = stock[from[r] * SNR_WORDS + i];
}
#endif
