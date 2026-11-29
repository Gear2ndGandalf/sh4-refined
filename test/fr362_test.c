// v3.62 FR362: native test of the round's frame-rate logic, test\build_fr362_test.cmd.
// 1. A cut pair's pictures before its frame (src\cutrate_sim.h 3d CrGameIndex / CrCutPairT): the game picks the pair by
//    floor(frame + 0.01); played at 60 / 120 / 180 with a steady pace and a small jitter, v3.61's path (judged from t > 0)
//    draws pictures off the old shot (1 % of the cut away from the new shot), v3.62 none.
// 2. An actor put elsewhere by its own motion (3c CrRelJump / CrJumpSlots) and a lead that keeps a jumped slot whole
//    (CrLeadBlockEx), records of more than 128 channels (CR_CHAN_MAX: Henry's 154).
// 3. The drawn height's follow on stairs (src\stairsrun_sim.h): a run up and down flights at 30 / 60 / 120 / 180, v3.61's
//    k against v3.62's, compared with the 30 Hz game at every 30 Hz tick.
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include "../src/cutrate_sim.h"
#include "../src/stairsrun_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// ---------------------------------------------------------------- the synthetic stream (as fr361_test.c)
// slot 0 the camera (rec 0), slot 1 an actor (rec 1), slot 2 a big actor of 154 channels (rec 2: one position, the rest
// plain floats); a block = {magic, frame, data}
enum { OFS_CAM = 16, OFS_ACT = 96, OFS_BIG = 160, BLOCK = 0x600 };
enum { C_POS = 0, C_ROT = 16, C_FOV = 32 };
enum { BIG_N = 154 };
static unsigned char g_player[0xF0];
static unsigned char g_rec0[8 + 3 * 8], g_rec1[8 + 1 * 8], g_rec2[8 + BIG_N * 8];
static int g_dummyObj;
static void PutChan(unsigned char *rec, int j, short type, short index, short ofs)
{
    short *c = (short *)(rec + 8 + j * 8);
    c[0] = type, c[1] = index, c[2] = ofs, c[3] = 0;
}
static void SetupPlayer(void)
{
    short *r;
    int j;
    memset(g_player, 0, sizeof g_player);
    *(void **)(g_player + 0) = &g_dummyObj, *(void **)(g_player + 8) = g_rec0;
    *(void **)(g_player + 12) = &g_dummyObj, *(void **)(g_player + 20) = g_rec1;
    *(void **)(g_player + 24) = &g_dummyObj, *(void **)(g_player + 32) = g_rec2;
    r = (short *)g_rec0, r[0] = 1, r[1] = OFS_CAM, r[2] = 3, r[3] = 8;
    PutChan(g_rec0, 0, 0x81, 0, C_POS);
    PutChan(g_rec0, 1, 0x80, 0, C_ROT);
    PutChan(g_rec0, 2, 0x82, 0, C_FOV);
    r = (short *)g_rec1, r[0] = 2, r[1] = OFS_ACT, r[2] = 1, r[3] = 8;
    PutChan(g_rec1, 0, 4, 0, 0);
    r = (short *)g_rec2, r[0] = 3, r[1] = OFS_BIG, r[2] = BIG_N, r[3] = 8;
    PutChan(g_rec2, 0, 4, 0, 0);
    for (j = 1; j < BIG_N; ++j) PutChan(g_rec2, j, 8, (short)j, (short)(16 + 4 * j));
}
static void QuatY(float deg, float *q)
{
    const float h = deg * 3.14159265f / 360.0f;
    q[0] = 0.0f, q[1] = sinf(h), q[2] = 0.0f, q[3] = cosf(h);
}
// frame f: the camera dollies 12 u a frame (shot 1 elsewhere), the actor walks 8 u a frame, the big actor 10 u a frame;
// jumpAt >= 0: the actor is put 212 u away from frame jumpAt on (bd 45's frame 823); bigJumpAt the same for the big actor
static void MakeBlock(unsigned char *b, int f, int shot, int jumpAt, int bigJumpAt)
{
    float *cp = (float *)(b + OFS_CAM + C_POS), *ap = (float *)(b + OFS_ACT), *bp = (float *)(b + OFS_BIG);
    memset(b, 0, BLOCK);
    ((short *)b)[0] = (short)0xDE31, ((short *)b)[1] = (short)f;
    cp[0] = (shot ? 5000.0f : 0.0f) + 12.0f * f, cp[1] = -300.0f, cp[2] = shot ? -2000.0f : 100.0f, cp[3] = 1.0f;
    QuatY((shot ? 120.0f : 0.0f) + 0.5f * f, (float *)(b + OFS_CAM + C_ROT));
    *(float *)(b + OFS_CAM + C_FOV) = 0.7854f;
    ap[0] = 8.0f * f + (jumpAt >= 0 && f >= jumpAt ? 212.0f : 0.0f), ap[1] = 0.0f, ap[2] = 50.0f, ap[3] = 1.0f;
    bp[0] = 10.0f * f + (bigJumpAt >= 0 && f >= bigJumpAt ? 400.0f : 0.0f), bp[1] = 0.0f, bp[2] = 70.0f, bp[3] = 1.0f;
}

// ---------------------------------------------------------------- 1. the game's frame index and the early pictures
static void TestGameIndex(void)
{
    CHECK(CrGameIndex(210.0f) == 210 && CrGameIndex(211.0f) == 211, "a whole frame is its own index (%d %d)", CrGameIndex(210.0f), CrGameIndex(211.0f));
    CHECK(CrGameIndex(209.995f) == 210 && CrGameIndex(210.995f) == 211, "0.005 below a whole frame is already the next pair");
    CHECK(CrGameIndex(209.98f) == 209 && CrGameIndex(210.5f) == 210 && CrGameIndex(210.985f) == 210, "else the floor");
    CHECK(CrCutPairT(-0.006f, 1) == -0.006f && CrCutPairT(-0.006f, 0) == 0.0f && CrCutPairT(0.4f, 1) == 0.4f, "a cut pair's t");
    CHECK(CrCutPairT(sqrtf(-1.0f), 1) == 0.0f && CrCutPairT(5.0f, 1) == 0.0f, "a t from nowhere is 0");
}
// A camera cut 210 -> 211 played at `rate` through the game's own pair choice. ver 0: v3.61 (judged and led from t > 0 only),
// 1: v3.62 (judged at the first picture). Returns the largest distance of a shot-0 picture's camera from the old shot's own
// path (12 u a frame: x = 12 x frame), in u; *early = pictures of the cut pair with
// t < 0; jitter = the pictures' phase noise in frames (a steady pace keeps them near whole frames).
static float PlayCut(int rate, int ver, float phase, float jitter, int *early)
{
    unsigned char blocks[8][BLOCK], leadB[BLOCK];
    const double step = 30.0 / rate;
    double ideal = 206.0 + phase;
    float worst = 0.0f;
    int pic;
    SetupPlayer();
    for (pic = 0; pic < 8; ++pic) MakeBlock(blocks[pic], 205 + pic, 205 + pic >= 211, -1, -1);
    *early = 0;
    for (pic = 0; ideal < 211.6; ++pic, ideal += step) {
        const float frame = (float)(ideal + jitter * (((pic * 7919) % 13) / 6.0 - 1.0));
        const int idx = CrGameIndex(frame);
        const unsigned char *cur = blocks[idx - 205], *next = blocks[idx - 204], *two = next;
        float t = frame - (float)idx, x;
        if (idx == 210) {  // the cut pair
            const int judged = ver ? 1 : t > 0.0f;
            if (t < 0.0f) ++*early;
            if (judged) {
                CrLeadBlock(g_player, blocks[idx - 206], cur, leadB, BLOCK, 1, 1.0f, NULL);
                two = leadB;
                t = CrCutPairT(t, 1);
            }
        }
        x = ((const float *)(cur + OFS_CAM + C_POS))[0] + (((const float *)(two + OFS_CAM + C_POS))[0] - ((const float *)(cur + OFS_CAM + C_POS))[0]) * t;
        if (idx <= 210) {
            const float past = fabsf(x - 12.0f * frame);  // shot 0's camera dollies 12 u a frame: where it is at this frame
            if (past > worst) worst = past;
        }
    }
    return worst;
}
static void TestEarlyPictures(void)
{
    static const int kRates[] = { 60, 120, 180 };
    int i, p, early, hits61 = 0, hits62 = 0, earlyAll = 0;
    float worst61 = 0.0f, worst62 = 0.0f;
    for (i = 0; i < 3; ++i)
        for (p = 0; p < 200; ++p) {  // phases across a frame, a steady pace with 0.02 frames of noise (0.7 ms)
            const float phase = (float)p / 200.0f * (30.0f / kRates[i]);
            const float w61 = PlayCut(kRates[i], 0, phase, 0.02f, &early), w62 = PlayCut(kRates[i], 1, phase, 0.02f, &early);
            earlyAll += early;
            if (w61 > 1.0f) ++hits61;
            if (w62 > 1.0f) ++hits62;
            if (w61 > worst61) worst61 = w61;
            if (w62 > worst62) worst62 = w62;
        }
    printf("info: a 5000 u camera cut, 600 phases at 60 / 120 / 180: v3.61 drew a picture past the old shot in %d (up to %.1f u), "
           "v3.62 in %d; %d early pictures in all\n", hits61, worst61, hits62, earlyAll);
    CHECK(hits61 > 0 && worst61 > 20.0f, "v3.61's early pictures blend away from the new shot (%d runs, %.1f u)", hits61, worst61);
    CHECK(hits62 == 0 && worst62 < 1e-3f, "v3.62: no picture past the old shot's own path (%d, %.3f u)", hits62, worst62);
    CHECK(PlayCut(60, 1, 0.0f, 0.0f, &early) < 1e-3f && early == 0, "a pace exactly on whole frames: no early picture");
}

// ---------------------------------------------------------------- 2. actors put elsewhere
static void TestRelJump(void)
{
    CHECK(CrRelJump(212.0f, 1.5f) && CrRelJump(75.0f, 0.0f) && CrRelJump(149.0f, 8.9f), "bd 45 / ls 9 / ls 3: put elsewhere");
    CHECK(!CrRelJump(15.0f, 12.0f) && !CrRelJump(55.0f, 0.0f) && !CrRelJump(80.0f, 70.0f) && !CrRelJump(120.0f, 20.0f),
          "a walk, a small hop, a fast steady move, a fast start: no jump");
    CHECK(!CrRelJump(sqrtf(-1.0f), 1.0f), "NaN: the absolute rule's (not this one's)");
}
static void TestJumpSlots(void)
{
    unsigned char b[5][BLOCK], out[BLOCK];
    CrLead st;
    unsigned m;
    int f;
    SetupPlayer();
    for (f = 0; f < 5; ++f) MakeBlock(b[f], 821 + f, 0, 823, -1);  // the actor 212 u away from 823 on
    m = CrJumpSlots(g_player, b[0], b[1], b[2], BLOCK, 1, 1.0f);    // 822 -> 823: the jump
    CHECK(m == 2u, "the pair into the jump: slot 1 (mask %X)", m);
    CHECK(CrJumpSlots(g_player, NULL, b[1], b[2], BLOCK, 1, 1.0f) == 0, "without the block before: the absolute rule only (212 < 250)");
    CHECK(CrJumpSlots(g_player, b[1], b[2], b[3], BLOCK, 1, 1.0f) == 0, "the next pair (walking again): none");
    // the camera cuts at 823 -> 824 (bd 45): the lead from 822 -> 823 must not carry the actor's jump on
    CrLeadBlockEx(g_player, b[1], b[2], out, BLOCK, 1, 1.0f, 0u, &st);
    CHECK(fabsf(((const float *)(out + OFS_ACT))[0] - (8.0f * 824 + 212.0f + 212.0f)) < 1e-3f,
          "v3.61's lead carried the jump on: %.1f (another 212 u)", ((const float *)(out + OFS_ACT))[0]);
    m = CrJumpSlots(g_player, b[0], b[1], b[2], BLOCK, 1, 1.0f);
    CrLeadBlockEx(g_player, b[1], b[2], out, BLOCK, 1, 1.0f, m, &st);
    CHECK(!memcmp(out + OFS_ACT, b[2] + OFS_ACT, 16) && st.slotsHeld == 1, "v3.62: the jumped actor stays where cur put it (%d held)", st.slotsHeld);
    CHECK(fabsf(((const float *)(out + OFS_CAM + C_POS))[0] - 12.0f * 824) < 1e-3f && fabsf(st.camLead - 12.0f) < 1e-3f,
          "the camera still leads (12 u: %.2f)", st.camLead);
    CHECK(fabsf(((const float *)(out + OFS_BIG))[0] - 10.0f * 824) < 1e-3f, "a record of 154 channels is led too (%.1f)", ((const float *)(out + OFS_BIG))[0]);
    {   // the big actor put 400 u elsewhere: the judge sees it now (v3.61's 128-channel cap skipped the record)
        CrJudge j;
        for (f = 0; f < 3; ++f) MakeBlock(b[f], 900 + f, 0, -1, 902);
        CrJudgeBlocks(g_player, b[1], b[2], 1, 12.0f, &j);
        CHECK((j.mask & CR_CUT_OBJ) && j.objMove > 399.0f, "a 154-channel actor put 400 u away is judged (mask %X, %.0f u)", j.mask, j.objMove);
        CHECK(CR_CHAN_MAX >= 198, "the cap holds the tracks' largest record (198)");
    }
    {   // bounds: a channel past the size is left out of the jump test
        CHECK(CrJumpSlots(g_player, b[0], b[1], b[2], OFS_ACT + 8, 1, 1.0f) == 0, "a channel past the size is not read");
    }
}

// ---------------------------------------------------------------- 3. the stairs
// A run along a flight: the collision height steps 32 u every `tread` u of travel; a full run 26 u a 30 Hz tick
// (0x534590's (run + 1) x forward x 13), up (sign -1: y is down) or down. At `rate` (fixed: v3.62's k) for `secs`, sampled at
// every 30 Hz tick: the drawn height (samples), the snaps and the largest gap to the collision height at those ticks. Within
// one 30 Hz step (18.7 u at a full run) of the 30 Hz game is the same follow (the step lands at another moment of the tick).
#define STR_SAMPLES 240
static void RunFlight(int rate, int fixed, float tread, float sign, float secs, float *samples, int *snaps, float *maxGap)
{
    const float dt = 1.0f / (float)rate, fwd = 30.0f / (float)rate, run = 1.0f;
    const int ticks = (int)(secs * rate + 0.5f), per = rate / 30;
    float x = 0.0f, draw = 0.0f;
    int i, n = 0, sn;
    *snaps = 0;
    *maxGap = 0.0f;
    for (i = 0; i < ticks; ++i) {
        float pos;
        x += 26.0f * fwd;  // the move: per tick (rate-correct in the game: forward x 13 x (run + 1))
        pos = sign * 32.0f * floorf(x / tread);
        if (pos * sign > 32.0f * 14.0f) pos = sign * 32.0f * 14.0f;  // a flight of 14 treads, then a landing
        draw = StrFollowTick(draw, pos, StrRunK(run, fwd, rate, fixed), dt, &sn);
        *snaps += sn;
        if ((i + 1) % per == 0 && n < STR_SAMPLES) {  // at the 30 Hz ticks (what the 30 Hz game shows)
            samples[n++] = draw;
            if (fabsf(pos - draw) > *maxGap) *maxGap = fabsf(pos - draw);
        }
    }
}
static void TestStairsRun(void)
{
    static const int kRates[] = { 60, 120, 180 };
    static const float kTreads[] = { 32.0f, 40.0f, 48.0f, 64.0f, 96.0f };
    float s30[STR_SAMPLES], sN[STR_SAMPLES], g30, gN;
    int i, r, d, sn30, snN, failsOld = 0;
    CHECK(StrRunK(0.83f, 0.71f, 30, 1) == 0.83f * 0.71f && StrRunK(1.0f, 0.5f, 60, 1) == 1.0f && StrRunK(1.0f, 30.0f / 180, 180, 1) > 0.9999f,
          "k: the stock product at 30 (bit for bit), the stick amount at 60 / 180");
    CHECK(StrRunK(1.0f, 0.5f, 60, 0) == 0.5f, "v3.61's k at 60: half");
    for (d = 0; d < 5; ++d)
        for (i = 0; i < 2; ++i) {
            const float sign = i ? 1.0f : -1.0f;
            RunFlight(30, 1, kTreads[d], sign, 2.0f, s30, &sn30, &g30);
            for (r = 0; r < 3; ++r) {
                float worst = 0.0f;
                int k;
                RunFlight(kRates[r], 1, kTreads[d], sign, 2.0f, sN, &snN, &gN);
                for (k = 0; k < 60; ++k) if (fabsf(sN[k] - s30[k]) > worst) worst = fabsf(sN[k] - s30[k]);
                CHECK(snN == sn30 && (sn30 || worst <= 19.0f) && gN <= g30 + 19.0f,
                      "v3.62 at %d, treads of %.0f u, %s: snaps %d (30: %d), off the 30 Hz game by at most %.1f u, gap %.0f (30: %.0f)",
                      kRates[r], kTreads[d], i ? "down" : "up", snN, sn30, worst, gN, g30);
                RunFlight(kRates[r], 0, kTreads[d], sign, 2.0f, sN, &snN, &gN);
                if (snN > sn30) ++failsOld;
                if (kTreads[d] == 40.0f && i == 0)
                    printf("info: treads of 40 u (%.0f u/s up), at %d: v3.61 trails up to %.0f u with %d snap(s), v3.62 as 30 (%.0f u, %d)\n",
                           26.0f * 30.0f * 32.0f / 40.0f, kRates[r], gN, snN, g30, sn30);
            }
        }
    CHECK(failsOld > 0, "v3.61's k snaps where the 30 Hz game does not (%d runs)", failsOld);
}

int main(void)
{
    TestGameIndex();
    TestEarlyPictures();
    TestRelJump();
    TestJumpSlots();
    TestStairsRun();
    printf("fr362: %d check(s), %d failure(s)\n", g_n, g_fail);
    return g_fail != 0;
}
