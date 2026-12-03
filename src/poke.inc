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
//   Present) applies queued keys within 32 MB / 1.5 ms a frame (one key never split): the overlay entry set or dropped, then
//   every live texture of the key that has the poke's size, format and levels gets the levels copied in place (MANAGED:
//   LockRect / memcpy / UnlockRect; DEFAULT: the SYSTEMMEM staging texture + UpdateTexture of TpUpload).
// - v3.69.1's holder tracking is the source of truth: a key's live textures are found through the game's list (TpMapFind) and
//   the list's slot (texreset_sim.h TrsLive: the slot moves at park / unpark), never through the slot saved at creation; a
//   slot NULLed after a device reset is dead (made again at its next use, then from the overlay: TexCreateBody prefers it).
//   The Pool=1 refill after a reset prefers the overlay (TpAfterReset / TpToManaged through TpkSourceLoad).
#include "poke_sim.h"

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
typedef struct { void *tex; void **pp; DWORD map; TpKey key; DWORD w, h, fmt, levels, pool, madeSeq, drawnTick; } TpkLive;
static TpkLive *g_tpkLive;
static int g_tpkLiveN, g_tpkLiveCap, g_tpkLiveAdds, g_tpkLiveLast = -1;
static DWORD g_tpkMadeSeq;
typedef struct { TpKey key; BYTE *buf; DWORD bytes; TpDds t; } TpkOv;
static TpkOv g_tpkOv[TPK_PROJ_MAX];             // the watcher's projection keeps it at TPK_PROJ_MAX keys
static int g_tpkOvN;
static unsigned __int64 g_tpkOvBytes;

// ---- the jobs (the watcher makes and frees them; the game thread fills results)
// v3.70 Codex PO370-003: fbuf / ft / fstate = a revert key's installed <key>.dds, read on the watcher thread (0 = no such file, 1 = loaded,
// 2 = there but not loaded: past the held-memory cap or unreadable); the frame end only copies it
typedef struct { TpKey key; int valid; char text[24]; int res; BYTE *buf; DWORD bytes; TpDds t; float ms; char why[96]; BYTE *fbuf; DWORD fbytes; TpDds ft; int fstate; } TpkJobKey;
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
            g_tpkLive[i].tex = nt;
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
}
static int TpkOvDrop(TpKey k)  // 1 = it had an entry
{
    const int i = TpkOvAt(k);
    if (i < 0) return 0;
    VirtualFree(g_tpkOv[i].buf, 0, MEM_RELEASE);
    g_tpkOvBytes -= g_tpkOv[i].bytes;
    g_tpkOv[i] = g_tpkOv[--g_tpkOvN];
    return 1;
}

// The source of a key for the Pool=1 refill after a reset: the overlay first, else <Folder>\<key>.dds. *own = 1: free buf.
static int TpkSourceLoad(TpKey key, BYTE **buf, TpDds *t, char *why, size_t whyN, int *own)
{
    const BYTE *ob;
    *own = 0;
    if (TpkOvGet(key, &ob, t)) {
        *buf = (BYTE *)ob;
        return 1;
    }
    if (!TpLoadFile(key, buf, t, why, whyN)) return 0;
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

// Copies buf / t into the live texture e in place (its size, format and levels checked by the caller). 1 = done.
static int TpkCopyInto(void *dev, TpkLive *e, const BYTE *buf, const TpDds *t, char *why, size_t whyN)
{
    TpDds lt = *t;
    DWORD l, r;
    int ok = 1;
    lt.levels = e->levels;  // the live texture's levels (the poke may carry more)
    __try {
        if (e->pool == 0) {  // D3DPOOL_DEFAULT: staging + UpdateTexture (TpUpload)
            ok = TpUpload(dev, buf, &lt, e->tex, why, whyN);
        } else {
            for (l = 0; l < lt.levels && ok; ++l) {
                TpLocked lr;
                if (((TpLockFn)VT(e->tex, 16))(e->tex, l, &lr, NULL, 0) < 0 || !lr.pBits) {
                    sprintf_s(why, whyN, "LockRect failed on level %lu", l);
                    ok = 0;
                    break;
                }
                for (r = 0; r < lt.rows[l]; ++r)
                    memcpy((BYTE *)lr.pBits + (size_t)r * lr.Pitch, buf + lt.off[l] + (size_t)r * lt.rowBytes[l], lt.rowBytes[l]);
                ((TpUnlockFn)VT(e->tex, 17))(e->tex, l);
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        sprintf_s(why, whyN, "a fault while copying");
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

// One poke key: the overlay set, then every live texture of its shape gets the bytes. Under g_tpLock.
static int TpkApplyPoke(void *dev, TpkJobKey *q)
{
    TpkLive *lv[32];
    const BYTE *ob;
    TpDds t;
    int n = 0, i, b, pos = 0, copied = 0;
    TpkOvSet(q->key, q->buf, q->bytes, &q->t);
    q->buf = NULL;  // the overlay's now
    InterlockedExchangeAdd(&g_tpkHeld, -(LONG)q->bytes);  // v3.70 Codex PO370-001: no longer a queued buffer
    TpkOvGet(q->key, &ob, &t);
    do {  // v3.70 Codex PO370-002: every live instance, 32 a batch (more than 32 used to be left with the old texture yet counted applied)
        b = TpkLiveOf(q->key, lv, 32, &pos);
        n += b;
        for (i = 0; i < b; ++i) {
            char why[96];
            why[0] = 0;
            if (!TpkSameShape(lv[i]->w, lv[i]->h, lv[i]->fmt, lv[i]->levels, &t)) {
                sprintf_s(q->why, sizeof q->why, "live %lux%lu %s %lu level(s), the poke %ux%u %s %u", lv[i]->w, lv[i]->h,
                          TpFmtName(lv[i]->fmt), lv[i]->levels, t.w, t.h, TpFmtName(t.fmt), t.levels);
                continue;
            }
            if (TpkCopyInto(dev, lv[i], ob, &t, why, sizeof why)) ++copied;
            else sprintf_s(q->why, sizeof q->why, "%s", why);
        }
    } while (b == 32);
    return TpkKeyResult(n, copied);
}

// One revert key: the overlay entry dropped; each live texture gets its installed file or its stock bank data back in place
// when that has its shape (a custom-layer key shows its file at the next load). Under g_tpLock.
static int TpkApplyRevert(void *dev, TpkJobKey *q)
{
    TpkLive *lv[32];
    int n = 0, i, b, pos = 0, copied = 0, custom, haveFile = 0;
    char why[160];
    if (!TpkOvDrop(q->key)) return TPK_R_APPLIED;  // nothing to do
    b = TpkLiveOf(q->key, lv, 32, &pos);
    if (!b) return TPK_R_APPLIED;  // the next load uses the source
    custom = g_cuEnabled && (CuHasKey(CU_KIND_TEX, q->key) || CuHasKey(CU_KIND_WIDE, q->key));
    if (custom) {
        sprintf_s(q->why, sizeof q->why, "its custom file shows at the next load");
        return TPK_R_PEND_SIZE;
    }
    // v3.70 Codex PO370-003: the installed file was read by the watcher (TpkPreloadRevert): no file access under g_tpLock here.
    // (The buffer stays the job's: TpkFreeJob frees it.)
    if (g_texPack && TpIn(g_tpHave, g_tpHaveN, q->key)) {
        if (q->fstate == 1) haveFile = 1;
        else if (q->fstate == 2) {
            sprintf_s(q->why, sizeof q->why, "the installed file was not read ahead (queue memory cap or a read error): try again");
            return TPK_R_PEND_SIZE;
        }
    }
    do {  // v3.70 Codex PO370-002: every live instance, 32 a batch
        n += b;
        for (i = 0; i < b; ++i) {
            TpDds st;
            const BYTE *src = NULL;
            const TpDds *t = NULL;
            if (haveFile) src = q->fbuf, t = &q->ft;
            else if (TpkStockDds((const BYTE *)lv[i]->pp - 0x1C, &st)) src = (const BYTE *)lv[i]->pp - 0x1C, t = &st;
            if (!src) {
                sprintf_s(q->why, sizeof q->why, "the stock data cannot be copied in place");
                continue;
            }
            if (!TpkSameShape(lv[i]->w, lv[i]->h, lv[i]->fmt, lv[i]->levels, t)) {
                sprintf_s(q->why, sizeof q->why, "the %s is %ux%u %s, live %lux%lu %s", haveFile ? "installed file" : "stock texture",
                          t->w, t->h, TpFmtName(t->fmt), lv[i]->w, lv[i]->h, TpFmtName(lv[i]->fmt));
                continue;
            }
            if (TpkCopyInto(dev, lv[i], src, t, why, sizeof why)) ++copied;
            else sprintf_s(q->why, sizeof q->why, "%s", why);
        }
        b = b == 32 ? TpkLiveOf(q->key, lv, 32, &pos) : 0;
    } while (b);
    return copied == n ? TPK_R_APPLIED : TPK_R_PEND_SIZE;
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

// FrameEndC (0x415202): the probe, then the queued keys within the frame's budget.
static void TpkFrameEnd(void)
{
    void *const dev = (void *)DEV;
    const DWORD now = GetTickCount();
    LARGE_INTEGER q0, qf, q;
    unsigned __int64 used = 0;
    int keys = 0, wake = 0;
    if (!g_tpkOn || !dev) return;
    InterlockedIncrement(&g_tpkFrames);
    EnterCriticalSection(&g_tpLock);
    TpkSampleDrawn(dev, now);
    if (now - g_tpkProbeTick >= 1000) {
        g_tpkProbeTick = now;
        TpkProbeUpdate(now);
    }
    LeaveCriticalSection(&g_tpLock);
    if (!g_tpkJobs) return;
    __try {
        if (((HRESULT(__stdcall *)(void *))VT(dev, 3))(dev) != 0) return;  // TestCooperativeLevel: the device is lost now
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return;
    }
    QueryPerformanceFrequency(&qf);
    QueryPerformanceCounter(&q0);
    for (;;) {
        TpkJob *j;
        TpkJobKey *k;
        unsigned us;
        int res;  // v3.70 Codex PO370-003: (i went with the revert_all listing)
        EnterCriticalSection(&g_tpkQLock);
        j = TpkNextJob();
        // v3.70 Codex PO370-003: a revert_all's keys are listed by the watcher at receipt (TpkPollRequest, from the projected overlay =
        // what the overlay holds once every earlier job is applied = what it holds when this job starts), so their installed files
        // are read there, not here.
        if (j) j->started = 1;
        while (j && j->nextKey < j->n && j->k[j->nextKey].res != TPK_R_QUEUED) ++j->nextKey;  // refused at the check
        if (j && j->nextKey >= j->n) {
            j->done = 1, wake = 1;
            LeaveCriticalSection(&g_tpkQLock);
            continue;
        }
        LeaveCriticalSection(&g_tpkQLock);
        if (!j) break;
        k = &j->k[j->nextKey];
        QueryPerformanceCounter(&q);
        us = (unsigned)((q.QuadPart - q0.QuadPart) * 1000000 / qf.QuadPart);
        if (!TpkBudgetAllow(keys, used, k->bytes, us)) break;
        EnterCriticalSection(&g_tpLock);
        res = j->action == TPK_ACT_POKE ? TpkApplyPoke(dev, k) : TpkApplyRevert(dev, k);
        LeaveCriticalSection(&g_tpLock);
        QueryPerformanceCounter(&q);
        ++keys;
        used += k->bytes;
        EnterCriticalSection(&g_tpkQLock);
        k->ms = (float)((double)(q.QuadPart - q0.QuadPart) * 1000.0 / (double)qf.QuadPart) - (float)us / 1000.0f;
        k->res = res;
        ++j->nextKey;
        LeaveCriticalSection(&g_tpkQLock);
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
    f = CreateFileA(tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    WriteFile(f, text, (DWORD)len, &put, NULL);
    CloseHandle(f);
    if (put != (DWORD)len) {
        DeleteFileA(tmp);
        return 0;
    }
    for (i = 0; i < 10; ++i) {  // a reader may hold the old file a moment
        if (MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING)) return 1;
        Sleep(20);
    }
    DeleteFileA(tmp);
    return 0;
}

static void TpkWriteSession(void)
{
    char s[1600];
    char game[MAX_PATH];
    int o;
    size_t gl;
    strcpy_s(game, sizeof game, g_dir);
    gl = strlen(game);
    while (gl && game[gl - 1] == '\\') game[--gl] = 0;
    o = sprintf_s(s, sizeof s,
                  "[Session]\r\nprotocol=%d\r\ngame=%s\r\npid=%lu\r\nheartbeat=%lu\r\nbuild=%s\r\n\r\n"
                  "[Capabilities]\r\nactions=poke,revert,revert_all\r\nformats=DXT1,DXT3,DXT5,A8R8G8B8,X8R8G8B8\r\nmax_mb=%u\r\n"
                  "resize=0\r\nwhy=\r\n\r\n[Probe]\r\n",
                  TPK_PROTOCOL, game, GetCurrentProcessId(), TpkUnixNow(), SH4WM_VERSION, g_tpkMaxMB);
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
                Log("texture poke: seq %I64u %s %016I64x: %s (%.2f ms)%s%s", j->seq, TpkActName(j->action), k->key,
                    TpkResultText(k->res), k->ms, k->why[0] ? ": " : "", k->why);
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
    f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING,
                    FILE_FLAG_SEQUENTIAL_SCAN, NULL);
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
    // v3.70 fix 2 (Codex PO370-001): the file's bytes are reserved against g_tpkHeld BEFORE VirtualAlloc / ReadFile (only this watcher
    // thread adds, the game thread only subtracts, so check-then-add cannot overshoot); every failure path below gives them back.
    if (!TpkHeldFits((unsigned __int64)(unsigned)g_tpkHeld, (unsigned __int64)fs.QuadPart, g_tpkMaxMB)) {
        CloseHandle(f);
        sprintf_s(jk->why, sizeof jk->why, "the queued pokes already hold %.1f MB (PokeMaxMB %u): no frame end has applied them yet",
                  (double)(unsigned)g_tpkHeld / 1048576.0, g_tpkMaxMB);
        return TPK_R_REF_MEMORY;
    }
    InterlockedExchangeAdd(&g_tpkHeld, (LONG)fs.QuadPart);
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
    if (!g_texPack || !GetFileAttributesExA(path, GetFileExInfoStandard, &fa)) return;  // no installed file: the stock data
    if (fa.nFileSizeHigh || !TpkHeldFits((unsigned __int64)(unsigned)g_tpkHeld, fa.nFileSizeLow, g_tpkMaxMB)) {
        k->fstate = 2;
        return;
    }
    if (TpLoadFile(k->key, &k->fbuf, &k->ft, why, sizeof why)) {
        k->fbytes = fa.nFileSizeLow;
        k->fstate = 1;
        InterlockedExchangeAdd(&g_tpkHeld, (LONG)k->fbytes);
    } else
        k->fstate = 2;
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
    if (!GetFileAttributesExA(path, GetFileExInfoStandard, &fa)) return;
    if (!CompareFileTime(&fa.ftLastWriteTime, &g_tpkReqTime) && fa.nFileSizeLow == g_tpkReqSize) return;
    f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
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
        if (GetFileAttributesExA(path, GetFileExInfoStandard, &fa)) {
            static char text[TPK_REQ_MAX_BYTES + 1];
            HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                                   OPEN_EXISTING, 0, NULL);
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
            lastBeat = now, first = 0;
        }
        TpkPollRequest(now);
        TpkPollJobs(now);
        WaitForSingleObject(g_tpkWake, 250);
    }
    TpkPath(path, sizeof path, "session.ini");
    DeleteFileA(path);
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
            CreateDirectoryA(p, NULL);
            p[i] = '\\';
        }
    CreateDirectoryA(p, NULL);
    return GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES;
}

// Init, after TexPackReadIni (g_texDir) and before TexPackInstall (which installs the five hooks for the key table too).
static void TpkReadIni(void)
{
    char dir[MAX_PATH], ts[MAX_PATH], ex[MAX_PATH];
    const int poke = IniInt("Textures", "Poke");
    g_tpkOn = 0;
    g_tpkPokeIni = poke != 0;
    IniStr("Textures", "PokeDir", dir, sizeof dir);
    g_tpkMaxMB = TpkMaxMBClamp(g_iniFallback ? TPK_MAXMB_DEF : (int)GetPrivateProfileIntA("Textures", "PokeMaxMB", TPK_MAXMB_DEF, g_iniPath));
    g_tpkSwap = g_iniFallback ? 0 : GetPrivateProfileIntA("Textures", "PokeSwap", 0, g_iniPath) == 1;
    if (!poke) {
        Log("texture poke: [Textures] Poke=0: SH4 Texture Studio's live preview is off (no thread, no file access)");
        return;
    }
    {
        size_t n = strlen(dir);
        while (n && (dir[n - 1] == '\\' || dir[n - 1] == '/' || dir[n - 1] == ' ')) dir[--n] = 0;
    }
    g_tpkDirSet = dir[0] != 0;
    sprintf_s(ts, sizeof ts, "%s" OWN_DIR "\\Texture Studio", g_dir);  // g_dir ends with a backslash
    if (g_tpkDirSet) {
        if (dir[1] == ':' || (dir[0] == '\\' && dir[1] == '\\')) strcpy_s(g_tpkDir, sizeof g_tpkDir, dir);
        else sprintf_s(g_tpkDir, sizeof g_tpkDir, "%s%s", g_dir, dir);
        if (GetFileAttributesA(g_tpkDir) == INVALID_FILE_ATTRIBUTES) {
            Log("texture poke: PokeDir \"%s\" does not exist: the live preview is off (Texture Studio makes it; start it once)", g_tpkDir);
            return;
        }
    } else {
        if (GetFileAttributesA(ts) == INVALID_FILE_ATTRIBUTES) {
            Log("texture poke: SH4 Texture Studio is not installed (no " OWN_DIR "\\Texture Studio\\) and PokeDir is empty: the live "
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
        if (fopen_s(&f, ex, "r") || !f) {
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
        "poke of another size answers pending:size%s); applied at the frame end (00415202) within 32 MB / 1.5 ms a frame",
        TPK_PROTOCOL, g_tpkDir, g_tpkDirSet ? " (PokeDir)" : " (Texture Studio's own)", g_tpkSkipN, g_tpkMaxMB, g_tpkSwap,
        g_tpkSwap ? ": the swap is not in this build" : "");
}

// LhSessionEndC: the session's line.
static void TpkSessionLine(void)
{
    if (!g_tpkOn) return;
    Log("texture poke: session: %ld request(s), %ld key(s) applied, %ld pending, %ld refused, %ld busy ack(s); overlay at the end "
        "%d key(s), %.1f MB (dropped at exit)", g_tpkReqs, g_tpkApplied, g_tpkPending, g_tpkRefused, g_tpkBusy, g_tpkOvN,
        (double)g_tpkOvBytes / 1048576.0);
}

// DllMain detach: the session record goes (the watcher stops; at process exit it is gone already).
static void TpkStop(void)
{
    char path[MAX_PATH];
    if (!g_tpkOn) return;
    InterlockedExchange(&g_tpkStop, 1);
    if (g_tpkWake) SetEvent(g_tpkWake);
    TpkPath(path, sizeof path, "session.ini");
    DeleteFileA(path);
}
