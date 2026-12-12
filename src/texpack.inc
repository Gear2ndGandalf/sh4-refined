// ================================================================ [Textures] Pack: hash-keyed texture replacement (PROTOTYPE)
//
// 2026-11-09 (S18 Q11, SH4PlayableEileen\staging\s18_hires\research.md; tools and notes in
// SH4HDTextures\texpack). Off by default; nothing below is installed unless [Textures] Pack=1 or
// LogTextures=1.
//
// Every texture of a texture bank (NN00NN00, the only texture container in data\*.bin) is created by one of four
// loaders, at five call sites of 0x417480 (CreateTexture(dev, w, h, levels, 0, fmt, MANAGED, &hdr[+4], list flag) plus
// the registration that lets the arena release it, 0x416B80). Each site then copies every stored level verbatim
// (LockRect 0x415E70, memcpy 0x404A00, UnlockRect 0x415E90; no pitch, format or size checks):
//   0x42AB0B (0x42AAC0), 0x42AC62 (0x42ABF0), 0x42AD2D (0x42ACD0), 0x417979 (0x417900, first loop): record in ebx,
//      level count in edi, `add esp,24h / xor esi,esi / test edi,edi / jle <after the copy loop>`;
//   0x417A7E (0x417900, sub-texture loop): record in edi, level count in the stack slot [esp+38h] after the call
//      ([esp+3Ch] at the hook's entry), `mov eax,[esp+38h] / add esp,24h / xor esi,esi / test eax,eax / jle`.
// The record is the texture's 0x70-byte header minus 0x18: +0x1C the IDirect3DTexture8 *, +0x20 w, +0x24 h,
// +0x28 format, +0x2C levels, +0x30 level sizes [8], +0x50 level offsets [8] (relative to the record).
// The other ten callers of 0x417480 (render targets, procedural ARGB pictures) do not upload bank data: left alone.
//
// The hook replaces each of the five `call 0x417480` (the 5 bytes only). It hashes level 0 as stored (TpKeyOf: the
// first 16 hex digits of its MD5, the extractor's key). With Pack=1, a file <key>.dds in Folder and the key not in
// Folder\exclude.txt, the texture is created through 0x417480 itself with the DDS's size, levels and format (so the
// arena release list holds it like any bank texture), every DDS level is copied in (pitch-aware), and the site's copy
// loop is skipped (edi = 0 / the stack count = 0). The bank's own header, UVs and sprite maths never see the new size,
// and the arena does not grow: only the managed texture (D3D9 keeps a system-memory copy of it, in this 2 GB process)
// does. Anything wrong with a file (unreadable, bad DDS, CreateTexture refused) falls back to the stock texture and is
// logged once per key.
//
// Not to be replaced (extractor's exclude.txt, and never exported): textures the Playable Eileen plugin rewrites in the
// live texture at run time, which a replacement would hide or which its writes would corrupt: every texture of
// henry01*.bin (her skin: the curse frames are streamed into entry 171 by LockRect) and system_load.bin entries 4 and 5
// (HUD atlas F004F1DF with the Room 302 hand cell, belt icons F005F1DF). The plugin checks each texture's level size
// before writing, so a replacement that slipped through makes it skip its effect, not crash.
//
// v3.4.0: [Textures] Pool (staging\texpool\REPORT.md). 0 (default) = everything above, unchanged: MANAGED replacements,
// whose system-memory copy (D3D9 keeps one for every MANAGED texture) costs their full size in the 2 GB address space.
// 1 = the replacement is made in D3DPOOL_DEFAULT: the file goes into a SYSTEMMEM staging texture, UpdateTexture copies
// it to the DEFAULT one, the staging texture is released, and the texture is registered in the game's list itself
// (*pp = texture, insert {texture, pp} with the list's own insert 0x416B80), as 0x417480 would. Anything that fails
// falls back to the MANAGED path above.
// Device reset (static RE of GOG v7 and its wrapper, REPORT.md): the game's only Reset is 0x402CD0 (lost device:
// TestCooperativeLevel says NOTRESET, from the main tick 0x41507E; a size / mode change: 0x4149B5). Before Reset it calls
// 0x417680, which Releases every texture in the lists 0xED5774 / 0xED57B4 whose GetLevelDesc says DEFAULT and erases
// its node, without touching the record (*pp): a DEFAULT replacement would be destroyed and its record left dangling.
// GOG's wrapper (ori_d3d8.dll 1.0.0.6361, D3D8 over D3D9) passes the pool through, and at Reset releases the D3D9 side
// of every DEFAULT texture still alive and makes it again, empty, afterwards. So: at 0x402E17 (the call of 0x417680)
// every live DEFAULT replacement gets one extra reference first, so the game's Release only drops its list node; the
// object, and the record's pointer to it, stay. At 0x402E2E (right after Reset, hr in esi) the nodes are inserted again
// and, if Reset worked, each texture is filled again from its file (staging + UpdateTexture). If that fails the texture
// is swapped for a MANAGED one from the file, else for the stock texture rebuilt from the bank record, else kept
// (empty). After a FAILED Reset (the game tries again) every DEFAULT replacement is swapped the same way and Pool is off
// for the rest of the session, in case the wrapper could not let go of one. No record ever points at a released texture.
#include "texpack_core.h"
#include "texreset_sim.h"  // v3.69.1 TR3691: a replacement followed through the game's moves; slots cleared after a reset release

// v3.70 P1 PK370: the Texture Poke receiver (poke.inc, included at the end of this file): the overlay is preferred at creation
// and at the Pool=1 refill, every bank texture made is noted in its key table, a swap after a reset is followed.
static int g_tpkOn;                           // the receiver runs ([Textures] Poke=1, its folder, exclude.txt): keys always hashed
static int TpkOvGet(TpKey k, const BYTE **buf, TpDds *t);
static void TpkNoteLive(void *tex, void **pp, DWORD map, TpKey key);
static void TpkSwapNote(void *old, void *nt);
static int TpkSourceLoad(TpKey key, BYTE **buf, TpDds *t, char *why, size_t whyN, int *own);

static int g_texPack, g_texLog;              // [Textures] Pack, LogTextures
static int g_texPool;                        // v3.4.0: [Textures] Pool (1 = DEFAULT-pool replacements; 0 = MANAGED)
static char g_texFolderIni[MAX_PATH];        // [Textures] Folder (relative to the game folder, or a full path)
static char g_texDir[MAX_PATH];
static CRITICAL_SECTION g_tpLock;
static int g_tpScanned;
static TpKey *g_tpHave, *g_tpSkip;           // sorted: keys of the <key>.dds files / keys listed in exclude.txt
static int g_tpHaveN, g_tpSkipN;
#define TP_SEEN 32768                        // keys seen this session (open addressing), for once-only log lines
#define TP_SEEN_LOGGED 1
#define TP_SEEN_REPLACED 2
#define TP_SEEN_BAD 4
#define TP_SEEN_SKIPPED 8
#define TP_SEEN_CUSKIP 16                    // v3.68 B CU368: "a custom file of an excluded key" logged
static TpKey g_tpSeen[TP_SEEN];
static BYTE g_tpSeenFlag[TP_SEEN];
static int g_tpSeenN;
static DWORD g_tpReplaced, g_tpCreated, g_tpLastSummary;
static unsigned __int64 g_tpBytesNew, g_tpBytesStock;

typedef HRESULT(__cdecl *TpCreateFn)(void *dev, DWORD w, DWORD h, DWORD levels, DWORD usage, DWORD fmt, DWORD pool,
                                     void **pp, DWORD listFlag);
#define TP_CREATE ((TpCreateFn)0x417480)
#define TP_MAP_A 0xED5774u                   // the game's lists of D3D objects (v3.4.0, described above TpNode below; v3.68 FIX1:
#define TP_MAP_B 0xED57B4u                   // defined here, the custom layer's live count reads them too)
typedef struct { int Pitch; void *pBits; } TpLocked;
typedef HRESULT(__stdcall *TpLockFn)(void *tex, UINT level, TpLocked *out, const RECT *r, DWORD flags);
typedef HRESULT(__stdcall *TpUnlockFn)(void *tex, UINT level);

static int TpKeyCmp(const void *a, const void *b)
{
    const TpKey x = *(const TpKey *)a, y = *(const TpKey *)b;
    return x < y ? -1 : x > y;
}

static int TpIn(const TpKey *v, int n, TpKey k)
{
    return n > 0 && bsearch(&k, v, n, sizeof *v, TpKeyCmp) != NULL;
}

static int TpPush(TpKey **v, int *n, int *cap, TpKey k)
{
    if (*n == *cap) {
        const int nc = *cap ? *cap * 2 : 256;
        TpKey *p = (TpKey *)realloc(*v, nc * sizeof **v);
        if (!p) return 0;
        *v = p;
        *cap = nc;
    }
    (*v)[(*n)++] = k;
    return 1;
}

static void TpScan(void)  // first texture load (game thread): which <key>.dds files exist, which keys are excluded
{
    char pat[MAX_PATH], line[256];
    WIN32_FIND_DATAW fd;
    char nm[MAX_PATH];  // v3.75 E3-08: the folder may be UTF-8 (W enumeration)
    HANDLE h;
    FILE *f = NULL;
    int cap = 0, odd = 0;
    g_tpScanned = 1;
    sprintf_s(pat, sizeof pat, "%s\\*.dds", g_texDir);
    h = U8FindFirst(pat, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            TpKey k;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            if (!U8FromW(fd.cFileName, -1, nm, sizeof nm) || strlen(nm) != 20 || _stricmp(nm + 16, ".dds") || !TpHexKey(nm, &k)) {
                ++odd;
                continue;
            }
            TpPush(&g_tpHave, &g_tpHaveN, &cap, k);
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    if (g_tpHaveN) qsort(g_tpHave, g_tpHaveN, sizeof *g_tpHave, TpKeyCmp);
    sprintf_s(pat, sizeof pat, "%s\\exclude.txt", g_texDir);
    cap = 0;
    if (!U8Fopen(&f, pat, L"r") && f) {
        while (fgets(line, sizeof line, f)) {
            const char *s = line;
            TpKey k;
            while (*s == ' ' || *s == '\t') ++s;
            if (TpHexKey(s, &k)) TpPush(&g_tpSkip, &g_tpSkipN, &cap, k);
        }
        fclose(f);
        if (g_tpSkipN) qsort(g_tpSkip, g_tpSkipN, sizeof *g_tpSkip, TpKeyCmp);
    }
    if (g_texPack)
        Log("textures: %d replacement file(s) in %s%s, %d excluded key(s)%s%s", g_tpHaveN, g_texDir,
            U8GetAttr(g_texDir) == INVALID_FILE_ATTRIBUTES ? " (the folder is missing)" : "", g_tpSkipN,
            g_tpSkipN ? "" : " (no exclude.txt: Playable Eileen's live textures are not protected)",
            odd ? "; other .dds names ignored (a replacement is named <16 hex digits>.dds)" : "");
}

static BYTE *TpSeen(TpKey k)  // the flags of key k (added on first sight); NULL when the table is full
{
    unsigned int i = (unsigned int)(k ^ (k >> 32)) & (TP_SEEN - 1), n;
    for (n = 0; n < TP_SEEN; ++n, i = (i + 1) & (TP_SEEN - 1)) {
        if (!(g_tpSeenFlag[i] & 0x80)) {  // a free slot: k is new
            if (g_tpSeenN >= TP_SEEN * 3 / 4) return NULL;
            g_tpSeen[i] = k;
            g_tpSeenFlag[i] = 0x80;  // used
            ++g_tpSeenN;
            return &g_tpSeenFlag[i];
        }
        if (g_tpSeen[i] == k) return &g_tpSeenFlag[i];
    }
    return NULL;
}

static double TpMB(unsigned __int64 b) { return (double)b / 1048576.0; }

// Reads a DDS file whole and parses it. 1 = *out (VirtualAlloc, the caller frees it) and t filled.
// v3.68 B CU368: any path (TpLoadFile: <Folder>\<key>.dds), a size cap, and swz: an R8G8B8A8 file swapped to B8G8R8A8
// (custom_sim.h CuDdsSwizzle; the custom layer's files).
// v3.68 FIX1 (audit D2): *hard (may be NULL) = 1 when the file itself is wrong (its size, its DDS header): a permanent
// refusal; 0 for a file that could not be opened or read, or no memory (transient: tried again later).
static int TpLoadPath(const char *path, LONGLONG cap, int swz, BYTE **out, TpDds *t, char *why, size_t whyN, int *hard)
{
    HANDLE f;
    LARGE_INTEGER fs;
    BYTE *buf = NULL;
    DWORD got = 0;
    const char *err;
    if (hard) *hard = 0;
    f = U8CreateFile(path, GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN);  // v3.72 UN372: a custom path is UTF-8
    if (f == INVALID_HANDLE_VALUE) {
        sprintf_s(why, whyN, "cannot open the file (error %lu)", GetLastError());
        return 0;
    }
    if (!GetFileSizeEx(f, &fs) || fs.QuadPart < 128 || fs.QuadPart > cap) {
        CloseHandle(f);
        sprintf_s(why, whyN, "file size out of range");
        if (hard) *hard = 1;
        return 0;
    }
    buf = (BYTE *)VirtualAlloc(NULL, (SIZE_T)fs.QuadPart, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!buf || !ReadFile(f, buf, (DWORD)fs.QuadPart, &got, NULL) || got != (DWORD)fs.QuadPart) {
        sprintf_s(why, whyN, buf ? "read failed (error %lu)" : "no memory for the file (error %lu)", GetLastError());
        CloseHandle(f);
        if (buf) VirtualFree(buf, 0, MEM_RELEASE);
        return 0;
    }
    CloseHandle(f);
    if (swz) CuDdsSwizzle(buf, got);  // v3.68 B CU368
    if ((err = TpDdsParse(buf, got, t)) != NULL) {
        sprintf_s(why, whyN, "%s", err);
        VirtualFree(buf, 0, MEM_RELEASE);
        if (hard) *hard = 1;
        return 0;
    }
    *out = buf;
    return 1;
}
static int TpLoadFile(TpKey key, BYTE **out, TpDds *t, char *why, size_t whyN)  // <key>.dds of [Textures] Folder (256 MB at most)
{
    char path[MAX_PATH];
    sprintf_s(path, sizeof path, "%s\\%016I64x.dds", g_texDir, key);
    return TpLoadPath(path, 0x10000000, 0, out, t, why, whyN, NULL);
}

// The MANAGED replacement (v3.3.5): created through the game's own 0x417480 (pool a[6]), every level filled.
static int TpFillManaged(TpKey key, const BYTE *buf, const TpDds *t, const DWORD *a, HRESULT *hr, DWORD *bytes, char *why,
                         size_t whyN)
{
    DWORD l, r, badLock = 0;
    void *tex;
    *hr = TP_CREATE((void *)a[0], t->w, t->h, t->levels, a[4], t->fmt, a[6], (void **)a[7], a[8]);
    tex = *(void **)a[7];
    if (*hr < 0 || !tex) {
        sprintf_s(why, whyN, "CreateTexture %ux%u %s %u level(s) failed (hr %08lX)", t->w, t->h, TpFmtName(t->fmt),
                  t->levels, (DWORD)*hr);
        return 0;  // nothing was registered (0x417480 registers on success only): the stock path creates it
    }
    *bytes = 0;
    for (l = 0; l < t->levels; ++l) {
        TpLocked lr;
        if (((TpLockFn)VT(tex, 16))(tex, l, &lr, NULL, 0x800 /* D3DLOCK_NOSYSLOCK, as the game */) < 0 || !lr.pBits) {
            ++badLock;
            continue;
        }
        for (r = 0; r < t->rows[l]; ++r)
            memcpy((BYTE *)lr.pBits + (size_t)r * lr.Pitch, buf + t->off[l] + (size_t)r * t->rowBytes[l], t->rowBytes[l]);
        ((TpUnlockFn)VT(tex, 17))(tex, l);
        *bytes += t->size[l];
    }
    if (badLock) Log("textures: %016I64x: LockRect failed on %lu of %u level(s); the texture is in place", key, badLock, t->levels);
    return 1;
}

// Creates the texture from <key>.dds through the game's own 0x417480 and fills every level. 1 = done (*hr set).
static int TpReplace(TpKey key, const DWORD *a, HRESULT *hr, DWORD *bytes, TpDds *t, char *why, size_t whyN)
{
    BYTE *buf = NULL;
    int ok;
    if (!TpLoadFile(key, &buf, t, why, whyN)) return 0;
    ok = TpFillManaged(key, buf, t, a, hr, bytes, why, whyN);
    VirtualFree(buf, 0, MEM_RELEASE);
    return ok;
}

// ---------------------------------------------------------------- v3.68 B CU368: the custom layer (custom.inc)
// A bank texture whose key has custom files: per layer (top first) its textures\<key>.dds, then its widescreen\ file
// when that file's centre is its own (custom_sim.h CuWideMode: the centre is cropped out, origW x s by origH x s, and
// becomes the picture's texture: one file serves the 4:3 shape and the wide ones). A locked or fill Wide Art file is not
// a 4:3 replacement (remembered: not read again here). Every custom replacement is MANAGED (made through 0x417480 as
// [Textures] Pack's), whatever [Textures] Pool says. A bad file is logged once and the next one is tried, then
// [Textures] Folder, then the stock texture. Read on the loader's thread, as [Textures] Pack's files.
typedef struct { char path[MAX_PATH]; int layer, kind, k; } TpCuCand;

static CuFile *TpCuFileLocked(const TpCuCand *c, TpKey key)  // under g_cuLock
{
    CuFile *f = CuCand(c->kind, key, c->k);
    return f && !strcmp(f->path, c->path) ? f : NULL;
}
// (the file is found again by its path: a re-read may have run). v3.68 FIX1 (audit D2): hard = the file itself is wrong
// (header, size, format, geometry): refused for both its uses; else a transient refusal for this use only (the 4:3 crop /
// the bank texture): the next layer this time, the file again at the next load.
static void TpCuBad(const TpCuCand *c, TpKey key, const char *why, int hard)
{
    CuFile *f;
    const char *what = c->kind == CU_KIND_TEX ? "texture" : "Wide Art (4:3 crop)";
    EnterCriticalSection(&g_cuLock);
    if ((f = TpCuFileLocked(c, key)) != NULL) {
        if (hard) CuRefuse(f, CU_BAD_FILE, what, key, why);
        else CuSoft(f, CU_BAD_BANK, what, key, why);
    }
    LeaveCriticalSection(&g_cuLock);
}

// v3.68 FIX1 (CU368-003): the next candidate file of key in the lookup order: top layer first, in a layer textures\ before
// widescreen\ (the two runs merged as they come: no cap, so the next usable layer is always reached). A file refused for
// the bank use, or a Wide Art file known not to be own centre, is skipped. 0 = no more. *kw / *kt: the places in the runs.
static int TpCuNext(TpKey key, int *kw, int *kt, TpCuCand *c)
{
    for (;;) {
        const CuFile *w, *t, *f;
        int kind, k, use;
        EnterCriticalSection(&g_cuLock);
        w = CuCand(CU_KIND_WIDE, key, *kw);
        t = CuCand(CU_KIND_TEX, key, *kt);
        if (!w && !t) {
            LeaveCriticalSection(&g_cuLock);
            return 0;
        }
        if (t && (!w || t->layer <= w->layer)) kind = CU_KIND_TEX, k = (*kt)++, f = t;
        else kind = CU_KIND_WIDE, k = (*kw)++, f = w;
        use = !(f->bad & CU_BAD_BANK) && !(kind == CU_KIND_WIDE && f->modeKnown && f->mode != CU_MODE_OWN);
        if (use) {
            strcpy_s(c->path, MAX_PATH, f->path);
            c->layer = f->layer, c->kind = kind, c->k = k;
        }
        LeaveCriticalSection(&g_cuLock);
        if (use) return 1;
    }
}

// A custom Wide Art file (buf / t) against the bank's original (rec): 1 = own centre, *crop (VirtualAlloc) / *ct its
// 4:3 texture; 0 = not used here (*bad and why: v3.68 FIX1 2 = the file is wrong (format, geometry), 1 = this time only
// (no memory, the original unreadable); 0 when it is locked / fill).
static int TpCuCrop(TpKey key, const TpCuCand *c, const BYTE *rec, BYTE *buf, const TpDds *t, BYTE **crop, TpDds *ct, int *bad,
                    char *why, size_t whyN)
{
    const unsigned w = *(const DWORD *)(rec + 0x20), h = *(const DWORD *)(rec + 0x24), fmt = *(const DWORD *)(rec + 0x28),
                   size0 = *(const DWORD *)(rec + 0x30), off0 = *(const DWORD *)(rec + 0x50);
    CuGeom g;
    BYTE *scratch = NULL;
    const BYTE *orig = NULL;
    int mode = CU_MODE_NONE;
    unsigned s;
    *crop = NULL;
    *bad = 2;
    if (t->fmt != TP_FMT_A8R8G8B8) {
        sprintf_s(why, whyN, "the file is %s: Wide Art needs B8G8R8A8 (32-bit with alpha)", TpFmtName(t->fmt));
        return 0;
    }
    if (CuGeomOf(t->w, t->h, w, h, &g, why, whyN)) return 0;
    if (fmt == TP_FMT_A8R8G8B8 && size0 >= w * h * 4) orig = rec + off0;
    else if (WartIsDxt(fmt)) {
        size_t need, outNeed;
        if (!WartDxtSizes(fmt, w, h, &need, &outNeed) && size0 == need &&
            (scratch = (BYTE *)VirtualAlloc(NULL, outNeed, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)) != NULL &&
            !WartDxtDecode(fmt, rec + off0, size0, w, h, scratch, outNeed))
            orig = scratch;
    }
    __try {
        mode = CuWideMode(buf + t->off[0], t->rowBytes[0], &g, orig, w, h);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        mode = CU_MODE_NONE;
    }
    if (scratch) VirtualFree(scratch, 0, MEM_RELEASE);
    if (mode == CU_MODE_NONE) {
        *bad = 1;  // v3.68 FIX1 (D2): transient
        sprintf_s(why, whyN, "reading the original faulted");
        return 0;
    }
    EnterCriticalSection(&g_cuLock);
    {
        CuFile *f = TpCuFileLocked(c, key);
        if (f) f->modeKnown = 1, f->mode = (BYTE)mode;
    }
    LeaveCriticalSection(&g_cuLock);
    *bad = 0;
    if (mode != CU_MODE_OWN) return 0;
    s = (unsigned)g.scale;
    if ((*crop = (BYTE *)VirtualAlloc(NULL, (SIZE_T)w * s * h * s * 4, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)) == NULL) {
        *bad = 1;  // v3.68 FIX1 (D2): transient
        sprintf_s(why, whyN, "no memory for the 4:3 crop");
        return 0;
    }
    CuCropCentre(*crop, buf + t->off[0], t->rowBytes[0], &g, w);
    memset(ct, 0, sizeof *ct);
    ct->w = w * s, ct->h = h * s, ct->levels = 1, ct->fmt = TP_FMT_A8R8G8B8;
    ct->off[0] = 0, ct->rowBytes[0] = w * s * 4, ct->rows[0] = h * s, ct->size[0] = w * s * h * s * 4;
    return 1;
}

// v3.68 FIX1: CU368-001 / D1 [Custom] MaxMB counts the bank textures alive (CuBankLive; released ones dropped when the
// bytes do not fit); CU368-002 the reservation is undone when the texture cannot be made; CU368-003 every file of the key
// (TpCuNext); D2 the budget, memory and CreateTexture refuse for this load only.
static int TpCustomCreate(TpKey key, const BYTE *rec, const DWORD *a, HRESULT *hr)  // 1 = created (*hr)
{
    TpCuCand c;
    int kw = 0, kt = 0;
    while (TpCuNext(key, &kw, &kt, &c)) {
        BYTE *buf = NULL, *crop = NULL;
        TpDds t, ct;
        char why[200];
        DWORD bytes = 0, l;
        unsigned long long sz = 0;
        int ok, bad = 0, hard = 0;
        if (!TpLoadPath(c.path, CU_FILE_BYTES, 1, &buf, &t, why, sizeof why, &hard)) {
            TpCuBad(&c, key, why, hard);
            continue;
        }
        if (c.kind == CU_KIND_WIDE) {
            const int own = TpCuCrop(key, &c, rec, buf, &t, &crop, &ct, &bad, why, sizeof why);
            VirtualFree(buf, 0, MEM_RELEASE);
            buf = crop;
            if (!own) {
                if (bad) TpCuBad(&c, key, why, bad == 2);
                continue;
            }
            t = ct;
        }
        for (l = 0; l < t.levels; ++l) sz += t.size[l];
        if (!CuBudgetTake(sz, 0)) {  // (the released ones dropped first; D2: transient)
            if (g_cuNoRoom) sprintf_s(why, sizeof why, "no memory to track one more custom texture (CU368-CAP-001)");
            else sprintf_s(why, sizeof why, "past [Custom] MaxMB %d (%.1f MB of custom textures alive, this one %.1f MB)", g_cuMaxMB,
                      CuBudgetUsedMB(), (double)sz / 1048576.0);
            VirtualFree(buf, 0, MEM_RELEASE);
            TpCuBad(&c, key, why, 0);
            continue;
        }
        ok = TpFillManaged(key, buf, &t, a, hr, &bytes, why, sizeof why);
        VirtualFree(buf, 0, MEM_RELEASE);
        if (!ok) {
            CuBudgetGive(sz, 0);  // CU368-002: the reservation undone (nothing was made)
            TpCuBad(&c, key, why, 0);  // (D2: CreateTexture failed: transient)
            continue;
        }
        CuBankLive(*(void **)a[7], (void **)a[7], a[8] ? TP_MAP_B : TP_MAP_A, t.w, t.h, sz);  // D1: counted while alive
        CuNoteReplaced(*(void **)a[7], key, (void **)a[7], a[8] ? TP_MAP_B : TP_MAP_A);
        EnterCriticalSection(&g_cuLock);
        {
            CuFile *f = TpCuFileLocked(&c, key);
            if (f && !f->usedLogged++ && LogQuota(&g_cuLogQ, 60)) {
                const char *nm = CuStockName(key);
                Log("custom: %s%s%s%016I64x%s from \"%s\" (%s): %s %ux%u %s, %u level(s), %.2f MB, MANAGED (the stock %lux%lu %s)",
                    c.kind == CU_KIND_TEX ? "texture " : "4:3 picture ", nm, *nm ? " (" : "", key, *nm ? ")" : "",
                    CuLayerLabel(c.layer), CuRel(c.path), c.kind == CU_KIND_TEX ? "replaced by" : "own centre cropped to",
                    t.w, t.h, TpFmtName(t.fmt), t.levels, TpMB(bytes), a[1], a[2], TpFmtName(a[5]));
            }
        }
        LeaveCriticalSection(&g_cuLock);
        return 1;
    }
    return 0;
}

// ---------------------------------------------------------------- v3.4.0: Pool=1, DEFAULT-pool replacements
// The game's lists of D3D objects (0x417480 registers in 0xED5774 when its last argument is 0, else in 0xED57B4): MSVC
// std::map<object, void **slot>. Map +4 = head (nil sentinel), head +4 = root; node +0 left, +4 parent, +8 right,
// +0xC key (the texture), +0x10 the record's slot, +0x15 isnil. Insert 0x416B80 (&result, &pair) and erase 0x416C60
// (&out, node) are thiscall, ret 8. The arena's release 0x4172C0 Releases the KEY and zeroes *slot, so key and *slot
// must always be the same texture.
typedef struct TpNode { struct TpNode *l, *p, *r; void *key; void **val; BYTE color, isnil; } TpNode;
typedef HRESULT(__stdcall *TpDevCreateTexFn)(void *dev, UINT w, UINT h, UINT levels, DWORD usage, DWORD fmt, DWORD pool,
                                              void **out);
typedef HRESULT(__stdcall *TpDevUpdateTexFn)(void *dev, void *src, void *dst);
typedef ULONG(__stdcall *TpRefFn)(void *o);
typedef HRESULT(__stdcall *TpLevelDescFn)(void *tex, UINT level, DWORD *desc);  // D3DSURFACE_DESC (D3D8): 8 DWORDs
#define TP_ADDREF(o) ((TpRefFn)VT(o, 1))(o)
#define TP_RELEASE(o) ((TpRefFn)VT(o, 2))(o)

typedef struct {
    void *tex;          // the DEFAULT texture (the record's reference is the game's)
    void **pp;          // the record's slot (record + 0x1C)
    DWORD map;          // TP_MAP_A / TP_MAP_B
    TpKey key;
    DWORD w, h, fmt, levels;
    BYTE held;          // a reference of ours over the game's pre-reset release (0x417680)
    BYTE reinsert;      // its list node was erased by that release: insert it again after Reset
    BYTE reset;         // alive at a Reset: the wrapper made its D3D9 side again, empty: refill it
} TpDef;
static TpDef *g_tpDef;
static int g_tpDefN, g_tpDefCap, g_tpDefAdds;
static DWORD g_tpDefMade, g_tpDefFallback, g_tpResets;
static DWORD g_tpDefMoved, g_tpResetNulled;  // v3.69.1 TR3691: slots followed through a move; slots cleared after a reset release

static TpNode *TpMapFind(DWORD map, const void *key)  // read only; NULL = not in the list
{
    TpNode *head = *(TpNode **)(ULONG_PTR)(map + 4), *n;
    int guard = 0;
    if (!head) return NULL;
    for (n = head->p; n && !n->isnil && ++guard < 64;) {
        if ((ULONG_PTR)key < (ULONG_PTR)n->key) n = n->l;
        else if ((ULONG_PTR)key > (ULONG_PTR)n->key) n = n->r;
        else return n;
    }
    return NULL;
}

static int TpMapInsert(DWORD map, void *tex, void **pp)  // the game's own insert; 1 = inserted
{
    struct { void *k; void **v; } pr;
    struct { void *node; BYTE ok, pad[3]; } res;
    pr.k = tex;
    pr.v = pp;
    res.node = NULL;
    res.ok = 0;
    __asm {
        lea eax, pr
        push eax
        lea eax, res
        push eax
        mov ecx, map
        mov eax, 416B80h
        call eax
    }
    return res.ok != 0;
}

static void TpMapErase(DWORD map, TpNode *n)  // the game's own erase (n must be a real node of map)
{
    void *it = NULL;  // the iterator it returns (unused)
    __asm {
        push n
        lea eax, it
        push eax
        mov ecx, map
        mov eax, 416C60h
        call eax
    }
}

// A live entry: still in its list under its slot, the slot still points at it, and (when the wrapper can say) still a
// DEFAULT texture of its size. The list check comes first, so a released object is never touched.
// v3.69.1 TR3691 (crash 2026-12-03 01:07:04): the slot is the list's, not the one at creation: park 0x417330 and unpark
// 0x416540 move a file's slots in the list (the texture stays alive); v3.4.0 required the creation slot and so let the reset
// release free a moved replacement while its record still named it. e->pp follows the list (texreset_sim.h TrsLive).
static int TpDefLive(TpDef *e, int askDesc)
{
    const TpNode *n = TpMapFind(e->map, e->tex);
    DWORD d[8];
    TrsAddr pp = (TrsAddr)(ULONG_PTR)e->pp;
    if (!n || !n->val || TrsLive(1, (TrsAddr)(ULONG_PTR)n->val, (TrsAddr)(ULONG_PTR)*n->val, (TrsAddr)(ULONG_PTR)e->tex, &pp) == TRS_DEAD)
        return 0;
    if ((void **)(ULONG_PTR)pp != e->pp) e->pp = (void **)(ULONG_PTR)pp, ++g_tpDefMoved;
    if (askDesc && ((TpLevelDescFn)VT(e->tex, 14))(e->tex, 0, d) >= 0 &&
        (d[3] != 0 /* Pool */ || d[2] != 0 /* Usage */ || d[6] != e->w || d[7] != e->h))
        return 0;  // the address now belongs to another texture
    return 1;
}

// v3.68 FIX1 (CU368-001 / audit D1): a custom bank texture is alive while the game's list still holds it under its
// record's slot and the slot still points at it (the arena's release 0x4172C0 Releases it and zeroes the slot; the list
// is read first, the slot only when the list names it). Only the game's memory is read: the texture object itself is never
// touched (no AddRef / Release / GetLevelDesc on a pointer that may be gone). A texture made later at the same address is a
// new object: texpack.inc TexCreate drops the old entry (CuBankForget). A fault reading the lists keeps the entry (asked
// again at the next sweep).
static int TpCuAlive(const CuLiveTex *e)
{
    int r = 1;
    __try {
        const TpNode *n = TpMapFind((DWORD)e->map, e->tex);
        TrsAddr pp = (TrsAddr)(ULONG_PTR)e->pp;  // v3.69.1 TR3691: the list's slot, wherever the game moved the file (was n->val == e->pp)
        r = n && n->val && TrsLive(1, (TrsAddr)(ULONG_PTR)n->val, (TrsAddr)(ULONG_PTR)*n->val, (TrsAddr)(ULONG_PTR)e->tex, &pp) != TRS_DEAD;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r = 1;
    }
    return r;
}

static int TpDefAdd(void *tex, void **pp, DWORD map, TpKey key, const TpDds *t)  // under g_tpLock; 0 = no memory
{
    TpDef *e = NULL;
    int i;
    if ((++g_tpDefAdds & 255) == 0) {  // drop the entries whose texture the arena has released (no node any more)
        for (i = 0; i < g_tpDefN;)
            if (g_tpDef[i].tex != tex && !TpDefLive(&g_tpDef[i], 0)) g_tpDef[i] = g_tpDef[--g_tpDefN];
            else ++i;
    }
    for (i = 0; i < g_tpDefN; ++i)
        if (g_tpDef[i].tex == tex) { e = &g_tpDef[i]; break; }  // a new object at a released one's address
    if (!e) {
        if (g_tpDefN == g_tpDefCap) {
            const int nc = g_tpDefCap ? g_tpDefCap * 2 : 256;
            TpDef *p = (TpDef *)realloc(g_tpDef, nc * sizeof *p);
            if (!p) return 0;
            g_tpDef = p;
            g_tpDefCap = nc;
        }
        e = &g_tpDef[g_tpDefN++];
    }
    memset(e, 0, sizeof *e);
    e->tex = tex;
    e->pp = pp;
    e->map = map;
    e->key = key;
    e->w = t->w;
    e->h = t->h;
    e->fmt = t->fmt;
    e->levels = t->levels;
    return 1;
}

// A SYSTEMMEM copy of the file (every level written whole, so all of it is dirty for UpdateTexture).
static int TpStage(void *dev, const BYTE *buf, const TpDds *t, void **out, char *why, size_t whyN)
{
    void *stg = NULL;
    DWORD l, r;
    HRESULT h = ((TpDevCreateTexFn)VT(dev, 20))(dev, t->w, t->h, t->levels, 0, t->fmt, 2 /* SYSTEMMEM */, &stg);
    if (h < 0 || !stg) {
        sprintf_s(why, whyN, "staging CreateTexture %ux%u %s (SYSTEMMEM) failed (hr %08lX)", t->w, t->h, TpFmtName(t->fmt),
                  (DWORD)h);
        return 0;
    }
    for (l = 0; l < t->levels; ++l) {
        TpLocked lr;
        if (((TpLockFn)VT(stg, 16))(stg, l, &lr, NULL, 0) < 0 || !lr.pBits) {
            sprintf_s(why, whyN, "staging LockRect failed on level %lu", l);
            TP_RELEASE(stg);
            return 0;
        }
        for (r = 0; r < t->rows[l]; ++r)
            memcpy((BYTE *)lr.pBits + (size_t)r * lr.Pitch, buf + t->off[l] + (size_t)r * t->rowBytes[l], t->rowBytes[l]);
        ((TpUnlockFn)VT(stg, 17))(stg, l);
    }
    *out = stg;
    return 1;
}

// Uploads the file into dst (a DEFAULT texture of the file's size, format and levels). The wrapper's CreateTexture says
// S_OK even when its D3D9 texture could not be made; UpdateTexture then fails, so this is also the check that dst exists.
static int TpUpload(void *dev, const BYTE *buf, const TpDds *t, void *dst, char *why, size_t whyN)
{
    void *stg;
    HRESULT h;
    if (!TpStage(dev, buf, t, &stg, why, whyN)) return 0;
    h = ((TpDevUpdateTexFn)VT(dev, 29))(dev, stg, dst);
    TP_RELEASE(stg);
    if (h < 0) {
        sprintf_s(why, whyN, "UpdateTexture to the DEFAULT texture failed (hr %08lX)", (DWORD)h);
        return 0;
    }
    return 1;
}

// Pool=1 at load: the DEFAULT texture, filled and registered as 0x417480 would (*pp, then the list). Falls back to the
// MANAGED path (v3.3.5) when a step fails; file problems fail both (as in v3.3.5).
// v3.70 P1 PK370: from bytes in memory (buf / *t: the file, or the poke overlay's DDS); buf stays the caller's.
static int TpReplaceDefaultBuf(TpKey key, const BYTE *buf, const DWORD *a, HRESULT *hr, DWORD *bytes, const TpDds *t, char *why,
                               size_t whyN)
{
    void *const dev = (void *)a[0];
    void **const pp = (void **)a[7];
    const DWORD map = a[8] ? TP_MAP_B : TP_MAP_A;
    void *tex = NULL;
    HRESULT h = 0;
    int ok;
    char why2[160];
    why2[0] = 0;
    if (a[4] || a[6] != 1)
        sprintf_s(why2, sizeof why2, "the game asked for usage %lu, pool %lu", a[4], a[6]);
    else if ((h = ((TpDevCreateTexFn)VT(dev, 20))(dev, t->w, t->h, t->levels, 0, t->fmt, 0 /* DEFAULT */, &tex)) < 0 || !tex) {
        sprintf_s(why2, sizeof why2, "CreateTexture (DEFAULT) failed (hr %08lX)", (DWORD)h);
        tex = NULL;
    } else if (!TpUpload(dev, buf, t, tex, why2, sizeof why2)) {
        TP_RELEASE(tex);
        tex = NULL;
    } else {
        int tracked;
        *pp = tex;
        if (TpMapInsert(map, tex, pp) && TpMapFind(map, tex)) {
            DWORD l;
            *hr = 0;
            for (*bytes = 0, l = 0; l < t->levels; ++l) *bytes += t->size[l];
            EnterCriticalSection(&g_tpLock);
            tracked = TpDefAdd(tex, pp, map, key, t);
            ++g_tpDefMade;
            if (!tracked) Log("textures: %016I64x: no memory to track the DEFAULT texture; a device reset releases it", key);
            LeaveCriticalSection(&g_tpLock);
            return 1;
        }
        sprintf_s(why2, sizeof why2, "the game's list did not take it");
        *pp = NULL;
        TP_RELEASE(tex);
        tex = NULL;
    }
    ok = TpFillManaged(key, buf, t, a, hr, bytes, why, whyN);  // v3.3.5's path
    if (ok) {
        EnterCriticalSection(&g_tpLock);
        ++g_tpDefFallback;
        Log("textures: %016I64x: no DEFAULT texture (%s); MANAGED used", key, why2);
        LeaveCriticalSection(&g_tpLock);
    }
    return ok;
}
static int TpReplaceDefault(TpKey key, const DWORD *a, HRESULT *hr, DWORD *bytes, TpDds *t, char *why, size_t whyN)
{
    BYTE *buf = NULL;
    int ok;
    if (!TpLoadFile(key, &buf, t, why, whyN)) return 0;
    ok = TpReplaceDefaultBuf(key, buf, a, hr, bytes, t, why, whyN);
    VirtualFree(buf, 0, MEM_RELEASE);
    return ok;
}

// A MANAGED texture of the stock bank data in the record (as the stock copy loop: each level's stored bytes verbatim).
static void *TpStockManaged(void *dev, const BYTE *rec)
{
    const DWORD w = *(const DWORD *)(rec + 0x20), h = *(const DWORD *)(rec + 0x24), fmt = *(const DWORD *)(rec + 0x28),
                lv = *(const DWORD *)(rec + 0x2C);
    void *tex = NULL;
    DWORD l;
    if (!w || !h || w > 4096 || h > 4096 || !lv || lv > 8) return NULL;
    if (((TpDevCreateTexFn)VT(dev, 20))(dev, w, h, lv, 0, fmt, 1 /* MANAGED */, &tex) < 0 || !tex) return NULL;
    for (l = 0; l < lv; ++l) {
        const DWORD sz = *(const DWORD *)(rec + 0x30 + 4 * l), off = *(const DWORD *)(rec + 0x50 + 4 * l);
        TpLocked lr;
        if (!sz || sz > 0x4000000 || !off) break;
        if (((TpLockFn)VT(tex, 16))(tex, l, &lr, NULL, 0x800) < 0 || !lr.pBits) {
            if (!l) {
                TP_RELEASE(tex);
                return NULL;
            }
            break;
        }
        memcpy(lr.pBits, rec + off, sz);
        ((TpUnlockFn)VT(tex, 17))(tex, l);
    }
    return tex;
}

// A MANAGED texture of the file, not registered (for a swap after Reset).
static void *TpFileManaged(void *dev, const BYTE *buf, const TpDds *t)
{
    void *tex = NULL;
    DWORD l, r;
    if (((TpDevCreateTexFn)VT(dev, 20))(dev, t->w, t->h, t->levels, 0, t->fmt, 1 /* MANAGED */, &tex) < 0 || !tex)
        return NULL;
    for (l = 0; l < t->levels; ++l) {
        TpLocked lr;
        if (((TpLockFn)VT(tex, 16))(tex, l, &lr, NULL, 0x800) < 0 || !lr.pBits) {
            TP_RELEASE(tex);
            return NULL;
        }
        for (r = 0; r < t->rows[l]; ++r)
            memcpy((BYTE *)lr.pBits + (size_t)r * lr.Pitch, buf + t->off[l] + (size_t)r * t->rowBytes[l], t->rowBytes[l]);
        ((TpUnlockFn)VT(tex, 17))(tex, l);
    }
    return tex;
}

// v3.69.1 TR3691: the game's reset release 0x417680 (0x417170 per list: GetLevelDesc, Pool 0 -> Release + erase the node)
// never clears the slot (the stock game's bank textures are all MANAGED). A DEFAULT replacement we do not hold (untracked:
// TpDefAdd without memory, a list read that faulted) would leave its record naming a freed object. Before the release each
// such node is noted (texreset_sim.h TrsNullCandidate: DEFAULT, not held, its slot in the file arena gArena 0x11B6000
// base / end, a texture record behind it); after it, a slot whose node went and that still names the texture is set to NULL,
// the game's "not made yet" (made again at its next use, through the hooks). Under g_tpLock; the game's memory under __try.
// v3.69.1 Codex TR3691-001: room for every node both maps can hold (TrsCollectMap visits at most TRS_NODE_MAX nodes a
// map: two steps a node), so no eligible texture is ever left unnoted (3 MB of .bss; real maps hold a few thousand)
#define TRS_NODE_MAX 131072
#define TRS_CAND_MAX (2 * TRS_NODE_MAX)
static struct { DWORD map; void *tex; void **slot; } g_trsCand[TRS_CAND_MAX];
static int g_trsCandN, g_trsCandOver;
static int TrsHeld(const void *tex)
{
    int i;
    for (i = 0; i < g_tpDefN; ++i)
        if (g_tpDef[i].tex == tex && g_tpDef[i].held) return 1;
    return 0;
}
static void TrsCollectMap(DWORD map, TrsAddr lo, TrsAddr hi)
{
    TpNode *stack[96];
    TpNode *head, *n;
    int sp = 0, guard = 0;
    __try {
        head = *(TpNode **)(ULONG_PTR)(map + 4);
        if (!head) return;
        n = head->p;
        while ((n && !n->isnil) || sp) {
            if (++guard > 2 * TRS_NODE_MAX) break;  // v3.69.1 TR3691-001: two steps a node
            if (n && !n->isnil) {
                if (sp == 96) break;  // (a red-black tree of 2^48 nodes: never)
                stack[sp++] = n;
                n = n->l;
                continue;
            }
            n = stack[--sp];
            {
                void *const tex = n->key;
                void **const slot = n->val;
                DWORD d[8];
                const BYTE *rec;
                int def = 0;
                if (tex && slot && !TrsHeld(tex)) {
                    def = ((TpLevelDescFn)VT(tex, 14))(tex, 0, d) >= 0 && d[3] == 0 /* Pool DEFAULT */;
                    rec = (const BYTE *)slot - 0x1C;
                    if (def && TrsNullCandidate(1, 0, (TrsAddr)(ULONG_PTR)slot, lo, hi, *(const DWORD *)(rec + 0x20),
                                                *(const DWORD *)(rec + 0x24), *(const DWORD *)(rec + 0x2C))) {
                        if (g_trsCandN < TRS_CAND_MAX) {
                            g_trsCand[g_trsCandN].map = map, g_trsCand[g_trsCandN].tex = tex, g_trsCand[g_trsCandN].slot = slot;
                            ++g_trsCandN;
                        } else
                            ++g_trsCandOver;
                    }
                }
            }
            n = n->r;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
static void TrsCollect(void)
{
    TrsAddr lo = 0, hi = 0;
    g_trsCandN = g_trsCandOver = 0;
    __try {
        lo = (TrsAddr) * (volatile DWORD *)0x11B6000;  // gArena: base, cur, end (heap_551e40.c; enemies.inc EnmEnsureFileKeys)
        hi = (TrsAddr) * (volatile DWORD *)0x11B6008;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return;
    }
    TrsCollectMap(TP_MAP_A, lo, hi);
    TrsCollectMap(TP_MAP_B, lo, hi);
}
static void TrsClear(void)
{
    int i, k = 0;
    for (i = 0; i < g_trsCandN; ++i) {
        __try {
            if (TrsShouldNull(TpMapFind(g_trsCand[i].map, g_trsCand[i].tex) != NULL, (TrsAddr)(ULONG_PTR)*g_trsCand[i].slot,
                              (TrsAddr)(ULONG_PTR)g_trsCand[i].tex))
                *g_trsCand[i].slot = NULL, ++k;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    g_tpResetNulled += (DWORD)k;
    if (k || g_trsCandOver || g_tpDefMoved)
        Log("textures: device reset %lu: %d slot(s) of untracked DEFAULT texture(s) the reset released set to none (made again at "
            "their next draw)%s; %lu replacement(s) followed to where the game moved their files this session",
            g_tpResets + 1, k, g_trsCandOver ? ", ANOMALY: more noted than the list holds" : "", g_tpDefMoved);
    g_trsCandN = 0;
}

// 0x402E17 (was `call 0x417680`, inside the reset 0x402CD0, game thread): one reference of ours on every live DEFAULT
// replacement over the game's release of its DEFAULT objects, so only their list nodes go.
static void __cdecl TpBeforeReset(void)
{
    int i;
    EnterCriticalSection(&g_tpLock);
    for (i = 0; i < g_tpDefN;) {
        TpDef *e = &g_tpDef[i];
        if (!TpDefLive(e, 1)) {  // released by the arena (or its address reused): forget it
            *e = g_tpDef[--g_tpDefN];
            continue;
        }
        TP_ADDREF(e->tex);
        e->held = 1;
        e->reinsert = 0;
        e->reset = 1;
        ++i;
    }
    TrsCollect();  // v3.69.1 TR3691: the DEFAULT bank textures we do not hold (their slots are cleared after the release)
    LeaveCriticalSection(&g_tpLock);
    ((void(__cdecl *)(void))0x417680)();  // the game: Release + erase every DEFAULT texture / buffer in its lists
    EnterCriticalSection(&g_tpLock);
    TrsClear();  // v3.69.1 TR3691
    for (i = 0; i < g_tpDefN; ++i) {
        TpDef *e = &g_tpDef[i];
        if (!e->held) continue;
        e->held = 0;
        if (TpMapFind(e->map, e->tex)) TP_RELEASE(e->tex);  // the game kept it (its GetLevelDesc failed): ours goes
        else e->reinsert = 1;  // the game's reference went, ours is now the record's; *pp still points at it
    }
    LeaveCriticalSection(&g_tpLock);
}

// Swaps entry e's texture for nt (MANAGED): out of the list, released, the record pointed at nt, nt into the list.
static void TpSwap(TpDef *e, void *nt)
{
    TpNode *n = TpMapFind(e->map, e->tex);
    if (n && n->val == e->pp) TpMapErase(e->map, n);
    TpkSwapNote(e->tex, nt);  // v3.70 P1 PK370: the poke key table follows
    TP_RELEASE(e->tex);
    *e->pp = nt;
    TpMapInsert(e->map, nt, e->pp);
}

// Entry e becomes MANAGED: a copy of its file (buf / t when already read), else the stock texture of its record.
// 1 = from the file, 2 = stock, 0 = nothing could be made (e is kept as it is). Not ours to look after when 1 or 2.
static int TpToManaged(void *dev, TpDef *e, const BYTE *buf, const TpDds *t)
{
    BYTE *own = NULL;
    TpDds t2;
    char why[160];
    void *nt = NULL;
    int k = 0, mine = 0;
    if (!buf && TpkSourceLoad(e->key, &own, &t2, why, sizeof why, &mine)) {  // v3.70 P1 PK370: the poke overlay first
        buf = own;
        t = &t2;
        if (!mine) own = NULL;  // the overlay's bytes: not freed here
    }
    if (buf && (nt = TpFileManaged(dev, buf, t)) != NULL) k = 1;
    else if ((nt = TpStockManaged(dev, (const BYTE *)e->pp - 0x1C)) != NULL) k = 2;
    if (own) VirtualFree(own, 0, MEM_RELEASE);
    if (nt) TpSwap(e, nt);
    return k;
}

// 0x402E2E (was `call 0x5230D0`, right after Reset; hr = its result): the nodes back, then every texture refilled.
static void __cdecl TpAfterReset(HRESULT hr)
{
    void *const dev = (void *)DEV;
    DWORD t0 = GetTickCount(), refilled = 0, toFile = 0, toStock = 0, blank = 0, lost = 0, n = 0;
    int i;
    MEMORYSTATUSEX ms;
    EnterCriticalSection(&g_tpLock);
    for (i = 0; i < g_tpDefN; ++i) {
        TpDef *e = &g_tpDef[i];
        if (!e->reinsert) continue;
        e->reinsert = 0;
        if (!TpMapFind(e->map, e->tex) && !TpMapInsert(e->map, e->tex, e->pp)) ++lost;
    }
    ++g_tpResets;
    if (hr < 0) {
        // Safety: a failed Reset could be caused by a DEFAULT texture the wrapper could not let go of, and the game tries
        // again every frame. Every DEFAULT replacement becomes MANAGED now (v3.3.5's state; MANAGED textures can be made
        // while the device is lost) and later loads stay MANAGED for the rest of the session.
        for (i = 0; i < g_tpDefN;) {
            const int k = g_tpDef[i].reset ? TpToManaged(dev, &g_tpDef[i], NULL, NULL) : 0;
            ++n;
            if (k == 1) ++toFile;
            else if (k == 2) ++toStock;
            else {
                ++blank;
                ++i;
                continue;
            }
            g_tpDef[i] = g_tpDef[--g_tpDefN];
        }
        g_texPool = 0;
        Log("textures: device reset %lu failed (hr %08lX): Pool=1 is off for the rest of this session; of %lu DEFAULT "
            "replacement(s) %lu are now MANAGED from their files, %lu stock, %lu left as they were%s", g_tpResets, (DWORD)hr,
            n, toFile, toStock, blank, lost ? "; the list did not take some back" : "");
        LeaveCriticalSection(&g_tpLock);
        return;
    }
    for (i = 0; i < g_tpDefN;) {
        TpDef *e = &g_tpDef[i];
        BYTE *buf = NULL;
        TpDds t;
        char why[160];
        int fileOk, same, own = 0;
        if (!e->reset) {
            ++i;
            continue;
        }
        e->reset = 0;
        ++n;
        fileOk = TpkSourceLoad(e->key, &buf, &t, why, sizeof why, &own);  // v3.70 P1 PK370: the poke overlay first, else the file
        same = fileOk && t.w == e->w && t.h == e->h && t.fmt == e->fmt && t.levels == e->levels;
        if (same && TpUpload(dev, buf, &t, e->tex, why, sizeof why)) {
            ++refilled;
            if (own) VirtualFree(buf, 0, MEM_RELEASE);
            ++i;
            continue;
        }
        if (fileOk && !same) sprintf_s(why, sizeof why, "the file changed (now %ux%u %s)", t.w, t.h, TpFmtName(t.fmt));
        {
            const TpKey key = e->key;
            const int k = TpToManaged(dev, e, fileOk ? buf : NULL, fileOk ? &t : NULL);  // the file read once, or not at all
            if (buf && own) VirtualFree(buf, 0, MEM_RELEASE);  // v3.70 P1 PK370: the overlay's bytes stay
            if (k == 1) ++toFile;
            else if (k == 2) ++toStock;
            else ++blank;
            if (toFile + toStock + blank <= 20)
                Log("textures: %016I64x not refilled after the reset (%s): %s", key, why,
                    k == 1 ? "a MANAGED copy of the file is used" : k == 2 ? "the stock texture is back"
                                                                   : "kept, empty (nothing else could be made)");
            if (!k) {
                ++i;
                continue;
            }
        }
        g_tpDef[i] = g_tpDef[--g_tpDefN];  // MANAGED now: not ours to look after
    }
    ms.dwLength = sizeof ms;
    if (GlobalMemoryStatusEx(&ms))
        Log("textures: device reset %lu: %lu of %lu DEFAULT replacement(s) refilled from their files in %lu ms; %lu now "
            "MANAGED from the file, %lu stock, %lu empty%s; address space in use %.0f of %.0f MB", g_tpResets, refilled, n,
            GetTickCount() - t0, toFile, toStock, blank, lost ? "; the list did not take some back" : "",
            TpMB(ms.ullTotalVirtual - ms.ullAvailVirtual), TpMB(ms.ullTotalVirtual));
    LeaveCriticalSection(&g_tpLock);
}

static const DWORD g_tp5230 = 0x5230D0;
static __declspec(naked) void hkTexAfterReset(void)  // 0x402E2E; esi = Reset's HRESULT (0x402E2C mov esi,eax)
{
    __asm {
        pushad
        push esi
        call TpAfterReset
        add esp, 4
        popad
        jmp dword ptr [g_tp5230]  // the replaced call (returns to 0x402E33)
    }
}

// The five hooks' common part. rec = the texture record, a = 0x417480's nine arguments (a[-1] = the return address).
// v3.68 FIX1: *cu = 1 when the texture is a custom one (TpCustomCreate tracked it).
// v3.70 P1 PK370: *keyOut / *keyed = the texture's key when it was hashed (the poke key table notes it).
static HRESULT TexCreateBody(const BYTE *rec, DWORD *a, int *replaced, int *cu, TpKey *keyOut, int *keyed)
{
    const DWORD size0 = *(const DWORD *)(rec + 0x30), off0 = *(const DWORD *)(rec + 0x50);
    TpKey key;
    BYTE *seen;
    int want = 0, skip, cuSkipLog = 0;  // v3.68 B CU368: + skip, cuSkipLog
    // v3.68 FIX1 (audit R2): the hooks are in for the custom layer only ([Textures] Pack=0, LogTextures=0) and it has
    // nothing to look up now (Your Content Off, or no custom texture / Wide Art file listed): no hash, no lookup, the
    // game's own call at once. v3.70 P1 PK370: not while the poke receiver runs (it needs every key).
    if (!g_texPack && !g_texLog && !g_tpkOn && !(g_cuEnabled && (g_cuList[CU_KIND_TEX].n || g_cuList[CU_KIND_WIDE].n)))
        return TP_CREATE((void *)a[0], a[1], a[2], a[3], a[4], a[5], a[6], (void **)a[7], a[8]);
    if (!size0 || size0 > 0x4000000 || !off0) return TP_CREATE((void *)a[0], a[1], a[2], a[3], a[4], a[5], a[6], (void **)a[7], a[8]);
    key = TpKeyOf(rec + off0, size0);
    *keyOut = key;
    *keyed = 1;
    EnterCriticalSection(&g_tpLock);
    if (!g_tpScanned) TpScan();
    ++g_tpCreated;
    seen = TpSeen(key);
    if (g_texLog && seen && !(*seen & TP_SEEN_LOGGED)) {
        *seen |= TP_SEEN_LOGGED;
        Log("textures: load %016I64x %lux%lu %s %lu level(s) (site %08lX)", key, a[1], a[2], TpFmtName(a[5]), a[3], a[-1] - 5);
    }
    if (g_texPack && TpIn(g_tpHave, g_tpHaveN, key) && !(seen && (*seen & TP_SEEN_BAD))) {
        if (TpIn(g_tpSkip, g_tpSkipN, key)) {
            if (seen && !(*seen & TP_SEEN_SKIPPED)) {
                *seen |= TP_SEEN_SKIPPED;
                Log("textures: %016I64x.dds ignored: the key is in exclude.txt (Playable Eileen writes this texture live)", key);
            }
        } else
            want = 1;
    }
    skip = TpIn(g_tpSkip, g_tpSkipN, key);  // v3.68 B CU368: exclude.txt holds for the custom layer too
    if (skip && seen && !(*seen & TP_SEEN_CUSKIP) && g_cuEnabled && (CuHasKey(CU_KIND_TEX, key) || CuHasKey(CU_KIND_WIDE, key)))
        *seen |= TP_SEEN_CUSKIP, cuSkipLog = 1;
    LeaveCriticalSection(&g_tpLock);
    if (cuSkipLog)
        Log("custom: %016I64x: its custom files are not used for the texture: the key is in exclude.txt (Playable Eileen writes this "
            "texture live)", key);
    // v3.70 P1 PK370: a poke of SH4 Texture Studio's live preview first (the session's overlay; never an excluded key), then
    // the custom layer, [Textures] Folder, stock. Pool=1 makes it DEFAULT as a Folder file (refilled from the overlay after a
    // reset); a failure falls through to the layers below.
    if (!skip && g_tpkOn) {
        const BYTE *ob = NULL;
        TpDds ot;
        int have;
        EnterCriticalSection(&g_tpLock);
        have = TpkOvGet(key, &ob, &ot);
        // v3.75 F-08: ob stays valid past the lock: the only frees of overlay bytes (TpkOvSet / TpkOvDrop, from TpkFrameEnd
        // at FrameEndC 0x415202) run on the game's main thread, as this hook does (the five texture-create sites; the game
        // makes every Direct3D call there), and neither TpReplaceDefaultBuf nor TpFillManaged can reach a frame end.
        // A free from any other thread would need the bytes held (copied or counted) across the create.
        LeaveCriticalSection(&g_tpLock);
        if (have) {
            HRESULT hr = 0;
            DWORD bytes = 0;
            char why[160];
            why[0] = 0;
            if (g_texPool ? TpReplaceDefaultBuf(key, ob, a, &hr, &bytes, &ot, why, sizeof why)
                          : TpFillManaged(key, ob, &ot, a, &hr, &bytes, why, sizeof why)) {
                *replaced = 1;
                CuNoteReplaced(*(void **)a[7], key, (void **)a[7], a[8] ? TP_MAP_B : TP_MAP_A);  // as a Folder replacement (Route C)
                EnterCriticalSection(&g_tpLock);
                ++g_tpReplaced;
                LeaveCriticalSection(&g_tpLock);
                LogV("texture poke: %016I64x made from the live preview's poke (%ux%u %s)", key, ot.w, ot.h, TpFmtName(ot.fmt));
                return hr;
            }
            Log("texture poke: %016I64x: the poke could not be made at load (%s); the layers below are used", key, why);
        }
    }
    // v3.68 B CU368: the custom layer first (custom.inc: the loose files, the packs), then [Textures] Folder, then stock
    if (!skip && g_cuEnabled && (CuHasKey(CU_KIND_TEX, key) || CuHasKey(CU_KIND_WIDE, key))) {
        HRESULT hr = 0;
        if (TpCustomCreate(key, rec, a, &hr)) {
            *replaced = 1;
            *cu = 1;  // v3.68 FIX1
            EnterCriticalSection(&g_tpLock);
            ++g_tpReplaced;
            if (seen) *seen |= TP_SEEN_REPLACED;
            LeaveCriticalSection(&g_tpLock);
            return hr;
        }
    }
    if (want) {
        HRESULT hr = 0;
        DWORD bytes = 0, now;
        TpDds t;
        char why[160];
        if (g_texPool ? TpReplaceDefault(key, a, &hr, &bytes, &t, why, sizeof why)
                      : TpReplace(key, a, &hr, &bytes, &t, why, sizeof why)) {
            unsigned __int64 stock = 0;
            DWORD l;
            for (l = 0; l < a[3] && l < 8; ++l) stock += *(const DWORD *)(rec + 0x30 + 4 * l);
            *replaced = 1;
            CuNoteReplaced(*(void **)a[7], key, (void **)a[7], a[8] ? TP_MAP_B : TP_MAP_A);  // v3.68 B CU368: Route C (the stock Wide Art sides under the replaced picture)
            EnterCriticalSection(&g_tpLock);
            ++g_tpReplaced;
            g_tpBytesNew += bytes;
            g_tpBytesStock += stock;
            if (seen && !(*seen & TP_SEEN_REPLACED)) {
                *seen |= TP_SEEN_REPLACED;
                Log("textures: replaced %016I64x: %lux%lu %s -> %ux%u %s, %u level(s), %.2f MB (stock %.2f MB)", key, a[1],
                    a[2], TpFmtName(a[5]), t.w, t.h, TpFmtName(t.fmt), t.levels, TpMB(bytes), TpMB(stock));
            }
            now = GetTickCount();
            if (now - g_tpLastSummary > 3000) {
                MEMORYSTATUSEX ms;
                ms.dwLength = sizeof ms;
                g_tpLastSummary = now;
                if (!GlobalMemoryStatusEx(&ms)) {
                } else if (g_texPool)  // v3.4.0: the pool in the line
                    Log("textures: %lu of %lu bank texture(s) replaced so far, %.1f MB created for them (stock %.1f MB); "
                        "pool DEFAULT (%lu made, %lu fell back to MANAGED); address space in use %.0f of %.0f MB",
                        g_tpReplaced, g_tpCreated, TpMB(g_tpBytesNew), TpMB(g_tpBytesStock), g_tpDefMade,
                        g_tpDefFallback, TpMB(ms.ullTotalVirtual - ms.ullAvailVirtual), TpMB(ms.ullTotalVirtual));
                else
                    Log("textures: %lu of %lu bank texture(s) replaced so far, %.1f MB created for them (stock %.1f MB); "
                        "pool MANAGED; address space in use %.0f of %.0f MB", g_tpReplaced, g_tpCreated, TpMB(g_tpBytesNew),
                        TpMB(g_tpBytesStock), TpMB(ms.ullTotalVirtual - ms.ullAvailVirtual), TpMB(ms.ullTotalVirtual));
            }
            LeaveCriticalSection(&g_tpLock);
            return hr;
        }
        EnterCriticalSection(&g_tpLock);
        if (seen) *seen |= TP_SEEN_BAD;  // not tried again this session
        Log("textures: %016I64x.dds not used (%s); the stock texture is kept", key, why);
        LeaveCriticalSection(&g_tpLock);
    }
    return TP_CREATE((void *)a[0], a[1], a[2], a[3], a[4], a[5], a[6], (void **)a[7], a[8]);
}
static HRESULT __cdecl TexCreate(const BYTE *rec, DWORD *a, int *replaced)
{
    int cu = 0, keyed = 0;
    TpKey key = 0;
    const HRESULT hr = TexCreateBody(rec, a, replaced, &cu, &key, &keyed);
    // v3.70 P1 PK370: the poke key table: every bank texture made (replaced or not), by its key, list and slot
    if (g_tpkOn && keyed && hr >= 0) TpkNoteLive(*(void **)a[7], (void **)a[7], a[8] ? TP_MAP_B : TP_MAP_A, key);
    // v3.68 FIX1 (D1): a texture made at the address of a tracked custom one: that one was released (one test while none is
    // tracked)
    if (!cu && hr >= 0 && g_cuLive.n) CuBankForget(*(void **)a[7]);
    // v3.68 FIX3 (CU368-ROUTEC-002 / -003): the same for the Route C table, for every creation that is not a replacement;
    // a replacement made just now (custom or [Textures] Pack: TexCreateBody / TpCustomCreate noted it) is the new texture's
    // own entry and stays
    if (hr >= 0 && !*replaced) CuReplForget(*(void **)a[7]);
    // v3.69.1 TR3691: a stock texture made at a released replacement's address is not ours: its entry goes (TpDefLive now
    // follows the list's slot, so a stale entry must not adopt the new object)
    if (hr >= 0 && !*replaced && g_tpDefN) {
        void *const t = *(void **)a[7];
        int i;
        EnterCriticalSection(&g_tpLock);
        for (i = 0; i < g_tpDefN; ++i)
            if (g_tpDef[i].tex == t && !g_tpDef[i].held) {
                g_tpDef[i] = g_tpDef[--g_tpDefN];
                break;
            }
        LeaveCriticalSection(&g_tpLock);
    }
    return hr;
}

// 0x42AB0B / 0x42AC62 / 0x42AD2D / 0x417979: record in ebx; a replaced texture sets edi (the level count) to 0.
static __declspec(naked) void hkTexCreateEbx(void)
{
    __asm {
        push 0                  // [esp] = replaced
        mov eax, esp
        push eax
        lea eax, [esp + 0Ch]    // 0x417480's arguments (above the flag and the return address)
        push eax
        push ebx
        call TexCreate
        add esp, 0Ch
        pop ecx
        test ecx, ecx
        jz done
        xor edi, edi            // `test edi,edi / jle` skips the stock copy loop
    done:
        ret
    }
}

// 0x417A7E: record in edi; the level count is the caller's [esp+38h] after the call ([esp+3Ch] here, at entry).
static __declspec(naked) void hkTexCreateEdi(void)
{
    __asm {
        push 0
        mov eax, esp
        push eax
        lea eax, [esp + 0Ch]
        push eax
        push edi
        call TexCreate
        add esp, 0Ch
        pop ecx
        test ecx, ecx
        jz done
        mov dword ptr [esp + 3Ch], 0  // `mov eax,[esp+38h] / test eax,eax / jle` skips the stock copy loop
    done:
        ret
    }
}

static void TexPackReadIni(void)
{
    g_texPack = IniInt("Textures", "Pack") ? 1 : 0;
    g_texLog = IniInt("Textures", "LogTextures") ? 1 : 0;
    g_texPool = IniInt("Textures", "Pool") == 1 ? 1 : 0;  // v3.4.0
    IniStr("Textures", "Folder", g_texFolderIni, sizeof g_texFolderIni);
    U8Normalize(g_texFolderIni, sizeof g_texFolderIni);  // v3.75 E3-08: UTF-8 (an ACP value turned into UTF-8)
    if (!g_texFolderIni[0]) strcpy_s(g_texFolderIni, sizeof g_texFolderIni, "textures");
    if (g_texFolderIni[1] == ':' || (g_texFolderIni[0] == '\\' && g_texFolderIni[1] == '\\'))
        strcpy_s(g_texDir, sizeof g_texDir, g_texFolderIni);
    else
        U8JoinDir(g_texDir, sizeof g_texDir, g_dir, g_texFolderIni);  // g_dir ends with a backslash; v3.75 E3-08: one UTF-8 path
    {
        size_t n = strlen(g_texDir);
        while (n && (g_texDir[n - 1] == '\\' || g_texDir[n - 1] == '/')) g_texDir[--n] = 0;
    }
    Log("settings: [Textures] Pack %d, LogTextures %d, Pool %d (%s), Folder \"%s\"", g_texPack, g_texLog, g_texPool,
        g_texPool ? "DEFAULT" : "MANAGED", g_texFolderIni);
}

static void TexPackInstall(void)  // DllMain (Init), before the game's code runs
{
    static const Site kSites[5] = {
        { 0x42AB0B, { 0xE8, 0x70, 0xC9, 0xFE, 0xFF, 0x83, 0xC4, 0x24, 0x33, 0xF6, 0x85, 0xFF, 0x7E }, 13 },
        { 0x42AC62, { 0xE8, 0x19, 0xC8, 0xFE, 0xFF, 0x83, 0xC4, 0x24, 0x33, 0xF6, 0x85, 0xFF, 0x7E }, 13 },
        { 0x42AD2D, { 0xE8, 0x4E, 0xC7, 0xFE, 0xFF, 0x83, 0xC4, 0x24, 0x33, 0xF6, 0x85, 0xFF, 0x7E }, 13 },
        { 0x417979, { 0xE8, 0x02, 0xFB, 0xFF, 0xFF, 0x83, 0xC4, 0x24, 0x33, 0xF6, 0x85, 0xFF, 0x7E }, 13 },
        { 0x417A7E, { 0xE8, 0xFD, 0xF9, 0xFF, 0xFF, 0x8B, 0x44, 0x24, 0x38, 0x83, 0xC4, 0x24, 0x33, 0xF6, 0x85, 0xC0, 0x7E }, 17 },
    };
    // v3.4.0, Pool=1: the two device-reset sites in 0x402CD0 (checked with their neighbours; both or none)
    static const Site kReset[2] = {
        { 0x402E12, { 0xE8, 0x59, 0xFE, 0xFF, 0xFF, 0xE8, 0x64, 0x48, 0x01, 0x00, 0xA1, 0x94, 0x7D, 0x6E, 0x00 }, 15 },
        { 0x402E29, { 0xFF, 0x51, 0x38, 0x8B, 0xF0, 0xE8, 0x9D, 0x02, 0x12, 0x00, 0x48, 0x50 }, 12 },
    };
    int i, n = 0;
    // v3.68 B CU368: + custom textures / Wide Art (also with Pack=0); v3.70 P1 PK370: + the poke receiver (REFINED_ANSWER 6)
    if (!g_texPack && !g_texLog && !CuTexHooksWanted() && !g_tpkOn) return;
    InitializeCriticalSection(&g_tpLock);
    if (g_texPool && !g_texPack) g_texPool = 0;
    if (g_texPool) {  // v3.75 G2-N05: Pool=1 holds DEFAULT textures across a Reset, verified only on GOG's wrapper over the
        char d9[MAX_PATH];  // system d3d9; dgVoodoo2 (a d3d9.dll in the game folder, as loghealth.inc / perfhud.inc tell it) is not
        sprintf_s(d9, sizeof d9, "%sd3d9.dll", g_dir);
        if (GetFileAttributesA(d9) != INVALID_FILE_ATTRIBUTES) {
            Log("textures: [Textures] Pool=1 is ignored with dgVoodoo2 (d3d9.dll in the game folder): replacements stay MANAGED, so "
                "a device reset cannot fail on them");
            g_texPool = 0;
        }
    }
    if (g_texPool) {
        if (!SiteOk(&kReset[0]) || !SiteOk(&kReset[1])) {
            Log("textures: the device reset code 00402E12 / 00402E29 is not stock: Pool=1 cannot keep DEFAULT textures "
                "across a reset, so replacements stay MANAGED");
            g_texPool = 0;
        } else if (!PokeBranch(0x402E17, 0xE8, (const void *)TpBeforeReset, 5)) {
            Log("textures: 00402E17 could not be patched: replacements stay MANAGED");
            g_texPool = 0;
        } else if (!PokeBranch(0x402E2E, 0xE8, (const void *)hkTexAfterReset, 5)) {
            static const BYTE kStock[5] = { 0xE8, 0x64, 0x48, 0x01, 0x00 };
            Poke(0x402E17, kStock, 5);  // both or none
            Log("textures: 00402E2E could not be patched: replacements stay MANAGED");
            g_texPool = 0;
        } else
            Log("textures: Pool=1: replacements in D3DPOOL_DEFAULT; device reset hooks at 00402E17 / 00402E2E");
    }
    for (i = 0; i < 5; ++i) {
        if (!SiteOk(&kSites[i])) {
            Log("textures: %08lX is not the stock loader call: left (textures created there stay stock)", kSites[i].va);
            continue;
        }
        if (PokeBranch(kSites[i].va, 0xE8, i < 4 ? (const void *)hkTexCreateEbx : (const void *)hkTexCreateEdi, 5)) ++n;
    }
    g_tpInstalled = n > 0;  // v3.68 B CU368
    if (n) g_cuAlive = TpCuAlive;  // v3.68 FIX1 (D1): the custom bank textures' live count reads the game's lists
    Log("textures: %d/5 bank texture loader hooks in place (%s)%s", n,
        !g_texPack ? (g_texLog ? "LogTextures only, nothing replaced" : "[Textures] Pack=0: nothing replaced from its folder")
        : g_texPool ? "replacement on, pool DEFAULT" : "replacement on, pool MANAGED",
        CuTexHooksWanted() ? "; your own content first (" OWN_DIR "\\custom\\: textures, own-centre pictures at 4:3; MANAGED)" : "");
}

#include "poke.inc"  // v3.70 P1 PK370: the Texture Poke receiver (SH4 Texture Studio's live preview)
