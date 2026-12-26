// lantern_sim_test.c: v3.91 LANT: the lantern's pure rules (src\lantern_sim.h): the flicker's safety limit at every frame rate, a pause, the place
// for both bodies, walls, the fade, the light her shadow is thrown from, how dark the shadow is.
#include <stdio.h>
#include <stdlib.h>
#include "../src/lantern_sim.h"
#include "../src/dark_sim.h"
static int bad, n;
#define T(c, ...) do { ++n; if (!(c)) { ++bad; if (bad < 40) { printf("FAIL line %d: %s: ", __LINE__, #c); printf(__VA_ARGS__); printf("\n"); } } } while (0)
static float g_free = 1.0f;
static float Free(void *c, const float a[3], const float b[3]) { (void)c, (void)a, (void)b; return g_free; }
static LanIn Her(float head, float hips)
{
    LanIn i;
    memset(&i, 0, sizeof i);
    i.dt = 1.0f / 60, i.live = 1, i.step = LAN_LONG, i.body = 1, i.head = head, i.hips = hips, i.side = -1.0f, i.flicker = 1.0f;
    i.feet[0] = 100, i.feet[1] = -20, i.feet[2] = 300;
    return i;
}
static float Dist(const float *a, const float *b) { return sqrtf((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); }

// the most flashes in any second: a flash = a rise and a fall (or the other way round) of 10 % of the full light or more each
static int Flashes(const float *v, int cnt, int rate)
{
    static int at[200000];
    int i, m = 0, most = 0, j = 0, dir = 0;
    float lo = v[0], hi = v[0];
    for (i = 1; i < cnt; ++i) {
        if (v[i] > hi) hi = v[i];
        if (v[i] < lo) lo = v[i];
        if (dir <= 0 && v[i] - lo >= 0.1f) at[m++] = i, dir = 1, hi = lo = v[i];
        else if (dir >= 0 && hi - v[i] >= 0.1f) at[m++] = i, dir = -1, hi = lo = v[i];
    }
    for (i = 0; i < m; ++i) {
        while (at[i] - at[j] > rate) ++j;
        if ((i - j + 1) / 2 > most) most = (i - j + 1) / 2;
    }
    return most;
}
static void Flicker(void)
{
    static const int kRate[4] = { 30, 60, 120, 180 };
    static float v[4][200000], blink[600];
    int r, i, k;
    for (i = 0; i < 600; ++i) blink[i] = i / 6 & 1 ? 1.0f : 0.8f;  // (the counter itself: a light that blinks 5 times a second)
    T(Flashes(blink, 600, 60) >= 4, "the counter sees a blinking light: %d", Flashes(blink, 600, 60));
    for (r = 0; r < 4; ++r) {
        LanSt s;
        LanIn in = Her(280, 24);
        LanOut o;
        const int cnt = kRate[r] * 1000;  // a thousand seconds
        float lo = 9, hi = 0, worst = 0, rlo = 9999, rhi = 0, far_ = 0;
        const float mid[3] = { 100 - 42, -20 - LAN_UP * 280, 330 };
        memset(&s, 0, sizeof s);
        in.dt = 1.0f / kRate[r];
        for (i = -2 * kRate[r]; i < cnt; ++i) {
            LanStep(&s, &in, Free, NULL, &o);
            if (i < 0) continue;
            v[r][i] = o.rgb[0] / kLanRgb[0];
            if (v[r][i] < lo) lo = v[r][i];
            if (v[r][i] > hi) hi = v[r][i];
            if (o.r < rlo) rlo = o.r;
            if (o.r > rhi) rhi = o.r;
            if (Dist(o.p, mid) > far_) far_ = Dist(o.p, mid);
            if (i && fabsf(v[r][i] - v[r][i - 1]) * kRate[r] > worst) worst = fabsf(v[r][i] - v[r][i - 1]) * kRate[r];
        }
        T(lo >= 0.86f && hi <= 1.0f && hi - lo > 0.06f, "%d fps: strength %f .. %f", kRate[r], lo, hi);
        T(Flashes(v[r], cnt, kRate[r]) <= 1, "%d fps: %d flashes a second (3 are the limit)", kRate[r], Flashes(v[r], cnt, kRate[r]));
        T(rlo >= 700 * .97f - .1f && rhi <= 700 * 1.03f + .1f, "%d fps: reach %f .. %f", kRate[r], rlo, rhi);
        T(far_ < LAN_SWAY * 1.8f, "%d fps: the flame moves %f", kRate[r], far_);
        printf("  %3d fps: strength %.3f .. %.3f, at most %.2f a second, %d flash(es) in the worst second, reach %.0f .. %.0f, sway %.1f\n", kRate[r], lo, hi, worst, Flashes(v[r], cnt, kRate[r]), rlo, rhi, far_);
    }
    for (r = 1; r < 4; ++r) for (k = 0; k < 900; ++k) {  // the same curve at every rate (30 s; the clocks' own rounding aside)
        const float a = v[0][k], b = v[r][(k + 1) * (kRate[r] / 30) - 1];
        T(fabsf(a - b) < 0.012f, "%d fps is another curve at %d: %f, %f", kRate[r], k, a, b);
    }
}
static void Pause(void)
{
    LanSt s;
    LanIn in = Her(280, 24);
    LanOut o, p;
    int i;
    memset(&s, 0, sizeof s);
    for (i = 0; i < 200; ++i) LanStep(&s, &in, Free, NULL, &o);
    in.live = 0, in.feet[0] += 50, in.yaw = 2;
    for (i = 0; i < 300; ++i) { LanStep(&s, &in, Free, NULL, &p); T(!memcmp(&o, &p, sizeof o), "it stands still in a pause"); }
    in.step = LAN_SHORT, LanStep(&s, &in, Free, NULL, &p);
    T(p.r < o.r && p.r > .9f * o.r && !memcmp(p.p, o.p, 12), "but the row acts there: reach %f", p.r);
    for (i = 0; i < 40; ++i) LanStep(&s, &in, Free, NULL, &p);
    T(p.r < 470, "Short after half a second: %f", p.r);
    in.step = LAN_OFF;
    for (i = 0; i < 29; ++i) LanStep(&s, &in, Free, NULL, &p);
    T(p.on, "it goes out softly");
    for (i = 0; i < 3; ++i) LanStep(&s, &in, Free, NULL, &p);
    T(!p.on && p.rgb[0] == 0 && p.r == 0, "and is out after half a second");
    in.live = 1, in.dt = 9, LanStep(&s, &in, Free, NULL, &p);
    T(!p.on, "Off is nothing at all");
    memset(&s, 0, sizeof s), in = Her(280, 24), in.step = LAN_OFF, LanStep(&s, &in, Free, NULL, &p);
    T(!p.on, "never lit: nothing");
    in = Her(280, 24), in.live = 0, memset(&s, 0, sizeof s);
    for (i = 0; i < 40; ++i) LanStep(&s, &in, Free, NULL, &p);
    T(p.on && s.on == 1, "switched on in a pause: it is there");
}
static void Place(void)
{
    static const float kBody[2][2] = { { 280, 24 }, { 292, 36 } };  // Eileen, Henry standing (sh4-player-effects sizes.md)
    int b, i, y;
    for (b = 0; b < 2; ++b) for (y = 0; y < 8; ++y) {
        LanSt s;
        LanIn in = Her(kBody[b][0], kBody[b][1]);
        LanOut o;
        float d[3], side, ahead, up;
        in.yaw = -3 + .8f * y, in.flicker = 0;
        memset(&s, 0, sizeof s);
        for (i = 0; i < 100; ++i) LanStep(&s, &in, Free, NULL, &o);
        for (i = 0; i < 3; ++i) d[i] = o.p[i] - in.feet[i];
        side = d[0] * cosf(in.yaw) - d[2] * sinf(in.yaw), ahead = d[0] * sinf(in.yaw) + d[2] * cosf(in.yaw), up = -d[1];
        T(fabsf(side + 34 + kBody[b][1] / 3) < .1f && fabsf(ahead - 30) < .1f && fabsf(up - .485f * kBody[b][0]) < .1f, "body %d yaw %f: %f to the side, %f ahead, %f up", b, in.yaw, side, ahead, up);
        T(o.r == 700 && fabsf(o.rgb[1] - kLanRgb[1]) < 1e-6f, "no flicker: %f %f", o.r, o.rgb[1]);
        in.yaw += 3.1f;  // she turns round: the flame goes round her, never through her
        for (i = 0; i < 60; ++i) { LanStep(&s, &in, Free, NULL, &o); T(hypotf(o.p[0] - in.feet[0], o.p[2] - in.feet[2]) > 50, "it goes round her: %f", hypotf(o.p[0] - in.feet[0], o.p[2] - in.feet[2])); }
        in.feet[0] += 5000, LanStep(&s, &in, Free, NULL, &o);
        T(fabsf(o.p[0] - in.feet[0]) < 80, "a jump: with her at once");
        g_free = .5f, i = 0;
        for (i = 0; i < 60; ++i) { LanStep(&s, &in, Free, NULL, &o); T(s.k <= .601f, "never into the wall: %f", s.k); }
        T(fabsf(s.k - .5f) < .01f && fabsf(o.p[1] - in.feet[1] + up) < .1f, "pulled back to 80 %% of the free way: %f", s.k);
        g_free = 1;
        for (i = 0; i < 3; ++i) LanStep(&s, &in, Free, NULL, &o);
        T(s.k < .7f, "and out again slowly: %f", s.k);
        for (i = 0; i < 100; ++i) LanStep(&s, &in, Free, NULL, &o);
        T(s.k > .99f, "all the way: %f", s.k);
        in.eye = 1, LanStep(&s, &in, Free, NULL, &o);
        for (i = 0; i < 3; ++i) d[i] = o.p[i] - in.feet[i];
        T(fabsf(d[1] - 60) < .1f && fabsf(hypotf(d[0], d[2]) - hypotf(30, 60)) < .1f, "Room 302: 60 below the eye, 60 ahead, 30 beside: %f %f", d[1], hypotf(d[0], d[2]));
    }
    {   // nonsense from the game: the last good build, no fault
        LanSt s;
        LanIn in = Her(280, 24);
        LanOut o;
        float nan_ = sqrtf(-1.0f * (float)(1 + rand() % 2));
        memset(&s, 0, sizeof s);
        in.head = 5000, in.hips = nan_, LanStep(&s, &in, Free, NULL, &o);
        T(s.head == LAN_HEAD_DEF && s.hips == LAN_HIPS_DEF, "unknown build: %f %f", s.head, s.hips);
        in.feet[0] = nan_;
        for (i = 0; i < 80; ++i) LanStep(&s, &in, Free, NULL, &o);
        T(!o.on, "no place: it goes out");
    }
}
static void Scene(void)
{
    LanSt s;
    LanIn in = Her(280, 24);
    LanOut o;
    float last;
    int i;
    memset(&s, 0, sizeof s);
    LanStep(&s, &in, Free, NULL, &o), last = o.rgb[0];
    T(last < .02f, "it does not start with a jump: %f", last);
    for (i = 0; i < 40; ++i) { LanStep(&s, &in, Free, NULL, &o); T(fabsf(o.rgb[0] - last) < .06f, "softly"); last = o.rgb[0]; }
    T(s.on == 1, "on");
    in.scene = 1;
    for (i = 0; i < 40; ++i) { LanStep(&s, &in, Free, NULL, &o); T(fabsf(o.rgb[0] - last) < .06f, "softly"); last = o.rgb[0]; }
    T(!o.on, "out in a cutscene");
    in.scene = 0;
    for (i = 0; i < 40; ++i) LanStep(&s, &in, Free, NULL, &o);
    T(o.on && s.on == 1, "and back");
}
static void Clear(void)  // her arm swings past the flame, a leg lifts: the shadow's light is never inside them
{
    int i, k;
    float worst = 1e9f, far_ = 0;
    for (i = 0; i < 400; ++i) {
        const float a = 1.2f * sinf(i * .1f), g = .8f * sinf(i * .1f + 1);
        LanCap c[3] = { { { -34, -245, 0 }, { -34 - 6, -245 + 90 * cosf(a), 90 * sinf(a) }, 22 }, { { -18, -186, 0 }, { -18, -186 + 78 * cosf(g), 78 * sinf(g) }, 30 }, { { 0, -200, 0 }, { 0, -260, 0 }, 40 } };
        const float mid[3] = { 0, -200, 0 }, was[3] = { -46, -141, 30 };
        float p[3];
        memcpy(p, was, 12);
        LanClear(p, c, 3, mid);
        T(p[1] == was[1], "not up or down");
        for (k = 0; k < 3; ++k) {
            float ab[3], q[3], l = 0, t = 0, d;
            int j;
            for (j = 0; j < 3; ++j) ab[j] = c[k].b[j] - c[k].a[j], l += ab[j] * ab[j], t += (p[j] - c[k].a[j]) * ab[j];
            t = LanSat(t / l);
            for (j = 0; j < 3; ++j) q[j] = c[k].a[j] + t * ab[j];
            d = Dist(p, q) - c[k].r;
            if (d < worst) worst = d;
        }
        if (Dist(p, was) > far_) far_ = Dist(p, was);
    }
    T(worst > -3.0f && far_ < 45, "clear of her limbs by %f, moved by at most %f", worst, far_);
    { float p[3] = { 0, -100, 0 }; const float mid[3] = { 0, -200, 0 }; LanCap c = { { 0, -150, 0 }, { 0, -50, 0 }, 30 }; LanClear(p, &c, 1, mid); T(hypotf(p[0], p[2]) > 29.9f, "on the bone itself: out all the same"); }
}
static void Dark(void)
{
    static const int kTf[4] = { 0x32, 0x3C, 0x50, 0x2D };
    int i, k, op;
    T(LanDeep(kDsLook[DS_HIGH].b, 0, 0) == .75f && LanDeep(kDsLook[DS_ULTRA].b, 0, 0) == .75f, "75 %%");
    T(fabsf(LanDeep(0, 1, 1) - .95f) < 1e-6f, "Pitch Black: 95 %%, the rooms' lamps do not count");
    T(LanDeep(.14f, 0, 1) < .5f && LanDeep(.6f, 0, 0) < .75f && LanDeep(.6f, 0, 0) > .55f, "less under a lamp and in a room that is still light");
    for (i = 0; i <= 100; ++i) {
        const float on = i / 100.0f, a = LanInside(on, 1, .35f, .85f, .75f), b = LanInside(on, 0, 0, .85f, .75f);
        static float la, lb;
        if (i) T(fabsf(a - la) < .04f && fabsf(b - lb) < .04f, "no jump at %f", on);
        la = a, lb = b;
    }
    T(fabsf(LanInside(0, 1, .35f, .85f, .75f) - .35f) < 1e-6f && fabsf(LanInside(1, 1, .35f, .85f, .75f) - .75f) < 1e-6f && LanInside(.5f, 1, .35f, .85f, .75f) == 0, "nothing to be seen where the light changes");
    T(!LanTurned(.49f, 1) && LanTurned(.5f, 1) && LanTurned(.01f, 0) && !LanTurned(0, 0), "when it changes");
    T(LanInside(1, 1, .12f, .25f, .75f) < .25f && LanInside(1, 1, .4f, 1, .95f) <= .95f, "Shadow Darkness still counts");
    for (i = 0; i < 4; ++i) for (k = 1; k < 19; ++k) {  // the game's two copies reach it
        const float A = k * .05f, a = kTf[i] / 255.0f;
        const unsigned s = LanCopies(kTf[i], A, &op);
        float x = a * s / 255 * (op == 4 ? 1 : op == 5 ? 2 : 4);
        x = 1 - (1 - x) * (1 - x);
        T(fabsf(x - A) < .012f || (s == 255 && op == 6 && x > .9f * A), "alpha %02X, asked %f, drawn %f", kTf[i], A, x);
    }
}
int main(void)
{
    Flicker(), Pause(), Place(), Scene(), Clear(), Dark();
    printf("lantern_sim_test: %d checks, %d failed\n", n, bad);
    return bad != 0;
}
