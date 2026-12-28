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

// ================================================================ v3.74 PACKS374: Gameplay > Custom Content (staging/v374/PACKS374_SPEC.md)
// The v3.73 pack rows (one On / Off switch per pack, written to load_order.txt), More Packs, Reload Now and the [CustomPacks]
// write path are gone: the game never writes load_order.txt any more (A6). Page 39 holds two dynamic slots:
// - slot 0 Packs: Off / each offered pack (CuPackRow.offer order: load_order.txt, no "-Name", the unlisted A..Z). Left / Right
//   (and Enter: forward) sets [Content] Pack at once (custom.inc g_cuActive; the ini written now, put back by No at the exit),
//   puts back / applies the packs' settings.ini (presets.inc PsPackSync) and asks the re-read (what Reload Now did).
// - slot 1 Cheats: drawn blue as a folder (layout.inc OlBlue); Enter / a click opens page 43 bound to the active pack (CpOpen);
//   grey with a reason when Packs is Off or the pack lists no cheat.
#define PK_W_PACKS_LABEL "Packs"
#define PK_W_PACKS_LINE "The pack in use: only its files and cheats load."
#define PK_W_PACKS_OFF "Off: no custom files or cheats load."
#define PK_W_PACKS_SOFT "Loose files load too until a pack is chosen."
#define PK_W_CHF_LABEL "Cheats"
#define PK_W_CHF_LINE "The cheats of the pack in use."
#define PK_W_CHF_OFF "Choose a pack first."
#define PK_W_CHF_NONE "This pack lists no cheats."
#define PK_W_OFF "Off"
#define PK_OFFER_MAX 32
static char g_pkSnapActive[CU_NAME_MAX];  // PkSnapshot: the active pack and whether the key existed at the Options' open
static int g_pkSnapKeySet, g_pkSnapTaken;

static CuPackRow *PkFind(const char *folder)  // the caller holds g_cuLock; case ignored (CM: the folder name is the identity)
{
    int i;
    for (i = 0; i < g_cuPacks.n; ++i)
        if (!CuStrICmp(g_cuPacks.r[i].folder, folder)) return &g_cuPacks.r[i];
    return NULL;
}
static void PkPacksName(const char *folder, char *out, size_t cap)  // the value: pack.ini name=, else the folder
{
    out[0] = 0;
    if (!folder[0]) {
        strcpy_s(out, cap, PK_W_OFF);
        return;
    }
    EnterCriticalSection(&g_cuLock);
    {
        const CuPackRow *r = PkFind(folder);
        strcpy_s(out, cap, r && r->info.name[0] ? r->info.name : folder);
    }
    LeaveCriticalSection(&g_cuLock);
}
static int PkChanged(void)
{
    return g_pkSnapTaken && g_snapOn && (g_cuPackKeySet != g_pkSnapKeySet || CuStrICmp(g_cuActive, g_pkSnapActive) != 0);
}
static void PkPacksFill(void)  // slots 0 and 1 from the state now (texts only: both rows are always shown)
{
    char nm[CU_NAME_MAX + 8];
    const int has = g_cuActive[0] && CpHasCheats(g_cuActive);
    PkPacksName(g_cuActive, nm, sizeof nm);
    DySetPacksValue(nm);
    g_dy[0].shown = 1, g_dy[0].value = 0, g_dy[0].grey = 0, g_dy[0].yellow = PkChanged(), g_dy[0].index = 0;
    strcpy_s(g_dy[0].key, sizeof g_dy[0].key, "packs");
    DySetText(0, PK_W_PACKS_LABEL, !g_cuPackKeySet ? PK_W_PACKS_SOFT : g_cuActive[0] ? PK_W_PACKS_LINE : PK_W_PACKS_OFF);
    g_dy[1].shown = 1, g_dy[1].value = 0, g_dy[1].grey = !has, g_dy[1].yellow = 0, g_dy[1].index = 1;
    strcpy_s(g_dy[1].key, sizeof g_dy[1].key, "cheats");
    DySetText(1, PK_W_CHF_LABEL, has ? PK_W_CHF_LINE : g_cuActive[0] ? PK_W_CHF_NONE : PK_W_CHF_OFF);
}

// the active pack set now (the row, or No at the exit): the ini, the settings, the re-read. keySet 0 = the key removed (A2).
static void PkPacksApply(const char *folder, int keySet, const char *from)
{
    char old[CU_NAME_MAX];
    BOOL ok = FALSE;
    strcpy_s(old, sizeof old, g_cuActive);
    strcpy_s(g_cuActive, sizeof g_cuActive, folder);
    g_cuPackKeySet = keySet;
    if (!g_iniFallback) ok = WritePrivateProfileStringA("Content", "Pack", keySet ? folder : NULL, g_iniPath);
    g_cuActiveRow = !ok;  // not saved: the choice stands for this session (CuReadIni keeps it)
    if (!ok)
        Log("custom: could not %s [Content] Pack in SH4Refined.ini (error %lu): the choice holds until the game closes", keySet ? "write" : "remove",
            (unsigned long)GetLastError());
    Log("custom: Packs: %s%s%s -> %s%s%s (%s)%s; read again at the next frame", old[0] ? "\"" : "", old[0] ? old : "Off", old[0] ? "\"" : "",
        folder[0] ? "\"" : "", folder[0] ? folder : "Off", folder[0] ? "\"" : "", from, keySet ? "" : ": [Content] Pack removed (the v3.73 rule again)");
    PsPackSync(from);
    if (g_cuInitDone) InterlockedExchange(&g_cuRescanAsk, 2);
    PkPacksFill();
}

// ---------------------------------------------------------------- the interface (v373_iface.h)
static void PkBindPage(int lp)  // 39: slots 0 (Packs) and 1 (Cheats); the other first-run slots stay hidden
{
    if (lp != LP_YCONTENT) return;
    DyHideSlots(2, PEO_S0 - 1);  // v3.97.0 OPTIONS: was DY_N0 - 1 (22 .. 34 are Playable Eileen's)
    PkPacksFill();
}
static int PkShownMore(void) { return 0; }  // page 40 is unused (v3.74 PACKS374)
static int PkPacksInput(int slot)  // dynrows.inc DyRowInput, every input of the Packs row: Left / Right (Enter: forward)
{
    static char list[PK_OFFER_MAX][CU_NAME_MAX];
    char target[CU_NAME_MAX];
    int n = 0, i, j, cur = 0, step;
    if (slot != 0 || !g_cuInitDone) return 0;
    step = StepValue(1, 3);  // 0 = left, 2 = right (plays the value-changed sound)
    if (step < 0) return 0;
    EnterCriticalSection(&g_cuLock);
    for (j = 0; j < PK_OFFER_MAX; ++j)  // the offered packs in their cycle order
        for (i = 0; i < g_cuPacks.n; ++i)
            if (g_cuPacks.r[i].offer == j) {
                strcpy_s(list[n++], CU_NAME_MAX, g_cuPacks.r[i].folder);
                break;
            }
    LeaveCriticalSection(&g_cuLock);
    if (g_cuActive[0])
        for (i = 0; i < n; ++i)
            if (!CuStrICmp(list[i], g_cuActive)) cur = i + 1;
    cur = PkStepIndex(n, cur, step);  // 0 = Off, 1 .. n = the packs; v3.75 A2-08: -1 with none offered = change nothing
    if (cur < 0) return 0;
    strcpy_s(target, sizeof target, cur ? list[cur - 1] : "");
    if (g_cuPackKeySet && !CuStrICmp(target, g_cuActive)) return 0;
    PkPacksApply(target, 1, "Options");
    return 0;
}
static int PkCheatsInput(int slot)  // the Cheats row: Enter or a click on it (FcClickOk) opens page 43 for the active pack
{
    if (slot != 1 || g_dy[1].grey || !g_cuActive[0] || !g_subScreenOn || !FcClickOk()) return 0;
    return CpOpen(LP_YC_PACK, 1, g_cuActive);
}
static void PkRebindShown(void)  // the end of CuInit / CuRescanNow
{
    if (!g_olOn) return;
    PkPacksFill();
    CpRefresh();
}
static void PkSnapshot(void)  // the Options' open
{
    strcpy_s(g_pkSnapActive, sizeof g_pkSnapActive, g_cuActive);
    g_pkSnapKeySet = g_cuPackKeySet, g_pkSnapTaken = 1;
}
static void PkDiscard(void)  // the Options' No: the pack (and its settings) of the Options' open again
{
    if (!PkChanged()) return;
    PkPacksApply(g_pkSnapActive, g_pkSnapKeySet, "Options: No at the exit");
}

// ================================================================ v3.74 MENU374B: a pack's page with its cheats (pages 43 / 44)
// NOTES_MENU374.md Part C item 2 (BRIEF_MENU374B.md unit 1). A pack row (slots 0 .. 4 on page 39, 6 .. 15 on page 40) and Your
// Cheats are combo-shaped: Enter or a click on the label opens the pack's page when its cheats\cheats.ini lists a cheat (page 43
// from page 39, 44 from page 40; Your Cheats: page 43 bound to "your own files", custom\cheats\cheats.ini); a pack with no cheat
// opens nothing (Enter switches it as before). The page: the pack's switch (slot 35, PkSwitch's path; left out for your own
// files), up to 9 cheats as On / Off rows (36 .. 44: label = label=, line = desc=), Back; its title's leaf is slot 35's label (the
// pack's name, or "Your Cheats"). Past 9 cheats the 9th place is the grey row "N more: switch them in Content Manager.". The file
// is read directly at each opening (CheParse into g_cpT), not g_cheT, so a pack that is off still lists its cheats (grey). A
// cheat row is grey (input refused, the value as stored, the reason in its line) while Your Content is Off, Your Cheats is Off,
// its pack is off, or the validator refused it (its CheReason; a clash with another layer is not seen here: one file).
// A switch rewrites only the cheat's on= value (cheats_sim.h CheSetOnText) through a temp file + MoveFileExW replace, never
// through a link, never a read-only file (as PkWrite's load_order.txt), then asks the rescan (the cheats are read again at the
// frame end). The Options' exit question counts the switched cheats; No puts each on= back (CpDiscard). Game thread only.
#define CP_SW 35  // the pack's switch
#define CP_C0 36  // the cheats: 36 .. 44
#define CP_ROWS 9
#define CP_SW_MAX 64  // the cheats one Options visit can switch (No puts them back)
#define CP_W_NEEDS_CHEATS "Needs Your Cheats on."
#define CP_W_PACK_OFF "This pack is no longer in use."
#define CP_W_MORE_WORDS "N more: switch them in Content Manager."
#define CP_W_MORE_FMT "%d more: switch them in Content Manager."
#define CP_W_MORE_LABEL_FMT "%d more cheats"
#define CP_W_FAIL "Could not write cheats.ini: see the log."
#define CP_W_LINK "cheats.ini is a link or read-only: not written."
#define CP_W_GONE "This cheat is gone: open the page again."
#define CP_W_FULL "Too many cheats switched: leave Options first."
#define CP_W_NODESC "On or Off: its on= line in cheats.ini."
#define CP_W_OWN_LABEL "Your Cheats"
typedef char CpSlotsFit[CP_SW + 1 == CP_C0 && CP_C0 + CP_ROWS == DY_N && CP_SW == DY_N0 && CHE_NAME_MAX <= DY_KEY_MAX &&
                        sizeof CP_W_MORE_FMT - 1 <= 52 + 1 && sizeof CP_W_LINK - 1 <= 52 && sizeof CP_W_FULL - 1 <= 52 ? 1 : -1];
static int g_cpReqLp = -1, g_cpReqFrom = -2;  // the opening asked (CpOpen): the page and its opener's slot (-1 = Your Cheats)
static char g_cpReqKey[CU_NAME_MAX];          // the pack's folder ("" = your own files)
static int g_cpLp = -1;                       // the page bound now (-1 = none)
static char g_cpKey[CU_NAME_MAX];
static char g_cpBase[MAX_PATH], g_cpDir[MAX_PATH], g_cpIni[MAX_PATH];
static CheCheat g_cpT[CHE_PER_FILE];
static int g_cpN, g_cpMore;
static char g_cpName[CU_NAME_MAX + 8];  // v3.74 PACKS374
typedef struct { char folder[CU_NAME_MAX]; char name[CHE_NAME_MAX]; int was, now; } CpSw;
static CpSw g_cpSw[CP_SW_MAX];  // the cheats switched since the Options opened (by layer folder and name)
static int g_cpSwN;

static const char *CpWho(const char *folder) { return folder[0] ? folder : "your own files"; }
// custom\cheats\ (folder "") or custom\<folder>\cheats\: the layer folder, the cheats folder, cheats.ini
static int CpPaths(const char *folder, char *base, char *dir, char *ini)
{
    if (!g_cuDir[0]) return 0;
    if (!folder[0]) strcpy_s(base, MAX_PATH, g_cuDir);
    else if (!CuJoin(base, MAX_PATH, g_cuDir, folder)) return 0;
    return CuJoin(dir, MAX_PATH, base, "cheats") && CuJoin(ini, MAX_PATH, dir, "cheats.ini");
}
// one cheats.ini read and parsed: the cheats listed (refused ones too); *more = those past 64 (CheParse's dropped)
static int CpLoad(const char *folder, CheCheat *t, int *more)
{
    static char text[CHE_FILE_MAX + 8];
    char base[MAX_PATH], dir[MAX_PATH], ini[MAX_PATH];
    DWORD got = 0;
    int n = 0, dropped = 0;
    *more = 0;
    if (!CpPaths(folder, base, dir, ini) || CheReadFile(ini, text, CHE_FILE_MAX, &got) != 1) return 0;
    CheParse(text, got, 0, t, &n, CHE_PER_FILE, g_cheRg, g_cheRgN, &dropped);
    *more = dropped;
    return n;
}
static int CpHasCheats(const char *folder)
{
    static CheCheat t[CHE_PER_FILE];
    int more;
    return CpLoad(folder, t, &more) > 0;
}
static int CpSwFind(const char *folder, const char *name)
{
    int i;
    for (i = 0; i < g_cpSwN; ++i)
        if (!CuStrICmp(g_cpSw[i].folder, folder) && CheEqI(g_cpSw[i].name, name)) return i;
    return -1;
}
static const char *CpGreyWhy(const CheCheat *c)  // NULL = the row is live
{
    if (CuStrICmp(g_cpKey, g_cuActive)) return CP_W_PACK_OFF;  // v3.74 PACKS374: the pack is no longer the one in use
    if (c->status != CHE_OK) return CheReason(c->status);
    return NULL;
}
static void CpFillOne(int k, int j)  // slot k from cheat j of g_cpT
{
    const CheCheat *c = &g_cpT[j];
    const char *why = CpGreyWhy(c);
    const int s = CpSwFind(g_cpKey, c->name);
    g_dy[k].shown = 1;
    g_dy[k].index = j;
    strcpy_s(g_dy[k].key, sizeof g_dy[k].key, c->name);
    g_dy[k].value = c->on != 0;
    g_dy[k].grey = why != NULL;
    g_dy[k].yellow = s >= 0 && g_cpSw[s].was != (c->on != 0);
    DyPackValIds(k, 0);
    DySetText(k, c->label[0] ? c->label : c->name, why ? why : c->desc[0] ? c->desc : CP_W_NODESC);
}
static void CpFillCheats(void)
{
    int j;
    for (j = 0; j < CP_ROWS; ++j) {
        const int k = CP_C0 + j;
        if (j == CP_ROWS - 1 && g_cpN + g_cpMore > CP_ROWS) {  // the 9th place: how many more (a grey row with no value)
            char lab[24], line[64];
            const int more = g_cpN + g_cpMore - (CP_ROWS - 1);
            sprintf_s(lab, sizeof lab, CP_W_MORE_LABEL_FMT, more);
            sprintf_s(line, sizeof line, CP_W_MORE_FMT, more);
            g_dy[k].shown = 1, g_dy[k].grey = 1, g_dy[k].yellow = 0, g_dy[k].value = 0, g_dy[k].index = -1;
            g_dy[k].key[0] = 0;
            DyBlankVal(k);
            DySetText(k, lab, line);
        } else if (j < g_cpN) {
            CpFillOne(k, j);
        } else {
            DyHideSlots(k, k);
            g_dy[k].value = 0;
            DyPackValIds(k, 0);
        }
    }
}

// ---------------------------------------------------------------- the interface (v373_iface.h)
static int CpOpener(int lp) { return g_cpReqLp == lp ? g_cpReqFrom : -2; }
static int CpOpen(int lp, int from, const char *folder)  // the row's input returns this (the fade route's row code)
{
    if (!g_subScreenOn || (lp != LP_YC_PACK && lp != LP_YC_PACK2) || g_lpCount[lp] <= 0) return 0;
    g_cpReqLp = lp, g_cpReqFrom = from;
    strcpy_s(g_cpReqKey, sizeof g_cpReqKey, folder);
    InterlockedExchange(&g_subReq, REQ_OPEN | lp);
    ((Fn1)0x56CC40)(0xA411);  // the stock sub-screen sound (as gameplay.inc GpOpen)
    LogV("custom: Options: the cheats of %s open (page %d, from %s)", CpWho(folder), lp, from < 0 ? "Your Cheats" : "its pack row");
    return SubPageExit();
}
static void CpBindPage(int lp)  // layout.inc OlDyRefill (43 / 44; the page is not on screen)
{
    int k;
    if (lp != LP_YC_PACK && lp != LP_YC_PACK2) return;
    DyHideSlots(CP_SW, DY_N - 1);
    for (k = CP_SW; k < DY_N; ++k) g_dy[k].value = 0, DyPackValIds(k, 0);
    if (g_cpReqLp != lp) {  // nothing asked for this page now: its Back alone (nothing opens it until CpOpen)
        if (g_cpLp == lp) g_cpLp = -1;
        return;
    }
    g_cpLp = lp;
    strcpy_s(g_cpKey, sizeof g_cpKey, g_cpReqKey);
    if (!CpPaths(g_cpKey, g_cpBase, g_cpDir, g_cpIni)) g_cpBase[0] = g_cpDir[0] = g_cpIni[0] = 0;
    g_cpN = CpLoad(g_cpKey, g_cpT, &g_cpMore);
    PkPacksName(g_cpKey, g_cpName, sizeof g_cpName);  // v3.74 PACKS374: the title's leaf (slot 35 is not shown: no switch row)
    DySetText(CP_SW, g_cpName, "");
    g_lpTitle[lp] = (DWORD)(MSG_V73 + DY_LABEL1 + (CP_SW - DY_N0));  // the leaf of "Parent > Page": the pack's name (look.inc LkTitleFor)
    CpFillCheats();
    LogV("custom: Options: page %d bound to the cheats of %s: %d listed%s (%s)", lp, CpWho(g_cpKey), g_cpN + g_cpMore,
         g_cpN + g_cpMore > CP_ROWS ? ", the rest in Content Manager" : "", g_cpIni[0] ? CuRel(g_cpIni) : "no path");
}
// (b) one cheat's on= in its cheats.ini. 1 = written, 2 = the file already said it, 0 = failed (*line / why / *err say how).
static int CpWrite(const char *folder, const char *name, int on, const char **line, char *why, size_t whyCap, DWORD *err)
{
    static char in[CHE_FILE_MAX + 8], out[CHE_FILE_MAX + 8];  // (the game thread only)
    char base[MAX_PATH], dir[MAX_PATH], ini[MAX_PATH], tmp[MAX_PATH];
    WCHAR wp[MAX_PATH], wt[MAX_PATH];
    DWORD ba, da, fa, ta, len = 0, wrote = 0;
    size_t outLen = 0;
    int rr, sr, ok;
    HANDLE h;
    *line = CP_W_FAIL;
    *err = 0;
    why[0] = 0;
    if (!CpPaths(folder, base, dir, ini) || !CuJoin(tmp, sizeof tmp, dir, "cheats.sh4rtmp")) {
        strcpy_s(why, whyCap, "the path is too long");
        return 0;
    }
    ba = U8GetAttr(base), da = U8GetAttr(dir);
    if (ba == INVALID_FILE_ATTRIBUTES || da == INVALID_FILE_ATTRIBUTES || !(da & FILE_ATTRIBUTE_DIRECTORY)) {
        *err = GetLastError();
        strcpy_s(why, whyCap, "the cheats folder is missing");
        return 0;
    }
    if ((ba | da) & FILE_ATTRIBUTE_REPARSE_POINT) {
        strcpy_s(why, whyCap, "the pack folder or its cheats folder is a link");
        *line = CP_W_LINK;
        return 0;
    }
    fa = U8GetAttr(ini);
    if (fa == INVALID_FILE_ATTRIBUTES) {
        *err = GetLastError();
        strcpy_s(why, whyCap, "cheats.ini is missing");
        *line = CP_W_GONE;
        return 0;
    }
    if (fa & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_READONLY)) {
        strcpy_s(why, whyCap, fa & FILE_ATTRIBUTE_REPARSE_POINT ? "cheats.ini is a link" : "cheats.ini is read-only");
        *line = CP_W_LINK;
        return 0;
    }
    if (fa & FILE_ATTRIBUTE_DIRECTORY) {
        strcpy_s(why, whyCap, "cheats.ini is a folder");
        return 0;
    }
    ta = U8GetAttr(tmp);
    if (ta != INVALID_FILE_ATTRIBUTES && (ta & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_READONLY))) {
        strcpy_s(why, whyCap, "cheats.sh4rtmp is in the way");
        return 0;
    }
    rr = CuReadRaw(ini, in, CHE_FILE_MAX + 1, &len);
    if (rr == -1) {
        strcpy_s(why, whyCap, "cheats.ini is over 64 KB");
        return 0;
    }
    if (rr != 1) {
        *err = GetLastError();
        strcpy_s(why, whyCap, "could not read cheats.ini");
        return 0;
    }
    sr = CheSetOnText(in, len, name, on, out, CHE_FILE_MAX, &outLen);
    if (sr == CHE_SET_SAME) return 2;
    if (sr != CHE_SET_WRITE) {
        strcpy_s(why, whyCap, sr == CHE_SET_NONE ? "the cheat is not in cheats.ini any more" : sr == CHE_SET_BIG ? "the result would be over 64 KB"
                                                                                         : "cheats.ini has a NUL byte or the name is not usable");
        if (sr == CHE_SET_NONE) *line = CP_W_GONE;
        return 0;
    }
    h = U8CreateFile(tmp, GENERIC_WRITE, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL);
    if (h == INVALID_HANDLE_VALUE) {
        *err = GetLastError();
        strcpy_s(why, whyCap, "could not create cheats.sh4rtmp");
        return 0;
    }
    ok = WriteFile(h, out, (DWORD)outLen, &wrote, NULL) && wrote == (DWORD)outLen && FlushFileBuffers(h);
    if (!ok) *err = GetLastError(), strcpy_s(why, whyCap, "could not write cheats.sh4rtmp");
    CloseHandle(h);
    if (ok) {
        if (!U8W(tmp, wt, MAX_PATH) || !U8W(ini, wp, MAX_PATH)) *err = ERROR_BAD_PATHNAME, ok = 0;
        else if (!MoveFileExW(wt, wp, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) *err = GetLastError(), ok = 0;
        if (!ok) strcpy_s(why, whyCap, "could not replace cheats.ini");
    }
    if (!ok) {
        if (U8W(tmp, wt, MAX_PATH)) DeleteFileW(wt);
        return 0;
    }
    return 1;
}
static int CpRowInput(int slot)  // dynrows.inc DyRowInput: the pack's switch (35) and the cheat rows (36 .. 44), on every input
{
    char name[CHE_NAME_MAX], why[96];
    const char *line = NULL;
    DWORD err = 0;
    int v, rc, s, j;
    if (g_cpLp < 0 || slot < CP_SW || slot >= DY_N || !g_dy[slot].shown || g_dy[slot].grey || !g_dy[slot].key[0]) return 0;  // grey: refused
    j = g_dy[slot].index;
    if (j < 0 || j >= g_cpN) return 0;
    v = StepValue(g_dy[slot].value, 2);
    if (v < 0) return 0;
    CheCopy(name, sizeof name, g_dy[slot].key);
    s = CpSwFind(g_cpKey, name);
    if (s < 0 && g_cpSwN >= CP_SW_MAX) {
        DySetLine(slot, CP_W_FULL);
        return 0;
    }
    rc = CpWrite(g_cpKey, name, v, &line, why, sizeof why, &err);
    if (!rc) {
        Log("custom: could not switch the cheat \"%s\" of %s (%s, error %lu): cheats.ini is unchanged", name, CpWho(g_cpKey), why, (unsigned long)err);
        DySetLine(slot, line);
        return 0;
    }
    if (s < 0) {
        s = g_cpSwN++;
        strcpy_s(g_cpSw[s].folder, sizeof g_cpSw[s].folder, g_cpKey);
        CheCopy(g_cpSw[s].name, sizeof g_cpSw[s].name, name);
        g_cpSw[s].was = rc == 1 ? !v : v;  // (its on= ON DISK when first switched in this visit; the row may be stale: SH4-374-001)
    }
    g_cpSw[s].now = v;
    g_cpT[j].on = v;
    if (rc == 1) {
        if (g_cuInitDone) InterlockedExchange(&g_cuRescanAsk, 2);
        Log("custom: the cheat \"%s\" of %s switched %s in Options (its on= line in %s); read again at the next frame", name, CpWho(g_cpKey),
            v ? "on" : "off", CuRel(g_cpIni));
    }
    CpFillOne(slot, j);
    return 0;
}
// the end of a rescan (PkRebindShown): the bound page's rows by key, never a row count (a cheat no longer listed greys its row)
static void CpRefresh(void)
{
    static CheCheat t[CHE_PER_FILE];
    int n, more, j, i;
    if (g_cpLp < 0) return;
    n = CpLoad(g_cpKey, t, &more);
    for (j = 0; j < CP_ROWS; ++j) {
        const int k = CP_C0 + j, ix = g_dy[k].index;
        if (!g_dy[k].shown || !g_dy[k].key[0] || ix < 0 || ix >= g_cpN) continue;
        for (i = 0; i < n && !CheEqI(t[i].name, g_dy[k].key); ++i) {}
        if (i < n) {
            g_cpT[ix] = t[i];
            CpFillOne(k, ix);
        } else {
            g_dy[k].grey = 1;
            DySetLine(k, CP_W_GONE);
        }
    }
}
// ---------------------------------------------------------------- snapshot / changed / discard (modrows.inc)
static void CpSnapshot(void)  // the Options' open: nothing switched yet, no page bound
{
    g_cpSwN = 0;
    g_cpReqLp = -1, g_cpReqFrom = -2, g_cpLp = -1;
}
static int CpChanged(void)
{
    int i;
    for (i = 0; i < g_cpSwN; ++i)
        if (g_cpSw[i].now != g_cpSw[i].was) return 1;
    return 0;
}
static void CpDiscard(void)  // the Options' No: each switched cheat's on= back, in reverse order (also with Your Content / Your Cheats Off)
{
    int i, back = 0;
    for (i = g_cpSwN - 1; i >= 0; --i) {
        CpSw *const e = &g_cpSw[i];
        const char *line;
        char why[96];
        DWORD err = 0;
        int rc;
        if (e->now == e->was) continue;
        rc = CpWrite(e->folder, e->name, e->was, &line, why, sizeof why, &err);
        if (rc) {
            e->now = e->was, ++back;
            Log("custom: the cheat \"%s\" of %s switched back %s (Options: No at the exit)", e->name, CpWho(e->folder), e->was ? "on" : "off");
        } else
            Log("custom: could not switch the cheat \"%s\" of %s back (Options: No at the exit; %s, error %lu)", e->name, CpWho(e->folder), why,
                (unsigned long)err);
    }
    g_cpSwN = 0;
    if (back && g_cuInitDone) InterlockedExchange(&g_cuRescanAsk, 2);
}
