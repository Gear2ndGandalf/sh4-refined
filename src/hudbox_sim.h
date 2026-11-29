// v3.63 HW363: the HUD box (Interface > HUD Width; [Window] HudWidth = 4:3 / 16:9 / Full). Pure math, no game memory:
// test\hudbox_sim_test.c. The plan: staging/v363_feedback/w6_hud/PLAN.md; aspect research staging/aspect_research/REPORT.md
// section 4 stage 4 (FusionFix's HudAspectRatioConstraint, the user's choice 2026-11-29: "offer the 16:9 box, keep 4:3 as
// the default").
//
// Menus43 draws every 2D canvas (512 x 448 units) squeezed by S = (W/H) / (4/3) into the 4:3 middle of the screen (the
// "interface" constants, sh4windowmod.c SetConstants2D). The HUD box is a centred box of B times the 4:3 width:
//   4:3   B = 1                 (today: the HUD in the 4:3 middle)
//   16:9  B = min(S, 4/3)       (16:9 is 4/3 times as wide as 4:3; at 16:10 / 16:9 the box is the whole screen)
//   Full  B = S                 (the screen's edges)
// Never under 1 (a shape narrower than 4:3 has no squeeze: S < 1 is taken as 1). A HUD piece keeps its size; only its
// place moves: a piece on the LEFT moves left by D = 256 (B - 1) canvas units, one on the RIGHT right by D, a centred one
// (the item belt, subtitles, the message box, the quick save note) stays. In pixels a canvas unit is W / (512 S).
// Playable Eileen's health plus maps its canvas x through the export SH4WM_Scale2D as  vw/2 + (x - 256) vw / (512 s);
// inside the game's HUD call the export answers s = S / B (HwExportS), which puts the plus's left anchor on the box's left
// edge at its own size (its [HUD] Aspect=Auto makes the size independent of s). Its curse ring uses the same map for its
// centre: it spreads by B about the middle (HwSpreadX).
#ifndef HUDBOX_SIM_H
#define HUDBOX_SIM_H

enum { HW_43, HW_169, HW_FULL, HW_N };
#define HW_DEF HW_43
#define HW_B169 (4.0f / 3.0f)  // 16:9 over 4:3: (16/9) / (4/3)

static const char *const kHwIni[HW_N] = { "4:3", "16:9", "Full" };  // [Window] HudWidth, as written
static const char *const kHwName[HW_N] = { "4:3", "16:9", "Full" };  // the row's values

static int HwLowerEq(const char *a, const char *b)  // a case-blind compare that ignores spaces in a
{
    for (;; ++a) {
        char ca, cb;
        while (*a == ' ' || *a == '\t') ++a;
        ca = *a, cb = *b;
        if (ca >= 'A' && ca <= 'Z') ca = (char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z') cb = (char)(cb - 'A' + 'a');
        if (ca != cb) return 0;
        if (!ca) return 1;
        ++b;
    }
}
// the ini word: 4:3 / 43 / 4x3 / 0, 16:9 / 169 / 16x9 / 1, Full / 2; empty = the default (known); *known = 0 for anything else
static int HwParse(const char *s, int *known)
{
    *known = 1;
    if (!s || !s[0]) return HW_DEF;
    if (HwLowerEq(s, "4:3") || HwLowerEq(s, "43") || HwLowerEq(s, "4x3") || HwLowerEq(s, "0")) return HW_43;
    if (HwLowerEq(s, "16:9") || HwLowerEq(s, "169") || HwLowerEq(s, "16x9") || HwLowerEq(s, "1")) return HW_169;
    if (HwLowerEq(s, "full") || HwLowerEq(s, "2")) return HW_FULL;
    *known = 0;
    return HW_DEF;
}

// S of a game size, as SetConstants2D (3w / 4h); 1 for a size of nothing
static float HwSqueeze(int w, int h) { return w > 0 && h > 0 ? (3.0f * (float)w) / (4.0f * (float)h) : 1.0f; }
// the box's width in 4:3 widths (1 .. S)
static float HwBoxB(int mode, float S)
{
    if (!(S > 1.001f) || S > 16.0f) return 1.0f;  // 4:3 or narrower (or a broken S): no box to widen
    if (mode == HW_FULL) return S;
    if (mode == HW_169) return S < HW_B169 ? S : HW_B169;
    return 1.0f;
}
// D: canvas units a side piece moves outward (0 at 4:3 or with HudWidth 4:3)
static float HwShift(int mode, float S) { return 256.0f * (HwBoxB(mode, S) - 1.0f); }
// a piece's move in canvas units by its side (-1 left, +1 right, 0 centred)
static float HwSideDx(int side, int mode, float S) { return side < 0 ? -HwShift(mode, S) : side > 0 ? HwShift(mode, S) : 0.0f; }
// the export's answer inside the game's HUD call (Playable Eileen's plus and ring): S / B, 1 without a squeeze
static float HwExportS(int mode, float S)
{
    const float B = HwBoxB(mode, S);
    if (!(S > 1.001f) || S > 16.0f) return 1.0f;
    return S / B;
}
// where a canvas x lands (in canvas units of the 4:3 middle) under the export's S / B: spread by B about the middle
static float HwSpreadX(float x, int mode, float S) { return 256.0f + (x - 256.0f) * HwBoxB(mode, S); }
// a canvas x (moved by dx canvas units) in pixels of a W-wide screen with the squeeze S (vx = the viewport's left)
static float HwPxX(float x, float dx, float vx, float W, float S)
{
    const float s = S > 1.001f && S <= 16.0f ? S : 1.0f;
    return vx + 0.5f * W + (x + dx - 256.0f) * W / (512.0f * s);
}
// the box's edges in pixels (x0, x1) of a W-wide screen: the 4:3 middle at HudWidth 4:3, the screen at Full
static void HwBoxPx(int mode, float W, float S, float *x0, float *x1)
{
    const float s = S > 1.001f && S <= 16.0f ? S : 1.0f, half = 0.5f * W * HwBoxB(mode, s) / s;
    *x0 = 0.5f * W - half, *x1 = 0.5f * W + half;
}

// ---------------------------------------------------------------- the game's HUD pieces, by the call that draws them
// Return addresses of the calls into the sprite draw 0x565840 / the 2D flush 0x564210, checked against the stock exe
// (SH4Decomp orig\sh4.exe md5 15a85581): the HP gauge 0x50EC40 (reached only by `jmp 50EC40` at 0x4F4A33, the HUD render
// 0x4F4A20's tail; Playable Eileen's HudRender replaces that jmp and calls 0x50EC40 itself for its Original style) draws
// its fill, change and frame sprites with `call 565840` at 0x50ED14 / 0x50ED51 / 0x50ED80 and the charge pie 0x50EA60
// (called only at 0x50ECE3) flushes with `call 564210` at 0x50EBBB; Room 302's eye icon 0x4F4B50 (reached by `jmp` at
// 0x4EF940) draws with `call 565840` at 0x4F4D11 / 0x4F4EDC / 0x4F4F62. All of them sit on the left (the gauge 22 .. 222,
// the pie at 206, the eye at 117 or Playable Eileen's 182 x A): side -1. The item belt 0x516AC0 and its cursor are centred
// (17 .. 497): never moved.
#define HW_RET_GAUGE_FILL   0x50ED19u
#define HW_RET_GAUGE_CHANGE 0x50ED56u
#define HW_RET_GAUGE_FRAME  0x50ED85u
#define HW_RET_PIE_FLUSH    0x50EBC0u
#define HW_RET_EYE_0        0x4F4D16u
#define HW_RET_EYE_1        0x4F4EE1u
#define HW_RET_EYE_2        0x4F4F67u
// the side of a sprite drawn from this return address (0 = not a HUD piece: left alone)
static int HwSpriteSide(unsigned long ret)
{
    return ret == HW_RET_GAUGE_FILL || ret == HW_RET_GAUGE_CHANGE || ret == HW_RET_GAUGE_FRAME || ret == HW_RET_EYE_0 ||
           ret == HW_RET_EYE_1 || ret == HW_RET_EYE_2 ? -1 : 0;
}
static int HwFlushSide(unsigned long ret) { return ret == HW_RET_PIE_FLUSH ? -1 : 0; }

// ---------------------------------------------------------------- Refined's own rings (hudbars.inc), in pixels
// Refined's companion curse ring at its own place (canvas 452, 42: the right) moves right by D. The small ring beside
// Playable Eileen's ring keeps its canvas offset from PE's ring, whose centre PE draws spread by B (HwSpreadX): the pair
// stays together wherever PE puts its ring.
static float HwRingPx(float cx, float W, float S, int mode) { return HwPxX(cx, HwSideDx(+1, mode, S), 0.0f, W, S); }
static float HwRingBesidePx(float cx, float peX, float W, float S, int mode)
{
    return HwPxX(HwSpreadX(peX, mode, S) + (cx - peX), 0.0f, 0.0f, W, S);
}
#endif
