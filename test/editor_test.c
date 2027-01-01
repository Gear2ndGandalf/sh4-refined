// v3.111.0 EDITOR E3: the in-game editor (src\editor_sim.h, src\editor.inc). build_editor_test.cmd [the stock sh4.exe]
// Part 1: the pure half. Part 2: the real editor.inc in the real menu.inc and menulive.inc, over menu_host_test.c's stand-in for the game (which runs
// all of its own checks first, with the editor's lines compiled in), with the stock exe's room tables in their place and a made-up room round them.
#define MENU_HOST_REAL_LIVE
#include <math.h>
typedef struct { unsigned long x, y, w, h; float minZ, maxZ; } Viewport8;
static int SpProject(const float *p, const Viewport8 *vp, float *px, float *py, float *pz);
static __declspec(align(16)) float g_spM[16], g_spO[4];
static volatile long g_cmSens = 6;
static int g_gtWorldOk = 1;
static int SsFnsOk(void) { return 1; }
enum { SSW_OK, SSW_ENTRY, SSW_DOOR, SSW_OTHER, SSW_GHOST, SSW_BOX, SSW_WALL, SSW_FLOOR, SSW_ROOM, SSW_BODY, SSW_N };
static int SsMonTest(void *ctx, float *c);
#pragma warning(disable : 4505 4996)
#include "../src/noclip_sim.h"
#include "../src/noclip_world.h"
#include "../src/places_sim.h"
static PlcWord *g_plcW, g_plcLost[4096]; static int g_plcN, g_plcLostN, g_plcModN;
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include "../src/edsave.inc"
// ---- v3.118.0 PAINT: poke.inc's two answers
#include "../src/poke_sim.h"
static int g_pvState, g_pvN, g_pvOk = 1; static TpkView g_pv;
static int TpkPaintState(void) { return g_pvState; }
static int TpkPaintWrite(TpkView *v) { g_pv = *v, ++g_pvN; return g_pvOk; }
// ---- v3.111.0: what "Play it" and "Save as a pack" ask of custom.inc, packrows.inc, places.inc and edplay.inc
#define CU_NAME_MAX 160
// v3.117.0 PACKS: the mods that are on, up to the first empty name; g_cuActive = the first of them, as in custom.inc
static char g_cuOn[32][CU_NAME_MAX], g_plcMod[32][CU_NAME_MAX];
#define g_cuActive (g_cuOn[0])
static int OnN(void) { int n = 0; while (n < 31 && g_cuOn[n][0]) ++n; return n; }
#define g_cuOnN OnN()
static int PlcModOf(const char *name) { int i; for (i = 0; i < g_plcModN; ++i) if (!_stricmp(g_plcMod[i], name)) return i; return -1; }
static int __cdecl PlcByVa(const void *a, const void *b) { const unsigned x = ((const PlcWord *)a)->va, y = ((const PlcWord *)b)->va; return x < y ? -1 : x > y; }
static int PlcWordsOf(int mod, PlcWord *out, int cap)  // (places.inc's; the real one: edplay_test.c)
{
    int i, n = 0;
    for (i = 0; i < g_plcN + g_plcLostN; ++i) {
        const PlcWord *const w = i < g_plcN ? &g_plcW[i] : &g_plcLost[i - g_plcN];
        if (w->mod != mod) continue;
        if (n >= cap) return -1;
        out[n++] = *w;
    }
    qsort(out, n, sizeof *out, PlcByVa);
    return n;
}
static char g_cuDir[MAX_PATH]; static int g_cuEnabled = 1; static volatile long g_cuRescanAsk; static PlcU64 g_plcKey;
static int g_edy, g_stops, g_ticks, g_plays, g_playOk = 1, g_playN, g_playWhole, g_playStage, g_playRoom, g_applies; static EdsChange g_playC[4096];
static void EdyStop(const char *why) { (void)why, ++g_stops; }
static void EdyTick(void) { ++g_ticks; }
static const char *EdyWhy(void) { return "Not here, or not at this moment."; }
static NthList g_playNew; static char g_playOwn[CU_NAME_MAX];
static int EdyStartNew(const EdsChange *c, int n, const char *own, const NthList *things, int stage, int room) { ++g_plays, g_playN = n, g_playNew = *things, g_playWhole = own != NULL, strcpy_s(g_playOwn, sizeof g_playOwn, own ? own : ""), g_playStage = stage, g_playRoom = room; if (n > 0) memcpy(g_playC, c, n * sizeof *c); return g_playOk; }
// ---- v3.113.0: what the maker of new things (newthings.inc) and enemies.inc answer
static NthList g_nt; static int g_ntIsOff; static BYTE *g_ntTask[2][NTH_SLOTS + 1]; static const char *g_ntWhy[2][NTH_SLOTS + 1]; static BYTE g_ntBits[NTH_BLOCK_BYTES];
static const NthList *NtList(void) { return &g_nt; }
static int NtOff(void) { return g_ntIsOff; }
static int NtBitNow(unsigned id, int sort, int world, int room, int slot) { return NthMarkIs(g_ntBits, NTH_BLOCK_BYTES, id) && NthBitTest(g_ntBits, NTH_BLOCK_BYTES, sort, world, room, slot); }
static int g_swordSlot;  // v3.120.0 GHOST: a Sword stands in a ghost with this slot
static int NtSwordAt(int room, int slot) { (void)room; return slot == g_swordSlot; }
static const unsigned char *NtOwn(int sort, int world, int room, int slot) { return world == 2 && room == 4 ? g_ntTask[sort][slot] : NULL; }
static const char *NtWhy(int sort, int world, int room, int slot) { return world == 2 && room == 4 ? g_ntWhy[sort][slot] : NULL; }
static BYTE *EnmWork(const BYTE *t) { return *(BYTE *const *)(t + 0x408); }
static unsigned EnmModeWord(const BYTE *t) { return *(const unsigned *)(t + 0x41C); }
static int PlcExe(unsigned *size, PlcU64 *mark) { *size = 100, *mark = 200; return 1; }
static void PkPacksFront(const char *folder, const char *instead, const char *from)  // to the front, in place of `instead`; nothing else goes off
{
    int i, n = OnN();
    for (i = 0; i < n && _stricmp(g_cuOn[i], instead); ++i) {}
    if (i < n) for (--n; i <= n; ++i) memcpy(g_cuOn[i], g_cuOn[i + 1], CU_NAME_MAX);
    (void)from, ++g_applies;
    for (i = 0; i < n && _stricmp(g_cuOn[i], folder); ++i) {}
    if (i == n) g_cuOn[n + 1][0] = 0;
    for (; i > 0; --i) memcpy(g_cuOn[i], g_cuOn[i - 1], CU_NAME_MAX);
    strcpy_s(g_cuOn[0], CU_NAME_MAX, folder);
}
static void PkPacksName(const char *folder, char *out, size_t cap) { _snprintf_s(out, cap, _TRUNCATE, "The %s", folder); }
static int g_view302, g_aside, g_asides;     // v3.114.0 B1: hbody.inc
static int HyViewTaken(void) { return g_view302; }
static void HyStandAside(int on) { g_aside = on, g_asides += on; }
static int g_typing, g_ready = 1, g_handed; static int CnTypeReady(void) { return g_ready; } static void CnTypeHandOver(void) { g_typing = 1, ++g_handed; }  // (chances.inc)
#define EDE_NO_DEVICE
// v3.114.0 C1: the real words (editor_words_part.h): off (English) but in Words(); every drawn text is looked at
#include <ctype.h>
#include "../src/words_sim.h"
static WdTable g_wt;
static int g_wdOnT;
static const char *WdWord(const char *s) { return g_wdOnT ? WdText(&g_wt, s) : s; }
static const char *WdHstWord(const char *s) { return g_wt.cyr ? s : WdWord(s); }  // v4.2.0 CYR: as words.inc
#define MH_OWN_WDWORD
static void WordsSaw(const char *s, int n, float x, float w, float screen);
#define HST_SAW(s, n, x, w, screen) WordsSaw(s, n, x, w, screen)
#include "../src/editor_fwd.h"
#define main menu_host_main
#include "menu_host_test.c"
#undef main
#define NR(a, b, e) (fabs((double)(a) - (double)(b)) <= (e))

// ================================================================ part 1
static EdeSt S; static EdeOut O; static EdeIn I; static EdeWorld W; static EdeMark K[6]; static short L[8]; static EdeHeld H; static EdeKeys g_down;
static void Go(float dt) { I.live = EdeKeysStep(&H, g_down, &I.press), I.dt = dt; EdeStep(&S, &I, &W, &O); I.dx = I.dy = 0, I.wheel = 0; }
static void On(int k) { g_down |= EDE_B(k); } static void Off(int k) { g_down &= ~EDE_B(k); }
static unsigned Tap(int k) { unsigned a; On(k), Go(0.016f), a = O.act; Off(k); return a; }
static void Idle(void) { Go(0.016f); }
static void New(void)
{
    int i;
    memset(&I, 0, sizeof I), memset(&W, 0, sizeof W), memset(K, 0, sizeof K), g_down = 0;
    I.hover = I.row = -1;
    for (i = 0; i < 6; ++i) K[i].on = 1, K[i].move = i != 5, K[i].x = 100.0f * (float)i, K[i].y = 50, K[i].group = (unsigned char)(i % 5);
    L[0] = -1, L[1] = 0, L[2] = 5, L[3] = -2, L[4] = 1, L[5] = -4, L[6] = 3;
    W.m = K, W.n = 6, W.list = L, W.nList = 7, W.nRows = 5, W.rowOk = 0x1A, W.pages = 2;   // rows 1, 3, 4
    H.dead = H.was = 0;
    EdeOpenSt(&S);
}
static void PureState(void)
{
    int i;
    // what is down at the opening does nothing until it was let go
    New(); EdeKeysDead(&H); On(EDE_K_ESC); Idle(); T(!O.act && S.st == EDE_LOOK); Off(EDE_K_ESC); Idle(); T(Tap(EDE_K_ESC) == EDE_O_CLOSE);
    // keys and mouse: choose, let go, leave with and without the question
    New(); I.hover = 2, I.mx = 200, I.my = 50; T(Tap(EDE_K_ML) & EDE_O_PICKED); T(S.st == EDE_CHOSEN && S.sel == 2); Idle();
    I.hover = -1; T(Tap(EDE_K_ESC) & EDE_O_PICKED); T(S.st == EDE_LOOK && S.sel == -1); Idle(); T(Tap(EDE_K_ESC) == EDE_O_CLOSE);
    New(), S.dirty = 1; T(!(Tap(EDE_K_ESC) & EDE_O_CLOSE) && S.st == EDE_ASK && S.ask == EDE_ASK_KEEP); Idle(); T(Tap(EDE_K_ENTER) == EDE_O_CLOSE);
    New(), S.dirty = 1; Tap(EDE_K_MENU); T(S.st == EDE_ASK); Idle(); Tap(EDE_K_AD); T(S.ask == EDE_ASK_DROP); Idle(); T(Tap(EDE_K_ENTER) == (EDE_O_CLOSE | EDE_O_DROP));
    New(), S.dirty = 1; Tap(EDE_K_PB); Idle(); Tap(EDE_K_PU); T(S.ask == EDE_ASK_STAY); Idle(); T(!(Tap(EDE_K_PA) & EDE_O_CLOSE) && S.st == EDE_LOOK);
    New(), S.dirty = 1; Tap(EDE_K_ESC); Idle(); T(!(Tap(EDE_K_ESC) & EDE_O_CLOSE) && S.st == EDE_LOOK);
    New(), S.dirty = 1; Tap(EDE_K_ESC); Idle(); I.row = 1; T(Tap(EDE_K_ML) == (EDE_O_CLOSE | EDE_O_DROP));
    New(); T(Tap(EDE_K_MENU) == EDE_O_CLOSE);
    // the mouse turns the view only while its right button is held
    New(); I.dx = 0.5f; Idle(); T(O.yaw == 0); On(EDE_K_MR); I.dx = 0.5f, I.dy = 0.25f; Idle(); T(O.yaw == 0.5f && O.pitch == 0.25f);
    // a click on nothing lets go; no click while the view is turned; a click on the window is not one on the room
    New(); S.sel = 1, S.st = EDE_CHOSEN; Tap(EDE_K_ML); T(S.sel == -1);
    New(); I.hover = 1; On(EDE_K_MR); Tap(EDE_K_ML); T(S.sel == -1);
    New(); S.sel = 1, S.st = EDE_CHOSEN, I.row = -2, I.hover = 3; Tap(EDE_K_ML); T(S.sel == 1);
    // the drag: not before it moved; the hold; put down; Esc and another window: back
    New(); I.hover = 1, I.mx = 100, I.my = 50; On(EDE_K_ML); Idle(); T(S.st == EDE_CHOSEN); I.mx = 104; Idle(); T(S.st == EDE_CHOSEN);
    I.mx = 107; Idle(); T(S.st == EDE_HELD && !S.byPad && (O.act & EDE_O_GRAB) && O.fresh); Idle(); T(O.act == EDE_O_DRAG && !O.fresh);
    On(EDE_K_T); Idle(); T(O.act == EDE_O_TURN && O.turn > 0); Off(EDE_K_T);
    Off(EDE_K_ML); Idle(); T((O.act & EDE_O_PUT) && S.st == EDE_CHOSEN && S.sel == 1);
    for (i = 0; i < 3; ++i) {
        New(); I.hover = 1, I.mx = 100, S.dirty = i == 2; On(EDE_K_ML); Idle(); I.mx = 120; Idle(); T(S.st == EDE_HELD); S.dirty = 1;
        if (i == 0) On(EDE_K_ESC); else if (i == 1) I.away = 1; else On(EDE_K_MENU);
        Idle(); T((O.act & EDE_O_CANCEL) && !(O.act & EDE_O_PUT) && S.st == (i == 2 ? EDE_ASK : EDE_CHOSEN) && S.dirty == (i == 2)); I.away = 0; Idle(); T(!(O.act & (EDE_O_DRAG | EDE_O_CANCEL)));
    }
    New(); I.hover = 5, I.mx = 500; On(EDE_K_ML); Idle(); I.mx = 520; Idle(); T(S.st == EDE_CHOSEN && (O.act & EDE_O_DENY)); Idle(); T(!(O.act & EDE_O_DENY));   // said once
    // small steps: one tap one step, held: it goes on after a while and stays one step for undo; Shift; no move for a thing that stays
    New(); S.sel = 1, S.st = EDE_CHOSEN; T(Tap(EDE_K_AU) == EDE_O_MOVE && O.ahead == EDE_TAP && O.fresh); Idle(); T(!O.act && O.fresh);
    On(EDE_K_AR); Idle(); T(O.side == EDE_TAP && O.fresh); Idle(); T(!O.act && !O.fresh); for (i = 0; i < 30; ++i) Idle(); T(O.act == EDE_O_MOVE && !O.fresh && NR(O.side, EDE_KEY_US * 0.016f, 1e-4)); Off(EDE_K_AR); Idle();
    On(EDE_K_FAST); Tap(EDE_K_PGUP); T(O.up == 3 * EDE_TAP); Off(EDE_K_FAST); Idle(); Tap(EDE_K_PGDN); T(O.up == -EDE_TAP);
    Idle(); T(Tap(EDE_K_R) == EDE_O_TURN && O.turn < 0); Idle(); On(EDE_K_CTRL); On(EDE_K_T); Idle(); T(O.snap == 1 && O.turn == 0); Idle(); T(!O.act); g_down = 0; Idle();
    S.sel = 5; T(Tap(EDE_K_AU) == EDE_O_DENY); Idle(); T(Tap(EDE_K_T) == EDE_O_TURN);
    // undo and again; Ctrl keeps the letters from flying
    New(); On(EDE_K_CTRL); T(Tap(EDE_K_Z) == EDE_O_UNDO); T(Tap(EDE_K_Y) == EDE_O_AGAIN); On(EDE_K_FWD); Idle(); T(O.flyAhead == 0); Off(EDE_K_CTRL); Idle(); T(O.flyAhead == 1);
    New(); T(!(Tap(EDE_K_Z) & EDE_O_UNDO)); T(Tap(EDE_K_PL) == EDE_O_UNDO); T(Tap(EDE_K_PR) == EDE_O_AGAIN); S.sel = 1, S.st = EDE_CHOSEN; Idle(); T(!(Tap(EDE_K_PL) & EDE_O_UNDO) && S.st == EDE_PANEL);
    New(); T(Tap(EDE_K_F5) == EDE_O_PLAY); T(Tap(EDE_K_PSTART) == EDE_O_PLAY); New(); S.sel = 1, S.st = EDE_PANEL; T(Tap(EDE_K_F5) == EDE_O_PLAY);
    // the controller: choose at the cross, take hold, move, height, turn, 15 degrees, put down, back
    New(); I.pad = 1, I.hover = 3; T(Tap(EDE_K_PA) & EDE_O_PICKED); T(S.sel == 3); T((Tap(EDE_K_PX) & EDE_O_GRAB) && S.st == EDE_HELD && S.byPad);
    I.ly = -1; Idle(); T(O.act == EDE_O_MOVE && O.ahead > 0 && O.flyAhead == 0); I.rx = 1; Idle(); T(O.act == EDE_O_MOVE && O.yaw == 0); I.ly = 0; Idle(); T(O.act == EDE_O_TURN && O.turn > 0); I.rx = 0;
    On(EDE_K_PRT); Idle(); T(O.act == EDE_O_MOVE && O.up > 0 && O.flyUp == 0); Off(EDE_K_PRT); T(Tap(EDE_K_PLB) == EDE_O_TURN && O.snap == -1); T((Tap(EDE_K_PA) & EDE_O_PUT) && S.st == EDE_CHOSEN);
    Idle(); Tap(EDE_K_PX); T((Tap(EDE_K_PB) & EDE_O_CANCEL) && S.st == EDE_CHOSEN && S.sel == 3);
    // Tab: next by its distance, round and round, never one that is not on the screen
    New(); K[1].on = 0, I.mx = 20, I.my = 50; Tap(EDE_K_TAB); T(S.sel == 0); Idle(); Tap(EDE_K_TAB); T(S.sel == 2); Idle(); Tap(EDE_K_TAB); T(S.sel == 3); Idle(); Tap(EDE_K_TAB); Idle(); Tap(EDE_K_TAB); T(S.sel == 5); Idle(); Tap(EDE_K_TAB); T(S.sel == 0);
    // the list: over the headings, Enter flies there, the camera stands meanwhile
    New(); Tap(EDE_K_L); T(S.st == EDE_LIST && S.item == 1); On(EDE_K_FWD); Idle(); T(O.flyAhead == 0); Off(EDE_K_FWD); Tap(EDE_K_AD); Idle(); Tap(EDE_K_AD); T(S.item == 4); Idle(); Tap(EDE_K_AU); T(S.item == 2); Idle();
    T((Tap(EDE_K_ENTER) & (EDE_O_FLYTO | EDE_O_PICKED)) == (EDE_O_FLYTO | EDE_O_PICKED)); T(S.sel == 5 && S.st == EDE_CHOSEN); Idle(); Tap(EDE_K_PY); T(S.item == 2); Idle(); I.row = 0; Tap(EDE_K_ML); T(S.st == EDE_LIST); Idle(); I.row = 6; Tap(EDE_K_ML); T(S.sel == 3);
    New(); W.nList = 0; Tap(EDE_K_L); T(S.st == EDE_LIST); Idle(); T(!(Tap(EDE_K_ENTER) & EDE_O_FLYTO)); Tap(EDE_K_ESC); T(S.st == EDE_LOOK);
    New(); Tap(EDE_K_L); I.ly = 1; Idle(); T(S.item == 2); for (i = 0; i < 20; ++i) Idle(); T(S.item == 2); for (i = 0; i < 5; ++i) Idle(); T(S.item == 4);
    // the panel: only rows that can be chosen, left / right / Enter, held: again and again; the other page; back
    New(); S.sel = 1, S.st = EDE_CHOSEN; Tap(EDE_K_ENTER); T(S.st == EDE_PANEL && S.focus == 1); Idle(); Tap(EDE_K_AD); T(S.focus == 3); Idle(); Tap(EDE_K_PD); Idle(); Tap(EDE_K_PD); T(S.focus == 1); Idle(); Tap(EDE_K_AU); T(S.focus == 4);
    Idle(); On(EDE_K_AR); Idle(); T(O.act == EDE_O_ROW && O.row == 4 && O.dir == 1 && !O.big); Idle(); T(!O.act); for (i = 0; i < 21; ++i) Idle(); T(O.act == EDE_O_ROW); for (i = 0; i < 120; ++i) Go(0.05f); T(O.big); Off(EDE_K_AR); Idle();
    T(Tap(EDE_K_ENTER) == EDE_O_ROW && O.dir == 0); T((Tap(EDE_K_TAB) & EDE_O_PICKED) && S.page == 1 && S.sel == 1); Idle(); Tap(EDE_K_ESC); T(S.st == EDE_CHOSEN && S.sel == 1 && S.page == 1);
    I.hover = 2; Tap(EDE_K_ML); T(S.sel == 2 && S.page == 0); I.row = 3, I.rowDir = -1; Idle(); T(Tap(EDE_K_ML) == EDE_O_ROW && O.row == 3 && O.dir == -1 && S.st == EDE_PANEL && S.focus == 3); I.row = 2; Idle(); T(!(Tap(EDE_K_ML) & EDE_O_ROW));
    New(); W.pages = 1; Tap(EDE_K_ENTER); T(S.st == EDE_PANEL && S.sel == -1); Idle(); Tap(EDE_K_TAB); T(S.page == 0); Idle(); On(EDE_K_CTRL); T(Tap(EDE_K_Z) == EDE_O_UNDO && S.st == EDE_PANEL); T(Tap(EDE_K_Y) == EDE_O_AGAIN);
    // closed: nothing at all
    New(); S.st = EDE_CLOSED; On(EDE_K_FWD); T(!Tap(EDE_K_ESC) && O.flyAhead == 0);
}
static void PureCamera(void)
{
    static const int kHz[3] = { 30, 60, 120 };
    float m[16] = { 0 }, end[3][5], d[3], c[2], r[2], q[2]; EdeCam C; EdeLens Z; EdeOut o; int i, k, a;
    // the same way in the same time at 30, 60 and 120, by keys, by stick and by a held arrow key
    for (a = 0; a < 3; ++a) {
        float p[3] = { 0 };
        New(); EdeCamFrom(&C, (memset(m, 0, sizeof m), m[0] = m[5] = m[10] = 1, m)); T(C.yaw == 0 && C.pitch == 0 && !C.moved);
        S.sel = 1, S.st = EDE_CHOSEN;
        On(EDE_K_FWD), On(EDE_K_RIGHT), On(EDE_K_UP), On(EDE_K_AU); I.rx = 0.5f;
        for (i = 0; i < 2 * kHz[a]; ++i) { Go(1.0f / (float)kHz[a]); if (!i) I.rx = 0; EdeAlong(0, &O, p); O.yaw = O.pitch = 0; EdeCamStep(&C, &O, I.dt); }
        for (k = 0; k < 3; ++k) end[a][k] = C.pos[k]; end[a][3] = p[2];
        T(NR(sqrt(C.pos[0] * C.pos[0] + C.pos[1] * C.pos[1] + C.pos[2] * C.pos[2]), 2 * EDE_SPEED_DEF, 1.0) && C.pos[1] < 0 && C.pos[2] > 0 && C.pos[0] > 0);
    }
    for (a = 1; a < 3; ++a) { for (k = 0; k < 3; ++k) T(NR(end[a][k], end[0][k], 0.5)); T(NR(end[a][3], end[0][3], EDE_KEY_US / 30.0f + 0.1f) && end[a][3] > 200); }
    // turning by the stick: by time too
    for (a = 0; a < 3; ++a) { EdeCamFrom(&C, m); New(); I.rx = 1; for (i = 0; i < kHz[a]; ++i) Go(1.0f / kHz[a]), EdeCamStep(&C, &O, I.dt); end[a][0] = C.yaw; T(NR(C.yaw, 2.2, 1e-3)); }
    // the matrix there and back; right, down and forward stand on each other; up is up; the pitch ends before the pole; w words stay
    for (a = 0; a < 200; ++a) {
        EdeCam D; float t[16]; for (k = 0; k < 16; ++k) t[k] = 7;
        memset(&C, 0, sizeof C), C.yaw = EdeWrap(0.37f * a), C.pitch = -1.4f + 0.014f * a, C.pos[0] = (float)a; EdeCamMat(&C, t); EdeCamFrom(&D, t);
        T(NR(D.pitch, C.pitch, 1e-3) && fabsf(EdeWrap(D.yaw - C.yaw)) < 1e-3f && D.pos[0] == a && t[3] == 7 && t[15] == 7);
        T(NR(t[1] * t[5] + t[0] * t[4] + t[2] * t[6], 0, 1e-5) && NR(t[5] * t[10] - t[6] * t[9], t[0], 1e-5) && t[5] > 0);   // down x forward = right
    }
    EdeCamFrom(&C, m), memset(&o, 0, sizeof o), o.pitch = 9; EdeCamStep(&C, &o, 0.01f); T(C.pitch == EDE_PITCH_MAX); o.pitch = -99; EdeCamStep(&C, &o, 0.01f); T(C.pitch == -EDE_PITCH_MAX);
    // the wheel, the box, Shift, a number that is none
    memset(&o, 0, sizeof o), o.wheel = 100; EdeCamStep(&C, &o, 0.01f); T(C.speed == EDE_SPEED_MAX); o.wheel = -100; EdeCamStep(&C, &o, 0.01f); T(C.speed == EDE_SPEED_MIN);
    EdeCamFrom(&C, m), C.box = 1, C.lo[0] = C.lo[1] = C.lo[2] = -100, C.hi[0] = C.hi[1] = C.hi[2] = 100; memset(&o, 0, sizeof o), o.flyAhead = 1; for (i = 0; i < 1000; ++i) EdeCamStep(&C, &o, 0.1f); T(C.pos[2] == 100 + EDE_BOX_OUT);
    C.pos[2] = 9000; EdeCamStep(&C, &o, 0.1f); T(C.pos[2] == 9000); o.flyAhead = -1; EdeCamStep(&C, &o, 0.1f); T(C.pos[2] < 9000 && C.pos[2] > 8800);
    EdeCamFrom(&C, m), o.flyAhead = 1, o.fast = 1; EdeCamStep(&C, &o, 0.1f); T(NR(C.pos[2], EDE_SPEED_DEF * EDE_FAST * 0.1f, 1e-2));
    o.flySide = (float)sqrt(-1.0); EdeCamStep(&C, &o, 0.1f); T(EdeFinite(C.pos[0]) && EdeFinite(C.pos[2]));
    // the flight to a thing: ends there, looks at it, at every rate; the player takes over
    for (a = 0; a < 3; ++a) {
        const float p[3] = { 1000, 0, 500 }; EdeCamFrom(&C, m); memset(&o, 0, sizeof o); EdeCamTo(&C, p, NULL, NULL); for (i = 0; i < kHz[a]; ++i) EdeCamStep(&C, &o, 1.0f / kHz[a]);
        T(!C.fly); for (k = 0; k < 3; ++k) d[k] = p[k] - (k == 1 ? 80 : 0) - C.pos[k]; T(NR(atan2(d[0], d[2]), C.yaw, 1e-3) && NR(atan2(d[1], sqrt(d[0] * d[0] + d[2] * d[2])), C.pitch, 1e-3) && C.pos[1] < 0);
    }
    { const float p[3] = { 1000, 0, 500 }; EdeCam h; memset(&o, 0, sizeof o); EdeCamFrom(&h, m); EdeCamFrom(&C, m), EdeCamTo(&C, p, NULL, NULL); for (i = 0; i < 60; ++i) EdeCamStep(&C, &o, 0.02f); T(fabsf(C.pos[0] - h.pos[0]) > 100); C.speed = 500; EdeCamHome(&C, m); for (i = 0; i < 60; ++i) EdeCamStep(&C, &o, 0.02f); T(!C.fly && C.speed == 500 && fabsf(C.pos[0] - h.pos[0]) < 0.01f && fabsf(C.pos[1] - h.pos[1]) < 0.01f && fabsf(C.pos[2] - h.pos[2]) < 0.01f && fabsf(EdeWrap(C.yaw - h.yaw)) < 0.001f && fabsf(C.pitch - h.pitch) < 0.001f); }
    { const float p[3] = { 1000, 0, 500 }; EdeCamFrom(&C, m), EdeCamTo(&C, p, NULL, NULL); EdeCamStep(&C, &o, 0.05f); o.flySide = 1; EdeCamStep(&C, &o, 0.05f); T(!C.fly); }
    // the pointer's ray against a projection of our own, for any field of view, shape and place of the picture's middle
    for (a = 0; a < 300; ++a) {
        const float fx = 300.0f + 7 * a, fy = 1.1f * fx, X = 640, Y = 361; float p[3], v[3], b[3], n0;
        memset(&C, 0, sizeof C), C.yaw = 0.7f * a, C.pitch = EdeWrap(0.013f * a) * 0.4f, C.pos[1] = -300; EdeCamMat(&C, m);
        c[0] = X, c[1] = Y, r[0] = X + 0.25f * fx, r[1] = Y, q[0] = X, q[1] = Y + 0.25f * fy; EdeLensOf(&Z, m, c, r, q, 0.25f); T(Z.ok);
        for (k = 0; k < 3; ++k) p[k] = C.pos[k] + 900 * m[8 + k] + (a % 40 - 20) * 20.0f * m[k] + (a % 17 - 8) * 30.0f * m[4 + k], v[k] = p[k] - C.pos[k];
        for (k = 0; k < 3; ++k) b[k] = v[0] * m[4 * k] + v[1] * m[4 * k + 1] + v[2] * m[4 * k + 2];
        T(EdeRay(&Z, X + fx * b[0] / b[2], Y + fy * b[1] / b[2], d)); n0 = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); for (k = 0; k < 3; ++k) T(NR(d[k], v[k] / n0, 2e-4));
    }
    Z.ok = 0; T(!EdeRay(&Z, 1, 1, d)); c[0] = r[0]; EdeLensOf(&Z, m, c, r, q, 0.25f); T(!Z.ok);
}
static void PureRest(void)
{
    static EdThing t[6]; short out[12]; EdeMark m[20]; int i, k, at = 0, idx[8], big, seen[20] = { 0 }; EdeRep r = { 0 };
    // picking: the nearest in reach; what is seen goes first
    New(); T(EdePick(K, 6, 104, 50, 26) == 1 && EdePick(K, 6, 150, 50, 26) == -1 && EdePick(K, 6, 145, 50, 60) == 1); K[1].hidden = 1; T(EdePick(K, 6, 145, 50, 60) == 2 && EdePick(K, 6, 104, 50, 26) == 1); K[1].on = 0; T(EdePick(K, 6, 104, 50, 26) == -1);
    T(EdeNext(K, 0, 0, 0, -1) == -1);
    // the list's order, and a table that is too small
    t[0].group = ED_GROUP_STORY, t[1].group = ED_GROUP_DOOR, t[2].group = ED_GROUP_ENEMY, t[3].group = ED_GROUP_OTHER, t[4].group = ED_GROUP_ENEMY, t[5].group = ED_GROUP_PICKUP;
    k = EdeListMake(t, 6, out, 12); T(k == 10); { static const short w[10] = { -1, 2, 4, -2, 5, -3, 1, -4, 0, 3 }; T(!memcmp(out, w, sizeof w)); } T(EdeListMake(t, 6, out, 4) == 4);
    // v3.113.0: the lines "New ..." on top, over the headings: N goes there, L does not; Enter and a click ask for one, the list stays open
    New(); { static const short q[7] = { EDE_ADD_LINE(0), EDE_ADD_LINE(1), -1, 0, 5, -2, 1 }; W.list = q, W.nList = 7;
        T(!(Tap(EDE_K_NEW) & EDE_O_ADD) && S.st == EDE_LIST && S.item == 0); Idle(); T(Tap(EDE_K_ENTER) == EDE_O_ADD && O.sort == NTH_ENEMY && S.st == EDE_LIST && S.sel == -1); Idle(); Tap(EDE_K_AD); T(S.item == 1); Idle(); T(Tap(EDE_K_PA) == EDE_O_ADD && O.sort == NTH_ITEM);
        Idle(); Tap(EDE_K_AD); T(S.item == 3); Idle(); Tap(EDE_K_AU); T(S.item == 1); Idle(); Tap(EDE_K_AD); Idle(); T(Tap(EDE_K_NEW) == 0 && S.item == 0); Idle(); Tap(EDE_K_L); T(S.st == EDE_LOOK); Idle(); Tap(EDE_K_L); T(S.st == EDE_LIST && S.item == 3); Idle(); Tap(EDE_K_ESC); S.sel = 5, S.st = EDE_CHOSEN; Idle(); Tap(EDE_K_PY); T(S.item == 4); Idle();
        I.row = 1; T(Tap(EDE_K_ML) == EDE_O_ADD && O.sort == NTH_ITEM); Idle(); I.row = 2; T(!Tap(EDE_K_ML) && S.st == EDE_LIST); I.row = -1; Idle(); Tap(EDE_K_ESC); S.sel = -1, S.st = EDE_LOOK; { static const short e[2] = { EDE_ADD_LINE(0), EDE_ADD_LINE(1) }; W.list = e, W.nList = 2; Idle(); Tap(EDE_K_L); T(S.st == EDE_LIST && S.item == 0); } }
    // ... in the hand without a button: it stays until the pointer moves, then follows it; arrows take it off the pointer; a click or Enter puts it down, not where it is red
    New(); S.dirty = 1; EdeHoldNew(&S, 2, 600, 300, 0, 0); I.mx = 600, I.my = 300; T(S.st == EDE_HELD && S.sel == 2); Idle(); T(!O.act); I.mx = 604; Idle(); T(!O.act); I.mx = 610; Idle(); T(O.act == EDE_O_DRAG); Idle(); T(O.act == EDE_O_DRAG); T(Tap(EDE_K_AR) == EDE_O_MOVE && O.side == EDE_TAP); Idle(); T(!O.act); I.mx = 640; Idle(); T(O.act == EDE_O_DRAG);
    T(Tap(EDE_K_T) == EDE_O_TURN); Idle(); T(!O.act); On(EDE_K_MR); I.dx = 0.5f; T(!(Tap(EDE_K_ML) & EDE_O_PUT) && S.st == EDE_HELD); Off(EDE_K_MR); Idle(); W.red = 1; T(Tap(EDE_K_ML) == EDE_O_NOPUT && S.st == EDE_HELD); Idle(); T(Tap(EDE_K_ENTER) == EDE_O_NOPUT && S.carry); Idle(); W.red = 0; T(Tap(EDE_K_ML) == EDE_O_PUT && S.st == EDE_CHOSEN && S.sel == 2 && !S.carry);
    for (i = 0; i < 4; ++i) { New(); S.dirty = 1; EdeHoldNew(&S, 2, 0, 0, i & 1, 0); if (i == 3) I.away = 1; I.pad = i & 1; Idle(); if (i < 3) T(Tap(i == 0 ? EDE_K_ESC : i == 1 ? EDE_K_PB : EDE_K_MENU) & EDE_O_CANCEL); else T(O.act == EDE_O_CANCEL); T(!S.dirty && !S.carry && !(O.act & EDE_O_PUT)); T(i != 2 || (O.act & EDE_O_CLOSE)); }
    New(); EdeHoldNew(&S, 1, 0, 0, 0, 0); I.pad = 1, I.ly = -1, I.lx = 1; Idle(); T(O.act == EDE_O_MOVE && O.flyAhead == 0 && O.flySide == 0);
    // ... by the controller: the stick moves it and not the camera; the mouse taken up in between does not throw it to where the pointer lies
    New(); I.pad = 1, I.mx = 640, I.my = 360; EdeHoldNew(&S, 1, 640, 360, 1, 0); I.ly = -1; Idle(); T(O.act == EDE_O_MOVE && O.ahead > 0 && O.flyAhead == 0); I.ly = 0, I.rx = 1; Idle(); T(O.act == EDE_O_TURN && O.yaw == 0); I.rx = 0; I.pad = 0, I.mx = 100; Idle(); T(!O.act); I.mx = 120; Idle(); T(O.act == EDE_O_DRAG); I.pad = 1, I.mx = 640; Idle(); T(!O.act); W.red = 1; T(Tap(EDE_K_PA) == EDE_O_NOPUT); W.red = 0; Idle(); T(Tap(EDE_K_PA) == EDE_O_PUT);
    // ... taken up again it is held like the others: by the button
    I.pad = 0, I.hover = 1, I.mx = 100; Idle(); On(EDE_K_ML); Idle(); I.mx = 120; Idle(); T(S.st == EDE_HELD && !S.carry); Off(EDE_K_ML); Idle(); T(O.act & EDE_O_PUT);
    // whole degrees: the same turn at every frame rate, nothing is lost and nothing gained
    for (i = 0; i < 3; ++i) { static const int kHz[3] = { 30, 144, 500 }; float a0 = 0, rest = 0; for (k = 0; k < kHz[i] / 2; ++k) a0 = EdeTurnWhole(a0 + rest + EDE_TURN_S / kHz[i], &rest); T(NR(a0, EDE_TURN_S / 2, 0.02) && fabsf(rest) <= 0.5f * EDE_PI / 180 + 1e-5f && NR(a0 * 180 / EDE_PI, floor(a0 * 180 / EDE_PI + 0.5), 1e-3)); }
    // the ring and the line: along the floor, 0 looks along +z, a quarter turn along +x
    { const float p[3] = { 10, 100, 20 }; float q[3]; EdeRingAt(p, 50, 0, q); T(NR(q[0], 10, 1e-3) && NR(q[1], 97, 1e-3) && NR(q[2], 70, 1e-3)); EdeRingAt(p, 50, EDE_PI / 2, q); T(NR(q[0], 60, 1e-3) && NR(q[2], 20, 1e-3)); }
    // the warnings: near a door (over its own floor only), the fifth enemy at once; none for a pickup or one of the game's own
    { static EdThing w[9]; float p[3] = { 0, 0, 0 }; memset(w, 0, sizeof w); w[0].kind = ED_K_DOOR, w[0].flags = ED_F_PLACED, w[0].place[0] = 390; for (i = 1; i < 6; ++i) w[i].kind = ED_K_ENEMY, w[i].flags = ED_F_NEW | ED_F_PLACED;
      T(EdeNewWarn(w, 5, 1, p) == EDE_W_DOOR); w[0].place[1] = 500; T(!EdeNewWarn(w, 5, 1, p)); w[0].place[1] = 0, w[0].place[2] = 200; T(!EdeNewWarn(w, 5, 1, p)); w[0].place[2] = 0, w[0].flags = 0; T(!EdeNewWarn(w, 5, 1, p)); T(EdeNewWarn(w, 6, 1, p) == EDE_W_MANY); w[5].flags |= ED_F_NOTNOW; T(!EdeNewWarn(w, 6, 1, p)); w[5].flags = 0; T(!EdeNewWarn(w, 6, 1, p) && !EdeNewWarn(w, 6, 5, p)); w[0].flags = ED_F_PLACED, w[1].kind = ED_K_PICKUP; T(!EdeNewWarn(w, 6, 1, p));
      for (i = 0; i < NTH_KINDS; ++i) { w[1].kind = ED_K_ENEMY, w[1].type = kNthKinds[i].type, w[1].variant = kNthKinds[i].look; T(EdeKindSize(&w[1]) >= 30 && EdeKindSize(&w[1]) <= 100); } w[1].kind = ED_K_PICKUP; T(EdeKindSize(&w[1]) < 30); }
    // 15 degrees
    T(NR(EdeTurnSnap(0, 1), EDE_SNAP, 1e-5) && NR(EdeTurnSnap(0.1f, 1), EDE_SNAP, 1e-5) && NR(EdeTurnSnap(0.1f, -1), 0, 1e-5) && NR(EdeTurnSnap(EDE_SNAP, -1), 0, 1e-5) && NR(EdeTurnSnap(3.1f, 1), EDE_PI, 1e-4)); T(NR(EdeWrap(7), 7 - 2 * EDE_PI, 1e-5) && EdeWrap((float)sqrt(-1.0)) == 0);
    for (i = 0; i < 24; ++i) { static float a; a = EdeTurnSnap(a, 1); if (i == 23) T(NR(a, 0, 1e-3)); }
    // the rays: at most eight a frame, everybody has a turn, none for what is not on the screen
    memset(m, 0, sizeof m); for (i = 0; i < 20; ++i) m[i].on = i != 7; for (i = 0; i < 3; ++i) { const int g = EdeRayTurn(m, 20, &at, EDE_RAYS, idx); T(g <= 8); for (k = 0; k < g; ++k) ++seen[idx[k]]; } for (i = 0; i < 20; ++i) T(i == 7 ? !seen[i] : seen[i] >= 1); T(EdeRayTurn(m, 0, &at, 8, idx) == 0);
    // a held direction: as often in two seconds at every rate
    { int cnt[3]; for (k = 0; k < 3; ++k) { const int hz = 30 << k; memset(&r, 0, sizeof r), cnt[k] = EdeRepStep(&r, 1, 1, 0, &big); for (i = 0; i < hz; ++i) cnt[k] += EdeRepStep(&r, 1, 0, 1.0f / hz, &big); } T(cnt[0] == cnt[1] && cnt[1] == cnt[2] && cnt[0] > 5); } memset(&r, 0, sizeof r); T(!EdeRepStep(&r, 1, 0, 1, &big));
    // the body: root and bones from the kept ones; marks cleared where the bone has its own numbers, carried where it has not; back = the same bytes
    {
        EdeBone w[4], root, b[3]; const float p[3] = { 10, 20, 30 }, turn = 1.5707963f;
        memset(w, 0, sizeof w); for (i = 0; i < 4; ++i) w[i].rot[3] = w[i].wrot[3] = 1, w[i].flags = 0x11E; w[0].pos[0] = 100; w[2].flags = EDE_BF_ROT | EDE_BF_WPOS, w[2].wpos[0] = 100, w[2].wpos[1] = 5, w[2].wpos[2] = 50; w[3].flags = EDE_BF_POS | EDE_BF_WROT;
        for (k = 0; k < 3; ++k) EdeBodyPose(w, 3, &root, b, p, &turn);         // (three times: nothing adds up)
        T(root.pos[0] == 10 && root.pos[1] == 20 && root.pos[2] == 30 && NR(root.rot[1], 0.70710678, 1e-5) && root.flags == 0x106); T(b[0].flags == 0x106);
        T(NR(b[1].wpos[0], 60, 1e-3) && NR(b[1].wpos[1], 25, 1e-3) && NR(b[1].wpos[2], 30, 1e-3) && (b[1].flags & EDE_BF_WPOS)); T(NR(b[2].wrot[1], 0.70710678, 1e-5) && (b[2].flags & EDE_BF_WROT));
        EdeBodyPose(w, 3, &root, b, p, NULL); T(root.rot[1] == 0 && b[1].wpos[0] == 10 && b[1].wpos[2] == 80);
    }
}

// ---- v3.114.0 A1: the ring, and the letters of a name
static void CamAt(EdeLens *l, float yaw, float pitch, const float *eye) { static const float c[2] = { 960, 540 }, r[2] = { 1360, 540 }, d[2] = { 960, 940 }; EdeCam k; float m[16] = { 0 }; memset(&k, 0, sizeof k); k.yaw = yaw, k.pitch = pitch, memcpy(k.pos, eye, sizeof k.pos); EdeCamMat(&k, m); EdeLensOf(l, m, c, r, d, 0.25f); }  // (1600 pixels for one)
static int OnPic(const EdeLens *l, const float *p, float *x, float *y) { const float *m = l->m; float v[3], a, b, z; int k; for (k = 0; k < 3; ++k) v[k] = p[k] - m[12 + k]; a = v[0] * m[0] + v[1] * m[1] + v[2] * m[2], b = v[0] * m[4] + v[1] * m[5] + v[2] * m[6], z = v[0] * m[8] + v[1] * m[9] + v[2] * m[10]; *x = l->cx + a / z * l->kx, *y = l->cy + b / z * l->ky; return z > 1; }
static void PureRing(void)
{
    int i, k;
    // taken at once, turned while the button is down, put down when it goes up; a sign under the pointer wins, the window too; nothing chosen: no ring
    New(); S.sel = 1, S.st = EDE_CHOSEN; I.ring = 1, I.mx = 100; Idle(); T(!O.act); On(EDE_K_ML); Idle(); T(S.st == EDE_HELD && S.ring && O.act == EDE_O_GRAB && O.fresh); Idle(); T(O.act == EDE_O_SPIN && !O.snap && !O.fresh); On(EDE_K_CTRL); Idle(); T(O.act == EDE_O_SPIN && O.snap); Off(EDE_K_CTRL); Off(EDE_K_ML); Idle(); T(O.act == EDE_O_PUT && S.st == EDE_CHOSEN && S.sel == 1 && !S.ring);
    New(); S.sel = 1, S.st = EDE_CHOSEN; I.ring = 1, I.hover = 2; On(EDE_K_ML); Idle(); T(S.sel == 2 && S.st == EDE_CHOSEN && !S.ring); New(); S.sel = 1, S.st = EDE_CHOSEN; I.ring = 1, I.hover = 1; On(EDE_K_ML); Idle(); I.mx = 20; Idle(); T(S.st == EDE_HELD && !S.ring);
    New(); S.sel = 1, S.st = EDE_CHOSEN; I.ring = 1, I.row = -2; On(EDE_K_ML); Idle(); T(S.st == EDE_CHOSEN); New(); I.ring = 1; On(EDE_K_ML); Idle(); T(S.st == EDE_LOOK); New(); S.sel = 1, S.st = EDE_PANEL; I.ring = 1; On(EDE_K_ML); Idle(); T(S.st == EDE_HELD && S.ring);
    // one that cannot be moved can still be turned; Esc, B, the right button, another window: back, and there was nothing to ask about
    for (i = 0; i < 4; ++i) { New(); S.sel = 5, S.st = EDE_CHOSEN; I.ring = 1; On(EDE_K_ML); Idle(); T(S.st == EDE_HELD); S.dirty = 1; if (i == 3) I.away = 1; else On(i == 0 ? EDE_K_ESC : i == 1 ? EDE_K_PB : EDE_K_MR); I.dx = 0.5f; Idle(); T(O.act == EDE_O_CANCEL && !S.dirty && S.st == EDE_CHOSEN && !S.ring && O.yaw == 0);
        if (i == 2) { I.ring = 0, I.dx = 0.5f; Idle(); T(!O.act && O.yaw == 0); Off(EDE_K_MR); Idle(); On(EDE_K_MR); I.dx = 0.5f; Idle(); T(O.yaw == 0.5f); } }
    // the arrow keys do not move it meanwhile
    New(); S.sel = 1, S.st = EDE_CHOSEN; I.ring = 1; On(EDE_K_ML); Idle(); T(!(Tap(EDE_K_AU) & EDE_O_MOVE));
    // the band: at least ten pixels, scaled; the inside is free; the tip counts
    { float s[EDE_RING_PT][2]; int ok[EDE_RING_PT]; for (k = 0; k < EDE_RING; ++k) s[k][0] = 100 * cosf(k * 2 * EDE_PI / EDE_RING), s[k][1] = 100 * sinf(k * 2 * EDE_PI / EDE_RING); s[EDE_RING][0] = s[EDE_RING][1] = 0, s[EDE_RING + 1][0] = 160, s[EDE_RING + 1][1] = 0; for (k = 0; k < EDE_RING_PT; ++k) ok[k] = 1;
      T(2 * EDE_RING_BAND >= 10); T(EdeRingHit(s, ok, 0, 107, EDE_RING_BAND) && EdeRingHit(s, ok, 0, 93, EDE_RING_BAND) && EdeRingHit(s, ok, 0, -104, EDE_RING_BAND) && !EdeRingHit(s, ok, 0, 110, EDE_RING_BAND) && !EdeRingHit(s, ok, 0, 0, EDE_RING_BAND) && !EdeRingHit(s, ok, 60, 0, EDE_RING_BAND)); T(EdeRingHit(s, ok, 150, 5, EDE_RING_BAND) && EdeRingHit(s, ok, 0, 114, 2 * EDE_RING_BAND));
      for (k = 0; k < EDE_RING_PT; ++k) ok[k] = 0; T(!EdeRingHit(s, ok, 0, 100, EDE_RING_BAND)); }
    T(EdeRingSize(78, 400, 1600, 1) == 78 && NR(EdeRingSize(78, 8000, 1600, 1) * 1600 / 8000, EDE_RING_LEAST, 0.01) && NR(EdeRingSize(26, 4000, 3200, 2) * 3200 / 4000, 2 * EDE_RING_LEAST, 0.01)); T(EDE_RING_LEAST - EDE_RING_BAND > 26);  // (clear of its sign)
    // round the foot: the turn is what the pointer went round it, from every side, wherever the ring was taken; two rounds are two rounds
    for (i = 0; i < 4; ++i) { EdeLens l; EdeSpin q; const float yaw = 1.5f * i, foot[3] = { 100, 0, 50 }; float eye[3], g[3], x, y, a = 0, sum = 0, worst = 0; eye[0] = foot[0] - sinf(yaw) * 500, eye[1] = -400, eye[2] = foot[2] - cosf(yaw) * 500; CamAt(&l, yaw, 0.67f, eye); memset(&q, 0, sizeof q);
        for (k = 0; k <= 100; ++k) { const float s0 = sum; a = 0.7f * i + k * 4 * EDE_PI / 100; g[0] = foot[0] + sinf(a) * 80, g[1] = 0, g[2] = foot[2] + cosf(a) * 80; T(OnPic(&l, g, &x, &y)); sum = EdeSpinStep(&q, &l, foot, 78, 200, x, y); if (fabsf(sum - s0) > worst) worst = fabsf(sum - s0); T(k || sum == 0); } T(NR(sum, 4 * EDE_PI, 0.01) && worst < 0.14f && q.on == 1); }
    // over the foot itself nothing turns, and coming out on the other side does not throw it round
    { EdeLens l; EdeSpin q = { 0 }; const float foot[3] = { 0, 0, 0 }, eye[3] = { 0, -500, -300 }; float g[3] = { 0, 0, 0 }, x, y, sum = 0; CamAt(&l, 0, 1.03f, eye); for (k = -20; k <= 20; ++k) { g[0] = 4.0f * k; OnPic(&l, g, &x, &y); sum = EdeSpinStep(&q, &l, foot, 78, 200, x, y); T(NR(sum, 0, 0.01)); } }
    // flat, the foot behind the camera, the pointer over the horizon: by the way sideways, the near side goes along; no jump where one way of measuring takes over from the other
    { EdeLens l; EdeSpin q = { 0 }; const float foot[3] = { 0, 0, 0 }, low[3] = { 0, -20, -500 }, past[3] = { 0, -300, 200 }, high[3] = { 0, -200, -500 }; float sum, s0; CamAt(&l, 0, 0, low); T(EdeSpinStep(&q, &l, foot, 78, 200, 900, 620) == 0); T(NR(EdeSpinStep(&q, &l, foot, 78, 200, 1000, 620), -0.5, 1e-4) && q.on == 2 && NR(EdeSpinStep(&q, &l, foot, 78, 200, 1000, 300), -0.5, 1e-4) && q.on == 2);
      memset(&q, 0, sizeof q); CamAt(&l, 0, 0.3f, past); EdeSpinStep(&q, &l, foot, 78, 200, 900, 800); T(NR(EdeSpinStep(&q, &l, foot, 78, 200, 800, 800), 0.5, 1e-4) && q.on == 2);
      memset(&q, 0, sizeof q); CamAt(&l, 0, 0, high); for (k = 0, sum = s0 = 0; k < 60; ++k, s0 = sum) { sum = EdeSpinStep(&q, &l, foot, 78, 200, 1000, 900.0f - 10 * k); T(EdeFinite(sum) && fabsf(sum - s0) < 0.5f); } T(q.on == 2); l.ok = 0; T(EdeFinite(EdeSpinStep(&q, &l, foot, 78, 0, 1000, 200))); }
    // the near side of the ring follows the pointer in both ways of measuring
    { EdeLens l; EdeSpin q = { 0 }; const float foot[3] = { 0, 0, 0 }, eye[3] = { 0, -400, -500 }; float g[3] = { 0, 0, -78 }, x, y; CamAt(&l, 0, 0.67f, eye); OnPic(&l, g, &x, &y); EdeSpinStep(&q, &l, foot, 78, 200, x, y); T(EdeSpinStep(&q, &l, foot, 78, 200, x + 20, y) < -0.05f && q.on == 1); }
    T(NR(EdeTurnStep(0.12f), 0, 1e-5) && NR(EdeTurnStep(0.14f), EDE_SNAP, 1e-5) && NR(EdeTurnStep(-0.14f), -EDE_SNAP, 1e-5) && NR(fabsf(EdeTurnStep(3.12f)), EDE_PI, 1e-4));
    // the name: what is taken comes out of EdsSafeName as it went in, for every letter; what it changes is refused
    for (i = 1; i < 256; ++i) { char in[8] = { 'a', (char)i, 'b' }, u[24], o[EDS_NAME_BYTES + 1], back[24]; EdeNameUtf8(in, u, sizeof u); if (EdeNameTakes("a", 1, i)) { T(EdsSafeName(u, o) && !strcmp(u, o)); EdeNameShown(u, back, sizeof back); T(!strcmp(in, back)); } else if (i < 0x80) T(!EdsSafeName(u, o) || strcmp(u, o)); if (i < 0x80 && EdeNameTakes("", 0, i)) { u[0] = (char)i, u[1] = 'b', u[2] = 0; T(EdsSafeName(u, o) && !strcmp(u, o)); } }
    T(!EdeNameTakes("a ", 2, ' ') && !EdeNameTakes("", 0, '.') && EdeNameTakes("a", 1, 0xE9) && !EdeNameTakes("a", 1, 0xFFFF)); { char in[33], u[80], o[EDS_NAME_BYTES + 1]; memset(in, 0xE9, 32), in[32] = 0; EdeNameUtf8(in, u, sizeof u); T(strlen(u) == 64 && EdsSafeName(u, o) && !strcmp(u, o)); T(!EdeNameTakes(in, 32, 'a')); } { char o[8]; EdeNameShown("\xE2\x82\xAC" "a", o, sizeof o); T(!strcmp(o, "?a")); }
    // the two windows: Enter, Esc, A, B, a click on the lines; the state behind them comes back; another window: nothing is saved
    for (i = 0; i < 7; ++i) { static const unsigned kW[7] = { EDE_O_NAMEOK, EDE_O_NAMENO, EDE_O_NAMEOK, EDE_O_NAMENO, EDE_O_NAMEOK, EDE_O_NAMENO, EDE_O_NAMENO }; New(); S.st = EDE_NAME, S.back = EDE_PANEL, S.sel = 1; Idle(); T(!O.act); if (i < 2) I.typed = 1 + i; else if (i == 2) On(EDE_K_PA); else if (i == 3) On(EDE_K_PB); else if (i == 6) I.away = 1; else On(EDE_K_ML), I.row = i == 4 ? EDE_NAME_SAVE : EDE_NAME_NOT; Idle(); T(O.act == kW[i] && S.st == (kW[i] == EDE_O_NAMEOK ? EDE_NAME : EDE_PANEL)); }
    New(); S.st = EDE_NAME; I.row = EDE_NAME_LINE; T(!Tap(EDE_K_ML)); I.row = -1; T(!Tap(EDE_K_ML) && !Tap(EDE_K_F5) && !Tap(EDE_K_PX)); On(EDE_K_FWD); Idle(); T(O.flyAhead == 0);
    New(); S.st = EDE_OURS, S.back = EDE_PANEL; T(Tap(EDE_K_ENTER) == EDE_O_ADDTO); Tap(EDE_K_PD); T(S.ask == EDE_OURS_OTHER && Tap(EDE_K_PA) == EDE_O_RENAME); I.row = 0; T(Tap(EDE_K_ML) == EDE_O_ADDTO); I.row = -1; T(Tap(EDE_K_ESC) == EDE_O_NAMENO && S.st == EDE_PANEL); New(); S.st = EDE_OURS; I.row = -2; T(!Tap(EDE_K_ML));
}

// ================================================================ part 2: the real host in a made-up room: the floor y 0, a wall at x = 3000, both 8000 wide
static int g_corner; // v3.115.0 X3: a second wall, z = 1000, that looks along -z
static int g_views, g_rays, g_noFloor, g_viewFault; static float g_fov = 900, g_near;
static int __cdecl R_View(const float *m) { ++g_views; if (g_viewFault && !--g_viewFault) RaiseException(0xE0000009, 0, 0, NULL); memcpy((void *)0xFD5B00, m, 64), memcpy((void *)0xFD5AC0, m, 64); return 1; }
static int __cdecl R_Mat(float *m) { memcpy(m, (void *)0xFD5AC0, 64); return 1; }
static int __cdecl R_One(void) { return 1; } static int __cdecl R_Zero(void) { return 0; }
static int __cdecl R_Solid(const float *p) { return p[0] > 3000; }
static int __cdecl R_Box(float *b) { b[0] = 4000, b[1] = 100, b[2] = 4000, b[4] = -4000, b[5] = -1000, b[6] = -4000; return 1; }
static int __cdecl R_Line(const float *l, float *pl)
{
    float best = 2; ++g_rays;
    if (l[5] > 0 && l[1] <= 0 && !g_noFloor) best = -l[1] / (l[5] - l[1]), pl[0] = pl[2] = 0, pl[1] = -1, pl[3] = 0;
    if (l[4] > 3000 && l[0] < 3000 && (3000 - l[0]) / (l[4] - l[0]) < best) best = (3000 - l[0]) / (l[4] - l[0]), pl[0] = -1, pl[1] = pl[2] = 0, pl[3] = 3000;
    if (g_corner && l[6] > 1000 && l[2] < 1000 && (1000 - l[2]) / (l[6] - l[2]) < best) best = (1000 - l[2]) / (l[6] - l[2]), pl[0] = pl[1] = 0, pl[2] = -1, pl[3] = 1000;
    g_near = best; return best <= 1;
}
static int __cdecl R_Hit(const float *l, const float *pl, float *h) { int k; (void)pl; for (k = 0; k < 3; ++k) h[k] = l[k] + (l[4 + k] - l[k]) * g_near; return 1; }
static int SsMonTest(void *ctx, float *c) { (void)ctx; return c[0] > 2900 ? SSW_WALL : c[0] > 2800 ? SSW_BODY : SSW_OK; }
static int SpProject(const float *p, const Viewport8 *vp, float *px, float *py, float *pz)
{
    const float *m = g_spM; float v[3], x, y, z; int k; (void)pz;
    for (k = 0; k < 3; ++k) v[k] = p[k] - m[12 + k];
    x = v[0] * m[0] + v[1] * m[1] + v[2] * m[2], y = v[0] * m[4] + v[1] * m[5] + v[2] * m[6], z = v[0] * m[8] + v[1] * m[9] + v[2] * m[10];
    g_spO[3] = z; if (z <= 1) return 0;
    *px = vp->w * 0.5f + x / z * g_fov * vp->h / 720, *py = vp->h * 0.5f + y / z * g_fov * vp->h / 720; return 1;
}
static int LoadExe(const char *path)  // the room tables only
{
    static BYTE f[8 << 20]; FILE *h = fopen(path, "rb"); size_t got; DWORD pe, i, va; const BYTE *s;
    if (!h) return 0;
    got = fread(f, 1, sizeof f, h), fclose(h); pe = *(DWORD *)(f + 0x3C);
    for (i = 0; i < *(WORD *)(f + pe + 6); ++i) {
        s = f + pe + 24 + *(WORD *)(f + pe + 20) + 40 * i;
        for (va = 0; va < *(DWORD *)(s + 16); ++va) {
            const DWORD a = 0x400000 + *(DWORD *)(s + 12) + va;
            if (((a >= 0x5B8000 && a < 0x5BB000) || (a >= 0x615300 && a < 0x615600) || (a >= 0x62BE00 && a < 0x695000)) && *(DWORD *)(s + 20) + va < got) *(BYTE *)(ULONG_PTR)a = f[*(DWORD *)(s + 20) + va];
        }
    }
    return 1;
}
static struct { EdeBone root; BYTE rest[0x100]; } g_model; static DWORD g_skel[0x44 / 4]; static EdeBone g_bone[8], g_keepB[9]; static BYTE g_task[0x420]; static int g_dog = -1; static float g_baseM[16];
static void Body(void)
{
    BYTE *rec = (BYTE *)0x1093AF0 + 0xB0 * 3; int i;
    memset((void *)0x1093AF0, 0, 0xB0 * 8), memset(&g_model, 0, sizeof g_model), memset(g_bone, 0, sizeof g_bone);
    for (i = 0; i < 8; ++i) g_bone[i].flags = 0x1E, g_bone[i].wpos[0] = 5.0f * i, g_bone[i].rot[3] = g_bone[i].wrot[3] = 1, g_bone[i].parent = 1; g_model.root.flags = 0x1E, g_model.root.rot[3] = 1, g_model.root.pos[0] = 77;
    g_skel[4] = (DWORD)(ULONG_PTR)g_bone, g_skel[5] = 8, g_skel[7] = (DWORD)(ULONG_PTR)&g_model; *(void **)((BYTE *)&g_model + 0xE0) = g_skel;
    *(void **)(rec + 0x10) = g_task, *(void **)(rec + 0x14) = &g_model, *(DWORD *)(rec + 0x2C) = 2u << 24 | 4u << 16 | (g_dog >= 0 ? g_edeThing[g_dog].n : 0); M(0x10A0930) = 8;
    memcpy(g_keepB, &g_model.root, sizeof(EdeBone)), memcpy(g_keepB + 1, g_bone, sizeof g_bone);
}
static int BodyKept(void) { return !memcmp(g_keepB, &g_model.root, sizeof(EdeBone)) && !memcmp(g_keepB + 1, g_bone, sizeof g_bone); }
static int ViewKept(void) { return !memcmp((void *)0xFD5B00, g_baseM, 64); }
static void Room(void)     // in play at 2:4, the camera 800 before the dog
{
    float *m = (float *)0xFD5B00; int i;
    Fresh(); g_mfKey = 1, g_photoOnly = 0, g_mfLiveFault = 0, g_w = 1280, g_h = 720, g_mhSize = 0, g_noFloor = 0, M(0xFD5A90) = 2, M(0xFD5A94) = 4, M(0x1084350) = 0, g_camLastM = (float *)0x10843B0, g_camHooked = 1;
    memset(m, 0, 64), m[0] = m[5] = m[10] = 1, m[12] = m[14] = 0, m[13] = -150;
    if (g_dog >= 0) m[12] = g_edeThing[g_dog].place[0], m[14] = g_edeThing[g_dog].place[2] - 800, m[13] = g_edeThing[g_dog].place[1] - 300;
    m[15] = 1; memcpy((void *)0xFD5AC0, m, 64), memcpy(g_baseM, m, 64);
    for (i = 0; i < ED_ROOM_MAX; ++i) g_edeMark[i].hidden = 0;
    EdcReset(&g_edeChanges), g_edeInited = 0; Body(); Keep(); g_mxNow = 300, g_myNow = 300;
}
static void OpenEd(void) { F8(2); Tick(20); T(Up() && MfLive() && !g_edeOn && EdeRowWhy() == NULL); T(EdeOpen() == 1 && g_edeOn); Tick(2); }
static void At(float x, float y) { g_mxNow = x, g_myNow = y; }
static void HoldDog(void) { At(g_edeMark[g_dog].x, g_edeMark[g_dog].y); Tick(2); g_mlNow = 1; Tick(2); T(g_edeSt.st == EDE_CHOSEN && g_edeSt.sel == g_dog); At(g_mxNow + 60, g_myNow + 10); Tick(3); T(g_edeSt.st == EDE_HELD); T(!BodyKept()); }
static void KeyTap(int dik) { Key(dik, 1), Tick(1), Key(dik, 0), Tick(1); }
static int g_lateEnd; static int __cdecl R_Leave(void) { if (g_edeOn || g_edeBodyN) ++g_lateEnd; return ((int(__cdecl *)(void))G_Leave)(); }  // when the game goes on, the editor has put everything back
static void Host(const char *exe)
{
    int i, k, v; float a[3], b[3];
    if ((DWORD)(ULONG_PTR)g_arena > 0x41E9C0) { ++bad, printf("FAIL: the block lies at %p: choose another /BASE in build_editor_test.cmd\n", g_arena); return; }
    if (!LoadExe(exe)) { ++bad, printf("FAIL: %s cannot be read\n", exe); return; }
    Jump(0x4F7080, R_View), Jump(0x55BF50, R_Mat), Jump(0x561CA0, R_One), Jump(0x561CB0, R_Solid), Jump(0x561CD0, R_Line), Jump(0x41E9C0 + 0, R_Hit), Jump(0x561A70, R_Box), Jump(0x4FC830, R_Zero), Jump(0x4F8E60, R_Leave);
    // which thing: the first enemy of 2:4 that may be moved
    Room(); g_views = g_rays = 0; Tick(50); T(!g_views && !g_rays); F8(2); Tick(20); T(!g_views && !g_rays); T(EdeOpen()); Tick(2); T(g_edeN > 5);
    for (i = 0; i < g_edeN && !(g_edeThing[i].kind == ED_K_ENEMY && g_edeMark[i].move && !(g_edeThing[i].flags & (ED_F_WALL | ED_F_CAREFUL))); ++i) {} T(i < g_edeN); if (i == g_edeN) return; g_dog = i;
    KeyTap(1); Tick(8); T(!MfOpen() && !g_edeOn && Play());
    printf("room 2:4: %d things, thing %d (%s) at %.0f %.0f %.0f\n", g_edeN, g_dog, g_edeThing[g_dog].name, g_edeThing[g_dog].place[0], g_edeThing[g_dog].place[1], g_edeThing[g_dog].place[2]);
    // the made-up floor lies at the dog's own height
    if (g_edeThing[g_dog].place[1] != 0) printf("  (its floor is not 0: the holds below take it to 0)\n");
    // open: the view is the game's own to the byte, pushed once a frame; the game sees no key; flying moves it; F8 / Esc: all as before
    Room(); OpenEd(); T(ViewKept()); g_views = 0; Tick(10); T(g_views == 10 && ViewKept()); g_rays = 0; Tick(1); T(g_rays <= EDE_RAYS); T(!g_seenHeld && !g_seenLetGo);
    k = g_draws; Tick(5); T(g_draws == k + 5 && g_lostN == 0); Key(0x11, 1); Tick(30); Key(0x11, 0); Tick(1); T(((float *)0xFD5B00)[14] > g_baseM[14] + 300); T(!ViewKept()); T(g_camLastM == (float *)0x10843B0 && g_camHooked == 1);
    KeyTap(1); Tick(8); T(!MfOpen() && Play() && ViewKept() && Kept()); g_views = 0; Tick(20); T(!g_views && g_seenHeld);
    // the right mouse button turns the view, the wheel sets the speed
    Room(); OpenEd(); M(0x5FF268 + 40) = 1; Tick(2); { volatile int *mo = (volatile int *)0x5FF268; mo[2] = 200; g_mxNow += 5; Tick(1); g_mxNow += 5; Tick(1); mo[2] = 0; } T(g_edeCam.yaw > 0.1f); M(0x5FF268 + 40) = 0; KeyTap(1); Tick(8); T(ViewKept());
    // all undone: no question; the light: B goes round its four steps and changes nothing else
    Room(); OpenEd(); HoldDog(); g_mlNow = 0; Tick(3); T(g_edeSt.dirty == 1); Key(0x1D, 1), g_keyVk['Z'] = 1, Tick(1), Key(0x1D, 0), g_keyVk['Z'] = 0, Tick(1); T(!g_edeSt.dirty && BodyKept());
    for (k = 1; k < 6; ++k) { g_keyVk['B'] = 1, Tick(2), g_keyVk['B'] = 0, Tick(1); T(g_edeLight == (k & 3) && !g_edeSt.dirty && g_edeSt.st == EDE_CHOSEN && ViewKept()); } g_edeLight = 0; Key(0x11, 1); Tick(30); Key(0x11, 0); Tick(1); T(!ViewKept()); g_keyVk['H'] = 1, Tick(2), g_keyVk['H'] = 0, Tick(120); for (i = 0; i < 3; ++i) T(fabsf(((float *)0xFD5B00)[12 + i] - g_baseM[12 + i]) < 0.1f);
    KeyTap(1), KeyTap(1); Tick(8); T(!MfOpen() && !g_edeOn && BodyKept() && ViewKept());
    // nothing under it in the game either: it moves at its own height, by the arrows and by a drag; a tight corner refuses nothing
    Room(); OpenEd(); g_noFloor = 1; EdePlace(g_dog, a); g_edeSt.sel = g_dog, g_edeSt.st = EDE_CHOSEN, EdeFresh(); T(EdeHangs(g_dog)); KeyTap(0xCD); EdePlace(g_dog, b); T(b[1] == a[1] && NR(b[0] - a[0], EDE_TAP, 0.01) && !g_edeRed); g_noFloor = 0; T(EdeHangs(g_dog));
    { float q[3] = { 2850, 0, 0 }, y = 5; T(EdeFloorAt(g_dog, q, &y) == 0 && fabsf(y) < 1); q[0] = 2950; T(EdeFloorAt(g_dog, q, &y) == EDE_T_WALL); }
    T(EdcUndo(&g_edeChanges)); EdeDone(); KeyTap(1), KeyTap(1); Tick(8); T(!MfOpen() && BodyKept() && ViewKept()); Room(); OpenEd(); T(!EdeHangs(g_dog));
    {   // a floor is wanted: under it, or up to 200 over it (rounded ground); a thing on a wall asks for none
        float q[3] = { 0, 100, 0 }, y = 5; T(EdeFloorAt(g_dog, q, &y) == 0 && fabsf(y) < 1); q[1] = 300; T(EdeFloorAt(g_dog, q, &y) == EDE_T_NOFLOOR); q[1] = 0, g_noFloor = 1; T(EdeFloorAt(g_dog, q, &y) == EDE_T_NOFLOOR); g_noFloor = 0;
        g_edeThing[g_dog].flags |= ED_F_WALL; T(EdeHangs(g_dog)); g_edeThing[g_dog].flags &= ~ED_F_WALL; T(!EdeHangs(g_dog)); }
    KeyTap(1); Tick(8); T(!MfOpen());
    // taken away: its body is far under the room, back with the undo; a pickup is called after what it holds now
    Room(); OpenEd(); { EdeOut o, more; char nm[16]; int at; memset(&o, 0, sizeof o), memset(&more, 0, sizeof more); g_edeSt.sel = g_dog, g_edeSt.st = EDE_CHOSEN, EdeFresh();
        for (at = 0; at < g_edeRows && g_edeRow[at].id != EDP_ID_AWAY; ++at) {} T(at < g_edeRows && !EdeGone(g_dog)); o.row = at; EdeRowDo(&o, 1, &more); T(EdeGone(g_dog) && g_edeSt.dirty && g_model.root.pos[1] == 60000.0f && !BodyKept());
        Tick(3); T(g_model.root.pos[1] == 60000.0f); EdeRowDo(&o, 1, &more); T(!EdeGone(g_dog) && BodyKept()); T(!strcmp(EdeName(g_dog, nm), g_edeThing[g_dog].name)); T(EdcUndo(&g_edeChanges)); EdeDone(); T(EdeGone(g_dog)); T(EdcUndo(&g_edeChanges)); EdeDone(); T(!g_edeSt.dirty && BodyKept()); }
    KeyTap(1), KeyTap(1); Tick(8); T(!MfOpen() && !g_edeOn && BodyKept() && ViewKept());
    // a drag: the body follows, the list has it, undo brings both back
    Room(); OpenEd(); T(g_edeMark[g_dog].on); HoldDog(); T(EdcNow(&g_edeChanges, g_edeThing[g_dog].placeVa, NULL)); T(fabsf(g_model.root.pos[1]) < 0.1f + fabsf(g_edeLift)); T(g_model.root.pos[0] == g_edeAt[0]);
    At(g_mxNow + 15, g_myNow), Tick(1), At(g_mxNow + 15, g_myNow + 5), Tick(1);
    g_mlNow = 0; Tick(3); T(g_edeSt.st == EDE_CHOSEN && g_edeMark[g_dog].changed && g_edeSt.dirty); EdePlace(g_dog, a); T(a[0] == g_model.root.pos[0] && a[2] == g_model.root.pos[2] && !BodyKept());
    T(fabsf(g_edeFoot[g_dog][0] - g_edeGrabX - g_mxNow) < 2.0f && fabsf(g_edeFoot[g_dog][1] - g_edeGrabY - g_myNow) < 2.0f);   // it lies where the pointer let it go
    Key(0x1D, 1), g_keyVk['Z'] = 1, Tick(1), Key(0x1D, 0), g_keyVk['Z'] = 0, Tick(1); T(BodyKept() && !g_edeMark[g_dog].changed && !EdcNow(&g_edeChanges, g_edeThing[g_dog].placeVa, NULL));   // the whole drag was one step
    Key(0x1D, 1), g_keyVk['Y'] = 1, Tick(1), Key(0x1D, 0), g_keyVk['Y'] = 0, Tick(1); T(!BodyKept()); EdePlace(g_dog, b); T(a[0] == b[0] && a[2] == b[2]);
    // it asks; "Keep them" keeps the list and gives the body back; the next opening shows it again; "Throw them away" takes it back
    g_keyVk[VK_F8] = 1, Tick(1), g_keyVk[VK_F8] = 0, Tick(1); T(g_edeSt.st == EDE_ASK && MfOpen()); KeyTap(0x1C); Tick(8); T(!MfOpen() && Play() && BodyKept() && ViewKept()); T(EdcNow(&g_edeChanges, g_edeThing[g_dog].placeVa, NULL));
    OpenEd(); T(!BodyKept() && !g_edeSt.dirty); KeyTap(0xD0); T(g_edeSt.st == EDE_LOOK); KeyTap(1); Tick(8); T(!MfOpen() && BodyKept());   // (nothing new: no question)
    OpenEd(); EdePlace(g_dog, a); At(g_edeMark[g_dog].x, g_edeMark[g_dog].y); Tick(2); g_mlNow = 1; Tick(2); g_mlNow = 0; Tick(1); KeyTap(0xCD); EdePlace(g_dog, b); T(NR(b[0] - a[0], EDE_TAP, 0.01)); KeyTap(1); KeyTap(1); T(g_edeSt.st == EDE_ASK); KeyTap(0xD0); KeyTap(0x1C); Tick(8); T(!MfOpen() && BodyKept());
    { unsigned w; T(EdcNow(&g_edeChanges, g_edeThing[g_dog].placeVa, &w) && !memcmp(&w, &a[0], 4)); }
    // red: no floor, a wall: let go = back where it was, nothing in the list, no question
    for (i = 0; i < 2; ++i) {
        Room(); OpenEd(); HoldDog(); if (!i) g_noFloor = 1; else { float *q = (float *)0xFD5AC0; (void)q; g_edeCam.pos[0] = 2990 - 100, g_edeCam.moved = 1; Tick(1); At(1200, 500); }
        Tick(4); T(g_edeRed != NULL); g_mlNow = 0; Tick(2); T(g_edeSt.st == EDE_CHOSEN && !g_edeRed && BodyKept()); T(!EdcNow(&g_edeChanges, g_edeThing[g_dog].placeVa, NULL) && !g_edeSt.dirty); g_noFloor = 0; KeyTap(1), KeyTap(1); Tick(8); T(!MfOpen());
    }
    // every way out while it is held: the body, the view, the lists and the input are the game's again
    for (i = 0; i < 12; ++i) {
        static const char *const kWay[12] = { "Esc and leave", "F8, thrown away", "a queued row", "a fault in the world's draw", "a fault of the view", "a fault in the menu's frame", "a load", "a room change", "the title", "a movie", "a device loss, then Esc", "another window" };
        const int bad0 = bad;
        Room(); OpenEd(); HoldDog();
        switch (i) {
        case 0: KeyTap(1); T(BodyKept() && g_edeSt.st == EDE_CHOSEN); g_mlNow = 0; KeyTap(1); KeyTap(1); break;
        case 1: g_keyVk[VK_F8] = 1, Tick(1), g_keyVk[VK_F8] = 0, g_mlNow = 0, Tick(1); break;
        case 2: MfCloseSoon(), Tick(1); break;
        case 3: g_faultStep = 3, Tick(2); break;
        case 4: g_viewFault = 1, Tick(2); break;
        case 5: g_edeN = 0x7FFFFFF, Tick(1); g_edeN = 1; break;   // (its loops run out of the table)
        case 6: g_qsLoading = 1, Tick(1); T(!g_edeOn || BodyKept() || !MfLive()); Gone(0), Tick(2); T(!MfOpen()); g_qsLoading = 0, G_Hud(); break;
        case 7: M(0xFD5A94) = 7, memset(&g_model, 0x55, sizeof g_model); Tick(2); { const BYTE *q = (BYTE *)&g_model; for (k = 0; k < (int)sizeof g_model && q[k] == 0x55; ++k) {} T(k == (int)sizeof g_model); } M(0xFD5A94) = 4; memcpy(&g_model.root, g_keepB, sizeof(EdeBone)), memcpy(g_bone, g_keepB + 1, sizeof g_bone), memcpy((void *)0xFD5B00, g_baseM, 64); break;   // another room's memory is not touched
        case 8: M(0x1236D4C) = 3, Gone(0), Tick(2); T(!MfOpen()); M(0x1236D4C) = 6, G_Hud(); break;
        case 9: M(0xECB1B4) = 1, Gone(1), Tick(2); T(!MfOpen()); M(0xECB1B4) = 0, M(0xFD5C20) = 0, G_Hud(); break;
        case 10: MfDeviceReset(); g_now += 3000, Tick(4); T(g_edeOn && Up() && MfLive() && g_edeSt.st == EDE_HELD); KeyTap(1); T(BodyKept()); g_mlNow = 0; KeyTap(1); KeyTap(1); break;
        case 11: g_front = 0, Tick(3); T(g_edeOn && BodyKept()); g_mlNow = 0, Key(0x11, 1), Tick(3), g_front = 1, Tick(3); T(!g_edeCam.moved); Key(0x11, 0), Tick(2);  // (a key that went down over there does nothing here)
            KeyTap(1); KeyTap(1); break;
        }
        g_mlNow = 0; Tick(10); T(!g_edeOn && !g_edeBodyN && !MfOpen()); T(BodyKept()); T(ViewKept()); T(Kept() && LiveClean() && Play()); T(g_seenHeld && !g_mhMute.on);
        T(!EdcNow(&g_edeChanges, g_edeThing[g_dog].placeVa, NULL)); g_views = 0; Tick(5); T(!g_views);
        if (bad != bad0) printf("  ^ way out: %s\n", kWay[i]);
        g_mhOff = 0, g_mfLiveFault = 0;
    }
    T(!g_lateEnd);
    // the controller: the thing at the cross, hold, stick, triggers, put down; a second hold and B
    Room(); OpenEd(); g_edeCam.moved = 1, g_edeCam.pitch = atan2f(300 - 45, 800); g_rx = 1000; Tick(1); g_rx = 0; g_edeCam.yaw = 0; Tick(2); Pad(0, 1), Tick(1), Pad(0, 0), Tick(1); T(g_edeSt.sel == g_dog && g_edePad); Pad(2, 1), Tick(1), Pad(2, 0), Tick(1); T(g_edeSt.st == EDE_HELD);
    EdePlace(g_dog, a); g_omCapY = -1000; Tick(20); g_omCapY = 0; Tick(1); EdePlace(g_dog, b); T(b[2] > a[2] + 80 && NR(a[0], b[0], 0.5)); T(g_model.root.pos[2] == b[2]); Pad(7, 1), Tick(20), Pad(7, 0), Tick(1); EdePlace(g_dog, a); T(a[1] < b[1] - 80); g_omCapY = -1000, Tick(5), g_omCapY = 0, Tick(1); EdePlace(g_dog, b); T(NR(a[1], b[1], 0.5));   // (its height over the floor stays)
    Pad(5, 1), Tick(1), Pad(5, 0), Tick(1); Pad(0, 1), Tick(1), Pad(0, 0), Tick(1); T(g_edeSt.st == EDE_CHOSEN && !BodyKept()); EdePlace(g_dog, a); Pad(2, 1), Tick(1), Pad(2, 0); g_omCapX = 1000, Tick(10), g_omCapX = 0; Pad(1, 1), Tick(1), Pad(1, 0), Tick(1); EdePlace(g_dog, b); T(g_edeSt.st == EDE_CHOSEN && !memcmp(a, b, sizeof a));
    MfCloseSoon(), Tick(10); T(BodyKept() && ViewKept());
    // the pointer finds the floor point again in every shape of the picture and under every special filter nothing is lost of the drawing
    { static const float kW[5] = { 1280, 1024, 640, 3440, 1920 }, kH[5] = { 720, 768, 480, 1440, 1080 };
      for (i = 0; i < 5; ++i) for (v = 0; v < 7; ++v) {
        static const int kVis[7] = { HBT_STOCK, HBT_THERMAL, HBT_SPIRIT, HBT_NV, HBT_MONO, HBT_IR, HBT_SKETCH };
        Room(); g_w = kW[i], g_h = kH[i], g_vis = kVis[v], g_cells = v & 1; OpenEd(); T(g_edeLens.ok);
        if (g_edeThing[g_dog].place[1] == 0) { T(EdeUnderPointer(g_edeFoot[g_dog][0], g_edeFoot[g_dog][1], a) == 0); T(NR(a[0], g_edeThing[g_dog].place[0], 2) && NR(a[2], g_edeThing[g_dog].place[2], 2)); }
        g_edeSt.sel = g_dog, g_edeSt.st = EDE_PANEL, EdeFresh(); k = g_lostN; Tick(2); { EdeGeo g; T(EdeGeoNow(&g) && g.win.x > 0 && g.win.x + g.win.w < g_w && g.win.y + g.win.h < g_h); } g_edeSt.st = EDE_LIST, g_edeSt.item = 1, Tick(2); T(g_edeOn && g_lostN == k);
        { EdeGeo g; int d; T(EdeGeoNow(&g) && g.shown > 3 && g.win.y + g.win.h < g_h); T(EdeRowUnder(&g, g.win.x + 20, g.win.y + g.head + 1.5f * g.line, &d) == g.first + 1 && EdeRowUnder(&g, g.win.x - 5, g.win.y + 60, &d) == -1 && EdeRowUnder(&g, g.win.x + 20, g.win.y + 2, &d) == -2); }
        g_edeSt.st = EDE_LOOK, g_edeSt.sel = -1; MfCloseSoon(), Tick(10); T(!MfOpen()); } g_vis = HBT_STOCK, g_cells = 0; }
    // the panel: no second name, Enter goes on as Enter; a step of a row can be undone from there
    Room(); OpenEd(); g_edeSt.sel = g_dog, g_edeSt.st = EDE_CHOSEN, EdeFresh(); T(g_edeRows > 4 && strcmp(g_edeRow[0].name, g_edeThing[g_dog].name)); KeyTap(0x1C); T(g_edeSt.st == EDE_PANEL); for (i = 0; i < 9 && strcmp(g_edeRow[g_edeSt.focus].name, "Turn"); ++i) KeyTap(0xD0);
    T(i < 9); g_edeSt.dirty = 0; KeyTap(0xCD); T(EdcNow(&g_edeChanges, g_edeThing[g_dog].turnVa, NULL) && g_edeSt.dirty && !BodyKept()); Key(0x1D, 1), g_keyVk['Z'] = 1, Tick(1), Key(0x1D, 0), g_keyVk['Z'] = 0, Tick(1); T(BodyKept() && !EdcNow(&g_edeChanges, g_edeThing[g_dog].turnVa, NULL)); MfCloseSoon(), Tick(10);
    // v3.114.0 B1: Room 302: its last view was not the rig's and the rig's words are old: that is no scripted view; a look out of the window is
    Room(); M(0xFD5A90) = 1, M(0xFD5A94) = 1, M(0x1084350) = 1, g_camLastM = (float *)0x10834D0, g_asides = 0; F8(2); Tick(20); T(MfLive() && !EdeRowWhy()); g_view302 = 1; T(EdeRowWhy() && !EdeOpen() && !g_edeOn && !g_aside); g_view302 = 0;
    T(EdeOpen() == 1 && g_edeOn && g_edeStage == 1 && g_edeN > 90 && g_aside == 1); Tick(2); T(ViewKept()); Key(0x11, 1), Tick(20), Key(0x11, 0), Tick(1); T(g_edeOn && !ViewKept() && g_aside == 1); T(g_camLastM == (float *)0x10834D0);
    for (i = 0, v = 0; i < g_edeN; ++i) v += !g_edeMark[i].dim; T(v == 3); EdeEnd("test"); T(!g_edeOn && ViewKept() && !g_aside && g_asides == 1); MfCloseSoon(), Tick(10); T(ViewKept());
    // the grey row
    Room(); F8(2); Tick(20); T(!EdeRowWhy()); M(0xFD5A90) = 10; T(EdeRowWhy() && !EdeOpen() && !g_edeOn); M(0xFD5A90) = 2; M(0x1084350) = 1; T(EdeRowWhy() != NULL); M(0x1084350) = 0; g_camLastM = g_baseM; T(EdeRowWhy() != NULL); g_camLastM = (float *)0x10843B0; g_mhText = 1; T(EdeRowWhy() != NULL); g_mhText = 0; g_mfLiveFault = 1; T(EdeRowWhy() != NULL); g_mfLiveFault = 0; T(!EdeRowWhy());
    KeyTap(1); Tick(8); T(EdeRowWhy() != NULL);
    // a pack's words: the editor reads the game's own
    { PlcWord pw; unsigned x = 0; const unsigned va = g_edeThing[g_dog].placeVa; memset(&pw, 0, sizeof pw); pw.va = va, pw.was = 0x12345678; g_plcW = &pw, g_plcN = 1; EdeWasBits(); T(EdeRd(NULL, va, &x, 4) && x == 0x12345678); T(EdeRd(NULL, va + 4, &x, 4) && x != 0x12345678); { unsigned y[3]; T(EdeRd(NULL, va - 4, y, 12) && y[1] == 0x12345678); } g_plcN = 0, g_plcW = NULL; T(EdeRd(NULL, va, &x, 4) && x != 0x12345678); T(!EdeRd(NULL, 0x10, &x, 4)); }
    for (i = 0; i < EDE_T_N; ++i) T(kEdeText[i] && kEdeText[i][0]); for (i = 0; i <= EDE_T_TEXT; ++i) T(strlen(kEdeText[i]) <= 40);
}
// ================================================================ v3.111.0: "Play it", "Save as a pack", and what the editor starts from
static PlcMap g_rMap; static PlcWord g_rW[4096];
static int R_Put(unsigned char *at, unsigned va, unsigned v) { (void)va; memcpy(at, &v, 4); return 1; }
static int g_rRefused;
static void Unread(void) { if (g_plcN) PlcBack((BYTE *)PLC_LO, g_plcW, g_plcN, R_Put); g_plcN = g_plcLostN = g_plcModN = 0, g_plcW = g_rW; }
static int ReadPack(void)                      // as the game does at the next frame: the lists of the mods that are on, by the real reader, into the game's numbers
{
    static const char *const kF[2] = { "1 places", "2 more" }; char q[MAX_PATH]; unsigned start[PLC_STARTS], len; PlcResult res; int i, m;
    static PlcWord w[4096];
    Unread(), g_rRefused = 0;
    for (i = 0; i < PLC_STARTS; ++i) start[i] = *(unsigned *)(ULONG_PTR)((i >= 13 ? ED_SCRIPTS_2 : ED_SCRIPTS_1) + 4 * (i % 13));
    if (!PlcMapMake(&g_rMap, (BYTE *)PLC_LO, start, PLC_STARTS)) return -1;
    for (m = 0; m < g_cuOnN; ++m) {
        strcpy_s(g_plcMod[g_plcModN++], CU_NAME_MAX, g_cuOn[m]);
        for (i = 0; i < 2; ++i) {
            unsigned char *b; snprintf(q, sizeof q, "%s\\%s\\places\\%s.patch.txt", g_cuDir, g_cuOn[m], kF[i]);
            if ((b = EdwRead(q, 1 << 20, &len)) == NULL) continue;
            if (!PlcParseMod(b, len, 100, 200, (BYTE *)PLC_LO, &g_rMap, w, 4096, &res, m, g_plcW, g_plcN)) { ++g_rRefused, free(b); continue; }
            free(b), res.n = PlcSplit(w, res.n, g_plcLost, &g_plcLostN);
            memcpy(g_rW + g_plcN, w, res.n * sizeof *w);
            if (res.n && !PlcWrite((BYTE *)PLC_LO, &g_rMap, g_rW + g_plcN, res.n, R_Put)) return -1;
            g_plcN += res.n;
        }
    }
    return g_plcN;
}
static void MoveDog(void) { HoldDog(); g_mlNow = 0; Tick(3); T(g_edeSt.st == EDE_CHOSEN && EdcNow(&g_edeChanges, g_edeThing[g_dog].placeVa, NULL)); }
static int Said(const char *s) { return strstr(g_mhSay, s) != NULL; }
static unsigned FileSum(const char *rel) { char q[MAX_PATH]; unsigned len, s; unsigned char *b; snprintf(q, sizeof q, "%s\\%s", g_cuDir, rel); b = EdwRead(q, 1 << 20, &len); s = b ? (unsigned)PlcFnv(PLC_FNV0, b, len) : 0; free(b); return s; }
static void Msg(unsigned m, unsigned w) { EdeTypeMsg(m, w, 0); }
static void Type(const char *t) { for (; *t; ++t) Msg(WM_KEYDOWN, 'A'), Msg(WM_CHAR, (unsigned char)*t), Msg(WM_KEYUP, 'A'); }
static void SaveIt(void) { EdeSave(); if (g_edeSt.st == EDE_NAME) { Tick(1); Msg(WM_KEYDOWN, VK_RETURN); Tick(1); } }
static void Leave(void) { MfCloseSoon(), Tick(10); T(!MfOpen() && !g_edeOn && BodyKept()); }
static void Packs(void)
{
    float stock[3], a[3], b[3]; unsigned sum, was; int i, k; FILE *f; char q[MAX_PATH];
    if (g_dog < 0) return;
    system("rmdir /s /q out\\edpacks 2>nul"), CreateDirectoryA("out\\edpacks", NULL), strcpy_s(g_cuDir, sizeof g_cuDir, "out\\edpacks"), g_plcW = g_rW, g_plcN = 0;
    // nothing changed: nothing to save; the trial is asked and says why it cannot be; the menu stays
    Room(); g_stops = 0; OpenEd(); T(g_stops == 1); SaveIt(); T(Said("nothing to save") && !g_applies && !g_cuActive[0]); g_playOk = 0, EdePlay(), Tick(2); T(g_plays == 1 && g_playN == 0 && !g_playWhole && Said("Not here") && g_edeOn); g_playOk = 1;
    memcpy(stock, g_edeThing[g_dog].place, sizeof stock);
    // moved, tried: the menu closes, the trial gets the whole list; the changes stay
    MoveDog(); EdePlace(g_dog, a); EdePlay(); Tick(10); T(g_plays == 2 && g_playN == 3 && !g_playWhole && g_playStage == 2 && g_playRoom == 4 && !MfOpen() && !g_edeOn && BodyKept()); T(!memcmp(g_playC[0].now, &a[0], 4) && !memcmp(g_playC[0].old, &stock[0], 4));
    g_edy = 0, g_ticks = 0; Tick(5); T(!g_ticks); g_edy = 1; Tick(5); T(g_ticks == 5); g_edy = 0;
    // saved: a new pack, in use, no question at leaving; the real reader takes it and the game's numbers are the ones shown
    OpenEd(); T(EdcNow(&g_edeChanges, g_edeThing[g_dog].placeVa, NULL)); g_edeSt.dirty = 1; SaveIt(); T(g_applies == 1 && !strcmp(g_cuActive, "My Edit 1") && !strcmp(g_edePack, "My Edit 1") && Said("My Edit 1") && !Said("off") && !g_edeSt.dirty);
    T(ReadPack() == 3); T(!memcmp((void *)(ULONG_PTR)g_edeThing[g_dog].placeVa, &a[0], 4)); Tick(2); { float x; T(EdeRd(NULL, g_edeThing[g_dog].placeVa, &x, 4) && x == stock[0]); }   // (read again while the editor is open: it still sees the game's own)
    KeyTap(1); KeyTap(1); Tick(8); T(!MfOpen());
    // opened again: the same list, and its steps can still be undone; then a second save into the same pack
    OpenEd(); T(g_edeChanges.at > 0 && !strcmp(g_edePack, "My Edit 1")); EdePlace(g_dog, b); T(a[0] == b[0] && a[2] == b[2]); g_edeSt.sel = g_dog; T(EdeTurnTo(EdeTurnOf(g_dog) + 1)); EdeDone(); sum = FileSum("My Edit 1\\places\\1 places.patch.txt"); SaveIt(); T(g_applies == 2 && !strcmp(g_cuActive, "My Edit 1") && sum != FileSum("My Edit 1\\places\\1 places.patch.txt")); T(ReadPack() == 4); Leave();
    // the game started anew: the list comes from the pack's numbers; "original" is the game's own place, not the pack's
    Room(); T(!g_edeInited); OpenEd(); T(g_edeChanges.n == 4 && !g_edeChanges.nSteps && !strcmp(g_edePack, "My Edit 1") && !g_edeSt.dirty); T(EdcCount(&g_edeChanges, 2, 4) == 1); EdePlace(g_dog, b); T(a[0] == b[0] && a[2] == b[2]); T(g_edeThing[g_dog].place[0] == stock[0] && !BodyKept());
    // back to the original and tried: the trial must take the pack's numbers out, so it gets an empty list that stands for all; saved: the pack holds nothing
    EdcRoomBack(&g_edeChanges, 2, 4), EdeDone(); T(!g_edeChanges.n && BodyKept()); i = g_plays; EdePlay(); Tick(10); T(g_plays == i + 1 && g_playN == 0 && g_playWhole && !MfOpen());
    OpenEd(); T(!g_edeChanges.n && !strcmp(g_edePack, "My Edit 1")); SaveIt(); T(!strcmp(g_cuActive, "My Edit 1") && Said("My Edit 1")); T(ReadPack() == 0); T(!memcmp((void *)(ULONG_PTR)g_edeThing[g_dog].placeVa, &stock[0], 4)); Leave();
    // changes that are not saved outlive another choice in Packs; saved ones do not: its pack is off, so the list is a new one
    OpenEd(); MoveDog(); Leave(); strcpy_s(g_cuActive, sizeof g_cuActive, ""); OpenEd(); T(g_edeChanges.n == 3 && !strcmp(g_edePack, "My Edit 1")); i = g_plays; EdePlay(); T(g_plays == i + 1 && !g_playWhole); Tick(10); OpenEd(); SaveIt(); T(!strcmp(g_cuActive, "My Edit 1")); T(ReadPack() == 3); Leave();
    strcpy_s(g_cuActive, sizeof g_cuActive, ""), Unread(); OpenEd(); T(!g_edeChanges.n && !g_edePack[0]); Leave();
    // somebody else's pack in use: only what is new goes into a pack of the editor's, which goes to the front; v3.117.0: the other one stays on
    CreateDirectoryA("out\\edpacks\\Other", NULL), strcpy_s(g_cuActive, sizeof g_cuActive, "Other"); Room(); OpenEd(); T(!g_edeChanges.n && !g_edePack[0]); MoveDog(); i = g_plays; EdePlay(); T(g_plays == i + 1 && !g_playWhole && g_playN == 3); Tick(10); OpenEd(); SaveIt(); T(!strcmp(g_cuActive, "My Edit 2") && !strcmp(g_cuOn[1], "Other") && Said("My Edit 2") && !Said("off")); T(ReadPack() == 3); Leave();
    // a list of the pack changed by hand: it stays as it is, the changes go into a new pack
    f = fopen("out\\edpacks\\My Edit 2\\places\\1 places.patch.txt", "ab"), fputs("# mine\n", f), fclose(f); was = FileSum("My Edit 2\\places\\1 places.patch.txt"); OpenEd(); T(!strcmp(g_edePack, "My Edit 2")); g_edeSt.sel = g_dog; T(EdeTurnTo(1)); SaveIt(); T(!strcmp(g_cuActive, "My Edit 3") && was == FileSum("My Edit 2\\places\\1 places.patch.txt")); T(ReadPack() == 4); Leave();
    // a save that fails says so and loses nothing: a program holds the file
    OpenEd(); g_edeSt.sel = g_dog; T(EdeTurnTo(2)); g_edeSt.dirty = 1; k = g_applies; { HANDLE h = CreateFileA("out\\edpacks\\My Edit 3\\places\\1 places.patch.txt", GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL); SaveIt(); T(g_applies == k && g_edeSt.dirty && !Said("Saved") && !strcmp(g_edePack, "My Edit 3") && g_edeChanges.n == 4); CloseHandle(h); } SaveIt(); T(g_applies == k + 1 && Said("Saved")); ReadPack(); Leave();
    // the pack in use was cut off in the middle of a save: opened, it is whole again and read again
    snprintf(q, sizeof q, "%s\\My Edit 3\\places\\1 places.patch.txt", g_cuDir); { char q2[MAX_PATH]; snprintf(q2, sizeof q2, "%s.1a_2b_3.edold", q); T(MoveFileA(q, q2)); } Unread(); g_cuRescanAsk = 0, g_plcKey = 7; Room(); OpenEd(); T(GetFileAttributesA(q) != INVALID_FILE_ATTRIBUTES && g_cuRescanAsk == 1 && !g_plcKey); Leave(); T(ReadPack() == 4); OpenEd(); T(g_edeChanges.n == 4 && !strcmp(g_edePack, "My Edit 3")); Leave();
    // custom content off (a fault at the start): saved, and it says so; no folder: it says so
    g_cuEnabled = 0; OpenEd(); SaveIt(); T(Said("switched off")); g_cuEnabled = 1; g_cuDir[0] = 0; SaveIt(); T(Said("no folder")); Leave(); strcpy_s(g_cuDir, sizeof g_cuDir, "out\\edpacks");
    Unread(), g_cuActive[0] = 0; system("rmdir /s /q out\\edpacks");
}
// ================================================================ v3.113.0: new enemies and pickups
static BYTE g_nTask[0x420], g_nWork[0x100]; static struct { EdeBone root; BYTE rest[0x100]; } g_nModel; static DWORD g_nSkel[0x44 / 4]; static EdeBone g_nBone[2], g_nKeep[3];
static void NewBody(int slot, int type, int look)  // the maker made it: the task is its own, somewhere among the records
{
    BYTE *const rec = (BYTE *)0x1093AF0 + 0xB0 * 6; 
    memset(&g_nModel, 0, sizeof g_nModel), memset(g_nBone, 0, sizeof g_nBone), g_nModel.root.flags = 0x1E, g_nModel.root.rot[3] = 1, g_nModel.root.pos[0] = 55, g_nBone[0].flags = g_nBone[1].flags = 0x1E, g_nBone[0].parent = g_nBone[1].parent = 1;
    g_nSkel[4] = (DWORD)(ULONG_PTR)g_nBone, g_nSkel[5] = 2, g_nSkel[7] = (DWORD)(ULONG_PTR)&g_nModel; *(void **)((BYTE *)&g_nModel + 0xE0) = g_nSkel;
    *(void **)(g_nTask + 0x408) = g_nWork, *(int *)(g_nWork + 0x20) = type, *(unsigned *)(g_nTask + 0x41C) = (unsigned)look << 8;
    *(void **)(rec + 0x10) = g_nTask, *(void **)(rec + 0x14) = &g_nModel, *(unsigned *)(rec + 0x2C) = NthEnemyId(4, slot);
    memcpy(g_nKeep, &g_nModel.root, sizeof(EdeBone)), memcpy(g_nKeep + 1, g_nBone, sizeof g_nBone); g_ntTask[NTH_ENEMY][slot] = g_nTask; g_ntWhy[NTH_ENEMY][slot] = "";
}
static int NewKept(void) { return !memcmp(g_nKeep, &g_nModel.root, sizeof(EdeBone)) && !memcmp(g_nKeep + 1, g_nBone, sizeof g_nBone); }
static void VkTap(int vk) { g_keyVk[vk] = 1, Tick(1), g_keyVk[vk] = 0, Tick(1); }
static void Ctrl(int vk) { Key(0x1D, 1), g_keyVk[vk] = 1, Tick(1), Key(0x1D, 0), g_keyVk[vk] = 0, Tick(1); }
static void NoMaker(void) { memset((void *)g_ntTask, 0, sizeof g_ntTask), memset((void *)g_ntWhy, 0, sizeof g_ntWhy), memset(&g_nt, 0, sizeof g_nt), memset(g_ntBits, 0, sizeof g_ntBits), g_ntIsOff = 0; }
static void PutThings(const char *mod, const NthList *l)  // that mod's file of new things; n 0: none
{
    static unsigned char b[NTH_FILE_MAX]; char q[MAX_PATH]; NthResult r; unsigned len; FILE *f;
    snprintf(q, sizeof q, "%s\\%s\\places", g_cuDir, mod), CreateDirectoryA(q, NULL), strcat_s(q, sizeof q, "\\new.things.txt"), DeleteFileA(q);
    if (!l->n) return;
    len = NthWrite(l, b, sizeof b, &r); T(len > 0);
    f = fopen(q, "wb"); T(f != NULL); if (f) fwrite(b, 1, len, f), fclose(f);
}
static void PutLists(const char *mod, const EdsChange *c, int words)  // somebody else's mod with a place list
{
    EdsPack p; char q[MAX_PATH]; FILE *f;
    snprintf(q, sizeof q, "%s\\%s", g_cuDir, mod), CreateDirectoryA(q, NULL), strcat_s(q, sizeof q, "\\places"), CreateDirectoryA(q, NULL), strcat_s(q, sizeof q, "\\1 places.patch.txt");
    T(!EdsBuild(&p, c, words, 100, 200, mod, "", "")); f = fopen(q, "wb"); T(f != NULL); if (f) fwrite(p.f[0].b, 1, p.f[0].len, f), fclose(f); EdsFree(&p);
}
static void NewRoom(void) { NoMaker(); Unread(); g_cuActive[0] = 0; Room(); g_edePack[0] = 0; OpenEd(); g_edeCam.pitch = 0.35f, g_edeCam.moved = 1; Tick(2); }
static void OpenEd2(void) { OpenEd(); g_edeCam.pitch = 0.35f, g_edeCam.moved = 1; Tick(2); }  // down to the floor (the room's own camera looks level)
static int AddOne(int sort) { VkTap('N'); T(g_edeSt.st == EDE_LIST && g_edeSt.item == 0); if (sort) KeyTap(0xD0); KeyTap(0x1C); return g_edeSt.st == EDE_HELD ? g_edeSt.sel : -1; }
static int Has2(const NthList *l, int sort, int slot) { int i; for (i = 0; i < l->n; ++i) if (l->t[i].world == 2 && l->t[i].room == 4 && l->t[i].sort == sort && l->t[i].slot == slot) return i + 1; return 0; }
#define TX(c) (++n, (c) ? 0 : (++bad, printf("FAIL line %d: %s\n", __LINE__, #c)))
// v3.115.0 X3: a new Wall Man in the made-up room: its wall is x = 3000 and looks along -x
static int RowOf(int id) { int k; for (k = 0; k < g_edeRows; ++k) if (g_edeRow[k].id == id) return k; return -1; }
static void KindGo(int dir) { EdeOut o, more; memset(&o, 0, sizeof o), memset(&more, 0, sizeof more); o.row = RowOf(EDP_ID_KIND), o.dir = dir; T(o.row >= 0); g_mhSay[0] = 0; EdeRowDo(&o, 1, &more); }
static void HandGo(int i, float ahead, float side, float up, int n) { EdeOut o; memset(&o, 0, sizeof o); o.act = EDE_O_MOVE, o.ahead = ahead, o.side = side, o.up = up; while (n--) EdeHands(&o, EDE_CHOSEN, i, 1); }
static int OnTheWall(int i, float z) { float p[3]; EdePlace(i, p); return p[0] == 3000 && p[1] == -200 && NR(p[2], z, 1.1f) && NR(EdeTurnOf(i), -EDE_PI / 2, 0.001f); }
static void LowTexts(void)  // v3.116.0: a sign's texts at the lower edge, and the bottom line of a Wall Man
{
    static const float kH[4] = { 480, 1080, 1440, 2160 };
    int k, y;
    for (k = 0; k < 4; ++k) {
        const float h = kH[k], u = h / 1080.0f, m = 24.0f * u, line = h - 0.5f * m - 34.0f * u, msg = line - 22.0f * u - 15.0f * u;  // the message's upper edge
        for (y = 0; y <= (int)h; y += 3) {
            const float one = EdeChipY((float)y, h, m, u, 0), two = EdeChipY((float)y, h, m, u, 1);
            T(one <= (float)y && two <= one && one + 15.0f * u < msg && two + 34.0f * u + 15.0f * u < msg);
            T((float)y + 49.0f * u >= msg - 5.0f * u || (one == (float)y && two == (float)y));  // away from the edge nothing moves
        }
    }
    for (k = 0; k < 32; ++k) {
        const int ring = k & 1, carry = k >> 1 & 1, pad = k >> 2 & 1, wall = k >> 3 & 1, held = k >> 4 & 1, t = EdeHelpText(held ? EDE_HELD : EDE_CHOSEN, ring && held, carry && held, pad, wall);
        T(t >= 0 && t < EDE_T_N && kEdeText[t] && kEdeText[t][0]);
        if (!wall || (held && ring)) T(t == (held && ring ? EDE_T_H_RING : held && carry ? (pad ? EDE_T_P_NEW : EDE_T_H_NEW) : (pad ? EDE_T_P_LOOK : EDE_T_H_LOOK) + (held ? EDE_HELD : EDE_CHOSEN) - EDE_LOOK));
        else T(!strstr(kEdeText[t], "height") && !strstr(kEdeText[t], "turn") && (t < EDE_T_P_LOOK && t >= EDE_T_H_LOOK ? 0 : 1));
    }
    T(EdeHelpText(EDE_LIST, 0, 0, 0, 1) == EDE_T_H_LIST && EdeHelpText(EDE_PANEL, 0, 0, 1, 1) == EDE_T_P_PANEL && EdeHelpText(EDE_LOOK, 0, 0, 0, 0) == EDE_T_H_LOOK);
}
static void WallMan(void)
{
    const float at[3] = { 2800, 0, 100 }, mid[3] = { 0, 0, 100 }; float p[3], z; int i, k, slot; EdeOut o;
    NewRoom(); i = AddOne(NTH_ENEMY); KeyTap(0x1C); T(g_edeSt.st == EDE_CHOSEN); slot = EdnSlotOf(&g_edeThing[i]);
    T(EdnPlace(&g_edeChanges, 2, 4, NTH_ENEMY, slot, at, 0) == EDC_OK && EdnKind(&g_edeChanges, 2, 4, NTH_ENEMY, slot, EDN_WHAT_OF(3, 0)) == EDC_OK); EdeDone(); k = g_edeChanges.nSteps;
    // the next kind: he hangs on the wall, looks away from it; one step; no row and no ring to turn him; the size on the floor
    KindGo(1); T(!strcmp(g_edeThing[i].name, "New Wall Man 1") && OnTheWall(i, 100) && g_edeChanges.nSteps == k + 1 && !g_mhSay[0]); T(RowOf(EDP_ID_TURN) < 0 && RowOf(EDP_ID_KIND) >= 0); Tick(2); T(!g_edeRingOn && !EdeRingFor(i) && g_edeMark[i].ring); T(EdeLiftOf(i, at) == 0);
    // Gum Head after him (no Wheelchair in this room): before the wall, on the floor; and back; from the middle of the room: passed over, and said
    KindGo(1); Tick(2); EdePlace(i, p); T(!strcmp(g_edeThing[i].name, "New Gum Head 1") && NR(p[0], 2910, 1) && NR(p[1], 0, 1) && NR(p[2], 100, 1)); T(RowOf(EDP_ID_TURN) >= 0); KindGo(-1); T(!strcmp(g_edeThing[i].name, "New Wall Man 1") && OnTheWall(i, 100));
    T(EdnKind(&g_edeChanges, 2, 4, NTH_ENEMY, slot, EDN_WHAT_OF(3, 0)) == EDC_OK && EdnPlace(&g_edeChanges, 2, 4, NTH_ENEMY, slot, mid, 0) == EDC_OK); EdeDone(); KindGo(1); T(!strcmp(g_edeThing[i].name, "New Gum Head 1") && Said("flat, free wall")); KindGo(1); T(!Said("flat, free wall"));
    T(EdnKind(&g_edeChanges, 2, 4, NTH_ENEMY, slot, EDN_WHAT_OF(3, 0)) == EDC_OK && EdnPlace(&g_edeChanges, 2, 4, NTH_ENEMY, slot, at, 0) == EDC_OK); EdeDone(); KindGo(1); T(OnTheWall(i, 100));
    // small steps: along the wall; never off it, in it, up or down; more than 300 from it: he stays, and the way back is not lost
    g_edeCam.yaw = 0; g_edeExactOn = 0; HandGo(i, 0.3f, 0, 0, 100); EdePlace(i, p); T(NR(fabsf(p[2] - 100), 30, 1.1f)); z = p[2]; T(OnTheWall(i, z)); HandGo(i, 0, 0, 5, 20); T(OnTheWall(i, z)); g_edePress = EDE_NUDGE, g_mhSay[0] = 0; HandGo(i, 0, 0, 5, 1); T(Said("same height")); g_edePress = 0;
    HandGo(i, 0, 1, 0, 200); T(OnTheWall(i, z)); HandGo(i, 0, 1, 0, 300); T(OnTheWall(i, z)); T(fabsf(3000 - g_edeExact[0]) <= 301); HandGo(i, 0, -1, 0, 900); T(OnTheWall(i, z)); T(g_edeExact[0] <= 3000 && 3000 - g_edeExact[0] <= 301);
    // he is not turned, and it is said
    g_edeLast = 0; k = g_edeChanges.nSteps; g_mhSay[0] = 0; memset(&o, 0, sizeof o); o.act = EDE_O_TURN, o.snap = 1; EdeHands(&o, EDE_CHOSEN, i, 1); T(Said("away from its wall") && OnTheWall(i, z) && g_edeChanges.nSteps == k && !g_edeRed);
    // the mouse: taken where he hangs and moved along the wall: the place under the pointer, one step; to the middle of the room: red, and let go there he is back, place and turn
    g_edeCam.pos[0] = 2000, g_edeCam.pos[1] = -300, g_edeCam.pos[2] = z, g_edeCam.yaw = EDE_PI / 2, g_edeCam.pitch = 0.1f, g_edeCam.moved = 1; Tick(3); EdeFresh(); Tick(2); T(g_edeMark[i].on);
    g_edeSt.sel = i, g_edeSt.st = EDE_CHOSEN; k = g_edeChanges.at; At(g_edeMark[i].x, g_edeMark[i].y); Tick(2); g_mlNow = 1; Tick(1); At(g_mxNow + 90, g_myNow); Tick(3); T(g_edeSt.st == EDE_HELD && !g_edeRed); EdePlace(i, p); T(p[0] == 3000 && p[1] == -200 && fabsf(p[2] - z) > 60 && fabsf(p[2] - z) < 140); T(NR(EdeTurnOf(i), -EDE_PI / 2, 0.001f));
    T(fabsf(g_edeFoot[i][0] - g_edeGrabX - g_mxNow) < 6 && fabsf(g_edeFoot[i][1] - g_edeGrabY - g_myNow) < 6); g_mlNow = 0; Tick(2); T(g_edeSt.st == EDE_CHOSEN && g_edeChanges.at == k + 1); EdePlace(i, p); T(OnTheWall(i, p[2])); z = p[2];
    At(g_edeMark[i].x, g_edeMark[i].y); Tick(2); g_mlNow = 1; Tick(1); At(g_mxNow + 60, g_myNow); Tick(3); At(640, 715); Tick(3); T(g_edeSt.st == EDE_HELD && g_edeRed && strstr(g_edeRed, "flat, free wall")); EdePlace(i, p); T(NR(p[1], -200, 1) && p[0] < 2700); g_mlNow = 0; Tick(2); T(g_edeSt.st == EDE_CHOSEN && !g_edeRed && OnTheWall(i, z));
    // Esc while he is in the hand
    At(g_edeMark[i].x, g_edeMark[i].y); Tick(2); g_mlNow = 1; Tick(1); At(g_mxNow - 80, g_myNow); Tick(3); EdePlace(i, p); T(fabsf(p[2] - z) > 40); KeyTap(1); g_mlNow = 0; Tick(2); T(OnTheWall(i, z)); 
    // round the corner to the other wall: his turn goes with it, and comes back with the hold's end
    g_corner = 1; g_edeSt.sel = i, g_edeSt.st = EDE_HELD; memset(&o, 0, sizeof o); o.act = EDE_O_GRAB; EdeHands(&o, EDE_CHOSEN, i, 1); { float q[3] = { 2600, 0, 900 }; T(EdeMoveTo(q, 1) && NR(q[0], 2600, 1) && q[1] == -200 && NR(q[2], 1000, 1)); memcpy(g_edeAt, q, 12), g_edeMoved = 1; EdeFresh(); T(NR(fabsf(EdeTurnOf(i)), EDE_PI, 0.001f)); }
    EdeGoBack(); g_edeSt.st = EDE_CHOSEN; EdeFresh(); T(OnTheWall(i, z)); g_corner = 0;
    KindGo(1); Tick(2); T(EdeRingFor(i) && g_edeRingOn); KindGo(-1); Tick(2); T(!EdeRingFor(i) && !g_edeRingOn && g_edeMark[i].on);
    MfCloseSoon(), Tick(10); NoMaker();
}
static void NewThings(void)
{
    int i, k, d, stock; float a[3], b[3], mid[3]; unsigned id; char q[MAX_PATH], s[160]; FILE *f; EdeOut o, more; unsigned long long sum;
    if (g_dog < 0) return;
    system("rmdir /s /q out\\edpacks 2>nul"), CreateDirectoryA("out\\edpacks", NULL), strcpy_s(g_cuDir, sizeof g_cuDir, "out\\edpacks"), g_plcW = g_rW, g_plcN = 0;
    // N: the list with its two lines; made at the middle of the picture, on the floor, facing the camera; Esc: it was never there, and nothing to undo or to do again
    NewRoom(); stock = g_edeN; T(g_edeStock == stock && g_edeAdd[0].on && g_edeAdd[1].on); T(!EdeUnderPointer(640, 360, mid)); T(AddOne(NTH_ENEMY) == stock); T(g_edeN == stock + 1 && g_edeSt.carry && g_edeNew); EdePlace(stock, a); T(NR(a[0], mid[0], 1) && NR(a[1], 0, 1) && NR(a[2], mid[2], 1)); T(fabsf(fabsf(EdeTurnOf(stock)) - EDE_PI) < 0.02f); T(!strcmp(g_edeThing[stock].name, "New Sniffer Dog 1") && g_edeMark[stock].fresh == 1 && g_edeMark[stock].ring && !g_edeMark[stock].changed && g_edeSt.dirty);
    KeyTap(0xCD), KeyTap(0xCD); g_keyVk['T'] = 1, Tick(5), g_keyVk['T'] = 0, Tick(1); KeyTap(0xCB); T(g_edeChanges.nSteps > 1); KeyTap(1); T(g_edeSt.st == EDE_LOOK && g_edeSt.sel == -1 && g_edeN == stock && !g_edeChanges.n && !g_edeChanges.nSteps && !g_edeChanges.nEnt && !g_edeSt.dirty && !g_edeNew && MfOpen()); T(!EdcAgain(&g_edeChanges)); KeyTap(1); Tick(8); T(!MfOpen());   // (no question)
    // ... a change made before it stays, and can still be undone
    NewRoom(); g_edeSt.sel = g_dog; T(EdeTurnTo(1)); EdeDone(); g_edeSt.sel = -1; sum = EdcSum(&g_edeChanges); T(AddOne(NTH_ITEM) >= 0); KeyTap(0xCD); KeyTap(1); T(EdcSum(&g_edeChanges) == sum && g_edeChanges.nSteps == 1 && g_edeSt.dirty); T(EdcUndo(&g_edeChanges)); EdeDone(); T(!g_edeSt.dirty); MfCloseSoon(), Tick(10);
    // moved and put down: one step with the adding; undo and again; the floor is under it, its height stays; small steps after it
    NewRoom(); i = AddOne(NTH_ENEMY); EdePlace(i, a); KeyTap(0xCD); EdePlace(i, b); T(NR(b[0] - a[0], EDE_TAP, 1)); At(500, 420), Tick(2), At(560, 400), Tick(2); T(EdeUnderPointer(560, 400, mid) == 0); EdePlace(i, b); T(NR(b[0], mid[0], 1) && NR(b[2], mid[2], 1)); g_mlNow = 1, Tick(1), g_mlNow = 0, Tick(1); T(g_edeSt.st == EDE_CHOSEN && g_edeSt.sel == i && !g_edeNew && g_edeChanges.nSteps == 1); T(EdnRoom(&g_edeChanges, 2, 4, g_nt.t, 9) == 1);
    Ctrl('Z'); T(g_edeN == stock && g_edeSt.sel == -1 && g_edeSt.st == EDE_LOOK && !g_edeSt.dirty); Ctrl('Y'); T(g_edeN == stock + 1 && g_edeSt.dirty); EdePlace(i, a); T(a[0] == g_edeThing[i].place[0] && NR(a[0], b[0], 1) && NR(a[2], b[2], 1));
    g_edeSt.sel = i, g_edeSt.st = EDE_CHOSEN, EdeFresh(); EdePlace(i, a); k = g_edeChanges.nSteps; Key(0xCD, 1); Tick(60); Key(0xCD, 0); Tick(1); EdePlace(i, b); T(b[0] - a[0] > 20 && g_edeChanges.nSteps == k + 1); MfCloseSoon(), Tick(10);
    // small steps of less than a unit a frame are not lost
    NewRoom(); i = AddOne(NTH_ENEMY); KeyTap(0x1C); T(g_edeSt.st == EDE_CHOSEN); memset(&o, 0, sizeof o); EdePlace(i, a); o.act = EDE_O_MOVE, o.side = 0.3f; for (k = 0; k < 100; ++k) EdeHands(&o, EDE_CHOSEN, i, 1); EdePlace(i, b); T(NR(b[0] - a[0], 30, 1)); memset(&o, 0, sizeof o); o.act = EDE_O_TURN, o.turn = 0.3f * EDE_PI / 180, a[0] = EdeTurnOf(i); for (k = 0; k < 100; ++k) EdeHands(&o, EDE_CHOSEN, i, 1); T(NR(EdeWrap(EdeTurnOf(i) - a[0]), 30 * EDE_PI / 180, 0.02));
    // it needs a floor, always: none there, and it does not move
    EdePlace(i, a); g_edeHang[i] = 0, g_noFloor = 1; T(!EdeHangs(i)); KeyTap(0xCD); g_noFloor = 0; EdePlace(i, b); T(!memcmp(a, b, sizeof a) && g_edeChanges.nSteps); KeyTap(0xCD); EdePlace(i, b); T(b[0] > a[0]);
    // the panel: kind, visit, turn, away; the name follows; chosen as before; away: nothing is chosen, undo brings it back; "back to the original" for the room takes it too
    EdeFresh(); memset(&o, 0, sizeof o), memset(&more, 0, sizeof more); for (k = 0; k < g_edeRows && g_edeRow[k].id != EDP_ID_KIND; ++k) {} T(k < g_edeRows); o.row = k, o.dir = 1; EdeRowDo(&o, 1, &more); T(g_edeSt.sel == i && !strcmp(g_edeThing[i].name, "New Tough Sniffer Dog 1")); o.dir = -1; EdeRowDo(&o, 1, &more); T(!strcmp(g_edeThing[i].name, "New Sniffer Dog 1"));
    for (k = 0; k < g_edeRows && g_edeRow[k].id != EDP_ID_VISIT; ++k) {} T(k < g_edeRows); o.row = k, o.dir = -1; EdeRowDo(&o, 1, &more); T((g_edeThing[i].flags & ED_F_NOTNOW) && g_edeMark[i].dim && EdeNote(i, s, sizeof s) && strstr(s, "visit")); o.dir = 1; EdeRowDo(&o, 1, &more); T(!g_edeMark[i].dim);
    for (k = 0; k < g_edeRows && g_edeRow[k].id != EDP_ID_AWAY; ++k) {} T(k < g_edeRows); g_edeSt.st = EDE_PANEL, o.row = k, o.dir = 0; EdeRowDo(&o, 1, &more); T(g_edeN == stock && g_edeSt.sel == -1 && g_edeSt.st == EDE_LOOK); T(EdcUndo(&g_edeChanges)); EdeDone(); T(g_edeN == stock + 1); EdcRoomBack(&g_edeChanges, 2, 4); EdeDone(); T(g_edeN == stock && !g_edeSt.dirty); MfCloseSoon(), Tick(10);
    // a pickup behind an enemy: what is chosen stays chosen when another comes before it in the list
    NewRoom(); i = AddOne(NTH_ITEM); T(!strcmp(g_edeThing[i].name, "New Nutrition Drink 1") && g_edeThing[i].kind == ED_K_PICKUP); KeyTap(0x1C); T(g_edeSt.sel == i); a[0] = 100, a[1] = 0, a[2] = 100; T(EdnAdd(&g_edeChanges, 2, 4, NTH_ENEMY, EDN_DEF_ENEMY, a, 0, NULL, NULL, NULL) == EDC_OK); EdeDone(); T(g_edeN == stock + 2 && g_edeSt.sel == i + 1 && g_edeThing[g_edeSt.sel].kind == ED_K_PICKUP); MfCloseSoon(), Tick(10);
    // no floor there: it says so, nothing is made, the list is shut so that one can look elsewhere; a wall: made, red, cannot be put down; elsewhere it can
    NewRoom(); g_noFloor = 1; g_mhSay[0] = 0; T(AddOne(NTH_ENEMY) == -1 && Said("Look at the floor") && g_edeSt.st == EDE_LOOK && g_edeN == stock && !g_edeChanges.nSteps); g_noFloor = 0;
    i = AddOne(NTH_ENEMY); T(i == stock); a[0] = 2950, a[1] = 0, a[2] = 0; T(!EdeMoveTo(a, 1)); memcpy(g_edeAt, a, sizeof a); KeyTap(0x1C); T(g_edeSt.st == EDE_HELD && Said("wall") && g_edeNew); a[0] = 500, a[1] = 0; T(EdeMoveTo(a, 1)); memcpy(g_edeAt, a, sizeof a); KeyTap(0x1C); T(g_edeSt.st == EDE_CHOSEN); EdePlace(i, b); T(b[0] == 500); MfCloseSoon(), Tick(10);
    NewRoom(); { g_edeCam.pos[0] = 2950, g_edeCam.moved = 1; Tick(2); if (!EdeUnderPointer(640, 360, mid) && mid[0] > 2900) { i = AddOne(NTH_ENEMY); T(i == stock && g_edeRed); KeyTap(0x1C); T(g_edeSt.st == EDE_HELD); MfCloseSoon(), Tick(10); T(!g_edeChanges.n && !g_edeChanges.nSteps); } else TX(0), MfCloseSoon(), Tick(10); }
    // the two lines are grey, with the reason, and make nothing: a room without planes, the maker off, eight already; every slot spent
    for (d = 0; d < 4; ++d) {
        static const char *const kW[4] = { "Nothing new can be put in this room", "until the game is started", "has 8 new enemies", "used up" };
        NewRoom();
        if (d == 0) Jump(0x561CA0, R_Zero); if (d == 1) g_ntIsOff = 1; if (d == 2) for (k = 0; k < 8; ++k) a[0] = 100.0f * k, a[1] = a[2] = 0, TX(EdnAdd(&g_edeChanges, 2, 4, NTH_ENEMY, EDN_DEF_ENEMY, a, 0, NULL, NULL, NULL) == EDC_OK);
        if (d == 3) { g_edeId = 77, NthMarkPut(g_ntBits, NTH_BLOCK_BYTES, 77); for (k = 1; k < 9; ++k) NthBitSet(g_ntBits, NTH_BLOCK_BYTES, NTH_ENEMY, 2, 4, k); }
        EdeFresh(); k = g_edeN; T(!g_edeAdd[0].on && strstr(g_edeAdd[0].why, kW[d])); T(g_edeAdd[1].on == (d > 1)); g_mhSay[0] = 0; T(AddOne(NTH_ENEMY) == -1 && g_edeSt.st == EDE_LIST && Said(kW[d]) && g_edeN == k); if (d < 2) { T(strstr(g_edeAdd[1].why, kW[d]) != NULL); KeyTap(0xD0), KeyTap(0x1C); T(g_edeSt.st == EDE_LIST && g_edeN == k); }
        Jump(0x561CA0, R_One); MfCloseSoon(), Tick(10);
    }
    // a slot that was killed in this save is passed over
    NewRoom(); g_edeId = 77, NthMarkPut(g_ntBits, NTH_BLOCK_BYTES, 77), NthBitSet(g_ntBits, NTH_BLOCK_BYTES, NTH_ENEMY, 2, 4, 1); EdeFresh(); i = AddOne(NTH_ENEMY); T(i >= 0 && EdnSlotOf(&g_edeThing[i]) == 2); MfCloseSoon(), Tick(10);
    // every way out while it is in the hand: it was never there
    for (d = 0; d < 6; ++d) {
        NewRoom(); T(AddOne(d & 1) >= 0); KeyTap(0xCD);
        if (d == 0) VkTap(VK_F8); else if (d == 1) MfCloseSoon(); else if (d == 2) g_faultStep = 3; else if (d == 3) g_viewFault = 1; else if (d == 4) g_front = 0; else KeyTap(1);
        Tick(3); g_front = 1; Tick(2); T(!g_edeChanges.n && !g_edeChanges.nSteps && !g_edeNew); if (MfOpen()) MfCloseSoon(); Tick(10); T(!MfOpen() && !g_edeOn && BodyKept() && ViewKept()); g_mhOff = 0, g_mfLiveFault = 0, g_faultStep = 0;
    }
    // the warnings are said when it is put down, and it stays
    NewRoom(); for (k = 0; k < g_edeN && !(g_edeThing[k].kind == ED_K_DOOR && (g_edeThing[k].flags & ED_F_PLACED)); ++k) {} if (k < g_edeN) { i = AddOne(NTH_ENEMY); memcpy(a, g_edeThing[k].place, sizeof a); a[0] += a[0] > 0 ? -100 : 100, g_edeRed = NULL, memcpy(g_edeAt, a, sizeof a); g_mhSay[0] = 0; KeyTap(0x1C); T(g_edeSt.st == EDE_CHOSEN && Said("door")); } else printf("  (no door with a place in 2:4)\n"); MfCloseSoon(), Tick(10);
    NewRoom(); for (k = 0; k < g_edeStock; ++k) if (g_edeThing[k].kind == ED_K_DOOR) g_edeThing[k].flags &= ~ED_F_PLACED; for (k = 0; k < 5; ++k) { i = AddOne(NTH_ENEMY); g_mhSay[0] = 0; KeyTap(0x1C); T(g_edeSt.st == EDE_CHOSEN && Said("More than 4") == (k == 4)); } T(EdeNote(i, s, sizeof s) && strstr(s, "More than 4"));
    // "Play it": the whole list and the new things of it; then the body is there, moves with it, and is the game's again afterwards
    MfCloseSoon(), Tick(10); NewRoom(); i = AddOne(NTH_ENEMY); KeyTap(0x1C); T(!EdeNotMade(i)); k = g_plays; EdePlay(); T(g_plays == k + 1 && g_playNew.n == 1 && g_playNew.t[0].type == 10 && g_playNew.t[0].room == 4 && g_playN >= 4 && !g_playWhole); Tick(10); T(!MfOpen());
    NewBody(1, 10, 0); OpenEd2(); T(g_edeN == stock + 1 && !g_edeMark[i].ring && g_edeBodyN == 1 && !NewKept()); EdePlace(i, a); T(g_nModel.root.pos[0] == a[0] && g_nModel.root.pos[2] == a[2]); g_edeSt.sel = i, g_edeSt.st = EDE_CHOSEN; Tick(1); KeyTap(0xCD); EdePlace(i, b); T(NR(b[0] - a[0], EDE_TAP, 1) && g_nModel.root.pos[0] == b[0]);
    // ... of another kind now: that body is not seen, the ring is; the old kind again: it is; taken away: not seen; undone: there
    T(EdnKind(&g_edeChanges, 2, 4, NTH_ENEMY, 1, EDN_WHAT_OF(10, 1)) == EDC_OK); EdeDone(); T(g_nModel.root.pos[1] == 60000.0f && g_edeMark[i].ring); T(EdcUndo(&g_edeChanges)); EdeDone(); T(g_nModel.root.pos[1] != 60000.0f && !g_edeMark[i].ring); T(EdnKind(&g_edeChanges, 2, 4, NTH_ENEMY, 1, EDN_WHAT_OF(3, 0)) == EDC_OK); EdeDone(); T(g_nModel.root.pos[1] == 60000.0f); T(EdcUndo(&g_edeChanges)); T(EdnVisit(&g_edeChanges, 2, 4, NTH_ENEMY, 1, 2) == EDC_OK); EdeDone(); T(g_nModel.root.pos[1] == 60000.0f && g_edeMark[i].ring); T(EdcUndo(&g_edeChanges));
    T(EdnAway(&g_edeChanges, 2, 4, NTH_ENEMY, 1) == EDC_OK); EdeDone(); T(g_edeN == stock && g_nModel.root.pos[1] == 60000.0f); T(EdcUndo(&g_edeChanges)); EdeDone(); T(g_nModel.root.pos[1] != 60000.0f); HoldDog(); g_mlNow = 0; Tick(2); T(g_edeBodyN == 2); MfCloseSoon(), Tick(10); T(NewKept() && BodyKept() && !g_edeBodyN);
    // ... not made: the reason stands at the thing until it is changed
    MfCloseSoon(), Tick(10); NewRoom(); i = AddOne(NTH_ENEMY); KeyTap(0x1C); EdePlay(); Tick(10); g_ntWhy[NTH_ENEMY][1] = "its place is inside a wall"; OpenEd2(); T(EdeNote(i, s, sizeof s) && !strcmp(s, "Not in the room now: its place is inside a wall") && g_edeMark[i].ring); g_edeSt.sel = i, g_edeSt.st = EDE_CHOSEN; Tick(2); KeyTap(0xCD); T(!EdeNotMade(i)); T(EdcUndo(&g_edeChanges)); EdeDone(); T(EdeNotMade(i) != NULL); g_playOk = 0; T(EdnTurn(&g_edeChanges, 2, 4, NTH_ENEMY, 1, 77, 0) == EDC_OK); EdeDone(); EdePlay(); T(!EdeNotMade(i)); g_playOk = 1; MfCloseSoon(), Tick(10);
    // saved: the third file, a number of its own, no question; read by the real reader; opened again as it was; the game started anew: from the file, also with the maker off
    NewRoom(); i = AddOne(NTH_ENEMY); KeyTap(0x1C); k = AddOne(NTH_ITEM); KeyTap(0x1C); T(g_edeId == 0); SaveIt(); T(!strcmp(g_cuActive, "My Edit 1") && g_edeId && !g_edeSt.dirty); T(EdwThings(g_cuDir, "My Edit 1", &g_nt) && g_nt.n == 2 && g_nt.id == g_edeId); id = g_edeId; EdePlace(i, a); Leave();
    OpenEd2(); T(g_edeChanges.nSteps >= 2 && g_edeN == stock + 2 && !g_edeOther.n && g_edeId == id); Leave(); NoMaker(), g_ntIsOff = 1; Room(); OpenEd2(); T(!g_edeSt.dirty && g_edeN == stock + 2 && g_edeId == id && !g_edeChanges.nSteps && !strcmp(g_edePack, "My Edit 1")); EdePlace(i, b); T(!memcmp(a, b, sizeof a)); g_ntIsOff = 0;
    // ... tried: the list stands for all; the last new thing taken away and saved: the file goes, the number stays for this session
    k = g_plays; EdePlay(); T(g_plays == k + 1 && g_playWhole && g_playNew.n == 2); Tick(10); OpenEd2(); T(EdcRoomBack(&g_edeChanges, 2, 4) == EDC_OK); EdeDone(); EdePlay(); T(g_playWhole && g_playNew.n == 0 && g_playN == 0); Tick(10); OpenEd2(); SaveIt(); snprintf(q, sizeof q, "%s\\My Edit 1\\places\\new.things.txt", g_cuDir); T(GetFileAttributesA(q) == INVALID_FILE_ATTRIBUTES && g_edeId == id); i = AddOne(NTH_ENEMY); KeyTap(0x1C); SaveIt(); T(EdwThings(g_cuDir, "My Edit 1", &g_nt) && g_nt.n == 1 && g_nt.id == id); Leave();
    // ... changed by hand: that pack stays, the save makes another one, with another number
    f = fopen(q, "ab"), fputs("# mine\n", f), fclose(f); T(!EdwThings(g_cuDir, "My Edit 1", &g_nt)); OpenEd2(); T(!g_edePack[0] && !g_edeChanges.n && !g_edeId); i = AddOne(NTH_ENEMY); KeyTap(0x1C); SaveIt(); T(!strcmp(g_cuActive, "My Edit 2") && g_edeId && g_edeId != id); id = g_edeId;
    snprintf(q, sizeof q, "%s\\My Edit 2\\places\\new.things.txt", g_cuDir), f = fopen(q, "ab"), fputs("# mine\n", f), fclose(f); T(EdnTurn(&g_edeChanges, 2, 4, NTH_ENEMY, 1, 77, 0) == EDC_OK); EdeDone(); SaveIt(); T(!strcmp(g_cuActive, "My Edit 3") && g_edeId != id && EdwThings(g_cuDir, "My Edit 3", &g_nt) && g_nt.id == g_edeId); Leave();
    // somebody else's pack: its new things are shown, not changed, in no way; v3.117.0: with new things of the list's own they are not there (only one mod's are made): no slot is theirs; its bodies stay as they are; a save of the editor's own says that they are off
    NewRoom(); Leave(); CreateDirectoryA("out\\edpacks\\Other", NULL), strcpy_s(g_cuActive, sizeof g_cuActive, "Other"); g_edePack[0] = 0; memset(&g_nt, 0, sizeof g_nt); g_nt.id = 5, g_nt.n = 3; for (k = 0; k < 3; ++k) g_nt.t[k].world = 2, g_nt.t[k].room = k == 1 ? 5 : 4, g_nt.t[k].slot = 1, g_nt.t[k].type = 10, g_nt.t[k].x = 300; g_nt.t[2].sort = NTH_ITEM, g_nt.t[2].type = 0, g_nt.t[2].item = 9; PutThings("Other", &g_nt);
    NewBody(1, 10, 0); OpenEd2(); T(g_edeN == stock + 2 && g_edeMark[stock].fresh == 2 && g_edeMark[stock].dim && !g_edeMark[stock].move && !g_edeMark[stock].ring && !g_edeMark[stock + 1].ring && NewKept() && !g_edeSt.dirty); T(EdeNote(stock, s, sizeof s) && strstr(s, "pack in use")); g_edeSt.sel = stock, g_edeSt.st = EDE_CHOSEN; Tick(1); g_mhSay[0] = 0; KeyTap(0xCD); T(Said("pack in use") && !g_edeChanges.n && NewKept());
    for (k = 0; k < g_edeRows; ++k) T(g_edeRow[k].id != EDP_ID_AWAY && g_edeRow[k].id != EDP_ID_KIND); g_edeSt.sel = -1, g_edeSt.st = EDE_LOOK; i = AddOne(NTH_ENEMY); T(i == stock && EdnSlotOf(&g_edeThing[i]) == 1 && g_edeN == stock + 1 && !g_edeOther.n && g_edeTheirs.n == 3); KeyTap(0x1C); k = g_plays; EdePlay(); T(g_plays == k + 1 && !g_playWhole && g_playNew.n == 1 && Has2(&g_playNew, NTH_ENEMY, 1) && g_playNew.id != 5); Tick(10); OpenEd2(); T(g_edeN == stock + 1);
    // ... undone: they are there again, and "Play it" is asked with them, as a save would leave them; done again
    T(EdcUndo(&g_edeChanges)); EdeDone(); T(g_edeN == stock + 2 && g_edeMark[stock].fresh == 2 && g_edeOther.n == 3); T(EdcAgain(&g_edeChanges)); EdeDone(); T(g_edeN == stock + 1 && !g_edeOther.n); T(EdcUndo(&g_edeChanges)); EdeDone(); k = g_plays; EdePlay(); T(g_plays == k + 1 && g_playNew.n == 3 && g_playNew.id == 5); Tick(10); OpenEd2(); T(AddOne(NTH_ENEMY) == stock); KeyTap(0x1C); EdeDone(); T(g_edeN == stock + 1);
    // ... a second one of its own takes the slot that the other mod has too
    a[0] = 700, a[1] = a[2] = 0; T(EdnAdd(&g_edeChanges, 2, 4, NTH_ENEMY, EDN_DEF_ENEMY, a, 0, NULL, NULL, &k) == EDC_OK && k == 2); EdeDone(); T(g_edeN == stock + 2 && g_edeMark[stock].fresh == 1); SaveIt(); T(!g_edeOther.n && g_edeN == stock + 2 && g_edeId != 5 && !strcmp(g_cuOn[1], "Other") && Said("The new things of \"The Other\" are off now")); Leave(); T(NewKept());
    // ... a pack with many things elsewhere: this room's are all shown
    memset(&g_nt, 0, sizeof g_nt); g_nt.id = 5, g_nt.n = 21; for (k = 0; k < 21; ++k) g_nt.t[k].world = 2, g_nt.t[k].room = k < 8 ? 1 : k < 16 ? 2 : k < 20 ? 3 : 4, g_nt.t[k].slot = 1 + k % 8, g_nt.t[k].sort = k < 20 ? NTH_ITEM : NTH_ENEMY, *(k < 20 ? &g_nt.t[k].item : &g_nt.t[k].type) = k < 20 ? 9 : 10; strcpy_s(g_cuActive, sizeof g_cuActive, "Other"), g_cuOn[1][0] = 0, g_edePack[0] = 0, PutThings("Other", &g_nt); Room(); OpenEd2(); T(g_edeN == stock + 1 && g_edeMark[stock].fresh == 2); MfCloseSoon(), Tick(10); NoMaker();
    // sixteen of them, in every shape of the picture and under every special filter: all of the drawing fits; the sign, the plus and the ring are there
    for (d = 0; d < 14; ++d) { static const float kW[2] = { 640, 3840 }, kH[2] = { 480, 2160 }; static const int kVis[7] = { HBT_STOCK, HBT_THERMAL, HBT_SPIRIT, HBT_NV, HBT_MONO, HBT_IR, HBT_SKETCH }; int with;
        NewRoom(); g_w = kW[d & 1], g_h = kH[d & 1], g_vis = kVis[d / 2]; Tick(2); i = g_lastN; for (k = 0; k < 16; ++k) a[0] = 60.0f * (k % 8) - 400, a[1] = 0, a[2] = k < 8 ? 900.0f : 1100.0f, TX(EdnAdd(&g_edeChanges, 2, 4, k & 1, k & 1 ? EDN_DEF_ITEM : EDN_DEF_ENEMY, a, 0, NULL, NULL, NULL) == EDC_OK); EdeDone(); k = g_lostN; Tick(2); with = g_lastN; T(g_edeN == stock + 16 && g_lostN == k && with > i + 16 * EDE_RING * 6);
        for (k = g_edeStock; k < g_edeN; ++k) g_edeMark[k].ring = 0; Tick(1); T(g_lastN < with - 16 * EDE_RING * 3); i = g_lastN; for (k = g_edeStock; k < g_edeN; ++k) g_edeMark[k].fresh = 0; Tick(1); T(g_lastN <= i - 16 * 12); VkTap('N'); T(g_edeSt.st == EDE_LIST && g_lostN == 0 + g_lostN); MfCloseSoon(), Tick(10); g_vis = HBT_STOCK, g_w = 1280, g_h = 720; }
    NoMaker(), Unread(), g_cuActive[0] = 0; system("rmdir /s /q out\\edpacks");
}
// ================================================================ v3.114.0 A1: the ring and the names, in the made-up room
static void RingAt(float a, float *x, float *y) { float p[3], w[3]; Viewport8 vp; memset(&vp, 0, sizeof vp); vp.w = (DWORD)g_w, vp.h = (DWORD)g_h; EdePlace(g_edeSt.sel, p); EdeRingAt(p, g_edeRingR, a, w); if (!SpProject(w, &vp, x, y, NULL)) *x = *y = -1; }
static void Rings(void)
{
    float x, y, t0, sum = 0; int i, k, d;
    if (g_dog < 0) return;
    // chosen: a ring round its foot; the pointer lights it; dragged a quarter round: turned as much, one step; its body too; undone in one
    NewRoom(); T(!g_edeRingOn); g_edeSt.sel = g_dog, g_edeSt.st = EDE_CHOSEN; EdeFresh(), Tick(2); T(g_edeRingOn && g_edeRingPx >= EDE_RING_LEAST - 0.01f); t0 = EdeTurnOf(g_dog); k = g_edeChanges.nSteps;
    RingAt(2.6f, &x, &y); At(5, 5), Tick(2); T(!g_edeRingLit); T(!EdeOnRing(g_mhIn.mx, g_mhIn.my, -1, -1, 1)); At(x, y), Tick(2); T(g_edeRingLit && EdeOnRing(g_mhIn.mx, g_mhIn.my, -1, -1, 1)); T(!EdeOnRing(g_mhIn.mx, g_mhIn.my, -1, g_dog, 1) && !EdeOnRing(g_mhIn.mx, g_mhIn.my, -2, -1, 1));
    g_mlNow = 1, Tick(2); T(g_edeSt.st == EDE_HELD && g_edeSt.ring && g_edeSt.sel == g_dog && EdeTurnOf(g_dog) == t0); for (i = 1; i <= 15; ++i) RingAt(2.6f + 0.1f * i, &x, &y), At(x, y), Tick(1); T(NR(EdeWrap(EdeTurnOf(g_dog) - t0), 1.5, 0.05)); T(!BodyKept()); { char h[256]; EdeHelp(h, sizeof h); T(strstr(h, "15 degrees")); }
    g_mlNow = 0, Tick(2); T(g_edeSt.st == EDE_CHOSEN && g_edeChanges.nSteps == k + 1 && g_edeSt.dirty); T(EdcUndo(&g_edeChanges)); EdeDone(); T(EdeTurnOf(g_dog) == t0 && BodyKept() && !g_edeSt.dirty);
    // Ctrl: whole steps of 15 degrees; the right button and Esc: the turn it had, and no step
    for (d = 0; d < 3; ++d) { Tick(1); RingAt(2.6f, &x, &y), At(x, y), Tick(2), g_mlNow = 1, Tick(2); if (!d) Key(0x1D, 1); for (i = 1; i <= 9; ++i) RingAt(2.6f + 0.1f * i, &x, &y), At(x, y), Tick(1); if (!d) { sum = EdeTurnOf(g_dog) / EDE_SNAP; T(NR(sum, floorf(sum + 0.5f), 1e-3) && fabsf(EdeWrap(EdeTurnOf(g_dog) - t0)) > 0.7f); Key(0x1D, 0); KeyTap(1); }
        else if (d == 1) MH_MOUSE[10] = 1, Tick(1), MH_MOUSE[10] = 0; else g_front = 0, Tick(2), g_front = 1; T(g_edeSt.st == EDE_CHOSEN && EdeTurnOf(g_dog) == t0 && g_edeChanges.nSteps == k && !g_edeSt.dirty && BodyKept()); g_mlNow = 0, Tick(2); T(g_edeSt.sel == g_dog); }
    // in the hand it is lit too, by the mouse and by the controller
    Leave(); NewRoom(); HoldDog(); T(g_edeRingLit); g_mlNow = 0, Tick(2); At(5, 5), Tick(2); T(!g_edeRingLit); Pad(2, 1), Tick(1), Pad(2, 0), Tick(2); T(g_edeSt.st == EDE_HELD && g_edeSt.byPad && g_edeRingLit); Pad(1, 1), Tick(1), Pad(1, 0), Tick(2); T(!g_edeRingLit); Leave(); NewRoom(); g_edeSt.sel = g_dog, g_edeSt.st = EDE_CHOSEN; EdeFresh(), Tick(2); k = g_edeChanges.nSteps;
    // a click on the ring that goes nowhere changes nothing
    RingAt(2.6f, &x, &y), At(x, y), Tick(2), g_mlNow = 1, Tick(2), g_mlNow = 0, Tick(2); T(g_edeSt.st == EDE_CHOSEN && g_edeChanges.nSteps == k && !g_edeSt.dirty);
    // what cannot be turned has none; nor what is taken away; keys and controller turn as before
    for (i = 0; i < g_edeN; ++i) { g_edeSt.sel = i, g_edeSt.st = EDE_CHOSEN; Tick(1); T(!g_edeRingOn || (g_edeThing[i].why[ED_CH_TURN] == ED_OK && (g_edeThing[i].flags & ED_F_PLACED))); } g_edeSt.sel = g_dog; EdeFresh(), Tick(1); T(g_edeRingOn); { const int w0 = g_edeThing[g_dog].why[ED_CH_TURN]; g_edeThing[g_dog].why[ED_CH_TURN] = ED_W_PACK; Tick(1); T(!g_edeRingOn && !EdeOnRing(x, y, -1, -1, 1)); g_edeThing[g_dog].why[ED_CH_TURN] = w0; }
    // a new thing: whole degrees, and the slow drag loses nothing
    Leave(); NewRoom(); i = AddOne(NTH_ENEMY); KeyTap(0x1C); T(g_edeSt.sel == i); Tick(1); T(g_edeRingOn); t0 = EdeTurnOf(i); k = g_edeChanges.nSteps; RingAt(2.6f, &x, &y), At(x, y), Tick(2), g_mlNow = 1, Tick(2); T(g_edeSt.ring); for (d = 1; d <= 200; ++d) RingAt(2.6f + 0.004f * d, &x, &y), At(x, y), Tick(1); T(NR(EdeWrap(EdeTurnOf(i) - t0), 0.8, 0.05)); g_mlNow = 0, Tick(2); T(g_edeChanges.nSteps == k + 1 && g_edeRest == 0); Leave();
    // lit = more is drawn than not lit, in the shape of the text's colour, 16:9 and 4:3, every filter; nothing is lost
    for (d = 0; d < 14; ++d) { static const float kW[2] = { 640, 3840 }, kH[2] = { 480, 2160 }; static const int kVis[7] = { HBT_STOCK, HBT_THERMAL, HBT_SPIRIT, HBT_NV, HBT_MONO, HBT_IR, HBT_SKETCH }; NewRoom(); g_w = kW[d & 1], g_h = kH[d & 1], g_vis = kVis[d / 2]; g_edeSt.sel = g_dog, g_edeSt.st = EDE_CHOSEN; Tick(2); i = g_lastN; T(g_edeRingOn); { const int w0 = g_edeThing[g_dog].why[ED_CH_TURN]; g_edeThing[g_dog].why[ED_CH_TURN] = ED_W_PACK; Tick(1); T(g_lastN < i - EDE_RING * 3); g_edeThing[g_dog].why[ED_CH_TURN] = w0; }
        { HstBatch b1; HstLook lk; static HstVtx v[2][4000]; int z; memset(&lk, 0, sizeof lk); { HstPick pk; memset(&pk, 0, sizeof pk); pk.style = HSS_FLAT, pk.opacity = 1; HstLookMake(&lk, &pk, g_vis, 1); } T(HstContrast(lk.text, lk.shadow) > 2.5f || g_vis == HBT_SKETCH); for (z = 0; z < 2; ++z) HstBegin(&b1, v[z], 4000, g_w, g_h), EdeRingDraw(&b1, &lk, g_edeRingPt, g_edeRingOk, 0xE8503C, 1, z); T(memcmp(v[0], v[1], sizeof v[0]) != 0); } Leave(); }
    NoMaker(); g_w = 1280, g_h = 720, g_vis = HBT_STOCK;
}
static char g_ini[4096]; static const char *Ini(const char *pack) { char q[MAX_PATH]; unsigned len; unsigned char *b; snprintf(q, sizeof q, "%s\\%s\\pack.ini", g_cuDir, pack); b = EdwRead(q, 4000, &len); g_ini[0] = 0; if (b) memcpy(g_ini, b, len), g_ini[len] = 0; free(b); return g_ini; }
static void Turned(float a) { g_edeSt.sel = g_dog; EdeTurnTo(a), EdeDone(); }
static int Row(int id) { int k; for (k = 0; k < g_edeRows; ++k) if (g_edeRow[k].id == id) return k; return -1; }
static void Names(void)
{
    int k; char q[MAX_PATH]; unsigned id; NthList t; float a[3] = { 100, 0, 100 }, was; EdeOut o, more;
    if (g_dog < 0) return;
    system("rmdir /s /q out\\edpacks 2>nul"), CreateDirectoryA("out\\edpacks", NULL), strcpy_s(g_cuDir, sizeof g_cuDir, "out\\edpacks"), g_plcW = g_rW, g_plcN = 0;
    // the first save asks: the next free name stands there, marked. The Enter that opened it is no answer; letters never move the camera; Esc: nothing is saved, the change stays
    NewRoom(); Turned(1); T(Row(EDE_R_SAVEAS) < 0); k = g_applies; EdeSave(); T(g_edeSt.st == EDE_NAME && g_typing == 2 && g_edeName.fresh && !strcmp(g_edeName.s, "My Edit 1") && g_applies == k); Key(0x1C, 1); Msg(WM_KEYDOWN, VK_RETURN); Tick(1); T(g_edeSt.st == EDE_NAME && g_applies == k); Key(0x1C, 0), Tick(1);
    was = g_edeCam.pos[2]; Key(0x11, 1); Type("w"); Tick(3); Key(0x11, 0); Tick(1); T(g_edeCam.pos[2] == was && !strcmp(g_edeName.s, "w") && !g_edeName.fresh); Msg(WM_KEYDOWN, VK_BACK); T(!g_edeName.s[0]); Msg(WM_KEYDOWN, VK_RETURN); Tick(1); T(g_edeSt.st == EDE_NAME && Said("Type a name first")); Type("a/b?"); T(!strcmp(g_edeName.s, "ab")); T(!EdeTypeMsg(WM_SYSKEYDOWN, VK_F4, 0) && EdeTypeMsg(WM_KEYDOWN, VK_F8, 0) && !EdeTypeMsg(WM_PAINT, 0, 0));
    id = g_handed; Msg(WM_KEYDOWN, VK_ESCAPE); Key(1, 1); Tick(2); T(g_edeSt.st != EDE_NAME && g_edeOn && g_handed == (int)id + 1 && g_typing == 1 && g_applies == k && g_edeSt.dirty && !g_edePack[0]); Key(1, 0); Tick(2); T(g_edeOn && !EdeTypeMsg(WM_CHAR, 'a', 0));
    // a name of one's own, with an accent: the folder and pack.ini have it; the next save does not ask; the row for another name is there
    EdeSave(); Tick(1); Type("Caf"); { WCHAR w = 0xE9; char c = 0; BOOL no = 0; WideCharToMultiByte(CP_ACP, 0, &w, 1, &c, 1, NULL, NULL); (void)no; g_fontNow.ready = 1, g_fontNow.width[0xC9] = 10; if (GetACP() == 1252) { Msg(WM_CHAR, (unsigned char)c); T(!strcmp(g_edeName.s, "Caf\xE9")); g_fontNow.width[0xC9] = 0; Msg(WM_CHAR, (unsigned char)c); T(strlen(g_edeName.s) == 4); } else Type("e"); g_fontNow.ready = 0; }
    Type(" 2"); Msg(WM_KEYDOWN, VK_RETURN); Tick(1); T(g_applies == k + 1 && g_edeSt.st != EDE_NAME && !g_edeSt.dirty && g_typing == 1); if (GetACP() == 1252) { T(!strcmp(g_edePack, "Caf\xC3\xA9 2") && Said("Caf\xE9 2") && strstr(Ini(g_edePack), "name=Caf\xC3\xA9 2")); } T(Row(EDE_R_SAVEAS) == Row(EDE_R_SAVE) + 1); Turned(1.2f); EdeSave(); T(g_applies == k + 2 && g_edeSt.st != EDE_NAME);
    // somebody else's folder: never written, the window stays open; the controller keeps the proposed name; B: nothing
    CreateDirectoryA("out\\edpacks\\Theirs", NULL); strcpy_s(q, sizeof q, g_edePack); memset(&o, 0, sizeof o), memset(&more, 0, sizeof more); o.row = Row(EDE_R_SAVEAS); EdeRowDo(&o, 1, &more); Tick(1); T(g_edeSt.st == EDE_NAME && !strcmp(g_edeName.s, "My Edit 1")); Type("theirs"); Msg(WM_KEYDOWN, VK_RETURN); Tick(1); T(g_edeSt.st == EDE_NAME && Said("Another pack has this name") && g_applies == k + 2 && !strcmp(q, g_edePack)); RemoveDirectoryA("out\\edpacks\\Theirs");
    Pad(1, 1); Tick(1); Pad(1, 0); Tick(1); T(g_edeSt.st != EDE_NAME && g_applies == k + 2); EdeSaveNew(); Tick(1); Pad(0, 1); Tick(1); Pad(0, 0); Tick(1); T(g_applies == k + 3 && !strcmp(g_edePack, "My Edit 1") && EdwNameState(g_cuDir, q) == EDW_NAME_OURS); Leave();
    // the window loses the front, or the menu closes while a name is typed: nothing is saved and the keys are the game's again
    OpenEd(); Turned(0.5f); EdeSaveNew(); Tick(1); g_front = 0, Tick(2), g_front = 1; T(!g_edeName.on && g_typing == 1 && g_applies == k + 3 && g_edeSt.st != EDE_NAME); EdeSaveNew(); Tick(1); Leave(); T(!g_edeName.on && g_typing == 1 && g_applies == k + 3);
    // no key messages at all: Enter still answers; none to be had from the start: saved under the proposed name without a question
    OpenEd(); EdeSaveNew(); Tick(2); Key(0x1C, 1); Tick(8); Key(0x1C, 0); Tick(1); T(!g_edeName.on && g_applies == k + 4 && !strcmp(g_edePack, "My Edit 2")); g_ready = 0; EdeSaveNew(); g_ready = 1; T(!g_edeName.on && g_applies == k + 5 && !strcmp(g_edePack, "My Edit 3")); Leave();
    // a pack of the editor's own has the name: asked; "Another name": what was typed stands there; "Add to it": both are in it, where both changed one thing this list counts
    Unread(), g_cuActive[0] = 0, g_edePack[0] = 0; NewRoom(); MoveDog(); T(EdnAdd(&g_edeChanges, 2, 4, NTH_ENEMY, EDN_DEF_ENEMY, a, 0, NULL, NULL, &k) == EDC_OK && k == 1); T(EdnAdd(&g_edeChanges, 2, 5, NTH_ITEM, EDN_DEF_ITEM, a, 0, NULL, NULL, &k) == EDC_OK); EdeDone(); g_edeSt.st = EDE_LOOK; EdeSave(); Tick(1); Type("Both"); Msg(WM_KEYDOWN, VK_RETURN); Tick(1); T(!strcmp(g_edePack, "Both")); id = g_edeId; EdePlace(g_dog, a); was = a[0]; Leave();
    Unread(), g_cuActive[0] = 0, g_edePack[0] = 0; NewRoom(); Turned(1); a[0] = 500, a[1] = 0, a[2] = 300; T(EdnAdd(&g_edeChanges, 2, 4, NTH_ENEMY, EDN_WHAT_OF(10, 1), a, 0, NULL, NULL, &k) == EDC_OK && k == 1); EdeDone(); NthMarkPut(g_ntBits, NTH_BLOCK_BYTES, id), NthBitSet(g_ntBits, NTH_BLOCK_BYTES, NTH_ENEMY, 2, 4, 2);
    k = g_applies; EdeSave(); Tick(1); Type("both"); Msg(WM_KEYDOWN, VK_RETURN); Tick(1); T(g_edeSt.st == EDE_OURS && g_applies == k); Tick(1); KeyTap(0xD0); KeyTap(0x1C); T(g_edeSt.st == EDE_NAME && !strcmp(g_edeName.s, "both") && !g_edeName.fresh); Msg(WM_KEYDOWN, VK_RETURN); Tick(1); T(g_edeSt.st == EDE_OURS); Tick(1); KeyTap(1); T(g_edeOn && g_edeSt.st != EDE_OURS && g_applies == k); EdeSave(); Tick(1); Type("both"); Msg(WM_KEYDOWN, VK_RETURN); Tick(2); KeyTap(0x1C);
    T(g_applies == k + 1 && !strcmp(g_edePack, "Both") && !strcmp(g_cuActive, "Both") && g_edeId == id && !g_edeSt.dirty); EdePlace(g_dog, a); T(a[0] == was && NR(EdeTurnOf(g_dog), 1, 1e-4)); T(EdwThings(g_cuDir, "Both", &t) && t.n == 3 && t.id == id && Has2(&t, NTH_ENEMY, 1) && Has2(&t, NTH_ENEMY, 3) && !Has2(&t, NTH_ENEMY, 2)); T(t.t[Has2(&t, NTH_ENEMY, 3) - 1].look == 1 && t.t[Has2(&t, NTH_ENEMY, 1) - 1].look == 0); T(ReadPack() == 4); Leave();
    // ... both moved the dog: the place is this list's as a whole; the same thing twice is there once; the typed name is the pack that is open: saved, no question
    Unread(), g_cuActive[0] = 0, g_edePack[0] = 0; NewRoom(); a[0] = g_edeThing[g_dog].place[0], a[1] = g_edeThing[g_dog].place[1], a[2] = g_edeThing[g_dog].place[2] + 40; g_edeSt.sel = g_dog; T(EdcMove(&g_edeChanges, EdeRd, NULL, 2, 4, 0, &g_edeThing[g_dog], a, 0) == EDC_OK); { int s1; NthThing one = t.t[Has2(&t, NTH_ENEMY, 1) - 1]; float p1[3]; p1[0] = (float)one.x, p1[1] = (float)one.y, p1[2] = (float)one.z; T(EdnAdd(&g_edeChanges, 2, 4, NTH_ENEMY, EDN_DEF_ENEMY, p1, 0, NULL, NULL, &s1) == EDC_OK && s1 == 1); } EdeDone();
    strcpy_s(g_edeTo, sizeof g_edeTo, "Both"); g_edeSt.back = EDE_LOOK; EdeAddTo(); EdePlace(g_dog, a); T(a[0] == g_edeThing[g_dog].place[0] && a[2] == g_edeThing[g_dog].place[2] + 40 && NR(EdeTurnOf(g_dog), 1, 1e-4)); T(EdwThings(g_cuDir, "Both", &t) && t.n == 3); k = g_applies; Turned(2); EdeSaveNew(); Tick(1); Type("BOTH"); Msg(WM_KEYDOWN, VK_RETURN); Tick(1); T(g_applies == k + 1 && g_edeSt.st != EDE_OURS && !strcmp(g_edePack, "Both")); Leave();
    // ... changed by hand: nothing is added, nothing is lost
    { FILE *f; unsigned s1; snprintf(q, sizeof q, "%s\\Both\\places\\1 places.patch.txt", g_cuDir), f = fopen(q, "ab"), fputs("# mine\n", f), fclose(f); s1 = FileSum("Both\\places\\1 places.patch.txt"); Unread(), g_cuActive[0] = 0, g_edePack[0] = 0; NewRoom(); Turned(0.3f); k = g_applies; strcpy_s(g_edeTo, sizeof g_edeTo, "Both"); g_edeSt.back = EDE_LOOK; EdeAddTo(); T(g_applies == k && g_edeChanges.n == 1 && g_edeSt.dirty && !g_edePack[0] && s1 == FileSum("Both\\places\\1 places.patch.txt") && Said("by hand")); Leave(); }
    // ... no room for the eighth and ninth: it says so, nothing is written
    Unread(), g_cuActive[0] = 0, g_edePack[0] = 0; NoMaker(); for (id = 0; id < 2; ++id) { int s1; NewRoom(); for (k = 0; k < 5; ++k) a[0] = 100.0f * k + id, a[1] = 0, a[2] = 0, TX(EdnAdd(&g_edeChanges, 2, 4, NTH_ENEMY, EDN_DEF_ENEMY, a, 0, NULL, NULL, &s1) == EDC_OK); EdeDone(); if (!id) { EdeSave(); Tick(1); Type("Full"); Msg(WM_KEYDOWN, VK_RETURN); Tick(1); Leave(), g_cuActive[0] = 0, g_edePack[0] = 0; } } k = g_applies; strcpy_s(g_edeTo, sizeof g_edeTo, "Full"); g_edeSt.back = EDE_LOOK; EdeAddTo(); T(g_applies == k && Said("8 new enemies") && g_edeMine.n == 5); T(EdwThings(g_cuDir, "Full", &t) && t.n == 5);
    // the windows are drawn, whole, in both shapes of the picture
    for (k = 0; k < 4; ++k) { g_w = k & 1 ? 3840.0f : 640.0f, g_h = k & 1 ? 2160.0f : 480.0f; EdeNameAsk(k & 2 ? "Name" : ""); Tick(1); { EdeGeo g; T(EdeGeoNow(&g) && g.shown == EDE_NAME_N && g.win.x >= 0 && g.win.x + g.win.w <= g_w); } T(g_lastN > 100); g_edeSt.st = EDE_OURS; Tick(1); T(g_lastN > 100); g_edeSt.st = EDE_LOOK, EdeTypeStop(); }
    g_w = 1280, g_h = 720; Leave(); NoMaker(), Unread(), g_cuActive[0] = 0, g_edePack[0] = 0; system("rmdir /s /q out\\edpacks");
}
static int has2(const char *s) { for (; s[0] && s[1]; ++s) if (isalpha((unsigned char)s[0]) && isalpha((unsigned char)s[1])) return 1; return 0; }
#include "editor_words_part.h"
static LONG WINAPI Crash(EXCEPTION_POINTERS *e)
{
    printf("FAIL: a crash, code %08lX at %p (%p), after %d checks\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress, (void *)e->ExceptionRecord->ExceptionInformation[1], n);
    return EXCEPTION_EXECUTE_HANDLER;
}
// ================================================================ v3.117.0 PACKS: several mods are on
static EdsChange OneCh(unsigned va, float now, int kind) { EdsChange c; memset(&c, 0, sizeof c); c.va = va, c.len = 4, c.kind = (unsigned char)kind, memcpy(c.now, &now, 4), memcpy(c.old, (void *)(ULONG_PTR)va, 4); return c; }
static void ListIs(const char *a, const char *b, const char *c) { memset(g_cuOn, 0, sizeof g_cuOn), strcpy_s(g_cuOn[0], CU_NAME_MAX, a), strcpy_s(g_cuOn[1], CU_NAME_MAX, b), strcpy_s(g_cuOn[2], CU_NAME_MAX, c); }
static int FileOf(const char *name, EdsChange *c, int cap)  // the numbers in that pack's own list; -1 = not read
{
    EdsList l;
    return EdwLoad(g_cuDir, name, 100, 200, c, cap, &l) ? -1 : l.n;
}
static int OtherDog(void)  // the place (its address) of the first enemy in another room that may be moved
{
    static EdThing o[ED_ROOM_MAX]; int r, i, m;
    for (r = 5; r < 60; ++r) for (m = EdListRoom(EdeRd, NULL, 2, r, 0, o, ED_ROOM_MAX, NULL), i = 0; i < m; ++i) if (o[i].kind == g_edeThing[g_dog].kind && o[i].why[ED_CH_MOVE] == ED_OK) return (int)o[i].placeVa;
    return 0;
}
static void Several(void)
{
    static EdsChange c[64]; static NthList none, theirs; EdsChange o[2]; float dog[3], p[3]; int i, k, got, two; unsigned va, was2, x;
    if (g_dog < 0) return;
    system("rmdir /s /q out\\edpacks 2>nul"), CreateDirectoryA("out\\edpacks", NULL), strcpy_s(g_cuDir, sizeof g_cuDir, "out\\edpacks");
    g_cuEnabled = 1, g_playOk = 1, g_ready = 1, NoMaker(), memset(&g_nt, 0, sizeof g_nt), memset(g_cuOn, 0, sizeof g_cuOn);
    // the own mod: the dog moved and turned
    NewRoom(); MoveDog(); g_edeSt.sel = g_dog; T(EdeTurnTo(1)); EdeDone(); EdePlace(g_dog, dog); SaveIt(); T(!strcmp(g_cuOn[0], "My Edit 1") && g_edeChanges.n == 4); T(ReadPack() == 4); Leave();
    // another mod above it holds the dog, and a thing of another room
    Unread(); two = OtherDog(); T(two); if (!two) return; va = two, memcpy(&was2, (void *)(ULONG_PTR)va, 4);
    o[0] = OneCh(g_edeThing[g_dog].placeVa, 77.0f, EDS_PLACE), o[1] = OneCh(va, 88.0f, EDS_PLACE), PutLists("Other", o, 2);
    ListIs("Other", "My Edit 1", ""); T(ReadPack() == 2 && g_plcLostN == 4 && !g_rRefused);
    // opened: the own mod's four numbers, also those that are not in force; nothing of the other; "the original" is the game's own
    Room(); OpenEd(); T(!strcmp(g_edePack, "My Edit 1") && g_edeChanges.n == 4 && !EdcNow(&g_edeChanges, va, NULL)); EdePlace(g_dog, p); T(p[0] == dog[0] && p[1] == dog[1] && p[2] == dog[2] && NR(EdeTurnOf(g_dog), 1, 1e-4));
    T(EdcHas(&g_edeChanges, g_edeThing[g_dog].placeVa) && !memcmp(&EdcHas(&g_edeChanges, g_edeThing[g_dog].placeVa)->stock, &g_edeThing[g_dog].place[0], 4)); T(EdcStock(&g_edeChanges, va) == was2 && EdcStock(&g_edeChanges, g_edeThing[g_dog].placeVa) == *(const unsigned *)o[0].old);
    // changed, tried as the list of that mod, saved: it is the first now, the other one stays on; it has its own four numbers and no more
    g_edeSt.sel = g_dog; T(EdeTurnTo(2)); EdeDone(); k = g_plays; EdePlay(); T(g_plays == k + 1 && g_playWhole && !strcmp(g_playOwn, "My Edit 1") && g_playN == 4); Tick(10);
    OpenEd(); T(g_edeChanges.n == 4); SaveIt(); T(!strcmp(g_cuOn[0], "My Edit 1") && !strcmp(g_cuOn[1], "Other") && !g_cuOn[2][0] && Said("My Edit 1") && !Said("off"));
    got = FileOf("My Edit 1", c, 64); T(got == 4); for (i = 0; i < got; ++i) T(c[i].va != va); T(ReadPack() == 5 && g_plcLostN == 1); memcpy(&x, (void *)(ULONG_PTR)va, 4); T(!memcmp(&x, o[1].now, 4)); T(!memcmp((void *)(ULONG_PTR)g_edeThing[g_dog].placeVa, &dog[0], 4)); Leave();
    // left as it was: its steps can still be undone, also when the order is another one again
    OpenEd(); T(g_edeChanges.nSteps > 0 && g_edeChanges.n == 4); Leave(); ListIs("Other", "My Edit 1", ""); T(ReadPack() == 2); OpenEd(); T(g_edeChanges.nSteps > 0 && g_edeChanges.n == 4); Leave();
    // the game has not read its lists (off after an error, a file refused): the editor's own list has them all, none is lost by a save
    Unread(); Room(); OpenEd(); T(!strcmp(g_edePack, "My Edit 1") && g_edeChanges.n == 4); g_edeSt.sel = g_dog; T(EdeTurnTo(3)); SaveIt(); T(FileOf("My Edit 1", c, 64) == 4); Leave();
    g_cuEnabled = 0; Room(); OpenEd(); T(g_edeChanges.n == 4); Leave(); g_cuEnabled = 1;
    // a number of the own mod that the reader never judged (changed by hand, and kept out by the mod above): the list does not take it, that pack stays, a save makes a new one
    {
        const unsigned sum = FileSum("My Edit 1\\places\\1 places.patch.txt"); char q[MAX_PATH]; unsigned len; unsigned char *b; FILE *f; EdsChange odd; static PlcWord w[64];
        snprintf(q, sizeof q, "%s\\My Edit 1\\places\\1 places.patch.txt", g_cuDir), b = EdwRead(q, 1 << 20, &len); T(b && sum);
        for (i = 0; i < 2; ++i) {
            odd = OneCh(g_edeThing[g_dog].placeVa, i ? 1.0e9f : 55.0f, EDS_PLACE), memcpy(odd.old, o[0].old, 4), PutLists("My Edit 1", &odd, 1), ListIs("Other", "My Edit 1", ""); T(ReadPack() == 2 && g_plcLostN == 1 && !g_rRefused && PlcWordsOf(1, w, 64) == 1 && w[0].out);
            Room(); OpenEd(); T(i ? !g_edePack[0] && !g_edeChanges.n : !strcmp(g_edePack, "My Edit 1") && g_edeChanges.n == 1); Leave();
        }
        f = fopen(q, "wb"); T(f != NULL); if (f) fwrite(b, 1, len, f), fclose(f); free(b); T(FileSum("My Edit 1\\places\\1 places.patch.txt") == sum);
    }
    // two of the editor's own: the first of them; a new pack goes before both and none goes off
    ListIs("Other", "", ""); ReadPack(); NewRoom(); ListIs("Other", "", ""); Turned(2.5f); SaveIt(); T(!strcmp(g_cuOn[0], "My Edit 2") && !strcmp(g_cuOn[1], "Other")); Leave();
    ListIs("Other", "My Edit 2", "My Edit 1"); ReadPack(); Room(); OpenEd(); T(!strcmp(g_edePack, "My Edit 2") && g_edeChanges.n == 1 && NR(EdeTurnOf(g_dog), 2.5, 1e-4)); Turned(6); g_ready = 0; EdeSaveNew(); g_ready = 1; T(!strcmp(g_cuOn[0], "My Edit 3") && !strcmp(g_cuOn[1], "Other") && !strcmp(g_cuOn[2], "My Edit 1") && !g_cuOn[3][0] && Said("Saved as \"") && Said("My Edit 2\" is off")); Leave();
    // none of the editor's: a new list; the list of a mod that went off with changes not saved: tried as one that is on no list
    ListIs("Other", "", ""); ReadPack(); OpenEd(); T(!g_edePack[0] && !g_edeChanges.n); Leave();
    ListIs("Other", "My Edit 1", ""); ReadPack(); OpenEd(); T(g_edeChanges.n == 4); g_edeSt.sel = g_dog; T(EdeTurnTo(8)); EdeDone(); Leave(); ListIs("Other", "", ""); ReadPack(); OpenEd(); T(!strcmp(g_edePack, "My Edit 1")); k = g_plays; EdePlay(); T(g_plays == k + 1 && !g_playWhole && g_playN == 4); Tick(10); OpenEd(); SaveIt(); T(!strcmp(g_cuOn[0], "My Edit 1") && !strcmp(g_cuOn[1], "Other")); Leave();
    // new things of the other mod: they stay as long as the own one has none, and then nothing is said; with some of its own they are off, and it says so once
    memset(&theirs, 0, sizeof theirs), theirs.id = 5, theirs.n = 1, theirs.t[0].world = 2, theirs.t[0].room = 4, theirs.t[0].slot = 3, theirs.t[0].type = 10, theirs.t[0].x = 300; PutThings("Other", &theirs), g_nt = theirs;
    ListIs("Other", "My Edit 1", ""); ReadPack(); Room(); OpenEd(); T(g_edeOther.n == 1 && g_edeN == g_edeStock + 1); g_edeSt.sel = g_dog; T(EdeTurnTo(9)); SaveIt(); T(Said("My Edit 1") && !Said("off") && g_edeOther.n == 1);
    p[0] = 500, p[1] = 0, p[2] = 300; T(EdnAdd(&g_edeChanges, 2, 4, NTH_ENEMY, EDN_DEF_ENEMY, p, 0, NULL, NULL, &k) == EDC_OK); EdeDone(); T(!g_edeOther.n && g_edeN == g_edeStock + 1); SaveIt(); T(Said("Saved as \"The My Edit 1\"") || Said("Saved as \"My Edit 1\"")); T(Said("The new things of \"The Other\" are off now"));
    T(EdwThings(g_cuDir, "My Edit 1", &g_nt) && g_nt.n == 1 && g_nt.id == g_edeId); g_edeSt.sel = g_dog; T(EdeTurnTo(10)); SaveIt(); T(Said("My Edit 1") && !Said("off")); T(FileOf("My Edit 1", c, 64) > 4); Leave();
    // ... the own one below the other: its new things are in the list, though the other's are the ones that are made
    ListIs("Other", "My Edit 1", ""); g_nt = theirs; ReadPack(); Room(); OpenEd(); T(g_edeMine.n == 1 && !g_edeOther.n && g_edeId && g_edeId != 5); Leave(); PutThings("Other", &none);
    NoMaker(), Unread(), memset(&g_nt, 0, sizeof g_nt), memset(g_cuOn, 0, sizeof g_cuOn), g_edePack[0] = 0; system("rmdir /s /q out\\edpacks");
}

static void Paint(void)  // v3.118.0: "Paint this"
{
    float d[3], l, e; EdeOut o, more; int k, f;
    New(); S.st = EDE_LOOK, S.sel = -1; I.row = I.hover = -1, I.pad = 0; Idle();
    T(Tap(EDE_K_PAINT) == EDE_O_PAINT && !O.mid && S.st == EDE_LOOK); Idle(); T(!(Tap(EDE_K_PA) & EDE_O_PAINT)); Idle();
    On(EDE_K_CTRL); T(!(Tap(EDE_K_PAINT) & EDE_O_PAINT)); Off(EDE_K_CTRL), Idle(); On(EDE_K_MR), Idle(); T((Tap(EDE_K_PAINT) & EDE_O_PAINT) && O.mid); Off(EDE_K_MR), Idle();
    I.row = -2; T(Tap(EDE_K_PAINT) == EDE_O_PAINT && O.mid); I.row = -1, Idle(); I.pad = 1; T(Tap(EDE_K_PAINT) == EDE_O_PAINT && O.mid); I.pad = 0, Idle();
    for (k = EDE_LOOK; k < EDE_STATES; ++k) { New(); S.st = k, S.sel = k == EDE_LOOK ? -1 : 0, S.byPad = 1; I.row = I.hover = -1; Idle(); f = Tap(EDE_K_PAINT) & EDE_O_PAINT; T(!f == !(k == EDE_LOOK || k == EDE_CHOSEN || k == EDE_PANEL) && S.st == k); Off(EDE_K_PAINT), Idle(); }
    // the real editor: no receiver = no line, no word; an old Studio = a grey line with its reason; else the line, the key and the help
    g_pvState = TPK_PV_NONE; Room(); OpenEd(); T(RowOf(EDE_R_PAINT) < 0); g_mhSay[0] = 0; VkTap('P'); T(!g_pvN && !g_mhSay[0] && EdeHelpText(EDE_LOOK, 0, 0, 0, 0) == EDE_T_H_LOOK); f = g_edeRows; Leave();
    g_pvState = TPK_PV_OLD; Room(); OpenEd(); k = RowOf(EDE_R_PAINT); T(k == g_edeRows - 2 && g_edeRows == f + 1 && !g_edeRow[k].on && strstr(g_edeRow[k].why, "newer SH4 Texture Studio")); g_mhSay[0] = 0; VkTap('P'); T(!g_pvN && Said("newer SH4 Texture Studio") && EdeHelpText(EDE_LOOK, 0, 0, 0, 0) == EDE_T_H_LOOK);
    g_pvState = TPK_PV_KNOWS; Tick(1); T(g_edeRow[RowOf(EDE_R_PAINT)].on && EdeHelpText(EDE_LOOK, 0, 0, 0, 0) == EDE_T_HP_LOOK && EdeHelpText(EDE_LOOK, 0, 0, 1, 0) == EDE_T_P_LOOK);  // (it was opened meanwhile)
    g_edeCam.moved = 1, g_edeCam.yaw = 0.3f, g_edeCam.pitch = 0.2f; Tick(2); At(900, 200); Tick(2); g_mhSay[0] = 0; VkTap('P');
    T(g_pvN == 1 && Said("Open SH4 Texture Studio") && g_pv.stage == 2 && g_pv.room == 4 && !g_pv.half && g_edeOn);
    T(NR(g_pv.yaw, 0.3, 1e-4) && NR(g_pv.pitch, 0.2, 1e-4) && NR(g_pv.eye[0], g_edeCam.pos[0], 0.01) && NR(g_pv.eye[1], g_edeCam.pos[1], 0.01) && NR(g_pv.eye[2], g_edeCam.pos[2], 0.01));
    T(EdeRay(&g_edeLens, 900, 200, d) && NR(d[0], g_pv.dir[0], 1e-5) && NR(d[1], g_pv.dir[1], 1e-5) && NR(d[2], g_pv.dir[2], 1e-5) && NR(d[0] * d[0] + d[1] * d[1] + d[2] * d[2], 1, 1e-4));
    {   // fov and aspect: the ray of the picture's upper edge lies half of fov above the middle, the one of its side half of the width
        float m[3], u[3], r[3]; const float W2 = FxW(), H2 = FxH();
        EdeRay(&g_edeLens, g_edeLens.cx, g_edeLens.cy, m), EdeRay(&g_edeLens, g_edeLens.cx, g_edeLens.cy - 0.5f * H2, u), EdeRay(&g_edeLens, g_edeLens.cx + 0.5f * W2, g_edeLens.cy, r);
        T(NR(acos(m[0] * u[0] + m[1] * u[1] + m[2] * u[2]), 0.5 * g_pv.fov, 1e-3) && NR(tan(acos(m[0] * r[0] + m[1] * r[1] + m[2] * r[2])) / tan(0.5 * g_pv.fov), g_pv.aspect, 1e-2));
        T(NR(g_pv.pitch, asin(m[1]), 1e-3) && g_pv.pitch > 0);  // + looks down (y down)
    }
    if (g_pv.hasHit) { for (l = 0, k = 0; k < 3; ++k) e = g_pv.hit[k] - g_pv.eye[k], l += e * e; l = sqrtf(l); for (k = 0; k < 3; ++k) T(NR((g_pv.hit[k] - g_pv.eye[k]) / (l > 0 ? l : 1), g_pv.dir[k], 1e-3)); }
    g_pvState = TPK_PV_OPEN; g_mhSay[0] = 0; memset(&o, 0, sizeof o), memset(&more, 0, sizeof more); o.row = RowOf(EDE_R_PAINT); EdeRowDo(&o, 1, &more);
    T(g_pvN == 2 && Said("shows this place now") && EdeRay(&g_edeLens, 0.5f * FxW(), 0.5f * FxH(), d) && NR(d[0], g_pv.dir[0], 1e-5) && NR(d[2], g_pv.dir[2], 1e-5));
    g_pvOk = 0; g_mhSay[0] = 0; VkTap('P'); T(g_pvN == 3 && Said("could not be handed over")); g_pvOk = 1;
    g_edeLens.ok = 0, g_mhSay[0] = 0; EdePaint(1, 1); T(g_pvN == 3 && Said("could not be handed over"));
    T(!g_edeChanges.nSteps); Leave(); g_pvState = 0;
}

int main(int argc, char **argv)
{
    int n0;
    SetUnhandledExceptionFilter(Crash);
    const int r = (setvbuf(stdout, NULL, _IONBF, 0), menu_host_main());
    if (r == 2) return 2;  // (the block does not lie where the game's numbers are)
    printf("the menu's own checks with the editor in: %d, %d failed\n", n, bad), n0 = n;
    PureState(), PureCamera(), PureRest(), PureRing(), printf("pure: %d\n", n - n0), n0 = n;
    Host(argc > 1 ? argv[1] : "sh4.exe"), printf("host: %d\n", n - n0), n0 = n;
    Packs(), printf("packs: %d\n", n - n0), n0 = n;
    NewThings(), WallMan(), LowTexts(), printf("new things: %d\n", n - n0), n0 = n;
    Rings(), printf("ring: %d\n", n - n0), n0 = n;
    Names(), printf("names: %d\n", n - n0), n0 = n;
    Several(), printf("several mods: %d\n", n - n0), n0 = n;
    Paint(), printf("paint: %d\n", n - n0), n0 = n;
    Words(), printf("words checks: %d\n", n - n0);
    printf("editor_test: %d checks, %d failed%s\n", n, bad, r ? " (menu_host_test said no)" : "");
    return bad || r ? 1 : 0;
}
