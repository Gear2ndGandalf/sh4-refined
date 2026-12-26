// ================================================================ v3.86 PV2: the depth of a paused scene, for its preview (pure)
// Preview Live shows a pause's own picture, and that picture has the fog, the lamp glow under it and the depth of field of the frame
// baked in: the rows could not be judged on it. pvlive.inc keeps two small things from that frame, taken BEFORE its fog and blur: the
// scene's picture and its depth. This file holds the rules: where the depth map's PVV_N quads lie, how the map read back becomes the
// codes of pvdepth_sim.h, the camera and the lamps of the light grid, when the page takes the kept picture, and the DDS header's
// record of a fog or blur inside an F7 picture. Pure C: included by pvlive.inc and test\pvlive_sim_test.c.
#ifndef PVLIVE_SIM_H
#define PVLIVE_SIM_H
#include "pvdepth_sim.h"

#define PVV_N 128                  // depth quads (one draw each, once a pause): the map's steps
#define PVV_W 1280                 // the kept picture and its depth are at most this large
#define PVV_H 720
#define PVV_MARK 0x5Au             // every texel's green: a read back that lost it is not our map
#define PVV_LAMPS 12               // the light grid's lamps kept (the game adds at most 12)
#define PVV_A_FAR 32               // the light grid's draw 0x433C70: its far colours blended at 0x10 x 2, its near ones added at 0x36 x 2
#define PVV_A_NEAR 108             // (tools\dof_fog_preview386.py A_FAR / A_NEAR)

// the depth map's size: the picture's own rule (screenfx.inc FxPrevShrink: whole pixels, so F7's .depth fits its picture)
static void PvvMapSize(int w, int h, int *ow, int *oh)
{
    int f = 1;
    while (w / f > PVV_W || h / f > PVV_H) ++f;
    *ow = w / f, *oh = h / f;
}
static void PvvPicSize(int w, int h, int *ow, int *oh)  // the kept picture's: as large as fits, its shape kept
{
    float k = 1.0f;
    if ((float)w * k > (float)PVV_W) k = (float)PVV_W / (float)w;
    if ((float)h * k > (float)PVV_H) k = (float)PVV_H / (float)h;
    *ow = (int)((float)w * k + 0.5f), *oh = (int)((float)h * k + 0.5f);
    if (*ow < 1) *ow = 1;
    if (*oh < 1) *oh = 1;
}

// ---------------------------------------------------------------- the quads' depths
// W[i]: the view depth of quad i, near to far. They lie where ANY fog of the rows rises (both styles, every level and density, on
// this frame's own anchor and her depth), so each step of the map is an equal, small step of the steepest of them; a share goes to
// an even spread (Infrared Vision's lamp, depth of field, the wisps).
#define PVV_G 384
#define PVV_EVEN 0.25f
static void PvvPlan(const PvdInfo *in, float W[PVV_N])
{
    float d[PVV_G], prev[FOGW_N], sum = 0.0f, acc = 0.0f;
    FogCurveT c[FOGW_N];
    int i, j, k, n;
    for (n = 0; n < FOGW_N; ++n) {  // v3.89 FA: the four weights (was the 50 curves of v3.87's rows)
        const FogWeightT wt = FogWeightPick(n);
        PvdCurveW(in, &wt, 1.0f, &c[n]), prev[n] = FogCurveAt(&c[n], PVD_W0);
    }
    for (i = 0; i < PVV_G; ++i) {
        const float w = PVD_W0 * expf((float)(i + 1) / (float)PVV_G * logf(PVD_W1 / PVD_W0));
        d[i] = 0.0f;
        for (j = 0; j < n; ++j) {
            const float a = FogCurveAt(&c[j], w), s = fabsf(a - prev[j]);
            if (s > d[i]) d[i] = s;
            prev[j] = a;
        }
        sum += d[i];
    }
    if (!(sum > 0.0f)) sum = 1.0f;
    for (i = 0; i < PVV_G; ++i) d[i] = d[i] / sum * (1.0f - PVV_EVEN) + PVV_EVEN / (float)PVV_G;
    for (i = k = 0; i < PVV_G && k < PVV_N; ++i) {
        const float b = acc + d[i];
        while (k < PVV_N && (float)(k + 1) / (float)(PVV_N + 1) <= b) {
            const float t = ((float)(k + 1) / (float)(PVV_N + 1) - acc) / d[i];
            W[k++] = PVD_W0 * expf(((float)i + t) / (float)PVV_G * logf(PVD_W1 / PVD_W0));
        }
        acc = b;
    }
    for (; k < PVV_N; ++k) W[k] = PVD_W1;  // (rounding only)
}
// the colour quad i writes: blue = how many quads the pixel lies behind; the hole quad (no scene depth) adds red
static unsigned PvvColour(int i) { return 0xFF000000u | PVV_MARK << 8 | (unsigned)(i + 1); }
#define PVV_CLEAR (0xFF000000u | PVV_MARK << 8)
#define PVV_HOLE (0xFFFF0000u | PVV_MARK << 8 | PVV_N)

// the map read back (X8R8G8B8, w x h; used as scratch) -> depth codes. holeW: the no-depth pixels' depth when the room's probe
// knows it (<= 0: the farthest depth with a real share of this picture). 0 = not our map, or no depth in it at all
#define PVV_SMOOTH 4               // texels each way: neighbours one step apart are averaged, so a wall has no steps
static int PvvDecode(unsigned *px, int w, int h, const float W[PVV_N], float holeW, unsigned short *code, float *holes)
{
    const int n = w * h;
    int i, x, y, k, bad = 0, nh = 0, used = 0, far_ = 0, hc;
    unsigned hist[PVV_N + 1], real = 0, tail = 0;
    float lut[PVV_N + 2];
    memset(hist, 0, sizeof hist);
    for (i = 0; i < n; ++i) {
        const unsigned g = px[i] >> 8 & 255u, r = px[i] >> 16 & 255u, b = px[i] & 255u;
        int a = (int)b;
        if (g + 2 < PVV_MARK || g > PVV_MARK + 2 || b > PVV_N + 1u) ++bad;
        if (r >= 128) {  // (an edge texel is the side that has most of it)
            px[i] = 255u, ++nh;
            continue;
        }
        if (r) a = (int)(((float)b - (float)r / 255.0f * (float)PVV_N) / (1.0f - (float)r / 255.0f) + 0.5f);
        a = a < 0 ? 0 : a > PVV_N ? PVV_N : a;
        px[i] = (unsigned)a, ++hist[a], ++real;
    }
    *holes = n > 0 ? (float)nh / (float)n : 1.0f;
    for (i = 0; i <= PVV_N; ++i) used += hist[i] > 0;
    if (n <= 0 || bad * 100 > n || real * 20u < (unsigned)n || used < 3) return 0;  // (a flat map says nothing)
    for (i = PVV_N; i > 0; --i)
        if ((tail += hist[i]) * 100u >= real) { far_ = i; break; }
    for (i = 0; i <= PVV_N; ++i) {
        const float a = i ? W[i - 1] : PVD_W0, b = i < PVV_N ? W[i] : PVD_W1;
        lut[i] = logf(sqrtf(a * b) / PVD_W0) / logf(PVD_W1 / PVD_W0) * (float)(PVD_CODES - 1);
    }
    lut[PVV_N + 1] = lut[PVV_N];
    hc = holeW > 0.0f ? PvdWCode(holeW) : (int)(lut[far_] + 0.5f);
    for (y = 0; y < h; ++y) {  // along the row: the mean (x 256) of the neighbours at most one step away, into bits 8 .. 23
        unsigned *p = px + (size_t)y * (size_t)w;
        for (x = 0; x < w; ++x) {
            const int a = (int)(p[x] & 255u);
            int s = 0, m = 0;
            if (a == 255) continue;
            for (k = x - PVV_SMOOTH < 0 ? 0 : x - PVV_SMOOTH; k <= x + PVV_SMOOTH && k < w; ++k) {
                const int b = (int)(p[k] & 255u);
                if (b - a <= 1 && a - b <= 1) s += b, ++m;
            }
            p[x] |= (unsigned)(s * 256 / m) << 8;
        }
    }
    for (y = 0; y < h; ++y)
        for (x = 0; x < w; ++x) {
            const unsigned *p = px + (size_t)y * (size_t)w + x;
            const int a = (int)(*p & 255u);
            int s = 0, m = 0, v, c;
            if (a == 255) {
                code[(size_t)y * (size_t)w + x] = (unsigned short)hc;
                continue;
            }
            for (k = y - PVV_SMOOTH < 0 ? 0 : y - PVV_SMOOTH; k <= y + PVV_SMOOTH && k < h; ++k) {
                const unsigned q = px[(size_t)k * (size_t)w + x];
                const int b = (int)(q & 255u);
                if (b - a <= 1 && a - b <= 1) s += (int)(q >> 8), ++m;
            }
            v = s / m;
            c = (int)(lut[v >> 8] + (lut[(v >> 8) + 1] - lut[v >> 8]) * (float)(v & 255) / 256.0f + 0.5f);
            code[(size_t)y * (size_t)w + x] = (unsigned short)(c < 0 ? 0 : c >= PVD_CODES ? PVD_CODES - 1 : c);
        }
    return 1;
}

// ---------------------------------------------------------------- the camera
// the game's view and projection matrices (row vectors) + her feet, her view depth pw (0: none, or she is not drawn: noPl) and her
// figure on the picture (fractions) -> the facts pvdepth_sim.h's camera is rebuilt from. 1 = usable
static int PvvInfo(const float V[16], const float P[16], const float feet[3], float pw, const float foot[2], const float head[2], int figOk,
                   unsigned stage, PvdInfo *in)
{
    float yaw, pitch, s2, vy, vz;
    int ys, i;
    memset(in, 0, sizeof *in);
    for (i = 0; i < 16; ++i)
        if (!FogFin(V[i]) || !FogFin(P[i])) return 0;
    if (!(fabsf(P[11]) > 0.5f) || !(fabsf(P[5]) > 1e-4f) || !FogCamAngles(V, &yaw, &pitch, &ys)) return 0;
    in->stage = stage & 255u, in->tanY = fabsf(P[11] / P[5]), in->pitch = pitch;
    in->foot[0] = in->head[0] = 0.5f, in->foot[1] = 0.9f, in->head[1] = 0.4f;
    if (!(pw >= 100.0f) || !(pw <= 10000.0f)) in->flags |= PVD_F_NOPL, in->pw = FOG_PW_FALLBACK;
    else in->pw = pw;
    s2 = V[4] * V[4] + V[5] * V[5] + V[6] * V[6];
    if (!(s2 > 1e-8f) || !(s2 < 1e8f) || !FogFin(feet[0] + feet[1] + feet[2])) return 0;
    vy = (feet[0] * V[1] + feet[1] * V[5] + feet[2] * V[9] + V[13]) * (V[5] < 0.0f ? -1.0f : 1.0f);  // (down)
    vz = feet[0] * V[2] + feet[1] * V[6] + feet[2] * V[10] + V[14];
    in->eyeH = vy * cosf(pitch) + vz * sinf(pitch);
    if (!(in->eyeH > -5000.0f) || !(in->eyeH < 5000.0f)) in->eyeH = 0.0f;
    if (figOk && FogFin(foot[0] + foot[1] + head[0] + head[1]) && fabsf(foot[0]) < 2.0f && fabsf(foot[1]) < 2.0f && fabsf(head[0]) < 2.0f &&
        fabsf(head[1]) < 2.0f)
        in->foot[0] = foot[0], in->foot[1] = foot[1], in->head[0] = head[0], in->head[1] = head[1];
    else in->flags |= PVD_F_NOFIG;
    return PvdInfoOk(in);
}

// ---------------------------------------------------------------- the light grid's lamps (unit LT: each dimmed at its own depth)
typedef struct { float v[3], len, w, strength, rgb[3]; } PvvLampT;  // its direction in view space (z: depth), its distance, LT's lamp depth, colour before any fog
typedef struct { int n; float p0, p5; PvvLampT l[PVV_LAMPS]; } PvvLampsT;  // p0 p5: the projection / its w column
static float PvvLampWeight(const float d[3], const PvvLampT *l, int close_)  // one lamp on one grid ray (0x433550's numbers)
{
    const float range = close_ ? 1200.0f : 4000.0f, a = l->len > range ? range / l->len : 1.0f, att = close_ ? a * a - 0.15f : a + 0.5f;
    const float x = l->v[0], y = l->v[1], z = l->v[2];
    float cx, cy, cz, t;
    if (!(att > 0.0f) || !(d[0] * x + d[1] * y + d[2] * z > 0.0f)) return 0.0f;
    cx = y * d[2] - z * d[1], cy = z * d[0] - x * d[2], cz = x * d[1] - y * d[0];
    t = 1.0f - sqrtf(cx * cx + cy * cy + cz * cz) * 1.5f * (l->len / range + 1.0f);
    if (!(t > 0.0f)) return 0.0f;
    t = t * t * sqrtf(l->strength > 0.0f ? l->strength : 0.0f) * att;
    return t > 1.0f ? 1.0f : t;
}
static float PvvCellY(int c, int r) { return (((float)r + ((c & 1) ? -0.25f : 0.25f)) * 48.484848f - 42.6666f) / 448.0f; }  // fraction of the height
// the 17 x 12 cells under a fog (c NULL: none; ir: Infrared Vision's lamp): what the game's grid and Scatter would read
// lampP: v3.89 FB: a lamp's glow x T ^ lampP (2: the fog of the rows; Smog, Black Fog have their own)
static void PvvCells(const PvvLampsT *L, const FogCurveT *c, const FogPlanT *ir, float lampP, FogGridCopyT *g)
{
    static const float kCh[3] = { 1.0f, 0.9f, 0.77f };
    float t2[PVV_LAMPS];
    int i, col, r, ch;
    memset(g, 0, sizeof *g);
    if (L->n <= 0 || !(fabsf(L->p0) > 1e-4f) || !(fabsf(L->p5) > 1e-4f)) return;
    for (i = 0; i < L->n; ++i) t2[i] = lampP == 2.0f ? FogLampK(FogLampT(c, ir, L->l[i].w)) : powf(FogLampT(c, ir, L->l[i].w), lampP);
    for (col = 0; col < FOG_GRID_COLS; ++col)
        for (r = 0; r < FOG_GRID_ROWS; ++r) {
            float d[3], k, s[2][3] = { { 0 } };
            d[0] = ((float)col / 8.0f - 1.0f) / L->p0, d[1] = (1.0f - 2.0f * PvvCellY(col, r)) / L->p5, d[2] = 1.0f;
            k = 1.0f / sqrtf(d[0] * d[0] + d[1] * d[1] + 1.0f);
            d[0] *= k, d[1] *= k, d[2] *= k;
            for (i = 0; i < L->n; ++i) {
                const float n = PvvLampWeight(d, &L->l[i], 1) * t2[i], f = PvvLampWeight(d, &L->l[i], 0) * t2[i];
                for (ch = 0; ch < 3; ++ch) s[0][ch] += n * L->l[i].rgb[ch], s[1][ch] += f * L->l[i].rgb[ch];
            }
            for (ch = 0; ch < 3; ++ch) {
                float a = s[0][ch] > 0.0f ? 80.0f * sqrtf(s[0][ch]) : 0.0f, b = s[1][ch] > 0.0f ? 80.0f * sqrtf(s[1][ch]) : 0.0f;
                a = a > 230.0f ? 230.0f : a, b = b > 230.0f ? 230.0f : b;
                g->near_[col * FOG_GRID_ROWS + r][ch] = (unsigned char)((float)(int)a * kCh[ch]);
                g->far_[col * FOG_GRID_ROWS + r][ch] = (unsigned char)((float)(int)b * kCh[ch]);
            }
        }
}

// ---------------------------------------------------------------- which picture the page shows
// fog / dof: the look the page's rows ask for (0: none) and what the pause's own picture has baked in (fog < 0: a fog of its own that
// no row stands for, e.g. half faded in)
enum { PVVS_SAME, PVVS_FRESH, PVVS_NOPIC, PVVS_NODEPTH, PVVS_N };
static const char *const kPvvState[PVVS_N] = {
    "the pause's own picture (it has these rows' look already)", "the picture kept before the fog and the blur, with these rows' look drawn over it",
    "the pause's own picture: none was kept without its fog", "the pause's own picture: its depth was not kept" };
static int PvvState(int wantFog, int wantDof, int hasFog, int hasDof, int havePic, int haveDepth, int haveBand)
{
    if (wantFog == hasFog && wantDof == hasDof) return PVVS_SAME;
    if (!havePic) return PVVS_NOPIC;
    if ((wantFog && !haveDepth) || (wantDof && !haveDepth && !haveBand)) return PVVS_NODEPTH;
    return PVVS_FRESH;
}

// ---------------------------------------------------------------- an F7 picture's own record: "PVFG" + bits at bytes 48 .. 55
#define PVV_TAG 0x47465650u        // "PVFG" (dwReserved1[4..5], after "PVSH" + its state; every DDS reader ignores them)
enum { PVVB_FOG = 1, PVVB_DOF = 2 };
static void PvvTagWrite(unsigned char *hdr, int bits) { PvlWr32(hdr + 48, PVV_TAG), PvlWr32(hdr + 52, (PvlU32)bits & 3u); }
static int PvvTagRead(const unsigned char *d, size_t n)  // the bits (0: none, or a picture without the record)
{
    if (!d || n < 128 || memcmp(d, "DDS ", 4) || PvlRd32(d + 4) != 124 || PvlRd32(d + 48) != PVV_TAG) return 0;
    return (int)(PvlRd32(d + 52) & 3u);
}
#endif
