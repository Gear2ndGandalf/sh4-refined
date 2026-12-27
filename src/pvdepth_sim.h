// ================================================================ v3.86 PV: a still picture's depth, and the Fog rows on it (pure)
// The Options pages' preview shows a still picture (the shipped one, or yours). A picture has no depth, so the Fog rows could not
// be judged there. <picture>.depth (pvlayer_sim.h kind 4) holds how far each pixel is, and this file turns the live rows into one
// alpha per pixel with the LIVE functions (fog_sim.h FogCurveMakeW / FogCurveAt, FogGroundSetup / FogRayAt, FogCplxBand,
// FogIrLampPlan): no copy of the fog's look is kept here. Pure C (no D3D, no game reads): included by pvfog.inc and by
// test\pvdepth_sim_test.c; tools\bake_pvdepth.py writes the same file.
//
// The payload (after pvlayer_sim.h's 32-byte header; little-endian):
//   16 dwords: "PVD1"; float her view depth, tan of half the view's height, the camera's pitch (radians, + = down), its height over
//   her feet, her feet x y and her head x y (fractions of the picture); u32 the stage (the World colour); u32 PVD_F_*; 5 x 0;
//   204 x 3 bytes near, 204 x 3 bytes far: the light grid's cells (foglit_sim.h FogGridCopyT: Scatter);
//   u16 words: op << 14 | count (1 .. 16383): 0 = count codes follow, 1 = one code follows, repeated, 2 = as the row above;
//   covering width x height exactly, in row order.
// A code 0 .. 1023 is a view depth on a log scale from PVD_W0 to PVD_W1 (0.57 % a step: below 0.03 of fog alpha everywhere).
#ifndef PVDEPTH_SIM_H
#define PVDEPTH_SIM_H
#include <math.h>
#include <string.h>
#include "pvlayer_sim.h"
#include "fog_sim.h"
#include "fogtype_sim.h"  // v3.89 FB
#include "foglit_sim.h"

#define PVD_SUB 0x31445650u        // "PVD1"
#define PVD_CODES 1024
#define PVD_W0 60.0f
#define PVD_W1 20000.0f            // code 1023: also "no depth" (open sky): the farthest
#define PVD_FIX 64u                // the 16 dwords
#define PVD_LAMPS (FOG_GRID_N * 3u)
#define PVD_OPS (PVL_HDR + PVD_FIX + 2u * PVD_LAMPS)  // where the ops begin in the file
typedef struct {
    float pw, tanY, pitch, eyeH;   // her view depth; the view; the camera
    float foot[2], head[2];        // her figure on the picture (fractions, 0 0 = top left)
    unsigned stage;
    unsigned flags;                // v3.86 PV2: PVD_F_* (0 in the shipped file)
    float anc;                     // v3.86 PV2: the live fog's anchor in a paused scene (0: settled at her depth; never in a file)
    const FflField *fld; int layEven;  // v3.91.2 MISTW: ... and the room's own layers (FogGroundField); NULL in every file
    float lay; int layOpen;        // v3.91 STAIRS: a paused scene's fog layer: this far under her feet (FogGroundPlace); 0 in every file
    FogGridCopyT grid;
} PvdInfo;
enum { PVD_F_REAL = 1, PVD_F_NOPL = 2, PVD_F_NOFIG = 4 };  // v3.86 PV2: the game's own depth (F7); she is not drawn (pw: the fog's fallback); no figure on it

static float PvdCodeW(int c)
{
    if (c < 0) c = 0;
    if (c >= PVD_CODES) c = PVD_CODES - 1;
    return PVD_W0 * expf((float)c / (float)(PVD_CODES - 1) * logf(PVD_W1 / PVD_W0));
}
static int PvdWCode(float w)
{
    float c;
    if (!(w > PVD_W0)) return 0;       // (NaN too)
    if (!(w < PVD_W1)) return PVD_CODES - 1;
    c = logf(w / PVD_W0) / logf(PVD_W1 / PVD_W0) * (float)(PVD_CODES - 1) + 0.5f;
    return (int)c;
}
static float PvdRdF(const unsigned char *p) { float v; const PvlU32 u = PvlRd32(p); memcpy(&v, &u, 4); return v; }
static void PvdWrF(unsigned char *p, float v) { PvlU32 u; memcpy(&u, &v, 4); PvlWr32(p, u); }
static unsigned PvdRd16(const unsigned char *p) { return (unsigned)p[0] | (unsigned)p[1] << 8; }
static void PvdWr16(unsigned char *p, unsigned v) { p[0] = (unsigned char)v, p[1] = (unsigned char)(v >> 8); }
static int PvdIn(float v, float a, float b) { return v >= a && v <= b; }  // (false for NaN)
static int PvdInfoOk(const PvdInfo *in)
{
    return PvdIn(in->pw, 100.0f, 10000.0f) && PvdIn(in->tanY, 0.05f, 3.0f) && PvdIn(in->pitch, -1.4f, 1.4f) && PvdIn(in->eyeH, -5000.0f, 5000.0f) &&
           PvdIn(in->foot[0], -2.0f, 3.0f) && PvdIn(in->foot[1], -2.0f, 3.0f) && PvdIn(in->head[0], -2.0f, 3.0f) && PvdIn(in->head[1], -2.0f, 3.0f) &&
           in->stage < 256u && in->flags < 8u;
}
static void PvdRdInfo(const unsigned char *f, PvdInfo *in)  // of a file of at least PVD_OPS bytes
{
    const unsigned char *p = f + PVL_HDR + 4;
    in->pw = PvdRdF(p), in->tanY = PvdRdF(p + 4), in->pitch = PvdRdF(p + 8), in->eyeH = PvdRdF(p + 12);
    in->foot[0] = PvdRdF(p + 16), in->foot[1] = PvdRdF(p + 20), in->head[0] = PvdRdF(p + 24), in->head[1] = PvdRdF(p + 28);
    in->stage = PvlRd32(p + 32), in->flags = PvlRd32(p + 36), in->anc = 0.0f, in->lay = 0.0f, in->layOpen = 0, in->fld = NULL, in->layEven = 0;  // v3.86 PV2: + flags  // v3.91 STAIRS: + lay
    memcpy(in->grid.near_, f + PVL_HDR + PVD_FIX, PVD_LAMPS);
    memcpy(in->grid.far_, f + PVL_HDR + PVD_FIX + PVD_LAMPS, PVD_LAMPS);
}
// the ops at f[PVD_OPS .. n) walked; out (w x h codes, may be NULL: only checked). 1 = they cover the picture exactly
static int PvdOps(const unsigned char *f, size_t n, PvlU32 w, PvlU32 h, unsigned short *out)
{
    const PvlU32 total = w * h;
    PvlU32 pix = 0;
    size_t at = PVD_OPS;
    while (pix < total) {
        unsigned op, cnt, k, v = 0;
        if (at + 2 > n) return 0;
        op = PvdRd16(f + at) >> 14, cnt = PvdRd16(f + at) & 0x3FFFu;
        at += 2;
        if (!cnt || cnt > total - pix || op > 2 || (op == 2 && pix < w)) return 0;
        if (op == 0 && (size_t)cnt * 2 > n - at) return 0;
        if (op == 1) {
            if (at + 2 > n) return 0;
            v = PvdRd16(f + at), at += 2;
            if (v >= PVD_CODES) return 0;
        }
        for (k = 0; k < cnt; ++k, ++pix) {
            if (op == 0) {
                v = PvdRd16(f + at), at += 2;
                if (v >= PVD_CODES) return 0;
            }
            if (out) out[pix] = op == 2 ? out[pix - w] : (unsigned short)v;
        }
    }
    return at == n;
}
// a .depth file for the picture (picW x picH, its stamp): PVLR_OK or why not (the same order as PvlCheck)
static int PvdCheck(const unsigned char *f, size_t n, PvlU32 picW, PvlU32 picH, PvlU32 picStamp)
{
    PvlU32 w, h, len;
    PvdInfo in;
    if (!f || n < PVL_HDR || PvlRd32(f) != PVL_MAGIC || PvlRd32(f + 4) != PVL_VERSION) return PVLR_HEADER;
    if (PvlRd32(f + 8) != PVLK_DEPTH) return PvlFileKind(PvlRd32(f + 8)) ? PVLR_KIND : PVLR_HEADER;
    w = PvlRd32(f + 12), h = PvlRd32(f + 16), len = PvlRd32(f + 24);
    if (!PvlSizeOk(w, h)) return PVLR_HEADER;
    if (w != picW || h != picH) return PVLR_SIZE;
    if (!picStamp) return PVLR_NOSTAMP;
    if (PvlRd32(f + 20) != picStamp) return PVLR_STAMP;
    if ((size_t)len != n - PVL_HDR || n < PVD_OPS) return PVLR_DATA;
    if (PvlCrc32(f + PVL_HDR, len) != PvlRd32(f + 28)) return PVLR_CRC;
    if (PvlRd32(f + PVL_HDR) != PVD_SUB) return PVLR_DATA;
    PvdRdInfo(f, &in);
    return PvdInfoOk(&in) && PvdOps(f, n, w, h, NULL) ? PVLR_OK : PVLR_DATA;
}
// a checked file -> its facts and w x h codes. 1 = done
static int PvdDecode(const unsigned char *f, size_t n, PvdInfo *in, unsigned short *code)
{
    if (!f || !in || !code || n < PVD_OPS) return 0;
    PvdRdInfo(f, in);
    return PvdOps(f, n, PvlRd32(f + 12), PvlRd32(f + 16), code);
}
// the writer's buffer: never more (each op of 2 bytes stands for at least one code; a literal's 2 bytes more a code)
static size_t PvdMaxBytes(PvlU32 w, PvlU32 h) { return PVD_OPS + (size_t)w * h * 4u; }
// w x h codes -> the file in out. Its bytes (0: refused). (Step C's writer: a frame's own depth; the tests)
static size_t PvdEncode(const PvdInfo *in, const unsigned short *code, PvlU32 w, PvlU32 h, PvlU32 stamp, unsigned char *out, size_t cap)
{
    const PvlU32 total = w * h;
    PvlU32 i, lit = 0;
    size_t at = PVD_OPS, litAt = 0;
    unsigned char *p;
    if (!in || !code || !out || !PvlSizeOk(w, h) || !PvdInfoOk(in) || cap < PvdMaxBytes(w, h)) return 0;
    for (i = 0; i < total;) {
        PvlU32 a = 0, r = 1;
        if (code[i] >= PVD_CODES) return 0;
        if (i >= w)
            while (i + a < total && a < 0x3FFFu && code[i + a] == code[i + a - w]) ++a;
        while (i + r < total && r < 0x3FFFu && code[i + r] == code[i]) ++r;
        if (a >= 2 || r >= 3) {
            lit = 0;
            if (a >= r) PvdWr16(out + at, 2u << 14 | a), at += 2, i += a;
            else PvdWr16(out + at, 1u << 14 | r), PvdWr16(out + at + 2, code[i]), at += 4, i += r;
        } else {
            if (!lit || lit == 0x3FFFu) lit = 0, litAt = at, at += 2;
            ++lit;
            PvdWr16(out + litAt, lit), PvdWr16(out + at, code[i]), at += 2, ++i;
        }
    }
    memset(out, 0, PVD_OPS);
    p = out + PVL_HDR;
    PvlWr32(p, PVD_SUB), PvdWrF(p + 4, in->pw), PvdWrF(p + 8, in->tanY), PvdWrF(p + 12, in->pitch), PvdWrF(p + 16, in->eyeH);
    PvdWrF(p + 20, in->foot[0]), PvdWrF(p + 24, in->foot[1]), PvdWrF(p + 28, in->head[0]), PvdWrF(p + 32, in->head[1]), PvlWr32(p + 36, in->stage);
    PvlWr32(p + 40, in->flags);  // v3.86 PV2
    memcpy(p + PVD_FIX, in->grid.near_, PVD_LAMPS), memcpy(p + PVD_FIX + PVD_LAMPS, in->grid.far_, PVD_LAMPS);
    PvlWr32(out + 0, PVL_MAGIC), PvlWr32(out + 4, PVL_VERSION), PvlWr32(out + 8, PVLK_DEPTH), PvlWr32(out + 12, w), PvlWr32(out + 16, h);
    PvlWr32(out + 20, stamp), PvlWr32(out + 24, (PvlU32)(at - PVL_HDR)), PvlWr32(out + 28, PvlCrc32(out + PVL_HDR, at - PVL_HDR));
    return at;
}

// ---------------------------------------------------------------- the fog of the live rows on the picture
// Complex Fog in play is 32 noise strips. Here the same fog is laid down in PVD_CPLX_PASSES draws of the one map, each with the
// noise of another of play's strips (PvdCplxSlice), so the clouds have play's size, drift and softness. A pass's alpha solves
// "all passes at the noise's mean = play's curve" (v3.89 FA: play divides the mean out too).
#define PVD_CPLX_PASSES 8          // (tools\pvfog_stills: the clouds' contrast 1.28 against play's 1.21 at High; 4 passes gave 1.53)
#define PVD_CPLX_MEAN 0.766f       // the mean of the two noise stages' product (FogNoiseFill's bytes; the test measures it)
static int PvdCplxSlice(int pass) { return (2 * pass + 1) * FOG_CRV_N / (2 * PVD_CPLX_PASSES); }
typedef struct {
    int fog, passes;               // the fog is drawn; how many draws of its map (1: Simple)
    float mean;                    // the noise's mean a pass is solved for (1: none)
    FogCurveT c;                   // the live curve, settled at her depth (FogCurveMake)
    int ground;                    // Ground Fog's factor (g)
    FogGroundT g;
    float footX;                   // v3.89 FA: her feet's place across the picture (0 .. 1)
    float yh;                      // the horizon (FogCplxBand)
    int gs;
    int lamp;                      // Infrared Vision's lamp (pl): a second, black map
    FogPlanT pl;
    int ty; unsigned nearRgb, farRgb;  // v3.89 FB: a kind of fog (FTY_*): the map carries its colour too, by depth
    float gain, lampP;             // ... its noise's brightness divided out; a lamp's glow x T ^ this
} PvdLookT;
// the picture's camera as the two matrices the live functions read (row vectors, SH4's world y down, no roll)
static void PvdCamera(const PvdInfo *in, float aspect, float V[16], float P[16], float feet[3])
{
    const float s = sinf(in->pitch), c = cosf(in->pitch);
    memset(V, 0, 16 * sizeof(float)), memset(P, 0, 16 * sizeof(float));
    V[0] = 1.0f, V[5] = c, V[6] = s, V[9] = -s, V[10] = c, V[15] = 1.0f;
    V[13] = in->eyeH * c, V[14] = in->eyeH * s;  // (the camera at (0, -eyeH, 0), her floor at y 0)
    P[0] = 1.0f / (in->tanY * aspect), P[5] = -1.0f / in->tanY, P[10] = 0.0f, P[11] = 1.0f, P[14] = 1.0f;
    feet[0] = 0.0f, feet[1] = 0.0f, feet[2] = (in->pw - in->eyeH * s) / c;
}
// v3.86 PV2: the rows' curve in this picture (FogCurveMake; a paused scene: on the live anchor, and without her when she is not drawn)
// v3.89 FA: from the weight; she is not drawn: from the depth the live fog counts from (in->anc), else the stand-in depth
static int PvdCurveW(const PvdInfo *in, const FogWeightT *wt, float k, FogCurveT *c)
{
    const int pl = !(in->flags & PVD_F_NOPL);
    return FogCurveMakeW(wt, pl ? in->pw : in->anc > 0.0f ? in->anc : FOG_PW_FALLBACK, pl, sinf(in->pitch), k, c);
}
static int PvdCurve(const PvdInfo *in, int cplx, int lv, int den, float k, FogCurveT *c)
{
    const FogWeightT wt = FogWeightOld(cplx, lv, den);
    c->on = 0;
    return lv > FOG_OFF && lv < FOG_N && PvdCurveW(in, &wt, k, c);
}
// the rows (cplx: Complex Fog; noise: its noise texture is there) under filter spec (FOGX_*) -> what to draw. 1 = something
// v3.89 FA: wt = the weight (fog.inc FogWeightNow); lv = the Fog row (FOG_OFF: only Infrared Vision's lamp)
// v3.89 FB: PvdLookF: from the look itself (fog.inc FogLookNow: the Custom fog or a kind of fog); nMean / gain: its noise's (noise 0: none)
static int PvdLookF(const PvdInfo *in, const FogLookT *lk, int noise, float nMean, float gain, int on, int spec, PvdLookT *L)
{
    float V[16], P[16], feet[3];
    const int figNo = in->flags & PVD_F_NOFIG ? 1 : 2, layer = lk->ground != FOG_GR_OFF;
    memset(L, 0, sizeof *L);
    PvdCamera(in, 1.0f, V, P, feet);
    L->fog = on && PvdCurveW(in, &lk->weight, spec == FOGX_SPIRIT && !lk->type && !lk->noise ? 0.0f : FogVisionK(spec, lk->weight.level), &L->c) && L->c.aFar > 0.002f;
    L->passes = lk->noise && noise ? PVD_CPLX_PASSES : 1, L->mean = lk->noise && noise ? nMean : 1.0f;
    L->ty = lk->type, L->nearRgb = lk->nearRgb, L->farRgb = lk->farRgb, L->gain = L->passes > 1 ? gain : 1.0f, L->lampP = lk->lampP > 0.0f ? lk->lampP : 2.0f;
    if (!FogHorizon(V, P, &L->yh, &L->gs)) L->yh = 0.5f, L->gs = 0;
    L->footX = in->flags & (PVD_F_NOPL | PVD_F_NOFIG) ? 0.5f : in->foot[0];
    L->ground = L->fog && !(in->flags & PVD_F_NOPL) && (layer || lk->up > 1.0f) &&  // v3.86 PV2: her feet off the picture: the camera alone (as play once it matched)
                FogGroundSetup(layer ? lk->ground : FOG_GR_LOW, V, P, feet, in->pw, !(in->flags & PVD_F_NOFIG), in->foot[1], &L->g) == figNo;
    if (!L->ground && L->fog && lk->weight.haze > 0.0f) {  // v3.90 FOG: Low Mist without a floor: play's even light mist
        FogWeightT wt = lk->weight;
        wt.haze = FOG_MIST_ALONE, PvdCurveW(in, &wt, L->c.cap, &L->c);
    }
    if (L->ground && (in->lay != 0.0f || in->layOpen)) FogGroundPlace(&L->g, L->g.floorY + in->lay, 1.0f, in->layOpen);  // v3.91 STAIRS
    if (L->ground && layer) FogGroundField(&L->g, in->fld, in->layEven);  // v3.91.2 MISTW
    if (L->ground) FogGroundFloor(&L->g, &lk->floor), L->g.upK = lk->up, L->g.upW = L->c.b + L->c.L;
    L->lamp = spec == FOGX_IR && FogIrLampPlan(in->flags & PVD_F_NOPL ? 0.0f : in->pw, 1.0f, FogSlicesN(FOG_LOW, 0, 0), &L->pl);
    return L->fog || L->lamp;
}
static int PvdLookW(const PvdInfo *in, int cplx, int noise, int lv, const FogWeightT *wt, int ground, int spec, PvdLookT *L)  // the Custom fog
{
    FogLookT lk;
    FogLookCustom(wt, cplx, 0, ground, FOGS_OFF, 0, &lk);
    return PvdLookF(in, &lk, noise, PVD_CPLX_MEAN, 1.0f, lv > FOG_OFF && lv < FOG_N, spec, L);
}
static int PvdLook(const PvdInfo *in, int cplx, int noise, int lv, int den, int ground, int spec, PvdLookT *L)  // (the tests, tools\pvfog_stills)
{
    const FogWeightT wt = FogWeightOld(cplx, lv, den);
    return PvdLookW(in, cplx, noise, lv, &wt, ground, spec, L);
}
// Infrared Vision's lamp without the slices' steps: straight lines through the middle of each step of FogAlphaAt
static float PvdLampAt(const FogPlanT *p, float w)
{
    float keep = 1.0f, a0 = 0.0f, w0 = p->start, m0 = 0.0f;
    int i;
    for (i = 0; i < p->n; ++i) {
        float a, m;
        keep *= 1.0f - (float)p->b8[i] / 255.0f;
        a = 1.0f - keep, m = 0.5f * (a0 + a);
        if (w <= p->w[i]) return w <= w0 || p->w[i] <= w0 ? m0 : m0 + (m - m0) * (w - w0) / (p->w[i] - w0);
        w0 = p->w[i], m0 = m, a0 = a;
    }
    return a0;
}
#define PVD_A_MAX 0.9999999f
// the optical depth of the fog up to each code (-ln of what is let through)
static void PvdDepthTab(const PvdLookT *L, float od[PVD_CODES])
{
    int c;
    for (c = 0; c < PVD_CODES; ++c) {
        const float a = FogCurveAt(&L->c, PvdCodeW(c));
        od[c] = -logf(1.0f - (a < 0.0f ? 0.0f : a > PVD_A_MAX ? PVD_A_MAX : a));  // (PVD_A_MAX: every pass opaque)
    }
}
static float PvdPassA(const PvdLookT *L, float od)  // one pass's alpha at optical depth od (v3.89 FA: the mean divided out)
{
    const float a = (1.0f - expf(-od / (float)L->passes)) / L->mean;
    return a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a;
}
// v3.89 FA: one pass's alpha (0 .. 255) for a pixel at view depth w on ray r whose distance fog lets a pass alpha through as tab says:
// Ground Fog's layer over it (fog_sim.h FogRayAt's product)
static unsigned char PvdGroundA(const PvdLookT *L, const FogGroundT *gr, float od, const FogRayT *r, float w, unsigned char plain)
{
    const float g = FogRayHide(gr, r, w);
    float a;
    if (!(g > 0.0f)) return plain;
    a = L->c.top - (L->c.top - (1.0f - expf(-od))) * (1.0f - g);
    return (unsigned char)(PvdPassA(L, -logf(1.0f - (a > PVD_A_MAX ? PVD_A_MAX : a))) * 255.0f + 0.5f);
}
// v3.89 FB: the same for a kind of fog: the alpha behind the pixel, thicker overhead and the floor's layer in it, and the fog's colour there:
// the mean of all layers before it (their steps are equal: fog_sim.h FogCurvePlan)
static void PvdTyMap(const PvdLookT *L, const FogGroundT *g, const unsigned short *code, int w, int h, unsigned char *bits, int pitch)
{
    unsigned char tab[256][4];
    const float b = L->c.b + L->c.wOff, top = FogCurveCap(&L->c);  // v3.90 FOG (was c.top: Low Mist's layer goes higher)
    float wa[PVD_CODES];
    int x, y, c;
    for (c = 0; c < 256; ++c) {
        const float a = top * (float)c / 255.0f;
        const unsigned rgb = FogTyScale(FogTyMix(L->nearRgb, L->farRgb, 0.5f * (float)c / 255.0f), L->gain);
        tab[c][0] = (unsigned char)rgb, tab[c][1] = (unsigned char)(rgb >> 8), tab[c][2] = (unsigned char)(rgb >> 16);
        tab[c][3] = (unsigned char)(PvdPassA(L, -logf(1.0f - (a > PVD_A_MAX ? PVD_A_MAX : a))) * 255.0f + 0.5f);
    }
    for (c = 0; c < PVD_CODES; ++c) wa[c] = FogCurveAt(&L->c, PvdCodeW(c));
    for (y = 0; y < h; ++y) {
        const unsigned short *s = code + (size_t)y * (size_t)w;
        unsigned char *d = bits + (size_t)y * (size_t)pitch;
        for (x = 0; x < w; ++x, d += 4) {
            const int k = s[x] & (PVD_CODES - 1);
            float a = wa[k];
            if (L->ground) {
                const float wk = PvdCodeW(k);
                FogRayT r;
                FogRayMake(g, ((float)x + 0.5f) / (float)w, ((float)y + 0.5f) / (float)h, &r);
                if (r.kz > 1.0f && wk > b) a = FogCurveAt(&L->c, b + (wk - b) * r.kz);
                a = top - (top - a) * (1.0f - FogRayHide(g, &r, wk));
            }
            c = (int)(a / top * 255.0f + 0.5f);
            memcpy(d, tab[c < 0 ? 0 : c > 255 ? 255 : c], 4);
        }
    }
}
// the map: code (w x h) -> A8R8G8B8 texels (alpha = one pass's, colour white) at bits, pitch bytes a row. lamp 1: the lamp's map
static void PvdMap(const PvdLookT *L, const unsigned short *code, int w, int h, int lamp, unsigned char *bits, int pitch)
{
    static float s_od[PVD_CODES], s_w[PVD_CODES];  // (game thread only)
    unsigned char tab[PVD_CODES];
    FogGroundT g = L->g;
    int x, y, c;
    if (!lamp) PvdDepthTab(L, s_od);
    if (L->ground) g.p0 = fabsf(g.p5) * (float)h / (float)w, g.f[0] = (2.0f * L->footX - 1.0f) / g.p0 * g.f[2];  // (PvdLook's camera is square)
    if (!lamp && L->ty) {  // v3.89 FB
        PvdTyMap(L, &g, code, w, h, bits, pitch);
        return;
    }
    for (c = 0; c < PVD_CODES; ++c)
        tab[c] = (unsigned char)((lamp ? PvdLampAt(&L->pl, PvdCodeW(c)) : PvdPassA(L, s_od[c])) * 255.0f + 0.5f), s_w[c] = PvdCodeW(c);
    for (y = 0; y < h; ++y) {
        const unsigned short *s = code + (size_t)y * (size_t)w;
        unsigned char *d = bits + (size_t)y * (size_t)pitch;
        const int gr = !lamp && L->ground;  // v3.89 FA: Ground Fog's layer, pixel by pixel (its floor is a circle round her)
        for (x = 0; x < w; ++x, d += 4) {
            const int k = s[x] & (PVD_CODES - 1);
            FogRayT r;
            d[0] = d[1] = d[2] = 255, d[3] = tab[k];
            if (!gr) continue;
            FogRayMake(&g, ((float)x + 0.5f) / (float)w, ((float)y + 0.5f) / (float)h, &r);
            d[3] = PvdGroundA(L, &g, s_od[k], &r, s_w[k], tab[k]);
        }
    }
}

// ---------------------------------------------------------------- the picture on the screen, and a wisp behind the picture
// the picture aspect-filled on a screen sw x sh (FxBackdropC): the part shown, u0 v0 .. u1 v1
static void PvdCrop(float sw, float sh, float pw, float ph, float *u0, float *v0, float *u1, float *v1)
{
    const float a = sw / sh, b = pw / ph;
    *u0 = *v0 = 0.0f, *u1 = *v1 = 1.0f;
    if (b > a) *u0 = 0.5f - 0.5f * a / b, *u1 = 1.0f - *u0;
    else *v0 = 0.5f - 0.5f * b / a, *v1 = 1.0f - *v0;
}
// how much of a wisp at view depth w shows where the picture is at view depth pic: 0 behind it, 1 clear of it (no hard cut)
#define PVD_WISP_SOFT 0.08f
static float PvdWispVis(float w, float pic)
{
    const float t = (pic - w) / (PVD_WISP_SOFT * (w > 1.0f ? w : 1.0f));
    return !(t > 0.0f) ? 0.0f : t > 1.0f ? 1.0f : t;
}
static int PvdCodeAt(const unsigned short *code, int w, int h, float u, float v)  // the picture's code at u v (kept inside)
{
    int x = (int)(u * (float)w), y = (int)(v * (float)h);
    x = x < 0 ? 0 : x >= w ? w - 1 : x, y = y < 0 ? 0 : y >= h ? h - 1 : y;
    return code[(size_t)y * (size_t)w + (size_t)x] & (PVD_CODES - 1);
}
#endif
