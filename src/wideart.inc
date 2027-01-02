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
#include "u8path.inc"  // v3.72 UN372: UTF-8 paths for custom\ (U8CreateFile, U8W, U8FromW; before custom.inc / texpack.inc / font.inc / handshake.inc)
#include "custom_sim.h"  // v3.68 B CU368: the user content layer (custom.inc, included below after WartArtOf)

// WART_LIVE_MAX (6) and WART_GAME_SLOTS (3): wideart_sim.h (v3.66 audit R6: moved there for the test)
#define WART_SC(a) ((a)->scale == 2 ? 2u : 1u)  // v3.68 B CU368: texels of the texture per texel of the art (1x / 2x)
#define WART_IDLE_MS 30000u      // a wide texture not drawn for this long is released (at a frame end)
#define WART_SEEN_MAX 48         // (site, key, size) log lines a start
#define WART_MAX_VERTS 4000      // the largest batch rewritten (the grid: 8 x 8 cells x 6 = 384)
#define WART_SLOT_CAP 10000      // vertices a batch slot holds (280000 bytes / 28)
enum { WART_IDLE, WART_LOADING, WART_READ, WART_READY, WART_BAD };
// v3.68 B CU368: the table holds the stock manifest's lines (WART_MAX) and, after them, the keys only custom files have
#define WART_CU_KEYS 256         // keys with custom Wide Art but no stock art, at most (more: logged, not used)
#define WART_ALL (WART_MAX + WART_CU_KEYS)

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
    int pinned;                // v3.66 WP366: title / option / save (wideart_sim.h kWartPinned): read early, never released for idling or room
    int seeThrough;            // v3.66 WP366: a see-through art on the list (kWartSeeThrough): no black under its sides
    int waitLogged;            // v3.66 WP366: its "every slot is pinned" line written
    // v3.68 B CU368: the custom layer (custom.inc). The key's custom files come first (in the lookup order), then the
    // stock file; a refused custom file is logged once and the next one is read (a bad file never shows black when a
    // lower layer is good).
    int stock;                 // a stock manifest line (stockM; m is the custom file's geometry while one is in use)
    WartInfo stockM;
    int cuAt;                  // the custom file tried / in use (its place among the key's files); past them: the stock file
    int custom;                // the read / the texture is the custom file cuAt's (path)
    int mode, scale;           // CU_MODE_* of the custom file in use; 1 or 2 (the texture is scale x the art)
    unsigned cuSig;            // the key's custom files at the last scan (CuWideSig): a re-read releases it when changed
    unsigned long long cuBytes;  // its live texture's bytes in [Custom] MaxMB
    char path[MAX_PATH];       // the file read (custom or stock)
    int readHard;              // v3.68 FIX1 (D2): the reader's refusal is the file's own (its size), not a read that failed
    DWORD cuSoftAt;            // v3.68 FIX1 (D2): a custom file refused for this time (budget, memory, CreateTexture): the tick
                               // (| 1; 0 = none)
} WartArt;
#define WART_CU_RETRY_MS 10000u  // v3.68 FIX1 (D2): a picture left with no file by such a refusal tries its files again after this
static WartArt g_wartArt[WART_ALL];  // v3.68 B CU368: WART_ALL (was WART_MAX)
static int g_wartN, g_wartScanned, g_wartFiles;
static int g_wartCuN;          // v3.68 B CU368: entries that have custom files (0: custom Wide Art plays no part)
static const char *g_wartPackWhy;            // why there is no pack (the folder or manifest missing / unreadable)
static char g_wartFolderIni[MAX_PATH], g_wartDir[MAX_PATH];
static int g_wartClipIni = 1, g_wartClipDead;  // [Window] WideArtClip (hidden); clip planes refused by the device
static int g_wartDump;                         // v3.66 WP366: [Window] WideArtDump (hidden, default 0): the census dump
static DWORD g_wartGridFrame;                  // v3.66 WP366: the frame the grid's art was refused in (g_wartGridKey / Why)
static TpKey g_wartGridKey;
static char g_wartGridWhy[96];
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
    if (g_wartFolderIni[0]) {  // REV376 LAY-376-01: the OLD default written out by hand ("SH4Refined\widescreen") whose folder is gone
        char t[MAX_PATH], full[MAX_PATH];  // (the installer tidied it into data\widescreen) means the default again
        size_t n;
        strcpy_s(t, sizeof t, g_wartFolderIni);
        for (n = strlen(t); n && (t[n - 1] == '\\' || t[n - 1] == '/'); ) t[--n] = 0;
        for (n = 0; t[n]; n++) if (t[n] == '/') t[n] = '\\';
        if (!_stricmp(t, "SH4Refined\\widescreen")) {
            sprintf_s(full, sizeof full, "%s%s", g_dir, t);
            if (GetFileAttributesA(full) == INVALID_FILE_ATTRIBUTES) g_wartFolderIni[0] = 0;
        }
    }
    if (!g_wartFolderIni[0]) {  // v3.76 L2: the DEFAULT is the first place that is a folder (data\widescreen, then widescreen), else the new one
        char dflt[MAX_PATH];
        OwnFindShipDir(OWNP_WIDE, NULL, dflt, sizeof dflt);  // (shipped: <game>\SH4Refined\ in either layout)
        strcpy_s(g_wartFolderIni, sizeof g_wartFolderIni, OwnRel(dflt, g_dir));  // (relative to the game folder, as the ini's own form)
    }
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
    g_wartDump = g_iniFallback ? 0 : GetPrivateProfileIntA("Window", "WideArtDump", 0, g_iniPath) != 0;  // v3.66 WP366 (hidden)
}

static unsigned CuWideSig(TpKey key);  // v3.68 B CU368: custom.inc (included below)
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
        g_wartArt[g_wartN].pinned = WartPinnedKey(m.key);  // v3.66 WP366: title / option / save
        g_wartArt[g_wartN].stock = 1, g_wartArt[g_wartN].stockM = m, g_wartArt[g_wartN].scale = 1;  // v3.68 B CU368
        g_wartArt[g_wartN].cuSig = CuWideSig(m.key);  // v3.68 B CU368 (custom.inc: a prototype above WartScan)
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
    {
        int pins = 0;
        for (i = 0; i < g_wartN; ++i) pins += g_wartArt[i].pinned && g_wartArt[i].file;
        Log("wide art: pack %s: %d picture(s) listed, %d with their file%s; drawn as one wider picture, black where a picture "
            "has none; 4:3 clip %s; %d pinned (the title / Options / Load Game arts: read now, kept loaded); DXT originals "
            "read; census dump %s", g_wartDir, g_wartN, g_wartFiles, refused ? " (some lines refused, above)" : "",
            g_wartClipIni ? "on" : "off ([Window] WideArtClip=0)", pins,  // v3.66 WP366: + pins, DXT, dump
            g_wartDump ? "ON ([Window] WideArtDump=1)" : "off");
    }
}

// ---------------------------------------------------------------- the original picture and its key
// v3.63.1 WF363: a picture's header (the flush's tex, the sprite's +0x18) holds only its size (u16 width +0 / height
// +4, read by 0x42AE20); its pixels are in the bank record of the same index, the one the game binds (0x42ACD0): the
// sprite keeps it at +0x20 (part +0x24), a batch's is found in the bank around the header (wideart_sim.h WartBankOf;
// the reasons, the decomp structs and the proof there). v3.63.0 read the header's +0xC as a Direct3D part offset; it
// is 0, so no picture ever qualified. Read only: nothing is created or bound here.
typedef struct { const BYTE *hdr; BYTE *d3d; const BYTE *l0; DWORD n; unsigned w, h, fmt; } WartOrig;  // v3.66 WP366: + fmt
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
        o->fmt = p.fmt;  // v3.66 WP366: A8R8G8B8 or DXT1 / 3 / 5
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
    for (i = 0; i < g_wartN; ++i)  // v3.68 B CU368: + a key only custom files have (its size is known at its first check)
        sized |= (g_wartArt[i].m.origW == (int)o->w && g_wartArt[i].m.origH == (int)o->h) || !g_wartArt[i].stock;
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

#include "custom.inc"  // v3.68 B CU368: the user content layer (after the table, WartOrigOf and WartArtOf; before the loading)

// v3.68 B CU368: 1 = art a has a file to read: a custom file not refused yet at or after cuAt, or the stock file
static int WartHasFile(const WartArt *a)
{
    int k;
    const CuFile *f;
    for (k = a->cuAt; (f = CuCand(CU_KIND_WIDE, a->m.key, k)) != NULL; ++k)
        if (!(f->bad & CU_BAD_WIDE)) return 1;  // v3.68 FIX1 (D2): refused for the wide use (a 4:3 crop refusal does not count)
    return a->stock && a->file;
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
    strcpy_s(path, sizeof path, a->path);  // v3.68 B CU368: the file WartStartRead picked (custom or stock)
    a->readHard = 0;  // v3.68 FIX1 (D2)
    f = U8CreateFile(path, GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN);  // v3.72 UN372: a custom path is UTF-8
    if (f == INVALID_HANDLE_VALUE) sprintf_s(a->why, sizeof a->why, "cannot open the file (error %lu)", GetLastError());
    else if (!GetFileSizeEx(f, &fs) || fs.QuadPart < 128 || fs.QuadPart > (a->custom ? (LONGLONG)CU_FILE_BYTES : 0x4000000)) {
        sprintf_s(a->why, sizeof a->why, a->custom ? "file size out of range (the custom limit is 32 MB)" : "file size out of range");
        a->readHard = 1;  // v3.68 FIX1 (D2): the file's own (the others: tried again at the next load)
    }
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
    if (a->cuBytes) CuBudgetGive(a->cuBytes, 1), a->cuBytes = 0;  // v3.68 B CU368
    a->cuAt = 0;  // v3.68 FIX1 (D2): the next load starts at the key's first file again (a transient refusal is retried;
                  // a permanent one is skipped by its CU_BAD_WIDE mark)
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

// v3.66 WP366 (WA365): the check of the art against its original, a DXT original decoded into a scratch of exactly
// w x h x 4 bytes (VirtualAlloc, at most 4 MB: WART_DXT_MAX; freed right after the compare). NULL = usable.
static const char *WartCheckOrig(WartArt *a, const WartOrig *o, TpDds *t)
{
    size_t need = 0, outNeed = 0;
    BYTE *scratch = NULL;
    const char *why;
    if (WartIsDxt(o->fmt)) {
        if ((why = WartDxtSizes(o->fmt, o->w, o->h, &need, &outNeed)) != NULL) return why;
        if ((scratch = (BYTE *)VirtualAlloc(NULL, outNeed, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)) == NULL)
            return "no memory for the decode";
    }
    __try {  // (the original's level 0 is the game's: WartOrigOf touched its last byte; a fault refuses the art)
        why = WartCheckArt(a->buf, a->bufN, &a->m, o->l0, o->n, o->fmt, o->w, o->h, scratch, outNeed, t);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        why = "reading the original faulted";
    }
    if (scratch) VirtualFree(scratch, 0, MEM_RELEASE);
    return why;
}

// v3.66 WP366 (Codex R2B-WA-001): the room for one more texture: WART_LIVE_MAX alive -> the least recently drawn unpinned
// one goes (wideart_sim.h WartEvictPick). 0 = every live one is pinned: the new one waits (its file stays read).
// v3.66 audit R6: an unpinned art gets one of WART_GAME_SLOTS (the pinned ones not counted: in-game pictures keep v3.65's
// three); a pinned art its own place; WART_LIVE_MAX caps the total.
// release 0: only asks (before the check, so a waiting art is not decoded and compared every frame).
static int WartRoomFor(WartArt *a, int release)
{
    int live[WART_ALL], pinned[WART_ALL], i, pick;  // v3.68 B CU368: WART_ALL
    unsigned use[WART_ALL];
    for (i = 0; i < g_wartN; ++i) {
        live[i] = g_wartArt[i].state == WART_READY;
        pinned[i] = g_wartArt[i].pinned;
        use[i] = g_wartArt[i].lastUse;
    }
    pick = WartEvictPick(live, use, pinned, g_wartN, WART_GAME_SLOTS, WART_LIVE_MAX, a->pinned);  // v3.66 audit R6: pins not counted
    if (pick >= 0 && release) {
        LogV("wide art: %016I64x (%s) released to make room for %016I64x (%s): %d unpinned textures alive at most (%d in all)",
             g_wartArt[pick].m.key, g_wartArt[pick].m.name, a->m.key, a->m.name, WART_GAME_SLOTS, WART_LIVE_MAX);
        WartRelease(&g_wartArt[pick]);
    } else if (pick == WART_EVICT_WAIT) {
        if (!a->waitLogged++ && LogQuota(&g_wartLogQ, 40))
            Log("wide art: %016I64x (%s) waits: all %d texture slots hold pinned pictures (black sides for it meanwhile)", a->m.key,
                a->m.name, WART_LIVE_MAX);
        return 0;
    }
    return 1;
}

// ---------------------------------------------------------------- v3.68 B CU368: a custom file
// A custom file refused: logged once (custom.inc CuRefuse), its read freed; the next file of the key (another layer,
// then the stock file) is read at the next draw, so a bad file never shows black when a lower layer is good.
// v3.68 FIX1 (audit D2): hard = the file itself is wrong (header, size, format, geometry: refused for both its uses,
// CU_BAD_FILE); else a transient refusal (budget, memory, CreateTexture, the original unreadable, a failed read): not
// marked (the 4:3 crop is not touched), the file is tried again at the picture's next load (WartRelease) or, when the
// picture was left with nothing to show, after WART_CU_RETRY_MS (WartFrameEnd).
static void WartCuBad(WartArt *a, const char *why, int hard)
{
    CuFile *f = CuCand(CU_KIND_WIDE, a->m.key, a->cuAt);
    if (hard) CuRefuse(f, CU_BAD_FILE, "Wide Art", a->m.key, why);
    else CuSoft(f, CU_BAD_WIDE, "Wide Art", a->m.key, why), a->cuSoftAt = GetTickCount() | 1;
    if (a->buf) VirtualFree(a->buf, 0, MEM_RELEASE);
    a->buf = NULL;
    a->custom = 0;
    a->mode = 0;
    ++a->cuAt;
    if (a->stock) a->m = a->stockM;
    InterlockedExchange(&a->state, WART_IDLE);
}

// The original as BGRA rows (origW x origH x 4) for the locked test and the fill paste: the game's level 0 when it is
// A8R8G8B8, else a DXT one decoded into *scratch (the caller frees it). NULL = not readable.
static const BYTE *WartCuOrig(const WartOrig *o, BYTE **scratch)
{
    size_t need = 0, outNeed = 0;
    const char *e = "x";
    *scratch = NULL;
    if (o->fmt == TP_FMT_A8R8G8B8) return o->n >= o->w * o->h * 4 ? o->l0 : NULL;
    if (!WartIsDxt(o->fmt) || WartDxtSizes(o->fmt, o->w, o->h, &need, &outNeed)) return NULL;
    if ((*scratch = (BYTE *)VirtualAlloc(NULL, outNeed, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)) == NULL) return NULL;
    __try {
        e = WartDxtDecode(o->fmt, o->l0, o->n, o->w, o->h, *scratch, outNeed);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        e = "faulted";
    }
    if (e) {
        VirtualFree(*scratch, 0, MEM_RELEASE);
        *scratch = NULL;
    }
    return *scratch;
}

// The custom file (read) checked against the picture drawn (o): any shape wider than the original, 1x or 2x; the mode
// from its centre (custom_sim.h CuWideMode): locked / fill (the game's centre pasted in) / own centre. 1 = ready.
static int WartMakeCustom(WartArt *a, const WartOrig *o)
{
    void *dev = DEV, *tex = NULL;
    TpDds t;
    CuGeom g;
    CuFile *f = CuCand(CU_KIND_WIDE, a->m.key, a->cuAt);
    const char *err;
    char b[200];
    BYTE *scratch = NULL;
    const BYTE *orig;
    struct { int pitch; BYTE *bits; } lr;
    HRESULT hr;
    unsigned r, rows, texW, texH, s;
    int swz, mode = CU_MODE_NONE;
    unsigned long long bytes;
    if (!WartRoomFor(a, 0)) return 0;  // (every slot pinned: wait, as a stock file)
    swz = CuDdsSwizzle(a->buf, a->bufN);
    if ((err = TpDdsParse(a->buf, a->bufN, &t)) != NULL) {
        sprintf_s(b, sizeof b, "%s (save it as a DDS B8G8R8A8: 32-bit with alpha, no mipmaps)", err);
        WartCuBad(a, b, 1);
        return 0;
    }
    if (t.fmt != TP_FMT_A8R8G8B8) {
        sprintf_s(b, sizeof b, "the file is %s: Wide Art needs B8G8R8A8 (32-bit with alpha)", TpFmtName(t.fmt));
        WartCuBad(a, b, 1);
        return 0;
    }
    if (CuGeomOf(t.w, t.h, o->w, o->h, &g, b, sizeof b)) {
        WartCuBad(a, b, 1);
        return 0;
    }
    s = (unsigned)g.scale;
    orig = WartCuOrig(o, &scratch);
    __try {  // (orig may be the game's level 0: WartOrigOf touched its last byte)
        mode = CuWideMode(a->buf + t.off[0], t.rowBytes[0], &g, orig, o->w, o->h);
        if (mode == CU_MODE_FILL && orig) CuFillCentre(a->buf + t.off[0], t.rowBytes[0], &g, orig, o->w, o->h);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        mode = CU_MODE_NONE;
    }
    if (scratch) VirtualFree(scratch, 0, MEM_RELEASE);
    if (mode == CU_MODE_NONE || (mode == CU_MODE_FILL && !orig)) {
        WartCuBad(a, mode == CU_MODE_NONE ? "reading the original faulted" : "a fill file needs the original picture, which could not be read",
                  0);  // v3.68 FIX1 (D2): the original, not the file: tried again
        return 0;
    }
    if (f) f->modeKnown = 1, f->mode = (BYTE)mode;
    texW = WartPow2((unsigned)g.w);
    texH = (unsigned)g.h;
    bytes = (unsigned long long)texW * texH * 4;
    if (!CuBudgetTake(bytes, 1)) {
        sprintf_s(b, sizeof b, "past [Custom] MaxMB %d (%.1f MB of custom textures in use, this one %.1f MB)", g_cuMaxMB,
                  CuBudgetUsedMB(), (double)bytes / 1048576.0);
        WartCuBad(a, b, 0);  // v3.68 FIX1 (D2): transient
        return 0;
    }
    WartRoomFor(a, 1);
    rows = a->stock ? (unsigned)a->stockM.rows : (o->h * 7 + 7) / 8;  // (448 of 512: the rows the game draws)
    if (!rows || rows > o->h) rows = o->h;
    a->m.artW = g.artW, a->m.x0 = g.x0, a->m.centreW = (int)o->w, a->m.rows = (int)rows, a->m.origW = (int)o->w, a->m.origH = (int)o->h;
    a->seeThrough = WartSeeThroughKey(a->m.key) &&
                    WartSideAlpha(a->buf + t.off[0], t.rowBytes[0], (unsigned)g.w, (unsigned)g.x0 * s, o->w * s, rows * s);
    hr = dev ? ((WartCreateTex_t)VT(dev, WARTV_CREATETEX))(dev, texW, texH, 1, 0, TP_FMT_A8R8G8B8, 1 /* MANAGED */, &tex) : E_FAIL;
    if (FAILED(hr) || !tex || FAILED(((WartLock_t)VT(tex, 16))(tex, 0, (int *)&lr, NULL, 0)) || !lr.bits) {
        if (tex) ((Release_t)VT(tex, VT_RELEASE))(tex);
        CuBudgetGive(bytes, 1);
        sprintf_s(b, sizeof b, "CreateTexture / LockRect %ux%u failed (hr %08lX)", texW, texH, (DWORD)hr);
        WartCuBad(a, b, 0);  // v3.68 FIX1 (D2): transient
        return 0;
    }
    for (r = 0; r < texH; ++r)
        WartPadRow((unsigned int *)(lr.bits + (size_t)r * lr.pitch), (const unsigned int *)(a->buf + t.off[0] + (size_t)r * t.rowBytes[0]),
                   (unsigned)g.w, texW);
    ((WartUnlock_t)VT(tex, 17))(tex, 0);
    VirtualFree(a->buf, 0, MEM_RELEASE);
    a->buf = NULL;
    a->tex = tex, a->dev = dev, a->texW = texW, a->texH = texH, a->scale = g.scale, a->mode = mode, a->cuBytes = bytes;
    a->lastUse = GetTickCount();
    InterlockedExchange(&a->state, WART_READY);
    if (f && !f->usedLogged++ && LogQuota(&g_cuLogQ, 60))
        Log("custom: %s (%016I64x) from \"%s\" (%s): %s, %ux, %ux%u (the original %ux%u %s at column %d) as a %ux%u texture, %.1f MB%s%s%s%s",
            a->m.name, a->m.key, CuLayerLabel(f->layer), CuRel(f->path), kCuModeName[mode], s, g.w, g.h, o->w, o->h, TpFmtName(o->fmt),
            g.x0, texW, texH, (double)bytes / 1048576.0, swz ? "; R8G8B8A8 channel order swapped on load (save as B8G8R8A8 next time)" : "",
            t.levels > 1 ? "; mipmaps ignored (level 0 used)" : "", a->seeThrough ? "; see-through sides" : "",
            mode == CU_MODE_OWN && !g_tpInstalled ? "; at 4:3 the game's picture shows (the texture hooks were not installed at this "
            "start: restart the game)" : mode == CU_MODE_OWN ? "; at 4:3 its centre replaces the picture (when the picture is loaded next)" : "");
    return 1;
}

// The checked file becomes a MANAGED texture of texW (the next power of two) x orig_h; the art's last texel fills the
// columns past it (WartPadRow). 1 = ready. v3.66 WP366: a DXT original is decoded for the check (WartCheckOrig); a pinned
// art is never evicted (WartRoomFor; 0 and the file kept when there is no room); the see-through class is set here.
static int WartMakeTexture(WartArt *a, const WartOrig *o)
{
    void *dev = DEV, *tex = NULL;
    TpDds t;
    const char *why;
    struct { int pitch; BYTE *bits; } lr;
    HRESULT hr;
    unsigned r;
    char b[160];
    if (a->custom) return WartMakeCustom(a, o);  // v3.68 B CU368
    if (!WartRoomFor(a, 0)) return 0;  // v3.66 WP366: every slot pinned: wait (no decode while waiting)
    if ((why = WartCheckOrig(a, o, &t)) != NULL) {  // v3.66 WP366: o->fmt (was the fixed TP_FMT_A8R8G8B8)
        WartBad(a, why);
        return 0;
    }
    WartRoomFor(a, 1);  // v3.66 WP366: the least recently drawn UNPINNED one goes (was: any)
    a->seeThrough = WartSeeThroughKey(a->m.key) &&  // v3.66 WP366: on the list AND see-through in its drawn rows
                    WartSideAlpha(a->buf + t.off[0], t.rowBytes[0], (unsigned)a->m.artW, (unsigned)a->m.x0, (unsigned)a->m.centreW,
                                  (unsigned)a->m.rows);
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
    a->scale = 1;  // v3.68 B CU368
    a->lastUse = GetTickCount();
    InterlockedExchange(&a->state, WART_READY);
    if (LogQuota(&g_wartLogQ, 40))
        Log("wide art: %016I64x (%s) ready: %dx%u (the original %ux%u %s at column %d) as a %ux%u texture, %.1f MB, %lu ms after "
            "it was %s%s%s", a->m.key, a->m.name, a->m.artW, a->texH, o->w, o->h, TpFmtName(o->fmt), a->m.x0, a->texW, a->texH,
            (double)a->texW * a->texH * 4.0 / 1048576.0, GetTickCount() - a->asked, a->pinned ? "read (pinned: kept loaded)" : "first seen",
            a->seeThrough ? "; see-through sides: no black under them" : "",
            WartSeeThroughKey(a->m.key) && !a->seeThrough ? "; on the see-through list but its sides are opaque: black under them" : "");
    return 1;
}

// One read at a time on a worker thread (WART_LOADING -> WART_READ / WART_BAD). 0 = another read runs (next frame).
// v3.68 B CU368: the file to read: the key's next custom file not refused (cuAt on), else the stock file. 0 = none.
static int WartPickFile(WartArt *a)
{
    const CuFile *f;
    for (; (f = CuCand(CU_KIND_WIDE, a->m.key, a->cuAt)) != NULL; ++a->cuAt)
        if (!(f->bad & CU_BAD_WIDE)) {  // v3.68 FIX1 (D2)
            strcpy_s(a->path, sizeof a->path, f->path);
            a->custom = 1;
            return 1;
        }
    a->custom = 0;
    if (a->stock) a->m = a->stockM;
    if (!a->stock || !a->file) return 0;
    sprintf_s(a->path, sizeof a->path, "%s\\%016I64x.dds", g_wartDir, a->m.key);
    return 1;
}

static int WartStartRead(WartArt *a)
{
    HANDLE th;
    if (InterlockedCompareExchange(&g_wartReading, 1, 0) != 0) return 0;
    if (!WartPickFile(a)) {  // v3.68 B CU368
        InterlockedExchange(&g_wartReading, 0);
        return 0;
    }
    a->asked = GetTickCount();
    InterlockedExchange(&a->state, WART_LOADING);
    if ((th = CreateThread(NULL, 0, WartReadThread, a, 0, NULL)) != NULL) CloseHandle(th);
    else {
        InterlockedExchange(&g_wartReading, 0);
        WartBad(a, "no reader thread");
    }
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
        if (WartMakeTexture(a, o)) return a->tex;
        if (a->state == WART_READ) *why = "";  // v3.66 WP366: waiting for a texture slot (logged once by WartRoomFor)
        return NULL;
    case WART_BAD:
        if (a->custom) {  // v3.68 B CU368: a custom file the reader could not read: the next file of the key
            WartCuBad(a, a->why, a->readHard);  // v3.68 FIX1 (D2): only a wrong size sticks
            *why = "";
            return NULL;
        }
        WartBadLine(a);  // (the reader thread's reasons are logged here, on the game thread)
        *why = a->why;
        return NULL;
    case WART_LOADING:
        *why = "";  // (not logged: a frame or two)
        return NULL;
    }
    if (!WartHasFile(a)) {  // v3.68 B CU368: + a custom file (was: the stock file)
        *why = "its file is missing";
        return NULL;
    }
    *why = "";
    WartStartRead(a);  // v3.66 WP366: (the same code, shared with the pinned arts' early read)
    if (a->state == WART_BAD) *why = a->why;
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

// ---------------------------------------------------------------- v3.66 WP366 (WA365): the census dump
// [Window] WideArtDump=1 (hidden, default 0; MISSING_ART ask 4): once per key, every full-screen picture drawn without
// Wide Art is written to <game>\SH4Refined\widescreen_dump\: <key>.dds (its level 0 exactly as stored, DXT kept, under
// a DDS header: wideart_sim.h WartDdsHeader; never overwritten) and a line of dump.tsv (WartDumpLine: key, size, format,
// site, name, route = pillars / grid / load / blended / peep, why, stage, room, time). The sources: WartFind's refusals
// (pictures that reach Wide Art) and SpriteFill's full-canvas textured sprites that are not pillars (blended: the
// cut-scene flashes 0x507CF4, the opening pictures, the peep masks; read only, before any route). The bytes are copied
// on the game thread and written by a worker thread. With the switch off nothing here runs.
// v3.66 WP366-001 (Codex pass 1): the game thread's part is bounded (wideart_sim.h WartDumpDecide): a source is looked
// at once (the per-source cache), refused for size before anything is read, copied once within a per-frame budget, and
// a picture without a key yet is hashed by the worker over its copy (no MD5 on the game thread; no file test there).
#define WART_DUMP_MAX 256            // keys a start (WART_DUMP_BYTES, the budgets: wideart_sim.h)
typedef struct { char dir[MAX_PATH]; TpKey key; DWORD site, n; char line[640]; BYTE data[1]; } WartDumpJob;
static TpKey g_wartDumped[WART_DUMP_MAX];
static int g_wartDumpN, g_wartDumpDirOk, g_wartInPeep;  // g_wartInPeep: PrisonPeep's draw runs (the route "peep")
static char g_wartDumpDir[MAX_PATH];
static volatile LONG g_wartDumpWritten, g_wartDumpQ;
static CRITICAL_SECTION g_wartDumpCs;                // dump.tsv's appends (worker threads)
static CRITICAL_SECTION g_wartKeyCs;                 // v3.66 WP366-001: g_wartDumped / g_wartDumpN (game thread and workers)
static WartSrcCache g_wartDumpSrc;                   // v3.66 WP366-001: the sources looked at (was a 32-entry memo after the hash)
static volatile LONG g_wartDumpFlight;               // v3.66 WP366-001: bytes copied, not yet written (WART_DUMP_FLIGHT_BYTES)
static unsigned g_wartDumpUsed;                      // v3.66 WP366-001: bytes copied in g_wartDumpFrame (WART_DUMP_FRAME_BYTES)
static DWORD g_wartDumpFrame, g_wartDumpTick;

static int WartDumpClaim(TpKey key)  // 1 = key taken now (not dumped this start, room left)
{
    int r;
    EnterCriticalSection(&g_wartKeyCs);
    r = WartKeyClaim(g_wartDumped, &g_wartDumpN, WART_DUMP_MAX, key);
    LeaveCriticalSection(&g_wartKeyCs);
    return r;
}

static DWORD WINAPI WartDumpThread(LPVOID p)
{
    WartDumpJob *j = (WartDumpJob *)p;
    char path[MAX_PATH];
    HANDLE f;
    DWORD wr = 0, err = 0;
    int ok = 0;
    if (!j->key) {  // v3.66 WP366-001: the key hashed here, over the copy (was on the game thread, before the size check)
        j->key = TpKeyOf(j->data + 128, j->n);
        WartDumpKeyHex(j->line, j->key);
        if (!WartDumpClaim(j->key)) {  // dumped already this start (another source of the same picture), or WART_DUMP_MAX
            InterlockedExchangeAdd(&g_wartDumpFlight, -(LONG)j->n);
            VirtualFree(j, 0, MEM_RELEASE);
            return 0;
        }
    }
    sprintf_s(path, sizeof path, "%s\\%016I64x.dds", j->dir, j->key);
    f = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);  // (never over an earlier dump)
    if (f != INVALID_HANDLE_VALUE) {
        ok = WriteFile(f, j->data, 128 + j->n, &wr, NULL) && wr == 128 + j->n;
        err = ok ? 0 : GetLastError();
        CloseHandle(f);
        if (!ok) DeleteFileA(path);  // (our own half-written file)
    } else
        err = GetLastError();
    if (ok) {
        EnterCriticalSection(&g_wartDumpCs);
        sprintf_s(path, sizeof path, "%s\\dump.tsv", j->dir);
        f = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (f != INVALID_HANDLE_VALUE) {
            LARGE_INTEGER sz;
            if (GetFileSizeEx(f, &sz) && !sz.QuadPart) WriteFile(f, WART_DUMP_HEAD, (DWORD)strlen(WART_DUMP_HEAD), &wr, NULL);
            WriteFile(f, j->line, (DWORD)strlen(j->line), &wr, NULL);
            CloseHandle(f);
        }
        LeaveCriticalSection(&g_wartDumpCs);
        Log("wide art: dump: %016I64x (%08lX) written (%ld of this start)", j->key, j->site, InterlockedIncrement(&g_wartDumpWritten));
    } else if (err != ERROR_FILE_EXISTS && LogQuota(&g_wartDumpQ, 5))  // v3.66 WP366-001: (exists = dumped by an earlier start:
        Log("wide art: dump: %016I64x (%08lX) not written (error %lu)", j->key, j->site, err);  // was tested on the game thread)
    InterlockedExchangeAdd(&g_wartDumpFlight, -(LONG)j->n);  // v3.66 WP366-001
    VirtualFree(j, 0, MEM_RELEASE);
    return 0;
}

// 1 = the folder is there (made at the first dump)
static int WartDumpDir(void)
{
    if (g_wartDumpDirOk) return g_wartDumpDirOk > 0;
    // v3.76 L2: SH4Refined\logs\widescreen_dump\ (made with logs\), or the old SH4Refined\widescreen_dump\ when only that one exists
    g_wartDumpDirOk = OwnWriteDir(OWNP_WIDE_DUMP, g_wartDumpDir, sizeof g_wartDumpDir) ? 1 : -1;
    if (g_wartDumpDirOk > 0) InitializeCriticalSection(&g_wartDumpCs), InitializeCriticalSection(&g_wartKeyCs);
    Log("wide art: dump: %s %s", g_wartDumpDir, g_wartDumpDirOk > 0 ? "(each picture without Wide Art once, with dump.tsv)" : "could not be made: no dump");
    return g_wartDumpDirOk > 0;
}

// A picture drawn without Wide Art (o read by WartOrigOf). key 0: hashed by the worker thread. Game thread.
// v3.66 WP366-001 (Codex pass 1): a source seen before costs the cache lookup and its 16-word fingerprint; a new one is
// refused for size before anything is read, or copied once within the frame's budget (wideart_sim.h WartDumpDecide).
// v3.66.0 hashed (MD5) every new source's whole level before the 16 MB check and tested the file on the game thread.
static void WartDumpOrig(const WartOrig *o, TpKey key, DWORD site, const char *route, const char *why)
{
    WartDumpJob *j;
    WartSrc s;
    unsigned char hdr[128];
    char when[16];
    SYSTEMTIME st;
    int i, d;
    if (!g_wartDump || !o || !o->l0 || !o->n) return;
    memset(&s, 0, sizeof s);
    s.hdr = o->hdr, s.l0 = o->l0, s.n = o->n, s.w = o->w, s.h = o->h, s.fmt = o->fmt;
    if (o->n <= WART_DUMP_BYTES) {  // the size limit first: a picture over it is never read (fingerprint 0, refused once below)
        __try {
            s.fp = WartFingerprint(o->l0, o->n);  // 16 words spread over the level (not a scan of it)
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return;
        }
    }
    if ((i = WartSrcFind(&g_wartDumpSrc, &s)) >= 0 && g_wartDumpSrc.e[i].fp == s.fp) return;  // seen (a picture is drawn every frame)
    {   // the frame's copy budget (FrameEndC counts g_wartFrame; the 33 ms clock only in case no frame end is counted)
        const DWORD now = GetTickCount();
        if (g_wartDumpFrame != g_wartFrame || now - g_wartDumpTick >= 33) g_wartDumpFrame = g_wartFrame, g_wartDumpTick = now, g_wartDumpUsed = 0;
    }
    d = WartDumpDecide(&g_wartDumpSrc, &s, WartDdsHeader(hdr, o->fmt, o->w, o->h), g_wartDumpN >= WART_DUMP_MAX, &g_wartDumpUsed,
                       (unsigned)g_wartDumpFlight);
    if (d == WART_DUMP_NEVER) {  // (remembered: never looked at again)
        if (g_wartDumpN < WART_DUMP_MAX && LogQuota(&g_wartDumpQ, 5)) {
            char k[24];
            if (key) sprintf_s(k, sizeof k, "%016I64x", key);
            else strcpy_s(k, sizeof k, "not hashed");
            Log("wide art: dump: a picture (key %s, header %08lX, from %08lX, %ux%u %s, %lu bytes) not written: over %u MB or a format "
                "without a DDS header", k, (DWORD)(ULONG_PTR)o->hdr, site, o->w, o->h, TpFmtName(o->fmt), o->n, WART_DUMP_BYTES >> 20);
        }
        return;
    }
    if (d != WART_DUMP_GO) return;  // over the budget: a later frame
    if (!WartDumpDir() || (key && !WartDumpClaim(key))) {  // no folder; or this key was dumped already this start
        g_wartDumpUsed -= o->n;  // (nothing copied)
        return;
    }
    if ((j = (WartDumpJob *)VirtualAlloc(NULL, sizeof *j + 128 + o->n, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)) == NULL) return;
    strcpy_s(j->dir, sizeof j->dir, g_wartDumpDir);
    j->key = key, j->site = site, j->n = o->n;
    memcpy(j->data, hdr, 128);
    __try {
        memcpy(j->data + 128, o->l0, o->n);  // the copy the worker hashes and writes (the game may free its bank); once a source
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        VirtualFree(j, 0, MEM_RELEASE);
        return;
    }
    InterlockedExchangeAdd(&g_wartDumpFlight, (LONG)o->n);
    GetLocalTime(&st);
    sprintf_s(when, sizeof when, "%02u:%02u:%02u.%03u", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    if (!WartDumpLine(j->line, sizeof j->line, key, o->w, o->h, o->fmt, site, MwWhat(site), route, why, *(volatile int *)0xFD5A90,
                      *(volatile int *)0xFD5A94, when))  // (key 0: its 16 digits rewritten by the worker, WartDumpKeyHex)
        strcpy_s(j->line, sizeof j->line, "\n");
    {
        HANDLE th = CreateThread(NULL, 0, WartDumpThread, j, 0, NULL);
        if (th) CloseHandle(th);
        else {
            InterlockedExchangeAdd(&g_wartDumpFlight, -(LONG)o->n);
            VirtualFree(j, 0, MEM_RELEASE);
        }
    }
}

// SpriteFill (sh4windowmod.c), for a full-canvas textured sprite that is not a pillars picture (blended): read only.
static void WartDumpSprite(const BYTE *o, DWORD site)
{
    WartOrig ori;
    char why[160];
    const BYTE *hdr, *rec;
    int sel;
    if (!g_wartDump || !o) return;
    hdr = *(const BYTE *const *)(o + 0x18);
    rec = *(const BYTE *const *)(o + 0x20);
    sel = *(const int *)(o + 0x24);
    if (!hdr || !rec || sel < 0 || !WartOrigOf(hdr, rec, sel, NULL, &ori, why, sizeof why)) return;
    WartDumpOrig(&ori, 0, site, g_wartInPeep ? "peep" : "blended", g_wartInPeep ? "a peep mask (never Wide Art)" :
                 "drawn blended over the scene (no Wide Art route)");
}

// v3.66 WP366 (WA365, MISSING_ART ask 3): the grid's refusal of this frame, for menuwide.inc MwSeenLine's black-sides
// line. -1 = none this frame (its old line); 0 = this (site, key, size) was logged already; 1 = note filled.
static int WartGridLine(DWORD site, char *note, size_t n)
{
    if (site != MW_SITE_GRID || !g_wartFrame || g_wartGridFrame != g_wartFrame) return -1;
    if (!WartFirst(site | 0x40000000u, g_wartGridKey)) return 0;
    if (g_wartGridKey) sprintf_s(note, n, " (key %016I64x: %s)", g_wartGridKey, g_wartGridWhy);
    else sprintf_s(note, n, " (no key: %s)", g_wartGridWhy);
    return 1;
}
static int HdpWide(const WartOrig *o, WartInfo *m, void **tex, int *see);  // v4.8.0 HDPIC: hdpics.inc: an HD picture with its sides
static void HdpFlushArm(int on), HdpSpriteArm(int on);                     // and the filter round its draw
static float g_wartMaxV;  // the lowest row of the sheet this draw shows: an HD picture holds only its rows (a 1x art the whole sheet)
static WartArt g_wartHd;  // the HD picture in use: its size in the art's own texels (texW, texH: u and v are parts of the whole, whatever the level)
static void WartGridNote(TpKey key, const char *why)
{
    g_wartGridFrame = g_wartFrame;
    g_wartGridKey = key;
    strcpy_s(g_wartGridWhy, sizeof g_wartGridWhy, why && *why ? why : "its art is loading");
}

// The art (or the reason there is none) of a picture about to be drawn. NULL = none (black). v3.63.1 WF363: rec / sel /
// bound as WartOrigOf (the sprite's record and part; a batch: NULL, -1 and the texture the game bound).
// v3.66 WP366: the grid's refusal kept for its black-sides line (WartGridNote); a picture without art dumped (WideArtDump).
static WartArt *WartFind(const BYTE *hdr, const BYTE *rec, int sel, const void *bound, DWORD site, WartOrig *o, void **tex)
{
    TpKey key = 0;
    const char *why = NULL;
    char b[160];
    int i, orig = 0;
    *tex = NULL;
    if (!g_wartScanned) {
        WartScan();
        WartCuSync(1);  // v3.68 B CU368: the keys only custom files have
    }
    if (WartOrigOf(hdr, rec, sel, bound, o, b, sizeof b) && HdpWide(o, &g_wartHd.m, tex, &g_wartHd.seeThrough) && g_wartMaxV <= (float)g_wartHd.m.rows + 1.0f) {  // v4.8.0 HDPIC: known by its key; no file of the player's for it
        g_wartHd.texW = (unsigned)g_wartHd.m.artW, g_wartHd.texH = (unsigned)g_wartHd.m.rows, g_wartHd.scale = 1, g_wartHd.tex = *tex;
        g_wartHd.seeThrough = g_wartHd.seeThrough && WartSeeThroughKey(g_wartHd.m.key);
        return &g_wartHd;
    }
    *tex = NULL;
    if (g_wartPackWhy && !g_wartCuN) why = g_wartPackWhy;  // v3.68 B CU368: custom art works without the stock pack
    else if (!WartOrigOf(hdr, rec, sel, bound, o, b, sizeof b)) why = b;  // v3.63.1 WF363: the failed check named
    else {
        orig = 1;  // v3.66 WP366: o is the original (the dump reads it)
        i = WartArtOf(o, &key);
        if (site == MW_SITE_GRID || site == MW_SITE_LOAD) CuDumpOrig(o, key, site);  // v3.68 B CU368 ([Custom] Dump; sprites: SpriteFill)
        if (i < 0) {
            if (key) sprintf_s(b, sizeof b, "%016I64x is not in the pack", key), why = b;
            else why = "no picture of its size in the pack";
        } else if ((*tex = WartTexture(i, o, &why)) != NULL)
            return &g_wartArt[i];
    }
    WartLineNone(site, hdr, key, why);
    if (site == MW_SITE_GRID) WartGridNote(key, why);  // v3.66 WP366
    if (g_wartDump && why && *why) {  // v3.66 WP366: (loading / waiting: it has art)
        char ob[160];
        if (!orig && g_wartPackWhy) orig = WartOrigOf(hdr, rec, sel, bound, o, ob, sizeof ob);
        if (orig) WartDumpOrig(o, key, site, site == MW_SITE_GRID ? "grid" : site == MW_SITE_LOAD ? "load" : "pillars", why);
    }
    return NULL;
}

// ---------------------------------------------------------------- drawing
static int WartWanted(void)
{
    return MwSidesArt(g_mwSides) && !g_mwDead && g_menuPillars && g_haveConsts && g_scale2d > 1.001f;  // v3.70.1 P3: + Full Width's pictures that keep Wide Art
}

static void WartFault(DWORD site)
{
    g_mwDead = 1;  // menuwide's switch: no sides drawn by us for the rest of the start (MenuPillars' black stays)
    if (LogQuota(&g_wartFaultQ, 2))
        LogAnomaly("wide art", "drawing the Wide Art of %s (from %08lX) faulted: black sides (and the stretched backdrop) for "
                   "the rest of this start", MwWhat(site), site);
}

// v3.66 WP366: a refusal of the grid before its picture is known (no key): kept for its black-sides line. Returns 0.
static int WartFlushNo(DWORD site, const char *why)
{
    if (site == MW_SITE_GRID) WartGridNote(0, why);
    return 0;
}

// Flush, before MwGridPick. 1 = the picture was drawn with its Wide Art (Flush returns). With no art for this picture
// but Wide Art already drawn this frame by an earlier layer of the grid, *world = 0 and no strips (the art stays beside
// the 4:3 layer).
static int WartFlushArt(DWORD site, int *world, const MwFlushArgs *fa)
{
    static float keep[12 * 7];
    WartOrig o;
    WartArt *a;
    void *tex, *old = NULL, *dev = DEV, *bound = NULL;  // v3.68 B CU368: bound at the function's scope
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
            if (used >= 0) return WartFlushNo(site, "two batch slots in use");  // v3.66 WP366: the reason kept (grid)
            used = b;
            n = (int)BATCH_COUNT(b);
        }
    if (used < 0 || n < 3 || n > WART_MAX_VERTS || n + 12 > WART_SLOT_CAP || n % 3 || (BATCH_TYPE(used) != 2 && BATCH_TYPE(used) != 3))
        return WartFlushNo(site, "not one triangle list of a plain size");
    v = (float *)BATCH_VERTS(used);
    colour = *(const DWORD *)(v + 4);
    for (i = 1; i < n; ++i)
        if (*(const DWORD *)(v + i * 7 + 4) != colour) return WartFlushNo(site, "not one colour");  // one colour (the grid's, the Load picture's)
    if (!MwBatchExtent(v, n, 7, &e)) return WartFlushNo(site, "no plain extent");
    {   // v3.63.1 WF363: the texture the game bound (keepTexture): picks the part of a record of several (only compared)
        if (FAILED(((WartGetTex_t)VT(dev, WARTV_GETTEX))(dev, 0, &bound))) bound = NULL;
        else if (bound) ((Release_t)VT(bound, VT_RELEASE))(bound);  // the game's record keeps its own reference
        g_wartMaxV = e.v1;  // v4.8.0 HDPIC
        a = WartFind((const BYTE *)fa->tex, NULL, -1, bound, site, &o, &tex);
    }
    if (a == NULL) {
        if (site == MW_SITE_GRID && g_wartFrame && g_wartArtFrame == g_wartFrame) *world = 0;  // the art drawn under it stays
        return 0;
    }
    // v3.68 B CU368: the picture's own texture was replaced (a custom textures\ file or [Textures] Pack) and the art in
    // use is not the user's own centre: on the grid / Load Game the user's picture is drawn with black sides (Route C,
    // the stock sides under it, is built for sprites only in this version: the grid's two cross-fading layers would need
    // a second flush each)
    if (!(a->custom && a->mode == CU_MODE_OWN) && CuReplacedTex(bound, a->m.key)) {
        if (WartFirst(site | 0x08000000u, a->m.key))
            Log("custom: %s (%016I64x) on %s: its picture is replaced (textures\\): black sides beside it (stock sides under a "
                "replaced title / Options / Load Game backdrop are not built in this version)", a->m.name, a->m.key, MwWhat(site));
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
        v[i * 7 + 5] = WartBatchU(v[i * 7 + 5] + (float)a->m.x0, wn, a->texW / WART_SC(a));
        v[i * 7 + 6] = WartBatchV(v[i * 7 + 6], hn, a->texH / WART_SC(a));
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
            p[5] = WartBatchU(kRight[i] ? side[b].uR : side[b].uL, wn, a->texW / WART_SC(a));
            p[6] = WartBatchV(kBottom[i] ? e.v1 : e.v0, hn, a->texH / WART_SC(a));
        }
    }
    *(DWORD *)(0x12F6DC8 + used * 12) = (DWORD)k;
    __try {
        if (FAILED(((WartGetTex_t)VT(dev, WARTV_GETTEX))(dev, 0, &old))) old = NULL;  // the original the game bound (AddRef'd)
        ((WartSetTex_t)VT(dev, WARTV_SETTEX))(dev, 0, tex);
        if (!g_ifaceSet) Apply2D(&g_iface);
        if (a == &g_wartHd) HdpFlushArm(1);  // v4.8.0 HDPIC
        g_flushTramp(fa->a0, fa->a1, fa->a2, fa->a3, fa->a4, fa->a5, fa->a6, fa->tex, fa->a8, fa->a9, fa->tex2, fa->a11,
                     fa->a12, fa->mode);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_mwDead = 2;
    }
    if (a == &g_wartHd) HdpFlushArm(0);  // v4.8.0 HDPIC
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

// v3.66 WP366 (WA365): WartSpriteArt split into the plan (WartSpritePrep: the art found, the widened sprite planned, no
// draw) and the draw (WartSpriteDraw), so the art is known BEFORE the black sides (WartPillarSprite).
typedef struct { WartArt *a; WartOrig ori; void *tex; float y0, y1, nx0, nx1; int nu0, nu1, routeC; } WartSprPrep;  // v3.68 B CU368: + routeC

// 1 = the picture has its Wide Art ready and the widened sprite is planned (p filled); 0 = black sides for it.
static int WartSpritePrep(void *obj, int type, DWORD site, WartSprPrep *p)
{
    const BYTE *o = (const BYTE *)obj;
    const char *why;
    float sx, sy, x0, x1, scrL, scrR, unit, cw;
    int u0, u1, plan;
    if (!WartWanted() || !g_spr40Tramp || !DEV || !o || type != 2 || DrawingOffscreen()) return 0;
    // v3.63.1 WF363: +0x20 is the bank record the game binds (0x563960 -> 0x42ACD0), not a palette: required now (below)
    if (*(const float *)(o + 0x60) != 0.0f) return 0;  // rotated
    if (*(const DWORD *)(o + 0x50) != *(const DWORD *)(o + 0x54) || *(const DWORD *)(o + 0x58) != *(const DWORD *)(o + 0x5C))
        return 0;  // a left-right colour ramp would stretch with the sprite
    sx = *(const float *)(o + 0x64);
    sy = *(const float *)(o + 0x68);
    if (!(sx > 0.0f) || !(sy > 0.0f)) return 0;
    x0 = *(const float *)(o + 0x30) - (float)*(const int *)(o + 0x6C) * sx;
    p->y0 = *(const float *)(o + 0x34) - (float)*(const int *)(o + 0x70) * sy;
    x1 = x0 + *(const float *)(o + 0x38) * sx;
    p->y1 = p->y0 + *(const float *)(o + 0x3C) * sy;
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
    g_wartMaxV = (float)max(*(const int *)(o + 0x44), *(const int *)(o + 0x4C));  // v4.8.0 HDPIC
    if ((p->a = WartFind(*(const BYTE *const *)(o + 0x18), *(const BYTE *const *)(o + 0x20), *(const int *)(o + 0x24), NULL, site,
                         &p->ori, &p->tex)) == NULL)  // v3.63.1 WF363: the sprite's record and part (+0x20 / +0x24)
        return 0;
    // v3.68 B CU368 (Route C): the picture's own texture was replaced (a custom textures\ file or [Textures] Pack) and the
    // art in use is not the user's own centre: the art draws the sides and the game then draws its own sprite (the user's
    // picture) on top (WartPillarSprite). [Custom] StockSidesUnder=0, or a see-through art: black sides beside it.
    p->routeC = 0;
    if (!(p->a->custom && p->a->mode == CU_MODE_OWN) && CuReplacedTex(*(void *const *)(p->ori.d3d + 0x1C), p->a->m.key)) {
        if (!g_cuSidesUnder || p->a->seeThrough) {
            if (WartFirst(site | 0x08000000u, p->a->m.key))
                Log("custom: %s (%016I64x): its picture is replaced (textures\\): black sides beside it (%s)", p->a->m.name, p->a->m.key,
                    !g_cuSidesUnder ? "[Custom] StockSidesUnder=0" : "its art has see-through sides");
            return 0;
        }
        p->routeC = 1;
    }
    cw = *(volatile int *)0x137F980 ? 640.0f : CANVAS_W;
    WartScreen(cw, g_scale2d, *(int *)0x5D524C, &scrL, &scrR, &unit);
    plan = WartSpritePlan(&p->a->m, x0, x1, u0, u1, scrL, scrR, unit, &p->nx0, &p->nx1, &p->nu0, &p->nu1, &why);
    if (plan <= 0) {
        if (plan < 0) WartLineNone(site, p->ori.hdr, p->a->m.key, why);
        return 0;
    }
    return 1;
}

// The planned sprite drawn with its Wide Art. Always 1 (*r = the draw's result; 0 after a fault).
static int WartSpriteDraw(void *obj, int type, DWORD site, const WartSprPrep *p, int *r)
{
    BYTE *o = (BYTE *)obj, save[0x74];
    void *dev = DEV, *stockTex;
    WORD hdrW, hdrH;  // v4.8.0 HDPIC: + the height (a 1x art has the original's)
    memcpy(save, o, sizeof save);
    hdrW = *(const WORD *)p->ori.hdr;  // (WartOrigOf read it: a live header)
    hdrH = ((const WORD *)p->ori.hdr)[2];
    stockTex = *(void **)(p->ori.d3d + 0x1C);  // v3.63.1 WF363: ori.d3d is the record's part 0x42ACD0 binds for this sprite
    __try {
        *(float *)(o + 0x30) = p->nx0;
        *(float *)(o + 0x34) = p->y0;
        *(float *)(o + 0x38) = p->nx1 - p->nx0;
        *(float *)(o + 0x3C) = p->y1 - p->y0;
        *(int *)(o + 0x40) = p->nu0;
        *(int *)(o + 0x48) = p->nu1;  // v0 / v1 stay (the wide texture has the original's rows)
        *(float *)(o + 0x64) = *(float *)(o + 0x68) = 1.0f;
        *(int *)(o + 0x6C) = *(int *)(o + 0x70) = 0;
        *(WORD *)(BYTE *)p->ori.hdr = (WORD)(p->a->texW / WART_SC(p->a));  // 0x42AE20: u is divided by the header's width
                                                                         // v3.68 B CU368: a 2x texture: texW / 2 (v: the header's height, unchanged)
        if (p->a == &g_wartHd) ((WORD *)(BYTE *)p->ori.hdr)[2] = (WORD)p->a->texH, HdpSpriteArm(1);  // v4.8.0 HDPIC
        *(void **)(p->ori.d3d + 0x1C) = p->tex;  // v3.63.1 WF363: 0x42ACD0 (was: 0x42AAC0) binds it for this sprite
        *r = g_spr40Tramp(o, type);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_mwDead = 2;
    }
    *(void **)(p->ori.d3d + 0x1C) = stockTex;
    *(WORD *)(BYTE *)p->ori.hdr = hdrW;
    ((WORD *)(BYTE *)p->ori.hdr)[2] = hdrH;
    if (p->a == &g_wartHd) HdpSpriteArm(0);  // v4.8.0 HDPIC
    memcpy(o, save, sizeof save);
    if (dev) ((WartSetTex_t)VT(dev, WARTV_SETTEX))(dev, 0, stockTex);  // as after the stock draw: the original bound
    if (g_mwDead == 2) {
        WartFault(site);
        *r = 0;
        return 1;
    }
    g_wartArtFrame = g_wartFrame;
    WartLineArt(site, p->a, 3);
    return 1;
}

// v3.63's entry (BlackSides, then this): kept so a SpriteDraw40 without the v3.66 line still builds and works as v3.65.
static int WartSpriteArt(void *obj, int type, DWORD site, int *r)
{
    WartSprPrep p;
    return WartSpritePrep(obj, type, site, &p) && WartSpriteDraw(obj, type, site, &p, r);
}

// v3.66 WP366 (WA365): SpriteDraw40's whole SPR_PILLARS block (one call, placed by the cut-scenes worker who owns
// SpriteDraw40): the art looked up first; black sides (v1.8 BlackSides) unless the art is ready and see-through (cordmz /
// rinjin: the list AND their sides, WartMakeTexture); the art drawn; else MenuSides=Ambient's edge (MwSpriteSides).
// 1 = drawn with its Wide Art (*r = the draw's result: SpriteDraw40 returns it); 0 = the game's own draw follows.
static int WartPillarSprite(void *obj, int type, DWORD site, int *r)
{
    WartSprPrep p;
    const int art = WartSpritePrep(obj, type, site, &p);
    MwFullFallback(site, MwFullWhy(site));  // v3.70.1 P3: Menus Full Width keeps Wide Art for this picture (once per picture)
    if (art && p.a->seeThrough) {
        if (WartFirst(site | 0x20000000u, p.a->m.key))
            Log("menus wide: %s (from %08lX) at %dx%d: Wide Art %016I64x (%s) has see-through sides: no black under them (the "
                "scene shows beside the page as around it)", MwWhat(site), site, *(int *)0x5D524C, *(int *)0x5D5250, p.a->m.key,
                p.a->m.name);
    } else
        BlackSides();  // v1.8
    if (art) {
        const int drawn = WartSpriteDraw(obj, type, site, &p, r);
        if (p.routeC && !g_mwDead) {  // v3.68 B CU368 (Route C): the game's own sprite, the user's picture, on top
            if (WartFirst(site | 0x04000000u, p.a->m.key))
                Log("custom: %s (%016I64x) on %s: its picture is replaced (textures\\): the stock sides under it, the replaced "
                    "picture drawn on top (Route C; [Custom] StockSidesUnder=0 = black sides)", p.a->m.name, p.a->m.key, MwWhat(site));
            return 0;
        }
        return drawn;
    }
    MwSpriteSides((const BYTE *)obj, site);  // v3.62 MN362: the ambient edge over the black
    return 0;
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
// v3.70.1 P3: Menus Full Width drew the enlarged backdrop (menuwide.inc MwGridFullPost): the same 4:3 clip for the rest of
// the frame (the page slide cut at the 4:3 box, as beside Wide Art; [Window] BlackSidesClip=0 turns it off too)
static void WartFullArm(DWORD site)
{
    static int s_logged;
    g_mwBlackFrame = g_wartFrame;
    if (!s_logged) {
        s_logged = 1;
        Log("menus wide: Menus Full Width: after %s (from %08lX) at %dx%d: %s", MwWhat(site), site, *(int *)0x5D524C,
            *(int *)0x5D5250, !g_mwBlackClipIni ? "no 4:3 clip ([Window] BlackSidesClip=0): a page slide shows over the backdrop"
            : g_wartClipDead ? "the device refused the clip planes: a page slide shows over the backdrop"
            : "the 4:3 clip is on for the rest of each such frame (a page slide is cut at the 4:3 box)");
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
// v3.66 WP366 (WA365): the pinned arts (title / option / save) are read as soon as the pack is scanned (one read at a
// time, each frame end until all are read), never released for idling, and their read file is kept until drawn: the
// first opening of the title / Options / Load Game and every reopening after 30 s show the art from the first frame.
static void WartPinStep(void)
{
    int i;
    if (!g_wartScanned || (g_wartPackWhy && !g_wartCuN) || g_wartReading) return;  // v3.68 B CU368: + custom
    for (i = 0; i < g_wartN; ++i) {
        WartArt *a = &g_wartArt[i];
        if (a->pinned && a->state == WART_IDLE && WartHasFile(a)) {  // v3.68 B CU368: a custom file too
            if (WartStartRead(a)) LogV("wide art: %016I64x (%s) pinned: its file is read early", a->m.key, a->m.name);
            return;
        }
    }
}

// v3.68 B CU368: after a re-read (custom.inc CuRescanNow; no read in flight): a key whose custom files changed is
// released (its texture, its read file) and starts again from its first file at its next draw; the keys only custom
// files have are added. quiet (the first scan): no line.
static void WartCuSync(int quiet)
{
    int i, k, count, same, layers, changed = 0, added = 0, dropped = 0;
    const CuList *l = &g_cuList[CU_KIND_WIDE];
    if (!g_wartScanned) return;  // (WartFind scans and syncs at the first picture)
    for (i = 0; i < g_wartN; ++i) {
        WartArt *a = &g_wartArt[i];
        const unsigned sig = CuWideSig(a->m.key);
        if (sig == a->cuSig || a->state == WART_LOADING) continue;  // (LOADING: not reached, the caller waits for no read)
        a->cuSig = sig;
        ++changed;
        if (a->buf) VirtualFree(a->buf, 0, MEM_RELEASE);
        a->buf = NULL;
        WartRelease(a);  // (bound only inside its own draw: never at a frame end)
        a->cuAt = a->custom = a->mode = a->badLogged = a->waitLogged = a->readHard = 0;
        a->cuSoftAt = 0;  // v3.68 FIX1
        a->scale = 1;
        if (a->stock) a->m = a->stockM;
    }
    for (i = 0; i < l->n; i = CuRunInfo(l->e, l->n, i, &count, &same, &layers)) {
        const TpKey key = l->e[i].key;
        WartArt *a;
        for (k = 0; k < g_wartN && g_wartArt[k].m.key != key; ++k) {}
        if (k < g_wartN) continue;
        if (g_wartN >= WART_ALL) {
            ++dropped;
            continue;
        }
        a = &g_wartArt[g_wartN++];
        memset(a, 0, sizeof *a);
        a->m.key = key;
        strcpy_s(a->m.name, sizeof a->m.name, *CuStockName(key) ? CuStockName(key) : "custom");
        a->scale = 1;
        a->pinned = WartPinnedKey(key);
        a->cuSig = CuWideSig(key);
        ++added;
    }
    for (g_wartCuN = i = 0; i < g_wartN; ++i) g_wartCuN += CuCand(CU_KIND_WIDE, g_wartArt[i].m.key, 0) != NULL;
    memset(g_wartMemo, 0, sizeof g_wartMemo);  // (a cached "no art" may have art now)
    if (dropped) Log("custom: Wide Art: %d key(s) past the %d custom keys without stock art: not used", dropped, WART_CU_KEYS);
    if (!quiet || added)
        LogV("custom: Wide Art: %d key(s) with custom files (%d without stock art), %d changed since the last scan (read again at their "
             "next draw)", g_wartCuN, added, changed);
}

static void WartFrameEnd(void)
{
    int i;
    ++g_wartFrame;
    if (g_cuRescanAsk && !g_wartReading) CuRescanNow();  // v3.68 B CU368: the re-read asked at an Options exit (no read in flight)
    WartPinStep();  // v3.66 WP366 (a test of a few words until a pinned art is to be read)
    if (g_wartFrame & 63) return;
    CuBankSweep();  // v3.68 FIX1 (D1): the custom bank textures the game released leave [Custom] MaxMB's count
    for (i = 0; i < g_wartN; ++i) {
        WartArt *a = &g_wartArt[i];
        // v3.68 FIX1 (D2): a picture whose custom file was refused for this time only and that was left with nothing to
        // show (no lower file: black sides) tries its files again after WART_CU_RETRY_MS (one read, not every frame)
        if (a->cuSoftAt && a->state == WART_IDLE && a->cuAt && GetTickCount() - a->cuSoftAt >= WART_CU_RETRY_MS)
            a->cuAt = 0, a->cuSoftAt = 0;
        if (a->pinned) {  // v3.66 WP366: kept loaded (and its read file kept until it is drawn)
            if (a->state == WART_READY && DEV && a->dev != DEV) WartRelease(a);  // an older device's texture: read again (WartPinStep)
            continue;
        }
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
