// v3.91.1 SEE: native test of src\walls_see.h (See Through Walls: what opens), pure: no game, no device (test\build_walls_see_test.cmd).
// The tree against every triangle asked one by one, in the room and for things with a place of their own; one part's box against its points;
// what the rule promises, asked of random rooms.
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
typedef struct { double p[3][3]; } Tr;
static Tr g_tr[6000];  // the world's triangles, each on its own
static int g_tn;
static SeeWorld g_w;
static SeeMesh g_obj[6];
static void Make(SeeMesh *m, int cap)
{
    memset(m, 0, sizeof *m), m->tri = malloc((size_t)cap * sizeof(SeeTri)), m->node = malloc((size_t)(cap + 8) * sizeof(SeeNode)), m->maxNode = cap + 8;
}
static void Tree(SeeMesh *m) { SeeBegin(m); while (SeeSplit(m) > 0) {} }
static void Add(SeeMesh *m, const float *a, const float *b, const float *c, const double *w)  // w: its place (rows of 4, rows as vectors), NULL the world itself
{
    const float *const s[3] = { a, b, c };
    int i, k;
    SeeTriSet(&m->tri[m->nt++], a, b, c);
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
    o->m = m;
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
    Box(&g_w.room, a, b, NULL), Box(&g_w.room, a2, b2, NULL);
    for (i = 0; i < crates; ++i) {
        const float x = Rnd(-560, 480), z = Rnd(-560, 480), lo[3] = { x, -Rnd(60, 390), z }, hi[3] = { x + Rnd(20, 160), 0, z + Rnd(20, 160) };
        if (lo[0] < 70 && hi[0] > -70 && lo[2] < 70 && hi[2] > -70) continue;  // (not where she is)
        Box(&g_w.room, lo, hi, NULL);
    }
    Tree(&g_w.room);
    for (i = 0; i < things; ++i) {
        const float lo[3] = { -Rnd(10, 70), -Rnd(60, 300), -Rnd(10, 70) }, hi[3] = { Rnd(10, 70), 0, Rnd(10, 70) };
        double w[16];
        float x, z;
        do x = Rnd(-500, 500), z = Rnd(-500, 500); while (fabsf(x) < 150 && fabsf(z) < 150);
        Turn(w, Rnd(0, 6.28f), x, 0, z), g_obj[i].nt = 0, Box(&g_obj[i], lo, hi, w), Tree(&g_obj[i]), Inst(&g_obj[i], w, lo, hi);
    }
    (void)k;
}
static int Hidden(const float *p, const float *x)  // something of the world lies between, asked triangle by triangle (an edge: -1)
{
    const float d[3] = { x[0] - p[0], x[1] - p[1], x[2] - p[2] };
    int i, edge = 0;
    for (i = 0; i < g_tn; ++i) { const double t = One(&g_tr[i], p, d); if (t < 0 && t == -1) edge = 1; else if (t > 1e-6 && t < 0.9998) return 1; }
    return edge ? -1 : 0;
}
int main(void)
{
    int k, i, j;
    srand(391);
    Make(&g_w.room, 6000);
    for (i = 0; i < 6; ++i) Make(&g_obj[i], 64);
    // ---- the tree = every triangle one by one: a soup of triangles, and rooms with things
    for (k = 0; k < 6; ++k) {
        int hits = 0, other = 0, anyBad = 0, normal = 0, edge = 0;
        if (k < 2) {
            g_tn = 0, g_w.ni = 0, g_w.room.nt = 0;
            for (i = 0; i < (k ? 3000 : 7); ++i) { float c[3][3]; int q; for (j = 0; j < 3; ++j) c[0][j] = Rnd(-500, 500); for (q = 1; q < 3; ++q) for (j = 0; j < 3; ++j) c[q][j] = c[0][j] + Rnd(-90, 90); Add(&g_w.room, c[0], c[1], c[2], NULL); }
            Tree(&g_w.room);
        } else RoomOf(8 * k, k > 3 ? 6 : 0);
        for (i = 0; i < 4000; ++i) {
            const float p[3] = { Rnd(-590, 590), Rnd(-390, -10), Rnd(-590, 590) }, q[3] = { Rnd(-590, 590), Rnd(-390, -10), Rnd(-590, 590) }, d[3] = { q[0] - p[0], q[1] - p[1], q[2] - p[2] };
            double best = 3;
            int at = -1, near_ = 0, got;
            float t = 0, nn[3] = { 0 }, t2;
            for (j = 0; j < g_tn; ++j) { const double s = One(&g_tr[j], p, d); if (s == -1 || (s && fabs(s) < 1e-4)) near_ = 1; /* (or it starts on one) */ else if (s > 1e-5 && s < best) best = s, at = j; }
            if (near_) { ++edge; continue; }
            got = SeeCast(&g_w, p, d, 0, 3, 0, &t, nn);
            if (got != (at >= 0) || (got && fabs(t - best) > 2e-3)) ++other;
            if (SeeCast(&g_w, p, d, 0, 3, 1, &t2, NULL) != (at >= 0)) ++anyBad;
            if (got) {
                double e[3], f[3], m[3], c, l;
                int x;
                ++hits;
                for (x = 0; x < 3; ++x) e[x] = g_tr[at].p[1][x] - g_tr[at].p[0][x], f[x] = g_tr[at].p[2][x] - g_tr[at].p[0][x];
                m[0] = e[1] * f[2] - e[2] * f[1], m[1] = e[2] * f[0] - e[0] * f[2], m[2] = e[0] * f[1] - e[1] * f[0];
                c = m[0] * nn[0] + m[1] * nn[1] + m[2] * nn[2], l = sqrt((m[0] * m[0] + m[1] * m[1] + m[2] * m[2]) * (nn[0] * nn[0] + nn[1] * nn[1] + nn[2] * nn[2]));
                normal += !(fabs(c) > 0.999 * l);
            }
        }
        T(!other && !anyBad && !normal && edge < 400, "world %d: %d of 4000 lines answer otherwise than the triangles one by one, %d with `any`, %d normals (%d on an edge)", k, other, anyBad, normal, edge);
        T(hits > (k ? 1000 : 2), "world %d: %d hits", k, hits);
    }
    // ---- what the rule promises, in random rooms from random eyes: each point that goes hides something she sees or herself; a surface she sees from the
    // eye's side stays; nobody looks out of the room; the planes part what goes from what stays; no cell takes more planes than the device has
    {
        int open = 0, points = 0, lost = 0, out = 0, solid = 0, parts = 0, bodies = 0, over = 0;
        for (k = 0; k < 160; ++k) {
            static SeeCut c;
            SeeView v;
            const float yaw = Rnd(0, 6.28f), pitch = Rnd(-0.1f, 0.4f), dist = Rnd(300, 700);
            RoomOf(6 + k % 12, k % 7);
            memset(&v, 0, sizeof v), v.kx = 0.72f, v.ky = 0.407f, v.high = 318;
            v.fwd[0] = sinf(yaw) * cosf(pitch), v.fwd[1] = sinf(pitch), v.fwd[2] = cosf(yaw) * cosf(pitch);
            v.right[0] = cosf(yaw), v.right[2] = -sinf(yaw), v.down[0] = -sinf(yaw) * sinf(pitch), v.down[1] = cosf(pitch), v.down[2] = -cosf(yaw) * sinf(pitch);
            for (i = 0; i < 3; ++i) v.eye[i] = (i == 1 ? -200.0f : 0) - v.fwd[i] * dist + v.right[i] * 60;
            c.most = k % 4 + 1, SeeForget(&c);
            if (!SeeAimAt(&v, 3.2f)) continue;
            for (i = 0; i < 30; ++i) SeeStep(&g_w, &v, &c, 1 / 60.0f);
            if (!c.on) continue;
            ++open;
            for (i = 0; i < SEE_CELLS; ++i) over += SeeCount(c.cell[i]) > c.most;
            for (i = 0; i < SEE_N; ++i) {
                const SeePoint *const p = &c.pt[i];
                float x, y, r, d[3], q[3], her;
                int s = 0, a;
                if (!SeeAtGrid(&v, i, &x, &y, &r) || p->state != 1 || !(c.share[i] > 0)) continue;
                ++points;
                for (a = 0; a < 3; ++a) d[a] = v.fwd[a] + v.right[a] * x * v.kx - v.down[a] * y * v.ky;
                her = SeeHer(&v, d);
                for (a = 0; a < 60 && !s; ++a) {  // twenty places between what goes and what stays, from her head, chest and hips
                    const float h[3] = { 0, -(a % 3 == 0 ? 0.88f : a % 3 == 1 ? 0.6f : 0.3f) * v.high, 0 }, f = (a / 3 + 0.5f) / 20;
                    int b;
                    for (b = 0; b < 3; ++b) q[b] = p->go[b] + (p->stay[b] - p->go[b]) * f;
                    s |= Hidden(h, q) != 1;
                }
                if (her > 0) ++bodies;
                else lost += !s;                                             // a place comes to light that she sees ...
                out += !(her > 0) && (fabsf(p->stay[0]) > 613 || fabsf(p->stay[2]) > 613 || p->stay[1] < -413 || p->stay[1] > 13);  // ... and lies in the room
                if (c.plane[i] >= 0) ++parts, solid += !SeeParts(c.cut[c.plane[i]], p);
            }
        }
        T(open > 60 && points > 6000 && bodies > 300, "%d views open, %d points, %d over her", open, points, bodies);
        T(lost < points / 100, "%d of %d points show no place that she sees", lost, points);
        T(!out, "%d points look out of the room", out);
        T(parts > points * 9 / 10 && solid < points / 500, "%d of %d points have a plane; %d of them the wrong way", parts, points, solid);
        T(!over, "%d cells with more planes than there are", over);
    }
    // ---- a part's box in a place of the picture: never `no` when a point of it goes there, never `all` when one of its points stays
    {
        int no = 0, all = 0, in = 0, whole = 0;
        for (k = 0; k < 20000; ++k) {
            const float yaw = Rnd(0, 6.28f), cx = Rnd(-300, 300), cy = Rnd(-300, 300), cz = Rnd(-100, 900);
            const float box[8] = { cx - Rnd(5, 200), cy - Rnd(5, 200), cz - Rnd(5, 200), 1, cx + Rnd(5, 200), cy + Rnd(5, 200), cz + Rnd(5, 200), 1 };
            float m[16] = { 0 }, cut[4][4], q[4];
            const float x0 = Rnd(-1, 0.6f), y0 = Rnd(-1, 0.6f), r[4] = { x0, y0, x0 + Rnd(0.05f, 0.6f), y0 + Rnd(0.05f, 0.6f) };
            const int bits = 1 + rand() % 3;
            int got;
            m[0] = 1.4f * cosf(yaw), m[8] = -1.4f * sinf(yaw), m[5] = 2.4f, m[3] = sinf(yaw), m[11] = cosf(yaw), m[14] = 10;
            for (i = 0; i < 2; ++i) cut[i][0] = Rnd(-1, 1), cut[i][1] = Rnd(-1, 1), cut[i][2] = 0, cut[i][3] = Rnd(-1, 1), cut[i][2] = Rnd(-20, 20);
            got = SeeReach(box, m, (const float(*)[4])cut, bits, r), in += got != 0, whole += got == 2;
            for (i = 0; i < 60; ++i) {
                const float p[3] = { Rnd(box[0], box[4]), Rnd(box[1], box[5]), Rnd(box[2], box[6]) };
                int goes = 0;
                for (j = 0; j < 4; ++j) q[j] = p[0] * m[j] + p[1] * m[4 + j] + p[2] * m[8 + j] + m[12 + j];
                if (q[3] < 1 || q[0] < r[0] * q[3] || q[0] > r[2] * q[3] || q[1] < r[1] * q[3] || q[1] > r[3] * q[3]) continue;
                for (j = 0; j < 2; ++j) goes |= bits >> j & 1 && cut[j][0] * q[0] + cut[j][1] * q[1] + cut[j][2] * q[2] + cut[j][3] * q[3] > 0;
                no += goes && !got, all += !goes && got == 2;
            }
        }
        T(in > 1000 && whole > 200 && !no && !all, "%d boxes reach in, %d whole; %d points missed, %d wrongly whole", in, whole, no, all);
    }
    printf("walls_see_test: %d checks, %d failed: %s\n", n, bad, bad ? "FAILED" : "PASSED");
    return bad != 0;
}
