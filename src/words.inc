// words.inc - v3.95.0 LOAD (PLAN_WORDS W3 + the row of W6): Interface > Menu Words ([Options] MenuWords): SH4 Refined's own menu
// words from the text\refined.txt of one installed pack. The row names the pack: it is not the active pack ([Content] Pack), so a
// translation works with any art pack. Included after packrows.inc (custom.inc's CuDirList / CuJoin / g_cuDir, u8path.inc).
// - English in, translation out, at the last moment: WdMsg (hkMsgLookup: every Options text the game asks by id), WdBytes (texts drawn by
//   pointer: extramenu.inc pm_text, the pause lists, which never pass hkMsgLookup's bank 0), WdWord (QsSay, MfSay). MsgText, the ini
//   words and every comparison (vlines.inc, discard.inc) keep the English. English chosen = the very same pointer.
// - Two tables. A new one is built in the table that is not live and swapped in at a frame end (WdFrameEnd, the game thread); English
//   is "no table". Bytes the game got stay as they are until the swap after the next one: nothing is ever freed.
// - The pack is read at the first frame end, after the row changed, when the game's language changed, and at custom.inc's re-read (every
//   Options exit) if its files changed. text\<lang>\refined.txt (ja en fr de it es ko) goes before text\refined.txt.
// - v4.2.0 CYR: a file with Cyrillic letters: they are one-byte codes borrowed from signs no text uses (cyr_sim.h), drawn by font.inc while
//   the live table says cyr (CyrReady asked once per read, CyrSet at the swap). The floating menu's own letters (HstText: the editor, a
//   notice in the open menu) do not have them: WdHstWord gives them English then. The row's value stands in Latin letters till the mode is on.
// - Anything wrong (the pack gone, a file locked, too big, not text, a fault) = English and one log line; [Options] MenuWords stays.
#include "words_sim.h"
#ifndef WD_GAME_LANG  // (test\words_load_test.c has its own)
#define WD_GAME_LANG() (((int(__cdecl *)(void))0x413CA0)())  // the Options' language byte: 0 ja, 1 en, 2 fr, 3 de, 4 it, 5 es, 6 ko
#endif
#ifndef WD_READ_FILE
#define WD_READ_FILE ReadFile
#endif
#define WD_PICKS 32
#define WD_SHOWN 24  // letters of a shown pack at most (as the Packs row)
#define WD_VAL_ID (MSG_V65 + 90)  // the value's text id (V65 + 80 .. 95 were reserved and never used)

typedef struct { char folder[CU_NAME_MAX], shown[WD_SHOWN + 4], shownC[WD_SHOWN + 4]; } WdPick;  // v4.2.0 CYR: shownC: while the Cyrillic letters are on
typedef struct { char folder[CU_NAME_MAX]; int lang; struct { DWORD size; FILETIME t; } f[2]; } WdSig;  // what the live table was read from
static WdTable g_wdTab[2];
static WdTable *volatile g_wdLive;  // NULL = English
static int g_wdNext;                // the table the next pack is read into (never the live one, nor the one live before an English)
static WdPick g_wdPick[WD_PICKS];   // the installed packs that hold text\refined.txt, A .. Z
static int g_wdPickN;
static char g_wdIni[CU_NAME_MAX], g_wdSnap[CU_NAME_MAX];  // [Options] MenuWords: the folder ("" = English); as the Options opened
static int g_wdRead, g_wdSnapOn, g_wdLang = -1, g_wdBad;  // g_wdBad: the named pack gave no words (the row's line says so)
static volatile LONG g_wdAsk = 1, g_wdOff;                // read again at the next frame end; off for the session after a fault in a look-up
static WdSig g_wdSig;
static char g_wdSaid[CU_NAME_MAX + 64];  // the last "English is shown" line (each once)
static HANDLE g_wdFile = INVALID_HANDLE_VALUE;
static BYTE *g_wdBuf;
static BYTE g_wdVal[64];
static DWORD g_wdIds[2];
static int g_wdDescId[4], g_wdIdsMade;
static int g_wdCyr;  // v4.2.0 CYR: the live table has Cyrillic letters (CyrSet was told so)

// ---------------------------------------------------------------- the look-ups
static void WdLookFault(void)
{
    InterlockedExchangePointer((PVOID volatile *)&g_wdLive, NULL);
    if (!InterlockedExchange(&g_wdOff, 1)) Log("words: a fault while a text was looked up: English for this session");
}
static const char *WdWord(const char *english)
{
    WdTable *t = g_wdLive;
    if (!t) return english;
    __try {
        return WdText(t, english);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        WdLookFault();
    }
    return english;
}
static const char *WdHstWord(const char *english) { return g_wdCyr ? english : WdWord(english); }  // v4.2.0 CYR: for a text HstText draws
static const BYTE *WdBytes(const BYTE *msg)
{
    WdTable *t = g_wdLive;
    if (!t || ((const char *)msg >= t->pool && (const char *)msg < t->pool + WD_POOL) || WfOwn(msg)) return msg;  // (translated already; v3.95.0 MERGE: or a cut text)
    __try {
        return WdShow(t, msg);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        WdLookFault();
    }
    return msg;
}
// hkMsgLookup's answer. The 8 callers of 0x50C440 keep nothing in eax / ecx / edx / flags over the call, and the stock function calls on
// itself (0x5230C0, 0x5736D0): a plain cdecl call is safe there, as MsgText was.
static const BYTE *__cdecl WdMsg(int id)
{
    const BYTE *m = MsgText(id);
    if (!g_wdLive) return m;
    return WfMsg(id, id != WD_VAL_ID ? WdBytes(m) : m);  // (the row's value is a pack's name, never a menu word)  // v3.95.0 FIT: + WfMsg
}
// v4.5.0: the row Blood Colour keeps the game's own label (bank 0, message 0x2C), so a translation never reached it: with one on, its word
// stands there; English, or no word for it: the game's text in the game's language. Every other message of the game: Playable Eileen's, if she has one
static const BYTE *__cdecl WdGameMsg(int bank, int id)
{
    if (!bank && id == 0x2C && g_wdLive) {
        const BYTE *const own = OlText(MSG_V53 + OLT_BLOOD_L), *const w = WdBytes(own);
        if (w != own) return WfMsg(id, w);  // (cut to its row like the others)
    }
    return PeMsgText(bank, id);
}
static int WdOn(void) { return g_wdLive != NULL; }  // v3.95.0 FIT
static int WdPooled(const BYTE *msg) { const WdTable *t = g_wdLive; return t && (const char *)msg >= t->pool && (const char *)msg < t->pool + WD_FULL; }  // v3.95.0 MERGE: not the made texts behind WD_FULL: their places are used again (WfPmFit keeps a cut by pointer)
static const BYTE *WdValText(void) { return g_wdVal; }  // MsgText
// v3.95.0 TEXTS: for the translators: the texts this table saw on the screen that no key names, once (its swap, the session's end)
static void WdNoKeyLine(void)
{
    WdTable *t = g_wdLive;
    char s[WD_NOKEY_SAY * 68];
    int i, o = 0;
    if (!t || !t->nokeyN) return;
    s[0] = 0;
    for (i = 0; i < t->nokeyN && i < WD_NOKEY_SAY; ++i) o += sprintf_s(s + o, sizeof s - o, "%s\"%s\"", i ? ", " : "", t->nokeyT[i]);
    Log("words: %d texts have no key yet: %s%s (names of packs, presets and devices may be among them)", t->nokeyN, s, i < t->nokeyN ? ", ..." : "");
    t->nokeyN = 0;
}

// ---------------------------------------------------------------- the packs
// UTF-8 -> the letters the game draws, cut to WD_SHOWN; returns the letters it cannot draw (shown as "?")
// v4.2.0 CYR: cyr 0: a Cyrillic name in Latin letters ("Russkij"); 1: with the borrowed codes, for when they are drawn
static int WdShownName(const char *s, size_t n, char *out, int cyr)
{
    char b[WD_SHOWN + 8];
    size_t i = 0;
    int k = 0, bad = 0;
    while (i < n && k <= WD_SHOWN) {
        unsigned cp;
        char add[8];
        int used = WdUtf8((const unsigned char *)s + i, n - i, &cp), got;
        if (!used) used = 1, cp = 0;
        i += (size_t)used;
        if (cp >= 0x300 && cp <= 0x36F && k) {
            const unsigned char c = WdCompose(cp, b[k - 1], cyr);
            if (c) b[k - 1] = (char)c;
            continue;
        }
        if (!cyr && CyrIsCp(cp) && CyrLatin(cp)) strcpy_s(add, sizeof add, CyrLatin(cp)), got = (int)strlen(add);
        else if ((got = WdLetter(cp, add, cyr)) == 0) add[0] = '?', got = 1, ++bad;
        if (k + got > WD_SHOWN + 1) got = WD_SHOWN + 1 - k;
        memcpy(b + k, add, (size_t)got);
        k += got;
    }
    if (k > WD_SHOWN) memcpy(b + WD_SHOWN - 3, "...", 3), k = WD_SHOWN;
    b[k] = 0;
    strcpy_s(out, WD_SHOWN + 4, b);
    return bad;
}
static int WdWordThenEq(const char *p, const char *e)  // "author =": the next part of the header starts here
{
    const char *q = p;
    while (q < e && ((*q >= 'a' && *q <= 'z') || (*q >= 'A' && *q <= 'Z'))) ++q;
    if (q == p) return 0;
    while (q < e && (*q == ' ' || *q == '\t')) ++q;
    return q < e && *q == '=';
}
// the header's "language = Polski   author = ..." (a "#" line or a line of its own, before the first key); 1 = out holds it
static int WdLanguage(const char *t, size_t n, char *out, int cyr)
{
    const char *p = t, *end = t + n;
    if (n >= 3 && !memcmp(p, "\xEF\xBB\xBF", 3)) p += 3;
    while (p < end) {
        const char *e = p, *q, *v;
        while (e < end && *e != '\r' && *e != '\n') ++e;
        for (q = p; q + 8 < e; ++q) {
            if (_strnicmp(q, "language", 8) || (q > p && q[-1] != ' ' && q[-1] != '\t' && q[-1] != '#')) continue;
            v = q + 8;
            while (v < e && (*v == ' ' || *v == '\t')) ++v;
            if (v == e || *v != '=') continue;
            ++v;
            while (v < e && (*v == ' ' || *v == '\t')) ++v;
            for (q = v; q < e && !((q == v || q[-1] == ' ' || q[-1] == '\t') && WdWordThenEq(q, e)); ++q) {}
            while (q > v && (q[-1] == ' ' || q[-1] == '\t')) --q;
            return q > v && !WdShownName(v, (size_t)(q - v), out, cyr);
        }
        if (p < e && *p != '#') return 0;  // the first key
        p = e < end ? e + 1 : e;
    }
    return 0;
}
// custom\<folder>\text\[<lang>\]refined.txt; 0 = does not fit
static int WdPath(const char *folder, const char *lang, char *out)
{
    char a[MAX_PATH], b[MAX_PATH];
    if (!g_cuDir[0] || !CuJoin(a, sizeof a, g_cuDir, folder) || !CuJoin(b, sizeof b, a, "text")) return 0;
    if (lang) {
        if (!CuJoin(a, sizeof a, b, lang)) return 0;
        strcpy_s(b, sizeof b, a);
    }
    return CuJoin(out, MAX_PATH, b, "refined.txt");
}
static HANDLE WdOpen(const char *path) { return U8CreateFile(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, OPEN_EXISTING, 0); }
static void WdCloseAll(void)
{
    if (g_wdFile != INVALID_HANDLE_VALUE) CloseHandle(g_wdFile);
    g_wdFile = INVALID_HANDLE_VALUE;
    free(g_wdBuf);
    g_wdBuf = NULL;
}
static int WdPickOf(const char *folder)
{
    int i;
    for (i = 0; i < g_wdPickN; ++i)
        if (!CuStrICmp(g_wdPick[i].folder, folder)) return i;
    return -1;
}
static void WdListNow(void)
{
    CuDirEnt *v = NULL;
    const int n = g_cuDir[0] ? CuDirList(g_cuDir, "*", 1, &v) : 0;
    int i, j;
    g_wdPickN = 0;
    for (i = 0; i < n && g_wdPickN < WD_PICKS; ++i) {
        WdPick *p = &g_wdPick[g_wdPickN];
        char path[MAX_PATH], head[2048];
        DWORD got = 0, a;
        if (v[i].name[0] == '_' || !U8NameOk(v[i].name) || CuKindOf(v[i].name) != CU_KIND_NONE) continue;  // (as the packs: "_" is off)
        if (!WdPath(v[i].name, NULL, path) || (a = U8GetAttr(path)) == INVALID_FILE_ATTRIBUTES || (a & FILE_ATTRIBUTE_DIRECTORY)) continue;
        strcpy_s(p->folder, sizeof p->folder, v[i].name);
        WdShownName(p->folder, strlen(p->folder), p->shown, 0);
        if (WdShownName(p->folder, strlen(p->folder), p->shownC, 1)) strcpy_s(p->shownC, sizeof p->shownC, p->shown);  // v4.2.0 CYR
        g_wdFile = WdOpen(path);
        if (g_wdFile != INVALID_HANDLE_VALUE) {
            char lang[WD_SHOWN + 4];
            if (WD_READ_FILE(g_wdFile, head, sizeof head, &got, NULL) && WdLanguage(head, got, lang, 0) && CuStrICmp(lang, OLW_INTERFACE_MENU_WORDS_V_ENGLISH)) {
                for (j = 0; j < g_wdPickN && CuStrICmp(g_wdPick[j].shown, lang); ++j) {}
                if (j == g_wdPickN) {  // (a language named twice: the second shows its folder)
                    strcpy_s(p->shown, sizeof p->shown, lang);
                    strcpy_s(p->shownC, sizeof p->shownC, WdLanguage(head, got, lang, 1) ? lang : p->shown);  // v4.2.0 CYR
                }
            }
            CloseHandle(g_wdFile);
            g_wdFile = INVALID_HANDLE_VALUE;
        }
        ++g_wdPickN;
    }
    free(v);
}
static void WdList(void)
{
    __try {
        WdListNow();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        static LONG s_q;
        WdCloseAll();
        if (LogQuota(&s_q, 3)) Log("words: a fault while the packs were listed (code %08lX)", GetExceptionCode());
    }
}

// ---------------------------------------------------------------- reading a pack
// one file into t: 1 = read, 0 = not there, else *why
static int WdFileInto(WdTable *t, const char *path, const char **why)
{
    DWORD size, got = 0;
    int r;
    g_wdFile = WdOpen(path);
    if (g_wdFile == INVALID_HANDLE_VALUE) {
        const DWORD err = GetLastError();
        if (err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND) return 0;
        *why = "its refined.txt could not be opened";
        return -1;
    }
    size = GetFileSize(g_wdFile, NULL);
    if (size == INVALID_FILE_SIZE || size > WD_FILE_MAX) {
        WdCloseAll();
        *why = "its refined.txt is over 512 KB";
        return -1;
    }
    g_wdBuf = (BYTE *)malloc(size + 1);
    if (!g_wdBuf || (size && (!WD_READ_FILE(g_wdFile, g_wdBuf, size, &got, NULL) || got != size))) {
        WdCloseAll();
        *why = "its refined.txt could not be read";
        return -1;
    }
    r = WdRead(t, g_wdBuf, got);
    WdCloseAll();
    if (r != WD_OK) {
        *why = r == WD_FILE_BIG ? "its refined.txt is over 512 KB" : "its refined.txt is not saved as UTF-8";
        return -1;
    }
    return 1;
}
static const char *WdLangDir(int lang)
{
    static const char *const kDir[7] = { "ja", "en", "fr", "de", "it", "es", "ko" };  // the game's language order (its message_*_j b f g i s k files)
    return (unsigned)lang < 7 ? kDir[lang] : NULL;
}
static void WdSigOf(const char *folder, int lang, WdSig *s)
{
    int i;
    memset(s, 0, sizeof *s);
    strcpy_s(s->folder, sizeof s->folder, folder);
    s->lang = lang;
    for (i = 0; i < 2; ++i) {
        char path[MAX_PATH];
        WIN32_FILE_ATTRIBUTE_DATA a;
        if ((i && !WdLangDir(lang)) || !WdPath(folder, i ? WdLangDir(lang) : NULL, path) || !U8GetAttrEx(path, &a)) continue;
        s->f[i].size = a.nFileSizeLow + 1, s->f[i].t = a.ftLastWriteTime;
    }
}
static int WdLoad(WdTable *t, const char *folder, int lang, const char **why)
{
    __try {
        char path[MAX_PATH];
        int r = 0, any = 0, cyr = 0;
    again:
        *why = "its folder or its text\\refined.txt is gone";
        WdClear(t);
        t->cyr = cyr;
        if (WdLangDir(lang) && WdPath(folder, WdLangDir(lang), path) && (r = WdFileInto(t, path, why)) < 0) return 0;
        any |= r;
        if (!WdPath(folder, NULL, path) || (r = WdFileInto(t, path, why)) < 0) return 0;
        any |= r;
        if (!any) return 0;
        if (t->cyrSeen && !cyr && CyrReady()) {  // v4.2.0 CYR: a text of a key has Cyrillic letters and they can be drawn: once more, with them
            cyr = 1, any = 0;
            goto again;
        }
        if (!t->count.used) {
            *why = "no line of its refined.txt could be used";
            return 0;
        }
        return 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        WdCloseAll();
        *why = "a fault while its refined.txt was read";
        return 0;
    }
}

// ---------------------------------------------------------------- the swap (WdFrameEnd)
static void WdMeasureAgain(void)  // what keeps a width or a drawn name over frames
{
    int lp;
    WfForget();  // v3.95.0 FIT: wordfit.inc
    for (lp = 0; lp < LP_MAX; ++lp) VbxForget(lp);
    LkWordsChanged();    // look.inc: the page strip's names
}
static void WdValue(void);
static void WdCyrTo(int on)  // v4.2.0 CYR: right before the live table changes
{
    CyrSet(on);
    g_wdCyr = on;
}
static void WdSwap(WdTable *t)
{
    const int cyrWas = g_wdCyr;
    if (t == g_wdLive) return;
    WdNoKeyLine();  // v3.95.0 TEXTS
    WdCyrTo(t && t->cyr);
    InterlockedExchangePointer((PVOID volatile *)&g_wdLive, t);
    if (g_wdCyr != cyrWas) WdValue();
    if (t) g_wdNext = t == &g_wdTab[0];
    WdMeasureAgain();
}
static void WdValue(void)  // the row's value: English, or the pack's shown name
{
    const int i = g_wdIni[0] ? WdPickOf(g_wdIni) : -1;
    Encode(g_wdVal, sizeof g_wdVal, i < 0 ? OLW_INTERFACE_MENU_WORDS_V_ENGLISH : g_wdCyr ? g_wdPick[i].shownC : g_wdPick[i].shown);
}
static void WdReadIni(void)
{
    char v[MAX_PATH];
    if (g_wdRead) return;
    g_wdRead = 1;
    if (g_iniFallback) return;
    GetPrivateProfileStringA("Options", "MenuWords", "", v, sizeof v, g_iniPath);
    U8Normalize(v, sizeof v);
    if (strlen(v) < sizeof g_wdIni && !strpbrk(v, "\\/:*?\"<>|") && strcmp(v, ".") && strcmp(v, "..")) strcpy_s(g_wdIni, sizeof g_wdIni, v);  // a plain folder name only
}
static void WdStep(void)
{
    const int lang = WD_GAME_LANG();
    const char *why = NULL;
    WdTable *t = &g_wdTab[g_wdNext];
    WdSig sig, after;
    if (!InterlockedExchange(&g_wdAsk, 0) && (!g_wdIni[0] || lang == g_wdLang)) return;
    g_wdLang = lang;
    WdReadIni();
    WdList();
    WdValue();
    g_wdBad = 0;
    if (!g_wdIni[0]) {
        if (g_wdLive) Log("words: Menu Words: English");
        g_wdSaid[0] = 0;
        WdSwap(NULL);
        return;
    }
    WdSigOf(g_wdIni, lang, &sig);
    if (g_wdLive && !memcmp(&sig, &g_wdSig, sizeof sig)) return;
    if (WdLoad(t, g_wdIni, lang, &why)) {
        const WdCount *c = &t->count;
        g_wdSig = sig;
        g_wdSaid[0] = 0;
        Log("words: Menu Words: the pack \"%s\": %d of %d texts translated (%d longer than best); not used: %d unknown, %d double, %d empty, %d broken, "
            "%d with letters the game cannot draw, %d with other %% marks, %d too long%s", g_wdIni, c->used, WD_KEYS_N, c->longer, c->unknown,
            c->doubled, c->empty, c->badline, c->letters, c->marks, c->toolong, t->cyr ? "; with Cyrillic letters" : "");
        WdSwap(t);
    } else {
        char said[sizeof g_wdSaid];
        g_wdBad = 1;
        _snprintf_s(said, sizeof said, _TRUNCATE, "%s: %s", g_wdIni, why);
        if (strcmp(said, g_wdSaid)) Log("words: Menu Words: the pack \"%s\": %s: English is shown ([Options] MenuWords is kept)", g_wdIni, why);
        strcpy_s(g_wdSaid, sizeof g_wdSaid, said);
        WdSwap(NULL);
    }
    WdSigOf(g_wdIni, lang, &after);  // v4.2.0 CYR: a Cyrillic pack is read twice: a file that changed meanwhile is read again at the next frame end
    if (memcmp(&after, &sig, sizeof sig)) InterlockedExchange(&g_wdAsk, 1);
}
static void WdFrameEnd(void)  // FrameEndC, after WartFrameEnd (custom.inc's re-read), the game thread
{
    if (g_wdOff) {
        if (g_wdCyr) WdCyrTo(0), WdValue();  // v4.2.0 CYR: the fault left English
        return;
    }
    __try {
        WdStep();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        WdCloseAll();
        WdLookFault();
    }
}
static void WdRescan(void) { InterlockedExchange(&g_wdAsk, 1); }  // custom.inc CuRescanNow

// ---------------------------------------------------------------- the row (layout.inc OlSrcNew; as obscure.inc's)
static void WdChoose(const char *folder, const char *from)
{
    BOOL ok = FALSE;
    if (!CuStrICmp(folder, g_wdIni)) return;
    strcpy_s(g_wdIni, sizeof g_wdIni, folder);
    if (!g_iniFallback) ok = WritePrivateProfileStringA("Options", "MenuWords", g_wdIni, g_iniPath);
    Log("words: Menu Words -> %s (%s)%s", g_wdIni[0] ? g_wdIni : "English", from, ok ? "" : ": could not be saved in SH4Refined.ini, for this session only");
    g_wdBad = 0;
    WdValue();
    InterlockedExchange(&g_wdAsk, 1);
}
static int __cdecl WdRowIn(BYTE *cfg, int count)
{
    char to[CU_NAME_MAX];
    int v;
    (void)cfg;
    (void)count;
    v = StepValue(g_wdIni[0] ? WdPickOf(g_wdIni) + 1 : 0, g_wdPickN + 1);  // (a pack that is gone stands at English's place)
    if (v < 0) return 0;
    strcpy_s(to, sizeof to, v ? g_wdPick[v - 1].folder : "");
    WdChoose(to, "Options");
    return 0;
}
static int __cdecl WdRowGet(void) { return 0; }  // one text id, its words follow the choice
static void WdIdsMake(void)
{
    if (g_wdIdsMade) return;
    g_wdDescId[0] = Ol4Add(OLW_INTERFACE_MENU_WORDS_VD_ENGLISH);
    g_wdDescId[1] = Ol4Add(OLW_WORDS_NONE_D);
    g_wdDescId[2] = Ol4Add(OLW_INTERFACE_MENU_WORDS_D);
    g_wdDescId[3] = Ol4Add(OLW_WORDS_BAD_D);
    g_wdIds[0] = g_wdIds[1] = WD_VAL_ID;
    WdValue();
    g_wdIdsMade = 1;
}
static int __cdecl WdRowDesc(void)
{
    WdIdsMake();
    return g_wdDescId[g_wdIni[0] ? (g_wdBad ? 3 : 2) : g_wdPickN ? 0 : 1];
}
static void WdFillRow(DWORD *r, int label)
{
    WdReadIni();
    WdIdsMake();
    FillRow(r, WdRowIn, WdRowGet, g_wdIds, 2, label, WdRowDesc);
}
static void WdSnapshot(void)  // ResetPages: the Options open; a pack copied in since is offered
{
    WdReadIni();
    WdList();
    WdValue();
    strcpy_s(g_wdSnap, sizeof g_wdSnap, g_wdIni);
    g_wdSnapOn = 1;
}
static int WdChanged(void) { return g_wdSnapOn && g_snapOn && CuStrICmp(g_wdIni, g_wdSnap) != 0; }  // PadChanged, OlSrcChanged
static void WdDiscard(void) { if (WdChanged()) WdChoose(g_wdSnap, "Options: No at the exit"); }
