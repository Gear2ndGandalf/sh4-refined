// title_host_test.c: v3.103.0 TITLE: src\title.inc as it is built into the mod, run by the game's OWN title: the stock exe's sections lie at 0x400000 (read
// from the disk; the game is not started) and its frame function 0x52A760 with its menu 0x528A50, its logo, flicker and ash is called frame by frame. Its leaves
// (input, text, sprites, sound, files) are the test's. Playable Eileen is a stand-in here (new, old, refusing, locked); "real <dsound.dll>" = her own dll.
#define WIN32_LEAN_AND_MEAN
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
static int g_herDll;                              // 1 = her real dll is loaded
static HMODULE WINAPI TModule(const char *n);
static FARPROC WINAPI TProc(HMODULE m, const char *n);
#define GetModuleHandleA TModule
#define GetProcAddress TProc
#include "../src/sh4windowmod.c"
#undef GetModuleHandleA
#undef GetProcAddress
static int g_bad, g_n;
static void Ck(int ok, int line, const char *fmt, ...)
{
    va_list a;
    ++g_n;
    if (ok || ++g_bad >= 40) return;
    printf("BAD line %d: ", line), va_start(a, fmt), vprintf(fmt, a), va_end(a), printf("\n");
}
#define CK(c, ...) Ck((c) != 0, __LINE__, __VA_ARGS__)
#define G(a) (*(volatile int *)(a))
static void Jump(DWORD va, const void *to) { *(BYTE *)va = 0xE9; *(DWORD *)(va + 1) = (DWORD)(ULONG_PTR)to - va - 5; }

// ---- Playable Eileen's stand-in
enum { HER_NONE, HER_NEW, HER_OLD, HER_ANCIENT };
static struct { int kind, on, want, taken, note, noteWant, status, why, locked, refuse, saved, drew, grey; } P;
static CamPeList g_list;
static int __cdecl HerEnabled(void) { return P.on; }
static int __cdecl HerLocked(void) { return P.locked; }
static int __cdecl HerAsk(int want, int flags) { CK(flags == 1, "flags %d", flags); if (P.refuse) return -1; P.noteWant = want; return ++P.note; }
static int __cdecl HerStatus(TtlPeStatus *s)
{
    if (s->size < 0x30) return 0;
    s->version = 1, s->enabled = P.on, s->want = P.want, s->taken = P.taken, s->status = P.status ? P.status : P.note > P.taken ? 3 : 0, s->why = P.why;
    return 1;
}
static float __cdecl RowGet(DWORD id) { return id == 1 ? (float)P.want : -1.0f; }
static int __cdecl RowSet(DWORD id, float v, int save) { CK(id == 1 && save == 1, "set %lu save %d", id, save); if (P.refuse) return 0; P.want = v != 0, ++P.saved; return 2; }
static const char *__cdecl RowWhy(DWORD id) { (void)id; return P.locked ? "Locked in the last fight" : P.grey ? "Not ready" : NULL; }
static const char *__cdecl RowNote(DWORD id) { (void)id; return NULL; }
static void __cdecl HerSprite(void *o, int t) { ((void(__cdecl *)(void *, int))0x565840)(o, t); ++P.drew; }
static void __cdecl HerAsh(void) { ((TtlFn0)0x52A560)(); ++P.drew; }
static void __cdecl HerTile(float a, float b, float c, float d, float e, float f, float g, float h, DWORD i, DWORD j) { ((void(__cdecl *)(float, float, float, float, float, float, float, float, DWORD, DWORD))0x563D20)(a, b, c, d, e, f, g, h, i, j); ++P.drew; }
static void __cdecl HerQuad(void *a, void *b, void *c, void *d) { ((void(__cdecl *)(void *, void *, void *, void *))0x563F70)(a, b, c, d); ++P.drew; }
static HMODULE WINAPI TModule(const char *n)
{
    if (n && !_stricmp(n, "dsound.dll") && !g_herDll) return P.kind ? GetModuleHandleW(NULL) : NULL;  // (this program's own image: the stand-ins lie in it)
    return GetModuleHandleA(n);
}
static FARPROC WINAPI TProc(HMODULE m, const char *n)
{
    if (g_herDll || m != GetModuleHandleW(NULL) || !P.kind) return GetProcAddress(m, n);
    if (!strcmp(n, "SH4PE_Patches")) return (FARPROC)&g_list;
    if (P.kind == HER_ANCIENT) return NULL;
    if (!strcmp(n, "SH4PE_Enabled")) return (FARPROC)HerEnabled;
    if (!strcmp(n, "SH4PE_SwitchLocked")) return (FARPROC)HerLocked;
    if (!strcmp(n, "SH4PE_RequestEnabled")) return (FARPROC)HerAsk;
    if (!strcmp(n, "SH4PE_GetEnabledStatus")) return (FARPROC)HerStatus;
    return NULL;
}

// ---- the game's leaves
static struct { int click, right, up, down, ok, back, dir, held, moved, save, optLoaded, quit; float mx, my; } In;
typedef struct { int bank, id, x, y, align; DWORD col; } Txt;
static Txt g_txt[64];
static int g_txts, g_alpha, g_snd[16], g_snds, g_diff = -1, g_verts, g_vertsMax, g_flushes, g_quads, g_tiles, g_tris, g_fade, g_faultText;
static DWORD g_col;
typedef struct { float x, y, w, h; int uv[4]; DWORD col; } Spr;
static Spr g_spr[128];
static int g_sprs;
static float g_tile[20000][8];
static float g_tri[8][2];
static BYTE g_font[0x40000];
static int __cdecl Zero(void) { return 0; }
static float __cdecl FZero(void) { return 0; }
static int __cdecl One(void) { return 1; }
static int __cdecl Fps(void) { return 60; }
static int __cdecl W640(void) { return 512; }
static int __cdecl H448(void) { return 448; }
static int __cdecl LClick(void) { return In.click; }
static int __cdecl RClick(void) { return In.right; }
static int __cdecl WUp(void) { return In.up; }
static int __cdecl WDown(void) { return In.down; }
static int __cdecl Moved(void) { return In.moved; }
static int __cdecl LetGo(int pad, int a) { (void)pad; return a == 0x11 ? In.ok : a == 1 ? In.back : 0; }
static int __cdecl Dirs(int pad) { (void)pad; return In.dir; }
static int __cdecl Held(int pad) { (void)pad; return In.dir | In.held; }
static int __cdecl InRect(const int *r) { return In.mx > r[0] && In.mx < r[0] + r[2] && In.my > r[1] && In.my < r[1] + r[3]; }
static int __cdecl HasSave(void) { return In.save; }
static int __cdecl OptLoaded(void) { return In.optLoaded; }
static int __cdecl Snd(int id) { if (g_snds < 16) g_snd[g_snds] = id; return ++g_snds; }
static void __cdecl Diff(int d) { g_diff = d; }
static void __cdecl Pal(int i) { (void)i; g_col = 0xFFFFFFFF; }
static void __cdecl Col(DWORD c) { g_col = c; }
static void __cdecl Alpha(int a) { g_alpha = a; }
static void __cdecl Text(int bank, int id, int x, int y, int al, int v)
{
    Txt t = { bank, id, x, y, al, g_col };
    (void)v;
    if (g_faultText && bank == -1) *(volatile int *)8 = 1;
    if (g_col != 0xFFFFFFFF && g_txts < 64) g_txt[g_txts++] = t;       // (not the shadows)
}
static void __cdecl Sprite(const BYTE *o, int type)
{
    Spr *const s = &g_spr[g_sprs < 127 ? g_sprs : 127];
    if (type == 1) { if (g_tris < 8) memcpy(g_tri[g_tris], o + 0x30, 8); ++g_tris; return; }
    if (o != (const BYTE *)0x1092950 && *(const int *)(o + 0x4C) == 0) return;
    s->x = *(float *)(o + 0x30), s->y = *(float *)(o + 0x34), s->w = *(float *)(o + 0x38), s->h = *(float *)(o + 0x3C);
    memcpy(s->uv, o + 0x40, 16), s->col = *(DWORD *)(o + 0x50), ++g_sprs;
}
static void __cdecl Tile(float a, float b, float c, float d, float e, float f, float g, float h, DWORD i, DWORD j)
{
    (void)i, (void)j;
    if (g_tiles < 20000) { float *const t = g_tile[g_tiles]; t[0] = a, t[1] = b, t[2] = c, t[3] = d, t[4] = e, t[5] = f, t[6] = g, t[7] = h; }
    ++g_tiles, g_verts += 6;
}
static void __cdecl QuadRec(void *a, void *b, void *c, void *d) { (void)a, (void)b, (void)c, (void)d; ++g_quads, g_verts += 6; }
static void __cdecl Reset(void) { g_verts = 0; }
static int __cdecl FlushRec(void) { if (g_verts > g_vertsMax) g_vertsMax = g_verts; ++g_flushes, g_verts = 0; return 0; }
static void __cdecl Fade(int f) { g_fade = f; }
static void *__cdecl Alloc(unsigned n) { return calloc(1, n); }
static void __cdecl FreeIt(void *p) { free(p); }
static void *__cdecl TaskNew(void) { return calloc(1, 0x200); }
static void *__cdecl TaskWork(void *t, int n) { (void)t; return calloc(1, n); }
static unsigned g_seed = 7;
static int __cdecl Rand(void) { g_seed = g_seed * 214013 + 2531011; return g_seed >> 16 & 0x7FFF; }
static void *__cdecl LogoTex(void *rec) { (void)rec; return (void *)0x7770; }
static void Leaves(void)
{
    static const struct { DWORD va; const void *fn; } k[] = {
        { 0x4052D0, Zero }, { 0x405490, LClick }, { 0x4054B0, RClick }, { 0x405530, WUp }, { 0x405550, WDown }, { 0x405690, InRect }, { 0x405850, Moved },
        { 0x42AAC0, LogoTex }, { 0x42ABA0, Zero }, { 0x42ACD0, Zero }, { 0x4331F0, Zero }, { 0x4F7620, Diff }, { 0x4F84A0, LetGo }, { 0x5542A0, Held }, { 0x5542C0, Dirs }, { 0x4F86B0, FZero },
        { 0x4F8700, FZero }, { 0x50B5B0, Text }, { 0x5240B0, Zero }, { 0x5240C0, Zero }, { 0x5240E0, Zero }, { 0x5538A0, Zero }, { 0x5539A0, TaskWork }, { 0x553A50, TaskNew },
        { 0x553AA0, FreeIt }, { 0x556A50, Pal }, { 0x556A90, Col }, { 0x556AE0, Alpha }, { 0x55A0C0, W640 }, { 0x55A0D0, H448 }, { 0x55A190, Zero }, { 0x55AE50, Fps },
        { 0x563BA0, Reset }, { 0x563D20, Tile }, { 0x563F70, QuadRec }, { 0x564210, FlushRec }, { 0x5645B0, One }, { 0x5645D0, One }, { 0x564600, Zero }, { 0x564650, Zero },
        { 0x565840, Sprite }, { 0x565BB0, Zero }, { 0x565CA0, Fade }, { 0x56C120, Zero }, { 0x56C1A0, Zero }, { 0x56CC40, Snd }, { 0x56D6C0, Zero }, { 0x56F130, OptLoaded },
        { 0x56F530, HasSave }, { 0x573370, One }, { 0x573470, One }, { 0x5771A6, Rand }, { 0x551E90, Alloc }, { 0x551F00, FreeIt },
    };
    int i;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) Jump(k[i].va, k[i].fn);
    memset(g_font, 10, sizeof g_font), *(const BYTE **)0x1261B98 = g_font;
}

// ---- the title, frame by frame
static BYTE *g_image; static DWORD g_exeLen;
static void Image(void)
{
    const IMAGE_NT_HEADERS32 *const nt = (const IMAGE_NT_HEADERS32 *)(g_image + *(DWORD *)(g_image + 0x3C)); const IMAGE_SECTION_HEADER *const s = IMAGE_FIRST_SECTION(nt);
    int i;
    memset((void *)0x401000, 0, 0xFFF000);
    memcpy((void *)0x400000, g_image, 0x400);
    for (i = 0; i < nt->FileHeader.NumberOfSections; ++i)
        if (s[i].VirtualAddress + s[i].SizeOfRawData < 0x1000000) memcpy((BYTE *)0x400000 + s[i].VirtualAddress, g_image + s[i].PointerToRawData, s[i].SizeOfRawData);
}
static const char *g_iniText = "";
static void Start(int kind)                     // the exe as it starts, her places written, then our first frame end
{
    static const DWORD kAt[6] = { 0x52924C, 0x5295D3, 0x52962F, 0x529378, 0x52A628, 0x52AAE7 };
    static PeTable t;
    FILE *f = fopen(g_iniPath, "w");
    int i;
    fputs(g_iniText, f), fclose(f);
    Image(), Leaves();
    memset(&P, 0, sizeof P), memset(&In, 0, sizeof In), P.kind = kind, g_seed = 7;
    memset(&g_ttlPe, 0, sizeof g_ttlPe), g_ttlMenuOn = g_ttlRow = g_ttlGrey = g_ttlDead = 0, g_ttlWordOn = 0, g_ttlLaid = -1, g_ttlStale = 1, g_ttlAshNext = 0x52A560, g_trampUsed = 0, g_faultText = 0;
    g_ttmRead = 0, g_ttm = g_ttmSnap = 0, g_snapOn = 0;
    memset(&g_list, 0, sizeof g_list), g_list.magic = 0x45504853, g_list.version = 1;
    SH4R_Rows.takes = 0, g_prwN = 0, g_prwT = NULL;
    if (kind) {
        const void *const fn[6] = { HerSprite, HerSprite, HerSprite, HerQuad, HerTile, HerAsh };
        for (i = 0; i < 6; ++i) *(DWORD *)(kAt[i] + 1) = (DWORD)(ULONG_PTR)fn[i] - kAt[i] - 5, g_list.item[g_list.count].va = kAt[i], g_list.item[g_list.count++].len = 5;
    }
    if (kind == HER_NEW) {
        t.get = RowGet, t.set = RowSet, t.why = RowWhy, t.note = RowNote, t.ready = 1;
        g_prwT = &t, g_prwN = 1, g_prwHave = 1, g_prwRow[0].id = PRW_PLAYAS, g_prwRow[0].kind = PRK_CHOICE, g_prwRow[0].nwords = 2, SH4R_Rows.takes = 1;
    }
}
static int Frame(void)
{
    int r;
    g_txts = g_snds = g_sprs = g_quads = g_tiles = g_tris = g_flushes = g_verts = g_vertsMax = 0;
    r = ((TtlFn0)0x52A760)();
    In.click = In.right = In.up = In.down = In.ok = In.back = In.dir = In.moved = 0;
    return r;
}
static void ToMenu(void)                        // from the title's start to the step that takes input
{
    int i;
    for (i = 0; i < 4; ++i) Frame();
    In.ok = 1, Frame(), Frame(), In.ok = 1, Frame();
    for (i = 0; i < 200 && !(((TtlFn0)0x528A10)() && TTL_DRAWN >= 0); ++i) Frame();
    CK(i < 200, "the menu never came");
    Frame(), Frame();
}
static int Leave(void) { int i, r; for (i = 0; i < 400; ++i) if ((r = Frame()) != 0) return r; return -1; }  // the mode the title goes to
static int Chosen(void) { return G(0x655284); }
static int Cur(void) { return G(0x655198); }
static const char *Enc(const BYTE *s) { static char o[40]; int i; for (i = 0; i < 39 && s[2 + i] != 0xFF; ++i) o[i] = s[2 + i] ? (char)(0x100 - s[2 + i]) : ' '; o[i] = 0; return o; }
static const Txt *Name(void) { int i; for (i = 0; i < g_txts; ++i) if (g_txt[i].bank == -1 && (!strcmp(Enc((BYTE *)(ULONG_PTR)g_txt[i].id), "Henry") || !strcmp(Enc((BYTE *)(ULONG_PTR)g_txt[i].id), "Eileen"))) return &g_txt[i]; return NULL; }
static int NameIs(const char *s) { const Txt *const t = Name(); return t && !strcmp(Enc((BYTE *)(ULONG_PTR)t->id), s); }
static int WordN(void) { int i, n = 0; for (i = 0; i < g_sprs; ++i) n += g_spr[i].uv[2] - g_spr[i].uv[0] < 500; return n; }  // pieces of the word beside the logo itself
#define REFINED 13
#define REFINED_EILEEN 19
static void Move(int dir, int to) { In.dir = dir, Frame(), Frame(); CK(Cur() == to, "direction %d leads to %d, not %d", dir, Cur(), to); }

static void TestNone(void)
{
    static const int kMsg[5] = { 0xC6, 0xC7, 0xC8, 0xC9, 0x30 }, kMode[5] = { 6, 6, 4, 5, 7 };
    int i;
    Start(HER_NONE), TtlInstall();
    CK(!g_ttlMenuOn && *(DWORD *)0x5290AF == 0x655138 && *(BYTE *)0x527B10 == 0x51 && TtlCallee(0x52A959) == 0x528A50, "no Eileen: the menu is the game's own, untouched");
    ToMenu();
    CK(g_txts == 5, "five rows (%d)", g_txts);
    for (i = 0; i < g_txts; ++i) CK(g_txt[i].id == kMsg[i] && g_txt[i].y == 0xE2 + 28 * i, "row %d", i);
    CK(SH4R_TitleWord() == 1 && WordN() == REFINED, "the word alone: %d pieces", WordN());
    CK(g_spr[1].col == 0x806D6D6D, "light grey %08lX", g_spr[1].col);
    for (i = 0; i < 5; ++i) {
        Start(HER_NONE), TtlInstall(), In.save = 0, ToMenu();
        { int k; for (k = 0; k < i; ++k) Move(2, k + 1); }
        if (i == 1) { In.ok = 1, Frame(); CK(g_snd[0] == 0x9C42, "Continue without a save is refused"); continue; }
        In.ok = 1, Frame();
        if (!i) Frame(), In.ok = 1, Frame();
        CK(Leave() == kMode[i] && Chosen() == i, "row %d", i);
    }
}
static void TestRows(int kind)
{
    static const int kMode[6] = { 6, 6, 4, 0, 5, 7 }, kIs[6] = { 0, 1, 2, -1, 3, 4 };
    int i, k, r;
    Start(kind), TtlInstall();
    CK(g_ttlMenuOn && SH4R_TitleWord() == 1, "both are in");
    ToMenu();
    CK(g_txts == 6 && NameIs("Henry") && Name() == &g_txt[3] && Name()->y == TTL_Y(3), "six rows, the name alone behind Load (%d texts)", g_txts);  // v3.109.0: no "Play As:"
    CK(fabsf(Name()->x + LabelW((BYTE *)(ULONG_PTR)Name()->id) * 0.5f - 256.0f) <= 1.0f, "the name stands in the middle, as the other rows (x %d)", Name()->x);
    CK(g_txt[0].id == 0xC6 && g_txt[2].id == 0xC8 && g_txt[4].id == 0xC9 && g_txt[5].id == 0x30 && g_txt[5].y == 0xDD + 132, "the others round it");
    CK(!P.drew && WordN() == REFINED, "her word is out, ours is there (%d, %d pieces)", P.drew, WordN());
    CK(Cur() == 0 && !g_tris, "the first row, no arrows");
    Move(2, 1), Move(2, 2), Move(2, 3);
    CK(g_tris == 4 && g_tri[3][0] > Name()->x && g_tri[2][0] < Name()->x, "two arrows with their shadows (%d)", g_tris);
    Move(2, 4), Move(2, 5), Move(2, 0), Move(1, 5), Move(1, 4), Move(1, 3), Move(1, 2);
    In.down = 1, Frame(), Frame(), CK(Cur() == 3, "the wheel");
    // the choice
    In.dir = 8, Frame();
    CK(NameIs("Eileen") && WordN() == REFINED_EILEEN && g_snds == 1 && g_snd[0] == 0x9C40, "right: Eileen, in the row and in the word at once (%d pieces, %d sounds)", WordN(), g_snds);
    CK(g_spr[14].col == 0x80802458, "her purple %08lX", g_spr[14].col);
    for (k = i = 0; i < 80; ++i) In.held = 8, Frame(), k += !NameIs("Eileen");
    In.held = 0, CK(!k && Cur() == 3, "held: it stays");
    In.dir = 4, Frame(), CK(NameIs("Henry") && WordN() == REFINED, "left: Henry");
    In.ok = 1, r = Frame(), CK(!r && NameIs("Eileen") && Cur() == 3 && g_snds == 1, "Enter: Eileen, the title stays");
    In.click = 1, r = Frame(), CK(!r && NameIs("Henry") && Cur() == 3, "a click: Henry");
    In.dir = 9, Frame(), Frame(), CK(NameIs("Henry") && Cur() == 2, "up and right together: up"), Move(2, 3);
    for (i = 0; i < 50; ++i) Frame();
    CK(NameIs("Henry") && Chosen() == -1, "nothing pressed, nothing happens");
    CK(kind != HER_NEW || P.saved == 4, "each choice is saved by her own table (%d)", P.saved);
    CK(kind != HER_OLD || (P.note == 4 && P.want == 0 && P.noteWant == 0), "each choice is asked for (%d)", P.note);
    // the mouse
    for (i = 0; i < 6; ++i) { In.mx = 300, In.my = (float)(TTL_Y(i) + 16), In.moved = 1, Frame(), Frame(); CK(Cur() == i, "the mouse on row %d is %d", i, Cur()); }
    for (i = 5; i >= 0; --i) { In.mx = 30, In.my = (float)(TTL_Y(i) + 10), In.moved = 1, Frame(), Frame(); CK(Cur() == i, "back on row %d is %d", i, Cur()); }
    In.right = 1, r = Frame(), CK(!r && Cur() == 0, "a right click does nothing here");
    // New Game's list, and back out of it
    In.ok = 1, Frame(), Frame();
    CK(g_txts == 3 && g_txt[0].id == 75 && g_txt[2].y == 0xE2 + 56 && Cur() == 1 && g_ttlStep == 2, "the difficulty list is the game's (%d)", g_txts);
    In.dir = 8, Frame(), CK(P.saved + P.note == 4, "left / right do nothing there");
    Move(2, 2), Move(2, 0), Move(1, 2);
    In.right = 1, Frame(), Frame(), Frame(), Frame();
    CK(g_txts == 6 && Cur() == 0 && NameIs("Henry"), "back: six rows again");
    // where each row leads, and where the cursor stands after it
    for (i = 0; i < 6; ++i) for (k = 0; k < 2; ++k) {
        if (i == 3) continue;
        In.save = k;
        Start(kind), TtlInstall(), In.save = k, ToMenu();
        CK(Cur() == (k ? 1 : 0), "the start");
        for (r = 0; r < 12 && Cur() != i; ++r) In.dir = 2, Frame(), Frame();
        In.ok = 1, Frame();
        if (i == 1 && !k) { CK(g_snds == 1 && g_snd[0] == 0x9C42 && Cur() == 1, "Continue without a save is refused"); continue; }
        if (!i) { Frame(), In.ok = 1, Frame(); }
        r = Leave(), CK(r == kMode[i] && Chosen() == kIs[i], "row %d leads to mode %d as the game's row %d (is %d, %d)", i, kMode[i], kIs[i], r, Chosen());
        CK(i || g_diff == 2, "the difficulty");
        CK(!P.drew, "her word stayed out");
        if (i == 2 || i == 4) { ((void(__cdecl *)(int))0x555C50)(0); ((TtlFn1)0x527A50)(kMode[i]); }
        else continue;
        ToMenu();
        CK(Cur() == (k ? 1 : i), "back from it: the cursor on row %d", Cur());
        CK(g_txts == 6, "six rows after coming back (%d)", g_txts);
    }
}
static void TestGrey(int kind, int locked, int refused)
{
    int i, r;
    Start(kind), P.on = P.want = 1, TtlInstall(), P.locked = locked, P.status = refused ? -1 : 0;
    ToMenu();
    CK(NameIs("Eileen") && WordN() == REFINED_EILEEN && g_txts == 6 && Name()->col == 0x101010, "a grey row that says who plays");
    Move(2, 1), Move(2, 2), Move(2, 4), Move(1, 2), Move(2, 4), Move(2, 5), Move(2, 0), Move(1, 5), Move(1, 4), Move(1, 2);
    In.down = 1, Frame(), Frame(), CK(Cur() == 4, "the wheel passes it"), In.up = 1, Frame(), Frame(), CK(Cur() == 2, "and back");
    for (i = 0; i < 20; ++i) In.mx = 300, In.my = (float)(TTL_Y(3) + 9 + i % 14), In.moved = 1, Frame(), CK(Cur() == 2 && !g_snds, "the mouse does not take it, and makes no noise");
    In.my = (float)(TTL_Y(4) + 16), In.moved = 1, Frame(), Frame(), CK(Cur() == 4, "the mouse on Options");
    // it turns grey with the cursor on it
    P.locked = 0, P.status = 0, Move(1, 3), P.locked = locked, P.status = refused ? -1 : 0;
    In.ok = 1, r = Frame(), Frame();
    CK(!r && Cur() == 2 && NameIs("Eileen") && P.saved + P.note == 0 && G(0x655284) == -1, "a press on it in that frame does nothing (%d)", Cur());
    CK(!g_tris, "no arrows");
}
static void TestOld(void)
{
    Start(HER_OLD), TtlInstall(), ToMenu(), Move(2, 1), Move(2, 2), Move(2, 3);
    In.dir = 8, Frame(), CK(NameIs("Eileen") && P.want == 0 && P.note == 1, "asked, not taken: ours is shown");
    P.want = P.on = 1, P.taken = 1, Frame(), CK(NameIs("Eileen") && WordN() == REFINED_EILEEN, "taken");
    P.want = P.on = 0, Frame(), CK(NameIs("Henry") && WordN() == REFINED, "then hers counts");
    P.refuse = 1, In.dir = 8, Frame(), CK(NameIs("Henry") && g_snd[0] == 0x9C42, "refused: a sound, no change");
    Start(HER_ANCIENT), TtlInstall(), ToMenu();
    CK(g_txts == 5 && WordN() == REFINED_EILEEN && !P.drew, "one without a switch: the game's five rows, Refined Eileen (%d, %d)", g_txts, WordN());
}
static void TestPlaces(void)
{
    BYTE was[5];
    Start(HER_NEW), *(DWORD *)0x529379 = 0x12345, TtlInstall();
    CK(SH4R_TitleWord() == 0 && TtlCallee(0x52924C) == (DWORD)(ULONG_PTR)HerSprite && g_ttlMenuOn, "a stranger at one place: the word is left to her, the row is in");
    Start(HER_NEW), g_list.count = 3, TtlInstall(), CK(SH4R_TitleWord() == 0, "a call into her dll that she does not list");
    g_iniText = "[Interface]\nTitleWord=0\n";
    Start(HER_NEW), TtlInstall(), ToMenu();
    CK(SH4R_TitleWord() == 0 && P.drew && !WordN() && g_txts == 6, "TitleWord=0: her own word, the row all the same (%d, %d)", P.drew, WordN());
    Move(2, 1), Move(2, 2), Move(2, 3), CK(g_tris == 4, "with its arrows");
    Start(HER_NONE), TtlInstall(), ToMenu(), CK(!WordN() && g_sprs == 1 && TtlCallee(0x52AAE7) == 0x52A560, "TitleWord=0 without her: nothing");
    g_iniText = "[Interface]\nTitlePlayAs=0\n";
    Start(HER_NEW), memcpy(was, (void *)0x527B10, 5), TtlInstall(), ToMenu();
    CK(g_txts == 5 && !g_ttlMenuOn && !memcmp(was, (void *)0x527B10, 5) && SH4R_TitleWord() == 1 && WordN() == REFINED, "TitlePlayAs=0: the word, no row");
    g_iniText = "";
    Start(HER_NEW), *(BYTE *)0x528B00 ^= 1, TtlInstall(), CK(!g_ttlMenuOn && *(DWORD *)0x5290AF == 0x655138, "another mod in the menu: no row"), *(BYTE *)0x528B00 ^= 1;
}
static void TestDraw(void)
{
    float lo = 1e9f, hi = -1e9f, top = 1e9f, bot = -1e9f, k;
    static float at[64][4];
    int i, pass, n, most = 0;
    for (pass = 0; pass < 2; ++pass) {
        Start(HER_NEW), P.want = pass, TtlInstall(), ToMenu();
        for (lo = top = 1e9f, hi = bot = -1e9f, i = 1; i < g_sprs; ++i) {
            const Spr *const s = &g_spr[i];
            if (s->x < lo) lo = s->x;
            if (s->x + s->w > hi) hi = s->x + s->w;
            if (s->y < top) top = s->y;
            if (s->y + s->h > bot) bot = s->y + s->h;
            at[i][0] = s->x, at[i][1] = s->y, at[i][2] = s->w, at[i][3] = s->h;
        }
        CK(fabsf((lo + hi) * 0.5f - 320) < 4 && lo > 64 && hi < 576 && top >= 194 && bot < 0xDD * 480.0f / 448.0f - 6, "the word %d: %.1f .. %.1f, %.1f .. %.1f", pass, lo, hi, top, bot);
        printf("word %d: x %.1f .. %.1f of 640, y %.1f .. %.1f of 480\n", pass, lo, hi, top, bot);
    }
    // the logo grows and moves: the word with it
    n = g_sprs, k = 1.5f, *(float *)(0x1092950 + 0x64) = k, *(float *)(0x1092950 + 0x68) = k, Frame();
    CK(g_sprs == n && fabsf(g_spr[5].w - at[5][2] * k) < 0.1f && fabsf(g_spr[5].h - at[5][3] * k) < 0.1f, "zoom %.2f %.2f", g_spr[5].w, at[5][2]);
    *(float *)(0x1092950 + 0x64) = *(float *)(0x1092950 + 0x68) = 1, *(float *)(0x1092950 + 0x30) += 10, Frame(), CK(fabsf(g_spr[5].x - at[5][0] - 10 * TTL_K) < 0.1f, "moved with it");
    // the intro's flicker
    Start(HER_NEW), P.want = 1, TtlInstall();
    for (i = n = 0; i < 400; ++i) { Frame(); if (g_quads > n) n = g_quads; CK(g_vertsMax <= 10000, "corners %d", g_vertsMax); }
    CK(n && n % (REFINED_EILEEN + 1) == 0, "the flicker plays on every piece (%d quads)", n);
    // leaving: the logo flies apart
    ToMenu(), In.ok = 1, Frame(), Frame(), In.ok = 1, Frame();
    for (i = 0; i < 400; ++i) { const int r = Frame(); if (g_tiles > most) most = g_tiles; CK(g_vertsMax <= 10000, "corners in one batch: %d", g_vertsMax); if (r) break; }
    CK(most > 1024 && g_ttlTiles < TTL_TILES, "the ash plays on the word (%d tiles, ours at most %d)", most, most - 1024);
    printf("ash: %d tiles in the busiest frame\n", most);
    // a texture pack's logo (same layout): the word stays; a picture of the player's own: no word, no tile of ours; put back: the word again
    Start(HER_NEW), P.want = 1, TtlInstall(), ToMenu();
    if (!g_cuInitDone) InitializeCriticalSection(&g_cuLock), g_cuInitDone = 1;
    n = g_sprs, CuNoteReplaced((void *)0x7770, (TpKey)5, NULL, 0), Frame(), CK(g_sprs == n && n > 1, "a pack's logo: %d of %d", g_sprs, n);
    CuNoteOwn((void *)0x7770), Frame(), CK(g_sprs == 1, "the player's own logo: %d sprites", g_sprs);
    CuReplForget((void *)0x7770), Frame(), CK(g_sprs == n, "the game's logo again: %d of %d", g_sprs, n);
    CuNoteReplaced((void *)0x7770, (TpKey)5, NULL, 0), CuNoteOwn((void *)0x7770), CuNoteReplaced((void *)0x7770, (TpKey)5, NULL, 0), Frame(), CK(g_sprs == n, "a later pack picture at the same address: %d", g_sprs);
    CuReplForget((void *)0x7770), g_cuInitDone = 0;
}
static void TestFault(void)
{
    int i;
    Start(HER_NEW), TtlInstall(), ToMenu(), Move(2, 1), Move(2, 2), Move(2, 3);
    g_faultText = 1, Frame(), g_faultText = 0, Frame(), Frame();
    CK(g_ttlDead && SH4R_TitleWord() == 0 && g_txts == 5 && Cur() == 2, "a fault: our row and word are gone, the game's rows stay (%d, %d)", g_txts, Cur());
    Move(2, 4), In.ok = 1, Frame(), i = Leave();
    CK(i == 5 && Chosen() == 3, "and still lead where they should (%d)", i);
}
// v3.112.0: Options > Interface > Title Menu ([Interface] TitleMenu)
static const char *FileWord(void) { static char b[64]; GetPrivateProfileStringA("Interface", "TitleMenu", "(none)", b, sizeof b, g_iniPath); return b; }
static int LineIs(const char *s) { static char o[80]; const BYTE *const t = MsgText(TtmRowDesc()); int i; for (i = 0; i < 79 && t[2 + i] != 0xFF; ++i) o[i] = t[2 + i] ? (char)(0x100 - t[2 + i]) : ' '; o[i] = 0; if (!strcmp(o, s)) return 1; printf("line: \"%s\"\n", o); return 0; }
static void OptOpen(void) { TtmSnapshot(), g_snapOn = 1; }
static int Press(int dir) { g_snds = 0, In.dir = dir, TtmRowIn(NULL, TTM_N), In.dir = 0; return TtmRowGet(); }  // one press on the Options row -> the value it shows
static void Pick(int v) { int i; for (i = 0; i < 3 && TtmRowGet() != v; ++i) Press(8); CK(TtmRowGet() == v, "the value %d cannot be chosen", v); }
static void Idle(void) { G(0x10928A4) = 1; CK(Leave() == 2, "a minute without a press: the movie"); }  // the title is left with the cursor where it stands
static void Again(int mode) { ((TtlFn1)0x555C50)(0), ((TtlFn1)0x527A50)(mode), ToMenu(); }  // ... and comes back
static void Shows(int kind, int v, const char *at)  // the title as the value v wants it, her word out
{
    const int name = kind == HER_NEW && v != TTM_STOCK;
    CK(g_txts == 5 + name && (Name() != NULL) == name, "%s: value %d: %d rows", at, v, g_txts);
    if (!name) CK(g_txt[0].y == 0xE2 && g_txt[4].y == 0xE2 + 4 * 28 && g_txt[3].id == 0xC9, "%s: value %d: the game's own places", at, v);
    CK(WordN() == (v == TTM_FULL ? REFINED : 0) && (v == TTM_FULL || g_sprs == 1), "%s: value %d: %d pieces, %d sprites", at, v, WordN(), g_sprs);
    CK(SH4R_TitleWord() == 1 && !P.drew, "%s: value %d: her word stays out (%d)", at, v, P.drew);
}
static int Ash(int *mode) { int i, r = 0, most = 0; for (i = 0; i < 400 && !r; ++i) { r = Frame(); if (g_tiles > most) most = g_tiles; } *mode = r; return most; }  // the title is left: the most tiles in a frame
static void TestValue(int kind, int v)          // from the file: the whole title, intro to ash
{
    static const char *const kIni[TTM_N] = { "[Interface]\nTitleMenu=Full\n", "[Interface]\nTitleMenu=no word\n", "[Interface]\nTitleMenu=STOCK\n" };
    static const int kRow6[6] = { 6, 6, 4, 0, 5, 7 }, kRow5[5] = { 6, 6, 4, 5, 7 };
    const int is = kind != HER_NEW && v == TTM_NOWORD ? TTM_STOCK : v, n = kind == HER_NEW && v != TTM_STOCK ? 6 : 5;
    static int s_plain;                         // the ash of the game's logo alone
    int i, q = 0, r, most;
    if (!s_plain) g_iniText = "[Interface]\nTitleWord=0\n", Start(HER_NONE), TtlInstall(), ToMenu(), Move(2, 1), Move(2, 2), In.ok = 1, Frame(), s_plain = Ash(&r), CK(s_plain >= 1024, "the game's ash: %d", s_plain);
    g_iniText = kIni[v], Start(kind), TtlInstall();
    for (i = 0; i < 400; ++i) { Frame(); if (g_quads > q) q = g_quads; }
    CK(q && (v == TTM_FULL ? q % (REFINED + 1) == 0 : q <= 3), "value %d: %d flicker quads", v, q);
    Start(kind), TtlInstall(), ToMenu(), Shows(kind, is, "from the file");
    CK(TtmRowGet() == is && !_stricmp(FileWord(), kTtmName[v]), "the row shows %d (want %d), the file keeps \"%s\"", TtmRowGet(), is, FileWord());
    for (i = 2; i < n; ++i) {                   // each row leads where it should
        if (n == 6 && i == TTL_ROW) continue;
        Start(kind), TtlInstall(), ToMenu();
        while (Cur() != i) { const int was = Cur(); In.dir = 2, Frame(), Frame(); if (Cur() == was) { CK(0, "stuck on row %d", was); break; } }
        In.ok = 1, Frame(), most = Ash(&r);
        CK(r == (n == 6 ? kRow6 : kRow5)[i], "value %d: row %d leads to mode %d", v, i, r);
        CK(!P.drew && (v == TTM_FULL ? most > s_plain + 100 : most == s_plain && !g_ttlTiles), "value %d: the ash (%d tiles, the logo's %d), nothing of hers (%d)", v, most, s_plain, P.drew);
    }
    g_iniText = "";
}
static void TestTurn(int kind)                  // from each value to each other one, with the cursor on every row, and by the row Options itself
{
    static const int kWas[2] = { TTM_FULL, TTM_STOCK };
    int a, b, c, save, n = kind == HER_NEW ? TTM_N : 2;
    for (a = 0; a < n; ++a) for (b = 0; b < n; ++b) {
        const int from = n == 2 ? kWas[a] : a, to = n == 2 ? kWas[b] : b, r0 = kind == HER_NEW && from != TTM_STOCK, r1 = kind == HER_NEW && to != TTM_STOCK;
        for (c = 0; c < 5 + r0; ++c) {
            const int five = r0 && c > TTL_ROW ? c - 1 : c;     // the game's row it stands on (the name's own: Load, the row before it, once it is gone)
            const int want = r0 && c == TTL_ROW ? r1 ? TTL_ROW : TTL_ROW - 1 : r1 && five >= TTL_ROW ? five + 1 : five;
            Start(kind), TtlInstall(), Pick(from), ToMenu();
            while (Cur() < c) { const int was = Cur(); In.dir = 2, Frame(), Frame(); if (Cur() == was) break; }
            CK(Cur() == c, "the cursor on row %d (%d)", c, Cur()), Shows(kind, from, "before");
            Idle(), OptOpen(), Pick(to), Again(2);
            CK(Cur() == want, "%d -> %d, the cursor on row %d: comes back on %d, not %d", from, to, c, Cur(), want), Shows(kind, to, "after");
        }
        for (save = 0; save < 2; ++save) {      // through Options (with a save the game itself goes to Continue)
            Start(kind), TtlInstall(), Pick(from), In.save = save, ToMenu();
            while (Cur() < 3 + r0) { const int was = Cur(); In.dir = 2, Frame(), Frame(); if (Cur() == was) break; }
            In.ok = 1, Frame(), CK(Leave() == 5 && Chosen() == 3, "Options");
            OptOpen(), Pick(to), Again(5);
            CK(Cur() == (save ? 1 : 3 + r1), "%d -> %d through Options: the cursor on row %d", from, to, Cur()), Shows(kind, to, "after Options");
            if (!save) In.ok = 1, Frame(), CK(Leave() == 5 && Chosen() == 3, "and it is Options again");
        }
    }
}
static void TestRowWords(void)                  // the row in Options: what it offers, says and saves
{
    static DWORD rec[7];
    DWORD *const was = g_lpTable[2];
    const int wasN = g_lpCount[2];
    Start(HER_NEW), TtlInstall(), TtmFillRow(rec, 1), g_lpTable[2] = rec, g_lpCount[2] = 1, OptOpen();
    CK(TtmRowGet() == TTM_FULL && !strcmp(FileWord(), "Full") && !TtmChanged() && !TtmLkGrey(2, 0), "without the key: Full, and the key is added (\"%s\")", FileWord());
    CK(LineIs("Full: the word under the logo, and who you play."), "Full's line");
    CK(Press(8) == TTM_NOWORD && !strcmp(FileWord(), "No Word") && TtmChanged() && LineIs("No Word: who you play, no word under the logo."), "right: No Word (\"%s\")", FileWord());
    CK(Press(8) == TTM_STOCK && !strcmp(FileWord(), "Stock") && LineIs("Stock: the title menu as the game made it."), "right: Stock (\"%s\")", FileWord());
    CK(Press(8) == TTM_FULL && !strcmp(FileWord(), "Full") && !TtmChanged(), "right: Full again, nothing changed");
    CK(Press(4) == TTM_STOCK && Press(4) == TTM_NOWORD && Press(4) == TTM_FULL, "and left");
    CK(Press(0) == TTM_FULL && !g_snds, "no press, no change");
    Press(8), TtmDiscard(), CK(TtmRowGet() == TTM_FULL && !strcmp(FileWord(), "Full") && !TtmChanged(), "No at the exit: Full again");
    // no Playable Eileen (or one of hers without a switch, or no row wanted): Full and Stock
    g_iniText = "[Interface]\nTitleMenu=No Word\n";
    Start(HER_NONE), TtlInstall(), OptOpen();
    CK(TtmRowGet() == TTM_STOCK && LineIs("Stock: the title menu as the game made it.") && !strcmp(FileWord(), "No Word"), "without her No Word is Stock, the file keeps it");
    CK(Press(8) == TTM_FULL && TtmChanged() && !strcmp(FileWord(), "Full") && LineIs("Full: SH4 Refined's word under the logo."), "one press: Full");
    CK(Press(8) == TTM_STOCK && !TtmChanged() && !strcmp(FileWord(), "No Word"), "and back: the file's own word (\"%s\")", FileWord());
    CK(Press(4) == TTM_FULL && Press(4) == TTM_STOCK && !TtmLkGrey(2, 0), "left too");
    Start(HER_ANCIENT), TtlInstall(), ToMenu(), CK(TtmRowGet() == TTM_STOCK && g_txts == 5 && g_sprs == 1 && !P.drew, "one without a switch: the same");
    g_iniText = "[Interface]\nTitleMenu=Banana\n";
    Start(HER_NEW), TtlInstall(), ToMenu(), Shows(HER_NEW, TTM_FULL, "an unknown word"), CK(TtmRowGet() == TTM_FULL && !strcmp(FileWord(), "Banana"), "an unknown word is Full");
    // the hidden keys
    g_iniText = "[Interface]\nTitlePlayAs=0\nTitleMenu=No Word\n";
    Start(HER_NEW), TtlInstall(), OptOpen(), ToMenu(), CK(g_txts == 5 && g_sprs == 1 && !P.drew && TtmRowGet() == TTM_STOCK, "TitlePlayAs=0: No Word is Stock, her word is out");
    CK(Press(8) == TTM_FULL && LineIs("Full: SH4 Refined's word under the logo."), "Full is the word alone"), Frame(), CK(WordN() == REFINED && g_txts == 5, "and there it is");
    CK(Press(8) == TTM_STOCK, "two values");
    g_iniText = "[Interface]\nTitleWord=0\nTitleMenu=No Word\n";
    Start(HER_NEW), TtlInstall(), OptOpen(), ToMenu();
    CK(g_txts == 6 && P.drew && !WordN() && SH4R_TitleWord() == 0 && TtmRowGet() == TTM_FULL && LineIs("Full: who you play, as a line of the menu."), "TitleWord=0: the row is about the line, her word is hers");
    CK(Press(8) == TTM_STOCK && LineIs("Stock: no line with who you play."), "Stock"), Idle(), Again(2), CK(g_txts == 5 && !Name() && P.drew, "the line is gone (%d)", g_txts);
    CK(Press(8) == TTM_FULL, "two values"), Idle(), Again(2), CK(g_txts == 6 && Name(), "and back");
    for (int k = 0; k < 2; ++k) {
        g_iniText = k ? "[Interface]\nTitleWord=0\n" : "[Interface]\nTitleWord=0\nTitlePlayAs=0\n";
        Start(k ? HER_NONE : HER_NEW), TtlInstall(), TtmFillRow(rec, 1), OptOpen(), ToMenu();
        CK(TtmLkGrey(2, 0) && !TtmLkGrey(2, 1) && !TtmLkGrey(1, 0) && TtmRowGet() == TTM_STOCK && LineIs("SH4 Refined adds nothing to the title now."), "nothing to choose: grey");
        CK(Press(8) == TTM_STOCK && g_snds == 1 && g_snd[0] == 0x9C44 && !TtmChanged() && !strcmp(FileWord(), "Full") && g_txts == 5, "a press buzzes and changes nothing");
    }
    g_iniText = "";
    // a fault while the title shows: grey, no crash
    Start(HER_NEW), TtlInstall(), OptOpen(), ToMenu(), Move(2, 1), g_faultText = 1, Frame(), g_faultText = 0, Frame();
    CK(g_ttlDead && TtmLkGrey(2, 0) && TtmRowGet() == TTM_STOCK && Press(8) == TTM_STOCK && !strcmp(FileWord(), "Full"), "after a fault: grey");
    g_lpTable[2] = was, g_lpCount[2] = wasN, g_snapOn = 0;
}
static int TestReal(const char *dll)            // her own dll over the same image: do we take the places, and does her table take the choice?
{
    BYTE *peb; void *was; HMODULE h; const CamPeList *L; int i, row; char p[MAX_PATH], b[32];
    static const DWORD kAt[6] = { 0x52924C, 0x5295D3, 0x52962F, 0x529378, 0x52A628, 0x52AAE7 };
    Image(), g_herDll = 1;
    GetFullPathNameA(dll, sizeof p, p, NULL);
    __asm { mov eax, fs:[0x30]
            mov peb, eax }
    was = *(void **)(peb + 8), *(void **)(peb + 8) = (void *)0x400000, h = LoadLibraryA(p), *(void **)(peb + 8) = was;
    CK(h && GetModuleHandleA("dsound.dll") == h, "her dll is loaded (error %lu)", GetLastError());
    if (!h) return 1;
    L = (const CamPeList *)GetProcAddress(h, "SH4PE_Patches"), printf("her list: %lu places\n", L->count);
    for (i = 0; i < 6; ++i) CK(TtlHers(kAt[i]), "%08lX is hers", kAt[i]);
    TtlInstall();
    CK(SH4R_TitleWord() == 1 && g_ttlMenuOn, "the word and the row are ours beside her");
    for (i = 0; i < 6; ++i) CK(!TtlHers(kAt[i]), "%08lX is ours now", kAt[i]);
    i = TtlWho(&row), printf("without her table (asked): %d, row %d\n", i, row);
    Leaves(), *(char *)strrchr(p, '\\') = 0, strcat(p, "\\SH4PlayableEileen.ini");
    PwLook(), CK(g_prwHave == 1, "her table is read"), SH4R_Rows.takes = 1;
    for (i = 0; i < 3; ++i) {
        int who = TtlWho(&row), now;
        const char *const why = PrwWhy(PRW_PLAYAS);
        CK(row == 1, "the row is usable (%d, %s)", row, why ? why : "-");
        TtlChange(who), now = TtlWho(&row);
        GetPrivateProfileStringA("General", "Enable", "?", b, sizeof b, p);
        printf("chosen %d -> %d, her ini: Enable=%s\n", who, now, b);
        CK(now == !who && b[0] == '0' + now, "the choice holds and is saved by her");
    }
    { TtlPeStatus s = { sizeof s }; g_ttlPe.status(&s), printf("status %ld why %ld want %ld taken %ld\n", s.status, s.why, s.want, s.taken); }
    return 0;
}
// v3.103.0 PETEXT: hkMsgLookup (0x50C440) with the game's own look-up behind it
static int g_ptAsked, g_ptBank, g_ptId, g_ptLang, g_ptMode; static const BYTE g_ptHers[4] = { 1, 2, 3, 4 };
static const BYTE *__stdcall PtHers(int bank, int id, int lang)
{
    ++g_ptAsked, g_ptBank = bank, g_ptId = id, g_ptLang = lang;
    if (g_ptMode == 2) *(volatile int *)0 = 1;
    return g_ptMode == 1 && bank == 2 && id == 205 && lang == 1 ? g_ptHers : NULL;
}
static BYTE g_ptOpt[0x40]; static int g_ptStock;
static void *__cdecl PtOpt(void) { return g_ptOpt; }
static void *__cdecl PtFile(unsigned f) { (void)f; return (void *)0x5000; }
static void *__cdecl PtGame(void *data, int id) { ++g_ptStock; return (void *)(ULONG_PTR)((DWORD)(ULONG_PTR)data + id); }
static void TestTexts(void)
{
    DWORD (__cdecl *const look)(int, int) = (void *)hkMsgLookup;
    DWORD esp0, esp1, b0 = 0x11223344, b1, r;
    Jump(0x5230C0, PtOpt), Jump(0x5736D0, PtFile), Jump(0x5588A0, PtGame), Jump(0x573370, One);
    memset(g_ptOpt, 0, sizeof g_ptOpt), g_ptOpt[0x11] = 1;
    g_petState = -1, CK(look(2, 205) == 0x5000 + 205 && !g_ptAsked && g_ptStock == 1, "without her: the game's text");
    g_petState = 1, g_petFn = PtHers;
    CK(look(2, 205) == 0x5000 + 205 && g_ptAsked == 1 && g_ptBank == 2 && g_ptId == 205 && g_ptLang == 1, "she has none now: %d %d %d", g_ptBank, g_ptId, g_ptLang);
    g_ptMode = 1, g_ptStock = 0, CK(look(2, 205) == (DWORD)(ULONG_PTR)g_ptHers && !g_ptStock, "her text");
    CK(look(2, 206) == 0x5000 + 206 && look(0, 5) == 0x5005 && look(1, 0x2B) == 0x502B && look(12, 0) == 0x5000 && g_ptBank == 12, "messages she does not change");
    g_ptAsked = 0, CK(look(-1, 0x7777) == 0x7777 && !g_ptAsked, "a text by pointer: not asked");
    CK(look(0, MSG_END) == 0x5000 + MSG_END && g_ptAsked == 1 && g_ptBank == 0, "bank 0 above our ids");
    g_ptOpt[0x11] = 3, CK(look(2, 205) == 0x5000 + 205 && g_ptLang == 3, "German: the game's text"), g_ptOpt[0x11] = 1;
    __asm { mov esp0, esp
            push ebx
            push esi
            push edi
            mov ebx, b0
            mov esi, b0
            mov edi, b0
            push 205
            push 2
            call hkMsgLookup
            add esp, 8
            mov r, eax
            xor ebx, esi
            sub edi, b0
            or ebx, edi
            mov b1, ebx
            pop edi
            pop esi
            pop ebx
            mov esp1, esp }
    CK(r == (DWORD)(ULONG_PTR)g_ptHers && !b1 && esp0 == esp1, "registers and stack");
    g_ptMode = 2, CK(look(2, 205) == 0x5000 + 205 && g_petState == -1, "her look-up faults: the game's text, off from now on");
    g_ptAsked = 0, CK(look(2, 205) == 0x5000 + 205 && !g_ptAsked, "and not asked again");
}
int main(int argc, char **argv)
{
    DWORD got; HANDLE f;
    if (argc < 3 || strcmp(argv[2], "child")) {
        int tries;
        for (tries = 0; tries < 20; ++tries) {
            char exe[MAX_PATH], cmd[3 * MAX_PATH]; STARTUPINFOA si = { sizeof si }; PROCESS_INFORMATION pi; DWORD rc = 1;
            GetModuleFileNameA(NULL, exe, sizeof exe), sprintf_s(cmd, sizeof cmd, "\"%s\" \"%s\" child \"%s\"", exe, argc > 1 ? argv[1] : "", argc > 2 ? argv[2] : "");
            if (!CreateProcessA(exe, cmd, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi)) return 1;
            if (!VirtualAllocEx(pi.hProcess, (void *)0x400000, 0x1000000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)) { TerminateProcess(pi.hProcess, 9); continue; }
            ResumeThread(pi.hThread), WaitForSingleObject(pi.hProcess, 120000), GetExitCodeProcess(pi.hProcess, &rc);
            if (rc > 1) printf("title_host_test: the child ended with %08lX\n", rc);
            return rc != 0;
        }
        return printf("no block at 0x400000\n"), 1;
    }
    setvbuf(stdout, NULL, _IONBF, 0);
    f = CreateFileA(argv[1], GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return printf("title_host_test: no exe at %s\n", argv[1]), 1;
    g_exeLen = GetFileSize(f, NULL), g_image = (BYTE *)malloc(g_exeLen), ReadFile(f, g_image, g_exeLen, &got, NULL), CloseHandle(f);
    g_exe = (HMODULE)0x400000, g_gateHooks = 1;
    GetFullPathNameA("out\\title_test.ini", sizeof g_iniPath, g_iniPath, NULL);
    if (argc > 3 && argv[3][0]) TestReal(argv[3]);
    else TestNone(), TestRows(HER_NEW), TestRows(HER_OLD), TestGrey(HER_NEW, 1, 0), TestGrey(HER_NEW, 0, 1), TestGrey(HER_OLD, 1, 0), TestOld(), TestPlaces(), TestDraw(), TestFault(), TestRowWords(),
        TestValue(HER_NEW, 0), TestValue(HER_NEW, 1), TestValue(HER_NEW, 2), TestValue(HER_NONE, 0), TestValue(HER_NONE, 1), TestValue(HER_NONE, 2), TestTurn(HER_NEW), TestTurn(HER_NONE), TestTexts();
    printf("title_host_test: %d checks, %d bad\n", g_n, g_bad);
    ExitProcess(g_bad != 0);
}
