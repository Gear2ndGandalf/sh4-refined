// ================================================================ v3.86 U4: the HUD host, the pure part
// Who draws what (the ownership table shared with Playable Eileen, "PE"), when the plus is drawn, its fade and charge, the import
// of PE's [HUD] settings and the sample of the Options pages. No game memory, no clock, no ini, no Direct3D: hud.inc hands
// everything in. Test: test\hud_test.c (build_hud_test.cmd).
//
// The table (bits: 1 the plus with its charge ring and regen effect, 2 the player's curse ring, 4 the belt cursor's colours, 8 the
// examine icon). "ours" = SH4 Refined draws it; "hers" = PE does, as before v3.86.
//   situation                      1 plus    2 curse ring   4 belt    8 icon
//   no PE                          ours      nobody         ours      ours
//   PE Off (Henry)                 ours      nobody         ours      ours
//   PE On that knows us            ours      ours           ours      ours      (each only when its bit is in PE's `knows`)
//   an older PE On                 ours      hers           hers      hers
//   HUD Style Stock                PE's own setting, or the game's gauge: 1 and 2 are not ours; 4 and 8 as above
//   v3.98.0 HUD: for a PE that knows us a piece is ours only while we can draw it (HudOwnCan): else its bit leaves `owns` and she draws hers
// "ours" for the plus against ANY of the others needs no word from PE: while the game's own HUD call runs, the gauge's "visible"
// word [0x108DAC4] is 0; the stock gauge asks it first, and so does PE's plus. That is done only in a frame in which our own
// plus was in charge, so there are never two gauges and never none.
#ifndef HUD_SIM_H
#define HUD_SIM_H
#include <stdlib.h>
#include <string.h>
#include "hudset_sim.h"

enum { HUDB_PLUS = 1, HUDB_CURSE = 2, HUDB_BELT = 4, HUDB_ICON = 8 };
enum { HUDP_NONE, HUDP_OFF, HUDP_OLD, HUDP_NEW, HUDP_N };  // Playable Eileen: not there; Off; On without / with SH4PE_HudYield
static const char *const kHudPeName[HUDP_N] = { "no Playable Eileen", "Playable Eileen Off (Henry)", "an older Playable Eileen On", "Playable Eileen On" };

// enabled = SH4PE_Enabled() (1, 0, -1 no such export); loaded = SH4PE_Patches is there; yields = SH4PE_HudYield is there and valid.
// A build without SH4PE_Enabled has no Off: it is On.
static int HudPeKind(int enabled, int loaded, int yields)
{
    if (enabled < 0) return loaded ? HUDP_OLD : HUDP_NONE;
    return !enabled ? HUDP_OFF : yields ? HUDP_NEW : HUDP_OLD;
}
// the pieces that are ours. knows = PE's SH4PE_HudYield.knows; works = our drawing can run at all (its hook is in, no fault, the
// style module on)
static unsigned HudOwnBits(int pe, unsigned knows, int style, int works)
{
    unsigned o = 0;
    if (style > 0 && works) o |= HUDB_PLUS;
    if (works && pe == HUDP_NEW && (knows & HUDB_CURSE)) o |= HUDB_CURSE;  // v3.114.0 RING: with Style Stock too: the ring stands beside the game's own gauge
    if (pe == HUDP_NONE || pe == HUDP_OFF) o |= HUDB_BELT | HUDB_ICON;
    else if (pe == HUDP_NEW) o |= knows & (HUDB_BELT | HUDB_ICON);
    return o;
}

// v3.98.0 HUD: the pieces she gives us are ours only while we can really draw them; else the bit leaves `owns` and hers comes back in the same
// frame. can = SH4R_Hud.can; iconOk = the examine icon as its row asks for it can be drawn (HbltIconOk). Without her, and with an older one, nobody
// is there to take a piece back: as before
static unsigned HudOwnCan(unsigned own, int pe, unsigned can, int iconOk)
{
    return pe != HUDP_NEW ? own : own & can & (iconOk ? ~0u : ~(unsigned)HUDB_ICON);
}

// ---------------------------------------------------------------- v3.98.0 HUD: the player's curse ring as she draws it (her CrFrame)
// Her export SH4PE_Curse, copied: version 1 the meter, 2 the ring's place, size and mode ([Curse] MeterX / MeterY / MeterSize / Meter: her rows
// Meter Place, Meter Size, Curse Meter act through them at once, so they stay hers and live), 3 vanilla and line, 4 floatReady.
typedef struct { unsigned version; float meter; long latched, mode; float x, y, r; long vanilla; float line, ready; } HudCurseSrc;
typedef struct { int mode /* 0 none, 1 always, 2 with curse */; float v, th[3], line /* 0 = no mark */, ready, x, y, size; } HudCurseNow;
static int HudIn(float v, float lo, float hi) { return v >= lo && v <= hi; }  // (no NaN)
// ownTh = her stage marks before version 3 (FitsFrom, CursedIdleFrom, full); oldMode, x, y, size = what holds where the export does not say it
static void HudCurseRead(HudCurseNow *o, const HudCurseSrc *s, const float ownTh[3], int oldMode, float x, float y, float size)
{
    static const float kTiers[3] = { 0.25f, 0.50f, 0.70f };  // the companion's (0x43E930)
    int i;
    o->mode = s->version >= 2 ? (int)s->mode : oldMode;
    if (o->mode < 0 || o->mode > 2) o->mode = 1;
    if (s->version >= 3 && s->vanilla != 1) o->mode = 0;     // no curse in this session: she draws no ring either
    o->v = s->latched ? 1.0f : HudIn(s->meter, 0.0f, 100.0f) ? s->meter / 100.0f : s->meter > 100.0f ? 1.0f : 0.0f;
    for (i = 0; i < 3; ++i) o->th[i] = s->version >= 3 ? kTiers[i] : ownTh[i];
    o->line = s->version >= 3 && HudIn(s->line, 0.0f, 100.0f) ? s->line / 100.0f : 0.0f;
    o->ready = s->version >= 4 && HudIn(s->ready, 0.0f, 1.0f) ? s->ready : 1.0f;
    o->x = x, o->y = y, o->size = size;
    if (s->version >= 2 && HudIn(s->x, 0.0f, 512.0f) && HudIn(s->y, 0.0f, 448.0f) && HudIn(s->r, 8.0f, 35.0f))
        o->x = s->x, o->y = s->y, o->size = s->r / 17.0f;    // (17 x 50 .. 200 %)
}
static int HudCurseShows(const HudCurseNow *c) { return c->mode == 1 || (c->mode == 2 && c->v > 0.0005f); }
// Her ring's own gates: play, the HUD switched on, not in the picture a menu freezes. It does not ask the story bit nor the gauge's visible word,
// so it can stand where the plus does not. menu = our floating menu shows, or is about to show, its living picture
static int HudRingOpen(int phase, int hudOn, int photo, int menu) { return phase == 0 && (menu || (hudOn && !photo)); }
// v4.5.0 RING: how the ring begins after a time without it. *henry = another body than hers was played since the ring's last frame (HudRingWho, every
// frame): with Hide Gauge on it begins anew and shows itself for its five seconds as hers does; with it off it stands there anyway. After a pause, an event or a load (gap) it sleeps as the gauge
enum { HUDG_ON, HUDG_ANEW, HUDG_SLEEP };
static void HudRingWho(int *henry, int pe) { if (pe == HUDP_NONE || pe == HUDP_OFF) *henry = 1; }
static int HudRingBegin(int *henry, int gap, int hideOn)
{
    const int was = *henry;
    *henry = 0;
    return !hideOn ? HUDG_ON : was ? HUDG_ANEW : gap ? HUDG_SLEEP : HUDG_ON;
}

// ---------------------------------------------------------------- one frame
typedef struct {
    int open;      // the game would draw its gauge now (HudGateOpen)
    unsigned own;  // HudOwnBits
    int cells;     // the atlas is there
    int target;    // the back buffer is the render target and has a size
    int hpOk;      // the player's health can be read
} HudFrameIn;
enum { HUDW_CLOSED, HUDW_STOCK, HUDW_NOTREADY, HUDW_NOTARGET, HUDW_NOHP, HUDW_FAILED, HUDW_OURS, HUDW_N };
static const char *const kHudWhy[HUDW_N] = { "the HUD is closed", "HUD Style Stock, or our HUD is off", "the pictures of the style are not ready",
                                             "the picture is not the back buffer", "the player's health cannot be read", "a draw failed", "ours" };
// the stock gauge's own gates and no others: the HUD switch [0x1079C30], story bit [0x13D815C] & 4, the visible word [0x108DAC4].
// So our plus is also in the picture a menu freezes (the map, the item ring) whenever the game's gauge would be in it.
static int HudGateOpen(int hudOn, int story, int visible) { return hudOn && (story & 4) && visible; }
static int HudPlan(const HudFrameIn *f)  // HUDW_OURS = draw it; anything else = the stock way, untouched
{
    if (!f->open) return HUDW_CLOSED;
    if (!(f->own & HUDB_PLUS)) return HUDW_STOCK;
    if (!f->target) return HUDW_NOTARGET;
    if (!f->hpOk) return HUDW_NOHP;
    return f->cells ? HUDW_OURS : HUDW_NOTREADY;
}
// after the draw (drew = HstDraw's answer; an empty batch, all faded out, is 1): the frame's result
static int HudResult(int plan, int drew) { return plan == HUDW_OURS && !drew ? HUDW_FAILED : plan; }
static int HudSilence(int result) { return result == HUDW_OURS; }  // the word is 0 for the game's HUD call of this frame

// the stock charge gauge ([0x108DC64] its full value, [0x108DC68] now); the setter 0x551A50 only stores a change of 1 or more, so
// it can stick at 99.x while the player's own charge is 100: a full charge is exactly 1 here (the ring's burst waits for it)
static float HudCharge(float full, float now, float player)
{
    float c = full > 0.0f && now > 0.0f ? now / full : 0.0f;
    if (!(c <= 1.0f)) c = 1.0f;
    return c > 0.0f && player >= 100.0f ? 1.0f : c;
}
static int HudHealth(float hp, float mx, float *out)  // 1 = *out is 0..1
{
    if (!(mx > 0.0f && mx < 1e6f) || !(hp > -1e6f && hp < 1e6f)) return 0;
    hp /= mx;
    *out = hp > 0.0f ? hp < 1.0f ? hp : 1.0f : 0.0f;
    return 1;
}
// Hide Gauge: the game's gauge fade [0x653B8C] (0 .. 0.7) as 0..1; while a charge is held it does not sink (the stock fade counts
// 5 s without a change). *hold keeps the best value of this charge
static float HudFade(float fade, float charge, float *hold)
{
    float a = fade > 0.0f ? fade / 0.7f : 0.0f;
    if (a > 0.9999f) a = 1.0f;
    if (charge > 0.001f && *hold > a) a = *hold;
    *hold = a;
    return a;
}

// ---------------------------------------------------------------- the import of Playable Eileen's settings (once; her ini is only read)
enum { HUDI_STYLE, HUDI_X, HUDI_Y, HUDI_SCALE, HUDI_RING, HUDI_OPAC, HUDI_BRIGHT, HUDI_PULSE, HUDI_DRIP, HUDI_WEAPON, HUDI_ITEM, HUDI_HAND,
       HUDI_HEALTH, HUDI_OUTLINE, HUDI_CHAIN, HUDI_CX, HUDI_CY, HUDI_CSIZE, HUDI_N };
static const struct { const char *sec, *key; } kHudImp[HUDI_N] = {
    { "HUD", "Style" }, { "HUD", "X" }, { "HUD", "Y" }, { "HUD", "Scale" }, { "HUD", "RingShow" }, { "HUD", "Opacity" }, { "HUD", "Brightness" },
    { "HUD", "Pulse" }, { "HUD", "RegenDrip" }, { "HUD", "WeaponColor" }, { "HUD", "ItemColor" }, { "HUD", "PoiHand" }, { "HudTheme", "Health" },
    { "HudTheme", "Outline" }, { "HudTheme", "Chain" }, { "Curse", "MeterX" }, { "Curse", "MeterY" }, { "Curse", "MeterSize" } };
typedef char HudImpText[HUDI_N][32];  // "" = the key is not there (PE's own default holds)
static float HudImpNum(const char *s, float def)
{
    char *e;
    const double d = strtod(s, &e);
    return e != s && d > -1e6 && d < 1e6 ? (float)d : def;
}
static int HudImpColour(const char *s)  // her six themes, with the names they had before v1.28; anything else: Pink, as she reads it
{
    static const struct { const char *was; int v; } kOld[] = { { "Gum", 0 }, { "Original", 0 }, { "Classic", 0 }, { "Ghost", 1 }, { "Holy", 2 },
                                                               { "Blood", 3 }, { "Nurse", 3 }, { "Venom", 4 } };
    int i;
    for (i = 0; i < kHudSetCount[HUDR_COLOUR]; ++i) if (IvEq(s, kHudSetWord[HUDR_COLOUR][i])) return i;
    for (i = 0; i < (int)(sizeof kOld / sizeof kOld[0]); ++i) if (IvEq(s, kOld[i].was)) return kOld[i].v;
    return 0;
}
static unsigned HudImpHex(const char *s, unsigned def)  // RRGGBB, or AARRGGBB (its alpha is not used)
{
    unsigned v = def;
    size_t n;
    while (*s == ' ') ++s;
    n = strspn(s, "0123456789abcdefABCDEF");
    return HudHidHex(n == 8 ? s + 2 : s, &v) ? v : def;
}
static int HudImpStep(float v, float lo, float step, int count)  // the nearest of the row's steps
{
    const int i = (int)((v - lo) / step + 0.5f);
    return v <= lo ? 0 : i >= count ? count - 1 : i;
}
// 1 = v and h hold her HUD in our rows and hidden keys. 0 = her ini has no HUD Style: she never ran with a HUD of her own
static int HudImport(HudImpText t, int v[HUDR_N], HudHidden *h)
{
    int i;
    if (!t[HUDI_STYLE][0]) return 0;
    for (i = 0; i < HUDR_N; ++i) v[i] = kHudSetNew[i];
    HudHidDefault(h);
    v[HUDR_STYLE] = 1;  // Glass: her default, also for a word she does not know
    for (i = 1; i < kHudSetCount[HUDR_STYLE]; ++i) if (IvEq(t[HUDI_STYLE], kHudSetWord[HUDR_STYLE][i])) v[HUDR_STYLE] = i;
    if (IvEq(t[HUDI_STYLE], "Original") || IvEq(t[HUDI_STYLE], "Stock")) v[HUDR_STYLE] = 0;
    v[HUDR_COLOUR] = HudImpColour(t[HUDI_HEALTH]);
    v[HUDR_LINE] = HudImpColour(t[HUDI_OUTLINE]);
    v[HUDR_RING] = HudImpColour(t[HUDI_CHAIN]);
    v[HUDR_SIZE] = HudImpStep(HudImpNum(t[HUDI_SCALE], 1.0f), 0.5f, 0.25f, kHudSetCount[HUDR_SIZE]);
    v[HUDR_OPAC] = kHudSetCount[HUDR_OPAC] - 1 - HudImpStep(HudImpNum(t[HUDI_OPAC], 100.0f), 10.0f, 10.0f, kHudSetCount[HUDR_OPAC]);
    v[HUDR_CHARGE] = !_strnicmp(t[HUDI_RING], "Charging", 8);
    {
        const float d = HudImpNum(t[HUDI_DRIP], 1.0f);
        v[HUDR_REGEN] = d == 0.0f ? 0 : d >= 1.5f ? 2 : 1;
    }
    v[HUDR_BELT] = 1;  // she always gives the cursor two colours of her own
    v[HUDR_EYE] = HudImpNum(t[HUDI_HAND], 1.0f) != 0.0f;
    HudHidPut(h, HUDH_X, HudImpNum(t[HUDI_X], 24.0f)), HudHidPut(h, HUDH_Y, HudImpNum(t[HUDI_Y], 24.0f));
    HudHidPut(h, HUDH_BRIGHT, HudImpNum(t[HUDI_BRIGHT], 70.0f)), HudHidPut(h, HUDH_PULSE, HudImpNum(t[HUDI_PULSE], 1.0f) != 0.0f ? 1.0f : 0.0f);
    HudHidPut(h, HUDH_CURSEX, HudImpNum(t[HUDI_CX], 452.0f)), HudHidPut(h, HUDH_CURSEY, HudImpNum(t[HUDI_CY], 42.0f));
    HudHidPut(h, HUDH_CURSESIZE, HudImpNum(t[HUDI_CSIZE], 100.0f));
    h->weaponRgb = HudImpHex(t[HUDI_WEAPON], HUDSET_WEAPON_RGB), h->itemRgb = HudImpHex(t[HUDI_ITEM], HUDSET_ITEM_RGB);
    v[HUDR_WCUR] = HudCurOf(h->weaponRgb), v[HUDR_ICUR] = HudCurOf(h->itemRgb);  // v3.91 LOOK
    return 1;
}
// what the start does: created = SH4Refined.ini was made in this start (it holds the new install's ten rows); keys = keysFound;
// fallback = the ini could not be written (nothing may be); pe = HudImport's answer
// hers = her settings file is there. v3.114.0 RING: without a HUD Style in it (new ones of v1.58.0 and later have none: the HUD is ours) = a new install's rows
enum { HUDS_KEEP, HUDS_IMPORT, HUDS_STOCK, HUDS_NEW };
static int HudStartWith(int created, int fallback, int keys, int pe, int hers)
{
    if (fallback || (keys && !created)) return HUDS_KEEP;
    return pe ? HUDS_IMPORT : created ? HUDS_KEEP : hers ? HUDS_NEW : HUDS_STOCK;
}

// ---------------------------------------------------------------- the sample on the pages HUD and HUD > Colours
#define HUD_SAMPLE_S 18.0f  // one round: six hits down to 14 %, a moment there, a regeneration up again; two charges
static void HudSampleAt(float t, float *health, float *charge)
{
    if (!(t >= 0.0f && t < 1e6f)) t = 0.0f;
    t = (float)fmod(t, HUD_SAMPLE_S);
    if (t < 1.5f) *health = 1.0f;
    else if (t < 8.0f) *health = 1.0f - 0.143f * (float)(1 + (int)((t - 1.5f) / 1.1f));
    else if (t < 10.0f) *health = 0.142f;
    else if (t < 16.0f) *health = 0.142f + 0.858f * (t - 10.0f) / 6.0f;
    else *health = 1.0f;
    *charge = 0.0f;
    {
        const float a = t < 9.0f ? t - 2.5f : t - 11.5f;  // 2.2 s to fill, held 1.2 s, let go
        if (a > 0.0f && a < 3.4f) *charge = a < 2.2f ? a / 2.2f : 1.0f;
    }
}
// v3.91 LOOK: what the chosen row wants to see first (menupv_sim.h PvwAsk), and where this round starts for it (the second charge); -1 = it goes on
enum { HUDA_LOOP, HUDA_HEALTH, HUDA_CHARGE, HUDA_HEAL };
static float HudSampleFrom(int ask) { return ask == HUDA_HEALTH ? 0.0f : ask == HUDA_CHARGE ? 11.5f : ask == HUDA_HEAL ? 10.0f : -1.0f; }
// the gap between the label and the value column (screenfx.inc FX_PANEL_LABEL_X1 / _VALUE_X0), canvas units; Size 50 .. 200 % shows
// as 50 .. 100 units: smaller and larger, not the true size (200 % would cover the rows)
#define HUD_SAMPLE_X 275.0f
#define HUD_SAMPLE_Y_HDPICS 325.0f  // v4.8.0 HDPIC: the HD Pictures page has five rows and Back (113 .. 274) and the row's line at 374: between them
#define HUD_SAMPLE_Y 215.0f
static float HudSampleSide(float size) { return 50.0f + 50.0f * ((size < 0.5f ? 0.5f : size > 2.0f ? 2.0f : size) - 0.5f) / 1.5f; }
#endif
