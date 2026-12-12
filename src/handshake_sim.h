// v3.70 P2: the tools handshake, pure formatting (test\handshake_test.c). No Windows calls: handshake.inc fills the
// structs and writes the files (.tmp + rename); the Content Manager, Texture Studio and later tools read them.
//   SH4Refined\logs\refined_session.ini  (protocol 1: [Session] [Content] [Cheats] [Live]; heartbeat every 5 s)
//   SH4Refined\logs\custom_report.txt    (format 1: "# " header lines, then one TAB-separated line per file / cheat)
// Every text field is cleaned (TAB, CR, LF -> space) so one value is always one line and one column.
#ifndef HANDSHAKE_SIM_H
#define HANDSHAKE_SIM_H
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

#define HS_PROTOCOL 1
#define HS_HEARTBEAT_MS 5000u       // the file is rewritten at least this often while the game runs
#define HS_STALE_S 15               // tools: a heartbeat older than this (or a dead pid) = the game is not running
#define HS_REPORT_FORMAT 1
#define HS_REPORT_MAX_LINES 4000    // file / cheat lines in custom_report.txt (then one "# truncated" line)
#define HS_NOTE_MAX 1024            // ignored / refused / off files noted per scan (the rest are only counted)

typedef struct {
    const char *build, *version, *game, *state, *log, *customDir, *kinds, *pokeDir, *menuFont, *menuFontFile;
    unsigned long pid;
    long long started, heartbeat, scanTime, cheatScanTime;
    int contentEnabled, layers, packs, wideKeys, texKeys, fonts, ignored, refused, conflicts, scan, maxPacks;
    int cheatsEnabled, codePatches, cheatFiles, cheats, usable, on, cheatRefused, cheatScan;
    int poke, receiver;
} HsSession;

// Copies src into dst (cap bytes), TAB / CR / LF -> space, always terminated. NULL src = "".
static void HsClean(char *dst, size_t cap, const char *src)
{
    size_t i = 0;
    if (!cap) return;
    if (src)
        for (; src[i] && i + 1 < cap; ++i) dst[i] = (src[i] == '\t' || src[i] == '\r' || src[i] == '\n') ? ' ' : src[i];
    dst[i] = 0;
}

// A FILETIME (100 ns since 1601) as Unix seconds; 0 for 0 / before 1970.
static long long HsUnixFromFileTime(unsigned long long ft)
{
    const unsigned long long epoch = 116444736000000000ull;
    return ft < epoch ? 0 : (long long)((ft - epoch) / 10000000ull);
}

// Wrap-safe: is the heartbeat due (GetTickCount values)? last == 0 = never written.
static int HsHeartbeatDue(unsigned now, unsigned last, int written)
{
    return !written || (unsigned)(now - last) >= HS_HEARTBEAT_MS;
}

// v3.75 B3-04: may HsRemove (DllMain detach) still wait for a write in progress (g_hsWriting)? Never at process exit (the
// other threads are gone: a flag still set belongs to a writer that died mid-write and is never cleared); at an unload
// (FreeLibrary) at most HS_REMOVE_WAIT_MS (waited = GetTickCount difference, wrap-safe), then the file is removed anyway.
#define HS_REMOVE_WAIT_MS 2000u
static int HsRemoveMayWait(int processExit, unsigned waited)
{
    return !processExit && waited < HS_REMOVE_WAIT_MS;
}

// The reader's rule: the game runs when the pid lives and the heartbeat is at most HS_STALE_S old.
static int HsGameRunning(long long heartbeat, long long now, int pidAlive)
{
    return pidAlive && heartbeat > 0 && now - heartbeat <= HS_STALE_S;
}

static const char *HsStateName(int inRoom, int paused, int movie)
{
    return movie ? "movie" : !inRoom ? "title" : paused ? "menu" : "play";
}

// Appends printf text to out at *n (cap bytes). Returns 0 when it did not fit (the text is then cut, terminated).
static int HsAdd(char *out, size_t cap, size_t *n, const char *fmt, ...)
{
    va_list ap;
    int r;
    if (*n >= cap) return 0;
    va_start(ap, fmt);
    r = _vsnprintf_s(out + *n, cap - *n, _TRUNCATE, fmt, ap);
    va_end(ap);
    if (r < 0) {
        *n = cap - 1;
        return 0;
    }
    *n += (size_t)r;
    return 1;
}

// refined_session.ini. Returns the length, 0 when it did not fit.
static size_t HsFormatSession(char *out, size_t cap, const HsSession *s)
{
    size_t n = 0;
    char b[7][520];
    int ok = 1;
    HsClean(b[0], sizeof b[0], s->game);
    HsClean(b[1], sizeof b[1], s->log);
    HsClean(b[2], sizeof b[2], s->customDir);
    HsClean(b[3], sizeof b[3], s->kinds);
    HsClean(b[4], sizeof b[4], s->pokeDir);
    HsClean(b[5], sizeof b[5], s->menuFont);  // v3.70 MERGE (P2 follow-up 4): [Content] menu_font / menu_font_file
    HsClean(b[6], sizeof b[6], s->menuFontFile);
    ok &= HsAdd(out, cap, &n, "[Session]\r\nprotocol=%d\r\nbuild=%s\r\nversion=%s\r\npid=%lu\r\nstarted=%lld\r\nheartbeat=%lld\r\ngame=%s\r\nstate=%s\r\nlog=%s\r\ncustom_dir=%s\r\n",
                HS_PROTOCOL, s->build, s->version, s->pid, s->started, s->heartbeat, b[0], s->state, b[1], b[2]);
    ok &= HsAdd(out, cap, &n, "\r\n[Content]\r\nenabled=%d\r\nlayers=%d\r\npacks=%d\r\nwide_art_keys=%d\r\ntexture_keys=%d\r\nfont_sheets=%d\r\nignored=%d\r\nrefused=%d\r\nconflicts=%d\r\nscan=%d\r\nscan_time=%lld\r\nkinds=%s\r\nmax_packs=%d\r\nmenu_font=%s\r\nmenu_font_file=%s\r\n",
                s->contentEnabled, s->layers, s->packs, s->wideKeys, s->texKeys, s->fonts, s->ignored, s->refused, s->conflicts, s->scan,
                s->scanTime, b[3], s->maxPacks, b[5], b[6]);
    ok &= HsAdd(out, cap, &n, "\r\n[Cheats]\r\nenabled=%d\r\ncode_patches=%d\r\nfiles=%d\r\ncheats=%d\r\nusable=%d\r\non=%d\r\nrefused=%d\r\nscan=%d\r\nscan_time=%lld\r\n",
                s->cheatsEnabled, s->codePatches, s->cheatFiles, s->cheats, s->usable, s->on, s->cheatRefused, s->cheatScan, s->cheatScanTime);
    ok &= HsAdd(out, cap, &n, "\r\n[Live]\r\npoke=%d\r\ndir=%s\r\nreceiver=%s\r\n", s->poke, b[4], s->receiver ? "on" : "off");
    return ok ? n : 0;
}

// custom_report.txt header: format, version, scan serial, scan_time, custom_dir, then the column names.
static size_t HsFormatReportHeader(char *out, size_t cap, const char *version, int scan, long long scanTime, const char *customDir)
{
    size_t n = 0;
    char d[520];
    HsClean(d, sizeof d, customDir);
    HsAdd(out, cap, &n, "# format %d\r\n# version %s\r\n# scan %d\r\n# scan_time %lld\r\n# custom_dir %s\r\n"
                        "# columns: kind\tkey\tlayer\tpath\tresult\tdetail\tsize\tmtime\r\n",
          HS_REPORT_FORMAT, version, scan, scanTime, d);
    return n;
}

// one line (CRLF): kind (widescreen|textures|fonts|cheats) key layer path result (used|duplicate|ignored|refused|conflict|off|unverified: v3.71 R04, a font sheet past the check cap, the reason in detail)
// detail size mtime. layer empty = a loose file. Returns the length, 0 if it did not fit.
static size_t HsFormatReportLine(char *out, size_t cap, const char *kind, const char *key, const char *layer, const char *path,
                                 const char *result, const char *detail, unsigned long long size, long long mtime)
{
    size_t n = 0;
    char k[96], l[96], p[520], d[400];
    HsClean(k, sizeof k, key);
    HsClean(l, sizeof l, layer);
    HsClean(p, sizeof p, path);
    HsClean(d, sizeof d, detail);
    return HsAdd(out, cap, &n, "%s\t%s\t%s\t%s\t%s\t%s\t%llu\t%lld\r\n", kind, k, l, p, result, d, size, mtime) ? n : 0;
}
#endif
