// ================================================================ v3.65 RZ365A: the weight rows (the Randomizer round)
// Spec: staging/v365_rando/DESIGN.md section 8 (and r1 section 8 it points to), V365_LAYOUT.md L365-2 .. L365-4. The 89 weight
// rows of Item Types (34), Enemy Types (21) and Supply Weights (34) are layout.inc's OLK_WEIGHT rows (arg = weights_sim.h
// WT_ARG_*), built from ol_words.h's OL_PLAN_W_* (no row written by hand). Each row:
//   - its record (FillRow, sh4windowmod.c:3859, takes no row argument): three thunks per arg made by WT_ROW below (input,
//     getter 0, description), the value table { X, X } (count 2: both arrows; X = the row's own share text, game check
//     against the value box, MN358), its label and line ids;
//   - texts in W-A's MSG_V65 ids (layout_sim.h V65_*): the share "21.2 %" formatted when the game asks for it (W-R's WtShown,
//     one decimal, -1 = grey: "0 %"), the label (the plan's row name), the line, the grey reasons (weights_sim.h WTW_*);
//   - the hold repeat (WtRep, weights_sim.h: in ms by QueryPerformanceCounter, so 30 / 60 / 120 / 180 fps step alike): a
//     press steps one tenth (v3.68 A368: 0.1 % = 10 bp of effective share, was one point = 100 bp; W-R's WtEdit); held (Left /
//     Right / the stick through
//     0x5542A0 when it is stock or Playable Eileen's, extramenu.inc pm_heldOk; or the left mouse button 0x5FF28C held on the
//     cursor row's arrow 0x1092214 / 0x1092218) it repeats faster. A refusal (grey, the last one on, a clamp) buzzes once and
//     stops the repeat until the key is let go; "One stays on." shows for a second. The hold's end settles the edit
//     (WtEdit(list, i, 0): W-R writes the section ~500 ms later); the cursor leaving the row, its page or Options settles it
//     at once (WtEdit(list, -1, 0)). Without 0x5542A0: one step a press (v3.68 A368: a pad / key press 1 %, a mouse arrow
//     click 0.1 %, weights_sim.h WtPressTenths; the hold steps by time: v3.83 RZ: holdrep_sim.h's clock, 0.1 % steps easing up to
//     25 % a second, a gap or a new press starting it again);
//   - the fallback (DESIGN 11 R4): the input runs from the game's page input (0x525AA0 calls the cursor row's input, 0x5260FF);
//     if that stops running every frame, look.inc's row-0 draw (WtRowsFrame) runs the same step once a frame (logged once).
// No exe site, no ini key of its own (W-R's wtstore.inc keeps the lists, the ini and the snapshot). Included by layout.inc.
#include "holdrep_sim.h"  // v3.83 RZ: the one hold clock (HrFrame)

static BYTE g_wtTxtWhy[WTW_N][40];             // V65_WHY0 + why - 1
static BYTE g_wtTxtLabel[V65_LABEL_N][40];     // V65_LABEL0 + k (k: the item entry, or WT_N_ITEMS + the enemy entry)
static BYTE g_wtTxtVal[WT_ARG_N][16];          // V65_VALUE0 + arg ("100.0 %": 9 bytes with the header and end)
static BYTE g_wtTxtLine[V65_LINE_N][80];       // V65_LINE0 + k
static const char *g_wtLineSrc[V65_LINE_N];
static int g_wtLineN, g_wtLineFull, g_wtRowsBuilt;
static DWORD g_wtValIds[WT_ARG_N][2];          // each row's value table { X, X }
static DWORD g_wtLineId[WT_ARG_N];             // each row's line
static const char *const kWtWhyWords[WTW_N] = {  // weights_sim.h WTW_* order (ol_words.h, generated from the plan's words)
    "", OLW_WTW_ITEMS_OFF, OLW_WTW_ENEMIES_OFF, OLW_WTW_SUPPLY_OFF, OLW_WTW_OWNED, OLW_WTW_NEVER_LOOSE, OLW_WTW_NEVER_DROPS,
    OLW_WTW_NEED_PISTOL, OLW_WTW_NEED_REVOLVER, OLW_WTW_CRASH_GUARD, OLW_WTW_ONE_ON, OLW_WTW_ONE_WEAPON, OLW_WTW_NO_ROOM,
    OLW_WTW_WORLD, OLW_WTW_NOT_LOADED, OLW_WTW_NO_TEXT, OLW_WTW_PIPE,
    OLW_WTW_EILEEN };  // v3.105.0 EILEEN WPN: id 254 (WtWhyTextOffset)  // v3.67 WP367: + ids 30, 31 (the block's last two)
typedef char WtWhyFits[sizeof kWtWhyWords / sizeof kWtWhyWords[0] == WTW_N && V65_WHY0 + WTW_EILEEN - 1 <= 32 && WT_WHY_EILEEN_ID > V65_GREY && WT_WHY_EILEEN_ID < V65_OL4X0 ? 1 : -1];
typedef char WtArgFits[WT_ARG_OLD_N == 89 && WT_N_HENRY + WT_N_ENEMIES == V65_LABEL_N && WT_ARG_N <= 255 ? 1 : -1];  // (a BYTE arg)

// the label of an entry: Item Types and Supply Weights share the 34 item names, Enemy Types' 21 follow
// v3.105.0 EILEEN WPN: the text ids of the weight rows stay at 34 + 21 labels and 89 values (no page builds a weight row now): none for hers
static int WtLabelIx(int list, int i) { return list == WT_ENEMIES ? WT_N_HENRY + i : i; }
static void WtTexts(void)  // OlLayoutBuild, before the pages
{
    int w;
    g_wtRowsBuilt = 0;  // (the lines keep their ids: the same text, the same id)
    for (w = 1; w < WTW_N; ++w) Encode(g_wtTxtWhy[w], sizeof g_wtTxtWhy[w], kWtWhyWords[w]);
}
static const BYTE *WtText(int id)  // MsgText: MSG_V65 + 16 .. 31 and 96 .. 255 (but V65_GREY: look.inc)
{
    const int k = id - MSG_V65;
    if (k == WT_WHY_EILEEN_ID) return g_wtTxtWhy[WTW_EILEEN];  // v3.105.0 EILEEN WPN
    if (k > V65_WHY0 - 1 && k < V65_WHY0 + WTW_EILEEN - 1) return g_wtTxtWhy[k - V65_WHY0 + 1];
    if (k >= V65_LABEL0 && k < V65_LABEL0 + V65_LABEL_N) return g_wtTxtLabel[k - V65_LABEL0][0] == 0x00 ? g_wtTxtLabel[k - V65_LABEL0] : V365_BLANK_TEXT;
    if (k >= V65_VALUE0 && k < V65_VALUE0 + WT_ARG_N) {  // the share now (W-R's per-frame cache)
        const int arg = k - V65_VALUE0;
        char s[16];
        int i;
        const int list = WtArgList(arg, &i);
        if (list < 0) return V365_BLANK_TEXT;
        WtFormatShown(WtShown(list, i), s, sizeof s);
        Encode(g_wtTxtVal[arg], sizeof g_wtTxtVal[arg], s);
        return g_wtTxtVal[arg];
    }
    if (k >= V65_LINE0 && k < V65_LINE0 + g_wtLineN) return g_wtTxtLine[k - V65_LINE0];
    return V365_BLANK_TEXT;
}
// a line's id (the same text, the same id)
static DWORD WtLineIdOf(const char *s)
{
    int k;
    if (!s) return V365_BLANK_ID;
    for (k = 0; k < g_wtLineN; ++k)
        if (g_wtLineSrc[k] == s || !strcmp(g_wtLineSrc[k], s)) return MSG_V65 + V65_LINE0 + k;
    if (g_wtLineN >= V65_LINE_N) {  // (cannot happen: test\layout_sim_test.c counts the plan's lines)
        ++g_wtLineFull;
        return V365_BLANK_ID;
    }
    g_wtLineSrc[g_wtLineN] = s;
    Encode(g_wtTxtLine[g_wtLineN], sizeof g_wtTxtLine[g_wtLineN], s);
    return MSG_V65 + V65_LINE0 + g_wtLineN++;
}

// ---------------------------------------------------------------- the hold repeat and the edit
typedef struct {
    int arg;              // the weight row the cursor is on (-1 = none)
    HrHold hr;            // v3.83 RZ: the hold clock (holdrep_sim.h); hr.stop = a refusal stopped the repeat in this direction until it is let go
    int dirty;            // edited since the last settle
    int refuseArg;        // "One stays on." on this row until refuseTick + 1 s
    DWORD refuseTick;
    unsigned pressMs, soundMs;
} WtHold;
static WtHold g_wh = { -1, { 0, 0, 0, 0, 0, 0 }, 0, -1, 0, 0, 0 };
static volatile LONG g_whInRan;   // the page input ran a weight row's input since the last row-0 draw (WtRowsFrame)
static int g_whMiss;  // draws in a row without it; from the third the row is stepped from the draw
static LONG g_whQ, g_whQRefuse;

static unsigned WtNowMs(void)  // a millisecond clock (QPC; GetTickCount if it fails)
{
    static LARGE_INTEGER f;
    LARGE_INTEGER c;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    if (!f.QuadPart || !QueryPerformanceCounter(&c)) return GetTickCount();
    return (unsigned)(c.QuadPart / f.QuadPart * 1000 + c.QuadPart % f.QuadPart * 1000 / f.QuadPart);
}
// the cursor left the weight row (another row, another page, a new Options opening): settle now and forget the reference
static void WtLeave(void)
{
    if (g_wh.arg >= 0) {
        int i;
        const int list = WtArgList(g_wh.arg, &i);
        if (list >= 0) WtEdit(list, -1, 0);
    }
    g_wh.arg = -1, g_wh.hr.stop = 0, g_wh.dirty = 0;
    HrReset(&g_wh.hr);
}
// 0x5542A0 (the held directions) may be called: stock, Refined's own patch or Playable Eileen's hook (extramenu.inc's test for
// its Camera page, asked here once at the first weight row: the Extra Menu may be off)
static int g_wtHeldOk = -1;
static int WtHeldOk(void)
{
    if (g_wtHeldOk < 0) {
        static const Site kHeld = { 0x5542A0, { 0x8B, 0x4C, 0x24, 0x04, 0x33, 0xC0, 0x85, 0xC9 }, 8 };
        g_wtHeldOk = pm_heldOk || EmOurPatch(kHeld.va, kHeld.len) || SiteOk(&kHeld) || PeHookedCallee(kHeld.va, "options weight rows");
        Log("options: the weight rows %s", g_wtHeldOk ? "repeat while Left / Right is held (0x5542A0) or the mouse holds an arrow"
            : "step 1 % a press (0x5542A0, the held directions, is not stock); the mouse steps 0.1 % and repeats while it holds an arrow");
    }
    return g_wtHeldOk;
}
// held: -1 / 0 / +1 (Left / Right held: pad, keys, stick by 0x5542A0, only when WtHeldOk; else the left mouse button held on
// the cursor row's left / right arrow)
static int MaHeldDir(int *dir);  // v3.84 MO: menuclick.inc: the armed mouse hold (0 = its site is off: the raw button + flag below)
static int WtHeldDir(void)
{
    int d = 0;
    if (WtHeldOk()) {
        const int h = ((Fn1)0x5542A0)(0);
        d = ((h & 8) != 0) - ((h & 4) != 0);
    }
    // v3.84 MO: with the 0x525E41 site on, the mouse's held direction is the armed hold only (one source for every reader; a drag
    // onto an arrow is none); without it (fail closed) the raw button + arrow flag as in v3.83
    if (!d && !MaHeldDir(&d) && *(volatile int *)0x5FF28C == 1)  // gMouseButton[0] held (savebanks.inc); the arrow under it (CamDir's flags)
        d = *(volatile int *)0x1092218 ? 1 : *(volatile int *)0x1092214 ? -1 : 0;
    return d;
}
// a new press this frame: -1 / 0 / +1 (0x5542C0's new directions, or a click on an arrow, as camera.inc CamDir reads them);
// v3.68 A368: *byMouse = 1 when the press is a click on an arrow alone (no pad / key direction this frame)
static int WtPressDir(int *byMouse)
{
    const int pad = ((Fn1)0x5542C0)(0);
    const int lc = *(int *)0x1092214 && ((Fn0)0x405490)(), rc = *(int *)0x1092218 && ((Fn0)0x405490)();
    const int padDir = ((pad & 8) ? 1 : 0) - ((pad & 4) ? 1 : 0);
    *byMouse = !padDir && (lc || rc);
    return ((pad & 8) || rc ? 1 : 0) - ((pad & 4) || lc ? 1 : 0);
}
typedef struct { int list, i, held, byMouse, res, pts; } WtApplyCtx;
static int WtApplyHold(void *ctx, int steps)  // v3.83 RZ: one try of the row's edit (steps = tenths: the row's own step is 0.1 %)
{
    WtApplyCtx *c = (WtApplyCtx *)ctx;
    c->pts = c->held ? steps : steps * WtPressTenths(WtHeldOk(), c->byMouse);  // v3.68 A368: a press alone; 1 % a pad press without 0x5542A0
    c->res = WtEdit(c->list, c->i, c->pts);
    return c->res == WTE_MOVED;
}
static void WtRowStep(int arg)
{
    int i, press, held, r, byMouse = 0;
    const int list = WtArgList(arg, &i);
    const unsigned now = WtNowMs();
    WtApplyCtx c;
    if (list < 0) return;
    if (arg != g_wh.arg) {  // another weight row: the last one settles, this one starts with its own reference
        WtLeave();
        g_wh.arg = arg;
    }
    press = WtPressDir(&byMouse);
    held = WtHeldDir();
    if (press && now - g_wh.pressMs < 12) press = 0;  // the same press seen by the input and the draw in one frame
    if (press) g_wh.pressMs = now;
    if (!held && g_wh.dirty) {  // the hold ended (or a single press without the held directions): settle
        WtEdit(list, i, 0);
        g_wh.dirty = 0;
    }
    c.list = list, c.i = i, c.held = held, c.byMouse = byMouse, c.res = WTE_BAD, c.pts = 0;
    // v3.83 RZ (R1): the one hold clock (holdrep_sim.h): in tenths of a percent (the row's step), a gap or a new press starts it
    // again, the cap (1 % a call) is applied to the final count, a refused step is retried as one tenth before the repeat stops
    r = HrFrame(&g_wh.hr, held, press, now, 100, WtApplyHold, &c);
    if (r == HR_MOVED) {
        g_wh.dirty = 1;
        if (now - g_wh.soundMs >= 60) {  // the stock "value changed" sound, at most ~16 a second while held
            ((Fn1)0x56CC40)(0x9C43);
            g_wh.soundMs = now;
        }
        if (!held) {  // a press alone: settle at once
            WtEdit(list, i, 0);
            g_wh.dirty = 0;
        }
        if (LogQuota(&g_whQ, 60))
            LogV("options: weight row %d (%s %s): %+d tenth(s)%s", arg, list == WT_ITEMS ? "Item Types" : list == WT_ENEMIES ? "Enemy Types"
                 : "Supply Weights", WtKey(list, i), c.pts, held ? " (held)" : "");
    } else if (r == HR_ENDED && (c.res == WTE_GREY || c.res == WTE_LAST || c.res == WTE_CLAMP)) {
        ((Fn1)0x56CC40)(0x9C44);  // the buzzer, once: the repeat stops until the key is let go (or reversed)
        if (c.res == WTE_LAST) g_wh.refuseArg = arg, g_wh.refuseTick = GetTickCount();
        if (LogQuota(&g_whQRefuse, 40))
            LogV("options: weight row %d (%s): %s", arg, WtKey(list, i), c.res == WTE_GREY ? "grey: nothing changes" :
                 c.res == WTE_LAST ? "the last one on stays on" : "at its end");
    }
}
static int WtRowInput(int arg)  // the row's input (0x5260FF: while a direction is held, on Enter or a click)
{
    InterlockedExchange(&g_whInRan, 1);
    WtRowStep(arg);
    return 0;
}
// look.inc LkRowDraw: row 0 of the page shown, once a frame (xoff 0: not sliding). The cursor off a weight row settles the
// edit; a weight row whose input did not run for three draws in a row is stepped from here (the end of a hold)
static int CnShareWtArg(int arg);  // chances.inc (v3.78 CH378b): the weight row arg a spawn page's Share row edits (-1 = not one)
static void WtRowsFrame(int lp)
{
    int op, orow, arg, kind, wa;
    const LONG ran = InterlockedExchange(&g_whInRan, 0);
    if (!g_olOn || lp != g_lpage) return;
    kind = OlRowAt(lp, ActiveCursor(), &op, &orow, &arg);
    if (kind == OLK_CHANCE && (wa = CnShareWtArg(arg)) >= 0) kind = OLK_WEIGHT, arg = wa;  // v3.78 CH378b: a spawn page's Share row is a weight row
    if (kind != OLK_WEIGHT) {
        g_whMiss = 0;
        if (g_wh.arg >= 0) WtLeave();
        return;
    }
    if (ran) {
        g_whMiss = 0;
        return;
    }
    if (++g_whMiss < 3) return;
    WtRowStep(arg);  // v3.103.0 F2: no fault: 0x525AA0 calls the input only while a direction is held, on Enter or a click; the end of a hold is seen here
}
static int WtRowDesc(int arg)  // the row's line, or its grey reason first; "One stays on." for a second after that refusal
{
    int i, why;
    const int list = WtArgList(arg, &i);
    const DWORD line = g_wtLineId[arg] ? g_wtLineId[arg] : V365_BLANK_ID;
    if (list < 0) return V365_BLANK_ID;
    if (arg == g_wh.refuseArg && GetTickCount() - g_wh.refuseTick < 1000) return MSG_V65 + V65_WHY0 + WTW_ONE_ON - 1;
    why = WtGreyWhy(list, i);
    if (why <= WTW_NONE || why >= WTW_N) return (int)line;
    return LkGrey65(kWtWhyWords[why], line, MSG_V65 + WtWhyTextOffset(why));  // v3.105.0 EILEEN WPN
}
static int WtRowGrey(int arg)  // look.inc LkRowGrey: grey label and value (W-R's WtGreyWhy: the DEPS and the masks)
{
    int i;
    const int list = WtArgList(arg, &i);
    return list >= 0 && WtGreyWhy(list, i) > WTW_NONE;
}
static int WtRowYellow(int arg)  // RowChangedDraw: the share differs from the Options-open snapshot (W-R's WtRowChanged)
{
    int i;
    const int list = WtArgList(arg, &i);
    return list >= 0 && WtRowChanged(list, i) ? 1 : 0;
}

// the thunks: the record's input / getter / description take no row argument (FillRow), so one set per arg, made here
#define WT_ROW(n) \
    static int __cdecl WtIn##n(BYTE *c, int k) { (void)c; (void)k; return WtRowInput(n); } \
    static int __cdecl WtGet##n(void) { return 0; } \
    static int __cdecl WtDs##n(void) { return WtRowDesc(n); }
#define WT_ROWS10(t) WT_ROW(t##0) WT_ROW(t##1) WT_ROW(t##2) WT_ROW(t##3) WT_ROW(t##4) WT_ROW(t##5) WT_ROW(t##6) WT_ROW(t##7) \
    WT_ROW(t##8) WT_ROW(t##9)
WT_ROW(0) WT_ROW(1) WT_ROW(2) WT_ROW(3) WT_ROW(4) WT_ROW(5) WT_ROW(6) WT_ROW(7) WT_ROW(8) WT_ROW(9)
WT_ROWS10(1) WT_ROWS10(2) WT_ROWS10(3) WT_ROWS10(4) WT_ROWS10(5) WT_ROWS10(6) WT_ROWS10(7)
WT_ROW(80) WT_ROW(81) WT_ROW(82) WT_ROW(83) WT_ROW(84) WT_ROW(85) WT_ROW(86) WT_ROW(87) WT_ROW(88)
WT_ROW(89) WT_ROW(90) WT_ROW(91) WT_ROW(92) WT_ROW(93) WT_ROW(94) WT_ROW(95) WT_ROW(96) WT_ROW(97) WT_ROW(98)  // v3.105.0 EILEEN WPN
#define WT_FN10(f, t) f##t##0, f##t##1, f##t##2, f##t##3, f##t##4, f##t##5, f##t##6, f##t##7, f##t##8, f##t##9
#define WT_FNS(f) f##0, f##1, f##2, f##3, f##4, f##5, f##6, f##7, f##8, f##9, WT_FN10(f, 1), WT_FN10(f, 2), WT_FN10(f, 3), \
    WT_FN10(f, 4), WT_FN10(f, 5), WT_FN10(f, 6), WT_FN10(f, 7), f##80, f##81, f##82, f##83, f##84, f##85, f##86, f##87, f##88, \
    f##89, f##90, f##91, f##92, f##93, f##94, f##95, f##96, f##97, f##98
static const void *const kWtIn[WT_ARG_N] = { WT_FNS(WtIn) };
static const void *const kWtGet[WT_ARG_N] = { WT_FNS(WtGet) };
static const void *const kWtDs[WT_ARG_N] = { WT_FNS(WtDs) };
typedef char WtThunksFit[sizeof kWtIn / sizeof kWtIn[0] == WT_ARG_N && sizeof kWtDs / sizeof kWtDs[0] == WT_ARG_N ? 1 : -1];

// layout.inc OlBuildPage: a weight row's record from its plan row (d->arg, d->pn = its label, d->desc = its line); 0 = left out
static int WtRowFill(DWORD *r, const OlRowDef *d)
{
    int i, lab;
    const int list = WtArgList(d->arg, &i);
    if (list < 0 || !d->pn || d->arg >= WT_ARG_OLD_N) return 0;  // v3.105.0 EILEEN WPN: (no texts for hers)
    lab = WtLabelIx(list, i);
    Encode(g_wtTxtLabel[lab], sizeof g_wtTxtLabel[lab], d->pn);
    g_wtLineId[d->arg] = WtLineIdOf(d->desc);
    g_wtValIds[d->arg][0] = g_wtValIds[d->arg][1] = MSG_V65 + V65_VALUE0 + d->arg;
    FillRow(r, kWtIn[d->arg], kWtGet[d->arg], g_wtValIds[d->arg], 2, MSG_V65 + V65_LABEL0 + lab, kWtDs[d->arg]);
    ++g_wtRowsBuilt;
    return 1;
}
