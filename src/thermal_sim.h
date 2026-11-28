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
#endif
