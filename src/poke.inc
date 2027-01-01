// ================================================================ v3.70 P1 PK370: the Texture Poke receiver (protocol 1)
// SH4 Texture Studio's live preview ("Preview in game"). Spec: SH4TextureStudio\docs\TEXTURE_POKE_SPEC.md with
// staging\texture_poke\REFINED_ANSWER.md's six changes (they win), the 2026-12-01 session record, LIVE_HANDSHAKE_SPEC.md's
// [Capabilities]; decisions staging\v370\BUILD_PLAN_370.md "P1". Pure rules: poke_sim.h (test\poke_test.c).
//
// - [Textures] Poke (default 1) and PokeDir (default empty = <game>\SH4Refined\Texture Studio\app\data\poke); hidden PokeMaxMB
//   (256) and PokeSwap (0: a poke of another size answers pending:size; the swap is not built). The receiver runs only when
//   PokeDir was set, or SH4Refined\Texture Studio\ exists, and textures\exclude.txt exists (REFINED_ANSWER 6: without it
//   Playable Eileen's live textures would not be protected). Poke=0: no thread, no file access, no key hashing.
// - The watcher thread (TpkWatch) does files only: session.ini every 2 s ([Session], [Capabilities], [Probe]), request.ini
//   every 250 ms (a seq not newer than the last is skipped; the one found at start counts as handled), the per-key checks
//   (exclude, [Files] size and md5, the DDS), the checked bytes copied into its own memory, the job queued; ack.ini (the
//   final one, and a pending:busy one first when a job waits 2 s). It never touches a texture, the overlay or the key table.
// - The game thread owns the overlay (key -> DDS bytes) and the key table (every bank texture made through the five hooks:
//   texture, the slot, its list; TexCreate notes it). TpkFrameEnd (FrameEndC 0x415202, after the frame's draws, before
//   Present) applies queued keys: the overlay entry set or dropped, then every live texture of the key that has the poke's
//   size, format and levels gets the levels copied in place. v3.71.0 P2 PS371: one key in flight at a time, copied in row
//   bands over as many frame ends as it needs, a 1.5 ms step TARGET a frame (v3.72 ST372, Codex N03: not a hard cap: the first step of a frame always runs; see "the key in flight" below; was v3.70's
//   start rule "32 MB / 1.5 ms", one key never split).
// - v3.69.1's holder tracking is the source of truth: a key's live textures are found through the game's list (TpMapFind) and
//   the list's slot (texreset_sim.h TrsLive: the slot moves at park / unpark), never through the slot saved at creation; a
//   slot NULLed after a device reset is dead (made again at its next use, then from the overlay: TexCreateBody prefers it).
//   The Pool=1 refill after a reset prefers the overlay (TpAfterReset / TpToManaged through TpkSourceLoad).
// - v3.74.0 RM374: a key that ended pending:size is released and made again at the next room load when the game kept its
//   texture loaded (a sheet shared by several maps): TpkRemakeSweep below, poke_sim.h rule 12, hidden [Textures] PokeRemake.
#include "poke_sim.h"

static int EnmRoomHookIn(void);  // enemies.inc: the room load hook 0x4F0AF8 is in (it calls TpkRoomLoad)
static int SpotOffered(void);     // v4.1.0 SPOTS: spots.inc: painted spots are read and drawn
static int SpotPoke(TpKey key, const TpDds *t, char *why, size_t whyN);  // v4.1.0 SPOTS: the picture of a painted spot: no texture of the game's, so not in the key table

static int g_tpkSwap;                         // [Textures] PokeSwap (hidden): read and logged; the swap is not built (resize=0)
static unsigned g_tpkMaxMB = TPK_MAXMB_DEF;    // [Textures] PokeMaxMB (hidden)
static char g_tpkDir[MAX_PATH];
static int g_tpkPokeIni;                      // v3.70 MERGE: [Textures] Poke as read (handshake.inc's [Live] poke=)
static int g_tpkDirSet;                       // PokeDir set in the ini (it wins)
static TpKey *g_tpkSkip;                      // exclude.txt, read once at start (read only afterwards: both threads use it)
static int g_tpkSkipN;
static CRITICAL_SECTION g_tpkQLock;           // the job list and the probe (never held over file I/O or a texture)
static HANDLE g_tpkWake, g_tpkThread;
static volatile LONG g_tpkStop;

// ---- the key table and the overlay (game thread, under g_tpLock)
typedef struct { void *tex; void **pp; DWORD map; TpKey key; DWORD w, h, fmt, levels, pool, madeSeq, drawnTick; int low; } TpkLive;  // low: v3.101.0 POOL, the net left levels out of it
static TpkLive *g_tpkLive;
static int g_tpkLiveN, g_tpkLiveCap, g_tpkLiveAdds, g_tpkLiveLast = -1;
static DWORD g_tpkMadeSeq;
typedef struct { TpKey key; BYTE *buf; DWORD bytes; TpDds t; } TpkOv;
static TpkOv g_tpkOv[TPK_PROJ_MAX];             // the watcher's projection keeps it at TPK_PROJ_MAX keys
static int g_tpkOvN;
static unsigned __int64 g_tpkOvBytes;
// v3.72 ST372 (Codex N01): the overlay's keys for session.ini's [Overlay] (Test Live Preview.ps1 reads it: a probe key that an older
// request or a deferred key still holds must not be taken over). A copy for the watcher thread, made at every change of the overlay
// (game thread, under g_tpLock) and read by TpkWriteSession; its own spin flag (a leaf lock, taken inside nothing else).
#define TPK_OVSNAP 24
static TpKey g_tpkOvSnap[TPK_OVSNAP];
static int g_tpkOvSnapN;      // the overlay's key count (may exceed TPK_OVSNAP: the list is then cut)
static volatile LONG g_tpkOvSnapLock;
static void TpkOvSnapshot(void)
{
    int i;
    while (InterlockedExchange(&g_tpkOvSnapLock, 1)) Sleep(0);
    g_tpkOvSnapN = g_tpkOvN;
    for (i = 0; i < g_tpkOvN && i < TPK_OVSNAP; ++i) g_tpkOvSnap[i] = g_tpkOv[i].key;
    InterlockedExchange(&g_tpkOvSnapLock, 0);
}

// ---- the jobs (the watcher makes and frees them; the game thread fills results)
// v3.70 Codex PO370-003: fbuf / ft / fstate = a revert key's installed <key>.dds, read on the watcher thread (0 = no such file, 1 = loaded,
// 2 = there but not loaded: past the held-memory cap or unreadable); the frame end only copies it
// v3.71.0 P2 PS371: frames / steps / worst = the split's record for the log (ms = the key's time over all its frames)
typedef struct { TpKey key; int valid; char text[24]; int res; BYTE *buf; DWORD bytes; TpDds t; float ms; char why[96]; BYTE *fbuf; DWORD fbytes; TpDds ft; int fstate; unsigned frames, steps; float worst; } TpkJobKey;
static volatile LONG g_tpkHeld;  // v3.70 Codex PO370-001: bytes of the queued jobs' buffers (poke files, revert sources) not yet freed or the overlay's
typedef struct TpkJob {
    struct TpkJob *next;
    unsigned __int64 seq;
    int action, n, nextKey, started, done, busyAcked;
    DWORD queuedTick;
    TpkJobKey k[TPK_MAX_KEYS];
} TpkJob;
static TpkJob *volatile g_tpkJobs;             // oldest first
static struct { int have; TpKey key; DWORD w, h, fmt, levels, pool; int drawn, live; DWORD at; } g_tpkProbe;
static DWORD g_tpkProbeTick, g_tpkDrawSample;
// the session's counts
static volatile LONG g_tpkReqs, g_tpkApplied, g_tpkPending, g_tpkRefused, g_tpkBusy, g_tpkFrames;
// v3.74.0 RM374: the remake set (poke_sim.h rule 12; game thread, under g_tpLock) and the room load's mark (TpkRoomLoad, game thread)
static TpkRemake g_tpkRemake;
static int g_tpkRemakeOn = 1;                  // [Textures] PokeRemake (hidden, default 1; 0 = v3.73.0: a shared sheet waits for a restart)
static int g_tpkRoomMark, g_tpkRoomSeen, g_tpkRemakeFullLogged;
static volatile LONG g_tpkRemade, g_tpkRemakeLoads;  // the session line: textures released for a remake, room loads that released any

static DWORD TpkUnixNow(void)
{
    FILETIME ft;
    ULARGE_INTEGER u;
    GetSystemTimeAsFileTime(&ft);
    u.LowPart = ft.dwLowDateTime, u.HighPart = ft.dwHighDateTime;
    return (DWORD)((u.QuadPart - 116444736000000000ull) / 10000000ull);
}

static int TpkExcluded(TpKey k) { return TpIn(g_tpkSkip, g_tpkSkipN, k); }

// ---------------------------------------------------------------- the key table (game thread)
static int TpkLiveCheck(TpkLive *e)  // the game's list still holds it under the slot that names it (the slot follows moves)
{
    int ok = 0;
    __try {
        const TpNode *n = TpMapFind(e->map, e->tex);
        TrsAddr pp = (TrsAddr)(ULONG_PTR)e->pp;
        if (n && n->val && TrsLive(1, (TrsAddr)(ULONG_PTR)n->val, (TrsAddr)(ULONG_PTR)*n->val, (TrsAddr)(ULONG_PTR)e->tex, &pp) != TRS_DEAD) {
            e->pp = (void **)(ULONG_PTR)pp;
            ok = 1;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ok = 0;
    }
    return ok;
}

static int TpkDesc(void *tex, DWORD *w, DWORD *h, DWORD *fmt, DWORD *levels, DWORD *pool)  // only on a texture the list holds
{
    DWORD d[8];
    int ok = 0;
    __try {
        if (((TpLevelDescFn)VT(tex, 14))(tex, 0, d) >= 0) {
            *fmt = d[0], *pool = d[3], *w = d[6], *h = d[7];
            *levels = ((DWORD(__stdcall *)(void *))VT(tex, 13))(tex);
            ok = *levels > 0;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ok = 0;
    }
    return ok;
}

// TexCreate: a bank texture made through one of the five hooks (replaced or not), the game's call done (hr >= 0).
static void TpkNoteLive(void *tex, void **pp, DWORD map, TpKey key)
{
    TpkLive *e = NULL;
    int i;
    if (!g_tpkOn || !tex || !pp) return;
    EnterCriticalSection(&g_tpLock);
    if ((++g_tpkLiveAdds & 255) == 0) {  // drop the entries the arena released
        for (i = 0; i < g_tpkLiveN;)
            if (g_tpkLive[i].tex != tex && !TpkLiveCheck(&g_tpkLive[i])) g_tpkLive[i] = g_tpkLive[--g_tpkLiveN];
            else ++i;
        g_tpkLiveLast = -1;
    }
    for (i = 0; i < g_tpkLiveN; ++i)
        if (g_tpkLive[i].tex == tex) { e = &g_tpkLive[i]; break; }  // a new object at a released one's address
    if (!e && TpkExcluded(key)) {  // never poked: not tracked
        LeaveCriticalSection(&g_tpLock);
        return;
    }
    if (!e) {
        if (g_tpkLiveN == g_tpkLiveCap) {
            const int nc = g_tpkLiveCap ? g_tpkLiveCap * 2 : 1024;
            TpkLive *p = (TpkLive *)realloc(g_tpkLive, nc * sizeof *p);
            if (!p) {
                LeaveCriticalSection(&g_tpLock);
                return;
            }
            g_tpkLive = p, g_tpkLiveCap = nc;
        }
        e = &g_tpkLive[g_tpkLiveN++];
    }
    if (TpkExcluded(key)) {  // the reused address now holds an excluded key's texture: forget the old entry
        *e = g_tpkLive[--g_tpkLiveN];
        g_tpkLiveLast = -1;
        LeaveCriticalSection(&g_tpLock);
        return;
    }
    memset(e, 0, sizeof *e);
    e->tex = tex, e->pp = pp, e->map = map, e->key = key, e->madeSeq = ++g_tpkMadeSeq;
    e->low = g_tpMadeDrop;  // v3.101.0 POOL
    if (!TpkDesc(tex, &e->w, &e->h, &e->fmt, &e->levels, &e->pool)) e->w = e->h = e->levels = 0;
    LeaveCriticalSection(&g_tpLock);
}

// TpSwap: the record now names nt (a MANAGED copy after a device reset); the key table follows (under g_tpLock).
static void TpkSwapNote(void *old, void *nt)
{
    int i;
    if (!g_tpkOn) return;
    for (i = 0; i < g_tpkLiveN; ++i)
        if (g_tpkLive[i].tex == old) {
            g_tpkLive[i].tex = nt, g_tpkLive[i].low = g_tpMadeDrop;  // v3.101.0 POOL: + low
            TpkDesc(nt, &g_tpkLive[i].w, &g_tpkLive[i].h, &g_tpkLive[i].fmt, &g_tpkLive[i].levels, &g_tpkLive[i].pool);
        }
}

// ---------------------------------------------------------------- the overlay (game thread, under g_tpLock)
static int TpkOvAt(TpKey k)
{
    int i;
    for (i = 0; i < g_tpkOvN; ++i)
        if (g_tpkOv[i].key == k) return i;
    return -1;
}
// The overlay's DDS of a key (TexCreateBody, the reset refill). The bytes stay the overlay's.
static int TpkOvGet(TpKey k, const BYTE **buf, TpDds *t)
{
    int i;
    if (!g_tpkOn || !g_tpkOvN) return 0;
    i = TpkOvAt(k);
    if (i < 0) return 0;
    *buf = g_tpkOv[i].buf;
    *t = g_tpkOv[i].t;
    return 1;
}
static void TpkOvSet(TpKey k, BYTE *buf, DWORD bytes, const TpDds *t)  // takes buf
{
    int i = TpkOvAt(k);
    if (i >= 0) {
        VirtualFree(g_tpkOv[i].buf, 0, MEM_RELEASE);
        g_tpkOvBytes -= g_tpkOv[i].bytes;
    } else {
        if (g_tpkOvN >= TPK_PROJ_MAX) {  // (the watcher's projection never lets this happen)
            VirtualFree(buf, 0, MEM_RELEASE);
            return;
        }
        i = g_tpkOvN++;
    }
    g_tpkOv[i].key = k, g_tpkOv[i].buf = buf, g_tpkOv[i].bytes = bytes, g_tpkOv[i].t = *t;
    g_tpkOvBytes += bytes;
    TpkOvSnapshot();  // v3.72 ST372 (Codex N01)
}
static int TpkOvDrop(TpKey k)  // 1 = it had an entry
{
    const int i = TpkOvAt(k);
    if (i < 0) return 0;
    VirtualFree(g_tpkOv[i].buf, 0, MEM_RELEASE);
    g_tpkOvBytes -= g_tpkOv[i].bytes;
    g_tpkOv[i] = g_tpkOv[--g_tpkOvN];
    TpkOvSnapshot();  // v3.72 ST372 (Codex N01)
    return 1;
}

// The source of a key for the Pool=1 refill after a reset: the overlay first, else <Folder>\<key>.dds. *own = 1: free buf.
static int TpkSourceLoad(TpKey key, BYTE **buf, TpDds *t, char *why, size_t whyN, int *own, TpAsk *ask)
{
    const BYTE *ob;
    *own = 0;
    if (TpkOvGet(key, &ob, t)) {
        const int k = TpNetPick(t, ask);  // v3.101.0 POOL: the size the live texture has, or smaller when there is too little room
        if (k == TN_STOCK) {
            sprintf_s(why, whyN, "too little address space free in one piece");
            return 0;
        }
        TnShift(t, (unsigned)k);
        *buf = (BYTE *)ob;
        return 1;
    }
    if (!TpLoadFileAsk(key, buf, t, why, whyN, ask)) return 0;  // v3.101.0 POOL: + ask
    *own = 1;
    return 1;
}

// A TpDds over the stock bank data of a record (+0x20 w, +0x24 h, +0x28 format, +0x2C levels, +0x30 sizes, +0x50 offsets,
// relative to the record): 1 = every level's stored size is the size of its format (so it can be copied row by row).
static int TpkStockDds(const BYTE *rec, TpDds *t)
{
    int ok = 0;
    __try {
        DWORD l, w, h;
        memset(t, 0, sizeof *t);
        t->w = *(const DWORD *)(rec + 0x20), t->h = *(const DWORD *)(rec + 0x24), t->fmt = *(const DWORD *)(rec + 0x28);
        t->levels = *(const DWORD *)(rec + 0x2C);
        if (!t->w || !t->h || t->w > 4096 || t->h > 4096 || !t->levels || t->levels > 8 || !TpkFmtOk(t->fmt)) return 0;
        t->block = t->fmt == TP_FMT_DXT1 ? 8 : (t->fmt == TP_FMT_DXT3 || t->fmt == TP_FMT_DXT5) ? 16 : 0;
        for (l = 0, w = t->w, h = t->h; l < t->levels; ++l) {
            const DWORD sz = *(const DWORD *)(rec + 0x30 + 4 * l), off = *(const DWORD *)(rec + 0x50 + 4 * l);
            t->rowBytes[l] = t->block ? ((w + 3) / 4) * t->block : w * 4;
            t->rows[l] = t->block ? (h + 3) / 4 : h;
            t->size[l] = t->rowBytes[l] * t->rows[l];
            t->off[l] = off;
            if (!off || sz != t->size[l]) return 0;
            w = w > 1 ? w / 2 : 1;
            h = h > 1 ? h / 2 : 1;
        }
        ok = 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ok = 0;
    }
    return ok;
}

// The live textures of key k, checked (at most max a call; one bank texture per record: a key may be live in several banks).
// v3.70 Codex PO370-002: *pos = where the scan goes on (0 = from the start), so a caller visits every match in batches.
static int TpkLiveOf(TpKey k, TpkLive **out, int max, int *pos)
{
    int i = *pos, n = 0;
    for (; i < g_tpkLiveN && n < max;) {
        TpkLive *e = &g_tpkLive[i];
        if (e->key != k) { ++i; continue; }
        if (!TpkLiveCheck(e)) {  // released (or its slot cleared by a reset): gone from the table
            g_tpkLive[i] = g_tpkLive[--g_tpkLiveN];
            g_tpkLiveLast = -1;
            continue;
        }
        TpkDesc(e->tex, &e->w, &e->h, &e->fmt, &e->levels, &e->pool);
        out[n++] = e;
        ++i;
    }
    *pos = i;
    return n;
}

// ---------------------------------------------------------------- v3.71.0 P2 PS371: the key in flight (game thread only)
// QUEUE "v3.71.0: the poke receiver splits a big key across frames" (Codex Sol R03 / I03): v3.70 copied a key whole in one frame
// end (a 22 MB 4096 x 4096 DXT3: 12.82 ms). Now one key at a time is IN FLIGHT: its start step sets / drops the overlay entry and
// lists its live textures; then each live texture of its shape gets the key in row bands (poke_sim.h TpkBandNext: the smallest
// mip first, level 0 last), as many bands a frame end as fit in TPK_FRAME_US (TpkStepAllow on the measured rate). The next key
// (of this job or a later one) starts only when this one is complete, so the queue keeps request order and a revert waits behind
// its own unfinished poke; the job's ack is written after its last band (TpkPollJobs: done jobs only).
// Decision (staging\v371\BUILD_NOTES_P2.md): row bands, not stage + swap: TpSwap is used only inside the reset window, holds no
// guarantee that no other holder (the game's own copies of the pointer, the custom layer's CuLiveTex, the g_tpDef refill list)
// names the old texture mid-game, and does not exist for MANAGED (Pool=0) textures at all.
// - MANAGED (Pool=0): LockRect(level, the band's rectangle) + memcpy + UnlockRect (a backend without sub-rectangle locks: the
//   level locked, only the band's rows written).
// - DEFAULT (Pool=1): a SYSTEMMEM texture of the live shape (its bytes held against PokeMaxMB: the double memory) gets the band,
//   then CopyRects puts that band into the live texture's level. A backend whose CopyRects fails: the staging is filled band by
//   band, then ONE UpdateTexture (logged once; that last step is the backend's cost, not split).
// - Every step finds its texture again through the key table (texture + the key + its creation number) and TpkLiveCheck (the
//   list and the slot: v3.69.1's holder rule), never through a pointer kept from an earlier frame. A texture released meanwhile
//   is made again from the overlay (poke) or the source (revert) at its next use, so it counts as done.
// - A device reset since the key (re)started (g_tpResets): the key starts again from its first live texture (TpkResetRule; at
//   most TPK_RESTART_MAX times, then pending:size), the staging copy released (it is SYSTEMMEM: a Reset never waits for it).
// - The device lost (TestCooperativeLevel): no step that frame.
#define TPK_INST_MAX 64  // live textures of one key copied (a key is live in a few banks at most); more: pending:size, the rest at the next load
typedef HRESULT(__stdcall *TpkSurfLevelFn)(void *tex, UINT level, void **surf);
typedef HRESULT(__stdcall *TpkCopyRectsFn)(void *dev, void *src, const RECT *rects, UINT n, void *dst, const POINT *pts);
typedef struct {
    int on;                       // a key is in flight: job->k[job->nextKey] (the job is not done, so TpkPollJobs keeps it)
    TpkJob *job;
    TpkJobKey *k;
    int started;                  // the start step ran (overlay set / dropped, live textures listed)
    int nInst, inst, instOn, over;
    struct { void *tex; DWORD madeSeq; } list[TPK_INST_MAX];
    int live, copied;
    int spots;                    // v4.1.0 SPOTS: painted spots of this room with this picture (SpotPoke has made them anew)
    const BYTE *src;              // poke: the overlay's bytes (stable: only a later key of this key's could free them)
    TpDds srcT;
    int haveFile;                 // revert: the job's installed file (q->fbuf), else each record's stock data
    TpDds t;                      // the current instance's copy: the source's shape, levels = the live texture's
    TpkCursor cur;
    int pool0;                    // the current instance is DEFAULT (staging + CopyRects)
    void *stg;                    // its SYSTEMMEM staging copy ...
    DWORD stgBytes;               // ... and the bytes held for it in g_tpkHeld
    int stgWhole;                 // DEFAULT without CopyRects: staging filled whole, then one UpdateTexture
    DWORD resets;
    int restarts, slow;
    unsigned stepBytes;           // the last step's band bytes (0 = not a band: no rate, no slow count)
    LONG frameNo;                 // g_tpkFrames of the frame it last stepped in
    unsigned frameUs;             // its time in that frame
    unsigned frames, steps, totalUs, worstUs;  // the log line: frames used, steps, time, its worst frame
} TpkFlight;
static TpkFlight g_tpkFl;
static unsigned g_tpkRate[2];                  // bytes / us measured: [0] MANAGED (LockRect), [1] DEFAULT (staging + CopyRects)
static int g_tpkNoCopyRects;                   // CopyRects into a DEFAULT texture failed on this backend: staging + one UpdateTexture
static volatile LONG g_tpkSplitKeys;           // keys that took more than one frame (the session line)
static unsigned g_tpkFirstOverUs;  // v3.72 ST372 (Codex N03): the most a frame's FIRST step (always admitted) went past TPK_FRAME_US
static unsigned g_tpkWorstUs, g_tpkWorstStepUs; // the session's worst frame of poke steps, and worst single step
static unsigned __int64 g_tpkMemHigh;          // the overlay + the held buffers (queued files, revert sources, staging) at most

// v3.71.0 P2 PS371: a reservation against PokeMaxMB from either thread (the watcher's files, the game thread's staging copy):
// compare-and-swap, so two threads can never both pass the check and overshoot (v3.70 relied on the watcher being the only adder).
static int TpkHeldTryAdd(unsigned __int64 bytes)
{
    for (;;) {
        const LONG cur = g_tpkHeld;
        if (cur < 0 || !TpkHeldFits((unsigned __int64)(unsigned)cur, bytes, g_tpkMaxMB)) return 0;
        if (InterlockedCompareExchange(&g_tpkHeld, cur + (LONG)bytes, cur) == cur) return 1;
    }
}

static void TpkFlDropStaging(void)
{
    if (g_tpkFl.stg) {
        __try {
            TP_RELEASE(g_tpkFl.stg);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        g_tpkFl.stg = NULL;
    }
    if (g_tpkFl.stgBytes) {
        InterlockedExchangeAdd(&g_tpkHeld, -(LONG)g_tpkFl.stgBytes);
        g_tpkFl.stgBytes = 0;
    }
}

static void TpkFlInstEnd(void)
{
    TpkFlDropStaging();
    g_tpkFl.instOn = 0;
    ++g_tpkFl.inst;
}

// The key's live textures now (the key table, each checked: TpkLiveOf), from the first; the counts start again.
static void TpkFlList(void)
{
    TpkFlight *const f = &g_tpkFl;
    TpkLive *lv[32];
    int b, i, pos = 0;
    TpkFlDropStaging();
    f->nInst = f->inst = f->instOn = f->over = f->live = f->copied = 0;
    do {
        b = TpkLiveOf(f->k->key, lv, 32, &pos);
        for (i = 0; i < b; ++i)
            if (f->nInst < TPK_INST_MAX) f->list[f->nInst].tex = lv[i]->tex, f->list[f->nInst++].madeSeq = lv[i]->madeSeq;
            else f->over = 1;
    } while (b == 32);
}

// Listed instance i, if the game's list still holds it (the same object: texture, key and creation number); its desc refreshed.
// The pointer is good for this step only (TpkNoteLive may grow the table between frames).
// NULL with *descFail = 0: not live now (stale / released: skipped); NULL with *descFail = 1: live but its descriptor query failed.
static TpkLive *TpkFlFind(int i, int *descFail)
{
    int x;
    *descFail = 0;
    for (x = 0; x < g_tpkLiveN; ++x) {
        TpkLive *e = &g_tpkLive[x];
        if (e->tex != g_tpkFl.list[i].tex || e->madeSeq != g_tpkFl.list[i].madeSeq || e->key != g_tpkFl.k->key) continue;
        if (!TpkLiveCheck(e)) {
            g_tpkLive[x] = g_tpkLive[--g_tpkLiveN];
            g_tpkLiveLast = -1;
            return NULL;
        }
        if (!TpkDesc(e->tex, &e->w, &e->h, &e->fmt, &e->levels, &e->pool)) {
            *descFail = 1;
            return NULL;
        }
        return e;
    }
    return NULL;
}

// The bytes the current instance copies from: the overlay (poke), the job's installed file, or its record's stock data (read
// again at every step: park / unpark move the record with its slot). NULL = the stock data is not usable now.
static const BYTE *TpkFlSrc(TpkLive *e)
{
    TpDds st;
    const BYTE *rec;
    if (g_tpkFl.job->action == TPK_ACT_POKE) return g_tpkFl.src;
    if (g_tpkFl.haveFile) return g_tpkFl.k->fbuf;
    rec = (const BYTE *)e->pp - 0x1C;
    if (!TpkStockDds(rec, &st) || st.w != g_tpkFl.t.w || st.h != g_tpkFl.t.h || st.fmt != g_tpkFl.t.fmt) return NULL;
    return rec;
}

// The start step: the overlay entry set (poke) or dropped (revert), the live textures listed. 1 = the key is complete (*res).
static int TpkFlBegin(int *res)
{
    TpkFlight *const f = &g_tpkFl;
    TpkJobKey *const q = f->k;
    f->started = 1;
    f->resets = g_tpResets;
    if (f->job->action == TPK_ACT_POKE) {
        TpkOvSet(q->key, q->buf, q->bytes, &q->t);
        q->buf = NULL;  // the overlay's now
        InterlockedExchangeAdd(&g_tpkHeld, -(LONG)q->bytes);  // v3.70 Codex PO370-001: no longer a queued buffer
        if (!TpkOvGet(q->key, &f->src, &f->srcT)) {  // (TpkOvSet refuses only past TPK_PROJ_MAX: the projection prevents it)
            sprintf_s(q->why, sizeof q->why, "the overlay is full");
            *res = TPK_R_PEND_SIZE;
            return 1;
        }
        if ((f->spots = SpotPoke(q->key, &f->srcT, q->why, sizeof q->why)) < 0) {  // v4.1.0 SPOTS
            *res = TPK_R_PEND_SIZE;
            return 1;
        }
        TpkFlList();
        return 0;
    }
    if (!TpkOvDrop(q->key)) {  // nothing to do
        *res = TPK_R_APPLIED;
        return 1;
    }
    if (SpotPoke(q->key, NULL, q->why, sizeof q->why) < 0) {  // v4.1.0 SPOTS: a spot's picture comes from its file again
        *res = TPK_R_PEND_SIZE;
        return 1;
    }
    TpkFlList();
    if (!f->nInst) {  // the next load uses the source
        *res = TPK_R_APPLIED;
        return 1;
    }
    if (g_cuEnabled && (CuHasKey(CU_KIND_TEX, q->key) || CuHasKey(CU_KIND_WIDE, q->key))) {
        sprintf_s(q->why, sizeof q->why, "its custom file shows at the next load");
        *res = TPK_R_PEND_SIZE;
        return 1;
    }
    // v3.70 Codex PO370-003: the installed file was read by the watcher (TpkPreloadRevert): no file access here
    f->haveFile = 0;
    if (g_texPack && TpIn(g_tpHave, g_tpHaveN, q->key)) {
        if (q->fstate == 1) f->haveFile = 1;
        else if (q->fstate == 2) {
            sprintf_s(q->why, sizeof q->why, "the installed file was not read ahead (queue memory cap or a read error): try again");
            *res = TPK_R_PEND_SIZE;
            return 1;
        }
    }
    return 0;
}

// The current instance's turn: its shape checked, for DEFAULT its staging copy made (held against PokeMaxMB).
static void TpkFlInstBegin(void *dev)
{
    TpkFlight *const f = &g_tpkFl;
    TpkJobKey *const q = f->k;
    int descFail;
    TpkLive *const e = TpkFlFind(f->inst, &descFail);
    TpDds st;
    const TpDds *t;
    if (!e) {  // released before its turn: not live now (made again from the overlay / the source)
        if (descFail) {  // R371-002: still live, its descriptor unreadable: a failed instance (not copied), the key stays pending
            ++f->live;
            sprintf_s(q->why, sizeof q->why, "a live texture's descriptor could not be read");
        }
        ++f->inst;
        return;
    }
    ++f->live;
    if (f->job->action == TPK_ACT_POKE) t = &f->srcT;
    else if (f->haveFile) t = &q->ft;
    else if (TpkStockDds((const BYTE *)e->pp - 0x1C, &st)) t = &st;
    else {
        sprintf_s(q->why, sizeof q->why, "the stock data cannot be copied in place");
        ++f->inst;
        return;
    }
    if (e->low && t != &st) {  // v3.101.0 POOL: the live one was made without its first level(s): the source from there on
        const int k = TnDropTo(t, e->w, e->h);
        if (k > 0) {
            st = *t;
            TnShift(&st, (unsigned)k);
            t = &st;
        }
    }
    if (!TpkSameShape(e->w, e->h, e->fmt, e->levels, t)) {
        if (f->job->action == TPK_ACT_POKE)
            sprintf_s(q->why, sizeof q->why, "live %lux%lu %s %lu level(s), the poke %ux%u %s %u", e->w, e->h, TpFmtName(e->fmt),
                      e->levels, t->w, t->h, TpFmtName(t->fmt), t->levels);
        else
            sprintf_s(q->why, sizeof q->why, "the %s is %ux%u %s, live %lux%lu %s", f->haveFile ? "installed file" : "stock texture",
                      t->w, t->h, TpFmtName(t->fmt), e->w, e->h, TpFmtName(e->fmt));
        ++f->inst;
        return;
    }
    f->t = *t;
    f->t.levels = e->levels;  // the live texture's levels (the source may carry more)
    f->pool0 = e->pool == 0;
    f->stgWhole = 0;
    if (f->pool0) {
        DWORD l, bytes = 0;
        HRESULT h = -1;
        void *stg = NULL;
        for (l = 0; l < f->t.levels; ++l) bytes += f->t.size[l];
        if (!TpkHeldTryAdd(bytes)) {
            sprintf_s(q->why, sizeof q->why, "no room under PokeMaxMB %u for the %.1f MB staging copy: the next load shows it", g_tpkMaxMB,
                      (double)bytes / 1048576.0);
            ++f->inst;
            return;
        }
        f->stgBytes = bytes;
        __try {
            h = ((TpDevCreateTexFn)VT(dev, 20))(dev, f->t.w, f->t.h, f->t.levels, 0, f->t.fmt, 2 /* SYSTEMMEM */, &stg);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            h = -1, stg = NULL;
        }
        if (h < 0 || !stg) {
            TpkFlDropStaging();
            sprintf_s(q->why, sizeof q->why, "staging CreateTexture %ux%u %s (SYSTEMMEM) failed (hr %08lX)", f->t.w, f->t.h,
                      TpFmtName(f->t.fmt), (DWORD)h);
            ++f->inst;
            return;
        }
        f->stg = stg;
        f->stgWhole = g_tpkNoCopyRects != 0;
    }
    TpkBandStart(&f->cur, f->t.levels);
    f->instOn = 1;
}

// One band into the current instance e (MANAGED: in place; DEFAULT: the staging copy, then CopyRects of the band). 1 = done.
static int TpkFlBand(void *dev, TpkLive *e, const BYTE *src, const TpkBand *b, char *why, size_t whyN)
{
    TpkFlight *const f = &g_tpkFl;
    void *const dst = f->pool0 ? f->stg : e->tex;
    const unsigned rb = f->t.rowBytes[b->level];
    unsigned w, y0, y1, r;
    RECT rc;
    POINT pt;
    TpLocked lr;
    volatile int locked = 0, ok = 1;
    TpkBandRect(&f->t, b, &w, &y0, &y1);
    rc.left = 0, rc.top = (LONG)y0, rc.right = (LONG)w, rc.bottom = (LONG)y1;
    __try {
        BYTE *d = NULL;
        if (((TpLockFn)VT(dst, 16))(dst, b->level, &lr, b->whole ? NULL : &rc, 0) >= 0 && lr.pBits) d = (BYTE *)lr.pBits;
        else if (!b->whole && ((TpLockFn)VT(dst, 16))(dst, b->level, &lr, NULL, 0) >= 0 && lr.pBits)
            d = (BYTE *)lr.pBits + (size_t)b->row * lr.Pitch;  // no sub-rectangle lock on this backend: the level, the band's rows only
        if (!d) {
            sprintf_s(why, whyN, "LockRect failed on level %d", b->level);
            return 0;
        }
        locked = 1;
        for (r = 0; r < b->rows; ++r) memcpy(d + (size_t)r * lr.Pitch, src + f->t.off[b->level] + (size_t)(b->row + r) * rb, rb);
        locked = 0;
        ((TpUnlockFn)VT(dst, 17))(dst, b->level);
        if (f->pool0 && !f->stgWhole) {
            void *ss = NULL, *ds = NULL;
            HRESULT h = -1;
            if (((TpkSurfLevelFn)VT(f->stg, 15))(f->stg, b->level, &ss) >= 0 && ss &&
                ((TpkSurfLevelFn)VT(e->tex, 15))(e->tex, b->level, &ds) >= 0 && ds) {
                pt.x = 0, pt.y = (LONG)y0;
                h = ((TpkCopyRectsFn)VT(dev, 28))(dev, ss, b->whole ? NULL : &rc, b->whole ? 0 : 1, ds, b->whole ? NULL : &pt);
            }
            if (ss) TP_RELEASE(ss);
            if (ds) TP_RELEASE(ds);
            if (h < 0) {  // this backend: the staging is filled whole (every band so far is in it), then one UpdateTexture
                f->stgWhole = 1;
                if (!g_tpkNoCopyRects++)
                    Log("texture poke: CopyRects into a DEFAULT texture failed on this backend (hr %08lX): a Pool=1 texture gets its "
                        "staging copy filled over frames, then one UpdateTexture (that step is not split; its time is in the key's "
                        "line)", (DWORD)h);
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (locked) {
            __try {
                ((TpUnlockFn)VT(dst, 17))(dst, b->level);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        }
        sprintf_s(why, whyN, "a fault while copying level %d", b->level);
        ok = 0;
    }
    return ok;
}

// The result once every listed instance had its turn.
static int TpkFlResult(void)
{
    TpkFlight *const f = &g_tpkFl;
    if (f->over) {
        sprintf_s(f->k->why, sizeof f->k->why, "live in more than %d banks: the rest show it at the next load", TPK_INST_MAX);
        return TPK_R_PEND_SIZE;
    }
    if (f->job->action == TPK_ACT_POKE) return TpkKeyResult(f->live + f->spots, f->copied + f->spots);  // v4.1.0 SPOTS: + spots
    return f->copied == f->live ? TPK_R_APPLIED : TPK_R_PEND_SIZE;
}

// One step of the key in flight (game thread, under g_tpLock, inside Interp_OwnBegin / End). 1 = the key is complete (*res).
static int TpkFlStep(void *dev, int *res)
{
    TpkFlight *const f = &g_tpkFl;
    TpkJobKey *const q = f->k;
    TpkLive *e;
    int descFail;
    const BYTE *src;
    TpkBand b;
    char why[96];
    f->stepBytes = 0;
    if (!f->started) return TpkFlBegin(res);
    switch (TpkResetRule(f->resets, g_tpResets, &f->restarts)) {
    case 1:  // a device reset since the (re)start: the live textures again from the first
        f->resets = g_tpResets;
        Log("texture poke: seq %I64u %016I64x: a device reset during its copy: started again (%d of %d)", f->job->seq, q->key,
            f->restarts, TPK_RESTART_MAX);
        TpkFlList();
        return 0;
    case 2:
        TpkFlDropStaging();
        sprintf_s(q->why, sizeof q->why, "device resets kept interrupting its copy: the next load shows it");
        *res = TPK_R_PEND_SIZE;
        return 1;
    }
    if (!f->instOn) {
        if (f->inst >= f->nInst) {
            *res = TpkFlResult();
            return 1;
        }
        TpkFlInstBegin(dev);
        return 0;
    }
    e = TpkFlFind(f->inst, &descFail);
    if (!e && descFail) {  // R371-002: live but its descriptor cannot be read: not copied, the key answers pending:size
        sprintf_s(q->why, sizeof q->why, "a live texture's descriptor could not be read");
        TpkFlInstEnd();
        return 0;
    }
    if (!e || (f->pool0 ? e->pool != 0 : e->pool == 0)) {  // released meanwhile (made again from the overlay / the source): done
        ++f->copied;
        TpkFlInstEnd();
        return 0;
    }
    src = TpkFlSrc(e);
    if (!src) {
        sprintf_s(q->why, sizeof q->why, "the stock data cannot be copied in place");
        TpkFlInstEnd();
        return 0;
    }
    if (!TpkBandNext(&f->t, TpkBandBytes(g_tpkRate[f->pool0], f->slow), &f->cur, &b)) {  // every band is in
        if (f->pool0 && f->stgWhole) {
            HRESULT h = -1;
            __try {
                h = ((TpDevUpdateTexFn)VT(dev, 29))(dev, f->stg, e->tex);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                h = -1;
            }
            if (h >= 0) ++f->copied;
            else sprintf_s(q->why, sizeof q->why, "UpdateTexture to the DEFAULT texture failed (hr %08lX)", (DWORD)h);
        } else
            ++f->copied;
        TpkFlInstEnd();
        return 0;
    }
    why[0] = 0;
    if (!TpkFlBand(dev, e, src, &b, why, sizeof why)) {  // (the bands so far stay; the overlay / source shows whole at the next load)
        strncpy_s(q->why, sizeof q->why, why, _TRUNCATE);
        TpkFlInstEnd();
        return 0;
    }
    f->stepBytes = b.bytes;
    return 0;
}

// The next step's predicted cost (us) for the frame's budget.
static unsigned TpkFlPredict(void)
{
    const TpkFlight *const f = &g_tpkFl;
    if (f->on && f->started && f->instOn) {
        TpkCursor c = f->cur;
        TpkBand b;
        if (TpkBandNext(&f->t, TpkBandBytes(g_tpkRate[f->pool0], f->slow), &c, &b)) return TpkStepUs(g_tpkRate[f->pool0], b.bytes);
        if (f->pool0 && f->stgWhole) return TpkStepUs(g_tpkRate[1], f->stgBytes);  // the one UpdateTexture
    } else if (f->on && f->started && f->inst < f->nInst)
        return TpkStepUs(g_tpkRate[1], 65536);  // an instance's turn (a DEFAULT one makes its staging texture)
    return TPK_STEP_US0;
}

// ---------------------------------------------------------------- the frame end (game thread)
static void TpkSampleDrawn(void *dev, DWORD now)  // the texture bound at stage 0 when the frame ends: "drawn" for the probe
{
    void *tex = NULL;
    int i;
    __try {
        if (((HRESULT(__stdcall *)(void *, DWORD, void **))VT(dev, 60))(dev, 0, &tex) < 0) tex = NULL;
        if (tex) TP_RELEASE(tex);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        tex = NULL;
    }
    if (!tex) return;
    if (g_tpkLiveLast >= 0 && g_tpkLiveLast < g_tpkLiveN && g_tpkLive[g_tpkLiveLast].tex == tex) {
        g_tpkLive[g_tpkLiveLast].drawnTick = now | 1;  // (0 = never drawn)
        return;
    }
    for (i = 0; i < g_tpkLiveN; ++i)
        if (g_tpkLive[i].tex == tex) {
            g_tpkLive[i].drawnTick = now | 1;
            g_tpkLiveLast = i;
            return;
        }
}

static void TpkProbeUpdate(DWORD now)  // once a second: the best live texture for Test Live Preview (BUILD_PLAN_370 P1)
{
    int tries, best = -1, live = 0, i;
    unsigned __int64 bestScore = 0;
    for (tries = 0; tries < 16; ++tries) {
        best = -1, bestScore = 0;
        for (i = 0; i < g_tpkLiveN; ++i) {
            const TpkLive *e = &g_tpkLive[i];
            const unsigned __int64 s = TpkProbeScore(0, e->fmt, e->w, e->h, e->levels, e->drawnTick && now - e->drawnTick < 1000,
                                                    e->madeSeq);
            if (s > bestScore) bestScore = s, best = i;
        }
        if (best < 0) break;
        if (TpkLiveCheck(&g_tpkLive[best])) break;
        g_tpkLive[best] = g_tpkLive[--g_tpkLiveN];  // released: gone, the next best
        g_tpkLiveLast = -1;
        best = -1;
    }
    if (best >= 0)
        for (i = 0; i < g_tpkLiveN; ++i) live += g_tpkLive[i].key == g_tpkLive[best].key;
    EnterCriticalSection(&g_tpkQLock);
    g_tpkProbe.have = best >= 0;
    if (best >= 0) {
        const TpkLive *e = &g_tpkLive[best];
        g_tpkProbe.key = e->key, g_tpkProbe.w = e->w, g_tpkProbe.h = e->h, g_tpkProbe.fmt = e->fmt, g_tpkProbe.levels = e->levels;
        g_tpkProbe.pool = e->pool, g_tpkProbe.drawn = e->drawnTick && now - e->drawnTick < 1000, g_tpkProbe.live = live;
        g_tpkProbe.at = TpkUnixNow();
    }
    LeaveCriticalSection(&g_tpkQLock);
}

static TpkJob *TpkNextJob(void)  // the oldest job not done (under g_tpkQLock)
{
    TpkJob *j;
    for (j = g_tpkJobs; j; j = j->next)
        if (!j->done) return j;
    return NULL;
}

// v3.70 fix 2 (Codex PO370-008): an accepted `revert` of a key cancels the earlier queued pokes of that key, `revert_all` every queued poke
// key (all of them have a lower seq: this job is not queued yet). The key's buffer and its g_tpkHeld bytes are released; its ack stays the
// per-key one the poke would have had in order (applied, then reverted by the later job: same end state). The key the game thread may be
// applying (head job's nextKey) is left (it is picked under g_tpkQLock and applied after the lock is dropped); the revert undoes it in order.
static void TpkCancelPokes(TpKey key, int all)
{
    TpkJob *j, *head;
    int i, n = 0;
    EnterCriticalSection(&g_tpkQLock);
    head = TpkNextJob();
    for (j = g_tpkJobs; j; j = j->next) {
        if (j->done || j->action != TPK_ACT_POKE) continue;
        for (i = j->nextKey; i < j->n; ++i) {
            TpkJobKey *k = &j->k[i];
            if (!TpkCancelable(k->res, k->buf != NULL, k->key == key, all, j == head && i == j->nextKey)) continue;
            VirtualFree(k->buf, 0, MEM_RELEASE);
            InterlockedExchangeAdd(&g_tpkHeld, -(LONG)k->bytes);
            k->buf = NULL;
            k->res = TPK_R_APPLIED;
            sprintf_s(k->why, sizeof k->why, "dropped unapplied: a later %s came first (same end state)", all ? "revert_all" : "revert");
            ++n;
        }
    }
    LeaveCriticalSection(&g_tpkQLock);
    if (n) Log("texture poke: %d queued poke key(s) dropped by a later %s", n, all ? "revert_all" : "revert");
}

// ---------------------------------------------------------------- v3.74.0 RM374: the remake at a room load (poke_sim.h rule 12)
// 0x4F0AF8 (enemies.inc EnmWrap, RoomInitLoad): a room load happened; the next frame end runs the sweep.
static void TpkRoomLoad(void)
{
    if (!g_tpkOn) return;
    g_tpkRoomSeen = 1;
    if (g_tpkRemakeOn) g_tpkRoomMark = 1;
}

// One live texture given back as the game's own release does it (0x417170 / 0x4172C0: Release + erase; texreset_sim.h rule 3: a
// NULL slot is "not created yet", every reader makes the texture again at its next use, through the hooks). Only while the
// game's list holds it under a slot that names it (TpkLiveCheck just said so). Our own tables forget it: the Pool=1 refill list
// here, the custom layer's live set and Route C in TpkFrameEnd once g_tpLock is left (they have their own lock). 1 = released.
static int TpkRetire(TpkLive *e)
{
    void *const tex = e->tex;
    int ok = 0, i;
    __try {
        TpNode *n = TpMapFind(e->map, tex);
        if (n && n->val && *n->val == tex) {
            void **const slot = n->val;
            TpMapErase(e->map, n);
            *slot = NULL;
            TP_RELEASE(tex);
            ok = 1;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ok = 0;
    }
    if (!ok) return 0;
    for (i = 0; i < g_tpDefN;)
        if (g_tpDef[i].tex == tex) g_tpDef[i] = g_tpDef[--g_tpDefN];
        else ++i;
    return 1;
}

// The first frame end after a room load (game thread, under g_tpLock, the device not lost): every key still pending gets its
// stale live textures released; the entry goes (what is made from now on comes through the hooks). The key in flight keeps its
// entry: its result decides when its copy ends.
#define TPK_GONE_MAX 256  // textures released at one room load (more: their keys keep their entry for the next room load)
static void *g_tpkGone[TPK_GONE_MAX];
static int g_tpkGoneN;
static void TpkRemakeSweep(void)
{
    char names[8 * 18 + 8];
    int i, x, keys = 0, tex = 0, failed = 0, o = 0;
    names[0] = 0;
    for (i = 0; i < g_tpkRemake.n;) {
        const TpKey key = g_tpkRemake.key[i];
        const unsigned seq = g_tpkRemake.seq[i];
        int hit = 0, cut = 0, bad = 0;
        if (g_tpkFl.on && g_tpkFl.k->key == key) { ++i; continue; }
        for (x = 0; x < g_tpkLiveN;) {
            TpkLive *e = &g_tpkLive[x];
            if (e->key != key || !TpkRemakeDue(seq, e->madeSeq)) { ++x; continue; }
            if (!TpkLiveCheck(e)) {  // released by the game meanwhile: gone from the table
                g_tpkLive[x] = g_tpkLive[--g_tpkLiveN];
                continue;
            }
            if (g_tpkGoneN >= TPK_GONE_MAX) { cut = 1; break; }
            if (!TpkRetire(e)) { ++failed, ++bad, ++x; continue; }
            g_tpkGone[g_tpkGoneN++] = e->tex;
            g_tpkLive[x] = g_tpkLive[--g_tpkLiveN];
            ++hit;
        }
        g_tpkLiveLast = -1;
        if (hit) {
            if (keys < 8) o += sprintf_s(names + o, sizeof names - o, "%s%016I64x", keys ? ", " : "", key);
            ++keys, tex += hit;
        }
        if (cut || bad) ++i;  // the rest of this key at the next room load (Codex RM374-001: also a texture that could not be released)
        else TpkRemakeDrop(&g_tpkRemake, i);  // (the last entry is now at i)
    }
    if (failed) {  // Codex RM374-001: the entry stays, so the line is said at most three times a session
        static int s_said;
        if (s_said >= 3) failed = 0;
        else ++s_said;
    }
    if (!keys && !failed) return;
    InterlockedExchangeAdd(&g_tpkRemade, tex);
    InterlockedIncrement(&g_tpkRemakeLoads);
    Log("texture poke: %d key(s) still pending after this room load: %s%s: %d live texture(s) the game kept loaded released, made "
        "again at their next draw (from the poke, or from the layers below after a revert)%s", keys, names, keys > 8 ? ", ..." : "",
        tex, failed ? "; ANOMALY: some could not be released (tried again at the next room load)" : "");
}

// FrameEndC (0x415202): the probe, then the queued keys within the frame's budget.
static void TpkFrameEnd(void)
{
    void *const dev = (void *)DEV;
    const DWORD now = GetTickCount();
    LARGE_INTEGER q0, qf, q;
    int steps = 0, wake = 0;
    if (!g_tpkOn || !dev) return;
    InterlockedIncrement(&g_tpkFrames);
    EnterCriticalSection(&g_tpLock);
    TpkSampleDrawn(dev, now);
    if (now - g_tpkProbeTick >= 1000) {
        g_tpkProbeTick = now;
        TpkProbeUpdate(now);
    }
    LeaveCriticalSection(&g_tpLock);
    if (!g_tpkJobs && !g_tpkRoomMark) return;
    __try {
        if (((HRESULT(__stdcall *)(void *))VT(dev, 3))(dev) != 0) return;  // TestCooperativeLevel: the device is lost now
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return;
    }
    if (g_tpkRoomMark) {  // v3.74.0 RM374: the first frame end after a room load (kept while the device is lost)
        g_tpkRoomMark = 0;
        EnterCriticalSection(&g_tpLock);
        g_tpkGoneN = 0;
        if (g_tpkRemake.n) TpkRemakeSweep();
        LeaveCriticalSection(&g_tpLock);
        while (g_tpkGoneN) {  // the custom layer's live set (its bytes back) and Route C forget the released ones (own lock)
            void *const t = g_tpkGone[--g_tpkGoneN];
            if (g_cuLive.n) CuBankForget(t);
            CuReplForget(t);
        }
        if (!g_tpkJobs) return;
    }
    QueryPerformanceFrequency(&qf);
    QueryPerformanceCounter(&q0);
    for (;;) {  // v3.71.0 P2 PS371: steps of the key in flight (one key at a time, in request order) within TPK_FRAME_US
        TpkFlight *const f = &g_tpkFl;
        unsigned us, stepUs;
        int res = TPK_R_QUEUED, fin;
        if (!f->on) {  // the next key: the oldest job's next queued key
            TpkJob *j;
            EnterCriticalSection(&g_tpkQLock);
            j = TpkNextJob();
            // v3.70 Codex PO370-003: a revert_all's keys are listed by the watcher at receipt (TpkPollRequest, from the projected
            // overlay = what the overlay holds once every earlier job is applied = what it holds when this job starts)
            if (j) j->started = 1;
            while (j && j->nextKey < j->n && j->k[j->nextKey].res != TPK_R_QUEUED) ++j->nextKey;  // refused at the check (or dropped)
            if (j && j->nextKey >= j->n) {
                j->done = 1, wake = 1;
                LeaveCriticalSection(&g_tpkQLock);
                continue;
            }
            if (j) {
                memset(f, 0, sizeof *f);
                f->on = 1, f->job = j, f->k = &j->k[j->nextKey];  // stays the head job's nextKey until complete (TpkCancelPokes skips it)
            }
            LeaveCriticalSection(&g_tpkQLock);
            if (!j) break;
        }
        QueryPerformanceCounter(&q);
        us = (unsigned)((q.QuadPart - q0.QuadPart) * 1000000 / qf.QuadPart);
        if (!TpkStepAllow(steps, us, TpkFlPredict())) break;
        EnterCriticalSection(&g_tpLock);
        Interp_OwnBegin();  // (our copies are not the frame's draws: interp neither records nor replays them)
        fin = TpkFlStep(dev, &res);
        Interp_OwnEnd();
        {
            const LONG h = g_tpkHeld;
            const unsigned __int64 m = (unsigned __int64)(h > 0 ? (unsigned)h : 0u) + g_tpkOvBytes;
            if (m > g_tpkMemHigh) g_tpkMemHigh = m;
        }
        LeaveCriticalSection(&g_tpLock);
        QueryPerformanceCounter(&q);
        stepUs = (unsigned)((q.QuadPart - q0.QuadPart) * 1000000 / qf.QuadPart) - us;
        ++steps;
        if (stepUs > g_tpkWorstStepUs) g_tpkWorstStepUs = stepUs;
        // v3.72 ST372 (Codex N03): the first step of a frame is admitted whatever the target, so the target is not a cap: its overrun is measured
        if (!steps && stepUs > TPK_FRAME_US && stepUs - TPK_FRAME_US > g_tpkFirstOverUs) g_tpkFirstOverUs = stepUs - TPK_FRAME_US;
        if (f->stepBytes) {  // a band: the rate of its pool, and the over-cap count (TpkBandBytes: whole levels after TPK_SLOW_STEPS)
            g_tpkRate[f->pool0] = TpkRateUpdate(g_tpkRate[f->pool0], f->stepBytes, stepUs);
            if (stepUs > TPK_FRAME_US && ++f->slow == TPK_SLOW_STEPS)
                Log("texture poke: seq %I64u %016I64x: %d band(s) above %u us whatever their size (%s): whole levels for the rest of "
                    "this key", f->job->seq, f->k->key, TPK_SLOW_STEPS, TPK_FRAME_US, f->pool0 ? "DEFAULT" : "MANAGED");
        }
        if (f->frameNo != g_tpkFrames) f->frameNo = g_tpkFrames, f->frameUs = 0, ++f->frames;
        f->frameUs += stepUs, f->totalUs += stepUs;
        if (f->frameUs > f->worstUs) f->worstUs = f->frameUs;
        if (fin) {  // complete: the result, the next key (the job is done when its last key is)
            EnterCriticalSection(&g_tpkQLock);
            f->k->ms = (float)f->totalUs / 1000.0f, f->k->frames = f->frames, f->k->worst = (float)f->worstUs / 1000.0f;
            f->k->steps = f->steps + 1;
            f->k->res = res;
            ++f->job->nextKey;
            LeaveCriticalSection(&g_tpkQLock);
            if (f->frames > 1) InterlockedIncrement(&g_tpkSplitKeys);
            if (g_tpkRemakeOn) {  // v3.74.0 RM374: pending:size -> released and made again at the next room load (poke_sim.h rule 12)
                int full;
                EnterCriticalSection(&g_tpLock);
                full = TpkRemakeNote(&g_tpkRemake, f->k->key, res, g_tpkMadeSeq) < 0;
                LeaveCriticalSection(&g_tpLock);
                if (full && !g_tpkRemakeFullLogged++)
                    Log("texture poke: more than %d keys wait for a room load: the further ones show after a game restart if the "
                        "game keeps their texture loaded", TPK_REMAKE_MAX);
            }
            f->on = 0;
        } else
            ++f->steps;
    }
    QueryPerformanceCounter(&q);
    {
        const unsigned fu = (unsigned)((q.QuadPart - q0.QuadPart) * 1000000 / qf.QuadPart);
        if (steps && fu > g_tpkWorstUs) g_tpkWorstUs = fu;
    }
    if (wake) SetEvent(g_tpkWake);
}

// ---------------------------------------------------------------- the watcher thread (files only)
static TpkReq g_tpkReq;      // watcher only
static TpkProj g_tpkProj;    // watcher only: the overlay as it will be once every queued job is applied
static unsigned __int64 g_tpkLastSeq;
static FILETIME g_tpkReqTime;
static DWORD g_tpkReqSize;
static char g_tpkAck[TPK_MAX_KEYS * 48 + 256];

static void TpkPath(char *out, size_t n, const char *name) { sprintf_s(out, n, "%s\\%s", g_tpkDir, name); }

static int TpkWriteFile(const char *name, const char *text, int len)  // .tmp + rename; 1 = done
{
    char path[MAX_PATH], tmp[MAX_PATH];
    HANDLE f;
    DWORD put = 0;
    int i;
    TpkPath(path, sizeof path, name);
    sprintf_s(tmp, sizeof tmp, "%s.tmp", path);
    f = U8CreateFile(tmp, GENERIC_WRITE, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL);  // v3.75 E3-08: g_tpkDir may be UTF-8
    if (f == INVALID_HANDLE_VALUE) return 0;
    WriteFile(f, text, (DWORD)len, &put, NULL);
    CloseHandle(f);
    if (put != (DWORD)len) {
        U8DeleteFile(tmp);
        return 0;
    }
    for (i = 0; i < 10; ++i) {  // a reader may hold the old file a moment
        if (U8MoveFileEx(tmp, path, MOVEFILE_REPLACE_EXISTING)) return 1;
        Sleep(20);
    }
    U8DeleteFile(tmp);
    return 0;
}

// ---------------------------------------------------------------- v3.118.0 PAINT: "Paint this" of the editor in the game (editor.inc EdePaint)
// The editor asks TpkPaintState which words it shows, and TpkPaintWrite writes game_view.ini beside session.ini: where the player looks, what the
// pointer's ray meets, which file the room is, which pictures are loaded. The Studio opens the same place; its strokes come back as pokes, as ever.
#define TPK_ROOMINFO 0x4F6E30   // RoomGetInfo(): the current room's row of the room table (words: 0 = the room's own file); NULL = no table
#define TPK_FILEENTRY 0x573440  // FileGetTableEntry(id): { name, size, bank }
#define TPK_FILES 729u          // the file table's length
#define TPK_VARIANT (*(const volatile int *)0xFD5AB0)  // the version of the room (only in Room 302 and the holes: TpkRoomRow)
static volatile LONG g_tpkStudio = TPK_PV_OLD;  // what studio.ini says (TPK_PV_*; the watcher, every 2 s)
static unsigned __int64 g_tpkViewSeq;           // the last one written (game thread)

static void TpkReadStudio(void)
{
    char path[MAX_PATH], text[TPK_STUDIO_MAX];
    WIN32_FILE_ATTRIBUTE_DATA fa;
    HANDLE f;
    DWORD got = 0;
    TpkPath(path, sizeof path, "studio.ini");
    if (!U8GetAttrEx(path, &fa)) { InterlockedExchange(&g_tpkStudio, TPK_PV_OLD); return; }
    f = U8CreateFile(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, OPEN_EXISTING, 0);
    if (f == INVALID_HANDLE_VALUE) return;      // (being replaced: the next time)
    if (fa.nFileSizeHigh || fa.nFileSizeLow > sizeof text || !ReadFile(f, text, sizeof text, &got, NULL)) got = 0;
    CloseHandle(f);
    InterlockedExchange(&g_tpkStudio, TpkStudioSays(text, got, TpkUnixNow()));
}
static int TpkPaintState(void) { return g_tpkOn && g_tpkThread ? (int)g_tpkStudio : TPK_PV_NONE; }

static void TpkRoomBank(char *out, size_t cap)  // "" = not known
{
    out[0] = 0;
    __try {
        const unsigned *const row = ((const unsigned *(__cdecl *)(void))TPK_ROOMINFO)();
        if (row && (row[0] & 0xFF00F000u) == 0xF000F000u && (row[0] & 0xFFFu) < TPK_FILES) {
            const char *const *const e = ((const char *const *(__cdecl *)(unsigned))TPK_FILEENTRY)(row[0]);
            if (e && *e) TpkBankName(*e, out, cap);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        out[0] = 0;
    }
}
// Game thread, once a press. 1 = written.
static int TpkPaintWrite(TpkView *v)
{
    char game[MAX_PATH], bank[32], *s;
    TpKey *k;
    FILETIME ft;
    ULARGE_INTEGER u;
    LARGE_INTEGER t0, t1, fq;
    size_t gl;
    int i, n = 0, len, ok = 0;
    QueryPerformanceCounter(&t0);
    strcpy_s(game, sizeof game, g_dir);
    gl = strlen(game);
    while (gl && game[gl - 1] == '\\') game[--gl] = 0;
    TpkRoomBank(bank, sizeof bank);
    GetSystemTimeAsFileTime(&ft);
    u.LowPart = ft.dwLowDateTime, u.HighPart = ft.dwHighDateTime;
    v->seq = (u.QuadPart - 116444736000000000ull) / 10000ull;
    if (v->seq <= g_tpkViewSeq) v->seq = g_tpkViewSeq + 1;
    v->game = game, v->bank = bank, v->variant = TpkRoomRow(v->stage, v->room, TPK_VARIANT);
    EnterCriticalSection(&g_tpLock);
    k = (TpKey *)malloc((size_t)(g_tpkLiveN + 1) * sizeof *k);
    for (i = 0; k && i < g_tpkLiveN; ++i)
        if (TpkLiveCheck(&g_tpkLive[i])) k[n++] = g_tpkLive[i].key;
    LeaveCriticalSection(&g_tpLock);
    s = k ? (char *)malloc(TPK_VIEW_HEAD + (size_t)n * TPK_VIEW_LINE) : NULL;
    if (s && (len = TpkViewText(s, TPK_VIEW_HEAD + (size_t)n * TPK_VIEW_LINE, v, k, n)) != 0 && TpkWriteFile("game_view.ini", s, len)) ok = 1, g_tpkViewSeq = v->seq;
    QueryPerformanceCounter(&t1), QueryPerformanceFrequency(&fq);
    LogV("paint this: %s: stage %d room %d half %d version %d (%s), eye %.0f %.0f %.0f, %s, %d picture(s) loaded, %.1f ms", ok ? "game_view.ini written" : "game_view.ini could NOT be written",
         v->stage, v->room, v->half, v->variant, bank[0] ? bank : "file not known", v->eye[0], v->eye[1], v->eye[2], v->hasHit ? "the ray meets the room" : "the ray meets nothing", n, (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)(fq.QuadPart ? fq.QuadPart : 1));
    free(s), free(k);
    return ok;
}

static void TpkWriteSession(void)
{
    char s[2400];  // v3.72 ST372: 1600 + the [Overlay] section (24 keys)
    char game[MAX_PATH];
    int o;
    size_t gl;
    strcpy_s(game, sizeof game, g_dir);
    gl = strlen(game);
    while (gl && game[gl - 1] == '\\') game[--gl] = 0;
    o = sprintf_s(s, sizeof s,
                  "[Session]\r\nprotocol=%d\r\ngame=%s\r\npid=%lu\r\nheartbeat=%lu\r\nbuild=%s\r\n\r\n"
                  "[Capabilities]\r\nactions=poke,revert,revert_all\r\nformats=DXT1,DXT3,DXT5,A8R8G8B8,X8R8G8B8\r\nmax_mb=%u\r\n"
                  "resize=0\r\nremake=%d\r\npaint_view=%d\r\nspots=%d\r\nwhy=\r\n\r\n[Probe]\r\n",  // v3.74.0 RM374: remake=1: a pending:size key shows at the next room load also when the game keeps its texture loaded
                  TPK_PROTOCOL, game, GetCurrentProcessId(), TpkUnixNow(), SH4WM_VERSION, g_tpkMaxMB, g_tpkRemakeOn && EnmRoomHookIn(), EdeOffered() != 0, SpotOffered());  // v3.118.0 PAINT: paint_view=1: the editor in the game writes game_view.ini  // v4.1.0 SPOTS: spots=1: .spot files are read (custom\<pack>\spots), and a poke of a spot's picture shows at once
    EnterCriticalSection(&g_tpkQLock);
    if (g_tpkProbe.have)
        o += sprintf_s(s + o, sizeof s - o, "key=%016I64x\r\nwidth=%lu\r\nheight=%lu\r\nformat=%s\r\nlevels=%lu\r\npool=%s\r\n"
                                            "drawn=%d\r\nlive=%d\r\nat=%lu\r\n",
                       g_tpkProbe.key, g_tpkProbe.w, g_tpkProbe.h, TpFmtName(g_tpkProbe.fmt), g_tpkProbe.levels,
                       g_tpkProbe.pool == 0 ? "DEFAULT" : g_tpkProbe.pool == 1 ? "MANAGED" : "SYSTEMMEM", g_tpkProbe.drawn,
                       g_tpkProbe.live, g_tpkProbe.at);
    else
        o += sprintf_s(s + o, sizeof s - o, "key=\r\nwhy=no bank texture is live yet: load a save\r\n");
    LeaveCriticalSection(&g_tpkQLock);
    {   // v3.72 ST372 (Codex N01): the keys the overlay holds now (resident or waiting for the texture to load): count, then up to 24
        int i, n;
        while (InterlockedExchange(&g_tpkOvSnapLock, 1)) Sleep(0);
        n = g_tpkOvSnapN;
        o += sprintf_s(s + o, sizeof s - o, "\r\n[Overlay]\r\ncount=%d\r\nkeys=", n);
        for (i = 0; i < n && i < TPK_OVSNAP; ++i)
            o += sprintf_s(s + o, sizeof s - o, "%s%016I64x", i ? "," : "", g_tpkOvSnap[i]);
        o += sprintf_s(s + o, sizeof s - o, "\r\n");
        InterlockedExchange(&g_tpkOvSnapLock, 0);
    }
    TpkWriteFile("session.ini", s, o);
}

// The ack of job j (or of a request refused before it was queued: j NULL, from g_tpkReq).
static void TpkWriteAck(const TpkJob *j, int busy)
{
    static TpKey keys[TPK_MAX_KEYS];
    static int valid[TPK_MAX_KEYS], res[TPK_MAX_KEYS];
    static char text[TPK_MAX_KEYS][24];
    int i, n, len;
    if (j) {
        EnterCriticalSection(&g_tpkQLock);
        n = j->n;
        for (i = 0; i < n; ++i) {
            keys[i] = j->k[i].key, valid[i] = j->k[i].valid, res[i] = j->k[i].res;
            memcpy(text[i], j->k[i].text, sizeof text[i]);
        }
        LeaveCriticalSection(&g_tpkQLock);
        len = TpkAckFormat(g_tpkAck, sizeof g_tpkAck, j->seq, 1, j->action, 0, GetCurrentProcessId(), keys, valid,
                          (const char(*)[24])text, res, n, busy);
    } else {
        n = g_tpkReq.n;
        for (i = 0; i < n; ++i) {
            keys[i] = g_tpkReq.k[i].key, valid[i] = g_tpkReq.k[i].valid, res[i] = g_tpkReq.k[i].result;
            memcpy(text[i], g_tpkReq.k[i].text, sizeof text[i]);
        }
        len = TpkAckFormat(g_tpkAck, sizeof g_tpkAck, g_tpkReq.seq, g_tpkReq.hasSeq, g_tpkReq.action, g_tpkReq.invalid,
                          GetCurrentProcessId(), keys, valid, (const char(*)[24])text, res, n, 0);
    }
    if (len <= 0 || !TpkWriteFile("ack.ini", g_tpkAck, len))
        Log("texture poke: ANOMALY: ack.ini could not be written in %s", g_tpkDir);
}

static const char *TpkActName(int a)
{
    return a == TPK_ACT_POKE ? "poke" : a == TPK_ACT_REVERT ? "revert" : a == TPK_ACT_REVERT_ALL ? "revert_all" : "?";
}

static void TpkLogJob(const TpkJob *j, DWORD now)  // one line per key (the first 20), then the request's line
{
    int i, ap = 0, pe = 0, rf = 0;
    for (i = 0; i < j->n; ++i) {
        const TpkJobKey *k = &j->k[i];
        if (k->res == TPK_R_APPLIED) ++ap;
        else if (TpkIsRefused(k->res)) ++rf;
        else ++pe;
        if (i < 20) {
            if (k->valid)
                Log("texture poke: seq %I64u %s %016I64x: %s (%.2f ms in %u frame(s), %u step(s), worst frame %.2f ms)%s%s", j->seq,
                    TpkActName(j->action), k->key, TpkResultText(k->res), k->ms, k->frames, k->steps, k->worst, k->why[0] ? ": " : "",
                    k->why);  // v3.71.0 P2 PS371: the frames used
            else
                Log("texture poke: seq %I64u %s \"%s\": %s", j->seq, TpkActName(j->action), k->text, TpkResultText(k->res));
        }
    }
    InterlockedExchangeAdd(&g_tpkApplied, ap);
    InterlockedExchangeAdd(&g_tpkPending, pe);
    InterlockedExchangeAdd(&g_tpkRefused, rf);
    Log("texture poke: seq %I64u %s: %d key(s) applied, %d pending, %d refused%s; acked %lu ms after the request was read",
        j->seq, TpkActName(j->action), ap, pe, rf, j->n > 20 ? " (the first 20 named above)" : "", now - j->queuedTick);
}

// Reads one poke key's file into the watcher's memory and checks it (poke_sim.h TpkCheckFile). The result, *buf on success.
static int TpkLoadKey(TpkJobKey *jk, const TpkKeyReq *q)
{
    char path[MAX_PATH];
    HANDLE f;
    LARGE_INTEGER fs;
    DWORD got = 0;
    BYTE *b;
    int r;
    if (!q->hasFile) return TPK_R_REF_MD5;
    sprintf_s(path, sizeof path, "%s\\%016I64x.dds", g_tpkDir, q->key);
    f = U8CreateFile(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, OPEN_EXISTING,
                    FILE_FLAG_SEQUENTIAL_SCAN);
    if (f == INVALID_HANDLE_VALUE) {
        sprintf_s(jk->why, sizeof jk->why, "cannot open %016I64x.dds (error %lu)", q->key, GetLastError());
        return TPK_R_REF_BYTES;
    }
    if (!GetFileSizeEx(f, &fs) || (unsigned __int64)fs.QuadPart != q->bytes) {
        CloseHandle(f);
        sprintf_s(jk->why, sizeof jk->why, "the file has %I64d bytes, [Files] says %I64u", fs.QuadPart, q->bytes);
        return TPK_R_REF_BYTES;
    }
    if ((unsigned __int64)fs.QuadPart > (unsigned __int64)g_tpkMaxMB * 1048576u) {
        CloseHandle(f);
        sprintf_s(jk->why, sizeof jk->why, "%.1f MB is above PokeMaxMB %u", (double)fs.QuadPart / 1048576.0, g_tpkMaxMB);
        return TPK_R_REF_MEMORY;
    }
    // v3.70 fix 2 (Codex PO370-001): the file's bytes are reserved against g_tpkHeld BEFORE VirtualAlloc / ReadFile; every failure path
    // below gives them back. v3.71.0 P2 PS371: the game thread reserves the DEFAULT staging copy too, so the reservation is one
    // compare-and-swap (TpkHeldTryAdd), not a check then an add.
    if (!TpkHeldTryAdd((unsigned __int64)fs.QuadPart)) {  // v3.71.0 P2 PS371: compare-and-swap (the game thread reserves staging too)
        CloseHandle(f);
        sprintf_s(jk->why, sizeof jk->why, "the queued pokes already hold %.1f MB (PokeMaxMB %u): no frame end has applied them yet",
                  (double)(unsigned)g_tpkHeld / 1048576.0, g_tpkMaxMB);
        return TPK_R_REF_MEMORY;
    }
    b = (BYTE *)VirtualAlloc(NULL, (SIZE_T)fs.QuadPart, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!b) {
        CloseHandle(f);
        InterlockedExchangeAdd(&g_tpkHeld, -(LONG)fs.QuadPart);
        sprintf_s(jk->why, sizeof jk->why, "no memory for %.1f MB", (double)fs.QuadPart / 1048576.0);
        return TPK_R_REF_MEMORY;
    }
    if (!ReadFile(f, b, (DWORD)fs.QuadPart, &got, NULL) || got != (DWORD)fs.QuadPart) {
        CloseHandle(f);
        VirtualFree(b, 0, MEM_RELEASE);
        InterlockedExchangeAdd(&g_tpkHeld, -(LONG)fs.QuadPart);
        sprintf_s(jk->why, sizeof jk->why, "read failed (error %lu)", GetLastError());
        return TPK_R_REF_BYTES;
    }
    CloseHandle(f);
    r = TpkCheckFile(q, b, got, &jk->t);
    if (r != TPK_R_QUEUED) {
        if (r == TPK_R_REF_DDS || r == TPK_R_REF_FORMAT) {
            TpDds t;
            const char *e = TpDdsParse(b, got, &t);
            sprintf_s(jk->why, sizeof jk->why, "%s", e ? e : "not a usable DDS");
        } else if (r == TPK_R_REF_MD5)
            sprintf_s(jk->why, sizeof jk->why, "its md5 is not the one [Files] names");
        VirtualFree(b, 0, MEM_RELEASE);
        InterlockedExchangeAdd(&g_tpkHeld, -(LONG)fs.QuadPart);  // v3.70 fix 2 (PO370-001)
        return r;
    }
    jk->buf = b;
    jk->bytes = got;
    return TPK_R_QUEUED;
}

// v3.70 Codex PO370-003: a revert key's installed <key>.dds, read here on the watcher thread (the file's name is the key's; the
// game thread's table of installed keys is not read from this thread). The held-memory cap applies (PO370-001).
static void TpkPreloadRevert(TpkJobKey *k)
{
    char path[MAX_PATH], why[96];
    WIN32_FILE_ATTRIBUTE_DATA fa;
    sprintf_s(path, sizeof path, "%s\\%016I64x.dds", g_texDir, k->key);
    if (!g_texPack || !U8GetAttrEx(path, &fa)) return;  // no installed file: the stock data
    if (fa.nFileSizeHigh || !TpkHeldTryAdd(fa.nFileSizeLow)) {  // v3.71.0 P2 PS371: reserved first (compare-and-swap)
        k->fstate = 2;
        return;
    }
    if (TpLoadFile(k->key, &k->fbuf, &k->ft, why, sizeof why)) {
        k->fbytes = fa.nFileSizeLow;
        k->fstate = 1;
    } else {
        InterlockedExchangeAdd(&g_tpkHeld, -(LONG)fa.nFileSizeLow);
        k->fstate = 2;
    }
}

static void TpkFreeJob(TpkJob *j)
{
    int i;
    for (i = 0; i < j->n; ++i) {
        if (j->k[i].buf) {
            VirtualFree(j->k[i].buf, 0, MEM_RELEASE);
            InterlockedExchangeAdd(&g_tpkHeld, -(LONG)j->k[i].bytes);  // v3.70 Codex PO370-001
        }
        if (j->k[i].fbuf) {
            VirtualFree(j->k[i].fbuf, 0, MEM_RELEASE);
            InterlockedExchangeAdd(&g_tpkHeld, -(LONG)j->k[i].fbytes);
        }
    }
    free(j);
}

// request.ini, when it changed: parsed, checked, queued or refused.
static void TpkPollRequest(DWORD now)
{
    char path[MAX_PATH];
    static char text[TPK_REQ_MAX_BYTES + 1];
    WIN32_FILE_ATTRIBUTE_DATA fa;
    HANDLE f;
    DWORD got = 0;
    TpkJob *j;
    int i, acc = 0;
    TpkPath(path, sizeof path, "request.ini");
    if (!U8GetAttrEx(path, &fa)) return;
    if (!CompareFileTime(&fa.ftLastWriteTime, &g_tpkReqTime) && fa.nFileSizeLow == g_tpkReqSize) return;
    f = U8CreateFile(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, OPEN_EXISTING, 0);
    if (f == INVALID_HANDLE_VALUE) return;  // (being replaced: the next poll)
    if (fa.nFileSizeHigh || fa.nFileSizeLow > TPK_REQ_MAX_BYTES) got = 0;
    else if (!ReadFile(f, text, TPK_REQ_MAX_BYTES, &got, NULL)) got = 0;
    CloseHandle(f);
    g_tpkReqTime = fa.ftLastWriteTime, g_tpkReqSize = fa.nFileSizeLow;
    TpkParseRequest(text, got, &g_tpkReq);
    if (g_tpkReq.hasSeq && !TpkSeqIsNew(g_tpkReq.seq, g_tpkLastSeq)) return;  // handled already (or before this session)
    InterlockedIncrement(&g_tpkReqs);
    if (g_tpkReq.hasSeq) g_tpkLastSeq = g_tpkReq.seq;
    if (g_tpkReq.invalid) {
        InterlockedIncrement(&g_tpkRefused);
        Log("texture poke: request.ini%s refused: %s", g_tpkReq.hasSeq ? "" : " (no seq)", g_tpkReq.why);
        TpkWriteAck(NULL, 0);
        return;
    }
    j = (TpkJob *)calloc(1, sizeof *j);
    if (!j) {
        g_tpkReq.invalid = 1;
        Log("texture poke: seq %I64u refused: no memory for the request", g_tpkReq.seq);
        TpkWriteAck(NULL, 0);
        return;
    }
    j->seq = g_tpkReq.seq, j->action = g_tpkReq.action, j->queuedTick = now;
    if (j->action == TPK_ACT_REVERT_ALL) {  // its keys: the projected overlay's (v3.70 Codex PO370-003: listed here, not by the game thread)
        for (i = 0; i < g_tpkProj.n && j->n < TPK_MAX_KEYS; ++i) {
            TpkJobKey *k = &j->k[j->n++];
            k->key = g_tpkProj.key[i], k->valid = 1, k->res = TPK_R_QUEUED;
            TpkPreloadRevert(k);
        }
        TpkProjClear(&g_tpkProj);
        TpkCancelPokes(0, 1);  // v3.70 fix 2 (Codex PO370-008)
    }
    for (i = 0; i < g_tpkReq.n; ++i) {
        const TpkKeyReq *q = &g_tpkReq.k[i];
        TpkJobKey *k = &j->k[j->n++];
        k->key = q->key, k->valid = q->valid, k->res = q->result;
        memcpy(k->text, q->text, sizeof k->text);
        if (!q->valid) continue;
        if (TpkExcluded(q->key)) {
            k->res = TPK_R_REF_EXCLUDE;
            sprintf_s(k->why, sizeof k->why, "a key of exclude.txt (Playable Eileen writes this texture live)");
            continue;
        }
        if (j->action == TPK_ACT_POKE) {
            k->res = TpkLoadKey(k, q);
            // v3.70 fix 2 (Codex PO370-001): TpkLoadKey already reserved the file's bytes in g_tpkHeld; a queue refusal gives them back
            if (k->res == TPK_R_QUEUED && !TpkProjPoke(&g_tpkProj, q->key, k->bytes, g_tpkMaxMB)) {
                VirtualFree(k->buf, 0, MEM_RELEASE);
                InterlockedExchangeAdd(&g_tpkHeld, -(LONG)k->bytes);
                k->buf = NULL;
                k->res = TPK_R_REF_MEMORY;
                sprintf_s(k->why, sizeof k->why, "the overlay would pass PokeMaxMB %u (%.1f MB held or queued)", g_tpkMaxMB,
                          (double)g_tpkProj.total / 1048576.0);
            }
        } else {
            TpkProjRevert(&g_tpkProj, q->key);
            TpkPreloadRevert(k);
            if (j->action == TPK_ACT_REVERT) TpkCancelPokes(q->key, 0);  // v3.70 fix 2 (Codex PO370-008)
        }
        if (k->res == TPK_R_QUEUED) ++acc;
    }
    if (j->action != TPK_ACT_REVERT_ALL && !acc) {  // nothing accepted: the final ack now
        j->done = 1;
        TpkWriteAck(j, 0);
        TpkLogJob(j, now);
        TpkFreeJob(j);
        return;
    }
    EnterCriticalSection(&g_tpkQLock);
    if (!g_tpkJobs) g_tpkJobs = j;
    else {
        TpkJob *t = g_tpkJobs;
        while (t->next) t = t->next;
        t->next = j;
    }
    LeaveCriticalSection(&g_tpkQLock);
}

// The jobs: a done one gets its final ack and goes; a waiting one its busy ack once.
static void TpkPollJobs(DWORD now)
{
    for (;;) {
        TpkJob *j, *prev = NULL, *done = NULL, *busy = NULL;
        EnterCriticalSection(&g_tpkQLock);
        for (j = g_tpkJobs; j; prev = j, j = j->next) {
            if (j->done) {
                if (prev) prev->next = j->next;
                else g_tpkJobs = j->next;
                done = j;
                break;
            }
            if (TpkBusyDue(j->queuedTick, now, 0, j->busyAcked)) {
                j->busyAcked = 1;
                busy = j;
                break;
            }
        }
        LeaveCriticalSection(&g_tpkQLock);
        if (done) {
            TpkWriteAck(done, 0);
            TpkLogJob(done, GetTickCount());
            TpkFreeJob(done);
            continue;
        }
        if (busy) {
            InterlockedIncrement(&g_tpkBusy);
            TpkWriteAck(busy, 1);
            Log("texture poke: seq %I64u %s: no frame end applied it within 2 s (a movie, a load, a lost device): "
                "status=pending, pending:busy; the final ack follows", busy->seq, TpkActName(busy->action));
            continue;
        }
        break;
    }
}

static DWORD WINAPI TpkWatch(void *unused)
{
    char path[MAX_PATH];
    DWORD lastBeat = 0;
    int first = 1;
    (void)unused;
    // REFINED_ANSWER 2: a request.ini of an earlier session is handled already (no ack for it)
    {
        WIN32_FILE_ATTRIBUTE_DATA fa;
        TpkPath(path, sizeof path, "request.ini");
        if (U8GetAttrEx(path, &fa)) {
            static char text[TPK_REQ_MAX_BYTES + 1];
            HANDLE f = U8CreateFile(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                   OPEN_EXISTING, 0);
            DWORD got = 0;
            if (f != INVALID_HANDLE_VALUE) {
                if (!fa.nFileSizeHigh && fa.nFileSizeLow <= TPK_REQ_MAX_BYTES && !ReadFile(f, text, TPK_REQ_MAX_BYTES, &got, NULL))
                    got = 0;
                CloseHandle(f);
            }
            TpkParseRequest(text, got, &g_tpkReq);
            g_tpkReqTime = fa.ftLastWriteTime, g_tpkReqSize = fa.nFileSizeLow;
            if (g_tpkReq.hasSeq) g_tpkLastSeq = g_tpkReq.seq;
            Log("texture poke: request.ini of an earlier session (seq %I64u) taken as handled: no ack, only a newer seq counts",
                g_tpkReq.hasSeq ? g_tpkReq.seq : 0);
        }
    }
    while (!g_tpkStop) {
        const DWORD now = GetTickCount();
        if (first || now - lastBeat >= 2000) {
            TpkWriteSession();
            TpkReadStudio();  // v3.118.0 PAINT
            lastBeat = now, first = 0;
        }
        TpkPollRequest(now);
        TpkPollJobs(now);
        WaitForSingleObject(g_tpkWake, 250);
    }
    TpkPath(path, sizeof path, "session.ini");
    U8DeleteFile(path);
    return 0;
}

// ---------------------------------------------------------------- start / stop
static int TpkMkDirs(const char *base, const char *rel)  // base exists; makes base\rel's levels
{
    char p[MAX_PATH];
    size_t i, bl = strlen(base);
    sprintf_s(p, sizeof p, "%s\\%s", base, rel);
    for (i = bl + 1; p[i]; ++i)
        if (p[i] == '\\') {
            p[i] = 0;
            U8CreateDir(p);
            p[i] = '\\';
        }
    U8CreateDir(p);
    return U8GetAttr(p) != INVALID_FILE_ATTRIBUTES;
}

// Init, after TexPackReadIni (g_texDir) and before TexPackInstall (which installs the five hooks for the key table too).
static void TpkReadIni(void)
{
    char dir[MAX_PATH], ts[MAX_PATH], ex[MAX_PATH];
    const int poke = IniInt("Textures", "Poke");
    g_tpkOn = 0;
    g_tpkPokeIni = poke != 0;
    IniStr("Textures", "PokeDir", dir, sizeof dir);
    U8Normalize(dir, sizeof dir);  // v3.75 E3-08: UTF-8 (valid UTF-8 as it is, else the ACP turned into UTF-8)
    g_tpkMaxMB = TpkMaxMBClamp(g_iniFallback ? TPK_MAXMB_DEF : (int)GetPrivateProfileIntA("Textures", "PokeMaxMB", TPK_MAXMB_DEF, g_iniPath));
    g_tpkSwap = g_iniFallback ? 0 : GetPrivateProfileIntA("Textures", "PokeSwap", 0, g_iniPath) == 1;
    g_tpkRemakeOn = g_iniFallback ? 1 : GetPrivateProfileIntA("Textures", "PokeRemake", 1, g_iniPath) != 0;  // v3.74.0 RM374 (hidden)
    if (!poke) {
        Log("texture poke: [Textures] Poke=0: SH4 Texture Studio's live preview is off (no thread, no file access)");
        return;
    }
    {
        size_t n = strlen(dir);
        while (n && (dir[n - 1] == '\\' || dir[n - 1] == '/' || dir[n - 1] == ' ')) dir[--n] = 0;
    }
    g_tpkDirSet = dir[0] != 0;
    // v3.76 L2: Texture Studio's folder = Tools\Texture Studio when it exists, else the old SH4Refined\Texture Studio (neither: the new
    // name, which U8GetAttr below then finds missing = no default, as before). Same ANSI game path as before (g_dir).
    OwnFindShipDir(OWNP_TS, NULL, ts, sizeof ts);  // (<game>\SH4Refined\ in either layout, as before)
    if (g_tpkDirSet) {
        if (dir[1] == ':' || (dir[0] == '\\' && dir[1] == '\\')) strcpy_s(g_tpkDir, sizeof g_tpkDir, dir);
        else U8JoinDir(g_tpkDir, sizeof g_tpkDir, g_dir, dir);  // v3.75 E3-08: one UTF-8 path
        if (U8GetAttr(g_tpkDir) == INVALID_FILE_ATTRIBUTES) {
            Log("texture poke: PokeDir \"%s\" does not exist: the live preview is off (Texture Studio makes it; start it once)", g_tpkDir);
            return;
        }
    } else {
        if (U8GetAttr(ts) == INVALID_FILE_ATTRIBUTES) {
            Log("texture poke: SH4 Texture Studio is not installed (no " OWN_DIR "\\Tools\\Texture Studio\\ and no " OWN_DIR "\\Texture Studio\\) and PokeDir is empty: the live "
                "preview is off");
            return;
        }
        sprintf_s(g_tpkDir, sizeof g_tpkDir, "%s\\app\\data\\poke", ts);
        if (!TpkMkDirs(ts, "app\\data\\poke")) {
            Log("texture poke: %s cannot be made: the live preview is off", g_tpkDir);
            return;
        }
    }
    sprintf_s(ex, sizeof ex, "%s\\exclude.txt", g_texDir);
    {
        FILE *f = NULL;
        char line[256];
        int cap = 0;
        if (U8Fopen(&f, ex, L"r") || !f) {
            Log("texture poke: no exclude.txt in %s: the live preview stays off (it would not protect Playable Eileen's live "
                "textures); SH4 Refined's installer puts it there", g_texDir);
            return;
        }
        while (fgets(line, sizeof line, f)) {
            const char *s = line;
            TpKey k;
            while (*s == ' ' || *s == '\t') ++s;
            if (TpHexKey(s, &k)) TpPush(&g_tpkSkip, &g_tpkSkipN, &cap, k);
        }
        fclose(f);
        if (g_tpkSkipN) qsort(g_tpkSkip, g_tpkSkipN, sizeof *g_tpkSkip, TpKeyCmp);
    }
    g_tpkOn = 1;  // the hooks hash every bank texture from now on (TexCreateBody)
}

// Init, after TexPackInstall: the watcher starts when the hooks are in.
static void TpkStart(void)
{
    if (!g_tpkOn) return;
    if (!g_tpInstalled) {
        g_tpkOn = 0;
        Log("texture poke: the texture loader hooks are not in place: the live preview is off");
        return;
    }
    InitializeCriticalSection(&g_tpkQLock);
    g_tpkWake = CreateEventA(NULL, FALSE, FALSE, NULL);
    g_tpkThread = g_tpkWake ? CreateThread(NULL, 0, TpkWatch, NULL, 0, NULL) : NULL;
    if (!g_tpkThread) {
        g_tpkOn = 0;
        Log("texture poke: the watcher thread could not start (error %lu): the live preview is off", GetLastError());
        return;
    }
    Log("texture poke: receiver on (protocol %d): PokeDir %s%s; %d excluded key(s); overlay cap %u MB (PokeMaxMB); PokeSwap %d (a "
        "poke of another size answers pending:size%s); applied at the frame end (00415202) with a step target of %.1f ms a frame (a target, not a cap: a frame's first step always runs and one UpdateTexture is not split; the session line gives the measured worst step and the first-step overrun): "
        "one key at a time in request order, a big key in row bands over several frames (the smallest mip first, level 0 last; "
        "the ack after its last band); PokeRemake %d (a key still pending:size after a room load, because the game keeps its "
        "texture loaded, has that texture released there and made again from the poke%s)",  // v3.71.0 P2 PS371 (Codex Sol R03: v3.70's "32 MB / 1.5 ms a frame" was a start rule); v3.74.0 RM374
        TPK_PROTOCOL, g_tpkDir, g_tpkDirSet ? " (PokeDir)" : " (Texture Studio's own)", g_tpkSkipN, g_tpkMaxMB, g_tpkSwap,
        g_tpkSwap ? ": the swap is not in this build" : "", (double)TPK_FRAME_US / 1000.0, g_tpkRemakeOn,
        g_tpkRemakeOn ? "" : ": off");
}

// Init, after EnemiesInstall (the room load hook 0x4F0AF8 is its): without the hook no room load is seen.
static void TpkRemakeCheck(void)
{
    if (g_tpkOn && g_tpkRemakeOn && !EnmRoomHookIn())
        Log("texture poke: PokeRemake is NOT active: the room load hook 004F0AF8 is not in (session.ini says remake=0; a sheet the "
            "game keeps loaded shows a poke of another size after Install and a game restart)");
}

// LhSessionEndC: the session's line.
static void TpkSessionLine(void)
{
    if (!g_tpkOn) return;
    Log("texture poke: session: %ld request(s), %ld key(s) applied, %ld pending, %ld refused, %ld busy ack(s); overlay at the end "
        "%d key(s), %.1f MB (dropped at exit); %ld key(s) split over frames, worst frame of poke steps %.2f ms, worst step %.2f ms (target %.1f ms; a frame's first step overran it by at most %.2f ms), "
        "memory high water %.1f MB (overlay + queued + staging; PokeMaxMB %u)%s; %ld texture(s) the game kept loaded released for a "
        "remake at %ld room load(s), %d key(s) still waiting for one",
        g_tpkReqs, g_tpkApplied, g_tpkPending, g_tpkRefused, g_tpkBusy, g_tpkOvN, (double)g_tpkOvBytes / 1048576.0, g_tpkSplitKeys,
        (double)g_tpkWorstUs / 1000.0, (double)g_tpkWorstStepUs / 1000.0, (double)TPK_FRAME_US / 1000.0, (double)g_tpkFirstOverUs / 1000.0, (double)g_tpkMemHigh / 1048576.0, g_tpkMaxMB,
        g_tpkNoCopyRects ? "; CopyRects into DEFAULT failed on this backend (one UpdateTexture a texture)" : "", g_tpkRemade,
        g_tpkRemakeLoads, g_tpkRemake.n);  // v3.71.0 P2 PS371 (I03); v3.74.0 RM374
}

// DllMain detach: the session record goes (the watcher stops; at process exit it is gone already).
static void TpkStop(void)
{
    char path[MAX_PATH];
    if (!g_tpkOn) return;
    InterlockedExchange(&g_tpkStop, 1);
    if (g_tpkWake) SetEvent(g_tpkWake);
    TpkPath(path, sizeof path, "session.ini");
    U8DeleteFile(path);
}
