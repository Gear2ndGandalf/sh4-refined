// ================================================================ v4.8.0 HDPIC: HD pictures: maps, memos, menu backgrounds, item icons
// Options > Display > Wide Screen > HD Pictures, [HDPictures] Maps, Memos, Menus, Icons = HD or Original. Pure rules, files and sizes: hdpics_sim.h.
//
// The game's textures stay as they are. All these pictures are sprites (0x565840: the map page 0x51E1D0, the Scrap Book 0x520BB0, the memos 0x50A200,
// the item box 0x510680, the belt's and the box's items 0x513940 ..) or one of five flushes (0x564210: the title's and the Options' grid, the Load
// Game screen, the title's logo); for one such draw our texture stands in the slot the game binds from (the record's part +0x1C, 0x42ACD0), as
// Wide Art does it, and the header says the art's size (0x42AE20), so the game's own code makes the right u and v. So a switch works at once, the
// visions' shaders (hudbelt.inc) see our picture in stage 0, and a texture the player's own mod has put in the game's place goes before ours.
// The sprite's code turns mipmapping off (0x564F00, stage state 0x12), so its call of the vertex shader just before the draw (0x5652A1) is ours too.
// Wide Art asks here first (wideart.inc WartFind): an HD picture that holds the sides is used in the place of the 1x one.
//
// Memory: MANAGED textures, as the game's own: they live through a device reset (the same picture can be needed in the next frame), and only the levels this screen
// needs are read. Another screen height that needs another level: given back and read again at the next draw. Not drawn for 30 s, or the row on Original:
// given back at a frame's end. Nothing is hashed twice: a picture's key is kept by its header, its bytes' address and a fingerprint.
#include "hdpics_sim.h"
enum { HDP_IDLE, HDP_LOADING, HDP_READ, HDP_READY, HDP_BAD };
#define HDP_RETRY_MS 10000u      // a picture the device or the memory refused is tried again after this
#define HDP_LODBIAS (-0.5f)      // sharp, but never more than 1.4 texels a pixel
typedef struct {
    HdpInfo m;
    int file;                    // <key>.dds is there
    volatile LONG state;         // the reader thread's last write is READ or BAD; all else is the game thread's
    BYTE *buf;                   // the levels read, until the texture is made
    HdpDds f;
    int level, forH, side;       // the first level read, the screen height it was chosen for, see-through sides
    void *tex, *dev;
    DWORD use, asked, soft;      // the last draw that asked for it; the read; refused for now at this tick
    int tries, said, badSaid;
    char why[120];
} HdpPic;
static HdpPic g_hdp[HDP_MAX];
static int g_hdpN, g_hdpScanned, g_hdpHave[HDP_KINDS], g_hdpDoor, g_hdpDead, g_hdpMip;
static volatile LONG g_hdpSel[HDP_KINDS], g_hdpSnap[HDP_KINDS], g_hdpReading, g_hdpLogQ, g_hdpFaultQ;
static int g_hdpRead;            // the ini was read
static char g_hdpDir[MAX_PATH];
static unsigned g_hdpMaxW, g_hdpMaxH;
static void *g_hdpCapsDev;
static int g_hdpPow2;
static struct { int w, h; } g_hdpSize[16];
static int g_hdpSizeN;
typedef struct { const BYTE *hdr, *l0; DWORD n; unsigned fp; int at; } HdpMemo;
static HdpMemo g_hdpMemo[64];
static int g_hdpMemoNext, g_hdpHashes, g_hdpMakes;  // (the two: this frame's)
static int g_hdpSprite;          // a sprite is being drawn with one of ours (hkHdpVs)
typedef HRESULT(STDMETHODCALLTYPE *HdpGetTSS_t)(void *, DWORD, DWORD, DWORD *);
typedef HRESULT(STDMETHODCALLTYPE *HdpSetTSS_t)(void *, DWORD, DWORD, DWORD);
enum { HDPV_GETTSS = 62, HDPV_SETTSS = 63, HDP_STATES = 6 };
static const DWORD kHdpState[HDP_STATES] = { 16 /*MAGFILTER*/, 17 /*MINFILTER*/, 18 /*MIPFILTER*/, 19 /*MIPMAPLODBIAS*/, 13 /*ADDRESSU*/, 14 /*ADDRESSV*/ };
static DWORD g_hdpKeep[HDP_STATES];
static int g_hdpKept;

// ---------------------------------------------------------------- the settings
static void HdpIniRead(int again)  // again: the file changed while the game runs (gameplay.inc GpIniReread)
{
    int k, v;
    char s[64];
    for (k = 0; k < HDP_KINDS; ++k) {
        if (again) {
            if (g_iniFallback) return;
            GetPrivateProfileStringA("HDPictures", kHdpKey[k], "\x01", s, sizeof s, g_iniPath);
            if (s[0] == '\x01') continue;
        } else IniStr("HDPictures", kHdpKey[k], s, sizeof s);
        for (v = 0; v < 2 && _stricmp(s, kHdpVal[v]); ++v) {}
        if (v == 2) {
            v = again ? (int)g_hdpSel[k] : 0;
            IniNotUnderstood("HDPictures", kHdpKey[k], s, kHdpVal[v]);
        }
        if (again && v != g_hdpSel[k]) Log("hd pictures: [HDPictures] %s read again: %s", kHdpKey[k], kHdpVal[v]), InterlockedExchange(&g_hdpSnap[k], v);
        InterlockedExchange(&g_hdpSel[k], v);
    }
}
static int HdpGet(int k)
{
    if (!g_hdpRead) g_hdpRead = 1, HdpIniRead(0);
    return g_hdpSel[k];
}
static int HdpKindOn(int k) { return !g_hdpDead && HdpGet(k) == 0; }
static void HdpSet(int k, int v, int save, const char *from)
{
    const int was = HdpGet(k);
    if (v < 0 || v > 1) return;
    InterlockedExchange(&g_hdpSel[k], v);
    if (save && !g_iniFallback && !WritePrivateProfileStringA("HDPictures", kHdpKey[k], kHdpVal[v], g_iniPath)) {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 5)) Log("hd pictures: %s=%s applies now but could not be saved in SH4Refined.ini (error %lu)", kHdpKey[k], kHdpVal[v], GetLastError());
    } else if (v != was) Log("hd pictures: %s %s (%s)", kHdpKey[k], kHdpVal[v], from);
}

// ---------------------------------------------------------------- what is installed
static void HdpScan(void)  // once, game thread: the manifest and which of its files are there
{
    static HdpInfo in[HDP_MAX];
    char p[MAX_PATH];
    const char *why = NULL;
    BYTE *t = NULL;
    HANDLE f;
    LARGE_INTEGER fs;
    DWORD got = 0;
    int i, k, bad = 0, line = 0, n = 0, files = 0;
    if (g_hdpScanned) return;
    g_hdpScanned = 1;
    g_hdpDoor = OwnFindShipFile(OWNP_WIDE, "options_door.dds", p, sizeof p) >= 0;  // (optbg.inc: it belongs to Menus)
    if (OwnFindShipFile(OWNP_HDPICS, "manifest.tsv", p, sizeof p) < 0) {
        Log("hd pictures: none installed (no %s): the game's own pictures", p[0] ? p : "manifest.tsv");
        return;
    }
    strcpy_s(g_hdpDir, sizeof g_hdpDir, p);
    *strrchr(g_hdpDir, '\\') = 0;
    f = U8CreateFile(p, GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL);
    if (f == INVALID_HANDLE_VALUE) why = "it cannot be opened";
    else if (!GetFileSizeEx(f, &fs) || fs.QuadPart > 0x40000) why = "its size is out of range";
    else if ((t = (BYTE *)calloc(1, (size_t)fs.QuadPart + 1)) == NULL || !ReadFile(f, t, (DWORD)fs.QuadPart, &got, NULL) || got != (DWORD)fs.QuadPart)
        why = "it cannot be read";
    else if ((n = HdpManifest((const char *)t, in, HDP_MAX, &bad, &why, &line)) < 0) n = 0, why = "it does not begin with format 1";
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    free(t);
    if (why && !bad) {
        Log("hd pictures: %s is not used: %s: the game's own pictures", p, why);
        return;
    }
    if (bad) Log("hd pictures: %s: %d line(s) left out; the first, line %d: %s", p, bad, line, why);
    for (i = 0; i < n; ++i) {
        HdpPic *a = &g_hdp[i];
        memset(a, 0, sizeof *a);
        a->m = in[i];
        sprintf_s(p, sizeof p, "%s\\%016I64x.dds", g_hdpDir, a->m.key);
        a->file = OwnIsFile(p);
        files += a->file, g_hdpHave[a->m.kind] += a->file;
        if (!a->file) continue;
        for (k = 0; k < g_hdpSizeN && (g_hdpSize[k].w != a->m.origW || g_hdpSize[k].h != a->m.origH); ++k) {}
        if (k == g_hdpSizeN && k < 16) g_hdpSize[k].w = a->m.origW, g_hdpSize[k].h = a->m.origH, ++g_hdpSizeN;
    }
    g_hdpN = n;
    Log("hd pictures: %s: %d listed, %d with their file (maps %d, memos %d, menus %d, icons %d); Maps %s, Memos %s, Menus %s, Icons %s", g_hdpDir, n, files,
        g_hdpHave[HDP_MAPS], g_hdpHave[HDP_MEMOS], g_hdpHave[HDP_MENUS], g_hdpHave[HDP_ICONS], kHdpVal[HdpGet(0)], kHdpVal[HdpGet(1)], kHdpVal[HdpGet(2)], kHdpVal[HdpGet(3)]);
}
static const char *HdpWhy(int k)  // NULL = the row can be used, else its grey line
{
    HdpScan();
    if (g_hdpDead || ((k != HDP_MENUS || !g_hdpDoor) && g_hdpHave[k] && !g_spr40Tramp)) return OLW_NA_SESSION;
    return g_hdpHave[k] || (k == HDP_MENUS && g_hdpDoor) ? NULL : OLW_HDPICTURES_GREY;
}
static void HdpFault(const char *what)
{
    g_hdpDead = 1;
    if (LogQuota(&g_hdpFaultQ, 2)) LogAnomaly("hd pictures", "%s faulted: the game's own pictures for the rest of this start", what);
}

// ---------------------------------------------------------------- reading and making
static DWORD WINAPI HdpReadThread(LPVOID p)
{
    HdpPic *a = (HdpPic *)p;
    char path[MAX_PATH];
    unsigned char hdr[128];
    LARGE_INTEGER fs, at;
    DWORD got = 0, need = 0;
    BYTE *buf = NULL;
    const char *why = NULL;
    HANDLE f;
    sprintf_s(path, sizeof path, "%s\\%016I64x.dds", g_hdpDir, a->m.key);
    f = U8CreateFile(path, GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL);
    a->soft = 0;
    if (f == INVALID_HANDLE_VALUE) why = "it cannot be opened";
    else if (!GetFileSizeEx(f, &fs)) why = "its size cannot be read";
    else if (fs.QuadPart < 128 || !ReadFile(f, hdr, 128, &got, NULL) || got != 128) why = "it is not a DDS picture";
    else if ((why = HdpHeader(hdr, (unsigned long long)fs.QuadPart, &a->m, &a->f)) != NULL) {}
    else if ((a->level = HdpLevelOf(&a->f, a->m.scale, a->forH, g_hdpMaxW, g_hdpMaxH)) < 0) why = "this device's largest texture is too small";
    else {
        need = HdpBytes(&a->f, a->level), at.QuadPart = a->f.off[a->level];
        if (!(buf = (BYTE *)VirtualAlloc(NULL, need, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE))) why = "no memory for it", a->soft = GetTickCount() | 1;
        else if (!SetFilePointerEx(f, at, NULL, FILE_BEGIN) || !ReadFile(f, buf, need, &got, NULL) || got != need) why = "it cannot be read to its end";
        else a->side = HdpSideAlpha(&a->m, &a->f, a->level, buf);
    }
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    if (why) {
        if (buf) VirtualFree(buf, 0, MEM_RELEASE);
        buf = NULL;
        strcpy_s(a->why, sizeof a->why, why);
    }
    a->buf = buf;
    InterlockedExchange(&a->state, why ? HDP_BAD : HDP_READ);
    InterlockedExchange(&g_hdpReading, 0);
    return 0;
}
static void HdpFree(HdpPic *a)  // game thread, no read of it running
{
    if (a->tex) {
        __try {  // (an older device's objects may be gone: as WartReleaseOld)
            ((Release_t)VT(a->tex, VT_RELEASE))(a->tex);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    if (a->buf) VirtualFree(a->buf, 0, MEM_RELEASE);
    a->tex = a->dev = NULL, a->buf = NULL;
    InterlockedExchange(&a->state, HDP_IDLE);
}
static void HdpBad(HdpPic *a, const char *why, int soft)  // soft: not the file's fault: tried again, three times
{
    HdpFree(a);
    if (why != a->why) strcpy_s(a->why, sizeof a->why, why);
    a->soft = soft && ++a->tries < 4 ? GetTickCount() | 1 : 0;
    InterlockedExchange(&a->state, HDP_BAD);
    if (!a->badSaid++ && LogQuota(&g_hdpLogQ, 150)) Log("hd pictures: %016I64x (%s) is not used: %s: the game's own picture", a->m.key, a->m.name, a->why);
}
static int HdpCaps(void *dev)
{
    DWORD caps[128];  // D3DCAPS8 (212 bytes): TextureCaps +60, MaxTextureWidth +88, MaxTextureHeight +92
    if (g_hdpCapsDev == dev) return g_hdpMaxW && !g_hdpPow2;
    memset(caps, 0, sizeof caps);
    g_hdpCapsDev = dev, g_hdpMaxW = g_hdpMaxH = 0;
    if (FAILED(((HRESULT(STDMETHODCALLTYPE *)(void *, void *))VT(dev, 7))(dev, caps))) caps[22] = 0;
    g_hdpMaxW = caps[22], g_hdpMaxH = caps[23], g_hdpPow2 = (caps[15] & 2) != 0;
    if ((!g_hdpMaxW || g_hdpPow2) && LogQuota(&g_hdpFaultQ, 2)) Log("hd pictures: this device takes only textures whose sides are powers of two: the game's own pictures");
    return g_hdpMaxW && !g_hdpPow2;
}
static int HdpMake(HdpPic *a, void *dev)  // READ -> READY (or BAD)
{
    struct { int pitch; BYTE *bits; } lr;
    const int n = a->f.levels - a->level;
    void *tex = NULL;
    const BYTE *s = a->buf;
    char b[100];
    int l;
    unsigned r;
    HRESULT hr = ((WartCreateTex_t)VT(dev, WARTV_CREATETEX))(dev, a->f.lw[a->level], a->f.lh[a->level], n, 0, a->f.fmt, 1 /* MANAGED */, &tex);
    for (l = 0; l < n && SUCCEEDED(hr) && tex; ++l) {
        const unsigned row = HdpRowBytes(&a->f, a->level + l), rows = HdpRows(&a->f, a->level + l);
        memset(&lr, 0, sizeof lr);
        hr = ((WartLock_t)VT(tex, 16))(tex, l, (int *)&lr, NULL, 0);
        if (FAILED(hr) || !lr.bits || lr.pitch < (int)row) {
            if (SUCCEEDED(hr)) ((WartUnlock_t)VT(tex, 17))(tex, l), hr = E_FAIL;
            break;
        }
        for (r = 0; r < rows; ++r, s += row) memcpy(lr.bits + (size_t)r * lr.pitch, s, row);
        ((WartUnlock_t)VT(tex, 17))(tex, l);
    }
    if (FAILED(hr) || !tex) {
        if (tex) ((Release_t)VT(tex, VT_RELEASE))(tex);
        sprintf_s(b, sizeof b, "the device made no %ux%u %s texture (%08lX)", a->f.lw[a->level], a->f.lh[a->level], a->f.block == 8 ? "DXT1" : "DXT5", (DWORD)hr);
        HdpBad(a, b, 1);
        return 0;
    }
    VirtualFree(a->buf, 0, MEM_RELEASE);
    a->buf = NULL, a->tex = tex, a->dev = dev, a->tries = a->badSaid = 0;
    InterlockedExchange(&a->state, HDP_READY);
    return 1;
}
static int HdpPlace(const HdpPic *a, DWORD now)  // room for one more of its kind (the one drawn longest ago goes)
{
    static HdpLive v[HDP_MAX];
    int i, r;
    for (i = 0; i < g_hdpN; ++i)
        v[i].live = &g_hdp[i] != a && (g_hdp[i].state == HDP_READY || g_hdp[i].state == HDP_READ || g_hdp[i].state == HDP_LOADING), v[i].kind = g_hdp[i].m.kind, v[i].use = g_hdp[i].use;
    r = HdpRoom(v, g_hdpN, a->m.kind, now);
    if (r == HDP_ROOM) return 1;
    if (r == HDP_WAIT || g_hdp[r].state == HDP_LOADING) return 0;
    LogV("hd pictures: %016I64x (%s) makes room for %016I64x (%s)", g_hdp[r].m.key, g_hdp[r].m.name, a->m.key, a->m.name);
    HdpFree(&g_hdp[r]);
    return 1;
}
static void *HdpTex(HdpPic *a)  // the picture's texture for this draw, or NULL: the game's own this time
{
    void *dev = DEV;
    const DWORD now = GetTickCount();
    const int h = *(volatile int *)0x5D5250;
    HANDLE th;
    if (!dev || !a->file || h < 1 || !HdpCaps(dev)) return NULL;
    a->use = now;
    if (a->state == HDP_READY && a->dev != dev) HdpFree(a);
    if ((a->state == HDP_READY || a->state == HDP_READ) && a->forH != h) {
        if (HdpLevelOf(&a->f, a->m.scale, h, g_hdpMaxW, g_hdpMaxH) == a->level) a->forH = h;
        else HdpFree(a);
    }
    if (a->state == HDP_BAD) {
        if (!a->badSaid) HdpBad(a, a->why, a->soft != 0);  // (the reader's reason, said here)
        if (!a->soft || now - a->soft < HDP_RETRY_MS) return NULL;
        InterlockedExchange(&a->state, HDP_IDLE);
    }
    if (a->state == HDP_IDLE) {
        if (InterlockedCompareExchange(&g_hdpReading, 1, 0) != 0) return NULL;  // one at a time: the next frame asks again
        if (!HdpPlace(a, now)) {
            InterlockedExchange(&g_hdpReading, 0);
            return NULL;
        }
        a->asked = now, a->forH = h;
        InterlockedExchange(&a->state, HDP_LOADING);
        if ((th = CreateThread(NULL, 0, HdpReadThread, a, 0, NULL)) != NULL) CloseHandle(th);
        else {
            InterlockedExchange(&g_hdpReading, 0);
            HdpBad(a, "no thread to read it", 1);
        }
        return NULL;
    }
    if (a->state == HDP_READ && (g_hdpMakes++ || !HdpMake(a, dev))) return NULL;  // one a frame
    if (a->state != HDP_READY) return NULL;
    if (!a->said++ && LogQuota(&g_hdpLogQ, 150))
        Log("hd pictures: %016I64x (%s, %s) drawn in HD: %ux%u %s, level %d of %d, %.1f MB, %lu ms after it was asked for", a->m.key, a->m.name, kHdpKind[a->m.kind],
            a->f.lw[a->level], a->f.lh[a->level], a->f.block == 8 ? "DXT1" : "DXT5", a->level, a->f.levels, HdpBytes(&a->f, a->level) / 1048576.0, now - a->asked);
    return a->tex;
}

// ---------------------------------------------------------------- whose picture is it
static int HdpAny(void)  // a cheap no for every sprite when there is nothing to do
{
    if (g_hdpDead) return 0;
    if (!g_hdpScanned) HdpScan();
    return g_hdpSizeN && (HdpKindOn(0) || HdpKindOn(1) || HdpKindOn(2) || HdpKindOn(3));
}
static int HdpSized(const BYTE *hdr)  // (read by the caller's __try)
{
    const int w = *(const WORD *)hdr, h = *(const WORD *)(hdr + 4);
    int i;
    for (i = 0; i < g_hdpSizeN; ++i) if (g_hdpSize[i].w == w && g_hdpSize[i].h == h) return 1;
    return 0;
}
static HdpPic *HdpOf(const WartOrig *o)  // the picture of this texture, if it is ours to draw
{
    HdpPic *a;
    const unsigned fp = WartFingerprint(o->l0, o->n);
    int i, at = -1;
    for (i = 0; i < 64; ++i)
        if (g_hdpMemo[i].hdr == o->hdr && g_hdpMemo[i].l0 == o->l0 && g_hdpMemo[i].n == o->n && g_hdpMemo[i].fp == fp) break;
    if (i < 64) at = g_hdpMemo[i].at;
    else {
        HdpMemo *m;
        TpKey key;
        if (g_hdpHashes >= 2) return NULL;  // (not more than two a frame: the next one goes on)
        ++g_hdpHashes;
        key = TpKeyOf(o->l0, o->n);
        for (i = 0; i < g_hdpN; ++i) if (g_hdp[i].m.key == key && g_hdp[i].m.origW == (int)o->w && g_hdp[i].m.origH == (int)o->h) at = i;
        m = &g_hdpMemo[g_hdpMemoNext++ & 63];
        m->hdr = o->hdr, m->l0 = o->l0, m->n = o->n, m->fp = fp, m->at = at;
    }
    if (at < 0) return NULL;
    a = &g_hdp[at];
    if (!a->file || !HdpKindOn(a->m.kind)) return NULL;
    if (CuHasKey(CU_KIND_WIDE, a->m.key) || CuHasKey(CU_KIND_TEX, a->m.key) || CuReplacedTex(*(void *const *)(o->d3d + 0x1C), a->m.key)) return NULL;  // the player's own goes first
    return a;
}
// wideart.inc WartFind: the HD picture with its sides, in the place of the 1x one. 1 = ready (m, tex, see).
static int HdpWide(const WartOrig *o, WartInfo *m, void **tex, int *see)
{
    HdpPic *a;
    int r = 0;
    __try {
        if (!HdpAny() || !HdpSized(o->hdr) || (a = HdpOf(o)) == NULL || !HdpIsWide(&a->m) || (*tex = HdpTex(a)) == NULL) return 0;
        memset(m, 0, sizeof *m);
        m->key = a->m.key;
        strncpy_s(m->name, sizeof m->name, a->m.name, _TRUNCATE);
        m->artW = a->m.artW, m->x0 = a->m.x0, m->centreW = a->m.centreW, m->rows = a->m.rows, m->origW = a->m.origW, m->origH = a->m.origH;
        *see = a->side;
        r = 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        HdpFault("looking for a wide picture");
    }
    return r;
}

// ---------------------------------------------------------------- the filter: smooth between the levels, for our draw only
static void HdpStatesIn(void *dev)
{
    DWORD v[HDP_STATES] = { 2 /*LINEAR*/, 2, 2, 0, 3 /*CLAMP*/, 3 };
    const float bias = HDP_LODBIAS;
    int i;
    memcpy(&v[3], &bias, 4);
    for (i = 0; i < HDP_STATES; ++i)
        if (FAILED(((HdpGetTSS_t)VT(dev, HDPV_GETTSS))(dev, 0, kHdpState[i], &g_hdpKeep[i]))) g_hdpKeep[i] = i < 2 ? 2 : i < 4 ? 0 : 1;
    for (i = 0; i < HDP_STATES; ++i) ((HdpSetTSS_t)VT(dev, HDPV_SETTSS))(dev, 0, kHdpState[i], v[i]);
    g_hdpKept = 1;
}
static void HdpStatesOut(void *dev)
{
    int i;
    if (!g_hdpKept) return;
    g_hdpKept = 0;
    for (i = 0; i < HDP_STATES; ++i) ((HdpSetTSS_t)VT(dev, HDPV_SETTSS))(dev, 0, kHdpState[i], g_hdpKeep[i]);
}
static int __cdecl hkHdpVs(unsigned shader)  // 0x5652A1: SpriteDraw2's RenderSelectVShader, the last call before the draw
{
    const int r = ((int(__cdecl *)(unsigned))0x404EA0)(shader);
    if (g_hdpSprite && DEV) HdpStatesIn(DEV);
    return r;
}
static void HdpSpriteArm(int on)  // round a type-2 sprite's draw with one of ours
{
    g_hdpSprite = on;
    if (!on && DEV) HdpStatesOut(DEV);
}
static void HdpFlushArm(int on)   // round a flush (it sets MIN and MAG itself, never the other two)
{
    if (!DEV) return;
    if (on) HdpStatesIn(DEV);
    else HdpStatesOut(DEV);
}

// ---------------------------------------------------------------- the draws without sides
typedef struct { BYTE *o; void **slot, *stock; WORD *hdr, w, h; int u0, u1; } HdpSwap;
static void HdpSwapIn(HdpSwap *s, const WartOrig *o, const HdpPic *a, void *tex)
{
    void **const slot = (void **)(o->d3d + 0x1C);
    s->hdr = (WORD *)o->hdr, s->w = s->hdr[0], s->h = s->hdr[2], s->stock = *slot;
    s->slot = slot;  // (from here on there is something to put back: HdpSwapUndo)
    *slot = tex;
    s->hdr[0] = (WORD)a->m.artW, s->hdr[2] = (WORD)a->m.rows;
}
static void HdpSwapOut(HdpSwap *s)
{
    *s->slot = s->stock;
    s->hdr[0] = s->w, s->hdr[2] = s->h;
    if (DEV) ((WartSetTex_t)VT(DEV, WARTV_SETTEX))(DEV, 0, s->stock);  // as after the game's own draw
}
static void HdpSwapUndo(HdpSwap *s)  // a fault half way: what was done of it is taken back, before the game draws its own
{
    if (!s->slot) return;
    __try {
        if (DEV) HdpStatesOut(DEV);
        HdpSwapOut(s);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    s->slot = NULL;
}
static int HdpSpriteIn(BYTE *o, int type, HdpSwap *s)
{
    WartOrig ori;
    char why[160];
    HdpPic *a;
    void *tex;
    int *const uv = (int *)(o + 0x40);
    if (type != 2 || !o || !HdpAny()) return 0;
    s->slot = NULL;
    __try {
        const BYTE *hdr = *(const BYTE *const *)(o + 0x18), *rec = *(const BYTE *const *)(o + 0x20);
        if (!hdr || !rec || *(const int *)(o + 0x24) < 0 || !HdpSized(hdr)) return 0;
        if (!WartOrigOf(hdr, rec, *(const int *)(o + 0x24), NULL, &ori, why, sizeof why)) return 0;
        if (!*(void *const *)(ori.d3d + 0x1C)) return 0;  // (not made by the game yet: this draw makes it, and the player's own texture is known by it)
        if ((a = HdpOf(&ori)) == NULL || !HdpPartOk(&a->m, (float)uv[0], (float)uv[1], (float)uv[2], (float)uv[3]) || (tex = HdpTex(a)) == NULL) return 0;
        s->o = o, s->u0 = uv[0], s->u1 = uv[2];
        HdpSwapIn(s, &ori, a, tex);
        uv[0] += a->m.x0, uv[2] += a->m.x0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        HdpFault("looking at a sprite");
        HdpSwapUndo(s);
        return 0;
    }
    return 1;
}
static int HdpSpriteDraw(void *o, int type, DWORD site)  // SpriteDraw40, round hudbelt.inc's draw (so the visions' shaders see our picture)
{
    HdpSwap s;
    int r = 0;
    if (!HdpSpriteIn((BYTE *)o, type, &s)) return HbltSpriteDraw(o, type, site);
    HdpSpriteArm(1);
    __try {
        r = HbltSpriteDraw(o, type, site);
    } __finally {
        HdpSpriteArm(0);
        HdpSwapOut(&s);
        ((int *)(s.o + 0x40))[0] = s.u0, ((int *)(s.o + 0x40))[2] = s.u1;
    }
    return r;
}
static HdpSwap g_hdpFl;
static int HdpFlushIn(DWORD site, const MwFlushArgs *fa)  // the flushes that draw one of these pictures, bound by the game (keepTexture 1); 1 = HdpFlushOut after it
{
    void *dev = DEV, *bound = NULL, *tex;
    WartOrig ori;
    char why[160];
    HdpPic *a;
    float mu, mv;
    int b;
    DWORD i;
    if (site != MW_SITE_GRID && site != MW_SITE_LOAD && site != 0x5292D2 && site != 0x529707 && site != 0x52A669) return 0;
    if (!dev || !fa->tex || (BYTE)fa->a6 != 1 || !HdpAny()) return 0;
    g_hdpFl.slot = NULL;
    __try {
        if (!HdpSized((const BYTE *)fa->tex)) return 0;
        if (FAILED(((WartGetTex_t)VT(dev, WARTV_GETTEX))(dev, 0, &bound))) bound = NULL;
        else if (bound) ((Release_t)VT(bound, VT_RELEASE))(bound);  // (only compared)
        if (!WartOrigOf((const BYTE *)fa->tex, NULL, -1, bound, &ori, why, sizeof why) || (a = HdpOf(&ori)) == NULL) return 0;
        {   // the flush divides by the size that comes with the call (the grid: 512 x 512), else by the header's, which is the art's during our draw
            const float aw = *(const float *)&fa->a8, ah = *(const float *)&fa->a9;
            const int arg = aw > 0.0f && ah > 0.0f;
            mu = arg ? aw / (float)a->m.artW : 1.0f, mv = arg ? ah / (float)a->m.rows : 1.0f;
        }
        for (b = 0; b < BATCH_SLOTS; ++b) {
            const float *v = (const float *)BATCH_VERTS(b);
            if (!BATCH_USED(b)) continue;
            for (i = 0; i < BATCH_COUNT(b); ++i, v += 7) if (!HdpPartOk(&a->m, v[5], v[6], v[5], v[6])) return 0;
        }
        if ((tex = HdpTex(a)) == NULL) return 0;
        for (b = 0; b < BATCH_SLOTS; ++b) {
            float *v = (float *)BATCH_VERTS(b);
            if (!BATCH_USED(b)) continue;
            for (i = 0; i < BATCH_COUNT(b); ++i, v += 7) v[5] = (v[5] + (float)a->m.x0) * mu, v[6] *= mv;  // (the flush turns them into its output anyway)
        }
        HdpSwapIn(&g_hdpFl, &ori, a, tex);
        ((WartSetTex_t)VT(dev, WARTV_SETTEX))(dev, 0, tex);
        HdpFlushArm(1);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        HdpFault("looking at a flush");
        HdpSwapUndo(&g_hdpFl);
        return 0;
    }
    return 1;
}
static void HdpFlushOut(void)
{
    HdpFlushArm(0);
    HdpSwapOut(&g_hdpFl);
}
static void HdpFrameEnd(void)  // FrameEndC
{
    const DWORD now = GetTickCount();
    int i, turned = 0;
    static LONG s_was[HDP_KINDS];
    g_hdpHashes = g_hdpMakes = 0;
    if (!g_hdpN) return;
    for (i = 0; i < HDP_KINDS; ++i) turned |= s_was[i] != g_hdpSel[i], s_was[i] = g_hdpSel[i];
    if (!turned && (g_wartFrame & 31)) return;
    for (i = 0; i < g_hdpN; ++i) {
        HdpPic *a = &g_hdp[i];
        if ((a->state == HDP_READY || a->state == HDP_READ) && HdpGone(a->use, now, HdpKindOn(a->m.kind))) {
            HdpFree(a);
            LogV("hd pictures: %016I64x (%s) given back", a->m.key, a->m.name);
        }
    }
}
static void HdpInstall(void)  // after ApplyMenus43
{
    static const Site kVs = { 0x5652A1, { 0xE8, 0xFA, 0xFB, 0xE9, 0xFF, 0xA1, 0x94, 0x7D, 0x6E, 0x00 }, 10 };  // call 404EA0 / mov eax,[6E7D94]
    HdpGet(0);
    if (!g_spr40Tramp) Log("hd pictures: the menus' hooks are not in ([Window] Menus43): the game's own pictures");
    else if (!SiteOk(&kVs) || !PokeBranch(0x5652A1, 0xE8, hkHdpVs, 5)) Log("hd pictures: 005652A1 is not the stock call: HD sprites are drawn without the smaller levels");
    else g_hdpMip = 1;
}

// ---------------------------------------------------------------- Options > Display > Wide Screen > HD Pictures: the four rows
static DWORD g_hdpIds[2], g_hdpLine[HDP_KINDS][2], g_hdpGreyId, g_hdpOffId;
static int g_hdpIdsMade;
static void HdpIdsMake(void)
{
    static const char *const kLine[HDP_KINDS][2] = {
        { OLW_HDPICTURES_MAPS_VD_HD, OLW_HDPICTURES_MAPS_VD_ORIGINAL }, { OLW_HDPICTURES_MEMOS_VD_HD, OLW_HDPICTURES_MEMOS_VD_ORIGINAL },
        { OLW_HDPICTURES_MENU_BACKGROUNDS_VD_HD, OLW_HDPICTURES_MENU_BACKGROUNDS_VD_ORIGINAL }, { OLW_HDPICTURES_ITEM_PICTURES_VD_HD, OLW_HDPICTURES_ITEM_PICTURES_VD_ORIGINAL } };
    int k, v;
    if (g_hdpIdsMade) return;
    g_hdpIds[0] = (DWORD)Ol4Add(OLW_HDPICTURES_MAPS_V_HD), g_hdpIds[1] = (DWORD)Ol4Add(OLW_HDPICTURES_MAPS_V_ORIGINAL);
    for (k = 0; k < HDP_KINDS; ++k) for (v = 0; v < 2; ++v) g_hdpLine[k][v] = (DWORD)Ol4Add(kLine[k][v]);
    g_hdpGreyId = (DWORD)Ol4Add(OLW_HDPICTURES_GREY), g_hdpOffId = (DWORD)Ol4Add(OLW_NA_SESSION);
    g_hdpIdsMade = 1;
}
static int HdpRowIn(int k)
{
    int v;
    if (HdpWhy(k)) return GreyRowBuzz();
    if ((v = StepValue(HdpGet(k), 2)) >= 0) HdpSet(k, v, 1, "Options");
    return 0;
}
static int HdpRowDesc(int k)
{
    const char *w = HdpWhy(k);
    HdpIdsMake();
    return (int)(!w ? g_hdpLine[k][HdpGet(k)] : g_hdpHave[k] ? g_hdpOffId : g_hdpGreyId);
}
#define HDP_ROWFN(n) \
    static int __cdecl HdpIn##n(BYTE *c, int k) { (void)c; (void)k; return HdpRowIn(n); } \
    static int __cdecl HdpGet##n(void) { return HdpGet(n); } \
    static int __cdecl HdpDesc##n(void) { return HdpRowDesc(n); }
HDP_ROWFN(0) HDP_ROWFN(1) HDP_ROWFN(2) HDP_ROWFN(3)
static const void *const kHdpIn[HDP_KINDS] = { HdpIn0, HdpIn1, HdpIn2, HdpIn3 };
static void HdpFillRow(int k, DWORD *r, int label)  // layout.inc OlSrcNew
{
    static const void *const kGet[HDP_KINDS] = { HdpGet0, HdpGet1, HdpGet2, HdpGet3 }, *const kDesc[HDP_KINDS] = { HdpDesc0, HdpDesc1, HdpDesc2, HdpDesc3 };
    HdpIdsMake();
    FillRow(r, kHdpIn[k], kGet[k], g_hdpIds, 2, label, kDesc[k]);
}
static int HdpLkGrey(int page, int row)  // look.inc LkRowGrey
{
    int k;
    if ((unsigned)page >= LP_MAX || !g_lpTable[page] || (unsigned)row >= (unsigned)g_lpCount[page]) return 0;
    for (k = 0; k < HDP_KINDS; ++k) if (g_lpTable[page][7 * row] == (DWORD)(ULONG_PTR)kHdpIn[k]) return HdpWhy(k) != NULL;
    return 0;
}
static void HdpSnapshot(void) { int k; for (k = 0; k < HDP_KINDS; ++k) InterlockedExchange(&g_hdpSnap[k], HdpGet(k)); }  // ResetPages
static int HdpRowChanged(int k) { return g_snapOn && HdpGet(k) != g_hdpSnap[k]; }                                       // layout.inc OlSrcChanged
static int HdpChanged(void) { return HdpRowChanged(0) || HdpRowChanged(1) || HdpRowChanged(2) || HdpRowChanged(3); }       // PadChanged
static void HdpDiscard(void) { int k; for (k = 0; k < HDP_KINDS; ++k) if (HdpRowChanged(k)) HdpSet(k, g_hdpSnap[k], 1, "Options: No at the exit"); }
// ================================================================ v4.8.0 HDPIC (end)
