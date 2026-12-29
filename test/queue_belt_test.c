// queue_belt_test.c: v3.88 T: "press, close the menu, it happens" for the floating menu's queued rows (journeys, items, the Storage Chest).
// The REAL queue, guards, notices and log lines (the whole mod source is compiled in) run tick by tick, at 30 to 180 fps, against a small stand-in
// world: the item bar (at rest it is in state 0 when shown and 3 when hidden, which happens 5 s after its last use), a room change that takes a
// moment, and Cynthia, whose files are only in some rooms. The game's memory is a blank block, its functions are stand-ins; the clock is ours.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
static DWORD g_now;
static DWORD WINAPI TestTick(void) { return g_now; }
#define GetTickCount TestTick
#include "../src/sh4windowmod.c"

static int g_n, g_bad, g_fps;
#define CK(c, ...) do { ++g_n; if (!(c)) { ++g_bad; if (g_bad < 60) { printf("BAD line %d, %d fps: ", __LINE__, g_fps); printf(__VA_ARGS__); printf("\n"); } } } while (0)
#define W(a) (*(volatile int *)(a))
#define BAR_STATE W(0x108EC8C)
#define BAR_ASK W(0x108EC98)
#define SUB W(0x107BF54)
#define STAGE W(0xFD5A90)
#define ROOM W(0xFD5A94)
#define TO_STAGE W(0xFD5AA0)
#define TO_ROOM W(0xFD5AA4)
#define PHASE W(0xFD5C20)
#define ACT W(0x10A1134)
#define CYN W(0xFD5BC8)
#define CYN_TASK W(0xFD5A50)

// ---- the stand-ins
static int w_hide, w_idle, w_anim, w_change;           // the option that hides the bar; frames since its last use; frames an animation still takes
static int w_rooms, w_moves, w_items, w_wakes, w_crash; // room changes asked for, moves inside a room, items, the bar woken, Cynthia made without her files
static double w_ms, w_len = 0.5;                       // the clock; how long an animation of the bar takes
static void Flag(int n, int on) { BYTE *b = (BYTE *)0x13D80A0 + (n >> 3); *b = (BYTE)(on ? *b | 1 << (n & 7) : *b & ~(1 << (n & 7))); }
static int __cdecl WSecond(void) { return McFlag(0x46A); }
static int w_before;                                    // v3.88 MERGE: room changes asked for while a setting of the menu still waited for the closing
static void __cdecl WAsk(int room, int door) { (void)door; TO_ROOM = room; ++w_rooms, w_before += MfRowsWait() != 0; }
static void __cdecl WAsk0(int room) { TO_ROOM = room; ++w_rooms, w_before += MfRowsWait() != 0; }
static void __cdecl WAskStage(int stage, int room) { TO_STAGE = stage; TO_ROOM = room; ++w_rooms, w_before += MfRowsWait() != 0; }
static int w_safe;
static void __cdecl WSafe(void) { ++w_safe; }  // v3.104.0: PlayerNoDamageOn right after the request
static void __cdecl WMove(float *p, int who) { (void)who; *(float *)0x10A0F60 = p[0]; ++w_moves; }
static void __cdecl WWake(void) { w_idle = 0; ++w_wakes; }
static void __cdecl WAdd(int id) { (void)id; BAR_ASK = 1; w_idle = 0; ++w_items; }
static int __cdecl WAdd2(int id) { (void)id; ++w_items; return 0; }
static int __cdecl WZero(void) { return 0; }
static int __cdecl WOne(int id) { (void)id; return 1; }
static void Jump(DWORD va, void *to) { *(BYTE *)(ULONG_PTR)va = 0xE9; *(DWORD *)(ULONG_PTR)(va + 1) = (DWORD)(ULONG_PTR)to - (va + 5); }
static void Bar(int used)
{
    if (BAR_ASK) { BAR_STATE = BAR_ASK; BAR_ASK = 0; w_anim = (int)(w_len * g_fps); return; }
    if (used || !w_hide) w_idle = 0;
    else ++w_idle;
    if (BAR_STATE == 3) { if (w_idle < 5 * g_fps) BAR_STATE = 0; }
    else if (BAR_STATE) { if (--w_anim <= 0) BAR_STATE = 0; }
    else if (w_idle > 5 * g_fps) BAR_STATE = 3;
}
static int HerFiles(int room) { static const char *const has = " 1 2 4 7 8 9 10 16 17 18 21 "; char t[8]; sprintf_s(t, sizeof t, " %d ", room); return strstr(has, t) != NULL; }
static void Join(void) { BYTE *t = TaskSlotAt(7); *(DWORD *)(t + 0x404) = 0x4ED000; CYN_TASK = (int)(ULONG_PTR)t; CYN = 2; Flag(0x12E, 1); }
static void World(void)
{
    if (!TO_ROOM) { w_change = 0; return; }
    if (++w_change < g_fps * 6 / 10) return;
    if (CYN_TASK && STAGE == 2 && CYN) CYN = 1;      // she comes along
    CYN_TASK = 0;
    if (TO_STAGE) STAGE = TO_STAGE;
    ROOM = TO_ROOM; TO_STAGE = TO_ROOM = w_change = 0;
    if (w_hide) w_idle = 6 * g_fps + 1, BAR_STATE = 3;   // a new room hides the bar at once
    if (STAGE == 2 && !McFlag(0x46A) && CYN == 1) { if (!HerFiles(ROOM)) ++w_crash; Join(); CYN = 1; }
}
// ---- what the player reads
static char g_seen[32][128];
static int g_seenN, g_flick;
static DWORD g_seenAt;
static void Look(void)
{
    if (!g_mhSayT || (int)(g_mhSayT - g_now) <= 0) { g_mhSayT = 0; return; }
    if (g_seenN && !strcmp(g_seen[g_seenN - 1], g_mhSay)) return;
    if (g_seenN && g_now - g_seenAt < 900 && !strncmp(g_mhSay, "Waiting", 7) && !strncmp(g_seen[g_seenN - 1], "Waiting", 7)) ++g_flick;
    if (g_seenN < 32) strcpy_s(g_seen[g_seenN++], 128, g_mhSay);
    g_seenAt = g_now;
}
static int Saw(const char *t) { int i, n = 0; for (i = 0; i < g_seenN; ++i) n += !strcmp(g_seen[i], t); return n; }
static long g_logAt;
static int InLog(const char *t)  // lines with t since the scene began
{
    static char b[60000];
    size_t n;
    int k = 0;
    const char *p;
    fseek(g_log, g_logAt, SEEK_SET);
    n = fread(b, 1, sizeof b - 1, g_log);
    b[n] = 0;
    fseek(g_log, 0, SEEK_END);
    for (p = b; (p = strstr(p, t)) != NULL; ++p) ++k;
    return k;
}
static void Tick(int used)
{
    w_ms += 1000.0 / g_fps;
    g_now = 100000 + (DWORD)w_ms;
    if (!SUB) Bar(used), World();
    McQueueTick();
    Look();
}
static void Run(double s) { int n = (int)(s * g_fps + 0.5); while (n-- > 0) Tick(0); }
static double Until(double s) { int f; for (f = 1; f <= s * g_fps && g_mcQ.act; ++f) Tick(0); return g_mcQ.act ? 1e9 : (double)(f - 1) / g_fps; }  // the queue empty again: after s
static void Scene(void)  // a new scene: 2:1 in the first half, the bar shown, everybody free
{
    BAR_STATE = BAR_ASK = SUB = W(0x107BF58) = TO_STAGE = TO_ROOM = PHASE = ACT = CYN = CYN_TASK = W(0xFD5A74) = W(0x10A1140) = 0;
    memset((void *)0x13D80A0, 0, 0x140), Flag(0x5DD, 1), Flag(0x5E2, 1);  // Henry has woken up
    memset(&g_mcQ, 0, sizeof g_mcQ);
    STAGE = 2, ROOM = 1, W(0x1236D4C) = 6, W(0x107BF50) = 1, *(BYTE *)0x1079C30 = 1;
    *(float *)0x10A0F28 = *(float *)0x10A0F4C = 100.0f;
    w_hide = 1, w_idle = w_anim = w_change = w_rooms = w_moves = w_items = w_wakes = w_crash = w_safe = g_seenN = g_flick = 0;
    g_mhSt.st = MFS_CLOSED, g_mhSayT = 0, g_mhSay[0] = 0, g_mcBackOk = 0;
    memset(g_mcPlaceOk, 0, sizeof g_mcPlaceOk);
    g_mcFault = 0;
    fseek(g_log, 0, SEEK_END);
    g_logAt = ftell(g_log);
    Run(0.1);
}
static int Press(int act, int arg)  // the menu is open for half a second, the row is confirmed, the menu closes
{
    int ok;
    g_mhSt.st = MFS_OPEN, SUB = 1;
    Run(0.5);
    ok = McAct(act, arg, 1);
    Run(0.1);
    g_mhSt.st = MFS_CLOSED, SUB = 0;
    return ok;
}
static void Place(int i, int stage, int room) { static const McPlace z; g_mcPlace[i] = z; g_mcPlace[i].stage = stage, g_mcPlace[i].room = room, g_mcPlace[i].x = 55.0f; g_mcPlaceOk[i] = 1; }
static const MfRow *Row(const char *label)
{
    int i;
    for (i = 0; i < MfRowCount(MFP_TRAVEL) && strcmp(MfRowAt(MFP_TRAVEL, i)->label, label); ++i) {}
    return MfRowAt(MFP_TRAVEL, i);
}

static void Bars(int hidden)  // the bar hidden at rest, and the bar shown: everything goes on the first tick
{
    int k, item = 0;
    while (kMfItem[item].id <= 0x0B) ++item;  // one that is no ammunition: the game adds it without a sign
    for (k = 0; k < 4; ++k) {
        Scene();
        if (hidden) Run(20);
        CK(BAR_STATE == (hidden ? 3 : 0), "the stand-in's bar rests in %d", BAR_STATE);
        CK(InvIdle(), "the bar at rest (%d) counts as busy", BAR_STATE);
        Place(0, 2, 1);
        CK(Press(k == 0 ? MQ_PLACE_GO : k == 1 ? MQ_TRAVEL : k == 2 ? MQ_GIVE : MQ_CHEST, k == 1 ? McRoomFind(2, 2) : k == 2 ? item : 0), "action %d is taken", k);
        ch_request = 0;
        CK(Until(8) <= 1.5 / g_fps + 1e-9, "action %d goes at once with the bar %s ('%s')", k, hidden ? "hidden" : "shown", g_mhSay);
        CK(k != 0 || (w_moves == 1 && !w_rooms), "Go to Place here: %d moves, %d room changes", w_moves, w_rooms);
        CK(k != 1 || (w_rooms == 1 && w_safe == 1), "a journey: %d, no damage from then on %d", w_rooms, w_safe);
        CK(k != 0 || !w_safe, "a move inside the room leaves the damage alone");
        CK(k != 2 || (w_items == 1 && w_wakes == 1), "an item: %d, the bar shows it: %d", w_items, w_wakes);
        CK(k != 3 || ch_request == 1, "the chest");
        CK(!Saw("Not right now") && InLog("menu: asked: ") == 1 && InLog("menu: started: ") == 1 && !InLog("menu: dropped"), "the log of action %d", k);
        ch_request = 0;
    }
}
static void Animation(void)  // the bar moves: that is waited for, and it goes when it rests
{
    double t;
    Scene();
    BAR_ASK = 1;
    Press(MQ_TRAVEL, McRoomFind(2, 2));
    BAR_ASK = 1;
    t = Until(8);
    CK(t > 0.4 && t < 0.7 && w_rooms == 1, "after the bar's animation: %.2f s", t);
    Scene();                                   // five packs at once: one after the other, each when the bar rests again
    Run(20);
    w_len = 0.9;
    g_mhSt.st = MFS_OPEN, SUB = 1;
    CK(McAct(MQ_GIVE, 0, 5) == 1 && kMfItem[0].id <= 0x0B, "five are taken");
    Run(0.1);
    g_mhSt.st = MFS_CLOSED, SUB = 0;
    t = Until(20);
    CK(w_items == 5 && t > 3.5 && t < 4.2 && !g_seenN, "five pieces: %d in %.2f s, %d notices ('%s')", w_items, t, g_seenN, g_mhSay);
    CK(InLog("menu: started: ") == 1 && !InLog("menu: waiting: "), "one line for the five");
    w_len = 0.5;
}
static void SceneStarts(void)
{
    double t;
    Scene();
    Press(MQ_TRAVEL, McRoomFind(2, 2));
    ACT = 5;                                   // busy
    Run(0.5);
    CK(!g_seenN, "nothing is said in the first 0.7 s ('%s')", g_mhSay);
    Run(1.0);
    CK(Saw("Waiting: stand still for a moment") == 1 && g_mhSayT, "it says what it waits for ('%s')", g_mhSay);
    ACT = 0, PHASE = 1, W(0x107BF50) = 0;      // a scene
    Run(1.0);
    CK(!strcmp(g_mhSay, "Waiting: a scene is running") && g_mhSayT, "the new reason ('%s')", g_mhSay);
    Run(2.0);
    CK(!strcmp(g_mhSay, "Waiting: a scene is running") && g_mhSayT, "and it stands ('%s')", g_mhSay);
    t = Until(8);
    CK(t > 0.3 && t < 0.7, "given up 5 s after the closing: %.2f", t);
    Run(0.2);
    CK(Saw("Not now: a scene is running") == 1 && g_seenN == 3 && !g_flick, "why, once: %d notices, %d too fast ('%s')", g_seenN, g_flick, g_mhSay);
    Run(3);
    CK(!g_mhSayT && !w_rooms, "then quiet, and nobody went anywhere");
    CK(InLog("menu: waiting: ") == 2 && InLog("menu: dropped: the journey to 2:2") == 1 && InLog("a scene is running") == 0, "the log");
    // two reasons in turn, each tick: no flicker
    Scene();
    Press(MQ_TRAVEL, McRoomFind(2, 2));
    while (g_mcQ.act) { ACT = ACT ? 0 : 5; PHASE = !ACT; Tick(0); }
    CK(!g_flick && g_seenN <= 6 && !w_rooms, "two reasons in turn: %d notices, %d too fast", g_seenN, g_flick);
    CK(InLog("menu: waiting: ") <= 6, "and %d log lines", InLog("menu: waiting: "));
}
static int __cdecl WFloor(float *out, float *pos) { out[1] = pos[1] + 40.0f; return 1; }  // the floor under him
static void Pause(void)
{
    double t;
    const int fallback = g_iniFallback, fly = g_ncFlying;
    Scene();
    Press(MQ_PLACE_GO, 0);
    CK(!g_mcQ.act, "an empty place is not taken");
    CK(InLog("menu: refused at the click: an empty place: Empty") == 1, "and the log says so");
    Place(0, 2, 1);
    Press(MQ_PLACE_GO, 0);
    ACT = 5;
    Run(2);
    SUB = 2, PHASE = 2, W(0x107BF50) = 1;      // the pause menu, for 20 s
    Run(20);
    CK(g_mcQ.act, "the clock stands while the pause menu is open");
    SUB = 0, PHASE = 0;
    Run(2);
    CK(g_mcQ.act, "2 s before and 2 s after: still waiting");
    ACT = 0;
    CK(Until(2) <= 1.5 / g_fps + 1e-9 && w_moves == 1, "then it goes: %d", w_moves);
    CK(!strcmp(g_mhSay, "On the way"), "and 'Waiting' is taken back ('%s')", g_mhSay);
    Scene();
    Place(0, 2, 1);
    Press(MQ_PLACE_GO, 0);
    ACT = 5;
    Run(2);
    SUB = 2, PHASE = 2;
    Run(20);
    SUB = 0, PHASE = 0;
    t = Until(9);
    CK(t > 2.8 && t < 3.2 && Saw("Not now: stand still for a moment") == 1, "5 s in play in all: %.2f after the pause ('%s')", t, g_mhSay);
    // a place kept anew while the journey to it waits: the journey is dropped; another place leaves it alone
    Jump(0x459490, WFloor);
    g_iniFallback = 1, g_ncFlying = 0;  // (no ini is written; on the floor)
    for (int k = 0; k < 2; ++k) {
        Scene();
        W(0xFCEE40) = 3;
        Place(0, 2, 1);
        g_mcPlace[0].x = 1234.0f;
        Press(MQ_PLACE_GO, 0);
        ACT = 5;
        Run(1);
        CK(g_mcQ.act == MQ_PLACE_GO, "place %d: it waits", k);
        CK(McPlaceSave(k) == 1, "place %d is kept ('%s')", k, g_mhSay);
        ACT = 0;
        Run(2);
        CK(!g_mcQ.act && w_moves == k, "place %d kept anew: %d move(s)", k, w_moves);
        CK(InLog("menu: dropped: the journey to place 1") == !k, "place %d: the log", k);
    }
    W(0xFCEE40) = 0, g_iniFallback = fallback, g_ncFlying = fly;
    // a save loaded from the pause: nothing runs in the other game
    Scene();
    Place(0, 2, 1);
    Press(MQ_PLACE_GO, 0);
    ACT = 5;
    Run(1);
    SUB = 2, PHASE = 2;
    Run(1);
    W(0xFD5A74) = 1;
    Run(0.2);
    SUB = 0, PHASE = 0, ACT = 0, W(0xFD5A74) = 0;
    Run(6);
    CK(!w_moves && !g_mcQ.act && InLog("menu: dropped: ") == 1, "after a load: %d moves", w_moves);
}
static void Cynthia(void)
{
    static const int grey[] = { 3, 5, 11, 12, 13, 14, 15, 19, 20, 22, 23, 24, 25 };
    const char *a, *b, *c;
    int i, k, n = 0;
    Scene();
    Press(MQ_TRAVEL, McRoomFind(2, 3));
    CK(g_mcQ.act, "without her 2:3 is taken");
    ACT = 5;
    Run(0.5);
    Join();                                    // she joins between the press and the change
    CYN = 1;
    Tick(0);
    ACT = 0;
    Run(8);
    CK(!w_rooms && !w_crash && !g_mcQ.act, "with her: %d room changes, %d crashes", w_rooms, w_crash);
    CK(Saw("Cynthia cannot go there") == 1, "and it says why ('%s')", g_seenN ? g_seen[g_seenN - 1] : "");
    CK(InLog("menu: dropped: the journey to 2:3") == 1, "the log");
    Scene();
    Press(MQ_TRAVEL, McRoomFind(2, 3));
    Join(), CYN = 0;                           // the very tick she joins: her task is there, the mode not yet
    Run(8);
    CK(!w_rooms && !w_crash, "in the tick she joins: %d", w_rooms);
    Scene();
    Join();
    CK(!McGo(2, 3, 0xFF, NULL) && !w_rooms, "the last word right before the change");
    for (k = 0; k < 4; ++k) {                  // with her near, with her far, on the way back from another world, and away in the next room
        Scene();
        if (k < 2) Join(), CYN = 1 + k;
        else if (k == 2) STAGE = 3, CYN = 1;
        else CYN = 2, *(BYTE *)0xFCE81A = 1, ROOM = 2;
        Place(0, 2, 3);
        for (i = n = 0; i < MF_NROOM; ++i) {
            if (kMfRoom[i].stage != 2 || (STAGE == 2 && kMfRoom[i].room == ROOM)) continue;
            g_mcPlace[0].room = kMfRoom[i].room, g_mcBack = g_mcPlace[0], g_mcBackOk = 1;
            a = McActWhy(MQ_TRAVEL, i), b = McActWhy(MQ_PLACE_GO, 0), c = McActWhy(MQ_BACK, 0);
            CK(!!a == !!b && !!b == !!c && (!a || !strcmp(a, "Cynthia cannot go there")), "2:%d, way %d: '%s'", kMfRoom[i].room, k, a ? a : "-");
            CK(!a == (k == 3 || HerFiles(kMfRoom[i].room)), "2:%d, way %d: %s", kMfRoom[i].room, k, a ? a : "allowed");
            n += a != NULL;
        }
        CK(n == (k == 3 ? 0 : (int)(sizeof grey / sizeof *grey)), "way %d: %d rooms are grey", k, n);
    }
    Scene();
    Join(), CYN = 1;
    CK(!McActWhy(MQ_TRAVEL, McRoomFind(3, 1)), "another world never makes her");
    Place(1, 2, 3);
    ROOM = 3;
    CK(!McActWhy(MQ_PLACE_GO, 1), "a move inside the room makes nobody anew");
    ROOM = 1, Flag(0x130, 1);
    CK(!McActWhy(MQ_TRAVEL, McRoomFind(2, 3)), "after the scene at the toilets the game ends her by itself");
    Flag(0x14A, 1);
    CK(McActWhy(MQ_TRAVEL, McRoomFind(2, 3)) != NULL, "her second time");
    Flag(0x14B, 1);
    CK(!McActWhy(MQ_TRAVEL, McRoomFind(2, 3)), "and its end");
    Scene();
    Flag(0x46A, 1), CYN = 1;
    CK(!McActWhy(MQ_TRAVEL, McRoomFind(2, 3)), "the second visit never makes her");
    W(0xFD5BC4) = 1;                           // Eileen: her files are in the worlds' own lists, but for world 6 (and 2 to 5 in the first half)
    CK(!McActWhy(MQ_TRAVEL, McRoomFind(2, 3)) && !McActWhy(MQ_TRAVEL, McRoomFind(7, 1)), "Eileen comes along");
    a = McActWhy(MQ_TRAVEL, McRoomFind(6, 1));
    CK(a && !strcmp(a, "Eileen cannot go there"), "but not to world 6 ('%s')", a ? a : "-");
    W(0xFD5BC4) = 0;
    Scene();                                   // 2:9 with her: both arrive, and on to 2:2
    Join();
    Press(MQ_TRAVEL, McRoomFind(2, 9));
    Run(3);
    CK(ROOM == 9 && CYN_TASK && !w_crash, "with her to 2:9: 2:%d, %d crashes", ROOM, w_crash);
    CK(Press(MQ_TRAVEL, McRoomFind(2, 5)) == 0 && Saw("Cynthia cannot go there") == 1 && InLog("menu: refused at the click: the journey to 2:5") == 1, "2:5 from there is refused at the press");
}
static void SameRoom(void)
{
    const MfRow *r;
    const char *why;
    Scene();
    g_mrPlace = 0;
    Place(0, 2, 1);
    MfPageBuild(MFP_TRAVEL);
    r = Row("Go to Place");
    CK(!McActAsk(MQ_PLACE_GO, 0) && !(r->flags & MFR_ASK) && (r->flags & MFR_QUEUED), "a move inside the room does not ask (flags %d)", r->flags);
    CK(!MfRowWhy(r) && strlen(r->help) <= 60 && !strstr(r->help, "ave"), "nor speak of saves: '%s'", r->help);
    g_mcBack = g_mcPlace[0], g_mcBackOk = 1;
    g_mcPlace[0].room = 2;
    MfPageBuild(MFP_TRAVEL);
    CK(McActAsk(MQ_PLACE_GO, 0) && (r->flags & MFR_ASK) && !strcmp(r->help, McActAsk(MQ_PLACE_GO, 0)), "another room asks: '%s'", r->help);
    CK(!(Row("Go Back")->flags & MFR_ASK), "Go Back inside the room neither");
    ROOM = 4;
    MfPageBuild(MFP_TRAVEL);
    CK((Row("Go Back")->flags & MFR_ASK) != 0, "Go Back to another room asks");
    // the first visit of a world: allowed, with the question
    ROOM = 1;
    why = McActWhy(MQ_TRAVEL, McRoomFind(2, 2));
    CK(!why && McActAsk(MQ_TRAVEL, McRoomFind(2, 2)) && !McActWhy(MQ_TRAVEL, McRoomFind(3, 1)) && strstr(McActAsk(MQ_TRAVEL, McRoomFind(3, 1)), "may not be ready"), "a first visit: '%s'",
       why ? why : "allowed");
}
// ---- the opening nightmare: no journey before Henry has woken up (flag 5E2; 5DD is the nightmare's own first scene)
static const char *const kAsleep = "Not before Henry wakes up";
static void Nightmare(void)  // a new game, its first scene over: all flags clear but 5DD
{
    Scene();
    memset((void *)0x13D80A0, 0, 0x140), Flag(0x5DD, 1);
    STAGE = 1, ROOM = 2;
    Place(0, 2, 1), Place(1, 1, 2);
    g_mcBack = g_mcPlace[0], g_mcBackOk = 1;
}
static int Greys(void)  // the three ways: 0 all open, 3 all grey with the reason, else something is wrong; the room one is in and the never rooms aside
{
    const char *w[3];
    int i, n = 0, open = 0, grey = 0;
    for (i = 0; i < MF_NROOM; ++i) {
        const char *y = McActWhy(MQ_TRAVEL, i);
        if (kMfRoom[i].stage == STAGE && kMfRoom[i].room == ROOM) { if (!y || strcmp(y, "You are here")) return -1; continue; }
        if (y && !strcmp(y, kAsleep)) ++grey;
        else if (!y) ++open;
    }
    w[0] = open ? NULL : kAsleep, w[1] = McActWhy(MQ_PLACE_GO, 0), w[2] = McActWhy(MQ_BACK, 0);
    if (open && grey) return -2;
    for (i = 0; i < 3; ++i) n += w[i] && !strcmp(w[i], kAsleep);
    return n;
}
static void Loaded(int quick, const BYTE *flags, int stage, int room)  // as the game: the flags of the save are back before its room is
{
    if (quick) g_qsLoading = 1;
    else W(0xFD5A74) = 1;
    Run(0.2);
    memcpy((void *)0x13D80A0, flags, 0x140);
    STAGE = stage, ROOM = room;
    Run(0.2);
    g_qsLoading = 0, W(0xFD5A74) = 0;
    Run(0.2);
}
static void Asleep(void)
{
    static const int later[] = { 0x5E2, 0x5E9, 0x5EC, 0x5EE, 0x13B, 0x20A, 0x2CE, 0x38F, 0x46A, 0x51F };
    static BYTE dream[0x140], awake[0x140];
    const MfRow *r;
    int i, k, n;
    Nightmare();
    CK(Greys() == 3, "the nightmare: %d of the three ways grey", Greys());
    MfPageBuild(MFP_TRAVEL);
    g_mrPlace = 0;
    MfPageBuild(MFP_TRAVEL);
    r = Row("Go to Place");
    CK(MfRowWhy(r) && !strcmp(MfRowWhy(r), kAsleep), "the row Go to Place: '%s'", MfRowWhy(r) ? MfRowWhy(r) : "open");
    CK(MfRowWhy(Row("Go Back")) && !strcmp(MfRowWhy(Row("Go Back")), kAsleep), "the row Go Back");
    for (i = 0; i < 3; ++i) {                   // the click: refused, said, nothing waits
        Nightmare();
        CK(!Press(i == 0 ? MQ_TRAVEL : i == 1 ? MQ_PLACE_GO : MQ_BACK, i ? 0 : McRoomFind(2, 1)) && !g_mcQ.act, "way %d: refused at the click", i);
        Run(8);
        CK(!w_rooms && !w_moves && Saw(kAsleep) == 1, "way %d: %d rooms, said %d times", i, w_rooms, Saw(kAsleep));
    }
    Nightmare();                                // the last word right before the room change has the same mark
    CK(!McGo(2, 1, 0xFF, NULL) && !w_rooms && !TO_STAGE && !TO_ROOM && InLog("menu: refused at the room change: 2:1: Not before Henry wakes up") == 1, "the last word");
    CK(!McGo(1, 1, 0xFF, NULL) && !w_rooms, "nor the living room");
    Nightmare();                                // the same room and the items stay
    CK(!McActWhy(MQ_PLACE_GO, 1) && !McActAsk(MQ_PLACE_GO, 1), "a move inside the room: '%s'", McActWhy(MQ_PLACE_GO, 1) ? McActWhy(MQ_PLACE_GO, 1) : "open");
    CK(Press(MQ_PLACE_GO, 1) == 1, "it is taken");
    Run(1);
    CK(w_moves == 1 && !w_rooms && !g_mcQ.act, "and done: %d moves", w_moves);
    for (k = n = 0; k < 0x100; ++k) {
        const char *a, *b;
        Flag(0x5E2, 0), a = McActWhy(MQ_GIVE, k);
        Flag(0x5E2, 1), b = McActWhy(MQ_GIVE, k);
        n += (a ? !b || strcmp(a, b) : b != NULL) || (a && !strcmp(a, kAsleep));
    }
    CK(!n, "%d items differ by his sleep", n);
    Flag(0x5E2, 0), *(float *)0x10A0F28 = 10.0f;
    CK(!McActWhy(MQ_HEAL, 0) && (!McActWhy(MQ_CHEST, 0) || strcmp(McActWhy(MQ_CHEST, 0), kAsleep)), "health and the chest stay");
    Nightmare();                                // the end of the nightmare and the film (5DE, 5DF, 5E0, 5E1): still asleep; his waking opens all
    for (k = 0x5DE; k <= 0x5E1; ++k) { Flag(k, 1), ROOM = k == 0x5E1 ? 2 : 1; CK(Greys() == 3, "flag %X: %d", k, Greys()); }
    Flag(0x5E2, 1);
    CK(Greys() == 0, "awake: %d", Greys());
    CK(Press(MQ_TRAVEL, McRoomFind(2, 1)) == 1, "awake: taken");
    Run(1.5);
    CK(STAGE == 2 && ROOM == 1 && w_rooms == 1, "awake: %d:%d", STAGE, ROOM);
    for (i = 0; i < (int)(sizeof later / sizeof *later); ++i) {  // a save that left the nightmare by a journey in an older version: 5E2 never came
        Nightmare(), Flag(later[i], 1);
        CK(Greys() != 3 && !McGoWhy(1, 1), "flag %X alone: %d", later[i], Greys());
    }
    Nightmare(), STAGE = 2, ROOM = 2;
    CK(!McActWhy(MQ_TRAVEL, McRoomFind(1, 1)) && !McActWhy(MQ_PLACE_GO, 0), "in another world nobody dreams");
    // New Game Plus: the start clears all flags, a clear-data save does not bring its own back. Load and Quick Load bring the save's.
    Nightmare(), memcpy(dream, (void *)0x13D80A0, 0x140);
    Scene(), Flag(0x12D, 1), Flag(0x13B, 1), memcpy(awake, (void *)0x13D80A0, 0x140);
    for (k = 0; k < 2; ++k) {
        static BYTE none[0x140];
        Nightmare(), Loaded(k, awake, 1, 2);
        CK(Greys() == 0, "%s of a later save inside the nightmare: %d", k ? "Quick Load" : "Load", Greys());
        Loaded(k, dream, 1, 2);
        CK(Greys() == 3, "%s of a save from the nightmare: %d", k ? "Quick Load" : "Load", Greys());
        Loaded(k, awake, 2, 2);
        CK(Greys() == 0, "and forward again: %d", Greys());
        Loaded(0, none, 1, 2);
        CK(Greys() != 0 && McGoWhy(2, 1) && !strcmp(McGoWhy(2, 1), kAsleep), "New Game Plus: %d", Greys());
        Scene(), STAGE = 1, ROOM = 2;           // a journey waits while the save of the nightmare is loaded
        PHASE = 1;
        Press(MQ_TRAVEL, McRoomFind(2, 1));
        CK(g_mcQ.act == MQ_TRAVEL, "it waits");
        Loaded(k, dream, 1, 2);
        PHASE = 0;
        Run(8);
        CK(!g_mcQ.act && !w_rooms && ROOM == 2, "%s while it waits: %d rooms", k ? "Quick Load" : "Load", w_rooms);
    }
}
static void Two(void)
{
    Scene();
    Run(10);
    CK(BAR_STATE == 3, "hidden");
    Press(MQ_TRAVEL, McRoomFind(2, 2));
    Run(1.5);
    CK(ROOM == 2 && BAR_STATE == 3, "the first journey: 2:%d", ROOM);
    CK(InLog("menu: arrived in 2:2 after 0.") == 1, "the log of the first");
    Press(MQ_TRAVEL, McRoomFind(3, 1));
    Run(1.5);
    CK(STAGE == 3 && ROOM == 1 && w_rooms == 2, "the second, right after it: %d:%d", STAGE, ROOM);
    CK(InLog("menu: arrived in 3:1") == 1 && InLog("menu: started: the journey to ") == 2 && !InLog("dropped") && !InLog("ANOMALY"), "the log of both");
    CK(g_seenN == 0, "nothing is said when nothing waits ('%s')", g_mhSay);
}
// v3.88 MERGE: a rate and an After Shock level chosen, then a journey, in one opening: MfTick itself (menu.inc) first puts the two in force, then asks for the room
static void Together(void)
{
    int k, i;
    for (k = 0; k < 2; ++k) {
        Scene();
        w_before = 0, g_aiReady = 1, g_fpsSel = 0, g_aiLevel = 0;
        g_mhSt.st = MFS_OPEN, SUB = 1;
        for (i = 0; i < g_fps; ++i) Tick(0);
        MrSet(MO_FPS, 1.0f, 1), MrSet(MO(MOG_GP, GP_AI), 1.0f, 1);
        CK(MfRowsWait() == 2 && !g_fpsSel && !g_aiLevel, "both wait: %d (rate %d, After Shock %d)", MfRowsWait(), (int)g_fpsSel, (int)g_aiLevel);
        CK(McAct(MQ_TRAVEL, McRoomFind(k ? 3 : 2, k ? 1 : 2), 1) == 1, "the journey is taken");
        for (i = 0; i < 7 * g_fps; ++i) Tick(0);           // (the menu stays open longer than the 5 s of the queue)
        CK(g_mcQ.act == MQ_TRAVEL && !w_rooms, "it waits for the closing");
        MfStLeave(&g_mhSt);
        if (k) {                                           // v3.91.2 MTEXT: closed over a text of the game: its overlay stays 8 s, nothing comes into force under it
            for (i = 0; i < 8 * g_fps; ++i) w_ms += 1000.0 / g_fps, g_now = 100000 + (DWORD)w_ms, MfTick();
            CK(!MfOpen() && MfRowsWait() == 2 && !g_fpsSel && !g_aiLevel && g_mcQ.act == MQ_TRAVEL && !w_rooms, "all wait for the text: %d waiting, rate %d, queue %d", MfRowsWait(), (int)g_fpsSel, g_mcQ.act);
        }
        SUB = 0;
        for (i = 0; i < g_fps; ++i) {
            w_ms += 1000.0 / g_fps, g_now = 100000 + (DWORD)w_ms;
            Bar(0), World(), MfTick(), Look();
        }
        CK(!MfOpen() && !MfRowsWait() && g_fpsSel == 1 && g_aiLevel == 1, "in force after the closing: rate %d, After Shock %d", (int)g_fpsSel, (int)g_aiLevel);
        CK(w_rooms == 1 && ROOM == (k ? 1 : 2), "the journey: %d, in %d:%d", w_rooms, STAGE, ROOM);
        CK(!w_before, "the room was asked for before the settings were in force");
        g_fpsSel = 0, g_aiLevel = 0;
    }
}
int main(int argc, char **argv)
{
    int k;
    if (argc < 2 || strcmp(argv[1], "child")) {  // the parent: a child whose block 0x400000.. is taken before anything else can (as menurows_test.c)
        int tries;
        for (tries = 0; tries < 20; ++tries) {
            char exe[MAX_PATH], cmd[MAX_PATH + 32];
            STARTUPINFOA si = { sizeof si };
            PROCESS_INFORMATION pi;
            DWORD rc = 1;
            void *m;
            GetModuleFileNameA(NULL, exe, sizeof exe);
            sprintf_s(cmd, sizeof cmd, "\"%s\" child", exe);
            if (!CreateProcessA(exe, cmd, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi)) return printf("cannot start myself\n"), 1;
            m = VirtualAllocEx(pi.hProcess, (void *)0x400000, 0x1000000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
            if (!m) { TerminateProcess(pi.hProcess, 9); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); continue; }
            ResumeThread(pi.hThread);
            WaitForSingleObject(pi.hProcess, 120000);
            GetExitCodeProcess(pi.hProcess, &rc);
            CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
            return (int)rc;
        }
        return printf("the block at 0x400000 is not free\n"), 1;
    }
    memset((void *)0x401000, 0xC3, 0x1BE000);
    Jump(0x4FC830, WSecond), Jump(0x4F7220, WAsk), Jump(0x4F7180, WAsk0), Jump(0x4F72B0, WAskStage), Jump(0x52CDA0, WMove), Jump(0x514A90, WWake), Jump(0x52CF60, WSafe);
    Jump(0x516D20, WAdd), Jump(0x4F5900, WAdd2), Jump(0x4F57B0, WZero), Jump(0x4F5530, WOne);
    strcpy_s(g_iniPath, sizeof g_iniPath, "X:\\none\\SH4Refined.ini");
    strcpy_s(g_dir, sizeof g_dir, "X:\\none\\");   // no save file: nothing is copied
    g_iniFallback = 1, g_logLevel = 4;
    g_mhOn = 1, g_ncFlying = 1, g_extraTick = (void *)WZero;
    if (fopen_s(&g_log, "out\\queue_belt_test.log", "w+b") || !g_log) return printf("no log\n"), 1;
    g_now = 100000;
    MfRowsInit();
    for (k = 0; k < 4; ++k) {
        static const int fps[] = { 30, 60, 120, 180 };
        g_fps = fps[k];
        g_mcQLog = 0;
        Bars(1), Bars(0), Animation(), SceneStarts(), Pause(), Cynthia(), SameRoom(), Asleep(), Two(), Together();
        CK(!g_mcFault, "a fault");
    }
    printf("queue_belt_test: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
