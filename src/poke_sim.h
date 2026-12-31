// poke_sim.h: the pure rules of the Texture Poke receiver (poke.inc; SH4 Texture Studio's live preview, protocol 1).
// v3.70 P1 PK370 (SH4 Refined Session 25, staging\v370\BUILD_PLAN_370.md "P1"): the spec is
// SH4TextureStudio\docs\TEXTURE_POKE_SPEC.md with staging\texture_poke\REFINED_ANSWER.md's six changes (they win), the
// 2026-12-01 session record and LIVE_HANDSHAKE_SPEC.md's [Capabilities].
// No game memory, no D3D, no files here: request.ini's parse, the per-key file checks on bytes already read, the stale-seq
// rule, the overlay cap, the per-frame budget, the busy rule, the ack text and the probe's choice. Native test:
// test\poke_test.c (test\build_poke_test.cmd).
#ifndef POKE_SIM_H
#define POKE_SIM_H
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "texpack_core.h"  // TpKey, TpHexKey, TpMd5, TpDdsParse, TP_FMT_*

#define TPK_PROTOCOL 1
#define TPK_MAX_KEYS 512                  // keys in one request (a whole project of sheets); more: the request is refused
#define TPK_REQ_MAX_BYTES 65536           // request.ini larger than this: refused (unreadable)
#define TPK_FRAME_BYTES (32u * 1048576u)  // v3.70 (REFINED_ANSWER 4): the key-start rule TpkBudgetAllow (kept for its test only)
#define TPK_FRAME_US 1500u                // v3.71.0 P2 PS371: a step TARGET, not a hard cap (v3.72 ST372, Codex N03: the first step of a frame is always admitted and the DEFAULT-pool fallback's one UpdateTexture is not split; poke.inc logs the measured worst step and the first-step overrun): further steps of a frame stay within 1.5 ms (see section 11)
#define TPK_BUSY_MS 2000u                 // REFINED_ANSWER 5: no final ack within 2 s -> status=pending, pending:busy
#define TPK_MAXMB_DEF 256
#define TPK_MAXMB_MIN 8
#define TPK_MAXMB_MAX 1024

#define TPK_ACT_NONE 0
#define TPK_ACT_POKE 1
#define TPK_ACT_REVERT 2
#define TPK_ACT_REVERT_ALL 3

// per-key results (the ack's words)
#define TPK_R_QUEUED 0          // accepted, not applied yet (shown as pending:busy in a busy ack)
#define TPK_R_APPLIED 1
#define TPK_R_PEND_SIZE 2       // live, another size / format / level count: shows at the next load
#define TPK_R_PEND_NOTLOADED 3  // no live texture now: the overlay is set, shown the next time the game makes it
#define TPK_R_PEND_BUSY 4
#define TPK_R_REF_EXCLUDE 5     // a key of textures\exclude.txt (Playable Eileen writes it live)
#define TPK_R_REF_FORMAT 6      // a DDS format the loader does not take
#define TPK_R_REF_MD5 7
#define TPK_R_REF_BYTES 8       // the file is missing, unreadable or not the size [Files] names
#define TPK_R_REF_DDS 9         // not a usable DDS (header, size, truncated level 0)
#define TPK_R_REF_MEMORY 10     // REFINED_ANSWER 3: past PokeMaxMB
#define TPK_R_REF_KEY 11        // not 16 hex digits
#define TPK_R_N 12

static const char *TpkResultText(int r)
{
    static const char *const k[TPK_R_N] = { "pending:busy", "applied", "pending:size", "pending:notloaded", "pending:busy",
                                           "refused:exclude", "refused:format", "refused:md5", "refused:bytes", "refused:dds",
                                           "refused:memory", "refused:key" };
    return r >= 0 && r < TPK_R_N ? k[r] : "refused:dds";
}
static int TpkIsRefused(int r) { return r >= TPK_R_REF_EXCLUDE && r < TPK_R_N; }
static int TpkIsPending(int r) { return r == TPK_R_QUEUED || r == TPK_R_PEND_SIZE || r == TPK_R_PEND_NOTLOADED || r == TPK_R_PEND_BUSY; }

typedef struct {
    TpKey key;
    int valid;                  // 16 hex digits
    char text[24];              // the key as written (echoed in the ack when not valid)
    int hasFile;                // a [Files] line for it
    char md5[33];               // lowercase
    unsigned __int64 bytes;
    int result;                 // TPK_R_*
} TpkKeyReq;

typedef struct {
    unsigned __int64 seq;
    int hasSeq;
    int action;                 // TPK_ACT_*; NONE = unknown / missing
    int invalid;                // the request itself is invalid: status=refused
    const char *why;            // ... and why (log words)
    int n;
    TpkKeyReq k[TPK_MAX_KEYS];
} TpkReq;

static void TpkTrim(char **s, char **e)  // [*s, *e) without spaces at either end
{
    while (*s < *e && (**s == ' ' || **s == '\t')) ++*s;
    while (*e > *s && ((*e)[-1] == ' ' || (*e)[-1] == '\t' || (*e)[-1] == '\r')) --*e;
}

static int TpkIeq(const char *s, const char *e, const char *lit)  // [s, e) == lit, case ignored
{
    size_t n = strlen(lit);
    return (size_t)(e - s) == n && !_strnicmp(s, lit, n);
}

static int TpkParseU64(const char *s, const char *e, unsigned __int64 *out)  // decimal digits only, no overflow
{
    unsigned __int64 v = 0;
    if (s >= e) return 0;
    for (; s < e; ++s) {
        if (*s < '0' || *s > '9') return 0;
        if (v > (0xFFFFFFFFFFFFFFFFull - (unsigned)(*s - '0')) / 10) return 0;
        v = v * 10 + (unsigned)(*s - '0');
    }
    *out = v;
    return 1;
}

static int TpkKeyText(const char *s, const char *e, TpKey *k)  // exactly 16 hex digits
{
    return e - s == 16 && TpHexKey(s, k);
}

static int TpkFind(const TpkReq *r, TpKey k)
{
    int i;
    for (i = 0; i < r->n; ++i)
        if (r->k[i].valid && r->k[i].key == k) return i;
    return -1;
}

// "md5:<32 hex>,bytes:<n>" (parts in any order, spaces allowed). 1 = both found.
static int TpkParseFileSpec(const char *s, const char *e, char md5[33], unsigned __int64 *bytes)
{
    int haveMd5 = 0, haveBytes = 0;
    while (s < e) {
        const char *c = s, *p;
        char *ps, *pe;
        while (c < e && *c != ',') ++c;
        ps = (char *)s, pe = (char *)c;
        TpkTrim(&ps, &pe);
        for (p = ps; p < pe && *p != ':'; ++p) {}
        if (p < pe) {
            char *vs = (char *)p + 1, *ve = pe, *ns = ps, *ne = (char *)p;
            TpkTrim(&ns, &ne);
            TpkTrim(&vs, &ve);
            if (TpkIeq(ns, ne, "md5") && ve - vs == 32) {
                int i, ok = 1;
                for (i = 0; i < 32; ++i) {
                    char ch = vs[i];
                    if (ch >= 'A' && ch <= 'F') ch = (char)(ch - 'A' + 'a');
                    if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'))) ok = 0;
                    md5[i] = ch;
                }
                md5[32] = 0;
                haveMd5 = ok;
            } else if (TpkIeq(ns, ne, "bytes"))
                haveBytes = TpkParseU64(vs, ve, bytes);
        }
        s = c < e ? c + 1 : e;
    }
    return haveMd5 && haveBytes;
}

// request.ini (protocol 1). Never fails on a malformed line: what is missing makes the request invalid or a key refused.
// After it: every key is TPK_R_QUEUED (to be checked) or TPK_R_REF_KEY.
static void TpkParseRequest(const char *text, size_t len, TpkReq *r)
{
    const char *p = text, *end = text + len, *keysS = NULL, *keysE = NULL;
    int sect = 0;  // 1 [Request], 2 [Files]
    memset(r, 0, sizeof *r);
    r->why = "";
    if (len >= 3 && (unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) p += 3;  // a BOM
    // pass 1: [Request]
    while (p < end) {
        const char *le = p, *eq;
        char *s, *e;
        while (le < end && *le != '\n') ++le;
        s = (char *)p, e = (char *)le;
        TpkTrim(&s, &e);
        p = le < end ? le + 1 : end;
        if (s >= e || *s == ';' || *s == '#') continue;
        if (*s == '[') {
            sect = TpkIeq(s, e, "[Request]") ? 1 : TpkIeq(s, e, "[Files]") ? 2 : 0;
            continue;
        }
        for (eq = s; eq < e && *eq != '='; ++eq) {}
        if (eq >= e) continue;
        {
            char *ks = s, *ke = (char *)eq, *vs = (char *)eq + 1, *ve = e, *c;
            TpkTrim(&ks, &ke);
            // an inline comment after the value (" ; ..."), as the spec's examples write it
            for (c = vs; c < ve; ++c)
                if ((*c == ';' || *c == '#') && (c == vs || c[-1] == ' ' || c[-1] == '\t')) {
                    ve = c;
                    break;
                }
            TpkTrim(&vs, &ve);
            if (sect == 1) {
                if (TpkIeq(ks, ke, "seq")) r->hasSeq = TpkParseU64(vs, ve, &r->seq) && r->seq > 0;
                else if (TpkIeq(ks, ke, "action"))
                    r->action = TpkIeq(vs, ve, "poke") ? TPK_ACT_POKE : TpkIeq(vs, ve, "revert") ? TPK_ACT_REVERT
                              : TpkIeq(vs, ve, "revert_all") ? TPK_ACT_REVERT_ALL : TPK_ACT_NONE;
                else if (TpkIeq(ks, ke, "keys")) keysS = vs, keysE = ve;
            }
        }
    }
    if (!r->hasSeq) { r->invalid = 1; r->why = "no seq"; return; }
    if (r->action == TPK_ACT_NONE) { r->invalid = 1; r->why = "unknown or missing action"; return; }
    if (r->action == TPK_ACT_REVERT_ALL) return;  // no keys, no files
    // the keys (duplicates once)
    while (keysS && keysS < keysE) {
        const char *c = keysS;
        char *s, *e;
        TpKey k = 0;
        while (c < keysE && *c != ',') ++c;
        s = (char *)keysS, e = (char *)c;
        TpkTrim(&s, &e);
        keysS = c < keysE ? c + 1 : keysE;
        if (s >= e) continue;
        if (TpkKeyText(s, e, &k) && TpkFind(r, k) >= 0) continue;
        if (r->n >= TPK_MAX_KEYS) { r->invalid = 1; r->why = "more keys than one request may hold"; return; }
        {
            TpkKeyReq *q = &r->k[r->n++];
            size_t tn = (size_t)(e - s) < sizeof q->text - 1 ? (size_t)(e - s) : sizeof q->text - 1, i;
            for (i = 0; i < tn; ++i) q->text[i] = (s[i] > ' ' && s[i] < 127 && s[i] != '=' && s[i] != '[') ? s[i] : '_';
            q->text[tn] = 0;
            q->valid = TpkKeyText(s, e, &k);
            q->key = k;
            q->result = q->valid ? TPK_R_QUEUED : TPK_R_REF_KEY;
        }
    }
    if (!r->n) { r->invalid = 1; r->why = "no keys"; return; }
    if (r->action != TPK_ACT_POKE) return;
    // pass 2: [Files]
    sect = 0;
    for (p = text; p < end;) {
        const char *le = p, *eq;
        char *s, *e;
        while (le < end && *le != '\n') ++le;
        s = (char *)p, e = (char *)le;
        TpkTrim(&s, &e);
        p = le < end ? le + 1 : end;
        if (s >= e || *s == ';' || *s == '#') continue;
        if (*s == '[') {
            sect = TpkIeq(s, e, "[Files]") ? 2 : 0;
            continue;
        }
        if (sect != 2) continue;
        for (eq = s; eq < e && *eq != '='; ++eq) {}
        if (eq >= e) continue;
        {
            char *ks = s, *ke = (char *)eq;
            TpKey k;
            int i;
            TpkTrim(&ks, &ke);
            if (!TpkKeyText(ks, ke, &k) || (i = TpkFind(r, k)) < 0) continue;
            r->k[i].hasFile = TpkParseFileSpec(eq + 1, e, r->k[i].md5, &r->k[i].bytes);
        }
    }
}

// 2. REFINED_ANSWER 2: a request.ini left from the last session is taken as handled at start (no ack); only a newer seq counts.
static int TpkSeqIsNew(unsigned __int64 seq, unsigned __int64 lastHandled) { return seq > lastHandled; }

// 3. One poke key, the file read whole (data, got) or not (data NULL: missing or unreadable). Its checks in the spec's
//    order: the [Files] line, the size, the md5, the DDS. TPK_R_QUEUED = good (t filled).
static int TpkCheckFile(const TpkKeyReq *q, const unsigned char *data, size_t got, TpDds *t)
{
    TpMd5 m;
    unsigned char d[16];
    char hex[33];
    const char *err;
    int i;
    if (!q->hasFile) return TPK_R_REF_MD5;  // nothing to check the file against
    if (!data || (unsigned __int64)got != q->bytes) return TPK_R_REF_BYTES;
    TpMd5Init(&m);
    TpMd5Add(&m, data, got);
    TpMd5End(&m, d);
    for (i = 0; i < 16; ++i) sprintf_s(hex + 2 * i, 3, "%02x", d[i]);
    if (memcmp(hex, q->md5, 32)) return TPK_R_REF_MD5;
    if ((err = TpDdsParse(data, got, t)) != NULL)
        return (!strncmp(err, "FourCC", 6) || !strncmp(err, "pixel format", 12) || !strncmp(err, "DXGI", 4)) ? TPK_R_REF_FORMAT
                                                                                                             : TPK_R_REF_DDS;
    return TPK_R_QUEUED;
}

// 4. The overlay cap (REFINED_ANSWER 3), on the projected overlay: what it holds once every queued request is applied. The
//    watcher keeps it (it is the only one that queues, and the queue applies in order). A newer poke of a key replaces that
//    key's bytes; a revert frees them; revert_all frees all.
#define TPK_PROJ_MAX TPK_MAX_KEYS  // = the keys one revert_all can list, so it always empties the overlay
typedef struct { int n; unsigned __int64 total; TpKey key[TPK_PROJ_MAX]; unsigned __int64 bytes[TPK_PROJ_MAX]; } TpkProj;
static int TpkProjAt(const TpkProj *p, TpKey k)
{
    int i;
    for (i = 0; i < p->n; ++i)
        if (p->key[i] == k) return i;
    return -1;
}
// 1 = fits under capMB (and is now counted); 0 = refused:memory (nothing changes)
static int TpkProjPoke(TpkProj *p, TpKey k, unsigned __int64 bytes, unsigned capMB)
{
    const int i = TpkProjAt(p, k);
    const unsigned __int64 old = i >= 0 ? p->bytes[i] : 0, cap = (unsigned __int64)capMB * 1048576u;
    if (p->total - old + bytes > cap) return 0;
    if (i < 0 && p->n >= TPK_PROJ_MAX) return 0;
    if (i >= 0) p->bytes[i] = bytes;
    else p->key[p->n] = k, p->bytes[p->n++] = bytes;
    p->total = p->total - old + bytes;
    return 1;
}
static void TpkProjRevert(TpkProj *p, TpKey k)
{
    const int i = TpkProjAt(p, k);
    if (i < 0) return;
    p->total -= p->bytes[i];
    --p->n;
    p->key[i] = p->key[p->n], p->bytes[i] = p->bytes[p->n];
}
static void TpkProjClear(TpkProj *p) { p->n = 0, p->total = 0; }
// v3.70 Codex PO370-001: the buffers the queued jobs still hold (read from disk, not yet the overlay's) are real memory the projection does
// not count (it holds the final overlay only); while frame ends stall (a movie) new-seq pokes of one key would pile them up. Held bytes
// (queued poke files + preloaded revert sources) are capped at PokeMaxMB too, so the peak is the overlay (<= cap) + held (<= cap).
static int TpkHeldFits(unsigned __int64 held, unsigned __int64 bytes, unsigned capMB) { return held + bytes <= (unsigned __int64)capMB * 1048576u; }
// v3.70 fix 2 (Codex PO370-001): reserve a file's bytes against the held total BEFORE it is allocated / read; 1 = reserved, 0 = refused
// (nothing reserved). TpkHeldRelease gives them back on every later failure path. (poke.inc does the same with interlocked adds.)
static int TpkHeldReserve(unsigned __int64 *held, unsigned __int64 bytes, unsigned capMB)
{
    if (!TpkHeldFits(*held, bytes, capMB)) return 0;
    *held += bytes;
    return 1;
}
static void TpkHeldRelease(unsigned __int64 *held, unsigned __int64 bytes) { *held = *held >= bytes ? *held - bytes : 0; }
// v3.70 fix 2 (Codex PO370-008): may an accepted revert of `key` (all = revert_all) cancel this queued poke key? Only a key still queued
// with a buffer, of the same key (or any for revert_all), and never the one the game thread may be applying right now (the head job's
// nextKey entry: it is picked under the queue lock but applied after it is released; the revert queued behind it undoes it in order).
static int TpkCancelable(int res, int hasBuf, int sameKey, int all, int inFlight)
{
    return res == TPK_R_QUEUED && hasBuf && (sameKey || all) && !inFlight;
}
static unsigned TpkMaxMBClamp(int v) { return v < TPK_MAXMB_MIN ? (v <= 0 ? TPK_MAXMB_DEF : TPK_MAXMB_MIN) : v > TPK_MAXMB_MAX ? TPK_MAXMB_MAX : (unsigned)v; }

// 5. The per-frame budget: the first key of a frame always goes (one key is never split, so a key above 32 MB gets a frame of
//    its own); the next only while both the bytes and the time stay under the budget.
static int TpkBudgetAllow(int keysThisFrame, unsigned __int64 bytesUsed, unsigned __int64 nextBytes, unsigned usUsed)
{
    if (keysThisFrame == 0) return 1;
    return bytesUsed + nextBytes <= TPK_FRAME_BYTES && usUsed < TPK_FRAME_US;
}

// 6. The busy ack: once, when an accepted request is still not done TPK_BUSY_MS after it was queued.
static int TpkBusyDue(unsigned queuedMs, unsigned nowMs, int done, int busyAcked)
{
    return !done && !busyAcked && nowMs - queuedMs >= TPK_BUSY_MS;
}

// 7. The request's status (TEXTURE_POKE_SPEC 3, acknowledgement rules): refused when the request is invalid or, for poke /
//    revert, no key was accepted; pending when any accepted key is pending; else applied. revert_all is always accepted.
#define TPK_ST_APPLIED 0
#define TPK_ST_PENDING 1
#define TPK_ST_REFUSED 2
static const char *TpkStatusText(int s) { return s == TPK_ST_APPLIED ? "applied" : s == TPK_ST_PENDING ? "pending" : "refused"; }
static int TpkStatus(int action, int invalid, const int *res, int n)
{
    int i, acc = 0, pend = 0;
    if (invalid) return TPK_ST_REFUSED;
    for (i = 0; i < n; ++i) {
        if (TpkIsRefused(res[i])) continue;
        ++acc;
        if (TpkIsPending(res[i])) ++pend;
    }
    if (action != TPK_ACT_REVERT_ALL && !acc) return TPK_ST_REFUSED;
    return pend ? TPK_ST_PENDING : TPK_ST_APPLIED;
}

// 8. The ack text (_snprintf_s _TRUNCATE: a short buffer gives 0, never the CRT's invalid-parameter abort). busy = the first of two acks: every accepted key not decided yet is pending:busy (the status pending).
//    keys / res: n entries; text (may be NULL) is written for a key whose valid flag is 0. Returns the length (0 = no room).
static int TpkAckFormat(char *out, size_t cap, unsigned __int64 seq, int hasSeq, int action, int invalid, unsigned long pid,
                       const TpKey *keys, const int *valid, const char (*text)[24], const int *res, int n, int busy)
{
    int i, o, st;
    int tmp[TPK_MAX_KEYS];
    if (n > TPK_MAX_KEYS) n = TPK_MAX_KEYS;
    for (i = 0; i < n; ++i) tmp[i] = (busy && res[i] == TPK_R_QUEUED) ? TPK_R_PEND_BUSY : res[i];
    st = TpkStatus(action, invalid, tmp, n);
    if (hasSeq) o = _snprintf_s(out, cap, _TRUNCATE, "[Ack]\r\nseq=%I64u\r\nstatus=%s\r\npid=%lu\r\n[Keys]\r\n", seq, TpkStatusText(st), pid);
    else o = _snprintf_s(out, cap, _TRUNCATE, "[Ack]\r\nseq=\r\nstatus=%s\r\npid=%lu\r\n[Keys]\r\n", TpkStatusText(st), pid);
    if (o < 0 || cap == 0) return 0;
    for (i = 0; i < n; ++i) {
        int w;
        if (valid[i]) w = _snprintf_s(out + o, cap - o, _TRUNCATE, "%016I64x=%s\r\n", keys[i], TpkResultText(tmp[i]));
        else w = _snprintf_s(out + o, cap - o, _TRUNCATE, "%s=%s\r\n", text ? text[i] : "?", TpkResultText(tmp[i]));
        if (w < 0) return 0;
        o += w;
    }
    return o;
}

// 9. Applying one key to one live texture: the poke's level 0 size and format must be the live one's; it may carry more
//    levels than the live texture (only the live ones are copied), not fewer.
static int TpkSameShape(unsigned lw, unsigned lh, unsigned lfmt, unsigned llevels, const TpDds *t)
{
    return lw == t->w && lh == t->h && lfmt == t->fmt && llevels >= 1 && t->levels >= llevels;
}
// A key's result from its live textures: none -> pending:notloaded; every one copied -> applied; else pending:size.
static int TpkKeyResult(int live, int copied)
{
    if (!live) return TPK_R_PEND_NOTLOADED;
    return copied == live ? TPK_R_APPLIED : TPK_R_PEND_SIZE;
}

// 10. The [Probe] (BUILD_PLAN_370 P1, the fool-proof test): one live texture, not excluded, of a format the test writes. Score
//     0 = not eligible. v3.70.1: drawn in the last second and 256 .. 1024 px (the larger, then the newer), else the smallest drawn,
//     else the smallest of the rest (see TpkProbeScore).
static int TpkFmtOk(unsigned fmt)
{
    return fmt == TP_FMT_DXT1 || fmt == TP_FMT_DXT3 || fmt == TP_FMT_DXT5 || fmt == TP_FMT_A8R8G8B8 || fmt == TP_FMT_X8R8G8B8;
}
static unsigned __int64 TpkProbeScore(int excluded, unsigned fmt, unsigned w, unsigned h, unsigned levels, int drawnLastSecond,
                                     unsigned madeSeq)
{
    unsigned __int64 area;
    if (excluded || !TpkFmtOk(fmt) || !w || !h || w > 4096 || h > 4096 || !levels) return 0;
    if ((fmt == TP_FMT_DXT1 || fmt == TP_FMT_DXT3 || fmt == TP_FMT_DXT5) && ((w & 3) || (h & 3))) return 0;  // whole blocks only
    area = (unsigned __int64)w * h;  // <= 2^24
    // v3.70.1 P4 (Texture Studio's first live run: a 4096 x 4096 DXT3, 13 levels, not drawn, took ~2 minutes to build): the order is
    //   tier 3: drawn in the last second, 256 .. 1024 px on the longest side: the larger first (walls and floors are the big sheets
    //           of a room), then the newer;
    //   tier 2: any other drawn texture: the smallest first, then the newer;
    //   tier 1: anything else eligible: the smallest first, then the newer.
    {
        const unsigned mx = w > h ? w : h;
        const int band = mx >= 256 && mx <= 1024;
        const unsigned __int64 tier = drawnLastSecond ? (band ? 3 : 2) : 1;
        const unsigned __int64 key = tier == 3 ? area : (0x1000000ULL - area);  // 1 .. 2^24
        return (tier << 56) | (key << 32) | (unsigned __int64)madeSeq;
    }
}

// 11. v3.71.0 P2 PS371 (QUEUE "v3.71.0: the poke receiver splits a big key across frames"; Codex Sol R03 / I03). v3.70 copied one
//     key whole in one frame (a 22 MB 4096 x 4096 DXT3 took 12.82 ms). Now a key is copied in STEPS over as many frame ends as it
//     needs and the steps of one frame stay within TPK_FRAME_US. Decision (staging\v371\BUILD_NOTES_P2.md): row bands into the live
//     texture, not stage + swap (TpSwap is not provably safe outside the reset window). A step = one band: whole rows (block rows
//     for DXT) of one level, sized from the measured rate; the levels go from the smallest mip to level 0 (3/4 of the bytes, last).
//     One key in flight: the next key starts only after the last band of this one; its job's ack follows the last band.
#define TPK_BAND_FIRST (64u * 1024u)  // a band before any step was measured (64 KB at 50 MB/s = 1.3 ms: under the cap even then)
#define TPK_BAND_MIN (16u * 1024u)    // a band at least this (one row is always taken: a 4096-wide DXT3 block row is 16 KB)
#define TPK_BAND_MAX (512u * 1024u)
#define TPK_BAND_US 400u              // a band is sized to take about this long at the measured rate
#define TPK_STEP_US0 60u              // a step's fixed cost in the prediction (LockRect / UnlockRect, CopyRects)
#define TPK_RATE_GUESS 50u            // bytes a microsecond assumed before anything was measured (pessimistic: 50 MB/s)
#define TPK_SLOW_STEPS 2              // steps of one key above TPK_FRAME_US: the device's cost does not shrink with the band
#define TPK_RESTART_MAX 3             // device resets during one key: restarted this often, then pending:size

typedef struct { int level; unsigned row; } TpkCursor;               // the next band: its level (down to 0; -1 = done), first row
typedef struct { int level; unsigned row, rows, bytes, whole; } TpkBand;  // rows [row, row + rows) of level; whole = all of it

static void TpkBandStart(TpkCursor *c, unsigned levels) { c->level = (int)levels - 1, c->row = 0; }

// The band size: rate = bytes a microsecond measured (0 = nothing yet), slow = this key's steps above the cap so far. Past
// TPK_SLOW_STEPS a step costs more than the cap whatever its size (a backend that uploads a whole level at each unlock): whole levels
// then (v3.70's cost a level, logged), so the key does not crawl over hundreds of over-cap frames.
static unsigned TpkBandBytes(unsigned rate, int slow)
{
    unsigned __int64 b;
    if (slow >= TPK_SLOW_STEPS) return 0xFFFFFFFFu;
    if (!rate) return TPK_BAND_FIRST;
    b = (unsigned __int64)rate * TPK_BAND_US;
    return b < TPK_BAND_MIN ? TPK_BAND_MIN : b > TPK_BAND_MAX ? TPK_BAND_MAX : (unsigned)b;
}

// The next band of t from cursor c (at most bandMax bytes, whole rows, at least one row). 0 = the copy is complete.
static int TpkBandNext(const TpDds *t, unsigned bandMax, TpkCursor *c, TpkBand *b)
{
    while (c->level >= 0) {
        const int l = c->level;
        const unsigned rows = l < TP_MAX_LEVELS ? t->rows[l] : 0, rb = l < TP_MAX_LEVELS ? t->rowBytes[l] : 0;
        unsigned per, n;
        if (!rows || !rb || c->row >= rows) {
            --c->level, c->row = 0;
            continue;
        }
        per = bandMax / rb;
        if (!per) per = 1;
        n = rows - c->row < per ? rows - c->row : per;
        b->level = l, b->row = c->row, b->rows = n, b->bytes = n * rb, b->whole = c->row == 0 && n == rows;
        c->row += n;
        if (c->row >= rows) --c->level, c->row = 0;
        return 1;
    }
    return 0;
}

// A band's rectangle in the level's pixels: x 0 .. *w, y *y0 .. *y1 (DXT: block rows x 4, the last clamped to the level's height,
// as LockRect / CopyRects want for a compressed format). Used only when the band is not the whole level (then no rectangle).
static void TpkBandRect(const TpDds *t, const TpkBand *b, unsigned *w, unsigned *y0, unsigned *y1)
{
    unsigned lw = t->w >> b->level, lh = t->h >> b->level;
    const unsigned px = t->block ? 4u : 1u;
    if (!lw) lw = 1;
    if (!lh) lh = 1;
    *w = lw, *y0 = b->row * px, *y1 = (b->row + b->rows) * px;
    if (*y1 > lh) *y1 = lh;
}

// A step's predicted cost (us) at the measured rate (0: TPK_RATE_GUESS).
static unsigned TpkStepUs(unsigned rate, unsigned bytes) { return TPK_STEP_US0 + bytes / (rate ? rate : TPK_RATE_GUESS); }

// The rate after a step of bytes that took us: a slower measurement is taken at once, a faster one a quarter at a time.
static unsigned TpkRateUpdate(unsigned rate, unsigned bytes, unsigned us)
{
    unsigned m;
    if (bytes < 4096) return rate;  // too small to say anything
    m = bytes / (us ? us : 1);
    if (!m) m = 1;
    if (!rate || m < rate) return m;
    return (unsigned)(((unsigned __int64)rate * 3 + m) / 4);
}

// May one more step run in this frame? The first always (a band is sized to take TPK_BAND_US); the next only when the time used, the
// next step's prediction and half of it again as a margin stay within TPK_FRAME_US.
static int TpkStepAllow(int stepsThisFrame, unsigned usUsed, unsigned predictedUs)
{
    if (!stepsThisFrame) return 1;
    return (unsigned __int64)usUsed + predictedUs + predictedUs / 2 <= TPK_FRAME_US;
}

// A device reset since the key (re)started (texpack.inc counts them): its live textures may be other objects now (a NULLed slot, a
// MANAGED copy, a refill from the overlay), so the key starts again from its first instance; after TPK_RESTART_MAX restarts it
// stops (pending:size: the next load shows the overlay / the source). 0 = go on, 1 = restart, 2 = give up.
static int TpkResetRule(unsigned resetsAtStart, unsigned resetsNow, int *restarts)
{
    if (resetsAtStart == resetsNow) return 0;
    return ++*restarts > TPK_RESTART_MAX ? 2 : 1;
}

// 12. v3.74.0 RM374: a key that ended pending:size (poke or revert) is shown "at the next load" only if the game makes its texture
//     again then. A sheet that several maps of a world share stays loaded across room loads (the subway's f4767ad675a0a7de and
//     5bbc5bc0b1a9429e, 2026-12-05: made once at 14:13:21, never again in three room loads), so the create hook never saw it and
//     the poke showed only after Install and a restart. The remake set: every key whose last result was pending:size, with the
//     key table's creation number at that moment. At the first frame end after a room load every live texture of such a key made
//     at or before that number is released the way the game's own release does it (list node erased, slot NULL = "not created
//     yet", texreset_sim.h rule 3), so its next use makes it again through the hooks: from the overlay (poke) or the layers
//     below (revert). A texture made after the number already went through the hooks and is never released again by this entry.
#define TPK_REMAKE_MAX 1024
typedef struct {
    TpKey key[TPK_REMAKE_MAX];
    unsigned seq[TPK_REMAKE_MAX];
    int n;
} TpkRemake;
static int TpkRemakeAt(const TpkRemake *s, TpKey k)
{
    int i;
    for (i = 0; i < s->n; ++i)
        if (s->key[i] == k) return i;
    return -1;
}
static void TpkRemakeDrop(TpkRemake *s, int i)
{
    if (i < 0 || i >= s->n) return;
    --s->n;
    s->key[i] = s->key[s->n], s->seq[i] = s->seq[s->n];
}
// A key's result as its copy ended (the key in flight, complete). pending:size: the entry is set (madeSeqNow = the newest creation
// number so far). applied / pending:notloaded: every live texture has the key's content, or none is live: no entry. Any other
// result (a refusal: the overlay did not change) leaves the set as it is. 1 = an entry is set, 0 = none, -1 = the set is full
// (the key shows after a game restart, as before v3.74.0).
static int TpkRemakeNote(TpkRemake *s, TpKey k, int res, unsigned madeSeqNow)
{
    const int i = TpkRemakeAt(s, k);
    if (res == TPK_R_APPLIED || res == TPK_R_PEND_NOTLOADED) {
        TpkRemakeDrop(s, i);
        return 0;
    }
    if (res != TPK_R_PEND_SIZE) return i >= 0;
    if (i >= 0) {
        s->seq[i] = madeSeqNow;
        return 1;
    }
    if (s->n >= TPK_REMAKE_MAX) return -1;
    s->key[s->n] = k, s->seq[s->n++] = madeSeqNow;
    return 1;
}
// Is a live texture (its creation number) one the entry releases? Only those that were alive when the key ended pending.
static int TpkRemakeDue(unsigned entrySeq, unsigned madeSeq) { return madeSeq <= entrySeq; }

// ---------------------------------------------------------------- 13. v3.118.0 PAINT: "Paint this" (game_view.ini, written by the editor in the game)
// The form: SH4TextureStudio\docs\TEXTURE_POKE_SPEC.md, its last heading; studio.ini: staging\hub\PAINT_THIS_AS_BUILT.md.
#define TPK_PV_NONE 0           // the receiver does not run: the editor does not speak of it
#define TPK_PV_OLD 1            // the Studio here does not say that it reads game_view.ini
#define TPK_PV_KNOWS 2          // it does, but it is not open
#define TPK_PV_OPEN 3           // it is open now
#define TPK_STUDIO_BEAT 12u     // seconds a heartbeat counts (the Studio writes one every 2 s)
#define TPK_STUDIO_MAX 4096
#define TPK_VIEW_HEAD 1400      // bytes of [View] at most, its paths and names with it
#define TPK_VIEW_LINE 20        // "<16 digits>=1\r\n"
typedef struct {
    unsigned __int64 seq;       // ms since 1970, UTC
    const char *game, *bank;    // bank: the room's file without ".bin", "" = not known
    int stage, room, half, variant, hasHit;
    float eye[3], dir[3], hit[3], yaw, pitch, fov, aspect;  // the game's axes (y down); radians, pitch + looks down, fov upright
} TpkView;
// The row of the room table, as RoomGetInfo 0x4F6E30 picks it: only Room 302 and the holes go by the version; elsewhere the game may leave an old one standing.
static int TpkRoomRow(int stage, int room, int version) { return stage == 1 || stage == 10 ? version : room; }
static int TpkFin(float v) { return v == v && v < 1e7f && v > -1e7f; }
static int __cdecl TpkViewCmp(const void *a, const void *b) { const TpKey x = *(const TpKey *)a, y = *(const TpKey *)b; return x < y ? -1 : x > y; }
// The file's text; keys = the pictures that are loaded (sorted here, each named once). 0 = a number that is none, or no room for it.
static int TpkViewText(char *out, size_t cap, const TpkView *v, TpKey *keys, int n)
{
    int i, o;
    for (i = 0; i < 3; ++i)
        if (!TpkFin(v->eye[i]) || !TpkFin(v->dir[i]) || (v->hasHit && !TpkFin(v->hit[i]))) return 0;
    if (!TpkFin(v->yaw) || !TpkFin(v->pitch) || !(v->fov > 0.01f && v->fov < 3.13f) || !(v->aspect > 0.1f && v->aspect < 20.0f)) return 0;
    if (n < 0 || strlen(v->game) + strlen(v->bank) > TPK_VIEW_HEAD - 600 || cap < TPK_VIEW_HEAD + (size_t)n * TPK_VIEW_LINE) return 0;
    o = sprintf_s(out, cap, "[View]\r\nprotocol=%d\r\nseq=%I64u\r\ngame=%s\r\nbank=%s\r\nstage=%d\r\nroom=%d\r\nhalf=%d\r\nvariant=%d\r\n"
                            "eye=%.3f,%.3f,%.3f\r\ndir=%.6f,%.6f,%.6f\r\nyaw=%.6f\r\npitch=%.6f\r\nfov=%.6f\r\naspect=%.6f\r\n",
                  TPK_PROTOCOL, v->seq, v->game, v->bank, v->stage, v->room, v->half, v->variant, v->eye[0], v->eye[1], v->eye[2],
                  v->dir[0], v->dir[1], v->dir[2], v->yaw, v->pitch, v->fov, v->aspect);
    o += v->hasHit ? sprintf_s(out + o, cap - o, "hit=%.3f,%.3f,%.3f\r\n", v->hit[0], v->hit[1], v->hit[2]) : sprintf_s(out + o, cap - o, "hit=\r\n");
    o += sprintf_s(out + o, cap - o, "key=\r\nu=\r\nv=\r\n\r\n[Loaded]\r\n");
    if (n > 1) qsort(keys, n, sizeof *keys, TpkViewCmp);
    for (i = 0; i < n; ++i)
        if (!i || keys[i] != keys[i - 1]) o += sprintf_s(out + o, cap - o, "%016I64x=1\r\n", keys[i]);
    return o;
}
// "rl00a.bin" -> "rl00a"; anything that is no such name -> ""
static void TpkBankName(const char *file, char *out, size_t cap)
{
    size_t n = 0;
    while (n + 1 < cap && ((file[n] >= 'a' && file[n] <= 'z') || (file[n] >= 'A' && file[n] <= 'Z') || (file[n] >= '0' && file[n] <= '9') || file[n] == '_')) out[n] = file[n], ++n;
    out[_stricmp(file + n, ".bin") ? 0 : n] = 0;
}
// studio.ini (the Studio writes it, [Studio] protocol=1 paint_view=1 heartbeat=<seconds since 1970>): TPK_PV_*
static int TpkStudioSays(const char *text, size_t len, unsigned now)
{
    const char *p = text, *end = text + len;
    unsigned __int64 v, beat = 0;
    int in = 0, proto = 0, view = 0;
    if (len >= 3 && (unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) p += 3;
    while (p < end) {
        const char *le = p, *eq;
        char *s, *e;
        while (le < end && *le != '\n') ++le;
        s = (char *)p, e = (char *)le;
        TpkTrim(&s, &e);
        p = le < end ? le + 1 : end;
        if (s >= e || *s == ';' || *s == '#') continue;
        if (*s == '[') { in = TpkIeq(s, e, "[Studio]"); continue; }
        for (eq = s; eq < e && *eq != '='; ++eq) {}
        if (!in || eq >= e) continue;
        {
            char *ks = s, *ke = (char *)eq, *vs = (char *)eq + 1, *ve = e;
            TpkTrim(&ks, &ke), TpkTrim(&vs, &ve);
            if (!TpkParseU64(vs, ve, &v)) continue;
            if (TpkIeq(ks, ke, "protocol")) proto = v == TPK_PROTOCOL;
            else if (TpkIeq(ks, ke, "paint_view")) view = v == 1;
            else if (TpkIeq(ks, ke, "heartbeat")) beat = v;
        }
    }
    if (!proto || !view) return TPK_PV_OLD;
    return beat <= (unsigned __int64)now + TPK_STUDIO_BEAT && beat + TPK_STUDIO_BEAT >= now ? TPK_PV_OPEN : TPK_PV_KNOWS;
}

#endif
