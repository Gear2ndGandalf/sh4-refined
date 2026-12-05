// v3.73 P3 (unit U2): the pack rows of Gameplay > Your Content (CONTRACT_P3P4.md section 3, interface v373_iface.h 2.2).
// Included by sh4windowmod.c after custom.inc and cheats.inc (before modrows.inc, look.inc, layout.inc). Pure rules: packs_sim.h
// (U1; test\packs_sim_test.c). The pack table (g_cuPacks) is made by custom.inc's CuScan and swapped with the lists under
// g_cuLock; everything here reads it under that lock and never holds the lock across file I/O.
// - PkBindPage(39 / 40): slots 0 .. 4 + 5 (Reload Now) / 6 .. 15 bound to the table's rows (packs 0 .. 14); the slot's key is
//   the pack's folder name. Every input looks the key up in the CURRENT table again (case ignored).
// - The switch: CU_PACK_SWITCH (packs_sim.h) picks the write path: (b) the "-Name" line of custom\load_order.txt (temp +
//   MoveFileExW replace, never through a link), (a) [CustomPacks] <folder>=0|1 in SH4Refined.ini. Both are written; only the
//   chosen one is compiled. After a write the row shows the new state at once and the rescan is asked (g_cuRescanAsk = 2).
// - Snapshot / changed / discard: the Options' open / the exit question / No (modrows.inc MrSnapshot / MrChanged / MrDiscard).
// All of it runs on the game thread (the Options' page, WartFrameEnd's rescan).

static char g_pkSnapName[CU_PACKROW_MAX][CU_NAME_MAX];  // PkSnapshot: each listed pack's folder name and whether the user has it off
static int g_pkSnapOff[CU_PACKROW_MAX], g_pkSnapN;
static char g_pkSw[128][CU_NAME_MAX];                   // the packs switched since the snapshot, in order (PkDiscard goes back through them)
static int g_pkSwN, g_pkInDiscard;
static int g_pkReloadAsked;                             // Reload Now was pressed: the next rescan puts "Read again: N packs, M on." on its line
static char g_pkGone[16];                               // a slot whose pack is gone (logged once)

static int PkIsOn(int state) { return state == CU_PS_ON || state == CU_PS_ON_INI; }
static int PkUserOff(int state) { return state == CU_PS_OFF_ORDER || state == CU_PS_OFF_INI; }

static CuPackRow *PkFind(const char *folder)  // the caller holds g_cuLock; case ignored (CM: the folder name is the identity)
{
    int i;
    for (i = 0; i < g_cuPacks.n; ++i)
        if (!CuStrICmp(g_cuPacks.r[i].folder, folder)) return &g_cuPacks.r[i];
    return NULL;
}
static int PkSnapOffOf(const char *folder)  // the snapshot's value for a pack, -1 = not in it
{
    int i;
    for (i = 0; i < g_pkSnapN; ++i)
        if (!CuStrICmp(g_pkSnapName[i], folder)) return g_pkSnapOff[i];
    return -1;
}
static int PkRowGrey(const CuPackRow *r)  // 3.2: the input is refused, the line is unchanged
{
    if (!g_cuEnabled || r->state == CU_PS_OFF_FOLDER || r->state == CU_PS_OFF_TOOMANY) return 1;
#if CU_PACK_SWITCH == CU_SWITCH_INI
    if (!CuIniKeyOk(r->folder)) return 1;  // (a): a folder name that cannot be an ini key
#endif
    return 0;
}
static int PkRowYellow(const CuPackRow *r)  // state != the snapshot's
{
    const int s = PkSnapOffOf(r->folder);
    return s >= 0 && s != PkUserOff(r->state);
}
static void PkLineOf(const CuPackRow *r, char *line, size_t cap)  // cap >= 53
{
    if (!g_cuEnabled) strcpy_s(line, cap, PK_W_NEEDS_CONTENT);
    else CuPackLine(&r->info, r->state, r->files, r->conflicts, line, cap);
}
// Bind slot k to a table row (the caller holds g_cuLock): value / grey / yellow / key / index and both texts.
static void PkFillSlot(int k, const CuPackRow *r, int idx)
{
    char lab[24], line[64];
    CuPackLabel(&r->info, r->folder, lab, sizeof lab);
    PkLineOf(r, line, sizeof line);
    g_dy[k].shown = 1;
    g_dy[k].index = idx;
    strcpy_s(g_dy[k].key, sizeof g_dy[k].key, r->folder);
    g_dy[k].value = PkIsOn(r->state);
    g_dy[k].grey = PkRowGrey(r);
    g_dy[k].yellow = PkRowYellow(r);
    DyPackValIds(k, r->state == CU_PS_OFF_FOLDER);
    DySetText(k, lab, line);
    g_pkGone[k] = 0;
}
static void PkHideSlot(int k)
{
    DyHideSlots(k, k);
    g_dy[k].value = 0;
    DyPackValIds(k, 0);
    g_pkGone[k] = 0;
}
static void PkGoneSlot(int k)  // the pack is not in the list now
{
    g_dy[k].grey = 1;
    g_dy[k].yellow = 0;
    DySetLine(k, "This pack is gone: open the page again.");
    if (!g_pkGone[k]) {
        g_pkGone[k] = 1;
        Log("custom: the pack \"%s\" is not in the list any more (a rescan): its row is grey until the page is opened again", g_dy[k].key);
    }
}
static void PkFillReload(void)  // slot 5
{
    g_dy[5].shown = 1;
    g_dy[5].index = -1;
    g_dy[5].key[0] = 0;
    g_dy[5].value = 0;
    g_dy[5].yellow = 0;
    g_dy[5].grey = !g_cuEnabled;
    DySetText(5, PK_W_RELOAD_LABEL, g_cuEnabled ? PK_W_RELOAD_LINE : PK_W_NEEDS_CONTENT);
}

// ---------------------------------------------------------------- the interface (v373_iface.h)
static void PkBindPage(int lp)  // 39: slots 0 .. 5 (packs 0 .. 4, Reload Now); 40: slots 6 .. 15 (packs 5 .. 14)
{
    int k, lo, hi, first;
    if (lp != 39 && lp != 40) return;
    lo = lp == 39 ? 0 : 6, hi = lp == 39 ? 4 : 15, first = lp == 39 ? 0 : 5;
    EnterCriticalSection(&g_cuLock);
    for (k = lo; k <= hi; ++k) {
        const int idx = first + k - lo;
        if (idx < g_cuPacks.n && idx < 15) PkFillSlot(k, &g_cuPacks.r[idx], idx);
        else PkHideSlot(k);
    }
    LeaveCriticalSection(&g_cuLock);
    if (lp == 39) PkFillReload();
}
static int PkShownMore(void)  // 1 = page 40 has rows
{
    int n;
    EnterCriticalSection(&g_cuLock);
    n = g_cuPacks.n;
    LeaveCriticalSection(&g_cuLock);
    return n > 5;
}

// ---------------------------------------------------------------- the write paths (3.3)
#if CU_PACK_SWITCH == CU_SWITCH_ORDER
// v3.73 fix round: a pack without a line gets "-Name" appended when switched off. Switched on again (by hand or by the
// Options' No) the appended line is taken away whole while it is still the file's end, so the pack goes back to "no line"
// (A..Z after the listed ones) and not to a plain "Name" line, which would place it by the file.
static struct { char name[CU_NAME_MAX]; char tail[CU_NAME_MAX + 4]; DWORD len; } g_pkApp[16];
static int PkAppFind(const char *folder)
{
    int i;
    for (i = 0; i < 16; ++i)
        if (g_pkApp[i].len && !CuStrICmp(g_pkApp[i].name, folder)) return i;
    return -1;
}
// (b): custom\load_order.txt. 1 = written, 2 = the file already said it (nothing written), 0 = failed (*line / why / *err say how).
static int PkWrite(const char *folder, int on, int orderOff, int *iniAfter, const char **line, char *why, size_t whyCap, DWORD *err)
{
    static char in[65536], out[65536];  // (the game thread only)
    char path[MAX_PATH], tmp[MAX_PATH];
    WCHAR wp[MAX_PATH], wt[MAX_PATH];
    DWORD da, fa, ta, len = 0, wrote = 0;
    size_t outLen = 0;
    int rr, fl, ok, app, dropped = 0;
    HANDLE h;
    (void)orderOff;
    *iniAfter = -1;
    *line = PK_W_FAIL_ORDER;
    *err = 0;
    why[0] = 0;
    if (!CuJoin(path, sizeof path, g_cuDir, "load_order.txt") || !CuJoin(tmp, sizeof tmp, g_cuDir, "load_order.sh4rtmp")) {
        strcpy_s(why, whyCap, "the path is too long");
        return 0;
    }
    da = U8GetAttr(g_cuDir);
    if (da == INVALID_FILE_ATTRIBUTES || !(da & FILE_ATTRIBUTE_DIRECTORY)) {
        *err = GetLastError();
        strcpy_s(why, whyCap, "the custom folder is missing");
        return 0;
    }
    if (da & FILE_ATTRIBUTE_REPARSE_POINT) {
        strcpy_s(why, whyCap, "the custom folder is a link");
        *line = PK_W_LINK;
        return 0;
    }
    fa = U8GetAttr(path);
    if (fa != INVALID_FILE_ATTRIBUTES) {
        if (fa & FILE_ATTRIBUTE_REPARSE_POINT) {
            strcpy_s(why, whyCap, "load_order.txt is a link");
            *line = PK_W_LINK;
            return 0;
        }
        if (fa & FILE_ATTRIBUTE_DIRECTORY) {
            strcpy_s(why, whyCap, "load_order.txt is a folder");
            return 0;
        }
    }
    ta = U8GetAttr(tmp);
    if (ta != INVALID_FILE_ATTRIBUTES && (ta & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY))) {
        strcpy_s(why, whyCap, "load_order.sh4rtmp is in the way");
        return 0;
    }
    rr = CuReadRaw(path, in, 65536, &len);
    if (rr == -1) {
        strcpy_s(why, whyCap, "load_order.txt is too large");
        *line = PK_W_TOOBIG;
        return 0;
    }
    if (rr == -2) {
        *err = GetLastError();
        strcpy_s(why, whyCap, "could not read load_order.txt");
        return 0;
    }
    app = PkAppFind(folder);
    if (on && rr == 1 && app >= 0 && len >= g_pkApp[app].len && !memcmp(in + len - g_pkApp[app].len, g_pkApp[app].tail, g_pkApp[app].len)) {
        outLen = len - g_pkApp[app].len;  // our appended "-Name" line is still the end: take it away whole
        memcpy(out, in, outLen);
        fl = CU_FLIP_WRITE, dropped = 1;
    } else
        fl = CuOrderFlip(rr == 1 ? in : NULL, rr == 1 ? len : 0, folder, on, out, 65535, &outLen);
    if (fl == CU_FLIP_SAME) return 2;
    if (fl == CU_FLIP_FULL) {
        strcpy_s(why, whyCap, "load_order.txt is full (64 names)");
        *line = PK_W_FULL;
        return 0;
    }
    if (fl == CU_FLIP_BIG) {
        strcpy_s(why, whyCap, "the result would be too large");
        *line = PK_W_TOOBIG;
        return 0;
    }
    if (fl != CU_FLIP_WRITE) {
        strcpy_s(why, whyCap, "load_order.txt has a NUL byte or the name is not usable");
        return 0;
    }
    h = U8CreateFile(tmp, GENERIC_WRITE, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL);
    if (h == INVALID_HANDLE_VALUE) {
        *err = GetLastError();
        strcpy_s(why, whyCap, "could not create load_order.sh4rtmp");
        return 0;
    }
    ok = WriteFile(h, out, (DWORD)outLen, &wrote, NULL) && wrote == (DWORD)outLen && FlushFileBuffers(h);
    if (!ok) *err = GetLastError(), strcpy_s(why, whyCap, "could not write load_order.sh4rtmp");
    CloseHandle(h);
    if (ok) {
        if (!U8W(tmp, wt, MAX_PATH) || !U8W(path, wp, MAX_PATH)) *err = ERROR_BAD_PATHNAME, ok = 0;
        else if (!MoveFileExW(wt, wp, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) *err = GetLastError(), ok = 0;
        if (!ok) strcpy_s(why, whyCap, "could not replace load_order.txt");
    }
    if (!ok) {
        if (U8W(tmp, wt, MAX_PATH)) DeleteFileW(wt);
        return 0;
    }
    if (app >= 0) g_pkApp[app].len = 0;  // the note is used up (or the user moved the line: the plain flip ran)
    if (!on && !dropped && outLen > (size_t)len + 1) {  // an append, not a '-' put before an existing line
        const size_t nl = strlen(folder), tl = 1 + nl + (outLen >= 2 && out[outLen - 2] == '' ? 2 : 1);
        int i;
        for (i = 0; i < 16 && g_pkApp[i].len; ++i) {}
        if (i < 16 && tl <= sizeof g_pkApp[i].tail && tl <= outLen && out[outLen - tl] == '-') {
            strcpy_s(g_pkApp[i].name, CU_NAME_MAX, folder);
            memcpy(g_pkApp[i].tail, out + outLen - tl, tl);
            g_pkApp[i].len = (DWORD)tl;
        }
    }
    return 1;
}
#define PK_WRITE_NAME "load_order.txt"
#define PK_WRITE_UNCHANGED "load_order.txt is unchanged"
#else
// (a): [CustomPacks] <folder>=0|1 in SH4Refined.ini (rule 2: when the files already say it, the key is deleted).
static int PkWrite(const char *folder, int on, int orderOff, int *iniAfter, const char **line, char *why, size_t whyCap, DWORD *err)
{
    int act, wv = 0;
    *iniAfter = -1;
    *line = PK_W_FAIL_INI;
    *err = 0;
    why[0] = 0;
    if (g_iniFallback) {
        strcpy_s(why, whyCap, "SH4Refined.ini is not writable");
        return 0;
    }
    if (!CuIniKeyOk(folder)) {
        strcpy_s(why, whyCap, "the folder name cannot be an ini key");
        return 0;
    }
    act = CuIniKeyFor(0, orderOff, on, &wv);
    if (act == CU_KEY_REFUSE) {
        strcpy_s(why, whyCap, "this pack is never switched");
        return 0;
    }
    SetLastError(0);
    if (!WritePrivateProfileStringA("CustomPacks", folder, act == CU_KEY_DELETE ? NULL : wv ? "1" : "0", g_iniPath)) {
        *err = GetLastError();
        strcpy_s(why, whyCap, "could not write the key");
        return 0;
    }
    *iniAfter = act == CU_KEY_DELETE ? -1 : wv;
    return 1;
}
#define PK_WRITE_NAME "[CustomPacks]"
#define PK_WRITE_UNCHANGED "SH4Refined.ini is unchanged"
#endif

// Switch one pack (a slot's input, or PkDiscard with slot -1): the key is looked up again in the current table. 1 = the pack is as asked.
static int PkSwitch(int slot, const char *folder, int want, const char *from)
{
    CuPackRow cur;
    int found, rc, iniAfter = -1;
    char why[96], line[64];
    const char *fail = NULL;
    DWORD err = 0;
    want = want != 0;
    EnterCriticalSection(&g_cuLock);
    {
        const CuPackRow *r = PkFind(folder);
        found = r != NULL;
        if (r) cur = *r;
    }
    LeaveCriticalSection(&g_cuLock);
    if (!found) {
        if (slot >= 0) PkGoneSlot(slot);
        else Log("custom: the pack \"%s\" is not in the list any more: not switched back", folder);
        return 0;
    }
    if (PkRowGrey(&cur) && !(g_pkInDiscard && !g_cuEnabled && cur.state != CU_PS_OFF_FOLDER && cur.state != CU_PS_OFF_TOOMANY))
        return 0;  // the input is refused, the line is unchanged  (v3.73 LIVE FIX: No at the exit still goes back with Your Content off)
    if (PkIsOn(cur.state) == want) return 1;
    rc = PkWrite(cur.folder, want, cur.orderOff, &iniAfter, &fail, why, sizeof why, &err);
    if (!rc) {
        Log("custom: could not switch the pack \"%s\" (%s, error %lu): %s", cur.folder, why, (unsigned long)err, PK_WRITE_UNCHANGED);
        if (slot >= 0) DySetLine(slot, fail);
        return 0;
    }
    EnterCriticalSection(&g_cuLock);  // the row shows the new state at once (re-derived from what was written)
    {
        CuPackRow *r = PkFind(folder);
        if (r) {
#if CU_PACK_SWITCH == CU_SWITCH_ORDER
            r->orderOff = !want;
            r->state = CuPackState(0, 0, r->orderOff, -1);
#else
            r->state = CuPackState(0, 0, r->orderOff, iniAfter);
#endif
            cur = *r;
        }
    }
    LeaveCriticalSection(&g_cuLock);
    if (rc == 1) {
        if (!g_pkInDiscard && PkSnapOffOf(cur.folder) < 0 && g_pkSnapN < CU_PACKROW_MAX) {
            // v3.73 LIVE FIX: a pack that was not listed when Options opened (Your Content was off then, or Reload Now found
            // it): its state before this first switch is its snapshot, so the row turns yellow, the exit asks and No goes back
            strcpy_s(g_pkSnapName[g_pkSnapN], CU_NAME_MAX, cur.folder);
            g_pkSnapOff[g_pkSnapN++] = want;  // (switched on now = the user had it off; switched off now = it was on)
        }
        if (!g_pkInDiscard && g_pkSwN < 128) strcpy_s(g_pkSw[g_pkSwN++], CU_NAME_MAX, cur.folder);
        if (g_cuInitDone) InterlockedExchange(&g_cuRescanAsk, 2);
        Log("custom: the pack \"%s\" switched %s in %s (%s); read again at the next frame", cur.folder, want ? "on" : "off", from, PK_WRITE_NAME);
    }
    if (slot >= 0) {
        g_dy[slot].value = PkIsOn(cur.state);
        g_dy[slot].yellow = PkRowYellow(&cur);
        PkLineOf(&cur, line, sizeof line);
        DySetLine(slot, line);
    }
    return 1;
}

static int PkRowInput(int slot)  // dynrows.inc DyRowInput, on every input of a pack row
{
    char folder[DY_KEY_MAX];
    int v;
    if ((unsigned)slot > 15 || slot == 5 || !g_dy[slot].shown || g_dy[slot].grey || !g_dy[slot].key[0]) return 0;
    v = StepValue(g_dy[slot].value, 2);
    if (v < 0) return 0;
    strcpy_s(folder, sizeof folder, g_dy[slot].key);
    PkSwitch(slot, folder, v, "Options");
    return 0;
}

static int PkReloadInput(int slot)  // a confirmed press only (the engine checked the click and played the sound)
{
    if (slot != 5 || !g_cuEnabled || !g_cuInitDone) return 0;
    InterlockedExchange(&g_cuRescanAsk, 2);
    g_pkReloadAsked = 1;
    DySetLine(5, PK_W_RELOAD_BUSY);
    Log("custom: Reload Now in Options: SH4Refined\\custom\\ is read again at the next frame");
    return 0;
}

// The bound slots' value / grey / line by key (never a row count); a pack no longer in the list greys its row.
static void PkRefreshSlots(void)
{
    int k;
    EnterCriticalSection(&g_cuLock);
    for (k = 0; k < 16; ++k) {
        const CuPackRow *r;
        if (k == 5 || !g_dy[k].shown || !g_dy[k].key[0]) continue;
        r = PkFind(g_dy[k].key);
        if (r) PkFillSlot(k, r, (int)(r - g_cuPacks.r));
        else PkGoneSlot(k);
    }
    LeaveCriticalSection(&g_cuLock);
}
static void PkRebindShown(void)  // the end of CuInit / CuRescanNow
{
    int i, on = 0, n;
    char line[64];
    EnterCriticalSection(&g_cuLock);
    n = g_cuPacks.n;
    for (i = 0; i < n; ++i) on += PkIsOn(g_cuPacks.r[i].state);
    LeaveCriticalSection(&g_cuLock);
    if (n > 15) Log("custom: %d packs listed, 15 shown in Options (the rest in Content Manager)", n);
    PkRefreshSlots();
    if (g_dy[5].shown) {
        g_dy[5].grey = !g_cuEnabled;
        if (!g_cuEnabled) DySetLine(5, PK_W_NEEDS_CONTENT);
        else if (g_pkReloadAsked) sprintf_s(line, sizeof line, PK_W_RELOAD_DONE_FMT, n, on), DySetLine(5, line);
    }
    g_pkReloadAsked = 0;
}

// ---------------------------------------------------------------- snapshot / changed / discard (3.3 last bullets)
static void PkSnapshot(void)  // the Options' open
{
    int i;
    EnterCriticalSection(&g_cuLock);
    g_pkSnapN = g_cuPacks.n;
    for (i = 0; i < g_cuPacks.n; ++i) {
        strcpy_s(g_pkSnapName[i], CU_NAME_MAX, g_cuPacks.r[i].folder);
        g_pkSnapOff[i] = PkUserOff(g_cuPacks.r[i].state);
    }
    LeaveCriticalSection(&g_cuLock);
    g_pkSwN = 0;
}
static int PkChanged(void)
{
    int i, ch = 0;
    EnterCriticalSection(&g_cuLock);
    for (i = 0; i < g_cuPacks.n && !ch; ++i) {
        const int s = PkSnapOffOf(g_cuPacks.r[i].folder);
        if (s >= 0 && s != PkUserOff(g_cuPacks.r[i].state)) ch = 1;
    }
    LeaveCriticalSection(&g_cuLock);
    return ch;
}
static void PkBack(const char *name)  // one pack back to its snapshot state, through the same write path
{
    char nm[CU_NAME_MAX];
    const int s = PkSnapOffOf(name);
    strcpy_s(nm, sizeof nm, name);
    if (s >= 0) PkSwitch(-1, nm, !s, "Options: No");
}
static void PkDiscard(void)  // the Options' No: every pack switched since the snapshot goes back, in reverse order
{
    int i;
    const int n = g_pkSwN;
    g_pkInDiscard = 1;
    for (i = n - 1; i >= 0; --i) PkBack(g_pkSw[i]);
    for (i = 0; i < g_pkSnapN; ++i) PkBack(g_pkSnapName[i]);  // (a list that overflowed 128: whatever still differs)
    g_pkInDiscard = 0;
    g_pkSwN = 0;
    PkRefreshSlots();
}
