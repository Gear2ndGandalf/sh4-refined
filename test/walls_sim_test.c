// v3.89 W, v3.91 WALLS: native test of See Through Walls' pure rules: src\walls_sim.h and what src\camera_sim.h CamEye makes of them (test\build_walls_test.cmd).
// The world here is a handful of solid boxes; its ray answers as the game's collision query does: the plane where the line first enters
// solid space, none when it starts inside.
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include "../src/camera_sim.h"
#include "walls_ref.h"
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

typedef struct { float lo[3], hi[3]; } Box;
static Box g_box[16];
static int g_boxN;
static int InBox(const Box *b, const float *p) { int k; for (k = 0; k < 3; ++k) if (p[k] <= b->lo[k] || p[k] >= b->hi[k]) return 0; return 1; }
static int Solid(const float *p) { int i; for (i = 0; i < g_boxN; ++i) if (InBox(&g_box[i], p)) return 1; return 0; }
static int Ray(void *ctx, const float *seg, float *pl)
{
    float best = 2.0f;
    int i, k;
    (void)ctx;
    if (Solid(seg)) return 0;
    for (i = 0; i < g_boxN; ++i) {
        float t0 = 0.0f, t1 = 1.0f, sg = 0;
        int ax = -1;
        for (k = 0; k < 3; ++k) {
            const float d = seg[4 + k] - seg[k];
            float a, b;
            if (fabsf(d) < 1e-6f) { if (seg[k] <= g_box[i].lo[k] || seg[k] >= g_box[i].hi[k]) t1 = -1.0f; continue; }
            a = (g_box[i].lo[k] - seg[k]) / d, b = (g_box[i].hi[k] - seg[k]) / d;
            if (a > b) { const float c = a; a = b, b = c; }
            if (a > t0) t0 = a, ax = k, sg = d > 0 ? -1.0f : 1.0f;
            if (b < t1) t1 = b;
        }
        if (ax >= 0 && t0 < t1 && t0 < best) {
            best = t0;
            pl[0] = pl[1] = pl[2] = 0.0f, pl[ax] = sg;
            pl[3] = -sg * (sg < 0 ? g_box[i].lo[ax] : g_box[i].hi[ax]);
        }
    }
    return best <= 1.0f;
}
static void AddBox(float x0, float y0, float z0, float x1, float y1, float z1)
{
    const Box b = { { x0, y0, z0 }, { x1, y1, z1 } };
    g_box[g_boxN++] = b;
}
static CamCfg Cfg(int see)
{
    CamCfg c;
    memset(&c, 0, sizeof c);
    c.on = 1, c.height = 300.0f, c.dist = 700.0f, c.side = 0.0f, c.wall = 1, c.margin = 30.0f, c.zoomIn = 1.0f, c.zoomOut = 0.15f;
    c.see = see;
    return c;
}
static const float kR[3] = { 1, 0, 0 }, kF[3] = { 0, 0, 1 }, kPos[3] = { 0, 0, 0 };
static float Boom(CamState *s, const CamCfg *c, int *fl)  // the eye's distance behind her (one tick)
{
    float e[3] = { 0, 0, 0 };
    T(CamEye(s, c, kR, kF, kPos, 0.0f, 1, 1, 1.0f, Ray, NULL, e, fl), "a finite eye");
    return *fl & CAMF_FP ? 0.0f : -e[2];
}

// a look-at camera as the game's: rows right, down, forward, eye; M = view x projection (reversed depth: near 1, far 0)
static void LookAt(const float *eye, const float *at, float fovy, float aspect, float *cam, float *m)
{
    float f[3], r[3], d[3], v[16], l, h = 1.0f / tanf(fovy * 0.5f), P[4][4] = { 0 };
    int i, j, k;
    for (k = 0; k < 3; ++k) f[k] = at[k] - eye[k];
    l = sqrtf(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
    for (k = 0; k < 3; ++k) f[k] /= l;
    r[0] = f[2], r[1] = 0, r[2] = -f[0];  // down (0,1,0) x f
    l = sqrtf(r[0] * r[0] + r[2] * r[2]), r[0] /= l, r[2] /= l;
    d[0] = f[1] * r[2] - f[2] * r[1], d[1] = f[2] * r[0] - f[0] * r[2], d[2] = f[0] * r[1] - f[1] * r[0];  // f x r
    for (k = 0; k < 3; ++k) cam[k] = r[k], cam[4 + k] = d[k], cam[8 + k] = f[k], cam[12 + k] = eye[k];
    cam[3] = cam[7] = cam[11] = 0, cam[15] = 1;
    for (k = 0; k < 3; ++k) v[4 * k] = r[k], v[4 * k + 1] = d[k], v[4 * k + 2] = f[k], v[4 * k + 3] = 0;
    v[12] = -(eye[0] * r[0] + eye[1] * r[1] + eye[2] * r[2]), v[13] = -(eye[0] * d[0] + eye[1] * d[1] + eye[2] * d[2]);
    v[14] = -(eye[0] * f[0] + eye[1] * f[1] + eye[2] * f[2]), v[15] = 1;
    P[0][0] = h / aspect, P[1][1] = -h, P[2][2] = -10.0f / (60000.0f - 10.0f), P[2][3] = 1, P[3][2] = 600000.0f / (60000.0f - 10.0f);
    for (i = 0; i < 4; ++i) for (j = 0; j < 4; ++j) for (m[4 * i + j] = 0, k = 0; k < 4; ++k) m[4 * i + j] += v[4 * i + k] * P[k][j];
}
static float Rnd(float a, float b) { return a + (b - a) * (float)rand() / RAND_MAX; }
// the eye's rule once more, on its own: how far the wall lets it go, then the easing
typedef struct { double cur; int set; } RefEye;
static double RefEyeStep(RefEye *e, const CamCfg *c, const float *S, const float *D, double wl, double top, double *wall)
{
    float seg[8], pl[4];
    double res = wl, hit = wl, na = 0, nb = 0;
    int k;
    for (k = 0; k < 3; ++k) seg[k] = S[k], seg[4 + k] = S[k] + D[k] * (float)(wl + c->margin);
    seg[3] = seg[7] = 1;
    if (Ray(NULL, seg, pl)) {
        for (k = 0; k < 4; ++k) na += pl[k] * seg[k], nb += pl[k] * seg[4 + k];
        if (na < 0) na = -na, nb = -nb;
        if (nb < 0) hit = fmin(wl, fmax(0, na / (na - nb) * (wl + c->margin) - 2));
        if (nb < c->margin) res = na <= c->margin ? 0 : fmin(wl, (na - c->margin) / (na - nb) * (wl + c->margin));
        *wall = hit;
        if (fabs(pl[1]) < fmax(fabs(pl[0]), fabs(pl[2]))) { const double t = fmin(wl, 0.55 * c->dist); res = fmax(res, t), hit = fmax(hit, t); }
    } else *wall = 1e30;
    if (D[1] < 0) { const double lim = top / -D[1]; res = fmin(res, lim), hit = fmin(hit, lim); }
    if (!e->set) e->cur = res, e->set = 1;
    else if (e->cur < res) e->cur = fmin(res, e->cur + (wl - e->cur) * c->zoomOut);
    else e->cur = fmin(hit, e->cur - (e->cur - res) * c->zoomIn);
    return e->cur;
}

int main(void)
{
    int i, k, known, fl;
    // ---- the ini's words
    T(StwModeOfText("Off", &known) == STW_OFF && known, "Off");
    T(StwModeOfText("small", &known) == STW_SMALL && known, "small");
    T(StwModeOfText("WIDE", &known) == STW_WIDE && known, "WIDE");
    T(StwModeOfText("0", &known) == STW_OFF && StwModeOfText("1", &known) == STW_SMALL && StwModeOfText("2", &known) == STW_WIDE, "digits");
    T(StwModeOfText("", &known) == STW_WIDE && known && StwModeOfText("Offx", &known) == STW_WIDE && !known, "empty and unknown: Wide");

    // ---- the eye: a wall at these distances behind her (Distance 700, Height 300, margin 30): on, never nearer than 0.55 x 700 = 385
    {
        static const float at[8] = { 40, 60, 100, 150, 200, 300, 400, 600 }, old[8] = { 0, 0, 70, 120, 170, 270, 370, 570 }, now[8] = { 385, 385, 385, 385, 385, 385, 385, 570 };
        for (i = 0; i < 8; ++i) {
            CamState a, b;
            CamCfg c0 = Cfg(0), c1 = Cfg(STW_WIDE);
            float x;
            memset(&a, 0, sizeof a), a.wReset = 1, b = a;
            g_boxN = 0, AddBox(-5000, -2000, -at[i] - 900, 5000, 500, -at[i]);
            x = Boom(&a, &c0, &fl);
            T(fabsf(x - old[i]) < 0.6f && !(fl & CAMF_PAST) && !StwBlocked(a.curB, a.stwWall), "Off: wall at %.0f: %.1f, was %.0f", at[i], x, old[i]);
            x = Boom(&b, &c1, &fl);
            T(fabsf(x - now[i]) < 0.6f && !!(fl & CAMF_PAST) == (at[i] < 410), "on: wall at %.0f: %.1f, wanted %.0f", at[i], x, now[i]);
            T(StwBlocked(b.curB, b.stwWall) == (at[i] < 385), "the wall at %.0f is in the way: the eye %.1f, the wall %.1f", at[i], b.curB, b.stwWall);
            T(fabsf(b.stwPlane[2]) == 1, "its plane is known");
        }
        {   // a slope holds as before; walls and floors are told by the larger part of the normal
            const float slope[4] = { 0, -0.8f, 0.6f, 0 }, steep[4] = { 0.3f, -0.6f, 0.75f, 0 }, corner[4] = { 0.56f, -0.6f, 0.57f, 0 }, bad4[4] = { sqrtf(-1.0f), 0, 0, 0 };
            float r = 100, h = 130;
            T(!StwBoom(700, 700, slope, &r, &h) && r == 100 && h == 130, "a slope is not passed");
            T(!StwBoom(700, 700, corner, &r, &h) && r == 100, "nor one whose level parts are both smaller");
            T(!StwBoom(700, 700, bad4, &r, &h) && r == 100, "not a number: held");
            T(StwBoom(700, 700, steep, &r, &h) && fabsf(r - 385) < 0.01f && fabsf(h - 385) < 0.01f, "a steep wall is");
        }
        for (i = 0; i < 2; ++i) {  // a short boom: 0.55 of the set distance too; a long one has no 300 of ours any more
            CamState s;
            CamCfg c = Cfg(STW_WIDE);
            float x;
            memset(&s, 0, sizeof s), s.wReset = 1, c.dist = i ? 1200.0f : 200.0f;
            g_boxN = 0, AddBox(-5000, -2000, -3000, 5000, 500, -50);
            x = Boom(&s, &c, &fl);
            T(fabsf(x - (i ? 660 : 110)) < 0.7f, "Distance %.0f: 0.55 of it: %.1f", c.dist, x);
        }
    }
    // ---- against the rule written once more: a walk through a room with pillars, a slope of boxes, a ceiling limit; then a place without walls: on = off
    for (known = 0; known < 2; ++known) {
        CamState b, z;
        CamCfg c1 = Cfg(STW_WIDE), c0 = Cfg(0);
        RefEye e = { 0 };
        float ang = 0, pos[3] = { 0, 0, 0 }, tilt = 0;
        double worst = 0, wworst = 0;
        int past = 0, diff = 0;
        memset(&b, 0, sizeof b), b.wReset = 1, z = b;
        c1.zoomIn = 0.5f, c1.ceil = 460.0f, c0 = c1, c0.see = 0;
        g_boxN = 0;
        if (!known) AddBox(-1500, -900, -1500, -600, 300, 1500), AddBox(600, -900, -1500, 1500, 300, 1500), AddBox(-600, -900, 600, 600, 300, 1500), AddBox(-600, -900, -1500, 600, 300, -600), AddBox(100, -900, 100, 220, 300, 220);
        AddBox(-5000, 0.5f, -5000, 5000, 900, 5000);  // the floor
        srand(7);
        for (i = 0; i < 60000; ++i) {
            float e1[3] = { 0 }, e0[3] = { 0 }, R[3], F[3], S[3], D[3];
            double wl = 0, wall, want;
            int f1 = 0, f0 = 0;
            ang += Rnd(-0.1f, 0.11f), tilt += Rnd(-0.03f, 0.03f), tilt = tilt < -0.6f ? -0.6f : tilt > 0.6f ? 0.6f : tilt;
            for (k = 0; k < 3; k += 2) pos[k] += Rnd(-12, 12), pos[k] = pos[k] < -540 ? -540 : pos[k] > 540 ? 540 : pos[k];
            R[0] = cosf(ang), R[1] = 0, R[2] = -sinf(ang), F[0] = sinf(ang) * cosf(tilt), F[1] = sinf(tilt), F[2] = cosf(ang) * cosf(tilt);
            CamEye(&b, &c1, R, F, pos, 0, 1, 1, 1.0f, Ray, NULL, e1, &f1);
            CamEye(&z, &c0, R, F, pos, 0, 1, 1, 1.0f, Ray, NULL, e0, &f0);
            if (known) { diff += memcmp(e0, e1, sizeof e0) || f0 != f1; continue; }
            S[0] = pos[0], S[1] = -280, S[2] = pos[2];
            for (k = 0; k < 3; ++k) D[k] = -F[k] * 700 - (k == 1 ? 20 : 0), wl += (double)D[k] * D[k];
            for (wl = sqrt(wl), k = 0; k < 3; ++k) D[k] /= (float)wl;
            want = RefEyeStep(&e, &c1, S, D, wl, 460 - 280, &wall);
            if (fabs(want - b.curB) > worst) worst = fabs(want - b.curB);
            if (fabs(fmin(wall, 1e4) - fmin(b.stwWall, 1e4)) > wworst) wworst = fabs(fmin(wall, 1e4) - fmin(b.stwWall, 1e4));
            past += StwBlocked(b.curB, b.stwWall);
        }
        if (known) T(!diff, "no wall in the way: %d of 60000 eyes differ from the old camera", diff);
        else T(worst < 0.1 && wworst < 0.1 && past > 5000, "the eye is at most %.3f from the rule's, the wall %.3f (%d of 60000 past a wall)", worst, wworst, past);
    }

    // ---- sight tests start on her side of the wall
    {
        const float chest[3] = { 0, -190, 0 }, eye[3] = { 0, -300, -300 }, in[3] = { 0, -300, -60 }, wall[4] = { 0, 0, 1, 100 }, back[4] = { 0, 0, -1, -100 };
        float o[3], o2[3];
        T(StwOpening(wall, chest, eye, o) && o[2] > -100.0f && o[2] < -80.0f, "z %.1f", o[2]);
        T(StwOpening(back, chest, eye, o2) && !memcmp(o, o2, sizeof o), "whichever way the plane looks");
        T(!StwOpening(wall, chest, in, o), "an eye in the room looks for itself");
    }

    // ---- how wide: the same time at every frame rate; sizes; a long or bad step
    {
        static const int fps[6] = { 30, 60, 90, 120, 144, 180 };
        for (i = 0; i < 6; ++i) {
            StwSize s = { 0, 0 };
            RefSize r = { 0, 0 };
            double worst = 0, w;
            float last = 0;
            for (k = 0; k < fps[i] * 3; ++k) {
                const int b = k < fps[i] || (k > fps[i] * 2 && k < fps[i] * 2 + 20);
                StwSizeStep(&s, b, 1.0f / fps[i]), w = RefWide(&r, STW_WIDE, b, 1.0 / fps[i]);
                worst = fmax(worst, fabs(w - StwWideNow(STW_WIDE, &s)));
                if (k == fps[i] / 3 - 1) last = s.open;
            }
            T(worst < 1e-3, "%d a second: %.5f from the rule", fps[i], worst);
            T(fabsf(last - (1 - powf(0.8f, 10))) < 0.002f, "%d a second: %.3f open after a third of a second", fps[i], last);
        }
        {
            StwSize s = { 1, 1 };
            T(StwWideNow(STW_WIDE, &s) == 3.2f && StwWideNow(STW_SMALL, &s) == 1.6f, "3.2 and 1.6 times her width");
            StwSizeStep(&s, 0, 0.03f), T(s.open == 1 && !s.thing, "a thing in the picture before keeps it open once more");
            StwSizeStep(&s, 0, -1), T(s.open == 1, "a step back in time: nothing");
            StwSizeStep(&s, 0, 60), T(s.open > 0.4f, "a long step counts for a tenth of a second");
            s.open = 0.005f, StwSizeStep(&s, 0, 0.001f), T(s.open == 0, "it gets there");
        }
    }

    // ---- the oval, the cut and the box test against the rule written once more; 4:3 to 32:9, both heights, walls and free views
    {
        static const float asp[5] = { 4 / 3.0f, 16 / 10.0f, 16 / 9.0f, 21 / 9.0f, 32 / 9.0f };
        double worst = 0;
        int views = 0, none = 0, walls = 0, sides = 0, parts = 0, ins = 0, things = 0, wrong = 0, wthing = 0, close = 0;
        srand(11);
        for (i = 0; i < 60000; ++i) {
            const float feet[3] = { Rnd(-900, 900), Rnd(-400, 400), Rnd(-900, 900) }, high = i & 1 ? 330.0f : 318.0f, a = Rnd(0, 6.283f), dist = i % 9 ? Rnd(60, 900) : Rnd(0, 150);
            const float eye[3] = { feet[0] + sinf(a) * dist, feet[1] - Rnd(20, i % 7 ? 460.0f : 900.0f), feet[2] + cosf(a) * dist }, wide = Rnd(1, 3.2f), b = Rnd(0, 6.283f), ny = Rnd(-0.6f, 0.6f);
            const float at[3] = { feet[0] + Rnd(-120, 120), feet[1] - Rnd(100, 300), feet[2] + Rnd(-120, 120) }, wall[4] = { cosf(b) * 0.9f, ny, sinf(b) * 0.9f, Rnd(-500, 500) }, *const w = i % 3 ? wall : NULL;
            float cam[16], m[16];
            double inv[16];
            StwView v;
            RefView r;
            int x, y;
            LookAt(eye, at, 0.9f, asp[i % 5], cam, m);
            memset(&v, 0, sizeof v), memset(&r, 0, sizeof r);
            x = StwLookMake(m, eye, feet, high, wide, w, &v), y = RefMake(m, eye, feet, high, wide, w, &r);
            if (i < 500) T(StwMatOk(m, cam) && StwInvert(m, inv), "the camera's matrix is known");
            if (x != y) { ++none; continue; }
            if (!x) continue;
            ++views, walls += w && v.cut[0] != 0;
            worst = fmax(worst, fmax(fmax(fabs(v.o.x - r.x), fabs(v.o.y - r.y)), fmax(fabs(v.o.rx - r.rx) / (1 + r.rx), fabs(v.o.ry - r.ry))));
            {   // (a body wholly above or below the picture, or seen upside down from above, has no such oval)
                float f[3], h[3];
                if (StwPoint(m, feet[0], feet[1], feet[2], f) && StwPoint(m, feet[0], feet[1] - high, feet[2], h) && f[1] < 1.6f && h[1] > -1.6f && h[1] > f[1])
                    T(v.o.y + v.o.ry <= 1.6001f && v.o.y - v.o.ry >= -1.6001f, "at most 1.6 up and down");
            }
            for (k = 0; k < 20; ++k) {
                const double p[3] = { feet[0] + Rnd(-500, 500), feet[1] + Rnd(-500, 100), feet[2] + Rnd(-500, 500) }, d = RefNear(&r, p);
                const float q[3] = { (float)p[0], (float)p[1], (float)p[2] };
                float c[4];
                StwXf(m, q, c);
                if (fabs(d) > 0.5) sides += (d > 0) != (v.cut[0] * c[0] + v.cut[1] * c[1] + v.cut[2] * c[2] + v.cut[3] * c[3] > 0);
            }
            for (k = 0; k < 6; ++k) {
                const float big = k < 3 ? 60.0f : 900.0f, t = Rnd(0, 1.2f), cx = feet[0] + (eye[0] - feet[0]) * t + Rnd(-150, 150), cy = feet[1] - Rnd(0, 330), cz = feet[2] + (eye[2] - feet[2]) * t + Rnd(-150, 150);
                float box[8] = { cx - Rnd(0, big), cy - Rnd(0, big), cz - Rnd(0, big), 1, cx + Rnd(0, big), cy + Rnd(0, big), cz + Rnd(0, big), 1 };
                int t1 = 0, t2 = 0, i1, i2;
                double edge;
                i1 = StwInWay(&v, m, box, &t1), i2 = RefPart(&r, m, box, box + 4, &t2, &edge);
                ++parts, ins += i2, things += t2;
                if (edge < 1e-3) { ++close; continue; }
                wrong += i1 != i2, wthing += t1 != t2;
            }
        }
        T(views > 40000 && none < 6 && walls > 20000, "%d views, %d with one side only, %d cut along a wall", views, none, walls);
        T(worst < 5e-3, "the oval: at most %.5f of the picture from the rule's", worst);
        T(!sides, "the cut: %d points on the other side", sides);
        T(parts > 200000 && ins > 40000 && things > 3000 && !wrong && wthing <= 3, "%d boxes, %d in the way, %d things before her; %d and %d judged otherwise (%d close calls left out)", parts, ins, things, wrong, wthing, close);
        {
            StwView v = { 0 };
            int t = 0;
            v.wide = 1;
            T(StwInWay(&v, NULL, NULL, &t) == 1 && !t, "a part without a box is always drawn in halves");
        }
    }
    // ---- a matrix that is something else
    {
        const float eye[3] = { 60, -330, -320 }, at[3] = { 40, -260, 0 };
        float cam[16], m[16], m2[16], c2[16];
        double inv[16];
        LookAt(eye, at, 0.9f, 16 / 9.0f, cam, m);
        memcpy(m2, m, sizeof m), m2[1] = -m2[1], m2[5] = -m2[5], m2[9] = -m2[9], m2[13] = -m2[13];
        T(StwMatOk(m, cam) && !StwMatOk(m2, cam), "upside down: refused");
        memcpy(c2, cam, sizeof cam), c2[14] -= 60;
        T(!StwMatOk(m, c2), "another eye: refused");
        memset(m2, 0, sizeof m2);
        T(!StwMatOk(m2, cam) && !StwInvert(m2, inv), "zeros: refused");
    }
    // ---- the pattern: each threshold once, as the rule's; the middle keeps a few dots
    {
        int seen[256] = { 0 }, x, y, dup = 0, other = 0, stay = 0;
        for (y = 0; y < 8; ++y) for (x = 0; x < 8; ++x) dup += seen[StwThreshold(x, y)]++, other += StwThreshold(x, y) != RefTile(x, y), stay += StwThreshold(x, y) + STW_SHARE < 255;
        T(!dup && !other && stay == 5, "%d twice, %d not the rule's, %d of 64 stay in the middle", dup, other, stay);
    }
    printf("walls_sim_test: %d checks, %d failed: %s\n", n, bad, bad ? "FAILED" : "PASSED");
    return bad != 0;
}
