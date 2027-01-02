// hudset_sim.h - v3.86 U6: the HUD settings of Interface > HUD and HUD > Colours ([HUD] in SH4Refined.ini), the pure part: the
// ini keys, the words, the defaults, reading, clamping, stepping, the grey rule, the colour of a colour word and the hidden keys
// (no game, no Windows calls; test\hudset_test.c). hudset_fwd.h is the frozen contract (rows HUDR_*); hudset.inc is the state.
//
// A row's word is what the menu shows AND what the ini holds (v3.90 HUD: but for Charge Ring and Regen Effect, which show the plan's
// words for the ini's: hudset.inc HudRowShown). Reading a word: any letter case, a "; comment" after it is
// skipped (inival_sim.h); Size and Opacity also read a plain number (100, 100%) and round it to the nearest step.
// Which value a row starts with:
//   a new SH4Refined.ini               every key is written (kIniKeys): kHudSetNew
//   an ini with no [HUD] key at all    kHudSetOld, nothing is written; HudHidden.keysFound = 0 (hud.inc imports or sets Stock)
//   an ini with some of the keys       the missing ones: kHudSetOld (today's look), nothing is written
//   a word that is not a value         kHudSetNew's value, one log line, the file is not rewritten
#ifndef HUDSET_SIM_H
#define HUDSET_SIM_H
#include <stdio.h>
#include <stdlib.h>
#include "hudset_fwd.h"
#include "inival_sim.h"
#include "graph_sim.h"   // GrTextBgr

#define HUDSET_SECTION "HUD"
#define HUDSET_VMAX 10  // the most values a row has (Opacity)
static const char *const kHudSetKey[HUDR_N] = { "Style", "Colour", "ColourLine", "ColourRing", "Size", "Opacity", "ChargeRing", "RegenEffect",
                                                "BeltColours", "ExamineIcon", "WeaponCursor", "ItemCursor", "Look",
                                                "HealthBar", "StockCharge", "StockColour", "StockColourLine", "StockColourRing", "StockSize", "StockOpacity",
                                                "StockChargeRing", "StockRegenEffect" };  // v4.7.0 HDBAR
static const int kHudSetCount[HUDR_N] = { 5, 6, 6, 6, 7, 10, 3, 3, 2, 2, 9, 9, 5, 2, 5, 7, 7, 7, 7, 10, 3, 3 };
static const unsigned char kHudSetNew[HUDR_N] = { 1, 0, 0, 0, 2, 0, 0, 1, 1, 1, 6, 7, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0 };  // Glass, Pink x3, 100 %, 100 %, Always, On, By Type, Hand, White, Blue, Own; HD, Glowing Frame, Original x3, 100 %, 100 %, Always, Off
static const unsigned char kHudSetOld[HUDR_N] = { 0, 0, 0, 0, 2, 0, 0, 1, 0, 0, 6, 7, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0 };  // (v4.7.0: no Charge Effect) Stock, Stock's cursor colour, Eye: what v3.85 drew (the cursors: from the hex keys, HudCurOf)
#define HUDSET_COLOURS "Pink", "Cyan", "Gold", "Red", "Green", "Silver"
#define HUDSET_SIZES "50 %", "75 %", "100 %", "125 %", "150 %", "175 %", "200 %"
#define HUDSET_OPACS "100 %", "90 %", "80 %", "70 %", "60 %", "50 %", "40 %", "30 %", "20 %", "10 %"
static const char *const kHudSetWord[HUDR_N][HUDSET_VMAX] = {
    { "Stock", "Glass", "Grunge", "Abstract", "Flat" }, { HUDSET_COLOURS }, { HUDSET_COLOURS }, { HUDSET_COLOURS },
    { HUDSET_SIZES }, { HUDSET_OPACS },
    { "Always", "Charging", "Off" }, { "Off", "On", "Always" }, { "Stock", "By Type" }, { "Eye", "Hand" },
    { HUDSET_COLOURS, "White", "Blue", "Own" }, { HUDSET_COLOURS, "White", "Blue", "Own" },  // v3.91 LOOK
    { "Own", "Clean", "Classic", "Blood", "Night" },
    { "HD", "Original" }, { "Off", "Glowing Frame", "Lit Marks", "Surge", "Hot Metal" },  // v4.7.0 HDBAR
    { "Original", HUDSET_COLOURS }, { "Original", HUDSET_COLOURS }, { "Original", HUDSET_COLOURS }, { HUDSET_SIZES }, { HUDSET_OPACS }, { "Always", "Charging", "Off" }, { "Off", "On", "Always" } };

static int HudSetRowOk(int r) { return r >= 0 && r < HUDR_N; }
// v4.7.0 HDBAR: Stock's own row -> the plus's row it is like (any other: itself), and back (-1 = the row has none)
static int HudSetLike(int r) { return r >= HUDR_SCOL && r <= HUDR_SREGEN ? r - HUDR_SCOL + HUDR_COLOUR : r; }
static int HudSetTwin(int r) { return r >= HUDR_COLOUR && r <= HUDR_REGEN ? r - HUDR_COLOUR + HUDR_SCOL : -1; }
typedef char HudTwinsFit[HUDR_SREGEN - HUDR_SCOL == HUDR_REGEN - HUDR_COLOUR && HUDR_SSIZE - HUDR_SCOL == HUDR_SIZE - HUDR_COLOUR ? 1 : -1];
static int HudSetClamp(int r, int v)  // a value row r has: under 0 -> the first, past the end -> the last
{
    if (!HudSetRowOk(r) || v < 0) return 0;
    return v < kHudSetCount[r] ? v : kHudSetCount[r] - 1;
}
static int HudRowCount(int r) { return HudSetRowOk(r) ? kHudSetCount[r] : 0; }
static const char *HudRowWord(int r, int v) { return HudSetRowOk(r) ? kHudSetWord[r][HudSetClamp(r, v)] : ""; }

// Size's and Opacity's numbers
static int HudSetPct(int r, int v)
{
    v = HudSetClamp(r, v), r = HudSetLike(r);
    return r == HUDR_SIZE ? 50 + 25 * v : r == HUDR_OPAC ? 100 - 10 * v : 100;
}
static float HudSizeMul(int v) { return (float)HudSetPct(HUDR_SIZE, v) * 0.01f; }  // 0.5 .. 2
static float HudOpacMul(int v) { return (float)HudSetPct(HUDR_OPAC, v) * 0.01f; }  // 1 .. 0.1

// an ini text -> the row's value; *ok = 0 and the new install's default when it is none of its words
static int HudSetParse(int r, const char *s, int *ok)
{
    int v, n;
    if (ok) *ok = 1;
    if (!HudSetRowOk(r)) return 0;
    for (v = 0; v < kHudSetCount[r]; ++v)
        if (IvEq(s, kHudSetWord[r][v])) return v;
    if ((HudSetLike(r) == HUDR_SIZE || HudSetLike(r) == HUDR_OPAC) && s) {  // a plain number, or one with a % sign: the nearest step
        char t[16];
        int i = 0;
        while (IvSp((unsigned char)*s)) ++s;
        while (*s >= '0' && *s <= '9' && i < 6) t[i++] = *s++;
        t[i] = 0;
        while (IvSp((unsigned char)*s)) ++s;
        if (*s == '%') ++s;
        while (IvSp((unsigned char)*s)) ++s;
        if (i && (!*s || *s == ';')) {
            const int size = HudSetLike(r) == HUDR_SIZE, lo = size ? 50 : 10, hi = size ? 200 : 100;
            n = atoi(t);
            if (n >= lo && n <= hi) return size ? (n - 50 + 12) / 25 : (100 - (n + 5) / 10 * 10) / 10;
        }
    }
    if (ok) *ok = 0;
    return kHudSetNew[r];
}

// Opacity's list runs 100 % .. 10 %: Right must raise it, so a step runs on the turned index (its own inverse), as Health Bars > Opacity
// v3.90 HUD: so does Charge Ring's (Always, Charging, Off): the rows run Off, Charging, On (the values' numbers and the ini's words stay)
static int HudSetTurn(int r, int v) { return HudSetLike(r) == HUDR_OPAC || HudSetLike(r) == HUDR_CHARGE ? kHudSetCount[r] - 1 - v : v; }

// the rows that only act on what we draw: grey with HUD Style Stock while Health Bar is Original (v4.7.0 HDBAR: with HD they are Stock's own)
static int HudSetNeedsStyle(int r)
{
    return r == HUDR_COLOUR || r == HUDR_LINE || r == HUDR_RING || r == HUDR_SIZE || r == HUDR_OPAC || r == HUDR_CHARGE || r == HUDR_REGEN;
}
static int HudSetGrey(int r, int style, int bar) { return style == 0 && bar != 0 && (HudSetNeedsStyle(r) || HudSetLike(r) != r || r == HUDR_SFX); }
static int HudSetIsCursor(int r) { return r == HUDR_WCUR || r == HUDR_ICUR; }  // v3.91 LOOK
// v3.91 LOOK: the grey rule in full: 0 = usable, 1 = needs Health Bar HD, 2 = Belt Colours is Stock (the two cursor rows), 3 = v4.7.0 HDBAR: only
// with HUD Style Stock (Health Bar, Charge Effect)
static int HudSetWhy(int r, int style, int belt, int bar)
{
    return HudSetGrey(r, style, bar) ? 1 : HudSetIsCursor(r) && belt == 0 ? 2 : style != 0 && (r == HUDR_BAR || r == HUDR_SFX) ? 3 : 0;
}

// the colour a colour word is drawn in (the six colours' full step), 0xRRGGBB
// v3.91 LOOK: + White and Blue, the two colours the belt's cursor always had (HUDSET_WEAPON_RGB, HUDSET_ITEM_RGB)
#define HUDSET_CUR_OWN 8  // a cursor row's Own: the hex of the hidden key
static const unsigned kHudSetRgb[HUDSET_CUR_OWN] = { 0xFF5FA8, 0x9FF0FF, 0xFFD25A, 0xE8303C, 0x8CFF5A, 0xE8E8F0, 0xFFFFFF, 0x3C8CFF };
// v4.7.0 HDBAR: Stock's seven words: Original (the colour it has as it is: the line's grey), then stockbar_sim.h's six; 0xRRGGBB
static const unsigned kHudStockRgb[7] = { 0xD6D6DA, 0xEC78AA, 0x60CEE2, 0xE8B854, 0xD63A32, 0x70C478, 0xC8CED6 };
static int HudSetIsColour(int r) { r = HudSetLike(r); return r == HUDR_COLOUR || r == HUDR_LINE || r == HUDR_RING; }
// v3.91 LOOK: a hex colour as a cursor row's value: its word, or Own. An ini from before v3.91 has only the hex, and shows the right word
static int HudCurOf(unsigned rgb)
{
    int v;
    for (v = HUDSET_CUR_OWN - 1; v >= 0; --v) if (kHudSetRgb[v] == (rgb & 0xFFFFFF)) return v;
    return HUDSET_CUR_OWN;
}
static int HudCurNorm(int v, unsigned rgb) { return v == HUDSET_CUR_OWN ? HudCurOf(rgb) : v; }  // Own beside a hex that has a word: that word
static unsigned HudCurRgb(int v, unsigned rgb) { return v >= 0 && v < HUDSET_CUR_OWN ? kHudSetRgb[v] : rgb & 0xFFFFFF; }

// ---------------------------------------------------------------- v3.91 LOOK: HUD Look, seven rows chosen at once
// The rule that keeps the player's own values safe: the ini's keys (HudMix.own) ARE the player's own values, and a look never writes one of them.
// Choosing a look changes the key Look and nothing else; what is drawn (HudMixVal) is the look's mix laid over the own values. So Own brings back
// exactly what was there: after a restart, after a preset, after anything. Only the player ends a look by changing one of its seven rows: then what
// is on screen, with that change, becomes the own values (HudMixSet). Size, Charge Ring, Regen Effect and the rest are never part of a look.
enum { HUDL_OWN, HUDL_CLEAN, HUDL_CLASSIC, HUDL_BLOOD, HUDL_NIGHT, HUDL_N };
enum { HUDL_ROWS = 7 };
static const unsigned char kHudLookRow[HUDL_ROWS] = { HUDR_STYLE, HUDR_COLOUR, HUDR_LINE, HUDR_RING, HUDR_OPAC, HUDR_WCUR, HUDR_ICUR };
static const unsigned char kHudLook[HUDL_N][HUDL_ROWS] = {
    { 0 },
    { 4, 1, 5, 5, 1, 6, 1 },  // Clean: Flat, Cyan, Silver, Silver ring, 90 %; White, Cyan (Silver health: its half-full level is lost in the dark)
    { 1, 4, 5, 2, 0, 3, 4 },  // Classic: Glass, Green, Silver, Gold ring, 100 %; Red, Green (the game's own two cursor colours)
    { 1, 3, 3, 2, 0, 3, 2 },  // Blood: Glass, Red, Red, Gold ring, 100 %; Red, Gold (Grunge is steel whatever the colour: no blood, no level to see)
    { 1, 1, 1, 5, 3, 5, 7 },  // Night: Glass, Cyan, Cyan, Silver ring, 70 %; Silver, Blue (an empty Abstract plus cannot be seen in the dark)
};
static int HudLookAt(int r) { int i; for (i = 0; i < HUDL_ROWS; ++i) if (kHudLookRow[i] == r) return i; return -1; }  // -1 = no part of a look
typedef struct { int own[HUDR_N], was[HUDR_N], wasLook; } HudMix;  // own[HUDR_LOOK] = the look; was, wasLook: before the change that ended a look
#define HUDSET_BIT(r) (1u << (r))
static unsigned HudLookBits(void) { unsigned m = HUDSET_BIT(HUDR_LOOK); int i; for (i = 0; i < HUDL_ROWS; ++i) m |= HUDSET_BIT(kHudLookRow[i]); return m; }
static int HudMixVal(const HudMix *m, int r)  // what is drawn
{
    const int look = m->own[HUDR_LOOK], i = look > 0 && look < HUDL_N ? HudLookAt(r) : -1;
    return i >= 0 ? kHudLook[look][i] : m->own[r];
}
// the player sets row r to v (both valid): the rows whose own value is another one now, or is to be written anyway, as bits. 0 = a look is on and
// draws v already: there is nothing to write, and the own value under it stays
static unsigned HudMixSet(HudMix *m, int r, int v)
{
    const int look = m->own[HUDR_LOOK], at = HudLookAt(r);
    int i;
    if (r == HUDR_LOOK) {
        if (v != look) m->wasLook = 0;
        m->own[r] = v;
        return HUDSET_BIT(r);
    }
    if (look > 0 && at >= 0) {
        if (v == HudMixVal(m, r)) return 0;
        memcpy(m->was, m->own, sizeof m->was), m->wasLook = look;
        for (i = 0; i < HUDL_ROWS; ++i) m->own[kHudLookRow[i]] = kHudLook[look][i];
        m->own[r] = v, m->own[HUDR_LOOK] = HUDL_OWN;
        return HudLookBits();
    }
    m->own[r] = v;
    if (!m->wasLook || at < 0) return HUDSET_BIT(r);
    // a step to the side and back: the mix is the look's again, so nothing was meant: the look is on, with the own values it had
    for (i = 0; i < HUDL_ROWS; ++i) if (m->own[kHudLookRow[i]] != kHudLook[m->wasLook][i]) return HUDSET_BIT(r);
    for (i = 0; i < HUDL_ROWS; ++i) m->own[kHudLookRow[i]] = m->was[kHudLookRow[i]];
    m->own[HUDR_LOOK] = m->wasLook, m->wasLook = 0;
    return HudLookBits();
}
// (as the menu's text colour, 0x556A90: graph_sim.h GrTextBgr)

// ---------------------------------------------------------------- the hidden keys (no row; written only when they are not the default)
// X, Y: the plus's corner; CurseX, CurseY: the middle of the player's curse ring. Both in the units of Playable Eileen's own keys
// ([HUD] X / Y: 448 to the screen's height; [Curse] MeterX / MeterY: the 512 x 448 canvas), so an import copies the numbers.
// v3.98.0 HUD: the ring follows her export's own numbers (hud_sim.h HudCurseRead); CurseX, CurseY, CurseSize hold only where it does not say them.
enum { HUDH_X, HUDH_Y, HUDH_BRIGHT, HUDH_PULSE, HUDH_CURSEX, HUDH_CURSEY, HUDH_CURSESIZE, HUDH_WEAPON, HUDH_ITEM, HUDH_N };
static const char *const kHudHidKey[HUDH_N] = { "X", "Y", "Brightness", "Pulse", "CurseX", "CurseY", "CurseSize", "WeaponColour", "ItemColour" };
typedef struct { float def, lo, hi; int hex; } HudHidDef;  // in the ini's units (percent for Brightness and CurseSize)
static const HudHidDef kHudHid[HUDH_N] = { { 24, 0, 800, 0 }, { 24, 0, 448, 0 }, { 70, 20, 100, 0 }, { 1, 0, 1, 0 }, { 452, 0, 512, 0 }, { 42, 0, 448, 0 },
                                           { 100, 50, 200, 0 }, { 0, 0, 0, 1 }, { 0, 0, 0, 1 } };
#define HUDSET_WEAPON_RGB 0xFFFFFFu
#define HUDSET_ITEM_RGB 0x3C8CFFu
static void HudHidDefault(HudHidden *h)
{
    h->x = h->y = 24.0f, h->bright = 0.70f, h->pulse = 1;
    h->curseX = 452.0f, h->curseY = 42.0f, h->curseSize = 1.0f;
    h->weaponRgb = HUDSET_WEAPON_RGB, h->itemRgb = HUDSET_ITEM_RGB, h->keysFound = 0;
}
static float HudHidNum(const HudHidden *h, int k)  // the number the ini holds (percent for Brightness and CurseSize)
{
    switch (k) {
    case HUDH_X: return h->x;
    case HUDH_Y: return h->y;
    case HUDH_BRIGHT: return h->bright * 100.0f;
    case HUDH_PULSE: return h->pulse ? 1.0f : 0.0f;
    case HUDH_CURSEX: return h->curseX;
    case HUDH_CURSEY: return h->curseY;
    case HUDH_CURSESIZE: return h->curseSize * 100.0f;
    }
    return 0.0f;
}
static void HudHidPut(HudHidden *h, int k, float n)  // n in the ini's units; clamped (a number that is none: the default)
{
    if ((unsigned)k >= HUDH_N || kHudHid[k].hex) return;
    if (!(n == n)) n = kHudHid[k].def;
    if (n < kHudHid[k].lo) n = kHudHid[k].lo;
    if (n > kHudHid[k].hi) n = kHudHid[k].hi;
    switch (k) {
    case HUDH_X: h->x = n; break;
    case HUDH_Y: h->y = n; break;
    case HUDH_BRIGHT: h->bright = n * 0.01f; break;
    case HUDH_PULSE: h->pulse = n != 0.0f; break;
    case HUDH_CURSEX: h->curseX = n; break;
    case HUDH_CURSEY: h->curseY = n; break;
    case HUDH_CURSESIZE: h->curseSize = n * 0.01f; break;
    }
}
static void HudHidClamp(HudHidden *h)  // a struct from outside (HudSetAll): every field into its range
{
    int k;
    for (k = 0; k < HUDH_N; ++k) HudHidPut(h, k, HudHidNum(h, k));
    h->weaponRgb &= 0xFFFFFF, h->itemRgb &= 0xFFFFFF;
}
// "FF5FA8", "#FF5FA8" or "0xFF5FA8" -> the colour: exactly six hex digits, nothing after them but spaces or a ; comment
static int HudHidHex(const char *s, unsigned *out)
{
    unsigned v = 0;
    int i;
    if (!s) return 0;
    while (IvSp((unsigned char)*s)) ++s;
    if (*s == '#') ++s;
    else if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) s += 2;
    for (i = 0; i < 6; ++i, ++s) {
        const int c = IvLow((unsigned char)*s);
        if (c >= '0' && c <= '9') v = v << 4 | (unsigned)(c - '0');
        else if (c >= 'a' && c <= 'f') v = v << 4 | (unsigned)(c - 'a' + 10);
        else return 0;
    }
    while (IvSp((unsigned char)*s)) ++s;
    if (*s && *s != ';') return 0;
    *out = v;
    return 1;
}
// an ini text into field k: 1; 0 = not understood (the field keeps what it has)
static int HudHidParse(HudHidden *h, int k, const char *s)
{
    char *e;
    double d;
    int ok;
    if ((unsigned)k >= HUDH_N || !s) return 0;
    if (kHudHid[k].hex) return HudHidHex(s, k == HUDH_WEAPON ? &h->weaponRgb : &h->itemRgb);
    if (k == HUDH_PULSE) {
        const int v = IvSwitch(s, h->pulse, &ok);
        if (ok) h->pulse = v;
        return ok;
    }
    d = strtod(s, &e);
    if (e == s || !(d > -1e6 && d < 1e6)) return 0;
    while (IvSp((unsigned char)*e)) ++e;
    if (*e == '%') ++e;
    while (IvSp((unsigned char)*e)) ++e;
    if (*e && *e != ';') return 0;
    HudHidPut(h, k, (float)d);
    return 1;
}
static void HudHidFormat(const HudHidden *h, int k, char *out, int n)  // the text the ini gets
{
    if (n <= 0) return;
    out[0] = 0;
    if ((unsigned)k >= HUDH_N) return;
    if (kHudHid[k].hex) sprintf_s(out, (size_t)n, "%06X", (k == HUDH_WEAPON ? h->weaponRgb : h->itemRgb) & 0xFFFFFF);
    else {
        const float v = HudHidNum(h, k), c = (float)(int)(v + 0.5f);
        if (v - c < 0.005f && c - v < 0.005f) sprintf_s(out, (size_t)n, "%d", (int)c);
        else sprintf_s(out, (size_t)n, "%.2f", v);
    }
}
static int HudHidSame(const HudHidden *a, const HudHidden *b, int k)
{
    char x[24], y[24];
    HudHidFormat(a, k, x, sizeof x);
    HudHidFormat(b, k, y, sizeof y);
    return !strcmp(x, y);
}
#endif
