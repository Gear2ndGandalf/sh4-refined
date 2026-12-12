// v2.1.1: the mod's files are named after SH4 Refined: SH4Refined.ini, SH4Refined.log, SH4Refined.prev.log.
// A folder that ran v2.1 or older has SH4WindowMod.ini / .log / .prev.log. RenameOldFiles (before the log opens):
//   * the settings move to the new name once (only when SH4Refined.ini is missing; with both, the old one is left
//     alone and SH4Refined.ini is used);
//   * SH4Refined.log becomes SH4Refined.prev.log; v3.66 PK366: SH4WindowMod.log / .prev.log are moved into
//     logs\legacy\ (OldNamesMove; up to v3.65 the older one was deleted). Nothing here deletes a file.
// The notes for the log are written to note (the log is not open yet). Used by sh4windowmod.c, test\test_names.c and
// test\ownfolder_test.c. v3.66 PK366: the files live in SH4Refined\ (ownfolder.inc).
#define SH4R_INI "SH4Refined.ini"
#define SH4R_LOG "SH4Refined.log"
#define SH4R_PREV "SH4Refined.prev.log"
#define SH4R_OLD_INI "SH4WindowMod.ini"
#define SH4R_OLD_LOG "SH4WindowMod.log"
#define SH4R_OLD_PREV "SH4WindowMod.prev.log"

static int NamesExist(const char *p) { return GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES; }

static void NamesNote(char *note, size_t size, const char *text)
{
    if (!note || !size) return;
    if (note[0]) strcat_s(note, size, "; ");
    strcat_s(note, size, text);
}

// v3.66 PK366 (PKG-002): v2.1's SH4WindowMod.log / .prev.log in dir are MOVED (never replacing; a same name there gets
// ".legacy") into own\logs\legacy\ (own = SH4Refined\, or dir in the root layout); nothing is deleted any more. Then the v2.1
// ini in dir is renamed SH4Refined.ini as before (ownfolder.inc copies it into SH4Refined\ afterwards). note is appended to.
static void OldNamesMove(const char *dir, const char *own, char *note, size_t noteSize)
{
    static const char *const kOld[2] = { SH4R_OLD_LOG, SH4R_OLD_PREV };
    char ini[MAX_PATH], oIni[MAX_PATH], src[MAX_PATH], dst[MAX_PATH + 16], t[MAX_PATH + 96];
    int k;
    for (k = 0; k < 2; ++k) {
        sprintf_s(src, sizeof src, "%s%s", dir, kOld[k]);
        if (!NamesExist(src)) continue;
        sprintf_s(dst, sizeof dst, "%slogs", own);
        CreateDirectoryA(dst, NULL);
        strcat_s(dst, sizeof dst, "\\legacy");
        CreateDirectoryA(dst, NULL);
        strcat_s(dst, sizeof dst, "\\");
        strcat_s(dst, sizeof dst, kOld[k]);
        if (NamesExist(dst)) strcat_s(dst, sizeof dst, ".legacy");
        if (MoveFileExA(src, dst, 0)) sprintf_s(t, sizeof t, "%s moved to %s (kept)", kOld[k], dst + strlen(dir));
        else sprintf_s(t, sizeof t, "%s left in place (could not be moved to %s, error %lu)", kOld[k], dst + strlen(dir), GetLastError());
        NamesNote(note, noteSize, t);
    }
    sprintf_s(ini, sizeof ini, "%s" SH4R_INI, dir);
    sprintf_s(oIni, sizeof oIni, "%s" SH4R_OLD_INI, dir);
    // the settings
    if (NamesExist(oIni)) {
        if (!NamesExist(ini)) {
            if (MoveFileExA(oIni, ini, 0))
                NamesNote(note, noteSize, SH4R_OLD_INI " renamed " SH4R_INI " (every value kept)");
            else {
                sprintf_s(t, sizeof t, "could not rename " SH4R_OLD_INI " (error %lu)", GetLastError());
                NamesNote(note, noteSize, t);
            }
        } else {
            NamesNote(note, noteSize, SH4R_OLD_INI " left alone: " SH4R_INI " exists and is used");
        }
    }
}

// The previous session's log: SH4Refined.log becomes SH4Refined.prev.log in dir (LogRotate has archived both into
// logs\ before); v2.1's names in dir are handled as OldNamesMove says (into dir\logs\legacy\). The notes go to note.
static void RenameOldFiles(const char *dir, char *note, size_t noteSize)
{
    char log[MAX_PATH], prev[MAX_PATH];
    if (note && noteSize) note[0] = 0;
    sprintf_s(log, sizeof log, "%s" SH4R_LOG, dir);
    sprintf_s(prev, sizeof prev, "%s" SH4R_PREV, dir);
    if (NamesExist(log)) MoveFileExA(log, prev, MOVEFILE_REPLACE_EXISTING);
    OldNamesMove(dir, dir, note, noteSize);  // v3.66 PK366: (Init moves the game folder's into SH4Refined\ first)
}

// v3.76 L1: the same rotation at layout 2's new place: logDir (<own>\logs\) SH4Refined.log becomes SH4Refined.prev.log there (LogRotate
// has archived both first). Nothing when logDir is own (logs\ could not be made: RenameOldFiles did it in own). Nothing is deleted
// but the prev log it replaces (as RenameOldFiles).
static void RenameLogNew(const char *logDir, const char *own)
{
    char log[MAX_PATH], prev[MAX_PATH];
    if (!_stricmp(logDir, own)) return;
    sprintf_s(log, sizeof log, "%s" SH4R_LOG, logDir);
    sprintf_s(prev, sizeof prev, "%s" SH4R_PREV, logDir);
    if (NamesExist(log)) MoveFileExA(log, prev, MOVEFILE_REPLACE_EXISTING);
}

// The settings file to read: SH4Refined.ini, or SH4WindowMod.ini when the rename above failed and only it exists.
static void SettingsPath(const char *dir, char *out, size_t size)
{
    char o[MAX_PATH];
    sprintf_s(out, size, "%s" SH4R_INI, dir);
    sprintf_s(o, sizeof o, "%s" SH4R_OLD_INI, dir);
    if (!NamesExist(out) && NamesExist(o)) strcpy_s(out, size, o);
}
