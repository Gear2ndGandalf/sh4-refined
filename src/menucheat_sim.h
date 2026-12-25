// menucheat_sim.h: v3.87 M4: the pure rules behind the floating menu's new rows (no game address is read or written here):
// the rows' ranges and rounding, the factors, the patch sets' states, the queue, the guards, the place text.
// Test: test\menucheat_test.c (test\build_menucheat_test.cmd).
#ifndef MENUCHEAT_SIM_H
#define MENUCHEAT_SIM_H
#include <math.h>
#include <float.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

// ---------------------------------------------------------------- numbers
static int McFin(float v) { return _finite(v) != 0; }
// a row's value: whole numbers inside lo..hi; not a number = the normal value
static float McSnap(float v, float lo, float hi, float def)
{
    if (!McFin(v)) return def;
    v = floorf(v + 0.5f);
    return v < lo ? lo : v > hi ? hi : v;
}
static float McPct(float pct) { return pct == 100.0f ? 1.0f : pct / 100.0f; }  // (100 gives exactly 1: the same bits as without a dial)
// the loop's step for a game at factor x (1 = as it is; slower game = longer step)
static unsigned long McStepScale(unsigned long step, float factor)
{
    double d;
    if (!McFin(factor) || factor == 1.0f || factor < 0.05f || factor > 20.0f) return step;
    d = (double)step / (double)factor;
    return d < 1.0 ? 1ul : d > 2147483647.0 ? step : (unsigned long)(d + 0.5);
}
static int McSpeedPlay(int mode, int phase, int sub, int sub2, int menuOpen)  // the speed holds in plain play only
{
    return mode == 6 && phase == 0 && !(sub == 2 && sub2 == 2) && !menuOpen;
}
static float McRapid(float pct)  // Rapid Fire: the pistol's wait, stock 0.433 s; never under 0.045
{
    float w;
    if (!McFin(pct) || pct <= 100.0f) return 0.433f;
    w = 0.433f / (pct / 100.0f);
    return w < 0.045f ? 0.045f : w;
}
// the damage dial on a hit: enemy types 0x02..0x11 only; a result that is no positive number keeps the damage
static float McDealt(float dmg, float dial, int type)
{
    float f;
    if (dial == 1.0f || type < 0x02 || type > 0x11) return dmg;
    f = dmg * dial;
    return McFin(f) && f > 0.0f ? f : dmg;
}
// what Life Steal counts: the hit before the dial; when One-Hit Kill changed the damage, its number as before
static float McStealBase(float beforeDial, float afterDial, float afterOhk) { return afterOhk == afterDial ? beforeDial : afterOhk; }

// Henry's Size: the finished bone matrices (row vectors, 16 floats each): the 3 rotation rows x k, the place about the feet
static void McScaleMats(float *m, int n, float k, const float *feet)
{
    int i, j;
    for (i = 0; i < n; ++i, m += 16) {
        for (j = 0; j < 12; ++j)
            if ((j & 3) != 3) m[j] *= k;
        for (j = 0; j < 3; ++j) m[12 + j] = (m[12 + j] - feet[j]) * k + feet[j];
    }
}

// ---------------------------------------------------------------- patch sets
#define MCP_MAXLEN 16
typedef struct { unsigned long va; int len; unsigned char stock[MCP_MAXLEN], on[MCP_MAXLEN]; } McPatch;
enum { MCP_STOCK, MCP_OURS, MCP_FOREIGN };  // the whole set; a mix counts as foreign
typedef int (*McRdFn)(unsigned long va, unsigned char *out, int n);        // 1 = read
typedef int (*McWrFn)(unsigned long va, const unsigned char *b, int n);    // 1 = written and read back equal
static int McPatchState(const McPatch *p, int n, McRdFn rd)
{
    int i, st = 0, on = 0;
    unsigned char b[MCP_MAXLEN];
    for (i = 0; i < n; ++i) {
        if (!rd(p[i].va, b, p[i].len)) return MCP_FOREIGN;
        if (!memcmp(b, p[i].stock, p[i].len)) ++st;
        else if (!memcmp(b, p[i].on, p[i].len)) ++on;
        else return MCP_FOREIGN;
    }
    return st == n ? MCP_STOCK : on == n ? MCP_OURS : MCP_FOREIGN;
}
// all or none; 1 = the set is as asked. Only from stock to ours or back: foreign bytes are never written over.
static int McPatchSwitch(const McPatch *p, int n, int on, McRdFn rd, McWrFn wr)
{
    const int s = McPatchState(p, n, rd);
    int i;
    if (s == MCP_FOREIGN) return 0;
    if (s == (on ? MCP_OURS : MCP_STOCK)) return 1;
    for (i = 0; i < n; ++i)
        if (!wr(p[i].va, on ? p[i].on : p[i].stock, p[i].len)) {
            for (; i >= 0; --i) wr(p[i].va, on ? p[i].stock : p[i].on, p[i].len);  // back as it was
            return 0;
        }
    return 1;
}
static void McPatchCall(McPatch *p, unsigned char op, unsigned long to)  // on[] = call / jmp to, the rest nops
{
    const unsigned long rel = to - (p->va + 5);
    int i;
    p->on[0] = op;
    for (i = 0; i < 4; ++i) p->on[1 + i] = (unsigned char)(rel >> 8 * i);
    for (i = 5; i < p->len; ++i) p->on[i] = 0x90;
}

// ---------------------------------------------------------------- the queue (one action; it runs in play, after the menu has closed)
typedef struct { int act, arg, left, stage, room; unsigned long since; } McQueue;
enum { MCQ_IDLE, MCQ_WAIT, MCQ_RUN, MCQ_LATE, MCQ_MOVED };  // nothing | not yet | run it now | gave up after 5 s | another room: dropped
#define MCQ_MS 5000ul
static int McqPut(McQueue *q, int act, int arg, int amount, int stage, int room, unsigned long now)  // 0 = one is waiting already
{
    if (q->act) return 0;
    q->act = act, q->arg = arg, q->left = amount < 1 ? 1 : amount > 99 ? 99 : amount;
    q->stage = stage, q->room = room, q->since = now;
    return 1;
}
static int McqStep(McQueue *q, int open, int ready, int stage, int room, unsigned long now)
{
    if (!q->act) return MCQ_IDLE;
    if (stage != q->stage || room != q->room) return MCQ_MOVED;
    if (open) { q->since = now; return MCQ_WAIT; }  // the 5 s count from the closed menu
    if (ready) return MCQ_RUN;
    return now - q->since >= MCQ_MS ? MCQ_LATE : MCQ_WAIT;
}
static void McqDone(McQueue *q, int ok, unsigned long now)  // after MCQ_RUN: the next piece, or empty
{
    if (!ok || --q->left <= 0) memset(q, 0, sizeof *q);
    else q->since = now;
}

// ---------------------------------------------------------------- guards
// Henry is free: his act is 0..2 (stand, walk, run) and nothing of attack, hold, hit, script is on
static int McHenryFree(int act, int a1140, int a1148, int a12D0, int a1E84)
{
    return act >= 0 && act <= 2 && !a1140 && !a1148 && !a12D0 && !a1E84;
}
// Eileen's files are only in the second-visit lists of worlds 2..5 and in 7, 8, 9, 11; world 1 never makes her: 1 = she blocks the journey
static int McEileenBlocks(int party, int stage, int second)
{
    if (!party) return 0;
    return stage == 6 || (stage >= 2 && stage <= 5 && !second);
}
static int McNeverRoom(int stage, int room)
{
    return stage < 1 || stage > 11 || stage == 10 || (stage == 1 && (room == 6 || room == 7)) || (stage == 2 && room == 6) ||
           (stage == 6 && room == 21) || (stage == 8 && room == 22) || (stage == 9 && room == 2);
}
// v3.87 CR2: is the story ready for a room? 0 yes, 1 the save has never been in that world in this half (or the room is only for the later visit),
// 2 the world's last scene starts by itself on arrival and ends that world. The game itself checks nothing. set(n) = story flag n.
enum { MCS_READY, MCS_EARLY, MCS_LAST };
static int McStory(int stage, int room, int second, int (*set)(int))
{
    static const struct { unsigned char stage, room, half; unsigned short done; } last[] = {  // half 1: only in the first half's script
        { 2, 24, 1, 0x13B }, { 3, 21, 0, 0x20A }, { 4, 39, 1, 0x2CE }, { 5, 15, 0, 0x38F }, { 6, 20, 1, 0x46A } };
    static const unsigned char later[][2] = { { 2, 19 }, { 2, 20 }, { 2, 21 }, { 2, 23 }, { 2, 25 }, { 3, 23 }, { 4, 43 }, { 5, 3 }, { 5, 27 }, { 5, 28 } };
    static const unsigned short seen[9][2] = { { 0 }, { 0 }, { 0x12D, 0x13C }, { 0x1F5, 0x20B }, { 0x2BD, 0x2CF }, { 0x385, 0x3BD }, { 0x44D, 0 }, { 0x515, 0x515 }, { 0x46B, 0x46B } };
    int i;
    second = second != 0;
    for (i = 0; i < (int)(sizeof last / sizeof *last); ++i)
        if (last[i].stage == stage && last[i].room == room && !(last[i].half && second) && !set(last[i].done) && (stage != 2 || set(0x152))) return MCS_LAST;
    if (stage == 1) return !set(0x5DD) || (room == 5 && !set(0x62A)) ? MCS_EARLY : MCS_READY;  // (0x5DD: Henry woke up, the first save is allowed)
    if (stage == 11) return !second || (room == 7 && !set(0x742)) ? MCS_EARLY : MCS_READY;
    if (stage < 2 || stage > 8) return MCS_READY;  // (9 has words of its own)
    for (i = 0; !second && i < (int)(sizeof later / sizeof *later); ++i)
        if (later[i][0] == stage && later[i][1] == room) return MCS_EARLY;
    return (stage >= 7 && !second) || !seen[stage][second] || !set(seen[stage][second]) ? MCS_EARLY : MCS_READY;
}
// v3.87 CR2: the question of a row, 60 characters at most; saved = there is a save file (without one nothing is copied, and nothing says so)
enum { MCK_ITEM, MCK_GO, MCK_EARLY, MCK_LAST, MCK_END, MCK_N };
static const char *McAskWords(int what, int saved)
{
    static const char *const w[MCK_N][2] = {
        { "This can open the way too early. You have no save yet.", "This can open the way too early. The save is copied." },
        { "Skipped scenes can block the story. You have no save yet.", "Skipped scenes can block the story. The save is copied." },
        { "The story may not be ready there. You have no save yet.", "The story may not be ready there. The save is copied first." },
        { "This world's last scene plays at once. You have no save yet.", "This world's last scene plays at once. The save is copied." },
        { "This plays a scene and leads to the story's end.", "This plays a scene and leads to the story's end." } };
    return what >= 0 && what < MCK_N ? w[what][saved != 0] : NULL;
}
static float McHpFit(float hp, float max) { return hp > max ? max : hp; }  // v3.87 CR2: a load brought back more than the chosen Full Health
// enemies Ignore Henry leaves alone: fixed ones, the story ghosts, Walter, the wall boss, and any that holds or leaves a hold
static int McBlindKind(int type, int state, int placeMode, int placeOk)
{
    if (type < 1 || type > 18) return 0;
    if (type == 1 || type == 4 || (type >= 13 && type <= 16) || type == 18) return 0;
    if (type == 5 && (!placeOk || (placeMode & 0xF) == 8)) return 0;
    return state != 0x10 && state != 0x12;
}
// is there room for one pickup of `unit` pieces? A free slot always; else (stacks on) one stack of it with room for the whole unit
static int McStackRoom(int freeSlot, int stacksOn, int isStackable, int have, int unit, int max)
{
    if (freeSlot) return 1;
    return stacksOn && isStackable && have > 0 && unit > 0 && have + unit <= max;
}

// ---------------------------------------------------------------- places: "stage,room,x,y,z,yaw"
typedef struct { int stage, room; float x, y, z, yaw; } McPlace;
static int McPlaceSane(const McPlace *p)
{
    return McFin(p->x) && McFin(p->y) && McFin(p->z) && McFin(p->yaw) && fabsf(p->x) < 1.0e6f && fabsf(p->y) < 1.0e6f &&
           fabsf(p->z) < 1.0e6f && fabsf(p->yaw) < 100.0f && !McNeverRoom(p->stage, p->room) && p->room >= 1 && p->room <= 255;
}
static int McPlaceParse(const char *s, McPlace *p)  // 1 = six numbers, nothing after them, all sane
{
    double v[6];
    McPlace t;
    int i;
    char *end;
    if (!s) return 0;
    for (i = 0; i < 6; ++i) {
        v[i] = strtod(s, &end);
        if (end == s || !_finite(v[i]) || fabs(v[i]) > 1.0e7) return 0;
        while (*end == ' ' || *end == '\t') ++end;
        if (i < 5 ? *end != ',' : *end != 0) return 0;
        s = end + 1;
    }
    if (v[0] != floor(v[0]) || v[1] != floor(v[1])) return 0;
    t.stage = (int)v[0], t.room = (int)v[1];
    t.x = (float)v[2], t.y = (float)v[3], t.z = (float)v[4], t.yaw = (float)v[5];
    if (!McPlaceSane(&t)) return 0;
    *p = t;
    return 1;
}
static void McPlaceText(const McPlace *p, char *out, size_t n)
{
    _snprintf_s(out, n, _TRUNCATE, "%d,%d,%.4f,%.4f,%.4f,%.5f", p->stage, p->room, p->x, p->y, p->z, p->yaw);
}
#endif
