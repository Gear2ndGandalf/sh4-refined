// ================================================================ v3.65 RZ365R: the weight store (DESIGN.md r4 sections 1, 2, 5, 6, 8, 9)
// Spec: staging\v365_rando\DESIGN.md (r4) and w0_phase0\PHASE0.md (the frozen interfaces of v365_iface.h, W-R's part).
// The three lists' STORED shares s (Item Types 34, Enemy Types 21, Supply Weights 34; basis points, sum 10000; the pure
// model is weights_sim.h) live here, every read and write under GpLock:
//   - read at the start (RzReadIni) from [RandomizerItems] / [RandomizerEnemies] / [SupplyWeights] by WtParse (ratios
//     normalised, a missing key = its default, bad text = its default, all zero = the defaults; the pre-release keys Mush,
//     Victims, SnifferDog / TwinVictim / GumHead without their "2" key split EXACTLY) and, when a pre-release key was
//     split or renamed, written back once (the migration, one log line per split);
//   - written as ONE WritePrivateProfileSectionA per list when an edit settles (WT_SETTLE_MS after the last step, or at
//     once when the cursor leaves the row / Options closes, and at "No" on the way out); the section
//     starts with a ';' note and keeps the hidden [SupplyWeights] ClassTilt;
//   - re-read by the ini poll (RzIniReread) unless an edit waits or the last write failed.
// For the plans (game thread): WtPlanShares (effective over the caller's E, then Reroll's second layer), WtGetEffective,
// WtSupplyShares. For the menu (W-A's weight rows): WtShown / WtEdit / WtGreyWhy / WtRowChanged. Logs: the start
// lines (each list: whose values, legacy draw or not, the top shares), every write (what changed), the
// session tally (WtNoteDraw from the plans, WtSessionLine). Included by randomizer.inc after its settings.
#include "wtstore_sim.h"

#define WT_SETTLE_MS 500u    // an edit is written this long after its last step (DESIGN 8: one section write per settle)
#define WT_SHOWN_MS 250u     // the menu's mask / shown values are recomputed at most this often (or after any change)
#define WT_SECT_BYTES 4096   // GetPrivateProfileSectionA's buffer (34 lines of about 20 bytes, comments are not returned)
static unsigned g_wtS[WT_LISTS][WT_N_MAX];     // the stored shares (GpLock)
static unsigned g_wtSnap[WT_LISTS][WT_N_MAX];  // as Options opened (RzSnapshot): the yellow mark, "No" at the exit
static unsigned g_wtFile[WT_LISTS][WT_N_MAX];  // as last read from / written to the file (the write's log line)
static unsigned g_wtRef[WT_N_MAX];             // the edit's reference: s as the cursor came to the row (weights_sim.h)
static int g_wtRefList = -1, g_wtRefI = -1;
static int g_wtDirty[WT_LISTS];                // an edit waits to be written
static DWORD g_wtDue[WT_LISTS];                // GetTickCount when it is written
static int g_wtUnsaved[WT_LISTS];              // the last write failed: the poll leaves this list alone until one works
static int g_wtUser[WT_LISTS];                 // the section held the user's values (else the defaults)
static volatile LONG g_wtSerial[WT_LISTS];     // + 1 at every change of a list (the shown cache)
static int g_wtTilt = 1, g_wtTiltKeep;         // [SupplyWeights] ClassTilt (hidden, 1; kept in the section when present)
static int g_wtFallbackSaid;
static void DtReadIni(void), DtIniReread(void), DtSnapshotOpen(void), DtDiscard(void), DtFlushLocked(int force), DtSessionLine(void);
static int DtAllocIsDefault(void);  // v3.80 G1 (dtstore.inc): the stored rarity allocation is the default  // v3.78 DT378 (dtstore.inc, included at the end)
static int DtChanged(void);
static unsigned g_wtEdits[WT_LISTS], g_wtWrites[WT_LISTS], g_wtWriteFails[WT_LISTS];
static WtTally g_wtTally[WT_LISTS];            // the plans' draws this session (WtNoteDraw)
static volatile LONG g_wtQuotaMask;
typedef struct { LONG serial; DWORD ms; int ok; WtMask E; unsigned char why[WT_N_MAX]; unsigned t[WT_N_MAX]; } WtShownCache;
static WtShownCache g_wtCache[WT_LISTS];       // the menu's mask and shown tenths (WtShown / WtGreyWhy / WtEdit)

static int WtListOk(int list) { return list >= 0 && list < WT_LISTS; }

// ---------------------------------------------------------------- the file (GpLock held)
static int WtWriteLocked(int list, const char *why)  // 1 = written
{
    char buf[WT_SECT_BYTES], diff[400];
    unsigned len;
    if (g_iniFallback) {
        if (!g_wtFallbackSaid++)
            Log("weights: SH4Refined.ini cannot be written: the weights apply for this session only");
        g_wtDirty[list] = 0;
        g_wtUnsaved[list] = 1;
        return 0;
    }
    len = WtSectBuild(list, g_wtS[list], g_wtTilt, g_wtTiltKeep, buf, sizeof buf);
    WtDiffText(list, g_wtFile[list], g_wtS[list], diff, sizeof diff, 6);
    g_wtDirty[list] = 0;
    if (!len || !WritePrivateProfileSectionA(kWtSect[list], buf, g_iniPath)) {
        g_wtUnsaved[list] = 1;
        ++g_wtWriteFails[list];
        Log("weights: [%s] (%s) apply now but could not be saved in SH4Refined.ini (error %lu; %s)", kWtSect[list], why,
            len ? GetLastError() : 0ul, len ? "the file" : "the section text did not fit");
        return 0;
    }
    g_wtUnsaved[list] = 0;
    ++g_wtWrites[list];
    memcpy(g_wtFile[list], g_wtS[list], sizeof g_wtFile[list]);
    Log("weights: [%s] written (%s): %s", kWtSect[list], why, diff);
    return 1;
}
// write the lists whose settle is due (force: every waiting one now)
static void WtFlushLocked(int force)
{
    const DWORD now = GetTickCount();
    int list;
    for (list = 0; list < WT_LISTS; ++list)
        if (g_wtDirty[list] && (force || (LONG)(now - g_wtDue[list]) >= 0)) WtWriteLocked(list, "an edit settled");
    DtFlushLocked(force);  // v3.78 DT378: the drop table's own waiting edit
}
static void WtFlush(int force)
{
    GpLock();
    WtFlushLocked(force);
    GpUnlock();
}
static void WtChangedLocked(int list)  // after any change of g_wtS[list]: the cache and the edit's reference go
{
    InterlockedIncrement(&g_wtSerial[list]);
    if (g_wtRefList == list) g_wtRefList = -1, g_wtRefI = -1;
}
static void WtTiltRead(int start)  // [SupplyWeights] ClassTilt (hidden; 1 = by class as v3.64, 0 = one draw over the list)
{
    char b[32];
    int bad, v;
    if (g_iniFallback) return;
    GetPrivateProfileStringA("SupplyWeights", "ClassTilt", "\x01", b, sizeof b, g_iniPath);
    g_wtTiltKeep = strcmp(b, "\x01") != 0;
    v = g_wtTiltKeep ? RzIntOfText(b, 0, 1, 1, &bad) : 1;
    if (g_wtTiltKeep && bad && start) Log("weights: [SupplyWeights] ClassTilt \"%s\" is not 0 or 1: 1 (by class, as v3.64)", b);
    if (v != g_wtTilt && !start) Log("weights: [SupplyWeights] ClassTilt read again: %d", v);
    g_wtTilt = v;
}
// one list from the file; start = RzReadIni (every line said), else the poll (said only when the values changed). A
// pre-release key split or renamed is written back once (the migration). Returns 1 when the stored values changed.
static int WtReadList(int list, int start)
{
    static char sect[WT_SECT_BYTES];  // (RzReadIni at the start, then the poll under GpLock: never two at once)
    const int n = WtListN(list);
    unsigned s[WT_N_MAX];
    WtParseInfo info;
    DWORD len = 0;
    int user, changed, i;
    char names[200];
    memset(s, 0, sizeof s);
    if (!g_iniFallback) len = GetPrivateProfileSectionA(kWtSect[list], sect, sizeof sect, g_iniPath);
    if (len >= sizeof sect - 2) LogAnomaly("weights", "[%s] is longer than %u bytes: the rest of it is not read", kWtSect[list], (unsigned)sizeof sect);
    user = WtParse(list, len ? sect : NULL, len, s, &info);
    changed = memcmp(s, g_wtS[list], sizeof(unsigned) * (size_t)n) != 0;
    if (!start && !changed && !info.splits) return 0;
    memcpy(g_wtS[list], s, sizeof s);
    memcpy(g_wtFile[list], s, sizeof s);
    g_wtUser[list] = user;
    WtChangedLocked(list);
    if (info.splits & WTS_MUSH) Log("weights: [RandomizerEnemies] Mush (a pre-release name) is read as Whitestool");
    if (info.splits & WTS_VICTIMS)
        Log("weights: [RandomizerEnemies] Victims (one pre-release weight) is split equally over Victim01, 04, 10, 12, 13 and "
            "14 (the group keeps its share)");
    if (info.splits & WTS_SNIFFER) Log("weights: [RandomizerEnemies] SnifferDog without SnifferDog2: split half / half with the Tough Sniffer Dog");
    if (info.splits & WTS_TWIN) Log("weights: [RandomizerEnemies] TwinVictim without TwinVictim2: split half / half with the Tough Twin Victim");
    if (info.splits & WTS_GUM) Log("weights: [RandomizerEnemies] GumHead without GumHead2: split half / half with the Thief Gum Head");
    if (info.bad) {
        int o = 0;
        names[0] = 0;
        for (i = 0; i < n && o < (int)sizeof names - 24; ++i)
            if (info.bad >> i & 1u) o += sprintf_s(names + o, sizeof names - o, "%s%s", o ? ", " : "", WtKey(list, i));
        Log("weights: [%s] not a number: %s (their defaults)", kWtSect[list], names);
    }
    if (info.capped) Log("weights: [%s] a value over 1000000 %% read as 1000000", kWtSect[list]);
    if (info.allZero) Log("weights: [%s] every share is 0: the defaults", kWtSect[list]);
    if (info.oldDefault)  // v3.84 RC: the read rule (nothing is written because of it)
        Log("weights: [%s] holds an old shipped default (v3.79's or v3.64's list): read as v3.84's defaults; the file is not changed", kWtSect[list]);
    if (info.unknown) Log("weights: [%s] %d line(s) with a key of no entry: ignored (not kept when the menu writes the section)", kWtSect[list], info.unknown);
    if (!start) {
        char top[240];
        WtTopText(list, s, 5, top, sizeof top);
        Log("weights: [%s] read again (%s): %s", kWtSect[list], user ? "your values" : "the defaults", top);
    }
    if (info.splits) {
        if (g_iniFallback) Log("weights: [%s] the split applies for this session (the ini cannot be written)", kWtSect[list]);
        else if (WtWriteLocked(list, "the pre-release keys migrated once")) g_wtUser[list] = 1;
    }
    return changed;
}

// ---------------------------------------------------------------- the start, the poll, the Options snapshot
// the start line of a list: whose values, whether the plans take its legacy draw (with the settings of the start), the top
static void WtStartLine(int list, int itemsMode, int rerollOn, unsigned spread)
{
    const int n = WtListN(list), scales = list != WT_SUPPLY && WtRerollScales(rerollOn, spread);
    char top[300];
    const char *legacy;
    WtTopText(list, g_wtS[list], 6, top, sizeof top);
    if (list == WT_ITEMS)
        legacy = WtLegacyItems(g_wtS[list], itemsMode, scales, 0) ? "yes (v3.64's All Worlds draw)" :
                 memcmp(g_wtS[list], kWtLItems, sizeof kWtLItems) ? "no: not v3.64's shares" :
                 itemsMode != RZI_ALL ? "no: Items is not All Worlds" : "no: Reroll scales the weights (RerollSpread 1 keeps them)";
    else if (list == WT_ENEMIES)
        legacy = WtLegacyEnemies(g_wtS[list], scales) ? "yes (v3.64's draw over the types left on)" :
                 scales && (WtAllOnEqual(g_wtS[list], n) || !memcmp(g_wtS[list], kWtLEnemy, sizeof kWtLEnemy)) ?
                 "no: Reroll scales the weights (RerollSpread 1 keeps them)" : "no: the shares are not all equal (nor L_enemy)";
    else
        legacy = WtLegacySupply(g_wtS[list], g_wtTilt) ? (DtAllocIsDefault() ? "yes (v3.64's drops)" : "no: items moved to another rarity") : g_wtTilt != 1 ? "no: ClassTilt 0" :
                 "no (v3.64's draw retired in v3.84)";
    Log("weights: %s [%s]: %s; legacy draw %s; top: %s", kWtListName[list], kWtSect[list], kWtVecKindName[WtVecKind(list, g_wtS[list])],
        legacy, top);
}
static void WtReadIni(int itemsMode, int rerollOn, unsigned spread)  // randomizer.inc RzReadIni (the start)
{
    int list;
    WtTiltRead(1);
    for (list = 0; list < WT_LISTS; ++list) WtReadList(list, 1);
    for (list = 0; list < WT_LISTS; ++list) WtStartLine(list, itemsMode, rerollOn, spread);
    DtReadIni();  // v3.78 DT378: [DropTable] / [DropFine] (dtstore.inc)
}
static void WtIniReread(void)  // randomizer.inc RzIniReread (the ini poll, GpLock held): an outside edit
{
    int list;
    if (g_iniFallback) return;
    WtFlushLocked(0);
    WtTiltRead(0);
    for (list = 0; list < WT_LISTS; ++list) {
        if (g_wtDirty[list] || g_wtUnsaved[list]) continue;  // (an edit of ours waits / could not be saved: not undone)
        if (WtReadList(list, 0)) memcpy(g_wtSnap[list], g_wtS[list], sizeof g_wtSnap[list]);  // (also the snapshot, as RzIniReread)
    }
    DtIniReread();  // v3.78 DT378: the drop table (its own unsaved / waiting flags)
}
static void WtSnapshot(void)  // randomizer.inc RzSnapshot (Options opens)
{
    GpLock();
    WtFlushLocked(1);
    memcpy(g_wtSnap, g_wtS, sizeof g_wtSnap);
    DtSnapshotOpen();  // v3.78 DT378
    g_wtRefList = -1, g_wtRefI = -1;
    GpUnlock();
}
static int WtListChanged(int list) { return WtListOk(list) && memcmp(g_wtS[list], g_wtSnap[list], sizeof g_wtS[list]) != 0; }
static int WtChanged(void)  // randomizer.inc RzChanged (the exit's change scan 0x523D20, KB 2584: Options is closing)
{
    int list, c = 0;
    WtFlush(1);  // (Options is closing: the waiting edit is written now; "No" then writes the snapshot back)
    for (list = 0; list < WT_LISTS; ++list) c |= WtListChanged(list);
    c |= DtChanged();  // v3.78 DT378
    return c;
}
static void WtDiscard(void)  // randomizer.inc RzDiscard (GpLock held): "No" at the exit puts the snapshot back
{
    int list;
    for (list = 0; list < WT_LISTS; ++list) {
        if (!WtListChanged(list)) continue;
        memcpy(g_wtS[list], g_wtSnap[list], sizeof g_wtS[list]);
        WtChangedLocked(list);
        WtWriteLocked(list, "back to the values Options opened with");
    }
    DtDiscard();  // v3.78 DT378: the drop table too
    WtFlushLocked(1);  // (an edit that came back to the snapshot's values still waits: written now)
}

// ---------------------------------------------------------------- for the plans (v365_iface.h; game thread)
static int WtPlanShares(int list, WtMask E, unsigned rerollK, unsigned *out)
{
    const int n = WtListN(list);
    unsigned s[WT_N_MAX], e[WT_N_MAX], spread;
    int flags = 0, reroll, scales;
    memset(out, 0, sizeof(unsigned) * WT_N_MAX);
    if (!n) return WTP_EMPTY;
    GpLock();
    WtFlushLocked(0);
    memcpy(s, g_wtS[list], sizeof s);
    spread = g_rzSpread;
    GpUnlock();
    reroll = RzRerollNow();
    scales = list != WT_SUPPLY && WtRerollScales(RzRerollOn(reroll), spread);  // (Supply Weights are never rerolled)
    if (list == WT_ITEMS && WtLegacyItems(s, RzItemsMode(), scales, RzWeaponsOut())) flags |= WTP_LEGACY;
    if (list == WT_ENEMIES && WtLegacyEnemies(s, scales)) flags |= WTP_LEGACY;
    if (!WtEffective(s, n, E & WT_ALL(n), e)) return flags | WTP_EMPTY;
    if (scales) {
        WtReroll(e, n, WtRerollKey((unsigned)g_rzSeed, list, rerollK), spread, out);
        flags |= WTP_REROLLED;
    } else {
        memcpy(out, e, sizeof(unsigned) * (size_t)n);
    }
    return flags;
}
static int WtGetEffective(int list, WtMask E, unsigned *out)
{
    const int n = WtListN(list);
    unsigned s[WT_N_MAX];
    memset(out, 0, sizeof(unsigned) * WT_N_MAX);
    if (!n) return 0;
    GpLock();
    memcpy(s, g_wtS[list], sizeof s);
    GpUnlock();
    return WtEffective(s, n, E & WT_ALL(n), out);
}
static int WtSupplyShares(unsigned *out)
{
    int tilt;
    GpLock();
    memcpy(out, g_wtS[WT_SUPPLY], sizeof(unsigned) * WT_N_SUPPLY);
    tilt = g_wtTilt;
    GpUnlock();
    if (!RzhDropsNow()) memset(out + WT_N_HENRY, 0, sizeof(unsigned) * WT_N_HERS);  // v3.105.0 EILEEN WPN: hers out: every chance is v3.104.0's
    return (WtLegacySupply(out, tilt) && DtAllocIsDefault() ? WTP_LEGACY : 0) | (tilt == 1 ? WTP_TILT : 0);  // v3.80 G1: + the default allocation
}
// the session tally (not frozen; for W-B / W-C / W-D's draws): entry i was drawn from the effective shares e (bp)
static void WtNoteDraw(int list, int i, const unsigned *e)
{
    if (!WtListOk(list)) return;
    GpLock();
    WtTallyAdd(&g_wtTally[list], WtListN(list), i, e);
    GpUnlock();
}
static void WtSessionLine(void)  // randomizer.inc RzSessionLine (the session summary)
{
    int list;
    char t[600];
    for (list = 0; list < WT_LISTS; ++list) {
        WtTallyText(list, &g_wtTally[list], 8, t, sizeof t);
        Log("weights: session: %s: %u edit(s), %u write(s)%s; drawn by weight: %s", kWtListName[list],
            g_wtEdits[list], g_wtWrites[list], g_wtWriteFails[list] ? " (SOME NOT SAVED)" : "", t);
    }
    DtSessionLine();  // v3.78 DT378
}

// ---------------------------------------------------------------- for the menu (v365_iface.h; the Options thread)
static void WtMenuMask(int list, WtMask *E, unsigned char *why)  // the eligible entries now (the owners' masks)
{
    const int n = WtListN(list);
    memset(why, 0, WT_N_MAX);
    *E = WT_ALL(n);
    __try {
        if (list == WT_ITEMS) RzMenuItemMask(E, why);
        else if (list == WT_ENEMIES) RmMenuEnemyMask(E, why);
        else DropMenuMask(E, why);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *E = WT_ALL(n);
        memset(why, 0, WT_N_MAX);
        if (LogQuota(&g_wtQuotaMask, 3))
            LogAnomaly("weights", "%s: the menu's eligible test faulted (code %08lX): every row shown live", kWtListName[list],
                       GetExceptionCode());
    }
    *E &= WT_ALL(n);
}
static const WtShownCache *WtCacheGet(int list)
{
    WtShownCache *c = &g_wtCache[list];
    const DWORD now = GetTickCount();
    const LONG serial = g_wtSerial[list];
    unsigned s[WT_N_MAX], e[WT_N_MAX];
    const int n = WtListN(list);
    if (c->ok && c->serial == serial && now - c->ms < WT_SHOWN_MS) return c;
    WtMenuMask(list, &c->E, c->why);
    GpLock();
    memcpy(s, g_wtS[list], sizeof s);
    GpUnlock();
    WtEffective(s, n, c->E, e);
    WtShownTenths(e, n, c->t);
    c->serial = serial, c->ms = now, c->ok = 1;
    return c;
}
static int WtDepsWhy(int list)  // the page's DEPS (DESIGN 8): the feature the list belongs to is Off
{
    if (list == WT_ITEMS && g_rzItems == RZI_OFF) return WTW_ITEMS_OFF;
    if (list == WT_ENEMIES && g_rzMon == RMM_OFF) return WTW_ENEMIES_OFF;
    if (list == WT_SUPPLY && g_gp[GP_DROP] == 0) return WTW_SUPPLY_OFF;
    return WTW_NONE;
}
static int WtShown(int list, int i)
{
    const WtShownCache *c;
    if (!WtListOk(list) || i < 0 || i >= WtListN(list)) return -1;
    WtFlush(0);  // (the rows ask every frame: a settled edit is written here)
    c = WtCacheGet(list);
    return (c->E >> i & 1u) ? (int)c->t[i] : -1;
}
static int WtGreyWhy(int list, int i)
{
    int why;
    if (!WtListOk(list) || i < 0 || i >= WtListN(list)) return WTW_NONE;
    if ((why = WtDepsWhy(list)) != WTW_NONE) return why;
    return WtCacheGet(list)->why[i];
}
static int DtShareStepFits(const unsigned *sOld, const unsigned *sNew, int tilt);  // v3.85 SH: dtstore.inc (included below)
static int WtEdit(int list, int i, int points)  // v3.68 A368: `points` are tenths of a percent (WtEditStep's unit; no logic change)
{
    const int n = WtListN(list);
    unsigned before[WT_N_MAX];
    WtMask E;
    int r;
    if (list < 0 || i < 0) {  // the cursor left the row / the page, or Options closed: write now, forget the reference
        GpLock();
        if (WtListOk(list) && g_wtDirty[list]) WtWriteLocked(list, "an edit settled");
        else if (list < 0) WtFlushLocked(1);
        g_wtRefList = -1, g_wtRefI = -1;
        GpUnlock();
        return WTE_MOVED;
    }
    if (!n || i >= n) return WTE_BAD;
    if (!points) {  // the hold ended: written WT_SETTLE_MS later (WtShown / WtPlanShares / the next step)
        GpLock();
        if (g_wtDirty[list]) g_wtDue[list] = GetTickCount() + WT_SETTLE_MS;
        GpUnlock();
        return WTE_MOVED;
    }
    if (WtDepsWhy(list) != WTW_NONE) return WTE_GREY;
    E = WtCacheGet(list)->E;
    GpLock();
    if (g_wtRefList != list || g_wtRefI != i) {  // the row's first step: its reference
        memcpy(g_wtRef, g_wtS[list], sizeof g_wtRef);
        g_wtRefList = list, g_wtRefI = i;
    }
    memcpy(before, g_wtS[list], sizeof(unsigned) * (size_t)n);
    r = WtEditStep(g_wtS[list], g_wtRef, n, i, points, E);
    if (r == WTE_MOVED && list == WT_SUPPLY && !DtShareStepFits(before, g_wtS[list], g_wtTilt == 1)) {  // v3.85 SH: the 100 % clamp (buzzes)
        memcpy(g_wtS[list], before, sizeof(unsigned) * (size_t)n);
        r = WTE_CLAMP;
    }
    if (r == WTE_MOVED) {
        InterlockedIncrement(&g_wtSerial[list]);  // (the reference stays: a step back restores it exactly)
        g_wtDirty[list] = 1;
        g_wtDue[list] = GetTickCount() + WT_SETTLE_MS;
        g_wtUser[list] = 1;
        ++g_wtEdits[list];
    }
    GpUnlock();
    return r;
}
// v3.106.0 CHP: a whole list put in place by the Chances pages (a step of World Items / Enemy Spawns, a class change, a reset): the same bookkeeping
// as WtEdit (written WT_SETTLE_MS later, yellow against the Options-open snapshot, covered by "No" at the exit). 1 = it was another list.
static int WtEditList(int list, const unsigned *s)
{
    const int n = WtListN(list);
    int r = 0;
    if (!n || !s) return 0;
    GpLock();
    if (memcmp(g_wtS[list], s, sizeof(unsigned) * (size_t)n)) {
        memcpy(g_wtS[list], s, sizeof(unsigned) * (size_t)n);
        g_wtRefList = -1, g_wtRefI = -1;
        InterlockedIncrement(&g_wtSerial[list]);
        g_wtDirty[list] = 1;
        g_wtDue[list] = GetTickCount() + WT_SETTLE_MS;
        g_wtUser[list] = 1;
        ++g_wtEdits[list];
        r = 1;
    }
    GpUnlock();
    return r;
}
static void WtCopy(int list, unsigned *s)  // the stored list
{
    memset(s, 0, sizeof(unsigned) * WT_N_MAX);
    GpLock();
    memcpy(s, g_wtS[list], sizeof(unsigned) * (size_t)WtListN(list));
    GpUnlock();
}
static int WtRowChanged(int list, int i)
{
    if (!g_snapOn || !WtListOk(list) || i < 0 || i >= WtListN(list)) return 0;
    if (list != WT_SUPPLY) {  // v4.0.0 HUNDRED: the numbers the page shows: a list may be stored on another scale after Apply
        unsigned a[WT_N_MAX], b[WT_N_MAX];
        const WtMask E = WtCacheGet(list)->E;
        WtEffective(g_wtS[list], WtListN(list), E, a), WtEffective(g_wtSnap[list], WtListN(list), E, b);
        return a[i] != b[i];
    }
    return g_wtS[list][i] != g_wtSnap[list][i];
}

#include "dtstore.inc"  // v3.78 DT378: the drop table store ([DropTable] / [DropFine]; after the weight store: it reads WtSupplyShares)
#include "chreset.inc"  // v3.85.0 RST: the one-time reset of the Chances numbers (ReadIni calls ChrRunAtStart before any settings read)
