// ================================================================ v3.86 U3: the health plus, the pure part
// The plus with its liquid, the chain (charge) ring, the regen effects and the player's curse ring, drawn with the Hst* functions
// of hudstyle_api.h only. No clock, no ini, no game memory, no Direct3D, no changing static: the caller hands everything in.
// Ported from the user's own Playable Eileen HUD (SH4EileenWeapons.cpp v1.30.0: HudStep, HudBuild, CrRingDraw), numbers kept.
// Test: test\hudplus_test.c (build_hudplus_test.cmd); pictures: test\hudplus_dump.c + tools\hudplus_render.py.
//
// How the host uses it (one HplState, kept from frame to frame, all zero at the start):
//   HplStep(&st, &tick);                the moving parts: eased liquid, flash, drops, panes, embers (every HUD frame, also hidden ones)
//   HplRest(&in, 1, 0); HplTake(&in, &st);   a clean input, then the state's values; then place, size, alpha, shake, curse
//   HplDraw(&batch, &look, &in);        between HstBegin and HstDraw; look.cells = the atlas is ready
//   HplSample(&batch, &look, box, &in); the same HUD centred in a box (the menu's HUD page, an Options preview); works with HplRest alone
// Units: the plus is drawn in "units" about its centre (arms +-28, chain ring radius 40); one unit = in.size x h / 448 pixels.
// HstLook.a already carries [HUD] Opacity: in.alpha is only the game's gauge fade.
#ifndef HUDPLUS_SIM_H
#define HUDPLUS_SIM_H
#include <math.h>
#include <string.h>
#include "hudstyle_api.h"
#include "hudset_fwd.h"   // HudHidden
#include "hudbars_sim.h"  // the curse ring's letters: HbGlyphOf, HbTinyWidth

#define HPL_PI 3.14159265f
#define HPL_E 28.0f                                   // the plus: arm length, arm half width, corner, inner blend, glass wall
#define HPL_H 9.6f
#define HPL_RC 3.6f
#define HPL_K 5.0f
#define HPL_WALL 1.7f
#define HPL_IN (HPL_E - HPL_WALL)                     // the inside's half height
#define HPL_RING_R 40.0f                              // the chain ring; OUT = its outer edge with the dark halo
#define HPL_RING_OUT 45.5f
#define HPL_EXT 49.0f                                 // nothing at rest reaches further from the centre than this (units)
#define HPL_DRIP_X 1.6f                               // the regen drip: stream x, inlet y, gravity and speed at the inlet
#define HPL_DRIP_Y0 (-HPL_IN)
#define HPL_DRIP_G 170.0f
#define HPL_DRIP_V0 9.0f
#define HPL_DRIP_HW 0.70f                             // stream half width, drop radius, ripple speed and life
#define HPL_DRIP_R 0.85f
#define HPL_RIP_C 9.0f
#define HPL_RIP_LIFE 0.65f
#define HPL_REGEN_GAP 0.62f                           // small rises closer together than this are a regen (s)
#define HPL_PANE_U0 (-26.3f)                          // Abstract: 10 x 10 panes of stained glass over the inside
#define HPL_PANE_P 5.26f
#define HPL_PANE_N 10
#define HPL_CURSE_R 17.0f                             // the curse ring: outer radius and band (canvas heights)
#define HPL_CURSE_BW 3.6f

enum { HPL_CHARGE_ALWAYS, HPL_CHARGE_CHARGING, HPL_CHARGE_OFF };   // = HUDR_CHARGE's values
enum { HPL_REGEN_OFF, HPL_REGEN_ON, HPL_REGEN_ALWAYS };            // = HUDR_REGEN's

// ---------------------------------------------------------------- the moving parts (only HplStep changes them)
typedef struct { float top, bot, vtop, vbot; int attached, landed; } HplSeg;   // a stream piece: fall distances below the inlet
typedef struct { float s, v, r; } HplDrop;
typedef struct { float age, k; } HplRip;
typedef struct { float x, y, t, life; } HplCirc;                               // Always, Glass: a ring spreading on the liquid
typedef struct { unsigned char st, live; float t, x, y, vx, vy, rot, vr, thr; } HplPane;  // 0 whole 1 cracking 2 falling 3 gone 4 folding in
typedef struct { float x, y, vx, vy, age, life, r; unsigned char kind, down; } HplEmb;    // kind 0..7 glowing, 8..15 shards; down 1 spark, 2 hopping
typedef struct {
    HplSeg seg[3]; int nSeg;
    HplDrop drop[6]; int nDrop;
    HplRip rip[8]; int nRip;
    HplCirc circ[6]; int nCirc;
    HplEmb emb[48]; int nEmb;
    HplPane pane[HPL_PANE_N * HPL_PANE_N]; int paneInit;
    float flow, bead;                                 // the stream's strength, the drop hanging at the inlet
    float jx, jy, jdim;                               // Grunge: a hit's jitter, -1..1, and its flicker 0..1
} HplParts;
typedef struct {
    int started, wasFull, rises, regen, lastStyle, lastDrops, hit;
    float level, vel, wave, t, flash, heal, lastHp, charge, cfade, full, ringVis;
    float gap, ivl, hintT, dropAt, dropR, pinchT, pinchWait, ripT, circT, hopT, emberUp, emberDown;
    float ghost, ghostHold, regenVis, regenAny, caust, heat, ambient;
    unsigned rng;
    HplParts p;
} HplState;
typedef struct {
    float dt;                                         // seconds since the last step
    float health, maxHp;                              // 0..1; her maximum in HP (what counts as a small rise)
    float charge;                                     // 0..1 (the host's rule: a full player charge = exactly 1)
    int regenOn;                                      // 1 = a regen is known to run (SH4PE_RegenActive); else seen in the health
    int style, chargeMode, regenMode;                 // HSS_*, HPL_CHARGE_*, HPL_REGEN_*
} HplTick;

// ---------------------------------------------------------------- what the picture is made of
typedef struct {
    // place: the rows and hidden keys, and the frame's own numbers
    float size;                                       // 0.5 .. 2
    float alpha;                                      // 0..1: the game's gauge fade
    float squeeze;                                    // HwS(): 1 = the canvas fills the screen
    float shift;                                      // HwShift(HwMode(), HwS()): canvas units a side piece moves outward
    int shakeX, shakeY;                               // the game's hit shake, -1 .. 1
    HudHidden hid;                                    // x, y, pulse, curseX, curseY, curseSize are read here (bright: HstPick)
    float secs;                                       // a running clock in seconds
    // health
    float health, shown;                              // the real value; the eased one that is drawn
    float wave, flash, heal, lost, heat;              // liquid swell; hit 1 -> 0; heal 1 -> 0; the lost part's top; Grunge's hot edge
    // charge ring
    float charge, chargeVis, chargeFade, chargeFull;  // the ring's fill; shown at all; a release 1 -> 0; the burst as it fills
    // regen
    float regen, regenAny, always, caust;             // the style's own effect; any style; Always's quiet effect; Flat's frame 0..16
    const HplParts *parts;                            // NULL = at rest (nothing falls; Abstract's panes follow the health)
    // the player's curse ring (fill it from HbMeter: strength, label, pulse)
    int curseOn, curseStage, cursePulseUp;            // stage 0..3
    float curse, curseTh[3], curseA, curseLabelA, cursePulse;
    float curseLine, curseRest;                       // v3.98.0 HUD: the true curse's mark (0 = none); 0 .. 1 how far the floating attack is from ready (the eye closes)
    const char *curseTag, *curseName;                 // "PLAYER" and the stage's word; NULL = none
} HplIn;

static float HplClamp(float v, float a, float b) { return v > a ? (v < b ? v : b) : a; }  // (NaN -> a)
static float HplSat(float v) { return HplClamp(v, 0.0f, 1.0f); }
static float HplMin(float a, float b) { return a < b ? a : b; }
static float HplMax(float a, float b) { return a > b ? a : b; }
static float HplSmooth(float e0, float e1, float x)
{
    const float t = HplSat((x - e0) / (e1 - e0));
    return t * t * (3.0f - 2.0f * t);
}
static float HplRoundBox(float x, float y, float bx, float by, float r)
{
    const float qx = fabsf(x) - bx + r, qy = fabsf(y) - by + r;
    const float ox = qx > 0.0f ? qx : 0.0f, oy = qy > 0.0f ? qy : 0.0f, m = qx > qy ? qx : qy;
    return sqrtf(ox * ox + oy * oy) + (m < 0.0f ? m : 0.0f) - r;
}
static float HplDist(float x, float y)                // the signed distance to the plus's outline
{
    const float a = HplRoundBox(x, y, HPL_H, HPL_E, HPL_RC), b = HplRoundBox(x, y, HPL_E, HPL_H, HPL_RC);
    const float h = HplSat(0.5f + 0.5f * (b - a) / HPL_K);
    return b * (1.0f - h) + a * h - HPL_K * h * (1.0f - h);
}
static float HplNoise1(float x)                       // smooth noise 0..1 along a line
{
    const float fl = floorf(x), f = x - fl, u = f * f * (3.0f - 2.0f * f);
    float h[2];
    int i;
    for (i = 0; i < 2; ++i) {
        unsigned v = (unsigned)((int)fl + i) * 2654435761u;
        v ^= v >> 13, v *= 0x5bd1e995u, v ^= v >> 15;
        h[i] = (float)(v & 0xffffff) / 16777215.0f;
    }
    return h[0] * (1.0f - u) + h[1] * u;
}
static float HplHash2(int x, int y, unsigned seed)    // 0..1
{
    unsigned h = (unsigned)x * 0x27d4eb2du ^ ((unsigned)y * 0x165667b1u + seed * 0x9e3779b9u);
    h ^= h >> 15, h *= 0x85ebca6bu, h ^= h >> 13, h *= 0xc2b2ae35u, h ^= h >> 16;
    return (float)(h >> 8) / 16777216.0f;
}
// the liquid's surface at lx, in units below the centre
static float HplSurfY(int style, float level, float amp, float t, float lx)
{
    const float margin = 1.4f, ys = HPL_IN + margin - level * (2.0f * HPL_IN + 2.0f * margin);
    if (style == HSS_FLAT || style == HSS_GRUNGE) return ys;                       // a straight cut
    if (style == HSS_ABSTRACT)                                                    // a slow lopsided slosh with a quick shiver on top
        return ys + (0.9f + 2.2f * amp) * sinf(lx * 0.075f + t * 0.85f) * cosf(t * 0.37f) + 0.5f * amp * sinf(lx * 0.31f - t * 3.3f);
    return ys + amp * (0.65f * sinf(lx * 0.23f + t * 2.7f) + 0.35f * sinf(lx * 0.51f - t * 4.1f));
}

// ---------------------------------------------------------------- 1. the step
static float HplRand(HplState *s)
{
    s->rng = s->rng * 1664525u + 1013904223u;
    return (float)(s->rng >> 8) / 16777216.0f;
}
static void HplPushRip(HplParts *p, float k)
{
    if (p->nRip >= 8) memmove(&p->rip[0], &p->rip[1], 7 * sizeof p->rip[0]), p->nRip = 7;
    p->rip[p->nRip].age = 0.0f, p->rip[p->nRip++].k = k;
}
static void HplDripStep(HplState *s, int style, float dt, int engaged)  // Glass: the stream, the drops and the ripples
{
    HplParts *p = &s->p;
    float sd, bt;
    int i, keep, attached = 0, touching = 0;
    p->flow += HplClamp((engaged ? 1.0f : 0.0f) - p->flow, -dt / 0.30f, dt / 0.22f);
    sd = HplSurfY(style, s->level, 0.18f + s->wave + 0.20f * p->flow, s->t, HPL_DRIP_X) - HPL_DRIP_Y0;
    for (i = 0; i < p->nSeg; ++i) attached |= p->seg[i].attached;
    bt = p->flow > 0.08f || attached ? 1.0f : 0.0f;
    p->bead += HplClamp(bt - p->bead, -dt / 0.30f, dt / 0.15f);
    s->pinchWait = HplMax(s->pinchWait - dt, 0.0f);
    if (s->dropAt >= 0.0f) {
        s->dropAt -= dt;
        if (s->dropAt < 0.0f) {
            if (sd > 1.5f) {
                if (p->nDrop >= 6) memmove(&p->drop[0], &p->drop[1], 5 * sizeof p->drop[0]), p->nDrop = 5;
                p->drop[p->nDrop].s = 0.4f, p->drop[p->nDrop].v = HPL_DRIP_V0, p->drop[p->nDrop++].r = s->dropR;
            }
            s->dropAt = -1.0f;
            if (s->lastDrops > 0) --s->lastDrops, s->dropAt = 0.31f, s->dropR *= 0.78f;
        }
    }
    if (!attached && p->flow > 0.08f && p->bead > 0.6f && s->pinchWait <= 0.0f && sd > 1.0f && p->nSeg < 3) {
        HplSeg *g = &p->seg[p->nSeg++];
        g->top = g->bot = g->vtop = 0.0f, g->vbot = HPL_DRIP_V0, g->attached = 1, g->landed = 0;
    }
    for (i = keep = 0; i < p->nSeg; ++i) {
        HplSeg g = p->seg[i];
        if (g.attached && p->flow < 0.22f)            // stopping: it lets go of the inlet, the last drops follow
            g.attached = 0, g.vtop = HPL_DRIP_V0 * 0.5f, s->dropAt = 0.21f, s->dropR = HPL_DRIP_R * 0.85f, s->lastDrops = 1;
        if (g.attached && g.landed && p->flow > 0.7f && sd > 8.0f && (s->pinchT -= dt) <= 0.0f) {  // now and then a drop pinches off
            g.attached = 0, g.vtop = HPL_DRIP_V0;
            s->dropAt = 0.07f, s->dropR = HPL_DRIP_R, s->lastDrops = 0, s->pinchWait = 0.17f;
            s->pinchT = 0.9f + 1.1f * HplRand(s);
        }
        if (!g.attached) g.vtop += HPL_DRIP_G * dt, g.top += g.vtop * dt;
        if (!g.landed) {
            g.vbot += HPL_DRIP_G * dt, g.bot += g.vbot * dt;
            if (g.bot >= sd) g.landed = 1, HplPushRip(p, 0.9f);
        }
        if (g.landed) g.bot = sd;
        if (g.top >= g.bot - 0.05f) {
            if (g.landed) HplPushRip(p, 0.35f);
            continue;
        }
        touching |= g.landed;
        p->seg[keep++] = g;
    }
    p->nSeg = keep;
    for (i = keep = 0; i < p->nDrop; ++i) {
        HplDrop d = p->drop[i];
        d.v += HPL_DRIP_G * dt, d.s += d.v * dt;
        if (d.s >= sd) { HplPushRip(p, 0.6f + 0.5f * d.r / HPL_DRIP_R); continue; }
        p->drop[keep++] = d;
    }
    p->nDrop = keep;
    s->ripT -= dt;
    if (touching && s->ripT <= 0.0f) HplPushRip(p, 0.5f * (0.45f + 0.55f * p->flow)), s->ripT = 0.22f;
    for (i = keep = 0; i < p->nRip; ++i) {
        HplRip r = p->rip[i];
        r.age += dt;
        if (r.age < HPL_RIP_LIFE) p->rip[keep++] = r;
    }
    p->nRip = keep;
}
// Abstract: does pane i, j show any of the inside, and from which health on does it stand
static int HplPaneLive(int i, int j)
{
    const float x0 = HPL_PANE_U0 + (float)i * HPL_PANE_P, y0 = HPL_PANE_U0 + (float)j * HPL_PANE_P;
    int a, b;
    for (a = 0; a < 3; ++a)
        for (b = 0; b < 3; ++b)
            if (HplDist(x0 + HPL_PANE_P * (0.15f + 0.35f * (float)a), y0 + HPL_PANE_P * (0.15f + 0.35f * (float)b)) + HPL_WALL < 0.0f) return 1;
    return 0;
}
static float HplPaneThr(int i, int j)
{
    unsigned v = (unsigned)(i * 73856093) ^ (unsigned)(j * 19349663);
    v ^= v >> 13, v *= 0x5bd1e995u, v ^= v >> 15;
    return (27.7f - (HPL_PANE_U0 + ((float)j + 0.5f) * HPL_PANE_P)) / 55.4f + 0.035f * ((float)(v & 0xffff) / 65535.0f - 0.5f);
}
static void HplPaneStep(HplState *s, float dt)        // cracks 0.18 s, falls 0.75 s; folds back in from its lower edge in 0.34 s
{
    const float lv = s->level;
    int i, j;
    for (j = 0; j < HPL_PANE_N; ++j)
        for (i = 0; i < HPL_PANE_N; ++i) {
            HplPane *p = &s->p.pane[j * HPL_PANE_N + i];
            int want;
            if (!s->p.paneInit) memset(p, 0, sizeof *p), p->live = (unsigned char)HplPaneLive(i, j), p->thr = HplPaneThr(i, j), p->st = lv >= p->thr ? 0 : 3;
            if (!p->live) continue;
            want = lv >= p->thr;
            switch (p->st) {
            case 0:
                if (!want) p->st = 1, p->t = 0.0f;
                break;
            case 1:
                p->t += dt;
                if (want) p->st = 0;
                else if (p->t >= 0.18f) {
                    p->st = 2, p->t = p->x = p->y = p->rot = 0.0f;
                    p->vx = (HplRand(s) - 0.5f) * 9.0f, p->vy = -1.0f - 2.0f * HplRand(s), p->vr = (HplRand(s) - 0.5f) * 8.0f;
                }
                break;
            case 2:
                p->t += dt, p->vy += 120.0f * dt, p->x += p->vx * dt, p->y += p->vy * dt, p->rot += p->vr * dt;
                if (want) p->st = 4, p->t = 0.0f;
                else if (p->t >= 0.75f) p->st = 3;
                break;
            case 3:
                if (want) p->st = 4, p->t = 0.0f;
                break;
            default:
                p->t += dt;
                if (!want) p->st = 1, p->t = 0.10f;
                else if (p->t >= 0.34f) p->st = 0;
            }
        }
    s->p.paneInit = 1;
}
static void HplEmberSpawn(HplState *s, int spark)     // Grunge: off the metal's hot edge
{
    int tries;
    if (s->p.nEmb >= 48) return;
    for (tries = 0; tries < 6; ++tries) {
        const float x = (HplRand(s) * 2.0f - 1.0f) * 26.0f, y = HplSurfY(HSS_GRUNGE, s->level, 0.0f, 0.0f, x) - 0.3f;
        HplEmb *e;
        if (HplDist(x, y) + HPL_WALL >= -0.5f) continue;
        e = &s->p.emb[s->p.nEmb++];
        e->x = x, e->y = y, e->age = 0.0f, e->down = (unsigned char)spark;
        if (spark) {                                  // a short bright streak, thrown up and pulled back down
            static const unsigned char kSpark[3] = { 2, 3, 6 };
            e->kind = kSpark[(int)(HplRand(s) * 2.999f)];
            e->r = 0.95f + 0.50f * HplRand(s);
            e->vx = (HplRand(s) - 0.5f) * 24.0f;
            e->vy = -(12.0f + 16.0f * HplRand(s));
            e->life = 0.30f + 0.30f * HplRand(s);
        } else {                                      // a hot point that rises and cools; now and then a shard of the metal
            static const unsigned char kEmber[5] = { 0, 1, 1, 5, 7 };
            e->kind = HplRand(s) < 0.08f ? (unsigned char)(8 + (int)(HplRand(s) * 7.999f)) : kEmber[(int)(HplRand(s) * 4.999f)];
            e->r = e->kind < 8 ? 0.45f + 0.55f * HplRand(s) : 0.9f + 0.6f * HplRand(s);
            e->vx = (HplRand(s) - 0.5f) * 5.0f;
            e->vy = -(4.0f + 6.0f * HplRand(s));
            e->life = 0.9f + 1.1f * HplRand(s);
        }
        return;
    }
}
static void HplEmberStep(HplState *s, float dt, int regen)
{
    const float lv = s->level, ys = HplSurfY(HSS_GRUNGE, lv, 0.0f, 0.0f, 0.0f);
    int i, keep;
    if (s->hit)
        for (i = 0; i < 12; ++i) HplEmberSpawn(s, i % 3 == 0);
    s->emberUp += HplClamp(-s->vel * 90.0f, 0.0f, 70.0f) * dt;
    s->emberDown += (regen ? 14.0f : 0.0f) * dt;
    for (; s->emberUp >= 1.0f; s->emberUp -= 1.0f) HplEmberSpawn(s, 0);
    for (; s->emberDown >= 1.0f; s->emberDown -= 1.0f) HplEmberSpawn(s, 1);
    for (i = keep = 0; i < s->p.nEmb; ++i) {
        HplEmb e = s->p.emb[i];
        e.age += dt;
        if (e.down == 2) {                            // Always: hopping on the edge
            const float fl = HplMax(ys, -26.0f) - 0.3f;
            e.vy += 60.0f * dt, e.vx *= 1.0f - 0.8f * dt;
            if (e.y + e.vy * dt >= fl && e.vy > 0.0f) {
                e.y = fl, e.vy = -e.vy * 0.55f;
                if (e.vy > -4.0f) e.vy = -(4.0f + 7.0f * HplRand(s));
                e.vx = e.vx * 0.8f + (HplRand(s) - 0.5f) * 3.0f, e.x += e.vx * dt;
                if (e.age < e.life) s->p.emb[keep++] = e;
                continue;
            }
        } else if (e.down) {                          // spark: thrown, gravity, a little drag
            e.vy += 70.0f * dt, e.vx *= 1.0f - 1.5f * dt;
        } else {                                      // ember: hot air lifts it less as it cools, the draught pushes it about
            e.vx += (2.0f * HplNoise1(e.age * 2.3f + e.life * 53.0f) - 1.0f) * 22.0f * dt;
            e.vx *= 1.0f - 1.8f * dt;
            e.vy -= 5.0f * (1.0f - e.age / e.life) * dt, e.vy *= 1.0f - 0.5f * dt;
        }
        e.x += e.vx * dt, e.y += e.vy * dt;
        if (e.down == 1 && e.vy > 0.0f && e.y >= ys - 0.2f) { s->heat = HplMin(s->heat + 0.05f, 1.0f); continue; }  // back in the metal
        if (e.age >= e.life || e.y < -42.0f || (e.down == 2 && HplDist(e.x, e.y + 1.0f) + HPL_WALL > 2.5f)) continue;
        s->p.emb[keep++] = e;
    }
    s->p.nEmb = keep;
}
static void HplAmbientStep(HplState *s, int style, float dt, int always)  // Always: circles on Glass's liquid, embers hopping on Grunge
{
    HplParts *p = &s->p;
    const float ys = HplSurfY(style, s->level, 0.0f, 0.0f, 0.0f);
    int i, keep, tries;
    s->ambient += HplClamp((always ? 1.0f : 0.0f) - s->ambient, -dt / 0.6f, dt / 0.6f);
    for (i = keep = 0; i < p->nCirc; ++i) {
        HplCirc r = p->circ[i];
        r.t += dt;
        if (r.t < r.life) p->circ[keep++] = r;
    }
    p->nCirc = keep;
    if (!always) return;
    if (style == HSS_GLASS && (s->circT -= dt) <= 0.0f) {
        s->circT = 0.45f + 0.5f * HplRand(s);
        for (tries = 0; tries < 8 && p->nCirc < 6; ++tries) {
            const float x = (HplRand(s) * 2.0f - 1.0f) * 22.0f, y = ys + 4.0f + HplRand(s) * (27.0f - ys - 4.0f);
            HplCirc *c;
            if (HplDist(x, y) + HPL_WALL >= -2.0f) continue;
            c = &p->circ[p->nCirc++];
            c->x = x, c->y = y, c->t = 0.0f, c->life = 1.4f + 0.6f * HplRand(s);
            break;
        }
    }
    if (style == HSS_GRUNGE && s->level > 0.0005f && (s->hopT -= dt) <= 0.0f && p->nEmb < 48) {
        s->hopT = 0.25f + 0.35f * HplRand(s);
        for (tries = 0; tries < 8; ++tries) {
            static const unsigned char kHop[4] = { 0, 1, 1, 7 };
            const float x = (HplRand(s) * 2.0f - 1.0f) * 24.0f, fl = HplMax(ys, -26.0f);
            HplEmb *e;
            if (HplDist(x, fl + 1.0f) + HPL_WALL >= -0.3f) continue;
            e = &p->emb[p->nEmb++];
            e->x = x, e->y = fl - 0.3f, e->age = 0.0f, e->down = 2;
            e->kind = kHop[(int)(HplRand(s) * 3.999f)];
            e->r = 0.65f + 0.5f * HplRand(s);
            e->vx = (HplRand(s) - 0.5f) * 8.0f;
            e->vy = -(6.0f + 9.0f * HplRand(s));
            e->life = 1.4f + 1.2f * HplRand(s);
            break;
        }
    }
}
static void HplStep(HplState *s, const HplTick *k)
{
    const float dt = HplClamp(k->dt, 0.0f, 0.1f), hp = HplSat(k->health), ch = HplSat(k->charge);
    const float mx = k->maxHp > 0.0f && k->maxHp < 1e6f ? k->maxHp : 100.0f;
    const int style = k->style > HSS_STOCK && k->style < HSS_N ? k->style : HSS_GLASS;
    const int drip = k->regenMode != HPL_REGEN_OFF, always = k->regenMode == HPL_REGEN_ALWAYS;
    const int ringAlways = k->chargeMode == HPL_CHARGE_ALWAYS;
    float rise, small, w, sl, target, q;
    int big, full, fx, real;
    s->t += dt;
    if (s->t > 3600.0f) s->t -= 3600.0f;
    if (!s->started) {
        memset(s, 0, sizeof *s);
        s->started = 1, s->level = s->lastHp = hp, s->cfade = 1.0f, s->ringVis = ringAlways ? 1.0f : 0.0f, s->t = dt;
        s->gap = 9.0f, s->ivl = 0.17f, s->dropAt = -1.0f, s->dropR = HPL_DRIP_R, s->pinchT = 0.83f, s->rng = 0x2545F491u;
    }
    rise = (hp - s->lastHp) * mx, small = HplMax(0.025f * mx, 3.0f), big = rise > small;
    if (hp < s->lastHp - 0.002f)                      // a hit: the flash, the lost part, Grunge's ember burst
        s->flash = 1.0f, s->ghost = HplMax(s->ghost, s->level), s->ghostHold = 0.35f, s->hit = 1, s->heat = 1.0f;
    else if (hp > s->lastHp + 0.002f && (big || !drip)) s->heal = 1.0f;  // a drink; a slow heal shows as a regen instead
    s->lastHp = hp;
    if (rise > 1e-4f && !big) {                       // small rises close together = a regen
        if (s->gap < HPL_REGEN_GAP) s->rises = s->rises < 100 ? s->rises + 1 : 100, s->ivl = s->gap;
        else s->rises = 1, s->ivl = 0.17f;
        s->gap = 0.0f;
    } else if (rise > 1e-4f || rise < -1e-4f) s->rises = 0;
    s->gap = HplMin(s->gap + dt, 9.0f);
    if (s->gap > HplMin(3.0f * s->ivl + 0.11f, HPL_REGEN_GAP)) s->rises = 0;
    s->hintT = k->regenOn ? 0.31f : HplMax(s->hintT - dt, 0.0f);
    s->regen = s->rises >= 3 || s->hintT > 0.0f;
    w = hp < s->level ? 9.0f : 6.0f;                  // a critically damped spring, faster down than up
    s->vel += (w * w * (hp - s->level) - 2.0f * w * s->vel) * dt;
    s->level = HplSat(s->level + s->vel * dt);
    sl = fabsf(s->vel) * dt * 26.0f;
    s->wave = HplMin(s->wave * expf(-dt * 2.2f) + HplMin(sl, 1.2f), 2.2f);
    s->flash = HplSat(s->flash - dt / 0.40f), s->heal = HplSat(s->heal - dt / 0.60f);
    // the charge: a full gauge fills the ring at once; only a real drop (a release) fades it, then it follows again
    if (s->cfade < 1.0f) {
        s->cfade -= dt / 0.28f;
        if (s->cfade <= 0.0f) s->charge = ch, s->cfade = 1.0f;
    } else if (ch < s->charge - 0.08f) s->cfade = 1.0f - dt / 0.28f;
    else if (ch >= 0.999f) s->charge = 1.0f;
    else s->charge += (ch - s->charge) * HplMin(dt * 18.0f, 1.0f);
    full = s->charge >= 0.999f && s->cfade >= 1.0f;
    if (full && !s->wasFull) s->full = 1.0f;
    s->wasFull = full, s->full = HplSat(s->full - dt / 0.45f);
    target = k->chargeMode == HPL_CHARGE_OFF ? 0.0f : ringAlways || ch > 0.0f || s->charge > 0.001f ? 1.0f : 0.0f;
    q = target > s->ringVis ? dt / 0.15f : dt / 0.45f;
    s->ringVis += HplClamp(target - s->ringVis, -q, q);
    if (style != s->lastStyle) s->lastStyle = style, s->p.paneInit = 0, s->p.nEmb = 0, s->p.nCirc = 0;  // a new style starts at rest
    real = drip && s->regen && hp < 0.999f, fx = always || real;
    HplDripStep(s, style, dt, style == HSS_GLASS && fx);
    if (style == HSS_ABSTRACT) HplPaneStep(s, dt);
    if (style == HSS_GRUNGE) HplEmberStep(s, dt, real);
    HplAmbientStep(s, style, dt, always);
    s->hit = 0, s->heat = HplSat(s->heat - dt / 0.8f);
    s->regenVis += HplClamp(((style == HSS_FLAT && fx) || (style == HSS_GRUNGE && real) ? 1.0f : 0.0f) - s->regenVis, -dt / 0.6f, dt / 0.45f);
    s->regenAny += HplClamp((fx ? 1.0f : 0.0f) - s->regenAny, -dt / 0.6f, dt / 0.45f);
    s->caust = fmodf(s->caust + dt * 8.0f, 16.0f);    // 16 frames, 2 s a loop
    if (s->ghostHold > 0.0f) s->ghostHold -= dt;      // the lost part stays a moment, then shrinks to the level
    else s->ghost = HplMax(s->ghost - dt * 0.8f, s->level);
    s->p.jx = s->p.jy = s->p.jdim = 0.0f;
    if (style == HSS_GRUNGE && s->flash > 0.0f) {     // (its own numbers, so the embers do not depend on it)
        const int f = (int)(s->t * 60.0f);
        s->p.jx = HplHash2(f, 1, 5u) * 2.0f - 1.0f, s->p.jy = HplHash2(f, 2, 5u) * 2.0f - 1.0f, s->p.jdim = HplHash2(f, 3, 5u);
    }
}
// a still picture: this health and charge at full strength, in the top left corner at size 1, no curse ring
static void HplRest(HplIn *in, float health, float charge)
{
    memset(in, 0, sizeof *in);
    in->size = in->alpha = in->squeeze = 1.0f;
    in->hid.x = in->hid.y = 24.0f, in->hid.bright = 0.70f, in->hid.pulse = 1;
    in->hid.curseX = 452.0f, in->hid.curseY = 42.0f, in->hid.curseSize = 100.0f;
    in->health = in->shown = in->lost = HplSat(health);
    in->charge = HplSat(charge), in->chargeVis = in->chargeFade = 1.0f;
    in->curseA = 1.0f, in->curseTh[0] = 0.25f, in->curseTh[1] = 0.60f, in->curseTh[2] = 1.0f;
}
static void HplTake(HplIn *in, const HplState *s)     // the state's values into the input (in must not outlive s)
{
    in->secs = s->t, in->health = s->lastHp, in->shown = s->level, in->wave = s->wave, in->flash = s->flash, in->heal = s->heal;
    in->lost = s->ghost, in->heat = s->heat, in->charge = s->charge, in->chargeVis = s->ringVis, in->chargeFade = s->cfade;
    in->chargeFull = s->full, in->regen = s->regenVis, in->regenAny = s->regenAny, in->always = s->ambient, in->caust = s->caust;
    in->parts = &s->p;
}

// ---------------------------------------------------------------- 2. the drawing
typedef struct { HstBatch *b; const HstLook *l; HstXf t; int st; } HplPen;

static unsigned HplMul(unsigned c, float k, float add)      // every channel x k + add, 0..1
{
    unsigned o = 0;
    int sh;
    for (sh = 0; sh <= 16; sh += 8) o |= (unsigned)(HplSat((float)(c >> sh & 0xFF) / 255.0f * k + add) * 255.0f + 0.5f) << sh;
    return o;
}
static unsigned HplSum(unsigned a, float ka, unsigned b, float kb)
{
    unsigned o = 0;
    int sh;
    for (sh = 0; sh <= 16; sh += 8) o |= (unsigned)(HplSat(((float)(a >> sh & 0xFF) * ka + (float)(b >> sh & 0xFF) * kb) / 255.0f) * 255.0f + 0.5f) << sh;
    return o;
}
static HstCol HplLight(const HstLook *l, unsigned rgb, float k)  // light; k above 1 makes the colour itself brighter
{
    if (l->vision == HBT_SKETCH) return HstC(l, l->text, 0.8f * k);          // (sparks drawn in ink)
    return k > 1.0f ? HstAdd(l, HplMul(rgb, k, 0.0f), 1.0f) : HstAdd(l, rgb, k);
}
static unsigned HplOwn(const HstLook *l, unsigned rgb) { return HstMap(l, rgb, HSR_FILL); }  // a colour of the style itself (fire, pool light)
// a four-sided piece of a cell between xa and xb: ya0 / yb0 its upper corners (c0), ya1 / yb1 the lower ones (c1)
static float HplInCell(float v) { return HplClamp(v, -31.5f, 31.5f); }   // (nothing of a cell's art lies further out: no neighbour bleeds in)
static void HplStrip(const HplPen *p, HstCell k, float xa, float ya0, float ya1, float xb, float yb0, float yb1, HstCol c0, HstCol c1)
{
    float x[3], y[3];
    HstCol c[3];
    ya0 = HplInCell(ya0), ya1 = HplInCell(ya1), yb0 = HplInCell(yb0), yb1 = HplInCell(yb1);
    x[0] = xa, y[0] = ya0, c[0] = c0, x[1] = xb, y[1] = yb0, c[1] = c0, x[2] = xb, y[2] = yb1, c[2] = c1;
    HstCellTri(p->b, k, &p->t, x, y, c);
    x[1] = xb, y[1] = yb1, c[1] = c1, x[2] = xa, y[2] = ya1, c[2] = c1;
    HstCellTri(p->b, k, &p->t, x, y, c);
}
static void HplBand(const HplPen *p, HstCell k, float y0, float y1, HstCol c0, HstCol c1)  // the liquid mask from y0 to y1
{
    if (y1 > y0) HplStrip(p, k, -30.0f, y0, y1, 30.0f, y0, y1, c0, c1);
}
static void HplDot(const HplPen *p, float x, float y, float rx, float ry, HstCol c)        // the soft dot, in units
{
    HstGlow(p->b, p->t.ox + p->t.s * x, p->t.oy + p->t.s * y, rx * p->t.s, ry * p->t.s, c);
}
static void HplBlob(const HplPen *p, float cx, float cy, float rx, float ry, unsigned rgb, float a)  // a shaded drop with a soft edge
{
    const HstCol lit = HstC(p->l, HplMul(rgb, 0.70f, 0.30f), a), rim = HstC(p->l, HplMul(rgb, 0.80f, 0.0f), a);
    const float s = p->t.s, x0 = p->t.ox + s * cx, y0 = p->t.oy + s * cy, X = HplMax(rx * s, 0.6f), Y = HplMax(ry * s, 0.6f);
    float qx[4], qy[4], pc = 1.0f, ps = 0.0f;
    HstCol qc[4];
    int i;
    for (i = 1; i <= 12; ++i) {
        const float a1 = 2.0f * HPL_PI * (float)i / 12.0f, c = cosf(a1), n = sinf(a1);
        float tx[3], ty[3];
        HstCol tc[3];
        tx[0] = x0 - 0.30f * X, ty[0] = y0 - 0.32f * Y, tc[0] = lit;
        tx[1] = x0 + (X - 0.5f) * pc, ty[1] = y0 + (Y - 0.5f) * ps, tc[1] = rim;
        tx[2] = x0 + (X - 0.5f) * c, ty[2] = y0 + (Y - 0.5f) * n, tc[2] = rim;
        HstTri(p->b, tx, ty, tc);
        qx[0] = x0 + (X + 0.5f) * pc, qy[0] = y0 + (Y + 0.5f) * ps, qx[1] = x0 + (X + 0.5f) * c, qy[1] = y0 + (Y + 0.5f) * n;
        qx[2] = tx[1], qy[2] = ty[1], qx[3] = tx[2], qy[3] = ty[2], qc[0] = qc[1] = 0, qc[2] = qc[3] = rim;
        HstQuad(p->b, qx, qy, qc);
        pc = c, ps = n;
    }
}
// the liquid: strips under the surface, a soft top edge, lite at the top to deep at the bottom, a lit line of strength men
static void HplLiquid(const HplPen *p, HstCell F, float level, float amp, float t, unsigned lite, unsigned deep, unsigned hi, float soft, float men, int n, float al)
{
    const HstCol mid = HstC(p->l, lite, al), bot = HstC(p->l, deep, al), m = HstAdd(p->l, hi, men * al);
    int i;
    for (i = 0; i < n; ++i) {
        const float xa = -30.0f + 60.0f * (float)i / (float)n, xb = -30.0f + 60.0f * (float)(i + 1) / (float)n;
        const float ya = HplSurfY(p->st, level, amp, t, xa), yb = HplSurfY(p->st, level, amp, t, xb);
        HplStrip(p, F, xa, ya - soft, ya + soft, xb, yb - soft, yb + soft, 0, mid);
        HplStrip(p, F, xa, ya + soft, 31.0f, xb, yb + soft, 31.0f, mid, bot);
        if (men > 0.0f) HplStrip(p, F, xa, ya + soft, ya + soft + 1.8f, xb, yb + soft, yb + soft + 1.8f, m, 0);
    }
}
// Glass, Always: circles spreading on the liquid (cut at the surface by their own fade)
static void HplCircles(const HplPen *p, HstCell F, const HplIn *in, float level, unsigned tint, float al)
{
    const float ys = HplSurfY(p->st, level, 0.0f, 0.0f, 0.0f);
    int q, k, j, e;
    for (q = 0; q < in->parts->nCirc; ++q) {
        const HplCirc *R = &in->parts->circ[q];
        const float u = HplSat(R->t / R->life), r = 1.2f + 11.0f * (1.0f - (1.0f - u) * (1.0f - u)), w = 0.6f + 0.6f * u;
        const float a = 0.42f * (1.0f - u) * HplSat(R->t / 0.12f) * al;
        const int n = 40;
        float x[2][3], y[2][3];
        HstCol c[2];
        for (j = 0; j < 3; ++j) x[0][j] = HplInCell(R->x + r + w * (float)(j - 1)), y[0][j] = R->y;
        c[0] = HstAdd(p->l, tint, a * HplSmooth(ys + 0.6f, ys + 2.6f, R->y));
        for (k = 1; k <= n; ++k) {
            const float g = 2.0f * HPL_PI * (float)k / (float)n;
            for (j = 0; j < 3; ++j) x[1][j] = HplInCell(R->x + (r + w * (float)(j - 1)) * cosf(g)), y[1][j] = HplInCell(R->y + (r + w * (float)(j - 1)) * sinf(g));
            c[1] = HstAdd(p->l, tint, a * HplSmooth(ys + 0.6f, ys + 2.6f, y[1][1]));
            for (j = 0; j < 3; j += 2)                // the crest falls to nothing on both sides (each half cut along the plugin's own diagonal)
                for (e = 0; e < 2; ++e) {
                    const int a = e ? j : 1, b = e ? 1 : j, h = e ? !j : j != 0;     // e 0: the crest's two ends and one of the edge's; 1: the reverse
                    float tx[3], ty[3];
                    HstCol tc[3];
                    tx[0] = x[0][a], ty[0] = y[0][a], tx[1] = x[1][a], ty[1] = y[1][a], tx[2] = x[h][b], ty[2] = y[h][b];
                    tc[0] = e ? 0 : c[0], tc[1] = e ? 0 : c[1], tc[2] = e ? c[h] : 0;
                    HstCellTri(p->b, F, &p->t, tx, ty, tc);
                }
            memcpy(x[0], x[1], sizeof x[0]), memcpy(y[0], y[1], sizeof y[0]), c[0] = c[1];
        }
    }
}
// Glass: the regen's stream, drops and ripples, over the liquid and under the outline
static void HplDrip(const HplPen *p, const HplIn *in, float level, unsigned col, float amp, float al)
{
    const HplParts *q = in->parts;
    const unsigned lite = HplMul(col, 1.10f, 0.04f), shade = HplMul(col, 0.78f, 0.0f), hi = HplSum(col, 0.55f, p->l->hi, 1.0f);
    const float soft = 0.9f / p->t.s, wf = 0.45f + 0.55f * q->flow, T = in->secs;
    const float sy = HplSurfY(p->st, level, amp, T, HPL_DRIP_X), sd = sy - HPL_DRIP_Y0;
    const float ys = HPL_IN + 1.4f - level * (2.0f * HPL_IN + 2.8f), half = fabsf(ys) < HPL_H - HPL_WALL ? HPL_IN : HPL_H - HPL_WALL;
    int gi, i, j, touching = 0;
    for (gi = 0; gi < q->nSeg; ++gi) {
        const HplSeg *g = &q->seg[gi];
        const float y0 = HPL_DRIP_Y0 + g->top, y1 = HPL_DRIP_Y0 + HplMin(g->bot, sd), len = y1 - y0;
        const float e = HplMin(len / 3.0f, 0.7f), l2 = len - 2.0f * e;
        const int n = (int)HplClamp(ceilf(l2 / 1.5f), 1.0f, 32.0f), last = n + 2;   // rows: y0, n + 1 between, y1
        float px[5], qx[5], qy = 0.0f;
        HstCol pc[5], qc[5];
        touching |= g->landed;
        if (!(len >= 0.05f)) continue;
        for (i = 0; i <= last; ++i) {
            const float y = i == 0 ? y0 : i == last ? y1 : y0 + e + l2 * (float)(i - 1) / (float)n, s = y - HPL_DRIP_Y0;
            const float cx = HPL_DRIP_X + 0.30f * sinf(s * 0.45f - T * 7.0f) * HplSmooth(0.0f, 14.0f, s), Y = p->t.oy + p->t.s * y;
            float hw = HPL_DRIP_HW * wf * (1.0f - 0.35f * HplSmooth(0.0f, 30.0f, s)) * (1.0f + 0.26f * sinf(s * 0.7f - T * 38.0f)), a = al * 0.92f;
            if (i == 0) { if (g->attached) hw *= 1.45f, a *= 0.75f; else hw *= 0.35f; }      // the flare at the inlet, or a rounded upper end
            if (i == last) { if (g->landed) hw *= 1.15f, a *= 0.55f; else hw *= 0.55f; }     // spreading into the surface, or the falling front
            else if (i == last - 1 && !g->landed) hw *= 1.25f;                              // a bulb behind the front
            qx[0] = cx - hw - soft, qx[1] = cx - hw, qx[2] = cx - 0.3f * hw, qx[3] = cx + hw, qx[4] = cx + hw + soft;
            qc[0] = qc[4] = 0, qc[1] = HstC(p->l, lite, a), qc[2] = HstC(p->l, HplSum(lite, 1.0f, hi, 0.16f), a), qc[3] = HstC(p->l, shade, a);
            for (j = 0; j < 5; ++j) qx[j] = p->t.ox + p->t.s * qx[j];
            if (i > 0)
                for (j = 0; j < 4; ++j) {
                    float x[4], z[4];
                    HstCol c[4];
                    x[0] = px[j], x[1] = px[j + 1], x[2] = qx[j], x[3] = qx[j + 1], z[0] = z[1] = qy, z[2] = z[3] = Y;
                    c[0] = pc[j], c[1] = pc[j + 1], c[2] = qc[j], c[3] = qc[j + 1];
                    HstQuad(p->b, x, z, c);
                }
            memcpy(px, qx, sizeof px), memcpy(pc, qc, sizeof pc), qy = Y;
        }
    }
    if (q->bead > 0.01f) HplBlob(p, HPL_DRIP_X, HPL_DRIP_Y0 + 0.25f * q->bead, q->bead, 0.8f * q->bead, lite, al * 0.95f);  // hanging at the inlet
    for (i = 0; i < q->nDrop; ++i) {
        const HplDrop *d = &q->drop[i];
        HplBlob(p, HPL_DRIP_X + 0.30f * sinf(d->s * 0.45f - T * 7.0f) * HplSmooth(0.0f, 14.0f, d->s), HPL_DRIP_Y0 + d->s, d->r, d->r * (1.0f + HplMin(d->v / 90.0f, 0.5f)), lite, al);
    }
    if (touching) {                                   // a mound and a soft glow where it lands
        HplBlob(p, HPL_DRIP_X, sy + 0.15f, 1.5f * wf, 0.55f, lite, al * 0.9f);
        HplDot(p, HPL_DRIP_X, sy + 0.2f, 2.6f, 1.0f, HstAdd(p->l, hi, 0.45f * wf * (0.85f + 0.15f * sinf(T * 29.0f)) * al));
    }
    for (i = 0; i < q->nRip; ++i) {                   // ripples running out to the glass, a splash
        const float age = q->rip[i].age, k = q->rip[i].k, f = k * (1.0f - age / HPL_RIP_LIFE) * (1.0f - age / HPL_RIP_LIFE);
        for (j = -1; j <= 1; j += 2) {
            const float x = HPL_DRIP_X + (float)j * HPL_RIP_C * age * (1.0f - 0.35f * age), fx = f * (1.0f - HplSmooth(half - 3.0f, half - 0.8f, fabsf(x)));
            if (fx > 0.004f) HplDot(p, x, HplSurfY(p->st, level, amp, T, x) + 0.35f, 1.4f + 2.6f * age, 0.6f, HstAdd(p->l, hi, 0.8f * fx * al));
        }
        if (k >= 0.6f && age < 0.14f) HplDot(p, HPL_DRIP_X, sy - 0.5f, 1.3f, 1.2f, HstAdd(p->l, hi, 0.7f * k * (1.0f - age / 0.14f) * al));
    }
}
// Abstract: the panes are the health. A falling pane keeps its place in the glass and only its outline turns (HstCell has no turned
// quad; the lead between the panes hides the difference); a pane that folds in is uncovered from its lower edge.
static void HplPaneQuad(const HplPen *p, HstCell k, const HplPane *q, const float x[4], const float y[4], HstCol c)
{
    static const int kI[2][3] = { { 0, 1, 2 }, { 0, 2, 3 } };
    HstXf t = p->t;
    HstCol cc[3];
    int i, j;
    if (q && q->st == 2) t.ox += t.s * q->x, t.oy += t.s * q->y;
    cc[0] = cc[1] = cc[2] = c;
    for (i = 0; i < 2; ++i) {
        float lx[3], ly[3];
        for (j = 0; j < 3; ++j) lx[j] = x[kI[i][j]], ly[j] = y[kI[i][j]];
        HstCellTri(p->b, k, &t, lx, ly, cc);
    }
}
static void HplPanes(const HplPen *p, HstCell G, HstCell cracks, const HplIn *in, float level, unsigned col, float al)
{
    const float h = 0.5f * HPL_PANE_P, sweep = -48.0f + fmodf(in->secs * 22.0f, 140.0f);
    const int still = !in->parts || !in->parts->paneInit;
    const unsigned tint = HplMul(col, 0.35f, 0.65f);
    int i, j, k;
    for (j = 0; j < HPL_PANE_N; ++j)
        for (i = 0; i < HPL_PANE_N; ++i) {
            const HplPane *q = still ? NULL : &in->parts->pane[j * HPL_PANE_N + i];
            const float cx = HPL_PANE_U0 + ((float)i + 0.5f) * HPL_PANE_P, cy = HPL_PANE_U0 + ((float)j + 0.5f) * HPL_PANE_P;
            float x[4], y[4], a = al, crack = 0.0f, glint = 0.0f;
            if (q ? !q->live || q->st == 3 : level < HplPaneThr(i, j) || !HplPaneLive(i, j)) continue;
            x[0] = x[3] = cx - h, x[1] = x[2] = cx + h, y[0] = y[1] = cy - h, y[2] = y[3] = cy + h;
            if (q && q->st == 1) {                    // cracking: the lines spread, the pane trembles
                const float sh = 0.25f * sinf(q->t * 95.0f + (float)(i * 3 + j));
                crack = HplSat(q->t / 0.08f);
                for (k = 0; k < 4; ++k) x[k] += sh;
            } else if (q && q->st == 2) {             // falling: turning, fading
                const float c = cosf(q->rot), n = sinf(q->rot);
                for (k = 0; k < 4; ++k) {
                    const float lx = x[k] - cx, ly = y[k] - cy;
                    x[k] = cx + lx * c - ly * n, y[k] = cy + lx * n + ly * c;
                }
                a *= HplSat(1.0f - q->t / 0.75f), crack = 1.0f;
            } else if (q && q->st == 4) {             // folding in from its lower edge, catching the light
                const float u = HplSat(q->t / 0.34f), s = 1.0f - (1.0f - u) * (1.0f - u) * (1.0f - u);
                y[0] = y[1] = cy + h - 2.0f * h * s;
                glint = 0.55f * (1.0f - s) + 0.25f * sinf(HPL_PI * s);
            }
            if (a <= 0.003f) continue;
            HplPaneQuad(p, G, q, x, y, HstC(p->l, col, a));
            if (p->l->grey) HplPaneQuad(p, G, q, x, y, HstAdd(p->l, col, 0.45f * a));   // the coloured glass is dark in greys
            if (crack > 0.0f) HplPaneQuad(p, cracks, q, x, y, HstC(p->l, HstMap(p->l, 0xFFFFFFu, HSR_TEXT), crack * a));
            if (glint > 0.01f) HplPaneQuad(p, G, q, x, y, HstAdd(p->l, HplOwn(p->l, 0xFFFFFFu), glint * a));
            if (in->always > 0.01f && (!q || q->st == 0)) {  // Always: a dim light sweeps across, each pane glimmers on its own
                const float d = ((cx + cy) * 0.70710678f - sweep) / 5.0f;
                const float g = 0.30f * expf(-d * d) + 0.07f * (0.5f + 0.5f * sinf(in->secs * 1.6f + HplHash2(i, j, 977u) * 6.2831853f));
                HplPaneQuad(p, G, q, x, y, HstAdd(p->l, tint, g * in->always * al));
            }
        }
}
// Grunge: the burning cut edge, the heat from below (Always), the white-hot edge while it is rebuilt (regen)
static void HplFireEdge(const HplPen *p, HstCell F, const HplIn *in, float level, unsigned col, float al)
{
    const HstLook *l = p->l;
    const unsigned hot = l->vision == HBT_STOCK ? HplSum(0xFF6B1Au, 0.75f, col, 0.25f) : HplOwn(l, 0xFF6B1Au);
    const unsigned org = HplOwn(l, 0xFF6B1Au), red = HplOwn(l, 0xB31A08u);
    const float ys = HplSurfY(p->st, level, 0.0f, 0.0f, 0.0f), t = in->secs;
    const HstCol on = HstAdd(l, hot, (0.30f + 0.70f * in->heat) * (0.85f + 0.15f * sinf(t * 23.0f)) * al * (1.0f - in->regen));
    HplBand(p, F, ys, ys + 0.6f, HstAdd(l, HplOwn(l, 0xFFFFFFu), 0.28f * al), 0);
    HplBand(p, F, ys - 2.6f, ys, 0, on), HplBand(p, F, ys, ys + 1.3f, on, 0);
    if (in->always > 0.01f) {
        const float k = in->always * al * (0.80f + 0.20f * sinf(t * 2.1f) * sinf(t * 0.77f + 1.0f)), ym = ys + 0.45f * (31.0f - ys);
        const HstCol m = HstC(l, red, 0.35f * k);
        HplBand(p, F, ys, ym, 0, m), HplBand(p, F, ym, 31.0f, m, HstC(l, org, 0.70f * k)), HplBand(p, F, ym, 31.0f, 0, HstAdd(l, org, 0.30f * k));
    }
    if (in->regen > 0.01f) {
        const float k = in->regen * al, fl = 0.88f + 0.12f * sinf(t * 31.0f) * sinf(t * 13.0f);
        const unsigned o = HplOwn(l, 0xFF801Fu), r = HplOwn(l, 0x991A05u), w = HplOwn(l, 0xFFEDC7u);
        HplBand(p, F, ys - 2.0f, ys, 0, HstAdd(l, o, 0.65f * k * fl));
        HplBand(p, F, ys, ys + 1.0f, HstC(l, w, 0.95f * k), HstC(l, o, 0.85f * k));
        HplBand(p, F, ys, ys + 1.0f, HstAdd(l, w, 0.55f * k), 0);      // (over the metal's grey: nearly white)
        HplBand(p, F, ys + 1.0f, ys + 5.0f, HstC(l, o, 0.85f * k), HstC(l, r, 0.55f * k));
        HplBand(p, F, ys + 5.0f, ys + 11.0f, HstC(l, r, 0.55f * k), 0);
        HplBand(p, F, ys, ys + 1.6f, HstAdd(l, w, 0.85f * k * fl), 0);
    }
}
static unsigned HplFire(float t)                      // by temperature: 1 white-yellow, 0.66 orange, 0.33 deep red, 0 dark
{
    static const unsigned kC[4] = { 0x590800u, 0xD9380Au, 0xFF9E2Eu, 0xFFEBB3u };
    int i;
    t = HplSat(t) * 3.0f, i = t >= 3.0f ? 2 : (int)t;
    return HstMix(kC[i], kC[i + 1], t - (float)i);
}
static void HplEmbers(const HplPen *p, HstCell E, const HplIn *in, float al)   // E: 4 x 4 sprites of 16 units
{
    int i;
    for (i = 0; i < in->parts->nEmb; ++i) {
        const HplEmb *e = &in->parts->emb[i];
        const float u = HplSat(e->age / e->life), n = HplSat(e->age / 0.05f), x0 = -32.0f + 16.0f * (float)(e->kind & 3), y0 = -32.0f + 16.0f * (float)(e->kind >> 2 & 3);
        float r = 2.0f * e->r;
        HstCol c;
        HstXf t;
        if (fabsf(e->x) > 44.0f) continue;
        if (e->down == 1) {                           // a spark: a hot streak along its flight
            const float v = sqrtf(e->vx * e->vx + e->vy * e->vy), dx = v > 0.01f ? e->vx / v : 0.0f, dy = v > 0.01f ? e->vy / v : 1.0f, q = 0.6f * r;
            const unsigned f = HplOwn(p->l, HplFire(1.0f - 0.45f * u));
            const float k = 1.3f * n * (1.0f - u * u) * al, X = p->t.ox + p->t.s * e->x, Y = p->t.oy + p->t.s * e->y;
            HstLine(p->b, X - dx * q * p->t.s, Y - dy * q * p->t.s, X + dx * q * p->t.s, Y + dy * q * p->t.s, 0.32f * e->r * p->t.s, 0, HplLight(p->l, f, k));
            HplDot(p, e->x + dx * 0.55f * r, e->y + dy * 0.55f * r, 0.4f * r, 0.4f * r, HplLight(p->l, f, k));
            continue;
        }
        if (e->kind >= 8) c = HstC(p->l, HstMap(p->l, 0xEBEBEBu, HSR_LINE), n * (1.0f - u) * al);   // a shard of the metal
        else if (e->down == 2) c = HplLight(p->l, HplOwn(p->l, HplFire(1.0f - 0.65f * u)), 1.25f * n * (0.75f + 0.25f * HplNoise1(e->age * 13.0f + e->life * 53.0f)) * (1.0f - u * u) * al);
        else {
            c = HplLight(p->l, HplOwn(p->l, HplFire(1.0f - u)), 1.4f * n * (0.70f + 0.30f * HplNoise1(e->age * 17.0f + e->life * 53.0f)) * powf(1.0f - u, 0.8f) * al);
            r *= 0.55f + 0.45f * (1.0f - u);
        }
        t.s = p->t.s * r / 8.0f, t.ox = p->t.ox + p->t.s * e->x - t.s * (x0 + 8.0f), t.oy = p->t.oy + p->t.s * e->y - t.s * (y0 + 8.0f);
        HstCellQuad(p->b, E, &t, x0, y0, x0 + 16.0f, y0 + 16.0f, c);
    }
}
// the chain ring: a sector of its cell, clockwise from 12 o'clock
static void HplSector(const HplPen *p, HstCell R, float a0, float a1, HstCol c)
{
    const float rc = (HPL_RING_OUT + 0.5f) / cosf(HPL_PI / 96.0f);
    const int n = (int)HplClamp(ceilf((a1 - a0) / (2.0f * HPL_PI) * 96.0f), 1.0f, 96.0f);
    float x[3], y[3];
    HstCol cc[3];
    int i;
    if (!(a1 - a0 > 1e-5f)) return;
    x[0] = y[0] = 0.0f, x[1] = rc * sinf(a0), y[1] = -rc * cosf(a0), cc[0] = cc[1] = cc[2] = c;
    for (i = 1; i <= n; ++i) {
        const float a = a0 + (a1 - a0) * (float)i / (float)n;
        x[2] = rc * sinf(a), y[2] = -rc * cosf(a);
        HstCellTri(p->b, R, &p->t, x, y, cc);
        x[1] = x[2], y[1] = y[2];
    }
}
static void HplArc(HstBatch *b, float cx, float cy, float r0, float r1, float a0, float a1, HstCol in, HstCol out, int n)  // no soft edges
{
    float x[4], y[4];
    HstCol c[4];
    int i;
    if (!(r1 > r0) || !(a1 > a0)) return;
    x[0] = cx + r1 * sinf(a0), y[0] = cy - r1 * cosf(a0), x[2] = cx + r0 * sinf(a0), y[2] = cy - r0 * cosf(a0), c[0] = c[1] = out, c[2] = c[3] = in;
    for (i = 1; i <= n; ++i) {
        const float t = a0 + (a1 - a0) * (float)i / (float)n, s = sinf(t), k = cosf(t);
        x[1] = cx + r1 * s, y[1] = cy - r1 * k, x[3] = cx + r0 * s, y[3] = cy - r0 * k;
        HstQuad(b, x, y, c);
        x[0] = x[1], y[0] = y[1], x[2] = x[3], y[2] = y[3];
    }
}
static float HplBeat(float t, float rate, float w1, float at2, float w2, float k2)   // lub-dub, 0..1
{
    const float p = fmodf(t * rate, 1.0f), a = (p - 0.08f) / w1, b = (p - at2) / w2;
    return expf(-a * a) + k2 * expf(-b * b);
}

// The designed look under a vision, over the liquid and under the outline: everything cut out by the liquid's mask, never a box
static void HplVision(const HplPen *p, HstCell F, const HplIn *in, float level, float amp, float al)
{
    const HstLook *l = p->l;
    const float ys = HplSurfY(p->st, level, amp, in->secs, 0.0f), t = in->secs, o = HplMin(l->over, 1.35f) * al, u1 = 1.0f / p->t.s;
    int i;
    if (l->vision == HBT_STOCK) return;
    if (l->flames && level > 0.0005f)                 // Spirit Vision: tongues of a pale flame on the surface; few and slow when low
        for (i = 0; i < 13; ++i) {
            const float x = -26.0f + 52.0f * ((float)i + 0.5f) / 13.0f + 2.4f * (HplHash2(i, 3, 21u) - 0.5f), n = HplNoise1(t * (level < 0.25f ? 1.1f : 2.3f) + (float)i * 7.31f);
            const float y = HplSurfY(p->st, level, amp, t, x), h = (2.4f + 8.0f * n) * (0.6f + 0.4f * HplMin(level * 4.0f, 1.0f)), w = 2.6f + 2.6f * HplHash2(i, 4, 21u), sw = 2.6f * sinf(t * 1.7f + (float)i * 1.9f);
            static const float kUp[4] = { 0.0f, 0.38f, 0.72f, 1.0f }, kWide[4] = { 1.0f, 0.78f, 0.38f, 0.0f };
            const float top = HplMax(y - h, -31.5f) - y;
            int j;
            for (j = 0; j < 3; ++j) {                 // bright along its middle, nothing at its sides: no spikes
                const float ya = y + 0.8f + top * kUp[j], yb = y + 0.8f + top * kUp[j + 1], xa = x + sw * kUp[j] * kUp[j], xb = x + sw * kUp[j + 1] * kUp[j + 1];
                const HstCol ca = HstAdd(l, HstMix(l->full, l->half, kUp[j] * 1.6f), 0.70f * o * (0.45f + 0.55f * n) * (1.0f - 0.55f * kUp[j]));
                const HstCol cb = j == 2 ? 0 : HstAdd(l, HstMix(l->full, l->half, kUp[j + 1] * 1.6f), 0.70f * o * (0.45f + 0.55f * n) * (1.0f - 0.55f * kUp[j + 1]));
                int e;
                for (e = -1; e <= 1; e += 2) {
                    float xx[3], yy[3];
                    HstCol c[3];
                    xx[0] = xa, yy[0] = ya, c[0] = ca, xx[1] = xa + (float)e * w * kWide[j], yy[1] = ya, c[1] = 0, xx[2] = xb, yy[2] = yb, c[2] = cb;
                    HstCellTri(p->b, F, &p->t, xx, yy, c);
                    if (j < 2) xx[0] = xb + (float)e * w * kWide[j + 1], yy[0] = yb, c[0] = 0, HstCellTri(p->b, F, &p->t, xx, yy, c);
                }
            }
        }
    if (l->vision == HBT_SKETCH)                      // Memo Sketch: pencil hatching where the health is gone
        for (i = 0; i < 32; ++i) {
            const float k = -56.0f + 3.6f * (float)i, w = HplMax(0.34f, u1), y0 = HplMax(-27.0f, k - 28.0f + w), y1 = HplMin(HplMin(ys - 0.8f, 27.0f), k + 28.0f);
            float x[3], y[3];
            HstCol c[3];
            if (!(y1 > y0)) continue;
            c[0] = c[1] = c[2] = HstC(l, l->line, 0.60f * al);
            x[0] = k - y0, y[0] = y0, x[1] = k - y0 + w, y[1] = y0, x[2] = k - y1 + w, y[2] = y1;
            HstCellTri(p->b, F, &p->t, x, y, c);
            x[1] = x[2], y[1] = y[2], x[2] = k - y1, y[2] = y1;
            HstCellTri(p->b, F, &p->t, x, y, c);
        }
    if (level > 0.0005f && p->st != HSS_ABSTRACT && !l->heat) {   // the surface as a clear line: the level must read without colour
        const float w = HplMax(1.1f, 1.5f * u1);
        const HstCol c = l->vision == HBT_SKETCH ? HstC(l, l->outline, 0.9f * al) : HstC(l, l->hi, 0.85f * al), lift = HstAdd(l, l->hi, 0.55f * al);
        for (i = 0; i < 16; ++i) {                    // (the liquid's own strips, so it follows the swell)
            const float xa = -30.0f + 3.75f * (float)i, xb = xa + 3.75f, ya = HplSurfY(p->st, level, amp, t, xa), yb = HplSurfY(p->st, level, amp, t, xb);
            HplStrip(p, F, xa, ya - 0.5f * w, ya + 0.5f * w, xb, yb - 0.5f * w, yb + 0.5f * w, c, c);
            if (p->st == HSS_GLASS) HplStrip(p, F, xa, ya - 0.5f * w - u1, ya - 0.5f * w, xb, yb - 0.5f * w - u1, yb - 0.5f * w, 0, c);   // (a soft upper edge: the swell climbs in no steps)
            if (p->st == HSS_GRUNGE && l->vision != HBT_SKETCH) HplStrip(p, F, xa, ya - 0.5f * w, ya + 0.5f * w, xb, yb - 0.5f * w, yb + 0.5f * w, lift, lift);   // (dark steel)
        }
    }
    if (l->heat && in->regenAny > 0.01f && level > 0.0005f) {     // Thermal Vision: no drips; warmth climbs through the body instead
        const float f = fmodf(t * 0.75f, 1.0f), y = 31.0f + (ys - 33.0f) * f, k = 0.55f * in->regenAny * o * HplMin(4.0f * f, 1.0f) * HplMin(4.0f * (1.0f - f), 1.0f);
        const HstCol c = HstAdd(l, HplOwn(l, 0xFFFFFFu), k);
        HplBand(p, F, HplMax(y - 5.0f, ys), HplMax(y, ys), 0, c), HplBand(p, F, HplMax(y, ys), HplMax(y + 5.0f, ys), c, 0);
    }
    if (l->scan) {                                    // the amplifier's lines, on whole screen rows
        const float q = HplMax(3.0f, floorf(3.0f * p->b->px + 0.5f)), h = HplMax(1.0f, floorf(p->b->px + 0.5f));
        const float top = p->t.oy - HPL_IN * p->t.s, bot = p->t.oy + HPL_IN * p->t.s;
        const HstCol c = HstC(l, 0x000000u, l->scanA * o);
        float y = ceilf(top / q) * q;
        for (i = 0; i < 150 && y < bot; ++i, y += q) HplBand(p, F, (y - p->t.oy) / p->t.s, (y + h - p->t.oy) / p->t.s, c, c);
    }
    if (l->grain) {                                   // specks that jump twelve times a second
        const int f = (int)(t * 12.0f);
        for (i = 0; i < 30; ++i) {
            const float x = -26.0f + 52.0f * HplHash2(i, f, 11u), y = -26.0f + 52.0f * HplHash2(i, f, 12u), h = 0.5f * p->b->px, X = p->t.ox + p->t.s * x, Y = p->t.oy + p->t.s * y;
            const HstCol c = HstAdd(l, l->grainRgb, l->grainA * o * (0.35f + 0.65f * HplHash2(i, f, 13u)));
            if (HplDist(x, y) + HPL_WALL < -0.6f) HstRect(p->b, X - h, Y - h, X + h, Y + h, c, c);
        }
    }
}
// without the atlas (the bake is still running): the same reading from plain shapes
static void HplPlain(const HplPen *p, const HplIn *in, float level, unsigned col, float al)
{
    static const float kBox[3][4] = { { -HPL_H, -HPL_E, HPL_H, HPL_E }, { -HPL_E, -HPL_H, -HPL_H, HPL_H }, { HPL_H, -HPL_H, HPL_E, HPL_H } };
    static const float kO[13][2] = { { -HPL_H, -HPL_E }, { HPL_H, -HPL_E }, { HPL_H, -HPL_H }, { HPL_E, -HPL_H }, { HPL_E, HPL_H }, { HPL_H, HPL_H }, { HPL_H, HPL_E },
                                     { -HPL_H, HPL_E }, { -HPL_H, HPL_H }, { -HPL_E, HPL_H }, { -HPL_E, -HPL_H }, { -HPL_H, -HPL_H }, { -HPL_H, -HPL_E } };
    const HstCol back = HstC(p->l, p->l->track, 0.65f * al), f = HstC(p->l, col, al), o = HstC(p->l, p->l->outline, 0.9f * al);
    const float ox = p->t.ox, oy = p->t.oy, s = p->t.s, ys = HplClamp(HplSurfY(HSS_FLAT, level, 0.0f, 0.0f, 0.0f), -HPL_E, HPL_E);
    const float vis = in->chargeVis * al, ch = 2.0f * HPL_PI * HplSat(in->charge), r0 = (HPL_RING_R - 3.0f) * s, r1 = (HPL_RING_R + 3.0f) * s;
    int i;
    for (i = 0; i < 3; ++i) {
        const float x0 = floorf(ox + s * kBox[i][0] + 0.5f), x1 = floorf(ox + s * kBox[i][2] + 0.5f), y0 = floorf(oy + s * kBox[i][1] + 0.5f), y1 = floorf(oy + s * kBox[i][3] + 0.5f);
        const float y = level > 0.0005f ? HplClamp(floorf(oy + s * ys + 0.5f), y0, y1) : y1;   // (whole pixels: no seam between the three)
        if (y > y0) HstRect(p->b, x0, y0, x1, y, back, back);
        if (y < y1) HstRect(p->b, x0, y, x1, y1, f, f);
    }
    for (i = 0; i < 12; ++i) HstLine(p->b, ox + s * kO[i][0], oy + s * kO[i][1], ox + s * kO[i + 1][0], oy + s * kO[i + 1][1], HplMax(1.2f * s, 1.0f), o, o);
    if (vis > 0.003f) {
        const HstCol e = HstC(p->l, p->l->ringEmpty, 0.6f * vis), g = HstC(p->l, p->l->ringFill, vis * in->chargeFade);
        if (ch < 2.0f * HPL_PI - 0.01f) HstRing(p->b, ox, oy, r0, r1, ch, 2.0f * HPL_PI, e, e);
        if (ch > 0.01f) HstRing(p->b, ox, oy, r0, r1, 0.0f, ch, g, g);
    }
}
// the plus and its ring about ox, oy (pixels) at s pixels a unit
static void HplAt(HstBatch *b, const HstLook *l, const HplIn *in, float ox, float oy, float s)
{
    const float al = HplSat(in->alpha), S = HplClamp(l->bright, 0.0f, 1.0f), u1 = 1.0f / s, t = in->secs, shown = HplSat(in->shown), flash = HplSat(in->flash);
    const float amp = 0.18f + HplClamp(in->wave, 0.0f, 2.2f) + (in->parts ? 0.20f * in->parts->flow : 0.0f);
    float level = shown, alP = al, g = 0.0f;
    unsigned col = HstValueRgb(l, shown), colS, gc = 0xFFFFFFu;
    HplPen p, q;
    HstCell F;
    if (!(al > 0.002f) || !(s > 0.0f) || !(s < 1000.0f) || !(ox == ox) || !(oy == oy) || !(t == t)) return;
    p.b = b, p.l = l, p.t.ox = ox, p.t.oy = oy, p.t.s = s, p.st = l->style > HSS_STOCK && l->style < HSS_N ? l->style : HSS_GLASS;
    if (p.st == HSS_FLAT && level > 0.0005f) level = HplMax(floorf(level / 0.04f + 0.5f) * 0.04f, 0.04f);  // Flat moves in 4 % steps
    if (p.st == HSS_ABSTRACT && flash > 0.0f)         // a hit turns the glass to its opposite colour for a moment (a vision: to its light)
        col = HstMix(col, l->vision == HBT_STOCK ? ~col & 0xFFFFFFu : l->hi, 0.85f * flash);
    colS = HplMul(col, S, 0.0f);
    if (!l->cells) { HplPlain(&p, in, level, colS, al); return; }
    F = HstCellOf(p.st, HSA_FILL, 0);
    q = p;
    if (p.st == HSS_GRUNGE && flash > 0.0f && in->parts)   // a hit shakes the plate (not the ring) and makes it flicker
        q.t.ox += in->parts->jx * 0.9f * flash * s, q.t.oy += in->parts->jy * 0.9f * flash * s, alP = al * (1.0f - 0.25f * flash * in->parts->jdim);
    // 1 the body
    if (l->vision == HBT_SKETCH) {                    // paper, with a little of the style's own grain
        const float e = (HPL_E - 1.8f) * s, h = (HPL_H - 1.8f) * s, X = floorf(q.t.ox - h + 0.5f), Z = floorf(q.t.ox + h + 0.5f), Y0 = q.t.oy - h, Y1 = q.t.oy + h;
        const HstCol c = HstC(l, l->glass, 0.92f * alP);
        HstRect(b, X, q.t.oy - e, Z, q.t.oy + e, c, c), HstRect(b, q.t.ox - e, Y0, X, Y1, c, c), HstRect(b, Z, Y0, q.t.ox + e, Y1, c, c);
        HstCellQuad(b, F, &q.t, -32.0f, -32.0f, 32.0f, 32.0f, HstC(l, l->glass, 0.25f * alP));
    }
    else if (p.st == HSS_FLAT) HstCellQuad(b, HstCellOf(p.st, HSA_BODY, 0), &q.t, -32.0f, -32.0f, 32.0f, 32.0f, HstC(l, HplMul(l->glass, 0.135f, 0.0f), 0.62f * alP));
    else HstCellQuad(b, HstCellOf(p.st, HSA_BODY, 0), &q.t, -32.0f, -32.0f, 32.0f, 32.0f, HstC(l, HplMul(l->glass, 0.55f + 0.45f * S, 0.0f), alP));
    // 2 the health
    if (p.st == HSS_ABSTRACT) HplPanes(&q, F, HstCellOf(p.st, HSA_EXTRA, 0), in, shown, col, alP);
    else if (level > 0.0005f) {
        if (p.st == HSS_GRUNGE) {                     // the steel keeps its own colours, tinted 35 %; under a vision it takes the look's colour
            const unsigned c = l->vision == HBT_SKETCH ? HplMul(col, 1.7f, 0.08f) : l->grey ? col : HplMul(col, 0.35f, 0.65f);
            HplLiquid(&q, F, level, amp, t, c, c, 0, 0.3f * u1, 0.0f, 4, alP);
            if (l->grey) HplBand(&q, F, HplSurfY(p.st, level, 0.0f, 0.0f, 0.0f), 31.0f, HstAdd(l, col, 0.60f * alP), HstAdd(l, col, 0.45f * alP));
            HplFireEdge(&q, F, in, level, col, alP);
        } else if (p.st == HSS_FLAT) HplLiquid(&q, F, level, amp, t, HplMul(colS, l->grey ? 0.92f : 0.72f, 0.0f), HplMul(colS, l->grey ? 0.92f : 0.72f, 0.0f), 0, 0.45f * u1, 0.0f, 16, alP);
        else {
            const unsigned hi = HplMul(HplSum(colS, 0.55f, l->hi, 1.0f), 0.5f + 0.5f * S, 0.0f);
            HplLiquid(&q, F, level, amp, t, HplMul(colS, 1.10f, 0.04f), HplMul(colS, 0.80f, 0.0f), hi, 0.9f * u1, l->heat ? 0.0f : 0.60f, 16, alP);
            if (in->parts && in->parts->nCirc && !l->heat) HplCircles(&q, F, in, level, HplMul(colS, 0.45f, 0.55f), alP);
        }
    }
    // 2b the part a hit took: Flat keeps it white a moment (Thermal Vision: every liquid, in the cold blue of lost heat)
    if (p.st == HSS_FLAT || (l->heat && p.st != HSS_ABSTRACT)) {
        const float lost = p.st == HSS_FLAT ? floorf(HplSat(in->lost) / 0.04f + 0.5f) * 0.04f : HplSat(in->lost);
        const unsigned w = l->heat ? 0x5CC8FFu : l->vision == HBT_STOCK ? HplMul(HplMul(col, 0.25f, 0.75f), 0.6f + 0.4f * S, 0.0f) : l->hi;
        const HstCol c = HstC(l, w, (l->heat ? 0.75f : 0.9f) * alP);
        if (lost > level + 0.003f) HplBand(&q, F, HplSurfY(HSS_FLAT, lost, 0.0f, 0.0f, 0.0f), HplSurfY(HSS_FLAT, level, 0.0f, 0.0f, 0.0f), c, c);
    }
    // 2c regen: Glass drips, Flat fades in pool light (two of its 16 frames crossfaded)
    if (p.st == HSS_GLASS && in->parts && !l->heat && (in->parts->nSeg || in->parts->nDrop || in->parts->nRip || in->parts->bead > 0.01f)) HplDrip(&q, in, level, colS, amp, alP);
    if (p.st == HSS_FLAT && in->regen > 0.01f && level > 0.0005f && !l->heat) {
        const float ca = HplClamp(in->caust, 0.0f, 15.999f), fr = ca - floorf(ca), k = 0.95f * HplSat(in->regen) * alP, ys = HplSurfY(p.st, level, 0.0f, 0.0f, 0.0f);
        const unsigned c = l->vision == HBT_STOCK ? HplSum(colS, 0.35f, 0x8CD1FFu, 0.65f * (0.5f + 0.5f * S)) : l->hi;
        const HstCol c0 = l->vision == HBT_SKETCH ? HstC(l, l->glass, 0.7f * k * (1.0f - fr)) : HstAdd(l, c, k * (1.0f - fr));   // (paper lines in the ink)
        const HstCol c1 = l->vision == HBT_SKETCH ? HstC(l, l->glass, 0.7f * k * fr) : HstAdd(l, c, k * fr);
        HplBand(&q, HstCellOf(p.st, HSA_EXTRA, (int)ca), ys, 31.0f, c0, c0);
        HplBand(&q, HstCellOf(p.st, HSA_EXTRA, ((int)ca + 1) & 15), ys, 31.0f, c1, c1);
    }
    HplVision(&q, F, in, level, p.st == HSS_GLASS ? amp : 0.0f, alP);
    // 3 the outline (Abstract throbs on a hit)
    {
        HstXf o = q.t;
        const HstCell O = HstCellOf(p.st, HSA_OVER, 0);
        if (p.st == HSS_ABSTRACT) o.s *= 1.0f + 0.07f * flash * sinf(t * 38.0f);
        HstCellQuad(b, O, &o, -32.0f, -32.0f, 32.0f, 32.0f, HstC(l, HplMul(l->outline, 0.45f + 0.55f * S, 0.0f), alP));
        if (l->grey && l->vision != HBT_SKETCH)      // the art's frames are dark in greys: lift them
            HstCellQuad(b, O, &o, -32.0f, -32.0f, 32.0f, 32.0f, HstAdd(l, l->outline, p.st == HSS_GLASS || p.st == HSS_FLAT ? 0.20f * alP : 0.55f * alP));
        if ((l->vision == HBT_MONO || l->vision == HBT_IR) && in->hid.pulse && shown < 0.25f && shown < 1.0f) {   // low: the rim blinks, no colour needed
            const float f = fmodf(t * 1.15f, 1.0f), k = HplSmooth(0.0f, 0.06f, f) * (1.0f - HplSmooth(0.42f, 0.55f, f));
            HstCellQuad(b, O, &o, -32.0f, -32.0f, 32.0f, 32.0f, HstAdd(l, l->hi, k * alP));
        }
    }
    if (p.st == HSS_GRUNGE && in->parts && in->parts->nEmb) HplEmbers(&q, HstCellOf(p.st, HSA_EXTRA, 0), in, alP);   // the sparks fly out past the frame
    // 4 the glow: a hit, a heal, the low-health heartbeat
    if (in->hid.pulse) {
        if (flash > 0.0f) g = 0.60f * powf(flash, 1.5f), gc = HplMul(col, 0.5f, 0.5f);
        else if (in->heal > 0.0f) g = 0.45f * sinf(HPL_PI * HplSat(in->heal)), gc = l->heal;
        if (level < 0.25f) {
            const float k = l->flames ? 0.34f * (0.35f + 0.65f * HplNoise1(t * 1.6f)) * sqrtf(1.0f - level / 0.25f)     // Spirit Vision: a slow flicker
                                      : 0.42f * HplBeat(t, 1.15f, 0.05f, 0.30f, 0.05f, 0.6f) * sqrtf(1.0f - level / 0.25f);
            if (k > g) g = k, gc = l->beat;
        }
    }
    if (g > 0.003f) HstCellQuad(b, HstCellOf(p.st, HSA_GLOW, 0), &p.t, -40.0f, -40.0f, 40.0f, 40.0f, HstAdd(l, gc, g * al));
    if (l->halo) HstCellQuad(b, HstCellOf(p.st, HSA_GLOW, 0), &p.t, -40.0f, -40.0f, 40.0f, 40.0f, HstAdd(l, l->haloRgb, 1.6f * l->haloA * l->over * al));
    if (l->heat) HstCellQuad(b, HstCellOf(p.st, HSA_GLOW, 0), &p.t, -40.0f, -40.0f, 40.0f, 40.0f, HstAdd(l, HstValueRgb(l, shown), 0.16f * l->over * al));
    // 5 the chain ring: filled links up to the charge, empty ones from there
    {
        const float rv = HplSat(in->chargeVis) * al, ch = HplSat(in->charge), ang = 2.0f * HPL_PI * ch, fa = rv * HplSat(in->chargeFade);
        const HstCell R = HstCellOf(p.st, HSA_RING, 0);
        if (!(rv > 0.003f)) return;
        HplSector(&p, R, ang, 2.0f * HPL_PI, HstC(l, l->ringEmpty, (0.50f + 0.15f * HplMin(ch * 4.0f, 1.0f)) * rv));
        if (ang > 0.0f) {
            HplSector(&p, R, 0.0f, ang, HstC(l, l->ringFill, fa));
            if (ch < 0.999f && in->chargeFade >= 1.0f)    // a soft spark at the front of the fill
                HplDot(&p, HPL_RING_R * sinf(ang), -HPL_RING_R * cosf(ang), 5.5f, 5.5f, HstAdd(l, l->ringFill, 0.55f * fa));
        }
        if (ch >= 0.999f && in->chargeFade >= 1.0f) {     // full: a soft pulse, brighter as it fills
            const HstCol c = HstAdd(l, l->ringFill, (0.20f + 0.16f * (0.5f + 0.5f * sinf(t * 2.0f * HPL_PI * 1.6f)) + 0.55f * HplSat(in->chargeFull)) * rv);
            HplArc(b, ox, oy, (HPL_RING_R - 7.5f) * s, HPL_RING_R * s, 0.0f, 2.0f * HPL_PI, 0, c, 64);
            HplArc(b, ox, oy, HPL_RING_R * s, (HPL_RING_R + 7.5f) * s, 0.0f, 2.0f * HPL_PI, c, 0, 64);
        }
    }
}

// ---------------------------------------------------------------- 3. the player's curse ring (hudbars.inc HbRingDraw's shape)
static HstCol HplInk(const HstLook *l, unsigned rgb, int role, float a) { return HstC(l, HstMap(l, rgb, role), a); }
// the letters of the companion's ring (hudbars.inc HbTinyText), centred on cx: HstStroke's soft edges would cost ten times the vertices
static void HplTag(HstBatch *b, const HstLook *l, float cx, float top, float u, const char *t, unsigned rgb, float a, float px)
{
    const float x0 = cx - 0.5f * (float)HbTinyWidth(t) * u;
    int pass, i;
    for (pass = l->vision == HBT_SKETCH; pass < 2; ++pass) {   // a dark copy one pixel down-right first (not on paper)
        const HstCol c = pass ? HstC(l, rgb, 0.92f * a) : HstC(l, l->shadow, 0.70f * a);
        const float o = pass ? 0.0f : px;
        const char *p;
        float x = x0 + o;
        HstCol k[4];
        k[0] = k[1] = k[2] = k[3] = c;
        for (p = t; *p; ++p) {
            const HbGlyphDef *g = HbGlyphOf(*p);
            if (!g) continue;
            for (i = 0; i < g->n; ++i) {
                const HbStroke *q = &g->s[i];
                float X[4], Y[4];
                X[0] = x + q->x0 * u, X[1] = x + q->x1 * u, X[2] = X[0] + q->slant * u, X[3] = X[1] + q->slant * u;
                Y[0] = Y[1] = top + o + q->y0 * u, Y[2] = Y[3] = top + o + q->y1 * u;
                HstQuad(b, X, Y, k);
            }
            x += (float)(g->adv + 1) * u;
        }
    }
}
static float HplCurseSize(const HplIn *in)            // [HUD] CurseSize: percent (100), or a factor (1)
{
    const float z = in->hid.curseSize > 8.0f ? in->hid.curseSize / 100.0f : in->hid.curseSize;
    return HplClamp(z, 0.25f, 4.0f);
}
static void HplCurseAt(HstBatch *b, const HstLook *l, const HplIn *in, float cx, float cy, float sy, float px)   // sy = pixels a canvas row
{
    static const unsigned kSeg[4][2] = { { 0x7A5864u, 0x34222Au }, { 0x9A3050u, 0x420E20u }, { 0xB01A30u, 0x500610u }, { 0xD0182Cu, 0x640812u } };
    static const unsigned kGlow[4] = { 0xC8A8B4u, 0xF06A8Cu, 0xFF5060u, 0xFF3040u }, kName[4] = { 0xC6BCC2u, 0xD0A8C6u, 0xDC8EAEu, 0xEC7478u };
    static const float kOpen[4] = { 0.15f, 0.40f, 0.70f, 1.0f };
    const float A0 = -2.3561945f, SPAN = 4.712389f, z = HplCurseSize(in), R = HPL_CURSE_R * z * sy, r1 = R, r0 = R - HPL_CURSE_BW * z * sy;
    const float a = HplSat(in->curseA), v = HplSat(in->curse), pulse = HplSat(in->cursePulse), plate = HplMax(5.0f * z * px, 3.0f * px), all = 2.0f * HPL_PI;
    const int st = in->curseStage < 0 ? 0 : in->curseStage > 3 ? 3 : in->curseStage, N = (int)HplClamp(ceilf(all * z / 0.105f), 24.0f, 96.0f), M = (int)ceilf((float)N * 0.75f);
    const float beat = st == 3 ? HplMin(HplBeat(in->secs, 1.1f, 0.05f, 0.30f, 0.06f, 0.7f), 1.0f) : 0.0f;
    const HstCol rim = HplInk(l, 0x000000u, HSR_BACK, 0.85f * a), hair = HplInk(l, 0xCDBFC6u, HSR_LINE, 0.30f * a);
    float bs[5];
    int bst[5], nb = 1, i;
    if (!(a > 0.003f) || !(R > 1.0f) || !(cx == cx) || !(cy == cy)) return;
    HplArc(b, cx, cy, 0.0f, R + 2.0f * px, 0.0f, all, HplInk(l, 0x000000u, HSR_BACK, 0.55f * a), HplInk(l, 0x000000u, HSR_BACK, 0.45f * a), 24);
    HplArc(b, cx, cy, R + 2.0f * px, R + plate, -HPL_PI, HPL_PI, HplInk(l, 0x000000u, HSR_BACK, 0.45f * a), 0, N);
    HplArc(b, cx, cy, r0 - px, r1 + px, A0 - 0.03f, A0 + SPAN + 0.03f, rim, rim, M);
    HplArc(b, cx, cy, r1 + px, r1 + 2.0f * px, A0 - 0.03f, A0 + SPAN + 0.03f, hair, hair, M);
    HplArc(b, cx, cy, r0, r1, A0, A0 + SPAN, HplInk(l, 0x3A2630u, HSR_BACK, 0.85f * a), HplInk(l, 0x241A20u, HSR_BACK, 0.85f * a), M);
    bs[0] = 0.0f, bst[0] = 0;
    for (i = 0; i < 3; ++i)                           // the fill, each piece in its stage's colour; a full, latched meter all in the last one
        if (in->curseTh[i] > bs[nb - 1] && in->curseTh[i] < 1.0f) bs[nb] = in->curseTh[i], bst[nb++] = i + 1;
    bs[nb] = 1.0f;
    for (i = 0; i < nb; ++i) {
        const float e = HplMin(v, bs[i + 1]), k = HplMin(1.15f * a * (1.0f + 0.25f * beat), 1.0f);
        const int ss = st == 3 && !(in->curseTh[2] < 1.0f) ? 3 : bst[i];
        const unsigned c0 = HstMix(kSeg[ss][0], kGlow[ss], 0.25f * beat + 0.35f * pulse), c1 = HstMix(kSeg[ss][1], kSeg[ss][0], 0.35f);
        if (e > bs[i]) HplArc(b, cx, cy, r0, r1, A0 + SPAN * bs[i], A0 + SPAN * e, HplInk(l, c1, HSR_FILL, k), HplInk(l, c0, HSR_FILL, k), (int)ceilf((e - bs[i]) * (float)M));
    }
    if (v > 0.004f) {                                 // the light outer row and the leading edge
        const float g = A0 + SPAN * v;
        const HstCol sheen = HstC(l, l->vision == HBT_STOCK ? 0xFFFFFFu : l->hi, 0.18f * a), edge = HstC(l, l->vision == HBT_STOCK ? 0xFFE0E8u : l->vision == HBT_SKETCH ? l->text : l->hi, 0.80f * a);
        HplArc(b, cx, cy, r1 - px, r1, A0, g, sheen, sheen, (int)ceilf(v * (float)M));
        HplArc(b, cx, cy, r0 - px, r1 + px, g - 0.035f, g, edge, edge, 1);
    }
    for (i = 0; i < 3; ++i) {                         // a thorn at each stage's mark (lit when passed), a cut through the band
        const float mk = in->curseTh[i], g = A0 + SPAN * mk, sn = sinf(g), cs = -cosf(g), L = z * 4.2f * px + 0.10f * R, base = r1 + 0.5f * px, w = z * 1.6f * px + 0.04f * R;
        const unsigned c = v >= mk ? HstMap(l, kGlow[i + 1], HSR_FILL) : HstMap(l, 0x8E8496u, HSR_LINE);
        float x[3], y[3];
        HstCol k[3];
        if (!(mk > 0.0f && mk < 1.0f)) continue;
        x[0] = cx + sn * base - cs * w, y[0] = cy + cs * base + sn * w, x[1] = cx + sn * base + cs * w, y[1] = cy + cs * base - sn * w, x[2] = cx + sn * (base + L), y[2] = cy + cs * (base + L);
        k[0] = k[1] = HstC(l, c, v >= mk ? 0.9f * a : a), k[2] = HstC(l, l->vision == HBT_STOCK ? HstMix(c, 0xFFFFFFu, 0.3f) : c, v >= mk ? 0.9f * a : a);
        HstTri(b, x, y, k);
        HplArc(b, cx, cy, r0, r1, g - 0.018f, g + 0.018f, rim, rim, 1);
    }
    if (in->curseLine > 0.004f && in->curseLine < 1.0f) {  // v3.98.0 HUD: a thin light cut through the band where the true curse is (her CrRingDraw)
        const float g = A0 + SPAN * in->curseLine, r = r1 + 2.0f * z * px;
        const HstCol dark = HplInk(l, 0x000000u, HSR_BACK, 0.9f * a), lit = HstC(l, l->vision == HBT_STOCK ? 0xFFF4DCu : l->vision == HBT_SKETCH ? l->text : l->hi, a);
        HplArc(b, cx, cy, r0 - px, r, g - 0.050f, g + 0.050f, dark, dark, 1);
        HplArc(b, cx, cy, r0 - px, r, g - 0.024f, g + 0.024f, lit, lit, 1);
    }
    {                                                 // a dark well with an eye of the stage's colour that opens with the stage
        const unsigned ec = HstMap(l, kGlow[st], HSR_FILL);
        const float rest = HplSat(in->curseRest), open = kOpen[st] * (1.0f - rest) - 0.28f * rest;  // v3.98.0 HUD: the floating attack rests: a closed, dim eye
        const float ew = (r0 - 4.0f * z * px) * 0.85f, eh = ew * (0.18f + 0.42f * open);
        const float glow = HplMin((0.45f + 0.35f * kOpen[st]) * a * (1.0f + 0.6f * beat + 0.8f * pulse), 1.0f) * (1.0f - 0.65f * rest), core = HplMin(glow * 1.4f, 1.0f);
        float x[4], y[4];
        HstCol c[4];
        HplArc(b, cx, cy, 0.0f, r0 - 2.0f * z * px, 0.0f, all, HplInk(l, 0x0C080Au, HSR_BACK, 0.80f * a), HplInk(l, 0x1A1014u, HSR_BACK, 0.80f * a), 24);
        HplArc(b, cx, cy, r0 - 2.0f * px, r0 - px, A0 - 0.03f, A0 + SPAN + 0.03f, hair, hair, M);
        x[0] = x[3] = cx, x[1] = cx + ew, x[2] = cx - ew, y[0] = cy - eh, y[1] = y[2] = cy, y[3] = cy + eh;
        c[0] = c[3] = HstC(l, HplMul(ec, 0.6f, 0.0f), glow), c[1] = c[2] = 0;
        HstQuad(b, x, y, c);
        if (eh > 0.1f * ew)                           // v3.98.0 HUD: a closed eye has no pupil (at rest 0 always true)
        HplArc(b, cx, cy, 0.0f, HplMax(eh * 0.55f, 1.5f * z * px), 0.0f, all, HstC(l, l->vision == HBT_STOCK ? HstMix(ec, 0xFFFFFFu, 0.35f) : ec, core), HstC(l, ec, 0.6f * glow), 24);
    }
    if (pulse > 0.0f) {                               // a stage crossing: a ring that swells out and fades (up warm, down cold)
        const float rr = R + (2.0f + 16.0f * (1.0f - pulse)) * z * px, w = 2.5f * z * px;
        const HstCol c = HstC(l, HstMap(l, in->cursePulseUp ? kGlow[st] : 0xB8C8E0u, HSR_FILL), 0.85f * pulse * a);
        const int n = (int)HplClamp(ceilf(all * z / 0.14f), 24.0f, 96.0f);
        HplArc(b, cx, cy, rr - w, rr, -HPL_PI, HPL_PI, 0, c, n), HplArc(b, cx, cy, rr, rr + w, -HPL_PI, HPL_PI, c, 0, n);
    }
    if (in->curseTag) HplTag(b, l, cx, cy + (HPL_CURSE_R + 3.4f) * z * sy, 0.92f * z * sy, in->curseTag, HstMap(l, 0xCDBFC6u, HSR_TEXT), 0.9f * a, px);
    if (in->curseName && in->curseLabelA > 0.02f) HplTag(b, l, cx, cy + (HPL_CURSE_R + 9.6f) * z * sy, 1.08f * z * sy, in->curseName, HstMap(l, kName[st], HSR_TEXT), HplSat(in->curseLabelA), px);
}

// ---------------------------------------------------------------- 4. the two entry points
// a canvas x (0..512) in pixels: the window mod's squeeze about the middle, and HUD Width moving the side pieces outward
static float HplPxX(float x, const HplIn *in, float w)
{
    const float S = in->squeeze > 1.001f && in->squeeze <= 16.0f ? in->squeeze : 1.0f, side = HplClamp((x - 256.0f) / 128.0f, -1.0f, 1.0f);
    return 0.5f * w + (x + side * HplClamp(in->shift, 0.0f, 4096.0f) - 256.0f) * w / (512.0f * S);
}
// where HplDraw puts the plus: its centre and the pixels a unit; box = nothing of it at rest lies outside
static void HplPlace(const HplIn *in, float w, float h, float *ox, float *oy, float *s, float box[4])
{
    const float sc = HplClamp(in->size, 0.25f, 4.0f), S = in->squeeze > 1.001f && in->squeeze <= 16.0f ? in->squeeze : 1.0f, v = h / 448.0f;
    const float sx = (float)(in->shakeX < -1 ? -1 : in->shakeX > 1 ? 1 : in->shakeX), sy = (float)(in->shakeY < -1 ? -1 : in->shakeY > 1 ? 1 : in->shakeY);
    *s = sc * v;
    *ox = HplPxX((in->hid.x + HPL_RING_OUT * sc) * v * 512.0f * S / w, in, w) + 1.5f * sx * *s;   // (hid.x is in rows, so the plus keeps its corner at any shape)
    *oy = (in->hid.y + HPL_RING_OUT * sc) * v + 1.5f * sy * *s;
    if (box) box[0] = *ox - HPL_EXT * *s, box[1] = *oy - HPL_EXT * *s, box[2] = *ox + HPL_EXT * *s, box[3] = *oy + HPL_EXT * *s;
}
static void HplDraw(HstBatch *b, const HstLook *l, const HplIn *in)
{
    float ox, oy, s;
    if (!b || !l || !in || !(b->w >= 64.0f) || !(b->h >= 64.0f)) return;
    HplPlace(in, b->w, b->h, &ox, &oy, &s, NULL);
    HplAt(b, l, in, ox, oy, s);
    if (in->curseOn) HplCurseAt(b, l, in, HplPxX(in->hid.curseX, in, b->w), in->hid.curseY * b->h / 448.0f, b->h / 448.0f, b->px);
}
// The box is filled whatever size, place, HUD Width and shake say; with curseOn the curse ring stands to the right of the plus.
static void HplSample(HstBatch *b, const HstLook *l, float x0, float y0, float x1, float y1, const HplIn *in)
{
    const float W = x1 - x0, H = y1 - y0, z = in ? HplCurseSize(in) : 1.0f, rw = 26.0f * z;
    float cw, s, c0, c1, c2, c3, x;
    if (!b || !l || !in || !(W >= 8.0f) || !(H >= 8.0f) || !(W < 1e5f) || !(H < 1e5f) || !(x0 == x0) || !(y0 == y0)) return;
    cw = 2.0f * HPL_EXT + (in->curseOn ? 6.0f + 2.0f * rw : 0.0f);
    s = HplMin(W / cw, H / HplMax(2.0f * HPL_EXT, in->curseOn ? 60.0f * z : 0.0f));
    c0 = b->cx0, c1 = b->cy0, c2 = b->cx1, c3 = b->cy1;    // falling glass and sparks end at the box; the caller's clip comes back
    HstClip(b, HplMax(x0, c0), HplMax(y0, c1), HplMin(x1, c2), HplMin(y1, c3));
    x = 0.5f * (x0 + x1) - 0.5f * cw * s;
    HplAt(b, l, in, x + HPL_EXT * s, 0.5f * (y0 + y1), s);
    if (in->curseOn) HplCurseAt(b, l, in, x + (2.0f * HPL_EXT + 6.0f + rw) * s, 0.5f * (y0 + y1) - 3.5f * z * s, s, HplMax(1.0f, s * 448.0f / 1080.0f));
    HstClip(b, c0, c1, c2, c3);
}
#endif
