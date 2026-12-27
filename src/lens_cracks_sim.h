// ================================================================ v3.93 CRACKS: Lens Effect "Cracks": the simulation
// staging/v393in/PLAN_393.md. Dark blood-red veins with a bruise round them, and pale hair cracks from two opposite corners.
// Nothing at full health; they grow in from the edges as health drops, draw back slowly when healed, crawl all the time, and
// a bulge runs outwards through them with each heartbeat (lub-dub; faster when hurt or running).
// Pure C (no D3D, no game memory): included by lens_cracks.inc and by the native test test/lens_cracks_test.c.
// Coordinates are 720-line pixels (y down; the width is 720 x the aspect). The state advances only in fixed 1/120 s steps
// (CkAdvance; the crawl every 4th step = 30 Hz) and the growth is a hash of a seed: the same time gives the same picture at
// any frame rate. No allocation: every array is static, the network is grown once per reset (CkGrow, about a millisecond).
//
// The parts:  CkGrow    the network at rest: branches (breadth first, so the finest twigs are what the budget cuts),
//                       each thinned to the fewest points that keep its shape
//             CkAdvance time -> steps (how far it has grown, the heart, the crawl)
//             CkPose    the frame's widths / strengths per point
//             CkWalk    the quads of one pass, through a callback (lens_cracks.inc draws them, the test counts them)
//             CkTexel   the one atlas: cross sections, each in four sizes (a mip chain by hand: thin twigs do not sparkle)
#ifndef LENS_CRACKS_SIM_H
#define LENS_CRACKS_SIM_H
#include <math.h>
#include <string.h>

#define CK_HZ        120      // simulation steps a second
#define CK_MAX_STEPS 60       // steps a frame at most (0.5 s; the rest of a stall is lost)
#define CK_VSEG      700      // vein pieces at most (2 quads each: darken, light; Thermal: darken, hot)
#define CK_CSEG      240      // crack pieces at most (4 quads each: two bands, darken, light)
#define CK_BR        400      // branches at most
#define CK_PTS       (CK_VSEG + CK_CSEG + CK_BR)
#define CK_QUEUE     1024     // branches waiting to grow
#define CK_UP        0.42f    // growth a second at most (0 .. 1 in about 2.5 s after a hard hit)
#define CK_DOWN      0.13f    // drawing back a second at most (about 8 s from full)
#define CK_CRAWL     5.5f     // px a point wanders to each side
#define CK_CREEP     0.035f   // the tips creep out and in by this share of the growth (about 25 px)
#define CK_BEAT_LAG  0.80f    // beats the pulse needs from the root to the farthest tip
#define CK_CORE      0.24f    // the vein's core: this share of its ribbon's half width (the rest is the bruise)
#define CK_BAND      34.0f    // px beside a crack where the picture slips
#define CK_ATLAS_W   1024
#define CK_ATLAS_H   128      // repeats along the branches (WRAP)

typedef unsigned int CkU32;
typedef struct { float x, y, w, t, l; } CkPt;  // rest place, half width at full growth, time of arrival 0 .. 1, length along the branch (px)
typedef struct { short first, n; signed char lv, crack, side; float ph; } CkBranch;
typedef struct {
    // the network at rest
    CkPt pt[CK_PTS];
    CkBranch br[CK_BR];
    int npt, nbr, nv, nc;          // points, branches, vein pieces, crack pieces
    float aw;                      // the width it was grown for (0 = not grown)
    CkU32 seed;
    // time
    double acc;                    // seconds not yet stepped
    int step;
    float g;                       // grown 0 .. 1
    float beat;                    // the heart's phase 0 .. 1 (one lub-dub each)
    int crawled;                   // the step of the last crawl (-1 = none yet)
    float dx[CK_PTS], dy[CK_PTS];  // the crawl, px
} CkState;
typedef struct { float x, y, nx, ny, w, s, b; } CkPose1;  // place, side, half width of the core, strength 0 .. 1, pulse 0 .. 1

static CkU32 CkHash(CkU32 a)
{
    a ^= a >> 16, a *= 0x7FEB352Du, a ^= a >> 15, a *= 0x846CA68Bu, a ^= a >> 16;
    return a;
}
static float CkRnd(CkU32 a) { return (float)(CkHash(a) >> 8) * (1.0f / 16777216.0f); }  // 0 .. < 1
static float CkSat(float v) { return v > 0.0f ? (v < 1.0f ? v : 1.0f) : 0.0f; }         // (a NaN gives 0)
static float CkNoise(float x, float y, CkU32 seed)  // smooth value noise 0 .. 1
{
    const float flx = floorf(x), fly = floorf(y);
    const CkU32 ix = (CkU32)(int)flx, iy = (CkU32)(int)fly, s = seed * 83492791u;
    float fx = x - flx, fy = y - fly, a, b;
    fx = fx * fx * (3.0f - 2.0f * fx), fy = fy * fy * (3.0f - 2.0f * fy);
    a = CkRnd(ix * 73856093u ^ iy * 19349663u ^ s), b = CkRnd((ix + 1u) * 73856093u ^ iy * 19349663u ^ s);
    a += (b - a) * fx;
    b = CkRnd(ix * 73856093u ^ (iy + 1u) * 19349663u ^ s);
    b += (CkRnd((ix + 1u) * 73856093u ^ (iy + 1u) * 19349663u ^ s) - b) * fx;
    return a + (b - a) * fy;
}

// ---------------------------------------------------------------- the growth
typedef struct { float x, y, a, len, w, t; short par; signed char lv, crack; } CkSeed;
typedef struct {  // scratch of one growth
    CkSeed q[CK_QUEUE];
    short own[80][300], par[80][300];  // who grew through a 10 px cell (1 + branch), and that one's parent
    CkPt raw[160];
    CkU32 rng;
} CkGrower;
static CkGrower g_ckGrow;
static float CkR(CkGrower *g) { return CkRnd(g->rng++ * 0x9E3779B9u); }
static float CkU(CkGrower *g, float a, float b) { return a + (b - a) * CkR(g); }
static float CkN(CkGrower *g, float sd) { return (CkR(g) + CkR(g) + CkR(g) + CkR(g) - 2.0f) * 1.732f * sd; }  // about normal
// how far a place is from the middle, in px of the 16:9 screen's height scale: below the limit nothing grows (the character)
static float CkMiddle(float x, float y, float aw)
{
    const float k = aw / 1280.0f, kx = 1.05f * (k < 1.0f ? k : 1.0f + 0.7f * (k - 1.0f));
    const float dx = (x - 0.5f * aw) / kx, dy = (y - 350.0f) / 0.80f;
    if (fabsf(x - 0.5f * aw) < 200.0f && y > 75.0f && y < 675.0f) return 0.0f;  // the character's own place
    return sqrtf(dx * dx + dy * dy);
}
static int CkFree(const CkGrower *g, float x, float y, int me, int par)  // no foreign branch within a cell (own, siblings: free)
{
    const int cx = (int)(x * 0.1f) + 4, cy = (int)(y * 0.1f) + 4;
    int i, j;
    for (i = -1; i <= 1; ++i)
        for (j = -1; j <= 1; ++j) {
            const int X = cx + i, Y = cy + j;
            if (X < 0 || Y < 0 || X >= 300 || Y >= 80 || !g->own[Y][X]) continue;
            if (g->own[Y][X] != me && g->par[Y][X] != par) return 0;
        }
    return 1;
}
// the fewest points of raw[0 .. n-1] that keep the shape: from each kept point the longest chord with every skipped point
// within tol px of it
static int CkThin(const CkPt *raw, int n, float tol, float maxLen, CkPt *out, int room)
{
    int i = 0, m = 0;
    if (room < 2 || n < 2) return 0;
    out[m++] = raw[0];
    while (i < n - 1) {
        int j = i + 1, k;
        while (j + 1 < n) {
            const float dx = raw[j + 1].x - raw[i].x, dy = raw[j + 1].y - raw[i].y, L = sqrtf(dx * dx + dy * dy);
            if (L > maxLen || L < 0.01f) break;
            for (k = i + 1; k <= j; ++k)
                if (fabsf((raw[k].x - raw[i].x) * dy - (raw[k].y - raw[i].y) * dx) > tol * L) break;
            if (k <= j) break;
            ++j;
        }
        if (m >= room) return m;  // (the budget: the branch ends here)
        out[m++] = raw[j];
        i = j;
    }
    return m;
}
static void CkPut(CkGrower *g, int *n, float x, float y, float a, float len, float w, float t, int lv, int crack, int par)
{
    CkSeed *s;
    if (*n >= CK_QUEUE) return;
    s = &g->q[(*n)++];
    s->x = x, s->y = y, s->a = a, s->len = len, s->w = w, s->t = t, s->lv = (signed char)lv, s->crack = (signed char)crack, s->par = (short)par;
}
static void CkGrow(CkState *s, CkU32 seed, float aw)
{
    // the trunks of the drafts (1280 wide): place, heading, length, half width, time of arrival
    static const float kVein[9][6] = { { -14, 560, -0.30f, 520, 7.6f, 0.00f }, { -14, 705, -0.62f, 430, 6.2f, 0.06f }, { 150, 734, -1.25f, 330, 5.0f, 0.16f },
                                       { -14, 330, 0.05f, 300, 4.4f, 0.20f }, { 1294, 120, 2.75f, 500, 7.4f, 0.03f }, { 1180, -14, 1.95f, 380, 5.8f, 0.10f },
                                       { 1294, 330, 3.05f, 300, 4.6f, 0.22f }, { 1294, 640, -2.70f, 300, 4.4f, 0.30f }, { 900, -14, 1.50f, 170, 3.4f, 0.34f } };
    static const float kCrack[6][5] = { { -14, 690, -0.42f, 560, 0.00f }, { -14, 690, -0.95f, 460, 0.02f }, { -14, 690, -0.10f, 420, 0.05f },
                                        { 1294, 40, 2.55f, 560, 0.02f }, { 1294, 40, 2.95f, 420, 0.06f }, { 1294, 40, 2.10f, 400, 0.08f } };
    CkGrower *g = &g_ckGrow;
    const float k = aw / 1280.0f;
    const int flip = (int)(CkHash(seed) & 1u);
    int pass, i;
    s->npt = s->nbr = s->nv = s->nc = 0;
    s->aw = aw, s->seed = seed, s->crawled = -1;
    g->rng = CkHash(seed * 0x9E3779B9u + 0x51u);
    for (pass = 0; pass < 2; ++pass) {  // 0 the veins, 1 the cracks (they may cross the veins)
        int head = 0, n = 0;
        memset(g->own, 0, sizeof g->own);
        for (i = 0; i < (pass ? 6 : 9); ++i) {
            const float *p = pass ? kCrack[i] : kVein[i];
            float x = p[0], y = p[1], a = p[2];
            if (x > 640.0f && p[1] > 0.0f) x = aw + 14.0f;
            else if (x > 0.0f) x *= k;
            if (!pass) {  // (the cracks of a corner share one point)
                if (p[1] > 0.0f && p[1] < 720.0f) y += CkN(g, 16.0f);
                else x += CkN(g, 18.0f);
            }
            a += CkN(g, 0.08f);
            if (flip) x = aw - x, a = 3.14159265f - a;
            CkPut(g, &n, x, y, a, p[3], pass ? 1.0f : p[4], pass ? p[4] : p[5], pass, pass, -1);
        }
        for (; head < n && s->nbr < CK_BR; ++head) {
            const CkSeed b = g->q[head];
            const int me = s->nbr + 1, room = pass ? CK_CSEG - s->nc : CK_VSEG - s->nv;
            const float st = pass ? 15.0f : b.lv < 3 ? 11.0f : 8.0f;
            float a = b.a, turn = CkN(g, 0.02f), next = CkU(g, 20.0f, 60.0f), got = 0.0f, t = b.t, sinus = CkU(g, 0.0f, 6.28f);
            int m = 0;
            CkBranch *o = &s->br[s->nbr];
            if (room < 2) break;
            g->raw[m].x = b.x, g->raw[m].y = b.y, g->raw[m].w = b.w, g->raw[m].t = t, g->raw[m].l = 0.0f, ++m;
            while (got < b.len && m < 160) {
                float x, y, w;
                int cx, cy;
                if (!pass) {
                    turn = 0.72f * turn + CkN(g, 0.10f) - 0.05f * (a - b.a);
                    a += turn + 0.20f * (CkNoise(g->raw[m - 1].x / 90.0f, g->raw[m - 1].y / 90.0f, seed) - 0.5f);
                } else if (CkR(g) < 0.30f) a += CkN(g, 0.34f);
                x = g->raw[m - 1].x + st * cosf(a), y = g->raw[m - 1].y + st * sinf(a);
                if (CkMiddle(x, y, aw) < 268.0f + 34.0f * (float)b.lv || x < -30.0f || y < -30.0f || x > aw + 30.0f || y > 750.0f) break;
                if (got > 30.0f && !CkFree(g, x, y, me, b.par + 1)) break;
                got += st, t += st * (1.0f + 0.25f * (float)b.lv) / 760.0f;
                w = b.w * powf(CkSat(1.0f - (got - st) / b.len), 0.75f) * (1.0f + 0.22f * sinf(got / 23.0f + sinus));
                g->raw[m].x = x, g->raw[m].y = y, g->raw[m].w = w, g->raw[m].t = t, g->raw[m].l = got, ++m;
                cx = (int)(x * 0.1f) + 4, cy = (int)(y * 0.1f) + 4;
                if (cx >= 0 && cy >= 0 && cx < 300 && cy < 80 && !g->own[cy][cx]) g->own[cy][cx] = (short)me, g->par[cy][cx] = (short)(b.par + 1);
                next -= st;
                if (next < 0.0f && b.lv < (pass ? 4 : 5)) {
                    const float sg = CkR(g) < 0.5f ? -1.0f : 1.0f, an = pass ? CkU(g, 0.4f, 1.0f) : CkU(g, 0.45f, 1.15f), ca = a + sg * an;
                    const float off = pass ? 0.0f : 0.6f * w;  // a twig starts at its parent's side: no bright knot where the two lights add up
                    next = CkU(g, 14.0f, 50.0f) * (pass ? 1.6f : 1.0f);
                    CkPut(g, &n, x + off * cosf(ca), y + off * sinf(ca), ca, (b.len - got) * CkU(g, 0.35f, 0.9f) + 22.0f, w * CkU(g, 0.40f, 0.68f), t, b.lv + 1,
                          pass, s->nbr);
                    a -= sg * an * 0.22f;
                }
            }
            if (m < 3 && b.lv > 0) continue;  // (its children, if any, hang on this branch's place: none can exist with so few points)
            m = CkThin(g->raw, m, pass ? 0.8f : b.lv < 2 ? 0.9f : 1.3f, pass ? 60.0f : b.lv < 2 ? 34.0f : 44.0f, &s->pt[s->npt], room + 1 < CK_PTS - s->npt ? room + 1 : CK_PTS - s->npt);
            if (m < 2) continue;
            o->first = (short)s->npt, o->n = (short)m, o->lv = b.lv, o->crack = (signed char)pass, o->ph = CkR(g);
            {   // the wet light lies on the side that looks up and left
                const CkPt *p0 = &s->pt[s->npt], *p1 = &s->pt[s->npt + m - 1];
                o->side = (signed char)((p1->x - p0->x) * 0.8f - (p1->y - p0->y) * 0.6f > 0.0f ? 1 : -1);
            }
            if (pass) s->nc += m - 1;
            else s->nv += m - 1;
            s->npt += m, ++s->nbr;
        }
    }
}

// ---------------------------------------------------------------- time
static void CkReset(CkState *s, CkU32 seed)  // starts empty; the network is grown at the next CkAdvance
{
    memset(s, 0, sizeof *s);
    s->seed = seed, s->crawled = -1;
}
static float CkTarget(float hurt) { return hurt > 0.04f ? powf(CkSat((hurt - 0.04f) / 0.96f), 0.8f) : 0.0f; }  // (a NaN: 0)
static float CkLub(float p)  // a heartbeat over its phase 0 .. 1: lub-dub, 0 .. 1, 0 at both ends
{
    const float a = (p - 0.26f) / 0.10f, b = (p - 0.56f) / 0.12f;
    return expf(-a * a) + 0.6f * expf(-b * b);
}
static void CkCrawl(CkState *s)  // every 4th step: each point wanders on its own slow path (the same place = the same path: twigs stay on)
{
    const float t = (float)(s->step % (CK_HZ * 3600)) / (float)CK_HZ * 0.42f;
    int b, i;
    for (b = 0; b < s->nbr; ++b) {
        const CkBranch *o = &s->br[b];
        if (o->crack) continue;  // glass does not crawl
        for (i = o->first; i < o->first + o->n; ++i) {
            const CkPt *p = &s->pt[i];
            const float am = 2.0f * CK_CRAWL;
            if (p->t > s->g * 1.06f + 0.30f) break;  // (not there yet)
            s->dx[i] = am * (CkNoise(p->x / 75.0f + t, p->y / 75.0f, 71u) - 0.5f);
            s->dy[i] = am * (CkNoise(p->x / 75.0f, p->y / 75.0f + t, 72u) - 0.5f);
        }
    }
    s->crawled = s->step;
}
static int CkAdvance(CkState *s, float dt, float hurt, float run, float aw)  // -> steps done
{
    const float to = CkTarget(hurt), h = 1.0f / (float)CK_HZ;
    int n = 0;
    if (!(aw > 400.0f)) aw = 400.0f;
    if (aw > 2900.0f) aw = 2900.0f;
    if (to > 0.0f && fabsf(aw - s->aw) > 1.0f) CkGrow(s, s->seed, aw);  // first needed, or another screen shape
    if (dt > 0.0f && dt < 10.0f) s->acc += dt;
    if (s->acc > (double)CK_MAX_STEPS / CK_HZ) s->acc = (double)CK_MAX_STEPS / CK_HZ;
    while (s->acc * CK_HZ > 1.0 - 1e-3) {
        s->acc -= 1.0 / CK_HZ;
        ++s->step, ++n;
        {   // toward the health's mark: quick for a big gap, slow near it
            const float d = to - s->g;
            if (d > 0.0f) s->g += d < 0.0004f ? d : h * (d * 2.2f + 0.05f < CK_UP ? d * 2.2f + 0.05f : CK_UP);
            else if (d < 0.0f) s->g -= -d < 0.0004f ? -d : h * (-d * 1.5f + 0.03f < CK_DOWN ? -d * 1.5f + 0.03f : CK_DOWN);
            if ((d > 0.0f && s->g > to) || (d < 0.0f && s->g < to)) s->g = to;
        }
        s->beat += h * (58.0f + 52.0f * CkSat(hurt) + 24.0f * CkSat(run)) / 60.0f;
        if (s->beat >= 1.0f) s->beat -= 1.0f;
        if (s->g > 0.0f && (s->step & 3) == 0) CkCrawl(s);
    }
    if (s->g > 0.0f && s->crawled < 0) CkCrawl(s);
    return n;
}

// ---------------------------------------------------------------- the frame
// the points as they stand now: out[i] for s->pt[i], s = 0 where it has not grown. strength = LensDrive.strength
static void CkPose(const CkState *s, float strength, CkPose1 *out)
{
    static const float kLv[7] = { 1.0f, 1.0f, 0.92f, 0.80f, 0.68f, 0.58f, 0.50f };
    const float g = s->g, t = (float)(s->step % (CK_HZ * 3600)) / (float)CK_HZ;
    const float force = 0.35f + 0.65f * g, fat = 0.82f + 0.18f * strength;
    int b, i;
    for (b = 0; b < s->nbr; ++b) {
        const CkBranch *o = &s->br[b];
        const float creep = o->crack ? 0.0f : CK_CREEP * CkSat(4.0f * g) * sinf(0.55f * t + 6.2831853f * o->ph) - CK_CREEP * CkSat(4.0f * g) * 0.4f;
        const float lv = kLv[o->lv < 0 ? 0 : o->lv > 6 ? 6 : o->lv];
        const int e = o->first + o->n;
        for (i = o->first; i < e; ++i) {
            const CkPt *p = &s->pt[i];
            CkPose1 *q = &out[i];
            const float in = CkSat((g * 1.08f + creep * CkSat(p->t * 5.0f) - p->t) / 0.075f);
            float ph;
            if (!(in > 0.0f) || g <= 0.0f) {
                q->s = 0.0f, q->x = p->x + s->dx[i], q->y = p->y + s->dy[i], q->w = q->b = 0.0f;
                continue;
            }
            ph = s->beat - CK_BEAT_LAG * p->t;
            ph -= floorf(ph);
            q->b = CkLub(ph) * force;
            q->x = p->x + s->dx[i], q->y = p->y + s->dy[i];
            q->s = i < e - 1 ? in * lv : 0.0f;  // every branch runs out in a point, also one that was stopped by another
            q->w = o->crack ? p->w : p->w * (0.40f + 0.60f * CkSat((g * 1.15f - p->t) / 0.4f)) * fat * (1.0f + 0.38f * q->b);
            if (i == e - 1) q->w *= 0.4f;
        }
        for (i = o->first; i < e; ++i) {  // the side: across the neighbours' chord
            const CkPose1 *p0 = &out[i > o->first ? i - 1 : i], *p1 = &out[i < e - 1 ? i + 1 : i];
            const float dx = p1->x - p0->x, dy = p1->y - p0->y, L = sqrtf(dx * dx + dy * dy) + 1e-4f;
            out[i].nx = -dy / L, out[i].ny = dx / L;
        }
    }
}

// ---------------------------------------------------------------- the atlas: five cross sections, each in four sizes
enum { CKX_VMOD, CKX_VADD, CKX_HOT, CKX_CMOD, CKX_CADD, CKX_N };
#define CK_ADD_GAIN 0.40f  // the additive cells hold the light / this (more levels in 8 bits)
static const short kCkCell[CKX_N][4][2] = {  // first texel, width (the gaps between are neutral)
    { { 0, 128 }, { 132, 64 }, { 200, 32 }, { 236, 16 } }, { { 256, 128 }, { 388, 64 }, { 456, 32 }, { 492, 16 } },
    { { 512, 128 }, { 644, 64 }, { 712, 32 }, { 748, 16 } }, { { 768, 64 }, { 836, 32 }, { 872, 16 }, { 872, 16 } },
    { { 896, 64 }, { 964, 32 }, { 1000, 16 }, { 1000, 16 } } };
static int CkLod(int kind, float px)  // the smallest cell that still has a texel for each pixel across
{
    int i = 3;
    while (i > 0 && (float)kCkCell[kind][i][1] < px) --i;
    return i;
}
static float CkBump(float x, float c, float r) { x = (x - c) / r; return expf(-x * x); }
// one cross section at u = -1 .. 1; wob = the row's own change of width, wet = how wet this row shines. mod cells: the factor
// on the picture / 2 (0.5 = unchanged); add cells: light / CK_ADD_GAIN
static void CkSection(int kind, float u, float wob, float wet, float o[3])
{
    const float q = fabsf(u);
    int i;
    if (kind == CKX_VMOD) {
        static const float kCore[3] = { 0.20f, 0.080f, 0.090f }, kBruise[3] = { 0.54f, 0.38f, 0.40f };
        const float c = q / (CK_CORE * wob), body = expf(-(c * c) * (c * c)), z = CkSat(1.0f - q), br = z * z * (3.0f - 2.0f * z);
        const float soft = br * sqrtf(br) * CkSat(1.35f - 0.35f * wob);
        for (i = 0; i < 3; ++i) {
            const float f = 1.0f - (1.0f - kBruise[i]) * soft;
            o[i] = 0.5f * (f + (kCore[i] - f) * body);
        }
    } else if (kind == CKX_VADD) {
        // the flesh glows dark red by itself, so it stands in a black room; one cold wet line and a faint far rim, so it
        // stands before a red wall
        const float c = q / (CK_CORE * wob), body = expf(-(c * c) * (c * c)) * (0.72f + 0.28f * CkSat(1.0f - c * c));
        const float line = CkBump(u, -0.40f * CK_CORE * wob, 0.060f) * wet, rim = CkBump(u, 0.92f * CK_CORE * wob, 0.055f);
        o[0] = 0.058f * body + 0.190f * line + 0.050f * rim;
        o[1] = 0.004f * body + 0.165f * line + 0.040f * rim;
        o[2] = 0.006f * body + 0.176f * line + 0.052f * rim;
        for (i = 0; i < 3; ++i) o[i] = q < 0.97f ? o[i] / CK_ADD_GAIN : 0.0f;
    } else if (kind == CKX_HOT) {
        const float c = q / (CK_CORE * 0.84f * wob), body = expf(-(c * c) * (c * c)), z = CkSat(1.0f - q), halo = z * z * sqrtf(z);
        o[0] = 0.90f * body + 0.46f * halo, o[1] = 0.33f * body + 0.05f * halo, o[2] = 0.05f * body + 0.02f * halo;
    } else if (kind == CKX_CMOD) {
        const float c = CkBump(u, 0.0f, 0.17f), e = CkBump(u, 0.42f, 0.16f);
        for (i = 0; i < 3; ++i) o[i] = 0.5f - 0.40f * c + 0.24f * e;
    } else {
        const float e = CkBump(u, 0.40f, 0.17f) * (0.70f + 0.30f * wet) + 0.10f * CkBump(u, 0.0f, 0.55f) * CkSat(1.0f - q);
        o[0] = 0.190f * e / CK_ADD_GAIN, o[1] = 0.200f * e / CK_ADD_GAIN, o[2] = 0.210f * e / CK_ADD_GAIN;
    }
}
static CkU32 CkByte(float v) { return (CkU32)(CkSat(v) * 255.0f + 0.5f); }
// builds the whole atlas (A8R8G8B8, CK_ATLAS_W x CK_ATLAS_H). Rows repeat (WRAP): their changes are sines of whole periods
static void CkAtlas(CkU32 *px)
{
    int x, y, k, i, j, c;
    for (y = 0; y < CK_ATLAS_H; ++y) {
        const float a = 6.2831853f * (float)y / (float)CK_ATLAS_H;
        const float wob = 1.0f + 0.07f * sinf(3.0f * a + 1.0f) + 0.06f * sinf(7.0f * a + 2.1f);
        float wet = 0.62f + 0.30f * sinf(2.0f * a) + 0.28f * sinf(5.0f * a + 0.7f) + 0.16f * sinf(11.0f * a + 4.0f);
        CkU32 *row = px + y * CK_ATLAS_W;
        wet = wet < 0.12f ? 0.12f : wet > 1.0f ? 1.0f : wet;
        for (x = 0; x < CK_ATLAS_W; ++x) row[x] = x < 256 || (x >= 768 && x < 896) ? 0x808080u : 0u;
        for (k = 0; k < CKX_N; ++k) {
            float cell[128][3];
            int n = kCkCell[k][0][1];
            for (i = 0; i < n; ++i) CkSection(k, 2.0f * ((float)i + 0.5f) / (float)n - 1.0f, wob, wet, cell[i]);
            for (j = 0; j < 4; ++j) {  // each smaller cell = the mean of the texel pairs before it
                const int x0 = kCkCell[k][j][0], w = kCkCell[k][j][1];
                if (w != n) {
                    for (i = 0; i < w; ++i)
                        for (c = 0; c < 3; ++c) cell[i][c] = 0.5f * (cell[2 * i][c] + cell[2 * i + 1][c]);
                    n = w;
                }
                for (i = 0; i < w; ++i) {
                    CkU32 v = CkByte(cell[i][0]) << 16 | CkByte(cell[i][1]) << 8 | CkByte(cell[i][2]);
                    if ((k == CKX_VMOD || k == CKX_CMOD) && (i == 0 || i == w - 1)) v = 0x808080u;  // the ribbon's edge: exactly nothing
                    row[x0 + i] = v;
                }
            }
        }
        for (i = 0; i < 128; ++i) {  // the alpha of the first cell: the slip's fade away from the crack (u = 0) to 0 (u = 1)
            const float z = CkSat(1.0f - (float)i / 126.0f);
            row[i] |= CkByte(z * z * (3.0f - 2.0f * z)) << 24;
        }
    }
}

// ---------------------------------------------------------------- the quads
typedef struct {
    float x[4], y[4];    // corners in screen px (0 1 / 2 3)
    float sx[4], sy[4];  // CKP_SLIP: where the frame copy is read, screen px
    float u[4], v[4];    // atlas, 0 .. 1 (v beyond 1 repeats)
    float c[4];          // strength per corner
    float rgb[3];        // additive: x this
} CkQuad;
enum { CKP_SLIP, CKP_DARK, CKP_LIGHT, CKP_GLASS, CKP_HOT };
typedef void (*CkEmit)(void *ctx, const CkQuad *q);
// one pass; unit = px per 720-line px. Thermal: CKP_GLASS (the cracks' light only) for CKP_LIGHT, and
// CKP_HOT after the filter
static int CkWalk(const CkState *s, const CkPose1 *pose, int pass, float unit, float w, float h, float strength, CkEmit emit, void *ctx)
{
    const float dark = CkSat(0.92f * powf(strength > 0.05f ? strength : 0.05f, 0.85f)), light = CkSat(0.72f * powf(strength > 0.05f ? strength : 0.05f, 0.8f));
    const float sway = 1.0f + 0.35f * sinf(0.9f * (float)(s->step % (CK_HZ * 3600)) / (float)CK_HZ);
    int b, i, k, quads = 0;
    if (s->g <= 0.0f) return 0;
    for (b = 0; b < s->nbr; ++b) {
        const CkBranch *o = &s->br[b];
        const int e = o->first + o->n - 1;
        if (pass == CKP_SLIP && (!o->crack || o->lv > 3)) continue;
        if ((pass == CKP_HOT && o->crack) || (pass == CKP_GLASS && !o->crack)) continue;
        for (i = o->first; i < e; ++i) {
            const CkPose1 *p0 = &pose[i], *p1 = &pose[i + 1];
            const CkPt *r0 = &s->pt[i], *r1 = &s->pt[i + 1];
            const float wpp = 1.0f / (float)CK_ATLAS_H;
            float v0 = r0->l * wpp + o->ph, v1;
            CkQuad q;
            if (p0->s <= 0.0f) break;  // (the times rise along a branch: the rest is not there either)
            v0 -= floorf(v0), v1 = v0 + (r1->l - r0->l) * wpp;
            q.rgb[0] = q.rgb[1] = q.rgb[2] = 1.0f;
            if (pass == CKP_SLIP) {
                int sd;
                const float ua = 0.5f / (float)CK_ATLAS_W, ub = 126.5f / (float)CK_ATLAS_W, bw = CK_BAND * unit;
                for (sd = -1; sd <= 1; sd += 2) {
                    for (k = 0; k < 4; ++k) {
                        const CkPose1 *p = k < 2 ? p0 : p1;
                        const float out = (k & 1) ? bw * (float)sd : 0.0f, sh = (k & 1) ? 0.0f : (float)sd * p->s * sway * unit;
                        q.x[k] = p->x * unit + p->nx * out, q.y[k] = p->y * unit + p->ny * out;
                        q.sx[k] = q.x[k] + (p->nx * 2.4f + p->ny * 4.8f) * sh, q.sy[k] = q.y[k] + (p->ny * 2.4f - p->nx * 4.8f) * sh;
                        q.u[k] = (k & 1) ? ub : ua, q.v[k] = 0.5f;
                        q.c[k] = CkSat(1.4f * strength) * CkSat(2.0f * p->s);
                    }
                    emit(ctx, &q), ++quads;
                }
                continue;
            }
            {
                const int kind = o->crack ? (pass == CKP_DARK ? CKX_CMOD : CKX_CADD) : pass == CKP_DARK ? CKX_VMOD : pass == CKP_HOT ? CKX_HOT : CKX_VADD;
                const float h0 = (o->crack ? 2.7f + 1.9f * p0->w : (pass == CKP_HOT ? 3.9f : 3.55f) * p0->w + 3.4f) * unit;
                const float h1 = (o->crack ? 2.7f + 1.9f * p1->w : (pass == CKP_HOT ? 3.9f : 3.55f) * p1->w + 3.4f) * unit;
                const int lod = CkLod(kind, 1.7f * (h0 > h1 ? h0 : h1));
                const float x0 = (float)kCkCell[kind][lod][0], cw = (float)kCkCell[kind][lod][1];
                float ua = (x0 + 0.5f) / (float)CK_ATLAS_W, ub = (x0 + cw - 0.5f) / (float)CK_ATLAS_W;
                float xl, xh, yl, yh;
                if (o->side < 0) { const float z = ua; ua = ub, ub = z; }
                for (k = 0; k < 4; ++k) {
                    const CkPose1 *p = k < 2 ? p0 : p1;
                    const float hw = (k < 2 ? h0 : h1) * ((k & 1) ? 1.0f : -1.0f);
                    q.x[k] = p->x * unit + p->nx * hw, q.y[k] = p->y * unit + p->ny * hw;
                    q.sx[k] = q.x[k], q.sy[k] = q.y[k];
                    q.u[k] = (k & 1) ? ub : ua, q.v[k] = k < 2 ? v0 : v1;
                    q.c[k] = pass == CKP_DARK  ? dark * p->s
                             : pass == CKP_HOT ? CkSat(p->s * (0.62f + 0.45f * p->b) * (0.7f + 0.3f * strength))
                                               : CkSat(light * p->s * (o->crack ? 1.0f : 0.80f + 0.55f * p->b));
                }
                xl = xh = q.x[0], yl = yh = q.y[0];
                for (k = 1; k < 4; ++k) {
                    if (q.x[k] < xl) xl = q.x[k];
                    if (q.x[k] > xh) xh = q.x[k];
                    if (q.y[k] < yl) yl = q.y[k];
                    if (q.y[k] > yh) yh = q.y[k];
                }
                if (xh < 0.0f || yh < 0.0f || xl > w || yl > h) continue;  // beside the screen
                if (pass == CKP_LIGHT || pass == CKP_GLASS) q.rgb[0] = q.rgb[1] = q.rgb[2] = CK_ADD_GAIN / 0.72f;
                emit(ctx, &q), ++quads;
            }
        }
    }
    return quads;
}
#endif
