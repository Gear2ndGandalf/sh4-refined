// v3.66 PK366: the mod's own folder <game>\SH4Refined\ (staging\v365_next\misc\DESIGN.md r2, section 3; Codex R2C-001 / -002,
// R2C-PKG-001 .. -003). Everything SH4 Refined writes goes there: SH4Refined.ini, SH4Refined.log / .prev.log, logs\,
// SH4Refined.muted, preview\ (the F7 pictures), diag\. The game folder keeps winmm.dll and the files of other programs.
//
// The rules (Init, before the log opens; kernel32 file calls only; the notes are written to the log once it is open):
//   * OwnDirInit: SH4Refined\ is made if missing, then a real write is tried in it at every start (a probe file
//     .write_probe<pid>.tmp: made NEW (never over a file there: a taken name = the next one), 16 bytes written, closed,
//     deleted: only the file that call made). Any failure = the ROOT LAYOUT for this session: everything is written in the
//     game folder as v3.65 did, nothing moves, one ANOMALY line names the step and the error. A folder that becomes
//     writable is used at the next start. A mute marker a v3.66 session left in SH4Refined\ is handed over to the game
//     folder's in the root layout (OwnMutedAdopt, PK366-003).
//   * The only deletes: the probe file a call made; the ini copy's temp of this start, or a prior start's whose name is
//     exactly SH4Refined.ini.sh4r-copy-<pid>.tmp (PK366-001) AND whose bytes are the first bytes of (or all of) the game
//     folder's SH4Refined.ini (REV366-001); a mute marker already handed over (size, times and digest match), with its
//     record (OwnMutedAdoptDone, PK366-003 / REV366-002).
//   * Never delete, never replace: every move is MoveFileExA(src, dst, 0) (fails when dst exists); the ini is COPIED
//     (the root one stays for a downgrade): a temp of our own name, read back and byte-compared, then renamed (no replace).
//     "The target exists" is the marker: running it again changes nothing.
//   * Root logs\ (v3.40 .. v3.65's session logs): Refined's own are moved to SH4Refined\logs\moved-from-root\, a folder
//     LogRotate never lists, so moving them never prunes one (Codex R2C-PKG-002). Root logs\ itself is never deleted.
//   * The F7 picture sets move as a set (all or none, put back on a failure); while one stays in the game folder (a move
//     failed, or the root layout) the readers find it there (OwnPreviewFile, Codex R2C-PKG-001).
//   * Playable Eileen v1.26.1+ reads SH4Refined\SH4Refined.ini whenever it is a file. So a valid one is always the one
//     read (also in the root layout), and an invalid one (empty, or no [Window]) is renamed aside
//     (SH4Refined.ini.invalid-<yyyymmdd-hhmmss>, never replaced). When that rename fails, Refined and Playable Eileen
//     would read different files: a reported compatibility failure (g_ownIniCompat, one ANOMALY line; Codex R2C-PKG-003).
// sh4windowmod.c includes this after file_names.inc and logrotate_sim.h; test\ownfolder_test.c tests it on a scratch folder.
#include "u8enc_sim.h"  // v3.75 B3-10: IniEncKind / IniEncToUtf8 (UTF-16 and BOM inis)
#include "ownpath_sim.h"  // v3.76 L1: the path table of layout 2 (new place, then the old places in read order)
#define OWN_DIR "SH4Refined"
#define OWN_MUTED "SH4Refined.muted"
#define OWN_PREVIEW "preview"
#define OWN_FROM_ROOT "moved-from-root"  // in SH4Refined\logs\: the root logs\ archives (never pruned)
#define OWN_LEGACY "legacy"              // in SH4Refined\logs\: v2.1's SH4WindowMod.log / .prev.log
#define OWN_INI_READ_MAX (1u << 20)      // OwnIniValid reads this much at most (an ini is ~30 KB)
#define OWN_LIST_NAMES 3                 // a note names this many left-behind files at most

static char g_own[MAX_PATH];   // <game>\SH4Refined\ (own layout) or the game folder (root layout); ends with a backslash
static int g_ownLayout;        // 1 = SH4Refined\ in use this session; 0 = the root layout (v3.65's places)
static int g_ownMutedRoot;     // the root SH4Refined.muted could not be moved: the sound code keeps using it this session
static int g_ownIniCompat;     // R2C-PKG-003: an invalid SH4Refined\SH4Refined.ini could not be set aside (PE reads it)
static int g_ownIniFromRoot;   // own layout, but the root SH4Refined.ini is read (the copy failed: tried again next start)
static int g_ownMoved;         // items migrated in this start (the log line)

static void OwnNote(char *buf, size_t size, const char *fmt, ...)
{
    va_list ap;
    size_t o;
    if (!buf || !size) return;
    o = strlen(buf);
    if (o && o + 3 < size) { strcat_s(buf, size, "; "); o += 2; }
    if (o + 1 >= size) return;
    va_start(ap, fmt);
    _vsnprintf_s(buf + o, size - o, _TRUNCATE, fmt, ap);
    va_end(ap);
}
static int OwnIsDir(const char *p)
{
    const DWORD a = GetFileAttributesA(p);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}
static int OwnIsFile(const char *p)
{
    const DWORD a = GetFileAttributesA(p);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}
static int OwnMakeDir(const char *p)  // 1 = the folder is there (made now or before)
{
    return CreateDirectoryA(p, NULL) || OwnIsDir(p);
}
static int OwnMove(const char *src, const char *dst)  // no replace (fails when dst exists); one volume: a rename
{
    return MoveFileExA(src, dst, 0) != 0;
}
static const char *OwnRel(const char *path, const char *dir)  // path shown relative to the game folder
{
    const size_t n = strlen(dir);
    return !_strnicmp(path, dir, n) ? path + n : path;
}

// v3.76 L1: the path table's readers. g_ownOldSeen has bit (1 << id) for every item that was found at an OLD place (a v3.75 or
// older layout, or a hand-copied install): OwnOldNote says so once, after start-up. The dll only reads those places; the
// installer (and later units' moves) tidy them. exists = a file or a folder.
static unsigned g_ownOldSeen;
static int OwnExistsAny(const char *p) { return GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES; }
static int OwnFind(int id, const char *leaf, char *out, size_t n)
{
    const int k = OwnPathFind(id, leaf, g_dir, g_own, out, n, OwnExistsAny);
    if (k >= 1) g_ownOldSeen |= 1u << id;
    return k;
}
#define OWN_HAVE_OLDSEEN 1  // (renderer.inc is also built alone by test\rend_test.c: it notes only when this is defined)
static void OwnNoteOld(int id) { g_ownOldSeen |= 1u << id; }
// v3.76 L2: like OwnFind, but a folder item counts only where it is a FOLDER (a stray file named like the place is not one).
static int OwnFindDir(int id, const char *leaf, char *out, size_t n)
{
    const int k = OwnPathFind(id, leaf, g_dir, g_own, out, n, OwnIsDir);
    if (k >= 1) g_ownOldSeen |= 1u << id;
    return k;
}
// v3.76 (review): SHIPPED items (fonts, the stock wide art, the stock preview picture, Texture Studio) are read under <game>\SH4Refined\
// in EITHER layout: in the root layout (g_own == g_dir: SH4Refined\ is there but cannot be written, or is no folder) the package's files
// are still where the installer put them, as v3.66 .. v3.75 read them. OwnShip fills that folder with a trailing backslash (g_own when
// it does not fit; built at each call: no shared buffer between threads). The dll's own written files keep g_own.
static const char *OwnShip(char *ship, size_t n)
{
    if (_snprintf_s(ship, n, _TRUNCATE, "%s" OWN_DIR "\\", g_dir) < 0) strcpy_s(ship, n, g_own);
    return ship;
}
static int OwnFindShipDir(int id, const char *leaf, char *out, size_t n)  // a shipped FOLDER item: new place, then the old ones
{
    char ship[MAX_PATH];
    const int k = OwnPathFind(id, leaf, g_dir, OwnShip(ship, sizeof ship), out, n, OwnIsDir);
    if (k >= 1) g_ownOldSeen |= 1u << id;
    return k;
}
static int OwnFindShipFile(int id, const char *leaf, char *out, size_t n)  // a file inside a shipped folder item
{
    char ship[MAX_PATH];
    const int k = OwnPathFind(id, leaf, g_dir, OwnShip(ship, sizeof ship), out, n, OwnIsFile);
    if (k >= 1) g_ownOldSeen |= 1u << id;
    return k;
}
// v3.76 L2: the folder a hidden writer (dump, diag) writes into: out = the folder (no trailing backslash), 1 = it is there.
// Where the OLD folder exists and the new one does not, that one is used (no split dump: counted as old-seen). Else the new place is
// made (every missing level under the own folder: logs\ first); when that fails the old place is tried (one log note).
static int OwnWriteDir(int id, char *out, size_t n)
{
    char old[MAX_PATH], *p;
    const size_t lo = strlen(g_own);
    if (OwnFindDir(id, NULL, out, n) >= 0) return 1;
    if (!out[0]) return 0;
    for (p = out + lo; *p; ++p)
        if (*p == '\\') {
            *p = 0;
            CreateDirectoryA(out, NULL);  // (an existing level is fine; the last one is checked below)
            *p = '\\';
        }
    if (OwnMakeDir(out)) return 1;
    Log("files: %s could not be made (error %lu): the old place is used", out, GetLastError());
    if (OwnPathAt(id, 1, g_dir, g_own, old, sizeof old) && strlen(old) < n && OwnMakeDir(old)) {
        strcpy_s(out, n, old);
        OwnNoteOld(id);
        return 1;
    }
    return 0;
}
// v3.76 L3: fonts, dgVoodoo, the dumps and the pictures are resolved lazily (after the note): at the point of the note their old
// places are probed here (existence only, nothing is opened or made), so the one line names every item still read from an old place.
static void OwnOldProbe(void)
{
    char p[MAX_PATH];
    static const int kShip[] = { OWNP_FONTS, OWNP_WIDE, OWNP_DGV, OWNP_TS };  // (shipped: under <game>\SH4Refined\ in either layout)
    static const int kDirs[] = { OWNP_CUSTOM_DUMP, OWNP_WIDE_DUMP, OWNP_DIAG };
    static const int kFiles[] = { OWNP_LOG, OWNP_PREVLOG, OWNP_START, OWNP_MUTED, OWNP_PRESETS_UNDO };
    int i;
    for (i = 0; i < (int)(sizeof kShip / sizeof kShip[0]); ++i) OwnFindShipDir(kShip[i], NULL, p, sizeof p);
    for (i = 0; i < (int)(sizeof kDirs / sizeof kDirs[0]); ++i) OwnFindDir(kDirs[i], NULL, p, sizeof p);
    for (i = 0; i < (int)(sizeof kFiles / sizeof kFiles[0]); ++i) OwnFind(kFiles[i], NULL, p, sizeof p);
    // (a picture folder's last place is the game folder itself, which always exists: they are asked by a picture's name)
    OwnFindShipFile(OWNP_PREVIEW_STOCK, "SH4Refined_preview_stock.dds", p, sizeof p);
    OwnFind(OWNP_PREVIEW_MINE, "SH4Refined_preview_mine.dds", p, sizeof p);
    OwnFind(OWNP_PREVIEW_MINE, "preview.dds", p, sizeof p);
}
static void OwnOldNote(void)  // once, after start-up: ONE line when anything was found at an old place
{
    char names[256] = "";
    int id;
    OwnOldProbe();
    if (!g_ownOldSeen) return;
    for (id = 0; id < OWNP_N; ++id)
        if (g_ownOldSeen & (1u << id)) {
            if (names[0]) strcat_s(names, sizeof names, ", ");
            strcat_s(names, sizeof names, kOwnNames[id]);
        }
    Log("files: old layout files found (%s): run the installer once to tidy them; they are read where they are", names);
    g_ownOldSeen = 0;
}
// v3.76 L1: the retired folder (S\logs\retired, made when needed: logs\ first) for a quarantined or converted ini copy: out =
// <retired>\<the file's own name>. 0 = it could not be made, or the root layout (out = path unchanged: beside the ini, as before v3.76).
static int OwnRetiredFile(const char *path, char *out, size_t n)
{
    char d[MAX_PATH];
    const char *name = strrchr(path, '\\');
    name = name ? name + 1 : path;
    if (g_ownLayout && OwnPathNew(OWNP_RETIRED, g_dir, g_own, d, sizeof d)) {
        char logs[MAX_PATH];
        strcpy_s(logs, sizeof logs, d);
        *strrchr(logs, '\\') = 0;  // (S\logs: the parent of retired)
        if (OwnMakeDir(logs) && OwnMakeDir(d) && sprintf_s(out, n, "%s\\%s", d, name) > 0) return 1;
    }
    strcpy_s(out, n, path);
    return 0;
}

// The write probe: 1 = a file could be made, written, closed and deleted in folder (ends without a backslash).
// v3.66 PK366-002 (Codex pass 2): the probe file is made with CREATE_NEW, never over a file that is there: when its name is
// taken (a user's file, a leftover), the next name is tried (.write_probe<pid>.tmp, then -2 .. -OWN_PROBE_TRIES), and only the
// file this call made is ever deleted. Every name taken = the probe fails (the root layout), every one of those files kept.
#define OWN_PROBE_TRIES 8
static int OwnProbe(const char *folder, const char **step, DWORD *err)
{
    static const char kBytes[16] = "SH4R write test";
    char p[MAX_PATH];
    HANDLE h = INVALID_HANDLE_VALUE;
    DWORD w = 0;
    BOOL ok;
    int k;
    for (k = 1; k <= OWN_PROBE_TRIES; ++k) {
        const int len = k == 1 ? sprintf_s(p, sizeof p, "%s\\.write_probe%lu.tmp", folder, GetCurrentProcessId())
                               : sprintf_s(p, sizeof p, "%s\\.write_probe%lu-%d.tmp", folder, GetCurrentProcessId(), k);
        if (len < 0) {
            *step = "the path is too long", *err = 0;
            return 0;
        }
        h = CreateFileA(p, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);  // (never truncates a file there)
        if (h != INVALID_HANDLE_VALUE) break;
        *err = GetLastError();
        if (*err != ERROR_FILE_EXISTS && *err != ERROR_ALREADY_EXISTS) {
            *step = "make the probe file";
            return 0;
        }
    }
    if (h == INVALID_HANDLE_VALUE) {  // (every probe name is another file's: those are left as they are)
        *step = "make the probe file (every probe name is taken by a file there, left as it is)";
        return 0;
    }
    ok = WriteFile(h, kBytes, sizeof kBytes, &w, NULL) && w == sizeof kBytes;
    if (!ok) *err = GetLastError();
    if (!CloseHandle(h) && ok) ok = FALSE, *err = GetLastError();
    if (!ok) {
        DeleteFileA(p);  // (made by this call: CREATE_NEW above)
        *step = "write the probe file";
        return 0;
    }
    if (!DeleteFileA(p)) {
        *step = "delete the probe file", *err = GetLastError();
        return 0;
    }
    return 1;
}

static void OwnMutedAdopt(const char *dir, char *note, size_t nn, char *anom, size_t an);  // (below: PK366-003)

// SH4Refined\ for this session: 1 = own layout (own = <dir>SH4Refined\), 0 = the root layout (own = dir). dir ends with '\'.
static int OwnDirInit(const char *dir, char *own, size_t n, char *note, size_t nn, char *anom, size_t an)
{
    char base[MAX_PATH];
    const char *step = NULL;
    DWORD a, err = 0;
    int made = 0;
    strcpy_s(own, n, dir);
    if (sprintf_s(base, sizeof base, "%s" OWN_DIR, dir) < 0 || strlen(base) + 64 >= MAX_PATH) {
        OwnNote(anom, an, OWN_DIR "\\ cannot be used (the game folder's path is too long): the root layout this session");
        return 0;
    }
    a = GetFileAttributesA(base);
    if (a == INVALID_FILE_ATTRIBUTES) {
        if (CreateDirectoryA(base, NULL)) made = 1;
        else step = "make the folder", err = GetLastError();
    } else if (!(a & FILE_ATTRIBUTE_DIRECTORY)) {
        step = "a file has the folder's name";
    }
    if (!step) OwnProbe(base, &step, &err);
    if (step) {
        OwnNote(anom, an, OWN_DIR "\\ cannot be written (%s, error %lu; a read-only game folder, Controlled Folder Access or "
                "file rights?): the root layout this session: settings, logs and pictures stay in the game folder, nothing "
                "moves (tried again at the next start)", step, err);
        OwnMutedAdopt(dir, note, nn, anom, an);  // v3.66 PK366-003: a mute marker an earlier session left there is handed over
        return 0;
    }
    sprintf_s(own, n, "%s\\", base);
    if (made) OwnNote(note, nn, OWN_DIR "\\ made");
    return 1;
}

// A settings file's state: OWNI_VALID = a file of 1 byte or more holding a [Window] section header (the one rule Refined and
// the migration use); OWNI_BAD = readable but empty or without [Window] (or a folder of that name); OWNI_LOCKED = there but
// cannot be opened now (never quarantined, never replaced by a fresh one); OWNI_NONE = not there.
enum { OWNI_NONE, OWNI_VALID, OWNI_BAD, OWNI_LOCKED };
// v3.75 B3-10: an ini saved by Notepad as "Unicode" (UTF-16 LE / BE, BOM) or "UTF-8 with BOM" is read as what it holds: converted
// ONCE to UTF-8 without BOM (what the dll's own writer makes and GetPrivateProfileStringA reads), in place, after a copy
// SH4Refined.ini.utf16.bak (.utf8bom.bak) beside it, and noted in g_ownIniEnc (one line, flushed by OwnIniEncNote). Only a file that
// holds [Window] after the conversion is rewritten (binary garbage that starts like a BOM stays as it is and is BAD as before).
// buf (got bytes, read from path) becomes the converted text; returns its length (the original length when nothing was converted).
static char g_ownIniEnc[320];
// v3.75 SH4-375-103: test hook (NULL in the dll): stage 1 = after the backup is written, 2 = before the ini is re-read for the replace
static void (*g_ownIniHook)(int stage, const char *path);
// the file's bytes into out (cap bytes at most): its length, or (size_t)-1 when it cannot be read whole
static size_t OwnReadBytes(const char *path, char *out, size_t cap)
{
    HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, NULL);
    DWORD got = 0;
    int ok;
    if (h == INVALID_HANDLE_VALUE) return (size_t)-1;
    ok = ReadFile(h, out, (DWORD)cap, &got, NULL);
    CloseHandle(h);
    return ok ? got : (size_t)-1;
}
// data into path (disposition CREATE_NEW / CREATE_ALWAYS), flushed to disk; 1 on success (a failed write leaves no half file)
static int OwnWriteBytes(const char *path, const char *data, size_t n, DWORD disp)
{
    DWORD put = 0;
    int ok;
    HANDLE h = CreateFileA(path, GENERIC_WRITE, 0, NULL, disp, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    ok = WriteFile(h, data, (DWORD)n, &put, NULL) && put == (DWORD)n && FlushFileBuffers(h);
    CloseHandle(h);
    if (!ok) DeleteFileA(path);
    return ok;
}
static size_t OwnIniRecode(const char *path, char *buf, size_t got)
{
    static char cv[OWN_INI_READ_MAX * 3 / 2 + 8];
    static char snap[OWN_INI_READ_MAX + 1], chk[OWN_INI_READ_MAX + 2];  // v3.75 SH4-375-103: the snapshot and the read-backs
    const int kind = IniEncKind((const unsigned char *)buf, got);
    const size_t n = IniEncToUtf8(kind, (const unsigned char *)buf, got, cv, sizeof cv);
    char bak[MAX_PATH + 24], tmp[MAX_PATH + 16], bakBase[MAX_PATH];
    const char *why = "";
    size_t i, r;
    int ok = 0, k;
    if (n == (size_t)-1) return got;
    for (i = 0; i + 8 <= n; ++i)
        if (cv[i] == '[' && !_strnicmp(cv + i, "[Window]", 8)) { ok = 1; break; }
    if (!ok) return got;
    if (n <= OWN_INI_READ_MAX) { memcpy(snap, buf, got); memcpy(buf, cv, n); }  // the scan sees the converted text even if the file cannot be rewritten
    else return got;
    if (got >= OWN_INI_READ_MAX) return n;  // (cut by the read cap: not the whole file, never rewritten)
    if (sprintf_s(tmp, sizeof tmp, "%s.sh4r-enc-%lu.tmp", path, GetCurrentProcessId()) < 0) return n;
    OwnRetiredFile(path, bakBase, sizeof bakBase);  // v3.76 L1: the backup goes to logs\retired\ (beside the ini when that cannot be made)
    // v3.75 SH4-375-103: (1) buf was read once = the snapshot. (2) the backup: a free name gets the snapshot; an existing one
    // with the same bytes is used; a different one is kept and the next free numbered name (.1 .. .9) is tried
    bak[0] = 0;
    for (k = 0; k <= 9 && !bak[0]; ++k) {
        char cand[MAX_PATH + 24];
        const char *ext = kind == INIENC_U8BOM ? "utf8bom" : "utf16";
        if (k ? sprintf_s(cand, sizeof cand, "%s.%s.%d.bak", bakBase, ext, k) < 0 : sprintf_s(cand, sizeof cand, "%s.%s.bak", bakBase, ext) < 0) return n;
        if (GetFileAttributesA(cand) == INVALID_FILE_ATTRIBUTES) {
            if (!OwnWriteBytes(cand, snap, got, CREATE_NEW)) { why = "the backup could not be written"; goto fail; }
            memcpy(bak, cand, strlen(cand) + 1);
        } else if ((r = OwnReadBytes(cand, chk, got + 1)) == got && !memcmp(chk, snap, got))
            memcpy(bak, cand, strlen(cand) + 1);
    }
    if (!bak[0]) { why = "all ten backup names hold other files"; goto fail; }
    if (g_ownIniHook) g_ownIniHook(1, bak);
    // (3) the backup read back, byte for byte
    if ((r = OwnReadBytes(bak, chk, got + 1)) != got || memcmp(chk, snap, got)) { why = "the backup did not read back the same"; goto fail; }
    // (4) the ini itself must still be what was read
    if (g_ownIniHook) g_ownIniHook(2, path);
    if ((r = OwnReadBytes(path, chk, got + 1)) != got || memcmp(chk, snap, got)) { why = "the file changed meanwhile"; goto fail; }
    // (5) the converted text beside it, flushed, then swapped in atomically (never truncated in place)
    if (!OwnWriteBytes(tmp, cv, n, CREATE_ALWAYS)) { why = "the temporary file could not be written"; goto fail; }
    if (!MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) { why = "the file could not be replaced (read-only?)"; goto fail; }
    sprintf_s(g_ownIniEnc, sizeof g_ownIniEnc, "%s was saved as %s: converted to UTF-8 (the original is kept as %s)", path,
              kind == INIENC_U16LE ? "UTF-16 LE" : kind == INIENC_U16BE ? "UTF-16 BE" : "UTF-8 with a BOM", bak);
    return n;
fail:
    DeleteFileA(tmp);
    sprintf_s(g_ownIniEnc, sizeof g_ownIniEnc, "%s was saved as %s and is read as it is, not converted: %s", path,
              kind == INIENC_U16LE ? "UTF-16 LE" : kind == INIENC_U16BE ? "UTF-16 BE" : "UTF-8 with a BOM", why);
    return n;
}
static void OwnIniEncNote(char *note, size_t nn)
{
    if (g_ownIniEnc[0]) OwnNote(note, nn, "%s", g_ownIniEnc);
    g_ownIniEnc[0] = 0;
}
static int OwnIniState(const char *path)
{
    static char buf[OWN_INI_READ_MAX + 1];
    HANDLE h;
    DWORD got = 0, i;
    const DWORD a = GetFileAttributesA(path);
    if (a == INVALID_FILE_ATTRIBUTES) return OWNI_NONE;
    if (a & FILE_ATTRIBUTE_DIRECTORY) return OWNI_BAD;
    h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING,
                    FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return OWNI_LOCKED;
    if (!ReadFile(h, buf, OWN_INI_READ_MAX, &got, NULL)) {
        CloseHandle(h);
        return OWNI_LOCKED;
    }
    CloseHandle(h);
    if (IniEncKind((const unsigned char *)buf, got)) got = OwnIniRecode(path, buf, got);  // v3.75 B3-10: UTF-16 / UTF-8 BOM
    for (i = 0; i + 8 <= got; ++i)  // "[Window]" at a line start (spaces before it allowed, as GetPrivateProfile reads it)
        if (buf[i] == '[' && !_strnicmp(buf + i, "[Window]", 8)) {
            DWORD j = i;
            while (j > 0 && (buf[j - 1] == ' ' || buf[j - 1] == '\t')) --j;
            if (j == 0 || buf[j - 1] == '\n' || buf[j - 1] == '\r') return OWNI_VALID;
        }
    return OWNI_BAD;
}
static int OwnIniValid(const char *path) { return OwnIniState(path) == OWNI_VALID; }

// 1 when the two files hold the same bytes (both readable).
static int OwnSameBytes(const char *a, const char *b)
{
    static char ba[65536], bb[65536];
    HANDLE ha, hb;
    DWORD na, nb;
    int same = 1;
    ha = CreateFileA(a, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (ha == INVALID_HANDLE_VALUE) return 0;
    hb = CreateFileA(b, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (hb == INVALID_HANDLE_VALUE) { CloseHandle(ha); return 0; }
    for (;;) {
        if (!ReadFile(ha, ba, sizeof ba, &na, NULL) || !ReadFile(hb, bb, sizeof bb, &nb, NULL) || na != nb || memcmp(ba, bb, na)) {
            same = 0;
            break;
        }
        if (!na) break;
    }
    CloseHandle(ha);
    CloseHandle(hb);
    return same;
}

// ---------------------------------------------------------------- PK366-003: a mute marker left in SH4Refined\ (root layout)
// v3.66 PK366-003 (Codex pass 2): Windows keeps a session's mute across starts; SH4Refined.muted names the sound sessions
// Refined muted, so that the next start unmutes them (sound.inc SdSessStart: only the ones it names as "muted" that are still
// muted; reading a marker never mutes anything). A v3.66 session that ended abnormally leaves it in SH4Refined\. When the next
// start uses the root layout (SH4Refined\ not writable now), the sound code reads and writes the game folder's SH4Refined.muted
// only (OwnMutedPath: never a path it cannot write, so no marker write that fails at every pass and refuses each new mute). So
// that marker is handed over first (OwnMutedAdopt; Init, before the sound starts):
//   * the game folder has no SH4Refined.muted: SH4Refined\'s is MOVED there (no replace). When it cannot be moved (a
//     read-only folder), it is COPIED there (no replace, read back and compared), and a record SH4Refined.muted.adopted in
//     the game folder names it (its size, times and a digest of its bytes). A later root-layout start finds the record
//     matching that unchanged marker and does not copy it again: a marker that cannot be removed from SH4Refined\ is handed over once, never at
//     every start (no loop, no re-read). Without the record (it could not be written) it may be handed over again at a later
//     start: harmless (it can only unmute the game's sessions it names that are muted then; its entries expire in 30 days).
//   * the game folder has one already (a root-layout session's, read first): SH4Refined\'s waits, untouched, for a start
//     without one (noted).
//   * own layout again (OwnMutedAdoptDone, from OwnMigrate): a marker in SH4Refined\ still matching the record is the one
//     handed over already: it is removed with the record (else it would be read again and hide a game folder marker from
//     the move into SH4Refined\). A record that names another marker is removed alone. A file of the record's name that
//     is not SH4 Refined's (no signature line) is never written or removed.
// v3.66 fix 3 REV366-002 (Codex confirm of fix 2): the record also holds a digest of the marker's bytes (64-bit FNV-1a, read
// in full up to OWN_MUTED_DIG_MAX, the size the sound code reads at most), and a marker is "the one handed over" only when its
// size, both times AND its digest match. A marker with the same size and times but other bytes (coarse timestamps, times
// kept by a copy tool) is handed over again. A record without a digest (an earlier v3.66 test build's) matches no marker: the
// marker is handed over again and the record rewritten with one; in the own layout such a record is removed alone.
#define OWN_MUTED_ADOPTED "SH4Refined.muted.adopted"
#define OWN_MUTED_DIG_MAX (256u * 1024u)  // (sound.inc SdMarkerRead reads a marker below 256 KB only)
typedef struct { DWORD sizeHi, sizeLo, wHi, wLo, cHi, cLo; int hasDig; unsigned __int64 dig; } OwnFileIdT;
static const char kOwnAdoptSig[] = "# SH4 Refined: SH4Refined\\SH4Refined.muted (SH4Refined\\ could not be written) was copied to the "
                                   "game folder's SH4Refined.muted; this names that marker so it is not copied again. Safe to "
                                   "delete.\r\n";
// 1 = a file: its size and times, and (hasDig) the digest of its bytes when it is at most OWN_MUTED_DIG_MAX; 2 = a file whose
// bytes cannot be read now (opened by another program, rights): no digest; 0 = no file.
static int OwnFileId(const char *p, OwnFileIdT *id)
{
    static char buf[65536];
    WIN32_FILE_ATTRIBUTE_DATA a;
    HANDLE h;
    DWORD got;
    unsigned __int64 d = 14695981039346656037ull, total = 0;  // FNV-1a 64 offset basis
    memset(id, 0, sizeof *id);
    if (!GetFileAttributesExA(p, GetFileExInfoStandard, &a) || (a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) return 0;
    id->sizeHi = a.nFileSizeHigh, id->sizeLo = a.nFileSizeLow;
    id->wHi = a.ftLastWriteTime.dwHighDateTime, id->wLo = a.ftLastWriteTime.dwLowDateTime;
    id->cHi = a.ftCreationTime.dwHighDateTime, id->cLo = a.ftCreationTime.dwLowDateTime;
    if (a.nFileSizeHigh || a.nFileSizeLow > OWN_MUTED_DIG_MAX) return 1;  // (too big for a marker: no digest, matches nothing)
    h = CreateFileA(p, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (h == INVALID_HANDLE_VALUE) return 2;
    for (;;) {
        DWORD i;
        if (!ReadFile(h, buf, sizeof buf, &got, NULL)) { CloseHandle(h); return 2; }
        if (!got) break;
        total += got;
        if (total > OWN_MUTED_DIG_MAX) { CloseHandle(h); return 1; }  // (grew while read: no digest)
        for (i = 0; i < got; ++i) d = (d ^ (unsigned char)buf[i]) * 1099511628211ull;  // FNV-1a 64 prime
    }
    CloseHandle(h);
    if (total != a.nFileSizeLow) return 1;  // (changed while read: no digest)
    id->hasDig = 1, id->dig = d;
    return 1;
}
// The same marker: size, write and creation times, and both digests there and equal (REV366-002).
static int OwnSameId(const OwnFileIdT *a, const OwnFileIdT *b)
{
    return a->sizeHi == b->sizeHi && a->sizeLo == b->sizeLo && a->wHi == b->wHi && a->wLo == b->wLo && a->cHi == b->cHi &&
           a->cLo == b->cLo && a->hasDig && b->hasDig && a->dig == b->dig;
}
// The record: 0 = none; 1 = SH4 Refined's (*id = the marker it names; all 0 when it names none it can parse; hasDig 0 for a
// record without a digest); -1 = another file of that name (or a folder, or unreadable now): never written, never removed.
static int OwnAdoptRead(const char *rec, OwnFileIdT *id)
{
    char b[512];
    HANDLE h;
    DWORD got = 0;
    const size_t n = sizeof kOwnAdoptSig - 1;
    const DWORD a = GetFileAttributesA(rec);
    memset(id, 0, sizeof *id);
    if (a == INVALID_FILE_ATTRIBUTES) return 0;
    if (a & FILE_ATTRIBUTE_DIRECTORY) return -1;
    h = CreateFileA(rec, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return -1;
    if (!ReadFile(h, b, sizeof b - 1, &got, NULL)) got = 0;
    CloseHandle(h);
    b[got] = 0;
    if (got < n || memcmp(b, kOwnAdoptSig, n)) return -1;
    {
        const int k = sscanf_s(b + n, "id %lx %lx %lx %lx %lx %lx dig %llx", &id->sizeHi, &id->sizeLo, &id->wHi, &id->wLo, &id->cHi,
                               &id->cLo, &id->dig);
        if (k == 7) id->hasDig = 1;  // (REV366-002: 6 = a record without a digest: names no marker for OwnSameId)
        else if (k != 6) memset(id, 0, sizeof *id);
        else id->dig = 0;
    }
    return 1;
}
// 1 = the record names id (ours: replace our own). A marker without a digest gets a record without one (it matches nothing).
static int OwnAdoptWrite(const char *rec, int ours, const OwnFileIdT *id)
{
    char b[512];
    HANDLE h;
    DWORD w = 0;
    int ok, n = sprintf_s(b, sizeof b, "%sid %08lX %08lX %08lX %08lX %08lX %08lX", kOwnAdoptSig, id->sizeHi, id->sizeLo, id->wHi,
                          id->wLo, id->cHi, id->cLo);
    if (n <= 0) return 0;
    n = id->hasDig ? sprintf_s(b + n, sizeof b - n, " dig %016llX\r\n", id->dig) : sprintf_s(b + n, sizeof b - n, "\r\n");
    if (n <= 0) return 0;
    n = (int)strlen(b);
    h = CreateFileA(rec, GENERIC_WRITE, 0, NULL, ours ? CREATE_ALWAYS : CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    ok = WriteFile(h, b, (DWORD)n, &w, NULL) && w == (DWORD)n;
    if (!CloseHandle(h)) ok = 0;
    if (!ok) DeleteFileA(rec);  // (made or replaced by this call, our own record: no half one is left)
    return ok;
}
// The root layout (OwnDirInit): SH4Refined\SH4Refined.muted handed over to the game folder's, as above. dir ends with '\'.
static void OwnMutedAdopt(const char *dir, char *note, size_t nn, char *anom, size_t an)
{
    char sub[MAX_PATH], root[MAX_PATH], rec[MAX_PATH];
    OwnFileIdT id, rid;
    int r;
    if (sprintf_s(sub, sizeof sub, "%s" OWN_DIR "\\" OWN_MUTED, dir) < 0 || sprintf_s(root, sizeof root, "%s" OWN_MUTED, dir) < 0 ||
        sprintf_s(rec, sizeof rec, "%s" OWN_MUTED_ADOPTED, dir) < 0)
        return;
    if (!OwnFileId(sub, &id)) return;  // none (or not readable at all)
    if (GetFileAttributesA(root) != INVALID_FILE_ATTRIBUTES) {
        OwnNote(note, nn, OWN_DIR "\\" OWN_MUTED " (an earlier start's mutes) waits, untouched: the game folder's " OWN_MUTED
                " is read this start (it is handed over at a start without one)");
        return;
    }
    r = OwnAdoptRead(rec, &rid);
    if (r == 1 && OwnSameId(&id, &rid)) {
        OwnNote(note, nn, OWN_DIR "\\" OWN_MUTED " was handed over to the game folder at an earlier start and cannot be removed "
                "from " OWN_DIR "\\ now: not read again (" OWN_MUTED_ADOPTED " names it)");
        return;
    }
    if (OwnMove(sub, root)) {
        if (r == 1) DeleteFileA(rec);  // (our record of an older marker: done with)
        OwnNote(note, nn, OWN_DIR "\\" OWN_MUTED " (an earlier start's mutes) moved to the game folder: read and written there "
                "this start");
        return;
    }
    if (!CopyFileA(sub, root, TRUE)) {
        OwnNote(anom, an, OWN_DIR "\\" OWN_MUTED " (sound sessions an earlier start muted) could not be copied to the game folder "
                "(error %lu): they are not unmuted this start (if the game stays silent, unmute it in the Windows Volume Mixer)",
                GetLastError());
        return;
    }
    if (!OwnSameBytes(sub, root)) {
        DeleteFileA(root);  // (made by this call: CopyFileA without replace)
        OwnNote(anom, an, OWN_DIR "\\" OWN_MUTED "'s copy in the game folder read back different: removed; the sessions it names "
                "are not unmuted this start (if the game stays silent, unmute it in the Windows Volume Mixer)");
        return;
    }
    if (r >= 0 && OwnAdoptWrite(rec, r == 1, &id)) {
        OwnNote(note, nn, OWN_DIR "\\" OWN_MUTED " (an earlier start's mutes) copied to the game folder, read and written there "
                "this start (it cannot be removed from " OWN_DIR "\\ now: " OWN_MUTED_ADOPTED " names it, so it is not copied "
                "again)");
        return;
    }
    OwnNote(anom, an, OWN_DIR "\\" OWN_MUTED " copied to the game folder (read this start), but " OWN_MUTED_ADOPTED " %s: it may "
            "be copied again at a later start (it can only unmute the game's sessions it names that are muted then; its entries "
            "expire after 30 days)", r < 0 ? "is another file (left as it is)" : "could not be written");
}
// Own layout (OwnMigrate, before the game folder's marker moves in): the record's marker, handed over already, removed.
static void OwnMutedAdoptDone(const char *dir, const char *own, char *note, size_t nn)
{
    char sub[MAX_PATH], rec[MAX_PATH];
    OwnFileIdT id, rid;
    int r;
    if (sprintf_s(sub, sizeof sub, "%s" OWN_MUTED, own) < 0 || sprintf_s(rec, sizeof rec, "%s" OWN_MUTED_ADOPTED, dir) < 0) return;
    if (OwnAdoptRead(rec, &rid) != 1) return;  // none, or not ours (left as it is)
    r = OwnFileId(sub, &id);
    if (r == 2 && rid.hasDig && id.sizeHi == rid.sizeHi && id.sizeLo == rid.sizeLo && id.wHi == rid.wHi && id.wLo == rid.wLo &&
        id.cHi == rid.cHi && id.cLo == rid.cLo) {  // (REV366-002: maybe the one handed over, but its bytes cannot be read now)
        OwnNote(note, nn, OWN_DIR "\\" OWN_MUTED " cannot be read now (error %lu): kept with " OWN_MUTED_ADOPTED ", checked again at "
                "the next start", GetLastError());
        return;
    }
    if (r == 1 && OwnSameId(&id, &rid)) {  // (size, times and the digest of its bytes: the marker handed over)
        if (!DeleteFileA(sub)) {
            OwnNote(note, nn, OWN_DIR "\\" OWN_MUTED " (handed over to the game folder at an earlier start) could not be removed "
                    "(error %lu): kept, tried again at the next start", GetLastError());
            return;
        }
        OwnNote(note, nn, OWN_DIR "\\" OWN_MUTED " (handed over to the game folder at an earlier start) removed");
    }
    DeleteFileA(rec);
}

// R2C-002 / R2C-PKG-003: SH4Refined\SH4Refined.ini (whatever the layout: Playable Eileen reads it) when it is there but not
// valid: renamed aside, no replace. 1 = nothing to do or set aside; 0 = it could not be set aside (g_ownIniCompat).
static int OwnIniQuarantine(const char *dir, char *note, size_t nn, char *anom, size_t an)
{
    char sub[MAX_PATH], to[MAX_PATH + 48], aside[MAX_PATH];
    SYSTEMTIME t;
    DWORD err = 0;
    int k;
    g_ownIniCompat = 0;
    if (sprintf_s(sub, sizeof sub, "%s" OWN_DIR "\\" SH4R_INI, dir) < 0) return 1;
    {   // none, valid, or locked now (a lock is never taken for a bad file)
        const int st = OwnIniState(sub);
        OwnIniEncNote(note, nn);  // v3.75 B3-10
        if (st != OWNI_BAD) return 1;
    }
    GetLocalTime(&t);
    OwnRetiredFile(sub, aside, sizeof aside);  // v3.76 L1: set aside into logs\retired\ (beside the ini when that cannot be made)
    for (k = 1; k <= 9; ++k) {
        sprintf_s(to, sizeof to, "%s.invalid-%04u%02u%02u-%02u%02u%02u%s", aside, t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute,
                  t.wSecond, k == 1 ? "" : k == 2 ? "-2" : k == 3 ? "-3" : k == 4 ? "-4" : k == 5 ? "-5" : k == 6 ? "-6" :
                  k == 7 ? "-7" : k == 8 ? "-8" : "-9");
        if (OwnMove(sub, to)) {
            OwnNote(note, nn, OWN_DIR "\\" SH4R_INI " was not valid (empty or no [Window]): quarantined as %s (kept, not deleted)",
                    OwnRel(to, dir));
            return 1;
        }
        err = GetLastError();
        if (err != ERROR_ALREADY_EXISTS && err != ERROR_FILE_EXISTS) break;
    }
    g_ownIniCompat = 1;
    OwnNote(anom, an, "compatibility: " OWN_DIR "\\" SH4R_INI " is not valid (empty or no [Window]) and could not be set aside "
            "(error %lu; read-only?): Playable Eileen v1.26.1+ reads that file, Refined cannot, so the two do not share their "
            "settings (Room 302's hand-over, [Window]) this session. Repair or remove that file", err);
    return 0;
}

// The root layout's settings file, or (own layout) SH4Refined\SH4Refined.ini; the choice is noted.
//   1. a valid SH4Refined\SH4Refined.ini is always read (Playable Eileen reads it too);
//   2. own layout, no SH4Refined\ ini: the root SH4Refined.ini when it is still there and valid (the copy failed this
//      start: both read the root one, the copy is tried again next start; g_ownIniFromRoot), else the new place
//      (CreateIni writes it there);
//   3. the root layout, or an invalid SH4Refined\ ini that could not be set aside: the root file (file_names.inc
//      SettingsPath: SH4Refined.ini, else a not yet renamed SH4WindowMod.ini).
static void OwnSettingsPath(const char *dir, int layout, char *out, size_t n, char *note, size_t nn, char *anom, size_t an)
{
    char sub[MAX_PATH], root[MAX_PATH], old[MAX_PATH];
    int s, r;
    g_ownIniFromRoot = 0;
    sprintf_s(sub, sizeof sub, "%s" OWN_DIR "\\" SH4R_INI, dir);
    sprintf_s(root, sizeof root, "%s" SH4R_INI, dir);
    sprintf_s(old, sizeof old, "%s" SH4R_OLD_INI, dir);
    s = OwnIniState(sub);
    OwnIniEncNote(note, nn);  // v3.75 B3-10
    if (s == OWNI_VALID) {
        strcpy_s(out, n, sub);
        if (!layout) OwnNote(note, nn, "settings read from " OWN_DIR "\\" SH4R_INI " (as Playable Eileen does), though the folder "
                             "cannot be written now: menu changes may not be kept");
        return;
    }
    if (s == OWNI_LOCKED)
        OwnNote(anom, an, OWN_DIR "\\" SH4R_INI " is there but cannot be read now (error %lu): the game folder's settings file "
                "this start", GetLastError());
    if (layout && s == OWNI_NONE) {
        r = OwnIniState(root);
        OwnIniEncNote(note, nn);  // v3.75 B3-10
        if (r == OWNI_VALID || r == OWNI_LOCKED) {  // (a locked one is never replaced by a fresh file: v3.65 read it as well)
            strcpy_s(out, n, root);
            g_ownIniFromRoot = 1;
            OwnNote(note, nn, "settings: the game folder's " SH4R_INI " is read and written this start (its copy into " OWN_DIR
                    "\\ is not there yet: tried again at the next start)");
        } else if (r == OWNI_NONE && NamesExist(old)) {
            strcpy_s(out, n, old);  // v2.1's file, not renamed (file_names.inc RenameOldFiles noted why)
        } else {
            strcpy_s(out, n, sub);  // a new install (or an empty root file, left alone): CreateIni writes it here
            if (r == OWNI_BAD)
                OwnNote(note, nn, "the game folder's " SH4R_INI " is empty or has no [Window]: left alone, a new one is made in " OWN_DIR "\\");
        }
        return;
    }
    SettingsPath(dir, out, n);
}

// ---------------------------------------------------------------- the first-start migration (own layout only)
// Root logs\: Refined's own session logs (LrParseName's names, an SH4 Refined first line) -> SH4Refined\logs\moved-from-root\.
static void OwnMigrateLogs(const char *dir, const char *own, char *note, size_t nn)
{
    char src[MAX_PATH], pat[MAX_PATH], dst[MAX_PATH], dstDir[MAX_PATH], head[LR_SIG_BYTES + 1], left[OWN_LIST_NAMES][LR_NAME_MAX];
    WIN32_FIND_DATAA fd;
    HANDLE h;
    int moved = 0, nleft = 0, foreign = 0, k;
    if (sprintf_s(pat, sizeof pat, "%s" LR_DIR "\\*", dir) < 0) return;
    sprintf_s(src, sizeof src, "%s" LR_DIR, dir);
    if (!OwnIsDir(src)) return;
    sprintf_s(dstDir, sizeof dstDir, "%s" LR_DIR, own);
    if (!OwnMakeDir(dstDir) || (strcat_s(dstDir, sizeof dstDir, "\\" OWN_FROM_ROOT), !OwnMakeDir(dstDir))) {
        OwnNote(note, nn, LR_DIR "\\: " OWN_DIR "\\" LR_DIR "\\" OWN_FROM_ROOT "\\ could not be made (error %lu): the old session "
                "logs stay in the game folder's " LR_DIR "\\", GetLastError());
        return;
    }
    h = FindFirstFileA(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        HANDLE f;
        DWORD got = 0;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        if (!LrParseName(fd.cFileName, NULL)) { ++foreign; continue; }
        sprintf_s(src, sizeof src, "%s" LR_DIR "\\%s", dir, fd.cFileName);
        f = CreateFileA(src, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
        if (f != INVALID_HANDLE_VALUE) {
            if (!ReadFile(f, head, LR_SIG_BYTES, &got, NULL)) got = 0;
            CloseHandle(f);
        }
        head[got] = 0;
        if (!LrIsOwnLog(head)) { ++foreign; continue; }
        if (sprintf_s(dst, sizeof dst, "%s\\%s", dstDir, fd.cFileName) > 0 && OwnMove(src, dst)) {
            ++moved;
            continue;
        }
        if (nleft < OWN_LIST_NAMES) strcpy_s(left[nleft], LR_NAME_MAX, fd.cFileName);
        ++nleft;
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    if (!moved && !nleft) return;
    g_ownMoved += moved;
    OwnNote(note, nn, LR_DIR "\\: %d session log(s) moved to " OWN_DIR "\\" LR_DIR "\\" OWN_FROM_ROOT "\\ (kept, never pruned)", moved);
    if (nleft) {
        char names[OWN_LIST_NAMES * (LR_NAME_MAX + 2)] = "";
        for (k = 0; k < nleft && k < OWN_LIST_NAMES; ++k) {
            if (k) strcat_s(names, sizeof names, ", ");
            strcat_s(names, sizeof names, left[k]);
        }
        OwnNote(note, nn, "%d left in the game folder's " LR_DIR "\\ (a same name there, or locked: %s%s)", nleft, names,
                nleft > OWN_LIST_NAMES ? ", ..." : "");
    }
    if (foreign) OwnNote(note, nn, "%d other file(s) left in the game folder's " LR_DIR "\\", foreign);
}

// One file from the game folder into SH4Refined\ (sub = "" or "preview\"), no replace. 1 moved, 0 nothing there, -1 left.
static int OwnMoveOne(const char *dir, const char *own, const char *sub, const char *name, char *note, size_t nn)
{
    char src[MAX_PATH], dst[MAX_PATH];
    DWORD err;
    if (sprintf_s(src, sizeof src, "%s%s", dir, name) < 0 || sprintf_s(dst, sizeof dst, "%s%s%s", own, sub, name) < 0) return -1;
    if (!OwnIsFile(src)) return 0;
    if (OwnMove(src, dst)) {
        ++g_ownMoved;
        OwnNote(note, nn, "%s -> %s", name, OwnRel(dst, dir));
        return 1;
    }
    err = GetLastError();
    OwnNote(note, nn, "%s not moved (%s, error %lu)", name,
            GetFileAttributesA(dst) != INVALID_FILE_ATTRIBUTES ? OWN_DIR "\\ has one" : "could not be moved", err);
    return -1;
}

// The session logs: SH4Refined.log / .prev.log into SH4Refined\ (LogRotate archives them there). When SH4Refined\ has one
// already (a downgrade and back), the root one goes to logs\moved-from-root\ instead, else it stays.
static void OwnMigrateLog(const char *dir, const char *own, const char *name, char *note, size_t nn)
{
    char src[MAX_PATH], dst[MAX_PATH];
    if (OwnMoveOne(dir, own, "", name, note, nn) >= 0) return;
    sprintf_s(src, sizeof src, "%s%s", dir, name);
    sprintf_s(dst, sizeof dst, "%s" LR_DIR "\\" OWN_FROM_ROOT, own);
    if (!OwnIsFile(src) || !OwnMakeDir(dst)) return;
    strcat_s(dst, sizeof dst, "\\");
    strcat_s(dst, sizeof dst, name);
    if (OwnMove(src, dst)) {
        ++g_ownMoved;
        OwnNote(note, nn, "%s -> %s instead", name, OwnRel(dst, dir));
    }
}

// A picture set <stem>.dds / .heat / .spirit / .cold into SH4Refined\preview\: all or none (put back on a failure), never
// over a file of the same name there.
// v3.76 L3: the one rule (all or none, no replace, put back on a failure) for a set moving srcBase -> dstBase (both end with a
// backslash); srcLabel / dstLabel only word the notes. Returns the number of files moved (0 = none, nothing changed).
static int OwnMoveSet(const char *srcBase, const char *dstBase, const char *stem, const char *srcLabel, const char *dstLabel,
                      char *note, size_t nn)
{
    static const char *const kExt[4] = { ".dds", ".heat", ".spirit", ".cold" };
    char src[4][MAX_PATH], dst[4][MAX_PATH];
    int have[4], moved[4] = { 0, 0, 0, 0 }, k, n = 0;
    DWORD err = 0;
    for (k = 0; k < 4; ++k) {
        if (sprintf_s(src[k], MAX_PATH, "%s%s%s", srcBase, stem, kExt[k]) < 0 ||
            sprintf_s(dst[k], MAX_PATH, "%s%s%s", dstBase, stem, kExt[k]) < 0) return 0;
        have[k] = OwnIsFile(src[k]);
        n += have[k];
        if (have[k] && GetFileAttributesA(dst[k]) != INVALID_FILE_ATTRIBUTES) {
            OwnNote(note, nn, "%s.* left in %s (%s has %s%s: that one is used)", stem, srcLabel, dstLabel, stem, kExt[k]);
            return 0;
        }
    }
    if (!n) return 0;
    for (k = 0; k < 4; ++k) {
        if (!have[k]) continue;
        if (!OwnMove(src[k], dst[k])) {
            int j;
            err = GetLastError();
            for (j = 0; j < k; ++j)
                if (moved[j] && !OwnMove(dst[j], src[j]))
                    OwnNote(note, nn, "%s%s could not be put back (error %lu): it is in %s", stem, kExt[j], GetLastError(), dstLabel);
            OwnNote(note, nn, "%s.* left in %s (%s%s could not be moved, error %lu; read from there)", stem, srcLabel, stem,
                    kExt[k], err);
            return 0;
        }
        moved[k] = 1;
    }
    return n;
}
static void OwnMigrateSet(const char *dir, const char *own, const char *stem, char *note, size_t nn)
{
    char base[MAX_PATH];
    int n;
    if (sprintf_s(base, sizeof base, "%s" OWN_PREVIEW "\\", own) < 0) return;
    n = OwnMoveSet(dir, base, stem, "the game folder", OWN_DIR "\\" OWN_PREVIEW "\\", note, nn);
    if (!n) return;
    g_ownMoved += n;
    OwnNote(note, nn, "%s.* (%d file(s)) -> " OWN_DIR "\\" OWN_PREVIEW "\\", stem, n);
}

// v3.66 PK366-001 (Codex pass 2): the ini copy's temp is SH4Refined.ini.sh4r-copy-<pid>.tmp. A leftover (a start that ended
// between the copy and its rename) is a candidate only when its whole name is exactly that: the prefix, a process id (1 to 10
// digits, no leading 0, below 2^32) and ".tmp", nothing else; it is removed only when OwnIniTmpDrop also finds it is a copy
// (REV366-001). Any other name the search finds (a user's SH4Refined.ini.sh4r-copy-notes.tmp, a short 8.3 name match, a
// folder) is kept. 1 = such a name.
#define OWN_INI_TMP_PRE SH4R_INI ".sh4r-copy-"
static int OwnIniTmpName(const char *name)
{
    static const char kPre[] = OWN_INI_TMP_PRE;
    unsigned __int64 v = 0;
    int nd = 0;
    if (!name || _strnicmp(name, kPre, sizeof kPre - 1)) return 0;
    name += sizeof kPre - 1;
    if (*name < '1' || *name > '9') return 0;  // (no leading 0, at least one digit)
    for (; *name >= '0' && *name <= '9'; ++name) {
        if (++nd > 10) return 0;
        v = v * 10 + (unsigned)(*name - '0');
    }
    return v <= 0xFFFFFFFFull && !_stricmp(name, ".tmp");
}
// v3.66 fix 3 REV366-001 (Codex confirm of fix 2): the name alone is no proof. A leftover of that exact name is removed only
// when its bytes are the first bytes of (or all of) the game folder's SH4Refined.ini, the file it was copied from: 1 byte or
// more, at most OWN_INI_READ_MAX, both read in full and compared. It is opened with DELETE access and no write / delete
// sharing, compared through that handle and deleted through it (delete-on-close), so the file removed is the file compared.
// Anything else is kept: an empty file, other bytes (a user's file, or a copy of an ini edited since: ambiguous), a file that
// cannot be opened or read now, no game-folder ini to compare with. 1 = removed; 0 = kept; -1 = ours but the delete failed.
static int OwnIniTmpDrop(const char *tmp, const char *src, DWORD *err)
{
    static char bt[65536], bs[65536];
    LARGE_INTEGER zt, zs;
    HANDLE ht, hs;
    DWORD nt, ns;
    int ours = 0;
    FILE_DISPOSITION_INFO di;
    *err = 0;
    ht = CreateFileA(tmp, GENERIC_READ | DELETE, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (ht == INVALID_HANDLE_VALUE) return 0;
    hs = CreateFileA(src, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (hs != INVALID_HANDLE_VALUE) {
        if (GetFileSizeEx(ht, &zt) && GetFileSizeEx(hs, &zs) && zt.QuadPart > 0 && zt.QuadPart <= OWN_INI_READ_MAX &&
            zt.QuadPart <= zs.QuadPart) {
            LONGLONG left = zt.QuadPart;
            ours = 1;
            while (ours && left > 0) {  // tmp's bytes, then the same count of src's: equal, chunk by chunk
                if (!ReadFile(ht, bt, sizeof bt, &nt, NULL) || !nt || (LONGLONG)nt > left) { ours = 0; break; }
                if (!ReadFile(hs, bs, nt, &ns, NULL) || ns != nt || memcmp(bt, bs, nt)) ours = 0;
                left -= nt;
            }
            if (ours && (!ReadFile(ht, bt, 1, &nt, NULL) || nt)) ours = 0;  // (nothing after its size: no write since)
        }
        CloseHandle(hs);
    }
    if (ours) {
        di.DeleteFile = TRUE;
        if (!SetFileInformationByHandle(ht, FileDispositionInfo, &di, sizeof di)) ours = -1, *err = GetLastError();
    }
    CloseHandle(ht);
    return ours;
}

// The ini (PKG-001): COPIED to a temp of our own name, read back and compared, then renamed into place (no replace). The root
// file stays as it was. Only when SH4Refined\ has no SH4Refined.ini (OwnIniQuarantine ran first) and the root one is valid.
static void OwnMigrateIni(const char *dir, const char *own, char *note, size_t nn)
{
    char root[MAX_PATH], sub[MAX_PATH], tmp[MAX_PATH], pat[MAX_PATH];
    WIN32_FIND_DATAA fd;
    HANDLE h;
    DWORD err;
    int kept = 0;
    sprintf_s(root, sizeof root, "%s" SH4R_INI, dir);
    sprintf_s(sub, sizeof sub, "%s" SH4R_INI, own);
    if (sprintf_s(pat, sizeof pat, "%s" OWN_INI_TMP_PRE "*.tmp", own) > 0 && (h = FindFirstFileA(pat, &fd)) != INVALID_HANDLE_VALUE) {
        do {  // an earlier start's unfinished copy: our exact temp name (PK366-001) AND a copy of the root ini (REV366-001)
            int r;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            if (!OwnIniTmpName(fd.cFileName)) continue;
            if (sprintf_s(tmp, sizeof tmp, "%s%s", own, fd.cFileName) < 0) continue;
            r = OwnIniTmpDrop(tmp, root, &err);
            if (r > 0) OwnNote(note, nn, "an unfinished copy %s removed (its bytes are the game folder's " SH4R_INI "'s)", fd.cFileName);
            else if (r < 0) OwnNote(note, nn, "an unfinished copy %s could not be removed (error %lu): kept", fd.cFileName, err);
            else if (!kept++) OwnNote(note, nn, "%s kept (not a copy of the game folder's " SH4R_INI ", or not readable now)", fd.cFileName);
        } while (FindNextFileA(h, &fd));
        FindClose(h);
        if (kept > 1) OwnNote(note, nn, "%d such file(s) kept in all", kept);
    }
    if (GetFileAttributesA(sub) != INVALID_FILE_ATTRIBUTES || !OwnIniValid(root)) return;
    sprintf_s(tmp, sizeof tmp, "%s" OWN_INI_TMP_PRE "%lu.tmp", own, GetCurrentProcessId());
    if (!CopyFileA(root, tmp, TRUE)) {
        OwnNote(note, nn, SH4R_INI " not copied into " OWN_DIR "\\ (error %lu): the game folder's is used", GetLastError());
        return;
    }
    if (!OwnSameBytes(root, tmp)) {
        DeleteFileA(tmp);
        OwnNote(note, nn, SH4R_INI "'s copy read back different: not used; the game folder's is used");
        return;
    }
    if (!MoveFileExA(tmp, sub, MOVEFILE_WRITE_THROUGH)) {
        const DWORD err = GetLastError();
        DeleteFileA(tmp);
        OwnNote(note, nn, SH4R_INI "'s copy could not be put in place (error %lu): the game folder's is used", err);
        return;
    }
    ++g_ownMoved;
    OwnNote(note, nn, SH4R_INI " copied into " OWN_DIR "\\ (checked byte for byte; the game folder's copy is kept for v3.65 and older, "
            "no longer read)");
}

// ---------------------------------------------------------------- v3.76 L3: what the dll writes moves into layout 2
// Only files and folders the dll itself made (logs, the start marker, the F7 pictures, the dead presets folder, the undo record,
// ini copies, the dump folders); never a shipped folder, an installer record or a tool's folder (the installer moves those).
// Every move: no replace (a target that exists = the source stays, one note), never delete, never across volumes (a rename).
static int g_l3Ret;  // logs\retired: 0 = not tried yet in this start, 1 = there, -1 = could not be made (said once)
static int g_l3N;    // items moved by these steps in this start (the summary line)
static char g_l3Names[256];
static void OwnL3Count(const char *what)
{
    ++g_l3N;
    ++g_ownMoved;
    if (!strstr(g_l3Names, what) && strlen(g_l3Names) + strlen(what) + 3 < sizeof g_l3Names) {
        if (g_l3Names[0]) strcat_s(g_l3Names, sizeof g_l3Names, ", ");
        strcat_s(g_l3Names, sizeof g_l3Names, what);
    }
}
static int OwnL3Parents(const char *own, const char *path)  // 1 = every folder above path (below own) is there, made when missing
{
    char t[MAX_PATH], *p;
    if (strlen(path) >= sizeof t || _strnicmp(path, own, strlen(own))) return 0;
    strcpy_s(t, sizeof t, path);
    for (p = t + strlen(own); *p; ++p)
        if (*p == '\\') {
            *p = 0;
            if (!OwnMakeDir(t)) return 0;
            *p = '\\';
        }
    return 1;
}
static int OwnL3Retired(const char *dir, const char *own, char *out, size_t n, char *note, size_t nn)  // out = S\logs\retired
{
    if (!OwnPathNew(OWNP_RETIRED, dir, own, out, n)) return 0;
    if (!g_l3Ret) {
        g_l3Ret = OwnL3Parents(own, out) && OwnMakeDir(out) ? 1 : -1;
        if (g_l3Ret < 0)
            OwnNote(note, nn, "logs\\retired\\ could not be made (a file or a link in the way, or no write right): the old log, marker "
                    "and ini copies stay where they are");
    }
    return g_l3Ret > 0;
}
// src -> dst without replace; what = the summary's name. 1 = moved. A target that exists, or a move that fails, is one note.
static int OwnL3Move(const char *dir, const char *src, const char *dst, const char *what, char *note, size_t nn)
{
    DWORD err;
    if (OwnExistsAny(dst)) {
        OwnNote(note, nn, "%s not moved: %s exists (it stays where it is and is read there)", OwnRel(src, dir), OwnRel(dst, dir));
        return 0;
    }
    if (OwnMove(src, dst)) {
        OwnL3Count(what);
        return 1;
    }
    err = GetLastError();
    OwnNote(note, nn, "%s not moved to %s (error %lu): it stays where it is", OwnRel(src, dir), OwnRel(dst, dir), err);
    return 0;
}
// 1 .. 3: item id's OLD place S\<name> (place 1) -> its new place; the parents are made. what = summary name.
static int OwnL3Item(const char *dir, const char *own, int id, const char *what, char *note, size_t nn)
{
    char src[MAX_PATH], dst[MAX_PATH];
    if (!OwnPathAt(id, 1, dir, own, src, sizeof src) || !OwnPathNew(id, dir, own, dst, sizeof dst)) return 0;
    if (kOwnItems[id].isDir ? !OwnIsDir(src) : !OwnIsFile(src)) return 0;
    if (OwnExistsAny(dst)) return OwnL3Move(dir, src, dst, what, note, nn);  // (the note says why)
    if (!OwnL3Parents(own, dst)) {
        OwnNote(note, nn, "%s not moved: a folder above %s could not be made (a file or a link in the way, or no write right)",
                OwnRel(src, dir), OwnRel(dst, dir));
        return 0;
    }
    return OwnL3Move(dir, src, dst, what, note, nn);
}
// 1: SH4Refined.log / .prev.log left in SH4Refined\ by v3.75 and older -> logs\ (same name) when the log there does not exist yet at
// this moment, else logs\retired\ as <stem>-<n>.log (the first n that is free). This runs inside OwnMigrate, BEFORE LogRotate and
// before the new log is opened (sh4windowmod.c Init): a log moved to logs\ is then archived by LogRotate like any other.
static void OwnL3Logs(const char *dir, const char *own, char *note, size_t nn)
{
    static const int kId[2] = { OWNP_PREVLOG, OWNP_LOG };
    static const char *const kFmt[2] = { "%s\\SH4Refined.prev-%d.log", "%s\\SH4Refined-%d.log" };
    int i;
    for (i = 0; i < 2; ++i) {
        char src[MAX_PATH], dst[MAX_PATH], ret[MAX_PATH], alt[MAX_PATH];
        int k;
        if (!OwnPathAt(kId[i], 1, dir, own, src, sizeof src) || !OwnIsFile(src)) continue;
        if (!OwnPathNew(kId[i], dir, own, dst, sizeof dst)) continue;
        if (!OwnExistsAny(dst)) { OwnL3Item(dir, own, kId[i], "logs", note, nn); continue; }
        if (!OwnL3Retired(dir, own, ret, sizeof ret, note, nn)) continue;
        for (k = 1; k < 1000; ++k) {
            if (sprintf_s(alt, sizeof alt, kFmt[i], ret, k) < 0) break;
            if (OwnExistsAny(alt)) continue;
            OwnL3Move(dir, src, alt, "logs", note, nn);
            break;
        }
    }
}
// 6: one of the dll's own ini copies left beside the ini: SH4Refined.ini.invalid-*, .utf16*.bak, .utf8bom*.bak. Never the ini
// itself, never *.cmbak (the Content Manager's) and never a *.tmp.
static int OwnL3IsIniCopy(const char *name)
{
    static const char kIni[] = SH4R_INI ".";
    const size_t l = strlen(name);
    const int tmp = l >= 4 && !_stricmp(name + l - 4, ".tmp"), cm = l >= 6 && !_stricmp(name + l - 6, ".cmbak"), bak = l >= 4 && !_stricmp(name + l - 4, ".bak");
    if (_strnicmp(name, kIni, sizeof kIni - 1) || tmp || cm) return 0;
    name += sizeof kIni - 1;
    if (!_strnicmp(name, "invalid-", 8)) return 1;
    return (!_strnicmp(name, "utf16", 5) || !_strnicmp(name, "utf8bom", 7)) && bak;
}
static void OwnL3IniCopies(const char *dir, const char *own, char *note, size_t nn)
{
    char pat[MAX_PATH], ret[MAX_PATH], src[MAX_PATH], dst[MAX_PATH], first[LR_NAME_MAX] = "";
    WIN32_FIND_DATAA fd;
    HANDLE h;
    int refused = 0;
    if (sprintf_s(pat, sizeof pat, "%s" SH4R_INI ".*", own) < 0) return;
    h = FindFirstFileA(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || !OwnL3IsIniCopy(fd.cFileName)) continue;
        if (!OwnL3Retired(dir, own, ret, sizeof ret, note, nn)) break;
        if (sprintf_s(src, sizeof src, "%s%s", own, fd.cFileName) < 0 || sprintf_s(dst, sizeof dst, "%s\\%s", ret, fd.cFileName) < 0) continue;
        if (OwnExistsAny(dst) || !OwnMove(src, dst)) {
            if (!refused++) strncpy_s(first, sizeof first, fd.cFileName, _TRUNCATE);
            continue;
        }
        OwnL3Count("ini copies");
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    if (refused) OwnNote(note, nn, "%d ini copy file(s) left beside the ini (%s%s: a same name in logs\\retired\\, or locked)", refused, first, refused > 1 ? ", ..." : "");
}
// 3: the F7 picture sets in SH4Refined\preview\ -> custom\preview\ by OwnMoveSet (all or none per set). The stock pictures stay
// (the installer moves them). custom\preview\ is a folder name the content scan reserves (custom_sim.h kCuKindDir) and only the
// widescreen / textures / fonts kinds are scanned (custom.inc CuScanKind, handshake.inc): nothing there is read as content.
static void OwnL3Sets(const char *dir, const char *own, char *note, size_t nn)
{
    static const char *const kSets[4] = { "SH4Refined_preview_mine", "SH4Refined_preview_mine_new", "SH4Refined_preview_mine_old",
                                          "preview" };
    static const char *const kExt[4] = { ".dds", ".heat", ".spirit", ".cold" };
    char from[MAX_PATH], to[MAX_PATH], f[MAX_PATH];
    int k, e, any = 0, made = 0;
    if (!OwnPathAt(OWNP_PREVIEW_MINE, 1, dir, own, from, sizeof from) || !OwnPathNew(OWNP_PREVIEW_MINE, dir, own, to, sizeof to)) return;
    if (OwnPathSame(from, to)) return;
    strcat_s(from, sizeof from, "\\");
    strcat_s(to, sizeof to, "\\");
    for (k = 0; k < 4; ++k)
        for (e = 0; e < 4; ++e)
            if (sprintf_s(f, sizeof f, "%s%s%s", from, kSets[k], kExt[e]) > 0 && OwnIsFile(f)) any = 1;
    if (!any) return;
    {
        char t[MAX_PATH];
        strcpy_s(t, sizeof t, to);
        t[strlen(t) - 1] = 0;
        made = OwnL3Parents(own, t) && OwnMakeDir(t);
        if (!made) {
            OwnNote(note, nn, "custom\\preview\\ could not be made (a file or a link in the way, or no write right): the F7 pictures "
                    "stay in " OWN_DIR "\\" OWN_PREVIEW "\\");
            return;
        }
    }
    for (k = 0; k < 4; ++k) {
        const int n = OwnMoveSet(from, to, kSets[k], OWN_DIR "\\" OWN_PREVIEW "\\", "custom\\preview\\", note, nn);
        if (!n) continue;
        OwnL3Count("F7 pictures");  // (one item per set; g_ownMoved counts its files, as the existing steps do)
        g_ownMoved += n - 1;
        OwnNote(note, nn, "%s.* (%d file(s)) -> custom\\preview\\", kSets[k], n);
    }
}
// v3.103.0 CH: SH4Refined\presets\ is in use again (ownpreset.inc: My Preset 1.ini .. 5.ini): with one of these in it the folder stays
static int OwnPresetsUsed(const char *own)
{
    char f[MAX_PATH];
    int k;
    for (k = 1; k <= 5; ++k)
        if (sprintf_s(f, sizeof f, "%spresets\\My Preset %d.ini", own, k) > 0 && OwnExistsAny(f)) return 1;
    return 0;
}
static void OwnL3Layout2(const char *dir, const char *own, char *note, size_t nn)
{
    char ret[MAX_PATH], src[MAX_PATH], dst[MAX_PATH];
    static const int kDump[3] = { OWNP_CUSTOM_DUMP, OWNP_WIDE_DUMP, OWNP_DIAG };
    int i;
    g_l3Ret = g_l3N = 0;
    g_l3Names[0] = 0;
    OwnL3Logs(dir, own, note, nn);  // 1
    // 2: winmm_start.txt at the old place -> logs\retired\. Only when this start's marker is at its new place already (Init's
    // winmm_start wrote logs\winmm_start.txt first): else the old file may be this start's own marker (logs\ not writable).
    if (OwnPathAt(OWNP_START, 1, dir, own, src, sizeof src) && OwnIsFile(src) && OwnPathNew(OWNP_START, dir, own, dst, sizeof dst) &&
        OwnIsFile(dst) && OwnL3Retired(dir, own, ret, sizeof ret, note, nn)) {
        char to[MAX_PATH];
        if (sprintf_s(to, sizeof to, "%s\\winmm_start.txt", ret) > 0) OwnL3Move(dir, src, to, "winmm_start.txt", note, nn);
    }
    OwnL3Sets(dir, own, note, nn);  // 3
    if (sprintf_s(src, sizeof src, "%spresets", own) > 0 && OwnIsDir(src) && !OwnPresetsUsed(own) &&  // 4: the dead presets folder, one rename  // v3.103.0 CH: not the live one
        OwnL3Retired(dir, own, ret, sizeof ret, note, nn) && sprintf_s(dst, sizeof dst, "%s\\presets", ret) > 0)
        OwnL3Move(dir, src, dst, "presets", note, nn);
    OwnL3Item(dir, own, OWNP_PRESETS_UNDO, "presets_undo.ini", note, nn);  // 5
    OwnL3IniCopies(dir, own, note, nn);  // 6
    for (i = 0; i < 3; ++i) OwnL3Item(dir, own, kDump[i], kOwnNames[kDump[i]], note, nn);  // 7
    if (g_l3N)  // 9
        OwnNote(note, nn, "layout 2: moved %d item(s) into logs\\ / data\\ / custom\\preview\\ (%s)", g_l3N, g_l3Names);
}

// Everything above, in order, own layout only. dir: the game folder; own: SH4Refined\ (both end with a backslash).
static void OwnMigrate(const char *dir, const char *own, char *note, size_t nn)
{
    static const char *const kSets[4] = { "SH4Refined_preview_mine", "SH4Refined_preview_mine_new", "SH4Refined_preview_mine_old",
                                          "preview" };
    char pv[MAX_PATH];
    int k;
    g_ownMoved = 0;
    OwnMigrateLogs(dir, own, note, nn);
    OwnMigrateLog(dir, own, SH4R_PREV, note, nn);
    OwnMigrateLog(dir, own, SH4R_LOG, note, nn);
    OwnMutedAdoptDone(dir, own, note, nn);  // v3.66 PK366-003: a marker handed over in a root-layout start: removed first
    OwnMoveOne(dir, own, "", OWN_MUTED, note, nn);
    sprintf_s(pv, sizeof pv, "%s" OWN_PREVIEW, own);
    if (OwnMakeDir(pv))
        for (k = 0; k < 4; ++k) OwnMigrateSet(dir, own, kSets[k], note, nn);
    else
        OwnNote(note, nn, OWN_DIR "\\" OWN_PREVIEW "\\ could not be made (error %lu): the pictures stay in the game folder",
                GetLastError());
    OwnMigrateIni(dir, own, note, nn);
    OwnL3Layout2(dir, own, note, nn);  // v3.76 L3: then what the dll wrote at the v3.75 places moves on into layout 2
}

// ---------------------------------------------------------------- the readers' paths (after Init)
// SH4Refined.muted (v3.76 L1, path table OWNP_MUTED). Own layout: the marker is READ where it is (data\, then SH4Refined\, then the
// game folder's when only it has one: a v3.66 file that could not move) and WRITTEN at the new place data\SH4Refined.muted (made
// when needed; when data\ cannot be made the marker stays where it is, as before v3.76). The root layout: the game folder's only,
// the one the sound code can write (a marker SH4Refined\ holds was handed over to it at Init: OwnMutedAdopt, PK366-003).
static void OwnMutedReadPath(char *out, size_t n)
{
    char root[MAX_PATH];
    sprintf_s(root, sizeof root, "%s" OWN_MUTED, g_dir);
    if (!g_ownLayout) { strcpy_s(out, n, root); return; }
    OwnFind(OWNP_MUTED, NULL, out, n);  // (found: where it is; nowhere: the new place)
}
static void OwnMutedPath(char *out, size_t n)  // where the marker is written (and read back at this start's end)
{
    char sub[MAX_PATH], data[MAX_PATH];
    OwnMutedReadPath(out, n);
    if (!g_ownLayout) return;
    if (!OwnPathNew(OWNP_MUTED, g_dir, g_own, sub, sizeof sub)) return;
    sprintf_s(data, sizeof data, "%sdata", g_own);
    if (OwnMakeDir(data)) strcpy_s(out, n, sub);  // the write goes to the new place, an old marker found elsewhere or not (the read finds it there next)
}
// After a marker was written (or removed) at the new place: the OLD copies it replaces (SH4Refined\SH4Refined.muted; the game
// folder's only when SH4Refined\ is in use) are removed, so the next start does not read stale entries. The marker is the mod's
// own file and the new one names every entry still to do.
static void OwnMutedOldDrop(void)
{
    char sub[MAX_PATH], now[MAX_PATH], old[MAX_PATH];
    int k;
    if (!g_ownLayout) return;
    OwnMutedPath(now, sizeof now);
    if (!OwnPathNew(OWNP_MUTED, g_dir, g_own, sub, sizeof sub) || _stricmp(now, sub)) return;  // (data\ not in use: nothing replaced)
    for (k = 1; k <= 2; ++k)
        if (OwnPathAt(OWNP_MUTED, k, g_dir, g_own, old, sizeof old) && OwnIsFile(old) && _stricmp(old, sub)) DeleteFileA(old);
}
// A preview picture by its bare name (v3.76 L1, path table OWNP_PREVIEW_STOCK for the shipped SH4Refined_preview_stock.*, else
// OWNP_PREVIEW_MINE for the F7 pictures and preview.dds): own layout: where the file is (new place, then SH4Refined\preview\, then
// the game folder: R2C-PKG-001), else the new place (a file the dll writes goes there; the caller makes the folder: OwnPreviewDir).
// The root layout: the game folder, as before. "" = too long.
static int OwnPreviewItem(const char *file) { return !_strnicmp(file, "SH4Refined_preview_stock", 24) ? OWNP_PREVIEW_STOCK : OWNP_PREVIEW_MINE; }
static void OwnPreviewFile(char *out, size_t n, const char *file)
{
    char root[MAX_PATH];
    out[0] = 0;
    if (_snprintf_s(root, sizeof root, _TRUNCATE, "%s%s", g_dir, file) < 0) return;
    if (!g_ownLayout) {
        strcpy_s(out, n, root);
        return;
    }
    OwnFind(OwnPreviewItem(file), file, out, n);
}
// the folder an F7 picture is written into when it is made new: custom\preview\ (and custom\ first); 1 = it is there
static int OwnPreviewDir(void)
{
    char d[MAX_PATH], c[MAX_PATH];
    if (!g_ownLayout || !OwnPathNew(OWNP_PREVIEW_MINE, g_dir, g_own, d, sizeof d)) return 0;
    strcpy_s(c, sizeof c, d);
    *strrchr(c, '\\') = 0;
    return OwnMakeDir(c) && OwnMakeDir(d);
}
