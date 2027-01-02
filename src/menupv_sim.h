// menupv_sim.h: v3.88 P: the samples of the HUD page's rows, pure: a HstBatch, a HstLook and the values in; no game memory, no clock, no
// device. The floating menu's box (menupv_menu.inc) and the Options pages (hud.inc HudSampleC) draw with the same code, and the code is the
// real one: the curse ring is hudplus_sim.h HplCurseAt, the bars are hbdraw_sim.h HbdBar at their true size, the words hudstyle_sim.h's.
//   MPV_PLUS   Refined's health plus (menu.inc MhSample / hud.inc draw it themselves: they keep its state)
//   MPV_STOCK  the game's own gauge, from the game's own picture (256 x 256): frame 200 x 48 at canvas 22, 22, fill 134 x 5 at 41, 44, the
//              charge pie of radius 8 at 206, 47. The game's draw is not called: the menu has the HUD's visible word shut
//              v3.90 HUD (the user, 2026-12-25): also while Playable Eileen is On (a preview only: in play her own HUD setting decides)
//   MPV_CURSE  the curse meter's four stages side by side     MPV_BARS  three dark figures, dark to light behind them, with real bars
// Nothing is kept between two calls. After hudplus_sim.h and hbdraw_sim.h (hudbars.inc). Tests: test\menupv_test.c.
#ifndef MENUPV_SIM_H
#define MENUPV_SIM_H
#include "stockbar_sim.h"  // v4.7.0 HDBAR
#include "hudbelt_sim.h"  // v3.91 LOOK: the belt cursor's colours
//   MPV_BELT   v3.91 LOOK: the belt's cursor on a weapon and on an item, in the colours of the three belt rows
enum { MPV_NONE, MPV_PLUS, MPV_STOCK, MPV_CURSE, MPV_BARS, MPV_BELT, MPV_N };
static const char *const kPvwName[MPV_N] = { "none", "the health plus", "the game's gauge", "Curse Meter", "Health Bars", "the belt's cursor" };
typedef struct {
    int curse, bars, list;                     // Curse Meter (HB_CMV_*); Health Bars 0 Off, 1 Locked Target, 2 All Near; Placement HUD
    float opac;                                // Bar Opacity, 0.1 .. 1
    const char *tag; float th[3];              // whose ring (EILEEN, PLAYER) and where its stages begin
    void *gauge;                               // the gauge's picture (IDirect3DTexture8), NULL = words
    float hp, charge;                          // the stock gauge's: 0 .. 1
    float fsK, t;                              // Filter Strength's factor (HstVisionNow); seconds, for what moves by itself
    unsigned cur[2]; int row;                  // v3.91 LOOK: the cursor's colour on a weapon, on an item; the chosen row (HUDR_*, -1 = none)
    int hdOn; StbIn hd; float size;            // v4.7.0 HDBAR: Health Bar HD: the same drawing as in play; the row Size
} PvwSet;
// v3.91 LOOK: which rows show the belt, what a row wants to see first (hud_sim.h HUDA_*), and whether the chosen row or its value is a new one
static int PvwOnBelt(int hudRow) { return hudRow == HUDR_BELT || hudRow == HUDR_WCUR || hudRow == HUDR_ICUR; }
static int PvwAsk(int hudRow)
{
    return hudRow == HUDR_CHARGE || hudRow == HUDR_RING || hudRow == HUDR_SFX ? HUDA_CHARGE : hudRow == HUDR_REGEN ? HUDA_HEAL : hudRow == HUDR_COLOUR || hudRow == HUDR_LINE ? HUDA_HEALTH : HUDA_LOOP;
}
typedef struct { int on, row, val; } PvwTurn;
static int PvwTurned(PvwTurn *t, int row, int val)
{
    const int is = !t->on || t->row != row || t->val != val;
    t->on = 1, t->row = row, t->val = val;
    return is;
}
// what the box shows for the chosen row: the two rows with samples of their own, else the health as HUD Style draws it
static int PvwKind(int onCurse, int onBars, int stockStyle) { return onCurse ? MPV_CURSE : onBars ? MPV_BARS : !stockStyle ? MPV_PLUS : MPV_STOCK; }

static void PvwText(HstBatch *b, const HstLook *l, float x, float cy, float h, int align, const char *s, float maxW)
{
    const HstFont *const f = HstFontNow();
    HstTextFit(b, l, f, x, cy - HstTextMid(f, h), h, align, s, l->textDim, 1.0f, maxW);
}
static float PvwUnit(float x0, float y0, float x1, float y1) { return HplMin((y1 - y0) / 102.0f, (x1 - x0) / 250.0f); }
static void PvwLabel(HstBatch *b, const HstLook *l, int kind, float x0, float y0, float x1, float y1)  // "Sample", in the corner
{
    const float u = PvwUnit(x0, y0, x1, y1), in = kind == MPV_BARS ? 1.0f : 0.0f;  // (off the haze's edge)
    PvwText(b, l, x0 + (4.0f + 2.0f * in) * u, y0 + (9.0f + in) * u, 15.0f * u, HSL_LEFT, "Sample", 110.0f * u);
}

// ---------------------------------------------------------------- the game's gauge
static void PvwPic(HstBatch *b, void *tex, int grey, float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, const float c[4])
{
    HstP p[4];
    int i, k;
    if (!tex || !(x1 > x0) || !(y1 > y0)) return;
    for (i = 0; i < 4; ++i) {
        p[i].x = i & 1 ? x1 : x0, p[i].y = i & 2 ? y1 : y0, p[i].u = (i & 1 ? u1 : u0) / 256.0f, p[i].v = (i & 2 ? v1 : v0) / 256.0f;
        for (k = 0; k < 4; ++k) p[i].c[k] = c[k];
    }
    HstP3(b, HST_USER, tex, grey, &p[0], &p[1], &p[2]), HstP3(b, HST_USER, tex, grey, &p[1], &p[3], &p[2]);
}
static void PvwPs2(const HstLook *l, unsigned bgr, float a, float o[4])  // the game's colour (0x80 = full) as the look shows it: premultiplied B, G, R, A
{
    unsigned rgb = 0;
    int i;
    for (i = 0; i < 24; i += 8) { const unsigned v = (bgr >> i & 255) * 2; rgb |= (v > 255 ? 255 : v) << (16 - i); }
    rgb = HstMap(l, rgb, HSR_FILL), a = HplSat(a) * l->a;
    o[0] = (float)(rgb & 255) * a, o[1] = (float)(rgb >> 8 & 255) * a, o[2] = (float)(rgb >> 16 & 255) * a, o[3] = 255.0f * a;
}
static unsigned PvwGaugeCol(float r, float t)  // the fill by its level: blue when full, over green to red, with the game's pulse
{
    static const struct { unsigned full, empty; float frames, amp; } kB[4] = {  // under 0.3 | 0.5 | 1 | full
        { 0x002050, 0x002050, 16.0f, 64.0f }, { 0x205020, 0x002050, 24.0f, 48.0f }, { 0x502020, 0x205020, 0.0f, 0.0f }, { 0x502020, 0x205020, 64.0f, 16.0f } };
    const int k = r < 0.3f ? 0 : r < 0.5f ? 1 : r < 1.0f ? 2 : 3;
    const float w = kB[k].frames > 0.0f ? sinf(fmodf(t * 30.0f / kB[k].frames, 1.0f) * 6.2831853f) * kB[k].amp : 0.0f;
    unsigned c = 0;
    int i;
    for (i = 0; i < 24; i += 8) {
        const float a = (float)(kB[k].full >> i & 255), e = (float)(kB[k].empty >> i & 255);
        c |= (unsigned)HplClamp(e + (a - e) * r + w, 0.0f, 255.0f) << i;
    }
    return c;
}
#define PVW_GAUGE_A 0.7f   // the game's own strength of it at rest
static void PvwStock(HstBatch *b, const HstLook *l, const PvwSet *s, float cx, float cy, float sx, float sy)  // sx, sy: pixels a canvas unit
{
    const float r = HplSat(s->hp), q = HplSat(s->charge), x = cx - 100.0f * sx, y = cy - 24.0f * sy;
    const int grey = l->vision != HBT_STOCK;
    float c[4];
    if (s->hdOn) {                             // v4.7.0 HDBAR: 100 % is 0.77 of the box, so 200 % still fits
        const float z = 0.96f * (s->size < 1.0f ? 0.4f + 0.4f * s->size : 0.56f + 0.24f * s->size);
        StbIn in = s->hd;
        in.x = cx - 100.0f * sx * z, in.y = cy - 24.0f * sy * z, in.kx = sx * z, in.ky = sy * z;
        StbDraw(b, l, &in);
        return;
    }
    PvwPs2(l, PvwGaugeCol(r, s->t), PVW_GAUGE_A, c);
    PvwPic(b, s->gauge, grey, x + 19.0f * sx, y + 22.0f * sy, x + (19.0f + 134.0f * r) * sx, y + 27.0f * sy, 248.0f, 49.0f, 256.0f, 54.0f, c);
    if (q > 0.0f) {                            // brighter with the charge; full: five pulses a second
        const float k = 72.0f * (q < 1.0f ? q : sinf(s->t * 31.415927f));
        const unsigned raw = (unsigned)HplClamp(2.0f * (64.0f + k), 0.0f, 255.0f) << 16 | (unsigned)HplClamp(2.0f * (48.0f + k), 0.0f, 255.0f) << 8 | (unsigned)HplClamp(2.0f * k, 0.0f, 255.0f);
        const HstCol p = HstC(l, HstMap(l, raw, HSR_FILL), 0.62f);
        HplArc(b, x + 184.0f * sx, y + 25.0f * sy, 0.0f, 8.0f * sy, 0.0f, 6.2831853f * q, p, p, 48);
    }
    PvwPs2(l, 0x808080, PVW_GAUGE_A * 0.625f, c);
    PvwPic(b, s->gauge, grey, x, y, x + 200.0f * sx, y + 47.0f * sy, 0.0f, 0.0f, 200.0f, 47.0f, c);  // (47: row 48 of the picture is the next drawing's)
}

// ---------------------------------------------------------------- the curse ring's stages
static int PvwStages(const float th[3], float v[4], int st[4])  // a curse that stands in each stage; a stage without room (two marks at one place) is left out
{
    int n = 1, i;
    v[0] = 0.0f, st[0] = 0;
    for (i = 0; i < 3; ++i) {
        const float a = th[i], z = i < 2 ? th[i + 1] : 1.0f, in = i ? 0.10f : 0.05f;
        if (i < 2 && !(z > a)) continue;
        v[n] = i == 2 ? 1.0f : a + HplMin(in, 0.5f * (z - a)), st[n] = i + 1, ++n;
    }
    return n;
}
static float PvwCurseFrom(const float th[3])  // v3.91 LOOK: where a round through the stages starts (0 .. 1): at the second stage with a curse, or the last
{
    float v[4];
    int st[4];
    const int n = PvwStages(th, v, st);
    return n < 2 ? 0.0f : ((float)(n > 2 ? 2 : 1) + 0.01f) / (float)n;
}
static void PvwRing(HstBatch *b, const HstLook *l, const PvwSet *s, int i, float cx, float cy, float k)  // stage i of the list; k = pixels a canvas row
{
    static const char *const kName[4] = { "CLEAR", "HAUNTED", "CURSED", "POSSESSED" };
    float v[4];
    int st[4];
    HplIn in;
    const int n = PvwStages(s->th, v, st), off = s->curse == HB_CMV_OFF;
    if (i < 0 || i >= n) return;
    cy -= 4.0f * k;                            // (its name stands under it)
    if (off || (s->curse == HB_CMV_WITH && i == 0)) {
        const HstCol c = HstC(l, l->line, 0.8f);
        HplArc(b, cx, cy, 16.4f * k, 17.0f * k, 0.0f, 6.2831853f, c, c, 48);
        if (off || HstTextW(HstFontNow(), "No curse", 7.4f * k) <= 30.0f * k) PvwText(b, l, cx, cy, 7.4f * k, HSL_CENTRE, off ? "Off" : "No curse", 30.0f * k);
        else {                                 // too small for words inside it: under it, where the others have their names
            const float px = HplMax(1.0f, k * 448.0f / 1080.0f);
            HplTag(b, l, cx, cy + (HPL_CURSE_R + 3.4f) * k, 0.92f * k, "NO", l->textDim, 0.9f, px);
            HplTag(b, l, cx, cy + (HPL_CURSE_R + 9.6f) * k, 1.08f * k, "CURSE", l->textDim, 0.9f, px);
        }
        return;
    }
    HplRest(&in, 1.0f, 0.0f);
    in.curseOn = 1, in.curse = v[i], in.curseStage = st[i], in.curseA = in.curseLabelA = 1.0f, in.secs = s->t, in.curseTag = s->tag, in.curseName = kName[st[i]];
    memcpy(in.curseTh, s->th, sizeof in.curseTh);
    HplCurseAt(b, l, &in, cx, cy, k, HplMax(1.0f, k * 448.0f / 1080.0f));
}
static void PvwCurse(HstBatch *b, const HstLook *l, const PvwSet *s, float x0, float y0, float x1, float y1, float sy)
{
    const float W = x1 - x0, H = y1 - y0;
    float v[4], one, two;
    int st[4], n, i, col, row;
    if (s->curse == HB_CMV_OFF) { PvwText(b, l, 0.5f * (x0 + x1), 0.5f * (y0 + y1), 0.22f * HplMin(H, 0.4f * W), HSL_CENTRE, "Off: no curse meter", W); return; }
    n = PvwStages(s->th, v, st);
    one = HplMin(H / 58.0f, W / (50.0f * (float)n)), two = HplMin(H / 116.0f, W / 100.0f);  // a ring and its names take 50 x 58
    col = two > 1.3f * one && n > 2 ? 2 : n, row = (n + col - 1) / col;                     // (a narrow box: two rows of two)
    one = HplMin(sy, HplMax(one, col == 2 ? two : 0.0f));                                  // never over the true size
    for (i = 0; i < n; ++i) PvwRing(b, l, s, i, x0 + W * ((float)(i % col) + 0.5f) / (float)col, y0 + H * ((float)(i / col) + 0.5f) / (float)row, one);
}

// ---------------------------------------------------------------- the enemies' bars
static void PvwBar(HstBatch *b, const HbdLook *lk, const HbdIn *in, float H, float now)  // HbdBar's triangles into the batch
{
    static HbdVtx v[4096];                     // (filled and read inside this call)
    HbdSink s;
    int i, k;
    s.v = v, s.n = 0, s.max = 4095;
    HbdBar(&s, in, lk, H, now);
    for (i = 0; i + 2 < s.n; i += 3) {
        float x[3], y[3];
        HstCol c[3];
        for (k = 0; k < 3; ++k) {
            const unsigned q = v[i + k].c, a = q >> 24;
            x[k] = v[i + k].x + 0.5f, y[k] = v[i + k].y + 0.5f;
            c[k] = a << 24 | ((q >> 16 & 255) * a + 127) / 255 << 16 | ((q >> 8 & 255) * a + 127) / 255 << 8 | ((q & 255) * a + 127) / 255;
        }
        HstTri(b, x, y, c);
    }
}
static void PvwFigure(HstBatch *b, float cx, float top, float bot, HstCol c)  // head, neck, trunk, hanging arms; cut at the box's edge
{
    const float h = (bot - top) * 1.35f, r = 0.105f * h;
    HstDisc(b, cx, top + r, r, c, c);
    HstRRect(b, cx - 0.045f * h, top + 1.5f * r, cx + 0.045f * h, top + 2.8f * r, 0.02f * h, c, c);
    HstRRect(b, cx - 0.17f * h, top + 2.35f * r, cx + 0.17f * h, bot + 0.3f * h, 0.075f * h, c, c);
    HstLine(b, cx - 0.155f * h, top + 3.0f * r, cx - 0.205f * h, bot + 0.05f * h, 0.075f * h, c, c);
    HstLine(b, cx + 0.155f * h, top + 3.0f * r, cx + 0.205f * h, bot + 0.05f * h, 0.075f * h, c, c);
}
static void PvwBars(HstBatch *b, const HstLook *l, const PvwSet *s, float x0, float y0, float x1, float y1)
{
    static const float kHp[3] = { 0.85f, 0.55f, 0.30f };
    const float w = (x1 - x0) / 3.0f, h = y1 - y0, H = HplMin(b->h, HplMin(h / 0.115f, w / 0.125f));  // the bars' size goes by the picture's height
    const unsigned haze = l->vision == HBT_STOCK ? 0x8A8C90u : l->line, fig = l->vision == HBT_STOCK ? 0x15161Au : l->vision == HBT_THERMAL ? 0xE0903Cu : l->panel1;
    HbdLook lk;
    int i;
    HbdLookSet(l->vision, s->fsK, &lk);
    HstRectH(b, x0, y0, x1, y1, HstC(l, haze, 0.10f), HstC(l, haze, 0.62f));  // dark at the left, a lamp-lit wall at the right: the opacity shows on both
    for (i = 0; i < 3; ++i) {
        const float cx = x0 + w * ((float)i + 0.5f) - (s->list ? 0.055f * H : 0.0f), top = y0 + (i == 1 ? 0.40f : 0.46f) * h;
        HbdIn d;
        PvwFigure(b, cx, top, y1, HstC(l, fig, 0.96f));
        if (s->bars <= 0 || (s->bars == 1 && i != 1)) continue;
        memset(&d, 0, sizeof d);
        d.x = cx, d.y = top - 0.012f * H, d.a = s->opac * l->a, d.shown = d.trail = kHp[i], d.guard = d.rise = -1.0f, d.id = 7u + (unsigned)i;
        if (i == 1) d.locked = 1, d.trail = 0.72f, d.heat = 0.8f;
        if (i == 2 && l->vision != HBT_THERMAL) d.ghost = 1, d.guard = 0.6f;    // (Thermal Vision shows no bar for a ghost: there the third is an ordinary enemy)
        if (s->list) d.x = x1 - 0.012f * H - HbdReach(H, 0) - 0.5f * HbdBarW(H, 0), d.y = y0 + (0.030f + 0.034f * (float)(i == 1 ? 0 : i == 0 ? 1 : 2)) * H;  // the locked one on top
        PvwBar(b, &lk, &d, H, s->t);
    }
}

// ---------------------------------------------------------------- v3.91 LOOK: the belt's cursor
static void PvwSlot(HstBatch *b, const HstLook *l, const PvwSet *s, int item, float cx, float cy, float k)  // a frame of the belt, 40 k wide, with its name below
{
    const float r = 20.0f * k, w = HplMax(2.4f * k, b->px);
    const int other = (s->row == HUDR_WCUR && item) || (s->row == HUDR_ICUR && !item);  // (the row is about the other one: this one stands back)
    const float a = other ? 0.40f : 0.86f + 0.14f * sinf(s->t * 4.0f);
    const unsigned rgb = l->vision == HBT_STOCK ? s->cur[item] : HbltSelRgb(l, item ? HBLS_ITEM : HBLS_WEAPON);
    const HstCol c = HstC(l, rgb, a), in = HstC(l, rgb, 0.16f * a), g = HstC(l, l->textDim, 0.95f), d = HstC(l, l->line, 1.0f);
    HstRRect(b, cx - r, cy - r, cx + r, cy + r, 4.0f * k, HstC(l, l->panel1, 0.92f), HstC(l, l->panel1, 0.92f));
    HstRRect(b, cx - r, cy - r, cx + r, cy + r, 4.0f * k, in, in);
    if (item) {                                // a flask
        HstRRect(b, cx - 6.5f * k, cy - 5.0f * k, cx + 6.5f * k, cy + 12.0f * k, 3.0f * k, g, g);
        HstRect(b, cx - 2.8f * k, cy - 10.0f * k, cx + 2.8f * k, cy - 4.5f * k, g, g);
        HstRRect(b, cx - 4.2f * k, cy - 13.0f * k, cx + 4.2f * k, cy - 9.0f * k, 1.2f * k, d, d);
    } else {                                   // a pipe
        HstLine(b, cx - 10.0f * k, cy + 11.0f * k, cx + 8.0f * k, cy - 9.0f * k, 4.6f * k, g, g);
        HstLine(b, cx + 3.0f * k, cy - 11.5f * k, cx + 11.0f * k, cy - 4.0f * k, 5.6f * k, g, g);
    }
    HstRRectLine(b, cx - r, cy - r, cx + r, cy + r, 4.0f * k, w, c);
    PvwText(b, l, cx, cy + r + 8.0f * k, 12.0f * k, HSL_CENTRE, item ? "Item" : "Weapon", 46.0f * k);
}
static void PvwBelt(HstBatch *b, const HstLook *l, const PvwSet *s, float cx, float cy, float k)  // k = pixels a unit: 100 x 60 units
{
    PvwSlot(b, l, s, 0, cx - 25.0f * k, cy - 7.0f * k, k), PvwSlot(b, l, s, 1, cx + 25.0f * k, cy - 7.0f * k, k);
}

// ---------------------------------------------------------------- the box
// x0 .. y1 = its inside; sx, sy = pixels a canvas unit (sx with the window's squeeze). MPV_PLUS is the caller's
static void PvwDraw(HstBatch *b, const HstLook *l, int kind, const PvwSet *s, float x0, float y0, float x1, float y1, float sx, float sy)
{
    const float cx = 0.5f * (x0 + x1), cy = 0.5f * (y0 + y1), h = 0.22f * HplMin(y1 - y0, 0.4f * (x1 - x0));
    if (!b || !l || !s || !(x1 - x0 >= 8.0f) || !(y1 - y0 >= 8.0f) || !(sx > 0.0f) || !(sy > 0.0f)) return;
    if ((kind == MPV_CURSE || kind == MPV_BARS) && PvwUnit(x0, y0, x1, y1) < 0.9f) y0 += 17.0f * PvwUnit(x0, y0, x1, y1);  // (a small or narrow box: "Sample" stands over the picture, not on it)
    if (kind == MPV_CURSE) PvwCurse(b, l, s, x0, y0, x1, y1, sy);
    else if (kind == MPV_BELT) PvwBelt(b, l, s, cx, cy, HplMin((y1 - y0) / 64.0f, (x1 - x0) / 104.0f));  // v3.91 LOOK
    else if (kind == MPV_BARS) PvwBars(b, l, s, x0, y0, x1, y1);
    else if (kind == MPV_STOCK && !s->gauge && !s->hdOn) PvwText(b, l, cx, cy, h, HSL_CENTRE, "Stock: the game's own gauge", x1 - x0);
    else if (kind == MPV_STOCK) {
        const float z = HplMin(1.0f, HplMin((x1 - x0) / (200.0f * sx), (y1 - y0) / (50.0f * sy)));
        PvwStock(b, l, s, cx, cy, sx * z, sy * z);
    }
}
// No room for the box in the window (menu_sim.h MfLayoutPage): it stands beside it, in the wider free side, level with the rows.
// win = the window's x, y, w, h; u = its unit in pixels; m = the edge kept free. 1 = o is the box, 0 = no room there either.
static int PvwBeside(float W, float H, const float win[4], float u, float m, float o[4])
{
    const float L = win[0], R = W - win[0] - win[2], fr = HplMax(L, R) - 2.0f * m, w = HplMin(fr, 418.0f * u);
    const float h = w < 0.30f * H ? 0.24f * H : HplMax(0.30f * w, w < 250.0f * u ? 0.16f * H : 0.13f * H);   // (narrow: higher, for two rows of rings)
    if (!(w >= 0.17f * H) || !(h < H - 2.0f * m)) return 0;
    o[0] = L >= R ? L - m - w : win[0] + win[2] + m, o[1] = HplMin(win[1] + 0.55f * win[3], H - m - h), o[2] = o[0] + w, o[3] = o[1] + h;
    return 1;
}
#endif
