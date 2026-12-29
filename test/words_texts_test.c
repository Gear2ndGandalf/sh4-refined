// v3.95.0 TEXTS: native test of the texts that are put together (src\words_sim.h WdMake): patterns filled with real values, two texts in one,
// control codes, a question's Yes / No page, the texts without a key. argv[1] = the fake language (make_fake_words.py): its words hold no
// plain a e i o u c n, so a plain word is English that came through. build: test\build_words_texts_test.cmd
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "../src/words_sim.h"
#include "../src/ol_words.h"
#include "../src/spiritkey_sim.h"
#include "../src/discard_sim.h"
#include "../src/mapprompt_sim.h"

static int g_bad, g_n;
#define OK(c) Check((c) != 0, #c, __LINE__)
static void Check(int c, const char *what, int line)
{
    ++g_n;
    if (!c && ++g_bad <= 20) printf("FAIL line %d: %s\n", line, what);
}
static WdTable g_t;
static char g_file[WD_FILE_MAX];
static size_t g_len;
static void Load(const char *s) { WdClear(&g_t); OK(WdRead(&g_t, s, strlen(s)) == WD_OK); }
static void Fake(void) { WdClear(&g_t); OK(WdRead(&g_t, g_file, g_len) == WD_OK); }

static int EnglishIn(const char *s, const char *names)  // a word of two letters with a plain a e i o u c n that is none of the names
{
    while (*s) {
        char w[80];
        int n = 0, plain = 0;
        while (*s && !isalpha((unsigned char)*s) && !(*s & 0x80)) ++s;
        for (; *s && (isalpha((unsigned char)*s) || (*s & 0x80)); ++s) {
            if (n < 79) w[n++] = *s;
            if (strchr("aeioucnAEIOUCN", *s)) plain = 1;
        }
        w[n] = 0;
        if (n > 1 && plain && !strstr(names, w)) return 1;
    }
    return 0;
}
static int Both(const char *en, const char *want)  // the C door and the game bytes give the same words
{
    unsigned char a[600], b[600];
    const char *c = WdText(&g_t, en);
    size_t n;
    if (strcmp(c, want)) return printf("  \"%s\": \"%s\", not \"%s\"\n", en, c, want), 0;
    WdEncode(a, sizeof a, en);
    n = WdEncode(b, sizeof b, want);
    return !memcmp(WdShow(&g_t, a), b, n);
}
static int Same(const char *en)  // stays English: the very pointers
{
    unsigned char a[600];
    WdEncode(a, sizeof a, en);
    return WdText(&g_t, en) == en && WdShow(&g_t, a) == a;
}

#define NAMES "vZebra vLautsprecher Zebra Lautsprecher (3) G F7 save_12.bak e.g."
static void Patterns(void)
{
    static const char *const kWord[] = { "Spirit Vision", "Hummer", "Medical Kit", "Rare", "Green", "Off" };
    static const char *const kLow[] = { "spirit vision", "hummer", "medical kit", "rare", "green", "off" };
    int i, v, seen = 0;
    Fake();
    OK(g_t.patN >= 40);
    for (i = 0; i < WD_KEYS_N; ++i) {
        const char *arg = kWdKeys[i].arg;
        if (!arg) continue;
        ++seen;
        for (v = 0; v < 6; ++v) {
            char en[600];
            const char *p = kWdKeys[i].en, *m, *tr;
            int k = 0, len, o = 0;
            for (;;) {  // filled as sprintf_s would
                m = p;
                len = WdMark(&m);
                if (!len) { strcpy(en + o, p); break; }
                memcpy(en + o, p, (size_t)(m - p));
                o += (int)(m - p);
                if (len == 1 || m[1] == '%') en[o++] = '%';
                else {
                    const char c = m[len - 1];
                    o += sprintf(en + o, "%s", c == 'g' ? (v & 1 ? "0.25" : "12") : c != 's' ? (v & 1 ? "7" : "1234567") :
                                 arg[k] == 'w' ? kWord[v] : arg[k] == 'l' ? kLow[v] : v & 1 ? "Lautsprecher (3)" : "Zebra: e.g. save_12.bak");
                    ++k;
                }
                p = m + len;
            }
            tr = WdText(&g_t, en);
            if (tr == en || EnglishIn(tr, NAMES)) printf("  %s: \"%s\" -> \"%s\"\n", kWdKeys[i].key, en, tr), OK(!"English is left");
            else OK(Both(en, tr));
            if (tr != en) OK(!strstr(tr, "%s") && !strstr(tr, "%d") && !strstr(tr, "%%"));
        }
    }
    OK(seen == g_t.patN);
    OK(!g_t.nokeyN);
    // the texts the code itself makes
    for (v = SKV_SPIRIT; v < SKV_N; ++v) {
        char b[64];
        SkOwnText(b, sizeof b, v);
        OK(!EnglishIn(WdText(&g_t, b), ""));
        SkRestText(b, sizeof b, v * 9);
        OK(!EnglishIn(WdText(&g_t, b), ""));
    }
    {   // regen.inc writes its own pattern: with 30 it is the plan's line
        char b[80];
        const char *line = OLW_PLAYER_REGENERATION_VD_X1;
        sprintf(b, "x1: 15 %% health a minute, after %d seconds unhurt.", 30);
        OK(!strcmp(b, line));
        sprintf(b, "x1: 15 %% health a minute, after %d seconds unhurt.", 45);
        OK(!EnglishIn(WdText(&g_t, b), ""));
    }
    // exact words; the word in small letters; the marks' kinds
    Load("TEXT_BLOOD = %s: Blut ist %s.\nTEXT_LOADED_NOTHING_CHANGED = Auf %s.\nTEXT_LOADED_SETTINGS_CHANGED = Auf %s, %d weg.\n"
         "TEXT_HUMMER = Brummer\nSNDDEV_NEXT = %s! Beim n\xC3\xA4" "chsten Start.\n");
    OK(!g_t.count.unknown);
    OK(Both("Hummer loaded: nothing changed.", "Auf Brummer.") && Both("Hummer loaded: 3 settings changed.", "Auf Brummer, 3 weg."));
    OK(Both("Hummer: Next start.", "Hummer! Beim n\xE4" "chsten Start."));  // a sound device named like a menu word keeps its name
    OK(Both("Hummer: hummer blood.", "Brummer: Blut ist brummer."));
    OK(Same("Set Hummer to Rare class."));  // the pattern itself has no translation: nothing of it changes
    // a wrong mark in the file: the English pattern
    Load("TEXT_LOADED_NOTHING_CHANGED = Auf %d.\nTEXT_BLOOD = %s Blut.\nTEXT_HUMMER = Brummer\n");
    OK(g_t.count.marks == 2 && Same("Hummer loaded: nothing changed.") && Same("Hummer: hummer blood."));
}

static void Glued(void)
{
    char s[300], want[300];
    const char *f7 = " Press F7 in play for a new preview.";
    Load("EFFECTS_FILTER_VD_SEPIA = Braun.\nFILTER_F7 = Dr\xC3\xBC" "ck F%d.\nTEXT_HUMMER = Brummer\nDISPLAY_FRAME_PACING_VD_OFF = Nichts.\nWORD_OFF = Aus\n");
    OK(g_t.count.used == 5);
    sprintf(s, "%s%s", OLW_EFFECTS_FILTER_VD_SEPIA, f7);
    OK(Both(s, "Braun. Dr\xFC" "ck F7."));                       // halves
    sprintf(s, "%s%s", OLW_EFFECTS_FILTER_VD_CRT, f7);             // the first half has no translation: it stays, the other shows
    sprintf(want, "%s Dr\xFC" "ck F7.", OLW_EFFECTS_FILTER_VD_CRT);
    OK(Both(s, want));
    sprintf(s, "%s Zzz unknown.", OLW_EFFECTS_FILTER_VD_SEPIA);     // half of it is no text of ours: all of it stays
    OK(Same(s));
    OK(Both("Hummer: Off", "Brummer: Aus") && Both("Hummer, Off", "Brummer, Aus"));
    // whole before halves
    Load("DISPLAY_FRAME_PACING_VD_OFF = Ganz.\nDROPS_DROP_RATE_L = Rate\nWORD_OFF = Aus\n");
    OK(Both("Off: the game's own timing, as before.", "Ganz."));
    // the reason of a grey row, then its line, which look.inc read through the door already
    Load("TEXT_NEEDS_SHADOWS_ON = Braucht Schatten.\nSHADOWS_DARKNESS_D = Wie dunkel. Mehr dazu: 100 %.\nWORD_OFF = Aus\n");
    OK(Both("Needs Shadows on. Wie dunkel.", "Braucht Schatten. Wie dunkel."));
    OK(!g_t.nokeyN);
}

static void Codes(void)
{
    unsigned char a[200], b[200];
    int n, m;
    size_t k;
    Load("TEXT_IT_S_BROKEN_DISCARD = Kaputt. Weg?\nTEXT_TO_MAP = Zur Karte\nTEXT_SUBTITLES_LOOK = Text sieht\nTEXT_LIKE_THIS = so aus.\n");
    OK(g_t.count.used == 4);
    n = DcAskBytes(a, sizeof a, "It's broken. Discard?");  // the Yes / No page must stay
    m = DcAskBytes(b, sizeof b, "Kaputt. Weg?");
    OK(n && m && !memcmp(WdShow(&g_t, a), b, (size_t)m));
    n = MpCompose(a, sizeof a, 0x21, "To Map");  // a glyph in front
    m = MpCompose(b, sizeof b, 0x21, "Zur Karte");
    OK(n && m && !memcmp(WdShow(&g_t, a), b, (size_t)m));
    // two lines
    k = WdEncode(a, sizeof a, "Subtitles look") - 1, a[k++] = 0xFD, WdEncode(b, sizeof b, "like this."), memcpy(a + k, b + 2, 14);
    k = WdEncode(b, sizeof b, "Text sieht") - 1, b[k++] = 0xFD;
    { unsigned char c[40]; const size_t w = WdEncode(c, sizeof c, "so aus."); memcpy(b + k, c + 2, w - 2); k += w - 2; }
    OK(!memcmp(WdShow(&g_t, a), b, k));
    // a glyph alone, a question with no translation: the very pointer
    a[0] = 0, a[1] = 0x80, a[2] = 0xF0, a[3] = 0x21, a[4] = a[5] = 0xFF;
    OK(WdShow(&g_t, a) == a && !g_t.nokeyN);
    DcAskBytes(a, sizeof a, "Take it?");
    OK(WdShow(&g_t, a) == a);
}

static void NoKeys(void)
{
    char s[80];
    int i, bad = 0;
    const char *p;
    Load("WORD_OFF = Aus\n");
    OK(Same("Brand new row") && Same("Brand new row") && Same("12.5 %") && Same("x4") && Same("Back") && Same("Seed 12"));
    OK(g_t.nokeyN == 1 && !strcmp(g_t.nokeyT[0], "Brand new row"));  // once; no number, no key without a translation
    OK(!strcmp(WdText(&g_t, "Aus"), "Aus") && g_t.nokeyN == 1);      // our own translation
    for (i = 0; i < 500; ++i) sprintf(s, "New text number %c%c", 'a' + i % 26, 'a' + i / 26), WdText(&g_t, s);
    OK(g_t.nokeyN == WD_NOKEY);
    // more made texts than places: each right while it is new, and what the last WD_MADE - 1 gave stays
    Load("TEXT_SEED = Saat %lu\n");
    OK(g_t.count.used == 1);
    p = WdText(&g_t, "Seed 1");
    for (i = 2; i < 5000; ++i) {
        char w[40];
        sprintf(s, "Seed %d", i), sprintf(w, "Saat %d", i);
        if (strcmp(WdText(&g_t, s), w)) ++bad;
        if (i == WD_MADE && strcmp(p, "Saat 1")) ++bad;
    }
    OK(!bad);
    p = WdText(&g_t, "Seed 77");
    OK(p == WdText(&g_t, "Seed 77") && p >= g_t.pool && p < g_t.pool + WD_POOL);  // made once; inside the pool (WdBytes knows it by that)
    // long texts: no overrun
    {
        static char big[2000];
        memset(big, 'x', 1500);
        memcpy(big, "Pasted on ", 10);
        OK(WdText(&g_t, big) == big);
        big[240] = 0;
        Load("TEXT_LOADED_NOTHING_CHANGED = %s %s\n");
        OK(WdText(&g_t, big) == big);
    }
}

int main(int argc, char **argv)
{
    FILE *f = fopen(argc > 1 ? argv[1] : "out\\words_fake.txt", "rb");
    if (!f) return printf("no fake language\n"), 1;
    g_len = fread(g_file, 1, sizeof g_file, f);
    fclose(f);
    Patterns();
    Glued();
    Codes();
    NoKeys();
    printf("words_texts_test: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
