// fogwisp_sim_test.c - v3.84 WISP: the near wisps' pure decisions (src\fogwisp_sim.h). Build and run: test\build_fogwisp_test.cmd
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../src/fogwisp_sim.h"

static int g_n, g_fail;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void Base(WspIn *in)
{
    memset(in, 0, sizeof *in);
    in->dt = 1.0f / 60.0f, in->level = WSP_LOW, in->fogLv = 3, in->ceil = 1.0f, in->roomFog = 1, in->spec = 0;
    in->k = 1.0f, in->pw = 500.0f, in->tanX = 0.75f, in->tanY = 0.42f, in->sgnX = 1.0f, in->sgnY = 1.0f, in->wNear = 20.0f;
}
static void Ident(float M[12]) { memset(M, 0, 12 * sizeof(float)); M[0] = M[4] = M[8] = 1.0f; }

static void TestCount(void)
{
    WspIn in;
    int lv, sp;
    Base(&in);
    for (lv = 0; lv < WSP_N; ++lv) { in.level = lv; CHECK(WspCount(&in) == kWspCount[lv], "count by level %d", lv); }
    CHECK(kWspCount[WSP_LOW] == 20 && kWspCount[WSP_HIGH] == 40 && kWspCount[WSP_HIGH] <= WSP_MAX, "20 / 40");
    in.level = WSP_HIGH;
    in.shed = 1; CHECK(WspCount(&in) == 20, "GPU ladder halves"); in.shed = 0;
    in.fogLv = 0; CHECK(WspCount(&in) == 0, "Fog Off: none"); in.fogLv = 3;
    in.roomFog = 0; CHECK(WspCount(&in) == 0, "no fog in the room: none"); in.roomFog = 1;
    in.dbg = 1; CHECK(WspCount(&in) == 0, "FogDebug: none"); in.dbg = 0;
    in.k = 0.0f; CHECK(WspCount(&in) == 0, "eased to 0: none"); in.k = 1.0f;
    for (sp = 0; sp < 5; ++sp) { in.spec = sp; CHECK((WspCount(&in) == 0) == (sp == 3), "filter %d: Spirit only none", sp); }
    CHECK(WspCount(NULL) == 0, "NULL");
}
// run frames; check every sprite each frame
static void Run(WspIn *in, float specK, int frames, unsigned seed, const char *tag)
{
    static WspState st;
    WspOut o;
    float wMin, wMax;
    int f, i, maxN = 0;
    memset(&st, 0, sizeof st);
    st.seed = seed;
    WspVolume(in->pw, in->wNear, &wMin, &wMax);
    for (f = 0; f < frames; ++f) {
        WspStep(&st, in, specK, &o);
        if (o.n > maxN) maxN = o.n;
        CHECK(o.n <= WspCount(in) && o.n <= WSP_MAX, "%s: n %d <= count", tag, o.n);
        CHECK(o.cover <= kWspCover[in->level] + 1e-4f, "%s: coverage capped %.3f", tag, o.cover);
        CHECK(o.coverA <= kWspCoverA[in->level] + 1e-4f, "%s: alpha coverage capped %.3f", tag, o.coverA);
        for (i = 0; i < o.n; ++i) {
            const WspSpr *q = &o.q[i];
            CHECK(q->w >= wMin && q->w <= wMax, "%s: w %.1f in [%.1f, %.1f]", tag, q->w, wMin, wMax);
            CHECK(q->a > 0.0f && q->a <= kWspPeakA[in->level] * kWspFogLv[WSP_FOGLV_N - 1] + 1e-6f, "%s: alpha %.4f", tag, q->a);
            CHECK(q->hx > 0.0f && q->hy > 0.0f && WspFinite(q->cx + q->cy + q->rot), "%s: finite", tag);
            CHECK(q->cell == 0 || q->cell == 1 || q->cell == 5, "%s: a smoke cell", tag);
            if (i) CHECK(o.q[i - 1].w >= q->w, "%s: far to near", tag);
            if (q->w < WSP_FACE_K * (in->pw > 0 ? in->pw : WSP_PW_DEF)) {
                const float r = WspFigDist(in, q->cx, q->cy) - 0.5f * (q->hx > q->hy ? q->hx : q->hy);
                CHECK(r > WSP_FACE0, "%s: off her face (core distance %.3f)", tag, r);
            }
        }
    }
    CHECK(maxN > 0, "%s: something drawn (max %d)", tag, maxN);
}
static void TestRuns(void)
{
    WspIn in;
    int lv, d, fl;
    Base(&in);
    for (lv = WSP_LOW; lv < WSP_N; ++lv) { in.level = lv; Run(&in, 1.0f, 1200, 7u + (unsigned)lv, "still"); }
    in.level = WSP_HIGH, in.moved = 1, Ident(in.M), in.M[11] = -4.0f;  // walking forward 240 units / s
    Run(&in, 1.0f, 1200, 11u, "walking");
    Ident(in.M), in.M[0] = in.M[8] = cosf(0.02f), in.M[2] = sinf(0.02f), in.M[6] = -sinf(0.02f);  // turning
    Run(&in, 1.0f, 900, 13u, "turning");
    in.moved = 0;
    in.figOk = 1, in.fig[0][0] = 0.1f, in.fig[0][1] = -0.6f, in.fig[1][0] = 0.12f, in.fig[1][1] = 0.2f;  // her figure off centre
    Run(&in, 1.0f, 900, 17u, "figure");
    in.figOk = 0;
    for (fl = 1; fl < WSP_FOGLV_N; ++fl)
        for (d = 0; d < 4; ++d) { in.fogLv = fl, in.ceil = 0.25f * (float)(d + 1); Run(&in, 1.0f, 200, 19u + (unsigned)(fl * 5 + d), "levels"); }
    in.fogLv = 3, in.ceil = 1.0f;
    in.pw = 0.0f; Run(&in, 1.0f, 300, 23u, "no player");
    in.pw = 60.0f; Run(&in, 1.0f, 300, 29u, "close camera");
    in.pw = 9000.0f; Run(&in, 1.0f, 300, 31u, "far camera");
    in.pw = 500.0f, in.wNear = 200.0f; Run(&in, 1.0f, 300, 37u, "far near plane");
}
// deterministic from the seed and the frame times; a different seed differs
static void TestDeterm(void)
{
    static WspState a, b, c;
    WspIn in;
    WspOut oa, ob, oc;
    int f, same = 1, diff = 0;
    Base(&in);
    in.level = WSP_HIGH;
    memset(&a, 0, sizeof a), memset(&b, 0, sizeof b), memset(&c, 0, sizeof c);
    a.seed = b.seed = 99u, c.seed = 100u;
    for (f = 0; f < 600; ++f) {
        in.dt = 0.01f + 0.01f * (float)(f % 3);
        WspStep(&a, &in, 1.0f, &oa), WspStep(&b, &in, 1.0f, &ob), WspStep(&c, &in, 1.0f, &oc);
        if (oa.n != ob.n || memcmp(oa.q, ob.q, sizeof(WspSpr) * (size_t)oa.n)) same = 0;
        if (oa.n != oc.n || memcmp(oa.q, oc.q, sizeof(WspSpr) * (size_t)oa.n)) diff = 1;
    }
    CHECK(same, "same seed + times = same sprites");
    CHECK(diff, "another seed differs");
}
// alpha 0 at spawn and at death; the envelope
static void TestLife(void)
{
    float f, prev = 0.0f;
    CHECK(WspLifeEnv(0.0f) == 0.0f && WspLifeEnv(1.0f) == 0.0f, "0 at birth and death");
    CHECK(WspLifeEnv(-0.1f) == 0.0f && WspLifeEnv(1.1f) == 0.0f, "0 outside");
    CHECK(WspLifeEnv(0.001f) < 0.001f && WspLifeEnv(0.999f) < 0.001f, "near 0 at the ends");
    CHECK(WspLifeEnv(0.45f) > 0.99f, "full in the middle");
    for (f = 0.0f; f <= 0.25f; f += 0.01f) { CHECK(WspLifeEnv(f) + 1e-6f >= prev, "rises"); prev = WspLifeEnv(f); }
    {   // a slot that respawns draws at (almost) 0 on its first frame: track one slot across its cycle change
        static WspState st;
        WspIn in;
        WspOut o;
        int fr, cyc0;
        Base(&in);
        in.level = WSP_LOW;
        memset(&st, 0, sizeof st);
        st.seed = 5u;
        WspStep(&st, &in, 1.0f, &o);
        cyc0 = st.s[0].cyc;
        for (fr = 0; fr < 2000 && st.s[0].cyc == cyc0; ++fr) WspStep(&st, &in, 1.0f, &o);
        CHECK(st.s[0].cyc != cyc0, "slot 0 respawned");
        CHECK(st.s[0].ph < 0.01f && WspLifeEnv(st.s[0].ph) < 0.002f, "a respawned wisp starts at alpha ~0 (f %.4f)", st.s[0].ph);
    }
}
// the volume: never nearer than the minimum; up to 3 x her depth
static void TestVolume(void)
{
    float a, b, pw;
    for (pw = 0.0f; pw < 10000.0f; pw += 37.0f) {
        WspVolume(pw, 30.0f, &a, &b);
        CHECK(a >= WSP_WMIN_ABS && a >= 60.0f && b >= 2.0f * a, "volume pw %.0f: %.0f .. %.0f", pw, a, b);
    }
    WspVolume(500.0f, 0.0f, &a, &b);
    CHECK(a == 150.0f && b == 1500.0f, "pw 500: 150 .. 1500 (%.0f %.0f)", a, b);
}
// strength: the fog level, density, filter k
static void TestStrength(void)
{
    WspIn in;
    Base(&in);
    in.fogLv = 1; { const float lo = WspStrength(&in, 1.0f); in.fogLv = 4; CHECK(WspStrength(&in, 1.0f) > lo, "thicker fog, stronger wisps"); }
    in.fogLv = 3, in.ceil = 0.25f; { const float lo = WspStrength(&in, 1.0f); in.ceil = 1.0f; CHECK(WspStrength(&in, 1.0f) > lo && lo > 0.0f, "a kept light fog: fainter"); }
    in.spec = 1; CHECK(fabsf(WspStrength(&in, 0.6f) - 0.6f * kWspFogLv[3]) < 1e-6f, "NV: x 0.6");
    in.spec = 2; CHECK(WspStrength(&in, 0.5f) < 0.2f * kWspFogLv[3] + 1e-6f, "Thermal: very faint");
    in.spec = 3; CHECK(WspStrength(&in, 0.0f) == 0.0f, "Spirit: none");
    in.spec = 4; CHECK(fabsf(WspStrength(&in, 0.5f) - 0.5f * kWspFogLv[3]) < 1e-6f, "IR: x 0.5");
    in.fogLv = 0; in.spec = 0; CHECK(WspStrength(&in, 1.0f) == 0.0f, "Fog Off: 0");
}
// the camera's motion: identity, a pure move, a cut
static void TestMotion(void)
{
    float V[16], W[16], M[12];
    int i;
    memset(V, 0, sizeof V);
    V[0] = V[5] = V[10] = V[15] = 1.0f, V[12] = 10.0f, V[13] = -5.0f, V[14] = 300.0f;
    CHECK(WspRelMotion(V, V, M), "identity usable");
    for (i = 0; i < 12; ++i) CHECK(fabsf(M[i] - ((i == 0 || i == 4 || i == 8) ? 1.0f : 0.0f)) < 1e-4f, "identity %d %.5f", i, M[i]);
    memcpy(W, V, sizeof W);
    W[14] = 290.0f;  // the camera moved 10 forward: a world point is 10 nearer
    CHECK(WspRelMotion(V, W, M) && fabsf(M[11] + 10.0f) < 1e-3f && fabsf(M[9]) < 1e-4f, "forward: w - 10 (%.4f)", M[11]);
    CHECK(!WspIsCut(M, 500.0f), "a step is no cut");
    W[14] = -100.0f;
    CHECK(WspRelMotion(V, W, M) && WspIsCut(M, 500.0f), "a jump is a cut");
    memcpy(W, V, sizeof W);
    W[0] = W[10] = cosf(0.6f), W[2] = sinf(0.6f), W[8] = -sinf(0.6f);
    CHECK(WspRelMotion(V, W, M) && WspIsCut(M, 500.0f), "a snap turn is a cut");
    memset(W, 0, sizeof W);
    CHECK(!WspRelMotion(W, V, M), "singular: none");
    {   // a cut re-spreads: alpha starts again from 0
        static WspState st;
        WspIn in;
        WspOut o;
        int f;
        Base(&in);
        memset(&st, 0, sizeof st);
        st.seed = 3u;
        for (f = 0; f < 300; ++f) WspStep(&st, &in, 1.0f, &o);
        CHECK(o.n > 0, "drawn before the cut");
        in.moved = 1, Ident(in.M), in.M[11] = -2000.0f;
        WspStep(&st, &in, 1.0f, &o);
        CHECK(o.reset && o.n == 0, "the cut's frame: re-spread, nothing at full alpha (%d)", o.n);
    }
}
static void TestOff(void)
{
    static WspState st;
    WspIn in;
    WspOut o;
    Base(&in);
    memset(&st, 0, sizeof st);
    in.fogLv = 0; WspStep(&st, &in, 1.0f, &o); CHECK(o.n == 0, "Fog Off: no sprites");
    in.fogLv = 3, in.roomFog = 0; WspStep(&st, &in, 1.0f, &o); CHECK(o.n == 0, "room without fog: no sprites");
    in.roomFog = 1, in.level = WSP_OFF; WspStep(&st, &in, 1.0f, &o); CHECK(o.n == 0, "Wisps Off: no sprites");
    in.level = WSP_LOW, in.spec = 3; WspStep(&st, &in, 0.0f, &o); CHECK(o.n == 0, "Spirit: none");
    in.spec = 0, in.dbg = 1; WspStep(&st, &in, 1.0f, &o); CHECK(o.n == 0, "FogDebug: none");
    in.dbg = 0, in.tanX = 0.0f; WspStep(&st, &in, 1.0f, &o); CHECK(o.n == 0, "no projection: none");
    WspStep(NULL, &in, 1.0f, &o); CHECK(o.n == 0, "no state");
}
static void TestFix1(void)  // v3.84 FIX1 F1 / F2
{
    float pw;
    CHECK(!WspFrameOn(1) && WspFrameOn(0) && WspFrameOn(2), "F1: no wisps in a cut-scene (phase 1), else as before");
    for (pw = 100.0f; pw <= 3000.0f; pw += 50.0f) {
        CHECK(WspSprOk(1.0f, 1, pw) && WspSprOk(pw * 0.3f, 1, pw), "F2: her mark in: every depth");
        CHECK(!WspSprOk(pw * 0.3f, 0, pw) && !WspSprOk(pw, 0, pw) && !WspSprOk(pw * 1.09f, 0, pw), "F2: no mark: none nearer than 1.1 x");
        CHECK(WspSprOk(pw * 1.1f, 0, pw) && WspSprOk(pw * 2.5f, 0, pw), "F2: no mark: beyond 1.1 x drawn");
    }
    CHECK(!WspSprOk(5000.0f, 0, 0.0f) && !WspSprOk(5000.0f, 0, -1.0f) && !WspSprOk(5000.0f, 0, 1e31f), "F2: her depth unknown: none");
    CHECK(WspSprOk(10.0f, 1, 0.0f), "F2: (a mark implies her depth; the mark alone decides)");
}
int main(void)
{
    TestFix1();
    TestCount();
    TestRuns();
    TestDeterm();
    TestLife();
    TestVolume();
    TestStrength();
    TestMotion();
    TestOff();
    printf("fogwisp_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
