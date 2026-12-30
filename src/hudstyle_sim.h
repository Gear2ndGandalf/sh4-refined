// ================================================================ v3.86 U1: the shared style module, the pure part
// The HUD (v3.86) and the floating menu (v3.87) draw with this: looks, shapes, text layout, widgets, icons and the texels of
// the atlas. No game, no Direct3D, no clock, no ini, no changing static. The contract is hudstyle_api.h; hudstyle.inc is the
// device part. Tests: test\hudstyle_test.c (build_hudstyle_test.cmd); pictures: test\hudstyle_dump.c + tools\hudstyle_render.py.
//
// Units are back-buffer pixels. A vertex is written at x - 0.5 (Direct3D 8's pixel centres). Every filled shape fades out over
// ONE real pixel centred on its edge: an edge on a whole pixel comes out perfectly sharp, any other edge smooth.
// What the device part must do (hudstyle.inc):
//   HST_ATLAS  draws texture x vertex colour; with HstLook.grey = luma(texel) x vertex colour, alpha as before. seg.grey is only
//              meant for HST_USER. Without the atlas: no texture (vertex colour alone); callers then skip HstGlow / HstIcon /
//              HstCell* (every widget here does it by HstLook.cells).
//   HST_FONT   a 1024 x 1024 sheet: glyph i in cell (i % 16, i / 16) of HST_FT_CW x HST_FT_CH texels (the .sh4font sheet's 104 x 136
//              cell at half size), white premultiplied by coverage, and a white block at HST_FT_WX / WY: HstFontRow writes it.
//   filters linear, mips linear (all levels by a 2 x 2 box of the premultiplied texels), address clamp, ONE / INVSRCALPHA.
// The plus, the chain ring, the drop and the three art styles are Playable Eileen's own bake (SH4EileenWeapons.cpp v1.30.0, HudBake*,
// HudSt2*, HudSt3*: the user's own code), ported to C with every number kept: HstBakeTexel(k) gives the same texels as its HudBakeTexel(k).
#ifndef HUDSTYLE_SIM_H
#define HUDSTYLE_SIM_H
#include <math.h>
#include <float.h>
#include <string.h>
#include "hudstyle_api.h"
#include "hudbars_sim.h"  // kHbGlyph, HbGlyphOf (the stroke font of PLAYER / EILEEN / CLEAR)

#define HST_AW 1024                                   // the atlas, square
#define HST_FT_W 1024                                 // the font sheet, square
#define HST_FT_CW 52                                  // a glyph cell: 26 x 34 layout units, 2 texels a unit
#define HST_FT_CH 68
#define HST_FT_WX 960                                 // the font sheet's white block, 64 x 64
#define HST_FT_WY 0
#define HST_FT_MIN_H 12.0f                            // below this line height (pixels) text uses the 5 x 7 pixel font
#define HST_FT_SPACE (-0.5f)                           // letter spacing in layout units (the game's own menus use 2.5: too loose for rows)
#define HST_PI 3.14159265f

// ---------------------------------------------------------------- 0. small things
typedef struct { float r, g, b, a; } HstPm;           // a premultiplied colour, 0..1
static int HstFin(float v) { return v == v && v < FLT_MAX && v > -FLT_MAX; }
static float HstClampF(float v, float a, float b) { return v > a ? (v < b ? v : b) : a; }  // (NaN -> a)
static float HstSat(float v) { return v > 0.0f ? (v < 1.0f ? v : 1.0f) : 0.0f; }
static float HstMaxF(float a, float b) { return a > b ? a : b; }
static float HstMinF(float a, float b) { return a < b ? a : b; }
static float HstRound(float v) { return floorf(v + 0.5f); }
static float HstCov(float d, float w) { return HstClampF(0.5f - d / w, 0.0f, 1.0f); }
static HstPm HstPm4(float r, float g, float b, float a) { HstPm o; o.r = r, o.g = g, o.b = b, o.a = a; return o; }
static HstPm HstRgba(float r, float g, float b, float a) { return HstPm4(r * a, g * a, b * a, a); }
static unsigned HstHash(unsigned a)                   // (hbdraw_sim.h HbdHash's mix)
{
    a ^= a >> 16, a *= 0x7FEB352Du, a ^= a >> 15, a *= 0x846CA68Bu;
    return a ^ a >> 16;
}
static float HstRnd(unsigned a) { return (float)(HstHash(a) & 0xFFFFFFu) / 16777216.0f; }
static HstCol HstColScale(HstCol c, float k)          // a finished colour x k (all four channels)
{
    unsigned o = 0;
    int sh;
    if (k >= 1.0f) return c;
    if (!(k > 0.0f)) return 0;
    for (sh = 0; sh < 32; sh += 8) o |= (unsigned)((float)(c >> sh & 0xFF) * k + 0.5f) << sh;
    return o;
}
static HstCol HstColLerp(HstCol a, HstCol b, float t)
{
    unsigned o = 0;
    int sh;
    if (a == b || !(t > 0.0f)) return a;
    if (t >= 1.0f) return b;
    for (sh = 0; sh < 32; sh += 8) {
        const float p = (float)(a >> sh & 0xFF), q = (float)(b >> sh & 0xFF);
        o |= (unsigned)(p + (q - p) * t + 0.5f) << sh;
    }
    return o;
}

// ---------------------------------------------------------------- 1. the batch
static void HstClipOff(HstBatch *b) { b->cx0 = b->cy0 = 0.0f, b->cx1 = b->w, b->cy1 = b->h; }
static void HstBegin(HstBatch *b, HstVtx *mem, int max, float w, float h)
{
    b->v = mem, b->n = 0, b->max = mem && max > 0 ? max - max % 3 : 0;
    b->nseg = 0, b->lost = 0;
    b->w = HstFin(w) && w > 0.0f ? w : 0.0f, b->h = HstFin(h) && h > 0.0f ? h : 0.0f;
    b->px = HstMaxF(1.0f, b->h / 1080.0f);
    HstClipOff(b);
}
static void HstClip(HstBatch *b, float x0, float y0, float x1, float y1)  // (never larger than the screen; NaN: nothing is drawn)
{
    b->cx0 = HstClampF(x0, 0.0f, b->w), b->cy0 = HstClampF(y0, 0.0f, b->h);
    b->cx1 = HstClampF(x1, 0.0f, b->w), b->cy1 = HstClampF(y1, 0.0f, b->h);
}
enum { HST_PLAIN = -1 };                              // no texture wanted: the white texel of whichever of ours is bound already
// The segment the next triangle goes into, or -1 (table full). Only called when the triangle fits, so no segment is ever empty.
static int HstSegUse(HstBatch *b, int tex, void *user, int grey)
{
    HstSeg *s = b->nseg > 0 ? &b->seg[b->nseg - 1] : NULL;
    if (tex == HST_PLAIN) {
        if (s && s->tex != HST_USER) return s->tex;
        tex = HST_ATLAS, user = NULL, grey = 0;
    }
    if (s && s->tex == tex && s->user == user && s->grey == grey) return tex;
    if (b->nseg >= HST_SEG_MAX) return -1;
    s = &b->seg[b->nseg++];
    s->tex = tex, s->first = b->n, s->user = user, s->grey = grey;
    return tex;
}
typedef struct { float x, y, u, v, c[4]; } HstP;      // a corner while it is cut
static void HstP3(HstBatch *b, int tex, void *user, int grey, const HstP *p0, const HstP *p1, const HstP *p2)
{
    const HstP *p[3];
    HstVtx *o;
    int i, k, t;
    if (b->n + 3 > b->max || (t = HstSegUse(b, tex, user, grey)) < 0) { ++b->lost; return; }
    p[0] = p0, p[1] = p1, p[2] = p2;
    o = b->v + b->n;
    b->n += 3;
    for (i = 0; i < 3; ++i, ++o) {
        o->x = p[i]->x - 0.5f, o->y = p[i]->y - 0.5f, o->z = 0.0f, o->rhw = 1.0f;
        for (o->c = 0, k = 0; k < 4; ++k) o->c |= (unsigned)(HstClampF(p[i]->c[k], 0.0f, 255.0f) + 0.5f) << 8 * k;
        if (tex != HST_PLAIN) o->u = p[i]->u, o->v = p[i]->v;
        else if (t == HST_FONT) o->u = (HST_FT_WX + 32.0f) / HST_FT_W, o->v = (HST_FT_WY + 32.0f) / HST_FT_W;
        else o->u = o->v = 16.0f / HST_AW;
    }
}
static int HstCut(const HstP *in, int n, HstP *out, int axis, float lim, int keepAbove)  // one edge of the clip rectangle
{
    int i, k, m = 0;
    for (i = 0; i < n; ++i) {
        const HstP *a = &in[i], *c = &in[(i + 1) % n];
        const float da = keepAbove ? (axis ? a->y : a->x) - lim : lim - (axis ? a->y : a->x);
        const float dc = keepAbove ? (axis ? c->y : c->x) - lim : lim - (axis ? c->y : c->x);
        if (da >= 0.0f) out[m++] = *a;
        if ((da > 0.0f && dc < 0.0f) || (da < 0.0f && dc > 0.0f)) {
            const float t = da / (da - dc);
            HstP q;
            q.x = a->x + (c->x - a->x) * t, q.y = a->y + (c->y - a->y) * t;
            q.u = a->u + (c->u - a->u) * t, q.v = a->v + (c->v - a->v) * t;
            for (k = 0; k < 4; ++k) q.c[k] = a->c[k] + (c->c[k] - a->c[k]) * t;
            if (axis) q.y = lim; else q.x = lim;
            out[m++] = q;
        }
    }
    return m;
}
// Every triangle of the module goes through here. u, v NULL = plain.
static void HstPush(HstBatch *b, int tex, void *user, int grey, const float *x, const float *y, const float *u, const float *v, const HstCol *c)
{
    HstP p[10], q[10];
    float x0, y0, x1, y1;
    int i, k, n = 3;
    if (!b || !b->v || !(c[0] | c[1] | c[2])) return;
    for (i = 0; i < 3; ++i) if (!HstFin(x[i]) || !HstFin(y[i]) || (u && (!HstFin(u[i]) || !HstFin(v[i])))) return;
    x0 = HstMinF(x[0], HstMinF(x[1], x[2])), x1 = HstMaxF(x[0], HstMaxF(x[1], x[2]));
    y0 = HstMinF(y[0], HstMinF(y[1], y[2])), y1 = HstMaxF(y[0], HstMaxF(y[1], y[2]));
    if (!(x1 > b->cx0) || !(x0 < b->cx1) || !(y1 > b->cy0) || !(y0 < b->cy1) || !(x1 > x0) || !(y1 > y0)) return;
    for (i = 0; i < 3; ++i) {
        p[i].x = x[i], p[i].y = y[i], p[i].u = u ? u[i] : 0.0f, p[i].v = u ? v[i] : 0.0f;
        for (k = 0; k < 4; ++k) p[i].c[k] = (float)(c[i] >> 8 * k & 0xFF);
    }
    if (x0 < b->cx0 || x1 > b->cx1 || y0 < b->cy0 || y1 > b->cy1) {
        n = HstCut(p, n, q, 0, b->cx0, 1), n = HstCut(q, n, p, 0, b->cx1, 0);
        n = HstCut(p, n, q, 1, b->cy0, 1), n = HstCut(q, n, p, 1, b->cy1, 0);
    }
    for (i = 2; i < n; ++i) HstP3(b, u ? tex : HST_PLAIN, user, grey, &p[0], &p[i - 1], &p[i]);
}

// ---------------------------------------------------------------- 2. the look
// Playable Eileen's colour themes ([HudTheme], kHudThemes): liquid full / half / low, glass and outline tint, surface light, heal
// glow, heartbeat, the chain's filled and empty links; plus the menu's accent. Changed from the plugin: the filled links of Cyan (was
// D9FFFF) and Green (was D9FFBF), too near Silver's white to tell the six colours apart.
typedef struct { unsigned full, half, low, glass, over, hi, heal, beat, ringFill, ringEmpty, accent; } HstTheme;
static const HstTheme kHstTheme[HSC_N] = {
    { 0xFF5FA8u, 0x7A2FB8u, 0x120812u, 0xFFDBF0u, 0xFF94D1u, 0x736180u, 0xFF9ED1u, 0xC72966u, 0xFF85CCu, 0x854D70u, 0xEC78A8u },  // Pink
    { 0x9FF0FFu, 0x3E8FB0u, 0x06141Cu, 0xA6FFFFu, 0xBFFFFFu, 0x668C99u, 0x99FFFFu, 0x408CD9u, 0x9CECFFu, 0x526B75u, 0x5CC8E6u },  // Cyan
    { 0xFFD25Au, 0xC8862Au, 0x241404u, 0xFFE699u, 0xFFE08Cu, 0x8C7A4Du, 0xFFEB99u, 0xD9731Au, 0xFFEBA6u, 0x7A6B4Du, 0xE6B244u },  // Gold
    { 0xE8303Cu, 0x9A1424u, 0x1E0406u, 0xFFC7CCu, 0xFF616Bu, 0x807373u, 0xFFB3B3u, 0xE61A26u, 0xFF6B75u, 0x8F3842u, 0xE8464Cu },  // Red
    { 0x8CFF5Au, 0x2E9A2Eu, 0x061806u, 0xB3FFA6u, 0xCCFFB3u, 0x668C59u, 0xBFFF99u, 0x59BF26u, 0xB8FF8Cu, 0x546B4Du, 0x74C850u },  // Green
    { 0xE8E8F0u, 0x8A8A96u, 0x141418u, 0xD9D9E6u, 0xF2F2FFu, 0x737380u, 0xFFFFFFu, 0xB3B3BFu, 0xFFFFFFu, 0x66666Bu, 0xC4CAD8u },  // Silver
};
typedef struct { unsigned text, dim, off, shadow, track, line, panel0, panel1, knob; } HstUi;  // a style's own colours, no filter
static const HstUi kHstUi[HSS_N] = {
    { 0xF4ECE9u, 0xD2C8C4u, 0x857B78u, 0x000000u, 0x554B51u, 0x8A7D83u, 0x32292Fu, 0x120E12u, 0xFFF8F5u },  // (Stock: Glass)
    { 0xF4ECE9u, 0xD2C8C4u, 0x857B78u, 0x000000u, 0x554B51u, 0x8A7D83u, 0x32292Fu, 0x120E12u, 0xFFF8F5u },  // Glass
    { 0xE9DFCEu, 0xC4B7A3u, 0x7E7365u, 0x000000u, 0x3A4047u, 0x8A745Au, 0x24282Du, 0x121111u, 0xC4CCD2u },  // Grunge
    { 0xEFEDF5u, 0xC0BDCDu, 0x777486u, 0x000000u, 0x3A3848u, 0x5C5A6Au, 0x1D1B27u, 0x0D0C13u, 0xF4F2FCu },  // Abstract
    { 0xF6F6F4u, 0xC2C2BFu, 0x777775u, 0x000000u, 0x4A4A4Du, 0x626265u, 0x18181Au, 0x111112u, 0xFFFFFFu },  // Flat
};
// One vision: the same for every style and colour (the numbers follow hbtheme_sim.h kHbtPal and hbdraw_sim.h kHbdPal, so bars, plus,
// menu and belt match). HBT_STOCK's row is not used.
typedef struct {
    unsigned text, dim, off, shadow, accent, accentHi, accentDeep, onAccent, track, line, panel0, panel1, knob, good, warn, danger;
    unsigned full, half, low, hi, heal, beat, glass, outline, ringFill, ringEmpty;
} HstVis;
static const HstVis kHstVis[HBT_N] = {
    { 0 },
    // Thermal Vision: the cold world's navy, everything alive on the heat scale, steel lines
    { 0xFFFFE6u, 0xB9C4F0u, 0x6A70ACu, 0x000008u, 0xFF8A24u, 0xFFD040u, 0xE8401Au, 0x140300u, 0x383696u, 0x6676C4u, 0x100E40u, 0x060522u, 0xFFFFE6u,
      0x5CC8FFu, 0xFFD040u, 0xFF6A3Cu,
      0xFFFFE6u, 0xF86C1Cu, 0xD42E1Bu, 0xFFFFFFu, 0xFFFFFFu, 0xFF7A1Cu, 0x9CA0FFu, 0x9AAEC4u, 0xFFD040u, 0x4A5868u },
    // Spirit Vision: ink blue, a pale flame, the edge world's blue-grey line
    { 0xEEF6FFu, 0xABC2D8u, 0x60788Eu, 0x01040Au, 0xF2CE9Cu, 0xFFEFD4u, 0xC48C50u, 0x0E141Cu, 0x283E56u, 0x5F86A2u, 0x0E1A28u, 0x050A12u, 0xFFFFFFu,
      0xCCD8FFu, 0xFFE0B0u, 0xFF9C7Cu,
      0xFFE8C0u, 0xC8D4F0u, 0x6C8CC0u, 0xFFFFFFu, 0xEEF6FFu, 0xFFCCA0u, 0x9CC0E8u, 0x7FA6C4u, 0xEEF6FFu, 0x3E5468u },
    // Night Vision: phosphor green
    { 0xB4FF94u, 0x82D070u, 0x44824Au, 0x000A02u, 0x84F066u, 0xD0FFBCu, 0x2F9A34u, 0x021004u, 0x1A5226u, 0x429A4Cu, 0x08240Eu, 0x030E05u, 0xEAFFE4u,
      0x9CF480u, 0xD8FFC8u, 0xF4FFF0u,
      0xA8FF84u, 0x62C452u, 0x2A8A2Eu, 0xE0FFD0u, 0xE6FFE6u, 0x7CFF7Cu, 0x50C060u, 0x6CD86Cu, 0xD8FFC8u, 0x2A5A30u },
    // Night Mono: white phosphor greys; nothing may depend on a hue
    { 0xF2F2F2u, 0xB8B8B8u, 0x707070u, 0x000000u, 0xE2E2E2u, 0xFFFFFFu, 0x969696u, 0x0A0A0Au, 0x404040u, 0x787878u, 0x181818u, 0x090909u, 0xFFFFFFu,
      0xC8C8C8u, 0xE6E6E6u, 0xFFFFFFu,
      0xF4F4F4u, 0xB0B0B0u, 0x787878u, 0xFFFFFFu, 0xFFFFFFu, 0xFFFFFFu, 0x909090u, 0x9C9C9Cu, 0xDCDCDCu, 0x484848u },
    // Infrared Vision: white phosphor on violet-black glass
    { 0xF6F2FFu, 0xBCB4D2u, 0x746C8Cu, 0x04020Au, 0xEAE2FFu, 0xFFFFFFu, 0xA294CCu, 0x120C1Cu, 0x423660u, 0x8678AEu, 0x191128u, 0x090710u, 0xFFFFFFu,
      0xCFE0FFu, 0xFFF0DCu, 0xFFFFFFu,
      0xFFFFFFu, 0xC8C0D8u, 0x8C84A0u, 0xFFFFFFu, 0xF4F0FFu, 0xFFE4ECu, 0x8A7CB0u, 0xE4DCFFu, 0xF4F0FFu, 0x4E4664u },
    // Memo Sketch: sepia ink on the memo paper (the only look with dark text)
    { 0x2A1A0Eu, 0x4A3826u, 0x9A8A72u, 0xF8F2E4u, 0x6A4428u, 0x825634u, 0x3E2716u, 0xFCF7ECu, 0xC9BA9Cu, 0x7A6248u, 0xF5EEDDu, 0xE9DFC8u, 0xFCF7ECu,
      0x46586Au, 0x94561Eu, 0xA02C1Eu,
      0x4A2E1Au, 0x7A3A24u, 0xA83224u, 0xF8F0E0u, 0x46586Au, 0xA83224u, 0xF0E6D0u, 0x2A1A0Eu, 0x3A2414u, 0xB4A68Cu },
};
static unsigned HstMix(unsigned a, unsigned b, float t) { return HbtLerp(a, b, t); }
static float HstLin(unsigned c8)                      // sRGB byte -> linear light
{
    const float v = (float)(c8 & 0xFF) / 255.0f;
    return v <= 0.03928f ? v / 12.92f : powf((v + 0.055f) / 1.055f, 2.4f);
}
static float HstLight(unsigned rgb) { return 0.2126f * HstLin(rgb >> 16) + 0.7152f * HstLin(rgb >> 8) + 0.0722f * HstLin(rgb); }
static float HstContrast(unsigned a, unsigned b)      // WCAG 2 contrast ratio, 1 .. 21
{
    const float p = HstLight(a), q = HstLight(b);
    return p > q ? (p + 0.05f) / (q + 0.05f) : (q + 0.05f) / (p + 0.05f);
}
static unsigned HstSatur(unsigned c, float k)         // away from (k > 1) or towards its own grey
{
    const float y = HbtLuma(c) * 255.0f;
    unsigned o = 0;
    int sh;
    for (sh = 0; sh <= 16; sh += 8) o |= (unsigned)(HstClampF(y + ((float)(c >> sh & 0xFF) - y) * k, 0.0f, 255.0f) + 0.5f) << sh;
    return o;
}
static void HstLookMake(HstLook *o, const HstPick *p, int vision, float fsK)
{
    HbTheme t;
    const HstTheme *m, *ln, *rg;
    int st;
    memset(o, 0, sizeof *o);
    st = p ? p->style : HSS_GLASS;
    if (st <= HSS_STOCK || st >= HSS_N) st = HSS_GLASS;
    m = &kHstTheme[p && p->colMain >= 0 && p->colMain < HSC_N ? p->colMain : HSC_PINK];
    ln = &kHstTheme[p && p->colLine >= 0 && p->colLine < HSC_N ? p->colLine : HSC_PINK];
    rg = &kHstTheme[p && p->colRing >= 0 && p->colRing < HSC_N ? p->colRing : HSC_PINK];
    HbtBuild(vision, fsK, &t);                        // the overlay flags and strengths of the bars (an unknown vision: stock)
    o->style = st, o->vision = t.look;
    o->a = p ? HstClampF(p->opacity, 0.1f, 1.0f) : 1.0f;
    o->over = t.over;
    o->bright = p && (st == HSS_GLASS || st == HSS_FLAT) ? HstClampF(p->bright, 0.2f, 1.0f) : 1.0f;
    o->heat = t.look == HBT_THERMAL, o->flames = t.flames, o->scan = t.scan, o->grain = t.grain, o->halo = t.halo;
    o->haloRgb = t.haloRgb, o->grainRgb = t.grainRgb, o->haloA = t.haloA, o->grainA = t.grainA, o->scanA = t.scanA;
    if (t.look == HBT_STOCK) {
        const HstUi *u = &kHstUi[st];
        unsigned a = m->accent;
        o->text = u->text, o->textDim = u->dim, o->textOff = u->off, o->shadow = u->shadow;
        o->track = u->track, o->line = u->line, o->panel0 = u->panel0, o->panel1 = u->panel1, o->knob = u->knob;
        if (st == HSS_GRUNGE) {                       // worn paint: duller and dirtier, still six clear colours
            a = HstMix(HbtScale(a, 0.92f), 0x6E5E52u, 0.16f);
            o->accent = a, o->accentHi = HstMix(a, 0xF0E4D0u, 0.30f), o->accentDeep = HbtScale(a, 0.55f);
        } else if (st == HSS_ABSTRACT) {              // stained glass: deep and saturated
            a = HstSatur(a, 1.18f);
            o->accent = a, o->accentHi = HstMix(a, 0xFFFFFFu, 0.40f), o->accentDeep = HbtScale(a, 0.58f);
        } else if (st == HSS_FLAT) {
            o->accent = a, o->accentHi = HstMix(a, 0xFFFFFFu, 0.10f), o->accentDeep = HbtScale(a, 0.90f);
        } else {
            o->accent = a, o->accentHi = HstMix(a, 0xFFFFFFu, 0.38f), o->accentDeep = HbtScale(a, 0.62f);
        }
        o->onAccent = HstContrast(0x120C0Eu, o->accent) >= HstContrast(0xFFFFFFu, o->accent) ? 0x120C0Eu : 0xFFFFFFu;
        o->good = 0x8CD070u, o->warn = 0xECBC54u, o->danger = 0xF0646Au;
        // (low: the user, 2026-12-25, "Clearly brighter": halfway to the colour at 50 %; the table's own low is Playable Eileen's near-black)
        o->full = m->full, o->half = m->half, o->low = HstMix(m->low, m->half, 0.50f), o->hi = m->hi, o->heal = m->heal, o->beat = m->beat;
        o->glass = ln->glass, o->outline = ln->over, o->ringFill = rg->ringFill, o->ringEmpty = rg->ringEmpty;
    } else {
        const HstVis *v = &kHstVis[t.look];
        o->grey = 1;
        o->bright = 0.5f + 0.5f * o->bright;          // the palette is made for the filter: [HUD] Brightness counts half
        o->text = v->text, o->textDim = v->dim, o->textOff = v->off, o->shadow = v->shadow;
        o->accent = v->accent, o->accentHi = v->accentHi, o->accentDeep = v->accentDeep, o->onAccent = v->onAccent;
        o->track = v->track, o->line = v->line, o->panel0 = v->panel0, o->panel1 = v->panel1, o->knob = v->knob;
        o->good = v->good, o->warn = v->warn, o->danger = v->danger;
        o->full = v->full, o->half = v->half, o->low = v->low, o->hi = v->hi, o->heal = v->heal, o->beat = v->beat;
        o->glass = v->glass, o->outline = v->outline, o->ringFill = v->ringFill, o->ringEmpty = v->ringEmpty;
    }
}
// Any stock colour in this look. Under a vision only the colour's brightness is kept, laid on the look's own ramp for that role.
static unsigned HstMap(const HstLook *l, unsigned rgb, int role)
{
    const float mx = (float)HstMaxF((float)(rgb >> 16 & 0xFF), HstMaxF((float)(rgb >> 8 & 0xFF), (float)(rgb & 0xFF))) / 255.0f;
    const float k = 0.5f * HbtLuma(rgb) + 0.5f * mx;  // (a pure red or blue is not dark to the eye that looks for it)
    if (l->vision == HBT_STOCK) return rgb & 0xFFFFFFu;
    switch (role) {
    case HSR_BACK: return k < 0.5f ? HstMix(l->panel1, l->panel0, k * 2.0f) : HstMix(l->panel0, l->track, k * 2.0f - 1.0f);
    case HSR_LINE: return HstMix(l->track, l->line, 0.35f + 0.65f * k);
    case HSR_TEXT: return HstMix(l->textDim, l->text, k);
    case HSR_ALERT: return HstMix(l->warn, l->danger, k);
    default: return l->heat ? HbtHeat(k) : HstMix(l->accentDeep, l->accentHi, k);
    }
}
// The liquid's colour at u (PE's HudColor: full at 1, half at 0.5, low at 0.15 and below). Not dimmed by HstLook.bright.
static unsigned HstValueRgb(const HstLook *l, float u)
{
    float t;
    u = HstSat(u);
    if (l->heat) return HbtHeat(u);
    if (u <= 0.15f) return l->low;
    t = u >= 0.5f ? (u - 0.5f) / 0.5f : (u - 0.15f) / 0.35f;
    t = t * t * (3.0f - 2.0f * t) * 0.35f + t * 0.65f;
    return u >= 0.5f ? HstMix(l->half, l->full, t) : HstMix(l->low, l->half, t);
}
static HstCol HstC(const HstLook *l, unsigned rgb, float a)
{
    const float k = HstSat(a) * HstSat(l->a);
    unsigned o = (unsigned)(k * 255.0f + 0.5f) << 24;
    int sh;
    for (sh = 0; sh <= 16; sh += 8) o |= (unsigned)((float)(rgb >> sh & 0xFF) * k + 0.5f) << sh;
    return o;
}
static HstCol HstAdd(const HstLook *l, unsigned rgb, float k)
{
    if (l->vision == HBT_SKETCH) return HstC(l, l->text, 0.30f * HstSat(k) * HbtLuma(rgb));  // on paper light becomes ink
    return HstC(l, rgb, k) & 0xFFFFFFu;
}

// ---------------------------------------------------------------- 3. shapes
static void HstTri(HstBatch *b, const float x[3], const float y[3], const HstCol c[3]) { HstPush(b, HST_PLAIN, NULL, 0, x, y, NULL, NULL, c); }
static void HstQuad(HstBatch *b, const float x[4], const float y[4], const HstCol c[4])
{
    static const int kI[6] = { 0, 1, 2, 1, 3, 2 };
    int i, k;
    for (i = 0; i < 6; i += 3) {
        float tx[3], ty[3];
        HstCol tc[3];
        for (k = 0; k < 3; ++k) tx[k] = x[kI[i + k]], ty[k] = y[kI[i + k]], tc[k] = c[kI[i + k]];
        HstTri(b, tx, ty, tc);
    }
}
static void HstQ(HstBatch *b, float ax, float ay, HstCol a, float bx, float by, HstCol c, float cx, float cy, HstCol d, float dx, float dy, HstCol e)
{
    float x[4], y[4];
    HstCol k[4];
    x[0] = ax, x[1] = bx, x[2] = cx, x[3] = dx, y[0] = ay, y[1] = by, y[2] = cy, y[3] = dy, k[0] = a, k[1] = c, k[2] = d, k[3] = e;
    HstQuad(b, x, y, k);
}
// One axis of a rectangle: where its grid lines are and how much of the colour they carry. A whole-pixel edge is one line (sharp),
// any other edge two lines half a pixel to each side. Thinner than a pixel: one whole pixel.
static int HstEdges(float a, float c, float *at, float *k)
{
    int n = 0;
    if (c - a < 1.0f) a = floorf(0.5f * (a + c)), c = a + 1.0f;
    if (fabsf(a - HstRound(a)) < 0.02f) at[n] = HstRound(a), k[n++] = 1.0f;
    else at[n] = a - 0.5f, k[n++] = 0.0f, at[n] = a + 0.5f, k[n++] = 1.0f;
    if (fabsf(c - HstRound(c)) < 0.02f) at[n] = HstRound(c), k[n++] = 1.0f;
    else at[n] = c - 0.5f, k[n++] = 1.0f, at[n] = c + 0.5f, k[n++] = 0.0f;
    return n;
}
static void HstRect4(HstBatch *b, float x0, float y0, float x1, float y1, HstCol tl, HstCol tr, HstCol bl, HstCol br)
{
    float xs[4], ys[4], kx[4], ky[4];
    HstCol c[4][4];
    int i, j, nx, ny;
    if (!(x1 > x0) || !(y1 > y0) || !HstFin(x0) || !HstFin(y0) || !HstFin(x1) || !HstFin(y1)) return;
    nx = HstEdges(x0, x1, xs, kx), ny = HstEdges(y0, y1, ys, ky);
    for (j = 0; j < ny; ++j)
        for (i = 0; i < nx; ++i) {
            const float u = HstSat((xs[i] - x0) / (x1 - x0)), v = HstSat((ys[j] - y0) / (y1 - y0));
            c[j][i] = HstColScale(HstColLerp(HstColLerp(tl, tr, u), HstColLerp(bl, br, u), v), kx[i] * ky[j]);
        }
    for (j = 0; j + 1 < ny; ++j)
        for (i = 0; i + 1 < nx; ++i)
            HstQ(b, xs[i], ys[j], c[j][i], xs[i + 1], ys[j], c[j][i + 1], xs[i], ys[j + 1], c[j + 1][i], xs[i + 1], ys[j + 1], c[j + 1][i + 1]);
}
static void HstRect(HstBatch *b, float x0, float y0, float x1, float y1, HstCol top, HstCol bottom) { HstRect4(b, x0, y0, x1, y1, top, top, bottom, bottom); }
static void HstRectH(HstBatch *b, float x0, float y0, float x1, float y1, HstCol left, HstCol right) { HstRect4(b, x0, y0, x1, y1, left, right, left, right); }

// The outline of a round-cornered box, moved d pixels inwards (negative: outwards, always rounded there). Every outline of one
// box has the same number of points, so two of them make a band.
enum { HST_ARC_MAX = 12 };
typedef struct { int n; float x[4 * (HST_ARC_MAX + 1)], y[4 * (HST_ARC_MAX + 1)]; } HstLoop;
// the angle one straight piece may span on a circle of radius r: at most a quarter of a hairline off the true curve
static float HstStep(const HstBatch *b, float r) { return 2.0f * acosf(1.0f - HstMinF(0.28f * b->px / HstMaxF(r, 0.25f), 0.5f)); }
static int HstArcSeg(const HstBatch *b, float r) { return r < 0.75f ? 1 : (int)HstClampF(ceilf(1.5707963f / HstStep(b, r)), 2.0f, (float)HST_ARC_MAX); }
static void HstLoopMake(HstLoop *o, float x0, float y0, float x1, float y1, float r, float d, int seg)
{
    const float half = 0.5f * HstMinF(x1 - x0, y1 - y0);
    float e, rr;
    int k, i;
    r = HstClampF(r, 0.0f, half), d = HstMinF(d, half);
    e = HstMaxF(r, d), rr = HstMaxF(r - d, 0.0f);
    o->n = 0;
    for (k = 0; k < 4; ++k) {
        const float cx = k == 0 || k == 3 ? x0 + e : x1 - e, cy = k < 2 ? y0 + e : y1 - e;
        for (i = 0; i <= seg; ++i) {
            const float a = 1.5707963f * ((float)(k - 1) + (float)i / (float)seg);
            o->x[o->n] = cx + rr * sinf(a), o->y[o->n++] = cy - rr * cosf(a);
        }
    }
}
typedef struct { float y0, y1; } HstSpan;             // a colour pair is spread between these two heights
static HstCol HstAtY(HstSpan s, float y, HstCol top, HstCol bottom) { return top == bottom ? top : HstColLerp(top, bottom, (y - s.y0) / HstMaxF(s.y1 - s.y0, 1e-3f)); }
static void HstBand(HstBatch *b, const HstLoop *p, const HstLoop *q, HstSpan s, HstCol pt, HstCol pb, HstCol qt, HstCol qb)
{
    int i;
    for (i = 0; i < p->n; ++i) {
        const int j = (i + 1) % p->n;
        HstQ(b, p->x[i], p->y[i], HstAtY(s, p->y[i], pt, pb), p->x[j], p->y[j], HstAtY(s, p->y[j], pt, pb), q->x[i], q->y[i], HstAtY(s, q->y[i], qt, qb),
             q->x[j], q->y[j], HstAtY(s, q->y[j], qt, qb));
    }
}
static void HstRRect(HstBatch *b, float x0, float y0, float x1, float y1, float r, HstCol top, HstCol bottom)
{
    HstLoop in, out;
    HstSpan s;
    const float mx = 0.5f * (x0 + x1), my = 0.5f * (y0 + y1);
    int i, seg;
    if (!(x1 > x0) || !(y1 > y0) || !HstFin(x0 + x1) || !HstFin(y0 + y1)) return;
    r = HstClampF(r, 0.0f, 0.5f * HstMinF(x1 - x0, y1 - y0));
    if (r < 0.75f || x1 - x0 < 2.0f || y1 - y0 < 2.0f) { HstRect(b, x0, y0, x1, y1, top, bottom); return; }
    s.y0 = y0, s.y1 = y1, seg = HstArcSeg(b, r);
    HstLoopMake(&out, x0, y0, x1, y1, r, -0.5f, seg), HstLoopMake(&in, x0, y0, x1, y1, r, 0.5f, seg);
    for (i = 0; i < in.n; ++i) {
        const int j = (i + 1) % in.n;
        float x[3], y[3];
        HstCol c[3];
        x[0] = mx, y[0] = my, x[1] = in.x[i], y[1] = in.y[i], x[2] = in.x[j], y[2] = in.y[j];
        c[0] = HstAtY(s, my, top, bottom), c[1] = HstAtY(s, y[1], top, bottom), c[2] = HstAtY(s, y[2], top, bottom);
        HstTri(b, x, y, c);
    }
    HstBand(b, &in, &out, s, top, bottom, 0, 0);
}
// a frame of width w along the inside of the box, colour by height
static void HstFrame(HstBatch *b, float x0, float y0, float x1, float y1, float r, float w, HstCol top, HstCol bottom)
{
    HstLoop p, q;
    HstSpan s;
    int seg;
    if (!(x1 - x0 > 2.0f) || !(y1 - y0 > 2.0f) || !HstFin(x0 + x1) || !HstFin(y0 + y1) || !HstFin(w)) return;
    w = HstClampF(w, 1.0f, 0.5f * HstMinF(x1 - x0, y1 - y0));
    r = HstClampF(r, 0.0f, 0.5f * HstMinF(x1 - x0, y1 - y0));
    s.y0 = y0, s.y1 = y1, seg = HstArcSeg(b, r);
    HstLoopMake(&p, x0, y0, x1, y1, r, -0.5f, seg), HstLoopMake(&q, x0, y0, x1, y1, r, 0.5f, seg);
    if (r < 0.75f) p = q, HstLoopMake(&p, x0 - 0.5f, y0 - 0.5f, x1 + 0.5f, y1 + 0.5f, 0.0f, 0.0f, seg);
    HstBand(b, &p, &q, s, 0, 0, top, bottom);
    p = q;
    if (w > 1.01f) HstLoopMake(&q, x0, y0, x1, y1, r, w - 0.5f, seg), HstBand(b, &p, &q, s, top, bottom, top, bottom), p = q;
    HstLoopMake(&q, x0, y0, x1, y1, r, w + 0.5f, seg);
    HstBand(b, &p, &q, s, top, bottom, 0, 0);
}
static void HstRRectLine(HstBatch *b, float x0, float y0, float x1, float y1, float r, float w, HstCol c) { HstFrame(b, x0, y0, x1, y1, r, w, c, c); }
// a finished colour over another: what the blend would leave of the two
static HstCol HstColOver(HstCol c, HstCol under)
{
    const HstCol u = HstColScale(under, 1.0f - (float)(c >> 24) / 255.0f);
    HstCol o = 0;
    int i;
    for (i = 0; i < 32; i += 8) { const unsigned v = (c >> i & 0xFFu) + (u >> i & 0xFFu); o |= (v > 255u ? 255u : v) << i; }
    return o;
}
// a filled box and its frame in one go: the same picture as HstRRect + HstFrame with a third fewer triangles
static void HstBox(HstBatch *b, float x0, float y0, float x1, float y1, float r, float w, HstCol lt, HstCol lb, HstCol ft, HstCol fb)
{
    HstLoop p, q;
    HstSpan s;
    const float mx = 0.5f * (x0 + x1), my = 0.5f * (y0 + y1), m = HstMinF(x1 - x0, y1 - y0);
    const HstCol et = HstColOver(lt, ft), eb = HstColOver(lb, fb);
    int i, seg;
    if (!(x1 > x0) || !(y1 > y0) || !HstFin(x0 + x1) || !HstFin(y0 + y1) || !HstFin(w)) return;
    w = HstMaxF(w, 1.0f), r = HstClampF(r, 0.0f, 0.5f * m);
    if (r < 0.75f || m < 2.0f * w + 4.0f) { HstRRect(b, x0, y0, x1, y1, r, ft, fb), HstFrame(b, x0, y0, x1, y1, r, w, lt, lb); return; }
    s.y0 = y0, s.y1 = y1, seg = HstArcSeg(b, r);
    HstLoopMake(&p, x0, y0, x1, y1, r, -0.5f, seg), HstLoopMake(&q, x0, y0, x1, y1, r, 0.5f, seg), HstBand(b, &p, &q, s, 0, 0, et, eb), p = q;
    if (w > 1.01f) HstLoopMake(&q, x0, y0, x1, y1, r, w - 0.5f, seg), HstBand(b, &p, &q, s, et, eb, et, eb), p = q;
    HstLoopMake(&q, x0, y0, x1, y1, r, w + 0.5f, seg), HstBand(b, &p, &q, s, et, eb, ft, fb);
    for (i = 0; i < q.n; ++i) {
        const int j = (i + 1) % q.n;
        float x[3], y[3];
        HstCol c[3];
        x[0] = mx, y[0] = my, x[1] = q.x[i], y[1] = q.y[i], x[2] = q.x[j], y[2] = q.y[j];
        c[0] = HstAtY(s, my, ft, fb), c[1] = HstAtY(s, y[1], ft, fb), c[2] = HstAtY(s, y[2], ft, fb);
        HstTri(b, x, y, c);
    }
}
// a soft band from the box's edge moved by d0 (colour c) to the edge moved by d1 (nothing), its fall rounded by one middle step
static void HstFall(HstBatch *b, float x0, float y0, float x1, float y1, float r, float d0, float d1, HstCol top, HstCol bottom)
{
    HstLoop p, q;
    HstSpan s;
    const int seg = HstArcSeg(b, HstMaxF(r - HstMinF(d0, d1), 0.0f));
    if (!(x1 - x0 > 1.0f) || !(y1 - y0 > 1.0f) || !HstFin(x0 + x1) || !HstFin(y0 + y1)) return;
    s.y0 = y0, s.y1 = y1;
    HstLoopMake(&p, x0, y0, x1, y1, r, d0, seg), HstLoopMake(&q, x0, y0, x1, y1, r, d0 + 0.45f * (d1 - d0), seg);
    HstBand(b, &p, &q, s, top, bottom, HstColScale(top, 0.36f), HstColScale(bottom, 0.36f));
    HstLoopMake(&p, x0, y0, x1, y1, r, d1, seg);
    HstBand(b, &q, &p, s, HstColScale(top, 0.36f), HstColScale(bottom, 0.36f), 0, 0);
}
static void HstLine(HstBatch *b, float ax, float ay, float bx, float by, float w, HstCol ca, HstCol cb)
{
    const float dx = bx - ax, dy = by - ay, len = sqrtf(dx * dx + dy * dy);
    float nx, ny, tx, ty, h, at[4], k[4], al[4], kl[4];
    int i, j;
    if (!HstFin(len) || !(len > 1e-3f) || !HstFin(w)) return;
    if (w < 1.0f) w = 1.0f;
    h = 0.5f * w;
    if (fabsf(dy) < 1e-3f) { if (ax < bx) HstRectH(b, ax, ay - h, bx, ay + h, ca, cb); else HstRectH(b, bx, ay - h, ax, ay + h, cb, ca); return; }
    if (fabsf(dx) < 1e-3f) { if (ay < by) HstRect(b, ax - h, ay, ax + h, by, ca, cb); else HstRect(b, ax - h, by, ax + h, ay, cb, ca); return; }
    tx = dx / len, ty = dy / len, nx = -ty, ny = tx;
    at[0] = -h - 0.5f, at[1] = -h + 0.5f, at[2] = h - 0.5f, at[3] = h + 0.5f, k[0] = k[3] = 0.0f, k[1] = k[2] = 1.0f;
    al[0] = -0.5f, al[1] = HstMinF(0.5f, 0.5f * len), al[2] = HstMaxF(len - 0.5f, 0.5f * len), al[3] = len + 0.5f, kl[0] = kl[3] = 0.0f, kl[1] = kl[2] = 1.0f;
    for (j = w > 3.0f ? 0 : 1; j < (w > 3.0f ? 3 : 2); ++j)   // thin lines: no soft ends (never seen, and a third of the triangles)
        for (i = 0; i < 3; ++i) {
            const float s0 = w > 3.0f ? al[j] : 0.0f, s1 = w > 3.0f ? al[j + 1] : len, e0 = w > 3.0f ? kl[j] : 1.0f, e1 = w > 3.0f ? kl[j + 1] : 1.0f;
            const HstCol c0 = HstColLerp(ca, cb, s0 / len), c1 = HstColLerp(ca, cb, s1 / len);
            if (at[i + 1] - at[i] < 1e-3f) continue;
            HstQ(b, ax + tx * s0 + nx * at[i], ay + ty * s0 + ny * at[i], HstColScale(c0, k[i] * e0), ax + tx * s0 + nx * at[i + 1], ay + ty * s0 + ny * at[i + 1],
                 HstColScale(c0, k[i + 1] * e0), ax + tx * s1 + nx * at[i], ay + ty * s1 + ny * at[i], HstColScale(c1, k[i] * e1), ax + tx * s1 + nx * at[i + 1],
                 ay + ty * s1 + ny * at[i + 1], HstColScale(c1, k[i + 1] * e1));
        }
}
// A solid with straight sides (corners in order, either way round, no inward corner), its rim softened like every other shape.
static void HstConvex(HstBatch *b, int n, const float *x, const float *y, const HstCol *c)
{
    float ix[8], iy[8], ox[8], oy[8], area = 0.0f;
    int i;
    if (n < 3 || n > 8) return;
    for (i = 0; i < n; ++i) area += x[i] * y[(i + 1) % n] - x[(i + 1) % n] * y[i];
    if (!HstFin(area) || fabsf(area) < 0.02f) return;
    for (i = 0; i < n; ++i) {
        const int p = (i + n - 1) % n, q = (i + 1) % n;
        const float s = area > 0.0f ? 1.0f : -1.0f, ax = x[i] - x[p], ay = y[i] - y[p], bx = x[q] - x[i], by = y[q] - y[i];
        const float la = HstMaxF(sqrtf(ax * ax + ay * ay), 1e-4f), lb = HstMaxF(sqrtf(bx * bx + by * by), 1e-4f);
        const float n0x = s * ay / la, n0y = -s * ax / la, n1x = s * by / lb, n1y = -s * bx / lb, k = 0.5f / HstMaxF(1.0f + n0x * n1x + n0y * n1y, 0.35f);
        ix[i] = x[i] - (n0x + n1x) * k, iy[i] = y[i] - (n0y + n1y) * k, ox[i] = x[i] + (n0x + n1x) * k, oy[i] = y[i] + (n0y + n1y) * k;
    }
    for (i = 1; i + 1 < n; ++i) {
        float tx[3], ty[3];
        HstCol tc[3];
        tx[0] = ix[0], ty[0] = iy[0], tc[0] = c[0], tx[1] = ix[i], ty[1] = iy[i], tc[1] = c[i], tx[2] = ix[i + 1], ty[2] = iy[i + 1], tc[2] = c[i + 1];
        HstTri(b, tx, ty, tc);
    }
    for (i = 0; i < n; ++i) { const int q = (i + 1) % n; HstQ(b, ix[i], iy[i], c[i], ix[q], iy[q], c[q], ox[i], oy[i], 0, ox[q], oy[q], 0); }
}
// The round shape everything else is made of: nr stops from the middle outwards (radius, colour at the arc's start, at its end), from
// angle a0 to a1; the caller gives the soft stops, the two ends are softened here. A first stop at 0 fills the middle.
enum { HST_STOPS = 8 };
static void HstStops(HstBatch *b, float cx, float cy, int nr, const float *rr, const HstCol *c0, const HstCol *c1, float a0, float a1)
{
    float px[HST_STOPS], py[HST_STOPS], ea;
    HstCol pc[HST_STOPS];
    const float R = nr > 0 ? rr[nr - 1] : 0.0f;
    int i, j, n, m, full;
    if (nr < 2 || nr > HST_STOPS || !HstFin(cx) || !HstFin(cy) || !HstFin(rr[0]) || !HstFin(R) || !HstFin(a0) || !HstFin(a1) || !(a1 > a0) || !(R > 0.0f)) return;
    if (cx + R < b->cx0 || cx - R > b->cx1 || cy + R < b->cy0 || cy - R > b->cy1) return;
    full = a1 - a0 >= 2.0f * HST_PI - 1e-4f;
    if (full) a1 = a0 + 2.0f * HST_PI;
    n = (int)HstClampF(ceilf((a1 - a0) / HstStep(b, R)), 1.0f, 128.0f);
    if (full && n < 8) n = 8;
    ea = full ? 0.0f : HstMinF(0.5f / HstMaxF(0.5f * (rr[0] + R), 1.0f), 0.45f * (a1 - a0));  // half a pixel to each side of an end
    m = full ? n : n + 2;
    for (j = 0; j <= m; ++j) {
        const float t = full ? (float)j / (float)n : j == 0 ? 0.0f : j == m ? 1.0f : (float)(j - 1) / (float)n;
        const float a = full ? a0 + (a1 - a0) * t : j == 0 ? a0 - ea : j == m ? a1 + ea : a0 + ea + (a1 - a0 - 2.0f * ea) * t;
        const float s = sinf(a), c = -cosf(a);
        float x[HST_STOPS], y[HST_STOPS];
        HstCol q[HST_STOPS];
        for (i = 0; i < nr; ++i)
            x[i] = cx + rr[i] * s, y[i] = cy + rr[i] * c, q[i] = !full && (j == 0 || j == m) ? 0 : HstColLerp(c0[i], c1[i], t);
        if (j)
            for (i = 0; i + 1 < nr; ++i) {
                if (rr[i + 1] - rr[i] < 1e-3f) continue;
                if (rr[i] <= 0.0f) {
                    float tx[3], ty[3];
                    HstCol tc[3];
                    tx[0] = cx, ty[0] = cy, tc[0] = q[i], tx[1] = px[i + 1], ty[1] = py[i + 1], tc[1] = pc[i + 1], tx[2] = x[i + 1], ty[2] = y[i + 1], tc[2] = q[i + 1];
                    HstTri(b, tx, ty, tc);
                } else HstQ(b, px[i], py[i], pc[i], px[i + 1], py[i + 1], pc[i + 1], x[i], y[i], q[i], x[i + 1], y[i + 1], q[i + 1]);
            }
        memcpy(px, x, sizeof px), memcpy(py, y, sizeof py), memcpy(pc, q, sizeof pc);
    }
}
// a part of a ring; the colours run along it (in / out at its start, in1 / out1 at its end) as well as across it
static void HstArcG(HstBatch *b, float cx, float cy, float r0, float r1, float a0, float a1, HstCol in, HstCol out, HstCol in1, HstCol out1)
{
    float rr[4];
    HstCol c[4], d[4];
    int n = 0;
    if (!HstFin(r0) || !HstFin(r1) || !(r1 > 0.0f)) return;
    if (r0 < 0.0f) r0 = 0.0f;
    if (r1 - r0 < 1.0f) { const float mid = HstMaxF(0.5f * (r0 + r1), 0.5f); r0 = mid - 0.5f, r1 = mid + 0.5f; }
    if (r0 > 0.5f) rr[n] = r0 - 0.5f, c[n] = d[n] = 0, ++n, rr[n] = r0 + 0.5f, c[n] = in, d[n] = in1, ++n;
    else rr[n] = 0.0f, c[n] = in, d[n] = in1, ++n;
    rr[n] = HstMaxF(r1 - 0.5f, rr[n - 1]), c[n] = out, d[n] = out1, ++n, rr[n] = r1 + 0.5f, c[n] = d[n] = 0, ++n;
    HstStops(b, cx, cy, n, rr, c, d, a0, a1);
}
static void HstRing(HstBatch *b, float cx, float cy, float r0, float r1, float a0, float a1, HstCol in, HstCol out) { HstArcG(b, cx, cy, r0, r1, a0, a1, in, out, in, out); }
static void HstDisc(HstBatch *b, float cx, float cy, float r, HstCol centre, HstCol edge)
{
    if (r > 0.0f) HstArcG(b, cx, cy, 0.0f, HstMaxF(r, 0.75f), 0.0f, 2.0f * HST_PI, centre, edge, centre, edge);
}

// ---------------------------------------------------------------- 4. the atlas: 1024 x 1024 for one style
//   0,0     ring 512 (chain ring; its empty corners: white block 0,0  drop 0,416  soft dot 480,0, 32 each)
//   512,0   body 256   768,0   fill 256    512,256 overlay 256   768,256 glow 256
//   0,512   Glass, Grunge, Abstract: the menu panel's surface 512; Flat: 16 caustic frames of 128
//   512,512 icons, 8 x 4 of 64             512,768 Grunge embers / Abstract cracks 256   768,768 the 5 x 7 font, 10 x 7 of 24 x 32
#define HST_PLUS_E 28.0f                              // the plus in its own units: arm length, arm half width, corner, inner blend
#define HST_PLUS_H 9.6f
#define HST_PLUS_RC 3.6f
#define HST_PLUS_K 5.0f
#define HST_WALL 1.7f                                 // the glass wall
#define HST_RING_R 40.0f                              // the chain ring: radius, face-on link a, b, wire, edge-on half width, links
#define HST_LINK_A 7.6f
#define HST_LINK_B 4.1f
#define HST_LINK_T 2.2f
#define HST_EDGE_HW 1.35f
#define HST_RING_N 24
#define HST_RING_OUT (HST_RING_R + HST_LINK_B + 1.4f)
#define HST_ART_NSCR 560                              // Grunge's scratches
typedef struct { float ax, ay, mx, my, bx, by, hw, lit, x0, y0, x1, y1; } HstArtScr;  // two-part scratch a -> m -> b
typedef struct { int nscr; HstArtScr scr[HST_ART_NSCR]; } HstArt;                      // (27 KB: the bake's stack, never a static)

// ---- begin of the art ported from Playable Eileen (credit above)
static float HstSmooth(float e0, float e1, float x)
{
    const float t = HstClampF((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static HstPm HstPmOver(HstPm t, HstPm b)
{
    const float k = 1.0f - t.a;
    return HstPm4(t.r + b.r * k, t.g + b.g * k, t.b + b.b * k, t.a + b.a * k);
}

static float HstRoundBox(float x, float y, float bx, float by, float r)
{
    const float qx = fabsf(x) - bx + r, qy = fabsf(y) - by + r;
    const float ox = qx > 0.0f ? qx : 0.0f, oy = qy > 0.0f ? qy : 0.0f, m = qx > qy ? qx : qy;
    return sqrtf(ox * ox + oy * oy) + (m < 0.0f ? m : 0.0f) - r;
}

static float HstSmin(float a, float b, float k)
{
    const float h = HstClampF(0.5f + 0.5f * (b - a) / k, 0.0f, 1.0f);
    return b * (1.0f - h) + a * h - k * h * (1.0f - h);
}

static float HstPlus(float x, float y)
{
    return HstSmin(HstRoundBox(x, y, HST_PLUS_H, HST_PLUS_E, HST_PLUS_RC), HstRoundBox(x, y, HST_PLUS_E, HST_PLUS_H, HST_PLUS_RC),
                   HST_PLUS_K);
}

static float HstCapsule(float x, float y, float hl, float r)
{
    float qx = fabsf(x) - (hl - r);
    if (qx < 0.0f) qx = 0.0f;
    return sqrtf(qx * qx + y * y) - r;
}

static void HstCapsuleGrad(float x, float y, float hl, float r, float *gx_, float *gy_)
{
    float qx = fabsf(x) - (hl - r);
    if (qx < 0.0f) qx = 0.0f;
    if (x < 0.0f) qx = -qx;
    const float n = sqrtf(qx * qx + y * y);
    (*gx_) = n > 1e-6f ? qx / n : 0.0f;
    (*gy_) = n > 1e-6f ? y / n : 0.0f;
}

static float HstTube(float gx, float gy, float u)  // metal wire: outward 2D normal, u -1..1 across the wire
{
    float L[3] = { -0.42f, -0.62f, 0.66f };  // light from the upper left, towards the viewer (hudref.LIGHT)
    const float ln = sqrtf(L[0] * L[0] + L[1] * L[1] + L[2] * L[2]);
    L[0] /= ln; L[1] /= ln; L[2] /= ln;
    float H[3] = { L[0], L[1], L[2] + 1.0f };
    const float hn = sqrtf(H[0] * H[0] + H[1] * H[1] + H[2] * H[2]);
    H[0] /= hn; H[1] /= hn; H[2] /= hn;
    u = HstClampF(u, -1.0f, 1.0f);
    const float nz = sqrtf(1.0f - u * u > 0.0f ? 1.0f - u * u : 0.0f), nx = gx * u, ny = gy * u;
    float diff = nx * L[0] + ny * L[1] + nz * L[2], sp = nx * H[0] + ny * H[1] + nz * H[2];
    if (diff < 0.0f) diff = 0.0f;
    if (sp < 0.0f) sp = 0.0f;
    return HstClampF(0.30f + 0.52f * diff + 0.55f * powf(sp, 28.0f), 0.0f, 1.0f);
}

static unsigned HstArtHashU(int x, int y, unsigned seed) {
    unsigned h = (unsigned)x * 0x27d4eb2du ^ ((unsigned)y * 0x165667b1u + seed * 0x9e3779b9u);
    h ^= h >> 15; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16;
    return h;
}
static float HstArtH01(unsigned h) { return (float)(h >> 8) * (1.0f / 16777216.0f); }
static float HstArtHash(int x, int y, unsigned seed) { return HstArtH01(HstArtHashU(x, y, seed)); }
static float HstArtMix(float a, float b, float t) { return a + (b - a) * t; }
static HstPm HstArtZero(void) { const HstPm z = { 0.0f, 0.0f, 0.0f, 0.0f }; return z; }
static HstPm HstArtScale(HstPm p, float k) { HstPm o = { p.r * k, p.g * k, p.b * k, p.a * k }; return o; }

static float HstArtGrad(int ix, int iy, unsigned seed, float fx, float fy) {
    const unsigned h = HstArtHashU(ix, iy, seed);
    const float gx = (float)(h & 0xffffu) * (2.0f / 65535.0f) - 1.0f;
    const float gy = (float)(h >> 16) * (2.0f / 65535.0f) - 1.0f;
    return gx * fx + gy * fy;
}
// Gradient noise, roughly [-1, 1].
static float HstArtNoise(float x, float y, unsigned seed) {
    const float x0 = floorf(x), y0 = floorf(y);
    const int ix = (int)x0, iy = (int)y0;
    const float fx = x - x0, fy = y - y0;
    const float ux = fx * fx * fx * (fx * (fx * 6.0f - 15.0f) + 10.0f);
    const float uy = fy * fy * fy * (fy * (fy * 6.0f - 15.0f) + 10.0f);
    const float n00 = HstArtGrad(ix, iy, seed, fx, fy);
    const float n10 = HstArtGrad(ix + 1, iy, seed, fx - 1.0f, fy);
    const float n01 = HstArtGrad(ix, iy + 1, seed, fx, fy - 1.0f);
    const float n11 = HstArtGrad(ix + 1, iy + 1, seed, fx - 1.0f, fy - 1.0f);
    const float a = n00 + (n10 - n00) * ux, b = n01 + (n11 - n01) * ux;
    return (a + (b - a) * uy) * 1.5f;
}
static float HstArtN01(float x, float y, unsigned seed) { return HstClampF(0.5f + 0.5f * HstArtNoise(x, y, seed), 0.0f, 1.0f); }
// Fractal sum, result roughly [-1, 1] (mostly within +-0.5).
static float HstArtFbm(float x, float y, int oct, unsigned seed) {
    float s = 0.0f, a = 0.5f, n = 0.0f;
    for (int i = 0; i < oct; ++i) {
        s += a * HstArtNoise(x, y, seed + (unsigned)i * 1013u);
        n += a;
        const float nx = 1.6f * x - 1.2f * y, ny = 1.2f * x + 1.6f * y;
        x = nx + 3.1f; y = ny + 1.7f; a *= 0.5f;
    }
    return s / n;
}
// Cellular noise: f1 = distance to nearest feature point, (ox, oy) = vector from the feature
// point to the sample, edge = distance to the nearest cell border, id = hash of the cell.
typedef struct { float f1, ox, oy, edge; unsigned id; } HstArtCell;
static HstArtCell HstArtVoronoi(float x, float y, unsigned seed, int wantEdge) {
    const float bx = floorf(x), by = floorf(y);
    const int ix = (int)bx, iy = (int)by;
    const float fx = x - bx, fy = y - by;
    float f1 = 8.0f, mx = 0.0f, my = 0.0f; int mi = 0, mj = 0; unsigned id = 0;
    for (int j = -1; j <= 1; ++j)
        for (int i = -1; i <= 1; ++i) {
            const unsigned h = HstArtHashU(ix + i, iy + j, seed);
            const float ox = (float)i + 0.1f + 0.8f * (float)(h & 0xffffu) * (1.0f / 65535.0f) - fx;
            const float oy = (float)j + 0.1f + 0.8f * (float)(h >> 16) * (1.0f / 65535.0f) - fy;
            const float dd = ox * ox + oy * oy;
            if (dd < f1) { f1 = dd; mx = ox; my = oy; mi = i; mj = j; id = h; }
        }
    float e = 8.0f;
    if (wantEdge)
        for (int j = -1; j <= 1; ++j)
            for (int i = -1; i <= 1; ++i) {
                if (i == 0 && j == 0) continue;
                const int ci = mi + i, cj = mj + j;
                const unsigned h = HstArtHashU(ix + ci, iy + cj, seed);
                const float ox = (float)ci + 0.1f + 0.8f * (float)(h & 0xffffu) * (1.0f / 65535.0f) - fx;
                const float oy = (float)cj + 0.1f + 0.8f * (float)(h >> 16) * (1.0f / 65535.0f) - fy;
                const float dx = ox - mx, dy = oy - my, l2 = dx * dx + dy * dy;
                if (l2 < 1e-6f) continue;
                const float v = (0.5f * (ox + mx) * dx + 0.5f * (oy + my) * dy) / sqrtf(l2);
                if (v < e) e = v;
            }
    HstArtCell c; c.f1 = sqrtf(f1); c.ox = -mx; c.oy = -my; c.edge = e; c.id = id;
    return c;
}
// Distance from p to segment a-b; t receives the 0..1 position along it.
static float HstArtSeg(float px, float py, float ax, float ay, float bx, float by, float *t_) {
    const float dx = bx - ax, dy = by - ay, qx = px - ax, qy = py - ay;
    const float l2 = dx * dx + dy * dy;
    (*t_) = l2 > 1e-8f ? HstClampF((qx * dx + qy * dy) / l2, 0.0f, 1.0f) : 0.0f;
    const float ex = qx - dx * (*t_), ey = qy - dy * (*t_);
    return sqrtf(ex * ex + ey * ey);
}
// Fades the halos to zero before the cell border (no atlas bleed): euclidean radius 30.4..31.4
// (only the outer halo at the arm-end corners is touched).
static float HstArtEdgeFade(float x, float y) {
    return 1.0f - HstSmooth(30.4f, 31.4f, sqrtf(x * x + y * y));
}
// Outward unit normal of the plus outline (finite differences of the SDF).
static void HstArtPlusNormal(float x, float y, float *nx_, float *ny_) {
    const float e = 0.06f;
    (*nx_) = HstPlus(x + e, y) - HstPlus(x - e, y);
    (*ny_) = HstPlus(x, y + e) - HstPlus(x, y - e);
    const float l = sqrtf((*nx_) * (*nx_) + (*ny_) * (*ny_));
    if (l > 1e-6f) { (*nx_) /= l; (*ny_) /= l; } else { (*nx_) = 0.0f; (*ny_) = -1.0f; }
}

// the scratches at (x, y): + brightening, - darkening
static float HstArtScratchAt(const HstArt *A, float x, float y, float w)
{
    float v = 0.0f;
    for (int i = 0; i < A->nscr; ++i) {
        const HstArtScr s = A->scr[i];
        if (x < s.x0 || x > s.x1 || y < s.y0 || y > s.y1) continue;
        float t1, t2;
        const float d1 = HstArtSeg(x, y, s.ax, s.ay, s.mx, s.my, &t1), d2 = HstArtSeg(x, y, s.mx, s.my, s.bx, s.by, &t2);
        const float d = d1 < d2 ? d1 : d2, t = d1 < d2 ? 0.5f * t1 : 0.5f + 0.5f * t2;
        const float taper = sqrtf(HstClampF(4.0f * t * (1.0f - t), 0.0f, 1.0f));
        const float c = HstCov(d - s.hw * (0.4f + 0.6f * taper), w) * taper;
        v += s.lit * c;
    }
    return HstClampF(v, -0.8f, 1.2f);
}

// scratched blue steel: colour at (x, y); bright = overall level, k = scratch strength
static void HstArtSteel(const HstArt *A, float x, float y, float w, float bright, float k, float *r_, float *g_, float *b_)
{
    // cloudy mottling: big pale clouds (brighter to the upper right like the reference), darker edges
    const float cloud = HstArtFbm(x * 0.035f + 1.3f, y * 0.035f, 4, 931u);
    const float wisp = HstArtFbm(x * 0.11f, y * 0.11f + 4.0f, 4, 933u);
    float L = 0.50f + 0.34f * cloud + 0.10f * wisp + 0.004f * (x - y);
    L += 0.025f * HstArtNoise(x * 1.7f, y * 1.7f, 935u);  // grain
    const float pale = HstSmooth(0.55f, 0.95f, L);         // the pale patches lose their blue
    // specks and pits
    const HstArtCell sp = HstArtVoronoi(x * 0.85f, y * 0.85f, 937u, 0);
    if (HstArtH01(sp.id * 2246822519u) < 0.10f) L *= 1.0f - 0.45f * (1.0f - HstSmooth(0.04f, 0.13f, sp.f1));
    const float sc = HstArtScratchAt(A, x, y, w) * k;
    L = HstClampF(L * bright, 0.0f, 1.0f);
    (*r_) = L * HstArtMix(0.62f, 0.93f, pale);
    (*g_) = L * HstArtMix(0.82f, 0.97f, pale);
    (*b_) = L * HstArtMix(1.00f, 1.00f, pale);
    if (sc > 0.0f) {  // bright, slightly cold scratch lines
        (*r_) = HstArtMix((*r_), 0.92f, 0.55f * sc); (*g_) = HstArtMix((*g_), 0.97f, 0.55f * sc); (*b_) = HstArtMix((*b_), 1.0f, 0.55f * sc);
    } else {
        const float dk = 1.0f + 0.5f * sc;
        (*r_) *= dk; (*g_) *= dk; (*b_) *= dk;
    }
}

// dried blood and grime over a colour: stains (more toward the bottom), runs below them, a few spatter dots
static void HstArtBlood(float x, float y, float amount, float *r_, float *g_, float *b_)
{
    const float st = HstArtFbm(x * 0.075f + 6.0f, y * 0.075f, 4, 951u) + 0.10f * HstSmooth(-10.0f, 30.0f, y);
    float blood = HstSmooth(0.20f, 0.30f, st);
    const float edge = HstSmooth(0.17f, 0.21f, st) * (1.0f - HstSmooth(0.24f, 0.31f, st));  // darker dried rim
    // runs: under the stains, thin and wavy
    const float above = HstSmooth(0.18f, 0.28f, HstArtFbm(x * 0.075f + 6.0f, (y - 5.0f) * 0.075f, 4, 951u));
    const float run = HstSmooth(0.55f, 0.85f, HstArtN01(x * 0.9f + 0.4f * HstArtNoise(y * 0.2f, 1.0f, 953u), y * 0.04f, 955u));
    blood = fmaxf(blood, above * run * 0.85f);
    // spatter
    const HstArtCell c = HstArtVoronoi(x * 0.45f, y * 0.45f, 957u, 0);
    if (HstArtH01(c.id * 3266489917u) < 0.12f) {
        const float rr = 0.10f + 0.18f * HstArtH01(c.id * 2654435761u);
        blood = fmaxf(blood, 1.0f - HstSmooth(rr * 0.7f, rr, c.f1));
    }
    blood *= amount;
    const float dry = HstArtN01(x * 0.6f, y * 0.6f, 959u);
    const float br = HstArtMix(0.20f, 0.30f, dry), bg = HstArtMix(0.035f, 0.06f, dry), bb = HstArtMix(0.035f, 0.05f, dry);
    const float k = (0.55f + 0.15f * dry) * blood;  // dried, partly worn off
    (*r_) = HstArtMix((*r_), br * (1.0f - 0.35f * edge), k);
    (*g_) = HstArtMix((*g_), bg, k);
    (*b_) = HstArtMix((*b_), bb, k);
    // grime: brown-black dirt in the low areas of the cloud field
    const float grime = HstSmooth(0.05f, 0.40f, -HstArtFbm(x * 0.05f + 2.0f, y * 0.05f, 3, 961u)) * 0.45f * amount;
    (*r_) *= 1.0f - 0.55f * grime; (*g_) *= 1.0f - 0.62f * grime; (*b_) *= 1.0f - 0.70f * grime;
}

static HstPm HstArtGrBody(const HstArt *A, float x, float y, float w) {
    const float d = HstPlus(x, y);
    if (d > w) return HstArtZero();
    const float a = 0.85f * HstCov(d, w);
    float r, g, b;
    HstArtSteel(A, -x, y + 3.0f, w, 0.30f, 0.55f, &r, &g, &b);  // the same steel, mirrored, dark
    HstArtBlood(x + 3.0f, y + 9.0f, 1.0f, &r, &g, &b);
    const float in = HstSmooth(0.0f, 4.0f, -d);
    r *= 0.55f + 0.45f * in; g *= 0.55f + 0.45f * in; b *= 0.55f + 0.45f * in;
    return HstRgba(r, g, b, a);
}

static HstPm HstArtGrMetal(const HstArt *A, float x, float y, float w) {
    const float d = HstPlus(x, y) + HST_WALL;
    if (d > w) return HstArtZero();
    const float a = 0.98f * HstCov(d, w);
    float r, g, b;
    HstArtSteel(A, x, y, w, 1.0f, 1.0f, &r, &g, &b);
    HstArtBlood(x, y, 0.75f, &r, &g, &b);
    // worn toward the frame: darker, dirtier edge, a soft bevel catching the light top-left
    float nx, ny; HstArtPlusNormal(x, y, &nx, &ny);
    const float edge = 1.0f - HstSmooth(0.0f, 3.2f, -d);
    const float k = (1.0f - 0.45f * edge) * (1.0f + 0.25f * edge * HstClampF(-0.6f * nx - 0.8f * ny, -1.0f, 1.0f));
    return HstRgba(HstClampF(r * k, 0.0f, 1.0f), HstClampF(g * k, 0.0f, 1.0f), HstClampF(b * k, 0.0f, 1.0f), a);
}

static HstPm HstArtGrOver(const HstArt *A, float x, float y, float w) {
    const float d0 = HstPlus(x, y);
    if (d0 > 3.6f || d0 < -HST_WALL - 0.7f) return HstArtZero();
    HstPm out = HstArtZero();
    const float din = d0 + HST_WALL;                  // 0 at the inner edge of the frame
    // 1. a soft dark halo outside
    if (d0 > 0.4f) {
        const float gn = HstArtN01(x * 0.19f, y * 0.19f, 971u);
        out = HstRgba(0.015f, 0.012f, 0.012f, 0.55f * (0.75f + 0.25f * gn) * (1.0f - HstSmooth(0.9f, 3.45f, d0)));
    }
    // 2. thin dark inner lip on the plate
    if (din < 0.0f) {
        const float la = 0.65f * HstSmooth(-0.6f, 0.0f, din);
        return HstArtScale(HstRgba(0.03f, 0.025f, 0.025f, la), HstArtEdgeFade(x, y));
    }
    // 3. the bar: din 0 .. 2.7 (d0 -1.7 .. +1.0), its outer edge chipped
    const float chip = 0.35f * HstSmooth(0.15f, 0.55f, HstArtFbm(x * 0.35f, y * 0.35f, 3, 973u));
    const float sa = HstCov(d0 - 1.0f + chip, w) * HstClampF(din / w + 0.5f, 0.0f, 1.0f);
    if (sa > 0.0f) {
        float nx, ny; HstArtPlusNormal(x, y, &nx, &ny);
        const float ndl = -0.6f * nx - 0.8f * ny;
        const float t = HstClampF(din / 2.7f, 0.0f, 1.0f);
        float shade = 0.88f + 0.20f * (t - 0.5f) * 2.0f * ndl;
        shade += 0.40f * HstSmooth(0.78f, 0.96f, t) * ndl;
        shade -= 0.40f * (1.0f - HstSmooth(0.04f, 0.20f, t)) * ndl;
        float r, g, b;
        HstArtSteel(A, y * 1.05f, -x * 1.05f, w * 1.05f, 0.72f, 1.0f, &r, &g, &b);  // turned: its scratches differ
        HstArtBlood(x - 7.0f, y + 2.0f, 0.8f, &r, &g, &b);
        const float crest = expf(-((t - 0.84f) / 0.04f) * ((t - 0.84f) / 0.04f)) * HstClampF(ndl * 0.8f + 0.35f, 0.0f, 1.0f);
        r = HstClampF(r * shade + 0.25f * crest, 0.0f, 1.0f);
        g = HstClampF(g * shade + 0.25f * crest, 0.0f, 1.0f);
        b = HstClampF(b * shade + 0.26f * crest, 0.0f, 1.0f);
        out = HstPmOver(HstRgba(r, g, b, sa), out);
    }
    return HstArtScale(out, HstArtEdgeFade(x, y));
}

// ---- part 3: ember / flake sprite sheet ----
// Sprite intensity window: everything is gone by 6.9 units from the sprite centre.
static float HstArtWin(float r) { return 1.0f - HstSmooth(5.4f, 6.9f, r); }

static float HstArtEmber(int k, float lx, float ly) {   // greyscale intensity 0..1
    const float r = sqrtf(lx * lx + ly * ly);
    float I = 0.0f;
    switch (k) {
    case 0: {   // round glowing core with a soft halo
        I = 1.15f * expf(-r * r / 1.1f) + 0.45f * expf(-r * r / 7.0f) + 0.12f * expf(-r * r / 22.0f);
        break; }
    case 1: {   // small irregular ember
        const float rr = r * (1.0f + 0.35f * HstArtNoise(lx * 0.9f + 3.0f, ly * 0.9f, 601u));
        I = 1.1f * expf(-rr * rr / 0.55f) + 0.35f * expf(-rr * rr / 3.5f) + 0.08f * expf(-r * r / 12.0f);
        break; }
    case 2: case 3: case 6: {   // spark streaks: tapered, brightest at the head
        const float ang = 0.0f; 
        const float c = cosf(ang), s = sinf(ang);
        float u = lx * c + ly * s, v = -lx * s + ly * c;
        float len = k == 2 ? 4.2f : 5.2f;
        if (k == 6) { v += 0.09f * u * u - 0.8f; len = 4.6f; }   // curved trail
        const float t = HstClampF((u + len) / (2.0f * len), 0.0f, 1.0f);
        const float du = u < -len ? u + len : (u > len ? u - len : 0.0f);
        const float hw = (k == 3 ? 0.16f : 0.24f) + 0.30f * t * t;
        const float dd = sqrtf(du * du + v * v);
        I = (0.25f + 0.85f * t * t) * expf(-(dd / hw) * (dd / hw) * 0.7f);
        const float hx = u - len * 0.92f;
        I += 0.9f * expf(-(hx * hx + v * v) / 0.35f) + 0.22f * expf(-(hx * hx + v * v) / 3.0f);
        break; }
    case 4: {   // glowing chunk of char: bright veins between darker cells
        const float f = 3.9f - r + 1.7f * HstArtFbm(lx * 0.45f, ly * 0.45f, 3, 603u);
        const float mask = HstSmooth(-0.2f, 1.0f, f);
        const HstArtCell c = HstArtVoronoi(lx * 0.9f + 11.0f, ly * 0.9f, 605u, 1);
        const float vein = 1.0f - HstSmooth(0.02f, 0.18f, c.edge);
        I = mask * (0.30f + 0.70f * vein) * (0.75f + 0.25f * HstSmooth(0.0f, 2.5f, f)) + 0.10f * expf(-r * r / 14.0f);
        break; }
    case 5: {   // cluster of tiny sparks
        static const float P[5][3] = { { -2.2f, -1.4f, 0.45f }, { 1.6f, -2.6f, 0.32f }, { 0.4f, 1.2f, 0.55f }, { 3.0f, 1.8f, 0.28f }, { -1.8f, 2.9f, 0.30f } };
        for (int i = 0; i < 5; ++i) {
            const float ex = lx - P[i][0], ey = ly - P[i][1], e2 = ex * ex + ey * ey, s2 = P[i][2] * P[i][2];
            I += expf(-e2 / s2) + 0.25f * expf(-e2 / (9.0f * s2));
        }
        break; }
    default: {  // 7: flickering ember with a ragged corona
        const float ang = atan2f(ly, lx);
        const float rag = 1.0f + 0.45f * HstArtNoise(cosf(ang) * 1.8f + 5.0f, sinf(ang) * 1.8f, 607u);
        const float rr = r / rag;
        I = 1.0f * expf(-rr * rr / 0.8f) + 0.5f * expf(-rr * rr / 4.5f) * (0.7f + 0.3f * HstArtN01(lx * 1.3f, ly * 1.3f, 609u));
        break; }
    }
    return HstClampF(I, 0.0f, 1.0f) * HstArtWin(r);
}

static HstPm HstArtFlake(int k, float lx, float ly, float w) {
    const unsigned hs = HstArtHashU(k, 3, 701u);
    const float rot = HstArtH01(hs) * 6.2831853f, c = cosf(rot), s = sinf(rot);
    const float u = lx * c + ly * s, v = -lx * s + ly * c;
    const float r = sqrtf(lx * lx + ly * ly);
    if (r > 6.9f) return HstArtZero();
    float sd, shade, glowSide;
    if (k < 12) {
        // irregular flat flake: noisy ellipse, a curl highlight band across it
        const float ax = 4.6f - 0.5f * (float)(k - 8), ay = 2.3f + 0.35f * (float)(k & 1);
        const float eu = u / ax, ev = v / ay, er = sqrtf(eu * eu + ev * ev);
        const float th = atan2f(ev, eu);
        const float rag = 1.0f + 0.28f * HstArtNoise(cosf(th) * 1.6f + (float)k, sinf(th) * 1.6f, 703u)
                               + 0.08f * HstArtNoise(cosf(th) * 5.0f, sinf(th) * 5.0f + (float)k, 704u);
        sd = (er - rag) * ay;
        shade = 0.55f + 0.5f * HstSmooth(-0.6f, 0.9f, ev) * (1.0f - HstSmooth(0.5f, 1.0f, ev)) + 0.25f * eu;
        glowSide = HstSmooth(0.1f, 0.9f, -ev);           // the lower side burns
    } else {
        // curled shaving: Archimedean spiral ribbon, tapering
        const float r0 = 1.1f, b = 0.74f, tmax = 5.2f + 0.45f * (float)(k - 12);
        const float th = atan2f(v, u) + 3.14159265f;      // 0 .. 2pi
        sd = 9.0f; float tt = 0.0f, side = 0.0f;
        for (int n = 0; n < 2; ++n) {
            const float tn = th + 6.2831853f * (float)n;
            if (tn > tmax) break;
            const float rs = r0 + b * tn, hw = 0.85f - 0.45f * (tn / tmax);
            const float dd = fabsf(r - rs) - hw;
            if (dd < sd) { sd = dd; tt = tn / tmax; side = (r - rs) / hw; }
        }
        shade = 0.55f + 0.45f * cosf(tt * 9.0f) * 0.5f + 0.25f * side;
        glowSide = HstSmooth(0.70f, 0.98f, tt) * HstSmooth(0.0f, 0.9f, side);
    }
    const float cov = HstCov(sd, w);
    HstPm out = HstArtZero();
    // hot glow just outside the burning edge
    const float glow = glowSide * (1.0f - HstSmooth(0.0f, 0.9f, sd)) * (sd > 0.0f ? 1.0f : 0.0f);
    out = HstRgba(1.0f, 0.55f, 0.16f, 0.45f * glow);
    if (cov > 0.0f) {
        const float rn = HstArtN01(lx * 1.3f + (float)k * 7.0f, ly * 1.3f, 707u);
        float steelBits = HstSmooth(0.55f, 0.75f, HstArtN01(lx * 0.7f, ly * 0.7f + (float)k * 5.0f, 709u));
        if (k >= 12) steelBits = 0.45f + 0.55f * steelBits;      // shavings are freshly torn steel
        float cr = HstArtMix(0.20f, 0.42f, rn), cg = HstArtMix(0.095f, 0.20f, rn), cb = HstArtMix(0.05f, 0.09f, rn);
        cr = HstArtMix(cr, 0.36f, steelBits * 0.7f); cg = HstArtMix(cg, 0.34f, steelBits * 0.7f); cb = HstArtMix(cb, 0.33f, steelBits * 0.7f);
        const float sk = HstClampF(shade, 0.2f, 1.4f);
        cr *= sk; cg *= sk; cb *= sk;
        // char-blackened toward the hot rim, then the glowing rim itself
        const float rim = glowSide * (1.0f - HstSmooth(0.0f, 0.75f, -sd));
        const float charK = glowSide * (1.0f - HstSmooth(0.5f, 1.8f, -sd));
        cr *= 1.0f - 0.6f * charK; cg *= 1.0f - 0.6f * charK; cb *= 1.0f - 0.6f * charK;
        cr = HstArtMix(cr, 1.0f, rim); cg = HstArtMix(cg, 0.62f, rim); cb = HstArtMix(cb, 0.22f, rim);
        out = HstPmOver(HstRgba(HstClampF(cr, 0.0f, 1.0f), HstClampF(cg, 0.0f, 1.0f), HstClampF(cb, 0.0f, 1.0f), 0.95f * cov), out);
    }
    return HstArtScale(out, HstArtWin(r));
}

static HstPm HstArtGrSheet(float x, float y, float w) {
    int col = (int)floorf((x + 32.0f) / 16.0f), row = (int)floorf((y + 32.0f) / 16.0f);
    col = col < 0 ? 0 : (col > 3 ? 3 : col); row = row < 0 ? 0 : (row > 3 ? 3 : row);
    const int k = row * 4 + col;
    const float lx = x - (-24.0f + 16.0f * (float)col), ly = y - (-24.0f + 16.0f * (float)row);
    if (lx * lx + ly * ly > 7.0f * 7.0f) return HstArtZero();
    if (k < 8) {
        const float I = HstArtEmber(k, lx, ly);
        HstPm o = { I, I, I, 0.15f * I };
        return o;
    }
    return HstArtFlake(k, lx, ly, w);
}

static HstPm HstBakeGrunge(const HstArt *A, int part, float x, float y, float w) {
    if (part == 0) return HstArtGrBody(A, x, y, w);
    if (part == 1) return HstArtGrMetal(A, x, y, w);
    if (part == 2) return HstArtGrOver(A, x, y, w);
    return HstArtGrSheet(x, y, w);
}

// ------------------------------------------------------------------------------------------
// ABSTRACT -- transparent leaded stained glass on the fixed 10 x 10 pane grid
// ------------------------------------------------------------------------------------------
#define HST_ART_U0 (-26.3f)
#define HST_ART_PS (5.26f)
#define HST_ART_LEAD (0.29f)

// Pane lookup: index (i, j) and local coordinates (0..PS) inside it.
typedef struct { int i, j; float px, py, e; unsigned h; } HstArtPane;
static HstArtPane HstArtPaneAt(float x, float y) {
    HstArtPane p;
    p.i = (int)floorf((x - HST_ART_U0) / HST_ART_PS); p.j = (int)floorf((y - HST_ART_U0) / HST_ART_PS);
    p.i = p.i < 0 ? 0 : (p.i > 9 ? 9 : p.i); p.j = p.j < 0 ? 0 : (p.j > 9 ? 9 : p.j);
    p.px = x - (HST_ART_U0 + HST_ART_PS * (float)p.i); p.py = y - (HST_ART_U0 + HST_ART_PS * (float)p.j);
    const float ex = p.px < HST_ART_PS - p.px ? p.px : HST_ART_PS - p.px;
    const float ey = p.py < HST_ART_PS - p.py ? p.py : HST_ART_PS - p.py;
    p.e = ex < ey ? ex : ey;    // distance to the pane's own border (<0 outside the grid)
    p.h = HstArtHashU(p.i, p.j, 811u);
    return p;
}
// Lead came cross-section: near-black with a soft highlight along the came centre (the grid line).
static void HstArtLeadCol(float c, float x, float y, float *r_, float *g_, float *b_) {   // c = 0 centre .. 1 glass edge
    const float hi = 0.24f * expf(-(c / 0.42f) * (c / 0.42f));
    const float m = 0.85f + 0.3f * HstArtN01(x * 1.1f, y * 1.1f, 813u);
    (*r_) = (0.045f + hi) * m; (*g_) = (0.047f + hi) * m; (*b_) = (0.052f + hi * 1.04f) * m;
}

static HstPm HstArtAbBody(float x, float y, float w) {
    const float d = HstPlus(x, y);
    if (d > w) return HstArtZero();
    const float a0 = HstCov(d, w);
    const float m = HstArtFbm(x * 0.08f, y * 0.08f, 3, 821u);
    const float L = 0.055f + 0.025f * m;
    HstPm out = HstRgba(L * 0.95f, L, L * 1.1f, a0 * (0.25f + 0.04f * m));
    // ghost of the lead grid: a faint etched line (inside the inner plus only)
    const float di = d + HST_WALL;
    if (di < w) {
        const HstArtPane p = HstArtPaneAt(x, y);
        const float ga = HstCov(p.e - 0.30f, w) * HstCov(di, w);
        const float sh = HstCov(fabsf(p.e - 0.42f) - 0.10f, w) * HstCov(di, w);
        out = HstPmOver(HstRgba(0.0f, 0.0f, 0.0f, 0.10f * sh), out);
        out = HstPmOver(HstRgba(0.50f, 0.50f, 0.54f, 0.15f * ga * (0.8f + 0.4f * HstArtN01(x * 0.9f, y * 0.9f, 823u))), out);
    }
    return out;
}

// Internal shard line of a pane: returns the signed distance (units) of the line(s) and the
// shard index of the sample (0..2). type 0 = none, 1 = diagonal, 2 = arc, 3 = diagonal + arc.
static float HstArtShards(unsigned h, float px, float py, int *shard_) {
    const float S = HST_ART_PS;
    const int type = (int)((h >> 3) % 10u);   // 0..6: none, 7,8: diagonal, 9: arc
    (*shard_) = 0;
    float dl = 99.0f;
    if (type == 7 || type == 8) {
        const int anti = ((h >> 9) & 1u) != 0;
        const float off = (HstArtH01(h * 747796405u) - 0.5f) * 1.6f;
        const float v = anti ? (px + py - S + off) : (px - py + off);
        dl = fabsf(v) * 0.70710678f;
        if (v > 0.0f) (*shard_) = 1;
    }
    if (type == 9) {
        const int cn = (int)((h >> 12) & 3u);
        const float cx = (cn & 1) ? S : 0.0f, cy = (cn & 2) ? S : 0.0f;
        const float R = 2.6f + 1.6f * HstArtH01(h * 2891336453u);
        const float ex = px - cx, ey = py - cy, rr = sqrtf(ex * ex + ey * ey) - R;
        if (fabsf(rr) < dl) dl = fabsf(rr);
        if (rr < 0.0f) (*shard_) = 2;
    }
    return dl;
}

static HstPm HstArtPaneGlass(float x, float y, float w, HstArtPane p) {  // (U1: split from the plus mask: the menu panel uses it too)
    const unsigned h = p.h;
    const float S = HST_ART_PS;
    // per-pane lightness and a subtle hue drift (both mostly grey; the plugin tints)
    float lp = 0.64f + 0.36f * HstArtH01(h * 2654435761u);
    if (((h >> 25) & 3u) == 0u) lp *= 0.80f;                       // a few deeper panes
    const float hueA = 6.2831853f * HstArtH01(h * 1597334677u);
    // shards
    int shard; const float dl = HstArtShards(h, p.px, p.py, &shard);
    const unsigned hs = h ^ (0x9e3779b9u * (unsigned)(shard + 1));
    float L = lp;
    if (shard) L = HstClampF(lp + (HstArtH01(hs * 2246822519u) - 0.5f) * 0.40f, 0.56f, 0.98f);
    float ga = 0.03f * (HstArtH01(hs * 3266489917u) - 0.5f);    // alpha offset; brighter glass is denser
    // glass texture by type
    const int gt = (int)((h >> 20) & 3u);
    const float gx = x + 13.7f * (float)p.i, gy = y + 7.3f * (float)p.j;   // per-pane noise offset
    float tex = 0.0f, spec = 0.0f;
    if (gt == 0) {          // hammered: lit dimples
        const HstArtCell c = HstArtVoronoi(gx * 0.95f, gy * 0.95f, 831u, 0);
        tex = 0.22f * (-0.6f * c.ox - 0.8f * c.oy) * HstSmooth(0.0f, 0.6f, c.f1);
        spec = 0.20f * (1.0f - HstSmooth(0.0f, 0.16f, fabsf(c.f1 - 0.42f))) * HstClampF(-0.6f * c.ox - 0.8f * c.oy, 0.0f, 1.0f);
    } else if (gt == 1) {   // seedy: small bubbles in a gently waving sheet
        tex = 0.06f * HstArtNoise(gx * 0.5f, gy * 0.5f, 833u);
        const HstArtCell c = HstArtVoronoi(gx * 1.5f, gy * 1.5f, 835u, 0);
        if (HstArtH01(c.id * 2654435761u) < 0.30f) {
            const float br = (0.10f + 0.16f * HstArtH01(c.id * 1597334677u));
            const float rim = HstCov(fabsf(c.f1 - br) - 0.035f, w * 1.5f);
            tex += 0.30f * rim - 0.08f * HstCov(c.f1 - br, w * 1.5f);
            ga -= 0.08f * HstCov(c.f1 - br, w * 1.5f);
        }
    } else if (gt == 2) {   // streaky cathedral glass: wavy flow lines in a hashed direction
        const float an = 3.14159265f * HstArtH01(h * 374761393u), ca = cosf(an), sa = sinf(an);
        const float u = gx * ca + gy * sa, v = -gx * sa + gy * ca;
        const float wv = v * 0.9f + 1.2f * HstArtNoise(u * 0.22f, v * 0.22f, 837u);
        tex = 0.085f * sinf(wv * 3.14159265f) + 0.06f * HstArtNoise(u * 0.2f, v * 2.0f, 839u);
        ga += 0.03f * sinf(wv * 3.14159265f + 1.0f);
    } else {                // mottled / opalescent
        tex = 0.20f * HstArtFbm(gx * 0.45f, gy * 0.45f, 3, 841u);
        ga += 0.05f * HstArtFbm(gx * 0.30f + 4.0f, gy * 0.30f, 2, 843u);
    }
    // soft internal glow: brighter in the middle of the pane and toward the upper left
    const float cx = (p.px - 0.5f * S) / (0.5f * S), cy = (p.py - 0.5f * S) / (0.5f * S);
    float glow = 1.07f - 0.26f * (cx * cx + cy * cy) + 0.06f * HstClampF(-(x + y) / 40.0f, -1.0f, 1.0f);
    // window reflection: two soft diagonal sheen bands across the whole window
    const float v45 = (x + y) * 0.70710678f;
    const float q1 = (v45 + 13.0f) / 3.4f, q2 = (v45 + 4.0f) / 1.0f;
    const float refl = 0.12f * expf(-q1 * q1) + 0.07f * expf(-q2 * q2);
    glow += refl;
    ga += 0.25f * refl;
    // a thin bright refraction line just inside the came, a darker putty shadow next to it
    const float edgeShade = 1.0f - 0.14f * (1.0f - HstSmooth(HST_ART_LEAD, HST_ART_LEAD + 0.5f, p.e));
    const float refr = 0.16f * HstCov(fabsf(p.e - HST_ART_LEAD - 0.16f) - 0.06f, w) * HstClampF(0.5f - 0.5f * (cx + cy), 0.0f, 1.0f);
    L = HstClampF((L + tex) * glow * edgeShade + refr + spec, 0.55f, 1.0f);
    float r = L * (1.0f + 0.045f * cosf(hueA)), g = L * (1.0f + 0.045f * cosf(hueA - 2.094f)), b = L * (1.0f + 0.045f * cosf(hueA + 2.094f));
    r = HstClampF(r, 0.0f, 1.0f); g = HstClampF(g, 0.0f, 1.0f); b = HstClampF(b, 0.0f, 1.0f);
    ga = HstClampF(ga + 0.58f + 0.22f * HstSmooth(0.55f, 1.0f, L), 0.55f, 0.80f);
    HstPm out = HstRgba(r, g, b, ga);
    // internal shard lead (thinner), then the pane's half of the border came
    if (dl < 0.5f) {
        float lr, lg, lb; HstArtLeadCol(HstClampF(dl / 0.21f, 0.0f, 1.0f) * 0.9f, x, y, &lr, &lg, &lb);
        out = HstPmOver(HstRgba(lr, lg, lb, 0.95f * HstCov(dl - 0.21f, w)), out);
    }
    if (p.e < HST_ART_LEAD + w) {
        float lr, lg, lb; HstArtLeadCol(HstClampF(p.e / HST_ART_LEAD, 0.0f, 1.0f), x, y, &lr, &lg, &lb);
        out = HstPmOver(HstRgba(lr, lg, lb, 0.95f * HstCov(p.e - HST_ART_LEAD, w)), out);
        // solder at the grid crossings (each pane draws its quarter)
    }
    {
        const float qx = p.px < S - p.px ? p.px : S - p.px, qy = p.py < S - p.py ? p.py : S - p.py;
        const float jr = sqrtf(qx * qx + qy * qy);
        if (jr < 0.75f) {
            const float sc = HstCov(jr - 0.62f, w);
            const float sl = 0.20f + 0.20f * HstClampF(1.0f - jr / 0.62f, 0.0f, 1.0f);
            out = HstPmOver(HstRgba(sl * 0.95f, sl * 0.96f, sl, 0.95f * sc), out);
        }
    }
    return out;
}
static HstPm HstArtAbPanes(float x, float y, float w) {
    const float d = HstPlus(x, y) + HST_WALL;
    if (d > w) return HstArtZero();
    return HstArtScale(HstArtPaneGlass(x, y, w, HstArtPaneAt(x, y)), HstCov(d, w));
}

static HstPm HstArtAbOver(float x, float y, float w) {
    const float d = HstPlus(x, y);
    if (d > 3.6f || d < -HST_WALL - w) return HstArtZero();
    HstPm out = HstArtZero();
    // faint glow outside, gone by +3.5
    if (d > 0.0f) {
        const float g = 0.30f * expf(-d / 1.2f) * (1.0f - HstSmooth(2.4f, 3.45f, d)) * (0.85f + 0.15f * HstArtN01(x * 0.3f, y * 0.3f, 851u));
        out = HstRgba(0.88f, 0.88f, 0.92f, g);
        out = HstPmOver(HstRgba(0.0f, 0.0f, 0.0f, 0.28f * (1.0f - HstSmooth(0.0f, 0.7f, d))), out);
    }
    // heavy came on the wall band: rounded profile, soft highlight, oxidised patina
    const float ca = HstCov(d, w) * HstClampF((d + HST_WALL) / w + 0.5f, 0.0f, 1.0f);
    if (ca > 0.0f) {
        float nx, ny; HstArtPlusNormal(x, y, &nx, &ny);
        const float ndl = -0.6f * nx - 0.8f * ny;
        const float s = HstClampF((d + HST_WALL) / HST_WALL * 2.0f - 1.0f, -1.0f, 1.0f);   // -1 inner .. +1 outer
        const float hgt = sqrtf(HstClampF(1.0f - s * s, 0.0f, 1.0f));
        const float lit = HstClampF(0.55f * hgt + 0.75f * s * ndl, 0.0f, 1.0f);
        const float spec = expf(-((s * ndl - 0.45f) / 0.18f) * ((s * ndl - 0.45f) / 0.18f)) * HstClampF(fabsf(ndl) * 1.4f, 0.0f, 1.0f);
        const float pat = HstSmooth(0.0f, 0.3f, HstArtFbm(x * 0.18f, y * 0.18f, 3, 853u)) * 0.6f;
        float L = 0.07f + 0.17f * lit + 0.30f * spec;
        L = HstArtMix(L, L + 0.10f, pat);
        L *= 0.9f + 0.2f * HstArtN01(x * 1.5f, y * 1.5f, 855u);
        float r = L * 0.97f, g = L * 0.99f, b = L * 1.05f;
        // edges darker (came flange), crisp
        const float ek = 1.0f - 0.45f * HstSmooth(0.78f, 1.0f, fabsf(s));
        r *= ek; g *= ek; b *= ek;
        // solder blobs where the grid lead lines meet the came
        float gxd = 99.0f, gyd = 99.0f;
        {
            const float fx = (x - HST_ART_U0) / HST_ART_PS, fy = (y - HST_ART_U0) / HST_ART_PS;
            const float kx = floorf(fx + 0.5f), ky = floorf(fy + 0.5f);
            if (kx >= 1.0f && kx <= 9.0f) gxd = fabsf(fx - kx) * HST_ART_PS;
            if (ky >= 1.0f && ky <= 9.0f) gyd = fabsf(fy - ky) * HST_ART_PS;
        }
        const float gd = gxd < gyd ? gxd : gyd;
        const float dc = d + 0.85f;
        const float bs = sqrtf(gd * gd + dc * dc * 1.4f) - 0.85f;
        if (bs < w) {
            const float bc = HstCov(bs, w);
            const float bl = 0.26f + 0.16f * HstClampF(-bs / 0.85f, 0.0f, 1.0f) + 0.10f * HstClampF(-(nx + ny) * 0.5f, -1.0f, 1.0f);
            r = HstArtMix(r, bl * 0.97f, bc); g = HstArtMix(g, bl * 0.98f, bc); b = HstArtMix(b, bl, bc);
        }
        out = HstPmOver(HstRgba(HstClampF(r, 0.0f, 1.0f), HstClampF(g, 0.0f, 1.0f), HstClampF(b, 0.0f, 1.0f), 0.97f * ca), out);
    }
    return HstArtScale(out, HstArtEdgeFade(x, y));
}

// ---- part 3: cracks, one impact pattern per pane ----
static HstPm HstArtAbCracks(float x, float y, float w) {
    const float d = HstPlus(x, y) + HST_WALL;
    if (d > w) return HstArtZero();
    const float mask = HstCov(d, w);
    const HstArtPane p = HstArtPaneAt(x, y);
    if (p.e < HST_ART_LEAD) return HstArtZero();
    const float S = HST_ART_PS;
    const unsigned h = HstArtHashU(p.i, p.j, 911u);
    const float ix = 1.3f + (S - 2.6f) * HstArtH01(h * 2654435761u);
    const float iy = 1.3f + (S - 2.6f) * HstArtH01(h * 1597334677u);
    const int n = 5 + (int)((h >> 4) % 5u);
    const float a0 = 6.2831853f * HstArtH01(h * 374761393u);
    const float qx = p.px - ix, qy = p.py - iy, qr = sqrtf(qx * qx + qy * qy);
    float best = 99.0f, bestHw = 0.15f;
    float ringBest = 99.0f;
    float ex[10], ey[10], ox1[10], ox2[10], len[10];
    float cs[10], sn[10];
    for (int k = 0; k < n; ++k) {
        const unsigned hk = HstArtHashU(k, (int)(h & 0xffffu), 913u);
        const float an = a0 + 6.2831853f * ((float)k + 0.7f * (HstArtH01(hk) - 0.5f)) / (float)n;
        cs[k] = cosf(an); sn[k] = sinf(an);
        // distance from the impact to the pane border along the ray
        const float tx = cs[k] > 1e-4f ? (S - ix) / cs[k] : (cs[k] < -1e-4f ? -ix / cs[k] : 99.0f);
        const float ty = sn[k] > 1e-4f ? (S - iy) / sn[k] : (sn[k] < -1e-4f ? -iy / sn[k] : 99.0f);
        const float tb = tx < ty ? tx : ty;
        len[k] = tb * (0.65f + 0.6f * HstArtH01(hk * 2246822519u));
        ox1[k] = 0.26f * (HstArtH01(hk * 3266489917u) - 0.5f) * 2.0f;
        ox2[k] = 0.26f * (HstArtH01(hk * 668265263u) - 0.5f) * 2.0f;
        ex[k] = ix + cs[k] * len[k]; ey[k] = iy + sn[k] * len[k];
        // three-segment polyline with kinks
        const float L = len[k];
        const float p1x = ix + cs[k] * L * 0.33f - sn[k] * ox1[k], p1y = iy + sn[k] * L * 0.33f + cs[k] * ox1[k];
        const float p2x = ix + cs[k] * L * 0.66f - sn[k] * ox2[k], p2y = iy + sn[k] * L * 0.66f + cs[k] * ox2[k];
        float t, dd;
        dd = HstArtSeg(p.px, p.py, ix, iy, p1x, p1y, &t);           if (dd < best) { best = dd; bestHw = 0.17f - 0.02f * t; }
        dd = HstArtSeg(p.px, p.py, p1x, p1y, p2x, p2y, &t);         if (dd < best) { best = dd; bestHw = 0.15f - 0.02f * t; }
        dd = HstArtSeg(p.px, p.py, p2x, p2y, ex[k], ey[k], &t);     if (dd < best) { best = dd; bestHw = 0.13f - 0.05f * t; }
        // occasional short branch from the second kink
        if ((hk & 3u) == 0u) {
            const float ba = an + ((hk & 4u) ? 0.5f : -0.5f);
            const float bx = p2x + cosf(ba) * L * 0.35f, by = p2y + sinf(ba) * L * 0.35f;
            dd = HstArtSeg(p.px, p.py, p2x, p2y, bx, by, &t);       if (dd < best) { best = dd; bestHw = 0.10f - 0.05f * t; }
        }
    }
    // concentric ring fractures: chords between neighbouring radials
    const float R1 = 0.85f + 0.5f * HstArtH01(h * 2891336453u), R2 = 1.9f + 0.8f * HstArtH01(h * 1103515245u);
    const int two = ((h >> 11) & 1u) != 0;
    for (int ring = 0; ring < (two ? 2 : 1); ++ring) {
        const float R = ring == 0 ? R1 : R2;
        for (int k = 0; k < n; ++k) {
            const int k2 = (k + 1) % n;
            if (len[k] < R || len[k2] < R) continue;
            if (HstArtH01(HstArtHashU(k, ring, h)) > (ring == 0 ? 0.80f : 0.60f)) continue;
            const float o1 = (R < len[k] * 0.33f) ? ox1[k] * R / (len[k] * 0.33f) : ox1[k];
            const float o2 = (R < len[k2] * 0.33f) ? ox1[k2] * R / (len[k2] * 0.33f) : ox1[k2];
            const float ax = ix + cs[k] * R - sn[k] * o1, ay = iy + sn[k] * R + cs[k] * o1;
            const float bx = ix + cs[k2] * R - sn[k2] * o2, by = iy + sn[k2] * R + cs[k2] * o2;
            float t; const float dd = HstArtSeg(p.px, p.py, ax, ay, bx, by, &t);
            if (dd < ringBest) ringBest = dd;
        }
    }
    const float lineA = HstCov(best - bestHw, w);
    const float ringA = HstCov(ringBest - 0.11f, w);
    const float soft = 0.22f * (1.0f - HstSmooth(0.0f, 0.45f, (best < ringBest ? best : ringBest)));
    const float stress = 0.13f * expf(-qr / 1.1f) + 0.05f * (1.0f - HstSmooth(0.0f, R2, qr));
    const float crush = HstCov(qr - 0.30f, w);
    float a = lineA > ringA ? lineA : ringA;
    a = 0.92f * a;
    a = a + (1.0f - a) * soft;
    a = a + (1.0f - a) * stress;
    a = a + (1.0f - a) * 0.85f * crush;
    const float fade = HstSmooth(HST_ART_LEAD, HST_ART_LEAD + 0.25f, p.e);
    const float v = 0.93f + 0.07f * (lineA > ringA ? lineA : ringA);
    return HstArtScale(HstRgba(v, v, v * 1.01f > 1.0f ? 1.0f : v * 1.01f, HstClampF(a, 0.0f, 1.0f)), mask * fade);
}

static HstPm HstBakeAbstract(int part, float x, float y, float w) {
    if (part == 0) return HstArtAbBody(x, y, w);
    if (part == 1) return HstArtAbPanes(x, y, w);
    if (part == 2) return HstArtAbOver(x, y, w);
    return HstArtAbCracks(x, y, w);
}

// Flat (round 1)
static HstPm HstBakeFlat(int part, float x, float y, float w) {
    if (part != 2) {   // fill (part 0 reuses it: the plugin tints it dark and translucent)
        const float a = HstCov(HstPlus(x, y) + HST_WALL, w);
        return HstPm4(a, a, a, a);
    }
    const float d = HstPlus(x, y);
    if (d > 2.0f) return HstPm4(0.0f, 0.0f, 0.0f, 0.0f);
    const float band = HstCov(d, w) - HstCov(d + HST_WALL, w);       // the wall, -WALL..0
    const float edge = HstCov(d - 1.0f, w) - HstCov(d, w);           // 1 unit just outside
    const HstPm ring = { band, band, band, band };
    return HstPmOver(ring, HstRgba(0.0f, 0.0f, 0.0f, 0.45f * edge));
}
#define HST_CAU_TAU (6.28318531f)
#define HST_CAU_FRAMES 16
#define HST_CAU_CELL (6.4f)
#define HST_CAU_BMIN (0.45f)

// cos / sin of k*2*pi/16, used as per-point phase offsets so no trig is needed per feature point
static const float HST_CAU_C16[16] = { 1.0f, 0.92387953f, 0.70710678f, 0.38268343f, 0.0f, -0.38268343f, -0.70710678f, -0.92387953f,
                                       -1.0f, -0.92387953f, -0.70710678f, -0.38268343f, 0.0f, 0.38268343f, 0.70710678f, 0.92387953f };
static const float HST_CAU_S16[16] = { 0.0f, 0.38268343f, 0.70710678f, 0.92387953f, 1.0f, 0.92387953f, 0.70710678f, 0.38268343f,
                                       0.0f, -0.38268343f, -0.70710678f, -0.92387953f, -1.0f, -0.92387953f, -0.70710678f, -0.38268343f };

static unsigned HstCauHash(int x, int y, unsigned s) {
    unsigned h = (unsigned)x * 0x8da6b343u ^ (unsigned)y * 0xd8163841u ^ s * 0xcb1ab31fu;
    h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; h *= 0x297a2d39u; h ^= h >> 15;
    return h;
}
static float HstCauU(unsigned h) { return (float)(h & 0xffffu) * (1.0f / 65535.0f); }

typedef struct { float c1, s1, c2, s2; } HstCauTime;   // cos/sin of tau and 2*tau

// Animated feature point of lattice cell (cx, cy), in cell-local coordinates (0..1), plus a 4-bit
// "edge phase" id. Each point orbits its rest position on a small ellipse (1x per loop) plus a
// smaller 2x wobble, so the network ripples in place and the loop closes exactly.
static void HstCauPoint(int cx, int cy, unsigned seed, const HstCauTime *t, float *px, float *py, unsigned *ph) {
    const unsigned h0 = HstCauHash(cx, cy, seed), h1 = HstCauHash(cx, cy, seed + 0x7c3du);
    const float bx = 0.12f + 0.76f * HstCauU(h0), by = 0.12f + 0.76f * HstCauU(h0 >> 16);
    const int k1 = (int)(h1 & 15u), k2 = (int)((h1 >> 4) & 15u);
    const float dir = (h1 & 0x100u) ? 1.0f : -1.0f;
    const float r1 = 0.045f + 0.035f * HstCauU(h1 >> 16), r2 = 0.018f;
    const float ca = t->c1 * HST_CAU_C16[k1] - t->s1 * HST_CAU_S16[k1], sa = t->s1 * HST_CAU_C16[k1] + t->c1 * HST_CAU_S16[k1];
    const float cb = t->c2 * HST_CAU_C16[k2] - t->s2 * HST_CAU_S16[k2], sb = t->s2 * HST_CAU_C16[k2] + t->c2 * HST_CAU_S16[k2];
    *px = bx + r1 * ca + r2 * cb;
    *py = by + r1 * 0.8f * dir * sa - r2 * sb;
    *ph = (h1 >> 9) & 15u;
}

// One caustic network layer, in lattice coordinates. Multiplicatively weighted Voronoi (cell boundary
// where |x-pi|/wi = |x-pj|/wj), whose edges are circular arcs, so cells bulge like real caustic cells.
// Edge distance is the first-order estimate (Dk - D1) / |grad(Dk - D1)| from the three smallest
// weighted distances (4x4 search window around the nearest lattice corner). Each edge gets a
// brightness that pulses once per loop with a phase shared by both of its cells, so it is continuous
// across the edge. Result: the brighter of the two nearest Gaussian filaments, a knot where they meet,
// and a faint glow. sig = filament core width in lattice units. Weights breathe once per loop
// (they stay within 0.86..1.14).
static float HstCauLayerW(float x, float y, unsigned seed, const HstCauTime *t, float sig, float glowK, float knotAmp) {
    const float fx0 = floorf(x), fy0 = floorf(y);
    const int nx = (int)fx0, ny = (int)fy0;
    const float fx = x - fx0, fy = y - fy0;
    float D[3] = { 1e9f, 1e9f, 1e9f }, GX[3] = { 0, 0, 0 }, GY[3] = { 0, 0, 0 }; unsigned P[3] = { 0, 0, 0 };
    const int i0 = fx < 0.5f ? -2 : -1, j0 = fy < 0.5f ? -2 : -1;   // 4x4 window around the nearest corner
    for (int j = j0; j <= j0 + 3; ++j)
        for (int i = i0; i <= i0 + 3; ++i) {
            float ox, oy; unsigned ph; HstCauPoint(nx + i, ny + j, seed, t, &ox, &oy, &ph);
            const unsigned hw = HstCauHash(nx + i, ny + j, seed + 0x3e91u);
            const int kw = (int)(hw & 15u);
            const float wt = 0.92f + 0.16f * HstCauU(hw >> 8) + 0.06f * (t->c1 * HST_CAU_C16[kw] - t->s1 * HST_CAU_S16[kw]);
            const float rx = i + ox - fx, ry = j + oy - fy, l = sqrtf(rx * rx + ry * ry) + 1e-6f;
            const float d = l / wt, gx = -rx / (l * wt), gy = -ry / (l * wt);
            if (d < D[2]) {
                int k = 2;
                while (k > 0 && d < D[k - 1]) { D[k] = D[k - 1]; GX[k] = GX[k - 1]; GY[k] = GY[k - 1]; P[k] = P[k - 1]; --k; }
                D[k] = d; GX[k] = gx; GY[k] = gy; P[k] = ph;
            }
        }
    const float inv = 1.0f / (sig * sig);
    float e[2], b[2];
    for (int k = 0; k < 2; ++k) {
        const float ddx = GX[k + 1] - GX[0], ddy = GY[k + 1] - GY[0];
        e[k] = (D[k + 1] - D[0]) / (sqrtf(ddx * ddx + ddy * ddy) + 1e-4f);
        const unsigned q = (P[0] + P[k + 1]) & 15u;
        const float pulse = 0.5f + 0.5f * (t->c1 * HST_CAU_C16[q] - t->s1 * HST_CAU_S16[q]);
        b[k] = HST_CAU_BMIN + (1.0f - HST_CAU_BMIN) * pulse;
    }
    const float l0 = b[0] * expf(-e[0] * e[0] * inv), l1 = b[1] * expf(-e[1] * e[1] * inv);
    const float best = l0 > l1 ? l0 : l1;
    const float knot = expf(-(e[0] * e[0] + e[1] * e[1]) * inv * 0.45f) * 0.5f * (b[0] + b[1]);
    const float glow = expf(-e[0] * glowK) * b[0];
    return best + knotAmp * knot + 0.02f * glow;
}

static HstPm HstBakeCaustic(int frame, float x, float y, float w) {
    const HstPm none = { 0.0f, 0.0f, 0.0f, 0.0f };
    if (x * x + y * y > 31.5f * 31.5f) return none;
    const float dIn = HstPlus(x, y) + HST_WALL;          // < 0 inside the inner plus
    const float cov = HstCov(dIn, w);
    if (cov <= 0.0f) return none;
    const float mask = cov * HstSmooth(0.0f, 2.2f, -dIn + 0.25f * w);

    const int f = ((frame % HST_CAU_FRAMES) + HST_CAU_FRAMES) % HST_CAU_FRAMES;
    const float tau = HST_CAU_TAU * (float)f / (float)HST_CAU_FRAMES;
    HstCauTime t; t.c1 = cosf(tau); t.s1 = sinf(tau); t.c2 = cosf(2.0f * tau); t.s2 = sinf(2.0f * tau);

    // wavy domain warp: summed travelling sinusoids (integer time frequencies -> periodic)
    const float qx = x + 0.55f * sinf(0.41f * y + 0.19f * x + 1.3f) + 0.30f * sinf(0.37f * y - 0.27f * x + tau + 2.6f) + 0.16f * sinf(0.55f * (x - y) - 2.0f * tau + 0.4f)
                       + 0.28f * sinf(0.95f * y - 0.35f * x + 3.3f) + 0.10f * sinf(0.90f * y + 0.40f * x + tau + 1.1f);
    const float qy = y + 0.55f * sinf(0.43f * x - 0.17f * y + 2.1f) + 0.30f * sinf(0.39f * x + 0.25f * y - tau + 0.9f) + 0.16f * sinf(0.53f * (x + y) + 2.0f * tau + 5.0f)
                       + 0.28f * sinf(0.98f * x + 0.30f * y + 0.6f) + 0.10f * sinf(0.92f * x - 0.36f * y - tau + 4.2f);

    // slow field: filament width drifts across the surface (core FWHM 0.8..1.07 units, wider with knots/glow)
    const float wm = 0.5f + 0.5f * sinf(0.21f * x + 0.29f * y + tau + 0.7f) * sinf(0.33f * x - 0.16f * y - tau + 2.2f);
    const float sigU = sqrtf((0.48f + 0.16f * wm) * (0.48f + 0.16f * wm) + 0.04f * w * w);

    const float a = HstCauLayerW(qx / HST_CAU_CELL + 17.3f, qy / HST_CAU_CELL + 9.1f, 0x1a2bu, &t,
                                sigU / HST_CAU_CELL, 0.9f * HST_CAU_CELL, 0.35f);
    // second, larger and softer network (rotated, counter-warped): the faint broad shimmer under it
    const float c2 = HST_CAU_CELL * 1.35f;
    const float rx = 0.8f * qx - 0.6f * qy - 0.6f * sinf(0.35f * qy - tau + 1.7f), ry = 0.6f * qx + 0.8f * qy + 0.6f * sinf(0.35f * qx + tau + 4.4f);
    const float b = HstCauLayerW(rx / c2 - 5.7f, ry / c2 + 3.3f, 0x5e17u, &t, 1.6f / c2, 0.5f * c2, 0.3f);

    // travelling brightness swell: bands of light roll across the network once per loop
    const float sw = (sinf(0.19f * x + 0.12f * y - tau + 0.5f) + sinf(-0.09f * x + 0.22f * y - tau + 2.0f)
                      + 0.6f * sinf(0.26f * x - 0.21f * y + 2.0f * tau + 4.1f)) * (1.0f / 2.6f);
    const float M = 0.10f + 0.90f * HstSmooth(-0.50f, 0.85f, sw);

    const float shimmer = 0.014f * (1.0f + sinf(0.31f * x + 0.11f * y - tau + 0.3f) * sinf(0.08f * x - 0.37f * y + tau + 1.9f));

    float v = M * a + 0.05f * b + shimmer;
    v = HstClampF(v, 0.0f, 1.0f) * mask;
    const HstPm out = { v, v, v, 0.0f };
    return out;
}

static HstPm HstBakeTexel(const HstArt *A, int cell, float x, float y, float w)
{
    if (cell >= 6) { 
                      // 12 Flat liquid, 13 Flat outline, 14 Grunge embers, 15 Abstract cracks, 16..31 Flat caustic frames
        if (cell >= 16) return HstBakeCaustic(cell - 16, x, y, w);
        if (cell == 14) return HstBakeGrunge(A, 3, x, y, w);
        if (cell == 15) return HstBakeAbstract(3, x, y, w);
        if (cell <= 8) return HstBakeGrunge(A, cell - 6, x, y, w);
        if (cell <= 11) return HstBakeAbstract(cell - 9, x, y, w);
        return HstBakeFlat(cell == 12 ? 1 : 2, x, y, w);
    }
    if (cell == 1) {  // liquid fill mask, greyscale shading
        const float d = HstPlus(x, y) + HST_WALL, a = HstCov(d, w);
        float s = 0.74f + 0.26f * HstSmooth(0.0f, 6.0f, -d);
        s *= 1.0f + 0.10f * HstClampF(-(x + y) / 40.0f, -1.0f, 1.0f);
        s = HstClampF(s, 0.0f, 1.0f);
        return HstRgba(s, s, s, a);
    }
    if (cell == 2) {  // frosted glass body
        const float d = HstPlus(x, y);
        const float a = HstCov(d, w) * (0.50f + 0.20f * (1.0f - HstSmooth(0.0f, HST_WALL + 2.5f, -d)));
        const float top = HstClampF(0.5f - y / 56.0f, 0.0f, 1.0f);
        return HstRgba(0.20f + 0.07f * top, 0.17f + 0.05f * top, 0.23f + 0.07f * top, a);
    }
    if (cell == 3) {  // outline, halo, glass wall, rim light, glints
        const float d = HstPlus(x, y), e = 0.05f;
        float gx = HstPlus(x + e, y) - HstPlus(x - e, y), gy = HstPlus(x, y + e) - HstPlus(x, y - e);
        float n = sqrtf(gx * gx + gy * gy);
        if (n < 1e-6f) n = 1e-6f;
        gx /= n; gy /= n;
        HstPm o = { 0, 0, 0, 0 };
        o = HstPmOver(HstRgba(0.0f, 0.0f, 0.0f, 0.50f * HstClampF(1.0f - d / 2.4f, 0.0f, 1.0f) * (1.0f - HstCov(d, w))), o);
        o = HstPmOver(HstRgba(0.97f, 0.90f, 0.95f, 0.92f * HstClampF(HstCov(d, w) - HstCov(d + 1.1f, w), 0.0f, 1.0f)), o);
        o = HstPmOver(HstRgba(1.0f, 1.0f, 1.0f, 0.22f * HstCov(fabsf(d + HST_WALL) - 0.22f, w)), o);
        const float f = HstClampF(((gx * -0.6f + gy * -0.8f) - 0.15f) / 0.6f, 0.0f, 1.0f);
        o = HstPmOver(HstRgba(1.0f, 1.0f, 1.0f, 0.42f * HstCov(fabsf(d + 3.0f) - 0.55f, w) * f), o);
        const float e1 = sqrtf(((x + 4.6f) / 1.5f) * ((x + 4.6f) / 1.5f) + ((y + 20.5f) / 3.6f) * ((y + 20.5f) / 3.6f));
        o = HstPmOver(HstRgba(1.0f, 1.0f, 1.0f, 0.55f * (1.0f - HstSmooth(0.55f, 1.0f, e1))), o);
        const float e2 = sqrtf((x + 4.6f) * (x + 4.6f) + (y + 14.2f) * (y + 14.2f));
        o = HstPmOver(HstRgba(1.0f, 1.0f, 1.0f, 0.45f * (1.0f - HstSmooth(0.4f, 1.0f, e2))), o);
        return o;
    }
    if (cell == 4) {  // soft glow of the plus (additive)
        const float d = HstPlus(x, y);
        float g = d < 0.0f ? 0.45f + 0.55f * HstSmooth(-6.0f, 0.0f, d) : expf(-d / 2.7f);
        g *= 1.0f - HstSmooth(9.0f, 11.5f, d);
        return HstRgba(1.0f, 1.0f, 1.0f, g);
    }
    if (cell == 5) { 
        const float r = sqrtf(x * x + y * y), a = HstCov(r - 1.0f, w);
        float lum = 0.74f + 0.16f * (1.0f - HstSmooth(0.3f, 1.0f, r));
        lum *= 1.0f - 0.20f * HstSmooth(0.55f, 1.0f, r) * HstClampF(0.5f + (x + y) * 0.5f, 0.0f, 1.0f);
        const float hl = 1.0f - HstSmooth(0.08f, 0.38f, sqrtf((x + 0.36f) * (x + 0.36f) + (y + 0.38f) * (y + 0.38f)));
        lum += (1.0f - lum) * 0.85f * hl;
        return HstRgba(lum, lum, lum, a);
    }
    // cell 0: the chain ring, links centred at (i + 0.5) * step, face-on (even) and edge-on (odd) alternating
    const float step = 2.0f * HST_PI / HST_RING_N;
    float phi = atan2f(x, -y);
    if (phi < 0.0f) phi += 2.0f * HST_PI;
    const int i0 = (int)floorf(phi / step);
    float faceC = 0.0f, faceL = 0.0f, faceD = 1e9f, edgeC = 0.0f, edgeL = 0.0f, edgeD = 1e9f;
    for (int k = -1; k <= 1; ++k) {
        const int i = ((i0 + k) % HST_RING_N + HST_RING_N) % HST_RING_N;
        const float th = (i + 0.5f) * step, st = sinf(th), ct = cosf(th);
        const float px = x - HST_RING_R * st, py = y + HST_RING_R * ct;
        const float lx = px * ct + py * st, ly = px * st - py * ct;  // along the tangent (clockwise), radial outward
        float gxl, gyl;
        if ((i & 1) == 0) {
            const float d0 = HstCapsule(lx, ly, HST_LINK_A, HST_LINK_B);
            HstCapsuleGrad(lx, ly, HST_LINK_A, HST_LINK_B, &gxl, &gyl);
            const float dr = fabsf(d0 + HST_LINK_T * 0.5f) - HST_LINK_T * 0.5f, c = HstCov(dr, w);
            if (c > faceC) {
                faceC = c;
                faceL = HstTube(gxl * ct + gyl * st, gxl * st - gyl * ct, (d0 + HST_LINK_T * 0.5f) / (HST_LINK_T * 0.5f));
            }
            if (dr < faceD) faceD = dr;
        } else {
            const float de = HstCapsule(lx, ly, HST_LINK_A, HST_EDGE_HW), c = HstCov(de, w);
            HstCapsuleGrad(lx, ly, HST_LINK_A, HST_EDGE_HW, &gxl, &gyl);
            if (c > edgeC) {
                edgeC = c;
                edgeL = HstTube(gxl * ct + gyl * st, gxl * st - gyl * ct, 1.0f + de / HST_EDGE_HW);
            }
            if (de < edgeD) edgeD = de;
        }
    }
    const float sh = 0.55f * HstClampF(1.0f - edgeD / 1.8f, 0.0f, 1.0f), fl = faceL * (1.0f - sh);
    HstPm o = HstPmOver(HstRgba(edgeL, edgeL, edgeL, edgeC), HstRgba(fl, fl, fl, faceC));
    const float du = faceD < edgeD ? faceD : edgeD;
    return HstPmOver(o, HstRgba(0.0f, 0.0f, 0.0f, 0.45f * HstClampF(1.0f - du / 1.4f, 0.0f, 1.0f)));
}
// ---- end of the art ported from Playable Eileen

static void HstArtScratches(HstArt *A)                // (PE's HudSt2Scratches, into the caller's memory)
{
    int i, k;
    A->nscr = HST_ART_NSCR;
    for (i = 0; i < HST_ART_NSCR; ++i) {
        HstArtScr *s = &A->scr[i];
        float h[10], ang, len, cx, cy, bend;
        for (k = 0; k < 10; ++k) h[k] = HstArtH01(HstArtHashU(i, k, 911u));
        ang = h[0] < 0.40f ? -0.55f + 0.35f * (h[1] - 0.5f) : h[0] < 0.70f ? 0.12f * (h[1] - 0.5f) : h[0] < 0.85f ? 1.05f + 0.4f * (h[1] - 0.5f) : 6.2831853f * h[1];
        len = h[2] < 0.80f ? 2.0f + 9.0f * h[3] : 14.0f + 26.0f * h[3];
        cx = -34.0f + 68.0f * h[4], cy = -34.0f + 68.0f * h[5], bend = 0.25f * (h[6] - 0.5f);
        s->ax = cx - 0.5f * len * cosf(ang), s->ay = cy - 0.5f * len * sinf(ang), s->mx = cx, s->my = cy;
        s->bx = cx + 0.5f * len * cosf(ang + bend), s->by = cy + 0.5f * len * sinf(ang + bend);
        s->hw = 0.035f + 0.07f * h[7] * h[7];
        s->lit = h[8] < 0.82f ? 0.55f + 0.45f * h[9] : -0.6f;
        s->x0 = HstMinF(HstMinF(s->ax, s->mx), s->bx) - 0.4f, s->x1 = HstMaxF(HstMaxF(s->ax, s->mx), s->bx) + 0.4f;
        s->y0 = HstMinF(HstMinF(s->ay, s->my), s->by) - 0.4f, s->y1 = HstMaxF(HstMaxF(s->ay, s->my), s->by) + 0.4f;
    }
}
// The menu panel's surface at texel (x, y) of 512. Drawn mirrored side by side, so every edge continues itself.
static HstPm HstBakePanel(const HstArt *A, int style, int px, int py)
{
    const float u = ((float)px + 0.5f) / 512.0f, v = ((float)py + 0.5f) / 512.0f;
    if (style == HSS_GRUNGE) {                        // the plus's steel, dark, with old blood
        const float x = (u - 0.5f) * 68.0f, y = (v - 0.5f) * 68.0f;
        float r, g, b;
        HstArtSteel(A, x, y, 68.0f / 512.0f, 0.50f, 0.34f, &r, &g, &b);
        HstArtBlood(x * 0.8f + 9.0f, y * 0.8f - 4.0f, 1.0f, &r, &g, &b);
        return HstRgba(HstSat(r), HstSat(g), HstSat(b), 1.0f);
    }
    if (style == HSS_ABSTRACT) {                      // leaded panes, 8 x 8
        HstArtPane p;
        const float x = u * 8.0f * HST_ART_PS, y = v * 8.0f * HST_ART_PS;
        float ex, ey;
        p.i = (int)HstClampF(floorf(u * 8.0f), 0.0f, 7.0f), p.j = (int)HstClampF(floorf(v * 8.0f), 0.0f, 7.0f);
        p.px = x - (float)p.i * HST_ART_PS, p.py = y - (float)p.j * HST_ART_PS;
        ex = HstMinF(p.px, HST_ART_PS - p.px), ey = HstMinF(p.py, HST_ART_PS - p.py);
        p.e = HstMinF(ex, ey), p.h = HstArtHashU(p.i + 40, p.j + 7, 877u);
        return HstArtPaneGlass(x, y, 8.0f * HST_ART_PS / 512.0f, p);
    }
    {                                                 // Glass: a breath of frost, brighter in two slanted bands
        const float x = u * 26.0f, y = v * 26.0f, d = u * 0.8f + v * 0.6f;
        float i = 0.30f + 0.38f * HstArtFbm(x * 0.35f, y * 0.35f, 4, 881u) + 0.20f * HstArtNoise(x * 6.0f, y * 6.0f, 883u);
        i += 0.42f * expf(-(d - 0.42f) * (d - 0.42f) / 0.012f) + 0.22f * expf(-(d - 0.62f) * (d - 0.62f) / 0.002f);
        i = HstSat(i);
        return HstPm4(i, i, i, i);
    }
}

// ---- icons: strokes and solids on a 24 x 24 grid (y down), white
static float HstIcSeg(float x, float y, float ax, float ay, float bx, float by) { float t; return HstArtSeg(x, y, ax, ay, bx, by, &t); }
static float HstIcDot(float x, float y, float cx, float cy) { return sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy)); }
static float HstIcArc(float x, float y, float cx, float cy, float r, float a0, float a1)  // distance to an arc; angles as everywhere
{
    float a = atan2f(x - cx, -(y - cy));
    while (a < a0) a += 2.0f * HST_PI;
    if (a <= a1) return fabsf(HstIcDot(x, y, cx, cy) - r);
    return HstMinF(HstIcDot(x, y, cx + r * sinf(a0), cy - r * cosf(a0)), HstIcDot(x, y, cx + r * sinf(a1), cy - r * cosf(a1)));
}
static float HstIcBox(float x, float y, float cx, float cy, float hx, float hy, float r) { return HstRoundBox(x - cx, y - cy, hx, hy, r); }
static float HstIcTri(float x, float y, float ax, float ay, float bx, float by, float cx, float cy)  // corners clockwise on the screen
{
    float d = -99.0f, p[4][2];
    int i;
    p[0][0] = p[3][0] = ax, p[0][1] = p[3][1] = ay, p[1][0] = bx, p[1][1] = by, p[2][0] = cx, p[2][1] = cy;
    for (i = 0; i < 3; ++i) {
        const float ex = p[i + 1][0] - p[i][0], ey = p[i + 1][1] - p[i][1];
        d = HstMaxF(d, ((x - p[i][0]) * ey - (y - p[i][1]) * ex) / sqrtf(ex * ex + ey * ey));
    }
    return d;
}
static float HstIconDist(int icon, float x, float y)   // the signed distance to the icon's ink, in grid units
{
    const float hw = 0.95f;                           // half a stroke
    float d = 99.0f, e;
    int i;
    switch (icon) {
    case HSI_HAND:                                    // an open hand, solid
        d = HstIcBox(x, y, 12.2f, 16.2f, 4.6f, 4.5f, 2.6f);
        d = HstMinF(d, HstIcSeg(x, y, 8.8f, 14.0f, 7.9f, 6.3f) - 1.15f), d = HstMinF(d, HstIcSeg(x, y, 11.5f, 13.0f, 11.3f, 4.2f) - 1.15f);
        d = HstMinF(d, HstIcSeg(x, y, 14.2f, 13.0f, 14.7f, 5.0f) - 1.15f), d = HstMinF(d, HstIcSeg(x, y, 16.0f, 14.5f, 17.8f, 8.0f) - 1.05f);
        return HstMinF(d, HstIcSeg(x, y, 9.0f, 18.0f, 4.4f, 13.4f) - 1.25f);
    case HSI_EYE:
        e = HstMaxF(HstIcDot(x, y, 12.0f, 17.6f) - 11.2f, HstIcDot(x, y, 12.0f, 6.4f) - 11.2f);
        d = fabsf(e) - hw;
        e = HstMaxF(HstIcDot(x, y, 12.0f, 12.0f) - 3.3f, 1.1f - HstIcDot(x, y, 13.1f, 10.9f));
        return HstMinF(d, e);
    case HSI_HEART: {
        const float px = fabsf(x - 12.0f) / 15.6f, py = (20.6f - y) / 15.6f;
        if (px + py > 1.0f) return (sqrtf((px - 0.25f) * (px - 0.25f) + (py - 0.75f) * (py - 0.75f)) - 0.35355f) * 15.6f;
        e = 0.5f * HstMaxF(px + py, 0.0f);
        d = sqrtf(HstMinF(px * px + (py - 1.0f) * (py - 1.0f), (px - e) * (px - e) + (py - e) * (py - e)));
        return (px > py ? d : -d) * 15.6f; }
    case HSI_CAMERA:
        d = fabsf(HstIcBox(x, y, 12.0f, 13.4f, 9.0f, 6.2f, 1.8f)) - hw;
        d = HstMinF(d, HstIcBox(x, y, 12.0f, 6.5f, 3.4f, 1.6f, 0.8f));
        d = HstMinF(d, fabsf(HstIcDot(x, y, 12.0f, 13.5f) - 3.2f) - hw);
        return HstMinF(d, HstIcDot(x, y, 18.0f, 10.5f) - 0.95f);
    case HSI_PICTURE:                                 // the sun: brightness and filters
        d = HstIcDot(x, y, 12.0f, 12.0f) - 4.3f;
        for (i = 0; i < 8; ++i) {
            const float s = sinf((float)i * HST_PI / 4.0f), c = cosf((float)i * HST_PI / 4.0f);
            d = HstMinF(d, HstIcSeg(x, y, 12.0f + 7.2f * s, 12.0f + 7.2f * c, 12.0f + 9.6f * s, 12.0f + 9.6f * c) - hw);
        }
        return d;
    case HSI_ITEMS:                                   // a bag with a cross on it
        d = fabsf(HstIcBox(x, y, 12.0f, 14.2f, 7.8f, 6.2f, 1.8f)) - hw;
        d = HstMinF(d, HstIcArc(x, y, 12.0f, 7.6f, 3.3f, -0.5f * HST_PI, 0.5f * HST_PI) - hw);
        d = HstMinF(d, HstIcSeg(x, y, 12.0f, 11.8f, 12.0f, 16.8f) - 0.9f);
        return HstMinF(d, HstIcSeg(x, y, 9.5f, 14.3f, 14.5f, 14.3f) - 0.9f);
    case HSI_TRAVEL:                                  // a door on a floor
        d = fabsf(HstIcBox(x, y, 12.0f, 12.2f, 5.2f, 8.4f, 0.6f)) - hw;
        d = HstMinF(d, HstIcSeg(x, y, 3.4f, 20.6f, 20.6f, 20.6f) - hw);
        return HstMinF(d, HstIcDot(x, y, 14.6f, 12.8f) - 1.15f);
    case HSI_ENEMY:                                   // a skull
        d = HstMinF(HstIcDot(x, y, 12.0f, 10.2f) - 7.4f, HstIcBox(x, y, 12.0f, 17.6f, 4.0f, 3.4f, 1.0f));
        d = HstMaxF(d, 2.0f - HstIcDot(x, y, 8.9f, 11.0f)), d = HstMaxF(d, 2.0f - HstIcDot(x, y, 15.1f, 11.0f));
        d = HstMaxF(d, 0.75f - HstIcSeg(x, y, 12.0f, 13.9f, 12.0f, 15.0f));
        d = HstMaxF(d, 0.42f - HstIcSeg(x, y, 10.6f, 18.6f, 10.6f, 22.0f));
        return HstMaxF(d, 0.42f - HstIcSeg(x, y, 13.4f, 18.6f, 13.4f, 22.0f));
    case HSI_FRIEND:                                  // two people
        d = HstIcDot(x, y, 8.4f, 8.2f) - 3.1f;
        d = HstMinF(d, HstMaxF(HstIcDot(x, y, 8.4f, 19.2f) - 6.0f, y - 19.4f));
        e = HstMinF(HstIcDot(x, y, 16.4f, 9.0f) - 2.6f, HstMaxF(HstIcDot(x, y, 16.6f, 19.2f) - 5.0f, y - 19.4f));
        e = HstMaxF(e, -(HstMinF(HstIcDot(x, y, 8.4f, 8.2f) - 3.1f, HstIcDot(x, y, 8.4f, 19.2f) - 6.0f) - 1.2f));
        return HstMinF(d, e);
    case HSI_SETTINGS:                                // three sliders
        for (i = 0; i < 3; ++i) {
            const float yy = 6.0f + 6.0f * (float)i, kx = i == 0 ? 8.6f : i == 1 ? 15.6f : 10.6f;
            e = HstMaxF(HstIcSeg(x, y, 3.4f, yy, 20.6f, yy) - 0.85f, 3.0f - HstIcDot(x, y, kx, yy));
            d = HstMinF(d, HstMinF(e, fabsf(HstIcDot(x, y, kx, yy) - 1.7f) - 0.85f));
        }
        return d;
    case HSI_PIN:                                     // a map pin
        d = HstIcDot(x, y, 12.0f, 9.2f) - 6.2f;
        e = HstMaxF(fabsf(x - 12.0f) * 0.872f + (y - 21.6f) * 0.489f, 11.4f - y);
        return HstMaxF(HstMinF(d, e), 2.4f - HstIcDot(x, y, 12.0f, 9.2f));
    case HSI_BACK:
        d = HstMinF(HstIcSeg(x, y, 4.6f, 12.0f, 19.8f, 12.0f), HstIcSeg(x, y, 4.6f, 12.0f, 10.8f, 5.8f));
        return HstMinF(d, HstIcSeg(x, y, 4.6f, 12.0f, 10.8f, 18.2f)) - 1.15f;
    case HSI_CLOSE: return HstMinF(HstIcSeg(x, y, 5.6f, 5.6f, 18.4f, 18.4f), HstIcSeg(x, y, 18.4f, 5.6f, 5.6f, 18.4f)) - 1.2f;
    case HSI_RESET:                                   // a turn back to the start
        d = HstIcArc(x, y, 12.2f, 12.6f, 7.2f, -0.75f, 3.95f) - 1.1f;
        return HstMinF(d, HstIcTri(x, y, 3.9f, 12.0f, 3.7f, 4.9f, 10.6f, 8.6f));
    case HSI_LOCK:
        d = HstIcBox(x, y, 12.0f, 15.4f, 6.6f, 5.2f, 1.3f);
        d = HstMaxF(d, 0.95f - HstIcSeg(x, y, 12.0f, 14.2f, 12.0f, 17.0f));
        e = HstMinF(HstIcArc(x, y, 12.0f, 7.8f, 3.9f, -0.5f * HST_PI, 0.5f * HST_PI), HstMinF(HstIcSeg(x, y, 8.1f, 7.8f, 8.1f, 10.4f), HstIcSeg(x, y, 15.9f, 7.8f, 15.9f, 10.4f)));
        return HstMinF(d, e - 1.05f);
    case HSI_CHECK: return HstMinF(HstIcSeg(x, y, 4.8f, 12.8f, 9.8f, 17.8f), HstIcSeg(x, y, 9.8f, 17.8f, 19.4f, 6.6f)) - 1.3f;
    case HSI_BLADES:                                  // v3.91 TABS: two crossed swords, points up
        for (i = 0; i < 2; ++i) {
            const float px = i ? 24.0f - x : x;       // (the second is the first in a mirror)
            e = HstMinF(HstIcTri(px, y, 3.4f, 3.4f, 7.3f, 4.7f, 4.7f, 7.3f), HstIcSeg(px, y, 5.6f, 5.6f, 16.4f, 16.4f) - 1.15f);  // the point, the blade
            e = HstMinF(e, HstIcSeg(px, y, 13.7f, 19.1f, 19.1f, 13.7f) - 0.95f);                     // the guard
            e = HstMinF(e, HstMinF(HstIcSeg(px, y, 16.4f, 16.4f, 19.0f, 19.0f) - 0.95f, HstIcDot(px, y, 19.6f, 19.6f) - 1.6f));  // grip, pommel
            d = HstMinF(d, e);
        }
        return d;
    case HSI_DIE:                                     // a die showing five
        d = fabsf(HstIcBox(x, y, 12.0f, 12.0f, 8.4f, 8.4f, 2.6f)) - hw;
        d = HstMinF(d, HstIcDot(x, y, 12.0f, 12.0f) - 1.45f);
        return HstMinF(d, HstIcDot(12.0f + fabsf(x - 12.0f), 12.0f + fabsf(y - 12.0f), 15.9f, 15.9f) - 1.45f);
    case HSI_WAVES:                                   // three waves: fog
        for (i = 0; i < 12; ++i) {                    // (12 straight pieces a wave, one and a half waves wide)
            const float a = 4.2f + 1.3f * (float)i, b = a + 1.3f;
            const float ya = 1.7f * sinf((float)i * HST_PI / 4.0f), yb = 1.7f * sinf((float)(i + 1) * HST_PI / 4.0f);
            d = HstMinF(d, HstIcSeg(x, y, a, 5.8f - ya, b, 5.8f - yb));
            d = HstMinF(d, HstIcSeg(x, y, a, 12.0f - ya, b, 12.0f - yb));
            d = HstMinF(d, HstIcSeg(x, y, a, 18.2f - ya, b, 18.2f - yb));
        }
        return d - 1.05f;
    case HSI_SPEAKER:                                 // a loudspeaker and two arcs of sound
        d = HstMaxF(HstIcTri(x, y, 1.6f, 12.0f, 12.0f, 3.9f, 12.0f, 20.1f), 6.0f - x);
        d = HstMinF(d, HstIcBox(x, y, 5.6f, 12.0f, 2.4f, 3.3f, 0.6f));
        d = HstMinF(d, HstIcArc(x, y, 12.4f, 12.0f, 3.7f, 0.5f * HST_PI - 0.85f, 0.5f * HST_PI + 0.85f) - hw);
        return HstMinF(d, HstIcArc(x, y, 12.4f, 12.0f, 7.6f, 0.5f * HST_PI - 0.85f, 0.5f * HST_PI + 0.85f) - hw);
    }
    return 99.0f;
}
#define HST_ICON_SPAN 27.4f                           // grid units across a 64 texel cell (24 and a margin for the mips)

// ---- the 5 x 7 pixel font: 0x20 .. 0x5F, then the degree sign; 7 rows a glyph, bit 4 = the left column (most of it perfhud_sim.h's)
#define HST_57_N 65
static const unsigned char kHst57[HST_57_N][7] = {
    { 0, 0, 0, 0, 0, 0, 0 }, { 4, 4, 4, 4, 4, 0, 4 }, { 10, 10, 10, 0, 0, 0, 0 }, { 10, 10, 31, 10, 31, 10, 10 },                       //   ! " #
    { 4, 15, 20, 14, 5, 30, 4 }, { 24, 25, 2, 4, 8, 19, 3 }, { 12, 18, 20, 8, 21, 18, 13 }, { 4, 4, 8, 0, 0, 0, 0 },                    // $ % & '
    { 2, 4, 8, 8, 8, 4, 2 }, { 8, 4, 2, 2, 2, 4, 8 }, { 0, 4, 21, 14, 21, 4, 0 }, { 0, 4, 4, 31, 4, 4, 0 },                              // ( ) * +
    { 0, 0, 0, 0, 12, 4, 8 }, { 0, 0, 0, 31, 0, 0, 0 }, { 0, 0, 0, 0, 0, 12, 12 }, { 0, 1, 2, 4, 8, 16, 0 },                             // , - . /
    { 14, 17, 19, 21, 25, 17, 14 }, { 4, 12, 4, 4, 4, 4, 14 }, { 14, 17, 1, 2, 4, 8, 31 }, { 31, 2, 4, 2, 1, 17, 14 },                   // 0 1 2 3
    { 2, 6, 10, 18, 31, 2, 2 }, { 31, 16, 30, 1, 1, 17, 14 }, { 6, 8, 16, 30, 17, 17, 14 }, { 31, 1, 2, 4, 8, 8, 8 },                    // 4 5 6 7
    { 14, 17, 17, 14, 17, 17, 14 }, { 14, 17, 17, 15, 1, 2, 12 }, { 0, 12, 12, 0, 12, 12, 0 }, { 0, 12, 12, 0, 12, 4, 8 },               // 8 9 : ;
    { 2, 4, 8, 16, 8, 4, 2 }, { 0, 0, 31, 0, 31, 0, 0 }, { 8, 4, 2, 1, 2, 4, 8 }, { 14, 17, 1, 2, 4, 0, 4 },                             // < = > ?
    { 14, 17, 23, 21, 23, 16, 14 }, { 14, 17, 17, 17, 31, 17, 17 }, { 30, 17, 17, 30, 17, 17, 30 }, { 14, 17, 16, 16, 16, 17, 14 },      // @ A B C
    { 28, 18, 17, 17, 17, 18, 28 }, { 31, 16, 16, 30, 16, 16, 31 }, { 31, 16, 16, 30, 16, 16, 16 }, { 14, 17, 16, 23, 17, 17, 15 },      // D E F G
    { 17, 17, 17, 31, 17, 17, 17 }, { 14, 4, 4, 4, 4, 4, 14 }, { 7, 2, 2, 2, 2, 18, 12 }, { 17, 18, 20, 24, 20, 18, 17 },                // H I J K
    { 16, 16, 16, 16, 16, 16, 31 }, { 17, 27, 21, 21, 17, 17, 17 }, { 17, 17, 25, 21, 19, 17, 17 }, { 14, 17, 17, 17, 17, 17, 14 },      // L M N O
    { 30, 17, 17, 30, 16, 16, 16 }, { 14, 17, 17, 17, 21, 18, 13 }, { 30, 17, 17, 30, 20, 18, 17 }, { 15, 16, 16, 14, 1, 1, 30 },        // P Q R S
    { 31, 4, 4, 4, 4, 4, 4 }, { 17, 17, 17, 17, 17, 17, 14 }, { 17, 17, 17, 17, 17, 10, 4 }, { 17, 17, 17, 21, 21, 21, 10 },             // T U V W
    { 17, 17, 10, 4, 10, 17, 17 }, { 17, 17, 17, 10, 4, 4, 4 }, { 31, 1, 2, 4, 8, 16, 31 }, { 14, 8, 8, 8, 8, 8, 14 },                   // X Y Z [
    { 0, 16, 8, 4, 2, 1, 0 }, { 14, 2, 2, 2, 2, 2, 14 }, { 4, 10, 17, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 31 },                            // \ ] ^ _
    { 12, 18, 18, 12, 0, 0, 0 },                                                                                                          // degree
};
static int Hst57Of(unsigned char c)                   // a Latin-1 byte -> its glyph; accents fall back to the plain capital
{
    static const char kFold[] = "AAAAAAACEEEEIIIIDNOOOOOXOUUUUYPSAAAAAAACEEEEIIIIDNOOOOO/OUUUUYPY";  // 0xC0 .. 0xFF
    if (c == 0xB0) return 64;
    if (c >= 0xC0) c = (unsigned char)kFold[c - 0xC0];
    else if (c == 0xB4 || c == 0x60) c = '\'';
    else if (c == 0xB7) c = '.';
    else if (c == 0xAB || c == 0xBB) c = c == 0xAB ? '<' : '>';
    else if (c == 0xBF || (c >= 0x7F && c != 0xA0)) c = '?';
    if (c >= 'a' && c <= 'z') c = (unsigned char)(c - 32);
    if (c == '{' || c == '}') c = c == '{' ? '(' : ')';
    return c >= 0x20 && c <= 0x5F ? c - 0x20 : 0;
}

// ---- the cells
static HstCell HstCellMake(int x, int y, int size, float rng) { HstCell k; k.x = (short)x, k.y = (short)y, k.size = (short)size, k.rng = rng; return k; }
static HstCell HstCellOf(int style, int cell, int frame)
{
    if (style <= HSS_STOCK || style >= HSS_N) style = HSS_GLASS;
    switch (cell) {
    case HSA_RING: return HstCellMake(0, 0, 512, 48.0f);
    case HSA_BODY: return HstCellMake(512, 0, 256, 32.0f);
    case HSA_FILL: return HstCellMake(768, 0, 256, 32.0f);
    case HSA_OVER: return HstCellMake(512, 256, 256, 32.0f);
    case HSA_GLOW: return HstCellMake(768, 256, 256, 40.0f);
    case HSA_DROP: return HstCellMake(0, 416, 32, 1.15f);
    case HSA_EXTRA:
        if (style == HSS_FLAT) return HstCellMake((frame & 3) * 128, 512 + (frame >> 2 & 3) * 128, 128, 32.0f);
        if (style != HSS_GLASS) return HstCellMake(512, 768, 256, 32.0f);
        break;
    case HSA_PANEL:
        if (style != HSS_FLAT) return HstCellMake(0, 512, 512, 1.0f);
        break;
    }
    return HstCellMake(0, 0, 0, 1.0f);
}
static HstPm HstCellPm(const HstArt *A, HstCell k, int part, int x, int y)   // texel x, y of cell k through PE's texel function
{
    const float w = 2.0f * k.rng / (float)k.size;
    return HstBakeTexel(A, part, -k.rng + ((float)x + 0.5f) * w, -k.rng + ((float)y + 0.5f) * w, w);
}
static HstPm HstAtlasPm(const HstArt *A, int style, int x, int y)
{
    static const int kBody[HSS_N] = { 2, 2, 6, 9, 12 }, kFill[HSS_N] = { 1, 1, 7, 10, 12 }, kOver[HSS_N] = { 3, 3, 8, 11, 13 };  // HudBakeTexel's numbers
    const HstPm none = { 0.0f, 0.0f, 0.0f, 0.0f };
    if (x < 512 && y < 512) {
        if (x < 32 && y < 32) return HstPm4(1.0f, 1.0f, 1.0f, 1.0f);
        if (x < 32 && y >= 416 && y < 448) return HstCellPm(A, HstCellOf(style, HSA_DROP, 0), 5, x, y - 416);
        if (x >= 480 && y < 32) {                     // the soft dot (PE has it at 0,480: there the menu surface below would shine in)
            const float r = HstIcDot((float)x + 0.5f, (float)y + 0.5f, 496.0f, 16.0f) / 15.0f, v = r < 1.0f ? (1.0f - r) * (1.0f - r) : 0.0f;
            return HstPm4(v, v, v, v);
        }
        return HstCellPm(A, HstCellOf(style, HSA_RING, 0), 0, x, y);
    }
    if (y < 256) return x < 768 ? HstCellPm(A, HstCellOf(style, HSA_BODY, 0), kBody[style], x - 512, y) : HstCellPm(A, HstCellOf(style, HSA_FILL, 0), kFill[style], x - 768, y);
    if (y < 512) return x < 768 ? HstCellPm(A, HstCellOf(style, HSA_OVER, 0), kOver[style], x - 512, y - 256) : HstCellPm(A, HstCellOf(style, HSA_GLOW, 0), 4, x - 768, y - 256);
    if (x < 512) {
        if (style != HSS_FLAT) return HstBakePanel(A, style, x, y - 512);
        return HstCellPm(A, HstCellOf(style, HSA_EXTRA, 0), 16 + (y - 512) / 128 * 4 + x / 128, x & 127, y & 127);
    }
    if (y < 768) {                                    // icons
        const int i = (y - 512) / 64 * 8 + (x - 512) / 64;
        const float w = HST_ICON_SPAN / 64.0f, o = 12.0f - 0.5f * HST_ICON_SPAN;
        float c;
        if (i >= HSI_N) return none;
        c = HstCov(HstIconDist(i, o + ((float)(x & 63) + 0.5f) * w, o + ((float)(y & 63) + 0.5f) * w), w);
        return HstPm4(c, c, c, c);
    }
    if (x < 768) return style == HSS_GRUNGE || style == HSS_ABSTRACT ? HstCellPm(A, HstCellOf(style, HSA_EXTRA, 0), style == HSS_GRUNGE ? 14 : 15, x - 512, y - 768) : none;
    {                                                 // the 5 x 7 font, 4 texels a pixel
        const int cx = (x - 768) / 24, cy = (y - 768) / 32, i = cy * 10 + cx, gx = (x - 768 - cx * 24) / 4, gy = (y - 768 - cy * 32) / 4;
        const float c = cx < 10 && i < HST_57_N && gx < 5 && gy < 7 && (kHst57[i][gy] >> (4 - gx) & 1) ? 1.0f : 0.0f;
        return HstPm4(c, c, c, c);
    }
}
static unsigned HstPmArgb(HstPm c)
{
    return (unsigned)(HstSat(c.a) * 255.0f + 0.5f) << 24 | (unsigned)(HstSat(c.r) * 255.0f + 0.5f) << 16 | (unsigned)(HstSat(c.g) * 255.0f + 0.5f) << 8 |
           (unsigned)(HstSat(c.b) * 255.0f + 0.5f);
}
// For unit U2. A8R8G8B8, premultiplied. HstAtlasRow is the one to use: it makes Grunge's scratch table once a row, HstAtlasTexel once
// a TEXEL (tests only). Both are pure and may run on any thread; about 30 KB of stack.
static void HstAtlasRow(int style, int y, unsigned *out1024)
{
    HstArt A;
    int x;
    if (style <= HSS_STOCK || style >= HSS_N) style = HSS_GLASS;
    if (style == HSS_GRUNGE) HstArtScratches(&A); else A.nscr = 0;
    for (x = 0; x < HST_AW; ++x) out1024[x] = y >= 0 && y < HST_AW ? HstPmArgb(HstAtlasPm(&A, style, x, y)) : 0;
}
static unsigned HstAtlasTexel(int style, int x, int y)
{
    HstArt A;
    if (x < 0 || y < 0 || x >= HST_AW || y >= HST_AW) return 0;
    if (style <= HSS_STOCK || style >= HSS_N) style = HSS_GLASS;
    if (style == HSS_GRUNGE) HstArtScratches(&A); else A.nscr = 0;
    return HstPmArgb(HstAtlasPm(&A, style, x, y));
}
// Row y of the font sheet as coverage 0..255, from a .sh4font sheet (FnFont.pix: 1664 wide, 4 bits a texel, low nibble = even x) at half
// size. The texel is the coverage in all four channels (premultiplied white).
static void HstFontRow(const unsigned char *pix, int y, unsigned char *out1024)
{
    int x;
    memset(out1024, 0, HST_FT_W);
    if (y < 0 || y >= HST_FT_W) return;
    if (pix && y < 14 * HST_FT_CH)
        for (x = 0; x < 16 * HST_FT_CW; ++x) {
            const unsigned char *a = pix + (size_t)y * 2 * 832 + x, *c = a + 832;   // two texels a byte
            out1024[x] = (unsigned char)(((*a & 15) + (*a >> 4) + (*c & 15) + (*c >> 4)) * 17 / 4);
        }
    if (y >= HST_FT_WY && y < HST_FT_WY + 64) memset(out1024 + HST_FT_WX, 255, 64);
}

// (addition) The layout numbers of a sheet: lineH 32, base and cap from the ink of its own H (they equal the game font's: the sheets keep
// its baseline and capital height). width / kern are the caller's (the live game font's tables); ready is set when the H was found.
static void HstFontMeasure(const unsigned char *pix, HstFont *f)
{
    const int i = 'H' - 0x20, ox = i % 16 * 104, oy = i / 16 * 136;
    int x, y, top = -1, bot = -1;
    f->lineH = 32.0f, f->base = 25.0f, f->cap = 17.0f, f->ready = 0;
    if (!pix) return;
    for (y = 0; y < 136; ++y)
        for (x = 0; x < 52; ++x)
            if ((pix[(size_t)(oy + y) * 832 + ox / 2 + x] & 15) >= 8 || (pix[(size_t)(oy + y) * 832 + ox / 2 + x] >> 4) >= 8) {
                if (top < 0) top = y;
                bot = y;
                break;
            }
    if (top < 0 || bot - top < 24) return;
    f->base = (float)(bot + 1) / 4.0f, f->cap = (float)(bot + 1 - top) / 4.0f, f->ready = 1;
}

// ---- drawing with cells
static void HstCellUv(HstCell k, float lx, float ly, float *u, float *v)
{
    *u = ((float)k.x + (lx + k.rng) / (2.0f * k.rng) * (float)k.size) / HST_AW;
    *v = ((float)k.y + (ly + k.rng) / (2.0f * k.rng) * (float)k.size) / HST_AW;
}
static void HstCellTri(HstBatch *b, HstCell k, const HstXf *t, const float lx[3], const float ly[3], const HstCol c[3])
{
    float x[3], y[3], u[3], v[3];
    int i;
    if (k.size <= 0 || !(k.rng > 0.0f)) return;
    for (i = 0; i < 3; ++i) x[i] = t->ox + t->s * lx[i], y[i] = t->oy + t->s * ly[i], HstCellUv(k, lx[i], ly[i], &u[i], &v[i]);
    HstPush(b, HST_ATLAS, NULL, 0, x, y, u, v, c);
}
static void HstTexQuad(HstBatch *b, int tex, void *user, int grey, float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, HstCol c)
{
    float x[3], y[3], u[3], v[3];
    HstCol k[3];
    k[0] = k[1] = k[2] = c;
    x[0] = x0, y[0] = y0, u[0] = u0, v[0] = v0, x[1] = x1, y[1] = y0, u[1] = u1, v[1] = v0, x[2] = x0, y[2] = y1, u[2] = u0, v[2] = v1;
    HstPush(b, tex, user, grey, x, y, u, v, k);
    x[0] = x1, y[0] = y0, u[0] = u1, v[0] = v0, x[1] = x1, y[1] = y1, u[1] = u1, v[1] = v1, x[2] = x0, y[2] = y1, u[2] = u0, v[2] = v1;
    HstPush(b, tex, user, grey, x, y, u, v, k);
}
static void HstCellQuad(HstBatch *b, HstCell k, const HstXf *t, float x0, float y0, float x1, float y1, HstCol c)
{
    float u0, v0, u1, v1;
    if (k.size <= 0 || !(k.rng > 0.0f)) return;
    HstCellUv(k, x0, y0, &u0, &v0), HstCellUv(k, x1, y1, &u1, &v1);
    HstTexQuad(b, HST_ATLAS, NULL, 0, t->ox + t->s * x0, t->oy + t->s * y0, t->ox + t->s * x1, t->oy + t->s * y1, u0, v0, u1, v1, c);
}
static void HstGlow(HstBatch *b, float cx, float cy, float rx, float ry, HstCol c)
{
    HstTexQuad(b, HST_ATLAS, NULL, 0, cx - rx, cy - ry, cx + rx, cy + ry, 480.0f / HST_AW, 0.0f, 512.0f / HST_AW, 32.0f / HST_AW, c);
}
static void HstIcon(HstBatch *b, int icon, float cx, float cy, float size, HstCol c)   // size = the 24 x 24 grid's
{
    const float q = size * HST_ICON_SPAN / 24.0f, x = HstRound(cx - 0.5f * q), y = HstRound(cy - 0.5f * q);
    const float u = (512.0f + 64.0f * (float)(icon & 7)) / HST_AW, v = (512.0f + 64.0f * (float)(icon >> 3)) / HST_AW;
    if (icon < 0 || icon >= HSI_N || !(size > 0.0f)) return;
    HstTexQuad(b, HST_ATLAS, NULL, 0, x, y, x + q, y + q, u, v, u + 64.0f / HST_AW, v + 64.0f / HST_AW, c);
}
static void HstUserQuad(HstBatch *b, void *tex, int grey, float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, HstCol c)
{
    if (tex) HstTexQuad(b, HST_USER, tex, grey ? 1 : 0, x0, y0, x1, y1, u0, v0, u1, v1, c);
}

// ---------------------------------------------------------------- 5. text (Latin-1 bytes)
// Two fonts: the sheet (Menu Font's, in layout units of the game's 24 x 32 font; a glyph's advance = its width + the two signed
// nibbles of its kerning byte + the spacing, as the game's own layout), and the 5 x 7 pixel font: no sheet, or a line under
// HST_FT_MIN_H pixels, where the serif letters fall apart. Measuring and drawing choose alike.
static int HstTextSheet(const HstFont *f, float h) { return f && f->ready && f->lineH > 0.0f && h >= HST_FT_MIN_H; }
static float HstText57K(float h) { return HstClampF(floorf(h * 0.60f / 7.0f + 0.15f), 1.0f, 16.0f); }  // screen pixels a font pixel
static float HstKernLo(const HstFont *f, int i) { const int k = f->kern[i] & 15; return (float)(k >= 8 ? k - 16 : k); }
static float HstKernHi(const HstFont *f, int i) { const int k = f->kern[i] >> 4; return (float)(k >= 8 ? k - 16 : k); }
static float HstTextWn(const HstFont *f, const char *s, int n, float h, int sheet)
{
    float w = 0.0f;
    int i;
    if (n <= 0 || !(h > 0.0f)) return 0.0f;
    if (!sheet) return ((float)n * 6.0f - 1.0f) * HstText57K(h);
    for (i = 0; i < n; ++i) {
        const int g = (unsigned char)s[i] - 0x20;
        if (g >= 0 && g < 0xE0) w += (float)f->width[g] + HstKernLo(f, g) + HstKernHi(f, g) + HST_FT_SPACE;
    }
    return HstMaxF(w - HST_FT_SPACE, 0.0f) * h / f->lineH;
}
static float HstTextW(const HstFont *f, const char *s, float h) { return s ? HstTextWn(f, s, (int)strlen(s), h, HstTextSheet(f, h)) : 0.0f; }
// (addition) from a line's top to the middle of its capitals: y = cy - HstTextMid(f, h) centres a line on cy
static float HstTextMid(const HstFont *f, float h) { return HstTextSheet(f, h) ? (f->base - 0.5f * f->cap) * h / f->lineH : HstRound(0.76f * h) - 3.5f * HstText57K(h); }
static void HstText57(HstBatch *b, int cells, float x, float y, float k, int g, HstCol c)
{
    int r, q;
    unsigned char left[7];
    if (cells) {
        const float u = (768.0f + 24.0f * (float)(g % 10)) / HST_AW, v = (768.0f + 32.0f * (float)(g / 10)) / HST_AW;
        if (g) HstTexQuad(b, HST_ATLAS, NULL, 0, x, y, x + 5.0f * k, y + 7.0f * k, u, v, u + 20.0f / HST_AW, v + 28.0f / HST_AW, c);
        return;
    }
    memcpy(left, kHst57[g], 7);
    for (r = 0; r < 7; ++r)                           // runs of lit pixels, each as far down as it goes (perfhud_sim.h PerfTextRects)
        for (q = 4; q >= 0; --q) {
            int m = 0, e = q, r1;
            if (!(left[r] >> q & 1)) continue;
            while (e >= 0 && (left[r] >> e & 1)) m |= 1 << e--;
            for (r1 = r; r1 < 7 && (left[r1] & m) == m; ++r1) left[r1] &= (unsigned char)~m;
            HstRect(b, x + (float)(4 - q) * k, y + (float)r * k, x + (float)(4 - e) * k, y + (float)r1 * k, c, c);
            q = e + 1;
        }
}
static void HstTextRun(HstBatch *b, int cells, const HstFont *f, float x, float y, float h, const char *s, int n, int sheet, HstCol c)
{
    int i;
    if (!c) return;
    if (!sheet) {
        const float k = HstText57K(h), yy = y + HstRound(0.76f * h) - 7.0f * k;
        for (i = 0; i < n; ++i, x += 6.0f * k) HstText57(b, cells, x, yy, k, Hst57Of((unsigned char)s[i]), c);
        return;
    }
    {
        const float q = h / f->lineH;
        for (i = 0; i < n; ++i) {
            const int g = (unsigned char)s[i] - 0x20;
            float w, u, v;
            if (g < 0 || g >= 0xE0) continue;
            w = (float)f->width[g], x += HstKernLo(f, g) * q;
            if (g && w > 0.0f) {                      // the cell's own margin on both sides, so no stem is shaved
                u = (float)(g % 16 * HST_FT_CW) / HST_FT_W, v = (float)(g / 16 * HST_FT_CH) / HST_FT_W;
                HstTexQuad(b, HST_FONT, NULL, 0, x - (g % 16 ? q : 0.0f), y, x + (w + 1.0f) * q, y + 34.0f * q, u - (g % 16 ? 2.0f / HST_FT_W : 0.0f), v,
                           u + (2.0f * w + 2.0f) / HST_FT_W, v + (float)HST_FT_CH / HST_FT_W, c);
            }
            x += (w + HstKernHi(f, g) + HST_FT_SPACE) * q;
        }
    }
}
static float HstTextN(HstBatch *b, const HstLook *l, const HstFont *f, float x, float y, float h, int align, const char *s, int n, unsigned rgb, float a, int sheet)
{
    const float w = HstTextWn(f, s, n, h, sheet), o = HstMaxF(1.0f, HstRound(h * 0.035f));
    if (n <= 0 || !HstFin(x) || !HstFin(y) || !HstFin(h) || !(h > 0.0f)) return 0.0f;
    x = HstRound(align == HSL_CENTRE ? x - 0.5f * w : align == HSL_RIGHT ? x - w : x), y = HstRound(y);
#ifdef HST_SAW
    HST_SAW(s, n, x, w, (float)b->w);  // v3.114.0 C1: test\editor_test.c looks at every drawn text
#endif
    if (l->vision != HBT_SKETCH && (sheet || l->cells) && HstContrast(rgb, l->shadow) > 2.5f) HstTextRun(b, l->cells, f, x + o, y + o, h, s, n, sheet, HstC(l, l->shadow, 0.72f * HstSat(a)));
    HstTextRun(b, l->cells, f, x, y, h, s, n, sheet, HstC(l, rgb, a));
    return w;
}
static float HstText(HstBatch *b, const HstLook *l, const HstFont *f, float x, float y, float h, int align, const char *s, unsigned rgb, float a)
{
    return s ? HstTextN(b, l, f, x, y, h, align, s, (int)strlen(s), rgb, a, HstTextSheet(f, h)) : 0.0f;
}
static float HstTextFit(HstBatch *b, const HstLook *l, const HstFont *f, float x, float y, float h, int align, const char *s, unsigned rgb, float a, float maxW)
{
    const int sheet = HstTextSheet(f, h);             // (the font is chosen at the asked size, so shrinking never swaps it)
    char t[256];
    float w;
    int n;
    if (!s || !(maxW > 0.0f) || !(h > 0.0f)) return 0.0f;
    n = (int)strlen(s), w = HstTextWn(f, s, n, h, sheet);
    if (w <= maxW) return HstTextN(b, l, f, x, y, h, align, s, n, rgb, a, sheet);
    if (sheet) {
        const float k = HstMaxF(0.80f, maxW / w * 0.999f);
        y += f->base / f->lineH * h * (1.0f - k), h *= k;  // the baseline stays
        if (HstTextWn(f, s, n, h, 1) <= maxW) return HstTextN(b, l, f, x, y, h, align, s, n, rgb, a, 1);
    }
    if (n > 252) n = 252;
    memcpy(t, s, (size_t)n);
    for (; n >= 0; --n) {
        while (n > 0 && t[n - 1] == ' ') --n;
        memcpy(t + n, "...", 4);
        if (n == 0 || HstTextWn(f, t, n + 3, h, sheet) <= maxW) break;
    }
    if (HstTextWn(f, t, n + 3, h, sheet) > maxW) return 0.0f;  // not even the dots fit
    return HstTextN(b, l, f, x, y, h, align, t, n + 3, rgb, a, sheet);
}
static float HstStroke(HstBatch *b, const HstLook *l, float x, float y, float capH, int align, const char *s, unsigned rgb, float a)
{
    const float u = capH / 5.0f;
    float w = 0.0f, px;
    int pass, i;
    const char *t;
    char up;
    if (!s || !(u > 0.0f) || !HstFin(x) || !HstFin(y) || !HstFin(u)) return 0.0f;
    for (t = s; *t; ++t) {
        const HbGlyphDef *g;
        up = *t >= 'a' && *t <= 'z' ? (char)(*t - 32) : *t;
        if ((g = HbGlyphOf(up)) != 0) w += (float)(g->adv + 1); else if (up == ' ') w += 3.0f;
    }
    w = HstMaxF(w - 1.0f, 0.0f) * u;
    x = align == HSL_CENTRE ? x - 0.5f * w : align == HSL_RIGHT ? x - w : x;
    for (pass = l->vision == HBT_SKETCH; pass < 2; ++pass) {
        const HstCol c = pass ? HstC(l, rgb, a) : HstC(l, l->shadow, 0.72f * HstSat(a));
        const float o = pass ? 0.0f : HstMaxF(1.0f, b->px);
        for (px = x + o, t = s; *t; ++t) {
            const HbGlyphDef *g;
            up = *t >= 'a' && *t <= 'z' ? (char)(*t - 32) : *t;
            if (up == ' ') { px += 3.0f * u; continue; }
            if ((g = HbGlyphOf(up)) == 0) continue;
            for (i = 0; i < g->n; ++i) {
                const HbStroke *k = &g->s[i];
                const float x0 = px + k->x0 * u, x1 = px + k->x1 * u, y0 = y + o + k->y0 * u, y1 = y + o + k->y1 * u, sl = k->slant * u;
                if (k->slant == 0.0f) HstRect(b, x0, y0, x1, y1, c, c);
                else HstQ(b, x0, y0, c, x1, y0, c, x0 + sl, y1, c, x1 + sl, y1, c);
            }
            px += (float)(g->adv + 1) * u;
        }
    }
    return w;
}

// ---------------------------------------------------------------- 6. widgets
// Shape says the value before colour does (Night Mono, Memo Sketch): the filled part is thicker than the empty track, a handle marks
// the value, an "on" switch is solid with a bar in its handle, an "off" one hollow with a ring, a chosen row has a wedge at its left.
typedef struct { float win, rail, field, tip; float tex; unsigned texRgb; } HstSurf;  // how opaque each surface is; the panel texture's share
static HstSurf HstSurfOf(const HstLook *l)
{
    HstSurf s;
    s.win = l->style == HSS_GLASS ? 0.90f : l->style == HSS_FLAT ? 0.92f : 0.94f, s.tip = 0.97f, s.rail = 0.30f, s.field = 0.55f;
    s.tex = l->style == HSS_GLASS ? 0.07f : l->style == HSS_GRUNGE ? 0.50f : l->style == HSS_ABSTRACT ? 0.13f : 0.0f;
    s.texRgb = l->style == HSS_GRUNGE ? 0xFFFFFFu : l->style == HSS_ABSTRACT ? l->accent : l->textDim;
    if (l->vision != HBT_STOCK) s.texRgb = l->style == HSS_GRUNGE ? HstMix(l->track, l->line, 0.35f) : l->line;
    if (l->vision == HBT_SKETCH) s.win = 0.97f, s.tex *= 0.45f;
    return s;
}
static float HstUnit(const HstBatch *b) { return HstMaxF(b->h / 720.0f, 0.5f); }
static float HstRadius(const HstLook *l, float glass) { return l->style == HSS_GLASS ? glass : 0.0f; }
// the panel texture over a box, tiles of `tile` pixels laid mirrored
static void HstSurface(HstBatch *b, const HstLook *l, float x0, float y0, float x1, float y1, float tile, HstCol c)
{
    const HstCell k = HstCellOf(l->style, HSA_PANEL, 0);
    const float cx0 = b->cx0, cy0 = b->cy0, cx1 = b->cx1, cy1 = b->cy1, e = 0.5f / 512.0f;
    float x, y;
    int i, j;
    if (!l->cells || k.size <= 0 || !c || !(tile > 16.0f) || !(x1 > x0) || !(y1 > y0)) return;
    HstClip(b, HstMaxF(x0, cx0), HstMaxF(y0, cy0), HstMinF(x1, cx1), HstMinF(y1, cy1));
    for (y = y0, j = 0; y < y1 && j < 12; y += tile, ++j)
        for (x = x0, i = 0; x < x1 && i < 12; x += tile, ++i) {
            const float u0 = (float)k.x / HST_AW + (i & 1 ? 1.0f - e : e) * 0.5f, u1 = (float)k.x / HST_AW + (i & 1 ? e : 1.0f - e) * 0.5f;
            const float v0 = (float)k.y / HST_AW + (j & 1 ? 1.0f - e : e) * 0.5f, v1 = (float)k.y / HST_AW + (j & 1 ? e : 1.0f - e) * 0.5f;
            HstTexQuad(b, HST_ATLAS, NULL, 0, x, y, x + tile, y + tile, u0, v0, u1, v1, c);
        }
    b->cx0 = cx0, b->cy0 = cy0, b->cx1 = cx1, b->cy1 = cy1;
}
static void HstRivet(HstBatch *b, const HstLook *l, float x, float y, float r)
{
    HstDisc(b, x + 0.12f * r, y + 0.22f * r, r * 1.25f, HstC(l, l->shadow, 0.75f), HstC(l, l->shadow, 0.55f));
    HstDisc(b, x, y, r, HstC(l, HstMix(l->line, l->text, 0.35f), 1.0f), HstC(l, HstMix(l->line, l->panel1, 0.55f), 1.0f));
}
static void HstWindow(HstBatch *b, const HstLook *l, float x0, float y0, float x1, float y1, float r, float u, float sh, float win, float focus)
{
    const HstSurf s = HstSurfOf(l);
    const float px = b->px, in = 0.3f * r;
    const HstCol t0 = HstC(l, l->panel0, win), t1 = HstC(l, l->panel1, HstSat(win + 0.03f));
    HstFall(b, x0, y0 + 0.35f * sh, x1, y1 + 0.35f * sh, r, 0.35f * sh + 1.0f, -sh, HstC(l, l->vision == HBT_SKETCH ? 0x1A1208u : 0x000000u, 0.42f), HstC(l, l->vision == HBT_SKETCH ? 0x1A1208u : 0x000000u, 0.58f));
    HstRRect(b, x0, y0, x1, y1, r, t0, t1);
    HstSurface(b, l, x0 + in, y0 + in, x1 - in, y1 - in, 512.0f * u, HstC(l, s.texRgb, s.tex));
    if (l->style == HSS_GRUNGE) {                     // a steel frame with a worn, lit edge
        HstFall(b, x0, y0, x1, y1, 0.0f, 3.0f * u, 34.0f * u, HstC(l, l->panel1, 0.55f), HstC(l, l->panel1, 0.70f));
        HstFrame(b, x0, y0, x1, y1, 0.0f, 3.0f * u, HstC(l, HstMix(l->line, l->panel1, 0.25f), 1.0f), HstC(l, HstMix(l->line, l->panel1, 0.62f), 1.0f));
        HstFrame(b, x0, y0, x1, y1, 0.0f, px, HstC(l, HstMix(l->line, l->text, 0.25f), 0.9f), HstC(l, l->shadow, 0.9f));
        HstFrame(b, x0 + 3.0f * u, y0 + 3.0f * u, x1 - 3.0f * u, y1 - 3.0f * u, 0.0f, px, HstC(l, l->shadow, 0.85f), HstC(l, l->shadow, 0.55f));
    } else if (l->style == HSS_ABSTRACT) {            // lead came: dark, round, one light along its middle
        HstFrame(b, x0, y0, x1, y1, 0.0f, 5.0f * u, HstC(l, HstMix(l->panel1, l->shadow, 0.5f), 1.0f), HstC(l, HstMix(l->panel1, l->shadow, 0.5f), 1.0f));
        HstFrame(b, x0 + 1.5f * u, y0 + 1.5f * u, x1 - 1.5f * u, y1 - 1.5f * u, 0.0f, 1.6f * u, HstC(l, HstMix(l->line, l->text, 0.30f), 0.95f), HstC(l, l->line, 0.80f));
        HstFrame(b, x0 + 5.0f * u, y0 + 5.0f * u, x1 - 5.0f * u, y1 - 5.0f * u, 0.0f, px, HstC(l, l->accent, 0.55f), HstC(l, l->accentDeep, 0.40f));
    } else if (l->style == HSS_FLAT) {
        HstFrame(b, x0, y0, x1, y1, 0.0f, px, HstC(l, l->line, 0.75f), HstC(l, l->line, 0.55f));
        HstRect(b, x0, y0, x1, y0 + HstRound(2.0f * u), HstC(l, l->accent, 1.0f), HstC(l, l->accent, 1.0f));
    } else {                                          // glass: a lit upper edge, a soft inner light, a fine rim
        const HstCol w = l->vision == HBT_SKETCH ? HstC(l, l->line, 0.10f) : HstC(l, l->text, 0.085f);
        HstRRect(b, x0 + 2.0f * u, y0 + 2.0f * u, x1 - 2.0f * u, y0 + 2.0f * u + HstMinF(60.0f * u, 0.4f * (y1 - y0)), HstMaxF(r - 2.0f * u, 0.0f), w, 0);
        HstFrame(b, x0, y0, x1, y1, r, HstMaxF(px, 1.2f * u), HstC(l, HstMix(l->line, l->text, 0.45f), 0.85f), HstC(l, l->line, 0.42f));
    }
    if (focus > 0.0f) HstFrame(b, x0, y0, x1, y1, r, 2.0f * px, HstC(l, l->accentHi, focus), HstC(l, l->accent, focus));
}
static void HstPanel(HstBatch *b, const HstLook *l, int kind, float x0, float y0, float x1, float y1, float focus)
{
    const HstSurf s = HstSurfOf(l);
    const float u = HstUnit(b), px = b->px, h = y1 - y0, f = HstSat(focus);
    float r;
    if (!(x1 > x0) || !(y1 > y0) || !HstFin(x0 + x1 + y0 + y1)) return;
    switch (kind) {
    case HSP_WINDOW:
        HstWindow(b, l, x0, y0, x1, y1, HstRadius(l, 14.0f * u), u, 22.0f * u, s.win, f);
        if (l->style == HSS_GRUNGE) {
            const float q = 11.0f * u, k = 2.8f * u;
            HstRivet(b, l, x0 + q, y0 + q, k), HstRivet(b, l, x1 - q, y0 + q, k), HstRivet(b, l, x0 + q, y1 - q, k), HstRivet(b, l, x1 - q, y1 - q, k);
        }
        break;
    case HSP_TIP: HstWindow(b, l, x0, y0, x1, y1, HstRadius(l, HstMinF(8.0f * u, 0.3f * h)), 0.5f * u, 10.0f * u, s.tip, f); break;
    case HSP_RAIL:                                    // inside a window: a darker column and its line
        r = HstRadius(l, 12.0f * u);
        HstRRect(b, x0, y0, x1, y1, HstMinF(r, 0.5f * (x1 - x0)), HstC(l, HstMix(l->panel1, l->shadow, 0.4f), s.rail), HstC(l, HstMix(l->panel1, l->shadow, 0.4f), s.rail));
        HstRect(b, HstRound(x1) - HstRound(px), y0 + r, HstRound(x1), y1 - r, HstC(l, l->line, 0.55f), HstC(l, l->line, 0.35f));
        break;
    case HSP_ROW: {                                   // a hairline above; chosen: a wash of the accent and a wedge at the left
        const float wd = HstMinF(HstMaxF(3.0f * u, 2.0f), 0.2f * h);
        if (f < 1.0f) HstRect(b, x0, HstRound(y0), x1, HstRound(y0) + HstRound(px), HstC(l, l->line, 0.38f * (1.0f - f)), HstC(l, l->line, 0.38f * (1.0f - f)));
        if (f <= 0.0f) break;
        r = HstRadius(l, HstMinF(7.0f * u, 0.3f * h));
        {   // (a light colour washes thinner: the words on it keep their 4.5 : 1)
            const float w = f * HstClampF(0.34f / (HstLight(l->accent) + 0.02f), 0.40f, 1.0f);
            if (l->style == HSS_GRUNGE) HstRect(b, x0, y0, x1, y1, HstC(l, l->panel1, 0.40f * f), HstC(l, l->panel1, 0.40f * f));  // the steel steps back
            if (r > 0.0f) HstBox(b, x0, y0, x1, y1, r, px, HstC(l, l->accentHi, 0.55f * f), HstC(l, l->accent, 0.30f * f), HstC(l, l->accent, 0.24f * w), HstC(l, l->accentDeep, 0.26f * f));
            else HstRectH(b, x0, y0, x1, y1, HstC(l, l->accent, 0.30f * w), HstC(l, l->accent, (l->style == HSS_FLAT ? 0.18f : 0.08f) * w));
        }
        if (r <= 0.0f && l->style != HSS_FLAT) HstFrame(b, x0, y0, x1, y1, r, px, HstC(l, l->accentHi, 0.55f * f), HstC(l, l->accent, 0.30f * f));
        HstRRect(b, x0, y0 + 0.16f * h, x0 + wd, y1 - 0.16f * h, HstRadius(l, 0.5f * wd), HstC(l, l->accentHi, f), HstC(l, l->accent, f));
        {
            const float t = 0.14f * h, cy = 0.5f * (y0 + y1);
            float x[3], y[3];
            HstCol c[3];
            x[0] = x0 + wd - 0.5f, x[1] = x0 + wd + t, x[2] = x0 + wd - 0.5f, y[0] = cy - t, y[1] = cy, y[2] = cy + t;
            c[0] = c[1] = c[2] = HstC(l, l->accentHi, f);
            HstConvex(b, 3, x, y, c);
        }
        break; }
    case HSP_CHIP:
        r = HstRadius(l, HstMinF(0.5f * h, 10.0f * u));
        HstBox(b, x0, y0, x1, y1, r, f > 0.5f ? 2.0f * px : px, HstC(l, HstMix(l->line, l->accentHi, f), 0.95f), HstC(l, HstMix(l->line, l->accent, f), 0.75f),
               HstC(l, l->track, 0.35f + 0.25f * f), HstC(l, l->track, 0.20f + 0.25f * f));
        break;
    case HSP_CHIP_ON:
        r = HstRadius(l, HstMinF(0.5f * h, 10.0f * u));
        {   // (light words need the deeper end of the colour, dark words the lighter one)
            const int lt = HstLight(l->onAccent) > 0.5f;
            HstRRect(b, x0, y0, x1, y1, r, HstC(l, lt ? l->accent : HstMix(l->accent, l->accentHi, 0.35f), 1.0f), HstC(l, lt ? HstMix(l->accent, l->accentDeep, 0.30f) : l->accent, 1.0f));
        }
        if (f > 0.0f) HstFrame(b, x0 - 2.0f * px, y0 - 2.0f * px, x1 + 2.0f * px, y1 + 2.0f * px, r > 0.0f ? r + 2.0f * px : 0.0f, 1.5f * px, HstC(l, l->text, f), HstC(l, l->text, f));
        break;
    default:                                          // HSP_FIELD: sunk in
        r = HstRadius(l, HstMinF(6.0f * u, 0.4f * h));
        HstBox(b, x0, y0, x1, y1, r, f > 0.5f ? 2.0f * px : px, HstC(l, HstMix(l->line, l->accentHi, f), 0.75f), HstC(l, HstMix(l->line, l->accentHi, f), 0.45f + 0.4f * f),
               HstC(l, HstMix(l->panel1, l->shadow, 0.5f), s.field), HstC(l, l->panel1, s.field));
        break;
    }
}
static float HstDialX(float cx, float r, float u) { return cx + r * sinf(HST_DIAL_A0 + HST_DIAL_SPAN * u); }
static float HstDialY(float cy, float r, float u) { return cy - r * cosf(HST_DIAL_A0 + HST_DIAL_SPAN * u); }
static void HstPoly4(HstBatch *b, float cx, float cy, float ux, float uy, float hw, float hh, HstCol a, HstCol c)  // a turned box: its length along u
{
    HstLine(b, cx - ux * hh, cy - uy * hh, cx + ux * hh, cy + uy * hh, 2.0f * hw, a, c);
}
// the handle at a value; (ux, uy) = across the track. big: bar and dial differ in how far it may stand out
static void HstHandle(HstBatch *b, const HstLook *l, float x, float y, float ux, float uy, float t, float focus, float press, int off)
{
    const float px = b->px, k = t * (1.0f + 0.12f * press + 0.10f * focus);
    const HstCol rim = l->vision == HBT_SKETCH ? HstC(l, off ? l->textOff : l->text, 1.0f) : HstC(l, l->shadow, 0.85f), face = HstC(l, off ? l->textOff : l->knob, 1.0f);
    const HstCol low = HstC(l, off ? HstMix(l->textOff, l->panel1, 0.35f) : HstMix(l->knob, l->line, 0.38f), 1.0f), ink = HstC(l, off ? l->panel1 : l->accentDeep, 1.0f);
    if (!off && focus > 0.0f && l->cells) HstGlow(b, x, y, 3.0f * k, 3.0f * k, HstAdd(l, l->accentHi, 0.55f * focus));
    if (l->style == HSS_GRUNGE) {                     // a filed steel block with a groove
        HstPoly4(b, x, y, ux, uy, 0.62f * k + px, 1.12f * k + px, rim, rim);
        HstPoly4(b, x, y, ux, uy, 0.62f * k, 1.12f * k, face, low);
        HstPoly4(b, x, y, ux, uy, HstMaxF(0.12f * k, 0.5f), 0.70f * k, ink, ink);
    } else if (l->style == HSS_ABSTRACT) {            // a cut stone in lead
        const float q = 1.18f * k, w = q + 1.6f * px;
        float xx[4], yy[4];
        HstCol c[4];
        int i;
        for (i = 0; i < 4; ++i) xx[i] = x + (i == 1 ? w : i == 3 ? -w : 0.0f), yy[i] = y + (i == 0 ? -w : i == 2 ? w : 0.0f), c[i] = rim;
        HstConvex(b, 4, xx, yy, c);
        for (i = 0; i < 4; ++i) xx[i] = x + (i == 1 ? q : i == 3 ? -q : 0.0f), yy[i] = y + (i == 0 ? -q : i == 2 ? q : 0.0f);
        c[0] = c[3] = face, c[1] = c[2] = low;
        HstConvex(b, 4, xx, yy, c);
        HstLine(b, x, y - q, x, y + q, px, ink, ink);
    } else if (l->style == HSS_FLAT) {                // a plain white line across
        HstPoly4(b, x, y, ux, uy, HstMaxF(0.30f * k, 1.0f) + px, 1.20f * k + px, rim, rim);
        HstPoly4(b, x, y, ux, uy, HstMaxF(0.30f * k, 1.0f), 1.20f * k, face, face);
    } else {                                          // a glass bead
        const float in = HstMaxF(0.72f * k, 1.0f), ed = HstMaxF(k, in + 1.0f);
        const HstCol dark = HstC(l, l->shadow, l->vision == HBT_SKETCH ? 0.0f : 0.55f);
        float rr[6];
        HstCol c[6];
        rr[0] = 0.0f, rr[1] = in - 0.5f, rr[2] = in + 0.5f, rr[3] = ed - 0.5f, rr[4] = ed + 0.5f, rr[5] = ed + 0.5f + 1.5f * px;
        c[0] = face, c[1] = low, c[2] = c[3] = ink, c[4] = dark, c[5] = 0;
        HstStops(b, x, y, 6, rr, c, c, 0.0f, 2.0f * HST_PI);
        if (!off && k > 6.0f) HstDisc(b, x - 0.22f * k, y - 0.26f * k, 0.20f * k, HstAdd(l, 0xFFFFFFu, 0.6f), HstAdd(l, 0xFFFFFFu, 0.0f));
    }
}
static void HstValClean(HstVal *o, const HstVal *v)
{
    *o = *v;
    o->u = HstSat(v->u), o->from = HstSat(v->from), o->focus = HstSat(v->focus), o->press = HstSat(v->press);
    o->mark = v->mark >= 0.0f && v->mark <= 1.0f ? v->mark : -1.0f;  // (NaN: none)
}
static unsigned HstFillAt(const HstLook *l, float t, int off)  // the fill's colour at t of the whole way
{
    if (off) return HstMix(l->textOff, l->track, 0.25f);
    if (l->heat) return HbtHeat(t);
    return HstMix(HstMix(l->accentDeep, l->accent, 0.35f), HstMix(l->accent, l->accentHi, 0.55f), t);
}
static void HstDial(HstBatch *b, const HstLook *l, float cx, float cy, float r, const HstVal *val)
{
    const float px = b->px, T = HstMaxF(0.17f * r, 3.0f), rm = r - 0.5f * T, da = HST_DIAL_SPAN;
    HstVal v;
    float a, c, lo, hi;
    int i;
    if (!val || !HstFin(cx) || !HstFin(cy) || !HstFin(r) || !(r > 4.0f)) return;
    HstValClean(&v, val);
    lo = HstMinF(v.u, v.from), hi = HstMaxF(v.u, v.from);
    // the well the value stands in, and the empty track: thin
    HstDisc(b, cx, cy, r - T - 1.5f * px, HstC(l, HstMix(l->panel1, l->shadow, 0.35f), 0.50f), HstC(l, HstMix(l->panel1, l->shadow, 0.35f), 0.28f));
    if (l->style == HSS_GLASS) {                      // a hollow glass tube
        const float w = HstMaxF(px, 1.0f);
        float rr[5];
        HstCol k[5];
        rr[0] = r - T - 0.5f, rr[1] = r - T + 0.5f, rr[2] = r - w - 0.7f, rr[3] = r - 0.5f, rr[4] = r + 0.5f;
        k[0] = k[4] = 0, k[1] = HstC(l, HstMix(l->track, l->shadow, l->vision == HBT_SKETCH ? 0.0f : 0.30f), 0.85f), k[2] = HstC(l, l->track, 0.95f), k[3] = HstC(l, HstMix(l->track, l->line, 0.8f), 0.95f);
        HstStops(b, cx, cy, 5, rr, k, k, HST_DIAL_A0, HST_DIAL_A0 + da);
    } else HstRing(b, cx, cy, rm - 0.22f * T, rm + 0.22f * T, HST_DIAL_A0, HST_DIAL_A0 + da, HstC(l, l->track, 1.0f), HstC(l, l->track, 1.0f));
    if (l->vision == HBT_SKETCH)                      // paper: the empty part is hatched
        for (i = 0; i <= 26; ++i) {
            a = (float)i / 26.0f;
            HstLine(b, HstDialX(cx, r - T, a), HstDialY(cy, r - T, a), HstDialX(cx, r, a + 0.02f), HstDialY(cy, r, a + 0.02f), 1.0f, HstC(l, l->line, 0.55f), HstC(l, l->line, 0.55f));
        }
    if (hi - lo > 0.0005f) {                          // the filled part: the whole thickness
        const float a0 = HST_DIAL_A0 + da * lo, a1 = HST_DIAL_A0 + da * hi;
        const int n = l->heat && !v.off ? 1 + (int)((hi - lo) * 5.0f) : 1;
        const float sh = v.off || l->style == HSS_FLAT ? 0.0f : 0.40f, e = 0.5f / rm;  // (pieces overlap by a pixel: no seam)
        const int tube = l->style == HSS_GLASS && !v.off && l->vision != HBT_SKETCH;
        c = l->halo && !v.off ? l->haloA * l->over : 0.0f;
        if (c > 0.0f) {                               // the tube's light: strongest along its middle
            const float rr[3] = { HstMaxF(rm - 1.8f * T, 0.0f), rm, rm + 1.8f * T };
            const HstCol k[3] = { 0, HstAdd(l, l->haloRgb, HstMinF(3.0f * c, 1.0f)), 0 };
            HstStops(b, cx, cy, 3, rr, k, k, a0, a1);
        }
        for (i = 0; i < n; ++i) {
            const float p = lo + (hi - lo) * (float)i / (float)n, q = lo + (hi - lo) * (float)(i + 1) / (float)n;
            const unsigned f0 = HstFillAt(l, p, v.off), f1 = HstFillAt(l, q, v.off);
            float rr[5];
            HstCol k0[5], k1[5];
            int m = 0;
            rr[m] = r - T - 0.5f, k0[m] = k1[m] = 0, ++m;
            rr[m] = r - T + 0.5f, k0[m] = HstC(l, HstMix(f0, l->panel1, sh), 1.0f), k1[m] = HstC(l, HstMix(f1, l->panel1, sh), 1.0f), ++m;
            if (tube) rr[m] = r - 0.36f * T, k0[m] = HstC(l, HstMix(f0, l->accentHi, l->heat ? 0.25f : 0.70f), 1.0f), k1[m] = HstC(l, HstMix(f1, l->accentHi, l->heat ? 0.25f : 0.70f), 1.0f), ++m;
            rr[m] = r - 0.5f, k0[m] = HstC(l, tube ? HstMix(f0, l->panel1, 0.15f) : f0, 1.0f), k1[m] = HstC(l, tube ? HstMix(f1, l->panel1, 0.15f) : f1, 1.0f), ++m;
            rr[m] = r + 0.5f, k0[m] = k1[m] = 0, ++m;
            HstStops(b, cx, cy, m, rr, k0, k1, a0 + (a1 - a0) * (float)i / (float)n - (i ? e : 0.0f), a0 + (a1 - a0) * (float)(i + 1) / (float)n);
        }
    }
    if (l->style == HSS_GRUNGE || l->style == HSS_ABSTRACT)                 // worn segments / panes: the seams between them
        for (i = 1; i < (l->style == HSS_GRUNGE ? 20 : 12); ++i) {
            const HstCol k = HstC(l, l->vision == HBT_SKETCH ? l->panel0 : l->shadow, l->style == HSS_GRUNGE ? 0.70f : 0.90f);
            a = (float)i / (l->style == HSS_GRUNGE ? 20.0f : 12.0f);
            HstLine(b, HstDialX(cx, r - T - 0.5f, a), HstDialY(cy, r - T - 0.5f, a), HstDialX(cx, r + 0.5f, a), HstDialY(cy, r + 0.5f, a), HstMaxF(l->style == HSS_GRUNGE ? 1.2f * px : 1.6f * px, 1.0f), k, k);
        }
    if (v.from > 0.001f && v.from < 0.999f)           // a two-sided value: where it starts
        HstLine(b, HstDialX(cx, r - 1.25f * T, v.from), HstDialY(cy, r - 1.25f * T, v.from), HstDialX(cx, r, v.from), HstDialY(cy, r, v.from), HstMaxF(1.5f * px, 1.0f), HstC(l, l->textDim, 0.9f), HstC(l, l->textDim, 0.9f));
    if (v.mark >= 0.0f) {                             // the normal value: a small wedge outside the ring, pointing at it
        const float q = HstMaxF(0.34f * T, 2.6f), sx = HstDialX(0.0f, 1.0f, v.mark), sy = HstDialY(0.0f, 1.0f, v.mark), m0 = r + 1.5f * px;
        const HstCol k = HstC(l, v.off ? l->textOff : l->textDim, 1.0f);
        float x[3], y[3];
        HstCol kk[3];
        x[0] = cx + sx * m0, y[0] = cy + sy * m0, x[1] = cx + sx * (m0 + 1.7f * q) - sy * q, y[1] = cy + sy * (m0 + 1.7f * q) + sx * q;
        x[2] = cx + sx * (m0 + 1.7f * q) + sy * q, y[2] = cy + sy * (m0 + 1.7f * q) - sx * q, kk[0] = kk[1] = kk[2] = k;
        HstConvex(b, 3, x, y, kk);
    }
    if (v.focus > 0.0f)                               // chosen: a thin ring round the dial, open at the bottom as the dial is
        HstRing(b, cx, cy, r + 0.92f * T, r + 0.92f * T + HstMaxF(1.6f * px, 1.0f), HST_DIAL_A0, HST_DIAL_A0 + da, HstC(l, l->accentHi, v.focus), HstC(l, l->accentHi, v.focus));
    a = HST_DIAL_A0 + da * v.u;
    HstHandle(b, l, cx + rm * sinf(a), cy - rm * cosf(a), sinf(a), -cosf(a), 0.76f * T, v.focus, v.press, v.off);
}
static void HstBar(HstBatch *b, const HstLook *l, float x0, float y0, float x1, float y1, int knob, const HstVal *val)
{
    const float px = b->px, h = y1 - y0, W = x1 - x0, my = 0.5f * (y0 + y1);
    HstVal v;
    float r, lo, hi, t0, t1;
    int i;
    if (!val || !(W > 2.0f) || !(h > 0.5f) || !HstFin(x0 + x1 + y0 + y1)) return;
    HstValClean(&v, val);
    lo = x0 + W * HstMinF(v.u, v.from), hi = x0 + W * HstMaxF(v.u, v.from), r = HstRadius(l, 0.5f * h);
    t0 = HstRound(my - HstMaxF(0.26f * h, 1.0f)), t1 = HstRound(my + HstMaxF(0.26f * h, 1.0f));
    if (l->style == HSS_GLASS) {
        const HstCol t = HstC(l, HstMix(l->track, l->shadow, 0.35f), 0.85f), m = HstC(l, l->track, 0.75f);
        if (h >= 5.0f) HstBox(b, x0, y0, x1, y1, r, px, HstC(l, l->line, 0.35f), HstC(l, l->line, 0.60f), t, m); else HstRRect(b, x0, y0, x1, y1, r, t, m);
    } else HstRect(b, x0, t0, x1, t1, HstC(l, l->track, 1.0f), HstC(l, l->track, 1.0f));
    if (l->vision == HBT_SKETCH)
        for (i = 0; i < 24 && (float)i * 2.2f * h < W - h; ++i)
            HstLine(b, x0 + ((float)i * 2.2f + 0.9f) * h, y0, x0 + ((float)i * 2.2f + 0.1f) * h, y1, 1.0f, HstC(l, l->line, 0.65f), HstC(l, l->line, 0.65f));
    if (hi - lo > 0.5f) {
        const int n = l->heat && !v.off ? 1 + (int)((hi - lo) / W * 5.0f) : 1;
        if (l->halo && !v.off && l->cells) {          // a tube's light round it: the soft dot, its middle drawn out
            const float g = 1.6f * h, u0 = 480.5f / HST_AW, um = 496.0f / HST_AW, u1 = 511.5f / HST_AW, t = 0.5f / HST_AW, w = 31.5f / HST_AW;
            const HstCol c = HstAdd(l, l->haloRgb, HstMinF(4.0f * l->haloA * l->over, 1.0f));
            HstTexQuad(b, HST_ATLAS, NULL, 0, lo - g, y0 - g, lo, y1 + g, u0, t, um, w, c), HstTexQuad(b, HST_ATLAS, NULL, 0, lo, y0 - g, hi, y1 + g, um, t, um, w, c);
            HstTexQuad(b, HST_ATLAS, NULL, 0, hi, y0 - g, hi + g, y1 + g, um, t, u1, w, c);
        }
        if (n > 1 || r <= 0.0f)
            for (i = 0; i < n; ++i) {
                const float p = HstRound(lo + (hi - lo) * (float)i / (float)n), q = i + 1 == n ? hi : HstRound(lo + (hi - lo) * (float)(i + 1) / (float)n);
                const HstCol c0 = HstC(l, HstFillAt(l, (p - x0) / W, v.off), 1.0f), c1 = HstC(l, HstFillAt(l, (q - x0) / W, v.off), 1.0f);
                HstRectH(b, i ? p : lo, y0, q, y1, c0, c1);
            }
        else {
            const unsigned f = HstFillAt(l, 0.7f, v.off), d = HstFillAt(l, 0.0f, v.off);
            HstRRect(b, lo, y0, HstMaxF(hi, lo + HstMinF(h, W)), y1, r, HstC(l, f, 1.0f), HstC(l, HstMix(d, f, 0.25f), 1.0f));
            if (!v.off && h >= 5.0f && l->vision != HBT_SKETCH && hi - lo > 2.0f * h)
                HstRect(b, lo + 0.4f * h, y0 + 0.16f * h, hi - 0.4f * h, y0 + 0.40f * h, HstAdd(l, l->accentHi, 0.45f), HstAdd(l, l->accentHi, 0.15f));
        }
        if ((l->style == HSS_GRUNGE || l->style == HSS_ABSTRACT) && h >= 3.0f) {   // the seams of the segments / panes; a lit upper edge
            const int m = l->style == HSS_GRUNGE ? 20 : 10;
            const HstCol k = HstC(l, l->vision == HBT_SKETCH ? l->panel0 : l->shadow, l->style == HSS_GRUNGE ? 0.65f : 0.90f);
            if (!v.off) HstRect(b, lo, y0, hi, y0 + HstMaxF(0.2f * h, 1.0f), HstAdd(l, l->accentHi, 0.35f), HstAdd(l, l->accentHi, 0.10f));
            for (i = 1; i < m; ++i) {
                const float x = HstRound(x0 + W * (float)i / (float)m), w = HstMaxF(HstRound(l->style == HSS_GRUNGE ? px : 1.5f * px), 1.0f);
                HstRect(b, x, y0, x + w, y1, k, k);
            }
        }
    }
    if (v.from > 0.001f && v.from < 0.999f) {
        const float x = HstRound(x0 + W * v.from);
        HstRect(b, x - HstRound(px), y0 - 0.45f * h, x + HstRound(px), y1 + 0.45f * h, HstC(l, l->textDim, 0.95f), HstC(l, l->textDim, 0.95f));
    }
    if (v.mark >= 0.0f) {                             // the normal value: a wedge above the bar, pointing down at it
        const float x = x0 + W * v.mark, q = HstMaxF(0.48f * h, 3.0f), top = y0 - (knob ? 0.80f * h : 0.0f) - 1.0f * px;  // (clear of the handle)
        const HstCol k = HstC(l, v.off ? l->textOff : l->textDim, 1.0f);
        float xx[3], yy[3];
        HstCol kk[3];
        xx[0] = x - q, xx[1] = x + q, xx[2] = x, yy[0] = yy[1] = top - 1.1f * q, yy[2] = top, kk[0] = kk[1] = kk[2] = k;
        HstConvex(b, 3, xx, yy, kk);
    }
    if (knob) HstHandle(b, l, x0 + W * v.u, my, 0.0f, 1.0f, HstMaxF(1.12f * h, 4.0f), v.focus, v.press, v.off);
}
static void HstSwitch(HstBatch *b, const HstLook *l, float x, float y, float h, float on, float focus, int off)
{
    const float px = b->px, w = 2.0f * h, k = HstSat(on), f = HstSat(focus), r = HstRadius(l, 0.5f * h), g = HstMaxF(0.13f * h, 1.5f), q = 0.5f * h - g;
    const float cx = x + 0.5f * h + (w - h) * k, cy = y + 0.5f * h;
    const unsigned fill = off ? HstMix(l->textOff, l->panel0, 0.45f) : l->accent, rim = off ? l->textOff : HstMix(l->line, l->accentHi, k);
    if (!(h > 3.0f) || !HstFin(x + y + h)) return;
    if (f > 0.0f) HstFrame(b, x - 3.0f * px, y - 3.0f * px, x + w + 3.0f * px, y + h + 3.0f * px, r > 0.0f ? r + 3.0f * px : 0.0f, HstMaxF(1.5f * px, 1.0f), HstC(l, l->accentHi, f), HstC(l, l->accentHi, f));
    HstBox(b, x, y, x + w, y + h, r, HstMaxF(HstRound(1.2f * px), 1.0f), HstC(l, rim, 0.95f), HstC(l, rim, 0.75f),
           HstColOver(HstC(l, off ? fill : HstMix(l->accentDeep, l->accent, 0.55f), k), HstC(l, HstMix(l->panel1, l->shadow, 0.4f), 0.70f)),
           HstColOver(HstC(l, off ? fill : HstMix(l->accent, l->accentHi, 0.25f), k), HstC(l, l->track, 0.55f)));
    {   // the handle: off = an empty ring, on = solid with a bar in it
        const unsigned kn = off ? l->textOff : HstMix(l->textDim, l->knob, k);
        const HstCol body = HstC(l, kn, 1.0f), sh = HstC(l, l->shadow, l->vision == HBT_SKETCH ? 0.0f : 0.55f), hole = HstC(l, HstMix(l->panel1, l->shadow, 0.2f), 1.0f - k);
        const HstCol bar = HstC(l, off ? l->panel1 : l->accentDeep, k);
        if (r > 0.0f) {
            const HstCol ed = HstC(l, HstMix(kn, l->line, 0.25f), 1.0f);
            float rr[4];
            HstCol c[4];
            rr[0] = 0.0f, rr[1] = q - 0.5f, rr[2] = q + 0.5f, rr[3] = q + 0.5f + 2.0f * px, c[0] = body, c[1] = ed, c[2] = sh, c[3] = 0;
            HstStops(b, cx, cy, 4, rr, c, c, 0.0f, 2.0f * HST_PI);
            if (k < 1.0f) HstDisc(b, cx, cy, 0.56f * q, hole, hole);
        } else {
            HstRect(b, cx - q - px, cy - q - px, cx + q + px, cy + q + px, sh, sh), HstRect(b, cx - q, cy - q, cx + q, cy + q, body, HstC(l, HstMix(kn, l->line, l->style == HSS_FLAT ? 0.0f : 0.35f), 1.0f));
            if (k < 1.0f) HstRect(b, cx - 0.52f * q, cy - 0.52f * q, cx + 0.52f * q, cy + 0.52f * q, hole, hole);
        }
        if (k > 0.0f) HstRRect(b, cx - HstMaxF(0.13f * q, 0.6f), cy - 0.5f * q, cx + HstMaxF(0.13f * q, 0.6f), cy + 0.5f * q, r > 0.0f ? 0.13f * q : 0.0f, bar, bar);
    }
}
static void HstArrow(HstBatch *b, const HstLook *l, float cx, float cy, float size, int dir, float focus, int off)
{
    const float s = dir < 0 ? -1.0f : 1.0f, f = HstSat(focus), q = 0.5f * size, w = HstMaxF((0.16f + 0.05f * f) * size, 1.4f);
    const HstCol c = HstC(l, off ? l->textOff : HstMix(l->accent, l->accentHi, f), off ? 0.7f : 1.0f);
    float x[3], y[3];
    HstCol k[3];
    if (!(size > 2.0f) || !HstFin(cx + cy)) return;
    if (f > 0.0f && !off && l->cells) HstGlow(b, cx, cy, size, size, HstAdd(l, l->accent, 0.45f * f));
    if (l->style == HSS_GRUNGE || l->style == HSS_ABSTRACT) {      // a solid wedge
        x[0] = cx - s * 0.36f * size, y[0] = cy - q, x[1] = cx + s * 0.44f * size, y[1] = cy, x[2] = cx - s * 0.36f * size, y[2] = cy + q, k[0] = k[1] = k[2] = c;
        HstConvex(b, 3, x, y, k);
    } else {
        const float jx = cx + s * 0.26f * size;
        HstLine(b, cx - s * 0.22f * size, cy - 0.82f * q, jx, cy + 0.15f * w, w, c, c), HstLine(b, cx - s * 0.22f * size, cy + 0.82f * q, jx, cy - 0.15f * w, w, c, c);
    }
}
static float HstKeyCapW(const HstFont *f, float h, const char *key)   // (addition) how wide HstKeyCap draws it
{
    const int n = key ? (int)strlen(key) : 0;
    return n <= 1 ? h : HstMaxF(HstTextW(f, key, 0.86f * h) + 0.62f * h, 1.15f * h);
}
static void HstKeyCap(HstBatch *b, const HstLook *l, const HstFont *f, float cx, float cy, float h, const char *key)
{
    const float w = HstKeyCapW(f, h, key), x0 = HstRound(cx - 0.5f * w), y0 = HstRound(cy - 0.5f * h), th = 0.86f * h, px = b->px;
    const int pad = key && key[0] && !key[1] && strchr("ABXY", key[0]) != NULL;  // a pad's face button: round; a key: a cap with a foot
    const float x1 = x0 + HstRound(w), y1 = y0 + HstRound(h);
    if (!key || !key[0] || !(h > 4.0f) || !HstFin(cx + cy + h)) return;
    if (pad) {
        HstDisc(b, 0.5f * (x0 + x1), 0.5f * (y0 + y1), 0.5f * h, HstC(l, HstMix(l->track, l->panel1, 0.45f), 1.0f), HstC(l, HstMix(l->track, l->panel1, 0.65f), 1.0f));
        HstRing(b, 0.5f * (x0 + x1), 0.5f * (y0 + y1), 0.5f * h - HstMaxF(1.3f * px, 1.0f), 0.5f * h, 0.0f, 2.0f * HST_PI, HstC(l, l->textDim, 1.0f), HstC(l, l->textDim, 1.0f));
    } else {
        const float r = l->style == HSS_FLAT ? 0.0f : 0.20f * h;
        HstRRect(b, x0, y0, x1, y1, r, HstC(l, HstMix(l->line, l->panel1, 0.35f), 1.0f), HstC(l, HstMix(l->line, l->panel1, 0.55f), 1.0f));
        HstRRect(b, x0 + px, y0 + px, x1 - px, y1 - HstMaxF(0.14f * h, 2.0f), HstMaxF(r - px, 0.0f), HstC(l, HstMix(l->track, l->panel1, 0.25f), 1.0f), HstC(l, HstMix(l->track, l->panel1, 0.65f), 1.0f));
    }
    HstText(b, l, f, 0.5f * (x0 + x1), 0.5f * (y0 + y1) - (pad ? 0.0f : 0.05f * h) - HstTextMid(f, th), th, HSL_CENTRE, key, l->text, 1.0f);
}
// Drawn last over a box: the filter's own touch. At most HST_OVER_TRI triangles.
#define HST_OVER_TRI 1100
static void HstOverlay(HstBatch *b, const HstLook *l, float x0, float y0, float x1, float y1, float t)
{
    const float W = x1 - x0, H = y1 - y0, px = b->px;
    int i;
    if (l->vision == HBT_STOCK || !(l->over > 0.0f) || !(W > 4.0f) || !(H > 4.0f) || !HstFin(x0 + x1 + y0 + y1)) return;
    if (!HstFin(t)) t = 0.0f;
    if (l->scan) {                                    // the amplifier's lines, sitting on the screen's rows
        const float p = HstMaxF(HstRound(3.4f * px), HstMaxF(3.0f, ceilf(H / 330.0f))), y = ceilf(y0 / p) * p;
        const HstCol c = HstC(l, 0x000000u, l->scanA * HstMinF(l->over, 1.35f));
        for (i = 0; i < 340 && y + (float)i * p + 1.0f < y1; ++i) HstRect(b, HstRound(x0), y + (float)i * p, HstRound(x1), y + (float)i * p + HstMaxF(1.0f, HstRound(px)), c, c);
    }
    if (l->grain) {                                   // its grain: specks that jump twelve times a second
        const unsigned seed = (unsigned)(int)floorf(fmodf(t, 4096.0f) * 12.0f) * 2654435761u;
        for (i = 0; i < 90; ++i) {
            const float x = floorf(x0 + W * HstRnd(seed ^ (unsigned)i * 73856093u)), y = floorf(y0 + H * HstRnd(seed ^ (unsigned)i * 19349663u + 77u)), q = HstMaxF(1.0f, HstRound(px));
            HstRect(b, x, y, HstMinF(x + q, x1), HstMinF(y + q, y1), HstAdd(l, l->grainRgb, l->grainA * l->over * (0.35f + 0.65f * HstRnd((unsigned)i + 9u))), HstAdd(l, l->grainRgb, l->grainA * l->over * 0.35f));
        }
    }
    if (l->halo) HstFall(b, x0, y0, x1, y1, 0.0f, 0.0f, 0.09f * HstMinF(W, H), HstAdd(l, l->haloRgb, l->haloA * l->over), HstAdd(l, l->haloRgb, l->haloA * l->over));
    if (l->heat) {                                    // the camera's sensor rows: a slow warm band passing down
        const float q = 0.16f * H, y = y0 - q + (H + 2.0f * q) * (t * 0.11f - floorf(t * 0.11f));
        HstRect(b, x0, HstMaxF(y - q, y0), x1, HstClampF(y, y0, y1), HstAdd(l, 0x5058E0u, 0.0f), HstAdd(l, 0x5058E0u, 0.13f * l->over));
        HstRect(b, x0, HstClampF(y, y0, y1), x1, HstMinF(y + q, y1), HstAdd(l, 0x5058E0u, 0.13f * l->over), HstAdd(l, 0x5058E0u, 0.0f));
    }
    if (l->flames) {                                  // Spirit Vision: mist along the lower edge that breathes
        const int n = 12;
        for (i = 0; i < n; ++i) {
            const float a = 0.5f + 0.5f * sinf(t * 0.9f + (float)i * 1.7f), c = 0.5f + 0.5f * sinf(t * 0.9f + (float)(i + 1) * 1.7f), xa = x0 + W * (float)i / (float)n, xb = x0 + W * (float)(i + 1) / (float)n;
            const float ha = H * (0.05f + 0.06f * a), hb = H * (0.05f + 0.06f * c);
            HstQ(b, xa, y1 - ha, 0, xb, y1 - hb, 0, xa, y1, HstAdd(l, 0x86AEE0u, (0.10f + 0.10f * a) * l->over), xb, y1, HstAdd(l, 0x86AEE0u, (0.10f + 0.10f * c) * l->over));
        }
    }
    if (l->vision == HBT_SKETCH)                      // pencil: a second, looser outline and hatching in two corners
        for (i = 0; i < 14; ++i) {
            const float q = (0.012f + 0.0105f * (float)i) * HstMinF(W, H) + 3.0f * px, j = 2.0f * px * (HstRnd((unsigned)i * 31u + 5u) - 0.5f);
            HstLine(b, x0 + q + j, y0 + 2.0f * px, x0 + 2.0f * px, y0 + q - j, 1.0f, HstC(l, l->line, 0.40f), HstC(l, l->line, 0.12f));
            HstLine(b, x1 - q + j, y1 - 2.0f * px, x1 - 2.0f * px, y1 - q - j, 1.0f, HstC(l, l->line, 0.40f), HstC(l, l->line, 0.12f));
        }
}

// ---- the pointer (the same numbers the drawing uses)
static int HstDialHit(float cx, float cy, float r, float mx, float my)
{
    const float d = (mx - cx) * (mx - cx) + (my - cy) * (my - cy), q = 1.18f * r;
    return r > 0.0f && d <= q * q;                    // (NaN: no)
}
static float HstDialAt(float cx, float cy, float mx, float my, float prevU)
{
    const float dx = mx - cx, dy = my - cy;
    float a, u;
    const int fresh = !(prevU >= 0.0f);               // (addition) prevU < 0: the first press, any place on the dial counts
    prevU = HstSat(prevU);
    if (!HstFin(dx) || !HstFin(dy) || dx * dx + dy * dy < 4.0f) return prevU;  // on the hub no direction can be read
    a = atan2f(dx, -dy) - HST_DIAL_A0;                // 0 at the start, clockwise
    if (a < 0.0f) a += 2.0f * HST_PI;
    u = a / HST_DIAL_SPAN;
    if (fresh) return u <= 1.0f ? u : dx >= 0.0f ? 1.0f : 0.0f;
    if (u > 1.0f) return prevU >= 0.5f ? 1.0f : 0.0f; // in the gap: the end it came from
    if (prevU < 0.25f && u > 0.75f) return 0.0f;      // over the gap in one move: held at the end it left
    if (prevU > 0.75f && u < 0.25f) return 1.0f;
    return u;
}
static int HstBarHit(float x0, float y0, float x1, float y1, float mx, float my)
{
    const float h = y1 - y0, m = HstMaxF(1.4f * h, 6.0f);
    return x1 > x0 && h > 0.0f && mx >= x0 - m && mx <= x1 + m && my >= y0 - m && my <= y1 + m;
}
static float HstBarAt(float x0, float x1, float mx) { return x1 > x0 ? HstSat((mx - x0) / (x1 - x0)) : 0.0f; }

#endif
