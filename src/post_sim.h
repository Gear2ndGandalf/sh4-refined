// v3.43 PP343: the post effects' pure code (Bloom, Colour Grading, Otherworld Lens on the Screen Effects page): the ini /
// row values, the looks (bloom thresholds and weights, the grading presets as the ps.1.1 shader computes them), the bloom
// chain's plan (down in 2x steps, Kawase passes at the smallest level, up in 2x steps, the composite from the half size:
// no draw stretches more than 2x, as shadows_sim.h's chain), the lens' strength from the game's haunting signals and its
// fade, the lens' warped texture coordinates, which filters each effect runs under. No device code: post.inc draws,
// test\post_sim_test.c checks, tools\post_mockup.py mirrors the numbers for the mock-ups.
#ifndef POST_SIM_H
#define POST_SIM_H
#include <math.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>  // v3.47 PX347: abs (the pixel checks)

// ---------------------------------------------------------------- values (rows and [ScreenEffects] keys)
// v3.52 FX352 (USER_FEEDBACK_v351 D7): Off / Low / Medium / High / Ultra (was Off / Low / High / Very High = 0..3)
enum { PPB_OFF, PPB_LOW, PPB_MED, PPB_HIGH, PPB_ULTRA, PPB_N };   // Bloom (v3.44 CS344: + Very High; v3.52 FX352: 5 levels)
enum { PPG_OFF, PPG_PS2, PPG_OTHER, PPG_APT, PPG_BLEACH, PPG_N };  // Colour Grading
enum { PPL_OFF, PPL_ON, PPL_N };                                  // Otherworld Lens
enum { PPE_BLOOM, PPE_GRADE, PPE_LENS, PPE_N };                   // the three rows (Screen Effects rows FX_N + k)
#define PP_VMAX 5
static const int kPpCount[PPE_N] = { PPB_N, PPG_N, PPL_N };
static const char *const kPpIniKey[PPE_N] = { "Bloom", "Grading", "Lens" };
static const char *const kPpName[PPE_N][PP_VMAX] = {
    { "Off", "Low", "Medium", "High", "Ultra" },  // v3.52 FX352 (v3.44 .. v3.51: Off, Low, High, Very High)
    { "Off", "PS2", "Otherworld", "Apartment", "Bleach" },
    { "Off", "On" },
};

// v3.44 CS344: a and b equal ignoring case and blanks ("Very High", "VeryHigh", "very high")
static int PpSameName(const char *a, const char *b)
{
    for (;;) {
        while (*a == ' ') ++a;
        while (*b == ' ' || *b == '\t') ++b;
        if (!*a || !*b) return !*a && !*b;
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        ++a, ++b;
    }
}
// A value name (any case, surrounding blanks ignored) or its digit: the index, -1 when it is not one
static int PpParse(int row, const char *s)
{
    char b[32];
    int n = 0, v;
    if (row < 0 || row >= PPE_N || !s) return -1;
    while (*s == ' ' || *s == '\t') ++s;
    while (s[n] && n < (int)sizeof b - 1) b[n] = s[n], ++n;
    while (n > 0 && (b[n - 1] == ' ' || b[n - 1] == '\t')) --n;
    b[n] = 0;
    if (!n) return -1;
    if (n == 1 && b[0] >= '0' && b[0] <= '9') return b[0] - '0' < kPpCount[row] ? b[0] - '0' : -1;
    for (v = 0; v < kPpCount[row]; ++v)
        if (PpSameName(kPpName[row][v], b)) return v;  // v3.44 CS344: blanks inside ignored too
    return -1;
}
// v3.43 REV343 PP343-001: a pass's put-back runs once: from its tail or from the fault handler, whichever comes first
static int PpOnceTake(int *armed)
{
    if (!armed || !*armed) return 0;
    *armed = 0;
    return 1;
}
// what a pause copy was made with (the frozen copy is drawn again when this changes during the pause)
// v3.52 FX352: bloom 3 bits (5 levels; was 2)
// v3.86 PV: + Darkness; v3.91 DROW: 3 bits (5 steps). post.inc passes Off: the darkness is in the rooms and a pause picture is not redrawn for it
static int PpKey(int bloom, int grade, int lens, int dark) { return (bloom & 7) | (grade & 7) << 3 | (lens & 1) << 6 | (dark & 31) << 7; }

// ---------------------------------------------------------------- which filters each effect runs under (Filter ids)
// None, CRT, Vivid, Sepia, Old Film, Night Vision, Night Vision Mono, Thermal, Spirit Vision, Vignette, Red Remains,
// Infrared Film, Otherworld Rust, Memo Sketch (FXF_*, by number; v3.80 E2: + the last four).
// Grading only under the filters that keep the colours; bloom not under the night visions (their own highlight flare),
// Thermal (a lamp is not hot) or Spirit Vision (a black world of edges); the lens everywhere (v3.80 E5, D14: also under
// Spirit Vision, the bulge only: LnLookFor; v3.43 .. v3.79 left it out there).
// v3.80 E2 (LAYOUT_380 effects page notes): Red Remains, Infrared Film and Memo Sketch replace the colours, so no grading
// under them; Rust keeps the game's colours (grading runs). Bloom and the lens run under all four (none is special).
#define PP_FILTERS 14
static const unsigned char kPpGradeWith[PP_FILTERS] = { 1, 1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0 };
static const unsigned char kPpBloomWith[PP_FILTERS] = { 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 0, 1, 1 };  // v3.81 E1: [11] Infrared Vision 1 -> 0 (a special vision: its own glow, unit E2)
static const unsigned char kPpLensWith[PP_FILTERS] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };  // v3.80 E5 D14: [8] 0 -> 1
static int PpWith(const unsigned char *t, int filter) { return filter >= 0 && filter < PP_FILTERS ? t[filter] : 0; }
// v3.91 GLOW: the strength the Bloom row is drawn with, -1 = no pass. k: the look's own strength (guarded); pitch: how far into Pitch
// Black the scene is (0 .. 1); where: 0 the page preview (keeps its look), 1 the scene and cut-scenes, 3 the kept pause picture
#define PP_HAS_BLOOM_K 1
static float PpBloomK(int level, float k, float pitch, int filter, int where)
{
    if (level <= PPB_OFF || level >= PPB_N || !PpWith(kPpBloomWith, filter)) return -1.0f;
    if (where == 0 || !(pitch > 0.0f)) return k;
    return pitch >= 1.0f ? -1.0f : k * (1.0f - pitch);
}

// ---------------------------------------------------------------- bloom
// Bright pass (per channel, so a lamp keeps its colour): B = sat((m - th) x gain), m = the mean of 16 frame texels (four
// bilinear taps); down to 1/2, 1/4, 1/8, 1/16 of the frame; two Kawase passes there; up: each level = (1 - up) x its own
// + up x the tent of the level below (SRCALPHA blend: never above 1); the composite: frame' = frame + k B - frame k B
// (screen: ONE / INVSRCCOLOR, highlights never clip harder than the frame did).
typedef struct { float th, gain, k, up; } PpBloomLook;
// v3.52 FX352 (USER_FEEDBACK_v351 D7: "hardly any bloom on low or high"; the user plays Very High): recalibrated so each
// step is clearly visible, measured with tools\post_mockup.py's chain on its test room and a darker copy of it (SH4's
// rooms are dark: the threshold decides how much of a frame can glow at all). The glow added (mean, 0..1), dark room /
// test room: v3.51 Low 0.006 / 0.013, High 0.013 / 0.023, Very High 0.028 / 0.039; v3.52 Low 0.020 / 0.030, Medium
// 0.030 / 0.041, High 0.045 / 0.059, Ultra 0.067 / 0.086 (each step about 1.5x the one below; High 1.6x v3.51's Very
// High, Ultra 2.4x). k may now exceed 1: the composite shader multiplies by c1 = k / 2 with _x2 (screenfx.inc kPsPpComp),
// so a constant stays inside ps.1.1's -1..1 up to k = 2; gain / 4 <= 1 as before (the bright pass's c2).
static const PpBloomLook kPpBloom[PPB_N] = {
    { 1.0f, 0.0f, 0.0f, 0.0f },
    { 0.42f, 3.6f, 1.10f, 0.88f },   // Low: lamps, windows and flames glow softly (about v3.51's High and a half)  // v3.79 E5: was 0.46, 3.2, 0.95, 0.86 (the user: Low and Medium almost nonexistent): about half of Ultra's glow
    { 0.37f, 3.8f, 1.20f, 0.90f },   // Medium: a clear glow (about v3.51's Very High; v3.51's High is migrated here)  // v3.79 E5: was 0.38, 3.6, 1.00, 0.89: about 0.6 of Ultra
    { 0.31f, 4.0f, 1.40f, 0.92f },   // High: strong and wide (v3.51's Very High is migrated here: 1.6x its glow)  // v3.79 E5: was 0.32, 4.0, 1.20, 0.92: about 0.8 of Ultra
    { 0.26f, 4.0f, 1.60f, 0.94f },   // Ultra: a dreamy haze around every light (the dark quarter of the picture never glows)
};
// v3.52 FX352: the one-time migration of a v3.43 .. v3.51 Bloom value. Without the hidden [ScreenEffects] BloomV marker
// (absent or lower than PP_BLOOM_VER) the value is read with its old meaning: Off / Low the same, High -> Medium, Very
// High -> High. With the marker: the new names (a hand-written "Very High" still reads as High). "Medium" and "Ultra"
// never existed before: the same either way. The digits mean the same either way too (old 2 = High -> Medium = new 2,
// old 3 = Very High -> High = new 3; 4 = Ultra). Only the word "High" differs between the two meanings.
#define PP_BLOOM_VER 352
#define PP_BLOOM_VER_S "352"
static int PpBloomParse(const char *s, int legacy)
{
    char b[32];
    int n = 0;
    if (!s) return -1;
    while (*s == ' ' || *s == '\t') ++s;
    while (s[n] && n < (int)sizeof b - 1) b[n] = s[n], ++n;
    while (n > 0 && (b[n - 1] == ' ' || b[n - 1] == '\t' || b[n - 1] == '\r' || b[n - 1] == '\n')) --n;
    b[n] = 0;
    if (!n) return -1;
    if (n == 1 && b[0] >= '0' && b[0] <= '4') return b[0] - '0';  // PPB_OFF .. PPB_ULTRA, either meaning
    if (PpSameName("Off", b)) return PPB_OFF;
    if (PpSameName("Low", b)) return PPB_LOW;
    if (PpSameName("Medium", b)) return PPB_MED;
    if (PpSameName("High", b)) return legacy ? PPB_MED : PPB_HIGH;
    if (PpSameName("Very High", b)) return PPB_HIGH;
    if (PpSameName("Ultra", b)) return PPB_ULTRA;
    return -1;
}
// s = the ini text, marker = [ScreenEffects] BloomV (0 = absent). The level (-1 = not a value); *rewrite = 1 when the
// line must be written as kPpName[PPE_BLOOM][level] (its text is not already that name); *mark = 1: the marker must be
// written (a legacy value, the line read with its old meaning).
static int PpBloomMigrate(const char *s, int marker, int *rewrite, int *mark)
{
    const int legacy = marker < PP_BLOOM_VER, v = PpBloomParse(s, legacy);
    *rewrite = legacy && v >= 0 && !PpSameName(kPpName[PPE_BLOOM][v], s);
    *mark = legacy && v >= 0;
    return v;
}
// How a chosen level is written (DoF's DofStrWriteOrder, v3.45 QS345-03): the marker on disk: the value only; else an
// unambiguous value first, then the marker (a failure of either leaves a same-meaning ini); "High" (legacy = Medium)
// the marker first, then the value, the marker taken back if the value fails (the old line keeps its old meaning).
enum { PPBW_VALUE, PPBW_VALUE_MARK, PPBW_MARK_VALUE };
static int PpBloomWriteOrder(int v, int markedOnDisk)
{
    return markedOnDisk ? PPBW_VALUE : v == PPB_HIGH ? PPBW_MARK_VALUE : PPBW_VALUE_MARK;
}
#define PP_LEVELS   4      // 1/2 .. 1/16 of the frame
#define PP_RT_MIN   8      // no level smaller than this (a tiny window)
#define PP_KAWASE_A 1.5f   // the two blur passes' tap offsets (texels of the smallest level)
#define PP_KAWASE_B 2.5f
#define PP_UP_TAP   0.75f  // the up passes' tent taps (texels of the level read)
#define PP_COMP_TAP 0.5f   // the composite's taps (half-size texels)
enum { PPS_BRIGHT, PPS_DOWN, PPS_BLUR, PPS_UP, PPS_COMP };
enum { PPR_FRAME = 0, PPR_L1, PPR_L2, PPR_L3, PPR_L4, PPR_X, PPR_BACK, PPR_N };  // buffers (L1 = half size; X = the blur's second)
typedef struct { int kind, src, dst, dw, dh; float du, dv; } PpStep;  // dw x dh = the draw's size; du / dv = the tap offset (uv)
typedef struct { int w[PPR_N], h[PPR_N], levels, nsteps; PpStep step[16]; } PpPlan;
static int PpHalf(int n) { return n / 2 > PP_RT_MIN ? (n + 1) / 2 : PP_RT_MIN; }
// The draws for a w x h frame: 1 if made
static int PpMakePlan(int w, int h, PpPlan *p)
{
    int k, n = 0, last;
    memset(p, 0, sizeof *p);
    if (w < 64 || h < 64 || w > 16384 || h > 16384) return 0;
    p->w[PPR_FRAME] = p->w[PPR_BACK] = w;
    p->h[PPR_FRAME] = p->h[PPR_BACK] = h;
    for (k = PPR_L1; k <= PPR_L4; ++k) p->w[k] = PpHalf(p->w[k - 1]), p->h[k] = PpHalf(p->h[k - 1]);
    p->levels = PP_LEVELS;
    last = PPR_L1 + p->levels - 1;
    p->w[PPR_X] = p->w[last], p->h[PPR_X] = p->h[last];
    for (k = PPR_L1; k <= last; ++k) {  // down: taps 1 source texel off the destination pixel's centre (a 4 x 4 mean)
        PpStep *s = &p->step[n++];
        s->kind = k == PPR_L1 ? PPS_BRIGHT : PPS_DOWN;
        s->src = k == PPR_L1 ? PPR_FRAME : k - 1;
        s->dst = k;
        s->dw = p->w[k], s->dh = p->h[k];
        s->du = 1.0f / (float)p->w[s->src], s->dv = 1.0f / (float)p->h[s->src];
    }
    {   // Kawase at the smallest level: there and back
        PpStep *a = &p->step[n++], *b = &p->step[n++];
        a->kind = b->kind = PPS_BLUR;
        a->src = last, a->dst = PPR_X, b->src = PPR_X, b->dst = last;
        a->dw = b->dw = p->w[last], a->dh = b->dh = p->h[last];
        a->du = PP_KAWASE_A / (float)p->w[last], a->dv = PP_KAWASE_A / (float)p->h[last];
        b->du = PP_KAWASE_B / (float)p->w[last], b->dv = PP_KAWASE_B / (float)p->h[last];
    }
    for (k = last - 1; k >= PPR_L1; --k) {  // up: into the level above, blended over its own content
        PpStep *s = &p->step[n++];
        s->kind = PPS_UP;
        s->src = k + 1, s->dst = k;
        s->dw = p->w[k], s->dh = p->h[k];
        s->du = PP_UP_TAP / (float)p->w[k + 1], s->dv = PP_UP_TAP / (float)p->h[k + 1];
    }
    {
        PpStep *s = &p->step[n++];
        s->kind = PPS_COMP;
        s->src = PPR_L1, s->dst = PPR_BACK;
        s->dw = w, s->dh = h;
        s->du = PP_COMP_TAP / (float)p->w[PPR_L1], s->dv = PP_COMP_TAP / (float)p->h[PPR_L1];
    }
    p->nsteps = n;
    return 1;
}
static unsigned PpPlanBytes(const PpPlan *p)  // our render targets (A8R8G8B8)
{
    unsigned b = 0;
    int k;
    for (k = PPR_L1; k <= PPR_X; ++k)
        if (k < PPR_L1 + p->levels || k == PPR_X) b += (unsigned)p->w[k] * (unsigned)p->h[k] * 4u;
    return b;
}
// the bright pass on one colour (the shader: lrp x3 = the mean, sub th, mul_x2 by gain / 4, add_sat x2)
static float PpBright(const PpBloomLook *L, float m)
{
    float v = (m - L->th) * (L->gain * 0.25f) * 2.0f;
    v = v + v;
    return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
}
static float PpScreen(float a, float b) { return a + b - a * b; }  // ONE / INVSRCCOLOR
// v3.44 CS344: a look's glow strength: k x the mean bright pass over frame values 0..1 (High 0.287; Very High 1.6x that)
static float PpBloomEnergy(const PpBloomLook *L)
{
    float s = 0.0f;
    int i;
    for (i = 0; i < 1000; ++i) s += PpBright(L, ((float)i + 0.5f) / 1000.0f);
    return L->k * s / 1000.0f;
}

// ---------------------------------------------------------------- v3.66 WP366 (BL365): the bloom sky guard
// The user (USER_PROPOSALS_v364 issue 3, Bloom High + Vivid): the Water Prison's sky is far too bright under Bloom. The
// sky IS the fog colour (decomp room_4f0d60.c: each room's fog file sets FogSetColor and RenderSetClearColor to the same
// colour; far geometry fades into it), gFog 0x12E7540: colour bytes +0..+2, on +0x10. Over a sky brighter than the
// threshold the whole frame passes the bright pass and the screen blend whitens it. The guard: the bright pass ignores
// what is no brighter than the sky. sky = max(r, g, b) / 255 of the fog when it is on, else 0. From PP_SKY_MIN on:
// th' = max(th, sky + PP_SKY_ABOVE) (at most 1: ps.1.1's constant range), k' = k x (1 - PP_SKY_KCUT x clamp((sky -
// PP_SKY_MIN) / PP_SKY_SPAN)). Below PP_SKY_MIN (every dark-fog room): the look unchanged. The sky value is eased over
// PP_SKY_EASE_S of real time (PpSkyEase), so room loads and cut-scene fog changes never pop.
#define PP_SKY_MIN 0.45f      // a sky darker than this changes nothing
#define PP_SKY_ABOVE 0.06f    // only what is this much brighter than the sky glows
#define PP_SKY_KCUT 0.5f      // the strength is cut by up to half ...
#define PP_SKY_SPAN 0.4f      // ... reached at sky = PP_SKY_MIN + PP_SKY_SPAN
#define PP_SKY_EASE_S 0.5f    // the eased sky reaches 95 % of a change in this time
#define PP_SKY_DT_MAX 0.1f    // one step's time at most (a load's gap eases instead of jumping)
static float PpSkyOf(unsigned char r, unsigned char g, unsigned char b, int on)
{
    unsigned char m = r > g ? r : g;
    if (b > m) m = b;
    return on ? (float)m / 255.0f : 0.0f;
}
static void PpSkyGuard(const PpBloomLook *L, float sky, PpBloomLook *out)
{
    *out = *L;
    if (!(sky >= PP_SKY_MIN) || L->k <= 0.0f) return;  // (NaN: unchanged)
    if (sky > 1.0f) sky = 1.0f;
    {
        float th = sky + PP_SKY_ABOVE, f = (sky - PP_SKY_MIN) / PP_SKY_SPAN;
        if (th < L->th) th = L->th;
        out->th = th > 1.0f ? 1.0f : th;
        f = f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f;
        out->k = L->k * (1.0f - PP_SKY_KCUT * f);
    }
}
// One step of the eased sky toward target over dt seconds (exponential: 95 % in PP_SKY_EASE_S, frame-rate independent;
// within 0.002 it lands). dt < 0 or NaN: no step.
static float PpSkyEase(float cur, float target, float dt)
{
    float a;
    if (!(dt > 0.0f)) return cur;
    if (!(cur >= 0.0f && cur <= 1.0f)) return target;  // (first use, or a bad value)
    if (dt > PP_SKY_DT_MAX) dt = PP_SKY_DT_MAX;
    a = 1.0f - (float)exp(-3.0 * (double)dt / (double)PP_SKY_EASE_S);
    cur += (target - cur) * a;
    if (fabsf(target - cur) < 0.002f) cur = target;
    return cur;
}

// ---------------------------------------------------------------- v3.86 BL: Bloom holds back on Refined's own pale fog
// The user, 2026-12-25, to "Should Bloom hold back on white and grey fog?": "Yes, hold back". White fog at Thick puts 0.81 on
// every far pixel, far above the bright pass's threshold (0.26 .. 0.42): the whole picture glowed and the screen blend made it
// white. The threshold is now seen THROUGH the fog, as the picture is: a wall that lay at the threshold th without the fog shows
// th + a (c - th) behind fog of brightness c at strength a, so that is the new threshold. The fog alone never passes it; a lamp,
// a lit figure and the lamps' glow in the fog pass by what they are brighter than the fog. Gain, strength k and width stay (the
// screen blend adds little over a bright picture: no cut needed, tools\dof_fog_preview386.py --blooms). a = 0: exactly the look
// given (no fog, a dark colour). a = the fog's top this frame (fog.inc FogFrameTop: the level's ceiling x its own ease),
// not the fog at a distance: it does not move with the camera or the room.
// v3.86 BW: the World colour too (the user, 2026-12-25: "Yes, World too"): by the same brightness rule, stage by stage: Forest 0.57,
// Hospital 0.53, Apartment 0.48, unmapped stages 0.47, Water Prison 0.46, Building 0.45; Subway (0.30) is dark and stays as it was.
#define PP_FOG_PALE 0.45f     // the fog colours this bright or brighter: Grey 0.50, White 0.85 (the next, Green, 0.38)
typedef struct { float c, a; int key; } PpFogHold;  // the fog held back from: brightness, strength, the rows it was made for
static float PpFogC(unsigned rgb)  // the luminance of 0xRRGGBB, 0 .. 1
{
    return (0.299f * (float)(rgb >> 16 & 255) + 0.587f * (float)(rgb >> 8 & 255) + 0.114f * (float)(rgb & 255)) / 255.0f;
}
// how much of a fog drawn in rgb with the top alpha `top` Bloom holds back from: top for the pale colours, 0 for the dark ones
static float PpFogAmount(unsigned rgb, float top)
{
    if (!(top > 0.0f) || !(PpFogC(rgb) >= PP_FOG_PALE)) return 0.0f;
    return top > 1.0f ? 1.0f : top;
}
// One scene frame: up with the fog at once (it fades in by itself, fog_sim.h FogEase), down eased (a fog cut off hard at a room
// change leaves no step in the lamps), at once either way when a row changed (key) or at the first use (key < 0). v3.86 BW: the
// brightness too: World changes its tint with the stage while the last hold is still easing out; it moves over with that ease
static void PpFogStep(PpFogHold *h, unsigned rgb, float a, int key, float dt)
{
    if (!(a >= 0.0f && a <= 1.0f)) a = 0.0f;
    {
        const int now = key != h->key || h->key < 0 || a >= h->a;
        if (a > 0.0f) h->c = now ? PpFogC(rgb) : PpSkyEase(h->c, PpFogC(rgb), dt);
        h->a = now ? a : PpSkyEase(h->a, a, dt);
    }
    h->key = key;
}
static void PpFogGuard(const PpBloomLook *L, float c, float a, PpBloomLook *out)
{
    if (out != L) *out = *L;
    if (!(a > 0.0f) || !(c > L->th) || L->k <= 0.0f) return;  // (NaN: unchanged)
    out->th = L->th + (a > 1.0f ? 1.0f : a) * ((c > 1.0f ? 1.0f : c) - L->th);
}
// The look every bloom pass draws with (play, the paused scene, the Options preview): the game's own sky, then Refined's fog
static void PpLookOver(const PpBloomLook *L, float sky, const PpFogHold *h, PpBloomLook *out)
{
    PpSkyGuard(L, sky, out);
    if (h) PpFogGuard(out, h->c, h->a, out);
}

// ---------------------------------------------------------------- colour grading (per-channel curves, no LUT)
// GOG's d3d8 wrapper drew nothing for a dependent texture read (texreg2gb, v3.16.0 live), so the grade is computed:
// L = luma; c' = lrp(f, L, c) (f = 1 - saturation); c' x gain + offset + (1 - L) shadow tint + L^2 highlight tint.
typedef struct { float sat, gain[3], off[3], sh[3], hi[3]; } PpGradeLook;
static const PpGradeLook kPpGrade[PPG_N] = {
    { 1.00f, { 1.00f, 1.00f, 1.00f }, { 0.000f, 0.000f, 0.000f }, { 0.000f, 0.000f, 0.000f }, { 0.000f, 0.000f, 0.000f } },
    // PS2: greener, slightly foggy (the blacks lifted green-grey, a little less contrast and colour)
    { 0.85f, { 0.92f, 0.97f, 0.90f }, { 0.030f, 0.042f, 0.030f }, { 0.000f, 0.012f, 0.002f }, { -0.015f, 0.008f, -0.025f } },
    // Otherworld: cold and drained (blue-grey shadows, the highlights a pale cyan)
    { 0.55f, { 0.92f, 0.98f, 1.05f }, { 0.000f, 0.004f, 0.014f }, { -0.008f, 0.000f, 0.022f }, { -0.030f, 0.000f, 0.025f } },
    // Apartment: warm (amber light, brown shadows)
    { 1.06f, { 1.08f, 1.00f, 0.86f }, { 0.010f, 0.004f, 0.000f }, { 0.014f, 0.004f, -0.008f }, { 0.050f, 0.018f, -0.035f } },
    // Bleach: the bleach-bypass film look (half the colour, harder contrast)
    { 0.55f, { 1.22f, 1.22f, 1.20f }, { -0.050f, -0.050f, -0.045f }, { 0.000f, 0.000f, 0.000f }, { 0.000f, 0.000f, 0.000f } },
};
#define PP_LUMA_R 0.299f
#define PP_LUMA_G 0.587f
#define PP_LUMA_B 0.114f
// The shader's constants c0..c5 (each of the 8 instructions reads at most one): c0 luma, c1 f = 1 - sat, c2 gain / 2,
// c3 offset + shadow tint, c4 -shadow tint (v3.44 CS344: (1 - L) sh = sh - L sh, no `1-x` modifier), c5 highlight tint.
// 0 = a constant outside ps.1.1's -1..1 (the preset is not drawn).
static int PpGradeConsts(const PpGradeLook *g, float c[6][4])
{
    int i, k, ok = 1;
    memset(c, 0, sizeof(float) * 24);
    c[0][0] = PP_LUMA_R, c[0][1] = PP_LUMA_G, c[0][2] = PP_LUMA_B;
    for (i = 0; i < 3; ++i) {
        c[1][i] = 1.0f - g->sat;
        c[2][i] = g->gain[i] * 0.5f;
        c[3][i] = g->off[i] + g->sh[i];  // v3.44 CS344
        c[4][i] = -g->sh[i];             // v3.44 CS344
        c[5][i] = g->hi[i];
    }
    c[1][3] = 1.0f - g->sat;  // (alpha: not written, COLORWRITEENABLE RGB)
    for (k = 0; k < 6; ++k)
        for (i = 0; i < 4; ++i)
            if (!(c[k][i] >= -1.0f && c[k][i] <= 1.0f)) ok = 0;
    return ok;
}
static float PpSat(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }
// one pixel as the shader computes it (rgb 0..1 in, out); intermediate results clamped to -8..8 as ps.1.1's range
static void PpGradePixel(const PpGradeLook *g, const float in[3], float out[3])
{
    float c[6][4], L, L2;
    int i;
    PpGradeConsts(g, c);
    L = in[0] * c[0][0] + in[1] * c[0][1] + in[2] * c[0][2];
    L2 = L * L;
    for (i = 0; i < 3; ++i) {
        float r = c[1][i] * L + (1.0f - c[1][i]) * in[i];  // lrp r0, c1, r1, t0
        r = r * c[2][i] * 2.0f;                               // mul_x2
        r = r + c[3][i];                                      // add (offset + shadow tint)
        r = L * c[4][i] + r;                                  // mad r0, r1, c4, r0 (- L shadow tint; v3.44 CS344)
        out[i] = PpSat(r + L2 * c[5][i]);                     // mul r1, r1, r1; mul r1, r1, c5; add_sat
    }
}

// ---------------------------------------------------------------- Otherworld Lens
// Strength: from the game's haunting step 0x539920 (src/haunting/haunt_539840.c): [0x10A3318] the strength sum of the
// auras registered this frame (ghosts' and Room 302's hauntings; 0 = none), [0x10A3320] the same weighted by
// (1 - distance / radius) at the player (0 outside every aura). nearness = falloff / sum (0..1, no unit); target = BASE
// while a haunting is registered, up to 1 as she nears it; hidden LensOtherworld=1: at least OW in every Otherworld
// stage (not Room 302, stages 1 / 0x0A). Fades: in over IN_S, out over OUT_S (real time).
// v3.52 FX352 (USER_FEEDBACK_v351 D6: "not sure it is working outside our preview"): who registers a haunting this
// frame (func_0053A8D0, summed by HauntingSumAuraStrength 0x539920; none while the player is frozen, none in the first
// 10 frames with auras): the ghosts' EnemyHauntingAuraRegister 0x4509E0 (Cynthia and Victim 13 0xC, the victim ghosts
// 0xB, Jasper 0xD, Andrew DeSalvo 0xE, the Wheelchair 6, the scratch wall 0x4B9810), the companion Eileen's curse aura
// (radius 800, strength curse x 2.5: the second half, once her curse shows) and Room 302's hauntings (0x547010). The
// v3.51 log: 23 fades in, every one at "nearness 0.00: 40 %" (the Subway World's ghosts registered all over the room;
// the player rarely inside an aura's radius): the lens ran at its base of 40 %: red and blue about 7 px apart at the
// corners of 2560 x 1440 (17 at full strength), a 1.6 % pull, hard to see in SH4's dark corners and invisible in the
// middle of the screen. The base is now 70 % (hidden [ScreenEffects] LensBase, 10..100 %,
// 40 = v3.51); full strength halfway into an aura as before; the page's preview stays at full strength (unchanged).
#define PP_LENS_BASE   0.70f   // v3.52 FX352: was 0.40
#define PP_LENS_BASE_V351 0.40f
#define PP_LENS_NEAR_K 2.0f    // nearness x this, clamped: full strength halfway into an aura
#define PP_LENS_OW     0.35f
#define PP_LENS_IN_S   1.2f
#define PP_LENS_OUT_S  2.5f
#define PP_LENS_MIN    0.01f   // below this nothing is drawn
// v3.52 FX352: the base as a parameter (LensBase); out of 0.10 .. 1.00 (or NaN): PP_LENS_BASE
static float PpLensTargetB(float sum, float falloff, int stage, int otherworld, int always, float base)
{
    float t = 0.0f;
    if (!(base >= 0.10f && base <= 1.0f)) base = PP_LENS_BASE;
    if (always) return 1.0f;
    if (sum > 0.0f && sum < 1e6f && falloff == falloff) {
        const float n = PpSat(falloff / sum);
        t = base + (1.0f - base) * PpSat(n * PP_LENS_NEAR_K);
    }
    if (otherworld && stage != 1 && stage != 0x0A && stage > 0 && t < PP_LENS_OW) t = PP_LENS_OW;
    return t;
}
static float PpLensTarget(float sum, float falloff, int stage, int otherworld, int always)
{
    return PpLensTargetB(sum, falloff, stage, otherworld, always, PP_LENS_BASE);
}
// v3.52 FX352: [ScreenEffects] LensBase (percent, hidden): 10..100; anything else = the default (*ok 0: the caller logs it)
static float PpLensBaseParse(int pct, int *ok)
{
    *ok = pct >= 10 && pct <= 100;
    return *ok ? (float)pct / 100.0f : PP_LENS_BASE;
}
// v3.52 FX352: a room's lens time (post.inc's room line: when the lens shows, how strong): fed every gameplay frame
typedef struct { float secs, shown, maxS, maxSum, maxNear; } PpLensRoom;
static void PpLensRoomAdd(PpLensRoom *r, float dt, float target, float s, float sum, float nearness)
{
    if (!(dt > 0.0f)) return;
    if (dt > 0.25f) dt = 0.25f;  // a hitch or a load (as PpLensStep)
    r->secs += dt;
    if (s >= PP_LENS_MIN || target > 0.0f) r->shown += dt;
    if (s > r->maxS) r->maxS = s;
    if (sum == sum && sum > r->maxSum && sum < 1e6f) r->maxSum = sum;
    if (nearness == nearness && nearness > r->maxNear) r->maxNear = nearness > 1.0f ? 1.0f : nearness;
}
static float PpLensStep(float cur, float target, float dt)
{
    if (!(dt > 0.0f)) return cur == cur ? cur : 0.0f;
    if (dt > 0.25f) dt = 0.25f;  // a hitch or a load: no jump
    if (!(cur == cur)) cur = 0.0f;
    if (target > cur) {
        cur += dt / PP_LENS_IN_S;
        if (cur > target) cur = target;
    } else if (target < cur) {
        cur -= dt / PP_LENS_OUT_S;
        if (cur < target) cur = target;
    }
    return PpSat(cur);
}
// The warp: channel ch (0 R, 1 G, 2 B) of the point (u, v) samples the frame at a point nearer the centre by
// k r^2 of its distance (r^2 = 1 at the corners, aspect-correct): a gentle bulge toward the edges that breathes slowly,
// red a little further in than blue (a fringe outward of light edges). Every sample stays inside the frame.
#define PP_LENS_WARP      0.040f   // the corners' pull at full strength
#define PP_LENS_FRINGE    0.0065f  // red / blue apart at the corners (a share of the distance; about 0.3 % of the width)
#define PP_LENS_BREATHE   0.30f    // the warp breathes +-30 % ...
#define PP_LENS_BREATHE_S 6.0f     // ... once in this many seconds
#define PP_LENS_GX 16              // the mesh drawn (the warp is smooth: a 16 x 10 grid of quads)
#define PP_LENS_GY 10
static float PpLensK(float s, float t, int ch)
{
    const float br = 1.0f + PP_LENS_BREATHE * sinf(6.2831853f * t / PP_LENS_BREATHE_S);
    return s * (PP_LENS_WARP * br + (float)(1 - ch) * PP_LENS_FRINGE);
}
static void PpLensUv(float u, float v, float aspect, float k, float *ou, float *ov)
{
    const float dx = u - 0.5f, dy = v - 0.5f, a2 = aspect * aspect;
    const float r2 = (dx * dx * a2 + dy * dy) / (0.25f * a2 + 0.25f);
    float sc = 1.0f - k * r2;
    if (sc > 1.0f) sc = 1.0f;
    if (sc < 0.5f) sc = 0.5f;
    *ou = 0.5f + dx * sc;
    *ov = 0.5f + dy * sc;
}
// (v3.80 E5: PpLensTarget / PpLensTargetB / PpLensBaseParse / PpLensK / PpLensUv / PpLensRoom above are v3.43 .. v3.79's
// lens, kept for test\post_sim_test.c only; the dll draws the v3.80 lens below. PpLensStep is still the fade.)

// ---------------------------------------------------------------- v3.80 E5: the Otherworld Lens near a ghost
// The user (REQUEST_2026-12-17 Improve 7, answer 4): the lens was invisible in play (its haunting input stayed 0 in every
// log); now: a bulge centred on the nearest ghost, a red / blue split and a vignette that tightens as the ghost nears.
// Driver: the nearest actor ghost drawn this frame (lensghost.inc LnCollect; xz distance to the player), the target
// strength LnCurve(distance) (smoothstep: LN_FAR -> 0, LN_NEAR -> 1), eased by PpLensStep (in 1.2 s, out 2.5 s). Outside
// play (phase != 0: cut-scenes, the pause, menus) the target is 0 and the lens fades out. Only a slow breath (+-10 %
// over 6 s: the comfort rule; no pulsing). The Effects preview runs the same curve over a simulated distance cycle.
#define LN_FAR        1500.0f  // units (the game's): from here in the lens starts (start values; tuned live)
#define LN_NEAR       300.0f   // and is full from here in
#define LN_BREATH     0.10f    // the bulge breathes +-10 % ...
#define LN_BREATH_S   6.0f     // ... once in this many seconds
#define LN_BULGE      0.30f    // the bulge's pull at its centre at full strength (1 / (1 - 0.30) = 1.43x magnified)
#define LN_BULGE_CAP  0.45f    // never more (the mapping stays monotone for any value below 1)
#define LN_RADIUS     0.42f    // the bulge's radius, a share of the screen height (aspect-correct circle)
#define LN_SPLIT      0.014f   // red / blue apart at full strength, a share of the distance from the centre
#define LN_VIG_A      0.60f    // v3.80 Z: was 0.80: the stills went nearly black at the corners; the vignette's darkening at full strength (the FXX_VIG overlay's alpha)
#define LN_VIG_M0     0.80f    // its texture scale at strength 0 ...
#define LN_VIG_M1     1.20f    // ... and 1 (a larger scale = a tighter ring)
#define LN_NEAR_W     10.0f    // the projected w below which a point counts as behind the camera (screenfx.inc GV_NEAR_W)
#define LN_OFF_FADE   0.35f    // off screen by this share of the frame: the centre has slid to the screen's middle
#define LN_OFF_K      0.60f    // the bulge kept with the centre fully slid (the split and vignette stay: the ghost is near)
#define LN_EASE_S     0.12f    // the centre follows the ghost's point with this time constant (no jump at a turn)
#define LN_GX 40               // the mesh drawn (a smooth bulge needs more than v3.43's 16 x 10)
#define LN_GY 24
#define LN_PV_S       8.0f     // the preview: far -> near -> far once in this many seconds
#define LN_PV_DFAR    1800.0f
#define LN_PV_DNEAR   200.0f
#define LN_PV_U       0.60f    // the preview's fixed centre (a point of the picture, right of the middle)
#define LN_PV_V       0.45f
// the Filter ids the special looks key on (screenfx.inc FXF_*; post.inc asserts them)
#define LN_F_NV 5
#define LN_F_NVMONO 6
#define LN_F_THERMAL 7
#define LN_F_GHOST 8
#define LN_F_IR 11  // v3.81 E1: Infrared Vision (FXF_IRFILM)

// the target strength from the nearest ghost's distance; NaN / negative -> 0 (no ghost), infinite -> 0
static float LnCurve(float d)
{
    float t;
    if (!(d >= 0.0f) || d >= LN_FAR) return 0.0f;
    if (d <= LN_NEAR) return 1.0f;
    t = (LN_FAR - d) / (LN_FAR - LN_NEAR);
    return t * t * (3.0f - 2.0f * t);
}
// play: lens On, gameplay phase 0; have: a ghost collected this frame; always: hidden LensAlways=1 (a test: full everywhere)
static float LnTarget(int play, int have, float d, int always)
{
    if (!play) return 0.0f;
    if (always) return 1.0f;
    return have ? LnCurve(d) : 0.0f;
}
static float LnBreath(float t)
{
    const float b = 1.0f + LN_BREATH * sinf(6.2831853f * t / LN_BREATH_S);
    return b == b ? b : 1.0f;
}
// D14: what the lens keeps under each filter (1 = as without a filter)
typedef struct { float bulge, split, vig; } LnLook;
static LnLook LnLookFor(int filter)
{
    LnLook k = { 1.0f, 1.0f, 1.0f };
    if (filter == LN_F_NV || filter == LN_F_NVMONO || filter == LN_F_IR) k.split = 0.5f;  // the goggles: half the split (v3.81 E1: Infrared Vision too)
    else if (filter == LN_F_THERMAL) k.split = 0.0f;                  // heat has no colour fringe
    else if (filter == LN_F_GHOST) k.split = 0.0f, k.vig = 0.0f;      // Spirit Vision has its own vignette: the bulge only
    return k;
}
// the drawn amounts at strength s, time t (s), off-screen factor koff (LnProject's k), under look L
typedef struct { float bulge, split, vigA, vigM; } LnAmt;
static LnAmt LnAmounts(float s, float t, float koff, LnLook L)
{
    LnAmt a;
    float b;
    if (!(s == s)) s = 0.0f;
    if (!(koff == koff)) koff = 0.0f;
    s = PpSat(s), koff = PpSat(koff);
    b = LN_BULGE * s * LnBreath(t) * koff * PpSat(L.bulge);
    a.bulge = b > LN_BULGE_CAP ? LN_BULGE_CAP : b;
    a.split = LN_SPLIT * s * PpSat(L.split);
    a.vigA = LN_VIG_A * s * PpSat(L.vig);
    a.vigM = LN_VIG_M0 + (LN_VIG_M1 - LN_VIG_M0) * s;
    return a;
}
// world -> frame: h = the point x the game's 0x55BF50 matrix (GS units, as screenfx.inc GvXform), m = GvScreen's mapping.
// 1 = a centre (*u, *v in 0..1 of the frame, *k the bulge kept: 1 on screen, LN_OFF_K slid fully to the middle);
// 0 = no ghost (a value not finite). Behind the camera (w < LN_NEAR_W): the middle, k LN_OFF_K. Off screen: the nearest
// edge point, sliding to the middle (and k to LN_OFF_K) by LN_OFF_FADE of the frame further out.
typedef struct { float sx, ox, sy, oy;   // GS -> clip (g_native c2 / c3, or 1 / 256, -2048 / 256 / -1 / 224, 2048 / 224)
                 float vx, vy, vw, vh;   // the 3D viewport (pixels)
                 float fw, fh; } LnMap;  // the frame (pixels)
static int LnProject(const float h[4], const LnMap *m, float *u, float *v, float *k)
{
    float gx, gy, cx, cy, pu, pv, eu, ev, out, f;
    if (!(h[0] - h[0] == 0.0f && h[1] - h[1] == 0.0f && h[2] - h[2] == 0.0f && h[3] - h[3] == 0.0f)) return 0;  // NaN / inf
    if (!(m->fw >= 16.0f && m->fh >= 16.0f && m->vw >= 16.0f && m->vh >= 16.0f)) return 0;
    if (h[3] < LN_NEAR_W) {
        *u = *v = 0.5f, *k = LN_OFF_K;
        return 1;
    }
    gx = h[0] / h[3], gy = h[1] / h[3];
    cx = gx * m->sx + m->ox, cy = gy * m->sy + m->oy;
    pu = (m->vx + (cx + 1.0f) * 0.5f * m->vw) / m->fw;
    pv = (m->vy + (1.0f - cy) * 0.5f * m->vh) / m->fh;
    if (!(pu == pu && pv == pv)) return 0;  // (an overflow to infinity is just far off: the clamp below slides it to the middle)
    eu = PpSat(pu), ev = PpSat(pv);
    out = fabsf(pu - eu) > fabsf(pv - ev) ? fabsf(pu - eu) : fabsf(pv - ev);
    f = out >= LN_OFF_FADE ? 0.0f : 1.0f - out / LN_OFF_FADE;
    f = f * f * (3.0f - 2.0f * f);
    *u = 0.5f + (eu - 0.5f) * f;
    *v = 0.5f + (ev - 0.5f) * f;
    *k = LN_OFF_K + (1.0f - LN_OFF_K) * f;
    return 1;
}
// the centre (and k) follow their target; a value not a number takes the target at once
static float LnEase(float cur, float target, float dt)
{
    float a;
    if (!(cur == cur)) return target;
    if (!(dt > 0.0f)) return cur;
    if (dt > 0.25f) dt = 0.25f;
    a = dt / (LN_EASE_S + dt);
    return cur + (target - cur) * a;
}
// the mesh: channel ch (0 R, 1 G, 2 B) of the frame point (u, v) samples here. A bulge inside LN_RADIUS of the centre
// (cu, cv) (pull 1 - b (1 - x^2)^2, x = distance / radius: smooth at the rim, monotone for b < 1), then a split toward
// the centre (red by `split`, green by half of it, blue none: every factor <= 1). Each sample lies between the point and
// the centre, so inside the frame; clamped to 0..1 as well (and the draw clamps its addressing).
static void LnWarp(float u, float v, float cu, float cv, float aspect, float bulge, float split, int ch, float *ou, float *ov)
{
    const float dx = (u - cu) * aspect, dy = v - cv, r2 = dx * dx + dy * dy, x2 = r2 / (LN_RADIUS * LN_RADIUS);
    float f = 1.0f;
    if (x2 < 1.0f) f = 1.0f - bulge * (1.0f - x2) * (1.0f - x2);
    f *= 1.0f - split * (ch == 0 ? 1.0f : ch == 1 ? 0.5f : 0.0f);
    if (!(f == f)) f = 1.0f;
    *ou = PpSat(cu + (u - cu) * f);
    *ov = PpSat(cv + (v - cv) * f);
}
// the vignette overlay (screenfx.inc FXX_VIG through FxOverlayStates' 2x modulate at alpha a, its coordinates scaled by m
// about the middle, CLAMP): the factor the frame is multiplied by at (u, v)
static float LnVigTex(float r)  // screenfx.inc FxTexel FXX_VIG: 1 - smoothstep(0.45, 1.414, r)
{
    float t = (r - 0.45f) / (1.41421356f - 0.45f);
    t = PpSat(t);
    return 1.0f - t * t * (3.0f - 2.0f * t);
}
static float LnVigAt(float u, float v, float a, float m)
{
    float x = (2.0f * u - 1.0f) * m, y = (2.0f * v - 1.0f) * m;
    if (x > 1.0f) x = 1.0f;  // CLAMP: the edge texels
    if (x < -1.0f) x = -1.0f;
    if (y > 1.0f) y = 1.0f;
    if (y < -1.0f) y = -1.0f;
    return 1.0f - PpSat(a) * (1.0f - LnVigTex(sqrtf(x * x + y * y)));
}
// the Effects preview: the simulated distance (far -> near -> far over LN_PV_S) and its strength through the same curve
static float LnPreviewDist(float t)
{
    const float c = 0.5f + 0.5f * cosf(6.2831853f * t / LN_PV_S);  // 1 at t = 0 (far)
    return c == c ? LN_PV_DNEAR + (LN_PV_DFAR - LN_PV_DNEAR) * c : LN_PV_DFAR;
}
static float LnPreviewS(float t) { return LnCurve(LnPreviewDist(t)); }
// a room's lens time for the room line (post.inc): shown seconds, the strongest s, the nearest ghost seen
typedef struct { float secs, shown, maxS, minD, ghostS; } LnRoom;
static void LnRoomAdd(LnRoom *r, float dt, float target, float s, float d)  // d < 0: no ghost this frame
{
    if (!(dt > 0.0f)) return;
    if (dt > 0.25f) dt = 0.25f;
    if (r->secs == 0.0f && r->ghostS == 0.0f) r->minD = -1.0f;
    r->secs += dt;
    if (s >= PP_LENS_MIN || target > 0.0f) r->shown += dt;
    if (s == s && s > r->maxS) r->maxS = s;
    if (d >= 0.0f && d < 1e9f) {
        r->ghostS += dt;
        if (r->minD < 0.0f || d < r->minD) r->minD = d;
    }
}

// ---------------------------------------------------------------- v3.44 CS344: ps.1.1 tokens, the proven forms, the pixel check
// USER_FEEDBACK_v343 items 1 / 6: the shadow Darkness and Colour Grading reached the device (c1 read back right) but not
// the pixels. Refined's working shaders (the filters, bloom, the lens) take runtime constants the same way, so constants
// are not the cause. The two broken shaders were the only ones in use with the `1-x` source modifier (v3.41's shadow
// composite `mad r1, r0, 1-r0, r0`, v3.43's grade `mad r0, 1-r1, c4, r0`): GOG's translator accepts it and then draws
// as if no shader were set (stage 0 = texture x diffuse, alpha = the texture's): the grade showed the frame unchanged and
// the soft shadow its coverage, pitch black inside at any Darkness (the user's v3.41 "pitch black"). Both are rebuilt
// from the proven forms only; PsLint checks every Refined shader against that list (test and log), and a fixed test
// draw read back proves the pixels (post.inc PxCheck).
#ifndef PS_VER  // screenfx.inc defines the same tokens before it includes this file; the native tests need them here
#define PS_VER   0xFFFF0101u
#define PS_END   0x0000FFFFu
#define PS_TEX(n) 0x00000042u, (0xB00F0000u | (n))
#define D_R(n)   (0x800F0000u | (n))
#define D_SAT    0x00100000u
#define D_X2     0x01000000u
#define D_X4     0x02000000u
#define S_R(n)   (0x80E40000u | (n))
#define S_C(n)   (0xA0E40000u | (n))
#define S_T(n)   (0xB0E40000u | (n))
#define S_RA(n)  (0x80FF0000u | (n))
#define S_BIAS   0x02000000u
#define S_INV    0x06000000u
#define I_ADD 2u
#define I_SUB 3u
#define I_MAD 4u
#define I_MUL 5u
#define I_DP3 8u
#define I_LRP 0x12u
#endif
typedef unsigned long PsTok;  // = DWORD (CreatePixelShader's token type)

// GRADE (screenfx.inc FXT_PPGRADE; PpGradePixel is its sim): c0 luma, c1 1 - saturation, c2 gain / 2, c3 offset + shadow
// tint, c4 -shadow tint, c5 highlight tint. out = sat(gain lrp(f, L, c) + off + (1 - L) sh + L^2 hi), v3.43's formula
static const PsTok kPpGradePs[] = { PS_VER, PS_TEX(0),
    I_DP3, D_R(1), S_T(0), S_C(0),                 // r1 = L
    I_LRP, D_R(0), S_C(1), S_R(1), S_T(0),         // saturation
    I_MUL, D_R(0) | D_X2, S_R(0), S_C(2),          // x gain
    I_ADD, D_R(0), S_R(0), S_C(3),                 // + offset + shadow tint
    I_MAD, D_R(0), S_R(1), S_C(4), S_R(0),         // - L x shadow tint
    I_MUL, D_R(1), S_R(1), S_R(1),                 // L^2
    I_MUL, D_R(1), S_R(1), S_C(5),                 // x highlight tint
    I_ADD, D_R(0) | D_SAT, S_R(0), S_R(1),
    PS_END };

// The forms proven through GOG's d3d8 -> d3d9 translator (knowledge base sections 110 / 111 / 116, live v3.15 .. v3.43):
// tex first; then add / sub / mul / mad / dp3 / lrp, each writing r0 / r1 with the full .rgba mask (results _sat, _x2,
// _x4), reading r0 / r1, c0..c7, t0..t3 with the .rgba swizzle and no source modifier (`1-x`: v3.44; `_bias`, `.a`
// replicate, texreg2gb: earlier failures), at most one constant per instruction (v3.15), at most 8 arithmetic
// instructions. 0 = every instruction proven; else the first offence (*why) and its instruction index (*at).
enum { PSL_OK, PSL_VERSION, PSL_OPCODE, PSL_TEXLATE, PSL_DEST, PSL_SRC, PSL_MOD, PSL_SWZ, PSL_TWOC, PSL_LONG, PSL_END, PSL_N };
static const char *const kPsLintWhy[PSL_N] = { "proven", "not ps.1.1", "an opcode not proven (or co-issued)",
                                               "a tex after arithmetic", "a destination not proven (mask, register, modifier)",
                                               "a source register not proven", "a source modifier (1-x, _bias, ...)",
                                               "a swizzle (.a replicate ...)", "two constants in one instruction",
                                               "more than 8 arithmetic instructions", "no end token" };
static int PsLint(const PsTok *p, int maxTok, int *at, const char **why)
{
    int i = 1, ins = 0, arith = 0, e = PSL_OK;
    if (at) *at = -1;
    if (!p || maxTok < 2 || p[0] != PS_VER) e = PSL_VERSION;
    while (!e) {
        unsigned long op, d;
        int ns, k, nc = 0;
        if (i >= maxTok) { e = PSL_END; break; }
        op = p[i];
        if (op == PS_END) break;
        ns = op == 0x42u ? 0 : op == I_ADD || op == I_SUB || op == I_MUL || op == I_DP3 ? 2 : op == I_MAD || op == I_LRP ? 3 : -1;
        if (ns < 0) { e = PSL_OPCODE; break; }
        if (i + 1 + ns >= maxTok) { e = PSL_END; break; }
        d = p[i + 1];
        if (op == 0x42u) {
            if (arith) { e = PSL_TEXLATE; break; }
            if ((d & 0xFFFFF800u) != 0xB00F0000u || (d & 0x7FFu) > 3) { e = PSL_DEST; break; }
        } else {
            const unsigned long rm = (d >> 20) & 0xFu, sh = (d >> 24) & 0xFu;
            if ((d & 0xF00F0000u) != 0x800F0000u || (d & 0x7FFu) > 1 || rm > 1 || sh > 2 || (d & 0x0000F800u)) { e = PSL_DEST; break; }
            if (++arith > 8) { e = PSL_LONG; break; }
        }
        for (k = 0; k < ns && !e; ++k) {
            const unsigned long s = p[i + 2 + k], ty = (s >> 28) & 7u, n = s & 0x7FFu;
            if (!(s & 0x80000000u) || (s & 0x0000F800u) || !((ty == 0 && n <= 1) || (ty == 2 && n <= 7) || (ty == 3 && n <= 3))) e = PSL_SRC;
            else if ((s >> 24) & 0xFu) e = PSL_MOD;
            else if (((s >> 16) & 0xFFu) != 0xE4u) e = PSL_SWZ;
            else if (ty == 2 && ++nc > 1) e = PSL_TWOC;
        }
        if (e) break;
        i += 2 + ns;
        ++ins;
    }
    if (at) *at = e ? ins : -1;
    if (why) *why = kPsLintWhy[e];
    return e;
}

// ---------------------------------------------------------------- v3.81 E2: the vision glow (the night visions' own glare)
// Under Night Vision, Night Mono and Infrared Vision the bloom chain runs once on the UNFILTERED frame with a vision look
// (post.inc PpPass / PpDraw: the bright pass sees real light), whatever the Bloom row says (Bloom Off still glares); the
// screen FxPass composites it after the vision shader, where HILITE was (HILITE stays the fallback: no chain this frame).
// k = the vision's k + the Bloom row's k (Off 0), at most VG_K_CAP: the glow ADDS to Bloom (the user's decision; NOTES_B's
// multiplier is not used). Auto-gain, GPU only (no read back): the chain's 1/16 level averaged to one texel (L4 -> 4 x 4
// -> 1 x 1), its luma m eased in a 1 x 1 target pair (ping-pong; up VG_UP_S, down VG_DOWN_S to 95 %, a step every
// VG_TICK_S so 8-bit steps never stall), the composite x (1 + VG_BOOST m): a bright place (the Water Prison's outside,
// Room 302's daylit windows) blinds, a dark room keeps a lamp's glare. The glow is capped at VG_CAP before the screen
// blend: frame' = g + frame (1 - g) <= VG_CAP + (1 - VG_CAP) frame, so the screen never turns fully white.
// Shaders (proven forms only; one constant each; <= 8 arithmetic):
// COMP: t0..t2 the half-size glow (three taps), t3 the eased m (1 x 1, grey). c0 0.5, c1 1/3, c2 k B / 4, c3 k / 4,
//   c4 luma, c5 tint x VG_CAP. out = sat(4 g (m k B / 4 + k / 4)) x tint x cap = sat(g k (1 + B m)) tint cap.
// ADAPT: t0 the frame's mean (1 x 1), t1 the eased m so far (the other 1 x 1). c0 luma, c1 0, c2 aUp - aDown, c3 aDown.
//   d = m - A; A' = sat(A + aDown d + (aUp - aDown) max(d, 0)) (up at aUp, down at aDown).
enum { VG_NONE, VG_NV, VG_MONO, VG_IR, VG_N };
#define VG_F_NV   5      // FXF_NV, FXF_NVMONO, FXF_IRFILM (post.inc asserts them)
#define VG_F_MONO 6
#define VG_F_IR   11
#define VG_K_CAP  2.2f   // vision k + Bloom k, at most this
#define VG_BOOST  1.8f   // the auto-gain: x (1 + B m); k B / 4 <= 1 (c2) up to the cap
#define VG_CAP    0.85f  // the glow's most before the screen blend
#define VG_UP_S   0.5f   // the eased m reaches 95 % of a rise in this time ...
#define VG_DOWN_S 2.0f   // ... of a fall in this
#define VG_TICK_S 0.1f   // one adapt step per this much real time (an 8-bit step per frame would stall going down)
#define VG_DT_MAX 0.25f  // one step's time at most (a load's gap eases instead of jumping)
#define VG_TH_ROW 0.12f  // with the Bloom row on: the threshold at most the row's + this (the row's taste lowers it)
typedef struct { float th, gain, k, up, tint[3]; } VgLook;
static const VgLook kVgBase[VG_N] = {
    { 1.0f, 0.0f, 0.0f, 0.0f, { 0, 0, 0 } },
    { 0.44f, 4.0f, 1.2f, 0.92f, { 0.30f, 1.00f, 0.40f } },  // Night Vision: green (NV_TINT)
    { 0.44f, 4.0f, 1.0f, 0.92f, { 1.00f, 1.00f, 1.00f } },  // Night Mono: white
    { 0.40f, 4.0f, 1.6f, 0.94f, { 0.94f, 1.00f, 1.04f } },  // Infrared Vision: IR white (the sensor flares most)
};
static int VgKind(int filter)
{
    return filter == VG_F_NV ? VG_NV : filter == VG_F_MONO ? VG_MONO : filter == VG_F_IR ? VG_IR : VG_NONE;
}
// The look under a filter with the Bloom row at bloomLevel (PPB_*): 1 = a vision glow (out filled), 0 = none
static int VgLookFor(int filter, int bloomLevel, VgLook *out)
{
    const int v = VgKind(filter);
    if (!out) return 0;
    *out = kVgBase[0];
    if (v == VG_NONE) return 0;
    *out = kVgBase[v];
    if (bloomLevel > PPB_OFF && bloomLevel < PPB_N) {
        const float th = kPpBloom[bloomLevel].th + VG_TH_ROW;
        out->k += kPpBloom[bloomLevel].k;
        if (th < out->th) out->th = th;
    }
    if (out->k > VG_K_CAP) out->k = VG_K_CAP;
    return 1;
}
static void VgAsBloom(const VgLook *v, PpBloomLook *b) { b->th = v->th, b->gain = v->gain, b->k = v->k, b->up = v->up; }
// one adapt step's rate over dt seconds for a 95 % time of secs (as PpSkyEase): 0 .. 1
static float VgRate(float dt, float secs)
{
    if (!(dt > 0.0f) || !(secs > 0.0f)) return 0.0f;
    if (dt > VG_DT_MAX) dt = VG_DT_MAX;
    return 1.0f - (float)exp(-3.0 * (double)dt / (double)secs);
}
static const PsTok kPsVgComp[] = { PS_VER, PS_TEX(0), PS_TEX(1), PS_TEX(2), PS_TEX(3),
    I_LRP, D_R(0), S_C(0), S_T(0), S_T(1),         // (t0 + t1) / 2
    I_LRP, D_R(0), S_C(1), S_T(2), S_R(0),         // (t0 + t1 + t2) / 3: the glow
    I_DP3, D_R(0), S_R(0), S_C(4),                 // its luma g
    I_MUL, D_R(1), S_T(3), S_C(2),                 // m k B / 4
    I_ADD, D_R(1), S_R(1), S_C(3),                 // + k / 4
    I_MUL, D_R(0) | D_X2, S_R(0), S_R(1),          // g x .. x 2
    I_ADD, D_R(0) | D_SAT, S_R(0), S_R(0),         // x 2, saturated
    I_MUL, D_R(0), S_R(0), S_C(5),                 // x tint x cap
    PS_END };
static const PsTok kPsVgAdapt[] = { PS_VER, PS_TEX(0), PS_TEX(1),
    I_DP3, D_R(0), S_T(0), S_C(0),                 // m = the frame's mean luma
    I_SUB, D_R(1), S_R(0), S_T(1),                 // d = m - A
    I_ADD, D_R(0) | D_SAT, S_R(1), S_C(1),         // max(d, 0)
    I_MUL, D_R(0), S_R(0), S_C(2),                 // x (aUp - aDown)
    I_MAD, D_R(0), S_R(1), S_C(3), S_R(0),         // + aDown d
    I_ADD, D_R(0) | D_SAT, S_R(0), S_T(1),         // A + that
    PS_END };
static void VgZero(float c[8][4])
{
    int r, i;
    for (r = 0; r < 8; ++r)
        for (i = 0; i < 4; ++i) c[r][i] = 0.0f;
}
static void VgCompConsts(const VgLook *v, float c[8][4])
{
    const float k = v->k > VG_K_CAP ? VG_K_CAP : v->k < 0.0f ? 0.0f : v->k;
    float kb = k * VG_BOOST * 0.25f;
    int i;
    VgZero(c);
    if (kb > 1.0f) kb = 1.0f;
    for (i = 0; i < 3; ++i) {
        float t = v->tint[i] * VG_CAP;
        c[0][i] = 0.5f, c[1][i] = 1.0f / 3.0f, c[2][i] = kb, c[3][i] = k * 0.25f;
        c[5][i] = t > 1.0f ? 1.0f : t < 0.0f ? 0.0f : t;
    }
    c[4][0] = 0.299f, c[4][1] = 0.587f, c[4][2] = 0.114f;
}
// fresh = the 1 x 1 pair was just made (its content undefined): rate 1 both ways, so A' = m exactly
static void VgAdaptConsts(float dt, int fresh, float c[8][4])
{
    const float up = fresh ? 1.0f : VgRate(dt, VG_UP_S), down = fresh ? 1.0f : VgRate(dt, VG_DOWN_S);
    int i;
    VgZero(c);
    for (i = 0; i < 3; ++i) c[2][i] = up - down, c[3][i] = down;
    c[0][0] = 0.299f, c[0][1] = 0.587f, c[0][2] = 0.114f;
}
// float models of the two shaders (tests, tools\post_mockup.py): g = the glow taps' mean colour, m = the eased mean
static void VgCompPixel(const VgLook *v, const float g[3], float m, float out[3])
{
    float c[8][4], L, s;
    int i;
    VgCompConsts(v, c);
    L = g[0] * c[4][0] + g[1] * c[4][1] + g[2] * c[4][2];
    s = 4.0f * L * (m * c[2][0] + c[3][0]);
    s = s < 0.0f ? 0.0f : s > 1.0f ? 1.0f : s;
    for (i = 0; i < 3; ++i) out[i] = s * c[5][i];
}
static float VgAdaptStep(float A, const float mean[3], float dt, int fresh)
{
    float c[8][4], m, d, mx, r;
    VgAdaptConsts(dt, fresh, c);
    m = mean[0] * c[0][0] + mean[1] * c[0][1] + mean[2] * c[0][2];
    d = m - A;
    mx = d > 0.0f ? (d > 1.0f ? 1.0f : d) : 0.0f;
    r = A + d * c[3][0] + mx * c[2][0];
    return r < 0.0f ? 0.0f : r > 1.0f ? 1.0f : r;
}

// ---------------------------------------------------------------- v3.81 E3: Darkness (the game's lights taken away)
// [ScreenEffects] Darkness = Off / Low / High / Pitch Black (fxrows.inc FxrDark: the row on Effects > Setup). One ps.1.1
// pass, FIRST in post.inc PpDraw (before the bloom's bright pass, the grade and the lens): a "negative bloom".
//   ramp = sat(g (L - th)); f = e - s ramp; out = t0 f lerp(1, t0, p)
// e darkens everything, s takes the most off the lit parts (lamps, windows, a torch's spot: the lights removed), p (Pitch
// Black) squares the picture so the shadows fall to black first. Every level is monotonic (a brighter pixel never ends up
// darker than a dimmer one: tested). The strength a (0 .. 1) blends the look toward the plain frame (e -> 1, s, p -> 0):
// a eases DK_EASE_S (linear) toward 1 in play (phase 0) and toward 0 in a cut-scene (phase 1); the pause, a menu and a
// load hold it. Under Night Vision, Night Mono and Infrared Vision the darkness is lifted at once (DkGate 0): their glow
// (post_sim.h Vg*, the bloom chain on the unfiltered frame) and their shaders see the real light, so the visions become
// the way to see in the dark. Spirit Vision keeps it (what it draws after the scene pass stays bright); Thermal Vision: lifted
// too since v3.86 PV (DkGate).
// Shader (proven forms; one constant each; 7 arithmetic): c0 luma x g / 4, c1 -th g / 4, c2 -s, c3 e (.a 1), c4 p (.a 0).
//   dp3 r0 = L g / 4; add_x4_sat r0 = sat(g (L - th)); mul r1 = -s ramp; add r1 = f; mul r1 = t0 f; mul r0 = t0^2 f;
//   lrp r0 = p (t0^2 f) + (1 - p) (t0 f). Alpha: f.a = 1, p.a = 0: the frame's alpha unchanged.
// v3.91 DROW: play no longer draws this pass: the Darkness row drives dark.inc's true darkness. The pass is only the Options page's stand-in
// over a picture that has no darkness in it: e = what stays away from light, e - s = what a lamp keeps, p 0.
// v3.119.0 DKBACK (the user, 2026-12-30: "prevent darkness setting higher than medium from blacking out the stock/live screenshot in the background"):
// weaker than play. These were dark_sim.h's own factors (0.60, 0.32, 0.14, 0.03, 0): the shipped picture is a dim hallway (mean 26 of 255), so already
// Medium was all but black (seen live), and the effects of the page could not be judged. Measured live (2026-12-31): what is drawn after this pass takes about
// 14 of 255 off, so 0.54 and less was black too. Every step still differs from its neighbours.
#define DK_WAS 4  // v4.7.0 BARS: dark_sim.h DS_WAS: steps of 5 %, the six of before at every fourth
enum { DK_OFF = 0, DK_LOW = 1 * DK_WAS, DK_MEDIUM = 2 * DK_WAS, DK_HIGH = 3 * DK_WAS, DK_ULTRA = 4 * DK_WAS, DK_PITCH = 5 * DK_WAS, DK_N };  // dark_sim.h DS_*
static const char *const kDkName[DK_PITCH / DK_WAS + 1] = { "Off", "Low", "Medium", "High", "Ultra", "Pitch Black" };
typedef struct { float e, s, th, g, p; } DkLook;
static const DkLook kDkLook[DK_PITCH / DK_WAS + 1] = {  // (between two of them: DkLookAt)
    { 1.00f,  0.00f, 1.00f, 1.0f, 0.0f },  // Off (never drawn)
    { 0.92f, -0.05f, 0.25f, 2.0f, 0.0f },  // Low: room x 0.92, lamp x 0.97
    { 0.85f, -0.08f, 0.25f, 2.0f, 0.0f },  // Medium: 0.85, 0.93
    { 0.79f, -0.11f, 0.25f, 2.0f, 0.0f },  // High: 0.79, 0.90
    { 0.74f, -0.13f, 0.25f, 2.0f, 0.0f },  // Ultra: 0.74, 0.87
    { 0.70f, -0.14f, 0.25f, 2.0f, 0.0f },  // Pitch Black: 0.70, 0.84
};
#define DK_EASE_S 0.5f   // the strength's ease in / out (cut-scenes), linear
#define DK_DT_MAX 0.25f  // one step's time at most
#define DK_MIN    0.004f // below this strength: no pass
static int DkLevel(int v) { return v > DK_OFF && v < DK_N ? v : DK_OFF; }
// v3.91 DROW: the stand-in's step: only on the Options page (where 0), not where the row is grey, and not over a pause picture that was taken
// with the darkness in it (that one shows it already)
#define DK_BACK_MOST DK_MEDIUM  // v3.119.0 DKBACK: the darkest step at which a pause picture without a light of the player's own can still be seen
static int DkStandIn(int where, int row, int picDark, int grey)
{
    return where == 0 && !picDark && !grey ? DkLevel(row) : DK_OFF;
}
// a pause picture that was taken with the darkness in it (step: 0 none) as the page's backdrop: 1 = the still picture instead. Never on the page of the
// Darkness row (it could not show the row's steps), and on no page when it is all but black: above Medium with no light of the player's own in it (lit:
// the lantern, or the candle of Pitch Black, was drawn: then the scene round her can be seen, and Live keeps it)
static int DkPicNoBack(int step, int darkPage, int lit) { return (step > DK_BACK_MOST && !lit) || (step > DK_OFF && darkPage); }
static int DkParse(const char *s)  // the ini word (case and spaces ignored) or its number; -1 = not a value
{
    int v;
    char t[16];
    size_t n = 0;
    if (!s) return -1;
    for (; *s && n + 1 < sizeof t; ++s)
        if (*s != ' ' && *s != '\t') t[n++] = (char)(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s);
    t[n] = 0;
    if (n == 1 && t[0] >= '0' && t[0] <= '5') return (t[0] - '0') * DK_WAS;
    for (v = 0; v <= DK_PITCH / DK_WAS; ++v) {
        const char *w = kDkName[v];
        size_t i = 0, j = 0;
        for (; w[j]; ++j) {
            const char c = (char)(w[j] >= 'A' && w[j] <= 'Z' ? w[j] + 32 : w[j]);
            if (c == ' ') continue;
            if (t[i] != c) break;
            ++i;
        }
        if (!w[j] && i == n) return v * DK_WAS;
    }
    return -1;
}
// 1 = the darkness may show under this filter (0 under the three night visions: lifted)
// v3.86 PV (the user, 2026-12-25: "Yes, ignore Darkness"): 0 under Thermal Vision too: a heat picture does not need light
#define DK_F_THERMAL 7   // FXF_THERMAL (post.inc asserts it)
static int DkGate(int filter) { return VgKind(filter) == VG_NONE && filter != DK_F_THERMAL; }
// v3.86 PV: the strength a pass draws Darkness at. where: 0 the Options page's preview (full), 1 the scene (the eased strength),
// 3 the pause picture drawn again (full: the ease is held in the pause, so a level switched on there would stay unseen); in a
// cut-scene (phase 1) the eased strength, which a cut-scene fades out
static float DkPassA(int where, int phase, float eased) { return where == 0 || (where == 3 && phase != 1) ? 1.0f : eased; }
// the strength's target: 1 in play, 0 in a cut-scene; -1 = hold (the pause, a menu over the scene, out of gameplay)
static int DkTarget(int level, int gameplay, int phase)
{
    if (DkLevel(level) == DK_OFF) return 0;
    if (!gameplay) return -1;
    return phase == 0 ? 1 : phase == 1 ? 0 : -1;
}
static float DkStep(float a, int target, float dt)
{
    float d;
    if (!(a >= 0.0f && a <= 1.0f)) a = 0.0f;
    if (target < 0 || !(dt > 0.0f)) return a;
    if (dt > DK_DT_MAX) dt = DK_DT_MAX;
    d = dt / DK_EASE_S;
    if (target) return a + d >= 1.0f ? 1.0f : a + d;
    return a - d <= 0.0f ? 0.0f : a - d;
}
// the look at strength a (0: the plain frame)
static void DkLookAt(int level, float a, DkLook *o)
{
    const int v = DkLevel(level), j = v % DK_WAS;
    DkLook mid = kDkLook[v / DK_WAS];
    const DkLook *const L = &mid;
    if (j) {  // v4.7.0 BARS: evenly between its two neighbours (Off and Low: the curve of Low)
        const DkLook *const z = &kDkLook[v / DK_WAS + 1];
        const float t = (float)j / DK_WAS;
        mid.e += (z->e - mid.e) * t, mid.s += (z->s - mid.s) * t, mid.p += (z->p - mid.p) * t, mid.th = z->th, mid.g = z->g;
    }
    if (!(a > 0.0f)) a = 0.0f;
    if (a > 1.0f) a = 1.0f;
    o->e = 1.0f - a * (1.0f - L->e), o->s = a * L->s, o->th = L->th, o->g = L->g, o->p = a * L->p;
}

// ---------------------------------------------------------------- v3.88 G: over a frozen picture nothing is drawn a second time
// The scene pass (Bloom, Colour Grading, the lens, Darkness). phase: 0xFD5C20; cutOff: the Cut-scenes row is off; copyDrawn: the
// frozen picture was drawn in this frame (thermal_sim.h ThCopyDrawnNow: picture 2, or 3 in the frame that drops it: the pause's last
// frame and the floating menu's one photo frame; v3.43 .. v3.87 asked for 2 only); ours: an overlay that keeps the scene's look
static int PpSceneOn(int phase, int cutOff, int copyDrawn, int ours)
{
    if (phase == 0) return 1;  // (also with the picture 3: the first live frame is a live frame)
    if (phase == 1) return !cutOff;
    return phase == 2 && !copyDrawn && ours;
}
// The Otherworld Lens stands in the pause, as Darkness (DkTarget -1): the ghost stands too, so its first live frame has it in full
static int LnHolds(int gameplay, int phase) { return gameplay && phase == 2; }
// The pause check (one verbose line at each edge): the last three frames as the scene pass saw them. PeStep takes the frame that
// ended: PE_OPEN = the first frozen frame (h[0]; h[1] = the frame the photo was taken in, h[2] = the live one before), PE_CLOSE = the
// first live frame (h[0]; h[1] = the last frozen one); n = the frozen frames in between
typedef struct {
    int phase, picture, sub;      // 0xFD5C20, 0x12E3E2C, 0x107BF54
    int hook, gate, fog;          // the fog's hook ran, its gate (fog_sim.h FOGG_*), its slices were drawn
    float k0, k1, top;            // its strength before and after the frame, what it hides of the farthest wall
    int bloom, grade, dark, redrawn;  // drawn over the scene; the frozen picture was redrawn from the clean one (a row changed)
} PeFrame;
typedef struct { PeFrame now, h[3]; int n, frozen; } PeHist;
enum { PE_NONE, PE_OPEN, PE_CLOSE };
static int PeStep(PeHist *p)
{
    int r = PE_NONE;
    p->h[2] = p->h[1], p->h[1] = p->h[0], p->h[0] = p->now;
    memset(&p->now, 0, sizeof p->now);
    if (p->n < 3) ++p->n;
    if (p->n > 1 && p->h[0].phase == 2 && p->h[1].phase != 2) r = PE_OPEN, p->frozen = 0;
    if (p->n > 1 && p->h[0].phase != 2 && p->h[1].phase == 2) r = PE_CLOSE;
    if (p->h[0].phase == 2) ++p->frozen;
    return r;
}
static const PsTok kPsPpDark[] = { PS_VER, PS_TEX(0),
    I_DP3, D_R(0), S_T(0), S_C(0),                 // L g / 4
    I_ADD, D_R(0) | D_X4 | D_SAT, S_R(0), S_C(1),  // ramp = sat(g (L - th))
    I_MUL, D_R(1), S_R(0), S_C(2),                 // -s ramp
    I_ADD, D_R(1), S_R(1), S_C(3),                 // f = e - s ramp
    I_MUL, D_R(1), S_T(0), S_R(1),                 // t0 f
    I_MUL, D_R(0), S_R(1), S_T(0),                 // t0^2 f
    I_LRP, D_R(0), S_C(4), S_R(0), S_R(1),         // Pitch Black: toward t0^2 f
    PS_END };
static void DkConsts(const DkLook *L, float c[8][4])
{
    const float g4 = (L->g > 4.0f ? 4.0f : L->g < 0.0f ? 0.0f : L->g) * 0.25f;
    int i;
    VgZero(c);
    c[0][0] = 0.299f * g4, c[0][1] = 0.587f * g4, c[0][2] = 0.114f * g4;
    for (i = 0; i < 4; ++i) c[1][i] = -L->th * g4;
    for (i = 0; i < 3; ++i) c[2][i] = -L->s, c[3][i] = L->e, c[4][i] = L->p;
    c[3][3] = 1.0f;
}
// the shader's float model (tests, tools\dark_mockup.py)
static void DkPixel(const DkLook *L, const float in[3], float out[3])
{
    float c[8][4], r, f;
    int i;
    DkConsts(L, c);
    r = in[0] * c[0][0] + in[1] * c[0][1] + in[2] * c[0][2];
    r = 4.0f * (r + c[1][0]);
    r = r < 0.0f ? 0.0f : r > 1.0f ? 1.0f : r;
    f = r * c[2][0] + c[3][0];
    for (i = 0; i < 3; ++i) {
        const float t = in[i] * f;
        out[i] = c[4][i] * (t * in[i]) + (1.0f - c[4][i]) * t;
    }
}

// The grade's pixel check (post.inc PpGradeCheck): four test colours drawn through the grading shader into a target of
// ours cleared to PP_PX_DST, read back, compared with PpGradePixel. PPX_SAME = the input came through (the v3.43 failure).
#define PP_PX_N   4
#define PP_PX_TOL 3                // 8-bit levels the card may round differently
#define PP_PX_DST 0xFFFF00FFu      // magenta: "nothing drawn" keeps it
static const unsigned char kPpPxIn[PP_PX_N][3] = { { 38, 38, 38 }, { 128, 128, 128 }, { 217, 217, 217 }, { 153, 77, 51 } };
enum { PPX_OK, PPX_SAME, PPX_NOTHING, PPX_OFF, PPX_N };
static const char *const kPpPxWhy[PPX_N] = { "the grade reaches the pixels",
                                             "the input came through unchanged: the grading shader did not reach the pixels",
                                             "nothing was drawn", "the pixels are not the shader's (its sim)" };
// v3.47 PX347: the sim on given source colours (the source as read back; PpPxExpect: the colours asked)
static void PpPxExpectFrom(const PpGradeLook *g, const unsigned char src[PP_PX_N][3], unsigned char ex[PP_PX_N][3])
{
    int k, i;
    for (k = 0; k < PP_PX_N; ++k) {
        float in[3], out[3];
        for (i = 0; i < 3; ++i) in[i] = (float)src[k][i] / 255.0f;
        PpGradePixel(g, in, out);
        for (i = 0; i < 3; ++i) ex[k][i] = (unsigned char)(out[i] * 255.0f + 0.5f);
    }
}
static void PpPxExpect(const PpGradeLook *g, unsigned char ex[PP_PX_N][3]) { PpPxExpectFrom(g, kPpPxIn, ex); }
// out = what was read back; *maxOff the worst |out - sim| (levels), *chg / *exChg the mean |out - in| / |sim - in|
// v3.47 PX347: in = the source the sim ran on (SAME = out is that input unchanged); PpPxVerdict: the colours asked
static int PpPxVerdictIn(const unsigned char out[PP_PX_N][3], const unsigned char ex[PP_PX_N][3], const unsigned char in[PP_PX_N][3],
                         int *maxOff, float *chg, float *exChg)
{
    int k, i, off = 0, same = 1, none = 1;
    float c = 0.0f, x = 0.0f;
    for (k = 0; k < PP_PX_N; ++k)
        for (i = 0; i < 3; ++i) {
            const int o = out[k][i], d = abs(o - (int)ex[k][i]), s = abs(o - (int)in[k][i]);
            const int dst = (int)((PP_PX_DST >> (16 - 8 * i)) & 0xFFu);
            if (d > off) off = d;
            if (s > 1) same = 0;
            if (o != dst) none = 0;
            c += (float)s, x += (float)abs((int)ex[k][i] - (int)in[k][i]);
        }
    if (maxOff) *maxOff = off;
    if (chg) *chg = c / (float)(3 * PP_PX_N);
    if (exChg) *exChg = x / (float)(3 * PP_PX_N);
    return off <= PP_PX_TOL ? PPX_OK : none ? PPX_NOTHING : same ? PPX_SAME : PPX_OFF;
}
static int PpPxVerdict(const unsigned char out[PP_PX_N][3], const unsigned char ex[PP_PX_N][3], int *maxOff, float *chg, float *exChg)
{
    return PpPxVerdictIn(out, ex, kPpPxIn, maxOff, chg, exChg);
}

// ---------------------------------------------------------------- v3.47 PX347: the pixel checks' test pattern
// USER_FEEDBACK_v346: with the first read back that worked (dgVoodoo2 2.87.6 Direct3D 11) every v3.46 pixel check
// FAILED, and every value read is the shader's own result on a half / half mix of the cell asked and the cell on its
// left (black left of the first cell): the grade within 1 level on all 12 cells logged (4 presets x 3), the shadow
// composite within 0.002 alpha on all 8 (2 Darkness values x 4; its third source cell read as empty). So the test draw
// sampled half a texel left of the texel centres there (the half pixel of KB 194's 2D canvases), and v3.44's cells, 2
// texels wide and read at their first column, straddled two cells: the check was wrong, not the shaders
// (staging/v347_feedback/w5_pxcheck/PLAN.md). Now: cells PX_CW texels wide, read at their centre (an offset of less than
// PX_MID - 1 texels still reads the cell itself); the source is read back too and the sim also runs on what it held; the
// cells' first and last columns measure the offset (logged: the backend's rule for every full-screen pass).
#define PX_CELLS 4
#define PX_CW    8                 // a cell's width (texels)
#define PX_W     (PX_CW * PX_CELLS)
#define PX_H     4
#define PX_ROW   (PX_H / 2)        // the row read
#define PX_MID   (PX_CW / 2)       // the column read inside a cell
enum { PXC_MID, PXC_FIRST, PXC_LAST, PXC_TOP, PXC_N };  // the places read in each cell of the destination
static int PxCol(int k, int at) { return PX_CW * k + (at == PXC_FIRST ? 0 : at == PXC_LAST ? PX_CW - 1 : PX_MID); }
static int PxRow(int at) { return at == PXC_TOP ? 0 : PX_ROW; }
typedef struct {
    unsigned long dst[PX_CELLS][PXC_N];  // the destination after the draw (A8R8G8B8) at each cell's places
    unsigned long src[PX_CELLS];         // the source at each cell's centre (srcOk: it could be read back)
    int srcOk;
} PxProbe;
static unsigned PxByte(unsigned long v, int shift) { return (unsigned)(v >> shift) & 0xFFu; }
// 1 = the source cell held the colour asked: every byte of mask within 1 level
static int PxSrcHeld(unsigned long asked, unsigned long got, unsigned long mask)
{
    int s;
    for (s = 0; s < 32; s += 8)
        if (((mask >> s) & 0xFFu) && abs((int)PxByte(asked, s) - (int)PxByte(got, s)) > 1) return 0;
    return 1;
}
// The test draw's sampling offset in texels (negative: left of the texel centres), from one byte (shift) of the
// destination: a cell's first column holds share sL of its left neighbour, its last column share sR of its right one
// (bilinear; on the shader's output, so about): offset = mean sR - mean sL over the neighbours at least PX_EDGE_MIN
// levels apart. *n = the edges used (0: not measurable, 0 returned).
#define PX_EDGE_MIN 16
static float PxEdgeOffset(const PxProbe *p, int shift, int *n)
{
    float sl = 0.0f, sr = 0.0f;
    int k, nl = 0, nr = 0;
    for (k = 0; k < PX_CELLS; ++k) {
        const float m = (float)PxByte(p->dst[k][PXC_MID], shift);
        if (k > 0) {
            const float d = m - (float)PxByte(p->dst[k - 1][PXC_MID], shift);
            if (fabsf(d) >= (float)PX_EDGE_MIN) {
                float s = (m - (float)PxByte(p->dst[k][PXC_FIRST], shift)) / d;
                sl += s < 0.0f ? 0.0f : s > 1.0f ? 1.0f : s, ++nl;
            }
        }
        if (k + 1 < PX_CELLS) {
            const float d = m - (float)PxByte(p->dst[k + 1][PXC_MID], shift);
            if (fabsf(d) >= (float)PX_EDGE_MIN) {
                float s = (m - (float)PxByte(p->dst[k][PXC_LAST], shift)) / d;
                sr += s < 0.0f ? 0.0f : s > 1.0f ? 1.0f : s, ++nr;
            }
        }
    }
    if (n) *n = nl + nr;
    return (nr ? sr / (float)nr : 0.0f) - (nl ? sl / (float)nl : 0.0f);
}

// ---------------------------------------------------------------- v3.45 RB345: the GPU -> CPU read back's path
// USER_FEEDBACK_v344 Q8: through GOG's d3d8 -> dgVoodoo2 2.87.6 Direct3D 11, CopyRects from a render target of ours into
// a system-memory image surface (GOG's translator: GetRenderTargetData) fails: every v3.44 pixel check and depth probe
// read nothing. The v3.43 log of 2026-11-22 21:46 (the same backend) shows screenfx.inc FxGrabClean's route 2 working
// there twice: CopyRects into a lockable render target (GOG: StretchRect), then LockRect (2560x1440, read back 9.7 /
// 11.3 ms). Under GOG's own wrapper the image surface works (RE_capture, KB 116) and the lockable target is its MSAA
// fallback. So the lockable target is tried first, the image surface next; the path that worked is tried first from
// then on; a path that failed RB_TRIES times and never worked is given up; every path given up = no read back on this
// backend for the session: one log line (RBE_OFF), the callers skip the work and stay quiet.
enum { RBP_LOCKRT, RBP_IMAGE, RBP_N };               // in the order tried
enum { RBS_OK, RBS_MAKE, RBS_COPY, RBS_LOCK, RBS_N };  // the step a try failed at
enum { RBE_NONE, RBE_FIRST, RBE_SWITCH, RBE_LOST, RBE_OFF };  // what a try's result asks to log (FIRST / OFF once a session)
#define RB_TRIES 2                                   // failures (none ever worked) before a path is given up
static const char *const kRbPathName[RBP_N] = { "a lockable render target", "a system-memory image surface" };
static const char *const kRbPathShort[RBP_N] = { "lockable render target", "image surface" };
static const char *const kRbStepName[RBS_N] = { "worked", "the surface could not be made", "the copy (CopyRects) failed",
                                                "the lock (LockRect) failed" };
typedef struct {
    unsigned ok[RBP_N], fail[RBP_N];
    int step[RBP_N];        // the last failure's step
    unsigned long hr[RBP_N];  // and its HRESULT
    int win;                // the path that worked last (-1: none yet)
    int off;                // every path given up: no read back this session
} RbState;
static void RbInit(RbState *s)
{
    memset(s, 0, sizeof *s);
    s->win = -1;
}
static int RbGivenUp(const RbState *s, int p) { return p >= 0 && p < RBP_N && !s->ok[p] && s->fail[p] >= RB_TRIES; }
// the paths to try now (the last that worked first, then the others not given up, in RBP order); 0 = none (off)
static int RbOrder(const RbState *s, int order[RBP_N])
{
    int n = 0, p;
    if (s->off) return 0;
    if (s->win >= 0 && s->win < RBP_N) order[n++] = s->win;
    for (p = 0; p < RBP_N; ++p)
        if (p != s->win && !RbGivenUp(s, p)) order[n++] = p;
    return n;
}
// one try's result (step RBS_OK = it worked); returns what to log
static int RbNote(RbState *s, int p, int step, unsigned long hr)
{
    int q, all = 1;
    if (p < 0 || p >= RBP_N || s->off) return RBE_NONE;
    if (step == RBS_OK) {
        const int was = s->win;
        ++s->ok[p];
        s->win = p;
        return was < 0 ? RBE_FIRST : was != p ? RBE_SWITCH : RBE_NONE;
    }
    ++s->fail[p];
    s->step[p] = step > RBS_OK && step < RBS_N ? step : RBS_COPY;
    s->hr[p] = hr;
    if (s->ok[p]) return RBE_LOST;  // a path that worked before failed this time (kept: tried again next time)
    for (q = 0; q < RBP_N; ++q)
        if (!RbGivenUp(s, q)) all = 0;
    if (!all) return RBE_NONE;
    s->off = 1;
    return RBE_OFF;
}
// v3.61 MERGE (w2 DF361's read-back check, the session's answer to its Q1; MERGE_BRIEF "The read-back check"): an RTX 5080
// tester's read back (dgVoodoo2 2.87.6 Direct3D 11, 3840x2160) returned zeros: the depth probe judged every room flat and
// the shadows' pixel check wrote FAILED and an ANOMALY in every room, though the GPU drew right. A pixel check now first
// clears RB_TP_N test patches of known colours into its own target and reads them back (post.inc RbTpCheck); the read
// back is trusted only when every patch comes back as cleared (each channel within RB_TP_TOL). The colours change with
// each try (a stale copy of the last check fails too); none is 0 or all ones (a zeroed or saturated copy fails), and no
// two patches share a byte in any channel (a swapped / shifted copy fails). Once a check fails, the session's read back
// is "unreliable": the pixel checks are not run (one log line, no ANOMALY) and the depth probe does not probe (DF361).
#define RB_TP_N 4
#define RB_TP_TOL 2   // levels per channel (a Clear of an A8R8G8B8 target is exact; a converting copy may round)
static unsigned long RbTpColour(int k, int tries)
{
    static const unsigned long kC[2][RB_TP_N] = { { 0xC03070B0ul, 0x80C02050ul, 0x4010E090ul, 0xE0A05010ul },
                                                  { 0x60E09030ul, 0xA01050D0ul, 0xD070B020ul, 0x2020C0A0ul } };
    return k >= 0 && k < RB_TP_N ? kC[tries & 1][k] : 0ul;
}
// 1 = every patch read back as cleared (read[k]: the patch's centre texel, A8R8G8B8)
static int RbTpOk(const unsigned long read[RB_TP_N], int tries)
{
    int k, s;
    for (k = 0; k < RB_TP_N; ++k) {
        const unsigned long want = RbTpColour(k, tries);
        for (s = 0; s < 32; s += 8) {
            const int a = (int)((read[k] >> s) & 0xFFul), b = (int)((want >> s) & 0xFFul);
            if (a - b > RB_TP_TOL || b - a > RB_TP_TOL) return 0;
        }
    }
    return 1;
}
#endif
