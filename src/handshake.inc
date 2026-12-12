// ================================================================ v3.70 P2: the tools handshake (Refined -> Content Manager, Texture Studio, later tools)
// SH4Refined\logs\refined_session.ini : [Session] [Content] [Cheats] [Live], written at the start, at every custom / cheats
//   scan (CuInit, CuRescanNow: HsScanDone) and every 5 s by the watcher thread (Watch -> HsTick), through <file>.tmp + a
//   rename (MoveFileEx REPLACE_EXISTING), and DELETED at a clean exit (DllMain detach -> HsRemove). A tool treats a
//   heartbeat older than 15 s or a dead pid as "the game is not running".
// SH4Refined\logs\custom_report.txt : "# " header lines, then one TAB-separated line per custom\ file and per cheat, rewritten
//   at each scan (the game thread, once per scan: a few KB; bounded by HS_REPORT_MAX_LINES and HS_NOTE_MAX).
// The pure formatting is handshake_sim.h (test\handshake_test.c). Nothing here reads the game thread's state except a few
// ints (a torn read only shows an older value for 5 s) and the file lists under their own locks. The ini's writers (the game
// thread at a scan, the watcher) do not wait for each other's file I/O: a busy writer (g_hsWriting) makes the other one skip (the next 5 s
// tick writes). v3.71 R05: the only wait is g_hsBusy, a spin for a struct copy (the scan's publish of g_hs; a writer's snapshot of it); the
// formatting, the write and the rename run outside it. (v3.70 said "never wait" while the watcher held the lock across the write.)
#include "handshake_sim.h"
typedef struct { char kind[12], key[40], layer[CU_NAME_MAX], path[MAX_PATH], result[12], detail[160]; unsigned long long size; long long mtime; int layerIdx; } HsNoteRec;
static HsNoteRec *g_hsNote;           // this scan's ignored / refused / off / font / long-path files (CuScan fills it)
static int g_hsNoteN, g_hsNoteLost;
static HsSession g_hs;                // the last scan's numbers (the game thread writes, the watcher reads)
static char g_hsKinds[96], g_hsGame[MAX_PATH], g_hsLog[MAX_PATH], g_hsSessionPath[MAX_PATH], g_hsReportPath[MAX_PATH];
static int g_hsReady, g_hsWrote, g_hsScan;
static unsigned g_hsLastTick;
static volatile LONG g_hsBusy;         // v3.71 R05: held only for a short copy of g_hs (the game thread's publish, the writers' snapshot): a spin of microseconds
static volatile LONG g_hsWriting;      // v3.71 R05: one writer at a time (format + write + rename, outside g_hsBusy); a second writer skips, the next tick retries
// v3.70 MERGE: [Live] poke / dir / receiver read P1's receiver (poke.inc, included from texpack.inc: g_tpkPokeIni = [Textures] Poke,
// g_tpkOn = the receiver runs, g_tpkDir = its folder); the old g_hsPoke / g_hsReceiver / g_hsPokeDir are gone.

static long long HsNow(void)
{
    FILETIME ft;
    ULARGE_INTEGER u;
    GetSystemTimeAsFileTime(&ft);
    u.LowPart = ft.dwLowDateTime;
    u.HighPart = ft.dwHighDateTime;
    return HsUnixFromFileTime(u.QuadPart);
}
static long long HsUnixOf(const FILETIME *ft)
{
    ULARGE_INTEGER u;
    u.LowPart = ft->dwLowDateTime;
    u.HighPart = ft->dwHighDateTime;
    return HsUnixFromFileTime(u.QuadPart);
}
static const char *HsRel(const char *path)  // from custom\ (g_cuDir) when inside it
{
    const size_t n = strlen(g_cuDir);
    if (n && !_strnicmp(path, g_cuDir, n)) return path + n + (path[n] == '\\' ? 1 : 0);
    return path;
}
static const char *HsLayerName(int layer) { return layer <= 0 || layer >= g_cuLayerN ? "" : g_cuLayer[layer].name; }

// atomic write: <path>.tmp then rename over path. 1 = done.
static int HsWriteAtomic(const char *path, const void *data, size_t len)
{
    char tmp[MAX_PATH + 8];
    HANDLE h;
    DWORD got = 0;
    int ok;
    if (strlen(path) + 5 >= sizeof tmp) return 0;
    sprintf_s(tmp, sizeof tmp, "%s.tmp", path);
    h = CreateFileA(tmp, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    ok = WriteFile(h, data, (DWORD)len, &got, NULL) && got == (DWORD)len;
    CloseHandle(h);
    if (ok) ok = MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
    if (!ok) DeleteFileA(tmp);
    return ok;
}

// ---------------------------------------------------------------- the scan's notes (custom.inc CuScan*, forward-declared there)
static void HsNotesReset(void)
{
    if (!g_hsNote) g_hsNote = (HsNoteRec *)calloc(HS_NOTE_MAX, sizeof *g_hsNote);
    g_hsNoteN = g_hsNoteLost = 0;
}
static void HsNote(const char *kind, int layer, const char *key, const char *path, unsigned long long size, long long mtime,
                   const char *result, const char *detail)
{
    HsNoteRec *r;
    if (!g_hsNote) return;
    if (g_hsNoteN >= HS_NOTE_MAX) {
        ++g_hsNoteLost;
        return;
    }
    r = &g_hsNote[g_hsNoteN++];
    HsClean(r->kind, sizeof r->kind, kind);
    HsClean(r->key, sizeof r->key, key);
    HsClean(r->layer, sizeof r->layer, HsLayerName(layer));
    HsClean(r->path, sizeof r->path, HsRel(path));
    HsClean(r->result, sizeof r->result, result);
    HsClean(r->detail, sizeof r->detail, detail);
    r->size = size;
    r->mtime = mtime;
    r->layerIdx = layer;  // v3.70 MERGE: HsFontNotes' conflict labels
}
// v3.70 MERGE (P2 follow-up 3): a file noted from its path (the cheats.ini that is over 64 KB: cheats.inc CheReload)
static void HsNoteFile(const char *kind, int layer, const char *key, const char *path, const char *result, const char *detail)
{
    WIN32_FILE_ATTRIBUTE_DATA a;
    unsigned long long sz = 0;
    long long mt = 0;
    if (U8GetAttrEx(path, &a)) {  // v3.72 UN372
        sz = ((unsigned long long)a.nFileSizeHigh << 32) | a.nFileSizeLow;
        mt = HsUnixOf(&a.ftLastWriteTime);
    }
    HsNote(kind, layer, key, path, sz, mt, result, detail);
}

// v3.70 MERGE (P2 follow-up 1): the files the loaders refused at load (custom.inc CuRefuse's own mark: a bad file, skipped for
// the rest of this list). The next report rewrite (the next scan, which makes the lists fresh) writes them as refused with the
// reason, and the key's next file as used. Keyed by path + size + mtime, so a changed file is a new file. No new hook.
#define HS_REFUSED_MAX 256
typedef struct { char path[MAX_PATH]; unsigned long long size; long long mtime; char why[96]; } HsRefusedRec;
static HsRefusedRec *g_hsRef;
static int g_hsRefN;
static unsigned g_hsRefHead;  // v3.70 Codex HS370-002: the oldest record, once the memo is full
static volatile LONG g_hsRefLock;
static int g_hsRefLost;  // v3.70 fix 2 (HS370-004): refusals the memo could not keep (a record overwritten) since the game start
static void HsMarkRefused(const char *path, unsigned long long size, long long mtime, const char *why)
{
    int i;
    while (InterlockedExchange(&g_hsRefLock, 1)) Sleep(0);
    if (!g_hsRef) g_hsRef = (HsRefusedRec *)calloc(HS_REFUSED_MAX, sizeof *g_hsRef);
    if (g_hsRef) {
        for (i = 0; i < g_hsRefN; ++i)
            if (!_stricmp(g_hsRef[i].path, path) && g_hsRef[i].size == size && g_hsRef[i].mtime == mtime) break;
        // v3.70 Codex HS370-002: a full memo drops its OLDEST record (a ring), never the newest: the refusals of the list being loaded
        // are the ones the next report asks about (it used to stop recording after 256 unique files)
        if (i == g_hsRefN && g_hsRefN < HS_REFUSED_MAX) ++g_hsRefN;
        else if (i == g_hsRefN) {
            i = g_hsRefHead++ % HS_REFUSED_MAX;
            ++g_hsRefLost;  // v3.70 fix 2 (HS370-004): counted; the report says so
        }
        if (i >= 0) {
            strcpy_s(g_hsRef[i].path, sizeof g_hsRef[i].path, path);
            g_hsRef[i].size = size;
            g_hsRef[i].mtime = mtime;
            HsClean(g_hsRef[i].why, sizeof g_hsRef[i].why, why);
        }
    }
    InterlockedExchange(&g_hsRefLock, 0);
}
static int HsRefusedWhy(const char *path, unsigned long long size, long long mtime, char *why, size_t n)  // 1 = refused at load
{
    int i, r = 0;
    while (InterlockedExchange(&g_hsRefLock, 1)) Sleep(0);
    for (i = 0; i < g_hsRefN && !r; ++i)
        if (!_stricmp(g_hsRef[i].path, path) && g_hsRef[i].size == size && g_hsRef[i].mtime == mtime) {
            strcpy_s(why, n, g_hsRef[i].why);
            r = 1;
        }
    InterlockedExchange(&g_hsRefLock, 0);
    return r;
}

// v3.70 fix 2 (HS370-004) / fix 3 (CF370-002): the overflow count since the game start (the memo itself is never cleared).
static int HsRefusedLostNow(void)
{
    int n;
    while (InterlockedExchange(&g_hsRefLock, 1)) Sleep(0);
    n = g_hsRefLost;
    InterlockedExchange(&g_hsRefLock, 0);
    return n;
}

// v3.70 MERGE (P2 follow-up 3): the INI and the report are UTF-8 without a BOM (the game folder's paths are in the ANSI code page inside the dll; the custom\ names are UTF-8: v3.75 B3-08).
// Returns a malloc'd copy (*len bytes), NULL = the conversion failed (the caller writes the ANSI text then).
static char *HsToUtf8(const char *buf, size_t n, size_t *len)
{
    // v3.75 B3-08: the text mixes ACP bytes (g_hsGame, from the A APIs) with UTF-8 (pack and file names from custom\): a plain
    // ACP -> UTF-8 pass double-encoded the names. U8MixedFromAcp keeps every valid UTF-8 sequence and reads only the other
    // high bytes as the ACP.
    char *u = (char *)malloc(n * 3 + 4);
    size_t r;
    if (!u) return NULL;
    r = U8MixedFromAcp(buf, n, u, n * 3 + 4);
    if (r == (size_t)-1) {
        free(u);
        return NULL;
    }
    *len = r;
    return u;
}
// a pack that is off (its name starts with "_", "-Name" in load_order.txt, or past 31): every file in it is listed as off
static void HsNoteOffPack(const char *name, const char *why)
{
    static const int kinds[] = { CU_KIND_WIDE, CU_KIND_TEX, CU_KIND_FONT };
    char dir[MAX_PATH], sub[MAX_PATH], path[MAX_PATH], rel[MAX_PATH], stem[MAX_PATH], det[160];
    int k, i, n;
    CuDirEnt *v;
    _snprintf_s(det, sizeof det, _TRUNCATE, "the pack is off (%s)", why);
    for (k = 0; k < 3; ++k) {
        if (!CuJoin(sub, sizeof sub, g_cuDir, name) || !CuJoin(dir, sizeof dir, sub, kCuKindDir[kinds[k]])) continue;
        n = CuDirList(dir, "*", 0, &v);
        for (i = 0; i < n; ++i) {
            TpKey key = 0;
            int before;
            if (!CuJoin(path, sizeof path, dir, v[i].name)) continue;
            stem[0] = 0;
            if (kinds[k] == CU_KIND_FONT) {
                char *dot = strrchr(v[i].name, '.');
                strcpy_s(stem, sizeof stem, v[i].name);
                if (dot) stem[dot - v[i].name] = 0;
            } else if (CuKeyOfName(v[i].name, ".dds", &key, stem, sizeof stem) == 1)
                sprintf_s(stem, sizeof stem, "%016I64x", key);
            else
                strcpy_s(stem, sizeof stem, v[i].name);
            HsClean(rel, sizeof rel, name);
            before = g_hsNoteN;  // v3.70 fix 2 (HS370-005): the layer is set only on the record this call appended
            HsNote(kCuKindDir[kinds[k]], -1, stem, path, ((unsigned long long)v[i].fd.nFileSizeHigh << 32) | v[i].fd.nFileSizeLow,
                   HsUnixOf(&v[i].fd.ftLastWriteTime), "off", det);
            if (g_hsNoteN > before) strcpy_s(g_hsNote[g_hsNoteN - 1].layer, CU_NAME_MAX, rel);  // (layer is not a layer here: the pack's name)
        }
        free(v);
    }
}

// ---------------------------------------------------------------- the files
static void HsFillSession(HsSession *s, char *mf, size_t mfn, char *mff, size_t mffn)  // inside g_hsBusy: copies only, no I/O
{
    *s = g_hs;
    s->pid = GetCurrentProcessId();
    s->heartbeat = HsNow();
    // v3.70 MERGE: a movie = the subtitles' movie byte (0x12A1DA6); not in a game (engine mode 0x1236D4C != 6: the title and the front
    // end, also after a return to the title) = title; in a game: the pause flag = menu, else play. (Was: room key != 0, always true.)
    s->state = HsStateName(RzInGame(), g_lhInPause != 0, SubMovie());
    s->poke = g_tpkPokeIni;
    s->receiver = g_tpkOn;
    s->pokeDir = g_tpkOn ? g_tpkDir : "";
    // v3.70 MERGE (P2 follow-up 4): the Menu Font in use (the ini word) and where its sheet comes from; v3.71 R05: copied into the
    // caller's own buffers (the snapshot outlives g_hsBusy, no shared statics)
    strcpy_s(mf, mfn, g_fnIni[0] ? g_fnIni : "Stock");
    strcpy_s(mff, mffn, g_fnState == 1 && g_fnSrc[0] ? g_fnSrc : "stock cell");
    s->menuFont = mf;
    s->menuFontFile = mff;
}
static void HsWriteSession(void)
{
    char buf[8192];
    HsSession s;
    char mf[64], mff[MAX_PATH];
    size_t n, ul = 0;
    char *u;
    int wrote;
    if (!g_hsReady || !g_hsSessionPath[0]) return;
    if (InterlockedExchange(&g_hsWriting, 1)) {  // the other writer is at it: this one is skipped, the next tick retries
        g_hsWrote = 0;
        return;
    }
    // v3.71 R05 (Codex Sol audit): snapshot g_hs under the short lock, format and write OUTSIDE it (an antivirus stalling the rename no
    // longer makes the game thread spin in the scan's publish)
    while (InterlockedExchange(&g_hsBusy, 1)) Sleep(0);
    HsFillSession(&s, mf, sizeof mf, mff, sizeof mff);
    InterlockedExchange(&g_hsBusy, 0);
    n = HsFormatSession(buf, sizeof buf, &s);
    u = n ? HsToUtf8(buf, n, &ul) : NULL;  // v3.70 MERGE (P2 follow-up 3): UTF-8, no BOM
    wrote = n && (u ? HsWriteAtomic(g_hsSessionPath, u, ul) : HsWriteAtomic(g_hsSessionPath, buf, n));
    free(u);
    g_hsWrote = wrote != 0;
    if (wrote) g_hsLastTick = GetTickCount();
    InterlockedExchange(&g_hsWriting, 0);
}
static void HsTick(void)  // the watcher thread, every loop (100 ms): the 5 s heartbeat
{
    if (g_hsReady && HsHeartbeatDue(GetTickCount(), g_hsLastTick, g_hsWrote)) HsWriteSession();
}
static void HsRemove(int processExit)  // DllMain detach: a clean exit removes the file (a crash leaves it: its pid is dead)
{
    char tmp[MAX_PATH + 8];
    DWORD t0;
    if (!g_hsSessionPath[0]) return;
    g_hsReady = 0;
    t0 = GetTickCount();
    // v3.71 R05: after a write in progress (g_hsReady = 0 stops a new one); v3.75 B3-04: bounded (HsRemoveMayWait): at process
    // exit no wait (a writer killed mid-write never clears the flag: the exit hung here), at an unload 2 s at most
    while (InterlockedExchange(&g_hsWriting, 1) && HsRemoveMayWait(processExit, (unsigned)(GetTickCount() - t0))) Sleep(1);
    DeleteFileA(g_hsSessionPath);
    sprintf_s(tmp, sizeof tmp, "%s.tmp", g_hsSessionPath);
    DeleteFileA(tmp);
}

static int HsAppend(char **buf, size_t *cap, size_t *n, const char *s, size_t len)  // grows to 2 MB at most
{
    if (*n + len + 1 > *cap) {
        size_t nc = *cap * 2;
        char *nb;
        while (nc < *n + len + 1) nc *= 2;
        if (nc > (2u << 20)) return 0;
        nb = (char *)realloc(*buf, nc);
        if (!nb) return 0;
        *buf = nb;
        *cap = nc;
    }
    memcpy(*buf + *n, s, len);
    *n += len;
    return 1;
}
#define HS_LINE(kind, key, layer, path, result, detail, size, mtime)                                                         \
    do {                                                                                                                      \
        char one[1400];                                                                                                       \
        size_t l1;                                                                                                            \
        if (lines >= HS_REPORT_MAX_LINES) { ++cut; break; }                                                                   \
        l1 = HsFormatReportLine(one, sizeof one, kind, key, layer, path, result, detail, size, mtime);                        \
        if (l1 && HsAppend(&buf, &cap, &n, one, l1)) ++lines; else ++cut;                                                     \
    } while (0)

// v3.70 MERGE (P2 follow-up 4): the font sheets of the scan as the font lookup (custom.inc CuFontPath, font.inc FnLoadSheet) takes
// them: layers in order, a sheet whose size or header check fails is refused (the next place is tried), the first good sheet of
// a name is used, a good one of the same name in a lower layer is a conflict (lost to the winner's layer).
// v3.70 Codex HS370-003: at most this many sheets are re-read and CRC-checked a scan (each is FN_FILE_BYTES, ~3 MB, on the game thread);
// a sheet past it is reported "unverified" (v3.71 R04: its size matched, it was not re-read; the reason is in the detail column; the
// loader's own check stays the authority at load)
#define HS_FONT_CHECK_MAX 32
static void HsFontNotes(HsSession *s)
{
    int i, j, checked = 0;
    for (i = 0; i < g_hsNoteN; ++i) {
        HsNoteRec *r = &g_hsNote[i];
        char full[MAX_PATH], why[160];
        const char *bad = NULL;
        int unver = 0;
        if (strcmp(r->kind, "fonts") || strcmp(r->result, "used")) continue;
        if (r->size != (unsigned long long)FN_FILE_BYTES) bad = "wrong file size";
        else if (++checked > HS_FONT_CHECK_MAX) unver = 1;  // v3.70 HS370-003 bound; v3.71 R04: past it the sheet is "unverified" (size right; not re-read); conflicts still apply
        else {
            unsigned char *b = (unsigned char *)malloc((size_t)r->size);
            FnSheet sheet;
            HANDLE h;
            DWORD got = 0;
            if (r->path[1] == ':' || (r->path[0] == '\\' && r->path[1] == '\\')) strcpy_s(full, sizeof full, r->path);
            else if (!CuJoin(full, sizeof full, g_cuDir, r->path)) full[0] = 0;
            h = b && full[0] ? U8CreateFile(full, GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL) : INVALID_HANDLE_VALUE;  // v3.72 UN372
            if (h == INVALID_HANDLE_VALUE) bad = "could not be read";
            else {
                if (!ReadFile(h, b, (DWORD)r->size, &got, NULL) || got != (DWORD)r->size) bad = "could not be read";
                else bad = FnSheetParse(b, (size_t)r->size, &sheet);  // the same check as the loader's: the header, the CRCs
                CloseHandle(h);
            }
            free(b);
        }
        if (bad) {
            _snprintf_s(why, sizeof why, _TRUNCATE, "%s: the next place is tried", bad);
            HsClean(r->result, sizeof r->result, "refused");
            HsClean(r->detail, sizeof r->detail, why);
            ++s->refused;
            continue;
        }
        for (j = 0; j < i; ++j) {
            const HsNoteRec *q = &g_hsNote[j];
            if (!strcmp(q->kind, "fonts") && (!strcmp(q->result, "used") || !strcmp(q->result, "unverified")) && !_stricmp(q->key, r->key)) {
                _snprintf_s(why, sizeof why, _TRUNCATE, "lost to %s", CuLayerLabel(q->layerIdx));
                HsClean(r->result, sizeof r->result, "conflict");
                HsClean(r->detail, sizeof r->detail, why);
                ++s->conflicts;
                unver = 0;
                break;
            }
        }
        if (unver) {  // v3.71 R04: not "used": nothing re-read this sheet (the cap), so the report does not claim it was checked
            _snprintf_s(why, sizeof why, _TRUNCATE, "not re-read: past the %d-sheet check cap of one scan (the size matches; the game checks it at load)", HS_FONT_CHECK_MAX);
            HsClean(r->result, sizeof r->result, "unverified");
            HsClean(r->detail, sizeof r->detail, why);
        }
    }
}

// CuInit / CuRescanNow after CuSummary and CheReload (the game thread): the numbers, custom_report.txt, refined_session.ini
static void HsScanDone(void)
{
    char *buf = (char *)malloc(65536);
    size_t cap = 65536, n = 0;
    int lines = 0, cut = 0, k, i;
    char hdr[1200], key[40];
    // v3.70 MERGE (P2 follow-up 2): the scan's numbers are built in ns and published to g_hs (what the watcher's heartbeat writes into
    // refined_session.ini) only after custom_report.txt is complete on disk (.tmp + rename): a tool that sees scan=N in the ini finds
    // report N, never N - 1.
    HsSession ns = g_hs, *s = &ns;
    if (!g_hsSessionPath[0]) {  // first call: the paths (g_own ends with "\")
        char logs[MAX_PATH];
        sprintf_s(logs, sizeof logs, "%slogs", g_own);
        CreateDirectoryA(logs, NULL);
        sprintf_s(g_hsSessionPath, sizeof g_hsSessionPath, "%s\\refined_session.ini", logs);
        sprintf_s(g_hsReportPath, sizeof g_hsReportPath, "%s\\custom_report.txt", logs);
        strcpy_s(g_hsGame, sizeof g_hsGame, g_dir);
        while (g_hsGame[0] && g_hsGame[strlen(g_hsGame) - 1] == '\\') g_hsGame[strlen(g_hsGame) - 1] = 0;
        if (!g_hsLog[0]) sprintf_s(g_hsLog, sizeof g_hsLog, "%s" SH4R_LOG, g_own);  // v3.76 L1: Init sets it to the file it opened (logs\SH4Refined.log, else the old places)
        g_hsKinds[0] = 0;
        for (k = 0; k < CU_KINDS; ++k) {
            if (k) strcat_s(g_hsKinds, sizeof g_hsKinds, ",");
            strcat_s(g_hsKinds, sizeof g_hsKinds, kCuKindDir[k]);
        }
        s->build = s->version = SH4WM_VERSION;
        s->started = HsNow();
        s->maxPacks = CU_LAYER_MAX - 1;
        s->game = g_hsGame;
        s->log = g_hsLog;
        s->customDir = g_cuDir;
        s->kinds = g_hsKinds;
    }
    ++g_hsScan;
    s->scan = s->cheatScan = g_hsScan;
    s->scanTime = s->cheatScanTime = HsNow();
    s->contentEnabled = g_cuEnabled != 0;
    s->layers = g_cuLayerN;
    s->packs = g_cuLayerN > 0 ? g_cuLayerN - 1 : 0;
    s->fonts = g_cuFonts;
    s->ignored = g_cuIgnored;
    s->refused = g_cuRefusedScan;
    s->conflicts = g_cuConflicts;
    s->cheatsEnabled = g_cheEnabled != 0;
    s->codePatches = 0;  // code patches (kind=patch) are refused: v3.70 later
    s->cheatFiles = g_cheFiles;
    s->cheats = g_cheN;
    s->cheatRefused = g_cheRefused;
    s->usable = s->on = 0;
    if (!buf) return;
    HsFormatReportHeader(hdr, sizeof hdr, SH4WM_VERSION, g_hsScan, s->scanTime, g_cuDir);
    HsAppend(&buf, &cap, &n, hdr, strlen(hdr));
    EnterCriticalSection(&g_cuLock);
    s->wideKeys = s->texKeys = 0;
    for (k = 0; k < 2; ++k) {
        const CuList *l = &g_cuList[k];
        int count, same, layers, next;
        // v3.72 FIX (HS372, the 0xc0000142 start crash): the run is measured BEFORE the body; the old loop called CuRunInfo only in
        // its step, so the first run's count was uninitialized and the body read past the list (an access violation in DllMain
        // as soon as custom\ held one picture or texture; v3.70.0 .. v3.71.0)
        for (i = 0; i < l->n; i = next) {
            int j;
            // v3.70 MERGE: the winner is the first file the loaders did not refuse (follow-up 1: CuRefuse's mark, kept by HsMarkRefused)
            int win = -1;
            char why[160];
            next = CuRunInfo(l->e, l->n, i, &count, &same, &layers);
            for (j = i; j < i + count && win < 0; ++j) {
                const CuFile *f = &l->f[l->e[j].file];
                if (!HsRefusedWhy(f->path, f->size, HsUnixOf(&f->wt), why, sizeof why)) win = j;
            }
            if (k == CU_KIND_WIDE) ++s->wideKeys;
            else ++s->texKeys;
            for (j = i; j < i + count; ++j) {
                const CuEnt *e = &l->e[j];
                const CuFile *f = &l->f[e->file];
                const char *res;
                char det[200];
                det[0] = 0;
                if (HsRefusedWhy(f->path, f->size, HsUnixOf(&f->wt), why, sizeof why)) {
                    res = "refused";
                    _snprintf_s(det, sizeof det, _TRUNCATE, "%s", why);
                    ++s->refused;
                } else if (j == win) {
                    int m;
                    res = "used";
                    for (m = j + 1; m < i + count; ++m) {  // the next file that would be used: another layer = "also in"
                        const CuFile *g = &l->f[l->e[m].file];
                        if (l->e[m].layer != e->layer && !HsRefusedWhy(g->path, g->size, HsUnixOf(&g->wt), why, sizeof why)) {
                            _snprintf_s(det, sizeof det, _TRUNCATE, "also in \"%s\"", CuLayerLabel(l->e[m].layer));
                            break;
                        }
                    }
                } else if (win >= 0 && e->layer == l->e[win].layer) {
                    res = "duplicate";  // v3.70 MERGE (follow-up 5): was "fallback": a second file of the key in the same folder
                    strcpy_s(det, sizeof det, "two files in one folder: the first A..Z is used");
                } else {
                    res = "conflict";
                    _snprintf_s(det, sizeof det, _TRUNCATE, "lost to %s", CuLayerLabel(win >= 0 ? l->e[win].layer : l->e[i].layer));
                }
                sprintf_s(key, sizeof key, "%016I64x", e->key);
                HS_LINE(kCuKindDir[k], key, HsLayerName(f->layer), HsRel(f->path), res, det, f->size, HsUnixOf(&f->wt));
            }
        }
    }
    LeaveCriticalSection(&g_cuLock);
    HsFontNotes(s);  // v3.70 MERGE (follow-up 4)
    for (i = 0; i < g_hsNoteN; ++i) {
        const HsNoteRec *r = &g_hsNote[i];
        HS_LINE(r->kind, r->key, r->layer, r->path, r->result, r->detail, r->size, r->mtime);
    }
    if (g_hsNoteLost) cut += g_hsNoteLost;
    if (g_cheLockOk) EnterCriticalSection(&g_cheLock);
    {
        int lastLayer = -2;
        long long mt = 0;
        unsigned long long sz = 0;
        for (i = 0; i < g_cheN; ++i) {
            const CheCheat *c = &g_cheT[i];
            char path[MAX_PATH], det[160];
            WIN32_FILE_ATTRIBUTE_DATA a;
            const char *res = "used";
            if (c->layer != lastLayer) {
                lastLayer = c->layer;
                mt = 0;
                sz = 0;
                if (CuJoin(path, sizeof path, g_cuLayer[c->layer].dir, "cheats\\cheats.ini") && U8GetAttrEx(path, &a)) {  // v3.72 UN372
                    mt = HsUnixOf(&a.ftLastWriteTime);
                    sz = ((unsigned long long)a.nFileSizeHigh << 32) | a.nFileSizeLow;
                }
            }
            if (c->status != CHE_OK) {
                res = "refused";
                _snprintf_s(det, sizeof det, _TRUNCATE, "line %d: %s", c->line, CheReason(c->status));
            } else {
                ++s->usable;
                s->on += c->on != 0;
                _snprintf_s(det, sizeof det, _TRUNCATE, "usable; on=%d%s", c->on != 0, g_cheEnabled ? "" : "; Your Cheats is Off");
            }
            _snprintf_s(path, sizeof path, _TRUNCATE, "%s%scheats\\cheats.ini", HsRel(g_cuLayer[c->layer].dir), c->layer > 0 ? "\\" : "");
            if (c->layer <= 0) _snprintf_s(path, sizeof path, _TRUNCATE, "cheats\\cheats.ini");
            HS_LINE("cheats", c->name, HsLayerName(c->layer), path, res, det, sz, mt);
        }
    }
    if (g_cheLockOk) LeaveCriticalSection(&g_cheLock);
    {   // v3.70 fix 2 (HS370-004): a full refusal memo lost records: say so, so no unrecorded file is taken as used
        const int lost = HsRefusedLostNow();
        if (lost) {
            char t[160];
            sprintf_s(t, sizeof t, "# refusal memo overflow: %d refusal(s) were not recorded; a file shown as used may have been refused\r\n", lost);
            HsAppend(&buf, &cap, &n, t, strlen(t));
        }
    }
    if (cut) {
        char t[80];
        sprintf_s(t, sizeof t, "# truncated: %d more line(s) not listed\r\n", cut);
        HsAppend(&buf, &cap, &n, t, strlen(t));
    }
    {   // UTF-8, no BOM (the paths are in the ANSI code page)
        size_t ul = 0;
        char *u = HsToUtf8(buf, n, &ul);
        int ok = u ? HsWriteAtomic(g_hsReportPath, u, ul) : HsWriteAtomic(g_hsReportPath, buf, n);
        free(u);
        free(buf);
        if (!ok) {  // v3.70 Codex HS370-001: the report was not replaced: the ini keeps the previous scan number (never scan=N over report N - 1)
            LogAnomaly("handshake", "custom_report.txt could not be replaced: refined_session.ini keeps its previous scan number");
            return;
        }
    }
    // v3.70 fix 3 (Codex CF370-002): the memo is never cleared (keyed by path + size + mtime, a refusal stays true until the file
    // changes; clearing it lost refusals marked while this report was written, and showed them as used before the loader retried).
    // Only a full ring loses records, and g_hsRefLost (since the game start) says so in every report.
    // v3.70 fix 2 (HS370-006, audit D4): g_hs is also copied by the writers' HsFillSession inside g_hsBusy: hold it (v3.71 R05: that is
    // a struct copy only; the file I/O of a writer is outside it, so this wait is microseconds, not an antivirus stall)
    while (InterlockedExchange(&g_hsBusy, 1)) Sleep(0);
    g_hs = ns;  // v3.70 MERGE (follow-up 2): the report is on disk; the ini may carry this scan number from now
    InterlockedExchange(&g_hsBusy, 0);
    g_hsReady = 1;
    g_hsWrote = 0;
    HsWriteSession();  // (another writer at it -> skipped, the next tick)
}
