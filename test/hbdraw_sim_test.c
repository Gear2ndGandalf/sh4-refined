// v3.60 HB360: native test of src\hbdraw_sim.h (test\build_hbd_test.cmd): the enemy bars' v3.60 look (base + the four
// special filters). Every look, kind, state, size and moment: a bounded triangle count, finite vertices inside the bar's
// box, a safe sink; the fill reads against the empty part in a software raster of the real triangles (over a black, a
// grey and a bright backdrop); the looks are distinct; the bar is taller than v3.59's; the heartbeat quickens.
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <float.h>
#include "../src/hbdraw_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static const char *const kLook[HBT_N] = { "base", "Thermal", "Spirit", "Night Vision", "Night Mono", "Infrared Vision", "Memo Sketch" };
static HbdVtx g_v[8192];

static HbdIn Bar(float shown, int kind)
{
    HbdIn d;
    memset(&d, 0, sizeof d);
    d.x = 400.0f, d.y = 300.0f, d.a = 1.0f, d.shown = shown, d.trail = shown, d.guard = -1.0f, d.rise = -1.0f;
    d.ghost = kind == 1, d.boss = kind == 2, d.id = 0x02020001u + (unsigned)kind;
    return d;
}

// ---------------------------------------------------------------- a small raster (alpha blend, pixel centres at i + 0.5;
// the vertices carry D3D's - 0.5, so the centre of pixel i is at i here)
#define RW 800
#define RH 600
static float g_img[RH][RW][3];
static void Clear(float v)
{
    int y, x;
    for (y = 0; y < RH; ++y)
        for (x = 0; x < RW; ++x) g_img[y][x][0] = g_img[y][x][1] = g_img[y][x][2] = v;
}
static void RasterTri(const HbdVtx *a, const HbdVtx *b, const HbdVtx *c)
{
    const float area = (b->x - a->x) * (c->y - a->y) - (c->x - a->x) * (b->y - a->y);
    int x, y, X0, X1, Y0, Y1;
    if (fabsf(area) < 1e-6f) return;
    X0 = (int)floorf(fminf(a->x, fminf(b->x, c->x))), X1 = (int)ceilf(fmaxf(a->x, fmaxf(b->x, c->x)));
    Y0 = (int)floorf(fminf(a->y, fminf(b->y, c->y))), Y1 = (int)ceilf(fmaxf(a->y, fmaxf(b->y, c->y)));
    if (X0 < 0) X0 = 0;
    if (Y0 < 0) Y0 = 0;
    if (X1 > RW - 1) X1 = RW - 1;
    if (Y1 > RH - 1) Y1 = RH - 1;
    for (y = Y0; y <= Y1; ++y)
        for (x = X0; x <= X1; ++x) {
            const float px = (float)x, py = (float)y;
            const float w0 = ((b->x - px) * (c->y - py) - (c->x - px) * (b->y - py)) / area;
            const float w1 = ((c->x - px) * (a->y - py) - (a->x - px) * (c->y - py)) / area;
            const float w2 = 1.0f - w0 - w1;
            int ch;
            float al;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            al = (w0 * (float)(a->c >> 24) + w1 * (float)(b->c >> 24) + w2 * (float)(c->c >> 24)) / 255.0f;
            for (ch = 0; ch < 3; ++ch) {
                const int sh = 16 - 8 * ch;
                const float col = (w0 * (float)((a->c >> sh) & 255u) + w1 * (float)((b->c >> sh) & 255u) + w2 * (float)((c->c >> sh) & 255u)) / 255.0f;
                g_img[y][x][ch] = g_img[y][x][ch] * (1.0f - al) + col * al;
            }
        }
}
static int Draw(const HbdIn *d, int look, float fsK, float H, float now)
{
    HbdSink s;
    HbdLook l;
    int i;
    s.v = g_v, s.n = 0, s.max = 8192;
    HbdLookSet(look, fsK, &l);
    HbdBar(&s, d, &l, H, now);
    for (i = 0; i + 2 < s.n; i += 3) RasterTri(&g_v[i], &g_v[i + 1], &g_v[i + 2]);
    return s.n / 3;
}
static float Luma(int y0, int y1, int x0, int x1, float *rgb)
{
    double s = 0.0, c[3] = { 0, 0, 0 };
    int y, x, n = 0;
    for (y = y0; y <= y1; ++y)
        for (x = x0; x <= x1; ++x) {
            s += 0.2126 * g_img[y][x][0] + 0.7152 * g_img[y][x][1] + 0.0722 * g_img[y][x][2];
            c[0] += g_img[y][x][0], c[1] += g_img[y][x][1], c[2] += g_img[y][x][2];
            ++n;
        }
    if (rgb) rgb[0] = (float)(c[0] / n), rgb[1] = (float)(c[1] / n), rgb[2] = (float)(c[2] / n);
    return n ? (float)(s / n) : 0.0f;
}

// ---------------------------------------------------------------- the shape: taller, same width
static void TestShape(void)
{
    static const float kH[3] = { 720.0f, 1080.0f, 1440.0f };
    int i;
    for (i = 0; i < 3; ++i) {
        const float H = kH[i], old = (H * 0.0065f > 4.0f ? H * 0.0065f : 4.0f);
        printf("height at %.0f lines: %.1f px (v3.59 %.1f), bosses %.1f; revive bar %.1f px (v3.59 %.1f)\n", H, HbdBarH(H, 0), old,
               HbdBarH(H, 1), HbdRevH(H), H * 0.0030f > 2.0f ? H * 0.0030f : 2.0f);
        CHECK(HbdBarH(H, 0) >= 1.5f * old, "taller at %.0f: %.2f vs %.2f", H, HbdBarH(H, 0), old);
        CHECK(fabsf(HbdBarW(H, 0) - H * 0.075f) < 1e-3f && fabsf(HbdBarW(H, 1) - H * 0.12f) < 1e-3f, "the same widths at %.0f", H);
    }
    CHECK(HbdBarH(240.0f, 0) == HBD_H_MIN && HbdRevH(240.0f) == HBD_REV_MIN, "a tiny buffer keeps the minimum heights");
    CHECK(HbdLiftExtra(0x10) == 30.0f && HbdLiftExtra(0x08) == 18.0f && HbdLiftExtra(0x0B) == 18.0f, "the lift: Walter + 30, the rest + 18");
    CHECK(HBD_FOOT_K > 0.012f && HBD_TOP_K > 0.02f, "the foot sits higher than v3.59 (screen margin %.3f)", HBD_FOOT_K);
}

// ---------------------------------------------------------------- bounds: every look, kind, state, size, moment
static void TestBounds(void)
{
    static const float kH[5] = { 240.0f, 720.0f, 1080.0f, 1440.0f, 2160.0f };
    static const float kNow[5] = { 0.0f, 0.37f, 1.9f, 7.3f, 3600.5f };
    static const float kShown[5] = { 1.0f, 0.5f, 0.12f, 0.0f, 0.996f };
    int look, kind, hi, ti, si, st, worst = 0, worstLook = 0;
    for (look = HBT_STOCK; look < HBT_N; ++look)
        for (kind = 0; kind < 3; ++kind)
            for (hi = 0; hi < 5; ++hi)
                for (ti = 0; ti < 5; ++ti)
                    for (si = 0; si < 5; ++si)
                        for (st = 0; st < 4; ++st) {
                            HbdIn d = Bar(kShown[si], kind);
                            HbdSink s;
                            HbdLook l;
                            HbdGeo g;
                            const float H = kH[hi];
                            int n, i, bad = 0;
                            d.x = 0.5f * H, d.y = 0.4f * H;
                            if (st >= 1) d.trail = d.shown + 0.2f, d.heat = 0.6f, d.locked = 1;
                            if (st >= 2 && kind != 0) d.revA = 1.0f, d.revFrac = 0.55f;
                            if (st >= 2 && kind == 1) d.guard = 0.7f, d.rise = d.shown + 0.3f;
                            if (st == 3) d.seal = 0.5f, d.flash = 0.4f;
                            HbdLookSet(look, 1.35f, &l);
                            s.v = g_v, s.n = 0, s.max = 8192;
                            n = HbdBar(&s, &d, &l, H, kNow[ti]);
                            HbdGeom(&d, H, &g);
                            if (n > worst) worst = n, worstLook = look;
                            CHECK(n <= HBD_TRI_MAX, "%s kind %d H %.0f t %.2f shown %.2f state %d: %d triangles", kLook[look], kind, H, kNow[ti],
                                  kShown[si], st, n);
                            CHECK(s.n == 3 * n, "the count is the triangles");
                            for (i = 0; i < s.n; ++i) {
                                const float x = g_v[i].x + 0.5f, y = g_v[i].y + 0.5f;
                                if (!HbdFin(x) || !HbdFin(y) || x < g.x0 - HbdReach(H, d.boss) || x > g.x1 + HbdReach(H, d.boss) ||
                                    y < g.y0 - 3.2f * g.hh - 10.0f * g.px || y > g.ry1 + 12.0f * g.px)
                                    ++bad;
                                if (g_v[i].z != 0.0f || g_v[i].rhw != 1.0f) ++bad;
                            }
                            CHECK(!bad, "%s kind %d H %.0f t %.2f shown %.2f state %d: %d vertex(es) out of the bar's box", kLook[look], kind, H,
                                  kNow[ti], kShown[si], st, bad);
                        }
    printf("bounds: the most triangles a bar took: %d (%s; budget %d; 8 bars = %d vertices)\n", worst, kLook[worstLook], HBD_TRI_MAX,
           8 * 3 * worst);
}

// ---------------------------------------------------------------- the sink is never overrun; bad input draws nothing
static void TestSafety(void)
{
    HbdVtx v[40];
    HbdSink s;
    HbdLook l;
    HbdIn d = Bar(0.5f, 0);
    int look, i;
    for (look = HBT_STOCK; look < HBT_N; ++look) {
        memset(v, 0xCD, sizeof v);
        s.v = v, s.n = 0, s.max = 30;
        HbdLookSet(look, 1.0f, &l);
        HbdBar(&s, &d, &l, 1080.0f, 1.0f);
        CHECK(s.n <= 30 && s.n % 3 == 0, "%s: a small sink: %d vertices", kLook[look], s.n);
        for (i = 30; i < 40; ++i) CHECK(v[i].c == 0xCDCDCDCDu, "%s: written past the sink at %d", kLook[look], i);
    }
    s.v = g_v, s.max = 8192;
    HbdLookSet(HBT_STOCK, 1.0f, &l);
    d.x = sqrtf(-1.0f), s.n = 0;
    CHECK(HbdBar(&s, &d, &l, 1080.0f, 1.0f) == 0 && s.n == 0, "x NaN: nothing");
    d = Bar(sqrtf(-1.0f), 0), s.n = 0;
    CHECK(HbdBar(&s, &d, &l, 1080.0f, 1.0f) == 0, "shown NaN: nothing");
    d = Bar(0.5f, 0), d.a = 0.0f, s.n = 0;
    CHECK(HbdBar(&s, &d, &l, 1080.0f, 1.0f) == 0, "alpha 0: nothing");
    d = Bar(0.5f, 0), s.n = 0;
    CHECK(HbdBar(&s, &d, &l, 0.0f, 1.0f) == 0, "H 0: nothing");
    CHECK(HbdBar(NULL, &d, &l, 1080.0f, 1.0f) == 0 && HbdBar(&s, NULL, &l, 1080.0f, 1.0f) == 0, "NULL sink / bar: nothing");
    s.n = 0;
    CHECK(HbdBar(&s, &d, NULL, 1080.0f, 1.0f) > 0, "no look: the base look");
    for (look = HBT_STOCK; look < HBT_N; ++look) {
        int bad = 0;
        HbdLookSet(look, 1.0f, &l);
        d = Bar(0.5f, 1), d.trail = 0.7f, d.heat = sqrtf(-1.0f), d.revA = 1.0f, d.revFrac = sqrtf(-1.0f), d.guard = sqrtf(-1.0f);
        s.n = 0;
        HbdBar(&s, &d, &l, 1080.0f, sqrtf(-1.0f));
        for (i = 0; i < s.n; ++i) bad += !HbdFin(g_v[i].x) || !HbdFin(g_v[i].y);
        CHECK(!bad, "%s: NaN time / heat / countdown: %d bad vertices", kLook[look], bad);
    }
    // the same input draws the same triangles (no hidden state)
    {
        HbdVtx a[2048];
        int na;
        d = Bar(0.4f, 0), d.locked = 1;
        HbdLookSet(HBT_SPIRIT, 1.0f, &l);
        s.v = a, s.n = 0, s.max = 2048;
        HbdBar(&s, &d, &l, 1080.0f, 2.25f);
        na = s.n;
        s.v = g_v, s.n = 0, s.max = 8192;
        HbdBar(&s, &d, &l, 1080.0f, 2.25f);
        CHECK(na == s.n && !memcmp(a, g_v, sizeof(HbdVtx) * (size_t)na), "deterministic");
    }
}

// ---------------------------------------------------------------- the looks' strength rule
static void TestLookSet(void)
{
    static const float kFs[4] = { 0.35f, 0.65f, 1.0f, 1.35f };
    HbdLook l;
    int look, f;
    for (look = HBT_STOCK; look < HBT_N; ++look)
        for (f = 0; f < 4; ++f) {
            HbdLookSet(look, kFs[f], &l);
            CHECK(l.look == look, "look %d kept", look);
            if ((look == HBT_NV || look == HBT_MONO || look == HBT_IR) && f == 3) CHECK(fabsf(l.over - 1.35f) < 1e-6f, "%s Ultra: 1.35", kLook[look]);
            else CHECK(l.over == 1.0f, "%s at %.2f: over %.2f (Low / Medium act as High)", kLook[look], kFs[f], l.over);
        }
    HbdLookSet(-3, 1.0f, &l);
    CHECK(l.look == HBT_STOCK, "a bad look is the base");
    HbdLookSet(HBT_NV, sqrtf(-1.0f), &l);
    CHECK(l.over == 1.0f, "NaN strength: 1");
}

// ---------------------------------------------------------------- readable: the fill against the empty part (raster)
static void TestReadable(void)
{
    static const float kBack[3] = { 0.0f, 0.5f, 0.85f };
    float worst = 9.0f;
    int look, kind, b, si, worstLook = 0;
    for (look = HBT_STOCK; look < HBT_N; ++look)
        for (kind = 0; kind < 3; ++kind)
            for (si = 0; si < 2; ++si)
                for (b = 0; b < 3; ++b) {
                    const float H = 1080.0f, shown = si ? 0.15f : 0.5f;
                    HbdIn d = Bar(shown, kind);
                    HbdGeo g;
                    float lf, le, dd;
                    int fy0, fy1;
                    HbdGeom(&d, H, &g);
                    Clear(kBack[b]);
                    Draw(&d, look, 1.0f, H, 0.5f);
                    fy0 = (int)ceilf(g.y0 + 1.0f), fy1 = (int)floorf(g.hy1 - 2.0f);
                    lf = Luma(fy0, fy1, (int)ceilf(g.x0 + 2.0f), (int)floorf(g.xe - 7.0f), NULL);
                    le = Luma(fy0, fy1, (int)ceilf(g.xe + 8.0f), (int)floorf(g.x1 - 2.0f), NULL);
                    dd = look == HBT_SKETCH ? le - lf : lf - le;  // v3.81 V2: Memo Sketch is ink on paper (the fill darker)
                    if (dd < worst) worst = dd, worstLook = look;
                    CHECK(dd >= 0.12f, "%s kind %d shown %.2f on %.2f: the fill %.3f vs the empty part %.3f", kLook[look], kind, shown, kBack[b], lf, le);
                }
    printf("readable: the weakest fill / empty-part luma difference over every look, kind, level and backdrop: %.3f (%s)\n", worst, kLook[worstLook]);
}

// ---------------------------------------------------------------- distinct: each special look is not the base look
static void TestDistinct(void)
{
    float col[HBT_N][3], lit[HBT_N];
    int look, i, j;
    for (look = HBT_STOCK; look < HBT_N; ++look) {
        HbdIn d = Bar(0.6f, 0);
        HbdGeo g;
        int y, x, n = 0;
        d.locked = 1;
        HbdGeom(&d, 1080.0f, &g);
        Clear(0.0f);
        Draw(&d, look, 1.0f, 1080.0f, 0.8f);
        Luma((int)g.y0, (int)g.y1, (int)g.x0, (int)g.x1, col[look]);
        for (y = (int)(g.y0 - 3.0f * g.hh); y < (int)(g.y0 - 4.0f); ++y)  // something drawn above the casing (scale, flames, wisps)
            for (x = (int)g.x0; x <= (int)g.x1; ++x) n += g_img[y][x][0] + g_img[y][x][1] + g_img[y][x][2] > 0.15f;
        lit[look] = (float)n;
    }
    for (i = 0; i < HBT_N; ++i)
        for (j = i + 1; j < HBT_N; ++j) {
            const float dr = col[i][0] - col[j][0], dg = col[i][1] - col[j][1], db = col[i][2] - col[j][2];
            const float dist = sqrtf(dr * dr + dg * dg + db * db);
            CHECK(dist >= 0.06f, "%s and %s look alike (mean colour distance %.3f)", kLook[i], kLook[j], dist);
        }
    CHECK(lit[HBT_THERMAL] > 20.0f, "Thermal: a scale above the bar (%g lit pixels)", lit[HBT_THERMAL]);
    CHECK(lit[HBT_SPIRIT] > 40.0f, "Spirit: flames and wisps above the bar (%g lit pixels)", lit[HBT_SPIRIT]);
    CHECK(lit[HBT_STOCK] < lit[HBT_SPIRIT], "the base look keeps above its casing quiet (%g)", lit[HBT_STOCK]);
    // Thermal: the fill's end is hot at full, red when low; the lost part is cold
    {
        HbdIn d = Bar(1.0f, 0);
        HbdGeo g;
        float c[3];
        d.locked = 1;
        HbdGeom(&d, 1080.0f, &g);
        Clear(0.0f);
        Draw(&d, HBT_THERMAL, 1.0f, 1080.0f, 0.0f);
        Luma((int)g.y0 + 2, (int)g.y0 + 3, (int)(g.x1 - 6.0f), (int)(g.x1 - 3.0f), c);
        CHECK(c[0] > 0.88f && c[1] > 0.82f && c[2] > 0.6f, "Thermal at full: white-hot end (%.2f %.2f %.2f)", c[0], c[1], c[2]);
        d = Bar(0.3f, 0), d.trail = 0.6f, d.heat = 0.0f;
        HbdGeom(&d, 1080.0f, &g);
        Clear(0.0f);
        Draw(&d, HBT_THERMAL, 1.0f, 1080.0f, 0.0f);
        Luma((int)g.y0 + 2, (int)g.y0 + 4, (int)(g.xe + 8.0f), (int)(g.x0 + 0.55f * g.W), c);
        CHECK(c[2] > c[0], "Thermal: the lost part is cold (%.2f %.2f %.2f)", c[0], c[1], c[2]);
    }
    // Spirit Vision: the victims' flame is blue, the monsters' warm
    {
        HbdIn d = Bar(0.8f, 1);
        HbdGeo g;
        float c[3], m[3];
        HbdGeom(&d, 1080.0f, &g);
        Clear(0.0f);
        Draw(&d, HBT_SPIRIT, 1.0f, 1080.0f, 0.0f);
        Luma((int)g.y0 + 1, (int)g.hy1 - 1, (int)g.x0 + 2, (int)(g.x0 + 0.2f * g.W), c);
        d = Bar(0.8f, 0);
        Clear(0.0f);
        Draw(&d, HBT_SPIRIT, 1.0f, 1080.0f, 0.0f);
        Luma((int)g.y0 + 1, (int)g.y1 - 1, (int)g.x0 + 2, (int)(g.x0 + 0.2f * g.W), m);
        CHECK(c[2] > c[0] && m[0] > m[2], "Spirit: victims blue (%.2f %.2f %.2f), monsters warm (%.2f %.2f %.2f)", c[0], c[1], c[2], m[0], m[1], m[2]);
    }
    // Night Mono is grey, Night Vision green
    CHECK(fabsf(col[HBT_MONO][0] - col[HBT_MONO][1]) < 0.01f && fabsf(col[HBT_MONO][1] - col[HBT_MONO][2]) < 0.01f, "Mono grey");
    CHECK(col[HBT_NV][1] > col[HBT_NV][0] && col[HBT_NV][1] > col[HBT_NV][2], "Night Vision green");
    // v3.81 V2: Infrared Vision: the fill white phosphor, its reading's bright edge brighter than the fill around it, the
    // ticks above; Memo Sketch: paper empty part, ink fill, cross-hatching darkens the fill below a quarter, the line boils
    {
        HbdIn d = Bar(0.6f, 0);
        HbdGeo g;
        float c[3], e[3], f1, f2;
        HbdGeom(&d, 1080.0f, &g);
        Clear(0.0f);
        Draw(&d, HBT_IR, 1.0f, 1080.0f, 0.0f);
        Luma((int)g.y0 + 2, (int)g.hy1 - 2, (int)g.x0 + 2, (int)(g.x0 + 0.3f * g.W), c);
        CHECK(c[0] > 0.7f && c[1] > 0.7f && c[2] > 0.7f && fabsf(c[0] - c[1]) < 0.08f && fabsf(c[1] - c[2]) < 0.12f,
              "IR: a white fill (%.2f %.2f %.2f)", c[0], c[1], c[2]);
        {
            float b2[3];
            Luma((int)g.y0 + 2, (int)g.hy1 - 2, (int)(g.xe + 1.0f), (int)(g.xe + 2.0f), e);  // the edge's glow past the reading
            Luma((int)g.y0 + 2, (int)g.hy1 - 2, (int)(g.xe + 8.0f), (int)(g.x1 - 3.0f), b2);  // the empty glass
            CHECK(e[0] + e[1] + e[2] > b2[0] + b2[1] + b2[2] + 0.3f, "IR: the bright edge glows past the reading (%.2f vs %.2f)",
                  e[0] + e[1] + e[2], b2[0] + b2[1] + b2[2]);
        }
        CHECK(lit[HBT_IR] > 4.0f, "IR: ticks above the bar (%g lit pixels)", lit[HBT_IR]);
        Clear(0.0f);
        Draw(&d, HBT_SKETCH, 1.0f, 1080.0f, 0.0f);
        Luma((int)g.y0 + 2, (int)g.hy1 - 2, (int)(g.xe + 8.0f), (int)(g.x1 - 3.0f), e);
        CHECK(e[0] > 0.75f && e[0] >= e[1] && e[1] >= e[2], "Sketch: warm paper empty part (%.2f %.2f %.2f)", e[0], e[1], e[2]);
        f1 = Luma((int)g.y0 + 1, (int)g.hy1 - 1, (int)g.x0 + 2, (int)(g.x0 + 0.15f * g.W), c);
        CHECK(f1 < 0.35f && c[0] >= c[2], "Sketch: a sepia ink fill (%.2f: %.2f %.2f %.2f)", f1, c[0], c[1], c[2]);
        d = Bar(0.2f, 0);
        HbdGeom(&d, 1080.0f, &g);
        Clear(0.0f);
        Draw(&d, HBT_SKETCH, 1.0f, 1080.0f, 0.0f);
        f2 = Luma((int)g.y0 + 1, (int)g.hy1 - 1, (int)g.x0 + 2, (int)(g.x0 + 0.15f * g.W), NULL);
        CHECK(f2 < f1 - 0.01f, "Sketch: cross-hatched below a quarter (%.3f vs %.3f)", f2, f1);
    }
}

// ---------------------------------------------------------------- the heartbeat (base look) quickens as health drains
static void TestBeat(void)
{
    static const float kShown[3] = { 0.9f, 0.4f, 0.1f };
    int peaks[3], i, k;
    for (k = 0; k < 3; ++k) {
        float last = 0.0f, mx = 0.0f, mn = 1.0f;
        int up = 0;
        peaks[k] = 0;
        for (i = 0; i < 2000; ++i) {  // 10 s at 200 Hz
            const float b = HbdBeat((float)i / 200.0f, kShown[k], 7u);
            if (b > mx) mx = b;
            if (b < mn) mn = b;
            if (b > 0.8f && !up) ++peaks[k], up = 1;
            if (b < 0.3f) up = 0;
            last = b;
        }
        (void)last;
        CHECK(mx > 0.9f && mn < 0.05f && mx <= 1.0f, "beat at %.1f: %.2f .. %.2f", kShown[k], mn, mx);
    }
    printf("heartbeat: %d / %d / %d beats in 10 s at 90 / 40 / 10 %% health\n", peaks[0], peaks[1], peaks[2]);
    CHECK(peaks[0] >= 8 && peaks[0] <= 9 && peaks[1] >= 12 && peaks[1] <= 13 && peaks[2] >= 17 && peaks[2] <= 18, "the beat quickens");
    CHECK(HbdBeat(sqrtf(-1.0f), 0.5f, 1u) == 0.0f, "NaN time: no beat");
}

// ---------------------------------------------------------------- the tongues and wisps move (Spirit), the drops grow (base)
static void TestMotion(void)
{
    static HbdVtx a[2048];
    HbdSink s;
    HbdLook l;
    HbdIn d = Bar(0.7f, 0);
    int look;
    for (look = HBT_STOCK; look < HBT_N; ++look) {
        int na, same;
        if (look == HBT_THERMAL) continue;  // the instrument is still (its reading moves with the health only)
        HbdLookSet(look, 1.0f, &l);
        s.v = a, s.n = 0, s.max = 2048;
        HbdBar(&s, &d, &l, 1080.0f, 1.00f);
        na = s.n;
        s.v = g_v, s.n = 0, s.max = 8192;
        HbdBar(&s, &d, &l, 1080.0f, 1.45f);
        same = na == s.n && !memcmp(a, g_v, sizeof(HbdVtx) * (size_t)na);
        CHECK(!same, "%s: still at two moments", kLook[look]);
    }
}

int main(void)
{
    TestShape();
    TestBounds();
    TestSafety();
    TestLookSet();
    TestReadable();
    TestDistinct();
    TestBeat();
    TestMotion();
    printf("hbdraw_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
