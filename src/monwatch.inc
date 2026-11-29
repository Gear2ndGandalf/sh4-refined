// ================================================================ v3.62 DS362: the monitor list while the game runs (issue 5)
// The why and the pure rules: monwatch_sim.h (test\monwatch_test.c). v1.7 read the monitors once at start (MonInit) and
// built Options > Display's Monitor row only with two or more, so a monitor plugged in later could not be chosen (the
// user, 21:56: "it becomes impossible to move it since our Display option disappeared").
//   - When: the window procedure (game thread) notes WM_DISPLAYCHANGE (the list is read: a monitor in another's place
//     changes nothing the signature sees) and WM_DEVICECHANGE (DBT_DEVNODES_CHANGED, arrival, removal: any USB device,
//     so only an early signature check). The Watch thread acts MW_SETTLE_MS after the last one, and every MW_POLL_MS
//     compares the monitors' names and rectangles (EnumDisplayMonitors, order-free signature) with the list in force,
//     for a change Windows reported to nobody. A read is due: it posts one registered message to the game window.
//   - The list is read on the game thread, in the window procedure (MonWatchMsg -> MonRefresh): the Options code, the
//     Options bytes and the device reset all live there. The list is adopted under g_monCs (the Watch thread's readers).
//   - The chosen monitor: what a start would choose now (MwMatchIni: MonitorPath, a unique MonitorName, the GDI name;
//     else the primary). The ini keeps the choice (MonSave keeps its copies in memory too), so a chosen monitor that is
//     unplugged falls back to the primary one for the moment and is taken again when it comes back.
//   - The window follows (ReshapeWindow: windowed onto the chosen monitor if it is not there, Borderless filling it);
//     Borderless resets the device when the wrapper's desktop size changes or the chosen monitor is another one.
//   - The Monitor row is always on Display (with Display Mode): its value count follows the monitors (the records' count,
//     the value lines' copy, the value box measured again); grey and inert with one monitor, with its own line.
// Special filters: nothing is drawn (an Options row and the window's place).

static UINT g_monMsg;                       // RegisterWindowMessage("SH4Refined.MonitorList")
static volatile LONG g_monHint;             // 1 = check the signature early (WM_DEVICECHANGE), 2 = read the list (WM_DISPLAYCHANGE)
static volatile LONG g_monHintT;            // its tick (the last one)
static const char *volatile g_monHintWhy = "";
static volatile LONG g_monPosted;           // our message is on its way (one at a time)
static const char *volatile g_monPostWhy = "";
static DWORD g_monPollT;                    // the Watch thread's last signature check
static int g_monOneId;                      // the grey row's line (the layout's text pool)
static int g_monGreySaid = -1;              // the row's state last logged (1 grey, 0 live)
static LONG g_monRefreshes, g_monChanges;
static volatile LONG g_monQ, g_monQA, g_monQSame;

static void MonWatchNote(const char *why)  // the window procedure (game thread)
{
    const LONG kind = !strcmp(why, "WM_DISPLAYCHANGE") ? 2 : 1;
    g_monHintWhy = why;
    InterlockedExchange(&g_monHintT, (LONG)GetTickCount());
    if (kind > g_monHint) InterlockedExchange(&g_monHint, kind);  // (a pending read is not made a check)
}

static int MonOneDesc(void)  // MonDesc while one monitor is connected
{
    if (!g_monOneId) g_monOneId = Ol4Add(OLW_MON_ONE);
    return g_monOneId;
}

// OlGreyDrawn: the Monitor row (Option 4 / Presentation origin page, its record's row) while one monitor is connected
static int MonRowGrey(int page, int row)
{
    return page == OP_PRES && row >= 0 && row == g_presMon && g_monRow && MwRowGrey(g_monN);
}

// the right arrow's shift and the long-value width of the monitors connected now (ApplyAspectMenu, MonRefresh)
static void MonRowWidths(void)
{
    const int n = MwRowCount(g_monN);
    int a;
    g_monShift = 0;
    g_monLongW = 0;
    for (a = 0; a < n; ++a) {
        const char *s = MonLabel(a);
        if (ShiftFor((int)strlen(s)) > g_monShift) g_monShift = ShiftFor((int)strlen(s));
        if (strlen(s) > LONGVAL_CHARS && TextW((int)strlen(s)) > g_monLongW) g_monLongW = TextW((int)strlen(s));  // C2b
    }
    if (g_monRow) MonOneDesc();  // (its text id taken now, with the layout's other texts)
}

// every record of the Monitor row (the origin page and the live page it was copied to) gets the count of monitors now
static void MonRowsCount(void)
{
    const DWORD in = (DWORD)(ULONG_PTR)MonInput, get = (DWORD)(ULONG_PTR)MonRowGet, cnt = (DWORD)MwRowCount(g_monN);
    int p, i;
    for (p = 0; p < OP_MAX; ++p) {
        DWORD *const t = g_opTable[p];
        if (!t || g_opCount[p] <= 0 || g_opCount[p] > 40) continue;
        for (i = 0; i < g_opCount[p]; ++i)
            if (t[7 * i] == in || t[7 * i + 1] == get) t[7 * i + 4] = cnt;
    }
    for (p = 0; p < LP_MAX; ++p) {
        DWORD *const t = g_lpTable[p];
        if (!t || g_lpCount[p] <= 0 || g_lpCount[p] > 64) continue;
        for (i = 0; i < g_lpCount[p]; ++i)
            if (t[7 * i] == in || t[7 * i + 1] == get) {
                t[7 * i + 4] = cnt;
                VbxForget(p);  // the page's value box is measured again at its next draw
            }
    }
    VlSetCount(get, (int)cnt);  // vlines.inc: the plan's line of a new value is found
}

// the chosen monitor's change applied (as SetMonitor, without writing the ini: the remembered one may come back)
static void MonApplyNew(int changed, const char *why)
{
    const int wd = WrapperDesktop();
    if (changed) FpsCapRefresh("monitor");  // its refresh may differ
    if ((changed || wd) && g_dm == DM_BORDERLESS) ForceReapply();  // the wrapper's back buffer takes the desktop size
    InterlockedExchange(&g_monPlaced, -1);  // the window is placed again (ReshapeWindow: MoveToMonitor / FillMonitor)
    if (g_reshapeEvt) SetEvent(g_reshapeEvt);
    (void)why;
}

// the game thread (MonWatchMsg): the list read again and adopted
static void MonRefresh(const char *why)
{
    static MonEntry s_new[MON_MAX], s_old[MON_MAX];
    const char *how = "";
    int nn, on, k, oldSel, newSel, selWent, map[MON_MAX];
    LARGE_INTEGER t0, t1, qf;
    double ms;
    ++g_monRefreshes;
    QueryPerformanceFrequency(&qf);
    QueryPerformanceCounter(&t0);
    nn = MonList(s_new);  // (on the game thread: EnumDisplayDevices and DisplayConfig, a few ms; logged below)
    QueryPerformanceCounter(&t1);
    ms = qf.QuadPart ? (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)qf.QuadPart : 0.0;
    if (nn <= 0) {
        if (LogQuota(&g_monQA, 5)) LogAnomaly("monitor", "the monitor list read again (%s) is empty: the %d listed stay", why, g_monN);
        return;
    }
    InterlockedExchange(&g_monSig, (LONG)MwSigOf(s_new, nn));  // (also when nothing changed: the watch stops asking)
    on = g_monN;
    memcpy(s_old, g_mons, sizeof s_old[0] * on);
    if (MwSameList(s_old, on, s_new, nn)) {
        if (LogQuota(&g_monQSame, 20)) LogV("monitor: the list read again (%s): no change (%d monitor(s); read in %.1f ms)", why, nn, ms);
        return;
    }
    oldSel = (int)g_monSel;
    for (k = 0; k < on; ++k) map[k] = MwFind(s_new, nn, &s_old[k]);
    selWent = oldSel >= 0 && oldSel < on ? map[oldSel] : -1;  // where the monitor in force is in the new list (-1 gone)
    newSel = MwMatchIni(s_new, nn, g_monIni, g_monNameIni, g_monPathIni, &how);
    if (newSel < 0) newSel = MwPrimary(s_new, nn);
    MonLock();
    memcpy(g_mons, s_new, sizeof g_mons[0] * nn);
    g_monN = nn;
    InterlockedExchange(&g_monSel, newSel);
    MonUnlock();
    if (g_monRow) {  // the Options bytes follow (live and the menu's backup: an open menu sees its own choice kept)
        CFG[0x23] = (BYTE)MwRemapByte(CFG[0x23], map, on, oldSel, newSel);
        CFG[0x24 + 0x23] = (BYTE)MwRemapByte(CFG[0x24 + 0x23], map, on, oldSel, newSel);  // 0x1091AF4 + 23h
        if (g_monApplied >= 0) g_monApplied = MwRemapByte(g_monApplied + 1, map, on, oldSel, newSel) - 1;
    }
    MonRowsCount();
    MonRowWidths();
    ++g_monChanges;
    if (LogQuota(&g_monQ, 60)) {
        Log("monitor: the list changed (%s): %d -> %d monitor(s) (read in %.1f ms on the game thread)", why, on, nn, ms);
        MonLogList(g_mons, g_monN);
        if (selWent == newSel)
            Log("monitor: %s (%s) stays chosen", MonLabel(newSel), g_mons[newSel].dev);
        else
            Log("monitor: %s (%s) chosen now, %s%s", MonLabel(newSel), g_mons[newSel].dev, how,
                selWent < 0 ? " (the one in force is gone; the ini keeps the remembered one)" : "");
        if (g_monRow && (int)MwRowGrey(nn) != g_monGreySaid)
            Log("monitor: Options > Display > Monitor %s", MwRowGrey(nn) ? "is grey: one monitor is connected" :
                "can be changed: two or more monitors are connected");
    }
    g_monGreySaid = MwRowGrey(nn);
    MonApplyNew(selWent != newSel, why);
}

// the window procedure: our message (posted by MonWatchTick); 1 = it was ours
static int MonWatchMsg(HWND hwnd, UINT msg)
{
    (void)hwnd;
    if (!g_monMsg || msg != g_monMsg) return 0;
    InterlockedExchange(&g_monPosted, 0);
    __try {
        MonRefresh(g_monPostWhy);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (LogQuota(&g_monQA, 5)) LogAnomaly("monitor", "reading the monitor list again faulted (code %08lX): the old list stays", GetExceptionCode());
    }
    return 1;
}

// the Watch thread, every turn (100 .. 250 ms): the hint after its settle time, the signature every MW_POLL_MS
static void MonWatchTick(void)
{
    const DWORD now = GetTickCount();
    const char *why = NULL;
    if (!g_enable || !g_hwnd || !g_monCsInit) return;
    if (!g_monMsg) {
        g_monMsg = RegisterWindowMessageA("SH4Refined.MonitorList");
        if (!g_monMsg) return;
        g_monPollT = now;
    }
    if (MwHintDue(now, (unsigned long)g_monHintT, g_monHint)) {
        const LONG kind = InterlockedExchange(&g_monHint, 0);
        if (kind == 2) why = g_monHintWhy;  // WM_DISPLAYCHANGE: read it
        else g_monPollT = now - MW_POLL_MS;  // WM_DEVICECHANGE: the signature now
    }
    if (MwPollDue(now, g_monPollT)) {
        static MonEntry s_l[MON_MAX];  // (this thread only)
        MonEnumCtx c;
        g_monPollT = now;
        c.list = s_l;
        c.n = 0;
        EnumDisplayMonitors(NULL, NULL, MonEnumProc, (LPARAM)&c);
        if (c.n > 0 && (LONG)MwSigOf(s_l, c.n) != g_monSig && !why) why = "a check: the monitors' names or places changed";
    }
    if (why && !InterlockedExchange(&g_monPosted, 1)) {
        g_monPostWhy = why;
        if (!PostMessageA(g_hwnd, g_monMsg, 0, 0)) InterlockedExchange(&g_monPosted, 0);
    }
}
