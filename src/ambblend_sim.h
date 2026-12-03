// v3.69 P3 (R5.md F1-F4): pure logic of the ambient-stream blend hold (ratephase.inc AbAmbientC; test\ambblend_test.c).
// No game addresses here. An ambient stream (a looping prop / ghost scene track played in gameplay, game phase
// [0xFD5C20] = 0) holds one block per 30 Hz frame; at N > 30 the game blends the pair (cur, next) by t. A bone that
// snaps back inside one pair (a loop's end) is a one-picture snap at 30, but at N it is drawn blended over the in-between
// pictures: a skinned mesh stretches (the Subway escalator spikes). Such a pair is held at t = 0 (the stock moment).
// Story cut-scenes (phase 1) never come here. Needs cutrate_sim.h (CrDist3, CrQuatAngleDeg, CR_CHAN_MAX, CR_BLOCK_MAX).
#ifndef AMBBLEND_SIM_H
#define AMBBLEND_SIM_H
#include "cutrate_sim.h"

#define AB_MOVE 40.0f   // a kind-4 bone moved this far (u) in one block pair
#define AB_SCALE 0.25f  // a kind-10 scale component changed by this much
#define AB_TURN 30.0f   // a kind-1 / kind-13 rotation turned this far (degrees)

typedef struct { float maxMove, maxScale, maxTurn; int nMove, nScale, nTurn, channels; } AbJudge;
static int AbOver(float v, float thr) { return !(v <= thr); }  // NaN counts as over
// 1: the pair is held (any bone over a threshold)
static int AbHold(const AbJudge *j) { return j->nMove > 0 || j->nScale > 0 || j->nTurn > 0; }

static void AbJudgeBlocks(const unsigned char *player, const unsigned char *cur, const unsigned char *next, int version, int size,
                          AbJudge *out)
{
    int i, j;
    memset(out, 0, sizeof *out);
    if (size < 8 || size > CR_BLOCK_MAX) return;
    for (i = 0; i < 16; ++i) {
        const unsigned char *slot = player + i * 12;
        const unsigned char *rec;
        int ofs, n, cofs;
        if (!*(void *const *)slot) continue;
        rec = *(const unsigned char *const *)(slot + 8);
        if (!rec) continue;
        ofs = *(const short *)(rec + 2);
        n = *(const short *)(rec + 4);
        cofs = *(const short *)(rec + 6);
        if (ofs < 0 || n <= 0 || n > CR_CHAN_MAX) continue;
        for (j = 0; j < n; ++j) {
            const unsigned char *ch = rec + cofs + j * 8;
            int kind = *(const short *)ch;
            const int at = ofs + *(const short *)(ch + 4);
            if (version < 1 && kind >= 0xD) kind += 0x73;
            if (at < 4) continue;
            if (kind == 4) {
                float d;
                if (at + 16 > size) continue;
                d = CrDist3((const float *)(cur + at), (const float *)(next + at));
                ++out->channels;
                if (!(d <= out->maxMove)) out->maxMove = d;
                if (AbOver(d, AB_MOVE)) ++out->nMove;
            } else if (kind == 10) {
                const float *a = (const float *)(cur + at), *b = (const float *)(next + at);
                float d = 0.0f;
                int m;
                if (at + 16 > size) continue;
                for (m = 0; m < 3; ++m) {
                    const float dm = fabsf(b[m] - a[m]);
                    if (!(dm <= d)) d = dm;
                }
                ++out->channels;
                if (!(d <= out->maxScale)) out->maxScale = d;
                if (AbOver(d, AB_SCALE)) ++out->nScale;
            } else if (kind == 1 || kind == 13) {
                float t;
                if (kind == 1) {
                    if (at + 16 > size) continue;
                    t = CrQuatAngleDeg((const float *)(cur + at), (const float *)(next + at));
                } else {
                    const short *ps = (const short *)(cur + at), *ns = (const short *)(next + at);
                    float pq[4], nq[4];
                    int m;
                    if (at + 8 > size) continue;
                    for (m = 0; m < 4; ++m) pq[m] = ps[m] / 32768.0f, nq[m] = ns[m] / 32768.0f;
                    t = CrQuatAngleDeg(pq, nq);
                }
                ++out->channels;
                if (!(t <= out->maxTurn)) out->maxTurn = t;
                if (AbOver(t, AB_TURN)) ++out->nTurn;
            }
        }
    }
}

// What the hook does with t: blend = the hidden [Window] AmbientStreamBlend (1 = hold only the jumping pairs, 0 = every pair
// of an ambient stream is shown at t = 0, the stock 30 Hz steps). Returns 1 when t must be set to 0.
static int AbHoldT(int blend, int pairHeld) { return !blend || pairHeld; }
// v3.69 fix 2 (AB-001): the hold applies ONLY to an ambient stream: the cut-scene library's one track player (gCutscene.player.track,
// 0x1076CE0: the sole caller of DemoTrackPlayerUpdate is 0x4F2BB0) while gCutscene.ambient (0x1077550, CutsceneAmbientSet(1): "an in-world
// scene: no camera, lights, characters or skip") is set. Any other track pair passes unchanged, also with AmbientStreamBlend = 0.
static int AbIsAmbient(const void *player, const void *cutPlayer, int ambientFlag) { return player != 0 && player == cutPlayer && ambientFlag != 0; }
static int AbHoldFor(int ambient, int blend, int pairHeld) { return ambient && AbHoldT(blend, pairHeld); }

// Per-room figures (one line per room and stream)
typedef struct { int pairs, heldPairs, pairsMove, pairsScale, pairsTurn; float maxMove, maxScale, maxTurn; } AbRoom;
static void AbRoomReset(AbRoom *r) { memset(r, 0, sizeof *r); }
static void AbRoomAdd(AbRoom *r, const AbJudge *j)
{
    ++r->pairs;
    if (AbHold(j)) ++r->heldPairs;
    if (j->nMove) ++r->pairsMove;
    if (j->nScale) ++r->pairsScale;
    if (j->nTurn) ++r->pairsTurn;
    if (j->maxMove > r->maxMove) r->maxMove = j->maxMove;
    if (j->maxScale > r->maxScale) r->maxScale = j->maxScale;
    if (j->maxTurn > r->maxTurn) r->maxTurn = j->maxTurn;
}
#endif
