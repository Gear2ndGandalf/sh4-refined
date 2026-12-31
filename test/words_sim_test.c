// v3.95.0 KEYS: native test of src\words_sim.h (PLAN_WORDS "Tests"). argv[1] = the fake language (make_fake_words.py).
#define _CRT_SECURE_NO_WARNINGS  // v3.95.0 LOAD: the suite counts warnings (fopen, strcpy, sprintf)
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "../src/words_sim.h"
#include "../src/ol_words.h"

static int g_bad, g_n;
#define OK(c) Check((c) != 0, #c, __LINE__)
static void Check(int c, const char *what, int line)
{
    ++g_n;
    if (!c && ++g_bad <= 20) printf("FAIL line %d: %s\n", line, what);
}
static WdTable g_t, g_u;

static void Load(const char *s) { WdClear(&g_t); OK(WdRead(&g_t, s, strlen(s)) == WD_OK); }
static const char *En(const char *key)
{
    int i;
    for (i = 0; i < WD_KEYS_N; ++i)
        if (!strcmp(kWdKeys[i].key, key)) return kWdKeys[i].en;
    printf("FAIL: no key %s\n", key);
    exit(1);
}
static int Is(const char *key, const char *want) { return !strcmp(WdText(&g_t, En(key)), want); }
static int English(const char *key) { const char *e = En(key); return WdText(&g_t, e) == e; }

static void Parser(void)
{
    static char big[WD_FILE_MAX + 2];
    size_t n;
    // BOM, CR LF, comments, spaces, small letters in a key, the last line without an end
    Load("\xEF\xBB\xBF# c\r\n\r\n  WORD_BACK =  Zur\xC3\xBC" "ck  \r\n word_off=Aus # nein\r\n\t# x\rWORD_ON\t= Ein");
    OK(Is("WORD_BACK", "Zur\xFC" "ck"));
    OK(Is("WORD_OFF", "Aus # nein"));
    OK(Is("WORD_ON", "Ein"));
    OK(g_t.count.used == 3 && !g_t.count.badline && !g_t.count.unknown);
    // unknown, doubled (the first wins), empty, no "="
    Load("NO_SUCH_KEY = x\nWORD_BACK = A\nWORD_BACK = B\nWORD_OFF =\nWORD_ON\n= x\n");
    OK(g_t.count.unknown == 1 && g_t.count.doubled == 1 && g_t.count.empty == 1 && g_t.count.badline == 2);
    OK(Is("WORD_BACK", "A") && English("WORD_OFF") && English("WORD_ON"));
    // v3.115.0 X1: a player's file with keys of the page that went (Custom Content > Cheats) still loads: they count as unknown
    Load("WORD_CHEATS = Tricks\nYCONTENT_CHEATS_D = x\nWORD_BACK = A\nTEXT_CHOOSE_A_PACK_FIRST = y\nWORD_ON = B\n");
    OK(Is("WORD_BACK", "A") && Is("WORD_ON", "B") && g_t.count.used == 2 && g_t.count.unknown == 3 && !g_t.count.badline);
    // two files: the first wins without being "doubled"
    Load("WORD_BACK = lang\n");
    OK(WdRead(&g_t, "WORD_BACK = base\nWORD_ON = base\n", 32) == WD_OK);
    OK(Is("WORD_BACK", "lang") && Is("WORD_ON", "base") && !g_t.count.doubled);
    // broken UTF-8: a lone byte, a cut letter, overlong, a surrogate, a control byte; the next line still reads
    Load("WORD_BACK = a\xFC" "b\nWORD_ON = a\xC3\nWORD_OFF = \xC0\xAF\nWORD_BACK = \xED\xA0\x80\nWORD_BACK = a\x01\nWORD_BACK = good\n");
    OK(g_t.count.badline == 5 && Is("WORD_BACK", "good") && English("WORD_ON") && English("WORD_OFF"));
    WdClear(&g_t);
    OK(WdRead(&g_t, "WORD_BACK = a\0b\n", 16) == WD_OK && g_t.count.badline == 1 && English("WORD_BACK"));
    // a huge line is skipped whole, what follows still reads
    memset(big, 'x', 5000);
    memcpy(big, "WORD_BACK = ", 12);
    strcpy(big + 5000, "\nWORD_ON = y\n");
    Load(big);
    OK(g_t.count.badline == 1 && English("WORD_BACK") && Is("WORD_ON", "y"));
    // a huge key
    memset(big, 'K', 900);
    strcpy(big + 900, " = x\n");
    Load(big);
    OK(g_t.count.unknown == 1 && !g_t.count.used);
    // the text limit: 250 bytes are taken, 251 refused; "..." counts as three
    for (n = 250; n <= 251; ++n) {
        memcpy(big, "WORD_BACK = ", 12);
        memset(big + 12, 'x', n);
        big[12 + n] = 0;
        Load(big);
        OK(n == 250 ? strlen(WdText(&g_t, "Back")) == 250 && g_t.count.longer == 1 : English("WORD_BACK") && g_t.count.toolong == 1);
    }
    memset(big + 12, 'x', 248);
    strcpy(big + 260, "\xE2\x80\xA6");
    Load(big);
    OK(English("WORD_BACK") && g_t.count.toolong == 1);
    // the file limit and UTF-16
    memset(big, '\n', sizeof big);
    WdClear(&g_t);
    OK(WdRead(&g_t, big, WD_FILE_MAX + 1) == WD_FILE_BIG && WdRead(&g_t, big, WD_FILE_MAX) == WD_OK);
    OK(WdRead(&g_t, "\xFF\xFE" "B\0", 4) == WD_FILE_UTF16);
}

static void Letters(void)
{
    // Western letters are their 1252 byte; others fall to the base letter; typographic marks become plain ones
    Load("WORD_BACK = \xC3\xA9\xC3\x9F\xC3\x91\nWORD_ON = \xC5\x82\xC5\x91\xC5\x9F\xC4\x84\xC5\xBC\xC8\x9B\xC4\xB1\n"
         "WORD_OFF = \xE2\x80\x99\xE2\x80\x9E\xE2\x80\x93\xE2\x80\xA6\xC5\x93\n");
    OK(Is("WORD_BACK", "\xE9\xDF\xD1"));
    OK(Is("WORD_ON", "losAzti"));
    OK(Is("WORD_OFF", "'\"-...oe"));
    // decomposed: e + acute, u + diaeresis, s + caron (no 1252 letter here: the plain s stays)
    Load("WORD_BACK = e\xCC\x81u\xCC\x88s\xCC\x8C\n");
    OK(Is("WORD_BACK", "\xE9\xFCs"));
    // Cyrillic, Greek, Japanese, an emoji: refused, English shows
    Load("WORD_BACK = \xD0\x90\nWORD_ON = \xCE\xA9\nWORD_OFF = a \xE3\x81\x82\n");
    OK(g_t.count.letters == 3 && !g_t.count.used && English("WORD_BACK") && English("WORD_ON") && English("WORD_OFF"));
    Load("WORD_BACK = \xF0\x9F\x98\x80\n");
    OK(g_t.count.letters == 1);
}

static int Takes(const char *key, const char *value)
{
    char line[600];
    sprintf(line, "%s = %s\n", key, value);
    Load(line);
    OK(g_t.count.used + g_t.count.marks == 1);
    return g_t.count.used;
}

static void Marks(void)
{
    OK(WdSameMarks("%s: %s, x", "%s und %s") && WdSameMarks("a %d b %g", "%d %g") && WdSameMarks("0 %.", "0 % muss."));
    OK(!WdSameMarks("%d s", "%s s") && !WdSameMarks("%d %s", "%s %d") && !WdSameMarks("%s", "x") && !WdSameMarks("x", "%s"));
    OK(!WdSameMarks("%s", "%s %s") && !WdSameMarks("%s %s", "%s") && !WdSameMarks("%d", "%5d") && !WdSameMarks("x", "%n"));
    OK(!WdSameMarks("%d", "%d %") && !WdSameMarks("x", "100%") && !WdSameMarks("%d", "% d") && !WdSameMarks("%s", "%%s"));
    OK(Takes("SNDDEV_NOW", "Std: Windows, nun %s.") == 1);
    OK(Takes("SNDDEV_NOW", "Std: Windows.") == 0 && English("SNDDEV_NOW"));
    OK(Takes("SNDDEV_NOW", "nun %d.") == 0);
    OK(Takes("SNDDEV_NOW", "%s %s") == 0);
    OK(Takes("WORD_BACK", "%s%s%s%n") == 0 && English("WORD_BACK"));
    // every English text with a mark: itself is taken, one mark more is not
    {
        int i, seen = 0;
        for (i = 0; i < WD_KEYS_N; ++i) {
            char more[300];
            if (!strchr(kWdKeys[i].en, '%')) continue;
            ++seen;
            sprintf(more, "%s %%s", kWdKeys[i].en);
            OK(WdSameMarks(kWdKeys[i].en, kWdKeys[i].en) && !WdSameMarks(kWdKeys[i].en, more));
        }
        OK(seen >= 5);
    }
}

static void Doors(const char *fake)
{
    static char file[WD_FILE_MAX];
    unsigned char msg[300], want[300];
    size_t len;
    FILE *f;
    int i, j, round, pooled;
    // every key unique, every English unique and within the look-up's limit
    for (i = 0; i < WD_KEYS_N; ++i) {
        OK(strlen(kWdKeys[i].en) <= WD_TEXT_MAX && strlen(kWdKeys[i].key) < 64);
        for (j = i + 1; j < WD_KEYS_N; ++j) OK(strcmp(kWdKeys[i].key, kWdKeys[j].key) && strcmp(kWdKeys[i].en, kWdKeys[j].en));
    }
    // every Options / pause text of ol_words.h that holds a word has its key (none lost on the way to the table)
    WdClear(&g_t);
#define HAS(kind, name, id) { const char *s = name; int w = 0, k; \
        for (k = 0; s[k]; ++k) if (isalpha((unsigned char)s[k]) && isalpha((unsigned char)s[k + 1]) && (!k || s[k - 1] != '%')) w = 1; \
        if (w && strcmp(id, "OLW_ABOUT_TESTERS") && strcmp(id, "OLW_GAMEPLAY_ABOUT_D")) OK(WdFind(&g_t, s) >= 0); }
    OL_WORDS_LIST(HAS)
    // no table and an empty table: the very same pointer (the same bytes as today)
    WdEncode(msg, sizeof msg, "Off");
    OK(WdShow(NULL, msg) == msg && WdShow(&g_t, msg) == msg);
    for (i = 0; i < WD_KEYS_N; ++i) OK(WdText(NULL, kWdKeys[i].en) == kWdKeys[i].en && WdText(&g_t, kWdKeys[i].en) == kWdKeys[i].en);
    f = fopen(fake, "rb");
    OK(f != NULL);
    if (!f) return;
    len = fread(file, 1, sizeof file, f);
    fclose(f);
    WdClear(&g_t);
    OK(WdRead(&g_t, file, len) == WD_OK);
    printf("fake language: %d of %d keys, %d longer than best, pool %d of %d bytes, table %d bytes\n", g_t.count.used, WD_KEYS_N,
           g_t.count.longer, g_t.pooled, WD_POOL, (int)sizeof g_t);
    OK(g_t.count.used == WD_KEYS_N);
    OK(!g_t.count.unknown && !g_t.count.doubled && !g_t.count.empty && !g_t.count.badline && !g_t.count.letters && !g_t.count.marks && !g_t.count.toolong);
    // every English text finds its own translation, through both doors, and the game bytes are Encode of it
    for (i = 0; i < WD_KEYS_N; ++i) {
        const char *en = kWdKeys[i].en, *tr = WdText(&g_t, en);
        const unsigned char *got;
        size_t n;
        OK(tr != en && strlen(tr) > strlen(en) && WdSameMarks(en, tr));
        OK((en[0] == ' ') == (tr[0] == ' '));
        WdEncode(msg, sizeof msg, en);
        got = WdShow(&g_t, msg);
        n = WdEncode(want, sizeof want, tr);
        OK(got != msg && !memcmp(got, want, n));
    }
    // not a text of ours, a cut text, another header, the translation itself: untouched
    WdEncode(msg, sizeof msg, "No such words here");
    OK(WdShow(&g_t, msg) == msg);
    WdEncode(msg, sizeof msg, "Back");
    msg[1] = 0;
    OK(WdShow(&g_t, msg) == msg);
    memset(msg, 1, sizeof msg);
    msg[0] = 0, msg[1] = 0x80, msg[sizeof msg - 1] = 0xFF;
    OK(WdShow(&g_t, msg) == msg);
    OK(!strcmp(WdText(&g_t, WdText(&g_t, "Back")), WdText(&g_t, "Back")));
    // ini words: the screen / ini maps answer the same with a table loaded
    for (i = 0; i < OL_MAP_N; ++i)
        OK(!strcmp(OlIni(kOlMap[i].map, OlShow(kOlMap[i].map, kOlMap[i].ini)), kOlMap[i].ini) && OlShow(kOlMap[i].map, kOlMap[i].ini) == kOlMap[i].show);
    // pack switch 1000 times between two tables: each time the same table
    pooled = g_t.pooled;
    for (round = 0; round < 1000; ++round) {
        WdTable *t = round & 1 ? &g_u : &g_t;
        WdClear(t);
        if (WdRead(t, file, len) != WD_OK || t->pooled != pooled || t->count.used != WD_KEYS_N) break;
    }
    OK(round == 1000 && !memcmp(g_t.pool, g_u.pool, (size_t)pooled));
}

static double Ms(void) { LARGE_INTEGER c, f; QueryPerformanceCounter(&c), QueryPerformanceFrequency(&f); return c.QuadPart * 1000.0 / f.QuadPart; }
static void ManyLines(void)  // v3.95.0 REVIEW 395-F2: the order of a file's lines does not matter; the slowest file is read in well under a second
{
    static WdTable t;
    static char f[WD_FILE_MAX + 64];
    size_t n = 0;
    double a;
    int i;
    for (i = WD_KEYS_N - 1; i >= 0; --i) n += (size_t)sprintf(f + n, "%s = %s\n", kWdKeys[i].key, kWdKeys[i].en);
    WdClear(&t), a = Ms(), WdRead(&t, f, n), a = Ms() - a;
    OK(t.count.used == WD_KEYS_N);
    printf("  a whole file backwards: %.1f ms\n", a);
    for (n = 0, i = 0; i < WD_KEYS_N; ++i) n += (size_t)sprintf(f + n, "%s = %s\n", kWdKeys[i].key, kWdKeys[i].en);
    WdClear(&t), a = Ms(), WdRead(&t, f, n), a = Ms() - a;
    OK(t.count.used == WD_KEYS_N);
    printf("  a whole file in order: %.1f ms\n", a);
    for (n = 0; n + 8 < WD_FILE_MAX;) n += (size_t)sprintf(f + n, "Q=x\n");
    WdClear(&t), a = Ms(), i = WdRead(&t, f, n), a = Ms() - a;
    OK(i == WD_OK && !t.count.used && t.count.unknown > 100000 && a < 1000.0);
    printf("  the slowest file there can be (512 KB of unknown keys): %.1f ms\n", a);
}
int main(int argc, char **argv)
{
    Parser();
    Letters();
    Marks();
    ManyLines();
    Doors(argc > 1 ? argv[1] : "out\\words_fake.txt");
    printf("words_sim_test: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
