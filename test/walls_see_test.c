// v3.91.1 SEE, v3.91.2 GROUP: native test of src\walls_see.h (See Through Walls: what stands on a line), pure: no game, no device (test\build_walls_see_test.cmd).
// The tree against every triangle asked one by one, in the room and for things with a place of their own: the nearest one, its group, and all groups on a line.
// (What goes and what stays: walls_group_test.c, which takes the rooms from here.)
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "../src/walls_see.h"
static int bad, n;
static void Chk(int ok, int line, const char *what, const char *f, ...)
{
    va_list a;
    ++n;
    if (ok || ++bad >= 40) return;
    printf("FAIL line %d: %s: ", line, what);
    va_start(a, f), vprintf(f, a), va_end(a), printf("\n");
}
#define T(c, ...) Chk((c) != 0, __LINE__, #c, __VA_ARGS__)
static float Rnd(float a, float b) { return a + (b - a) * (float)rand() / RAND_MAX; }
typedef struct { double p[3][3]; int group; } Tr;
static Tr g_tr[6000];  // the world's triangles, each on its own
static int g_tn;
static SeeWorld g_w;
static SeeMesh g_obj[6];
static unsigned short g_of[6000];  // the group of each of the room's triangles
static int g_group = 1;  // the one that is being laid down
static void Make(SeeMesh *m, int cap)
{
    memset(m, 0, sizeof *m), m->tri = malloc((size_t)cap * sizeof(SeeTri)), m->node = malloc((size_t)(cap + 8) * sizeof(SeeNode)), m->maxNode = cap + 8;
}
static void Tree(SeeMesh *m) { SeeBegin(m); while (SeeSplit(m) > 0) {} }
static void Add(SeeMesh *m, const float *a, const float *b, const float *c, const double *w)  // w: its place (rows of 4, rows as vectors), NULL the world itself
{
    const float *const s[3] = { a, b, c };
    int i, k;
    m->tri[m->nt].id = m->nt, SeeTriSet(&m->tri[m->nt], a, b, c);
    if (!w) g_of[m->nt] = (unsigned short)g_group;
    ++m->nt, g_tr[g_tn].group = g_group;
    for (i = 0; i < 3; ++i) for (k = 0; k < 3; ++k) g_tr[g_tn].p[i][k] = w ? s[i][0] * w[k] + s[i][1] * w[4 + k] + s[i][2] * w[8 + k] + w[12 + k] : s[i][k];
    ++g_tn;
}
static double One(const Tr *q, const float *p, const float *d)  // how far along; 0 = past it
{
    double e[3], f[3], g[3], h[3], s[3], a, u, v;
    int k;
    for (k = 0; k < 3; ++k) e[k] = q->p[1][k] - q->p[0][k], f[k] = q->p[2][k] - q->p[0][k], s[k] = p[k] - q->p[0][k];
    h[0] = d[1] * f[2] - d[2] * f[1], h[1] = d[2] * f[0] - d[0] * f[2], h[2] = d[0] * f[1] - d[1] * f[0];
    a = e[0] * h[0] + e[1] * h[1] + e[2] * h[2];
    if (fabs(a) < 1e-9) return 0;
    u = (s[0] * h[0] + s[1] * h[1] + s[2] * h[2]) / a;
    g[0] = s[1] * e[2] - s[2] * e[1], g[1] = s[2] * e[0] - s[0] * e[2], g[2] = s[0] * e[1] - s[1] * e[0];
    v = (d[0] * g[0] + d[1] * g[1] + d[2] * g[2]) / a;
    if (u < 1e-3 || v < 1e-3 || u + v > 1 - 1e-3) return u < -1e-3 || v < -1e-3 || u + v > 1 + 1e-3 ? 0 : -1;  // -1: on its edge, either answer is right
    return (f[0] * g[0] + f[1] * g[1] + f[2] * g[2]) / a;
}
static void Box(SeeMesh *m, const float *lo, const float *hi, const double *w)  // six sides
{
    static const int kF[6][4] = { { 0, 1, 3, 2 }, { 4, 5, 7, 6 }, { 0, 1, 5, 4 }, { 2, 3, 7, 6 }, { 0, 2, 6, 4 }, { 1, 3, 7, 5 } };
    int f, i, k;
    for (f = 0; f < 6; ++f) {
        float c[4][3];
        for (i = 0; i < 4; ++i) for (k = 0; k < 3; ++k) c[i][k] = kF[f][i] >> k & 1 ? hi[k] : lo[k];
        Add(m, c[0], c[1], c[2], w), Add(m, c[0], c[2], c[3], w);
    }
}
static void Turn(double *w, float yaw, float x, float y, float z) { const double r[16] = { cos(yaw), 0, -sin(yaw), 0, 0, 1, 0, 0, sin(yaw), 0, cos(yaw), 0, x, y, z, 1 }; memcpy(w, r, sizeof r); }
static void Inst(const SeeMesh *m, const double *w, const float *lo, const float *hi)  // a turned and moved thing
{
    SeeInst *const o = &g_w.inst[g_w.ni++];
    int i, k;
    o->m = m, o->id = g_group;
    for (k = 0; k < 3; ++k) o->lo[k] = 1e30f, o->hi[k] = -1e30f;
    for (i = 0; i < 8; ++i) for (k = 0; k < 3; ++k) {
        const float v = (float)((i & 1 ? hi[0] : lo[0]) * w[k] + (i & 2 ? hi[1] : lo[1]) * w[4 + k] + (i & 4 ? hi[2] : lo[2]) * w[8 + k] + w[12 + k]);
        o->lo[k] = v < o->lo[k] ? v : o->lo[k], o->hi[k] = v > o->hi[k] ? v : o->hi[k];
    }
    for (k = 0; k < 3; ++k) {  // (a turn: its inverse is its transpose)
        o->in[4 * k] = (float)w[4 * k], o->in[4 * k + 1] = (float)w[4 * k + 1], o->in[4 * k + 2] = (float)w[4 * k + 2];
        o->in[4 * k + 3] = -(float)(w[12] * w[4 * k] + w[13] * w[4 * k + 1] + w[14] * w[4 * k + 2]);
    }
}
static void RoomOf(int crates, int things)  // a closed room 1200 x 400 x 1200 of double walls, crates that belong to it, and things
{
    int i, k;
    const float a[3] = { -600, -400, -600 }, b[3] = { 600, 0, 600 }, a2[3] = { -612, -412, -612 }, b2[3] = { 612, 12, 612 };
    g_tn = 0, g_w.ni = 0, g_w.room.nt = 0;
    g_group = 1, g_w.of = g_of, Box(&g_w.room, a, b, NULL), Box(&g_w.room, a2, b2, NULL);
    for (i = 0; i < crates; ++i) {
        const float x = Rnd(-560, 480), z = Rnd(-560, 480), lo[3] = { x, -Rnd(60, 390), z }, hi[3] = { x + Rnd(20, 160), 0, z + Rnd(20, 160) };
        if (lo[0] < 70 && hi[0] > -70 && lo[2] < 70 && hi[2] > -70) continue;  // (not where she is)
        ++g_group, Box(&g_w.room, lo, hi, NULL);
    }
    Tree(&g_w.room);
    for (i = 0; i < things; ++i) {
        const float lo[3] = { -Rnd(10, 70), -Rnd(60, 300), -Rnd(10, 70) }, hi[3] = { Rnd(10, 70), 0, Rnd(10, 70) };
        double w[16];
        float x, z;
        do x = Rnd(-500, 500), z = Rnd(-500, 500); while (fabsf(x) < 150 && fabsf(z) < 150);
        g_group = 900 + i, Turn(w, Rnd(0, 6.28f), x, 0, z), g_obj[i].nt = 0, Box(&g_obj[i], lo, hi, w), Tree(&g_obj[i]), Inst(&g_obj[i], w, lo, hi);
    }
    (void)k;
}
static int Near(const float *p, const float *d, double best, int id)  // one of this group lies as near (two crates that reach into each other)
{
    int i;
    for (i = 0; i < g_tn; ++i) if (g_tr[i].group == id && fabs(One(&g_tr[i], p, d) - best) < 2e-3) return 1;
    return 0;
}
int main(void)
{
    int k, i, j;
    srand(391);
    Make(&g_w.room, 6000);
    for (i = 0; i < 6; ++i) Make(&g_obj[i], 64);
    // ---- the tree = every triangle one by one: a soup of triangles, and rooms with things
    for (k = 0; k < 6; ++k) {
        int hits = 0, other = 0, anyBad = 0, wrong = 0, edge = 0, bags = 0;
        if (k < 2) {
            g_tn = 0, g_w.ni = 0, g_w.room.nt = 0, g_w.of = g_of;
            for (i = 0; i < (k ? 3000 : 7); ++i) { float c[3][3]; int q; g_group = 1 + i % 60; for (j = 0; j < 3; ++j) c[0][j] = Rnd(-500, 500); for (q = 1; q < 3; ++q) for (j = 0; j < 3; ++j) c[q][j] = c[0][j] + Rnd(-90, 90); Add(&g_w.room, c[0], c[1], c[2], NULL); }
            Tree(&g_w.room);
        } else RoomOf(8 * k, k > 3 ? 6 : 0);
        for (i = 0; i < 4000; ++i) {
            const float p[3] = { Rnd(-590, 590), Rnd(-390, -10), Rnd(-590, 590) }, q[3] = { Rnd(-590, 590), Rnd(-390, -10), Rnd(-590, 590) }, d[3] = { q[0] - p[0], q[1] - p[1], q[2] - p[2] };
            double best = 3;
            int at = -1, near_ = 0, got;
            float t = 0, t2;
            int id = 0;
            static int s_on[1000];
            SeeBag bag;
            for (j = 0; j < g_tn; ++j) { const double s = One(&g_tr[j], p, d); if (s == -1 || (s && fabs(s) < 1e-4)) near_ = 1; /* (or it starts on one) */ else if (s > 1e-5 && s < best) best = s, at = j; }
            if (near_) { ++edge; continue; }
            got = SeeCast(&g_w, p, d, 0, 3, 0, &t, &id);
            if (got != (at >= 0) || (got && fabs(t - best) > 2e-3)) ++other;
            if (SeeCast(&g_w, p, d, 0, 3, 1, &t2, NULL) != (at >= 0)) ++anyBad;
            hits += got, wrong += got && id != g_tr[at].group && !Near(p, d, best, id);
            for (bag.n = 0, SeeAll(&g_w, p, d, 0, 3, &bag), j = 0; j < 1000; ++j) s_on[j] = 0;  // every group on the line, each once
            for (j = 0; j < g_tn; ++j) { const double s = One(&g_tr[j], p, d); if (s > 0 && s < 3) s_on[g_tr[j].group] = 1; }
            for (j = 0; j < bag.n; ++j) if (!s_on[bag.id[j]]--) ++bags;
            if (bag.n < SEE_BAG) for (j = 0; j < 1000; ++j) bags += s_on[j] > 0;
        }
        T(!other && !anyBad && !wrong && !bags && edge < 400, "world %d: %d of 4000 lines answer otherwise than the triangles one by one, %d with `any`, %d wrong groups, %d missed or too many on the way (%d on an edge)", k, other, anyBad, wrong, bags, edge);
        T(hits > (k ? 1000 : 2), "world %d: %d hits", k, hits);
    }
    printf("walls_see_test: %d checks, %d failed: %s\n", n, bad, bad ? "FAILED" : "PASSED");
    return bad != 0;
}
