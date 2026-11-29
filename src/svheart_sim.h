// v3.61 GX361: the haunting's heart filled (Spirit Vision; svveins.inc SvvCore), the pure rules: included by svveins.inc
// and by the native test test/svheart_test.c (which also dumps the rings for tools/heart_preview.py).
//
// The user's v3.60 round (2026-11-28): "In spirit vision fill in the hole of the victims red/black aura as it is still
// hollow." v3.28 .. v3.60 drew each haunting (a victim's ghost) a heart where its tendrils start (svveins.inc SvvCore):
// a crimson corona (additive, out to 2.1 x its radius), over it an opaque BLACK disc (v3.29.1 made it opaque: "like a
// black hole"), and a thin crimson rim light at 0.74 .. 1.02. On Spirit Vision's black world and over the ghost's pale
// glowing body that black disc reads as a hole cut through the red / black aura: a red ring round nothing.
// Now ([ScreenEffects] SpiritHeartFill, hidden, default 1; 0 = v3.60): the disc is FILLED with dark red / black matter:
//  - the fill (premultiplied, opaque out to SVH_SOLID): dark crimson at its centre, a little darker toward its edge (never
//    brighter outward: no ring), mottled by slow turning black veins (SvhMottle: 0.40 .. 1, 1 at the centre), its edge
//    feathered into the corona (whose colour it reaches there) and into the tendrils (which start under it, maroon / black
//    with a crimson line);
//  - a beating glow in its middle (BLENDOP MAX, the rim light's layer): crimson, brighter with each lub-dub and gulp;
//  - no thin rim ring. The corona outside is v3.60's.
// SpiritGhost=White draws the same heart (the heart is not Blood's own), so it is filled there too; the tendrils, the
// bones' crimson aura (SvbAura, soft sprites on every bone: not hollow) and the blood stay as they are.
#ifndef SVHEART_SIM_H
#define SVHEART_SIM_H
#include <math.h>

#define SVH_FILL_K   5
#define SVH_GLOW_K   3
#define SVH_SOLID    0.88f   // the fill is opaque out to this share of the heart's radius (then feathers to 0 at 1.0)
static const float kSvhFillR[SVH_FILL_K] = { 0.0f, 0.35f, 0.65f, SVH_SOLID, 1.0f };
static const float kSvhFillRim[SVH_FILL_K] = { 0.80f, 0.76f, 0.72f, 0.70f, 0.70f };  // x the palette's rim (crimson; the edge near the corona's)
static const float kSvhFillA[SVH_FILL_K] = { 1.0f, 1.0f, 1.0f, 0.92f, 0.0f };       // x the fill's opacity
static const float kSvhGlowR[SVH_GLOW_K] = { 0.0f, 0.32f, 0.66f };
static const float kSvhGlowK[SVH_GLOW_K] = { 1.0f, 0.50f, 0.0f };
// v3.60's heart (svveins.inc SvvCore, kept for SpiritHeartFill 0 and the test's before / after)
static const float kSvhOldR[4] = { 0.0f, 0.78f, 0.93f, 1.0f };       // kRb: the black disc
static const float kSvhOldRimR[4] = { 0.74f, 0.88f, 0.96f, 1.02f };  // kRr: the rim light

static float SvhSat(float x) { return x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x; }
static int SvhFillKey(int has, int v) { return has ? v != 0 : 1; }  // [ScreenEffects] SpiritHeartFill: missing = 1
// the black veins over the fill at angle ang (rad) on ring m: 0.40 .. 1 (1 at the centre point), turning slowly
static float SvhMottle(int m, float ang, float now, float ph, float ph2)
{
    float a, b;
    if (m <= 0) return 1.0f;
    now = fmodf(now, 3600.0f);
    a = 0.5f + 0.5f * sinf(3.0f * ang + 0.55f * now + ph + 1.7f * (float)m);
    b = 0.5f + 0.5f * sinf(5.0f * ang - 0.35f * now + ph2 - 1.1f * (float)m);
    return 1.0f - 0.60f * SvhSat(1.6f * a * b);
}
// ring m of the fill: rgba (colour, opacity for SvvPre). fo = the fill's opacity (v3.29.1's FxSat(2.5 x the strength))
static void SvhFillAt(int m, float ang, float now, float ph, float ph2, const float body[3], const float rim[3], float fo,
                      float rgba[4])
{
    const float mo = SvhMottle(m, ang, now, ph, ph2);
    int j;
    if (m < 0) m = 0;
    if (m >= SVH_FILL_K) m = SVH_FILL_K - 1;
    for (j = 0; j < 3; ++j) rgba[j] = SvhSat((body[j] + kSvhFillRim[m] * rim[j]) * mo);
    rgba[3] = SvhSat(fo) * kSvhFillA[m];
}
// ring m of the beating glow (BLENDOP MAX): rgba (colour, strength: SvvAdd = colour x strength); fd = the heart's strength
static void SvhGlowAt(int m, float beat, float gulp, const float rim[3], const float core[3], float fd, float rgba[4])
{
    const float k = kSvhGlowK[m < 0 ? 0 : m >= SVH_GLOW_K ? SVH_GLOW_K - 1 : m];
    int j;
    for (j = 0; j < 3; ++j) rgba[j] = SvhSat(rim[j] * (0.30f + 0.55f * beat + 0.30f * gulp) + core[j] * 0.08f * beat);
    rgba[3] = SvhSat(fd) * k;
}
// what a point at share rn of the radius shows of the fill (its mean over the angles' veins): the premultiplied colour's
// red (the brightest channel of the crimson) and the opacity; interpolated between the rings as the rasteriser does
static void SvhFillMean(float rn, float now, float ph, float ph2, const float body[3], const float rim[3], float fo,
                        float *red, float *alpha)
{
    int m = 0, i;
    float t, r0 = 0.0f, r1 = 0.0f, a0 = 0.0f, a1 = 0.0f, q[4];
    while (m < SVH_FILL_K - 2 && rn > kSvhFillR[m + 1]) ++m;
    t = SvhSat((rn - kSvhFillR[m]) / (kSvhFillR[m + 1] - kSvhFillR[m]));
    for (i = 0; i < 48; ++i) {
        const float ang = 6.2831853f * (float)i / 48.0f;
        SvhFillAt(m, ang, now, ph, ph2, body, rim, fo, q);
        r0 += q[0] * q[3], a0 += q[3];
        SvhFillAt(m + 1, ang, now, ph, ph2, body, rim, fo, q);
        r1 += q[0] * q[3], a1 += q[3];
    }
    *red = (r0 + (r1 - r0) * t) / 48.0f;
    *alpha = (a0 + (a1 - a0) * t) / 48.0f;
}
#endif
