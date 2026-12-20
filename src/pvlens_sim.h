// pvlens_sim.h - v3.82 FX: the Otherworld Lens preview over a still picture (staging\v382\NOTES_FX.md C, BUILD_PLAN 1 / 4).
// The stock picture has a victim ghost baked into its pixels; its .cold layer (pvlayer_sim.h, v3.61 PV361) paints her out.
// On the Effects pages the lens now sits on her (the .cold blob's box, mapped through the picture's aspect-fill) and she
// fades in and out with the in-game veil curve (veil_sim.h) along the preview's simulated distance cycle (post_sim.h
// LnPreviewDist): the cold layer at alpha 1 - vis, Spirit Vision's glow inside her box at alpha vis. Thermal keeps her hidden.
// Pure C (no D3D, no files, no game memory): preview.inc (the game side) and test\fx382_test.c.
#ifndef PVLENS_SIM_H
#define PVLENS_SIM_H
#include <stddef.h>
#include "pvlayer_sim.h"  // PvlRd32, PVL_HDR (the layer file); guarded
#include "veil_sim.h"     // LvTarget, LvStep, LvFlicker, LvClamp01; guarded

#define PVLB_MIN_PIX   16u     // a blob smaller than this is no ghost (a stray pixel): the fixed centre
#define PVLB_AIM_V     0.35f   // the lens aims at her upper body: y0 + this x the box height
#define PVLB_DILATE    30.0f   // Spirit Vision: her glow box grows this many picture pixels a side (the glow's halo)
#define PVV_SEED       0x56415632u  // the flicker's seed for the picture's victim (any constant: one ghost)
#define PV_ALPHA_MIN   (1.0f / 255.0f)  // a cold layer fainter than this is not drawn

// the lit (literal) pixels of a layer file: box (inclusive picture pixels), count, centroid and aim (0..1 of the picture)
typedef struct { int ok; unsigned x0, y0, x1, y1, n, w, h; float cu, cv, au, av; } PvlBox;

// f = a layer file of n bytes that PvlCheck accepted (the walk keeps its own bounds anyway). 1 = a box (n >= PVLB_MIN_PIX)
static int PvlLitBox(const unsigned char *f, size_t n, PvlBox *b)
{
    PvlU32 w, h, total, pix = 0, x = 0, y = 0;
    double sx = 0.0, sy = 0.0;
    size_t at = PVL_HDR;
    if (!b) return 0;
    memset(b, 0, sizeof *b);
    if (!f || n < PVL_HDR) return 0;
    w = PvlRd32(f + 12), h = PvlRd32(f + 16);
    if (!PvlSizeOk(w, h)) return 0;
    total = w * h;
    b->x0 = w, b->y0 = h, b->w = w, b->h = h;
    while (pix < total && at + 8 <= n) {
        const PvlU32 r = PvlRd32(f + at), l = PvlRd32(f + at + 4);
        PvlU32 k;
        at += 8;
        if (r > total - pix || l > total - pix - r || (size_t)l * 4 > n - at || (!r && !l)) return 0;
        pix += r;  // the run: skip it (x, y from the index; once a run, not a pixel)
        x = pix % w, y = pix / w;
        for (k = 0; k < l; ++k) {
            if (x < b->x0) b->x0 = x;
            if (x > b->x1) b->x1 = x;
            if (y < b->y0) b->y0 = y;
            if (y > b->y1) b->y1 = y;
            sx += x, sy += y, ++b->n;
            if (++x == w) x = 0, ++y;
        }
        pix += l;
        at += (size_t)l * 4;
    }
    if (pix != total || b->n < PVLB_MIN_PIX) {
        const unsigned lit = b->n;
        memset(b, 0, sizeof *b);
        b->n = lit;  // (kept for the log line)
        return 0;
    }
    b->cu = (float)((sx / b->n + 0.5) / w), b->cv = (float)((sy / b->n + 0.5) / h);
    b->au = b->cu;
    b->av = ((float)b->y0 + PVLB_AIM_V * (float)(b->y1 + 1 - b->y0)) / (float)h;
    b->ok = 1;
    return 1;
}

// the picture's crop on a sw x sh screen (FxBackdropC's aspect-fill: crop the sides, or top and bottom)
static void PvFillCrop(float pw, float ph, float sw, float sh, float *u0, float *v0, float *u1, float *v1)
{
    const float a = sh > 0.0f ? sw / sh : 1.0f, b = ph > 0.0f ? pw / ph : 1.0f;
    *u0 = 0.0f, *v0 = 0.0f, *u1 = 1.0f, *v1 = 1.0f;
    if (b > a) *u0 = 0.5f - 0.5f * a / b, *u1 = 1.0f - *u0;
    else *v0 = 0.5f - 0.5f * b / a, *v1 = 1.0f - *v0;
}
// a point of the picture (pu, pv 0..1) -> the screen (su, sv 0..1). 1 = on the screen (else clamped and 0)
static int PvPicToScreen(float pu, float pv, float pw, float ph, float sw, float sh, float *su, float *sv)
{
    float u0, v0, u1, v1, x, y;
    PvFillCrop(pw, ph, sw, sh, &u0, &v0, &u1, &v1);
    x = (pu - u0) / (u1 - u0), y = (pv - v0) / (v1 - v0);
    if (!(x == x && y == y)) {
        *su = *sv = 0.5f;
        return 0;
    }
    *su = LvClamp01(x), *sv = LvClamp01(y);
    return x >= 0.0f && x <= 1.0f && y >= 0.0f && y <= 1.0f;
}
// a screen point (0..1) -> the picture (0..1): the forward map (FxBackdropC's uv)
static void PvScreenToPic(float su, float sv, float pw, float ph, float sw, float sh, float *pu, float *pv)
{
    float u0, v0, u1, v1;
    PvFillCrop(pw, ph, sw, sh, &u0, &v0, &u1, &v1);
    *pu = u0 + su * (u1 - u0), *pv = v0 + sv * (v1 - v0);
}

// Spirit Vision: the picture layer drawn as up to 5 quads: her (dilated) box at the veil's alpha, the rest at 1
typedef struct { float x0, y0, x1, y1, u0, v0, u1, v1; int inner; } PvBoxQuad;
static int PvBoxQuads(const PvlBox *b, float dilate, float sw, float sh, PvBoxQuad q[5])
{
    float u0, v0, u1, v1, bx0, by0, bx1, by1, ys[4], xs[4];
    int nq = 0, r, c;
    if (!b || !b->ok || !(sw > 0.0f && sh > 0.0f) || !b->w || !b->h) return 0;
    PvFillCrop((float)b->w, (float)b->h, sw, sh, &u0, &v0, &u1, &v1);
    // the dilated box in picture uv, then in screen pixels (clamped to the screen)
    bx0 = ((float)b->x0 - dilate) / (float)b->w, bx1 = ((float)b->x1 + 1.0f + dilate) / (float)b->w;
    by0 = ((float)b->y0 - dilate) / (float)b->h, by1 = ((float)b->y1 + 1.0f + dilate) / (float)b->h;
    bx0 = LvClamp01((bx0 - u0) / (u1 - u0)) * sw, bx1 = LvClamp01((bx1 - u0) / (u1 - u0)) * sw;
    by0 = LvClamp01((by0 - v0) / (v1 - v0)) * sh, by1 = LvClamp01((by1 - v0) / (v1 - v0)) * sh;
    xs[0] = 0.0f, xs[1] = bx0, xs[2] = bx1, xs[3] = sw;
    ys[0] = 0.0f, ys[1] = by0, ys[2] = by1, ys[3] = sh;
    for (r = 0; r < 3; ++r) {  // top band, the middle row (left, her box, right), bottom band
        for (c = 0; c < 3; ++c) {
            PvBoxQuad *o;
            if (r != 1 && c != 0) continue;  // (the bands are one quad across)
            o = &q[nq];
            o->x0 = r == 1 ? xs[c] : 0.0f, o->x1 = r == 1 ? xs[c + 1] : sw;
            o->y0 = ys[r], o->y1 = ys[r + 1];
            if (!(o->x1 > o->x0 && o->y1 > o->y0)) continue;  // (empty: her box touches that edge)
            o->u0 = u0 + o->x0 / sw * (u1 - u0), o->u1 = u0 + o->x1 / sw * (u1 - u0);
            o->v0 = v0 + o->y0 / sh * (v1 - v0), o->v1 = v0 + o->y1 / sh * (v1 - v0);
            o->inner = r == 1 && c == 1;
            ++nq;
        }
    }
    return nq;
}

// the victim's veil on the page: the in-game ease (LvTarget / LvStep) over the preview's distance d, and the flicker
typedef struct { float vis, t, drawn; int in; } PvVeilSt;
static void PvVeilReset(PvVeilSt *s) { s->vis = 0.0f, s->t = -1.0f, s->drawn = 0.0f, s->in = 0; }  // a page opening: unseen
static float PvVeilStep(PvVeilSt *s, float now, float d)  // one page frame (now = FxSecs); returns the drawn vis
{
    const float dt = s->t < 0.0f ? 0.0f : now - s->t;
    const float target = LvTarget(d, &s->in);
    s->t = now;
    s->vis = LvStep(s->vis, target, dt, d);
    s->drawn = LvFlicker(PVV_SEED, (double)now, s->vis);
    return s->drawn;
}
// the cold layer's alpha over a picture backdrop: Thermal 1 (hidden, play's rule), the lens veil 1 - vis, else 0 (not drawn)
static float PvColdAlpha(int thermal, int veil, float vis)
{
    if (thermal) return 1.0f;
    return veil ? 1.0f - LvClamp01(vis) : 0.0f;
}
#endif
