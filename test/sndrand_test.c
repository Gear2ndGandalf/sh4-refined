// sndrand_test.c: v3.106.0 SFX: Random Sounds' rules over the exe's own list (read only from orig\sh4.exe, argument 1).
// Argument 2 (optional): a file of the cheat table's own groups, "row key" per line and value (tools of the round: lua_sets.py), to compare.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/sndrand_sim.h"
static int g_n, g_bad;
#define CK(c, ...) (++g_n, (c) ? 0 : (++g_bad, printf("FAIL line %d: ", __LINE__), printf(__VA_ARGS__), printf("\n")))
static unsigned char *g_d;
static const void *At(unsigned long va, int n)
{
    const unsigned char *pe = g_d + *(int *)(g_d + 0x3C), *s = pe + 24 + *(unsigned short *)(pe + 20);
    int i;
    for (i = 0; i < *(unsigned short *)(pe + 6); ++i, s += 40) {
        const unsigned long v = 0x400000 + *(unsigned *)(s + 12), rs = *(unsigned *)(s + 16);
        if (va >= v && va + n <= v + rs) return g_d + *(unsigned *)(s + 20) + (va - v);
    }
    return NULL;
}
static unsigned long g_list[SNR_ROWS * SNR_WORDS], g_out[SNR_ROWS * SNR_WORDS];
int main(int argc, char **argv)
{
    FILE *f = NULL;
    const unsigned long *w;
    const int *cnt;
    long n;
    int r, i, mode, pe, seed, sum = 0, differs = 0, swapped[3][2] = { { 0 } }, lone = 0;
    short from[SNR_ROWS], again[SNR_ROWS], last[SNR_ROWS] = { 0 };
    if (argc < 2 || fopen_s(&f, argv[1], "rb")) return printf("no exe\n"), 1;
    fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
    g_d = malloc(n), fread(g_d, 1, n, f), fclose(f);
    w = At(SNR_AT, sizeof g_list), cnt = At(0x601958, sizeof(int) * SNR_GROUPS);
    if (!w || !cnt) return printf("no list\n"), 1;
    for (i = 0; i < SNR_GROUPS; ++i) CK(cnt[i] == kSnrCount[i], "group %d: %d", i, cnt[i]), sum += cnt[i];
    CK(sum == SNR_ROWS && SnrGroup(139) == 0 && SnrGroup(140) == 1 && SnrGroup(368) == 28, "%d rows", sum);
    CK(SnrSum(w, 0) == SNR_SUM && SnrSum(w, 1) == SNR_SUM_HERS, "sums %08X %08X", SnrSum(w, 0), SnrSum(w, 1));
    memcpy(g_list, w, sizeof g_list);
    for (r = 0; r < SNR_ROWS; ++r) if (SnrLent(w[r * SNR_WORDS])) ++lone, g_list[r * SNR_WORDS + 1] ^= 7, g_list[r * SNR_WORDS + 3] ^= 1, g_list[r * SNR_WORDS + 21] += 9;
    CK(lone == 10 && SnrSum(g_list, 0) != SNR_SUM && SnrSum(g_list, 1) == SNR_SUM_HERS, "%d rows lent to her", lone);
    g_list[200 * SNR_WORDS + 3] ^= 1;
    CK(SnrSum(g_list, 1) != SNR_SUM_HERS, "another mod's row beside hers");
    for (mode = 0; mode < SNR_N; ++mode)
        for (pe = 0; pe < 2; ++pe)
            for (seed = 1; seed <= 2000; ++seed) {
                int used[SNR_ROWS] = { 0 }, bad = 0, moved = 0;
                SnrDeal(w, mode, pe, (unsigned)seed * 2654435761u, from);
                SnrDeal(w, mode, pe, (unsigned)seed * 2654435761u, again);
                if (memcmp(from, again, sizeof from)) ++bad;
                differs += seed > 1 && memcmp(from, last, sizeof from) != 0;
                memcpy(last, from, sizeof last);
                memcpy(g_out, w, sizeof g_out);
                SnrBuild(w, from, g_out);
                for (r = 0; r < SNR_ROWS; ++r) {
                    const unsigned long *a = w + r * SNR_WORDS, *o = g_out + r * SNR_WORDS, *s = w + from[r] * SNR_WORDS;
                    const int g = SnrGroup(r);
                    ++used[from[r]];
                    if (SnrGroup(from[r]) != g || s[2] != a[2] || s[0] / 1000 % 2 != a[0] / 1000 % 2) ++bad;  // group, layers, runs on or ends
                    if (o[0] != a[0] || memcmp(o + 1, s + 1, 104)) ++bad;                                     // the id stays, the whole sound comes
                    if ((mode == SNR_OFF || SnrHeld(r, a[0], mode, pe)) && from[r] != r) ++bad;
                    if (mode == SNR_WORLD && (g == 0 || a[0] == 0xCEA5 || a[0] == 0xEF42) && from[r] != r) ++bad;  // Henry, menus, the warnings
                    if (mode == SNR_ALL && pe && SnrHers(a[0]) && memcmp(o, a, 108)) ++bad;
                    moved += from[r] != r;
                }
                for (r = 0; r < SNR_ROWS; ++r) bad += used[r] != 1;  // every sound once: none lost
                if (seed == 1) swapped[mode][pe] = moved;
                CK(!bad && (moved > 0) == (mode != SNR_OFF) && moved == swapped[mode][pe], "mode %d her %d seed %d: %d faults, %d moved", mode, pe, seed, bad, moved);
                if (g_bad > 20) return 1;
            }
    CK(differs > 4 * 1990, "deals that differ from the one before: %d of %d", differs, 4 * 1999);
    if (argc > 2 && !fopen_s(&f, argv[2], "r")) {  // the cheat table's own sets, and its own deals for three seeds
        char kind[8];
        static int set[SNR_ROWS];
        int a, b, c, rows = 0, deals = 0;
        while (fscanf_s(f, "%7s %d %d %d", kind, (unsigned)sizeof kind, &a, &b, &c) == 4)
            if (kind[0] == 'K') ++rows, set[a] = b;
            else ++deals, CK(SnrSetKey(a, w + a * SNR_WORDS) == SnrSetKey(b, w + b * SNR_WORDS), "the table's deal %d: row %d gets %d", c, a, b);
        for (a = 0; a < SNR_ROWS; ++a)
            for (b = 0; b < a; ++b) CK((SnrSetKey(a, w + a * SNR_WORDS) == SnrSetKey(b, w + b * SNR_WORDS)) == (set[a] == set[b]), "rows %d and %d: the table's sets differ", a, b);
        fclose(f);
        CK(rows == 369 && deals >= 3 * 369, "%d rows, %d dealt rows", rows, deals);
        printf("the cheat table: the sets of all %d rows and %d dealt rows compared\n", rows, deals);
    } else {
        CK(argc < 3, "%s is missing", argv[2]);
    }
    printf("sndrand_test: %d checks, %d failed; sounds that change: %d (Enemies and World), %d (Everything), %d (Everything beside Playable Eileen)\n", g_n, g_bad,
           swapped[1][0], swapped[2][0], swapped[2][1]);
    return g_bad != 0;
}
