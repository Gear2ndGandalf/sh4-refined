// v3.91 STAIRS: src\fogfloor_sim.h: which floor the fog lies on, from drawn rooms (coll_make.h), and over a whole walk
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include "../src/fog_sim.h"  // (v3.109.0 MIST: with fogfield_sim.h and fogfloor_sim.h in it)
#include "coll_make.h"
static int g_n, g_fail;
#define CHECK(c, ...) do { static int s_said; ++g_n; if (!(c)) { ++g_fail; if (s_said++ < 3) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)
static FflRoom R;
static CollMake C;
static FflState S;
static void Room(void) { C.n = 0; }
static int Build(void) { const unsigned char *f = CmFile(&C); return FflBuild(&R, f, C.size); }
static void Stair(float x0, float x1, float z0, float y0, int n, float rise, float run)  // up along +z
{
    int i;
    for (i = 0; i < n; ++i) CmQuad(&C, x0, z0 + run * i, x1, z0 + run * (i + 1), y0 - rise * (i + 1), y0 - rise * (i + 1));
}
static float At(float x, float y, float z, int cut, float dt) { const float p[3] = { x, y, z }; FflStep(&S, &R, p, cut, dt); return S.y; }
static const FflZone *Zone(float x, float y, float z) { const float p[3] = { x, y, z }; const int i = FflZoneAt(&R, p); return i < 0 ? NULL : &R.zone[i]; }
// v3.91.2 MISTW: the map of the room's mist (FfdBuild): which floors have a layer, and how much lies at a place of it
static FflField F;
static int Map(void) { CmFile(&C); return FflBuild(&R, C.f, C.size) && FfdBuild(&F, &R, C.f, C.size); }
static int Lay(float y) { int i; for (i = 0; i < F.n; ++i) if (!F.L[i].ground && fabsf(F.L[i].y - y) < 1.0f) return i; return -1; }
static float K(float y, float x, float z) { const int i = Lay(y); return i < 0 ? -1.0f : FfdAt(&F, &F.L[i], x, z, NULL); }
static void TestMap(void)
{
    float x, was, most = 0;
    int i;
    // a hall, a stair of 25 treads, a landing half way up a second one, an upper floor: every floor has mist, the treads none, soft between
    Room(), CmQuad(&C, -900, -1300, 900, 3300, 0, 0), Stair(-200, 200, 400, 0, 25, 32, 50), CmQuad(&C, -900, 1650, 900, 3300, -800, -800);
    CHECK(Map() && F.n == 2 && F.stairs > 0 && F.open && !F.plain, "a hall and its upper floor: %d layers", F.n);
    CHECK(K(0, -600, 0) == 1 && K(0, 0, 2500) == 1 && K(-800, 0, 2600) == 1 && K(-800, -600, 2200) == 1, "each its own mist, at the same time");
    for (x = 480; x < 1550; x += 25) CHECK((x > 570 || K(0, 0, x) < 0.2f) && K(-800, 0, x) < 0.05f, "none on the stair (%g: %g, %g)", x, K(0, 0, x), K(-800, 0, x));
    for (was = K(0, 0, -400), x = -400; x < 700; x += 10) most = fmaxf(most, fabsf(K(0, 0, x) - was)), was = K(0, 0, x);
    CHECK(most < 0.25f, "a soft edge at the stair's foot (%.2f in 10 units)", most);
    CHECK(K(-800, -600, 1300) == 0, "the upper floor's mist ends at its edge");
    // a smooth ramp in a building is a stair; the same slope of grass is ground, and the mist follows it
    Room(), CmQuad(&C, -900, -1300, 900, 400, 0, 0), CmQuad(&C, -200, 400, 200, 1400, 0, -500), CmQuad(&C, -900, 1400, 900, 3300, -500, -500);
    CHECK(Map() && F.n == 2 && F.stairs > 0 && K(0, 0, 900) == 0 && K(-500, 0, 900) == 0, "a ramp of 27 degrees");
    Room(), CmQuad(&C, -900, -1300, 900, 400, 0, 0), CmSoil(&C), CmQuad(&C, -900, 400, 900, 2400, 0, -400), CmSoil(&C), CmQuad(&C, -900, 2400, 900, 3300, -400, -400), CmSoil(&C);
    CHECK(Map() && !F.stairs && F.L[F.n - 1].ground, "a slope of grass is ground");
    for (x = 500; x < 2300; x += 100) {
        float y = 0;
        CHECK(FfdAt(&F, &F.L[F.n - 1], 0, x, &y) > 0.95f && fabsf(y + (x - 400) * 0.2f) < 40, "the mist lies on the slope (%g at %g)", y, x);
    }
    // a gentle spiral that passes over itself: clear; the ground below and the landing at its top: not
    Room(), CmQuad(&C, -1500, -1500, 1500, 1500, 0, 0);
    for (i = 0; i < 8; ++i) {
        const float h = -80.0f * i, g = h - 80.0f;
        if (i % 4 == 0) CmQuad(&C, 600, -900, 900, 900, h, g);
        else if (i % 4 == 2) CmQuad(&C, -900, -900, -600, 900, g, h);
        else { const float v[4][3] = { { -600, i % 4 == 1 ? g : h, i % 4 == 1 ? 900.0f : -900.0f }, { 600, i % 4 == 1 ? h : g, i % 4 == 1 ? 900.0f : -900.0f }, { 600, i % 4 == 1 ? h : g, i % 4 == 1 ? 1200.0f : -600.0f }, { -600, i % 4 == 1 ? g : h, i % 4 == 1 ? 1200.0f : -600.0f } }; memcpy(C.q[C.n], v, sizeof v), C.s[C.n++] = 0; }
    }
    CHECK(Map() && Lay(0) >= 0 && K(0, 0, 0) > 0.9f, "the ground under a spiral");
    // a crate, a table: no floor; a roof ends at its edge, so nothing stands on the houses round it
    Room(), CmQuad(&C, -900, -900, 900, 900, 0, 0), CmQuad(&C, 200, 200, 420, 420, -150, -150);
    CHECK(Map() && F.n == 1, "a crate is no floor");
    CmWall(&C, -900, -900, -900, 900, -600, 0), CmWall(&C, 900, -900, 900, 900, -600, 0), CmWall(&C, -900, -900, 900, -900, -600, 0), CmWall(&C, -900, 900, 900, 900, -600, 0), C.q[1][0][1] = C.q[1][1][1] = C.q[1][2][1] = C.q[1][3][1] = 0;
    CHECK(Map() && F.n == 1 && F.plain && K(0, 5000, 5000) == 1, "walls all round one floor: a plane, as ever");
    Room(), CmQuad(&C, -900, -900, 900, 900, 0, 0), CmQuad(&C, 2500, -900, 4000, 900, 1200, 1200);
    CHECK(Map() && F.n == 2 && K(0, 0, 0) == 1 && K(0, 1200, 0) == 0 && K(0, 3000, 0) == 0 && K(1200, 3000, 0) == 1, "a roof's mist stays on the roof, the one below has its own");
    // the upper landing's mist does not come through the wall into the stairwell beside it
    Room(), CmQuad(&C, -900, -900, 0, 900, -800, -800), CmQuad(&C, 0, -900, 900, 900, 0, 0), CmWall(&C, 0, -900, 0, 900, -1600, 0);
    CHECK(Map() && K(-800, -120, 0) > 0.9f && K(-800, 130, 0) == 0, "a wall between (%g, %g)", K(-800, -120, 0), K(-800, 130, 0));
}
// v3.93.1 MIST: the mist lies where a floor is DRAWN: the user's 5:01, one thing after the other. (A tree without FfvBuild: the collision file alone: red)
static ModelMake M;
static int Seen(void)
{
#ifdef FFV_ENT
    static FfvGrid V;
    CmFile(&C);
    if (!FflBuild(&R, C.f, C.size)) return 0;
    F.vis = &V, FfvBuild(&V, &R, M.f, NULL), FfdBuild(&F, &R, C.f, C.size), F.vis = NULL;
#else
    Map();
#endif
    return F.ok;
}
static void TestSeen(void)
{
    int out;
    for (out = 0; out < 2; ++out) {
        F.out = out;
        // a yard, drawn from wall to wall; the collision floor leaves out a parked car and the strip behind it; a car's roof, drawn, 260 over the yard
        Room(), M.n = 0, MmQuad(&M, -900, -900, 900, 900, 0, 0), MmQuad(&M, 300, -500, 700, 300, -260, -260);
        CmQuad(&C, -900, -900, 280, 900, 0, 0), CmQuad(&C, 280, 320, 900, 900, 0, 0), CmQuad(&C, 280, -900, 900, -520, 0, 0);
        CHECK(Seen() && F.n == 1 && K(0, 860, -100) > 0.95f && K(0, 500, -100) > 0.95f, "beside and under the car lies mist as on the rest (%g, %g)", K(0, 860, -100), K(0, 500, -100));
        // the lid of an invisible cage high over it: nothing is drawn there: none in the air
        CmQuad(&C, -900, -900, 100, 900, -808, -808);
        CHECK(Seen() && F.n == 1 && Lay(-808) < 0, "no mist in the air (%d layers)", F.n);
        // ... and the same floor, drawn: a roof: it has its own
        MmQuad(&M, -900, -900, 100, 900, -808, -808);
        CHECK(Seen() && F.n == 2 && K(-808, -400, 0) > 0.95f, "a real roof keeps its mist (%d layers)", F.n);
        // machines 308 high along the wall, flat tops drawn: nothing leads up there: none on them, some under them
        Room(), M.n = 0, MmQuad(&M, -900, -900, 900, 900, 0, 0), MmQuad(&M, 380, -880, 880, 760, -308, -308);
        CmQuad(&C, -900, -900, 360, 900, 0, 0), CmQuad(&C, 380, -880, 880, 760, -308, -308);
        CHECK(Seen() && F.n == 1 && Lay(-308) < 0, "no mist on the machines (%d layers)", F.n);
        // a gallery as high, with a stair that leads to it: a floor
        Room(), M.n = 0, MmQuad(&M, -900, -900, 900, 900, 0, 0), MmQuad(&M, -900, 900, 900, 2600, -512, -512);
        CmQuad(&C, -900, -900, 900, 900, 0, 0), Stair(-150, 150, 100, 0, 16, 32, 50), CmQuad(&C, -900, 900, 900, 2600, -512, -512);
        CHECK(Seen() && F.n == 2 && K(-512, 0, 1700) > 0.95f, "a gallery with a stair keeps its mist (%d layers)", F.n);
        // a model that says nothing of this place (an outdoor street far away): the collision file alone, as before
        Room(), M.n = 0, MmQuad(&M, 9000, 9000, 9900, 9900, 0, 0), CmQuad(&C, -900, -900, 900, 900, 0, 0);
        CHECK(Seen() && F.n == 1 && K(0, 0, 0) == 1, "nothing of it drawn: as v3.93.0");
    }
    F.out = 0;
}
// v3.95.1 MIST: an upper floor's mist lies over that floor and nowhere else (the user's 2:8 and 9:2)
static void TestUpper(void)
{
    float x, z, most = 0;
    int i;
    F.out = 0;
    // 2:8: a hall 12000 long (so cells of 64), a stair up of treads 80 deep, 40 high, a landing at -480; tops of things along the wall, at the height of a tread
    Room(), M.n = 0, CmQuad(&C, -480, -6500, 420, 6100, 0, 0), MmQuad(&M, -480, -6500, 420, 6100, 0, 0);
    for (i = 0; i < 11; ++i) CmQuad(&C, 32, -2680 + 80.0f * i, 379, -2600 + 80.0f * i, -40.0f * (i + 1), -40.0f * (i + 1)), MmQuad(&M, 32, -2680 + 80.0f * i, 379, -2600 + 80.0f * i, -40.0f * (i + 1), -40.0f * (i + 1));
    CmQuad(&C, 32, -1800, 379, -1244, -480, -480), MmQuad(&M, 32, -1800, 379, -1244, -480, -480);
    CmQuad(&C, 303, 640, 420, 1920, -310, -310), MmQuad(&M, 303, 640, 420, 1920, -310, -310), CmQuad(&C, 303, 3900, 420, 5070, -354, -354), MmQuad(&M, 303, 3900, 420, 5070, -354, -354);
    MmQuad(&M, -70, -2680, 30, -1800, -700, -700);  // (the stair's side boards, up to over the landing)
    CHECK(Seen() && F.stairs > 0, "treads of 80 in cells of %.0f are a stair (%d cells)", R.cell, F.stairs);
    for (i = 0; i < F.n; ++i) for (z = 500; z < 5200 && F.L[i].y < -100; z += 50) most = fmaxf(most, FfdAt(&F, &F.L[i], 360, z, NULL));
    CHECK(most == 0, "no mist in the air along the wall (%g)", most);
    for (most = 0, i = 0; i < F.n; ++i) for (z = -2600; z < -1960 && F.L[i].y < -100; z += 40) most = fmaxf(most, FfdAt(&F, &F.L[i], 200, z, NULL));
    CHECK(most < 0.2f, "none in pieces over the stair (%g)", most);
    CHECK(K(-480, -20, -2300) == 0, "none on the boards beside the stair (%g)", K(-480, -20, -2300));
    CHECK(Lay(-480) >= 0 && K(-480, 200, -1500) > 0.5f && K(0, -200, 0) == 1, "the landing (347 wide, its rims soft) and the hall have theirs (%g)", K(-480, 200, -1500));
    // 9:2: a platform with rails as high as she is, 307 over a round hall, a stair up to it, its far end at the hall's wall
    Room(), M.n = 0, CmQuad(&C, -2000, -1000, 2000, 3447, 0, 0), MmQuad(&M, -2000, -1000, 2000, 3447, 0, 0);
    for (i = 0; i < 9; ++i) CmQuad(&C, -160, 1000 + 80.0f * i, 160, 1080 + 80.0f * i, -34.0f * (i + 1), -34.0f * (i + 1));
    CmQuad(&C, -200, 1720, 200, 3447, -307, -307), MmQuad(&M, -200, 1720, 200, 3447, -307, -307);
    CmWall(&C, -200, 1720, -200, 3447, -650, -307), CmWall(&C, 200, 1720, 200, 3447, -650, -307), CmWall(&C, -2000, 3447, 2000, 3447, -900, 0);
    CHECK(Seen() && Lay(-307) >= 0 && K(-307, 0, 2600) > 0.95f, "the platform has its mist (%g)", K(-307, 0, 2600));
    for (most = 0, x = 280; x < 1200; x += 40) for (z = 1500; z < 3900; z += 50) most = fmaxf(most, fmaxf(K(-307, x, z), K(-307, -x, z)));
    CHECK(most == 0, "none in the air past its rails (%g)", most);
    for (most = 0, x = -900; x < 900; x += 40) most = fmaxf(most, K(-307, x, 3560));
    CHECK(most == 0, "nor behind the hall's wall (%g)", most);
    // without rails: soft over the rim, and short
    Room(), CmQuad(&C, -2000, -1000, 2000, 3447, 0, 0);
    for (i = 0; i < 9; ++i) CmQuad(&C, -160, 1000 + 80.0f * i, 160, 1080 + 80.0f * i, -34.0f * (i + 1), -34.0f * (i + 1));
    CmQuad(&C, -400, 1720, 400, 3447, -307, -307), M.n = 1, MmQuad(&M, -400, 1720, 400, 3447, -307, -307);
    CHECK(Seen() && K(-307, 0, 2600) > 0.95f && K(-307, 480, 2600) == 0 && K(-307, 360, 2600) < 0.9f, "a rim without a rail (%g, %g)", K(-307, 360, 2600), K(-307, 480, 2600));
    // a ledge that touches the gallery is part of it, one across the hall at its height is not
    Room(), M.n = 0, CmQuad(&C, -900, -900, 900, 900, 0, 0), Stair(-150, 150, 100, 0, 16, 32, 50), CmQuad(&C, -900, 900, 900, 2600, -512, -512), CmQuad(&C, -900, 700, -500, 900, -540, -540), CmQuad(&C, 500, -900, 900, -600, -500, -500);
    MmQuad(&M, -900, -900, 900, 900, 0, 0), MmQuad(&M, -900, 900, 900, 2600, -512, -512), MmQuad(&M, -900, 700, -500, 900, -540, -540), MmQuad(&M, 500, -900, 900, -600, -500, -500);
    CHECK(Seen() && K(-512, -700, 840) > 0.7f && K(-512, 700, -750) == 0, "a ledge at the gallery, one across the hall (%g, %g)", K(-512, -700, 840), K(-512, 700, -750));
    F.out = 1;  // v3.109.0 MIST: and the same under the open sky (4:21, the round roof)
    CHECK(Seen() && K(-512, 0, 1700) > 0.95f && K(-512, 700, -750) == 0, "under the open sky: the gallery %g, the ledge across it %g", K(-512, 0, 1700), K(-512, 700, -750));
    F.out = 0;
}
// v3.109.0 MIST: rounded ground (the Forest World): the mist lies on the hill that is DRAWN, also beside the path, and on no tree, stump or lid
static float HillY(float z) { return z < 0 ? -0.9f * z : z < 3000 ? -260.0f * sinf(z * 3.14159f / 3000.0f) : -0.9f * (z - 3000.0f); }  // (a dip before it, 0.9 = 42 degrees; a bank behind it)
static float Ground(float x, float z) { float y = 1e9f; if (F.n && F.L[F.n - 1].ground) FfdAt(&F, &F.L[F.n - 1], x, z, &y); return y; }
static void Hill(int lids)
{
    int i;
    Room(), M.n = 0;
    for (i = 0; i < 30; ++i) CmQuad(&C, -400, 100.0f * i, 400, 100.0f * (i + 1), HillY(100.0f * i), HillY(100.0f * (i + 1))), CmSoil(&C);
    for (i = -5; i < 35; ++i) MmQuad(&M, -1000, 100.0f * i, 1000, 100.0f * (i + 1), HillY(100.0f * i), HillY(100.0f * (i + 1)));
    MmQuad(&M, 500, 1300, 740, 1540, HillY(1420) - 70, HillY(1420) - 70);     // a stump beside the path, a step over the ground
    MmQuad(&M, -900, 600, -500, 1000, HillY(800) - 420, HillY(800) - 420);    // a tree's crown
    if (lids) CmQuad(&C, -400, -100, 400, 900, -620, -620), CmQuad(&C, -400, 1800, 400, 2900, -900, -1200), CmSoil(&C);  // nothing is drawn there: a level one, one of soil at a slope
}
static void TestHill(void)
{
    float x, z, off = 0, jump = 0, was;
    int lids;
    F.out = 0;
    for (lids = 0; lids < 2; ++lids) {
        Hill(lids); CHECK(Seen() && F.n == 1 && F.L[0].ground, "a hill%s: its ground and nothing else (%d layers)", lids ? " with lids over it" : "", F.n);
        for (off = jump = 0, x = -850; x <= 850; x += 50)
            for (was = Ground(x, -400), z = -400; z <= 3400; z += 20) {
                const float y = Ground(x, z);
                off = fmaxf(off, fabsf(y - HillY(z))), jump = fmaxf(jump, fabsf(y - was)), was = y;
            }
        CHECK(off < 30.0f, "the mist lies on the drawn hill, also past the path (%.0f off)", off);
        CHECK(jump < 24.0f, "without a step (%.0f in 20 units)", jump);
        CHECK(fabsf(Ground(620, 1420) - HillY(1420)) < 20, "not on the stump (%.0f over the ground)", HillY(1420) - Ground(620, 1420));
        CHECK(fabsf(Ground(-700, 800) - HillY(800)) < 20, "nor on the tree (%.0f over the ground)", HillY(800) - Ground(-700, 800));
    }
    // F: the bank rises past the eye: the mist goes up it, also over the horizon (it ended in a level line at the height of the eye)
    Hill(0), Seen();
    {
        const float feet[3] = { 0, HillY(2500), 2500 }, eye[3] = { 0, feet[1] - 150, 2300 };
        const float V[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, -eye[0], -eye[1], -eye[2], 1 }, P[16] = { 1, 0, 0, 0, 0, -1.8f, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0 };
        const FogFloorT fl = kFogFloor[FOG_GR_LOW];
        static FogGroundT g;
        FogRayT ray;
        float a, was = -1, most = 0;
        CHECK(FogGroundSetup(FOG_GR_LOW, V, P, feet, 200, 0, 0, &g) == 1, "the camera is taken");
        FogGroundPlace(&g, feet[1], 1, 0), FogGroundField(&g, &F, 0), FogGroundFloor(&g, &fl);
        CHECK(g.fld == &F, "the room's map is asked");
        for (z = 3050; z <= 3440; z += 10) {  // up the bank: her line of sight to it, what hides the place it meets
            const float w = z - eye[2], y = (HillY(z) - eye[1]) / w;  // (down is positive)
            FogRayMake(&g, 0.5f, 0.5f + 0.5f * 1.8f * y, &ray);
            CHECK(fabsf(ray.m - y) < 1e-3f, "the ray (%g, %g)", ray.m, y);
            a = ray.fn ? FogFieldHide(&g, &ray, w - 2) : 0;
            CHECK(a > 0.3f, "mist on the bank at z %.0f, %.0f over the eye (%.2f)", z, eye[1] - HillY(z), a);
            most = was < 0 ? 0 : fmaxf(most, fabsf(a - was)), was = a;
        }
        CHECK(most < 0.12f, "without a line across it (%.2f in 10 units)", most);
    }
    // a room of level floors with one ramp: no second mist over the whole room at the ramp's height
    Room(), M.n = 0, CmQuad(&C, -2000, -2000, 2000, 2000, 0, 0), CmQuad(&C, -300, 2000, 300, 3000, -40, -190), CmQuad(&C, -300, 3000, 300, 3600, -190, -190);
    MmQuad(&M, -2000, -2000, 2000, 2000, 0, 0), MmQuad(&M, -300, 2000, 300, 3000, -40, -190), MmQuad(&M, -300, 3000, 300, 3600, -190, -190);
    CHECK(Seen() && F.L[F.n - 1].ground && FfdAt(&F, &F.L[F.n - 1], 0, 2700, NULL) > 0.9f, "the ramp has its mist");
    for (off = 0, x = -1900; x < 1900; x += 100) for (z = -1900; z < 1800; z += 100) off = fmaxf(off, FfdAt(&F, &F.L[F.n - 1], x, z, NULL));
    CHECK(off < 0.05f && K(0, 0, 0) == 1, "and the hall only its own (%.2f)", off);
}
// v3.109.0 MIST: 5:18: floors at 320, 285 and 256 are one floor with kerbs, not two mists; and the line where the room ends beside the void
static void TestKerbs(void)
{
    const FfdLayer l = { 0 };
    float t, a, lo = 1e9f, hi = -1e9f;
    int i, j;
    F.out = 0;
    Room(), M.n = 0;
    CmQuad(&C, -1000, -600, -700, 600, 320, 320), CmQuad(&C, -700, -600, 0, 600, 285, 285), CmQuad(&C, 0, -600, 1000, 600, 256, 256);
    MmQuad(&M, -1000, -600, -700, 600, 320, 320), MmQuad(&M, -700, -600, 0, 600, 285, 285), MmQuad(&M, 0, -600, 1000, 600, 256, 256);
    CHECK(Seen() && F.n == 1 && F.L[0].y == 285, "floors a kerb apart: one mist (%d layers)", F.n);
    CHECK(K(285, 250, 0) > 0.9f && K(285, -850, 0) > 0.9f, "on all of them");
    memset(&F, 0, sizeof F), F.nx = F.nz = 40, F.cell = 40;
    for (j = 0; j < 40; ++j) for (i = 0; i < 40; ++i) if (i + j < 40 && i >= 10) F.bed[(j * 40 + i) >> 3] |= 1 << ((j * 40 + i) & 7);
    for (a = -200; a <= 200; a += 5) {  // across the slanting edge, side by side
        for (t = 200; t > -200 && !FfdBed(&F, &l, 1000 + a + 0.7071f * t, 600 - a + 0.7071f * t); t -= 1) {}
        lo = fminf(lo, t), hi = fmaxf(hi, t);
    }
    CHECK(hi - lo < 14, "a slanting edge has no steps (%.0f units)", hi - lo);
    CHECK(FfdBed(&F, &l, 405, 300) && !FfdBed(&F, &l, 395, 300), "a straight one lies where the floor ends, half a cell past the last middle");
}
// v3.123.0 MIST: the mist's end over the void, seen from beyond the floor's edge (the camera behind a wall that is not drawn from there): it thins out, over more than a column
// of the sheet; what a camera over the floor sees past its far edge stays as it was
static FogGroundT s_vg;
static FogCurveT s_vc;
static void VoidCam(float ex, float ey, float ez)
{
    const float feet[3] = { 0, 0, ez + 400 }, V[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, -ex, -ey, -ez, 1 }, P[16] = { 1, 0, 0, 0, 0, -1.8f, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0 };
    const FogFloorT fl = kFogFloor[FOG_GR_LOW];
    const FogWeightT wt = FogWeightPick(1);
    CHECK(FogGroundSetup(FOG_GR_LOW, V, P, feet, 400, 0, 0, &s_vg) == 1, "the camera is taken");
    FogGroundPlace(&s_vg, 0, 1, 0), FogGroundField(&s_vg, &F, 0), FogGroundFloor(&s_vg, &fl), s_vg.voidW = 1;  // (1: no haze, the mist alone)
    CHECK(s_vg.fld == &F, "the room's map is asked");
    FogCurveMakeW(&wt, 400, 1, 1, 1, &s_vc);
}
static float VoidHid(float X, float Y, float *plain)  // what hides a pixel with nothing behind it, on the ray (X right, Y down, 1); plain: by the last floor passed over alone
{
    const float xf = 0.5f + 0.5f * X, yf = 0.5f + 0.9f * Y;
    FogRayT r;
    float w, a, top;
    FogRayMake(&s_vg, xf, yf, &r), w = FogFieldLeave(&s_vg, X, Y, &r);
    top = FogCurveCap(&s_vc), a = FogCurveAt(&s_vc, s_vg.voidW), a = a < top ? a : top;
    if (plain) *plain = top - (top - a) * (1.0f - (w > 0.0f ? FogRayHide(&s_vg, &r, w) : 0.0f));
    return 1.0f - FogRayVoid(&s_vc, &s_vg, &r, xf, yf);
}
static void TestVoidEnd(void)
{
    float X, Y, a, b, was, step = 0, col = 0, out = 0, in = 0, off = 0, most = 0, none;
    int n = 0;
    F.out = 0;
    Room(), M.n = 0, CmQuad(&C, -400, 0, 400, 2000, 0, 0), MmQuad(&M, -400, 0, 400, 2000, 0, 0), CmQuad(&C, 3000, 0, 3400, 400, -900, -900), MmQuad(&M, 3000, 0, 3400, 400, -900, -900);
    CHECK(Seen() && K(0, 0, 1000) > 0.9f, "a floor with nothing round it");
    VoidCam(900, -300, 0), none = VoidHid(0.9f, 0.3f, NULL);  // 500 beside its edge, looking along it
    for (Y = 0.2f; Y < 0.45f; Y += 0.01f)
        for (was = -1, X = -0.95f; X < 0.95f; X += 0.005f) {
            a = VoidHid(X, Y, NULL), most = fmaxf(most, a), step = was < 0 ? step : fmaxf(step, fabsf(a - was)), was = a;
            col = fmaxf(col, fabsf(a - VoidHid(X + 0.066f, Y, NULL)));                       // (a column of the sheet near the picture's middle)
            if (900 + X * 300 / Y < 400 - 60) in = fmaxf(in, 1.0f - a), ++n;                  // (on the floor: all of it, as before)
            if (900 + X * 300 / Y > 400 + 450) out = fmaxf(out, fabsf(a - none));             // (far beside it: none)
        }
    CHECK(n > 100 && most - none > 0.4f, "the mist is in the picture (%d, %.2f over %.2f)", n, most, none);
    CHECK(step < 0.15f * (most - none), "its end has no line (%.2f in a two-hundredth of the picture, of %.2f)", step, most - none);
    CHECK(col < 0.75f * (most - none), "nor is it over within one column of the sheet (%.2f of %.2f)", col, most - none);
    CHECK(out < 0.02f, "and far beside the floor there is none (%.2f)", out);
    VoidCam(0, -300, 200);  // over the floor: past its far edge and its sides
    for (n = 0, Y = -0.2f; Y < 0.9f; Y += 0.02f) for (X = -0.95f; X < 0.95f; X += 0.05f) a = VoidHid(X, Y, &b), off = fmaxf(off, fabsf(a - b)), n += b > none + 0.1f;
    CHECK(n > 100 && off < 1e-5f, "from over the floor nothing has changed (%.4f)", off);
}
// v4.8.0 EDGE: the user's 3:03: "bleeding of Low Mist through some upper floors", and in the whole Forest "jittery when turning the camera"
static void EdgeCam(const float *eye, const float *feet, float yaw, FogGroundT *g)  // (yaw 0: along +z)
{
    const float s = sinf(yaw), c = cosf(yaw), P[16] = { 1, 0, 0, 0, 0, -1.8f, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0 };
    const float V[16] = { c, 0, s, 0, 0, 1, 0, 0, -s, 0, c, 0, -(eye[0] * c - eye[2] * s), -eye[1], -(eye[0] * s + eye[2] * c), 1 };
    CHECK(FogGroundSetup(FOG_GR_LOW, V, P, feet, 400, 0, 0, g) == 1, "the camera is taken");
    FogGroundPlace(g, feet[1], 1, 0);
}
static void TestEdge(void)
{
    float z, was, step = 0;
    int i, wall;
    F.out = 0;
    for (wall = 0; wall < 2; ++wall) {  // a hall with an upper floor over its one half; the collision file has a wall at the edge, as high as the room; drawn it is only the second time
        Room(), M.n = 0, CmQuad(&C, -1500, -1500, 1500, 1500, 0, 0), MmQuad(&M, -1500, -1500, 1500, 1500, 0, 0);
        CmQuad(&C, -1500, -1500, 1500, 0, -640, -640), MmQuad(&M, -1500, -1500, 1500, 0, -640, -640), CmWall(&C, -1500, 0, 1500, 0, -1800, 0);
        if (wall) MmQuad(&M, -1500, 0, 1500, 0.01f, -1800, 0);
        CHECK(Seen() && F.n == 2 && K(0, 0, 700) == 1 && K(-640, 0, -700) == 1, "two floors, each with its mist (%d)", F.n);
        for (step = 0, was = K(-640, 0, -700), z = -700; z < 300; z += 10) step = fmaxf(step, fabsf(K(-640, 0, z) - was)), was = K(-640, 0, z);
        CHECK(K(-640, 0, 60) == 0, "none of it past the edge (%g)", K(-640, 0, 60));
        if (wall) CHECK(K(-640, 0, -110) > 0.95f, "up to a drawn wall (%g)", K(-640, 0, -110));
        else {
            CHECK(K(-640, 0, -30) < 0.15f && K(-640, 0, -260) > 0.95f, "a margin before the edge (%g, %g)", K(-640, 0, -30), K(-640, 0, -260));
            CHECK(K(-640, 0, -95) > 0.15f && K(-640, 0, -95) < 0.95f && step < 0.14f, "and no rim (%g; %.2f in 10 units)", K(-640, 0, -95), step);
        }
    }
    {   // from the hall, a little over the upper floor: no mist on any ray before the edge is reached
        const float feet[3] = { 0, 0, 500 }, eye[3] = { 0, -500, 900 };
        const FogFloorT fl = kFogFloor[FOG_GR_LOW];
        static FogGroundT g;
        float most = 0, some = 0, x, y;
        Room(), M.n = 0, CmQuad(&C, -1500, -1500, 1500, 1500, 0, 0), MmQuad(&M, -1500, -1500, 1500, 1500, 0, 0);
        CmQuad(&C, -1500, -1500, 1500, 0, -640, -640), MmQuad(&M, -1500, -1500, 1500, 0, -640, -640), CmWall(&C, -1500, 0, 1500, 0, -1800, 0);
        CHECK(Seen() && F.n == 2, "two floors (%d)", F.n);
        EdgeCam(eye, feet, 3.14159265f, &g), FogGroundField(&g, &F, 0), FogGroundFloor(&g, &fl);
        CHECK(g.fld == &F, "the room's map is asked");
        if (!g.fld) return;
        for (y = -0.2f; y < -0.16f; y += 0.004f)
            for (x = -0.6f; x < 0.61f; x += 0.05f) {
                FogRayT r;
                FogRayMake(&g, 0.5f + 0.5f * x, 0.5f + 0.9f * y, &r);
                for (i = 1; i < r.fn; ++i) {
                    if (r.fw[i] > 900 && r.fw[i - 1] < 900) most = fmaxf(most, r.fa[i - 1] + (r.fa[i] - r.fa[i - 1]) * (890 - r.fw[i - 1]) / (r.fw[i] - r.fw[i - 1]));
                    some = fmaxf(some, r.fa[i]);
                }
            }
        CHECK(some > 0.1f && most < 0.02f, "no mist before the edge (%.3f; %.2f behind it)", most, some);
    }
}
// the place at screen xf, yf and depth w, dark (20 of 255), with the sheet over it as the card draws it: fog of 150, every slice rounded to whole levels
static float SheetAt(const FogSheetT *s, int n, float xf, float yf, float w)
{
    int i, r = 0, q = 0;
    float lev = 20, u, v;
    while (r < s->nr - 2 && s->yf[r + 1] < yf) ++r;
    while (q < s->nc - 2 && s->xf[q + 1] < xf) ++q;
    u = (xf - s->xf[q]) / (s->xf[q + 1] - s->xf[q]), v = (yf - s->yf[r]) / (s->yf[r + 1] - s->yf[r]);
    for (i = 0; i < n; ++i) {
#define AT(a) ((a[i][r][q] * (1 - u) + a[i][r][q + 1] * u) * (1 - v) + (a[i][r + 1][q] * (1 - u) + a[i][r + 1][q + 1] * u) * v)
        if (r >= s->r0[i] && AT(s->iw) > 1 / w) lev = floorf(lev + (150 - lev) * AT(s->k) / 255 + 0.5f);
#undef AT
    }
    return lev;
}
static void TestTurn(void)
{
    static FogSheetT s;
    static FogGroundT g;
    static float was[2][64][64], d[64][64];
    const FogFloorT fl = kFogFloor[FOG_GR_LOW];
    FogWeightT wt = FogWeightPick(1);
    const float feet[3] = { 0, HillY(900), 900 };
    FogCurveT c;
    FogPlanT p;
    int t, i, j, k, n = 0, odd = 0;
    double sum = 0;
    float most = 0, fog = 0;
    wt.haze = 0.09f;  // (Low Mist: little over the mist)
    F.out = 0, Hill(0), Seen();
    for (t = 0; t < 32; ++t) {  // she stands, the camera turns round her, a quarter of a degree a picture
        const float a = 0.3f + 0.0043633f * (float)t, eye[3] = { feet[0] - 400 * sinf(a), feet[1] - 190, feet[2] - 400 * cosf(a) };
        EdgeCam(eye, feet, a, &g), FogGroundField(&g, &F, 0), FogGroundFloor(&g, &fl), FogCurveMakeW(&wt, 400, 1, 1, 1, &c);
        FogMistPlan(&c, 0, &p), FogSheetMake(&c, &g, &p, 0, 0, 1, 1, 0, &s);
        if (!t) CHECK(g.fld == &F && p.nh > 0 && p.nh < 20, "Low Mist, and the room's map is asked");
        for (i = 0; i < p.n; ++i)  // a slice has one alpha on every ray that goes on behind it
            for (j = 0; j < s.nr; ++j)
                for (k = 0; k < s.nc && i + 1 < p.n; ++k) odd += s.k[i + 1][j][k] > 0 && s.k[i][j][k] != (float)s.amax[i];
        for (i = 0; i < 64; ++i)
            for (j = 0; j < 64; ++j) {  // places on the ground, up to the crest
                const float x = -640 + 20.0f * (float)i, z = 960 + 8.0f * (float)j, y = HillY(z), dx = x - eye[0], dz = z - eye[2], w = dx * sinf(a) + dz * cosf(a);
                const float xf = 0.5f + 0.5f * (dx * cosf(a) - dz * sinf(a)) / w, yf = 0.5f + 0.9f * (y - eye[1]) / w;
                const float v = xf > 0.02f && xf < 0.98f && yf > 0.02f && yf < 0.98f ? SheetAt(&s, p.n, xf, yf, w - 1) : -1;
                d[i][j] = t > 1 && v >= 0 && was[0][i][j] >= 0 && was[1][i][j] >= 0 ? v - 2 * was[1][i][j] + was[0][i][j] : 1000;
                if (v > fog) fog = v;
                was[0][i][j] = was[1][i][j], was[1][i][j] = v;
            }
        for (i = 2; i < 62; ++i)
            for (j = 2; j < 62; ++j) {  // over a patch of 100 by 40 units: what comes and goes there together (not a slice's thin line that creeps over the ground)
                float all = 0;
                for (k = 0; k < 25; ++k) all = d[i - 2 + k % 5][j - 2 + k / 5] < 900 ? all + d[i - 2 + k % 5][j - 2 + k / 5] : 1e9f;
                if (all < 1e8f) all = fabsf(all) / 25, sum += all, most = fmaxf(most, all), ++n;
            }
    }
    CHECK(n > 20000 && fog > 60, "there is mist to see (%d, %.0f)", n, fog);
    CHECK(sum / (n ? n : 1) < 0.15f, "it stands still on the ground as the camera turns (%.3f levels a picture; v4.7.0: 0.28)", sum / (n ? n : 1));
    CHECK(most < 6, "nowhere does a patch jump (%.1f levels)", most);
    CHECK(odd < 5000, "a slice is as thick on one ray as on the next (%d vertices; v4.7.0: 657851)", odd);
}
int main(void)
{
    const float dt = 1.0f / 60.0f;
    const FflZone *z;
    int i, hz;
    TestSeen();  // v3.93.1 MIST
    TestUpper();  // v3.95.1 MIST
    TestHill();  // v3.109.0 MIST
    TestKerbs(), TestVoidEnd();
    TestEdge(), TestTurn();  // v4.8.0 EDGE
    if (getenv("SEEN")) { printf("%d checks, %d failed\n", g_n, g_fail); return g_fail != 0; }
    // one level floor: her feet to the bit, whatever they are near it
    Room(), CmQuad(&C, -500, -500, 500, 500, 0.0095f, 0.0095f);
    CHECK(Build() && R.nZone == 1 && R.zone[0].n == 1 && R.zone[0].even, "one level floor");
    CHECK(At(0, 0.0095f, 0, 1, dt) == 0.0095f && S.k == 1.0f && !S.above, "her feet");
    for (i = 0; i < 200; ++i) { const float y = 0.0095f + 0.6f * sinf(0.3f * i); CHECK(At(2.0f * i, y, 0, 0, dt) == y && S.k == 1.0f, "still her feet"); }
    CHECK(At(0, -14.99f, 0, 1, dt) == -14.99f, "Room 302's first person: 15 over the floor, as today");
    At(0, 0.0095f, 0, 1, dt);
    CHECK(At(0, -120.0f, 0, 0, dt) == 0.0095f && S.k == 1, "lifted off the floor: it stays there");
    // nothing known / open ground: her feet, calmly
    R.ok = 0;
    CHECK(At(0, 5, 0, 1, dt) == 5, "nothing known: her feet");
    // two storeys with a stair (the Building's: 800 up, steps of 32) and a landing half way
    Room(), CmQuad(&C, -600, -1200, 600, 3200, 0, 0), Stair(-150, 150, 400, 0, 12, 32, 50);
    CmQuad(&C, -150, 1000, 150, 1300, -400, -400), Stair(-150, 150, 1300, -400, 13, 400.0f / 13, 50);
    CmQuad(&C, -600, 1950, 600, 3200, -800, -800), CmQuad(&C, 500, -1200, 580, -1000, -180, -180);  // (+ a table)
    CHECK(Build(), "read");
    z = Zone(0, 0, 0);
    CHECK(z && z->n == 2 && z->y[0] == 0 && z->y[1] == -800, "two real floors (%d), the landing and the table are none", z ? z->n : -1);
    for (hz = 30; hz <= 240; hz *= 2) {
        const float d = 1.0f / hz, sp = 330.0f;  // up and down at a run
        float y, zz, ky = 0, worst = 0, solid = 0, was = 0, low = 1;
        int moved = 0, dir;
        At(0, 0, 0, 1, d);
        for (dir = 1; dir >= -1; dir -= 2)
            for (zz = dir > 0 ? 0.0f : 2600.0f; dir > 0 ? zz < 2600.0f : zz > 0.0f; zz += dir * sp * d) {
                y = zz < 400 ? 0 : zz < 1000 ? -32 * floorf((zz - 400) / 50 + 1) : zz < 1300 ? -400 : zz < 1950 ? -400 - 400.0f / 13 * floorf((zz - 1300) / 50 + 1) : -800;
                was = S.y, At(0, y, zz, 0, d);
                if (S.k > 0.0f && was != S.y && ky > 0.0f) ++moved;  // it moved while it was to be seen
                ky = S.k, low = S.k < low ? S.k : low;
                if (y > -790 && dir > 0) CHECK(S.y == 0 && S.k == 1, "going up: the layer stays on the lower floor (%g at %g)", S.y, y);
                if (S.k > 0 && y - S.y > solid) solid = y - S.y;  // she is under the layer's floor by this
                if (dir < 0 && y > -600) CHECK(S.y == 0, "going down: the lower floor's layer long before she is down (%g at %g)", S.y, y);
                if (fabsf(S.y - 0) > worst && fabsf(S.y + 800) > worst) worst = fabsf(S.y - 0) < fabsf(S.y + 800) ? fabsf(S.y) : fabsf(S.y + 800);
            }
        CHECK(!moved, "%d Hz: it slid %d times", hz, moved);
        CHECK(worst == 0, "%d Hz: never between two floors (%g)", hz, worst);
        CHECK(low < 0.05f && S.k == 1.0f, "%d Hz: faded out and in", hz);
        CHECK(solid < 330.0f, "%d Hz: under the upper floor's layer by %g while it is seen", hz, solid);
        CHECK(S.fades % 2 == 0, "one change up, one down");
    }
    // the change takes about a second; above says the upper floor has one below it
    At(0, 0, 0, 1, dt);
    for (i = 0; i < 50; ++i) At(0, -800.0f * i / 50, 2500, 0, dt);
    for (i = 0, At(0, -800, 2500, 0, dt); (S.k < 1.0f || S.y != -800) && i < 200; ++i) At(0, -800, 2500, 0, dt);
    CHECK(i > 50 && i < 70 && S.above == 1, "a change takes a second (%d frames)", i);
    // back before it is over: the same floor comes back, nothing jumps
    At(0, -800, 1960, 1, dt);
    for (i = 0; i < 8; ++i) At(0, -700, 1900, 0, dt);
    CHECK(S.k > 0.4f && S.k < 0.6f && S.y == -800, "half faded");
    for (i = 0; i < 30; ++i) At(0, -800, 1960, 0, dt);
    CHECK(S.k == 1.0f && S.y == -800, "and back");
    // a door, a load, a teleport, a long gap, a cut-scene: at once
    CHECK(At(0, 0, 0, 1, dt) == 0 && S.k == 1, "cut");
    CHECK(At(0, -800, 2500, 0, dt) == -800 && S.k == 1, "a teleport");
    CHECK(At(0, -780, 2450, 0, 2.0f) == -800 && S.k == 1, "after a gap");
    CHECK(At(0, -256, 780, 1, dt) == 0 && S.k == 1, "a load on the stair: the floor below it");
    // terraces: a large one 160 up has its own layer, a small one has not; a kerb is no floor of its own; a small floor at the foot of a stair is
    Room(), CmQuad(&C, -1000, -1000, 1000, 1000, 0, 0), Stair(-100, 100, 1000, 0, 4, 32, 50), CmQuad(&C, -1000, 1200, 1000, 2000, -160, -160);
    CHECK(Build() && (z = Zone(0, 0, 0)) != NULL && z->n == 2 && z->y[1] == -160, "a large terrace");
    Room(), CmQuad(&C, -1000, -1000, 1000, 1000, 0, 0), Stair(-100, 100, 1000, 0, 4, 32, 50), CmQuad(&C, -300, 1200, 300, 1800, -160, -160);
    CHECK(Build() && (z = Zone(0, 0, 0)) != NULL && z->n == 1 && z->y[0] == 0 && !z->even, "a small terrace");
    Room(), CmQuad(&C, -500, -1000, 500, 1000, 0, 0), CmQuad(&C, -500, 1000, 500, 1300, 40, 40);
    CHECK(Build() && (z = Zone(0, 0, 0)) != NULL && z->n == 1 && z->y[0] == 0, "a kerb down: the larger of the two");
    At(0, 0, 900, 1, dt);
    for (i = 0; i < 60; ++i) CHECK(At(0, 40, 1100, 0, dt) == 0 && S.k == 1, "over the kerb nothing changes");
    Room(), CmQuad(&C, -500, -1000, 500, 400, -480, -480), Stair(-100, 100, 400, 0 - 480, 0, 0, 0);
    for (i = 0; i < 14; ++i) CmQuad(&C, -100, 400 + 50.0f * i, 100, 450 + 50.0f * i, -480 + 32.0f * (i + 1), -480 + 32.0f * (i + 1));
    CmQuad(&C, -200, 1100, 200, 1300, 0, 0);
    CHECK(Build() && (z = Zone(0, -480, 0)) != NULL && z->n == 2 && z->y[0] == 0, "the foot of the stair has a floor of its own");
    // open ground (a slope, a rolling meadow): follows, calmly, never far from her, exact when she stands
    Room();
    for (i = 0; i < 40; ++i) CmQuad(&C, -1000, 100.0f * i, 1000, 100.0f * (i + 1), 90 * sinf(0.3f * i) - 20.0f * i, 90 * sinf(0.3f * (i + 1)) - 20.0f * (i + 1));
    CHECK(Build() && (z = Zone(0, 0, 50)) != NULL && z->n == 0, "open ground");
    {
        float most = 0, stepL = 0, stepF = 0, was, fy = 0, t;
        At(0, 0, 0, 1, dt);
        for (t = 0; t < 3900; t += 5.5f) {
            const int k = (int)(t / 100);
            const float a = 90 * sinf(0.3f * k) - 20.0f * k, b = 90 * sinf(0.3f * (k + 1)) - 20.0f * (k + 1), y = a + (b - a) * (t / 100 - k), lift = 10 * sinf(0.4f * t);
            was = S.y, At(0, y + lift, t, 0, dt);
            CHECK(S.k == 1 && S.y - (y + lift) < 70.01f && S.y - (y + lift) > -40.01f, "near her feet (%g)", S.y - y - lift);
            if (t > 0) stepL = fmaxf(stepL, fabsf(S.y - was)), stepF = fmaxf(stepF, fabsf(y + lift - fy));
            fy = y + lift, most = fmaxf(most, fabsf(S.y - fy));
        }
        CHECK(stepL < 0.7f * stepF, "calmer than her feet (%.2f a frame, hers %.2f)", stepL, stepF);
        for (i = 0; i < 900; ++i) At(0, fy, 3890, 0, dt);
        CHECK(S.y == fy, "standing: her feet to the bit");
    }
    // broken files: refused, never a read past the end
    Room(), CmQuad(&C, -500, -500, 500, 500, 0, 0), CmQuad(&C, -500, 500, 500, 900, 0, 0);
    {
        static unsigned char b[sizeof C.f];
        unsigned seed = 7, k;
        CmFile(&C);
        for (i = 0; i < 20000; ++i) {
            memcpy(b, C.f, C.size);
            for (k = 0; k < 3; ++k) seed = seed * 1103515245u + 12345u, b[(seed >> 8) % C.size] = (unsigned char)(seed >> 24);
            if (FflBuild(&R, b, C.size)) FfdBuild(&F, &R, b, C.size);  // v3.91.2 MISTW: + the map
        }
        CHECK(!FflBuild(&R, C.f, 40) && !R.ok && !FflBuild(&R, NULL, 0), "refused");
        CHECK(Zone(0, 0, 0) == NULL, "then no floor is known");
    }
    TestMap();
    printf("fogfloor_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
