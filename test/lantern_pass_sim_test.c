// lantern_pass_sim_test.c: v3.92 L6: the pure rules of the lantern's light pass (src\lantern_pass_sim.h): the volumes behind a room's triangles against
// rays from the flame, that they are closed, pieces, the picture's planes, the far plane, holes in a texture, the picture of the light's fall.
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../src/lantern_pass_sim.h"
static int g_bad, g_n;
static int Bad(int line, const char *f, ...) { va_list a; if (++g_bad < 40) printf("BAD line %d: ", line), va_start(a, f), vprintf(f, a), va_end(a), printf("\n"); return 0; }
#define CK(c, ...) ((void)(++g_n, (c) ? 0 : Bad(__LINE__, __VA_ARGS__)))
static unsigned g_s = 12345;
static float R(float a, float b) { g_s = g_s * 1664525u + 1013904223u; return a + (b - a) * (float)(g_s >> 8) / 16777216.0f; }
static float g_t[9 * 4000];
static int g_tn;
static void Quad(const float *a, const float *b, const float *c, const float *d) { float *t = g_t + 9 * g_tn; memcpy(t, a, 12), memcpy(t + 3, b, 12), memcpy(t + 6, c, 12), memcpy(t + 9, a, 12), memcpy(t + 12, c, 12), memcpy(t + 15, d, 12), g_tn += 2; }
static void Box(const float *lo, const float *hi)
{
    static const int f[6][4] = { { 0, 1, 3, 2 }, { 4, 6, 7, 5 }, { 0, 4, 5, 1 }, { 2, 3, 7, 6 }, { 0, 2, 6, 4 }, { 1, 5, 7, 3 } };
    float p[8][3];
    int i;
    for (i = 0; i < 8; ++i) p[i][0] = i & 1 ? hi[0] : lo[0], p[i][1] = i & 2 ? hi[1] : lo[1], p[i][2] = i & 4 ? hi[2] : lo[2];
    for (i = 0; i < 6; ++i) Quad(p[f[i][0]], p[f[i][1]], p[f[i][2]], p[f[i][3]]);
}
static double Hit(const float *l, const float *d, const float *t, int *way)  // where l + s d goes through the triangle, 1e9: not; way: from which side
{
    double e1[3], e2[3], p[3], q[3], s[3], det, u, v;
    int k;
    for (k = 0; k < 3; ++k) e1[k] = (double)t[3 + k] - t[k], e2[k] = (double)t[6 + k] - t[k], s[k] = (double)l[k] - t[k];
    p[0] = d[1] * e2[2] - d[2] * e2[1], p[1] = d[2] * e2[0] - d[0] * e2[2], p[2] = d[0] * e2[1] - d[1] * e2[0];
    det = e1[0] * p[0] + e1[1] * p[1] + e1[2] * p[2];
    if (det == 0) return 1e9;
    u = (s[0] * p[0] + s[1] * p[1] + s[2] * p[2]) / det;
    q[0] = s[1] * e1[2] - s[2] * e1[1], q[1] = s[2] * e1[0] - s[0] * e1[2], q[2] = s[0] * e1[1] - s[1] * e1[0];
    v = (d[0] * q[0] + d[1] * q[1] + d[2] * q[2]) / det;
    if (way) *way = det > 0 ? 1 : -1;
    return u >= 0 && v >= 0 && u + v <= 1 ? (e2[0] * q[0] + e2[1] * q[1] + e2[2] * q[2]) / det : 1e9;
}
static float g_out[9 * 400000];
static int g_on, g_stopAt, g_pieces;
static int Keep(void *c, LpOut *o)
{
    int i, k;
    (void)c;
    if (g_stopAt && ++g_pieces == g_stopAt) return 0;
    CK(o->nv <= LP_VB && o->ni <= LP_IB && o->ni % 3 == 0, "a piece within its bounds");
    for (i = 0; i < o->ni; ++i) CK(o->ix[i] < o->nv, "an index within the piece");
    for (i = 0; i + 2 < o->ni && g_on < 400000; i += 3, ++g_on) for (k = 0; k < 3; ++k) memcpy(g_out + 9 * g_on + 3 * k, o->v + 3 * o->ix[i + k], 12);
    return 1;
}
static int Count(const float *x, const float *d) { int i, n = 0, w; for (i = 0; i < g_on; ++i) { const double s = Hit(x, d, g_out + 9 * i, &w); if (s > 0 && s < 1e8) n += w; } return n; }  // the volumes round x
static float g_v[3 * (LP_VB + 8)];
static unsigned short g_ix[LP_IB + 8];

int main(void)
{
    static const float kE[3] = { 0.313f, 0.577f, 0.211f };
    LpWorld w;
    LpWork k;
    LpOut o;
    LpCount n;
    int i, j, r, dark = 0, lit = 0, wrong = 0, open_ = 0;
    memset(&o, 0, sizeof o), memset(&k, 0, sizeof k), memset(&w, 0, sizeof w), o.v = g_v, o.ix = g_ix;
    for (r = 0; r < 12; ++r) {  // rooms of boxes and single walls (thin: one sheet, seen from both sides)
        float l[3];
        g_tn = 0;
        for (i = 0; i < 10 + r; ++i) {
            float lo[3], hi[3];
            for (j = 0; j < 3; ++j) lo[j] = R(-600, 500), hi[j] = lo[j] + R(60, 420);
            if (i & 1) Box(lo, hi);
            else { const float a[3] = { lo[0], lo[1], lo[2] }, b[3] = { hi[0], lo[1], hi[2] }, c[3] = { hi[0], hi[1], hi[2] }, d[3] = { lo[0], hi[1], lo[2] }; Quad(a, b, c, d); }
        }
        CK(LpBuild(&w, g_t, g_tn, NULL) && LpWorkMake(&k, &w), "built");
        for (j = 0; j < 3; ++j) l[j] = R(-200, 200);
        o.away = r & 1 ? 0.0f : 5000.0f;
        g_on = g_stopAt = 0, CK(LpVolume(&w, &k, l, 1300, NULL, 0, &o, Keep, NULL, &n), "drawn");
        for (i = 0; i < 400; ++i) {  // places: in shadow just when a triangle stands before them
            float x[3], d[3];
            int hid = 0, near_ = 0, c;
            for (j = 0; j < 3; ++j) x[j] = R(-700, 700);
            LpSub(x, l, d);
            for (j = 0; j < g_tn; ++j) { const double s = Hit(l, d, g_t + 9 * j, NULL); hid |= s > 0 && s < 1, near_ |= fabs(s - 1) < .01; }
            if (near_ || LpDot(d, d) > 1290.0f * 1290.0f) continue;
            c = Count(x, kE);
            if (hid) ++dark; else ++lit;
            wrong += (c != 0) != hid;
        }
        for (i = 0; i < 50; ++i) { float x[3] = { R(-9e4f, 9e4f), 9e4f, R(-9e4f, 9e4f) }; open_ += Count(x, kE) != 0 || Count(x, l) != 0; }  // far outside: all closed
        {   // with the planes of a picture: the same counts for what the picture shows
            static float all[9 * 400000];
            const float s = 1.2f, m[4][4] = { { s, 0, 0, 0 }, { 0, s, 0, 0 }, { 0, 0, -50.0f / 39950, 40000.0f * 50 / 39950 + 900 * -50.0f / 39950 }, { 0, 0, 1, 900 } };
            float eye[3], pl[20], fr;
            int tris = n.tris, bad = 0, an = g_on;
            CK(LpCamera(m, eye, pl) && fabsf(eye[0]) + fabsf(eye[1]) + fabsf(eye[2] + 900) < .01f, "the eye (%f %f %f)", eye[0], eye[1], eye[2]);
            fr = LpFarOf(m, l), CK(fr == LP_FAR, "the game's far plane is far enough (%f)", fr);
            memcpy(all, g_out, sizeof all);
            g_on = 0, LpVolume(&w, &k, l, 1300, pl, 5, &o, Keep, NULL, &n), CK(n.tris <= tris, "no more with the planes");
            for (i = 0; i < 300; ++i) {
                float x[3] = { 0, 0, R(-800, 600) }, d[3];
                int c0, c1;
                x[0] = R(-.8f, .8f) * (x[2] + 900), x[1] = R(-.8f, .8f) * (x[2] + 900), LpSub(x, eye, d);
                c1 = Count(x, d);
                { static float sw[9 * 400000]; const int gn = g_on; memcpy(sw, g_out, 36 * (size_t)gn), memcpy(g_out, all, 36 * (size_t)an), g_on = an, c0 = Count(x, d), memcpy(g_out, sw, 36 * (size_t)gn), g_on = gn; }
                bad += c0 != c1;
            }
            CK(!bad, "the planes leave out only what the picture does not show (%d)", bad);
        }
        LpWorkFree(&k), LpFree(&w);
    }
    printf("   %d places in shadow, %d in the light, %d wrong; %d lines from outside do not close\n", dark, lit, wrong, open_);
    CK(dark > 500 && lit > 500 && !wrong && !open_, "the volumes say what rays say");
    {   // many triangles: more than one piece; a refused piece stops it
        int most = 0;
        g_tn = 0;
        for (i = 0; i < 300; ++i) { float lo[3], hi[3]; for (j = 0; j < 3; ++j) lo[j] = R(-600, 600), hi[j] = lo[j] + 15; Box(lo, hi); }
        CK(LpBuild(&w, g_t, g_tn, NULL) && LpWorkMake(&k, &w), "built");
        { const float l[3] = { 0, 0, 0 }; g_on = 0, LpVolume(&w, &k, l, 1300, NULL, 0, &o, Keep, NULL, &n), most = n.pieces; g_stopAt = 1, g_pieces = 0; CK(!LpVolume(&w, &k, l, 1300, NULL, 0, &o, Keep, NULL, &n), "a refused piece is told"); g_stopAt = 0, g_on = 0; CK(LpVolume(&w, &k, l, 1300, NULL, 0, &o, Keep, NULL, &n) && n.pieces == most, "and the next picture is whole"); }
        { const volatile long stop = 1; LpWorld q; memset(&q, 0, sizeof q); CK(!LpBuild(&q, g_t, g_tn, &stop), "told to stop"); }
        LpWorkFree(&k), LpFree(&w);
    }
    {   // the far plane of another camera; nothing is pulled towards the flame
        const float m[4][4] = { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, -50.0f / 8950, 9000.0f * 50 / 8950 }, { 0, 0, 1, 0 } }, l[3] = { 0, 0, 500 }, p[3] = { 0, 0, 9000 };
        float q[3];
        const float f = LpFarOf(m, l);
        CK(f > 8000 && (500 + f) * (1 + LP_PUSH) < 9000, "9000: %f", f), LpPush(p, l, 100, q), CK(q[2] >= p[2], "not pulled in (%f)", q[2]);
    }
    {   // textures
        static unsigned char argb[16] = { 0, 0, 0, 0, 0, 0, 0, 1 }, d1[8] = { 0, 0, 1, 0, 0xFF, 0, 0, 0 }, d1o[8] = { 1, 0, 0, 0, 0xFF }, d3[16] = { 0x0F }, a1[4] = { 0, 0x80, 0, 0 }, a4[4] = { 0, 0xF0, 0, 0x0F };
        unsigned char grid[LP_GRID * LP_GRID / 8];
        float uv[6] = { 0, 0, .49f, 0, 0, 1 }, h;
        CK(!LpAlpha(21, argb, 8, 0, 0) && LpAlpha(21, argb, 8, 1, 0), "A8R8G8B8"), CK(LpAlpha(22, argb, 8, 0, 0) == 1, "X8R8G8B8"), CK(LpAlpha(25, a1, 4, 0, 0) == 1 && !LpAlpha(25, a1, 4, 1, 0), "A1R5G5B5");
        CK(LpAlpha(26, a4, 4, 0, 0) == 1 && !LpAlpha(26, a4, 4, 1, 0), "A4R4G4B4"), CK(!LpAlpha(0x31545844, d1, 8, 0, 0) && LpAlpha(0x31545844, d1, 8, 0, 1) == 1 && LpAlpha(0x31545844, d1o, 8, 0, 0) == 1, "DXT1");
        CK(LpAlpha(0x33545844, d3, 16, 0, 0) == 1 && !LpAlpha(0x33545844, d3, 16, 1, 0), "DXT3"), CK(LpAlpha(999, d3, 16, 0, 0) == -1, "a format it does not know");
        memset(grid, 0, sizeof grid), CK(LpHoles(grid, uv) == 0 || LpHoles(grid, uv) == 1, "a plain grid"), h = LpHoles(grid, uv);
        memset(grid, 0xFF, sizeof grid), CK(LpHoles(grid, uv) == 1 - h, "and the other way round");
    }
    {   // the fall of the light: (1 - d^2 / r^2)^2 out of two pictures
        float most = 0;
        for (i = 0; i < LP_MAP * LP_MAP; ++i) {
            const int x = i % LP_MAP, y = i / LP_MAP;
            const float u = (x + .5f) / LP_MAP * 2 - 1, v = (y + .5f) / LP_MAP * 2 - 1, g = (float)(LpMapTexel(x, y) & 255) / 255, q = u * u + v * v < 1 ? u * u + v * v : 1;
            if (x && y && x < LP_MAP - 1 && y < LP_MAP - 1 && fabsf(g - q) > most) most = fabsf(g - q);
            if (!x || !y || x == LP_MAP - 1 || y == LP_MAP - 1) CK((LpMapTexel(x, y) & 255) == 255, "the rim gives no light");
        }
        CK(most < .003f, "x^2 + z^2 (%f)", most);
    }
    {   // v3.102.0 NITE: the lift of a picture's dark values
        static const float gs[] = { 0, .5f, 1, LP_LIFT_DEF, 2, LP_LIFT_MAX };
        int g, t, bad = 0;
        for (g = 0; g < 6; ++g) {
            float was = -1, gain = 1e9f;
            for (t = 0; t <= 25500; ++t) {
                const float a = t / 25500.0f, b = LpLift(a, gs[g]);
                bad += b < was - 1e-7f || b > 1 || b < a || (!g && b != a) || (a >= LP_KNEE && b != a) || (g && a > 0 && a < LP_KNEE - .001f && !(b > a));  // level or rising, never above white, only lighter, only below the knee
                if (a > .001f) bad += b / a > gain + 1e-5f, gain = b / a;  // the darker the more
                was = b;
            }
            CK(LpLift(0, gs[g]) == 0 && LpLift(1, gs[g]) == 1, "black stays black, white white"), CK(fabsf(LpLift(.004f, gs[g]) / .004f - 1 - gs[g]) < .02f * (1 + gs[g]), "near black x (1 + g)");
        }
        CK(!bad, "the lift (%d places wrong)", bad);
        CK(LpLiftIn(1.5f, 1, 26) == 3 && LpLiftIn(1.5f, 1, 30) == 3 && LpLiftIn(1, 1, 26) == 2 && LpLiftIn(2.5f, 1, 26) == LP_LIFT_MAX && LpLiftIn(0, 1, 26) == 0, "the nightmare at the start: twice");
        CK(LpLiftIn(1.5f, 1, 1) == 1.5f && LpLiftIn(1.5f, 1, 2) == 1.5f && LpLiftIn(1.5f, 1, 0) == 1.5f && LpLiftIn(1.5f, 5, 26) == 1.5f && LpLiftIn(1.5f, 0x0A, 30) == 1.5f, "every other room: as asked");
        CK(LpLiftOf(-1) == 0 && LpLiftOf(0) == 0 && LpLiftOf(9) == LP_LIFT_MAX && LpLiftOf(1.25f) == 1.25f && LpLiftOf((float)atof("nan")) >= 0, "what the ini may say");
        for (i = bad = 0; i < LP_MAP * LP_MAP; ++i) {
            const unsigned a = LpMapTexel(i % LP_MAP, i / LP_MAP), b = LpMapLeft(i % LP_MAP, i / LP_MAP);
            bad += b >> 24 != 255 || (a & 255) + (b & 255) != 255 || (b >> 8 & 255) != (b & 255) || (b >> 16 & 255) != (b & 255);
        }
        CK(!bad, "what the first picture leaves (%d)", bad);
        {   // the shader's own steps
            float c[2][4], most = 0;
            LpLiftConsts(LP_LIFT_MAX, c), CK(c[0][0] <= 1 && c[1][0] <= 1 && c[0][3] == 0 && c[1][3] == 0, "constants a ps.1.1 may have");
            for (g = 0; g < 6; ++g) for (LpLiftConsts(gs[g], c), t = 0; t < 256; ++t) {
                const float a = t / 255.0f; float r = c[1][0] - a;
                r = r < 0 ? 0 : r, r = 4 * r * r, r = 4 * r * c[0][0], r = a * r + a;
                if (fabsf(r - LpLift(a, gs[g])) > most) most = fabsf(r - LpLift(a, gs[g]));
            }
            CK(most < 1e-5f, "the shader's steps give the rule (%f)", most);
        }
    }
    printf("lantern_pass_sim_test: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
