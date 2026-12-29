// ================================================================ v3.78 DT378: the drop table store (PLAN_RANDOMIZER_378.md section 4)
// The stored drop table (droptable_sim.h: 26 rows of three chances and the sparse hand-set cells) lives here, every read and
// write under GpLock, the way wtstore.inc keeps a weight list:
//   - read at the start (WtReadIni calls DtReadIni) from [DropTable] / [DropFine] by DtParseSections (a missing section or key
//     = the default; a bad row or cell = its default, said once; a row over 100 % scaled to 100 %, said once; a key of no row /
//     no enemy.item: said once and left alone in the file);
//   - written as WHOLE sections when the dirty flag is set and the edit settled (DT_SETTLE_MS, or at once on a force): the
//     21 page rows always, the five ini-only rows only when they differ from default, [DropFine] with only the hand-set cells;
//     unknown lines of the old section are kept; nothing is written when nothing changed;
//   - re-read by the ini poll (WtIniReread calls DtIniReread) unless an edit waits or the last write failed.
// For the draw (game thread): DtDrawSnap copies the table. For the menu of stage 3 (Options thread): the DtEdit* calls (they take
// the Supply shares and ClassTilt themselves, clamp, mark dirty), DtChanged / DtSnapshotOpen / DtDiscard for the "since Options
// opened" mark and "No" at the exit. Included at the end of wtstore.inc.
#include "droptable_sim.h"

#define DT_SETTLE_MS 500u
#define DT_SECT_T_BYTES 4096        // 26 lines of about 40 bytes
#define DT_SECT_F_BYTES 40960       // up to 26 x 34 cells of about 24 bytes
#define DT_SECT_R_BYTES 4096        // v3.80 G1: [DropRarity], at most 34 lines of about 30 bytes
#include "chpages_sim.h"  // v3.106.0 CHP
static DtTable g_dtT;               // stored (GpLock)
static DtTable g_dtSnap;            // as Options opened (the yellow mark, "No" at the exit)
static DtTable g_dtFile;            // as last read from / written to the file
static DtTable g_dtDraw;            // the draw's copy (game thread)
static int g_dtUnsaved, g_dtUser, g_dtFallbackSaid;
static DWORD g_dtDue;
static volatile LONG g_dtSerial;
static unsigned g_dtEdits, g_dtWrites, g_dtWriteFails, g_dtSaidBad, g_dtSaidScaled, g_dtSaidMig;
static int g_dtSaidUnknown, g_dtSaidCell, g_dtSaidRar;

static void DtChangedLocked(void) { InterlockedIncrement(&g_dtSerial); }

// ---------------------------------------------------------------- the file (GpLock held)
static int DtWriteLocked(const char *why)  // 1 = written (or nothing to write)
{
    static char old[DT_SECT_F_BYTES], buf[DT_SECT_F_BYTES];
    DWORD lenT = 0, lenF = 0;
    unsigned len;
    int numsChanged, cellsChanged, rarChanged, ok = 1;
    if (g_iniFallback) {
        if (!g_dtFallbackSaid++) Log("drop table: SH4Refined.ini cannot be written: the drop table applies for this session only");
        g_dtT.dirty = 0;
        g_dtUnsaved = 1;
        return 0;
    }
    g_dtT.dirty = 0;
    numsChanged = memcmp(g_dtT.num, g_dtFile.num, sizeof g_dtT.num) != 0;
    cellsChanged = memcmp(g_dtT.cell, g_dtFile.cell, sizeof g_dtT.cell) != 0;
    rarChanged = memcmp(g_dtT.rar, g_dtFile.rar, sizeof g_dtT.rar) != 0;  // v3.80 G1
    lenT = GetPrivateProfileSectionA("DropTable", old, DT_SECT_T_BYTES, g_iniPath);
    if (numsChanged || !lenT) {  // (a missing section is written too: the user sees the 21 keys)
        len = DtFormatTableSect(&g_dtT, lenT ? old : NULL, lenT, buf, sizeof buf);
        if (!len || !WritePrivateProfileSectionA("DropTable", buf, g_iniPath)) {
            ok = 0;
            Log("drop table: [DropTable] (%s) applies now but could not be saved in SH4Refined.ini (error %lu; %s)", why,
                len ? GetLastError() : 0ul, len ? "the file" : "the section text did not fit");
        }
    }
    if (ok && cellsChanged) {
        lenF = GetPrivateProfileSectionA("DropFine", old, sizeof old, g_iniPath);
        len = DtFormatFineSect(&g_dtT, lenF ? old : NULL, lenF, buf, sizeof buf);
        if (!len || !WritePrivateProfileSectionA("DropFine", buf, g_iniPath)) {
            ok = 0;
            Log("drop table: [DropFine] (%s) applies now but could not be saved in SH4Refined.ini (error %lu; %s)", why,
                len ? GetLastError() : 0ul, len ? "the file" : "the section text did not fit");
        }
    }
    if (ok && rarChanged) {  // v3.80 G1: only the non-default lines are written (a missing line = the item's default)
        static char oldR[DT_SECT_R_BYTES], bufR[DT_SECT_R_BYTES];
        const DWORD lenR = GetPrivateProfileSectionA("DropRarity", oldR, sizeof oldR, g_iniPath);
        len = DtFormatRaritySect(&g_dtT, lenR ? oldR : NULL, lenR, bufR, sizeof bufR);
        if (!len || !WritePrivateProfileSectionA("DropRarity", bufR, g_iniPath)) {
            ok = 0;
            Log("drop table: [DropRarity] (%s) applies now but could not be saved in SH4Refined.ini (error %lu; %s)", why,
                len ? GetLastError() : 0ul, len ? "the file" : "the section text did not fit");
        }
    }
    if (!ok) {
        g_dtUnsaved = 1;
        ++g_dtWriteFails;
        return 0;
    }
    g_dtUnsaved = 0;
    ++g_dtWrites;
    Log("drop table: written (%s): %s%s%s", why, numsChanged ? "[DropTable] " : "", cellsChanged ? "[DropFine] " : "", rarChanged ? "[DropRarity] " : "");
    g_dtFile = g_dtT;
    g_dtFile.dirty = 0;
    return 1;
}
static void DtFlushLocked(int force)
{
    if (g_dtT.dirty && (force || (LONG)(GetTickCount() - g_dtDue) >= 0)) DtWriteLocked("an edit settled");
}
static void DtFlush(int force)
{
    GpLock();
    DtFlushLocked(force);
    GpUnlock();
}
// the text of a row for a log line: "Hummer 11.45, 0.5, 0.05"
static void DtRowText(const DtTable *t, int r, char *b, size_t cap)
{
    char v[80];
    DtFormatRow(t->num[r], v, sizeof v);
    sprintf_s(b, cap, "%s %s%s", DtRowKey(r), v, DtCellCount(t, r) ? " +cells" : "");
}
// one read of both sections; start = said in full, else only when the values changed. Returns 1 when the stored table changed.
static int DtReadLocked(int start)
{
    static char sT[DT_SECT_T_BYTES], sF[DT_SECT_F_BYTES], sR[DT_SECT_R_BYTES];
    DtTable nt;
    DtParseInfo info;
    DtRarInfo rinfo;
    DWORD lenT = 0, lenF = 0, lenR = 0;
    int changed, r, i, nCells = 0, nRows = 0, nRar = 0;
    if (!g_iniFallback) {
        lenT = GetPrivateProfileSectionA("DropTable", sT, sizeof sT, g_iniPath);
        lenF = GetPrivateProfileSectionA("DropFine", sF, sizeof sF, g_iniPath);
        lenR = GetPrivateProfileSectionA("DropRarity", sR, sizeof sR, g_iniPath);
    }
    if (lenT >= sizeof sT - 2) LogAnomaly("drop table", "[DropTable] is longer than %u bytes: the rest of it is not read", (unsigned)sizeof sT);
    if (lenF >= sizeof sF - 2) LogAnomaly("drop table", "[DropFine] is longer than %u bytes: the rest of it is not read", (unsigned)sizeof sF);
    DtParseSections(&nt, lenT ? sT : NULL, lenT, lenF ? sF : NULL, lenF, &info);
    DtParseRarity(&nt, lenR ? sR : NULL, lenR, &rinfo);  // v3.80 G1
    for (i = 0; i < DT_CELLS; ++i) nRar += nt.rar[i] != kWtItems[i].drop;
    changed = !DtSameData(&nt, &g_dtT);
    for (r = 0; r < DT_ROWS; ++r) {
        if (info.bad >> r & 1u && !(g_dtSaidBad >> r & 1u)) {
            const char *v = WtSectFind(sT, lenT, DtRowKey(r));
            g_dtSaidBad |= 1u << r;
            Log("drop table: [DropTable] %s = \"%.60s\" is not three or five numbers of 0 to 100 (common, uncommon, rare, legendary, mythic): its default", DtRowKey(r), v ? v : "");
        }
        if (info.scaled >> r & 1u && !(g_dtSaidScaled >> r & 1u)) {
            char b[80];
            g_dtSaidScaled |= 1u << r;
            DtFormatRow(nt.num[r], b, sizeof b);
            Log("drop table: [DropTable] %s adds up to more than 100 %%: scaled down to %s", DtRowKey(r), b);
        }
        nRows += !DtNumsDefault(&nt, r);
        nCells += DtCellCount(&nt, r);
    }
    {   // v3.83 DS: the read rule's one line (a count; the rows of the file are not touched). Said again only when the count changes.
        unsigned m = info.migrated, nm = 0;
        for (; m; m &= m - 1u) ++nm;
        if (nm && nm != g_dtSaidMig) {
            g_dtSaidMig = nm;
            Log("drop table: %u [DropTable] row(s) equal the old default (v3.82.1 and before) and are read as the new default (x 25/12: 25 %% any item at x1); nothing is written to the file", nm);
        }
    }
    if (info.badCells && !g_dtSaidCell++)
        Log("drop table: [DropFine] %d cell(s) are not a number of 0 to 100 (their item follows the three numbers), the first: %s", info.badCells, info.firstBadCell);
    if ((rinfo.bad || rinfo.unknown) && !g_dtSaidRar++)
        Log("drop table: [DropRarity] %d line(s) with a rarity that is no word (Common, Uncommon, Rare, Legendary, Mythic, Weapon) or a supply given Weapon: its default (the first: %s); %d line(s) of no item ignored",
            rinfo.bad, rinfo.firstBad, rinfo.unknown);
    if ((info.unknownT || info.unknownF) && !g_dtSaidUnknown++)
        Log("drop table: %d key(s) of no enemy / no enemy.item in [DropTable] / [DropFine]: ignored and left in the file (the first: %s)",
            info.unknownT + info.unknownF, info.firstUnknown);
    if (!start && !changed) return 0;
    nt.dirty = 0;
    g_dtT = nt;
    g_dtFile = nt;
    g_dtUser = nRows || nCells || nRar;
    DtChangedLocked();
    if (start) {
        int cellRows = 0;
        for (r = 0; r < DT_ROWS; ++r) cellRows += DtRowHasCells(&nt, r);
        Log("drop table: %s: %d row(s) differ from the defaults, %d hand-set cell(s) in %d row(s), %d item(s) in another rarity", g_dtUser ? "your table" : "the defaults",
            nRows, nCells, cellRows, nRar);
    } else {
        Log("drop table: read again (an edit of the file): %d row(s) differ from the defaults, %d hand-set cell(s)", nRows, nCells);
    }
    return changed;
}

// ---------------------------------------------------------------- the start, the poll, the Options snapshot (wtstore.inc calls)
static void DtReadIni(void)  // WtReadIni (the start)
{
    DtInit(&g_dtT);
    DtReadLocked(1);
    g_dtSnap = g_dtT;
}
static void DtIniReread(void)  // WtIniReread (the ini poll, GpLock held): an outside edit
{
    if (g_iniFallback) return;
    DtFlushLocked(0);
    if (g_dtT.dirty || g_dtUnsaved) return;  // (an edit of ours waits / could not be saved: not undone)
    if (DtReadLocked(0)) g_dtSnap = g_dtT;   // (also the snapshot, as WtIniReread)
}
// v3.78 V378-001: a preset / pack is about to write [DropTable] / [DropFine] into the ini (presets.inc, before its first write and before the undo
// record reads the file). An edit of the table that still waits for its 500 ms is written NOW, so the file the preset writes over holds it and
// DtIniReread afterwards finds nothing pending (it would return unread while dirty and the later flush would write the old table over the preset).
// Flushed, not dropped: a preset's [DropTable] may name only some rows, the others keep the player's edit.
static void DtPresetPrepare(void)
{
    GpLock();
    DtFlushLocked(1);
    GpUnlock();
}
static void DtSnapshotOpen(void)  // WtSnapshot (Options opens; GpLock held)
{
    DtFlushLocked(1);
    g_dtSnap = g_dtT;
}
static int DtChanged(void)  // WtChanged (Options is closing): the table differs from the snapshot
{
    DtFlush(1);
    return !DtSameData(&g_dtT, &g_dtSnap);
}
static void DtDiscard(void)  // WtDiscard (GpLock held): "No" at the exit puts the snapshot back
{
    if (!DtSameData(&g_dtT, &g_dtSnap)) {
        g_dtT = g_dtSnap;
        g_dtT.dirty = 1;
        DtChangedLocked();
        DtWriteLocked("back to the values Options opened with");
    }
    DtFlushLocked(1);
}

// ---------------------------------------------------------------- for the draw (game thread)
static const DtTable *DtDrawSnap(void)
{
    GpLock();
    g_dtDraw = g_dtT;
    GpUnlock();
    return &g_dtDraw;
}
// v3.78 DT378: loghealth.inc's no-drop check: the smallest "any item" chance a monster kill has on this level (the numbers' sum x
// the level factor); the shipped table gives `common` (kDropRates[level].common) exactly. 0 = skip the check (a monster row with a hand-set
// cell or at 0 %: the sum of its numbers is not what a kill rolls)
static float DtMonsterFloor(float mult, float common)  // the level's kDropRates[].mult / .common (0 = Off)
{
    static const unsigned char kMon[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, DTR_WALLMAN, DTR_WALLMAN2, DTR_WALLMAN3, DTR_WHEELCHAIR2 };
    unsigned lo = 0xFFFFFFFFu, allDef = 1;
    int i;
    if (!(mult > 0.0f)) return 0.0f;
    GpLock();
    for (i = 0; i < (int)(sizeof kMon / sizeof kMon[0]); ++i) {
        const int r = kMon[i];
        const unsigned sum = g_dtT.num[r][0] + g_dtT.num[r][1] + g_dtT.num[r][2];
        if (DtRowHasCells(&g_dtT, r) || !sum) {
            lo = 0;
            break;
        }
        allDef &= DtNumsDefault(&g_dtT, r);
        if (sum < lo) lo = sum;
    }
    GpUnlock();
    if (!lo) return 0.0f;
    return allDef ? common : DtChanceF(lo) * mult;
}

// ---------------------------------------------------------------- for the menu (stage 3; the Options thread)
// the shown values come from a copy (DtMenuTable), the edits clamp against the stored Supply Weights (Normal level)
static void DtMenuTable(DtTable *out)
{
    GpLock();
    *out = g_dtT;
    GpUnlock();
}
static int DtEditCommon(void)  // after a change under the lock
{
    g_dtDue = GetTickCount() + DT_SETTLE_MS;
    g_dtUser = 1;
    ++g_dtEdits;
    DtChangedLocked();
    return 1;
}
// v3.85 SH (REVISION 1 F1): wtstore.inc WtEdit's clamp for a Supply share step: 1 = sNew may stand (no enemy's any-item chance at Normal
// passes 100 % that did not before), 0 = refuse the step. Called under GpLock (re-entrant).
static int DtShareStepFits(const unsigned *sOld, const unsigned *sNew, int tilt)
{
    int r;
    GpLock();
    r = DtSharesFit(&g_dtT, sOld, sNew, tilt);
    GpUnlock();
    return r;
}
static int DtEditNum(int row, int g, int value)  // thousandths of a percent; returns the value stored (-1 = bad)
{
    unsigned s[WT_N_MAX];
    int flags, r;
    memset(s, 0, sizeof s);
    flags = WtSupplyShares(s);
    GpLock();
    r = DtSetNum(&g_dtT, row, g, value, s, (flags & WTP_TILT) != 0);
    if (g_dtT.dirty) DtEditCommon();
    GpUnlock();
    return r;
}
static int DtAllocIsDefault(void)  // v3.80 G1: no item sits in another rarity (v3.64's draw may run)
{
    int r;
    GpLock();
    r = WtRarIsDefault(g_dtT.rar);
    GpUnlock();
    return r;
}
static int DtEditRar(int item, int g)  // v3.80 G1: the rarity of an item (WTD_*); returns the value stored (-1 = bad, a supply given Weapon)
{                                      // v3.85 SH: DT_SET_OVER (-2) = refused by the clamp (some enemy's chance would pass 100 %)
    unsigned s[WT_N_MAX];
    int flags, r;
    memset(s, 0, sizeof s);
    flags = WtSupplyShares(s);
    GpLock();
    r = DtSetRarFit(&g_dtT, item, g, s, (flags & WTP_TILT) != 0);
    if (g_dtT.dirty) DtEditCommon();
    GpUnlock();
    return r;
}
static void DtEditResetRar(void)
{
    GpLock();
    DtResetRar(&g_dtT);
    if (g_dtT.dirty) DtEditCommon();
    GpUnlock();
}
static int DtEditCell(int row, int item, int value)  // returns the value stored (-1 = bad)
{
    unsigned s[WT_N_MAX];
    int flags, r;
    memset(s, 0, sizeof s);
    flags = WtSupplyShares(s);
    GpLock();
    r = DtSetCell(&g_dtT, row, item, value, s, (flags & WTP_TILT) != 0);
    if (g_dtT.dirty) DtEditCommon();
    GpUnlock();
    return r;
}
static void DtEditClearCell(int row, int item)
{
    GpLock();
    DtClearCell(&g_dtT, row, item);
    if (g_dtT.dirty) DtEditCommon();
    GpUnlock();
}
static void DtEditResetRow(int row)
{
    GpLock();
    DtResetRow(&g_dtT, row);
    if (g_dtT.dirty) DtEditCommon();
    GpUnlock();
}
static void DtEditResetAll(void)
{
    GpLock();
    DtResetAll(&g_dtT);
    if (g_dtT.dirty) DtEditCommon();
    GpUnlock();
}
// v3.106.0 CHP: the edits of Item Drops and World Items (the rules: chpages_sim.h), ONE locked edit each. A step that does not move the shown number the
// asked way is not kept (nothing is written, nothing gets its *).
static int DtEditChance(int row, int item, int milli, float mult, int dir)  // milli at the Drop Rate in use; row -1 = All Enemies. Returns the chance now, -1 = bad
{
    unsigned s[WT_N_MAX];
    DtTable t;
    int tilt, was, r;
    memset(s, 0, sizeof s);
    tilt = (WtSupplyShares(s) & WTP_TILT) != 0;
    GpLock();
    t = g_dtT;
    was = row < 0 ? ChpDropAll(&t, item, s, tilt, mult) : ChpDropNow(&t, row, item, s, tilt, mult);
    r = row < 0 ? ChpSetDropAll(&t, item, milli, s, tilt, mult) : ChpSetDrop(&t, row, item, milli, s, tilt, mult);
    if (r >= 0 && (dir > 0 ? (r + 5) / 10 > (was + 5) / 10 : (r + 5) / 10 < (was + 5) / 10)) {  // (a press that the row's two decimals would not show is none)
        g_dtT = t;
        DtEditCommon();
    } else if (r >= 0) {
        r = was;
    }
    GpUnlock();
    return r;
}
static int DtResetItemOn(DtTable *t, int item)  // Item Drops > Reset This Item on t; returns 1 when something is another number
{
    const DtTable was = *t;
    unsigned s[WT_N_MAX];
    int tilt;
    memset(s, 0, sizeof s);
    tilt = (WtSupplyShares(s) & WTP_TILT) != 0;
    WtCopy(WT_SUPPLY, s);  // (the stored shares: Eileen's five count with theirs also while hers are out of the drops)
    ChpResetItem(t, item, s, tilt);
    return !DtSameData(t, &was);
}
static int DtEditResetItem(int item)
{
    DtTable t;
    int r;
    GpLock();
    t = g_dtT;
    r = DtResetItemOn(&t, item);
    if (r) {
        g_dtT = t;
        DtEditCommon();
    }
    GpUnlock();
    return r;
}
static void DtEditRarBack(int item)  // World Items > Reset This Item: the default rarity alone (no clamp: DtNominal scales a full row down)
{
    GpLock();
    if (item >= 0 && item < DT_CELLS) DtSetRar(&g_dtT, item, kWtItems[item].drop);
    if (g_dtT.dirty) DtEditCommon();
    GpUnlock();
}
static void DtEditResetPage(void)  // Item Drops > Reset This Page: the five numbers, the hand-set chances and the rarities
{
    GpLock();
    DtResetAll(&g_dtT);
    DtResetRar(&g_dtT);
    if (g_dtT.dirty) DtEditCommon();
    GpUnlock();
}
static int DtRowChangedSnap(int row)  // the yellow mark: the row differs from the snapshot
{
    return g_snapOn && row >= 0 && row < DT_ROWS &&
           (memcmp(g_dtT.num[row], g_dtSnap.num[row], sizeof g_dtT.num[row]) || memcmp(g_dtT.cell[row], g_dtSnap.cell[row], sizeof g_dtT.cell[row]));
}
static void DtSessionLine(void)
{
    int r, n = 0, c = 0;
    for (r = 0; r < DT_ROWS; ++r) n += !DtRowIsDefault(&g_dtT, r), c += DtCellCount(&g_dtT, r);
    Log("drop table: session: %d row(s) differ from the defaults, %d hand-set cell(s); %u edit(s), %u write(s)%s", n, c, g_dtEdits, g_dtWrites,
        g_dtWriteFails ? " (SOME NOT SAVED)" : "");
}
