// v3.86 U3: draws a HstBatch into memory the way Direct3D 8 does it (pixel centres on whole numbers, top-left rule, gouraud, texture x
// diffuse, linear filter with linear mips, ONE / INVSRCALPHA, the grey mode's luma), for hudplus_dump.c and hudplus_test.c. Needs hudstyle_sim.h.
#ifndef HUDPLUS_RASTER_H
#define HUDPLUS_RASTER_H
#include <stdlib.h>
typedef struct { int n; unsigned char *p; } RMip;     // B G R A
typedef struct { RMip m[6]; } RTex;
typedef struct { int w, h; float *p; } RImg;          // R G B, 0..1
static void RAtlas(RTex *t, int style)
{
    int l, y, x, k;
    t->m[0].n = 1024, t->m[0].p = (unsigned char *)malloc(1024 * 1024 * 4);
    for (y = 0; y < 1024; ++y) HstAtlasRow(style, y, (unsigned *)t->m[0].p + y * 1024);
    for (l = 1; l < 6; ++l) {
        const int n = 1024 >> l, m = 2 * n;
        const unsigned char *s = t->m[l - 1].p;
        unsigned char *d = (unsigned char *)malloc((size_t)n * n * 4);
        for (y = 0; y < n; ++y)
            for (x = 0; x < n; ++x)
                for (k = 0; k < 4; ++k)
                    d[(y * n + x) * 4 + k] = (unsigned char)((s[(2 * y * m + 2 * x) * 4 + k] + s[(2 * y * m + 2 * x + 1) * 4 + k] + s[((2 * y + 1) * m + 2 * x) * 4 + k] + s[((2 * y + 1) * m + 2 * x + 1) * 4 + k] + 2) / 4);
        t->m[l].n = n, t->m[l].p = d;
    }
}
static void RSample(const RMip *m, float u, float v, float o[4])   // o = R G B A
{
    const float x = u * (float)m->n - 0.5f, y = v * (float)m->n - 0.5f, fx = x - floorf(x), fy = y - floorf(y);
    const int x0 = (int)floorf(x), y0 = (int)floorf(y), e = m->n - 1;
    int i, k;
    for (k = 0; k < 4; ++k) o[k] = 0.0f;
    for (i = 0; i < 4; ++i) {
        int a = x0 + (i & 1), b = y0 + (i >> 1);
        const float w = (i & 1 ? fx : 1.0f - fx) * (i >> 1 ? fy : 1.0f - fy) / 255.0f;
        const unsigned char *q;
        a = a < 0 ? 0 : a > e ? e : a, b = b < 0 ? 0 : b > e ? e : b, q = m->p + (b * m->n + a) * 4;
        o[0] += w * q[2], o[1] += w * q[1], o[2] += w * q[0], o[3] += w * q[3];
    }
}
static void RDraw(RImg *im, const HstBatch *b, const RTex *tex, int grey, int offX, int offY)   // the image shows the screen from offX, offY on
{
    int i, j, k, x, y;
    for (i = 0; i + 2 < b->n; i += 3) {
        const HstVtx *v[3];
        float c[3][4], area, x0, x1, y0, y1, lod = 0.0f;
        int plain;
        for (j = 0; j < 3; ++j) v[j] = &b->v[i + j];
        area = (v[1]->x - v[0]->x) * (v[2]->y - v[0]->y) - (v[1]->y - v[0]->y) * (v[2]->x - v[0]->x);
        if (area == 0.0f) continue;
        if (area < 0.0f) { const HstVtx *t = v[1]; v[1] = v[2], v[2] = t, area = -area; }
        for (j = 0; j < 3; ++j) for (k = 0; k < 4; ++k) c[j][k] = (float)(v[j]->c >> (k == 3 ? 24 : 16 - 8 * k) & 255) / 255.0f;
        plain = v[0]->u == v[1]->u && v[0]->u == v[2]->u && v[0]->v == v[1]->v && v[0]->v == v[2]->v;
        if (!plain) {
            const float e1x = v[1]->x - v[0]->x, e1y = v[1]->y - v[0]->y, e2x = v[2]->x - v[0]->x, e2y = v[2]->y - v[0]->y;
            const float u1 = v[1]->u - v[0]->u, u2 = v[2]->u - v[0]->u, w1 = v[1]->v - v[0]->v, w2 = v[2]->v - v[0]->v;
            const float ux = (u1 * e2y - u2 * e1y) / area, uy = (u2 * e1x - u1 * e2x) / area, vx = (w1 * e2y - w2 * e1y) / area, vy = (w2 * e1x - w1 * e2x) / area;
            const float a = sqrtf(ux * ux + vx * vx), d = sqrtf(uy * uy + vy * vy);
            lod = logf((a > d ? a : d) * 1024.0f + 1e-6f) / 0.6931472f, lod = lod < 0.0f ? 0.0f : lod > 5.0f ? 5.0f : lod;
        }
        x0 = fminf(v[0]->x, fminf(v[1]->x, v[2]->x)), x1 = fmaxf(v[0]->x, fmaxf(v[1]->x, v[2]->x));
        y0 = fminf(v[0]->y, fminf(v[1]->y, v[2]->y)), y1 = fmaxf(v[0]->y, fmaxf(v[1]->y, v[2]->y));
        for (y = (int)ceilf(y0) < offY ? offY : (int)ceilf(y0); y <= (int)floorf(y1) && y < offY + im->h; ++y)
            for (x = (int)ceilf(x0) < offX ? offX : (int)ceilf(x0); x <= (int)floorf(x1) && x < offX + im->w; ++x) {
                float w[3], q[4], *d = im->p + ((y - offY) * im->w + x - offX) * 3;
                for (j = 0; j < 3; ++j) {
                    const HstVtx *A = v[(j + 1) % 3], *B = v[(j + 2) % 3];
                    const float dx = B->x - A->x, dy = B->y - A->y, e = dx * ((float)y - A->y) - dy * ((float)x - A->x);
                    if (e < 0.0f || (e == 0.0f && !(dy < 0.0f || (dy == 0.0f && dx > 0.0f)))) break;
                    w[j] = e / area;
                }
                if (j < 3) continue;
                for (k = 0; k < 4; ++k) q[k] = w[0] * c[0][k] + w[1] * c[1][k] + w[2] * c[2][k];
                if (!plain) {
                    const float U = w[0] * v[0]->u + w[1] * v[1]->u + w[2] * v[2]->u, V = w[0] * v[0]->v + w[1] * v[1]->v + w[2] * v[2]->v, f = lod - floorf(lod);
                    float s[4], t[4];
                    RSample(&tex->m[(int)lod], U, V, s);
                    if (f > 0.0f && lod < 5.0f) { RSample(&tex->m[(int)lod + 1], U, V, t); for (k = 0; k < 4; ++k) s[k] += (t[k] - s[k]) * f; }
                    if (grey) s[0] = s[1] = s[2] = 0.299f * s[0] + 0.587f * s[1] + 0.114f * s[2];
                    for (k = 0; k < 4; ++k) q[k] *= s[k];
                }
                for (k = 0; k < 3; ++k) { const float r = q[k] + d[k] * (1.0f - q[3]); d[k] = r < 0.0f ? 0.0f : r > 1.0f ? 1.0f : r; }
            }
    }
}
#endif
