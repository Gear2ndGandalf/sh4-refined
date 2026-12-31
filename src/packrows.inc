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
#define PK_W_PACKS_LABEL "Packs"
#define PK_W_PACKS_LINE "The pack in use: only its files load."
#define PK_W_PACKS_OFF "Off: no custom files load."
#define PK_W_PACKS_SOFT "Loose files load too until a pack is chosen."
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
static void PkPacksFill(void)  // slot 0 from the state now (texts only: the row is always shown)
{
    char nm[CU_NAME_MAX + 8];
    PkPacksName(g_cuActive, nm, sizeof nm);
    DySetPacksValue(nm);
    g_dy[0].shown = 1, g_dy[0].value = 0, g_dy[0].grey = 0, g_dy[0].yellow = PkChanged(), g_dy[0].index = 0;
    strcpy_s(g_dy[0].key, sizeof g_dy[0].key, "packs");
    DySetText(0, PK_W_PACKS_LABEL, !g_cuPackKeySet ? PK_W_PACKS_SOFT : g_cuActive[0] ? PK_W_PACKS_LINE : PK_W_PACKS_OFF);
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
static void PkRebindShown(void)  // the end of CuInit / CuRescanNow
{
    if (g_olOn) PkPacksFill();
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
