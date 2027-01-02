// dark_sim.h - v3.91 DARK: the true Darkness, pure rules (test\dark_sim_test.c). No Windows, no device, no game address.
//
// The game's rooms, doors and props carry their light in the vertex colour (baked), and one vertex shader hands it straight on
// (`mov oD0, v1`, the game's shader table entry 0x5EAFD0). Darkness puts a curve on that light BEFORE it meets the texture:
//   out = baked x f,   f = b + (k - b) h,   then where the player's own light is: f = f + (own - f) c
//   b    what stays of the light away from every lamp, k what stays of a light source (baked pool or lamp), own = 1: placed candles
//   h    the larger of the curve on the baked light (0 at the room's median, 1 at its brightest 3 %) and the lamps' pools
//   c    the candles' pools
// So weak light sinks into black, lamps dim with every step but stay lamps, and a Holy Candle keeps its full light at every step.
// Rooms whose vertex light is flat (Room 302 and a few more: the light is painted into their pictures) give the curve nothing to hold
// on to: there the pools come from the game's own light list. The same goes for a door or prop with one flat colour in any room.
// The user's decisions (2026-12-25 / 26): Off, Low, Medium, High, Ultra; lamps keep 88 / 68 / 48 / 30 % and their glow, haze and light
// sprites the same; candles and the muzzle flash keep everything; people and monsters are as black as the room and lit by its pools.
#ifndef DARK_SIM_H
#define DARK_SIM_H
#include <math.h>
#include <string.h>

// ---------------------------------------------------------------- the steps
// v4.7.0 BARS: the row is a bar, 0 to 100 % in steps of 5: a step here is 5 %. The six steps of v3.91 .. v4.6 are 0, 20, 40, 60, 80 and 100 %, with
// their numbers to the bit; between them the look lies evenly between its two neighbours (DsMix1)
#define DS_WAS 4         // so many steps of today are one of then
#define DS_PCT 5         // percent a step
enum { DS_OFF = 0, DS_LOW = 1 * DS_WAS, DS_MEDIUM = 2 * DS_WAS, DS_HIGH = 3 * DS_WAS, DS_ULTRA = 4 * DS_WAS, DS_PITCH = 5 * DS_WAS, DS_N };  // v3.91 b3: + Pitch Black
// the ini's words: the old names where a step has one (so v4.6.0 and earlier can read it too), else the percent
static const char *const kDsName[DS_N] = { "Off", "5%", "10%", "15%", "Low", "25%", "30%", "35%", "Medium", "45%", "50%", "55%", "High", "65%", "70%", "75%",
                                           "Ultra", "85%", "90%", "95%", "Pitch Black" };
typedef struct { float b, k, own, fog, pitch; } DsLook;  // v3.91 b3: pitch 1: no light of the world at all; the player's own lights ADD theirs
#define DS_BTW(a, z, j) ((a) + ((z) - (a)) * (0.25f * (j)))
#define DS_ROW4(b0, k0, f0, b1, k1, f1) { b0, k0, 1.0f, f0 }, { DS_BTW(b0, b1, 1), DS_BTW(k0, k1, 1), 1.0f, DS_BTW(f0, f1, 1) }, \
    { DS_BTW(b0, b1, 2), DS_BTW(k0, k1, 2), 1.0f, DS_BTW(f0, f1, 2) }, { DS_BTW(b0, b1, 3), DS_BTW(k0, k1, 3), 1.0f, DS_BTW(f0, f1, 3) }
static const DsLook kDsLook[DS_N] = {  // THE tuning table, one line a step of v3.91: b and k the user's (k: 2026-12-26, "variant A"); fog: for unit D6
    DS_ROW4(1.00f, 1.00f, 1.00f,  0.60f, 0.88f, 0.70f),
    DS_ROW4(0.60f, 0.88f, 0.70f,  0.32f, 0.68f, 0.42f),
    DS_ROW4(0.32f, 0.68f, 0.42f,  0.14f, 0.48f, 0.20f),
    DS_ROW4(0.14f, 0.48f, 0.20f,  0.03f, 0.30f, 0.06f),
    DS_ROW4(0.03f, 0.30f, 0.06f,  0.00f, 0.00f, 0.00f),  // (up to 95 % her own light gives the baked light back, as at Ultra; only 100 % adds its own)
    { 0.00f, 0.00f, 1.0f, 0.00f, 1.0f },
};
#define DS_EASE_S 0.5f    // a change of step eases over this time
static int DsLevel(int v) { return v > DS_OFF && v < DS_N ? v : DS_OFF; }
// v3.101.1 SCENE: a cutscene is no darker than this step, whatever the row says (the user, 2026-12-28: "Yes, brighter"). Its shots are often out of
// reach of the player's light: at Pitch Black scene 27 was black for 47 s and 28 for 9 s, and at Medium the speaker of 27 still had no shape. All steps above
// it, not Pitch Black alone: else High would be darker there than Pitch Black. Seen in the play test LIVE31011: Low.
#define DS_SCENE_MOST DS_LOW
static int DsSceneStep(int step, int scene) { return scene && step > DS_SCENE_MOST ? DS_SCENE_MOST : step; }
static int DsSceneNow(int was, int phase) { return phase == 1 ? 1 : phase == 0 ? 0 : was; }  // the pause and other overlays: what stands behind them
static int DsParse(const char *s)  // an ini word (case and spaces ignored), its old number or a percent; -1 = not a value
{
    char t[12];
    int n = 0, v, i;
    if (!s) return -1;
    for (; *s; ++s) {
        if (*s == ' ' || *s == '\t') continue;
        if (n >= (int)sizeof t - 1) return -1;
        t[n++] = (char)(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s);
    }
    t[n] = 0;
    if (n == 1 && t[0] >= '0' && t[0] <= '5') return (t[0] - '0') * DS_WAS;  // (one digit without a % sign: the steps of v3.91 .. v4.6)
    {   // v4.7.0 BARS: a percent, with or without its sign (one digit needs it): the nearest step
        for (v = i = 0; i < n && i < 4 && t[i] >= '0' && t[i] <= '9'; ++i) v = 10 * v + t[i] - '0';
        if (i && ((i == n && n > 1) || (i == n - 1 && t[i] == '%'))) return v <= 100 ? (v + DS_PCT / 2) / DS_PCT : -1;
    }
    for (v = 0; v < DS_N; ++v) {
        const char *w = kDsName[v];
        for (i = 0; *w; ++w) {
            if (*w == ' ') continue;  // v3.91 PITCH: "Pitch Black" (t has no spaces)
            if (t[i] != (char)(*w | 32)) break;
            ++i;
        }
        if (!*w && !t[i]) return v;
    }
    return -1;
}
// the old row's value ([ScreenEffects] Darkness: 0 Off, 1 Low, 2 High, 3 Pitch Black) -> the nearest new step (the old
// "High" is as dark as the new Medium, so the old key cannot simply be read again)
static int DsFromOld(int old) { return old == 1 ? DS_LOW : old == 2 ? DS_MEDIUM : old == 3 ? DS_ULTRA : DS_OFF; }
static int DsFromOldWord(const char *s)  // v3.91 DROW: ... by the old row's ini word (case ignored); -1 = not one of its words
{
    static const char *const kDsOldWord[4] = { "Off", "Low", "High", "Pitch Black" };
    int v;
    for (v = 0; s && v < 4; ++v)
        if (!_stricmp(s, kDsOldWord[v])) return DsFromOld(v);
    return -1;
}

// the look on its way from one step to another: t 0 .. 1 (linear; exactly the step at the end)
// v3.91 PITCH: to or from Pitch Black in two halves, so that pitch > 0 always means b = k = 0: first the world's light goes out, then the
// player's own lights change from giving back the baked light to adding theirs (and the other way round). So no part ever needs both at once
static DsLook DsMix1(const DsLook *a, const DsLook *z, float t)
{
    DsLook o;
    if (!(t > 0.0f)) return *a;
    if (t >= 1.0f) return *z;
    o.b = a->b + (z->b - a->b) * t, o.k = a->k + (z->k - a->k) * t;
    o.own = a->own + (z->own - a->own) * t, o.fog = a->fog + (z->fog - a->fog) * t;
    o.pitch = a->pitch + (z->pitch - a->pitch) * t;
    return o;
}
static DsLook DsMix(const DsLook *a, const DsLook *z, float t)
{
    DsLook mid;
    if (a->pitch == z->pitch || !(t > 0.0f) || t >= 1.0f) return DsMix1(a, z, t);
    mid = z->pitch > a->pitch ? *z : *a;
    mid.pitch = z->pitch > a->pitch ? a->pitch : z->pitch;
    return t < 0.5f ? DsMix1(a, &mid, 2.0f * t) : DsMix1(&mid, z, 2.0f * t - 1.0f);
}
static int DsPlain(const DsLook *l) { return l->b == 1.0f && l->k == 1.0f && l->own == 1.0f && l->fog == 1.0f && l->pitch == 0.0f; }

// ---------------------------------------------------------------- the rule
static float DsSat(float x) { return x > 0.0f ? x < 1.0f ? x : 1.0f : 0.0f; }  // (not a number: 0)
static float DsMax3(float r, float g, float b) { const float m = r > g ? r : g; return m > b ? m : b; }
#define DS_SHINES 2         // DsStats.flat: the whole part is seen as a light (what lies outside a window): f = k
typedef struct { float lo, hi; int flat; } DsStats;  // the room's median and brightest 3 % of the baked light (0 .. 1)
#define DS_FLAT 0.2f       // hi - lo below this: the baked light says nothing
// the curve's two numbers: x = sat(m scale + offset); flat: 0 everywhere
static void DsCurveK(const DsStats *s, float *scale, float *offset)
{
    const float d = s->hi - s->lo;
    *scale = 0.0f, *offset = s->flat == DS_SHINES ? 1.0f : 0.0f;
    if (s->flat || !(d > 0.01f)) return;
    *scale = 1.0f / d, *offset = -s->lo / d;
}
static float DsCurve(const DsStats *s, float m)  // m: the largest of the vertex's three colours; monotonic, 0 and level at the median
{
    float a, o, x;
    DsCurveK(s, &a, &o);
    x = DsSat(m * a + o);
    return x * x * (1.5f - 0.5f * x);
}
typedef struct { float p[3], r, s; int own; float rgb[3]; } DsLamp;  // place (world), the pool's reach, strength 0 .. 1, own: the player's candle; v3.91 PITCH: rgb, the colour it adds at Pitch Black
#define DS_CORE 1.6f        // round 2: a pool is full in its middle (to 0.46 of its reach), so a shade by its lamp keeps the lamp's own share
static float DsPool(const DsLamp *l, const float *p)   // 1 round the lamp, 0 from its reach on, level at both ends
{
    const float x = (p[0] - l->p[0]) / l->r, y = (p[1] - l->p[1]) / l->r, z = (p[2] - l->p[2]) / l->r, q = 1.0f - (x * x + y * y + z * z);
    if (!(q > 0.0f)) return 0.0f;
    return (q * q * DS_CORE < 1.0f ? q * q * DS_CORE : 1.0f) * l->s;
}
// f from h (baked pools and lamps) and c (candles)
static float DsFactor(const DsLook *l, float h, float c)
{
    const float f = l->b + (l->k - l->b) * h;
    return f + (l->own - f) * c;
}
static float DsAt(const DsLook *l, const DsStats *s, const DsLamp *lamp, int n, const float *p, float m)  // the whole rule at one point
{
    float h = DsCurve(s, m), c = 0.0f;
    int i;
    for (i = 0; i < n; ++i) {
        const float q = DsPool(&lamp[i], p);
        if (lamp[i].own) c = q > c ? q : c;
        else h = q > h ? q : h;
    }
    return DsFactor(l, h, c);
}
// For the later units. D5, people and monsters: ambient, direction and camera light x DsBody at the body's place (every listed lamp,
// flat room or not: a body has no baked light); black as the room away from light, lit by a pool in it. Point lights stay.
static float DsBody(const DsLook *l, const DsLamp *lamp, int n, const float *p)
{
    static const DsStats none = { 0.0f, 0.0f, 1 };
    return DsAt(l, &none, lamp, n, p, 0.0f);
}
// D6: lamp glow, haze and additive light sprites x k; those of the player (candles, muzzle flash) x own. The fog's colour x fog.
static float DsGlow(const DsLook *l, int own) { return own ? l->own : l->k; }

// v3.91 b3: the light the player carries (the lantern): worked out once a picture by lantern.inc LanFrame, read by the rooms' shader and
// the figures. It ADDS light at every step: colour x (1 - d^2 / r^2)^2. rgb holds strength and flicker already; on 0: there is none
typedef struct { int on; float p[3], r, rgb[3], her; } DsCarry;  // v3.95.1 FRONT: her: its share on who carries it (0: DRB_SELF)
// v3.91 PITCH: is it one we can draw (0: treated as none)
static int DsCarryOk(const DsCarry *c)
{
    int i;
    if (!c->on || !(c->r > 1.0f && c->r < 1.0e5f)) return 0;
    for (i = 0; i < 3; ++i) if (!(fabsf(c->p[i]) < 1.0e6f) || !(c->rgb[i] >= 0.0f && c->rgb[i] < 16.0f)) return 0;
    return 1;
}
static float DsCarryPool(const DsCarry *c, const float *p)
{
    const float x = (p[0] - c->p[0]) / c->r, y = (p[1] - c->p[1]) / c->r, z = (p[2] - c->p[2]) / c->r, q = 1.0f - (x * x + y * y + z * z);
    return q > 0.0f ? q * q : 0.0f;
}
static int DsCarryHits(const DsCarry *c, const float *mn, const float *mx)  // does it reach a part's box (mn NULL: no box, yes)
{
    float d = 0.0f;
    int i;
    for (i = 0; mn && i < 3; ++i) {
        const float v = c->p[i] < mn[i] ? mn[i] - c->p[i] : c->p[i] > mx[i] ? c->p[i] - mx[i] : 0.0f;
        d += v * v;
    }
    return d < c->r * c->r;
}
// v3.91 PITCH: the whole rule for a colour, as the shaders below draw it. src: the light the game gives this place (baked, or what it made of its
// lights); base: the baked one, for the curve. out = src x f + own light x pitch + carried light. The player's own lights: the brightest of
// each colour channel counts (as their pools do at the other steps), so two candles side by side do not turn white
static void DsLit(const DsLook *l, const DsStats *s, const DsLamp *lamp, int n, const DsCarry *carry, const float *p, const float *src, const float *base, float *out)
{
    float add[3] = { 0.0f, 0.0f, 0.0f }, f, c = 0.0f;
    int i, k;
    if (l->pitch > 0.0f) {
        for (i = 0; i < n; ++i) {
            const float q = lamp[i].own ? DsPool(&lamp[i], p) : 0.0f;
            if (q > c) c = q;
            for (k = 0; q > 0.0f && k < 3; ++k) if (q / lamp[i].s * lamp[i].rgb[k] * l->pitch > add[k]) add[k] = q / lamp[i].s * lamp[i].rgb[k] * l->pitch;
        }
        f = l->own * (1.0f - l->pitch) * c;
    } else f = DsAt(l, s, lamp, n, p, DsMax3(base[0], base[1], base[2]));
    c = carry && DsCarryOk(carry) ? DsCarryPool(carry, p) : 0.0f;
    for (k = 0; k < 3; ++k) out[k] = src[k] * f + add[k] + (c > 0.0f ? c * carry->rgb[k] : 0.0f);
}

// ---------------------------------------------------------------- the lamps
#define DS_LAMPS 8          // for one part at a time (Room 302: 7 lamps and 2 windows, and its parts span the whole flat)
#define DS_LIST 72          // in a room: the game's 32 lights + 32 candles + windows
#define DS_REACH 0.65f      // a listed light's pool: this share of its range (six views of Room 302: with the full middle as bright as the picture the user chose)
#define DS_CANDLE_R 400.0f  // a fresh candle's pool
static const float kDsCandleRgb[3] = { 0.80f, 0.58f, 0.36f };  // v3.91 PITCH: a candle's light at Pitch Black: warmer and a little weaker than the game's Torch (.89 / .67 / .54)
// a light of the game's list: its colour (0 .. 1) and the end of its range. 0 = gives no pool (out, or nonsense)
static int DsFromLight(const float *pos, const float *rgb, float range, DsLamp *o)
{
    const float c = DsMax3(rgb[0], rgb[1], rgb[2]);
    if (!(range > 1.0f && range < 1.0e6f) || !(c > 0.004f && c < 1.0e4f)) return 0;
    if (!(fabsf(pos[0]) < 1.0e6f && fabsf(pos[1]) < 1.0e6f && fabsf(pos[2]) < 1.0e6f)) return 0;
    memcpy(o->p, pos, 12);
    o->r = range * DS_REACH, o->s = DsSat(c * 4.0f), o->own = 0;  // (a light that an event fades out takes its pool along)
    {   // v3.91 PITCH: its live colour; brighter than 1: the same hue at 1
        const float m = c > 1.0f ? 1.0f / c : 1.0f;
        int i;
        for (i = 0; i < 3; ++i) o->rgb[i] = rgb[i] > 0.0f ? rgb[i] * m : 0.0f;
    }
    return 1;
}
// the player's own light in the game's list (a burning Torch, the stun gun's zap): like a placed candle, its pool never larger than a fresh one's
static int DsFromOwn(const float *pos, const float *rgb, float range, DsLamp *o)
{
    if (!DsFromLight(pos, rgb, range, o)) return 0;
    if (o->r > DS_CANDLE_R) o->r = DS_CANDLE_R;
    o->own = 1;
    return 1;
}
static int DsFromCandle(const float *pos, float burn, DsLamp *o)  // burn: 0 fresh .. 100 gone; the pool shrinks with it
{
    const float left = 1.0f - DsSat(burn / 100.0f);
    if (!(fabsf(pos[0]) < 1.0e6f && fabsf(pos[1]) < 1.0e6f && fabsf(pos[2]) < 1.0e6f)) return 0;
    memcpy(o->p, pos, 12);
    o->r = DS_CANDLE_R * (0.55f + 0.45f * left), o->s = 1.0f, o->own = 1;
    memcpy(o->rgb, kDsCandleRgb, 12);
    return 1;
}
// a box (min, max) through a world matrix (row vectors, 16 floats; NULL: none) -> the box around it
static void DsBox(const float *mn, const float *mx, const float *w, float *omn, float *omx)
{
    int i, j;
    for (i = 0; i < 3; ++i) {
        float c, e = 0.0f;
        if (!w) {
            omn[i] = mn[i], omx[i] = mx[i];
            continue;
        }
        c = w[12 + i];
        for (j = 0; j < 3; ++j) c += 0.5f * (mn[j] + mx[j]) * w[4 * j + i], e += 0.5f * (mx[j] - mn[j]) * fabsf(w[4 * j + i]);
        omn[i] = c - e, omx[i] = c + e;
    }
}
// The two rooms of Room 302 with windows (baked flat: nothing in the data says "window" to the PC game; the panes are in the part list it
// never draws, files rl00a .. h and rl01a .. c). Walls: the room without what lies outside; window: 60 units inside the pane, low, so that
// the pool falls on the floor below it. No inner wall is nearer than DS_WINDOW_R. The kitchen, bathroom and laundry have no window.
#define DS_WINDOW_R 300.0f
typedef struct { int room; float mn[3], mx[3], win[2][3]; } DsHome;
static const DsHome kDsHome[2] = {
    { 1, { -640, -480, -895 }, { 1290, 0, 897 }, { { 635, -230, -860 }, { 899, -230, -860 } } },  // living room, kitchen, hall
    { 2, { -164, -480, -895 }, {  660, 0,  86 }, { { 152, -230, -845 }, { 415, -230, -845 } } },  // bedroom
};
static const DsHome *DsHomeOf(int stage, int room)
{
    int i;
    for (i = 0; i < 2; ++i) if ((stage == 1 || stage == 0x0A) && kDsHome[i].room == room) return &kDsHome[i];
    return NULL;
}
// a box (world) that is seen through a window, not in the room: far past a wall, or high above (the street of the "look out" event)
static int DsOutside(const DsHome *h, const float *mn, const float *mx)
{
    return h && (mn[0] < h->mn[0] - 250 || mx[0] > h->mx[0] + 250 || mn[2] < h->mn[2] - 250 || mx[2] > h->mx[2] + 250 || mn[1] < h->mn[1] - 250);
}
static int DsFromWindow(const DsHome *h, int i, DsLamp *o)
{
    memcpy(o->p, h->win[i], 12);
    o->r = DS_WINDOW_R, o->s = 1.0f, o->own = 0, o->rgb[0] = o->rgb[1] = o->rgb[2] = 0.0f;
    return 1;
}
// the lamps that matter most for a part: those whose pool is strongest at the nearest point of its box, at most DS_LAMPS, strongest
// first; useLamps 0: candles only (a room with its light in the vertices). mn NULL: no box, every reach counts. Candles go first at a tie
static int DsPick(const DsLamp *l, int n, const float *mn, const float *mx, int useLamps, int out[DS_LAMPS])
{
    float best[DS_LAMPS];
    int i, j, k = 0;
    for (i = 0; i < n; ++i) {
        float q[3], v;
        if (!l[i].own && !useLamps) continue;
        for (j = 0; j < 3; ++j) q[j] = !mn || (l[i].p[j] >= mn[j] && l[i].p[j] <= mx[j]) ? l[i].p[j] : l[i].p[j] < mn[j] ? mn[j] : mx[j];
        v = DsPool(&l[i], q) * (l[i].own ? 1.01f : 1.0f);
        if (!(v > 0.0f)) continue;
        for (j = k; j > 0 && best[j - 1] < v; --j)
            if (j < DS_LAMPS) best[j] = best[j - 1], out[j] = out[j - 1];
        if (j < DS_LAMPS) best[j] = v, out[j] = i;
        if (k < DS_LAMPS) ++k;
    }
    return k;
}

// ---------------------------------------------------------------- D4: a room's statistics, from the model in memory (or in its file)
// Model (0xFC030001): list offsets at +8 / +0xC / +0x10 -> { count, offset of the first part }; part: +0 next, +8 draw record, +0x18 matrix
// index; draw record: +0x20 indices, +0x24 vertices, +0x68 stride (24), +0x74 index offset, +0x78 vertex offset (from +0x28). A vertex:
// place, colour (+12), texture place. One triangle strip per part. The light of a triangle = the mean of its corners' largest colour,
// weighted by its area; triangles 700 units long or more do not count (backdrops, streets), unless there is nothing else.
#define DS_MAGIC 0xFC030001u
#define DS_BIG 700.0f
typedef struct { double w[256], big[256], area, bigArea; int parts, tris, bad; } DsHist;
static int DsI(const unsigned char *p) { int v; memcpy(&v, p, 4); return v; }
static float DsF(const unsigned char *p) { float v; memcpy(&v, p, 4); return v; }
typedef struct { const unsigned char *vtx; const unsigned short *idx; int nv, ni; } DsMesh;
static int DsMeshOf(const unsigned char *part, DsMesh *m)
{
    const unsigned char *r = part + DsI(part + 8);
    m->ni = DsI(r + 0x20), m->nv = DsI(r + 0x24);
    if (DsI(r + 0x68) != 24 || m->nv < 3 || m->nv > 65536 || m->ni < 3 || m->ni > 1 << 20) return 0;
    m->idx = (const unsigned short *)(r + DsI(r + 0x74)), m->vtx = r + 0x28 + DsI(r + 0x78);
    return 1;
}
static int DsLightOf(const unsigned char *v) { const int b = v[12], g = v[13], r = v[14], m = r > g ? r : g; return m > b ? m : b; }
static void DsScan(const unsigned char *model, DsHist *h)
{
    int li, i, k;
    if ((unsigned)DsI(model) != DS_MAGIC) return;
    for (li = 0; li < 2; ++li) {  // (v4.0.0: a third list IS drawn in 40 rooms, 0x422D10; a room's darkness is measured without it, as before)
        const int o = DsI(model + 8 + 4 * li);
        const unsigned char *p;
        int left;
        if (!o || (left = DsI(model + o)) <= 0) continue;
        for (p = model + o + DsI(model + o + 4); left > 0 && h->parts < 8192; --left) {
            const int next = DsI(p);
            DsMesh m;
            ++h->parts;
            if (!DsMeshOf(p, &m)) ++h->bad;
            else
                for (i = 0; i + 2 < m.ni; ++i) {
                    const unsigned short *t = m.idx + i;
                    const unsigned char *v[3];
                    float a[3], b[3], x, y, z, d = 0.0f, ar;
                    int l;
                    if (t[0] == t[1] || t[1] == t[2] || t[0] == t[2]) continue;
                    if (t[0] >= m.nv || t[1] >= m.nv || t[2] >= m.nv) {
                        ++h->bad;
                        break;
                    }
                    for (k = 0; k < 3; ++k) v[k] = m.vtx + 24 * t[k];
                    for (k = 0; k < 3; ++k) {
                        const float p0 = DsF(v[0] + 4 * k), p1 = DsF(v[1] + 4 * k), p2 = DsF(v[2] + 4 * k);
                        float lo = p0, hi = p0;
                        lo = p1 < lo ? p1 : lo, lo = p2 < lo ? p2 : lo, hi = p1 > hi ? p1 : hi, hi = p2 > hi ? p2 : hi;
                        a[k] = p1 - p0, b[k] = p2 - p0, d += (hi - lo) * (hi - lo);
                    }
                    x = a[1] * b[2] - a[2] * b[1], y = a[2] * b[0] - a[0] * b[2], z = a[0] * b[1] - a[1] * b[0];
                    ar = 0.5f * sqrtf(x * x + y * y + z * z);
                    if (!(ar > 0.0f && ar < 1.0e12f)) continue;
                    l = (DsLightOf(v[0]) + DsLightOf(v[1]) + DsLightOf(v[2]) + 1) / 3;
                    ++h->tris;
                    if (d < DS_BIG * DS_BIG) h->w[l] += ar, h->area += ar;
                    else h->big[l] += ar, h->bigArea += ar;
                }
            if (!next) break;
            p += next;
        }
    }
}
static float DsShare(const double *w, double all, double q)  // the light below which the share q of the surface lies (0 .. 1)
{
    double c = 0.0;
    int i;
    for (i = 0; i < 255; ++i)
        if ((c += w[i]) >= q * all) break;
    return (float)i / 255.0f;
}
static DsStats DsStatsOf(const DsHist *h)
{
    const int small_ = h->area > 0.0;
    const double *w = small_ ? h->w : h->big, all = small_ ? h->area : h->bigArea;
    DsStats s = { 0.0f, 0.0f, 1 };
    if (!(all > 0.0)) return s;
    s.lo = DsShare(w, all, 0.5), s.hi = DsShare(w, all, 0.97);
    s.flat = s.hi - s.lo < DS_FLAT;
    return s;
}
// a part that is not the room's (doors, props, furniture of events): the darkest and brightest vertex. One flat colour (many props are
// all 0xC0C0C0) would stand out as a lamp in a dark room: such a part is treated as in a flat room, by the listed lamps alone
#define DS_PART_FLAT 0.1f
static int DsPartFlat(const unsigned char *part, float *lo, float *hi)
{
    DsMesh m;
    int i, a = 255, z = 0;
    *lo = *hi = 0.0f;
    if (!DsMeshOf(part, &m)) return 1;
    for (i = 0; i < m.nv; ++i) {
        const int l = DsLightOf(m.vtx + 24 * i);
        if (l < a) a = l;
        if (l > z) z = l;
    }
    *lo = (float)a / 255.0f, *hi = (float)z / 255.0f;
    return *hi - *lo < DS_PART_FLAT;
}

// what the curve holds on to for a part. own: it is the room's own; flat, lo, hi: DsPartFlat's (only read for a door, prop or event thing)
static DsStats DsOfPart(const DsStats *room, int own, int flat, float lo, float hi)
{
    DsStats s = *room;
    if (own || s.flat) return s;  // round 2: in a flat room a prop's brighter paint is no lamp either: it goes by the pools, as the walls beside it
    if (lo > s.lo) s.lo = lo;     // (a prop baked brighter than the room does not become a lamp)
    if (hi > s.hi) s.hi = hi;
    s.flat = flat || s.hi - s.lo < DS_FLAT;
    return s;
}

// ---------------------------------------------------------------- the shader: the game's own, with the rule added behind its colour (`mov oD0, v1`, or the lit rooms` `mad oD0, r2, c6, r3`)
// Built at run time from the exe's tokens, so the place, the fog and the texture coordinates stay the game's instruction by instruction
// (the same depth to the last bit). Ours stands at the end of the game's instructions, when nothing of theirs is needed any more but the
// colour: r1 .. r8 (r5 = the colour of a part the game lights, so only r5 must be free there) and c74 .. c91. The game's 121 room and prop
// shaders read nothing above c30. v3.91 PITCH: c92 and c93 are the carried light's, c72 and c73 Pitch Black's (see DS_K_*).
//   c74 .. c76  object -> world, three rows     c77 .. c84  a lamp each: -place / reach, 1 / reach
//   c85, c86 the lamps' strengths, c87, c88 the player's own lights'   c89 (curve scale, offset, 1.5, -0.5)   c90 (b, k - b, own, 1)
//   c91 (-g, g, 0, 1), g = the root of DS_CORE
#define DS_C0 74
#define DS_CN 18           // one upload; not 3 or 4 registers (the frame interpolation takes those for matrices)
#define DS_T_DST(ty, n, mask) (0x80000000u | (unsigned)(ty) << 28 | (unsigned)(mask) << 16 | (unsigned)(n))
#define DS_T_SRC(ty, n, sw) (0x80000000u | (unsigned)(ty) << 28 | (unsigned)(sw) << 16 | (unsigned)(n))
#define DS_NEG 0x01000000u
enum { DS_X = 0x00, DS_Y = 0x55, DS_Z = 0xAA, DS_W = 0xFF, DS_XYZW = 0xE4, DS_ZWZW = 0xEE };  // swizzles
enum { DS_MX = 1, DS_MY = 2, DS_MZ = 4, DS_MW = 8, DS_MXYZ = 7, DS_MALL = 15 };
enum { DS_MOV = 1, DS_ADD = 2, DS_MAD = 4, DS_MUL = 5, DS_DP3 = 8, DS_DP4 = 9, DS_MIN = 10, DS_MAX = 11 };
#define DS_RD(n, m) DS_T_DST(0, n, m)
#define DS_R(n, s) DS_T_SRC(0, n, s)
#define DS_V(n, s) DS_T_SRC(1, n, s)
#define DS_C(n, s) DS_T_SRC(2, DS_C0 + (n), s)
#define DS_OD0(m) DS_T_DST(5, 0, m)
#define DS_LAMP_OPS(i, b, m) DS_MAD, DS_RD(2, DS_MXYZ), DS_R(1, DS_XYZW), DS_C(3 + (i), DS_W), DS_C(3 + (i), DS_XYZW), \
                             DS_DP3, DS_RD(b, m), DS_R(2, DS_XYZW), DS_R(2, DS_XYZW)
#define DS_POOL_OPS(b) DS_MAD, DS_RD(b, DS_MALL), DS_R(b, DS_XYZW), DS_C(17, DS_X), DS_C(17, DS_Y), /* g (1 - (distance / reach)^2) */ \
                       DS_MAX, DS_RD(b, DS_MALL), DS_R(b, DS_XYZW), DS_C(17, DS_Z), DS_MUL, DS_RD(b, DS_MALL), DS_R(b, DS_XYZW), DS_R(b, DS_XYZW), \
                       DS_MIN, DS_RD(b, DS_MALL), DS_R(b, DS_XYZW), DS_C(17, DS_W)
#define DS_WIDEST(q) DS_MAX, DS_RD(q, DS_MX | DS_MY), DS_R(q, DS_XYZW), DS_R(q, DS_ZWZW), DS_MAX, DS_RD(q, DS_MX), DS_R(q, DS_X), DS_R(q, DS_Y)
static const unsigned kDsBlock[] = {
    DS_DP4, DS_RD(1, DS_MX), DS_V(0, DS_XYZW), DS_C(0, DS_XYZW),                        // r1 = the vertex in the world
    DS_DP4, DS_RD(1, DS_MY), DS_V(0, DS_XYZW), DS_C(1, DS_XYZW),
    DS_DP4, DS_RD(1, DS_MZ), DS_V(0, DS_XYZW), DS_C(2, DS_XYZW),
    DS_LAMP_OPS(0, 3, DS_MX), DS_LAMP_OPS(1, 3, DS_MY), DS_LAMP_OPS(2, 3, DS_MZ), DS_LAMP_OPS(3, 3, DS_MW),  // r3, r4 = (distance / reach)^2
    DS_LAMP_OPS(4, 4, DS_MX), DS_LAMP_OPS(5, 4, DS_MY), DS_LAMP_OPS(6, 4, DS_MZ), DS_LAMP_OPS(7, 4, DS_MW),
    DS_POOL_OPS(3), DS_POOL_OPS(4),                                                      // the eight pools
    DS_MUL, DS_RD(6, DS_MALL), DS_R(3, DS_XYZW), DS_C(11, DS_XYZW),
    DS_MUL, DS_RD(7, DS_MALL), DS_R(3, DS_XYZW), DS_C(13, DS_XYZW),
    DS_MUL, DS_RD(3, DS_MALL), DS_R(4, DS_XYZW), DS_C(12, DS_XYZW),
    DS_MUL, DS_RD(4, DS_MALL), DS_R(4, DS_XYZW), DS_C(14, DS_XYZW),
    DS_MAX, DS_RD(6, DS_MALL), DS_R(6, DS_XYZW), DS_R(3, DS_XYZW), DS_WIDEST(6),         // r6.x = h of the lamps
    DS_MAX, DS_RD(7, DS_MALL), DS_R(7, DS_XYZW), DS_R(4, DS_XYZW), DS_WIDEST(7),         // r7.x = c of the player's own
    DS_MAX, DS_RD(8, DS_MX), DS_V(1, DS_X), DS_V(1, DS_Y),                               // r8.x = the largest baked colour
    DS_MAX, DS_RD(8, DS_MX), DS_R(8, DS_X), DS_V(1, DS_Z),
    DS_MAD, DS_RD(8, DS_MY), DS_R(8, DS_X), DS_C(15, DS_X), DS_C(15, DS_Y),              // the curve: x = sat(m scale + offset)
    DS_MAX, DS_RD(8, DS_MY), DS_R(8, DS_Y), DS_C(17, DS_Z),
    DS_MIN, DS_RD(8, DS_MY), DS_R(8, DS_Y), DS_C(17, DS_W),
    DS_MAD, DS_RD(8, DS_MZ), DS_R(8, DS_Y), DS_C(15, DS_W), DS_C(15, DS_Z),
    DS_MUL, DS_RD(8, DS_MY), DS_R(8, DS_Y), DS_R(8, DS_Y),
    DS_MUL, DS_RD(8, DS_MY), DS_R(8, DS_Y), DS_R(8, DS_Z),                               // x x (1.5 - 0.5 x)
    DS_MAX, DS_RD(8, DS_MY), DS_R(8, DS_Y), DS_R(6, DS_X),                               // h
    DS_MAD, DS_RD(8, DS_MY), DS_R(8, DS_Y), DS_C(16, DS_Y), DS_C(16, DS_X),              // f = b + (k - b) h
    DS_ADD, DS_RD(8, DS_MZ), DS_C(16, DS_Z), DS_R(8, DS_Y) | DS_NEG,
    DS_MAD, DS_RD(8, DS_MY), DS_R(8, DS_Z), DS_R(7, DS_X), DS_R(8, DS_Y),                // f + (own - f) c
};
static const unsigned kDsEnd[2][7] = {  // the colour x f: the baked one, or (a part the game lights) what the game made of lights and baked
    { DS_MUL, DS_OD0(DS_MXYZ), DS_V(1, DS_XYZW), DS_R(8, DS_Y), DS_MOV, DS_OD0(DS_MW), DS_V(1, DS_W) },
    { DS_MUL, DS_OD0(DS_MXYZ), DS_R(5, DS_XYZW), DS_R(8, DS_Y), DS_MOV, DS_OD0(DS_MW), DS_R(5, DS_W) },
};
static const unsigned kDsLitColour[5] = { DS_MAD, DS_OD0(DS_MALL), DS_R(2, DS_XYZW), DS_T_SRC(2, 6, DS_XYZW), DS_R(3, DS_XYZW) };  // mad oD0, r2, c6, r3
#define DS_BLOCK_N ((int)(sizeof kDsBlock / sizeof kDsBlock[0]))
#define DS_BLOCK_OPS 51     // with the two of the end
// v3.91 PITCH: three programs from each of the game's shaders:
//   DS_K_ROOM   the rule above and nothing else: every part the carried light does not reach (the same tokens and constants as before)
//   DS_K_CARRY  the same rule, then + carried colour x (1 - d^2 / r^2)^2: 6 instructions more, all eight pools (the largest lit shader: 128 of 128)
//   DS_K_PITCH  while pitch > 0 (then b = k = 0, DsMix): no lamps, no curve; the player's own lights (up to eight, each with its colour) + the
//               carried one. w of a colour row: the share of the game's light that own light still gives back (0 at Pitch Black)
// c92 (-place / reach, 1 / reach), c93 colour; DS_K_PITCH: the eight colours in c72, c73, c85 .. c90. The exe writes c72, c73, c92 and c93 only as
// bone rows (0x428E84: three rows each from c34, end c94), like c74 .. c91
enum { DS_K_ROOM, DS_K_CARRY, DS_K_PITCH, DS_K_N };
#define DS_P0 72
#define DS_PN 22
static const int kDsFirst[DS_K_N] = { DS_C0, DS_C0, DS_P0 }, kDsRows[DS_K_N] = { DS_CN, DS_CN + 2, DS_PN };  // the one upload
static const int kDsColRow[DS_LAMPS] = { 0, 1, 13, 14, 15, 16, 17, 18 };  // from DS_P0
#define DS_CARRY_OPS DS_MAD, DS_RD(2, DS_MXYZ), DS_R(1, DS_XYZW), DS_C(18, DS_W), DS_C(18, DS_XYZW), \
                     DS_DP3, DS_RD(2, DS_MX), DS_R(2, DS_XYZW), DS_R(2, DS_XYZW), \
                     DS_ADD, DS_RD(2, DS_MX), DS_C(17, DS_W), DS_R(2, DS_X) | DS_NEG, \
                     DS_MAX, DS_RD(2, DS_MX), DS_R(2, DS_X), DS_C(17, DS_Z), DS_MUL, DS_RD(2, DS_MX), DS_R(2, DS_X), DS_R(2, DS_X), \
                     DS_MAD, DS_OD0(DS_MXYZ), DS_R(2, DS_X), DS_C(19, DS_XYZW), DS_R(6, DS_XYZW)
#define DS_OWN_OPS(r, sw, c) DS_MUL, DS_RD(7, DS_MALL), DS_R(r, sw), DS_C(c, DS_XYZW), DS_MAX, DS_RD(6, DS_MALL), DS_R(6, DS_XYZW), DS_R(7, DS_XYZW)
static const unsigned kDsEndCarry[2][33] = {
    { DS_MUL, DS_RD(6, DS_MXYZ), DS_V(1, DS_XYZW), DS_R(8, DS_Y), DS_CARRY_OPS, DS_MOV, DS_OD0(DS_MW), DS_V(1, DS_W) },
    { DS_MUL, DS_RD(6, DS_MXYZ), DS_R(5, DS_XYZW), DS_R(8, DS_Y), DS_CARRY_OPS, DS_MOV, DS_OD0(DS_MW), DS_R(5, DS_W) },
};
static const unsigned kDsPitch[] = {
    DS_DP4, DS_RD(1, DS_MX), DS_V(0, DS_XYZW), DS_C(0, DS_XYZW),
    DS_DP4, DS_RD(1, DS_MY), DS_V(0, DS_XYZW), DS_C(1, DS_XYZW),
    DS_DP4, DS_RD(1, DS_MZ), DS_V(0, DS_XYZW), DS_C(2, DS_XYZW),
    DS_LAMP_OPS(0, 3, DS_MX), DS_LAMP_OPS(1, 3, DS_MY), DS_LAMP_OPS(2, 3, DS_MZ), DS_LAMP_OPS(3, 3, DS_MW),
    DS_LAMP_OPS(4, 4, DS_MX), DS_LAMP_OPS(5, 4, DS_MY), DS_LAMP_OPS(6, 4, DS_MZ), DS_LAMP_OPS(7, 4, DS_MW),
    DS_POOL_OPS(3), DS_POOL_OPS(4),
    DS_MUL, DS_RD(6, DS_MALL), DS_R(3, DS_X), DS_C(-2, DS_XYZW),                         // r6 = the brightest own light, w: what it gives back
    DS_OWN_OPS(3, DS_Y, -1), DS_OWN_OPS(3, DS_Z, 11), DS_OWN_OPS(3, DS_W, 12),
    DS_OWN_OPS(4, DS_X, 13), DS_OWN_OPS(4, DS_Y, 14), DS_OWN_OPS(4, DS_Z, 15), DS_OWN_OPS(4, DS_W, 16),
};
static const unsigned kDsEndPitch[2][34] = {
    { DS_MAD, DS_RD(6, DS_MXYZ), DS_V(1, DS_XYZW), DS_R(6, DS_W), DS_R(6, DS_XYZW), DS_CARRY_OPS, DS_MOV, DS_OD0(DS_MW), DS_V(1, DS_W) },
    { DS_MAD, DS_RD(6, DS_MXYZ), DS_R(5, DS_XYZW), DS_R(6, DS_W), DS_R(6, DS_XYZW), DS_CARRY_OPS, DS_MOV, DS_OD0(DS_MW), DS_R(5, DS_W) },
};
static const struct { const unsigned *block; int n; const unsigned *end; int endN, ops; } kDsProg[DS_K_N] = {
    { kDsBlock, DS_BLOCK_N, kDsEnd[0], 7, DS_BLOCK_OPS },
    { kDsBlock, DS_BLOCK_N, kDsEndCarry[0], 33, DS_BLOCK_OPS + 6 },
    { kDsPitch, (int)(sizeof kDsPitch / sizeof kDsPitch[0]), kDsEndPitch[0], 34, 50 },
};
#define DS_SHADER_MAX 640
// the game's table 0x5EAFD0: which entry a number means for a part it lights (0x404F6C): 1 + kind + 6 (points + 5 directions). The game
// asks for kinds 4 and 5, 0 to 4 point lights, 0 or 3 directions: twenty shaders. -1 = another one
#define DS_LIT_N 20
static int DsLitEntry(unsigned id, int *slot)
{
    const int dir = (int)(id >> 8 & 15u), pt = (int)(id >> 4 & 15u), kind = (int)(id & 15u);
    if (id >> 12 != 0x20000u || (dir != 0 && dir != 3) || pt > 4 || (kind != 4 && kind != 5)) return -1;
    *slot = (dir ? 10 : 0) + 2 * pt + kind - 4;
    return 1 + kind + 6 * (pt + 5 * dir);
}
static int DsOpArgs(unsigned op)  // the parameters of a vs.1.1 instruction; -1 = one we do not know
{
    switch (op) {
    case 0: return 0;
    case 1: case 6: case 7: case 14: case 15: case 16: case 19: case 78: case 79: return 2;
    case 4: case 18: return 4;
    default: return op >= 2 && op <= 24 ? 3 : -1;
    }
}
// the game's shader (at most srcMax tokens) -> ours in out[DS_SHADER_MAX]: the number of tokens, or why not (negative):
// -1 not vs.1.1, -2 an unknown instruction or no end, -3 not exactly one colour written as we know it (`mov oD0, v1` or, for a part the game
// lights, `mad oD0, r2, c6, r3`), -4 it uses our registers or writes a colour in another way, -5 too long
static int DsBuildK(int kind, const unsigned *src, int srcMax, unsigned *out, int *ops)  // v3.91 PITCH: kind DS_K_*
{
    int i = 1, n = 0, movs = 0, count = 0, lit = 0, k;
    if (srcMax < 2 || src[0] != 0xFFFE0101u) return -1;
    out[n++] = src[0];
    for (;;) {
        unsigned t, op;
        int a;
        if (i >= srcMax) return -2;
        t = src[i], op = t & 0xFFFFu;
        if (t == 0x0000FFFFu) break;
        if (op == 0xFFFEu) {  // a comment
            i += 1 + (int)((t >> 16) & 0x7FFFu);
            continue;
        }
        if (t & 0xFFFF0000u || (a = DsOpArgs(op)) < 0 || i + a >= srcMax) return -2;
        if (op == DS_MOV && src[i + 1] == DS_OD0(DS_MALL) && src[i + 2] == DS_V(1, DS_XYZW)) {
            ++movs;  // (left out: the end writes it)
        } else if (op == DS_MAD && !memcmp(src + i, kDsLitColour, sizeof kDsLitColour)) {
            if (n + 6 > DS_SHADER_MAX) return -5;
            memcpy(out + n, kDsLitColour, sizeof kDsLitColour);
            out[n + 1] = DS_RD(5, DS_MALL);
            n += 5, ++count, ++movs, lit = 1;
        } else {
            for (k = 1; k <= a; ++k) {
                const unsigned r = src[i + k], ty = r >> 28 & 7u, nr = r & 0x1FFFu;
                if (!(r & 0x80000000u)) return -2;
                if ((ty == 0 && nr == 5) || (ty == 2 && (r & 0x2000u || nr >= DS_P0)) || (ty == 5 && nr == 0)) return -4;
            }
            if (n + a + 2 > DS_SHADER_MAX) return -5;
            memcpy(out + n, src + i, 4 * (size_t)(a + 1));
            n += a + 1, ++count;
        }
        i += a + 1;
    }
    if (movs != 1) return -3;
    count += kDsProg[kind].ops;
    if (count > 128 || n + kDsProg[kind].n + kDsProg[kind].endN + 1 > DS_SHADER_MAX) return -5;
    memcpy(out + n, kDsProg[kind].block, 4 * (size_t)kDsProg[kind].n), n += kDsProg[kind].n;
    memcpy(out + n, kDsProg[kind].end + lit * kDsProg[kind].endN, 4 * (size_t)kDsProg[kind].endN), n += kDsProg[kind].endN;
    out[n++] = 0x0000FFFFu;
    if (ops) *ops = count;
    return n;
}
static int DsBuild(const unsigned *src, int srcMax, unsigned *out, int *ops) { return DsBuildK(DS_K_ROOM, src, srcMax, out, ops); }
// the constants of one part. part / world: row-vector matrices (16 floats; NULL: none); lamp + pick: DsPick's choice
static void DsConsts(float c[DS_CN][4], const float *part, const float *world, const DsLook *l, const DsStats *s, const DsLamp *lamp, const int *pick, int n)
{
    int i, j, k;
    memset(c, 0, sizeof(float) * 4 * DS_CN);
    for (i = 0; i < 3; ++i)       // row i of the upload = column i of part x world
        for (j = 0; j < 4; ++j) {
            float v = 0.0f;
            if (part && world) {
                for (k = 0; k < 3; ++k) v += part[4 * j + k] * world[4 * k + i];
                if (j == 3) v += world[12 + i];
            } else {
                v = part ? part[4 * j + i] : world ? world[4 * j + i] : i == j ? 1.0f : 0.0f;
            }
            c[i][j] = v;
        }
    for (i = 0; i < n && i < DS_LAMPS; ++i) {
        const DsLamp *q = &lamp[pick[i]];
        for (j = 0; j < 3; ++j) c[3 + i][j] = -q->p[j] / q->r;
        c[3 + i][3] = 1.0f / q->r;
        c[(q->own ? 13 : 11) + i / 4][i & 3] = q->s;
    }
    DsCurveK(s, &c[15][0], &c[15][1]);
    c[15][2] = 1.5f, c[15][3] = -0.5f;
    c[16][0] = l->b, c[16][1] = l->k - l->b, c[16][2] = l->own, c[16][3] = 1.0f;
    c[17][1] = sqrtf(DS_CORE), c[17][0] = -c[17][1], c[17][3] = 1.0f;
}
// v3.91 PITCH: all rows from c72 for a program: kDsRows[kind] of them from c[kDsFirst[kind] - DS_P0] on go to the device
static void DsConstsK(int kind, float c[DS_PN][4], const float *part, const float *world, const DsLook *l, const DsStats *s, const DsLamp *lamp, const int *pick, int n, const DsCarry *carry)
{
    int i, j;
    DsConsts(c + 2, part, world, l, s, lamp, pick, n);
    if (kind == DS_K_ROOM) return;
    memset(c[20], 0, 32);
    if (carry && DsCarryOk(carry)) {
        for (j = 0; j < 3; ++j) c[20][j] = -carry->p[j] / carry->r, c[21][j] = carry->rgb[j];
        c[20][3] = 1.0f / carry->r;
    }
    if (kind != DS_K_PITCH) return;
    for (i = 0; i < DS_LAMPS; ++i) {
        float *const o = c[kDsColRow[i]];
        const DsLamp *const q = i < n ? &lamp[pick[i]] : NULL;
        for (j = 0; j < 3; ++j) o[j] = q && q->own ? q->rgb[j] * l->pitch : 0.0f;
        o[3] = q && q->own ? q->s * l->own * (1.0f - l->pitch) : 0.0f;
    }
}
// which program a part needs
static int DsKind(const DsLook *l, const DsCarry *carry, const float *mn, const float *mx)
{
    return l->pitch > 0.0f ? DS_K_PITCH : DsCarryOk(carry) && DsCarryHits(carry, mn, mx) ? DS_K_CARRY : DS_K_ROOM;
}
#endif
