// v3.89 W: native test of See Through Walls' pure rules: src\walls_sim.h and what src\camera_sim.h CamEye makes of them (test\build_walls_test.cmd).
// The world here is a handful of solid boxes; its ray answers as the game's collision query does: the plane where the line first enters
// solid space, none when it starts inside.
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include "../src/camera_sim.h"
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
static int g_boxN, g_door, g_asked;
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
static int Thing(void *ctx, const float *cross, const float *plane) { (void)ctx, (void)cross, (void)plane; ++g_asked; return g_door; }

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
static int Planes(StwPlanes *w, const float *eye)  // as walls.inc StwFrame asks
{
    const float mid[3] = { 0, -STW_MID, 0 }, from[5][3] = { { 0, -STW_CHEST, 0 }, { 0, -STW_HEAD, 0 }, { 0, -STW_HIP, 0 }, { -STW_SIDE, -STW_CHEST, 0 }, { STW_SIDE, -STW_CHEST, 0 } };
    float pl[5][4];
    int hit[5], i, k;
    memset(w, 0, sizeof *w);
    for (i = 0; i < 5; ++i) {
        float seg[8], d[3], l = 0;
        for (k = 0; k < 3; ++k) d[k] = eye[k] - from[i][k], l += d[k] * d[k];
        l = sqrtf(l);
        for (k = 0; k < 3; ++k) seg[k] = from[i][k], seg[4 + k] = eye[k] + d[k] / l * STW_PRE;
        seg[3] = seg[7] = 1;
        hit[i] = Ray(NULL, seg, pl[i]);
    }
    if (!(hit[0] && StwAddPlane(w, pl[0], mid, eye)) && hit[1] && hit[2]) StwAddPlane(w, pl[2], mid, eye);
    for (i = 3; i < 5; ++i) if (w->blocked && hit[i]) StwAddPlane(w, pl[i], mid, eye);
    k = Solid(eye);
    w->outside = w->blocked && (k || w->past < 0.0f);
    if (!w->blocked) StwFreeView(w, mid, eye);
    return w->blocked;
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

    // ---- the eye: a wall at these distances behind her (Distance 700, Height 300, margin 30)
    {
        static const float at[7] = { 40, 60, 100, 150, 200, 300, 400 }, old[7] = { 0, 0, 70, 120, 170, 270, 370 }, now[7] = { 290, 300, 300, 300, 300, 300, 370 };
        for (i = 0; i < 7; ++i) {
            CamState a, b, d;
            CamCfg c0 = Cfg(0), c1 = Cfg(STW_WIDE);
            float x;
            memset(&a, 0, sizeof a), a.wReset = 1, b = d = a, d.stwThing = Thing;
            g_boxN = 0, AddBox(-5000, -2000, -at[i] - 900, 5000, 500, -at[i]);
            x = Boom(&a, &c0, &fl);
            T(fabsf(x - old[i]) < 0.6f && !(fl & CAMF_PAST), "Off: wall at %.0f: %.1f, was %.0f", at[i], x, old[i]);
            x = Boom(&b, &c1, &fl);
            T(fabsf(x - now[i]) < 0.6f, "on: wall at %.0f: %.1f, wanted %.0f", at[i], x, now[i]);
            T(!!(fl & CAMF_PAST) == (at[i] < 330), "past flag at %.0f", at[i]);
            T(x <= at[i] + STW_PAST + 0.1f, "never more than %.0f past the wall", STW_PAST);
            g_door = 1, x = Boom(&d, &c1, &fl);
            T(fabsf(x - old[i]) < 0.6f, "a door at %.0f holds the eye as before: %.1f", at[i], x);
        }
        // a slope or a floor holds as before
        {
            const float S[3] = { 0, -300, 0 }, D[3] = { 0, 0, -1 }, slope[4] = { 0, -0.8f, 0.6f, -140.0f + 300.0f * -0.8f + 200.0f };
            float r = 100, h = 130;
            T(StwBoom(S, D, 700, 730, slope, NULL, NULL, &r, &h) != STWB_PAST && r == 100 && h == 130, "a slope is not passed");
        }
        // a short boom is not made longer than it was wanted
        {
            CamState s;
            CamCfg c = Cfg(STW_WIDE);
            float x;
            memset(&s, 0, sizeof s), s.wReset = 1, c.dist = 200.0f, c.height = 300.0f;
            g_boxN = 0, AddBox(-5000, -2000, -950, 5000, 500, -50);
            x = Boom(&s, &c, &fl);
            T(fabsf(x - 110.0f) < 0.6f, "Distance 200: 0.55 of it: %.1f", x);
        }
    }
    // ---- switched off, and held everywhere: the old camera bit for bit, over a walk through a room with a pillar
    {
        CamState a, b;
        CamCfg c0 = Cfg(0), c1 = Cfg(STW_WIDE);
        float ang = 0, pos[3] = { 0, 0, 0 };
        int diff = 0;
        memset(&a, 0, sizeof a), a.wReset = 1, b = a, b.stwThing = Thing, g_door = 1;
        c0.side = c1.side = 60.0f, c0.zoomIn = c1.zoomIn = 0.5f, c0.ceil = c1.ceil = 460.0f;
        g_boxN = 0, AddBox(-1500, -900, -1500, -600, 300, 1500), AddBox(600, -900, -1500, 1500, 300, 1500), AddBox(-600, -900, 600, 600, 300, 1500), AddBox(-600, -900, -1500, 600, 300, -600);
        AddBox(100, -900, 100, 220, 300, 220);
        srand(7);
        for (i = 0; i < 40000; ++i) {
            float e0[3] = { 0 }, e1[3] = { 0 }, R[3], F[3];
            int f0 = 0, f1 = 0;
            ang += Rnd(-0.1f, 0.11f);
            for (k = 0; k < 3; k += 2) pos[k] += Rnd(-12, 12), pos[k] = pos[k] < -540 ? -540 : pos[k] > 540 ? 540 : pos[k];
            R[0] = cosf(ang), R[1] = 0, R[2] = -sinf(ang), F[0] = sinf(ang), F[1] = 0, F[2] = cosf(ang);
            CamEye(&a, &c0, R, F, pos, 0, 1, 1, 1.0f, Ray, NULL, e0, &f0);
            CamEye(&b, &c1, R, F, pos, 0, 1, 1, 1.0f, Ray, NULL, e1, &f1);
            if (memcmp(e0, e1, sizeof e0) || f0 != f1) ++diff;
        }
        T(!diff, "%d of 40000 eyes differ from the old camera", diff);
    }
    // ---- the eye comes back in front of a door without a jump, and gets there
    {
        CamState s;
        CamCfg c = Cfg(STW_WIDE);
        float x, p, step = 0;
        c.zoomIn = 0.2f;
        memset(&s, 0, sizeof s), s.wReset = 1, s.stwThing = Thing, g_door = 0;
        g_boxN = 0, AddBox(-5000, -2000, -1100, 5000, 500, -200);
        p = Boom(&s, &c, &fl);
        g_door = 1;
        for (i = 0; i < 60; ++i) {
            x = Boom(&s, &c, &fl);
            if (p - x > step) step = p - x;
            p = x;
        }
        T(step < 40.0f && fabsf(p - 170.0f) < 1.0f, "steps %.1f, ends at %.1f", step, p);
    }

    // ---- what blocks
    {
        StwPlanes w;
        float eye[3] = { 0, -300, -300 }, p[3];
        g_boxN = 0;
        T(!Planes(&w, eye) && w.n == 1, "an open room: a free view");
        for (k = 0; k < 3; ++k) p[k] = 0;
        p[1] = -STW_MID;
        T(!StwOpens(&w, -STW_FLOOR, p), "nothing opens at her");
        p[2] = 100;
        T(!StwOpens(&w, -STW_FLOOR, p), "nothing opens behind her");
        p[1] = -220, p[2] = -150;
        T(StwOpens(&w, -STW_FLOOR, p), "a thing before her opens");
        p[1] = 0;
        T(!StwOpens(&w, -STW_FLOOR, p), "the floor before her stays");
        // a wall behind her, the eye beyond it
        AddBox(-3000, -1000, -900, 3000, 500, -100);
        T(Planes(&w, eye) && w.outside && fabsf(w.past - 200.0f) < 1.0f, "a wall: past %.1f", w.past);
        p[0] = 0, p[1] = -200, p[2] = -101;
        T(StwOpens(&w, -STW_FLOOR, p), "the wall opens");
        p[0] = 500, p[2] = -20;
        T(!StwOpens(&w, -STW_FLOOR, p), "a side wall beside her stays");
        p[0] = 0, p[2] = 400;
        T(!StwOpens(&w, -STW_FLOOR, p), "the far wall stays");
        p[1] = 5, p[2] = -200;
        T(!StwOpens(&w, -STW_FLOOR, p), "the floor behind the wall stays");
        {
            const float chest[3] = { 0, -STW_CHEST, 0 };
            float o[3];
            T(StwOpening(&w, chest, eye, o) && !Solid(o) && o[2] > -100.0f && o[2] < -80.0f, "sight tests start on her side: z %.1f", o[2]);
            eye[2] = -60;
            T(!StwOpening(&w, chest, eye, o), "an eye in the room looks for itself");
            eye[2] = -300;
        }
        // she stands with her back to it: the plane does not reach her
        g_boxN = 0, AddBox(-3000, -1000, -900, 3000, 500, -42);
        T(Planes(&w, eye), "a wall at her back");
        p[0] = 0, p[1] = -150, p[2] = -34;
        T(!StwOpens(&w, -STW_FLOOR, p), "her back is on the kept side");
        p[2] = -43;
        T(StwOpens(&w, -STW_FLOOR, p), "the wall is not");
        // a corner: both walls
        g_boxN = 0, AddBox(-3000, -1000, -2000, 3000, 500, -100), AddBox(100, -1000, -100, 2000, 500, 3000);
        eye[0] = 220, eye[2] = -260;
        T(Planes(&w, eye) && w.n >= 2, "a corner: %d plane(s)", w.n);
        p[0] = 101, p[1] = -200, p[2] = 0;
        T(StwOpens(&w, -STW_FLOOR, p), "the corner's second wall opens");
        p[0] = 0, p[2] = -101;
        T(StwOpens(&w, -STW_FLOOR, p), "and the first");
        p[0] = -200, p[2] = 100;
        T(!StwOpens(&w, -STW_FLOOR, p), "the rest of the room stays");
        // a doorway: she has walked through, the eye is still in the other room: the view through it is free, the frame's edges open near her
        g_boxN = 0, AddBox(-3000, -1000, -140, -70, 500, -100), AddBox(70, -1000, -140, 3000, 500, -100);
        eye[0] = 0, eye[2] = -300;
        T(!Planes(&w, eye), "through the doorway: free");
        p[0] = 75, p[2] = -120;
        T(StwOpens(&w, -STW_FLOOR, p), "the frame before her opens in the oval");
        // a pillar between them, the eye in the room; then she beside it: its flank must not open the room behind her
        g_boxN = 0, AddBox(-70, -1000, -200, 70, 500, -110);
        T(Planes(&w, eye) && !w.outside && w.past > 0, "a pillar blocks, the eye is not outside");
        T(StwTarget(STW_WIDE, &w) == STW_F_IN && StwTarget(STW_SMALL, &w) == 1.0f, "a pillar's opening");
        {
            const float flank[4] = { 1, 0, 0, -3 }, mid[3] = { 5, -150, 0 }, e2[3] = { 100, -300, -300 };
            memset(&w, 0, sizeof w);
            T(!StwAddPlane(&w, flank, mid, e2) && !w.blocked, "a flank she stands beside is refused");
        }
        // a low ceiling with the eye above it
        {
            const float lo[3] = { -500, -420, -500 }, hi[3] = { 500, -400, 500 }, eye2[3] = { 0, -600, -200 }, chest[3] = { 0, -190, 0 };
            memset(&w, 0, sizeof w);
            T(StwCeiling(lo, hi, eye2, chest, -325), "a ceiling between");
            T(!StwCeiling(lo, hi, eye, chest, -325), "the eye below it: not between");
            StwAddCeiling(&w, hi[1], eye2);
            p[0] = 0, p[1] = -401, p[2] = 0;
            T(w.outside && StwOpens(&w, -STW_FLOOR, p), "it opens");
            p[1] = -300;
            T(!StwOpens(&w, -STW_FLOOR, p), "what is below it stays");
        }
    }

    // ---- how large: the wall never fills the picture round a small hole, and no jump at any frame rate
    {
        StwPlanes w;
        static const int fps[5] = { 30, 60, 90, 144, 180 };
        float open[5], close[5];
        memset(&w, 0, sizeof w), w.blocked = w.outside = 1;
        w.past = 5, T(StwTarget(STW_SMALL, &w) == STW_F_FULL && StwTarget(STW_WIDE, &w) == STW_F_FULL, "just past the wall: the whole picture");
        w.past = 200, T(StwTarget(STW_SMALL, &w) == 1.0f && StwTarget(STW_WIDE, &w) == STW_F_OUT, "far past it: 1 and 3");
        {
            float last = 1e9f, big = 0;
            for (w.past = -39; w.past < 250; w.past += 1.0f) {
                const float f = StwTarget(STW_WIDE, &w);
                T(f <= last + 1e-4f, "shrinks only");
                if (last < 1e8f && last - f > big) big = last - f;
                last = f;
            }
            T(big < 0.2f, "at most %.3f a unit", big);
        }
        w.past = 200;
        for (i = 0; i < 5; ++i) {
            float x = 1, last = 1, big = 0;
            for (k = 0; k < fps[i] / 4; ++k) {
                x = StwStep(x, 3, 1.0f / fps[i], &w);
                T(x >= last && x <= 3, "opens without shaking");
                if (x - last > big) big = x - last;
                last = x;
            }
            open[i] = x;
            T(big <= 2.0f * (1.0f - expf(-1.0f / (fps[i] * STW_TAU_OPEN))) + 1e-4f, "largest step %.3f at %d fps", big, fps[i]);
            for (k = 0; k < fps[i] * 2 / 5; ++k) x = StwStep(x, 1, 1.0f / fps[i], &w);
            close[i] = x;
        }
        for (i = 0; i < 5; ++i) T(open[i] > 2.85f && close[i] < 1.15f && fabsf(open[i] - open[1]) < 0.06f && fabsf(close[i] - close[1]) < 0.06f, "%d fps: %.3f, %.3f", fps[i], open[i], close[i]);
        w.past = 20, T(StwStep(1.7f, 12, 0.016f, &w) == 12, "the wall comes in between: at once");
        w.outside = 0, T(StwStep(1, 1.7f, 0.016f, &w) < 1.4f, "a pillar: in time");
        T(StwEase(1, 3, 5.0f, STW_TAU_OPEN) < 3 && StwEase(1, 3, -1, STW_TAU_OPEN) == 1, "a long or bad time step");
    }

    // ---- the matrix, the clip planes, the oval, the parts; 4:3 to 32:9
    {
        static const float asp[5] = { 4 / 3.0f, 16 / 10.0f, 16 / 9.0f, 21 / 9.0f, 32 / 9.0f };
        for (i = 0; i < 5; ++i) {
            const float eye[3] = { 60, -330, -320 }, at[3] = { 40, -260, 0 }, mid[3] = { 0, -STW_MID, 0 };
            float cam[16], m[16], vp[4] = { 0, 0, 1080 * asp[i], 1080 }, bone[6][3] = { { 0, -300, 0 }, { -40, -230, 5 }, { 40, -230, -5 }, { 0, -150, 0 }, { -15, -8, 10 }, { 15, -8, -10 } };
            double inv[16];
            StwBody b;
            StwOval o;
            StwPlanes w;
            LookAt(eye, at, 0.9f, asp[i], cam, m);
            T(StwMatOk(m, cam), "the game's matrix is known (%.2f)", asp[i]);
            {
                float m2[16], c2[16];
                memcpy(m2, m, sizeof m), m2[1] = -m2[1], m2[5] = -m2[5], m2[9] = -m2[9], m2[13] = -m2[13];
                T(!StwMatOk(m2, cam), "upside down: refused");
                memcpy(c2, cam, sizeof cam), c2[14] -= 60;
                T(!StwMatOk(m, c2), "another eye: refused");
                memset(m2, 0, sizeof m2);
                T(!StwMatOk(m2, cam) && !StwInvert(m2, inv), "zeros: refused");
            }
            T(StwInvert(m, inv), "it can be turned round");
            for (k = 0; k < 400; ++k) {
                const float a = Rnd(0, 6.28f), pl[4] = { cosf(a), 0, sinf(a), Rnd(-300, 300) }, p[3] = { Rnd(-800, 800), Rnd(-600, 50), Rnd(-250, 900) };
                float c[4], q[4], d0 = pl[0] * p[0] + pl[1] * p[1] + pl[2] * p[2] + pl[3], d1;
                T(StwClipPlane(inv, pl, q), "a plane");
                StwXf(m, p, c), d1 = c[0] * q[0] + c[1] * q[1] + c[2] * q[2] + c[3] * q[3];
                if (fabsf(d0) > 1.0f) T((d0 > 0) == (d1 > 0), "a clip plane keeps the world plane's side (%.2f, %g)", d0, d1);
            }
            T(StwBodyFit(m, vp, mid, (const float(*)[3])bone, 6, &b), "her outline");
            T(StwMakeOval(m, vp, mid, &b, 1, 0.3f, &o), "an oval");
            for (k = 0; k < 6; ++k) {
                float x, y, d;
                StwScreen(m, vp, bone[k], &x, &y, &d);
                T(StwCover(&o, 0.3f, x, y) > 0.5f, "aspect %.2f: bone %d lies in the opening (%.2f)", asp[i], k, StwCover(&o, 0.3f, x, y));
            }
            {
                float x, y, d, kx, ky;
                StwScreen(m, vp, mid, &x, &y, &d), StwScale(m, vp, d, &kx, &ky);
                T(o.rx / kx < 125 && o.ry / ky < 245 && fabsf(kx / ky - 1) < 0.01f, "small: %.0f x %.0f units", o.rx / kx, o.ry / ky);
            }
            g_boxN = 0, AddBox(-3000, -1000, -900, 3000, 500, -100), Planes(&w, eye);
            {
                const float wall[2][3] = { { -400, -500, -101 }, { 400, 0, -99 } }, far_[2][3] = { { -400, -500, 500 }, { 400, 0, 510 } }, flr[2][3] = { { -400, 0, -100 }, { 400, 10, 600 } };
                const float side_[2][3] = { { 1300, -500, -110 }, { 1310, 0, -60 } }, both[2][3] = { { -400, -500, -101 }, { 400, 20, -99 } };
                T(StwPart(m, vp, &w, -STW_FLOOR, &o, wall[0], wall[1]) == STWP_CUT_FLOOR, "the wall is cut (it reaches the floor)");
                T(StwPart(m, vp, &w, -STW_FLOOR, &o, both[0], both[1]) == STWP_CUT_FLOOR, "a wall and floor in one part");
                T(StwPart(m, vp, &w, -STW_FLOOR, &o, far_[0], far_[1]) == STWP_PLAIN, "the far wall is not touched");
                T(StwPart(m, vp, &w, -STW_FLOOR, &o, flr[0], flr[1]) == STWP_PLAIN, "the floor is not touched");
                T(StwPart(m, vp, &w, -STW_FLOOR, &o, NULL, NULL) == STWP_CUT_FLOOR, "no box: cut by the planes");
                T(StwPart(m, vp, &w, -STW_FLOOR, &o, side_[0], side_[1]) == STWP_PLAIN, "off the oval");
            }
            T(!StwMakeOval(m, vp, eye, &b, 1, 0.3f, &o), "she stands at the eye: nothing");
        }
    }

    // ---- the rim: each threshold once, the open share follows the cover, a hard rim where lines are drawn
    for (k = 0; k < STWX_N; ++k) {
        int seen[256] = { 0 }, x, y, c, dup = 0;
        for (y = 0; y < 8; ++y) for (x = 0; x < 8; ++x) dup += seen[StwThreshold(k, x, y)]++;
        T(!dup, "pattern %d: %d thresholds twice", k, dup);
        for (c = 0; c <= 8; ++c) {
            int open = 0;
            for (y = 0; y < 8; ++y) for (x = 0; x < 8; ++x) { const int a = c * 255 / 8 + StwThreshold(k, x, y); open += (a > 255 ? 255 : a) >= 254; }
            T(abs(open - 8 * c) <= 1, "pattern %d, cover %d/8: %d of 64 open", k, c, open);
        }
    }
    T(kStwRim[STWL_HARD].rim == 0 && kStwRim[STWL_DOF].rim < kStwRim[STWL_PLAIN].rim, "rims");
    T(StwCell(1, 480) == 1 && StwCell(1, 2160) == 2 && StwCell(3, 1440) == 3, "dots grow with the picture");
    printf("walls_sim_test: %d checks, %d failed: %s\n", n, bad, bad ? "FAILED" : "PASSED");
    return bad != 0;
}
