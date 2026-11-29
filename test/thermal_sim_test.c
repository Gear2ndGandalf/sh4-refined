// v3.59 TV359: thermal_sim.h native test (staging/v359_feedback/w3_thermal/PLAN.md): Thermal Vision's two pure parts.
// 1. Walls hide heat: when the light grid draws without a depth write (ThDepthWanted) and when this frame's depth is the
//    scene's (ThPrintDepth), every input.
// 2. The footprints: who is played (TpBodyShape: the hip bones' spacing, the dead band, the fallbacks), the three shapes
//    (TpShapeTris: sizes, Eileen's sole and heel apart, Henry's one sole, the old oval exactly as v3.17.1 drew it, the warm
//    centre and cool rim), and the mirror between the right and left prints (TpShapeToWorld).
// v3.60 TS360 (staging/v360_feedback/w3_thermal/PLAN.md): 3. each monster's prints (the five new shapes: no part over
//    another, one turning; the gait table: who leaves what, who leaves none; the limb rule: a print when a limb comes down,
//    none while it stands or shuffles; the print's place, turn and side); 4. the final boss: the Conjoined Bodies' cold parts
//    (ThColdScan over a model laid out as the game's file; --bodies <enemy_killer_last.bin> checks the real one) and its
//    soul fire's anchor (ThBodiesAnchor).
// v3.61 TS361 (staging/v361_feedback/w3_thermal/PLAN.md): 5. the print atlas (each shape's parts, size, hot middle, fade
//    levels, palette, mips, quad corners, toe-out, the bone scale); 6. the pause's closing frame (ThCopyDrawnNow).
//    --atlas <file> writes the atlas for tools\ts361_prints_mockup.py (and tools\ts362_prints_mockup.py).
// v3.62 TS362 (staging/v362_feedback/w5_thermal/PLAN.md): 8. prints behind see-through models (TpPrintShown) and their play
//    clock (TpClockRuns / TpClockStep at 30, 60 and 180 fps; the ring forgotten: TpForgetWhy).
// Build and run: test\build_thermal_test.cmd (cl /O2 x86, as build.cmd).
#define _CRT_SECURE_NO_WARNINGS  // v3.61 TS361: the messages' sprintf, the dumps' fopen
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>
#include "../src/thermal_sim.h"

static int g_fail, g_n;
static void Check(int ok, const char *what)
{
    ++g_n;
    if (!ok) {
        printf("FAIL  %s\n", what);
        ++g_fail;
    }
}

static void TestDepth(void)
{
    int k, h, l, n = 0;
    for (k = 0; k < 2; ++k)
        for (h = 0; h < 2; ++h)
            for (l = 0; l < 2; ++l)
                n += ThDepthWanted(k, h, l);
    Check(n == 1 && ThDepthWanted(1, 1, 1), "the grid keeps the depth only with the key on, the hook in and Thermal Vision's heat live");
    Check(!ThPrintDepth(0, 0, 0) && !ThPrintDepth(0, 1, 1) && !ThPrintDepth(0, 0, 1), "no hook: the depth is not known (no depth test)");
    Check(ThPrintDepth(1, 0, 0), "hook in, no grid this frame (a room without such lights): the scene's own depth");
    Check(ThPrintDepth(1, 1, 1), "hook in, the grid drew keeping the depth");
    Check(!ThPrintDepth(1, 1, 0), "hook in, the grid drew with its depth write (Thermal Vision was off at the grid): overwritten");
    Check(TH_GRID_CALL_VA == 0x4EFBDCu && TH_GRID_FN_VA == 0x433F00u && TH_GRID_FLAG_VA == 0x137F978u, "the sites");
    {   // the call's rel32 (E8 1F 43 F4 FF) leads to 0x433F00
        const unsigned rel = 0xFFF4431Fu;
        Check(TH_GRID_CALL_VA + 5u + rel == TH_GRID_FN_VA, "E8 1F 43 F4 FF at 004EFBDC calls 00433F00");
    }
    printf("depth: the grid's no-z-write rule and the prints' depth checked\n");
}

static void TestBody(void)
{
    Check(TpBodyShape(TP_HIPS_E, 1, -1, -1) == TPS_HEEL, "Eileen's 24.1 u hips: heels");
    Check(TpBodyShape(TP_HIPS_H, 1, -1, -1) == TPS_BOOT, "Henry's 36.0 u hips: boots");
    Check(TpBodyShape(TP_HIPS_E, 1, 0, TPS_BOOT) == TPS_HEEL, "a live switch to Eileen (bones win over Playable Eileen's switch)");
    Check(TpBodyShape(TP_HIPS_H, 1, 1, TPS_HEEL) == TPS_BOOT, "a live switch to Henry (bones win)");
    Check(TpBodyShape(30.0f, 1, -1, TPS_BOOT) == TPS_BOOT && TpBodyShape(30.0f, 1, -1, TPS_HEEL) == TPS_HEEL, "the dead band keeps the shape");
    Check(TpBodyShape(29.5f, 1, -1, -1) == TPS_HEEL && TpBodyShape(30.5f, 1, -1, -1) == TPS_BOOT, "the dead band's first pick: the nearer body");
    Check(TpBodyShape(TP_HIPS_TO_E, 1, -1, TPS_BOOT) == TPS_HEEL && TpBodyShape(TP_HIPS_TO_H, 1, -1, TPS_HEEL) == TPS_BOOT, "the band's edges");
    Check(TpBodyShape(0.0f, 0, 1, -1) == TPS_HEEL && TpBodyShape(0.0f, 0, 0, -1) == TPS_BOOT && TpBodyShape(0.0f, 0, -1, -1) == TPS_BOOT,
          "no bones: Playable Eileen on = heels, off / not loaded = boots");
    Check(TpBodyShape(0.0f, 0, 0, TPS_HEEL) == TPS_HEEL && TpBodyShape(0.0f, 0, 1, TPS_BOOT) == TPS_BOOT, "no bones this time: the last shape stays");
    Check(TpBodyShape(500.0f, 1, 1, -1) == TPS_HEEL && TpBodyShape(1.0f, 1, 0, -1) == TPS_BOOT, "a reading out of bounds is no reading");
    {
        float x = 0.0f;
        volatile float zero = 0.0f;
        x = zero / zero;  // NaN
        Check(TpBodyShape(x, 1, 1, -1) == TPS_HEEL, "a NaN reading is no reading");
    }
    Check(TpShapeSide(TPS_BOOT) > TpShapeSide(TPS_HEEL) && TpShapeSide(TPS_OVAL) == 10.0f, "Henry's feet farther apart; the oval as v3.17.1 (TP_SIDE 10)");
    Check(TpShapeSide(TPS_SMEAR) == 0.0f && TpShapeSide(TPS_WHEEL) > 40.0f && TpShapeSide(TPS_HAND) > 30.0f, "v3.60: the belly on the line, wheels and hands wide");
    printf("body: Henry / Eileen by the hip bones checked\n");
}

typedef struct { float a0, a1, b0, b1, kmin, kmax; int n; } Box;
static Box ShapeBox(int shape, TpPt *t)
{
    Box b = { 1e9f, -1e9f, 1e9f, -1e9f, 1e9f, -1e9f, 0 };
    int i;
    b.n = TpShapeTris(shape, t, TP_TRI_MAX);
    for (i = 0; i < 3 * b.n; ++i) {
        if (t[i].a < b.a0) b.a0 = t[i].a;
        if (t[i].a > b.a1) b.a1 = t[i].a;
        if (t[i].b < b.b0) b.b0 = t[i].b;
        if (t[i].b > b.b1) b.b1 = t[i].b;
        if (t[i].k < b.kmin) b.kmin = t[i].k;
        if (t[i].k > b.kmax) b.kmax = t[i].k;
    }
    return b;
}
// every triangle of a print turns the same way in (a, b) (a strip or a fan without folds: no two triangles overlap)
static int Orient(const TpPt *t, int n)
{
    int i, pos = 0, neg = 0;
    for (i = 0; i < n; ++i) {
        const float cr = (t[3 * i + 1].a - t[3 * i].a) * (t[3 * i + 2].b - t[3 * i].b) - (t[3 * i + 1].b - t[3 * i].b) * (t[3 * i + 2].a - t[3 * i].a);
        if (cr > 1e-6f) ++pos;
        else if (cr < -1e-6f) ++neg;
    }
    return (pos == 0) != (neg == 0);
}
// is there a shape point with a in (lo, hi)? (a gap between parts has none)
static int AnyIn(const TpPt *t, int n, float lo, float hi)
{
    int i;
    for (i = 0; i < 3 * n; ++i)
        if (t[i].a > lo && t[i].a < hi) return 1;
    return 0;
}
static void TestShapes(void)
{
    TpPt t[3 * TP_TRI_MAX];
    Box o, h, e;
    int i;
    o = ShapeBox(TPS_OVAL, t);
    Check(o.n == 12, "the oval: 12 triangles (v3.17.1's fan)");
    Check(fabsf(o.a1 - o.a0 - 42.0f) < 0.01f && fabsf(o.b1 - o.b0 - 24.0f) < 0.2f, "the oval: 42 x 24 (TP_L x TP_W)");
    for (i = 0; i < 12; ++i) {  // v3.17.1: rim s at (21 cos, 12 sin), k 0.35; centre k 1
        const float th = 6.2831853f * (float)i / 12.0f;
        Check(fabsf(t[3 * i + 1].a - 21.0f * cosf(th)) < 1e-3f && fabsf(t[3 * i + 1].b - 12.0f * sinf(th)) < 1e-3f &&
              t[3 * i].k == 1.0f && t[3 * i + 1].k == 0.35f && t[3 * i].a == 0.0f && t[3 * i].b == 0.0f, "the oval point by point as v3.17.1");
    }
    h = ShapeBox(TPS_BOOT, t);
    Check(h.n == 48 && h.n <= TP_TRI_MAX, "Henry's boot: 48 triangles (12 strips)");
    Check(h.a1 - h.a0 > 55.0f && h.a1 - h.a0 < 60.0f, "Henry's boot: 55 .. 60 u long (a 29 cm boot)");
    Check(h.b1 - h.b0 > 20.0f && h.b1 - h.b0 < 26.0f, "Henry's boot: 20 .. 26 u wide");
    Check(kTpShape[TPS_BOOT].n == 1 && kTpShape[TPS_BOOT].part[0].kind == TPP_SOLE, "Henry's boot: one sole");
    {   // the waist: the outer edge carries the sole, the inner one (the arch) is cut in: left and right prints differ
        float in = 1e9f, out = -1e9f;
        for (i = 0; i < 3 * h.n; ++i)
            if (t[i].a > -6.0f && t[i].a < 1.0f) {
                if (t[i].b < in) in = t[i].b;
                if (t[i].b > out) out = t[i].b;
            }
        Check(in > -5.0f && out > 7.5f, "Henry's boot: the arch cut in on the inner edge (left and right prints differ)");
    }
    Check(h.kmax <= 1.0f && h.kmin >= 0.15f, "Henry's boot: heat 0.15 .. 1 of the print's");
    Check(Orient(t, h.n), "Henry's boot: every triangle turns the same way (no fold, no overlap: no bright seam)");
    e = ShapeBox(TPS_HEEL, t);
    Check(e.n == 36, "Eileen's shoe: 36 triangles (7 strips + an 8-fan)");
    Check(e.a1 - e.a0 > 44.0f && e.a1 - e.a0 < 50.0f, "Eileen's shoe: 44 .. 50 u long");
    Check(e.b1 - e.b0 > 13.0f && e.b1 - e.b0 < 18.0f && e.b1 - e.b0 < h.b1 - h.b0 - 4.0f, "Eileen's shoe: narrower than Henry's boot");
    Check(!AnyIn(t, e.n, -14.7f, -5.6f), "Eileen's shoe: the sole and the heel's dot apart (a 9 u gap: they cannot overlap)");
    Check(AnyIn(t, e.n, -23.3f, -14.8f), "Eileen's shoe: the heel's dot behind the sole");
    Check(Orient(t, e.n), "Eileen's shoe: every triangle turns the same way");
    {   // the soles: stations heel to toe, the inner edge left of the outer one; the toe leans in (the big toe's side)
        int sh, ok = 1;
        for (sh = TPS_BOOT; sh <= TPS_HEEL; ++sh) {
            const TpPart *q = &kTpShape[sh].part[0];
            Check(q->nst >= 2 && q->nst <= TP_ST_MAX, "a sole's station count");
            for (i = 0; i < q->nst; ++i) {
                if (i && !(q->st[i].a > q->st[i - 1].a)) ok = 0;
                if (!(q->st[i].bi < q->st[i].bo) || !(q->st[i].k > 0.0f && q->st[i].k <= 1.0f)) ok = 0;
            }
            Check(0.5f * (q->st[q->nst - 1].bi + q->st[q->nst - 1].bo) < 0.0f, "the toe tip leans toward the walking line");
        }
        Check(ok, "the soles' stations: heel to toe, inner edge < outer edge, heat in (0, 1]");
    }
    for (i = 0; i < 3 * e.n; ++i) Check(_finite(t[i].a + t[i].b + t[i].k) && t[i].k > 0.0f, "every point finite, every heat > 0");
    Check(TpShapeTris(TPS_BOOT, t, 5) == 5, "the triangle cap holds");
    Check(TpShapeTris(99, t, TP_TRI_MAX) == 12, "an unknown shape draws the oval");
    printf("shapes: oval %d, boot %d (%.1f x %.1f u), heels %d (%.1f x %.1f u) checked\n", o.n, h.n, h.a1 - h.a0, h.b1 - h.b0, e.n,
           e.a1 - e.a0, e.b1 - e.b0);
}

static void TestMirror(void)
{
    TpPt t[3 * TP_TRI_MAX];
    const int n = TpShapeTris(TPS_HEEL, t, TP_TRI_MAX);
    const float dirs[3][2] = { { 1.0f, 0.0f }, { 0.0f, 1.0f }, { 0.6f, -0.8f } };
    int i, d, ok = 1, along = 1;
    for (d = 0; d < 3; ++d) {
        const float fx = dirs[d][0], fz = dirs[d][1];
        for (i = 0; i < 3 * n; ++i) {
            float xr, zr, xl, zl, ar, br, al, bl;
            TpShapeToWorld(&t[i], 0.0f, 0.0f, fx, fz, 1, 1.0f, &xr, &zr);
            TpShapeToWorld(&t[i], 0.0f, 0.0f, fx, fz, -1, 1.0f, &xl, &zl);
            ar = xr * fx + zr * fz, br = xr * -fz + zr * fx;  // along the walk / across it (+ = the +1 side)
            al = xl * fx + zl * fz, bl = xl * -fz + zl * fx;
            if (fabsf(ar - al) > 1e-3f || fabsf(br + bl) > 1e-3f) ok = 0;  // the mirror about the walking line
            if (fabsf(ar - t[i].a) > 1e-3f || fabsf(br - t[i].b) > 1e-3f) along = 0;  // + side: b is away from the line
        }
    }
    Check(ok, "the left print is the right one mirrored about the walking line (every walk direction)");
    Check(along, "a runs along the walk (the toe ahead), b away from the line on the +1 side");
    {   // the print's offset (TpStep: p + side x side_d x (-uz, ux)) is on the side b points to
        float x, z;
        const TpPt c = { 0.0f, 10.0f, 1.0f };
        const float px = 0.0f - 1.0f * 8.0f * -1.0f, pz = 0.0f + 0.0f * 8.0f * -1.0f;  // TpStep: walking +z, side -1, side_d 8
        TpShapeToWorld(&c, 0.0f, 0.0f, 0.0f, 1.0f, -1, 1.0f, &x, &z);
        Check(fabsf(x - 10.0f) < 1e-3f && fabsf(z) < 1e-3f && px > 0.0f && fabsf(pz) < 1e-3f,
              "b's side is the print's own side of the line (walking +z, side -1: both +x)");
    }
    {   // scale
        float x1, z1, x2, z2;
        TpShapeToWorld(&t[1], 5.0f, 7.0f, 1.0f, 0.0f, 1, 1.0f, &x1, &z1);
        TpShapeToWorld(&t[1], 5.0f, 7.0f, 1.0f, 0.0f, 1, 0.65f, &x2, &z2);
        Check(fabsf((x2 - 5.0f) - 0.65f * (x1 - 5.0f)) < 1e-3f && fabsf((z2 - 7.0f) - 0.65f * (z1 - 7.0f)) < 1e-3f, "the print's scale (the dog 0.65)");
    }
    printf("mirror: right / left prints checked\n");
}

// v3.60 TS360: no two triangles of a print cover the same point (the draw adds them: an overlap is a bright seam); samples
// on a fine grid that avoids the shapes' own coordinates (no sample on a shared edge)
static int MaxCover(const TpPt *t, int n, float *area)
{
    float a0 = 1e9f, a1 = -1e9f, b0 = 1e9f, b1 = -1e9f, x, y;
    int i, worst = 0, cov = 0;
    for (i = 0; i < 3 * n; ++i) {
        if (t[i].a < a0) a0 = t[i].a;
        if (t[i].a > a1) a1 = t[i].a;
        if (t[i].b < b0) b0 = t[i].b;
        if (t[i].b > b1) b1 = t[i].b;
    }
    for (x = a0 + 0.0137f; x < a1; x += 0.1931f)
        for (y = b0 + 0.0071f; y < b1; y += 0.1877f) {
            int c = 0;
            for (i = 0; i < n; ++i) {
                const TpPt *p = &t[3 * i];
                const float d1 = (x - p[1].a) * (p[0].b - p[1].b) - (p[0].a - p[1].a) * (y - p[1].b);
                const float d2 = (x - p[2].a) * (p[1].b - p[2].b) - (p[1].a - p[2].a) * (y - p[2].b);
                const float d3 = (x - p[0].a) * (p[2].b - p[0].b) - (p[2].a - p[0].a) * (y - p[0].b);
                const int neg = d1 < 0 || d2 < 0 || d3 < 0, pos = d1 > 0 || d2 > 0 || d3 > 0;
                if (!(neg && pos)) ++c;
            }
            if (c) ++cov;
            if (c > worst) worst = c;
        }
    *area = (float)cov * 0.1931f * 0.1877f;
    return worst;
}
static void TestNewShapes(void)
{
    TpPt t[3 * TP_TRI_MAX];
    Box b;
    int sh;
    float area;
    for (sh = 0; sh < TPS_N; ++sh) {
        char what[160];
        b = ShapeBox(sh, t);
        sprintf_s(what, sizeof what, "shape %d (%s): within TP_TRI_MAX, one turning, no triangle over another", sh, kTpsName[sh]);
        Check(b.n > 0 && b.n <= TP_TRI_MAX && TpShapeTris(sh, t, TP_TRI_MAX) == b.n && Orient(t, b.n) && MaxCover(t, b.n, &area) == 1, what);
        sprintf_s(what, sizeof what, "shape %d: heat in (0, 1], parts <= TP_PARTS_MAX", sh);
        Check(b.kmin > 0.0f && b.kmax <= 1.0f && kTpShape[sh].n >= 1 && kTpShape[sh].n <= TP_PARTS_MAX, what);
    }
    {   // the overlap test itself finds an overlap (two copies of the oval) and none in one copy
        TpPt two[2 * 3 * 12];
        const int k = TpShapeTris(TPS_OVAL, two, 12);
        memcpy(two + 3 * k, two, sizeof(TpPt) * 3 * (size_t)k);
        Check(MaxCover(two, 2 * k, &area) == 2 && MaxCover(two, k, &area) == 1 && area > 700.0f && area < 800.0f,
              "the overlap test: two ovals on one another found, one oval alone 42 x 24 x pi / 4 ~ 790 u2");
    }
    b = ShapeBox(TPS_BARE, t);
    Check(b.n == 68 && b.a1 - b.a0 > 40.0f && b.a1 - b.a0 < 48.0f && b.b1 - b.b0 > 18.0f && b.b1 - b.b0 < 26.0f,
          "a bare foot: 68 triangles, 40 .. 48 x 18 .. 26 u (Gum Head: ankle to toe 24 u in its bones)");
    Check(kTpShape[TPS_BARE].n == 6 && AnyIn(t, b.n, 19.0f, 23.0f) && kTpShape[TPS_BARE].part[0].st[9].a < kTpShape[TPS_BARE].part[1].fan.ca -
          kTpShape[TPS_BARE].part[1].fan.la, "a bare foot: five toes ahead of the ball (the big toe wholly ahead of the sole)");
    {   // the big toe on the inner side (b < 0): the largest toe pad has the smallest b
        const TpPad *big = &kTpShape[TPS_BARE].part[1].fan, *little = &kTpShape[TPS_BARE].part[5].fan;
        Check(big->cb < 0.0f && big->la > little->la && little->cb > 0.0f, "a bare foot: the big toe inside, the little toe outside");
    }
    b = ShapeBox(TPS_HAND, t);
    Check(b.n == 54 && b.a1 - b.a0 > 50.0f && b.a1 - b.a0 < 60.0f, "a hand: 54 triangles, wrist to fingertip 50 .. 60 u (x 1.3 for the Twins: ~73 u)");
    Check(kTpShape[TPS_HAND].part[5].fan.cb < -15.0f, "a hand: the thumb on the inner side, beside the palm");
    b = ShapeBox(TPS_PAW, t);
    Check(b.n == 34 && b.a1 - b.a0 > 16.0f && b.a1 - b.a0 < 22.0f && b.b1 - b.b0 > 15.0f && b.b1 - b.b0 < 21.0f, "a paw: 34 triangles, ~19 x 18 u");
    b = ShapeBox(TPS_SMEAR, t);
    Check(b.n == 12 && b.a1 - b.a0 > 50.0f && b.kmax < 0.8f, "the belly smear: long and cooler than a foot");
    b = ShapeBox(TPS_WHEEL, t);
    Check(b.n == 4 && b.a1 - b.a0 < 30.0f && b.a1 - b.a0 > 28.0f && b.b1 - b.b0 < 5.0f, "a wheel track: a strip shorter than its 30 u step (no overlap)");
    printf("shapes v3.60: bare foot, hand, paw, smear, wheel: no overlap, one turning\n");
}
static void TestGaits(void)
{
    static const int kNone[] = { 0x01, 0x02, 0x03, 0x04, 0x05, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x12 };
    const TpGait *g;
    int i, j, ok = 1;
    for (i = 0; i < (int)(sizeof kNone / sizeof kNone[0]); ++i) ok &= TpGaitOf(kNone[i]) == NULL;
    Check(ok, "flying, floating, hanging and in-the-wall types leave no prints (Hummer, ghosts, the hanging figure, Wall Men)");
    g = TpGaitOf(0x07);
    Check(g && g->shape == TPS_BARE && g->nlimb == 2 && g->bones == 37 && g->limb[0].tip == 24 && g->limb[1].tip == 20, "Gum Head: bare feet, toes 24 / 20");
    g = TpGaitOf(0x08);
    Check(g && g->shape == TPS_HAND && g->nlimb == 2 && g->limb[0].base == 16 && g->limb[1].base == 21 && g->sc > 1.0f, "Twin Victim: its hands");
    g = TpGaitOf(0x0A);
    Check(g && g->shape == TPS_PAW && g->nlimb == 4 && g->limb[0].base < 0, "Sniffer Dog: four paws, turned along the walk");
    g = TpGaitOf(0x10);
    Check(g && g->shape == TPS_BOOT && g->bones == 55, "Walter: shoes (stalker and final: the same 55 bones)");
    Check(TpGaitOf(0x09) && TpGaitOf(0x09)->shape == TPS_SMEAR && !TpGaitOf(0x09)->nlimb, "Tremer: a belly smear by the stride rule");
    Check(TpGaitOf(0x06) && TpGaitOf(0x06)->shape == TPS_WHEEL && TpGaitOf(0x06)->both, "Wheelchair: both wheels' tracks");
    Check(TpGaitBones(TpGaitOf(0x07), 37) && !TpGaitBones(TpGaitOf(0x07), 36) && !TpGaitBones(TpGaitOf(0x09), 4) && !TpGaitBones(NULL, 37),
          "the bone rule only for the table's bone count");
    for (i = 0; i < TP_GAITS; ++i)
        for (j = 0; j < kTpGait[i].nlimb; ++j)
            ok &= kTpGait[i].limb[j].tip >= 0 && kTpGait[i].limb[j].tip < kTpGait[i].bones && kTpGait[i].limb[j].base < kTpGait[i].bones;
    Check(ok, "every limb's bones inside its model");
    printf("gaits: %d types\n", TP_GAITS);
}
// a walk: the limb's tip height follows a step cycle (down half the time), the body moves on; prints counted
static int WalkPrints(float lift, float speed, float period, float secs, float minGap, float fps)
{
    TpLimbSt st;
    float t, x = 0.0f;
    int n = 0;
    memset(&st, 0, sizeof st);
    for (t = 0.0f; t < secs; t += 1.0f / fps) {
        const float ph = fmodf(t / period, 1.0f);
        const float h = ph < 0.5f ? 9.0f : 9.0f + lift * sinf((ph - 0.5f) * 6.2831853f);  // ankle 9 u up when planted
        if (ph >= 0.5f) x += speed * 2.0f / fps;  // the foot travels while it is in the air
        n += TpLimbStep(&st, h, x, 0.0f, 1.0f / fps, minGap);
    }
    return n;
}
static void TestLimb(void)
{
    const int n30 = WalkPrints(20.0f, 120.0f, 0.8f, 8.0f, 22.0f, 30.0f), n144 = WalkPrints(20.0f, 120.0f, 0.8f, 8.0f, 22.0f, 144.0f);
    Check(n30 >= 9 && n30 <= 10, "a walk of 8 s, a step each 0.8 s: one print a step (30 fps)");
    Check(n144 == n30, "the same prints at 144 fps");
    Check(WalkPrints(4.0f, 120.0f, 0.8f, 8.0f, 22.0f, 60.0f) == 0, "a shuffle (lifted 4 u, under TP_LIFT_H): no prints");
    Check(WalkPrints(20.0f, 0.0f, 0.8f, 8.0f, 22.0f, 60.0f) == 1, "stamping on the spot: one print, not one a step");
    {
        TpLimbSt st;
        memset(&st, 0, sizeof st);
        Check(!TpLimbStep(&st, 9.0f, 0, 0, 0.016f, 10.0f), "first sight: no print");
        Check(!TpLimbStep(&st, 60.0f, 0, 0, 0.016f, 10.0f) && st.lifted, "lifted");
        Check(!TpLimbStep(&st, 50.0f, 100.0f, 0, 0.016f, 10.0f), "still in the air");
        Check(TpLimbStep(&st, 10.0f, 100.0f, 0, 0.016f, 10.0f), "down again: a print");
        Check(!TpLimbStep(&st, 9.0f, 101.0f, 0, 0.016f, 10.0f), "planted: no second print");
        {
            volatile float z = 0.0f;
            Check(!TpLimbStep(&st, z / z, 0, 0, 0.016f, 10.0f), "a NaN height: nothing");
        }
    }
    {   // a print climbing: the lowest height follows a floor that rises (stairs: TP_LO_RISE)
        TpLimbSt st;
        int k, n = 0;
        memset(&st, 0, sizeof st);
        for (k = 0; k < 600; ++k) {
            const float floorUp = 0.05f * (float)k;  // 30 u over 10 s
            const float ph = fmodf((float)k / 60.0f, 1.0f);
            const float h = 9.0f - floorUp + (ph < 0.5f ? 0.0f : 18.0f * sinf((ph - 0.5f) * 6.2831853f));
            n += TpLimbStep(&st, h, (float)k * 2.0f, 0, 1.0f / 60.0f, 20.0f);
        }
        Check(n >= 8, "a slowly changing floor height: prints go on");
    }
    {   // the place: turned base -> tip, centre aTip behind the tip, the side by the walk's line
        const float tip[3] = { 10.0f, 0.0f, 30.0f }, base[3] = { 10.0f, -20.0f, 10.0f }, root[3] = { 0.0f, 0.0f, 0.0f };
        float cx, cz, fx, fz;
        int side;
        Check(TpLimbPlace(tip, base, root, 0.0f, 1.0f, 11.0f, 1.0f, &cx, &cz, &fx, &fz, &side) && fabsf(fx) < 1e-5f && fabsf(fz - 1.0f) < 1e-5f &&
              fabsf(cx - 10.0f) < 1e-4f && fabsf(cz - 19.0f) < 1e-4f, "a foot: turned heel to toe, its centre 11 u behind the toe");
        Check(side == -1, "walking +z, the limb at +x: side -1 (out = side x (-fz, fx) points to +x)");
        {   // b's side: TpShapeToWorld with that side puts b > 0 away from the line (+x)
            const TpPt c = { 0.0f, 5.0f, 1.0f };
            float x, z;
            TpShapeToWorld(&c, cx, cz, fx, fz, side, 1.0f, &x, &z);
            Check(x > cx, "the outer edge (b > 0) of a limb at +x lies at +x");
        }
        Check(TpLimbPlace(tip, NULL, root, 0.0f, 2.0f, 0.0f, 0.85f, &cx, &cz, &fx, &fz, &side) && fabsf(fz - 1.0f) < 1e-5f && cx == 10.0f,
              "a paw: turned along the walk, centred on the paw");
        Check(!TpLimbPlace(tip, NULL, root, 0.0f, 0.0f, 0.0f, 1.0f, &cx, &cz, &fx, &fz, &side), "no base, no walk: no print");
    }
    printf("limbs: %d prints in 8 s (30 fps), %d (144 fps)\n", n30, n144);
}
// a model file laid out as the game's (thermal_sim.h ThColdScan): parts with a slot and their vertices' v
static unsigned char *FakeModel(int nparts, const int *slot, const float *maxv, unsigned long *size)
{
    const unsigned long partSize = 0x200, base = 0x80;
    unsigned char *f = (unsigned char *)calloc(1, base + partSize * (unsigned long)nparts);
    int k, v;
    *(unsigned int *)f = 0xFFFF0003u;
    *(int *)(f + 0x20) = nparts;
    *(unsigned int *)(f + 0x24) = (unsigned int)base;
    for (k = 0; k < nparts; ++k) {
        unsigned char *p = f + base + partSize * (unsigned long)k;
        const unsigned long mat = 0x48, desc = mat + 0x5C, vtx = 0x40;  // vertices at (desc - 0x40) + 0x40 + 0x20
        *(unsigned int *)p = (unsigned int)partSize;
        *(unsigned int *)(p + 0x38) = 0x44;
        *(unsigned short *)(p + 0x44) = (unsigned short)slot[k];
        *(unsigned int *)(p + 0x3C) = (unsigned int)mat;
        *(int *)(p + mat + 0x10) = 1;
        *(int *)(p + desc + 4) = 2;
        *(int *)(p + desc + 8) = 64;
        *(unsigned int *)(p + desc + 0x14) = (unsigned int)vtx;
        for (v = 0; v < 2; ++v) *(float *)(p + desc - 0x40 + vtx + 0x20 + 64 * v + 0x1C) = v ? maxv[k] : 0.01f;
    }
    *size = base + partSize * (unsigned long)nparts;
    return f;
}
static void TestBoss(void)
{
    static const int slot[5] = { 0, 0, 1, 0, 2 };
    static const float maxv[5] = { 0.37f, 0.19f, 0.2f, 1.0f, 0.3f };
    unsigned long size, off[8];
    int parts, n;
    unsigned char *f = FakeModel(5, slot, maxv, &size);
    n = ThColdScan(f, size, off, 8, &parts);
    Check(parts == 5 && n == 2 && off[0] == 0x80 && off[1] == 0x280, "the cold parts: slot 0 with every v under 0.40 (ropes, hooks), not the straps, not the flesh");
    Check(ThColdScan(f, 0x100, off, 8, &parts) == 0, "a file shorter than its parts: nothing past its end");
    *(unsigned int *)f = 0;
    Check(ThColdScan(f, size, off, 8, &parts) == 0, "not a model file: none");
    free(f);
    Check(ThPartColdRule(0, 0.374f, 111) && !ThPartColdRule(0, 1.0f, 99) && !ThPartColdRule(1, 0.3f, 50) && !ThPartColdRule(0, 0.3f, 0),
          "the rule: slot 0, v < 0.40, some vertices");
    {   // the fire's anchor: bone 10 wherever the body hangs; bone 9 next; the bones' mean last
        float mats[57 * 16], p[3];
        const float node[3] = { 0.0f, 0.0f, -2000.0f };
        int i, which;
        memset(mats, 0, sizeof mats);
        for (i = 0; i < 57; ++i) mats[16 * i + 12] = 1500.0f, mats[16 * i + 13] = -800.0f, mats[16 * i + 14] = -900.0f;
        mats[16 * 10 + 13] = -900.0f;
        Check(ThBodiesAnchor(mats, 57, node, p, &which) && which == 10 && p[0] == 1500.0f && p[1] == -900.0f,
              "the Bodies' fire on bone 10, 1100+ u from its node (v3.28's 600 u window put it at the node)");
        mats[16 * 10 + 12] = 1e9f;
        Check(ThBodiesAnchor(mats, 57, node, p, &which) && which == 9, "bone 10 unusable: bone 9");
        mats[16 * 9 + 12] = 1e9f;
        Check(ThBodiesAnchor(mats, 57, node, p, &which) && which == -1 && fabsf(p[0] - 1500.0f) < 1.0f, "then the mean of its bones");
        Check(!ThBodiesAnchor(NULL, 57, node, p, &which) && !ThBodiesAnchor(mats, 8, node, p, &which), "no bones: no anchor");
    }
    Check(TH_BODIES_VA == 0x0FD0FD0u && TH_COLD_SLOT == 0 && TH_METAL_HEAT < 0.5f && TH_METAL_ALPHA < 0.5f, "the Bodies' global, the metal faintly warm");
    printf("boss: cold parts and the soul fire's anchor checked\n");
}
// v3.61 TS361 (QA 8): the print atlas. A grid sample of each shape's field over its rect (2 samples a texel), its
// connected parts above a faint heat, its extent, where it is hottest.
#define TA_G (2 * TPA_CELL)
static float g_taF[TA_G * TA_G];
static int g_taL[TA_G * TA_G];
static void TaSample(int s)
{
    const TpArt *d = &kTpArt[s];
    int x, y;
    for (y = 0; y < TA_G; ++y)
        for (x = 0; x < TA_G; ++x)
            g_taF[y * TA_G + x] = TpaField(s, d->a0 + (x + 0.5f) / TA_G * (d->a1 - d->a0), d->b0 + (y + 0.5f) / TA_G * (d->b1 - d->b0));
}
static int TaParts(float th)  // 4-connected parts of field > th (an explicit stack: no recursion)
{
    static int st[TA_G * TA_G];
    int i, n = 0;
    for (i = 0; i < TA_G * TA_G; ++i) g_taL[i] = 0;
    for (i = 0; i < TA_G * TA_G; ++i) {
        int sp = 0;
        if (g_taF[i] <= th || g_taL[i]) continue;
        g_taL[i] = ++n, st[sp++] = i;
        while (sp) {
            const int c = st[--sp], x = c % TA_G, y = c / TA_G;
            const int nb[4] = { x > 0 ? c - 1 : -1, x < TA_G - 1 ? c + 1 : -1, y > 0 ? c - TA_G : -1, y < TA_G - 1 ? c + TA_G : -1 };
            int k;
            for (k = 0; k < 4; ++k)
                if (nb[k] >= 0 && g_taF[nb[k]] > th && !g_taL[nb[k]]) g_taL[nb[k]] = n, st[sp++] = nb[k];
        }
    }
    return n;
}
static void TaExtent(int s, float th, float *len, float *wid)  // along / across (shape units) of field > th
{
    const TpArt *d = &kTpArt[s];
    int x, y, x0 = TA_G, x1 = -1, y0 = TA_G, y1 = -1;
    for (y = 0; y < TA_G; ++y)
        for (x = 0; x < TA_G; ++x)
            if (g_taF[y * TA_G + x] > th) {
                if (x < x0) x0 = x;
                if (x > x1) x1 = x;
                if (y < y0) y0 = y;
                if (y > y1) y1 = y;
            }
    *len = x1 < 0 ? 0.0f : (float)(x1 - x0 + 1) / TA_G * (d->a1 - d->a0);
    *wid = y1 < 0 ? 0.0f : (float)(y1 - y0 + 1) / TA_G * (d->b1 - d->b0);
}
static unsigned int *g_taAtlas;
static float TaV(unsigned int t) { return (float)(t >> 24) / 255.0f * TPA_VMAX; }  // a texel's V (from its alpha)
static void TestAtlas(void)
{
    static const int kParts[TPS_N] = { 1, 2, 2, 6, 8, 9, 1, 1 };  // the oval; the boot's sole + heel; Eileen's sole + heel tip;
    // the bare foot's heel-arch-ball + 5 toes; the hand's palm (its pads, the thumb's and two fingers' near joints) + 2 near
    // joints + 4 fingertips + the thumb's tip;
    // the paw's pad + 4 toes + 4 claws; the smear; the wheel's strip
    static const float kLen[TPS_N][2] = { { 40, 46 }, { 58, 68 }, { 40, 50 }, { 44, 52 }, { 52, 62 }, { 20, 30 }, { 52, 66 }, { 26, 31 } };
    static const char *const kWhat[TPS_N] = { "oval", "boot", "Eileen's shoe", "bare foot", "hand", "paw", "smear", "wheel" };
    float field[TPA_CELL * TPA_CELL];
    unsigned int *m1, *m2;
    int s, l, x, y, ok, n;
    char msg[200];
    Check(TPA_W == 256 && TPA_H == 512 && (TPA_CELL >> (TPA_MIPS - 1)) == 8, "the atlas: 256 x 512, 4 levels x 8 shapes of 64, mips down to 8-texel cells");
    for (s = 0; s < TPS_N; ++s) {
        const TpArt *d = &kTpArt[s];
        float len, wid, hot = 0.0f;
        int pad = 1, hx = 0, hy = 0;
        Check(d->n >= 1 && d->n <= TPA_PRIM_MAX && d->a1 > d->a0 && d->b1 > d->b0, "a shape's parts and rect");
        TaSample(s);
        for (y = 0; y < TA_G; ++y)
            for (x = 0; x < TA_G; ++x) {
                const float f = g_taF[y * TA_G + x];
                if ((x < 2 * TPA_PAD || y < 2 * TPA_PAD || x >= TA_G - 2 * TPA_PAD || y >= TA_G - 2 * TPA_PAD) && f > 0.0f) pad = 0;
                if (f > hot) hot = f, hx = x, hy = y;
            }
        sprintf(msg, "%s: no heat within %d texels of its cell's border (no bleeding, also in the mips)", kWhat[s], TPA_PAD);
        Check(pad, msg);
        n = TaParts(0.04f);
        sprintf(msg, "%s: %d separate part(s) (%d expected)", kWhat[s], n, kParts[s]);
        Check(n == kParts[s], msg);
        TaExtent(s, 0.04f, &len, &wid);
        sprintf(msg, "%s: %.1f u long (%.0f .. %.0f), %.1f wide", kWhat[s], len, kLen[s][0], kLen[s][1], wid);
        Check(len >= kLen[s][0] && len <= kLen[s][1] && wid > 3.0f && wid < 1.25f * len, msg);
        printf("  %-14s %d part(s), %.1f x %.1f u, hottest %.2f at a %.1f b %.1f\n", kWhat[s], n, len, wid, hot,
               d->a0 + (hx + 0.5f) / TA_G * (d->a1 - d->a0), d->b0 + (hy + 0.5f) / TA_G * (d->b1 - d->b0));
        Check(hot > 0.6f && hot <= 1.0f, "a print's hottest part");
    }
    // the hot middle: each part is hottest at its middle and 0.55 x k at its rim (a pad of the paw: centre vs near its rim)
    {
        const TpPrim *q = &kTpArt[TPS_PAW].p[0];
        const float c = TpaPrimHeat(q, q->a0, q->b0, 0.6f), r = TpaPrimHeat(q, q->a0 + q->r0 * 0.85f, q->b0, 0.6f);
        Check(fabsf(c - q->k) < 1e-4f && r < 0.75f * c && r > 0.4f * c, "a part: its middle k, cooler toward its rim");
        Check(TpaPrimHeat(q, q->a0 + q->r0 + 1.0f, q->b0, 0.6f) == 0.0f, "nothing beyond its rim's soft edge");
    }
    Check(TpaField(TPS_BOOT, 13.0f, 0.0f) > TpaField(TPS_BOOT, -10.5f, 0.0f), "the boot: no heat between the heel and the sole (the instep)");
    Check(TpaField(TPS_BOOT, -10.5f, 0.0f) == 0.0f, "the boot's instep gap");
    Check(TpaField(TPS_BARE, -2.0f, -8.0f) == 0.0f && TpaField(TPS_BARE, -2.0f, 4.5f) > 0.3f, "the bare foot: the inner arch lifts off, the outer touches");
    Check(TpaField(TPS_BARE, 19.2f, -6.8f) > TpaField(TPS_BARE, 14.4f, 10.1f), "the big toe hotter than the little toe");
    // the tread: a groove line is cooler than the sole beside it
    Check(TpaField(TPS_BOOT, 4.2f * 3.0f, 0.0f) < 0.85f * TpaField(TPS_BOOT, 4.2f * 3.5f, 0.0f), "the boot's tread grooves");
    // the fade levels: the rim goes first, the middle last; the middle cools
    g_taAtlas = (unsigned int *)malloc(sizeof(unsigned int) * TPA_W * TPA_H);
    if (!g_taAtlas) { Check(0, "memory"); return; }
    TpaBuild(g_taAtlas, field);
    ok = 1;
    for (s = 0; s < TPS_N; ++s) {
        int area[TPA_LEVELS], sub = 1;
        float vmax[TPA_LEVELS];
        for (l = 0; l < TPA_LEVELS; ++l) {
            area[l] = 0, vmax[l] = 0.0f;
            for (y = 0; y < TPA_CELL; ++y)
                for (x = 0; x < TPA_CELL; ++x) {
                    const float v = TaV(g_taAtlas[(s * TPA_CELL + y) * TPA_W + l * TPA_CELL + x]);
                    const float v0 = TaV(g_taAtlas[(s * TPA_CELL + y) * TPA_W + x]);
                    if (v > 0.01f) ++area[l];
                    if (v > vmax[l]) vmax[l] = v;
                    if (v > 0.01f && !(v0 > 0.01f)) sub = 0;
                }
        }
        for (l = 1; l < TPA_LEVELS; ++l)
            if (!(area[l] < area[l - 1]) || !(vmax[l] < vmax[l - 1])) ok = 0;
        sprintf(msg, "%s: the area at the four levels %d > %d > %d > %d (> 0), only where the fresh print was", kWhat[s], area[0], area[1],
                area[2], area[3]);
        Check(area[3] > 0 && sub && area[3] < area[0] / 2, msg);
    }
    Check(ok, "every shape: smaller and cooler at each level");
    {   // the fresh print's hottest texel orange-yellow, the last level's red / purple
        float c0[3], c3[3];
        TpaPalette(TpaFade(1.0f, 0.0f), c0);
        TpaPalette(TpaFade(1.0f, 0.75f), c3);
        Check(c0[0] > 0.99f && c0[1] > 0.45f && c0[1] < 0.8f && c0[2] < 0.15f, "a fresh print's middle: orange to yellow (the palette at 0.72)");
        Check(c3[0] > 0.3f && c3[1] < 0.1f && c3[1] < c0[1], "an old print's middle: cooled to red / purple");
        Check(TpaFade(0.30f, 0.5f) == 0.0f && TpaFade(0.30f, 0.0f) > 0.0f, "a rim (field 0.30) is gone by half the life, the middle (1.0) stays");
    }
    {   // the palette: black at 0 (adds nothing), the FXX_HEAT stops, brighter as it heats
        float c[3], lum = -1.0f;
        int k, mono = 1;
        TpaPalette(0.0f, c);
        Check(c[0] == 0.0f && c[1] == 0.0f && c[2] == 0.0f && TpaTexelOf(0.0f) == 0u, "no heat: a black texel (nothing added)");
        TpaPalette(0.64f, c);
        Check(fabsf(c[0] - 1.0f) < 1e-4f && fabsf(c[1] - 0.42f) < 1e-4f && fabsf(c[2] - 0.02f) < 1e-4f, "0.64: FXX_HEAT's orange (TP_HEAT's old colour)");
        for (k = 0; k <= 40; ++k) {
            float l2;
            TpaPalette(TPA_VMAX * (float)k / 40.0f, c);
            l2 = 0.299f * c[0] + 0.587f * c[1] + 0.114f * c[2];
            if (l2 < lum - 1e-4f) mono = 0;
            lum = l2;
        }
        Check(mono, "the palette brightens with the heat (up to a fresh print's middle)");
    }
    // the mips: a cell's border stays empty in the first two (pad 2 and 1 texels)
    m1 = (unsigned int *)malloc(sizeof(unsigned int) * TPA_W * TPA_H / 4);
    m2 = (unsigned int *)malloc(sizeof(unsigned int) * TPA_W * TPA_H / 16);
    if (m1 && m2) {
        int clean = 1;
        TpaHalve(g_taAtlas, TPA_W, TPA_H, m1);
        TpaHalve(m1, TPA_W / 2, TPA_H / 2, m2);
        for (y = 0; y < TPA_H / 4; ++y)
            for (x = 0; x < TPA_W / 4; ++x)
                if ((x % (TPA_CELL / 4) == 0 || x % (TPA_CELL / 4) == TPA_CELL / 4 - 1 || y % (TPA_CELL / 4) == 0 ||
                     y % (TPA_CELL / 4) == TPA_CELL / 4 - 1) && m2[y * (TPA_W / 4) + x])
                    clean = 0;
        Check(clean, "mip 2 (16-texel cells): every cell's border texel empty");
        {
            const unsigned int q[4] = { 0x10203040u, 0x10203040u, 0x30405060u, 0x30405060u };
            unsigned int o;
            TpaHalve(q, 2, 2, &o);
            Check(o == 0x20304050u, "a 2 x 2 block averaged per channel");
        }
    }
    free(m1);
    free(m2);
    // the levels' cross-fade
    {
        int l0, l1, l0b, l1b;
        float w0, w1, w0b, w1b, u;
        int sum = 1;
        for (u = 0.0f; u < 0.749f; u += 0.01f) {
            TpaLevelMix(u, &l0, &w0, &l1, &w1);
            if (fabsf(w0 + w1 - 1.0f) > 1e-4f || l1 != l0 + 1) sum = 0;
        }
        Check(sum, "before the last level: two neighbouring levels, weights summing to 1");
        TpaLevelMix(0.25f - 1e-5f, &l0, &w0, &l1, &w1);
        TpaLevelMix(0.25f + 1e-5f, &l0b, &w0b, &l1b, &w1b);
        Check(l1 == 1 && w1 > 0.999f && l0b == 1 && w0b > 0.999f, "no jump at a level's edge");
        TpaLevelMix(0.875f, &l0, &w0, &l1, &w1);
        Check(l0 == 3 && l1 == -1 && fabsf(w0 - 0.5f) < 1e-4f && w1 == 0.0f, "the last level fades out");
        TpaLevelMix(1.0f, &l0, &w0, &l1, &w1);
        Check(l0 == 3 && w0 == 0.0f, "gone at the end of its life");
        TpaLevelMix(0.0f, &l0, &w0, &l1, &w1);
        Check(l0 == 0 && w0 == 1.0f && w1 == 0.0f, "a fresh print: level 0 only");
    }
    {   // the quad's corners: the cell's rect, the atlas column of the level, the row of the shape
        float a, b, u, v;
        TpaCorner(TPS_PAW, 2, 0, &a, &b, &u, &v);
        Check(a == kTpArt[TPS_PAW].a0 && b == kTpArt[TPS_PAW].b0 && u == 0.5f && v == (float)TPS_PAW / TPS_N, "corner 0: (a0, b0), the cell's top left");
        TpaCorner(TPS_PAW, 2, 2, &a, &b, &u, &v);
        Check(a == kTpArt[TPS_PAW].a1 && b == kTpArt[TPS_PAW].b1 && u == 0.75f && v == (float)(TPS_PAW + 1) / TPS_N, "corner 2: (a1, b1), its bottom right");
        TpaCorner(99, 0, 1, &a, &b, &u, &v);
        Check(a == kTpArt[TPS_OVAL].a1 && v == 0.0f, "an unknown shape: the oval");
        {   // a texel's centre: the shape point the quad maps it to
            float ta, tb;
            TpaCellAB(TPS_BOOT, 0.0f, 0.0f, &ta, &tb);
            Check(fabsf(ta - (kTpArt[TPS_BOOT].a0 + 0.5f / TPA_CELL * (kTpArt[TPS_BOOT].a1 - kTpArt[TPS_BOOT].a0))) < 1e-4f, "a texel centre's place");
        }
    }
    {   // the toes turned out toward the print's side; the scale from a bone matrix
        float ox, oz;
        TpToeOut(1.0f, 0.0f, 1, TP_TOE_OUT, &ox, &oz);
        Check(fabsf(ox * ox + oz * oz - 1.0f) < 1e-4f && oz > 0.1f && oz < 0.15f, "side +1: turned 7 degrees toward +out");
        TpToeOut(1.0f, 0.0f, -1, TP_TOE_OUT, &ox, &oz);
        Check(oz < -0.1f && oz > -0.15f, "side -1: the mirror");
        Check(TpToeOutDeg(TPS_BOOT) == TP_TOE_OUT && TpToeOutDeg(TPS_BARE) == TP_TOE_OUT && TpToeOutDeg(TPS_PAW) == 0.0f && TpToeOutDeg(TPS_WHEEL) == 0.0f,
              "feet turn out; paws, hands, smears and wheels do not");
    }
    {
        float m[16];
        memset(m, 0, sizeof m);
        m[0] = m[5] = m[10] = 1.0f, m[15] = 1.0f;
        Check(fabsf(TpBoneScale(m) - 1.0f) < 1e-5f, "an unscaled bone: x1");
        m[0] = m[5] = m[10] = 1.3f;
        Check(fabsf(TpBoneScale(m) - 1.3f) < 1e-5f, "a monster drawn x1.3: its prints x1.3");
        m[0] = m[5] = m[10] = 0.01f;
        Check(TpBoneScale(m) == 1.0f, "an insane scale: the table's size");
        m[0] = (float)sqrt(-1.0);
        Check(TpBoneScale(m) == 1.0f, "a NaN: the table's size");
    }
    printf("atlas: every shape's parts, size, fade levels, palette, mips and quad checked\n");
}

// v3.61 TS361 (QA 9): the frame that closes the pause drew the frozen copy at its start; its scene pass reads END (3)
static void TestUnpause(void)
{
    Check(ThCopyDrawnNow(TH_PIC_SHOW, 5, 9), "SHOW: the copy is drawn at every frame's start");
    Check(ThCopyDrawnNow(TH_PIC_END, 9, 9), "END with the copy drawn this frame (the pause closed in it): drawn, no second filter");
    Check(!ThCopyDrawnNow(TH_PIC_END, 8, 9), "END, the copy not drawn this frame (it was already dropped): a live frame");
    Check(!ThCopyDrawnNow(0, 9, 9) && !ThCopyDrawnNow(1, 9, 9), "NONE / TAKE: live frames");
    Check(TH_PIC_SHOW == 2 && TH_PIC_END == 3, "gRenderCaptureState's SHOW 2 / END 3 (SH4Decomp include/system.h)");
    printf("unpause: the closing frame's copy rule checked\n");
}

// v3.61 TS361 (LOGCHECK_v360: all prints by stride, on a line): a stride print under the limb that is down
static void TestAnchor(void)
{
    float clear[4] = { 3.0f, 30.0f, 1.0f, 25.0f };
    int ok[4] = { 1, 1, 1, 1 };
    TpLimbDiag d;
    Check(TpPickLimb(clear, ok, 4, -1) == 2, "the lowest tip (the planted paw)");
    Check(TpPickLimb(clear, ok, 4, 2) == 0, "printed there last: the other one about as low (within 6 u)");
    clear[0] = 12.0f;
    Check(TpPickLimb(clear, ok, 4, 2) == 2, "printed there last, but no other one is down: the same limb again");
    ok[2] = 0;
    Check(TpPickLimb(clear, ok, 4, -1) == 0, "an unusable bone (far from its body) is never picked");
    ok[0] = ok[1] = ok[3] = 0;
    Check(TpPickLimb(clear, ok, 4, -1) == -1, "none usable: -1 (the v3.60 line)");
    {   // a walk: two feet, one up and one down in turn: the prints alternate and lie under the planted foot
        float c2[2];
        int o2[2] = { 1, 1 }, last = -1, k, alt = 1;
        for (k = 0; k < 8; ++k) {
            const int down = k & 1;
            int pick;
            c2[down] = 0.5f, c2[!down] = 14.0f;
            pick = TpPickLimb(c2, o2, 2, last);
            if (pick != down || (last >= 0 && pick == last)) alt = 0;
            last = pick;
        }
        Check(alt, "a walk: each stride print under the foot that is down, left / right in turn");
        c2[0] = 0.4f, c2[1] = 2.0f;  // both down (standing, a shuffle): they still alternate
        Check(TpPickLimb(c2, o2, 2, 0) == 1 && TpPickLimb(c2, o2, 2, 1) == 0, "both feet down: they alternate");
    }
    {   // the player's print ahead of the ankle by the shape's ankle place (TpLimbPlace with no base: along the walk)
        const float ank[3] = { 100.0f, 0.0f, 0.0f }, root[3] = { 100.0f, 0.0f, -10.0f };
        float cx, cz, fx, fz;
        int side;
        Check(TpLimbPlace(ank, NULL, root, 0.0f, 1.0f, TpAnkleA(TPS_BOOT), 1.0f, &cx, &cz, &fx, &fz, &side) && fabsf(cz - 16.0f) < 1e-4f &&
              fabsf(cx - 100.0f) < 1e-4f, "Henry's print 16 u ahead of his ankle bone (the ankle over the heel block's front)");
        Check(TpAnkleA(TPS_HEEL) > TpAnkleA(TPS_BOOT) && TpAnkleA(TPS_BARE) < 0.0f, "Eileen's ankle place nearer her print's middle");
        Check(TpAnkleA(TPS_BOOT) >= kTpArt[TPS_BOOT].p[3].a0 - kTpArt[TPS_BOOT].p[3].r0 &&
              TpAnkleA(TPS_BOOT) <= kTpArt[TPS_BOOT].p[3].a1 + kTpArt[TPS_BOOT].p[3].r0 && TpAnkleA(TPS_BOOT) < kTpArt[TPS_BOOT].p[2].a0,
              "the boot's ankle place over its heel block, behind its sole");
    }
    memset(&d, 0, sizeof d);
    TpDiagAdd(&d, 4.0f, 0);
    TpDiagAdd(&d, -2.0f, 0);
    TpDiagAdd(&d, 9.0f, 1);
    TpDiagAdd(&d, (float)sqrt(-1.0), 0);
    Check(d.frames == 2 && d.away == 1 && d.lo == -2.0f && d.hi == 4.0f, "the limb rule's facts: frames read, far ones, the tips' range");
    printf("anchor: the stride prints' limb pick and the limb rule's facts checked\n");
}

// v3.62 TS362 (Issues 3 and 4): prints behind see-through models; the play clock (stands in the pause and menus)
static void TestSeeClock(void)
{
    double c = TP_CLOCK_START, real = 0.0, age;
    int b, d, s, n = 0, k, ph;
    for (b = 0; b < 2; ++b)
        for (d = 0; d < 2; ++d)
            for (s = 0; s < 2; ++s) n += TpPrintShown(b, d, s);
    Check(n == 5 && TpPrintShown(0, 0, 0) && TpPrintShown(0, 1, 0), "a clear ray: always drawn (as v3.61)");
    Check(TpPrintShown(1, 1, 1), "behind collision, the scene's depth used, the key on: drawn (the depth hides it behind a drawn wall)");
    Check(!TpPrintShown(1, 0, 1), "behind collision, no scene depth this frame (no grid hook, no projection, the fallback look): hidden");
    Check(!TpPrintShown(1, 1, 0), "ThermalPrintSeeThrough=0: collision hides, as v3.61");
    // the clock: phases 0 (play) and 1 (a real-time cut-scene) run; 2 (the pause, menus) and outside the game it stands
    Check(TpClockRuns(1, 0, 0) && TpClockRuns(1, 0, 1), "play and real-time cut-scenes: the clock runs");
    Check(!TpClockRuns(1, 0, 2), "phase 2 (the pause, the map, items, Options, the examine text): it stands");
    Check(!TpClockRuns(0, 0, 0) && !TpClockRuns(1, 1, 0) && !TpClockRuns(1, 0, 3) && !TpClockRuns(1, 0, -1),
          "outside the running game, at the end of a session, an unknown phase: it stands");
    Check(TpClockStep(5.0, 0.016, 1) == 5.0 + 0.016 && TpClockStep(5.0, 0.016, 0) == 5.0, "a frame adds its time only while it runs");
    Check(TpClockStep(5.0, 3.0, 1) == 5.0 + TP_CLOCK_MAXDT, "a hitch or a load adds at most TP_CLOCK_MAXDT");
    Check(TpClockStep(5.0, -1.0, 1) == 5.0 && TpClockStep(5.0, sqrt(-1.0), 1) == 5.0 && TpClockStep(5.0, 0.0, 1) == 5.0,
          "a backwards, broken or zero step adds nothing (the clock never goes back)");
    Check(TP_CLOCK_START > 0.0, "the clock starts above 0 (t0 0 = an empty slot)");
    {   // a print made at play second 4, then a 30 s pause, then play: at 180 fps its age is 4 s of play later, as at 30 fps
        const double rates[3] = { 30.0, 60.0, 180.0 };
        int r, ok = 1;
        for (r = 0; r < 3; ++r) {
            const double dt = 1.0 / rates[r];
            double t0 = 0.0;
            c = TP_CLOCK_START, real = 0.0;
            for (k = 0; real < 38.0 - 1e-9; ++k) {
                ph = real < 8.0 || real >= 30.0 ? 0 : 2;  // play 0 .. 8 s, the pause 8 .. 30 s, play again 30 .. 38 s
                if (k == (int)(4.0 * rates[r] + 0.5)) t0 = c;  // the print, at 4 s of play
                c = TpClockStep(c, dt, TpClockRuns(1, 0, ph));
                real += dt;
            }
            age = c - t0;  // 4 s before the pause + 8 s after = 12 s of play (TP_LIFE_S: just faded out)
            if (fabs(age - 12.0) > 2.0 * dt) ok = 0;
        }
        Check(ok, "a print 4 s old when paused for 22 s is 12 s old after 8 s more play (30, 60, 180 fps alike)");
    }
    // the ring forgotten: the session left play, its end, a save applied, another stage; rooms of a stage keep it
    Check(TpForgetWhy(1, 0, 0, 5, 5) == TPF_KEEP && TpForgetWhy(1, 0, 0, 5, -1) == TPF_KEEP, "play in one stage (or the first tick): kept");
    Check(TpForgetWhy(0, 0, 0, 5, 5) == TPF_LEFT, "the title / not the running game: forgotten");
    Check(TpForgetWhy(1, 1, 0, 5, 5) == TPF_END, "Game Over, the ending's results: forgotten");
    Check(TpForgetWhy(1, 0, 1, 5, 5) == TPF_LOAD && TpForgetWhy(1, 0, 2, 5, 5) == TPF_LOAD, "a Load Game / Quick Load / Continue applied: forgotten");
    Check(TpForgetWhy(1, 0, 0, 1, 5) == TPF_STAGE, "Room 302 <-> a world (another stage): forgotten");
    Check(kTpfName[TPF_KEEP] && kTpfName[TPF_STAGE] && TPF_N == 5, "every reason has a name");
    printf("see-through and the play clock: the draw rule, the clock at 30 / 60 / 180 fps and the forget rule checked\n");
}

// --atlas <file>: the atlas' base level (TPA_W x TPA_H texels, BGRA bytes, rows top down) and <file>.txt (each shape's
// rect, each gait's shape and scale, the fade constants) for tools\ts361_prints_mockup.py
static int AtlasDump(const char *path)
{
    static unsigned int atlas[TPA_W * TPA_H];
    float field[TPA_CELL * TPA_CELL];
    char tp[600];
    FILE *f;
    int s, i;
    TpaBuild(atlas, field);
    if ((f = fopen(path, "wb")) == NULL) return 1;
    fwrite(atlas, sizeof atlas, 1, f);
    fclose(f);
    sprintf(tp, "%s.txt", path);
    if ((f = fopen(tp, "w")) == NULL) return 1;
    fprintf(f, "atlas %d %d %d %d %d\n", TPA_W, TPA_H, TPA_CELL, TPA_LEVELS, TPS_N);
    for (s = 0; s < TPS_N; ++s)
        fprintf(f, "art %d %.3f %.3f %.3f %.3f %.2f %.2f\n", s, kTpArt[s].a0, kTpArt[s].a1, kTpArt[s].b0, kTpArt[s].b1, TpToeOutDeg(s),
                TpShapeSide(s));
    for (i = 0; i < TP_GAITS; ++i) fprintf(f, "gait %d %d %.3f %.1f\n", kTpGait[i].type, kTpGait[i].shape, kTpGait[i].sc, kTpGait[i].step);
    fclose(f);
    printf("the atlas written to %s (%d x %d) and %s\n", path, TPA_W, TPA_H, tp);
    return 0;
}

// --bodies <enemy_killer_last.bin>: the real Bodies model (container entry 6): its cold parts must be parts 0 .. 10
static int Bodies(const char *path)
{
    FILE *fp = fopen(path, "rb");
    unsigned char *d;
    long len;
    unsigned int cnt, o6, o7;
    unsigned long off[TH_COLD_MAX];
    int n, parts, i;
    if (!fp) { printf("no file %s\n", path); return 2; }
    fseek(fp, 0, SEEK_END);
    len = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    d = (unsigned char *)malloc((size_t)len);
    if (!d || fread(d, 1, (size_t)len, fp) != (size_t)len) { fclose(fp); return 2; }
    fclose(fp);
    cnt = *(unsigned int *)d;
    if (cnt < 8) return 2;
    o6 = *(unsigned int *)(d + 4 + 4 * 6), o7 = *(unsigned int *)(d + 4 + 4 * 7);
    n = ThColdScan(d + o6, o7 - o6, off, TH_COLD_MAX, &parts);
    printf("Bodies (entry 6, %u bytes, %u bones): %d of %d parts cold:", o7 - o6, *(unsigned int *)(d + o6 + 0x0C), n, parts);
    for (i = 0; i < n; ++i) printf(" +%lX", off[i]);
    printf("\n");
    free(d);
    return n == 11 && parts == 103 ? 0 : 1;
}

// --dump <file>: every shape's triangles (shape a b k per point, three lines a triangle) for tools\footprint_preview.py
static int Dump(const char *path)
{
    TpPt t[3 * TP_TRI_MAX];
    FILE *f = fopen(path, "w");
    int sh, i, n;
    if (!f) return 1;
    for (sh = 0; sh < TPS_N; ++sh) {
        n = TpShapeTris(sh, t, TP_TRI_MAX);
        for (i = 0; i < 3 * n; ++i) fprintf(f, "%d %.4f %.4f %.4f\n", sh, t[i].a, t[i].b, t[i].k);
    }
    fprintf(f, "side");  // v3.60 TS360: every shape's side; then each gait (type shape scale step limbs both)
    for (sh = 0; sh < TPS_N; ++sh) fprintf(f, " %d %.2f", sh, TpShapeSide(sh));
    fprintf(f, "\n");
    for (i = 0; i < TP_GAITS; ++i)
        fprintf(f, "gait %d %d %.3f %.1f %d %d\n", kTpGait[i].type, kTpGait[i].shape, kTpGait[i].sc, kTpGait[i].step, kTpGait[i].nlimb,
                kTpGait[i].both);
    fclose(f);
    printf("dumped the shapes to %s\n", path);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 3 && !strcmp(argv[1], "--dump")) return Dump(argv[2]);
    if (argc == 3 && !strcmp(argv[1], "--bodies")) return Bodies(argv[2]);  // v3.60 TS360
    if (argc == 3 && !strcmp(argv[1], "--atlas")) return AtlasDump(argv[2]);  // v3.61 TS361
    TestDepth();
    TestBody();
    TestShapes();
    TestMirror();
    TestNewShapes();  // v3.60 TS360
    TestGaits();
    TestLimb();
    TestBoss();
    TestAtlas();  // v3.61 TS361
    TestUnpause();
    TestAnchor();
    TestSeeClock();  // v3.62 TS362
    free(g_taAtlas);
    printf("%s: %d checks, %d failed\n", g_fail ? "FAILED" : "all passed", g_n, g_fail);
    return g_fail ? 1 : 0;
}
