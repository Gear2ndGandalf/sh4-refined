// ================================================================ v3.86 U6: the HUD settings and their Options rows
// Interface > HUD (page id 27) and HUD > Colours (28): the ten rows of hudset_fwd.h (HUDR_*), [HUD] in SH4Refined.ini, plus nine
// hidden keys (place, brightness, pulse, curse ring, the belt's two colours). The words, defaults and rules: hudset_sim.h. This file
// keeps the state, reads and writes the ini, and builds the rows (layout.inc OlSrcNew); it draws nothing. Readers: hud.inc
// (HUD Style and the plus), hudbelt.inc (Belt Colours, Examine Icon), the floating menu. Curse Meter and Health Bars, on the same
// page, are hudbars.inc's.
// Reading never adds a key (not IniStr): an ini without [HUD] keeps today's look and stays as it is; HudHiddenNow()->keysFound = 0
// tells hud.inc, which imports Playable Eileen's settings or sets Stock (HudSetAll). A NEW ini gets the ten keys from kIniKeys.
// Threads: the rows are LONGs; the hidden keys are read through one pointer to a finished copy. Writers hold gameplay.inc's lock.
#include "hudset_sim.h"

static volatile LONG g_hst[HUDR_N] = { 0, 0, 0, 0, 2, 0, 0, 1, 0, 0, 6, 7, 0 };  // kHudSetOld until the ini is read. v3.91 LOOK: what is drawn (HstPublish)
static LONG g_hstSnap[HUDR_N];
static HudMix g_hstMix = { { 0, 0, 0, 0, 2, 0, 0, 1, 0, 0, 6, 7, 0 } };  // v3.91 LOOK: the player's own values (= the ini's) and the look; under GpLock
static int g_hstSnapOwn[HUDR_N];
static unsigned g_hstDue;              // rows whose own value a look's end changed and no save has written yet
static volatile LONG g_hstQLook, g_hstQWait;
static int g_hstUnsaved[HUDR_N], g_hstRead;
#define HST_HID_N 4  // a reader keeps its pointer for a frame at most: the next three copies go elsewhere
static HudHidden g_hstHid[HST_HID_N] = { { 24.0f, 24.0f, 0.70f, 1, 452.0f, 42.0f, 1.0f, HUDSET_WEAPON_RGB, HUDSET_ITEM_RGB, 0 } };
static volatile LONG g_hstHidAt;
static int g_hstHidUnsaved;
static volatile LONG g_hstQSet, g_hstQErr;

static int HudRowGet(int r) { return HudSetRowOk(r) ? HudSetClamp(r, (int)g_hst[r]) : 0; }
// v3.90 HUD: the rows' words come from the plan (ol_words.h, made from layout_data.py), so Options and the floating menu show the same
static const char *HudRowShown(int r, int v) { return OlShow(r == HUDR_CHARGE ? OLM_HUD_CHARGE_RING : r == HUDR_REGEN ? OLM_HUD_REGEN_EFFECT : -1, HudRowWord(r, v)); }
static const HudHidden *HudHiddenNow(void) { return &g_hstHid[g_hstHidAt & (HST_HID_N - 1)]; }
static void HstHidPublish(const HudHidden *h)  // under GpLock (or at the start)
{
    const LONG at = (g_hstHidAt + 1) & (HST_HID_N - 1);
    g_hstHid[at] = *h;
    InterlockedExchange(&g_hstHidAt, at);
}
static int HstWrite(const char *key, const char *val)  // 1 = saved (or the ini cannot be written this session: CreateIni said so)
{
    if (g_iniFallback || WritePrivateProfileStringA("HUD", key, val, g_iniPath)) return 1;
    if (LogQuota(&g_hstQErr, 8))
        Log("hud settings: %s=%s applies now but could not be saved in SH4Refined.ini (error %lu)", key, val, GetLastError());
    return 0;
}
// the contract: clamps; save 0 = live only; save 1 writes the key even when the value is what it was (the row may never have
// been in the ini: an existing install that sets the value it already sees must keep it)
// v3.91 LOOK: one exception: a value a look draws already is not written: the key holds the player's own value (hudset_sim.h HudMixSet)
static void HstPublish(void) { int r; for (r = 0; r < HUDR_N; ++r) InterlockedExchange(&g_hst[r], HudMixVal(&g_hstMix, r)); }  // under GpLock
static void HstWriteRows(unsigned bits)  // the own values of these rows into the ini; Look is the last
{
    int r;
    for (r = 0; r < HUDR_N; ++r)
        if (bits & HUDSET_BIT(r)) g_hstUnsaved[r] = !HstWrite(kHudSetKey[r], HudRowWord(r, g_hstMix.own[r]));
    g_hstDue &= ~bits;
}
static unsigned HstNotInIni(void)  // the look's rows whose own value the ini does not hold (an old ini's missing key, a write that failed)
{
    unsigned m = 0;
    char b[8];
    int i;
    for (i = 0; i < HUDL_ROWS; ++i) {
        const int r = kHudLookRow[i];
        GetPrivateProfileStringA("HUD", kHudSetKey[r], "\x01", b, sizeof b, g_iniPath);
        if (b[0] == '\x01' || g_hstUnsaved[r]) m |= HUDSET_BIT(r);
    }
    return m;
}
static void HstLogOwn(const char *what, const int *o)
{
    if (LogQuota(&g_hstQLook, 60))
        Log("hud look: %s: Style %s, colours %s / %s / %s, Opacity %s, cursors %s / %s", what, HudRowWord(HUDR_STYLE, o[HUDR_STYLE]),
            HudRowWord(HUDR_COLOUR, o[HUDR_COLOUR]), HudRowWord(HUDR_LINE, o[HUDR_LINE]), HudRowWord(HUDR_RING, o[HUDR_RING]),
            HudRowWord(HUDR_OPAC, o[HUDR_OPAC]), HudRowWord(HUDR_WCUR, o[HUDR_WCUR]), HudRowWord(HUDR_ICUR, o[HUDR_ICUR]));
}
static unsigned HstOwnHex(int r) { return r == HUDR_WCUR ? HudHiddenNow()->weaponRgb : HudHiddenNow()->itemRgb; }
static unsigned HudCursorRgb(int item) { const int r = item ? HUDR_ICUR : HUDR_WCUR; return HudCurRgb(HudRowGet(r), HstOwnHex(r)); }
static int HudRowOffers(int r) { return HudSetIsCursor(r) && HudCurOf(HstOwnHex(r)) != HUDSET_CUR_OWN ? HUDSET_CUR_OWN : HudRowCount(r); }
static const char *HudRowWhy(int r)
{
    const int w = HudSetWhy(r, HudRowGet(HUDR_STYLE), HudRowGet(HUDR_BELT));
    return w == 1 ? OLW_HUD_GREY : w == 2 ? OLW_HUDCOLOURS_BELT_GREY : NULL;
}
static void HudRowSet(int r, int v, int save)
{
    int old, look, ended;
    unsigned bits;
    if (!HudSetRowOk(r)) return;
    v = HudSetClamp(r, v);
    GpLock();
    if (HudSetIsCursor(r)) v = HudCurNorm(v, HstOwnHex(r));
    old = HudRowGet(r), look = g_hstMix.own[HUDR_LOOK];
    bits = HudMixSet(&g_hstMix, r, v);
    if (bits & ~HUDSET_BIT(r)) g_hstDue |= bits;  // a look ended (or is back): seven rows have another own value
    HstPublish();
    if (save) {
        bits |= g_hstDue;
        if (r == HUDR_LOOK && v > HUDL_OWN && !g_iniFallback) bits |= HstNotInIni();  // the own values are safe in the ini before the look is
        HstWriteRows(bits);
    }
    ended = r != HUDR_LOOK && look != g_hstMix.own[HUDR_LOOK];
    if (ended && look) HstLogOwn("a row was changed by hand: the look is off, its mix is your own now. Your own values were", g_hstMix.was);
    else if (ended) HstLogOwn("the change was taken back: the look is on again. Your own values are", g_hstMix.own);
    GpUnlock();
    if (old != v && save && LogQuota(&g_hstQSet, 200)) Log("hud settings: %s %s", kHudSetKey[r], HudRowWord(r, v));
}
// all rows and hidden keys at once (hud.inc's import). save: the ten rows are written; a hidden key when it is not the default
// or the ini already has it. The import is over then: keysFound says so
static void HudSetAll(const int v[HUDR_N], const HudHidden *h, int save)
{
    HudHidden n, def;
    int r, k;
    char b[32], was[32];
    HudHidDefault(&def);
    n = h ? *h : *HudHiddenNow();
    HudHidClamp(&n);
    GpLock();
    n.keysFound = HudHiddenNow()->keysFound;
    if (v) {  // v3.91 LOOK: these are the own values, whatever look is on
        for (r = 0; r < HUDR_N; ++r) g_hstMix.own[r] = HudSetClamp(r, v[r]);
        g_hstMix.own[HUDR_WCUR] = HudCurNorm(g_hstMix.own[HUDR_WCUR], n.weaponRgb), g_hstMix.own[HUDR_ICUR] = HudCurNorm(g_hstMix.own[HUDR_ICUR], n.itemRgb);
        g_hstMix.wasLook = 0, g_hstDue = 0;
        HstPublish();
        if (save) HstWriteRows((1u << HUDR_N) - 1);
    }
    if (save) {
        g_hstHidUnsaved = 0;
        for (k = 0; k < HUDH_N; ++k) {
            GetPrivateProfileStringA("HUD", kHudHidKey[k], "", was, sizeof was, g_iniPath);
            if (!was[0] && HudHidSame(&n, &def, k)) continue;
            HudHidFormat(&n, k, b, sizeof b);
            if (!HstWrite(kHudHidKey[k], b)) g_hstHidUnsaved = 1;
        }
        n.keysFound = HUDR_N;
    }
    HstHidPublish(&n);
    GpUnlock();
    Log("hud settings: all set%s: Style %s, colours %s / %s / %s, Size %s, Opacity %s, ChargeRing %s, RegenEffect %s, BeltColours %s, "
        "ExamineIcon %s; plus at %.0f, %.0f", save ? " and saved" : "", HudRowWord(0, HudRowGet(0)), HudRowWord(1, HudRowGet(1)),
        HudRowWord(2, HudRowGet(2)), HudRowWord(3, HudRowGet(3)), HudRowWord(4, HudRowGet(4)), HudRowWord(5, HudRowGet(5)),
        HudRowWord(6, HudRowGet(6)), HudRowWord(7, HudRowGet(7)), HudRowWord(8, HudRowGet(8)), HudRowWord(9, HudRowGet(9)), n.x, n.y);
}

// the hidden keys of the ini into h; returns how many are there (a text that is no value keeps h's and is logged once)
static unsigned HstHexOf(const HudHidden *h, int r) { return r == HUDR_WCUR ? h->weaponRgb : h->itemRgb; }  // v3.91 LOOK
static int HstHidRead(HudHidden *h)
{
    int k, n = 0;
    char b[32], keep[24];
    for (k = 0; k < HUDH_N; ++k) {
        GetPrivateProfileStringA("HUD", kHudHidKey[k], "\x01", b, sizeof b, g_iniPath);
        if (b[0] == '\x01') continue;
        ++n;
        if (HudHidParse(h, k, b)) continue;
        HudHidFormat(h, k, keep, sizeof keep);
        IniNotUnderstood("HUD", kHudHidKey[k], b, keep);
    }
    return n;
}
static void HudSetInit(void)  // sh4windowmod.c Init, before the Options tables and hud.inc's start
{
    HudHidden h;
    int r, ok, rows = 0, hid = 0;
    char b[32];
    if (g_hstRead) return;
    g_hstRead = 1;
    HudHidDefault(&h);
    if (!g_iniFallback) hid = HstHidRead(&h);  // v3.91 LOOK: first: an ini without the cursor keys takes their words from the hex
    for (r = 0; r < HUDR_N; ++r) {
        if (g_iniFallback) {  // a new install whose ini could not be written: the new defaults, for this start
            g_hstMix.own[r] = kHudSetNew[r], ++rows;
            continue;
        }
        GetPrivateProfileStringA("HUD", kHudSetKey[r], "\x01", b, sizeof b, g_iniPath);
        if (b[0] == '\x01') {
            g_hstMix.own[r] = HudSetIsCursor(r) ? HudCurOf(HstHexOf(&h, r)) : kHudSetOld[r];
            continue;
        }
        ++rows;
        g_hstMix.own[r] = HudSetParse(r, b, &ok);
        if (!ok) IniNotUnderstood("HUD", kHudSetKey[r], b, HudRowWord(r, g_hstMix.own[r]));  // (the file keeps what it says)
        if (HudSetIsCursor(r)) g_hstMix.own[r] = HudCurNorm(g_hstMix.own[r], HstHexOf(&h, r));
    }
    h.keysFound = rows + hid;
    HstHidPublish(&h);
    g_hstMix.wasLook = 0, g_hstDue = 0;
    HstPublish();
    if (HudRowGet(HUDR_LOOK)) HstLogOwn("a look is on, it stands in for your own values. They are", g_hstMix.own);
    if (!h.keysFound)
        Log("hud settings: no [HUD] key in SH4Refined.ini: Stock for now, nothing written");
    else
        Log("hud settings: %d of %d [HUD] rows and %d hidden keys read: Style %s, Size %s, Opacity %s, BeltColours %s, ExamineIcon %s", rows,
            HUDR_N, hid, HudRowWord(HUDR_STYLE, HudRowGet(HUDR_STYLE)), HudRowWord(HUDR_SIZE, HudRowGet(HUDR_SIZE)),
            HudRowWord(HUDR_OPAC, HudRowGet(HUDR_OPAC)), HudRowWord(HUDR_BELT, HudRowGet(HUDR_BELT)), HudRowWord(HUDR_EYE, HudRowGet(HUDR_EYE)));
}
// gameplay.inc GpIniReread (the ini changed on disk: an edit, a preset; under its lock): a missing key and a text that is no
// value keep the current one; a new value also becomes the Options snapshot, as every row there
static void HudSetIniReread(void)
{
    HudHidden h;
    int r, v, ok, rows = 0, hid, k, same = 1, under = 0, shown[HUDR_N];
    unsigned gone = 0;
    char b[32];
    if (g_iniFallback || !g_hstRead) return;
    // v3.91 LOOK: the file holds the own values: they go there, also while a look is on (it stays on: a preset, or its undo, moves nothing else)
    h = *HudHiddenNow();
    hid = HstHidRead(&h);
    if (g_hstHidUnsaved) h = *HudHiddenNow();
    for (r = 0; r < HUDR_N; ++r) shown[r] = HudRowGet(r);
    for (r = 0; r < HUDR_N; ++r) {
        v = g_hstMix.own[r];
        GetPrivateProfileStringA("HUD", kHudSetKey[r], "\x01", b, sizeof b, g_iniPath);
        if (b[0] == '\x01') gone |= HUDSET_BIT(r);
        else ++rows;
        if (g_hstUnsaved[r] || (g_hstDue & HUDSET_BIT(r))) continue;  // (an unsaved menu value is not undone by the file)
        if (b[0] != '\x01') {
            v = HudSetParse(r, b, &ok);
            if (!ok) {
                IniNotUnderstood("HUD", kHudSetKey[r], b, HudRowWord(r, g_hstMix.own[r]));
                continue;
            }
        } else if (r == HUDR_LOOK && rows) v = HUDL_OWN;                   // the undo of a preset takes out a key that was not there: no look, and
        else if (HudSetIsCursor(r) && rows) v = HudCurOf(HstHexOf(&h, r));  // the hex's colour. (No [HUD] row at all: a file that cannot be read now)
        if (HudSetIsCursor(r)) v = HudCurNorm(v, HstHexOf(&h, r));
        if (v == g_hstMix.own[r]) continue;
        g_hstMix.own[r] = v, g_hstSnapOwn[r] = v, g_hstMix.wasLook = 0;
        under |= g_hstMix.own[HUDR_LOOK] && HudLookAt(r) >= 0;
        Log("hud settings: [HUD] %s read again: %s", kHudSetKey[r], HudRowWord(r, v));
    }
    HstPublish();
    for (r = 0; r < HUDR_N; ++r) if (shown[r] != HudRowGet(r)) g_hstSnap[r] = HudRowGet(r);
    if (under && g_hstMix.own[HUDR_LOOK] && LogQuota(&g_hstQWait, 20))
        Log("hud look: %s is on: what the file changed waits under it, for HUD Look Own", HudRowWord(HUDR_LOOK, g_hstMix.own[HUDR_LOOK]));
    if (g_hstHidUnsaved) return;
    if (rows + hid > h.keysFound) h.keysFound = rows + hid;
    for (k = 0; k < HUDH_N; ++k) same &= HudHidSame(&h, HudHiddenNow(), k);
    if (same && h.keysFound == HudHiddenNow()->keysFound) return;
    HstHidPublish(&h);
    if (!same) Log("hud settings: the hidden [HUD] keys were read again");
}

// ---------------------------------------------------------------- the rows' texts: MSG_V66 + 0 .. 48 (MsgText; the block's first 64 ids
// were never used), so the layout's text pool holds only the labels. Each value's own line comes from the plan (vlines.inc)
enum { HST_T_STYLE = 0, HST_T_COL = 5, HST_T_SIZE = 11, HST_T_OPAC = 18, HST_T_CHARGE = 28, HST_T_REGEN = 31, HST_T_BELT = 34, HST_T_EYE = 36,
       HST_T_CUR2 = 38 /* v3.91 LOOK: White, Blue */, HST_T_LOOK = 40, HST_T_LINE = 45, HST_T_GREY = HST_T_LINE + HUDR_N, HST_T_GREYBELT, HST_T_N };
typedef char HstTextsFit[HST_T_N <= 64 && HUDR_N == 13 ? 1 : -1];
static const unsigned char kHstT0[HUDR_N] = { HST_T_STYLE, HST_T_COL, HST_T_COL, HST_T_COL, HST_T_SIZE, HST_T_OPAC, HST_T_CHARGE, HST_T_REGEN,
                                              HST_T_BELT, HST_T_EYE, HST_T_COL, HST_T_COL, HST_T_LOOK };
static int HstTextOf(int r, int v)  // v3.91 LOOK: a cursor row's words lie in three places: the six colours, White and Blue, HUD Look's Own
{
    return !HudSetIsCursor(r) || v < 6 ? kHstT0[r] + v : v < HUDSET_CUR_OWN ? HST_T_CUR2 + v - 6 : HST_T_LOOK;
}
// v3.90 HUD: a value's place in the row's list, in the plan's order (its own inverse). Opacity's list is 100 .. 10 there too: only its steps are turned
static int HstPlace(int r, int v) { return r == HUDR_CHARGE ? HudSetTurn(r, v) : v; }
static BYTE g_hstTxt[HST_T_N][56];
static DWORD g_hstIds[HUDR_N][HUDSET_VMAX];
static int g_hstTxtMade;
static const BYTE *HudSetText(int id)  // MsgText: MSG_V66 + 0 .. 63
{
    const int i = id - MSG_V66;
    return g_hstTxtMade && i >= 0 && i < HST_T_N ? g_hstTxt[i] : V365_BLANK_TEXT;
}
static void HstTextsMake(void)
{
    static const char *const kD[HUDR_N] = { OLW_HUD_HUD_STYLE_D, OLW_HUDCOLOURS_HEALTH_D, OLW_HUDCOLOURS_OUTLINE_D, OLW_HUDCOLOURS_RING_D,
                                            OLW_HUD_SIZE_D, OLW_HUD_OPACITY_D, OLW_HUD_CHARGE_RING_D, OLW_HUD_REGEN_EFFECT_D,
                                            OLW_HUDCOLOURS_BELT_COLOURS_D, OLW_HUD_EXAMINE_ICON_D, OLW_HUDCOLOURS_WEAPON_CURSOR_D,
                                            OLW_HUDCOLOURS_ITEM_CURSOR_D, OLW_HUD_HUD_LOOK_D };
    int r, v;
    if (g_hstTxtMade) return;
    for (r = 0; r < HUDR_N; ++r) {
        for (v = 0; v < kHudSetCount[r]; ++v) {
            Encode(g_hstTxt[HstTextOf(r, v)], sizeof g_hstTxt[0], HudRowShown(r, HstPlace(r, v)));  // v3.90 HUD: v = the place in the list
            g_hstIds[r][v] = (DWORD)(MSG_V66 + HstTextOf(r, v));
        }
        Encode(g_hstTxt[HST_T_LINE + r], sizeof g_hstTxt[0], kD[r]);
    }
    Encode(g_hstTxt[HST_T_GREY], sizeof g_hstTxt[0], OLW_HUD_GREY);
    Encode(g_hstTxt[HST_T_GREYBELT], sizeof g_hstTxt[0], OLW_HUDCOLOURS_BELT_GREY);
    g_hstTxtMade = 1;
}
static int HstRowIn(int r)
{
    int v;
    if (HudRowWhy(r)) return GreyRowBuzz();
    v = StepValue(HudSetTurn(r, HudRowGet(r)), HudRowOffers(r));  // (Size and Opacity repeat while held: steprep_rows.h)
    if (v >= 0) HudRowSet(r, HudSetTurn(r, v), 1);
    return 0;
}
static int HstRowDesc(int r)  // the row's line: vlines.inc puts the plan's line of the value shown in its place
{
    const int w = HudSetWhy(r, HudRowGet(HUDR_STYLE), HudRowGet(HUDR_BELT));
    return MSG_V66 + (w == 1 ? HST_T_GREY : w == 2 ? HST_T_GREYBELT : HST_T_LINE + r);
}
#define HST_ROWFN(n) \
    static int __cdecl HstIn##n(BYTE *c, int k) { (void)c; (void)k; return HstRowIn(n); } \
    static int __cdecl HstGet##n(void) { return HstPlace(n, HudRowGet(n)); } \
    static int __cdecl HstDesc##n(void) { return HstRowDesc(n); }
HST_ROWFN(0) HST_ROWFN(1) HST_ROWFN(2) HST_ROWFN(3) HST_ROWFN(4) HST_ROWFN(5) HST_ROWFN(6) HST_ROWFN(7) HST_ROWFN(8) HST_ROWFN(9)
HST_ROWFN(10) HST_ROWFN(11) HST_ROWFN(12)  // v3.91 LOOK
typedef int(__cdecl *HstInFn)(BYTE *, int);
static const HstInFn kHstIn[HUDR_N] = { HstIn0, HstIn1, HstIn2, HstIn3, HstIn4, HstIn5, HstIn6, HstIn7, HstIn8, HstIn9, HstIn10, HstIn11, HstIn12 };
static void HstFillRow(int r, DWORD *r7, int label)  // layout.inc OlSrcNew: row r (HUDR_*) into the page's record r7
{
    static const void *const kGet[HUDR_N] = { HstGet0, HstGet1, HstGet2, HstGet3, HstGet4, HstGet5, HstGet6, HstGet7, HstGet8, HstGet9, HstGet10, HstGet11, HstGet12 };
    static const void *const kDesc[HUDR_N] = { HstDesc0, HstDesc1, HstDesc2, HstDesc3, HstDesc4, HstDesc5, HstDesc6, HstDesc7, HstDesc8, HstDesc9, HstDesc10, HstDesc11, HstDesc12 };
    if (!HudSetRowOk(r)) return;
    HstTextsMake();
    FillRow(r7, kHstIn[r], kGet[r], g_hstIds[r], kHudSetCount[r], label, kDesc[r]);
}
static int HstRowAt(int page, int row)  // the HUDR_* row a page's row is, or -1 (by its input function, as the other grey tests)
{
    const DWORD *t;
    int r;
    if ((unsigned)page >= LP_MAX || !g_lpTable[page] || (unsigned)row >= (unsigned)g_lpCount[page]) return -1;
    t = g_lpTable[page] + 7 * row;
    for (r = 0; r < HUDR_N; ++r)
        if (t[0] == (DWORD)(ULONG_PTR)kHstIn[r]) return r;
    return -1;
}
static int HstLkGrey(int page, int row)  // look.inc LkRowGrey: the seven rows that need a HUD Style  // v3.91 LOOK: + the two cursor rows
{
    if (HudRowGet(HUDR_STYLE) != 0 && HudRowGet(HUDR_BELT) != 0) return 0;
    return HudRowWhy(HstRowAt(page, row)) != NULL;
}
// sh4windowmod.c RowValueC: a colour word (Health, Outline, Ring) is drawn in its colour; 1 = *rgb is the game's text colour
static int HstWordRgb(int page, int row, DWORD *rgb)
{
    int r;
    if (page != LP_HUDCOL) return 0;
    r = HstRowAt(page, row);
    if (HudSetIsCursor(r)) return *rgb = GrTextBgr(HudCursorRgb(r == HUDR_ICUR)), 1;  // v3.91 LOOK
    if (!HudSetIsColour(r)) return 0;
    *rgb = GrTextBgr(kHudSetRgb[HudRowGet(r)]);
    return 1;
}
// the Options snapshot / changed / discard paths (as fxrows.inc): a key is written at once, "No" at the exit puts it back
static void HstSnapshot(void) { int r; for (r = 0; r < HUDR_N; ++r) g_hstSnap[r] = g_hst[r], g_hstSnapOwn[r] = g_hstMix.own[r]; }                                    // ResetPages
static int HstRowChanged(int r) { return g_snapOn && HudSetRowOk(r) && g_hst[r] != g_hstSnap[r]; }                                // layout.inc OlSrcChanged
static int HstChanged(void) { int r; for (r = 0; r < HUDR_N; ++r) if (HstRowChanged(r) || (g_snapOn && g_hstMix.own[r] != g_hstSnapOwn[r])) return 1; return 0; }  // PadChanged
static void HstDiscard(void)  // DiscardOwn ("No")  // v3.91 LOOK: the own values and the look go back as they were, not what was drawn
{
    unsigned bits = 0;
    int r;
    if (!HstChanged()) return;
    GpLock();
    for (r = 0; r < HUDR_N; ++r)
        if (g_hstMix.own[r] != g_hstSnapOwn[r]) g_hstMix.own[r] = g_hstSnapOwn[r], bits |= HUDSET_BIT(r);
    g_hstMix.wasLook = 0;
    HstPublish();
    HstWriteRows(bits | g_hstDue);
    GpUnlock();
    Log("hud settings: put back as they were when the menu was opened (HUD Look %s)", HudRowWord(HUDR_LOOK, HudRowGet(HUDR_LOOK)));
}
