// ================================================================ v3.97.0 OPTIONS: Playable Eileen's settings in Options
// Gameplay > Player (page 10) gets Play As, Companion (v3.108.0, with her v1.55.0), the folder Eileen, Skip Scenes, Skip Movies and Skip Peepholes behind its own four rows; the
// folder's page (41) holds Outfit, Blood, Condition, Grace Period, Eileen, Eileen In Scenes, Eileen In Endings and Fits. The rows are
// dynamic rows (dynrows.inc, slots 21 .. 34); label, words, line and grey reason are hers, asked through perows_fwd.h. The texts stay English
// in the slots: hkMsgLookup (words.inc WdMsg) translates every Options text when it is drawn.
// - Only while PrwOn() and PrwShown(id). Without her PeoRefill leaves the four rows alone and puts Back behind them: page 10 is
//   v3.96.0's, page 41 has no rows, as an unused id (test\peopt_test.c compares the built records with v3.96.0's).
// - A step is PrwSet(id, v, 0): she holds it, her ini is not written. g_peoPend says that something is held; PeoLeave settles it once:
//   Yes (SetResIndex), No (DiscardOwn), no question (PeoFrameEnd, the exit's black frame), the window closed (WM_CLOSE), she went away
//   (PeoFrameEnd), or left behind (PeoOpen, the next opening).
// - The row count of a page never changes while it is shown, but for one case: PrwOn() falls. Then PeoFrameEnd (no Options code runs)
//   loads the Player page again without her rows.
// Included by layout.inc after OlDyRefill. Prototypes, slots and the ids table: v373_iface.h. Game thread only.
typedef char PeoFits[PEO_S0 + PEO_N == PEO_FOLDER && PEO_FOLDER < DY_N0 && PEO_WS0 + PEO_WSN <= PEO_S0 && LP_PEILEEN == 41 &&
                     LP_PEILEEN % 3 != LP_PLAYER % 3 ? 1 : -1];
static const short kPeoId[PEO_N] = { PRW_PLAYAS, PRW_COMPANION, 803, 804, 805,  // slots 21 .. 25: the Player page
                                     101, 102, 103, 501, 701, 801, 802, 1001 };  // slots 26 .. 33: the folder's page
#define PEO_FIRST_IN_FOLDER 5
#ifndef PEO_MENU  // (the test has its own memory)
#define PEO_MENU ((BYTE *)(ULONG_PTR)0x1091A20)                 // the Options object
#define PEO_FADE (*(volatile int *)(ULONG_PTR)0x6550B4)         // its fade: 0 = shown, 0x80 = black (closed, or a sub-screen: +0x108 tells)
#define PEO_CURSOR_NEXT (*(volatile int *)(ULONG_PTR)0x1090FF4)  // 525AA0: the cursor its next frame takes
#endif
static float g_peoSnap[PEO_N];  // PrwGet as Options opened
static int g_peoSnapOn;
static int g_peoPend;           // something is set with save 0 and not settled
static int g_peoDrawn = -1;     // the page whose rows were drawn in this frame
static int g_peoNW[PEO_N];      // the row's words
static char g_peoLine[PEO_N][64], g_peoWord[2 * PEO_WSN][16];
static int g_peoWordN;
static OlDyTpl g_peoTpl[2];     // pages 10 and 41 as built (every slot)
static int g_peoTplOk;

// a word's text id: the labels and lines of the slots no page has (2 .. 21), each word once
static DWORD PeoWordId(const char *s)
{
    char w[16];
    int i, k;
    DyAscii(s, w, 13);
    for (i = 0; i < g_peoWordN; ++i)
        if (!strcmp(g_peoWord[i], w)) break;
    k = PEO_WS0 + i % PEO_WSN;
    if (i == g_peoWordN) {
        if (i >= 2 * PEO_WSN) return 0;  // (17 today; id 0 draws nothing)
        strcpy_s(g_peoWord[i], sizeof g_peoWord[i], w);
        Encode(g_dyTxt[k][i / PEO_WSN], sizeof g_dyTxt[k][0], w);
        ++g_peoWordN;
    }
    return (DWORD)(i < PEO_WSN ? DyLabelId(k) : DyLineId(k));
}
static int PeoIndex(float v, int n)  // the word of a value; n = "Custom"
{
    int i;
    for (i = 0; i < n; ++i)
        if (v > (float)i - 0.01f && v < (float)i + 0.01f) return i;
    return n;
}
static int PeoStep(int cur, int n, int left)  // Custom: right = the first word, left = the last
{
    if (cur < 0 || cur >= n) return left ? n - 1 : 0;
    return left ? (cur + n - 1) % n : (cur + 1) % n;
}
static int PeoDiffers(int i)
{
    const float d = PrwGet(kPeoId[i]) - g_peoSnap[i];
    return g_peoSnapOn && (d > 0.001f || d < -0.001f);
}
static void PeoShow(int i)  // value, grey, yellow and line of row i as she says now (every frame its page is drawn)
{
    const int id = kPeoId[i], k = PEO_S0 + i;
    const PeRow *r = PrwFind(id);
    const char *s;
    char line[64];
    if (!r || !g_dy[k].shown) return;
    g_dy[k].value = PeoIndex(PrwGet(id), g_peoNW[i]);
    g_dy[k].yellow = PeoDiffers(i);
    s = PrwWhy(id);  // (its text is good until the next Prw call: copied at once)
    g_dy[k].grey = s != NULL;
    if (!s) s = PrwNote(id);
    DyAscii(s ? s : r->help, line, 52);
    if (strcmp(line, g_peoLine[i])) {
        strcpy_s(g_peoLine[i], sizeof g_peoLine[i], line);
        DySetLine(k, line);
    }
}
static void PeoShowAll(void)
{
    int i;
    for (i = 0; i < PEO_N; ++i) PeoShow(i);
}
static int PeoRegenRow(void) { return PrwOn() && PrwRegenGone(); }  // v3.117.0 REGEN: our row Eileen's Regen on page 41: hers (502) is gone; it stands and goes with her rows
static void PeoBind(void)  // which rows are there, their labels and words
{
    int i, w, inFolder = 0;
    const int on = PrwOn();
    DyHideSlots(PEO_S0, PEO_FOLDER);
    for (i = 0; on && i < PEO_N; ++i) {
        const PeRow *r = PrwFind(kPeoId[i]);
        const int k = PEO_S0 + i, n = r && r->words ? r->nwords : r && r->kind == 2 ? 2 : 0;
        if (!r || !(r->flags & PRF_OPTIONS) || n < 2 || n > PEO_WMAX || !PrwShown(kPeoId[i])) continue;
        if (i >= PEO_FIRST_IN_FOLDER && !g_subScreenOn) continue;  // no sub-screen fade: no folder opens
        g_peoNW[i] = n;
        for (w = 0; w < n; ++w) g_peoIds[i][w] = r->words ? PeoWordId(r->words[w]) : g_dyOnOff[w];
        g_peoIds[i][n] = PeoWordId(PEO_W_CUSTOM);
        g_dy[k].shown = 1, g_dy[k].index = i;
        g_peoLine[i][0] = 0;
        DySetText(k, r->label, "");
        PeoShow(i);
        if (i >= PEO_FIRST_IN_FOLDER) ++inFolder;
    }
    if (PeoRegenRow() && g_subScreenOn) ++inFolder;  // v3.117.0 REGEN
    if (inFolder) {
        g_dy[PEO_FOLDER].shown = 1;
        DySetText(PEO_FOLDER, OLW_PLAYER_EILEEN_L, OLW_PLAYER_EILEEN_D);
    }
}

// the pages: composed from the template as OlDyRefill does (v3.109.0 OPT: her folder "Eileen" is the Player page's first row, blue first)
static void PeoRefill(int lp)
{
    const int f = lp == LP_PEILEEN;
    const OlDyTpl *const tp = &g_peoTpl[f];
    int i, n = 0;
    if (!g_peoTplOk || (lp != LP_PLAYER && !f) || tp->n <= 0) return;
    PeoBind();
    while (n < tp->n && tp->kind[n] != OLK_DYN) ++n;
    for (i = n; i < tp->n && n < OL_ROWS - 1; ++i) {
        DWORD *const r = g_olLive[lp] + 7 * n;
        const int k = tp->arg[i], e = k - PEO_S0;
        if (tp->kind[i] == OLK_DYN && !g_dy[k].shown) continue;
        if (tp->kind[i] == OLK_VALUE && tp->src[i] == OLS_HERREGEN && !PeoRegenRow()) continue;  // v3.117.0 REGEN
        memcpy(r, tp->rec + 7 * i, 7 * 4);
        if (tp->kind[i] == OLK_DYN && e >= 0 && e < PEO_N) r[4] = (DWORD)(g_peoNW[e] + (g_dy[k].value >= g_peoNW[e]));  // + "Custom" while it stands there
        g_olKind[lp][n] = tp->kind[i], g_olArg[lp][n] = tp->arg[i], g_olSrc[lp][n] = tp->src[i];
        g_olOp[lp][n] = tp->op[i], g_olOr[lp][n] = tp->orow[i];
        ++n;
    }
    if (f && n <= 1) n = 0;  // Back alone: no page (as OlBuildPage)
    memset(g_olLive[lp] + 7 * n, 0, sizeof g_olLive[lp] - 7 * 4 * n);
    for (i = n; i < OL_ROWS; ++i) g_olKind[lp][i] = g_olArg[lp][i] = g_olSrc[lp][i] = 0, g_olOp[lp][i] = g_olOr[lp][i] = -1;
    g_lpTable[lp] = n ? g_olLive[lp] : NULL;
    g_lpCount[lp] = n;
    if (f) g_lpParent[lp] = n ? LP_PLAYER : -1;
    else {
        g_lpParentRow[LP_PEILEEN] = -1;
        for (i = 0; i < n; ++i)
            if (g_olKind[lp][i] == OLK_DYN && g_olArg[lp][i] == PEO_FOLDER) g_lpParentRow[LP_PEILEEN] = i;
    }
    if (g_lcursor[lp] >= n) g_lcursor[lp] = (short)(n - 1);
    if (g_lcursor[lp] < 0) g_lcursor[lp] = 0;
}
static void PeoTplSave(void)  // the end of OlLayoutBuild: both pages as built, then without the rows she does not give now
{
    int f;
    for (f = 0; f < 2; ++f) {
        const int lp = f ? LP_PEILEEN : LP_PLAYER, n = g_lpCount[lp] > 0 && g_lpCount[lp] < OL_ROWS ? g_lpCount[lp] : 0;
        OlDyTpl *const tp = &g_peoTpl[f];
        tp->n = n;
        memcpy(tp->rec, g_olLive[lp], 7 * 4 * n);
        memcpy(tp->kind, g_olKind[lp], n), memcpy(tp->arg, g_olArg[lp], n), memcpy(tp->src, g_olSrc[lp], n);
        memcpy(tp->op, g_olOp[lp], n), memcpy(tp->orow, g_olOr[lp], n);
    }
    g_peoTplOk = 1;
    PeoRefill(LP_PEILEEN), PeoRefill(LP_PLAYER);
}

// ---------------------------------------------------------------- the rows' input (dynrows.inc DyRowInput)
static int PeoRowInput(int slot)
{
    const int i = slot - PEO_S0;
    int step, rc;
    if (!PrwOn() || !g_dy[slot].shown) return 0;  // (PeoFrameEnd takes the dead rows away)
    if (slot == PEO_FOLDER) return g_lpCount[LP_PEILEEN] > 0 ? GpOpen(LP_PEILEEN) : 0;
    if (i < 0 || i >= PEO_N) return 0;
    PeoShow(i);
    if (g_dy[slot].grey) return GreyRowBuzz();
    step = StepValue(1, 3);  // 0 = left, 2 = right or Enter (with the "value changed" sound)
    if (step < 0) return 0;
    rc = PrwSet(kPeoId[i], (float)PeoStep(g_dy[slot].value, g_peoNW[i], step == 0), 0);
    if (rc) g_peoPend = 1;
    else ((Fn1)0x56CC40)(0x9C44);  // refused: the buzzer
    PeoShowAll();  // (one change can make other rows grey or usable)
    return 0;
}

// ---------------------------------------------------------------- open, changed, leave
static void PeoLeave(int keep, const char *why)  // the one place that settles
{
    if (!g_peoPend) return;
    g_peoPend = 0;
    if (!PrwSettle(keep)) Log("options: Playable Eileen's settings: %s (%s)", keep ? "not all of it is saved; the rows show what she has" : "she did not take the old values back", why);
    else LogV("options: Playable Eileen's settings %s (%s)", keep ? "saved" : "put back", why);
    PeoShowAll();
}
static void PeoOpen(void)  // ResetPages, before the snapshots
{
    int i;
    PrwTick();  // (at the title no game tick may have run yet)
    PeoLeave(1, "left behind by the last opening");
    g_peoSnapOn = PrwOn();
    for (i = 0; i < PEO_N; ++i) g_peoSnap[i] = g_peoSnapOn ? PrwGet(kPeoId[i]) : -1.0f;
    g_peoDrawn = -1;
    PeoRefill(LP_PEILEEN), PeoRefill(LP_PLAYER);
}
static int PeoChanged(void)  // PadChanged: the exit asks
{
    int i;
    if (!g_snapOn || !PrwOn()) return 0;
    for (i = 0; i < PEO_N; ++i)
        if (g_dy[PEO_S0 + i].shown && PeoDiffers(i)) return 1;
    return 0;
}

// ---------------------------------------------------------------- the frame
static void PeoFrame(int lp)  // look.inc: once a frame, as row 0 of the page shown is drawn
{
    if (lp != LP_PLAYER && lp != LP_PEILEEN) return;
    g_peoDrawn = lp;
    PrwTick();
    if (PrwOn()) {
        if (!g_peoSnapOn) {  // she came while Options is open: what she has now is the old value
            int i;
            for (i = 0; i < PEO_N; ++i) g_peoSnap[i] = PrwGet(kPeoId[i]);
            g_peoSnapOn = 1;
        }
        PeoShowAll();
    }
}
static void PeoDrop(int lp)  // PrwOn() fell while page lp is on the screen: the Player page without her rows, at once
{
    BYTE *const obj = PEO_MENU;
    const int slot = *(int *)(obj + 0xFC);
    int cur;
    if (lp != g_lpage || g_pending >= 0 || g_subReq || (unsigned)slot > 2 || g_slotPage[slot] != lp) return;
    if (lp == LP_PEILEEN) {
        InterlockedExchange(&g_subReq, REQ_BACK);
        SubScreen(obj + 0xB0);
    } else {
        if (g_lpCount[lp] == g_peoTpl[0].n - PEO_FIRST_IN_FOLDER - 1) return;  // (none of hers is there)
        cur = *(int *)(obj + 0x38 * slot + 0x30);
        const int top = g_olKind[lp][0] == OLK_DYN && g_olArg[lp][0] == PEO_FOLDER;  // v3.109.0 OPT: her folder stands above the rows that stay
        PeoRefill(lp);
        if (top && cur > 0) --cur;  // v3.109.0 OPT: the cursor stays on its row
        if (cur < 0 || cur >= g_lpCount[lp]) cur = g_lpCount[lp] - 1;
        g_lcursor[lp] = (short)cur;
        LoadSlot(slot, lp);
    }
    PEO_CURSOR_NEXT = g_lcursor[g_lpage];
    Log("options: Playable Eileen's settings are gone: the Player page without them");
}
static void PeoFrameEnd(void)  // FrameEndC: no Options code runs
{
    const int drawn = g_peoDrawn;
    g_peoDrawn = -1;
    if (g_peoPend && !PrwOn()) PeoLeave(0, "she went away");
    if (g_peoPend && PEO_FADE >= 0x80 && *(int *)(PEO_MENU + 0x108) == 1)  // the exit's black frame; No was there first (hkDiscard)
        PeoLeave(*(int *)(PEO_MENU + 0x114) == 0, "Options closed without a question");
    if (drawn >= 0 && !PrwOn()) PeoDrop(drawn);
}
