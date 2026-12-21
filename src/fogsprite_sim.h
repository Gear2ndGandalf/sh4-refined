// fogsprite_sim.h: v3.84.1 SHINE. What the distance fog leaves of a sprite drawn AFTER it (items.inc Item Shine, the scene
// pass's Death Presence / After Shock / Echo sprites and ribbons, Fade In's vortex): pure math, no device, no game memory, so
// test\fogsprite_sim_test.c checks it. fog.inc wraps these with this frame's curve (FogFrameAlphaAt, FogFrameTop):
//   FogSpriteFactor(w) = FogShineFactorA(a(w), top)  (Item Shine: (1 - a(w)) x FogShineMute(top), the user's "ALWAYS")
//   FogSceneFactor(w)  = FogSceneFactorA(a(w))       (the sprites that wrap the player: no top term, they stay readable)
// Both are exactly 1.0f when no fog drew this frame (a = 0 and top = 0: Fog Off, Memo Sketch, a gate that is off), so every
// effect then draws exactly as v3.84.0.
#ifndef FOGSPRITE_SIM_H
#define FOGSPRITE_SIM_H

// FOG_SHINE_MUTE (fix round 1, Codex p1 R3): Item Shine ONLY, never the other sprites. A deliberate, NON-PHYSICAL rule, kept apart
// from the fog's transmittance 1 - a(w): the user asked that the fog cover item sparkles ALWAYS, also near ones, so a star at any
// depth is muted by x (1 - FOG_SHINE_MUTE x top), top = this frame's fog ceiling x k (0 when no fog drew: no mute). Checked by
// test\fogsprite_sim_test.c: no fog -> exactly 1; a near sparkle at Thick x Closest 0.28 .. 0.50; at Low x Low >= 0.80 (Simple
// and Complex); far Thick below FOG_SPR_SKIP. Fix round 1b: 0.6 -> 0.53 (0.55 leaves Complex Low x Low at 0.795: its ceiling
// 0.325 and veil 0.0325 need a mute <= 0.534 for 0.80).
#define FOG_SHINE_MUTE  0.53f
#define FOG_SPR_SKIP    0.03f  // Item Shine: below this factor the star is not drawn at all
#define FOG_SPR_MINSIZE 0.35f  // Item Shine: the star's size at factor 0 (a small soft dot), 1 at factor 1
#define FOG_SPR_RAY_F   0.5f   // Item Shine: below this factor the sharp star layer fades out faster than the soft glow

// The view depth of world point p through a world -> GS matrix M (0x55BF50's, row vector p x M): the w the fog's curve is
// built on. dof.inc DofXform / screenfx.inc GvXform compute the same column; DofPlayer's *w (the fog's pw) is this for her feet.
static float FogViewW(const float M[16], const float p[3])
{
    return p[0] * M[3] + p[1] * M[7] + p[2] * M[11] + M[15];
}

static float FogSprSat(float x)
{
    return x > 0.0f ? (x < 1.0f ? x : 1.0f) : 0.0f;  // (NaN -> 0)
}

// Item Shine's mute (FOG_SHINE_MUTE above): 1 - 0.6 x top; exactly 1 when no fog drew (top 0)
static float FogShineMute(float top)
{
    if (!(top > 0.0f)) return 1.0f;
    return 1.0f - FOG_SHINE_MUTE * FogSprSat(top);
}

// Item Shine: the fog's transmittance at its depth (1 - a(w)) x its own mute; exactly 1 when no fog drew (a and top both 0)
static float FogShineFactorA(float a, float top)
{
    if (!(a > 0.0f) && !(top > 0.0f)) return 1.0f;
    return FogSprSat((1.0f - FogSprSat(a)) * FogShineMute(top));
}

// the scene sprites round the player: 1 - a(w); exactly 1 when no fog drew
static float FogSceneFactorA(float a)
{
    if (!(a > 0.0f)) return 1.0f;
    return 1.0f - FogSprSat(a);
}

// Item Shine's size scale for factor f: 0.35 at 0 .. 1 at 1 (exactly 1 at f = 1)
static float FogShineSize(float f)
{
    if (!(f < 1.0f)) return 1.0f;
    return FOG_SPR_MINSIZE + (1.0f - FOG_SPR_MINSIZE) * FogSprSat(f);
}

// Item Shine's star layer (the long thin rays): its extra weight for factor f, 1 from FOG_SPR_RAY_F up, down to 0 at f = 0, so
// in thick fog what is left is the soft round glow, never a sharp star (exactly 1 at f = 1)
static float FogShineRay(float f)
{
    if (!(f < FOG_SPR_RAY_F)) return 1.0f;
    return FogSprSat(f / FOG_SPR_RAY_F);
}

// Fix round 2 (Codex p2 P2-1): the exported curve (fog.inc g_fogCrv) is read only in the frame it was published in. fog.inc
// stamps it with g_fxFrame when FogFrame publishes it (just before FogDraw: the wisps inside FogDraw read it), clears it (on 0,
// stamp FOG_CRV_NONE) at the very entry of the frame hook (dof.inc DofFrameC, before any early return), when FogDraw fails or
// draws nothing, and in the fault path (FogFail). A frame whose hook did not run (or ran but returned early) keeps an old stamp
// or none, so the sprites drawn later in it (Item Shine, the scene pass at 0x4EFBFD, FxPass's overlay frame) see "no fog" (factor
// exactly 1), never a curve from an earlier frame. g_fxFrame is never -1 (screenfx.inc FX-003).
#define FOG_CRV_NONE (-1L)
static int FogCrvLive(int on, long stamp, long now)
{
    return on && stamp != FOG_CRV_NONE && stamp == now;
}

#endif
