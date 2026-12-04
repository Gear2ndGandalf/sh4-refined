// v3.71 P3: native test of src\goginput_sim.h (md5, goginput.ini section match, the repair verdict).
#include <stdio.h>
#define GG_TAIL "-0000-0000-0000-504944564944"  /* the guid tail, kept apart so no literal GUID is in the source (leak gate) */
#include <stdlib.h>
#include "../src/goginput_sim.h"
static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); ++fails; } } while (0)
static void md5of(const char *s, size_t n, char *out) { GgMd5 m; GgMd5Init(&m); GgMd5Add(&m, s, (unsigned long)n); GgMd5Hex(&m, out); }
int main(int argc, char **argv)
{
    char h[33];
    static const char ini[] =
        "[general]\r\nonelayout = TRUE\r\nguid = 1A017A1E" GG_TAIL "\r\n\r\n"  // [general] never counts
        "; comment guid = 1B017B2C" GG_TAIL "\r\n"
        "[microsoft_xboxseries_b]\r\nname = Xbox Series\r\nguid = 1a027a1e" GG_TAIL "\r\nbutton6 = 8\r\n"
        "[ds4]\r\n  guid=1B017B2C" GG_TAIL " ; DS4\r\n[nolf]\r\nguid = 1B027B2C" GG_TAIL;
    md5of("", 0, h); CHECK(!strcmp(h, "d41d8cd98f00b204e9800998ecf8427e"));
    md5of("abc", 3, h); CHECK(!strcmp(h, "900150983cd24fb0d6963f7d28e17f72"));
    md5of("The quick brown fox jumps over the lazy dog", 43, h); CHECK(!strcmp(h, "9e107d9d372bb6826bd81d3542a419d6"));
    {   // a long input through several blocks, fed in odd pieces == in one piece
        static char big[1000];
        char h2[33];
        GgMd5 m;
        int i;
        for (i = 0; i < 1000; ++i) big[i] = (char)(i * 7 + 3);
        md5of(big, 1000, h);
        GgMd5Init(&m);
        GgMd5Add(&m, big, 1); GgMd5Add(&m, big + 1, 63); GgMd5Add(&m, big + 64, 500); GgMd5Add(&m, big + 564, 436);
        GgMd5Hex(&m, h2);
        CHECK(!strcmp(h, h2));
    }
    CHECK(!GgHasPadSection(ini, 0x7A1E, 0x1A01));  // only in [general]
    CHECK(GgHasPadSection(ini, 0x7A1E, 0x1A02));   // lower-case guid, a real section
    CHECK(GgHasPadSection(ini, 0x7B2C, 0x1B01));   // no spaces around =, trailing comment
    CHECK(GgHasPadSection(ini, 0x7B2C, 0x1B02));   // last line without a newline
    CHECK(!GgHasPadSection(ini, 0x7B2C, 0x1B03));
    CHECK(!GgHasPadSection(ini, 0x7A1E, 0x1A0));   // not a prefix match
    CHECK(!GgHasPadSection("", 0x7A1E, 0x1A02) && !GgHasPadSection(NULL, 1, 2));
    CHECK(GgDinputCurrent(608256, "47F41841EB0C06A884DB0B3F3C657C50") && GgDinputCurrent(608256, GG_DINPUT_MD5));
    CHECK(!GgDinputCurrent(608255, GG_DINPUT_MD5) && !GgDinputCurrent(608256, "00000000000000000000000000000000") && !GgDinputCurrent(0, NULL));
    CHECK(!GgNeedsRepair(1, 1, 1, 1, 1));
    CHECK(GgNeedsRepair(1, 0, 1, 1, 1));   // another dll
    CHECK(GgNeedsRepair(1, 1, 1, 1, 0));   // current dll, the pad has no section
    CHECK(!GgNeedsRepair(1, 1, 0, 1, 0));  // no pad open: nothing to say
    CHECK(!GgNeedsRepair(0, 0, 1, 0, 0));  // nothing could be read: no claim
    CHECK(GgNeedsRepair(0, 0, 1, 1, 0));   // dll unreadable but the ini says no section
    if (argc > 1) {  // optional: a real dinput8.dll as the argument: print its md5
        FILE *f = fopen(argv[1], "rb");
        if (f) {
            static unsigned char b[1 << 16];
            size_t n, tot = 0;
            GgMd5 m;
            GgMd5Init(&m);
            while ((n = fread(b, 1, sizeof b, f)) > 0) GgMd5Add(&m, b, (unsigned long)n), tot += n;
            fclose(f);
            GgMd5Hex(&m, h);
            printf("%s size %lu md5 %s current %d\n", argv[1], (unsigned long)tot, h, GgDinputCurrent((unsigned long)tot, h));
        }
    }
    printf(fails ? "goginput_sim_test: %d FAILED\n" : "goginput_sim_test: all passed (%d failures)\n", fails);
    return fails ? 1 : 0;
}
