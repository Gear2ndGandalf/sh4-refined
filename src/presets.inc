// v3.73.0 P4 (CONTRACT_P3P4 4.1 / 4.4 / 4.5, unit U5): Gameplay > Your Content > Presets. The provider of the dynamic slots 16 .. 34
// (v373_iface.h: Undo Last Preset, Save as Preset, up to 17 presets). Included by sh4windowmod.c after modrows.inc (so after
// gameplay.inc, items.inc, custom.inc, u8path.inc, logcore.inc), only when V373_HAVE_PRESETS is 1. The pure rules are
// src\preset_sim.h (U4; test\preset_sim_test.c); the key table src\preset_keys.h (U3). Everything here is the Windows side:
// listing the folders, reading and writing files, and the three row inputs.
//
// The lists: the writable root <dll folder>SH4Refined\presets\ (root 0), then, only while Your Content is On, custom\presets\
// (root 1) and each placed pack's <pack>\presets\ (root = layer + 1, layer 1.. = g_cuLayer index). A slot is bound to the key
// "<root>|<stem>"; every input lists the folders again and looks the key up (a preset renamed meanwhile: "gone").
// Files: SH4Refined\presets_undo.ini (outside presets\, never listed) is written by temp + replace before the first ini key
// of a load; a saved preset is written by temp + rename WITHOUT replace. Never through a link (reparse point) or a folder.
// The engine (dynrows.inc DyRowInput) has already checked the click and played the confirm sound for the three inputs.
#include "preset_sim.h"

#define PS_UNDO_NAME "presets_undo.ini"
#define PS_UNDO_TMP "presets_undo.sh4rtmp"
#define PS_SLOT_UNDO 16
#define PS_SLOT_SAVE 17
#define PS_SLOT_P0 18  // presets 0 .. 6 -> slots 18 .. 24 (page 41), presets 7 .. 16 -> slots 25 .. 34 (page 42)
#define PS_SCAN_MAX 512

typedef struct {
    int root;                 // 0 yours, 1 custom\presets, 2.. a pack (g_cuLayer[root - 1])
    char stem[PS_STEM_MAX + 1];
    char path[MAX_PATH];
    DWORD size;
    char pack[CU_NAME_MAX];   // the pack's name (root >= 2)
} PsItem;
static PsItem g_psItem[PS_LIST_MAX];
static int g_psN, g_psMore;   // presets listed at the last bind; 1 = more than 7 (page 42 has rows)
static char g_psText[PS_FILE_MAX + 2];
static PsFile g_psPf;
static char g_psUndoBuf[40000];
static char g_psOutBuf[PS_FILE_MAX];
static char g_psCurV[PK_N][256];
static char g_psStems[PS_SCAN_MAX][PS_STEM_MAX + 1];

// ---------------------------------------------------------------- paths
static const char *PsBase(void) { return g_dirU[0] ? g_dirU : g_dir; }  // ends with a backslash
static int PsOwnDir(char *out, size_t cap) { return _snprintf_s(out, cap, _TRUNCATE, "%s" OWN_DIR, PsBase()) > 0; }
static int PsMineDir(char *out, size_t cap) { return _snprintf_s(out, cap, _TRUNCATE, "%s" OWN_DIR "\\presets", PsBase()) > 0; }
static int PsUndoPath(char *out, size_t cap, int tmp)
{
    return _snprintf_s(out, cap, _TRUNCATE, "%s" OWN_DIR "\\%s", PsBase(), tmp ? PS_UNDO_TMP : PS_UNDO_NAME) > 0;
}
static int PsContentOn(void) { return g_cuEnabled && g_cuInitDone && g_cuLayerN > 0; }
static int PsRootDir(int root, char *dir, size_t cap)  // 0 = this root has no folder now
{
    if (root == 0) return PsMineDir(dir, cap);
    if (!PsContentOn()) return 0;
    if (root == 1) return g_cuDir[0] && CuJoin(dir, cap, g_cuDir, "presets");
    if (root - 1 >= 1 && root - 1 < g_cuLayerN) return CuJoin(dir, cap, g_cuLayer[root - 1].dir, "presets");
    return 0;
}
static const char *PsRootLabel(const PsItem *it)
{
    return it->root == 0 ? "your presets" : it->root == 1 ? "custom\\presets" : it->pack;
}
static int PsEndsIni(const char *n)
{
    const size_t l = strlen(n);
    return l > 4 && !CuStrICmp(n + l - 4, ".ini");
}

// ---------------------------------------------------------------- the listing (4.1)
// Fills items (max) in root order; *extra = presets found past max. quiet = no log lines. Returns the number listed.
static int PsScan(PsItem *items, int max, int *extra, int quiet)
{
    int n = 0, root, maxRoot = PsContentOn() ? g_cuLayerN : 0, badLogged = 0, bad = 0;
    *extra = 0;
    for (root = 0; root <= maxRoot; ++root) {
        char dir[MAX_PATH];
        CuDirEnt *v;
        int cnt, i, j;
        if (!PsRootDir(root, dir, sizeof dir)) continue;
        cnt = CuDirList(dir, "*.ini", 0, &v);
        for (i = 0; i < cnt; ++i) {
            char stem[PS_STEM_MAX + 1];
            if (!PsEndsIni(v[i].name)) continue;  // (an 8.3 match of *.ini)
            if (!PsStemOk(v[i].name, stem, sizeof stem)) {
                ++bad;
                if (!quiet && badLogged < 16) {
                    ++badLogged;
                    Log("presets: %s\\%s skipped: not a usable preset file name", CuRel(dir), v[i].name);
                }
                continue;
            }
            for (j = 0; j < n && CuStrICmp(items[j].stem, stem); ++j) {}
            if (j < n) {
                if (!quiet) Log("presets: \"%s\" in %s hidden by the one in %s", stem, CuRel(dir), items[j].root == 0 ? "your presets" : "an earlier root");
                continue;
            }
            if (n >= max) {
                ++*extra;
                continue;
            }
            memset(&items[n], 0, sizeof items[n]);
            items[n].root = root;
            strcpy_s(items[n].stem, sizeof items[n].stem, stem);
            if (!CuJoin(items[n].path, sizeof items[n].path, dir, v[i].name)) continue;
            items[n].size = v[i].fd.nFileSizeHigh ? 0xFFFFFFFFu : v[i].fd.nFileSizeLow;
            if (root >= 2) strcpy_s(items[n].pack, sizeof items[n].pack, g_cuLayer[root - 1].name);
            ++n;
        }
        free(v);
    }
    if (!quiet && bad > badLogged) Log("presets: %d more file names skipped (not usable preset names)", bad - badLogged);
    return n;
}
static int PsKeyOf(const PsItem *it, char *key, size_t cap) { return _snprintf_s(key, cap, _TRUNCATE, "%d|%s", it->root, it->stem) > 0; }
// the current list's index of a slot's key (-1 = gone); items / n are the fresh quiet list
static int PsFind(const char *key, const PsItem *items, int n)
{
    int i, root;
    const char *bar;
    if (!key[0] || (bar = strchr(key, '|')) == NULL) return -1;
    root = atoi(key);
    for (i = 0; i < n; ++i)
        if (items[i].root == root && !CuStrICmp(items[i].stem, bar + 1)) return i;
    return -1;
}
// reads an item's file into g_psText: 1 = read (<= 64 KB); the length in *len
static int PsReadItem(const PsItem *it, size_t *len)
{
    if (it->size > PS_FILE_MAX) return 0;
    if (!CuReadText(it->path, g_psText, PS_FILE_MAX + 2)) return 0;
    *len = strlen(g_psText);
    return 1;
}

// ---------------------------------------------------------------- the undo row and the save row (bind)
static void PsRowUndoRefresh(void)
{
    char p[MAX_PATH], stem[PS_STEM_MAX + 1] = "", line[96];
    int missing[PK_N], nm = 0;
    PsFile *v = &g_psPf;
    g_dy[PS_SLOT_UNDO].shown = 1, g_dy[PS_SLOT_UNDO].value = 0, g_dy[PS_SLOT_UNDO].yellow = 0, g_dy[PS_SLOT_UNDO].index = -1;
    g_dy[PS_SLOT_UNDO].key[0] = 0;
    if (!PsUndoPath(p, sizeof p, 0) || U8GetAttr(p) == INVALID_FILE_ATTRIBUTES || !CuReadText(p, g_psText, PS_FILE_MAX + 2)) {
        g_dy[PS_SLOT_UNDO].grey = 1;
        DySetText(PS_SLOT_UNDO, "Undo Last Preset", "Nothing to undo.");
        return;
    }
    PsUndoParse(g_psText, strlen(g_psText), v, missing, &nm, stem, sizeof stem);
    g_dy[PS_SLOT_UNDO].grey = 0;
    _snprintf_s(line, sizeof line, _TRUNCATE, "Put back what \"%s\" changed.", stem[0] ? stem : "the last preset");
    DySetText(PS_SLOT_UNDO, "Undo Last Preset", line);
}
// the next free "My preset N" in the writable root (0 = 99 in use); *dirOk = the folder is usable or absent
static int PsNextFree(int *dirOk)
{
    char dir[MAX_PATH];
    CuDirEnt *v;
    const char *ptr[PS_SCAN_MAX];
    int cnt, i, n = 0;
    *dirOk = 1;
    if (!PsMineDir(dir, sizeof dir)) {
        *dirOk = 0;
        return 0;
    }
    cnt = CuDirList(dir, "*.ini", 0, &v);
    for (i = 0; i < cnt && n < PS_SCAN_MAX; ++i)
        if (PsEndsIni(v[i].name) && PsStemOk(v[i].name, g_psStems[n], sizeof g_psStems[n])) ptr[n] = g_psStems[n], ++n;
    free(v);
    return PsFreeN(ptr, n);
}
static void PsRowSaveRefresh(void)
{
    int dirOk, n;
    char line[64];
    g_dy[PS_SLOT_SAVE].shown = 1, g_dy[PS_SLOT_SAVE].value = 0, g_dy[PS_SLOT_SAVE].yellow = 0, g_dy[PS_SLOT_SAVE].index = -1;
    g_dy[PS_SLOT_SAVE].key[0] = 0;
    if (g_iniFallback) {
        g_dy[PS_SLOT_SAVE].grey = 1;
        DySetText(PS_SLOT_SAVE, "Save as Preset", "SH4Refined.ini is not writable.");
        return;
    }
    n = PsNextFree(&dirOk);
    g_dy[PS_SLOT_SAVE].grey = n == 0;
    if (n == 0) _snprintf_s(line, sizeof line, _TRUNCATE, "99 saved presets: rename some first.");
    else _snprintf_s(line, sizeof line, _TRUNCATE, "Save these settings as My preset %d.", n);
    DySetText(PS_SLOT_SAVE, "Save as Preset", line);
}

// ---------------------------------------------------------------- the provider (2.2)
static char g_psSlotPack[DY_N][CU_NAME_MAX];  // v3.73 fix round: the pack a slot's preset came from ("" = root 0 / 1)
static void PsBindSlot(int slot, int idx)
{
    const PsItem *it = &g_psItem[idx];
    char line[96] = "";
    strcpy_s(g_psSlotPack[slot], CU_NAME_MAX, it->root >= 2 ? it->pack : "");
    g_dy[slot].shown = 1, g_dy[slot].value = 0, g_dy[slot].yellow = 0, g_dy[slot].index = idx;
    g_dy[slot].grey = 0;
    if (!PsKeyOf(it, g_dy[slot].key, sizeof g_dy[slot].key)) g_dy[slot].key[0] = 0;
    if (g_iniFallback) {
        g_dy[slot].grey = 1;
        strcpy_s(line, sizeof line, "SH4Refined.ini is not writable.");
    } else if (it->size > PS_FILE_MAX) {
        g_dy[slot].grey = 1;
        strcpy_s(line, sizeof line, "Over 64 KB: this file is not loaded.");
    } else {
        size_t len;
        if (PsReadItem(it, &len)) {
            PsParse(g_psText, len, &g_psPf, NULL, NULL);
            if (!PsLine(&g_psPf, it->stem, it->root, PsRootLabel(it), line, sizeof line)) line[0] = 0;
        } else {
            g_dy[slot].grey = 1;
            strcpy_s(line, sizeof line, "This file could not be read.");
        }
    }
    DySetText(slot, it->stem, line);
}
static void PsBindPage(int lp)
{
    int extra = 0, i;
    if (lp != 41 && lp != 42) return;
    g_psN = PsScan(g_psItem, PS_LIST_MAX, &extra, lp != 41);
    g_psMore = g_psN > 7;
    if (lp == 41 && extra > 0) Log("presets: %d presets not listed (%d at most)", extra, PS_LIST_MAX);
    if (lp == 41) {
        PsRowUndoRefresh();
        PsRowSaveRefresh();
        for (i = 0; i < 7; ++i) {
            if (i < g_psN) PsBindSlot(PS_SLOT_P0 + i, i);
            else DyHideSlots(PS_SLOT_P0 + i, PS_SLOT_P0 + i);
        }
    } else {
        for (i = 7; i < PS_LIST_MAX; ++i) {
            if (i < g_psN) PsBindSlot(PS_SLOT_P0 + i, i);
            else DyHideSlots(PS_SLOT_P0 + i, PS_SLOT_P0 + i);
        }
    }
}
static int PsShownMore(void) { return g_psMore; }

// ---------------------------------------------------------------- file writing (section 5)
// 1 = written; 0 = failed (logged, temp deleted); -1 = replace == 0 and the file exists. Never through a link or onto a folder.
static int PsWriteFile(const char *path, const char *tmp, const char *data, DWORD len, int replace)
{
    WCHAR wp[MAX_PATH], wt[MAX_PATH];
    HANDLE h;
    DWORD put = 0, a, err = 0;
    int ok;
    if (!U8W(path, wp, MAX_PATH) || !U8W(tmp, wt, MAX_PATH)) {
        Log("presets: could not write %s (error %lu)", CuRel(path), (unsigned long)ERROR_BAD_PATHNAME);
        return 0;
    }
    a = GetFileAttributesW(wp);
    if (a != INVALID_FILE_ATTRIBUTES) {
        if (!replace) return -1;
        if (a & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)) {
            Log("presets: %s refused: it is a link or a folder", CuRel(path));
            return 0;
        }
    }
    a = GetFileAttributesW(wt);
    if (a != INVALID_FILE_ATTRIBUTES && (a & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY))) {
        Log("presets: %s refused: it is a link or a folder", CuRel(tmp));
        return 0;
    }
    h = CreateFileW(wt, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        Log("presets: could not write %s (error %lu)", CuRel(tmp), (unsigned long)GetLastError());
        return 0;
    }
    ok = WriteFile(h, data, len, &put, NULL) && put == len && FlushFileBuffers(h);
    if (!ok) err = GetLastError();
    CloseHandle(h);
    if (ok) {
        ok = MoveFileExW(wt, wp, (replace ? MOVEFILE_REPLACE_EXISTING : 0) | MOVEFILE_WRITE_THROUGH);
        if (!ok) err = GetLastError();
    }
    if (!ok) {
        DeleteFileW(wt);
        if (!replace && (err == ERROR_ALREADY_EXISTS || err == ERROR_FILE_EXISTS)) return -1;
        Log("presets: could not write %s (error %lu)", CuRel(path), (unsigned long)err);
        return 0;
    }
    return 1;
}
// the SH4Refined\ folder exists (created when missing, never through a link)
static int PsEnsureDir(const char *dir)
{
    WCHAR w[MAX_PATH];
    DWORD a = U8GetAttr(dir);
    if (a == INVALID_FILE_ATTRIBUTES) {
        if (!U8W(dir, w, MAX_PATH) || (!CreateDirectoryW(w, NULL) && GetLastError() != ERROR_ALREADY_EXISTS)) {
            Log("presets: could not write %s (error %lu)", CuRel(dir), (unsigned long)GetLastError());
            return 0;
        }
        a = U8GetAttr(dir);
    }
    if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY) || (a & FILE_ATTRIBUTE_REPARSE_POINT)) {
        Log("presets: %s refused: not a plain folder", CuRel(dir));
        return 0;
    }
    return 1;
}

// ---------------------------------------------------------------- 4.4: what a preset load / undo calls
static void PsApplyLive(void)
{
    WIN32_FILE_ATTRIBUTE_DATA a;
    GpIniReread();  // [Gameplay] and every module of its chain; takes GpLock itself (a CRITICAL_SECTION: re-entrant)
    {   // the body of SpIniPoll (items.inc): [Items]
        const LONG b = g_sparkleOn;
        SpReadIni();
        if ((g_sparkleOn != 0) != (b != 0)) g_snapShine = g_sparkleOn != 0;
    }
    if (GetFileAttributesExA(g_iniPath, GetFileExInfoStandard, &a)) g_gpIniTime = a.ftLastWriteTime, g_spIniTime = a.ftLastWriteTime;  // the polls do not run twice
}

// ---------------------------------------------------------------- 4.5: Load
typedef struct { const char *stem; int n; } PsSkipCtx;
static void PsOnSkip(void *ctx, int why, const char *sect, const char *key)
{
    PsSkipCtx *c = (PsSkipCtx *)ctx;
    if (++c->n <= 16) Log("presets: \"%s\": skipped %s.%s: %s", c->stem, sect ? sect : "?", key ? key : "?", PsWhyText(why));
}
static void PsWaitAdd(char *list, size_t cap, const char *sect)
{
    char probe[80];
    _snprintf_s(probe, sizeof probe, _TRUNCATE, " %s,", sect);
    if (strstr(list, probe)) return;
    if (strlen(list) + strlen(probe) < cap) strcat_s(list, cap, probe);
}
static int PsLoadInput(int slot)
{
    PsItem fresh[PS_LIST_MAX], *it;
    int extra, n, idx, i, nLive = 0, nNext = 0, nFail = 0;
    size_t len;
    PsSkipCtx ctx;
    char undoP[MAX_PATH], undoT[MAX_PATH], line[96], waits[400] = "", buf[256];
    const char *cur[PK_N];
    int ul;
    if (slot < PS_SLOT_P0 || slot >= DY_N) return 0;
    if (g_iniFallback) {
        g_dy[slot].grey = 1;
        DySetLine(slot, "SH4Refined.ini is not writable.");
        return 0;
    }
    n = PsScan(fresh, PS_LIST_MAX, &extra, 1);
    idx = PsFind(g_dy[slot].key, fresh, n);
    // v3.73 fix round: a root number is a layer index; after a rescan it may name another pack. Never load that one.
    if (idx >= 0 && fresh[idx].root >= 2 && CuStrICmp(fresh[idx].pack, g_psSlotPack[slot])) idx = -1;
    if (idx < 0) {
        DySetLine(slot, "This preset is gone: open the page again.");
        Log("presets: slot %d (%s): the preset is gone from the list", slot, g_dy[slot].key);
        return 0;
    }
    it = &fresh[idx];
    if (it->size > PS_FILE_MAX) {
        DySetLine(slot, "Over 64 KB: this file is not loaded.");
        Log("presets: \"%s\" refused: %lu bytes (64 KB at most)", it->stem, (unsigned long)it->size);
        return 0;
    }
    if (!PsReadItem(it, &len)) {
        DySetLine(slot, "This file could not be read.");
        Log("presets: could not read %s", CuRel(it->path));
        return 0;
    }
    ctx.stem = it->stem, ctx.n = 0;
    PsParse(g_psText, len, &g_psPf, PsOnSkip, &ctx);
    if (ctx.n > 16) Log("presets: \"%s\": %d more keys skipped", it->stem, ctx.n - 16);
    if (g_psPf.n == 0) {
        DySetLine(slot, "No settings in this preset.");
        Log("presets: \"%s\" has no usable setting (%d skipped): nothing loaded", it->stem, g_psPf.skipped);
        return 0;
    }
    // the values now, raw (absent = "\x01"), then the undo file; nothing is written to the ini unless it is safe
    for (i = 0; i < g_psPf.n; ++i) {
        const PkKey *k = &kPkKeys[g_psPf.e[i].pk];
        GetPrivateProfileStringA(k->sect, k->key, "\x01", g_psCurV[i], sizeof g_psCurV[i], g_iniPath);
        cur[i] = g_psCurV[i][0] == '\x01' && !g_psCurV[i][1] ? NULL : g_psCurV[i];
    }
    ul = PsUndoText(&g_psPf, cur, it->stem, g_psUndoBuf, sizeof g_psUndoBuf);
    if (ul < 0 || !PsOwnDir(undoP, sizeof undoP) || !PsEnsureDir(undoP) || !PsUndoPath(undoP, sizeof undoP, 0) ||
        !PsUndoPath(undoT, sizeof undoT, 1) || PsWriteFile(undoP, undoT, g_psUndoBuf, (DWORD)ul, 1) != 1) {
        DySetLine(slot, "Could not save the undo file: not loaded.");
        Log("presets: \"%s\" not loaded: the undo file could not be written%s", it->stem, ul < 0 ? " (a value could not be kept)" : "");
        return 0;
    }
    for (i = 0; i < g_psPf.n; ++i) {
        const PkKey *k = &kPkKeys[g_psPf.e[i].pk];
        if (!WritePrivateProfileStringA(k->sect, k->key, g_psPf.e[i].value, g_iniPath)) {
            ++nFail;
            Log("presets: could not write [%s] %s (error %lu)", k->sect, k->key, (unsigned long)GetLastError());
        } else if (k->live) {
            ++nLive;
        } else {
            ++nNext;
            PsWaitAdd(waits, sizeof waits, k->sect);
        }
    }
    PsApplyLive();
    (void)buf;
    _snprintf_s(line, sizeof line, _TRUNCATE, "Loaded: %d set, %d at next start, %d skipped.", nLive + nNext, nNext, g_psPf.skipped + nFail);
    DySetLine(slot, line);
    Log("presets: \"%s\" loaded from %s: %d set (%d at the next start), %d skipped%s%s", it->stem, PsRootLabel(it), nLive + nNext, nNext,
        g_psPf.skipped + nFail, waits[0] ? "; waiting for a restart:" : "", waits);
    PsRowUndoRefresh();
    return 0;
}

// ---------------------------------------------------------------- 4.5: Undo Last Preset
static int PsUndoInput(int slot)
{
    char p[MAX_PATH], stem[PS_STEM_MAX + 1] = "", line[96], waits[400] = "";
    int missing[PK_N], nm = 0, i, nLive = 0, nNext = 0, nFail = 0;
    size_t len;
    WCHAR w[MAX_PATH];
    if (slot != PS_SLOT_UNDO) return 0;
    if (g_iniFallback) {
        DySetLine(slot, "SH4Refined.ini is not writable.");
        return 0;
    }
    if (!PsUndoPath(p, sizeof p, 0) || U8GetAttr(p) == INVALID_FILE_ATTRIBUTES) {
        g_dy[slot].grey = 1;
        DySetLine(slot, "Nothing to undo.");
        return 0;
    }
    if (!CuReadText(p, g_psText, PS_FILE_MAX + 2)) {
        DySetLine(slot, "The undo file could not be read.");
        Log("presets: could not read %s", CuRel(p));
        return 0;
    }
    len = strlen(g_psText);
    PsUndoParse(g_psText, len, &g_psPf, missing, &nm, stem, sizeof stem);
    for (i = 0; i < g_psPf.n; ++i) {
        const PkKey *k = &kPkKeys[g_psPf.e[i].pk];
        if (!WritePrivateProfileStringA(k->sect, k->key, g_psPf.e[i].value, g_iniPath)) {
            ++nFail;
            Log("presets: could not write [%s] %s (error %lu)", k->sect, k->key, (unsigned long)GetLastError());
        } else if (k->live) {
            ++nLive;
        } else {
            ++nNext;
            PsWaitAdd(waits, sizeof waits, k->sect);
        }
    }
    for (i = 0; i < nm; ++i) {
        const PkKey *k = &kPkKeys[missing[i]];
        if (!WritePrivateProfileStringA(k->sect, k->key, NULL, g_iniPath)) {
            ++nFail;
            Log("presets: could not remove [%s] %s (error %lu)", k->sect, k->key, (unsigned long)GetLastError());
        } else if (k->live) {
            ++nLive;
        } else {
            ++nNext;
            PsWaitAdd(waits, sizeof waits, k->sect);
        }
    }
    PsApplyLive();
    if (nFail) {
        _snprintf_s(line, sizeof line, _TRUNCATE, "Undone with %d errors: the undo file is kept.", nFail);
        DySetLine(slot, line);
        Log("presets: undo of \"%s\": %d back, %d at the next start, %d could not be written: %s kept", stem, nLive, nNext, nFail, PS_UNDO_NAME);
        return 0;
    }
    if (U8W(p, w, MAX_PATH) && !DeleteFileW(w))
        Log("presets: could not delete %s (error %lu)", CuRel(p), (unsigned long)GetLastError());
    PsRowUndoRefresh();
    _snprintf_s(line, sizeof line, _TRUNCATE, "Undone: %d back, %d at next start.", nLive, nNext);
    DySetLine(slot, line);
    Log("presets: undo of \"%s\": %d back, %d at the next start%s%s", stem, nLive, nNext, waits[0] ? "; waiting for a restart:" : "", waits);
    return 0;
}

// ---------------------------------------------------------------- 4.5: Save as Preset
static int PsSaveInput(int slot)
{
    char dir[MAX_PATH], own[MAX_PATH], path[MAX_PATH], tmp[MAX_PATH], line[96];
    const char *val[PK_N];
    int i, nKeys = 0, tries, r = 0, dirOk, num = 0, tl;
    if (slot != PS_SLOT_SAVE) return 0;
    if (g_iniFallback) {
        DySetLine(slot, "SH4Refined.ini is not writable.");
        return 0;
    }
    if (!PsOwnDir(own, sizeof own) || !PsMineDir(dir, sizeof dir) || !PsEnsureDir(own) || !PsEnsureDir(dir)) {
        DySetLine(slot, "Could not save: the folder is not usable.");
        return 0;
    }
    for (i = 0; i < PK_N; ++i) {
        GetPrivateProfileStringA(kPkKeys[i].sect, kPkKeys[i].key, "\x01", g_psCurV[i], sizeof g_psCurV[i], g_iniPath);
        if (g_psCurV[i][0] == '\x01' && !g_psCurV[i][1]) val[i] = NULL;
        else val[i] = g_psCurV[i], ++nKeys;
    }
    tl = PsSaveText(val, g_psOutBuf, sizeof g_psOutBuf);
    if (tl < 0) {
        DySetLine(slot, "Could not save: too many settings.");
        Log("presets: the saved text does not fit");
        return 0;
    }
    for (tries = 0; tries < 2; ++tries) {
        num = PsNextFree(&dirOk);
        if (num == 0) {
            g_dy[slot].grey = 1;
            DySetLine(slot, "99 saved presets: rename some first.");
            Log("presets: 99 saved presets: not saved");
            return 0;
        }
        if (_snprintf_s(path, sizeof path, _TRUNCATE, "%s\\My preset %d.ini", dir, num) < 0 ||
            _snprintf_s(tmp, sizeof tmp, _TRUNCATE, "%s\\My preset %d.sh4rtmp", dir, num) < 0) {
            DySetLine(slot, "Could not save: the path is too long.");
            return 0;
        }
        r = PsWriteFile(path, tmp, g_psOutBuf, (DWORD)tl, 0);
        if (r != -1) break;  // -1 = a file of that name appeared meanwhile: the next free N, once
    }
    if (r != 1) {
        DySetLine(slot, "Could not save the preset.");
        if (r == -1) Log("presets: could not write %s: the name was taken twice", CuRel(path));
        return 0;
    }
    _snprintf_s(line, sizeof line, _TRUNCATE, "Saved as My preset %d.", num);
    DySetLine(slot, line);
    Log("presets: saved \"My preset %d\" (%d keys) in %s", num, nKeys, CuRel(dir));
    return 0;
}
