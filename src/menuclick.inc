// ================================================================ v3.56 MN356: a mouse click opens a folder row
// USER_FEEDBACK_v355 issue 1: "Sometimes, submenus cannot be accessed via mouse click on the blue right arrow. Only the
// Enter key works all the time." The causes and the rule: folderclick_sim.h (test\folderclick_test.c). Three parts, no exe
// site of its own:
//   - FcClickHit: Refined's hook of the game's int rect test 0x405690 (HitRectI, Menus43) answers the page input's first
//     test of a frame (the cursor row's value column, return address 0x525E05) itself when the left button went down this
//     frame on a folder-kind row (folder, Brightness / Gamma / Buttons, Back; a combo row on its label): the cursor moves
//     to that row as the stock hover moves it (0x552C00 once a row, [0x1090FF4]), the answer is "on the row", and the page
//     input calls that row's own input (0x5260FF) as for a click on its value column. Off a folder-kind row: the stock test.
//   - FcClickOk: the folder inputs (GpOpen, GpBackIn, the combo SubRowInput) take the click too (the stock screen rows'
//     own test, 0x405490), refused while a slide, a fade or a page request is pending (logged).
//   - FcFrameNote: a click that lands while a page slides or fades (the page input does not run then) is logged once.
// Needs the Menus43 mouse hooks ([Window] Menus43=1, the default) for the first part; without them a click on the cursor
// row's value column or triangle still opens it (the second part). Hidden [Options] FolderClick=0: v3.55's behaviour.
#include "folderclick_sim.h"

static int g_fcOn = -1;              // [Options] FolderClick (read at the first use)
static int g_fcOpenRow = -1;         // the row the click hook opened this frame (taken by the combo input)
static DWORD g_fcOpenTick;
static DWORD g_fcNoteTick;           // the last mid-slide click logged (one line a click)
static volatile LONG g_fcQ, g_fcQRefuse, g_fcQFault, g_fcN, g_fcRefused;

static int FcOn(void)
{
    if (g_fcOn < 0) {
        g_fcOn = GetPrivateProfileIntA("Options", "FolderClick", 1, g_iniPath) != 0;
        Log("options: folder rows open on a mouse click %s ([Options] FolderClick=%d%s)", g_fcOn ? "anywhere on the row (label, "
            "triangle, value column; a combo row on its label)" : "only as in v3.55 (Enter)", g_fcOn,
            g_hitITramp ? "" : "; no Menus43 mouse hooks: on the cursor row's value column only");
    }
    return g_fcOn;
}

// a slide, a fade or a page request is pending: a click now is refused (the next one works)
static const char *FcBusy(void)
{
    if (g_pending >= 0) return "a page slide is under way";
    if (g_subReq) return "a page change is pending (the fade)";
    if (g_lkStripGo >= 0) return "a page strip click waits";
    return NULL;
}
static void FcRefuseLog(const char *why, int row)
{
    const DWORD now = GetTickCount();
    InterlockedIncrement(&g_fcRefused);
    if (now - g_fcNoteTick < 40) return;  // the same click (the hook and the row input in one frame)
    g_fcNoteTick = now;
    if (LogQuota(&g_fcQRefuse, 40))
        LogV("options: a click on page %d row %d not taken: %s (click again)", g_lpage, row, why);
}

// the click class of a live row (folderclick_sim.h FC_C_*)
static int FcClass(int lp, int row)
{
    int op, orow, arg;
    const int kind = OlRowAt(lp, row, &op, &orow, &arg);
    if (kind == OLK_FOLDER || kind == OLK_SCREEN || kind == OLK_BACK) return FC_C_ROW;
    // v3.74 MENU374 item 4 ("The mouse cannot click on Reload Now"): a value-less action row (OLK_ACTION: Roll Now;
    // a dynrows.inc action slot: Reload Now, Undo Last Preset, Save as Preset, a preset) draws no value, so a click on its label
    // never reached its input (folderclick_sim.h cause 1). Its input already takes Enter or a click (FcClickOk), as a folder's:
    // it clicks as a folder-kind row. A pack slot is a value row (stock arrows / value column), as before.
    if (kind == OLK_ACTION) return FC_C_ROW;
    if (kind == OLK_CHANCE) return arg == CNR_FOLLOW || arg == CNR_RESET || arg == CNR_ISRESET || arg == CNR_ESRESET ? FC_C_ROW : arg == CNR_PRESET || arg == CNR_SAVEP /* v3.103.0 CH */ || arg == CNR_TUNING ? FC_C_LABEL : FC_C_NONE;  /* v3.82 FT: Tuning acts on Enter / a label click like Preset */  // v3.78 CH378b: + the two Reset This Page actions; the Preset picker's label click is its Enter  // v3.78 CH378: the two actions click as folders; the pickers and numbers are value rows
    // v3.74 MENU374B: a pack row is combo-shaped (its arrows / value column switch it; a click on its label opens the pack's page,
    // packrows.inc PkRowInput through FcComboOk), and so is Your Cheats (modrows.inc ChRowIn). The pack page's switch and cheat
    // rows (DYR_PACKSW / DYR_CHEAT) are plain value rows: the stock arrows / value column only.
    if (kind == OLK_DYN) {
        const int role = (unsigned)arg < DY_N ? g_dy[arg].role : DYR_NONE;
        if (role == DYR_PACK) return FC_C_LABEL;
        if (role == DYR_PE) return FC_C_NONE;  // v3.97.0 OPTIONS: a value row; her folder row: the whole row (below)
        if (role == DYR_CHFOLDER) return FC_C_ROW;  // v3.74 PACKS374: the Cheats folder row: the whole row opens (as a folder)
        return role != DYR_NONE && role != DYR_PACKSW && role != DYR_CHEAT && role != DYR_PACKS ? FC_C_ROW : FC_C_NONE;  // v3.74 PACKS374: Packs is a plain value row
    }
    if (kind == OLK_VALUE && (unsigned)lp < LP_MAX && (unsigned)row < OL_ROWS && g_olSrc[lp][row] == OLS_CHEATS) return FC_C_LABEL;
    if (kind == OLK_COMBO) return FC_C_LABEL;
    return FC_C_NONE;
}

// HitRectI, at 0x525E05 (the cursor row's value-column test). -1 = the stock test; 0 / 1 = the answer.
static int FcClickHit(void)
{
    BYTE *const obj = (BYTE *)(ULONG_PTR)0x1091A20;
    int slot, lp, n, i, hit = -1, cur, d;
    int inside[OL_ROWS], open[OL_ROWS], labelRight = FC_COL_X;
    if (!g_olOn || !FcOn() || !((Fn0)0x405490)()) return -1;
    __try {
        slot = *(volatile int *)0x1091B1C;
        if ((unsigned)slot >= 3) return -1;
        lp = g_slotPage[slot];
        if ((unsigned)lp >= LP_MAX || lp != g_lpage) return -1;
        n = g_lpCount[lp];
        if (n <= 0 || n > OL_ROWS) return -1;
        {  // v3.83 RZ (R4): a label ends at the page's left-arrow rect when its value box grew left (the arrow is a value click, not Enter)
            const VbxBox *vb = VbxOf(lp);
            int l2[2], v2[2], r2[2];
            if (vb) VbxRects(vb, VBX_X0, l2, v2, r2), labelRight = FcLabelRight(l2[0]);
        }
        for (i = 0; i < n; ++i) {
            RowRect r;
            int box[4];
            inside[i] = open[i] = 0;
            memset(&r, 0, sizeof r);
            ((void *(__cdecl *)(RowRect *, const void *, int))0x552270)(&r, obj + 0x38 * slot, i);
            if (FcBoxL(FcClass(lp, i), r.x, r.y, r.h, labelRight, box)) open[i] = HitRectI(box);
            inside[i] = open[i] || (FcHoverBox(r.x, r.y, r.h, box) && HitRectI(box));  // (the row the stock hover finds)
        }
        hit = FcPickByHit(inside, n);
        switch (FcDecide(1, hit, hit >= 0 && open[hit], FcBusy() != NULL)) {
        case FC_REFUSE:
            FcRefuseLog(FcBusy(), hit);
            return 0;
        case FC_OPEN:
            break;
        default:
            return -1;
        }
        cur = ((int(__cdecl *)(void *))0x552470)(obj + 0x38 * slot);
        cur = (short)cur;
        for (d = hit - cur; d > 0; --d) ((void(__cdecl *)(void *, int))0x552C00)(obj + 0x38 * slot, 1);  // as the stock hover (0x525FD0)
        for (d = cur - hit; d > 0; --d) ((void(__cdecl *)(void *, int))0x552C00)(obj + 0x38 * slot, 0);  // (0x526038)
        *(int *)(obj + 0x38 * slot + 0x30) = hit;  // 0x5260FF reads the row from here this frame
        *(volatile int *)0x1090FF4 = hit;           // the cursor after a move (0x525FF1)
        g_fcOpenRow = FcClass(lp, hit) == FC_C_LABEL ? hit : -1;  // (only a combo's input asks for it)
        g_fcOpenTick = GetTickCount();
        InterlockedIncrement(&g_fcN);
        if (LogQuota(&g_fcQ, 60))
            LogV("options: a click on page %d (%s) row %d (%s%s): its input runs as for a click on its value column", lp,
                 kOlPage[lp].title, hit, FcClass(lp, hit) == FC_C_LABEL ? "a combo row's label" : "a folder-kind row",
                 hit != cur ? ", the cursor moved there" : "");
        return 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (LogQuota(&g_fcQFault, 3)) LogAnomaly("options", "the folder click test faulted: the stock test");
        return -1;
    }
}

// the folder inputs: 1 = open (Enter / the pad's confirm, or a left click on the row); a refused click is logged
static int FcClickOk(void)
{
    const char *why;
    const int key = ((Fn2)0x4F84A0)(0, 0x11) != 0;
    const int click = !key && FcOn() && ((Fn0)0x405490)() != 0;
    if (!key && !click) return 0;
    if ((why = FcBusy()) != NULL) {
        FcRefuseLog(why, -1);
        return 0;
    }
    return 1;
}
// the combo row's input (SubRowInput): opens on Enter, or on the click the hook placed on its label this frame
static int FcComboOk(void)
{
    const int mine = g_fcOpenRow >= 0 && GetTickCount() - g_fcOpenTick < 200 && ((Fn0)0x405490)();
    g_fcOpenRow = -1;
    if (!((Fn2)0x4F84A0)(0, 0x11) && !mine) return 0;
    return FcBusy() == NULL;
}

// RowChangedDraw, row 0 of each slot drawn: a click while the page slides or fades (the page input waits) is logged once
static void MaFrameNote(void);  // v3.84 MO (below): the mouse hold's install and its once-a-frame check
static void FcFrameNote(int slot)
{
    const char *why;
    if (g_fcOn < 0 && g_olOn) FcOn();  // (the ini read and its line at the first Options frame)
    MaFrameNote();
    if (!g_olOn || g_fcOn <= 0 || (unsigned)slot >= 3) return;
    if (!(why = FcBusy())) return;
    if (!((Fn0)0x405490)()) return;
    FcRefuseLog(why, -1);
}

// ================================================================ v3.84 MO: the mouse holds a cycle arrow (hold-to-repeat)
// User (v3.84): "Make sure the mouse is given option to auto-scroll cycle arrows everywhere like the controller on continuous
// holds." (Item Rarity > All Weapons, Enemy Drops / Fine Tune > Chance, Health Bars > Opacity named.) Investigation:
// staging\v385in\INV_MOUSE.md. The game's page input 0x525AA0 calls the cursor row's input on a held pad direction every frame
// (0x5542A0 & 0x0C) but on the mouse only on the click EDGE (`call 0x405490` at 0x525E41), so a held button never reached the
// hold clock. One call-site patch: 0x525E41 `E8 4A F6 ED FF` (call 0x405490; checked against the original exe, v3.84 MO) ->
// `call MaPageClick`, which answers the stock click edge OR an armed hold (ma_sim.h has the arm / disarm rules; the hold rows are
// the rows whose input runs the hold clock: holdrep_sim.h). While it answers 1 the game calls the row's input with its own
// arguments, as for a held pad, and skips its hover loop (the cursor stays on the row). The row inputs read the held direction
// through WtHeldDir -> MaHeldDir, so the first click is one step and the held frames repeat with the pad's clock, start delay,
// acceleration and cap. 0x405490 (no arguments, eax = the answer, clobbers ecx) and MaPageClick (__cdecl, no arguments: eax,
// ecx, edx clobbered; ecx / edx are not read after the call on either branch, 0x525E46 / 0x5260FF / 0x525E4E) are
// interchangeable. Installed at the first Options frame (the game thread, between page inputs) after a byte check; another mod's
// bytes there, a failed write, [Options] FolderClick=0 or the hidden [Options] MouseHold=0: no patch, one log line, a click steps
// once as in v3.83 (WtHeldDir then reads the raw button + arrow flag, as before).
#include "ma_sim.h"

static MaHold g_maHold;
static int g_maSite, g_maTried;   // the site is ours / the install was tried (once)
static volatile LONG g_maQ, g_maQFault, g_maN;
static volatile DWORD g_maDrawTick;  // v3.84 FIX3: GetTickCount at the last Options row draw (MaFrameNote); 0 = never
static volatile LONG g_maQFocus;     // v3.84 FIX3: the lines of a hold ended by focus loss / Options no longer drawn

// v3.99.0 SMALL: the source of a volume bar's row (Sound > Music / SFX / Voice Volume), or -1
static int MaBarSrc(int lp, int row)
{
    int src;
    if ((unsigned)lp >= LP_MAX || row < 0 || row >= g_lpCount[lp] || row >= OL_ROWS || g_olKind[lp][row] != OLK_VALUE) return -1;
    src = g_olSrc[lp][row];
    return src == OLS_BGM || src == OLS_SE || src == OLS_VOICE ? src : -1;
}
// one held step of a bar: its own input, called as the page calls it (0x52611A: the live block, the count), with the button's last
// state "up" for this call only, so that it sees a click on the arrow under the mouse. The clamp, the sound and the setter are its own.
static void MaBarInput(int src)
{
    volatile int *const was = (volatile int *)0x5FF2BC;  // gMouseButton's last state (0x405490: down now and not down before)
    const int keep = *was;
    *was = 0;
    __try {
        if (src == OLS_VOICE) SndVoiceIn(CFG, 0);
        else ((int(__cdecl *)(BYTE *, int))(ULONG_PTR)(src == OLS_BGM ? 0x524C00u : 0x524CD0u))(CFG, 0);  // (the count is not read)
    } __finally {
        *was = keep;
    }
}
static HrHold g_maBar;  // the bars' clock

// the hold kind of a live row (ma_sim.h MAK_*)
static int MaKind(int lp, int row)
{
    int op, orow, arg, kind;
    if ((unsigned)lp >= LP_MAX || row < 0 || row >= g_lpCount[lp] || row >= OL_ROWS) return MAK_OTHER;
    kind = OlRowAt(lp, row, &op, &orow, &arg);
    if (kind == OLK_WEIGHT) return MAK_WEIGHT;
    if (kind == OLK_CHANCE) {
        if (CnShareWtArg(arg) >= 0) return MAK_SHARE;
        if (FcClass(lp, row) == FC_C_ROW) return MAK_CHANCE_ACTION;  // Follow / Reset / Reset This Page: Enter or a click
        // the pickers (chances.inc CnRowInput's press-only list; a picker missing here would only arm a hold its input ignores)
        if (arg == CNR_ENEMY || arg == CNR_FENEMY || arg == CNR_FILTER || arg == CNR_TUNING || arg == CNR_ITEM || arg == CNR_GRAPH ||
            arg == CNR_PRESET || arg == CNR_SAVEP /* v3.103.0 CH */ || arg == CNR_ISITEM || arg == CNR_ESITEM || arg == CNR_ISGRAPH || arg == CNR_ESGRAPH ||
            arg == CNR_DRARITY || arg == CNR_RITEM || arg == CNR_RRARITY || arg == CNR_RGRAPH)
            return MAK_CHANCE_PICKER;
        return MAK_CHANCE_VALUE;
    }
    if (MaBarSrc(lp, row) >= 0) return MAK_BAR;  // v3.99.0 SMALL
    if (kind == OLK_VALUE && lp == g_lpage && row == ActiveCursor() && SrRowKey() == lp * 256 + row + 1) return MAK_NUMBER;  // steprep_rows.h
    return MAK_OTHER;
}
static void MaRead(MaIn *in, int edge)
{
    in->on = g_maSite && g_olOn;
    in->button = *(volatile int *)0x5FF28C == 1;
    in->edge = edge;
    in->flagL = *(volatile int *)0x1092214 != 0;
    in->flagR = *(volatile int *)0x1092218 != 0;
    in->lp = g_lpage;
    in->row = ActiveCursor();
    in->busy = FcBusy() != NULL;
    in->front = InFront();  // v3.84 FIX3 (MO-FOCUS-001)
    in->drawAge = (unsigned)(GetTickCount() - g_maDrawTick);
    in->holdRow = edge && in->on ? MaHoldKind(MaKind(in->lp, in->row)) : 0;
}
// 0x525E41: the page input's click test (reached only when one of the cursor row's three rect flags is set)
static int __cdecl MaPageClick(void)
{
    const int edge = ((Fn0)0x405490)() != 0;
    int r, was;
    MaIn in;
    __try {
        MaRead(&in, edge);
        was = g_maHold.dir;
        r = MaGate(&g_maHold, &in);
        {   // v3.99.0 SMALL: the volume bars' held steps
            const int src = g_maHold.dir ? MaBarSrc(in.lp, in.row) : -1;
            const int other = src >= 0 && !edge && ((((Fn1)0x5542A0)(0) & 0x0C) || ((Fn2)0x4F84A0)(0, 0x11));
            if (MaBarDue(&g_maBar, &g_maHold, src >= 0, edge, other, WtNowMs())) MaBarInput(src);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_maHold.dir = 0;
        if (LogQuota(&g_maQFault, 3)) LogAnomaly("options", "the mouse hold's click test faulted: the stock click answer");
        return edge;
    }
    if (g_maHold.dir && !was) {
        InterlockedIncrement(&g_maN);
        if (LogQuota(&g_maQ, 40))
            LogV("options: page %d row %d: the mouse holds its %s arrow (repeats as a held pad direction until the button is let go)",
                 in.lp, in.row, g_maHold.dir < 0 ? "left" : "right");
    }
    return r;
}
// WtHeldDir's mouse part: 1 = the site is ours and *dir is the armed hold's direction (0 = none); 0 = the site is off
static int MaHeldDir(int *dir)
{
    MaIn in;
    if (!g_maSite) return 0;
    __try {
        MaRead(&in, 0);
        *dir = MaDir(&g_maHold, &in);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_maHold.dir = 0, *dir = 0;
    }
    return 1;
}
static void MaInstall(void)
{
    static const Site kClick = { 0x525E41, { 0xE8, 0x4A, 0xF6, 0xED, 0xFF }, 5 };  // call 0x405490 (the click edge)
    LONG restoreFails0;
    g_maTried = 1;
    if (!GetPrivateProfileIntA("Options", "MouseHold", 1, g_iniPath)) {
        Log("options: the mouse hold on a cycle arrow is off ([Options] MouseHold=0): a click steps once");
        return;
    }
    if (!FcOn()) {
        Log("options: the mouse hold on a cycle arrow is off with [Options] FolderClick=0: a click steps once");
        return;
    }
    if (!SiteOk(&kClick)) {
        Log("options: the mouse hold on a cycle arrow is off: 0x525E41 is not the stock call to 0x405490 (another mod's bytes?): "
            "a click steps once as in v3.83");
        return;
    }
    restoreFails0 = g_lhPokeRestoreFails;  // v3.84 FIX3 (Codex MO-PROTECT-001): Poke counts a failed protection restore
    if (!PokeBranch(kClick.va, 0xE8, MaPageClick, 5)) {
        Log("options: the mouse hold on a cycle arrow is off: writing 0x525E41 failed: a click steps once as in v3.83");
        return;
    }
    {  // read the patch back: E8 + rel32 to MaPageClick
        const BYTE *p = (const BYTE *)(ULONG_PTR)kClick.va;
        const LONG rel = (LONG)((ULONG_PTR)MaPageClick - (kClick.va + 5));
        if (p[0] != 0xE8 || memcmp(p + 1, &rel, 4) != 0) {
            Log("options: the mouse hold on a cycle arrow is off: 0x525E41 does not read back as the call to the hold's click test: "
                "a click steps once as in v3.83");
            return;
        }
    }
    if (g_lhPokeRestoreFails != restoreFails0)
        Log("options: the mouse hold's patch at 0x525E41 is in place (read back) but the page protection could not be restored "
            "(the code page stays writable): the hold stays on");
    g_maHold.dir = 0;
    g_maSite = 1;
    Log("options: the mouse holds a cycle arrow like a held pad direction (0x525E41; the rows that repeat with the pad: Chances / "
        "weight / Share / number rows, the volume bars; [Options] MouseHold=0 turns it off)");
}
// FcFrameNote (row 0 of each slot drawn): the install at the first Options frame; an armed hold whose button, arrow, row or
// page is gone ends here, so a cursor that left the arrow (no page-input call: no flag) and came back does not resume
static void MaFrameNote(void)
{
    MaIn in;
    if (!g_olOn) {
        g_maHold.dir = 0;
        return;
    }
    g_maDrawTick = GetTickCount();  // v3.84 FIX3: Options is being drawn (MaLive's age)
    if (!g_maTried) MaInstall();
    if (!g_maSite || !g_maHold.dir) return;
    __try {
        MaRead(&in, 0);
        MaCheck(&g_maHold, &in);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_maHold.dir = 0;
    }
}
// v3.84 FIX3 (Codex MO-FOCUS-001): FrameEndC, every frame end (also with the game behind another window under KeepActive, and
// after Options closed, when no row draw runs): an armed hold ends when the game is not in front or Options has not been
// drawn for MA_DRAW_GAP ms. (Without the frame end, another frame-rate mod's bytes at 0x415202: MaPageClick / MaHeldDir /
// MaFrameNote check the same rule, so a hold still never repeats unfocused or after Options.)
static void MaOnOptionsOpen(void) { MaOptionsOpen(&g_maHold); }  // ResetPages: every opening of Options
static void MaFrameTick(void)
{
    int front;
    unsigned age;
    if (!g_maSite || !g_maHold.dir) return;
    front = InFront();
    age = (unsigned)(GetTickCount() - g_maDrawTick);
    MaFrameEnd(&g_maHold, front, age);
    if (!g_maHold.dir && LogQuota(&g_maQFocus, 10))
        LogV("options: the mouse hold ended: %s", !front ? "the game's window is not in front" : "Options is no longer drawn");
}
