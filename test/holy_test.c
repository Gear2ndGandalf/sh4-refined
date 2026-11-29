// v3.62 HL362: the native test of the Saint Medallion's ward and the Holy Candle's flame (src/holy_sim.h; screenfx.inc
// HlHoly*). Build and run: test\build_holy_test.cmd. Also (tools\hl362_preview.py renders these into the mock-ups):
//   out\holy_test.exe --dump medal SECONDS FPS FILE    the medallion: calm 0..4.8 s, repelling 4.8..7.2 s, the flare fading
//                                                       1 s (SV_WARD_S), calm again
//   out\holy_test.exe --dump candle SECONDS FPS FILE   one candle, calm, the player standing in its mist
//   out\holy_test.exe --dump candleghost SECONDS FPS FILE   the same, a haunting in its reach 1 .. 4.5 s (the ghost reaction)
//   out\holy_test.exe --dump heat SECONDS FPS FILE     the candle under Thermal Vision
// The dump: "CAM ex ey ez tx ty tz fovy" (the camera the sim's billboards faced), then per frame "F t flare" and the calls:
// "T x y z k r g b" x 3 (a triangle) and "S x y z wr rot cell r g b a minPx" (a sprite).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../src/holy_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// ---- a recording output: bounds, sums, per-vertex checks
typedef struct {
    int tris, sprs, badK, badRgb, badPos, floorOnly, notWarm;
    float minY, maxY, maxR, sumK, maxK, sumR, sumG, sumB, sprA;
    float binK[12], sprMinY, sprP[3], highR, nearPlayerK;  // v3.62 HL362 (the candle's mist): k by tenths of 400 u, ...
    int binN[12], layerN[3], violet;
    float sp[256][4];  // the sprites (x, y, z, a) and their cells, for frame-to-frame matching
    int spc[256], spn;
    float c[3];  // the centre the horizontal reach is measured from
    float floorY;
    FILE *f;
} Rec;
static void RecV(Rec *r, const HlV *v)
{
    const float dx = v->p[0] - r->c[0], dz = v->p[2] - r->c[2], d = sqrtf(dx * dx + dz * dz);
    int j;
    if (!(v->k >= 0.0f && v->k <= 1.0001f)) ++r->badK;
    for (j = 0; j < 3; ++j)
        if (!(v->rgb[j] >= 0.0f && v->rgb[j] <= 1.0f)) ++r->badRgb;
    if (!HlFinite3(v->p)) ++r->badPos;
    if (v->rgb[0] < v->rgb[1] - 1e-3f || v->rgb[1] < v->rgb[2] - 1e-3f) ++r->notWarm;
    if (v->p[1] < r->minY) r->minY = v->p[1];
    if (v->p[1] > r->maxY) r->maxY = v->p[1];
    if (d > r->maxR) r->maxR = d;
    if (fabsf(v->p[1] - r->floorY) > 15.0f) r->floorOnly = 0;
    r->sumK += v->k;
    if (v->k > r->maxK) r->maxK = v->k;
    r->sumR += v->k * v->rgb[0];
    r->sumB += v->k * v->rgb[2];
    r->sumG += v->k * v->rgb[1];
    if (v->p[1] > r->floorY - 150.0f) {  // the candle's mist (and the pillar's foot): by distance, by layer, its colours
        const int b = (int)(d / 40.0f);
        if (b >= 0 && b < 12) r->binK[b] += v->k, ++r->binN[b];
        if (v->p[1] > r->floorY - 16.0f) ++r->layerN[0];
        else if (v->p[1] < r->floorY - 18.0f && v->p[1] > r->floorY - 34.0f) ++r->layerN[1];
        else if (v->p[1] < r->floorY - 50.0f && v->p[1] > r->floorY - 66.0f) ++r->layerN[2];
        if (v->k > 0.01f && v->rgb[2] > 0.8f * v->rgb[0]) ++r->violet;
    } else if (d > r->highR) {
        r->highR = d;  // the pillar's top: how far it sways off its line
    }
    {
        const float px = v->p[0] - (r->c[0] + 160.0f), pz = v->p[2] - r->c[2];
        if (px * px + pz * pz < 70.0f * 70.0f && v->p[1] > r->floorY - 80.0f) r->nearPlayerK += v->k;
    }
}
static void RecTri(HlOut *o, const HlV *a, const HlV *b, const HlV *c)
{
    Rec *r = (Rec *)o->ctx;
    ++r->tris;
    RecV(r, a), RecV(r, b), RecV(r, c);
    if (r->f)
        fprintf(r->f, "T %.2f %.2f %.2f %.4f %.3f %.3f %.3f %.2f %.2f %.2f %.4f %.3f %.3f %.3f %.2f %.2f %.2f %.4f %.3f %.3f %.3f\n",
                a->p[0], a->p[1], a->p[2], a->k, a->rgb[0], a->rgb[1], a->rgb[2], b->p[0], b->p[1], b->p[2], b->k, b->rgb[0], b->rgb[1],
                b->rgb[2], c->p[0], c->p[1], c->p[2], c->k, c->rgb[0], c->rgb[1], c->rgb[2]);
}
static void RecSpr(HlOut *o, const float p[3], float wr, float rot, int cell, const float rgb[3], float a, float minPx)
{
    Rec *r = (Rec *)o->ctx;
    ++r->sprs;
    r->sprA += a;
    if (p[1] < r->sprMinY) r->sprMinY = p[1];
    if (r->spn < 256) r->sp[r->spn][0] = p[0], r->sp[r->spn][1] = p[1], r->sp[r->spn][2] = p[2], r->sp[r->spn][3] = a, r->spc[r->spn++] = cell;
    r->sprP[0] += a * p[0], r->sprP[1] += a * p[1], r->sprP[2] += a * p[2];
    if (!(a >= 0.0f && a <= 1.6f)) ++r->badK;
    if (r->f)
        fprintf(r->f, "S %.2f %.2f %.2f %.2f %.3f %d %.3f %.3f %.3f %.4f %.2f\n", p[0], p[1], p[2], wr, rot, cell, rgb[0], rgb[1], rgb[2], a, minPx);
}
static void RecInit(Rec *r, HlOut *o, const float c[3], float floorY, const float eye[3], int triMax)
{
    memset(r, 0, sizeof *r);
    memset(o, 0, sizeof *o);
    memcpy(r->c, c, sizeof r->c);
    r->floorY = floorY;
    r->minY = r->sprMinY = 1e30f, r->maxY = -1e30f;
    r->floorOnly = 1;
    o->tri = RecTri, o->spr = RecSpr, o->ctx = r;
    o->triMax = triMax;
    if (eye) memcpy(o->eye, eye, sizeof o->eye), o->eyeOk = 1;
}

// the scenes (the player's feet at the origin, the camera behind her and above: the user's Height 300 / TiltDown 15)
static const float kFeet[3] = { 0.0f, 0.0f, 0.0f }, kChest[3] = { 0.0f, -248.0f, 14.0f };
static const float kEye[3] = { 0.0f, -420.0f, 520.0f }, kTarget[3] = { 0.0f, -150.0f, 0.0f };
static const float kCandle[3] = { 0.0f, -80.0f, 0.0f };  // the holy snapshot's point (80 above the floor at y 0)
static const float kEyeC[3] = { 0.0f, -560.0f, 980.0f }, kTargetC[3] = { 0.0f, -120.0f, 0.0f };
static const float kEyeH[3] = { 0.0f, -230.0f, 330.0f }, kTargetH[3] = { 0.0f, -140.0f, 0.0f };  // the heat, close
static void Medal(HlMedal *m, float now, float k, float flare, double spin, int fp, int detail)
{
    memset(m, 0, sizeof *m);
    memcpy(m->feet, kFeet, sizeof m->feet);
    memcpy(m->chest, kChest, sizeof m->chest);
    m->now = now, m->k = k, m->flare = flare, m->spin = spin, m->firstPerson = fp, m->detail = detail, m->sparkK = 1.0f;
}
static void Candle(HlCandle *c, float now, float k, float burn, float flare, float phase, int detail)
{
    memset(c, 0, sizeof *c);
    memcpy(c->c, kCandle, sizeof c->c);
    c->now = now, c->k = k, c->burn = burn, c->flare = flare, c->phase = phase, c->R = 400.0f, c->seed = 0x10A3A20u;
    c->detail = detail, c->sparkK = 1.0f;
}
static int RunMedal(Rec *r, const HlMedal *m, const float *eye, int triMax)
{
    HlOut o;
    RecInit(r, &o, m->feet, m->feet[1], eye, triMax);
    HlMedalBuild(m, &o);
    return o.triDrop;
}
static int RunCandle(Rec *r, const HlCandle *c, const float *eye, int triMax)
{
    HlOut o;
    const float base[3] = { c->c[0], c->c[1] + HL_CANDLE_UP, c->c[2] };
    RecInit(r, &o, base, base[1], eye, triMax);
    HlCandleBuild(c, &o);
    return o.triDrop;
}

static void TestMedal(void)
{
    HlMedal m;
    Rec r, r2;
    int drop, i;
    float worst = 0.0f;
    Medal(&m, 1.3f, 0.55f, 0.0f, 1.3, 0, 2);  // calm, worn
    drop = RunMedal(&r, &m, kEye, HL_TRI_MAX);
    printf("medallion calm: %d triangles, %d sprites, reach %.0f u, height %.0f .. %.0f\n", r.tris, r.sprs, r.maxR, -r.maxY, -r.minY);
    CHECK(!drop && r.tris >= 800 && r.tris <= HL_MEDAL_TRI_MAX, "calm: %d triangles (800 .. %d), %d dropped", r.tris, HL_MEDAL_TRI_MAX, drop);
    CHECK(r.sprs >= 15 && r.sprs <= 40, "calm: %d sprites", r.sprs);
    CHECK(!r.badK && !r.badRgb && !r.badPos, "calm: values in range (%d %d %d)", r.badK, r.badRgb, r.badPos);
    CHECK(r.maxR <= 1.15f * HL_SEAL_R && r.maxR >= 0.95f * HL_SEAL_R, "calm: the ward reaches %.0f u (the seal %.0f)", r.maxR, HL_SEAL_R);
    CHECK(-r.minY >= 0.9f * HL_RING_B_UP && -r.minY <= 360.0f && r.maxY <= 0.5f, "calm: from the floor to her shoulders (%.0f .. %.0f)",
          -r.maxY, -r.minY);
    CHECK(r.maxK <= 0.80f, "calm: gentle (the brightest vertex %.2f)", r.maxK);
    {   // repelling: brighter, more (the shock rings), faster, wider
        Medal(&m, 1.3f, 1.0f, 1.0f, 1.3, 0, 2);
        drop = RunMedal(&r2, &m, kEye, HL_TRI_MAX);
        printf("medallion repelling: %d triangles, %d sprites, reach %.0f u, light %.0f (calm %.0f)\n", r2.tris, r2.sprs, r2.maxR, r2.sumK, r.sumK);
        CHECK(!drop && r2.tris > r.tris && r2.tris <= HL_MEDAL_TRI_MAX, "repelling: %d triangles (calm %d), %d dropped", r2.tris, r.tris, drop);
        CHECK(r2.sumK > 2.0f * r.sumK && r2.maxK > r.maxK, "repelling: brighter (%.0f vs %.0f)", r2.sumK, r.sumK);
        CHECK(r2.maxR > 1.8f * HL_SEAL_R && r2.maxR < 2.5f * HL_SEAL_R, "repelling: the shock rings out to %.0f u", r2.maxR);
    }
    {   // Room 302's first-person view: the floor seal only (no rings or rays round the camera), the motes; no glint at the chest
        Medal(&m, 1.3f, 0.55f, 0.0f, 1.3, 1, 2);
        RunMedal(&r2, &m, kEye, HL_TRI_MAX);
        CHECK(r2.tris > 300 && r2.floorOnly, "first person: %d triangles, all on the floor (%d)", r2.tris, r2.floorOnly);
        CHECK(r2.sprs > 0 && r2.sprs < r.sprs, "first person: %d sprites (the motes; third person %d)", r2.sprs, r.sprs);
    }
    {   // detail: low fewer, 0 sprites only
        Medal(&m, 1.3f, 0.55f, 0.0f, 1.3, 0, 1);
        RunMedal(&r2, &m, kEye, HL_TRI_MAX);
        CHECK(r2.tris > 300 && r2.tris < r.tris * 3 / 4, "low detail: %d triangles (full %d)", r2.tris, r.tris);
        Medal(&m, 1.3f, 0.55f, 0.0f, 1.3, 0, 0);
        RunMedal(&r2, &m, kEye, HL_TRI_MAX);
        CHECK(r2.tris == 0 && r2.sprs == r.sprs, "detail 0: %d triangles, %d sprites", r2.tris, r2.sprs);
        m.sparkK = 0.35f;
        RunMedal(&r2, &m, kEye, HL_TRI_MAX);
        CHECK(r2.sprs < r.sprs && r2.sprs >= r.sprs - HL_MOTES, "the budget's spark keep thins the motes (%d of %d)", r2.sprs, r.sprs);
    }
    {   // the budget: never more than given, the rest counted
        Medal(&m, 1.3f, 1.0f, 1.0f, 1.3, 0, 2);
        drop = RunMedal(&r2, &m, kEye, 200);
        CHECK(r2.tris == 200 && drop > 0, "a budget of 200: %d drawn, %d dropped", r2.tris, drop);
        drop = RunMedal(&r2, &m, kEye, 0);
        CHECK(r2.tris == 0 && drop > 0 && r2.sprs > 0, "no budget: sprites only (%d, %d dropped)", r2.sprs, drop);
    }
    {   // no camera: no rays (they face it), everything else
        Medal(&m, 1.3f, 0.55f, 0.0f, 1.3, 0, 2);
        RunMedal(&r2, &m, NULL, HL_TRI_MAX);
        CHECK(r2.tris > 0 && r2.tris < r.tris && r2.tris >= r.tris - 4 * HL_RAYS, "no camera: %d triangles (no rays; %d)", r2.tris, r.tris);
    }
    {   // the camera inside the ward: the near fade takes what is at the eye
        float eye[3] = { 0.0f, -250.0f, 0.0f };
        Medal(&m, 1.3f, 0.55f, 0.0f, 1.3, 0, 2);
        RunMedal(&r2, &m, eye, HL_TRI_MAX);
        CHECK(r2.tris < r.tris, "the camera at her chest: %d triangles faded out of %d", r.tris - r2.tris, r.tris);
    }
    // smooth at any frame rate: two frames 1/180 s apart differ little (the light summed, a pure function of the clock)
    for (i = 0; i < 400; ++i) {
        const float t = 0.37f * (float)i;
        const double sp = 1.1 * (double)t;
        Medal(&m, t, 0.55f, 0.0f, sp, 0, 2);
        RunMedal(&r, &m, kEye, HL_TRI_MAX);
        Medal(&m, t + 1.0f / 180.0f, 0.55f, 0.0f, sp + 1.0 / 180.0, 0, 2);
        RunMedal(&r2, &m, kEye, HL_TRI_MAX);
        {
            const float d = fabsf(r2.sumK - r.sumK) / (r.sumK + 1.0f) + fabsf(r2.sprA - r.sprA) / (r.sprA + 1.0f);
            if (d > worst) worst = d;
        }
    }
    printf("medallion: the largest change between frames 1/180 s apart %.4f\n", worst);
    CHECK(worst < 0.03f, "smooth: two frames 1/180 s apart change the light by at most %.4f", worst);
    {   // the spin wraps seamlessly (2 pi x 1000 s of integrated clock)
        const double w = 6.2831853 * 1000.0;
        Medal(&m, 5.0f, 0.55f, 0.0f, w - 1e-4, 0, 2);
        RunMedal(&r, &m, kEye, HL_TRI_MAX);
        Medal(&m, 5.0f, 0.55f, 0.0f, w + 1e-4, 0, 2);
        RunMedal(&r2, &m, kEye, HL_TRI_MAX);
        CHECK(r.tris == r2.tris && fabsf(r.sumK - r2.sumK) < 0.01f * r.sumK && fabsf(r.minY - r2.minY) < 1.0f,
              "the spin's wrap is seamless (%d / %d, %.1f / %.1f)", r.tris, r2.tris, r.sumK, r2.sumK);
        Medal(&m, 5.0f, 0.55f, 0.0f, 1.0e7, 0, 2);  // years of play
        RunMedal(&r2, &m, kEye, HL_TRI_MAX);
        CHECK(r2.tris == r.tris && !r2.badPos, "a huge spin stays in range (%d)", r2.tris);
    }
    {   // bad input: nothing
        Medal(&m, 1.0f, 0.55f, 0.0f, 1.0, 0, 2);
        m.feet[1] = sqrtf(-1.0f);
        RunMedal(&r, &m, kEye, HL_TRI_MAX);
        CHECK(!r.tris && !r.sprs, "NaN feet: nothing (%d %d)", r.tris, r.sprs);
        Medal(&m, 1.0f, 0.0f, 0.0f, 1.0, 0, 2);
        RunMedal(&r, &m, kEye, HL_TRI_MAX);
        CHECK(!r.tris && !r.sprs, "strength 0: nothing");
        Medal(&m, 1.0f, 0.55f, 0.0f, sqrt(-1.0), 0, 2);
        RunMedal(&r, &m, kEye, HL_TRI_MAX);
        CHECK(!r.tris && !r.sprs, "NaN spin: nothing");
    }
}

static void TestCandle(void)
{   // v3.62 HL362 (the user's review of the mock-ups): the layered mist instead of the ring, the ghost reaction
    HlCandle c;
    Rec r, r2;
    int drop, i, b, ringV = 0, okBins = 1, viol = 0, accN[12];
    float accK[12];
    float worst = 0.0f, worstP = 0.0f;
    {   // the mist's profile by tenths of the reach, averaged over 60 moments (the noise averages out)
        Rec ra;
        memset(accK, 0, sizeof accK), memset(accN, 0, sizeof accN);
        for (i = 0; i < 60; ++i) {
            Candle(&c, 3.0f + 1.37f * (float)i, 1.0f, 1.0f, 0.0f, 0.53f * (float)i, 2);
            RunCandle(&ra, &c, kEyeC, HL_TRI_MAX);
            for (b = 0; b < 12; ++b) accK[b] += ra.binK[b], accN[b] += ra.binN[b];
        }
    }
    Candle(&c, 2.0f, 1.0f, 1.0f, 0.0f, 0.4f, 2);
    drop = RunCandle(&r, &c, kEyeC, HL_TRI_MAX);
    printf("candle calm: %d triangles, %d sprites, reach %.0f u, height %.0f\n", r.tris, r.sprs, r.maxR, -r.minY);
    CHECK(!drop && r.tris >= 600 && r.tris <= HL_CANDLE_FULL, "calm: %d triangles (600 .. %d)", r.tris, HL_CANDLE_FULL);
    CHECK(!r.badK && !r.badRgb && !r.badPos, "calm: values in range (%d %d %d)", r.badK, r.badRgb, r.badPos);
    CHECK(r.maxR >= 400.0f && r.maxR <= 450.0f, "the mist's grid reaches %.0f u (1.1 x the reach + the pull)", r.maxR);
    CHECK(-r.minY >= 0.9f * HL_PILLAR_H && -r.minY <= HL_PILLAR_H + 6.0f, "the pillar %.0f u tall", -r.minY);
    CHECK(r.sprs >= 30, "the flame, its sparks and the mist's puffs: %d sprites", r.sprs);
    printf("candle mist by tenths of the reach:");
    for (b = 0; b < 12; ++b) printf(" %.3f", accN[b] ? accK[b] / (float)accN[b] : -1.0f);
    printf(" (60 moments)\n");
    {   // no hard ring: no band out in the mist brighter than its body (0.2 .. 0.5 R), and from 0.5 R (where it starts to
        // thin) out it never brightens again (a ring would be a bump)
        float inner = 0.0f, prev = -1.0f;
        int ni = 0;
        for (b = 2; b < 5; ++b)  // (0.2 .. 0.5 R: the tenths below hold the pillar's foot)
            if (accN[b]) inner += accK[b] / (float)accN[b], ++ni;
        inner = ni ? inner / (float)ni : 0.0f;
        for (b = 5; b < 12; ++b) {
            float m;
            if (!accN[b]) continue;  // (a tenth no ring of the grid falls in)
            m = accK[b] / (float)accN[b];
            if (m > 1.2f * inner || (prev >= 0.0f && m > 1.05f * prev + 0.002f)) okBins = 0;
            prev = m;
        }
    }
    CHECK(okBins, "no ring: no band brighter than the mist's body, fading outward from 0.5 R");
    CHECK(accN[7] && accN[10] && accK[7] / (float)accN[7] > 4.0f * accK[10] / (float)accN[10] && accK[11] < 0.002f * (float)(accN[11] + 1),
          "its reach readable: thick at 0.7 R, thin past R, gone at 1.1 R");
    CHECK(r.layerN[0] > 50 && r.layerN[1] > 50 && r.layerN[2] > 50, "three mist layers at their heights (%d %d %d vertices)",
          r.layerN[0], r.layerN[1], r.layerN[2]);
    viol = r.violet;
    CHECK(viol > 50 && r.sumR > r.sumB, "many colours: violet / pale-blue vertices (%d), warm overall", viol);
    {   // burnt down: a shorter pillar
        Candle(&c, 2.0f, 0.3f, 0.1f, 0.0f, 0.4f, 2);
        RunCandle(&r2, &c, kEyeC, HL_TRI_MAX);
        CHECK(-r2.minY < 0.6f * -r.minY && r2.sumK < r.sumK, "burnt down: %.0f u tall (fresh %.0f), dimmer", -r2.minY, -r.minY);
    }
    {   // a ghost near: brighter, the pillar dances, flames and embers fly out of the mist and rise much higher
        Candle(&c, 2.0f, 1.0f, 1.0f, 1.0f, 0.4f, 2);
        RunCandle(&r2, &c, kEyeC, HL_TRI_MAX);
        printf("candle disturbed: %d sprites (calm %d), sprites up to %.0f u (calm %.0f), the pillar's top %.0f u off its line (calm %.0f)\n",
               r2.sprs, r.sprs, -r2.sprMinY, -r.sprMinY, r2.highR, r.highR);
        CHECK(r2.sumK > 1.2f * r.sumK && r2.sprs >= r.sprs + HL_WILD, "disturbed: brighter (%.0f vs %.0f), %d sprites (%d)", r2.sumK, r.sumK, r2.sprs, r.sprs);
        CHECK(-r2.sprMinY > -r.sprMinY + 100.0f, "the wild flames and embers rise further (%.0f vs %.0f u)", -r2.sprMinY, -r.sprMinY);
        CHECK(r2.highR > r.highR + 10.0f, "the pillar dances (%.0f vs %.0f u)", r2.highR, r.highR);
        CHECK(r2.tris <= HL_CANDLE_FULL && !r2.badK && !r2.badRgb, "disturbed: %d triangles, in range", r2.tris);
    }
    {   // the mist parts round the player
        Rec rp;
        Candle(&c, 2.0f, 1.0f, 1.0f, 0.0f, 0.4f, 2);
        c.player[0] = 160.0f, c.player[1] = 0.0f, c.player[2] = 0.0f;
        RunCandle(&r2, &c, kEyeC, HL_TRI_MAX);
        c.playerOk = 1;
        RunCandle(&rp, &c, kEyeC, HL_TRI_MAX);
        CHECK(rp.nearPlayerK < 0.6f * r2.nearPlayerK && rp.tris == r2.tris, "the mist parts round her (%.1f vs %.1f)", rp.nearPlayerK,
              r2.nearPlayerK);
        c.player[0] = sqrtf(-1.0f);
        RunCandle(&rp, &c, kEyeC, HL_TRI_MAX);
        CHECK(rp.tris == r2.tris && !rp.badK, "a NaN player: no parting, no harm");
    }
    {   // low detail and its budget
        Candle(&c, 2.0f, 1.0f, 1.0f, 0.0f, 0.4f, 1);
        RunCandle(&r2, &c, kEyeC, HL_TRI_MAX);
        CHECK(r2.tris > 150 && r2.tris <= HL_CANDLE_LOW && r2.maxR >= 395.0f, "low detail: %d triangles (<= %d), the mist kept", r2.tris, HL_CANDLE_LOW);
        Candle(&c, 2.0f, 1.0f, 1.0f, 0.0f, 0.4f, 0);
        RunCandle(&r2, &c, kEyeC, HL_TRI_MAX);
        CHECK(r2.tris == 0 && r2.sprs > 20, "detail 0: sprites only (%d)", r2.sprs);
    }
    // smooth at any frame rate, late in a session (t ~ 1000 s .. 1700 s) and through a ghost coming and going (the flare
    // ramps as holy.inc smooths it, the flow clock as it integrates it): the light summed and the sprites' weighted centre
    {
        float flare = 0.0f, phase = 0.0f;
        for (i = 0; i < 4000; ++i) {
            const float t = 1000.0f + (float)i / 6.0f, dt = 1.0f / 180.0f, tgt = (i / 40) & 1 ? 1.0f : 0.0f;
            float f2, p2;
            flare += (tgt - flare) * HlSat((1.0f / 6.0f) / 0.35f);
            f2 = flare + (tgt - flare) * HlSat(dt / 0.35f);
            p2 = phase + dt / (2.6f - 1.2f * f2);
            Candle(&c, t, 1.0f, 1.0f, flare, phase, 2);
            RunCandle(&r, &c, kEyeC, HL_TRI_MAX);
            Candle(&c, t + dt, 1.0f, 1.0f, f2, p2, 2);
            RunCandle(&r2, &c, kEyeC, HL_TRI_MAX);
            phase += (1.0f / 6.0f) / (2.6f - 1.2f * flare);
            {
                const float d = fabsf(r2.sumK - r.sumK) / (r.sumK + 1.0f) + fabsf(r2.sprA - r.sprA) / (r.sprA + 1.0f);
                float dp = 0.0f;
                int j, q;
                for (j = 0; j < r2.spn; ++j) {  // each visible sprite of the second frame has one near it in the first (no jumps)
                    float best = 1e30f;
                    if (r2.sp[j][3] < 0.05f) continue;
                    for (q = 0; q < r.spn; ++q) {
                        const float dx = r2.sp[j][0] - r.sp[q][0], dy = r2.sp[j][1] - r.sp[q][1], dz = r2.sp[j][2] - r.sp[q][2];
                        const float dd = dx * dx + dy * dy + dz * dz;
                        if (r.spc[q] == r2.spc[j] && dd < best) best = dd;
                    }
                    if (sqrtf(best) > dp) dp = sqrtf(best);
                }
                if (d > worst) worst = d;
                if (dp > worstP) worstP = dp;
            }
        }
    }
    printf("candle: the largest change between frames 1/180 s apart %.4f (light), %.2f u (a sprite's step)\n", worst, worstP);
    CHECK(worst < 0.06f, "smooth: two frames 1/180 s apart change the light by at most %.4f", worst);
    CHECK(worstP < 15.0f, "smooth: no visible sprite moves more than %.2f u in 1/180 s (no particle jumps)", worstP);
    {   // never confused with the medallion: the ward is near-white gold (green close to red), the candle saturated
        HlMedal m;
        Rec rm;
        Candle(&c, 2.0f, 1.0f, 1.0f, 0.0f, 0.4f, 2);
        RunCandle(&r, &c, kEyeC, HL_TRI_MAX);
        Medal(&m, 2.0f, 0.55f, 0.0f, 2.0, 0, 2);
        RunMedal(&rm, &m, kEye, HL_TRI_MAX);
        printf("colour: green / red candle %.2f, medallion %.2f; blue / red candle %.2f, medallion %.2f\n", r.sumG / r.sumR,
               rm.sumG / rm.sumR, r.sumB / r.sumR, rm.sumB / rm.sumR);
        CHECK(r.sumG / r.sumR < 0.62f && rm.sumG / rm.sumR > 0.80f, "the candle warm and saturated (%.2f), the medallion white-gold (%.2f)",
              r.sumG / r.sumR, rm.sumG / rm.sumR);
        CHECK(r.maxR > 3.0f * rm.maxR, "the candle's mist (%.0f u) is far wider than the ward (%.0f u)", r.maxR, rm.maxR);
    }
    {   // count-only output works
        HlOut o;
        Rec rr;
        const float base[3] = { 0.0f, 0.0f, 0.0f };
        Candle(&c, 2.0f, 1.0f, 1.0f, 0.0f, 0.4f, 2);
        RecInit(&rr, &o, base, 0.0f, kEyeC, HL_TRI_MAX);
        o.tri = NULL;
        HlCandleBuild(&c, &o);
        ringV = o.triN > 0;
    }
    CHECK(ringV, "count-only output works");
    {   // bad input
        Candle(&c, 2.0f, 1.0f, 1.0f, 0.0f, 0.4f, 2);
        c.c[0] = sqrtf(-1.0f);
        RunCandle(&r, &c, kEyeC, HL_TRI_MAX);
        CHECK(!r.tris && !r.sprs, "a NaN candle: nothing");
        Candle(&c, 2.0f, 1.0f, 1.0f, 0.0f, sqrtf(-1.0f), 2);
        RunCandle(&r, &c, kEyeC, HL_TRI_MAX);
        CHECK(!r.tris && !r.sprs, "a NaN phase: nothing");
        Candle(&c, sqrtf(-1.0f), 1.0f, 1.0f, 0.0f, 0.4f, 2);
        RunCandle(&r, &c, kEyeC, HL_TRI_MAX);
        CHECK(!r.tris && !r.sprs, "a NaN clock: nothing");
        Candle(&c, 2.0f, 1.0f, 1.0f, 0.0f, 0.4f, 2);
        c.R = 1.0e9f;
        RunCandle(&r, &c, kEyeC, HL_TRI_MAX);
        CHECK(r.maxR <= 450.0f, "a mad reach falls back to 400 (%.0f)", r.maxR);
        Candle(&c, 1.0e7f, 1.0f, 1.0f, 1.0f, 1.0e6f, 2);
        RunCandle(&r, &c, kEyeC, HL_TRI_MAX);
        CHECK(r.tris > 0 && !r.badK && !r.badRgb && !r.badPos, "a huge clock stays in range (%d)", r.tris);
    }
}

static void TestBudget(void)
{   // 8 candles (SV_HOLY_MAX) and the medallion: every candle keeps at least the low detail inside HL_TRI_MAX
    HlMedal m;
    Rec r;
    HlOut o;
    int i, left, full = 0, low = 0, none = 0, sum;
    Medal(&m, 1.3f, 1.0f, 1.0f, 1.3, 0, 2);
    RecInit(&r, &o, m.feet, 0.0f, kEye, HL_TRI_MAX);
    HlMedalBuild(&m, &o);
    sum = o.triN;
    for (i = 0; i < 8; ++i) {
        HlCandle c;
        int d;
        left = HL_TRI_MAX - o.triN;
        d = HlCandleDetail(left, 7 - i, 0);
        Candle(&c, 1.0f + (float)i, 1.0f, 1.0f, 1.0f, 0.3f * (float)i, d);
        c.c[0] = 500.0f * (float)i;
        c.seed += (unsigned)i;
        HlCandleBuild(&c, &o);
        full += d == 2, low += d == 1, none += d == 0;
    }
    printf("budget: the medallion %d + 8 candles (%d full, %d low, %d sprites only) = %d of %d, %d dropped\n", sum, full, low, none,
           o.triN, HL_TRI_MAX, o.triDrop);
    CHECK(o.triN <= HL_TRI_MAX && !o.triDrop && none == 0, "8 candles: all keep their ring (%d full, %d low, %d none)", full, low, none);
    RecInit(&r, &o, m.feet, 0.0f, kEye, HL_TRI_MAX);  // two candles (the usual most): both at full detail beside a flaring ward
    HlMedalBuild(&m, &o);
    for (i = full = 0; i < 2; ++i) {
        HlCandle c;
        const int d = HlCandleDetail(HL_TRI_MAX - o.triN, 1 - i, 0);
        Candle(&c, 1.0f, 1.0f, 1.0f, 1.0f, 0.1f, d);
        HlCandleBuild(&c, &o);
        full += d == 2;
    }
    CHECK(full == 2 && !o.triDrop && o.triN <= HL_TRI_MAX, "2 candles and the ward: both full (%d), %d triangles", full, o.triN);
    CHECK(HlCandleDetail(HL_CANDLE_FULL, 0, 0) == 2 && HlCandleDetail(HL_CANDLE_FULL, 0, 1) == 1 && HlCandleDetail(HL_CANDLE_LOW - 1, 0, 0) == 0 &&
          HlCandleDetail(HL_CANDLE_FULL, 1, 0) == 1 && HlCandleDetail(5000, -3, 0) == 2, "HlCandleDetail's rules");
}

static void TestClock(void)
{   // HlClockStep: real time in play (one step a frame) and in the Effects page's preview (21 steps a frame over the last 2 s)
    float last = -1.0f, sum = 0.0f, t;
    int f, k;
    CHECK(HlClockStep(&last, 5.0f) == 0.0f && last == 5.0f, "the first step only records the clock");
    for (f = 1; f <= 60; ++f) sum += HlClockStep(&last, 5.0f + (float)f / 60.0f);
    CHECK(fabsf(sum - 1.0f) < 1e-3f, "play: 60 frames of 1/60 s step 1 s (%.4f)", sum);
    for (f = 1, sum = 0.0f; f <= 30; ++f) {  // the preview: now - 2.0 .. now in 0.1 s steps, each frame
        const float now = 6.0f + (float)f / 30.0f;
        for (k = 20; k >= 0; --k) sum += HlClockStep(&last, now - 0.1f * (float)k);
    }
    CHECK(fabsf(sum - 1.0f) < 2e-3f, "the preview's warm-up loop: 30 frames over 1 s step 1 s (%.4f), not 21 x", sum);
    t = HlClockStep(&last, 100.0f);
    CHECK(t == 0.1f, "a long gap steps at most 0.1 s (%.2f)", t);
    t = HlClockStep(&last, sqrtf(-1.0f));
    CHECK(t == 0.0f && last == 100.0f, "a NaN clock steps nothing and is not kept");
    last = 0.0f;
    CHECK(HlClockStep(&last, 3.0f) == 0.0f && last == 3.0f, "a fresh (zeroed) slot only records the clock");
    CHECK(HlKey(0, 0) == 1 && HlKey(1, 0) == 0 && HlKey(1, 1) == 1 && HlKey(1, 7) == 1 && HlKey(1, -1) == 1, "HolyLook / HolyHeat's reading");
}
static void TestHeat(void)
{
    HlOut o;
    Rec r;
    int n;
    const float base[3] = { 0.0f, 0.0f, 0.0f };
    RecInit(&r, &o, base, 0.0f, kEyeC, HL_TRI_MAX);
    n = HlCandleHeat(kCandle, 1.0f, 3.0f, 7u, &o);
    printf("Thermal: the candle's heat %d triangles, %.0f u tall\n", n, -r.minY - 80.0f);
    CHECK(n >= 20 && n <= 40 && !r.sprs, "the heat: %d triangles, no sprites", n);
    CHECK(!r.badK && !r.badRgb && !r.badPos && r.maxK > 0.95f, "the heat: values in range, white-hot at the flame (%.2f)", r.maxK);
    CHECK(!r.notWarm && r.sumB < 0.7f * r.sumR, "the heat: on Thermal's hot end (white, yellow, orange: %d not warm)", r.notWarm);
    CHECK(-r.minY <= 80.0f + 18.0f + HL_HEAT_H + 4.0f && r.maxR < 40.0f, "the heat: a narrow plume (%.0f u up, %.0f u wide)", -r.minY, r.maxR);
    RecInit(&r, &o, base, 0.0f, NULL, HL_TRI_MAX);
    CHECK(HlCandleHeat(kCandle, 1.0f, 3.0f, 7u, &o) == 0, "the heat needs the camera (it faces it)");
    RecInit(&r, &o, base, 0.0f, kEyeC, HL_TRI_MAX);
    CHECK(HlCandleHeat(kCandle, 0.0f, 3.0f, 7u, &o) == 0, "the heat at strength 0: nothing");
}

// ---- the dumps for tools\hl362_preview.py: the game's own stepping (SvAuraSources) at FPS
static int Dump(const char *what, float secs, float fps, const char *file)
{
    FILE *f = fopen(file, "w");
    Rec r;
    HlOut o;
    const int medal = !strcmp(what, "medal"), heat = !strcmp(what, "heat"), ghost = !strcmp(what, "candleghost");
    const float *eye = medal ? kEye : heat ? kEyeH : kEyeC, *tgt = medal ? kTarget : heat ? kTargetH : kTargetC;
    const int frames = (int)(secs * fps + 0.5f);
    double spin = 0.0;
    float phase = 0.25f, flareK = 0.0f, wardT = -100.0f;
    int i;
    if (!f || fps <= 0.0f) return 2;
    fprintf(f, "CAM %.2f %.2f %.2f %.2f %.2f %.2f %.1f\n", eye[0], eye[1], eye[2], tgt[0], tgt[1], tgt[2], 50.0f);
    for (i = 0; i < frames; ++i) {
        const float t = (float)i / fps, dt = 1.0f / fps;
        if (medal) {
            HlMedal m;
            float flare, k;
            if (t >= 4.8f && t < 7.2f) wardT = t;  // repelling: a haunting held off (SvTrackStep sets g_svWardT each frame)
            flare = t - wardT < 1.0f ? 1.0f - HlSmooth(0.0f, 1.0f, t - wardT) : 0.0f;  // SvAuraSources' fade over SV_WARD_S
            k = 0.55f + 0.45f * flare;
            spin += (double)dt * (1.0 + HL_FLARE_SPIN * (double)flare);
            Medal(&m, t, k, flare, spin, 0, 2);
            fprintf(f, "F %.4f %.3f\n", t, flare);
            RecInit(&r, &o, m.feet, 0.0f, eye, HL_TRI_MAX);
            r.f = f;
            HlMedalBuild(&m, &o);
        } else {
            HlCandle c;
            const int near_ = ghost && t >= 1.0f && t < 4.5f;  // the ghost scene: a haunting in its reach 1 .. 4.5 s
            flareK += ((near_ ? 1.0f : 0.0f) - flareK) * (dt / 0.35f > 1.0f ? 1.0f : dt / 0.35f);  // holy.inc's smoothing
            phase += dt / (2.6f + (1.4f - 2.6f) * flareK);  // holy.inc: SV_PULSE_S .. SV_PULSE_FLARE_S
            Candle(&c, t, 1.0f, 0.85f, flareK, phase, 2);
            c.player[0] = 210.0f, c.player[1] = 0.0f, c.player[2] = 150.0f, c.playerOk = 1;  // she stands in the mist
            fprintf(f, "F %.4f %.3f\n", t, flareK);
            RecInit(&r, &o, c.c, 0.0f, eye, HL_TRI_MAX);
            r.f = f;
            if (heat) HlCandleHeat(c.c, 1.0f, t, c.seed, &o);
            else HlCandleBuild(&c, &o);
        }
    }
    fclose(f);
    printf("dumped %d frame(s) of %s to %s\n", frames, what, file);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc >= 6 && !strcmp(argv[1], "--dump")) return Dump(argv[2], (float)atof(argv[3]), (float)atof(argv[4]), argv[5]);
    CHECK(HL_CELL_SOFT == 0 && HL_CELL_HALO == 9 && HL_CELL_ORB == 10 && HL_CELL_SPARK == 12 && HL_CELL_THIN == 13, "the atlas cells");
    TestMedal();
    TestCandle();
    TestBudget();
    TestHeat();
    TestClock();
    printf("holy_test: %d check(s), %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
