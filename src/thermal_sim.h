// v3.59 TV359: Thermal Vision, the pure rules (no game memory, no Windows): included by src/screenfx.inc and by the native
// test test/thermal_sim_test.c. Plan: staging/v359_feedback/w3_thermal/PLAN.md (USER_FEEDBACK_v358: "For Thermal Vision
// do not allow us to see heat through walls and objects"; "improve on the foot prints for the player by making it shaped
// like either Eileen's or Henry's depending on which character we're playing").
//
// 1. Walls hide heat. In every room with lights the game's light grid (0x433F00, called at 0x4EFBDC in the render frame
//    0x4EFBC0, after the 3D pass and before the scene hook 0x4EFBFD) flushes full-screen strips through 0x564210 with GS
//    TEST 0x3000D (ZTE, ZTST ALWAYS) at GS z 10000 and without the "no z write" byte [0x137F978] the game's other effects
//    set around their flushes: the depth buffer then holds 0.000596 everywhere (a wall at view depth ~27 000), so the heat
//    redraw (depth test GREATEREQUAL) passed over every wall (KB: depthfix.inc, staging/v331_feedback/w3_depth). While
//    Thermal Vision is on, Refined sets [0x137F978] = 1 around that one call, as the game does for its own effects: the
//    grid's colours are the same (ZTST ALWAYS), the scene's depth stays, walls / doors / furniture hide the bodies behind
//    them. ThDepthWanted decides it per frame; ThPrintDepth says whether this frame's depth is the scene's.
// 2. Footprints shaped like the shoes of who walks: Henry's boots (one sole: the ball, the arch on the outer edge, the
//    heel), Eileen's heeled shoes (a narrow sole and a separate heel dot), the old oval for the walking monsters. A shape
//    is one or two parts that never overlap (a sole strip from heel to toe, or an egg fanned from its centre: warm middle,
//    cooler rim) in the print's own frame: a along the walk (+ = toward the toe), b across it (+ = away from the walking
//    line, so the right and left prints mirror).
//    Who the player is: the hip bones' spacing of the model drawn (rigid in every pose: Playable Eileen 24.1 u, vanilla
//    Henry 36.0 u; sh4-player-effects sizes.md), with a dead band; without bones Playable Eileen's own SH4PE_Enabled().
#ifndef THERMAL_SIM_H
#define THERMAL_SIM_H
#include <math.h>

// ---------------------------------------------------------------- 1. the depth (walls hide heat)
#define TH_GRID_FLAG_VA    0x137F978u  // GfxFlush2dBatch 0x564210: == 1 -> SetRenderState(ZWRITEENABLE, 0) after its GS test
#define TH_GRID_CALL_VA    0x4EFBDCu   // `call 433F00` (E8 1F 43 F4 FF) in 0x4EFBC0, behind `if (0x55DD80() && ![0xFD5C2C])`
#define TH_GRID_FN_VA      0x433F00u

// the grid draws without a depth write this frame: the switch on ([ScreenEffects] ThermalTrueDepth), the hook in, Thermal
// Vision's body heat live (the filter, gameplay or a real-time cut-scene: ThermHeatLive), the shader not failed
static int ThDepthWanted(int keyOn, int hookIn, int heatLive)
{
    return keyOn && hookIn && heatLive;
}
// the depth at the scene hook is the scene's own: the hook is in and the grid either did not draw this frame (a room
// without such lights: the scene's depth as drawn) or drew without a depth write (kept). 0 = not known (no hook) or
// overwritten: the footprints keep v3.58's no-depth draw (with the collision wall test)
static int ThPrintDepth(int hookIn, int gridRan, int gridKept)
{
    if (!hookIn) return 0;
    return !gridRan || gridKept;
}

// ---------------------------------------------------------------- 2. the footprints
// v3.60 TS360: + what each monster walks on: a bare foot (Gum Head), a hand (the Twin Victim walks on its hands), a paw (the
// Sniffer Dog), the Tremer's belly smear, the Wheelchair's wheel track (the oval stays: a type the gait table does not know)
enum { TPS_OVAL, TPS_BOOT, TPS_HEEL, TPS_BARE, TPS_HAND, TPS_PAW, TPS_SMEAR, TPS_WHEEL, TPS_N };
static const char *const kTpsName[TPS_N] = { "the old oval", "Henry's boots", "Eileen's heels", "bare feet", "hands", "paws",
                                             "a belly smear", "wheel tracks" };

#define TP_HIPS_E        24.1f   // Playable Eileen's hip bones (5 / 2) apart
#define TP_HIPS_H        36.0f   // vanilla Henry's
#define TP_HIPS_TO_H     31.5f   // at or over this: Henry's boots ...
#define TP_HIPS_TO_E     28.5f   // ... at or under this: Eileen's heels; between: as before (a dead band)
// who is played: hips = the measured spacing (hipsOk 0: no usable bones), peOn = Playable Eileen's SH4PE_Enabled() (-1: no
// such export / not loaded), prev = the shape used so far (-1: none yet)
static int TpBodyShape(float hips, int hipsOk, int peOn, int prev)
{
    if (hipsOk && hips > 2.0f && hips < 200.0f) {
        if (hips >= TP_HIPS_TO_H) return TPS_BOOT;
        if (hips <= TP_HIPS_TO_E) return TPS_HEEL;
        if (prev == TPS_BOOT || prev == TPS_HEEL) return prev;
        return hips >= 0.5f * (TP_HIPS_E + TP_HIPS_H) ? TPS_BOOT : TPS_HEEL;
    }
    if (prev == TPS_BOOT || prev == TPS_HEEL) return prev;  // a frame without bones keeps the last shape
    return peOn == 1 ? TPS_HEEL : TPS_BOOT;
}
// the print's distance left / right of the walking line (the root between the feet), by shape (u)
static float TpShapeSide(int shape)
{
    switch (shape) {  // v3.60 TS360: the new shapes (used by the stride rule only; bone prints lie where the limb is)
    case TPS_BOOT: return 11.0f;
    case TPS_HEEL: return 8.0f;
    case TPS_BARE: return 12.0f;
    case TPS_HAND: return 45.0f;
    case TPS_PAW: return 9.0f;
    case TPS_SMEAR: return 0.0f;  // under the belly, on the line
    case TPS_WHEEL: return 55.0f;
    default: return 10.0f;
    }
}

// A print is one or two parts that never overlap (the draw is additive: an overlap would show as a bright seam):
// - a FAN: an egg fanned from its centre. Centre (ca, cb); half length la; half width wf at the front end, wr at the back
//   (blended along the length); the front half leans `tilt` toward the walking line (b -= tilt x max(0, cos th): the
//   big toe's side); the centre's heat kc, the rim's ke (x the print's own fade); ns rim points. v3.17.1's oval, the
//   heel's dot.
// - a SOLE: stations along the foot, heel to toe, each with its inner edge bi (< 0: toward the walking line), its outer
//   edge bo and its heat k (at the middle; the edges TP_EDGE_K of it): a strip of 4 triangles between two stations. The
//   pressure of a step: the heel and the ball warmest, the arch and the toe tip cooler; the inner edge cut in at the arch.
typedef struct { float ca, cb, la, wf, wr, tilt, kc, ke; int ns; } TpPad;
typedef struct { float a, bi, bo, k; } TpSt;
#define TP_ST_MAX 14
#define TP_EDGE_K 0.40f
enum { TPP_FAN, TPP_SOLE };
typedef struct { int kind; TpPad fan; int nst; TpSt st[TP_ST_MAX]; } TpPart;
#define TP_PARTS_MAX 6  // v3.60 TS360: 2 -> 6 (a hand: the palm, four fingers and the thumb)
typedef struct { int n; TpPart part[TP_PARTS_MAX]; } TpShapeDef;
#define TP_FAN(ca, cb, la, wf, wr, kc, ke, ns) { TPP_FAN, { ca, cb, la, wf, wr, 0.0f, kc, ke, ns } }  // v3.60 TS360
// sizes at bind scale (world units: ~0.5 cm a unit; Henry's boot ~29 x 11 cm, Eileen's shoe ~23 x 7 cm; sizes.md)
static const TpShapeDef kTpShape[TPS_N] = {
    { 1, { { TPP_FAN, { 0.0f, 0.0f, 21.0f, 12.0f, 12.0f, 0.0f, 1.00f, 0.35f, 12 } } } },  // v3.17.1's oval (TP_L 42 x TP_W 24)
    { 1, { { TPP_SOLE, { 0 }, 13, {                  // Henry's boot: one sole, heel (a -28.5) to toe (+29)
        { -28.5f, -4.0f, 5.0f, 0.55f }, { -26.0f, -7.5f, 8.5f, 0.85f }, { -21.0f, -9.0f, 9.8f, 0.95f },   // the heel ...
        { -15.0f, -8.8f, 9.6f, 0.95f }, { -10.0f, -6.5f, 8.6f, 0.70f },
        { -5.0f, -3.0f, 8.0f, 0.55f }, { 0.0f, -4.5f, 9.5f, 0.65f },                                       // ... the arch (cut in) ...
        { 5.0f, -8.5f, 10.8f, 0.85f }, { 11.0f, -10.8f, 11.6f, 1.00f }, { 17.0f, -10.5f, 10.8f, 0.95f },  // ... the ball ...
        { 22.0f, -9.0f, 9.0f, 0.80f }, { 26.0f, -6.0f, 6.5f, 0.60f }, { 29.0f, -2.5f, 2.0f, 0.40f } } } } },  // ... the toe, leaning in
    { 2, { { TPP_SOLE, { 0 }, 8, {                   // Eileen's heeled shoe: the sole under the ball and the toes ...
        { -5.5f, -2.0f, 2.5f, 0.50f }, { -2.0f, -3.5f, 5.0f, 0.65f }, { 3.0f, -6.0f, 6.8f, 0.90f }, { 9.0f, -7.2f, 7.2f, 1.00f },
        { 15.0f, -7.0f, 5.8f, 0.90f }, { 19.5f, -6.0f, 3.5f, 0.70f }, { 22.5f, -4.5f, 0.5f, 0.50f }, { 23.5f, -3.2f, -1.0f, 0.35f } } },
           { TPP_FAN, { -19.0f, 0.0f, 4.2f, 4.2f, 4.2f, 0.0f, 1.00f, 0.45f, 8 } } } },        // ... and the heel's tip, 9 u behind it
    // v3.60 TS360: a bare foot (Gum Head): one sole, heel to ball (the arch cut in on the inner edge), then five toes
    // ahead of the ball, the big toe on the inner side (b < 0), each its own pad with a gap (no overlap: no bright seam)
    { 6, { { TPP_SOLE, { 0 }, 10, {
        { -24.0f, -3.5f, 3.5f, 0.50f }, { -21.5f, -7.0f, 7.0f, 0.85f }, { -17.0f, -8.0f, 8.2f, 0.95f }, { -11.5f, -6.5f, 8.2f, 0.75f },
        { -5.5f, -3.8f, 8.4f, 0.55f }, { 0.5f, -5.5f, 9.0f, 0.65f }, { 5.5f, -8.8f, 9.6f, 0.90f }, { 9.0f, -9.6f, 9.4f, 1.00f },
        { 11.5f, -8.6f, 8.4f, 0.80f }, { 13.0f, -6.5f, 6.0f, 0.55f } } },
           TP_FAN(18.2f, -6.2f, 4.4f, 3.6f, 3.6f, 0.95f, 0.40f, 8), TP_FAN(18.6f, 0.4f, 3.4f, 2.5f, 2.5f, 0.85f, 0.35f, 6),
           TP_FAN(17.6f, 5.3f, 3.0f, 2.2f, 2.2f, 0.80f, 0.35f, 6), TP_FAN(16.0f, 9.5f, 2.7f, 2.0f, 2.0f, 0.75f, 0.30f, 6),
           TP_FAN(14.0f, 12.9f, 2.2f, 1.7f, 1.7f, 0.70f, 0.30f, 6) } },
    // v3.60 TS360: a hand (the Twin Victim walks on its two great hands, fingers flat and forward): the palm, four fingers
    // ahead of it and the thumb on the inner side; drawn x 1.3 for the Twins (wrist to fingertip ~73 u, its bones)
    { 6, { TP_FAN(0.0f, 0.0f, 16.0f, 13.0f, 10.5f, 1.00f, 0.40f, 14), TP_FAN(26.0f, -9.6f, 8.5f, 3.0f, 3.0f, 0.85f, 0.35f, 8),
           TP_FAN(28.0f, -3.2f, 9.5f, 3.1f, 3.1f, 0.85f, 0.35f, 8), TP_FAN(26.8f, 3.2f, 8.8f, 3.0f, 3.0f, 0.80f, 0.35f, 8),
           TP_FAN(23.5f, 9.1f, 7.0f, 2.6f, 2.6f, 0.75f, 0.30f, 8), TP_FAN(5.0f, -18.5f, 6.5f, 3.2f, 3.2f, 0.80f, 0.35f, 8) } },
    // v3.60 TS360: a paw (the Sniffer Dog): the main pad, wider behind, and four toe pads in an arc ahead of it
    { 5, { TP_FAN(0.0f, 0.0f, 5.5f, 5.5f, 7.0f, 1.00f, 0.40f, 10), TP_FAN(9.6f, -2.4f, 2.2f, 2.2f, 2.2f, 0.85f, 0.35f, 6),
           TP_FAN(9.6f, 2.4f, 2.2f, 2.2f, 2.2f, 0.85f, 0.35f, 6), TP_FAN(7.8f, -6.8f, 2.2f, 2.2f, 2.2f, 0.80f, 0.35f, 6),
           TP_FAN(7.8f, 6.8f, 2.2f, 2.2f, 2.2f, 0.80f, 0.35f, 6) } },
    // v3.60 TS360: the Tremer's belly: a long smear along its crawl, cooler than a foot
    { 1, { TP_FAN(0.0f, 0.0f, 26.0f, 6.0f, 9.0f, 0.75f, 0.20f, 12) } },
    // v3.60 TS360: a wheel's track: a thin strip one step long (a 1 u gap to the next: the strips never overlap)
    { 1, { { TPP_SOLE, { 0 }, 2, { { -14.5f, -2.2f, 2.2f, 0.70f }, { 14.5f, -2.2f, 2.2f, 0.70f } } } } },
};
#define TP_TRI_MAX 72  // triangles of one print (the boot: 12 x 4 = 48; Eileen's: 7 x 4 + 8 = 36; the oval 12; v3.60 TS360: the
                       // bare foot 9 x 4 + 8 + 4 x 6 = 68, the hand 14 + 5 x 8 = 54, the paw 10 + 4 x 6 = 34)
typedef struct { float a, b, k; } TpPt;
// the rim point s of a fan (0 .. ns, ns = 0 again)
static void TpPadRim(const TpPad *p, int s, TpPt *o)
{
    const float th = 6.2831853f * (float)s / (float)p->ns, c = cosf(th), w = p->wr + (p->wf - p->wr) * 0.5f * (1.0f + c);
    o->a = p->ca + p->la * c;
    o->b = p->cb + w * sinf(th) - p->tilt * (c > 0.0f ? c : 0.0f);
    o->k = p->ke;
}
static void TpStPt(const TpSt *s, int col, TpPt *o)  // a station's inner edge (0), middle (1), outer edge (2)
{
    o->a = s->a;
    o->b = col == 0 ? s->bi : col == 2 ? s->bo : 0.5f * (s->bi + s->bo);
    o->k = col == 1 ? s->k : s->k * TP_EDGE_K;
}
static int TpTri(TpPt *t, int n, int max, const TpPt *a, const TpPt *b, const TpPt *c)
{
    if (n >= max) return n;
    t[3 * n] = *a, t[3 * n + 1] = *b, t[3 * n + 2] = *c;
    return n + 1;
}
// the triangles of a shape (3 points each, in the print's frame, k = the heat x 1 at a fresh print); returns the count
static int TpShapeTris(int shape, TpPt *t, int max)
{
    const TpShapeDef *d = &kTpShape[shape >= 0 && shape < TPS_N ? shape : TPS_OVAL];
    int i, s, n = 0;
    for (i = 0; i < d->n; ++i) {
        const TpPart *q = &d->part[i];
        if (q->kind == TPP_FAN) {
            const TpPad *p = &q->fan;
            for (s = 0; s < p->ns; ++s) {
                TpPt c, r0, r1;
                c.a = p->ca, c.b = p->cb, c.k = p->kc;
                TpPadRim(p, s, &r0);
                TpPadRim(p, s + 1, &r1);
                n = TpTri(t, n, max, &c, &r0, &r1);
            }
        } else {
            for (s = 0; s + 1 < q->nst; ++s) {
                TpPt p0[3], p1[3];
                int c;
                for (c = 0; c < 3; ++c) TpStPt(&q->st[s], c, &p0[c]), TpStPt(&q->st[s + 1], c, &p1[c]);
                n = TpTri(t, n, max, &p0[0], &p1[0], &p0[1]);  // (one turning, as the fans: no fold between the strips)
                n = TpTri(t, n, max, &p0[1], &p1[0], &p1[1]);
                n = TpTri(t, n, max, &p0[1], &p1[1], &p0[2]);
                n = TpTri(t, n, max, &p0[2], &p1[1], &p1[2]);
            }
        }
    }
    return n;
}
// the print's frame in the world: fwd (fx, fz) the walk direction (unit), side +1 / -1 (the print lies at side x out of the
// line, out = side x (-fz, fx)); a / b -> x / z
static void TpShapeToWorld(const TpPt *p, float cx, float cz, float fx, float fz, int side, float sc, float *x, float *z)
{
    const float ox = -fz * (float)side, oz = fx * (float)side;
    *x = cx + (p->a * fx + p->b * ox) * sc;
    *z = cz + (p->a * fz + p->b * oz) * sc;
}

// ---------------------------------------------------------------- 3. v3.60 TS360: each monster's prints (QA 5)
// "make all monster's heat trails match their foot / hand / fist prints". Each walking type has a gait: what touches the
// floor (bones read from the stock models, staging/v360_feedback/w3_thermal/PLAN.md section 2), the print's shape and
// scale. A print is made when a contact bone comes DOWN: it was lifted (TP_LIFT_H above its lowest height of late) and is
// back near the floor (TP_DOWN_H), at least minGap from that limb's last print; the print lies under the limb, turned
// from its base bone (heel / wrist) to its tip (toe / fingers), mirrored by the side of the body it is on. A type the
// table does not know, a model whose bone count is not the table's, or a walker that walks TP_FALLBACK_STEPS steps with
// no bone print: the stride rule of v3.17.1 (a print every `step`, left / right) with the type's shape.
// Flying / floating ones leave none: Hummer 03, the victims' ghosts 0B .. 0F (hidden under Thermal Vision anyway), the
// Conjoined Bodies (hanging; Walter's type 10 too), Whitestool 02, the hanging figure 04, Wall Men 05 (in the walls).
typedef struct { signed char tip, base; float aTip; } TpLimb;  // tip: the contact bone; base: -1 = turned along the walk
typedef struct {
    short type, bones;         // the enemy type and its model's bone count (0 = no bones: the stride rule)
    unsigned char shape, nlimb, both;  // both: the stride rule prints left AND right each step (wheels)
    float sc, step, minGap;    // the print's scale; the stride rule's step (u); a limb's least distance between prints
    TpLimb limb[4];            // aTip: where the tip bone lies on the shape's a axis (shape units, before sc)
} TpGait;
#define TP_LIFT_H         7.0f  // a limb is lifted this much above its lowest height of late (u)
#define TP_DOWN_H         3.0f  // and down again within this of it
#define TP_LO_RISE        6.0f  // the lowest height of late rises this fast (u / s: stairs, a slope)
#define TP_CLEAR_MAX     45.0f  // never a print from a limb this far above the walker's floor
#define TP_FALLBACK_STEPS 4.0f  // the stride rule after this many steps of travel without a bone print
static const TpGait kTpGait[] = {
    { 0x06, 0, TPS_WHEEL, 0, 1, 1.0f, 30.0f, 0.0f, { { 0 } } },                                   // Wheelchair: its wheels
    { 0x07, 37, TPS_BARE, 2, 0, 1.0f, 40.0f, 22.0f, { { 24, 4, 11.0f }, { 20, 7, 11.0f } } },      // Gum Head: toes / ankles
    { 0x08, 37, TPS_HAND, 2, 0, 1.3f, 60.0f, 30.0f, { { 31, 16, 38.0f }, { 26, 21, 38.0f } } },    // Twin Victim: fingertips / wrists
    { 0x09, 0, TPS_SMEAR, 0, 0, 1.0f, 30.0f, 0.0f, { { 0 } } },                                   // Tremer: its belly
    { 0x0A, 38, TPS_PAW, 4, 0, 0.85f, 28.0f, 14.0f, { { 15, -1, 0.0f }, { 10, -1, 0.0f }, { 16, -1, 0.0f }, { 21, -1, 0.0f } } },  // Sniffer Dog: 4 paws
    { 0x10, 55, TPS_BOOT, 2, 0, 1.0f, 40.0f, 24.0f, { { 41, 4, 13.0f }, { 40, 7, 13.0f } } },      // Walter (stalker / final): shoes
    { 0x11, 36, TPS_BOOT, 2, 0, 0.95f, 40.0f, 24.0f, { { 22, 4, 13.0f }, { 24, 7, 13.0f } } },     // the Patient: shoes
};
#define TP_GAITS ((int)(sizeof kTpGait / sizeof kTpGait[0]))
static const TpGait *TpGaitOf(int type)  // NULL: no prints (flying, floating, hanging, in a wall, unknown)
{
    int i;
    for (i = 0; i < TP_GAITS; ++i)
        if (kTpGait[i].type == type) return &kTpGait[i];
    return NULL;
}
// the bone rule applies to this model: the table has limbs, the model's bone count is the table's, every bone inside
static int TpGaitBones(const TpGait *g, int nbones)
{
    int j;
    if (!g || !g->nlimb || g->bones <= 0 || nbones != g->bones) return 0;
    for (j = 0; j < g->nlimb; ++j)
        if (g->limb[j].tip < 0 || g->limb[j].tip >= nbones || g->limb[j].base >= nbones) return 0;
    return 1;
}
typedef struct { float lo, lastX, lastZ; int have, lifted, printed; } TpLimbSt;
// one frame of a limb: clear = the tip's height above the walker's floor (u; y is down in the game: floor y - tip y),
// (x, z) the tip, dt the seconds since the last frame. 1 = it came down: a print here (the state is moved on)
static int TpLimbStep(TpLimbSt *s, float clear, float x, float z, float dt, float minGap)
{
    if (!_finite(clear + x + z)) return 0;
    if (!(dt >= 0.0f) || dt > 0.5f) dt = 0.5f;
    if (!s->have) {
        s->have = 1, s->lo = clear, s->lifted = 0, s->printed = 0, s->lastX = x, s->lastZ = z;
        return 0;
    }
    if (clear < s->lo) s->lo = clear;
    else {
        s->lo += TP_LO_RISE * dt;
        if (s->lo > clear) s->lo = clear;
    }
    if (clear > s->lo + TP_LIFT_H) s->lifted = 1;
    if (s->lifted && clear <= s->lo + TP_DOWN_H && clear <= TP_CLEAR_MAX) {
        const float dx = x - s->lastX, dz = z - s->lastZ;
        s->lifted = 0;  // (a limb set down near its last print: no second print, and it must lift again)
        if (s->printed && dx * dx + dz * dz < minGap * minGap) return 0;
        s->lastX = x, s->lastZ = z, s->printed = 1;
        return 1;
    }
    return 0;
}
// a bone print's frame: fwd from the base bone to the tip (else the walk's direction wx / wz), the centre aTip x sc
// behind the tip, the side by which side of the walker's line (root, walk direction) the tip is on. 0 = no direction
static int TpLimbPlace(const float tip[3], const float *base, const float root[3], float wx, float wz, float aTip, float sc,
                       float *cx, float *cz, float *fx, float *fz, int *side)
{
    float dx = 0.0f, dz = 0.0f, len = 0.0f, o;
    if (base) dx = tip[0] - base[0], dz = tip[2] - base[2], len = sqrtf(dx * dx + dz * dz);
    if (!(len >= 2.0f) || !_finite(len)) {
        len = sqrtf(wx * wx + wz * wz);
        if (!(len > 1e-4f) || !_finite(len)) return 0;
        dx = wx, dz = wz;
    }
    *fx = dx / len, *fz = dz / len;
    *cx = tip[0] - *fx * aTip * sc;
    *cz = tip[2] - *fz * aTip * sc;
    len = sqrtf(wx * wx + wz * wz);  // the side: by the walk's line when it is known, else by the print's own forward
    if (len > 1e-4f) o = (tip[0] - root[0]) * (-wz / len) + (tip[2] - root[2]) * (wx / len);
    else o = (tip[0] - root[0]) * -*fz + (tip[2] - root[2]) * *fx;
    *side = o < 0.0f ? -1 : 1;
    return 1;
}

// ---------------------------------------------------------------- 4. v3.60 TS360: the final boss (Issues 4 and 5)
// The Conjoined Bodies (type 10, kind 7, model 0x62 = enemy_killer_last.bin entry 6, textures entry 1; the task in
// gWalterBodies [0x0FD0FD0], decomp en_4a4e20.c) is one model: the flesh (slots 1 .. 4, and slot 0's lower 3 / 4: the
// skin straps hanging from the ceiling) and, in the top quarter of texture slot 0, the rope strands and the metal hooks /
// rings (parts 0 .. 3 ropes, 4 .. 10 hooks and rings: every UV v < 0.38, while every strap's v reaches 1). A part of the
// Bodies is metal / rope when its texture slot is 0 and every vertex's v is below TH_COLD_VMAX: drawn faintly warm.
#define TH_BODIES_VA    0x0FD0FD0u  // gWalterBodies (0x4A76B0: mov eax,[0FD0FD0h]; NULL when it is destroyed, 0x4A72F6)
#define TH_COLD_SLOT    0
#define TH_COLD_VMAX    0.40f
#define TH_COLD_MAX     32          // cold parts kept
#define TH_METAL_HEAT   0.30f       // the metal's heat (x the body's): "metal near a body"
#define TH_METAL_ALPHA  0.35f       // its opacity over the cold world
static int ThPartColdRule(int slot, float maxV, int nv)
{
    return slot == TH_COLD_SLOT && nv > 0 && _finite(maxV) && maxV < TH_COLD_VMAX;
}
// the model file's parts (file +0x20 / +0x24 opaque count / offset, +0x28 / +0x2C the see-through list; part +0 its size,
// +0x38 the offset of its u16 texture slot, +0x3C its material: +0x10 batches, each 0x5C bytes from material +0x5C:
// +4 vertices, +8 stride, +0x14 the vertex offset from (batch - 0x40) + 0x20; v at vertex +0x1C). size = the bytes
// readable from file (0 = no bound: the caller guards with __try). Returns the cold parts' offsets from file in out[].
static int ThColdScan(const unsigned char *file, unsigned long size, unsigned long *out, int max, int *parts)
{
    int n = 0, list, k, b;
    *parts = 0;
#define TH_IN(o, len) (!size || ((unsigned long)(o) + (unsigned long)(len) <= size))
    if (!TH_IN(0, 0x30) || *(const unsigned int *)file != 0xFFFF0003u) return 0;
    for (list = 0; list < 2; ++list) {
        const int cnt = *(const int *)(file + (list ? 0x28 : 0x20));
        unsigned long off = *(const unsigned int *)(file + (list ? 0x2C : 0x24));
        if (cnt <= 0 || cnt > 1024 || !off) continue;
        for (k = 0; k < cnt; ++k) {
            unsigned long psize, slotOff, mat;
            int slot, nb;
            float maxV = -1e9f;
            int nvAll = 0, bad = 0;
            if (!TH_IN(off, 0x44)) return n;
            psize = *(const unsigned int *)(file + off);
            slotOff = *(const unsigned int *)(file + off + 0x38);
            mat = off + *(const unsigned int *)(file + off + 0x3C);
            if (psize < 0x44 || psize > 0x400000 || !TH_IN(off + slotOff, 2) || !TH_IN(mat, 0x14)) return n;
            ++*parts;
            slot = *(const unsigned short *)(file + off + slotOff);
            nb = *(const int *)(file + mat + 0x10);
            if (nb <= 0 || nb > 16) bad = 1;
            for (b = 0; !bad && b < nb; ++b) {
                const unsigned long desc = mat + 0x5C + 0x5C * (unsigned long)b;
                unsigned long vtx;
                int nv, stride, v;
                if (!TH_IN(desc, 0x18)) { bad = 1; break; }
                nv = *(const int *)(file + desc + 4), stride = *(const int *)(file + desc + 8);
                vtx = desc - 0x40 + *(const unsigned int *)(file + desc + 0x14) + 0x20;
                if (nv <= 0 || nv > 4096 || stride != 64 || !TH_IN(vtx, (unsigned long)nv * 64u)) { bad = 1; break; }
                for (v = 0; v < nv; ++v) {
                    const float fv = *(const float *)(file + vtx + 64u * (unsigned long)v + 0x1C);
                    if (!_finite(fv)) { bad = 1; break; }
                    if (fv > maxV) maxV = fv;
                }
                nvAll += nv;
            }
            if (!bad && ThPartColdRule(slot, maxV, nvAll) && n < max) out[n++] = off;
            off += psize;
        }
    }
#undef TH_IN
    return n;
}
// Spirit Vision's soul fire of the Bodies (Issue 5): v3.28's anchor (bone 9 within 600 u of the model's node, else 252 u
// above the node) put it on the blood-pool contraption at the node, far from the hanging body. Its anchor is bone 10, the
// bone the spears are hung on (EnemyBodiesAddSpear), wherever the body hangs (within TH_BODIES_REACH of the node); then
// bone 9; then the mean of its bones. 1 = p set (which: 10, 9 or -1 the mean)
#define TH_BODIES_BONES 57
#define TH_BODIES_REACH 6000.0f
static int ThBodiesAnchor(const float *mats, int nbones, const float node[3], float p[3], int *which)
{
    static const int kTry[2] = { 10, 9 };
    float s[3] = { 0.0f, 0.0f, 0.0f };
    int i, k, n = 0;
    if (!mats || nbones <= 10) return 0;
    for (k = 0; k < 2; ++k) {
        const float *m = mats + 16 * kTry[k] + 12;
        if (_finite(m[0] + m[1] + m[2]) && fabsf(m[0] - node[0]) < TH_BODIES_REACH && fabsf(m[1] - node[1]) < TH_BODIES_REACH &&
            fabsf(m[2] - node[2]) < TH_BODIES_REACH) {
            p[0] = m[0], p[1] = m[1], p[2] = m[2], *which = kTry[k];
            return 1;
        }
    }
    for (i = 0; i < nbones && i < 256; ++i) {
        const float *m = mats + 16 * i + 12;
        if (!_finite(m[0] + m[1] + m[2]) || fabsf(m[0] - node[0]) > TH_BODIES_REACH || fabsf(m[2] - node[2]) > TH_BODIES_REACH) continue;
        s[0] += m[0], s[1] += m[1], s[2] += m[2], ++n;
    }
    if (!n) return 0;
    p[0] = s[0] / (float)n, p[1] = s[1] / (float)n, p[2] = s[2] / (float)n, *which = -1;
    return 1;
}

// ---------------------------------------------------------------- 5. v3.61 TS361: each print drawn as the body part (QA 8)
// USER_FEEDBACK_v360 QA 8: "Overhaul the heat trails to make them look more like the source target's hand/limb/foot."
// Each print is ONE textured quad (two triangles) cut from a small atlas made at run time from the shapes below (no art
// file, nothing of the game's): a bare foot shows heel, the outer arch, the ball and five toes; a shoe a sole and a heel
// (with a tread); a paw its pad, four toe pads and four claws; a hand the palm (thumb and little-finger pads), four
// two-jointed fingers and the thumb; the Tremer's belly a streaked smear; a wheel a treaded strip. Each part is hottest in
// its middle and cooler at its rim (the heat fades from the hot middle outwards), on Thermal Vision's own palette (the
// FXX_HEAT stops of screenfx.inc: black, deep purple, purple, red, orange, yellow, white).
// As a print ages its rim goes first and its middle last, while the middle cools from orange through red to purple: four
// fade levels side by side in the atlas (age 0, 1/4, 1/2, 3/4 of TP_LIFE_S), the two around a print's age cross-faded
// (additive: exact), the last one fading out. Left / right mirror (TpShapeToWorld's side), each print turned with its step
// (a bone print from heel / wrist to toe / fingers, a stride print along the walk, feet turned out a little), its size the
// gait's scale x the monster's own scale (its bones' matrices).
// Layout: TPA_LEVELS columns (the levels) x TPS_N rows (the shapes) of TPA_CELL texels; in a cell x runs along the print
// (a: heel -> toe) over the shape's rect a0..a1, y across it (b: inner -> outer) over b0..b1. Every cell is empty within
// TPA_PAD texels of its border (no bleeding between cells, also in the smaller mip levels).
enum { TPQ_ELL, TPQ_CAP };
// ELL: centre (a0, b0), half axes r0 (along its own axis) / r1 (across), turned a1 degrees (+ = its front toward +b)
// CAP: a tapered capsule from (a0, b0) radius r0 to (a1, b1) radius r1. k: its heat (1 = the hottest part of a print)
typedef struct { unsigned char kind; float a0, b0, a1, b1, r0, r1, k; } TpPrim;
#define TPF_TREAD  1  // shoe / wheel: cooler grooves across the sole (chevrons)
#define TPF_STREAK 2  // the smear: streaks along the crawl
#define TPA_PRIM_MAX 18
typedef struct {
    float a0, a1, b0, b1;  // the rect the cell covers (shape units)
    int flags;
    float tread, depth;    // TPF_TREAD: the groove period along a (u); TPF_TREAD / TPF_STREAK: how much cooler a groove is
    int n;
    TpPrim p[TPA_PRIM_MAX];
} TpArt;
#define TPA_CELL    64
#define TPA_LEVELS  4
#define TPA_W       (TPA_CELL * TPA_LEVELS)  // 256
#define TPA_H       (TPA_CELL * TPS_N)       // 512 (8 shapes)
#define TPA_MIPS    4                        // 256 x 512 .. 32 x 64 (a cell 8 texels in the last)
#define TPA_PAD     4
#define TPA_VMAX    0.76f  // a fresh print's hottest part on the palette (0.64 orange .. 0.80 yellow)
#define TPA_SHRINK  1.00f  // the heat that is gone at the end (x age): the rim first
#define TPA_COOL    0.50f  // the middle cools this much by the end (x age): orange -> red -> purple
#define TP_TOE_OUT  7.0f   // degrees a foot's stride print is turned out from the walk (people walk toes out a little)
#define TPE(ca, cb, ra, rb, deg, k) { TPQ_ELL, ca, cb, deg, 0.0f, ra, rb, k }
#define TPC(a0, b0, a1, b1, r0, r1, k) { TPQ_CAP, a0, b0, a1, b1, r0, r1, k }
// shape units = world units at scale 1 (~0.5 cm); b < 0 = the inner side (the big toe, the thumb)
static const TpArt kTpArt[TPS_N] = {
    // the old oval (a type the gait table does not know): one egg, hottest in its middle
    { -26.0f, 26.0f, -15.0f, 15.0f, 0, 0.0f, 0.0f, 1, { TPE(0.0f, 0.0f, 21.0f, 12.0f, 0.0f, 1.00f) } },
    // Henry's boots (Walter's and the Patient's shoes): a sole (the ball and toe, the shank narrowing on the inner side)
    // and a separate heel block, both treaded; ~62 x 22 u (31 x 11 cm)
    { -40.0f, 40.0f, -15.0f, 15.0f, TPF_TREAD, 4.2f, 0.22f, 5, {
        TPE(13.0f, 0.0f, 12.5f, 10.4f, 0.0f, 1.00f),          // the ball
        TPE(24.5f, -1.0f, 6.5f, 7.6f, 0.0f, 0.85f),           // the toe, rounded
        TPC(-3.0f, 2.6f, 5.0f, 1.2f, 5.2f, 8.6f, 0.72f),      // the shank (the inner side cut in)
        TPC(-25.5f, 0.4f, -20.0f, 0.4f, 7.6f, 7.6f, 0.95f),   // the heel block, rounded corners (the instep between) ...
        TPE(-22.5f, 0.4f, 4.0f, 4.0f, 0.0f, 1.00f) } },       // ... its pressure point
    // Eileen's heeled shoes: a narrow sole under the ball and the toes, pointed, and the heel's small tip far behind it
    { -30.0f, 30.0f, -11.0f, 11.0f, 0, 0.0f, 0.0f, 5, {
        TPE(8.0f, -0.4f, 8.6f, 6.6f, 0.0f, 1.00f),            // the ball
        TPE(17.5f, -1.6f, 6.4f, 4.4f, -6.0f, 0.85f),          // the toes, toward the inner side
        TPC(-1.5f, 1.6f, 3.0f, 0.6f, 3.0f, 5.4f, 0.55f),      // the shank's front (the arch lifts off)
        TPE(-20.5f, 0.4f, 3.2f, 3.0f, 0.0f, 1.00f),           // the heel's tip
        TPE(-20.5f, 0.4f, 1.6f, 1.5f, 0.0f, 1.00f) } },       // (its pressure point)
    // bare feet (Gum Head): the heel, the outer arch, the ball (turned toward the big toe) and five toes, each apart
    { -30.0f, 30.0f, -16.0f, 16.0f, 0, 0.0f, 0.0f, 8, {
        TPE(-17.0f, 0.6f, 7.6f, 7.0f, 0.0f, 0.95f),           // the heel
        TPC(-12.0f, 3.8f, 2.5f, 4.8f, 4.4f, 4.8f, 0.58f),     // the outer arch (the inner arch lifts off)
        TPE(6.0f, -0.4f, 7.4f, 10.2f, -8.0f, 1.00f),          // the ball
        TPE(19.9f, -7.0f, 4.2f, 3.1f, -4.0f, 0.90f),          // the big toe ...
        TPE(20.5f, -0.6f, 3.0f, 1.8f, 2.0f, 0.80f),
        TPE(19.1f, 4.3f, 2.7f, 1.65f, 10.0f, 0.75f),
        TPE(16.8f, 8.4f, 2.4f, 1.5f, 22.0f, 0.70f),
        TPE(13.8f, 11.4f, 2.1f, 1.35f, 34.0f, 0.65f) } },     // ... the little toe
    // a hand (the Twin Victim walks on its hands; drawn x 1.3): the palm with the thumb's and the little finger's pads,
    // four fingers of two joints each (the crease between them cool), the thumb on the inner side
    { -20.0f, 48.0f, -36.0f, 19.0f, 0, 0.0f, 0.0f, 13, {
        TPE(2.0f, 0.5f, 12.0f, 11.0f, 0.0f, 1.00f),           // the palm
        TPE(-6.5f, -7.0f, 8.0f, 6.0f, 25.0f, 0.95f),          // the thumb's pad (thenar)
        TPE(-5.0f, 7.5f, 8.5f, 4.6f, -8.0f, 0.85f),           // the little finger's pad
        TPC(16.6f, -9.6f, 23.0f, -10.4f, 2.6f, 2.4f, 0.85f),  // index: its near joint (off the palm) ...
        TPC(29.5f, -11.1f, 33.5f, -11.6f, 2.3f, 2.0f, 0.78f), // ... a 2 u crease, its tip
        TPC(17.0f, -2.8f, 25.0f, -3.0f, 2.7f, 2.5f, 0.88f),   // middle
        TPC(31.7f, -3.1f, 37.5f, -3.3f, 2.4f, 2.1f, 0.80f),
        TPC(16.6f, 4.0f, 23.5f, 4.5f, 2.6f, 2.4f, 0.85f),     // ring
        TPC(30.0f, 4.9f, 34.5f, 5.3f, 2.3f, 2.0f, 0.78f),
        TPC(14.2f, 10.3f, 19.5f, 11.2f, 2.4f, 2.2f, 0.80f),   // little
        TPC(25.8f, 12.0f, 29.0f, 12.6f, 2.1f, 1.8f, 0.72f),
        TPC(-2.5f, -14.0f, 5.5f, -20.8f, 3.2f, 2.8f, 0.85f),  // thumb: its near joint (on the thumb's pad) ...
        TPC(11.1f, -25.6f, 14.2f, -28.2f, 2.6f, 2.1f, 0.78f) } },  // ... its tip
    // a paw (the Sniffer Dog; x 0.85): the main pad (a rounded triangle), four toe pads in an arc, a claw ahead of each
    { -12.0f, 20.0f, -15.0f, 15.0f, 0, 0.0f, 0.0f, 10, {
        TPE(0.5f, 0.0f, 5.0f, 6.6f, 0.0f, 1.00f),             // the main pad ...
        TPE(-2.8f, 0.0f, 3.2f, 5.2f, 0.0f, 0.95f),            // ... its broad back
        TPE(9.2f, -3.2f, 2.5f, 2.0f, -6.0f, 0.85f),           // the toes
        TPE(9.2f, 3.2f, 2.5f, 2.0f, 6.0f, 0.85f),
        TPE(6.4f, -8.2f, 2.3f, 1.9f, -28.0f, 0.80f),
        TPE(6.4f, 8.2f, 2.3f, 1.9f, 28.0f, 0.80f),
        TPC(13.4f, -3.8f, 16.0f, -4.4f, 0.75f, 0.35f, 0.62f), // the claws, ahead of the toes
        TPC(13.4f, 3.8f, 16.0f, 4.4f, 0.75f, 0.35f, 0.62f),
        TPC(9.9f, -10.3f, 11.5f, -11.8f, 0.70f, 0.35f, 0.58f),
        TPC(9.9f, 10.3f, 11.5f, 11.8f, 0.70f, 0.35f, 0.58f) } },
    // the Tremer's belly: a smear its body's width, wider behind, streaked along the crawl
    { -36.0f, 36.0f, -12.0f, 12.0f, TPF_STREAK, 0.0f, 0.16f, 2, {
        TPC(-20.0f, 0.0f, 18.0f, 0.0f, 8.4f, 5.4f, 0.80f),
        TPE(-6.0f, 0.0f, 9.0f, 4.0f, 0.0f, 0.90f) } },
    // a wheel's track: a treaded strip one step long (shorter than the 30 u step: the strips never overlap)
    { -18.0f, 18.0f, -5.0f, 5.0f, TPF_TREAD, 3.6f, 0.18f, 1, { TPC(-12.4f, 0.0f, 12.4f, 0.0f, 2.2f, 2.2f, 0.85f) } },
};
#undef TPE
#undef TPC
static float TpaSat(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }
// one part at (a, b): its heat (0 outside), soft over `soft` units at its rim, its middle hottest
static float TpaPrimHeat(const TpPrim *q, float a, float b, float soft)
{
    float sd, R;
    if (q->kind == TPQ_ELL) {
        const float th = q->a1 * 0.017453293f, c = cosf(th), s = sinf(th), da = a - q->a0, db = b - q->b0;
        const float p = da * c + db * s, t = -da * s + db * c, ra = q->r0, rb = q->r1;
        const float r = sqrtf((p / ra) * (p / ra) + (t / rb) * (t / rb));
        const float g = sqrtf((p / (ra * ra)) * (p / (ra * ra)) + (t / (rb * rb)) * (t / (rb * rb)));
        R = ra < rb ? ra : rb;
        sd = r > 1e-4f && g > 1e-6f ? (r - 1.0f) * r / g : -R;  // the distance to the rim, to first order
    } else {
        const float ux = q->a1 - q->a0, uy = q->b1 - q->b0, l2 = ux * ux + uy * uy;
        float t = l2 > 1e-6f ? ((a - q->a0) * ux + (b - q->b0) * uy) / l2 : 0.0f, dx, dy;
        t = TpaSat(t);
        dx = a - (q->a0 + ux * t), dy = b - (q->b0 + uy * t);
        R = q->r0 + (q->r1 - q->r0) * t;
        sd = sqrtf(dx * dx + dy * dy) - R;
    }
    if (sd >= soft) return 0.0f;
    {
        const float x = TpaSat(0.5f - 0.5f * sd / soft), cov = x * x * (3.0f - 2.0f * x);  // smooth 0 .. 1 across the rim
        const float depth = R > 1e-4f ? TpaSat(-sd / R) : 0.0f;
        return q->k * cov * (0.35f + 0.65f * powf(depth, 0.6f));  // the rim 0.35, the middle 1 (x k)
    }
}
// the print's heat at (a, b): the hottest part there (parts side by side, never summed), x the tread / streaks
static float TpaField(int shape, float a, float b)
{
    const TpArt *d = &kTpArt[shape >= 0 && shape < TPS_N ? shape : TPS_OVAL];
    const float du = (d->a1 - d->a0) / (float)TPA_CELL, dv = (d->b1 - d->b0) / (float)TPA_CELL;
    const float soft = 0.8f * (du > dv ? du : dv) > 0.6f ? 0.8f * (du > dv ? du : dv) : 0.6f;
    float h = 0.0f, v;
    int i;
    for (i = 0; i < d->n; ++i)
        if ((v = TpaPrimHeat(&d->p[i], a, b, soft)) > h) h = v;
    if (h <= 0.0f) return 0.0f;
    if ((d->flags & TPF_TREAD) && d->tread > 0.5f) {  // chevron grooves (2 u wide) across the sole
        const float x = (a + 0.35f * fabsf(b)) / d->tread, g = TpaSat(1.0f - fabsf(x - floorf(x + 0.5f)) * d->tread / 1.0f);
        h *= 1.0f - d->depth * g;
    }
    if (d->flags & TPF_STREAK) h *= 1.0f - d->depth * (0.5f + 0.5f * cosf(b * 1.4f + 0.9f * sinf(a * 0.17f)));
    return h;
}
// the visible heat (0 .. 1 on the palette) of field h at age u (0 fresh .. 1 gone): the rim first, the middle cools
static float TpaFade(float h, float u)
{
    const float t = TPA_SHRINK * TpaSat(u), g = t < 0.999f ? TpaSat((h - t) / (1.0f - t)) : 0.0f;
    return TPA_VMAX * (1.0f - TPA_COOL * TpaSat(u)) * g;
}
static float TpaLevelU(int level) { return (float)level / (float)TPA_LEVELS; }  // 0, 1/4, 1/2, 3/4
// Thermal Vision's palette (screenfx.inc FxTexel FXX_HEAT's stops): value -> colour
static void TpaPalette(float v, float rgb[3])
{
    static const float kStop[7][4] = { { 0.00f, 0.00f, 0.00f, 0.00f }, { 0.12f, 0.04f, 0.00f, 0.32f },
                                       { 0.30f, 0.38f, 0.02f, 0.62f }, { 0.48f, 0.82f, 0.08f, 0.30f },
                                       { 0.64f, 1.00f, 0.42f, 0.02f }, { 0.80f, 1.00f, 0.85f, 0.15f },
                                       { 1.00f, 1.00f, 1.00f, 1.00f } };
    int s, k;
    v = TpaSat(v);
    for (s = 0; s < 5 && v > kStop[s + 1][0]; ++s) {}
    for (k = 0; k < 3; ++k) {
        const float x = TpaSat((v - kStop[s][0]) / (kStop[s + 1][0] - kStop[s][0]));
        rgb[k] = kStop[s][k + 1] + (kStop[s + 1][k + 1] - kStop[s][k + 1]) * x;
    }
}
// a texel A8R8G8B8: RGB = the palette's colour of V (added over the cold world: black adds nothing), A = V / TPA_VMAX
// (the grey heat: the v3.21 fallback look draws it before its own palette, ALPHAREPLICATE)
static unsigned int TpaTexelOf(float v)
{
    float c[3];
    unsigned int r, g, b, a;
    TpaPalette(v, c);
    r = (unsigned int)(TpaSat(c[0]) * 255.0f + 0.5f), g = (unsigned int)(TpaSat(c[1]) * 255.0f + 0.5f);
    b = (unsigned int)(TpaSat(c[2]) * 255.0f + 0.5f), a = (unsigned int)(TpaSat(v / TPA_VMAX) * 255.0f + 0.5f);
    return a << 24 | r << 16 | g << 8 | b;
}
// the cell's texel (cx, cy) -> the shape's (a, b) at its centre
static void TpaCellAB(int shape, float cx, float cy, float *a, float *b)
{
    const TpArt *d = &kTpArt[shape];
    *a = d->a0 + (cx + 0.5f) / (float)TPA_CELL * (d->a1 - d->a0);
    *b = d->b0 + (cy + 0.5f) / (float)TPA_CELL * (d->b1 - d->b0);
}
// the base level (TPA_W x TPA_H texels, rows top down), every shape and level; `field` scratch of TPA_CELL^2 floats
static void TpaBuild(unsigned int *out, float *field)
{
    int s, l, x, y;
    for (s = 0; s < TPS_N; ++s) {
        for (y = 0; y < TPA_CELL; ++y)
            for (x = 0; x < TPA_CELL; ++x) {
                float a, b;
                TpaCellAB(s, (float)x, (float)y, &a, &b);
                field[y * TPA_CELL + x] = (x < TPA_PAD || y < TPA_PAD || x >= TPA_CELL - TPA_PAD || y >= TPA_CELL - TPA_PAD) ? 0.0f
                                                                                                                         : TpaField(s, a, b);
            }
        for (l = 0; l < TPA_LEVELS; ++l)
            for (y = 0; y < TPA_CELL; ++y)
                for (x = 0; x < TPA_CELL; ++x)
                    out[(s * TPA_CELL + y) * TPA_W + l * TPA_CELL + x] = TpaTexelOf(TpaFade(field[y * TPA_CELL + x], TpaLevelU(l)));
    }
}
// the next mip level: each 2 x 2 block averaged per channel (the colours are added: the mean keeps the print's heat)
static void TpaHalve(const unsigned int *src, int w, int h, unsigned int *dst)
{
    int x, y, k;
    for (y = 0; y < h / 2; ++y)
        for (x = 0; x < w / 2; ++x) {
            const unsigned int q[4] = { src[2 * y * w + 2 * x], src[2 * y * w + 2 * x + 1], src[(2 * y + 1) * w + 2 * x],
                                        src[(2 * y + 1) * w + 2 * x + 1] };
            unsigned int o = 0;
            for (k = 0; k < 32; k += 8) {
                const unsigned int sum = (q[0] >> k & 255u) + (q[1] >> k & 255u) + (q[2] >> k & 255u) + (q[3] >> k & 255u);
                o |= ((sum + 2u) / 4u) << k;
            }
            dst[y * (w / 2) + x] = o;
        }
}
// a print's age (u = age / life) -> the two levels drawn and their weights (w1 0: one level; l1 -1: the last fades out)
static void TpaLevelMix(float u, int *l0, float *w0, int *l1, float *w1)
{
    float x;
    int k;
    u = TpaSat(u);
    x = u * (float)TPA_LEVELS;
    k = (int)x;
    if (k >= TPA_LEVELS) k = TPA_LEVELS - 1;
    x -= (float)k;
    if (x > 1.0f) x = 1.0f;
    *l0 = k, *w0 = 1.0f - x;
    *l1 = k + 1 < TPA_LEVELS ? k + 1 : -1, *w1 = k + 1 < TPA_LEVELS ? x : 0.0f;
}
// the quad of a print in its own frame: corner c (0..3: a0b0, a1b0, a1b1, a0b1) -> (a, b) and the atlas (u, v) of level l
static void TpaCorner(int shape, int level, int c, float *a, float *b, float *u, float *v)
{
    const TpArt *d = &kTpArt[shape >= 0 && shape < TPS_N ? shape : TPS_OVAL];
    const int hiA = c == 1 || c == 2, hiB = c >= 2;
    const int s = shape >= 0 && shape < TPS_N ? shape : TPS_OVAL;
    *a = hiA ? d->a1 : d->a0;
    *b = hiB ? d->b1 : d->b0;
    *u = ((float)level + (hiA ? 1.0f : 0.0f)) / (float)TPA_LEVELS;
    *v = ((float)s + (hiB ? 1.0f : 0.0f)) / (float)TPS_N;
}
// a foot's stride print turned out from the walk by TP_TOE_OUT toward its side (paws, hands, smears and wheels: none)
static float TpToeOutDeg(int shape)
{
    return shape == TPS_BOOT || shape == TPS_HEEL || shape == TPS_BARE ? TP_TOE_OUT : 0.0f;
}
static void TpToeOut(float fx, float fz, int side, float deg, float *ox, float *oz)
{
    const float th = deg * 0.017453293f, c = cosf(th), s = sinf(th);
    const float px = -fz * (float)side, pz = fx * (float)side;  // the print's out direction (TpShapeToWorld)
    *ox = fx * c + px * s;
    *oz = fz * c + pz * s;
}
// the monster's own scale from a bone's world matrix (row vectors: the first three rows' mean length); 1 when it is not
// a sane scale (TP_SCALE_MIN .. TP_SCALE_MAX): the gait table's size then
#define TP_SCALE_MIN 0.5f
#define TP_SCALE_MAX 2.0f
static float TpBoneScale(const float *m)
{
    float s = 0.0f;
    int r;
    for (r = 0; r < 3; ++r) s += sqrtf(m[4 * r] * m[4 * r] + m[4 * r + 1] * m[4 * r + 1] + m[4 * r + 2] * m[4 * r + 2]);
    s /= 3.0f;
    return _finite(s) && s >= TP_SCALE_MIN && s <= TP_SCALE_MAX ? s : 1.0f;
}

// ---------------------------------------------------------------- 6. v3.61 TS361: the pause's last frame (QA 9)
// "When unpausing for a 10th of a second I notice the player's heat vanishes but it returns instantaneously." The frozen
// picture [0x12E3E2C] (gRenderCaptureState, SH4Decomp include/system.h): 2 = SHOW (drawn at every frame's start,
// RenderFrameBegin 0x55AE20), 3 = END (dropped at the frame's end). Closing the pause calls RenderCaptureSet(0) in the
// pause's own task, in the middle of a frame whose start drew the copy: at the scene pass that frame reads 3, not 2, so
// FxSceneGate took it for a live frame and drew the filter a second time over the copy, which already had the filter, the
// heat bodies and the prints baked in: Thermal's cold palette over the orange heat turned the bodies pale (the heat gone
// for that frame; the user's 1714 log has the frame 15 times: "phase 2, overlay 8, ..., picture 3: scene filter on").
// Phase 2 draws no models (its step list 0x62BCF0 has no ActorDrawModels), so no heat could be drawn there anyway.
// The rule: the copy was drawn in this frame when the picture is SHOW, or END and the copy's draw hook (FxBackdropFrame,
// 0x55AE31 / 0x55AE44) ran in this very frame.
#define TH_PIC_SHOW 2
#define TH_PIC_END  3
static int ThCopyDrawnNow(int picture, long backFrame, long frame)
{
    return picture == TH_PIC_SHOW || (picture == TH_PIC_END && backFrame == frame);
}

// ---------------------------------------------------------------- 7. v3.61 TS361: prints under the real foot / hand
// LOGCHECK_v360 (w3 row): every type's prints went to the stride rule ("it walked with no limb coming down": types 07, 08,
// 0A, 10 in the 1714 log), so every print lay on a line beside the walker, never where a foot or hand was. Now a stride
// print lies under the limb that is down at that moment: of the gait's contact bones (the player: the ankle bones 4 / 7,
// Henry's and Playable Eileen's alike, echo.inc's feet) the one lowest above the floor, not the one printed last when
// another is about as low (TP_PICK_TOL), placed and turned as a bone print (TpLimbPlace). No usable bone: the v3.60 line.
// The limb rule's own facts are kept per walker (TpLimbDiag) and logged with the fallback line, so the reason shows.
#define TP_PICK_TOL     6.0f   // u: a limb this near the lowest one counts as down too (the walk alternates)
#define TP_PLAYER_ANK_L 4      // the player's ankle bones (echo.inc: "feet bones 7 / 4")
#define TP_PLAYER_ANK_R 7
// the limb to print at a stride step: the lowest tip (clear = its height above the walker's root, y down), but not the one
// printed last when another usable one is within TP_PICK_TOL of the lowest; -1 none usable
static int TpPickLimb(const float *clear, const int *ok, int n, int last)
{
    int j, lo = -1, alt = -1;
    for (j = 0; j < n; ++j)
        if (ok[j] && _finite(clear[j]) && (lo < 0 || clear[j] < clear[lo])) lo = j;
    if (lo < 0 || lo != last) return lo;
    for (j = 0; j < n; ++j)
        if (j != lo && ok[j] && _finite(clear[j]) && clear[j] <= clear[lo] + TP_PICK_TOL && (alt < 0 || clear[j] < clear[alt])) alt = j;
    return alt >= 0 ? alt : lo;
}
// where the ankle lies on a foot's shape (a, shape units): the print's middle is this far ahead of the ankle bone
static float TpAnkleA(int shape)
{
    switch (shape) {
    case TPS_BOOT: return -16.0f;  // above the heel block's front
    case TPS_HEEL: return -14.0f;  // above the heel cup, ahead of the heel's tip
    case TPS_BARE: return -13.0f;
    default: return -10.0f;
    }
}
// the limb rule's facts for one walker (the fallback line says why no limb came down)
typedef struct { int frames, away, lifts; float lo, hi; } TpLimbDiag;  // (away: not `far`, a Windows macro)
static void TpDiagAdd(TpLimbDiag *d, float clear, int away)
{
    if (away) {
        ++d->away;
        return;
    }
    if (!_finite(clear)) return;
    if (!d->frames++) d->lo = d->hi = clear;
    if (clear < d->lo) d->lo = clear;
    if (clear > d->hi) d->hi = clear;
}

// ---------------------------------------------------------------- 8. v3.62 TS362: see-through models, the play clock
// Issue 3 ("Thermal prints has a similar issue to what Item Shine had were we cannot see them through transparent object
// layers"; the fence, user_thermal_prints_fence_2026-11-28.webp): a print whose ray from the eye is blocked by collision
// (TpBlocked, the game's segment test 0x561CD0: front faces of the room's BSP and the stage's polygon tables) was never
// drawn. Collision is not sight: a fence's, a railing's or glass's hull blocks the ray while the camera sees through it
// (v3.60 FQ360 found the same for Item Shine). Item Shine marks the stencil at 0x4EFBCA because the light grid overwrites
// the depth before its draw; under Thermal Vision the grid keeps the depth (section 1), and the user's log shows the prints
// depth-tested in every heat frame (stage 5 room 6: "footprints depth-tested in 9674" of 9674). So in such a frame the
// scene's own depth decides, pixel by pixel (GREATEREQUAL, the exact depth pulled TP_PULL nearer): a drawn wall, door,
// fence wire or body in front hides the print; a hull, glass (the translucent list draws without a depth write: 0x422660)
// or a fence's gaps (models' alpha test GREATER 0: a texel of alpha 0 writes no depth) do not. A frame without the
// scene's depth (no grid hook, [ScreenEffects] ThermalTrueDepth=0, no projection; the v3.21 fallback look) keeps the
// collision rule. see: [ScreenEffects] ThermalPrintSeeThrough (hidden, 1; 0 = v3.61).
static int TpPrintShown(int blocked, int depthUsed, int see)
{
    return !blocked || (depthUsed && see);
}
// Issue 4 ("Thermal prints do not pause when we are in the pause menu"): the prints aged on the real clock (SvSecs), so a
// pause or a menu faded them. Now they age on their own clock, which runs only in play (Item Shine's g_spClock is the
// model): in the running game (engine mode 6, sub-mode 2), not at the end of a session, in phase 0 (play) or 1 (a
// real-time cut-scene: the world moves on); it stands in phase 2 (the pause, the map, items, memos, Options, saves, the
// examine text: the world is frozen) and outside the game (the title, loading). A frame adds its real time, at most
// TP_CLOCK_MAXDT (a hitch or a load is not a jump); a backwards or broken step adds nothing. The clock starts at
// TP_CLOCK_START (a print's t0 of 0 means an empty slot).
#define TP_CLOCK_START 1.0
#define TP_CLOCK_MAXDT 0.1
static int TpClockRuns(int gameplay, int endScreen, int phase)
{
    return gameplay && !endScreen && (phase == 0 || phase == 1);
}
static double TpClockStep(double clock, double dt, int run)
{
    if (!run || !(dt > 0.0)) return clock;  // (NaN fails the test too)
    return clock + (dt < TP_CLOCK_MAXDT ? dt : TP_CLOCK_MAXDT);
}
// With the clock standing outside play, a print could outlive what it belongs to: the ring is forgotten when the session
// leaves the running game (the title, a death's end screens: TPF_LEFT / TPF_END), when a save image is being applied
// (gGame.startMode [0xFD5A74] != 0: a Load Game, a Quick Load, a Continue; SH4Decomp include/game.h +0x14, cleared in the
// world start 0x4FA4B0's step 0, src/game/world_4fa3c0.c: TPF_LOAD) and when the stage changes (Room 302 <-> a world: TPF_STAGE; rooms of one stage keep their prints, as before).
// prevStage < 0: none seen yet (nothing to compare). Returns TPF_* (0 = keep).
enum { TPF_KEEP, TPF_LEFT, TPF_END, TPF_LOAD, TPF_STAGE, TPF_N };
static const char *const kTpfName[TPF_N] = { "kept", "the session left play", "the end of a session", "a save is being loaded",
                                             "another stage" };
static int TpForgetWhy(int gameplay, int endScreen, int startMode, int stage, int prevStage)
{
    if (!gameplay) return TPF_LEFT;
    if (endScreen) return TPF_END;
    if (startMode != 0) return TPF_LOAD;
    if (prevStage >= 0 && stage != prevStage) return TPF_STAGE;
    return TPF_KEEP;
}
#endif
