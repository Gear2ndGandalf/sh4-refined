// v3.80 E2: Red Remains and Infrared Film (staging\v377\PROPOSAL_FILTERS.md P1 / P2): their ps.1.1 shaders, constants
// and a float model of each (pure; screenfx.inc includes it after post_sim.h; test\fxorder_test.c lints and samples it;
// tools\filter_mockup.py is the same maths in numpy for the stills).
// Both are one full-screen pass over t0 = the frame (kFxPsTex 1), proven forms only (tex; dp3, add / add_sat, mul /
// mul_x2, mad, lrp; one constant each; at most 8). Filter Strength: Low / Medium are the shared plain-picture mix
// (preview.inc PvFsMix), High the constants below (k 1), Ultra the same constants built with k 1.35 (PvFsConstsApply).
#ifndef FXLOOK_SIM_H
#define FXLOOK_SIM_H
#include <math.h>

// ---------------------------------------------------------------- Red Remains
// The world turns grey; only reds keep their colour. m = sat(16 (r - g x G - b x B)): r - g - 0.4 b is above 0 only where
// red clearly leads (SH4's reds are dark and dull: a book 0.30 / 0.19 / 0.14 gives 0.055, a brown wall 0.24 / 0.21 / 0.19
// -0.05, skin in shade 0.15 / 0.12 / 0.10 -0.01), x 16 (dp3_x2, then three add_sat doublings). out = sat(2 gain lrp(m b,
// t0, L)): gain a touch above 1 and colder in blue (a grey photograph); b the kept red's saturation (High 1).
// Ultra (v3.80 E3): the same mask, the kept reds' saturation x 1.35 (b: lrp past the picture, away from the grey) and the
// gain's lift x 1.35. (E2's Ultra divided the green / blue weights instead: orange-reds kept their colour and Ultra drew
// CLOSER to the game's picture than High: the user's stills. E3 freed an instruction for b by folding the first doubling
// into the dp3 as _x2.) c0 luma, c1 (1, -G, -B), c2 gain / 2, c3 b / 2.
// v3.81 E4 ("more clever than grey + red", "stand out more"): the same base, plus
// - a softer rim and a slightly wider mask: x = r - 0.95 g - 0.5 b, x 8 (v3.80: r - g - 0.4 b, x 16). The plan's lifted
//   r - 0.8 g - 0.3 b was tried: its stills kept a yellow lamp shade and skin in colour (bright warm colours have a large
//   r - g), so the "only red" look went; this mask keeps lamps grey (0.98 / 0.78 / 0.47: m 0.03) and still finds the book;
// - clear reds lerped PAST the picture: w = 2 b m (b the kept reds' saturation; w up to 2 b): blood more vivid than the game's;
// - a chromatic red ghost: t1 = the frame again, RR_GHOST_PX right and half that down; inside the mask its red is added
//   (red only: c4 = (glow, 0, 0)), so reds glow and gain a faint offset double;
// - a heartbeat: the glow and the saturation beat (lub-dub, RrPulse), 60 bpm, faster as the player's HP falls (RrBpm: the
//   float pair the mod already reads, spiritfire.inc / quicksave.inc).
// The gain is folded into the grey (c0 = luma x gain, a scalar): v3.80's faint cold cast (1.05 / 1.06 / 1.09) is gone, the
// instruction went to the ghost. out = lrp(w, t0, gain L) + w t1.r glow. c0 luma x gain, c1 (1, -0.95, -0.5), c3 b,
// c4 (glow, 0, 0). Ultra: b, glow and the gain's lift x 1.35 (clamped); Low / Medium: PvFsMix. 4 constants, 8 arithmetic.
#define RR_WG 0.95f        // v3.81 E4 (v3.80: 1.0 / 0.4, x 16)
#define RR_WB 0.50f
#define RR_GAIN  0.06f     // the grey's lift at High (x 1.06)
#define RR_SAT   0.85f     // b at High (w peaks at 1.7)
#define RR_GLOW  0.30f     // the ghost's red at High
#define RR_GHOST_PX 2.0f   // t1's offset (720p pixels; screenfx.inc scales it)
#define RR_BEAT_GLOW 0.80f   // the glow x (1 + 0.8 p) on a beat
#define RR_BEAT_SAT  0.15f   // b x (1 + 0.15 p)
static const PsTok kPsRedRem[] = { PS_VER, PS_TEX(0), PS_TEX(1),
    I_DP3, D_R(0) | D_X2, S_T(0), S_C(1),          // r0 = 2 x
    I_ADD, D_R(0) | D_SAT, S_R(0), S_R(0),         // x 4
    I_ADD, D_R(0) | D_SAT, S_R(0), S_R(0),         // m = sat(8 x): the mask, a soft rim
    I_MUL, D_R(0) | D_X2, S_R(0), S_C(3),          // w = 2 b m
    I_DP3, D_R(1), S_T(0), S_C(0),                 // r1 = gain L
    I_LRP, D_R(1), S_R(0), S_T(0), S_R(1),         // colour where red (past the picture), grey elsewhere
    I_MUL, D_R(0), S_R(0), S_T(1),                 // w t1 (the ghost)
    I_MAD, D_R(0), S_R(0), S_C(4), S_R(1),         // + its red only
    PS_END };
static float FxRrClamp(float x) { return x < -1.0f ? -1.0f : x > 1.0f ? 1.0f : x; }
static void FxRrConsts(float k, float c[][4])
{
    int r, i;
    for (r = 0; r < 8; ++r)
        for (i = 0; i < 4; ++i) c[r][i] = 0.0f;
    const float g = 1.0f + RR_GAIN * k;
    c[0][0] = 0.299f * g, c[0][1] = 0.587f * g, c[0][2] = 0.114f * g;
    c[1][0] = 1.0f, c[1][1] = -RR_WG, c[1][2] = -RR_WB;  // the same mask at every strength
    c[3][0] = c[3][1] = c[3][2] = FxRrClamp(RR_SAT * k);
    c[4][0] = FxRrClamp(RR_GLOW * k);
}
// The beat on top of FxRrConsts / PvFsConstsApply's constants (p = RrPulse, 0..1)
static void FxRrBeat(float c[][4], float p)
{
    int i;
    p = p < 0.0f ? 0.0f : p > 1.0f ? 1.0f : p;
    c[4][0] = FxRrClamp(c[4][0] * (1.0f + RR_BEAT_GLOW * p));
    for (i = 0; i < 3; ++i) c[3][i] = FxRrClamp(c[3][i] * (1.0f + RR_BEAT_SAT * p));
}
// The heart: RR_BPM at RR_HP_CALM of the HP and above, RR_BPM_FAST at RR_HP_LOW and below (linear between); an HP pair
// that is not a sane fraction (a menu, the title, no player) beats calm.
#define RR_BPM 60.0f
#define RR_BPM_FAST 110.0f
#define RR_HP_CALM 0.60f
#define RR_HP_LOW 0.15f
static float RrBpm(float hp, float mx)
{
    float f;
    if (!(mx > 0.0f) || !(hp > 0.0f) || hp > mx * 1.01f) return RR_BPM;
    f = (hp / mx - RR_HP_LOW) / (RR_HP_CALM - RR_HP_LOW);
    f = f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f;
    return RR_BPM_FAST + (RR_BPM - RR_BPM_FAST) * f;
}
static float RrStep(float phase, float dt, float bpm)  // the beat's phase 0..1 (dt capped: a hitch skips no beat's shape)
{
    dt = dt < 0.0f ? 0.0f : dt > 0.25f ? 0.25f : dt;
    phase += dt * bpm / 60.0f;
    phase -= (float)(int)phase;
    return phase < 0.0f ? 0.0f : phase;
}
static float RrBump(float x, float c, float w)
{
    const float t = (x - c) / w;
    return t <= -1.0f || t >= 1.0f ? 0.0f : (1.0f - t * t) * (1.0f - t * t);
}
static float RrPulse(float phase)  // lub (1.0 at 0.08) - dub (0.6 at 0.30), quiet the rest of the beat
{
    const float a = RrBump(phase, 0.08f, 0.08f), b = 0.6f * RrBump(phase, 0.30f, 0.09f);
    return a > b ? a : b;
}

// ---------------------------------------------------------------- Infrared Vision (v3.81 E2; was v3.80's Infrared Film)
// A near-infrared scope: a grey-white picture of reflectance, not colour. Y = IR weights (red and green reflect, blue
// barely: foliage, cloth and skin bright, water and blue glass dark); the IR lamp lifts the mids (Y' = Y + lift (Y - Y^2),
// the lift a touch cooler in blue: a white phosphor); wet and specular highlights shine back: + boost x sat((Y - 0.6) x 3).
// The lamp's falloff into black is F1's fog plan (FOGX_IR); the cone, the faint scanline and the fixed-pattern noise are
// FxPass's overlays (screenfx.inc IRV_*); the light sources blind through the vision glow (post_sim.h Vg*). Eyes shining
// back: not built (no actor head position is read for this; NOTES_E2).
// Ultra: lift and boost x 1.35 (clamped to 1). c0 the IR weights, c1 lift x tint, c2 the weights x 0.75, c3 -0.45 (= -0.6
// x 0.75: add_x2 gives 1.5 (Y - 0.6)), c4 boost x tint. Proven forms, 8 arithmetic, one constant each.
#define IRV_WR 0.50f     // the IR weights (sum 1: a white stays white)
#define IRV_WG 0.45f
#define IRV_WB 0.05f
#define IRV_LIFT 0.90f   // the lamp's mid-tone lift (High)
#define IRV_BOOST 0.50f  // the highlights' shine (High)
#define IRV_HI 0.60f     // highlights above this shine ...
static const float kIrTint[3] = { 0.92f, 1.00f, 1.04f };  // ... both tinted a cool white
static const PsTok kPsIrFilm[] = { PS_VER, PS_TEX(0),
    I_DP3, D_R(1), S_T(0), S_C(0),                 // r1 = Y (IR reflectance)
    I_MUL, D_R(0), S_R(1), S_R(1),                 // Y^2
    I_SUB, D_R(0), S_R(1), S_R(0),                 // Y - Y^2
    I_MAD, D_R(1), S_R(0), S_C(1), S_R(1),         // Y' = Y + lift (Y - Y^2) (the IR lamp)
    I_DP3, D_R(0), S_T(0), S_C(2),                 // 0.75 Y
    I_ADD, D_R(0) | D_X2, S_R(0), S_C(3),          // 1.5 (Y - 0.6)
    I_ADD, D_R(0) | D_SAT, S_R(0), S_R(0),         // h = sat(3 (Y - 0.6))
    I_MAD, D_R(0), S_R(0), S_C(4), S_R(1),         // Y' + boost h (wet / specular shine)
    PS_END };
static float FxIrClamp(float x) { return x < -1.0f ? -1.0f : x > 1.0f ? 1.0f : x; }
static void FxIrConsts(float k, float c[][4])
{
    static const float w[3] = { IRV_WR, IRV_WG, IRV_WB };
    int r, i;
    for (r = 0; r < 8; ++r)
        for (i = 0; i < 4; ++i) c[r][i] = 0.0f;
    for (i = 0; i < 3; ++i) {
        c[0][i] = w[i];
        c[1][i] = FxIrClamp(IRV_LIFT * k * kIrTint[i]);
        c[2][i] = w[i] * 0.75f;
        c[3][i] = -IRV_HI * 0.75f;
        c[4][i] = FxIrClamp(IRV_BOOST * k * kIrTint[i]);
    }
}

// ---------------------------------------------------------------- v3.80 E3: Otherworld Rust; v3.81 E4: redesigned
// v3.81 E4 (the user: "the only filter that looks bad": orange blobs, a grid of red dots, streaks stuck on the screen):
// the picture itself corrodes. No stain pane, no discs, no screen-wide streaks. Spirit Vision's three edge passes
// (GvEdgeWorld, line colour white: the line mask M, as Memo Sketch), then one compose pass (screenfx.inc RuPass):
// t0 = M, t1 = M sampled RU_RUN_PX above (an edge above this pixel: the rust runs off below ledges and frames), t2 = the
// plain frame (preview.inc's copy), t3 = fine pits (FxRuTexel, grey, 256 x 256 WRAP, RU_TILES tiles down the height).
// E = k1 M + kr M_up + base (rust grows from edges and crevices, a little everywhere); m = sat(E (1 - L) - k2 p) (dark
// places take it, lamps stay clean; the pits break it into fine grain, never blobs); out = lrp(m, 2 L tint, t2): where
// it rusts the picture keeps its own light and texture (L) but turns rust-brown (tint 0.62 / 0.36 / 0.20: desaturated and
// tinted, never a flat colour pasted over). High k 1; Ultra: k1, kr, base x 1.35 (more edges, further into flat darks);
// Low / Medium: the plain picture laid back (PvFsMix). c1 k1 / 2, c2 kr / 2, c3 base / 2 (add_x2), c4 -luma, c5 -k2,
// c6 -tint (mul_x2 of -L: 2 L tint). Proven forms, 8 arithmetic, one constant each.
#define RU_TILES 9.0f    // pit tiles down the screen's height (80 px a tile at 720p)
#define RU_RUN_PX 3.0f   // t1: the mask this far above (720p pixels): the run-off below an edge
#define RU_EDGE  0.90f   // k1 at High
#define RU_RUN   0.55f   // kr at High
#define RU_BASE  0.50f   // base at High: flat dark surfaces rust a little, broken by the pits
#define RU_PITS  0.45f   // k2
static const float kRuTint[3] = { 0.62f, 0.36f, 0.20f };
static const PsTok kPsRust[] = { PS_VER, PS_TEX(0), PS_TEX(1), PS_TEX(2), PS_TEX(3),
    I_MUL, D_R(0), S_T(0), S_C(1),                 // k1 M / 2
    I_MAD, D_R(0), S_T(1), S_C(2), S_R(0),         // + kr M_up / 2 (the run-off)
    I_ADD, D_R(0) | D_X2, S_R(0), S_C(3),          // E = k1 M + kr M_up + base
    I_DP3, D_R(1), S_T(2), S_C(4),                 // r1 = -L (the plain picture's)
    I_MAD, D_R(0), S_R(0), S_R(1), S_R(0),         // E (1 - L)
    I_MAD, D_R(0) | D_SAT, S_T(3), S_C(5), S_R(0), // m = sat(E (1 - L) - k2 p)
    I_MUL, D_R(1) | D_X2, S_R(1), S_C(6),          // 2 L tint
    I_LRP, D_R(0), S_R(0), S_R(1), S_T(2),         // rust where m, the picture elsewhere
    PS_END };
static float FxLkClamp(float x) { return x < -1.0f ? -1.0f : x > 1.0f ? 1.0f : x; }
static void FxRuConsts(float k, float c[][4])
{
    int r, i;
    for (r = 0; r < 8; ++r)
        for (i = 0; i < 4; ++i) c[r][i] = 0.0f;
    for (i = 0; i < 3; ++i) {
        static const float luma[3] = { 0.299f, 0.587f, 0.114f };
        c[1][i] = FxLkClamp(0.5f * RU_EDGE * k);
        c[2][i] = FxLkClamp(0.5f * RU_RUN * k);
        c[3][i] = FxLkClamp(0.5f * RU_BASE * k);
        c[4][i] = -luma[i];
        c[5][i] = -RU_PITS;
        c[6][i] = -kRuTint[i];
    }
}

// The textures' noise: seeded, tileable (every noise is periodic in 256), made once on the CPU (no art file). Pure integer
// hash + float maths (tools\filter_mockup.py repeats it).
static unsigned int FlHash(unsigned int a)
{
    a ^= a >> 16;
    a *= 0x7FEB352Du;
    a ^= a >> 15;
    a *= 0x846CA68Bu;
    a ^= a >> 16;
    return a;
}
static float FlRnd(unsigned int a) { return (float)(FlHash(a) & 0xFFFFFFu) / 16777216.0f; }
static float FlSmooth(float e0, float e1, float x)
{
    float t = (x - e0) / (e1 - e0);
    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    return t * t * (3.0f - 2.0f * t);
}
// value noise on a px x py cell grid over the 256 x 256 tile (wraps at the tile's edge); u, v in 0..1
static float FlPNoise(float u, float v, int px, int py, unsigned int seed)
{
    const float x = u * (float)px, y = v * (float)py;
    const int ix = (int)x, iy = (int)y;
    const float fx = x - (float)ix, fy = y - (float)iy;
    const float sx = fx * fx * (3.0f - 2.0f * fx), sy = fy * fy * (3.0f - 2.0f * fy);
    const unsigned int x0 = (unsigned int)(ix % px) * 73856093u, x1 = (unsigned int)((ix + 1) % px) * 73856093u;
    const unsigned int y0 = (unsigned int)(iy % py) * 19349663u, y1 = (unsigned int)((iy + 1) % py) * 19349663u;
    const float a = FlRnd(seed ^ x0 ^ y0), b = FlRnd(seed ^ x1 ^ y0), c = FlRnd(seed ^ x0 ^ y1), d = FlRnd(seed ^ x1 ^ y1);
    const float top = a + (b - a) * sx, bot = c + (d - c) * sx;
    return top + (bot - top) * sy;
}
static unsigned int FlByte(float f) { return (unsigned int)((f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f) * 255.0f + 0.5f); }
// v3.81 E4: Rust's pits (the v3.80 stain, its discs and streaks are gone): fine value noise, 8 / 24 / 48 cells a tile (at
// RU_TILES 9: about 10 / 3.3 / 1.7 px at 720p), contrast doubled around 0.5; grey, opaque. Low p = more rust.
static float FxRuPit(int x, int y)
{
    const float u = ((float)x + 0.5f) / 256.0f, v = ((float)y + 0.5f) / 256.0f;
    const float n = 0.30f * FlPNoise(u, v, 8, 8, 0x52B1u) + 0.45f * FlPNoise(u, v, 24, 24, 0x52B2u) +
                    0.25f * FlPNoise(u, v, 48, 48, 0x52B3u);
    const float p = 0.5f + 2.0f * (n - 0.5f);
    return p < 0.0f ? 0.0f : p > 1.0f ? 1.0f : p;
}
static unsigned long FxRuTexel(int x, int y)  // A8R8G8B8 grey: p
{
    const unsigned long b = FlByte(FxRuPit(x, y));
    return 0xFF000000ul | b << 16 | b << 8 | b;
}

// ---------------------------------------------------------------- v3.80 E3: Memo Sketch (PROPOSAL_FILTERS P4)
// Ink on old paper. Spirit Vision's three edge passes (FXT_GVLIFT / GVEDGE / GVGRADE, its own constants; the grade's line
// colour white, so the result is the line mask M) on the frame, then one compose pass: t0 = a copy of M, t1 = the plain
// frame (preview.inc's plain copy, taken before the first pass), t2 = the paper (FxMsTexel, 256 x 256, WRAP, MS_TILES
// tiles down the height). s = 1 - D + D L (D the wash's depth: darks become a grey-brown wash, highlights the bare paper);
// out = paper x s x (1 - M ink). The paper is a mid beige (at most MS_PAPER_MAX), so nothing is brighter than about 65 %.
// High: fully sketched; Low / Medium: the plain picture laid back (colour shows through, preview.inc PvFsMix); Ultra: the
// ink and the wash's depth x 1.35. c0 D luma, c1 1 - D, c2 ink (how much a line darkens, per channel: brown ink).
// v3.81 E4 (the user: "weaker on Ultra, but better on High"): Ultra = High's look made stronger, the paper never darker.
// v3.80's Ultra deepened the wash (D 0.675: a muddy photograph) and clamped the ink to near black. Now Ultra: a LIGHTER wash
// (D MS_WASH_U 0.40: more bare paper), heavier lines (a Memo-only copy of Spirit Vision's edge constants: threshold x 0.75,
// edge px x 1.25: screenfx.inc MsPass), the brown ink x 1.15 (g / b stay below 1: the brown kept) and a paper grain
// (t3 = the grain texture FXX_NOISE, mean 0.5: s + G (n - 0.5), so the paper's mean is unchanged). High: G 0, exactly
// v3.80's High. c3 G (c1 carries -G / 2).
#define MS_TILES 2.0f
#define MS_WASH  0.50f   // D at High
#define MS_INK_R 0.72f   // a full line keeps 28 / 20 / 16 % of the paper: a dark brown ink
#define MS_INK_G 0.80f
#define MS_INK_B 0.84f
#define MS_PAPER_MAX 0.66f
#define MS_WASH_U  0.40f   // v3.81 E4: Ultra's wash
#define MS_INK_U   1.15f   // Ultra's ink x
#define MS_GRAIN_U 0.16f   // Ultra's paper grain (G)
#define MS_GRAIN_PX 1.5f   // a grain texel this many 720p pixels
// v3.83 FL (E2, the user: "increasing the black line edge draw distances much further"): Ultra (Memo Sketch is locked to it)
// lifts the darks twice before the gradient (Spirit Vision's lift pass again with MS_LIFT2_U 0.5, y = 2x - x^2: the slope at
// black 1.7 -> 3.4, so a dim wall's steps are twice as tall) and the threshold falls from x 0.75 to x 0.40 (0.15 -> 0.08).
// FxMsLineStep below is the model (test\fxorder_test.c TestSketchFar); the dither steps of a dark frame (3 / 255) still draw
// nothing. The cost: mid-grey steps of 0.1 above 0.5 draw less (the lift flattens the top; larger steps still draw), one more
// full-screen copy and pass.
#define MS_THRESH_U 0.40f  // Ultra's edge threshold x (Spirit Vision's GV_THRESH; v3.81 .. v3.82: 0.75)
#define MS_EDGE_U   1.25f  // Ultra's edge sample offset x (GV_EDGE_PX)
#define MS_LIFT2_U  0.50f  // v3.83 FL: Ultra's second lift (0 = none, as v3.82; at most 0.5: monotone)
static const PsTok kPsSketch[] = { PS_VER, PS_TEX(0), PS_TEX(1), PS_TEX(2), PS_TEX(3),
    I_DP3, D_R(1), S_T(1), S_C(0),                 // r1 = D L
    I_ADD, D_R(1), S_R(1), S_C(1),                 // 1 - D - G / 2 + D L
    I_MAD, D_R(1), S_T(3), S_C(3), S_R(1),         // s = 1 - D + D L + G (n - 0.5) (v3.81 E4: Ultra's grain)
    I_MUL, D_R(1), S_R(1), S_T(2),                 // paper x s
    I_MUL, D_R(0), S_T(0), S_C(2),                 // M x ink
    I_MUL, D_R(0), S_R(0), S_R(1),                 // paper s M ink
    I_SUB, D_R(0) | D_SAT, S_R(1), S_R(0),         // paper s (1 - M ink)
    PS_END };
static int FxMsUltra(float k) { return k > 1.01f; }  // PvFsConstsApply builds Ultra with k 1.35; High is k 1
static void FxMsConsts(float k, float c[][4])
{
    const int u = FxMsUltra(k);
    const float D = u ? MS_WASH_U : FxLkClamp(MS_WASH * k), ink = u ? MS_INK_U : k, G = u ? MS_GRAIN_U : 0.0f;
    int r, i;
    for (r = 0; r < 8; ++r)
        for (i = 0; i < 4; ++i) c[r][i] = 0.0f;
    c[0][0] = D * 0.299f, c[0][1] = D * 0.587f, c[0][2] = D * 0.114f;
    c[1][0] = c[1][1] = c[1][2] = 1.0f - D - 0.5f * G;
    c[2][0] = FxLkClamp(MS_INK_R * ink), c[2][1] = FxLkClamp(MS_INK_G * ink), c[2][2] = FxLkClamp(MS_INK_B * ink);
    c[3][0] = c[3][1] = c[3][2] = G;
}
// The paper: aged beige, faint fibres (thin, mostly level strokes), a fine grain. Tileable.
// v3.83 FL (E2, the user: "a slightly darker circular pattern that repeats across the screen. Remove that"): the foxing
// blotches are gone. They were FlSmooth(0.55, 0.85, 0.6 N(4x4) + 0.4 N(8x8)) (g -5 %, g / b yellowed 5 / 10 %): thresholded
// value noise peaks on its 4 x 4 lattice, so with MS_TILES 2 the blobs sat on a regular grid of 1/8 screen height that
// repeated every half height (the screenshot's 143 / 565 px autocorrelation peaks at 1125 px). The tint and grain stay.
static void FxMsPaper(int x, int y, float p[3])
{
    const float u = ((float)x + 0.5f) / 256.0f, v = ((float)y + 0.5f) / 256.0f;
    const float fib = FlSmooth(0.70f, 0.95f, FlPNoise(u, v, 16, 96, 0x3A03u)) * FlSmooth(0.4f, 0.8f, FlPNoise(u, v, 8, 8, 0x3A04u));
    const float grain = FlRnd((unsigned int)(y * 4099 + x * 7 + 0x3A05));
    const float g = 1.0f - 0.06f * fib + 0.03f * (grain - 0.5f);
    p[0] = MS_PAPER_MAX * 0.985f * g;
    p[1] = MS_PAPER_MAX * 0.90f * g;
    p[2] = MS_PAPER_MAX * 0.74f * g;
}
static unsigned long FxMsTexel(int x, int y)
{
    float p[3];
    FxMsPaper(x, y, p);
    return 0xFF000000ul | (unsigned long)FlByte(p[0]) << 16 | (unsigned long)FlByte(p[1]) << 8 | (unsigned long)FlByte(p[2]);
}

// ---------------------------------------------------------------- float models (the shaders' maths, for tests)
static float FxSat1(float x) { return x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x; }
// v3.81 E4: Red Remains from its constants (c: FxRrConsts, then FxRrBeat), gh = t1 (the frame RR_GHOST_PX across)
static void FxRrPixelC(const float in[3], const float gh[3], const float c[][4], float out[3])
{
    float L, w, r1[3];
    int i;
    w = FxSat1(4.0f * (in[0] * c[1][0] + in[1] * c[1][1] + in[2] * c[1][2]));
    w = FxSat1(w + w);
    w *= 2.0f * c[3][0];
    L = in[0] * c[0][0] + in[1] * c[0][1] + in[2] * c[0][2];
    for (i = 0; i < 3; ++i) r1[i] = L + w * (in[i] - L);
    for (i = 0; i < 3; ++i) out[i] = FxSat1(w * gh[i] * c[4][i] + r1[i]);
}
static void FxRrPixel(const float in[3], float k, float out[3])  // no ghost offset (t1 = t0), no beat
{
    float c[8][4];
    FxRrConsts(k, c);
    FxRrPixelC(in, in, c, out);
}
static void FxIrPixel(const float in[3], float k, float out[3])
{
    float c[8][4], Y, h;
    int i;
    FxIrConsts(k, c);  // v3.81 E2: Infrared Vision (kPsIrFilm's maths; the framebuffer clamps the result)
    Y = in[0] * c[0][0] + in[1] * c[0][1] + in[2] * c[0][2];
    h = FxSat1(2.0f * (in[0] * c[2][0] + in[1] * c[2][1] + in[2] * c[2][2] + c[3][0]) * 2.0f);
    for (i = 0; i < 3; ++i) out[i] = FxSat1(Y + c[1][i] * (Y - Y * Y) + c[4][i] * h);
}

// v3.81 E4: Rust: M / Mu = the line mask here / RU_RUN_PX above (0..1), pic = the plain picture, p = the pit texel
static void FxRuPixel(float M, float Mu, const float pic[3], float p, float k, float out[3])
{
    float c[8][4], E, nL, m;
    int i;
    FxRuConsts(k, c);
    E = 2.0f * (M * c[1][0] + Mu * c[2][0] + c[3][0]);
    nL = pic[0] * c[4][0] + pic[1] * c[4][1] + pic[2] * c[4][2];
    m = FxSat1(E * nL + E + p * c[5][0]);
    for (i = 0; i < 3; ++i) out[i] = FxSat1(m * 2.0f * nL * c[6][i] + (1.0f - m) * pic[i]);
}
// v3.80 E3: Memo Sketch's compose: M = the line mask (0..1), sc = the plain picture, pp = the paper texel
// v3.81 E4: n = the grain texel (0.5 = none)
static void FxMsPixelN(float M, const float sc[3], const float pp[3], float n, float k, float out[3])
{
    float c[8][4], s;
    int i;
    FxMsConsts(k, c);
    s = sc[0] * c[0][0] + sc[1] * c[0][1] + sc[2] * c[0][2] + c[1][0] + n * c[3][0];
    for (i = 0; i < 3; ++i) out[i] = FxSat1(pp[i] * s - M * c[2][i] * pp[i] * s);
}
// v3.83 FL (E2): the edge passes' model (screenfx.inc kPsGvLift / kPsGvEdge / kPsGvGrade) for a grey step a -> b across a
// line: lift (y = x + 2 L (x - x^2), once or twice), the gradient sat(8 x 3 d^2) (three channels, the step inside the
// sample offset), the grade sat(8 (E - thresh)) (a straight line: the blur triangle sees the same E). 0 = no line, 1 = a full line.
static float FxGvLiftF(float x, float L) { return FxSat1(x + 2.0f * L * (x - x * x)); }
static float FxMsLineStep(float a, float b, float lift1, float lift2, float thresh)
{
    float d, E;
    a = FxGvLiftF(a, lift1), b = FxGvLiftF(b, lift1);
    if (lift2 > 0.0f) a = FxGvLiftF(a, lift2), b = FxGvLiftF(b, lift2);
    d = b - a;
    E = FxSat1(24.0f * d * d);
    return FxSat1(8.0f * (E - thresh));
}
static void FxMsPixel(float M, const float sc[3], const float pp[3], float k, float out[3])
{
    FxMsPixelN(M, sc, pp, 0.5f, k, out);
}

#endif
