// steprep.inc - v3.81 G2: the game-facing part of the repeat rows (steprep_sim.h has the rules and the timing).
// StepValue (sh4windowmod.c) asks StepRepWants() first: 1 when the row under the cursor is one of kRepRows (the Options number
// rows: World FOV, Stereo Width, Darkness, ...: a plain value row whose source is in steprep_rows.h). Then StepRepValue reads
// the held Left / Right (the Chances rows' reads: wtrows.inc WtHeldDir / WtPressDir, the pad, the keys, the mouse on an arrow),
// Enter (one step right, as StepValue's confirm), and walks the list with the weight rows' clock, stopping at both ends.
// A fault in the reads (game memory) switches the repeat off for the session (StepValue then runs as v3.80) and logs once.
// Included before layout.inc / wtrows.inc: the few names they own are declared here (static, defined later in the unit).
static BYTE g_olKind[LP_MAX][OL_ROWS], g_olSrc[LP_MAX][OL_ROWS];  // (layout.inc: tentative here, one object)
static int WtHeldDir(void);
static int WtPressDir(int *byMouse);
static unsigned WtNowMs(void);

static int g_srOff;      // 1 = a read faulted: the number rows keep StepValue's wrap and press-only steps
static SrHold g_srHold;
static volatile LONG g_srQ;
static int g_srSaid;

static int SrRowKey(void)  // lp * 256 + row + 1 of the cursor row when it is a repeat row, else 0
{
    int lp, row;
    if (g_srOff || !g_olOn || !g_pagesOn) return 0;
    lp = g_lpage;
    row = ActiveCursor();
    if ((unsigned)lp >= LP_MAX || (unsigned)row >= (unsigned)g_lpCount[lp] || row >= OL_ROWS) return 0;
    if (g_olKind[lp][row] != OLK_VALUE || !SrIsRepSrc(g_olSrc[lp][row])) return 0;
    return lp * 256 + row + 1;
}

static int StepRepWants(void) { return SrRowKey() != 0; }

static int StepRepValue(int v, int count)
{
    int held, press, byMouse = 0, buzz = 0, nv;
    const int key = SrRowKey();
    if (!key) return -1;
    __try {
        held = WtHeldDir();
        press = WtPressDir(&byMouse);
        if (!held && !press && ((Fn2)0x4F84A0)(0, 0x11)) press = 1;  // Enter: one step right (StepValue's confirm); it stops at the end
        nv = SrStep(&g_srHold, key, v, count, held, press, WtNowMs(), &buzz);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_srOff = 1;
        if (LogQuota(&g_srQ, 2)) LogAnomaly("options", "the number rows' hold repeat: reading the keys faulted: off for this session (the rows step once a press)");
        return -1;
    }
    if (buzz) {
        ((Fn1)0x56CC40)(0x9C44);  // the buzzer: the end of the list (once; the hold waits for the key to be let go)
        return -1;
    }
    if (nv < 0) return -1;
    ((Fn1)0x56CC40)(0x9C43);  // the stock "value changed" sound (every step: the 16 a second are the clicks)
    if (!g_srSaid) {
        g_srSaid = 1;
        LogV("options: number rows: hold repeat on (page %d row %d: %d -> %d of %d; 400 ms, then 8 a second, 16 from 1.2 s, no wrap)",
             g_lpage, ActiveCursor(), v, nv, count);
    }
    return nv;
}
