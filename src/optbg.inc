// ================================================================ v3.103.0 OPTBG: the Options background "Somebody outside"
// The user (2026-12-28): "Come up with a replacement Silent Hill 4 themed 4k options menu. It can be Room 302's door with the chains on it in the
// background, but not wavy like the current one." and "Only the new picture": no row, no ini key. Plan and tests: staging/v3102in/NOTES_OPTBG.md.
//
// The game draws the background of every Options page with 0x524010 (OptionsMenuRoot, the call at 0x526A53): two layers of one picture on a grid of
// triangles between two point tables (0x552FA0, the flush returns to 0x553286), and that is the wave. Here each such flush becomes one still
// rectangle over the whole screen with the layer's own alpha. No byte of the game is patched for it: the flush is Menus43's hook, and the page's
// call is screenfx.inc's (hkFxPageFrame), which says when it is the Options' own page that draws. Button Config (0x518740 through 0x5240A0) shows the
// same picture without that call: it is known by the picture alone and gets ours too, or it would be the one wavy page left. The title (0x5240E0,
// another picture; its difficulty list too) stays as it is. A page that shows something else in place of the background (the previews) never comes here.
// The picture: SH4Refined\data\widescreen\options_door.dds, read on a worker thread at the first page drawn; black until it is there, then it comes up
// in a quarter of a second (the page itself fades in from black meanwhile). Held while the Options are open, released a second after the last page
// and before a device reset. No file, a bad one, a device that cannot take it: the game's own picture as before, one log line.
// A picture of the user's own for this key (custom\) goes before ours.
// v4.8.0 HDPIC: the row HD Pictures > Menu Backgrounds on Original: the game's own wavy picture, and ours is given back.
#include "optbg_sim.h"
enum { OBG_NONE, OBG_READING, OBG_READ, OBG_READY, OBG_BAD };
#define OBG_FILE "options_door.dds"
#define OBG_KEEP_MS 1000u
static struct {
    volatile LONG state;       // the reader thread's last write is READ or BAD; everything else is the game thread's
    char path[MAX_PATH], why[160], said[160];  // said: the reason already in the log
    BYTE *buf;                 // the columns read
    ObgFile f;
    ObgCut c;
    int sw, sh;                // the screen they were cut for
    unsigned maxW, maxH;
    void *tex, *dev;
    DWORD seen, asked, since;  // the last page drawn; the read; the first frame with the picture
    int saidW, saidH;          // the screen size the "ready" line was last written for
    int opaque, dead;          // this page's first layer covered everything (1 Button Config, 2 an Options page); a fault: off for this start
} g_obg;
static struct { const void *hdr, *l0; DWORD n; unsigned fp; TpKey key; } g_obgMemo;
static volatile LONG g_obgLogQ, g_obgReadyQ;
typedef HRESULT(STDMETHODCALLTYPE *ObgCaps_t)(void *, void *);  // IDirect3DDevice8::GetDeviceCaps 7

static DWORD WINAPI ObgReadThread(LPVOID p)
{
    unsigned char hdr[128];
    LARGE_INTEGER fs, at;
    DWORD got = 0;
    BYTE *buf = NULL;
    const char *why = NULL;
    unsigned r, row = 0, rows = 0;
    HANDLE f = U8CreateFile(g_obg.path, GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL);
    (void)p;
    if (f == INVALID_HANDLE_VALUE) why = "it cannot be opened";
    else if (!GetFileSizeEx(f, &fs)) why = "its size cannot be read";
    else if (fs.QuadPart < 128 || !ReadFile(f, hdr, 128, &got, NULL) || got != 128) why = "it is not a DDS picture";
    else if ((why = ObgHeader(hdr, (unsigned long long)fs.QuadPart, &g_obg.f)) == NULL &&
             (why = ObgCutOf(&g_obg.f, g_obg.sw, g_obg.sh, g_obg.maxW, g_obg.maxH, &g_obg.c)) == NULL) {
        row = g_obg.c.w / 4 * 8, rows = g_obg.c.h / 4;
        if (!(buf = (BYTE *)VirtualAlloc(NULL, ObgBytes(&g_obg.c), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE))) why = "no memory for it";
        for (r = 0; r < rows && !why; ++r) {
            at.QuadPart = (LONGLONG)g_obg.f.off[g_obg.c.level] + (LONGLONG)r * (g_obg.f.lw[g_obg.c.level] / 4 * 8) + g_obg.c.x / 4 * 8;
            if (!SetFilePointerEx(f, at, NULL, FILE_BEGIN) || !ReadFile(f, buf + r * row, row, &got, NULL) || got != row) why = "it cannot be read to its end";
        }
    }
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    if (why) {
        if (buf) VirtualFree(buf, 0, MEM_RELEASE);
        buf = NULL;
        strcpy_s(g_obg.why, sizeof g_obg.why, why);
    }
    g_obg.buf = buf;
    InterlockedExchange(&g_obg.state, why ? OBG_BAD : OBG_READ);
    return 0;
}

static void ObgRelease(void)  // game thread, no read running: the texture and the bytes go; the next page drawn reads again
{
    if (g_obg.tex) {
        __try {  // (an older device's objects may be gone already: as WartReleaseOld)
            ((Release_t)VT(g_obg.tex, VT_RELEASE))(g_obg.tex);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    if (g_obg.buf) VirtualFree(g_obg.buf, 0, MEM_RELEASE);
    g_obg.tex = g_obg.dev = NULL, g_obg.buf = NULL, g_obg.since = 0;
    InterlockedExchange(&g_obg.state, OBG_NONE);
}
static void ObgBad(const char *why)  // the game's own picture until the Options are opened again
{
    ObgRelease();
    if (why != g_obg.why) strcpy_s(g_obg.why, sizeof g_obg.why, why);
    InterlockedExchange(&g_obg.state, OBG_BAD);
}
static void ObgSay(void)  // once for a reason
{
    if (!strcmp(g_obg.said, g_obg.why)) return;
    strcpy_s(g_obg.said, sizeof g_obg.said, g_obg.why);
    if (LogQuota(&g_obgLogQ, 12)) Log("options background: %s is not used: %s: the game's own picture", g_obg.path, g_obg.why);
}

static void ObgAsk(void *dev)  // NONE -> READING (or BAD)
{
    DWORD caps[128];           // D3DCAPS8 (212 bytes): TextureCaps +60, MaxTextureWidth +88, MaxTextureHeight +92
    HANDLE th;
    memset(caps, 0, sizeof caps);
    if (OwnFindShipFile(OWNP_WIDE, OBG_FILE, g_obg.path, sizeof g_obg.path) < 0) {
        if (!g_obg.path[0]) strcpy_s(g_obg.path, sizeof g_obg.path, OBG_FILE);
        ObgBad("the file is missing");
        return;
    }
    if (FAILED(((ObgCaps_t)VT(dev, 7))(dev, caps)) || !caps[22] || !caps[23]) {
        ObgBad("the device does not say how large a texture may be");
        return;
    }
    if ((caps[15] & 0x102) == 2) {  // POW2 without NONPOW2CONDITIONAL
        ObgBad("the device takes only textures whose sides are powers of two");
        return;
    }
    g_obg.maxW = caps[22], g_obg.maxH = caps[23];
    g_obg.sw = *(volatile int *)0x5D524C, g_obg.sh = *(volatile int *)0x5D5250;
    g_obg.asked = GetTickCount();
    InterlockedExchange(&g_obg.state, OBG_READING);
    if ((th = CreateThread(NULL, 0, ObgReadThread, NULL, 0, NULL)) != NULL) CloseHandle(th);
    else ObgBad("no thread to read it");
}
static void ObgMake(void *dev)  // READ -> READY (or BAD)
{
    struct { int pitch; BYTE *bits; } lr;
    const unsigned row = g_obg.c.w / 4 * 8, rows = g_obg.c.h / 4;
    char b[96];
    void *tex = NULL;
    unsigned r;
    HRESULT hr = ((WartCreateTex_t)VT(dev, WARTV_CREATETEX))(dev, g_obg.c.w, g_obg.c.h, 1, 0, TP_FMT_DXT1, 1 /* MANAGED */, &tex);
    if (FAILED(hr) || !tex || FAILED(((WartLock_t)VT(tex, 16))(tex, 0, (int *)&lr, NULL, 0)) || !lr.bits) {
        if (tex) ((Release_t)VT(tex, VT_RELEASE))(tex);
        sprintf_s(b, sizeof b, "the device made no %ux%u DXT1 texture (%08lX)", g_obg.c.w, g_obg.c.h, (DWORD)hr);
        ObgBad(b);
        return;
    }
    for (r = 0; r < rows; ++r) memcpy(lr.bits + (size_t)r * lr.pitch, g_obg.buf + (size_t)r * row, row);
    ((WartUnlock_t)VT(tex, 17))(tex, 0);
    VirtualFree(g_obg.buf, 0, MEM_RELEASE);
    g_obg.buf = NULL, g_obg.tex = tex, g_obg.dev = dev, g_obg.since = GetTickCount();
    InterlockedExchange(&g_obg.state, OBG_READY);
    if ((g_obg.saidW != g_obg.sw || g_obg.saidH != g_obg.sh) && LogQuota(&g_obgReadyQ, 12))
        g_obg.saidW = g_obg.sw, g_obg.saidH = g_obg.sh,
        Log("options background: %s (%ux%u): for %dx%d columns %u to %u of its %ux%u size, %.1f MB, ready after %lu ms", g_obg.path, g_obg.f.w, g_obg.f.h,
            g_obg.sw, g_obg.sh, g_obg.c.x, g_obg.c.x + g_obg.c.w, g_obg.f.lw[g_obg.c.level], g_obg.c.h, ObgBytes(&g_obg.c) / 1048576.0, GetTickCount() - g_obg.asked);
}

static int ObgIsOptions(const MwFlushArgs *fa, void *dev)  // the picture in the batch is the Options' (its bytes; hashed once)
{
    WartOrig o;
    char why[160];
    void *bound = NULL;
    unsigned fp;
    if (FAILED(((WartGetTex_t)VT(dev, WARTV_GETTEX))(dev, 0, &bound))) bound = NULL;
    else if (bound) ((Release_t)VT(bound, VT_RELEASE))(bound);  // (only compared)
    if (!WartOrigOf((const BYTE *)fa->tex, NULL, -1, bound, &o, why, sizeof why)) return 0;
    fp = WartFingerprint(o.l0, o.n);
    if (g_obgMemo.hdr != o.hdr || g_obgMemo.l0 != o.l0 || g_obgMemo.n != o.n || g_obgMemo.fp != fp)
        g_obgMemo.hdr = o.hdr, g_obgMemo.l0 = o.l0, g_obgMemo.n = o.n, g_obgMemo.fp = fp, g_obgMemo.key = TpKeyOf(o.l0, o.n);
    return g_obgMemo.key == OBG_KEY;
}
// Flush, before everything else that changes the grid's batch. 1 = drawn (the flush is over), 0 = go on as without us.
static int ObgFlush(DWORD site, const MwFlushArgs *fa)
{
    void *dev = DEV;
    FxSaved sv;
    volatile int saved = 0;
    DWORD layer = 0, c;
    int b, used = 0;
    if (site != MW_SITE_GRID || g_obg.dead || !dev || !fa->tex || !HdpKindOn(HDP_MENUS)) return 0;  // v4.8.0 HDPIC
    if (g_obgPage && g_obg.opaque == 2) return 1;  // the second layer, over the same picture
    __try {
        if (!FxOnBackBuffer(dev) || !ObgIsOptions(fa, dev) || CuHasKey(CU_KIND_WIDE, OBG_KEY) || CuHasKey(CU_KIND_TEX, OBG_KEY)) return 0;
        if (!g_obgPage && g_obg.opaque == 1) return 1;  // Button Config's second layer
        g_obg.seen = GetTickCount();
        for (b = 0; b < BATCH_SLOTS && !used; ++b)
            if (BATCH_USED(b) && BATCH_COUNT(b)) used = 1, layer = *(const DWORD *)(BATCH_VERTS(b) + 4);
        if (!used) return 0;
        if (g_obg.state == OBG_READY && (g_obg.dev != dev || g_obg.sw != *(volatile int *)0x5D524C || g_obg.sh != *(volatile int *)0x5D5250)) ObgRelease();
        if (g_obg.state == OBG_READ && (g_obg.sw != *(volatile int *)0x5D524C || g_obg.sh != *(volatile int *)0x5D5250)) ObgRelease();
        if (g_obg.state == OBG_NONE) ObgAsk(dev);
        if (g_obg.state == OBG_READ) ObgMake(dev);
        if (g_obg.state == OBG_BAD) {
            ObgSay();
            return 0;
        }
        c = ObgDiffuse(layer, g_obg.state == OBG_READY ? (float)(GetTickCount() - g_obg.since) / OBG_FADE_MS : 0.0f);
        if (!FxSave(dev, &sv, 0)) return 0;
        saved = 1;
        FxBase(dev);  // (stage 0: the picture times the diffuse; one linear sample, clamped)
        ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
        ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);
        if (c < 0xFF000000u) {  // a layer that is fading: over what is there, as the game blends it
            ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 27 /*ALPHABLENDENABLE*/, 1);
            ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 19 /*SRCBLEND*/, 5 /*SRCALPHA*/);
            ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 20 /*DESTBLEND*/, 6 /*INVSRCALPHA*/);
        }
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 0 /*DIFFUSE*/);
        FxSampler(dev, g_obg.state == OBG_READY ? g_obg.tex : NULL, 0, 0);
        FxRect(dev, c, 0, 0, FxW(), FxH(), g_obg.c.u0, g_obg.c.v0, g_obg.c.u1, g_obg.c.v1);
        saved = 0;
        FxRestore(dev, &sv);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_obg.dead = 1;
        LogAnomaly("options background", "drawing it faulted: the game's own picture for the rest of this start");
        if (saved) {
            __try { FxRestore(dev, &sv); } __except (EXCEPTION_EXECUTE_HANDLER) { }
        }
        return 0;
    }
    g_obg.opaque = c >= 0xFF000000u ? 1 + g_obgPage : 0;
    g_mwBlackFrame = g_wartFrame;  // the 4:3 clip for the rest of the frame: a page that slides away is cut at the 4:3 box, as beside Wide Art
    return 1;
}
static void __cdecl ObgPage(void)  // hkFxPageFrame, before the page's background (a preview's page too: the picture stays for the way back)
{
    g_obg.seen = GetTickCount();
    g_obg.opaque = 0;
}
static void ObgFrameEnd(void)  // FrameEndC
{
    g_obg.opaque = 0;
    if (g_obg.state != OBG_NONE && g_obg.state != OBG_READING && (GetTickCount() - g_obg.seen > OBG_KEEP_MS || !HdpKindOn(HDP_MENUS))) ObgRelease();  // v4.8.0 HDPIC
}
static void ObgBeforeReset(void)  // dof.inc DofBeforeReset (MANAGED would live through it; the size may be another one after it)
{
    if (g_obg.state != OBG_NONE && g_obg.state != OBG_READING) ObgRelease();
}
// ================================================================ v3.103.0 OPTBG (end)
