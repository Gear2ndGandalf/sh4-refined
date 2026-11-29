// v3.63 WP363: winpanes_sim.h native test (Stretch Panes, Room 302's window look-out; w5_window/PLAN.md).
// The frame's five batches are built as EventDraw2DFrame 0x54C690 queues them (decomp src/haunting/evlook_54b9e0.c;
// GfxQueueRect 0x563D20's vertex order, the fan vertices of 0x563E00), then checked and rewritten as winpanes.inc does.
// 1. The ini words: WindowViewPan Stretch (empty, the new default) / Full / Frame (v3.62's words read as before).
// 2. 4:3 and narrower: E = 0 (the runtime does not arm: the frame stays the game's, byte for byte); a bad S too.
// 3. Every size (4:3 .. 32:9), yaw -1 .. 1 by 0.01, pitch -1 / 0 / 1: the stock batches pass the guards; the glass
//    becomes three quads that tile the widened frame with no gap or overlap, u continuous at both seams, the fixed parts
//    at the stock 4 units per texel (224 / 288 units), only the middle wider (never narrower); every other vertex field
//    (y, z, rhw, colour, v) is the game's; the posts keep their size and sit on the widened frame's edges; the glass
//    covers the screen at every yaw; at yaw -1 / +1 the left / right post's outer edge is at least 1 px (after v3.42's
//    half-pixel alignment) and at most 3 canvas units beyond the screen's edge, and the other post is wholly off the screen; at yaw 0 neither shows; the
//    frame pans 256 units per yaw unit (with the street).
// 4. The guards refuse: a wrong count, mirrored or non-0 / 1 u / v, a wrong span, NaN, a post off the glass's edge, a
//    bad part.
// 5. E = 0 reproduces the stock quad exactly (the three columns' union = the stock quad, u linear across).
// Build and run: test\build_wp363_test.cmd (cl /O2 x86, as build.cmd).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include "../src/ws_sim.h"
#include "../src/winpanes_sim.h"

static int g_fail, g_n;
static void Check(int ok, const char *what, double a, double b)
{
    ++g_n;
    if (!ok) {
        if (g_fail < 60) printf("FAIL  %s (%g, %g)\n", what, a, b);
        ++g_fail;
    }
}
#define CHECK(ok, what) Check((ok), (what), 0.0, 0.0)
#define CHECK2(ok, what, a, b) Check((ok), (what), (double)(a), (double)(b))

static const int kSizes[][2] = {
    { 640, 480 }, { 1024, 768 }, { 1440, 1080 }, { 2880, 2160 },              // 4:3
    { 768, 480 }, { 1280, 800 }, { 1920, 1200 }, { 2560, 1600 },              // 16:10
    { 854, 480 }, { 1280, 720 }, { 1366, 768 }, { 1920, 1080 }, { 2560, 1440 }, { 3840, 2160 },  // 16:9
    { 2560, 1080 }, { 3440, 1440 }, { 3840, 1600 }, { 5120, 2160 },          // 21:9
    { 3840, 1080 }, { 5120, 1440 }, { 7680, 2160 },                          // 32:9
    { 1680, 1050 }, { 1600, 900 }, { 2304, 1440 }, { 1920, 800 },
};

static float SOf(int w, int h) { return (3.0f * (float)w) / (4.0f * (float)h); }  // SetConstants2D's S

typedef struct { float v[WP_GLASS_OUT * WP_VSTRIDE]; int n; } Batch;

static void Vtx(float *p, float x, float y, float u, float v, float colour)
{
    p[0] = x, p[1] = y, p[2] = 0.0f, p[3] = 1.0f, p[4] = colour, p[5] = u, p[6] = v;
}
// The game's five batches at this yaw / pitch (EventDraw2DFrame; canvas width 512, height 448; D_010A57D0 = 0)
static void StockFrame(float yaw, float pitch, Batch *glass, Batch post[5], float *x0out)
{
    const float sxf = (float)(0x200 - 512 / 2), sy = (float)(0x200 - 448 / 2);
    const float px = 1536.0f - sxf * yaw, py = 1536.0f - sy * pitch;
    const float v0 = py * 16.0f - 8.0f, v1 = (py + 1024.0f) * 16.0f - 8.0f;
    const float x0 = (px * 16.0f - 8.0f) * 0.0625f - 2048.0f + 256.0f;
    const float y0 = v0 * 0.0625f - 2048.0f + 224.0f;
    const float x1 = ((px + 1024.0f) * 16.0f - 8.0f) * 0.0625f - 2048.0f + 256.0f;
    const float y1 = v1 * 0.0625f - 2048.0f + 224.0f;
    const float yt = y0 + 512.0f, yb = y1 - 512.0f, xl = x0 + 128.0f, xr = x1 - 128.0f;
    const float c = 1.234e-38f;  // (the colour's bits: only copied)
    float *g = glass->v;
    Vtx(g + 0, x0, y0, 0, 0, c), Vtx(g + 7, x1, y0, 1, 0, c), Vtx(g + 14, x0, y1, 0, 1, c);  // GfxQueueRect's order
    Vtx(g + 21, x1, y0, 1, 0, c), Vtx(g + 28, x1, y1, 1, 1, c), Vtx(g + 35, x0, y1, 0, 1, c);
    glass->n = 6;
    Vtx(post[1].v + 0, x0, y0, 255, 0, c), Vtx(post[1].v + 7, x0, yt, 0, 0, c);
    Vtx(post[1].v + 14, xl, yt, 0, 63, c), Vtx(post[1].v + 21, xl, y0, 256, 63, c);
    Vtx(post[2].v + 0, x0, y1, 0, 64, c), Vtx(post[2].v + 7, x0, yb, 255, 64, c);
    Vtx(post[2].v + 14, xl, yb, 255, 127, c), Vtx(post[2].v + 21, xl, y1, 0, 127, c);
    Vtx(post[3].v + 0, x1, y0, 255, 0, c), Vtx(post[3].v + 7, x1, yt, 0, 0, c);
    Vtx(post[3].v + 14, xr, yt, 0, 63, c), Vtx(post[3].v + 21, xr, y0, 256, 63, c);
    Vtx(post[4].v + 0, x1, y1, 0, 64, c), Vtx(post[4].v + 7, x1, yb, 255, 64, c);
    Vtx(post[4].v + 14, xr, yb, 255, 127, c), Vtx(post[4].v + 21, xr, y1, 0, 127, c);
    post[1].n = post[2].n = post[3].n = post[4].n = 4;
    *x0out = x0;
}

static void MinMax(const float *v, int n, float *a, float *b)
{
    int i;
    *a = *b = v[0];
    for (i = 0; i < n; ++i) {
        if (v[i * 7] < *a) *a = v[i * 7];
        if (v[i * 7] > *b) *b = v[i * 7];
    }
}

static void TestWords(void)
{
    int known;
    CHECK(WsPanParse("", &known) == WS_PAN_STRETCH && known, "WindowViewPan: empty = Stretch (the new default)");
    CHECK(WsPanParse("Stretch", &known) == WS_PAN_STRETCH && known && WsPanParse(" stretch\r\n", &known) == WS_PAN_STRETCH && known &&
          WsPanParse("2", &known) == WS_PAN_STRETCH && known, "WindowViewPan: Stretch / 2");
    CHECK(WsPanParse("Full", &known) == WS_PAN_FULL && known && WsPanParse("1", &known) == WS_PAN_FULL && known,
          "WindowViewPan: v3.62's Full / 1 still read");
    CHECK(WsPanParse("Frame", &known) == WS_PAN_FRAME && known && WsPanParse("0", &known) == WS_PAN_FRAME && known,
          "WindowViewPan: v3.61's Frame / 0 still read");
    CHECK(WsPanParse("Tiles", &known) == WS_PAN_STRETCH && !known, "WindowViewPan: another word = Stretch, not known");
    CHECK(!strcmp(kWsPanIni[WS_PAN_STRETCH], "Stretch") && !strcmp(kWsPanIni[WS_PAN_FULL], "Full") &&
          !strcmp(kWsPanIni[WS_PAN_FRAME], "Frame"), "WindowViewPan: the words");
}

static void TestNarrow(void)
{
    int i;
    CHECK(WpExtra(1.0f) == 0.0f && WpExtra(1.0009f) == 0.0f && WpExtra(0.75f) == 0.0f && WpExtra(0.0f) == 0.0f &&
          WpExtra((float)atof("nan")) == 0.0f && WpExtra(-2.0f) == 0.0f && WpExtra(40.0f) == 0.0f,
          "4:3, narrower or a bad S: E = 0 (not armed: the stock frame)");
    for (i = 0; i < (int)(sizeof kSizes / sizeof kSizes[0]); ++i) {
        const float S = SOf(kSizes[i][0], kSizes[i][1]);
        if (kSizes[i][0] * 3 == kSizes[i][1] * 4) CHECK2(WpExtra(S) == 0.0f, "a 4:3 size: E = 0", kSizes[i][0], kSizes[i][1]);
        else CHECK2(WpExtra(S) > 0.0f, "a wider size: E > 0", kSizes[i][0], kSizes[i][1]);
    }
}

// E = 0: the three columns are the stock quad (union, u linear across)
static void TestIdentity(void)
{
    Batch g, p[5], out;
    float x0, a, b;
    int k, i;
    StockFrame(0.3f, -0.2f, &g, p, &x0);
    CHECK(WpGlassCheck(g.v, g.n, &x0) == 0, "identity: the stock glass passes");
    WpGlassWrite(g.v, out.v, x0, 0.0f);
    MinMax(out.v, WP_GLASS_OUT, &a, &b);
    CHECK2(a == x0 && fabs(b - (x0 + 1024.0f)) < 1e-3, "identity: the same extent", a, b);
    for (k = 0; k < WP_GLASS_OUT; ++k) {
        const float *q = out.v + k * 7, u = (q[0] - x0) / 1024.0f;
        CHECK2(fabs(q[5] - u) < 1e-5, "identity: u = the stock quad's u at that x", q[5], u);
        for (i = 1; i < 5; ++i) CHECK(q[i] == g.v[(k % 6) * 7 + i], "identity: y z rhw colour are the game's");
        CHECK(q[6] == g.v[(k % 6) * 7 + 6], "identity: v is the game's");
    }
}

static void TestSizes(void)
{
    static const float kPitch[3] = { -1.0f, 0.0f, 1.0f };
    int i, j, pi, part;
    for (i = 0; i < (int)(sizeof kSizes / sizeof kSizes[0]); ++i) {
        const int w = kSizes[i][0], h = kSizes[i][1];
        const float S = SOf(w, h), E = WpExtra(S);
        const float kx = (float)w / (512.0f * S);  // px per canvas unit (x)
        float sl, sr;
        if (!(E > 0.0f)) continue;
        WpScreenEdges(S, &sl, &sr);
        for (pi = 0; pi < 3; ++pi)
            for (j = -100; j <= 100; ++j) {
                const float yaw = (float)j / 100.0f;
                Batch g, p[5], out;
                WpCol c[3];
                float x0 = 0.0f, gx0 = 0.0f, fl, fr, a, b, a2, b2;
                int k;
                StockFrame(yaw, kPitch[pi], &g, p, &x0);
                CHECK2(WpGlassCheck(g.v, g.n, &gx0) == 0 && gx0 == x0, "the stock glass passes guard 1", w, yaw);
                for (part = WP_PART_LT; part <= WP_PART_RB; ++part)
                    CHECK2(WpPostCheck(p[part].v, p[part].n, part, gx0) == 0, "the stock posts pass guard 2", w, part);
                WpGlassWrite(g.v, out.v, gx0, E);
                WpGlassCols(gx0, E, c);
                WpFrameEdges(yaw, S, &fl, &fr);
                CHECK2(fabs(c[0].x0 - fl) < 0.01 && fabs(c[2].x1 - fr) < 0.01, "the columns span the frame edges", w, yaw);
                CHECK2(c[0].x1 == c[1].x0 && c[1].x1 == c[2].x0 && c[0].u1 == c[1].u0 && c[1].u1 == c[2].u0,
                       "the columns meet exactly (x and u): no gap, no overlap, no seam", w, yaw);
                CHECK2(fabs(c[0].x1 - c[0].x0 - 224.0f) < 1e-3 && fabs(c[2].x1 - c[2].x0 - 288.0f) < 1e-3,
                       "the fixed parts keep 4 units per texel", c[0].x1 - c[0].x0, c[2].x1 - c[2].x0);
                CHECK2(fabs(c[1].x1 - c[1].x0 - (512.0f + 2.0f * E)) < 2e-3 && c[1].x1 - c[1].x0 >= 512.0f,
                       "only the middle widens (never narrower)", c[1].x1 - c[1].x0, E);
                CHECK2(c[0].u0 == 0.0f && c[2].u1 == 1.0f && c[0].u1 == 56.0f / 256.0f && c[1].u1 == 184.0f / 256.0f,
                       "u 0 | 56 | 184 | 256 of 256", c[0].u1, c[1].u1);
                for (k = 0; k < WP_GLASS_OUT; ++k) {  // every other field the game's, each column the stock order
                    const float *q = out.v + k * 7, *s = g.v + (k % 6) * 7;
                    CHECK(q[1] == s[1] && q[2] == s[2] && q[3] == s[3] && !memcmp(q + 4, s + 4, 4) && q[6] == s[6],
                          "y z rhw colour v are the game's");
                    CHECK(q[0] == (s[5] != 0.0f ? c[k / 6].x1 : c[k / 6].x0), "x from the stock vertex's side");
                }
                CHECK2(fl <= sl - 2.0f && fr >= sr + 1.0f, "the glass covers the screen at every yaw", fl - sl, fr - sr);
                for (part = WP_PART_LT; part <= WP_PART_RB; ++part) {
                    float pa, pb, qa, qb;
                    MinMax(p[part].v, 4, &pa, &pb);
                    WpPostWrite(p[part].v, 4, part, E);
                    MinMax(p[part].v, 4, &qa, &qb);
                    CHECK2(fabs((qb - qa) - (pb - pa)) < 1e-3, "a post keeps its width", qb - qa, pb - pa);
                    if (part <= WP_PART_LB) CHECK2(fabs(qa - fl) < 0.01, "a left post on the frame's left edge", qa, fl);
                    else CHECK2(fabs(qb - fr) < 0.01, "a right post on the frame's right edge", qb, fr);
                }
                if (j == -100) {  // the left end: one post at the left edge, the right post off the screen
                    const float beyond = (sl - fl) * kx - 0.5f;  // px, after v3.42's half-pixel shift
                    CHECK2(beyond >= 1.0f && sl - fl <= 3.0f, "yaw -1: the left post's edge >= 1 px, <= 3 units beyond the screen edge", w, beyond);
                    CHECK2(fr - WP_POST_W >= sr, "yaw -1: the right post is off the screen", fr - WP_POST_W, sr);
                }
                if (j == 100) {
                    const float beyond = (fr - sr) * kx - 0.5f;
                    CHECK2(beyond >= 1.0f && fr - sr <= 3.0f, "yaw +1: the right post's edge >= 1 px, <= 3 units beyond the screen edge", w, beyond);
                    CHECK2(fl + WP_POST_W <= sl, "yaw +1: the left post is off the screen", fl + WP_POST_W, sl);
                }
                if (j == 0) CHECK2(fl + WP_POST_W <= sl && fr - WP_POST_W >= sr, "yaw 0: no post on the screen", w, h);
                WpFrameEdges(yaw + 0.01f, S, &a, &b);
                WpFrameEdges(yaw, S, &a2, &b2);
                CHECK2(fabs((a2 - a) - 2.56f) < 1e-3 && fabs((b2 - b) - 2.56f) < 1e-3, "the frame pans 256 units per yaw", a2 - a, b2 - b);
            }
    }
}

static void TestRefusals(void)
{
    Batch g, p[5], t;
    float x0 = 0.0f, gx0;
    StockFrame(-0.4f, 0.0f, &g, p, &x0);
    CHECK(WpGlassCheck(g.v, 5, &gx0) != 0 && WpGlassCheck(g.v, 12, &gx0) != 0, "guard 1: not 6 vertices");
    t = g;
    t.v[5] = 1.0f, t.v[7 + 5] = 0.0f;  // the first two vertices' u swapped: mirrored
    CHECK(WpGlassCheck(t.v, 6, &gx0) != 0, "guard 1: a mirrored u");
    t = g;
    t.v[6] = 0.5f;
    CHECK(WpGlassCheck(t.v, 6, &gx0) != 0, "guard 1: a v not 0 / 1");
    t = g;
    t.v[5] = 0.25f;
    CHECK(WpGlassCheck(t.v, 6, &gx0) != 0, "guard 1: a u not 0 / 1 (the uv transform 0x137F979 on)");
    t = g;
    { int k; for (k = 0; k < 6; ++k) if (t.v[k * 7 + 5] != 0.0f) t.v[k * 7] -= 24.0f; }
    CHECK(WpGlassCheck(t.v, 6, &gx0) != 0, "guard 1: a span of 1000");
    t = g;
    { int k; for (k = 0; k < 6; ++k) if (t.v[k * 7 + 6] != 0.0f) t.v[k * 7 + 1] += 3.0f; }
    CHECK(WpGlassCheck(t.v, 6, &gx0) != 0, "guard 1: a height of 1027");
    t = g;
    t.v[0] = (float)atof("nan");
    CHECK(WpGlassCheck(t.v, 6, &gx0) != 0, "guard 1: NaN");
    CHECK(WpPostCheck(p[1].v, 3, WP_PART_LT, x0) != 0, "guard 2: not 4 vertices");
    CHECK(WpPostCheck(p[1].v, 4, WP_PART_LT, x0 + 3.0f) != 0 && WpPostCheck(p[3].v, 4, WP_PART_RT, x0 - 3.0f) != 0,
          "guard 2: a post off the glass's edge");
    CHECK(WpPostCheck(p[1].v, 4, WP_PART_RT, x0) != 0, "guard 2: a left post as a right one");
    CHECK(WpPostCheck(p[1].v, 4, WP_PART_GLASS, x0) != 0 && WpPostCheck(p[1].v, 4, 7, x0) != 0, "guard 2: not a post");
    t = p[2];
    t.v[14] += 20.0f, t.v[21] += 20.0f;
    CHECK(WpPostCheck(t.v, 4, WP_PART_LB, x0) != 0, "guard 2: a post 148 wide");
    CHECK(WpPostShift(WP_PART_GLASS, 5.0f) == 0.0f && WpPostShift(WP_PART_LB, 5.0f) == -5.0f && WpPostShift(WP_PART_RT, 5.0f) == 5.0f,
          "the shift per part");
}

int main(void)
{
    TestWords();
    TestNarrow();
    TestIdentity();
    TestSizes();
    TestRefusals();
    printf("wp363_test: %d checks, %d failure(s)\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
