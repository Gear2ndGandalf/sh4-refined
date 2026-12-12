// v3.73.0 P4 (CONTRACT_P3P4 4.1 / 4.4 / 4.5, unit U5): Gameplay > Your Content > Presets. The provider of the dynamic slots 16 .. 34
// (v373_iface.h: Undo Last Preset, Save as Preset, up to 17 presets). Included by sh4windowmod.c after modrows.inc (so after
// gameplay.inc, items.inc, custom.inc, u8path.inc, logcore.inc), only when V373_HAVE_PRESETS is 1. The pure rules are
// src\preset_sim.h (U4; test\preset_sim_test.c); the key table src\preset_keys.h (U3). Everything here is the Windows side:
// listing the folders, reading and writing files, and the three row inputs.
//
// The lists: the writable root <dll folder>SH4Refined\presets\ (root 0), then, only while Your Content is On, custom\presets\
// (root 1) and each placed pack's <pack>\presets\ (root = layer + 1, layer 1.. = g_cuLayer index). A slot is bound to the key
// "<root>|<stem>"; every input lists the folders again and looks the key up (a preset renamed meanwhile: "gone").
// Files: SH4Refined\data\presets_undo.ini (v3.76: was SH4Refined\presets_undo.ini, still read when only it exists; outside presets\, never listed) is written by temp + replace before the first ini key
// of a load; a saved preset is written by temp + rename WITHOUT replace. Never through a link (reparse point) or a folder.
// The engine (dynrows.inc DyRowInput) has already checked the click and played the confirm sound for the three inputs.
#include "preset_sim.h"

#define PS_UNDO_NAME "presets_undo.ini"
#define PS_UNDO_TMP "presets_undo.sh4rtmp"
static char g_psText[PS_FILE_MAX + 2];
static PsFile g_psPf;
static char g_psUndoBuf[40000];
static char g_psOutBuf[PS_FILE_MAX];
static char g_psCurV[PK_N][256];
// ---------------------------------------------------------------- paths
static const char *PsBase(void) { return g_dirU[0] ? g_dirU : g_dir; }  // ends with a backslash
static int PsOwnDir(char *out, size_t cap) { return _snprintf_s(out, cap, _TRUNCATE, "%s" OWN_DIR, PsBase()) > 0; }
// v3.76 L3 (path table OWNP_PRESETS_UNDO): place k of the undo record (0 = data\presets_undo.ini, 1 = the v3.75 place
// SH4Refined\presets_undo.ini) in this site's own string kind (PsBase: UTF-8). tmp = the temp file BESIDE that place.
static int PsUndoPlace(char *out, size_t cap, int tmp, int k)
{
    const char *rel = kOwnItems[OWNP_PRESETS_UNDO].place[k].rel;
    char *sl;
    if (!rel || _snprintf_s(out, cap, _TRUNCATE, "%s" OWN_DIR "\\%s", PsBase(), rel) <= 0) return 0;
    if (!tmp) return 1;
    sl = strrchr(out, '\\');
    return sl && _snprintf_s(sl + 1, cap - (size_t)(sl + 1 - out), _TRUNCATE, "%s", PS_UNDO_TMP) > 0;
}
// The READ path: the new place, else the old one when only it has the file (v3.75 -> v3.76 before the start-up move did it, or a
// move that was refused). Writes always go to place 0 (PsUndoPlace(.., 0, 0)); tmp = its temp.
static int PsUndoPath(char *out, size_t cap, int tmp)
{
    char o[MAX_PATH];
    if (tmp) return PsUndoPlace(out, cap, 1, 0);
    if (!PsUndoPlace(out, cap, 0, 0)) return 0;
    if (U8GetAttr(out) == INVALID_FILE_ATTRIBUTES && PsUndoPlace(o, sizeof o, 0, 1) && U8GetAttr(o) != INVALID_FILE_ATTRIBUTES) {
        strcpy_s(out, cap, o);
        OwnNoteOld(OWNP_PRESETS_UNDO);
    }
    return 1;
}
// The old copy after the new place was written or deleted: it is stale (the new record replaces it) and would be read again
// once the new one is deleted. The mod's own record file, as OwnMutedOldDrop does for the marker.
static void PsUndoOldDrop(void)
{
    char o[MAX_PATH];
    WCHAR w[MAX_PATH];
    if (PsUndoPlace(o, sizeof o, 0, 1) && U8GetAttr(o) != INVALID_FILE_ATTRIBUTES && U8W(o, w, MAX_PATH) && !DeleteFileW(w))
        Log("presets: could not delete the old %s (error %lu)", CuRel(o), (unsigned long)GetLastError());
}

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
// v3.76 L3: the folder that holds file path (data\ for the undo record) exists (made when missing, never through a link)
static int PsEnsureParent(const char *path)
{
    char d[MAX_PATH], *sl;
    if (strcpy_s(d, sizeof d, path) || !(sl = strrchr(d, '\\'))) return 0;
    *sl = 0;
    return PsEnsureDir(d);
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



// ================================================================ v3.74 PACKS374: a pack's settings.ini (PACKS374_SPEC.md Amendment A1)
// The Presets page is gone (the packs are the presets); its file format and presets_undo.ini stay. presets_undo.ini records the
// pack whose settings are applied ([PresetUndo] Pack= / Md5= of its settings.ini, packs_sim.h PkUndoRecord). PsPackSync, at the
// start (custom.inc, the first re-read) and at every Packs switch: the record against the active pack and its file now
// (packs_sim.h PkSyncAction): the same = nothing (a key the user changed in Options while the pack is active is kept);
// different = first the undo file's values back (PsUndoApply), then the active pack's settings.ini applied and recorded
// (PsPackApply: the preset loader's rules: the key table, the skipped machine / folder / key-bind / save-bank / log keys).
// An undo file with no Pack= line (a v3.73 preset's) records no pack: it is not undone; applying a pack replaces it.
static int PsUndoApply(const char *pack, const char *why)  // 1 = every value back (the file deleted); 0 = kept
{
    char p[MAX_PATH], stem[PS_STEM_MAX + 1] = "", waits[400] = "";
    int missing[PK_N], nm = 0, i, nLive = 0, nNext = 0, nFail = 0;
    WCHAR w[MAX_PATH];
    if (!PsUndoPath(p, sizeof p, 0) || U8GetAttr(p) == INVALID_FILE_ATTRIBUTES) return 1;
    if (!CuReadText(p, g_psText, PS_FILE_MAX + 2)) {
        Log("presets: could not read %s: the settings of \"%s\" are not put back", CuRel(p), pack);
        return 0;
    }
    PsUndoParse(g_psText, strlen(g_psText), &g_psPf, missing, &nm, stem, sizeof stem);
    for (i = 0; i < g_psPf.n; ++i) {
        const PkKey *k = &kPkKeys[g_psPf.e[i].pk];
        if (!WritePrivateProfileStringA(k->sect, k->key, g_psPf.e[i].value, g_iniPath)) {
            ++nFail;
            Log("presets: could not write [%s] %s (error %lu)", k->sect, k->key, (unsigned long)GetLastError());
        } else if (k->live) ++nLive;
        else ++nNext, PsWaitAdd(waits, sizeof waits, k->sect);
    }
    for (i = 0; i < nm; ++i) {
        const PkKey *k = &kPkKeys[missing[i]];
        if (!WritePrivateProfileStringA(k->sect, k->key, NULL, g_iniPath)) {
            ++nFail;
            Log("presets: could not remove [%s] %s (error %lu)", k->sect, k->key, (unsigned long)GetLastError());
        } else if (k->live) ++nLive;
        else ++nNext, PsWaitAdd(waits, sizeof waits, k->sect);
    }
    PsApplyLive();
    if (nFail) {
        Log("presets: the settings of the pack \"%s\" put back with %d error(s) (%s): %s kept", pack, nFail, why, PS_UNDO_NAME);
        return 0;
    }
    if (U8W(p, w, MAX_PATH) && !DeleteFileW(w)) Log("presets: could not delete %s (error %lu)", CuRel(p), (unsigned long)GetLastError());
    else PsUndoOldDrop();  // v3.76 L3: (the old copy would be read again now that the new one is gone)
    Log("presets: the settings of the pack \"%s\" put back (%s): %d back, %d at the next start%s%s", pack, why, nLive, nNext,
        waits[0] ? "; waiting for a restart:" : "", waits);
    return 1;
}
static void PsPackApply(const char *folder, const char *md5, const char *why)  // the active pack's settings.ini, recorded
{
    char dir[MAX_PATH], set[MAX_PATH], undoP[MAX_PATH], undoT[MAX_PATH], stem[2 * CU_NAME_MAX + 64], waits[400] = "";
    const char *cur[PK_N];
    DWORD got = 0;
    int i, ul, nLive = 0, nNext = 0, nFail = 0;
    PsSkipCtx ctx;
    if (!CuJoin(dir, sizeof dir, g_cuDir, folder) || !CuJoin(set, sizeof set, dir, "settings.ini") || CuReadRaw(set, g_psText, PS_FILE_MAX + 1, &got) != 1) {
        Log("presets: the settings of the pack \"%s\" could not be read: not applied", folder);
        return;
    }
    ctx.stem = folder, ctx.n = 0;
    PsParse(g_psText, got, &g_psPf, PsOnSkip, &ctx);
    if (ctx.n > 16) Log("presets: \"%s\": %d more keys skipped", folder, ctx.n - 16);
    for (i = 0; i < g_psPf.n; ++i) {
        const PkKey *k = &kPkKeys[g_psPf.e[i].pk];
        GetPrivateProfileStringA(k->sect, k->key, "\x01", g_psCurV[i], sizeof g_psCurV[i], g_iniPath);
        cur[i] = g_psCurV[i][0] == '\x01' && !g_psCurV[i][1] ? NULL : g_psCurV[i];
    }
    _snprintf_s(stem, sizeof stem, _TRUNCATE, "%s\r\nPack=%s\r\nMd5=%s", folder, folder, md5);  // the record lines (PkUndoRecord)
    ul = PsUndoText(&g_psPf, cur, stem, g_psUndoBuf, sizeof g_psUndoBuf);
    // v3.76 L3: the record is written at its NEW place data\ (made here, never through a link), its temp beside it
    if (ul < 0 || !PsOwnDir(undoP, sizeof undoP) || !PsEnsureDir(undoP) || !PsUndoPlace(undoP, sizeof undoP, 0, 0) ||
        !PsUndoPlace(undoT, sizeof undoT, 1, 0) || !PsEnsureParent(undoP) ||
        PsWriteFile(undoP, undoT, g_psUndoBuf, (DWORD)ul, 1) != 1) {
        Log("presets: the settings of the pack \"%s\" not applied: the undo file could not be written%s", folder, ul < 0 ? " (a value could not be kept)" : "");
        return;
    }
    PsUndoOldDrop();
    for (i = 0; i < g_psPf.n; ++i) {
        const PkKey *k = &kPkKeys[g_psPf.e[i].pk];
        if (!WritePrivateProfileStringA(k->sect, k->key, g_psPf.e[i].value, g_iniPath)) {
            ++nFail;
            Log("presets: could not write [%s] %s (error %lu)", k->sect, k->key, (unsigned long)GetLastError());
        } else if (k->live) ++nLive;
        else ++nNext, PsWaitAdd(waits, sizeof waits, k->sect);
    }
    if (nFail) {  // SH4-374-002 (b3): a partly applied pack is not recorded as applied: the next sync puts back and applies again
        _snprintf_s(stem, sizeof stem, _TRUNCATE, "%s\r\nPack=%s\r\nMd5=incomplete", folder, folder);
        ul = PsUndoText(&g_psPf, cur, stem, g_psUndoBuf, sizeof g_psUndoBuf);
        if (ul < 0 || PsWriteFile(undoP, undoT, g_psUndoBuf, (DWORD)ul, 1) != 1)
            Log("presets: %d setting(s) of the pack \"%s\" not written and the undo record could not be marked: they are not retried", nFail, folder);
    }
    PsApplyLive();
    Log("presets: the settings of the pack \"%s\" applied (%s): %d set (%d at the next start), %d skipped%s%s", folder, why, nLive + nNext, nNext,
        g_psPf.skipped + nFail, waits[0] ? "; waiting for a restart:" : "", waits);
}
static void PsPackSync(const char *why)
{
    char dir[MAX_PATH], set[MAX_PATH], p[MAX_PATH], recPack[CU_NAME_MAX], recMd5[40], md5[33] = "";
    DWORD got = 0;
    int hasUndo, act;
    if (g_iniFallback || !g_cuInitDone) return;
    if (g_cuActive[0] && CuJoin(dir, sizeof dir, g_cuDir, g_cuActive) && CuJoin(set, sizeof set, dir, "settings.ini")) {
        const int r = CuReadRaw(set, g_psText, PS_FILE_MAX + 1, &got);
        if (r == 1) PkMd5Hex((const unsigned char *)g_psText, got, md5);
        else if (r == -1) Log("presets: %s is 64 KB or more: not applied", CuRel(set));
    }
    hasUndo = PsUndoPath(p, sizeof p, 0) && U8GetAttr(p) != INVALID_FILE_ATTRIBUTES;
    recPack[0] = recMd5[0] = 0;
    if (hasUndo && CuReadText(p, g_psText, PS_FILE_MAX + 2)) PkUndoRecord(g_psText, recPack, sizeof recPack, recMd5, sizeof recMd5);
    act = PkSyncAction(hasUndo, recPack, recMd5, g_cuActive, md5);
    LogV("presets: the pack settings at %s: recorded %s (%s), in use %s (%s): %s", why, recPack[0] ? recPack : "none", recMd5[0] ? recMd5 : "-",
         g_cuActive[0] ? g_cuActive : "none", md5[0] ? md5 : "no settings.ini", act == PK_SYNC_NONE ? "nothing to do" : act == PK_SYNC_UNDO ? "put back" :
         act == PK_SYNC_APPLY ? "apply" : "put back, then apply");
    if (act == PK_SYNC_NONE) return;
    if ((act & PK_SYNC_UNDO) && !PsUndoApply(recPack, why)) {
        Log("presets: the settings of \"%s\" are not applied: the values before the last pack could not all be put back", g_cuActive);
        return;
    }
    if (act & PK_SYNC_APPLY) PsPackApply(g_cuActive, md5, why);
}
