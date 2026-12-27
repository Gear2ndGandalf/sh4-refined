// ================================================================ v3.93 LENS (BREATH): breath on the glass, the simulation
// staging/v393in/PLAN_393.md, unit BREATH. Pure C (no D3D, no game memory): included by lens_breath.inc and by the native
// test test/lens_breath_test.c. Coordinates are 720-line pixels (y down; the width is 720 x the aspect). Each exhale fogs a
// patch of the glass in the lower left corner; it dries from its edge inwards and leaves drops. The state advances only in
// fixed 1/120 s steps and every random choice is a hash of the breath's number, so the picture for the same elapsed time is
// the same at any frame rate. Nothing reaches the middle third of the screen (LbMask).
#ifndef LENS_BREATH_SIM_H
#define LENS_BREATH_SIM_H
#include <math.h>
#include <string.h>

#define LB_HZ      120      // simulation steps a second
#define LB_BREATHS 6        // breaths remembered (alive at once: 4 to 5)
#define LB_CELL    35.0f    // mesh cell in 720-line px
#define LB_NX      14       // mesh cells across at most (490 px: 21:9 stays inside its left third)
#define LB_NY      12       // ... and down: 420 px, from LB_Y0 to the lower edge
#define LB_Y0      300.0f
#define LB_BEADS   170      // drops that stay when the fog has gone
#define LB_T0      3.6f     // seconds a breath, calm
#define LB_T1      1.5f     // ... less when hurt or running (2.1 s)
#define LB_FIRST   0.88f    // the first breath comes this share of a breath after the start

// the atlas: LB_AW x LB_AH, grey + alpha
#define LB_AW      512
#define LB_AH      512
#define LB_FOG_H   384      // rows of the fog (it covers the patch, 1 texel = LB_TEXEL px)
#define LB_TEXEL   (420.0f / 384.0f)
#define LB_DOT_X   130      // the tile of fine drops: 16 x 5 mesh cells of 23 texels, wrapped by hand
#define LB_DOT_Y   390
#define LB_DOT_C   23
#define LB_DOT_NX  16
#define LB_DOT_NY  5
#define LB_DOT_W   (LB_DOT_C * LB_DOT_NX)
#define LB_DOT_H   (LB_DOT_C * LB_DOT_NY)
#define LB_BUILD_N 4        // LbAtlasPart's parts (one a frame)

typedef unsigned int LbU32;
typedef struct {
    int   born;             // the step it began (its age = LbState.step - born)
    float g;                // 0 calm .. 1 hurt or out of breath, as it began
    float cx, cy, size;     // centre in px for a 16:9 screen, size factor
    float exhale, life;     // seconds: growing, then drying
} LbBreath;
typedef struct {
    int      init, step, n; // n = breaths so far (b[(n - 1) % LB_BREATHS] is the newest)
    float    phase;         // 0 .. 1: the next breath at 1
    LbBreath b[LB_BREATHS];
    double   acc;           // the part of a step not yet run (last member: not part of the frame-rate identity)
} LbState;
typedef struct {            // what a frame draws
    int   nx;               // mesh cells across for this aspect
    float a[LB_NY + 1][LB_NX + 1];    // the fog's opacity 0 .. 1 at each mesh corner
    float rim[LB_NY + 1][LB_NX + 1];  // the fine drops where it thins
    struct { float x, y, r, a; int cell; } bead[LB_BEADS];
    int   beads;
} LbFrame;

static float LbSat(float x) { return x > 0.0f ? (x < 1.0f ? x : 1.0f) : 0.0f; }
static float LbSmooth(float a, float b, float x)  // b < a: falling
{
    const float t = LbSat((x - a) / (b - a));
    return t * t * (3.0f - 2.0f * t);
}
static LbU32 LbHash(LbU32 a)  // = FxHash
{
    a ^= a >> 16;
    a *= 0x7FEB352Du;
    a ^= a >> 15;
    a *= 0x846CA68Bu;
    return a ^ a >> 16;
}
static float LbRnd(LbU32 a) { return (float)(LbHash(a) >> 8) * (1.0f / 16777216.0f); }
static float LbLat(int x, int y, LbU32 seed) { return LbRnd((LbU32)x * 73856093u ^ (LbU32)y * 19349663u ^ seed * 83492791u); }
static float LbNoise(float x, float y, LbU32 seed)
{
    const int ix = (int)floorf(x), iy = (int)floorf(y);
    float fx = x - (float)ix, fy = y - (float)iy;
    fx = fx * fx * (3.0f - 2.0f * fx), fy = fy * fy * (3.0f - 2.0f * fy);
    return (LbLat(ix, iy, seed) * (1.0f - fx) + LbLat(ix + 1, iy, seed) * fx) * (1.0f - fy) +
           (LbLat(ix, iy + 1, seed) * (1.0f - fx) + LbLat(ix + 1, iy + 1, seed) * fx) * fy;
}
static float LbFbm(float x, float y, LbU32 seed, int n)
{
    float s = 0.0f, k = 0.0f, w = 1.0f;
    int i;
    for (i = 0; i < n; ++i, w *= 0.5f, x *= 2.0f, y *= 2.0f) s += w * LbNoise(x, y, seed + (LbU32)i), k += w;
    return s / k;
}

// ---------------------------------------------------------------- the state
static void LbReset(LbState *s)
{
    memset(s, 0, sizeof *s);
    s->init = 1;
    s->phase = 1.0f - LB_FIRST;
}
static float LbEffort(float hurt, float run) { const float h = LbSat(hurt), r = LbSat(run); return h > r ? h : r; }
static void LbStep1(LbState *s, float g)
{
    ++s->step;
    s->phase += 1.0f / ((float)LB_HZ * (LB_T0 - LB_T1 * g));
    if (s->phase >= 1.0f) {
        const LbU32 h = (LbU32)s->n * 7u + 90u;
        LbBreath *b = &s->b[s->n % LB_BREATHS];
        s->phase -= 1.0f;
        b->born = s->step;
        b->g = g;
        b->cx = 128.0f + 12.0f * g + 46.0f * (LbRnd(h) - 0.5f);
        b->cy = 712.0f + 34.0f * (LbRnd(h + 1u) - 0.5f);
        b->size = (0.86f + 0.24f * g) * (0.92f + 0.16f * LbRnd(h + 2u));
        b->exhale = 1.0f - 0.25f * g;
        b->life = 3.0f + 1.6f * g;
        ++s->n;
    }
}
static int LbAdvance(LbState *s, float dt, float hurt, float run)  // -> steps run
{
    const float g = LbEffort(hurt, run);
    int k = 0;
    if (!s->init) LbReset(s);
    if (!(dt > 0.0f)) return 0;
    s->acc += (double)(dt < 0.25f ? dt : 0.25f) * LB_HZ;
    while (s->acc >= 1.0 - 1e-3) {  // (the margin: 1 / 60 s in a float is not exactly 2 steps)
        s->acc -= 1.0;
        LbStep1(s, g);
        ++k;
    }
    return k;
}

// ---------------------------------------------------------------- the picture of a state
static float LbThird(float aw) { return aw / 3.0f; }  // where the middle third begins
static int LbCols(float aw)
{
    const int n = (int)floorf(LbThird(aw) / LB_CELL);
    return n < 1 ? 1 : n > LB_NX ? LB_NX : n;
}
static float LbMask(float x, float y, float x1)  // 1 in the corner; 0 at the patch's right and upper edge
{
    return LbSmooth(x1, x1 - 100.0f, x) * LbSmooth(LB_Y0, LB_Y0 + 80.0f, y);
}
typedef struct { float cx, cy, rx, ry, R, amp, wet; } LbLive;
static int LbLiveNow(const LbState *s, float sx, LbLive o[LB_BREATHS])
{
    int i, n = 0;
    for (i = 0; i < LB_BREATHS && i < s->n; ++i) {
        const LbBreath *b = &s->b[i];
        const float a = (float)(s->step - b->born) / (float)LB_HZ, e = LbSat(a / b->exhale);
        const float t = a - 0.9f * b->exhale, dry = t > 0.0f ? t / b->life : 0.0f;
        LbLive *l = &o[n];
        l->wet = LbSat(a / (0.8f * b->exhale)) * LbSat(1.0f - a / (b->life * 1.7f));
        if (!(l->wet > 0.0f)) continue;
        l->cx = b->cx * sx, l->cy = b->cy, l->rx = 322.0f * sx * b->size, l->ry = 345.0f * b->size;
        l->R = (1.0f - (1.0f - e) * (1.0f - e)) * (1.0f - 0.92f * powf(LbSat(dry), 0.8f));  // out quickly, back slowly
        l->amp = dry < 1.0f ? (0.70f + 0.25f * b->g) * LbSat(a / 0.35f) * (1.0f - powf(dry, 2.2f)) : 0.0f;
        ++n;
    }
    return n;
}
// the fog's density D and where the glass was wet W at a point (n = its uneven edge, -0.5 .. 0.5)
static void LbDensity(const LbLive *l, int nl, float x, float y, float n, float *D, float *W)
{
    int i;
    *D = *W = 0.0f;
    for (i = 0; i < nl; ++i, ++l) {
        const float dx = (x - l->cx) / l->rx, dy = (y - l->cy) / l->ry, d = sqrtf(dx * dx + dy * dy) * (1.0f + 0.75f * n);
        const float v = l->amp * LbSmooth(l->R, l->R * 0.52f - 0.05f, d), w = l->wet * LbSmooth(1.0f, 0.7f, d);
        if (v > *D) *D = v;
        if (w > *W) *W = w;
    }
}
static float LbEdge(float x, float y) { return LbFbm(x / 105.0f, y / 90.0f, 61u, 3) - 0.5f; }
static void LbBuild(const LbState *s, float aw, float strength, LbFrame *f)
{
    static float s_edge[LB_NY + 1][LB_NX + 1], s_bx[LB_BEADS], s_by[LB_BEADS], s_br[LB_BEADS], s_ba[LB_BEADS], s_be[LB_BEADS];
    static int s_made;
    const float sx = aw < 960.0f ? 0.75f : aw > 1472.0f ? 1.15f : aw / 1280.0f;  // the patch keeps its share of the width
    const float str = strength > 0.0f ? (strength < 2.0f ? strength : 2.0f) : 0.0f;
    LbLive l[LB_BREATHS];
    const int nl = LbLiveNow(s, sx, l), nx = LbCols(aw);
    const float x1 = (float)nx * LB_CELL;
    int i, j;
    if (!s_made) {
        for (j = 0; j <= LB_NY; ++j)
            for (i = 0; i <= LB_NX; ++i) s_edge[j][i] = LbEdge((float)i * LB_CELL, LB_Y0 + (float)j * LB_CELL);
        for (i = 0; i < LB_BEADS; ++i) {
            const LbU32 h = 0x5000u + (LbU32)i * 8u;
            s_bx[i] = LbRnd(h);  // (a share of the patch's width)
            s_by[i] = 350.0f + 366.0f * LbRnd(h + 1u);
            s_br[i] = 1.5f + 4.2f * powf(LbRnd(h + 2u), 3.0f);
            s_ba[i] = 0.5f + 0.5f * LbRnd(h + 3u);
            s_be[i] = LbEdge(s_bx[i] * 420.0f, s_by[i]);
        }
        s_made = 1;
    }
    memset(f, 0, sizeof *f);
    f->nx = nx;
    if (!nl) return;
    for (j = 0; j <= LB_NY; ++j)
        for (i = 0; i <= nx; ++i) {
            const float x = (float)i * LB_CELL, y = LB_Y0 + (float)j * LB_CELL;
            float D, W;
            LbDensity(l, nl, x, y, s_edge[j][i], &D, &W);
            D *= LbMask(x, y, x1);
            f->a[j][i] = LbSat(D * str);
            f->rim[j][i] = LbSat(LbSat(4.0f * D * (1.02f - D)) * LbSmooth(0.02f, 0.22f, D) * 0.78f * str);
        }
    for (i = 0; i < LB_BEADS; ++i) {
        const float x = s_bx[i] * x1, y = s_by[i];
        float D, W, a;
        LbDensity(l, nl, x, y, s_be[i], &D, &W);
        a = LbSat(s_ba[i] * LbSat(W * 1.3f - D * 0.55f) * LbMask(x, y, x1) * (0.4f + 0.6f * str));
        if (a <= 0.05f || x + s_br[i] >= x1) continue;
        f->bead[f->beads].x = x, f->bead[f->beads].y = y, f->bead[f->beads].r = s_br[i], f->bead[f->beads].a = a;
        f->bead[f->beads++].cell = i % 3;
    }
}
// the dot tile's texel box of mesh cell (i, j): neighbours meet without a seam (the tile's border texels are wrapped copies)
static void LbDotCell(int i, int j, float *u, float *v)
{
    *u = (float)(LB_DOT_X + LB_DOT_C * ((i + 7 * (j / LB_DOT_NY)) % LB_DOT_NX));
    *v = (float)(LB_DOT_Y + LB_DOT_C * (j % LB_DOT_NY));
}
// 0 .. 2 the three drop shapes, 3 the soft glint: the texel box (60 x 60)
static void LbCell(int cell, float *u, float *v) { *u = (float)(2 + 64 * (cell & 1)), *v = (float)(386 + 62 * (cell >> 1)); }

// ---------------------------------------------------------------- the atlas, in LB_BUILD_N parts (px[LB_AW * LB_AH], A8R8G8B8)
static LbU32 LbTexel(float grey, float a)
{
    return (LbU32)(LbSat(a) * 255.0f + 0.5f) << 24 | (LbU32)(LbSat(grey) * 255.0f + 0.5f) * 0x010101u;
}
static float LbPix(int x, int y) { return (float)(LbHash((LbU32)(x + 9) * 0x9E3779B1u ^ (LbU32)(y + 9) * 0x85EBCA77u) & 0xFFFFu) * (1.0f / 65535.0f); }
static void LbFogRows(LbU32 *px, int y0, int y1)
{
    // old runs: drops have wiped crooked lines clear; the same marks come back with every breath. x, top, bottom, half width (texels)
    static const float kRun[5][4] = { { 62, 150, 330, 3.4f }, { 129, 214, 384, 4.4f }, { 187, 118, 268, 3.0f }, { 262, 206, 352, 3.6f }, { 336, 236, 400, 2.8f } };
    static float s_row[3][LB_AW + 2], s_big[LB_AW / 4 + 1];
    int x, y, r, k;
    for (k = 0; k < 2; ++k)
        for (x = 0; x < LB_AW + 2; ++x) s_row[(y0 + k) % 3][x] = LbPix(x, y0 + k);
    for (y = y0; y < y1; ++y) {
        const float *a = s_row[y % 3], *b = s_row[(y + 1) % 3], *c = s_row[(y + 2) % 3];
        float cx[5], hw[5], on[5], lat[2][24], fy = (float)y / 24.0f, wy;
        int iy = (int)fy;
        for (x = 0; x < LB_AW + 2; ++x) s_row[(y + 2) % 3][x] = LbPix(x, y + 2);
        for (r = 0; r < 5; ++r) {
            const float *q = kRun[r], t = (float)y - q[1], sn = sinf((float)y * 0.071f + q[0]);
            cx[r] = q[0] + 7.0f * (LbFbm((float)y / 58.0f, q[0], 17u, 2) - 0.5f) + 1.2f * sinf((float)y / 31.0f + q[0]);
            hw[r] = q[3] * (0.72f + 0.45f * sn * sn) * (0.6f + 0.4f * LbSat(t / (q[2] - q[1])));
            on[r] = LbSat(t / 22.0f) * LbSat((q[2] - (float)y) / 2.0f);
            {   // the drop at its end
                const float e = ((float)y - (q[2] - 2.0f)) / (q[3] * 2.0f);
                if (e > -1.0f && e < 1.0f) {
                    const float w = q[3] * 1.65f * sqrtf(1.0f - e * e);
                    if (w > hw[r] || on[r] < 1.0f) hw[r] = w > 0.6f ? w : 0.6f, on[r] = 1.0f;
                }
            }
        }
        // the small clots of the fog: one noise octave at 24 texels, its lattice made once a row
        wy = fy - (float)iy, wy = wy * wy * (3.0f - 2.0f * wy);
        for (k = 0; k < 24; ++k) lat[0][k] = LbLat(k, iy, 71u), lat[1][k] = LbLat(k, iy + 1, 71u);
        for (k = 0; k <= LB_AW / 4; ++k) s_big[k] = LbFbm((float)(k * 4) / 120.0f, (float)y / 100.0f, 3u, 2);  // the big clouds, every 4th texel
        for (x = 0; x < LB_AW; ++x) {
            const float fine = ((a[x] + a[x + 2] + c[x] + c[x + 2]) * 0.0625f + (a[x + 1] + b[x] + b[x + 2] + c[x + 1]) * 0.125f + b[x + 1] * 0.25f - 0.5f) * 1.1f;
            const float fx = (float)x / 24.0f;
            const int ix = (int)fx;
            float wx = fx - (float)ix, clot, run = 0.0f, edge = 0.0f, big;
            wx = wx * wx * (3.0f - 2.0f * wx);
            clot = (lat[0][ix] * (1.0f - wx) + lat[0][ix + 1] * wx) * (1.0f - wy) + (lat[1][ix] * (1.0f - wx) + lat[1][ix + 1] * wx) * wy;
            big = s_big[x >> 2] + (s_big[(x >> 2) + 1] - s_big[x >> 2]) * (float)(x & 3) * 0.25f;
            for (r = 0; r < 5; ++r) {
                float d = (float)x - cx[r], q;
                if (on[r] <= 0.0f || d > 20.0f || d < -20.0f) continue;
                d = (d < 0.0f ? -d : d) / hw[r];
                q = d * d;
                q = on[r] * (d < 1.6f ? expf(-q * q) : 0.0f);
                if (q > run) run = q;
                q = (d - 1.45f) / 0.42f;
                q = on[r] * expf(-q * q);
                if (q > edge) edge = q;
            }
            px[y * LB_AW + x] = LbTexel(0.5f + fine * 0.13f + 0.13f * edge * (1.0f - run),
                                        (0.62f + 0.38f * LbSmooth(0.28f, 0.72f, 0.65f * big + 0.35f * clot) + fine * 0.62f) * (1.0f - 0.82f * run));
        }
    }
}
static void LbSmallParts(LbU32 *px)
{
    static float s_d[LB_DOT_H][LB_DOT_W];
    int i, j, k, x, y;
    for (y = LB_FOG_H; y < LB_AH; ++y)
        for (x = 0; x < LB_AW; ++x) px[y * LB_AW + x] = 0x00808080u;
    memset(s_d, 0, sizeof s_d);
    for (i = 0; i < 2100; ++i) {  // fine condensation: many small drops, few larger ones (radius in texels of 1.5 px)
        const LbU32 h = 0x9000u + (LbU32)i * 8u;
        const float a = LbRnd(h) * LB_DOT_W, b = LbRnd(h + 1u) * LB_DOT_H, u = LbRnd(h + 2u), rr = 0.65f + 2.0f * u * u * u * u, m = 0.45f + 0.55f * LbRnd(h + 3u);
        const int n = (int)(rr * 1.6f) + 1, ia = (int)a, ib = (int)b;
        for (j = ib - n; j <= ib + n; ++j)
            for (k = ia - n; k <= ia + n; ++k) {
                const float q = (((float)k - a) * ((float)k - a) + ((float)j - b) * ((float)j - b)) / (rr * rr);
                const float v = q < 3.2f ? m * expf(-q * sqrtf(q)) : 0.0f;
                float *o = &s_d[(j + LB_DOT_H) % LB_DOT_H][(k + LB_DOT_W) % LB_DOT_W];
                if (v > *o) *o = v;
            }
    }
    for (y = -2; y < LB_DOT_H + 2; ++y)  // + 2 wrapped texels round the tile; each drop has a lit and a shaded side
        for (x = -2; x < LB_DOT_W + 2; ++x) {
            const float *a = s_d[(y - 1 + LB_DOT_H) % LB_DOT_H], *b = s_d[(y + 1 + LB_DOT_H) % LB_DOT_H];
            const int m = (x + LB_DOT_W) % LB_DOT_W, l = (m + LB_DOT_W - 1) % LB_DOT_W, r = (m + 1) % LB_DOT_W;
            const float e = b[l] + 2.0f * b[m] + b[r] - a[l] - 2.0f * a[m] - a[r], d = s_d[(y + LB_DOT_H) % LB_DOT_H][m];
            px[(LB_DOT_Y + y) * LB_AW + LB_DOT_X + x] = LbTexel(0.5f + 0.17f * e, d * LbSat(0.72f + 0.34f * e));  // (the light sits on the lit side)
        }
    for (i = 0; i < 4; ++i) {
        float u0, v0;
        LbCell(i, &u0, &v0);
        for (y = 0; y < 60; ++y)
            for (x = 0; x < 60; ++x) {
                const float u = ((float)x + 0.5f) / 30.0f - 1.0f, v = ((float)y + 0.5f) / 30.0f - 1.0f;
                LbU32 *o = &px[((int)v0 + y) * LB_AW + (int)u0 + x];
                if (i == 3) {
                    const float e = LbSat(1.12f * expf(-(u * u + v * v) * 5.0f) - 0.12f);
                    *o = LbTexel(0.5f, e);
                } else {
                    const float an = atan2f(v, u), q = sqrtf(u * u + v * v) / (0.86f + (i ? 0.05f * sinf(2.0f * an + (float)i * 2.1f) + 0.035f * sinf(3.0f * an + (float)i) : 0.0f));
                    const float al = 1.0f - LbSmooth(0.80f, 1.0f, q), e = (q - 0.84f) / 0.14f, rim = expf(-e * e);
                    *o = LbTexel(0.5f - 0.26f * rim * (0.6f - 0.4f * v) * al, al);
                }
            }
    }
}
static void LbAtlasPart(LbU32 *px, int part)
{
    if (part < LB_BUILD_N - 1) LbFogRows(px, LB_FOG_H * part / (LB_BUILD_N - 1), LB_FOG_H * (part + 1) / (LB_BUILD_N - 1));
    else LbSmallParts(px);
}
#endif
