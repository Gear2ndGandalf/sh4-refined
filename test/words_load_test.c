// v3.95.0 LOAD: native test of src\words.inc (Interface > Menu Words) on a scratch folder under test\out, with custom.inc, u8path.inc,
// words_sim.h and ol_words.h as the dll has them; the game, the rows and the log are stand-ins. build: test\build_words_load_test.cmd
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "../src/ol_words.h"
#include "../src/wideart_sim.h"
// ---- the dll's parts custom.inc uses (stubs)
#define OWN_DIR "SH4Refined"
static char g_dir[MAX_PATH], g_iniPath[MAX_PATH], g_wartDir[MAX_PATH];
static HMODULE g_self;  // v3.72 UN372: NULL here: custom.inc takes g_dir (the test root) as the folder
static int g_iniFallback;
#include "../src/ownpath_sim.h"  // v3.76 L2: the path table (custom.inc's stock font places)
static char g_ownBuf[MAX_PATH];
static const char *g_own = g_ownBuf;
static void OwnNoteOld(int id) { (void)id; }
static int OwnWriteDir(int id, char *out, size_t n) { (void)id, (void)out, (void)n; return 0; }
static DWORD g_wartFrame;
static char g_logBuf[1 << 16];
static size_t g_logLen;
static int g_syncs;
static void Log(const char *fmt, ...)
{
    va_list a;
    int n;
    va_start(a, fmt);
    n = _vsnprintf_s(g_logBuf + g_logLen, sizeof g_logBuf - g_logLen, _TRUNCATE, fmt, a);
    va_end(a);
    if (n > 0) g_logLen += (size_t)n;
    if (g_logLen + 2 < sizeof g_logBuf) g_logBuf[g_logLen++] = '\n', g_logBuf[g_logLen] = 0;
}
#define LogV Log
static int LogQuota(volatile LONG *n, LONG max) { return InterlockedIncrement(n) <= max * 100; }
typedef struct { const BYTE *hdr; BYTE *d3d; const BYTE *l0; DWORD n; unsigned w, h, fmt; } WartOrig;
static int WartOrigOf(const BYTE *hdr, const BYTE *rec, int sel, const void *bound, WartOrig *o, char *why, size_t whyN)
{
    (void)hdr, (void)rec, (void)sel, (void)bound, (void)o, (void)why, (void)whyN;
    return 0;
}
static const char *MwWhat(DWORD site) { (void)site; return "test"; }

// v3.68 FIX2 (CU368-CAP-001): the live set's allocator, made to fail on demand
static int g_failAlloc;
static void *TestRealloc(void *p, size_t n) { return g_failAlloc ? NULL : realloc(p, n); }
#define CU_REALLOC TestRealloc
#include "../src/u8path.inc"  // v3.72 UN372
#include "../src/custom_sim.h"
#include "../src/custom.inc"
// v3.70 P2: handshake.inc's hooks are not under test here (test\handshake_test.c: the formats)
static void HsNotesReset(void) {}
static void HsNote(const char *kind, int layer, const char *key, const char *path, unsigned long long size, long long mtime, const char *result, const char *detail) { (void)kind; (void)layer; (void)key; (void)path; (void)size; (void)mtime; (void)result; (void)detail; }
static void HsNoteOffPack(const char *name, const char *why) { (void)name; (void)why; }
static long long HsUnixOf(const FILETIME *ft) { (void)ft; return 0; }
static void HsScanDone(void) {}
static void HsMarkRefused(const char *path, unsigned long long size, long long mtime, const char *why) { (void)path; (void)size; (void)mtime; (void)why; }  // v3.70 MERGE
static void HsNoteFile(const char *kind, int layer, const char *key, const char *path, const char *result, const char *detail) { (void)kind; (void)layer; (void)key; (void)path; (void)result; (void)detail; }  // v3.70 MERGE
static void WartCuSync(int quiet) { (void)quiet; ++g_syncs; }
static int g_fnReloads;  // v3.68 C YC368: font.inc FnCustomChanged (the sheet chosen again after Your Content switched)
static void FnCustomChanged(void) { ++g_fnReloads; }
#include "../src/preset_sim.h"
// ---- the dll's parts words.inc uses (stand-ins)
#define MSG_V65 0x9000
#define MSG_A 0x7001
#define LP_MAX 50
static int g_snapOn = 1, g_checks, g_fails, g_forgets, g_strips, g_lang = 1, g_faultRead, g_step, g_ol4n;
static BYTE g_txt[8][300], g_ol4[8][300];
static const char *g_ol4s[8];
static void Encode(BYTE *out, size_t n, const char *s);
static const char *WdWord(const char *english);
static const BYTE *WdBytes(const BYTE *msg), *WdValText(void);
static const BYTE *__cdecl MsgText(int id) { return id == MSG_V65 + 90 ? WdValText() : g_txt[id - MSG_A]; }
static void VbxForget(int lp) { (void)lp; ++g_forgets; }
static void LkWordsChanged(void) { ++g_strips; }
static void WfForget(void) {}  // v3.95.0 FIT: wordfit.inc (test\words_fit_test.c)
static int WfOwn(const BYTE *p) { (void)p; return 0; }  // v3.95.0 MERGE
static const BYTE *WfMsg(int id, const BYTE *m) { (void)id; return m; }
static int Ol4Add(const char *s) { g_ol4s[g_ol4n] = s; Encode(g_ol4[g_ol4n], 300, s); return g_ol4n++; }
static void FillRow(DWORD *r, const void *in, const void *get, const DWORD *ids, int n, int label, const void *desc)
{ r[0] = (DWORD)(ULONG_PTR)in, r[1] = (DWORD)(ULONG_PTR)get, r[2] = 0, r[3] = (DWORD)(ULONG_PTR)ids, r[4] = n, r[5] = label, r[6] = (DWORD)(ULONG_PTR)desc; }
static int StepValue(int v, int n) { return g_step < 0 ? (v + n - 1) % n : (v + 1) % n; }
static BOOL TestRead(HANDLE f, void *b, DWORD n, DWORD *got, OVERLAPPED *o)
{
    if (g_faultRead) *(volatile int *)8 = 1;
    return ReadFile(f, b, n, got, o);
}
static int g_cyrCan = 1, g_cyrAsked, g_cyrOn, g_cyrSets, g_cyrEarly;  // v4.2.0 CYR: font.inc
static const char *g_cyrEdit;  // the plain file of Russian gets this text between the two reads
static void PutS(const char *rel, const char *s);
static int CyrReady(void)
{
    ++g_cyrAsked;
    if (g_cyrEdit) PutS("Russian\\text\\refined.txt", g_cyrEdit), g_cyrEdit = NULL;
    return g_cyrCan;
}
static void CyrSet(int on);
static int g_bloodTxt = 1;  // v4.5.0: the label of the row Blood Colour (here one of the test's texts), and what the game's own look-up gives
static BYTE g_gameTxt[4];
#define MSG_V53 0x6000
enum { OLT_BLOOD_L = 9 };
static const BYTE *OlText(int id) { return id == MSG_V53 + OLT_BLOOD_L ? g_txt[g_bloodTxt] : NULL; }
static const BYTE *__cdecl PeMsgText(int bank, int id) { (void)bank, (void)id; return g_gameTxt; }
#define WD_READ_FILE TestRead
#define WD_GAME_LANG() g_lang
#include "../src/words.inc"
static const WdTable *g_cyrLive;
static void CyrSet(int on) { g_cyrOn = on, ++g_cyrSets, g_cyrLive = g_wdLive; }
static void Encode(BYTE *out, size_t n, const char *s) { WdEncode(out, n, s); }

#define CHECK(c) do { ++g_checks; if (!(c)) ++g_fails, printf("FAIL line %d: %s\n", __LINE__, #c); } while (0)
static char g_root[MAX_PATH];
static void Put(const char *rel, const char *data, size_t n)  // a file under custom\, its folders made
{
    char p[MAX_PATH], *s;
    WCHAR w[MAX_PATH];
    HANDLE f;
    DWORD got;
    sprintf_s(p, sizeof p, "%s\\%s", g_cuDir, rel);
    for (s = p + strlen(g_root); *s; ++s)
        if (*s == '\\') { *s = 0; if (U8W(p, w, MAX_PATH)) CreateDirectoryW(w, NULL); *s = '\\'; }
    U8W(p, w, MAX_PATH);
    f = CreateFileW(w, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) { ++g_fails; printf("cannot write %s\n", p); return; }
    WriteFile(f, data, (DWORD)n, &got, NULL);
    CloseHandle(f);
}
static void PutS(const char *rel, const char *s) { Put(rel, s, strlen(s)); }
static void Del(const char *rel) { char p[MAX_PATH]; sprintf_s(p, sizeof p, "%s\\%s", g_cuDir, rel); if (!DeleteFileA(p)) ++g_fails, printf("cannot delete %s\n", p); }
static int Lines(const char *s) { int n = 0; const char *p = g_logBuf; while ((p = strstr(p, s)) != NULL) ++n, p += strlen(s); return n; }
static void Sweep(void) { g_logLen = 0; g_logBuf[0] = 0; }
static int Is(const BYTE *msg, const char *s) { BYTE b[300]; const size_t n = WdEncode(b, sizeof b, s); return !memcmp(msg, b, n); }
static const char *Ini(void) { static char v[200]; GetPrivateProfileStringA("Options", "MenuWords", "(none)", v, sizeof v, g_iniPath); return v; }
static void Pick(const char *folder) { WdChoose(folder, "test"); WdFrameEnd(); }
static void Rescan(void) { WdRescan(); WdFrameEnd(); }
#define ENG(i) (WdMsg(MSG_A + (i)) == g_txt[i])  // the very same pointer as MsgText's

typedef struct { const BYTE *p; BYTE was[64]; int swaps; } Held;
int main(void)
{
    static char big[WD_FILE_MAX + 2];
    DWORD row[7];
    int i;
    HANDLE h;
    char p[MAX_PATH];
    GetFullPathNameA("out\\words_load", MAX_PATH, g_root, NULL);
    CreateDirectoryA(g_root, NULL);
    sprintf_s(g_cuDir, sizeof g_cuDir, "%s\\custom", g_root);
    CreateDirectoryA(g_cuDir, NULL);
    sprintf_s(g_iniPath, sizeof g_iniPath, "%s\\t.ini", g_root);
    DeleteFileA(g_iniPath);
    Encode(g_txt[0], 300, "Aspect Ratio");
    Encode(g_txt[1], 300, "Off");
    Encode(g_txt[2], 300, "not a menu word");

    // ---- nothing installed, no key
    WdFillRow(row, 5);
    WdFrameEnd();
    WdSnapshot();
    CHECK(!g_wdLive && g_wdPickN == 0 && ENG(0) && ENG(1) && ENG(2) && Is(WdMsg(MSG_V65 + 90), "English"));
    CHECK(WdGameMsg(0, 0x2C) == g_gameTxt);  // v4.5.0: English: the game's label in the game's language
    { const char *s = "Off"; CHECK(WdWord(s) == s && WdBytes(g_txt[1]) == g_txt[1]); }
    CHECK(!strcmp(g_ol4s[WdRowDesc()], OLW_WORDS_NONE_D) && !strcmp(Ini(), "(none)") && !g_forgets);
    WdRowIn(NULL, 0);  // only English: a step changes and writes nothing
    CHECK(!strcmp(Ini(), "(none)") && !WdChanged());

    // ---- the packs
    PutS("Polish\\text\\refined.txt", "\xEF\xBB\xBF# SH4 Refined words 3.95   language = Polski   author = A B\r\nDISPLAY_ASPECT_RATIO_L = Proporcje\r\nWORD_OFF = Wy\xC5\x82.\r\nNO_SUCH = x\r\n");
    PutS("Zweitens\\text\\refined.txt", "# SH4 Refined words 3.95   language =    author = \nWORD_OFF = Aus\n");
    PutS("Polish2\\text\\refined.txt", "# language = polski\nWORD_OFF = Dwa\n");
    PutS("Caf\xC3\xA9\\text\\refined.txt", "# language = \xD0\xA0\xD1\x83\xD1\x81\n");  // v4.2.0 CYR: a Cyrillic name: in Latin letters till it is drawn (was: the folder's name)
    PutS("Portugal\\text\\refined.txt", "language = Portugu\xC3\xAAs do Brasil  author = x\nWORD_OFF = N\xC3\xA3o\n");
    PutS("_hidden\\text\\refined.txt", "WORD_OFF = x\n");
    PutS("textures\\text\\refined.txt", "WORD_OFF = x\n");
    PutS("Art\\textures\\readme.txt", "no words");
    WdSnapshot();
    CHECK(g_wdPickN == 5);
    CHECK(!strcmp(g_wdPick[0].shown, "Rus") && !strcmp(g_wdPick[0].shownC, "Pyc") && !strcmp(g_wdPick[1].shownC, "Polski") && !strcmp(g_wdPick[1].shown, "Polski") && !strcmp(g_wdPick[2].shown, "Polish2") &&
          !strcmp(g_wdPick[3].shown, "Portugu\xEAs do Brasil") && !strcmp(g_wdPick[4].shown, "Zweitens"));
    CHECK(!strcmp(g_ol4s[WdRowDesc()], OLW_INTERFACE_MENU_WORDS_VD_ENGLISH));

    // ---- the row: at once (the frame end), the ini has the folder, never the shown word
    Sweep();
    WdRowIn(NULL, 0);
    WdRowIn(NULL, 0);
    CHECK(!strcmp(Ini(), "Polish") && WdChanged() && Is(WdMsg(MSG_V65 + 90), "Polski") && ENG(1));
    g_forgets = g_strips = 0;
    WdFrameEnd();
    CHECK(Is(WdMsg(MSG_A), "Proporcje") && Is(WdMsg(MSG_A + 1), "Wyl.") && ENG(2) && !strcmp(WdWord("Off"), "Wyl."));
    CHECK(Is(WdGameMsg(0, 0x2C), "Wyl.") && WdGameMsg(0, 0x2B) == g_gameTxt && WdGameMsg(1, 0x2C) == g_gameTxt && WdGameMsg(-1, 0x2C) == g_gameTxt);  // v4.5.0: this one message, of bank 0
    g_bloodTxt = 2;  // (no word for it)
    CHECK(WdGameMsg(0, 0x2C) == g_gameTxt);
    g_bloodTxt = 1;
    CHECK(Is(MsgText(MSG_A), "Aspect Ratio") && WdBytes(WdMsg(MSG_A)) == WdMsg(MSG_A));  // MsgText keeps the English; no text twice
    CHECK(g_forgets == LP_MAX && g_strips == 1 && Lines("2 of ") == 1 && Lines("1 unknown") == 1);
    CHECK(!strcmp(g_ol4s[WdRowDesc()], OLW_INTERFACE_MENU_WORDS_D));

    // ---- v3.95.0 TEXTS: a filled text on the screen follows the row and a pack switch; the texts without a key are said once, at the swap
    {
        const BYTE *a, *b;
        Encode(g_txt[3], 300, "Seed 12"), Encode(g_txt[4], 300, "Seed 12, new each New Game"), Encode(g_txt[5], 300, "Hummer: Off");
        PutS("Polish\\text\\refined.txt", "# language = Polski\nDISPLAY_ASPECT_RATIO_L = Proporcje\nWORD_OFF = Wy\xC5\x82.\nTEXT_SEED = Ziarno %lu\n");
        PutS("Zweitens\\text\\refined.txt", "# language = \nWORD_OFF = Aus\nTEXT_SEED = Saat: %lu\nTEXT_SEED_NEW_EACH_NEW_GAME = %s\n");
        Rescan();
        a = WdMsg(MSG_A + 3);
        CHECK(Is(a, "Ziarno 12") && WdMsg(MSG_A + 3) == a && WdBytes(a) == a && ENG(4) && Is(WdMsg(MSG_A + 5), "Hummer: Wyl."));
        Encode(g_txt[3], 300, "Seed 13");  // the row built again
        CHECK(Is(WdMsg(MSG_A + 3), "Ziarno 13") && Is(a, "Ziarno 12") && Is(MsgText(MSG_A + 3), "Seed 13"));
        Encode(g_txt[6], 300, "Wart grows");
        WdMsg(MSG_A + 6), WdMsg(MSG_A + 6);
        Sweep();
        Pick("Zweitens");
        b = WdMsg(MSG_A + 3);
        CHECK(Is(b, "Saat: 13") && Is(a, "Ziarno 12") && ENG(4) && Is(WdMsg(MSG_A + 5), "Hummer: Aus"));  // (%s for %lu: refused)
        CHECK(Lines("texts have no key yet: ") == 1 && Lines("\"Wart grows\"") == 1);
        Pick("");
        CHECK(ENG(3) && ENG(4) && ENG(5) && ENG(6) && Is(b, "Saat: 13"));
        PutS("Zweitens\\text\\refined.txt", "# SH4 Refined words 3.95   language =    author = \nWORD_OFF = Aus\n");
        Pick("Polish");
    }
    // ---- another active pack, an Options exit: the same table, nothing read again
    { const BYTE *t = WdMsg(MSG_A); strcpy_s(g_cuActive, sizeof g_cuActive, "Art"); Sweep(); g_forgets = 0; Rescan(); CHECK(WdMsg(MSG_A) == t && !g_logLen && !g_forgets); }
    // ---- No at the exit
    WdDiscard();
    WdFrameEnd();
    CHECK(!WdChanged() && !strcmp(Ini(), "") && ENG(0) && ENG(1) && Is(WdMsg(MSG_V65 + 90), "English"));
    // ---- the value English is a menu word of no pack; a step back from English goes to the last one
    g_step = -1; WdRowIn(NULL, 0); WdFrameEnd(); g_step = 0;
    CHECK(!strcmp(Ini(), "Zweitens") && Is(WdMsg(MSG_A + 1), "Aus") && ENG(0));
    // ---- presets and packs' settings.ini never carry the key
    CHECK(PsDenied("options", "menuwords") && !PsDenied("Options", "ValueBox") && PsKeyCheck("Options", "MenuWords", "Polish", NULL) == PK_SKIP_DENIED);

    // ---- 1000 switches while the game holds what it got: good until the swap after the next
    {
        static const char *const kTo[5] = { "Polish", "Zweitens", "", "Portugal", "Polish2" };
        static Held held[8];
        int n = 0, k, bad = 0, swaps = 0;
        Pick("");
        for (i = 0; i < 1000; ++i) {
            const WdTable *was = g_wdLive;
            Sweep();
            Pick(kTo[(i * 7 + i / 5) % 5]);
            if (g_wdLive != was) ++swaps;
            for (k = 0; k < n; ++k)
                if (swaps - held[k].swaps < 2 && memcmp(held[k].p, held[k].was, 8)) ++bad;
            k = i % 8;
            held[k].p = WdMsg(MSG_A + 1), held[k].swaps = swaps;
            memcpy(held[k].was, held[k].p, 8);
            if (k >= n) n = k + 1;
        }
        CHECK(!bad && swaps > 700);
        printf("1000 choices, %d swaps, %d bad held text(s)\n", swaps, bad);
    }

    // ---- the pack deleted in mid-game: its words stay till the re-read, then English, the ini stays, one line; back again
    Pick("Portugal");
    Del("Portugal\\text\\refined.txt");
    WdFrameEnd();
    CHECK(Is(WdMsg(MSG_A + 1), "N\xE3o"));
    Sweep();
    for (i = 0; i < 10; ++i) Rescan();
    CHECK(ENG(1) && !strcmp(Ini(), "Portugal") && Lines("English is shown") == 1 && Is(WdMsg(MSG_V65 + 90), "English") && !strcmp(g_ol4s[WdRowDesc()], OLW_WORDS_BAD_D));
    PutS("Portugal\\text\\refined.txt", "WORD_OFF = N\xC3\xA3o\n");
    Rescan();
    CHECK(Is(WdMsg(MSG_A + 1), "N\xE3o") && Is(WdMsg(MSG_V65 + 90), "Portugal"));
    // ---- the game's language: its own file goes first, the plain one fills
    PutS("Portugal\\text\\fr\\refined.txt", "DISPLAY_ASPECT_RATIO_L = Format\nWORD_OFF = Non\n");
    g_lang = 2;
    WdFrameEnd();
    CHECK(Is(WdMsg(MSG_A + 1), "Non") && Is(WdMsg(MSG_A), "Format"));
    g_lang = 1;
    WdFrameEnd();
    CHECK(Is(WdMsg(MSG_A + 1), "N\xE3o") && ENG(0));

    // ---- locked, huge, not text, UTF-16, empty, a fault in the read: English, the ini stays, no crash; good again after
    sprintf_s(p, sizeof p, "%s\\Portugal\\text\\refined.txt", g_cuDir);
    Pick("Polish");
    h = CreateFileA(p, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL);
    Pick("Portugal");
    CHECK(h != INVALID_HANDLE_VALUE && ENG(1) && Lines("could not be opened"));
    CloseHandle(h);
    Rescan();
    CHECK(Is(WdMsg(MSG_A + 1), "N\xE3o"));
    memset(big, 'x', sizeof big);
    Put("Portugal\\text\\refined.txt", big, sizeof big);
    Rescan();
    CHECK(ENG(1) && Lines("over 512 KB") == 1);
    for (i = 0; i < 4096; ++i) big[i] = (char)(i * 37 ^ i >> 3);
    Put("Portugal\\text\\refined.txt", big, 4096);
    Rescan();
    CHECK(ENG(1) && Lines("no line of its") == 1);
    Put("Portugal\\text\\refined.txt", "\xFF\xFEW\0O\0", 6);
    Rescan();
    CHECK(ENG(1) && Lines("not saved as UTF-8") == 1);
    Put("Portugal\\text\\refined.txt", "", 0);
    Rescan();
    CHECK(ENG(1));
    PutS("Portugal\\text\\refined.txt", "WORD_OFF = N\xC3\xA3o\n");
    g_faultRead = 1;
    Rescan();
    WdSnapshot();
    CHECK(ENG(1) && !strcmp(Ini(), "Portugal") && g_wdFile == INVALID_HANDLE_VALUE && !g_wdBuf && !g_wdOff);
    g_faultRead = 0;
    Rescan();
    CHECK(Is(WdMsg(MSG_A + 1), "N\xE3o"));
    // ---- the settings file cannot be written: for this session
    g_iniFallback = 1;
    Pick("Polish");
    CHECK(Is(WdMsg(MSG_A + 1), "Wyl.") && !strcmp(Ini(), "Portugal"));
    g_iniFallback = 0;
    // ---- the start: the key is read once, a path is no folder name
    WritePrivateProfileStringA("Options", "MenuWords", "..\\x", g_iniPath);
    g_wdRead = 0, g_wdIni[0] = 0;
    Rescan();
    CHECK(!g_wdIni[0] && ENG(1));
    WritePrivateProfileStringA("Options", "MenuWords", "polish", g_iniPath);
    g_wdRead = 0;
    Rescan();
    CHECK(Is(WdMsg(MSG_A + 1), "Wyl.") && Is(WdMsg(MSG_V65 + 90), "Polski"));
    // ---- v4.2.0 CYR: a pack with Cyrillic letters
    CHECK(!g_cyrAsked && !g_cyrOn && !g_wdCyr);  // nothing so far asked for them
    PutS("Russian\\text\\refined.txt", "# language = \xD0\xA0\xD1\x83\xD1\x81\xD1\x81\xD0\xBA\xD0\xB8\xD0\xB9  author = x\nWORD_OFF = \xD0\x92\xD1\x8B\xD0\xBA\xD0\xBB\n"
         "DISPLAY_ASPECT_RATIO_L = 1\xC2\xBD\n");
    PutS("Remark\\text\\refined.txt", "# \xD0\x90 remark\nNO_SUCH = \xD0\x90\nWORD_OFF = 1\xC2\xBD\n");
    PutS("\xD0\x9B\xD0\xB5\xD1\x81\\text\\refined.txt", "WORD_OFF = x\n");  // a folder with a Cyrillic name, no language
    WdSnapshot();
    i = WdPickOf("Russian");
    CHECK(i >= 0 && !strcmp(g_wdPick[i].shown, "Russkij") && !strcmp(g_wdPick[i].shownC, "Pycc\xA2\x9E\x9F"));
    i = WdPickOf("\xD0\x9B\xD0\xB5\xD1\x81");
    CHECK(i >= 0 && !strcmp(g_wdPick[i].shown, "Les") && !strcmp(g_wdPick[i].shownC, "\x89" "ec"));
    Pick("Remark");  // only a remark and an unknown key: the mode stays off, its 1/2 is the sign
    CHECK(Is(WdMsg(MSG_A + 1), "1\xBD") && !g_cyrAsked && !g_cyrOn);
    WdChoose("Russian", "test");
    CHECK(Is(WdMsg(MSG_V65 + 90), "Russkij"));  // (not drawn yet)
    WdFrameEnd();
    CHECK(g_cyrAsked == 1 && g_cyrOn == 1 && g_wdLive && g_wdLive->cyr && g_cyrLive != g_wdLive);  // told before the table is the live one
    CHECK(Is(WdMsg(MSG_A + 1), "B\xB8\xA2\xA3") && Is(WdMsg(MSG_A), "11/2") && Is(WdMsg(MSG_V65 + 90), "Pycc\xA2\x9E\x9F"));
    { const char *s = "Off"; CHECK(WdHstWord(s) == s && !strcmp(WdWord(s), "B\xB8\xA2\xA3")); }  // the floating menu's letters: English
    CHECK(Lines("with Cyrillic letters") == 1);
    i = g_cyrSets;
    WdFrameEnd(), Rescan();
    CHECK(g_cyrSets == i && g_cyrAsked == 1);  // nothing changed: nothing asked
    Pick("Polish");
    CHECK(!g_cyrOn && !g_wdCyr && Is(WdMsg(MSG_A + 1), "Wyl.") && !strcmp(WdHstWord("Off"), "Wyl.") && Is(WdMsg(MSG_V65 + 90), "Polski"));
    g_cyrCan = 0;  // the letter file is missing: as 4.1.0
    Pick("Russian");
    CHECK(g_cyrAsked == 2 && !g_cyrOn && g_wdLive && !g_wdLive->cyr && g_wdLive->count.letters == 1 && ENG(1) && Is(WdMsg(MSG_A), "1\xBD") && Is(WdMsg(MSG_V65 + 90), "Russkij"));
    Pick("");
    CHECK(!g_wdLive && !g_cyrOn && ENG(0));
    g_cyrCan = 1;
    PutS("Russian\\text\\en\\refined.txt", "WORD_OFF = Off 2\xC2\xB2\n");  // the language's own file has none, the plain one has: one mode for both
    PutS("Russian\\text\\refined.txt", "WORD_OFF = x\nDISPLAY_ASPECT_RATIO_L = \xD0\x91\n");
    Pick("Russian");
    CHECK(g_cyrOn && Is(WdMsg(MSG_A + 1), "Off 22") && Is(WdMsg(MSG_A), "\x80"));
    Pick("");
    CHECK(!g_cyrOn && ENG(0) && Is(WdMsg(MSG_V65 + 90), "English"));
    // the file is changed between the two reads: what stands in it now is there one frame end later, in the right mode
    g_cyrEdit = "WORD_OFF = 1\xC2\xBD Wyl\n";
    Del("Russian\\text\\en\\refined.txt");
    Pick("Russian");
    CHECK(!g_cyrEdit && g_wdAsk);
    WdFrameEnd();
    CHECK(!g_wdAsk && !g_cyrOn && g_wdLive && !g_wdLive->cyr && Is(WdMsg(MSG_A + 1), "1\xBD Wyl"));
    WdFrameEnd();
    CHECK(!g_wdAsk);
    PutS("Russian\\text\\refined.txt", "WORD_OFF = x\nDISPLAY_ASPECT_RATIO_L = \xD0\x91\n");
    Rescan();
    CHECK(g_cyrOn && Is(WdMsg(MSG_A), "\x80") && !g_wdAsk);
    // ---- a fault in a look-up: English for the session, one line
    Sweep();
    for (i = 0; i < WD_HASH; ++i) g_wdLive->slot[i] = 0x7000;
    CHECK(ENG(1) && !g_wdLive && g_wdOff && Lines("a fault while a text") == 1);
    Rescan();
    CHECK(ENG(1) && !strcmp(WdWord("Off"), "Off"));
    CHECK(!g_cyrOn && !g_wdCyr);  // v4.2.0 CYR: and the letters are given back at the next frame end
    printf("%d checks, %d failed\n", g_checks, g_fails);
    return g_fails != 0;
}
