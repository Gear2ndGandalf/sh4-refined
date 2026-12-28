// v3.91.2 EDGE: the end of the drawn world against the sky, through the shipped FogDraw on fogdraw_test.c's software device. The user: "All
// none stock fogs of ours reveal the edge of the Water Prison world" (a bright sky, a dark end of the ground) and "It makes the edges of
// the buildings bright against a black skybox". Three places under the open sky and one in a black void, for every kind of fog, weight, some tints, the visions,
// the Darkness, five cameras. Measured across every edge between a thing and the sky beside it:
//   step: the picture's jump, for things beyond the room's w1 (fog_sim.h kFogSky): at most 4 levels of 255;
//   glow: how much more light the fog alone (a black world, a black sky) puts on the thing than on the sky, at any depth: at most 4.
// Before v3.91.2 the sky's fog stopped at the depth the entry's probe took for "the far wall" (4:1F: 1469 at her depth 485: the user's log)
#define _CRT_SECURE_NO_WARNINGS
#pragma warning(disable: 4723)  // (a ray level with the horizon: height / 0 = infinity, and Scene drops it)
// fogedge_test pic <scene file> <picture file> <kind> <density> <tint> <dark %>: one real room's view (staging\v3912in\scratch_EDGE\pics.py)
#ifndef FD_W
#define FD_W 160
#endif
#ifndef FD_SLICE
#define FD_SLICE "out/fogedge_slice.h"
#endif
#define main fogdraw_main
#include "fogdraw_test.c"
#undef main
#if !defined(SKY_B2)  // (v3.91.2, to see the dust's test fail)
#define DSK_SUNK
#include "../src/dark_sim.h"
#include "../src/dark_decal_sim.h"
#endif
#ifndef DD_AIR_FOG
#define DD_AIR_FOG 1.0f
#endif
#ifndef FOG_END_N  // (v3.91.1, to see the test fail)
#define BEFORE 1
#endif
static float g_ew[H][W];
static int g_own[H][W][3];
static int g_dust, g_air, g_dkZero;  // v3.91.3 SKY: levels of the game's drifting dust lying on every pixel; the sky was dimmed before the room
typedef struct { const char *name; unsigned stage, room; int clear; float fog[4]; float wall; } PlaceT;  // wall: what b0's probe gave for the sky
#define NPL 4  // the last: a room in a black void (w0 = w1)
static const PlaceT kPlace[NPL] = {
    { "outside the Water Prison, on the walkway", 4, 0x1F, 200, { 1000, 2080, 8, 100 }, 1469 },
    { "outside the Water Prison, at the foot", 4, 0x1F, 200, { 1000, 2080, 8, 100 }, 1469 },
    { "a roof of the Building World", 5, 3, 0, { 1000, 4000, 1, 50 }, 1273 },
    { "a platform in a void (the corridor's row)", 7, 0x20, 0, { 1, 1e9f, 0, 0 }, 1273 } };
static float GameVis(const float f[4], float w)  // the game's own fog: 1 clear .. 0 only fog (0x55E3C0)
{
    const float a = (255 - f[2]) / 255, b = (255 - f[3]) / 255, v = b - (b - a) * f[0] / (f[0] - f[1]) + (b - a) * f[0] * f[1] / (f[0] - f[1]) / w;
    return v < 0 ? 0 : v > 1 ? 1 : v;
}
static void Scene(int pl, float pitch)
{
    const PlaceT *const p = &kPlace[pl];
    int x, y, k;
    for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
        const float u = 1 - 2 * (y + 0.5f) / H, s = (2 * (x + 0.5f) / W - 1) * 0.6f * W / H, m = sinf(pitch) - u * 0.6f * cosf(pitch), fz = cosf(pitch) + u * 0.6f * sinf(pitch);
        float w = 0, c = 0, t;
#define HIT(ww, ok, col) do { t = (ww); if (t > 20 && (w == 0 || t < w) && (ok)) w = t, c = (col); } while (0)
        if (pl == 0) HIT(6400 / m, m > 0 && t * t * (s * s + fz * fz) < 13700.0f * 13700.0f * (1 + .02f * sinf(9 * atan2f(s, fz))), 60 + 20 * sinf(t * s * .004f));
        if (pl == 0) HIT(437 / m, m > 0 && t * fz < 1400 && fabsf(t * s) < 700, 70);
        if (pl == 1) HIT(437 / m, m > 0 && t * t * (s * s + fz * fz) < 14000.0f * 14000.0f, 60 + 20 * sinf(t * s * .004f));
        if (pl == 2) HIT(437 / m, m > 0 && t * fz < 1300, 50);
        if (pl == 2) HIT(3400 / fz, fz > 0 && t * s > -1500 && t * s < 500 && t * m > -600, 40 + 15 * sinf(t * s * .02f));
        if (pl == 2) HIT(7000 / fz, fz > 0 && t * s > 900 && t * s < 3500 && t * m > -1500, 60 + 15 * sinf(t * s * .02f));
        if (pl == 3) HIT(437 / m, m > 0 && t * fz < 6000 && t * s > -700 && t * s < 500, 60);        // the platform, its far end 6000 off
        if (pl == 3) HIT(500 / s, s > 0 && t * fz < 6000 && t * m > -350, 55 + 10 * sinf(t * .01f));    // the wall along it
        for (k = 0; pl == 3 && k < 5; ++k) HIT((900 + 1000 * k) / fz, fz > 0 && fabsf(t * s + 450) < 45 && t * m > -900, 40);  // its posts
        g_ew[y][x] = w;
        for (k = 0; k < 3; ++k) g_own[y][x][k] = w > 0 ? (int)(p->clear + (c - p->clear) * GameVis(p->fog, w) + .5f) : p->clear;
    }
}
// one picture into g_fb. own: the things' and the sky's own colours, 0: all black
static int g_gnd;  // v3.93.1 MIST: Custom's Ground Fog row
static void Pic(unsigned stage, unsigned room, unsigned clear, float wall, int ty, int den, int tint, int spec, float dark, float pw, float tanY, float pitch, float eyeH, int own, float p22, float p32)
{
    static FogTyBaseT b;
    static float work[FOG_NOISE_N * FOG_NOISE_N];
    static unsigned char nb[FOG_NOISE_N * FOG_NOISE_N];
    static int made;
    static FogCurveT c;
    static FogPlanT p;
    static FogGroundT g;
    static FogCplxFrameT cf;
    static FogTyLutT lut;
    static FogTyTexT tt;
    static const float kPh[3] = { 1, 2, 3 }, kW[2][2] = { { 0.2f, 0.1f }, { 0.7f, 0.4f } };
    FogLookT lk;
    float V[16], P[16], feet[3], holeW;
    int x, y, k, i, quads, lq;
    if (!made++) FogNoiseFill(FOG_NOISE_SEED, nb, work), FogTyBase(work, &b);
    if (ty == FTY_CUSTOM) { const FogWeightT wt = FogWeightPick(den); FogLookCustom(&wt, 0, 0xC0C0C0, g_gnd, 0, 0, &lk); }
    else FogLookType(ty, den, tint, stage, spec, 0.25f, 1.0f, &lk);
    Cam(pw, tanY, (float)W / H, pitch, eyeH, V, P, feet);
    FogCurveMakeW(&lk.weight, pw, 1, sinf(pitch), FogVisionK(spec, den), &c);
    if (lk.noise) {
        FogTyLut(b.hist, ty, den, spec, &lut);
        for (i = 0; i < FOG_NOISE_N * FOG_NOISE_N; ++i) g_noiseTA[i] = lut.a[b.v[i]], g_noiseTC[i] = lut.c[b.v[i]];
        FogCurvePlanN(&c, 0, lut.mean, FTY_FLAT_Y, FTY_NOISE_W, &p);
    } else FogCurvePlan(&c, 0, &p);
    FogGroundSetup(FOG_GR_LOW, V, P, feet, pw, 0, 0, &g);
    if (lk.ground) FogGroundFloor(&g, &lk.floor); else FogGroundFloor(&g, &kFogFloor[0]), g.level = 0;
    g.vx = g.vy = 0, g.vw = W, g.vh = H, g.upK = lk.up, g.upW = c.b + c.L;
    FogWaveSetup(V, P, feet, &c, den, kPh, &g.wv);
    FogTyTexMake(&g.wv, ty, kW, &tt);
    memset(&cf, 0, sizeof cf), cf.yh = 0.4f, cf.gs = 1, cf.ty = &tt, cf.gain = lk.noise ? lut.gain : 1.0f;
    for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
        g_z[y][x] = g_ew[y][x] > 0 ? p22 + p32 / g_ew[y][x] : 0;
        for (k = 0; k < 3; ++k) g_fb[y][x][k] = (own ? g_own[y][x][k] : 0) + g_dust;
    }
    holeW = FogHoleW(wall, 1, pw);
    g_fogDrkK = dark;
#ifndef BEFORE
    {
        const FogSkyT *const s = FogSkyOf(stage, room);
        memset(&g_fogEnd, 0, sizeof g_fogEnd);
        if (s) g_fogEnd.w0 = s->w0, g_fogEnd.w1 = s->w1, g_fogEnd.k = 1, g_fogEnd.dark = dark, g_fogEnd.rgb = own || g_dkZero ? clear : 0, holeW = FOG_HOLE_ALL;
#ifdef DSK_SUNK
        g_fogEnd.sunk = g_dkZero;
#endif
#ifdef FOG_END_AIR
        if (s && s->w0 < s->w1) g_fogEnd.air = (float)g_air;  // v3.93.1 MIST
#endif
#ifdef EDGE_A  // (to compare: only the sky takes every slice, the game's own fog alone under ours)
        g_fogEnd.w0 = g_fogEnd.w1, g_fogEnd.k = 0;
#endif
    }
#endif
    g_mist = 1;
    CHECK(FogDraw(&g_dev, &p, &c, &lk, NULL, NULL, holeW, pw, lk.noise ? &cf : NULL, &g, 0, &quads, &lq), "drawn");
    g_mist = 0, g_fogDrkK = 1.0f;
#ifndef BEFORE
    memset(&g_fogEnd, 0, sizeof g_fogEnd);
#endif
}
// each pixel of a thing against the same pixel with nothing there but the sky (g_fs): the largest difference (things beyond farW), or
// the most the fog makes a thing brighter than the sky (glow: any depth from 1000 on)
static int g_fs[H][W][3];
static int Edge(int glow, float farW, float *at)
{
    int x, y, k, m = 0;
    *at = 0;
    for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) if (g_ew[y][x] > (glow ? 1000.0f : farW))
        for (k = 0; k < 3; ++k) { const int d = g_fb[y][x][k] - g_fs[y][x][k], e = glow || d > 0 ? d : -d; if (e > m) m = e, *at = g_ew[y][x]; }
    return m;
}
// v3.91.3 SKY: the game's drifting dust (AmbientFxDraw 0x437D40) lies on the picture before the fog: 8 levels on a black house and on the black sky beside it.
// The shipped FogDraw over it, every kind, density and place, at each step of the Darkness: how far do house and sky end apart by the dust (with it less without
// it)? Pitch Black: x DUST_LEFT first, what dark_decal_sim.h leaves of it under a fog. v3.91.2: the "sky sinks" quad wiped it off the sky alone
#define DUST 8
#ifdef DSK_SUNK
#define DUST_LEFT DD_AIR_FOG
#else
#define DUST_LEFT 1.0f
#endif
static void DustPic(int pl, int ty, int den, float dk, int cam, int dust, float p22, float p32)
{
    static const float kPitch[5] = { -0.25f, 0.0f, 0.12f, 0.30f, 0.50f };
    g_dust = dust, g_dkZero = 1;
    Pic(kPlace[pl].stage, kPlace[pl].room, kPlace[pl].clear * 0x10101u, kPlace[pl].wall, ty, den, 0, FOGX_NONE, dk, 850, 0.6f, kPitch[cam], 437, 0, p22, p32);
    g_dust = g_dkZero = 0;
}
static void TestDust(float p22, float p32)
{
    static const float kPitch[5] = { -0.25f, 0.0f, 0.12f, 0.30f, 0.50f }, kDk[5] = { 0, .06f, .20f, .42f, .70f };
    static float z[H][W];
    static int pic[4][H][W];
    int pl, ty, den, cam, s, i, x, worst[5], sky, brt, bare;
    unsigned same = 2166136261u;
    for (pl = 0; pl < NPL; ++pl) for (ty = FTY_MIST; ty <= FTY_CUSTOM; ++ty) {
        memset(worst, 0, sizeof worst), sky = brt = bare = 0;
        for (den = 0; den < FOGW_N; ++den) for (cam = 0; cam < 5; ++cam) for (s = 0; s < 5; ++s) {
            const int d = (int)(DUST * (1 - (1 - DUST_LEFT) * (1 - kDk[s])) + .5f);  // (dark_decal_sim.h DdAir)
            if (s ? den != 1 || cam != 1 : cam != 1 && cam != 3) continue;
            for (i = 0; i < 4; ++i) {  // things with dust, sky with dust, things, sky
                Scene(pl, kPitch[cam]);
                if (i & 1) memset(g_ew, 0, sizeof g_ew);
                DustPic(pl, ty, den, kDk[s], cam, i < 2 ? d : 0, p22, p32);
                for (x = 0; x < W * H; ++x) pic[i][0][x] = (&g_fb[0][0][0])[3 * x];
            }
            Scene(pl, kPitch[cam]), memcpy(z, g_ew, sizeof z);
            for (x = 0; x < W * H; ++x) if ((&z[0][0])[x] > 300) {
                const int a = pic[0][0][x] - pic[2][0][x], b = pic[1][0][x] - pic[3][0][x], e = abs(a - b);
                worst[s] = e > worst[s] ? e : worst[s];
                if (!s) brt = max(brt, pic[0][0][x]), sky = max(sky, pic[1][0][x]), bare = max(bare, pic[3][0][x]);
            }
        }
        // the Darkness off: one number over every picture, to compare with v3.91.2's (NOTES_SKY.md)
        for (den = 0; den < FOGW_N; ++den) {
            Scene(pl, 0), Pic(kPlace[pl].stage, kPlace[pl].room, kPlace[pl].clear * 0x10101u, kPlace[pl].wall, ty, den, 0, FOGX_NONE, 1.0f, 850, 0.6f, 0, 437, 1, p22, p32);
            for (x = 0; x < W * H * 3; ++x) same = (same ^ (unsigned)(&g_fb[0][0][0])[x]) * 16777619u;
        }
        printf("%-42s %-12s dust on a thing against the sky: Pitch Black %d levels (thing at most %d, sky %d); Ultra %d, High %d, Medium %d, Low %d\n", kPlace[pl].name, kFtyName[ty], worst[0], brt, sky, worst[1], worst[2], worst[3], worst[4]);
        CHECK(!bare, "%s, %s: in Pitch Black nothing but black where nothing is drawn: %d", kPlace[pl].name, kFtyName[ty], bare);
        CHECK(worst[0] <= 2, "%s, %s: in Pitch Black the dust shows a thing before the sky: %d levels", kPlace[pl].name, kFtyName[ty], worst[0]);
        CHECK(worst[1] <= 3 && worst[2] <= 4, "%s, %s: the same at Ultra and High: %d, %d levels", kPlace[pl].name, kFtyName[ty], worst[1], worst[2]);
    }
    printf("with the Darkness off: %08X\n", same);
}
static void TestEdges(float p22, float p32)
{
    static const float kPitch[5] = { -0.25f, 0.0f, 0.12f, 0.30f, 0.50f };
    static float z[H][W];
    static int own[H][W][3];
    int pl, ty, den, v, cam;
    for (pl = 0; pl < NPL; ++pl) for (ty = FTY_MIST; ty <= FTY_CUSTOM; ++ty) {
        int worst = 0, glow = 0, dW = 0, dG = 0, line = 0;
        for (den = 0; den < FOGW_N; ++den) for (v = 0; v < 7; ++v) for (cam = 0; cam < 5; ++cam) {
            // v: By Type, World, White, Black; Darkness .5; Pitch Black .06; a vision (Night, Thermal, Spirit, Infrared by turns)
            const int tint = v == 1 ? FTT_WORLD : v == 2 ? 1 + FOGC_WHITE : v == 3 ? 1 + FOGC_BLACK : 0, spec = v == 6 ? 1 + (den + cam) % 4 : FOGX_NONE;
            const float dark = v == 4 ? 0.5f : v == 5 ? 0.06f : 1.0f, farW = pl == 3 ? 1e9f : pl == 2 ? 5000.0f : 9000.0f;  // (pl 3: nothing may fade, so no end of the world)
            float at;
            int s, x;
            if (v ? cam != (den + v) % 5 || (v + den + ty) % 3 : (cam + den + ty) % 5 > 2) continue;
            Scene(pl, kPitch[cam]);
            memcpy(z, g_ew, sizeof z), memcpy(own, g_own, sizeof own), memset(g_ew, 0, sizeof g_ew);
            for (x = 0; x < W * H * 3; ++x) (&g_own[0][0][0])[x] = kPlace[pl].clear;
            Pic(kPlace[pl].stage, kPlace[pl].room, kPlace[pl].clear * 0x10101u, kPlace[pl].wall, ty, den, tint, spec, dark, 850, 0.6f, kPitch[cam], 437, 1, p22, p32);
            memcpy(g_fs, g_fb, sizeof g_fs), memcpy(g_ew, z, sizeof z), memcpy(g_own, own, sizeof own);
            Pic(kPlace[pl].stage, kPlace[pl].room, kPlace[pl].clear * 0x10101u, kPlace[pl].wall, ty, den, tint, spec, dark, 850, 0.6f, kPitch[cam], 437, 1, p22, p32);
            s = Edge(0, farW, &at);
            if (s > worst) worst = s, dW = den;
            if (ty == FTY_LOW && !v)  // the layer's own end in front of the sky: no line at the horizon
                for (x = W * 3 * 2; x < W * 3 * (H - 2); ++x) { const int d = abs((&g_fs[0][0][0])[x] - (&g_fs[0][0][0])[x - W * 3]); line = d > line ? d : line; }
            CHECK(s <= 4, "%s, %s %s, look %d, camera %d: %d levels between the end of the world (view depth %.0f) and the sky there", kPlace[pl].name, kFtyName[ty], kFogWName[den], v, cam, s, at);
            if (pl < 2) continue;
            Pic(kPlace[pl].stage, kPlace[pl].room, 0, kPlace[pl].wall, ty, den, tint, spec, dark, 850, 0.6f, kPitch[cam], 437, 0, p22, p32);
            s = Edge(1, farW, &at);
            if (s > glow) glow = s, dG = den;
#ifndef BEFORE
            if (pl == 3) {  // a room in a void: every wall, floor and post is what it was without the table's row (its stage's room 1), to the bit
                int n = 0;
                memcpy(g_fs, g_fb, sizeof g_fs);
                Pic(kPlace[pl].stage, 1, 0, kPlace[pl].wall, ty, den, tint, spec, dark, 850, 0.6f, kPitch[cam], 437, 0, p22, p32);
                for (x = 0; x < W * H * 3; ++x) n += (&g_ew[0][0])[x / 3] > 0 && (&g_fs[0][0][0])[x] != (&g_fb[0][0][0])[x];
                CHECK(!n, "%s, %s %s, look %d, camera %d: %d values of its things changed", kPlace[pl].name, kFtyName[ty], kFogWName[den], v, cam, n);
            }
#endif
            CHECK(s <= 4, "%s, %s %s, look %d, camera %d: the fog makes a thing at view depth %.0f %d levels brighter than the black sky there", kPlace[pl].name, kFtyName[ty], kFogWName[den], v, cam, at, s);
        }
        if (ty == FTY_LOW && pl < 3) {
            printf("%-42s Low Mist's layer in front of the sky: the steepest %d levels from a row to the next of %d\n", kPlace[pl].name, line, H);
            CHECK(line <= 2700 / H, "%s: Low Mist ends in a line at the horizon: %d levels", kPlace[pl].name, line);
        }
        printf("%-42s %-12s the end of the world against the sky: %3d levels (%s); the fog's light on a thing over the sky's: %3d (%s)\n", kPlace[pl].name, kFtyName[ty], worst, kFogWName[dW], glow, kFogWName[dG]);
    }
}
#ifndef BEFORE
static void TestRooms(void)
{
    unsigned st, rm, n = 0;
    int i;
    float w, was = 0;
    unsigned char b;
    for (st = 0; st < 16; ++st) for (rm = 0; rm < 64; ++rm) n += FogSkyOf(st, rm) != NULL;
    CHECK(n == sizeof kFogSky / sizeof kFogSky[0] && FogSkyOf(4, 0x1F) && FogSkyOf(5, 1) && FogSkyOf(7, 0x20) && FogSkyOf(11, 3) && !FogSkyOf(4, 0x15) && !FogSkyOf(2, 0x11), "the rooms under the open sky: %u", n);
    for (n = 0, st = 2; st <= 3; ++st) for (rm = 0; rm < 64; ++rm) n += FogSkyOf(st, rm) != NULL;
    CHECK(!n, "v3.100.0 TWEAK: no room of the Subway or the Forest is in the table: %u", n);
    memset(&g_fogEnd, 0, sizeof g_fogEnd);
    for (w = 30; w < 1e6f; w *= 1.07f) { const float iw = 1 / w, r = FogEndIw(iw); CHECK(!memcmp(&iw, &r, 4), "a closed room: a slice stands where it stood, to the bit (%.0f)", w); }
    g_fogEnd.w0 = 2500, g_fogEnd.w1 = 5000, g_fogEnd.k = 1;
    for (w = 30; w < 1e8f; w *= 1.07f) { const float r = 1 / FogEndIw(1 / w); CHECK(r > was && r <= 5000.5f && (w > 2500 || r > .9999f * w), "slices keep their order and end at w1 (%.0f -> %.0f)", w, r); was = r * .99999f; }
    { double keep = 1; for (i = 0; i < FOG_END_N; ++i) w = FogEndLayer(i, &b), keep *= 1 - b / 255.0; CHECK(w == 5000.0f && b == 255 && keep == 0, "at w1 nothing of the thing is left"); }
    g_fogEnd.w0 = g_fogEnd.w1 = 6500, g_fogEnd.k = 1;
    for (w = 30; w < 1e6f; w *= 1.07f) { const float iw = 1 / w, r = FogEndIw(iw); CHECK(!memcmp(&iw, &r, 4) && FogEndMist(w, 300) == 1.0f, "a room in a void: a slice stands where it stood, to the bit (%.0f)", w); }
    memset(&g_fogEnd, 0, sizeof g_fogEnd);
}
#endif
#ifndef BEFORE
// v3.91.2 JOIN: Low Mist with the room's own map in front of the sky or a void. A floor with a low wall all round it (a roof with its parapet, a platform): the mist lies on
// the floor, and over the wall there is the plain sky: no band of mist behind the wall (one level walled floor was "a plane without end"), no line, no dark rim
static void TestMistEnd(float p22, float p32)
{
    static const struct { unsigned stage, room; const char *name; } kR[2] = { { 5, 3, "a roof under a black sky" }, { 11, 0x03, "a platform in a void" } };
    static const float kPitch[3] = { -0.2f, 0.0f, 0.2f };  // (up)
    static float out[H][W];  // how high over the floor a ray leaves the place
    int r, i, den, x, y, k;
    g_stC.n = 0, CmQuad(&g_stC, -700, -1500, 700, 3000, 0, 0);
    CmWall(&g_stC, -700, -1500, -700, 3000, -210, 0), CmWall(&g_stC, 700, -1500, 700, 3000, -210, 0), CmWall(&g_stC, -700, -1500, 700, -1500, -210, 0), CmWall(&g_stC, -700, 3000, 700, 3000, -210, 0);
    g_mColl = (DWORD)(size_t)CmFile(&g_stC), g_stSkip = 0;
    for (r = 0; r < 2; ++r) for (den = 0; den < FOGW_N; ++den) for (i = 0; i < 3; ++i) {
        const FogSkyT *const s = FogSkyOf(kR[r].stage, kR[r].room);
        int sky, most = 0, least = 999, nv = 0, fl = 999, nf = 0;
        LeCam(430, kPitch[i]);
        for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
            const float a = (2 * (x + 0.5f) / W - 1) * ST_TAN * W / H, c = (2 * (y + 0.5f) / H - 1) * ST_TAN;
            float d[3], t = 1e9f, q;
            for (k = 0; k < 3; ++k) d[k] = a * g_stR[0][k] + c * g_stR[1][k] + g_stR[2][k];
            q = ((d[0] > 0 ? 700 : -700) - g_stE[0]) / d[0], t = q < t ? q : t, q = (3000 - g_stE[2]) / d[2], t = q > 0 && q < t ? q : t;  // where it leaves over the walls
            q = g_stE[1] + t * d[1], g_stCol[y][x] = 0;
            out[y][x] = -q, g_stW[y][x] = q >= 0 ? -g_stE[1] / d[1] : q > -210 ? t : 1e9f;
        }
        memset(&g_fogEnd, 0, sizeof g_fogEnd), g_fogEnd.w0 = s->w0, g_fogEnd.w1 = s->w1, g_fogEnd.k = g_fogEnd.dark = 1;
        g_mStage = kR[r].stage, g_mRoom = kR[r].room, g_mRoomN = 0;
        CHECK(StFrame(FTY_LOW, den, 0, 300, 0.02f, 0, p22, p32), "drawn");
        g_mRoomN = 100, g_mStage = 3, g_mRoom = 1;
        for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
            if (g_stW[y][x] > 1e8f && out[y][x] < g_stG.fl.H) continue;  // (through the mist over the floor itself)
            if (g_stW[y][x] > 1e8f) most = max(most, g_fb[y][x][0]), least = min(least, g_fb[y][x][0]), ++nv;
            else if (g_stE[1] + g_stW[y][x] * (g_stR[1][1] * ((2 * (y + 0.5f) / H - 1) * ST_TAN) + g_stR[2][1]) > -2 && g_stW[y][x] > 1500 && g_stW[y][x] < 2600) fl = min(fl, g_fb[y][x][0]), ++nf;
        }
        sky = g_fb[0][W / 2][0];
        CHECK(nv > 50 && nf > 50, "the view shows both (%d, %d)", nv, nf);
        printf("%-26s Low Mist %-6s pitch %.2f: over the wall %d .. %d (the sky %d), the floor far off at least %d\n", kR[r].name, kFogWName[den], kPitch[i], least, most, sky, fl);
        CHECK(most <= sky + 10, "%s, %s: a band of mist hangs over the void: %d levels over the sky's own %d", kR[r].name, kFogWName[den], most - sky, sky);
        CHECK(least >= sky - 3, "%s, %s: a dark line or rim in the sky: %d levels under its own %d", kR[r].name, kFogWName[den], sky - least, sky);
        CHECK(fl > sky + 40, "%s, %s: the floor keeps its mist (%d)", kR[r].name, kFogWName[den], fl);
    }
    memset(&g_fogEnd, 0, sizeof g_fogEnd), g_mColl = 0;
}
#endif
#ifndef BEFORE
// v3.93.1 MIST: a roof 639 over her, seen from the side, the eye from 150 to 900 over her feet: its mist stands as one band over its edge at every height, whole along
// it, and the band changes by little from one eye height to the next (v3.93.0: gone from 350 under the roof on)
static void TestBelow(float p22, float p32)
{
    static int peak[W];
    float was = -1, least = 1e9f, step = 0, gap = 1;
    int h, x, y, k;
    g_stC.n = 0, CmQuad(&g_stC, -480, 1600, 480, 2850, -639, -639);  // (4:1F: she stands on a stair, the roof is the only floor)
    g_mColl = (DWORD)(size_t)CmFile(&g_stC), g_stSkip = 0, g_mStage = 5, g_mRoom = 3, g_mRoomN = 0;
    for (h = 150; h <= 900; h += 25) {
        const float e[3] = { -1100, -(float)h, -430 }, a[3] = { 0, -639, 1600 };
        float all = 0, sum = 0, lo = 1e9f, hi = 0;
        int n = 0;
        StCam(e, a), memset(peak, -1, sizeof peak);
        for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
            const float s = (2 * (x + 0.5f) / W - 1) * ST_TAN * W / H, c = (2 * (y + 0.5f) / H - 1) * ST_TAN;
            static const float b[6] = { -480, -639, 1600, 480, 0, 2850 };
            float d[3], t0 = 1, t1 = 1e9f, w = 1e9f;
            for (k = 0; k < 3; ++k) d[k] = s * g_stR[0][k] + c * g_stR[1][k] + g_stR[2][k];
            for (k = 0; k < 3; ++k) { const float q = fabsf(d[k]) < 1e-6f ? 1e-6f : d[k], u = (b[k] - e[k]) / q, v = (b[3 + k] - e[k]) / q; t0 = max(t0, min(u, v)), t1 = min(t1, max(u, v)); }
            if (d[1] > 0 && fabsf(e[0] - e[1] / d[1] * d[0]) < 700 && e[2] - e[1] / d[1] * d[2] < 1400) w = -e[1] / d[1];
            if (t0 < t1 && t0 < w) w = t0;
            g_stCol[y][x] = 0, g_stW[y][x] = w;
        }
        memset(&g_fogEnd, 0, sizeof g_fogEnd), g_fogEnd.w0 = 2500, g_fogEnd.w1 = 5000, g_fogEnd.k = g_fogEnd.dark = 1;
        CHECK(StFrame(FTY_LOW, 0, 0, 300, 0.02f, 0, p22, p32), "drawn");
        g_mRoomN = 100;
        for (x = 0; x < W; ++x) {  // the columns with the roof's front edge in them
            const float s = (2 * (x + 0.5f) / W - 1) * ST_TAN * W / H, dx = s * g_stR[0][0] + g_stR[2][0], dz = s * g_stR[0][2] + g_stR[2][2], at = e[0] + (1600 - e[2]) / dz * dx;
            int m = 0;
            if (at < -300 || at > 400) continue;
            for (y = 0; y < H; ++y) if (g_stW[y][x] > 1e8f) m = max(m, g_fb[y][x][0]), all += (float)(g_fb[y][x][0] - g_fb[0][x][0]) / (float)H;
            m -= g_fb[0][x][0], peak[x] = m, sum += m, ++n, lo = min(lo, m), hi = max(hi, m);
        }
        CHECK(n > 10, "the edge is in the picture (%d columns)", n);
        sum /= n, all /= n, least = min(least, all), step = was >= 0 ? max(step, fabsf(all - was)) : step, was = all, gap = min(gap, hi > 0 ? lo / hi : 0);  // all: the band's light down a column, a mean over its height
        if (getenv("SAY")) printf("  eye %d: all %.2f, brightest %.0f (%.0f .. %.0f)\n", h, all, sum, lo, hi);
        CHECK(sum >= 40 && all >= 1.5f, "the eye %d over her feet: the roof's mist is gone (%.0f levels over the sky, %.2f in all)", h, sum, all);
        CHECK(hi > 0 && lo >= 0.3f * hi, "the eye %d over her feet: the band is in pieces (%.0f .. %.0f)", h, lo, hi);
    }
    printf("a roof's mist from below, the eye 150 .. 900 over her feet: at least %.2f, the largest step between two heights %.2f, the thinnest place %.0f %% of the thickest\n", least, step, 100 * gap);
    CHECK(step <= 3, "the band jumps as the camera rises: %.2f", step);  // (v3.93.0: 11.4)
    memset(&g_fogEnd, 0, sizeof g_fogEnd), g_mColl = 0;
}
// v3.93.1 MIST: the end of the water with the game's motes in the air (before a bright sky they darken it, in the Darkness and before a black sky they light it):
// each far thing against the same pixel with nothing but the sky there, every kind, weight, tint, vision and step of the Darkness: 2 levels at most
static void TestWater(float p22, float p32)
{
    static const float kPitch[3] = { -0.15f, 0.05f, 0.25f }, kDk[5] = { 1, .70f, .42f, .20f, .06f };
    static const int kAir[5] = { -9, -6, 3, 5, 7 }, kTint[5] = { 0, FTT_WORLD, 1 + FOGC_WHITE, 1 + FOGC_BLACK, 8 };
    static float z[H][W];
    static int own[H][W][3];
    int pl, ty, den, s, cam, x, v;
    for (pl = 0; pl < 3; ++pl) for (ty = FTY_MIST; ty <= FTY_CUSTOM; ++ty) {
        int worst = 0;
        for (den = 0; den < FOGW_N; ++den) for (s = 0; s < 5; ++s) for (v = 0; v < 5; ++v) {
            const int spec = v == 4 && !s ? 1 + den % 4 : FOGX_NONE;  // (a third of them, every pair in turn)
            float at;
            int e;
            if ((den + s + v + ty) % 5) continue;  // (every pair of them in turn)
            cam = (den + 2 * s) % 3, g_gnd = ty == FTY_CUSTOM ? (den + v) % FOG_GR_N : 0;
            Scene(pl, kPitch[cam]);
            for (x = 0; x < W * H * 3; ++x) (&g_own[0][0][0])[x] = (&g_ew[0][0])[x / 3] > 0 ? (&g_own[0][0][0])[x] : (int)(kPlace[pl].clear * kDk[s] + .5f);  // (dark_sky.inc: the sky is dimmed before the room)
            memcpy(z, g_ew, sizeof z), memcpy(own, g_own, sizeof own), memset(g_ew, 0, sizeof g_ew);
            for (x = 0; x < W * H * 3; ++x) (&g_own[0][0][0])[x] = (int)(kPlace[pl].clear * kDk[s] + .5f);
            g_dkZero = s > 0, g_dust = pl == 2 ? 5 : kAir[s], g_air = 1;
            Pic(kPlace[pl].stage, kPlace[pl].room, kPlace[pl].clear * 0x10101u, kPlace[pl].wall, ty, den, kTint[v], spec, kDk[s], 850, 0.6f, kPitch[cam], 437, 1, p22, p32);
            memcpy(g_fs, g_fb, sizeof g_fs), memcpy(g_ew, z, sizeof z), memcpy(g_own, own, sizeof own);
            Pic(kPlace[pl].stage, kPlace[pl].room, kPlace[pl].clear * 0x10101u, kPlace[pl].wall, ty, den, kTint[v], spec, kDk[s], 850, 0.6f, kPitch[cam], 437, 1, p22, p32);
            g_dkZero = g_dust = g_air = g_gnd = 0;
            e = Edge(0, pl == 2 ? 5000.0f : 9000.0f, &at), worst = max(worst, e);
            CHECK(e <= 2, "%s, %s %s, tint %d, Darkness %.2f: with the motes in the air the far end (view depth %.0f) stands %d levels from the sky", kPlace[pl].name, kFtyName[ty], kFogWName[den], kTint[v], kDk[s], at, e);
        }
        printf("%-42s %-12s motes in the air: the end of the world against the sky: %d levels\n", kPlace[pl].name, kFtyName[ty], worst);
    }
}
#endif
#ifndef BEFORE
// v3.95.1 MIST: the user's black strips (2:10 .. 2:12, 2:E): a corridor whose end wall leaves a gap on both sides, nothing behind it: no pixel with depth. The mist over the
// corridor's floor stands before the gap as before the wall beside it: at the wall's two edges, row by row, over the floor's end. In a room of kFogSky and in one without a row
static void TestGap(float p22, float p32)
{
    static const struct { unsigned stage, room; float wall; const char *name; } kR[3] = { { 2, 0x10, 2130, "2:10" }, { 2, 0x0E, 2130, "2:E" }, { 6, 0x0B, 2200, "6:B" } };
    int r, den, i, x, y, k, real;
    g_stC.n = 0, CmQuad(&g_stC, -300, -1500, 300, 1700, 0, 0);
    CmWall(&g_stC, -300, -1500, -300, 1700, -500, 0), CmWall(&g_stC, 300, -1500, 300, 1700, -500, 0), CmWall(&g_stC, -300, 1700, 300, 1700, -500, 0);
    g_mColl = (DWORD)(size_t)CmFile(&g_stC), g_stSkip = 0;
    for (r = 0; r < 3; ++r) for (i = 0; i < 3; ++i) for (den = 0; den < FOGW_N; ++den) for (real = 0; real < 2; ++real) {  // (real: its own colour; else white)
        const FogSkyT *const s = FogSkyOf(kR[r].stage, kR[r].room);
        const float e[3] = { -60.0f + 60 * i, i == 1 ? -420.0f : -260.0f, -430 }, a[3] = { 0, 0, 1700 };
        int most = 0, n = 0, mist = 0, sum = 0, q, c, lo[3], hi[3];
        StCam(e, a);
        for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) {
            const float u = (2 * (x + 0.5f) / W - 1) * ST_TAN * W / H, v = (2 * (y + 0.5f) / H - 1) * ST_TAN;
            float d[3], t = 1e9f, q;
            for (k = 0; k < 3; ++k) d[k] = u * g_stR[0][k] + v * g_stR[1][k] + g_stR[2][k];
            q = ((d[0] > 0 ? 300 : -300) - e[0]) / d[0], t = q > 0 ? q : t, q = d[1] > 0 ? -e[1] / d[1] : 1e9f, t = q < t ? q : t, q = (1700 - e[2]) / d[2];
            if (q > 0 && q < t) t = fabsf(e[0] + q * d[0]) < 110 ? q : 1e9f;
            g_stCol[y][x] = 0, g_stW[y][x] = t;
        }
        memset(&g_fogEnd, 0, sizeof g_fogEnd);
        if (s) g_fogEnd.w0 = s->w0, g_fogEnd.w1 = s->w1, g_fogEnd.k = g_fogEnd.dark = 1;
#ifdef FFD_BED
        g_fogEnd.hole = 1;
#endif
        g_stHoleW = s ? FOG_HOLE_ALL : kR[r].wall, g_mStage = kR[r].stage, g_mRoom = kR[r].room, g_mRoomN = 0;
        CHECK(StFrame(FTY_LOW, den, 0, 300, 0.02f, real, p22, p32), "drawn");
        g_mRoomN = 100, g_mStage = 3, g_mRoom = 1, g_stHoleW = FOG_HOLE_ALL;
        for (y = 0; y < H; ++y) for (x = 1; x < W; ++x) {
            const int g0 = g_stW[y][x - 1] > 1e8f, g1 = g_stW[y][x] > 1e8f;
            const float w = g_stW[y][g0 ? x : x - 1], z = e[2] + w * (((2 * (x + 0.5f) / W - 1) * ST_TAN * W / H) * g_stR[0][2] + ((2 * (y + 0.5f) / H - 1) * ST_TAN) * g_stR[1][2] + g_stR[2][2]);
            if (g0 == g1 || fabsf(z - 1700) > 25) continue;  // (the end wall's own edge, not the corridor's nearer sides)
            q = g_fb[y][g0 ? x - 1 : x][0], c = g_fb[y][g0 ? x : x - 1][0], sum += abs(q - c);
            for (k = -1; k < 2; ++k) if (y + k >= 0 && y + k < H) lo[k + 1] = hi[k + 1] = g_fb[y + k][g0 ? x : x - 1][0]; else lo[k + 1] = hi[k + 1] = c;  // (the wall a row higher and lower: the mist's steep upper edge)
            k = max(q - max(max(hi[0], hi[1]), hi[2]), min(min(lo[0], lo[1]), lo[2]) - q);
            most = max(most, k), mist = max(mist, g_fb[y][g0 ? x : x - 1][0]), ++n;
        }
        CHECK(n > 10 && mist > (real ? 12 : 40), "the gaps and the mist are in the picture (%d, %d)", n, mist);
        printf("%-5s Low Mist %-6s view %d %-5s: the wall's edge to the gap beside it: %.1f levels in the mean, at most %d past the wall's own rows there (the wall at most %d)\n", kR[r].name, kFogWName[den], i, real ? "real" : "white", (float)sum / (n ? n : 1), most, mist);
        CHECK(sum <= 3 * n && most <= 3, "%s, %s, view %d: a strip beside the wall, %.1f levels in the mean, at most %d", kR[r].name, kFogWName[den], i, (float)sum / (n ? n : 1), most);
    }
    memset(&g_fogEnd, 0, sizeof g_fogEnd), g_mColl = 0;
}
#endif
int main(int argc, char **argv)
{
    static float work[FOG_NOISE_N * FOG_NOISE_N];
    const float n = 10.0f, f = 60000.0f, p22 = -n / (f - n), p32 = n * f / (f - n);
    g_vt[SPV_DRAWUP] = (void *)DDrawUP, g_vt[SPV_SETVS] = (void *)DSetVS, g_vt[SPV_SETTEX] = (void *)DSetTex, g_vt[SPV_SETTSS] = (void *)DSetTSS, g_vt[50] = (void *)DSetRS;
    g_proj_[10] = p22, g_proj_[14] = p32;
    FogNoiseFill(FOG_NOISE_SEED, g_noiseA, work);
    if (argc == 8 && !strcmp(argv[1], "pic")) {  // floats: stage room clear wall pw tan pitch eyeH, W x H view depths (0: the sky), W x H x 3 bytes r g b
        static unsigned char q[H][W][3];
        float h[8];
        FILE *fi = fopen(argv[2], "rb");
        int x, y, k;
        if (!fi || fread(h, 4, 8, fi) != 8 || fread(g_ew, 4, W * H, fi) != W * H || fread(q, 3, W * H, fi) != W * H) return 2;
        fclose(fi);
        for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) for (k = 0; k < 3; ++k) g_own[y][x][k] = q[y][x][2 - k];  // (the device: b g r)
        g_dkZero = atoi(argv[7]) < 100;  // v3.91.3 SKY: (the scene's sky is dimmed already)
        Pic((unsigned)h[0], (unsigned)h[1], (unsigned)h[2], h[3], atoi(argv[4]), atoi(argv[5]), atoi(argv[6]), FOGX_NONE, atoi(argv[7]) / 100.0f, h[4], h[5], h[6], h[7], 1, p22, p32);
        for (y = 0; y < H; ++y) for (x = 0; x < W; ++x) for (k = 0; k < 3; ++k) q[y][x][2 - k] = (unsigned char)(g_fb[y][x][k] < 0 ? 0 : g_fb[y][x][k] > 255 ? 255 : g_fb[y][x][k]);
        fi = fopen(argv[3], "wb"), fwrite(q, 3, W * H, fi), fclose(fi);
        return g_fail != 0;
    }
    if (argc == 2 && !strcmp(argv[1], "dust")) { TestDust(p22, p32); printf("%d checks, %d failed\n", g_n, g_fail); return g_fail != 0; }  // v3.91.3 SKY: build_fogdust_test.cmd
#ifndef BEFORE
    if (argc == 2 && !strcmp(argv[1], "mist")) { TestGap(p22, p32); if (getenv("GAP")) return g_fail != 0; TestBelow(p22, p32); if (!getenv("SAY")) TestWater(p22, p32); printf("%d checks, %d failed\n", g_n, g_fail); return g_fail != 0; }  // v3.93.1 MIST: build_fogmist_test.cmd
    TestRooms();
    TestMistEnd(p22, p32);
    if (argc == 2) { printf("%d checks, %d failed\n", g_n, g_fail); return g_fail != 0; }  // (x: these two alone)
#endif
    TestEdges(p22, p32);
    printf("%d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
