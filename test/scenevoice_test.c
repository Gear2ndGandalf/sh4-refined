// v3.99.0 VOICE: which cutscenes Voice Volume may lower (src\voice_streams.h), asked of the game's own tables in the stock exe.
// Every scene has ONE sound stream. The scenes below were decoded and looked at (staging\v399in\NOTES_VOICE.md): 18 hold speech and
// silence only, 52 hold speech over music, steps or room noise in the same track. The first must be lowered, the others never.
// The id of a scene's stream is worked out as the game does it: CutsceneGetSoundId 0x509810 (an in-world scene: the table
// 0x650A90, else the entry behind the scene's track, table 0x650640), SndStreamSplitId 0x56C330, SoundBankIdLookupB 0x40C990.
// Usage: out\scenevoice_test.exe [path of the stock sh4.exe] (default SH4Decomp orig\sh4.exe)
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/sound_sim.h"
#include "../src/stockhash_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static unsigned char *g_exe;
static const unsigned char *Data(unsigned va) { return g_exe + (va - 0x402600); }  // .data of the stock exe (length and MD5 checked first)
static int S16(unsigned va) { short v; memcpy(&v, Data(va), 2); return v; }
static unsigned U32(unsigned va) { unsigned v; memcpy(&v, Data(va), 4); return v; }

// SoundGetDemoBankOffset 0x40C300, by the pack number of table 0x650640 (1 rl, 2 sb, 3 fr, 4 mz, 5 bd, 6 ie, 7 hs, 8 cm, 9 ls, 10 gt)
static const int kBase[11] = { 200000, 100000, 110000, 40000, 90000, 20000, 70000, 60000, 30000, 80000, 50000 };
static int IdOf(int sound, int pack)
{
    if (sound < 10000) return kBase[pack] + sound;                // the world's own pack
    if (sound >= 20000 && sound < 30000) return sound - 10000;    // se.sh4: 10000 + the entry
    return sound % 10000;                                         // bgm.sh4: the entry
}
static int In(const int *a, int n, int v) { int i; for (i = 0; i < n; ++i) if (a[i] == v) return 1; return 0; }
#define IN(a, v) In(a, (int)(sizeof a / sizeof a[0]), v)

// speech and silence (300 .. 324: the talks in the rooms, in-world; 83, 86: the radio alone)
static const int kAlone[] = { 83, 86, 300, 301, 302, 304, 305, 306, 308, 309, 311, 312, 313, 314, 319, 320, 323, 324 };
// speech over music, steps or room noise in one track
static const int kMixed[] = { 1, 2, 3, 5, 6, 8, 12, 14, 17, 18, 19, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 32, 33, 35, 36, 37, 39, 41, 42, 44,
                              45, 49, 50, 52, 54, 57, 58, 59, 61, 63, 65, 69, 72, 73, 74, 75, 76, 77, 79, 101, 315, 317 };

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "sh4.exe";
    static unsigned char sub[1024];
    FILE *f = fopen(path, "rb");
    long n = 0;
    int i, k, scenes = 0, alone = 0, mixed = 0;
    if (f) {
        fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
        g_exe = (unsigned char *)malloc(n + 1);
        if (g_exe && fread(g_exe, 1, n, f) != (size_t)n) n = 0;
        fclose(f);
    }
    if (!g_exe || !StockHashOk(g_exe, (int)n, "15a85581eca3d0664089c440b0acada1")) {
        printf("FAIL: %s is not the stock exe (GOG v7)\n", path);
        return 1;
    }
    for (i = 0; i < 367; ++i) {  // the subtitle table 0x650B48: the scenes that have lines
        const unsigned c = U32(0x650B48 + 8 * i) & 0x3FF;
        sub[c] = c != 0;
    }
    for (i = 0; S16(0x650640 + 6 * i); ++i) {
        const int id = S16(0x650640 + 6 * i), pack = S16(0x650640 + 6 * i + 4), own = IdOf(S16(0x650640 + 6 * i + 2) + 1, pack);
        int world = -1, in, pct;
        ++scenes;
        CHECK(pack >= 1 && pack <= 10, "scene %d: pack %d", id, pack);
        for (k = 0; S16(0x650A90 + 8 * k); ++k)
            if (S16(0x650A90 + 8 * k) == id) world = IdOf((int)U32(0x650A90 + 8 * k + 4), pack);
        in = world >= 0 && id != 315 ? world : own;  // 315 has a row, but is played as a full scene (0x4DE120 .. 0x4DF560): fr.sh4 102
        if (IN(kAlone, id)) {
            ++alone;
            CHECK(SndIsVoiceStream(in), "scene %d is speech alone, stream %d is not in the list", id, in);
            CHECK(SndStreamVoice(-1000, 50, in) == -1602 && SndStreamVoice(-1000, 0, in) == SND_VOL_MIN, "scene %d: 50 %% %d, 0 %% %d", id,
                  SndStreamVoice(-1000, 50, in), SndStreamVoice(-1000, 0, in));
            CHECK(SndStreamVoice(-1000, 100, in) == -1000, "scene %d: 100 %% changed it", id);
        } else {
            for (pct = 0; pct <= 100; pct += 10)
                CHECK(SndStreamVoice(-1000, pct, in) == -1000 && (world < 0 || SndStreamVoice(-1000, pct, world) == -1000),
                      "scene %d is not speech alone, but %d %% lowers its stream %d", id, pct, in);
        }
        if (IN(kMixed, id)) ++mixed;
        if (sub[id]) CHECK(IN(kAlone, id) != IN(kMixed, id), "scene %d has lines and was not judged", id);
    }
    CHECK(scenes == 182 && alone == 18 && mixed == 52, "%d scenes (182), %d of speech alone (18), %d mixed (52)", scenes, alone, mixed);
    // Playable Eileen's own packs (e2.sh4: scene 0x46, e4.sh4: scene 0x55; mixed tracks): a name the game does not know = base 200000
    for (i = 0; i < 400; ++i) CHECK(SndStreamVoice(-1000, 0, kBase[0] + i) == -1000, "entry %d of a foreign pack was lowered", i);
    printf("scenevoice_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
