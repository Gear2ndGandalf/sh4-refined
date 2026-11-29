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
    in.allowed = RmStoryAllowed(5, 1, 1);  // (stage 5: both flags set by then)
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

int main(void)
{
    TestOriginals();
    TestDraw();
    TestLogCase();
    TestLedger();
    TestFixDesc();
    printf("%s: %d checks, %d failed\n", g_fail ? "FAIL" : "PASS", g_n, g_fail);
    return g_fail != 0;
}
