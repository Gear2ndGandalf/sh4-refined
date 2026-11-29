// v3.63.1 PX363: the pure rules of the picture edges (pxedge.inc; native test test\pxedge_sim_test.c, build
// test\build_pxedge_test.cmd). No game, no Windows headers.
//
// The user (2026-11-29, v3.63.0, Borderless 32:9 5120x1440 on a 2560x1440 monitor): "there is a horizontal pixel running
// across the bottom of the ultra wide screens". The shots (staging/v363_feedback/user_options_32x9_*.webp): one light row
// along the bottom of the picture, under the 4:3 Options picture (uniform, about 65 of 255 over a picture of about 5) and,
// fainter and uneven, under the black sides; nothing along the top.
//
// The cause. The title / Options / Button Config backdrop (the wobbling grid 0x552FA0, flush return 0x553286) and the
// title's Load Game picture (0x570490, flush return 0x570584) are batch pictures: their vertices carry u / v in texels of
// the picture's 512 x 448 rectangle, and the flush (0x564210) divides them by the texture's size, 512 x 512 (0x564030).
// The texture's rows 448 .. 511 are not the picture: in a42d8d319a17db0b (the Options backdrop) they are white with
// alpha 0, in dc61497f877c08b4 (snap_save, the Load Game picture) grey 72, in 038ac0584929d18d (the title) 58 / 24 / 24;
// the Wide Art pack's 1366 x 512 copies keep the same rows. The flush samples bilinear (0x5638D0 linear 1) with CLAMP
// (0x564210 calls RenderSetGsClamp 0x4045A0 with 5: ADDRESSU / ADDRESSV = 3), so the top row clamps to texel row 0 and the right edge (u 512 = the texture's width)
// clamps too, but the last screen row samples between texel rows 447 and 448: it takes a share of row 448. That share is
// 0.5 - (448 / 2) / h with the 2D canvas half a pixel up (v3.42 EG342: VwAlignNdc) and 0.5 - 448 / h without (the game's
// own mapping): at 1440 rows 0.34 (0.19), at 2160 0.40 (0.29), at 768 0.21 (none). With the Options backdrop's white,
// alpha 0 row the last row turns light and partly see-through; the black strips beside the 4:3 picture (menuwide.inc,
// drawn with the grid's own texture and its v range at brightness 0) lose a third of their alpha there, so what lies
// under them shows as the fainter, uneven part of the line. The game's sprite draw (SpriteDraw2 0x564F00) keeps every
// sprite half a texel inside its rectangle (u0 + 0.5 .. u1 - 0.5, v0 + 0.5 .. v1 - 0.5): memos, the Scrap Book, the map,
// Game Over and the other MenuPillars pictures never show it. The batch draws have no such inset.
//
// The fix (PxEdgeInset): before those two flushes, the batch's vertices on an edge of the picture that lies INSIDE the
// texture (texels beyond it) move half a texel in, as the sprite draw does: the last screen row then samples no further
// than the centre of the picture's last texel row whatever the size, the backend's edge offset or the half-pixel
// alignment. Edges on the texture's own border (CLAMP) are left alone. The picture moves by at most half a texel at that
// edge (0.1 % of its height); its first 447.5 rows are drawn as before.
#ifndef PXEDGE_SIM_H
#define PXEDGE_SIM_H

#define PX_INSET 0.5f        // texels: the edge moved in (SpriteDraw2's half texel)
#define PX_EDGE_EPS 0.01f    // texels: a vertex this close to the extreme is on the edge
#define PX_MIN_SPAN 2.0f     // texels: a picture narrower / shorter than this is left alone on that axis
#define PX_MAX_TEX 16384.0f  // texels: a larger texture size is implausible

enum { PX_BOTTOM = 1, PX_RIGHT = 2, PX_TOP = 4, PX_LEFT = 8 };

// The share the last covered screen row takes from the texel row beyond a picture's bottom edge under bilinear
// filtering. h: screen rows the picture covers (its quad spans canvas 0 .. t rows mapped onto 0 .. h); t: the picture's
// texel rows; shift: the canvas moved up by this many pixels (0.5 = v3.42's alignment, 0 = the game's own); e: the
// backend's edge offset in pixels (a pixel i is sampled at i + e in Direct3D 9 coordinates; |e| < 0.5); inset: the
// bottom edge's v moved in by this many texels. 0 = no bleed.
static float PxBleed(int h, float t, float shift, float e, float inset)
{
    const float y0 = -shift, y1 = (float)h - shift;  // the quad's rows in Direct3D 9 screen coordinates
    float c, v, w;
    int i;
    if (h <= 0 || !(t > 0.0f)) return 0.0f;
    // the last pixel whose sample point i + e lies inside [y0, y1) (the top-left rule: the bottom edge is out)
    i = (int)(y1 - e);  // y1 - e > 0: the cast is the floor
    if ((float)i + e >= y1) --i;
    c = (float)i + e;
    v = (c - y0) / (y1 - y0) * (t - inset);  // the texel coordinate sampled there (texel j's centre is j + 0.5)
    w = v - (t - 0.5f);                      // the weight of texel row t (the first beyond the picture)
    return w > 0.0f ? w : 0.0f;
}

// The texture's size for a flush: its width / height arguments when both are > 0 (the grid passes 512 x 512), else the
// texture header's (0x42AE20: the first and third half-words; the Load Game picture passes -1 / -1). 0 = implausible.
static int PxTexSize(float argW, float argH, unsigned hdrW, unsigned hdrH, float *tw, float *th)
{
    if (argW > 0.0f && argH > 0.0f) *tw = argW, *th = argH;
    else *tw = (float)hdrW, *th = (float)hdrH;
    return *tw >= 1.0f && *th >= 1.0f && *tw <= PX_MAX_TEX && *th <= PX_MAX_TEX;
}

// The picture's u / v range in a batch (stride floats a vertex; u at +5, v at +6, the flush's layout x y z rhw colour u
// v). 0 when n < 3 or a value is not finite / implausible.
static int PxUvRange(const float *v, int n, int stride, float r[4])
{
    int i;
    if (!v || n < 3 || stride < 7) return 0;
    r[0] = r[1] = 1.0e30f;    // u min, v min
    r[2] = r[3] = -1.0e30f;   // u max, v max
    for (i = 0; i < n; ++i, v += stride) {
        const float u = v[5], t = v[6];
        if (!(u > -1.0e6f && u < 1.0e6f) || !(t > -1.0e6f && t < 1.0e6f)) return 0;
        if (u < r[0]) r[0] = u;
        if (t < r[1]) r[1] = t;
        if (u > r[2]) r[2] = u;
        if (t > r[3]) r[3] = t;
    }
    return 1;
}

// Which edges of a picture spanning u u0 .. u1, v v0 .. v1 (texels) lie inside a tw x th texture with whole texels
// beyond them (those bleed under bilinear filtering; an edge on the texture's border clamps). PX_ bits.
static int PxEdgesInside(const float r[4], float tw, float th)
{
    int m = 0;
    if (r[3] - r[1] >= PX_MIN_SPAN) {
        if (r[3] <= th - 1.0f + PX_EDGE_EPS) m |= PX_BOTTOM;
        if (r[1] >= 1.0f - PX_EDGE_EPS) m |= PX_TOP;
    }
    if (r[2] - r[0] >= PX_MIN_SPAN) {
        if (r[2] <= tw - 1.0f + PX_EDGE_EPS) m |= PX_RIGHT;
        if (r[0] >= 1.0f - PX_EDGE_EPS) m |= PX_LEFT;
    }
    return m;
}

// The inset itself: every vertex on an edge in `mask` (within PX_EDGE_EPS of the range r) moves PX_INSET texels in.
// Returns how many vertices moved.
static int PxInsetVerts(float *v, int n, int stride, const float r[4], int mask)
{
    int i, moved = 0;
    if (!v || n <= 0 || stride < 7 || !mask) return 0;
    for (i = 0; i < n; ++i, v += stride) {
        int k = 0;
        if ((mask & PX_BOTTOM) && v[6] >= r[3] - PX_EDGE_EPS) v[6] = r[3] - PX_INSET, k = 1;
        else if ((mask & PX_TOP) && v[6] <= r[1] + PX_EDGE_EPS) v[6] = r[1] + PX_INSET, k = 1;
        if ((mask & PX_RIGHT) && v[5] >= r[2] - PX_EDGE_EPS) v[5] = r[2] - PX_INSET, k = 1;
        else if ((mask & PX_LEFT) && v[5] <= r[0] + PX_EDGE_EPS) v[5] = r[0] + PX_INSET, k = 1;
        moved += k;
    }
    return moved;
}

// The edge names for the log line ("bottom", "bottom and right", ...)
static const char *PxEdgeNames(int m)
{
    switch (m & 15) {
    case PX_BOTTOM: return "bottom";
    case PX_RIGHT: return "right";
    case PX_TOP: return "top";
    case PX_LEFT: return "left";
    case PX_BOTTOM | PX_RIGHT: return "bottom and right";
    case PX_TOP | PX_BOTTOM: return "top and bottom";
    case PX_LEFT | PX_RIGHT: return "left and right";
    case 0: return "none";
    }
    return "several";
}

// ---------------------------------------------------------------- the audit's maths (test\pxedge_sim_test.c prints it)
// GOG's wrapper with dxcfg aspect=enabled, scaling=fit (the user's dxcfg.ini; FitWrapper keeps its back buffer at the
// game size) shows a gw x gh back buffer in a cw x ch client at the largest uniform scale, centred. Its rounding is the
// wrapper's own (not ours); this gives the exact rectangle. 1 = every edge lands on a whole pixel (within 1/1000).
static int PxFitRect(int gw, int gh, int cw, int ch, double *x0, double *y0, double *x1, double *y1)
{
    double s, w, h;
    if (gw <= 0 || gh <= 0 || cw <= 0 || ch <= 0) return 0;
    s = (double)cw / gw < (double)ch / gh ? (double)cw / gw : (double)ch / gh;
    w = gw * s, h = gh * s;
    *x0 = (cw - w) / 2.0, *y0 = (ch - h) / 2.0, *x1 = *x0 + w, *y1 = *y0 + h;
    {
        const double e[4] = { *x0, *y0, *x1, *y1 };
        int k;
        for (k = 0; k < 4; ++k) {
            const double f = e[k] - (double)(long long)(e[k] + 0.5);
            if (f > 0.001 || f < -0.001) return 0;
        }
    }
    return 1;
}

#endif
