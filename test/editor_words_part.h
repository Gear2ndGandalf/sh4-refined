// v3.114.0 C1: the editor in a made-up language (every English sentence another one): what is drawn may hold no plain a e i o u c n,
// but for names of packs and of the pad's buttons. Included by editor_test.c before Crash / main.
static int g_wdSaw, g_wdPlain, g_wdOut;
static void Fill(const char *s, int cap, char *out)  // the made-up words of an English text; its % marks and {n} stay
{
    int k = 0;
    static const char *const kFrom = "aeiouAEIOUcCnN";
    static const char *const kTo[14] = { "\xC3\xA0", "\xC3\xA9", "\xC3\xAE", "\xC3\xB6", "\xC3\xBC", "\xC3\x80", "\xC3\x89", "\xC3\x8E", "\xC3\x96", "\xC3\x9C",
                                         "\xC3\xA7", "\xC3\x87", "\xC3\xB1", "\xC3\x91" };
    while (*s && k < cap - 8) {
        if (*s == '%') { do out[k++] = *s++; while (*s && !strchr("diouxXeEfgGcsp%", *s)); if (*s) out[k++] = *s++; continue; }
        if (*s == '{' && s[1] && s[2] == '}') { memcpy(out + k, s, 3), k += 3, s += 3; continue; }
        if (strchr(kFrom, *s)) { const char *t = kTo[strchr(kFrom, *s) - kFrom]; while (*t) out[k++] = *t++; }
        else out[k++] = *s;
        ++s;
    }
    out[k] = 0;
}
static void WordsLoad(void)
{
    static char file[WD_FILE_MAX];
    size_t n = 0;
    int i;
    for (i = 0; i < WD_KEYS_N; ++i) {
        char t[600];
        const char *en = kWdKeys[i].en;
        while (*en == ' ') ++en;
        Fill(en, sizeof t, t);
        {   // and 30 % longer (o with a stroke): a translation is often longer than the English
            int p = (int)strlen(en) * 3 / 10;
            size_t l = strlen(t);
            if (p > 1) t[l++] = ' ';
            while (--p > 0 && l + 3 < sizeof t) t[l++] = '\xC3', t[l++] = '\xB8';
            t[l] = 0;
        }
        n += (size_t)snprintf(file + n, sizeof file - n, "%s = %s\n", kWdKeys[i].key, t);
    }
    WdClear(&g_wt);
    T(n < sizeof file - 1 && WdRead(&g_wt, file, n) == WD_OK);
}
static const char *const kWordsNames[] = { "My Edit", "Both", "Theirs", "Caf", "Cross", "Circle", "Square", "Triangle", "Options", "Start", "Menu",
                                           "View", "LB", "RB", "L1", "R1" };
static void WordsSaw(const char *s, int n, float x, float w, float screen)
{
    char t[300], *p;
    int k;
    if (!g_wdOnT || !g_edeOn || n <= 0 || n >= (int)sizeof t) return;
    memcpy(t, s, (size_t)n), t[n] = 0, ++g_wdSaw;
    if ((x < -1.0f || x + w > screen + 1.0f) && ++g_wdOut <= 8) printf("  off the screen (%.0f + %.0f of %.0f): \"%s\"\n", x, w, screen, t);
    for (k = 0; k < (int)(sizeof kWordsNames / sizeof *kWordsNames); ++k)
        while ((p = strstr(t, kWordsNames[k])) != NULL) memset(p, ' ', strlen(kWordsNames[k]));
    for (p = t; *p;) {
        int len = 0, plain = 0;
        while (*p && !isalpha((unsigned char)*p) && !(*p & 0x80)) ++p;
        for (; *p && (isalpha((unsigned char)*p) || (*p & 0x80)); ++p, ++len)
            if (strchr("aeioucnAEIOUCN", *p)) plain = 1;
        if (len > 1 && plain) {
            if (++g_wdPlain <= 30) printf("  still English: \"%.*s\"\n", n, s);
            return;
        }
    }
}
static int WordsKnown(const char *s)  // a text of the editor's tables has a key, and the look-up gives another one
{
    const char *t;
    if (!s || !has2(s)) return 1;
    t = WdText(&g_wt, s);
    if (t == s && WdFind(&g_wt, s) < 0) { printf("  no key: \"%s\"\n", s); return 0; }
    return 1;
}
#define ALL(tab, what) do { int i_; for (i_ = 0; i_ < (int)(sizeof tab / sizeof tab[0]); ++i_) T(WordsKnown(what)); } while (0)
static void Words(void)
{
    int i, k, page, pad;
    WordsLoad();
    ALL(kEdeText, kEdeText[i_]); ALL(kEdpWords, kEdpWords[i_]); ALL(kEdWhy, kEdWhy[i_]); ALL(kEdNumName, kEdNumName[i_]); ALL(kEdDoorName, kEdDoorName[i_]);
    ALL(kEdAddName, kEdAddName[i_]); ALL(kEdnWhy, kEdnWhy[i_]); ALL(kEdsWhy, kEdsWhy[i_]);
    ALL(kNthKinds, kNthKinds[i_].name); ALL(kNthItems, kNthItems[i_].name); ALL(kEdItemNames, kEdItemNames[i_].name); ALL(kEdRoomNames, kEdRoomNames[i_].to);
    for (i = 0; kEdObjNames[i].name; ++i) T(WordsKnown(kEdObjNames[i].name));
    for (i = 1; i < EDC_N; ++i) T(WordsKnown(EdcWhyOf(i)));
    for (i = 0; i < 20; ++i) for (k = 0; k < 4; ++k) T(WordsKnown(EdEnemyName(i, k)));
    // a sentence of its own, a number and a name in one, a translated name in a sentence, the number of a second name
    g_wdOnT = 1;
    T(strstr(EdeW("Monster 3"), "M\xF6\xF1st\xE9r 3") != NULL);
    T(strstr(EdeW("Door to the living room (2)"), "r\xF6\xF6m") != NULL && strstr(EdeW("Door to the living room (2)"), " (2)") != NULL && !strchr(EdeW("Door to the living room (2)"), 'o'));
    T(!strcmp(EdeW("Theirs"), "Theirs"));
    if (g_dog < 0) { g_wdOnT = 0; return; }
    // everything the editor draws, in every state, by keys and by the controller
    for (pad = 0; pad < 4; ++pad) {
        g_w = pad & 2 ? 640.0f : 1280.0f, g_h = pad & 2 ? 480.0f : 720.0f;  // 16:9 and a small 4:3
        if (pad) Leave();
        NewRoom();
        g_edePad = pad & 1, Tick(2);
        for (i = 0; i < g_edeN; ++i) {
            g_edeSt.sel = i, g_edeSt.st = EDE_CHOSEN, EdeFresh(), g_edePad = pad & 1, Tick(1);
            for (page = 0; page < 2; ++page) {
                g_edeSt.page = page, g_edeSt.st = EDE_PANEL, EdeFresh();
                for (k = 0; k < g_edeRows; ++k) g_edeSt.focus = k, g_edePad = pad & 1, Tick(1);
            }
            g_edeSt.page = 0, g_edeSt.st = EDE_CHOSEN;
        }
        g_edeSt.st = EDE_LIST, g_edeSt.sel = -1, EdeFresh();
        for (k = 0; k < g_edeListN; ++k) g_edeSt.item = k, g_edePad = pad & 1, Tick(1);
        g_edeSt.st = EDE_ASK, g_edeSt.ask = 0, g_edePad = pad & 1, Tick(1);
        g_edeSt.st = EDE_OURS, g_edePad = pad & 1, Tick(1);
        g_edeSt.st = EDE_LOOK, g_edeSt.sel = -1;
        EdeNameAsk(""), g_edePad = pad & 1, Tick(1);
        g_edeSt.st = EDE_LOOK, g_edeName.on = 0, g_typing = 1, EdeFresh();
        g_edeSt.st = EDE_HELD, g_edeSt.sel = g_dog, g_edeSt.ring = 1, g_edePad = pad & 1, Tick(1), g_edeSt.ring = 0, g_edeSt.st = EDE_LOOK;
    }
    Leave(); NewRoom(); HoldDog(); Tick(2); g_mlNow = 0, Tick(2);
    Leave(); NewRoom(); if (AddOne(NTH_ENEMY) >= 0) Tick(3); KeyTap(0x1C); Tick(2);
    Leave(); NewRoom(); if (AddOne(NTH_ITEM) >= 0) Tick(3); KeyTap(0x1C); Tick(2);
    g_w = 640, g_h = 480, Tick(2);  // the longest notices on a small picture: their chip shrinks
    for (k = 0; k < 250; ++k) g_mhSay[k] = k % 9 == 8 ? ' ' : 'w';
    g_mhSay[250] = 0, g_mhSayT = GetTickCount() + 2000, Tick(1);  // longer than any picture is wide: never past its edge
    // the notices (MfSay has the words itself)
    for (i = 0; i < EDS_N; ++i) if (kEdsWhy[i][0]) MfSay(kEdsWhy[i]), Tick(1);
    MfSay("The pack could not be written (Windows error 5): nothing was saved."), Tick(1);
    T(strstr(g_mhSay, "\xF6") != NULL && !strstr(g_mhSay, "pack could"));
    Leave();
    T(g_wdSaw > 500);
    T(g_wdPlain == 0);
    T(g_wdOut == 0);
    printf("words: %d texts drawn, %d with English\n", g_wdSaw, g_wdPlain);
    g_w = 1280, g_h = 720, g_wdOnT = 0; NoMaker(), Unread(), g_cuActive[0] = 0, g_edePack[0] = 0;
}
