// v3.91 DARK: a small vs.1.1 interpreter for the tests (dark_sim_test.c, dark_host_test.c): the tokens as Direct3D 8 takes them, single
// precision, the read rules checked (one constant register and one input register an instruction, as the card's rules ask).
#ifndef DARK_VS11_H
#define DARK_VS11_H
#include <math.h>
#include <string.h>
typedef struct { float pos[4], fog[4], d0[4], t0[4]; int ops, bad; float t1[4], t2[4]; } VsOut;  // v3.92 L6: + t1, t2
static float VsSrcC(const float *r, unsigned t, int c) { const float v = r[(t >> 16 >> (2 * c)) & 3]; return ((t >> 24) & 15) == 1 ? -v : v; }
static void VsRun(const unsigned *p, const float (*cst)[4], const float (*in)[4], VsOut *o)
{
    float r[12][4];
    memset(r, 0, sizeof r), memset(o, 0, sizeof *o);
    o->t0[3] = o->fog[3] = 1.0f;
    if (*p++ != 0xFFFE0101u) { o->bad = 1; return; }
    while (*p != 0xFFFFu) {
        static const int nsrc[12] = { 0, 1, 2, 2, 3, 2, 1, 1, 2, 2, 2, 2 };
        const unsigned op = *p & 0xFFFFu, d = p[1];
        float s[3][4], v[4] = { 0 }, *w;
        int i, c, cr = -1, vr = -1;
        if (op == 0xFFFEu) { p += 1 + (*p >> 16 & 0x7FFF); continue; }
        if (op == 20 && d == 0xC00F0000u && (p[2] >> 28 & 7) == 1 && (p[3] >> 28 & 7) == 2 && (p[3] & 0x1FFF) < 93) {  // v3.92 L6: m4x4 oPos, vN, cM (the game's shadow shader)
            const float *const x = in[p[2] & 3];
            int k;
            for (k = 0; k < 4; ++k) { const float *const m = cst[(p[3] & 0x1FFF) + k]; o->pos[k] = x[0] * m[0] + x[1] * m[1] + x[2] * m[2] + x[3] * m[3]; }
            p += 4, o->ops += 4;
            continue;
        }
        if (op > 11 || op == 0) { o->bad = 2; return; }
        for (i = 0; i < nsrc[op]; ++i) {
            const unsigned t = p[2 + i], ty = t >> 28 & 7, n = t & 0x1FFF;
            const float *from;
            if (ty == 0 && n < 12) from = r[n];
            else if (ty == 1 && n < 16) { from = in[n]; if (vr >= 0 && vr != (int)n) o->bad = 3; vr = (int)n; }
            else if (ty == 2 && n < 96) { from = cst[n]; if (cr >= 0 && cr != (int)n) o->bad = 4; cr = (int)n; }
            else { o->bad = 5; return; }
            for (c = 0; c < 4; ++c) s[i][c] = VsSrcC(from, t, c);
        }
        for (c = 0; c < 4; ++c)
            switch (op) {
            case 1: v[c] = s[0][c]; break;
            case 2: v[c] = s[0][c] + s[1][c]; break;
            case 3: v[c] = s[0][c] - s[1][c]; break;
            case 4: v[c] = s[0][c] * s[1][c] + s[2][c]; break;
            case 5: v[c] = s[0][c] * s[1][c]; break;
            case 6: v[c] = s[0][3] == 1.0f ? 1.0f : 1.0f / s[0][3]; break;
            case 7: v[c] = 1.0f / sqrtf(fabsf(s[0][3])); break;
            case 8: v[c] = s[0][0] * s[1][0] + s[0][1] * s[1][1] + s[0][2] * s[1][2]; break;
            case 9: v[c] = s[0][0] * s[1][0] + s[0][1] * s[1][1] + s[0][2] * s[1][2] + s[0][3] * s[1][3]; break;
            case 10: v[c] = s[0][c] < s[1][c] ? s[0][c] : s[1][c]; break;
            case 11: v[c] = s[0][c] >= s[1][c] ? s[0][c] : s[1][c]; break;
            }
        {
            const unsigned ty = d >> 28 & 7, n = d & 0x1FFF;
            w = ty == 0 && n < 12 ? r[n] : ty == 4 && n == 0 ? o->pos : ty == 4 && n == 1 ? o->fog : ty == 5 && n == 0 ? o->d0 : ty == 6 && n == 0 ? o->t0 : ty == 6 && n == 1 ? o->t1 : ty == 6 && n == 2 ? o->t2 : NULL;
            if (!w) { o->bad = 6; return; }
        }
        for (c = 0; c < 4; ++c) if (d >> 16 >> c & 1) w[c] = v[c];
        p += 2 + nsrc[op], ++o->ops;
    }
}
#endif
