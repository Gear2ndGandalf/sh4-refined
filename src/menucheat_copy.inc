// menucheat_copy.inc: v3.87 M4: the one copy of the save file (part of menucheat.inc; uses chreset.inc's ChrReadFile / ChrWriteCopy /
// ChrExists, savebanks.inc's sb_active, g_dir). The only code of the menu that writes into save\: new files, never over one.
static int McCopySame(const char *path, const char *d, size_t n)
{
    char *b = NULL;
    size_t m = 0;
    DWORD err = 0;
    const int same = ChrReadFile(path, &b, &m, &err) && m == n && !memcmp(b, d, n);
    if (b) free(b);
    return same;
}
static int McSavePath(char *src, size_t cap)  // v3.87 CR2: the file the game saves to; returns its bank
{
    const int bank = sb_active > 1 ? sb_active : 1;
    if (bank > 1) _snprintf_s(src, cap, _TRUNCATE, "%ssave\\sh4_bank%d.sav", g_dir, bank);
    else _snprintf_s(src, cap, _TRUNCATE, "%ssave\\sh4.sav", g_dir);
    return bank;
}
static int McSaveThere(void) { char s[MAX_PATH]; McSavePath(s, sizeof s); return ChrExists(s); }
// Before a story item, journey, raised Full Health, Difficulty or Eileen value (also for M3's Difficulty row). v3.87 CR2: once for each
// state of the save file, not once a game start: the game can have saved since.
// 1 = there is a copy (or no save file yet: nothing to lose), 0 = refused, said on screen.
static int McSaveCopyOnce(void)
{
    static int s_bank;  // the bank already copied in this run, and the save file as it was then
    static WIN32_FILE_ATTRIBUTE_DATA s_was;
    WIN32_FILE_ATTRIBUTE_DATA now = { 0 };
    int bank, k;
    char src[MAX_PATH], dst[MAX_PATH], tmp[MAX_PATH], newest[MAX_PATH] = "", tail[24] = "";
    char *d = NULL;
    size_t n = 0;
    DWORD err = 0;
    SYSTEMTIME t;
    WIN32_FIND_DATAA fd;
    HANDLE f;
    const char *why = NULL;
    bank = McSavePath(src, sizeof src);
    if (GetFileAttributesExA(src, GetFileExInfoStandard, &now) && s_bank == bank && now.nFileSizeLow == s_was.nFileSizeLow &&
        !CompareFileTime(&now.ftLastWriteTime, &s_was.ftLastWriteTime)) return 1;
    if (bank > 1) sprintf_s(tail, sizeof tail, "_bank%d", bank);
    if (!ChrExists(src)) {
        LogV("menu: no save file yet (%s): nothing to copy", src);
        return 1;  // (asked again next time: a save may exist by then)
    }
    if (!ChrReadFile(src, &d, &n, &err)) why = "it could not be read";
    else if (n != 694288) why = "its size is not a save file's";
    if (!why) {  // the newest copy already holds the same bytes: no second one
        _snprintf_s(tmp, sizeof tmp, _TRUNCATE, "%ssave\\sh4_backup_*%s.sav", g_dir, tail);
        f = FindFirstFileA(tmp, &fd);
        if (f != INVALID_HANDLE_VALUE) {
            do {
                if (strcmp(fd.cFileName, newest) > 0 && (bank > 1 || !strstr(fd.cFileName, "_bank"))) strcpy_s(newest, sizeof newest, fd.cFileName);
            } while (FindNextFileA(f, &fd));
            FindClose(f);
        }
        _snprintf_s(dst, sizeof dst, _TRUNCATE, "%ssave\\%s", g_dir, newest);
        if (newest[0] && McCopySame(dst, d, n)) {
            LogV("menu: %s already holds this save: no new copy", dst);
            s_bank = bank, s_was = now;
            free(d);
            return 1;
        }
        GetLocalTime(&t);
        for (k = 0; k < 26 && !why; ++k) {  // v3.87 CR2: a second copy within one second gets a letter (b, c, ...: it sorts after the first)
            const char let[2] = { (char)(k ? 'a' + k : 0), 0 };
            if (_snprintf_s(dst, sizeof dst, _TRUNCATE, "%ssave\\sh4_backup_%04d%02d%02d_%02d%02d%02d%s%s.sav", g_dir, t.wYear, t.wMonth, t.wDay,
                            t.wHour, t.wMinute, t.wSecond, let, tail) < 0 || strcpy_s(tmp, sizeof tmp, dst) || strcat_s(tmp, sizeof tmp, ".tmp"))
                why = "the path is too long";
            else if (!ChrExists(dst)) break;
        }
        if (!why && !ChrWriteCopy(tmp, d, n, &err)) why = "the copy could not be written or read back equal";
        else if (!why && !MoveFileExA(tmp, dst, 0)) {  // (0: never over a file)
            err = GetLastError();
            DeleteFileA(tmp);  // (our own file, made a moment ago)
            why = "the copy could not get its name";
        }
    }
    if (d) free(d);
    if (why) {
        Log("menu: no copy of %s: %s (error %lu): the action is refused", src, why, err);
        MfSay("Refused: no copy of the save could be made");
        return 0;
    }
    Log("menu: the save was copied first: %s", dst);
    s_bank = bank, s_was = now;
    return 1;
}
