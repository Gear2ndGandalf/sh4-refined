// ================================================================ v3.60 HB360: the enemy bars' v3.60 look (pure: no game, no D3D)
// Plan: staging/v360_feedback/w4_bars/PLAN.md. The user (QA of v3.59, item 6): "make the health bars taller and creepier like
// Silent Hill 4's aesthetic. Building off that new look, overhaul the 4 filter themes on these bars to make them even more
// unique from the non-filtered while keeping the same base shape. Ex. the current Spirit Vision health bars looks
// rudimentary." Item 7: "make the bars sit a bit higher."
//
// One bar (health, the ghosts' stagger line and rise preview, the damage chip, the lock marks, the revive bar / the Sword's
// seal under it) is drawn here as untextured, alpha-blended screen triangles into a vertex sink: hudbars.inc points the
// sink at its own batch (g_hbV, one DrawPrimitiveUP for every bar and the curse rings: no extra pass, no texture, no new
// device state); test\hbdraw_dump.c points it at a file, and tools\hudbars_mockup.py --v360 rasterises that file, so the
// mockup sheet is this code's own output. test\hbdraw_sim_test.c (build_hbd_test.cmd) checks bounds, budgets, readability.
//
// The shape (all looks): the v3.59 bar's width (7.5 % of the height, bosses x 1.6) and place, 1.6 x taller (10.5 % ->
// 0.0105 of the height: 7.6 px at 720 lines, 11.3 at 1080, 15.1 at 1440; bosses x 1.25), the revive bar 1.5 x taller.
// The looks (HBT_* of hbtheme_sim.h; the filter's look is drawn whole at every Filter Strength: Low and Medium act as High
// under the special filters, as v3.60 FQ360's rule; Ultra strengthens the Night Visions' overlays x 1.35):
//   base (no special filter): flesh in a rusted casing. A riveted rust-iron frame with corrosion blotches, an empty part of
//        stained, dried-blood plaster with grime runs, a raw-flesh fill with a dark vein that throbs on a heartbeat (it
//        quickens as health drains: 0.85 / 1.25 / 1.75 beats a second above 50 % / 25 % / below), a torn wound edge where
//        the fill ends, blood drops hanging from its underside, and the quarters stitched with surgical sutures (bosses:
//        tenths). Victims' ghosts: cold ectoplasm with a drifting mist streak, no pulse, no blood.
//   Thermal Vision: a heat-camera instrument. A cold steel casing, the empty part the cold world's navy with sensor rows, the
//        fill isotherm bands of the heat scale (a hurt monster cools: its white-hot end goes first), a temperature scale of
//        ticks over the bar and a white-hot cursor on the reading, the lock as steel reticle brackets. Victims: no bar.
//   Spirit Vision: a bar of the spirit world. No casing: an ink haze in a wavering edge-world outline, the fill a pale soul
//        flame (monsters gold, victims spirit blue, bosses Walter's red fire) with flickering tongues, wisps of smoke that
//        rise and fade, and ghost glyphs at the quarters that glow on a slow breath (etched dark where the flame covers).
//   Night Vision / Night Mono: an amplifier display. A black bezel with phosphor corner brackets, the fill as lit segments
//        (the one at the reading brighter), the amplifier's scan lines on the screen rows, its grain, a slow refresh roll,
//        Night Vision's phosphor bloom round the fill; Night Mono the same in white phosphor greys, no bloom.
//   v3.81 V2 (the user, 2026-12-19: Infrared Vision and Memo Sketch "both strongly change the world view like Thermal and
//   Spirit Vision"; Red Remains and Rust wear Night Mono's look, hudbars.inc HbThemeLookNow):
//   Infrared Vision: an infrared film viewer. A violet-black glass bezel ringed by a thin bright edge line, the fill white
//        phosphor (victims a cool white, bosses a warm white) with a halation glow round it, a glowing bright edge at the
//        reading that shimmers, thin dense scan lines, a faint refresh roll and film grain; white tick marks at the quarters.
//   Memo Sketch: a pencil drawing on the memo paper. A paper strip in a hand-drawn ink outline that boils (re-drawn four
//        times a second, as hand animation), the fill a sepia ink wash (victims graphite blue-grey, bosses red ink) with
//        diagonal hatching, cross-hatched below a quarter of the health, a scribbled ink stroke at the reading, red pencil
//        ticks at the quarters. The only look whose fill is darker than its empty part (ink on paper).
#ifndef HBDRAW_SIM_H
#define HBDRAW_SIM_H
#include <math.h>
#include <float.h>
#include "hbtheme_sim.h"  // HBT_* looks, HbtHeat, HbtLerp, HbtScale, HbtLuma, HbtClamp, HBT_HEAT_BOTTOM

// ---------------------------------------------------------------- the sink and the primitives (pixels of the back buffer)
typedef struct { float x, y, z, rhw; unsigned c; float u, v; } HbdVtx;  // = items_draw.inc SpVtx (XYZRHW | DIFFUSE | TEX1)
typedef struct { HbdVtx *v; int n, max; } HbdSink;                       // n, max: vertices (3 a triangle)

static int HbdFin(float v) { return v == v && v < FLT_MAX && v > -FLT_MAX; }
static float HbdSat(float v) { return v > 0.0f ? (v < 1.0f ? v : 1.0f) : 0.0f; }  // (NaN -> 0)
static unsigned HbdArgb(unsigned rgb, float a) { return (unsigned)(HbdSat(a) * 255.0f + 0.5f) << 24 | (rgb & 0xFFFFFFu); }
// one triangle, a colour (0xAARRGGBB) per vertex; D3D's pixel centres (as hudbars.inc HbTri: - 0.5)
static void HbdTri(HbdSink *s, float x0, float y0, unsigned c0, float x1, float y1, unsigned c1, float x2, float y2, unsigned c2)
{
    HbdVtx *v;
    if (!s || !s->v || s->n + 3 > s->max) return;
    if (!HbdFin(x0) || !HbdFin(y0) || !HbdFin(x1) || !HbdFin(y1) || !HbdFin(x2) || !HbdFin(y2)) return;
    if (!((c0 | c1 | c2) >> 24)) return;  // all three see-through: nothing to draw
    v = &s->v[s->n];
    s->n += 3;
    v[0].x = x0 - 0.5f, v[0].y = y0 - 0.5f, v[0].c = c0;
    v[1].x = x1 - 0.5f, v[1].y = y1 - 0.5f, v[1].c = c1;
    v[2].x = x2 - 0.5f, v[2].y = y2 - 0.5f, v[2].c = c2;
    v[0].z = v[1].z = v[2].z = 0.0f;
    v[0].rhw = v[1].rhw = v[2].rhw = 1.0f;
    v[0].u = v[0].v = v[1].u = v[1].v = v[2].u = v[2].v = 0.0f;
}
// corners top-left, top-right, bottom-left, bottom-right
static void HbdQuad(HbdSink *s, const float *x, const float *y, const unsigned *c)
{
    if (!s || s->n + 6 > s->max) return;
    HbdTri(s, x[0], y[0], c[0], x[1], y[1], c[1], x[2], y[2], c[2]);
    HbdTri(s, x[1], y[1], c[1], x[3], y[3], c[3], x[2], y[2], c[2]);
}
static void HbdRect(HbdSink *s, float x0, float y0, float x1, float y1, unsigned ct, unsigned cb)  // vertical gradient
{
    const float x[4] = { x0, x1, x0, x1 }, y[4] = { y0, y0, y1, y1 };
    const unsigned c[4] = { ct, ct, cb, cb };
    if (!(x1 > x0) || !(y1 > y0)) return;
    HbdQuad(s, x, y, c);
}
static void HbdRectH(HbdSink *s, float x0, float y0, float x1, float y1, unsigned cl, unsigned cr)  // horizontal gradient
{
    const float x[4] = { x0, x1, x0, x1 }, y[4] = { y0, y0, y1, y1 };
    const unsigned c[4] = { cl, cr, cl, cr };
    if (!(x1 > x0) || !(y1 > y0)) return;
    HbdQuad(s, x, y, c);
}
// a stroke from a to b, w wide (a quad), colour ca at a, cb at b
static void HbdLine(HbdSink *s, float ax, float ay, float bx, float by, float w, unsigned ca, unsigned cb)
{
    const float dx = bx - ax, dy = by - ay, l = sqrtf(dx * dx + dy * dy);
    float nx, ny;
    if (!(l > 1e-4f)) return;
    nx = -dy / l * 0.5f * w, ny = dx / l * 0.5f * w;
    {
        const float x[4] = { ax + nx, ax - nx, bx + nx, bx - nx }, y[4] = { ay + ny, ay - ny, by + ny, by - ny };
        const unsigned c[4] = { ca, ca, cb, cb };
        HbdQuad(s, x, y, c);
    }
}
static void HbdDiamond(HbdSink *s, float cx, float cy, float r, unsigned c)
{
    const float x[4] = { cx, cx + r, cx - r, cx }, y[4] = { cy - r, cy, cy, cy + r };
    const unsigned cc[4] = { c, c, c, c };
    HbdQuad(s, x, y, cc);
}

// ---------------------------------------------------------------- noise (screenfx.inc FxHash / FxRnd / FxValueNoise, 1-D)
static unsigned HbdHash(unsigned a)
{
    a ^= a >> 16;
    a *= 0x7FEB352Du;
    a ^= a >> 15;
    a *= 0x846CA68Bu;
    a ^= a >> 16;
    return a;
}
static float HbdRnd(unsigned a) { return (float)(HbdHash(a) & 0xFFFFFFu) / 16777216.0f; }  // 0..1
static float HbdNoise(float x, unsigned seed)  // smooth 0..1 noise on a unit grid
{
    const float fl = floorf(x), f = x - fl, sm = f * f * (3.0f - 2.0f * f);
    const int ix = (int)fl;
    const float a = HbdRnd(seed ^ (unsigned)ix * 73856093u), b = HbdRnd(seed ^ (unsigned)(ix + 1) * 73856093u);
    return a + (b - a) * sm;
}
static float HbdFrac(float v) { return v - floorf(v); }

// ---------------------------------------------------------------- the looks' palettes (0xRRGGBB)
typedef struct {
    unsigned rim;            // the outer line (Spirit Vision: the edge world's wavering line)
    unsigned case0, case1;   // the casing band top / bottom (rust; steel; the bezel; Spirit Vision: the glyphs' ink)
    unsigned caseHi;         // its lit edge, rust blotches (base), the scale's lit edge (Thermal), the brackets (Night)
    unsigned back0, back1;   // the empty part top / bottom
    unsigned fill[3][2];     // the fill top / bottom: 0 monster, 1 ghost (victim), 2 boss
    unsigned vein[3];        // base: the vein / mist streak; Thermal: the sensor rows; Spirit: the smoke; Night: the roll band
    unsigned chipHot, trail; // the part just lost: when it lands / while it waits and drains
    unsigned sheen, guard, lock;
    unsigned mark;           // base: suture knots; Thermal: scale ticks; Spirit: glyph glow; Night: the reading segment's light
    unsigned rev[2], revBack, steel[2];
} HbdPal;

static const HbdPal kHbdPal[HBT_N] = {
    // base: rust iron, dried-blood plaster, raw flesh (monsters), ectoplasm (victims' ghosts), dark crimson (bosses)
    { 0x050302u, 0x5E3A22u, 0x24140Cu, 0x9A5C2Eu, 0x1A100Eu, 0x0A0606u,
      { { 0xDA4636u, 0x6A140Eu }, { 0xA6C8C2u, 0x30525Au }, { 0xD84E26u, 0x6A120Au } },
      { 0x3A0606u, 0xE6FFFAu, 0x1E0202u }, 0xFFF0E0u, 0xC8B494u, 0xFFD8C8u, 0xDDF4F0u, 0xE6D6BCu, 0x9C8A6Cu,
      { 0xD2C4FFu, 0x6A54B0u }, 0x120C1Au, { 0xB4BCC8u, 0x4C5460u } },
    // Thermal Vision: cold steel, the cold world's navy; the fill is HbtHeat's scale (these fills: its fallback only)
    { 0x000000u, 0x4A5868u, 0x1C2430u, 0x9AAEC4u, 0x0E0C3Au, 0x05041Eu,
      { { 0xFF9A28u, 0xB02008u }, { 0xFF9A28u, 0xB02008u }, { 0xFFB040u, 0xC01808u } },
      { 0x2A2870u, 0x2A2870u, 0x2A2870u }, 0xFFFFFFu, 0x5CC8FFu, 0xFFFFFFu, 0xBFEFFFu, 0xD8E8FFu, 0xB8CCE0u,
      { 0xA8ECFFu, 0x2858C8u }, 0x05041Eu, { 0xC4D2E2u, 0x4A5A78u } },
    // Spirit Vision: the edge world's line (GV_LINE, lighter), ink-blue haze, soul fire; case0 / case1: the glyphs' ink
    { 0x6A90ACu, 0x0A1020u, 0x0A1020u, 0x9CC0E8u, 0x0C1622u, 0x04080Eu,
      { { 0xFFE8C0u, 0xC0782Eu }, { 0xEEF6FFu, 0x5C88D0u }, { 0xFFCCA0u, 0xB8301Cu } },
      { 0xFFF2DCu, 0xD8E8FFu, 0xFFD8C0u }, 0xFFFFFFu, 0x86AEE0u, 0xFFFFFFu, 0xF2FAFFu, 0xD4E6FFu, 0xBFD8FFu,
      { 0xCCD8FFu, 0x4C5CC4u }, 0x080C1Cu, { 0xE4EEFFu, 0x6C7E9Cu } },
    // Night Vision: phosphor green (NV_TINT 0.30 / 1.00 / 0.40)
    { 0x000000u, 0x020A04u, 0x000000u, 0x7CFF7Cu, 0x07200Cu, 0x020C04u,
      { { 0xA8FF84u, 0x2A8A2Eu }, { 0xDCFFE6u, 0x5AA27Au }, { 0x90F070u, 0x1C701Cu } },
      { 0xE0FFE0u, 0xE0FFE0u, 0xE0FFE0u }, 0xF0FFE8u, 0x7CC070u, 0xFFFFFFu, 0xE6FFE6u, 0xD8FFC8u, 0xF4FFF0u,
      { 0xBCFFE0u, 0x2E8A62u }, 0x041008u, { 0xCCDCCCu, 0x566656u } },
    // Night Mono: white phosphor greys
    { 0x000000u, 0x0A0A0Au, 0x000000u, 0xD0D0D0u, 0x181818u, 0x080808u,
      { { 0xE6E6E6u, 0x6A6A6Au }, { 0xFFFFFFu, 0x9C9C9Cu }, { 0xD4D4D4u, 0x545454u } },
      { 0xFFFFFFu, 0xFFFFFFu, 0xFFFFFFu }, 0xFFFFFFu, 0xA0A0A0u, 0xFFFFFFu, 0xF0F0F0u, 0xE4E4E4u, 0xFFFFFFu,
      { 0xDCDCDCu, 0x5E5E5Eu }, 0x0C0C0Cu, { 0xBEBEBEu, 0x4E4E4Eu } },
    // v3.81 V2: Infrared Vision: violet-black glass, white phosphor; vein = the halation's colour per kind; caseHi = the
    // bright edge line
    { 0x000000u, 0x0C0A12u, 0x000000u, 0xFFFFFFu, 0x140E20u, 0x06040Au,
      { { 0xFFFFFFu, 0xD4D0DCu }, { 0xEEF6FFu, 0xB4C4D8u }, { 0xFFF2E4u, 0xD8C8B8u } },
      { 0xFFE4ECu, 0xE8F0FFu, 0xFFE0D0u }, 0xFFFFFFu, 0x9C96B0u, 0xFFFFFFu, 0xF4F0FFu, 0xFFFFFFu, 0xFFFFFFu,
      { 0xE4DCFFu, 0x6A6290u }, 0x0A0812u, { 0xE0E0E8u, 0x5A5A66u } },
    // v3.81 V2: Memo Sketch: rim = the ink line, back = the paper, fill = the ink wash (monsters sepia, victims graphite,
    // bosses red ink), vein = the hatching's ink per kind, mark = red pencil; the chip a pencil smudge (dark when it lands)
    { 0x2A1A0Eu, 0xF0E6D0u, 0xE6DCC4u, 0x5A3E28u, 0xF8F2E4u, 0xEEE6D2u,
      { { 0x6A4428u, 0x3A2414u }, { 0x4A5A6Au, 0x26323Eu }, { 0x7A2A1Cu, 0x401208u } },
      { 0x1E120Au, 0x141C24u, 0x2A0A04u }, 0x4A3A2Cu, 0xB4A894u, 0xF8F0E0u, 0x3A2A1Eu, 0x2A1A0Eu, 0xA83224u,
      { 0x6A5A8Au, 0x3A2E58u }, 0xF0E8D4u, { 0x8A8478u, 0x4A463Eu } },
};

// the look drawn now: HBT_* and the overlays' strength (1; the Night Visions at Ultra 1.35). Low and Medium act as High under a
// special filter (v3.60: the special filters never run below High, FQ360), so the look is never a half-mix of two looks.
typedef struct { int look; float over; } HbdLook;
static void HbdLookSet(int look, float fsK, HbdLook *l)
{
    if (look <= HBT_STOCK || look >= HBT_N) look = HBT_STOCK;
    l->look = look;
    l->over = (look == HBT_NV || look == HBT_MONO || look == HBT_IR) && fsK > 1.0f ? (fsK < 1.35f ? fsK : 1.35f) : 1.0f;
}

// ---------------------------------------------------------------- one bar's input (hudbars.inc HbDraw) and its geometry
typedef struct {
    float x, y;                 // the bar's centre x and its bottom edge (pixels)
    float a;                    // its alpha (fade, Fade In's body share)
    float shown, trail, heat;   // health shown, the lost part's end, the chip's heat (1 = just landed)
    float guard, rise;          // ghosts: the stagger gauge, the rise preview (-1 = none)
    float revA, revFrac, seal, flash;  // the revive bar: alpha, countdown, the Sword's seal, its flash
    int ghost, locked, boss;
    unsigned id;                // its spawn id (each bar's animation phase)
} HbdIn;

typedef struct {
    float W, hh, px;            // width, height, the pixel unit (H / 1080, at least 1)
    float x0, x1, y0, y1;       // the bar
    float hy1, gl, xe;          // the health area's bottom (a ghost's stagger line below it), that line's height, the fill's end
    float rh, ry0, ry1;         // the revive bar
    int kind, nq;               // 0 monster, 1 ghost, 2 boss; the marks (4 quarters, bosses 10 tenths)
    int rev;                    // the revive bar shows
} HbdGeo;

#define HBD_H_K      0.0105f  // the bar's height in back-buffer heights (v3.59: 0.0065)
#define HBD_H_MIN    6.0f     // (v3.59: 4)
#define HBD_REV_K    0.0045f  // the revive bar's (v3.59: 0.0030)
#define HBD_REV_MIN  3.0f     // (v3.59: 2)
#define HBD_FOOT_K   0.014f   // the bar's foot above its anchor's projection (v3.59: 0.012)
#define HBD_TOP_K    0.032f   // the least distance of the bar's foot from the 3D view's top (v3.59: 0.02): room for the
                              // scale, the flames and the wisps above the bar
#define HBD_TRI_MAX  280      // the most triangles one bar may take (the test measures the real worst case)

static float HbdBarW(float H, int boss) { return H * 0.075f * (boss ? 1.6f : 1.0f); }
static float HbdBarH(float H, int boss) { return (H * HBD_H_K > HBD_H_MIN ? H * HBD_H_K : HBD_H_MIN) * (boss ? 1.25f : 1.0f); }
static float HbdRevH(float H) { return H * HBD_REV_K > HBD_REV_MIN ? H * HBD_REV_K : HBD_REV_MIN; }
// how far a bar's marks reach beside it (each side, beyond half its width): the lock diamonds / brackets / pointers, the
// Spirit Vision lock's glow (hudbars.inc keeps the bar and these inside the 3D view)
static float HbdReach(float H, int boss)
{
    const float px = H / 1080.0f > 1.0f ? H / 1080.0f : 1.0f;
    return 12.0f * px + 0.5f * HbdBarH(H, boss);
}

static void HbdGeom(const HbdIn *d, float H, HbdGeo *g)
{
    g->px = H / 1080.0f > 1.0f ? H / 1080.0f : 1.0f;
    g->W = HbdBarW(H, d->boss);
    g->hh = HbdBarH(H, d->boss);
    g->x0 = d->x - 0.5f * g->W, g->x1 = d->x + 0.5f * g->W;
    g->y1 = d->y, g->y0 = d->y - g->hh;
    g->kind = d->ghost ? 1 : d->boss ? 2 : 0;
    g->nq = d->boss ? 10 : 4;
    g->gl = d->ghost ? (floorf(g->hh * 0.22f + 0.5f) > g->px ? floorf(g->hh * 0.22f + 0.5f) : g->px) : 0.0f;
    g->hy1 = g->y1 - (d->ghost ? g->gl + g->px : 0.0f);
    g->xe = g->x0 + g->W * HbdSat(d->shown);
    g->rh = HbdRevH(H);
    g->ry0 = g->y1 + 4.0f * g->px, g->ry1 = g->ry0 + g->rh;
    g->rev = (d->ghost || d->boss) && d->revA > 0.004f;
}

// the extra lift of the bar's foot above HbAnchorLift (world units; QA 7 of v3.59: "make the bars sit a bit higher"):
// every enemy + 18, Walter (and the Bodies, type 0x10) + 30: his revive bar hangs under his health bar
static float HbdLiftExtra(int type) { return type == 0x10 ? 30.0f : 18.0f; }

// ---------------------------------------------------------------- shared pieces
// the heartbeat (base look): 0..1, a lub and a dub, quicker as health drains; ghosts (the dead) have none
static float HbdBeat(float now, float shown, unsigned id)
{
    const float rate = shown > 0.5f ? 0.85f : shown > 0.25f ? 1.25f : 1.75f;
    const float ph = HbdFrac(now * rate + HbdRnd(id * 2654435761u ^ 0xBEA7u));
    const float a = (ph - 0.06f) / 0.05f, b = (ph - 0.24f) / 0.06f;
    if (!HbdFin(now)) return 0.0f;
    return HbdSat(expf(-a * a) + 0.6f * expf(-b * b));
}
// the part just lost (all looks): over the empty part, under the fill
static void HbdChip(HbdSink *s, const HbdIn *d, const HbdGeo *g, const HbdPal *p, float a, float kb)
{
    if (d->trail > d->shown + 0.002f) {
        const unsigned ch = HbtLerp(p->trail, p->chipHot, d->heat);
        HbdRect(s, g->xe, g->y0, g->x0 + g->W * HbdSat(d->trail), g->hy1, HbdArgb(ch, 0.85f * a), HbdArgb(ch, kb * a));
    }
}
// a ghost down: the health it gets back when it rises (pulses slowly), a bright mark where it ends
static void HbdRise(HbdSink *s, const HbdIn *d, const HbdGeo *g, const HbdPal *p, float a, float now)
{
    if (d->rise > d->shown + 0.004f && d->rise <= 1.0f) {
        const float kk = (0.40f + 0.12f * sinf(now * 5.0265f)) * a, xr = g->x0 + g->W * d->rise;
        HbdRect(s, g->xe, g->y0, xr, g->hy1, HbdArgb(HbtLerp(p->fill[g->kind][0], 0xFFFFFFu, 0.25f), kk), HbdArgb(p->fill[g->kind][1], kk));
        HbdRect(s, xr - g->px, g->y0, xr, g->hy1, HbdArgb(0xE8FFFFu, 0.70f * a), HbdArgb(0xE8FFFFu, 0.70f * a));
    }
}
static void HbdGuard(HbdSink *s, const HbdIn *d, const HbdGeo *g, const HbdPal *p, float a)  // a ghost's stagger line
{
    if (d->ghost && d->guard >= 0.0f)
        HbdRect(s, g->x0, g->y1 - g->gl, g->x0 + g->W * HbdSat(d->guard), g->y1, HbdArgb(p->guard, 0.85f * a), HbdArgb(p->guard, 0.55f * a));
}
// the Sword's seal (all looks; the colours are the look's): two halves of the revive bar, slashed, the cross in the gap
static void HbdSeal(HbdSink *s, const HbdIn *d, const HbdGeo *g, const HbdPal *p, float k, int glow)
{
    const float px = g->px, gap = 3.0f * px + 2.0f * px * (1.0f - HbdSat(d->seal)), xc = 0.5f * (g->x0 + g->x1);
    const unsigned st0 = HbtLerp(p->steel[0], 0xFFFFFFu, d->flash), st1 = HbtLerp(p->steel[1], 0xFFFFFFu, 0.7f * d->flash);
    int h, i;
    if (!(k > 0.004f)) return;
    if (glow) HbdRect(s, g->x0 - 3.0f * px, g->ry0 - 3.0f * px, g->x1 + 3.0f * px, g->ry1 + 3.0f * px, HbdArgb(p->steel[0], 0.12f * k),
                      HbdArgb(p->steel[0], 0.12f * k));
    for (h = 0; h < 2; ++h) {
        const float hx0 = h ? xc + gap : g->x0, hx1 = h ? g->x1 : xc - gap;
        if (!(hx1 > hx0)) continue;
        HbdRect(s, hx0 - px, g->ry0 - px, hx1 + px, g->ry1 + px, HbdArgb(p->rim, 0.85f * k), HbdArgb(p->rim, 0.85f * k));
        HbdRect(s, hx0, g->ry0, hx1, g->ry1, HbdArgb(st0, 0.85f * k), HbdArgb(st1, 0.85f * k));
        for (i = 0; i < 3; ++i) {  // three dark slashes
            const float sx = hx0 + (hx1 - hx0) * ((float)i + 0.7f) / 3.4f;
            HbdLine(s, sx + 0.5f * g->rh, g->ry0, sx - 0.5f * g->rh, g->ry1, px, HbdArgb(0x000000u, 0.55f * k), HbdArgb(0x000000u, 0.55f * k));
        }
    }
    HbdRect(s, xc - 1.5f * px, g->ry0 - 4.0f * px, xc + 1.5f * px, g->ry1 + 3.0f * px, HbdArgb(p->rim, 0.6f * k), HbdArgb(p->rim, 0.6f * k));
    HbdRect(s, xc - 0.5f * px, g->ry0 - 4.0f * px, xc + 0.5f * px, g->ry1 + 2.0f * px, HbdArgb(0xF2F4F8u, 0.95f * k), HbdArgb(0x9AA2AEu, 0.95f * k));
    HbdRect(s, xc - 2.5f * px, g->ry0 - 3.0f * px, xc + 2.5f * px, g->ry0 - 2.0f * px, HbdArgb(0xF2F4F8u, 0.95f * k), HbdArgb(0xF2F4F8u, 0.95f * k));
}
// the revive countdown's frame and empty part (casing: 1 = the look's casing band, 0 = a rim only)
static void HbdRevBack(HbdSink *s, const HbdGeo *g, const HbdPal *p, float k, int casing)
{
    const float px = g->px;
    HbdRect(s, g->x0 - 2.0f * px, g->ry0 - 2.0f * px, g->x1 + 2.0f * px, g->ry1 + 2.0f * px, HbdArgb(p->rim, 0.85f * k), HbdArgb(p->rim, 0.85f * k));
    if (casing)
        HbdRect(s, g->x0 - px, g->ry0 - px, g->x1 + px, g->ry1 + px, HbdArgb(p->case0, 0.95f * k), HbdArgb(p->case1, 0.95f * k));
    HbdRect(s, g->x0, g->ry0, g->x1, g->ry1, HbdArgb(p->revBack, 0.85f * k), HbdArgb(p->revBack, 0.85f * k));
}
// lock marks, style 0: a bone diamond with a dark pupil at each end (an eye); 1: reticle brackets round the bar;
// 2: pointers (triangles) at both ends
static void HbdLock(HbdSink *s, const HbdGeo *g, const HbdPal *p, float a, int style, float pulse)
{
    const float px = g->px, my = 0.5f * (g->y0 + g->y1), sz = 2.5f * px + 0.25f * g->hh;
    int e;
    for (e = 0; e < 2; ++e) {
        const float sg = e ? 1.0f : -1.0f, ex = e ? g->x1 : g->x0;
        if (style == 0) {
            const float cx = ex + sg * (4.0f * px + sz);
            HbdDiamond(s, cx, my, sz + 1.5f * px, HbdArgb(p->rim, 0.85f * a));
            HbdDiamond(s, cx, my, sz, HbdArgb(p->lock, (0.80f + 0.15f * pulse) * a));
            HbdDiamond(s, cx, my, 0.38f * sz, HbdArgb(0x2A0604u, 0.90f * a));
        } else if (style == 1) {
            const float bx = ex + sg * 5.0f * px, ty = g->y0 - 5.0f * px, by = g->y1 + 5.0f * px, arm = 2.0f * px + 0.30f * g->hh;
            const unsigned c = HbdArgb(p->lock, 0.90f * a);
            HbdRect(s, bx - 0.5f * px, ty, bx + 0.5f * px, by, c, c);
            HbdRect(s, sg > 0.0f ? bx - arm : bx, ty - 0.5f * px, sg > 0.0f ? bx : bx + arm, ty + 0.5f * px, c, c);
            HbdRect(s, sg > 0.0f ? bx - arm : bx, by - 0.5f * px, sg > 0.0f ? bx : bx + arm, by + 0.5f * px, c, c);
        } else {
            const float tx = ex + sg * 3.5f * px, bx = tx + sg * (sz + 2.0f * px);
            HbdTri(s, tx, my, HbdArgb(p->lock, 0.95f * a), bx, my - sz, HbdArgb(p->lock, 0.95f * a), bx, my + sz, HbdArgb(p->lock, 0.95f * a));
        }
    }
}

// ---------------------------------------------------------------- the base look: flesh in a rusted casing
static void HbdBase(HbdSink *s, const HbdIn *d, const HbdGeo *g, const HbdPal *p, float a, float now)
{
    const float px = g->px, W = g->W, x0 = g->x0, x1 = g->x1, y0 = g->y0, y1 = g->y1, hy1 = g->hy1, xe = g->xe, hh = g->hh;
    const int k = g->kind, living = !d->ghost;
    const float beat = living ? HbdBeat(now, d->shown, d->id) : 0.0f;
    const unsigned seed = d->id * 2246822519u;
    int i;
    // the casing: a soft shadow, a black line, the rust band with its lit top edge, corrosion blotches and pits, four rivets
    HbdRect(s, x0 - 5.0f * px, y0 - 5.0f * px, x1 + 5.0f * px, y1 + 5.0f * px, HbdArgb(0x000000u, 0.28f * a), HbdArgb(0x000000u, 0.28f * a));
    HbdRect(s, x0 - 3.0f * px, y0 - 3.0f * px, x1 + 3.0f * px, y1 + 3.0f * px, HbdArgb(p->rim, 0.92f * a), HbdArgb(p->rim, 0.92f * a));
    HbdRect(s, x0 - 2.0f * px, y0 - 2.0f * px, x1 + 2.0f * px, y1 + 2.0f * px, HbdArgb(p->case0, 0.96f * a), HbdArgb(p->case1, 0.96f * a));
    HbdRect(s, x0 - 2.0f * px, y0 - 2.0f * px, x1 + 2.0f * px, y0 - 1.0f * px, HbdArgb(p->caseHi, 0.45f * a), HbdArgb(p->caseHi, 0.45f * a));
    for (i = 0; i < 6; ++i) {  // the same corrosion on every bar (as a texture would be); top band, bottom band
        const float u = ((float)i + 0.25f + 0.5f * HbdRnd(0x7A11u + (unsigned)i)) / 6.0f, w = W * (0.04f + 0.06f * HbdRnd(0x51EDu + (unsigned)i));
        const float bx = x0 + W * u - 0.5f * w, top = (i & 1) ? y1 + 0.5f * px : y0 - 2.0f * px;
        HbdRect(s, bx, top, bx + w, top + 1.5f * px, HbdArgb(p->caseHi, 0.50f * a), HbdArgb(0x6A3416u, 0.35f * a));
        HbdRect(s, bx + 0.4f * w, top + 0.5f * px, bx + 0.4f * w + px, top + 1.5f * px, HbdArgb(0x0A0402u, 0.70f * a), HbdArgb(0x0A0402u, 0.70f * a));
    }
    for (i = 0; i < 4; ++i) {  // rivets at the corners
        const float rx = (i & 1) ? x1 + 1.0f * px : x0 - 1.0f * px, ry = (i & 2) ? y1 + 1.0f * px : y0 - 1.0f * px;
        HbdRect(s, rx - 0.9f * px, ry - 0.9f * px, rx + 0.9f * px, ry + 0.9f * px, HbdArgb(0xC8A07Au, 0.80f * a), HbdArgb(0x3A2416u, 0.80f * a));
    }
    // the empty part: stained plaster gone dark with dried blood, grime running down from its top
    HbdRect(s, x0, y0, x1, y1, HbdArgb(p->back0, 0.94f * a), HbdArgb(p->back1, 0.94f * a));
    for (i = 0; i < 4; ++i) {
        const float u = ((float)i + 0.3f + 0.4f * HbdRnd(0x6E1Du + (unsigned)i)) / 4.0f, ln = hh * (0.35f + 0.45f * HbdRnd(0x9A3Fu + (unsigned)i));
        const float gx = x0 + W * u;
        HbdTri(s, gx - 1.2f * px, y0, HbdArgb(0x3A1C14u, 0.55f * a), gx + 1.2f * px, y0, HbdArgb(0x3A1C14u, 0.55f * a), gx, y0 + ln,
               HbdArgb(0x3A1C14u, 0.0f));
    }
    HbdRise(s, d, g, p, a, now);
    HbdChip(s, d, g, p, a, 0.62f);
    // the fill: flesh (ectoplasm for the ghosts) with a wet top and a dark underside
    if (xe > x0 + 0.25f * px) {
        const float fh = hy1 - y0, yc = y0 + 0.56f * fh, amp = 0.16f * fh;
        const unsigned top = HbtLerp(p->fill[k][0], 0xFFE0D0u, living ? 0.12f * beat : 0.0f);
        int n = (int)((xe - x0) / (4.0f * px)), j;
        HbdRect(s, x0, y0, xe, hy1, HbdArgb(top, 0.97f * a), HbdArgb(p->fill[k][1], 0.97f * a));
        // bruises in the meat (monsters, bosses): dark blotches, the same on every bar
        if (living)
            for (j = 0; j < 4; ++j) {
                const float bu = ((float)j + 0.2f + 0.6f * HbdRnd(0xB2u + (unsigned)j)) / 4.0f, bxx = x0 + W * bu;
                const float by = y0 + fh * (0.3f + 0.4f * HbdRnd(0xC3u + (unsigned)j)), br = fh * (0.30f + 0.20f * HbdRnd(0xD4u + (unsigned)j));
                if (bxx + br < xe) HbdDiamond(s, bxx, by, br, HbdArgb(0x2A0404u, 0.32f * a));
            }
        // the vein (monsters, bosses: it throbs with the heartbeat) or the mist streak (ghosts: drifts)
        if (n > 16) n = 16;
        if (n >= 2) {
            const float ph = living ? HbdRnd(seed) * 6.2832f : now * 1.3f;
            const unsigned vc = living ? HbtLerp(p->vein[k], 0xFF5040u, 0.55f * beat) : p->vein[k];
            const float va = living ? 0.62f + 0.25f * beat : 0.28f + 0.10f * sinf(now * 1.7f);
            float lx = x0, ly = yc + amp * sinf(ph);
            for (j = 1; j <= n; ++j) {
                const float u = (float)j / (float)n, nx = x0 + (xe - x0) * u;
                const float ny = yc + amp * sinf(ph + (nx - x0) / W * 17.0f) + (living ? 0.0f : amp * 0.6f * sinf(now * 0.9f + u * 5.0f));
                HbdLine(s, lx, ly, nx, ny, (living ? 1.0f : 1.4f) * px, HbdArgb(vc, va * a), HbdArgb(vc, va * a));
                lx = nx, ly = ny;
            }
            if (living)
                for (j = 0; j < 2; ++j) {  // two branches climbing toward the top
                    const float bu = 0.28f + 0.42f * (float)j, bxx = x0 + W * bu;
                    if (bxx + 0.06f * W < xe) {
                        const float by = yc + amp * sinf(ph + bu * 17.0f);
                        HbdLine(s, bxx, by, bxx + 0.06f * W, y0 + 0.18f * fh, 0.8f * px, HbdArgb(vc, 0.8f * va * a), HbdArgb(vc, 0.0f));
                    }
                }
        }
        HbdRect(s, x0, y0, xe, y0 + px, HbdArgb(p->sheen, (0.20f + 0.25f * beat) * a), HbdArgb(p->sheen, (0.20f + 0.25f * beat) * a));
        if (fh > 3.0f * px) HbdRect(s, x0, hy1 - px, xe, hy1, HbdArgb(0x000000u, 0.30f * a), HbdArgb(0x000000u, 0.30f * a));
        // the wound edge: torn flesh reaching into the empty part, wet at the cut (not at full or near empty)
        if (d->shown > 0.02f && d->shown < 0.995f) {
            const unsigned q = HbdHash((unsigned)(d->shown * 64.0f) ^ seed);  // the tear changes with the health, not every frame
            for (j = 0; j < 3; ++j) {
                const float ya = y0 + fh * (float)j / 3.0f, yb = y0 + fh * (float)(j + 1) / 3.0f;
                const float ln = (1.5f + 2.5f * (float)((q >> (j * 4)) & 15u) / 15.0f) * px;
                HbdTri(s, xe, ya, HbdArgb(p->fill[k][1], 0.95f * a), xe, yb, HbdArgb(p->fill[k][1], 0.95f * a), xe + ln, 0.5f * (ya + yb),
                       HbdArgb(p->fill[k][1], 0.55f * a));
            }
            HbdRect(s, xe - px, y0, xe, hy1, HbdArgb(HbtLerp(p->fill[k][0], 0xFFFFFFu, 0.35f), (0.35f + 0.35f * beat) * a),
                    HbdArgb(p->fill[k][1], 0.35f * a));
        }
    }
    // the sutures: a cross-stitch of dark thread over the bar at each quarter (bosses: tenths), pale knots where it pierces
    // the casing
    for (i = 1; i < g->nq; ++i) {
        const float xq = x0 + W * (float)i / (float)g->nq, na = (i * 2 == g->nq ? 0.90f : 0.72f) * a, sx = 0.22f * hh + px;
        const unsigned th = HbdArgb(0x120806u, na);
        if (d->boss && (i & 1) && i * 2 != g->nq) {  // a boss's odd tenths but the middle: a short tick of thread (five stitches, not nine)
            HbdRect(s, xq - 0.5f * px, y0 - 2.5f * px, xq + 0.5f * px, y0 + 0.35f * hh, th, HbdArgb(0x120806u, 0.0f));
            continue;
        }
        HbdLine(s, xq - sx, y0 - 2.5f * px, xq + sx, y1 + 2.5f * px, px, th, th);
        HbdLine(s, xq + sx, y0 - 2.5f * px, xq - sx, y1 + 2.5f * px, px, th, th);
        HbdRect(s, xq - sx - px, y0 - 3.5f * px, xq - sx + px, y0 - 1.5f * px, HbdArgb(p->mark, 0.80f * a), HbdArgb(p->mark, 0.80f * a));
        HbdRect(s, xq + sx - px, y0 - 3.5f * px, xq + sx + px, y0 - 1.5f * px, HbdArgb(p->mark, 0.80f * a), HbdArgb(p->mark, 0.80f * a));
    }
    HbdGuard(s, d, g, p, a);
    // blood drops hanging from the fill's underside, growing and falling (monsters, bosses; none over a revive bar)
    if (living && !g->rev)
        for (i = 0; i < 2; ++i) {
            const float u = i ? 0.64f : 0.23f, dx = x0 + W * u;
            if (dx + 2.0f * px < xe) {
                const float ph = HbdFrac(now / 3.7f + HbdRnd(seed + 17u * (unsigned)i)), grow = ph < 0.8f ? ph / 0.8f : 1.0f;
                const float ln = (1.0f + 3.5f * grow * grow) * px, fall = ph < 0.8f ? 0.0f : (ph - 0.8f) / 0.2f;
                const float dy0 = y1 + 3.0f * px;
                HbdRect(s, dx - 0.5f * px, dy0, dx + 0.5f * px, dy0 + ln, HbdArgb(p->fill[k][1], 0.90f * a), HbdArgb(p->fill[k][1], 0.90f * a));
                HbdRect(s, dx - 0.9f * px, dy0 + ln + 5.0f * px * fall, dx + 0.9f * px, dy0 + ln + 5.0f * px * fall + 1.6f * px,
                        HbdArgb(p->fill[k][0], 0.85f * (1.0f - fall) * a), HbdArgb(p->fill[k][1], 0.85f * (1.0f - fall) * a));
            }
        }
    if (d->locked) HbdLock(s, g, p, a, 0, beat);
    // the revive bar: a thin rusted frame, the countdown in spectral violet with quarter ticks; or the seal
    if (g->rev) {
        const float ka = d->a * d->revA, ks = HbdSat(d->seal), kc = (1.0f - ks) * ka;
        if (ks < 1.0f) {
            const float xr = g->x0 + W * HbdSat(d->revFrac);
            HbdRevBack(s, g, p, kc, 1);
            HbdRect(s, x0, g->ry0, xr, g->ry1, HbdArgb(p->rev[0], 0.92f * kc), HbdArgb(p->rev[1], 0.92f * kc));
            for (i = 1; i < 4; ++i) {
                const float xq = x0 + W * (float)i / 4.0f;
                HbdRect(s, xq - 0.5f * px, g->ry0, xq + 0.5f * px, g->ry1, HbdArgb(0x000000u, 0.45f * kc), HbdArgb(0x000000u, 0.45f * kc));
            }
            if (d->revFrac > 0.01f) HbdRect(s, xr - px, g->ry0 - px, xr + px, g->ry1 + px, HbdArgb(0xF4EEFFu, 0.80f * kc), HbdArgb(0xF4EEFFu, 0.80f * kc));
        }
        HbdSeal(s, d, g, p, ks * ka, 0);
    }
}

// ---------------------------------------------------------------- Thermal Vision: a heat-camera instrument
static void HbdThermal(HbdSink *s, const HbdIn *d, const HbdGeo *g, const HbdPal *p, float a)
{
    const float px = g->px, W = g->W, x0 = g->x0, x1 = g->x1, y0 = g->y0, y1 = g->y1, hy1 = g->hy1, xe = g->xe;
    const int nb = d->boss ? 20 : 10;
    int j;
    // the cold steel casing, its lit top edge; the cold world's navy with two sensor rows
    HbdRect(s, x0 - 4.0f * px, y0 - 4.0f * px, x1 + 4.0f * px, y1 + 4.0f * px, HbdArgb(0x000000u, 0.25f * a), HbdArgb(0x000000u, 0.25f * a));
    HbdRect(s, x0 - 3.0f * px, y0 - 3.0f * px, x1 + 3.0f * px, y1 + 3.0f * px, HbdArgb(p->rim, 0.92f * a), HbdArgb(p->rim, 0.92f * a));
    HbdRect(s, x0 - 2.0f * px, y0 - 2.0f * px, x1 + 2.0f * px, y1 + 2.0f * px, HbdArgb(p->case0, 0.96f * a), HbdArgb(p->case1, 0.96f * a));
    HbdRect(s, x0 - 2.0f * px, y0 - 2.0f * px, x1 + 2.0f * px, y0 - 1.0f * px, HbdArgb(p->caseHi, 0.70f * a), HbdArgb(p->caseHi, 0.70f * a));
    HbdRect(s, x0, y0, x1, y1, HbdArgb(p->back0, 0.94f * a), HbdArgb(p->back1, 0.94f * a));
    for (j = 1; j < 3; ++j) {
        const float yr = y0 + (y1 - y0) * (float)j / 3.0f;
        HbdRect(s, x0, yr, x1, yr + px, HbdArgb(p->vein[0], 0.30f * a), HbdArgb(p->vein[0], 0.30f * a));
    }
    HbdChip(s, d, g, p, a, 0.70f);  // the lost heat: cold azure (white as it lands)
    // the fill: isotherm bands of the heat scale (a hurt monster cools: the white-hot end goes first), a dark gap between
    for (j = 0; j < nb; ++j) {
        const float bx0 = x0 + W * (float)j / (float)nb, bx1n = x0 + W * (float)(j + 1) / (float)nb, bx1 = bx1n < xe ? bx1n : xe;
        const unsigned h = HbtHeat(((float)j + 0.5f) / (float)nb);
        if (!(bx1 > bx0)) break;
        HbdRect(s, bx0, y0, bx1, hy1, HbdArgb(h, 0.97f * a), HbdArgb(HbtScale(h, 0.70f), 0.97f * a));
        if (bx1n <= xe && j < nb - 1) HbdRect(s, bx1 - 0.5f * px, y0, bx1 + 0.5f * px, hy1, HbdArgb(0x000000u, 0.45f * a), HbdArgb(0x000000u, 0.45f * a));
    }
    if (xe > x0 + 0.25f * px) HbdRect(s, x0, y0, xe, y0 + px, HbdArgb(p->sheen, 0.22f * a), HbdArgb(p->sheen, 0.22f * a));
    // the temperature scale over the casing: a tick each tenth, long ones at the ends and the middle
    for (j = 0; j <= 10; ++j) {
        const float xt = x0 + W * (float)j / 10.0f, ht = (j % 5 == 0 ? 4.0f : 2.0f) * px;
        HbdRect(s, xt - 0.5f * px, y0 - 3.0f * px - ht, xt + 0.5f * px, y0 - 3.0f * px, HbdArgb(p->mark, 0.80f * a), HbdArgb(p->mark, 0.80f * a));
    }
    HbdRect(s, x0, y0 - 4.0f * px, x1, y0 - 3.0f * px, HbdArgb(p->mark, 0.35f * a), HbdArgb(p->mark, 0.35f * a));
    // the cursor: a white-hot pointer on the reading
    {
        const float sz = 2.0f * px + 0.15f * g->hh, ty = y0 - 4.0f * px;
        HbdTri(s, xe, ty + 1.0f * px, HbdArgb(0x000000u, 0.85f * a), xe - sz - px, ty - 2.0f * sz - px, HbdArgb(0x000000u, 0.85f * a),
               xe + sz + px, ty - 2.0f * sz - px, HbdArgb(0x000000u, 0.85f * a));
        HbdTri(s, xe, ty, HbdArgb(0xFFFFE6u, 0.95f * a), xe - sz, ty - 2.0f * sz, HbdArgb(HbtHeat(HbdSat(d->shown)), 0.95f * a),
               xe + sz, ty - 2.0f * sz, HbdArgb(HbtHeat(HbdSat(d->shown)), 0.95f * a));
    }
    HbdGuard(s, d, g, p, a);
    if (d->locked) HbdLock(s, g, p, a, 1, 0.0f);
    // Walter's revive bar (victims have no bar here): the heat coming back, cold at the empty end, a white-hot mark
    if (g->rev) {
        const float ka = d->a * d->revA, ks = HbdSat(d->seal), kc = (1.0f - ks) * ka;
        if (ks < 1.0f) {
            const float xr = x0 + W * HbdSat(d->revFrac);
            HbdRevBack(s, g, p, kc, 1);
            HbdRectH(s, x0, g->ry0, xr, g->ry1, HbdArgb(p->rev[1], 0.92f * kc), HbdArgb(p->rev[0], 0.92f * kc));
            if (d->revFrac > 0.01f) HbdRect(s, xr - px, g->ry0 - px, xr + px, g->ry1 + px, HbdArgb(0xFFFFE6u, 0.85f * kc), HbdArgb(0xFFFFE6u, 0.85f * kc));
        }
        HbdSeal(s, d, g, p, ks * ka, 0);
    }
}

// ---------------------------------------------------------------- Spirit Vision: a bar of the spirit world
// the ghost glyphs (unit box -1..1, y down): strokes as pairs of points; four signs in the manner of the 21 Sacraments' seals
static const signed char kHbdGlyph[4][5][4] = {
    { { 0, -10, 0, 10 }, { 0, 1, -7, -7 }, { 0, 1, 7, -7 }, { -4, 7, 4, 7 }, { 0, 0, 0, 0 } },        // a rune with arms raised
    { { -7, 8, 7, 8 }, { 7, 8, 0, -9 }, { 0, -9, -7, 8 }, { 0, 1, 0, 3 }, { 0, 0, 0, 0 } },           // the eye in a triangle
    { { 0, -10, 0, 10 }, { -7, -3, 7, -3 }, { 7, -3, 7, 3 }, { -7, 5, -3, 9 }, { 0, 0, 0, 0 } },      // a hooked cross
    { { 0, -10, 7, 0 }, { 7, 0, 0, 10 }, { 0, 10, -7, 0 }, { -7, 0, 0, -10 }, { 0, -6, 0, 6 } },      // the seal: a lozenge, pierced
};
static void HbdGlyph(HbdSink *s, int gi, float cx, float cy, float hgt, float w, unsigned c)
{
    const float sc = 0.5f * hgt / 10.0f;
    int i;
    gi &= 3;
    for (i = 0; i < 5; ++i) {
        const signed char *q = kHbdGlyph[gi][i];
        if (!q[0] && !q[1] && !q[2] && !q[3]) continue;
        HbdLine(s, cx + sc * 0.8f * q[0], cy + sc * q[1], cx + sc * 0.8f * q[2], cy + sc * q[3], w, c, c);
    }
}
static void HbdSpirit(HbdSink *s, const HbdIn *d, const HbdGeo *g, const HbdPal *p, float a, float now)
{
    const float px = g->px, W = g->W, x0 = g->x0, x1 = g->x1, y0 = g->y0, y1 = g->y1, hy1 = g->hy1, xe = g->xe, hh = g->hh;
    const int k = g->kind;
    const unsigned seed = d->id * 2246822519u;
    const float breath = 0.5f + 0.5f * sinf(6.2832f * 0.35f * now + HbdRnd(seed) * 6.2832f);  // a slow breath, 2.9 s
    const float fw = xe - x0;
    int i, j;
    // an ink haze (no hard box), the edge world's line wavering round it
    HbdRect(s, x0 - 4.0f * px, y0 - 4.0f * px, x1 + 4.0f * px, y1 + 4.0f * px, HbdArgb(p->back1, 0.35f * a), HbdArgb(p->back1, 0.35f * a));
    HbdRect(s, x0, y0, x1, y1, HbdArgb(p->back0, 0.82f * a), HbdArgb(p->back1, 0.82f * a));
    for (j = 0; j < 2; ++j) {
        const float yb = j ? y1 + 1.5f * px : y0 - 1.5f * px;
        const unsigned c = HbdArgb(p->rim, (0.50f + 0.30f * breath) * a);
        float lx = x0 - 1.5f * px, ly = yb + 1.2f * px * (HbdNoise(now * 0.9f, seed + 7u * (unsigned)j) - 0.5f);
        for (i = 1; i <= 10; ++i) {
            const float nx = x0 - 1.5f * px + (W + 3.0f * px) * (float)i / 10.0f;
            const float ny = yb + 1.6f * px * (HbdNoise((float)i * 0.9f + now * 0.9f, seed + 7u * (unsigned)j) - 0.5f);
            HbdLine(s, lx, ly, nx, ny, px, c, c);
            lx = nx, ly = ny;
        }
    }
    HbdLine(s, x0 - 1.5f * px, y0 - 1.5f * px, x0 - 1.5f * px, y1 + 1.5f * px, px, HbdArgb(p->rim, 0.5f * a), HbdArgb(p->rim, 0.5f * a));
    HbdLine(s, x1 + 1.5f * px, y0 - 1.5f * px, x1 + 1.5f * px, y1 + 1.5f * px, px, HbdArgb(p->rim, 0.5f * a), HbdArgb(p->rim, 0.5f * a));
    HbdRise(s, d, g, p, a, now);
    // the lost part: smoke of spirit blue, thinning toward the bottom
    if (d->trail > d->shown + 0.002f) {
        const unsigned ch = HbtLerp(p->trail, p->chipHot, d->heat);
        HbdRect(s, xe, y0, x0 + W * HbdSat(d->trail), hy1, HbdArgb(ch, 0.75f * a), HbdArgb(ch, 0.30f * a));
    }
    // the fill: the soul flame's body, a bright core along its top
    if (fw > 0.25f * px) {
        HbdRect(s, x0, y0, xe, hy1, HbdArgb(p->fill[k][0], 0.92f * a), HbdArgb(p->fill[k][1], 0.80f * a));
        HbdRect(s, x0, y0, xe, y0 + 0.35f * (hy1 - y0), HbdArgb(HbtLerp(p->fill[k][0], 0xFFFFFFu, 0.5f), 0.35f * a),
                HbdArgb(p->fill[k][0], 0.0f));
    }
    // the ghost glyphs at the quarters: etched in dark ink where the flame covers them, glowing on the breath where empty
    for (i = 1; i < 4; ++i) {
        const float xq = x0 + W * (float)i / 4.0f, gh = 0.78f * (hy1 - y0), sw = px > 1.0f ? px : 1.0f;
        const int over = xq < xe;
        HbdGlyph(s, i + k + (int)(d->id & 3u), xq, 0.5f * (y0 + hy1), gh, sw,
                 over ? HbdArgb(p->case0, 0.60f * a) : HbdArgb(p->mark, (0.25f + 0.50f * breath) * a));
    }
    // the flame's tongues rising and flickering from its top, and wisps of smoke that rise and fade
    if (fw > 2.0f * px) {
        int n = (int)(fw / (5.0f * px));
        const unsigned tc = HbtLerp(p->fill[k][0], 0xFFFFFFu, 0.15f);
        if (n < 1) n = 1;
        if (n > 14) n = 14;
        HbdRect(s, x0, y0 - 2.0f * px, xe, y0, HbdArgb(p->fill[k][0], 0.0f), HbdArgb(p->fill[k][0], 0.35f * a));
        for (i = 0; i < n; ++i) {
            const float cx = x0 + fw * ((float)i + 0.5f) / (float)n, hw = 0.45f * fw / (float)n;
            const float nz = HbdNoise((float)i * 1.7f + now * 3.2f, seed ^ 0x5F1A3Eu);
            const float ht = hh * (0.40f + 1.10f * nz), lean = hw * 0.9f * (HbdNoise((float)i * 2.3f + now * 2.1f, seed ^ 0x2C77u) - 0.5f);
            HbdTri(s, cx - hw, y0, HbdArgb(tc, 0.60f * a), cx + hw, y0, HbdArgb(tc, 0.60f * a), cx + lean, y0 - ht,
                   HbdArgb(HbtLerp(tc, 0xFFFFFFu, 0.5f), 0.0f));
        }
        for (i = 0; i < 4; ++i) {
            const float ph = HbdFrac(now / 2.6f + HbdRnd(seed + 31u * (unsigned)i));
            const float wx = x0 + fw * (0.15f + 0.7f * HbdRnd(seed + 57u * (unsigned)i)) + 2.5f * px * sinf(now * 1.3f + (float)i * 2.1f + ph * 4.0f);
            const float wy = y0 - 2.4f * hh * ph, wl = 0.7f * hh, wa = 4.0f * ph * (1.0f - ph) * 0.40f * a;
            HbdLine(s, wx, wy, wx + 1.5f * px * sinf(now + (float)i), wy - wl, 1.4f * px, HbdArgb(p->vein[k], wa), HbdArgb(p->vein[k], 0.0f));
        }
    }
    HbdGuard(s, d, g, p, a);
    if (d->locked) {  // the lock: pale diamonds in a glow
        const float my = 0.5f * (y0 + y1), sz = 2.5f * px + 0.25f * hh;
        for (j = 0; j < 2; ++j) {
            const float cx = j ? x1 + 4.0f * px + sz : x0 - 4.0f * px - sz;
            HbdDiamond(s, cx, my, sz + 1.5f * px, HbdArgb(p->lock, 0.18f * a));
            HbdDiamond(s, cx, my, sz, HbdArgb(p->lock, (0.75f + 0.20f * breath) * a));
            HbdDiamond(s, cx, my, 0.4f * sz, HbdArgb(p->case0, 0.8f * a));
        }
    }
    // the revive bar: a spirit wick (violet-blue) with small tongues; the seal glows silver
    if (g->rev) {
        const float ka = d->a * d->revA, ks = HbdSat(d->seal), kc = (1.0f - ks) * ka;
        if (ks < 1.0f) {
            const float xr = x0 + W * HbdSat(d->revFrac);
            HbdRect(s, x0 - px, g->ry0 - px, x1 + px, g->ry1 + px, HbdArgb(p->rim, (0.40f + 0.25f * breath) * kc), HbdArgb(p->rim, (0.40f + 0.25f * breath) * kc));
            HbdRect(s, x0, g->ry0, x1, g->ry1, HbdArgb(p->revBack, 0.85f * kc), HbdArgb(p->revBack, 0.85f * kc));
            HbdRect(s, x0, g->ry0, xr, g->ry1, HbdArgb(p->rev[0], 0.92f * kc), HbdArgb(p->rev[1], 0.92f * kc));
            for (i = 0; i < 5 && xr > x0 + 2.0f * px; ++i) {
                const float cx = x0 + (xr - x0) * ((float)i + 0.5f) / 5.0f, hw = 0.4f * (xr - x0) / 5.0f;
                const float ht0 = g->rh * (0.4f + 0.8f * HbdNoise((float)i * 1.3f + now * 2.8f, seed ^ 0x77u));
                const float ht = ht0 < 3.0f * px ? ht0 : 3.0f * px;  // they stay under the health bar (4 px above)
                HbdTri(s, cx - hw, g->ry0, HbdArgb(p->rev[0], 0.55f * kc), cx + hw, g->ry0, HbdArgb(p->rev[0], 0.55f * kc), cx, g->ry0 - ht,
                       HbdArgb(p->rev[0], 0.0f));
            }
        }
        HbdSeal(s, d, g, p, ks * ka, 1);
    }
}

// ---------------------------------------------------------------- Night Vision / Night Mono: an amplifier display
static void HbdNight(HbdSink *s, const HbdIn *d, const HbdGeo *g, const HbdPal *p, float a, float now, float over, int mono)
{
    const float px = g->px, W = g->W, x0 = g->x0, x1 = g->x1, y0 = g->y0, y1 = g->y1, hy1 = g->hy1, xe = g->xe;
    const int k = g->kind, ns = d->boss ? 20 : 12;
    const float sw = W / (float)ns, gap = px;
    const float yb = g->rev ? g->ry1 + 2.0f * px : y1 + 2.0f * px;  // the scan lines' and the grain's bottom
    int i;
    // the bezel, the phosphor's dark floor, corner brackets
    HbdRect(s, x0 - 2.0f * px, y0 - 2.0f * px, x1 + 2.0f * px, y1 + 2.0f * px, HbdArgb(p->rim, 0.88f * a), HbdArgb(p->rim, 0.88f * a));
    HbdRect(s, x0, y0, x1, y1, HbdArgb(p->back0, 0.94f * a), HbdArgb(p->back1, 0.94f * a));
    for (i = 0; i < 4; ++i) {
        const float sx = (i & 1) ? 1.0f : -1.0f, sy = (i & 2) ? 1.0f : -1.0f;
        const float cx = (i & 1) ? x1 + 3.0f * px : x0 - 3.0f * px, cy = (i & 2) ? y1 + 3.0f * px : y0 - 3.0f * px;
        const float arm = 3.0f * px + 0.05f * W, armv = 1.5f * px + 0.45f * g->hh;
        const unsigned c = HbdArgb(p->caseHi, (d->locked ? 0.95f : 0.65f) * a);
        HbdRect(s, sx > 0.0f ? cx - arm : cx, cy - 0.5f * px, sx > 0.0f ? cx + 0.5f * px : cx + arm, cy + 0.5f * px, c, c);
        HbdRect(s, cx - 0.5f * px, sy > 0.0f ? cy - armv : cy, cx + 0.5f * px, sy > 0.0f ? cy : cy + armv, c, c);
    }
    HbdRise(s, d, g, p, a, now);
    HbdChip(s, d, g, p, a, 0.62f);
    // the phosphor's bloom round the fill (Night Vision)
    if (!mono && xe > x0 + 0.5f * px) {
        const unsigned c = HbdArgb(0x50FF50u, 0.12f * over * a), c0 = HbdArgb(0x50FF50u, 0.0f);
        HbdRect(s, x0 - 2.0f * px, y0 - 5.0f * px, xe + 2.0f * px, y0 - 2.0f * px, c0, c);
        HbdRect(s, x0 - 2.0f * px, y1 + 2.0f * px, xe + 2.0f * px, y1 + 5.0f * px, c, c0);
    }
    // the fill: lit segments, the one at the reading brighter
    for (i = 0; i < ns; ++i) {
        const float sx0 = x0 + sw * (float)i, sx1f = sx0 + sw - gap, sx1 = sx1f < xe ? sx1f : xe;
        int lead;
        if (!(sx1 > sx0)) break;
        lead = xe <= sx0 + sw + 0.01f;
        HbdRect(s, sx0, y0, sx1, hy1, HbdArgb(lead ? HbtLerp(p->fill[k][0], p->mark, 0.55f) : p->fill[k][0], 0.96f * a),
                HbdArgb(lead ? HbtLerp(p->fill[k][1], p->mark, 0.30f) : p->fill[k][1], 0.96f * a));
    }
    if (xe > x0 + 0.25f * px) HbdRect(s, x0, y0, xe, y0 + px, HbdArgb(p->sheen, 0.22f * a), HbdArgb(p->sheen, 0.22f * a));
    HbdGuard(s, d, g, p, a);
    if (d->locked) HbdLock(s, g, p, a, 2, 0.0f);
    // the revive bar: segments too
    if (g->rev) {
        const float ka = d->a * d->revA, ks = HbdSat(d->seal), kc = (1.0f - ks) * ka;
        if (ks < 1.0f) {
            const float xr = x0 + W * HbdSat(d->revFrac), rsw = W / 8.0f;
            HbdRevBack(s, g, p, kc, 0);
            for (i = 0; i < 8; ++i) {
                const float sx0 = x0 + rsw * (float)i, sx1f = sx0 + rsw - gap, sx1 = sx1f < xr ? sx1f : xr;
                if (!(sx1 > sx0)) break;
                HbdRect(s, sx0, g->ry0, sx1, g->ry1, HbdArgb(p->rev[0], 0.92f * kc), HbdArgb(p->rev[1], 0.92f * kc));
            }
        }
        HbdSeal(s, d, g, p, ks * ka, 0);
    }
    // the amplifier: scan lines on the screen's rows (they do not crawl with the bar), a slow refresh roll, grain
    {
        const float step = floorf(3.0f * px + 0.5f), th = floorf(px + 0.5f), ka = (mono ? 0.26f : 0.22f) * over * a;
        float y = ceilf((y0 - 2.0f * px) / step) * step;
        int guard = 0;
        for (; y < yb && guard < 48; y += step, ++guard)
            HbdRect(s, x0 - 2.0f * px, y, x1 + 2.0f * px, y + th, HbdArgb(0x000000u, ka), HbdArgb(0x000000u, ka));
    }
    {
        const float span = yb - (y0 - 3.0f * px), ry = y0 - 3.0f * px + span * HbdFrac(now / 1.6f);
        HbdRect(s, x0 - 2.0f * px, ry, x1 + 2.0f * px, ry + 2.0f * px, HbdArgb(p->vein[k], 0.0f), HbdArgb(p->vein[k], 0.14f * over * a));
    }
    {
        const unsigned tick = (unsigned)(now * 30.0f), sd = HbdHash(tick * 2654435761u ^ d->id * 40503u);
        const float ka = (mono ? 0.40f : 0.35f) * over * a, sz = px;
        const int nGr = mono ? 6 : 4;
        for (i = 0; i < nGr; ++i) {
            const float gx = x0 + W * HbdRnd(sd + (unsigned)i * 2u), gy = y0 + (yb - px - y0) * HbdRnd(sd + (unsigned)i * 2u + 1u);
            HbdRect(s, gx, gy, gx + sz, gy + sz, HbdArgb(mono ? 0xFFFFFFu : 0xC8FFC0u, ka), HbdArgb(mono ? 0xFFFFFFu : 0xC8FFC0u, ka));
        }
    }
}

// ---------------------------------------------------------------- v3.81 V2 Infrared Vision: an infrared film viewer
static void HbdInfra(HbdSink *s, const HbdIn *d, const HbdGeo *g, const HbdPal *p, float a, float now)
{
    const float px = g->px, W = g->W, x0 = g->x0, x1 = g->x1, y0 = g->y0, y1 = g->y1, hy1 = g->hy1, xe = g->xe;
    const int k = g->kind;
    const float yb = g->rev ? g->ry1 + 2.0f * px : y1 + 2.0f * px;  // the scan lines' and the grain's bottom
    const float shim = 0.85f + 0.15f * sinf(now * 7.3f + HbdRnd(d->id * 2654435761u) * 6.2832f);  // the edge's shimmer
    int i;
    // the glass bezel ringed by a thin bright edge line, the dark glass inside
    HbdRect(s, x0 - 4.0f * px, y0 - 4.0f * px, x1 + 4.0f * px, y1 + 4.0f * px, HbdArgb(0x000000u, 0.30f * a), HbdArgb(0x000000u, 0.30f * a));
    HbdRect(s, x0 - 3.0f * px, y0 - 3.0f * px, x1 + 3.0f * px, y1 + 3.0f * px, HbdArgb(p->caseHi, 0.50f * a), HbdArgb(p->caseHi, 0.38f * a));
    HbdRect(s, x0 - 2.0f * px, y0 - 2.0f * px, x1 + 2.0f * px, y1 + 2.0f * px, HbdArgb(p->case0, 0.94f * a), HbdArgb(p->case1, 0.94f * a));
    HbdRect(s, x0, y0, x1, y1, HbdArgb(p->back0, 0.94f * a), HbdArgb(p->back1, 0.94f * a));
    HbdRise(s, d, g, p, a, now);
    HbdChip(s, d, g, p, a, 0.62f);
    // the halation round the fill (the film's glow round bright light)
    if (xe > x0 + 0.5f * px) {
        const unsigned c = HbdArgb(p->vein[k], 0.16f * a), c0 = HbdArgb(p->vein[k], 0.0f);
        HbdRect(s, x0 - 2.0f * px, y0 - 6.0f * px, xe + 2.0f * px, y0 - 3.0f * px, c0, c);
        HbdRect(s, x0 - 2.0f * px, y1 + 3.0f * px, xe + 2.0f * px, y1 + 6.0f * px, c, c0);
    }
    // the fill: white phosphor, a lit top line, the bright edge at the reading (it shimmers) with its glow past the end
    if (xe > x0 + 0.25f * px) {
        HbdRect(s, x0, y0, xe, hy1, HbdArgb(p->fill[k][0], 0.97f * a), HbdArgb(p->fill[k][1], 0.97f * a));
        HbdRect(s, x0, y0, xe, y0 + px, HbdArgb(p->sheen, 0.40f * a), HbdArgb(p->sheen, 0.40f * a));
        if (d->shown < 0.995f) {
            HbdRect(s, xe - 1.5f * px, y0 - px, xe + 0.5f * px, hy1 + px, HbdArgb(0xFFFFFFu, 0.95f * shim * a), HbdArgb(0xFFFFFFu, 0.95f * shim * a));
            HbdRectH(s, xe + 0.5f * px, y0, xe + 3.5f * px, hy1, HbdArgb(0xFFFFFFu, 0.40f * shim * a), HbdArgb(0xFFFFFFu, 0.0f));
        }
    }
    // white ticks at the quarters (bosses: tenths) above the glass
    for (i = 1; i < g->nq; ++i) {
        const float xq = x0 + W * (float)i / (float)g->nq, ht = (i * 2 == g->nq ? 5.0f : 3.5f) * px;
        HbdRect(s, xq - 0.5f * px, y0 - 3.0f * px - ht, xq + 0.5f * px, y0 - 3.0f * px, HbdArgb(p->mark, 0.70f * a), HbdArgb(p->mark, 0.70f * a));
    }
    HbdGuard(s, d, g, p, a);
    if (d->locked) HbdLock(s, g, p, a, 2, 0.0f);
    // the revive bar: white phosphor on the glass, a bright edge at the countdown
    if (g->rev) {
        const float ka = d->a * d->revA, ks = HbdSat(d->seal), kc = (1.0f - ks) * ka;
        if (ks < 1.0f) {
            const float xr = x0 + W * HbdSat(d->revFrac);
            HbdRevBack(s, g, p, kc, 0);
            HbdRect(s, x0, g->ry0, xr, g->ry1, HbdArgb(p->rev[0], 0.92f * kc), HbdArgb(p->rev[1], 0.92f * kc));
            if (d->revFrac > 0.01f) HbdRect(s, xr - px, g->ry0 - px, xr + px, g->ry1 + px, HbdArgb(0xFFFFFFu, 0.85f * kc), HbdArgb(0xFFFFFFu, 0.85f * kc));
        }
        HbdSeal(s, d, g, p, ks * ka, 0);
    }
    // thin dense scan lines on the screen's rows (every 2 px units, 1 px thick), a faint refresh roll, film grain
    {
        const float step = floorf(2.0f * px + 0.5f), th = floorf(0.5f * px + 0.5f) > 1.0f ? floorf(0.5f * px + 0.5f) : 1.0f;
        const float ka = 0.14f * a;
        float y = ceilf((y0 - 2.0f * px) / step) * step;
        int guard = 0;
        for (; y < yb && guard < 64; y += step, ++guard)
            HbdRect(s, x0 - 2.0f * px, y, x1 + 2.0f * px, y + th, HbdArgb(0x000000u, ka), HbdArgb(0x000000u, ka));
    }
    {
        const float span = yb - (y0 - 3.0f * px), ry = y0 - 3.0f * px + span * HbdFrac(now / 2.2f);
        HbdRect(s, x0 - 2.0f * px, ry, x1 + 2.0f * px, ry + 1.5f * px, HbdArgb(0xFFFFFFu, 0.0f), HbdArgb(0xFFFFFFu, 0.10f * a));
    }
    {
        const unsigned tick = (unsigned)(now * 24.0f), sd = HbdHash(tick * 2654435761u ^ d->id * 40503u ^ 0x1F3u);
        for (i = 0; i < 5; ++i) {
            const float gx = x0 + W * HbdRnd(sd + (unsigned)i * 2u), gy = y0 + (yb - px - y0) * HbdRnd(sd + (unsigned)i * 2u + 1u);
            HbdRect(s, gx, gy, gx + px, gy + px, HbdArgb(0xFFFFFFu, 0.30f * a), HbdArgb(0xFFFFFFu, 0.30f * a));
        }
    }
}

// ---------------------------------------------------------------- v3.81 V2 Memo Sketch: a pencil drawing on the memo paper
// one hatch stroke at 45 degrees (bottom-left to top-right; dir -1: bottom-right to top-left) starting at xa on the bottom
// row, clipped to the box x0..xe, ya..yb (top..bottom)
static void HbdHatch(HbdSink *s, float xa, float x0, float xe, float ya, float yb, float w, int dir, unsigned c)
{
    const float h = yb - ya;
    float t0 = 0.0f, t1 = 1.0f, xs, xt;
    if (!(h > 0.0f) || !(xe > x0)) return;
    // x(t) = xa + dir * t * h, t 0..1 (y from yb up to ya)
    if (dir > 0) {
        if (xa < x0) t0 = (x0 - xa) / h;
        if (xa + h > xe) t1 = (xe - xa) / h;
    } else {
        if (xa > xe) t0 = (xa - xe) / h;
        if (xa - h < x0) t1 = (xa - x0) / h;
    }
    if (!(t1 > t0 + 0.02f)) return;
    xs = xa + (float)dir * t0 * h, xt = xa + (float)dir * t1 * h;
    HbdLine(s, xs, yb - t0 * h, xt, yb - t1 * h, w, c, c);
}
static void HbdSketch(HbdSink *s, const HbdIn *d, const HbdGeo *g, const HbdPal *p, float a, float now)
{
    const float px = g->px, W = g->W, x0 = g->x0, x1 = g->x1, y0 = g->y0, y1 = g->y1, hy1 = g->hy1, xe = g->xe, hh = g->hh;
    const int k = g->kind;
    const unsigned boil = (unsigned)(int)floorf(now * 4.0f), seed = HbdHash(d->id * 2246822519u ^ boil * 0x9E3779B9u);
    const float fh = hy1 - y0, sp = 0.38f * hh > 2.5f * px ? 0.38f * hh : 2.5f * px;  // the hatching's spacing
    int i, j;
#define HBD_J(n) ((HbdRnd(seed + (unsigned)(n)) - 0.5f) * 1.2f * px)  // the line's boil: up to 0.6 px units
    // the paper strip (a light shadow under it), the empty part the same paper
    HbdRect(s, x0 - 3.0f * px, y0 - 2.0f * px, x1 + 4.0f * px, y1 + 4.0f * px, HbdArgb(0x000000u, 0.18f * a), HbdArgb(0x000000u, 0.18f * a));
    HbdRect(s, x0 - 2.0f * px, y0 - 2.0f * px, x1 + 2.0f * px, y1 + 2.0f * px, HbdArgb(p->back0, 0.95f * a), HbdArgb(p->back1, 0.95f * a));
    HbdRise(s, d, g, p, a, now);
    HbdChip(s, d, g, p, a, 0.55f);
    // the fill: an ink wash, hatched (cross-hatched below a quarter of the health: the drawing darkens as it dies)
    if (xe > x0 + 0.25f * px) {
        const unsigned hc = HbdArgb(p->vein[k], 0.70f * a);
        const int n = (int)((xe - x0 + fh) / sp) + 1;
        HbdRect(s, x0, y0, xe, hy1, HbdArgb(p->fill[k][0], 0.88f * a), HbdArgb(p->fill[k][1], 0.92f * a));
        for (j = 0; j < (n < 28 ? n : 28); ++j)
            HbdHatch(s, x0 - fh + sp * ((float)j + 0.5f) + HBD_J(100 + j), x0, xe, y0, hy1, 0.8f * px, 1, hc);
        if (d->shown < 0.25f)
            for (j = 0; j < (n < 28 ? n : 28); ++j)
                HbdHatch(s, x0 + sp * ((float)j + 0.5f) + HBD_J(140 + j), x0, xe, y0, hy1, 0.8f * px, -1, hc);
        // the scribbled stroke at the reading: an ink line a little past the fill's top and bottom
        if (d->shown < 0.995f)
            HbdLine(s, xe + HBD_J(1), y0 - 1.5f * px, xe + HBD_J(2), hy1 + 1.5f * px, 1.4f * px, HbdArgb(p->rim, 0.90f * a), HbdArgb(p->rim, 0.90f * a));
    }
    // the hand-drawn outline: top and bottom in six boiling segments, the sides one each, a second lighter stroke
    // overshooting the corners
    for (j = 0; j < 2; ++j) {
        const float yl = j ? y1 + 1.5f * px : y0 - 1.5f * px;
        const unsigned c = HbdArgb(p->rim, 0.90f * a);
        float lx = x0 - 1.5f * px, ly = yl + HBD_J(10 + 8 * j);
        for (i = 1; i <= 6; ++i) {
            const float nx = x0 - 1.5f * px + (W + 3.0f * px) * (float)i / 6.0f, ny = yl + HBD_J(11 + 8 * j + i);
            HbdLine(s, lx, ly, nx, ny, 1.2f * px, c, c);
            lx = nx, ly = ny;
        }
        HbdLine(s, x0 - 3.5f * px, yl + 0.8f * px * (j ? -1.0f : 1.0f) + HBD_J(30 + j), x1 + 3.5f * px, yl + HBD_J(32 + j), 0.7f * px,
                HbdArgb(p->rim, 0.40f * a), HbdArgb(p->rim, 0.40f * a));
    }
    HbdLine(s, x0 - 1.5f * px + HBD_J(40), y0 - 2.5f * px, x0 - 1.5f * px + HBD_J(41), y1 + 2.5f * px, 1.2f * px, HbdArgb(p->rim, 0.90f * a),
            HbdArgb(p->rim, 0.90f * a));
    HbdLine(s, x1 + 1.5f * px + HBD_J(42), y0 - 2.5f * px, x1 + 1.5f * px + HBD_J(43), y1 + 2.5f * px, 1.2f * px, HbdArgb(p->rim, 0.90f * a),
            HbdArgb(p->rim, 0.90f * a));
    // red pencil ticks at the quarters (bosses: tenths) above the outline
    for (i = 1; i < g->nq; ++i) {
        const float xq = x0 + W * (float)i / (float)g->nq + HBD_J(50 + i), ht = (i * 2 == g->nq ? 3.5f : 2.5f) * px;
        HbdLine(s, xq, y0 - 3.0f * px, xq + 0.6f * px, y0 - 3.0f * px - ht, px, HbdArgb(p->mark, 0.80f * a), HbdArgb(p->mark, 0.80f * a));
    }
    HbdGuard(s, d, g, p, a);
    if (d->locked) HbdLock(s, g, p, a, 2, 0.0f);
    // the revive bar: violet ink on a paper strip in an ink outline
    if (g->rev) {
        const float ka = d->a * d->revA, ks = HbdSat(d->seal), kc = (1.0f - ks) * ka;
        if (ks < 1.0f) {
            const float xr = x0 + W * HbdSat(d->revFrac);
            HbdRevBack(s, g, p, kc, 0);
            HbdRect(s, x0, g->ry0, xr, g->ry1, HbdArgb(p->rev[0], 0.90f * kc), HbdArgb(p->rev[1], 0.90f * kc));
            if (d->revFrac > 0.01f) HbdLine(s, xr + HBD_J(60), g->ry0 - px, xr + HBD_J(61), g->ry1 + px, 1.2f * px, HbdArgb(p->rim, 0.90f * kc),
                                          HbdArgb(p->rim, 0.90f * kc));
        }
        HbdSeal(s, d, g, p, ks * ka, 0);
    }
#undef HBD_J
}

// ---------------------------------------------------------------- one bar: returns the triangles it added
static int HbdBar(HbdSink *s, const HbdIn *d, const HbdLook *l, float H, float now)
{
    HbdGeo g;
    const int n0 = s ? s->n : 0;
    const int look = l && l->look > HBT_STOCK && l->look < HBT_N ? l->look : HBT_STOCK;
    const HbdPal *p = &kHbdPal[look];
    float a;
    if (!s || !d || !(H > 0.0f) || !HbdFin(H) || !HbdFin(d->x) || !HbdFin(d->y) || !HbdFin(d->shown)) return 0;
    a = HbdSat(d->a) * (d->locked ? 1.0f : 0.85f);
    if (!(a > 0.004f)) return 0;
    if (!HbdFin(now)) now = 0.0f;
    HbdGeom(d, H, &g);
    switch (look) {
    case HBT_THERMAL: HbdThermal(s, d, &g, p, a); break;
    case HBT_SPIRIT: HbdSpirit(s, d, &g, p, a, now); break;
    case HBT_NV: HbdNight(s, d, &g, p, a, now, l->over, 0); break;
    case HBT_MONO: HbdNight(s, d, &g, p, a, now, l->over, 1); break;
    case HBT_IR: HbdInfra(s, d, &g, p, a, now); break;      // v3.81 V2
    case HBT_SKETCH: HbdSketch(s, d, &g, p, a, now); break;  // v3.81 V2
    default: HbdBase(s, d, &g, p, a, now); break;
    }
    return (s->n - n0) / 3;
}

#endif
