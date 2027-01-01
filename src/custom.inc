// ================================================================ v3.68 B CU368: your own content (SH4Refined\custom\)
// The user (2026-12-02): "Allow users to easily add their own content to our mod. Ex. A user named Perfect End Strange
// wants to add their custom art to one of the game's menus (A memo). Their custom additions will always take priority over
// our stock mod so they survive updates seamlessly." Design: staging\v368\USER_CONTENT_DESIGN.md (Codex: no finding); the
// session's answers: folder SH4Refined\custom\, own centre allowed, stock sides under a replaced 4:3 picture (Route C),
// hidden [Custom] Enabled (1) and Dump (0), no Options row this version, the stock pack unchanged.
// v3.68 C YC368: [Custom] Enabled is now the row Gameplay > Your Content (Off / On*, the Options Layout session's words;
// layout_data.py v3.68), live: CuSetEnabled (below) writes the ini and switches at once: every custom lookup (CuCand,
// CuHasKey, CuFontPath, the dump) answers "none" from the next call, and the re-read is asked for the next frame end (the
// lists empty or read again, the custom Wide Art released and read again from the next layer, the font sheet chosen again:
// font.inc FnCustomChanged). What waits: bank textures already made from custom\ stay until the game loads them again (a
// memo reopened, a room entered), as at every re-read; with no custom texture / Wide Art file at the start, or Your Content
// Off at the start, the loader hooks are not in, so custom textures and own-centre pictures at 4:3 wait for a restart
// (logged).
// v3.68 FIX1 (fix round 1: Codex CU368-001 / 002 / 003, the modes audit D1 / D2 / R2 / R8): [Custom] MaxMB counts the
// custom bank textures ALIVE (g_cuLive: each texture made, dropped when the game releases it; never zeroed at a re-read);
// a reservation is undone on every failure; every file of a key is a fallback (no cap of 8); a file's refusals are per use
// (wide picture / 4:3 crop or bank texture) and only permanent ones (header, size, format, geometry) stick: the budget,
// memory and CreateTexture are retried at the next load; with Your Content Off (or nothing to look up) the texture hooks
// hash nothing (texpack.inc TexCreate's early out).
// Pure rules: custom_sim.h (test\custom_sim_test.c). Included at the end of wideart.inc (it uses Wide Art's table and
// dump helpers); wideart.inc, texpack.inc and font.inc call it.
//
// What it does:
// - CuInit (DllMain Init, before TexPackInstall): [Custom] Enabled / Dump / MaxMB / StockSidesUnder / Folder (hidden),
//   the scan (listings only: no file is opened but load_order.txt, pack.txt and the stock manifest's names) and the
//   start line. The texture loader hooks (texpack.inc) are installed when a custom texture or Wide Art file exists, also
//   with [Textures] Pack=0.
// - Lookup, per key: the loose files, the packs (load_order.txt, then A..Z), then the stock mod, then the game. Every
//   file a key has is a fallback for the one above it: a bad file is logged once and the next one is used.
// - The re-read (CuRereadAsk): at every Options exit (SetResIndex, after the start) the listings are made again at the
//   next frame end with no Wide Art read in flight (wideart.inc WartFrameEnd). A Wide Art key whose files changed (path,
//   size, time) is released and read again at its next draw; the texture lists are swapped under the lock, so a memo
//   reopened or a room entered again uses the new file. Textures already alive stay until the game makes them again.
//   Nothing is released while it is bound: a Wide Art texture is bound only inside its own draw call (WartFlushArt /
//   WartSpriteDraw put the game's texture back), and the re-read runs at the frame end.
// - The dll only reads custom\: never a write, a move or a delete there. [Custom] Dump=1 writes to custom_dump\.
#include "packs_sim.h"  // v3.73 U2: the pack table types and the pure pack rules (CONTRACT_P3P4.md 3)
static CuPackTable g_cuPacks;     // v3.73 U2: every pack folder the last scan saw (readers copy under g_cuLock)
static CuPackTable g_cuPackScan;  // v3.73 U2: CuScan's own table (game thread only); CuInit / CuRescanNow copy it into g_cuPacks
static int g_cuEnabled = 1, g_cuDump, g_cuMaxMB = CU_MAXMB_DEF, g_cuSidesUnder = 1;
static char g_cuFolderIni[MAX_PATH], g_cuDir[MAX_PATH];
typedef struct { char name[CU_NAME_MAX]; char dir[MAX_PATH]; CuPackInfo info; } CuLayer;
static CuLayer g_cuLayer[CU_LAYER_MAX];
static int g_cuLayerN;
typedef struct {
    char path[MAX_PATH];  // the full path
    int layer;            // 0 = the top layer
    DWORD size;
    FILETIME wt;
    BYTE bad;             // v3.68 FIX1: CU_BAD_* per use (permanent refusals, logged): the next file of its key is used
                          // for that use; read again after a re-read
    BYTE modeKnown, mode; // Wide Art: the mode found (the texture hook skips a file that is not own centre)
    BYTE soft;            // v3.68 FIX1: CU_BAD_* of the uses whose transient refusal is logged (tried again at the next load)
    BYTE usedLogged;      // its first-use line is written
} CuFile;
typedef struct { CuFile *f; CuEnt *e; int n, cap; } CuList;   // e sorted (key, layer, A..Z); e[i].file indexes f
static CuList g_cuList[2];                                      // CU_KIND_WIDE, CU_KIND_TEX
static int g_cuFonts, g_cuIgnored, g_cuRefusedScan, g_cuConflicts, g_cuInitDone, g_cuTexAtStart;
static int g_cuInitFailed;  // v3.75 B3-03: the start-up guard caught a fault (CuInitFailLatch): custom content off for the session
static volatile LONG g_cuRescanAsk, g_cuLogQ;  // v3.68 C YC368: the ask is 1 (an Options exit / load) or 2 (the Your Content row)
static int g_cuRowKeep;  // v3.68 C YC368: the row's value could not be saved in the ini: CuReadIni keeps it (until saved or set again)
static int g_cuScanOn = 1;  // v3.68 C YC368: [Custom] Enabled as the lists were last made (CuScan)
// v3.74 PACKS374 (staging/v374/PACKS374_SPEC.md + its Amendments): ONE active pack. [Content] Pack=<pack folder> (empty = Off,
// compared case ignored). While the key is MISSING (v3.74.0's first start, A2's soft cut) everything loads as in v3.73 and the
// active pack is the first pack on in the old order; once it exists only the active pack loads: the loose files directly in
// custom\ (layer 0: widescreen, fonts, textures) do not (g_cuLooseOff), the other packs are listed only.
// [Custom] Enabled and [Custom] Cheats are ignored (A5): custom content is always on; the rows are gone.
// v3.117.0 PACKS: several mods at once: [Content] Packs=a|b|c (packs_sim.h PkListChoice), the first one wins. The layers are the list in its order.
static char g_cuAsk[CU_PACKS_MAX][CU_NAME_MAX];  // what the ini or the row asks for, a mod whose folder is not there too (none while the keys are missing)
static int g_cuAskN;
static char g_cuOn[CU_PACKS_MAX][CU_NAME_MAX];   // the mods that are on now, first wins; after a scan the folders' own spelling: g_cuOn[k] = layer k + 1
static int g_cuOnN;
static char g_cuGone[CU_PACKS_MAX][CU_NAME_MAX];  // the asked mods without a folder at the last scan (one log line each)
static int g_cuGoneN, g_cuOlderSaid;
static char g_cuActive[CU_NAME_MAX];  // always g_cuOn[0] ("" = Off): the first mod's folder
static int g_cuPackKeySet;            // [Content] Packs or Pack exists in the ini (or the row wrote it): the new rule holds
static int g_cuLooseOff;              // the last scan left layer 0 (the loose files) out
static int g_cuLooseFound;            // the loose files found at the last scan (the log line)
static int g_cuActiveRow = 0;         // the row changed the list but could not write the ini: CuReadIni keeps it
static int g_cuStartSync;             // CuInit: PsPackSync at the first re-read
static CRITICAL_SECTION g_cuLock;                              // the lists (the game thread and the texture loaders)
static unsigned long long g_cuBytesBank, g_cuBytesWide;        // [Custom] MaxMB: bank replacements alive (+ reserved), live Wide Art
static CuLiveSet g_cuLive;   // v3.68 FIX1 (D1): the bank textures made from custom\ and alive; their bytes are in g_cuBytesBank
static CuAliveFn g_cuAlive;  // v3.68 FIX1: texpack.inc TpCuAlive (the game's own texture list), set when the hooks are in
static int g_cuOnAtStart = 1;  // v3.68 FIX1 (R8): [Custom] Enabled at the start (Off: the texture hooks were not installed)
static char g_cuNames[WART_MAX][24];                           // the stock manifest's names (CuInit; read only after)
static TpKey g_cuNameKeys[WART_MAX];
static int g_cuNameN;
static int g_tpInstalled;                                      // texpack.inc: the loader hooks are in place (TexPackInstall)

static void CuOnSet(char (*l)[CU_NAME_MAX], int n)  // v3.117.0 PACKS
{
    if (n) memmove(g_cuOn, l, (size_t)n * CU_NAME_MAX);
    g_cuOnN = n;
    strcpy_s(g_cuActive, sizeof g_cuActive, n ? g_cuOn[0] : "");
}
static int CuDumpOn(void) { return g_cuDump && g_cuEnabled; }
static void HsNotesReset(void);  // v3.70 P2: handshake.inc (the tools handshake: custom_report.txt, refined_session.ini)
static void HsNote(const char *kind, int layer, const char *key, const char *path, unsigned long long size, long long mtime, const char *result, const char *detail);
static void HsNoteOffPack(const char *name, const char *why);
static long long HsUnixOf(const FILETIME *ft);
static void HsScanDone(void);
static void HsMarkRefused(const char *path, unsigned long long size, long long mtime, const char *why);  // v3.70 MERGE (P2 follow-up 1)
static void HsNoteFile(const char *kind, int layer, const char *key, const char *path, const char *result, const char *detail);  // v3.70 MERGE: handshake.inc
static void PlcReload(const char *why);  // v3.105.0 PLACES: places.inc (the packs' place lists: read again with the layers)
static void SpotRescan(void);  // v4.1.0 SPOTS: spots.inc
static void FnCustomChanged(void);  // v3.68 C YC368: font.inc (the sheet in use chosen again after Your Content switched)

static const char *CuLayerLabel(int layer)  // "your own files" or the pack's name (for the log)
{
    if (layer <= 0 || layer >= g_cuLayerN) return "your own files";
    return g_cuLayer[layer].name;
}

static const char *CuStockName(TpKey key)  // the stock manifest's name of a key, "" = none
{
    int i;
    for (i = 0; i < g_cuNameN; ++i)
        if (g_cuNameKeys[i] == key) return g_cuNames[i];
    return "";
}

static char g_dirU[MAX_PATH];  // v3.72 UN372: the folder of this dll as UTF-8 (every custom\ path is UTF-8: u8path.inc); ends with a backslash
static const char *CuRel(const char *path)  // a path shown from the game folder when it is inside it
{
    const char *g = g_dirU[0] ? g_dirU : g_dir;  // v3.72 UN372
    const size_t n = strlen(g);
    return n && !_strnicmp(path, g, n) ? path + n : path;
}

// v3.68 FIX2 (CU368-PATH-001): every path here lives in a MAX_PATH (260) buffer and is opened with the ANSI calls. A path
// that does not fit is never built (sprintf_s would abort the game): CuJoin says no, the folder or file is skipped and
// logged ONCE (CuLongSkip) and the rest still loads. No long-path (\\?\) support in this version (README, custom limits).
static int CuJoin(char *out, size_t cap, const char *a, const char *b)  // out = a "\" b; 0 = does not fit (out empty)
{
    const size_t la = strlen(a), lb = strlen(b);
    if (la + 1 + lb >= cap) {
        if (cap) out[0] = 0;
        return 0;
    }
    memcpy(out, a, la);
    out[la] = '\\';
    memcpy(out + la + 1, b, lb + 1);
    return 1;
}
static char g_cuLongSeen[64][64];  // the last 63 characters of the names logged
static int g_cuLongN;
static void CuLongSkip(const char *name)  // one line per folder / file (the first 64; the rest are skipped without a line)
{
    int i;
    const size_t n = strlen(name);
    const char *key = n > 63 ? name + n - 63 : name;
    for (i = 0; i < g_cuLongN; ++i)
        if (!strcmp(g_cuLongSeen[i], key)) return;
    if (g_cuLongN >= 64) return;
    strcpy_s(g_cuLongSeen[g_cuLongN++], 64, key);
    Log("custom: %s: the path is longer than Windows' 260 characters: skipped; use a shorter pack or file name", name);
}
static void CuLongSkip2(const char *dir, const char *name)  // the folder (shown from the game folder) and the file in it
{
    char nm[2 * MAX_PATH];
    _snprintf_s(nm, sizeof nm, _TRUNCATE, "%s\\%s", CuRel(dir), name);
    CuLongSkip(nm);
}

// ---------------------------------------------------------------- settings
static void CuReadIni(void)
{
    {   // v3.72 UN372: this dll's folder as UTF-8 (the custom\ paths are built from it; the W APIs open them)
        WCHAR w[MAX_PATH];
        const DWORD wn = g_self ? GetModuleFileNameW(g_self, w, MAX_PATH) : 0;
        char *sl;
        g_dirU[0] = 0;
        if (wn && wn < MAX_PATH && U8FromW(w, -1, g_dirU, sizeof g_dirU) && (sl = strrchr(g_dirU, '\\')) != NULL) sl[1] = 0;
        else {
            g_dirU[0] = 0;
            strcpy_s(g_dirU, sizeof g_dirU, g_dir);
            U8Normalize(g_dirU, sizeof g_dirU);
        }
    }
    g_cuEnabled = !g_cuInitFailed;  // v3.74 PACKS374 (A5): [Custom] Enabled is ignored (left in the ini; the row is gone); v3.75 B3-03: off after a start-up fault
    if (!g_cuActiveRow) {  // v3.74 PACKS374: [Content] Pack ("\x01" = the key is missing); v3.117.0 PACKS: + Packs
        static char s_v[2][8192];
        const char *v[2] = { NULL, NULL };
        int i, how;
        if (!g_iniFallback) {
            GetPrivateProfileStringA("Content", "Packs", "\x01", s_v[0], sizeof s_v[0], g_iniPath);
            GetPrivateProfileStringA("Content", "Pack", "\x01", s_v[1], sizeof s_v[1], g_iniPath);
        }
        for (i = 0; i < 2 && !g_iniFallback; ++i) {
            if (s_v[i][0] == '\x01' && !s_v[i][1]) continue;
            U8Normalize(s_v[i], sizeof s_v[i]);
            v[i] = s_v[i];
        }
        g_cuAskN = PkListChoice(v[0], v[1], g_cuAsk, CU_PACKS_MAX, &how);
        g_cuPackKeySet = how != PK_LIST_NONE;
        CuOnSet(g_cuAsk, g_cuAskN);
        if (how == PK_LIST_OLDER && !g_cuOlderSaid)
            Log("custom: [Content] Pack=%s is not the first of Packs=%.300s: an older SH4 Refined or Content Manager wrote it last: only Pack counts%s", v[1], v[0],
                g_cuAskN ? "" : " (Off)");
        g_cuOlderSaid = how == PK_LIST_OLDER;
    }
    g_cuDump = g_iniFallback ? 0 : GetPrivateProfileIntA("Custom", "Dump", 0, g_iniPath) != 0;
    g_cuMaxMB = CuMaxMBClamp(g_iniFallback ? CU_MAXMB_DEF : GetPrivateProfileIntA("Custom", "MaxMB", CU_MAXMB_DEF, g_iniPath));
    g_cuSidesUnder = g_iniFallback ? 1 : GetPrivateProfileIntA("Custom", "StockSidesUnder", 1, g_iniPath) != 0;
    if (g_iniFallback) g_cuFolderIni[0] = 0;
    else GetPrivateProfileStringA("Custom", "Folder", "", g_cuFolderIni, sizeof g_cuFolderIni, g_iniPath);
    U8Normalize(g_cuFolderIni, sizeof g_cuFolderIni);  // v3.72 UN372: the ini's UTF-8 (or ACP) value as UTF-8
    if (!g_cuFolderIni[0]) strcpy_s(g_cuFolderIni, sizeof g_cuFolderIni, OWN_DIR "\\custom");
    if (g_cuFolderIni[1] == ':' || (g_cuFolderIni[0] == '\\' && g_cuFolderIni[1] == '\\'))
        strcpy_s(g_cuDir, sizeof g_cuDir, g_cuFolderIni);
    else if (strlen(g_dirU) + strlen(g_cuFolderIni) >= sizeof g_cuDir) {  // v3.68 FIX2 (CU368-PATH-001); v3.72 UN372: UTF-8 bytes
        g_cuDir[0] = 0;
        CuLongSkip(g_cuFolderIni);
    } else
        sprintf_s(g_cuDir, sizeof g_cuDir, "%s%s", g_dirU, g_cuFolderIni);  // g_dirU ends with a backslash
    {
        size_t n = strlen(g_cuDir);
        while (n && (g_cuDir[n - 1] == '\\' || g_cuDir[n - 1] == '/')) g_cuDir[--n] = 0;
    }
}

static void CuReadNames(void)  // the stock Wide Art manifest's names ("shiromemo.dds" = 5b12cc95feadefc9)
{
    char path[MAX_PATH], line[512];
    FILE *f = NULL;
    int fmt = -1;
    g_cuNameN = 0;
    sprintf_s(path, sizeof path, "%s\\manifest.tsv", g_wartDir);
    if (fopen_s(&f, path, "r") || !f) return;
    while (fgets(line, sizeof line, f) && g_cuNameN < WART_MAX) {
        WartInfo m;
        const char *r = WartParseLine(line, &m, &fmt);
        if (r) continue;
        strcpy_s(g_cuNames[g_cuNameN], sizeof g_cuNames[0], m.name);
        g_cuNameKeys[g_cuNameN++] = m.key;
    }
    fclose(f);
}

// A small text file read whole (load_order.txt, pack.txt): at most cap - 1 bytes; 1 = read.
// v3.72 UN372: opened by its UTF-8 path with CreateFileW; the text is UTF-8 (Content Manager writes UTF-8 without a BOM; a BOM is
// skipped by the parsers); a file that is not valid UTF-8 is taken as the ACP and turned into UTF-8 here (U8Normalize).
static int CuReadText(const char *path, char *out, DWORD cap)
{
    HANDLE f = U8CreateFile(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, OPEN_EXISTING, 0);
    DWORD got = 0;
    out[0] = 0;
    if (f == INVALID_HANDLE_VALUE) return 0;
    if (!ReadFile(f, out, cap - 1, &got, NULL)) got = 0;
    CloseHandle(f);
    out[got] = 0;
    if (got) U8Normalize(out, cap);  // v3.72 UN372
    return 1;
}

// v3.73 U2: a file read whole and RAW (no U8Normalize: every byte is kept), for load_order.txt's flip. Returns 1 = read (*len bytes,
// buf[*len] = 0); 0 = the file is not there (GetLastError says which); -1 = cap bytes or more (nothing kept); -2 = another failure
// (GetLastError is set for 0 and -2).
static int CuReadRaw(const char *path, char *buf, DWORD cap, DWORD *len)
{
    HANDLE f;
    DWORD size, got = 0, err;
    *len = 0;
    buf[0] = 0;
    f = U8CreateFile(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL);
    if (f == INVALID_HANDLE_VALUE) {
        err = GetLastError();
        SetLastError(err);
        return err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND ? 0 : -2;
    }
    size = GetFileSize(f, NULL);
    if (size == INVALID_FILE_SIZE) {
        err = GetLastError();
        CloseHandle(f);
        SetLastError(err ? err : ERROR_READ_FAULT);
        return -2;
    }
    if (size >= cap) {
        CloseHandle(f);
        return -1;
    }
    if (size && (!ReadFile(f, buf, size, &got, NULL) || got != size)) {
        err = GetLastError();
        CloseHandle(f);
        SetLastError(err ? err : ERROR_READ_FAULT);
        return -2;
    }
    CloseHandle(f);
    buf[size] = 0;
    *len = size;
    return 1;
}
// v3.115.0 X1: from cheats.inc (gone): a whole file into out, for places.inc and newthings.inc (their calls keep the name)
static int CheReadFile(const char *path, char *out, DWORD cap, DWORD *got)  // 1 = read, 0 = none, -1 = over the cap
{
    HANDLE f = U8CreateFile(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL);  // v3.72 UN372: a pack folder may be Cyrillic
    DWORD size, n = 0;
    *got = 0;
    if (f == INVALID_HANDLE_VALUE) return 0;
    size = GetFileSize(f, NULL);
    if (size == INVALID_FILE_SIZE || size > cap) {
        CloseHandle(f);
        return -1;
    }
    if (!ReadFile(f, out, size, &n, NULL)) n = 0;
    CloseHandle(f);
    *got = n;
    return 1;
}

// v3.73 U2: one pack's info: pack.ini (the [Pack] section; CuPackIniParse) when the file exists, else pack.txt as before.
static void CuReadPackInfo(const char *dir, char *text, CuPackInfo *info, CuPackExtra *x)
{
    char path[MAX_PATH];
    if (!CuJoin(path, sizeof path, dir, "pack.ini")) CuLongSkip2(dir, "pack.ini");
    else if (CuReadText(path, text, 65536)) {
        CuPackIniParse(text, info, x);
        return;
    }
    if (!CuJoin(path, sizeof path, dir, "pack.txt")) CuLongSkip2(dir, "pack.txt");
    else if (CuReadText(path, text, 4096)) CuPackTxtParse(text, info);
}

// ---------------------------------------------------------------- the scan (listings only)
static int CuListPush(CuList *l, const char *path, int layer, int rank, TpKey key, const WIN32_FIND_DATAW *fd)
{
    if (l->n == l->cap) {
        const int nc = l->cap ? l->cap * 2 : 64;
        CuFile *f = (CuFile *)realloc(l->f, nc * sizeof *f);
        CuEnt *e;
        if (!f) return 0;
        l->f = f;
        if ((e = (CuEnt *)realloc(l->e, nc * sizeof *e)) == NULL) return 0;
        l->e = e;
        l->cap = nc;
    }
    memset(&l->f[l->n], 0, sizeof l->f[0]);
    strcpy_s(l->f[l->n].path, MAX_PATH, path);
    l->f[l->n].layer = layer;
    l->f[l->n].size = fd->nFileSizeHigh ? 0xFFFFFFFFu : fd->nFileSizeLow;
    l->f[l->n].wt = fd->ftLastWriteTime;
    l->e[l->n].key = key, l->e[l->n].layer = layer, l->e[l->n].rank = rank, l->e[l->n].file = l->n;
    ++l->n;
    return 1;
}
static void CuListFree(CuList *l)
{
    free(l->f);
    free(l->e);
    memset(l, 0, sizeof *l);
}

// v3.72 UN372: the names are UTF-8 (made from FindFirstFileW's UTF-16: a Cyrillic folder is itself, never cp1251 or '?').
typedef struct { char name[MAX_PATH]; WIN32_FIND_DATAW fd; } CuDirEnt;
static int g_cuTempSkip;  // v3.72 UN372: Content Manager's leftovers (*.cmtmp, *.cmold, _cmtmp_*) skipped in this scan (one line at its end)
// The entries of dir matching pat (files or folders), sorted A..Z (case ignored; ASCII folded). Returns the count (*out: malloc'd).
// A name that is not valid UTF-16 or does not fit is skipped with a (bounded) line; a temp name is skipped without one.
static int CuDirList(const char *dir, const char *pat, int folders, CuDirEnt **out)
{
    char p[MAX_PATH];
    WCHAR wp[MAX_PATH];
    WIN32_FIND_DATAW fd;
    HANDLE h;
    CuDirEnt *v = NULL;
    int n = 0, cap = 0, i, j;
    *out = NULL;
    if (!CuJoin(p, sizeof p, dir, pat)) {  // v3.68 FIX2 (CU368-PATH-001)
        CuLongSkip(CuRel(dir));
        return 0;
    }
    if (!U8W(p, wp, MAX_PATH) || (h = FindFirstFileW(wp, &fd)) == INVALID_HANDLE_VALUE) return 0;
    do {
        const int isDir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        char nm[MAX_PATH];
        if (isDir != folders || !wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
        if (!U8FromW(fd.cFileName, -1, nm, sizeof nm)) {  // v3.72 UN372: never a fault, never a different name
            if (LogQuota(&g_cuLogQ, 60)) Log("custom: %s: a name that is too long or not valid Unicode is skipped", CuRel(dir));
            continue;
        }
        if (U8IsTempName(nm)) {  // v3.72 UN372: Content Manager's swap files and temp folder
            ++g_cuTempSkip;
            continue;
        }
        if (n == cap) {
            CuDirEnt *nv = (CuDirEnt *)realloc(v, (cap = cap ? cap * 2 : 32) * sizeof *v);
            if (!nv) break;
            v = nv;
        }
        strcpy_s(v[n].name, MAX_PATH, nm);
        v[n++].fd = fd;
    } while (FindNextFileW(h, &fd) && n < 65536);
    FindClose(h);
    for (i = 1; i < n; ++i)
        for (j = i; j > 0 && CuStrICmp(v[j - 1].name, v[j].name) > 0; --j) {
            CuDirEnt t = v[j];
            v[j] = v[j - 1];
            v[j - 1] = t;
        }
    *out = v;
    return n;
}

// One kind folder of one layer into l (.dds files named by key or by a stock name).
static void CuScanKind(CuList *l, int layer, int kind, int quiet)
{
    char dir[MAX_PATH], path[MAX_PATH], stem[MAX_PATH];
    CuDirEnt *v;
    int n, i;
    if (!CuJoin(dir, sizeof dir, g_cuLayer[layer].dir, kCuKindDir[kind])) {  // v3.68 FIX2 (CU368-PATH-001)
        CuLongSkip(CuRel(g_cuLayer[layer].dir));
        return;
    }
    n = CuDirList(dir, "*", 0, &v);
    for (i = 0; i < n; ++i) {
        TpKey key;
        const int r = CuKeyOfName(v[i].name, ".dds", &key, stem, sizeof stem);  // v3.72 UN372: UTF-8 names from the W scan ('?' cannot occur)
        if (!CuJoin(path, sizeof path, dir, v[i].name)) {  // v3.68 FIX2 (CU368-PATH-001): a file that cannot be opened by name
            ++g_cuRefusedScan;
            _snprintf_s(stem, sizeof stem, _TRUNCATE, "%s\\%s", dir, v[i].name);  // v3.70 P2
            HsNote(kCuKindDir[kind], layer, v[i].name, stem, 0, 0, "refused", "the path is longer than Windows' 260 characters");
            CuLongSkip2(dir, v[i].name);
            continue;
        }
        if (r < 0 || (r == 0 && !CuNameKey(g_cuNames, g_cuNameKeys, g_cuNameN, stem, &key))) {
            ++g_cuIgnored;
            HsNote(kCuKindDir[kind], layer, v[i].name, path, ((unsigned long long)v[i].fd.nFileSizeHigh << 32) | v[i].fd.nFileSizeLow,
                   HsUnixOf(&v[i].fd.ftLastWriteTime), "ignored", r < 0 ? "not a .dds file" :
                   "not named <16 hex digits of the key>[any text].dds or a stock name (shiromemo.dds)");  // v3.70 P2
            if (!quiet && LogQuota(&g_cuLogQ, 60))
                Log("custom: %s ignored: %s", CuRel(path), r < 0 ? "not a .dds file" :
                    "not named <16 hex digits of the key>[any text].dds or a stock name (shiromemo.dds)");
            continue;
        }
        if (v[i].fd.nFileSizeHigh || v[i].fd.nFileSizeLow > CU_FILE_BYTES) {
            ++g_cuRefusedScan;
            HsNote(kCuKindDir[kind], layer, (sprintf_s(stem, sizeof stem, "%016I64x", key), stem), path, ((unsigned long long)v[i].fd.nFileSizeHigh << 32) | v[i].fd.nFileSizeLow,
                   HsUnixOf(&v[i].fd.ftLastWriteTime), "refused", "over the 32 MB custom limit: the next layer is used");  // v3.70 P2
            if (!quiet && LogQuota(&g_cuLogQ, 60))
                Log("custom: %s not used: over the %u MB custom limit: the next layer is used", CuRel(path), CU_FILE_BYTES >> 20);
            continue;
        }
        CuListPush(l, path, layer, i, key, &v[i].fd);
    }
    free(v);
}

static int CuCountFonts(int layer)
{
    char dir[MAX_PATH];
    CuDirEnt *v;
    int n;
    if (!CuJoin(dir, sizeof dir, g_cuLayer[layer].dir, "fonts")) return 0;  // (CuScanKind logged the folder already)
    n = CuDirList(dir, "*.sh4font", 0, &v);
    {   // v3.70 P2: each font sheet in the report
        int i;
        for (i = 0; i < n; ++i) {
            char stem[MAX_PATH], full[MAX_PATH], *dot;
            strcpy_s(stem, sizeof stem, v[i].name);
            if ((dot = strrchr(stem, '.')) != NULL) *dot = 0;
            if (!CuJoin(full, sizeof full, dir, v[i].name)) continue;
            HsNote("fonts", layer, stem, full, ((unsigned long long)v[i].fd.nFileSizeHigh << 32) | v[i].fd.nFileSizeLow,
                   HsUnixOf(&v[i].fd.ftLastWriteTime), "used", "");
        }
    }
    free(v);
    return n;
}

// v3.74 PACKS374: the loose files directly in custom\ (the log line): the files in widescreen\, textures\ (top level) and fonts\.
// Listings only.
static int g_cuMigrLogged;
static int CuCountLoose(void)
{
    static const char *const kSub[3] = { "widescreen", "textures", "fonts" };
    char dir[MAX_PATH];
    int k, total = 0;
    for (k = 0; k < 3; ++k) {
        CuDirEnt *v = NULL;
        if (!CuJoin(dir, sizeof dir, g_cuDir, kSub[k])) continue;
        total += CuDirList(dir, "*", 0, &v);
        free(v);
    }
    return total;
}

// v3.115.0 X1: the page Custom Content > Cheats and the reader of cheats.ini are gone (the editor in the game does that work). A
// cheats\cheats.ini that still lies in custom\ or in a pack that loads is never opened: it is counted as an ignored file, listed so in
// custom_report.txt, and named in the log once a session. After every CuScan, before CuSummary.
#define CU_OLD_CHEATS "cheats.ini is not read any more since v3.115.0: use the editor in the game"
static char g_cuOldCheat[CU_LAYER_MAX][CU_NAME_MAX];  // the folders named so far ("" = the loose file)
static int g_cuOldCheatN;
static void CuOldCheats(void)
{
    int k, i;
    if (!g_cuEnabled) return;
    for (k = 0; k < g_cuLayerN; ++k) {
        char path[MAX_PATH];
        const char *const name = k ? g_cuLayer[k].name : "";
        DWORD a;
        if (!CuJoin(path, sizeof path, g_cuLayer[k].dir, "cheats\\cheats.ini")) continue;
        a = U8GetAttr(path);
        if (a == INVALID_FILE_ATTRIBUTES || (a & FILE_ATTRIBUTE_DIRECTORY)) continue;
        ++g_cuIgnored;
        HsNoteFile("cheats", k, "cheats.ini", path, "ignored", CU_OLD_CHEATS);
        for (i = 0; i < g_cuOldCheatN && CuStrICmp(g_cuOldCheat[i], name); ++i) {}
        if (i < g_cuOldCheatN || i >= CU_LAYER_MAX) continue;
        strcpy_s(g_cuOldCheat[g_cuOldCheatN++], CU_NAME_MAX, name);
        Log("custom: %s: " CU_OLD_CHEATS, CuRel(path));
    }
}

// v4.3.0 LANG: 1 = this folder of custom\ is a translation of our menus and nothing else: text\refined.txt is there, and no folder beside text\
// but off\ (Content Manager's put-away parts) and "_..." ones. It is chosen under Menu Words (words.inc), which needs no pack to be on. Since
// 4.3.0 the download brings seven of them: as mods they would stand in the Packs row's cycle (picking one there switches the player's own mod
// off and changes no language), and without [Content] Pack a new player would read "My Mods (7)".
static int CuWordsOnly(const char *name)
{
    char dir[MAX_PATH], sub[MAX_PATH], file[MAX_PATH];
    CuDirEnt *v = NULL;
    int n, i, text = 0, other = 0;
    DWORD a;
    if (name[0] == '_' || !U8NameOk(name) || CuKindOf(name) != CU_KIND_NONE) return 0;
    if (!CuJoin(dir, sizeof dir, g_cuDir, name) || !CuJoin(sub, sizeof sub, dir, "text") || !CuJoin(file, sizeof file, sub, "refined.txt")) return 0;
    a = U8GetAttr(file);
    if (a == INVALID_FILE_ATTRIBUTES || (a & FILE_ATTRIBUTE_DIRECTORY)) return 0;
    n = CuDirList(dir, "*", 1, &v);
    for (i = 0; i < n; ++i) {
        if (!CuStrICmp(v[i].name, "text")) text = 1;
        else if (v[i].name[0] != '_' && CuStrICmp(v[i].name, "off")) other = 1;
    }
    free(v);
    return text && !other;
}

// The layers (the folder, load_order.txt, the packs) and the file lists into out[2]. quiet: no per-file lines (a
// re-read logs only what changed). Returns the packs found.
static int CuScan(CuList out[2], int quiet)
{
    char path[MAX_PATH], *text;
    CuDirEnt *v = NULL;
    CuOrder *ord;
    char (*names)[CU_NAME_MAX];
    int n, i, k, *order, *why, nOrder, packs = 0, *inList;
    int *aux = NULL, *fileOff, *iniV, *st, *placed, *offerOf, fontsN[CU_LAYER_MAX];  // v3.73 U2: the pack table's per-folder facts
    CuPackTable *pt = &g_cuPackScan;                                      // v3.73 U2
    memset(out, 0, 2 * sizeof out[0]);
    memset(pt, 0, sizeof *pt);  // v3.73 U2
    memset(fontsN, 0, sizeof fontsN);
    HsNotesReset();  // v3.70 P2
    g_cuLayerN = 0;
    CuOnSet(NULL, 0);  // v3.117.0 PACKS: (made anew from the layers below)
    g_cuFonts = g_cuIgnored = g_cuRefusedScan = g_cuConflicts = 0;
    g_cuTempSkip = 0;  // v3.72 UN372
    if (!g_cuEnabled || U8GetAttr(g_cuDir) == INVALID_FILE_ATTRIBUTES) return 0;
    memset(&g_cuLayer[0], 0, sizeof g_cuLayer[0]);
    strcpy_s(g_cuLayer[0].dir, MAX_PATH, g_cuDir);
    g_cuLayerN = 1;
    ord = (CuOrder *)calloc(1, sizeof *ord);
    text = (char *)malloc(65536);
    n = CuDirList(g_cuDir, "*", 1, &v);
    for (i = k = 0; i < n; ++i)  // v4.3.0 LANG: the translations go out here, before the order and the 31 places; one that the player's own list names stays
        if (PkListAt(g_cuAsk, g_cuAskN, v[i].name) >= 0 || !CuWordsOnly(v[i].name)) v[k++] = v[i];
    if (k < n && !quiet) Log("custom: %d folder(s) hold only a menu translation: see Options > Interface > Menu Words (they are not in the Packs row)", n - k);
    n = k;
    names = (char(*)[CU_NAME_MAX])calloc(n ? n : 1, CU_NAME_MAX);
    order = (int *)calloc(n ? n : 1, sizeof *order);
    why = (int *)calloc(n ? n : 1, sizeof *why);
    aux = (int *)calloc(6 * (size_t)(n ? n : 1), sizeof *aux);  // v3.73 U2  // v3.74 PACKS374: + offerOf  // v3.117.0 PACKS: 6 (+ inList)
    if (!ord || !text || !names || !order || !why || !aux) {
        Log("custom: no memory for the scan: no custom content this time");
        g_cuLayerN = 0;
        goto done;
    }
    if (!CuJoin(path, sizeof path, g_cuDir, "load_order.txt")) CuLongSkip(CuRel(g_cuDir));  // v3.68 FIX2 (CU368-PATH-001)
    else if (CuReadText(path, text, 65536)) {
        const int bad = CuOrderParse(text, ord);
        if (!quiet) Log("custom: load_order.txt: %d line(s) used%s", ord->n, bad ? " (some lines too long or past 64: not used)" : "");
    }
    for (i = 0; i < n; ++i) {
        // v3.72 UN372 (was ST372's '?' rule): the names are UTF-8 from FindFirstFileW; a pack folder name is at most 64 UTF-8 bytes
        // (the manager writes 63; an old zip import 64): a longer one is not read, never cut into a different name
        if (!U8NameOk(v[i].name)) {
            strcpy_s(names[i], CU_NAME_MAX, "_");  // (an off name)
            if (!quiet) Log("custom: the folder \"%s\" is not read: its name is longer than %d bytes (UTF-8) or has characters a folder name cannot have", v[i].name, U8_NAME_BYTES);
            continue;
        }
        strcpy_s(names[i], CU_NAME_MAX, v[i].name);
    }
    // v3.73 U2: what load_order.txt itself says ("-Name") and what [CustomPacks] says, per folder, BEFORE the keys are applied
    fileOff = aux, iniV = aux + n, st = aux + 2 * n, placed = aux + 3 * n, offerOf = aux + 4 * n, inList = aux + 5 * n;
    for (i = 0; i < n; ++i) {
        int j;
        fileOff[i] = 0, iniV[i] = -1, placed[i] = -1;
        for (j = 0; j < ord->n; ++j)
            if (!CuStrICmp(ord->name[j], names[i])) {
                fileOff[i] = ord->off[j];
                break;
            }
    }
#if CU_PACK_SWITCH == CU_SWITCH_INI  // v3.73 U2: design (a): [CustomPacks] <folder>=0|1 in SH4Refined.ini (CONTRACT 3.3)
    if (!g_iniFallback) {
        char *sect = (char *)malloc(32768);
        char (*ikey)[CU_NAME_MAX] = (char(*)[CU_NAME_MAX])calloc(128, CU_NAME_MAX);
        int *ival = (int *)calloc(128, sizeof *ival), nk = 0;
        if (sect && ikey && ival) {
            const DWORD sl = GetPrivateProfileSectionA("CustomPacks", sect, 32768, g_iniPath);
            nk = CuPackKeysParse(sect, sl, ikey, ival, 128);
            for (i = 0; i < n; ++i)
                for (k = 0; k < nk; ++k)
                    if (!CuStrICmp(ikey[k], names[i])) {
                        iniV[i] = ival[k];
                        break;
                    }
            if (nk) {
                const int ign = CuOrderApplyKeys(ord, ikey, ival, nk);
                if (!quiet) Log("custom: [CustomPacks] in SH4Refined.ini: %d key(s) read%s", nk, ign ? " (some could not be used: load_order.txt names are full)" : "");
            }
        }
        free(sect), free(ikey), free(ival);
    }
#endif
    nOrder = CuOrderPacks(names, n, ord, order, CU_PACKS_MAX, why);
    // v3.74 PACKS374: the offered order (the Packs row), the layers (v3.117.0 PACKS: once a key exists the list's mods, in its order; was: one pack)
    for (i = 0; i < n; ++i) offerOf[i] = -1;
    for (k = 0; k < nOrder; ++k) offerOf[order[k]] = k;
    g_cuLooseOff = g_cuPackKeySet;
    g_cuLooseFound = CuCountLoose();
    if (!g_cuPackKeySet) {
        if (!quiet || !g_cuMigrLogged)
            Log("custom: [Content] Pack is not in SH4Refined.ini (the first start of v3.74.0): %d pack(s) on in the old load order, the first is %s%s%s; "
                "%d loose file(s) directly in custom\\ still load as before until a pack is chosen in Options > Gameplay > Custom Content",
                nOrder, nOrder ? "\"" : "", nOrder ? names[order[0]] : "none", nOrder ? "\"" : "", g_cuLooseFound);
        g_cuMigrLogged = 1;
    } else {
        const char **cand = (const char **)calloc(n ? n : 1, sizeof *cand);
        unsigned char gone[CU_PACKS_MAX];
        char (*was)[CU_NAME_MAX] = (char(*)[CU_NAME_MAX])malloc(sizeof g_cuGone);
        const int wasN = was ? g_cuGoneN : 0;
        memset(gone, 0, sizeof gone);
        if (was) memcpy(was, g_cuGone, sizeof g_cuGone);
        for (i = 0; i < n && cand; ++i) cand[i] = why[i] == CU_PACK_KIND || why[i] == CU_PACK_UNDERSCORE ? NULL : names[i];
        nOrder = cand ? PkListPlace(g_cuAsk, g_cuAskN, cand, n, order, gone) : 0;  // (a hidden "-Name" or a 32nd+ mod loads too)
        for (k = 0; k < nOrder; ++k) inList[order[k]] = 1, why[order[k]] = CU_PACK_USED;
        for (g_cuGoneN = k = 0; k < g_cuAskN; ++k) {
            if (!gone[k]) continue;
            if (!quiet || PkListAt(was, wasN, g_cuAsk[k]) < 0)
                Log("custom: [Content] %s: no such pack folder in custom\\: \"%s\" is passed over%s", g_cuAskN > 1 ? "Packs" : "Pack", g_cuAsk[k],
                    nOrder ? "" : " (nothing custom loads)");
            strcpy_s(g_cuGone[g_cuGoneN++], CU_NAME_MAX, g_cuAsk[k]);
        }
        free((void *)cand), free(was);
        if (!quiet && g_cuLooseFound)
            Log("custom: %d loose file(s) directly in custom\\ (widescreen, textures, fonts) are not loaded: only the packs in use load (v3.74.0)", g_cuLooseFound);
    }
    for (i = 0; i < n; ++i) {  // v3.73 U2: the state of every pack folder (a kind folder has none), then made to agree with what was placed
        st[i] = CuPackState(why[i] == CU_PACK_UNDERSCORE, why[i] == CU_PACK_TOOMANY, fileOff[i], iniV[i]);
        if (why[i] == CU_PACK_OFF && (st[i] == CU_PS_ON || st[i] == CU_PS_ON_INI)) st[i] = CU_PS_OFF_ORDER;
        else if (why[i] == CU_PACK_USED && (st[i] == CU_PS_OFF_ORDER || st[i] == CU_PS_OFF_INI)) st[i] = fileOff[i] ? CU_PS_ON_INI : CU_PS_ON;
        if (inList[i]) st[i] = CU_PS_ON;  // v3.117.0 PACKS: whatever load_order.txt says
    }
    for (i = 0; i < n; ++i)
        if (!quiet && (why[i] == CU_PACK_OFF || why[i] == CU_PACK_TOOMANY || (why[i] == CU_PACK_UNDERSCORE && names[i][1])))
            Log("custom: the pack \"%s\" is off (%s)", names[i], why[i] == CU_PACK_OFF ? (st[i] == CU_PS_OFF_INI ? "[CustomPacks] in SH4Refined.ini" : "\"-\" in load_order.txt")
                : why[i] == CU_PACK_TOOMANY ? "more than 31 packs" : "its name starts with \"_\"");
    for (i = 0; i < n; ++i)  // v3.73 U2: on by [CustomPacks] although load_order.txt has "-": a log line only
        if (!quiet && st[i] == CU_PS_ON_INI) Log("custom: the pack \"%s\" is on ([CustomPacks] in SH4Refined.ini; load_order.txt has \"-\" for it)", names[i]);
    for (i = 0; i < n; ++i)  // v3.70 P2: the files of packs that are off are listed as off (the report misses nothing on disk)
        if (names[i][1] && (why[i] == CU_PACK_OFF || why[i] == CU_PACK_TOOMANY || why[i] == CU_PACK_UNDERSCORE))
            HsNoteOffPack(names[i], why[i] == CU_PACK_OFF ? (st[i] == CU_PS_OFF_INI ? "off (ini)" : "\"-\" in load_order.txt")  // v3.73 U2: (a)'s reason words
                                  : why[i] == CU_PACK_TOOMANY ? "more than 31 packs" : "its name starts with \"_\"");
    for (k = 0; k < nOrder; ++k) {
        CuLayer *L = &g_cuLayer[g_cuLayerN];
        memset(L, 0, sizeof *L);
        strcpy_s(L->name, CU_NAME_MAX, names[order[k]]);
        if (!CuJoin(L->dir, MAX_PATH, g_cuDir, names[order[k]])) {  // v3.68 FIX2 (CU368-PATH-001): the pack is skipped
            CuLongSkip2(g_cuDir, names[order[k]]);
            placed[order[k]] = -2;  // v3.73 U2: not placed, not listed
            continue;
        }
        placed[order[k]] = g_cuLayerN;  // v3.73 U2: its layer
        ++g_cuLayerN;
        {   // v3.73 U2: pack.ini when it exists, else pack.txt (was: pack.txt only); the row of the table, placed packs in layer order
            CuPackRow *R = &pt->r[pt->n++];
            memset(R, 0, sizeof *R);
            CuReadPackInfo(L->dir, text, &L->info, &R->x);
            strcpy_s(R->folder, CU_NAME_MAX, names[order[k]]);
            R->info = L->info;
            R->state = st[order[k]], R->layer = g_cuLayerN - 1, R->orderOff = fileOff[order[k]];
            R->offer = offerOf[order[k]];  // v3.74 PACKS374
        }
        ++packs;
    }
    for (k = 1; k < g_cuLayerN; ++k) strcpy_s(g_cuOn[k - 1], CU_NAME_MAX, g_cuLayer[k].name);  // v3.117.0 PACKS: the mods that are on
    CuOnSet(g_cuOn, g_cuLayerN - 1);
    if (g_cuPackKeySet && !quiet) {
        char all[1200];
        all[0] = 0;
        for (k = 0; k < g_cuOnN; ++k) {
            const size_t at = strlen(all);
            _snprintf_s(all + at, sizeof all - at, _TRUNCATE, "%s\"%s\"", k ? ", " : "", g_cuOn[k]);
        }
        if (g_cuOnN > 1) Log("custom: %d mods in use, the first one wins: %s", g_cuOnN, all);
        else Log("custom: the pack in use: %s", g_cuOnN ? all : "none (Packs Off)");
    }
    for (i = 0; i < n; ++i) {  // v3.73 U2: the other folders (off), A..Z; not the kind folders, not the names refused by U8NameOk
        CuPackRow *R;
        char dir[MAX_PATH];
        if (placed[i] != -1 || why[i] == CU_PACK_KIND || !U8NameOk(v[i].name)) continue;
        if (pt->n >= CU_PACKROW_MAX) {
            ++pt->dropped;
            continue;
        }
        R = &pt->r[pt->n++];
        memset(R, 0, sizeof *R);
        strcpy_s(R->folder, CU_NAME_MAX, names[i]);
        R->state = st[i], R->layer = -1, R->orderOff = fileOff[i];
        R->offer = offerOf[i];  // v3.74 PACKS374
        if (CuJoin(dir, sizeof dir, g_cuDir, names[i])) CuReadPackInfo(dir, text, &R->info, &R->x);
        else CuLongSkip2(g_cuDir, names[i]);
    }
    if (pt->dropped) Log("custom: %d pack folder(s) past %d are not listed in Options", pt->dropped, CU_PACKROW_MAX);
    for (k = g_cuLooseOff ? 1 : 0; k < g_cuLayerN; ++k) {  // v3.74 PACKS374: layer 0 (the loose files) only under the soft cut
        CuScanKind(&out[CU_KIND_WIDE], k, CU_KIND_WIDE, quiet);
        CuScanKind(&out[CU_KIND_TEX], k, CU_KIND_TEX, quiet);
        g_cuFonts += (fontsN[k] = CuCountFonts(k));
    }
    for (k = 0; k < 2; ++k) {  // the lookup order; one line per conflict and per two files of one key in one layer
        CuList *l = &out[k];
        int count, same, layers;
        CuResolveSort(l->e, l->n);
        for (i = 0; i < l->n; i = CuRunInfo(l->e, l->n, i, &count, &same, &layers)) {
            const CuEnt *e = &l->e[i];
            CuRunInfo(l->e, l->n, i, &count, &same, &layers);
            if (layers > 1) ++g_cuConflicts;
            if (quiet || (layers < 2 && !same) || !LogQuota(&g_cuLogQ, 60)) continue;
            {
                const char *nm = CuStockName(e->key);
                int j = i + 1;
                while (j < i + count && l->e[j].layer == e->layer) ++j;  // the next layer that has it
                if (layers > 1)
                    Log("custom: %s %s%s%016I64x%s: \"%s\" used; also in \"%s\"%s", k == CU_KIND_WIDE ? "Wide Art" : "texture", nm,
                        *nm ? " (" : "", e->key, *nm ? ")" : "", CuLayerLabel(e->layer), CuLayerLabel(l->e[j < i + count ? j : i].layer),
                        g_cuLooseOff ? " (the order of [Content] Packs)" : ord->n ? " (your own files, then load_order.txt, then A..Z)" : " (your own files, then A..Z)");
                if (same)
                    Log("custom: %s %016I64x: two files in one folder: %s is used (the first A..Z), the other one is a fallback",
                        k == CU_KIND_WIDE ? "Wide Art" : "texture", e->key, CuRel(l->f[e->file].path));
            }
        }
    }
    {   // v3.73 U2: the placed packs' file and conflict counts (CuLayerCounts needs the sorted lists: above)
        int lf[CU_LAYER_MAX], lc[CU_LAYER_MAX];
        memset(lf, 0, sizeof lf), memset(lc, 0, sizeof lc);
        for (k = 0; k < 2; ++k) CuLayerCounts(out[k].e, out[k].n, g_cuLayerN, lf, lc);
        for (i = 0; i < pt->n; ++i) {
            const int L = pt->r[i].layer;
            if (L > 0 && L < g_cuLayerN) pt->r[i].files = lf[L] + fontsN[L], pt->r[i].conflicts = lc[L];
        }
    }
done:
    if (g_cuTempSkip && !quiet) Log("custom: %d leftover temp name(s) of Content Manager (*.cmtmp, *.cmold, _cmtmp_*) skipped", g_cuTempSkip);  // v3.72 UN372
    free(v), free(names), free(order), free(why), free(ord), free(text), free(aux);  // v3.73 U2: + aux
    return packs;
}

static void CuSummary(const char *when)
{
    char packs[512];
    int i, wk = 0, tk = 0, count, same, layers;
    packs[0] = 0;
    if (!g_cuEnabled) {
        Log("custom: custom content off ([Custom] Enabled=0)%s", when);
        return;
    }
    if (!g_cuLayerN) {
        Log("custom: %s is missing: nothing to load (your own content goes there: SH4Refined\\data\\custom_example\\README.txt)%s",
            CuRel(g_cuDir), when);
        return;
    }
    for (i = 1; i < g_cuLayerN; ++i) {
        const CuPackInfo *p = &g_cuLayer[i].info;
        char one[160];
        sprintf_s(one, sizeof one, "%s%s%s%s%s", g_cuLayer[i].name, p->version[0] ? " " : "", p->version, p->author[0] ? " by " : "",
                  p->author);
        if (strlen(packs) + strlen(one) + 3 < sizeof packs) {
            if (packs[0]) strcat_s(packs, sizeof packs, "; ");
            strcat_s(packs, sizeof packs, one);
        }
    }
    for (i = 0; i < g_cuList[0].n; i = CuRunInfo(g_cuList[0].e, g_cuList[0].n, i, &count, &same, &layers)) ++wk;
    for (i = 0; i < g_cuList[1].n; i = CuRunInfo(g_cuList[1].e, g_cuList[1].n, i, &count, &same, &layers)) ++tk;
    Log("custom: %s\\: %d pack(s)%s%s%s%s: %d Wide Art key(s) (%d file(s)), %d texture key(s) (%d file(s)), %d font "
        "sheet(s); %d file(s) ignored, %d refused (above); %d conflict(s)%s; limits: %u MB a file, Wide Art 1x / 2x, [Custom] MaxMB "
        "%d; dump %s%s", CuRel(g_cuDir), g_cuLayerN - 1, packs[0] ? " (" : "", packs, packs[0] ? ")" : "", g_cuLooseOff ? "" : " + your own files", wk, g_cuList[0].n, tk,
        g_cuList[1].n, g_cuFonts, g_cuIgnored, g_cuRefusedScan, g_cuConflicts, g_cuConflicts ? " (above)" : "", CU_FILE_BYTES >> 20,
        g_cuMaxMB, g_cuDump ? "ON ([Custom] Dump=1: SH4Refined\\logs\\custom_dump\\)"  /* v3.76 L2 */ : "off", when);
    for (i = 1; i < g_cuLayerN; ++i)
        if (g_cuLayer[i].info.desc[0] || g_cuLayer[i].info.url[0])
            LogV("custom: pack \"%s\": %s%s%s", g_cuLayer[i].name, g_cuLayer[i].info.desc, g_cuLayer[i].info.url[0] ? " -- " : "",
                 g_cuLayer[i].info.url);
}

// 1 = the texture loader hooks are wanted for custom content (DllMain, before TexPackInstall)
static int CuTexHooksWanted(void) { return g_cuEnabled && (g_cuList[CU_KIND_TEX].n || g_cuList[CU_KIND_WIDE].n); }

static void CuInit(void)  // DllMain (Init), after ReadIni (MwReadIni sets the Wide Art folder), before TexPackInstall
{
    InitializeCriticalSection(&g_cuLock);
    CuReadIni();
    CuReadNames();
    CuScan(g_cuList, 0);
    memcpy(&g_cuPacks, &g_cuPackScan, sizeof g_cuPacks);  // v3.73 U2 (no thread but this one yet)
    g_cuScanOn = g_cuOnAtStart = g_cuEnabled;  // v3.68 C YC368; v3.68 FIX1 (R8): + at the start
    g_cuTexAtStart = g_cuList[CU_KIND_TEX].n + g_cuList[CU_KIND_WIDE].n;
    g_cuInitDone = 1;
    CuOldCheats();  // v3.115.0 X1
    CuSummary("");
#ifdef V373_IFACE_H  // v3.73 U2: (the slots are not bound yet: this only writes the log line of a table past 15 packs)
    PkRebindShown();
#endif
    g_cuStartSync = 1;  // v3.74 PACKS374 (A1): the packs' settings against presets_undo.ini at the first re-read (a frame end)
    InterlockedExchange(&g_cuRescanAsk, 1);
    HsScanDone();  // v3.70 P2: custom_report.txt + refined_session.ini
}
// v3.75 B3-03: CuInitGuarded's __except (DllMain, nothing else runs yet): a fault after g_cuInitDone = 1 (CuOldCheats, CuSummary,
// HsScanDone) left the re-read asked, and the first frame end (or Options exit) ran CuRescanNow unguarded on the game thread with
// CuReadIni switching custom content back on. Latched now: off for the session, the pending re-read cancelled, none asked or run
// again (CuRereadAsk, CuRescanNow, CuSetEnabled check the latch).
static void CuInitFailLatch(void)
{
    g_cuInitFailed = 1;
    g_cuEnabled = 0;  // (the lists may be half made: nothing reads them with it off)
    g_cuTexAtStart = 0;
    InterlockedExchange(&g_cuRescanAsk, 0);
}

// ---------------------------------------------------------------- lookups (the game thread; the texture loaders under the lock)
// The k-th file of key in kind's list (the lookup order), NULL = none. Caller holds g_cuLock or is the game thread.
static CuFile *CuCand(int kind, TpKey key, int k)
{
    const CuList *l = &g_cuList[kind];
    const int i = l->n && g_cuEnabled ? CuFind(l->e, l->n, key) : -1;  // v3.68 C YC368: Off = no custom file, at once
    if (i < 0 || k < 0 || i + k >= l->n || l->e[i + k].key != key) return NULL;  // v3.68 FIX1 (CU368-003): the whole run (was 8)
    return &l->f[l->e[i + k].file];
}
static int CuHasKey(int kind, TpKey key)
{
    int r;
    if (!g_cuInitDone || !g_cuEnabled) return 0;  // v3.68 C YC368: Off = no custom file, at once
    EnterCriticalSection(&g_cuLock);
    r = g_cuList[kind].n && CuFind(g_cuList[kind].e, g_cuList[kind].n, key) >= 0;
    LeaveCriticalSection(&g_cuLock);
    return r;
}
static int CuLayerOf(int kind, TpKey key, int k)  // the layer of the k-th file of key, -1 = none
{
    const CuFile *f = CuCand(kind, key, k);
    return f ? f->layer : -1;
}
// A fingerprint of a key's Wide Art files (path, size, time, layer): a re-read releases the key when it changes
// (custom_sim.h CuKeySig / CuFileSig, the same sum as the test's).
static unsigned CuWideSig(TpKey key)
{
    unsigned h = CU_SIG_BASE;
    int k;
    const CuFile *f;
    for (k = 0; (f = CuCand(CU_KIND_WIDE, key, k)) != NULL; ++k)
        h = CuSigAdd(CuSigAdd(h, (unsigned)f->layer), CuFileSig(f->path, f->size, f->wt.dwLowDateTime, f->wt.dwHighDateTime));
    return h;
}

// Once per file and use: why it is not used for that use (it falls through to the next layer). v3.68 FIX1 (D2): bits =
// CU_BAD_WIDE (the wide picture), CU_BAD_BANK (the 4:3 crop / the bank texture) or CU_BAD_FILE (the file itself: both).
static void CuRefuse(CuFile *f, unsigned bits, const char *what, TpKey key, const char *why)
{
    if (!f || !CuBadAdds(f->bad, bits)) return;
    f->bad |= (BYTE)bits;
    HsMarkRefused(f->path, f->size, HsUnixOf(&f->wt), why);  // v3.70 MERGE (P2 follow-up 1): the next report says refused: <why>
    if (LogQuota(&g_cuLogQ, 60))
        Log("custom: %s %s (%016I64x) not used: %s: the next layer is used", what, CuRel(f->path), key, why);
}
// v3.68 FIX1 (D2): a transient refusal (budget, memory, CreateTexture, a read): not marked; the next layer is used this
// time and the file is tried again at the next load. Logged once per file and use.
static void CuSoft(CuFile *f, unsigned use, const char *what, TpKey key, const char *why)
{
    if (!f || (f->soft & use) == use) return;
    f->soft |= (BYTE)use;
    if (LogQuota(&g_cuLogQ, 60))
        Log("custom: %s %s (%016I64x) not used this time: %s: the next layer is used (tried again at its next load)", what,
            CuRel(f->path), key, why);
}

// v3.68 FIX1 (D1): the bank textures the game has released leave the count (under g_cuLock). Returns the bytes freed.
static unsigned long long CuBankSweepLocked(void)
{
    const unsigned long long gone = g_cuLive.n ? CuLiveSweep(&g_cuLive, g_cuAlive) : 0;
    g_cuBytesBank = g_cuBytesBank > gone ? g_cuBytesBank - gone : 0;
    return gone;
}
static void CuBankSweep(void)  // frame end (wideart.inc WartFrameEnd), the re-read
{
    if (!g_cuInitDone || !g_cuLive.n || !g_cuAlive) return;
    EnterCriticalSection(&g_cuLock);
    CuBankSweepLocked();
    LeaveCriticalSection(&g_cuLock);
}

// [Custom] MaxMB: 1 = bytes taken (wide: a live Wide Art texture; else a bank replacement being made: CuBankLive tracks
// it, CuBudgetGive(.., 0) undoes it). The caller logs a refusal. v3.68 FIX2 (CU368-CAP-001): a bank texture is also
// refused (g_cuNoRoom, a soft refusal: asked again at the next load) while the live set cannot grow. v3.68 FIX1 (D1): when the bytes do not fit, the bank
// textures the game has released are dropped first and the bytes asked again.
static int g_cuNoRoom;  // v3.68 FIX2: the last CuBudgetTake refused a bank texture for want of memory to track it (for the log line)
static int CuBudgetTake(unsigned long long bytes, int wide)
{
    int ok;
    EnterCriticalSection(&g_cuLock);
    g_cuNoRoom = 0;
    if (!wide && !CuLiveRoom(&g_cuLive)) {  // v3.68 FIX2 (CU368-CAP-001): a texture the set could not track is not made
        g_cuNoRoom = 1;
        LeaveCriticalSection(&g_cuLock);
        return 0;
    }
    ok = CuBudgetOk(g_cuBytesBank + g_cuBytesWide, bytes, g_cuMaxMB);
    if (!ok && CuBankSweepLocked()) ok = CuBudgetOk(g_cuBytesBank + g_cuBytesWide, bytes, g_cuMaxMB);
    if (ok) {
        if (wide) g_cuBytesWide += bytes;
        else g_cuBytesBank += bytes;
    }
    LeaveCriticalSection(&g_cuLock);
    return ok;
}
static double CuBudgetUsedMB(void) { return (double)(g_cuBytesBank + g_cuBytesWide) / 1048576.0; }
static void CuBudgetGive(unsigned long long bytes, int wide)  // v3.68 FIX1 (CU368-002): + bank (a reservation undone)
{
    unsigned long long *c = wide ? &g_cuBytesWide : &g_cuBytesBank;
    EnterCriticalSection(&g_cuLock);
    *c = *c > bytes ? *c - bytes : 0;
    LeaveCriticalSection(&g_cuLock);
}
// v3.68 FIX1 (D1): the bank texture made with a reservation of bytes (texpack.inc TpCustomCreate): tracked while alive. An
// older entry at its address is gone (its bytes back); with no memory to track it, its bytes are given back (not counted).
static void CuBankLive(void *tex, void **pp, unsigned map, unsigned w, unsigned h, unsigned long long bytes)
{
    CuLiveTex t;
    unsigned long long gone = 0;
    int tracked;
    t.tex = tex, t.pp = pp, t.map = map, t.w = w, t.h = h, t.bytes = bytes;
    EnterCriticalSection(&g_cuLock);
    tracked = CuLiveAdd(&g_cuLive, &t, &gone);  // v3.68 FIX2 (CU368-CAP-001): untracked (CuBudgetTake asked for room first, so only
    // a race can get here): the texture is alive, its bytes STAY counted (never given back) and the next bank texture is
    // refused until the set can grow again
    g_cuBytesBank = g_cuBytesBank > gone ? g_cuBytesBank - gone : 0;
    LeaveCriticalSection(&g_cuLock);
    if (!tracked) Log("custom: no memory to track a custom texture: its %.1f MB stay counted against [Custom] MaxMB", (double)bytes / 1048576.0);
}
// v3.68 FIX1 (D1): a texture made at address tex (by the game or Refined, texpack.inc TexCreate): a tracked one there was
// released before (its bytes back).
static void CuBankForget(const void *tex)
{
    unsigned long long gone;
    if (!g_cuLive.n || !tex) return;
    EnterCriticalSection(&g_cuLock);
    gone = CuLiveForget(&g_cuLive, tex);
    g_cuBytesBank = g_cuBytesBank > gone ? g_cuBytesBank - gone : 0;
    LeaveCriticalSection(&g_cuLock);
}

// ---------------------------------------------------------------- Route C: bank textures replaced (custom or [Textures] Pack)
// A picture whose bank texture was replaced (its 4:3 picture is the user's) is drawn by Wide Art with the stock sides
// and then by the game once more on top (wideart.inc). The table holds (texture, key) of the replacements made; a stale
// entry can only name a texture of the same key (the same picture).
#define CU_REPL_N 1024  // v3.68 FIX2 (CU368-ROUTEC-001): was 128, a ring
static struct { void *tex; TpKey key; void **pp; unsigned map; int own; } g_cuRepl[CU_REPL_N];  // pp / map: the live check (texpack.inc TpCuAlive)
static unsigned g_cuReplNext;
static int g_cuReplFullLogged;
// A slot for a new texture: a free one, else one whose texture the game has released (g_cuAlive: the same check as the
// live-set sweep; an entry with no slot pointer counts as alive), else (every slot alive) the oldest in the ring, logged once.
static void CuNoteReplaced(void *tex, TpKey key, void **pp, unsigned map)  // texpack.inc (own lock)
{
    int i, j, freeSlot = -1, logIt = 0;
    if (!tex || !g_cuInitDone) return;
    EnterCriticalSection(&g_cuLock);
    for (i = 0; i < CU_REPL_N && g_cuRepl[i].tex != tex; ++i)
        if (!g_cuRepl[i].tex && freeSlot < 0) freeSlot = i;
    if (i == CU_REPL_N) {
        if (freeSlot >= 0) i = freeSlot;
        else {
            if (g_cuAlive)
                for (j = 0; j < CU_REPL_N && i == CU_REPL_N; ++j) {
                    const int k = (int)((g_cuReplNext + (unsigned)j) % CU_REPL_N);
                    CuLiveTex t;
                    if (!g_cuRepl[k].pp) continue;
                    memset(&t, 0, sizeof t);
                    t.tex = g_cuRepl[k].tex, t.pp = g_cuRepl[k].pp, t.map = g_cuRepl[k].map;
                    if (!g_cuAlive(&t)) i = k;
                }
            if (i == CU_REPL_N) {
                i = (int)(g_cuReplNext++ % CU_REPL_N);
                logIt = !g_cuReplFullLogged++;
            }
        }
    }
    g_cuRepl[i].tex = tex, g_cuRepl[i].key = key, g_cuRepl[i].pp = pp, g_cuRepl[i].map = map, g_cuRepl[i].own = 0;
    LeaveCriticalSection(&g_cuLock);
    if (logIt)
        Log("custom: %d replaced textures are alive at once: the oldest lose their stock sides under them (Route C) from now", CU_REPL_N);
}
// v3.68 FIX3 (CU368-ROUTEC-002): a texture was created at this address: the one that lived there was released, so its Route C
// entry goes (texpack.inc TexCreate, for every creation; a stale entry would look alive when the game reuses address and slot).
static void CuReplForget(const void *tex)
{
    int i;
    if (!tex || !g_cuInitDone) return;
    EnterCriticalSection(&g_cuLock);
    for (i = 0; i < CU_REPL_N; ++i)
        if (g_cuRepl[i].tex == tex) memset(&g_cuRepl[i], 0, sizeof g_cuRepl[i]);
    LeaveCriticalSection(&g_cuLock);
}
// v3.103.0 TITLE: a picture of the player's own ([Custom]), not one of a texture pack (those keep the layout of the game's picture)
static void CuNoteOwn(const void *tex)          // texpack.inc TpCustomCreate, after CuNoteReplaced
{
    int i;
    if (!tex || !g_cuInitDone) return;
    EnterCriticalSection(&g_cuLock);
    for (i = 0; i < CU_REPL_N; ++i) if (g_cuRepl[i].tex == tex) g_cuRepl[i].own = 1;
    LeaveCriticalSection(&g_cuLock);
}
static int CuOwnTex(const void *tex)
{
    int i, r = 0;
    if (!tex || !g_cuInitDone) return 0;
    EnterCriticalSection(&g_cuLock);
    for (i = 0; i < CU_REPL_N && !r; ++i) r = g_cuRepl[i].tex == tex && g_cuRepl[i].own;
    LeaveCriticalSection(&g_cuLock);
    return r;
}
static int CuReplacedTex(const void *tex, TpKey key)
{
    int i, r = 0;
    if (!tex || !g_cuInitDone) return 0;
    EnterCriticalSection(&g_cuLock);
    for (i = 0; i < CU_REPL_N && !r; ++i) r = g_cuRepl[i].tex == tex && g_cuRepl[i].key == key;
    LeaveCriticalSection(&g_cuLock);
    return r;
}

// ---------------------------------------------------------------- the re-read (Options exit)
static void CuRereadAsk(void)  // SetResIndex (game thread): every Options exit after the start
{
    if (g_cuInitDone && !g_cuInitFailed) InterlockedCompareExchange(&g_cuRescanAsk, 1, 0);  // v3.68 C YC368: a row's ask (2) is kept; v3.75 B3-03: none after a start-up fault
}

static void WartCuSync(int quiet);  // wideart.inc's part (below)
// WartFrameEnd (game thread), no Wide Art read in flight: the listings again; the lists swapped under the lock.
static void CuRescanNow(void)
{
    CuList fresh[2], old[2];
    const int texBefore = g_cuList[CU_KIND_TEX].n + g_cuList[CU_KIND_WIDE].n;
    const int byRow = InterlockedExchange(&g_cuRescanAsk, 0) == 2;  // v3.68 C YC368
    const int wasOn = g_cuScanOn;  // v3.68 C YC368: the state the lists were made with (the row may have switched since)
    char when[96];
    if (g_cuInitFailed) return;  // v3.75 B3-03: off for the session after a start-up fault (the ask, from any row, is taken above)
    CuReadIni();
    CuScan(fresh, 1);
    EnterCriticalSection(&g_cuLock);
    memcpy(old, g_cuList, sizeof old);
    memcpy(g_cuList, fresh, sizeof fresh);
    memcpy(&g_cuPacks, &g_cuPackScan, sizeof g_cuPacks);  // v3.73 U2: the pack table swapped with the lists
    CuBankSweepLocked();  // v3.68 FIX1 (CU368-001 / D1): the textures still alive stay counted (was: the count zeroed)
    LeaveCriticalSection(&g_cuLock);
    CuListFree(&old[0]);
    CuListFree(&old[1]);
    g_cuScanOn = g_cuEnabled;  // v3.68 C YC368
    WartCuSync(0);
    sprintf_s(when, sizeof when, " (re-read %s%s)", byRow ? "for Gameplay > Custom Content" : "at the Options exit",  // v3.68 C YC368: + the row
              wasOn != g_cuEnabled ? ": [Custom] Enabled changed" : "");
    CuOldCheats();  // v3.115.0 X1
    CuSummary(when);
    HsScanDone();  // v3.70 P2
#if defined V373_IFACE_H || defined PLC_TEST  // v3.105.0 PLACES (a frame end only, never CuInit: DllMain reads no exe file)
    PlcReload(g_cuStartSync ? "the start" : byRow ? "the pack was changed" : "an Options exit");
#endif
#ifdef NEWTHINGS_FWD_H  // v3.113.0
    NtReload(g_cuStartSync ? "the start" : byRow ? "the pack was changed" : "an Options exit");
#endif
#ifdef V373_IFACE_H  // v3.73 U2 (custom_scan_test.c includes custom.inc without the interface)
    if (g_cuStartSync) {  // v3.74 PACKS374 (A1): once, at the first frame end after the start
        g_cuStartSync = 0;
        PsPackSync("the start");
    }
    PkRebindShown();  // the bound pack rows' value / grey / line by key (packrows.inc)
    SpotRescan();  // v4.1.0 SPOTS: the packs' painted spots (spots.inc)
    WdRescan();  // v3.95.0 LOAD: the words' pack may be gone, new or changed (words.inc)
#endif
    if (wasOn != g_cuEnabled) FnCustomChanged();  // v3.68 C YC368: the font sheet in use from the right place
    if (!g_tpInstalled && g_cuList[CU_KIND_TEX].n + g_cuList[CU_KIND_WIDE].n > 0 && !texBefore)  // v3.68 FIX1 (R8): + Off at the start
        Log("custom: the texture hooks were not installed at this start (%s): custom textures and own-centre pictures at 4:3 need "
            "a restart; custom Wide Art at wide shapes works now", !g_cuOnAtStart ? "Your Content was Off at the start"
            : g_cuTexAtStart ? "no hook site could be patched" : "no custom texture or Wide Art file then");
}

// ---------------------------------------------------------------- v3.68 C YC368: Gameplay > Your Content ([Custom] Enabled)
// The row's switch (modrows.inc CuRowIn, the Options' No: MrDiscard): at once every custom lookup answers "none" (Off) or
// may answer again (On, once the lists are read at the next frame end); the re-read is asked now (not only at the exit),
// so custom Wide Art is released / read again from the next layer and the font sheet chosen again at the next frame end.
// The ini is written; when it cannot be (or there is none), the value holds for this session (CuReadIni keeps it).
// Returns 1 when the value changed.
static int CuSetEnabled(int on, const char *from)
{
    const int was = g_cuEnabled != 0;
    int saved = 0;
    on = on != 0;
    if (on == was || g_cuInitFailed) return 0;  // v3.75 B3-03: stays off after a start-up fault
    g_cuEnabled = on;
    if (!g_iniFallback) saved = WritePrivateProfileStringA("Custom", "Enabled", on ? "1" : "0", g_iniPath) != 0;
    g_cuRowKeep = !saved;
    if (g_cuInitDone) InterlockedExchange(&g_cuRescanAsk, 2);
    Log("custom: Your Content %s (was %s; %s, live): %s%s", on ? "On" : "Off", was ? "On" : "Off", from ? from : "?",
        on ? "SH4Refined\\custom\\ is read again at the next frame; Wide Art and the font use it from then, textures from the game's "
             "next load of them"
           : "custom files are skipped from now; custom Wide Art and the font go back to the next layer at the next frame; textures "
             "already made from custom\\ stay until the game loads them again (a memo reopened, a room entered)",
        g_iniFallback ? "; SH4Refined.ini is not writable: for this session only"
        : !saved ? "; could not be saved in SH4Refined.ini: for this session only" : "");
    return 1;  // (what waits for a restart, the texture hooks not in at this start, is logged by the re-read when it matters)
}

// ---------------------------------------------------------------- fonts (font.inc FnLoadSheet)
// The k-th place a font sheet <stem>.sh4font may be: the custom layers' fonts\, then SH4Refined\fonts\, then fonts\.
// 0 = no more. *layer: the custom layer, -1 for the stock folders.
static int CuFontPath(int k, const char *stem, char *path, size_t n, int *layer)
{
    const int cu = g_cuEnabled && g_cuInitDone ? g_cuLayerN : 0;
    *layer = -1;
    if (k < cu) {
        *layer = k;
        if (k == 0 && g_cuLooseOff) {  // v3.74 PACKS374: the loose fonts do not load ("?" names no file)
            strcpy_s(path, n, "?");
            return 1;
        }
        if (_snprintf_s(path, n, _TRUNCATE, "%s\\fonts\\%s.sh4font", g_cuLayer[k].dir, stem) < 0) {  // v3.68 FIX2 (PATH-001)
            path[0] = 0;  // (not openable: the caller goes on to the next place)
            CuLongSkip2(g_cuLayer[k].dir, stem);
        }
        return 1;
    }
    k -= cu;
    {   // v3.76 L2: the stock places come from the path table (OWNP_FONTS: data\fonts, fonts, <game>\fonts), built here in UTF-8 (g_dirU)
        // because the table's own builders are ANSI and the font name / game folder may not be. A place that is the same path as an
        // earlier one (root layout) is skipped. v3.72 UN372: a path that does not fit is not opened (never cut into another name).
        const OwnItem *it = &kOwnItems[OWNP_FONTS];
        const char *const gu = g_dirU[0] ? g_dirU : g_dir;
        char seen[4][MAX_PATH];
        int p, ns = 0;
        for (p = 0; p < 4 && it->place[p].rel; ++p) {
            int fit, dup = 0, j;
            const char *own = it->place[p].root == 'G' ? "" : OWN_DIR "\\";  // (shipped: under SH4Refined\ in either layout, as before v3.76)
            fit = _snprintf_s(seen[ns], MAX_PATH, _TRUNCATE, "%s%s%s%s%s.sh4font", gu, own, it->place[p].rel, it->place[p].rel[0] ? "\\" : "", stem) >= 0;
            if (fit)
                for (j = 0; j < ns; ++j)
                    if (OwnPathSame(seen[j], seen[ns])) { dup = 1; break; }
            if (dup) continue;
            if (ns++ != k) continue;
            if (!fit || strlen(seen[ns - 1]) + 1 > n) { path[0] = 0; return 1; }
            strcpy_s(path, n, seen[ns - 1]);
            if (p >= 1 && U8GetAttr(path) != INVALID_FILE_ATTRIBUTES) OwnNoteOld(OWNP_FONTS);  // an old place that really holds it
            return 1;
        }
    }
    return 0;
}

// ---------------------------------------------------------------- [Custom] Dump=1 (custom_dump\)
// For every full-screen picture drawn (once per key a start): <key> <name> original.dds (the 4:3 picture as A8R8G8B8: a
// DXT original decoded, so every editor opens it), <key> <name> template.dds (the paint canvas: transparent sides, the
// original in the middle; clear the middle too for a "fill" file), <key> <name> wide.dds (a copy of the stock Wide Art
// when there is one) and a line of index.tsv. The census machinery: a source cache, a per-frame copy budget, worker
// threads write (CREATE_NEW: never over an earlier dump; nothing is ever written in custom\).
#define CU_DUMP_MAX 256
typedef struct { char dir[MAX_PATH], wideDir[MAX_PATH], where[64]; TpKey key; DWORD site; unsigned w, h, fmt, n; int stage, room;
                 char when[16]; BYTE data[1]; } CuDumpJob;
static TpKey g_cuDumped[CU_DUMP_MAX];
static int g_cuDumpN, g_cuDumpDirOk;
static char g_cuDumpDir[MAX_PATH];
static CRITICAL_SECTION g_cuDumpCs;
static WartSrcCache g_cuDumpSrc;
static volatile LONG g_cuDumpFlight, g_cuDumpWritten, g_cuDumpQ;
static unsigned g_cuDumpUsed;
static DWORD g_cuDumpFrame, g_cuDumpTick;

static int CuDumpClaim(TpKey key)
{
    int r;
    EnterCriticalSection(&g_cuDumpCs);
    r = WartKeyClaim(g_cuDumped, &g_cuDumpN, CU_DUMP_MAX, key);
    LeaveCriticalSection(&g_cuDumpCs);
    return r;
}

static int CuDumped(TpKey key)  // 1 = key written (or being written) this start
{
    int i, r = 0;
    EnterCriticalSection(&g_cuDumpCs);
    for (i = 0; i < g_cuDumpN && !r; ++i) r = g_cuDumped[i] == key;
    LeaveCriticalSection(&g_cuDumpCs);
    return r;
}

static int CuWriteNew(const char *path, const void *a, DWORD an, const void *b, DWORD bn)  // 1 = written (CREATE_NEW)
{
    DWORD wr = 0;
    int ok;
    HANDLE f = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    ok = WriteFile(f, a, an, &wr, NULL) && wr == an && (!bn || (WriteFile(f, b, bn, &wr, NULL) && wr == bn));
    CloseHandle(f);
    if (!ok) DeleteFileA(path);  // (our own half-written file)
    return ok;
}

static DWORD WINAPI CuDumpThread(LPVOID p)
{
    CuDumpJob *j = (CuDumpJob *)p;
    char path[MAX_PATH], fn[96], line[512], wideSrc[MAX_PATH];
    unsigned char hdr[128];
    BYTE *argb = NULL, *tpl = NULL;
    const char *name;
    unsigned tw = 0, stockW = 0;
    int ok = 0, wide = 0;
    if (!j->key) j->key = TpKeyOf(j->data, j->n);
    if (!CuDumpClaim(j->key)) goto out;  // (dumped already this start, or CU_DUMP_MAX)
    name = CuStockName(j->key);  // (the names are fixed after CuInit: read only here)
    if (WartIsDxt(j->fmt)) {
        size_t need, outNeed;
        if (WartDxtSizes(j->fmt, j->w, j->h, &need, &outNeed) || !(argb = (BYTE *)VirtualAlloc(NULL, outNeed, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)) ||
            WartDxtDecode(j->fmt, j->data, j->n, j->w, j->h, argb, outNeed))
            goto out;
    } else if (j->fmt == TP_FMT_A8R8G8B8 && j->n >= j->w * j->h * 4)
        argb = j->data;
    else
        goto out;
    sprintf_s(wideSrc, sizeof wideSrc, "%s\\%016I64x.dds", j->wideDir, j->key);
    {
        const DWORD at = GetFileAttributesA(wideSrc);
        wide = at != INVALID_FILE_ATTRIBUTES && !(at & FILE_ATTRIBUTE_DIRECTORY);
    }
    if (wide) stockW = 1366;  // (the stock pack's width; the template keeps it so a stock file and the template match)
    tw = CuTemplateW(j->w, stockW);
    WartDdsHeader(hdr, TP_FMT_A8R8G8B8, j->w, j->h);
    CuDumpName(fn, sizeof fn, j->key, name, "original");
    sprintf_s(path, sizeof path, "%s\\%s", j->dir, fn);
    ok = CuWriteNew(path, hdr, 128, argb, j->w * j->h * 4);
    if ((tpl = (BYTE *)VirtualAlloc(NULL, (SIZE_T)tw * j->h * 4, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)) != NULL) {
        CuTemplate(tpl, tw, argb, j->w, j->h);
        WartDdsHeader(hdr, TP_FMT_A8R8G8B8, tw, j->h);
        CuDumpName(fn, sizeof fn, j->key, name, "template");
        sprintf_s(path, sizeof path, "%s\\%s", j->dir, fn);
        CuWriteNew(path, hdr, 128, tpl, tw * j->h * 4);
    }
    if (wide) {
        CuDumpName(fn, sizeof fn, j->key, name, "wide");
        sprintf_s(path, sizeof path, "%s\\%s", j->dir, fn);
        CopyFileA(wideSrc, path, TRUE);  // (never over an earlier dump)
    }
    sprintf_s(line, sizeof line, "%016I64x\t%s\t%s\t%u\t%u\t%s\t%s\t%u\t%X\t%X\t%s\n", j->key, *name ? name : "-", j->where, j->w, j->h,
              TpFmtName(j->fmt), wide ? "yes" : "no", tw, j->stage, j->room, j->when);
    EnterCriticalSection(&g_cuDumpCs);
    sprintf_s(path, sizeof path, "%s\\index.tsv", j->dir);
    {
        HANDLE f = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (f != INVALID_HANDLE_VALUE) {
            LARGE_INTEGER sz;
            DWORD wr;
            if (GetFileSizeEx(f, &sz) && !sz.QuadPart) WriteFile(f, CU_DUMP_HEAD, (DWORD)strlen(CU_DUMP_HEAD), &wr, NULL);
            WriteFile(f, line, (DWORD)strlen(line), &wr, NULL);
            CloseHandle(f);
        }
    }
    LeaveCriticalSection(&g_cuDumpCs);
    if (ok)
        Log("custom: dump: %016I64x%s%s%s (%s, %ux%u %s) written to %s: original, template %ux%u%s (%ld of this start)", j->key,
            *name ? " (" : "", name, *name ? ")" : "", j->where, j->w, j->h, TpFmtName(j->fmt), CuRel(j->dir), tw, j->h,
            wide ? ", the stock wide picture" : "", InterlockedIncrement(&g_cuDumpWritten));
    else if (LogQuota(&g_cuDumpQ, 5))
        Log("custom: dump: %016I64x not written (error %lu; a file of that name exists already?)", j->key, GetLastError());
out:
    if (argb && argb != j->data) VirtualFree(argb, 0, MEM_RELEASE);
    if (tpl) VirtualFree(tpl, 0, MEM_RELEASE);
    InterlockedExchangeAdd(&g_cuDumpFlight, -(LONG)j->n);
    VirtualFree(j, 0, MEM_RELEASE);
    return 0;
}

static int CuDumpDirMake(void)  // 1 = SH4Refined\custom_dump\ is there (made at the first dump)
{
    if (g_cuDumpDirOk) return g_cuDumpDirOk > 0;
    // v3.76 L2: SH4Refined\logs\custom_dump\ (made with logs\), or the old SH4Refined\custom_dump\ when only that one exists
    g_cuDumpDirOk = OwnWriteDir(OWNP_CUSTOM_DUMP, g_cuDumpDir, sizeof g_cuDumpDir) ? 1 : -1;
    if (g_cuDumpDirOk > 0) InitializeCriticalSection(&g_cuDumpCs);
    Log("custom: dump: %s %s", CuRel(g_cuDumpDir), g_cuDumpDirOk > 0 ? "(each full-screen picture once a start: original, template, "
        "the stock wide picture, index.tsv; set [Custom] Dump=0 again when done)" : "could not be made: no dump");
    return g_cuDumpDirOk > 0;
}

// A full-screen picture drawn (o read by WartOrigOf; key 0 = hashed by the worker). Game thread; nothing unless Dump=1.
static void CuDumpOrig(const WartOrig *o, TpKey key, DWORD site)
{
    CuDumpJob *j;
    WartSrc s;
    unsigned char hdr[128];
    SYSTEMTIME st;
    int i, d;
    if (!CuDumpOn() || !o || !o->l0 || !o->n) return;
    memset(&s, 0, sizeof s);
    s.hdr = o->hdr, s.l0 = o->l0, s.n = o->n, s.w = o->w, s.h = o->h, s.fmt = o->fmt;
    if (o->n <= WART_DUMP_BYTES) {
        __try {
            s.fp = WartFingerprint(o->l0, o->n);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return;
        }
    }
    if ((i = WartSrcFind(&g_cuDumpSrc, &s)) >= 0 && g_cuDumpSrc.e[i].fp == s.fp) return;  // seen
    {
        const DWORD now = GetTickCount();
        if (g_cuDumpFrame != g_wartFrame || now - g_cuDumpTick >= 33) g_cuDumpFrame = g_wartFrame, g_cuDumpTick = now, g_cuDumpUsed = 0;
    }
    d = WartDumpDecide(&g_cuDumpSrc, &s, WartDdsHeader(hdr, o->fmt, o->w, o->h) && o->w <= WART_DXT_MAX && o->h <= WART_DXT_MAX,
                       g_cuDumpN >= CU_DUMP_MAX, &g_cuDumpUsed, (unsigned)g_cuDumpFlight);
    if (d != WART_DUMP_GO) return;
    if (!CuDumpDirMake() || (key && CuDumped(key))) {  // no folder; or this key was dumped already (the worker claims it)
        g_cuDumpUsed -= o->n;  // (nothing copied)
        return;
    }
    if ((j = (CuDumpJob *)VirtualAlloc(NULL, sizeof *j + o->n, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)) == NULL) return;
    strcpy_s(j->dir, sizeof j->dir, g_cuDumpDir);
    strcpy_s(j->wideDir, sizeof j->wideDir, g_wartDir);
    strcpy_s(j->where, sizeof j->where, MwWhat(site));
    j->key = key, j->site = site, j->w = o->w, j->h = o->h, j->fmt = o->fmt, j->n = o->n;
    j->stage = *(volatile int *)0xFD5A90, j->room = *(volatile int *)0xFD5A94;
    GetLocalTime(&st);
    sprintf_s(j->when, sizeof j->when, "%02u:%02u:%02u", st.wHour, st.wMinute, st.wSecond);
    __try {
        memcpy(j->data, o->l0, o->n);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        VirtualFree(j, 0, MEM_RELEASE);
        return;
    }
    InterlockedExchangeAdd(&g_cuDumpFlight, (LONG)o->n);
    {
        HANDLE th = CreateThread(NULL, 0, CuDumpThread, j, 0, NULL);
        if (th) CloseHandle(th);
        else {
            InterlockedExchangeAdd(&g_cuDumpFlight, -(LONG)o->n);
            VirtualFree(j, 0, MEM_RELEASE);
        }
    }
}

// SpriteFill (sh4windowmod.c): a full-canvas textured sprite (memos, Scrap Book, map, Game Over ...), at any shape.
static void CuDumpSprite(const BYTE *o, DWORD site)
{
    WartOrig ori;
    char why[160];
    const BYTE *hdr, *rec;
    int sel;
    if (!CuDumpOn() || !o) return;
    hdr = *(const BYTE *const *)(o + 0x18);
    rec = *(const BYTE *const *)(o + 0x20);
    sel = *(const int *)(o + 0x24);
    if (!hdr || !rec || sel < 0 || !WartOrigOf(hdr, rec, sel, NULL, &ori, why, sizeof why)) return;
    CuDumpOrig(&ori, 0, site);
}
// ================================================================ v3.68 B CU368 (end)
