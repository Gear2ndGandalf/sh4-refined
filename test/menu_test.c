// v3.86 M1: native test of src\menu_sim.h, the floating menu's pure half (test\build_menu_test.cmd): the way in (why not, Back held, the mute after
// closing), the state machine with every refusal, boxes and hit test, input bits with dead controls, repeats, focus, scrolling, drags, questions,
// saving; then the stock exe (read only): the bytes menu.inc checks, both draw lists, the pointer 0x62BD08 and 0x433F00's test; then menu.inc's words.
// Usage: out\menu_test.exe [path of the stock sh4.exe]
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../src/menu_fwd.h"
// the four widgets' geometry menu_sim.h takes from the look (hudstyle_sim.h: HstDialAt's rules, tested there)
#define HUDSTYLE_API_H
static int HstDialHit(float cx, float cy, float r, float x, float y) { return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= 1.18f * 1.18f * r * r; }
static float HstDialAt(float cx, float cy, float x, float y, float prev)
{
    float a = atan2f(x - cx, cy - y), u = (a + 2.3561945f) / 4.7123890f;
    if (u < 0) u = u < -1.0f / 6 ? 1.0f : 0.0f;
    if (u > 1) u = 1;
    return prev >= 0 && fabsf(u - prev) > 0.5f ? (prev > 0.5f ? 1.0f : 0.0f) : u;
}
static float HstBarAt(float x0, float x1, float x) { const float u = (x - x0) / (x1 - x0); return u < 0 ? 0 : u > 1 ? 1 : u; }
#define MENU_TEST_NO_PAINT
#include "../src/menu_sim.h"

static int bad, n;
#define T(c) do { ++n; if (!(c)) { ++bad; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
#define B(i) MFB(MFI_##i)

// ---------------------------------------------------------------- the draft's checks (INV_MHOST: 1166 with the ones for the dial, now the look's)
static void Draft(void)
{
    static const int kR[8][2] = { {640,480},{800,600},{1024,768},{1280,720},{1920,1080},{2560,1440},{3440,1440},{3840,2160} };
    unsigned char kind[12] = { MF_BAR, MF_SWITCH, MF_CHOICE, MF_BAR, MF_BAR, MF_BAR, MF_BAR, MF_BAR, MF_BAR, MF_BAR, MF_BAR, MF_BAR };
    MfGate g = { 1,1,6,2,1,0,0,0,0,1,0,0,0,0,0 }, q;
    MfHold h = { 0 }; MfMute m = { 1, 0 }; MfEdit e = { 0 }; MfGeo L; MfBox b; int i, s, d, k, x;
    T(MfWhyNot(&g) == MFW_OK);
#define W(f, v, w) q = g, q.f = v; T(MfWhyNot(&q) == w)
    W(ready, 0, MFW_OFF); W(front, 0, MFW_NOTFRONT); W(mode, 5, MFW_NOTPLAY); W(step, 1, MFW_NOTPLAY); W(state, 2, MFW_NOTPLAY);
    W(phase, 1, MFW_SCENE); W(movie, 1, MFW_SCENE); W(phase, 2, MFW_MENU); W(sub, 2, MFW_MENU); W(sub, -1, MFW_MENU); W(sub, 8, MFW_MENU);
    W(subReq, 1, MFW_MENU); W(picture, 2, MFW_MENU); W(loading, 1, MFW_LOAD); W(roomChange, 1, MFW_LOAD); W(dying, 1, MFW_DYING);
    W(allowed, 0, MFW_EVENT); W(fading, 1, MFW_FADE);
    // v3.91.2 MTEXT: a text's own overlay (sub-mode 1, phase 2, the photo, events holding the player) is no reason; between two pages it is tried again
    { MfGate o = g; o.sub = 1, o.phase = 2, o.picture = 2, o.allowed = 0; T(MfWhyNot(&o) == MFW_MENU); o.text = 1; T(MfWhyNot(&o) == MFW_OK); o.text = -1; T(MfWhyNot(&o) == MFW_EVENT && MfWaits(MFW_EVENT, MFQ_KEY));
      o.text = 1, o.dying = 1; T(MfWhyNot(&o) == MFW_DYING); o.dying = 0, o.loading = 1; T(MfWhyNot(&o) == MFW_LOAD); o.loading = 0, o.movie = 1; T(MfWhyNot(&o) == MFW_SCENE); }
    for (s = 0; s < 10; ++s) for (k = 1; k < 10; ++k) for (x = 0; x < 9; ++x) {
        const int page = x == 1 || x == 3 || x == 5 || x == 6, still = s == 0 || s == 3 || s == 8;
        T(MfTextStands(s, k, 0, 0, x) == (still && (page || k == 5 || k == 6) ? 1 : -1) && MfTextStands(s, k, 1, 0, x) == -1 && MfTextStands(s, k, 0, 1, x) == -1);
    }
    T(!MfHoldStep(&h, 1, 1, 0) && !MfHoldStep(&h, 1, 1, 499) && MfHoldStep(&h, 1, 1, 500) && !MfHoldStep(&h, 1, 1, 9000));
    T(!MfHoldStep(&h, 0, 1, 9001) && !MfHoldStep(&h, 1, 1, 9002) && !MfHoldStep(&h, 1, 0, 9100) && !MfHoldStep(&h, 1, 1, 9900));  // a cut-scene in the hold
    MfHoldStep(&h, 0, 1, 1); T(!MfHoldStep(&h, 1, 1, 0xFFFFFF00u) && MfHoldStep(&h, 1, 1, 0xFFFFFF00u + 500u));                   // the clock wraps
    MfHoldStep(&h, 0, 1, 1); T(!MfHoldStep(&h, 1, 0, 2) && !MfHoldStep(&h, 1, 1, 5000));                                        // held since before play
    T(MfMuteStep(&m, 1) && MfMuteStep(&m, 0) && MfMuteStep(&m, 0) && !MfMuteStep(&m, 0) && !m.on);
    m.on = 1, m.clean = 0; T(MfMuteStep(&m, 0) && MfMuteStep(&m, 1) && MfMuteStep(&m, 0) && MfMuteStep(&m, 0) && !MfMuteStep(&m, 0));
    T(MfStepBy(1.0f, 0.5f, 3.0f, 0.05f, 1) > 1.049f && MfStepBy(3.0f, 0.5f, 3.0f, 0.05f, 9) == 3.0f && MfSnap((float)sqrt(-1.0), 2, 3, 1) == 2.0f);
    for (i = 0; i < 8; ++i) for (s = 100; s <= 150; s += 25) for (d = 0; d <= 3; d += 3) for (k = 0; k < 4; ++k) {
        float px, py;
        MfLayout(kR[i][0], kR[i][1], s, (float)(k & 1), (float)(k >> 1), d, &L);
        T(L.win.x >= 0 && L.win.y >= 0 && L.win.x + L.win.w <= kR[i][0] + 0.5f && L.win.y + L.win.h <= kR[i][1] + 0.5f);
        T(L.vis >= 4 && L.rows.y + L.vis * MF_ROWH * L.u <= L.foot.y + 0.01f);
        MfTrackBox(&L, 0, &b); T(MfHit(&L, d, 12, 0, kind, b.x + b.w / 2, b.y + b.h / 2, &x) == MFH_TRACK && x == d);
        MfRowBox(&L, 1, &b);   T(MfHit(&L, d, 12, 0, kind, b.x + b.w / 2, b.y + b.h / 2, &x) == MFH_ROW && x == d + 1);
        MfPickBox(&L, 2, &b);  T(MfHit(&L, d, 12, 0, kind, b.x + 9 * L.u, b.y + b.h / 2, &x) == MFH_PREV && MfHit(&L, d, 12, 0, kind, b.x + b.w - 9 * L.u, b.y + b.h / 2, &x) == MFH_NEXT && x == d + 2);
        {   // v3.91 TABS: 13 tabs, each hit in its middle and wholly inside the window (the height worked out here, not asked of menu_sim.h)
            const float fit = (L.win.h / L.u - 16.0f) / 13.0f, p = fit < 49.0f ? fit : 49.0f;
            int t;
            T(MF_PAGES == 13 && MFP_N == 13 && p >= 30.0f);
            for (t = 0; t < 13; ++t) {
                const float ty = L.rail.y + (12.0f + p * ((float)t + 0.5f)) * L.u;
                T(ty + 0.5f * p * L.u <= L.win.y + L.win.h && MfHit(&L, d, 12, 0, kind, L.rail.x + 30 * L.u, ty, &x) == MFH_RAIL && x == t);
            }
        }
        T(MfHit(&L, d, 12, 0, kind, L.cross.x + 0.5f * L.cross.w, L.cross.y + 0.5f * L.cross.h, &x) == MFH_CLOSE && L.cross.y + L.cross.h <= L.rows.y);
        T(MfHit(&L, d, 12, 0, kind, L.head.x, L.head.y + 5, &x) == MFH_TITLE);
        T((MfHit(&L, d, 60, 0, kind, L.bar.x + 1, L.bar.y + 5, &x) == MFH_SCROLL) && L.bar.x + L.bar.w <= L.win.x + L.win.w);
        T(MfHit(&L, d, 12, 0, kind, -1.0f, 5.0f, &x) == MFH_NONE);
        px = py = 0.5f, MfPlaceOf(kR[i][0], kR[i][1], &L, L.win.x, L.win.y, &px, &py);
        T(fabsf(px - (float)(k & 1)) < 0.01f && (kR[i][1] - 32 * kR[i][1] / 720.0f - L.win.h <= 1.5f || fabsf(py - (float)(k >> 1)) < 0.06f));
    }
    MfLayoutPage(640, 480, 150, 1, 0.5f, 3, 1, &L); T(L.vis >= 4 && L.sample.h == 0); MfLayoutPage(1280, 720, 100, 1, 0.5f, 3, 1, &L); T(L.vis >= 4 && L.sample.h > 0 && L.dials.y >= L.sample.y + L.sample.h - 0.01f);
    T(MfScrollFor(11, 0, 4, 12) == 8 && MfScrollFor(2, 8, 4, 12) == 2 && MfScrollFor(-1, 0, 9, 3) == 0 && MfScrollFor(211, 0, 9, 212) == 203);
    MfEditTouch(&e, 3, 100); T(MfEditDue(&e, 3, 1, 5000) < 0 && MfEditDue(&e, 3, 0, 300) < 0 && MfEditDue(&e, 4, 1, 301) == 3 && MfEditDue(&e, 4, 0, 9999) < 0);
    MfEditTouch(&e, 3, 100); T(MfEditDue(&e, 3, 0, 700) == 3);
}

// ---------------------------------------------------------------- the state machine
static void Machine(void)
{
    MfSt s; int say, w, from, i; unsigned t;
    for (from = MFQ_KEY; from <= MFQ_PAUSE; ++from) for (w = 1; w < MFW_N; ++w) {   // every refusal, from every way in
        const int waits = MfWaits(w, from);
        memset(&s, 0, sizeof s); T(MfStAsk(&s, from, 100) && s.st == MFS_ASKED && !MfStOpen(&s) && !MfStAsk(&s, from, 101));
        i = MfStTick(&s, w, 0, 0, 110, &say);
        T(waits ? i == MFC_NONE && s.st == MFS_ASKED : i == MFC_REFUSE && say == w && s.st == MFS_CLOSED);
        if (waits) { T(MfStTick(&s, w, 0, 0, 1099, &say) == MFC_NONE && MfStTick(&s, w, 0, 0, 1100, &say) == MFC_REFUSE && say == w && s.st == MFS_CLOSED); }
        T((MfWhyText(w) == NULL) == (w == MFW_NOTPLAY || w == MFW_DYING || w == MFW_NOTFRONT));
    }
    T(MfWaits(MFW_MENU, MFQ_PAUSE) && !MfWaits(MFW_MENU, MFQ_KEY) && !MfWaits(MFW_SCENE, MFQ_KEY) && !MfWaits(MFW_DYING, MFQ_PAUSE));
    // the whole way
    memset(&s, 0, sizeof s); MfStAsk(&s, MFQ_KEY, 0);
    T(MfStTick(&s, MFW_OK, 0, 0, 1, &say) == MFC_OPEN); MfStTaken(&s, 0, 1); T(s.st == MFS_ASKED);        // the game said no this tick
    T(MfStTick(&s, MFW_OK, 0, 0, 17, &say) == MFC_OPEN); MfStTaken(&s, 1, 17); T(s.st == MFS_OPEN && MfStOpen(&s) && !s.started);
    T(MfStTick(&s, MFW_MENU, 1, 0, 33, &say) == MFC_NONE); T(MfStStart(&s) && !MfStStart(&s) && s.started);
    T(MfStTick(&s, MFW_MENU, 1, 1, 90000, &say) == MFC_NONE);                                              // open for long; the scene test is only for the start
    T(MfStLeave(&s) && s.st == MFS_LEAVING && MfStOpen(&s) && !MfStLeave(&s)); T(MfStTick(&s, MFW_MENU, 0, 0, 90017, &say) == MFC_LEFT && s.st == MFS_CLOSED && !MfStOpen(&s));
    T(MfStTick(&s, MFW_OK, 0, 0, 90033, &say) == MFC_NONE && !MfStLeave(&s) && !MfStStart(&s));
    // the game goes on refusing though nothing speaks against it
    memset(&s, 0, sizeof s); MfStAsk(&s, MFQ_PAD, 0);
    for (t = 0; t < 1000; t += 16) T(MfStTick(&s, MFW_OK, 0, 0, t, &say) == MFC_OPEN);
    T(MfStTick(&s, MFW_OK, 0, 0, 1000, &say) == MFC_REFUSE && say == MFW_EVENT && s.st == MFS_CLOSED);
    // a load that ends late still gets one try
    MfStAsk(&s, MFQ_KEY, 0); T(MfStTick(&s, MFW_LOAD, 0, 0, 999, &say) == MFC_NONE && MfStTick(&s, MFW_OK, 0, 0, 1200, &say) == MFC_OPEN);
    s.st = MFS_CLOSED;
    // a scene, a death or a door between the request and the first call
    MfStAsk(&s, MFQ_KEY, 0), MfStTaken(&s, 1, 0); T(MfStTick(&s, MFW_SCENE, 1, 1, 16, &say) == MFC_CANCEL && s.st == MFS_CLOSED);
    MfStAsk(&s, MFQ_KEY, 0), MfStTaken(&s, 1, 0); T(MfStTick(&s, MFW_MENU, 1, 0, 1999, &say) == MFC_NONE && MfStTick(&s, MFW_MENU, 1, 0, 2000, &say) == MFC_CANCEL);
    // another module took the overlay, or a load threw it away
    MfStAsk(&s, MFQ_KEY, 0), MfStTaken(&s, 1, 0), MfStStart(&s); T(MfStTick(&s, MFW_MENU, 0, 0, 50, &say) == MFC_FORGET && s.st == MFS_CLOSED);
    // from the pause menu: straight to OPEN
    memset(&s, 0, sizeof s); MfStTaken(&s, 1, 5); T(s.st == MFS_OPEN && s.t0 == 5);
}

// ---------------------------------------------------------------- rows for the controller
static float g_v[400]; static int g_live[400], g_save[400], g_lock[400], g_onlySave;
static float Get(int a) { return g_v[a]; }
static void Set(int a, float v, int save) { if (save) ++g_save[a]; else ++g_live[a]; if (save || !g_onlySave) g_v[a] = v; }
static const char *Why(int a) { return g_lock[a] ? "Not here" : NULL; }
static const char *const kCh[4] = { "Easy", "Normal", "Hard", "Nightmare" };
#define ROW(k, w, f, lo, hi, st, bg, df, a, nm, cn) { "Row", "Help", 0, k, w, f, lo, hi, st, bg, df, NULL, Get, Set, Why, a, nm, cn, 0, 0 }
static const MfRow kRow[] = {
    ROW(MF_DIAL, 0, 0, 0, 300, 10, 50, 100, 0, NULL, 0), ROW(MF_DIAL, 0, 0, 10, 1000, 10, 50, 100, 1, NULL, 0),
    ROW(MF_BAR, 0, 0, 1, 100, 1, 10, -1, 2, NULL, 0), ROW(MF_SWITCH, 0, 0, 0, 1, 1, 1, 0, 3, NULL, 0), ROW(MF_CHOICE, 0, 0, 0, 0, 1, 1, 1, 4, kCh, 4),
    ROW(MF_CHOICE, 0, MFR_ASK, 0, 0, 1, 1, 1, 5, kCh, 4), ROW(MF_HEAD, 0, 0, 0, 0, 0, 0, 0, 6, NULL, 0), ROW(MF_ITEM, 1, MFR_ASK | MFR_QUEUED, 0, 0, 0, 0, 0, 7, NULL, 0),
    ROW(MF_ACTION, 0, 0, 0, 0, 0, 0, 0, 8, NULL, 0) };
#define RN ((int)(sizeof kRow / sizeof kRow[0]))
static const MfRow *g_rp[MF_MAXROWS]; static unsigned char g_kd[MF_MAXROWS]; static MfPage P; static MfUi U; static MfGeo G; static MfInput I; static unsigned g_t;
static void Start(void)
{
    int i;
    memset(g_v, 0, sizeof g_v), memset(g_live, 0, sizeof g_live), memset(g_save, 0, sizeof g_save), memset(g_lock, 0, sizeof g_lock), g_onlySave = 0;
    g_v[0] = 100, g_v[1] = 100, g_v[2] = 50, g_v[4] = 1, g_v[5] = 1;
    for (i = 0; i < RN; ++i) g_rp[i] = &kRow[i], g_kd[i] = kRow[i].kind;
    P.rows = g_rp, P.kind = g_kd, P.n = RN, P.nDial = 2;
    memset(&I, 0, sizeof I), g_t = 1000;
    MfUiInit(&U, 1, 0.5f), MfLayoutPage(1280, 720, 100, 1, 0.5f, 2, 0, &G), MfUiFit(&U, &P, &G);
}
static int Do(unsigned live, unsigned dt)  // one tick with these controls down
{
    static unsigned was;
    int ev;
    I.press = live & ~was, I.live = live, was = live, g_t += dt;
    ev = MfUiStep(&U, &G, &P, &I, 1280, 720, g_t);
    I.moved = I.wheel = 0;
    return ev;
}
static int Tap(unsigned c) { const int ev = Do(c, 16); return ev | Do(0, 400); }
static void At(float x, float y) { I.mx = x, I.my = y, I.moved = 1; }
static void Focus(void)
{
    int i, ev, k;
    MfBox b; float cx, cy, r;
    Start(); T(U.focus == 0);
    Tap(B(PD)); T(U.focus == 1); for (i = 0; i < 4; ++i) Tap(B(KD)); T(U.focus == 5); Tap(B(SD)); T(U.focus == 7);  // over the heading
    Tap(B(PD)); T(U.focus == 8); Tap(B(PD)); T(U.focus == 0); Tap(B(PU)); T(U.focus == 8);                         // wraps both ways
    Do(B(PU), 16); for (i = 0; i < 200; ++i) Do(B(PU), 16); T(U.focus == 0); Do(0, 16);                              // a held one stops at the end
    // left / right change, with a repeat and the big step
    Tap(B(PR)); T(g_v[0] == 110 && g_live[0] == 1); Do(0, 600); T(g_save[0] == 1);
    Do(B(PR), 16); T(g_v[0] == 120); Do(B(PR), 300); T(g_v[0] == 120); Do(B(PR), 16); Do(B(PR), 90); T(g_v[0] == 120 || g_v[0] == 130);
    for (i = 0; i < 100; ++i) Do(B(PR), 16); T(g_v[0] >= 180); for (i = 0; i < 200; ++i) Do(B(PR), 16); T(g_v[0] == 300 && g_save[0] == 1);
    Do(0, 16); Do(0, 600); T(g_save[0] == 2);                                                                      // one write for the whole hold
    // reset; no normal value (Health); grey
    Tap(B(Y)); T(g_v[0] == 100); U.focus = 2; ev = Tap(B(Y)); T((ev & MFE_S_DENY) && g_v[2] == 50);
    g_lock[2] = 1; ev = Tap(B(PR)); T((ev & MFE_S_DENY) && g_v[2] == 50 && !g_live[2]); ev = Tap(B(A)); T(ev & MFE_S_DENY);
    Do(B(PR), 16); ev = 0; for (i = 0; i < 100; ++i) ev |= Do(B(PR), 16); T(!(ev & MFE_S_DENY)); Do(0, 16); g_lock[2] = 0;
    // a switch, a choice (wraps on a press), a change of the row writes at once
    U.focus = 3; Tap(B(A)); T(g_v[3] == 1 && g_save[3] == 1); Tap(B(PR)); T(g_v[3] == 1 && g_save[3] == 1); Tap(B(PL)); T(g_v[3] == 0 && g_save[3] == 2);
    U.focus = 4; ev = Tap(B(A)); T(g_v[4] == 2 && (ev & MFE_LIST)); Tap(B(PR)); T(g_v[4] == 3); Tap(B(PR)); T(g_v[4] == 0); Tap(B(PL)); T(g_v[4] == 3);
    U.focus = 2, k = g_save[2]; Do(B(PR), 16); Do(0, 16); T(g_save[2] == k); Do(B(PD), 16); T(g_save[2] == k + 1); Do(0, 16);
    // closing and pages: any page change writes first
    U.focus = 2, k = g_save[2]; Do(B(PR), 16); Do(0, 16); ev = Do(B(RB), 16); T((ev & MFE_PAGE) && U.page == 1 && g_save[2] == k + 1); Do(0, 16);
    U.focus = 5, ev = Do(B(LB), 16); T((ev & MFE_PAGE) && U.page == 0 && U.focus == 2); Do(0, 16);                    // the page's own place is kept
    T(Do(B(LB), 16) & MFE_PAGE); T(U.page == MF_PAGES - 1); Do(0, 16); U.page = 0;
    T(Do(B(B), 16) & MFE_CLOSE); Do(0, 16); T(Do(B(ESC), 16) & MFE_CLOSE); Do(0, 16); T(Do(B(KEY), 16) & MFE_CLOSE); Do(0, 16); T(Do(B(BACK), 16) & MFE_CLOSE); Do(0, 16); T(Do(B(MR), 16) & MFE_CLOSE); Do(0, 16);
    // a setter that keeps the value for save 1 only: the menu steps on from what was asked
    Start(); g_onlySave = 1; Do(B(PR), 16); Do(0, 16); Do(B(PR), 16); Do(0, 16); T(g_v[0] == 100 && MfUiVal(&U, &kRow[0], 0) == 120); Do(0, 700); T(g_v[0] == 120 && g_save[0] == 1);
    // the ini poll changes the same row while a change of ours waits: the later word wins, and is what gets written
    Start(); Do(B(PR), 16); T(g_v[0] == 110); g_v[0] = 250; T(MfUiVal(&U, &kRow[0], 0) == 250); Do(0, 700); T(g_v[0] == 250 && g_save[0] == 1);
    // the pointer: focus follows it only when it moved; the bar and the dial are dragged, also outside; saved once on release
    Start(); MfRowBox(&G, 1, &b); At(b.x + 5, b.y + 5); Do(0, 16); T(U.focus == 3); Tap(B(PU)); T(U.focus == 2); Do(0, 16); T(U.focus == 2);
    MfTrackBox(&G, 0, &b); At(b.x + 0.25f * b.w, b.y + 5); Do(B(ML), 16); T(U.grab == MFH_TRACK && fabsf(g_v[2] - 26) <= 1); k = g_save[2];
    At(5000, -900); Do(B(ML), 16); T(g_v[2] == 100 && U.focus == 2); At(-900, 5000); Do(B(ML), 16); T(g_v[2] == 1 && g_save[2] == k); Do(0, 16); T(!U.grab && g_save[2] == k + 1);
    Start(); MfDialAt(&G, 1, 2, &cx, &cy, &r); At(cx, cy - r); Do(B(ML), 16); T(U.grab == MFH_DIAL && fabsf(g_v[1] - 505) <= 10); At(cx + 3 * r, cy + 2.9f * r); Do(B(ML), 16); T(g_v[1] == 1000);
    At(cx - 3 * r, cy + 2.9f * r); Do(B(ML), 16); T(g_v[1] == 1000); Do(0, 16);                                       // never over the gap
    Start(); MfDialAt(&G, 0, 2, &cx, &cy, &r); At(cx, cy); Do(B(ML), 16); T(U.grab == MFH_DIAL && g_v[0] == 100); Do(0, 16); T(!g_save[0]);  // a click on the number changes nothing
    g_lock[1] = 1; MfDialAt(&G, 1, 2, &cx, &cy, &r); At(cx, cy - r); T(Do(B(ML), 16) & MFE_S_DENY); T(!U.grab && g_v[1] == 100); Do(0, 16);
    // the window by its title; the cross; an icon
    Start(); At(G.head.x + 40, G.head.y + 20); Do(B(ML), 16); T(U.grab == MFH_TITLE); At(G.head.x - 400, G.head.y + 20); Do(B(ML), 16); T(U.px < 0.5f); T(Do(0, 16) & MFE_PLACE); T(!U.grab);
    At(G.cross.x + 5, G.cross.y + 5); T(Do(B(ML), 16) & MFE_CLOSE); Do(0, 16); At(G.rail.x + 20, G.rail.y + (12 + 49 * 4 + 20) * G.u); T(Do(B(ML), 16) & MFE_PAGE); T(U.page == 4); Do(0, 16);
    // v3.88 M: the wheel turns a dial; over a bar, a switch, a choice, a line of a list or a label it changes nothing; pressing it does nothing
    Start(); for (k = 0; k < (RN - 2) * 5; ++k) {
        MfPickBox(&G, k / 5, &b); At(k % 5 ? b.x + (0.08f + 0.28f * (float)(k % 5 - 1)) * b.w : G.rows.x + 20, b.y + 0.5f * b.h);
        I.wheel = k & 1 ? 1 : -1; Do(0, 16); I.wheel = k & 1 ? 1 : -1; Do(0, 300); T(g_v[2] == 50 && g_v[3] == 0 && g_v[4] == 1 && g_v[5] == 1 && g_v[0] == 100 && U.ask < 0);
    }
    for (k = 0; k < 9; ++k) T(!g_live[k] && !g_save[k]);
    MfDialAt(&G, 0, 2, &cx, &cy, &r); At(cx, cy - 0.8f * r); I.wheel = 1; Do(0, 16); T(g_v[0] == 110); I.wheel = -1; Do(0, 16); I.wheel = -1; Do(0, 16); T(g_v[0] == 90 && !U.scroll); Do(0, 700); T(g_save[0] == 1);
    U.focus = 0, I.moved = 0; for (k = 0; k < 2; ++k) { Do(B(MM), 16); Do(B(MM), k ? 600 : 50); T(!U.hide); Do(0, 100); T(g_v[0] == 90 && !U.hide); }
    U.focus = 5; Tap(B(PR)); T(U.ask == 5); Do(B(MM), 16); Do(0, 16); T(U.ask == 5 && g_v[5] == 1); Tap(B(B));       // not even a question goes away
    U.focus = 0, g_v[0] = 40; Tap(B(Y)); T(g_v[0] == 100); g_v[0] = 40; Do(B(X), 16); T(U.hide); Do(B(X) | B(PR), 16); T(g_v[0] == 50 && U.hide); Do(0, 16); T(!U.hide);
    // a click on a choice's word goes on, wherever on it; only the left arrow steps back
    Start(); MfPickBox(&G, 2, &b); for (k = 0; k < 8; ++k) { static const float kAt[8] = { 0.2f, 0.35f, 0.49f, 0.51f, 0.7f, 0.85f, 0.97f, 0.5f }; const float v = g_v[4]; At(b.x + kAt[k] * b.w, b.y + 0.5f * b.h); Do(B(ML), 16); Do(0, 16); T(g_v[4] == (float)(((int)v + 1) % 4)); }
    for (k = 0; k < 4; ++k) { const float v = g_v[4]; At(b.x + (1 + 5 * (float)k) * G.u, b.y + 0.5f * b.h); Do(B(ML), 16); Do(0, 16); T(g_v[4] == (float)(((int)v + 3) % 4)); }
    // a question by mouse: a click anywhere on its word is the yes (not within 300 ms), the left arrow asks about the word before
    for (k = 0; k < 7; ++k) {
        static const float kAt[7] = { 0.12f, 0.25f, 0.4f, 0.5f, 0.7f, 0.9f, 0.99f };
        Start(); MfPickBox(&G, 3, &b); At(b.x + 0.9f * b.w, b.y + 0.5f * b.h); Do(B(ML), 16); T(U.ask == 5 && U.askTo == 2 && g_v[5] == 1); Do(0, 16);
        At(b.x + kAt[k] * b.w, b.y + 0.5f * b.h); Do(B(ML), 16); T(U.ask == 5 && U.askTo == 2 && !g_save[5]); Do(0, 400); T(U.ask == 5);
        Do(B(ML), 16); T(U.ask < 0 && g_v[5] == 2 && g_save[5] == 1); Do(0, 16); Do(B(ML), 16); T(U.ask == 5 && U.askTo == 3 && g_v[5] == 2); Do(0, 400);
        At(b.x + (2 + 3 * (float)k) * G.u, b.y + 0.5f * b.h); Do(B(ML), 16); T(U.ask < 0 && g_v[5] == 2); Do(0, 400); Do(B(ML), 16); T(U.ask == 5 && U.askTo == 1 && g_v[5] == 2 && g_save[5] == 1); Do(0, 16);
    }
    // a dial's number: held for a while, a little off its middle: nothing; moved out to the ring it turns
    Start(); MfDialAt(&G, 0, 2, &cx, &cy, &r); At(cx + 6, cy - 5); Do(B(ML), 16); for (k = 0; k < 20; ++k) { At(cx + 6 - 0.5f * (float)k, cy - 5); Do(B(ML), 16); T(g_v[0] == 100); } At(cx, cy - 0.9f * r); Do(B(ML), 16); T(g_v[0] == 150); Do(0, 16); T(g_save[0] == 1);
    // another window in front in the middle of a drag
    MfTrackBox(&G, 0, &b); At(b.x + 9, b.y + 9); Do(B(ML), 16); k = g_save[2]; MfUiDrop(&U, g_t); T(!U.grab && U.ask < 0 && g_save[2] == k + 1); Do(0, 16);
}
static void Questions(void)
{
    int ev;
    Start(); U.focus = 7; ev = Do(B(A), 16); T(U.ask == 7 && !(ev & MFE_ACT)); Do(0, 16); ev = Do(B(A), 16); T(U.ask == 7 && !(ev & MFE_ACT)); Do(0, 300);  // a double click is no answer
    ev = Do(B(A), 16); T((ev & MFE_ACT) && U.act == 7 && U.ask < 0); Do(0, 16);
    Tap(B(A)); T(U.ask == 7); ev = Do(B(B), 16); T(!(ev & MFE_CLOSE) && U.ask < 0); Do(0, 16); T(Do(B(B), 16) & MFE_CLOSE); Do(0, 16);  // No, then Close
    Tap(B(A)); T(U.ask == 7); Tap(B(PD)); T(U.ask < 0 && U.focus == 8); U.focus = 7; Tap(B(A)); I.wheel = 1; Do(0, 16); T(U.ask < 0);
    Tap(B(A)); T(U.ask == 7); Tap(B(Y)); T(U.ask < 0); Tap(B(A)); ev = Do(B(MR), 16); T(!(ev & MFE_CLOSE) && U.ask < 0); Do(0, 16);
    g_lock[7] = 1; ev = Tap(B(A)); T((ev & MFE_S_DENY) && !(ev & MFE_ACT) && U.ask < 0); g_lock[7] = 0;
    Tap(B(A)); g_lock[7] = 1; ev = Tap(B(A)); T(!(ev & MFE_ACT) && U.ask < 0); g_lock[7] = 0;                         // it became impossible meanwhile
    U.focus = 8; T(Tap(B(A)) & MFE_ACT); T(U.act == 8);
    // a choice that asks (Difficulty): each step asks about the next word, nothing is set before the answer
    U.focus = 5; Tap(B(PR)); T(U.ask == 5 && U.askTo == 2 && g_v[5] == 1 && !g_save[5] && !g_live[5]); Tap(B(PR)); T(U.ask == 5 && U.askTo == 3);
    ev = Tap(B(A)); T(g_v[5] == 3 && g_save[5] == 1 && U.ask < 0 && (ev & MFE_S_SET)); Tap(B(PL)); Tap(B(PL)); T(U.askTo == 1); Tap(B(B)); T(U.ask < 0 && g_v[5] == 3);
    Tap(B(PL)); T(U.askTo == 2); Tap(B(PR)); T(U.ask < 0 && g_v[5] == 3); Tap(B(Y)); T(U.ask == 5 && U.askTo == 1); Tap(B(A)); T(g_v[5] == 1);
}
// ---------------------------------------------------------------- the control that opened the menu, and those held then
static void Dead(void)
{
    static const unsigned kBy[] = { B(KEY), B(BACK), B(ENTER) | B(GOK), B(A) | B(GOK), B(ML), B(A) | B(GOK) | B(SU), B(ENTER) | B(KD) };
    MfKeys k; unsigned pr; int i, j;
    MfHold h = { 0 };
    for (i = 0; i < (int)(sizeof kBy / sizeof kBy[0]); ++i) {
        const unsigned c = kBy[i];
        MfKeysDead(&k);
        for (j = 0; j < 100; ++j) { pr = 0; T(!MfKeysStep(&k, c, &pr) && !pr); }                 // still held: nothing, however long
        pr = 0; T(!MfKeysStep(&k, 0, &pr) && !pr);                                              // let go: nothing
        T(MfKeysStep(&k, c, &pr) == c && pr == c); pr = 0; T(MfKeysStep(&k, c, &pr) == c && !pr);   // pressed again: it counts, once
        pr = 0; MfKeysDead(&k); MfKeysStep(&k, c, &pr); T(MfKeysStep(&k, c | B(PD), &pr) == B(PD) && pr == B(PD));  // the others are not held up
    }
    // the game's own confirm and back
    T(MfActs(B(GOK)) == MFA_OK && MfActs(B(GBACK)) == MFA_CLOSE && MfActs(B(GOK) | B(B)) == MFA_CLOSE && MfActs(B(GBACK) | B(A)) == MFA_OK);
    T(MfActs(B(A)) == MFA_OK && MfActs(B(Y)) == MFA_RESET && MfActs(B(X) | B(GBACK)) == MFA_HIDE && MfActs(B(GOK) | B(GBACK)) == MFA_OK && MfActs(B(PADREST)) == 0);
    T(MfActs(B(PU) | B(GOK)) == (MFA_UP | MFA_OK) && MfActs(B(LB)) == MFA_PREV && MfActs(B(E)) == MFA_NEXT && MfActs(B(ML)) == 0 && MfActs(B(KEY)) == MFA_CLOSE);
    // Back: held through the opening it stays dead; a short press inside the menu closes it
    MfHoldStep(&h, 1, 1, 0); T(MfHoldStep(&h, 1, 1, 500)); MfKeysDead(&k); pr = 0; MfKeysStep(&k, B(BACK), &pr); MfKeysStep(&k, 0, &pr); T(!pr); MfKeysStep(&k, B(BACK), &pr); T(MfActs(pr) == MFA_CLOSE);
    // the wheel's counts
    j = 0; T(MfWheelTurn(&j, 120) == 1 && !j && MfWheelTurn(&j, 60) == 0 && MfWheelTurn(&j, 60) == 1 && MfWheelTurn(&j, 100) == 0 && MfWheelTurn(&j, -120) == -1 && !j);
}
static void Long(void)  // Travel: 212 rooms in 10 groups
{
    static MfRow item, head;
    int i, big, s, c0 = 0, c1 = 0;
    MfRep r = { 0 };
    Start(); item = kRow[7], head = kRow[6];
    g_rp[0] = &kRow[4], g_kd[0] = MF_CHOICE;
    for (i = 1; i < 223; ++i) g_rp[i] = (i - 1) % 22 ? &item : &head, g_kd[i] = (i - 1) % 22 ? MF_ITEM : MF_HEAD;
    P.n = 223, P.nDial = 0; MfLayoutPage(1280, 720, 100, 1, 0.5f, 0, 0, &G); MfUiInit(&U, 1, 0.5f); MfUiFit(&U, &P, &G);
    T(U.focus == 0 && !U.scroll); Tap(B(PD)); T(U.focus == 2 && !U.scroll); Tap(B(PU)); Tap(B(PU)); T(U.focus == 222 && U.scroll == 223 - G.vis);
    Tap(B(PD)); T(U.focus == 0 && !U.scroll);
    Tap(B(PD)); Tap(B(PR)); T(U.focus == 24); T(U.scroll <= 23 && U.scroll + G.vis > 24); Tap(B(PR)); T(U.focus == 46); Tap(B(PD)); Tap(B(PL)); T(U.focus == 46); Tap(B(PL)); T(U.focus == 24); Tap(B(PL)); T(U.focus == 2); Tap(B(PL)); T(U.focus == 2);
    for (i = 0; i < 12; ++i) Tap(B(PR)); T(U.focus == 222);
    U.focus = 2, U.scroll = 0; Do(B(PD), 16); for (i = 0; i < 330; ++i) { Do(B(PD), 16); T(MfCanFocus(&P, U.focus) && U.focus >= U.scroll && U.focus < U.scroll + G.vis); } T(U.focus > 100); Do(0, 16);
    I.wheel = -5; At(G.rows.x + 20, G.rows.y + 30); s = U.scroll; Do(0, 16); T(U.scroll > s && MfCanFocus(&P, U.focus) && U.focus >= U.scroll && U.focus < U.scroll + G.vis);
    I.wheel = -999; At(5, 5); Do(0, 500); T(U.scroll == 223 - G.vis && U.focus >= U.scroll); I.wheel = 999; Do(0, 500); T(!U.scroll && U.focus < G.vis && MfCanFocus(&P, U.focus));
    At(G.bar.x + 1, G.bar.y + G.bar.h - 1); Do(B(ML), 16); T(U.grab == MFH_SCROLL); At(0, 9999); Do(B(ML), 16); T(U.scroll == 223 - G.vis); At(0, -9999); Do(B(ML), 16); T(!U.scroll); Do(0, 16); T(!U.grab);
    // v3.88 M: the chosen row stays in the part shown while the bar is dragged; a line under a heading stays where it is when the list is built again
    U.focus = 2, U.scroll = 0; At(G.bar.x + 1, G.bar.y + 1); Do(B(ML), 16); for (i = 0; i <= 40; ++i) { At(0, G.bar.y + G.bar.h * (float)i / 40.0f); Do(B(ML), 16); T(U.focus >= U.scroll && U.focus < U.scroll + G.vis && MfCanFocus(&P, U.focus)); } Do(0, 16); T(U.focus > 200);
    U.focus = 24, U.scroll = 24; MfUiFit(&U, &P, &G); T(U.scroll == 24 && U.focus == 24); U.scroll = 40; MfUiFit(&U, &P, &G); T(U.scroll <= 24 && U.scroll + G.vis > 24);
    // the list grows shorter under the focus (another World)
    U.focus = 222; P.n = 30; MfUiFit(&U, &P, &G); T(U.focus == 29 && U.scroll == 30 - G.vis); P.n = 0; MfUiFit(&U, &P, &G); T(U.focus == -1); T(!Tap(B(A)) && !Tap(B(PD)) && !Tap(B(Y)) && !Tap(B(PR)));
    // repeats: 400 ms, then a step each `slow`; after 1.5 s the fast ones; a gap starts it anew
    T(MfRepStep(&r, 1, 1, 0, 80, 33, &big) == 1 && !MfRepStep(&r, 1, 0, 200, 80, 33, &big) && !MfRepStep(&r, 1, 0, 399, 80, 33, &big) && MfRepStep(&r, 1, 0, 400, 80, 33, &big) == 1 && !big && !MfRepStep(&r, 1, 0, 470, 80, 33, &big) && MfRepStep(&r, 1, 0, 480, 80, 33, &big));
    for (i = 490; i < 1700; i += 10) c0 += MfRepStep(&r, 1, 0, (unsigned)i, 80, 33, &big), c1 += big; T(c0 > 12 && c0 < 25 && c1 > 2 && c1 < 8);
    T(!MfRepStep(&r, 1, 0, 9000, 80, 33, &big) && !MfRepStep(&r, 1, 0, 9100, 80, 33, &big)); T(MfRepStep(&r, -1, 0, 9110, 80, 33, &big) == -1);
}
static void Values(void)
{
    // the contract's own numbers (menu_fwd.h): a layout constant of the same name once hid MF_HEAD
    static const int kC[] = { MF_DIAL, MF_BAR, MF_SWITCH, MF_CHOICE, MF_ITEM, MF_ACTION, MF_HEAD };
    static const struct { int kind; float lo, hi, step; const char *unit; float v; const char *want; } k[] = {
        { MF_DIAL, 0, 300, 10, "%", 110, "110 %" }, { MF_DIAL, -45, 45, 1, "deg", -0.0001f, "0\260" }, { MF_DIAL, 0.5f, 3, 0.05f, NULL, 1.05f, "1.05" },
        { MF_BAR, 0.5f, 2, 0.1f, "m", 1.2f, "1.2 m" }, { MF_BAR, 1, 100, 1, NULL, 72, "72" }, { MF_DIAL, 0, 1, 0, NULL, 0.25f, "0.25" }, { MF_ACTION, 0, 0, 0, NULL, 0, "0" } };
    int i; char s[40]; MfRow r; float v;
    for (i = 0; i < 7; ++i) {
        memset(&r, 0, sizeof r), r.kind = (unsigned char)k[i].kind, r.lo = k[i].lo, r.hi = k[i].hi, r.step = k[i].step, r.unit = k[i].unit;
        MfValueText(&r, k[i].v, s, sizeof s); T(!strcmp(s, k[i].want)); if (strcmp(s, k[i].want)) printf("  \"%s\" for \"%s\"\n", s, k[i].want);
    }
    for (i = 0; i < 7; ++i) T(kC[i] == i);
    r = kRow[4]; MfValueText(&r, 3, s, sizeof s); T(!strcmp(s, "Nightmare")); MfValueText(&r, 9, s, sizeof s); T(!s[0]);
    for (v = 0, i = 0; i < 8; ++i) v = MfEase(v, 1, 0.0167f); T(v > 0.9f && v <= 1); T(MfEase(sqrtf(-1.0f), 0.5f, 0.1f) == 0.5f && MfEase(0, 1, 0) == 1);
}
// ---------------------------------------------------------------- the stock exe, read only
static unsigned char *g_e; static long g_eN;
static const unsigned char *Va(DWORD va, DWORD len)
{
    const IMAGE_NT_HEADERS32 *h = (const IMAGE_NT_HEADERS32 *)(g_e + ((const IMAGE_DOS_HEADER *)g_e)->e_lfanew);
    const IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(h);
    int i;
    for (i = 0; i < h->FileHeader.NumberOfSections; ++i, ++s)
        if (va - 0x400000 >= s->VirtualAddress && va - 0x400000 + len <= s->VirtualAddress + s->SizeOfRawData) return g_e + s->PointerToRawData + (va - 0x400000 - s->VirtualAddress);
    return NULL;
}
static char *File(const char *path, long *len)
{
    FILE *f = fopen(path, "rb"); char *b;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END), *len = ftell(f), fseek(f, 0, SEEK_SET), b = malloc(*len + 1);
    if (b) b[fread(b, 1, *len, f)] = 0;
    fclose(f);
    return b;
}
static void Exe(const char *path)
{
    static const struct { DWORD va; int len; const char *hex; } k[] = {
        { 0x4F8DD0, 7, "A150BF070185C0" }, { 0x4F8E40, 7, "A154BF070185C0" }, { 0x4F8E60, 5, "E88BA3F0FF" }, { 0x4F8B80, 8, "33C050A354BF0701" },
        { 0x55A160, 8, "8B44240485C07414" }, { 0x56E960, 6, "558BEC8B4508" }, { 0x4F5070, 7, "C605309C070101" },
        { 0x4F8DB0, 14, "8B0D54BF070133C085C90F9FC0C3" }, { 0x433F00, 9, "E8AB4E0C0085C0752B" } };  // the lights' glow: call 0x4F8DB0, jnz out
    static const DWORD kPlay[16] = { 0x4EF7C0, 0x4EF870, 0x4F0990, 0x4EF640, 0x4EF880, 0x4EF660, 0x4F81B0, 0x4EF670, 0x4EF900, 0x4EF6D0 }, kPaused[4] = { 0x4EF640, 0x4EF8F0, 0x4EF660, 0 };
    static const DWORD kDraw[9] = { 0x4EF7C0, 0x4F0990, 0x4EF670, 0x4EF900, 0x4EF6D0, 0x4EF6F0, 0x52AF60, 0x4EF760, 0x4F09E0 };
    const unsigned char *p; char s[64], *src; long len; int i, j, m;
    g_e = (unsigned char *)File(path, &g_eN); T(g_e != NULL); if (!g_e) return;
    src = File("../src/menu.inc", &len);
    for (i = 0; i < 9; ++i) {
        p = Va(k[i].va, k[i].len); T(p != NULL); if (!p) continue;
        for (j = 0; j < k[i].len; ++j) sprintf(s + 2 * j, "%02X", p[j]);
        T(!strcmp(s, k[i].hex)); if (strcmp(s, k[i].hex)) printf("  %06lX %s\n", k[i].va, s);
        if (src && i < 7) {  // menu.inc's own check says the same bytes
            char t[96]; int q = sprintf(t, "{ 0x%lX, { ", k[i].va);
            for (j = 0; j < k[i].len; ++j) q += sprintf(t + q, "%s0x%02X", j ? ", " : "", p[j]);
            T(strstr(src, t) != NULL); if (!strstr(src, t)) printf("  menu.inc lacks %s\n", t);
        }
    }
    p = Va(0x62BC78, 64); T(p && !memcmp(p, kPlay, 40)); for (i = j = 0; p && i < 16; ++i) { memcpy(&m, p + 4 * i, 4); if (j < 9 && (DWORD)m == kDraw[j]) ++j; } T(j == 9);
    p = Va(0x62BCF0, 16); T(p && !memcmp(p, kPaused, 16)); p = Va(0x62BD08, 4); T(p && *(const DWORD *)p == 0x62BCF0);
    if (src) {
        for (i = j = 0; src[i]; ++i) j += (unsigned char)src[i] > 126; T(!j);
        T(strstr(src, "0x62BD08") == NULL);  // the pointer is menulive.inc's
    } else printf("(src\\menu.inc is not there yet: its bytes were not compared)\n");
}
static void Stick(void)  // v3.102.0 STICK: the right stick moves the window
{
    static const int kR[9][2] = { {640,480},{800,600},{1280,720},{1920,1080},{1920,1200},{2560,1440},{2560,1080},{3840,2160},{3840,1080} }, kHz[5] = { 30, 60, 90, 144, 240 };
    MfStick s;
    MfGeo g;
    float px, py, ref;
    int i, j, k, z, d;
    MfStickDead(&s);
    T(!MfStickStep(&s, 1, 1, 1, 0, 1) && s.x == 0);                       // held at the opening: push and click do nothing
    T(!MfStickStep(&s, 1, 0, 0, 0, 0) && s.armed);
    T(MfStickStep(&s, 1, 1, 0.5f, -0.25f, 1) && s.x == 0.5f && s.y == -0.25f);
    T(!MfStickStep(&s, 1, 1, 0.5f, 0, 1) && !MfStickStep(&s, 0, 0, 0, 0, 0) && s.x == 0 && !s.armed);
    T(!MfStickStep(&s, 1, 1, 1, 1, 0) && s.x == 0);                        // read again: centred first
    for (i = 0; i < 9; ++i) for (z = 100; z <= 150; z += 25) for (d = 0; d <= 3; d += 3) {
        const int W = kR[i][0], H = kR[i][1];
        const float m = MF_EDGE * H / 720.0f;
        for (k = 0; k < 4; ++k) {                                          // every corner: never out of the picture
            px = py = 0.5f;
            for (j = 0; j < 2000; ++j) MfLayout(W, H, z, px, py, d, &g), MfStickMove(&g, W, H, k & 1 ? 1.0f : -1.0f, k & 2 ? 1.0f : -1.0f, 1.0f / 60, &px, &py);
            MfLayout(W, H, z, px, py, d, &g);
            T(px >= 0 && px <= 1 && py >= 0 && py <= 1 && g.win.x >= 0 && g.win.y >= 0 && g.win.x + g.win.w <= W + 0.5f && g.win.y + g.win.h <= H + 0.5f);
            T(px == (k & 1 ? 1.0f : 0.0f) && ((float)H - 2 * m - g.win.h <= 1.0f ? py == 0.5f : py == (k & 2 ? 1.0f : 0.0f)));
        }
        for (ref = 0, k = 0; k < 5; ++k) {                                 // the same way in a quarter second at every frame rate
            const int steps = kHz[k] / 6;
            px = 0.0f, py = 0.5f, MfLayout(W, H, z, px, py, d, &g);
            for (j = 0; j < steps; ++j) MfStickMove(&g, W, H, 0.5f, 0, (1.0f / 6) / steps, &px, &py);
            px *= (float)W - 2 * m - g.win.w;
            if (!k) ref = px; else T(fabsf(px - ref) < 0.05f);
            T(fabsf(px - (float)H / 12) < 0.05f || (float)W - 2 * m - g.win.w < H / 12.0f);
        }
    }
    MfLayout(1280, 720, 100, 0.5f, 0.5f, 0, &g);
    px = py = 0.5f; T(!MfStickMove(&g, 1280, 720, 0, 0, 0.016f, &px, &py) && !MfStickMove(&g, 1280, 720, 1, 1, 0, &px, &py) && !MfStickMove(&g, 1280, 720, 1, 1, -1, &px, &py) && px == 0.5f);
    ref = px = 0.0f; MfStickMove(&g, 1280, 720, 1, 0, 5.0f, &px, &py); MfStickMove(&g, 1280, 720, 1, 0, 0.1f, &ref, &py); T(px == ref);  // a hitch
    T(MfPlaceRead("250", 500) == 0.25f && MfPlaceRead("", 500) == 0.5f && MfPlaceRead("x", 1000) == 1.0f && MfPlaceRead("7x", 500) == 0.5f && MfPlaceRead("-3", 500) == 0 && MfPlaceRead("999999999999", 500) == 1.0f);
}
int main(int c, char **v)
{
    Stick();
    Draft(); Machine(); Focus(); Questions(); Dead(); Long(); Values();
    printf("pure: %d checks, %d bad\n", n, bad);
    Exe(c > 1 ? v[1] : "sh4.exe");
    printf("menu_test: %d checks, %d bad\n", n, bad);
    return bad != 0;
}
