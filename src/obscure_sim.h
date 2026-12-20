// obscure_sim.h - v3.83 OV (+ v3.84 OB: Seen in Visions, at the end): Gameplay > Enemies > Obscure Victims, the pure part (obscure.inc does the game reads; test\obscure_sim_test.c).
// The hide decision for one draw: hidden only while the row is On, in play or the pause (phase 0xFD5C20 == 0 / 2; a cut-scene
// draws them as the game does), for a victim type 0x0B..0x0F (veil_sim.h LvVeiledType: victims, Cynthia, Jasper, Andrew,
// Richard; not Walter 0x10, not the Patient 0x11 that shares Richard's code) that is either an enemy actor ghost (ThermClassify
// class 2, GVK_ACTOR, its work's own type agrees) or the arriving placeholder (task update 0x486030, same rule as the veil).
// Anything unknown (a faulted read: phase < 0) shows the ghost: the game's own draw is the fail-closed answer.
#ifndef OBSCURE_SIM_H
#define OBSCURE_SIM_H

#define OB_PH_FAULT (-1)   // the phase could not be read

// The ini word (Off / On, also 0 / 1, No / Yes, case-insensitive): 1 = On, 0 = Off; *known = 0 for an empty or unknown word (Off)
static int ObIeq(const char *a, const char *b)  // ASCII case-insensitive equality
{
    for (;; ++a, ++b) {
        const char x = (char)(*a >= 'A' && *a <= 'Z' ? *a + 32 : *a), y = (char)(*b >= 'A' && *b <= 'Z' ? *b + 32 : *b);
        if (x != y) return 0;
        if (!x) return 1;
    }
}
static int ObOfText(const char *s, int *known)
{
    static const char *const kOff[] = { "Off", "0", "No" }, *const kOn[] = { "On", "1", "Yes" };
    int i;
    if (known) *known = 0;
    if (!s || !s[0]) return 0;
    for (i = 0; i < 3; ++i) {
        if (ObIeq(s, kOff[i])) { if (known) *known = 1; return 0; }
        if (ObIeq(s, kOn[i])) { if (known) *known = 1; return 1; }
    }
    return 0;
}

static int ObVictimType(int type) { return type >= 0x0B && type <= 0x0F; }

// on: the row; phase: *(int *)0xFD5C20 (OB_PH_FAULT = unread); type: task+0x414; workTypeOk: the work's +0x20 short == type
// (a valid work pointer); cls / actor: ThermClassify's class and kind == GVK_ACTOR; placeholder: task+0x404 == 0x486030.
// 1 = skip this draw (and every cue of it).
static int ObHideDecide(int on, int phase, int type, int workTypeOk, int cls, int actor, int placeholder)
{
    if (!on) return 0;
    if (phase != 0 && phase != 2) return 0;  // a cut-scene / event / unread phase: the game's draw
    if (!ObVictimType(type) || !workTypeOk) return 0;
    if (placeholder) return 1;
    return cls == 2 && actor;
}

// ---- v3.84 OB: Gameplay > Enemies > Seen in Visions ([Gameplay] ObscureReveal Hidden / Shown / Ghostly, default Shown).
// What an obscured victim (ObHideDecide = 1) looks like while a view that reveals is active:
//   a view is active = the Otherworld Lens is alive (veil_draw.inc VeOn: the Screen Effects row On, its pass working) or
//   Spirit Vision is the filter (by the Filter row or the Spirit Key; its edge shaders working).
//   Hidden  = v3.83: unseen whatever the view.
//   Shown   = the victim is not obscured at all (OBS_SHOW): every part as with Obscure Off, so the Lens' own v3.81 veil then
//             decides (unseen beyond 1100 units, revealed nearer, 1300 to lose it again: the veil's hysteresis and fades).
//   Ghostly = OBS_GHOST: the body only, see-through at about 30 % (0x45C880, the veil's draw) times the veil's eased level
//             when the Lens is alive; glow and aura at 35 %; shadow, health bar, bone trail and Jasper's fire hidden; the
//             Lens reacts. If the see-through draw is not stock (or faulted), Ghostly is Hidden.
//   Filters: Spirit Vision reveals by itself. Night Vision, Night Mono, Infrared Film, Memo Sketch and every other filter
//   reveal nothing by themselves (only the Lens does). Thermal Vision: Hidden and Ghostly stay unseen (ghosts are cold, no
//   Lens reaction); Shown with the Lens = as Obscure Off (Thermal's own rule then hides class-2 ghosts).
enum { OBR_HIDDEN, OBR_SHOWN, OBR_GHOSTLY, OBR_N };
#define OBR_DEFAULT OBR_SHOWN
enum { OBS_SHOW, OBS_HIDE, OBS_GHOST };             // one victim draw: as the game (and the veil) / unseen / faint
enum { OBF_PLAIN, OBF_NIGHT, OBF_THERMAL, OBF_SPIRIT };  // the filter's class for this rule
// screenfx.inc's filter numbers (obscure.inc asserts them): FXF_NV 5, FXF_NVMONO 6, FXF_THERMAL 7, FXF_GHOST 8, FXF_IRFILM 11,
// FXF_SKETCH 13
#define OB_FXF_NV 5
#define OB_FXF_NVMONO 6
#define OB_FXF_THERMAL 7
#define OB_FXF_GHOST 8
#define OB_FXF_IRFILM 11
#define OB_FXF_SKETCH 13
#define OB_GHOST_A 0.30f    // Ghostly: the body's level (1 - the see-through amount)
#define OB_BREATH 0.10f     // a slow breath of +-10 % of it ...
#define OB_BREATH_S 6.0f    // ... over 6 s (no pulsing)
#define OB_FX_K 0.35f       // Ghostly: the glow's and the vein aura's level

// the ini word (Hidden / Shown / Ghostly, also 0 / 1 / 2, case-insensitive); *known = 0 for an empty or unknown word (the default)
static int ObRevealOfText(const char *s, int *known)
{
    static const char *const kW[OBR_N][2] = { { "Hidden", "0" }, { "Shown", "1" }, { "Ghostly", "2" } };
    int i;
    if (known) *known = 0;
    if (!s || !s[0]) return OBR_DEFAULT;
    for (i = 0; i < OBR_N; ++i)
        if (ObIeq(s, kW[i][0]) || ObIeq(s, kW[i][1])) { if (known) *known = 1; return i; }
    return OBR_DEFAULT;
}
// f: screenfx.inc's filter (FXF_NONE when Screen Effects are off); spiritOk: Spirit Vision's shaders work (GvEdgesOk, hooks)
static int ObFilterClass(int f, int spiritOk)
{
    if (f == OB_FXF_GHOST) return spiritOk ? OBF_SPIRIT : OBF_PLAIN;
    if (f == OB_FXF_THERMAL) return OBF_THERMAL;
    if (f == OB_FXF_NV || f == OB_FXF_NVMONO || f == OB_FXF_IRFILM || f == OB_FXF_SKETCH) return OBF_NIGHT;
    return OBF_PLAIN;
}
// hide: ObHideDecide's answer for this draw; reveal: the row (OBR_*); lens: the Otherworld Lens is alive; fcls: OBF_*;
// ghostOk: 0x45C880 is stock and has not faulted. -> OBS_*
static int ObStateDecide(int hide, int reveal, int lens, int fcls, int ghostOk)
{
    if (!hide) return OBS_SHOW;
    if (reveal != OBR_SHOWN && reveal != OBR_GHOSTLY) return OBS_HIDE;
    if (!lens && fcls != OBF_SPIRIT) return OBS_HIDE;  // no view that reveals
    if (fcls == OBF_THERMAL) return reveal == OBR_SHOWN ? OBS_SHOW : OBS_HIDE;  // ghosts are cold: no faint shape
    if (reveal == OBR_SHOWN) return OBS_SHOW;
    return ghostOk ? OBS_GHOST : OBS_HIDE;  // fail closed
}
// the parts of one victim in a state: OBV_GAME = as with Obscure Off (the veil / Thermal still apply), OBV_FAINT = Ghostly's
// faint level (body ~30 %, glow / aura 35 %; for the Lens: it reacts as with Obscure Off), OBV_HIDDEN = unseen
enum { OBP_BODY, OBP_SHADOW, OBP_FX, OBP_FIRE, OBP_BAR, OBP_TRAIL, OBP_LENS, OBP_N };
enum { OBV_HIDDEN, OBV_GAME, OBV_FAINT };
static int ObPart(int state, int part)
{
    if (state == OBS_SHOW) return OBV_GAME;
    if (state != OBS_GHOST) return OBV_HIDDEN;
    if (part == OBP_BODY || part == OBP_FX) return OBV_FAINT;
    if (part == OBP_LENS) return OBV_GAME;
    return OBV_HIDDEN;
}
// the glow / aura factor of a state (veilK: the veil's level for this ghost, 1 without the Lens)
static float ObFxK(int state, float veilK)
{
    const float v = !(veilK > 0.0f) ? 0.0f : veilK > 1.0f ? 1.0f : veilK;
    return state == OBS_SHOW ? v : state == OBS_GHOST ? OB_FX_K * v : 0.0f;
}
// Ghostly's body level: OB_GHOST_A x the veil's eased level (1 without the Lens) x the breath; t in s. 0 .. 0.33
static float ObGhostK(float veilK, double t)
{
    const float v = !(veilK > 0.0f) ? 0.0f : veilK > 1.0f ? 1.0f : veilK;
    double ph;
    float b;
    if (!(t >= 0.0) || t > 1.0e9) t = 0.0;
    ph = t / OB_BREATH_S;
    ph -= (double)(long long)ph;  // 0..1 (no libm sin needed for a breath: a triangle smoothed by 3x^2 - 2x^3)
    {
        const float x = (float)(ph < 0.5 ? ph * 2.0 : 2.0 - ph * 2.0);  // 0 -> 1 -> 0
        const float s = x * x * (3.0f - 2.0f * x);
        b = 1.0f + OB_BREATH * (2.0f * s - 1.0f);  // 0.9 .. 1.1
    }
    return OB_GHOST_A * v * b;
}

#endif
