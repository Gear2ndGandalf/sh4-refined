// v3.62 SK362: the Spirit Vision key, the pure part (test\spiritkey_test.c, test\build_sk_test.cmd).
// staging/v362_feedback/w10_spiritkey/PLAN.md. No game memory, no device: spiritkey.inc asks these rules every frame.
//   1. The key's state: idle -> the flash in -> Spirit Vision held -> the flash out -> the cooldown -> idle (SkStep).
//   2. The flash: its opacity at a point of the screen (SkFlashA), its colour (SkFlashRgb), and the drain: how much of the
//      plain picture still lies over Spirit Vision after the switch (SkMixA).
//   3. The pad / keyboard chord: both strafe buttons (MoveLeft + MoveRight) pressed together (SkChordStep).
//   4. The ini words: the key's name (SkKeyParse / SkKeyName), Duration and Cooldown (SkSecsParse), a key already bound
//      in the game's own table (SkKeyBound).
// tools\sk362_mockup.py renders the transition from this file's own numbers (test\spiritkey_test.exe --dump).
#ifndef SPIRITKEY_SIM_H
#define SPIRITKEY_SIM_H
#include <math.h>
#include <string.h>
#include <stdlib.h>

// ---------------------------------------------------------------- 1. the timeline (seconds of play)
#define SK_T_RISE    0.14f   // the flash rises over the old look; the filter switches at its peak
#define SK_T_FALL    0.60f   // then it falls, the world draining into Spirit Vision (in) or settling into your Filter (out)
#define SK_T_TOTAL   (SK_T_RISE + SK_T_FALL)
#define SK_DT_MAX    0.10f   // one frame's step at most (a hitch never jumps over the switch and the end together)
#define SK_CHORD_MS  150     // both strafe buttons down within this many ms of each other
#define SK_SECS_MAX  600     // an ini number above this is read as the longest value

enum { SKS_IDLE, SKS_IN, SKS_ON, SKS_OUT, SKS_COOL, SKS_N };
static const char *const kSkStateName[SKS_N] = { "idle", "flashing in", "on", "flashing out", "cooling down" };
// SkStep's answer: bits (several in one step are possible, e.g. a long frame: the switch and the end of the flash)
enum {
    SKA_STARTED = 1,     // a press started the flash in
    SKA_TO_SPIRIT = 2,   // put Spirit Vision in now (the flash's peak)
    SKA_TO_USER = 4,     // put the user's own Filter back now
    SKA_ENDED = 8,       // the key's Spirit Vision is over (the flash out ended, or a forced end)
    SKA_TIMED_OUT = 16,  // Duration ran out (the flash out began)
    SKA_FORCED = 32,     // a forced end (a cut-scene, an end screen, Options, the title menu, the option Off): no flash
    SKA_REFUSED = 64,    // a press while cooling down (the caller says how long is left)
    SKA_READY = 128,     // the cooldown is over
    SKA_PRESSED_OUT = 256  // a press began the flash out
};
typedef struct {
    int st;        // SKS_*
    float t;       // seconds into the flash (in / out)
    float held;    // seconds Spirit Vision has been on (Duration counts these)
    float cool;    // seconds of cooldown left
    int spirit;    // 1 while Spirit Vision is the drawn filter because of the key
    int shown;     // this activation reached Spirit Vision (a forced end before the peak starts no cooldown)
} SkState;
static void SkReset(SkState *s) { memset(s, 0, sizeof *s); }
static int SkActive(const SkState *s) { return s->st == SKS_IN || s->st == SKS_ON || s->st == SKS_OUT; }
// The end of an activation: the cooldown when Spirit Vision showed and a cooldown is set, else idle at once
static int SkFinish(SkState *s, float cool)
{
    const int shown = s->shown;
    s->t = 0.0f, s->held = 0.0f, s->spirit = 0, s->shown = 0;
    if (shown && cool > 0.0f) {
        s->st = SKS_COOL, s->cool = cool;
        return 0;
    }
    s->st = SKS_IDLE, s->cool = 0.0f;
    return SKA_READY;
}
// One frame. dt = real seconds since the last frame (counted only when live: play, no pause, menu or cut-scene);
// press = the key or the chord went down this frame (taken only when live); force = end now without a flash;
// dur = Duration in seconds (0 = until pressed again); cool = Cooldown in seconds (0 = none).
static int SkStep(SkState *s, float dt, int live, int press, int force, float dur, float cool)
{
    int a = 0, used = 0;
    if (!(dt >= 0.0f)) dt = 0.0f;  // (a NaN or a clock step back: no time)
    if (dt > SK_DT_MAX) dt = SK_DT_MAX;
    if (!live) dt = 0.0f, press = 0;
    if (force) {
        if (SkActive(s)) {
            if (s->spirit) a |= SKA_TO_USER;
            a |= SKA_FORCED | SKA_ENDED | SkFinish(s, cool);
        }
        return a;  // (a cooldown keeps running only in play: it waits through the forced state)
    }
    switch (s->st) {
    case SKS_IN:
        s->t += dt;
        if (!s->spirit && s->t >= SK_T_RISE) s->spirit = 1, s->shown = 1, a |= SKA_TO_SPIRIT;
        if (s->t >= SK_T_TOTAL) s->st = SKS_ON, s->t = 0.0f, s->held = 0.0f;
        used = press;  // (a press during the flash is not queued)
        break;
    case SKS_ON:
        s->held += dt;
        if (press) {
            s->st = SKS_OUT, s->t = 0.0f, used = 1, a |= SKA_PRESSED_OUT;
        } else if (dur > 0.0f && s->held >= dur) {
            s->st = SKS_OUT, s->t = 0.0f, a |= SKA_TIMED_OUT;
        }
        break;
    case SKS_OUT:
        s->t += dt;
        if (s->spirit && s->t >= SK_T_RISE) s->spirit = 0, a |= SKA_TO_USER;
        if (s->t >= SK_T_TOTAL) a |= SKA_ENDED | SkFinish(s, cool);
        used = press;
        break;
    case SKS_COOL:
        s->cool -= dt;
        if (s->cool <= 0.0f) {
            s->st = SKS_IDLE, s->cool = 0.0f, a |= SKA_READY;
        } else if (press) {
            a |= SKA_REFUSED, used = 1;
        }
        break;
    default:
        s->st = SKS_IDLE;
        break;
    }
    if (s->st == SKS_IDLE && press && !used && !(a & SKA_ENDED)) {
        s->st = SKS_IN, s->t = 0.0f, s->held = 0.0f, s->spirit = 0, s->shown = 0, a |= SKA_STARTED;
        if (SK_T_RISE <= 0.0f) s->spirit = 1, s->shown = 1, a |= SKA_TO_SPIRIT;
    }
    return a;
}
// The flash's phase: 0 none, 1 rising (u 0..1 over SK_T_RISE), 2 falling (u 0..1 over SK_T_FALL); *in = 1 flashing in
static int SkPhase(const SkState *s, float *u, int *in)
{
    *u = 0.0f, *in = s->st == SKS_IN;
    if (s->st != SKS_IN && s->st != SKS_OUT) return 0;
    if (s->t < SK_T_RISE) {
        *u = s->t / SK_T_RISE;
        return 1;
    }
    *u = (s->t - SK_T_RISE) / SK_T_FALL;
    if (*u > 1.0f) *u = 1.0f;
    return 2;
}

// ---------------------------------------------------------------- 2. the flash and the drain
// r: the distance from the screen's middle, 1 at a corner (the half diagonal); ang: its angle (radians); secs: a running
// clock for the ring's shimmer. The look: a white-gold wash that swells from the middle while the old look shows, then
// (after the switch) falls away while a ring of light runs out to the corners, shimmering in six soft lobes.
#define SK_PEAK      0.86f   // the wash's peak opacity in the middle
#define SK_EDGE_K    0.38f   // ... x (1 - K r^2) toward the corners
#define SK_RING_A    0.55f   // the ring's opacity as it leaves the middle
#define SK_RING_W    0.16f   // its half width (r units)
#define SK_RING_R0   0.10f   // where it starts ...
#define SK_RING_R1   1.25f   // ... and how far it runs (past the corners)
#define SK_SHIMMER   0.18f   // its shimmer: x (1 - S + S sin(6 ang + 9 secs))
#define SK_RING_WHITE 0.40f  // the ring is this much whiter than the wash
static float SkSat(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }
static float SkEaseOut(float u) { u = SkSat(u); return 1.0f - (1.0f - u) * (1.0f - u); }
static float SkSmooth(float u) { u = SkSat(u); return u * u * (3.0f - 2.0f * u); }
static float SkWash(int phase, float u, float r)
{
    const float base = SK_PEAK * SkSat(1.0f - SK_EDGE_K * r * r);
    if (phase == 1) return base * SkEaseOut(u);
    if (phase == 2) return base * (1.0f - SkSat(u)) * (1.0f - SkSat(u));
    return 0.0f;
}
static float SkRing(int phase, float u, float r, float ang, float secs)
{
    float R, d;
    if (phase != 2) return 0.0f;
    R = SK_RING_R0 + (SK_RING_R1 - SK_RING_R0) * SkEaseOut(u);
    d = (r - R) / SK_RING_W;
    return SK_RING_A * (1.0f - SkSat(u)) * expf(-d * d) * (1.0f - SK_SHIMMER + SK_SHIMMER * sinf(6.0f * ang + 9.0f * secs));
}
static float SkFlashA(int phase, float u, float r, float ang, float secs)
{
    const float w = SkWash(phase, u, r), g = SkRing(phase, u, r, ang, secs);
    return SkSat(1.0f - (1.0f - w) * (1.0f - g));  // the two lights together (screen)
}
// The light of a look (the flash's colour where it touches that look): the special filters' own light, else white-gold
enum { SKL_PLAIN, SKL_NV, SKL_MONO, SKL_THERMAL, SKL_SPIRIT, SKL_IR, SKL_N };  // v3.81 E1: + SKL_IR
static const float kSkGold[3] = { 1.00f, 0.90f, 0.66f };
static const float kSkLight[SKL_N][3] = {
    { 1.00f, 0.90f, 0.66f },  // no filter / CRT / Vivid / Sepia / Old Film / Vignette: white-gold
    { 0.72f, 1.00f, 0.62f },  // Night Vision: the amplifier's phosphor green overloading
    { 0.92f, 0.92f, 0.92f },  // Night Mono: grey-white
    { 1.00f, 0.95f, 0.80f },  // Thermal Vision: white-hot, the palette's top
    { 0.70f, 0.82f, 1.00f },  // Spirit Vision: pale spirit blue
    { 1.00f, 1.00f, 1.00f },  // v3.81 E1 Infrared Vision: white (the near-IR sensor flaring)
};
// in = 1: from the user's look (from) into Spirit Vision; 0: from Spirit Vision back to the user's look (to = from)
// v3.80 E1: visLook = the look of the chosen vision (SKL_NV .. SKL_SPIRIT); SkFlashRgb is the Spirit Vision case
static void SkFlashRgbV(int phase, float u, int in, int userLook, int visLook, float rgb[3])
{
    const float *a, *b;
    float k;
    int i;
    if (userLook < 0 || userLook >= SKL_N) userLook = SKL_PLAIN;
    if (visLook < 0 || visLook >= SKL_N) visLook = SKL_SPIRIT;
    if (phase == 1) a = in ? kSkLight[userLook] : kSkLight[visLook], b = kSkGold, k = SkSat(u);
    else a = kSkGold, b = in ? kSkLight[visLook] : kSkLight[userLook], k = SkSmooth(u);
    for (i = 0; i < 3; ++i) rgb[i] = a[i] + (b[i] - a[i]) * k;
}
static void SkFlashRgb(int phase, float u, int in, int userLook, float rgb[3]) { SkFlashRgbV(phase, u, in, userLook, SKL_SPIRIT, rgb); }
static void SkRingRgb(const float wash[3], float rgb[3])
{
    int i;
    for (i = 0; i < 3; ++i) rgb[i] = wash[i] + (1.0f - wash[i]) * SK_RING_WHITE;
}
// The drain: the plain picture (taken before the filter) laid back over Spirit Vision after the switch, 1 -> 0
static float SkMixA(int phase, float u, int in)
{
    if (!in || phase != 2) return 0.0f;
    return 1.0f - SkSmooth(u);
}

// ---------------------------------------------------------------- 3. the chord: both strafe buttons together
typedef struct { unsigned long tL, tR; int downL, downR, fired; } SkChord;
static void SkChordReset(SkChord *c) { memset(c, 0, sizeof *c); }
// now = ms; heldL / heldR = MoveLeft / MoveRight held this frame. 1 = the chord this frame (once until one is let go)
static int SkChordStep(SkChord *c, unsigned long now, int heldL, int heldR)
{
    int fire = 0;
    if (heldL && !c->downL) c->tL = now;
    if (heldR && !c->downR) c->tR = now;
    c->downL = heldL != 0, c->downR = heldR != 0;
    if (!c->downL || !c->downR) {
        c->fired = 0;
        return 0;
    }
    if (!c->fired) {
        const unsigned long d1 = c->tL - c->tR, d2 = c->tR - c->tL, d = d1 < d2 ? d1 : d2;  // (GetTickCount's wrap too)
        c->fired = 1;  // (both down: judged once; a slow second press is a strafe, not the chord)
        fire = d <= SK_CHORD_MS;
    }
    return fire;
}

// ---------------------------------------------------------------- 4. ini words
// [Gameplay] SpiritKey / SpiritDuration / SpiritCooldown: the words written (test\ol_words_test.c checks them against the
// Options map: "10 s" on screen, "10" in the ini)
static const int kSkDurS[5] = { 0, 10, 20, 30, 60 }, kSkCoolS[5] = { 0, 5, 10, 30, 60 };
// v3.80 E1: [Gameplay] SpiritKey is Toggle Vision: Off or one of the four special filters (the Filter row's own ini words)
// v3.81 E1: + SKV_IR = 5 (appended: values 0..4 keep their meaning)
enum { SKV_OFF, SKV_NV, SKV_MONO, SKV_THERMAL, SKV_SPIRIT, SKV_IR, SKV_N };
static const char *const kSkSetIni[SKV_N] = { "Off", "Night Vision", "Night Vision Mono", "Thermal", "Spirit Vision", "Infrared Vision" };  // the ini words
static const char *const kSkShow[SKV_N] = { "Off", "Night Vision", "Night Mono", "Thermal Vision", "Spirit Vision", "Infrared Vision" };   // the screen words
// the Filter each value switches to: screenfx.inc FXF_NONE, FXF_NV, FXF_NVMONO, FXF_THERMAL, FXF_GHOST, FXF_IRFILM (spiritkey.inc asserts them)
static const int kSkTargetFx[SKV_N] = { 0, 5, 6, 7, 8, 11 };
static int SkTargetOf(int v) { return v > 0 && v < SKV_N ? kSkTargetFx[v] : 0; }
// the look of the vision (SKL_*, below) the flash joins
static int SkVisionLook(int v) { return v == SKV_NV ? SKL_NV : v == SKV_MONO ? SKL_MONO : v == SKV_THERMAL ? SKL_THERMAL : v == SKV_SPIRIT ? SKL_SPIRIT : v == SKV_IR ? SKL_IR : SKL_PLAIN; }
// The ini word: an ini word or its screen word (case-blind); the old On / 1 = Spirit Vision; 0 = Off; else Off (*known 0)
static int SkVisionParse(const char *s, int *known)
{
    int i;
    *known = 0;
    if (!s) return SKV_OFF;
    while (*s == ' ') ++s;
    if (!_stricmp(s, "On") || !strcmp(s, "1")) {
        *known = 1;
        return SKV_SPIRIT;
    }
    if (!strcmp(s, "0")) {
        *known = 1;
        return SKV_OFF;
    }
    for (i = 0; i < SKV_N; ++i)
        if (!_stricmp(s, kSkSetIni[i]) || !_stricmp(s, kSkShow[i])) {
            *known = 1;
            return i;
        }
    return SKV_OFF;
}
// the messages (QsSay): a press while it rests, and a press while the Filter already is the vision
static int SkPut(char *b, int n, int at, const char *s)  // appends s to b (n = its size); the new length
{
    while (*s && at < n - 1) b[at++] = *s++;
    b[at] = 0;
    return at;
}
static void SkRestText(char *b, int n, int left)
{
    char d[12];
    int k = 0, i;
    if (left < 1) left = 1;
    if (left > 9999) left = 9999;
    for (i = left; i > 0; i /= 10) ++k;
    d[k] = 0;
    for (i = left; i > 0; i /= 10) d[--k] = (char)('0' + i % 10);
    i = SkPut(b, n, 0, "The vision rests: ");
    i = SkPut(b, n, i, d);
    SkPut(b, n, i, " s");
}
static void SkOwnText(char *b, int n, int v)
{
    const int i = SkPut(b, n, 0, kSkShow[v > 0 && v < SKV_N ? v : 0]);
    SkPut(b, n, i, " is your Filter");
}
static const char *const kSkDurIni[5] = { "Off", "10", "20", "30", "60" };
static const char *const kSkCoolIni[5] = { "Off", "5", "10", "30", "60" };
// The key: F1 .. F12, A .. Z, 0 .. 9 (the name is at most 3 characters: the Options line names it); None / Off = no key.
// *vk = the virtual-key code (0 = none). Returns 1 when the word was one of these, 0 otherwise (*vk = the default dflt).
static int SkKeyParse(const char *s, int dflt, int *vk)
{
    *vk = dflt;
    if (!s) return 0;
    while (*s == ' ') ++s;
    if (!_stricmp(s, "None") || !_stricmp(s, "Off")) {
        *vk = 0;
        return 1;
    }
    if ((s[0] == 'F' || s[0] == 'f') && s[1] >= '1' && s[1] <= '9') {
        const int n = atoi(s + 1);
        int digits = 1;
        while (s[digits + 1] >= '0' && s[digits + 1] <= '9') ++digits;
        if (n >= 1 && n <= 12 && (s[1 + digits] == 0 || s[1 + digits] == ' ')) {
            *vk = 0x70 + n - 1;  // VK_F1 ..
            return 1;
        }
    }
    if (s[0] && (s[1] == 0 || s[1] == ' ')) {
        const char c = s[0];
        if (c >= 'a' && c <= 'z') { *vk = c - 'a' + 'A'; return 1; }
        if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) { *vk = c; return 1; }
    }
    return 0;
}
static const char *SkKeyName(int vk, char *buf, int n)
{
    if (n < 4) return "";
    if (vk >= 0x70 && vk <= 0x7B) {
        const int k = vk - 0x70 + 1;
        buf[0] = 'F';
        if (k >= 10) buf[1] = '1', buf[2] = (char)('0' + k - 10), buf[3] = 0;
        else buf[1] = (char)('0' + k), buf[2] = 0;
    } else if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) {
        buf[0] = (char)vk, buf[1] = 0;
    } else {
        buf[0] = 0;
    }
    return buf;
}
// Duration / Cooldown: "Off" or "0" = index 0; a listed number = its index; another number 1 .. SK_SECS_MAX = the
// nearest listed one (*known 0); anything else = dflt (*known 0). list[0] is 0 (Off).
static int SkSecsParse(const char *s, const int *list, int n, int dflt, int *known)
{
    char *end = NULL;
    long v;
    int i, best = dflt;
    *known = 0;
    if (!s) return dflt;
    while (*s == ' ') ++s;
    if (!_stricmp(s, "Off")) {
        *known = 1;
        return 0;
    }
    v = strtol(s, &end, 10);
    if (end == s || (*end && *end != ' ' && *end != 's')) return dflt;
    if (v <= 0) {
        *known = v == 0;
        return v == 0 ? 0 : dflt;
    }
    if (v > SK_SECS_MAX) v = SK_SECS_MAX;
    for (i = 0; i < n; ++i)
        if (list[i] == v) {
            *known = 1;
            return i;
        }
    for (i = 1, best = 1; i < n; ++i)
        if (labs(list[i] - v) < labs(list[best] - v)) best = i;
    return best;
}
// The game's key table (gInputButtonKeys, DirectInput codes): the index of the first entry holding dik, else -1
static int SkKeyBound(int dik, const int *keys, int n)
{
    int i;
    if (dik <= 0) return -1;
    for (i = 0; i < n; ++i)
        if (keys[i] == dik) return i;
    return -1;
}
#endif
