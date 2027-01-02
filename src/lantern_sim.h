// lantern_sim.h - v3.91 LANT: the lantern she carries while the Darkness is on, pure rules (test\lantern_sim_test.c). No Windows, no device, no
// game address. The user's decisions: no object to be seen; before her body, so that her face is seen (2026-12-27, v3.95.1; before: at the hip); Off / Short / Long; only with Darkness on; it goes
// out softly in cutscenes and comes back (v3.91.2, the user: it shows in them, before the figure that plays the player); it throws her shadow (the wide wedge round her feet is wanted).
// Units: about 188 to a metre, Y points down.
#ifndef LANTERN_SIM_H
#define LANTERN_SIM_H
#include <math.h>
#include <string.h>

enum { LAN_OFF, LAN_ON, LAN_N };  // [ScreenEffects] Lantern (v4.7.0 BARS: was Off / Short / Long; the two are read as On with their own range)
static const char *const kLanName[LAN_N] = { "Off", "On" };
enum { LAN_SHORT = 1, LAN_LONG, LAN_MADE };    // the two lanterns of v3.91 .. v4.6: every other range is measured by them
static const float kLanReach[LAN_MADE] = { 0.0f, 750.0f, 1300.0f };  // v3.91.2 LANT2: 4 and 7 metres, decided by the user (was 450, 700)
static const float kLanGain[LAN_MADE] = { 0.0f, 0.92f, 0.95f };      // ... x the strength: (1 - d^2 / r^2)^2 falls later with the longer reach; so within a metre (188) nothing is brighter than it was
                                                                  // v3.93.1 BODY: + 3.4 %, + 1.1 % (.775, .898): the flame is further out, the floor round her stays as bright
                                                                  // v3.95.1 FRONT: again (.801, .908): the flame hangs higher
static const float kLanRgb[3] = { 0.92f, 0.69f, 0.54f };          // near the game's burning Torch (.89 .67 .54)
// v4.7.0 BARS: [ScreenEffects] LanternRange, 2 to 12 metres in steps of a half; 187.5 units to the metre, so that 4 metres are Short's 750. 7 metres are
// Long's 1300, as they always were (1312.5 by the measure: one part in a hundred), so nobody's Long changes
#define LAN_RANGE_N 21
#define LAN_RANGE_SHORT 4      // the place of 4 metres ...
#define LAN_RANGE_LONG 10      // ... and of 7
static float LanMetres(int i) { return 2.0f + 0.5f * (float)i; }
static float LanReachOf(int i) { return i == LAN_RANGE_LONG ? kLanReach[LAN_LONG] : 187.5f * LanMetres(i < 0 || i >= LAN_RANGE_N ? LAN_RANGE_SHORT : i); }
static int LanRangeAt(float m) { return m >= 12.0f ? LAN_RANGE_N - 1 : m > 2.0f ? (int)((m - 2.0f) * 2.0f + 0.5f) : 0; }  // the nearest step
// v4.7.0 BARS: [ScreenEffects] LanternBright, 25 to 200 % in steps of 5; 100 % is the light of before
#define LAN_BRIGHT_N 36
#define LAN_BRIGHT_DEF 15
static int LanPercent(int i) { return 25 + 5 * i; }
static float LanBrightOf(int i) { return i < 0 || i >= LAN_BRIGHT_N || i == LAN_BRIGHT_DEF ? 1.0f : (float)LanPercent(i) / 100.0f; }
static int LanBrightAt(float p) { return p >= 200.0f ? LAN_BRIGHT_N - 1 : p > 25.0f ? (int)((p - 25.0f) / 5.0f + 0.5f) : 0; }
#define LAN_FADE_S 0.5f     // on, off, into a cutscene and out of it
#define LAN_EASE_S 0.12f    // the place follows her with this time constant
#define LAN_BODY_S 0.25f    // ... and her measured build with this one
#define LAN_DT_MAX 0.1f     // one picture never counts for more
// v3.95.1 FRONT (the user: "in front of the player's body so we can see the face"): held out at arm's length before her chest (was .485, 70, 72: at the
// left hip). Chosen from pictures and from all poses of her clips (NOTES_FRONT.md): her hands and weapons do not pass through this place, her body takes
// no more of the room's light than it did, and the face is lit from a little below and a little from the side
#define LAN_UP 0.77f          // of the height of her head bone (Playable Eileen 306, Henry 316 standing): 236, 243
#define LAN_AHEAD 115.0f
#define LAN_SIDE 37.0f        // + a third of her hips: 45 Eileen, 49 Henry
#define LAN_FACE 1.02f        // her face, of the same height. Something before her pulls the flame back towards it, not into her chest: so it is lit from the
                              // same angle at every distance. The game keeps walls 70 from her middle (0x5339D0), so the flame stays 56 from it at least
#define LAN_LID 230.0f        // ... and nothing lower than 240 over her (its sphere: 70 round a point 170 up)
#define LAN_NEAR 0.42f        // less than this of the way is free (a cutscene, somebody stands there): the flame goes round her to where there is room
#define LAN_ROOM 0.6f         // ... so much of the way is enough there
#define LAN_WHO 32.0f         // so far from the joints of others it stays: a light inside a body would put the whole room in shadow
#define LAN_HER 1.0f          // she stands before the flame now and is lit by it like anybody else (dark_body_sim.h DRB_SELF: .62, for a light beside her)
#define LAN_HEAD_DEF 285.0f
#define LAN_HIPS_DEF 30.0f
#define LAN_SWAY 3.0f       // the flame's place moves by this much, slowly

static float LanSat(float x) { return x > 0.0f ? x < 1.0f ? x : 1.0f : 0.0f; }  // (not a number: 0)
static float LanSmooth(float x) { x = LanSat(x); return x * x * (3.0f - 2.0f * x); }
static int LanFin(const float *p) { return fabsf(p[0]) < 1.0e6f && fabsf(p[1]) < 1.0e6f && fabsf(p[2]) < 1.0e6f; }  // (not a number: 0)

// ---------------------------------------------------------------- the flicker: a function of the time played, so the same at every frame rate
static float LanHash(int i, unsigned seed)  // 0 .. 1
{
    unsigned h = (unsigned)i * 374761393u + seed * 668265263u;
    h = (h ^ h >> 13) * 1274126177u;
    return (float)((h ^ h >> 16) & 0xFFFFu) / 65535.0f;
}
static float LanNoise(double t, unsigned seed)  // one new value a unit of t, smoothly between them
{
    const double fl = floor(t);
    const int i = (int)fmod(fl, 1.0e6);
    const float a = LanHash(i, seed), b = LanHash(i + 1, seed);
    return a + (b - a) * LanSmooth((float)(t - fl));
}
// strength 0.88 .. 1: a slow part of 9 % (1.3 values a second) and a quick one of 3 % (4 a second). A flash is a pair of changes of 10 % or more,
// at most three a second are safe: the quick part never reaches 10 %, the slow one cannot turn round three times (the test counts them)
static float LanFlicker(double t, float amount) { return 1.0f - amount * (0.09f * LanNoise(t * 1.3, 1u) + 0.03f * LanNoise(t * 4.0, 2u)); }
static float LanBreath(double t, float amount) { return 1.0f + amount * 0.03f * (2.0f * LanNoise(t * 0.7, 3u) - 1.0f); }  // the reach

// ---------------------------------------------------------------- a picture
typedef float (*LanFreeFn)(void *ctx, const float a[3], const float b[3]);  // the share of the way from a to b that is free (1: all of it)
typedef struct {
    float dt;                     // seconds since the last picture
    int live;                     // the game runs (0: a pause or a menu: the flame stands still, only the row's fade goes on)
    float want, bright;           // v4.7.0 BARS: the reach (LanReachOf) and the brightness (LanBrightOf) the rows ask for
    int step, scene, snap;        // LAN_*; a cutscene; a new room or a jump: no easing
    int cut;                      // v3.91.2 LANT2: a new shot (a scene begins or ends, its camera jumps): the place without easing, the light at once at full
    int body, eye;                // she is there; first person (Room 302): the place hangs on the eye
    float feet[3], yaw;           // eye: the eye and where it looks
    float head, hips;             // the head bone above the feet, the distance of the hip bones (0: not known)
    float side;                   // which way her free hand is: +1 or -1 along (cos yaw, 0, -sin yaw)
    float flicker;                // 0 .. 1
    int looks;                    // v3.93.1 BODY: a cutscene: what its camera looks at is known ...
    float look[3];                // ... here
    const float (*who)[3];        // v3.95.1 FRONT: the joints of others near her
    int whoN;
} LanIn;
typedef struct {
    int have, eye, there;         // there: somebody carries it (in a pause: did when it began)
    float on, reach;              // the fade (linear), the reach on its way
    float bright;                 // v4.7.0 BARS: the brightness on its way (0: not set yet)
    double clock;                 // the seconds played
    float feet[3], yaw, side, up, ahead, head, hips, k;  // k: how far the flame is out (a wall pulls it back)
    int pick;                     // v3.95.1 FRONT: which way round her (kLanFan) ...
    float off;                    // ... and how far it has gone, towards her free hand
    float more;                   // v3.93.1 BODY: the reach x this in a cutscene (0: not set yet)
} LanSt;
typedef struct { int on; float p[3], r, rgb[3]; } LanOut;
static float LanTo(float v, float to, float dt, float tau) { return to + (v - to) * expf(-dt / tau); }
static float LanArc(float a) { return a - 6.2831853f * floorf((a + 3.1415927f) / 6.2831853f); }  // -pi .. pi
// v3.91.2 LANT2: a cutscene ---------------------------------------------------
#define LAN_SCENE_HEAD 292.0f  // the height its place is reckoned with there (Henry's; the tracks carry his joints for both bodies)
#define LAN_SCENE_UP 0.44f     // v3.95.1 FRONT: so far from the hip bones to the head bone is the lantern in play (was 30 below the hips)
#define LAN_SCENE_LEAN 60.0f   // ... and it goes ahead with a head that is bent forward, at most so far
// v3.93.1 BODY: a scene is staged for the lamps of the game: a shot may look at somebody ten steps from the player's figure, which stands behind the camera
// (scene 2: Cynthia at 880, he 460 behind it). There the light reaches further, so that what the shot looks at lies within LAN_SHOT_AT of the reach
#define LAN_SHOT_AHEAD 300.0f  // so far before the camera is what it looks at
#define LAN_SHOT_AT 0.36f
#define LAN_SHOT_MAX 2.0f      // at most so much further
#define LAN_SHADOW_MAX 2000.0f // the length the game itself gives a shadow
static float LanShot(float reach, const float *flame, const float *look)
{
    const float x = look[0] - flame[0], y = look[1] - flame[1], z = look[2] - flame[2], k = sqrtf(x * x + y * y + z * z) / (LAN_SHOT_AT * (reach > 1.0f ? reach : 1.0f));
    return k > 1.0f ? k < LAN_SHOT_MAX ? k : LAN_SHOT_MAX : 1.0f;  // (not a number: 1)
}
#define LAN_FLOOR 20.0f        // never lower than this over the lowest bone (a figure that lies)
// a new shot? where the camera stands (3) and looks (3), the picture before and now
static int LanNewShot(const float *was, const float *now)
{
    const float x = now[0] - was[0], y = now[1] - was[1], z = now[2] - was[2];
    return !(x * x + y * y + z * z < 40.0f * 40.0f && was[3] * now[3] + was[4] * now[4] + was[5] * now[5] > 0.985f);  // (10 degrees)
}
// where the scene's figure would stand upright so that the lantern hangs where it belongs, and where it looks. b: its bones, 16 floats each (0 .. 21 are
// the same in all bodies). 0 = no bones to go by
static int LanSceneBody(const float *b, LanIn *in)
{
    static const int kLow[] = { 2, 3, 4, 5, 6, 7, 8, 11 };
    const float *const l = b + 16 * 5 + 12, *const r = b + 16 * 2 + 12;
    const float *const h = b + 16 * 11 + 12;
    const float x = l[0] - r[0], y = l[1] - r[1], z = l[2] - r[2], hips = sqrtf(x * x + y * y + z * z);
    float lean, low = -1.0e6f, at;
    int i;
    if (!LanFin(l) || !LanFin(r) || !(hips > 12.0f && hips < 60.0f)) return 0;
    for (i = 0; i < (int)(sizeof kLow / sizeof kLow[0]); ++i) if (b[16 * kLow[i] + 13] > low) low = b[16 * kLow[i] + 13];
    at = 0.5f * (l[1] + r[1]);
    if (LanFin(h) && h[1] < at) at += LAN_SCENE_UP * (h[1] - at);
    if (at > low - LAN_FLOOR) at = low - LAN_FLOOR;
    in->feet[0] = 0.5f * (l[0] + r[0]), in->feet[1] = at + LAN_UP * LAN_SCENE_HEAD, in->feet[2] = 0.5f * (l[2] + r[2]);
    if (x * x + z * z > 0.12f * hips * hips) in->yaw = atan2f(z, -x);  // (on its side: as before)
    lean = LanFin(h) ? (h[0] - in->feet[0]) * sinf(in->yaw) + (h[2] - in->feet[2]) * cosf(in->yaw) : 0.0f;
    lean = lean > 0.0f ? lean < LAN_SCENE_LEAN ? lean : LAN_SCENE_LEAN : 0.0f;
    in->feet[0] += lean * sinf(in->yaw), in->feet[2] += lean * cosf(in->yaw);
    in->head = LAN_SCENE_HEAD, in->hips = hips, in->side = -1.0f;      // towards the left hand, as in play
    return 1;
}
static float LanStrength(float reach)  // for a reach on its way from Short to Long too
{
    return kLanGain[LAN_SHORT] + (kLanGain[LAN_LONG] - kLanGain[LAN_SHORT]) * LanSat((reach - kLanReach[LAN_SHORT]) / (kLanReach[LAN_LONG] - kLanReach[LAN_SHORT]));
}
// v4.7.0 BARS: brighter than its strongest colour (1) no light can be drawn: one channel after the other would stop there and the flame turn white. So
// from there on (114 % at Short) all three stay, with their hue, and the light goes further instead: what it gives to a floor grows with the colour and
// the square of the reach, so this keeps it at the percent asked for. *k: the colour's share; the answer: the reach's
static float LanBrighter(float reach, float *k)
{
    const float most = 1.0f / (kLanRgb[0] * LanStrength(reach)), over = *k / most;
    if (!(over > 1.0f)) return 1.0f;
    *k = most;
    return sqrtf(over);
}
// v3.95.1 FRONT: the way from her to the flame -------------------------------
static const float kLanFan[] = { 0.0f, 0.8f, 1.4f, -1.15f, -1.9f };  // straight ahead (22 degrees to the free hand); then 67, 102 degrees; 44, 87 to the other hand. Never behind her
#define LAN_FAN ((int)(sizeof kLanFan / sizeof kLanFan[0]))
static void LanWay(const LanSt *s, float off, float a[3], float d[3])  // a: where it begins, d: the whole way
{
    const float cy = cosf(s->yaw), sy = sinf(s->yaw), co = cosf(off), so = s->side < 0.0f ? -sinf(off) : sinf(off);
    const float side = s->side * co + s->ahead * so, ahead = s->ahead * co - s->side * so;
    d[0] = side * cy + ahead * sy, d[2] = -side * sy + ahead * cy;
    a[0] = s->feet[0], a[1] = s->feet[1], a[2] = s->feet[2];
    if (s->eye) d[1] = -s->up;
    else a[1] -= LAN_FACE * s->head, d[1] = LAN_FACE * s->head - s->up;
}
static float LanPast(const float a[3], const float b[3], const LanIn *in)  // the share of a .. b before it comes too near to somebody
{
    const float d[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, l = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
    float w = 1.0f;
    int i;
    for (i = 0; in->who && i < in->whoN && l > 1.0f; ++i) {
        const float x = in->who[i][0] - a[0], y = in->who[i][1] - a[1], z = in->who[i][2] - a[2];
        const float m = (x * d[0] + y * d[1] + z * d[2]) / l, q = m * m - (x * x + y * y + z * z - LAN_WHO * LAN_WHO) / l;
        if (m > 0.0f && q > 0.0f && m - sqrtf(q) < w) w = m - sqrtf(q);  // (not a number: no)
    }
    return LanSat(w);
}
// a wall: the test goes a quarter further than the flame, so 80 % of the free way is just the share that is free
static float LanOpen(const LanSt *s, float off, const LanIn *in, LanFreeFn fr, void *ctx)
{
    float a[3], d[3], b[3], w, v;
    int i;
    LanWay(s, off, a, d);
    for (i = 0; i < 3; ++i) b[i] = a[i] + 1.25f * d[i];
    v = s->eye ? 1.0f : LanPast(a, b, in);
    // the walls level, at the flame's height: some rooms have an invisible lid 240 over the floor, and her face is over it (it cut the way in at least 11 of 231 rooms)
    if (!s->eye) a[1] = b[1] = s->feet[1] - (s->up < LAN_LID ? s->up : LAN_LID);
    w = fr ? LanSat(fr(ctx, a, b)) : 1.0f;
    return v < w ? v : w;
}
static float LanRound(LanSt *s, const LanIn *in, LanFreeFn fr, void *ctx)  // straight ahead wherever that goes; its answer there
{
    const float w = LanOpen(s, 0.0f, in, fr, ctx);
    float best;
    int i;
    if (s->eye || w >= (s->pick ? LAN_NEAR + 0.08f : LAN_NEAR)) { s->pick = 0; return w; }
    if (s->pick && LanOpen(s, kLanFan[s->pick], in, fr, ctx) >= LAN_NEAR) return w;
    for (best = w, s->pick = 0, i = 1; i < LAN_FAN && best < LAN_ROOM; ++i) {
        const float v = LanOpen(s, kLanFan[i], in, fr, ctx);
        if (v > best + 0.05f) best = v, s->pick = i;
    }
    return w;
}
static void LanStep(LanSt *s, const LanIn *in, LanFreeFn fr, void *ctx, LanOut *o)
{
    const float dt = in->dt > 0.0f ? in->dt < LAN_DT_MAX ? in->dt : LAN_DT_MAX : 0.0f;
    const int step = in->step == LAN_ON;
    const int ok = in->body && LanFin(in->feet) && fabsf(in->yaw) < 1.0e4f;
    float a[3], d[3], f, w;
    int i;
    memset(o, 0, sizeof *o);
    // the fade and the reach
    f = dt / LAN_FADE_S;
    if (in->live || in->scene || !s->have) s->there = ok;  // v3.91.2 LANT2: nobody there (a cutscene without the player's figure): out, softly
    if (in->cut && in->live && step && ok) s->on = 1.0f;
    if (step && s->there) s->on = s->on + f < 1.0f ? s->on + f : 1.0f;
    else s->on = s->on - f > 0.0f ? s->on - f : 0.0f;
    if (step) {
        const float to = in->want > 1.0f && in->want < 1.0e4f ? in->want : kLanReach[LAN_SHORT], m = (kLanReach[LAN_LONG] - kLanReach[LAN_SHORT]) * f;
        const float tb = in->bright > 0.0f && in->bright < 10.0f ? in->bright : 1.0f;  // v4.7.0 BARS
        s->bright = s->on <= f || !(s->bright > 0.0f) || fabsf(tb - s->bright) <= f ? tb : s->bright + (tb > s->bright ? f : -f);
        s->reach = s->on <= f || s->reach < 1.0f ? to : fabsf(to - s->reach) <= m ? to : s->reach + (to > s->reach ? m : -m);
    }
    // the place: only while the game runs (or none is known yet)
    if (ok && (in->live || !s->have)) {
        const int snap = !s->have || in->snap || in->cut || s->eye != in->eye ||  // v3.91.2 LANT2: + a cut, a figure that is set elsewhere in a scene
                         (in->scene && (fabsf(in->feet[0] - s->feet[0]) + fabsf(in->feet[1] - s->feet[1]) + fabsf(in->feet[2] - s->feet[2]) > 60.0f || cosf(in->yaw - s->yaw) < 0.8f)) ||
                         fabsf(in->feet[0] - s->feet[0]) + fabsf(in->feet[1] - s->feet[1]) + fabsf(in->feet[2] - s->feet[2]) > 300.0f;
        const float head = in->head >= 80.0f && in->head <= 420.0f ? in->head : s->have ? s->head : LAN_HEAD_DEF;
        const float hips = in->hips >= 12.0f && in->hips <= 60.0f ? in->hips : s->have ? s->hips : LAN_HIPS_DEF;
        float side, up, ahead;
        s->head = snap ? head : LanTo(s->head, head, dt, LAN_BODY_S), s->hips = snap ? hips : LanTo(s->hips, hips, dt, LAN_BODY_S);
        if (in->eye) side = 30.0f, up = -60.0f, ahead = 60.0f;                                       // from the eye
        else side = LAN_SIDE + s->hips / 3.0f, up = LAN_UP * s->head, ahead = LAN_AHEAD;             // v3.95.1 FRONT: before her
        if (in->side < 0.0f) side = -side;
        f = LanArc(in->yaw - s->yaw);  // v3.95.1 FRONT: the further she is ahead of it the quicker it comes after: a light before her must not stay behind her in a turn
        s->yaw = snap ? in->yaw : s->yaw + f * (1.0f - expf(-dt * (1.0f + (s->eye ? 0.0f : 2.0f * f * f)) / LAN_EASE_S));
        s->side = snap ? side : LanTo(s->side, side, dt, LAN_EASE_S), s->up = snap ? up : LanTo(s->up, up, dt, LAN_EASE_S);
        s->ahead = snap ? ahead : LanTo(s->ahead, ahead, dt, LAN_EASE_S);
        memcpy(s->feet, in->feet, 12), s->eye = in->eye;
        if (in->live) s->clock += dt;
        if (snap) s->k = 1.0f;
        s->have = 1;
        if (snap) s->pick = 0;
        w = LanRound(s, in, fr, ctx);  // v3.95.1 FRONT
        s->off = snap ? kLanFan[s->pick] : LanTo(s->off, kLanFan[s->pick], dt, LAN_EASE_S);
        if (fabsf(s->off - kLanFan[s->pick]) < 0.001f) s->off = kLanFan[s->pick];
        if (s->off != 0.0f) w = LanOpen(s, s->off, in, fr, ctx);
        s->k = snap ? w : LanTo(s->k, w, dt, w < s->k ? 0.04f : 0.25f);
        if (s->k > 1.2f * w) s->k = 1.2f * w;  // never into the wall
        if (s->k > 1.0f) s->k = 1.0f;
    }
    if (!s->have || !(s->on > 0.0f)) return;
    LanWay(s, s->off, a, d);
    for (i = 0; i < 3; ++i) o->p[i] = a[i] + s->k * d[i];
    f = LanSat(in->flicker);
    for (i = 0; i < 3; ++i) o->p[i] += f * s->k * LAN_SWAY * (2.0f * LanNoise(s->clock * 0.8, 10u + (unsigned)i) - 1.0f);
    if (in->live || !(s->more >= 1.0f)) {  // v3.93.1 BODY
        const float m = in->scene && in->looks && LanFin(in->look) ? LanShot(s->reach, o->p, in->look) : 1.0f;
        s->more = in->cut || !(s->more >= 1.0f) ? m : LanTo(s->more, m, dt, LAN_BODY_S);
        if (!in->scene && s->more < 1.001f) s->more = 1.0f;
    }
    o->r = s->reach * s->more * LanBreath(s->clock, f);
    w = LanSmooth(s->on) * LanFlicker(s->clock, f) * LanStrength(s->reach);  // v3.91.2 LANT2: + the strength
    if (s->bright > 0.0f && s->bright != 1.0f) {  // v4.7.0 BARS
        float k = s->bright;
        o->r *= LanBrighter(s->reach, &k), w *= k;
    }
    for (i = 0; i < 3; ++i) o->rgb[i] = kLanRgb[i] * w;
    o->on = 1;
}

// ---------------------------------------------------------------- her shadow
// The game throws a closed mesh away from one light. A light INSIDE a limb would put the whole room in shadow, so the light her shadow is thrown
// from keeps clear of her legs, trunk and arms (capsules between her bones, wide enough for Henry): moved out sideways, never up or down.
typedef struct { float a[3], b[3], r; } LanCap;
static void LanClear(float p[3], const LanCap *c, int n, const float mid[3])  // mid: her middle, the way out when the light is on a bone
{
    int pass, i, k;
    for (pass = 0; pass < 4; ++pass) {
        int moved = 0;
        for (i = 0; i < n; ++i) {
            float ab[3], q[3], l = 0.0f, t = 0.0f, dy, h, need, x, z;
            for (k = 0; k < 3; ++k) ab[k] = c[i].b[k] - c[i].a[k], l += ab[k] * ab[k], t += (p[k] - c[i].a[k]) * ab[k];
            t = l > 1.0f ? LanSat(t / l) : 0.0f;
            for (k = 0; k < 3; ++k) q[k] = c[i].a[k] + t * ab[k];
            dy = p[1] - q[1], x = p[0] - q[0], z = p[2] - q[2], h = sqrtf(x * x + z * z);
            if (!(fabsf(dy) < c[i].r)) continue;
            need = sqrtf(c[i].r * c[i].r - dy * dy);
            if (!(h < need - 0.01f)) continue;
            if (h < 1.0f) x = p[0] - mid[0], z = p[2] - mid[2], h = sqrtf(x * x + z * z);
            if (h < 1.0f) x = 1.0f, z = 0.0f, h = 1.0f;
            p[0] = q[0] + x / h * need, p[2] = q[2] + z / h * need, moved = 1;
        }
        if (!moved) return;
    }
}
// How dark the inside of the shadows is (0 .. 1). b: what the Darkness leaves of the room's light (dark_sim.h DsLook.b): the more, the less of the
// light the lantern can take away; lamp: the pool of the room's lamps at her place 0 .. 1; pitch 0 .. 1: no other light at all
static float LanDeep(float b, float pitch, float lamp)
{
    const float s = 0.75f - 0.25f * LanSat((b - 0.32f) / 0.68f) - 0.30f * LanSat(lamp) * (1.0f - LanSat(pitch));
    return s + (0.95f - s) * LanSat(pitch);
}
typedef struct { int on; float A, col; int spare; float fig; } LanMix;  // on 0: the game's own; A the inside, col: the share of the stage's shadow colour that is kept
// v3.93.1 BODY: spare: figures are marked in the stencil, fig: the inside on them. The lantern's shadow takes away the lantern's light, and what a
// figure has on the side away from it is not the lantern's: it is what the room throws back (dark_body_sim.h DrbFillOf)
// The marks. 0x80 on a figure's pixels; the game counts its volumes up and down over it (always far fewer than 64), so the top two bits say
// figure (01, 10) or not (00, 11), and the lower seven whether a shadow is there
#define LAN_MARK 0x80u
#define LAN_MARK_TOP 0xC0u
#define LAN_MARK_COUNT 0x7Fu
static int LanMarked(unsigned st) { st &= LAN_MARK_TOP; return st == 0x40u || st == 0x80u; }
// which pictures: the figures' own lamps out (Pitch Black), or no shadows but the lantern's. Below Pitch Black, where the game draws shadows
// too, there is one mask for both: as it was. casts: she throws hers from the lantern
static int LanSparing(int casts, int real, float pitch) { return casts ? pitch > 0.0f || !real : real && pitch >= 0.5f; }
static float LanOnFigures(float A, int real, float pitch) { return real ? A * (1.0f - LanSat(pitch)) : 0.0f; }
// One mask holds all shadows of the picture, so there is one strength. While the lantern comes, the game's shadow fades out, her shadow changes to
// the lantern at the half (nothing to be seen then) and fades in. stock: the inside without the lantern; real 0: the game draws none here
// share: Shadow Darkness (0 .. 1; its normal 85 % is LanDeep as it stands)
#define LAN_SHARE_DEF 0.85f
static int LanTurned(float on, int real) { return on > 0.0f && (!real || on >= 0.5f); }  // her shadow falls away from the lantern now
static float LanInside(float on, int real, float stock, float share, float deep)
{
    float a = deep * share / LAN_SHARE_DEF;
    if (a > 0.95f) a = 0.95f;
    if (real && a < stock) a = stock;
    if (!real) return a * LanSmooth(on);
    return on < 0.5f ? stock * (1.0f - LanSmooth(2.0f * on)) : a * LanSmooth(2.0f * on - 1.0f);
}
// The game's two copies of its mask (alpha a each) for an inside of A: the stage's alpha operation (4: x 1, 5: x 2, 6: x 4) and the factor's byte
static unsigned LanCopies(int tfAlpha, float A, int *op)
{
    const float a = (float)(tfAlpha > 255 ? 255 : tfAlpha < 1 ? 1 : tfAlpha) / 255.0f;
    float s = (1.0f - sqrtf(1.0f - LanSat(A))) / a;
    *op = s <= 1.0f ? 4 : s <= 2.0f ? 5 : 6;
    s = s / (*op == 4 ? 1.0f : *op == 5 ? 2.0f : 4.0f) * 255.0f + 0.5f;
    return s >= 255.0f ? 255u : (unsigned)s;
}
#endif
