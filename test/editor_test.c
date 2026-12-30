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
static PlcWord *g_plcW; static int g_plcN;
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include "../src/edsave.inc"
// ---- v3.111.0: what "Play it" and "Save as a pack" ask of custom.inc, packrows.inc, places.inc and edplay.inc
#define CU_NAME_MAX 160
static char g_cuActive[CU_NAME_MAX], g_cuDir[MAX_PATH]; static int g_cuEnabled = 1; static volatile long g_cuRescanAsk; static PlcU64 g_plcKey;
static int g_edy, g_stops, g_ticks, g_plays, g_playOk = 1, g_playN, g_playWhole, g_playStage, g_playRoom, g_applies; static EdsChange g_playC[4096];
static void EdyStop(const char *why) { (void)why, ++g_stops; }
static void EdyTick(void) { ++g_ticks; }
static const char *EdyWhy(void) { return "Not here, or not at this moment."; }
static int EdyStart(const EdsChange *c, int n, int whole, int stage, int room) { ++g_plays, g_playN = n, g_playWhole = whole, g_playStage = stage, g_playRoom = room; if (n > 0) memcpy(g_playC, c, n * sizeof *c); return g_playOk; }
static int PlcExe(unsigned *size, PlcU64 *mark) { *size = 100, *mark = 200; return 1; }
static void PkPacksApply(const char *folder, int keySet, const char *from) { (void)keySet, (void)from, ++g_applies; strcpy_s(g_cuActive, sizeof g_cuActive, folder); }
static void PkPacksName(const char *folder, char *out, size_t cap) { _snprintf_s(out, cap, _TRUNCATE, "The %s", folder); }
#define EDE_NO_DEVICE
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
    New(); T(Tap(EDE_K_F5) == EDE_O_PLAY); T(Tap(EDE_K_PSTART) == EDE_O_PLAY);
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

// ================================================================ part 2: the real host in a made-up room: the floor y 0, a wall at x = 3000, both 8000 wide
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
    // the grey row
    Room(); F8(2); Tick(20); T(!EdeRowWhy()); M(0xFD5A90) = 1; T(EdeRowWhy() && !EdeOpen() && !g_edeOn); M(0xFD5A90) = 10; T(EdeRowWhy() != NULL); M(0xFD5A90) = 2; M(0x1084350) = 1; T(EdeRowWhy() != NULL); M(0x1084350) = 0; g_camLastM = g_baseM; T(EdeRowWhy() != NULL); g_camLastM = (float *)0x10843B0; g_mhText = 1; T(EdeRowWhy() != NULL); g_mhText = 0; g_mfLiveFault = 1; T(EdeRowWhy() != NULL); g_mfLiveFault = 0; T(!EdeRowWhy());
    KeyTap(1); Tick(8); T(EdeRowWhy() != NULL);
    // a pack's words: the editor reads the game's own
    { PlcWord pw; unsigned x = 0; const unsigned va = g_edeThing[g_dog].placeVa; memset(&pw, 0, sizeof pw); pw.va = va, pw.was = 0x12345678; g_plcW = &pw, g_plcN = 1; EdeWasBits(); T(EdeRd(NULL, va, &x, 4) && x == 0x12345678); T(EdeRd(NULL, va + 4, &x, 4) && x != 0x12345678); { unsigned y[3]; T(EdeRd(NULL, va - 4, y, 12) && y[1] == 0x12345678); } g_plcN = 0, g_plcW = NULL; T(EdeRd(NULL, va, &x, 4) && x != 0x12345678); T(!EdeRd(NULL, 0x10, &x, 4)); }
    for (i = 0; i < EDE_T_N; ++i) T(kEdeText[i] && kEdeText[i][0]); for (i = 0; i <= EDE_T_TEXT; ++i) T(strlen(kEdeText[i]) <= 40);
}
// ================================================================ v3.111.0: "Play it", "Save as a pack", and what the editor starts from
static PlcMap g_rMap; static PlcWord g_rW[4096];
static int R_Put(unsigned char *at, unsigned va, unsigned v) { (void)va; memcpy(at, &v, 4); return 1; }
static void Unread(void) { if (g_plcN) PlcBack((BYTE *)PLC_LO, g_plcW, g_plcN, R_Put); g_plcN = 0, g_plcW = g_rW; }
static int ReadPack(void)                      // as the game does at the next frame: the lists of the pack in use, by the real reader, into the game's numbers
{
    static const char *const kF[2] = { "1 places", "2 more" }; char q[MAX_PATH]; unsigned start[PLC_STARTS], len; PlcResult res; int i, n = 0;
    Unread();
    for (i = 0; i < PLC_STARTS; ++i) start[i] = *(unsigned *)(ULONG_PTR)((i >= 13 ? ED_SCRIPTS_2 : ED_SCRIPTS_1) + 4 * (i % 13));
    if (!PlcMapMake(&g_rMap, (BYTE *)PLC_LO, start, PLC_STARTS)) return -1;
    for (i = 0; i < 2 && g_cuActive[0]; ++i) {
        unsigned char *b; snprintf(q, sizeof q, "%s\\%s\\places\\%s.patch.txt", g_cuDir, g_cuActive, kF[i]);
        if ((b = EdwRead(q, 1 << 20, &len)) == NULL) continue;
        if (!PlcParse(b, len, 100, 200, (BYTE *)PLC_LO, &g_rMap, g_rW + n, 4096 - n, &res)) { printf("  the reader refuses %s: %s\n", q, kPlcWhy[res.why]); free(b); return -1; }
        n += res.n, free(b);
    }
    if (n && !PlcWrite((BYTE *)PLC_LO, &g_rMap, g_rW, n, R_Put)) return -1;
    return g_plcN = n;
}
static void MoveDog(void) { HoldDog(); g_mlNow = 0; Tick(3); T(g_edeSt.st == EDE_CHOSEN && EdcNow(&g_edeChanges, g_edeThing[g_dog].placeVa, NULL)); }
static int Said(const char *s) { return strstr(g_mhSay, s) != NULL; }
static unsigned FileSum(const char *rel) { char q[MAX_PATH]; unsigned len, s; unsigned char *b; snprintf(q, sizeof q, "%s\\%s", g_cuDir, rel); b = EdwRead(q, 1 << 20, &len); s = b ? (unsigned)PlcFnv(PLC_FNV0, b, len) : 0; free(b); return s; }
static void Leave(void) { MfCloseSoon(), Tick(10); T(!MfOpen() && !g_edeOn && BodyKept()); }
static void Packs(void)
{
    float stock[3], a[3], b[3]; unsigned sum, was; int i, k; FILE *f; char q[MAX_PATH];
    if (g_dog < 0) return;
    system("rmdir /s /q out\\edpacks 2>nul"), CreateDirectoryA("out\\edpacks", NULL), strcpy_s(g_cuDir, sizeof g_cuDir, "out\\edpacks"), g_plcW = g_rW, g_plcN = 0;
    // nothing changed: nothing to save; the trial is asked and says why it cannot be; the menu stays
    Room(); g_stops = 0; OpenEd(); T(g_stops == 1); EdeSave(); T(Said("nothing to save") && !g_applies && !g_cuActive[0]); g_playOk = 0, EdePlay(), Tick(2); T(g_plays == 1 && g_playN == 0 && !g_playWhole && Said("Not here") && g_edeOn); g_playOk = 1;
    memcpy(stock, g_edeThing[g_dog].place, sizeof stock);
    // moved, tried: the menu closes, the trial gets the whole list; the changes stay
    MoveDog(); EdePlace(g_dog, a); EdePlay(); Tick(10); T(g_plays == 2 && g_playN == 3 && !g_playWhole && g_playStage == 2 && g_playRoom == 4 && !MfOpen() && !g_edeOn && BodyKept()); T(!memcmp(g_playC[0].now, &a[0], 4) && !memcmp(g_playC[0].old, &stock[0], 4));
    g_edy = 0, g_ticks = 0; Tick(5); T(!g_ticks); g_edy = 1; Tick(5); T(g_ticks == 5); g_edy = 0;
    // saved: a new pack, in use, no question at leaving; the real reader takes it and the game's numbers are the ones shown
    OpenEd(); T(EdcNow(&g_edeChanges, g_edeThing[g_dog].placeVa, NULL)); g_edeSt.dirty = 1; EdeSave(); T(g_applies == 1 && !strcmp(g_cuActive, "My Edit 1") && !strcmp(g_edePack, "My Edit 1") && Said("My Edit 1") && !Said("off") && !g_edeSt.dirty);
    T(ReadPack() == 3); T(!memcmp((void *)(ULONG_PTR)g_edeThing[g_dog].placeVa, &a[0], 4)); Tick(2); { float x; T(EdeRd(NULL, g_edeThing[g_dog].placeVa, &x, 4) && x == stock[0]); }   // (read again while the editor is open: it still sees the game's own)
    KeyTap(1); KeyTap(1); Tick(8); T(!MfOpen());
    // opened again: the same list, and its steps can still be undone; then a second save into the same pack
    OpenEd(); T(g_edeChanges.at > 0 && !strcmp(g_edePack, "My Edit 1")); EdePlace(g_dog, b); T(a[0] == b[0] && a[2] == b[2]); g_edeSt.sel = g_dog; T(EdeTurnTo(EdeTurnOf(g_dog) + 1)); EdeDone(); sum = FileSum("My Edit 1\\places\\1 places.patch.txt"); EdeSave(); T(g_applies == 2 && !strcmp(g_cuActive, "My Edit 1") && sum != FileSum("My Edit 1\\places\\1 places.patch.txt")); T(ReadPack() == 4); Leave();
    // the game started anew: the list comes from the pack's numbers; "original" is the game's own place, not the pack's
    Room(); T(!g_edeInited); OpenEd(); T(g_edeChanges.n == 4 && !g_edeChanges.nSteps && !strcmp(g_edePack, "My Edit 1") && !g_edeSt.dirty); T(EdcCount(&g_edeChanges, 2, 4) == 1); EdePlace(g_dog, b); T(a[0] == b[0] && a[2] == b[2]); T(g_edeThing[g_dog].place[0] == stock[0] && !BodyKept());
    // back to the original and tried: the trial must take the pack's numbers out, so it gets an empty list that stands for all; saved: the pack holds nothing
    EdcRoomBack(&g_edeChanges, 2, 4), EdeDone(); T(!g_edeChanges.n && BodyKept()); i = g_plays; EdePlay(); Tick(10); T(g_plays == i + 1 && g_playN == 0 && g_playWhole && !MfOpen());
    OpenEd(); T(!g_edeChanges.n && !strcmp(g_edePack, "My Edit 1")); EdeSave(); T(!strcmp(g_cuActive, "My Edit 1") && Said("My Edit 1")); T(ReadPack() == 0); T(!memcmp((void *)(ULONG_PTR)g_edeThing[g_dog].placeVa, &stock[0], 4)); Leave();
    // changes that are not saved outlive another choice in Packs; saved ones do not: its pack is off, so the list is a new one
    OpenEd(); MoveDog(); Leave(); strcpy_s(g_cuActive, sizeof g_cuActive, ""); OpenEd(); T(g_edeChanges.n == 3 && !strcmp(g_edePack, "My Edit 1")); i = g_plays; EdePlay(); T(g_plays == i + 1 && !g_playWhole); Tick(10); OpenEd(); EdeSave(); T(!strcmp(g_cuActive, "My Edit 1")); T(ReadPack() == 3); Leave();
    strcpy_s(g_cuActive, sizeof g_cuActive, ""), Unread(); OpenEd(); T(!g_edeChanges.n && !g_edePack[0]); Leave();
    // somebody else's pack in use: only what is new goes into a pack of the editor's, and it says that the other one is off
    CreateDirectoryA("out\\edpacks\\Other", NULL), strcpy_s(g_cuActive, sizeof g_cuActive, "Other"); Room(); OpenEd(); T(!g_edeChanges.n && !g_edePack[0]); MoveDog(); i = g_plays; EdePlay(); T(g_plays == i + 1 && !g_playWhole && g_playN == 3); Tick(10); OpenEd(); EdeSave(); T(!strcmp(g_cuActive, "My Edit 2") && Said("\"The Other\" is off")); T(ReadPack() == 3); Leave();
    // a list of the pack changed by hand: it stays as it is, the changes go into a new pack
    f = fopen("out\\edpacks\\My Edit 2\\places\\1 places.patch.txt", "ab"), fputs("# mine\n", f), fclose(f); was = FileSum("My Edit 2\\places\\1 places.patch.txt"); OpenEd(); T(!strcmp(g_edePack, "My Edit 2")); g_edeSt.sel = g_dog; T(EdeTurnTo(1)); EdeSave(); T(!strcmp(g_cuActive, "My Edit 3") && was == FileSum("My Edit 2\\places\\1 places.patch.txt")); T(ReadPack() == 4); Leave();
    // a save that fails says so and loses nothing: a program holds the file
    OpenEd(); g_edeSt.sel = g_dog; T(EdeTurnTo(2)); g_edeSt.dirty = 1; k = g_applies; { HANDLE h = CreateFileA("out\\edpacks\\My Edit 3\\places\\1 places.patch.txt", GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL); EdeSave(); T(g_applies == k && g_edeSt.dirty && !Said("Saved") && !strcmp(g_edePack, "My Edit 3") && g_edeChanges.n == 4); CloseHandle(h); } EdeSave(); T(g_applies == k + 1 && Said("Saved")); ReadPack(); Leave();
    // the pack in use was cut off in the middle of a save: opened, it is whole again and read again
    snprintf(q, sizeof q, "%s\\My Edit 3\\places\\1 places.patch.txt", g_cuDir); { char q2[MAX_PATH]; snprintf(q2, sizeof q2, "%s.1a_2b_3.edold", q); T(MoveFileA(q, q2)); } Unread(); g_cuRescanAsk = 0, g_plcKey = 7; Room(); OpenEd(); T(GetFileAttributesA(q) != INVALID_FILE_ATTRIBUTES && g_cuRescanAsk == 1 && !g_plcKey); Leave(); T(ReadPack() == 4); OpenEd(); T(g_edeChanges.n == 4 && !strcmp(g_edePack, "My Edit 3")); Leave();
    // custom content off (a fault at the start): saved, and it says so; no folder: it says so
    g_cuEnabled = 0; OpenEd(); EdeSave(); T(Said("switched off")); g_cuEnabled = 1; g_cuDir[0] = 0; EdeSave(); T(Said("no folder")); Leave(); strcpy_s(g_cuDir, sizeof g_cuDir, "out\\edpacks");
    Unread(), g_cuActive[0] = 0; system("rmdir /s /q out\\edpacks");
}
static LONG WINAPI Crash(EXCEPTION_POINTERS *e)
{
    printf("FAIL: a crash, code %08lX at %p (%p), after %d checks\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress, (void *)e->ExceptionRecord->ExceptionInformation[1], n);
    return EXCEPTION_EXECUTE_HANDLER;
}
int main(int argc, char **argv)
{
    int n0;
    SetUnhandledExceptionFilter(Crash);
    const int r = (setvbuf(stdout, NULL, _IONBF, 0), menu_host_main());
    if (r == 2) return 2;  // (the block does not lie where the game's numbers are)
    printf("the menu's own checks with the editor in: %d, %d failed\n", n, bad), n0 = n;
    PureState(), PureCamera(), PureRest(), printf("pure: %d\n", n - n0), n0 = n;
    Host(argc > 1 ? argv[1] : "sh4.exe"), printf("host: %d\n", n - n0), n0 = n;
    Packs(), printf("packs: %d\n", n - n0);
    printf("editor_test: %d checks, %d failed%s\n", n, bad, r ? " (menu_host_test said no)" : "");
    return bad || r ? 1 : 0;
}
