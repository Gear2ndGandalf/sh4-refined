// v3.73 P3 (unit U2) / v3.74 PACKS374: the rows of Gameplay > Custom Content (the interface: v373_iface.h). Included by
// sh4windowmod.c after custom.inc (before modrows.inc, look.inc, layout.inc). Pure rules: packs_sim.h (test\packs_sim_test.c).
// The pack table (g_cuPacks) is made by custom.inc's CuScan and swapped with the lists under g_cuLock; everything here reads it
// under that lock and never holds the lock across file I/O. All of it runs on the game thread (the Options' page, WartFrameEnd's rescan).

// ================================================================ v3.74 PACKS374: Gameplay > Custom Content (staging/v374/PACKS374_SPEC.md)
// The v3.73 pack rows (one On / Off switch per pack, written to load_order.txt), More Packs, Reload Now and the [CustomPacks]
// write path are gone: the game never writes load_order.txt any more (A6). Page 39 holds one dynamic slot (v3.115.0 X1: slot 1, Cheats,
// and the page it opened are gone):
// - slot 0 Packs: Off / each offered pack (CuPackRow.offer order: load_order.txt, no "-Name", the unlisted A..Z). Left / Right
//   (and Enter: forward) sets [Content] Pack at once (custom.inc g_cuActive; the ini written now, put back by No at the exit),
//   puts back / applies the packs' settings.ini (presets.inc PsPackSync) and asks the re-read (what Reload Now did).
// - v3.117.0 PACKS: several mods at once ([Content] Packs=a|b|c): the row shows them as My Mods (n), between Off and the single mods; one step to a
//   single mod puts it in the list's place, one step back brings the list again (the last one in force since the game started). The
//   list itself is made in SH4 Content Manager, or by a save in the editor (PkPacksFront). Every change writes both keys.
#define PK_W_PACKS_LABEL "Packs"
#define PK_W_PACKS_LINE "The pack in use: only its files load."
#define PK_W_PACKS_LIST "My Mods (%d)"
#define PK_W_PACKS_MANY "Several mods on, first wins. Set in Content Manager."
#define PK_W_PACKS_OFF "Off: no custom files load."
#define PK_W_PACKS_SOFT "Loose files load too until a pack is chosen."
#define PK_W_OFF "Off"
#define PK_OFFER_MAX 32
static char g_pkSnap[CU_PACKS_MAX][CU_NAME_MAX];  // PkSnapshot: the list (as asked for; without the keys the packs that are on) and whether a key existed at the Options' open
static int g_pkSnapN, g_pkSnapKeySet, g_pkSnapTaken;
static char g_pkMine[CU_PACKS_MAX][CU_NAME_MAX];  // v3.117.0 PACKS: the last list of more than one mod in force since the game started
static int g_pkMineN;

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
    return g_pkSnapTaken && g_snapOn && (g_cuPackKeySet != g_pkSnapKeySet || (g_cuPackKeySet && !PkListSame(g_cuAsk, g_cuAskN, g_pkSnap, g_pkSnapN)));
}
static void PkRemember(void)  // v3.117.0 PACKS: the list in force, if it is one (without the keys: every pack that is on)
{
    if (g_cuOnN < 2) return;
    g_pkMineN = g_cuPackKeySet ? g_cuAskN : g_cuOnN;
    memcpy(g_pkMine, g_cuPackKeySet ? g_cuAsk : g_cuOn, sizeof g_pkMine);
}
static void PkPacksFill(void)  // slot 0 from the state now (texts only: the row is always shown)
{
    char nm[CU_NAME_MAX + 8];
    if (g_cuOnN > 1) sprintf_s(nm, sizeof nm, PK_W_PACKS_LIST, g_cuOnN);
    else PkPacksName(g_cuActive, nm, sizeof nm);
    DySetPacksValue(nm);
    g_dy[0].shown = 1, g_dy[0].value = 0, g_dy[0].grey = 0, g_dy[0].yellow = PkChanged(), g_dy[0].index = 0;
    strcpy_s(g_dy[0].key, sizeof g_dy[0].key, "packs");
    DySetText(0, PK_W_PACKS_LABEL, !g_cuPackKeySet ? PK_W_PACKS_SOFT : g_cuOnN > 1 ? PK_W_PACKS_MANY : g_cuActive[0] ? PK_W_PACKS_LINE : PK_W_PACKS_OFF);
}

static void PkSay(char (*l)[CU_NAME_MAX], int n, char *out, size_t cap)  // for the log
{
    int i;
    strcpy_s(out, cap, n ? "" : "Off");
    for (i = 0; i < n; ++i) {
        const size_t at = strlen(out);
        if (_snprintf_s(out + at, cap - at, _TRUNCATE, "%s\"%s\"", i ? ", " : "", l[i]) >= 0) continue;
        strcpy_s(out + cap - 4, 4, "...");  // (a long list: the log line is cut here, the list itself is not)
        return;
    }
}
// v3.117.0 PACKS: the mods set now (the row, the editor, or No at the exit): both keys of the ini, the settings, the re-read. keySet 0 = the keys removed (A2).
static void PkPacksSet(char (*list)[CU_NAME_MAX], int n, int keySet, const char *from)
{
    char was[600], now[600], v[CU_PACKS_MAX * CU_NAME_MAX + 1];
    BOOL ok = FALSE;
    DWORD err = 0;
    PkRemember();
    PkSay(g_cuOn, g_cuOnN, was, sizeof was);
    CuOnSet(list, n);  // (the scan takes out those that are not there)
    memcpy(g_cuAsk, g_cuOn, sizeof g_cuAsk);
    g_cuAskN = keySet ? n : 0;
    g_cuPackKeySet = keySet;
    PkSay(g_cuOn, g_cuOnN, now, sizeof now);
    PkListJoin(g_cuOn, n, v, sizeof v);
    if (!g_iniFallback) {
        ok = WritePrivateProfileStringA("Content", "Packs", keySet ? v : NULL, g_iniPath);
        if (!ok) err = GetLastError();
        if (!WritePrivateProfileStringA("Content", "Pack", keySet ? g_cuActive : NULL, g_iniPath)) ok = FALSE, err = GetLastError();
    }
    g_cuActiveRow = !ok;  // not saved: the choice stands for this session (CuReadIni keeps it)
    if (!ok)
        Log("custom: could not %s [Content] Packs and Pack in SH4Refined.ini (error %lu): the choice holds until the game closes", keySet ? "write" : "remove",
            (unsigned long)err);
    Log("custom: Packs: %s -> %s (%s)%s; read again at the next frame", was, now, from, keySet ? "" : ": [Content] Packs and Pack removed (the v3.73 rule again)");
    PsPackSync(from);
    if (g_cuInitDone) InterlockedExchange(&g_cuRescanAsk, 2);
    PkPacksFill();
}
static void PkPacksApply(const char *folder, int keySet, const char *from)  // one mod alone, "" = Off
{
    char one[1][CU_NAME_MAX];
    strcpy_s(one[0], CU_NAME_MAX, folder);
    PkPacksSet(one, folder[0] != 0, keySet, from);
}
// v3.117.0 PACKS: the editor's save: this mod first, the others stay on behind it, but for `instead` ("" = none): the mod it was saved from under another name
static void PkPacksFront(const char *folder, const char *instead, const char *from)
{
    char l[CU_PACKS_MAX][CU_NAME_MAX], off[CU_NAME_MAX];
    int n = g_cuPackKeySet ? g_cuAskN : g_cuOnN;
    if (!PkFolderName(folder)) return;
    memcpy(l, g_cuPackKeySet ? g_cuAsk : g_cuOn, sizeof l);
    if (instead[0] && CuStrICmp(instead, folder)) n = PkListDrop(l, n, instead);
    n = PkListFront(l, n, folder, off);
    if (off[0]) Log("custom: Packs: \"%s\" is off now: %d mods at most", off, CU_PACKS_MAX);
    PkPacksSet(l, n, 1, from);
}

// ---------------------------------------------------------------- the interface (v373_iface.h)
static void PkBindPage(int lp)  // 39: slot 0 (Packs); the other first-run slots stay hidden
{
    if (lp != LP_YCONTENT) return;
    DyHideSlots(1, PEO_S0 - 1);  // v3.97.0 OPTIONS: was DY_N0 - 1 (21 .. 34 are Playable Eileen's)
    PkPacksFill();
}
static int PkShownMore(void) { return 0; }  // page 40 is unused (v3.74 PACKS374)
static int PkPacksInput(int slot)  // dynrows.inc DyRowInput, every input of the Packs row: Left / Right (Enter: forward)
{
    static char list[PK_OFFER_MAX][CU_NAME_MAX];
    int n = 0, i, j, cur, step, one = -1, has = 0;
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
    for (i = 0; i < g_pkMineN; ++i) has += PkFind(g_pkMine[i]) != NULL;  // v3.117.0 PACKS: the list is offered while two of its mods are there
    LeaveCriticalSection(&g_cuLock);
    has = has > 1 || g_cuOnN > 1;
    if (g_cuOnN == 1) one = PkListAt(list, n, g_cuActive);
    cur = PkStepIndex(n + has, PkRowAt(has, g_cuOnN, one), step);  // 0 = Off, (the list,) the packs; v3.75 A2-08: -1 with none offered = change nothing
    if (cur < 0) return 0;
    if (has && cur == 1) PkPacksSet(g_pkMine, g_pkMineN, 1, "Options");
    else {
        const char *const target = cur ? list[cur - 1 - has] : "";
        if (g_cuPackKeySet && g_cuOnN < 2 && !CuStrICmp(target, g_cuActive)) return 0;
        PkPacksApply(target, 1, "Options");
    }
    return 0;
}
static void PkRebindShown(void)  // the end of CuInit / CuRescanNow
{
    if (g_olOn) PkPacksFill();
}
static void PkSnapshot(void)  // the Options' open
{
    memcpy(g_pkSnap, g_cuPackKeySet ? g_cuAsk : g_cuOn, sizeof g_pkSnap), g_pkSnapN = g_cuPackKeySet ? g_cuAskN : g_cuOnN;
    g_pkSnapKeySet = g_cuPackKeySet, g_pkSnapTaken = 1;
}
static void PkDiscard(void)  // the Options' No: the packs (and their settings) of the Options' open again
{
    if (!PkChanged()) return;
    PkPacksSet(g_pkSnap, g_pkSnapN, g_pkSnapKeySet, "Options: No at the exit");
}
