// v3.62 EN362: native test of src\ghostcopy_sim.h (test\build_ghostcopy_test.cmd). Issue 7: the copies of a ghost original
// (Cynthia's ghost FFFF0002, 0C v0; the old man's ghost FFFF0009, 0D v1) draw their own types by the Randomizer's pool and
// seed (the log's room 5:4, seed 1398963150, Enemies All Worlds, Enemy Copies x4), the originals never change; the draw is
// stable per copy and visit salt, never the Tremer, inside the pool; the ledger and the descriptor rule.
#include <stdio.h>
#include <string.h>
#include "../src/ghostcopy_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static RmPlanIn In(int mode, unsigned visit)
{
    RmPlanIn in;
    memset(&in, 0, sizeof in);
    in.mode = mode, in.seed = 1398963150u, in.stage = 5, in.half = 0, in.room = 4, in.visit = visit;
    in.allowed = RmGuardAllowed(5, 4, RMF_2D3 | RMF_23B, 2, 0, 0, 0, 0, NULL);  // (stage 5: both flags set by then)  // v3.65 RZ365C: (was RmStoryAllowed)
    WtEnemyQ(kWtLEnemy, in.q), in.legacy = 1;  // v3.65 RZ365C: v3.64's draw (L_enemy: the 15 alike, the six new 0)
    in.resident = (1u << 1) | (1u << 14);  // Hummer and Victim 0D v1 resident in 5:4
    in.world = (1u << 0) | (1u << 1) | (1u << 2) | (1u << 4) | (1u << 7) | (1u << 14);
    return in;
}

static void TestOriginals(void)
{
    CHECK(GcOriginalDraws(0x0C, 0) && GcOriginalDraws(0x0D, 0) && GcOriginalDraws(0x0E, 0) && GcOriginalDraws(0x0F, 0), "story ghosts");
    CHECK(GcOriginalDraws(0x0B, 2) && GcOriginalDraws(0x0C, 1) && GcOriginalDraws(0x0D, 1), "victims");
    CHECK(!GcOriginalDraws(0x02, 0) && !GcOriginalDraws(0x08, 0) && !GcOriginalDraws(0x11, 0) && !GcOriginalDraws(0x10, 0),
          "monsters (the source plan's), the Patient, Walter: never");
}
static void TestDraw(void)
{
    const RmPlanIn all = In(RMM_ALL, 0), world = In(RMM_WORLD, 0), off = In(RMM_OFF, 0);
    int n, k, other = 0, tremer = 0, outOfPool = 0, same = 1, differK = 0, differVisit = 0, total = 0;
    const unsigned poolW = RmPool(&world) & RM_COPY_TARGETS;
    for (n = 0; n < 30; ++n)
        for (k = 1; k <= 3; ++k) {
            const int t = GcDraw(&all, 4, n, k), tw = GcDraw(&world, 4, n, k);
            RmPlanIn v1 = In(RMM_ALL, 1);
            ++total;
            tremer += t == 6 || tw == 6;
            outOfPool += tw < 0 || !(poolW >> tw & 1u);
            same &= t == GcDraw(&all, 4, n, k);
            differK += k > 1 && t != GcDraw(&all, 4, n, k - 1);
            differVisit += t != GcDraw(&v1, 4, n, k);
            other += t >= 0 && kRmTargets[t].type != 0x0C;
        }
    CHECK(!tremer, "never the Tremer (Enemy Copies never copies 09)");
    CHECK(!outOfPool, "Same World draws inside its pool");
    CHECK(same, "stable (the same seed, room, object, copy and visit)");
    CHECK(differK > 20 && differVisit > 30, "copies differ from each other (%d) and with the visit salt (%d)", differK, differVisit);
    CHECK(other > total / 2, "most draws are another type than 0C (%d of %d)", other, total);
    {   // (Enemies Off: rzmon.inc GcPlan makes no plan at all; with the pool's resident-only rule a draw stays resident)
        const int t0 = GcDraw(&off, 4, 1, 1);
        CHECK(t0 < 0 || (off.resident >> t0 & 1u), "a non-World mode draws only resident types");
    }
    CHECK(GcDraw(&all, 4, 1, 0) < 0 && GcDraw(&all, 4, 1, 4) < 0 && GcDraw(&all, 0, 1, 1) < 0, "bounds");
    {   // a ghost placement never draws what a source of the same number would (its own salt)
        RmSlot s = GcSlot(4, 2, 0, 0, 0);
        int differ = 0;
        for (k = 1; k <= 3; ++k)
            for (n = 0; n < 20; ++n) {
                s.n = (unsigned short)n;
                differ += GcDraw(&all, 4, n, k) != RmCopyDraw(&all, &s, k);
            }
        CHECK(differ > 30, "own salt (%d of 60 differ from the source draw)", differ);
    }
}
// the log's room 5:4: Cynthia's ghost FFFF0002 (0C v0) and its 3 copies (1E001009 / 0A / 0B = room 4 object 2 k 1..3)
static void TestLogCase(void)
{
    const RmPlanIn in = In(RMM_ALL, 0);
    int k, drawnOther = 0;
    char line[200];
    int o = 0;
    for (k = 1; k <= 3; ++k) {
        const int t = GcDraw(&in, 4, 2, k);
        CHECK(t >= 0, "copy %d drew", k);
        if (t >= 0 && !(kRmTargets[t].type == 0x0C && kRmTargets[t].variant == 0)) ++drawnOther;
        o += sprintf_s(line + o, sizeof line - o, "%s%08X -> %s", k > 1 ? ", " : "", EnmCopyId(4, 2, k), t >= 0 ? kRmTargets[t].name : "-");
    }
    printf("room 5:4, Cynthia's ghost FFFF0002 (0C v0) stays itself; its copies (v3.61: 0C v0 x3): %s\n", line);
    CHECK(drawnOther >= 1, "v3.62: Cynthia's copies are drawn (%d of 3 another type)", drawnOther);
    CHECK(EnmCopyId(4, 2, 1) == 0x1E001009u, "the log's ids");
}
static void TestLedger(void)
{
    GcLedger l;
    GcEntry *e;
    int t = 0, v = 0, i;
    GcLedgerClear(&l, 5);
    CHECK(!GcLedgerType(&l, 5, 0, 4, 1, 1, &t, &v), "empty");
    e = GcLedgerPut(&l, 5, 0, 4, 1);
    CHECK(e != NULL, "put");
    e->type[1] = 0x08, e->variant[1] = 1;
    CHECK(GcLedgerPut(&l, 5, 0, 4, 1) == e, "the same entry again");
    CHECK(GcLedgerType(&l, 5, 0, 4, 1, 2, &t, &v) && t == 0x08 && v == 1, "copy 2 drew Twin Victim v1");
    CHECK(!GcLedgerType(&l, 5, 0, 4, 1, 1, &t, &v), "copy 1: its original's type");
    CHECK(!GcLedgerType(&l, 5, 1, 4, 1, 2, &t, &v) && !GcLedgerType(&l, 6, 0, 4, 1, 2, &t, &v), "another half / stage");
    CHECK(!GcLedgerType(&l, 5, 0, 4, 1, 0, &t, &v) && !GcLedgerType(&l, 5, 0, 4, 1, 4, &t, &v), "k bounds");
    for (i = 0; i < GC_LEDGER_N + 3; ++i) GcLedgerPut(&l, 5, 0, 10 + i % 40, i);
    CHECK(l.full, "full is noted");
    GcLedgerClear(&l, 6);
    CHECK(!l.full && l.stage == 6 && !GcLedgerType(&l, 5, 0, 4, 1, 2, &t, &v), "cleared at a stage change");
}
static void TestFixDesc(void)
{
    unsigned char d[0x94];
    unsigned row[4] = { 0x11111111u, 0x22222222u, 0x33333333u, 0x44444444u }, mw = 0x100u, got;
    memset(d, 0xEE, sizeof d);
    memcpy(d + 0x24, &mw, 4);  // 0D v1 placement, spawn mode 0
    CHECK(GcFixDesc(d, 0x0D, 0x08, 1, row), "made as a Twin Victim v1");
    memcpy(&got, d + 0x24, 4);
    CHECK(got == 0x100u && !memcmp(d + 4, row, 16), "row and mode word (%03X)", got);
    memcpy(d + 0x24, &mw, 4);
    CHECK(!GcFixDesc(d, 0x0D, 0x0D, 1, row), "its own type and variant: nothing to do");
    CHECK(!GcFixDesc(d, 0x0D, 0x09, 0, row), "never the Tremer");
    CHECK(!GcFixDesc(d, 0x0C, 0x0C, 0, row), "0C v0 is no target");
    CHECK(!GcFixDesc(d, 0x08, 0x02, 0, row), "a monster placement is the source plan's");
    mw = 0x000u;
    memcpy(d + 0x24, &mw, 4);
    CHECK(GcFixDesc(d, 0x0C, 0x0B, 3, row), "Cynthia's copy as Victim 0B v3");
    memcpy(&got, d + 0x24, 4);
    CHECK(got == 0x300u, "its variant in the mode word (%03X)", got);
}

// v3.64 CP364 (QA 20): why no plan was ever made, and each early return named. The model of gEnemyManager.mode (0xFD0BAC)
// around a room load: the room exit 0x462A20 -> 0x463F30 writes 2, the script runner 0x52CA00's first call (0x52CA05:
// 0x4629A0 -> EnemyPersistenceInit 0x463C40) writes 1; EnemyManagerIsOn 0x463F40 is mode == 1; GcPlan runs before 0x52CA00.
static int MgrOn(int mode) { return mode == 1; }
static int PlansAtLoad(int v364, int modeBefore)  // the 08:50:02 load of room 5:4 (All Worlds, x4, hit pool 356): 1 = a plan
{
    if (GcNoPlanWhy(1, 0, 3, RM_COPY_K, 5, 4, 256, RMM_ALL, 0, 356, 100) != GC_NP_NONE) return 0;
    if (!v364 && !MgrOn(modeBefore)) return 0;  // (v3.62's test, before the script)
    return 1;
}
static void TestNoPlan(void)
{
    int w, last = GC_NP_NONE;
    unsigned char roomSaid[8];
    CHECK(!PlansAtLoad(0, 2) && !PlansAtLoad(0, 0), "v3.62 - v3.63.3: no plan after a room exit (mode 2) or at the first load (0)");
    CHECK(PlansAtLoad(1, 2) && PlansAtLoad(1, 0), "v3.64: the plan is made before the script");
    CHECK(MgrOn(1) && !MgrOn(2) && !MgrOn(0), "the manager is on only after 0x4629A0");
    // each return in its order
    CHECK(GcNoPlanWhy(0, 1, 0, 3, 1, 0, 256, RMM_OFF, 1, 100, 100) == GC_NP_INI, "GhostCopies=0 first");
    CHECK(GcNoPlanWhy(1, 1, 0, 3, 1, 0, 256, RMM_OFF, 1, 100, 100) == GC_NP_FAIL, "then the Monsters' fault");
    CHECK(GcNoPlanWhy(1, 0, 0, 3, 5, 4, 256, RMM_ALL, 0, 356, 100) == GC_NP_COPIES, "Enemy Copies Off");
    CHECK(GcNoPlanWhy(1, 0, 4, 3, 5, 4, 256, RMM_ALL, 0, 356, 100) == GC_NP_COPIES, "a copies value out of range");
    CHECK(GcNoPlanWhy(1, 0, 3, 3, 5, 4, 256, RMM_OFF, 0, 356, 100) == GC_NP_MODE, "Enemies Off");
    CHECK(GcNoPlanWhy(1, 0, 3, 3, 5, 4, 256, RMM_ROOM, 0, 356, 100) == GC_NP_MODE, "This Room (legacy): no world draws");
    CHECK(GcNoPlanWhy(1, 0, 3, 3, 5, 4, 256, RMM_WORLD, 0, 356, 100) == GC_NP_NONE, "Same World plans");
    CHECK(GcNoPlanWhy(1, 0, 3, 3, 1, 4, 256, RMM_ALL, 0, 356, 100) == GC_NP_WORLD, "Room 302's stage");
    CHECK(GcNoPlanWhy(1, 0, 3, 3, 9, 4, 256, RMM_ALL, 0, 356, 100) == GC_NP_WORLD, "stage 9");
    CHECK(GcNoPlanWhy(1, 0, 3, 3, 5, 0, 256, RMM_ALL, 0, 356, 100) == GC_NP_ROOM, "room 0");
    CHECK(GcNoPlanWhy(1, 0, 3, 3, 5, 256, 256, RMM_ALL, 0, 356, 100) == GC_NP_ROOM, "room 256");
    CHECK(GcNoPlanWhy(1, 0, 3, 3, 5, 4, 256, RMM_ALL, 1, 356, 100) == GC_NP_CT, "the cheat table's randomizer");
    CHECK(GcNoPlanWhy(1, 0, 3, 3, 5, 4, 256, RMM_ALL, 0, 100, 100) == GC_NP_HITS, "the stock hit pool");
    for (w = 0; w < GC_NP_N; ++w) CHECK(kGcNoPlanWhy[w] && kGcNoPlanWhy[w][0] && kGcNoPlanKey[w] && kGcNoPlanKey[w][0], "reason %d named", w);
    // said: a switch once per change, a room's reason once per room and world visit
    CHECK(GcNoPlanSay(GC_NP_MODE, last, 0), "Enemies Off: said");
    last = GC_NP_MODE;
    CHECK(!GcNoPlanSay(GC_NP_MODE, last, 0), "Enemies Off again: not said");
    CHECK(GcNoPlanSay(GC_NP_WORLD, last, 0), "a change: said");
    memset(roomSaid, 0, sizeof roomSaid);
    CHECK(GcNoPlanSay(GC_NP_NOGHOST, last, roomSaid[4]), "room 4: no ghost placement: said");
    roomSaid[4] = GC_NP_NOGHOST;
    CHECK(!GcNoPlanSay(GC_NP_NOGHOST, last, roomSaid[4]), "room 4 again: not said");
    CHECK(GcNoPlanSay(GC_NP_NOGHOST, last, roomSaid[5]), "room 5: said");
    CHECK(GcNoPlanSay(GC_NP_BOSS, last, roomSaid[4]), "room 4, another reason: said");
    CHECK(!GcNoPlanSay(GC_NP_NONE, last, 0) && !GcNoPlanSay(GC_NP_N, last, 0), "no reason: nothing");
}

// ---------------------------------------------------------------- v3.64 FIX1 R4: the followers keep their room for files
#define MB (1u << 20)
static void TestReserve(void)
{
    GcReserve r;
    int f, i;
    unsigned b;
    // no follower waiting: EnmEnsureFiles's own test (16 extra files, 30 MB kept): as v3.64.0
    GcReserveClear(&r);
    GcReserveSum(&r, 0x07, 0, &f, &b);
    CHECK(f == 0 && b == 0, "no follower: no reserve (%d %u)", f, b);
    CHECK(GcFilesFit(0, 5, 0, 16, 60 * MB, 6 * MB, 0, 30 * MB) == GC_FIT_OK, "no follower: 5 files, 6 MB of 60 free: read");
    CHECK(GcFilesFit(12, 5, 0, 16, 60 * MB, 6 * MB, 0, 30 * MB) == GC_FIT_FILES, "no follower: 12 + 5 > 16: EnmEnsureFiles's no");
    CHECK(GcFilesFit(0, 5, 0, 16, 35 * MB, 6 * MB, 0, 30 * MB) == GC_FIT_MEM, "no follower: 35 - 6 < 30 MB: EnmEnsureFiles's no");
    // the audit's case: copies that followed you into the room (two types not resident: 4 + 5 files) read theirs after the
    // script; the plan's drawn type (5 files) would leave them 16 - 4 - 5 = 7 < 9: v3.64.0 refused a follower, FIX1 keeps them
    GcReserveAdd(&r, 0x0D, 1, 4, 3 * MB);
    GcReserveAdd(&r, 0x02, 0, 5, 4 * MB);
    GcReserveAdd(&r, 0x0D, 1, 4, 3 * MB);  // (a second copy of the same type: once)
    GcReserveAdd(&r, 0x08, 0, 0, 0);       // (resident: nothing to keep)
    CHECK(r.n == 2, "the reserve: 2 types (%d)", r.n);
    GcReserveSum(&r, 0x07, 0, &f, &b);
    CHECK(f == 9 && b == 7 * MB, "the reserve for another drawn type: 9 files, 7 MB (%d, %u)", f, b);
    CHECK(GcFilesFit(4, 5, 0, 16, 60 * MB, 6 * MB, 0, 30 * MB) == GC_FIT_OK && 4 + 5 + 9 > 16,
          "v3.64.0: the drawn type read (4 + 5 of 16), then the followers' 9 did not fit");
    CHECK(GcFilesFit(4, 5, f, 16, 60 * MB, 6 * MB, b, 30 * MB) == GC_FIT_FILES, "FIX1: the drawn type is not read (files)");
    CHECK(GcFilesFit(0, 5, f, 16, 60 * MB, 6 * MB, b, 30 * MB) == GC_FIT_OK, "FIX1: 0 + 5 + 9 of 16 and 47 MB free after: read");
    CHECK(GcFilesFit(0, 5, f, 16, 42 * MB, 6 * MB, b, 30 * MB) == GC_FIT_MEM &&
          GcFilesFit(0, 5, 0, 16, 42 * MB, 6 * MB, 0, 30 * MB) == GC_FIT_OK, "FIX1: 42 - 6 - 7 < 30 MB: not read (v3.64.0 read it)");
    GcReserveSum(&r, 0x02, 0, &f, &b);  // the drawn type is a follower's own type: its files serve that follower too
    CHECK(f == 4 && b == 3 * MB, "the drawn type a follower's type: only the other one is kept (%d, %u)", f, b);
    CHECK(GcFilesFit(7, 5, f, 16, 60 * MB, 6 * MB, b, 30 * MB) == GC_FIT_OK, "FIX1: 7 + 5 + 4 = 16: read");
    CHECK(GcFilesFit(0, 1, 0, 16, 0xFFFFFFFFu, 0xFFFFFF00u, 0x200u, 30 * MB) == GC_FIT_MEM, "bytes that wrap: not read");
    GcReserveClear(&r);  // more types than the list: still counted
    for (i = 0; i < GC_RES_N + 3; ++i) GcReserveAdd(&r, 0x01 + (i & 0x0F), i >> 4, 1, MB);
    GcReserveSum(&r, 0x7F, 0, &f, &b);
    CHECK(r.n == GC_RES_N && f == GC_RES_N + 3 && b == (GC_RES_N + 3) * MB, "a full list: %d files counted (want %d)", f, GC_RES_N + 3);
}

// v3.65 RZ365C (DESIGN 10 ghostcopy_sim_test: GcDraw via RmDrawTarget): with L_enemy's shares and the legacy flag every
// draw is v3.64's (RmNthBit(pool & RM_COPY_TARGETS, key % cnt), the same key); with the weights GcDraw is WtPick over the
// shares, inside the copy pool, never one of the six new targets (G-N5) whatever their share; a zero share is never drawn
static int GcDraw364(const RmPlanIn *in, int room, int n, int k)  // v3.64's GcDraw, verbatim but for the pool's 15 bits
{
    const unsigned pool = RmPool(in) & RM_COPY_TARGETS & WT_ENEMY_TARGETS_V364;
    const int cnt = RmBitCount(pool);
    RmSlot s;
    if (!in || !cnt || k < 1 || k > RM_COPY_K || room <= 0 || n < 0) return -1;
    s = GcSlot(room, n, 0, 0, 0);
    return RmNthBit(pool, (int)(RzHash4(RmCopyKey(in, &s, k), GC_SALT, (unsigned)n, (unsigned)room) % (unsigned)cnt));
}
static void TestRz365C(void)
{
    int mode, n, k, v, diff = 0, total = 0, newT = 0, zero = 0, outP = 0, cnt[RM_TARGET_N];
    unsigned seed;
    for (mode = RMM_ROOM; mode <= RMM_ALL; ++mode)
        for (seed = 1; seed <= 200; ++seed)
            for (v = 0; v < 3; ++v) {
                RmPlanIn in = In(mode, (unsigned)v);
                in.seed = seed * 2654435761u, in.allowed = RM_ALL_TARGETS, in.resident = RM_ALL_TARGETS;  // (the six new in the pool too)
                for (n = 0; n < 12; ++n)
                    for (k = 1; k <= 3; ++k, ++total) diff += GcDraw(&in, 4, n, k) != GcDraw364(&in, 4, n, k);
            }
    CHECK(total == 3 * 200 * 3 * 36 && !diff, "v3.65 RZ365C: the legacy shares: every ghost copy's draw is v3.64's (%d of %d differ)",
          diff, total);
    memset(cnt, 0, sizeof cnt);
    for (seed = 1, total = 0; seed <= 20000; ++seed) {
        RmPlanIn in = In(RMM_ALL, 0);
        unsigned w[WT_N_ENEMIES];
        memcpy(w, kWtBaseEnemies, sizeof w);
        w[1] = 0;  // Sniffer Dog off
        in.seed = seed * 40503u, in.allowed = RM_ALL_TARGETS;
        WtEnemyQ(w, in.q), in.legacy = 0;
        for (k = 1; k <= 3; ++k, ++total) {
            const int t = GcDraw(&in, 4, 2, k);
            if (t < 0) continue;
            ++cnt[t];
            newT += (RM_NEW_TARGETS >> t & 1u) != 0;
            zero += t == RmTargetIndex(0x0A, 0);
            outP += !(RM_COPY_TARGETS >> t & 1u);
        }
    }
    CHECK(!newT && !zero && !outP, "v3.65 RZ365C: weighted copies: never a new target (%d), never a zero share (%d), inside the copy "
          "pool (%d out)", newT, zero, outP);
    {   // the shares decide: Hummer (654) vs Whitestool (653) alike, each victim (600) a little less, the Tremer never
        const int hum = cnt[RmTargetIndex(3, 0)], vic = cnt[RmTargetIndex(0x0B, 0)], tre = cnt[RmTargetIndex(9, 0)];
        const double sum = 10000.0 - 654 - 653 - 120 - 400;  // (the pool: no Sniffer Dog, no Tremer, no new target)
        const double eh = total * 654 / sum, ev = total * 600 / sum;
        CHECK(!tre && hum > eh * 0.9 && hum < eh * 1.1 && vic > ev * 0.9 && vic < ev * 1.1, "v3.65 RZ365C: weighted copies follow the "
              "shares: Hummer %d (expected %.0f), Victim 01 %d (expected %.0f), Tremer %d", hum, eh, vic, ev, tre);
    }
}

int main(void)
{
    TestOriginals();
    TestRz365C();  // v3.65 RZ365C
    TestDraw();
    TestLogCase();
    TestLedger();
    TestFixDesc();
    TestNoPlan();  // v3.64 CP364
    TestReserve();  // v3.64 FIX1 R4
    printf("%s: %d checks, %d failed\n", g_fail ? "FAIL" : "PASS", g_n, g_fail);
    return g_fail != 0;
}
