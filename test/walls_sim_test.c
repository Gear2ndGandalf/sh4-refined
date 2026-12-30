// v3.89 W, v3.91 WALLS: native test of See Through Walls' pure rules: src\walls_sim.h and what src\camera_sim.h CamEye makes of them (test\build_walls_test.cmd).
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
        if (fabs(pl[1]) < fmax(fabs(pl[0]), fabs(pl[2]))) { const double t = fmin(wl, 0.55 * c->dist); if (D[1] > 0) { const double g = (280.0 - 30.0) / D[1], r0 = res, h0 = hit; res = fmin(fmax(res, t), fmax(g, r0)), hit = fmin(fmax(hit, t), fmax(g, h0)); } else res = fmax(res, t), hit = fmax(hit, t); }  // v3.109.0 WALLS: + the ground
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

    // ---- v3.109.0 WALLS: an eye that looks up from behind a wall stays over the ground, comes down calmly, and is held by nothing else than before
    {
        CamState s;
        CamCfg c = Cfg(STW_WIDE);
        float lowest = 1e9f, was = 0, most = 0;
        int past = 0;
        memset(&s, 0, sizeof s), s.wReset = 1;
        g_boxN = 0, AddBox(-5000, -2000, -3000, 5000, 5, -90), AddBox(-5000, 0.5f, -5000, 5000, 900, 5000);  // a wall close behind her, a floor on both sides of it
        for (i = 0; i <= 600; ++i) {
            const float p = -0.2f - 1.0f * (i < 300 ? i : 600 - i) / 300.0f, F[3] = { 0, sinf(p), cosf(p) };
            float e[3];
            CamEye(&s, &c, kR, F, kPos, 0.0f, 1, 1, 0.5f, Ray, NULL, e, &fl);
            if (!(fl & CAMF_FP)) past += StwBlocked(s.curB, s.stwWall), lowest = -e[1] < lowest ? -e[1] : lowest;
            if (i && fabsf(s.curB - was) > most) most = fabsf(s.curB - was);
            was = s.curB;
        }
        T(past > 300 && lowest > STW_GROUND - 1.0f && lowest < 60.0f, "looking up past a wall: the eye comes down to %.1f over her feet, not under them (%d of 601 past the wall)", lowest, past);
        T(most < 25.0f, "and without a jump (at most %.1f in one picture)", most);
        T(StwGround(400, 100, 0.0f, 280) == 400 && StwGround(400, 100, -0.5f, 280) == 400 && StwGround(400, 100, 1.0f, 280) == 250 && StwGround(400, 300, 1.0f, 280) == 300 && StwGround(200, 100, 1.0f, 280) == 200, "level or up: free; down: 30 over the feet; never less than the wall itself gives");
    }

    // ---- sight tests start on her side of the wall
    {
        const float chest[3] = { 0, -190, 0 }, eye[3] = { 0, -300, -300 }, in[3] = { 0, -300, -60 }, wall[4] = { 0, 0, 1, 100 }, back[4] = { 0, 0, -1, -100 };
        float o[3], o2[3];
        T(StwOpening(wall, chest, eye, o) && o[2] > -100.0f && o[2] < -80.0f, "z %.1f", o[2]);
        T(StwOpening(back, chest, eye, o2) && !memcmp(o, o2, sizeof o), "whichever way the plane looks");
        T(!StwOpening(wall, chest, in, o), "an eye in the room looks for itself");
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
    // ---- the pattern: each threshold once; all of a pixel's share opens every pixel, none of it none, half of it half
    {
        int x, y, k, seen[256] = { 0 }, dup = 0, full = 0, none = 0, half = 0;
        for (y = 0; y < 8; ++y) for (x = 0; x < 8; ++x) k = StwThreshold(x, y), dup += seen[k]++ != 0, full += 255 + k >= 255, none += 0 + k >= 255, half += 127 + k >= 255;
        T(!dup && full == 64 && !none && half >= 30 && half <= 34 && seen[129], "%d twice; open: %d, %d, %d of 64", dup, full, none, half);
    }
    printf("walls_sim_test: %d checks, %d failed: %s\n", n, bad, bad ? "FAILED" : "PASSED");
    return bad != 0;
}
