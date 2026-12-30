// v3.111.0 EDITOR E5: native test of "Play it". It includes places_test.c (its image of the stock exe's data at its own addresses, the real
// places.inc and custom.inc, the packs) and puts a small game over it: rooms with enemies made from the stock scripts by the game's
// own rules (EnemySpawnGate 0x464F20, EnemyRecordWrite 0x465320, EnemyManagerSave 0x465410 as the decomp has them), in the game's own block 0xFCF010.
// Covers: 2000 random trials with and without a pack, ended at every step and in every way: tables, records, kill bits to the byte; the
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
static int EdyHalf(void) { return g_half; }
static int EdyHooksIn(void) { return g_hooks; }
static int EdyHard(void) { return g_hard; }
static int EdyNow(void) { return g_now; }
static void EdyAsk(int room) { g_asked = room; }
static void EdyPut(const McPlace *p) { ++g_puts, g_putAt = *p; }
static unsigned EdyTaskId(const unsigned char *t) { return ((const GMon *)t)->id; }
static int EdyTaskState(const unsigned char *t) { return ((const GMon *)t)->state; }
static int PaPlaying(void) { return g_playas; }
static int MfOpen(void) { return g_menu; }
static void MfSay(const char *s) { strcpy_s(g_said, sizeof g_said, s); }
static int McSaveCopyOnce(void) { ++g_copies; return g_copyOk; }
static int McHerePlace(McPlace *p) { *p = g_hereAt; return g_hereOk; }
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
    g_edyTab = g_edyRec = g_edyLate = g_edy = 0, g_monN = 0, g_rzStack.depth = 0;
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
static void TestRandomTrials(int withPack)
{
    static EdsChange c[256];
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
        ok = EdyStart(c, n, 0, stage, room);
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
            Fresh(), g_plcTrial = NULL, free(g_plcW), free(g_plcMap), g_plcW = NULL, g_plcMap = NULL, g_plcKey = 0, free(g_edyPack.w), free(g_edyPack.map), memset(&g_edyPack, 0, sizeof g_edyPack);
            Pack(""), Pack(withPack ? "Pack A" : ""); break;
        }
        ++done;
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
    CHECK(!bad && done > 900 && n == W_N * 5 && lifted > 100 && saves > 300, "%d random trials %s a pack: %d bad; %d of 45 ways and steps, %d with killed ones standing up, %d saves",
          done, withPack ? "over" : "without", bad, n, lifted, saves);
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
    NOT(STAGE = 1, kEdyWhy[EDW_302]);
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
    CHECK(F(DOG) == 22.0f && F(DOG + 8) == 900.0f && F(DOG + 20) == 1.5f, "a place of the trial is a whole one; the pack's turn stays");
    CHECK(F(hp) == 50.0f && F(hp + 20) == 0.0f && F(hp + 12) != *(float *)(g_stockS + (hp + 12 - SLO)), "the pack's other numbers of the enemy stay");
    CHECK(U(lock + 4) == 5 && U(lock + 8) == 0, "a lock row of the trial is a whole one");
    CHECK(Has("over 7 number(s) of the active pack, as one list"), "one line: %s", g_logBuf);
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
    TestWalk(), TestRules(), TestAround(), TestPackAndTrial();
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
    TestRandomTrials(0), TestRandomTrials(1);
    Wipe(full);
    printf("edplay_test: %d checks (and %d of places_test), %d failed\n", g_checks - k, k, g_fails);
    return g_fails ? 1 : 0;
}
