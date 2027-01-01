// v4.2.0 CYR: native test of src\cyr_sim.h and of the Cyrillic side of src\words_sim.h. argv[1] = the fake language (make_fake_words.py), argv[2] = a real
// Russian refined.txt or nothing: what of it is used, its bytes in the pool, what is refused (a report, no checks but that it turns the mode on).
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include "../src/words_sim.h"
size_t OldSize(void);
const void *OldTable(void);
void OldClear(void);
int OldRead(const void *p, size_t n);
const char *OldText(const char *s);
const unsigned char *OldShow(const unsigned char *s);
static int g_n, g_bad;
static WdTable g_t;
#define OK(c) do { ++g_n; if (!(c)) { ++g_bad; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static size_t U(unsigned cp, char *o)
{
    if (cp < 0x80) { o[0] = (char)cp; return 1; }
    if (cp < 0x800) { o[0] = (char)(0xC0 | cp >> 6), o[1] = (char)(0x80 | (cp & 63)); return 2; }
    o[0] = (char)(0xE0 | cp >> 12), o[1] = (char)(0x80 | (cp >> 6 & 63)), o[2] = (char)(0x80 | (cp & 63));
    return 3;
}
static const char *Ru(const char *s)  // {0410} -> UTF-8 of U+0410
{
    static char b[8][2048];
    static int k;
    char *o = b[k = (k + 1) & 7];
    while (*s)
        if (*s == '{') o += U((unsigned)strtoul(s + 1, NULL, 16), o), s = strchr(s, '}') + 1;
        else *o++ = *s++;
    *o = 0;
    return b[k];
}
static void Load(const char *s, int cyr) { WdClear(&g_t); g_t.cyr = cyr; OK(WdRead(&g_t, s, strlen(s)) == WD_OK); }
static int One(const char *text, const char *want, int cyr)  // the text of one key: want NULL = refused for a letter
{
    char s[2100];
    const char *r;
    sprintf_s(s, sizeof s, "WORD_OFF = %s\n", Ru(text));
    Load(s, cyr);
    r = WdText(&g_t, "Off");
    if (!want) return g_t.count.letters == 1 && !strcmp(r, "Off");
    if (!strcmp(r, want)) return 1;
    printf("  got \"%s\"\n", r);
    return 0;
}

static void Alphabet(void)
{
    static const char kLook[] = "\x10" "A\x12" "B\x15" "E\x1A" "K\x1C" "M\x1D" "H\x1E" "O\x20" "P\x21" "C\x22" "T\x25" "X\x30" "a\x35" "e\x3E" "o\x40" "p\x41" "c\x43" "y\x45" "x";
    static const unsigned char kUsed[] = { 0x82, 0x84, 0x8D, 0x9C, 0xA1, 0xA4, 0xA5, 0xA6, 0xAA, 0xB0, 0xBA, 0xBF, 0xF0, 0xF7, 0xFE,  // the game's (0x9C: byte 7C's picture)
                                           0xA7, 0xA9, 0xAB, 0xAE, 0xB7, 0xBB };                                                        // kept for our words
    unsigned seen[256] = { 0 }, cp;
    int i, k, own = 0;
    for (k = 0; k < 66; ++k) {
        char out[8] = "";
        cp = k == 64 ? 0x401 : k == 65 ? 0x451 : 0x410u + k;
        OK(WdLetter(cp, out, 1) == 1 && (unsigned char)out[0] == CyrCode(cp) && CyrCode(cp));
        OK(!seen[(unsigned char)out[0]]);  // (no two Russian letters look the same)
        seen[(unsigned char)out[0]] = cp;
        OK(WdLetter(cp, out, 0) == 0);
        i = CyrOwnIndex(CyrCode(cp));
        if (i >= 0) {
            OK(kCyrOwnCp[i] == cp);
            ++own;
        } else if (k < 64) {  // drawn with a Latin letter: only the one that looks like it
            const char *p = kLook;
            while (*p && (unsigned char)*p != cp - 0x400) p += 2;
            OK(*p && (unsigned char)p[1] == CyrCode(cp));
        } else OK(CyrCode(cp) == (k == 64 ? 0xCB : 0xEB));
        if (k < 32) OK(CyrSmall(CyrCode(cp)) == CyrCode(cp + 32));
        else if (k < 64 && CyrOwnIndex(CyrCode(cp)) >= 0) OK(CyrSmall(CyrCode(cp)) == CyrCode(cp));
        OK(CyrIsLetter(CyrCode(cp)));
    }
    OK(own == CYR_OWN);
    OK(CyrSmall(0xCB) == 0xEB && CyrSmall(0xEB) == 0xEB && CyrSmall('I') == 'i' && CyrSmall('5') == '5');
    for (i = 0; i < (int)sizeof kUsed; ++i) OK(CyrOwnIndex(kUsed[i]) < 0);
    for (i = 0; i < 256; ++i) if (CyrOwnIndex(i) >= 0) OK(i >= 0x80 && !(i >= 0xC0 && i != 0xD0));
    for (i = 0; i < WD_KEYS_N; ++i) {
        const char *p = kWdKeys[i].en;
        for (k = 0; *p; ++p) k |= CyrOwnIndex((unsigned char)*p) >= 0 || (unsigned char)*p == 0x84;
        OK(!k);
    }
    for (cp = 0x20; cp < 0x3000; ++cp) {  // whatever the file holds: a borrowed code comes only from its own letter, and never byte 7C (code 84) or a code nobody draws
        char out[8];
        int n = cp >= 0x7F && cp <= 0x9F ? 0 : WdLetter(cp, out, 1), bad = 0;
        for (i = 0; i < n; ++i) {
            const unsigned char u = (unsigned char)out[i];
            k = CyrOwnIndex(u);
            bad |= k >= 0 ? kCyrOwnCp[k] != cp : u >= 0x7F && u <= 0x9F;
        }
        OK(!bad);
        if (bad) printf("  U+%04X\n", cp);
    }
    for (cp = 0x400; cp < 0x460; ++cp) if (CyrCode(cp)) OK(CyrLatin(cp) != NULL);
}

static void Same(const char *what, const void *data, size_t n)  // no Cyrillic: the table and every look-up as 4.1.0
{
    static unsigned char b[600];
    int i, bad = 0;
    WdClear(&g_t), OldClear();
    OK(WdRead(&g_t, data, n) == OldRead(data, n));
    OK(offsetof(WdTable, cyr) <= OldSize() && !memcmp(&g_t, OldTable(), offsetof(WdTable, cyr)));
    OK(!g_t.cyr && !g_t.cyrSeen);
    for (i = 0; i < WD_KEYS_N; ++i) {
        const char *a, *c;
        const unsigned char *x, *y;
        char two[600];
        if (strlen(kWdKeys[i].en) > 240) continue;
        a = WdText(&g_t, kWdKeys[i].en), c = OldText(kWdKeys[i].en);
        bad += strcmp(a, c) != 0;
        WdEncode(b, sizeof b, kWdKeys[i].en);
        x = WdShow(&g_t, b), y = OldShow(b);
        bad += (x == b) != (y == b) || memcmp(x, y, strlen(a) + 4) != 0;
        sprintf_s(two, sizeof two, "%s %s", kWdKeys[i].en, kWdKeys[(i * 7 + 3) % WD_KEYS_N].en);
        bad += strcmp(WdText(&g_t, two), OldText(two)) != 0;
    }
    bad += strcmp(WdText(&g_t, "Blue: purple blood."), OldText("Blue: purple blood.")) != 0;
    OK(!bad);
    OK(!memcmp(&g_t, OldTable(), offsetof(WdTable, cyr)));  // the made texts too
    printf("  %s: %d texts, the table as 4.1.0's (%u bytes compared)\n", what, g_t.count.used, (unsigned)offsetof(WdTable, cyr));
}

static void Letters(void)
{
    OK(One("{0412}{044B}{043A}{043B}", "B\xB8\xA2\xA3", 1));
    OK(g_t.count.used == 1 && !g_t.cyrSeen);
    OK(One("{0412}{044B}{043A}{043B}", NULL, 0) && g_t.cyrSeen);   // the mode off: as 4.1.0, and it says why
    OK(One("W{0142}", "Wl", 0) && !g_t.cyrSeen);
    OK(One("{4E00}", NULL, 0) && !g_t.cyrSeen);
    // decomposed: short i, Yo, both cases; Ukrainian Yi; a stress mark on a look-alike and on a letter of its own
    OK(One("{0438}{0306}{0418}{0306}{0435}{0308}{0415}{0308}", "\x9F\x88\xEB\xCB", 1));
    OK(One("{0439}{0419}{0451}{0401}", "\x9F\x88\xEB\xCB", 1));
    OK(One("{0456}{0308}{0457}", "\xEF\xEF", 1));
    OK(One("{044B}{0301}{043C}", "\xB8\xA8", 1));
    OK(One("a{0306}{0308}e{0301}", "\xE4\xE9", 1));
    OK(One("n{0303}c{0327}{00E9}{00DF}", "\xF1\xE7\xE9\xDF", 1));  // Latin accents stay
    // signs on borrowed codes
    OK(One("{00B2}{00B3}{00B9}{00BD}{00BC}{00BE}", "2311/21/43/4", 1));
    OK(One("{00B1}5{00B5}{00B4}{00B8}{00AF}{00D0}", "+/-5u',-D", 1));
    OK(One("a{00AD}b", "ab", 1));
    OK(One("{00A2}", NULL, 1) && One("{00A3}", NULL, 1) && One("{00A8}", NULL, 1) && One("{00AC}", NULL, 1) && One("{00B6}", NULL, 1));
    OK(One("{00B2}{00B1}{00D0}{00AD}", "\xB2\xB1\xD0\xAD", 0));      // the mode off: as 4.1.0
    OK(One("{2116} 5", "No 5", 1) && One("{2116} 5", NULL, 0));
    OK(One("{00AB}{0414}{0430}{00BB} {2014} 5{00B0}{2026}{0153}", "\xAB\x83" "a\xBB - 5\xB0...oe", 1));
    OK(One("{0404}", NULL, 1) && One("{0491}", NULL, 1) && One("{040E}", NULL, 1));  // no picture, no stand-in
}

static void Patterns(void)
{
    char s[4096];
    const char *r;
    // marks still have to match
    sprintf_s(s, sizeof s, "TEXT_SEED = %s\nWORD_OFF = %s\n", Ru("{0417}{0435}{0440}{043D}{043E} %d"), Ru("{041D}{0435}{0442} %s"));
    Load(s, 1);
    OK(g_t.count.marks == 2 && !g_t.count.used);
    sprintf_s(s, sizeof s, "TEXT_SEED = %s\n", Ru("{0417}{0435}{0440}{043D}{043E} %lu"));
    Load(s, 1);
    OK(!strcmp(WdText(&g_t, "Seed 12"), "\x86" "ep\xAC" "o 12"));
    {   // through the game's bytes; a space followed by Be is 00 80, as the head of a game string, and must not end or restart anything
        unsigned char b[64];
        const unsigned char *x;
        WdEncode(b, sizeof b, "Off");
        sprintf_s(s, sizeof s, "WORD_OFF = %s\n", Ru("{0410} {0411}{044F}"));
        Load(s, 1);
        x = WdShow(&g_t, b);
        OK(!memcmp(x, "\x00\x80\xBF\x00\x80\x42\xFF\xFF", 8));
    }
    // a word in small letters inside a pattern: "%s: %s blood." (a menu word, a word in small letters)
    {
        static const struct { const char *ru, *low; } kT[] = {
            { "{0422}{0451}{043C}{043D}{043E}-{041A}{0420}{0410}{0421}{041D}{042B}{0419}", "\xAF\xEB\xA8\xAC" "o-\xA2" "pac\xAC\xB8\x9F" },  // mixed, both halves Cyrillic
            { "{0412}{0421}{0415}", "\x99" "ce" },               // only look-alikes: Russian small ve, not b
            { "{041D}{041A}{041C}{0422}", "\xAC\xA2\xA8\xAF" },  // en ka em te
            { "{0423} {0401}{0416}", "y \xEB\xD0" },             // U -> y; Yo, zhe (0xD0 stays itself)
            { "{0436}{0410}", "\xD0" "a" },
            { "HD {0420}{0415}", "hd pe" },                      // a Latin word stays Latin
            { "{041A}{0406}{0411}", "\xA2i\x98" },               // Ukrainian: a borrowed code makes the word Cyrillic
            { "{00C9}T{00C9}", "\xE9t\xE9" } };
        int i, c = -1;
        for (i = 0; i < WD_KEYS_N && c < 0; ++i) if (!_stricmp(kWdKeys[i].en, "Purple")) c = i;
        OK(c >= 0);
        for (i = 0; c >= 0 && i < (int)(sizeof kT / sizeof kT[0]); ++i) {
            char want[128];
            sprintf_s(s, sizeof s, "TEXT_BLOOD = %s\n%s = %s\n", Ru("%s: %s {043A}{0440}{043E}{0432}{044C}."), kWdKeys[c].key, Ru(kT[i].ru));
            Load(s, 1);
            r = WdText(&g_t, "Stock: purple blood.");
            sprintf_s(want, sizeof want, "Stock: %s \xA2po\x99\xB9.", kT[i].low);
            OK(!strcmp(r, want));
            if (strcmp(r, want)) printf("  case %d: \"%s\"\n", i, r);
        }
    }
}

static unsigned char *ReadAll(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    unsigned char *b = (unsigned char *)malloc(WD_FILE_MAX + 1);
    *n = 0;
    if (!f) { free(b); return NULL; }
    *n = fread(b, 1, WD_FILE_MAX + 1, f);
    fclose(f);
    return b;
}
static void Real(const char *path)
{
    size_t n, at = 0;
    unsigned char *b = ReadAll(path, &n);
    int i, same = 0, lines = 0;
    WdCount c;
    if (!b) { printf("  (%s is not there)\n", path); return; }
    WdClear(&g_t);
    WdRead(&g_t, b, n);
    OK(g_t.cyrSeen);
    printf("  mode off: %d used, %d with letters\n", g_t.count.used, g_t.count.letters);
    WdClear(&g_t), g_t.cyr = 1;
    OK(WdRead(&g_t, b, n) == WD_OK);
    c = g_t.count;
    printf("  mode on: %d of %d used (%d over the best length), %d unknown, %d double, %d empty, %d broken, %d letters, %d marks, %d too long; pool %d of %d\n", c.used, WD_KEYS_N,
           c.longer, c.unknown, c.doubled, c.empty, c.badline, c.letters, c.marks, c.toolong, g_t.pooled, WD_FULL);
    for (i = 0; i < WD_KEYS_N; ++i) same += !g_t.off[i];
    printf("  %d keys have no text\n", same);
    while (at < n) {  // the refused lines, each alone
        size_t e = at;
        while (e < n && b[e] != '\n' && b[e] != '\r') ++e;
        if (e > at) {
            WdClear(&g_t), g_t.cyr = 1;
            WdRead(&g_t, b + at, e - at);
            c = g_t.count;
            if ((c.unknown || c.badline || c.letters || c.marks || c.toolong) && ++lines <= 15) printf("    refused (%s): %.*s\n", c.unknown ? "unknown" : c.badline ? "broken" :
                c.letters ? "letters" : c.marks ? "marks" : "too long", (int)(e - at > 90 ? 90 : e - at), b + at);
        }
        at = e + 1;
    }
    free(b);
}

int main(int argc, char **argv)
{
    static const char kMixed[] = "\xEF\xBB\xBFWORD_OFF = Wy\xC5\x82. \xC2\xB2\xC2\xB1\xC3\x90\xC2\xAD\xC2\xBD\n# \xD0\x90 in a remark\nDISPLAY_ASPECT_RATIO_L = a\xCC\x86" "e\xCC\x81 \xE2\x80\x94\n"
                                 "NO_SUCH = \xD0\x90\nTEXT_SEED = %d\nDISPLAY_RESOLUTION_L = \xE4\xB8\x80\nDISPLAY_RESOLUTION_D = \xC3\x28\nTEXT_BLOOD = %s: %s \xC2\xB5.\n";
    size_t n;
    unsigned char *b;
    Alphabet();
    Letters();
    Patterns();
    Same("mixed", kMixed, sizeof kMixed - 1);
    if (argc > 1 && (b = ReadAll(argv[1], &n)) != NULL) Same("the fake language", b, n), free(b);
    else OK(!"the fake language is there");
    if ((b = ReadAll("words_german_sample.txt", &n)) != NULL) Same("the German sample", b, n), free(b);
    if (argc > 2) Real(argv[2]);
    printf("cyr_sim_test: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
