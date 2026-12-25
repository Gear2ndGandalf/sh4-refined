// v3.86 U3: tests of src\hudplus_sim.h (build_hudplus_test.cmd). Built twice:
//   /DHPL_REC  over a recorder of the Hst* calls: every corner against Playable Eileen's own formulas (HudVert, HudSurfY, HudRingSector,
//              CrRingDraw: written out below as the reference), the box, the cells' limits, the step against her recorded values
//   without    over the real src\hudstyle_sim.h: finite vertices, the budget, the sample's box in motion, broken input, and the health
//              read back from the picture (Night Mono: by shape alone)
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>
#include <math.h>
static int g_bad, g_n;
#define OK(c, ...) do { ++g_n; if (!(c)) { if (++g_bad <= 25) { printf("FAIL %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)

#ifdef HPL_REC
// ================================================================ the recorder
#include "hudstyle_api.h"
enum { RC_CTRI, RC_CQUAD, RC_TRI, RC_QUAD, RC_RECT, RC_LINE, RC_RING, RC_GLOW };
typedef struct { int kind, cell, n; float x[4], y[4], lx[4], ly[4]; HstCol c[4]; } Rec;
static Rec g_r[20000];
static int g_rn, g_clips;
static Rec *New(int kind, int cell, int n) { Rec *r = &g_r[g_rn < 19999 ? g_rn++ : g_rn]; memset(r, 0, sizeof *r), r->kind = kind, r->cell = cell, r->n = n; return r; }
static int Any(const HstCol *c, int n) { while (n--) if (c[n]) return 1; return 0; }
static void HstClip(HstBatch *b, float x0, float y0, float x1, float y1) { b->cx0 = x0, b->cy0 = y0, b->cx1 = x1, b->cy1 = y1, ++g_clips; }
static unsigned HstMix(unsigned a, unsigned b, float t) { return HbtLerp(a, b, t); }
static unsigned HstMap(const HstLook *l, unsigned rgb, int role) { (void)l, (void)role; return rgb & 0xFFFFFFu; }
static unsigned HstValueRgb(const HstLook *l, float u) { return HstMix(l->low, l->full, u); }
static HstCol HstC(const HstLook *l, unsigned rgb, float a) { const unsigned k = (unsigned)(HbtClamp(a, 0, 1) * 255.0f + 0.5f); (void)l; return k ? k << 24 | (rgb & 0xFFFFFFu) : 0; }
static HstCol HstAdd(const HstLook *l, unsigned rgb, float k) { return HstC(l, rgb, k); }
static HstCell HstCellOf(int style, int cell, int frame) { HstCell k; k.x = (short)cell, k.y = (short)(style * 100 + frame), k.size = 256, k.rng = cell == HSA_RING ? 48.0f : cell == HSA_GLOW ? 40.0f : cell == HSA_DROP ? 1.15f : 32.0f; return k; }
static float g_over;                                  // the furthest a corner went over its cell's edge, in units
static void HstCellTri(HstBatch *b, HstCell k, const HstXf *t, const float lx[3], const float ly[3], const HstCol c[3])
{
    Rec *r;
    int i;
    (void)b;
    if (!Any(c, 3)) return;
    r = New(RC_CTRI, k.x, 3);
    for (i = 0; i < 3; ++i) {
        const float e = fmaxf(fabsf(lx[i]), fabsf(ly[i])) - k.rng;
        if (e > g_over) g_over = e;
        r->lx[i] = lx[i], r->ly[i] = ly[i], r->x[i] = t->ox + t->s * lx[i], r->y[i] = t->oy + t->s * ly[i], r->c[i] = c[i];
    }
}
static void HstCellQuad(HstBatch *b, HstCell k, const HstXf *t, float x0, float y0, float x1, float y1, HstCol c)
{
    Rec *r;
    int i;
    (void)b;
    if (!c) return;
    r = New(RC_CQUAD, k.x, 4);
    for (i = 0; i < 4; ++i) r->lx[i] = i & 1 ? x1 : x0, r->ly[i] = i & 2 ? y1 : y0, r->x[i] = t->ox + t->s * r->lx[i], r->y[i] = t->oy + t->s * r->ly[i], r->c[i] = c;
}
static void Plain(int kind, int n, const float *x, const float *y, const HstCol *c)
{
    if (Any(c, n)) { Rec *r = New(kind, -1, n); memcpy(r->x, x, n * 4), memcpy(r->y, y, n * 4), memcpy(r->c, c, n * 4); }
}
static void HstTri(HstBatch *b, const float x[3], const float y[3], const HstCol c[3]) { (void)b; Plain(RC_TRI, 3, x, y, c); }
static void HstQuad(HstBatch *b, const float x[4], const float y[4], const HstCol c[4]) { (void)b; Plain(RC_QUAD, 4, x, y, c); }
static void HstRect(HstBatch *b, float x0, float y0, float x1, float y1, HstCol top, HstCol bottom)
{
    const float x[4] = { x0, x1, x0, x1 }, y[4] = { y0, y0, y1, y1 };
    const HstCol c[4] = { top, top, bottom, bottom };
    (void)b, Plain(RC_RECT, 4, x, y, c);
}
static void HstLine(HstBatch *b, float ax, float ay, float bx, float by, float w, HstCol ca, HstCol cb)
{
    const float x[2] = { ax, bx }, y[2] = { ay, by };
    const HstCol c[2] = { ca, cb };
    (void)b, (void)w, Plain(RC_LINE, 2, x, y, c);
}
static void HstRing(HstBatch *b, float cx, float cy, float r0, float r1, float a0, float a1, HstCol in, HstCol out)
{
    const float x[2] = { cx - r1, cx + r1 }, y[2] = { cy - r1, cy + r1 };
    const HstCol c[2] = { in, out };
    (void)b, (void)r0, (void)a0, (void)a1, Plain(RC_RING, 2, x, y, c);
}
static void HstGlow(HstBatch *b, float cx, float cy, float rx, float ry, HstCol c)
{
    const float x[4] = { cx - rx, cx + rx, cx - rx, cx + rx }, y[4] = { cy - ry, cy - ry, cy + ry, cy + ry };
    const HstCol k[4] = { c, c, c, c };
    (void)b, Plain(RC_GLOW, 4, x, y, k);
}
#include "hudplus_sim.h"

// ================================================================ the reference: Playable Eileen v1.30.0's formulas
typedef struct { float ox, oy, sx, sy, vw, vh, s43; } Ref;
static float g_worst;                                 // the largest difference seen, in pixels
static Ref RefAt(float vw, float vh, float s43, float X, float Y, float sc, int shX, int shY)   // HudBuild's head
{
    Ref r;
    const float A = (vh / 448.0f) / (vw / 512.0f) * s43, OUT = 40.0f + 4.1f + 1.4f;
    r.vw = vw, r.vh = vh, r.s43 = s43, r.sx = sc * A, r.sy = sc;
    r.ox = (X + OUT * sc) * A + (float)shX * 1.5f * sc * A, r.oy = Y + OUT * sc + (float)shY * 1.5f * sc;
    return r;
}
static float RefX(const Ref *r, float lx) { return 0.5f * r->vw + (r->ox + lx * r->sx - 256.0f) * r->vw / (512.0f * r->s43); }  // HudVert (its - 0.5 is the module's)
static float RefY(const Ref *r, float ly) { return (r->oy + ly * r->sy) * r->vh / 448.0f; }
static float RefSurf(int style, float level, float amp, float t, float lx)   // HudSurfY
{
    const float inner = 28.0f - 1.7f, margin = 1.4f, ys = inner + margin - level * (2.0f * inner + 2.0f * margin);
    if (style == HSS_FLAT || style == HSS_GRUNGE) return ys;
    if (style == HSS_ABSTRACT) return ys + (0.9f + 2.2f * amp) * sinf(lx * 0.075f + t * 0.85f) * cosf(t * 0.37f) + 0.5f * amp * sinf(lx * 0.31f - t * 3.3f);
    return ys + amp * (0.65f * sinf(lx * 0.23f + t * 2.7f) + 0.35f * sinf(lx * 0.51f - t * 4.1f));
}
static int Has(int kind, int cell, float x, float y)  // is there a corner of this kind within half a pixel?
{
    float best = 1e9f;
    int i, k;
    for (i = 0; i < g_rn; ++i)
        if (g_r[i].kind == kind && g_r[i].cell == cell)
            for (k = 0; k < g_r[i].n; ++k) { const float d = fmaxf(fabsf(g_r[i].x[k] - x), fabsf(g_r[i].y[k] - y)); if (d < best) best = d; }
    if (best <= 0.5f && best > g_worst) g_worst = best;
    return best <= 0.5f;
}
static int Count(int kind, int cell) { int i, n = 0; for (i = 0; i < g_rn; ++i) n += g_r[i].kind == kind && g_r[i].cell == cell; return n; }
static void Extent(float e[4])                        // of everything recorded
{
    int i, k;
    e[0] = e[1] = 1e9f, e[2] = e[3] = -1e9f;
    for (i = 0; i < g_rn; ++i)
        for (k = 0; k < g_r[i].n; ++k) e[0] = fminf(e[0], g_r[i].x[k]), e[1] = fminf(e[1], g_r[i].y[k]), e[2] = fmaxf(e[2], g_r[i].x[k]), e[3] = fmaxf(e[3], g_r[i].y[k]);
}
static HstLook Look(int style, int vision)
{
    HstLook l;
    memset(&l, 0, sizeof l);
    l.style = style, l.vision = vision, l.a = l.bright = 1.0f, l.over = vision ? 1.0f : 0.0f, l.cells = 1, l.grey = vision != HBT_STOCK;
    l.full = 0xFF5FA8u, l.half = 0x7A2FB8u, l.low = 0x121212u, l.hi = l.heal = l.beat = l.glass = l.outline = l.ringFill = l.ringEmpty = l.line = l.text = l.track = 0x808080u;
    l.haloRgb = l.grainRgb = 0x808080u, l.haloA = 0.1f, l.grainA = l.scanA = 0.3f;
    l.heat = vision == HBT_THERMAL, l.flames = vision == HBT_SPIRIT, l.halo = vision == HBT_NV, l.scan = l.grain = vision == HBT_NV || vision == HBT_MONO || vision == HBT_IR;
    return l;
}
static HstBatch g_b;
static void Draw(const HstLook *l, const HplIn *in, float w, float h)
{
    memset(&g_b, 0, sizeof g_b), g_b.w = g_b.cx1 = w, g_b.h = g_b.cy1 = h, g_b.px = fmaxf(1.0f, h / 1080.0f), g_rn = 0;
    HplDraw(&g_b, l, in);
}
static void Geometry(void)
{
    static const float kW[5] = { 1280, 2560, 640, 3440, 1920 }, kH[5] = { 720, 1440, 480, 1440, 1200 }, kS[5] = { 1.3333333f, 1.0f, 1.0f, 1.7916667f, 1.2f };
    static const float kHp[5] = { 0.0f, 0.01f, 0.15f, 0.5f, 1.0f }, kSize[3] = { 1.0f, 0.5f, 2.0f };
    int r, st, z, i, k, c;
    for (r = 0; r < 5; ++r)
        for (z = 0; z < 3; ++z)
            for (st = 1; st < HSS_N; ++st)
                for (i = 0; i < 5; ++i) {
                    const HstLook l = Look(st, HBT_STOCK);
                    const Ref R = RefAt(kW[r], kH[r], kS[r], 24.0f, 24.0f, kSize[z], i % 3 - 1, i == 4 ? 1 : 0);
                    const float ch = i == 0 ? 0.0f : i == 4 ? 1.0f : 0.23f * (float)i, soft = (st == HSS_FLAT ? 0.45f : st == HSS_GRUNGE ? 0.3f : 0.9f) * 448.0f / kH[r] / kSize[z];
                    HplIn in;
                    float level = kHp[i], e[4], ox, oy, s, box[4];
                    HplRest(&in, kHp[i], ch), in.size = kSize[z], in.squeeze = kS[r], in.shakeX = i % 3 - 1, in.shakeY = i == 4 ? 1 : 0, in.secs = 3.7f, in.wave = 0.6f, in.hid.pulse = 0;
                    Draw(&l, &in, kW[r], kH[r]);
                    for (k = 0; k < 4; ++k) {
                        const float x = k & 1 ? 32.0f : -32.0f, y = k & 2 ? 32.0f : -32.0f;
                        OK(Has(RC_CQUAD, HSA_BODY, RefX(&R, x), RefY(&R, y)), "body corner %d, style %d %gx%g", k, st, kW[r], kH[r]);
                        OK(Has(RC_CQUAD, HSA_OVER, RefX(&R, x), RefY(&R, y)), "outline corner %d, style %d %gx%g", k, st, kW[r], kH[r]);
                    }
                    if (st == HSS_FLAT && level > 0.0005f) { level = floorf(level / 0.04f + 0.5f) * 0.04f; if (level < 0.04f) level = 0.04f; }
                    if (st != HSS_ABSTRACT && level > 0.0005f) {
                        const int n = st == HSS_GRUNGE ? 4 : 16;
                        for (k = 0; k <= n; ++k) {
                            const float lx = -30.0f + 60.0f * (float)k / (float)n, ys = RefSurf(st, level, 0.18f + 0.6f, 3.7f, lx);
                            OK(Has(RC_CTRI, HSA_FILL, RefX(&R, lx), RefY(&R, fmaxf(ys - soft, -31.5f))), "surface %d, style %d hp %g", k, st, kHp[i]);
                            OK(Has(RC_CTRI, HSA_FILL, RefX(&R, lx), RefY(&R, fminf(ys + soft, 31.5f))), "surface %d lower, style %d hp %g", k, st, kHp[i]);
                            OK(Has(RC_CTRI, HSA_FILL, RefX(&R, lx), RefY(&R, 31.0f)), "liquid bottom %d", k);
                        }
                    } else if (st != HSS_ABSTRACT) OK(Count(RC_CTRI, HSA_FILL) == 0, "liquid drawn at 0 %%, style %d", st);
                    {   // the ring: HudRingSector's fan, its split at the charge, the spark (or the full ring's pulse)
                        const float rc = (45.5f + 0.5f) / cosf(3.14159265f / 96.0f), ang = 2.0f * 3.14159265f * ch;
                        int full = 0, empty = 0;
                        for (k = 0; k < 8; ++k) {
                            const float a = ang * (float)k / 8.0f, u = ang + (2.0f * 3.14159265f - ang) * (float)k / 8.0f;
                            const int nf = (int)ceilf(ch * 96.0f), ne = (int)ceilf((1.0f - ch) * 96.0f);
                            if (ch > 0.0f && nf % 8 == 0) OK(Has(RC_CTRI, HSA_RING, RefX(&R, rc * sinf(a)), RefY(&R, -rc * cosf(a))), "filled links");
                            if (ch < 1.0f && ne % 8 == 0) OK(Has(RC_CTRI, HSA_RING, RefX(&R, rc * sinf(u)), RefY(&R, -rc * cosf(u))), "empty links");
                        }
                        OK(Has(RC_CTRI, HSA_RING, RefX(&R, rc * sinf(ang)), RefY(&R, -rc * cosf(ang))), "the split at %g", ch);
                        OK(Has(RC_CTRI, HSA_RING, RefX(&R, 0.0f), RefY(&R, 0.0f)), "the ring's centre");
                        for (k = 0; k < g_rn; ++k) if (g_r[k].kind == RC_CTRI && g_r[k].cell == HSA_RING) { if (g_r[k].c[0] >> 24 == 255) ++full; else ++empty; }
                        OK(full == (int)ceilf(ch * 96.0f - 1e-4f) && empty == (int)ceilf((1.0f - ch) * 96.0f - 1e-3f), "links %d filled, %d empty at %g", full, empty, ch);
                        if (ch > 0.0f && ch < 1.0f)
                            OK(Has(RC_GLOW, -1, RefX(&R, 40.0f * sinf(ang) - 5.5f), RefY(&R, -40.0f * cosf(ang) - 5.5f)) && Has(RC_GLOW, -1, RefX(&R, 40.0f * sinf(ang) + 5.5f), RefY(&R, -40.0f * cosf(ang) + 5.5f)), "the spark at %g", ch);
                        if (ch >= 1.0f) for (k = 0; k < 64; k += 7) {
                            const float a = 2.0f * 3.14159265f * (float)k / 64.0f;
                            for (c = 0; c < 3; ++c) OK(Has(RC_QUAD, -1, RefX(&R, (32.5f + 7.5f * (float)c) * sinf(a)), RefY(&R, -(32.5f + 7.5f * (float)c) * cosf(a))), "the full ring's pulse");
                        }
                    }
                    if (st == HSS_ABSTRACT) {
                        int live = 0, a, b;
                        for (a = 0; a < 10; ++a) for (b = 0; b < 10; ++b)
                            if (HplPaneLive(b, a) && kHp[i] >= HplPaneThr(b, a)) {
                                const float x = -26.3f + 5.26f * (float)b, y = -26.3f + 5.26f * (float)a;
                                ++live;
                                OK(Has(RC_CTRI, HSA_FILL, RefX(&R, x), RefY(&R, y)) && Has(RC_CTRI, HSA_FILL, RefX(&R, x + 5.26f), RefY(&R, y + 5.26f)), "pane %d %d", b, a);
                            }
                        OK(Count(RC_CTRI, HSA_FILL) == 2 * live, "%d panes, %d triangles", live, Count(RC_CTRI, HSA_FILL));
                        if (i == 4) OK(live >= 60 && live <= 72, "%d live panes", live);
                    }
                    Extent(e), HplPlace(&in, kW[r], kH[r], &ox, &oy, &s, box);
                    OK(e[0] >= box[0] && e[1] >= box[1] && e[2] <= box[2] && e[3] <= box[3], "outside its box: style %d hp %g: %.1f %.1f %.1f %.1f in %.1f %.1f %.1f %.1f", st, kHp[i], e[0], e[1], e[2], e[3], box[0], box[1], box[2], box[3]);
                    in.hid.pulse = 1, in.flash = 0.8f, Draw(&l, &in, kW[r], kH[r]);
                    for (k = 0; k < 4; ++k) OK(Has(RC_CQUAD, HSA_GLOW, RefX(&R, k & 1 ? 40.0f : -40.0f), RefY(&R, k & 2 ? 40.0f : -40.0f)), "glow corner");
                }
    for (r = 0; r < 2; ++r) {                         // Always, Glass: a ring spreading on the liquid; each half of its band cut along her diagonal
        static HplParts P;
        const float cx = 3.0f, cy = 14.0f, u = 0.4f, rr = 1.2f + 11.0f * (1.0f - (1.0f - u) * (1.0f - u)), w = 0.6f + 0.6f * u;
        const Ref R = RefAt(kW[r], kH[r], kS[r], 24.0f, 24.0f, 1.0f, 0, 0);
        const HstLook l = Look(HSS_GLASS, HBT_STOCK);
        HplIn in;
        memset(&P, 0, sizeof P), P.nCirc = 1, P.circ[0].x = cx, P.circ[0].y = cy, P.circ[0].t = u * 1.5f, P.circ[0].life = 1.5f;
        HplRest(&in, 1, 0), in.squeeze = kS[r], in.parts = &P, in.chargeVis = 0.0f, Draw(&l, &in, kW[r], kH[r]);
        for (k = 0; k < 40; ++k) {
            const float g0 = 2.0f * 3.14159265f * (float)k / 40.0f, g1 = 2.0f * 3.14159265f * (float)(k + 1) / 40.0f;
            int j, q, m, cut[2] = { 0, 0 };
            for (j = -1; j <= 1; ++j) OK(Has(RC_CTRI, HSA_FILL, RefX(&R, cx + (rr + w * (float)j) * cosf(g0)), RefY(&R, cy + (rr + w * (float)j) * sinf(g0))), "circle corner %d %d", k, j);
            for (j = 0; j < 2; ++j) {                 // the diagonal: inner half edge - next crest, outer half crest - next edge
                const float ra = j ? rr : rr - w, rb = j ? rr + w : rr, ax = RefX(&R, cx + ra * cosf(g0)), ay = RefY(&R, cy + ra * sinf(g0)), bx = RefX(&R, cx + rb * cosf(g1)), by = RefY(&R, cy + rb * sinf(g1));
                for (q = 0; q < g_rn; ++q) {
                    int ha = 0, hb = 0;
                    if (g_r[q].kind != RC_CTRI) continue;
                    for (m = 0; m < 3; ++m) ha |= fabsf(g_r[q].x[m] - ax) + fabsf(g_r[q].y[m] - ay) < 0.02f, hb |= fabsf(g_r[q].x[m] - bx) + fabsf(g_r[q].y[m] - by) < 0.02f;
                    cut[j] += ha && hb;
                }
                OK(cut[j] == 2, "circle %d half %d: %d triangles on her diagonal", k, j, cut[j]);
            }
        }
    }
    // HUD Width: her plus reads the export's S / B inside the HUD call (hudbox_sim.h); ours takes S and the shift D = 256 (B - 1)
    for (i = 0; i < 3; ++i) {
        const float S = 1.7916667f, B = i == 0 ? 1.0f : i == 1 ? 4.0f / 3.0f : S;
        const Ref R = RefAt(3440, 1440, S / B, 24.0f, 24.0f, 1.0f, 0, 0);
        const HstLook l = Look(HSS_GLASS, HBT_STOCK);
        HplIn in;
        HplRest(&in, 1, 0), in.squeeze = S, in.shift = 256.0f * (B - 1.0f), Draw(&l, &in, 3440, 1440);
        OK(Has(RC_CQUAD, HSA_BODY, RefX(&R, -32), RefY(&R, -32)) && Has(RC_CQUAD, HSA_BODY, RefX(&R, 32), RefY(&R, 32)), "HUD Width %d", i);
    }
}
static void Drip(void)                                // Glass: the stream's corners and the drops' size, against HudDrip
{
    static HplState S;
    int f, i, j, rows = 0, blobs = 0;
    memset(&S, 0, sizeof S);
    for (f = 0; f < 900; ++f) {
        const HstLook l = Look(HSS_GLASS, HBT_STOCK);
        const Ref R = RefAt(2560, 1440, 1.0f, 24.0f, 24.0f, 1.0f, 0, 0);
        const float soft = 0.9f * 448.0f / 1440.0f;
        HplTick k;
        HplIn in;
        memset(&k, 0, sizeof k), k.dt = 1.0f / 60.0f, k.maxHp = 100.0f, k.style = HSS_GLASS, k.regenMode = HPL_REGEN_ON, k.regenOn = f > 30 && f < 700, k.health = 0.3f;
        HplStep(&S, &k);
        if (f % 5) continue;
        HplRest(&in, 1, 0), HplTake(&in, &S), Draw(&l, &in, 2560, 1440);
        for (i = 0; i < S.p.nSeg; ++i) {
            const HplSeg *g = &S.p.seg[i];
            const float sd = RefSurf(HSS_GLASS, S.level, 0.18f + S.wave + 0.20f * S.p.flow, S.t, 1.6f) + 26.3f, bot = g->bot < sd ? g->bot : sd, wf = 0.45f + 0.55f * S.p.flow;
            for (j = 0; j < 2; ++j) {
                const float s = j ? bot : g->top, cx = 1.6f + 0.30f * sinf(s * 0.45f - S.t * 7.0f) * HplSmooth(0.0f, 14.0f, s);
                float hw = 0.70f * wf * (1.0f - 0.35f * HplSmooth(0.0f, 30.0f, s)) * (1.0f + 0.26f * sinf(s * 0.7f - S.t * 38.0f));
                hw *= j ? (g->landed ? 1.15f : 0.55f) : (g->attached ? 1.45f : 0.35f);
                if (bot - g->top < 0.05f) continue;
                OK(Has(RC_QUAD, -1, RefX(&R, cx - hw - soft), RefY(&R, -26.3f + s)) && Has(RC_QUAD, -1, RefX(&R, cx + hw + soft), RefY(&R, -26.3f + s)), "stream end %d, frame %d", j, f); ++rows;
            }
        }
        for (i = 0; i < S.p.nDrop; ++i) {              // her sprite is a circle of radius 1 in a cell of 1.15: the ellipse r x (r stretched)
            const HplDrop *d = &S.p.drop[i];
            const float cx = 1.6f + 0.30f * sinf(d->s * 0.45f - S.t * 7.0f) * HplSmooth(0.0f, 14.0f, d->s), st = 1.0f + (d->v / 90.0f < 0.5f ? d->v / 90.0f : 0.5f), u = 1440.0f / 448.0f;
            OK(Has(RC_QUAD, -1, RefX(&R, cx + d->r) + 0.5f, RefY(&R, -26.3f + d->s)) || d->r * u < 1.1f, "drop's side, frame %d", f);
            OK(Has(RC_QUAD, -1, RefX(&R, cx), RefY(&R, -26.3f + d->s + d->r * st) + 0.5f) || d->r * u < 1.1f, "drop's lower end, frame %d", f); ++blobs;
        }
    }
    OK(rows > 100 && blobs > 5, "%d stream ends, %d drops seen", rows, blobs);
}
static void Curse(void)                               // CrRingDraw at CrFrame's place
{
    static const float kV[4] = { 0.1f, 0.4f, 0.8f, 1.0f }, kSize[2] = { 100.0f, 150.0f };
    int i, z, k, r;
    for (r = 0; r < 2; ++r) for (z = 0; z < 2; ++z) for (i = 0; i < 4; ++i) {
        const float w = r ? 2560.0f : 1280.0f, h = r ? 1440.0f : 720.0f, S = 1.3333333f, sy = h / 448.0f, px = fmaxf(h / 1080.0f, 1.0f), Z = kSize[z] / 100.0f;
        const float cx = 0.5f * w + (452.0f - 256.0f) * w / (512.0f * S), cy = 42.0f * sy, A0 = -2.3561945f, SPAN = 4.712389f, r1 = 17.0f * Z * sy, r0 = r1 - 3.6f * Z * sy;
        const HstLook l = Look(HSS_GLASS, HBT_STOCK);
        HplIn in;
        HplRest(&in, 1, 0), in.alpha = 0.0f, in.squeeze = S, in.curseOn = 1, in.curse = kV[i], in.curseStage = i, in.hid.curseSize = kSize[z], in.cursePulse = 0.5f, in.cursePulseUp = 1;
        Draw(&l, &in, w, h);
        for (k = 0; k < 3; ++k) {
            const float a = A0 + SPAN * (k == 0 ? 0.0f : k == 1 ? kV[i] : 1.0f);
            OK(Has(RC_QUAD, -1, cx + r1 * sinf(a), cy - r1 * cosf(a)) && Has(RC_QUAD, -1, cx + r0 * sinf(a), cy - r0 * cosf(a)), "band end %d at %g", k, kV[i]);
        }
        for (k = 0; k < 2; ++k) {                     // the thorns: tip and both feet
            const float g = A0 + SPAN * in.curseTh[k], sn = sinf(g), cs = -cosf(g), L = Z * 4.2f * px + 0.10f * r1, base = r1 + 0.5f * px, wv = Z * 1.6f * px + 0.04f * r1;
            OK(Has(RC_TRI, -1, cx + sn * (base + L), cy + cs * (base + L)) && Has(RC_TRI, -1, cx + sn * base - cs * wv, cy + cs * base + sn * wv) && Has(RC_TRI, -1, cx + sn * base + cs * wv, cy + cs * base - sn * wv), "thorn %d", k);
        }
        OK(Has(RC_QUAD, -1, cx, cy + (r1 + (2.0f + 8.0f) * Z * px)), "the crossing's ring");   // (from its first corner, straight down: the segment count may be odd)
    }
}
static void Boxes(void)                               // HplSample at rest: inside its box without any clip; also the cells' limits in motion
{
    static const float kHp[5] = { 0.0f, 0.01f, 0.15f, 0.5f, 1.0f };
    static HplState S;
    int st, v, i, c, f, cu;
    for (st = 1; st < HSS_N; ++st) for (v = 0; v < HBT_N; ++v) for (i = 0; i < 5; ++i) for (c = 0; c < 2; ++c) for (cu = 0; cu < 2; ++cu) {
        const HstLook l = Look(st, v);
        HplIn in;
        float e[4];
        HplRest(&in, kHp[i], (float)c), in.secs = 0.4f, in.curseOn = cu, in.curse = 1.0f, in.curseStage = 3, in.curseTag = "PLAYER", in.curseName = "POSSESSED", in.curseLabelA = 1.0f, in.cursePulse = 0.001f;
        memset(&g_b, 0, sizeof g_b), g_b.w = g_b.cx1 = 1280, g_b.h = g_b.cy1 = 720, g_b.px = 1.0f, g_rn = 0;
        HplSample(&g_b, &l, 300, 100, 300 + (cu ? 260.0f : 150.0f), 250, &in), Extent(e);
        OK(g_rn > 10 && e[0] >= 300 && e[1] >= 100 && e[2] <= (cu ? 560 : 450) && e[3] <= 250, "sample style %d vision %d hp %g charge %d curse %d: %.1f %.1f %.1f %.1f", st, v, kHp[i], c, cu, e[0], e[1], e[2], e[3]);
        OK(g_b.cx0 == 0 && g_b.cy0 == 0 && g_b.cx1 == 1280 && g_b.cy1 == 720, "the caller's clip came back");
    }
    g_over = 0.0f;
    for (st = 1; st < HSS_N; ++st) for (v = 0; v < HBT_N; ++v)
        for (memset(&S, 0, sizeof S), f = 0; f < 700; ++f) {
            const HstLook l = Look(st, v);
            HplTick k;
            HplIn in;
            memset(&k, 0, sizeof k), k.dt = 1.0f / 60.0f, k.maxHp = 100.0f, k.style = st, k.regenMode = 1 + (f > 350), k.regenOn = f > 200 && f < 300, k.health = f < 60 ? 1.0f : f < 120 ? 0.3f : f < 400 ? 0.02f : f < 500 ? 0.97f : f < 600 ? 1.0f : 0.0f;
            HplStep(&S, &k);
            if (f % 3) continue;
            HplRest(&in, 1, 0), HplTake(&in, &S), Draw(&l, &in, f & 1 ? 640.0f : 1920.0f, f & 1 ? 480.0f : 1080.0f);
        }
    OK(g_over <= 1.2f, "a corner %.2f units over its cell's edge", g_over);   // (Abstract's turned pane corners: nothing is painted there)
    OK(HstCellOf(0, HSA_FILL, 0).rng == 32.0f, "cell");
}
static void Step(void)                                // the state after her own HudStep played the same 16 s (staging\v386in\scratch_U3 pe_ref.cpp)
{
    static const struct { int style, always, frame; float v[15]; int counts; } kPe[] = {
        { 1, 0, 196, { 0.2145908f, 2.2f, 3.283331f, 0.3333332f, 0, 0, 1, 0, 1, 0, 0, 0.4509165f, 0, 0.666667f, 0 }, 0 },
        { 1, 0, 399, { 0.2300014f, 0.7093445f, 6.666699f, 0, 0, 0.3666667f, 1, 0, 1, 1, 1, 0.2300014f, 0, 0, 0 }, 212 },
        { 2, 0, 126, { 0.7042405f, 2.2f, 2.116665f, 0.7499999f, 0, 1, 1, 0.7407409f, 1, 0, 0, 0.8005233f, 0, 0.8750001f, 0 }, 31000 },
        { 3, 0, 196, { 0.2145908f, 2.2f, 3.283331f, 0.3333332f, 0, 0, 1, 0, 1, 0, 0, 0.4509165f, 0, 0.666667f, 0 }, 0 },
        { 4, 0, 126, { 0.7042405f, 2.2f, 2.116665f, 0.7499999f, 0, 1, 1, 0.7407409f, 1, 0, 0, 0.8005233f, 0, 0.8750001f, 0 }, 0 },
        { 1, 1, 700, { 0.5090008f, 1.894672f, 11.68333f, 0, 0, 0, 1, 0, 0, 1, 1, 0.6465504f, 0, 0.166667f, 1 }, 200201 },
    };
    static HplState S;
    int i, f, j;
    for (i = 0; i < (int)(sizeof kPe / sizeof kPe[0]); ++i) {
        memset(&S, 0, sizeof S);
        for (f = 0; f <= kPe[i].frame; ++f) {
            const float t = (float)f / 60.0f;
            HplTick k;
            k.health = t > 14.5f ? 1.0f : t > 13.0f ? 0.0f : t > 11.0f ? 0.50f : t > 9.0f ? 0.90f : t > 4.5f ? 0.12f + 0.06f * (t - 4.5f) : t > 3.0f ? 0.12f : t > 2.0f ? 0.45f : t > 1.0f ? 0.80f : 1.0f;
            k.charge = t > 0.5f && t < 3.0f ? fminf((t - 0.5f) / 1.5f, 1.0f) : t > 6.0f && t < 7.0f ? (t - 6.0f) * 0.6f : 0.0f;
            k.regenOn = t > 4.5f && t < 9.0f, k.dt = 1.0f / 60.0f, k.maxHp = 100.0f, k.style = kPe[i].style, k.chargeMode = kPe[i].always, k.regenMode = 1 + kPe[i].always;
            HplStep(&S, &k);
        }
        {
            const float v[15] = { S.level, S.wave, S.t, S.flash, S.heal, S.charge, S.cfade, S.full, S.ringVis, S.p.flow, S.p.bead, S.ghost, S.regenVis, S.heat, S.ambient };
            for (j = 0; j < 15; ++j) OK(fabsf(v[j] - kPe[i].v[j]) < 1e-4f, "step %d value %d: %.6g, hers %.6g", i, j, v[j], kPe[i].v[j]);
            j = S.p.nSeg + 10 * S.p.nDrop + 100 * S.p.nRip + 1000 * S.p.nEmb + 100000 * S.p.nCirc;
            OK(j == kPe[i].counts, "step %d parts %d, hers %d", i, j, kPe[i].counts);
        }
    }
    {   // the rows: Charge Ring Off and Charging, Regen Off
        HplTick k;
        HplIn in;
        const HstLook l = Look(HSS_GLASS, HBT_STOCK);
        memset(&S, 0, sizeof S), memset(&k, 0, sizeof k), k.dt = 1.0f / 60.0f, k.maxHp = 100.0f, k.style = HSS_GLASS, k.health = 0.5f, k.charge = 1.0f, k.chargeMode = HPL_CHARGE_OFF, k.regenOn = 1;
        for (f = 0; f < 200; ++f) HplStep(&S, &k);
        HplRest(&in, 1, 0), HplTake(&in, &S), Draw(&l, &in, 1280, 720);
        OK(Count(RC_CTRI, HSA_RING) == 0 && S.ringVis == 0.0f, "Charge Ring Off draws no ring");
        OK(S.p.nSeg == 0 && S.p.nDrop == 0 && S.regenAny == 0.0f, "Regen Off: nothing falls");
        k.chargeMode = HPL_CHARGE_CHARGING;
        for (f = 0; f < 60; ++f) HplStep(&S, &k);
        OK(S.ringVis == 1.0f, "Charging: shown while charging");
        k.charge = 0.0f;
        for (f = 0; f < 120; ++f) HplStep(&S, &k);
        OK(S.ringVis == 0.0f, "Charging: gone after");
        k.health = sqrtf(-1.0f), k.dt = sqrtf(-1.0f), k.charge = sqrtf(-1.0f), k.maxHp = 0.0f, HplStep(&S, &k);
        OK(S.level == S.level && S.t == S.t && S.charge == S.charge, "a NaN never gets into the state");
    }
}
int main(void)
{
    Geometry(), Drip(), Curse(), Boxes(), Step();
    printf("hudplus (recorder): %d checks, %d failed; largest difference to Playable Eileen's corners %.4f px\n", g_n, g_bad, g_worst);
    return g_bad != 0;
}

#else
// ================================================================ over the real module
#include "hudstyle_sim.h"
#include "hudplus_sim.h"
#include "hudplus_raster.h"
static HstVtx g_v[HST_VTX_HUD + 6];
static HstBatch g_b;
static HstLook Look(int style, int vision)
{
    HstPick p;
    HstLook l;
    p.style = style, p.colMain = HSC_RED, p.colLine = p.colRing = HSC_SILVER, p.opacity = 1.0f, p.bright = 0.70f;
    HstLookMake(&l, &p, vision, 1.35f), l.cells = 1;
    return l;
}
static int Clean(void) { int i; for (i = 0; i < g_b.n; ++i) if (!HstFin(g_b.v[i].x) || !HstFin(g_b.v[i].y) || !HstFin(g_b.v[i].u) || !HstFin(g_b.v[i].v) || fabsf(g_b.v[i].x) > 1e5f) return 0; return g_b.n % 3 == 0; }
static void Budget(void)
{
    static HplState S, T;
    int st, v, f, always, peak = 0, all = 0, seg = 0;
    for (st = 1; st < HSS_N; ++st) for (v = 0; v < HBT_N; ++v) for (always = 0; always < 2; ++always)
        for (memset(&S, 0, sizeof S), f = 0; f < 900; ++f) {
            const HstLook l = Look(st, v);
            HplTick k;
            HplIn in, keep;
            int i, n;
            memset(&k, 0, sizeof k), k.dt = 1.0f / 60.0f, k.maxHp = 100.0f, k.style = st, k.regenMode = 1 + always, k.regenOn = f > 300 && f < 600, k.charge = f % 300 > 100 ? 1.0f : 0.4f;
            k.health = f < 60 ? 1.0f : f < 120 ? 0.6f : f < 300 ? 0.15f : f < 600 ? 0.15f + (float)(f - 300) * 0.002f : f < 700 ? 1.0f : f < 800 ? 0.01f : 0.0f;
            HplStep(&S, &k);
            if (f % 4) continue;
            HplRest(&in, 1, 0), HplTake(&in, &S), in.size = 2.0f, in.squeeze = 1.3333333f;
            keep = in, T = S;
            HstBegin(&g_b, g_v, HST_VTX_HUD, 2560, 1440), HplDraw(&g_b, &l, &in);
            n = g_b.n;
            if (n > peak) peak = n;
            in.curseOn = 1, in.curse = 1.0f, in.curseStage = 3, in.cursePulse = 0.5f, in.hid.curseSize = 200.0f, in.curseTag = "PLAYER", in.curseName = "POSSESSED", in.curseLabelA = 1.0f;
            HstBegin(&g_b, g_v, HST_VTX_HUD, 2560, 1440), HplDraw(&g_b, &l, &in);
            if (g_b.n > all) all = g_b.n;
            if (g_b.nseg > seg) seg = g_b.nseg;
            OK(Clean() && !g_b.lost, "style %d vision %d frame %d: %d vertices, %d lost", st, v, f, g_b.n, g_b.lost);
            OK(!memcmp(&S, &T, sizeof S), "drawing changed the state");
            // the sample in motion: glass falls and sparks fly, still nothing leaves the box
            in.hid.curseSize = 100.0f, HstBegin(&g_b, g_v, HST_VTX_HUD, 1280, 720), HplSample(&g_b, &l, 200, 60, 480, 230, &in);
            for (i = 0; i < g_b.n; ++i) if (g_v[i].x < 199.5f - 0.01f || g_v[i].x > 479.5f + 0.01f || g_v[i].y < 59.5f - 0.01f || g_v[i].y > 229.5f + 0.01f) break;
            OK(i == g_b.n && Clean(), "sample left its box: style %d vision %d frame %d", st, v, f);
            OK(keep.shown == in.shown, "input changed");
        }
    OK(peak <= 6144, "the plus needs %d vertices (budget 6144)", peak);
    OK(all <= HST_VTX_HUD, "with the curse ring %d", all);
    printf("peak: the plus %d vertices of 6144, with the curse ring %d of %d, %d segment(s)\n", peak, all, HST_VTX_HUD, seg);
}
static void Broken(void)                              // any one number of the input broken
{
    static const float kBad[4] = { 0.0f, 1e30f, -1e30f, -1.0f };
    const size_t n = sizeof(HplIn) / 4;
    static HplState S;
    HplTick k;
    size_t i;
    int j, st, f;
    for (st = 1; st < HSS_N; ++st) {
        const HstLook l = Look(st, st == 2 ? HBT_SPIRIT : HBT_STOCK);
        memset(&S, 0, sizeof S), memset(&k, 0, sizeof k), k.dt = 1.0f / 60.0f, k.maxHp = 100.0f, k.style = st, k.regenMode = 2, k.health = 0.6f;
        for (f = 0; f < 200; ++f) HplStep(&S, &k);
        for (i = 0; i < n; ++i)
            for (j = 0; j < 5; ++j) {
                HplIn in;
                const float q = j == 4 ? sqrtf(-1.0f) : kBad[j];
                HplRest(&in, 1, 0), HplTake(&in, &S), in.curseOn = 1, in.curse = 0.5f, in.curseStage = 1, in.flash = 0.5f, in.cursePulse = 0.5f;
                if ((char *)&in + i * 4 == (char *)&in.parts || (char *)&in + i * 4 == (char *)&in.curseTag || (char *)&in + i * 4 == (char *)&in.curseName) continue;
                memcpy((char *)&in + i * 4, &q, 4);
                HstBegin(&g_b, g_v, HST_VTX_HUD, 1280, 720), HplDraw(&g_b, &l, &in), HplSample(&g_b, &l, 100, 100, 300, 250, &in);
                OK(Clean(), "word %d of the input broken (%g), style %d", (int)i, q, st);
            }
    }
    {
        const HstLook l = Look(HSS_GLASS, HBT_STOCK);
        HplIn in;
        HstLook p = l;
        int i;
        HplRest(&in, 1, 0), in.alpha = 0.0f, HstBegin(&g_b, g_v, HST_VTX_HUD, 1280, 720), HplDraw(&g_b, &l, &in); OK(g_b.n == 0, "faded out: nothing");
        in.alpha = 1.0f, HstBegin(&g_b, g_v, HST_VTX_HUD, 32, 32), HplDraw(&g_b, &l, &in); OK(g_b.n == 0, "a tiny screen: nothing");
        HstBegin(&g_b, g_v, HST_VTX_HUD, 1280, 720), HplSample(&g_b, &l, 10, 10, 12, 12, &in); OK(g_b.n == 0, "a tiny box: nothing");
        for (i = 0; i < (HSS_N - 1) * HBT_N * 2; ++i) {    // the atlas is not there yet: the spark, the glow, the curse ring must not ask for it
            int k;
            p = Look(1 + i % (HSS_N - 1), i / (HSS_N - 1) % HBT_N), p.cells = 0;
            HplRest(&in, 0.1f, 0.4f), in.flash = 0.5f, in.lost = 0.4f, in.secs = 0.9f, in.curseOn = 1, in.curse = 0.9f, in.curseStage = 3, in.cursePulse = 0.5f, in.curseTag = "PLAYER", in.curseName = "CURSED", in.curseLabelA = 1.0f;
            HstBegin(&g_b, g_v, HST_VTX_HUD, 1280, 720);
            if (i >= (HSS_N - 1) * HBT_N) HplSample(&g_b, &p, 100, 100, 400, 260, &in); else HplDraw(&g_b, &p, &in);
            for (k = 0; k + 2 < g_b.n && g_v[k].u == g_v[k + 1].u && g_v[k].v == g_v[k + 1].v && g_v[k].u == g_v[k + 2].u && g_v[k].v == g_v[k + 2].v; k += 3) {}
            OK(g_b.n > 30 && k >= g_b.n, "without the atlas something asks for a cell: style %d vision %d", p.style, p.vision);
        }
        HplRest(&in, 1, 0);
        HstBegin(&g_b, g_v, 300, 1280, 720), HplDraw(&g_b, &l, &in); OK(g_b.n <= 300 && g_b.lost > 0, "a full buffer drops and counts");
    }
}
// The health read back from the picture: the row where the brightness of the arm (its middle 12 units) changes most, against the level
static void Bright(void)                              // the liquid follows [HUD] Brightness (HstLook.bright) where the look dims, and only there
{
    static RTex T;
    RImg im;
    int st, i;
    im.w = im.h = 330, im.p = (float *)malloc(330 * 330 * 12);
    for (st = 1; st < HSS_N; ++st) {
        float sum[2], want;
        RAtlas(&T, st);
        for (i = 0; i < 2; ++i) {
            HstPick p;
            HstLook l;
            HplIn in;
            float ox, oy, s;
            int x, y, n = 0;
            p.style = st, p.colMain = HSC_RED, p.colLine = p.colRing = HSC_SILVER, p.opacity = 1.0f, p.bright = i ? 0.35f : 0.70f;
            HstLookMake(&l, &p, HBT_STOCK, 0.0f), l.cells = 1;
            HplRest(&in, 1.0f, 0.0f), in.hid.x = in.hid.y = 6.0f, in.hid.pulse = 0, HplPlace(&in, 1920, 1440, &ox, &oy, &s, NULL);
            for (x = 0; x < 330 * 330 * 3; ++x) im.p[x] = 0.0f;
            HstBegin(&g_b, g_v, HST_VTX_HUD, 1920, 1440), HplDraw(&g_b, &l, &in), RDraw(&im, &g_b, &T, l.grey, 0, 0);
            for (sum[i] = 0.0f, y = (int)(oy + 6 * s); y < (int)(oy + 20 * s); ++y) for (x = (int)(ox - 5 * s); x < (int)(ox + 5 * s); ++x) sum[i] += im.p[(y * 330 + x) * 3], ++n;
            sum[i] /= (float)n;
        }
        want = st == HSS_GLASS || st == HSS_FLAT ? 0.5f : 1.0f;
        printf("brightness 70 -> 35 %%, style %d: red %.3f -> %.3f (%.2f)\n", st, sum[0], sum[1], sum[1] / sum[0]);
        OK(fabsf(sum[1] / sum[0] - want) < 0.12f, "style %d: brightness halved gives %.2f of the liquid's light", st, sum[1] / sum[0]);
    }
    free(im.p);
}
static void ByShape(void)
{
    static const int kV[6] = { HBT_MONO, HBT_IR, HBT_NV, HBT_SPIRIT, HBT_THERMAL, HBT_SKETCH };
    static const float kHp[6] = { 0.15f, 0.25f, 0.40f, 0.60f, 0.75f, 0.88f };
    static RTex T[HSS_N];
    RImg im;
    int st, v, i;
    float worstC = 1e9f, worstE = 0.0f;
    im.w = im.h = 330, im.p = (float *)malloc(330 * 330 * 12);
    for (st = 1; st < HSS_N; ++st) {
        RAtlas(&T[st], st);
        for (v = 0; v < 6; ++v)
            for (i = 0; i < 6; ++i) {
                const HstLook l = Look(st, kV[v]);
                HplIn in;
                float ox, oy, s, row[330], best = 0.0f, up = 0.0f, dn = 0.0f, want, c, level = kHp[i];
                int x, y, at = 0, nu = 0, nd = 0;
                HplRest(&in, kHp[i], 0.0f), in.hid.x = in.hid.y = 6.0f, in.hid.pulse = 0, in.secs = 0.3f;
                HplPlace(&in, 1920, 1440, &ox, &oy, &s, NULL);
                for (x = 0; x < 330 * 330 * 3; ++x) im.p[x] = kV[v] == HBT_SKETCH ? 0.80f : 0.22f;
                HstBegin(&g_b, g_v, HST_VTX_HUD, 1920, 1440), HplDraw(&g_b, &l, &in), RDraw(&im, &g_b, &T[st], l.grey, 0, 0);
                for (y = 0; y < 330; ++y) for (row[y] = 0.0f, x = (int)(ox - 6 * s); x < (int)(ox + 6 * s); ++x) { const float *q = im.p + (y * 330 + x) * 3; row[y] += (0.299f * q[0] + 0.587f * q[1] + 0.114f * q[2]) / (12.0f * s); }
                for (y = (int)(oy - 24.0f * s); y < (int)(oy + 24.0f * s); ++y) {   // means of 3 units on both sides
                    float a = 0.0f, d = 0.0f;
                    int k;
                    const int m = (int)(3.0f * s);
                    for (k = 1; k <= m; ++k) a += row[y - k] / (float)m, d += row[y + k] / (float)m;
                    if (fabsf(a - d) > best) best = fabsf(a - d), at = y;
                }
                if (st == HSS_FLAT) level = floorf(level / 0.04f + 0.5f) * 0.04f;
                want = oy + s * (27.7f - 55.4f * level);
                for (y = (int)(want - 5 * s); y < (int)(want - 2 * s); ++y) up += row[y], ++nu;
                for (y = (int)(want + 2 * s); y < (int)(want + 5 * s); ++y) dn += row[y], ++nd;
                up /= (float)nu, dn /= (float)nd, c = up > dn ? (up + 0.05f) / (dn + 0.05f) : (dn + 0.05f) / (up + 0.05f);
                if (c < worstC) worstC = c;
                if (fabsf((float)at - want) / s > worstE) worstE = fabsf((float)at - want) / s;
                OK(c >= 1.35f, "%s vision %d at %g: the filled part is only %.2f : 1", st == 1 ? "Glass" : st == 2 ? "Grunge" : st == 3 ? "Abstract" : "Flat", kV[v], kHp[i], c);
                OK(fabsf((float)at - want) <= (st == HSS_ABSTRACT ? 4.2f : 2.2f) * s, "style %d vision %d: %g reads as a level %.1f units off", st, kV[v], kHp[i], ((float)at - want) / s);
            }
    }
    printf("health read back from the picture under 6 visions: worst %.1f units off, weakest step %.2f : 1\n", worstE, worstC);
}
int main(void)
{
    Budget(), Broken(), Bright(), ByShape();
    printf("hudplus (real module): %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
#endif
