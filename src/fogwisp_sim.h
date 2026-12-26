// fogwisp_sim.h - v3.84 WISP: the near wisps (fog you walk through by the camera). Pure: no game, no device, no globals.
// The depth slices (fog.inc FogDraw) are flat and begin behind the player; the wisps are WSP_MAX at most large soft sprites in
// the camera's view space between the camera and WSP_FAR_K x her view depth. Every decision is here (src/fogwisp.inc only
// draws what WspStep gives): spawn, life, drift (a wind + the camera's own motion: parallax), fades (life, near / far depth,
// the screen's edges, the player's figure on screen), the count per level and a cap on the screen coverage.
// Deterministic: the same seed and the same sequence of WspIn (frame times, camera motion) give the same sprites.
// Units: view space, x right, y down (SH4), w = the view depth (dof_sim.h DofDepthAt's w); screen positions in NDC
// (-1..1, y up as D3D's clip y: the draw maps sy = (1 - y) / 2 x height).
#ifndef FOGWISP_SIM_H
#define FOGWISP_SIM_H
#include <math.h>
#include <string.h>

enum { WSP_OFF, WSP_LOW, WSP_HIGH, WSP_N };              // the Wisps row (0 Off, 1 Low "a few wisps drift past you", 2 High)
static const char *const kWspName[WSP_N] = { "Off", "Low", "High" };
#define WSP_DEF WSP_LOW
#define WSP_MAX 40
// ---------------------------------------------------------------- the constants (one table: tuned after the live shots)
static const int kWspCount[WSP_N] = { 0, 20, 40 };          // sprites per level
static const float kWspPeakA[WSP_N] = { 0.0f, 0.10f, 0.26f };  // one wisp's top alpha (x the fog's strength below); High 0.13 -> 0.26: the user, 2026-12-25, "Twice as strong"
static const float kWspCover[WSP_N] = { 0.0f, 3.0f, 5.0f };    // the most screen area drawn (sum of each sprite's quad / screen):
                                                             // a sprite that would pass it is left out (the fill's cost)
static const float kWspCoverA[WSP_N] = { 0.0f, 0.30f, 0.50f }; // the most alpha x area: above it every alpha scales down (the look)
// the fog's own weight scales the wisps (Fog Off = none: kWspFogLv[0] = 0)
// v3.89 FA: by the weight (fog_sim.h FOGW_* + 1; 0 none), and a light fog kept from v3.87 (its ceiling below 1) has fainter ones
#define WSP_FOGLV_N 5
static const float kWspFogLv[WSP_FOGLV_N] = { 0.0f, 0.70f, 0.90f, 1.10f, 1.30f };
#define WSP_CEIL_K 0.6f
// the special filters on top of the fog's own k (fog_sim.h kFogSpecK, FOGX_* order: none, NV / Mono, Thermal, Spirit, IR):
// Thermal near black (the fog's cold colour) and very faint; Spirit Vision none (no Refined fog there)
static const float kWspSpecMul[5] = { 1.0f, 1.0f, 0.35f, 0.0f, 1.0f };
#define WSP_PW_DEF 500.0f       // her view depth when she is not found (view units; her figure is about 170 high)
#define WSP_PW_MIN 200.0f       // her depth is read within [WSP_PW_MIN, WSP_PW_MAX] (a close camera still gets a usable volume)
#define WSP_PW_MAX 3000.0f
#define WSP_FAR_K 3.0f          // the volume reaches 3 x her view depth
#define WSP_NEAR_K 0.30f        // no wisp nearer than 0.3 x her depth ...
#define WSP_WMIN_ABS 80.0f      // ... nor than this, nor than 2 x the near plane (WspIn.wNear)
#define WSP_NEARFADE 1.8f       // alpha rises from 0 at wMin to 1 at wMin x 1.8
#define WSP_FARFADE 0.75f       // and falls to 0 between 0.75 x wMax and wMax
#define WSP_RAD0 0.22f          // the sprite's half size: (0.22 .. 0.45) x her depth, view units (large, soft)
#define WSP_RAD1 0.45f
#define WSP_RAD_MIN 50.0f
#define WSP_RAD_MAX 500.0f
#define WSP_LIFE0 6.0f          // a wisp lives 6 .. 12 s; fades in over the first 25 %, out over the last 35 %
#define WSP_LIFE1 12.0f
#define WSP_TAN_K 1.35f         // spawn / wrap box: 1.35 x the screen's half tangent (beyond the edges) ...
#define WSP_EDGE0 1.0f          // ... and the alpha falls to 0 from 1.0 to 1.3 of it (no pop at a wrap)
#define WSP_EDGE1 1.3f
#define WSP_WIND_X 22.0f        // the wind in view units / s (x right, y down: -3 = rising slowly); each wisp +-40 %
#define WSP_WIND_Y -3.0f
#define WSP_WIND_W 6.0f
#define WSP_FACE0 0.06f         // the player's figure: alpha 0 when the sprite's soft core (0.5 x its half size) is within
#define WSP_FACE1 0.40f         // 0.06 of her figure (NDC), 1 beyond 0.40; only for wisps nearer than her depth x WSP_FACE_K
#define WSP_FACE_K 1.25f
#define WSP_CUT_MOVE 0.6f       // a camera cut: moved more than 0.6 x her depth, or turned more than 0.35 rad, in one frame
#define WSP_CUT_TURN 0.35f
#define WSP_CUT_FADE 0.6f       // after a cut every wisp fades back in over 0.6 s (they are re-spread, never streaked)
#define WSP_VIEW_K 1.0f         // view units of the camera's motion (0xF4E720) per view depth unit (UNPROVEN: 1 assumed)
#define WSP_CELLS 3
static const int kWspCell[WSP_CELLS] = { 0, 1, 5 };  // FXX_SMOKE's cells (4 x 2 of 256): the two billows (holes) and the soft disc

typedef struct { int cyc; float x, y, w, rad, life, ph, rot, spin, wv[3], a0; int cell; } WspSlot;
typedef struct { WspSlot s[WSP_MAX]; unsigned seed; double t; float cut; int init; } WspState;
typedef struct {
    float dt;                  // seconds since the last frame (clamped to 0.1)
    int level;                 // WSP_* (the Wisps row)
    int fogLv; float ceil;     // v3.89 FA: fog_sim.h FOGW_* + 1 (0: no fog) / FogWeightT.ceil
    int roomFog;               // 1: the room has fog by the depth probe (g_dofProbeState 1)
    int spec;                  // FOGX_* (fog_sim.h)
    int dbg;                   // FogDebug=1: no wisps
    int shed;                  // the GPU ladder sheds (BGG_HALF+): half the count
    float k;                   // the fog's eased strength 0..1 (g_fogK)
    float pw;                  // her view depth (0: not found)
    float tanX, tanY;          // the screen's half tangents (1 / |P00|, 1 / |P11|)
    float sgnX, sgnY;          // the projection's signs (P00, P11 > 0: +1): NDC = sgn x (x / w) / tan
    float wNear;               // the near plane's view depth (0: unknown)
    int moved;                 // M is this frame's camera motion (else none)
    float M[12];               // last frame's view -> this frame's view (row vectors: rows 0..2 the 3x3, row 3 the move)
    int figOk;                 // her figure on screen: feet / head in NDC
    float fig[2][2];
} WspIn;
typedef struct { float cx, cy, w, hx, hy, a, rot; int cell; } WspSpr;   // NDC centre, view depth, NDC half sizes, alpha, angle
typedef struct { int n, want, dropped, reset; float cover, coverA, scale; WspSpr q[WSP_MAX]; } WspOut;

static unsigned WspHash(unsigned a)
{
    a ^= a >> 16, a *= 0x7FEB352Du, a ^= a >> 15, a *= 0x846CA68Bu, a ^= a >> 16;
    return a;
}
static float WspRnd(unsigned seed, int slot, int cyc, int k)   // 0..1
{
    return (float)(WspHash(seed ^ WspHash((unsigned)slot * 0x9E3779B1u ^ WspHash((unsigned)cyc * 0x85EBCA77u + (unsigned)k))) & 0xFFFFFF) / 16777216.0f;
}
static float WspSat(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }
static float WspSmooth(float e0, float e1, float x)
{
    const float t = WspSat((x - e0) / (e1 - e0));
    return t * t * (3.0f - 2.0f * t);
}
static int WspFinite(float v) { return v == v && v < 1e30f && v > -1e30f; }
// the count drawn: by level; the GPU ladder halves it; nothing when the fog or the room has none, under Spirit Vision, in the debug view
static int WspCount(const WspIn *in)
{
    int n;
    if (!in || in->level <= WSP_OFF || in->level >= WSP_N || in->fogLv <= 0 || in->fogLv >= WSP_FOGLV_N || !in->roomFog || in->dbg) return 0;
    if (in->spec < 0 || in->spec >= 5 || !(kWspSpecMul[in->spec] > 0.0f) || !(in->k > 0.0f)) return 0;
    n = kWspCount[in->level];
    return in->shed ? n / 2 : n;
}
// the strength every wisp's alpha is multiplied by (the fog's weight, eased strength, the filter's k)
static float WspStrength(const WspIn *in, float specK)
{
    if (in->fogLv <= 0 || in->fogLv >= WSP_FOGLV_N || in->spec < 0 || in->spec >= 5) return 0.0f;
    return WspSat(in->k) * kWspFogLv[in->fogLv] * (1.0f - WSP_CEIL_K + WSP_CEIL_K * WspSat(in->ceil)) * specK * kWspSpecMul[in->spec];
}
// the life envelope: 0 at birth (f 0) and death (f 1)
static float WspLifeEnv(float f)
{
    if (!(f > 0.0f) || !(f < 1.0f)) return 0.0f;
    return WspSmooth(0.0f, 0.25f, f) * (1.0f - WspSmooth(0.65f, 1.0f, f));
}
// the volume for her depth: [*wMin, *wMax]
static void WspVolume(float pw, float wNear, float *wMin, float *wMax)
{
    float p = pw > 0.0f && WspFinite(pw) ? pw : WSP_PW_DEF, m;
    if (p < WSP_PW_MIN) p = WSP_PW_MIN;
    if (p > WSP_PW_MAX) p = WSP_PW_MAX;
    m = WSP_NEAR_K * p;
    if (m < WSP_WMIN_ABS) m = WSP_WMIN_ABS;
    if (wNear > 0.0f && WspFinite(wNear) && m < 2.0f * wNear) m = 2.0f * wNear;
    *wMin = m;
    *wMax = WSP_FAR_K * p > 2.0f * m ? WSP_FAR_K * p : 2.0f * m;
}
// the camera's motion between two view matrices (row vectors, world -> view, 4x4): M = inverse(Vprev) x Vnow as a 3x3 + a row.
// 0 = no usable matrix (singular, not finite)
static int WspRelMotion(const float Vp[16], const float Vn[16], float M[12])
{
    const float a = Vp[0], b = Vp[1], c = Vp[2], d = Vp[4], e = Vp[5], f = Vp[6], g = Vp[8], h = Vp[9], i = Vp[10];
    const float A = e * i - f * h, B = -(d * i - f * g), C = d * h - e * g;
    const float det = a * A + b * B + c * C;
    float I[9], t[3];
    int r, k;
    if (!WspFinite(det) || fabsf(det) < 1e-12f) return 0;
    I[0] = A / det, I[1] = -(b * i - c * h) / det, I[2] = (b * f - c * e) / det;
    I[3] = B / det, I[4] = (a * i - c * g) / det, I[5] = -(a * f - c * d) / det;
    I[6] = C / det, I[7] = -(a * h - b * g) / det, I[8] = (a * e - b * d) / det;
    for (k = 0; k < 3; ++k) t[k] = -(Vp[12] * I[k] + Vp[13] * I[3 + k] + Vp[14] * I[6 + k]);  // inverse's translation row
    for (r = 0; r < 3; ++r)                                // the 3x3: I x Rn
        for (k = 0; k < 3; ++k) M[r * 3 + k] = I[r * 3] * Vn[k] + I[r * 3 + 1] * Vn[4 + k] + I[r * 3 + 2] * Vn[8 + k];
    for (k = 0; k < 3; ++k) M[9 + k] = t[0] * Vn[k] + t[1] * Vn[4 + k] + t[2] * Vn[8 + k] + Vn[12 + k];
    for (k = 0; k < 12; ++k)
        if (!WspFinite(M[k])) return 0;
    return 1;
}
// a camera cut (a jump or a snap turn): re-spread, fade back in
static int WspIsCut(const float M[12], float pw)
{
    const float p = pw > 0.0f && WspFinite(pw) ? pw : WSP_PW_DEF;
    const float mv = sqrtf(M[9] * M[9] + M[10] * M[10] + M[11] * M[11]) * WSP_VIEW_K;
    const float tr = M[0] + M[4] + M[8], ca = (tr - 1.0f) * 0.5f;   // the rotation's angle (cos)
    return !(mv <= WSP_CUT_MOVE * p) || !(ca >= cosf(WSP_CUT_TURN));
}
static void WspSpawn(WspSlot *s, unsigned seed, int slot, int cyc, const WspIn *in, float wMin, float wMax, float pRef)
{
    const float u = WspRnd(seed, slot, cyc, 3);
    s->cyc = cyc;
    s->w = wMin + (wMax - wMin) * powf(u, 0.8f);
    s->x = (WspRnd(seed, slot, cyc, 1) * 2.0f - 1.0f) * WSP_TAN_K * in->tanX * s->w;
    s->y = (WspRnd(seed, slot, cyc, 2) * 2.0f - 1.0f) * WSP_TAN_K * in->tanY * s->w;
    s->rad = pRef * (WSP_RAD0 + (WSP_RAD1 - WSP_RAD0) * WspRnd(seed, slot, cyc, 4));
    if (s->rad < WSP_RAD_MIN) s->rad = WSP_RAD_MIN;
    if (s->rad > WSP_RAD_MAX) s->rad = WSP_RAD_MAX;
    s->rot = 6.2831853f * WspRnd(seed, slot, cyc, 5);
    s->spin = (WspRnd(seed, slot, cyc, 6) - 0.5f) * 0.2f;            // rad / s
    s->wv[0] = WSP_WIND_X * (0.6f + 0.8f * WspRnd(seed, slot, cyc, 7));
    s->wv[1] = WSP_WIND_Y * (0.6f + 0.8f * WspRnd(seed, slot, cyc, 8));
    s->wv[2] = WSP_WIND_W * (WspRnd(seed, slot, cyc, 9) * 2.0f - 1.0f);
    s->a0 = 0.7f + 0.3f * WspRnd(seed, slot, cyc, 10);
    s->cell = kWspCell[(int)(WspRnd(seed, slot, cyc, 11) * (float)WSP_CELLS) % WSP_CELLS];
}
// the distance (NDC) from point (x, y) to her figure's segment (feet .. head); no figure: the screen's centre
static float WspFigDist(const WspIn *in, float x, float y)
{
    float ax = 0.0f, ay = 0.0f, bx = 0.0f, by = 0.0f, dx, dy, l2, t;
    if (in->figOk) ax = in->fig[0][0], ay = in->fig[0][1], bx = in->fig[1][0], by = in->fig[1][1];
    dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy;
    t = l2 > 1e-8f ? WspSat(((x - ax) * dx + (y - ay) * dy) / l2) : 0.0f;
    dx = x - (ax + t * dx), dy = y - (ay + t * dy);
    return sqrtf(dx * dx + dy * dy);
}
// one frame: moves the slots and lists the sprites to draw, far to near. specK = the fog's k for this filter (fog_sim.h FogColour)
static void WspStep(WspState *st, const WspIn *in, float specK, WspOut *out)
{
    float wMin, wMax, pRef, dt, S, area = 0.0f, areaA = 0.0f;
    int i, j, n, cut = 0;
    memset(out, 0, sizeof *out);
    out->scale = 1.0f;
    n = WspCount(in);
    out->want = n;
    if (!st) return;
    if (!n || !(in->tanX > 0.0f) || !(in->tanY > 0.0f) || !WspFinite(in->tanX + in->tanY)) {
        st->init = 0;  // (the next drawn frame re-spreads them, faded in)
        return;
    }
    dt = in->dt > 0.0f && WspFinite(in->dt) ? (in->dt > 0.1f ? 0.1f : in->dt) : 0.0f;
    st->t += dt;
    pRef = in->pw > 0.0f && WspFinite(in->pw) ? in->pw : WSP_PW_DEF;
    if (pRef < WSP_PW_MIN) pRef = WSP_PW_MIN;
    if (pRef > WSP_PW_MAX) pRef = WSP_PW_MAX;
    WspVolume(in->pw, in->wNear, &wMin, &wMax);
    if (in->moved && WspIsCut(in->M, pRef)) cut = 1;
    if (!st->init || cut) {
        for (i = 0; i < WSP_MAX; ++i) st->s[i].cyc = -1;
        st->cut = 0.0f, st->init = 1, out->reset = 1;
    } else {
        st->cut = st->cut + dt / WSP_CUT_FADE > 1.0f ? 1.0f : st->cut + dt / WSP_CUT_FADE;
    }
    S = WspStrength(in, specK);
    for (i = 0; i < n; ++i) {
        WspSlot *s = &st->s[i];
        const float life = WSP_LIFE0 + (WSP_LIFE1 - WSP_LIFE0) * WspRnd(st->seed, i, -7, 0);
        const double tt = st->t + (double)(WspRnd(st->seed, i, -7, 1) * life);
        const int cyc = (int)floor(tt / (double)life);
        const float f = (float)(tt - (double)cyc * (double)life) / life;
        float a, tx, ty, cx, cy, hx, hy, r;
        if (s->cyc != cyc) {
            WspSpawn(s, st->seed, i, cyc, in, wMin, wMax, pRef);
        } else {
            if (in->moved) {  // a point fixed in the world: p' = p x M (the camera's motion: parallax), then the wind
                const float x = s->x, y = s->y, w = s->w;
                s->x = x * in->M[0] + y * in->M[3] + w * in->M[6] + in->M[9] * WSP_VIEW_K;
                s->y = x * in->M[1] + y * in->M[4] + w * in->M[7] + in->M[10] * WSP_VIEW_K;
                s->w = x * in->M[2] + y * in->M[5] + w * in->M[8] + in->M[11] * WSP_VIEW_K;
            }
            s->x += s->wv[0] * dt, s->y += s->wv[1] * dt, s->w += s->wv[2] * dt;
            s->rot += s->spin * dt;
            if (!WspFinite(s->x + s->y + s->w)) WspSpawn(s, st->seed, i, cyc, in, wMin, wMax, pRef);
            if (s->w < wMin) s->w += wMax - wMin;        // through her: back to the far end (faded there)
            else if (s->w > wMax) s->w -= wMax - wMin;
            tx = s->x / s->w, ty = s->y / s->w;
            if (tx > WSP_TAN_K * in->tanX) s->x -= 2.0f * WSP_TAN_K * in->tanX * s->w;
            else if (tx < -WSP_TAN_K * in->tanX) s->x += 2.0f * WSP_TAN_K * in->tanX * s->w;
            if (ty > WSP_TAN_K * in->tanY) s->y -= 2.0f * WSP_TAN_K * in->tanY * s->w;
            else if (ty < -WSP_TAN_K * in->tanY) s->y += 2.0f * WSP_TAN_K * in->tanY * s->w;
        }
        s->life = life, s->ph = f;
        if (!(s->w >= wMin)) continue;                   // never nearer than wMin
        tx = s->x / s->w, ty = s->y / s->w;
        a = kWspPeakA[in->level] * S * s->a0 * WspLifeEnv(f) * st->cut;
        a *= WspSmooth(wMin, wMin * WSP_NEARFADE, s->w) * (1.0f - WspSmooth(WSP_FARFADE * wMax, wMax, s->w));
        a *= 1.0f - WspSmooth(WSP_EDGE0, WSP_EDGE1, fabsf(tx) / in->tanX);
        a *= 1.0f - WspSmooth(WSP_EDGE0, WSP_EDGE1, fabsf(ty) / in->tanY);
        cx = in->sgnX * tx / in->tanX, cy = -in->sgnY * ty / in->tanY;   // (view y down -> NDC y up, unless P11 flips it)
        hx = s->rad / s->w / in->tanX, hy = s->rad / s->w / in->tanY;
        if (s->w < WSP_FACE_K * pRef) {                    // off her face: by the distance of its soft core to her figure
            r = WspFigDist(in, cx, cy) - 0.5f * (hx > hy ? hx : hy);
            a *= WspSmooth(WSP_FACE0, WSP_FACE1, r);
        }
        if (fabsf(cx) - hx > 1.0f || fabsf(cy) - hy > 1.0f || !(a * 255.0f >= 0.5f)) continue;
        {
            const float ar = (hx < 1.0f ? 2.0f * hx : 2.0f) * (hy < 1.0f ? 2.0f * hy : 2.0f) / 4.0f;   // its part of the screen
            if (area + ar > kWspCover[in->level]) { ++out->dropped; continue; }
            area += ar, areaA += ar * a;
        }
        {
            WspSpr *q = &out->q[out->n++];
            q->cx = cx, q->cy = cy, q->w = s->w, q->hx = hx, q->hy = hy, q->a = a, q->rot = s->rot, q->cell = s->cell;
        }
    }
    if (areaA > kWspCoverA[in->level] && areaA > 0.0f) {  // the look's cap: every alpha scales down
        out->scale = kWspCoverA[in->level] / areaA;
        for (i = 0; i < out->n; ++i) out->q[i].a *= out->scale;
        areaA = kWspCoverA[in->level];
    }
    out->cover = area, out->coverA = areaA;
    for (i = 1; i < out->n; ++i) {                      // far to near (insertion: at most 40)
        const WspSpr k = out->q[i];
        for (j = i - 1; j >= 0 && out->q[j].w < k.w; --j) out->q[j + 1] = out->q[j];
        out->q[j + 1] = k;
    }
}
// ---------------------------------------------------------------- v3.84 FIX1: when the wisps draw at all, and which of them
// F1: never in a cut-scene (phase = 0xFD5C20; 1 = a cut-scene), whatever In Cutscenes says: her mark covers only the controlled
// body, and a close-up shows faces that are not hers (In Cutscenes On keeps the fog's slices, with their pushed start)
static int WspFrameOn(int phase) { return phase != 1; }
#define WSP_NOMASK_K 1.1f       // F2: without her mark, no wisp nearer than her view depth x this (the slices' v3.83 start)
// F2: a sprite at view depth w may draw: always while her stencil mark is in the field this frame (mark); without it only at or
// beyond her view depth pw x WSP_NOMASK_K, and none at all when her depth is unknown (pw <= 0, not finite)
static int WspSprOk(float w, int mark, float pw)
{
    if (mark) return 1;
    if (!(pw > 0.0f) || !WspFinite(pw) || !WspFinite(w)) return 0;
    return w >= pw * WSP_NOMASK_K;
}
#endif
