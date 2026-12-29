// v3.103.0 OPTBG: the DXT1 encoder of the Options picture (tools\optbg_make.py builds and runs it; not part of the dll).
//   optbg_dxt in.f32 width height out.dxt1 [decoded.f32]      in.f32: float RGB rows, 0..1
// Each block's two colours are searched for the smallest error, the block's mean weighed more: a dark gradient made of
// blocks that are each a little off is what is seen as bands.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static float g_w5[32], g_w6[64];
#define MEANW 24.0f
static const float kLum[3] = { .9f, 1.3f, .6f };  // the weight of a channel's error
static void Pal(const int e[6], float p[4][3])  // the four colours
{
    int k;
    for (k = 0; k < 3; ++k) {
        const float a = k == 1 ? g_w6[e[k]] : g_w5[e[k]], b = k == 1 ? g_w6[e[3 + k]] : g_w5[e[3 + k]];
        p[0][k] = a, p[1][k] = b, p[2][k] = (2 * a + b) / 3, p[3][k] = (a + 2 * b) / 3;
    }
}
static float Cost(const float t[16][3], const int e[6], unsigned *ix, float stop)
{
    float p[4][3], m[3] = { 0 }, c = 0;
    unsigned x = 0;
    int i, j, k, n = 4;
    Pal(e, p);
    if (e[0] == e[3] && e[1] == e[4] && e[2] == e[5]) n = 1;  // (equal colours: index 3 would be see-through)
    for (i = 0; i < 16; ++i) {
        float best = 1e9f;
        int b = 0;
        for (j = 0; j < n; ++j) {
            float d = 0;
            for (k = 0; k < 3; ++k) { const float q = t[i][k] - p[j][k]; d += kLum[k] * q * q; }
            if (d < best) best = d, b = j;
        }
        c += best, x |= (unsigned)b << 2 * i;
        if (c >= stop) return c;
        for (k = 0; k < 3; ++k) m[k] += t[i][k] - p[b][k];
    }
    for (k = 0; k < 3; ++k) c += kLum[k] * MEANW * m[k] * m[k] / 16;
    *ix = x;
    return c;
}
static int Q(float v, int n) { const int q = (int)(v * n + .5f); return q < 0 ? 0 : q > n ? n : q; }
static void Block(const float t[16][3], unsigned char *o)
{
    float mean[3] = { 0 }, cv[6] = { 0 }, ax[3] = { 1, 1, 1 }, lo = 1e9f, hi = -1e9f, best;
    int i, k, e[6], r, moved = 1;
    unsigned ix = 0, c0, c1;
    for (i = 0; i < 16; ++i) for (k = 0; k < 3; ++k) mean[k] += t[i][k] / 16;
    for (i = 0; i < 16; ++i) {
        const float a = t[i][0] - mean[0], b = t[i][1] - mean[1], c = t[i][2] - mean[2];
        cv[0] += a * a, cv[1] += a * b, cv[2] += a * c, cv[3] += b * b, cv[4] += b * c, cv[5] += c * c;
    }
    for (r = 0; r < 8; ++r) {
        const float a = cv[0] * ax[0] + cv[1] * ax[1] + cv[2] * ax[2], b = cv[1] * ax[0] + cv[3] * ax[1] + cv[4] * ax[2], c = cv[2] * ax[0] + cv[4] * ax[1] + cv[5] * ax[2];
        const float l = sqrtf(a * a + b * b + c * c);
        if (l < 1e-12f) break;
        ax[0] = a / l, ax[1] = b / l, ax[2] = c / l;
    }
    { const float l = sqrtf(ax[0] * ax[0] + ax[1] * ax[1] + ax[2] * ax[2]); for (k = 0; k < 3; ++k) ax[k] /= l; }
    for (i = 0; i < 16; ++i) { float d = 0; for (k = 0; k < 3; ++k) d += (t[i][k] - mean[k]) * ax[k]; if (d < lo) lo = d; if (d > hi) hi = d; }
    for (k = 0; k < 3; ++k) e[k] = Q(mean[k] + ax[k] * hi * .92f, k == 1 ? 63 : 31), e[3 + k] = Q(mean[k] + ax[k] * lo * .92f, k == 1 ? 63 : 31);
    best = Cost(t, e, &ix, 1e9f);
    for (r = 0; r < 10 && moved; ++r)  // one step of one or two values at a time, as long as it gets better
        for (moved = i = 0; i < 6; ++i) {
            int d, j;
            for (d = -1; d <= 1; d += 2) for (j = -1; j < 3; ++j) {
                int f[6];
                unsigned x;
                float c;
                memcpy(f, e, sizeof f), f[i] += d;
                if (j >= 0) { if (i >= 3) break; f[3 + j] -= d; }  // (the two colours apart or together)
                if (f[i] < 0 || f[i] > (i % 3 == 1 ? 63 : 31) || (j >= 0 && (f[3 + j] < 0 || f[3 + j] > (j == 1 ? 63 : 31)))) continue;
                if ((c = Cost(t, f, &x, best)) < best) best = c, ix = x, memcpy(e, f, sizeof e), moved = 1;
            }
        }
    c0 = (unsigned)(e[0] << 11 | e[1] << 5 | e[2]), c1 = (unsigned)(e[3] << 11 | e[4] << 5 | e[5]);
    if (c0 < c1) { const unsigned c = c0; c0 = c1, c1 = c, ix ^= 0x55555555u; }  // four colours need the first above the second
    if (c0 == c1) ix = 0;
    o[0] = (unsigned char)c0, o[1] = (unsigned char)(c0 >> 8), o[2] = (unsigned char)c1, o[3] = (unsigned char)(c1 >> 8);
    for (i = 0; i < 4; ++i) o[4 + i] = (unsigned char)(ix >> 8 * i);
}
static void Decode(const unsigned char *b, float o[16][3])
{
    const unsigned c0 = b[0] | b[1] << 8, c1 = b[2] | b[3] << 8;
    int e[6] = { (int)(c0 >> 11), (int)(c0 >> 5 & 63), (int)(c0 & 31), (int)(c1 >> 11), (int)(c1 >> 5 & 63), (int)(c1 & 31) }, i;
    float p[4][3];
    Pal(e, p);
    for (i = 0; i < 16; ++i) memcpy(o[i], p[b[4 + i / 4] >> 2 * (i % 4) & 3], 12);
}
int main(int c, char **v)
{
    int w, h, x, y, i, j;
    FILE *f;
    float *a, *d = NULL;
    unsigned char *o;
    if (c < 5) return printf("optbg_dxt in.f32 width height out.dxt1 [decoded.f32]\n"), 2;
    w = atoi(v[2]), h = atoi(v[3]);
    for (i = 0; i < 32; ++i) g_w5[i] = (float)(i << 3 | i >> 2) / 255;
    for (i = 0; i < 64; ++i) g_w6[i] = (float)(i << 2 | i >> 4) / 255;
    if (w < 4 || h < 4 || w % 4 || h % 4 || !(a = malloc((size_t)w * h * 12)) || !(o = malloc((size_t)w * h / 2)) || !(d = malloc((size_t)w * h * 12))) return 3;
    if (!(f = fopen(v[1], "rb")) || fread(a, 12, (size_t)w * h, f) != (size_t)w * h) return 4;
    fclose(f);
#pragma omp parallel for private(x, i, j) schedule(dynamic, 8)
    for (y = 0; y < h / 4; ++y) for (x = 0; x < w / 4; ++x) {
        float t[16][3];
        unsigned char *b = o + ((size_t)y * (w / 4) + x) * 8;
        for (j = 0; j < 4; ++j) for (i = 0; i < 4; ++i) memcpy(t[j * 4 + i], a + ((size_t)(y * 4 + j) * w + x * 4 + i) * 3, 12);
        Block(t, b), Decode(b, t);
        for (j = 0; j < 4; ++j) for (i = 0; i < 4; ++i) memcpy(d + ((size_t)(y * 4 + j) * w + x * 4 + i) * 3, t[j * 4 + i], 12);
    }
    if (!(f = fopen(v[4], "wb")) || fwrite(o, 1, (size_t)w * h / 2, f) != (size_t)w * h / 2 || fclose(f)) return 5;
    if (c > 5 && (!(f = fopen(v[5], "wb")) || fwrite(d, 12, (size_t)w * h, f) != (size_t)w * h || fclose(f))) return 6;
    return 0;
}
