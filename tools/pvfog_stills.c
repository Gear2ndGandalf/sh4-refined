// v3.86 PV: renders the Options preview's fog offline: the page's own maps (src\pvdepth_sim.h) and the draws of src\pvfog.inc done in
// software over a still picture, so every Fog row can be judged without the game. Not part of the DLL.
//   cl /nologo /O2 /MT tools\pvfog_stills.c /Fo<dir>\ /Fe<dir>\pvfog_stills.exe
//   pvfog_stills <picture.dds> <picture.depth> <out.raw> fog density colour complex scatter wisps ground spec [reference] [seconds]
// (the rows' numbers; spec: fog_sim.h FOGX_*; reference 1 = play's own slices / noise strips instead of the page's map). out.raw: BGRX.
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/pvdepth_sim.h"
#include "../src/fogwisp_sim.h"
static unsigned char *Slurp(const char *p, long *n)
{
    FILE *f = fopen(p, "rb");
    unsigned char *b;
    if (!f) exit(printf("cannot read %s\n", p));
    fseek(f, 0, SEEK_END), *n = ftell(f), fseek(f, 0, SEEK_SET);
    b = (unsigned char *)malloc((size_t)*n), fread(b, 1, (size_t)*n, f), fclose(f);
    return b;
}
static unsigned char g_noise[FOG_NOISE_N * FOG_NOISE_N];
static float g_work[FOG_NOISE_N * FOG_NOISE_N];
static float Noise(float u, float v)  // LINEAR, WRAP
{
    const float x = u * FOG_NOISE_N - 0.5f, y = v * FOG_NOISE_N - 0.5f, fx = x - floorf(x), fy = y - floorf(y);
    const int x0 = (int)floorf(x) & 255, y0 = (int)floorf(y) & 255, x1 = (x0 + 1) & 255, y1 = (y0 + 1) & 255;
    const float a = g_noise[y0 * 256 + x0] * (1 - fx) + g_noise[y0 * 256 + x1] * fx, b = g_noise[y1 * 256 + x0] * (1 - fx) + g_noise[y1 * 256 + x1] * fx;
    return (a + (b - a) * fy) / 255.0f;
}
int main(int c, char **v)
{
    long np, nd;
    unsigned char *p, *d, *map, *lamp;
    unsigned short *code;
    float *img, off[FOG_SLICES_MAX][2][2], sec;
    PvlU32 W, H, st;
    PvdInfo in;
    PvdLookT L;
    unsigned rgb, lit[FOG_GRID_ROWS][FOG_GRID_COLS];
    int o[9] = { 0 }, i, k, x, y, ch, s, q, ref;
    FILE *f;
    if (c < 12) return printf("see the head of pvfog_stills.c\n"), 2;
    p = Slurp(v[1], &np), d = Slurp(v[2], &nd), st = PvlPicStamp(p, (size_t)np, &W, &H);
    if (PvdCheck(d, (size_t)nd, W, H, st) != PVLR_OK) return printf("the depth does not fit\n"), 1;
    for (i = 0; i < 8; ++i) o[i] = atoi(v[4 + i]);
    ref = c > 12 ? atoi(v[12]) : 0, sec = c > 13 ? (float)atof(v[13]) : 0.0f;
    code = (unsigned short *)malloc(W * H * 2), map = (unsigned char *)malloc(W * H * 4), lamp = (unsigned char *)malloc(W * H * 4), img = (float *)malloc(W * H * 12);
    PvdDecode(d, (size_t)nd, &in, code);
    for (i = 0; i < (int)(W * H); ++i) for (ch = 0; ch < 3; ++ch) img[i * 3 + ch] = p[128 + i * 4 + ch] / 255.0f;
    FogNoiseFill(FOG_NOISE_SEED, g_noise, g_work);
    PvdLook(&in, o[3], 1, o[0], o[1], o[6], o[7], &L);
    rgb = FogColour(o[2], in.stage, o[7], NULL);
    for (y = 0; y < FOG_GRID_ROWS; ++y)
        for (x = 0; x < FOG_GRID_COLS; ++x) {
            float l[3];
            FogLitSample(&in.grid, x, y, l);
            lit[y][x] = FogLitColour(rgb, l, o[4], o[7], 0);
        }
    for (i = 0; i < FOG_CRV_N; ++i) for (s = 0; s < 2; ++s) {
        float w[2] = { 0, 0 };
        int ax, t;
        for (t = 0; t < (int)(sec * 30); ++t) for (ax = 0; ax < 2; ++ax) w[ax] = FogCplxWindStep(w[ax], i, FOG_CRV_N, s, ax, o[7], 1 / 30.0f);
        FogCplxOffset(i, FOG_CRV_N, s, w, 0.0f, in.pitch, 1, &off[i][s][0], &off[i][s][1]);
    }
    if (L.fog) {
        FogPlanT pl;
        int n = L.passes;
        PvdMap(&L, code, (int)W, (int)H, 0, map, (int)W * 4);
        FogCurvePlan(&L.c, 0, &pl);
        if (ref) n = pl.n;
        for (k = 0; k < n; ++k)
            for (y = 0; y < (int)H; ++y)
                for (x = 0; x < (int)W; ++x) {
                    const float yf = (y + 0.5f) / H, gx = (x + 0.5f) / W * 16, gy = yf * 11;
                    const int cx = gx >= 16 ? 15 : (int)gx, cy = gy >= 11 ? 10 : (int)gy, m = y * W + x;
                    float a, tx = gx - cx, ty = gy - cy, col[3];
                    if (ref) {
                        if (L.ground) {  // v3.89 FA: the slices bent by the floor layer: slice k lies where the ray's fog reaches y[k]
                            FogGroundT gg = L.g;
                            FogRayT ray;
                            gg.p0 = 1.0f / (in.tanY * (float)W / (float)H), gg.f[0] = (2.0f * in.foot[0] - 1.0f) / gg.p0 * in.pw;
                            FogRayMake(&gg, (x + 0.5f) / W, yf, &ray);
                            if (!(FogRayAt(&L.c, &gg, &ray, PvdCodeW(code[m])) > pl.y[k])) continue;
                        } else if (!(PvdCodeW(code[m]) > pl.w[k])) continue;
                        a = (o[3] && k != pl.shut ? pl.n8[k] : pl.b8[k]) / 255.0f;
                    } else a = map[m * 4 + 3] / 255.0f;
                    if (o[3] && !(ref && k == pl.shut)) for (s = 0, q = ref ? (k * FOG_CRV_N / n) : PvdCplxSlice(k); s < 2; ++s)
                        a *= Noise((x + 0.5f) / H * FogCplxRep(q, FOG_CRV_N, s) + off[q][s][0], yf * FogCplxRep(q, FOG_CRV_N, s) + off[q][s][1]);
                    for (ch = 0; ch < 3; ++ch) {
                        const float c00 = (float)(lit[cy][cx] >> 8 * ch & 255), c10 = (float)(lit[cy][cx + 1] >> 8 * ch & 255), c01 = (float)(lit[cy + 1][cx] >> 8 * ch & 255), c11 = (float)(lit[cy + 1][cx + 1] >> 8 * ch & 255);
                        col[ch] = ((c00 * (1 - tx) + c10 * tx) * (1 - ty) + (c01 * (1 - tx) + c11 * tx) * ty) / 255.0f;
                        img[m * 3 + ch] += (col[ch] - img[m * 3 + ch]) * a;
                    }
                }
    }
    if (L.lamp) {
        PvdMap(&L, code, (int)W, (int)H, 1, lamp, (int)W * 4);
        for (i = 0; i < (int)(W * H); ++i) for (ch = 0; ch < 3; ++ch) img[i * 3 + ch] *= 1.0f - lamp[i * 4 + 3] / 255.0f;
    }
    if (o[5]) {  // the wisps: a soft puff stands in for the game's smoke texture
        static WspState ws;
        static WspOut out;
        WspIn wi;
        memset(&wi, 0, sizeof wi);
        ws.seed = 0x57155u;
        wi.dt = 1 / 30.0f, wi.level = o[5], wi.fogLv = o[0] ? FogWeightOld(o[3], o[0], o[1]).level + 1 : 0, wi.ceil = FogWeightOld(o[3], o[0], o[1]).ceil, wi.roomFog = 1, wi.spec = o[7], wi.k = 1, wi.pw = in.pw;
        wi.tanY = in.tanY, wi.tanX = in.tanY * W / H, wi.sgnX = wi.sgnY = 1, wi.figOk = 1;
        wi.fig[0][0] = in.foot[0] * 2 - 1, wi.fig[0][1] = 1 - in.foot[1] * 2, wi.fig[1][0] = in.head[0] * 2 - 1, wi.fig[1][1] = 1 - in.head[1] * 2;
        for (i = 0; i < 150 + (int)(sec * 30); ++i) WspStep(&ws, &wi, o[7] ? kFogSpecK[o[7]] : 1.0f, &out);
        for (k = 0; k < out.n; ++k) {
            const WspSpr *w = &out.q[k];
            const float a = w->a * (1 - FogCurveAt(&L.c, w->w)), X = (w->cx * 0.5f + 0.5f) * W, Y = (0.5f - 0.5f * w->cy) * H, hx = w->hx * 0.5f * W, hy = w->hy * 0.5f * H;
            for (y = 0; y < (int)H; ++y) for (x = 0; x < (int)W; ++x) {
                const float ux = (x + 0.5f - X) / hx, uy = (y + 0.5f - Y) / hy, r = sqrtf(ux * ux + uy * uy);
                float t = r < 1 ? (1 - r) * (1 - r) * (1 + 2 * r) : 0;
                if (!(t > 0)) continue;
                t *= (0.4f + 0.6f * (Noise(ux * 0.2f + k * 0.37f, uy * 0.2f) - 0.75f) * 4) * a * PvdWispVis(w->w, PvdCodeW(code[y * W + x]));
                for (ch = 0; ch < 3; ++ch) img[(y * W + x) * 3 + ch] += ((rgb >> 8 * ch & 255) / 255.0f - img[(y * W + x) * 3 + ch]) * t;
            }
        }
    }
    for (i = 0; i < (int)(W * H); ++i) for (ch = 0; ch < 3; ++ch) { const float t = img[i * 3 + ch] * 255 + 0.5f; map[i * 4 + ch] = (unsigned char)(t < 0 ? 0 : t > 255 ? 255 : t); }
    f = fopen(v[3], "wb"), fwrite(map, 1, W * H * 4, f), fclose(f);
    return 0;
}
