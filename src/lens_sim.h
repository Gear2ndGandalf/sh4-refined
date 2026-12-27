// lens_sim.h - v3.93 LENS: the Lens Effect (Effects > Film Grain > Lens Effect, Lens Strength): the contract between the host (lens.inc)
// and its effects (Rain in rain.inc; lens_frost.inc, lens_breath.inc, lens_cracks.inc), and the host's pure parts: the rows' words, what
// the player does (health, running), the preview's slow demo, and the reading of the old Grain Type Rain. No Windows, no game address;
// test\lens_fx_sim_test.c.
#ifndef LENS_SIM_H
#define LENS_SIM_H
#include <math.h>
#include <string.h>

// ---- the contract (staging\v393in\briefs\BRIEF_BUILD.md; the effect units code against it as written)
enum { LENS_OFF, LENS_RAIN, LENS_FROST, LENS_BREATH, LENS_CRACKS, LENS_N };  // [ScreenEffects] LensEffect, in the row's order
typedef struct {
    float dt;        // seconds since this state's last frame, 0 .. 0.1 (0 while the game is paused)
    float secs;      // running play time in seconds of this state
    float hurt;      // 0 = full health .. 1 = near death (smoothed by the host, about 0.5 s)
    float run;       // 0 = standing or walking .. 1 = running (smoothed by the host, about 0.5 s)
    float strength;  // 0.6 Low, 1.0 Medium, 1.4 High
    int   filter;    // FXF_* now shown (0 = none)
    int   preview;   // 1 = the Options page's demo: own state, the host drives hurt / run / dt as a slow demo
    float w, h, unit;// screen size in px; unit = px per 720-line px
} LensDrive;
typedef struct {     // one per effect, a static const table row in the effect's .inc
    int  (*ready)(void *dev);                          // textures there? builds them on first use; 0 = do not draw
    void (*reset)(int preview);                        // new room / just switched on: start empty
    void (*step)(const LensDrive *d);                  // advance (fixed 1/120 s steps inside)
    void (*draw)(void *dev, const LensDrive *d);       // under the filter, inside FxSave / FxRestore
    void (*over)(void *dev, const LensDrive *d);       // after the filter, Thermal only; NULL = nothing
} LensFx;

// ---- the rows' words
enum { LENSS_LOW, LENSS_NORMAL, LENSS_HIGH, LENSS_N };  // [ScreenEffects] LensStrength (LENSS_NORMAL is the step shown as Medium)
static const char *const kLensName[LENS_N] = { "Off", "Rain", "Frost", "Breath", "Cracks" };
static const char *const kLensStrName[LENSS_N] = { "Low", "Medium", "High" };
#define LENS_STR_WAS "Normal"   // v3.93.1 NAMES: v3.93.0's word for Medium: read in an ini, a preset or a pack, never written
static const float kLensStrength[LENSS_N] = { 0.6f, 1.0f, 1.4f };
#define LENS_DT_MAX 0.1f

static float LensSmooth(float e0, float e1, float x)
{
    const float t = (x - e0) / (e1 - e0), c = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    return c * c * (3.0f - 2.0f * c);
}
static int LensSame(const char *a, const char *b)  // case ignored (ASCII)
{
    for (; *a && *b; ++a, ++b) {
        const int x = *a >= 'A' && *a <= 'Z' ? *a + 32 : *a, y = *b >= 'A' && *b <= 'Z' ? *b + 32 : *b;
        if (x != y) return 0;
    }
    return *a == *b;
}
// Rain was a Grain Type up to v3.91.3 and as strong as the grain: Lens Strength from the word of Noise Strength
static int LensStrFromNoise(const char *noise)
{
    if (!noise) return LENSS_NORMAL;
    if (LensSame(noise, "Low")) return LENSS_LOW;
    return LensSame(noise, "High") || LensSame(noise, "Very High") || LensSame(noise, "Ultra") ? LENSS_HIGH : LENSS_NORMAL;
}

// ---- what the player does. The place and the health come from the player's slot in the game (lens.inc LensPlayer), so it is the same for
// Henry, Playable Eileen and any later being. The game walks at 175 and runs at 663 units a second (noclip_sim.h); its place moves at the
// game's rate, not the picture's: the speed is taken over windows of LENS_WIN_S.
#define LENS_WIN_S   0.1f
#define LENS_RUN_V0  260.0f    // not running below this ...
#define LENS_RUN_V1  480.0f    // ... running from here
#define LENS_JUMP_V  3000.0f   // faster than No Clip flies: put somewhere else, not run
#define LENS_TAU_S   0.17f     // 95 % there after half a second
#define LENS_HURT_END 0.9f     // near death = nine tenths of the health gone
typedef struct { float x, z, path, t, target, run, hurt; int have; } LensFeel;
static float LensHurtOf(float hp, float mx)
{
    float k;
    if (!(mx > 0.0f) || !(hp == hp)) return 0.0f;  // (nothing read: healthy)
    k = (1.0f - hp / mx) / LENS_HURT_END;
    return k > 1.0f ? 1.0f : k > 0.0f ? k : 0.0f;
}
static void LensFeelReset(LensFeel *f) { memset(f, 0, sizeof *f); }
static void LensFeelStep(LensFeel *f, float x, float z, float hp, float mx, float dt)
{
    const float hurt = LensHurtOf(hp, mx);
    float dx, dz, d, k;
    if (!(fabsf(x) < 1e7f && fabsf(z) < 1e7f)) x = f->x, z = f->z;  // (also not a number)
    if (!f->have) {
        LensFeelReset(f);
        f->x = x, f->z = z, f->hurt = hurt, f->have = 1;  // the first look: the health as it is
        return;
    }
    if (!(dt > 0.0f)) { f->x = x, f->z = z; return; }  // the world stands
    dx = x - f->x, dz = z - f->z, d = sqrtf(dx * dx + dz * dz);
    f->x = x, f->z = z;
    if (d > LENS_JUMP_V * (dt > 1.0f / 30.0f ? dt : 1.0f / 30.0f)) f->path = f->t = 0.0f;  // a jump: this window does not count
    else {
        f->path += d, f->t += dt;
        if (f->t >= LENS_WIN_S - 1e-4f) f->target = LensSmooth(LENS_RUN_V0, LENS_RUN_V1, f->path / f->t), f->path = f->t = 0.0f;
    }
    k = 1.0f - expf(-dt / LENS_TAU_S);
    f->run += (f->target - f->run) * k, f->hurt += (hurt - f->hurt) * k;
}

// ---- the preview's slow demo (a loop of LENS_DEMO_S seconds): what the effect answers to, without a player. Returns how much faster than
// the clock the effect lives there (Frost needs 20 s to grow)
#define LENS_DEMO_S 16.0f
static float LensDemo(int kind, float t, float *hurt, float *run)
{
    t = fmodf(t, LENS_DEMO_S);
    if (!(t >= 0.0f)) t = 0.0f;
    *hurt = *run = 0.0f;
    switch (kind) {
    case LENS_FROST:   // it grows for 13 s (x 2.5), then somebody runs
        *run = LensSmooth(13.0f, 13.5f, t) * (1.0f - LensSmooth(15.5f, 16.0f, t));
        return 2.5f;
    case LENS_BREATH:  // half calm, half hurt
        *hurt = LensSmooth(7.5f, 8.5f, t) * (1.0f - LensSmooth(15.0f, 16.0f, t));
        break;
    case LENS_CRACKS:  // hurt more and more, then healed
        *hurt = LensSmooth(0.0f, 6.0f, t) * (1.0f - LensSmooth(11.0f, 13.0f, t));
        break;
    }
    return 1.0f;
}
#endif
