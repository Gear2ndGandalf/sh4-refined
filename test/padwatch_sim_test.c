// v3.61 CT361: native test of src\padwatch_sim.h (test\build_padwatch_test.cmd): the [Input] PadHotPlug texts, the Raw
// Input pad signature, the pad decision (the pad in use keeps control; a new pad when the game has none or reads GOG's
// "Virtual Gamepad" stand-in; another one when it is gone; a dead listed pad opened again; wait when nothing is there),
// the tries after a change, and a model of the user's sessions of 2026-11-28 (16:38: no pad at the start, the Xbox pad
// at 17:12; unplug and plug back; two pads).
#include <stdio.h>
#include <string.h>
#include "../src/padwatch_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void TestParse(void)
{
    static const struct { const char *s; int v, known; } k[] = {
        { "", 1, 1 }, { "1", 1, 1 }, { "On", 1, 1 }, { " on ", 1, 1 }, { "1\r\n", 1, 1 }, { "0", 0, 1 }, { "OFF", 0, 1 },
        { "\t0 ", 0, 1 }, { "2", 1, 0 }, { "yes", 1, 0 }, { "0 1", 1, 0 }, { "a very long text", 1, 0 }, { "offf", 1, 0 } };
    int i, known;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) {
        const int v = PwParse(k[i].s, &known);
        CHECK(v == k[i].v && known == k[i].known, "PwParse(\"%s\") = %d known %d", k[i].s, v, known);
    }
    CHECK(PwParse(NULL, &known) == 1 && known, "NULL: on");
    CHECK(PwParse("0", NULL) == 0, "no known pointer");
}
static void TestSig(void)
{
    const unsigned long a = PwSigMix(PwSigMix(PwSigStart(), 0x1234), 1), b = PwSigMix(PwSigMix(PwSigStart(), 0x1238), 1);
    const unsigned long none = PwSigMix(PwSigStart(), 0);
    CHECK(a != b && a != none && b != none, "another handle or no pad: another signature");
    CHECK(a == PwSigMix(PwSigMix(PwSigStart(), 0x1234), 1), "the same list: the same signature");
    CHECK(PwIsPadUsage(1, 5) && PwIsPadUsage(1, 4) && !PwIsPadUsage(1, 2) && !PwIsPadUsage(1, 6) && !PwIsPadUsage(12, 1),
          "game pads and joysticks only (no mouse, keyboard or consumer controls)");
}
static PwCand C(int kind, int same) { PwCand c; c.kind = kind, c.same = same; return c; }
static PwCur U(int kind, int reads) { PwCur c; c.kind = kind, c.reads = reads; return c; }
static void TestDecide(void)
{
    PwCand c[PW_MAX_CAND + 2];
    PwAct a;
    int i;
    // no pad at all
    a = PwDecide(c, 0, U(PWK_NONE, 1));
    CHECK(a.act == PWA_WAIT && a.why == PWW_NONE, "no pad, none listed: wait");
    c[0] = C(PWK_VIRTUAL, 0);
    a = PwDecide(c, 1, U(PWK_NONE, 1));
    CHECK(a.act == PWA_SWITCH && a.idx == 0, "no pad, only the stand-in listed: open it (GOG's hot-plug pad)");
    c[0] = C(PWK_VIRTUAL, 0), c[1] = C(PWK_REAL, 0);
    a = PwDecide(c, 2, U(PWK_NONE, 1));
    CHECK(a.act == PWA_SWITCH && a.idx == 1 && a.why == PWW_FIRST, "no pad: a real pad before the stand-in");
    // the game reads the stand-in (the 16:38 start)
    c[0] = C(PWK_VIRTUAL, 1);
    a = PwDecide(c, 1, U(PWK_VIRTUAL, 1));
    CHECK(a.act == PWA_KEEP, "the stand-in, no real pad: kept");
    c[0] = C(PWK_REAL, 0);
    a = PwDecide(c, 1, U(PWK_VIRTUAL, 1));
    CHECK(a.act == PWA_SWITCH && a.idx == 0 && a.why == PWW_FROM_VIRTUAL, "the Xbox pad listed: opened (as after a restart)");
    // a real pad in use
    c[0] = C(PWK_REAL, 1), c[1] = C(PWK_REAL, 0);
    a = PwDecide(c, 2, U(PWK_REAL, 1));
    CHECK(a.act == PWA_KEEP, "two pads: the one in use keeps control");
    a = PwDecide(c, 2, U(PWK_REAL, -1));
    CHECK(a.act == PWA_KEEP, "not judged (the game behind other windows): kept");
    a = PwDecide(c, 2, U(PWK_REAL, 0));
    CHECK(a.act == PWA_REOPEN && a.idx == 0 && a.why == PWW_DEAD, "listed but not reading in front: opened again");
    c[0] = C(PWK_REAL, 0);
    a = PwDecide(c, 1, U(PWK_REAL, 1));
    CHECK(a.act == PWA_SWITCH && a.idx == 0 && a.why == PWW_GONE_OTHER, "the pad in use gone, another there: that one");
    c[0] = C(PWK_VIRTUAL, 0);
    a = PwDecide(c, 1, U(PWK_REAL, 1));
    CHECK(a.act == PWA_WAIT && a.why == PWW_GONE_WAIT, "gone, only the stand-in: wait for it (never back to the stand-in)");
    a = PwDecide(c, 0, U(PWK_REAL, 1));
    CHECK(a.act == PWA_WAIT && a.why == PWW_GONE_WAIT, "gone, nothing listed: wait");
    // more than PW_MAX_CAND listed: the rest are not read
    for (i = 0; i < PW_MAX_CAND + 2; ++i) c[i] = C(PWK_VIRTUAL, 0);
    c[PW_MAX_CAND + 1] = C(PWK_REAL, 0);
    a = PwDecide(c, PW_MAX_CAND + 2, U(PWK_VIRTUAL, 1));
    CHECK(a.act == PWA_KEEP, "a pad past the list's size is not read");
}
static void TestSched(void)
{
    PwSched s;
    unsigned long t;
    int n = 0, tries[PW_TRIES + 2], k = 0;
    PwSchedInit(&s);
    CHECK(!PwSchedDue(&s, 1000), "nothing armed: no read");
    PwSchedArm(&s, 1000);
    for (t = 1000; t < 10000; t += 6) if (PwSchedDue(&s, t)) { if (k < PW_TRIES + 2) tries[k++] = (int)(t - 1000); ++n; }
    CHECK(n == PW_TRIES, "%d reads after a change", n);
    CHECK(k == 3 && tries[0] >= 300 && tries[0] < 306 && tries[1] >= 1200 && tries[1] < 1206 && tries[2] >= 3500 && tries[2] < 3506,
          "at 0.3, 1.2 and 3.5 s (%d %d %d)", tries[0], tries[1], tries[2]);
    PwSchedArm(&s, 0xFFFFFF00ul);  // GetTickCount wraps
    CHECK(!PwSchedDue(&s, 0xFFFFFF00ul + 100) && PwSchedDue(&s, 0x0000002Cul), "the tick count wraps: still 0.3 s");
    PwSchedArm(&s, 0);
    CHECK(PwSchedDue(&s, 5000) && !PwSchedDue(&s, 5001), "a long frame: one read, not three");
    PwSchedArm(&s, 0);
    CHECK(PwSchedDue(&s, 300), "the first try");
    PwSchedEnd(&s);
    CHECK(!PwSchedDue(&s, 1200) && !PwSchedDue(&s, 4000), "a pad opened: no more tries");
    CHECK(PwPollDue(0, 499, 0) == 0 && PwPollDue(0, 500, 0) == 1 && PwPollDue(0, 10, 1) == 1, "the 0.5 s poll, the hint at once");
}
// A model of a session: the Raw Input poll, DirectInput's list (late by `lag` ms after a change), the decision, the pad the
// game reads. Kinds of the listed devices as GOG's EnumDevices gives them: a real pad lists the real ones only, none lists
// the stand-in. Returns the ms from the change to the game reading the new pad (-1 never).
typedef struct { int game;  /* 0 none, 1 stand-in, 2 pad A, 3 pad B */ int open; } Model;
static int ListOf(int a, int b, PwCand *c, int game)
{
    int n = 0;
    if (a) c[n++] = C(PWK_REAL, game == 2);
    if (b) c[n++] = C(PWK_REAL, game == 3);
    if (!n) c[n++] = C(PWK_VIRTUAL, game == 1);  // goginput.ini hotplug = TRUE
    return n;
}
static int Run(Model *m, int a0, int b0, int a1, int b1, int lag, int deadAfter)
{
    PwSched s;
    PwCand c[4];
    unsigned long t, poll = 0, sig = 0, change = 1000;
    int found = -1;
    PwSchedInit(&s);
    for (t = 0; t < 8000; t += 6) {  // 180 fps
        const int now1 = t >= change;
        const int a = now1 ? a1 : a0, b = now1 ? b1 : b0;
        const unsigned long rs = PwSigMix(PwSigMix(PwSigStart(), (unsigned long)a), (unsigned long)b);
        if (PwPollDue(poll, t, 0)) {
            poll = t;
            if (sig && rs != sig) PwSchedArm(&s, t);
            sig = rs;
        }
        if (PwSchedDue(&s, t)) {
            const int late = t < change + (unsigned long)lag;
            const int la = late ? a0 : a, lb = late ? b0 : b;
            const int n = ListOf(la, lb, c, m->game);
            PwCur cur;
            PwAct d;
            cur.kind = m->game == 0 ? PWK_NONE : m->game == 1 ? PWK_VIRTUAL : PWK_REAL;
            cur.reads = deadAfter && t >= change ? 0 : 1;
            d = PwDecide(c, n, cur);
            if (d.act == PWA_SWITCH || d.act == PWA_REOPEN) {
                const int idx = d.idx;
                int g = c[idx].kind == PWK_VIRTUAL ? 1 : (la && idx == 0) ? 2 : 3;
                m->game = g, ++m->open, deadAfter = 0;
                if (found < 0 && t >= change) found = (int)(t - change);
                PwSchedEnd(&s);
            } else if (d.act == PWA_KEEP && cur.kind == PWK_REAL) {
                PwSchedEnd(&s);
            }
        }
    }
    return found;
}
static void TestSessions(void)
{
    Model m;
    int ms;
    // 16:38: the game started without a pad (the stand-in), the Xbox pad at "17:12"; DirectInput lists it 0.2 s late
    m.game = 1, m.open = 0;
    ms = Run(&m, 0, 0, 1, 0, 200, 0);
    CHECK(m.game == 2 && m.open == 1 && ms >= 0 && ms <= 1100, "plugged in while the game runs: read in %d ms (<= ~1 s)", ms);
    // a slow driver (1.5 s): the 3.5 s try still gets it
    m.game = 1, m.open = 0;
    ms = Run(&m, 0, 0, 1, 0, 1500, 0);
    CHECK(m.game == 2 && ms > 1000 && ms <= 4100, "a slow driver: read in %d ms", ms);
    // unplugged: the game keeps the dead pad (waits), keyboard and mouse go on
    m.game = 2, m.open = 0;
    ms = Run(&m, 1, 0, 0, 0, 100, 0);
    CHECK(m.game == 2 && m.open == 0 && ms < 0, "unplugged: waits (no switch to the stand-in)");
    // plugged back, the old device reads again: kept; it does not read: opened again
    m.game = 2, m.open = 0;
    Run(&m, 0, 0, 1, 0, 100, 0);
    CHECK(m.game == 2 && m.open == 0, "back and reading: the same device, nothing opened");
    m.game = 2, m.open = 0;
    ms = Run(&m, 0, 0, 1, 0, 100, 1);
    CHECK(m.game == 2 && m.open == 1 && ms <= 1100, "back but dead: opened again in %d ms", ms);
    // two pads: B plugged in while A is used: A keeps control; A unplugged: B takes over
    m.game = 2, m.open = 0;
    Run(&m, 1, 0, 1, 1, 100, 0);
    CHECK(m.game == 2 && m.open == 0, "a second pad: ignored while the first is in use");
    m.game = 2, m.open = 0;
    ms = Run(&m, 1, 1, 0, 1, 100, 0);
    CHECK(m.game == 3 && m.open == 1 && ms <= 1100, "the first pad gone: the second takes over in %d ms", ms);
    // nothing changes: nothing is read (no hitch)
    m.game = 2, m.open = 0;
    Run(&m, 1, 0, 1, 0, 0, 0);
    CHECK(m.open == 0, "no change: nothing");
}

int main(void)
{
    TestParse();
    TestSig();
    TestDecide();
    TestSched();
    TestSessions();
    printf("padwatch_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
