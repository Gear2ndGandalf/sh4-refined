// v3.85.0 RST: the one-time reset of the Chances pages' numbers at the first start of v3.85.0 (chreset_sim.h: what is rewritten). The
// file work, in this order, from ReadIni right after CreateIni and BEFORE any other read of SH4Refined.ini's settings (so every store
// parses the rewritten text: the values in memory are a fresh install's; nothing is parsed before and kept):
//   1. no write possible (g_iniFallback), the file unreadable or over CHR_FILE_MAX: nothing; said; tried again at the next start;
//   2. the marker [Randomizer] ChancesReset >= 385: nothing (a second start leaves the file byte for byte), a leftover copy .tmp renamed;
//   3. read-only file: nothing; said; tried again at the next start;
//   4. nothing to reset (no such section: a new install, or the sections already hold the default text): the marker alone, no copy;
//   5. the copy SH4Refined.ini.before_v3.85_reset ALREADY exists: a reset finished before (the copy gets its name only after the
//      rewrite succeeded) and the player put the old file back without the marker: NOT reset again, the marker alone, no copy;
//   6. else: the bytes read to <copy>.<pid>_<tick>.tmp (CREATE_NEW, read back equal; failure: nothing; said; next start); the ini read
//      again (must equal the bytes read); the new text to SH4Refined.ini.rst.<pid>_<tick>.tmp (flushed), ReplaceFileA over
//      SH4Refined.ini (MoveFileExA as the fallback; failure: both temps deleted, nothing changed; said; next start), then the copy's
//      temp renamed to <copy> (never over an existing file). One log line; the player's notice (ChrSayTake).
// Custom-content packs' settings.ini and the preset texts are never opened here (only g_iniPath). Included by wtstore.inc after
// dtstore.inc; needs g_iniPath, g_iniFallback, Log.
// v3.85 fix 1 (Codex pass 1, finding 2: two game processes starting together): the WHOLE reset runs under a named mutex per ini path
// (Local\SH4Refined.ChancesReset.<hash>), taken BEFORE the read (so the marker / copy checks see the other process's finished work)
// and released after the copy's rename. A process that cannot take it within CHR_LOCK_WAIT_MS does not reset this start (said;
// ReadIni's own reads come after, so it reads the file as the other process left it). The copy is written from the very bytes read
// (not CopyFile) to a temp name unique to the process (<copy>.<pid>_<tick>.tmp, CREATE_NEW: never over a file), read back and
// compared byte for byte; the ini is read again just before the replace and must still equal those bytes; the copy gets its final
// name with MoveFileExA(.., 0) (fails if it exists: never overwritten). The new text's temp is unique to the process too.
#include "chreset_sim.h"

#define CHR_COPY_SUFFIX ".before_v3.85_reset"
#define CHR_SAY "Chances reset to the new defaults; old ini kept."  // the player's notice (48 characters; the log names the file)
static int g_chrSayPending;    // this start reset the file: the notice waits (ChrSayTake)
static int g_chrResetThisStart;

// merge hook: the player's notice once (NULL = none / taken). Not thread-safe by design: one caller (the notice's draw / page open).
static const char *ChrSayTake(void)
{
    if (!g_chrSayPending) return NULL;
    g_chrSayPending = 0;
    return CHR_SAY;
}
// fix 1 (Codex pass 1, finding 4): the notice's clock, as chances.inc CnRstNotice uses it (host-tested): state 0 = not asked yet, 1 =
// showing (CHR_SAY_MS from the first ask), 2 = done / none. 1 = show the notice now. ChrSayTake is asked once per process.
#define CHR_SAY_MS 12000
static int ChrNoticeStep(int *state, DWORD *end, DWORD now)
{
    if (*state == 0) {
        *state = ChrSayTake() ? 1 : 2;
        *end = now + CHR_SAY_MS;
    }
    if (*state != 1) return 0;
    if ((int)(*end - now) <= 0) {
        *state = 2;
        return 0;
    }
    return 1;
}

#define CHR_LOCK_WAIT_MS 2000  // fix 1: how long a start waits for another process's reset (a reset takes milliseconds)
#ifndef CHR_TEST_HOOK
#define CHR_TEST_HOOK(stage, copyTmp) ((void)0)  // (chreset_test.c: 1 = after the read, 2 = before the replace: race windows, faults)
#endif
// 1 = read (*buf malloc), 0 = error (*err). fix 1: no other writer while it is read (FILE_SHARE_READ only: a writer = an error, next start)
static int ChrReadFile(const char *path, char **buf, size_t *n, DWORD *err)
{
    HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    LARGE_INTEGER sz;
    DWORD got = 0;
    *buf = NULL, *n = 0, *err = 0;
    if (h == INVALID_HANDLE_VALUE) {
        *err = GetLastError();
        return 0;
    }
    if (!GetFileSizeEx(h, &sz) || sz.QuadPart > (LONGLONG)CHR_FILE_MAX) {
        *err = sz.QuadPart > (LONGLONG)CHR_FILE_MAX ? ERROR_FILE_TOO_LARGE : GetLastError();
        CloseHandle(h);
        return 0;
    }
    *buf = (char *)malloc((size_t)sz.QuadPart + 1);
    if (!*buf || (sz.QuadPart && (!ReadFile(h, *buf, (DWORD)sz.QuadPart, &got, NULL) || got != (DWORD)sz.QuadPart))) {
        *err = *buf ? GetLastError() : ERROR_NOT_ENOUGH_MEMORY;
        CloseHandle(h);
        free(*buf), *buf = NULL;
        return 0;
    }
    CloseHandle(h);
    (*buf)[got] = 0;
    *n = got;
    return 1;
}
static int ChrWriteFile(const char *path, const char *d, size_t n, DWORD *err)  // CREATE_ALWAYS, flushed; 1 = written
{
    HANDLE h = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    DWORD put = 0;
    int ok;
    if (h == INVALID_HANDLE_VALUE) {
        *err = GetLastError();
        return 0;
    }
    ok = (!n || (WriteFile(h, d, (DWORD)n, &put, NULL) && put == (DWORD)n)) && FlushFileBuffers(h);
    if (!ok) *err = GetLastError();
    CloseHandle(h);
    if (!ok) DeleteFileA(path);
    return ok;
}
static int ChrExists(const char *p) { return GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES; }

// fix 1: the copy of the old file from the bytes read, CREATE_NEW (never over a file), flushed, then read back: 1 = it holds exactly d
static int ChrWriteCopy(const char *path, const char *d, size_t n, DWORD *err)
{
    HANDLE h = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    DWORD put = 0, e2 = 0;
    char *back = NULL;
    size_t bn = 0;
    int ok;
    if (h == INVALID_HANDLE_VALUE) {
        *err = GetLastError();
        return 0;
    }
    ok = (!n || (WriteFile(h, d, (DWORD)n, &put, NULL) && put == (DWORD)n)) && FlushFileBuffers(h);
    if (!ok) *err = GetLastError();
    CloseHandle(h);
    if (ok) {
        ok = ChrReadFile(path, &back, &bn, &e2) && bn == n && !memcmp(back, d, n);
        if (!ok) *err = e2 ? e2 : ERROR_INVALID_DATA;
        free(back);
    }
    if (!ok) DeleteFileA(path);
    return ok;
}
// fix 1: the mutex that serialises the reset between processes on the same ini (the name from the path, case-blind)
static HANDLE ChrLock(const char *ini, DWORD *how)  // the held mutex, or NULL (*how: WAIT_TIMEOUT or an error)
{
    char name[64];
    unsigned h = 2166136261u;
    const char *p;
    HANDLE m;
    DWORD w;
    for (p = ini; *p; ++p) {
        char ch = *p;
        if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
        if (ch == '/') ch = '\\';
        h = (h ^ (unsigned char)ch) * 16777619u;
    }
    _snprintf_s(name, sizeof name, _TRUNCATE, "Local\\SH4Refined.ChancesReset.%08x", h);
    m = CreateMutexA(NULL, FALSE, name);
    if (!m) {
        *how = GetLastError();
        return NULL;
    }
    w = WaitForSingleObject(m, CHR_LOCK_WAIT_MS);
    if (w == WAIT_OBJECT_0 || w == WAIT_ABANDONED) {  // (abandoned: a holder died; every step below is safe to repeat)
        *how = w;
        return m;
    }
    *how = w == WAIT_TIMEOUT ? WAIT_TIMEOUT : GetLastError();
    CloseHandle(m);
    return NULL;
}
// fix 1: a copy left under its temp name by a crash after the replace gets its final name (the newest such temp; never over a file)
static void ChrNameLeftover(const char *copy)
{
    char pat[MAX_PATH + 48], best[MAX_PATH + 48], full[MAX_PATH + 48], *slash;
    const char *base;
    WIN32_FIND_DATAA fd;
    HANDLE f;
    FILETIME bt = { 0, 0 };
    size_t bl, dl;
    best[0] = 0;
    if (ChrExists(copy) || _snprintf_s(pat, sizeof pat, _TRUNCATE, "%s.*.tmp", copy) < 0) return;
    slash = strrchr(pat, '\\');
    base = strrchr(copy, '\\');
    base = base ? base + 1 : copy;
    bl = strlen(base);
    dl = slash ? (size_t)(slash - pat) + 1 : 0;
    f = FindFirstFileA(pat, &fd);
    if (f == INVALID_HANDLE_VALUE) return;
    do {  // only <copy>.<digits>_<digits>.tmp (FindFirstFile also matches short names)
        const char *q = fd.cFileName + bl + 1;
        size_t ql = strlen(fd.cFileName);
        int okName = ql > bl + 5 && !_strnicmp(fd.cFileName, base, bl) && fd.cFileName[bl] == '.' && !_stricmp(fd.cFileName + ql - 4, ".tmp");
        for (; okName && q < fd.cFileName + ql - 4; ++q) okName = (*q >= '0' && *q <= '9') || *q == '_';
        if (!okName || (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
        if (!best[0] || CompareFileTime(&fd.ftLastWriteTime, &bt) > 0) {
            if (dl + strlen(fd.cFileName) + 1 > sizeof best) continue;
            memcpy(best, pat, dl), strcpy_s(best + dl, sizeof best - dl, fd.cFileName);
            bt = fd.ftLastWriteTime;
        }
    } while (FindNextFileA(f, &fd));
    FindClose(f);
    if (!best[0] || _snprintf_s(full, sizeof full, _TRUNCATE, "%s", best) < 0) return;
    if (MoveFileExA(full, copy, 0))
        Log("chances reset: done before; the copy of the old settings got its name: %s", copy);
    else  // fix 2: said every start while it fails, with the temp's full name (the old values are there)
        Log("chances reset: done before; the copy of the old settings could not be renamed (error %lu): your old settings are in %s; "
            "tried again at the next start", GetLastError(), full);
}

// the new text over the ini in one step (ReplaceFileA keeps the file's attributes and ACL; MoveFileExA as WriteIni does if it fails)
static int ChrReplace(const char *ini, const char *tmp, DWORD *err)
{
    if (ReplaceFileA(ini, tmp, NULL, REPLACEFILE_IGNORE_MERGE_ERRORS, NULL, NULL)) return 1;
    *err = GetLastError();
    if (*err == ERROR_UNABLE_TO_MOVE_REPLACEMENT_2) return 0;  // (not reached: no backup name is given)
    if (ChrExists(tmp) && MoveFileExA(tmp, ini, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return 1;
    *err = GetLastError();
    return 0;
}

static void ChrSectList(unsigned bits, char *b, size_t cap)  // "[DropTable] [SupplyWeights]"
{
    int s;
    size_t o = 0;
    b[0] = 0;
    for (s = 0; s < CHR_S_N; ++s)
        if (bits >> s & 1u) {
            int k = _snprintf_s(b + o, cap - o, _TRUNCATE, "%s[%s]", o ? " " : "", kChrSect[s]);
            if (k < 0) break;
            o += (size_t)k;
        }
    if (!o) _snprintf_s(b, cap, _TRUNCATE, "none");
}

static void ChrRunLocked(const char *copy, const char *copyTmp, const char *tmp)  // (the mutex is held)
{
    char list[200];
    char *in = NULL, *out = NULL, *again = NULL;
    size_t n = 0, outN = 0, againN = 0;
    DWORD err = 0, attr;
    ChrInfo info;
    int rc, s, unk = 0, drop = 0, copied = 0, markOnly = 0;
    const char *why = NULL;
    if (!ChrReadFile(g_iniPath, &in, &n, &err)) {
        Log("chances reset: SH4Refined.ini could not be read (error %lu): not reset; tried again at the next start", err);
        return;
    }
    CHR_TEST_HOOK(1, copyTmp);
    rc = ChrTransform(in, n, CHR_RESET, &out, &outN, &info);
    if (rc == CHR_MARKED) {  // done before: nothing changes (a copy left under its temp name by a crash gets its name)
        ChrNameLeftover(copy);
        free(in);
        return;
    }
    if (rc == CHR_UNSURE) {  // fix 1: a Chances section the reset would miss: nothing written, no marker
        Log("chances reset: %d line(s) of SH4Refined.ini look like a Chances section's header but cannot be read as one (a stray byte before '['?): "
            "nothing changed, no marker; tried again at the next start", info.unsure);
        free(in);
        return;
    }
    if (rc == CHR_UNREAD) {  // fix 2: UTF-16 or no section header at all: nothing written, no marker
        Log("chances reset: SH4Refined.ini %s: nothing changed, no marker; tried again at the next start",
            info.unread == 4 ? "has text but no [section] header the reset can read (another encoding?)" : "is saved as UTF-16 (Unicode), which the reset cannot read");
        free(in);
        return;
    }
    if (rc != CHR_OK) {
        Log("chances reset: SH4Refined.ini could not be prepared (out of memory or a section text too long): not reset; tried again at the next start");
        free(in);
        return;
    }
    attr = GetFileAttributesA(g_iniPath);
    if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_READONLY)) {
        Log("chances reset: SH4Refined.ini is read-only: the Chances numbers are NOT reset; tried again at the next start");
        goto end;
    }
    if (info.changed && ChrExists(copy)) {  // 5: put back by the player after an earlier reset: respected
        free(out), out = NULL;
        if (ChrTransform(in, n, CHR_MARK_ONLY, &out, &outN, NULL) != CHR_OK) {
            Log("chances reset: SH4Refined.ini could not be prepared for the marker: tried again at the next start");
            goto end;
        }
        markOnly = 1;
    }
    if (info.changed && !markOnly) {  // 6: the copy first (under its temp name; its final name only once the rewrite stands)
        if (!ChrWriteCopy(copyTmp, in, n, &err)) {
            Log("chances reset: the copy %s could not be made or read back equal (error %lu): the Chances numbers are NOT reset; tried again at the next start", copyTmp, err);
            goto end;
        }
        copied = 1;
    }
    CHR_TEST_HOOK(2, copyTmp);
    if (!ChrReadFile(g_iniPath, &again, &againN, &err) || againN != n || memcmp(again, in, n)) {  // fix 1: changed under us: nothing
        why = "SH4Refined.ini changed while it was being reset (another program wrote it)";
        if (!err) err = ERROR_INVALID_DATA;
    } else if (!ChrWriteFile(tmp, out, outN, &err)) {
        why = "the new text could not be written";
    } else if (!ChrReplace(g_iniPath, tmp, &err)) {
        DeleteFileA(tmp);
        why = "the new text could not replace the file";
    }
    if (why) {
        if (copied) DeleteFileA(copyTmp);
        Log("chances reset: %s (error %lu): SH4Refined.ini is unchanged%s; tried again at the next start", why, err,
            info.changed && !markOnly ? ", the Chances numbers are NOT reset" : "");
        goto end;
    }
    for (s = 0; s < CHR_S_N; ++s) unk += info.unknownKept[s], drop += info.dropped[s];
    if (!info.changed) {
        Log("chances reset: nothing to reset (%s); marker [" CHR_MARK_SECT "] " CHR_MARK_KEY "=" CHR_MARK_S " written",
            info.present ? "the sections hold the default text" : "no Chances section in the file: a new install");
    } else if (markOnly) {
        Log("chances reset: %s exists (a reset ran before) and SH4Refined.ini has no marker: the file was put back by hand and is kept as it is; "
            "marker [" CHR_MARK_SECT "] " CHR_MARK_KEY "=" CHR_MARK_S " written", copy);
    } else {
        const BOOL named = MoveFileExA(copyTmp, copy, 0);  // (0: fails if the copy exists; never overwritten)
        ChrSectList(info.changed, list, sizeof list);
        Log("chances reset: v3.85.0's one-time reset: %s set to the built-in defaults (every other section and the switches kept); "
            "%d unknown line(s) kept, %d note / blank line(s) replaced; marker [" CHR_MARK_SECT "] " CHR_MARK_KEY "=" CHR_MARK_S
            "; your old settings: %s%s", list, unk, drop, named ? copy : copyTmp,
            named ? "" : " (the final name could not be given: renamed at the next start)");
        g_chrSayPending = 1;
        g_chrResetThisStart = 1;
    }
    if (info.dupSect) Log("chances reset: %d later copy / copies of a Chances section left as they are (the ini API reads the first)", info.dupSect);
end:
    free(in);
    free(out);
    free(again);
}
static void ChrRunAtStart(void)
{
    char copy[MAX_PATH + 32], copyTmp[MAX_PATH + 64], tmp[MAX_PATH + 64];
    const DWORD pid = GetCurrentProcessId(), tick = GetTickCount();
    DWORD how = 0;
    HANDLE lock;
    if (_snprintf_s(copy, sizeof copy, _TRUNCATE, "%s" CHR_COPY_SUFFIX, g_iniPath) < 0 ||
        _snprintf_s(copyTmp, sizeof copyTmp, _TRUNCATE, "%s.%lu_%lu.tmp", copy, pid, tick) < 0 ||
        _snprintf_s(tmp, sizeof tmp, _TRUNCATE, "%s.rst.%lu_%lu.tmp", g_iniPath, pid, tick) < 0) {
        Log("chances reset: the settings path is too long for the copy's name: not reset this start");
        return;
    }
    if (g_iniFallback) {
        Log("chances reset: SH4Refined.ini cannot be written this start: not checked; tried again at the next start");
        return;
    }
    lock = ChrLock(g_iniPath, &how);
    if (!lock) {  // fix 1: another start holds the reset (or no mutex): nothing this start; ReadIni reads the file afterwards
        Log("chances reset: %s: not checked this start; tried again at the next start",
            how == WAIT_TIMEOUT ? "another game process is checking SH4Refined.ini right now" : "the reset's lock could not be made");
        return;
    }
    if (how == WAIT_ABANDONED) Log("chances reset: the previous holder of the reset's lock ended without releasing it (crash?): checked again");
    ChrRunLocked(copy, copyTmp, tmp);
    ReleaseMutex(lock);
    CloseHandle(lock);
}
