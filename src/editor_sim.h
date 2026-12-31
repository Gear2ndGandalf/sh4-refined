// v3.111.0 EDITOR E3: the in-game editor's hands and eyes, the pure half (test\editor_test.c; staging\editor\PLAN.md sections 1 and 3)
// No Windows calls, no game address, no globals. One EdeIn a frame goes in, one EdeOut comes out; editor.inc does what it says.
// The game's space: y grows downward, 188 units are about a metre; a yaw of 0 looks along +z, a positive one turns to +x.
#ifndef EDITOR_SIM_H
#define EDITOR_SIM_H
#include <math.h>
#include <string.h>
#include "edlist_sim.h"

typedef unsigned long long EdeKeys;
// ---------------------------------------------------------------- the controls
enum { EDE_K_FWD, EDE_K_BACK, EDE_K_LEFT, EDE_K_RIGHT, EDE_K_UP, EDE_K_DOWN, EDE_K_FAST, EDE_K_CTRL, EDE_K_AU, EDE_K_AD, EDE_K_AL, EDE_K_AR,
       EDE_K_PGUP, EDE_K_PGDN, EDE_K_R, EDE_K_T, EDE_K_TAB, EDE_K_L, EDE_K_Z, EDE_K_Y, EDE_K_ENTER, EDE_K_ESC, EDE_K_F5, EDE_K_LIGHT, EDE_K_HOME, EDE_K_NEW, EDE_K_PAINT, EDE_K_MENU, EDE_K_ML, EDE_K_MR,
       EDE_K_PA, EDE_K_PB, EDE_K_PX, EDE_K_PY, EDE_K_PLB, EDE_K_PRB, EDE_K_PLT, EDE_K_PRT, EDE_K_PSTART, EDE_K_PLS, EDE_K_PRS, EDE_K_PU, EDE_K_PD, EDE_K_PL, EDE_K_PR, EDE_K_N };
#define EDE_B(k) (1ull << (k))
#define EDE_PADKEYS (EDE_B(EDE_K_PR + 1) - EDE_B(EDE_K_PA))
#define EDE_NUDGE (EDE_B(EDE_K_AU) | EDE_B(EDE_K_AD) | EDE_B(EDE_K_AL) | EDE_B(EDE_K_AR) | EDE_B(EDE_K_PGUP) | EDE_B(EDE_K_PGDN) | EDE_B(EDE_K_R) | EDE_B(EDE_K_T))
// what was down when the editor opened (or its window came back) does nothing until it was let go
typedef struct { EdeKeys dead, was; } EdeHeld;
static void EdeKeysDead(EdeHeld *h) { h->dead = ~0ull, h->was = 0; }
static EdeKeys EdeKeysStep(EdeHeld *h, EdeKeys down, EdeKeys *press)
{
    EdeKeys live;
    h->dead &= down;
    live = down & ~h->dead;
    *press = live & ~h->was;
    h->was = live;
    return live;
}

enum { EDE_CLOSED, EDE_LOOK, EDE_CHOSEN, EDE_HELD, EDE_LIST, EDE_PANEL, EDE_ASK, EDE_NAME, EDE_OURS, EDE_STATES };  // NAME: a pack's name is typed; OURS: the editor has a pack of that name already
enum { EDE_ASK_KEEP, EDE_ASK_DROP, EDE_ASK_STAY, EDE_ASK_N };
enum { EDE_NAME_LINE, EDE_NAME_SAVE, EDE_NAME_NOT, EDE_NAME_N };  // v3.114.0 A1: the lines of the two small windows
enum { EDE_OURS_ADD, EDE_OURS_OTHER, EDE_OURS_N };
static int EdeAskRows(int st) { return st == EDE_ASK ? EDE_ASK_N : st == EDE_NAME ? EDE_NAME_N : st == EDE_OURS ? EDE_OURS_N : 0; }  // 0 = no question
// what the host has to do (EdeOut.act)
#define EDE_O_CLOSE  0x0001u
#define EDE_O_DROP   0x0002u   // with CLOSE: the changes of this opening are thrown away
#define EDE_O_PICKED 0x0004u   // another thing is chosen, or none, or its other page: the rows are asked for again
#define EDE_O_GRAB   0x0008u   // the hold begins: keep the place and the turn
#define EDE_O_DRAG   0x0010u   // the thing goes to the floor under the pointer
#define EDE_O_MOVE   0x0020u   // ahead / side / up, seen from the camera
#define EDE_O_TURN   0x0040u   // turn (radians), or snap
#define EDE_O_PUT    0x0080u   // the hold ends: it stays there (a red one goes back)
#define EDE_O_CANCEL 0x0100u   // the hold ends: back to where it was
#define EDE_O_UNDO   0x0200u
#define EDE_O_AGAIN  0x0400u
#define EDE_O_ROW    0x0800u   // the panel's row: dir -1 / 1, 0 = Enter
#define EDE_O_FLYTO  0x1000u   // the camera flies to the chosen thing
#define EDE_O_PLAY   0x2000u
#define EDE_O_DENY   0x4000u   // it cannot be moved
#define EDE_O_LIGHT  0x8000u   // the picture brighter: the next step
#define EDE_O_HOME   0x10000u  // the camera flies back to where it was when the editor opened
#define EDE_O_ADD    0x20000u  // v3.113.0: a line "New ..." of the list was chosen (sort); the host makes it and calls EdeHoldNew, or says why not
#define EDE_O_NOPUT  0x40000u  // the new thing in the hand cannot be put down here: it stays in the hand
#define EDE_O_SPIN   0x80000u  // v3.114.0 A1: the ring is dragged: the turn follows the pointer; snap: whole steps of 15 degrees
#define EDE_O_NAMEOK 0x100000u // save under the name that stands there (the host shuts the window, or it stays open)
#define EDE_O_NAMENO 0x200000u // nothing is saved
#define EDE_O_ADDTO  0x400000u // into the pack that has the name
#define EDE_O_RENAME 0x800000u // another name
#define EDE_O_PAINT  0x1000000u // v3.118.0: "Paint this": the place under the pointer (mid: in the middle of the picture) for SH4 Texture Studio

typedef struct {
    EdeKeys live, press;
    float dt;                  // seconds since the last frame
    float mx, my;              // the pointer in pixels
    float dx, dy;              // the mouse's own counts, already in radians
    int wheel, pad, away;      // pad: the controller is in use; away: another window is in front
    float lx, ly, rx, ry;      // the sticks, -1 .. 1, up = -1
    int hover;                 // the mark under the pointer or the cross, -1 none
    int ring;                  // v3.114.0 A1: the pointer is on the ring of the chosen thing (and on no sign, no window)
    int typed;                 // NAME: 1 Enter, 2 Esc or the typing was stopped
    int row, rowDir;           // the panel's, the list's or the question's line under the pointer, -1 none, -2 = the window but no line; its arrow
} EdeIn;
typedef struct {
    unsigned act;
    int fresh;                 // the next change begins a step of its own
    float ahead, side, up, turn;
    int snap;                  // turn to the next 15 degrees that way
    int row, dir, big;
    int sort;                  // EDE_O_ADD: NTH_ENEMY, NTH_ITEM
    int mid;                   // EDE_O_PAINT
    float flyAhead, flySide, flyUp, yaw, pitch;  // the camera: parts of the speed (1 = full), and radians
    int fast, wheel;
} EdeOut;
typedef struct { float x, y, w; unsigned char on, hidden, dim, changed, move, group, fresh, ring; } EdeMark;  // on: before the camera; w: how far; move: it may be moved
// fresh: a new thing of a pack (a plus in its sign); ring: nothing of it is seen in the room yet: a ring on the floor in its size, and which way it looks
typedef struct {
    const EdeMark *m; int n;
    const short *list; int nList;                // things, or -1 - group for a heading, or EDE_ADD_LINE
    int red;                                     // what is in the hand cannot stay where it is
    EdeKeys rowOk; int nRows, pages;             // the panel's rows: a bit = it can be chosen
} EdeWorld;
typedef struct { int dir; float t, next; } EdeRep;
typedef struct {
    int st, sel, page, focus, item, ask, dirty, dirty0;  // (dirty0: as it was when the hold began: a hold that goes back leaves no change)
    int byPad;                 // HELD: by the controller
    int down; float x0, y0;    // the mouse button went down on the chosen thing here
    int carry, follow;         // HELD: a new thing that was not put down yet: no button holds it; follow: it goes where the pointer is (x0, y0: where that was)
    int ring, back, mrUp;      // v3.114.0 A1: HELD by its ring; the state behind NAME and OURS; the right button let go of the ring: no looking round before it is up
    float keyT;                // how long a small-step key is down
    EdeRep rep;
} EdeSt;

#define EDE_DRAG_PX 6.0f
#define EDE_TAP 10.0f          // one tap of an arrow key
#define EDE_KEY_US 150.0f      // held: units a second
#define EDE_KEY_WAIT 0.30f
#define EDE_PAD_US 350.0f
#define EDE_TURN_S 1.5707964f  // radians a second
#define EDE_SNAP 0.26179939f   // 15 degrees
#define EDE_PI 3.14159265f

static int EdeFinite(float v) { return v == v && v - v == 0.0f; }
static float EdeWrap(float a)
{
    if (!EdeFinite(a)) return 0.0f;
    a = fmodf(a, 2.0f * EDE_PI);
    return a > EDE_PI ? a - 2.0f * EDE_PI : a <= -EDE_PI ? a + 2.0f * EDE_PI : a;
}
static float EdeTurnSnap(float a, int dir)  // the next whole 15 degrees that way
{
    const float k = EdeWrap(a) / EDE_SNAP, n = dir > 0 ? floorf(k + 0.01f) + 1.0f : ceilf(k - 0.01f) - 1.0f;
    return EdeWrap(n * EDE_SNAP);
}
// a held direction: at once, after 0.35 s again and again, faster after 1.5 s; by time, the same at every frame rate
static int EdeRepStep(EdeRep *r, int dir, int press, float dt, int *big)
{
    *big = 0;
    if (!dir) { r->dir = 0; return 0; }
    if (press) { r->dir = dir, r->t = 0.0f, r->next = 0.35f; return dir; }
    if (r->dir != dir) return 0;  // (down since before: it waits for a new press)
    r->t += dt;
    if (r->t + 1e-4f < r->next) return 0;
    *big = r->t >= 1.5f;
    r->next += *big ? 0.04f : 0.09f;
    if (r->next < r->t) r->next = r->t;
    return dir;
}

// ---------------------------------------------------------------- choosing
static float EdeDist2(const EdeMark *m, float x, float y) { return (m->x - x) * (m->x - x) + (m->y - y) * (m->y - y); }
static int EdePick(const EdeMark *m, int n, float x, float y, float r)  // the nearest sign within r; one that is seen goes before one behind a wall
{
    int i, best = -1;
    float bd = 0.0f;
    for (i = 0; i < n; ++i) {
        const float d = EdeDist2(&m[i], x, y);
        if (!m[i].on || !(d <= r * r)) continue;
        if (best < 0 || (m[i].hidden != m[best].hidden ? !m[i].hidden : d < bd)) best = i, bd = d;
    }
    return best;
}
static int EdeNext(const EdeMark *m, int n, float x, float y, int cur)  // Tab: the next one by its distance from the pointer, then from the start
{
    int i, first = -1, next = -1;
    const int has = cur >= 0 && cur < n && m[cur].on;
    const float cd = has ? EdeDist2(&m[cur], x, y) : 0.0f;
#define EDE_LESS(da, a, db, b) ((da) < (db) || ((da) == (db) && (a) < (b)))
    for (i = 0; i < n; ++i) {
        const float d = EdeDist2(&m[i], x, y);
        if (!m[i].on || i == cur) continue;
        if (first < 0 || EDE_LESS(d, i, EdeDist2(&m[first], x, y), first)) first = i;
        if (has && EDE_LESS(cd, cur, d, i) && (next < 0 || EDE_LESS(d, i, EdeDist2(&m[next], x, y), next))) next = i;
    }
#undef EDE_LESS
    return next >= 0 ? next : first >= 0 ? first : cur;
}
// v3.113.0: the two lines on top of the list, "New enemy" and "New pickup"
#define EDE_ADD_LINE(sort) ((short)(-16 - (sort)))
#define EDE_ADD_SORT(v) (-16 - (v))
#define EDE_IS_ADD(v) ((v) <= -16)
#define EDE_CAN_GO(v) ((v) >= 0 || EDE_IS_ADD(v))    // a line that can be chosen: no heading
// the list page: Enemies, Pickups, Doors, Other (with what belongs to the story), each under its heading
enum { EDE_LG_ENEMY, EDE_LG_PICKUP, EDE_LG_DOOR, EDE_LG_OTHER, EDE_LGS };
static int EdeListGroup(int group) { return group == ED_GROUP_ENEMY ? EDE_LG_ENEMY : group == ED_GROUP_PICKUP ? EDE_LG_PICKUP : group == ED_GROUP_DOOR ? EDE_LG_DOOR : EDE_LG_OTHER; }
static int EdeListMake(const EdThing *t, int n, short *out, int max)
{
    int g, i, k = 0, head;
    for (g = 0; g < EDE_LGS; ++g)
        for (i = head = 0; i < n; ++i) {
            if (EdeListGroup(t[i].group) != g) continue;
            if (!head && k < max) out[k++] = (short)(-1 - g), head = 1;
            if (k < max) out[k++] = (short)i;
        }
    return k;
}
static int EdeItemGo(const short *l, int n, int at, int by)  // the next line that is no heading; none: it stays
{
    const int step = by < 0 ? -1 : 1;
    int i = at, left = by < 0 ? -by : by, last = at;
    while (left > 0) {
        i += step;
        if (i < 0 || i >= n) break;
        if (EDE_CAN_GO(l[i])) last = i, --left;
    }
    return last;
}
static int EdeRowGo(EdeKeys ok, int n, int at, int step)  // round and round over the rows that can be chosen
{
    int k, i = at;
    for (k = 0; k < n; ++k) {
        i = (i + step + n) % n;
        if (ok >> i & 1) return i;
    }
    return at;
}

// ---------------------------------------------------------------- the state machine
static void EdeOpenSt(EdeSt *s) { memset(s, 0, sizeof *s), s->st = EDE_LOOK, s->sel = -1; }
static void EdeRest(EdeSt *s) { s->st = s->sel >= 0 ? EDE_CHOSEN : EDE_LOOK, s->down = 0, s->carry = 0, s->ring = 0, s->keyT = 0.0f; }
static void EdeChoose(EdeSt *s, int i, EdeOut *o)
{
    if (i != s->sel) s->page = 0, s->focus = 0;
    s->sel = i, o->act |= EDE_O_PICKED;
    EdeRest(s);
}
static void EdeLetBack(EdeSt *s, EdeOut *o) { o->act |= EDE_O_CANCEL, s->dirty = s->dirty0, EdeRest(s); }
static void EdeAskLeave(EdeSt *s, EdeOut *o)
{
    if (s->st == EDE_HELD) EdeLetBack(s, o);
    EdeRest(s);
    if (s->dirty) s->st = EDE_ASK, s->ask = EDE_ASK_KEEP;
    else o->act |= EDE_O_CLOSE;
}
static void EdePanelIn(EdeSt *s, const EdeWorld *w)
{
    s->st = EDE_PANEL, s->down = 0, s->rep.dir = 0;
    if (s->focus >= w->nRows || !(w->rowOk >> s->focus & 1)) s->focus = EdeRowGo(w->rowOk, w->nRows, w->nRows - 1, 1);
    if (s->focus < 0) s->focus = 0;
}
// a new thing (i) is at once in the hand: keys, stick or the pointer take it along, A / Enter / a click puts it down, B / Esc: it was never there.
// dirty0: whether there was something to ask about before it was made
static void EdeHoldNew(EdeSt *s, int i, float mx, float my, int pad, int dirty0)
{
    s->sel = i, s->page = 0, s->focus = 0, s->st = EDE_HELD, s->ring = 0, s->carry = 1, s->follow = 0, s->byPad = pad, s->down = 0, s->keyT = 0.0f, s->x0 = mx, s->y0 = my, s->dirty0 = dirty0;
}
static int EdeCanMove(const EdeSt *s, const EdeWorld *w) { return s->sel >= 0 && s->sel < w->n && w->m[s->sel].move; }
static void EdeGrab(EdeSt *s, const EdeWorld *w, int pad, EdeOut *o)
{
    if (!EdeCanMove(s, w)) { o->act |= EDE_O_DENY, s->down = 0; return; }
    s->st = EDE_HELD, s->byPad = pad, s->down = 0, s->carry = 0, s->keyT = 0.0f;
    o->act |= EDE_O_GRAB, o->fresh = 1, s->dirty0 = s->dirty;
}
static void EdeRingTake(EdeSt *s, EdeOut *o)      // v3.114.0 A1: by the ring, at once: it turns with the pointer, so there is nothing to begin with a jump
{
    s->st = EDE_HELD, s->byPad = 0, s->down = 0, s->carry = 0, s->ring = 1, s->keyT = 0.0f;
    o->act |= EDE_O_GRAB, o->fresh = 1, s->dirty0 = s->dirty;
}
#define EDE_IS(set, k) (((set) & EDE_B(k)) != 0)
#define EDE_DIR(set, minus, plus) (EDE_IS(set, plus) - EDE_IS(set, minus))
static int EdePaintKey(const EdeIn *in, EdeOut *o)  // v3.118.0. The controller has no pointer; one over the window, or while the mouse looks round, points at nothing
{
    if (!EDE_IS(in->press, EDE_K_PAINT) || EDE_IS(in->live, EDE_K_CTRL)) return 0;
    o->act |= EDE_O_PAINT, o->mid = in->pad || in->row != -1 || EDE_IS(in->live, EDE_K_MR);
    return 1;
}
static void EdeSmall(EdeSt *s, const EdeIn *in, EdeOut *o)  // the arrow keys, Page Up / Down, R / T
{
    const EdeKeys nudge = in->live & EDE_NUDGE;
    const int fast = EDE_IS(in->live, EDE_K_FAST), ctrl = EDE_IS(in->live, EDE_K_CTRL);
    const int turn = EDE_DIR(in->live, EDE_K_R, EDE_K_T), turned = EDE_DIR(in->press, EDE_K_R, EDE_K_T);
    float a = 0.0f;
    if (!nudge) { s->keyT = 0.0f; return; }
    if (turn) {                                   // (one at a time: a move and a turn are two kinds of step)
        if (ctrl) { if (turned) o->act |= EDE_O_TURN, o->snap = turned; }
        else o->act |= EDE_O_TURN, o->turn = (float)turn * EDE_TURN_S * in->dt;
        return;
    }
    if (in->press & EDE_NUDGE) s->keyT = 0.0f, a = EDE_TAP;
    else if ((s->keyT += in->dt) > EDE_KEY_WAIT) a = EDE_KEY_US * in->dt;
    if (a == 0.0f) return;
    if (fast) a *= 3.0f;
    {
        const EdeKeys k = a >= EDE_TAP && (in->press & EDE_NUDGE) ? in->press : in->live;
        o->ahead = (float)EDE_DIR(k, EDE_K_AD, EDE_K_AU) * a, o->side = (float)EDE_DIR(k, EDE_K_AL, EDE_K_AR) * a, o->up = (float)EDE_DIR(k, EDE_K_PGDN, EDE_K_PGUP) * a;
    }
    if (o->ahead != 0.0f || o->side != 0.0f || o->up != 0.0f) o->act |= EDE_O_MOVE;
}
static void EdeFlyIn(const EdeSt *s, const EdeIn *in, EdeOut *o)
{
    const EdeKeys k = in->live;
    const int stick = !(s->st == EDE_HELD && s->byPad);
    float l;
    if (s->st == EDE_LIST || EdeAskRows(s->st) || s->st == EDE_CLOSED) return;
    if (!EDE_IS(k, EDE_K_CTRL))
        o->flyAhead = (float)EDE_DIR(k, EDE_K_BACK, EDE_K_FWD), o->flySide = (float)EDE_DIR(k, EDE_K_LEFT, EDE_K_RIGHT), o->flyUp = (float)EDE_DIR(k, EDE_K_DOWN, EDE_K_UP);
    if (EDE_IS(k, EDE_K_MR) && !s->mrUp) o->yaw = in->dx, o->pitch = in->dy;
    if (stick) {
        o->flyAhead -= in->ly, o->flySide += in->lx, o->flyUp += (float)EDE_DIR(k, EDE_K_PLT, EDE_K_PRT);
        o->yaw += in->rx * 2.2f * in->dt, o->pitch += in->ry * 1.6f * in->dt;
    }
    l = sqrtf(o->flyAhead * o->flyAhead + o->flySide * o->flySide + o->flyUp * o->flyUp);
    if (l > 1.0f) o->flyAhead /= l, o->flySide /= l, o->flyUp /= l;  // (a slanted way is not faster)
    o->fast = EDE_IS(k, EDE_K_FAST) || (stick && EDE_IS(k, EDE_K_PLS));
    o->wheel = in->wheel;
}
static void EdeStep(EdeSt *s, const EdeIn *in, const EdeWorld *w, EdeOut *o)
{
    const EdeKeys p = in->press, k = in->live;
    const int cancel = EDE_IS(p, EDE_K_ESC) || EDE_IS(p, EDE_K_PB), ok = EDE_IS(p, EDE_K_ENTER) || EDE_IS(p, EDE_K_PA);
    const int click = EDE_IS(p, EDE_K_ML) && !EDE_IS(k, EDE_K_MR);
    int big, d;
    memset(o, 0, sizeof *o);
    o->fresh = s->st != EDE_HELD && (!(k & EDE_NUDGE) || ((p & EDE_NUDGE) && !(k & ~p & EDE_NUDGE)));
    if (s->st == EDE_CLOSED) return;
    if (s->sel >= w->n) s->sel = -1, EdeRest(s);
    if (!EDE_IS(k, EDE_K_MR)) s->mrUp = 0;
    if (in->away) {                               // another window: nothing stays in the hand
        if (s->st == EDE_HELD) EdeLetBack(s, o);
        if (s->st == EDE_NAME) o->act |= EDE_O_NAMENO, s->st = s->back;
        s->down = 0, s->rep.dir = 0;
        return;
    }
    if (EDE_IS(p, EDE_K_MENU) && s->st != EDE_ASK) { EdeAskLeave(s, o); return; }
    switch (s->st) {
    case EDE_ASK:
        if (cancel) { EdeRest(s); break; }
        d = EdeRepStep(&s->rep, EDE_DIR(k, EDE_K_AU, EDE_K_AD) + EDE_DIR(k, EDE_K_PU, EDE_K_PD), EDE_DIR(p, EDE_K_AU, EDE_K_AD) + EDE_DIR(p, EDE_K_PU, EDE_K_PD), in->dt, &big);
        s->ask = (s->ask + d + EDE_ASK_N) % EDE_ASK_N;
        if (click && in->row >= 0 && in->row < EDE_ASK_N) s->ask = in->row;
        else if (!ok) break;
        if (s->ask == EDE_ASK_STAY) EdeRest(s);
        else o->act |= EDE_O_CLOSE | (s->ask == EDE_ASK_DROP ? EDE_O_DROP : 0u);
        return;
    case EDE_NAME:                                // v3.114.0 A1: letters, Enter and Esc come as the window's messages (typed)
        if (in->typed == 2 || EDE_IS(p, EDE_K_PB) || (click && in->row == EDE_NAME_NOT)) o->act |= EDE_O_NAMENO, s->st = s->back;
        else if (in->typed == 1 || EDE_IS(p, EDE_K_PA) || (click && in->row == EDE_NAME_SAVE)) o->act |= EDE_O_NAMEOK;
        return;
    case EDE_OURS:
        if (cancel) { o->act |= EDE_O_NAMENO, s->st = s->back; return; }
        if (EDE_DIR(p, EDE_K_AU, EDE_K_AD) + EDE_DIR(p, EDE_K_PU, EDE_K_PD)) s->ask = !s->ask;
        if (click && in->row >= 0 && in->row < EDE_OURS_N) s->ask = in->row;
        else if (!ok) return;
        o->act |= s->ask == EDE_OURS_ADD ? EDE_O_ADDTO : EDE_O_RENAME;
        return;
    case EDE_LIST:
        if (cancel || EDE_IS(p, EDE_K_L) || EDE_IS(p, EDE_K_PY)) { EdeRest(s); break; }
        d = EdeRepStep(&s->rep, EDE_DIR(k, EDE_K_AU, EDE_K_AD) + EDE_DIR(k, EDE_K_PU, EDE_K_PD) + (in->ly > 0.6f) - (in->ly < -0.6f),
                       EDE_DIR(p, EDE_K_AU, EDE_K_AD) + EDE_DIR(p, EDE_K_PU, EDE_K_PD) || (s->rep.dir == 0 && fabsf(in->ly) > 0.6f), in->dt, &big);
        d += 10 * EDE_DIR(p, EDE_K_PGUP, EDE_K_PGDN) - 3 * in->wheel;
        if (d) s->item = EdeItemGo(w->list, w->nList, s->item, d);
        if (EDE_IS(p, EDE_K_NEW)) { s->item = EdeItemGo(w->list, w->nList, -1, 1); break; }
        if (click && in->row >= 0 && in->row < w->nList && EDE_CAN_GO(w->list[in->row])) s->item = in->row;
        else if (!ok) break;
        if (s->item < 0 || s->item >= w->nList || !EDE_CAN_GO(w->list[s->item])) break;
        if (EDE_IS_ADD(w->list[s->item])) { o->act |= EDE_O_ADD, o->sort = EDE_ADD_SORT(w->list[s->item]); return; }
        EdeChoose(s, w->list[s->item], o);
        o->act |= EDE_O_FLYTO;
        return;                                   // (the same press is not used twice)
    case EDE_HELD:
        if (s->ring) {
            if (cancel || EDE_IS(p, EDE_K_MR)) s->mrUp = EDE_IS(k, EDE_K_MR), EdeLetBack(s, o);
            else if (!EDE_IS(k, EDE_K_ML)) o->act |= EDE_O_PUT, EdeRest(s);
            else o->act |= EDE_O_SPIN, o->snap = EDE_IS(k, EDE_K_CTRL);
            break;
        }
        if (EDE_IS(p, EDE_K_ESC) || EDE_IS(p, EDE_K_PB)) { EdeLetBack(s, o); break; }
        if (s->carry) {
            if (in->pad != s->byPad) s->byPad = in->pad, s->follow = 0, s->x0 = in->mx, s->y0 = in->my;  // (the pointer is elsewhere, but nobody moved it)
            if (!in->pad && (in->mx - s->x0) * (in->mx - s->x0) + (in->my - s->y0) * (in->my - s->y0) >= EDE_DRAG_PX * EDE_DRAG_PX) s->follow = 1;
            if (k & EDE_NUDGE) s->follow = 0, s->x0 = in->mx, s->y0 = in->my;
            if (EDE_IS(p, EDE_K_PA) || EDE_IS(p, EDE_K_PX) || EDE_IS(p, EDE_K_ENTER) || click) {
                if (w->red) o->act |= EDE_O_NOPUT;
                else o->act |= EDE_O_PUT, EdeRest(s);
                return;
            }
        }
        if (s->byPad || (s->carry && !s->follow)) {
            const float lift = (float)EDE_DIR(k, EDE_K_PLT, EDE_K_PRT), us = EDE_PAD_US * in->dt * (EDE_IS(k, EDE_K_PLS) || EDE_IS(k, EDE_K_FAST) ? 3.0f : 1.0f);
            if (!s->carry && (EDE_IS(p, EDE_K_PA) || EDE_IS(p, EDE_K_PX) || EDE_IS(p, EDE_K_ENTER))) { o->act |= EDE_O_PUT, EdeRest(s); return; }
            if (in->lx != 0.0f || in->ly != 0.0f || lift != 0.0f) o->act |= EDE_O_MOVE, o->ahead = -in->ly * us, o->side = in->lx * us, o->up = lift * us;
            else if (EDE_DIR(p, EDE_K_PLB, EDE_K_PRB)) o->act |= EDE_O_TURN, o->snap = EDE_DIR(p, EDE_K_PLB, EDE_K_PRB);
            else if (in->rx != 0.0f) o->act |= EDE_O_TURN, o->turn = in->rx * EDE_TURN_S * in->dt;
            else EdeSmall(s, in, o);
        } else {
            if (!s->carry && !EDE_IS(k, EDE_K_ML)) { o->act |= EDE_O_PUT, EdeRest(s); break; }
            EdeSmall(s, in, o);
            if (!(k & EDE_NUDGE)) o->act |= EDE_O_DRAG;
        }
        break;
    case EDE_PANEL:
        if (cancel) { EdeRest(s); return; }
        if (EDE_IS(k, EDE_K_CTRL) && (p & (EDE_B(EDE_K_Z) | EDE_B(EDE_K_Y)))) { o->act |= EDE_IS(p, EDE_K_Z) ? EDE_O_UNDO : EDE_O_AGAIN; return; }
        if (w->pages > 1 && (EDE_IS(p, EDE_K_TAB) || EDE_IS(p, EDE_K_PLB) || EDE_IS(p, EDE_K_PRB))) { s->page = !s->page, s->focus = 0, o->act |= EDE_O_PICKED; return; }
        if (EDE_IS(p, EDE_K_F5)) { o->act |= EDE_O_PLAY; return; }  // v3.114.0: from the panel too (the help names the key)
        if (EdePaintKey(in, o)) return;
        if (EDE_IS(p, EDE_K_PX)) { EdeGrab(s, w, 1, o); return; }
        if (click && in->row != -1) goto row;
        if (click) goto click;
        d = EDE_DIR(p, EDE_K_AU, EDE_K_AD) + EDE_DIR(p, EDE_K_PU, EDE_K_PD);
        if (d) { s->focus = EdeRowGo(w->rowOk, w->nRows, s->focus, d > 0 ? 1 : -1), s->rep.dir = 0; break; }
        d = EdeRepStep(&s->rep, EDE_DIR(k, EDE_K_AL, EDE_K_AR) + EDE_DIR(k, EDE_K_PL, EDE_K_PR), EDE_DIR(p, EDE_K_AL, EDE_K_AR) + EDE_DIR(p, EDE_K_PL, EDE_K_PR), in->dt, &big);
        if (d || ok) o->act |= EDE_O_ROW, o->row = s->focus, o->dir = d > 0 ? 1 : d < 0 ? -1 : 0, o->big = big || EDE_IS(k, EDE_K_FAST);
        break;
    default:                                      // LOOK, CHOSEN
        if (click && in->row != -1) {
row:
            if (in->row >= 0 && in->row < w->nRows && (w->rowOk >> in->row & 1)) {
                EdePanelIn(s, w);
                s->focus = in->row, o->act |= EDE_O_ROW, o->row = in->row, o->dir = in->rowDir, o->big = EDE_IS(k, EDE_K_FAST);
            }
            break;
        }
        if (click) {
click:
            if (in->ring && in->hover < 0 && s->sel >= 0) { EdeRingTake(s, o); break; }
            if (in->hover >= 0) {
                if (in->hover != s->sel || s->st == EDE_PANEL) EdeChoose(s, in->hover, o);
                s->down = 1, s->x0 = in->mx, s->y0 = in->my;
            } else if (s->sel >= 0) EdeChoose(s, -1, o);
            break;
        }
        if (!EDE_IS(k, EDE_K_ML)) s->down = 0;
        if (s->down && s->sel >= 0 && (in->mx - s->x0) * (in->mx - s->x0) + (in->my - s->y0) * (in->my - s->y0) >= EDE_DRAG_PX * EDE_DRAG_PX) { EdeGrab(s, w, 0, o); break; }
        if (cancel) {                             // Esc first lets go of the thing
            if (s->sel >= 0) EdeChoose(s, -1, o);
            else EdeAskLeave(s, o);
            return;
        }
        if (EDE_IS(k, EDE_K_CTRL) && (EDE_IS(p, EDE_K_Z) || EDE_IS(p, EDE_K_Y))) { o->act |= EDE_IS(p, EDE_K_Z) ? EDE_O_UNDO : EDE_O_AGAIN; return; }
        if (s->sel < 0 && EDE_DIR(p, EDE_K_PL, EDE_K_PR)) { o->act |= EDE_IS(p, EDE_K_PL) ? EDE_O_UNDO : EDE_O_AGAIN; return; }
        if (EDE_IS(p, EDE_K_F5) || EDE_IS(p, EDE_K_PSTART)) { o->act |= EDE_O_PLAY; return; }
        if (EDE_IS(p, EDE_K_LIGHT) || (s->sel < 0 && EDE_IS(p, EDE_K_PX))) { o->act |= EDE_O_LIGHT; return; }
        if (EDE_IS(p, EDE_K_HOME) || EDE_IS(p, EDE_K_PRS)) { o->act |= EDE_O_HOME; return; }
        if (EdePaintKey(in, o)) return;
        if (EDE_IS(p, EDE_K_L) || EDE_IS(p, EDE_K_PY)) {
            s->st = EDE_LIST, s->down = 0, s->rep.dir = 0;
            for (d = 0; d < w->nList && (s->sel >= 0 ? w->list[d] != s->sel : w->list[d] < 0); ++d) {}  // on the chosen one, else the first thing
            s->item = d < w->nList ? d : EdeItemGo(w->list, w->nList, -1, 1);
            return;
        }
        if (EDE_IS(p, EDE_K_NEW)) {               // the same list, on its first line: "New enemy"
            s->st = EDE_LIST, s->down = 0, s->rep.dir = 0, s->item = EdeItemGo(w->list, w->nList, -1, 1);
            return;
        }
        if (EDE_IS(p, EDE_K_TAB)) { d = EdeNext(w->m, w->n, in->mx, in->my, s->sel); if (d >= 0 && d != s->sel) EdeChoose(s, d, o); break; }
        if (EDE_IS(p, EDE_K_PA)) { if (in->hover >= 0) EdeChoose(s, in->hover, o); break; }
        if (EDE_IS(p, EDE_K_PX) && s->sel >= 0) { EdeGrab(s, w, 1, o); return; }
        if (EDE_IS(p, EDE_K_ENTER) || (p & (EDE_B(EDE_K_PU) | EDE_B(EDE_K_PD) | EDE_B(EDE_K_PL) | EDE_B(EDE_K_PR)))) { EdePanelIn(s, w); break; }
        if (s->sel >= 0) {
            EdeSmall(s, in, o);
            if ((o->act & (EDE_O_MOVE | EDE_O_TURN)) && !EdeCanMove(s, w) && (o->act & EDE_O_MOVE)) o->act &= ~EDE_O_MOVE, o->act |= in->press & EDE_NUDGE ? EDE_O_DENY : 0u;
        }
        break;
    }
    EdeFlyIn(s, in, o);
}

// ---------------------------------------------------------------- the free camera
#define EDE_SPEED_DEF 900.0f
#define EDE_SPEED_MIN 100.0f
#define EDE_SPEED_MAX 8000.0f
#define EDE_FAST 3.0f
#define EDE_PITCH_MAX 1.5f
#define EDE_FLY_S 0.35f        // the way to a thing chosen in the list
#define EDE_BOX_OUT 3000.0f    // so far out of the room's box, not farther
typedef struct {
    float pos[3], yaw, pitch, speed;
    int moved;                 // 0 = still exactly the game's own view
    int fly; float t, from[5], to[5];
    int box; float lo[3], hi[3];
} EdeCam;
// v3.114.0 B1: 1 = the picture is not the player's own view now. Room 302 (stage 1) has the first person: there the rig does not run (its
// words are old), and what has the view instead is asked of the game (held302: window, peephole, hole in the wall, a turn to a thing)
static int EdeViewTaken(int stage, int script, int hooked, const void *last, const void *rig, int held302)
{
    return stage == 1 ? held302 : script || (hooked && last && last != rig);
}
static void EdeCamFrom(EdeCam *c, const float *m)  // m: rows right, down, forward, the eye (0x4F7080)
{
    float p = m[9];
    int i;
    p = p > 1.0f ? 1.0f : p < -1.0f ? -1.0f : p;
    memset(c, 0, sizeof *c);
    c->yaw = atan2f(m[8], m[10]), c->pitch = asinf(p), c->speed = EDE_SPEED_DEF;
    for (i = 0; i < 3; ++i) c->pos[i] = m[12 + i];
}
static void EdeCamMat(const EdeCam *c, float *m)  // the words w of m stay
{
    const float sy = sinf(c->yaw), cy = cosf(c->yaw), sp = sinf(c->pitch), cp = cosf(c->pitch);
    m[0] = cy, m[1] = 0.0f, m[2] = -sy;
    m[4] = -sp * sy, m[5] = cp, m[6] = -sp * cy;
    m[8] = sy * cp, m[9] = sp, m[10] = cy * cp;
    m[12] = c->pos[0], m[13] = c->pos[1], m[14] = c->pos[2];
}
static void EdeCamHome(EdeCam *c, const float *m)  // back to the view it began with, by the same short flight
{
    EdeCam h;
    int i;
    EdeCamFrom(&h, m);
    for (i = 0; i < 3; ++i) c->from[i] = c->pos[i], c->to[i] = h.pos[i];
    c->from[3] = c->yaw, c->to[3] = h.yaw, c->from[4] = c->pitch, c->to[4] = h.pitch;
    c->fly = 1, c->t = 0.0f;
}
static void EdeCamStep(EdeCam *c, const EdeOut *o, float dt)
{
    const float sy = sinf(c->yaw), cy = cosf(c->yaw), sp = sinf(c->pitch), cp = cosf(c->pitch);
    const float v = c->speed * (o->fast ? EDE_FAST : 1.0f) * dt;
    float d[3];
    int i, w;
    if (!(dt > 0.0f)) return;
    for (w = o->wheel; w > 0; --w) c->speed *= 1.25f;
    for (; w < 0; ++w) c->speed /= 1.25f;
    c->speed = c->speed < EDE_SPEED_MIN ? EDE_SPEED_MIN : c->speed > EDE_SPEED_MAX ? EDE_SPEED_MAX : c->speed;
    d[0] = (sy * cp * o->flyAhead + cy * o->flySide) * v;
    d[1] = (sp * o->flyAhead - o->flyUp) * v;
    d[2] = (cy * cp * o->flyAhead - sy * o->flySide) * v;
    if (d[0] != 0.0f || d[1] != 0.0f || d[2] != 0.0f || o->yaw != 0.0f || o->pitch != 0.0f) {
        c->moved = 1, c->fly = 0;                 // (the player takes over from a flight)
        c->yaw = EdeWrap(c->yaw + o->yaw);
        c->pitch += EdeFinite(o->pitch) ? o->pitch : 0.0f;
        c->pitch = c->pitch > EDE_PITCH_MAX ? EDE_PITCH_MAX : c->pitch < -EDE_PITCH_MAX ? -EDE_PITCH_MAX : c->pitch;
        for (i = 0; i < 3; ++i) {
            float p = c->pos[i] + d[i];
            if (!EdeFinite(p)) continue;
            if (c->box) {                         // never lost in the dark; a camera that already stood farther out may come back
                const float lo = c->lo[i] - EDE_BOX_OUT, hi = c->hi[i] + EDE_BOX_OUT;
                if (p < lo && p < c->pos[i]) p = c->pos[i] < lo ? c->pos[i] : lo;
                if (p > hi && p > c->pos[i]) p = c->pos[i] > hi ? c->pos[i] : hi;
            }
            c->pos[i] = p;
        }
    }
    if (c->fly) {
        float k;
        c->t += dt / EDE_FLY_S, c->moved = 1;
        if (c->t >= 1.0f) c->t = 1.0f, c->fly = 0;
        k = c->t * c->t * (3.0f - 2.0f * c->t);
        for (i = 0; i < 3; ++i) c->pos[i] = c->from[i] + (c->to[i] - c->from[i]) * k;
        c->yaw = EdeWrap(c->from[3] + EdeWrap(c->to[3] - c->from[3]) * k), c->pitch = c->from[4] + (c->to[4] - c->from[4]) * k;
    }
}
// To a thing: 420 away and 170 above it, looking at its middle, from the side the camera is on; a wall between: another side
static void EdeCamTo(EdeCam *c, const float *p, int (*blocked)(void *ctx, const float *a, const float *b), void *ctx)
{
    static const float kTurn[8] = { 0.0f, 0.7853982f, -0.7853982f, 1.5707963f, -1.5707963f, 2.3561945f, -2.3561945f, 3.1415927f };
    const float mid[3] = { p[0], p[1] - 80.0f, p[2] }, dx = p[0] - c->pos[0], dz = p[2] - c->pos[2];
    const float yaw = dx * dx + dz * dz > 100.0f ? atan2f(dx, dz) : c->yaw;
    float e[3], first[3], y = yaw;
    int k, i;
    for (i = 0; i < 3; ++i) first[i] = 0.0f;
    for (k = 0; k < 8; ++k) {
        y = yaw + kTurn[k];
        e[0] = p[0] - sinf(y) * 420.0f, e[1] = p[1] - 250.0f, e[2] = p[2] - cosf(y) * 420.0f;
        if (!k) memcpy(first, e, sizeof e);
        if (!blocked || !blocked(ctx, mid, e)) break;
    }
    if (k == 8) memcpy(e, first, sizeof e), y = yaw;
    for (i = 0; i < 3; ++i) c->from[i] = c->pos[i], c->to[i] = e[i];
    c->from[3] = c->yaw, c->to[3] = EdeWrap(y);
    c->from[4] = c->pitch, c->to[4] = atan2f(170.0f, 420.0f);
    c->fly = 1, c->t = 0.0f;
}
// ---- the ray under the pointer. How the picture is drawn is measured, not assumed (every field of view and shape of the picture is right by itself):
// where the points eye + forward, + right, + down fall on the screen
typedef struct { int ok; float cx, cy, kx, ky, m[16]; } EdeLens;  // kx, ky: pixels for one unit sideways at one unit ahead
static void EdeLensOf(EdeLens *l, const float *m, const float c[2], const float r[2], const float d[2], float ratio)  // r, d were `ratio` sideways for one ahead
{
    memcpy(l->m, m, sizeof l->m);
    l->cx = c[0], l->cy = c[1], l->kx = (r[0] - c[0]) / ratio, l->ky = (d[1] - c[1]) / ratio;
    l->ok = EdeFinite(l->cx) && EdeFinite(l->cy) && EdeFinite(l->kx) && EdeFinite(l->ky) && fabsf(l->kx) > 1.0f && fabsf(l->ky) > 1.0f;
}
static int EdeRay(const EdeLens *l, float x, float y, float *dir)
{
    const float a = (x - l->cx) / (l->ok ? l->kx : 1.0f), b = (y - l->cy) / (l->ok ? l->ky : 1.0f);
    float n = 0.0f;
    int i;
    if (!l->ok) return 0;
    for (i = 0; i < 3; ++i) dir[i] = l->m[8 + i] + a * l->m[i] + b * l->m[4 + i], n += dir[i] * dir[i];
    n = sqrtf(n);
    if (!(n > 1e-6f) || !EdeFinite(n)) return 0;
    for (i = 0; i < 3; ++i) dir[i] /= n;
    return 1;
}
// a step seen from the camera (the arrow keys, the left stick), along the floor
static void EdeAlong(float yaw, const EdeOut *o, float *p)
{
    p[0] += sinf(yaw) * o->ahead + cosf(yaw) * o->side;
    p[2] += cosf(yaw) * o->ahead - sinf(yaw) * o->side;
    p[1] -= o->up;
}
// "is it behind a wall": at most `quota` signs a frame, each in its turn; returns how many are in out[]
#define EDE_RAYS 8
static int EdeRayTurn(const EdeMark *m, int n, int *at, int quota, int *out)
{
    int k, got = 0;
    if (n <= 0) return 0;
    if (*at >= n || *at < 0) *at = 0;
    for (k = 0; k < n && got < quota; ++k) {
        if (m[*at].on) out[got++] = *at;
        *at = (*at + 1) % n;
    }
    return got;
}

// ---------------------------------------------------------------- v3.113.0: new things
// a new thing's turn is kept in whole degrees: what a frame turns less than one is not lost, it waits in *rest (radians)
static float EdeTurnWhole(float a, float *rest)
{
    const float deg = EDE_PI / 180.0f, n = floorf(a / deg + 0.5f) * deg;
    *rest = a - n;
    return EdeWrap(n);
}
// the ring on the floor: how wide a thing of its kind stands there (the game's units: 188 a metre)
static float EdeKindSize(const EdThing *t)
{
    if (t->kind != ED_K_ENEMY) return 26.0f;
    switch (t->type) {
    case 2: return 60.0f;                         // Whitestool
    case 3: return 34.0f;                         // Hummer
    case 5: return 55.0f;                         // Wall Man (v3.115.0 X3: and the Wheelchair, the Tremer)
    case 6: return 75.0f;                         // Wheelchair
    case 7: return 66.0f;                         // Gum Head, Thief Gum Head
    case 8: return t->variant ? 60.0f : 84.0f;    // Bottom, Twin Victim
    case 9: return 50.0f;                         // Tremer
    case 11: case 12: case 13: case 15: return 50.0f;  // v3.120.0 GHOST: the victims; v3.121.0 NAMED: and Richard (his body is as wide: 60)
    case 14: return 90.0f;                        // v3.122.0 ANYGHOST: Andrew (the broadest: 140)
    default: return 78.0f;                        // the dogs
    }
}
static void EdeRingAt(const float *p, float r, float a, float *q) { q[0] = p[0] + sinf(a) * r, q[1] = p[1] - 3.0f, q[2] = p[2] + cosf(a) * r; }  // a: as a turn, 0 = along +z
#define EDE_RING 20            // pieces of a ring
#define EDE_NOSE 1.6f          // how far the line of its direction goes, in rings
// ---- v3.114.0 A1: turning by the ring. s[0 .. EDE_RING + 4): the ring on the screen, then the foot, the end of the direction's line, the two sides of its tip
#define EDE_RING_PT (EDE_RING + 4)
#define EDE_RING_BAND 8.0f     // how far beside its line the pointer still has it, at 1080p: 16 pixels in all
#define EDE_RING_LEAST 48.0f   // the chosen thing's ring is never smaller than this on the screen: it stays clear of the thing's own sign
#define EDE_FLAT 0.10f         // the eye less than this above (or under) the floor of the ring, for one away: the ring is a line
static float EdeRingSize(float r, float w, float kx, float u)  // w: how far away, kx: EdeLens
{
    const float least = EDE_RING_LEAST * u * w / (fabsf(kx) > 1.0f ? fabsf(kx) : 1.0f);
    return EdeFinite(least) && least > r ? least : r;
}
static float EdeSegDist2(const float *a, const float *b, float x, float y)
{
    const float dx = b[0] - a[0], dy = b[1] - a[1], l = dx * dx + dy * dy;
    float t = l > 0.0f ? ((x - a[0]) * dx + (y - a[1]) * dy) / l : 0.0f;
    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    return (a[0] + t * dx - x) * (a[0] + t * dx - x) + (a[1] + t * dy - y) * (a[1] + t * dy - y);
}
static int EdeRingHit(float (*s)[2], const int *ok, float x, float y, float r)  // on the ring's line, or on the tip that looks out of it
{
    int k;
    for (k = 0; k < EDE_RING; ++k)
        if (ok[k] && ok[(k + 1) % EDE_RING] && EdeSegDist2(s[k], s[(k + 1) % EDE_RING], x, y) <= r * r) return 1;
    if (ok[EDE_RING] && ok[EDE_RING + 1]) {
        float a[2];
        for (k = 0; k < 2; ++k) a[k] = s[EDE_RING][k] + (s[EDE_RING + 1][k] - s[EDE_RING][k]) / EDE_NOSE;
        if (EdeSegDist2(a, s[EDE_RING + 1], x, y) <= r * r) return 1;
    }
    return 0;
}
typedef struct { int on; float last, x, sum; } EdeSpin;  // on: 1 = last is the pointer's angle on the floor, 2 = by the way sideways; sum: turned since the ring was taken
// Each frame adds what the pointer went round the foot since the last one, so nothing jumps: not when the ring is taken beside its tip, not when the way
// of measuring changes. Flat view, foot behind the camera, pointer over the horizon: sideways, as the near side of the ring goes. r: the ring, px: on the screen
static float EdeSpinStep(EdeSpin *s, const EdeLens *l, const float *foot, float r, float px, float x, float y)
{
    const float *const eye = &l->m[12];
    const float dx = foot[0] - eye[0], dy = foot[1] - eye[1], dz = foot[2] - eye[2];
    float d[3], a = 0.0f;
    int on = 2;
    if (dx * l->m[8] + dy * l->m[9] + dz * l->m[10] > 0.0f && fabsf(dy) > EDE_FLAT * sqrtf(dx * dx + dz * dz) && EdeRay(l, x, y, d) && d[1] * dy > 0.0f && fabsf(d[1]) > 0.02f) {
        const float k = dy / d[1], qx = eye[0] + d[0] * k - foot[0], qz = eye[2] + d[2] * k - foot[2];
        on = qx * qx + qz * qz < 0.04f * r * r ? 0 : 1;  // (over the foot itself: no angle; it goes on from where the pointer comes out)
        a = atan2f(qx, qz);
    }
    if (on == 1 && s->on == 1) s->sum += EdeWrap(a - s->last);
    if (on == 2 && s->on == 2) s->sum -= (x - s->x) / (px > 20.0f ? px : 20.0f);
    s->on = on, s->last = a, s->x = x;
    return s->sum;
}
static float EdeTurnStep(float a) { return EdeWrap(floorf(EdeWrap(a) / EDE_SNAP + 0.5f) * EDE_SNAP); }  // the nearest whole 15 degrees
// ---- the letters of a pack's name (Latin-1, as the menu's font has them): what edsave_sim.h EdsSafeName leaves as it is. 32 of them are never over its 64 bytes
static int EdeNameTakes(const char *name, size_t n, unsigned c)
{
    if (n >= 32 || c < 0x20 || c > 0xFF || (c >= 0x7F && c < 0xC0) || c == 0xD7 || c == 0xF7) return 0;
    if (c < 0x7F && strchr("<>:\"/\\|?*=[]", (int)c)) return 0;
    if (!n && strchr(" .-_;#'", (int)c)) return 0;
    return !(c == ' ' && name[n - 1] == ' ');
}
static void EdeNameUtf8(const char *in, char *out, size_t cap)  // Latin-1 to UTF-8
{
    size_t n = 0;
    for (; *in && n + 2 < cap; ++in) {
        const unsigned char c = (unsigned char)*in;
        if (c < 0x80) out[n++] = (char)c;
        else out[n++] = (char)(0xC0 | c >> 6), out[n++] = (char)(0x80 | (c & 0x3F));
    }
    out[n] = 0;
}
static void EdeNameShown(const char *in, char *out, size_t cap)  // UTF-8 to what the font can show ("?" for the rest)
{
    size_t n = 0;
    while (*in && n + 1 < cap) {
        const unsigned char c = (unsigned char)*in++;
        if (c < 0x80) { out[n++] = (char)c; continue; }
        out[n++] = (c == 0xC2 || c == 0xC3) && ((unsigned char)*in & 0xC0) == 0x80 ? (char)((c & 3) << 6 | (*in & 0x3F)) : '?';
        while (((unsigned char)*in & 0xC0) == 0x80) ++in;
    }
    out[n] = 0;
}
// a warning only, it may stay: nearer than 400 to a door, more than 4 new enemies at once. t[0 .. n): the room's things, i: a new enemy that stands at p
enum { EDE_W_NONE, EDE_W_DOOR, EDE_W_MANY };
#define EDE_NEAR_DOOR 400.0f
#define EDE_MANY 4
static int EdeNewWarn(const EdThing *t, int n, int i, const float *p)
{
    int k, there = 0;
    if (!(t[i].flags & ED_F_NEW) || t[i].kind != ED_K_ENEMY) return EDE_W_NONE;
    for (k = 0; k < n; ++k) {
        const float dx = t[k].place[0] - p[0], dy = t[k].place[1] - p[1], dz = t[k].place[2] - p[2];
        if (t[k].kind == ED_K_DOOR && (t[k].flags & ED_F_PLACED) && dx * dx + dz * dz < EDE_NEAR_DOOR * EDE_NEAR_DOOR && fabsf(dy) < EDE_NEAR_DOOR) return EDE_W_DOOR;
        there += (t[k].flags & (ED_F_NEW | ED_F_NOTNOW)) == ED_F_NEW && t[k].kind == ED_K_ENEMY;
    }
    return there > EDE_MANY ? EDE_W_MANY : EDE_W_NONE;
}

// ---------------------------------------------------------------- the living body as a picture (sg_bone.c: the model starts with its root bone)
typedef struct {
    float rot[4], pos[4], scale[4], wrot[4], wpos[4];
    unsigned parent, child, next;                 // the game's pointers: never followed here
    unsigned short count, flags;
    float blend;
    int unk[3];
} EdeBone;
typedef char EdeBoneFit[sizeof(EdeBone) == 0x70 ? 1 : -1];
#define EDE_BF_ROT 0x0002      // the bone's own turn counts
#define EDE_BF_POS 0x0004
#define EDE_BF_WROT 0x0008     // the turn in the world stands ("world mark")
#define EDE_BF_WPOS 0x0010
static void EdeQMul(const float *a, const float *b, float *o)
{
    const float r[4] = { a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0],
                         a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2] };
    memcpy(o, r, sizeof r);
}
static void EdeQTurn(const float *q, const float *v, float *o)
{
    const float t[3] = { 2.0f * (q[1] * v[2] - q[2] * v[1]), 2.0f * (q[2] * v[0] - q[0] * v[2]), 2.0f * (q[0] * v[1] - q[1] * v[0]) };
    const float r[3] = { v[0] + q[3] * t[0] + q[1] * t[2] - q[2] * t[1], v[1] + q[3] * t[1] + q[2] * t[0] - q[0] * t[2], v[2] + q[3] * t[2] + q[0] * t[1] - q[1] * t[0] };
    memcpy(o, r, sizeof r);
}
// was[0] = the root, was[1 .. n] = the bones, as the game left them; written to root and bones for the new place. turn NULL = its own turn stays.
// Always from the kept ones, so nothing adds up. A bone whose place in the world was set directly is carried along.
static void EdeBodyPose(const EdeBone *was, int n, EdeBone *root, EdeBone *bones, const float *place, const float *turn)
{
    float dq[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    int i, k;
    *root = was[0];
    memcpy(bones, was + 1, (size_t)n * sizeof *bones);
    if (turn) {
        const float q[4] = { 0.0f, sinf(0.5f * *turn), 0.0f, cosf(0.5f * *turn) }, back[4] = { -was[0].rot[0], -was[0].rot[1], -was[0].rot[2], was[0].rot[3] };
        EdeQMul(q, back, dq);
        memcpy(root->rot, q, sizeof q);
    }
    for (k = 0; k < 3; ++k) root->pos[k] = place[k];
    root->flags = (unsigned short)((root->flags | EDE_BF_POS | EDE_BF_ROT) & ~(EDE_BF_WPOS | EDE_BF_WROT));
    for (i = 0; i < n; ++i) {
        EdeBone *const b = &bones[i];
        if (b->flags & EDE_BF_POS) b->flags &= (unsigned short)~EDE_BF_WPOS;
        else {
            float d[3], r[3];
            for (k = 0; k < 3; ++k) d[k] = b->wpos[k] - was[0].pos[k];
            EdeQTurn(dq, d, r);
            for (k = 0; k < 3; ++k) b->wpos[k] = place[k] + r[k];
        }
        if (b->flags & EDE_BF_ROT) b->flags &= (unsigned short)~EDE_BF_WROT;
        else EdeQMul(dq, b->wrot, b->wrot);
    }
}
#endif
