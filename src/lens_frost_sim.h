// ================================================================ v3.93 FROST Lens Effect Frost: ice on the lens (the simulation)
// Pure C (no D3D, no game memory): included by lens_frost.inc and by test/lens_frost_test.c. Coordinates are 720-line px (y down;
// the width is 720 x the aspect). Three parts:
//   LfrBuild*  the two textures, made once in slices (LfrBuildSlice: one plume, or a part of the ice, per call);
//   LfrPlan    where the plumes stand: a seeded growth, another one after each reset; each plume stops where it meets another;
//   LfrAdvance the amount of ice g (0 .. 1) in fixed 1/120 s steps: about 20 s to full, back in about 4 s while running;
//   LfrWalk    the quads of a frame. One pass per layer does what the draft did in three (refraction, modulate, additive): the
//              frame copy x 2 x the diffuse grey, then + (texel - 0.5) (ADDSIGNED), blended by texture alpha x vertex alpha.
#ifndef LENS_FROST_SIM_H
#define LENS_FROST_SIM_H
#include <math.h>
#include <string.h>

#define LFR_HZ       120
#define LFR_MAXSTEPS 60       // steps a frame at most (0.5 s)
#define LFR_GROW_S   20.0f    // from nothing to full while standing or walking
#define LFR_BACK_S   4.0f     // from full to nothing while running
#define LFR_RUN0     0.25f    // LensDrive.run: below = the cold wins, above LFR_RUN1 = the full retreat
#define LFR_RUN1     0.75f
#define LFR_EASE_S   0.35f    // the rate follows its target over this (no jerk at a start or a stop)
#define LFR_PLUMES   420      // plumes at most
#define LFR_PIECES   1060     // pieces of all plumes at most (the budget: 2500 quads a frame with the ice film)
#define LFR_ROWS     6        // points of a plume's path
#define LFR_CELL     40.0f    // the ice film's mesh
#define LFR_NX       66       // ... at most (2560 units = 32:9)
#define LFR_NY       18
#define LFR_FILMN    3        // shifted samples of the film (frosted glass)
#define LFR_GW       330      // the occupancy grid of the plan (8 units)
#define LFR_GH       90
#define LFR_AW       1024     // the plume atlas: 6 plumes of 256 x 512, each also at 1/2 and 1/4 (LfrWalk takes the size that fits)
#define LFR_AH       1024
#define LFR_FW       512      // the ice film's tile (wraps)
#define LFR_TILE     540.0f   // ... over this many units
#define LFR_BIG      6
#define LFR_FULL     1.42f    // g x this = the plan's clock (every plume is grown at g = 1)

enum { LFR_LOOK_NONE, LFR_LOOK_DARK /*Thermal: cold, no light*/, LFR_LOOK_NIGHT /*Night Vision, Night Mono, Infrared: brighter*/ };

typedef struct {
    float x[LFR_ROWS], y[LFR_ROWS], nx[LFR_ROWS], ny[LFR_ROWS];  // path (root first) and its unit normals
    float hw, len, t0, dt, al;
    unsigned char cell, flip, n;  // n = pieces when grown
} LfrPlume;
typedef struct {
    unsigned seed;
    int planned, count, step;
    float w;                  // the width the plan was made for
    float g, rate, wet;       // the ice; its speed per second; 1 = melting
    double acc;               // seconds not yet stepped
    int nx, ny;
    float d[(LFR_NX + 1) * (LFR_NY + 1)], n[(LFR_NX + 1) * (LFR_NY + 1)];  // the film's arrival and thickness
    LfrPlume p[LFR_PLUMES];
} LfrState;
typedef struct {
    float x[4], y[4], sx[4], sy[4], u[4], v[4], a[4];  // corners as RnPush2; sx, sy = where the frame copy is read (units)
    float c;                                           // the diffuse grey: the copy is drawn at 2 x this
} LfrQuad;
typedef void (*LfrEmit)(void *ctx, const LfrQuad *q);

// ---------------------------------------------------------------- small maths
static float LfrSat(float x) { return x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x; }
static float LfrSmooth(float a, float b, float x)
{
    const float t = LfrSat((x - a) / (b - a));
    return t * t * (3.0f - 2.0f * t);
}
static unsigned LfrHash(unsigned a)
{
    a ^= a >> 16, a *= 0x7FEB352Du, a ^= a >> 15, a *= 0x846CA68Bu, a ^= a >> 16;
    return a;
}
static float LfrH01(int x, int y, unsigned s) { return (float)(LfrHash((unsigned)x * 73856093u ^ (unsigned)y * 19349663u ^ s * 83492791u) >> 8) / 16777216.0f; }
static float LfrRnd(unsigned *s) { *s += 0x9E3779B9u; return (float)(LfrHash(*s) >> 8) / 16777216.0f; }
static float LfrRange(unsigned *s, float a, float b) { return a + (b - a) * LfrRnd(s); }
static float LfrGauss(unsigned *s) { return (LfrRnd(s) + LfrRnd(s) + LfrRnd(s) + LfrRnd(s) - 2.0f) * 1.732f; }
static float LfrNoise(float x, float y, unsigned s, int wrap)  // smooth value noise; wrap > 0: the lattice repeats after it
{
    int ix = (int)floorf(x), iy = (int)floorf(y), jx, jy;
    float fx = x - (float)ix, fy = y - (float)iy, a, b;
    fx = fx * fx * (3.0f - 2.0f * fx), fy = fy * fy * (3.0f - 2.0f * fy);
    jx = ix + 1, jy = iy + 1;
    if (wrap > 0) ix = (ix % wrap + wrap) % wrap, iy = (iy % wrap + wrap) % wrap, jx = (jx % wrap + wrap) % wrap, jy = (jy % wrap + wrap) % wrap;
    a = LfrH01(ix, iy, s) * (1.0f - fx) + LfrH01(jx, iy, s) * fx;
    b = LfrH01(ix, jy, s) * (1.0f - fx) + LfrH01(jx, jy, s) * fx;
    return a * (1.0f - fy) + b * fy;
}

// ---------------------------------------------------------------- the textures (made once, in slices)
typedef struct {
    int slice;                               // the next slice; LFR_SLICES = finished
    float h[256 * 512], b[256 * 512];        // the cell in work
    float line[512];
    unsigned char ice[LFR_FW * LFR_FW];      // the film's needles
    unsigned atlas[LFR_AW * LFR_AH], film[LFR_FW * LFR_FW];  // A8R8G8B8
} LfrBuild;
#define LFR_FILMSL 16
#define LFR_SLICES (LFR_BIG * 2 + 1 + LFR_FILMSL)

static void LfrCellRect(int cell, int lv, int *x, int *y, int *w, int *h)  // lv 0 full, 1 half, 2 quarter
{
    *w = 256 >> lv, *h = 512 >> lv;
    if (lv == 0) *x = (cell & 3) * 256, *y = (cell >> 2) * 512;
    else if (lv == 1) *x = 512 + (cell & 3) * 128, *y = 512 + (cell >> 2) * 256;
    else *x = 768 + (cell & 3) * 64, *y = 768 + (cell >> 2) * 128;
}
static void LfrLine(float *h, int w, int hh, float x0, float y0, float x1, float y1, float r0, float r1, float v0, float v1)
{   // a tapering line, antialiased, kept as the maximum
    const float dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy + 1e-6f, m = (r0 > r1 ? r0 : r1) + 1.0f;
    int ax = (int)floorf((x0 < x1 ? x0 : x1) - m), bx = (int)ceilf((x0 > x1 ? x0 : x1) + m), ay = (int)floorf((y0 < y1 ? y0 : y1) - m),
        by = (int)ceilf((y0 > y1 ? y0 : y1) + m), x, y;
    if (ax < 0) ax = 0;
    if (ay < 0) ay = 0;
    if (bx > w - 1) bx = w - 1;
    if (by > hh - 1) by = hh - 1;
    for (y = ay; y <= by; ++y)
        for (x = ax; x <= bx; ++x) {
            const float px = (float)x + 0.5f - x0, py = (float)y + 0.5f - y0, t = LfrSat((px * dx + py * dy) / l2);
            const float ex = px - t * dx, ey = py - t * dy, r = r0 + (r1 - r0) * t, d2 = ex * ex + ey * ey;
            float c;
            if (d2 >= (r + 0.5f) * (r + 0.5f)) continue;
            c = r + 0.5f - sqrtf(d2);
            if (c > 1.0f) c = 1.0f;
            if (c > 2.0f * r) c = 2.0f * r;  // thinner than a texel: fainter
            c *= v0 + (v1 - v0) * t;
            if (c > h[y * w + x]) h[y * w + x] = c;
        }
}
static void LfrBarb(LfrBuild *o, int w, int h, unsigned *s, float x, float y, float a, float len, float wd, float val, int side, int lv, float k)
{   // one barb that bends towards the tip of its parent; first-order barbs carry barbules
    const int n = (int)(len / (5.0f * k)) < 3 ? 3 : (int)(len / (5.0f * k)) > 24 ? 24 : (int)(len / (5.0f * k));
    const float cur = (float)side * LfrRange(s, 0.25f, 0.95f);
    float px[25], py[25], an[25], at;
    int i, sd;
    px[0] = x, py[0] = y;
    for (i = 0; i < n; ++i) {
        an[i] = a + cur * powf((float)i / (float)n, 1.3f) + 0.05f * LfrGauss(s);
        px[i + 1] = px[i] + len / (float)n * cosf(an[i]), py[i + 1] = py[i] - len / (float)n * sinf(an[i]);
    }
    for (i = 0; i < n; ++i) {
        const float t0 = (float)i / (float)n, t1 = (float)(i + 1) / (float)n;
        LfrLine(o->h, w, h, px[i], py[i], px[i + 1], py[i + 1], 0.5f * wd * (1.0f - 0.65f * t0), 0.5f * wd * (1.0f - 0.65f * t1),
                val * (1.0f - 0.6f * t0), val * (1.0f - 0.6f * t1));
    }
    if (lv >= 2) return;
    at = k * LfrRange(s, 2.5f, 6.0f), sd = LfrRnd(s) < 0.5f ? -1 : 1;
    while (at < len * 0.96f) {
        const float f = at / len * (float)n, rest = len - at;
        i = (int)f < n - 1 ? (int)f : n - 1;
        if (LfrRnd(s) > 0.10f) {
            float l = rest * LfrRange(s, 0.22f, 0.55f);
            const float fr = f - (float)i;
            if (l > 19.0f * k) l = 19.0f * k * LfrRange(s, 0.8f, 1.1f);
            LfrBarb(o, w, h, s, px[i] + (px[i + 1] - px[i]) * fr, py[i] + (py[i + 1] - py[i]) * fr, an[i] + (float)sd * LfrRange(s, 0.65f, 1.0f), l,
                    wd * 0.70f, val * 0.80f, -sd, lv + 1, k);
        }
        sd = -sd, at += 3.6f * k * LfrRange(s, 0.5f, 1.2f);
    }
}
static void LfrStem(int w, int h, float bend, float wob, float v, float *x, float *y)
{
    *x = 0.5f * (float)w + bend * (float)w * sinf(v * 2.6f) * v + (float)w * 0.010f * sinf(v * 17.0f + wob);
    *y = (float)h * (0.995f - 0.975f * v);
}
static void LfrFern(LfrBuild *o, int cell)  // one plume into o->h, the root at the bottom
{
    const int w = 256, h = 512;
    int i, sd;
    unsigned s = 0x5EED1000u + (unsigned)cell * 977u;
    float k, bend, wob, broad;
    k = (float)h / 256.0f;
    memset(o->h, 0, sizeof(float) * (size_t)(w * h));
    bend = LfrRange(&s, -0.10f, 0.10f), wob = LfrRange(&s, 0.0f, 6.0f);
    broad = cell & 1 ? 0.60f : 0.74f;  // slender and broad ones
    for (i = 0; i < 60; ++i) {
        const float a = (float)i / 60.0f, b = (float)(i + 1) / 60.0f, wa = k * 0.80f * (1.25f * (1.0f - a) + 0.45f), wb = k * 0.80f * (1.25f * (1.0f - b) + 0.45f);
        float ax, ay, bx, by;
        LfrStem(w, h, bend, wob, a, &ax, &ay), LfrStem(w, h, bend, wob, b, &bx, &by);
        LfrLine(o->h, w, h, ax, ay, bx, by, wa, wb, 0.80f * (1.0f - 0.35f * a), 0.80f * (1.0f - 0.35f * b));
    }
    for (sd = -1; sd <= 1; sd += 2) {
        float v = LfrRange(&s, 0.0f, 0.02f);
        const float ph = LfrRange(&s, 0.0f, 90.0f);
        while (v < 0.97f) {
            const float env = (0.50f + 1.3f * v < 1.0f ? 0.50f + 1.3f * v : 1.0f) * powf(1.0f - v, 0.60f);
            const float big = 0.52f + 0.62f * LfrNoise(v * 7.0f + ph, (float)sd * 3.0f, 11u + (unsigned)cell, 0) + (LfrRnd(&s) < 0.12f ? 0.20f : 0.0f);
            float ax, ay, bx, by, a;
            LfrStem(w, h, bend, wob, v, &ax, &ay), LfrStem(w, h, bend, wob, v + 0.02f, &bx, &by);
            a = atan2f(-(by - ay), bx - ax);
            LfrBarb(o, w, h, &s, ax, ay, a - (float)sd * LfrRange(&s, 0.62f, 0.98f), (float)w * broad * env * big * LfrRange(&s, 0.70f, 1.05f),
                    2.4f, 0.95f, sd, 1, k);  // (the large cells are drawn at about half size at 720 lines)
            v += LfrRange(&s, 0.018f, 0.044f);
        }
    }
}
static void LfrBox(LfrBuild *o, int w, int h, int r)  // o->b: a box blur of radius r, both ways
{
    const float inv = 1.0f / (float)(2 * r + 1);
    int x, y;
    for (y = 0; y < h; ++y) {
        float *p = o->b + y * w, sum = 0.0f;
        for (x = 0; x <= r && x < w; ++x) sum += p[x];
        for (x = 0; x < w; ++x) {
            o->line[x] = sum * inv;
            if (x + r + 1 < w) sum += p[x + r + 1];
            if (x - r >= 0) sum -= p[x - r];
        }
        memcpy(p, o->line, sizeof(float) * (size_t)w);
    }
    for (x = 0; x < w; ++x) {
        float *p = o->b + x, sum = 0.0f;
        for (y = 0; y <= r && y < h; ++y) sum += p[y * w];
        for (y = 0; y < h; ++y) {
            o->line[y] = sum * inv;
            if (y + r + 1 < h) sum += p[(y + r + 1) * w];
            if (y - r >= 0) sum -= p[(y - r) * w];
        }
        for (y = 0; y < h; ++y) p[y * w] = o->line[y];
    }
}
static unsigned LfrArgb(float a, float light, float blue)  // the texel: 0.5 + the light it adds (a little blue)
{
    const int A = (int)(LfrSat(a) * 255.0f + 0.5f), R = (int)(LfrSat(0.5f + light * (1.0f - 0.10f * blue)) * 255.0f + 0.5f),
              G = (int)(LfrSat(0.5f + light) * 255.0f + 0.5f), B = (int)(LfrSat(0.5f + light * (1.0f + 0.10f * blue)) * 255.0f + 0.5f);
    return (unsigned)A << 24 | (unsigned)R << 16 | (unsigned)G << 8 | (unsigned)B;
}
static void LfrFernStore(LfrBuild *o, int cell)  // relief, the soft body between the barbs, the cell's edges faded out
{
    int x0, y0, w, h, x, y, lv;
    LfrCellRect(cell, 0, &x0, &y0, &w, &h);
    memcpy(o->b, o->h, sizeof(float) * (size_t)(w * h));
    LfrBox(o, w, h, h / 128), LfrBox(o, w, h, h / 128), LfrBox(o, w, h, h / 100);
    for (y = 0; y < h; ++y)
        for (x = 0; x < w; ++x) {
            const float *p = o->h + y * w + x;
            const int l = x > 0 ? -1 : 0, r = x < w - 1 ? 1 : 0, t = y > 0 ? -w : 0, b = y < h - 1 ? w : 0;
            const float e = 0.5f * (p[r] - p[l] + p[b] - p[t]);  // lit from the upper left
            const float ex = (float)(x < w - 1 - x ? x : w - 1 - x) / ((float)w * 0.07f), ey = (float)(y < h - 1 - y ? y : h - 1 - y) / ((float)h * 0.035f);
            const float win = LfrSmooth(0.0f, 1.0f, ex) * LfrSmooth(0.0f, 1.0f, ey), hv = p[0], body = o->b[y * w + x] * 0.40f;
            o->atlas[(y0 + y) * LFR_AW + x0 + x] = LfrArgb((hv * 0.92f + body) * win, 0.140f + 0.50f * hv * hv - 0.22f * e, 1.0f);
        }
    for (lv = 1; lv <= 2; ++lv) {  // the smaller sizes: 2 x 2 texels each, the light weighted by the alpha
        int sx, sy, sw, sh;
        LfrCellRect(cell, lv - 1, &sx, &sy, &sw, &sh), LfrCellRect(cell, lv, &x0, &y0, &w, &h);
        for (y = 0; y < h; ++y)
            for (x = 0; x < w; ++x) {
                const unsigned *p = &o->atlas[(sy + 2 * y) * LFR_AW + sx + 2 * x], c[4] = { p[0], p[1], p[LFR_AW], p[LFR_AW + 1] };
                unsigned a = 0, r = 0, g = 0, b = 0, i;
                for (i = 0; i < 4; ++i) {
                    const unsigned q = (c[i] >> 24) + 1u;
                    a += q, r += q * (c[i] >> 16 & 255u), g += q * (c[i] >> 8 & 255u), b += q * (c[i] & 255u);
                }
                o->atlas[(y0 + y) * LFR_AW + x0 + x] = ((a - 2u) / 4u) << 24 | ((r + a / 2u) / a) << 16 | ((g + a / 2u) / a) << 8 | ((b + a / 2u) / a);
            }
    }
}
static void LfrIceNeedles(LfrBuild *o)  // short needles in loose fans, wrapping; each half drawn in a corner of o->h, kept in o->ice
{
    unsigned s = 0x1CE5u;
    int c, i, x, y;
    memset(o->ice, 0, sizeof o->ice);
    for (c = 0; c < 150; ++c) {
        const float cx = LfrRange(&s, 0.0f, (float)LFR_FW), cy = LfrRange(&s, 0.0f, (float)LFR_FW), a0 = LfrRange(&s, 0.0f, 6.28f), sp = LfrRange(&s, 0.25f, 1.2f);
        const int n = 5 + (int)(LfrRnd(&s) * 8.0f);
        for (i = 0; i < n; ++i) {
            const float a = a0 + sp * LfrGauss(&s), len = LfrRange(&s, 8.0f, 42.0f), v = LfrRange(&s, 0.25f, 0.80f), m = a + 0.25f * LfrGauss(&s);
            float x0 = cx, y0 = cy;
            int j;
            for (j = 0; j < 2; ++j) {  // a small window is drawn, then laid into the wrapping tile
                const float b = j ? m : a, x1 = x0 + 0.5f * len * cosf(b), y1 = y0 + 0.5f * len * sinf(b), ox = floorf(x0 < x1 ? x0 : x1) - 2.0f, oy = floorf(y0 < y1 ? y0 : y1) - 2.0f;
                memset(o->h, 0, 28 * 28 * sizeof(float));  // (half a needle is at most 21 long)
                LfrLine(o->h, 28, 28, x0 - ox, y0 - oy, x1 - ox, y1 - oy, j ? 0.42f : 0.62f, j ? 0.22f : 0.42f, j ? v * 0.8f : v, j ? v * 0.35f : v * 0.8f);
                for (y = 0; y < 28; ++y)
                    for (x = 0; x < 28; ++x)
                        if (o->h[y * 28 + x] > 0.0f) {
                            unsigned char *q = &o->ice[(((int)oy + y) & (LFR_FW - 1)) * LFR_FW + (((int)ox + x) & (LFR_FW - 1))];
                            const int k = (int)(o->h[y * 28 + x] * 255.0f);
                            if (k > *q) *q = (unsigned char)(k > 255 ? 255 : k);
                        }
                x0 = x1, y0 = y1;
            }
        }
    }
}
static void LfrIceRows(LfrBuild *o, int y0, int y1)  // the film: mottled rime, fine grains, the needles
{
    const int M = LFR_FW - 1;
    int x, y, i;
    for (y = y0; y < y1; ++y)
        for (x = 0; x < LFR_FW; ++x) {
            float base = 0.0f, amp = 1.0f, sum = 0.0f, gr, ne, e, a;
            for (i = 0; i < 4; ++i) {
                const int wr = 5 << i;
                base += amp * LfrNoise((float)x * (float)wr / (float)LFR_FW, (float)y * (float)wr / (float)LFR_FW, 31u + (unsigned)i, wr), sum += amp, amp *= 0.5f;
            }
            base = LfrSmooth(0.30f, 0.72f, base / sum);
            gr = LfrNoise((float)x * 0.5f, (float)y * 0.5f, 77u, LFR_FW / 2) * 0.6f + LfrH01(x, y, 78u) * 0.4f;
            gr = LfrSmooth(0.52f, 0.86f, gr);
            ne = (float)o->ice[y * LFR_FW + x] / 255.0f;
            e = (float)((int)o->ice[y * LFR_FW + ((x + 1) & M)] - (int)o->ice[y * LFR_FW + ((x - 1) & M)] + (int)o->ice[((y + 1) & M) * LFR_FW + x] -
                        (int)o->ice[((y - 1) & M) * LFR_FW + x]) / 510.0f;
            a = 0.24f + 0.44f * base + 0.26f * gr * (0.4f + 0.6f * base) + 0.42f * ne;
            o->film[y * LFR_FW + x] = LfrArgb(a, 0.150f + 0.045f * base + 0.090f * gr + 0.17f * ne - 0.12f * e, 1.0f);
        }
}
static int LfrBuildSlice(LfrBuild *o)  // one slice; 1 = everything is made
{
    const int k = o->slice;
    if (k >= LFR_SLICES) return 1;
    if (k < 2 * LFR_BIG) {
        if (k & 1) LfrFernStore(o, k >> 1);
        else LfrFern(o, k >> 1);
    } else if (k == 2 * LFR_BIG) {
        LfrIceNeedles(o);
    } else {
        const int r = k - (2 * LFR_BIG + 1), n = LFR_FW / LFR_FILMSL;
        LfrIceRows(o, r * n, (r + 1) * n);
    }
    return ++o->slice >= LFR_SLICES;
}

// ---------------------------------------------------------------- the plan
// how far the ice reaches from the edge at this place: most in the corners, unequal
static float LfrReach(const LfrState *s, float x, float y)
{
    static const float kC[4] = { 1.0f, 0.70f, 0.74f, 1.06f };
    const float hx = 1.25f * (s->w < 1280.0f ? s->w / 1280.0f : 1.0f + 0.5f * (s->w / 1280.0f - 1.0f));
    const unsigned t = LfrHash(s->seed ^ 0xC04Eu) & 3u;  // which corner is the coldest changes with the seed
    float r = 0.0f;
    int i;
    for (i = 0; i < 4; ++i) {
        const float dx = (x - (i & 1 ? s->w : 0.0f)) / hx, dy = y - (i & 2 ? 720.0f : 0.0f), q = (dx * dx + dy * dy) / (255.0f * 255.0f);
        const float k = kC[(unsigned)i ^ t] * expf(-q);
        if (k > r) r = k;
    }
    return r;
}
static void LfrPlan(LfrState *s, float w)
{
    static unsigned short occ[LFR_GH][LFR_GW];  // (the game thread only)
    unsigned rs = LfrHash(s->seed ^ 0xF205u);
    const float per = 2.0f * (w + 720.0f);
    const int first = (int)(420.0f * per / 4000.0f), tries = (int)(2600.0f * per / 4000.0f);
    const float gx = w / (float)LFR_GW > 8.0f ? w / (float)LFR_GW : 8.0f;
    int n, i, j, pieces = 0;
    s->w = w, s->planned = 1, s->count = 0;
    memset(s->p, 0, sizeof s->p);
    memset(occ, 0, sizeof occ);
    for (n = 0; n < tries && s->count < LFR_PLUMES && pieces < LFR_PIECES - 5; ++n) {
        const float at = LfrRange(&rs, 0.0f, per), jig = n > first ? LfrRange(&rs, 0.0f, 150.0f) : LfrRange(&rs, -14.0f, 4.0f), st = 9.0f;
        const float u1 = LfrRnd(&rs), u2 = LfrRnd(&rs), u3 = LfrRnd(&rs), u4 = LfrRnd(&rs);
        float px[40], py[40], a, c, k, len, got = 0.0f, wd, dist, big;
        int np = 1;
        LfrPlume *p = &s->p[s->count];
        if (at < w) px[0] = at, py[0] = jig, a = 1.5708f;
        else if (at < w + 720.0f) px[0] = w - jig, py[0] = at - w, a = 3.14159f;
        else if (at < 2.0f * w + 720.0f) px[0] = at - w - 720.0f, py[0] = 720.0f - jig, a = -1.5708f;
        else px[0] = jig, py[0] = at - 2.0f * w - 720.0f, a = 0.0f;
        k = LfrReach(s, px[0], py[0]);
        if ((n > first && k < 0.30f) || u1 > 0.25f + k) continue;
        len = (52.0f + 190.0f * k) * (0.5f + 0.65f * u2) * (n > first ? 0.6f : 1.0f);
        a += 1.7f * (u3 - 0.5f), c = 2.4f * (u4 - 0.5f);
        while (got < len && np < 40) {
            const float x = px[np - 1] + st * cosf(a), y = py[np - 1] + st * sinf(a);
            const int ix = (int)floorf(x / gx), iy = (int)floorf(y / 8.0f);
            a += c * st / len;
            if (fabsf(x - 0.5f * w) < 195.0f && fabsf(y - 360.0f) < 280.0f) break;  // the character's place stays clear (4:3)
            if (ix >= 0 && ix < LFR_GW && iy >= 0 && iy < LFR_GH && occ[iy][ix] && got > 12.0f) break;
            px[np] = x, py[np] = y, ++np, got += st;
        }
        if (got < 34.0f) continue;
        wd = got * LfrRange(&rs, 0.50f, 0.66f);
        for (i = 0; i < np; ++i) {  // what it covers
            const float v = (float)i / (float)np;
            float r = wd * 0.21f * powf(1.0f - v, 0.6f);
            int x, y, x0, x1, y0, y1;
            if (r < 4.0f) r = 4.0f;
            x0 = (int)((px[i] - r) / gx) - 1, x1 = (int)((px[i] + r) / gx) + 1, y0 = (int)((py[i] - r) / 8.0f) - 1, y1 = (int)((py[i] + r) / 8.0f) + 1;
            for (y = y0 < 0 ? 0 : y0; y <= y1 && y < LFR_GH; ++y)
                for (x = x0 < 0 ? 0 : x0; x <= x1 && x < LFR_GW; ++x) {
                    const float dx = ((float)x + 0.5f) * gx - px[i], dy = (float)y * 8.0f + 4.0f - py[i];
                    if (dx * dx + dy * dy < r * r) occ[y][x] = (unsigned short)(s->count + 1);
                }
        }
        for (i = 0; i < LFR_ROWS; ++i) {
            const float f = (float)i * (float)(np - 1) / (float)(LFR_ROWS - 1);
            const int q = (int)f < np - 2 ? (int)f : np - 2;
            p->x[i] = px[q] + (px[q + 1] - px[q]) * (f - (float)q), p->y[i] = py[q] + (py[q + 1] - py[q]) * (f - (float)q);
        }
        for (i = 0; i < LFR_ROWS; ++i) {
            const int q0 = i > 0 ? i - 1 : 0, q1 = i < LFR_ROWS - 1 ? i + 1 : i;
            const float dx = p->x[q1] - p->x[q0], dy = p->y[q1] - p->y[q0], l = sqrtf(dx * dx + dy * dy) + 1e-6f;
            p->nx[i] = -dy / l, p->ny[i] = dx / l;
        }
        dist = px[0] < w - px[0] ? px[0] : w - px[0];
        if (py[0] < dist) dist = py[0];
        if (720.0f - py[0] < dist) dist = 720.0f - py[0];
        if (dist < 0.0f) dist = 0.0f;
        big = LfrSmooth(150.0f, 230.0f, got);
        p->len = got, p->hw = 0.5f * wd;
        p->cell = (unsigned char)(int)(LfrRnd(&rs) * ((float)LFR_BIG - 0.001f));
        p->flip = LfrRnd(&rs) < 0.5f;
        p->n = (unsigned char)(got < 60.0f ? 2 : got < 110.0f ? 3 : got < 170.0f ? 4 : 5);
        p->t0 = 0.62f * (1.0f - LfrSat(k)) * LfrRange(&rs, 0.6f, 1.1f) + dist / 260.0f + LfrRange(&rs, 0.0f, 0.13f) + 0.24f * big;
        p->dt = LfrRange(&rs, 0.30f, 0.46f);
        if (p->t0 + p->dt > LFR_FULL) p->t0 = LFR_FULL - p->dt;
        p->al = LfrRange(&rs, 0.65f, 1.05f) * (1.0f - 0.30f * big) * (0.42f + 0.65f * LfrSat(0.35f + k));
        pieces += p->n;
        ++s->count;
    }
    // the ice film: when it reaches each mesh point, and how thick it is there
    s->nx = (int)(w / LFR_CELL + 0.5f), s->ny = LFR_NY;
    if (s->nx > LFR_NX) s->nx = LFR_NX;
    if (s->nx < 8) s->nx = 8;
    for (j = 0; j <= s->ny; ++j)
        for (i = 0; i <= s->nx; ++i) {
            const float x = w * (float)i / (float)s->nx, y = 720.0f * (float)j / (float)s->ny;
            const float nz = (LfrNoise(x / 170.0f, y / 170.0f, s->seed ^ 31u, 0) + 0.5f * LfrNoise(x / 85.0f, y / 85.0f, s->seed ^ 32u, 0) +
                              0.25f * LfrNoise(x / 42.0f, y / 42.0f, s->seed ^ 33u, 0)) / 1.75f;
            float e = x < w - x ? x : w - x;
            if (y < e) e = y;
            if (720.0f - y < e) e = 720.0f - y;
            s->d[j * (LFR_NX + 1) + i] = e / (26.0f + 215.0f * LfrReach(s, x, y) + 34.0f * nz);
            s->n[j * (LFR_NX + 1) + i] = 0.72f + 0.5f * nz;
        }
}

// ---------------------------------------------------------------- the ice in time
static void LfrReset(LfrState *s, unsigned seed)
{
    s->seed = seed, s->planned = 0, s->count = 0, s->step = 0;
    s->g = s->wet = 0.0f, s->rate = 1.0f / LFR_GROW_S, s->acc = 0.0;
}
static void LfrAdvance(LfrState *s, float dt, float run, float w)
{
    int n;
    float want, melt;
    if (!(w >= 320.0f)) w = 320.0f;
    if (w > LFR_CELL * (float)LFR_NX) w = LFR_CELL * (float)LFR_NX;
    if (!s->planned || fabsf(s->w - w) > 1.0f) LfrPlan(s, w);  // (another screen shape: the same ice, laid out again)
    if (!(dt > 0.0f)) return;
    if (!(run >= 0.0f)) run = 0.0f;
    s->acc += dt > 0.5f ? 0.5 : (double)dt;
    n = (int)(s->acc * LFR_HZ + 1.0 / 64.0);  // (the 1/64: a sum of rounded frame times still counts the step it stands on)
    if (n > LFR_MAXSTEPS) n = LFR_MAXSTEPS;
    s->acc -= (double)n / LFR_HZ;
    melt = LfrSmooth(LFR_RUN0, LFR_RUN1, run);
    want = 1.0f / LFR_GROW_S + (-1.0f / LFR_BACK_S - 1.0f / LFR_GROW_S) * melt;
    while (n-- > 0) {
        ++s->step;
        s->rate += (want - s->rate) * (1.0f / (LFR_EASE_S * LFR_HZ));
        s->wet += (melt - s->wet) * (1.0f / (LFR_EASE_S * LFR_HZ));
        s->g += s->rate / LFR_HZ;
        if (s->g < 0.0f) s->g = 0.0f;
        if (s->g > 1.0f) s->g = 1.0f;
    }
}

// ---------------------------------------------------------------- the draw
// part 0 = the ice film (u, v of the wrapping tile), 1 = the plumes (u, v of the atlas). unit = px per unit. Returns the quads emitted.
static int LfrWalk(const LfrState *s, int part, int look, float strength, float unit, LfrEmit emit, void *ctx)
{
    const float g = s->g, soft = 1.0f - 0.35f * s->wet;
    const float ks = strength < 0.0f ? 0.0f : strength > 1.5f ? 1.5f : strength;
    LfrQuad q;
    int i, j, m, k, out = 0;
    if (!s->planned || g <= 0.0f || ks <= 0.0f) return 0;
    if (part == 0) {
        static const float kA[LFR_FILMN] = { 0.80f, 0.56f, 0.42f };
        const float gain = soft * ks * (look == LFR_LOOK_NIGHT ? 1.2f : look == LFR_LOOK_DARK ? 1.25f : 1.0f), front = 1.25f * g > 0.05f ? 1.25f * g : 0.05f;
        float al[(LFR_NX + 1) * (LFR_NY + 1)];
        for (j = 0; j <= s->ny; ++j)
            for (i = 0; i <= s->nx; ++i) {
                const int o = j * (LFR_NX + 1) + i;
                const float t = LfrSat(1.0f - s->d[o] / front);
                al[o] = t * sqrtf(t) * LfrSat(3.0f * g) * s->n[o] * gain;
            }
        q.c = look == LFR_LOOK_DARK ? 0.12f : 0.46f;
        for (m = 0; m < LFR_FILMN; ++m)
            for (j = 0; j < s->ny; ++j)
                for (i = 0; i < s->nx; ++i) {
                    float top = 0.0f;
                    for (k = 0; k < 4; ++k) {
                        const float a = al[(j + (k >> 1)) * (LFR_NX + 1) + i + (k & 1)] * kA[m];
                        q.a[k] = a > 1.0f ? 1.0f : a;
                        if (a > top) top = a;
                    }
                    if (top < 0.006f) continue;
                    for (k = 0; k < 4; ++k) {
                        const int vi = i + (k & 1), vj = j + (k >> 1);
                        const float x = s->w * (float)vi / (float)s->nx, y = 720.0f * (float)vj / (float)s->ny, an = 2.1f * (float)m;
                        q.x[k] = x, q.y[k] = y;
                        q.sx[k] = x + 5.0f * cosf(an) + 15.0f * (LfrH01(vi, vj, 40u + (unsigned)m) - 0.5f);
                        q.sy[k] = y + 5.0f * sinf(an) + 15.0f * (LfrH01(vi, vj, 50u + (unsigned)m) - 0.5f);
                        q.u[k] = (x * 0.93f + y * 0.37f) / LFR_TILE + 0.37f * (float)(s->seed & 7u), q.v[k] = (y * 0.93f - x * 0.37f) / LFR_TILE + 4.0f;
                    }
                    emit(ctx, &q), ++out;
                }
        return out;
    }
    q.c = look == LFR_LOOK_DARK ? 0.17f : look == LFR_LOOK_NIGHT ? 0.66f : 0.56f;
    for (i = 0; i < s->count; ++i) {
        const LfrPlume *p = &s->p[i];
        const float t = (g * LFR_FULL - p->t0) / p->dt;  // 0 = the first bud .. 1 = grown
        const float al = p->al * soft * ks * (look == LFR_LOOK_NIGHT ? 1.35f : 1.0f), tip = 1.42f * t;  // the tip runs ahead, the barbs follow it
        const int full = t >= 1.0f;
        float rx[2][2], ry[2][2], ru[2], rv[2], ra[2] = { 0, 0 }, hx[2], hy[2];
        int cx, cy, cw, ch, row;
        if (t <= 0.01f) continue;
        k = p->len * unit > 330.0f ? 0 : p->len * unit > 165.0f ? 1 : 2;  // no mip maps: the size next to the one on the screen
        LfrCellRect(p->cell, k, &cx, &cy, &cw, &ch);
        ru[0] = ((float)cx + (p->flip ? (float)cw - 0.5f : 0.5f)) / (float)LFR_AW, ru[1] = ((float)cx + (p->flip ? 0.5f : (float)cw - 0.5f)) / (float)LFR_AW;
        for (row = 0; row <= p->n; ++row) {  // the rows stand still (only alpha and width move): nothing jumps when a plume is grown
            const float v = (float)row / (float)p->n, fr = v * (float)(LFR_ROWS - 1);
            const int c = (int)fr < LFR_ROWS - 2 ? (int)fr : LFR_ROWS - 2, e = row & 1;
            const float f = fr - (float)c, x = p->x[c] + (p->x[c + 1] - p->x[c]) * f, y = p->y[c] + (p->y[c + 1] - p->y[c]) * f;
            const float wd = p->hw * (full ? 1.0f : 0.70f + 0.30f * LfrSmooth(-0.10f, 0.42f, tip - v));
            hx[e] = p->nx[c] + (p->nx[c + 1] - p->nx[c]) * f, hy[e] = p->ny[c] + (p->ny[c + 1] - p->ny[c]) * f;
            rx[e][0] = x + hx[e] * wd, ry[e][0] = y + hy[e] * wd, rx[e][1] = x - hx[e] * wd, ry[e][1] = y - hy[e] * wd;
            rv[e] = ((float)(cy + ch) - 0.5f - v * ((float)ch - 1.0f)) / (float)LFR_AH;
            ra[e] = (full ? 1.0f : LfrSmooth(0.0f, 0.40f, tip - v)) * al;
            if (ra[e] > 1.0f) ra[e] = 1.0f;
            if (!row || (ra[0] < 0.004f && ra[1] < 0.004f)) continue;
            for (k = 0; k < 4; ++k) {
                const int r = k < 2 ? !e : e, sd = k & 1;
                const float o = sd ? 6.0f : -6.0f;  // the two sides bend the light apart, as a ridge of ice does
                q.x[k] = rx[r][sd], q.y[k] = ry[r][sd], q.u[k] = ru[sd], q.v[k] = rv[r], q.a[k] = ra[r];
                q.sx[k] = q.x[k] + hx[r] * o + 4.0f, q.sy[k] = q.y[k] + hy[r] * o - 5.0f;
            }
            emit(ctx, &q), ++out;
        }
    }
    return out;
}
#endif
