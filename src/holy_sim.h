// v3.62 HL362 (USER_FEEDBACK_v361 improvements 3 and 4; staging/v362_feedback/w9_holy/PLAN.md): the Saint Medallion's
// ward and the Holy Candle's flame under Spirit Vision, and the candle's heat under Thermal Vision. Pure: no game memory,
// no device. The game (screenfx.inc HlHoly*) fills the inputs from the frame and passes two outputs: tri() (a world
// triangle, three vertices with a strength k and a colour; drawn additive, depth-tested in Spirit Vision's two passes)
// and spr() (a camera-facing sprite of the FXX_SVATLAS atlas, additive). The test (test/holy_test.c) counts, checks and
// dumps the same calls; tools/hl362_preview.py renders the dump into the mock-ups. World units, y DOWN (the floor is the
// feet's y, "up" is -y). Every motion is a closed form of the clock (or of an angle the caller integrates): the look does
// not depend on the frame rate. Every random choice is a hash of a seed and an index or a cycle number.
//
// The medallion (a holy ward round the wearer): a seal on the floor at her feet (two rings, a band of runes turning,
// an eight-pointed star turning the other way, a faint pool of light), two tilted sigil rings round her body turning in
// opposite senses (third person only), soft gold-white rays from the medallion on her chest, motes drifting up in slow
// spirals, all breathing with one slow pulse. Repelling a haunting it flares: brighter, faster, longer rays and shock
// rings pushed out across the floor.
// The candle (a fixed holy flame on the floor; reworked after the user saw the mock-ups, 2026-11-28): a warm pillar of
// light rising from it with light flowing up, a glowing flame, sparks rising and cooling from white to orange to red, and
// an ethereal floor mist spreading out to its reach (400) in three drifting layers (amber -> rose, rose -> violet,
// violet -> pale blue), its pattern flowing outward, its edge soft and wandering, puffs of it rising and drifting out, the
// mist parting round the player. A ghost near: the pillar dances as if disturbed, the mist churns higher and warmer, and
// flames and embers fly wildly out of the mist, spiral up far higher, then fade. Warm, no runes, no rings: never confused
// with the medallion's white-gold ward.
#ifndef HOLY_SIM_H
#define HOLY_SIM_H
#include <math.h>
#include <string.h>

// FXX_SVATLAS cells (screenfx.inc SVC_*; the game checks they match)
#define HL_CELL_SOFT  0
#define HL_CELL_HALO  9
#define HL_CELL_ORB   10
#define HL_CELL_SPARK 12
#define HL_CELL_THIN  13
#define HL_CELL_MIST0 5      // mist puffs: cells 5 and 6

// ---- the budget (triangles a frame for every holy source together; the store in screenfx.inc is this big)
#define HL_TRI_MAX        4000
#define HL_MEDAL_TRI_MAX  1500    // the medallion's own cap (it is built first: it is nearest the player)
#define HL_CANDLE_FULL    900     // a candle at full detail needs at most this many (3 mist layers 792 + the pillar 96) ...
#define HL_CANDLE_LOW     300     // ... at low detail this many (2 layers 224 + 48); with less left it is sprites only

// ---- shared
#define HL_NEAR0          30.0f   // a vertex this near the camera is not drawn ...
#define HL_NEAR1          140.0f  // ... from this far it is drawn full (the camera inside the ward sees no wall of light)
#define HL_BREATH_S       4.8f    // the medallion's slow breathing pulse (s)

// ---- the medallion (Spirit Vision)
#define HL_SEAL_R         118.0f  // the floor seal's outer radius at her feet (both bodies: wider than Henry's elbows)
#define HL_SEAL_PULL      10.0f   // floor parts sit this much nearer along the camera ray (never lost in the floor)
#define HL_SEAL_SPIN      0.30f   // rad / s of the rune band (the star turns -0.55 x this)
#define HL_RUNES          24      // runes round the band
#define HL_RING_A_UP      150.0f  // the lower sigil ring: this far above her feet ...
#define HL_RING_A_R       74.0f   // ... this wide,
#define HL_RING_A_TILT    0.17f   // ... tilted this much (rad), its tilt axis precessing at 0.21 rad / s,
#define HL_RING_A_SPIN    0.55f   // ... turning at this rate (rad / s)
#define HL_RING_B_UP      238.0f  // the upper sigil ring (shoulders)
#define HL_RING_B_R       56.0f
#define HL_RING_B_TILT    -0.24f
#define HL_RING_B_SPIN    -0.85f
#define HL_RAYS           10      // rays from the medallion
#define HL_RAY_L0         48.0f   // a ray's length: 48 .. 92 (x the breath, x 1.7 at a full flare)
#define HL_RAY_L1         92.0f
#define HL_MOTES          20      // motes drifting up round her (x the budget's spark keep)
#define HL_MOTE_H         330.0f  // they rise from the seal to this far above her feet
#define HL_FLARE_SPIN     2.5f    // the caller's spin runs 1 + this x the flare as fast
#define HL_SHOCK_S        0.9f    // repelling: a shock ring out across the floor every this many seconds

// ---- the candle (Spirit Vision)
#define HL_CANDLE_UP      80.0f   // the holy snapshot's point is the candle + 80 up (KB 4448): the floor is 80 below it
#define HL_PILLAR_H       380.0f  // the pillar of light (x 0.45 .. 1 with the burn left)
#define HL_PILLAR_W       44.0f   // its half width at the floor (narrowing to 28 % at the top; the hot core 12 .. 5)
#define HL_PILLAR_BANDS   12
#define HL_SPARKS         16      // sparks a candle (x the budget's spark keep; up to x 1.5 while flaring)
#define HL_MIST_PUFFS     14      // puffs of mist rising off the layers and drifting outward
#define HL_WILD           36      // a ghost near: flames and embers flying out of the mist (faded in with the flare)

// ---- the candle (Thermal Vision): its flame hot, a little heat rising (drawn with the footprints, walls hide it)
#define HL_HEAT_H         150.0f
#define HL_HEAT_W         13.0f

typedef struct { float p[3], k, rgb[3]; } HlV;  // a world vertex: position (y down), strength 0..1, colour
typedef struct HlOut {
    void (*tri)(struct HlOut *o, const HlV *a, const HlV *b, const HlV *c);
    void (*spr)(struct HlOut *o, const float p[3], float wr, float rot, int cell, const float rgb[3], float a, float minPx);
    void *ctx;
    int triMax;               // triangles this output may still take (the build stops there: triDrop counts the rest)
    int triN, sprN, triDrop;  // emitted
    float eye[3];             // the camera (billboards, the near fade)
    int eyeOk;
} HlOut;

typedef struct {
    float feet[3];    // the player's feet (the floor seal's centre)
    float chest[3];   // the medallion on her chest (rays, the glint)
    float k;          // strength: 0.55 calm (worn) .. 1 (repelling)
    float flare;      // 0..1: repelling (1), fading over SV_WARD_S after the last repelled frame
    double spin;      // the caller's integrated clock for the turning parts (s; runs faster while flaring)
    float now;        // the clock (s)
    int firstPerson;  // Room 302's first-person view: the seal and the motes only (the camera is at her head)
    int detail;       // 2 full, 1 low (the effect budget), 0 sprites only
    float sparkK;     // the effect budget's spark keep 0..1 (the motes)
} HlMedal;

typedef struct {
    float c[3];       // the holy snapshot's point (80 above the floor)
    float k;          // strength (the burn fade 0.15 .. 1 x the first-sight fade)
    float burn;       // the burn left 0..1 (1 fresh): the pillar's height
    float flare;      // 0..1 smoothed: a haunting within the candle's reach
    float phase;      // the caller's integrated clock of the mist's outward flow (runs 1.9 x as fast while flaring)
    float R;          // the candle's reach (400): where the mist fades out
    float player[3];  // the player's feet (the mist parts round her) ...
    int playerOk;     // ... when known
    float now;
    unsigned seed;    // a stable hash of the candle (its owner task)
    int detail;       // 2 full, 1 low, 0 sprites only
    float sparkK;
} HlCandle;

// ---------------------------------------------------------------- helpers
// [ScreenEffects] HolyLook / HolyHeat: a number (0 = off, any other = on); missing or not a number = 1 (the default)
static int HlKey(int has, int v) { return has ? v != 0 : 1; }
static float HlSat(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }
static float HlSmooth(float e0, float e1, float x)
{
    const float t = HlSat((x - e0) / (e1 - e0));
    return t * t * (3.0f - 2.0f * t);
}
static float HlFrac(float x) { return x - floorf(x); }
static unsigned HlHash(unsigned a)
{
    a ^= a >> 16;
    a *= 0x7FEB352Du;
    a ^= a >> 15;
    a *= 0x846CA68Bu;
    a ^= a >> 16;
    return a;
}
static float HlRnd(unsigned a) { return (float)(HlHash(a) & 0xFFFFFF) / 16777216.0f; }  // 0..1
static void HlMix(float o[3], const float a[3], const float b[3], float t)
{
    int j;
    t = HlSat(t);
    for (j = 0; j < 3; ++j) o[j] = a[j] + (b[j] - a[j]) * t;
}
static float HlLen(const float v[3]) { return sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
static int HlNorm(float v[3])
{
    const float l = HlLen(v);
    if (!(l > 1e-6f) || !(l < 1e30f)) return 0;
    v[0] /= l, v[1] /= l, v[2] /= l;
    return 1;
}
static void HlCross(float o[3], const float a[3], const float b[3])
{
    o[0] = a[1] * b[2] - a[2] * b[1];
    o[1] = a[2] * b[0] - a[0] * b[2];
    o[2] = a[0] * b[1] - a[1] * b[0];
}
static int HlFinite3(const float p[3]) { const float s = p[0] + p[1] + p[2]; return s == s && s - s == 0.0f; }
static double HlWrapD(double a, double per) { return a - floor(a / per) * per; }  // the integrated spin into one period

// the colours (additive on Spirit Vision's black world)
static const float kHlLine[3] = { 1.00f, 0.93f, 0.72f };   // the ward's lines: white-gold
static const float kHlRune[3] = { 1.00f, 0.80f, 0.38f };   // its runes: gold
static const float kHlWhite[3] = { 0.94f, 0.97f, 1.00f };  // holy white (the flare, the glint)
static const float kHlRay[3] = { 1.00f, 0.90f, 0.62f };
static const float kHlMoteA[3] = { 1.00f, 0.86f, 0.50f }, kHlMoteB[3] = { 0.96f, 0.98f, 1.00f };
static const float kHlFlameCore[3] = { 1.00f, 0.90f, 0.62f };  // the candle: warm amber, never white-gold rings
static const float kHlAmber[3] = { 1.00f, 0.60f, 0.20f };
static const float kHlDeep[3] = { 0.90f, 0.34f, 0.08f };
static const float kHlMistAmber[3] = { 1.00f, 0.62f, 0.24f }, kHlMistRose[3] = { 1.00f, 0.40f, 0.50f };  // the candle's mist
static const float kHlMistViolet[3] = { 0.66f, 0.38f, 0.95f }, kHlMistBlue[3] = { 0.50f, 0.66f, 1.00f };
static const float kHlSparkHot[3] = { 1.00f, 0.95f, 0.70f }, kHlSparkMid[3] = { 1.00f, 0.55f, 0.15f }, kHlSparkCool[3] = { 0.75f, 0.18f, 0.05f };
static const float kHlHeatWhite[3] = { 1.00f, 1.00f, 1.00f }, kHlHeatYellow[3] = { 1.00f, 0.85f, 0.15f }, kHlHeatOrange[3] = { 1.00f, 0.42f, 0.02f };

// the time to step a clock by: the clock's advance past the latest one seen, 0 .. 0.1 s. SvAuraFrame runs once a frame in
// play, but the Effects page's preview steps it 21 times a frame over the last 2 s (preview.inc PvSpiritDraw): a clock stepped by
// its dt would race there; stepped by the clock's own advance it keeps real time in both
// (*last <= 0: not stepped yet, as a fresh SvOwn slot: the first call only records the clock)
static float HlClockStep(float *last, float now)
{
    float d = *last <= 0.0f ? 0.0f : now - *last;
    if (!(d > 0.0f)) d = 0.0f;  // (also NaN)
    if (d > 0.1f) d = 0.1f;
    if (now > *last) *last = now;
    return d;
}

// ---------------------------------------------------------------- emitting
static void HlVtx(HlV *v, const float p[3], float k, const float rgb[3])
{
    memcpy(v->p, p, sizeof v->p);
    v->k = k;
    memcpy(v->rgb, rgb, sizeof v->rgb);
}
static float HlNearK(const HlOut *o, const float p[3])  // the near-camera fade of one vertex
{
    float d[3];
    if (!o->eyeOk) return 1.0f;
    d[0] = p[0] - o->eye[0], d[1] = p[1] - o->eye[1], d[2] = p[2] - o->eye[2];
    return HlSmooth(HL_NEAR0, HL_NEAR1, HlLen(d));
}
static void HlTri(HlOut *o, HlV a, HlV b, HlV c)
{
    a.k *= HlNearK(o, a.p), b.k *= HlNearK(o, b.p), c.k *= HlNearK(o, c.p);
    if (!(a.k > 0.002f) && !(b.k > 0.002f) && !(c.k > 0.002f)) return;
    if (!HlFinite3(a.p) || !HlFinite3(b.p) || !HlFinite3(c.p)) return;
    if (o->triN >= o->triMax) {
        ++o->triDrop;
        return;
    }
    ++o->triN;
    if (o->tri) o->tri(o, &a, &b, &c);
}
static void HlSpr(HlOut *o, const float p[3], float wr, float rot, int cell, const float rgb[3], float a, float minPx)
{
    if (!(a > 0.004f) || !(wr > 0.0f) || !HlFinite3(p)) return;
    ++o->sprN;
    if (o->spr) o->spr(o, p, wr, rot, cell, rgb, a, minPx);
}
// a soft quad strip between two rows of 3 (edge 0, centre k, edge 0): 4 triangles
static void HlStrip(HlOut *o, const HlV a[3], const HlV b[3])
{
    HlTri(o, a[0], a[1], b[1]);
    HlTri(o, a[0], b[1], b[0]);
    HlTri(o, a[1], a[2], b[2]);
    HlTri(o, a[1], b[2], b[1]);
}
// a soft line on the plane (U, V) round c: radius r, half width w, nseg segments from angle a0; its strength along the
// ring k x (1 - mod + mod x (0.5 + 0.5 sin(waves x th + wph)))
static void HlRingLine(HlOut *o, const float c[3], const float U[3], const float V[3], float r, float w, int nseg, float a0,
                       float k, float mod, float waves, float wph, const float rgb[3])
{
    HlV row[2][3];
    int s, j, cur = 0;
    if (nseg < 3 || !(r > 0.0f) || !(w > 0.0f) || !(k > 0.002f)) return;
    for (s = 0; s <= nseg; ++s) {
        const float th = a0 + 6.2831853f * (float)s / (float)nseg, cs = cosf(th), sn = sinf(th);
        const float kk = k * (1.0f - mod + mod * (0.5f + 0.5f * sinf(waves * (th - a0) + wph)));
        for (j = 0; j < 3; ++j) {
            const float rr = r + (float)(j - 1) * w;
            float p[3];
            p[0] = c[0] + rr * (cs * U[0] + sn * V[0]);
            p[1] = c[1] + rr * (cs * U[1] + sn * V[1]);
            p[2] = c[2] + rr * (cs * U[2] + sn * V[2]);
            HlVtx(&row[cur][j], p, j == 1 ? kk : 0.0f, rgb);
        }
        if (s) HlStrip(o, row[!cur], row[cur]);
        cur = !cur;
    }
}
// a soft straight stroke from P to Q, its width across the plane normal N (a rune stroke, the star's edges)
static void HlStroke(HlOut *o, const float P[3], const float Q[3], const float N[3], float w, float k, const float rgb[3])
{
    float d[3] = { Q[0] - P[0], Q[1] - P[1], Q[2] - P[2] }, side[3];
    HlV a[3], b[3];
    int j;
    HlCross(side, d, N);
    if (!HlNorm(side) || !(k > 0.002f)) return;
    for (j = 0; j < 3; ++j) {
        const float f = (float)(j - 1) * w;
        const float pa[3] = { P[0] + f * side[0], P[1] + f * side[1], P[2] + f * side[2] };
        const float pb[3] = { Q[0] + f * side[0], Q[1] + f * side[1], Q[2] + f * side[2] };
        HlVtx(&a[j], pa, j == 1 ? k : 0.0f, rgb);
        HlVtx(&b[j], pb, j == 1 ? k : 0.0f, rgb);
    }
    HlStrip(o, a, b);
}
// a disc of light on the plane (U, V): k at the centre, 0 at r (a fan of nseg triangles)
static void HlDisc(HlOut *o, const float c[3], const float U[3], const float V[3], float r, int nseg, float k, const float rgb[3])
{
    HlV m, e0, e1;
    int s;
    if (nseg < 3 || !(k > 0.002f)) return;
    HlVtx(&m, c, k, rgb);
    for (s = 0; s < nseg; ++s) {
        const float t0 = 6.2831853f * (float)s / (float)nseg, t1 = 6.2831853f * (float)(s + 1) / (float)nseg;
        const float p0[3] = { c[0] + r * (cosf(t0) * U[0] + sinf(t0) * V[0]), c[1] + r * (cosf(t0) * U[1] + sinf(t0) * V[1]),
                              c[2] + r * (cosf(t0) * U[2] + sinf(t0) * V[2]) };
        const float p1[3] = { c[0] + r * (cosf(t1) * U[0] + sinf(t1) * V[0]), c[1] + r * (cosf(t1) * U[1] + sinf(t1) * V[1]),
                              c[2] + r * (cosf(t1) * U[2] + sinf(t1) * V[2]) };
        HlVtx(&e0, p0, 0.0f, rgb);
        HlVtx(&e1, p1, 0.0f, rgb);
        HlTri(o, m, e0, e1);
    }
}
// a camera-facing ribbon along the line P -> Q (rays, the pillar's bands): half widths wa / wb, strengths ka / kb
static void HlRibbon(HlOut *o, const float P[3], const float Q[3], float wa, float wb, float ka, float kb, const float ca[3],
                     const float cb[3])
{
    float d[3] = { Q[0] - P[0], Q[1] - P[1], Q[2] - P[2] }, v[3], side[3];
    HlV a[3], b[3];
    int j;
    if (!o->eyeOk) return;
    v[0] = 0.5f * (P[0] + Q[0]) - o->eye[0], v[1] = 0.5f * (P[1] + Q[1]) - o->eye[1], v[2] = 0.5f * (P[2] + Q[2]) - o->eye[2];
    HlCross(side, d, v);
    if (!HlNorm(side)) return;
    for (j = 0; j < 3; ++j) {
        const float pa[3] = { P[0] + (float)(j - 1) * wa * side[0], P[1] + (float)(j - 1) * wa * side[1], P[2] + (float)(j - 1) * wa * side[2] };
        const float pb[3] = { Q[0] + (float)(j - 1) * wb * side[0], Q[1] + (float)(j - 1) * wb * side[1], Q[2] + (float)(j - 1) * wb * side[2] };
        HlVtx(&a[j], pa, j == 1 ? ka : 0.0f, ca);
        HlVtx(&b[j], pb, j == 1 ? kb : 0.0f, cb);
    }
    HlStrip(o, a, b);
}
static void HlPull(const HlOut *o, float p[3], float pull)  // a floor point moved toward the camera along its ray
{
    float d[3], l;
    if (!o->eyeOk || !(pull > 0.0f)) return;
    d[0] = o->eye[0] - p[0], d[1] = o->eye[1] - p[1], d[2] = o->eye[2] - p[2];
    l = HlLen(d);
    if (!(l > pull * 2.0f)) return;
    p[0] += d[0] * pull / l, p[1] += d[1] * pull / l, p[2] += d[2] * pull / l;
}

// the eight runes: up to three strokes between the points of a 3 x 3 lattice (index = radial row x 3 + tangential column;
// row 0 inner, 2 outer); -1 ends a rune
static const signed char kHlRuneStroke[8][3][2] = {
    { { 1, 7 }, { 7, 5 }, { -1, -1 } },  // a staff with a branch
    { { 0, 6 }, { 6, 4 }, { 4, 8 } },    // a zigzag
    { { 1, 7 }, { 3, 5 }, { -1, -1 } },  // a cross
    { { 0, 8 }, { 2, 6 }, { -1, -1 } },  // a saltire
    { { 0, 7 }, { 7, 2 }, { 3, 5 } },    // an A
    { { 6, 0 }, { 0, 2 }, { 2, 8 } },    // a cup
    { { 1, 7 }, { 6, 4 }, { 4, 8 } },    // an arrow up
    { { 3, 7 }, { 7, 5 }, { 5, 1 } },    // a diamond's three sides
};

// ---------------------------------------------------------------- the medallion
static float HlBreath(float now) { return 0.5f - 0.5f * cosf(6.2831853f * HlFrac(now / HL_BREATH_S)); }  // 0..1
// the floor seal (on the floor at her feet, pulled toward the camera); returns nothing: counts are in o
static void HlSeal(HlOut *o, const HlMedal *m, float km, float B, float S, float spin)
{
    static const float U[3] = { 1.0f, 0.0f, 0.0f }, V[3] = { 0.0f, 0.0f, 1.0f }, N[3] = { 0.0f, 1.0f, 0.0f };
    const int lo = m->detail < 2, seg = lo ? 24 : 40, step = lo ? 2 : 1;
    const float R = HL_SEAL_R * S, a0 = spin * HL_SEAL_SPIN, a1 = -0.55f * spin * HL_SEAL_SPIN;
    const float shimmer = 6.2831853f * HlFrac(m->now / 2.7f);
    float c[3];
    int i, s;
    memcpy(c, m->feet, sizeof c);
    c[1] -= 1.0f;  // a hair above the floor
    HlPull(o, c, HL_SEAL_PULL);
    HlDisc(o, c, U, V, R * 1.05f, lo ? 16 : 24, 0.10f * km * B, kHlRune);                       // a faint pool of light
    HlRingLine(o, c, U, V, R, 2.6f, seg, a0, 0.95f * km * B, 0.25f, 3.0f, -shimmer, kHlLine);    // the outer ring
    HlRingLine(o, c, U, V, 0.84f * R, 1.8f, seg, a0, 0.80f * km * B, 0.25f, 3.0f, shimmer, kHlLine);
    HlRingLine(o, c, U, V, 0.34f * R, 1.5f, lo ? 16 : 24, a1, 0.70f * km * B, 0.0f, 0.0f, 0.0f, kHlLine);
    for (i = 0; i < 8; ++i) {  // the eight-pointed star (two squares), turning the other way
        const float t0 = a1 + 0.78539816f * (float)i, t1 = a1 + 0.78539816f * (float)(i + 2), rs = 0.80f * R;
        const float P[3] = { c[0] + rs * cosf(t0), c[1], c[2] + rs * sinf(t0) }, Q[3] = { c[0] + rs * cosf(t1), c[1], c[2] + rs * sinf(t1) };
        HlStroke(o, P, Q, N, 1.6f, 0.55f * km * B, kHlRune);
    }
    for (i = 0; i < HL_RUNES; i += step) {  // the rune band between 0.86 and 0.98 R, each rune lit by a wave running round
        const float th = a0 + 6.2831853f * ((float)i + 0.5f) / (float)HL_RUNES, cs = cosf(th), sn = sinf(th);
        const float lit = 0.45f + 0.55f * (0.5f + 0.5f * sinf(3.0f * (th - a0) - shimmer * 1.7f));
        const float half = 0.30f * 6.2831853f * 0.92f * R / (float)HL_RUNES;  // the rune's half width along the band
        const int g = (int)(HlHash(0x5EA1u + (unsigned)i * 2654435761u) & 7u);
        for (s = 0; s < 3 && kHlRuneStroke[g][s][0] >= 0; ++s) {
            float P[3], Q[3];
            int e;
            for (e = 0; e < 2; ++e) {
                const int idx = kHlRuneStroke[g][s][e], tc = idx % 3 - 1, rr = idx / 3;
                const float rad = R * (0.875f + 0.045f * (float)rr), tan_ = half * (float)tc;
                float *q = e ? Q : P;
                q[0] = c[0] + rad * cs - tan_ * sn;
                q[1] = c[1];
                q[2] = c[2] + rad * sn + tan_ * cs;
            }
            HlStroke(o, P, Q, N, 1.3f, 0.85f * km * B * lit, kHlRune);
        }
    }
}
// one sigil ring round her body: a line and twelve rune ticks on a plane tilted by tilt about an axis precessing at prec
static void HlSigilRing(HlOut *o, const HlMedal *m, float up, float r, float tilt, float prec, float ang, float km, float B, int ticks)
{
    const float ph = prec, cp = cosf(ph), sp = sinf(ph), ct = cosf(tilt), st = sinf(tilt);
    const float U[3] = { cp, 0.0f, sp }, V[3] = { -sp * ct, st, cp * ct };
    float c[3], N[3];
    int i;
    c[0] = m->feet[0], c[1] = m->feet[1] - up, c[2] = m->feet[2];
    HlCross(N, U, V);
    HlRingLine(o, c, U, V, r, 1.9f, m->detail < 2 ? 20 : 32, ang, 0.85f * km * B, 0.45f, 2.0f, 2.0f * ang, kHlLine);
    for (i = 0; i < ticks; ++i) {  // short rune ticks standing across the ring (a dash, then a dot-dash)
        const float th = ang + 6.2831853f * (float)i / (float)ticks, cs = cosf(th), sn = sinf(th);
        const float d0 = (i & 1) ? 5.0f : 3.0f, d1 = (i & 1) ? 9.0f : 11.0f;
        const float P[3] = { c[0] + (r + d0) * (cs * U[0] + sn * V[0]), c[1] + (r + d0) * (cs * U[1] + sn * V[1]),
                             c[2] + (r + d0) * (cs * U[2] + sn * V[2]) };
        const float Q[3] = { c[0] + (r + d1) * (cs * U[0] + sn * V[0]), c[1] + (r + d1) * (cs * U[1] + sn * V[1]),
                             c[2] + (r + d1) * (cs * U[2] + sn * V[2]) };
        HlStroke(o, P, Q, N, 1.4f, 0.75f * km * B, kHlRune);
    }
}
// the rays: soft gold-white rays in the view plane from the medallion, each waxing and waning on its own
static void HlRays(HlOut *o, const HlMedal *m, float km, float B, float spin)
{
    const float wu[3] = { 0.0f, -1.0f, 0.0f };
    float v[3], R[3], U[3];
    int i;
    if (!o->eyeOk) return;
    v[0] = m->chest[0] - o->eye[0], v[1] = m->chest[1] - o->eye[1], v[2] = m->chest[2] - o->eye[2];
    if (!HlNorm(v)) return;
    HlCross(R, v, wu);
    if (!HlNorm(R)) return;
    HlCross(U, R, v);
    for (i = 0; i < HL_RAYS; ++i) {
        const float per = 2.6f + 1.4f * HlRnd(0x7A15u + (unsigned)i), w = HlFrac(m->now / per + HlRnd(0x7A16u + (unsigned)i));
        const float life = sinf(3.14159265f * w), a = 0.08f * spin + 6.2831853f * ((float)i + 0.35f * HlRnd(0x7A17u + (unsigned)i)) / HL_RAYS;
        const float L = (HL_RAY_L0 + (HL_RAY_L1 - HL_RAY_L0) * HlRnd(0x7A18u + (unsigned)i)) * (0.80f + 0.20f * B) * (1.0f + 0.7f * m->flare);
        const float d[3] = { cosf(a) * R[0] + sinf(a) * U[0], cosf(a) * R[1] + sinf(a) * U[1], cosf(a) * R[2] + sinf(a) * U[2] };
        const float P[3] = { m->chest[0] + 6.0f * d[0], m->chest[1] + 6.0f * d[1], m->chest[2] + 6.0f * d[2] };
        const float Q[3] = { m->chest[0] + L * d[0], m->chest[1] + L * d[1], m->chest[2] + L * d[2] };
        HlRibbon(o, P, Q, 4.5f, 0.6f, 0.55f * km * life * life, 0.0f, kHlRay, kHlLine);
    }
}
// the motes: closed-form slow spirals from the seal up past her head (one cycle a mote, re-rolled each cycle)
static void HlMotes(HlOut *o, const HlMedal *m, float km)
{
    const int n = (int)((float)HL_MOTES * HlSat(m->sparkK) + 0.5f);
    int i;
    for (i = 0; i < n; ++i) {
        const float per = 5.5f + 2.0f * HlRnd(0x3071u + (unsigned)i), x = m->now / per + HlRnd(0x3072u + (unsigned)i);
        const unsigned cyc = (unsigned)(long)floorf(x), h = HlHash(0xA11Cu ^ (unsigned)i * 0x9E3779B9u ^ cyc * 0x85EBCA6Bu);
        const float u = x - floorf(x), r = HL_SEAL_R * (0.40f + 0.55f * HlRnd(h + 1u)), dir = HlRnd(h + 2u) < 0.5f ? -1.0f : 1.0f;
        const float a = 6.2831853f * HlRnd(h + 3u) + dir * 0.70f * u * per;
        const float tw = 0.70f + 0.30f * sinf(6.2831853f * HlFrac(m->now * 1.4f + HlRnd(h + 4u)));
        float p[3], rgb[3];
        p[0] = m->feet[0] + r * (1.0f - 0.35f * u) * cosf(a);
        p[1] = m->feet[1] - (12.0f + HL_MOTE_H * powf(u, 0.9f));
        p[2] = m->feet[2] + r * (1.0f - 0.35f * u) * sinf(a);
        HlMix(rgb, kHlMoteA, kHlMoteB, HlRnd(h + 5u));
        HlSpr(o, p, 3.0f + 2.2f * HlRnd(h + 6u), 0.0f, HL_CELL_ORB, rgb, 0.90f * km * powf(sinf(3.14159265f * u), 1.5f) * tw, 2.0f);
    }
}
// the whole ward; returns the triangles it emitted
static int HlMedalBuild(const HlMedal *m, HlOut *o)
{
    const int t0 = o->triN, cap0 = o->triMax;
    const float B = 0.78f + 0.22f * HlBreath(m->now), S = 1.0f + 0.03f * HlBreath(m->now);
    const float km = HlSat(m->k) * (1.0f + 0.45f * HlSat(m->flare));  // the flare: brighter (k is already up to 1)
    // the turning parts' angles from the integrated clock, wrapped at 2 pi x 1000: every rate below that uses spin itself
    // (0.30, 0.165, 0.08, 0.25 rad / s) turns a whole number of times over the wrap, so it is seamless
    const float spin = (float)HlWrapD(m->spin, 6.2831853 * 1000.0);
    float rs[2];
    int i;
    if (!HlFinite3(m->feet) || !HlFinite3(m->chest) || !(m->k > 0.002f) || m->spin != m->spin) return 0;
    if (o->triMax > t0 + HL_MEDAL_TRI_MAX) o->triMax = t0 + HL_MEDAL_TRI_MAX;
    rs[0] = (float)HlWrapD(m->spin * HL_RING_A_SPIN, 6.2831853);
    rs[1] = (float)HlWrapD(m->spin * HL_RING_B_SPIN, 6.2831853);
    if (m->detail > 0) {
        HlSeal(o, m, km, B, S, spin);
        if (m->flare > 0.01f) {  // repelling: shock rings pushed out across the floor
            static const float U[3] = { 1.0f, 0.0f, 0.0f }, V[3] = { 0.0f, 0.0f, 1.0f };
            float c[3];
            memcpy(c, m->feet, sizeof c);
            c[1] -= 1.0f;
            HlPull(o, c, HL_SEAL_PULL);
            for (i = 0; i < 2; ++i) {
                const float u = HlFrac(m->now / HL_SHOCK_S + 0.5f * (float)i);
                HlRingLine(o, c, U, V, HL_SEAL_R * (1.0f + 1.3f * u), 5.0f + 6.0f * u, m->detail < 2 ? 20 : 32, 0.0f,
                           0.75f * HlSat(m->flare) * (1.0f - u) * (1.0f - u), 0.0f, 0.0f, 0.0f, kHlWhite);
            }
        }
        if (!m->firstPerson) {
            HlSigilRing(o, m, HL_RING_A_UP, HL_RING_A_R * S, HL_RING_A_TILT, (float)HlWrapD(m->spin * 0.21, 6.2831853), rs[0], km, B, 12);
            HlSigilRing(o, m, HL_RING_B_UP, HL_RING_B_R * S, HL_RING_B_TILT, (float)HlWrapD(-m->spin * 0.17 + 2.0, 6.2831853), rs[1], km, B, 10);
            HlRays(o, m, km, B, spin);
        }
    }
    if (!m->firstPerson) {  // the medallion itself: a small white-gold glint and a soft glow (the soul fire is beside it)
        const float bu = HlFrac(m->now / HL_BREATH_S);  // a soft halo leaves it at each breath
        HlSpr(o, m->chest, 22.0f * S, 0.0f, HL_CELL_SOFT, kHlRay, 0.40f * km * B, 0.0f);
        HlSpr(o, m->chest, 7.0f, 0.0f, HL_CELL_ORB, kHlWhite, 0.85f * km, 3.0f);
        HlSpr(o, m->chest, 15.0f * (1.0f + 0.4f * m->flare), 0.25f * spin, HL_CELL_SPARK, kHlWhite, 0.55f * km * (0.7f + 0.3f * B), 4.0f);
        if (bu < 0.45f) HlSpr(o, m->chest, 18.0f + 60.0f * (bu / 0.45f), 0.0f, HL_CELL_HALO, kHlLine, 0.35f * km * (1.0f - bu / 0.45f) * (1.0f - bu / 0.45f), 0.0f);
    }
    HlMotes(o, m, km);
    o->triMax = cap0;
    return o->triN - t0;
}

// ---------------------------------------------------------------- the candle
// smooth 0..1 value noise on a unit grid (screenfx.inc FxValueNoise's rule with this file's hash)
static float HlNoise(float x, float y, unsigned seed)
{
    float fx0, fy0, fx, fy, sx, sy, a, b, c, d;
    unsigned x0, x1, y0, y1;
    if (!(fabsf(x) < 1.0e6f) || !(fabsf(y) < 1.0e6f)) return 0.5f;
    fx0 = floorf(x), fy0 = floorf(y);
    fx = x - fx0, fy = y - fy0;
    sx = fx * fx * (3.0f - 2.0f * fx), sy = fy * fy * (3.0f - 2.0f * fy);
    x0 = (unsigned)(int)fx0 * 73856093u, x1 = (unsigned)((int)fx0 + 1) * 73856093u;
    y0 = (unsigned)(int)fy0 * 19349663u, y1 = (unsigned)((int)fy0 + 1) * 19349663u;
    a = HlRnd(seed ^ x0 ^ y0), b = HlRnd(seed ^ x1 ^ y0), c = HlRnd(seed ^ x0 ^ y1), d = HlRnd(seed ^ x1 ^ y1);
    return (a + (b - a) * sx) + ((c + (d - c) * sx) - (a + (b - a) * sx)) * sy;
}
// the mist's colour at share q of the reach in layer L (0 amber -> rose, 1 rose -> violet, 2 violet -> pale blue), warmed
// toward the flame's core near the candle while a ghost disturbs it
static void HlMistCol(float o[3], int L, float q, float fl)
{
    const float *const kFrom[3] = { kHlMistAmber, kHlMistRose, kHlMistViolet }, *const kTo[3] = { kHlMistRose, kHlMistViolet, kHlMistBlue };
    HlMix(o, kFrom[L], kTo[L], HlSmooth(0.05f, 1.0f, q));
    if (fl > 0.0f) {
        float w[3];
        HlMix(w, o, kHlFlameCore, 0.40f * fl * (1.0f - HlSat(q)));
        memcpy(o, w, sizeof w);
    }
}
// the soft outer edge of the mist at angle th: 0.92 .. 1.08 of the reach, wandering slowly (periodic in th: no seam)
static float HlMistEdge(const HlCandle *cd, float th, int L)
{
    const float drift = HlFrac(cd->now * 0.013f) * 64.0f;
    return 1.0f + 0.16f * (HlNoise(1.7f * cosf(th) + 3.0f + 5.0f * (float)L, 1.7f * sinf(th) + 3.0f + drift, cd->seed ^ 0xED6Eu) - 0.5f);
}
// one mist layer: a polar grid (a centre fan and rings) out to 1.1 x the reach, at its own height, its noise flowing out
// from the candle (two flow phases cross-faded: the pattern drifts outward for ever without stretching) and turning slowly
static void HlMistLayer(HlOut *o, const HlCandle *cd, float floorY, int L, int nr, int ns, float kc, float fl)
{
    static const float kUp[3] = { 4.0f, 26.0f, 58.0f }, kK[3] = { 0.42f, 0.30f, 0.20f }, kS[3] = { 150.0f, 120.0f, 100.0f };
    static const float kFlow[3] = { 0.26f, 0.20f, 0.16f }, kSpin[3] = { 0.050f, -0.070f, 0.090f };
    const float R = cd->R, y = floorY - kUp[L] * (1.0f + 0.8f * fl), Rout = 1.10f * R;
    const float rot = 6.2831853f * HlFrac(cd->now * kSpin[L] / 6.2831853f);
    const float phA = HlFrac(cd->phase * kFlow[L] + (float)L / 3.0f), phB = HlFrac(phA + 0.5f);
    const float wA = 1.0f - fabsf(1.0f - 2.0f * phA), D = 150.0f;
    const float breath = 0.85f + 0.15f * sinf(6.2831853f * HlFrac(cd->now / 6.3f + 0.3f * (float)L));
    HlV ring[2][33], mid;
    int j, s, cur = 0;
    if (ns > 32) ns = 32;
    for (j = 0; j <= nr; ++j) {
        const float r = Rout * powf((float)j / (float)nr, 0.85f), q = r / R;
        for (s = 0; s <= ns; ++s) {
            const float th = 6.2831853f * (float)s / (float)ns, cs = cosf(th), sn = sinf(th);
            const float qx = r * cosf(th + rot), qz = r * sinf(th + rot);  // the noise turns with the layer
            const float ux = r > 1.0f ? qx / r : 0.0f, uz = r > 1.0f ? qz / r : 0.0f;
            const float nA = HlNoise((qx - ux * D * phA) / kS[L] + 11.0f * (float)L, (qz - uz * D * phA) / kS[L], cd->seed + 0x3A1u + (unsigned)L);
            const float nB = HlNoise((qx - ux * D * phB) / kS[L] + 11.0f * (float)L + 5.3f, (qz - uz * D * phB) / kS[L] + 2.1f, cd->seed + 0x3B7u + (unsigned)L);
            const float n = wA * nA + (1.0f - wA) * nB;
            const float fall = 1.0f - HlSmooth(0.50f * R, R * HlMistEdge(cd, th, L), r);
            const float core = 0.80f + 0.20f * HlSmooth(0.0f, 60.0f, r);  // a little thinner right at the flame (no hollow: no ring)
            float p[3], col[3], part = 1.0f, k;
            p[0] = cd->c[0] + r * cs, p[1] = y, p[2] = cd->c[2] + r * sn;
            if (cd->playerOk) {  // the mist parts round the player walking through it
                const float dx = p[0] - cd->player[0], dz = p[2] - cd->player[2];
                part = 0.30f + 0.70f * HlSmooth(35.0f, 120.0f, sqrtf(dx * dx + dz * dz));
            }
            if (L == 0) HlPull(o, p, HL_SEAL_PULL);
            k = kK[L] * kc * (1.0f + 0.6f * fl) * fall * core * part * breath * (0.30f + 0.70f * HlSmooth(0.28f, 0.78f, n));
            HlMistCol(col, L, q, fl);
            HlVtx(&ring[cur][s], p, HlSat(k), col);
        }
        if (!j) {
            mid = ring[cur][0];  // the centre (all its angles are one point)
        } else if (j == 1) {
            for (s = 0; s < ns; ++s) HlTri(o, mid, ring[cur][s], ring[cur][s + 1]);
        } else {
            for (s = 0; s < ns; ++s) {
                HlTri(o, ring[!cur][s], ring[!cur][s + 1], ring[cur][s + 1]);
                HlTri(o, ring[!cur][s], ring[cur][s + 1], ring[cur][s]);
            }
        }
        cur = !cur;
    }
}
// the pillar: a warm camera-facing column of light flowing up; disturbed by a ghost it dances (its line sways with the
// height, its width flickers)
static void HlPillar(HlOut *o, const HlCandle *cd, float floorY, float H, float k, float fl)
{
    const int nb = cd->detail < 2 ? HL_PILLAR_BANDS / 2 : HL_PILLAR_BANDS;
    const float flow = HlFrac(cd->now * 0.55f);  // the bands climb 0.55 of a band a second
    const float A = 3.0f + 34.0f * fl;           // the dance's reach at the top (u)
    float ln[HL_PILLAR_BANDS + 1][3];
    int b, pass;
    for (b = 0; b <= nb; ++b) {  // the pillar's line, swaying more the higher it goes
        const float u = (float)b / (float)nb, a = A * powf(u, 1.3f);
        ln[b][0] = cd->c[0] + a * (sinf(6.2831853f * (HlFrac(cd->now * 1.7f) + 0.9f * u)) + 0.55f * sinf(6.2831853f * (HlFrac(cd->now * 3.3f) - 1.7f * u) + 1.3f));
        ln[b][1] = floorY - H * u;
        ln[b][2] = cd->c[2] + a * (sinf(6.2831853f * (HlFrac(cd->now * 1.3f) + 1.1f * u) + 2.0f) + 0.55f * sinf(6.2831853f * (HlFrac(cd->now * 2.9f) - 1.3f * u)));
    }
    for (pass = 0; pass < 2; ++pass) {  // 0 the wide warm body, 1 the narrow hot core
        for (b = 0; b < nb; ++b) {
            float w0 = 0.0f, w1 = 0.0f, k0 = 0.0f, k1 = 0.0f, c0[3] = { 0, 0, 0 }, c1[3] = { 0, 0, 0 };
            int e;
            for (e = 0; e < 2; ++e) {
                const float u = (float)(b + e) / (float)nb, hh = H * u;
                // the strength along the height: from 0.35 at the floor to 1 at the flame, then down to 0 at the top
                const float top = 1.0f - HlSmooth(HL_CANDLE_UP, H, hh);
                const float prof = hh < HL_CANDLE_UP ? 0.35f + 0.65f * HlSmooth(0.0f, HL_CANDLE_UP, hh) : top * top;
                const float bands = 0.72f + 0.28f * sinf(6.2831853f * (hh / 95.0f - flow));  // light flowing up
                const float jit = 1.0f + 0.25f * fl * sinf(6.2831853f * (HlFrac(cd->now * 5.3f) + 1.7f * u));
                const float w = (pass ? 12.0f * (1.0f - 0.55f * u) : HL_PILLAR_W * (1.0f - 0.72f * u)) * jit;
                const float kk = k * prof * bands * (pass ? 0.70f : 0.50f);
                float col[3];
                HlMix(col, pass ? kHlFlameCore : kHlAmber, kHlDeep, pass ? u * 0.6f : u);
                if (e) w1 = w, k1 = kk, memcpy(c1, col, sizeof c1);
                else w0 = w, k0 = kk, memcpy(c0, col, sizeof c0);
            }
            HlRibbon(o, ln[b], ln[b + 1], w0, w1, k0, k1, c0, c1);
        }
    }
}
// the rising mist: soft puffs (the atlas's mist cells) lifting off the layers and drifting outward, coloured as the mist
static void HlMistPuffs(HlOut *o, const HlCandle *cd, float floorY, float kc, float fl)
{
    int i;
    for (i = 0; i < HL_MIST_PUFFS; ++i) {
        const float per = 5.5f + 3.0f * HlRnd(cd->seed + 0x71u + (unsigned)i * 5u), x = cd->now / per + HlRnd(cd->seed + 0x72u + (unsigned)i * 5u);
        const unsigned cyc = (unsigned)(long)floorf(x), h = HlHash(cd->seed ^ 0x9157u ^ (unsigned)i * 0x9E3779B9u ^ cyc * 0x85EBCA6Bu);
        const float u = x - floorf(x), a = 6.2831853f * HlRnd(h + 1u);
        const float r = cd->R * (0.12f + 0.70f * sqrtf(HlRnd(h + 2u))) + 90.0f * u;  // drifting outward
        const float q = r / cd->R, fall = 1.0f - HlSmooth(0.60f * cd->R, cd->R * HlMistEdge(cd, a, 1), r);
        float p[3], col[3];
        p[0] = cd->c[0] + r * cosf(a);
        p[1] = floorY - (10.0f + (35.0f + 60.0f * HlRnd(h + 3u)) * u * (1.0f + 1.2f * fl));
        p[2] = cd->c[2] + r * sinf(a);
        HlMistCol(col, 1, q, fl);
        HlSpr(o, p, (50.0f + 40.0f * HlRnd(h + 4u)) * (0.75f + 0.5f * u), 6.2831853f * HlRnd(h + 5u) + 0.4f * u, HL_CELL_MIST0 + (int)(h & 1u),
              col, 0.20f * kc * (1.0f + 0.5f * fl) * powf(sinf(3.14159265f * u), 1.3f) * fall, 0.0f);
    }
}
// a ghost near (fl): flames and embers fly wildly out of the mist, spiralling up far higher than the sparks, then fade
static void HlWild(HlOut *o, const HlCandle *cd, float floorY, float kc, float fl)
{
    const float on = HlSmooth(0.05f, 0.60f, fl);
    int i;
    if (!(on > 0.0f)) return;
    for (i = 0; i < HL_WILD; ++i) {
        const float per = 1.0f + 0.8f * HlRnd(cd->seed + 0x91u + (unsigned)i * 3u), x = cd->now / per + HlRnd(cd->seed + 0x92u + (unsigned)i * 3u);
        const unsigned cyc = (unsigned)(long)floorf(x), h = HlHash(cd->seed ^ 0xF1A3u ^ (unsigned)i * 0x9E3779B9u ^ cyc * 0x85EBCA6Bu);
        const float u = x - floorf(x), r0 = 0.70f * cd->R * sqrtf(HlRnd(h + 1u)), a0 = 6.2831853f * HlRnd(h + 2u);
        const float swirl = (HlRnd(h + 3u) < 0.5f ? -1.0f : 1.0f) * (1.5f + 1.5f * HlRnd(h + 4u));
        const float a = a0 + swirl * u, r = r0 * (1.0f - 0.30f * u) + 45.0f * sinf(6.2831853f * (2.0f * u + HlRnd(h + 5u)));
        const float rise = (260.0f + 300.0f * HlRnd(h + 6u)) * (1.0f - (1.0f - u) * (1.0f - u));
        const int flame = HlRnd(h + 7u) < 0.4f;
        const float fk = 0.75f + 0.25f * sinf(6.2831853f * HlFrac(cd->now * 7.0f + HlRnd(h + 8u)));
        const float al = on * kc * powf(1.0f - u, 1.1f) * HlSmooth(0.0f, 0.06f, u) * fk;
        float p[3], col[3];
        p[0] = cd->c[0] + r * cosf(a) + 14.0f * sinf(6.2831853f * (3.1f * u + HlRnd(h + 9u)));
        p[1] = floorY - 6.0f - rise;
        p[2] = cd->c[2] + r * sinf(a) + 14.0f * cosf(6.2831853f * (2.7f * u + HlRnd(h + 10u)));
        if (flame) {  // a tongue of flame: amber to deep red, shrinking
            HlMix(col, kHlFlameCore, kHlAmber, u * 1.8f);
            if (u > 0.55f) HlMix(col, kHlAmber, kHlDeep, (u - 0.55f) / 0.45f);
            HlSpr(o, p, (20.0f + 14.0f * HlRnd(h + 11u)) * (1.0f - 0.6f * u), 0.0f, HL_CELL_SOFT, col, 0.75f * al, 2.0f);
            HlSpr(o, p, (6.0f + 4.0f * HlRnd(h + 12u)) * (1.0f - 0.5f * u), 0.0f, HL_CELL_ORB, kHlFlameCore, 0.70f * al * (1.0f - u), 2.0f);
        } else {      // an ember: white-hot, cooling to red
            if (u < 0.45f) HlMix(col, kHlSparkHot, kHlSparkMid, u / 0.45f);
            else HlMix(col, kHlSparkMid, kHlSparkCool, (u - 0.45f) / 0.55f);
            HlSpr(o, p, 2.5f + 1.5f * HlRnd(h + 11u), 0.0f, (h & 3u) == 0u ? HL_CELL_SPARK : HL_CELL_ORB, col, 0.95f * al, 1.5f);
        }
    }
}
// the whole candle; returns the triangles it emitted
static int HlCandleBuild(const HlCandle *cd, HlOut *o)
{
    const int t0 = o->triN, lo = cd->detail < 2;
    const float fl = HlSat(cd->flare), kc = HlSat(cd->k), k = kc * (1.0f + 0.5f * fl), floorY = cd->c[1] + HL_CANDLE_UP;
    const float H = HL_PILLAR_H * (0.45f + 0.55f * HlSat(cd->burn));
    const float flick = 0.86f + 0.09f * sinf(6.2831853f * HlFrac(cd->now * 2.1f)) + 0.05f * sinf(6.2831853f * HlFrac(cd->now * 4.7f + 0.3f));
    HlCandle c2;
    float fp[3];
    int i;
    if (!HlFinite3(cd->c) || !(cd->k > 0.002f) || cd->phase != cd->phase || cd->now != cd->now) return 0;
    c2 = *cd;  // the reach: 400 unless the caller's is sane
    if (!(c2.R > 50.0f && c2.R < 5000.0f)) c2.R = 400.0f;
    if (c2.playerOk && !HlFinite3(c2.player)) c2.playerOk = 0;
    cd = &c2;
    if (cd->detail > 0) {
        for (i = 0; i < (lo ? 2 : 3); ++i) HlMistLayer(o, cd, floorY, i, lo ? 4 : 6, lo ? 16 : 24, kc, fl);
        HlPillar(o, cd, floorY, H, k * flick, fl);
    }
    HlMistPuffs(o, cd, floorY, kc, fl);
    for (i = 0; i < 3; ++i) {  // the pillar's body: soft warm glows up its height (volume round the flowing bands)
        const float gp[3] = { cd->c[0], floorY - H * (0.30f + 0.22f * (float)i), cd->c[2] };
        HlSpr(o, gp, (58.0f - 12.0f * (float)i) * (0.6f + 0.4f * HlSat(cd->burn)), 0.0f, HL_CELL_SOFT, kHlAmber,
              (0.24f - 0.06f * (float)i) * k * flick, 0.0f);
    }
    // the flame: a soft glow, a hot core and two tongues above it (lashing about while a ghost disturbs it)
    HlSpr(o, cd->c, 70.0f, 0.0f, HL_CELL_SOFT, kHlAmber, 0.34f * k * flick, 0.0f);
    HlSpr(o, cd->c, 15.0f, 0.0f, HL_CELL_ORB, kHlFlameCore, 0.90f * k * flick, 3.0f);
    for (i = 0; i < 2; ++i) {
        const float sw = 3.0f + 14.0f * fl;
        fp[0] = cd->c[0] + sw * sinf(6.2831853f * HlFrac(cd->now * (1.3f + 0.6f * (float)i + 2.2f) + 0.4f * (float)i));
        fp[1] = cd->c[1] - 14.0f - 14.0f * (float)i * (1.0f + 0.5f * fl);
        fp[2] = cd->c[2] + sw * cosf(6.2831853f * HlFrac(cd->now * (1.1f + 0.5f * (float)i + 1.9f)));
        HlSpr(o, fp, (12.0f - 3.0f * (float)i) * (1.0f + 0.3f * fl), 0.0f, HL_CELL_SOFT, kHlFlameCore, (0.55f - 0.15f * (float)i) * k * flick, 2.0f);
    }
    {   // the sparks: rising from the flame, swaying, cooling from white to orange to red; a ghost near adds up to half again
        // (fixed periods: the flare changes only how many and how strong, never a running spark's clock)
        const int n = (int)((float)HL_SPARKS * 1.5f * HlSat(cd->sparkK) + 0.5f), base = (int)((float)HL_SPARKS * HlSat(cd->sparkK) + 0.5f);
        for (i = 0; i < n; ++i) {
            const float per = 1.5f + 1.0f * HlRnd(cd->seed + 0x51u + (unsigned)i * 7u);
            const float x = cd->now / per + HlRnd(cd->seed + 0x52u + (unsigned)i * 7u);
            const unsigned cyc = (unsigned)(long)floorf(x), h = HlHash(cd->seed ^ (unsigned)i * 0x9E3779B9u ^ cyc * 0x85EBCA6Bu);
            const float u = x - floorf(x), a = 6.2831853f * HlRnd(h + 1u), r0 = 22.0f * sqrtf(HlRnd(h + 2u));
            const float rise = (190.0f + 170.0f * HlRnd(h + 3u)) * (1.0f + 0.4f * fl) * (1.0f - (1.0f - u) * (1.0f - u));
            const float sway = (6.0f + 12.0f * HlRnd(h + 4u)) * (1.0f + 1.5f * fl) * sinf(6.2831853f * (u * (1.0f + HlRnd(h + 5u)) + HlRnd(h + 6u)));
            const float extra = i < base ? 1.0f : HlSat(fl * (float)(n - base) - (float)(i - base));  // the extra ones fade in
            float p[3], col[3];
            p[0] = cd->c[0] + r0 * cosf(a) + sway * cosf(a + 1.57f);
            p[1] = cd->c[1] - 6.0f - rise;
            p[2] = cd->c[2] + r0 * sinf(a) + sway * sinf(a + 1.57f);
            if (u < 0.45f) HlMix(col, kHlSparkHot, kHlSparkMid, u / 0.45f);
            else HlMix(col, kHlSparkMid, kHlSparkCool, (u - 0.45f) / 0.55f);
            HlSpr(o, p, (2.2f + 1.6f * HlRnd(h + 7u)) * (1.0f - 0.45f * u), 0.0f, (h & 3u) == 0u ? HL_CELL_SPARK : HL_CELL_ORB, col,
                  extra * 0.95f * k * powf(1.0f - u, 1.2f) * HlSmooth(0.0f, 0.08f, u) * (0.75f + 0.25f * sinf(6.2831853f * HlFrac(cd->now * 6.0f + HlRnd(h + 8u)))),
                  1.5f);
        }
    }
    HlWild(o, cd, floorY, kc, fl);
    return o->triN - t0;
}
// the detail a candle gets from the triangles left, keeping the low detail's share for each candle after it (nearest
// first: every candle keeps its ring before a near one takes the full detail), and the budget level's "deep" (low at best)
static int HlCandleDetail(int left, int after, int deep)
{
    if (after < 0) after = 0;
    if (!deep && left - after * HL_CANDLE_LOW >= HL_CANDLE_FULL) return 2;
    if (left >= HL_CANDLE_LOW) return 1;
    return 0;
}

// ---------------------------------------------------------------- the candle under Thermal Vision (geometry only)
// a hot point at the flame (white in the middle, yellow, orange) and heat rising and wavering above it; returns triangles
static int HlCandleHeat(const float c[3], float k, float now, unsigned seed, HlOut *o)
{
    const int t0 = o->triN, nb = 6;
    const float ph = HlRnd(seed + 9u);
    int b;
    if (!HlFinite3(c) || !(k > 0.002f)) return 0;
    {   // the flame's hot point: a small camera-facing disc (a ribbon pair crossing it)
        const float P[3] = { c[0], c[1] + 10.0f, c[2] }, Q[3] = { c[0], c[1] - 18.0f, c[2] };
        HlRibbon(o, P, c, 7.0f, 9.0f, 0.55f * k, 1.0f * k, kHlHeatYellow, kHlHeatWhite);
        HlRibbon(o, c, Q, 9.0f, 3.0f, 1.0f * k, 0.35f * k, kHlHeatWhite, kHlHeatYellow);
    }
    for (b = 0; b < nb; ++b) {  // the heat rising: a narrow plume, wavering, from yellow to orange to nothing
        const float u0 = (float)b / (float)nb, u1 = (float)(b + 1) / (float)nb;
        const float s0 = 4.0f * u0 * sinf(6.2831853f * HlFrac(now * 0.9f + u0 * 1.3f + ph));
        const float s1 = 4.0f * u1 * sinf(6.2831853f * HlFrac(now * 0.9f + u1 * 1.3f + ph));
        const float P[3] = { c[0] + s0, c[1] - 18.0f - HL_HEAT_H * u0, c[2] }, Q[3] = { c[0] + s1, c[1] - 18.0f - HL_HEAT_H * u1, c[2] };
        float c0[3], c1[3];
        HlMix(c0, kHlHeatYellow, kHlHeatOrange, u0 * 1.6f);
        HlMix(c1, kHlHeatYellow, kHlHeatOrange, u1 * 1.6f);
        HlRibbon(o, P, Q, HL_HEAT_W * (0.5f + 0.5f * u0), HL_HEAT_W * (0.5f + 0.5f * u1), 0.55f * k * (1.0f - u0) * (1.0f - u0),
                 0.55f * k * (1.0f - u1) * (1.0f - u1), c0, c1);
    }
    return o->triN - t0;
}
#endif
