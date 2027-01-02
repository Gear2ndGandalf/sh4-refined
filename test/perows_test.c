// perows_test.c: v3.97.0 ROWS: Playable Eileen's settings in the floating menu. The WHOLE mod is compiled in (as in menuflow_test.c: SH4Refined.ini in memory, a
// clock of its own, the game's memory a blank block); beside it a real dsound.dll is loaded: the stand-in test\perows_dsound.c with her real table.
//   absent, old   no such dll, or one without SH4PE_Rows: takes 0 and both tabs as in v3.96.0
//   bad           tables that are refused: another mark, too short, a bad row
//   all           takes in every state, order and headings, doubles, Custom, a refused set, save 0 / save 1, settle, a list that changes under the player
//   hers*     v3.115.0 X2: [Menu] Enabled=0: her v1.58.0 (one page with all 46 rows, no way to another), her v1.57.0, a late table, a refused one, none
//   fault1..5     get, set, why, note, settle fault: one ANOMALY line, takes 0 for the session, never called again
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static double g_clkD = 1000000.0;
static DWORD WINAPI TestTick(void) { return (DWORD)g_clkD; }
static HWND WINAPI TestFg(void) { return (HWND)(ULONG_PTR)1; }
// ---- SH4Refined.ini in memory
typedef struct { char key[96], val[160]; } IniLine;
#define INI_N 8192
static IniLine g_ini[INI_N];
static unsigned g_iniT = 1; static int g_iniWrites;
static IniLine *IniFind(const char *s, const char *k, int make)
{
    char t[96]; unsigned h = 5381, i;
    if (!s || !k) return NULL;
    _snprintf_s(t, sizeof t, _TRUNCATE, "%s/%s", s, k);
    for (i = 0; t[i]; ++i) h = h * 33 + (unsigned char)tolower((unsigned char)t[i]);
    for (i = h % INI_N; g_ini[i].key[0]; i = (i + 1) % INI_N) if (!_stricmp(g_ini[i].key, t)) return &g_ini[i];
    if (!make) return NULL;
    strcpy_s(g_ini[i].key, sizeof g_ini[i].key, t);
    return &g_ini[i];
}
static int g_testRo;  // 1 = the ini is write-protected
static BOOL WINAPI TestWpps(const char *s, const char *k, const char *v, const char *p)
{
    IniLine *l;
    if (g_testRo) return SetLastError(ERROR_ACCESS_DENIED), FALSE;
    (void)p; ++g_iniWrites; ++g_iniT;
    l = IniFind(s, k, v != NULL);
    if (l) { if (v) strncpy_s(l->val, sizeof l->val, v, _TRUNCATE); else strcpy_s(l->val, sizeof l->val, "\x7F"); }
    return TRUE;
}
static DWORD WINAPI TestGpps(const char *s, const char *k, const char *d, char *o, DWORD n, const char *p)
{
    const IniLine *l = IniFind(s, k, 0);
    (void)p; strncpy_s(o, n, l && l->val[0] != '\x7F' ? l->val : d ? d : "", _TRUNCATE);
    return (DWORD)strlen(o);
}
static UINT WINAPI TestGppi(const char *s, const char *k, INT d, const char *p) { const IniLine *l = IniFind(s, k, 0); (void)p; return l && l->val[0] != '\x7F' ? (UINT)atoi(l->val) : (UINT)d; }
static DWORD WINAPI TestGpsec(const char *s, char *o, DWORD n, const char *p) { (void)s; (void)p; if (n > 1) o[0] = o[1] = 0; return 0; }
static BOOL WINAPI TestAttr(const char *p, GET_FILEEX_INFO_LEVELS l, void *o)
{
    WIN32_FILE_ATTRIBUTE_DATA *a = (WIN32_FILE_ATTRIBUTE_DATA *)o;
    if (strcmp(p, "X:\\none\\SH4Refined.ini")) return GetFileAttributesExA(p, l, o);
    memset(a, 0, sizeof *a), a->ftLastWriteTime.dwLowDateTime = g_iniT, a->ftLastWriteTime.dwHighDateTime = 1;
    return TRUE;
}
#define GetTickCount TestTick
#define GetForegroundWindow TestFg
#undef WritePrivateProfileStringA
#undef GetPrivateProfileStringA
#undef GetPrivateProfileIntA
#undef GetPrivateProfileSectionA
#undef GetFileAttributesExA
#define WritePrivateProfileStringA TestWpps
#define GetPrivateProfileStringA TestGpps
#define GetPrivateProfileIntA TestGppi
#define GetPrivateProfileSectionA TestGpsec
#define GetFileAttributesExA TestAttr
#ifndef SRC
#define SRC "../src/sh4windowmod.c"
#endif
#include SRC
#include "perows_knobs.h"

static int g_n, g_bad;
#define CK(c, ...) do { ++g_n; if (!(c)) { ++g_bad; if (g_bad <= 40) { printf("BAD line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)
static MfUi *const U = &g_mhUi;
static MfGeo G;
static Knobs *K;
static PeTable *T;
static void (*Fresh)(void); static PeRow *(*RowOf)(int); static int (*IndexOf)(int);
#define TAKES ((int)SH4R_Rows.takes)
#define V(id) (K->val[IndexOf(id)])
#define INI(id) (K->ini[IndexOf(id)])

static void Frame(unsigned live, unsigned press)  // a tick of the open menu, as the game runs it: MfTick, the overlay's callback, the frame's end
{
    g_clkD += 1000.0 / 60;
    PrwTick();
    g_mhIn.live = live, g_mhIn.press |= press;
    MhFrameC();
    PrwTick();
    MhGeo(&G);
}
static void Wait(int ms) { const double t = g_clkD + ms; while (g_clkD < t) Frame(0, 0); }
static void Hold(int bit, int ms) { const double t = g_clkD + ms; Frame(MFB(bit), MFB(bit)); while (g_clkD < t) Frame(MFB(bit), 0); }
static void Key(int bit) { Frame(MFB(bit), MFB(bit)); Frame(0, 0); }
static void Page(int p) { MfUiPage(U, p, TestTick()); MfRowsFresh(); MfPageBuild(p); MhLoad(1); MhGeo(&G); MfUiFit(U, &g_mhPage, &G); Frame(0, 0); }
static int Row(int id) { int i; for (i = 0; i < g_mhPage.n; ++i) if (g_mhPage.rows[i]->set == MrHerSet && g_mhPage.rows[i]->arg == id) return i; return -1; }
static int Ours(const char *l) { int i; for (i = 0; i < g_mhPage.n; ++i) if (g_mhPage.rows[i]->set != MrHerSet && !strcmp(g_mhPage.rows[i]->label, l)) return i; return -1; }
static void On(int i) { CK(i >= 0, "no such row"); if (i >= 0) U->focus = i, MfUiShow(U, &g_mhPage, &G); }
static const char *Text(int i) { static char b[64]; MfValueText(g_mhPage.rows[i], MfUiVal(U, g_mhPage.rows[i], i), b, sizeof b); return b; }
static int Said(const char *s) { return g_mhSayT && (int)(g_mhSayT - TestTick()) > 0 && !strcmp(g_mhSay, s); }
static void Unsay(void) { g_mhSayT = 0; }
static void List(char *o, size_t n)  // the open page as one line: [Heading] and ids, our rows by name
{
    int i; char b[64];
    o[0] = 0;
    for (i = 0; i < g_mhPage.n; ++i) {
        const MfRow *r = g_mhPage.rows[i];
        if (r->kind == MF_HEAD) sprintf_s(b, sizeof b, "[%s] ", r->label);
        else if (r->set == MrHerSet) sprintf_s(b, sizeof b, "%d ", r->arg);
        else sprintf_s(b, sizeof b, "%s, ", r->label);
        strcat_s(o, n, b);
    }
}
static void Is(const char *want, int line) { char b[4096]; List(b, sizeof b); ++g_n; if (strcmp(b, want)) { ++g_bad; printf("BAD line %d: the page is\n  %s\nnot\n  %s\n", line, b, want); } }
#define PAGE(w) Is(w, __LINE__)
#define OLD_TAB "Her Health, Her Curse, She Is Unhurt, She Is Uncursed, She Follows, Her Weapon, Her Outfit, "
#define OLD_SET "Menu Size, Frame Rate, Difficulty, Keep Cheats, [Controls] Vibration, Lock-On Walk, Map Shortcut, Default Speed, Analog Movement, [Vision key] Toggle Vision, Vision Duration, Vision Cooldown, [Story and save] Choose Ending, Unlock Extras, Copy My Save, "
#define LOOK "1 709 [Her Look] 101 102 103 201 202 203 [When You Play Her] 401 402 501 601 602 603 1001 [At Your Side] "
// v3.113.0 BUNDLE: her ring stands above ours on the tab HUD (her other HUD rows at its end), her slow healing under our Regeneration on the tab Player
#define PLAYER1 "Damage Taken, Damage Dealt, Game Speed, Health, Heal Now, Full Health, Regeneration, "
#define PLAYER2 "Walk Speed, Player Size, Invisible Body, Safe Room 302, No Clip, "
#define HUD1 "HUD Size, HUD Opacity, Bar Opacity, HUD Look, HUD Style, Health Colour, Outline Colour, Ring Colour, Charge Ring, Charge Effect, Regen Effect, "
#define HUD2 "Health Gauge, Item Icons, Belt Colours, Weapon Cursor, Item Cursor, Examine Icon, Hide HUD, [Enemies' bars] Health Bars, Bar Place, "
#define NEW_HUD HUD1 "307 308 309 Companion Meter, " HUD2 "[Eileen's HUD] 301 302 303 304 305 306 310 [Colours] 1101 1102 1103 1104 "
#define TAIL "[In Scenes] 801 802 [Room 302] 901 902 903 904 905 906 907 908 909 "
#define NEW_TAB LOOK "Her Health, Her Curse, She Follows, Companion Outfit, 701 702 703 704 705 706 707 708 " TAIL

static void Without(const char *how)  // both tabs, the rows' own data and the bottom line as in v3.96.0
{
    int i;
    PrwTick();
    CK(!TAKES && !PrwOn() && !PrwFind(1) && !PrwShown(101) && PrwGet(101) == -1.0f && !PrwSet(101, 1, 1) && PrwSettle(1), "%s: something is there", how);
    Page(MFP_EILEEN); PAGE(OLD_TAB);
    for (i = 0; i < g_mhPage.n; ++i) CK(g_mhPage.rows[i] == &g_mrDef[g_mrFirst[MFP_EILEEN] + i] && !(g_mhPage.rows[i]->flags & MFR_CUSTOM) && !MfRowNote(g_mhPage.rows[i]), "%s: row %d is another one", how, i);
    CK(!strcmp(g_mhPage.rows[6]->help, "Default: the game decides. The Randomizer can overrule it."), "%s: %s", how, g_mhPage.rows[6]->help);
    Page(MFP_SETTINGS); PAGE(OLD_SET);
    Page(MFP_HENRY); PAGE(PLAYER1 PLAYER2); Page(MFP_HUD); PAGE(HUD1 "Curse Meter, " HUD2);
    CK(!strcmp(g_mhPage.rows[Ours("Curse Meter")]->help, OLW_HUD_CURSE_METER_D), "%s: Curse Meter's line", how);
    CK(!MfRowsMoved(MFP_HENRY) && !MfRowsMoved(MFP_HUD), "%s: moved (Player, HUD)", how);
    CK(!MfRowsMoved(MFP_SETTINGS) && !MfRowsMoved(MFP_EILEEN), "%s: moved", how);
}
static void Takes(void)
{
    static int s_x; void (*const extra)(void) = (void (*)(void))g_extraTick; const int vk = g_mhVk, pad = g_mhPadHold;
#define TK(x, back, want) do { x; PrwTick(); CK(TAKES == (want), "%s: takes %d", #x, TAKES); back; PrwTick(); CK(TAKES == 1, "%s: takes %d", #back, TAKES); } while (0)
    (void)s_x; (void)extra;
    T->ready = 0, g_mhOn = 0, g_mhDrawn = 0; PrwTick(); CK(!TAKES, "before Init has ended: takes %d", TAKES);
    g_mhOn = 1; PrwTick(); CK(!TAKES, "before the first frame: takes %d", TAKES);
    g_mhDrawn = 1; PrwTick(); CK(!TAKES && !g_prwHave, "she is not ready: takes %d", TAKES);
    T->ready = 1; PrwTick(); CK(TAKES == 1 && g_prwN == 57, "takes %d, %d rows", TAKES, g_prwN);
    TK(g_mhOn = 0, g_mhOn = 1, 0); TK(g_mhOff = 1, g_mhOff = 0, 0); TK(g_hstOff = 1, g_hstOff = 0, 0); TK(g_hstEnable = 0, g_hstEnable = 1, 0); TK(T->ready = 0, T->ready = 1, 0);
    g_extraTick = NULL; TK((g_mhVk = 0, g_mhPadHold = 0), (g_mhVk = vk ? vk : VK_F8, g_mhPadHold = pad), 0); g_mhPadHold = 1; TK(g_mhVk = 0, g_mhVk = VK_F8, 1);
    // the title, play, the pause, a scene, a door, the menu open, the title again: always reachable, always 1
    { static const int m[][3] = { { 2, 0, 0 }, { 6, 0, 0 }, { 6, 2, 0 }, { 6, 0, 1 }, { 6, 1, 2 }, { 2, 0, 0 } }; int i;
      for (i = 0; i < 6; ++i) { *(int *)0x1236D4C = m[i][0], *(int *)0x107BF54 = m[i][1], *(int *)0xFD5C20 = m[i][2]; PrwTick(); CK(TAKES == 1, "state %d: takes %d", i, TAKES); } }
    *(int *)0x1236D4C = 6, *(int *)0x107BF54 = 0, *(int *)0xFD5C20 = 0;
    CK(SH4R_Rows.magic == 0x52524853 && SH4R_Rows.version == 1 && SH4R_Rows.size == 0x10 && sizeof SH4R_Rows == 0x10, "our export");
}
static void Rows(void)  // every row's data against her table
{
    static const BYTE kOn[3] = { MFP_HENRY, MFP_HUD, MFP_EILEEN };
    int i, n = 0, q;
    Page(MFP_SETTINGS); PAGE(OLD_SET "[Cutscenes] 803 804 805 ");
    Page(MFP_HENRY); PAGE(PLAYER1 "502 503 504 " PLAYER2);
    CK(!strcmp(g_mhPage.rows[Row(502)]->label, "Eileen's Regen") && !strcmp(g_mhPage.rows[Row(503)]->label, "Her Regen Rate") && !strcmp(g_mhPage.rows[Row(504)]->label, "Her Regen Delay"), "whose healing");
    Page(MFP_HUD); PAGE(NEW_HUD);
    CK(!strcmp(g_mhPage.rows[Row(307)]->label, "Curse Meter") && Ours("Curse Meter") < 0 && !strcmp(g_mhPage.rows[Ours("Companion Meter")]->help, "The curse ring of the one at your side."), "the two rings");
    { const float was = V(307); int k; On(Row(307)); CK(MhPvHerRing(NULL) && MhPvKind() == MPV_CURSE, "her ring's picture"); for (k = 0; k < 3; ++k) { V(307) = (float)k; int c = -9; CK(MhPvHerRing(&c) && c == (k == 0 ? HB_CMV_ON : k == 1 ? HB_CMV_WITH : HB_CMV_OFF), "her word %d", k); } V(307) = was;
      On(Row(309)); CK(MhPvHerRing(NULL), "Meter Size too"); On(Ours("Companion Meter")); CK(!MhPvHerRing(NULL) && MhPvKind() == MPV_CURSE, "our ring's picture"); On(Row(306)); CK(!MhPvHerRing(NULL) && MhPvKind() != MPV_CURSE, "another row of hers"); }
    Page(MFP_EILEEN); PAGE(NEW_TAB);
    for (q = 0; q < 3; ++q)
    for (Page(kOn[q]), i = 0; i < g_mhPage.n; ++i) {
        const MfRow *r = g_mhPage.rows[i]; const PeRow *p;
        if (r->kind == MF_HEAD) { CK(strlen(r->label) <= 18 && !MfRowWhy(r) && !r->get && MfCanFocus(&g_mhPage, i) == 0 && i + 1 < g_mhPage.n && g_mhKind[i + 1] != MF_HEAD, "heading %s", r->label); continue; }
        if (r->set != MrHerSet) continue;
        p = RowOf(r->arg), ++n;
        CK(r->page == kOn[q] && !strcmp(r->label, PrsLabel(r->arg) ? PrsLabel(r->arg) : p->label) && r->label != p->label && !strcmp(r->help, p->help) && strlen(r->label) <= 18 && strlen(r->help) <= 60 && r->when == p->when, "%d", r->arg);
        CK(r->kind == (p->kind == 16 ? MF_CHOICE : p->kind) && r->def == p->def && r->flags == MFR_CUSTOM && MfRowLo(r) == p->lo && MfRowHi(r) == p->hi && MfRowStep(r) == p->step, "%d: numbers", r->arg);
        CK(r->kind != MF_BAR || (r->big >= r->step && r->big < 0.5f * (r->hi - r->lo)), "%d: big %g", r->arg, r->big);
        CK(r->get(r->arg) == p->def, "%d: %g", r->arg, r->get(r->arg));
        if (r->kind == MF_CHOICE) { int k; CK(r->count == p->nwords, "%d words", r->count); for (k = 0; k < r->count; ++k) CK(!strcmp(r->names[k], p->words[k]) && strlen(r->names[k]) <= 13, "%s", r->names[k]); }
    }
    CK(n == 51 /* v3.119.0: - Mute Henry, Henry Line Volume */, "%d of her rows on the three tabs", n);
    CK(!strcmp(MfRowWhy(g_mhPage.rows[Row(702)]), "Needs Eileen At Your Side") && !MfRowWhy(g_mhPage.rows[Row(701)]), "702 grey");
    { const char *a = MfRowWhy(g_mhPage.rows[Row(702)]), *b = PrwWhy(807); CK(!strcmp(a, "Needs Eileen At Your Side") && !strcmp(b, "Needs Mute Henry On"), "a reason after the next one: %s, %s", a, b); }
    CK(!MfRowNote(g_mhPage.rows[Row(1)]), "a note"); K->note = 1; CK(!strcmp(MfRowNote(g_mhPage.rows[Row(1)]), "Waits for a safe moment") && !MfRowNote(g_mhPage.rows[Ours("Her Health")]), "no note"); K->note = 0;
}
static void Edit(void)  // steps, a held key, the end of the edit, Custom, a refusal
{
    int s0, w0, i;
    // a choice: at once live, 600 ms later in her ini
    On(Row(102)); w0 = K->writes; Key(MFI_KR); CK(V(102) == 1 && INI(102) == 0 && K->lastSave == 0 && U->edit.dirty, "a step: live %g, ini %g", V(102), INI(102));
    Wait(900); CK(INI(102) == 1 && K->lastSave == 1 && K->writes == w0 + 1 && !U->edit.dirty, "its end: ini %g, %d writes", INI(102), K->writes - w0);
    // a bar with a held key: many sets with save 0, one save
    On(Row(903)); w0 = K->writes, s0 = K->sets; V(903) = INI(903) = 282; Hold(MFI_KR, 4000); CK(V(903) == 360 && INI(903) == 282 && K->sets - s0 > 5 && K->writes == w0, "held: %g, ini %g, %d sets, %d writes", V(903), INI(903), K->sets - s0, K->writes - w0);
    Wait(900); CK(INI(903) == 360 && K->writes == w0 + 1, "held, let go: ini %g, %d writes", INI(903), K->writes - w0);
    Key(MFI_KL); CK(V(903) == 358, "the last step is shorter: %g", V(903)); Key(MFI_KR); CK(V(903) == 360, "%g", V(903)); Key(MFI_DEL); CK(V(903) == 322, "Reset: %g", V(903)); Wait(900);
    // a switch is saved at once; one change greys and frees others
    On(Row(705)); { const float w = INI(705); Key(MFI_ENTER); CK(INI(705) == 1 - w, "a switch: ini %g", INI(705)); Key(MFI_ENTER); CK(INI(705) == w, "and back"); }
    CK(!PrwShown(806) && !PrwShown(807) && Row(806) < 0 && Row(807) < 0 && PrwFind(806), "v3.119.0: Mute Henry and its volume have no row; the table is taken as a whole");
    // leaving the page, and closing, write what waits
    On(Row(102)); Key(MFI_KL); CK(INI(102) == 1, "ini"); On(Row(101)); Frame(0, 0); CK(INI(102) == 0, "another row was chosen: ini %g", INI(102));
    On(Row(101)); Key(MFI_KR); MfUiDrop(U, TestTick()); CK(INI(101) == 1, "the end: ini %g", INI(101));
    // Custom
    i = Row(101), On(i); V(101) = INI(101) = -1; ++T->changed; Frame(0, 0); CK(!strcmp(Text(i), "Custom"), "Custom: %s", Text(i));
    Key(MFI_KR); CK(V(101) == 0, "right from Custom: %g", V(101)); Wait(900);
    V(101) = INI(101) = -1; Key(MFI_KL); CK(V(101) == 2, "left from Custom: %g", V(101)); Wait(900);
    V(101) = INI(101) = -1; Key(MFI_DEL); CK(V(101) == 0, "Reset from Custom: %g", V(101)); Wait(900);
    Key(MFI_KR); V(101) = -1, K->live[IndexOf(101)] = 0; s0 = K->sets; Wait(900); CK(K->sets == s0 && !strcmp(Text(Row(101)), "Custom") && V(101) == -1, "Custom came back by itself: %d sets", K->sets - s0);
    V(101) = INI(101) = 0;
    // v3.97.0 JOINT: a number typed beyond the end or between the stops goes to its neighbour, as in her window (parity_ROWS, case j_custom)
    { static const float k[][3] = { { 8, -1, 5 }, { 8, 1, 5 }, { 4.3f, 1, 4.5f }, { 4.2f, -1, 4 }, { 4.5f, 1, 5 }, { 4.5f, -1, 4 } }; const float was = V(201); int q;
      for (q = 0; q < 6; ++q) { On(Row(201)); V(201) = INI(201) = k[q][0], K->live[IndexOf(201)] = 0, ++T->changed; Frame(0, 0); Key(k[q][1] > 0 ? MFI_KR : MFI_KL); CK(fabsf(V(201) - k[q][2]) < 1e-4f, "typed %g, step %g: %g", k[q][0], k[q][1], V(201)); Wait(900); }
      V(201) = INI(201) = was, ++T->changed; Frame(0, 0); }
    Page(MFP_HENRY); i = Row(502); V(502) = INI(502) = -1; CK(!strcmp(Text(i), "Custom"), "a switch: %s", Text(i)); On(i); Key(MFI_KL); CK(V(502) == 0, "%g", V(502)); V(502) = INI(502) = 1; Page(MFP_EILEEN);
    // a refusal while stepping: nothing moves, the buzzer, the words
    On(Row(102)), Unsay(); K->refuse = 1; g_mhSoundT = 0; Key(MFI_KR); CK(V(102) == 0 && MfUiVal(U, g_mhPage.rows[Row(102)], Row(102)) == 0 && !U->edit.dirty && Said("Not possible now."), "refused: %g, said %s", V(102), g_mhSay);
    Page(MFP_HENRY); On(Row(502)), Unsay(); Key(MFI_ENTER); CK(V(502) == 1 && Said("It could not be saved."), "a switch refused: %g, said %s", V(502), g_mhSay); Page(MFP_EILEEN);
    // taken while stepping, refused at the save: back at what holds
    On(Row(102)), Unsay(); K->refuse = 2; Key(MFI_KR); CK(V(102) == 1 && !g_mhSayT, "live"); Wait(700); CK(V(102) == 0 && INI(102) == 0 && Said("It could not be saved.") && !strcmp(Text(Row(102)), "Bloody"), "not saved: live %g, said %s", V(102), g_mhSay);
    // the moment changes between the step and the save
    Unsay(); K->refuse = 0; Key(MFI_KR); K->moment = 2; Wait(700); CK(V(102) == 0 && Said("Not right now"), "the moment: live %g, said %s", V(102), g_mhSay); K->moment = 0;
    // a grey row takes nothing and says why in the bottom line
    CK(K->greySets == 1, "the moment: %d", K->greySets); K->greySets = 0;
    On(Row(702)); s0 = K->sets; Key(MFI_KR); CK(K->sets == s0 && V(702) == 0, "a grey row was asked");
    CK(!K->badv && !K->greySets, "%d bad values, %d sets of a grey row reached her", K->badv, K->greySets);
}
static void Doubles(void)
{
    const float u = McGet(MC_HER_UNHURT);
    (void)u;
    V(1) = 0; ++T->changed; Page(MFP_EILEEN);   // Henry is played: hers are grey, ours rule
    PAGE(LOOK "Her Health, Her Curse, She Is Unhurt, She Is Uncursed, She Follows, Her Weapon, Companion Outfit, 701 703 705 707 708 " TAIL);
    V(1) = 1; ++T->changed; Page(MFP_EILEEN); PAGE(NEW_TAB);
    g_mcV[MC_HER_UNHURT] = 1; Page(MFP_EILEEN);  // ours is on: it stays reachable
    PAGE(LOOK "Her Health, Her Curse, She Is Unhurt, She Follows, Companion Outfit, 701 702 703 704 705 706 707 708 " TAIL);
    On(Ours("She Is Unhurt")); g_mcV[MC_HER_UNHURT] = 0, ++T->changed; Wait(100); CK(Ours("She Is Unhurt") == U->focus, "it went away under the player");
    K->ours[IndexOf(801)] = 1, ++T->changed; Wait(100); CK(Row(801) < 0 && Ours("She Is Unhurt") >= 0 && Ours("She Is Unhurt") == U->focus, "it went away when the list was built again"); K->ours[IndexOf(801)] = 0, ++T->changed; Wait(100);
    Page(MFP_EILEEN); PAGE(NEW_TAB);
    g_mcV[MC_HER_UNCURSED] = 1; Page(MFP_EILEEN); CK(Ours("She Is Uncursed") >= 0 && Row(706) >= 0, "She Is Uncursed on"); g_mcV[MC_HER_UNCURSED] = 0; Page(MFP_EILEEN);
    // the player turns Play As while the page is open: the pairs change over, the chosen row stays the chosen row
    On(Row(1)); Key(MFI_KL); CK(V(1) == 0 && U->focus == Row(1) && Row(702) < 0 && Ours("Her Weapon") >= 0, "Play As Henry: weapon %d", Ours("Her Weapon"));
    Key(MFI_KR); Wait(900); CK(V(1) == 1 && INI(1) == 1 && Row(702) >= 0 && Ours("Her Weapon") < 0, "Play As Eileen");
}
static void Companion(void)  // v3.108.0 COMPANION: Henry walks with her
{
    static const char *const kHis[] = { "His Health", "He Is Unhurt", "He Follows" }, *const kHer[] = { "Her Health", "She Is Unhurt", "She Follows" };
    int i;
    Page(MFP_EILEEN); PAGE(NEW_TAB); On(Row(709)); CK(U->focus == 1 && !strcmp(Text(1), "Eileen"), "under Play As: %d, %s", U->focus, Text(1));
    Key(MFI_KR); CK(V(709) == 1 && INI(709) == 0, "a step"); Wait(900); CK(INI(709) == 1 && U->focus == Row(709) && !strcmp(Text(1), "Henry"), "kept: %g", INI(709));
    // at once, with the page open: ours for her Invulnerable, our words say his; her other two of the pairs stay hers
    PAGE(LOOK "His Health, Her Curse, He Is Unhurt, He Follows, Companion Outfit, 701 702 703 705 706 707 708 " TAIL);
    CK(MfRowWhy(g_mhPage.rows[Row(702)]) && MfRowWhy(g_mhPage.rows[Row(706)]) && !MfRowWhy(g_mhPage.rows[Row(703)]), "702 and 706 are grey, 703 is not");
    {   // v3.119.0: Never Cursed is locked and keeps its value; the outfit is his: one word, nothing to change, Eileen's own choice untouched
        const float was = V(706), ini = INI(706);
        const int sets = K->sets, eo = eo_outfit;
        CK(!strcmp(MfRowWhy(g_mhPage.rows[Row(706)]), "Needs Companion Eileen"), "706: %s", MfRowWhy(g_mhPage.rows[Row(706)]));
        On(Row(706)); Key(MFI_ENTER); Key(MFI_KR); Key(MFI_KL); Wait(900); CK(V(706) == was && INI(706) == ini && K->sets == sets, "706 does not move");
        g_mcV[MC_HER_UNCURSED] = 1, ++T->changed; Wait(100);
        CK(Ours("She Is Uncursed") >= 0 && MfRowWhy(g_mhPage.rows[Ours("She Is Uncursed")]) && McGet(MC_HER_UNCURSED) == 1, "ours, when it is on: grey too, and stays on");
        g_mcV[MC_HER_UNCURSED] = 0, ++T->changed; Page(MFP_EILEEN);
        eo_outfit = 1;
        { const MfRow *const r = g_mhPage.rows[Ours("Companion Outfit")];
          CK(r == &g_mrHisOutfit[0] && r->count == 1 && !strcmp(r->names[(int)r->get(r->arg)], "Default") && !strcmp(MfRowWhy(r), "Henry has one outfit so far."), "his outfit"); }
        On(Ours("Companion Outfit")); Key(MFI_ENTER); Key(MFI_KR); Key(MFI_KL); Wait(900); CK(eo_outfit == 1, "Eileen's outfit: %d", eo_outfit);
        V(709) = INI(709) = 0, ++T->changed; Page(MFP_EILEEN);
        { const MfRow *const r = g_mhPage.rows[Ours("Companion Outfit")]; CK(r != &g_mrHisOutfit[0] && r->get(r->arg) == 2 && !MfRowWhy(g_mhPage.rows[Row(706)]), "hers again: %g", r->get(r->arg)); }
        eo_outfit = eo; V(709) = INI(709) = 1, ++T->changed; Page(MFP_EILEEN);
    }
    CK(!strcmp(g_mhPage.rows[Ours("His Health")]->help, "Henry's health now.") && !strcmp(g_mhPage.rows[Ours("He Follows")]->help, "Henry comes along even when he is far away."), "the lines");
    g_mcV[MC_HER_UNHURT] = 1, ++T->changed; Wait(100); CK(Ours("He Is Unhurt") >= 0 && Row(704) < 0, "on: hers has no word"); g_mcV[MC_HER_UNHURT] = 0, ++T->changed; Wait(100);
    K->moment = 1; Wait(2500); CK(Row(704) < 0 && Ours("He Is Unhurt") >= 0, "a scene changes nothing"); K->moment = 0; Wait(2500);
    On(Row(709)); Key(MFI_KL); Wait(900); PAGE(NEW_TAB); CK(INI(709) == 0, "Eileen again");
    for (i = 0; i < 3; ++i) CK(Ours(kHis[i]) < 0 && (i == 1 || Ours(kHer[i]) >= 0), "%s", kHis[i]);
    // Henry is played: she is the one at the side, whatever the row says
    V(709) = INI(709) = 1, V(1) = 0, ++T->changed; Page(MFP_EILEEN); CK(Ours("Her Health") >= 0 && Ours("She Is Unhurt") >= 0 && Ours("She Follows") >= 0 && MfRowWhy(g_mhPage.rows[Row(709)]), "Henry is played");
    V(709) = INI(709) = 0, V(1) = 1, ++T->changed; Page(MFP_EILEEN); PAGE(NEW_TAB);
}
static void Mute(void)  // v3.119.0: Mute Henry still On in her ini: Off once, at a moment she allows, by her own set
{
    int w;
    Wait(4000); CK(INI(806) == 0 && g_prwMuteDone, "Off: nothing to do");
    g_prwMuteDone = 0, V(806) = INI(806) = 1, K->moment = 1, ++T->changed, w = K->writes;
    Wait(4000); CK(INI(806) == 1 && K->writes == w && !g_prwMuteDone, "not in a scene");
    K->moment = 0, V(1) = 0, ++T->changed; Wait(4000); CK(INI(806) == 1 && K->writes == w, "not while Henry is played");
    V(1) = 1, ++T->changed; Wait(4000);
    CK(INI(806) == 0 && V(806) == 0 && K->writes == w + 1 && K->lastSave && g_prwMuteDone && !K->greySets && !K->badv, "Off in her ini, one write: %g", INI(806));
    V(806) = INI(806) = 1, ++T->changed; Wait(4000); CK(INI(806) == 1 && K->writes == w + 1, "once a session");
    V(806) = INI(806) = 0, ++T->changed;
}
static void Moves(void)  // a row becomes ours, and hers again, with the page open
{
    int s, y;
    Page(MFP_HUD); On(Row(306)); K->ours[IndexOf(304)] = K->ours[IndexOf(1101)] = 1; s = U->scroll, y = U->focus - s; Wait(2500);
    CK(Row(304) < 0 && Row(1101) < 0 && U->focus == Row(306) && U->focus - U->scroll == y, "304 is ours: focus %d, 306 at %d, line %d of %d", U->focus, Row(306), U->focus - U->scroll, y);
    K->moment = 1; Wait(2500); CK(Row(304) < 0 && !PrwShown(304) && PrwShown(306), "a scene hides what we knew"); K->moment = 0; Wait(200); CK(Row(304) < 0, "after the scene");
    V(1) = 0, ++T->changed; Page(MFP_HUD); CK(Row(304) < 0, "ours, and Henry is played: her code asks for ours first"); V(1) = 1; ++T->changed;
    K->ours[IndexOf(304)] = 0; Wait(2500); CK(Row(304) >= 0 && Row(1101) < 0, "304 is hers again");
    K->ours[IndexOf(1101)] = 0; Wait(2500);
    Page(MFP_EILEEN);
    { int i; for (i = 901; i <= 909; ++i) K->ours[IndexOf(i)] = 1; ++T->changed; Frame(0, 0); CK(!strstr(g_mhPage.rows[g_mhPage.n - 1]->label, "Room 302") && Row(802) == g_mhPage.n - 1, "a heading without rows"); for (i = 901; i <= 909; ++i) K->ours[IndexOf(i)] = 0; ++T->changed; Frame(0, 0); PAGE(NEW_TAB); }
    // a change that waits for its save moves with its row
    // v3.113.0 BUNDLE: the HUD is ours: her rows of it go, with their headings; the ring's three stay, because only she draws hers
    Page(MFP_HUD); { int i; On(Row(308)); for (i = 301; i <= 310; ++i) if (!PrsAnchor(i)) K->ours[IndexOf(i)] = 1; for (i = 1101; i <= 1104; ++i) K->ours[IndexOf(i)] = 1; ++T->changed; Frame(0, 0); PAGE(HUD1 "307 308 309 Companion Meter, " HUD2); CK(U->focus == Row(308), "the chosen row");
      for (i = 301; i <= 310; ++i) K->ours[IndexOf(i)] = 0; for (i = 1101; i <= 1104; ++i) K->ours[IndexOf(i)] = 0; ++T->changed; Frame(0, 0); PAGE(NEW_HUD); }
    On(Row(306)); Key(MFI_KR); K->ours[IndexOf(301)] = 1, ++T->changed; Frame(0, 0); CK(U->edit.dirty && U->edit.row == Row(306) && !strcmp(Text(Row(306)), "Always"), "the edit's row"); Wait(900); CK(INI(306) == 1, "saved: %g", INI(306));
    On(Row(306)); Key(MFI_KL); K->ours[IndexOf(306)] = 1, ++T->changed; K->ours[IndexOf(301)] = 0; Frame(0, 0); Wait(100); CK(Row(306) < 0 && !U->edit.dirty, "its row has gone"); K->ours[IndexOf(306)] = 0, V(306) = INI(306) = 0, ++T->changed; Frame(0, 0);
}
static void Settle(void)
{
    CK(PrwSet(101, 1, 0) == 2 && PrwSet(801, 0, 0) == 1 && INI(101) == 0 && V(101) == 1, "save 0"); CK(PrwSettle(0) == 1 && V(101) == 0 && V(801) == 1, "forgotten: %g", V(101));
    PrwSet(101, 1, 0); CK(PrwSettle(1) == 1 && INI(101) == 1, "kept: %g", INI(101)); PrwSet(101, 0, 1);
    PrwSet(101, 1, 0), K->refuse = 2; CK(PrwSettle(1) == 0, "the file cannot be written"); K->refuse = 0; V(101) = INI(101) = 0;
    CK(!PrwSet(101, NAN, 1) && !PrwSet(101, -1, 1) && !PrwSet(101, 3, 1) && !PrwSet(101, 0.5f, 1) && !PrwSet(311, 1, 1) && !PrwSet(4711, 1, 1) && !PrwSet(201, INFINITY, 0) && !PrwSet(201, -1, 0) && !K->badv, "bad values: %d reached her", K->badv);
    CK(PrwSet(201, 99, 1) == 1 && INI(201) == 5, "a bar is cut: %g", INI(201)); PrwSet(201, 4, 1);
    CK(!PrwShown(311) && PrwFind(311) && PrwFind(311)->kind == 6 && PrwFind(101)->flags == 1 && !PrwFind(4711), "find");
    CK(!PrwWhy(101) && !strcmp(PrwWhy(702), "Needs Eileen At Your Side") && !PrwNote(101), "why");
    { int g, i; for (i = 0; i < 60; ++i) PrwTick(); g = PrwGen(); for (i = 0; i < 200; ++i) PrwTick(); CK(PrwGen() == g, "a new number without a change"); K->moment = 1; for (i = 0; i < 60; ++i) PrwTick(); CK(PrwGen() != g, "a reason changed without a new number"); K->moment = 0; for (i = 0; i < 60; ++i) PrwTick(); }
}
static void Gone(void)  // she steps back while a change waits: both tabs at once as before, nothing said
{
    Page(MFP_HUD); On(Row(306)); Key(MFI_KR); Unsay(); T->ready = 0; Frame(0, 0); CK(!TAKES && !PrwOn(), "takes %d", TAKES); PAGE(HUD1 "Curse Meter, " HUD2); Wait(900); CK(!U->edit.dirty && !g_mhSayT, "said: %s", g_mhSay);
    CK(!PrwSettle(1), "what waited was not saved"); Without("ready fell"); T->ready = 1; K->live[IndexOf(306)] = 0, V(306) = 0; Page(MFP_EILEEN); Frame(0, 0); PAGE(NEW_TAB);
    On(Row(101)); g_mhOff = 1; Frame(0, 0); CK(!TAKES, "the menu is off"); g_mhOff = 0; Frame(0, 0);
}
static void Fault(int which)
{
    const LONG a = g_logAnomalies; int c, i; float m[2];
    PrwTick(); Page(MFP_EILEEN); PAGE(NEW_TAB);
    K->fault = which;
    if (which == 1) CK((m[0] = PrwGet(101)) == -1, "%g", m[0]); else if (which == 2) CK(!PrwSet(101, 1, 1), "set"); else if (which == 3) CK(PrwWhy(101) != NULL, "why"); else if (which == 4) CK(!PrwNote(101), "note"); else CK(!PrwSettle(1), "settle");
    CK(!TAKES && g_logAnomalies == a + 1, "call %d faulted: takes %d, %ld lines", which, TAKES, g_logAnomalies - a);
    K->fault = 0, c = K->calls + K->sets + K->settles;
    for (i = 0; i < 300; ++i) Frame(0, 0);
    CK(!TAKES && g_logAnomalies == a + 1 && c == K->calls + K->sets + K->settles, "after it: takes %d, %ld lines, %d calls", TAKES, g_logAnomalies - a, K->calls + K->sets + K->settles - c);
    Without("after a fault");
}
static void Bad(void)  // each table is looked at once, as at a start
{
    static const char *const kWhat[] = { "the mark", "the version", "the size", "the row size", "no rows", "a new kind", "NaN", "no words", "a letter", "an id twice" };
    int i;
    for (i = 0; i < 10; ++i) {
        Fresh(), g_prwHave = g_prwN = g_prwTextN = g_prwWordN = 0;
        switch (i) { case 0: T->magic ^= 1; break; case 1: T->version = 0; break; case 2: T->size = 0x3C; break; case 3: T->rowSize = 0x30; break; case 4: T->count = 0; break; case 5: RowOf(102)->kind = 7; break;
                     case 6: RowOf(201)->def = NAN; break; case 7: RowOf(101)->words = NULL; break; case 8: RowOf(101)->label = "Outf\x1Ft"; break; default: RowOf(909)->id = 101; }
        PrwTick(); CK(!TAKES && g_prwHave == -1, "%s: takes %d", kWhat[i], TAKES);
    }
    Without("a refused table");
    Fresh(), g_prwHave = g_prwN = g_prwTextN = g_prwWordN = 0, T->version = 7, T->size = 0x80; PrwTick(); CK(TAKES == 1, "a later version is taken");
}
// ---- v3.115.0 X2: [Menu] Enabled=0
#define ALL46 "1 709 [Her Look] 101 102 103 201 202 203 [When You Play Her] 401 402 501 502 503 504 601 602 603 1001 [At Your Side] 701 702 703 704 705 706 707 708 " \
    "[In Scenes] 801 802 [Eileen's HUD] 307 308 309 310 [Room 302] 901 902 903 904 905 906 907 908 909 [Cutscenes] 803 804 805 "
static void ExtraFake(void) {}
static int Logged(const char *what)             // lines of the log with these words
{
    static char b[1 << 16]; size_t n; int k = 0; char *p = b;
    if (!g_log) return -1;
    fflush(g_log), fseek(g_log, 0, SEEK_SET), n = fread(b, 1, sizeof b - 1, g_log), b[n] = 0, fseek(g_log, 0, SEEK_END);
    while ((p = strstr(p, what)) != NULL) ++k, ++p;
    return k;
}
static void Neutral(const char *how)            // KeepCheats=1 with every cheat turned in the file: none holds, no tick of theirs runs
{
    int i;
    for (i = 0; i < MC_N; ++i) CK(!kMcSpec[i].cheat || (g_mcV[i] == kMcSpec[i].def && !g_mcPend[i]), "%s: %s is %g", how, kMcSpec[i].key, g_mcV[i]);
    for (i = 0; i < MCA_N; ++i) CK(g_mcaV[i] == kMcaSpec[i].def && !g_mcaPend[i], "%s: %s", how, kMcaSpec[i].key);
    for (i = 0; i < MCB_N; ++i) CK(g_mcbV[i] == kMcbSpec[i].def && !g_mcbPend[i], "%s: %s", how, kMcbSpec[i].key);
    CK(!g_mcAnyPend && !g_mcbAnyPend && McSpeedFactor() == 1.0f && !McInvOn(), "%s: a cheat holds", how);
}
static void HersInstall(void)                   // the start as Init runs it, over the game's own bytes
{
    static const struct { DWORD va; BYTE b[8]; int n; } s[] = { { 0x4F8DD0, { 0xA1, 0x50, 0xBF, 7, 1, 0x85, 0xC0 }, 7 }, { 0x4F8E40, { 0xA1, 0x54, 0xBF, 7, 1, 0x85, 0xC0 }, 7 }, { 0x4F8E60, { 0xE8, 0x8B, 0xA3, 0xF0, 0xFF }, 5 },
        { 0x4F8B80, { 0x33, 0xC0, 0x50, 0xA3, 0x54, 0xBF, 7, 1 }, 8 }, { 0x55A160, { 0x8B, 0x44, 0x24, 4, 0x85, 0xC0, 0x74, 0x14 }, 8 }, { 0x56E960, { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 8 }, 6 }, { 0x4F5070, { 0xC6, 5, 0x30, 0x9C, 7, 1, 1 }, 7 } };
    int i; char b[16];
    TestWpps("Menu", "Enabled", "0", ""), TestWpps("Menu", "KeepCheats", "1", "");
    for (i = 0; i < MC_N; ++i) if (kMcSpec[i].key && kMcSpec[i].cheat) sprintf_s(b, sizeof b, "%d", (int)(kMcSpec[i].def == kMcSpec[i].hi ? kMcSpec[i].lo : kMcSpec[i].hi)), TestWpps("Menu", kMcSpec[i].key, b, "");
    for (i = 0; i < MCA_N; ++i) sprintf_s(b, sizeof b, "%d", (int)kMcaSpec[i].hi), TestWpps("Menu", kMcaSpec[i].key, b, "");
    for (i = 0; i < MCB_N; ++i) sprintf_s(b, sizeof b, "%d", kMcbSpec[i].hi), TestWpps("Menu", kMcbSpec[i].key, b, "");
    TestWpps("Menu", "TabsSeen", "0", "");
    for (i = 0; i < 7; ++i) memcpy((void *)(ULONG_PTR)s[i].va, s[i].b, s[i].n);
    g_exe = (HMODULE)0x400000, g_qsTickOn = 1, g_omReady = 1, g_extraTick = ExtraFake;
    McLoad(), McaLoad(), McbLoad(); MfInstall();
    for (i = 0; i < 7; ++i) CK(!memcmp((void *)(ULONG_PTR)s[i].va, s[i].b, s[i].n), "site %d was written", i);
    CK(MfHersOnly() && g_mfOne == MFP_EILEEN && g_mhUi.page == MFP_EILEEN && !MfKeyVk() && !g_mhPadHold && !g_mrCount[MFP_EILEEN], "the start");
    CK(g_logAnomalies == 0, "%ld anomalies", g_logAnomalies);
    Neutral("the start");
}
static void Nothing(const char *how, int s)     // s seconds of play: no row, no window, no notice, no tick of a cheat
{
    int i; const int w = g_iniWrites;
    for (i = 0; i < s * 60; ++i) g_clkD += 1000.0 / 60, MfPoll(), MfTick(), MfDraw();
    CK(!TAKES && !MfPauseRow() && !MfOpen(), "%s: takes %d, row %d", how, TAKES, MfPauseRow());
    MfSay("somebody's notice"); CK(!g_mhSayT, "%s: a notice", how);
    CK(g_iniWrites == w, "%s: %d writes", how, g_iniWrites - w);
    Neutral(how);
}
static void HersOpen(void) { MfStTaken(&g_mhSt, 1, TestTick()); MhBegin(TestTick()); MhGeo(&G); }
static void Hers(const char *how)
{
    static const int kKeys[] = { MFI_Q, MFI_E, MFI_LB, MFI_RB };
    int i, n, k; MfGeo a;
    if (tmpfile_s(&g_log)) g_log = NULL;
    HersInstall();
    CK(Logged("floating menu: off ([Menu] Enabled=0)") == 1 && Logged("floating menu: ") == 1, "the start's line");
    if (!T) { Nothing(how, 90); CK(!g_prwHave && Logged("the pause menu has no row Eileen's Settings ([Menu] Enabled=0): not there") == !strcmp(how, "hersold") && Logged("eileen's settings: ") == !strcmp(how, "hersold"), "%s: the log", how); return; }
    if (!strcmp(how, "hersbad")) { T->magic ^= 1; Nothing(how, 90); CK(g_prwHave == -1 && Logged("is not used (another mark") == 1 && Logged("has no row Eileen's Settings ([Menu] Enabled=0): a table we cannot read") == 1, "refused"); return; }
    // she is there, but not ready: a minute of play, then the table comes: the row is there in the same tick; nothing had to be written for it
    T->ready = 0; Nothing(how, 20); CK(!Logged("has no row"), "too early"); Nothing(how, 60); CK(Logged("has no row Eileen's Settings ([Menu] Enabled=0): she is not ready") == 1, "the line"); T->ready = 1; MfTick(); CK(TAKES == 1 && MfPauseRow() && MfPauseReady(), "a late table: takes %d", TAKES);
    MfSay("somebody's notice"); CK(!g_mhSayT, "a notice in play");
    g_extraTick = NULL; PrwTick(); CK(!TAKES && !MfPauseRow(), "no Extra Menu: takes %d", TAKES); g_extraTick = ExtraFake;
    g_hstEnable = 0; PrwTick(); CK(!TAKES && !MfPauseRow(), "no window: takes %d", TAKES); g_hstEnable = 1; PrwTick(); CK(TAKES == 1, "takes %d", TAKES);
    HersOpen(); CK(MfFocusPage() == MFP_EILEEN, "page %d", MfFocusPage());
    if (!strcmp(how, "hers157")) { char b[4096]; List(b, sizeof b); for (i = n = 0; i < g_mhPage.n; ++i) n += g_mhPage.rows[i]->set == MrHerSet; CK(n == 54 && strstr(b, "[Eileen's HUD] 301 302 303 304 305 306 307 308 309 310 [Colours] 1101 "), "%d rows: %s", n, b); CK(PrwOwnPlus() == 1, "her plus"); return; }
    PAGE(ALL46); CK(PrwOwnPlus() == 0, "no plus of her own");
    for (i = n = 0; i < g_mhPage.n; ++i) {
        const MfRow *r = g_mhPage.rows[i];
        if (r->kind == MF_HEAD) continue;
        CK(r->set == MrHerSet && r->page == MFP_EILEEN, "a row of ours: %s", r->label);
        for (k = 0; k < i; ++k) CK(g_mhPage.rows[k] != r, "%d twice", r->arg);
        ++n;
    }
    CK(n == 44 && g_prwN == 46, "%d of %d rows", n, g_prwN);
    CK(!g_mhSayT, "a notice at the opening: %s", g_mhSay);  // (the new tabs' one)
    // no way to another page: keys, pad, the pointer over the whole window's left edge
    for (i = 0; i < 4; ++i) { On(Row(503)); n = U->scroll; Key(kKeys[i]); CK(MfFocusPage() == MFP_EILEEN && U->focus == Row(503) && U->scroll == n, "control %d: page %d", i, MfFocusPage()); }
    MhGeo(&a); CK(a.rail.w == 0.0f && fabsf(a.rows.x - a.win.x - MF_PADX * a.u) < 0.01f && a.vis > 5, "the strip: %g wide", a.rail.w);
    for (i = 0; i < 40; ++i) for (k = 0; k < 4; ++k) {
        g_mhIn.mx = a.win.x + 2.0f + 18.0f * k * a.u, g_mhIn.my = a.win.y + 60.0f * a.u + (a.win.h - 62.0f * a.u) * i / 40.0f, g_mhIn.moved = g_mhIn.mouse = 1; Key(MFI_ML);
        CK(MfFocusPage() == MFP_EILEEN && U->rail < 0, "a click at %d, %d: page %d", k, i, MfFocusPage());
    }
    g_mhIn.mx = g_mhIn.my = 0; Wait(900); Fresh(), ++T->changed; Frame(0, 0);
    // her rows work: a step, its end, a refused one with its words; a row that becomes ours goes, and comes back
    On(Row(502)); Key(MFI_ENTER); CK(INI(502) == 1 - RowOf(502)->def, "Regen: %g", INI(502)); On(Row(307)); Key(MFI_KR); Wait(900); CK(INI(307) == 1, "Curse Meter: %g", INI(307));
    K->refuse = 1; On(Row(705)); Key(MFI_ENTER); CK(Said("It could not be saved."), "%s", g_mhSay); K->refuse = 0; Unsay();
    K->ours[IndexOf(309)] = 1; Wait(2000); CK(Row(309) < 0 && Row(308) >= 0 && MfFocusPage() == MFP_EILEEN, "309 is ours"); K->ours[IndexOf(309)] = 0; Wait(2000); PAGE(ALL46);
    V(1) = 0; ++T->changed; Wait(2000); PAGE(ALL46); CK(MfRowWhy(g_mhPage.rows[Row(704)]) != NULL, "as Henry: grey, not ours in its place"); V(1) = 1; ++T->changed; Wait(100);
    Neutral("the open window");
    // she faults under the open window: it closes by itself, the row goes
    K->fault = 3; Frame(0, 0); Frame(0, 0); CK(!TAKES && !MfPauseRow() && g_mhSt.st != MFS_OPEN, "a fault: takes %d, state %d", TAKES, g_mhSt.st);
}
// ---- v3.117.0 REGEN: Eileen's Regen beside her v1.60.0 (no rows 502 to 504), her v1.59.0 (her three rows) and without her: the row, the healing of the real
// tick (RgTick over the game's own 0x52D1D0), the ini
#define HP (*(volatile float *)0x10A0F28)
static float Heals(double s)                    // s seconds of play from 50 of 100: what was healed
{
    double t;
    HP = 50; RgReset(&g_rg);                    // (no loss before)
    for (t = 0; t < s; t += 1.0 / 60) g_clkD += 1000.0 / 60, RgTick();
    return HP - 50;
}
static const char *Ini(const char *k) { static char b[4][64]; static int i; i = (i + 1) & 3; TestGpps("Gameplay", k, "-", b[i], 64, ""); return b[i]; }
static int Is5(float v) { return v > 4.9f && v < 5.1f; }
static int Inis(const char *a, const char *b, const char *c) { return !strcmp(Ini("EileenRegen"), a) && !strcmp(Ini("EileenRegenRate"), b) && !strcmp(Ini("EileenRegenDelay"), c); }
static void Hers3(const char *a, const char *b, const char *c) { TestWpps("Defense", "Regen", a, ""), TestWpps("Defense", "RegenRate", b, ""), TestWpps("Defense", "RegenDelay", c, ""); }
// Options: Gameplay > Player > Eileen > Eileen's Regen, the real record of layout.inc, beside the row of the floating menu
static DWORD g_optRec[14];
static int OptGet(void) { return ((int(__cdecl *)(void))(ULONG_PTR)g_optRec[1])(); }
static int OptLine(const char *t) { return ((int(__cdecl *)(void))(ULONG_PTR)g_optRec[6])() == Ol4Add(t); }
static void OptPress(int pad)  // 8 = right, 4 = left, 0 = nothing
{
    BYTE c[6] = { 0xB8, 0, 0, 0, 0, 0xC3 }; static const BYTE z[3] = { 0x33, 0xC0, 0xC3 };
    c[1] = (BYTE)pad; memcpy((void *)0x5542C0, c, 6); memcpy((void *)0x4F84A0, z, 3);
    ((int(__cdecl *)(BYTE *, int))(ULONG_PTR)g_optRec[0])(NULL, 2);
    c[1] = 0; memcpy((void *)0x5542C0, c, 6);
}
#define BOTH(v, t) CK(OptGet() == (v) && !strcmp(Text(Ours("Eileen's Regen")), (v) ? "1" : "0") && g_rh.on == (v), "%s: Options %d, the menu %s", t, OptGet(), Text(Ours("Eileen's Regen")))
static void RegenOptions(void)
{
    const OlRowDef *const d = OlRowNth(kOlPage[LP_PEILEEN].rows, 1, 4); int w;
    CK(d && d->src == OLS_HERREGEN && OlSrcNew(OLS_HERREGEN, g_optRec, d) && g_optRec[4] == 2, "the record");
    g_lpTable[LP_PEILEEN] = g_optRec, g_lpCount[LP_PEILEEN] = 1;
    TestWpps("Gameplay", "EileenRegen", "Auto", ""), TestWpps("Gameplay", "EileenRegenRate", "Auto", ""), TestWpps("Gameplay", "EileenRegenDelay", "Auto", ""); Hers3("1", "7", "45"); g_rhUnsaved = 0; RgIniReread();
    BOTH(1, "hers"); RgSnapshot(), g_snapOn = 1;
    CK(!RgChanged() && !OlSrcChanged(OLS_HERREGEN) && !RhLkGrey(LP_PEILEEN, 0) && OptLine(OLW_PEILEEN_EILEEN_S_REGEN_VD_ON), "as it opened");
    OptPress(0); BOTH(1, "no press"); CK(Inis("Auto", "Auto", "Auto"), "nothing written");
    OptPress(8); BOTH(0, "a step in Options"); CK(Inis("Off", "7", "45") && RgChanged() && OlSrcChanged(OLS_HERREGEN) && OptLine(OLW_PEILEEN_EILEEN_S_REGEN_VD_OFF) && Heals(60) == 0, "written, yellow, asked for, no healing: %s", Ini("EileenRegen"));
    OptPress(4); BOTH(1, "stepped back"); CK(Inis("Auto", "Auto", "Auto") && !g_rh.own && g_rh.rate == 7 && !RgChanged() && !OlSrcChanged(OLS_HERREGEN), "back at Auto: %s %s %s", Ini("EileenRegen"), Ini("EileenRegenRate"), Ini("EileenRegenDelay"));
    OptPress(8); RgDiscard(); BOTH(1, "No at the exit"); CK(Inis("Auto", "Auto", "Auto") && !g_rh.own && !RgChanged(), "No: Auto again: %s %s %s", Ini("EileenRegen"), Ini("EileenRegenRate"), Ini("EileenRegenDelay"));
    OptPress(8); g_snapOn = 0; BOTH(0, "Yes"); CK(Inis("Off", "7", "45") && g_rh.own == 7, "Yes: it stays"); RgIniReread(); BOTH(0, "read again");
    On(Ours("Eileen's Regen")); Key(MFI_ENTER); Wait(900); BOTH(1, "a change in the menu"); CK(Inis("On", "7", "45"), "ours");
    RgSnapshot(), g_snapOn = 1; OptPress(8); TestWpps("Gameplay", "EileenRegenRate", "12", ""); RgIniReread(); CK(!RgChanged() && g_rh.rate == 12, "an edit of the file while Options is open is the new old value"); RgDiscard(); BOTH(0, "and No leaves it");
    OptPress(8); BOTH(1, "On again");
    w = g_iniWrites; g_rgLevel = 1; CK(RhLkGrey(LP_PEILEEN, 0) && OptLine("Not while Regeneration is on."), "grey with x1"); OptPress(8); CK(g_rh.on && g_iniWrites == w, "a grey row takes nothing"); g_rgLevel = 0;
    V(1) = 0; CK(RhLkGrey(LP_PEILEEN, 0) && OptLine("Only while you play Eileen"), "grey as Henry"); OptPress(8); CK(g_rh.on && g_iniWrites == w, "nor as Henry"); V(1) = 1;
    CK(!RhLkGrey(LP_PEILEEN, 0) && !RhLkGrey(LP_PEILEEN, 1) && !RhLkGrey(LP_PLAYER, 0), "usable again; no other row");
    g_snapOn = 0, g_lpTable[LP_PEILEEN] = NULL, g_lpCount[LP_PEILEEN] = 0;
    Hers3("0", "2", "120"); TestWpps("Gameplay", "EileenRegenRate", "15", ""); RgIniReread();
}
static void Hers160(void)  // [Menu] Enabled=0: the window Eileen's Settings is built from her table (none of ours); the page in Options has our row, its value and its reasons
{
    int i; HersInstall(); g_rgReady = 1; T->ready = 1; for (i = 0; i < 5400 && !TAKES; ++i) g_clkD += 1000.0 / 60, MfPoll(), MfTick(), MfDraw(); CK(TAKES == 1 && MfPauseRow() && MfHersOnly(), "takes %d", TAKES);
    CK(PeoRegenRow(), "no row in Options");
    HersOpen(); CK(MfFocusPage() == MFP_EILEEN && Ours("Eileen's Regen") < 0 && Row(101) >= 0, "the window");
    CK(OlSrcNew(OLS_HERREGEN, g_optRec, OlRowNth(kOlPage[LP_PEILEEN].rows, 1, 4)), "the record"); V(1) = 1; RgPeLook(1);
    TestWpps("Gameplay", "EileenRegen", "Auto", ""); RgIniReread(); g_snapOn = 0;
    CK(!RhWhy() && OptGet() == 1, "usable: %s", RhWhy() ? RhWhy() : "-"); OptPress(8); CK(!OptGet() && !strcmp(Ini("EileenRegen"), "Off"), "Off: %s", Ini("EileenRegen"));
}
static void Regen(const char *how)
{
    static const DWORD kBusy[] = { 0xFD5AA0, 0xFD5BB0, 0xFD5C28, 0x10A1914, 0xECB1B4, 0xFD5A74 };
    BYTE kHeal[59] = { 0 };                     // the game's own PlayerHealAmount, read from the stock exe (SH4Decomp orig\sh4.exe, read only): no game code in this file
    FILE *fx = NULL;
    const int v160 = !strcmp(how, "regen160"), v159 = !strcmp(how, "regen159");
    int i, w; float h;
    if (fopen_s(&fx, "sh4.exe", "rb") || fseek(fx, 0x12C3D0, SEEK_SET) || fread(kHeal, 1, 59, fx) != 59) CK(0, "the stock exe cannot be read");
    if (fx) fclose(fx);
    memcpy((void *)0x52D1D0, kHeal, 59);
    *(DWORD *)0xFD5BA0 = RG_P, *(DWORD *)(RG_P + 0x1B0) = RG_P + 0xC0, *(int *)0x5D5248 = 60;
    g_exe = (HMODULE)0x400000, g_qsTickOn = 1, g_gp[GP_REGEN] = 0;
    if (K) V(1) = 1;
    RgInit(); RegenInstall(); CK(g_rgReady, "not installed"); CK(!g_rgLevel, "Regeneration is on");
    CK(Inis("Auto", "Auto", "Auto"), "a new ini: %s %s %s", Ini("EileenRegen"), Ini("EileenRegenRate"), Ini("EileenRegenDelay"));
    Page(MFP_HENRY);
    if (!v160) {                                // without her, and beside v1.59.0: nothing of ours
        CK(PrwRegenGone() == 0 && Ours("Eileen's Regen") < 0, "%s: our row is there", how);
        if (v159) { PAGE(PLAYER1 "502 503 504 " PLAYER2); CK(!strcmp(g_mhPage.rows[Row(502)]->label, "Eileen's Regen"), "hers"); } else PAGE(PLAYER1 PLAYER2);
        CK(Heals(60) == 0, "%s: we heal", how);
        if (v159) { V(502) = 0; CK(Heals(60) == 0, "her switch is Off: we heal"); V(502) = 1, V(1) = 0; CK(Heals(60) == 0, "Henry: we heal"); }
        CK(MfRowAt(MFP_HENRY, Ours("Regeneration"))->help[0] && !strcmp(MfRowAt(MFP_HENRY, Ours("Regeneration"))->help, v159 && V(1) ? RG_TXT_PE_OFF : OLW_PLAYER_REGENERATION_D), "Regeneration's line");
        CK(Inis("Auto", "Auto", "Auto"), "the ini");
        return;
    }
    // the row: right under Regeneration, once, On (as today in her mod), its words
    PAGE(PLAYER1 "Eileen's Regen, " PLAYER2);
    i = Ours("Eileen's Regen"); CK(i == Ours("Regeneration") + 1 && !strcmp(Text(i), "1") && !MfRowWhy(g_mhPage.rows[i]) && g_mhPage.rows[i]->def == 1 && g_mhPage.rows[i]->kind == MF_SWITCH, "the row: %s", Text(i));
    CK(strlen(g_mhPage.rows[i]->help) <= 60 && !MfRowsMoved(MFP_HENRY), "its line, %d characters", (int)strlen(g_mhPage.rows[i]->help));
    Page(MFP_EILEEN); CK(Ours("Eileen's Regen") < 0, "on the tab Eileen too"); Page(MFP_HENRY);
    // the healing: hers, 5 % a minute; each condition alone stops it
    h = Heals(60); CK(Is5(h), "a minute: %.3f", h); CK(g_rgWho == RGW_SLOW, "who %d", g_rgWho);
    CK(!strcmp(MfRowAt(MFP_HENRY, Ours("Regeneration"))->help, RG_TXT_PE_OFF) && RgRowDesc() == MSG_RG0 + RGT_PE, "Regeneration Off: its line says that hers goes on");
#define STOP(x, back) do { x; h = Heals(20); CK(h == 0, "%s: %.3f", #x, h); back; h = Heals(60); CK(Is5(h), "%s: %.3f", #back, h); } while (0)
    STOP(K->active = 1, K->active = 0);         // she heals herself
    STOP(V(1) = 0, V(1) = 1);                   // Henry
    STOP(g_rgReady = 0, g_rgReady = 1);
    STOP(g_prwHave = 0, g_prwHave = 1);         // her table is not read
    STOP(g_prwHave = -1, g_prwHave = 1);        // refused
    STOP(g_prwRow[5].id = 502, g_prwRow[5].id = RowOf((int)PrsRowIn(T, 5)->id)->id);  // a row 502
    STOP(g_rh.on = 0, g_rh.on = 1);
    STOP(g_rh.rate = 0, g_rh.rate = 5);
    STOP((*(int *)0xFD5A90 = 1, *(BYTE *)0x13D8143 = 0), *(int *)0xFD5A90 = 4);       // Room 302, both halves
    STOP((*(int *)0xFD5A90 = 1, *(BYTE *)0x13D8143 = 0x80), *(int *)0xFD5A90 = 4);
    STOP(*(int *)0xFD5C20 = 2, *(int *)0xFD5C20 = 0);                                  // the pause
    STOP(*(float *)0x10A3320 = 1, *(float *)0x10A3320 = 0); STOP(*(float *)0x10A2EE0 = 1, *(float *)0x10A2EE0 = 0);  // an aura
    for (i = 0; i < (int)(sizeof kBusy / sizeof kBusy[0]); ++i) STOP(*(int *)(ULONG_PTR)kBusy[i] = 1, *(int *)(ULONG_PTR)kBusy[i] = 0);
    g_rgLevel = 1; h = Heals(60); CK(h > 14.9f && h < 15.1f && g_rgWho == RGW_EILEEN, "x1: %.3f, alone, not on top", h);
    PrwTick(); CK(MfRowWhy(g_mhPage.rows[Ours("Eileen's Regen")]) && !strcmp(MfRowWhy(g_mhPage.rows[Ours("Eileen's Regen")]), "Not while Regeneration is on."), "grey with x1");
    w = g_iniWrites; On(Ours("Eileen's Regen")); Key(MFI_ENTER); CK(g_iniWrites == w && g_rh.on, "a grey row takes nothing");
    g_rgLevel = 0, V(1) = 0; CK(!strcmp(MfRowWhy(g_mhPage.rows[Ours("Eileen's Regen")]), "Only while you play Eileen"), "grey as Henry"); V(1) = 1;
    CK(!MfRowWhy(g_mhPage.rows[Ours("Eileen's Regen")]), "usable again");
    // a loss: 60 s, then on
    Heals(1); HP = 40; for (i = 0; i < 59 * 60; ++i) g_clkD += 1000.0 / 60, RgTick(); CK(HP == 40, "inside the wait: %.3f", HP);
    for (i = 0; i < 61 * 60; ++i) g_clkD += 1000.0 / 60, RgTick(); CK(Is5(HP - 40), "after it: %.3f", HP);
    // the values: hers until the row is changed, then ours; hers are never written
    Hers3("1", "10", "30"); RgIniReread(); CK(g_rh.rate == 10 && g_rh.delay == 30 && !g_rh.own, "hers: %g, %g", g_rh.rate, g_rh.delay); h = Heals(60); CK(h > 9.9f && h < 10.1f, "10 %%: %.3f", h);
    Hers3("0", "10", "45"); RgIniReread(); CK(!g_rh.on && !strcmp(Text(Ours("Eileen's Regen")), "0") && Heals(60) == 0, "hers is 0: Off");
    On(Ours("Eileen's Regen")); Key(MFI_ENTER); Wait(900); CK(Inis("On", "10", "45") && g_rh.own == 7, "the row writes all three: %s %s %s", Ini("EileenRegen"), Ini("EileenRegenRate"), Ini("EileenRegenDelay"));
    { char b[3][64]; TestGpps("Defense", "Regen", "", b[0], 64, ""), TestGpps("Defense", "RegenRate", "", b[1], 64, ""), TestGpps("Defense", "RegenDelay", "", b[2], 64, ""); CK(!strcmp(b[0], "0") && !strcmp(b[1], "10") && !strcmp(b[2], "45"), "hers: %s %s %s", b[0], b[1], b[2]); }
    h = Heals(60); CK(h > 9.9f && h < 10.1f, "On: %.3f", h);
    Hers3("0", "2", "120"); RgIniReread(); RgInit(); CK(g_rh.on && g_rh.rate == 10 && g_rh.delay == 45, "hers does not count any more");
    On(Ours("Eileen's Regen")); Key(MFI_ENTER); Wait(900); CK(Inis("Off", "10", "45") && Heals(60) == 0, "Off: %s", Ini("EileenRegen"));
    TestWpps("Gameplay", "EileenRegen", "On", ""), TestWpps("Gameplay", "EileenRegenRate", "15", ""); RgIniReread(); CK(g_rh.on && g_rh.rate == 15, "typed in our ini");
    g_testRo = 1; On(Ours("Eileen's Regen")); Key(MFI_ENTER); Wait(900); CK(!g_rh.on && g_rhUnsaved, "a write-protected ini"); RgIniReread(); CK(!g_rh.on, "the choice stands"); g_testRo = 0;
    CK(!RgStealViaGameNow(), "Life Steal: straight to 0x52D1D0");
    RegenOptions(); On(Ours("Eileen's Regen")); Key(MFI_ENTER); Wait(900); CK(!g_rh.on, "Off, for the next part");
    // her table goes from the menu (not ready): her rows go, ours with them; the healing stays
    On(Ours("Eileen's Regen")); Key(MFI_ENTER); Wait(900); T->ready = 0; Frame(0, 0); CK(Ours("Eileen's Regen") < 0 && Ours("Regeneration") >= 0, "no list"); h = Heals(60); CK(h > 14.9f && h < 15.1f, "the healing: %.3f", h);
    T->ready = 1; Frame(0, 0); CK(Ours("Eileen's Regen") == Ours("Regeneration") + 1, "back");
    CK(g_logAnomalies == 0, "%ld anomalies", g_logAnomalies);
}
static int Sames(const char *l, int id)         // how many rows of the page have this label or are her row id
{
    int i, n = 0;
    for (i = 0; i < g_mhPage.n; ++i) n += !strcmp(g_mhPage.rows[i]->label, l) || (g_mhPage.rows[i]->set == MrHerSet && g_mhPage.rows[i]->arg == id);
    return n;
}
static void Coat(void)                          // v3.123.0: her row 710 (Henry's Outfit) stands in the place of our Companion Outfit while Henry walks with her, and nowhere else
{
    int ours, w;
    V(1) = INI(1) = 1, V(709) = INI(709) = 0, eo_outfit = 1, ++T->changed; Page(MFP_EILEEN);
    ours = Ours("Companion Outfit"); CK(ours >= 0 && ours == Ours("She Follows") + 1 && Row(710) < 0 && Sames("Companion Outfit", 710) == 1, "Eileen at her side: ours at %d, hers at %d", ours, Row(710));
    V(709) = INI(709) = 1, ++T->changed; Page(MFP_EILEEN);
    CK(Row(710) >= 0 && Row(710) == Ours("He Follows") + 1 && Ours("Companion Outfit") < 0 && Sames("Companion Outfit", 710) == 1, "Henry: hers at %d, ours was at %d", Row(710), ours);
    CK(!strcmp(Text(Row(710)), "Default") && !MfRowWhy(g_mhPage.rows[Row(710)]), "her row: %s", Text(Row(710)));
    w = K->writes; On(Row(710)); Key(MFI_KR); Wait(900); CK(INI(710) == 1 && K->writes == w + 1 && !strcmp(Text(Row(710)), "Coat"), "the coat: %g", INI(710));
    CK(eo_outfit == 1, "Eileen's own outfit: %d", eo_outfit);
    V(709) = INI(709) = 0, ++T->changed; Page(MFP_EILEEN); CK(Ours("Companion Outfit") == ours && Row(710) < 0 && INI(710) == 1, "Eileen again: hers stays as chosen");
    V(1) = INI(1) = 0, V(709) = INI(709) = 1, ++T->changed; Page(MFP_EILEEN); CK(Ours("Companion Outfit") >= 0 && Row(710) < 0, "Henry is played: ours");
    CK(g_logAnomalies == 0, "%ld anomalies", g_logAnomalies);
}
int main(int argc, char **argv)
{
    static const char *const kRun[] = { "absent", "old", "bad", "all", "fault1", "fault2", "fault3", "fault4", "fault5", "hers", "hers157", "hersbad", "hersold", "hersnone", "regen160", "regen159", "regennone", "hers160", "coat" };
    const char *how; int k;
    if (argc < 2 || strcmp(argv[1], "child")) {
        int run, sum = 0;
        for (run = 0; run < 19; ++run) {
            int tries; DWORD rc = 1;
            for (tries = 0; tries < 20; ++tries) {
                char exe[MAX_PATH], cmd[MAX_PATH + 32]; STARTUPINFOA si = { sizeof si }; PROCESS_INFORMATION pi; void *m;
                GetModuleFileNameA(NULL, exe, sizeof exe); sprintf_s(cmd, sizeof cmd, "\"%s\" child %s", exe, kRun[run]);
                if (!CreateProcessA(exe, cmd, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi)) return printf("cannot start myself\n"), 1;
                m = VirtualAllocEx(pi.hProcess, (void *)0x400000, 0x1000000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
                if (!m) { TerminateProcess(pi.hProcess, 9); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); continue; }
                ResumeThread(pi.hThread); if (WaitForSingleObject(pi.hProcess, 300000)) TerminateProcess(pi.hProcess, 8), printf("no end after 300 s\n");
                GetExitCodeProcess(pi.hProcess, &rc); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); break;
            }
            if (rc) printf("%s: FAILED (%lu)\n", kRun[run], rc), sum = 1;
        }
        printf("perows_test: %s\n", sum ? "FAILED" : "19 runs ok");
        return sum;
    }
    how = argv[2];
    setvbuf(stdout, NULL, _IONBF, 0);
    memset((void *)0x401000, 0xC3, 0x1BE000);
    { static const BYTE z[3] = { 0x33, 0xC0, 0xC3 }; memcpy((void *)0x449DD0, z, 3); }
    *(int *)0x1236D4C = 6; *(int *)0xFD5A84 = 2; *(int *)0xFD5A90 = 4; *(int *)0x5D524C = 1280; *(int *)0x5D5250 = 720; *(float *)0x10A0F28 = 100.0f; *(float *)0x10A0F4C = 100.0f;
    strcpy_s(g_iniPath, sizeof g_iniPath, "X:\\none\\SH4Refined.ini"); InitializeCriticalSection(&g_gpLock); g_hwnd = (HWND)(ULONG_PTR)1;
    for (k = 0; k < NKEYS; ++k) if (kIniKeys[k].def && kIniKeys[k].def[0]) TestWpps(kIniKeys[k].section, kIniKeys[k].key, kIniKeys[k].def, "");
    TestWpps("Menu", "TabsSeen", "1", ""); g_hstEnable = 1;
    CamReadIni(1), HudSetInit();
    if (strncmp(how, "hers", 4)) MfUiInit(U, 1, 0.5f), MfRowsInit(), g_mhVk = VK_F8, g_mhPadHold = 0;  // v3.115.0 X2
    if (strcmp(how, "absent") && strcmp(how, "hersnone") && strcmp(how, "regennone")) {
        char p[MAX_PATH]; HMODULE m;
        GetModuleFileNameA(NULL, p, sizeof p); *strrchr(p, '\\') = 0; strcat_s(p, sizeof p, !strcmp(how, "old") || !strcmp(how, "hersold") ? "\\perows\\old\\dsound.dll" : !strcmp(how, "coat") ? "\\perows\\v163\\dsound.dll" : (!strcmp(how, "regen160") || !strcmp(how, "hers160")) ? "\\perows\\v160\\dsound.dll" : !strcmp(how, "hers") || !strcmp(how, "regen159") ? "\\perows\\new\\dsound.dll" : "\\perows\\dsound.dll");
        m = LoadLibraryA(p); CK(m && GetModuleHandleA("dsound.dll") == m, "no stand-in at %s", p); if (!m) return 1;
        CK(GetProcAddress(m, "SH4PE_Patches") != NULL, "exports");
        if (strcmp(how, "old") && strcmp(how, "hersold")) K = (Knobs *)GetProcAddress(m, "K"), T = (PeTable *)GetProcAddress(m, "SH4PE_Rows"), Fresh = (void (*)(void))GetProcAddress(m, "Fresh"), RowOf = (PeRow *(*)(int))GetProcAddress(m, "RowOf"), IndexOf = (int (*)(int))GetProcAddress(m, "IndexOf"), Fresh();
    }
    if (!strcmp(how, "hers160")) { Hers160(); printf("%-7s %5d checks, %d bad\n", how, g_n, g_bad); return g_bad != 0; }  // v3.117.0 REGEN
    if (!strncmp(how, "hers", 4)) { Hers(how); printf("%-7s %5d checks, %d bad\n", how, g_n, g_bad); return g_bad != 0; }  // v3.115.0 X2
    if (!strcmp(how, "all")) Takes();
    g_mhOn = 1, g_mhDrawn = 1; PrwTick(); MfStTaken(&g_mhSt, 1, TestTick()); MhBegin(TestTick()); MhGeo(&G);
    if (!strncmp(how, "regen", 5)) Regen(how);  // v3.117.0 REGEN
    else if (!strcmp(how, "coat")) Coat();      // v3.123.0
    else if (!K) {
        if (tmpfile_s(&g_log)) g_log = NULL;  // v3.115.0 X2: with the menu on nobody misses the row Eileen's Settings
        Without(how); g_clkD += 5000; Without(how); g_clkD += 60000; Without(how); CK(Logged("has no row") == 0, "a line about the other row");
    }
    else if (!strcmp(how, "bad")) Bad();
    else if (!strcmp(how, "all")) { Rows(); Edit(); Doubles(); Companion(); Mute(); Moves(); Settle(); Gone(); CK(g_logAnomalies == 0, "%ld anomalies", g_logAnomalies); }
    else Fault(how[5] - '0');
    printf("%-7s %5d checks, %d bad\n", how, g_n, g_bad);
    return g_bad != 0;
}
