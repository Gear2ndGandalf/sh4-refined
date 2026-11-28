// v3.60 EF360: native test of src\chase_sim.h (test\build_chase_test.cmd): the door chase by distance (the sense range,
// another floor, Enemy Pursuit's scale, the delay per distance and its cap, the hidden keys), with the user's v3.59 cases.
#include <stdio.h>
#include <math.h>
#include "../src/chase_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define NEAR(a, b) (fabs((double)(a) - (double)(b)) < 1e-3)
enum { REL, NOR, FOR };  // pursuit_sim.h EF_PURSUIT_*

static void TestDefaults(void)
{
    EcCfg c;
    EcCfgDefault(&c);
    CHECK(c.range == 2500.0f && c.rangeGhosts == 3750.0f, "ranges 2500 / 3750");
    CHECK(c.per1000 == 1.5f && c.cap == 9.0f && c.height == 2.0f, "1.5 s per 1000, cap 9 s, height x2");
    CHECK(NEAR(EcRangeOf(&c, NOR, 0), 2500.0f) && NEAR(EcRangeOf(&c, REL, 0), 4000.0f) && NEAR(EcRangeOf(&c, FOR, 0), 1800.0f),
          "monsters: Normal 2500, Relentless 4000, Forgetful 1800");
    CHECK(NEAR(EcRangeOf(&c, NOR, 1), 3750.0f) && NEAR(EcRangeOf(&c, REL, 1), 6000.0f) && NEAR(EcRangeOf(&c, FOR, 1), 2700.0f),
          "ghosts: 3750 / 6000 / 2700");
    CHECK(EcScale(-1) == 1.0f && EcScale(7) == 1.0f, "an unknown pursuit value scales as Normal");
    c.range = 0.0f, c.rangeGhosts = 0.0f;
    CHECK(EcRangeOf(&c, NOR, 0) == 0.0f && EcRangeOf(&c, REL, 1) == 0.0f, "0 = no range");
}

static void TestDistance(void)
{
    CHECK(NEAR(EcChaseDist(1000.0f, 0.0f, 2.0f), 1000.0f), "flat");
    CHECK(NEAR(EcChaseDist(1000.0f, -300.0f, 2.0f), 1600.0f), "300 above counts 600 (y grows down: either sign)");
    CHECK(NEAR(EcChaseDist(1000.0f, 300.0f, 0.0f), 1000.0f), "weight 0: height free");
    CHECK(EcChaseDist(NAN, 0.0f, 2.0f) == EC_FAR_D && EcChaseDist(100.0f, NAN, 2.0f) == EC_FAR_D, "not a number = far");
    CHECK(EcChaseDist(-5.0f, 0.0f, 2.0f) == EC_FAR_D && EcChaseDist(INFINITY, 0.0f, 2.0f) == EC_FAR_D, "negative / infinite = far");
    CHECK(EcChaseDist(9.0e6f, 9.0e6f, 10.0f) == EC_FAR_D, "capped at EC_FAR_D");
    CHECK(!EcOtherFloor(399.0f, 400.0f, 0) && EcOtherFloor(401.0f, 400.0f, 0) && EcOtherFloor(-401.0f, 400.0f, 0), "a storey = 400");
    CHECK(!EcOtherFloor(1000.0f, 1100.0f, 0) && EcOtherFloor(1200.0f, 1100.0f, 0), "a Hummer's 1100");
    CHECK(!EcOtherFloor(5000.0f, 400.0f, 1), "ghosts have no floor rule");
    CHECK(EcOtherFloor(NAN, 400.0f, 0), "a height that is not a number: another floor");
    CHECK(EcOtherFloor(500.0f, 0.0f, 0) && !EcOtherFloor(300.0f, 0.0f, 0), "floorDy 0 = 400");
}

static void TestSight(void)
{
    EcCfg c;
    EcCfgDefault(&c);
    // the user's v3.59 log: "spotted you in room 2 (saw you; 4779 units away)", 5788, and a copy at 1112
    CHECK(!EcSawCounts(&c, NOR, 4779.0f, 0.0f, 400.0f), "4779 away: no sighting at Normal");
    CHECK(!EcSawCounts(&c, NOR, 5788.0f, 0.0f, 400.0f), "5788 away: none");
    CHECK(!EcSawCounts(&c, REL, 4779.0f, 0.0f, 400.0f), "4779: none even at Relentless (4000)");
    CHECK(EcSawCounts(&c, NOR, 1112.0f, 0.0f, 400.0f), "1112 counts");
    CHECK(EcSawCounts(&c, FOR, 1112.0f, 100.0f, 400.0f), "1112 + 2 x 100 = 1312 counts at Forgetful (1800)");
    CHECK(!EcSawCounts(&c, FOR, 1700.0f, 100.0f, 400.0f), "1700 + 200 = 1900 > 1800: not at Forgetful");
    CHECK(EcSawCounts(&c, NOR, 1700.0f, 100.0f, 400.0f), "but at Normal");
    CHECK(!EcSawCounts(&c, NOR, 200.0f, 450.0f, 400.0f), "close but another floor: no sighting");
    CHECK(EcSawCounts(&c, NOR, 200.0f, 450.0f, 1100.0f), "a Hummer 450 up: its own floor");
    c.range = 0.0f;
    CHECK(EcSawCounts(&c, NOR, 9000.0f, 2000.0f, 400.0f), "range off: every sighting counts (v3.59)");
}

static void TestVerdict(void)
{
    EcCfg c;
    int m;
    EcCfgDefault(&c);
    CHECK(EcVerdict(&c, NOR, 0, 0, 2400.0f, 0.0f, 400.0f) == EC_FOLLOWS, "2400: follows");
    CHECK(EcVerdict(&c, NOR, 0, 0, 2400.0f, 60.0f, 400.0f) == EC_FAR, "2400 + 120: too far");
    CHECK(EcVerdict(&c, NOR, 0, 0, 300.0f, 500.0f, 400.0f) == EC_FLOOR, "another floor");
    CHECK(EcVerdict(&c, NOR, 0, 1, 3000.0f, 0.0f, 400.0f) == EC_FAR, "a Normal pursuer too far loses track");
    CHECK(EcVerdict(&c, FOR, 0, 1, 2000.0f, 0.0f, 400.0f) == EC_FAR, "a Forgetful pursuer at 2000 loses track");
    CHECK(EcVerdict(&c, REL, 0, 1, 9000.0f, 0.0f, 400.0f) == EC_FOLLOWS, "a Relentless pursuer on her floor follows at any distance");
    CHECK(EcVerdict(&c, REL, 0, 1, 9000.0f, 3000.0f, 400.0f) == EC_FLOOR, "v3.60 V360-001: a Relentless pursuer on another floor does not");
    CHECK(EcVerdict(&c, REL, 1, 1, 9000.0f, 3000.0f, 400.0f) == EC_FOLLOWS, "v3.60 V360-001: a Relentless ghost pursuer (no floors) still follows");
    CHECK(EcVerdict(&c, REL, 0, 0, 3900.0f, 0.0f, 400.0f) == EC_FOLLOWS, "Relentless: a new one at 3900 follows");
    CHECK(EcVerdict(&c, REL, 0, 0, 4100.0f, 0.0f, 400.0f) == EC_FAR, "Relentless: a new one at 4100 does not");
    CHECK(EcVerdict(&c, REL, 0, 0, 100.0f, 600.0f, 400.0f) == EC_FLOOR, "Relentless: a new one on another floor does not");
    CHECK(EcVerdict(&c, NOR, 1, 0, 3000.0f, 300.0f, 400.0f) == EC_FOLLOWS, "a ghost 3000 + 600 = 3600 < 3750 follows (no floor rule)");
    CHECK(EcVerdict(&c, NOR, 1, 0, 3600.0f, 300.0f, 400.0f) == EC_FAR, "a ghost at 4200 does not");
    CHECK(EcVerdict(&c, NOR, 0, 0, NAN, 0.0f, 400.0f) == EC_FAR, "a position that is not a number: far");
    c.rangeGhosts = 0.0f;
    CHECK(EcVerdict(&c, NOR, 1, 0, 9000.0f, 3000.0f, 400.0f) == EC_FOLLOWS, "ghosts' range 0: every ghost in the room (v3.38)");
    CHECK(EcVerdict(&c, NOR, 0, 0, 9000.0f, 0.0f, 400.0f) == EC_FAR, "(the monsters' range still holds)");
    c.range = 0.0f;
    for (m = REL; m <= FOR; ++m)
        CHECK(EcVerdict(&c, m, 0, 0, 9000.0f, 3000.0f, 400.0f) == EC_FOLLOWS, "both 0: v3.59 (%d)", m);
    CHECK(kEcWhy[EC_FAR][0] && kEcWhy[EC_FLOOR][0], "names");
}

static void TestDelay(void)
{
    EcCfg c;
    EcCfgDefault(&c);
    CHECK(EcExtraDelay(&c, 0.0f) == 0.0f, "at the door: none");
    CHECK(NEAR(EcExtraDelay(&c, 1000.0f), 1.5f), "1000: 1.5 s");
    CHECK(NEAR(EcExtraDelay(&c, 2500.0f), 3.75f), "2500 (the range): 3.75 s");
    CHECK(NEAR(EcExtraDelay(&c, 4000.0f), 6.0f), "4000 (Relentless' edge): 6 s");
    CHECK(NEAR(EcExtraDelay(&c, 100000.0f), 9.0f), "capped at 9 s");
    CHECK(EcExtraDelay(&c, -1.0f) == 0.0f && EcExtraDelay(&c, NAN) == 0.0f, "no distance: none");
    CHECK(EcExtraDelay(&c, 500.0f) < EcExtraDelay(&c, 1500.0f), "grows with distance");
    CHECK(NEAR(EcAwayDist(&c, NOR, 0), 2500.0f) && NEAR(EcAwayDist(&c, REL, 1), 6000.0f), "away = the edge of its range");
    c.range = 0.0f;
    CHECK(NEAR(EcAwayDist(&c, FOR, 0), 1800.0f), "away with the range off: the default's edge");
    c.per1000 = 0.0f;
    CHECK(EcExtraDelay(&c, 5000.0f) == 0.0f, "per1000 0: v3.59 delays");
    c.per1000 = 1.5f, c.cap = 0.0f;
    CHECK(EcExtraDelay(&c, 5000.0f) == 0.0f, "cap 0: none");
    CHECK(EcTagReady(0.0f, 0.0f) && EcTagReady(5.0f, 4.0f) && !EcTagReady(3.9f, 4.0f) && EcTagReady(0.0f, NAN), "a tag's wait");
}

static void TestIni(void)
{
    CHECK(EcRangeIni(-1.0, 2500.0f) == 2500.0f && EcRangeIni(NAN, 2500.0f) == 2500.0f, "a range below 0 / not a number: default");
    CHECK(EcRangeIni(0.0, 2500.0f) == 0.0f, "0 = off");
    CHECK(EcRangeIni(100.0, 2500.0f) == 500.0f && EcRangeIni(1.0e9, 2500.0f) == 20000.0f, "500..20000");
    CHECK(EcRangeIni(3000.0, 2500.0f) == 3000.0f, "3000");
    CHECK(EcClampIni(-2.0, 1.5f, 10.0f) == 1.5f && EcClampIni(NAN, 9.0f, 30.0f) == 9.0f, "seconds below 0: default");
    CHECK(EcClampIni(99.0, 9.0f, 30.0f) == 30.0f && EcClampIni(0.0, 9.0f, 30.0f) == 0.0f && EcClampIni(2.5, 1.5f, 10.0f) == 2.5f, "0..max");
}

// the room sizes the defaults were chosen from (the v3.56 - v3.59 play logs' floor maps, x by z, units)
static void TestRooms(void)
{
    static const struct { const char *room; float x, z; } kRooms[] = {
        { "2:1", 12000, 6720 }, { "2:2", 1020, 9780 }, { "2:3", 1140, 2040 }, { "2:4", 2880, 9660 }, { "2:5", 7320, 7080 },
        { "2:7", 6600, 13200 }, { "4:31", 5160, 6360 }, { "5:5", 3060, 2580 }, { "5:6", 1320, 2580 }, { "9:2", 7560, 7560 } };
    EcCfg c;
    int i, inside = 0;
    EcCfgDefault(&c);
    for (i = 0; i < (int)(sizeof kRooms / sizeof kRooms[0]); ++i) {
        const float half = 0.5f * sqrtf(kRooms[i].x * kRooms[i].x + kRooms[i].z * kRooms[i].z);
        inside += half <= EcRangeOf(&c, NOR, 0);
    }
    // the small rooms (2:3, 5:5, 5:6) fit in the range from their middle; the big halls do not: their far end is out
    CHECK(inside == 3, "3 of the 10 rooms fit the Normal range from their middle (%d)", inside);
    CHECK(EcExtraDelay(&c, EcRangeOf(&c, REL, 0)) <= c.cap, "the farthest Relentless follower stays under the cap");
}

int main(void)
{
    TestDefaults();
    TestDistance();
    TestSight();
    TestVerdict();
    TestDelay();
    TestIni();
    TestRooms();
    printf("chase_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
