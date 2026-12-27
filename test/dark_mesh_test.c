// v3.91 MESH: native test of src\dark_mesh_sim.h (test\build_dark_mesh_test.cmd) over every room model of the game's test copy:
// no crack, the same picture without a light, winding and order, memory and vertices, depth, and how much of a floor the carried light reaches.
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static float g_edge = 250.0f;
#define DM_EDGE g_edge
#include "../src/dark_mesh_sim.h"
#define DATA "data"
static int n, bad, g_everywhere;
static void Chk(int ok, int line, const char *f, ...) { va_list a; ++n; if (ok || ++bad > 30) return; printf("FAIL line %d: ", line), va_start(a, f), vprintf(f, a), va_end(a), puts(""); }
#define T(c, ...) Chk((c) != 0, __LINE__, __VA_ARGS__)
static DmJob J;
static DmReach g_r;
static FflRoom g_t;
static unsigned g_seed = 1;
static float Rnd(void) { g_seed = g_seed * 1664525u + 1013904223u; return (float)(g_seed >> 8) / 16777216.0f; }
static int Floors(const unsigned char *b, unsigned sz)
{
    const unsigned k = *(const unsigned *)b;
    unsigned i, o;
    float ext[4];
    int s;
    g_r.ok = 0;
    if (sz > 64 && k && k < 5000 && 4 + 4 * k < sz)
        for (i = 0; i < k; ++i) {
            o = ((const unsigned *)b)[1 + i];
            if (o + 16 > sz || *(const unsigned short *)(b + o) != 0xFF11 || DsI(b + o + 4) < 8 || DsI(b + o + 4) > 4096) continue;
            for (s = 0; s < 3; ++s) if (!DmReachStep(&g_r, &g_t, b + o, sz - o, s, ext)) return 0;
            return 1;
        }
    return 0;
}
// ---- the cuts of a side, by the triangle that owns it: { the two ends, how it was cut } over a whole room
typedef struct { float a[3], b[3]; unsigned how; int used; } Side;
#define SIDES (1 << 20)
static Side g_side[SIDES];
static int g_shared, g_cutShared;
static unsigned Hash(const void *p, int l) { const unsigned char *b = (const unsigned char *)p; unsigned h = 2166136261u; while (l--) h = (h ^ *b++) * 16777619u; return h; }
typedef struct { int a, b; } Ed;
static Ed g_ed[400000];
static int g_edN;
// walk along a side from a to b over the pieces' own sides: the places met, as a sum. 0 = no way: a hole
static unsigned Walk(int a, int b, int deep)
{
    int i, m = -1;
    for (i = 0; i < g_edN; ++i) if ((g_ed[i].a == a && g_ed[i].b == b) || (g_ed[i].a == b && g_ed[i].b == a)) return 1;
    if (deep > 8) return 0;
    {   // the corner in its middle
        const unsigned key = (unsigned)(a < b ? b : a) << 16 | (unsigned)(a < b ? a : b);
        unsigned h = key * 2654435761u >> 15;
        for (; J.e[h].gen == J.gen; h = (h + 1) & (DM_HASH - 1)) if (J.e[h].key == key) { m = J.e[h].mid; break; }
    }
    if (m < 0) return 0;
    {
        const float *x = J.v[a].p, *y = J.v[b].p, *z = J.v[m].p;
        const int back = DmLess(y, x);
        const unsigned l = Walk(back ? b : a, m, deep + 1), r = Walk(m, back ? a : b, deep + 1);
        if (!l || !r || z[0] != (x[0] + y[0]) * .5f || z[1] != (x[1] + y[1]) * .5f || z[2] != (x[2] + y[2]) * .5f) return 0;
        return (l * 31u + r * 17u + Hash(z, 12)) | 1u << 31;
    }
}
static void Cross(const float *a, const float *b, const float *c, double *o)
{
    const double x[3] = { (double)b[0] - a[0], (double)b[1] - a[1], (double)b[2] - a[2] }, y[3] = { (double)c[0] - a[0], (double)c[1] - a[1], (double)c[2] - a[2] };
    o[0] = x[1] * y[2] - x[2] * y[1], o[1] = x[2] * y[0] - x[0] * y[2], o[2] = x[0] * y[1] - x[1] * y[0];
}
static double Len(const double *v) { return sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
static double g_colWorst, g_uvWorst, g_areaWorst, g_curve[DS_N][3];
static int g_cutTris, g_pieces, g_uncut;
static DsStats g_st;
// one source triangle and the pieces that came of it (strip places from .. to)
static void OneTri(const unsigned short *s, int odd, int from, int to)
{
    const int t[3] = { s[odd], s[!odd], s[2] };
    double w[3], area = 0, whole, nn;
    int i, k, q, pieces = 0;
    Cross(J.v[t[0]].p, J.v[t[1]].p, J.v[t[2]].p, w), whole = Len(w), nn = whole > 0 ? 1 / whole : 0;
    g_edN = 0;
    for (i = from; i + 2 < to; ++i) {
        const unsigned short *u = J.ix + i;
        const int p[3] = { u[i & 1], u[~i & 1], u[2] };
        double v[3];
        if (u[0] == u[1] || u[1] == u[2] || u[0] == u[2]) continue;
        ++pieces;
        Cross(J.v[p[0]].p, J.v[p[1]].p, J.v[p[2]].p, v), area += Len(v);
        if (whole > 200 && Len(v) > 20) T((v[0] * w[0] + v[1] * w[1] + v[2] * w[2]) * nn > .9 * Len(v), "a piece looks the other way");
        for (k = 0; k < 3; ++k) g_ed[g_edN].a = p[k], g_ed[g_edN++].b = p[(k + 1) % 3];
        for (k = 0; k < 3 && whole > 200; ++k) {  // a piece's corner: its place in the triangle, and everything the mean there
            const DmV *const x = &J.v[p[k]], *const A = &J.v[t[0]], *const B = &J.v[t[1]], *const C = &J.v[t[2]];
            double e[3], l[3], d;
            unsigned char o[24];
            if (p[k] < J.nv0) { T(p[k] == t[0] || p[k] == t[1] || p[k] == t[2], "a corner of another triangle"); continue; }
            Cross(x->p, B->p, C->p, e), l[0] = (e[0] * w[0] + e[1] * w[1] + e[2] * w[2]) * nn * nn;
            Cross(A->p, x->p, C->p, e), l[1] = (e[0] * w[0] + e[1] * w[1] + e[2] * w[2]) * nn * nn, l[2] = 1 - l[0] - l[1];
            if (whole < 4000) continue;  // (a needle: its place cannot be told that finely)
            DmOut(&J, p[k], 1, o, NULL);
            for (q = 0; q < 4; ++q) d = fabs(l[0] * A->c[q] + l[1] * B->c[q] + l[2] * C->c[q] - o[12 + q]), g_colWorst = d > g_colWorst ? d : g_colWorst;
            for (q = 0; q < 2; ++q) {
                const double big = fabs(A->t[q]) + fabs(B->t[q]) + fabs(C->t[q]) + 1;
                d = fabs(l[0] * A->t[q] + l[1] * B->t[q] + l[2] * C->t[q] - x->t[q]) / big, g_uvWorst = d > g_uvWorst ? d : g_uvWorst;
            }
            for (q = DS_LOW; q < DS_PITCH; ++q) {  // what the curve on the baked light makes of the finer mesh (without any light of hers), of 255
                double was = 0, is;
                const DmV *const c3[3] = { A, B, C };
                int h;
                float m = DsMax3(o[12], o[13], o[14]) / 255.f;
                for (h = 0; h < 3; ++h) { const float mm = DsMax3(c3[h]->c[0], c3[h]->c[1], c3[h]->c[2]) / 255.f; was += l[h] * mm * DsFactor(&kDsLook[q], DsCurve(&g_st, mm), 0); }
                is = m * DsFactor(&kDsLook[q], DsCurve(&g_st, m), 0), d = 255 * fabs(is - was);
                g_curve[q][0] += d, g_curve[q][1] += 1, g_curve[q][2] = d > g_curve[q][2] ? d : g_curve[q][2];
            }
        }
    }
    T(pieces > 0, "a triangle is gone");
    if (whole > 200) { const double d = fabs(area - whole) / whole; g_areaWorst = d > g_areaWorst ? d : g_areaWorst; T(d < 1e-2, "the pieces' area: %g of %g", area, whole); }
    if (pieces > 1) ++g_cutTris, g_pieces += pieces; else ++g_uncut;
    for (k = 0; k < 3; ++k) {
        const int a = t[k], b = t[(k + 1) % 3];
        const unsigned how = Walk(a, b, 0);
        const float *x = J.v[a].p, *y = J.v[b].p;
        float key[6];
        unsigned h;
        T(how, "a side cannot be walked: a hole");
        if (!memcmp(x, y, 12)) continue;
        if (DmLess(y, x)) { const float *z = x; x = y, y = z; }
        memcpy(key, x, 12), memcpy(key + 3, y, 12);
        for (i = 0; i < 6; ++i) key[i] += 0.0f;
        for (h = Hash(key, 24) & (SIDES - 1); g_side[h].used; h = (h + 1) & (SIDES - 1)) if (!memcmp(g_side[h].a, key, 24)) break;
        if (g_side[h].used) { ++g_shared, g_cutShared += how != 1; T(g_side[h].how == how, "a side is cut in two ways: a crack (%.1f %.1f %.1f)", x[0], x[1], x[2]); }
        else memcpy(g_side[h].a, key, 24), g_side[h].how = how, g_side[h].used = 1;
    }
}
static int Run(const unsigned char *part, int check)
{
    int s;
    J.reach = &g_r, DmStart(&J, part);
    if (!check) { while ((s = DmStep(&J, 500)) < DMS_DONE) {} return s; }
    while ((s = DmStep(&J, 1)) < DMS_CUT) {}
    while (s == DMS_CUT) {
        const int at = J.at, from = J.ni;
        s = DmStep(&J, 1);
        while (s == DMS_CUT && J.sp) s = DmStep(&J, 1);
        if (J.ni > from) OneTri(J.idx + at, at & 1, from > 2 ? from - 2 : 0, J.ni);
    }
    return s;
}
// ---- the carried light on the floor right under it: what the corners of the piece she stands on make of it, against the rule (PITCH's measure)
static double Lit(const float t[3][3], const float *x, const float *lamp, float r, int cut)
{
    float p[3][3], deep[3] = { 0, 0, 0 };
    double w[3], v = 0;
    int i, k;
    memcpy(p, t, sizeof p);
    while (cut && (i = DmSide(&g_r, p[0], p[1], p[2], deep)) >= 0) {
        const int a = i, b = (i + 1) % 3, c = (i + 2) % 3;
        float m[3], md = (deep[a] > deep[b] ? deep[a] : deep[b]) + 1;
        double e[3], f[3];
        for (k = 0; k < 3; ++k) m[k] = (p[a][k] + p[b][k]) * .5f;
        Cross(p[a], m, p[c], e), Cross(x, m, p[c], f);  // on which side of the line m .. c
        if (e[0] * f[0] + e[1] * f[1] + e[2] * f[2] >= 0) memcpy(p[b], m, 12), deep[b] = md;
        else memcpy(p[a], m, 12), deep[a] = md;
    }
    {
        double n0[3], e[3], l;
        Cross(p[0], p[1], p[2], n0), l = n0[0] * n0[0] + n0[1] * n0[1] + n0[2] * n0[2];
        Cross(x, p[1], p[2], e), w[0] = (e[0] * n0[0] + e[1] * n0[1] + e[2] * n0[2]) / l;
        Cross(p[0], x, p[2], e), w[1] = (e[0] * n0[0] + e[1] * n0[1] + e[2] * n0[2]) / l, w[2] = 1 - w[0] - w[1];
    }
    for (i = 0; i < 3; ++i) { double q = 1; for (k = 0; k < 3; ++k) q -= ((double)p[i][k] - lamp[k]) * ((double)p[i][k] - lamp[k]) / ((double)r * r); v += w[i] * (q > 0 ? q * q : 0); }
    return v;
}
typedef struct { const char *pre, *name; int rooms; double pts[2], poor[2][2], sum[2][2]; int badRooms[2][2]; double farN, farPoor[2], farSum[2]; } World;  // [reach][before / after]
static World g_w[] = { { "hs", "Hospital" }, { "rl", "Room 302" }, { "sb", "Subway" }, { "fr", "Forest" }, { "bd", "Building" }, { "ie", "Apartment" }, { "mz", "Water Prison" }, { "cm", "cm" }, { "st", "one-off st" } };
typedef struct { float t[3][3]; double upto; } FT;
static FT *g_f;
static int g_fn, g_fcap;
static void Measure(World *w)
{
    static const float R[2] = { 750, 1300 };  // v3.91.2 LANT2 (was 450, 700)
    double all = g_fn ? g_f[g_fn - 1].upto : 0, poor[2][2] = { 0 }, pts = 0;
    int i, r, c, tries;
    if (!g_fn || !g_r.ok) return;
    for (tries = i = 0; i < 400 && tries < 20000; ++tries) {
        const double at = Rnd() * all;
        const float u = sqrtf(Rnd()), v = Rnd(), l[3] = { 1 - u, u * (1 - v), u * v };
        int lo = 0, hi = g_fn - 1, k;
        float x[3], lamp[3];
        while (lo < hi) { const int m = (lo + hi) / 2; if (g_f[m].upto < at) lo = m + 1; else hi = m; }
        for (k = 0; k < 3; ++k) x[k] = lamp[k] = g_f[lo].t[0][k] * l[0] + g_f[lo].t[1][k] * l[1] + g_f[lo].t[2][k] * l[2];
        lamp[1] -= 185;
        if (!g_everywhere && DmAway2(&g_r, lamp) > 40.0f * 40.0f) continue;  // nobody can stand there
        ++i, ++pts;
        for (r = 0; r < 2; ++r) for (c = 0; c < 2; ++c) {
            const double q = 1 - 185. * 185 / (R[r] * R[r]), h = Lit(g_f[lo].t, x, lamp, R[r], c) / (q * q);
            poor[r][c] += h < .5, w->sum[r][c] += h;
        }
    }
    // v3.91.2 LANT2: the far part of Long: any floor 600 .. 1000 from a place where she can stand
    for (tries = i = 0; i < 400 && tries < 20000; ++tries) {
        float x[2][3];
        int f[2], j, k;
        double h[2], q = 1;
        for (j = 0; j < 2; ++j) {
            const double at = Rnd() * all;
            const float u = sqrtf(Rnd()), v = Rnd(), l[3] = { 1 - u, u * (1 - v), u * v };
            int lo = 0, hi = g_fn - 1;
            while (lo < hi) { const int m = (lo + hi) / 2; if (g_f[m].upto < at) lo = m + 1; else hi = m; }
            for (f[j] = lo, k = 0; k < 3; ++k) x[j][k] = g_f[lo].t[0][k] * l[0] + g_f[lo].t[1][k] * l[1] + g_f[lo].t[2][k] * l[2];
        }
        x[1][1] -= 185;
        if (DmAway2(&g_r, x[1]) > 40.0f * 40.0f) continue;
        for (k = 0; k < 3; ++k) q -= ((double)x[0][k] - x[1][k]) * ((double)x[0][k] - x[1][k]) / (1300. * 1300);
        if (q > 1 - .2130 || q < 1 - .5917) continue;
        ++i, ++w->farN;
        for (j = 0; j < 2; ++j) h[j] = Lit(g_f[f[0]].t, x[0], x[1], 1300, j) / (q * q), w->farPoor[j] += h[j] < .5, w->farSum[j] += h[j];
    }
    if (pts < 50) return;
    ++w->rooms;
    for (r = 0; r < 2; ++r) for (w->pts[r] += pts, c = 0; c < 2; ++c) w->poor[r][c] += poor[r][c], w->badRooms[r][c] += poor[r][c] > .25 * pts;
}
// ---- depth: a floor point on the uncut triangle and on the piece, both as the shader and a 24-bit buffer see them
static double g_dep[4], g_depShift[4], g_depOwn[2][4];  // Own: each against the exact plane (0 the game's own triangle)
static void Depth(const float t[3][3])
{
    static const float range[4] = { 150, 400, 1000, 3000 };
    const float P32 = 50.025f, P22 = -.0005f;  // near 50, reversed (dof_sim.h)
    int q, i, k, r;
    for (r = 0; r < 4; ++r) for (q = 0; q < 2; ++q) {
        const float u = sqrtf(Rnd()), v = Rnd(), l[3] = { 1 - u, u * (1 - v), u * v }, yaw = 6.2832f * Rnd(), cy = cosf(yaw), sy = sinf(yaw), cp = .94f, sp = .34f;
        float x[3], p[2][3][3], deep[3] = { 0 }, c[4][4], eye[3];
        double z[3];
        for (k = 0; k < 3; ++k) x[k] = t[0][k] * l[0] + t[1][k] * l[1] + t[2][k] * l[2];
        eye[0] = x[0] - sy * cp * range[r], eye[1] = x[1] - sp * range[r], eye[2] = x[2] - cy * cp * range[r];
        {   // the camera's rows as the game uploads them (floats): x, y, z, w
            const float R0[3] = { cy, 0, -sy }, U[3] = { -sy * sp, cp, -cy * sp }, F[3] = { sy * cp, sp, cy * cp };
            for (k = 0; k < 3; ++k) c[0][k] = R0[k] * 1.8f, c[1][k] = U[k] * 2.4f, c[3][k] = F[k], c[2][k] = F[k] * P22;
            c[0][3] = -1.8f * (R0[0] * eye[0] + R0[1] * eye[1] + R0[2] * eye[2]), c[1][3] = -2.4f * (U[0] * eye[0] + U[1] * eye[1] + U[2] * eye[2]);
            c[3][3] = -(F[0] * eye[0] + F[1] * eye[1] + F[2] * eye[2]), c[2][3] = c[3][3] * P22 + P32;
        }
        memcpy(p[0], t, 36), memcpy(p[1], t, 36);
        while ((i = DmSide(&g_r, p[1][0], p[1][1], p[1][2], deep)) >= 0) {
            const int a = i, b = (i + 1) % 3, e3 = (i + 2) % 3;
            float m[3], md = (deep[a] > deep[b] ? deep[a] : deep[b]) + 1;
            double e[3], f[3];
            for (k = 0; k < 3; ++k) m[k] = (p[1][a][k] + p[1][b][k]) * .5f;
            Cross(p[1][a], m, p[1][e3], e), Cross(x, m, p[1][e3], f);
            if (e[0] * f[0] + e[1] * f[1] + e[2] * f[2] >= 0) memcpy(p[1][b], m, 12), deep[b] = md; else memcpy(p[1][a], m, 12), deep[a] = md;
        }
        for (k = 0; k < 3; ++k) {  // (2: the game's triangle without rounding) clip space in floats; the plane 1/w and z/w through the three corners at x's pixel (homogeneous, so a corner behind the eye does no harm)
            double h[3][4], sx, sy2, xw, det, b0, b1, b2;
            int j;
            for (i = 0; i < 3; ++i) for (j = 0; j < 4; ++j) {
                const float *const v = p[k & 1][i], s = v[0] * c[j][0] + v[1] * c[j][1] + v[2] * c[j][2] + c[j][3];
                h[i][j] = k < 2 ? s : (double)v[0] * c[j][0] + (double)v[1] * c[j][1] + (double)v[2] * c[j][2] + c[j][3];
            }
            xw = (double)x[0] * c[3][0] + (double)x[1] * c[3][1] + (double)x[2] * c[3][2] + c[3][3];
            sx = ((double)x[0] * c[0][0] + (double)x[1] * c[0][1] + (double)x[2] * c[0][2] + c[0][3]) / xw, sy2 = ((double)x[0] * c[1][0] + (double)x[1] * c[1][1] + (double)x[2] * c[1][2] + c[1][3]) / xw;
#define G(i) (h[i][0] - sx * h[i][3]), (h[i][1] - sy2 * h[i][3])
            {   // weights b with sum b_i (x_i - sx w_i, y_i - sy w_i) = 0
                const double g0[2] = { G(0) }, g1[2] = { G(1) }, g2[2] = { G(2) };
                b0 = g1[0] * g2[1] - g1[1] * g2[0], b1 = g2[0] * g0[1] - g2[1] * g0[0], b2 = g0[0] * g1[1] - g0[1] * g1[0];
            }
            det = b0 * h[0][3] + b1 * h[1][3] + b2 * h[2][3];
            z[k] = (b0 * h[0][2] + b1 * h[1][2] + b2 * h[2][2]) / det;
        }
        {
            const double d = fabs(z[0] - z[1]) * 16777216.;
            for (k = 0; k < 2; ++k) if (fabs(z[k] - z[2]) * 16777216. > g_depOwn[k][r]) g_depOwn[k][r] = fabs(z[k] - z[2]) * 16777216.;
            if (d > g_dep[r]) g_dep[r] = d, g_depShift[r] = fabs(z[0] - z[1]) * range[r] * range[r] / P32;
        }
    }
}
// two triangles on each other (a stain over a floor), their corners in another order: the same pieces
static int CmpF9(const void *a, const void *b) { return memcmp(a, b, 36); }
static int Pieces(const float t[3][3], float (*o)[9])
{
    float st[64][3][3], dp[64][3];
    int sp = 1, k = 0, i, j;
    memcpy(st[0], t, 36), memset(dp[0], 0, 12);
    while (sp) {
        float p[3][3], d[3];
        --sp, memcpy(p, st[sp], 36), memcpy(d, dp[sp], 12);
        if ((i = DmSide(&g_r, p[0], p[1], p[2], d)) < 0) {
            int a = 0;
            for (j = 1; j < 3; ++j) if (DmLess(p[j], p[a])) a = j;
            {   // the corners in one order
                int b = (a + 1) % 3, c = (a + 2) % 3;
                if (DmLess(p[c], p[b])) j = b, b = c, c = j;
                if (k < 4096) memcpy(o[k], p[a], 12), memcpy(o[k] + 3, p[b], 12), memcpy(o[k] + 6, p[c], 12), ++k;
            }
            continue;
        }
        {
            const int a = i, b = (i + 1) % 3;
            float m[3];
            const float md = (d[a] > d[b] ? d[a] : d[b]) + 1;
            for (j = 0; j < 3; ++j) m[j] = (p[a][j] + p[b][j]) * .5f;
            memcpy(st[sp], p, 36), memcpy(dp[sp], d, 12), memcpy(st[sp][a], m, 12), dp[sp][a] = md, ++sp;
            memcpy(st[sp], p, 36), memcpy(dp[sp], d, 12), memcpy(st[sp][b], m, 12), dp[sp][b] = md, ++sp;
        }
    }
    qsort(o, (size_t)k, 36, CmpF9);
    return k;
}
static unsigned Reach(const unsigned char *d, unsigned len) { return (unsigned)Floors(d, len); }
int main(int argc, char **argv)
{
    const int quick = argc > 1;  // "light" / "all": only the measure (all: also floors nobody can walk on, as unit PITCH took them); argv[2] the length
    WIN32_FIND_DATAA fd;
    HANDLE h;
    int rooms = 0, parts = 0, cut = 0, props = 0, propsLong = 0, matrix = 0, culled = 0, lit = 0, doubles = 0, noFloor = 0, mostV = 0, mostV0 = 0, k, r, i;
    double most = 0, ratio = 0, slow = 0, big = 0, propEdge = 0;
    char mostN[64] = "", ratioN[64] = "", propN[64] = "", path[400];
    LARGE_INTEGER fr, t0, t1;
    g_everywhere = argc > 1 && !strcmp(argv[1], "all");
    if (argc > 2) g_edge = (float)atof(argv[2]);
    QueryPerformanceFrequency(&fr);
    g_f = (FT *)malloc(sizeof(FT) * (g_fcap = 400000));
    h = FindFirstFileA(DATA "\\*.bin", &fd);
    if (h == INVALID_HANDLE_VALUE) { printf("FAIL: the game's data is not there\n"); return 1; }
    do {
        FILE *f;
        unsigned char *d;
        unsigned o, len;
        int model = 0;
        sprintf(path, DATA "\\%s", fd.cFileName);
        if (!(f = fopen(path, "rb"))) continue;
        len = fd.nFileSizeLow, d = (unsigned char *)calloc(1, len + 64), len = (unsigned)fread(d, 1, len, f), fclose(f);
        for (o = 0; o + 64 < len; o += 4) {
            const unsigned char *const m = d + o, *s;
            double v0 = 0, v1 = 0, bytes = 0, ms = 0;
            int li, left;
            DsHist hist = { 0 };
            if (DsI(m) != (int)DS_MAGIC || DsI(m + 4) != 3 || (unsigned)DsI(m + 8) >= len - o) continue;
            if (!model) { ++rooms, g_fn = 0; if (!Reach(d, len)) ++noFloor; if (!quick) memset(g_side, 0, sizeof g_side); }
            DsScan(m, &hist), g_st = DsStatsOf(&hist);
            for (li = 0; li < 2; ++li) {
                const int lo = DsI(m + 8 + 4 * li);
                if (!lo || (left = DsI(m + lo)) <= 0) continue;
                for (s = m + lo + DsI(m + lo + 4); left-- > 0; s += DsI(s)) {
                    const float *const M = (const float *)(m + DsI(m + 0x14)) + 16 * *(const short *)(s + 0x18);
                    int own = 0, st;
                    DsMesh ms0;
                    for (k = 0; k < 16; ++k) own |= fabsf(M[k] - (k % 5 == 0)) > 1e-4f;
                    ++parts;
                    if (model) {  // a door, a prop: left as it is; only counted
                        ++props;
                        if (DsMeshOf(s, &ms0)) for (st = k = 0; k + 2 < ms0.ni; ++k) {
                            const unsigned short *q = ms0.idx + k;
                            float a[3], b[3], e;
                            if (q[0] == q[1] || q[1] == q[2] || q[0] == q[2]) continue;
                            memcpy(a, ms0.vtx + 24 * q[0], 12), memcpy(b, ms0.vtx + 24 * q[1], 12), e = sqrtf(DmLen2(a, b));
                            if (e > DM_EDGE) st = 1;
                            if (e > propEdge) propEdge = e, strcpy(propN, fd.cFileName);
                        }
                        propsLong += st;
                    } else {
                        QueryPerformanceCounter(&t0), st = Run(s, 0), QueryPerformanceCounter(&t1), ms += 1e3 * (double)(t1.QuadPart - t0.QuadPart) / (double)fr.QuadPart;
                        T(st == DMS_DONE || st == DMS_PLAIN, "%s: a part that cannot be read (%d)", fd.cFileName, J.why);
                        v0 += J.nv0;
                        if (!quick && st == DMS_DONE) {
                            const int nv = J.nv, ni = J.ni;
                            T(!own, "%s: a room part with a matrix of its own", fd.cFileName);
                            T(Run(s, 1) == DMS_DONE && J.nv == nv && J.ni == ni, "%s: the same again in small steps", fd.cFileName);
                            T(nv <= DM_VMAX && ni <= DM_IMAX, "sizes");
                        }
                        if (st == DMS_DONE) {
                            const double b = J.nv * (J.nrm ? 36. : 24.) + 2. * J.ni;
                            ++cut, v1 += J.nv, bytes += b, big = b > big ? b : big, matrix += own, culled += s[0x1A] != 0, lit += J.nrm != NULL;
                        } else v1 += J.nv0;
                        if (DsMeshOf(s, &ms0)) for (k = 0; k + 2 < ms0.ni; ++k) {  // the lit floors, for the measure
                            const unsigned short *q = ms0.idx + k;
                            float t[3][3];
                            double c[3], a;
                            int b = 0;
                            if (q[0] == q[1] || q[1] == q[2] || q[0] == q[2]) continue;
                            for (i = 0; i < 3; ++i) memcpy(t[i], ms0.vtx + 24 * q[i], 12), b += DsLightOf(ms0.vtx + 24 * q[i]);
                            Cross(t[0], t[1], t[2], c), a = Len(c) / 2;
                            if (!(a > 1) || fabs(c[1]) < 1.98 * a || b <= 75 || g_fn >= g_fcap) continue;
                            memcpy(g_f[g_fn].t, t, 36), g_f[g_fn].upto = (g_fn ? g_f[g_fn - 1].upto : 0) + a, ++g_fn;
                        }
                    }
                    if (!DsI(s)) break;
                }
            }
            if (!model) {
                most = bytes > most ? (strcpy(mostN, fd.cFileName), bytes) : most, slow = ms > slow ? ms : slow;
                if (v0 > 0 && v1 / v0 > ratio) ratio = v1 / v0, strcpy(ratioN, fd.cFileName);
                if (v1 > mostV) mostV = (int)v1;
                if (v0 > mostV0) mostV0 = (int)v0;
                T(bytes < 8 * 1048576., "%s: %.1f MB", fd.cFileName, bytes / 1048576);
                T(v1 < 2 * v0 + 1, "%s: more than twice the vertices", fd.cFileName);
                for (i = 0; i < (int)(sizeof g_w / sizeof g_w[0]); ++i) if (!strncmp(fd.cFileName, g_w[i].pre, 2) && fd.cFileName[2] >= '0' && fd.cFileName[2] <= '9') Measure(&g_w[i]);
                if (!quick) for (i = 0; i < g_fn; i += 1 + g_fn / 300) {
                    static float A[4096][9], B[4096][9];
                    float t[3][3];
                    int a;
                    if (DmSide(&g_r, g_f[i].t[0], g_f[i].t[1], g_f[i].t[2], NULL) < 0) continue;
                    Depth(g_f[i].t), a = Pieces(g_f[i].t, A);
                    for (r = 1; r < 6; ++r) {
                        for (k = 0; k < 3; ++k) memcpy(t[k], g_f[i].t[r < 3 ? (k + r) % 3 : (r - k) % 3], 12);
                        T(Pieces(t, B) == a && !memcmp(A, B, 36 * (size_t)a), "%s: the same triangle, another corner first: other pieces", fd.cFileName), ++doubles;
                    }
                }
            }
            ++model;
        }
        free(d);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    printf("  sides longer than %.0f are cut: %d room files (%d without a floor: left alone), %d parts, %d of them with a finer copy (%d with the cull flag, %d with normals, %d with a matrix of their own)\n", g_edge, rooms, noFloor, parts, cut, culled, lit, matrix);
    printf("  doors and props left alone: %d parts, %d with a side that long, the longest %.0f (%s)\n", props, propsLong, propEdge, propN);
    printf("  the largest room: %.2f MB (%s), one part %.2f MB; vertices at most %.2f x the game's (%s), %d against %d in the largest room; slowest room %.1f ms in all\n", most / 1048576, mostN, big / 1048576, ratio, ratioN, mostV, mostV0, slow);
    if (!quick) {
        printf("  %d triangles cut into %d pieces, %d as they were; sides met twice or more: %d, %d of them cut, always alike\n", g_cutTris, g_pieces, g_uncut, g_shared, g_cutShared);
        printf("  against the uncut triangle: baked colour at most %.2f of 255 off, texture place %.1e, area %.1e; %d triangles laid on each other\n", g_colWorst, g_uvWorst, g_areaWorst, doubles);
        T(g_colWorst < .52 && g_uvWorst < 1e-3 && g_cutTris > 1000 && g_cutShared > 1000 && doubles > 1000, "the same picture");
        printf("  depth, cut against uncut, in steps of 24 bits at 150 / 400 / 1000 / 3000: %.1f / %.1f / %.1f / %.1f = %.4f / %.4f / %.3f / %.2f units\n", g_dep[0], g_dep[1], g_dep[2], g_dep[3], g_depShift[0], g_depShift[1], g_depShift[2], g_depShift[3]);
        printf("  the same in steps against the exact plane: the game's own triangle %.1f / %.1f / %.1f / %.1f, ours %.1f / %.1f / %.1f / %.1f\n", g_depOwn[0][0], g_depOwn[0][1], g_depOwn[0][2], g_depOwn[0][3], g_depOwn[1][0], g_depOwn[1][1], g_depOwn[1][2], g_depOwn[1][3]);
        T(g_depShift[0] < .01 && g_depShift[1] < .02 && g_depShift[2] < .05 && g_depShift[3] < .3, "a floor's depth moves");
        for (k = DS_LOW; k < DS_PITCH; ++k) printf("  %s, no light of hers: a new corner differs from the uncut picture by %.2f of 255 (mean), at most %.0f\n", kDsName[k], g_curve[k][0] / g_curve[k][1], g_curve[k][2]);
    }
    for (i = 0; i < (int)(sizeof g_w / sizeof g_w[0]); ++i) {
        World *w = &g_w[i];
        if (!w->rooms) continue;
        printf("  %-13s %3d rooms", w->name, w->rooms);
        for (r = 0; r < 2; ++r) printf(" | reach %d: under half %4.1f -> %4.1f %% of the floor, bad rooms %d -> %d, mean %.2f -> %.2f", r ? 1300 : 750, 100 * w->poor[r][0] / w->pts[r], 100 * w->poor[r][1] / w->pts[r], w->badRooms[r][0], w->badRooms[r][1], w->sum[r][0] / w->pts[r], w->sum[r][1] / w->pts[r]);
        printf(" | 600 .. 1000 away: under half %4.1f -> %4.1f %%, mean %.2f -> %.2f", 100 * w->farPoor[0] / w->farN, 100 * w->farPoor[1] / w->farN, w->farSum[0] / w->farN, w->farSum[1] / w->farN);
        T(w->farPoor[1] < .02 * w->farN && w->farSum[1] > .93 * w->farN, "%s: the far part of the long lantern does not arrive: under half %.1f %%, mean %.2f", w->name, 100 * w->farPoor[1] / w->farN, w->farSum[1] / w->farN);  // v3.91.2 LANT2
        puts("");
    }
    printf("dark_mesh_test: %d checks, %d failed\n", n, bad);
    return bad != 0;
}
