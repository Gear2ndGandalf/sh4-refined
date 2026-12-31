// v3.111.0 EDITOR E5: native test of "Play it". It includes places_test.c (its image of the stock exe's data at its own addresses, the real
// places.inc and custom.inc, the packs) and puts a small game over it: rooms with enemies made from the stock scripts by the game's
// own rules (EnemySpawnGate 0x464F20, EnemyRecordWrite 0x465320, EnemyManagerSave 0x465410 as the decomp has them), in the game's own block 0xFCF010.
// Covers: 2000 random trials with and without a pack, ended at every step and in every way: tables, records, kill bits to the byte; the
// v3.113.0: new things (newthings_sim.h's rules, newthings.inc's own list functions): 2000 random games with saves, loads, room changes, deaths
// and faults at every step; the "taken" bits and those in the saves to the byte.
// saves made meanwhile; the enemies the game may wait for; thieves; refusals; failed writes. build: test\build_edplay_test.cmd
#define main places_main
#include "places_test.c"
#undef main
#include "../src/menucheat_sim.h"
#define EDY_TEST
#include "../src/edplay_fwd.h"
// ---- the dll's parts edplay.inc uses
static unsigned long g_tick = 1000;
#define GetTickCount() g_tick
static int g_half, g_hooks = 1, g_hard, g_now, g_menu, g_playas, g_hereOk = 1, g_copyOk = 1, g_asked, g_puts, g_copies;
static McPlace g_hereAt = { 2, 4, 1.0f, 2.0f, 3.0f, 0.5f }, g_putAt;
static char g_said[200];
typedef struct { unsigned id; int type, state, kill; float x; } GMon;
static int g_faultAt, g_faults;  // v3.113.0: the n-th call from here faults, once
static void GF(void) { if (g_faultAt > 0 && !--g_faultAt) ++g_faults, *(volatile int *)4 = 0; }
static unsigned char *GTook(void) { GF(); return (unsigned char *)At(0x1078618u); }
#define EDY_TOOK GTook()
#define Log(...) (GF(), (Log)(__VA_ARGS__))
static int EdyHalf(void) { GF(); return g_half; }
static int EdyHooksIn(void) { return g_hooks; }
static int EdyHard(void) { return g_hard; }
static int EdyNow(void) { GF(); return g_now; }
static void EdyAsk(int room) { GF(), g_asked = room; }
static void EdyPut(const McPlace *p) { GF(), ++g_puts, g_putAt = *p; }
static int g_asleep, g_view302, g_stays; static McPlace g_stayAt;  // v3.114.0 B1
static int EdyAsleep(void) { return g_asleep; }
static int EdyView302(void) { return g_view302; }
static void EdyStay(const McPlace *p) { GF(), g_stays += g_asked > 0, g_stayAt = *p; }
static unsigned EdyTaskId(const unsigned char *t) { return ((const GMon *)t)->id; }
static int EdyTaskState(const unsigned char *t) { return ((const GMon *)t)->state; }
static int PaPlaying(void) { return g_playas; }
static int MfOpen(void) { return g_menu; }
static void MfSay(const char *s) { strcpy_s(g_said, sizeof g_said, s); }
static int McSaveCopyOnce(void) { ++g_copies; return g_copyOk; }
static int McHerePlace(McPlace *p) { GF(); *p = g_hereAt; return g_hereOk; }
// ---- v3.120.0 GHOST: the game's Swords, the belt
static BYTE g_eps[18 * 0x40];
static int g_belt = 9, g_given, g_pinsOut, g_shown, g_endless;
#define EDY_PINS g_eps
static int EdySwordFree(void) { return g_endless; }
static void EdyBeltShow(void) { GF(), ++g_shown; }
static int EdySwordGive(void) { GF(); return g_belt > 0 ? --g_belt, ++g_given, 1 : 0; }
static void EdyPinOut(const unsigned char *pin, unsigned id) { GF(), g_pinsOut += *(const unsigned *)(pin + 0x30) == id, memset((void *)pin, 0, 0x40); }
#include "../src/edplay.inc"

// ================================================================ the small game
#define BLK At(0xFCF010u)
#define BN 0x1B90u
#define STAGE (*(int *)At(0xFD5A90u))
#define ROOM (*(int *)At(0xFD5A94u))
#define MSTAGE (*(int *)At(0xFD0BA4u))
typedef struct { int enemy, type, kill, waits, param; unsigned level, x; } GObj;
static int GRoom(int stage, int half, int room, GObj *o)  // the test's own walk; the number of objects, -1 = no such room
{
    unsigned p = RzScript(stage, half), w;
    int n = -1, in = 0;
    TEnemy e = { 0 };
    for (;; p += 4 * ((w >> 16) + 1)) {
        w = U(p);
        if (w == 0xF0F0F0F0u || (w & 0xFFFF) <= 1) {
            if (in && n > 0) o[n - 1].type = e.type, o[n - 1].waits = o[n - 1].enemy && Stays(&e);
            memset(&e, 0, sizeof e), e.stage = stage;
            if (w == 0xF0F0F0F0u) return n;
            if (!(w & 0xFFFF)) {
                in = (int)U(p + 4) == room;
                if (in) n = 0;
            } else if (in) memset(&o[n], 0, sizeof *o), o[n++].enemy = U(p + 4) == 2;
            continue;
        }
        if (!in || !n) continue;
        if (w == 0x00010007u) e.type = (int)U(p + 4);
        if (w == 0x0001000Bu) e.mode = (int)(U(p + 4) & 15), o[n - 1].param = (int)(U(p + 4) >> 12 & 15);
        if (w == 0x00010019u) e.flagN = (int)U(p + 4);
        if (w == 0x00010026u) e.flagB = (int)U(p + 4);
        if (w == 0x00010029u) e.shared = 1;
        if (w == 0x0001000Cu) o[n - 1].level = p + 4;
        if (w == 0x00040008u) o[n - 1].x = p + 4;
        if (w == 0x00010010u || w == 0x0001002Au) o[n - 1].kill = (int)U(p + 4);
    }
}
static GMon g_mon[128];
static int g_monN;
static BYTE g_pre[BN], g_b4[BN];  // the block right before the hook: at the trial's room, at every room
static BYTE *Rec(BYTE *b, int i) { return b + 0x80 + 0x50 * i; }
#define RID(r) (*(unsigned *)((r) + 0x20))
#define RTYPE(r) (*(short *)((r) + 0x24))
#define RSTATE(r) (*(short *)((r) + 0x26))
static BYTE *FindRec(BYTE *b, unsigned id)
{
    int i;
    for (i = 0; i < 64; ++i)
        if (RSTATE(Rec(b, i)) && RID(Rec(b, i)) == id) return Rec(b, i);
    return NULL;
}
static int GBase(int stage) { return stage == 2 ? 0x80 : stage == 3 ? 0x100 : stage == 4 ? 0x180 : stage == 5 ? 0x300 : stage == 6 ? 0x20 : stage == 7 ? 0x3C0 : stage == 8 ? 0x2C0 : 0; }
static int Killed(const BYTE *b, int stage, int kill) { const int k = GBase(stage) + kill; return kill > 0 && ((const DWORD *)b)[k / 32] >> (k & 31) & 1; }
static void SetKill(BYTE *b, int stage, int kill, int on)
{
    const int k = GBase(stage) + kill;
    if (kill > 0) ((DWORD *)b)[k / 32] = (((DWORD *)b)[k / 32] & ~(1u << (k & 31))) | (on ? 1u << (k & 31) : 0);
}
static BYTE *PutRec(BYTE *b, int slot, unsigned id, int type, int state, int stage, int room, float x)
{
    BYTE *r = Rec(b, slot);
    memset(r, 0, 0x50);
    *(float *)r = x, RID(r) = id, RTYPE(r) = (short)type, RSTATE(r) = (short)state, r[0x36] = (BYTE)stage, r[0x37] = (BYTE)room;
    return r;
}
static void GWriteRec(const BYTE *task)
{
    const GMon *m = (const GMon *)task;
    BYTE *r = FindRec(BLK, m->id);
    int i;
    if (r) memset(r, 0, 0x50);
    for (i = 0; i < 64 && RSTATE(Rec(BLK, i)); ++i) {}
    if (i < 64) PutRec(BLK, i, m->id, m->type, m->state, STAGE, ROOM, m->x);
}
static int PaIsMade(const BYTE *t) { (void)t; return 0; }
#define ENM_ID(t) EdyTaskId(t)
static int g_enmLogged[16];
static DWORD g_efSaveFn, g_efLoadFn;
typedef struct { int x; } EfKey;
static int g_efFault = 1, g_enmInstalled = 1, g_enmFail;
static void EfKeyOf(EfKey *k, const BYTE *p) { (void)p; k->x = 0; }
#include "out/edplay_slice.inc"
static int g_saveFault, g_saveCount;
static void __cdecl GMgrSave(void *dst)
{
    int i;
    BYTE *r;
    for (i = 0; i < g_monN; ++i) EnmSaveRecord((BYTE *)&g_mon[i], g_mon[i].type);
    if (g_saveFault) *(volatile int *)4 = 0;
    if (g_saveCount) ++*(unsigned *)(BLK + 0x1B88);  // (drops.inc's word may change inside a save)
    memcpy(dst, BLK, BN);
    for (i = 0; i < g_monN; ++i)
        while ((r = FindRec(BLK, g_mon[i].id)) != NULL) memset(r, 0, 0x50);
}
static void __cdecl GMgrLoad(void *src) { memcpy(BLK, src, BN), MSTAGE = -2; }
static void GExit(void)
{
    int i;
    for (i = 0; i < g_monN; ++i) GWriteRec((BYTE *)&g_mon[i]);
    g_monN = 0;
}
static void GBuild(int stage, int room)
{
    static GObj o[512];
    int i, n;
    STAGE = stage, ROOM = room;
    if (g_edyTab == EDY_ASKED && MSTAGE >= 0) memcpy(g_pre, BLK, BN);
    memcpy(g_b4, BLK, BN);
    EnmWrap(room);
    MSTAGE = stage;
    n = GRoom(stage, g_half, room, o);
    for (i = 0; i < n; ++i) {
        const unsigned id = (unsigned)stage << 24 | (unsigned)room << 16 | (unsigned)i | (g_half ? 0x80000000u : 0);
        BYTE *r;
        GMon *m = &g_mon[g_monN];
        if (!o[i].enemy || Killed(BLK, stage, o[i].kill) || !U(o[i].level)) continue;
        r = FindRec(BLK, id);
        if (r && ((signed char)r[0x36] != stage || r[0x37] != room)) continue;
        m->id = id, m->type = o[i].type, m->kill = o[i].kill, m->state = r ? RSTATE(r) : 1, m->x = r ? *(float *)r : F(o[i].x);
        if (r) memset(r, 0, 0x50);
        ++g_monN;
    }
}
static void GMove(int stage, int room) { GExit(), GBuild(stage, room); }
static GMon *Mon(unsigned id)
{
    int i;
    for (i = 0; i < g_monN; ++i)
        if (g_mon[i].id == id) return &g_mon[i];
    return NULL;
}

// ================================================================ helpers
static unsigned g_seed = 20261230;
static unsigned R(unsigned n) { g_seed = g_seed * 1664525u + 1013904223u; return (g_seed >> 8) % n; }
static BYTE g_base[DN], g_baseS[SN];
static void Base(void) { memcpy(g_base, At(DLO), DN), memcpy(g_baseS, At(SLO), SN); }  // the tables as the active pack wants them
static int SameBase(void) { return !memcmp(At(DLO), g_base, DN) && !memcmp(At(SLO), g_baseS, SN); }
static unsigned g_placeVa[20000], g_turnVa[8000];
static int g_placeN, g_turnN;
static EdsChange Ch(unsigned va, unsigned now)  // against the stock number, as E4 gives it
{
    EdsChange c = { 0 };
    const unsigned was = va < SLO + SN ? *(unsigned *)(g_stockS + (va - SLO)) : *(unsigned *)(g_stock + (va - DLO)), f = PlcField(g_m, va);
    c.va = va, c.len = 4, c.kind = (unsigned char)EdyKindOf(PLK_OF(f));
    memcpy(c.now, &now, 4), memcpy(c.old, &was, 4);
    return c;
}
static unsigned Fl(float x) { unsigned u; memcpy(&u, &x, 4); return u; }
static int Add(EdsChange *c, int n, EdsChange e)
{
    int i;
    if (!memcmp(e.now, e.old, 4)) return n;
    for (i = 0; i < n; ++i)
        if (c[i].va == e.va) return n;
    return c[n] = e, n + 1;
}
static int RandList(EdsChange *c)  // a good list
{
    int n = 0, k = 1 + (int)R(12), i, j;
    while (k-- > 0 || !n) {
        const unsigned what = R(6);
        if (what == 0) n = Add(c, n, Ch(g_placeVa[R(g_placeN)], Fl((float)R(9000) - 4500.0f)));
        else if (what == 1) n = Add(c, n, Ch(g_turnVa[R(g_turnN)], Fl((float)R(300) * 0.01f + 0.005f)));
        else if (what == 2) {
            i = (int)R(g_thereN);
            if (!g_en[i].stay) n = Add(c, n, Ch(g_there[i], 0));
        } else if (what == 3) n = Add(c, n, Ch(0x5B8D80u + 200 * R(34) + 40 * (1 + R(3)), Fl((float)R(5000) + 1.0f)));
        else if (what == 4) {
            const TItem *t = &g_item[R(g_itemN)];
            const unsigned item = 1 + R(5);
            for (j = 0, i = 0; i < n; ++i) j |= c[i].kind == EDS_ITEM;
            for (i = 0; i < g_itemN && !j; ++i)
                if (g_item[i].stage == t->stage && g_item[i].room == t->room && g_item[i].taken == t->taken) n = Add(c, n, Ch(g_item[i].va, item));
        } else {
            const TLock *l = &g_lock[R(g_lockN)];
            if (l->type == 3 || l->type == 4 || l->story) continue;
            for (j = 0, i = 0; i < n; ++i) j |= c[i].va >= l->va && c[i].va < l->va + 32;
            if (j) continue;
            if (R(2)) n = Add(c, n, Ch(l->va + 4, 4)), n = Add(c, n, Ch(l->va + 8, 0x618B40));
            else for (n = Add(c, n, Ch(l->va + 4, 5)), i = 2; i < 8; ++i) n = Add(c, n, Ch(l->va + 4 * i, 0));
        }
    }
    return n;
}
static int InGame(const EdsChange *c, int n)  // every change stands there
{
    int i;
    for (i = 0; i < n && !memcmp(At(c[i].va), c[i].now, 4); ++i) {}
    return i == n;
}
static void RandBlock(int stage, int room)
{
    static GObj o[512];
    int i, n = GRoom(stage, g_half, room, o), k;
    memset(BLK, 0, BN), MSTAGE = stage;
    for (i = 0; i < 32; ++i) ((DWORD *)BLK)[i] = R(0x1000000) & R(0x1000000);
    for (i = 0; i < 20; ++i) PutRec(BLK, (int)R(64), 0x02010000u + 0x100u * i, 0x0A, 1 + (int)R(12), 9, 1 + (int)R(30), (float)R(999));
    PutRec(BLK, 63, 0x090A0001u, 0x0A, 1, 9, room, 1.0f);  // (another world's room of the same number)
    for (i = 0; i < n; ++i)
        if (o[i].enemy && R(2)) {
            for (k = 0; k < 64 && RSTATE(Rec(BLK, k)); ++k) {}
            if (k < 40) PutRec(BLK, k, (unsigned)stage << 24 | room << 16 | i | (g_half ? 0x80000000u : 0), o[i].type, R(3) ? 1 : 0x0B, stage, room, (float)R(999));
        }
    for (i = 0; i < 64; ++i) {
        BYTE *d = BLK + 0x1480 + 0x14 * i;
        if (R(2)) *(float *)d = (float)R(99), *(float *)(d + 12) = 5.0f, d[0x10] = (BYTE)(R(2) ? stage : 1 + R(8)), d[0x11] = (BYTE)(R(2) ? room : 1 + R(20));
    }
    for (i = 0; i < 5; ++i) *(unsigned *)(BLK + 0x1980 + 8 * i) = 0x15 + R(20), *(unsigned *)(BLK + 0x1984 + 8 * i) = 0x05070000u + i;
    *(float *)(BLK + 0x1B80) = 1.25f;
}
static void Fresh(void)  // nothing of a trial, play runs
{
    g_edyTab = g_edyRec = g_edyLate = g_edy = 0, g_edyPinOn = g_edyShow = g_shown = 0, g_monN = 0, g_rzStack.depth = 0;
    *(int *)At(0x1236D4C) = 6, *(int *)At(0xFD5C20) = *(int *)At(0xFD5AA0) = *(int *)At(0xFD5AA4) = *(int *)At(0xFD5BB0) = 0, *(int *)At(0x10A1C34) = 0;
    *(float *)At(0x10A0F28) = 80.0f;
    g_hooks = g_now = g_hereOk = g_copyOk = 1, g_hard = g_menu = g_playas = g_asked = g_puts = 0, g_said[0] = 0, g_logLen = 0, g_logBuf[0] = 0;
}
static void Enter(int stage, int half, int room) { Fresh(), g_half = half, RandBlock(stage, room), GBuild(stage, room); }
static int Play(const EdsChange *c, int n)  // the whole way in
{
    if (!EdyStart(c, n, 0, STAGE, ROOM)) return 0;
    EdyTick();
    if (!g_asked) return 0;
    GMove(STAGE, g_asked), g_asked = 0;
    EdyTick();
    return g_edyTab == EDY_IN;
}
static BYTE g_img[BN];
static void Drop(unsigned id) { GMon *m = Mon(id); if (m) *m = g_mon[--g_monN]; }  // gone for good
#define SAME(a, b) (!memcmp(a, b, EDY_PART))
static int NoLifted(const BYTE *img, const BYTE *pre)  // no killed enemy of before is alive in the save
{
    int i;
    for (i = 0; i < 32; ++i)
        if (((const DWORD *)pre)[i] & ~((const DWORD *)img)[i]) return 0;
    return 1;
}

// ================================================================ the tests
static void TestWalk(void)
{
    static GObj o[512];
    static EdyRoomT t;
    int st, h, room, i, n, bad = 0, rooms = 0, foes = 0, raise = 0;
    for (st = 1; st < 13; ++st)
        for (h = 0; h < 2; ++h)
            for (room = 1; room < 100; ++room) {
                const int have = (n = GRoom(st, h, room, o)) >= 0;
                const int ok = EdyRoomWalk(PLC_MEM, RzScript(st, h), st, room, &t);
                if (ok != have) { ++bad; continue; }
                if (!ok) continue;
                ++rooms, bad += t.n != n;
                for (i = 0; i < n && i < t.n; ++i)
                    if (o[i].enemy) {
                        ++foes, raise += !o[i].waits;
                        bad += !t.o[i].enemy || t.o[i].type != o[i].type || t.o[i].kill != o[i].kill || t.o[i].waits != o[i].waits || t.o[i].param != o[i].param;
                    } else bad += t.o[i].enemy;
            }
    CHECK(!bad && rooms > 300 && foes > 700 && raise < foes, "every room's enemies as the test's own walk has them: %d rooms, %d enemies, %d may stand up, %d bad", rooms, foes, raise, bad);
}
enum { W_ROOM, W_SAME, W_STOP, W_PACK, W_LOAD, W_DEATH, W_TITLE, W_NEW, W_DLL, W_N };
static int GoNew(EdsChange *c, int n, int stage, int room);
static BYTE g_took0[0x1450];
static void TestRandomTrials(int withPack, int things)  // things 1: v3.113.0: + new things in the list; the enemies' block is as right as without
{
    static EdsChange c[2048];
    static const char *const way[W_N] = { "another room", "the same room", "EdyStop", "another pack", "a load", "death", "the title", "a new game", "the dll's end" };
    int t, i, n, bad = 0, done = 0, seen[W_N][5] = { 0 }, lifted = 0, saves = 0;
    Pack(withPack ? "Pack A" : ""), Base();
    CHECK(!withPack == !g_plcN, "the pack is %s", withPack ? "in" : "off");
    for (t = 0; t < 1000 && bad < 5; ++t) {
        const int step = (int)R(5), w = (int)R(W_N), e = (int)R(g_thereN);
        const int stage = g_en[e].stage < 2 ? 2 : g_en[e].stage, room = g_en[e].stage < 2 ? 4 : g_en[e].room;
        static BYTE saved[BN], keep[BN];
        int inRoom, ok;
        Enter(stage, (int)R(2), room);
        if (GRoom(stage, g_half, room, (GObj *)g_txt) < 0) continue;
        memcpy(saved, BLK, BN);
        n = RandList(c);
        for (i = 0; things && i < (int)sizeof g_took0; ++i) *At(0x1078618u + i) = (BYTE)R(256);
        memcpy(g_took0, At(0x1078618u), sizeof g_took0);
        ok = things ? GoNew(c, n, stage, room) : EdyStart(c, n, NULL, stage, room);
        if (!ok || !EdyOn() || !g_edy || !InGame(c, n)) { ++bad; CHECK(0, "trial %d: not started: %s | %s", t, EdyWhy(), g_logBuf); continue; }
        if (step >= 1) EdyTick(), bad += g_asked != room;
        if (step >= 2) GMove(stage, room), lifted += memcmp(g_pre, BLK, 128) != 0;
        if (step >= 3) EdyTick(), bad += g_puts != 1;
        if (step >= 2) {  // a save meanwhile: the block of before, and the running game is as it was
            for (i = 0; i < 64; ++i)  // the records of all other rooms stand to the byte while it runs
                if (RSTATE(Rec(g_pre, i)) && (Rec(g_pre, i)[0x36] != stage || Rec(g_pre, i)[0x37] != room) && memcmp(Rec(g_pre, i), Rec(BLK, i), 0x50))
                    ++bad, CHECK(0, "trial %d: a record of another room was touched", t);
            memcpy(keep, BLK, BN);
            EfMgrSave(g_img), ++saves;
            if (!SAME(g_img, g_pre) || memcmp(keep, BLK, BN) || !NoLifted(g_img, g_pre)) ++bad, CHECK(0, "trial %d: the save is not the room of before", t);
        }
        if (step >= 4) for (i = 0; i < g_monN; ++i) if (g_mon[i].state != 0x0B) g_mon[i].x += 77.0f;  // (they walk about)
        if (g_edyRec && R(2)) for (i = 0; i < 64; ++i) {  // blood of the trial, in new places and over this room's old ones
            BYTE *d = BLK + 0x1480 + 0x14 * i;
            if ((!d[0x10] && !g_pre[0x1480 + 0x14 * i + 0x10]) || (d[0x10] == stage && d[0x11] == room)) *(float *)d = 3.0f, *(float *)(d + 12) = 9.0f, d[0x10] = (BYTE)stage, d[0x11] = (BYTE)room;
        }
        inRoom = g_edyRec;
        ++seen[w][step];
        switch (w) {
        case W_ROOM: GMove(stage, room == 9 ? 10 : 9); break;
        case W_SAME: if (step == 0 || step == 1) { EdyStop(""), GMove(stage, room); break; } GMove(stage, room); break;
        case W_STOP: EdyStop("test"); if (!SameBase()) ++bad, CHECK(0, "trial %d: numbers left after a stop", t); GMove(stage, room == 9 ? 10 : 9); break;
        case W_PACK: Pack(withPack ? "" : "Pack A"); if (EdyOn()) ++bad, CHECK(0, "the trial outlives its pack"); Pack(withPack ? "Pack A" : ""); GMove(stage, room == 9 ? 10 : 9); break;
        case W_LOAD: EfMgrLoad(saved); if (memcmp(BLK, saved, BN) || !SameBase() || g_edy) ++bad, CHECK(0, "trial %d: a load is not clean", t); g_monN = 0, GBuild(stage, room); break;
        case W_DEATH: *(float *)At(0x10A0F28) = 0.0f; EdyTick(); if (!SameBase() || EdyOn()) ++bad, CHECK(0, "trial %d: death", t); GMove(stage, room == 9 ? 10 : 9); break;
        case W_TITLE: *(int *)At(0x1236D4C) = 3; EdyTick(); if (!SameBase() || EdyOn()) ++bad, CHECK(0, "trial %d: title", t); GMove(stage, room == 9 ? 10 : 9); break;
        case W_NEW: g_monN = 0, memset(BLK, 0, BN), MSTAGE = -1; GBuild(1, 1); if (memcmp(g_b4, BLK, BN)) ++bad, CHECK(0, "trial %d: the old game in the new one", t); break;
        case W_DLL: EdyEnd(), PlcEnd(); if (!Same(g_stock)) ++bad, CHECK(0, "trial %d: numbers left at the dll's end", t);
            if (inRoom && !SAME(BLK, g_pre)) ++bad, CHECK(0, "trial %d: the block at the dll's end", t);
            Fresh(), g_ntTrialOn = g_edyNt = 0, g_plcTrial = NULL, free(g_plcW), free(g_plcMap), g_plcW = NULL, g_plcMap = NULL, g_plcKey = 0, free(g_edyPack.w), free(g_edyPack.map), memset(&g_edyPack, 0, sizeof g_edyPack);
            Pack(""), Pack(withPack ? "Pack A" : ""); break;
        }
        ++done;
        if (memcmp(g_took0, At(0x1078618u), sizeof g_took0)) ++bad, CHECK(0, "trial %d (%s, step %d): the taken bits", t, way[w], step);
        if (!SameBase() || EdyOn() || g_edy || g_plcTrial) ++bad, CHECK(0, "trial %d (%s, step %d): the numbers are not the pack's: %s", t, way[w], step, g_logBuf);
        if ((w == W_ROOM || w == W_STOP || w == W_PACK || w == W_DEATH || w == W_TITLE || w == W_SAME) && inRoom) {
            static BYTE x[BN];  // the room was left: its enemies' records are the ones of before
            memcpy(x, BLK, BN);
            if (w == W_SAME) { GExit(); }
            else if (!SAME(x, g_pre)) {
                for (i = 0; i < (int)EDY_PART && x[i] == g_pre[i]; ++i) {}
                ++bad, CHECK(0, "trial %d (%s, step %d): the block differs from the one of before at %X", t, way[w], step, i);
            }
        }
        if ((w == W_ROOM || w == W_STOP) && !inRoom && memcmp(BLK, g_b4, BN)) ++bad, CHECK(0, "trial %d (%s, step %d): the block was touched without need", t, way[w], step);
    }
    for (n = i = 0; i < W_N * 5; ++i) n += seen[i / 5][i % 5] > 0;
    CHECK(!g_ntTrialOn && !g_edyTook.on && !bad && done > 900 && n == W_N * 5 && lifted > 100 && saves > 300, "%d random trials %s a pack%s: %d bad; %d of 45 ways and steps, %d with killed ones standing up, %d saves",
          done, withPack ? "over" : "without", things ? ", with new things" : "", bad, n, lifted, saves);
}
static int g_dogs[64];  // enemies that may stand up, by the room 2:4 .. : n
static unsigned Id(int stage, int room, int n) { return (unsigned)stage << 24 | room << 16 | n; }
static int FindFoe(int type, int waits, int *stage, int *room, int *n, int *kill, int param)  // the first of the first half; param -1 = any
{
    static GObj o[512];
    int st, r, i, k;
    for (st = 2; st < 9; ++st)
        for (r = 1; r < 64; ++r)
            for (k = GRoom(st, 0, r, o), i = 0; i < k; ++i)
                if (o[i].enemy && (!type || o[i].type == type) && o[i].waits == waits && (o[i].kill > 0 || type >= 0x0B) && (param < 0 || o[i].param == param))
                    return *stage = st, *room = r, *n = i, *kill = o[i].kill, 1;
    return 0;
}
static void Clean(int stage, int room) { Fresh(), g_half = 0, memset(BLK, 0, BN), MSTAGE = stage, GBuild(stage, room); }
static void TestRules(void)
{
    static EdsChange c[4];
    int st, rm, n, kill, i;
    unsigned id;
    GMon *m;
    BYTE *r;
    Pack(""), Base();
    c[0] = Ch(DOG, Fl(1234.0f));
    // a killed one stands for the trial, and is dead after it
    CHECK(FindFoe(0x0A, 0, &st, &rm, &n, &kill, -1), "a dog");
    id = Id(st, rm, n);
    Clean(st, rm), SetKill(BLK, st, kill, 1), SetKill(BLK, st, kill + 1, 1), Drop(id), GMove(st, rm);
    CHECK(!Mon(id), "dead before");
    CHECK(Play(c, 1) && Mon(id) && !Killed(BLK, st, kill), "it stands for the trial");
    CHECK(Has("1 killed enemy(ies) stand up") || Has("2 killed enemy(ies) stand up"), "said: %s", g_logBuf);
    Mon(id)->state = 0x0B;
    EfMgrSave(g_img);
    CHECK(Killed(g_img, st, kill) && !FindRec(g_img, id) && !Killed(BLK, st, kill) && Mon(id), "a save meanwhile: dead, no record; the trial goes on");
    EdyStop("x"), CHECK(Killed(BLK, st, kill) && !EdyOn() && g_edy, "the bit is back at once; the records wait");
    EfMgrSave(g_img), CHECK(Killed(g_img, st, kill) && !FindRec(g_img, id), "a save after the stop, still in the room");
    GMove(st, 9), CHECK(Killed(BLK, st, kill) && !FindRec(BLK, id) && !g_edy && Killed(BLK, st, kill + 1), "dead after it, no record of the trial");
    // alive before, killed in the trial: alive at its old place; a bit set for another room in the trial stays
    Clean(st, rm), GMove(st, rm), m = Mon(id), CHECK(m != NULL, "alive"), m->x = 42.0f;
    CHECK(Play(c, 1) && Mon(id) && Mon(id)->x != 42.0f, "in the trial it stands at the list's place, not at its own of before");
    Mon(id)->state = 0x0B, SetKill(BLK, st, kill, 1), SetKill(BLK, 8, 60, 1);
    GMove(st, 9), r = FindRec(BLK, id);
    CHECK(r && RSTATE(r) == 1 && *(float *)r == 42.0f && !Killed(BLK, st, kill) && Killed(BLK, 8, 60), "as before the trial; the bit of another world is the game's own");
    // the tail and a second trial in the same room
    Clean(st, rm), Mon(id)->x = 42.0f, CHECK(Play(c, 1), "one"), Mon(id)->x = 7.0f, EdyStop("editor");
    CHECK(Play(c, 1) && Mon(id)->x != 7.0f && Mon(id)->x != 42.0f, "a second trial"), GMove(st, 9);
    CHECK((r = FindRec(BLK, id)) != NULL && *(float *)r == 42.0f, "after two trials it is where it was before the first");
    // one from another room that came here goes home; one the game deleted there stays deleted
    Clean(st, rm), PutRec(BLK, 50, 0x02630001u, 0x0A, 1, st, 0x33, 5.0f), PutRec(BLK, 51, 0x02630002u, 0x0A, 1, st, 0x33, 6.0f);
    CHECK(Play(c, 1), "in"), memset(Rec(BLK, 50), 0, 0x50), memset(Rec(BLK, 51), 0, 0x50);
    g_mon[g_monN].id = 0x02630001u, g_mon[g_monN].type = 0x0A, g_mon[g_monN].state = 1, g_mon[g_monN].x = 9.0f, ++g_monN;
    EfMgrSave(g_img), r = FindRec(g_img, 0x02630001u), CHECK(r && r[0x37] == 0x33 && *(float *)r == 5.0f, "a visitor is at home in a save");
    GMove(st, 9), r = FindRec(BLK, 0x02630001u);
    CHECK(r && r[0x37] == 0x33 && *(float *)r == 5.0f && !FindRec(BLK, 0x02630002u), "a visitor goes home, what the game deleted stays deleted");
    // one of this room that went to another in the trial: once, where it was
    Clean(st, rm), Mon(id)->x = 42.0f, CHECK(Play(c, 1), "in"), i = (int)(Mon(id) - g_mon), PutRec(BLK, 60, id, 0x0A, 1, st, 0x33, 8.0f), g_mon[i] = g_mon[--g_monN];
    GMove(st, 9), r = FindRec(BLK, id), CHECK(r && r[0x37] == rm && *(float *)r == 42.0f, "one that left the room is back"), memset(r, 0, 0x50), CHECK(!FindRec(BLK, id), "and only once");
    // an enemy the game may wait for: dead stays dead
    CHECK(FindFoe(0, 1, &st, &rm, &n, &kill, -1), "an awaited one"), id = Id(st, rm, n);
    Clean(st, rm), SetKill(BLK, st, kill, 1), GMove(st, rm), CHECK(Play(c, 1) && !Mon(id) && Killed(BLK, st, kill), "an awaited one killed before does not stand up"), GMove(st, 9);
    Clean(st, rm), m = Mon(id), CHECK(m != NULL, "awaited, alive"), m->state = 0x0B, CHECK(Play(c, 1) && Mon(id) && Mon(id)->state == 0x0B, "its body lies there in the trial too");
    GMove(st, 9), CHECK((r = FindRec(BLK, id)) != NULL && RSTATE(r) == 0x0B, "and after it");
    Clean(st, rm), CHECK(Play(c, 1), "in"), Mon(id)->state = 0x0B, SetKill(BLK, st, kill, 1), EfMgrSave(g_img);
    CHECK((r = FindRec(g_img, id)) != NULL && RSTATE(r) == 0x0B && Killed(g_img, st, kill), "an awaited one killed in the trial is dead in a save");
    GMove(st, 9), CHECK((r = FindRec(BLK, id)) != NULL && RSTATE(r) == 0x0B && Killed(BLK, st, kill), "and stays dead");
    // a ghost under its Sword
    CHECK(FindFoe(0x0B, 0, &st, &rm, &n, &kill, -1) || FindFoe(0x0C, 0, &st, &rm, &n, &kill, -1), "a ghost"), id = Id(st, rm, n);
    Clean(st, rm), m = Mon(id), CHECK(m != NULL, "a ghost here"), m->state = 0x0B, m->x = 3.0f, CHECK(Play(c, 1) && Mon(id)->state == 0x0B && Mon(id)->x == 3.0f, "a pinned ghost stays pinned");
    Mon(id)->state = 1, EfMgrSave(g_img), CHECK(RSTATE(FindRec(g_img, id)) == 1, "its Sword pulled in the trial: up in a save");
    GMove(st, 9), CHECK(RSTATE(FindRec(BLK, id)) == 1, "and after it");
    Clean(st, rm), CHECK(Play(c, 1), "in"), Mon(id)->state = 0x0B, EfMgrSave(g_img), CHECK(RSTATE(FindRec(g_img, id)) == 0x0B, "pinned in the trial: in a save");
    GMove(st, 9), CHECK(RSTATE(FindRec(BLK, id)) == 0x0B, "and after it");
    Clean(st, rm), Mon(id)->x = 3.0f, CHECK(Play(c, 1), "in"), Mon(id)->x = 4.0f, GMove(st, 9), CHECK(*(float *)FindRec(BLK, id) == 3.0f, "a free ghost is where it was");
    // the kill bits of every world
    for (i = 2; i <= 8; ++i) {
        static GObj o[512];
        int k, got = 0;
        for (rm = 1; rm < 64 && !got; ++rm)
            for (k = GRoom(i, 0, rm, o), n = 0; n < k && !got; ++n)
                if (o[n].enemy && !o[n].waits && o[n].kill > 0) {
                    got = 1, id = Id(i, rm, n);
                    Clean(i, rm), SetKill(BLK, i, o[n].kill, 1), Drop(id), GMove(i, rm);
                    CHECK(!Mon(id) && Play(c, 1) && Mon(id), "world %d: a killed one stands up", i), GMove(i, 62), CHECK(Killed(BLK, i, o[n].kill), "world %d: and is dead again", i);
                }
        CHECK(got, "world %d has one", i);
    }
    // a thief
    CHECK(FindFoe(7, 0, &st, &rm, &n, &kill, -1), "a Gum Head"), id = Id(st, rm, n);
    Clean(st, rm), *(unsigned *)(BLK + 0x1980) = 0x1E, *(unsigned *)(BLK + 0x1984) = 0x05070001u, CHECK(Play(c, 1), "in");
    *(unsigned *)(BLK + 0x1988) = 0x16, *(unsigned *)(BLK + 0x198C) = id;
    EfMgrSave(g_img), CHECK(*(unsigned *)(g_img + 0x1A80) == 0x16 && !*(unsigned *)(g_img + 0x1988) && *(unsigned *)(BLK + 0x1988) == 0x16, "what a thief took is on the list of lost items in a save");
    GMove(st, 9), CHECK(*(unsigned *)(BLK + 0x1A80) == 0x16 && !*(unsigned *)(BLK + 0x1988) && *(unsigned *)(BLK + 0x1980) == 0x1E, "and after the trial; an older thief keeps his");
    for (i = 1; i <= 5; ++i) {
        static const int gift[6] = { 0, 0x19, 0x21, 0x23, 0x27, 0x29 };
        if (!FindFoe(7, 0, &st, &rm, &n, &kill, i)) continue;
        Clean(st, rm), CHECK(Play(c, 1), "in"), *(unsigned *)(BLK + 0x1980) = gift[i], *(unsigned *)(BLK + 0x1984) = Id(st, rm, n);
        GMove(st, 9), CHECK(!*(unsigned *)(BLK + 0x1A80) && !*(unsigned *)(BLK + 0x1980), "the game's own weapon in a Gum Head's hand is no lost item");
        g_dogs[0]++;
    }
    CHECK(g_dogs[0] > 0, "a Gum Head with a weapon of the game's own");
}
static void TestAround(void)
{
    static EdsChange c[8];
    const char *why;
    int i;
    Pack(""), Base();
    c[0] = Ch(DOG, Fl(1234.0f)), c[1] = Ch(0x5B8D80u + 200 * 3 + 40, Fl(77.0f));
    // when not
#define NOT(set, text) do { Clean(2, 4); set; why = ""; CHECK(EdyWhyNot(&why) && !strcmp(why, text) && !EdyStart(c, 2, 0, 2, 4) && !strcmp(EdyWhy(), text) && SameBase() && !EdyOn(), "not now: %s (%s)", text, why); } while (0)
    Clean(2, 4), CHECK(!EdyWhyNot(&why) && !why[0], "may: %s", why);
    NOT((STAGE = 1, g_asleep = 1), kEdyWhy[EDW_302]);
    NOT((STAGE = 1, g_asleep = 0, g_view302 = 1), kEdyWhy[EDW_MOMENT]);
    g_asleep = g_view302 = 0;
    NOT(*(int *)At(0x1236D4C) = 3, kEdyWhy[EDW_MOMENT]);
    NOT(g_hard = 1, kEdyWhy[EDW_MOMENT]);
    NOT(g_playas = 1, kEdyWhy[EDW_PLAYAS]);
    NOT(g_hooks = 0, kEdyWhy[EDW_GUARD]);
    NOT(g_rzStack.depth = 1, kEdyWhy[EDW_MOMENT]);
    NOT(MSTAGE = -2, kEdyWhy[EDW_MOMENT]);
    Clean(2, 4), CHECK(!EdyStart(c, 0, 0, 2, 4) && !strcmp(EdyWhy(), kEdyWhy[EDW_EMPTY]), "nothing to try");
    CHECK(!EdyStart(c, 2, 0, 2, 5) && !strcmp(EdyWhy(), kEdyWhy[EDW_MOMENT]) && SameBase(), "another room than the one she is in");
    g_copyOk = 0, CHECK(!EdyStart(c, 2, 0, 2, 4) && SameBase() && !strcmp(EdyWhy(), kEdyWhy[EDW_COPY]), "no copy of the save: no trial");
    Clean(2, 4), CHECK(EdyStart(c, 2, 0, 2, 4), "in"), why = "", CHECK(EdyWhyNot(&why) && !strcmp(why, kEdyWhy[EDW_ONE]) && !EdyStart(c, 1, 0, 2, 4) && InGame(c, 2), "no second one while one runs");
    EdyStop(NULL), CHECK(SameBase() && !g_edy, "stopped before the room came");
    // v3.114.0 B1: Room 302: the drink of the living room; asked for when no look runs, he stays where he stood, nobody is put a second time
    {
        const TItem *t = NULL;
        for (i = 0; i < g_itemN && !t; ++i)
            if (g_item[i].stage == 1 && g_item[i].room == 1 && !g_item[i].half) t = &g_item[i];
        CHECK(t != NULL, "a plain pickup of 302");
        c[2] = Ch(t->va, 10);
        for (i = 0; i < g_itemN; ++i)
            if (g_item[i].stage == 1 && g_item[i].room == 1 && g_item[i].half && g_item[i].taken == t->taken) c[3] = Ch(g_item[i].va, 10);
        Clean(1, 1), g_stays = 0, CHECK(EdyStart(c + 2, 2, 0, 1, 1) && InGame(c + 2, 2), "302: in: %s", EdyWhy());
        g_view302 = 1, EdyTick(), CHECK(!g_asked && !g_stays && EdyOn(), "302: it waits while he looks through the window"), g_view302 = 0;
        EdyTick(), CHECK(g_asked == 1 && g_stays == 1 && !memcmp(&g_stayAt, &g_hereAt, sizeof g_stayAt), "302: the same room, the same place, after the request");
        GMove(1, 1), EdyTick(), CHECK(g_edyTab == EDY_IN && !g_puts && !strcmp(g_said, kEdyIn), "302: it stands; no second put");
        GMove(1, 2), CHECK(!EdyOn() && SameBase(), "302: the bedroom ends it");
        Clean(1, 1), g_stays = 0, g_hereOk = 0, CHECK(Play(c + 2, 2) && !g_stays && !g_puts, "302: no good place: as the game has it"), GMove(1, 2);
        Clean(2, 4), g_stays = 0, CHECK(Play(c, 2) && !g_stays && g_puts == 1, "elsewhere as before"), GMove(2, 9);
    }
    // the clocks
    Clean(2, 4), g_now = 0, EdyStart(c, 2, 0, 2, 4), g_menu = 1;
    for (i = 0; i < 20; ++i) g_tick += 1000, EdyTick();
    CHECK(EdyOn() && !g_asked, "it waits while the menu is open");
    g_menu = 0, g_tick += 4000, EdyTick(), CHECK(EdyOn() && !g_asked, "four seconds");
    g_tick += 2000, EdyTick(), CHECK(!EdyOn() && SameBase() && !g_edy && !strcmp(g_said, "Not right now"), "no moment came: all back, said");
    Clean(2, 4), EdyStart(c, 2, 0, 2, 4), EdyTick(), CHECK(g_asked == 4, "asked"), g_asked = 0, g_tick += 20000, EdyTick(), CHECK(EdyOn() && !g_asked, "asked once");
    g_tick += 11000, EdyTick(), CHECK(!EdyOn() && SameBase() && !g_edy, "the room did not come: all back");
    Clean(2, 4), g_now = 0, EdyStart(c, 2, 0, 2, 4), ROOM = 5, g_now = 1, EdyTick(), CHECK(!EdyOn() && !g_asked && SameBase(), "she is elsewhere before it was asked: not asked");
    // her place: once, when play stands
    Clean(2, 4), EdyStart(c, 2, 0, 2, 4), EdyTick(), GMove(2, 4), *(int *)At(0xFD5C20) = 3, EdyTick(), CHECK(!g_puts, "not while the door is on");
    *(int *)At(0xFD5C20) = 0, EdyTick(), EdyTick(), CHECK(g_puts == 1 && !memcmp(&g_putAt, &g_hereAt, sizeof g_putAt) && !strcmp(g_said, kEdyIn), "her place, once; said"), GMove(2, 9);
    Clean(2, 4), g_hereOk = 0, CHECK(Play(c, 2) && !g_puts, "no good place: she stays at the door"), GMove(2, 9);
    // the room again without being asked: the trial ends
    Clean(2, 4), CHECK(Play(c, 2), "in"), GMove(2, 4), CHECK(!EdyOn() && SameBase() && !g_edy, "the same room again ends it");
    // while a room is being built
    Clean(2, 4), CHECK(Play(c, 2), "in"), g_rzStack.depth = 1, EdyStop("x"), CHECK(!EdyOn() && InGame(c, 2) && g_edy, "while a room is built the numbers wait");
    CHECK(EdyWhyNot(NULL), "and no new trial"), EdyTick(), CHECK(InGame(c, 2), "still"), g_rzStack.depth = 0, CHECK(EdyWhyNot(NULL) && EdyOn() == 0, "not before they are gone"), EdyTick(), CHECK(SameBase(), "then they go"), GMove(2, 9), CHECK(!g_edy, "all");
    // death and the title while it runs
    Clean(2, 4), CHECK(Play(c, 2), "in"), *(int *)At(0xFD5BB0) = 1, EdyTick(), CHECK(!EdyOn() && SameBase(), "game over"), GMove(2, 9);
    Clean(2, 4), CHECK(Play(c, 2), "in"), *(int *)At(0x10A1C34) = 0x0A, EdyTick(), CHECK(!EdyOn() && SameBase(), "dying"), GMove(2, 9);
    // a fault in the game's own save: the running game is as it was
    {
        static BYTE keep[BN];
        int got = 0;
        Clean(2, 4), CHECK(Play(c, 2), "in"), memcpy(keep, BLK, BN), g_saveFault = 1;
        __try { EfMgrSave(g_img); } __except (EXCEPTION_EXECUTE_HANDLER) { got = 1; }
        g_saveFault = 0, CHECK(got && !memcmp(keep, BLK, BN) && !g_edySaving, "a fault inside a save"), GMove(2, 9);
    }
    // the Tremers' size and Refined's own word behind the block's part
    Clean(2, 4), *(unsigned *)(BLK + 0x1B88) = 5, CHECK(Play(c, 2), "in"), *(unsigned *)(BLK + 0x1B88) = 6, g_saveCount = 1, EfMgrSave(g_img), g_saveCount = 0, CHECK(*(unsigned *)(BLK + 0x1B88) == 7, "Refined's own word is not turned back"), GMove(2, 9);
    // the Randomizer and Supply Drops see it as a pack
    Clean(2, 4), CHECK(Play(c, 2) && PlcHolds(DOG) && g_rzWas == PlcWas, "held as a pack's"), GMove(2, 9), CHECK(!PlcHolds(DOG) && !g_rzWas, "and no longer");
}
static void TestPackAndTrial(void)
{
    static EdsChange c[8];
    unsigned stay = 0, lock = 0;
    char s[1200];
    int i, k;
    const unsigned hp = 0x5B8D80u + 200 * 3 + 40;
    for (i = 0; i < g_thereN; ++i) if (g_en[i].stay) stay = g_there[i];
    for (i = 0; i < g_lockN; ++i) if (g_lock[i].type == 0 && !g_lock[i].story && !U(g_lock[i].va + 8 + 4 * 5)) lock = g_lock[i].va;
    CHECK(stay && lock, "one that must stay, a lock");
    Pack("");
    // the pack: the dog's x and z, its turn, an enemy's health and speed, a lock
    s[0] = 0, strcat_s(s, sizeof s, Ln(hp, 50.0f, F(hp))), strcat_s(s, sizeof s, Ln(hp + 12, 2.0f * F(hp + 12), F(hp + 12)));
    strcat_s(s, sizeof s, LnU(lock + 4, 4)), strcat_s(s, sizeof s, LnU(lock + 8, 0x618B40));
    strcat_s(s, sizeof s, Ln(DOG, 11.0f, -200.0f)), strcat_s(s, sizeof s, Ln(DOG + 8, 33.0f, 900.0f)), strcat_s(s, sizeof s, Ln(DOG + 20, 1.5f, F(DOG + 20)));
    Text(s), Save(A1), Pack("Pack A"), Base();
    CHECK(g_plcN == 7 && F(DOG) == 11.0f && F(hp) == 50.0f && U(lock + 4) == 4, "the pack is in: %s", g_logBuf);
    // the trial names only what differs from the game's own numbers
    c[0] = Ch(DOG, Fl(22.0f)), c[1] = Ch(hp + 20, Fl(0.0f)), c[2] = Ch(lock + 4, 5);
    for (i = 3, k = 2; k < 8; ++k) i = Add(c, i, Ch(lock + 4 * k, 0));
    Clean(2, 4), CHECK(Play(c, i), "over the pack: %s %s", EdyWhy(), g_logBuf);
    CHECK(F(DOG) == 22.0f && F(DOG + 8) == 900.0f && F(DOG + 20) == *(float *)(g_stock + (DOG + 20 - DLO)), "v3.117.0: the thing is the trial's: also the pack's turn goes");
    CHECK(F(hp) == *(float *)(g_stockS + (hp - SLO)) && F(hp + 20) == 0.0f && F(hp + 12) == *(float *)(g_stockS + (hp + 12 - SLO)), "v3.117.0: a kind of enemy is one thing too");
    CHECK(U(lock + 4) == 5 && U(lock + 8) == 0, "a lock row of the trial is a whole one");
    CHECK(Has("(7 number(s) stood), as one list"), "one line: %s", g_logBuf);
    // read again with the same pack: it stays; with another: it ends, and that one is in
    g_logLen = 0, Pack("Pack A"), CHECK(EdyOn() && F(DOG) == 22.0f && !Has("places:"), "the same pack read again: the trial stays: %s", g_logBuf);
    Text(Ln(DOG, 60.0f, -200.0f)), Save(B1), Pack("Pack B"), CHECK(!EdyOn() && F(DOG) == 60.0f && F(hp) == *(float *)(g_stockS + (hp - SLO)) && Has("the trial has ended") && Has("Pack B"), "another pack: %s", g_logBuf);
    GMove(2, 9), Pack("Pack A"), CHECK(SameBase(), "the first one again");
    // back to the game's own number over a pack's: old = now
    c[0] = Ch(DOG, Fl(-200.0f)), c[1] = Ch(DOG + 8, Fl(900.0f)), Clean(2, 4), CHECK(Play(c, 2) && F(DOG) == -200.0f && F(DOG + 8) == 900.0f && F(hp) == 50.0f, "the game's own place over a pack's"), GMove(2, 9), CHECK(SameBase(), "back");
    // refused: not one byte, the pack stands
    Clean(2, 4), c[0] = Ch(DOG, Fl(5.0f)), c[1] = Ch(stay, 0), c[1].kind = EDS_GONE, CHECK(!EdyStart(c, 2, 0, 2, 4) && !strcmp(EdyWhy(), kEdyWhy[EDW_REFUSED]) && SameBase() && !g_edy && g_plcN == 7 && !g_plcTrial && Has(kPlcWhy[PLC_WAITS]), "refused: %s", g_logBuf);
    c[1] = Ch(DOG, Fl(6.0f)), CHECK(!EdyStart(c, 2, 0, 2, 4) && SameBase() && !g_edy, "twice the same");
    c[1] = Ch(lock + 4, 3), CHECK(!EdyStart(c, 2, 0, 2, 4) && SameBase() && !g_edy, "half a lock");
    // a page that cannot be written: at every number of the way in
    c[0] = Ch(DOG, Fl(5.0f)), c[1] = Ch(hp, Fl(9.0f)), c[2] = Ch(hp + 20, Fl(1.0f));
    for (i = 1; i < 12; ++i) {
        int ok;
        Clean(2, 4), g_pokes = 0, g_pokeFailAt = i, ok = EdyStart(c, 3, 0, 2, 4), g_pokeFailAt = 0;
        if (ok) EdyStop("x");
        CHECK((ok || !strcmp(EdyWhy(), kEdyWhy[EDW_WRITE])) && SameBase() && !g_edy && g_plcN == 7, "write %d fails: %d, all back (%d numbers)", i, ok, g_plcN);
    }
    // one number of the way back fails once: it is tried again with the pack's
    Clean(2, 4), CHECK(Play(c, 1), "in"), g_pokes = 0, g_pokeFailAt = 1, EdyStop("x"), g_pokeFailAt = 0, CHECK(SameBase() && g_plcN == 7, "tried again: %s", g_logBuf), GMove(2, 9);
    // the pack took an enemy out, the trial lets it stand there again
    for (i = 0; i < g_thereN && g_en[i].stay; ++i) {}
    Text(LnU(g_there[i], 0)), Save(B1), Pack("Pack B"), CHECK(PlcOut(g_there[i]), "out by the pack: %s", g_logBuf);
    {
        EdsChange e = Ch(g_there[i], 0x1F);
        Clean(2, 4), CHECK(Play(&e, 1) && U(g_there[i]) == 0x1F && !PlcOut(g_there[i]), "there again in the trial: %s", EdyWhy()), GMove(2, 9), CHECK(PlcOut(g_there[i]) && !U(g_there[i]), "out again");
    }
    Pack("Pack A"), CHECK(SameBase(), "pack A again");
    // the pack cannot be put back: its files are read again
    Clean(2, 4), CHECK(Play(c, 1), "in"), g_pokes = 0, g_pokeFailAt = 3, g_cuRescanAsk = 0, EdyStop("x"), g_pokeFailAt = 0;
    CHECK(Has("ANOMALY") && !g_plcN && g_cuRescanAsk == 1 && !g_plcKey, "the pack is asked for again: %s", g_logBuf);
    GMove(2, 9), Pack("Pack A"), CHECK(SameBase() && g_plcN == 7, "and is in again");
}
// ================================================================ v3.117.0 PACKS: several mods: the trial is to the byte what the save gives
static void On(const char *names)  // the mods that are on, first wins, "A|B|C": [Content] Pack is missing and load_order.txt names them (the old soft cut), "-" before the rest
{
    static const char *const all[4] = { "Pack A", "Pack B", "Pack C", "Own" };
    char t[400] = "", *p, *next = NULL;
    int i;
    char l[200];
    strcpy_s(l, sizeof l, names);
    for (p = strtok_s(l, "|", &next); p; p = strtok_s(NULL, "|", &next)) strcat_s(t, sizeof t, p), strcat_s(t, sizeof t, "\r\n");
    for (i = 0; i < 4; ++i) if (!strstr(names, all[i])) strcat_s(t, sizeof t, "-"), strcat_s(t, sizeof t, all[i]), strcat_s(t, sizeof t, "\r\n");
    strcpy_s(g_txt, sizeof g_txt, t), g_txtN = (unsigned)strlen(t), Save("SH4Refined\\custom\\load_order.txt");
    Pack(NULL);
}
static void Lists(const char *mod, const EdsChange *c, int n)  // its two files, as a save writes them; n 0: none
{
    static const char *const f[2] = { "1 places", "2 more" };
    EdsPack p;
    char rel[200];
    int i;
    CHECK(!EdsBuild(&p, c, n, g_exeN, g_exeH, mod, "", ""), "built");
    for (i = 0; i < 2; ++i) {
        sprintf_s(rel, sizeof rel, "SH4Refined\\custom\\%s\\places\\%s.patch.txt", mod, f[i]);
        if (!n || !p.f[i].len) { Del(rel); continue; }
        memcpy(g_txt, p.f[i].b, g_txtN = p.f[i].len), Save(rel);
    }
    EdsFree(&p);
}
static int Other(const EdsChange *from, int n, EdsChange *out)  // another mod's say on some of the same things
{
    static const unsigned char kItem[9] = { 1, 2, 3, 4, 5, 8, 9, 10, 11 };
    const int gone = R(2), item = R(2), lock = R(2), by = 1 + (int)R(8);
    int i, j, k = 0;
    for (i = 0; i < n; ++i) {
        EdsChange c = from[i];
        if (c.kind == EDS_GONE ? !gone : c.kind == EDS_ITEM ? !item : c.kind == EDS_LOCK ? !lock : R(3) == 0) continue;
        if (c.kind == EDS_PLACE) c = Ch(c.va, Fl((float)R(9000) - 4500.0f));
        if (c.kind == EDS_TURN) c = Ch(c.va, Fl((float)R(300) * 0.01f + 0.005f));
        if (c.kind == EDS_STAT && R(2)) memcpy(c.now, c.old, 4);
        if (c.kind == EDS_ITEM) { for (j = 0; j < 9 && kItem[j] != c.now[0]; ++j) {} c.now[0] = kItem[(j + by) % 9]; }
        out[k++] = c;
    }
    return k;
}
static void TestSeveral(void)
{
    static EdsChange pool[2048], m[4][2048], c[2048];
    static BYTE d[DN], st[SN];
    static PlcWord w[4096];
    static const char *const name[4] = { "Pack A", "Pack B", "Pack C", "Own" };
    static const char *const order[6] = { "Pack A|Own|Pack B|Pack C", "Own|Pack A|Pack B|Pack C", "Pack B|Pack C|Own|Pack A", "Pack C|Pack B|Pack A|Own", "Pack A|Pack B|Pack C", "Pack C|Pack A" };
    int t, i, k, n, np, nm[4], bad = 0, lost = 0, back = 0, done = 0, second = 0;
    char o[200];
    Mk("SH4Refined\\custom\\Pack C\\places"), Mk("SH4Refined\\custom\\Own\\places"), Del(A2);
    // by hand: A holds the dog's place, the own mod its turn and an enemy, B the dog and that enemy too
    {
        const unsigned hp = 0x5B8D80u + 200 * 3 + 40;
        Del(A1), Del(B1), On(""), CHECK(Same(g_stock), "nothing on: %s", g_logBuf);
        m[0][0] = Ch(DOG, Fl(11.0f)), Lists("Pack A", m[0], 1);
        m[3][0] = Ch(DOG + 20, Fl(1.5f)), m[3][1] = Ch(hp, Fl(50.0f)), Lists("Own", m[3], 2);
        m[1][0] = Ch(DOG, Fl(33.0f)), m[1][1] = Ch(hp + 20, Fl(0.0f)), Lists("Pack B", m[1], 2), Lists("Pack C", c, 0);
        On("Pack A|Own|Pack B"), Base();
        CHECK(F(DOG) == 11.0f && F(DOG + 20) != 1.5f && F(hp) == 50.0f && F(hp + 20) != 0.0f && g_plcModN == 3 && g_plcLostN == 3, "the first has the dog, the own one the enemy: %d %d %s", g_plcModN, g_plcLostN, g_logBuf);
        n = PlcWordsOf(PlcModOf("own"), w, 4096), CHECK(n == 2 && w[0].va == hp && !w[0].out && w[1].va == DOG + 20 && w[1].out && w[1].was == *(unsigned *)(g_stock + (DOG + 20 - DLO)), "all of the own mod's words, and nothing of another: %d", n);
        c[0] = m[3][0], Clean(2, 4), CHECK(EdyStart(c, 1, "Own", 2, 4), "the enemy given back: %s", EdyWhy());
        CHECK(F(DOG) == *(float *)(g_stock + (DOG - DLO)) && F(DOG + 20) == 1.5f, "the dog is the list's: also its place is not A's");
        CHECK(F(hp) == *(float *)(g_stockS + (hp - SLO)) && F(hp + 20) == 0.0f, "what only the own mod kept out comes in: B's number of that enemy");
        for (k = i = 0; i < g_plcN; ++i) k += g_plcW[i].mod == PLC_NOMOD && !g_plcW[i].out;
        CHECK(g_plcN == 2 && k == 2 && PlcHolder(g_plcMap, DOG) == PLC_NOMOD + 1 && g_plcLostN == 3 && g_plcModN == 3, "the words of a trial are no mod's; the lists of the mods wait: %d %d", g_plcN, k);
        EdyStop("x"), CHECK(SameBase() && PlcWordsOf(1, w, 4096) == 2 && PlcHolder(g_plcMap, DOG) == 1 && PlcHolder(g_plcMap, hp) == 2, "all as before");
        Clean(2, 4), CHECK(!EdyStart(c, 0, NULL, 2, 4) && !strcmp(EdyWhy(), kEdyWhy[EDW_EMPTY]), "nothing of its own: nothing to try");
        Clean(2, 4), CHECK(EdyStart(c, 0, "Own", 2, 4) && F(DOG) == 11.0f && F(hp + 20) == 0.0f && F(hp) != 50.0f, "the own mod emptied: only the others'"), EdyStop("x"), CHECK(SameBase(), "back");
        Clean(2, 4), CHECK(!EdyStart(c, 0, "Pack C", 2, 4), "a mod that is not on");
    }
    for (t = 0; t < 400 && bad < 5; ++t) {
        const char *const ord = order[R(6)];
        const int on = strstr(ord, "Own") != NULL;
        np = RandList(pool);
        for (i = 0; i < 4; ++i) nm[i] = Other(pool, np, m[i]), Lists(name[i], m[i], nm[i]);
        On(ord), Base();
        if (Has(": refused, nothing")) { ++bad, CHECK(0, "%d: %s", t, g_logBuf); continue; }
        lost += g_plcLostN > 0;
        if (on && nm[3]) {  // nothing of the own mod is lost, wherever it stands
            n = PlcWordsOf(PlcModOf("Own"), w, 4096);
            for (i = k = 0; i < n; ++i) { int j; second += w[i].out; for (j = 0; j < nm[3] && m[3][j].va != w[i].va; ++j) {} k += j < nm[3] && !memcmp(m[3][j].now, &w[i].now, 4) && !memcmp(m[3][j].old, &w[i].was, 4); }
            if (n != nm[3] || k != n) ++bad, CHECK(0, "%d: the own mod has %d words, %d came, %d right", t, nm[3], n, k);
        }
        n = Other(pool, np, c), Clean(2, 4);
        if (!EdyStart(c, n, on ? "Own" : NULL, 2, 4)) {
            if (n && strcmp(EdyWhy(), kEdyWhy[EDW_EMPTY])) ++bad, CHECK(0, "%d: not started: %s %s", t, EdyWhy(), g_logBuf);
            continue;
        }
        memcpy(d, At(DLO), DN), memcpy(st, At(SLO), SN), ++done;
        EdyStop("x");
        if (!SameBase()) ++bad, CHECK(0, "%d: not as before", t);
        Lists("Own", c, n), sprintf_s(o, sizeof o, "Own|%s", !strncmp(ord, "Own|", 4) ? ord + 4 : ord);
        {   // the same order without the own mod behind it
            char *q = strstr(o + 3, "|Own");
            if (q) memmove(q, q + 4, strlen(q + 4) + 1);
        }
        On(o);
        if (Has(": refused, nothing")) { ++bad, CHECK(0, "%d: after the save: %s", t, g_logBuf); continue; }
        back += g_plcLostN > 0;
        if (memcmp(d, At(DLO), DN) || memcmp(st, At(SLO), SN)) {
            for (i = 0; i < (int)DN && d[i] == At(DLO)[i]; ++i) {}
            ++bad, CHECK(0, "%d (%s): the trial is not what the save gives, first at %X", t, ord, DLO + i);
        }
    }
    CHECK(!bad && done > 300 && lost > 200 && back > 200 && second > 200, "%d trials against their saves: %d bad; %d times a mod kept another's words out, %d after the save, %d words of the own mod not in force", done, bad, lost, back, second);
    for (i = 0; i < 4; ++i) Lists(name[i], c, 0);
    Del("SH4Refined\\custom\\load_order.txt"), Pack("");
}
// ================================================================ v3.113.0: new things
#define TKN At(0x1078618u)
#define TN NTH_BLOCK_BYTES
static BYTE g_want[TN];  // the "taken" bits as they should be: the test's own book
typedef struct { BYTE enemy[BN], taken[TN]; int stage, room, half, ok; } GSave;
static struct { NthThing t; int lives; } g_new[32];  // the loaded room's
static int g_newN, g_newFrom, g_newTouched;  // from: 0 none, 1 the pack, 2 a trial (its leftovers count for nobody)
static void NewOut(void) { g_newN = 0, g_newFrom = 0; }
static void NewBuild(void)  // what newthings.inc does at a room load (NtBeforeC, NtAfterC)
{
    const NthList *const l = NtList();
    int i;
    g_newN = 0, g_newFrom = NtOff() ? 0 : g_ntTrialOn ? 2 : l->id ? 1 : 0;
    if (STAGE < 2 || STAGE > 8 || !g_newFrom) { g_newFrom = 0; return; }
    if (g_newFrom == 1) NthBlockSync(TKN, TN, l->id), NthBlockSync(g_want, TN, l->id);
    for (i = 0; i < l->n; ++i)
        if (l->t[i].world == STAGE && l->t[i].room == ROOM && !NthBitTest(TKN, TN, l->t[i].sort, STAGE, ROOM, l->t[i].slot)) g_new[g_newN].t = l->t[i], g_new[g_newN++].lives = 1;
}
static void NBuild(int stage, int room) { GBuild(stage, room), NewBuild(); }
static void NMove(int stage, int room) { GExit(), NBuild(stage, room); }
static int NewIs(int sort, int slot)  // 1 = it lives / lies here
{
    int i;
    for (i = 0; i < g_newN; ++i)
        if (g_new[i].t.sort == sort && g_new[i].t.slot == slot) return g_new[i].lives;
    return 0;
}
static void NewEnd(int i)  // killed (NtTickC's rule) or taken (the game sets its bit itself)
{
    const NthThing *const t = &g_new[i].t;
    if (!g_new[i].lives) return;
    g_new[i].lives = 0;
    if (t->sort == NTH_ENEMY && (g_newFrom == 2 ? !g_ntTrialOn : !NthMarkIs(TKN, TN, g_ntPack.id))) return;
    NthBitSet(TKN, TN, t->sort, t->world, t->room, t->slot);
    if (g_newFrom == 1) NthBitSet(g_want, TN, t->sort, t->world, t->room, t->slot);
    ++g_newTouched;
}
static void NewEndOf(int sort, int slot)
{
    int i;
    for (i = 0; i < g_newN; ++i)
        if (g_new[i].t.sort == sort && g_new[i].t.slot == slot) NewEnd(i);
}
static void StockTake(int stage, int room, int bit)  // a bit of the game's own in the same 8 bytes: 0..30, 39..41, 50..63
{
    const int b = bit < 31 ? bit : bit < 34 ? bit + 8 : bit + 16, at = (stage * 50 + room) * 8 + b / 8;
    TKN[at] |= 1 << b % 8, g_want[at] |= 1 << b % 8;
}
static int NSave(GSave *s, int hook)  // SaveSnapshotBuild 0x4FC0E0: the enemies' block, the "taken" bits, the pickups' records (PpSave)
{
    s->ok = 0, s->stage = STAGE, s->room = ROOM, s->half = g_half;
    __try {
        EfMgrSave(s->enemy);
        memcpy(s->taken, TKN, TN);
        s->ok = 1;
        if (hook) SlPpSave();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return s->ok;
}
static void NLoad(const GSave *s)  // SaveSnapshotApply 0x4FC5B0: the "taken" bits come BEFORE the enemies' block
{
    memcpy(TKN, s->taken, TN), memcpy(g_want, s->taken, TN);
    EfMgrLoad((void *)s->enemy);
}
static NthThing Thing(int sort, int world, int room, int slot, int what)
{
    NthThing t;
    memset(&t, 0, sizeof t);
    t.sort = (unsigned char)sort, t.world = (unsigned char)world, t.room = (unsigned char)room, t.slot = (unsigned char)slot;
    if (sort == NTH_ITEM) t.item = (unsigned char)what;
    else t.type = (unsigned char)(what >> 8), t.look = (unsigned char)what;
    t.x = 10, t.y = 20, t.z = 30, t.turn = 90;
    return t;
}
static int GoodThing(const NthThing *t) { int v[10]; NthValues(t, v); return NthJudge(t->sort, v) == NTH_OK; }
static void PutT(NthList *l, NthThing t)
{
    int i;
    for (i = 0; i < l->n; ++i)
        if (!NthCompare(&l->t[i], &t) || (NthIsGhost(&t) && NthIsGhost(&l->t[i]) && l->t[i].room == t.room && l->t[i].slot == t.slot)) return;
    if (NthNamedTwin(l->t, l->n, &t) >= 0) return;  // v3.121.0 NAMED
    if (l->n < NTH_MAX && GoodThing(&t)) l->t[l->n++] = t;
}
static void RandThings(NthList *l, int stage, int room, int here, int away)
{
    int i;
    memset(l, 0, sizeof *l);
    for (i = 0; i < here + away; ++i) {
        const int sort = R(2) ? NTH_ENEMY : NTH_ITEM, k = (int)R(NTH_KINDS);
        PutT(l, Thing(sort, i < here ? stage : 2 + R(7), i < here ? room : 1 + R(40), 1 + R(8), sort == NTH_ITEM ? kNthItems[R(NTH_ITEMS)].item : EDN_WHAT_OF(kNthKinds[k].type, kNthKinds[k].look)));
    }
}
static int Words(EdsChange *c, int n, const NthList *l)  // as EdcOut gives them: at the end
{
    int i, k;
    for (i = 0; i < l->n; ++i)
        for (k = 0; k < EDN_NUMS; ++k) {
            const unsigned v = EdnValue(&l->t[i], k);
            if (!v) continue;
            memset(&c[n], 0, sizeof c[n]);
            c[n].va = EdnVa(l->t[i].sort, l->t[i].world, l->t[i].room, l->t[i].slot, k), c[n].len = 4, c[n].kind = EDS_NEW, memcpy(c[n].now, &v, 4), ++n;
        }
    return n;
}
static void NClean(int stage, int room)
{
    g_faultAt = 0, g_ntTrialOn = 0, g_ntOff = 0, g_edyNt = 0, memset(&g_edyTook, 0, sizeof g_edyTook);
    memset(TKN, 0, TN), memset(g_want, 0, TN);
    Clean(stage, room), NewBuild();
}
static int NPlay(const EdsChange *c, int n, int whole, const NthList *l)
{
    if (!EdyStartNew(c, n, whole ? "Own" : NULL, l, STAGE, ROOM)) return 0;
    EdyTick();
    if (!g_asked) return 0;
    NMove(STAGE, g_asked), g_asked = 0;
    EdyTick();
    return g_edyTab == EDY_IN;
}
static int GoNew(EdsChange *c, int n, int stage, int room)
{
    static NthList l;
    RandThings(&l, stage, room, 1 + (int)R(9), (int)R(9));
    return EdyStartNew(c, Words(c, n, &l), 0, &l, stage, room);
}
#define TOOKOK() (!memcmp(TKN, g_want, TN))
static EdsChange g_nc[2048];
static void TestNewRules(void)
{
    static NthList mine, pack, l;
    static EdsChange out[2048];
    int n, i, k, e;
    memset(&mine, 0, sizeof mine), memset(&pack, 0, sizeof pack), memset(&g_ntPack, 0, sizeof g_ntPack);
    Pack(""), Base();
    // the invented words are cut off, wherever they stand; nothing else is
    g_nc[0] = Ch(DOG, Fl(1234.0f)), PutT(&mine, Thing(NTH_ITEM, 2, 4, 1, 9)), PutT(&mine, Thing(NTH_ENEMY, 2, 9, 2, EDN_DEF_ENEMY));
    CHECK(mine.n >= 1 && mine.t[0].sort == NTH_ITEM, "a pickup in 2:4");
    n = Words(g_nc, 1, &mine), g_nc[n++] = Ch(DOG + 8, Fl(55.0f));
    CHECK(n > 6 && EdyCut(g_nc, n, out) == 2 && !memcmp(&out[0], &g_nc[0], sizeof out[0]) && !memcmp(&out[1], &g_nc[n - 1], sizeof out[0]), "cut: %d words", n);
    // with their list: a trial; the game's words only are written, the list is newthings.inc's
    NClean(2, 4);
    CHECK(NPlay(g_nc, n, 0, &mine) && F(DOG) == 1234.0f && F(DOG + 8) == 55.0f && g_ntTrialOn && NtList()->n == mine.n && NewIs(NTH_ITEM, 1) && g_newFrom == 2, "a trial with new things: %s | %s", EdyWhy(), g_logBuf);
    CHECK(Has("the trial's list has"), "said");
    EdyStop("x"), CHECK(!g_ntTrialOn && !NtList()->n && SameBase() && !g_edyNt, "ended: the pack's list again, at once"), NMove(2, 9), CHECK(!g_edy && !g_newFrom, "all");
    // without their list, or with an empty one: refused, nothing changed
    NClean(2, 4), CHECK(!EdyStart(g_nc, n, 0, 2, 4) && !strcmp(EdyWhy(), kEdyWhy[EDW_REFUSED]) && SameBase() && !g_edy && !g_ntTrialOn && Has("without their list"), "words without the list: %s", g_logBuf);
    memset(&l, 0, sizeof l), CHECK(!EdyStartNew(g_nc, n, 0, &l, 2, 4) && !strcmp(EdyWhy(), kEdyWhy[EDW_REFUSED]) && SameBase() && !g_edy, "words and an empty list");
    // only new things: a trial too; nothing at all: none
    NClean(2, 4), CHECK(NPlay(g_nc + 1, n - 2, 0, &mine) && g_ntTrialOn && SameBase(), "only new things: %s", EdyWhy()), NMove(2, 9), CHECK(!g_ntTrialOn && !g_edy, "left");
    NClean(2, 4), CHECK(!EdyStartNew(g_nc, 0, 0, &l, 2, 4) && !strcmp(EdyWhy(), kEdyWhy[EDW_EMPTY]), "nothing");
    CHECK(!EdyStartNew(NULL, 0, 0, &mine, 2, 4) && !strcmp(EdyWhy(), kEdyWhy[EDW_EMPTY]) && !EdyStartNew(g_nc, -1, 0, &mine, 2, 4), "no list of words at all");
    // an empty list and no pack's things: as v3.112.0
    for (i = 0; i < 2; ++i) {
        NClean(2, 4), memset(TKN, 0xFF, TN), CHECK((i ? EdyStartNew(g_nc, 1, 0, &l, 2, 4) : EdyStart(g_nc, 1, 0, 2, 4)) && !g_edyNt && !g_ntTrialOn, "an empty list"), EdyTick(), NMove(2, 4);
        CHECK(EdyOn() && !g_edyTook.on && !Has("new thing"), "nothing of new things runs");
        for (k = 0; k < (int)TN && TKN[k] == 0xFF; ++k) {}
        CHECK(k == (int)TN, "not one bit touched"), NMove(2, 9), memset(TKN, 0, TN);
    }
    // the pack's own: whole 0 they stay (the editor's hold in the same slot), whole 1 the editor's list is all
    pack.id = 0xABCD0001u, PutT(&pack, Thing(NTH_ITEM, 2, 4, 1, 1)), PutT(&pack, Thing(NTH_ITEM, 2, 4, 2, 2)), PutT(&pack, Thing(NTH_ITEM, 2, 9, 1, 3)), CHECK(pack.n == 3, "a pack");
    e = mine.n;
    CHECK(EdyThings(&mine) && EdyThings(&pack) && e == mine.n && !EdyThingsSame(&mine, &pack) && EdyThingsSame(&pack, &pack), "both are good lists");
    g_ntPack = pack, l.n = 0;
    NClean(2, 4), CHECK(NewIs(NTH_ITEM, 1) && NPlay(g_nc, 1, 1, &l) && g_ntTrialOn && !NewIs(NTH_ITEM, 1) && !NewIs(NTH_ITEM, 2), "whole and empty: the pack's are not there"), NMove(2, 4), CHECK(NewIs(NTH_ITEM, 1) && !g_edy && TOOKOK(), "after it they are");
    NClean(2, 4), CHECK(NPlay(g_nc, 0, 1, &l) && !NewIs(NTH_ITEM, 1), "nothing but that: a trial: %s", EdyWhy()), NMove(2, 9);
    NClean(2, 4), CHECK(!EdyStartNew(g_nc, 0, 0, &pack, 2, 4) && !strcmp(EdyWhy(), kEdyWhy[EDW_EMPTY]), "the ones that stand already, and nothing else: nothing would change");
    NClean(2, 4), CHECK(NPlay(g_nc, 1, 0, &pack) && NewIs(NTH_ITEM, 1) && NewIs(NTH_ITEM, 2) && g_newFrom == 2 && Has("has 3 new thing(s)") && !Has("are not there"), "no new things of the list's own: those of the mod that is on are there"), NMove(2, 9);
    // v3.117.0: only one mod's: with some of the list's own the pack's are not there, not even in a free slot, and nothing of them is lost afterwards
    NClean(2, 4), CHECK(NPlay(g_nc, 1, 0, &mine) && NewIs(NTH_ITEM, 1) && !NewIs(NTH_ITEM, 2) && NtList()->n == mine.n && Has("are not there"), "its own alone"), NMove(2, 4), CHECK(NewIs(NTH_ITEM, 2) && NtList()->n == 3 && TOOKOK(), "after it the mod's again");
    // 256 of mine and the pack's: this room's are all in
    memset(&mine, 0, sizeof mine);
    for (i = 0; i < 20000 && mine.n < NTH_MAX; ++i) PutT(&mine, Thing(NTH_ITEM, 2 + R(7), 10 + R(30), 1 + R(8), 9));
    CHECK(mine.n == NTH_MAX, "a full list: %d", mine.n), CHECK(EdyThings(&mine), "full");
    // refused: a bad one, twice the same slot, too many
    memset(&mine, 0, sizeof mine), PutT(&mine, Thing(NTH_ITEM, 2, 4, 1, 9)), mine.t[1] = mine.t[0], mine.n = 2, NClean(2, 4);
    CHECK(!EdyStartNew(g_nc, 1, 0, &mine, 2, 4) && !strcmp(EdyWhy(), kEdyWhy[EDW_REFUSED]) && SameBase() && !g_edy && !g_ntTrialOn, "twice the same slot");
    mine.t[1].slot = 9, CHECK(!EdyStartNew(g_nc, 1, 0, &mine, 2, 4) && !g_edy, "a bad slot"), mine.n = 1;
    {
        static struct { NthList l; NthThing more[2]; } big;
        memset(&big, 0, sizeof big);
        for (i = 0; i < 20000 && big.l.n < NTH_MAX; ++i) PutT(&big.l, Thing(NTH_ITEM, 2 + R(7), 10 + R(30), 1 + R(8), 9));
        *(&big.l.t[0] + NTH_MAX) = Thing(NTH_ITEM, 2, 4, 1, 9), big.l.n = NTH_MAX + 1, CHECK(!EdyStartNew(g_nc, 1, 0, &big.l, 2, 4) && !g_edy, "too many");
    }
    // new things are off after a fault: the other changes can be tried
    NClean(2, 4), g_ntOff = 1, CHECK(!EdyStartNew(g_nc, 0, 0, &mine, 2, 4) && !strcmp(EdyWhy(), kEdyWhy[EDW_NEWOFF]) && !g_edy, "off, and nothing else to try");
    CHECK(NPlay(g_nc, 1, 0, &mine) && !g_ntTrialOn && !g_edyNt && F(DOG) == 1234.0f && Has("off for this session"), "off: a trial without them"), NMove(2, 9), g_ntOff = 0;
    // a refusal after it: no write of the numbers, the pack's list stays
    out[0] = Ch(0x5B8D80u + 200 * 3 + 40, Fl(9.0f));
    NClean(2, 4), g_pokes = 0, g_pokeFailAt = 1, k = EdyStartNew(out, 1, 0, &mine, 2, 4), g_pokeFailAt = 0;
    CHECK(!k && !g_ntTrialOn && !g_edyNt && NtList()->n == pack.n && SameBase(), "a write that fails: %d %d %d %d | %s", k, g_ntTrialOn, NtList()->n, SameBase(), g_logBuf);
    memset(&g_ntPack, 0, sizeof g_ntPack);
}
static void TestNewSaves(void)
{
    static NthList mine;
    static GSave s, s2;
    int i, foe = 0, room;
    memset(&mine, 0, sizeof mine), memset(&g_ntPack, 0, sizeof g_ntPack), Pack(""), Base();
    for (room = 4; room < 40 && !foe; ++room) {  // a room with both
        mine.n = 0, PutT(&mine, Thing(NTH_ENEMY, 2, room, 3, EDN_DEF_ENEMY)), PutT(&mine, Thing(NTH_ITEM, 2, room, 5, 9));
        foe = mine.n == 2 && GRoom(2, 0, room, (GObj *)g_txt) >= 0 ? room : 0;
    }
    CHECK(foe, "a room for both"), room = foe;
#define BIT(b, sort, slot) NthBitTest(b, TN, sort, 2, room, slot)
#define PRE(sort, slot) (NthBitSet(TKN, TN, sort, 2, room, slot), NthBitSet(g_want, TN, sort, 2, room, slot))
    for (i = 0; i < 2; ++i) {  // 0: PpSave is in; 1: the next tick
        NClean(2, room), NthMarkPut(TKN, TN, 77), NthMarkPut(g_want, TN, 77), PRE(NTH_ENEMY, 3), PRE(NTH_ITEM, 8), StockTake(2, room, 30), StockTake(2, room, 31), StockTake(2, room, 33), StockTake(2, room, 34);
        CHECK(NPlay(NULL, 0, 0, &mine) == 0 && NPlay(g_nc, 0, 0, &mine) && NewIs(NTH_ENEMY, 3) && NewIs(NTH_ITEM, 5) && !BIT(TKN, NTH_ITEM, 8), "a killed one stands for the trial: %s", EdyWhy());
        CHECK(NthMarkIs(TKN, TN, 77), "another pack's mark stays");
        NewEndOf(NTH_ITEM, 5), StockTake(2, room, 5);
        CHECK(NSave(&s, !i) && !memcmp(s.taken, g_want, TN) && BIT(s.taken, NTH_ENEMY, 3) && !BIT(s.taken, NTH_ITEM, 5), "the save: as before the trial, with the game's own pickup of now");
        CHECK(BIT(TKN, NTH_ITEM, 5) == !i && BIT(TKN, NTH_ENEMY, 3) == i, "the trial's bits: again with PpSave, not yet without it");
        if (i) {
            NewEndOf(NTH_ENEMY, 3);  // (before the tick)
            CHECK(NSave(&s2, 0) && !memcmp(s2.taken, g_want, TN), "a second save before the tick");
            EdyTick();
            CHECK(BIT(TKN, NTH_ITEM, 5) && !BIT(TKN, NTH_ITEM, 8), "the tick: the trial's again");
        } else NewEndOf(NTH_ENEMY, 3), CHECK(BIT(TKN, NTH_ENEMY, 3), "killed again");
        EdyStop("x"), CHECK(TOOKOK() && g_edyTook.on, "stopped: as before, at once");
        CHECK(NSave(&s, 1) && !memcmp(s.taken, g_want, TN), "a save after the stop");
        NMove(2, room == 9 ? 10 : 9), CHECK(TOOKOK() && !g_edyTook.on && !g_edy, "left: as before");
    }
    // set between the save and the tick: still set for the trial
    NClean(2, room), CHECK(NPlay(g_nc, 0, 0, &mine) && NSave(&s, 0), "in"), NewEndOf(NTH_ITEM, 5), EdyTick(), CHECK(BIT(TKN, NTH_ITEM, 5), "taken before the tick stays taken in the trial"), NMove(2, 9), CHECK(TOOKOK(), "and not after it");
    // stopped between the save and the tick: the tick brings nothing back
    NClean(2, room), CHECK(NPlay(g_nc, 0, 0, &mine), "in"), NewEndOf(NTH_ITEM, 5), NSave(&s, 0), EdyStop("x"), EdyTick(), CHECK(TOOKOK(), "stopped before the tick"), NMove(2, 9), CHECK(TOOKOK(), "left");
    // what the trial left behind, taken after the stop, then a second trial of the same room
    NClean(2, room), CHECK(NPlay(g_nc, 0, 0, &mine), "in"), EdyStop("editor"), NewEndOf(NTH_ITEM, 5), CHECK(BIT(TKN, NTH_ITEM, 5), "the game set its bit");
    CHECK(NSave(&s, 1) && !memcmp(s.taken, g_want, TN), "it is in no save");
    CHECK(EdyStartNew(g_nc, 0, 0, &mine, 2, room), "a second trial"), NewEndOf(NTH_ENEMY, 3), CHECK(BIT(TKN, NTH_ENEMY, 3), "a leftover killed while the room is asked for");
    EdyTick(), NMove(2, room), CHECK(g_edyTab == EDY_IN && NewIs(NTH_ITEM, 5) && NewIs(NTH_ENEMY, 3), "all stand again"), NMove(2, 9), CHECK(TOOKOK(), "after two trials: as before the first");
    // a load: the loaded game's bits are not touched (they come before the enemies' block)
    NClean(2, room), PRE(NTH_ITEM, 1), NSave(&s, 1), PRE(NTH_ITEM, 2), PRE(NTH_ENEMY, 3), CHECK(NPlay(g_nc, 0, 0, &mine), "in"), NewEndOf(NTH_ITEM, 5);
    NLoad(&s), CHECK(TOOKOK() && !memcmp(TKN, s.taken, TN) && !g_edy && !g_ntTrialOn && !g_edyTook.on, "the loaded game's bits stand"), g_monN = 0, NewOut(), EdyTick(), NBuild(2, room), CHECK(TOOKOK(), "and after its room load");
    // a save of the trial, loaded: before the trial
    NClean(2, room), PRE(NTH_ENEMY, 3), CHECK(NPlay(g_nc, 0, 0, &mine), "in"), NewEndOf(NTH_ITEM, 5), NSave(&s, 1), NLoad(&s), CHECK(BIT(TKN, NTH_ENEMY, 3) && !BIT(TKN, NTH_ITEM, 5), "a save of the trial"), g_monN = 0, NewOut(), NBuild(2, room), CHECK(TOOKOK(), "clean");
    // a new game: nothing of the old one; also when a tick comes first
    for (i = 0; i < 2; ++i) {
        NClean(2, room), PRE(NTH_ENEMY, 3), CHECK(NPlay(g_nc, 0, 0, &mine) && NSave(&s, 0), "in"), g_monN = 0, NewOut(), memset(BLK, 0, BN), MSTAGE = -1, memset(TKN, 0, TN), memset(g_want, 0, TN);
        if (i) EdyTick(), CHECK(TOOKOK(), "a tick before its first room"), *(int *)At(0x1236D4C) = 3, EdyTick(), CHECK(TOOKOK(), "the title");
        NBuild(1, 1), CHECK(TOOKOK() && !g_edy && !g_ntTrialOn, "a new game");
    }
    // the dll's end, also between a save and the tick
    for (i = 0; i < 2; ++i) NClean(2, room), PRE(NTH_ENEMY, 3), CHECK(NPlay(g_nc, 0, 0, &mine) && !TOOKOK(), "in"), NewEndOf(NTH_ITEM, 5), i ? NSave(&s, 0) : 0, EdyEnd(), CHECK(TOOKOK(), "the dll's end"), EdyStop("test"), Fresh();
    // the fault guard, at the trial's own room load
    for (i = 1; i < 12; ++i) {
        NClean(2, room), PRE(NTH_ENEMY, 3), PRE(NTH_ITEM, 5), CHECK(EdyStartNew(g_nc, 0, 0, &mine, 2, room), "start"), EdyTick();
        g_faults = 0, g_faultAt = i, NMove(2, room), g_faultAt = 0;
        if (g_faults) CHECK(!EdyOn() && !g_ntTrialOn && !g_edyTook.on && TOOKOK() && !NewIs(NTH_ENEMY, 3), "call %d of the room load faults: no trial, as before", i);
        else CHECK(i > 3 && g_edyTab == EDY_IN, "no fault at call %d", i);
        NMove(2, 9), CHECK(TOOKOK() && !g_edy, "clean");
    }
}
enum { A_START, A_TICK, A_SAVE, A_ROOM, A_SAME, A_BACK, A_LOAD, A_DEATH, A_STOP, A_TITLE, A_KILL, A_TAKE, A_STOCK, A_NEW, A_DLL, A_N };
static void TestNewRandom(void)
{
    static NthList mine;
    static GSave sv[3];
    static int seen[A_N][5], saves[5], faultsAt[A_N];
    int t, i, bad = 0, trials = 0, steps = 0, faulted = 0, imgs = 0, withBits = 0, all = 0;
    static BYTE keep[8];
    Pack(""), Base(), g_newTouched = 0;
    for (t = 0; t < 2000 || (trials < 2000 && t < 6000); ++t) {
        const int e = (int)R(g_thereN), stage = g_en[e].stage < 2 ? 2 : g_en[e].stage, room = g_en[e].stage < 2 ? 4 : g_en[e].room;
        int ops = 6 + (int)R(26), n;
        if (bad >= 5) break;
        g_half = (int)R(2);
        if (GRoom(stage, g_half, room, (GObj *)g_txt) < 0) continue;
        i = g_half, memset(&g_ntPack, 0, sizeof g_ntPack);
        if (R(3)) RandThings(&g_ntPack, stage, room, (int)R(8), (int)R(20)), g_ntPack.id = 0x1000u + R(3);
        Fresh(), g_faultAt = 0, g_ntTrialOn = g_ntOff = g_edyNt = 0, memset(&g_edyTook, 0, sizeof g_edyTook), g_half = i, RandBlock(stage, room);
        for (i = 0; i < (int)TN; ++i) TKN[i] = (BYTE)(R(256) & R(256));
        memset(TKN + TN - 8, 0, 8);
        if (R(4)) NthMarkPut(TKN, TN, R(3) ? 0x1000u + R(3) : 0x7777u);
        memcpy(g_want, TKN, TN);
        NBuild(stage, room), NSave(&sv[0], 1), sv[1] = sv[0], sv[2] = sv[0];
        while (ops-- > 0 && bad < 5) {
            int a = (int)R(A_N), w = g_edyTab == EDY_IN ? 3 : g_edyTab == EDY_ASKED ? (g_edyGo ? 2 : 1) : g_edyRec ? 4 : 0, hook = (int)R(2), was;
            if ((a == A_NEW || a == A_DLL || a == A_TITLE) && R(3)) a = A_START;
            if (w && !R(6)) a = A_SAVE;
            if (w == 0 && R(2)) a = A_START;
            if (w == 1 && R(2)) a = A_TICK;
            if (w == 2 && R(2)) a = A_SAME;
            g_faults = 0, was = g_edyTook.on && !g_edyTook.out, memcpy(keep, TKN + g_edyTook.at, 8);
            if (!R(5)) g_faultAt = 1 + (int)R(8);
            ++steps, ++seen[a][w];
            switch (a) {
            case A_START:
                RandThings(&mine, STAGE, ROOM, 1 + (int)R(9), (int)R(6)), n = R(2) ? RandList(g_nc) : 0, n = Words(g_nc, n, &mine), i = 0;
                if (STAGE < 2) { g_faultAt = 0; break; }
                __try { i = EdyStartNew(g_nc, n, g_ntPack.n && !R(3) ? "Own" : NULL, &mine, STAGE, ROOM); } __except (EXCEPTION_EXECUTE_HANDLER) { i = -1; }
                if (i == 1) ++trials;
                if (!i && !w && !g_faults && mine.n) ++bad, CHECK(0, "game %d: a trial was not started: %s | %s", t, EdyWhy(), g_logBuf);
                break;
            case A_TICK: EdyTick(); break;
            case A_SAVE:
                i = (int)R(3);
                if (NSave(&sv[i], hook)) {
                    ++imgs, ++saves[w];
                    if (memcmp(sv[i].taken, g_want, TN)) ++bad, CHECK(0, "game %d, step %d: the save's bits are not those of before", t, w);
                    if (hook && !g_faults && was && memcmp(keep, TKN + g_edyTook.at, 8)) ++bad, CHECK(0, "game %d, step %d: a save changed the trial's bits", t, w);
                } else sv[i] = sv[(i + 1) % 3];
                break;
            case A_ROOM: NMove(stage, ROOM == 9 ? 10 : 9); break;
            case A_SAME: NMove(STAGE, ROOM), g_asked = 0; break;
            case A_BACK: NMove(stage, room); break;
            case A_DEATH: *(float *)At(0x10A0F28) = 0.0f, EdyTick(); if (EdyOn() || !(g_edyRec || TOOKOK())) ++bad, CHECK(0, "game %d: death", t); *(float *)At(0x10A0F28) = 80.0f;  // then Continue
            case A_LOAD:
                i = (int)R(3), NLoad(&sv[i]), g_monN = 0, NewOut();
                if (!TOOKOK() || g_edy || g_ntTrialOn) ++bad, CHECK(0, "game %d, step %d: a load is not clean", t, w);
                if (R(2)) EdyTick();
                g_half = sv[i].half, g_faultAt = 0, NBuild(sv[i].stage, sv[i].room);
                break;
            case A_STOP: EdyStop("test"); if (!TOOKOK() && !w) ++bad, CHECK(0, "game %d: a stop without a trial", t); if (w == 3 && !TOOKOK()) ++bad, CHECK(0, "game %d: the bits of a stopped trial", t); break;
            case A_TITLE: *(int *)At(0x1236D4C) = 1 + (int)R(3), EdyTick(), *(int *)At(0x1236D4C) = 6; if (EdyOn()) ++bad, CHECK(0, "game %d: the title", t); break;
            case A_KILL: case A_TAKE: g_faultAt = 0, i = g_newN ? (int)R(g_newN) : 0; if (g_newN && (g_new[i].t.sort == NTH_ENEMY) == (a == A_KILL)) NewEnd(i); break;
            case A_STOCK: g_faultAt = 0; if (STAGE >= 2) StockTake(STAGE, R(2) ? ROOM : 1 + R(49), (int)R(48)); break;
            case A_NEW: g_monN = 0, NewOut(), memset(BLK, 0, BN), MSTAGE = -1, memset(TKN, 0, TN), memset(g_want, 0, TN); if (R(2)) EdyTick(); NBuild(1, 1); if (!TOOKOK()) ++bad, CHECK(0, "game %d: a new game has old bits", t); g_faultAt = 0, NMove(stage, room); break;
            case A_DLL: g_faultAt = 0, EdyEnd(); if (!TOOKOK()) ++bad, CHECK(0, "game %d, step %d: the dll's end", t, w); EdyStop("test"), Fresh(), NMove(stage, room); ops = 0; break;
            }
            g_faultAt = 0;
            if (g_faults) ++faulted, ++faultsAt[a];
            withBits += g_edyTook.on && !TOOKOK();
            for (i = 0; i < (int)TN; ++i)  // the mark, the other rooms, the game's own: at every step
                if (TKN[i] != g_want[i] && (!g_edyTook.on || i < (int)g_edyTook.at || i >= (int)g_edyTook.at + 8 || (TKN[i] ^ g_want[i]) & ~g_edyTook.mask[i & 7])) break;
            if (i < (int)TN) ++bad, CHECK(0, "game %d, action %d at step %d%s: byte %X is %02X, not %02X", t, a, w, g_faults ? " with a fault" : "", i, TKN[i], g_want[i]);
        }
        for (i = 9; i < 11; ++i) NMove(stage, i), EdyTick();  // (one of them may be the room of a trial that was asked for)
        if (!TOOKOK() || EdyOn() || g_edy || g_ntTrialOn || g_edyTook.on || !SameBase()) ++bad, CHECK(0, "game %d: not as before when all is over: %d %d %d: %s", t, TOOKOK(), g_edy, SameBase(), g_logBuf);
    }
    for (i = 0; i < A_N * 5; ++i) all += seen[i / 5][i % 5] > 0;
    CHECK(!bad && trials >= 2000 && all == A_N * 5 && imgs > 1000 && saves[3] > 100 && saves[4] > 100 && faulted > 500 && withBits > 1000 && g_newTouched > 500,
          "%d random games, %d trials: %d bad; %d actions (%d of 75 by step), %d saves (%d in a trial, %d after one), %d faults, %d times other bits in it, %d killed or taken", t, trials, bad, steps, all, imgs, saves[3], saves[4], faulted, withBits, g_newTouched);
    printf("new things: %d games, %d trials, %d actions, %d saves (%d in a trial, %d after one), %d faults (start %d, tick %d, save %d, room %d, load %d, stop %d)\n", t, trials, steps, imgs, saves[3], saves[4], faulted,
           faultsAt[A_START], faultsAt[A_TICK], faultsAt[A_SAVE], faultsAt[A_ROOM] + faultsAt[A_SAME] + faultsAt[A_BACK], faultsAt[A_LOAD] + faultsAt[A_DEATH], faultsAt[A_STOP]);
    memset(&g_ntPack, 0, sizeof g_ntPack);
}
// v3.120.0 GHOST: the Swords that the trial put into ghosts of ours go when its room is left, and come back to the belt
static void EPin(int i, int stage, int room, unsigned id) { BYTE *p = g_eps + 0x40 * i; memset(p, 0, 0x40), *(int *)p = stage, *(int *)(p + 4) = room, *(unsigned *)(p + 0x30) = id; }
static int EPins(void) { int i, n = 0; for (i = 0; i < 18; ++i) n += *(int *)(g_eps + 0x40 * i + 4) != 0; return n; }
static void TestGhosts(void)
{
    static NthList l, l2;
    static const unsigned kGame = 0x02060003u;  // a ghost of the game's own
    int n, k, step, bad = 0, seen = 0;
    // v3.121.0 NAMED: a trial with two of one of the three in a room is refused, with one of each it runs; a Sword in one of them is the trial's too
    memset(&l, 0, sizeof l), PutT(&l, Thing(NTH_ENEMY, 2, 6, 1, EDN_WHAT_OF(12, 0))), PutT(&l, Thing(NTH_ENEMY, 2, 6, 2, EDN_WHAT_OF(13, 0))), PutT(&l, Thing(NTH_ENEMY, 2, 6, 3, EDN_WHAT_OF(15, 0))), PutT(&l, Thing(NTH_ENEMY, 2, 7, 4, EDN_WHAT_OF(15, 0)));
    CHECK(EdyThings(&l), "one of each");
    n = Words(g_nc, 0, &l), NClean(2, 6), memset(&g_ntPack, 0, sizeof g_ntPack), memset(g_eps, 0, sizeof g_eps), g_belt = 9, g_given = g_pinsOut = 0;
    CHECK(NPlay(g_nc, n, 0, &l), "a trial with the three: %s", EdyWhy()), EPin(5, 2, 6, NthEnemyId(6, 3)), EdyTick(), NMove(2, 9), CHECK(!EPins() && g_pinsOut == 1 && g_given == 1, "Richard's Sword comes back: %d, %d", EPins(), g_given);
    l.t[3].room = 6, CHECK(!EdyThings(&l), "two Richards"), l.t[3].type = 11, CHECK(EdyThings(&l), "a victim instead");
    // v3.122.0 ANYGHOST: Andrew: one runs and his Sword comes back; two in a room do not
    memset(&l, 0, sizeof l), PutT(&l, Thing(NTH_ENEMY, 4, 8, 1, EDN_WHAT_OF(14, 0))), PutT(&l, Thing(NTH_ENEMY, 4, 8, 2, EDN_WHAT_OF(11, 0)));
    n = Words(g_nc, 0, &l), NClean(4, 8), memset(&g_ntPack, 0, sizeof g_ntPack), memset(g_eps, 0, sizeof g_eps), g_belt = 9, g_given = g_pinsOut = 0;
    CHECK(NPlay(g_nc, n, 0, &l), "a trial with Andrew: %s", EdyWhy()), EPin(5, 4, 8, NthEnemyId(8, 1)), EdyTick(), NMove(4, 9), CHECK(!EPins() && g_pinsOut == 1 && g_given == 1, "Andrew's Sword comes back: %d, %d", EPins(), g_given);
    l.t[1].type = 14, CHECK(!EdyThings(&l), "two Andrews");
    memset(&l, 0, sizeof l), memset(&g_ntPack, 0, sizeof g_ntPack);
    PutT(&l, Thing(NTH_ENEMY, 2, 6, 1, EDN_WHAT_OF(11, 0))), PutT(&l, Thing(NTH_ENEMY, 2, 6, 2, EDN_WHAT_OF(12, 1))), n = Words(g_nc, 0, &l), g_edyLogQ = 0;
    for (k = 0; k < 4; ++k) {                  // 0: another room, 1: the same room, 2: F5 again, 3: another world, the game has moved the Sword
        NClean(2, 6), memset(g_eps, 0, sizeof g_eps), g_belt = 9, g_given = g_pinsOut = 0;
        EPin(0, 2, 6, kGame), EPin(1, 2, 7, NthEnemyId(7, 1)), EPin(2, 2, 6, NthEnemyId(6, 2));  // the game's own; ours of before, elsewhere and here
        CHECK(NPlay(g_nc, n, 0, &l) && EPins() == 3 && g_edyPinOn, "a trial with ghosts: %s", EdyWhy());
        EPin(7, 2, 6, NthEnemyId(6, 1)), EPin(8, 2, 6, kGame + 1), EdyTick(), CHECK(EPins() == 5 && !g_given, "the trial's Sword stands");
        if (k == 0) NMove(2, 9);
        if (k == 1) NMove(2, 6);
        if (k == 2) EdyStop("the editor"), l2 = l, PutT(&l2, Thing(NTH_ITEM, 2, 6, 1, 9)), CHECK(NPlay(g_nc, Words(g_nc, 0, &l2), 0, &l2), "once more: %s", EdyWhy()), n = Words(g_nc, 0, &l);
        if (k == 3) *(int *)(g_eps + 0x40 * 7 + 4) = 0x63, NMove(3, 9);
        CHECK(EPins() == 4 && g_pinsOut == 1 && !*(int *)(g_eps + 0x40 * 7 + 4), "%d: it alone goes: %d stand", k, EPins());
        CHECK(g_given == 1, "%d: back in the belt with the room load (the game's own save at the entry has it): %d", k, g_given);
        if (k != 2) g_now = 0, EdyTick(), CHECK(!g_shown && g_edy, "the belt is shown later"), g_now = 1, EdyTick();
        EdyTick(), CHECK(g_shown == 1 && !g_edyShow && g_given == 1, "%d: once", k);
        NMove(2, 9), CHECK(EPins() == 4 && !g_edy, "%d: nothing is left of it", k);
    }
    // the belt is full, or takes one of two
    for (k = 0; k < 2; ++k) {
        NClean(2, 6), memset(g_eps, 0, sizeof g_eps), g_belt = k, g_given = 0, CHECK(NPlay(g_nc, n, 0, &l), "a trial");
        EPin(3, 2, 6, NthEnemyId(6, 1)), EPin(4, 2, 6, NthEnemyId(6, 2)), NMove(2, 9), EdyTick(), EdyTick();
        CHECK(EPins() == 2 - k && g_given == k && !g_edy && Has("the belt is full"), "full: %d stay, %d come back", EPins(), g_given);
    }
    // Endless Swords: none was used up, so the Swords go and the belt gets none, full or not
    for (k = 0; k < 2; ++k) {
        NClean(2, 6), memset(g_eps, 0, sizeof g_eps), g_belt = k * 9, g_given = g_shown = 0, g_endless = 1, CHECK(NPlay(g_nc, n, 0, &l), "a trial");
        EPin(3, 2, 6, NthEnemyId(6, 1)), EPin(4, 2, 6, NthEnemyId(6, 2)), NMove(2, 9), EdyTick(), EdyTick(), g_endless = 0;
        CHECK(!EPins() && !g_given && !g_shown && !g_edy && Has("none was used up"), "endless: %d stay, %d come back", EPins(), g_given);
    }
    // a load: the save has its own Swords; a trial without a word of new things leaves them alone
    NClean(2, 6), memset(g_eps, 0, sizeof g_eps), g_belt = 9, g_given = 0, CHECK(NPlay(g_nc, n, 0, &l), "a trial"), EPin(3, 2, 6, NthEnemyId(6, 1)), NMove(2, 9), CHECK(g_given == 1, "back");
    EdyLoad(), CHECK(!g_edyShow && !g_edyPinOn && !g_edy, "a load"), EPin(3, 2, 6, NthEnemyId(6, 1)), NMove(2, 6), EdyTick(), CHECK(EPins() == 1 && g_given == 1, "the save's stand");
    NClean(2, 4), g_nc[0] = Ch(DOG, Fl(1234.0f)), CHECK(NPlay(g_nc, 1, 0, NULL) && !g_edyPinOn, "no new things"), EPin(4, 2, 4, NthEnemyId(4, 1)), NMove(2, 9), CHECK(EPins() == 2, "nothing of it");
    // two ghosts of two worlds with one number: no trial
    n = Words(g_nc, 0, &l), l.t[l.n] = Thing(NTH_ENEMY, 3, 6, 1, EDN_WHAT_OF(13, 1)), ++l.n, NClean(2, 6), CHECK(!EdyStartNew(g_nc, n, 0, &l, 2, 6) && !g_edy, "twins"), --l.n;
    // a fault at every step: a Sword is never lost
    for (step = 1; step < 200; ++step) {
        NClean(2, 6), memset(g_eps, 0, sizeof g_eps), g_belt = 9, g_given = 0;
        if (!NPlay(g_nc, n, 0, &l)) { CHECK(0, "a trial"); break; }
        EPin(3, 2, 6, NthEnemyId(6, 1)), g_faultAt = step, NMove(2, 9);
        if (g_faultAt > 0) k = 0; else k = 1;
        g_faultAt = 0, EdyTick(), NMove(2, 6), EdyTick(), seen += k;
        if (g_given + EPins() < 1 || g_given > 1) ++bad;
        if (!k) break;
    }
    CHECK(!bad && seen > 1, "faults: %d of %d bad", bad, seen);
    memset(g_eps, 0, sizeof g_eps);
}
int main(int argc, char **argv)
{
    char full[MAX_PATH];
    unsigned va;
    int i, k;
    if (argc > 1) strcpy_s(g_exePath, sizeof g_exePath, argv[1]);
    if (!LoadStock()) return printf("FAIL: the stock exe %s could not be used\n", g_exePath), 1;
    g_efSaveFn = (DWORD)(ULONG_PTR)GMgrSave, g_efLoadFn = (DWORD)(ULONG_PTR)GMgrLoad;
    GetFullPathNameA("out\\places_scratch\\", sizeof full, full, NULL);
    strcpy_s(g_root, sizeof g_root, full), full[strlen(full) - 1] = 0;
    Wipe(full), CreateDirectoryA(full, NULL);
    strcpy_s(g_dir, sizeof g_dir, g_root);
    sprintf_s(g_iniPath, sizeof g_iniPath, "%sSH4Refined.ini", g_root), sprintf_s(g_ownBuf, sizeof g_ownBuf, "%sSH4Refined\\", g_root);
    sprintf_s(g_wartDir, sizeof g_wartDir, "%sSH4Refined\\data\\widescreen\\", g_root);
    Mk("SH4Refined\\custom\\Pack A\\places"), Mk("SH4Refined\\custom\\Pack B\\places");
    CuInit();
    TestMap(), TestTables();
    k = g_checks;
    for (va = PLC_LO; va < PLC_HI; va += 4) {
        const unsigned f = PLK_OF(PlcField(g_m, va));
        if (f == PLK_PLACE) g_placeVa[g_placeN++] = va;
        if (f == PLK_TURN) g_turnVa[g_turnN++] = va;
    }
    TestWalk(), TestRules(), TestAround(), TestPackAndTrial(), TestSeveral();
    Pack("");
    {   // a pack with one of each for the random trials
        char s[2000] = "";
        unsigned l = 0;
        const unsigned hp = 0x5B8D80u + 200 * 3 + 40;
        for (i = 0; i < g_lockN && !l; ++i) if (g_lock[i].type == 0 && !g_lock[i].story) l = g_lock[i].va;
        strcat_s(s, sizeof s, Ln(hp, 50.0f, F(hp))), strcat_s(s, sizeof s, LnU(l + 4, 4)), strcat_s(s, sizeof s, LnU(l + 8, 0x618B40));
        strcat_s(s, sizeof s, Ln(DOG, 11.0f, -200.0f)), strcat_s(s, sizeof s, Ln(DOG + 8, 33.0f, 900.0f));
        Text(s), Save(A1);
    }
    Pack(""), TestRandomTrials(0, 0), TestRandomTrials(1, 0), TestRandomTrials(0, 1), TestRandomTrials(1, 1);
    TestNewRules(), TestNewSaves(), TestNewRandom(), TestGhosts();
    Wipe(full);
    printf("edplay_test: %d checks (and %d of places_test), %d failed\n", g_checks - k, k, g_fails);
    return g_fails ? 1 : 0;
}
