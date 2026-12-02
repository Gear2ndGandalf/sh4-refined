// ================================================================ v3.63 WA363: Wide Art (aspect research stage 2d)
// The user (2026-11-29, staging/aspect_research/REPORT.md stage 2): "I approve as it looks pretty incredible so far. If I
// or other users see any issues we will return to some to do 'Art Authoring' later." Until a picture has its Wide Art
// its sides are plain Black (w4's WS363); cut-scenes stay Black; the art ships in the Refined package (the user,
// 2026-11-29: "leave it in so the mod is super user friendly to install") as <game>\SH4Refined\widescreen\, and the
// mod works the same without it (black sides).
// Pure rules and the pack format: wideart_sim.h (test\wideart_sim_test.c), PACK_FORMAT.md of the round folder
// (staging/v363_feedback/w7_wideart/); the pack is made by tools\wideart_pack.py.
//
// Where it runs (no exe byte is patched; inside Menus43's byte-checked hooks):
// - Flush (0x564210, the entry): the title / Options / Button Config grid (return 0x553286, MenuBackdrop=Sides) and the
//   Load Game screen (return 0x570584): WartFlushArt rewrites the batch (u moved into the wide texture, a side quad added
//   on each side, the same colour / alpha) and flushes it once with the wide texture bound (the game bound the
//   original: keepTexture = 1), in the interface set. The grid's two cross-fading layers each draw it so.
// - SpriteDraw40 (0x565840) for MenuPillars' pictures: WartSpriteArt widens the sprite by whole texels (the game's u(x)
//   kept) and lets the game draw it with the wide texture (the record's texture pointer and the header's width swapped
//   for that one call, then put back).
// - The 4:3 clip (REPORT 3.4 point 4): for the rest of a frame in which Wide Art was drawn, interface-set flushes and
//   sprites get two user clip planes at the 4:3 box, so nothing the game draws past it shows over the art. Hidden
//   switch [Window] WideArtClip=0.
//   v3.64 WS364: also for the rest of a frame in which the backdrop got black strips (menuwide.inc MwGridPick ->
//   WartBlackArm), so the Options page slide does not show over them either. Hidden switch [Window] BlackSidesClip=0.
// Texture life: a picture's file is read on a worker thread the first time the picture is seen (black until it is
// ready, a frame or two), checked against the original on the game thread (the centre byte for byte), and made a
// MANAGED texture (it survives device resets as the game's own MANAGED textures do). At most WART_LIVE_MAX are alive; one
// not drawn for WART_IDLE_MS is released at a frame end. A texture of an old device is dropped, never touched.
#include "wideart_sim.h"

#define WART_LIVE_MAX 3          // wide textures alive at once (2048 x 512 x 4 = 4 MB each, MANAGED: plus D3D's system copy)
#define WART_IDLE_MS 30000u      // a wide texture not drawn for this long is released (at a frame end)
#define WART_SEEN_MAX 48         // (site, key, size) log lines a start
#define WART_MAX_VERTS 4000      // the largest batch rewritten (the grid: 8 x 8 cells x 6 = 384)
#define WART_SLOT_CAP 10000      // vertices a batch slot holds (280000 bytes / 28)
enum { WART_IDLE, WART_LOADING, WART_READ, WART_READY, WART_BAD };

typedef struct {
    WartInfo m;
    int file;                  // <key>.dds is in the folder
    volatile LONG state;       // WART_IDLE ..; WART_READ / WART_BAD set by the reader thread after buf / why
    BYTE *buf;                 // the file (VirtualAlloc), until it is checked
    DWORD bufN, asked;         // its size; GetTickCount when the read was asked for
    char why[160];             // why it is not used (WART_BAD)
    void *tex, *dev;           // the wide texture (MANAGED, ours) and its device
    unsigned texW, texH;
    DWORD lastUse;
    int badLogged;
} WartArt;
static WartArt g_wartArt[WART_MAX];
static int g_wartN, g_wartScanned, g_wartFiles;
static const char *g_wartPackWhy;            // why there is no pack (the folder or manifest missing / unreadable)
static char g_wartFolderIni[MAX_PATH], g_wartDir[MAX_PATH];
static int g_wartClipIni = 1, g_wartClipDead;  // [Window] WideArtClip (hidden); clip planes refused by the device
static volatile LONG g_wartReading;          // a reader thread is running (one at a time)
static DWORD g_wartFrame, g_wartArtFrame;      // frames ended (WartFrameEnd) and the frame the last Wide Art was drawn in
static DWORD g_mwBlackFrame;                   // v3.64 WS364: the frame black strips were last drawn beside the backdrop (WartBlackArm)
static volatile LONG g_wartLogQ, g_wartFaultQ;
typedef struct { DWORD site; TpKey key; int w, h; } WartSeen;
static WartSeen g_wartSeen[WART_SEEN_MAX];
static int g_wartSeenN;

typedef HRESULT(STDMETHODCALLTYPE *WartCreateTex_t)(void *, UINT, UINT, UINT, DWORD, DWORD, DWORD, void **);
typedef HRESULT(STDMETHODCALLTYPE *WartLock_t)(void *, UINT, int *, const RECT *, DWORD);  // out: { Pitch, pBits }
typedef HRESULT(STDMETHODCALLTYPE *WartUnlock_t)(void *, UINT);
typedef HRESULT(STDMETHODCALLTYPE *WartGetTex_t)(void *, DWORD, void **);
typedef HRESULT(STDMETHODCALLTYPE *WartSetTex_t)(void *, DWORD, void *);
typedef HRESULT(STDMETHODCALLTYPE *WartGetRS_t)(void *, DWORD, DWORD *);
typedef HRESULT(STDMETHODCALLTYPE *WartSetRS_t)(void *, DWORD, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *WartClipPlane_t)(void *, DWORD, float *);
// IDirect3DDevice8: CreateTexture 20, SetClipPlane 48, GetClipPlane 49, SetRenderState 50, GetRenderState 51,
// GetTexture 60, SetTexture 61; IDirect3DTexture8: LockRect 16, UnlockRect 17 (as texpack.inc / items_draw.inc)
enum { WARTV_CREATETEX = 20, WARTV_SETCLIP = 48, WARTV_GETCLIP = 49, WARTV_SETRS = 50, WARTV_GETRS = 51, WARTV_GETTEX = 60, WARTV_SETTEX = 61 };
#define WART_RS_CLIPPLANEENABLE 152  // D3DRS_CLIPPLANEENABLE

// ---------------------------------------------------------------- settings and the pack's manifest
static void WartReadIni(void)  // MwReadIni
{
    if (g_iniFallback) g_wartFolderIni[0] = 0;
    else GetPrivateProfileStringA("Window", "WideArtFolder", "", g_wartFolderIni, sizeof g_wartFolderIni, g_iniPath);
    if (!g_wartFolderIni[0]) strcpy_s(g_wartFolderIni, sizeof g_wartFolderIni, "SH4Refined\\widescreen");
    if (g_wartFolderIni[1] == ':' || (g_wartFolderIni[0] == '\\' && g_wartFolderIni[1] == '\\'))
        strcpy_s(g_wartDir, sizeof g_wartDir, g_wartFolderIni);
    else
        sprintf_s(g_wartDir, sizeof g_wartDir, "%s%s", g_dir, g_wartFolderIni);  // g_dir ends with a backslash
    {
        size_t n = strlen(g_wartDir);
        while (n && (g_wartDir[n - 1] == '\\' || g_wartDir[n - 1] == '/')) g_wartDir[--n] = 0;
    }
    g_wartClipIni = g_iniFallback ? 1 : GetPrivateProfileIntA("Window", "WideArtClip", 1, g_iniPath) != 0;
    g_mwBlackClipIni = g_iniFallback ? 1 : GetPrivateProfileIntA("Window", "BlackSidesClip", 1, g_iniPath) != 0;  // v3.64 WS364 (hidden)
}

static void WartScan(void)  // game thread, the first full-screen picture seen with MenuSides=WideArt
{
    char path[MAX_PATH], line[512];
    FILE *f = NULL;
    int fmt = -1, no = 0, refused = 0, i;
    g_wartScanned = 1;
    if (GetFileAttributesA(g_wartDir) == INVALID_FILE_ATTRIBUTES) {
        g_wartPackWhy = "the Wide Art folder is missing";
        Log("wide art: no pack: %s is missing: every picture gets black sides", g_wartDir);
        return;
    }
    sprintf_s(path, sizeof path, "%s\\manifest.tsv", g_wartDir);
    if (fopen_s(&f, path, "r") || !f) {
        g_wartPackWhy = "manifest.tsv is missing";
        Log("wide art: no pack: %s cannot be read: every picture gets black sides", path);
        return;
    }
    while (fgets(line, sizeof line, f)) {
        WartInfo m;
        const char *r = WartParseLine(line, &m, &fmt);
        ++no;
        if (r && !*r) continue;
        if (fmt != WART_FORMAT) break;  // a data line before "format<TAB>1", or another format: the whole pack is refused
        if (r) {
            if (refused++ < 5) Log("wide art: manifest.tsv line %d refused: %s", no, r);
            continue;
        }
        for (i = 0; i < g_wartN && g_wartArt[i].m.key != m.key; ++i) {}
        if (i < g_wartN) {
            Log("wide art: manifest.tsv line %d: %016I64x is listed twice: the first line is used", no, m.key);
            continue;
        }
        if (g_wartN >= WART_MAX) {
            Log("wide art: manifest.tsv has more than %d pictures: the rest are not used", WART_MAX);
            break;
        }
        memset(&g_wartArt[g_wartN], 0, sizeof g_wartArt[0]);
        g_wartArt[g_wartN].m = m;
        sprintf_s(path, sizeof path, "%s\\%016I64x.dds", g_wartDir, m.key);
        g_wartArt[g_wartN].file = GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES;
        g_wartFiles += g_wartArt[g_wartN].file;
        ++g_wartN;
    }
    fclose(f);
    if (fmt != WART_FORMAT) {
        g_wartN = g_wartFiles = 0;
        g_wartPackWhy = "manifest.tsv is not format 1";
        Log("wide art: no pack: %s\\manifest.tsv is not \"format<TAB>%d\" (found %d): every picture gets black sides", g_wartDir,
            WART_FORMAT, fmt);
        return;
    }
    if (!g_wartN) g_wartPackWhy = "the pack lists no picture";
    Log("wide art: pack %s: %d picture(s) listed, %d with their file%s; drawn as one wider picture, black where a picture "
        "has none; 4:3 clip %s", g_wartDir, g_wartN, g_wartFiles, refused ? " (some lines refused, above)" : "",
        g_wartClipIni ? "on" : "off ([Window] WideArtClip=0)");
}

// ---------------------------------------------------------------- the original picture and its key
// v3.63.1 WF363: a picture's header (the flush's tex, the sprite's +0x18) holds only its size (u16 width +0 / height
// +4, read by 0x42AE20); its pixels are in the bank record of the same index, the one the game binds (0x42ACD0): the
// sprite keeps it at +0x20 (part +0x24), a batch's is found in the bank around the header (wideart_sim.h WartBankOf;
// the reasons, the decomp structs and the proof there). v3.63.0 read the header's +0xC as a Direct3D part offset; it
// is 0, so no picture ever qualified. Read only: nothing is created or bound here.
typedef struct { const BYTE *hdr; BYTE *d3d; const BYTE *l0; DWORD n; unsigned w, h; } WartOrig;
static int WartOrigOf(const BYTE *hdr, const BYTE *rec, int sel, const void *bound, WartOrig *o, char *why, size_t whyN)
{
    WartPart p;
    const char *r;
    *why = 0;
    __try {
        if (!hdr) {
            strcpy_s(why, whyN, "no texture header");
            return 0;
        }
        if (!rec) {  // a batch: the bank's record of the header's index (0x42ABD0's file + offsets[n + i])
            MEMORY_BASIC_INFORMATION mi;
            const BYTE *lo, *bank;
            unsigned idx = 0, n = 0;
            if (!VirtualQuery(hdr, &mi, sizeof mi) || mi.State != MEM_COMMIT) {
                sprintf_s(why, whyN, "the header %p is not in committed memory", hdr);
                return 0;
            }
            lo = (const BYTE *)mi.BaseAddress;  // the walk back stays inside the header's own region
            if ((ULONG_PTR)hdr - (ULONG_PTR)lo > WART_BANK_SPAN) lo = hdr - WART_BANK_SPAN;
            if ((bank = WartBankOf(hdr, lo, &idx, &n)) == NULL) {
                sprintf_s(why, whyN, "no texture bank found within %u bytes before the header", (unsigned)(hdr - lo));
                return 0;
            }
            if ((rec = WartBankRecord(bank, idx, n, why, whyN)) == NULL) return 0;
        }
        if ((r = WartPartOf(hdr, rec, sel, bound, &p, why, whyN)) != NULL) return 0;
        o->hdr = hdr;
        o->d3d = (BYTE *)p.part;
        o->l0 = p.l0;
        o->n = p.n;
        o->w = p.w;
        o->h = p.h;
        (void)*(volatile const BYTE *)(o->l0 + o->n - 1);  // the whole level is readable (else the fault below)
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        sprintf_s(why, whyN, "reading the header %p, its bank or record faulted", hdr);
        return 0;
    }
    return 1;
}

typedef struct { const BYTE *hdr, *l0; DWORD n; unsigned fp; TpKey key; int art; } WartMemo;
static WartMemo g_wartMemo[16];
static int g_wartMemoNext;

// The art index of a picture (-1: none) and its key (*key 0 when it was not worth hashing: no picture of its size in
// the pack). The MD5 of level 0 (1 MB: a few ms) runs once per header, then a 16-word fingerprint re-checks it.
static int WartArtOf(const WartOrig *o, TpKey *key)
{
    int i, sized = 0;
    unsigned fp;
    *key = 0;
    for (i = 0; i < g_wartN; ++i) sized |= g_wartArt[i].m.origW == (int)o->w && g_wartArt[i].m.origH == (int)o->h;
    if (!sized) return -1;
    __try {
        fp = WartFingerprint(o->l0, o->n);
        for (i = 0; i < 16; ++i)
            if (g_wartMemo[i].hdr == o->hdr && g_wartMemo[i].l0 == o->l0 && g_wartMemo[i].n == o->n && g_wartMemo[i].fp == fp) {
                *key = g_wartMemo[i].key;
                return g_wartMemo[i].art;
            }
        *key = TpKeyOf(o->l0, o->n);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *key = 0;
        return -1;
    }
    {
        WartMemo *mm = &g_wartMemo[g_wartMemoNext++ & 15];
        mm->hdr = o->hdr, mm->l0 = o->l0, mm->n = o->n, mm->fp = fp, mm->key = *key, mm->art = -1;
        for (i = 0; i < g_wartN; ++i)
            if (g_wartArt[i].m.key == *key) mm->art = i;
        return mm->art;
    }
}

// ---------------------------------------------------------------- loading
static DWORD WINAPI WartReadThread(LPVOID p)  // reads <key>.dds whole; WART_READ (buf set) or WART_BAD (why set)
{
    WartArt *a = (WartArt *)p;
    char path[MAX_PATH];
    HANDLE f;
    LARGE_INTEGER fs;
    DWORD got = 0;
    BYTE *buf = NULL;
    sprintf_s(path, sizeof path, "%s\\%016I64x.dds", g_wartDir, a->m.key);
    f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (f == INVALID_HANDLE_VALUE) sprintf_s(a->why, sizeof a->why, "cannot open the file (error %lu)", GetLastError());
    else if (!GetFileSizeEx(f, &fs) || fs.QuadPart < 128 || fs.QuadPart > 0x4000000) sprintf_s(a->why, sizeof a->why, "file size out of range");
    else if (!(buf = (BYTE *)VirtualAlloc(NULL, (SIZE_T)fs.QuadPart, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)))
        sprintf_s(a->why, sizeof a->why, "no memory for the file (error %lu)", GetLastError());
    else if (!ReadFile(f, buf, (DWORD)fs.QuadPart, &got, NULL) || got != (DWORD)fs.QuadPart) {
        sprintf_s(a->why, sizeof a->why, "read failed (error %lu)", GetLastError());
        VirtualFree(buf, 0, MEM_RELEASE);
        buf = NULL;
    }
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    a->buf = buf;
    a->bufN = got;
    InterlockedExchange(&a->state, buf ? WART_READ : WART_BAD);
    InterlockedExchange(&g_wartReading, 0);
    return 0;
}

// v3.63 V363-001 (Codex WA363-001): a texture of an older device is released too, guarded (the DofFreeOld pattern:
// that device's objects may already be gone); a fault is logged once and the texture forgotten.
static void WartReleaseOld(WartArt *a)
{
    __try {
        ((Release_t)VT(a->tex, VT_RELEASE))(a->tex);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        static int s_logged;
        if (!s_logged++) LogAnomaly("wide art", "releasing a texture of an older Direct3D device faulted: forgotten (logged once)");
    }
}
static void WartRelease(WartArt *a)  // the texture goes (an older device's guarded); the entry can load again later
{
    if (a->tex) {
        if (a->dev == DEV) ((Release_t)VT(a->tex, VT_RELEASE))(a->tex);
        else WartReleaseOld(a);  // v3.63 V363-001
    }
    a->tex = a->dev = NULL;
    InterlockedExchange(&a->state, WART_IDLE);
}

static void WartBadLine(WartArt *a)  // once per picture: why its file is not used (the reader's reasons too)
{
    if (!a->badLogged++ && LogQuota(&g_wartLogQ, 40))
        Log("wide art: %016I64x (%s) not used: %s: black sides for it this session", a->m.key, a->m.name, a->why);
}

static void WartBad(WartArt *a, const char *why)
{
    if (why != a->why) strcpy_s(a->why, sizeof a->why, why);
    if (a->buf) VirtualFree(a->buf, 0, MEM_RELEASE);
    a->buf = NULL;
    InterlockedExchange(&a->state, WART_BAD);
    WartBadLine(a);
}

// The checked file becomes a MANAGED texture of texW (the next power of two) x orig_h; the art's last texel fills the
// columns past it (WartPadRow). 1 = ready.
static int WartMakeTexture(WartArt *a, const WartOrig *o)
{
    void *dev = DEV, *tex = NULL;
    TpDds t;
    const char *why = WartCheckArt(a->buf, a->bufN, &a->m, o->l0, o->n, TP_FMT_A8R8G8B8, o->w, o->h, &t);
    struct { int pitch; BYTE *bits; } lr;
    HRESULT hr;
    unsigned r, live = 0, i, oldest = 0;
    char b[160];
    if (why) {
        WartBad(a, why);
        return 0;
    }
    for (i = 0; i < (unsigned)g_wartN; ++i)  // WART_LIVE_MAX: the least recently drawn one goes first
        if (g_wartArt[i].state == WART_READY) {
            if (!live++ || g_wartArt[i].lastUse < g_wartArt[oldest].lastUse) oldest = i;
        }
    if (live >= WART_LIVE_MAX) WartRelease(&g_wartArt[oldest]);
    a->texW = WartPow2((unsigned)a->m.artW);
    a->texH = o->h;
    hr = dev ? ((WartCreateTex_t)VT(dev, WARTV_CREATETEX))(dev, a->texW, a->texH, 1, 0, TP_FMT_A8R8G8B8, 1 /* MANAGED */, &tex) : E_FAIL;
    if (FAILED(hr) || !tex) {
        sprintf_s(b, sizeof b, "CreateTexture %ux%u failed (hr %08lX)", a->texW, a->texH, (DWORD)hr);
        WartBad(a, b);
        return 0;
    }
    if (FAILED(((WartLock_t)VT(tex, 16))(tex, 0, (int *)&lr, NULL, 0)) || !lr.bits) {
        ((Release_t)VT(tex, VT_RELEASE))(tex);
        WartBad(a, "LockRect failed");
        return 0;
    }
    for (r = 0; r < a->texH; ++r)
        WartPadRow((unsigned int *)(lr.bits + (size_t)r * lr.pitch), (const unsigned int *)(a->buf + t.off[0] + (size_t)r * t.rowBytes[0]),
                 (unsigned)a->m.artW, a->texW);
    ((WartUnlock_t)VT(tex, 17))(tex, 0);
    VirtualFree(a->buf, 0, MEM_RELEASE);
    a->buf = NULL;
    a->tex = tex;
    a->dev = dev;
    a->lastUse = GetTickCount();
    InterlockedExchange(&a->state, WART_READY);
    if (LogQuota(&g_wartLogQ, 40))
        Log("wide art: %016I64x (%s) ready: %dx%u (the original %ux%u at column %d) as a %ux%u texture, %.1f MB, %lu ms after "
            "it was first seen", a->m.key, a->m.name, a->m.artW, a->texH, o->w, o->h, a->m.x0, a->texW, a->texH,
            (double)a->texW * a->texH * 4.0 / 1048576.0, GetTickCount() - a->asked);
    return 1;
}

// The wide texture of art i for this draw, or NULL (black this time: missing, loading, refused). Game thread.
static void *WartTexture(int i, const WartOrig *o, const char **why)
{
    WartArt *a = &g_wartArt[i];
    *why = NULL;
    if (a->state == WART_READY && a->dev != DEV) {  // a new device: the old texture is released (guarded) and made again
        if (LogQuota(&g_wartLogQ, 40)) Log("wide art: %016I64x: the device changed: the texture is made again", a->m.key);
        WartRelease(a);  // v3.63 V363-001: was forgotten without a Release (a leak per device change)
    }
    switch (a->state) {
    case WART_READY:
        a->lastUse = GetTickCount();
        return a->tex;
    case WART_READ:
        return WartMakeTexture(a, o) ? a->tex : NULL;
    case WART_BAD:
        WartBadLine(a);  // (the reader thread's reasons are logged here, on the game thread)
        *why = a->why;
        return NULL;
    case WART_LOADING:
        *why = "";  // (not logged: a frame or two)
        return NULL;
    }
    if (!a->file) {
        *why = "its file is missing";
        return NULL;
    }
    *why = "";
    if (InterlockedCompareExchange(&g_wartReading, 1, 0) != 0) return NULL;  // one read at a time: next frame
    {
        HANDLE th;
        a->asked = GetTickCount();
        InterlockedExchange(&a->state, WART_LOADING);
        if ((th = CreateThread(NULL, 0, WartReadThread, a, 0, NULL)) != NULL) CloseHandle(th);
        else {
            InterlockedExchange(&g_wartReading, 0);
            WartBad(a, "no reader thread");
        }
    }
    return NULL;
}

// ---------------------------------------------------------------- the log: once per (picture site, key, size)
static int WartFirst(DWORD site, TpKey key)
{
    const int w = *(int *)0x5D524C, h = *(int *)0x5D5250;
    int i;
    for (i = 0; i < g_wartSeenN; ++i)
        if (g_wartSeen[i].site == site && g_wartSeen[i].key == key && g_wartSeen[i].w == w && g_wartSeen[i].h == h) return 0;
    if (g_wartSeenN >= WART_SEEN_MAX) return 0;
    g_wartSeen[g_wartSeenN].site = site, g_wartSeen[g_wartSeenN].key = key, g_wartSeen[g_wartSeenN].w = w, g_wartSeen[g_wartSeenN].h = h;
    ++g_wartSeenN;
    return 1;
}

static void WartLineArt(DWORD site, const WartArt *a, int mask)
{
    if (WartFirst(site, a->m.key))
        Log("menus wide: %s (from %08lX) at %dx%d: Wide Art %016I64x (%s, %dx%d), %s", MwWhat(site), site, *(int *)0x5D524C,
            *(int *)0x5D5250, a->m.key, a->m.name, a->m.artW, a->m.rows,
            mask == 3 ? "both sides" : mask == 1 ? "left side" : mask == 2 ? "right side" : "no side to fill");
}

// v3.63.1 WF363: once per picture (a picture without a key by its header, named in the line; v3.63.0 logged only the
// first picture of a site and size)
static void WartLineNone(DWORD site, const BYTE *hdr, TpKey key, const char *why)
{
    if (!why || !*why) return;  // loading: no line (the next draws decide)
    if (WartFirst(site | 0x80000000u, key ? key : (TpKey)(ULONG_PTR)hdr))
        Log("menus wide: %s (from %08lX) at %dx%d: no Wide Art (%s; header %08lX): black", MwWhat(site), site,
            *(int *)0x5D524C, *(int *)0x5D5250, why, (DWORD)(ULONG_PTR)hdr);
}

// The art (or the reason there is none) of a picture about to be drawn. NULL = none (black). v3.63.1 WF363: rec / sel /
// bound as WartOrigOf (the sprite's record and part; a batch: NULL, -1 and the texture the game bound).
static WartArt *WartFind(const BYTE *hdr, const BYTE *rec, int sel, const void *bound, DWORD site, WartOrig *o, void **tex)
{
    TpKey key = 0;
    const char *why = NULL;
    char b[160];
    int i;
    *tex = NULL;
    if (!g_wartScanned) WartScan();
    if (g_wartPackWhy) why = g_wartPackWhy;
    else if (!WartOrigOf(hdr, rec, sel, bound, o, b, sizeof b)) why = b;  // v3.63.1 WF363: the failed check named
    else if ((i = WartArtOf(o, &key)) < 0) {
        if (key) sprintf_s(b, sizeof b, "%016I64x is not in the pack", key), why = b;
        else why = "no picture of its size in the pack";
    } else if ((*tex = WartTexture(i, o, &why)) != NULL)
        return &g_wartArt[i];
    WartLineNone(site, hdr, key, why);
    return NULL;
}

// ---------------------------------------------------------------- drawing
static int WartWanted(void)
{
    return g_mwSides == MW_SIDES_WIDEART && !g_mwDead && g_menuPillars && g_haveConsts && g_scale2d > 1.001f;
}

static void WartFault(DWORD site)
{
    g_mwDead = 1;  // menuwide's switch: no sides drawn by us for the rest of the start (MenuPillars' black stays)
    if (LogQuota(&g_wartFaultQ, 2))
        LogAnomaly("wide art", "drawing the Wide Art of %s (from %08lX) faulted: black sides (and the stretched backdrop) for "
                   "the rest of this start", MwWhat(site), site);
}

// Flush, before MwGridPick. 1 = the picture was drawn with its Wide Art (Flush returns). With no art for this picture
// but Wide Art already drawn this frame by an earlier layer of the grid, *world = 0 and no strips (the art stays beside
// the 4:3 layer).
static int WartFlushArt(DWORD site, int *world, const MwFlushArgs *fa)
{
    static float keep[12 * 7];
    WartOrig o;
    WartArt *a;
    void *tex, *old = NULL, *dev = DEV;
    MwExtent e;
    WartSide side[2];
    const char *why;
    float scrL, scrR, unit, wn, hn, *v;
    int b, used = -1, n = 0, i, k, mask;
    DWORD colour, count0;
    if (site != MW_SITE_GRID && site != MW_SITE_LOAD) return 0;  // (every flush passes here: the cheapest test first)
    // keepTexture (a char argument: its low byte) = 1: the game bound the original itself; mode 0: space 0
    if (!WartWanted() || !g_flushTramp || !dev || (BYTE)fa->mode != 0 || (BYTE)fa->a6 != 1 || !fa->tex) return 0;
    if (site == MW_SITE_GRID && (g_mwBack != MW_BACK_SIDES || !*world)) return 0;
    if (DrawingOffscreen()) return 0;
    for (b = 0; b < BATCH_SLOTS; ++b)  // one picture: exactly one slot in use, a triangle list
        if (BATCH_USED(b) && BATCH_COUNT(b)) {
            if (used >= 0) return 0;
            used = b;
            n = (int)BATCH_COUNT(b);
        }
    if (used < 0 || n < 3 || n > WART_MAX_VERTS || n + 12 > WART_SLOT_CAP || n % 3 || (BATCH_TYPE(used) != 2 && BATCH_TYPE(used) != 3))
        return 0;
    v = (float *)BATCH_VERTS(used);
    colour = *(const DWORD *)(v + 4);
    for (i = 1; i < n; ++i)
        if (*(const DWORD *)(v + i * 7 + 4) != colour) return 0;  // one colour (the grid's, the Load picture's)
    if (!MwBatchExtent(v, n, 7, &e)) return 0;
    {   // v3.63.1 WF363: the texture the game bound (keepTexture): picks the part of a record of several (only compared)
        void *bound = NULL;
        if (FAILED(((WartGetTex_t)VT(dev, WARTV_GETTEX))(dev, 0, &bound))) bound = NULL;
        else if (bound) ((Release_t)VT(bound, VT_RELEASE))(bound);  // the game's record keeps its own reference
        a = WartFind((const BYTE *)fa->tex, NULL, -1, bound, site, &o, &tex);
    }
    if (a == NULL) {
        if (site == MW_SITE_GRID && g_wartFrame && g_wartArtFrame == g_wartFrame) *world = 0;  // the art drawn under it stays
        return 0;
    }
    WartScreen(CANVAS_W, g_scale2d, *(int *)0x5D524C, &scrL, &scrR, &unit);
    mask = WartBatchSides(&a->m, e.x0, e.x1, e.uAtX0, e.uAtX1, scrL, scrR, unit, &side[0], &side[1], &why);
    if (mask <= 0) {
        if (mask < 0) WartLineNone(site, o.hdr, a->m.key, why);
        return 0;  // (0: the picture reaches both edges: the game's own draw)
    }
    {   // the flush divides u / v by its width / height arguments, else by the header's size (0x564210)
        const float aw = *(const float *)&fa->a8, ah = *(const float *)&fa->a9;
        wn = aw > 0.0f && ah > 0.0f ? aw : (float)o.w;
        hn = aw > 0.0f && ah > 0.0f ? ah : (float)o.h;
    }
    count0 = BATCH_COUNT(used);
    memcpy(keep, v + n * 7, sizeof keep);
    for (i = 0; i < n; ++i) {  // the picture: u into the wide texture's centre (the original's texels, byte for byte)
        v[i * 7 + 5] = WartBatchU(v[i * 7 + 5] + (float)a->m.x0, wn, a->texW);
        v[i * 7 + 6] = WartBatchV(v[i * 7 + 6], hn, a->texH);
    }
    for (k = n, b = 0; b < 2; ++b) {  // the side quads: (x0,y0) (x1,y0) (x0,y1) / (x1,y0) (x1,y1) (x0,y1)
        static const int kRight[6] = { 0, 1, 0, 1, 1, 0 }, kBottom[6] = { 0, 0, 1, 0, 1, 1 };
        if (!(mask & (1 << b))) continue;
        for (i = 0; i < 6; ++i, ++k) {
            float *p = v + k * 7;
            p[0] = kRight[i] ? side[b].x1 : side[b].x0;
            p[1] = kBottom[i] ? e.y1 : e.y0;
            p[2] = v[2];
            p[3] = v[3];
            *(DWORD *)(p + 4) = colour;
            p[5] = WartBatchU(kRight[i] ? side[b].uR : side[b].uL, wn, a->texW);
            p[6] = WartBatchV(kBottom[i] ? e.v1 : e.v0, hn, a->texH);
        }
    }
    *(DWORD *)(0x12F6DC8 + used * 12) = (DWORD)k;
    __try {
        if (FAILED(((WartGetTex_t)VT(dev, WARTV_GETTEX))(dev, 0, &old))) old = NULL;  // the original the game bound (AddRef'd)
        ((WartSetTex_t)VT(dev, WARTV_SETTEX))(dev, 0, tex);
        if (!g_ifaceSet) Apply2D(&g_iface);
        g_flushTramp(fa->a0, fa->a1, fa->a2, fa->a3, fa->a4, fa->a5, fa->a6, fa->tex, fa->a8, fa->a9, fa->tex2, fa->a11,
                     fa->a12, fa->mode);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_mwDead = 2;
    }
    ((WartSetTex_t)VT(dev, WARTV_SETTEX))(dev, 0, old);  // as after the stock flush: the original bound
    if (old) ((Release_t)VT(old, VT_RELEASE))(old);
    *(DWORD *)(0x12F6DC8 + used * 12) = count0;  // the slot as the game queued it (the first n vertices are the flush's
    memcpy(v + n * 7, keep, sizeof keep);         // output, as after any flush; nothing reads them before 0x563BA0)
    if (g_mwDead == 2) {
        WartFault(site);
        return 1;
    }
    g_wartArtFrame = g_wartFrame;
    WartLineArt(site, a, mask);
    return 1;
}

// SpriteDraw40, after BlackSides, for a MenuPillars picture. 1 = drawn with its Wide Art (*r = the draw's result).
static int WartSpriteArt(void *obj, int type, DWORD site, int *r)
{
    BYTE *o = (BYTE *)obj, save[0x74];
    WartOrig ori;
    WartArt *a;
    void *tex, *dev = DEV, *stockTex;
    const char *why;
    float sx, sy, x0, x1, y0, y1, scrL, scrR, unit, cw, nx0, nx1;
    int u0, u1, nu0, nu1, plan;
    WORD hdrW;
    if (!WartWanted() || !g_spr40Tramp || !dev || !o || type != 2 || DrawingOffscreen()) return 0;
    // v3.63.1 WF363: +0x20 is the bank record the game binds (0x563960 -> 0x42ACD0), not a palette: required now (below)
    if (*(const float *)(o + 0x60) != 0.0f) return 0;  // rotated
    if (*(const DWORD *)(o + 0x50) != *(const DWORD *)(o + 0x54) || *(const DWORD *)(o + 0x58) != *(const DWORD *)(o + 0x5C))
        return 0;  // a left-right colour ramp would stretch with the sprite
    sx = *(const float *)(o + 0x64);
    sy = *(const float *)(o + 0x68);
    if (!(sx > 0.0f) || !(sy > 0.0f)) return 0;
    x0 = *(const float *)(o + 0x30) - (float)*(const int *)(o + 0x6C) * sx;
    y0 = *(const float *)(o + 0x34) - (float)*(const int *)(o + 0x70) * sy;
    x1 = x0 + *(const float *)(o + 0x38) * sx;
    y1 = y0 + *(const float *)(o + 0x3C) * sy;
    u0 = *(const int *)(o + 0x40);
    u1 = *(const int *)(o + 0x48);
    if (*(const int *)(o + 0x24) < 0) {  // v3.63.1 WF363: 0x42ACD0 does not clamp a negative part (another part's bytes)
        WartLineNone(site, *(const BYTE *const *)(o + 0x18), 0, "the sprite asks for a negative record part");
        return 0;
    }
    if (!*(const BYTE *const *)(o + 0x20)) {  // v3.63.1 WF363: no record: 0x563960 binds nothing for it
        WartLineNone(site, *(const BYTE *const *)(o + 0x18), 0, "the sprite has no bank record (+0x20 is NULL)");
        return 0;
    }
    if ((a = WartFind(*(const BYTE *const *)(o + 0x18), *(const BYTE *const *)(o + 0x20), *(const int *)(o + 0x24), NULL, site,
                      &ori, &tex)) == NULL)  // v3.63.1 WF363: the sprite's record and part (+0x20 / +0x24)
        return 0;
    cw = *(volatile int *)0x137F980 ? 640.0f : CANVAS_W;
    WartScreen(cw, g_scale2d, *(int *)0x5D524C, &scrL, &scrR, &unit);
    plan = WartSpritePlan(&a->m, x0, x1, u0, u1, scrL, scrR, unit, &nx0, &nx1, &nu0, &nu1, &why);
    if (plan <= 0) {
        if (plan < 0) WartLineNone(site, ori.hdr, a->m.key, why);
        return 0;
    }
    memcpy(save, o, sizeof save);
    hdrW = *(const WORD *)ori.hdr;  // (WartOrigOf read it: a live header)
    stockTex = *(void **)(ori.d3d + 0x1C);  // v3.63.1 WF363: ori.d3d is the record's part 0x42ACD0 binds for this sprite
    __try {
        *(float *)(o + 0x30) = nx0;
        *(float *)(o + 0x34) = y0;
        *(float *)(o + 0x38) = nx1 - nx0;
        *(float *)(o + 0x3C) = y1 - y0;
        *(int *)(o + 0x40) = nu0;
        *(int *)(o + 0x48) = nu1;  // v0 / v1 stay (the wide texture has the original's rows)
        *(float *)(o + 0x64) = *(float *)(o + 0x68) = 1.0f;
        *(int *)(o + 0x6C) = *(int *)(o + 0x70) = 0;
        *(WORD *)(BYTE *)ori.hdr = (WORD)a->texW;  // 0x42AE20: u is divided by the header's width
        *(void **)(ori.d3d + 0x1C) = tex;  // v3.63.1 WF363: 0x42ACD0 (was: 0x42AAC0) binds it for this sprite
        *r = g_spr40Tramp(o, type);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_mwDead = 2;
    }
    *(void **)(ori.d3d + 0x1C) = stockTex;
    *(WORD *)(BYTE *)ori.hdr = hdrW;
    memcpy(o, save, sizeof save);
    ((WartSetTex_t)VT(dev, WARTV_SETTEX))(dev, 0, stockTex);  // as after the stock draw: the original bound
    if (g_mwDead == 2) {
        WartFault(site);
        *r = 0;
        return 1;
    }
    g_wartArtFrame = g_wartFrame;
    WartLineArt(site, a, 3);
    return 1;
}

// ---------------------------------------------------------------- the 4:3 clip
static DWORD g_wartClipKeep;
static float g_wartClipPlaneKeep[2][4];
// v3.64 WS364: + black strips drawn beside the backdrop earlier in this frame (WartBlackArm; wideart_sim.h WartClipFrameWanted)
static int WartClipWanted(void)  // Flush (interface set) / the sprite draws: Wide Art was drawn earlier in this frame
{
    return !g_wartClipDead && WartClipFrameWanted(g_wartFrame, g_wartClipIni, g_wartArtFrame, g_mwBlackClipIni, g_mwBlackFrame) &&
           g_haveConsts && g_scale2d > 1.001f && !DrawingOffscreen();  // v3.64 WS364: the frame rule (was: Wide Art's only)
}
// v3.64 WS364 (USER_FEEDBACK_v3633 issue 1: "the sliding menus are not hidden behind the Wide Sides Black parameter, but
// they are properly hidden behind the Wide Art parameter"): MwGridPick drew black strips beside the title / Options /
// Button Config backdrop (MenuSides Black, or WideArt for a picture without its art). The page drawn after it in the
// same frame slides by up to a canvas width (OptionsPageSlide 0x526210); with Wide Art the clip below cut it at the 4:3
// box, with black strips nothing did, so the page showed over them. Now the strips arm the same clip for the rest of
// the frame. Hidden [Window] BlackSidesClip=0: v3.63.3's behaviour (no clip beside black strips).
static void WartBlackArm(DWORD site)
{
    static int s_logged;
    g_mwBlackFrame = g_wartFrame;
    if (!s_logged) {
        s_logged = 1;
        if (g_mwBlackClipIni)
            Log("menus wide: black sides beside %s (from %08lX) at %dx%d: the 4:3 clip is on for the rest of each such frame "
                "(a page slide is cut at the 4:3 box, as with Wide Art; [Window] BlackSidesClip=0 turns it off)%s", MwWhat(site),
                site, *(int *)0x5D524C, *(int *)0x5D5250, g_wartClipDead ? " -- but the device refused the clip planes" : "");
        else
            Log("menus wide: black sides beside %s (from %08lX) at %dx%d: no 4:3 clip ([Window] BlackSidesClip=0): a page "
                "slide shows over them", MwWhat(site), site, *(int *)0x5D524C, *(int *)0x5D5250);
    }
}
static int WartClipOn(void)  // 1 = on (WartClipOff restores the device's state)
{
    void *dev = DEV;
    float p[2][4];
    if (!dev || FAILED(((WartGetRS_t)VT(dev, WARTV_GETRS))(dev, WART_RS_CLIPPLANEENABLE, &g_wartClipKeep)) ||
        FAILED(((WartClipPlane_t)VT(dev, WARTV_GETCLIP))(dev, 0, g_wartClipPlaneKeep[0])) ||
        FAILED(((WartClipPlane_t)VT(dev, WARTV_GETCLIP))(dev, 1, g_wartClipPlaneKeep[1])))
        return 0;
    WartClipPlanes(g_scale2d, g_alignDx, *(int *)0x5D524C, p);
    if (FAILED(((WartClipPlane_t)VT(dev, WARTV_SETCLIP))(dev, 0, p[0])) || FAILED(((WartClipPlane_t)VT(dev, WARTV_SETCLIP))(dev, 1, p[1]))) {
        ((WartClipPlane_t)VT(dev, WARTV_SETCLIP))(dev, 0, g_wartClipPlaneKeep[0]);
        g_wartClipDead = 1;
        Log("wide art: the device refused the 4:3 clip planes: no clip (what the game draws past the 4:3 box can show over the art "
            "or the black sides)");  // v3.64 WS364: + or the black sides
        return 0;
    }
    ((WartSetRS_t)VT(dev, WARTV_SETRS))(dev, WART_RS_CLIPPLANEENABLE, g_wartClipKeep | 3);
    return 1;
}
static void WartClipOff(void)
{
    void *dev = DEV;
    if (!dev) return;
    ((WartSetRS_t)VT(dev, WARTV_SETRS))(dev, WART_RS_CLIPPLANEENABLE, g_wartClipKeep);
    ((WartClipPlane_t)VT(dev, WARTV_SETCLIP))(dev, 0, g_wartClipPlaneKeep[0]);
    ((WartClipPlane_t)VT(dev, WARTV_SETCLIP))(dev, 1, g_wartClipPlaneKeep[1]);
}

// ---------------------------------------------------------------- frame end (FrameEndC): the clip's frame, idle textures
static void WartFrameEnd(void)
{
    int i;
    ++g_wartFrame;
    if (g_wartFrame & 63) return;
    for (i = 0; i < g_wartN; ++i) {
        WartArt *a = &g_wartArt[i];
        if (a->state == WART_READY && GetTickCount() - a->lastUse > WART_IDLE_MS) {
            WartRelease(a);
            LogV("wide art: %016I64x (%s) not drawn for %u s: its texture is released (loaded again when needed)", a->m.key,
                 a->m.name, WART_IDLE_MS / 1000);
        } else if (a->state == WART_READ && GetTickCount() - a->asked > WART_IDLE_MS) {  // read, but its picture went away
            VirtualFree(a->buf, 0, MEM_RELEASE);
            a->buf = NULL;
            InterlockedExchange(&a->state, WART_IDLE);
        }
    }
}
// ================================================================ v3.63 WA363 (end)
