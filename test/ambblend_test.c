// v3.69 P3: native test of src\ambblend_sim.h (the ambient-stream blend hold), test\build_ambblend_test.cmd.
// A synthetic ambient track: one prop with a bone position (kind 4), a scale (kind 10), a quaternion (kind 1) and a 16-bit
// rotation (kind 13). A smooth loop passes; a loop's end that snaps a bone, a scale or a turn is held; NaN is held.
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../src/ambblend_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

enum { BLOCK = 0x200, OFS = 16 };
enum { O_POS = 0, O_SCL = 16, O_ROT = 32, O_R16 = 48 };
static unsigned char g_player[0xF0];
static unsigned char g_rec[8 + 4 * 8];
static int g_obj;
static void Put(int j, short type, short ofs) { short *c = (short *)(g_rec + 8 + j * 8); c[0] = type, c[1] = 0, c[2] = ofs, c[3] = 0; }
static void Setup(int version)
{
    short *r = (short *)g_rec;
    memset(g_player, 0, sizeof g_player);
    *(void **)(g_player + 0) = &g_obj, *(void **)(g_player + 8) = g_rec;
    r[0] = 1, r[1] = OFS, r[2] = 4, r[3] = 8;
    Put(0, 4, O_POS);
    Put(1, 10, O_SCL);
    Put(2, 1, O_ROT);
    Put(3, 13, O_R16);
    (void)version;
}
static void Block(unsigned char *b, float pos, float scl, float deg, float deg16)
{
    float *p = (float *)(b + OFS + O_POS), *s = (float *)(b + OFS + O_SCL), *q = (float *)(b + OFS + O_ROT);
    short *k = (short *)(b + OFS + O_R16);
    const float h = deg * 3.14159265f / 360.0f, h2 = deg16 * 3.14159265f / 360.0f;
    memset(b, 0, BLOCK);
    p[0] = pos, p[1] = 0, p[2] = 0, p[3] = 1;
    s[0] = s[1] = s[2] = scl, s[3] = 1;
    q[0] = 0, q[1] = sinf(h), q[2] = 0, q[3] = cosf(h);
    k[0] = 0, k[1] = (short)(sinf(h2) * 32767.0f), k[2] = 0, k[3] = (short)(cosf(h2) * 32767.0f);
}
static int Held(float p0, float s0, float d0, float e0, float p1, float s1, float d1, float e1, AbJudge *j)
{
    static unsigned char a[BLOCK], b[BLOCK];
    Block(a, p0, s0, d0, e0);
    Block(b, p1, s1, d1, e1);
    AbJudgeBlocks(g_player, a, b, 1, BLOCK, j);
    return AbHold(j);
}
int main(void)
{
    AbJudge j;
    AbRoom r;
    int i, held = 0;
    Setup(1);
    // a smooth loop: 3 u, 0.02 scale, 4 deg a pair: never held
    for (i = 0; i < 200; ++i)
        held += Held(i * 3.0f, 1.0f + 0.02f * (i % 10), i * 4.0f, i * 2.0f, (i + 1) * 3.0f, 1.0f + 0.02f * ((i + 1) % 10), (i + 1) * 4.0f, (i + 1) * 2.0f, &j);
    CHECK(held == 0, "a smooth loop held %d pairs", held);
    CHECK(j.channels == 4, "channels judged %d", j.channels);
    CHECK(fabsf(j.maxMove - 3.0f) < 0.01f, "max move %f", j.maxMove);
    // the loop's end snaps a bone back 120 u
    CHECK(Held(240, 1, 0, 0, 0, 1, 0, 0, &j) && j.nMove == 1 && j.nScale == 0 && j.nTurn == 0, "bone snap not held alone");
    CHECK(fabsf(j.maxMove - 240.0f) < 0.01f, "snap size %f", j.maxMove);
    // just under / over the thresholds
    CHECK(!Held(0, 1, 0, 0, 39.0f, 1, 0, 0, &j), "39 u held");
    CHECK(Held(0, 1, 0, 0, 41.0f, 1, 0, 0, &j), "41 u not held");
    CHECK(!Held(0, 1.0f, 0, 0, 0, 1.24f, 0, 0, &j), "scale step 0.24 held");
    CHECK(Held(0, 1.0f, 0, 0, 0, 1.30f, 0, 0, &j) && j.nScale == 1, "scale step 0.30 not held");
    CHECK(!Held(0, 1, 0, 0, 0, 1, 29.0f, 0, &j), "29 deg held");
    CHECK(Held(0, 1, 0, 0, 0, 1, 40.0f, 0, &j) && j.nTurn == 1, "40 deg not held");
    CHECK(Held(0, 1, 0, 0, 0, 1, 0, 40.0f, &j) && j.nTurn == 1, "16-bit 40 deg not held");
    CHECK(!Held(0, 1, 0, 0, 0, 1, 0, 25.0f, &j), "16-bit 25 deg held");
    // a quaternion and its negative are the same rotation: no turn
    {
        static unsigned char a[BLOCK], b[BLOCK];
        float *q;
        Block(a, 0, 1, 20, 0);
        memcpy(b, a, BLOCK);
        q = (float *)(b + OFS + O_ROT);
        q[0] = -q[0], q[1] = -q[1], q[2] = -q[2], q[3] = -q[3];
        AbJudgeBlocks(g_player, a, b, 1, BLOCK, &j);
        CHECK(!AbHold(&j) && j.maxTurn < 0.5f, "a sign-flipped quaternion read as a turn of %f", j.maxTurn);
    }
    // NaN is held (never blended)
    {
        static unsigned char a[BLOCK], b[BLOCK];
        Block(a, 0, 1, 0, 0);
        Block(b, 0, 1, 0, 0);
        ((float *)(b + OFS + O_POS))[0] = NAN;
        AbJudgeBlocks(g_player, a, b, 1, BLOCK, &j);
        CHECK(AbHold(&j), "NaN move not held");
    }
    // a channel past the block, and a size of 0: nothing judged, nothing held
    {
        static unsigned char a[BLOCK], b[BLOCK];
        Block(a, 0, 1, 0, 0);
        Block(b, 900, 1, 0, 0);
        AbJudgeBlocks(g_player, a, b, 1, 0x18, &j);
        CHECK(!AbHold(&j) && j.channels == 0, "a short block judged");
        AbJudgeBlocks(g_player, a, b, 1, 0, &j);
        CHECK(!AbHold(&j), "size 0 held");
    }
    // the version shift (version < 1: kind >= 0xD is +0x73): kind 13 then reads as 0x80 (not ours): not judged
    {
        static unsigned char a[BLOCK], b[BLOCK];
        Block(a, 0, 1, 0, 0);
        Block(b, 0, 1, 0, 80.0f);
        AbJudgeBlocks(g_player, a, b, 0, BLOCK, &j);
        CHECK(!AbHold(&j), "version 0 kind 13 judged as a rotation");
    }
    // the switch: AmbientStreamBlend=1 holds only the jumping pairs, 0 holds every pair
    CHECK(AbHoldT(1, 0) == 0 && AbHoldT(1, 1) == 1, "blend=1 rule");
    CHECK(AbHoldT(0, 0) == 1 && AbHoldT(0, 1) == 1, "blend=0 rule");
    // v3.69 fix 2 (AB-001): the hold applies only to an ambient stream; other track pairs pass unchanged, also with blend = 0
    {
        const void *cp = (const void *)0x1076CE0;
        int blend, held;
        CHECK(AbIsAmbient(cp, cp, 1) && AbIsAmbient(cp, cp, 7), "the cut-scene track player with gCutscene.ambient set is an ambient stream");
        CHECK(!AbIsAmbient(cp, cp, 0), "the cut-scene track player with ambient 0 (a story scene) is not");
        CHECK(!AbIsAmbient((const void *)0x1234, cp, 1) && !AbIsAmbient(NULL, cp, 1) && !AbIsAmbient(NULL, NULL, 1), "another / null player is not");
        for (blend = 0; blend <= 1; ++blend)
            for (held = 0; held <= 1; ++held) {
                CHECK(AbHoldFor(0, blend, held) == 0, "a non-ambient pair is never held (blend 0 or 1, held or not)");
                CHECK(AbHoldFor(1, blend, held) == AbHoldT(blend, held), "an ambient pair follows the blend rule");
            }
        CHECK(AbHoldFor(0, 0, 0) == 0 && AbHoldFor(1, 0, 0) == 1, "AmbientStreamBlend=0: held only for the ambient stream");
    }
    // the room figures
    AbRoomReset(&r);
    Held(0, 1, 0, 0, 5, 1, 0, 0, &j), AbRoomAdd(&r, &j);
    Held(0, 1, 0, 0, 100, 1, 50, 0, &j), AbRoomAdd(&r, &j);
    CHECK(r.pairs == 2 && r.heldPairs == 1 && r.pairsMove == 1 && r.pairsTurn == 1 && r.pairsScale == 0, "room figures");
    CHECK(fabsf(r.maxMove - 100.0f) < 0.01f && r.maxTurn > 49.0f && r.maxTurn < 51.0f, "room maxima %f %f", r.maxMove, r.maxTurn);
    printf("ambblend_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
