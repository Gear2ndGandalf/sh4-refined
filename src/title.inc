// title.inc: v3.103.0 TITLE: the title menu's row Play As (v3.109.0: it shows the name alone, Henry or Eileen) and the word "Refined" / "Refined Eileen" under the logo.
// Included last (after menu.inc: perows.inc, words.inc, wordfit.inc). Everything goes in at the first frame end (FrameEndC), so after Playable Eileen's start.
// - The row: the input function 0x528A50 reads its rows from a table; it reads ours now (g_ttlItem: the game's five, with our row between Load and Options
//   while Playable Eileen is there), and its answer is counted back to the game's five, so 0x52A760 and everything behind it stay as they are.
//   No Playable Eileen = the game's own five rows, drawn by the game.
// - Who plays is asked and set through perows.inc (her table, as in Options and the floating menu: she saves it herself, at once). Only when that is not to be
//   had (an older one, or no floating menu): SH4PE_RequestEnabled(want, 1), which she takes up at the next New Game or Load; until then our last choice counts.
// - The word is put together from the letters of the logo's own texture at run time, piece by piece at each draw of the logo (sprite, zoom ghost, flicker, ash),
//   so its fades, flicker, zoom and ash play on it. F = an E without its lower arm on the foot of an I; D = an I and the right half of an O.
// - v3.112.0: Options > Interface > Title Menu ([Interface] TitleMenu: Full, No Word, Stock) leaves out the word, or the word and the row. The places stay
//   ours and draw nothing then (SH4R_TitleWord() stays 1), so she does not draw her own word in their place.
// - One owner: the logo's five draws and the ash call are the game's or hers (she only draws "EILEEN" behind them). Ours take their place and call the game's
//   functions. Anything else found there: nothing is written, the word stays hers. SH4R_TitleWord() = 1 tells her to leave hers out.
#define TTL_WIDGET ((void *)0x1092920)          // the title's cursor list
#define TTL_CURSOR (*(volatile int *)0x1093AE0) // the row kept over Options and Load
#define TTL_DRAWN (*(volatile int *)0x655198)   // the row drawn as chosen
#define TTL_GREY (*(volatile DWORD *)0x1093A4C) // its color now
#define TTL_ALPHA (*(volatile BYTE *)0x1093A54) // the rows' fade, 0 .. 80h
#define TTL_ROW 3                               // ours, behind Load
#define TTL_ROWS 6
#define TTL_Y(i) (0xDD + (i) * 53 / 2)          // six rows: a little closer than the game's (0xE2 + 28 i), so the copyright line stays free
typedef int(__cdecl *TtlFn0)(void);
typedef int(__cdecl *TtlFn1)(int);
typedef int(__cdecl *TtlFn2)(int, int);
typedef struct { int msg, mode, unk, needsSave; } TtlItem;
typedef struct { DWORD size, version; LONG enabled, want, who, taken, done, status, why, ini, ready, reserved; } TtlPeStatus;  // SH4PE_GetEnabledStatus
static TtlItem g_ttlItem[8];                    // what 0x528A50 reads
static int g_ttlPlayAs, g_ttlWordIni;           // [Interface] TitlePlayAs, TitleWord
static int g_ttlMenuOn, g_ttlRow, g_ttlGrey, g_ttlStep, g_ttlWas;  // the places are ours | our row stands | it is grey | this frame: the menu's step, the row before
static volatile LONG g_ttlWordOn, g_ttlDead;    // 1 = the word is ours | something faulted: off for the session
static TtlFn0 g_ttlDrawTramp;                   // the game's own row draw
static DWORD g_ttlAshNext = 0x52A560;           // what stood at 0x52AAE7, when the word is not ours
static struct { int there; int(__cdecl *on)(void), (__cdecl *locked)(void), (__cdecl *ask)(int, int), (__cdecl *status)(TtlPeStatus *); LONG asked; int want; } g_ttlPe;
static const char kTtlWho[2][8] = { { 'H', 'e', 'n', 'r', 'y' }, { 'E', 'i', 'l', 'e', 'e', 'n' } };  // names, never translated: no strings, so tools\gen_words_keys.py does not take them for words
static BYTE g_ttlTxt[2][24];                    // Henry | Eileen
static struct { int on; float xl, xr, y; DWORD col; } g_ttlArrow;  // this frame's two arrows: drawn behind the title's picture

int __stdcall SH4R_TitleWord(void) { return g_ttlWordOn == 1; }  // winmm.def @207: 1 = SH4 Refined draws the word under the logo; the same from the first title frame on

static int TtlFault(const char *what, DWORD code)
{
    g_ttlGrey = 1, g_ttlArrow.on = 0;           // (the list keeps our row, grey and empty, until the title makes a new one: the game's rows stay where they are)
    if (g_ttlWordOn) InterlockedExchange(&g_ttlWordOn, -1);
    if (!InterlockedExchange(&g_ttlDead, 1)) LogAnomaly("title", "%s faulted (code %08lX): the row Play As and the word are off for this session", what, code);
    return EXCEPTION_EXECUTE_HANDLER;
}
// ---------------------------------------------------------------- who plays
static void TtlPeLook(void)
{
    const HMODULE ds = GetModuleHandleA("dsound.dll");
    if (!ds || !GetProcAddress(ds, "SH4PE_Patches")) return;
    g_ttlPe.there = 1;
    g_ttlPe.on = (int(__cdecl *)(void))(void *)GetProcAddress(ds, "SH4PE_Enabled");
    g_ttlPe.locked = (int(__cdecl *)(void))(void *)GetProcAddress(ds, "SH4PE_SwitchLocked");
    g_ttlPe.ask = (int(__cdecl *)(int, int))(void *)GetProcAddress(ds, "SH4PE_RequestEnabled");
    g_ttlPe.status = g_ttlPe.ask ? (int(__cdecl *)(TtlPeStatus *))(void *)GetProcAddress(ds, "SH4PE_GetEnabledStatus") : NULL;
}
static int TtlWho(int *row)                     // 0 Henry, 1 Eileen (as chosen). row: 0 nothing to choose, 1 usable, 2 grey
{
    TtlPeStatus s;
    int know, locked;
    *row = 0;
    if (!g_ttlPe.there || g_ttlDead) return 0;
    memset(&s, 0, sizeof s), s.size = sizeof s;
    know = g_ttlPe.status && g_ttlPe.status(&s) == 1;
    locked = g_ttlPe.locked && g_ttlPe.locked() == 1;  // the last fight's lock can still hold at the title: a request would be refused for good
    if (know && s.status == -1) return *row = 2, s.enabled != 0;  // she cannot: who is played stays
    if (PrwOn() && PrwFind(PRW_PLAYAS)) {
        const float v = PrwGet(PRW_PLAYAS);
        if (v == 0.0f || v == 1.0f) return *row = locked || PrwWhy(PRW_PLAYAS) ? 2 : 1, v == 1.0f;
    }
    if (know) return *row = locked ? 2 : 1, (g_ttlPe.asked && s.taken < g_ttlPe.asked ? g_ttlPe.want : s.want) != 0;
    return g_ttlPe.on ? g_ttlPe.on() != 0 : 1;  // one without a switch, or with one that cannot be asked: no row
}
static void TtlChange(int who)
{
    int ok = 0, n;
    const int want = !who;
    if (PrwOn() && PrwFind(PRW_PLAYAS)) ok = PrwSet(PRW_PLAYAS, (float)want, 1) != 0;
    else if (g_ttlPe.ask && (n = g_ttlPe.ask(want, 1)) > 0) g_ttlPe.asked = n, g_ttlPe.want = want, ok = 1;
    ((TtlFn1)0x56CC40)(ok ? 0x9C40 : 0x9C42);
    if (ok) *(volatile int *)0x1093A44 = 0;     // the row's pulse from its start, as after a move
    Log("title: Play As %s%s", want ? "Eileen" : "Henry", ok ? "" : ": Playable Eileen refused it");
}
// ---------------------------------------------------------------- v3.112.0 TITLE: Options > Interface > Title Menu ([Interface] TitleMenu)
enum { TTM_FULL, TTM_NOWORD, TTM_STOCK, TTM_N };
#define TTM_WORD 1                              // what can be left out: our word | the line with the name
#define TTM_NAME 2
static const char *const kTtmName[TTM_N] = { "Full", "No Word", "Stock" };  // the ini's words
static volatile LONG g_ttm, g_ttmSnap;          // what the ini says | as the Options opened
static int g_ttmRead, g_ttmIdsMade;
static DWORD g_ttmIds[TTM_N], g_ttmLine[TTM_N], g_ttmWordD, g_ttmNameD, g_ttmNoNameD, g_ttmGrey;

static int TtmGet(void)
{
    char s[64];
    int i;
    if (g_ttmRead) return g_ttm;
    g_ttmRead = 1;
    IniStr("Interface", "TitleMenu", s, sizeof s);
    for (i = 0; i < TTM_N && _stricmp(s, kTtmName[i]); ++i) {}
    if (i == TTM_N) Log("title: [Interface] TitleMenu=\"%s\" is not Full, No Word or Stock: Full (the default)", s), i = TTM_FULL;
    InterlockedExchange(&g_ttm, i);
    return i;
}
static int TtmCan(void)                         // what is there to leave out (TTM_WORD, TTM_NAME): asked anew each time, as the title does
{
    int row = 0;
    __try {
        if (g_ttlMenuOn) TtlWho(&row);          // (no row: a fault, or one of hers without a switch)
    } __except (TtlFault("who plays", GetExceptionCode())) {
        row = 0;
    }
    return (g_ttlWordOn == 1 ? TTM_WORD : 0) | (row ? TTM_NAME : 0);
}
static int TtmShown(int v, int can)             // the offered value that does the same: all three are offered only with both parts
{
    if (!can) return TTM_STOCK;
    return v != TTM_NOWORD || can == (TTM_WORD | TTM_NAME) ? v : can == TTM_WORD ? TTM_STOCK : TTM_FULL;
}
static void TtmSet(int v, const char *from)
{
    const int was = TtmGet();
    if (v < 0 || v >= TTM_N || v == was) return;
    InterlockedExchange(&g_ttm, v);
    if (!g_iniFallback && !WritePrivateProfileStringA("Interface", "TitleMenu", kTtmName[v], g_iniPath)) {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 5)) Log("title: Title Menu %s (%s) applies now but could not be saved in SH4Refined.ini (error %lu)", kTtmName[v], from, GetLastError());
    } else {
        Log("title: Title Menu %s (was %s; %s)", kTtmName[v], kTtmName[was], from);
    }
}
static void TtmIdsMake(void)
{
    if (g_ttmIdsMade) return;
    g_ttmIds[TTM_FULL] = (DWORD)Ol4Add(OLW_INTERFACE_TITLE_MENU_V_FULL);
    g_ttmIds[TTM_NOWORD] = (DWORD)Ol4Add(OLW_INTERFACE_TITLE_MENU_V_NO_WORD);
    g_ttmIds[TTM_STOCK] = (DWORD)Ol4Add(OLW_INTERFACE_TITLE_MENU_V_STOCK);
    g_ttmLine[TTM_FULL] = (DWORD)Ol4Add(OLW_INTERFACE_TITLE_MENU_VD_FULL);
    g_ttmLine[TTM_NOWORD] = (DWORD)Ol4Add(OLW_INTERFACE_TITLE_MENU_VD_NO_WORD);
    g_ttmLine[TTM_STOCK] = (DWORD)Ol4Add(OLW_INTERFACE_TITLE_MENU_VD_STOCK);
    g_ttmWordD = (DWORD)Ol4Add(OLW_TITLEMENU_WORD_D);
    g_ttmNameD = (DWORD)Ol4Add(OLW_TITLEMENU_NAME_D);
    g_ttmNoNameD = (DWORD)Ol4Add(OLW_TITLEMENU_NO_NAME_D);
    g_ttmGrey = (DWORD)Ol4Add(OLW_TITLEMENU_GREY);
    g_ttmIdsMade = 1;
}
static int __cdecl TtmRowIn(BYTE *cfg, int count)
{
    const int can = TtmCan(), now = TtmShown(TtmGet(), can);
    int v;
    (void)cfg;
    (void)count;
    if (!can) return GreyRowBuzz();
    if (can == (TTM_WORD | TTM_NAME)) v = StepValue(now, TTM_N);
    else if ((v = StepValue(now == TTM_STOCK, 2)) > 0) v = TTM_STOCK;
    if (v < 0) return 0;
    if (g_snapOn && v == TtmShown(g_ttmSnap, can)) v = g_ttmSnap;  // back at what it was: the file's own word again (a No Word that stands for Stock here)
    TtmSet(v, "Options");
    return 0;
}
static int __cdecl TtmRowGet(void) { return TtmShown(TtmGet(), TtmCan()); }
static int __cdecl TtmRowDesc(void)
{
    const int can = TtmCan(), v = TtmShown(TtmGet(), can);
    TtmIdsMake();
    if (!can) return (int)g_ttmGrey;
    if (can == TTM_WORD && v == TTM_FULL) return (int)g_ttmWordD;
    if (can == TTM_NAME) return (int)(v == TTM_FULL ? g_ttmNameD : g_ttmNoNameD);  // (a word under the logo is hers then: not a word about it)
    return (int)g_ttmLine[v];
}
static void TtmFillRow(DWORD *r, int label)     // layout.inc OlSrcNew
{
    TtmIdsMake();
    FillRow(r, TtmRowIn, TtmRowGet, g_ttmIds, TTM_N, label, TtmRowDesc);
}
static int TtmLkGrey(int page, int row)         // look.inc LkRowGrey: nothing to leave out
{
    if ((unsigned)page >= LP_MAX || !g_lpTable[page] || (unsigned)row >= (unsigned)g_lpCount[page]) return 0;
    return g_lpTable[page][7 * row] == (DWORD)(ULONG_PTR)TtmRowIn && !TtmCan();
}
static void TtmSnapshot(void) { InterlockedExchange(&g_ttmSnap, TtmGet()); }  // ResetPages
static int TtmChanged(void) { return g_snapOn && TtmGet() != g_ttmSnap; }     // PadChanged, layout.inc OlSrcChanged
static void TtmDiscard(void) { if (TtmChanged()) TtmSet(g_ttmSnap, "Options: No at the exit"); }
// ---------------------------------------------------------------- the menu
static int TtlStepNow(void)
{
    int s;
    ((TtlFn0)0x555C20)(), s = ((TtlFn0)0x555C40)(), ((TtlFn0)0x555C30)();
    return s;
}
static int TtlCur(void) { return (short)((int(__cdecl *)(void *))0x552470)(TTL_WIDGET); }
static void TtlSetCur(int i) { ((void(__cdecl *)(void *, int))0x552490)(TTL_WIDGET, i); }
static void TtlTable(int row)                   // the game's rows, ours in between
{
    const TtlItem *const s = (const TtlItem *)0x655138;
    int i, n = 0;
    memset(g_ttlItem, 0, sizeof g_ttlItem);
    for (i = 0; i < 5; ++i) {
        if (row && i == TTL_ROW) g_ttlItem[n++].msg = 1;  // (never drawn by its number; no mode: it leads nowhere)
        g_ttlItem[n++] = s[i];
    }
}
static void TtlRects(void)                      // the mouse areas: at our heights; none for the grey row
{
    BYTE *node = *(BYTE **)0x1092928;
    int i;
    if (*(const WORD *)0x1092932 != TTL_ROWS) return;
    for (i = 0; i < TTL_ROWS && node; ++i, node = *(BYTE **)(node + 8)) {
        int *const r = *(int **)node;
        r[1] = TTL_Y(i), r[3] = i == TTL_ROW && g_ttlGrey ? -16 : 16;
    }
}
static int TtlBefore(void)                      // 1 = this frame's input was ours
{
    int row, who;
    g_ttlStep = TtlStepNow();
    if (!g_ttlStep) {                           // the list is about to be made
        TtlWho(&row);
        row = g_ttlPlayAs && row && TtmGet() != TTM_STOCK;
        if (row && !g_ttlRow && TTL_CURSOR >= TTL_ROW) ++TTL_CURSOR;
        if (!row && g_ttlRow && TTL_CURSOR >= TTL_ROW) --TTL_CURSOR;
        TtlTable(g_ttlRow = row);
        return 0;
    }
    if (g_ttlStep != 1 || !g_ttlRow || !((TtlFn0)0x528A10)()) return 0;
    who = TtlWho(&row), g_ttlGrey = row != 1;
    TtlRects();
    g_ttlWas = TtlCur();
    if (g_ttlWas != TTL_ROW) return 0;
    if (g_ttlGrey) TtlSetCur(TTL_ROW - 1);
    else if (((TtlFn0)0x405490)() || ((TtlFn2)0x4F84A0)(0, 0x11)) TtlChange(who);
    else return 0;
    ((TtlFn0)0x405890)(), ((TtlFn0)0x528990)(); // the mouse pointer and the pulse, as in every frame of the menu
    TTL_DRAWN = TTL_CURSOR = TtlCur();
    return 1;
}
static int TtlAfter(int r)                      // the row the game's function chose (-1 none), counted back to the game's five
{
    int cur, dir, row;
    if (!g_ttlRow || g_ttlStep != 1) return r;
    if (r > TTL_ROW) return r - 1;
    if (r == TTL_ROW) return *(volatile BYTE *)0x1093A57 = 0, -1;  // (TtlBefore takes every press on our row: only after a fault)
    if (r != -1 || !((TtlFn0)0x528A10)() || TtlStepNow() != 1) return r;
    cur = TtlCur();
    if (cur != TTL_ROW) return r;
    if (g_ttlGrey) {                            // passed over, the way the cursor was going
        TtlSetCur(g_ttlWas < TTL_ROW ? TTL_ROW + 1 : TTL_ROW - 1);
    } else if (g_ttlWas == TTL_ROW) {
        dir = ((TtlFn1)0x5542C0)(0);            // the directions new in this frame: 1 up, 2 down, 4 left, 8 right (so a held one does not flicker)
        if ((dir & 12) && !(dir & 3)) TtlChange(TtlWho(&row));
    }
    return r;
}
static int __cdecl TtlInput(void)               // 0x52A959: was `call 0x528A50`
{
    int r;
    __try {
        if (TtlBefore()) return -1;
    } __except (TtlFault("the row Play As", GetExceptionCode())) {
    }
    r = ((TtlFn0)0x528A50)();
    __try {
        return TtlAfter(r);
    } __except (TtlFault("the row Play As", GetExceptionCode())) {
    }
    return r;
}
static void TtlText(int bank, int id, int x, int y, int align, DWORD col)  // as the game draws a row: its shadow, then the text
{
    ((TtlFn1)0x556A50)(8);
    ((EmText)0x50B5B0)(bank, id, x + 2, y + 2, align, 0);
    ((TtlFn1)0x556A90)((int)col);
    ((EmText)0x50B5B0)(bank, id, x, y, align, 0);
}
static void TtlOwnRow(int y, DWORD col, int arrows)
{
    int row;
    const int who = TtlWho(&row);
    const BYTE *const val = g_ttlTxt[who];      // a name, in every language the same  // v3.109.0: the name alone, no "Play As:"
    const float wv = LabelW(val), x = 256.0f - wv * 0.5f;
    TtlText(-1, EM_RAW(val), (int)(x + 0.5f), y, 0, col);
    if (arrows) g_ttlArrow.on = 1, g_ttlArrow.xl = x - 11.0f, g_ttlArrow.xr = x + wv + 11.0f, g_ttlArrow.y = y + 18.0f, g_ttlArrow.col = (DWORD)TTL_ALPHA << 24 | (col & 0xFFFFFF);
}
static void TtlRowsDraw(void)
{
    const int save = ((TtlFn0)0x56F530)() != 0;
    int i;
    ((TtlFn1)0x556AE0)(TTL_ALPHA);
    for (i = 0; i < TTL_ROWS; ++i) {
        const int sel = i == TTL_DRAWN, dead = i == TTL_ROW ? g_ttlGrey : g_ttlItem[i].needsSave && !save;
        const DWORD half = TTL_GREY >> 1 & 0x7F, col = dead ? sel ? half * 0x10101 : 0x101010 : sel ? TTL_GREY : 0x404040;
        if (i == TTL_ROW && g_ttlDead) continue;
        if (i == TTL_ROW) TtlOwnRow(TTL_Y(i), col, sel && !dead);
        else TtlText(0, g_ttlItem[i].msg, 0x100, TTL_Y(i), 1, col);
        ((TtlFn1)0x556A50)(0);
    }
    ((TtlFn1)0x556AE0)(0x80);
}
static void __cdecl TtlDraw(void)               // 0x527B10 (jmp here): the rows of the title
{
    if (g_ttlRow) {
        __try {
            TtlRowsDraw();
            return;
        } __except (TtlFault("the title's rows", GetExceptionCode())) {
        }
    }
    g_ttlDrawTramp();
}
static void TtlTri(float cx, float cy, int left, DWORD col)  // 3.4 x 7 of the 512 x 448 canvas, a triangle sprite of the game
{
    __declspec(align(16)) static BYTE s[0x100];
    const float d = left ? -1.7f : 1.7f;
    static int s_made;
    if (!s_made) {
        s_made = 1;
        ((void(__cdecl *)(void *, int))0x5644B0)(s, 1);
        ((void(__cdecl *)(void *, int, int, int))0x564750)(s, 1, 0x40, 0);
        ((void(__cdecl *)(void *, int, int, int))0x564710)(s, 1, 0x44, 0x80);
    }
    ((void(__cdecl *)(void *, DWORD, DWORD, DWORD))0x5649B0)(s, col, col, col);
    ((void(__cdecl *)(void *, float, float, float, float, float, float))0x5648C0)(s, cx + d, cy, cx - d, cy - 3.5f, cx - d, cy + 3.5f);
    ((void(__cdecl *)(void *, int))0x565840)(s, 1);
}
// ---------------------------------------------------------------- the word: pieces of the logo's texture (512 x 512; line 1 from v 95, line 2 from v 148)
typedef struct { short u0, v0, u1, v1; float x, y, kx, ky; } TtlPc;  // texels | its place in the letter, its own stretch
typedef struct { char c, n; TtlPc p[3]; float l, r; } TtlLetter;     // l .. r: its ink
static const TtlLetter kTtl[] = {
    { 'R', 3, { { 225, 148, 272, 174, 0, 0, 1, 1 }, { 225, 174, 276, 185, 0, 26, 1, 1 }, { 225, 185, 283, 198, 0, 37, 1, 1 } }, 0, 52.5f },  // (its leg reaches under the next letter)
    { 'E', 1, { { 124, 95, 167, 146, 0, 0, 1, 1 } }, 0, 43 }, { 'E', 1, { { 161, 148, 205, 199, 0, 0, 1, 1 } }, 0, 44 },
    { 'F', 3, { { 124, 95, 153, 129, 0, 0, 1, 1 }, { 153, 95, 166, 123, 29, 0, 1, 1 }, { 56, 129, 82, 146, 0, 34, 1, 1 } }, 0, 42 },
    { 'I', 1, { { 56, 95, 82, 146, 0, 0, 1, 1 } }, 1, 26 }, { 'I', 1, { { 344, 95, 370, 146, 0, 0, 1, 1 } }, 1, 25 },
    { 'L', 1, { { 82, 95, 119, 146, 0, 0, 1, 1 } }, 0, 35 }, { 'L', 1, { { 373, 95, 412, 146, 0, 0, 1, 1 } }, 0, 37 },
    { 'N', 1, { { 171, 95, 221, 146, 0, 0, 1, 1 } }, 0, 50 },
    { 'D', 3, { { 56, 95, 79, 146, 0, 0, 1, 1 }, { 363, 150, 365, 197, 11, 2, 4.5f, 0.96f }, { 365, 150, 392, 197, 20, 2, 1, 0.96f } }, 1, 47 },
};
#define TTL_K 0.6f                              // of the logo's size, as her word has been
#define TTL_TOP 195.0f                          // y 182 of the 448 canvas in the logo's 640 x 480
#define TTL_PCS 32
typedef struct { float u0, v0, u1, v1, tx, ty, kx, ky, dv; DWORD tint; } TtlGlyph;  // dv: how far its line lies under line 1
static TtlGlyph g_ttl[TTL_PCS];
static int g_ttlN, g_ttlLaid = -1, g_ttlStale = 1, g_ttlOwnLogo;
typedef struct { float p[8]; DWORD c[2]; } TtlTile;
#define TTL_TILES 8192
static TtlTile g_ttlTile[TTL_TILES];
static int g_ttlTiles;

static void TtlLayout(int eileen)
{
    static const struct { const char *s; DWORD tint; } kWord[2] = { { "REFINED", 0x6D6D6D }, { "EILEEN", 0x802458 } };  // 00BBGGRR, 80h = the logo's own
    float x = 0, w = 0;
    int pass, i, j, k, m;
    if (g_ttlLaid == eileen) return;
    g_ttlLaid = eileen;
    for (pass = 0; pass < 2; ++pass) {          // the width first, then the places
        x = pass ? 320.0f - w * TTL_K * 0.5f : 0.0f, g_ttlN = 0;
        for (i = 0; i <= eileen; ++i) {
            int used[128] = { 0 };
            if (i) x += 36.0f * (pass ? TTL_K : 1.0f);  // between the two words
            for (j = 0; kWord[i].s[j]; ++j) {
                const char c = kWord[i].s[j];
                const TtlLetter *l = NULL;
                const float f = pass ? TTL_K : 1.0f;
                for (k = m = 0; k < (int)(sizeof kTtl / sizeof kTtl[0]); ++k) m += kTtl[k].c == c;
                m = used[c]++ % m;              // a letter that comes twice: the logo's two in turn
                for (k = 0; kTtl[k].c != c || m--; ++k) {}
                l = &kTtl[k];
                for (k = 0; k < l->n; ++k) {
                    const TtlPc *const p = &l->p[k];
                    TtlGlyph *const g = &g_ttl[g_ttlN++];
                    g->u0 = p->u0, g->v0 = p->v0, g->u1 = p->u1, g->v1 = p->v1;
                    g->tx = x + (p->x - l->l) * TTL_K, g->ty = TTL_TOP + p->y * TTL_K;
                    g->kx = p->kx * TTL_K, g->ky = p->ky * TTL_K, g->dv = p->v0 < 148 ? 0.0f : 54.0f, g->tint = kWord[i].tint;
                }
                x += (l->r - l->l + 1.2f) * f;
            }
        }
        w = x;
    }
}
static int TtlLogoOwn(void)                     // the player put a picture of their own in the logo's place: no letters of ours in it
{
    BYTE *const rec = ((BYTE *(__cdecl *)(unsigned, int))0x5645B0)(0xF000F1E4, 1);  // as TitleLogoFlush 0x529270 asks for it
    return rec && CuOwnTex(((void *(__cdecl *)(void *))0x42AAC0)(rec));
}
static int TtlWordNow(void)                     // the pieces to draw, for who is chosen at this moment
{
    int row;
    if (g_ttlWordOn != 1 || TtmGet() != TTM_FULL) return 0;
    if (g_ttlStale) {
        const int own = TtlLogoOwn();
        if (own && !g_ttlOwnLogo) Log("title: the logo is a picture of your own: no word under it");
        g_ttlStale = 0, g_ttlOwnLogo = own, TtlLayout(TtlWho(&row));
    }
    return g_ttlOwnLogo ? 0 : g_ttlN;
}
static DWORD TtlTint(DWORD c, DWORD tint)       // AABBGGRR, 80h = full; the alpha stays
{
    DWORD out = c & 0xFF000000;
    int s;
    for (s = 0; s < 24; s += 8) out |= ((c >> s & 0xFF) * (tint >> s & 0xFF) / 0x80 & 0xFF) << s;
    return out;
}
static int TtlCut(const TtlGlyph *g, float u0, float v0, float u1, float v1, float *c)  // the part of a drawn piece of the logo that belongs to g
{
    c[0] = g->u0 > u0 ? g->u0 : u0, c[1] = g->v0 > v0 ? g->v0 : v0, c[2] = g->u1 < u1 ? g->u1 : u1, c[3] = g->v1 < v1 ? g->v1 : v1;
    return c[2] > c[0] && c[3] > c[1];
}
// a point of the logo as it is drawn now -> the same point of the word: (ru, rv) = where the piece's corner u 0, v 0 of the texture rests
static float TtlX(const TtlGlyph *g, float ru, float x) { return g->tx + g->kx * (x - ru - g->u0); }
static float TtlYy(const TtlGlyph *g, float rv, float y) { return g->ty + g->ky * (y - rv - g->v0); }
static void TtlSprites(const BYTE *o)           // the logo's sprite, or its zoom ghost, was drawn: (u + 64, v - 19.43) at rest
{
    __declspec(align(16)) static BYTE s[0x100];
    const float x = *(const float *)(o + 0x30), y = *(const float *)(o + 0x34), w = *(const float *)(o + 0x38), h = *(const float *)(o + 0x3C);
    const float sx = *(const float *)(o + 0x64), sy = *(const float *)(o + 0x68);
    const int *const uv = (const int *)(o + 0x40), px = *(const int *)(o + 0x6C), py = *(const int *)(o + 0x70);
    const DWORD *const col = (const DWORD *)(o + 0x50);
    const int n = TtlWordNow();
    int i;
    if (uv[2] <= uv[0] || uv[3] <= uv[1] || !(w > 0) || !(h > 0)) return;
    for (i = 0; i < n; ++i) {
        const TtlGlyph *const g = &g_ttl[i];
        const float fx = w / (uv[2] - uv[0]), fy = h / (uv[3] - uv[1]);
        float c[4], q[4];
        if (!TtlCut(g, (float)uv[0], (float)uv[1], (float)uv[2], (float)uv[3], c)) continue;
        q[0] = TtlX(g, 64.0f, x + ((c[0] - uv[0]) * fx - px) * sx), q[1] = TtlYy(g, -19.428f - g->dv, y + ((c[1] - g->dv - uv[1]) * fy - py) * sy);
        q[2] = TtlX(g, 64.0f, x + ((c[2] - uv[0]) * fx - px) * sx), q[3] = TtlYy(g, -19.428f - g->dv, y + ((c[3] - g->dv - uv[1]) * fy - py) * sy);
        memcpy(s, o, 0x78);
        ((void(__cdecl *)(void *, int, int, int, int))0x564830)(s, (int)c[0], (int)c[1], (int)c[2], (int)c[3]);
        ((void(__cdecl *)(void *, int, int))0x564970)(s, 0, 0);
        ((void(__cdecl *)(void *, float))0x564860)(s, 1.0f), ((void(__cdecl *)(void *, float))0x564870)(s, 1.0f);
        ((void(__cdecl *)(void *, float, float, float, float))0x564900)(s, q[0], q[1], q[2] - q[0], q[3] - q[1]);
        ((void(__cdecl *)(void *, DWORD, DWORD, DWORD, DWORD))0x5649D0)(s, TtlTint(col[0], g->tint), TtlTint(col[1], g->tint), TtlTint(col[2], g->tint), TtlTint(col[3], g->tint));
        ((void(__cdecl *)(void *, int))0x565840)(s, 2);
    }
}
static void __cdecl TtlSprite(void *obj, int type)  // 0x52924C, 0x5295D3, 0x52962F: was `call 0x565840`
{
    ((void(__cdecl *)(void *, int))0x565840)(obj, type);
    if (type != 2 || (obj != (void *)0x1092950 && obj != (void *)0x1093A60)) return;
    __try {
        TtlSprites((const BYTE *)obj);
    } __except (TtlFault("the word on the logo", GetExceptionCode())) {
    }
}
static void __cdecl TtlAshTile(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, DWORD c0, DWORD c1)  // 0x52A628: was `call 0x563D20`
{
    int i;
    ((void(__cdecl *)(float, float, float, float, float, float, float, float, DWORD, DWORD))0x563D20)(x0, y0, x1, y1, u0, v0, u1, v1, c0, c1);
    if (g_ttlWordOn != 1 || !(u1 > u0) || !(v1 > v0)) return;
    __try {                                     // kept for TtlAsh: the game's batch holds 10000 corners, its own tiles take up to 6144
        const int n = TtlWordNow();
        const float fx = (x1 - x0) / (u1 - u0), fy = (y1 - y0) / (v1 - v0);
        for (i = 0; i < n && g_ttlTiles < TTL_TILES; ++i) {
            const TtlGlyph *const g = &g_ttl[i];
            TtlTile *const t = &g_ttlTile[g_ttlTiles];
            float c[4];
            if (!TtlCut(g, u0, v0, u1, v1, c)) continue;
            t->p[0] = TtlX(g, 64.0f, x0 + (c[0] - u0) * fx), t->p[1] = TtlYy(g, -20.0f, y0 + (c[1] - v0) * fy);
            t->p[2] = TtlX(g, 64.0f, x0 + (c[2] - u0) * fx), t->p[3] = TtlYy(g, -20.0f, y0 + (c[3] - v0) * fy);
            memcpy(&t->p[4], c, sizeof c);
            t->c[0] = TtlTint(c0, g->tint), t->c[1] = TtlTint(c1, g->tint), ++g_ttlTiles;
        }
    } __except (TtlFault("the word's ash", GetExceptionCode())) {
    }
}
static void __cdecl TtlQuad(BYTE *a, BYTE *b, BYTE *c, BYTE *d)  // 0x529378: was `call 0x563F70`: a flicker quad (x, y, z, rhw, color, u, v; u + 60, v - 20 at rest)
{
    BYTE *const in[4] = { a, b, c, d };
    ((void(__cdecl *)(void *, void *, void *, void *))0x563F70)(a, b, c, d);
    if (g_ttlWordOn != 1) return;
    __try {
        __declspec(align(16)) static BYTE out[4][0x20];
        const int n = TtlWordNow();
        float u0 = 1e9f, u1 = -1e9f, v0 = 1e9f, v1 = -1e9f, P[2][2][2];
        int i, j, at[4][2];
        for (i = 0; i < 4; ++i) {
            const float u = *(float *)(in[i] + 0x14), v = *(float *)(in[i] + 0x18);
            if (u < u0) u0 = u;
            if (u > u1) u1 = u;
            if (v < v0) v0 = v;
            if (v > v1) v1 = v;
        }
        if (!(u1 > u0) || !(v1 > v0)) return;
        for (i = 0; i < 4; ++i) {
            at[i][0] = *(float *)(in[i] + 0x14) > (u0 + u1) * 0.5f, at[i][1] = *(float *)(in[i] + 0x18) > (v0 + v1) * 0.5f;
            memcpy(P[at[i][0]][at[i][1]], in[i], 8);
        }
        for (j = 0; j < n; ++j) {
            const TtlGlyph *const g = &g_ttl[j];
            float k[4];
            if (!TtlCut(g, u0, v0, u1, v1, k)) continue;
            for (i = 0; i < 4; ++i) {
                const float s = (k[at[i][0] ? 2 : 0] - u0) / (u1 - u0), t = (k[at[i][1] ? 3 : 1] - g->dv - v0) / (v1 - v0);
                float q[2];
                int m;
                for (m = 0; m < 2; ++m) q[m] = (1 - s) * (1 - t) * P[0][0][m] + s * (1 - t) * P[1][0][m] + (1 - s) * t * P[0][1][m] + s * t * P[1][1][m];
                memcpy(out[i], in[i], 0x1C);
                *(float *)out[i] = TtlX(g, 60.0f, q[0]), *(float *)(out[i] + 4) = TtlYy(g, -20.0f - g->dv, q[1]);
                *(DWORD *)(out[i] + 0x10) = TtlTint(*(DWORD *)(in[i] + 0x10), g->tint);
                *(float *)(out[i] + 0x14) = k[at[i][0] ? 2 : 0], *(float *)(out[i] + 0x18) = k[at[i][1] ? 3 : 1];
            }
            ((void(__cdecl *)(void *, void *, void *, void *))0x563F70)(out[0], out[1], out[2], out[3]);
        }
    } __except (TtlFault("the word's flicker", GetExceptionCode())) {
    }
}
static void __cdecl TtlAsh(void)                // 0x52AAE7: was `call 0x52A560`: the last thing the title draws
{
    int i;
    g_ttlTiles = 0;
    ((TtlFn0)(ULONG_PTR)g_ttlAshNext)();
    __try {
        for (i = 0; g_ttlWordOn == 1 && i < g_ttlTiles; ++i) {
            const TtlTile *const t = &g_ttlTile[i];
            if (i % 1500 == 0) ((TtlFn0)0x563BA0)();  // a batch of its own, 9000 corners at most
            ((void(__cdecl *)(float, float, float, float, float, float, float, float, DWORD, DWORD))0x563D20)(t->p[0], t->p[1], t->p[2], t->p[3], t->p[4], t->p[5], t->p[6], t->p[7], t->c[0], t->c[1]);
            if (i % 1500 == 1499 || i == g_ttlTiles - 1) ((TtlFn0)0x529270)();  // the logo's texture and blend
        }
        if (g_ttlArrow.on && g_ttlRow) {
            const DWORD a = g_ttlArrow.col & 0xFF000000;
            for (i = 0; i < 4; ++i) TtlTri((i & 1 ? g_ttlArrow.xr : g_ttlArrow.xl) + (i < 2 ? 1.5f : 0), g_ttlArrow.y + (i < 2 ? 1.5f : 0), !(i & 1), i < 2 ? a : g_ttlArrow.col);
        }
    } __except (TtlFault("the title's last draw", GetExceptionCode())) {
    }
    g_ttlArrow.on = 0, g_ttlStale = 1;
}
// ---------------------------------------------------------------- the places
static DWORD TtlCallee(DWORD va) { return *(const BYTE *)(ULONG_PTR)va == 0xE8 ? va + 5 + *(const DWORD *)(ULONG_PTR)(va + 1) : 0; }
static int TtlHers(DWORD va)                    // a call into Playable Eileen's dll, listed by her
{
    const HMODULE ds = GetModuleHandleA("dsound.dll");
    const CamPeList *const L = ds ? (const CamPeList *)GetProcAddress(ds, "SH4PE_Patches") : NULL;
    const DWORD to = TtlCallee(va);
    DWORD lo = 0, hi = 0, i;
    if (!L || L->magic != 0x45504853) return 0;
    CamModRange(ds, &lo, &hi);
    if (to < lo || to >= hi) return 0;
    for (i = 0; i < L->count && i < 512; ++i) if (L->item[i].va <= va && va + 5 <= L->item[i].va + L->item[i].len) return 1;
    return 0;
}
static int TtlWordInstall(int *hers)
{
    static const struct { DWORD va, to; } kAt[6] = { { 0x52924C, 0x565840 }, { 0x5295D3, 0x565840 }, { 0x52962F, 0x565840 }, { 0x529378, 0x563F70 }, { 0x52A628, 0x563D20 }, { 0x52AAE7, 0x52A560 } };
    const void *const fn[6] = { TtlSprite, TtlSprite, TtlSprite, TtlQuad, TtlAshTile, TtlAsh };
    BYTE was[6][5];
    int i;
    for (i = *hers = 0; i < 6; ++i) {
        const int h = TtlCallee(kAt[i].va) != kAt[i].to && TtlHers(kAt[i].va);
        if (!h && TtlCallee(kAt[i].va) != kAt[i].to) return Log("title: %08lX is another mod's: the word under the logo is not ours", kAt[i].va), 0;
        *hers += h, memcpy(was[i], (const void *)(ULONG_PTR)kAt[i].va, 5);
    }
    for (i = 0; i < 6; ++i)
        if (!PokeBranch(kAt[i].va, 0xE8, fn[i], 5)) {
            while (i-- > 0) Poke(kAt[i].va, was[i], 5);
            return Log("title: a place could not be written: the word under the logo is not ours"), 0;
        }
    return 1;
}
static int TtlMenuInstall(void)
{
    static const Site kTtlSites[] = {
        { 0x528A50, { 0 }, 0x727, "1b9add4b8089edbf770f8143482b09f7" },  // the title's input, whole
        { 0x527B10, { 0 }, 0x16C, "cb4f470002c9d66faf2f5bb55805c6b0" },  // the rows' draw, whole
        { 0x655138, { 0 }, 0x60, "3fd9f650410ba4a4520444ef95cdd4a4" },   // the five rows
        { 0x52A959, { 0xE8, 0xF2, 0xE0, 0xFF, 0xFF, 0x83, 0xF8, 0xFF }, 8 },
    };
    static const struct { DWORD va; int at; } kPtr[4] = { { 0x5290A3, 0 }, { 0x5290AF, 0 }, { 0x528F95, 4 }, { 0x528F9C, 12 } };
    static const DWORD kOld = 0x655138;
    int i;
    for (i = 0; i < (int)(sizeof kTtlSites / sizeof kTtlSites[0]); ++i)
        if (!SiteOk(&kTtlSites[i])) return Log("title: %08lX is not the game's own: no row Play As", kTtlSites[i].va), 0;
    TtlTable(0);                                // the game's five, until the list is made anew with a row to show
    for (i = 0; i < 4; ++i) {
        const DWORD to = (DWORD)(ULONG_PTR)g_ttlItem + kPtr[i].at;
        if (!Poke(kPtr[i].va, &to, 4)) break;
    }
    if (i == 4 && (g_ttlDrawTramp = (TtlFn0)InlineHook(0x527B10, 8, TtlDraw)) != NULL && PokeBranch(0x52A959, 0xE8, TtlInput, 5)) return 1;
    // (what stays: a table with the game's five rows, and a draw that goes on to the game's)
    while (i-- > 0) {
        const DWORD to = kOld + kPtr[i].at;
        Poke(kPtr[i].va, &to, 4);
    }
    return Log("title: a place could not be written: no row Play As"), 0;
}
static void TtlInstall(void)
{
    int hers = 0;
    g_ttlPlayAs = GetPrivateProfileIntA("Interface", "TitlePlayAs", 1, g_iniPath) != 0;
    g_ttlWordIni = GetPrivateProfileIntA("Interface", "TitleWord", 1, g_iniPath) != 0;
    TtlPeLook();
    Encode(g_ttlTxt[0], sizeof g_ttlTxt[0], kTtlWho[0]), Encode(g_ttlTxt[1], sizeof g_ttlTxt[1], kTtlWho[1]);
    if (g_ttlWordIni) InterlockedExchange(&g_ttlWordOn, TtlWordInstall(&hers));
    if (g_ttlPlayAs && g_ttlPe.there) {
        g_ttlMenuOn = TtlMenuInstall();
        if (g_ttlMenuOn && g_ttlWordOn != 1 && (TtlCallee(0x52AAE7) == 0x52A560 || TtlHers(0x52AAE7)))  // the arrows: behind what stands there
            g_ttlAshNext = TtlCallee(0x52AAE7), PokeBranch(0x52AAE7, 0xE8, TtlAsh, 5);
    }
    Log("title: the word under the logo %s%s ([Interface] TitleWord=%d); the row Play As %s ([Interface] TitlePlayAs=%d); Title Menu %s", g_ttlWordOn == 1 ? "is SH4 Refined's" : "is left alone",
        hers ? ", in place of Playable Eileen's" : "", g_ttlWordIni, g_ttlMenuOn ? "is in" : g_ttlPe.there ? "is not in" : "is not needed without Playable Eileen", g_ttlPlayAs, kTtmName[TtmGet()]);
}
static void TtlFrameEnd(void)                   // FrameEndC: the first one comes before the title, and after every dll's start
{
    static int s_done;
    if (s_done) return;
    s_done = 1;
    if (g_exe == (HMODULE)0x400000) TtlInstall();
}
