// fogsprite_sim_test.c - v3.84.1 SHINE: what the distance fog leaves of the sprites drawn after it (src\fogsprite_sim.h)
// over this frame's curve (src\fog_sim.h FogCurveMake / FogCurveAt). Build and run: test\build_fogsprite_test.cmd
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../src/fog_sim.h"
#include "../src/fogsprite_sim.h"

static int g_n, g_fail;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static const float kPw[4] = { 150.0f, 300.0f, 650.0f, 2000.0f };
static const float kSinP[4] = { 0.0f, 0.4226183f, 0.7071068f, 0.9848078f };  // 0, 25, 45, 80 degrees
static const float kSpecK[5] = { 1.0f, 0.6f, 0.5f, 0.35f, 0.5f };            // none, NV / Mono, Thermal, Spirit Complex, IR (F7)

// as fog.inc: FogSpriteFactor(w) = FogShineFactorA(FogFrameAlphaAt(w), FogFrameCover()), FogSceneFactor(w) = FogSceneFactorA(a(w))
#define NEAR_W 900.0f  // v3.89 FA: up to normal camera distance (was FOG_CAP_W0)
static float Shine(const FogCurveT *c, float w) { return FogShineFactorA(FogCurveAt(c, w), FogCurveCover(c)); }
static float Scene(const FogCurveT *c, float w) { return FogSceneFactorA(FogCurveAt(c, w)); }

static void TestNoFog(void)
{
    FogCurveT c;
    float w;
    int lv;
    memset(&c, 0, sizeof c);  // (fog.inc: g_fogCrv.on = 0 at the start of every FogFrame; Fog Off, Memo Sketch, a gate off)
    for (w = 0.0f; w < 20000.0f; w += 7.3f) {
        CHECK(Shine(&c, w) == 1.0f, "no fog: shine factor exactly 1 at w %.1f (%.9f)", w, Shine(&c, w));
        CHECK(Scene(&c, w) == 1.0f, "no fog: scene factor exactly 1 at w %.1f", w);
    }
    CHECK(FogShineFactorA(0.0f, 0.0f) == 1.0f && FogSceneFactorA(0.0f) == 1.0f, "a 0, top 0: exactly 1");
    CHECK(FogShineSize(1.0f) == 1.0f && FogShineRay(1.0f) == 1.0f, "factor 1: size and rays exactly as v3.84.0");
    for (lv = FOG_OFF; lv < FOG_N; ++lv) {  // Fog Off, or k 0 (the eased strength gone, Memo Sketch): FogCurveMake plans nothing
        CHECK(!FogCurveMake(0, lv, FOGD_CLOSEST, 300.0f, 0.0f, 0.0f, &c) && Shine(&c, 900.0f) == 1.0f, "k 0: 1 (lv %d)", lv);
    }
    CHECK(!FogCurveMake(0, FOG_OFF, FOGD_CLOSEST, 300.0f, 0.0f, 1.0f, &c) && Shine(&c, 900.0f) == 1.0f && Scene(&c, 900.0f) == 1.0f,
          "Fog Off: exactly 1");
}

static void TestThick(void)
{
    int cplx, d, ip, is;
    float worstFar = 0.0f, nearLo = 1.0f, nearHi = 0.0f;
    for (cplx = 0; cplx < 2; ++cplx)
        for (ip = 0; ip < 4; ++ip)
            for (is = 0; is < 4; ++is) {
                FogCurveT c;
                for (d = 0; d < FOGD_N; ++d) {  // Thick's top at the far end of its curve: covered (below the skip line)
                    float f, m;
                    CHECK(FogCurveMake(cplx, FOG_THICK, d, kPw[ip], kSinP[is], 1.0f, &c), "Thick plans");
                    for (m = 1.0f; m <= 3.0f; m += 0.5f) {
                        f = Shine(&c, c.wFar * m);
                        if (f > worstFar) worstFar = f;
                        CHECK(f < FOG_SPR_SKIP, "Thick far star: cplx %d d %d pw %.0f pitch %d: %.4f at %.0f (top %.3f)", cplx, d, kPw[ip], is,
                              f, c.wFar * m, c.top);
                    }
                }
                if (kPw[ip] <= NEAR_W) {  // a star near her at Thick x Closest (on the floor by her: w = her depth): a dim soft
                    // glow, not gone (fix round 1c: up to normal camera distance; beyond it the fog on her grows, the user's card)
                    float f;
                    FogCurveMake(cplx, FOG_THICK, FOGD_CLOSEST, kPw[ip], kSinP[is], 1.0f, &c);
                    f = Shine(&c, kPw[ip]);
                    if (f < nearLo) nearLo = f;
                    if (f > nearHi) nearHi = f;
                    CHECK(f >= 0.28f && f <= 0.50f, "Thick x Closest near star: cplx %d pw %.0f pitch %d: %.4f (veil %.3f top %.3f)", cplx,
                          kPw[ip], is, f, c.veil, c.top);
                }
            }
    printf("thick: worst far factor %.4f (skip below %.2f); near star %.3f .. %.3f\n", worstFar, FOG_SPR_SKIP, nearLo, nearHi);
}

static void TestMonotonic(void)
{
    int cplx, lv, d, ip, is, sk;
    for (cplx = 0; cplx < 2; ++cplx)
        for (lv = FOG_LOW; lv < FOG_N; ++lv)
            for (d = 0; d < FOGD_N; ++d)
                for (ip = 0; ip < 4; ++ip)
                    for (is = 0; is < 4; is += 3)
                        for (sk = 0; sk < 5; ++sk) {
                            FogCurveT c;
                            float w, prevS = 1.0f, prevC = 1.0f, prevSz = 1.0f;
                            int bad = 0;
                            CHECK(FogCurveMake(cplx, lv, d, kPw[ip], kSinP[is], kSpecK[sk], &c), "plans");
                            for (w = 1.0f; w < c.wFar * 2.0f; w += 5.0f) {
                                const float s = Shine(&c, w), sc = Scene(&c, w), sz = FogShineSize(s);
                                if (s > prevS + 1e-6f || sc > prevC + 1e-6f || sz > prevSz + 1e-6f || s < 0.0f || s > 1.0f || sc < 0.0f ||
                                    sc > 1.0f || s > sc + 1e-6f)
                                    ++bad;
                                prevS = s, prevC = sc, prevSz = sz;
                            }
                            CHECK(!bad, "monotonic in depth, in 0..1, shine <= scene: cplx %d lv %d d %d pw %.0f pitch %d filter %d (%d bad)",
                                  cplx, lv, d, kPw[ip], is, sk, bad);
                            {   // the sprites round her: 1 - veil there (at least 0.75: the user's light veil; 1 with the camera
                                // at her shoulder, where the close rule takes the veil away)
                                const float f = Scene(&c, kPw[ip]);
                                CHECK((kPw[ip] > NEAR_W || f >= 0.75f - 1e-6f) && f >= 0.5f - 1e-6f && f <= 1.0f && fabsf(f - (1.0f - c.veil)) < 1e-6f,
                                      "scene factor at her: %.4f (lv %d d %d filter %d pw %.0f)", f, lv, d, sk, kPw[ip]);
                            }
                            CHECK(Shine(&c, 1.0f) < 1.0f, "fog drew: the shine factor is below 1 even at the camera (FOG_SHINE_MUTE)");
                        }
}

static void TestShape(void)
{
    float f, prevSz = 0.0f, prevR = 0.0f;
    CHECK(FogShineSize(0.0f) > 0.349f && FogShineSize(0.0f) < 0.351f, "the size at factor 0: about 35 %% (%.3f)", FogShineSize(0.0f));
    CHECK(FogShineRay(0.0f) == 0.0f, "no star rays at factor 0");
    for (f = 0.0f; f <= 1.0001f; f += 0.01f) {
        const float sz = FogShineSize(f), r = FogShineRay(f);
        CHECK(sz >= prevSz && sz >= FOG_SPR_MINSIZE && sz <= 1.0f, "size rises with the factor (%.2f: %.3f)", f, sz);
        CHECK(r >= prevR && r >= 0.0f && r <= 1.0f, "the rays' weight rises with the factor (%.2f: %.3f)", f, r);
        prevSz = sz, prevR = r;
    }
    CHECK(FogShineFactorA(0.0f, 0.5f) > 0.734f && FogShineFactorA(0.0f, 0.5f) < 0.736f, "the mute alone: 1 - FOG_SHINE_MUTE x top");
    CHECK(FogShineFactorA(1.0f, 0.0f) == 0.0f && FogSceneFactorA(1.0f) == 0.0f, "full fog: 0");
    CHECK(FogShineFactorA(0.0f / 1.0f, -1.0f) == 1.0f, "negative top: no fog");
}

// fix round 1 (Codex p1 R3): Item Shine's own named rule FOG_SHINE_MUTE (0.6, deliberate, non-physical: the user's "the fog covers
// item sparkles ALWAYS, also near ones"), applied to Item Shine only; the scene sprites carry the fog's transmittance alone
static void TestShineMute(void)
{
    int cplx, ip, is;
    float lo = 1.0f, loC = 1.0f;
    CHECK(FOG_SHINE_MUTE == 0.53f, "FOG_SHINE_MUTE is 0.53 (fix round 1b)");
    CHECK(FogShineMute(0.0f) == 1.0f && FogShineMute(-1.0f) == 1.0f && FogShineFactorA(0.0f, 0.0f) == 1.0f, "no fog: the mute is exactly 1");
    CHECK(fabsf(FogShineMute(0.5f) - 0.735f) < 1e-6f && FogShineFactorA(0.2f, 0.5f) == FogSprSat(0.8f * FogShineMute(0.5f)),
          "Item Shine = (1 - a) x FogShineMute(top)");
    CHECK(FogSceneFactorA(0.2f) == 1.0f - 0.2f, "the scene sprites: 1 - a only (no mute)");
    for (cplx = 0; cplx < 2; ++cplx)  // light fog: a near sparkle (w = her depth, any camera distance) stays useful, both styles
        for (ip = 0; ip < 4; ++ip)
            for (is = 0; is < 4; ++is) {
                FogCurveT c;
                float f;
                if (kPw[ip] > NEAR_W) continue;  // (fix round 1c: near = up to normal camera distance)
                FogCurveMake(cplx, FOG_LOW, FOGD_LOW, kPw[ip], kSinP[is], 1.0f, &c);
                f = Shine(&c, kPw[ip]);
                if (cplx) { if (f < loC) loC = f; } else if (f < lo) lo = f;
                CHECK(f >= 0.80f, "Low x Low near sparkle >= 0.80: cplx %d pw %.0f pitch %d: %.4f (veil %.3f top %.3f)", cplx, kPw[ip], is, f,
                      c.veil, c.top);
            }
    printf("shine mute: Low x Low near sparkle: Simple >= %.3f, Complex >= %.3f\n", lo, loC);
}

static void TestViewW(void)
{
    // FogViewW = dof.inc DofXform / screenfx.inc GvXform's w (row vector p x M, column 3)
    float M[16];
    const float p[3] = { 120.5f, -340.25f, 2210.0f };
    int j;
    for (j = 0; j < 16; ++j) M[j] = (float)(j * 7 % 11) * 0.125f - 0.5f;
    {
        const float h3 = p[0] * M[3] + p[1] * M[7] + p[2] * M[11] + M[15];
        CHECK(FogViewW(M, p) == h3, "FogViewW is DofXform's h[3] (%.4f vs %.4f)", FogViewW(M, p), h3);
    }
}

// fix round 2 (Codex p2 P2-1): the exported curve's life in a frame, as fog.inc / dof.inc call it: DofFrameC's entry FogCrvOff,
// FogFrame's FogCrvOff, FogCrvPublish before FogDraw, FogCrvOff on a failed / empty draw, FogFail's FogCrvOff on a fault; the
// readers (FogFrameAlphaAt / FogFrameTop) go through FogCrvLive with g_fxFrame. Outcomes per pass: 0 drew, 1 FogDraw failed,
// 2 fault inside FogDraw, 3 drew nothing, 4 hook early return (g_dofOn 0 / re-entry), 5 hook not run at all this frame
typedef struct { int on; long stamp; } CrvSim;
static void CrvOff(CrvSim *s) { s->on = 0, s->stamp = FOG_CRV_NONE; }
static float CrvRead(const CrvSim *s, const FogCurveT *c, long now, float w)
{
    return FogShineFactorA(FogCrvLive(s->on, s->stamp, now) ? FogCurveAt(c, w) : 0.0f, FogCrvLive(s->on, s->stamp, now) ? c->top : 0.0f);
}
static void CrvPass(CrvSim *s, int outcome, long now)
{
    if (outcome == 5) return;                       // the 0x4EFBCA hook did not run (a pause picture, a skipped render)
    CrvOff(s);                                      // dof.inc DofFrameC: first, before any early return
    if (outcome == 4) return;
    CrvOff(s);                                      // fog.inc FogFrame's entry
    s->on = 1, s->stamp = now;                      // FogCrvPublish (before FogDraw: the wisps read it)
    if (outcome == 1 || outcome == 2 || outcome == 3) CrvOff(s);  // failed draw / FogFail (handler) / quads <= 0
}
static void TestCurveStamp(void)
{
    FogCurveT c;
    CrvSim s = { 0, FOG_CRV_NONE };
    long f;
    int o, p;
    CHECK(FogCurveMake(0, FOG_THICK, FOGD_CLOSEST, 300.0f, 0.0f, 1.0f, &c) && c.on, "a Thick curve to publish");
    CHECK(!FogCrvLive(1, FOG_CRV_NONE, 0) && !FogCrvLive(0, 7, 7) && !FogCrvLive(1, 6, 7) && FogCrvLive(1, 7, 7), "FogCrvLive: on, this frame only");
    CHECK(CrvRead(&s, &c, 0, 900.0f) == 1.0f, "before any pass: no fog (factor exactly 1)");
    for (p = 0; p < 6; ++p)      // the previous frame's outcome (incl. a fog that drew), then this frame's
        for (o = 0; o < 6; ++o) {
            f = 100 + p * 6 + o;
            CrvPass(&s, 0, f - 1);  // a frame where the fog drew
            CrvPass(&s, p, f - 1);  // (a second pass in that same frame)
            CrvPass(&s, o, f);
            CHECK((CrvRead(&s, &c, f, 900.0f) < 1.0f) == (o == 0), "frame outcome %d after %d: the sprites see fog only if this frame's fog drew (%.3f)",
                  o, p, CrvRead(&s, &c, f, 900.0f));
            CrvPass(&s, o, f);  // a second pass in the same frame: the same answer
            CHECK((CrvRead(&s, &c, f, 900.0f) < 1.0f) == (o == 0), "second pass, outcome %d: the same answer", o);
        }
    CrvPass(&s, 0, 500);
    CHECK(CrvRead(&s, &c, 501, 900.0f) == 1.0f, "the next frame without a pass: the old curve is not used");
}

int main(void)
{
    TestCurveStamp();
    TestNoFog();
    TestThick();
    TestMonotonic();
    TestShape();
    TestShineMute();
    TestViewW();
    printf("fogsprite_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
