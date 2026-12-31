// menu_sim.h: v3.87 M1, the floating menu's pure half: no Windows call, no game read, no clock, no ini. menu.inc feeds it and does what it answers;
// test\menu_test.c runs it. Units: u = one design unit = H / 720 x size (the window is 500 x 652 units, the accepted mock-up's).
// Parts: 1 opening (why not, the hold of Back, the mute after closing) | 2 the state machine | 3 values | 4 the window's boxes and the hit test |
// 5 input bits, dead controls, repeats | 6 the controller (focus, pages, drags, questions, saving) | 7 the painting (needs hudstyle_api.h before it).
#ifndef MENU_SIM_H
#define MENU_SIM_H
#ifndef MENU_FWD_H
#error menu_fwd.h (the contract: MfRow, MF_*, MFP_*) comes first
#endif
#include <math.h>
#include <string.h>
#include <stdio.h>
enum { MFA_UP = 1, MFA_DOWN = 2, MFA_LEFT = 4, MFA_RIGHT = 8, MFA_OK = 16, MFA_CLOSE = 32, MFA_PREV = 64, MFA_NEXT = 128, MFA_RESET = 256, MFA_HIDE = 512 };
enum { MFS_CLOSED, MFS_ASKED, MFS_OPEN, MFS_LEAVING };
enum { MFH_NONE, MFH_WINDOW, MFH_TITLE, MFH_RAIL, MFH_DIAL, MFH_ROW, MFH_TRACK, MFH_PREV, MFH_NEXT, MFH_SCROLL, MFH_CLOSE };
#define MF_PAGES 13  // v3.91 TABS
#define MF_MAXROWS 320  // the longest page: 212 rooms or 92 items, their headings, the page's own rows
#define MF_PAD_MS 500u
typedef char MfPagesFit[MFP_N == MF_PAGES ? 1 : -1];

// ================================================================ 1. opening
// why not (0 = open). Some end by themselves within frames (MfWaits): tried again for MF_WAIT_MS
enum { MFW_OK, MFW_OFF, MFW_NOTPLAY, MFW_SCENE, MFW_MENU, MFW_LOAD, MFW_DYING, MFW_EVENT, MFW_NOTFRONT, MFW_FADE, MFW_N };
#define MF_WAIT_MS 1000u
typedef struct { int ready, front, mode, step, state, phase, picture, sub, subReq, allowed, loading, movie, roomChange, dying, fading;
    int text; } MfGate;  // v3.91.2 MTEXT: MfTextStands
// v3.91.2 MTEXT: a text over the game's own overlay (0x50A5A0, the message script): 1 = its page stands and may be held, -1 = between two pages, a fade, a
// picture that loads or an answer just given (tried again for MF_WAIT_MS). state, code, next, end: the script's; box: the message box's state
static int MfTextStands(int state, int code, int next, int end, int box)
{
    if ((state != 0 && state != 3 && state != 8) || next || end) return -1;
    if (code == 5 || code == 6) return 1;                 // a line with a time of its own, the pause between two
    return box == 1 || box == 3 || box == 5 || box == 6 ? 1 : -1;
}
static int MfTextTimed(int code) { return code == 5 || code == 6; }  // it runs beside a recording
static int MfWhyNot(const MfGate *g)
{
    if (!g->ready) return MFW_OFF;
    if (!g->front) return MFW_NOTFRONT;
    if (g->mode != 6 || g->step != 2 || g->state != 1) return MFW_NOTPLAY;
    if (g->movie || g->phase == 1) return MFW_SCENE;
    if (g->loading || g->roomChange) return MFW_LOAD;
    if (g->text) return g->dying ? MFW_DYING : g->text > 0 ? MFW_OK : MFW_EVENT;  // v3.91.2 MTEXT: the text's own overlay is up: ours takes its place for a while
    if (g->sub || g->subReq || g->phase != 0 || g->picture) return MFW_MENU;
    if (g->dying) return MFW_DYING;
    if (!g->allowed) return MFW_EVENT;
    return g->fading ? MFW_FADE : MFW_OK;
}
// the way in: a key, Back held, or the pause menu's row (its pause may still be closing: only then a menu is waited for)
enum { MFQ_NONE, MFQ_KEY, MFQ_PAD, MFQ_PAUSE };
static int MfWaits(int why, int from) { return why == MFW_LOAD || why == MFW_EVENT || why == MFW_FADE || (why == MFW_MENU && from == MFQ_PAUSE); }
static const char *MfWhyText(int why)  // the notice; NULL = nothing is said (dying, the title, another window in front)
{
    switch (why) {
    case MFW_OFF: return "The menu is off until you restart the game";
    case MFW_SCENE: return "Not during a scene";
    case MFW_MENU: return "Close the other menu first";
    case MFW_LOAD: case MFW_FADE: return "Not right now";
    case MFW_EVENT: return "Not while the game runs an event";  // v3.91.2 MTEXT: its script would go on under the menu
    default: return NULL;
    }
}
// ---- Back held: 1 once, at MF_PAD_MS, only when play went on for the whole hold (live); re-armed by letting go
typedef struct { int down, spent; unsigned t0; } MfHold;
static int MfHoldStep(MfHold *h, int down, int live, unsigned now)
{
    if (!down) { h->down = h->spent = 0; return 0; }
    if (!h->down) { h->down = 1, h->t0 = now, h->spent = !live; return 0; }
    if (!live) h->spent = 1;
    if (h->spent || now - h->t0 < MF_PAD_MS) return 0;
    h->spent = 1;
    return 1;
}
// ---- the closing press: 1 = this poll is blanked; ends after two polls with nothing down (the release edge is in the first)
typedef struct { int on, clean; } MfMute;
static int MfMuteStep(MfMute *m, int anyDown)
{
    if (!m->on) return 0;
    if (anyDown) m->clean = 0;
    else if (++m->clean > 2) { m->on = 0; return 0; }
    return 1;
}

// ================================================================ 2. the state machine, one step a game tick
// CLOSED -> ASKED (MfStAsk) -> OPEN (the game took the overlay: MfStTaken) -> LEAVING (our callback left it) -> CLOSED (the next tick)
typedef struct { int st, from, started, tries; unsigned t0; } MfSt;
enum { MFC_NONE, MFC_OPEN, MFC_REFUSE, MFC_CANCEL, MFC_FORGET, MFC_LEFT };
#define MF_START_MS 2000u  // an accepted overlay whose callback never came
static int MfStAsk(MfSt *s, int from, unsigned now)
{
    if (s->st != MFS_CLOSED) return 0;
    s->st = MFS_ASKED, s->from = from, s->started = s->tries = 0, s->t0 = now;
    return 1;
}
// why: MfWhyNot now | own: the overlay is ours (asked for or running) | spoiled: a scene, a door or a death began before it started
static int MfStTick(MfSt *s, int why, int own, int spoiled, unsigned now, int *say)
{
    *say = MFW_OK;
    switch (s->st) {
    case MFS_ASKED: {
        const int late = now - s->t0 >= MF_WAIT_MS;
        if (why == MFW_OK && (!late || !s->tries)) { ++s->tries; return MFC_OPEN; }  // (the host asks the game and says MfStTaken)
        if (why == MFW_OK) why = MFW_EVENT;                                          // the game itself went on refusing
        else if (MfWaits(why, s->from) && !late) return MFC_NONE;
        s->st = MFS_CLOSED, *say = why;
        return MFC_REFUSE; }
    case MFS_OPEN:
        if (!own) { s->st = MFS_CLOSED; return MFC_FORGET; }
        if (!s->started && (spoiled || now - s->t0 >= MF_START_MS)) { s->st = MFS_CLOSED; return MFC_CANCEL; }
        return MFC_NONE;
    case MFS_LEAVING: s->st = MFS_CLOSED; return MFC_LEFT;
    default: return MFC_NONE;
    }
}
static void MfStTaken(MfSt *s, int ok, unsigned now) { if (ok && s->st != MFS_OPEN) s->st = MFS_OPEN, s->started = 0, s->t0 = now; }
static int MfStStart(MfSt *s) { const int first = s->st == MFS_OPEN && !s->started; if (first) s->started = 1; return first; }  // the callback's first call
static int MfStLeave(MfSt *s) { if (s->st != MFS_OPEN) return 0; s->st = MFS_LEAVING; return 1; }
static int MfStOpen(const MfSt *s) { return s->st == MFS_OPEN || s->st == MFS_LEAVING; }

// ================================================================ 3. values
static float MfClamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }  // (NaN: hi; MfSnap refuses it)
static float MfSnap(float v, float lo, float hi, float step)
{
    if (!(v == v)) return lo;
    v = MfClamp(v, lo, hi);
    if (step > 0.0f) v = lo + step * floorf((v - lo) / step + 0.5f);
    return MfClamp(v, lo, hi);
}
static float MfFrac(float v, float lo, float hi) { return hi > lo ? MfClamp((v - lo) / (hi - lo), 0.0f, 1.0f) : 0.0f; }
static float MfStepBy(float v, float lo, float hi, float step, int n) { return MfSnap(MfSnap(v, lo, hi, step) + step * (float)n, lo, hi, step); }
// v3.97.0 JOINT: a step of Playable Eileen's bars, by her window's rule (her PmStep): the next stop above / below. So a number typed into her ini between the
// stops or beyond the end goes to its neighbour (8 of at most 5: left = 5), where MfStepBy would put it on a stop first and then go one further
static float MfStepNext(float v, float lo, float hi, float step, int dir)
{
    const float t = (v - lo) / step;
    return MfClamp(lo + (dir > 0 ? floorf(t + 1e-3f) + 1.0f : ceilf(t - 1e-3f) - 1.0f) * step, lo, hi);
}
static int MfWrap(int i, int n) { return n > 0 ? ((i % n) + n) % n : 0; }
static float MfEase(float cur, float to, float dt)  // shown values run to the true ones: 90 % in 0.12 s
{
    const float d = to - cur;
    if (!(cur == cur) || !(to == to) || !(dt > 0.0f) || fabsf(d) < 0.002f) return to;
    return cur + d * (1.0f - expf(-dt * 19.0f));
}
static int MfIsValue(int kind) { return kind == MF_DIAL || kind == MF_BAR; }
static float MfRowLo(const MfRow *r) { return MfIsValue(r->kind) ? r->lo : 0.0f; }
static float MfRowHi(const MfRow *r) { return MfIsValue(r->kind) ? r->hi : r->kind == MF_SWITCH ? 1.0f : r->kind == MF_CHOICE && r->count > 0 ? (float)(r->count - 1) : 0.0f; }
static float MfRowStep(const MfRow *r) { return !MfIsValue(r->kind) ? 1.0f : r->step > 0.0f ? r->step : (r->hi - r->lo) / 100.0f; }
static const char *MfRowWhy(const MfRow *r) { return r->why ? r->why(r->arg) : NULL; }
static void MfValueText(const MfRow *r, float v, char *out, size_t n)  // "72 %", "17" + degree sign, "0.35", a choice's word
{
    int i, dec = 0;
    out[0] = 0;
    if (!(v == v)) return;
    if ((r->flags & MFR_CUSTOM) && v == -1.0f) { strcpy_s(out, n, "Custom"); return; }  // v3.97.0 ROWS
    if (r->kind == MF_CHOICE) {
        i = (int)floorf(v + 0.5f);
        _snprintf_s(out, n, _TRUNCATE, "%s", r->names && i >= 0 && i < r->count && r->names[i] ? r->names[i] : "");
        return;
    }
    if (MfIsValue(r->kind)) {
        const float s = MfRowStep(r);
        dec = s >= 0.999f && fabsf(r->lo - floorf(r->lo + 0.5f)) < 0.001f && fabsf(s - floorf(s + 0.5f)) < 0.001f ? 0 : fabsf(s * 10.0f - floorf(s * 10.0f + 0.5f)) < 0.001f ? 1 : 2;
    }
    if (fabsf(v) < 0.0005f) v = 0.0f;  // (no "-0")
    _snprintf_s(out, n, _TRUNCATE, "%.*f%s", dec, v, !r->unit || !r->unit[0] ? "" : !strcmp(r->unit, "%") ? " %" : !strcmp(r->unit, "deg") ? "\260" : "");
    if (r->unit && r->unit[0] && strcmp(r->unit, "%") && strcmp(r->unit, "deg")) { strncat_s(out, n, " ", _TRUNCATE); strncat_s(out, n, r->unit, _TRUNCATE); }
}

// ================================================================ 4. the window
typedef struct { float x, y, w, h; } MfBox;
typedef struct { float u; MfBox win, rail, head, dials, rows, foot; int vis; MfBox sample, bar, cross; } MfGeo;  // pixels; vis = whole rows shown
#define MF_DW 500.0f
#define MF_DH 652.0f
#define MF_RAIL 58.0f
static int g_mfOne = -1;  // v3.115.0 X2: the one page this window has ([Menu] Enabled=0: Playable Eileen's settings): no strip of tabs, no way to another page; -1 = all
static float MfRailW(void) { return g_mfOne < 0 ? MF_RAIL : 0.0f; }  // v3.115.0 X2
#define MF_HEADH 56.0f
#define MF_DIALH 140.0f
#define MF_SAMPLEH 118.0f  // the HUD page's sample (hudplus_sim.h HplSample)
#define MF_ROWH 42.0f
#define MF_FOOT 84.0f
#define MF_PADX 20.0f
#define MF_EDGE 16.0f
#define MF_LABEL 156.0f    // where a bar's track starts
#define MF_VALUE 74.0f     // the number's place at its right
// v3.87 MERGE2A: [Menu] Size as it is drawn: 100, 125, 150 as set; anything else (0, the default) = 125 on a picture of less than 720 lines, else 100
static int MfSizeNow(int set, int H) { return set == 100 || set == 125 || set == 150 ? set : H < 720 ? 125 : 100; }
static int MfSizeSet(int ini) { return ini <= 0 ? 0 : ini <= 112 ? 100 : ini <= 137 ? 125 : 150; }  // the ini's number, to the nearest
// the HUD page's sample: a loop of 10 s (a hit, a slow way back, then a charge), so that every row of the page has something to change
#define MF_SAMPLE_S 10.0f
static void MfSampleAt(float s, float *health, float *charge, int *regen)
{
    *regen = s >= 3.0f && s < 6.0f;
    *health = s < 1.5f ? 0.85f : s < 3.0f ? 0.50f : s < 6.0f ? 0.50f + 0.35f * (s - 3.0f) / 3.0f : 0.85f;
    *charge = s < 6.5f || s >= 9.0f ? 0.0f : s < 8.0f ? (s - 6.5f) / 1.5f : 1.0f;
}
// v3.91 LOOK: where the loop starts when a row is chosen or changed, so that the sample shows at once what the row does; -1 = it just goes on
enum { MFSA_LOOP, MFSA_HEALTH, MFSA_CHARGE, MFSA_HEAL };  // (= hud_sim.h HUDA_*)
static float MfSampleFrom(int ask) { return ask == MFSA_HEALTH ? 0.0f : ask == MFSA_CHARGE ? 6.5f : ask == MFSA_HEAL ? 3.0f : -1.0f; }
// size 100 / 125 / 150; px, py = the window's place, 0..1 of the free way (1, 0.5 = right, middle)
static void MfLayoutPage(int W, int H, int size, float px, float py, int nDial, int sample, MfGeo *g)
{
    const float b = (float)H / 720.0f, m = MF_EDGE * b, fw = (float)W - 2 * m, fh = (float)H - 2 * m;
    float u = b * (float)size / 100.0f, lim = fw * ((float)W < 1.5f * (float)H ? 0.80f : 0.60f) / MF_DW, dh = nDial > 0 ? MF_DIALH : 0.0f, y, x;
    if (u > lim) u = lim;
    g->u = u;
    g->win.w = (MF_DW - MF_RAIL + MfRailW()) * u, g->win.h = MF_DH * u < fh ? MF_DH * u : fh;
    g->win.x = floorf(m + (fw - g->win.w) * MfClamp(px, 0, 1) + 0.5f), g->win.y = floorf(m + (fh - g->win.h) * MfClamp(py, 0, 1) + 0.5f);
    g->rail.x = g->win.x, g->rail.y = g->win.y, g->rail.w = MfRailW() * u, g->rail.h = g->win.h;  // v3.115.0 X2: (no width: the pointer never meets it)
    x = g->win.x + (MfRailW() + MF_PADX) * u, y = g->win.y;
    g->head.x = x, g->head.y = y, g->head.w = g->win.w - (MfRailW() + 2 * MF_PADX) * u, g->head.h = MF_HEADH * u;
    g->sample = g->dials = g->rows = g->foot = g->head;
    g->cross.w = g->cross.h = 32.0f * u, g->cross.x = g->win.x + g->win.w - 42.0f * u, g->cross.y = y + 12.0f * u;
    g->sample.y = y += MF_HEADH * u, g->sample.h = sample ? MF_SAMPLEH * u : 0.0f;
    g->dials.y = y += g->sample.h, g->dials.h = dh * u;
    g->rows.y = y += dh * u, g->rows.h = g->win.y + g->win.h - MF_FOOT * u - y;
    g->foot.y = g->win.y + g->win.h - MF_FOOT * u, g->foot.h = MF_FOOT * u;
    g->vis = (int)(g->rows.h / (MF_ROWH * u));
    if (sample && g->vis < 4) { MfLayoutPage(W, H, size, px, py, nDial, 0, g); return; }  // (a small screen: the rows come first)
    if (g->vis < 1) g->vis = 1;
    g->bar.x = g->rows.x + g->rows.w + 9.0f * u, g->bar.w = 5.0f * u, g->bar.y = g->rows.y, g->bar.h = MF_ROWH * u * (float)g->vis;
}
static void MfLayout(int W, int H, int size, float px, float py, int nDial, MfGeo *g) { MfLayoutPage(W, H, size, px, py, nDial, 0, g); }
static void MfPlaceOf(int W, int H, const MfGeo *g, float x, float y, float *px, float *py)  // the window's corner -> 0..1 of the free way
{
    const float m = MF_EDGE * (float)H / 720.0f, fx = (float)W - 2 * m - g->win.w, fy = (float)H - 2 * m - g->win.h;
    if (fx > 1.0f && x == x) *px = MfClamp((x - m) / fx, 0, 1);  // (no free way: the old place stays for another resolution)
    if (fy > 1.0f && y == y) *py = MfClamp((y - m) / fy, 0, 1);
}
// v3.102.0 STICK: the right stick moves the window over the picture; its click puts it back where a new install has it
#define MF_POSX_DEF 1000
#define MF_POSY_DEF 500
#define MF_MOVE_SPEED 1.0f  // at a full push: picture heights a second, at every frame rate
typedef struct { int armed, click; float x, y; } MfStick;  // armed: seen centred; click: the click was down; x, y: the push that counts
static void MfStickDead(MfStick *s) { s->armed = 0, s->click = 1, s->x = s->y = 0.0f; }  // closed, another window in front: held things do nothing
// has: the axes were read; pushed: outside the dead zone, x, y = the push 0..1 beyond it. 1 = the click went down now. An axis that was never seen
// centred moves nothing (held since the opening; a pad that has a trigger on these axes)
static int MfStickStep(MfStick *s, int has, int pushed, float x, float y, int down)
{
    const int click = down && !s->click;
    s->click = down;
    if (!has) s->armed = 0;
    else if (!pushed) s->armed = 1;
    s->x = s->armed && has && pushed ? x : 0.0f, s->y = s->armed && has && pushed ? y : 0.0f;
    return click;
}
static int MfStickMove(const MfGeo *g, int W, int H, float x, float y, float dt, float *px, float *py)  // dt in seconds; 1 = the place changed
{
    const float m = MF_EDGE * (float)H / 720.0f, fx = (float)W - 2 * m - g->win.w, fy = (float)H - 2 * m - g->win.h;
    const float way = MF_MOVE_SPEED * (float)H * MfClamp(dt, 0.0f, 0.1f), was = *px, wasY = *py;  // (a hitch moves a tenth of a second at most)
    if (!(dt > 0.0f)) return 0;
    if (fx > 1.0f && x == x && x != 0.0f) *px = MfClamp(*px + x * way / fx, 0, 1);
    if (fy > 1.0f && y == y && y != 0.0f) *py = MfClamp(*py + y * way / fy, 0, 1);
    return *px != was || *py != wasY;
}
static float MfPlaceRead(const char *s, int def)  // [Menu] PosX / PosY, 0..1000, as 0..1; not a number = the default
{
    char *end;
    long v = strtol(s, &end, 10);
    if (end == s) v = def;
    while (*end == ' ' || *end == '\t') ++end;
    if (*end) v = def;
    return (float)(v < 0 ? 0 : v > 1000 ? 1000 : v) / 1000.0f;
}
static int MfIn(const MfBox *b, float x, float y) { return x >= b->x && x < b->x + b->w && y >= b->y && y < b->y + b->h; }
static void MfDialBox(const MfGeo *g, int i, int n, MfBox *o)
{
    const float w = g->dials.w / (float)(n > 0 ? n : 1);
    o->x = g->dials.x + w * (float)i, o->y = g->dials.y, o->w = w, o->h = g->dials.h;
}
static void MfDialAt(const MfGeo *g, int i, int n, float *cx, float *cy, float *r)  // the ring inside its box (painting and dragging share it)
{
    MfBox b;
    MfDialBox(g, i, n, &b);
    *cx = b.x + 0.5f * b.w, *cy = b.y + 55.0f * g->u, *r = 41.0f * g->u;
}
static void MfRowBox(const MfGeo *g, int line, MfBox *o)  // line = row - scroll
{
    o->x = g->rows.x, o->y = g->rows.y + MF_ROWH * g->u * (float)line, o->w = g->rows.w, o->h = MF_ROWH * g->u;
}
static void MfTrackBox(const MfGeo *g, int line, MfBox *o)  // a bar's track (its grab area is the row's full height)
{
    MfRowBox(g, line, o);
    o->x += MF_LABEL * g->u, o->w -= (MF_LABEL + MF_VALUE) * g->u;
}
static void MfPickBox(const MfGeo *g, int line, MfBox *o)  // a choice's word with its two arrows; also a switch's place
{
    MfRowBox(g, line, o);
    o->x += 170.0f * g->u, o->w -= 170.0f * g->u;
}
static int MfScrollFor(int focusRow, int scroll, int vis, int n)
{
    if (focusRow >= 0 && focusRow < scroll) scroll = focusRow;
    if (focusRow >= scroll + vis) scroll = focusRow - vis + 1;
    if (scroll > n - vis) scroll = n - vis;
    return scroll < 0 ? 0 : scroll;
}
static void MfThumb(const MfGeo *g, int n, int scroll, float *y0, float *y1)  // the scroll mark inside g->bar
{
    const float h = n > 0 ? MfClamp(g->bar.h * (float)g->vis / (float)n, 24.0f * g->u, g->bar.h) : g->bar.h;
    *y0 = g->bar.y + (n > g->vis ? (g->bar.h - h) * MfFrac((float)scroll, 0.0f, (float)(n - g->vis)) : 0.0f), *y1 = *y0 + h;
}
// v3.91 TABS: one tab's height in units, for the paint and the hit test alike: 49, less when 13 do not fit (125 / 150 %, small pictures)
static float MfTabPitch(const MfGeo *g)
{
    const float p = (g->win.h / g->u - 16.0f) / (float)MF_PAGES;
    return p < 49.0f ? p : 49.0f;
}
static int MfHit(const MfGeo *g, int nDial, int nRow, int scroll, const unsigned char *kind, float x, float y, int *idx)
{
    MfBox b;
    int i;
    *idx = -1;
    if (!MfIn(&g->win, x, y)) return MFH_NONE;
    if (MfIn(&g->rail, x, y)) {
        i = (int)((y - g->rail.y - 12.0f * g->u) / (MfTabPitch(g) * g->u));  // v3.91 TABS
        if (y < g->rail.y + 12.0f * g->u || i >= MF_PAGES) return MFH_WINDOW;
        *idx = i;
        return MFH_RAIL;
    }
    if (MfIn(&g->cross, x, y)) return MFH_CLOSE;
    if (y < g->head.y + g->head.h) return MFH_TITLE;
    for (i = 0; i < nDial; ++i) {
        MfDialBox(g, i, nDial, &b);
        if (MfIn(&b, x, y)) { *idx = i; return MFH_DIAL; }
    }
    if (nRow > g->vis && x >= g->bar.x - 5.0f * g->u && y >= g->bar.y && y < g->bar.y + g->bar.h) return MFH_SCROLL;
    for (i = 0; i < g->vis && scroll + i < nRow; ++i) {
        MfRowBox(g, i, &b);
        if (!MfIn(&b, x, y)) continue;
        *idx = nDial + scroll + i;
        if (kind[scroll + i] == MF_BAR) { MfTrackBox(g, i, &b); if (x >= b.x - 9 * g->u && x < b.x + b.w + 9 * g->u) return MFH_TRACK; }
        if (kind[scroll + i] == MF_CHOICE) { MfPickBox(g, i, &b); if (x >= b.x - 12.0f * g->u) return x < b.x + 24.0f * g->u ? MFH_PREV : MFH_NEXT; }  // v3.88 M: back only on the left arrow (the word never starts before 24 u)
        return MFH_ROW;
    }
    return MFH_WINDOW;
}
// ---- the file is written once: on release, on a change of row / page, on closing, or MF_SAVE_MS after the last step
#define MF_SAVE_MS 600u
typedef struct { int row, dirty; unsigned t; } MfEdit;
static void MfEditTouch(MfEdit *e, int row, unsigned now) { e->row = row, e->dirty = 1, e->t = now; }
static int MfEditDue(MfEdit *e, int row, int held, unsigned now)  // the row to save now, or -1
{
    if (!e->dirty || (row == e->row && (held || now - e->t < MF_SAVE_MS))) return -1;
    e->dirty = 0;
    return e->row;
}

// ================================================================ 5. input
// One bit a physical control, so that a control can be dead by itself (the one that opened the menu, or was held then)
#define MFB(n) (1u << (n))
enum { MFI_A, MFI_B, MFI_X, MFI_Y, MFI_LB, MFI_RB, MFI_BACK, MFI_PU, MFI_PD, MFI_PL, MFI_PR, MFI_SU, MFI_SD, MFI_SL, MFI_SR, MFI_PADREST,
       MFI_KEY, MFI_ENTER, MFI_ESC, MFI_Q, MFI_E, MFI_DEL, MFI_H, MFI_KU, MFI_KD, MFI_KL, MFI_KR, MFI_GOK, MFI_GBACK, MFI_ML, MFI_MR, MFI_MM, MFI_N };
typedef char MfBitsFit[MFI_N == 32 ? 1 : -1];
#define MFB_PAD (MFB(MFI_PADREST + 1) - 1u)
#define MFB_STICK (MFB(MFI_SU) | MFB(MFI_SD) | MFB(MFI_SL) | MFB(MFI_SR))
#define MFB_MOUSE (MFB(MFI_ML) | MFB(MFI_MR) | MFB(MFI_MM))
#define MFB_GAME (MFB(MFI_GOK) | MFB(MFI_GBACK))
#define MFB_KEYS (MFB(MFI_GOK) - MFB(MFI_KEY))
#define MFB_DIRS (MFB_STICK | MFB(MFI_PU) | MFB(MFI_PD) | MFB(MFI_PL) | MFB(MFI_PR) | MFB(MFI_KU) | MFB(MFI_KD) | MFB(MFI_KL) | MFB(MFI_KR))
// what the controls mean (the accepted plan's table: A change, B close, Y back to normal, X hide). The game's own confirm and back count too, but not
// while a control with a meaning of its own here is down: a pad whose confirm is B would close and confirm in one press.
static unsigned MfActs(unsigned d)
{
    unsigned a = 0;
#define MF_ON(i) ((d & MFB(i)) != 0)
    if (MF_ON(MFI_PU) || MF_ON(MFI_SU) || MF_ON(MFI_KU)) a |= MFA_UP;
    if (MF_ON(MFI_PD) || MF_ON(MFI_SD) || MF_ON(MFI_KD)) a |= MFA_DOWN;
    if (MF_ON(MFI_PL) || MF_ON(MFI_SL) || MF_ON(MFI_KL)) a |= MFA_LEFT;
    if (MF_ON(MFI_PR) || MF_ON(MFI_SR) || MF_ON(MFI_KR)) a |= MFA_RIGHT;
    if (MF_ON(MFI_A) || MF_ON(MFI_ENTER)) a |= MFA_OK;
    if (MF_ON(MFI_B) || MF_ON(MFI_BACK) || MF_ON(MFI_ESC) || MF_ON(MFI_KEY)) a |= MFA_CLOSE;
    if (MF_ON(MFI_LB) || MF_ON(MFI_Q)) a |= MFA_PREV;
    if (MF_ON(MFI_RB) || MF_ON(MFI_E)) a |= MFA_NEXT;
    if (MF_ON(MFI_Y) || MF_ON(MFI_DEL)) a |= MFA_RESET;
    if (MF_ON(MFI_X) || MF_ON(MFI_H)) a |= MFA_HIDE;
    if (!(d & ~(MFB_DIRS | MFB_GAME | MFB_MOUSE | MFB(MFI_PADREST)))) {
        if (MF_ON(MFI_GOK)) a |= MFA_OK;
        else if (MF_ON(MFI_GBACK)) a |= MFA_CLOSE;
    }
#undef MF_ON
    return a;
}
// Every control is dead from the opening on until it was seen up once; so whatever opened the menu (F8, Back, the pause row's confirm by key, pad or
// mouse) and whatever was held then (walking, running) does nothing in it before it was let go. A lost focus does the same.
typedef struct { unsigned dead, was; } MfKeys;
static void MfKeysDead(MfKeys *k) { k->dead = ~0u, k->was = 0; }
static unsigned MfKeysStep(MfKeys *k, unsigned down, unsigned *press)  // the live controls; *press |= the ones that went down now
{
    unsigned live;
    k->dead &= down;
    live = down & ~k->dead;
    *press |= live & ~k->was;
    k->was = live;
    return live;
}
// ---- a held direction: the press at once, then from MF_REP1 on one step each `slow` ms, from MF_REP2 on each `fast` ms (*big = 1: the big step)
#define MF_REP1 400u
#define MF_REP2 1500u
#define MF_REPGAP 250u  // a longer gap between two calls = let go unseen (a hitch, another window)
typedef struct { int dir; unsigned t0, next, last; } MfRep;
static int MfRepStep(MfRep *h, int dir, int press, unsigned now, unsigned slow, unsigned fast, int *big)
{
    const int gap = h->dir && now - h->last > MF_REPGAP;
    *big = 0, h->last = now;
    if (!dir) { h->dir = 0; return 0; }
    if (press || dir != h->dir) { h->dir = dir, h->t0 = now, h->next = MF_REP1; return dir; }
    if (gap) { h->t0 = now, h->next = MF_REP1; return 0; }
    if (now - h->t0 < h->next) return 0;
    *big = now - h->t0 >= MF_REP2;
    h->next = now - h->t0 + (*big ? fast : slow);  // from now: a slow frame never saves steps up
    return dir;
}
// ---- the wheel: over a round dial it turns the dial, anywhere else it scrolls the page (v3.88 M: the user's rule; it never changes a row)
static int MfWheelTurn(int *rest, int raw)  // DirectInput's counts (120 a notch) -> notches, up = +
{
    int n;
    if ((*rest > 0 && raw < 0) || (*rest < 0 && raw > 0)) *rest = 0;
    *rest += raw, n = *rest / 120, *rest -= n * 120;
    return n;
}

// ================================================================ 6. the controller
typedef struct { const MfRow *const *rows; const unsigned char *kind; int n, nDial; } MfPage;  // kind[n]; rows 0 .. nDial - 1 are the dials
typedef struct { unsigned live, press; float mx, my; int moved, wheel, mouse; float sx, sy; int home; } MfInput;  // since the last step; mx, my in pixels; mouse = it is in use; v3.102.0 STICK: sx, sy, home
enum { MFE_CLOSE = 1, MFE_PAGE = 2, MFE_PLACE = 4, MFE_ACT = 8, MFE_LIST = 16, MFE_S_MOVE = 32, MFE_S_SET = 64, MFE_S_OK = 128, MFE_S_DENY = 256 };
#define MF_ASK_MS 300u    // a double click does not answer its own question
typedef struct {
    int page, focus, scroll, act;         // act: the row MFE_ACT means
    int grab, grabRow;                    // MFH_TRACK, MFH_DIAL, MFH_TITLE, MFH_SCROLL while the button is down, 0 none
    float grabX, grabY, grabU;
    int hub;                              // v3.88 M: the dial was pressed on its number and the pointer has not left it: no turn yet
    int ask, ask0; unsigned askT; float askTo;  // the row whose question is up (-1 none; ask0 = as this step began) and the value it is about
    MfEdit edit; MfRow er; float want, got;  // the change that is not in the file yet, with its own copy of the row (lists are rebuilt)
    MfRep lr, ud;
    int hide;
    int rail, cross;                      // the pointer is on this page icon / on the cross
    int keepFocus[MF_PAGES], keepScroll[MF_PAGES];
    float px, py;                         // the window's place
} MfUi;
static void MfUiInit(MfUi *ui, float px, float py)
{
    int i;
    memset(ui, 0, sizeof *ui);
    ui->ask = ui->ask0 = ui->rail = ui->act = -1, ui->px = px, ui->py = py;
    for (i = 0; i < MF_PAGES; ++i) ui->keepFocus[i] = -1;
}
static int MfCanFocus(const MfPage *p, int i) { return i >= 0 && i < p->n && p->kind[i] != MF_HEAD; }
// the next row that can be chosen: dials left to right, then the rows; wrap: over the ends, else it stays
static int MfFocusMove(const MfPage *p, int focus, int dir, int wrap)
{
    int i, k = focus;
    for (i = 0; i < p->n; ++i) {
        k += dir;
        if (k < 0 || k >= p->n) {
            if (!wrap) return focus;
            k = MfWrap(k, p->n);
        }
        if (MfCanFocus(p, k)) return k;
    }
    return MfCanFocus(p, focus) ? focus : -1;
}
static int MfFocusGroup(const MfPage *p, int focus, int dir)  // a long list: the first line of the next / this or the last group
{
    int k = focus;
    if (dir < 0) {
        while (k > p->nDial && p->kind[k - 1] == MF_ITEM) --k;                        // the first line of this group
        if (k == focus) { do --k; while (k > 0 && p->kind[k] != MF_ITEM); while (k > 0 && p->kind[k - 1] == MF_ITEM) --k; }
    } else {
        while (k < p->n && p->kind[k] == MF_ITEM) ++k;
        while (k < p->n && p->kind[k] != MF_ITEM) ++k;
    }
    return k >= 0 && k < p->n && p->kind[k] == MF_ITEM ? k : focus;
}
static void MfUiShow(MfUi *ui, const MfPage *p, const MfGeo *g)  // the chosen row into the part shown, with its heading when that is the line above
{
    const int n = p->n - p->nDial, f = ui->focus - p->nDial;
    int s = MfScrollFor(f, ui->scroll, g->vis, n);
    if (f > 0 && f == s && g->vis > 1 && p->kind[ui->focus - 1] == MF_HEAD) --s;
    if (f >= 0 && f < g->vis && f == 1 && p->kind[p->nDial] == MF_HEAD) s = 0;
    ui->scroll = s;
}
static void MfUiFit(MfUi *ui, const MfPage *p, const MfGeo *g)  // after a page or its list was built: a focus that exists, a scroll in range
{
    if (!MfCanFocus(p, ui->focus)) {
        const int from = ui->focus < 0 ? -1 : ui->focus >= p->n ? p->n : ui->focus;
        ui->focus = p->n > 0 ? MfFocusMove(p, from, from >= p->n ? -1 : 1, 1) : -1;
    }
    ui->ask = ui->ask0 = -1;
    ui->scroll = MfScrollFor(-1, ui->scroll, g->vis, p->n - p->nDial);  // v3.88 M: a row in sight stays under the pointer (its heading is not pulled in)
    if (ui->focus - p->nDial < ui->scroll || ui->focus - p->nDial >= ui->scroll + g->vis) MfUiShow(ui, p, g);
}
static void MfUiKeep(MfUi *ui, const MfPage *p, const MfGeo *g)  // v3.88 M: the page was scrolled: the chosen row stays in the part shown (the dials always are)
{
    const int f = ui->focus - p->nDial, k = f < ui->scroll ? ui->scroll : f >= ui->scroll + g->vis ? ui->scroll + g->vis - 1 : f;
    if (f < 0 || k == f) return;
    ui->focus = MfCanFocus(p, p->nDial + k) ? p->nDial + k : MfFocusMove(p, p->nDial + k, f < ui->scroll ? 1 : -1, 0);
}
static float MfUiVal(const MfUi *ui, const MfRow *r, int row)  // the value to show and to step from: a change that a setter only takes with save counts already
{
    const float v = r->get ? r->get(r->arg) : 0.0f;
    return ui->edit.dirty && ui->edit.row == row && ui->er.set == r->set && ui->er.arg == r->arg && v == ui->got ? ui->want : v;
}
static void MfUiWrite(MfUi *ui)  // save 1: the value now. Someone else (the ini poll) changed it since: theirs is the later word
{
    const MfRow *r = &ui->er;
    const float v = r->get ? r->get(r->arg) : ui->want;
    ui->edit.dirty = 0;
    if (r->set) r->set(r->arg, v == ui->got ? ui->want : v, 1);
}
static void MfUiFlush(MfUi *ui, int row, int held, unsigned now) { if (MfEditDue(&ui->edit, row, held, now) >= 0) MfUiWrite(ui); }  // row -2 = now, whatever is chosen
static int MfUiPut(MfUi *ui, const MfPage *p, int row, float v, int sure, unsigned now)  // a new value: 1 = changed, 0 = the same, -1 = grey, 2 = asks first
{
    const MfRow *r = p->rows[row];
    if (!r->set || MfRowWhy(r)) return -1;
    if (ui->edit.dirty && ui->edit.row != row) MfUiFlush(ui, -2, 0, now);
    v = MfSnap(v, MfRowLo(r), MfRowHi(r), MfRowStep(r));
    if (v == MfUiVal(ui, r, row)) return 0;
    if ((r->flags & MFR_ASK) && !sure) { ui->ask = row, ui->askT = now, ui->askTo = v; return 2; }
    g_mfRefused = 0;  // v3.97.0 ROWS
    if (r->kind == MF_SWITCH || (r->flags & MFR_ASK)) {  // one press, one word: written at once
        ui->edit.dirty = 0;
        r->set(r->arg, v, 1);
        return g_mfRefused ? -1 : 1;  // v3.97.0 ROWS
    }
    r->set(r->arg, v, 0);
    if (g_mfRefused) return -1;  // v3.97.0 ROWS: (what was taken before it still waits for its save)
    ui->er = *r, ui->want = v, ui->got = r->get ? r->get(r->arg) : v;
    MfEditTouch(&ui->edit, row, now);
    return 1;
}
static int MfPutEvents(const MfRow *r, int put, int loud)  // a changed choice can change the page's list (Travel's World)
{
    return put < 0 ? MFE_S_DENY : !put ? 0 : put == 2 ? MFE_S_MOVE : (loud ? MFE_S_SET : 0) | (r->kind == MF_CHOICE ? MFE_LIST : 0);
}
static int MfUiStepRow(MfUi *ui, const MfPage *p, int row, int dir, int big, int fresh, unsigned now)  // left / right, an arrow, a wheel notch
{
    const MfRow *r = p->rows[row];
    const float v = ui->ask0 == row ? ui->askTo : MfUiVal(ui, r, row);  // (a question goes on from the value it asked about)
    float to;
    if (r->kind == MF_SWITCH) to = dir > 0 ? 1.0f : 0.0f;
    else if (r->kind == MF_CHOICE && (r->flags & MFR_CUSTOM) && v < 0.0f) to = dir > 0 ? 0.0f : (float)(r->count - 1);  // v3.97.0 ROWS: from "Custom": the first word, the last one
    else if (r->kind == MF_CHOICE) to = fresh ? (float)MfWrap((int)floorf(v + 0.5f) + dir, r->count) : v + (float)dir;
    else if (r->kind == MF_BAR && (r->flags & MFR_CUSTOM) && !big && r->step > 0.0f) to = MfStepNext(v, r->lo, r->hi, r->step, dir);  // v3.97.0 JOINT
    else if (MfIsValue(r->kind)) to = big && r->big > 0.0f ? MfSnap(v, r->lo, r->hi, MfRowStep(r)) + r->big * (float)dir : MfStepBy(v, r->lo, r->hi, MfRowStep(r), dir);
    else return 0;
    if (!fresh && ((r->flags & MFR_ASK) || MfRowWhy(r))) return 0;  // (a held key on a grey row buzzes once, and never answers)
    return MfPutEvents(r, MfUiPut(ui, p, row, to, 0, now), 1);
}
static int MfUiOk(MfUi *ui, const MfPage *p, int row, unsigned now)  // A, Enter, a click on the row
{
    const MfRow *r = p->rows[row];
    const int asked = (r->flags & MFR_ASK) && ui->ask0 == row, value = r->kind == MF_SWITCH || r->kind == MF_CHOICE || MfIsValue(r->kind);
    if (r->kind == MF_HEAD) return 0;
    if (asked && !MfRowWhy(r)) {
        if (now - ui->askT < MF_ASK_MS) { ui->ask = row; return 0; }
        if (value) return MfPutEvents(r, MfUiPut(ui, p, row, ui->askTo, 1, now), 1);
    }
    if (r->kind == MF_SWITCH) return MfPutEvents(r, MfUiPut(ui, p, row, MfUiVal(ui, r, row) > 0.5f ? 0.0f : 1.0f, 0, now), 1);
    if (value) return MfUiStepRow(ui, p, row, 1, 0, 1, now);
    if (MfRowWhy(r)) return MFE_S_DENY;
    if ((r->flags & MFR_ASK) && !asked) { ui->ask = row, ui->askT = now; return MFE_S_MOVE; }
    ui->act = row;
    return MFE_ACT;
}
static int MfUiReset(MfUi *ui, const MfPage *p, int row, unsigned now)
{
    const MfRow *r = p->rows[row];
    if (!r->set || r->kind == MF_ITEM || r->kind == MF_ACTION || r->kind == MF_HEAD) return 0;
    if (r->def < MfRowLo(r)) return MFE_S_DENY;  // no normal value (Health)
    return MfPutEvents(r, MfUiPut(ui, p, row, r->def, 0, now), 1);
}
static void MfUiPage(MfUi *ui, int page, unsigned now)  // the host builds the page's list after it (MFE_PAGE) and calls MfUiFit
{
    MfUiFlush(ui, -2, 0, now);
    ui->keepFocus[ui->page] = ui->focus, ui->keepScroll[ui->page] = ui->scroll;
    ui->page = MfWrap(page, MF_PAGES);
    ui->focus = ui->keepFocus[ui->page], ui->scroll = ui->keepScroll[ui->page];
    ui->ask = ui->ask0 = -1, ui->grab = 0;
    memset(&ui->lr, 0, sizeof ui->lr), memset(&ui->ud, 0, sizeof ui->ud);
}
static void MfUiDrop(MfUi *ui, unsigned now)  // another window in front, or the end: no drag, no question, no hidden window; what is changed is saved
{
    ui->grab = 0, ui->ask = ui->ask0 = -1, ui->hide = 0, ui->rail = -1, ui->cross = 0;
    memset(&ui->lr, 0, sizeof ui->lr), memset(&ui->ud, 0, sizeof ui->ud);
    MfUiFlush(ui, -2, 0, now);
}
#ifdef HUDSTYLE_API_H
static int MfUiDrag(MfUi *ui, const MfGeo *g, const MfPage *p, const MfInput *in, int W, int H, unsigned now)
{
    MfBox b;
    float cx, cy, r;
    const MfRow *row = ui->grabRow >= 0 && ui->grabRow < p->n ? p->rows[ui->grabRow] : NULL;
    if (ui->grab == MFH_TITLE) MfPlaceOf(W, H, g, in->mx - ui->grabX, in->my - ui->grabY, &ui->px, &ui->py);
    else if (ui->grab == MFH_SCROLL) {
        const int n = p->n - p->nDial;
        float y0, y1, way;
        MfThumb(g, n, ui->scroll, &y0, &y1), way = g->bar.h - (y1 - y0);
        if (way > 0.5f) ui->scroll = MfScrollFor(-1, (int)floorf(MfClamp((in->my - ui->grabY - g->bar.y) / way, 0, 1) * (float)(n - g->vis) + 0.5f), g->vis, n);
        MfUiKeep(ui, p, g);  // v3.88 M: Enter must not act on a row out of sight
    } else if (row && ui->grab == MFH_TRACK) {
        MfTrackBox(g, 0, &b);  // (the row may have been scrolled: only x counts)
        return MfPutEvents(row, MfUiPut(ui, p, ui->grabRow, row->lo + HstBarAt(b.x, b.x + b.w, in->mx) * (row->hi - row->lo), 0, now), 0) & ~MFE_S_DENY;
    } else if (row && ui->grab == MFH_DIAL) {
        MfDialAt(g, ui->grabRow, p->nDial, &cx, &cy, &r);
        if (ui->hub && (in->mx - cx) * (in->mx - cx) + (in->my - cy) * (in->my - cy) < 0.36f * r * r) return 0;  // v3.88 M: still on the number
        ui->hub = 0;
        ui->grabU = HstDialAt(cx, cy, in->mx, in->my, ui->grabU);
        return MfPutEvents(row, MfUiPut(ui, p, ui->grabRow, row->lo + ui->grabU * (row->hi - row->lo), 0, now), 0) & ~MFE_S_DENY;
    }
    return 0;
}
static int MfUiPress(MfUi *ui, const MfGeo *g, const MfPage *p, const MfInput *in, int W, int H, unsigned now)  // the left button went down
{
    int idx, ev = 0;
    float cx, cy, r, y0, y1;
    const int hit = MfHit(g, p->nDial, p->n - p->nDial, ui->scroll, p->kind + p->nDial, in->mx, in->my, &idx);
    if (idx >= 0 && hit != MFH_RAIL && MfCanFocus(p, idx)) ui->focus = idx;
    switch (hit) {
    case MFH_CLOSE: return MFE_CLOSE;
    case MFH_RAIL:
        if (idx == ui->page) return 0;
        MfUiPage(ui, idx, now);
        return MFE_PAGE | MFE_S_OK;
    case MFH_TITLE: ui->grab = MFH_TITLE, ui->grabX = in->mx - g->win.x, ui->grabY = in->my - g->win.y; return 0;
    case MFH_SCROLL:
        MfThumb(g, p->n - p->nDial, ui->scroll, &y0, &y1);
        ui->grab = MFH_SCROLL, ui->grabY = in->my >= y0 && in->my < y1 ? in->my - y0 : 0.5f * (y1 - y0);
        return MfUiDrag(ui, g, p, in, W, H, now);
    case MFH_DIAL:
        MfDialAt(g, idx, p->nDial, &cx, &cy, &r);
        if (!HstDialHit(cx, cy, r, in->mx, in->my)) return 0;
        if (MfRowWhy(p->rows[idx])) return MFE_S_DENY;
        ui->hub = 1, ui->grab = MFH_DIAL, ui->grabRow = idx, ui->grabU = MfFrac(MfUiVal(ui, p->rows[idx], idx), p->rows[idx]->lo, p->rows[idx]->hi);
        if ((in->mx - cx) * (in->mx - cx) + (in->my - cy) * (in->my - cy) < 0.36f * r * r) return 0;  // on the number: the turn starts from where it is
        ui->hub = 0, ui->grabU = -1.0f;
        return MfUiDrag(ui, g, p, in, W, H, now);
    case MFH_TRACK:
        if (MfRowWhy(p->rows[idx])) return MFE_S_DENY;
        ui->grab = MFH_TRACK, ui->grabRow = idx;
        return MfUiDrag(ui, g, p, in, W, H, now);
    case MFH_PREV: case MFH_NEXT:
        if (hit == MFH_NEXT && ui->ask0 == idx) return MfUiOk(ui, p, idx, now);  // v3.88 M: a click on the question's word is the yes; the left arrow steps back
        return MfUiStepRow(ui, p, idx, hit == MFH_NEXT ? 1 : -1, 0, 1, now);
    case MFH_ROW: if (!MfIsValue(p->kind[idx])) ev = MfUiOk(ui, p, idx, now); return ev;
    default: return 0;
    }
}
// One step a tick while the menu is open. Returns MFE_*: the host closes, builds a page, runs an act, saves the place, plays the sounds.
static int MfUiStep(MfUi *ui, const MfGeo *g, const MfPage *p, const MfInput *in, int W, int H, unsigned now)
{
    const unsigned act = MfActs(in->live), was = MfActs(in->live & ~in->press), press = act & ~was;
    const unsigned tap = MfActs(in->press) & ~act;  // pressed and let go between two steps
    const unsigned hit = press | tap;
    const int focus0 = ui->focus, nRow = p->n - p->nDial;
    int ev = 0, idx = -1, h, d, s, big;
    ui->ask0 = ui->ask;
    if (hit || (in->press & ~MFB(MFI_MM)) || in->wheel) ui->ask = -1;  // any input takes a question back; the row's own handler answers it or asks anew
    ui->hide = (act & MFA_HIDE) != 0;  // (v3.88 M: a press of the wheel does nothing; it is easily made while scrolling)
    // ---- a drag keeps its control until the button is up, also outside the window
    if (ui->grab) {
        if (in->live & MFB(MFI_ML)) ev |= MfUiDrag(ui, g, p, in, W, H, now);
        else {
            if (ui->grab == MFH_TITLE) ev |= MFE_PLACE;
            else if (ui->grab != MFH_SCROLL) MfUiFlush(ui, -2, 0, now), ev |= MFE_S_SET;
            ui->grab = 0;
        }
    }
    // ---- the pointer
    h = ui->hide ? MFH_NONE : MfHit(g, p->nDial, nRow, ui->scroll, p->kind + p->nDial, in->mx, in->my, &idx);
    ui->rail = h == MFH_RAIL && in->mouse ? idx : -1, ui->cross = h == MFH_CLOSE && in->mouse;  // (a pointer that rests there says nothing)
    if (!ui->grab && !ui->hide) {
        if (in->press & MFB(MFI_MR)) {
            if (ui->ask0 < 0) return ev | MFE_CLOSE;  // (the question first)
        }
        else if (in->press & MFB(MFI_ML)) {
            ev |= MfUiPress(ui, g, p, in, W, H, now);
            if (ev & (MFE_CLOSE | MFE_PAGE)) return ev;
        } else if (in->moved && idx >= 0 && h != MFH_RAIL && MfCanFocus(p, idx)) ui->focus = idx;
        if (in->wheel) {
            if (h == MFH_DIAL) ui->focus = idx, ev |= MfUiStepRow(ui, p, idx, in->wheel > 0 ? 1 : -1, 0, 1, now);  // v3.88 M: only the round dials turn with it
            else if (nRow > g->vis) {
                const int by = nRow > 6 * g->vis ? 3 : 1;
                ui->scroll = MfScrollFor(-1, ui->scroll - by * in->wheel, g->vis, nRow);
                MfHit(g, p->nDial, nRow, ui->scroll, p->kind + p->nDial, in->mx, in->my, &idx);
                if (MfCanFocus(p, idx) && idx >= p->nDial) ui->focus = idx;
                else MfUiKeep(ui, p, g);  // the pointer is elsewhere
            }
        }
    } else if (ui->hide && in->wheel && MfCanFocus(p, ui->focus) && p->kind[ui->focus] == MF_DIAL) ev |= MfUiStepRow(ui, p, ui->focus, in->wheel > 0 ? 1 : -1, 0, 1, now);
    // ---- keys and pad
    if (hit & MFA_CLOSE) {
        if (ui->ask0 < 0) return ev | MFE_CLOSE;
    }
    if ((hit & (MFA_PREV | MFA_NEXT)) && !ui->hide && g_mfOne < 0) {  // v3.115.0 X2
        MfUiPage(ui, ui->page + (hit & MFA_NEXT ? 1 : -1), now);
        return ev | MFE_PAGE | MFE_S_OK;
    }
    d = act & MFA_UP ? -1 : act & MFA_DOWN ? 1 : tap & MFA_UP ? -1 : tap & MFA_DOWN ? 1 : 0;
    s = MfRepStep(&ui->ud, d, (hit & (MFA_UP | MFA_DOWN)) != 0, now, 80, 30, &big);
    if (s && !ui->grab) {
        const int fresh = (hit & (MFA_UP | MFA_DOWN)) != 0, to = MfFocusMove(p, ui->focus, s, fresh);
        if (to != ui->focus) {
            ui->focus = to, MfUiShow(ui, p, g);
            ev |= MFE_S_MOVE;
        }
    }
    d = act & MFA_LEFT ? -1 : act & MFA_RIGHT ? 1 : tap & MFA_LEFT ? -1 : tap & MFA_RIGHT ? 1 : 0;
    s = MfRepStep(&ui->lr, d, (hit & (MFA_LEFT | MFA_RIGHT)) != 0, now, 110, 90, &big);
    if (ui->focus != focus0 && !(hit & (MFA_LEFT | MFA_RIGHT))) s = 0;  // (a held left / right does not run on into another row)
    if (s && !ui->grab && MfCanFocus(p, ui->focus)) {
        const int fresh = (hit & (MFA_LEFT | MFA_RIGHT)) != 0;
        if (p->kind[ui->focus] == MF_ITEM) {
            const int to = MfFocusGroup(p, ui->focus, s);
            if (to != ui->focus) ui->focus = to, MfUiShow(ui, p, g), ev |= MFE_S_MOVE;
        } else ev |= MfUiStepRow(ui, p, ui->focus, s, big, fresh, now);
    }
    if (!ui->grab && MfCanFocus(p, ui->focus)) {
        if ((hit & MFA_OK) && !(ev & MFE_ACT)) ev |= MfUiOk(ui, p, ui->focus, now);
        else if (hit & MFA_RESET) ev |= MfUiReset(ui, p, ui->focus, now);
    }
    if (ui->focus != ui->ask) ui->ask = -1;
    MfUiFlush(ui, ui->focus, ui->grab == MFH_TRACK || ui->grab == MFH_DIAL || (act & (MFA_LEFT | MFA_RIGHT)) != 0, now);
    return ev;
}

#ifndef MENU_TEST_NO_PAINT
// ================================================================ 7. the painting (menu.inc and the picture test draw with the same code)
enum { MF_VTX = 49152 };  // the window's own buffer (HST_VTX_MENU is only the usual size: without a picture sheet and letters the 5 x 7 text is rectangles)
typedef struct { float u[MF_MAXROWS], f[MF_MAXROWS]; } MfAnim;  // shown value 0..1, how much a row is the chosen one
static void MfAnimReset(MfAnim *a) { memset(a, 0xFF, sizeof *a); }  // (NaN: MfEase takes the true value at once)
static float MfRowFrac(const MfUi *ui, const MfRow *r, int row) { return MfFrac(MfUiVal(ui, r, row), MfRowLo(r), MfRowHi(r)); }
static void MfAnimStep(MfAnim *a, const MfUi *ui, const MfPage *p, float dt)
{
    int i;
    for (i = 0; i < p->n; ++i) {
        const int k = p->kind[i], hand = ui->grab && ui->grabRow == i && (ui->grab == MFH_TRACK || ui->grab == MFH_DIAL);
        a->f[i] = MfEase(a->f[i], ui->focus == i ? 1.0f : 0.0f, dt * 1.5f);
        if (MfIsValue(k) || k == MF_SWITCH) a->u[i] = MfEase(a->u[i], MfRowFrac(ui, p->rows[i], i), hand ? 0.0f : dt);
    }
}
enum { MFK_OK, MFK_RESET, MFK_PREV, MFK_NEXT, MFK_CLOSE, MFK_HIDE, MFK_N };
typedef struct {
    const MfGeo *g; const MfPage *p; const MfUi *ui; const MfAnim *an;
    const char *cap[MFK_N];                    // the words on the key caps: the pad's after pad input, else the keyboard's
    const char *note;                          // a notice (MfSay) while the menu is open
    const char *move;                          // v3.102.0 STICK: the word on the cap that moves the window; NULL = no pad in use
    void (*sample)(HstBatch *b, const HstLook *l, float x0, float y0, float x1, float y1);  // the HUD page's picture; NULL = an empty frame
    float t;                                   // seconds, for the look's own movement
    const char *(*wait)(const MfRow *r);       // v3.97.0 ROWS: MfRowNote; NULL = no row has one
    int (*word)(const MfRow *r, int v, unsigned *rgb);  // v3.91 LOOK: 1 = the choice's word v is a colour's name: *rgb = that colour; NULL = none is
} MfView;
// v3.91 LOOK: a colour as the text of its own name: lifted toward white until it reads on the window's dark ground and on the chosen row. Under a special
// filter every hue is the filter's, so the word stays plain text there
static unsigned MfWordRgb(const HstLook *l, unsigned rgb)
{
    const unsigned back = HstMix(l->panel0, l->accent, 0.26f * HstClampF(0.34f / (HstLight(l->accent) + 0.02f), 0.40f, 1.0f));  // (HSP_ROW's wash)
    int i;
    if (l->vision != HBT_STOCK) return l->text;
    for (i = 0; i < 12 && HstContrast(rgb, back) < 4.5f; ++i) rgb = HstMix(rgb, 0xFFFFFFu, 0.10f);
    return rgb;
}
static const char *const kMfPage[MF_PAGES] = { "Player", "Combat", "Items", "Enemies", "Random", "Camera", "Picture", "Fog", "HUD", "Sound", "Travel", "Eileen", "Settings" };  // v3.91 TABS
static const char *const kMfWhen[4] = { "Works at once", "When you close the menu", "In the next room", "At the next start" };
// The icons live in the look's picture sheet. While there is none (still baking, or too little memory for one: hudstyle.inc) plain lines and
// short words take their place, so the window is complete without it.
static void MfMark(HstBatch *b, const HstLook *l, int icon, float cx, float cy, float s, HstCol c)
{
    const float w = 0.10f * s, q = 0.28f * s;
    if (l->cells) { HstIcon(b, icon, cx, cy, s, c); return; }
    if (icon == HSI_CLOSE) HstLine(b, cx - q, cy - q, cx + q, cy + q, w, c, c), HstLine(b, cx - q, cy + q, cx + q, cy - q, w, c, c);
    else if (icon == HSI_LOCK) {
        HstRRect(b, cx - 0.30f * s, cy - 0.05f * s, cx + 0.30f * s, cy + 0.40f * s, 0.06f * s, c, c);
        HstRing(b, cx, cy - 0.08f * s, 0.15f * s, 0.25f * s, -1.5707963f, 1.5707963f, c, c);
    }
}
// HstTextFit shrinks to 80 % and then cuts. The 5 x 7 letters (no letter sheet) are much wider, and a cut number is worse than a small one: shrink on
static float MfFit(HstBatch *b, const HstLook *l, const HstFont *f, float x, float y, float h, int align, const char *s, unsigned rgb, float a, float maxW)
{
    const float mid = y + HstTextMid(f, h), h0 = h;
    while (h > 0.45f * h0 && HstTextW(f, s, h) > maxW) h *= 0.95f;
    return HstTextFit(b, l, f, x, h == h0 ? y : mid - HstTextMid(f, h), h, align, s, rgb, a, maxW);
}
static void MfRailIcon(HstBatch *b, const HstLook *l, const HstFont *f, int page, float cx, float cy, float u, unsigned rgb)
{
    static const unsigned char kIcon[MF_PAGES] = { HSI_HEART, HSI_BLADES, HSI_ITEMS, HSI_ENEMY, HSI_DIE, HSI_CAMERA, HSI_PICTURE, HSI_WAVES, HSI_EYE, HSI_SPEAKER, HSI_TRAVEL, HSI_FRIEND, HSI_SETTINGS };  // v3.91 TABS
    static const char *const kWord[MF_PAGES] = { "Player", "Fight", "Items", "Foes", "Dice", "View", "Pict.", "Fog", "HUD", "Sound", "Travel", "Eileen", "Setup" };
    if (l->cells) HstIcon(b, kIcon[page], cx, cy, 24.0f * u, HstC(l, rgb, 1.0f));
    else MfFit(b, l, f, cx, cy - HstTextMid(f, 18.0f * u), 18.0f * u, HSL_CENTRE, kWord[page], rgb, 1.0f, 46.0f * u);
}
static void MfSplit(const HstFont *f, const char *s, float h, float w, char *a, char *c, size_t n)  // one line, or two broken at a blank
{
    size_t i, cut = 0;
    a[0] = c[0] = 0;
    if (!s) return;
    strncpy_s(a, n, s, _TRUNCATE);
    if (HstTextW(f, a, h) <= w) return;
    for (i = 0; a[i]; ++i) {
        if (a[i] != ' ') continue;
        a[i] = 0;
        if (HstTextW(f, a, h) <= w) cut = i;
        a[i] = ' ';
    }
    if (!cut) return;  // (one long word: MfFit shrinks it)
    strncpy_s(c, n, a + cut + 1, _TRUNCATE);
    a[cut] = 0;
}
static HstVal MfValOf(const MfRow *r, float u, float focus, int press, int off)
{
    HstVal v;
    v.u = u == u ? u : 0.0f, v.mark = r->def >= r->lo && r->hi > r->lo ? MfFrac(r->def, r->lo, r->hi) : -1.0f;
    v.from = r->lo < 0.0f && r->hi > 0.0f ? MfFrac(0.0f, r->lo, r->hi) : 0.0f;
    v.focus = focus == focus ? focus : 0.0f, v.press = press ? 1.0f : 0.0f, v.off = off;
    return v;
}
static void MfPaintDial(HstBatch *b, const HstLook *l, const HstFont *f, const MfView *v, int i)
{
    const MfRow *r = v->p->rows[i];
    const float u = v->g->u;
    const int off = MfRowWhy(r) != NULL;
    const unsigned dim = off ? l->textOff : l->textDim;
    HstVal val = MfValOf(r, v->an->u[i], v->an->f[i], v->ui->grab == MFH_DIAL && v->ui->grabRow == i, off);
    float cx, cy, rad;
    char s[48];
    MfBox bx;
    MfDialBox(v->g, i, v->p->nDial, &bx), MfDialAt(v->g, i, v->p->nDial, &cx, &cy, &rad);
    HstDial(b, l, cx, cy, rad, &val);
    if (r->mark0 != r->mark1 && r->hi > r->lo) {  // the range Options offers: a thin arc outside the ring with an end tick at each side
        const float w = b->px > 1.0f ? b->px : 1.0f, a0 = HST_DIAL_A0 + HST_DIAL_SPAN * MfFrac(r->mark0, r->lo, r->hi), a1 = HST_DIAL_A0 + HST_DIAL_SPAN * MfFrac(r->mark1, r->lo, r->hi);
        const HstCol c = HstC(l, dim, 0.9f), e = HstC(l, off ? l->textOff : l->text, 1.0f);
        HstRing(b, cx, cy, 1.05f * rad - 0.5f * w, 1.05f * rad + 0.5f * w, a0, a1, c, c);
        HstLine(b, cx + sinf(a0) * rad, cy - cosf(a0) * rad, cx + sinf(a0) * 1.13f * rad, cy - cosf(a0) * 1.13f * rad, 2.0f * w, e, e);
        HstLine(b, cx + sinf(a1) * rad, cy - cosf(a1) * rad, cx + sinf(a1) * 1.13f * rad, cy - cosf(a1) * 1.13f * rad, 2.0f * w, e, e);
    }
    MfValueText(r, MfUiVal(v->ui, r, i), s, sizeof s);
    MfFit(b, l, f, cx, cy - HstTextMid(f, 25.0f * u), 25.0f * u, HSL_CENTRE, s, off ? l->textOff : l->text, 1.0f, 1.30f * rad);
    if (off) MfMark(b, l, HSI_LOCK, cx, cy + 0.66f * rad, 15.0f * u, HstC(l, l->textOff, 1.0f));
    MfFit(b, l, f, cx, cy + 46.0f * u, 22.0f * u, HSL_CENTRE, r->label, off ? l->textOff : v->an->f[i] > 0.5f ? l->text : l->textDim, 1.0f, bx.w - 6.0f * u);
}
static void MfPaintRow(HstBatch *b, const HstLook *l, const HstFont *f, const MfView *v, int line, int i)
{
    const MfRow *r = v->p->rows[i];
    const float u = v->g->u, th = 24.0f * u, fo = v->an->f[i] == v->an->f[i] ? v->an->f[i] : 0.0f;
    const int off = MfRowWhy(r) != NULL, asked = v->ui->ask == i, queued = (r->flags & MFR_QUEUED) != 0;
    const unsigned tc = off ? l->textOff : l->text;
    float cy, ty, x1;
    HstVal val;
    MfBox bx, t;
    char s[64];
    MfRowBox(v->g, line, &bx);
    cy = bx.y + 0.5f * bx.h, ty = cy - HstTextMid(f, th), x1 = bx.x + bx.w;
    if (r->kind == MF_HEAD) {
        const float h = 20.0f * u;
        MfFit(b, l, f, bx.x, bx.y + 0.66f * bx.h - HstTextMid(f, h), h, HSL_LEFT, r->label, l->textDim, 1.0f, bx.w);
        HstRect(b, bx.x - 8.0f * u, HstRound(bx.y + bx.h) - 2.0f * HstRound(b->px), x1 + 8.0f * u, HstRound(bx.y + bx.h), HstC(l, l->accent, 0.55f), HstC(l, l->accent, 0.55f));
        return;
    }
    HstPanel(b, l, HSP_ROW, bx.x - 8.0f * u, bx.y, x1 + 8.0f * u, bx.y + bx.h, fo);
    if (asked) {
        HstPanel(b, l, HSP_CHIP, bx.x - 2.0f * u, bx.y + 5.0f * u, x1 + 2.0f * u, bx.y + bx.h - 5.0f * u, 1.0f);
        if (r->kind == MF_ACTION || r->kind == MF_ITEM) s[0] = 0;
        else if (r->kind == MF_SWITCH) strcpy_s(s, sizeof s, v->ui->askTo > 0.5f ? "On" : "Off");
        else MfValueText(r, v->ui->askTo, s, sizeof s);
        strcat_s(s, sizeof s, s[0] ? "? Confirm again" : "Sure? Confirm again");
        if (r->kind == MF_CHOICE) {  // v3.88 M: its left arrow still works, so it is seen, in its place; the question stands right of it
            MfPickBox(v->g, line, &t);
            MfFit(b, l, f, bx.x + 4.0f * u, ty, th, HSL_LEFT, r->label, l->textDim, 1.0f, (MF_LABEL - 4.0f) * u);
            HstArrow(b, l, t.x + 9.0f * u, cy, 15.0f * u, -1, fo, 0);
            MfFit(b, l, f, 0.5f * (t.x + 24.0f * u + x1), ty, th, HSL_CENTRE, s, l->warn, 1.0f, x1 - t.x - 24.0f * u);
            return;
        }
        MfFit(b, l, f, bx.x + 0.5f * bx.w, ty, th, HSL_CENTRE, s, l->warn, 1.0f, bx.w - 20.0f * u);
        return;
    }
    switch (r->kind) {
    case MF_DIAL: case MF_BAR:
        MfFit(b, l, f, bx.x + 4.0f * u, ty, th, HSL_LEFT, r->label, tc, 1.0f, (MF_LABEL - 16.0f) * u);
        MfTrackBox(v->g, line, &t);
        val = MfValOf(r, v->an->u[i], fo, v->ui->grab == MFH_TRACK && v->ui->grabRow == i, off);
        if (r->mark0 != r->mark1 && r->hi > r->lo) {
            const HstCol c = HstC(l, off ? l->textOff : l->textDim, 1.0f);
            const float m0 = t.x + t.w * MfFrac(r->mark0, r->lo, r->hi), m1 = t.x + t.w * MfFrac(r->mark1, r->lo, r->hi), w = b->px > 1.0f ? b->px : 1.0f;
            HstRect(b, HstRound(m0 - w), cy + 7.0f * u, HstRound(m0 - w) + 2.0f * w, cy + 13.0f * u, c, c), HstRect(b, HstRound(m1 - w), cy + 7.0f * u, HstRound(m1 - w) + 2.0f * w, cy + 13.0f * u, c, c);
            HstRect(b, m0, HstRound(cy + 12.0f * u), m1, HstRound(cy + 12.0f * u) + HstRound(w), c, c);
        }
        HstBar(b, l, t.x, HstRound(cy - 4.0f * u), t.x + t.w, HstRound(cy + 4.0f * u), 1, &val);
        MfValueText(r, MfUiVal(v->ui, r, i), s, sizeof s);
        MfFit(b, l, f, x1, ty, th, HSL_RIGHT, s, tc, 1.0f, (MF_VALUE - (off ? 30.0f : 12.0f)) * u);
        if (off) MfMark(b, l, HSI_LOCK, x1 - MF_VALUE * u + 18.0f * u, cy, 16.0f * u, HstC(l, l->textOff, 1.0f));
        break;
    case MF_SWITCH: {
        const float on = v->an->u[i] == v->an->u[i] ? v->an->u[i] : 0.0f;
        MfFit(b, l, f, bx.x + 4.0f * u, ty, th, HSL_LEFT, r->label, tc, 1.0f, bx.w - 130.0f * u);
        HstText(b, l, f, x1 - 58.0f * u, cy - HstTextMid(f, 20.0f * u), 20.0f * u, HSL_RIGHT, (r->flags & MFR_CUSTOM) && MfUiVal(v->ui, r, i) == -1.0f ? "Custom" /* v3.97.0 ROWS */ : MfUiVal(v->ui, r, i) > 0.5f ? "On" : "Off", off ? l->textOff : on > 0.5f ? l->text : l->textDim, 1.0f);
        HstSwitch(b, l, x1 - 48.0f * u, cy - 12.0f * u, 24.0f * u, on, fo, off);
        if (off) MfMark(b, l, HSI_LOCK, x1 - 104.0f * u, cy, 16.0f * u, HstC(l, l->textOff, 1.0f));
        break; }
    case MF_CHOICE:
        MfFit(b, l, f, bx.x + 4.0f * u, ty, th, HSL_LEFT, r->label, tc, 1.0f, (MF_LABEL - 4.0f) * u);
        MfPickBox(v->g, line, &t);
        MfValueText(r, MfUiVal(v->ui, r, i), s, sizeof s);
        HstArrow(b, l, t.x + 9.0f * u, cy, 15.0f * u, -1, fo, off), HstArrow(b, l, x1 - 9.0f * u, cy, 15.0f * u, 1, fo, off);
        {
            unsigned wc = tc, rgb;  // v3.91 LOOK
            if (!off && v->word && v->word(r, (int)(MfUiVal(v->ui, r, i) + 0.5f), &rgb)) wc = MfWordRgb(l, rgb);
            MfFit(b, l, f, t.x + 0.5f * t.w, ty, th, HSL_CENTRE, s, wc, 1.0f, t.w - (off ? 88.0f : 48.0f) * u);
        }
        if (off) MfMark(b, l, HSI_LOCK, x1 - 30.0f * u, cy, 16.0f * u, HstC(l, l->textOff, 1.0f));
        break;
    default: {  // MF_ITEM, MF_ACTION
        const float have = r->kind == MF_ITEM && r->get ? r->get(r->arg) : 0.0f;
        float x = x1 - 4.0f * u;
        if (off) MfMark(b, l, HSI_LOCK, x - 8.0f * u, cy, 16.0f * u, HstC(l, l->textOff, 1.0f)), x -= 26.0f * u;
        else if (queued) {  // it runs after the menu closed: an open ring; the chosen one says so
            if (fo > 0.5f) {
                const float h = 18.0f * u, w = HstTextW(f, "on closing", h);
                HstPanel(b, l, HSP_CHIP, x - w - 16.0f * u, cy - 12.0f * u, x, cy + 12.0f * u, 0.0f);
                HstText(b, l, f, x - 8.0f * u, cy - HstTextMid(f, h), h, HSL_RIGHT, "on closing", l->text, 1.0f), x -= w + 24.0f * u;
            } else HstRing(b, x - 6.0f * u, cy, 3.6f * u, 5.6f * u, 0.0f, 6.2831853f, HstC(l, l->accent, 1.0f), HstC(l, l->accent, 1.0f)), x -= 20.0f * u;
        } else if (r->kind == MF_ACTION) HstArrow(b, l, x - 5.0f * u, cy, 15.0f * u, 1, fo, 0), x -= 22.0f * u;
        if (have > 0.0f) {
            _snprintf_s(s, sizeof s, _TRUNCATE, "%.0f", have);
            x -= HstText(b, l, f, x, ty, th, HSL_RIGHT, s, off ? l->textOff : l->textDim, 1.0f) + 10.0f * u;
        }
        MfFit(b, l, f, bx.x + 4.0f * u, ty, th, HSL_LEFT, r->label, tc, 1.0f, x - bx.x - 8.0f * u);
        break; }
    }
}
static float MfPaintCaps(HstBatch *b, const HstLook *l, const HstFont *f, const MfView *v, float x, float cy, float maxW)  // the bottom line's keys
{
    const MfUi *ui = v->ui;
    const int k = MfCanFocus(v->p, ui->focus) ? v->p->kind[ui->focus] : MF_HEAD, val = MfIsValue(k) || k == MF_SWITCH || k == MF_CHOICE;
    struct { const char *a, *c, *t; } d[5];
    float u = v->g->u, w = 0.0f, z = 1.0f;
    int i, n = 0, pass;
    if (k != MF_HEAD) d[n].a = v->cap[MFK_OK], d[n].c = NULL, d[n++].t = ui->ask >= 0 ? "Yes" : val ? "Change" : "Select";
    if (val) d[n].a = v->cap[MFK_RESET], d[n].c = NULL, d[n++].t = "Reset";
    if (g_mfOne < 0) d[n].a = v->cap[MFK_PREV], d[n].c = v->cap[MFK_NEXT], d[n++].t = "Page";
    if (v->move && ui->ask < 0) d[n].a = v->move, d[n].c = NULL, d[n++].t = "Move";  // v3.102.0 STICK
    d[n].a = v->cap[MFK_CLOSE], d[n].c = NULL, d[n++].t = ui->ask >= 0 ? "No" : "Close";
    for (pass = 0; pass < 2; ++pass) {  // measured first: the pad's and the keyboard's words differ in length
        const float kh = 21.0f * u * z, h = 20.0f * u * z;
        float q = x;
        for (i = 0; i < n; ++i) {
            const float a = HstKeyCapW(f, kh, d[i].a), c = d[i].c ? HstKeyCapW(f, kh, d[i].c) : 0.0f;
            if (pass) {
                HstKeyCap(b, l, f, q + 0.5f * a, cy, kh, d[i].a);
                if (d[i].c) HstKeyCap(b, l, f, q + a + 4.0f * u * z + 0.5f * c, cy, kh, d[i].c);
            }
            q += a + (d[i].c ? c + 4.0f * u * z : 0.0f) + 6.0f * u * z;
            q += pass ? HstText(b, l, f, q, cy - HstTextMid(f, h), h, HSL_LEFT, d[i].t, l->text, 1.0f) : HstTextW(f, d[i].t, h);
            if (i < n - 1) q += 15.0f * u * z;
        }
        w = q - x;
        if (!pass && w > maxW) z = maxW / w;
    }
    return w;
}
static void MfPaint(HstBatch *b, const HstLook *l, const HstFont *f, const MfView *v)
{
    const MfGeo *g = v->g;
    const MfUi *ui = v->ui;
    const MfPage *p = v->p;
    const float u = g->u, x0 = g->win.x, y0 = g->win.y, x1 = x0 + g->win.w, y1 = y0 + g->win.h, cx0 = g->rows.x, cx1 = g->rows.x + g->rows.w, h = 21.0f * u;
    const int nRow = p->n - p->nDial;
    const MfRow *r = MfCanFocus(p, ui->focus) ? p->rows[ui->focus] : NULL;
    const char *why = r ? MfRowWhy(r) : NULL, *s;
    const char *const wait = r && !why && v->wait ? v->wait(r) : NULL;  // v3.97.0 ROWS
    unsigned c = l->text;
    char a1[160], a2[160];
    float x, y, w;
    int i;
    HstPanel(b, l, HSP_WINDOW, x0, y0, x1, y1, 0.0f);
    if (g_mfOne < 0) HstPanel(b, l, HSP_RAIL, x0 + 2.0f * u, y0 + 2.0f * u, x0 + MF_RAIL * u, y1 - 2.0f * u, 0.0f);
    for (i = 0; i < MF_PAGES && g_mfOne < 0; ++i) {
        const float pitch = MfTabPitch(g), cy = g->rail.y + (12.0f + pitch * ((float)i + 0.5f)) * u;  // v3.91 TABS
        const float half = 0.5f * (pitch - 3.0f < 42.0f ? pitch - 3.0f : 42.0f) * u;
        if (i == ui->page) HstPanel(b, l, HSP_ROW, x0 + 7.0f * u, cy - half, x0 + 53.0f * u, cy + half, 1.0f);
        else if (i == ui->rail) HstPanel(b, l, HSP_CHIP, x0 + 7.0f * u, cy - half, x0 + 53.0f * u, cy + half, 0.0f);
        MfRailIcon(b, l, f, i, x0 + 30.0f * u, cy, u, i == ui->page || i == ui->rail ? l->text : l->textDim);
    }
    // ---- the title, with the name of the page under the pointer; at its right how to look past the window, and the cross
    y = g->head.y + 0.5f * g->head.h;
    MfFit(b, l, f, cx0, y - HstTextMid(f, 34.0f * u), 34.0f * u, HSL_LEFT, kMfPage[ui->rail >= 0 ? ui->rail : ui->page], ui->rail >= 0 && ui->rail != ui->page ? l->textDim : l->text, 1.0f, 200.0f * u);
    MfMark(b, l, HSI_CLOSE, g->cross.x + 0.5f * g->cross.w, g->cross.y + 0.5f * g->cross.h, 18.0f * u, HstC(l, ui->cross ? l->text : l->textDim, 1.0f));
    x = g->cross.x - 8.0f * u, w = HstText(b, l, f, x, y - HstTextMid(f, 20.0f * u), 20.0f * u, HSL_RIGHT, "Hide", l->textDim, 1.0f);
    x -= w + 6.0f * u + 0.5f * HstKeyCapW(f, 20.0f * u, v->cap[MFK_HIDE]);
    HstKeyCap(b, l, f, x, y, 20.0f * u, v->cap[MFK_HIDE]);
    if (g->sample.h > 0.0f) {
        const float sx0 = HstRound(cx0 - 8.0f * u), sy0 = HstRound(g->sample.y), sx1 = HstRound(cx1 + 8.0f * u), sy1 = HstRound(g->sample.y + g->sample.h - 8.0f * u);
        HstPanel(b, l, HSP_FIELD, sx0, sy0, sx1, sy1, 0.0f);
        if (v->sample) {
            HstClip(b, sx0, sy0, sx1, sy1);
            v->sample(b, l, sx0 + 4.0f * u, sy0 + 4.0f * u, sx1 - 4.0f * u, sy1 - 4.0f * u);
            HstClipOff(b);
        }
    }
    for (i = 0; i < p->nDial; ++i) MfPaintDial(b, l, f, v, i);
    HstClip(b, x0, g->rows.y - b->px, x1, g->bar.y + g->bar.h + 1.0f);
    for (i = 0; i < g->vis && ui->scroll + i < nRow; ++i) MfPaintRow(b, l, f, v, i, p->nDial + ui->scroll + i);
    HstClipOff(b);
    if (!p->n) MfFit(b, l, f, 0.5f * (cx0 + cx1), g->rows.y + 40.0f * u, 24.0f * u, HSL_CENTRE, "Nothing here yet", l->textDim, 1.0f, cx1 - cx0);
    if (nRow > g->vis) {
        float t0, t1;
        MfThumb(g, nRow, ui->scroll, &t0, &t1);
        HstRRect(b, g->bar.x, g->bar.y, g->bar.x + g->bar.w, g->bar.y + g->bar.h, 0.5f * g->bar.w, HstC(l, l->track, 0.9f), HstC(l, l->track, 0.9f));
        HstRRect(b, g->bar.x, t0, g->bar.x + g->bar.w, t1, 0.5f * g->bar.w, HstC(l, ui->grab == MFH_SCROLL ? l->accentHi : l->accent, 1.0f), HstC(l, l->accent, 1.0f));
    }
    // ---- the bottom: what the row does (or why it is grey, or the question's warning), when it works, the keys
    y = g->foot.y;
    HstRect(b, cx0 - 8.0f * u, HstRound(y), cx1 + 8.0f * u, HstRound(y) + HstRound(b->px), HstC(l, l->line, 0.7f), HstC(l, l->line, 0.7f));
    s = ui->ask < 0 && v->note ? v->note : why ? why : r ? r->help : NULL;
    if (ui->ask >= 0 || (!v->note && why)) c = l->warn;  // (a row that asks has its warning as its help)
    MfSplit(f, s, h, cx1 - cx0, a1, a2, sizeof a1);
    if (a1[0]) MfFit(b, l, f, cx0, y + 4.0f * u, h, HSL_LEFT, a1, c, 1.0f, cx1 - cx0);
    w = 0.0f;
    if (wait && ui->ask < 0 && !v->note) w = MfFit(b, l, f, cx1, y + 26.0f * u, 19.0f * u, HSL_RIGHT, wait, l->accentHi, 1.0f, (a2[0] ? 0.72f : 1.0f) * (cx1 - cx0)) + 10.0f * u;  // v3.97.0 ROWS
    else if (r && !why && ui->ask < 0 && !v->note && r->when < 4)
        w = HstText(b, l, f, cx1, y + 26.0f * u, 19.0f * u, HSL_RIGHT, kMfWhen[r->when], r->when == MF_NOW ? l->textDim : l->accentHi, 1.0f) + 10.0f * u;
    if (a2[0]) MfFit(b, l, f, cx0, y + 25.0f * u, h, HSL_LEFT, a2, c, 1.0f, cx1 - cx0 - w);
    MfPaintCaps(b, l, f, v, cx0, g->foot.y + g->foot.h - 21.0f * u, cx1 - cx0);
    HstOverlay(b, l, x0, y0, x1, y1, v->t);
}
#endif
#endif
#endif
