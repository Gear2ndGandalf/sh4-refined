// v3.59 CT359: the pure rules of omnilatch.inc (the control-direction latch's release, the Shoulder camera's ignored
// look-rate trigger, Lock-On Walk's step gate). No game memory, no Windows calls: test\omnilatch_sim_test.c
// (test\build_omnilatch_test.cmd). Plan: staging/v359_feedback/w9_controls/PLAN.md.
//
// The game's control-direction latch 0x502040 (CameraControlDirectionTimer, called once a frame at 0x502794) keeps the
// player's control frame on the old camera after a room start (1.6 s), a drawn-camera jump (row dots < 0.71: 1.8 s) or a
// fast turn of the stock rig ((|look rate| - pi/2) x 0.716 s, at most 1.8 s), blends it toward the camera in its last
// second, and lets go early only when the stick moved more than 0.7 (vector distance) from where it was at the latch.
// The 8-way stick moves 0.77 at every 45-degree step; an analog stick (Omni-Directional Movement On) turns smoothly and
// rarely gets that far, so the latch holds its full time and the blend turns the player without any input.
#ifndef OMNILATCH_SIM_H
#define OMNILATCH_SIM_H

#include <math.h>
#include <string.h>

#define LT_PI 3.14159265f
#define LT_HALF_PI 1.57079633f
#define LT_RATE_K 0.71619719f      // the game's (rate - pi/2) x this (0x5BF7C0)
#define LT_RATE_MAX 1.8f           // its clamp (0x5B7EB4)
#define LT_COS_DEF 0.96592583f     // cos 15 degrees: Refined's release angle
#define LT_MIN_PUSH 0.25f          // a stick vector shorter than this counts as centred (Omni writes 0 or >= 0.6; 8-way ~1)
#define LT_JUMP_DOT 0.71f          // the game's drawn-camera jump test (0x5BF7C4)

// [Input] OmniLatch: 0 = the game's own latch (the episodes are still logged), 1 = Refined's release rule (default)
enum { LT_STOCK, LT_REFINED, LT_MODES };
static const char *const kLtModeName[LT_MODES] = { "0", "1" };

// The text of an ini value, trimmed (spaces, tabs, line ends) and in lower case, into w (at most n - 1 characters).
// Returns its length, or -1 when it is longer.
static int LtWord(const char *s, char *w, int n)
{
    int len, i;
    if (!s) s = "";
    while (*s == ' ' || *s == '\t') ++s;
    for (len = 0; s[len]; ++len) {}
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' || s[len - 1] == '\r' || s[len - 1] == '\n')) --len;
    if (len >= n) return -1;
    for (i = 0; i < len; ++i) w[i] = s[i] >= 'A' && s[i] <= 'Z' ? (char)(s[i] + 32) : s[i];
    w[len] = 0;
    return len;
}
// [Input] OmniLatch: "0" / "Off" / "Stock" = 0, "1" / "On" = 1 (any case, spaces around it), empty = 1; anything else = 1
// with *known = 0 (the caller logs it once).
static int LtParse(const char *s, int *known)
{
    char w[8];
    const int n = LtWord(s, w, (int)sizeof w);
    if (known) *known = 1;
    if (n == 0) return LT_REFINED;
    if (n > 0 && (!strcmp(w, "0") || !strcmp(w, "off") || !strcmp(w, "stock"))) return LT_STOCK;
    if (n > 0 && (!strcmp(w, "1") || !strcmp(w, "on"))) return LT_REFINED;
    if (known) *known = 0;
    return LT_REFINED;
}

// Refined's rule acts with Omni-Directional Movement On, or while an over-the-shoulder camera draws the view.
static int LtActive(int mode, int omniOn, int otsView) { return mode == LT_REFINED && (omniOn || otsView); }

// Why a running latch is let go (Refined's rule, on top of the game's 0.7): the stick's angle moved more than the release
// angle (cosMax = its cosine) from the latched one, the stick was centred at the latch and is pushed now, or it was
// pushed and is centred now. lx, ly = the stick at the latch (gCamWorld.stickX / Y), cx, cy = now (the same getters
// 0x530610 / 0x530630). A NaN anywhere holds (the game's own rule decides).
enum { LTR_HOLD, LTR_ANGLE, LTR_PUSHED, LTR_LETGO, LTR_N };
static int LtRelease(float lx, float ly, float cx, float cy, float minLen, float cosMax)
{
    const float l2 = lx * lx + ly * ly, c2 = cx * cx + cy * cy, m2 = minLen * minLen;
    int lp, cp;
    if (!(l2 == l2) || !(c2 == c2) || !(cosMax == cosMax)) return LTR_HOLD;
    lp = l2 >= m2;
    cp = c2 >= m2;
    if (!lp && !cp) return LTR_HOLD;
    if (!lp) return LTR_PUSHED;
    if (!cp) return LTR_LETGO;
    return lx * cx + ly * cy < cosMax * sqrtf(l2 * c2) ? LTR_ANGLE : LTR_HOLD;
}
// The angle between two stick vectors in degrees (0 when either is centred or not finite).
static float LtStickDeg(float lx, float ly, float cx, float cy)
{
    const float l = sqrtf(lx * lx + ly * ly), c = sqrtf(cx * cx + cy * cy);
    float d;
    if (!(l > 1e-6f) || !(c > 1e-6f)) return 0.0f;
    d = (lx * cx + ly * cy) / (l * c);
    if (!(d == d)) return 0.0f;
    d = d > 1.0f ? 1.0f : d < -1.0f ? -1.0f : d;
    return acosf(d) * (180.0f / LT_PI);
}
// The game's stick distance (its 0.7 rule) between the latched and the current stick.
static float LtStickDist(float lx, float ly, float cx, float cy)
{
    const float dx = cx - lx, dy = cy - ly;
    return sqrtf(dx * dx + dy * dy);
}

// The seconds the stock rig's look rate (rad/s, its length) would hold the latch: (rate - pi/2) x 0.716, 0 .. 1.8.
static float LtRateHold(float rate)
{
    float t;
    if (!(rate == rate)) return 0.0f;
    t = (rate - LT_HALF_PI) * LT_RATE_K;
    return t < 0.0f ? 0.0f : t > LT_RATE_MAX ? LT_RATE_MAX : t;
}
// The latch's trigger this frame, as 0x502040 decides it before the release test: a room start / cut (cut != 0), a
// drawn-camera jump (any row dot < 0.71), the rig's look rate raising the timer (hold > the decremented timer), or none.
enum { LTT_NONE, LTT_CUT, LTT_JUMP, LTT_RATE, LTT_N };
static int LtTrigger(int cut, float dot0, float dot1, float dot2, float hold, float timerLeft)
{
    if (cut) return LTT_CUT;
    if (dot0 < LT_JUMP_DOT || dot1 < LT_JUMP_DOT || dot2 < LT_JUMP_DOT) return LTT_JUMP;  // (NaN dots: not a jump, as the game's jnp)
    return hold > timerLeft ? LTT_RATE : LTT_NONE;
}
// The timer after the game's decrement and clamp: max(timer - dt, 0).
static float LtTimerLeft(float timer, float dt)
{
    const float t = timer - dt;
    return t < 0.0f || !(t == t) ? 0.0f : t;
}

// Wrap an angle into -pi .. pi.
static float LtWrapAngle(float a)
{
    if (!(a == a) || a > 1e6f || a < -1e6f) return 0.0f;
    while (a > LT_PI) a -= 2.0f * LT_PI;
    while (a < -LT_PI) a += 2.0f * LT_PI;
    return a;
}
// The yaw of the drawn camera's flattened forward as 0x502040's untimed branch builds it from the matrix rows
// (row 1 = up, row 2 = forward; k = 1 - m21^2; f = k row2 - m21 row1), atan2(x, z) as PlayerControlDirSet. 0 when flat.
static float LtCamYaw(const float *m)
{
    const float k = 1.0f - m[9] * m[9], u = -m[9];
    const float x = k * m[8] + u * m[4], z = k * m[10] + u * m[6];
    if (!(x * x + z * z > 1e-12f)) return 0.0f;
    return atan2f(x, z);
}

// ---------------------------------------------------------------- Lock-On Walk (the ready stance's step gate)
// In the ready stance (player mode 2: the weapon raised, locked on or not) the game moves the player only while the
// per-frame move amount (flags+0 = push x control length x dt x 30) passes 0.9 (0x53462E, the step 0x534620; the same
// gate picks the step clip at 0x53CA17). Playable Eileen points both at 0.9 x 30 / rate. So an analog push below about
// 0.9, a latch blend (control length < 1) or 60+ fps without Playable Eileen gives no step. [Gameplay] LockOnWalk On:
// any push steps: the amount is raised to what a full push gives (the gate's own full value) for this frame.
// rate = the game's tick rate ([0x5D5248]); stockGate = the gate reads 0.9: then 1.0 (the 30 Hz full push, above 0.9 at
// every rate); else 30 / rate (the gate is 0.9 x that: Playable Eileen's, or v3.96.0 GATES ours, stepgates.inc).
static int LwGateIs30(float step, float clip) { return step == 0.9f || clip == 0.9f; }  // v3.96.0 GATES: what 0x534630 / 0x53CA19 read
static float LwFull(int rate, int stockGate)
{
    if (rate < 30 || rate > 1000) rate = 30;
    return stockGate ? 1.0f : 30.0f / (float)rate;
}
// The amount to use: raised to full when on, in the ready stance, third person, pushed and below full; else unchanged.
static float LwForward(int on, int mode, int thirdPerson, float fwd, float full)
{
    if (!on || mode != 2 || !thirdPerson || !(fwd > 0.0f) || !(full > 0.0f)) return fwd;
    return fwd < full ? full : fwd;
}
// The step's length scale: the game's own 9.1 per call (its operand stock) was tuned for 30 calls a second, so at a
// higher rate the step is scaled by 30 / rate; Playable Eileen's operand already holds its rate factor (1).
// v3.63.2 LW363: and so does the game's own operand at 60 / 120 / 180: the frame-rate table (fps_tail_table.h, the
// "player" row) rewrites the float 0x5C5BF4 itself to 4.55 / 2.275 / 1.5167. v3.63.1 scaled that value by 30 / rate a
// second time, on the raised frames only (a push below full); a full push's frame (not raised) kept the table's step.
// Henry with Playable Eileen loaded and Off (its rate gates stay, its step operand goes back to 0x5C5BF4): an analog
// stick near full flipped frame by frame between 68 and 273 u/s at 120 Hz (the jitter; Eileen's own operand gave 1).
// stepNow = the float the game's operand reads now: the scale applies only while it is still the 30 Hz 9.1 (a rate
// outside the table, or its site not stock); any other value already holds the rate (1).
#define LW_STEP_30_BITS 0x41119999u  // 0x5C5BF4 in the stock exe: 99 99 11 41 = 9.0999994f, u a call at 30 Hz
static int LwStepIs30(float stepNow)
{
    unsigned int b;
    memcpy(&b, &stepNow, sizeof b);
    return b == LW_STEP_30_BITS;
}
static float LwStepScale(int rate, int stockStep, float stepNow)  // v3.63.2 LW363: + stepNow
{
    if (!stockStep || rate <= 30 || rate > 1000) return 1.0f;
    if (!LwStepIs30(stepNow)) return 1.0f;  // v3.63.2 LW363: the table already holds this rate's step: no second scale
    return 30.0f / (float)rate;
}
enum { LW_OFF, LW_ON, LW_MODES };
static const char *const kLwName[LW_MODES] = { "Off", "On" };
// [Gameplay] LockOnWalk: "Off" / "0" = Off, "On" / "1" = On (any case, spaces around it), empty = On (the default);
// anything else = On with *known = 0.
static int LwParse(const char *s, int *known)
{
    char w[8];
    const int n = LtWord(s, w, (int)sizeof w);
    if (known) *known = 1;
    if (n == 0) return LW_ON;
    if (n > 0 && (!strcmp(w, "0") || !strcmp(w, "off"))) return LW_OFF;
    if (n > 0 && (!strcmp(w, "1") || !strcmp(w, "on"))) return LW_ON;
    if (known) *known = 0;
    return LW_ON;
}

// ---------------------------------------------------------------- v3.60 CT360: Lock-On Walk while attacking
// (staging/v360_feedback/w8_controls/PLAN.md; the user: "go ahead and make walking while attacking possible in this
// setting"). The player update 0x534AE0 moves the player only in modes 0 and 2; an attack (mode 3) takes the copy
// want = pos at 0x534C2A. With Lock-On Walk On, a light swing or a shot walks: the ready-stance step 0x534620 moves the
// body, and the game's own upper / lower mix (0x52E470: a lower variant 7..10 = the step's legs-only clip, slots 20..23,
// as layer 1 under the state's clip, the clip time carried) walks the legs under the attack. Charged swings, stomps,
// dodges and any frame the attack moves the body itself (flags+0x20) keep their own motion.

// [Gameplay] LockOnWalkAttacks (hidden): "0" / "Off" = v3.59's Lock-On Walk only, "1" / "On" = with the attacks (default);
// empty = 1; anything else = 1 with *known = 0.
static int LwaParse(const char *s, int *known)
{
    char w[8];
    const int n = LtWord(s, w, (int)sizeof w);
    if (known) *known = 1;
    if (n == 0) return 1;
    if (n > 0 && (!strcmp(w, "0") || !strcmp(w, "off"))) return 0;
    if (n > 0 && (!strcmp(w, "1") || !strcmp(w, "on"))) return 1;
    if (known) *known = 0;
    return 1;
}

#define LWA_REL_S 0.1f        // the stick let go this long: the attack's own legs again
#define LWA_HOLD_S 0.12f      // at most one legs change in this time (each is the state's crossfade, 0.1 - 0.15 s)
#define LWA_OWN_S 0.1f        // the attack moved the body this long: its own motion for the rest of it
#define LWA_PUSH_EPS 0.01f    // a push vector longer than this (units per frame) is the attack's own motion
#define LWA_PLAY_MAX 1.5f     // the walk follows the clip's playback rate up to this
#define LWA_PLAY_MIN 0.05f    // below this (a hit stop's freeze) no walk this frame

// The game's lower variants (0x52E470 IS_LOWER): 7 forward, 8 back, 9 left, 10 right.
static int LwaIsLower(int v) { return v == 7 || v == 8 || v == 9 || v == 10; }
// The clip of the attack: 1 = one clip the legs can go under (a light swing 0x23 / 0x24, a shot 0x23 / 0x24 / 0x71) with
// no second clip or our legs; 2 = the ready-stance step still on (state 0x20 with legs: the attack's first frame, its clip
// comes from the handler later in this frame): walk, legs untouched; 0 = anything else (a two-clip pitch blend
// PlayerStateSetBlend has a state as its variant; a [Moves] or unknown state): today's behaviour.
static int LwaClip(int animState, int animVar)
{
    if ((animState == 0x23 || animState == 0x24 || animState == 0x71) && (animVar == 0 || LwaIsLower(animVar))) return 1;
    if (animState == 0x20 && LwaIsLower(animVar)) return 2;
    return 0;
}
// The legs for the stick's yaw against the facing, as the game's chooser 0x53C9E0: forward within the cone (0.471 rad
// locked on, 0.785 without), back beyond pi - cone, else right (10) for a positive difference, left (9).
static int LwaLegs(float stickYaw, float facing, int locked)
{
    const float lim = locked ? 0.47123894f : 0.7853982f;
    const float d = LtWrapAngle(stickYaw - facing), a = d < 0.0f ? -d : d;
    if (a < lim) return 7;
    if (a > LT_PI - lim) return 8;
    return d > 0.0f ? 10 : 9;
}
// The clip's playback rate as a walk scale: anime speed / the anime system's speed at 1.0 ([0xED57DC], 7680 / rate),
// clamped to 0 .. LWA_PLAY_MAX; 1 when unknown.
static float LwaPlayback(int animSpeed, int sysSpeed)
{
    float s;
    if (sysSpeed <= 0) return 1.0f;
    s = (float)animSpeed / (float)sysSpeed;
    if (!(s == s)) return 1.0f;
    return s < 0.0f ? 0.0f : s > LWA_PLAY_MAX ? LWA_PLAY_MAX : s;
}

// One frame's inputs (the player update at 0x534C2A: every mode but the ready stance's step)
typedef struct {
    int on;            // Lock-On Walk On, the attack part on, the hook in, no fault
    int mode;          // P+0x214
    int still;         // P+0x220 or P+0x228 set, or not third person (0xFD5BA4 = 0): the game holds the player
    int animState, animVar;
    int animTime;      // the clip time (24.8 frames): a smaller one in the same clip = a restart
    int pushed;        // the raw stick is pushed (and the builder's locks are clear)
    float stickYaw;    // flags+0x70
    float facing;      // P+0xA4
    int locked;        // P+0x23C != 0
    float pushLen;     // |flags+0x20| (x, z): this frame's push
    float play;        // LwaPlayback
    float dt;          // 1 / rate
    int fresh;         // v3.61 CT361: the ready stance's step ran since the last call (the player was in mode 2 between)
} LwaIn;
// What to do: walk this frame (scale = the step's length scale from the clip's playback), and the legs: -1 = no change,
// 0 = back to the attack's own legs (the clip time carried by the caller), 7..10 = this lower variant.
// v3.61 CT361: newAtk = 1 a new attack began this frame (2: on the stance step's clip), carried = this frame's push is
// the one that was on before the attack (no walk, not counted as the attack's own motion).
typedef struct { int walk; float scale; int legs; int ownNow; int newAtk; int carried; } LwaOut;
// The memory of one attack (reset when the mode or the clip leaves the attack)
typedef struct {
    int active;        // in an attack clip last frame
    int own;           // the attack moved the body: its own motion to its end
    float pushT;       // seconds with a push in this attack
    float relT;        // seconds since the stick was let go (legs on)
    float holdT;       // seconds since the last legs change
    int lastTime;      // the clip time last frame
    int lastState;     // the clip state last frame
    int carry;         // v3.61 CT361: a push was already on at the attack's first frame and has not stopped since
} LwaMem;

static void LwaReset(LwaMem *m)
{
    memset(m, 0, sizeof *m);
    m->holdT = 1.0f;  // the first change may come at once
}
// v3.61 CT361 (QA_v360 16 / Issue 8, 17:42 on 2026-11-28: "lost my ability to move and light attack simultaneously for a
// few seconds"): the hook at 0x534C2A is not called in the ready stance (mode 2 steps at 0x534C23), so v3.60 kept the
// last attack's memory through it: an attack started while stepping in the stance (its first frame is the stance step's
// clip 0x20 with legs, LwaClip 2; then the swing's state, not the last one's) was never seen as new, and one attack's
// own motion (0.1 s of pushes: the wall push of 0x545160 when the weapon goes into a wall) stopped the walk in every
// attack after it until one began from a standstill, a dodge, a charged swing or a hit. A new attack now begins at:
// a ready-stance step in between (fresh), the stance step's clip, or another attack clip / its time going back.
static int LwaNewAttack(const LwaMem *m, const LwaIn *in, int clip)
{
    if (!m->active) return 1;
    if (in->fresh || clip == 2) return 1;
    return clip == 1 && LwaClip(m->lastState, 0) == 1 && (m->lastState != in->animState || in->animTime < m->lastTime);
}
static LwaOut LwaTick(LwaMem *m, const LwaIn *in)
{
    LwaOut o;
    const int clip = LwaClip(in->animState, in->animVar);
    const int ours = clip == 1 && LwaIsLower(in->animVar);  // our legs are under the attack's clip
    o.walk = 0, o.scale = 1.0f, o.legs = -1, o.ownNow = 0, o.newAtk = 0, o.carried = 0;
    if (in->mode != 3 || !clip) {  // not in an attack the walk can join: forget it (the game sets its own clips)
        LwaReset(m);
        return o;
    }
    if (LwaNewAttack(m, in, clip)) {  // v3.61 CT361 (was: only the same clip's time going back)
        LwaReset(m);
        m->active = 1;
        m->carry = in->pushLen > LWA_PUSH_EPS;  // a push from before the attack (a dodge's or a stomp's smoothing tail)
        o.newAtk = clip == 2 ? 2 : 1;
    }
    m->lastTime = in->animTime, m->lastState = in->animState;
    m->holdT += in->dt;
    if (!in->on || in->still) {  // switched off (or held by the game) mid-attack: the attack's own legs again
        if (ours) o.legs = 0, m->holdT = 0.0f;
        return o;
    }
    if (!(in->pushLen > LWA_PUSH_EPS)) m->carry = 0;
    if (in->pushLen > LWA_PUSH_EPS && m->carry) {  // v3.61 CT361: still the push from before: no walk on top, not the attack's
        o.carried = 1;
    } else if (in->pushLen > LWA_PUSH_EPS) {  // the attack (or the game) moves the body this frame: no walk on top
        m->pushT += in->dt;
        if (!m->own && m->pushT >= LWA_OWN_S) m->own = 1, o.ownNow = 1;
    }
    if (m->own) {
        if (ours) o.legs = 0, m->holdT = 0.0f;
        return o;
    }
    if (in->pushed) {
        m->relT = 0.0f;
        if (!(in->pushLen > LWA_PUSH_EPS) && in->play >= LWA_PLAY_MIN) o.walk = 1, o.scale = in->play;
        if (clip == 1) {
            const int want = LwaLegs(in->stickYaw, in->facing, in->locked);
            if (want != in->animVar && m->holdT >= LWA_HOLD_S) o.legs = want, m->holdT = 0.0f;
        }
    } else if (ours) {
        m->relT += in->dt;
        if (m->relT >= LWA_REL_S && m->holdT >= LWA_HOLD_S) o.legs = 0, m->holdT = 0.0f;
    }
    return o;
}

#endif
