// ================================================================ v3.86 U2: the shared HUD / menu style module, the device part
//
// hudstyle_sim.h (unit U1) is the pure part: looks, shapes, text layout, the atlas's texels. This file owns what needs the
// device: the atlas of the chosen style, the font sheet, the bake worker, three small pixel shaders and HstDraw. Contract:
// staging\v386in\scratch_INV_HUD\hudstyle_api.h section 7. Include it after hudbars.inc (HbThemeLookNow) and screenfx.inc
// (FxSave / FxBase / FxRestore, the ps.1.1 token macros); font.inc and custom.inc give the font sheet's place.
//
// A frame of a caller: HstWant (always, also when off), HstCells(dev, &pick) (or HstReady), HstVisionNow, HstLookMake, the
// shapes, HstDraw. Game thread only. The bake worker makes no Direct3D call and touches no game memory.
//
// Textures (managed pool: they survive a Reset; 1024 x 1024 both):
//   atlas  A8R8G8B8, 6 levels, 5.3 MB: the chosen style only, premultiplied (HstAtlasRow)
//   font   A4R4G4B4, 3 levels, 2.6 MB: font 0 of the Menu Font row's .sh4font at half size, else EB Garamond; premultiplied
//          white (HstFontRow, HST_FT_*: the layout is hudstyle_sim.h's)
// One bake at a time, on a thread that lives as long as its bake: it fills strips of 64 rows (two strips, 0.7 MB), the game
// thread copies them into the texture as they come: at most two strips, so one texture, a frame. The thread keeps this dll
// loaded (a module reference), so an unload never pulls the code away under it.
// A style change bakes the new atlas beside the old one, which stays on screen (HstCells). When the address space is low the
// old one's texture is used again, and with none there nothing is made: plain shapes until there is room.
// A new device pointer drops every handle unreleased (FxDeviceCheck's rule). A lost device: nothing drawn, all kept.
// Nobody wants it for 10 s: the textures go. A fault turns the module off for the session (one log line).
// Names: Hst* = the contract, and three more for the callers (HstCells, HstShownStyle, HstDetach); Hsd* / HSDV_* = this file only.
#include "hudstyle_sim.h"

typedef char HstAtlasIs1024[HST_AW == 1024 && HST_FT_W == 1024 ? 1 : -1];
typedef char HstVtxIsSpVtx[sizeof(HstVtx) == sizeof(SpVtx) && offsetof(HstVtx, c) == offsetof(SpVtx, c) && offsetof(HstVtx, u) == offsetof(SpVtx, u) ? 1 : -1];

#ifndef HSDV_TICK  // (the native test drives the clock and the address space)
#define HSDV_TICK() GetTickCount()
#endif
#ifndef HSDV_VA_MB
#define HSDV_VA_MB() ShVaMarginMb()
#endif
#define HSD_OLD 4  // HstReady: an atlas is on, but still the last style's (HstShownStyle); never together with HSD_ATLAS
enum { HSDV_TEXN = 1024, HSDV_ROWS = 64, HSDV_STRIPS = 2, HSDV_LV_ATLAS = 6, HSDV_LV_FONT = 3, HSDV_LV_MAX = 6 };
enum { HSDV_FREE_MS = 10000, HSDV_RETRY_MS = 10000, HSDV_TRIES = 3, HSDV_STALE_MS = 1000, HSDV_VA_MIN_MB = 96, HSDV_PATHS = 8 };

typedef struct { volatile LONG full; BYTE *lv[HSDV_LV_MAX]; } HsdStrip;  // 64 rows of level 0 and their smaller levels
typedef struct {
    int kind;                      // HSD_ATLAS, HSD_FONT; 0 = no bake. Written by the game thread, only while no worker runs
    int style, bpp, levels, npath;
    char key[MAX_PATH], path[HSDV_PATHS][MAX_PATH];
    BYTE *mem;                     // the strips (VirtualAlloc)
    HsdStrip s[HSDV_STRIPS];
    int y, frames;                 // game thread: the next row to upload, the frames that uploaded
    DWORD t0;
    HMODULE self;                  // the worker's reference to this dll
    volatile LONG cancel, done;    // done = the worker's last write
    int good;                      // the worker's results (read after done): 1 good, 0 failed, -1 faulted
    char why[96];
    HstFont m;                     // the font's line, baseline and capitals
    unsigned crc;
} HsdJob;
static HsdJob g_hstJob;
static HANDLE g_hstEvt;            // a strip was emptied, or the bake is cancelled
static int g_hstEnable = 1, g_hstOff;                    // [HUD] StyleModule (hidden); a fault
static struct { int on, style; DWORD at; } g_hstWant[2];  // 0 the HUD, 1 the menu
static DWORD g_hstLast, g_hstLowAt;                      // last wanted; last found the address space low (0 = no)
static int g_hstStyleNow = HSS_GLASS;                    // the style wanted now
static void *g_hstDev, *g_hstTex[2], *g_hstNext;         // the textures in use (0 atlas, 1 font), the one being filled
static int g_hstTexStyle, g_hstNextKind;
static char g_hstTexKey[MAX_PATH];                       // the font in use, or the one that failed last
static struct { int n, logged; DWORD at; } g_hstFail[2];
static LONG g_hstUpFrame = -1;                           // the frame (g_fxFrame) of the last upload, and its time
static DWORD g_hstUpAt;
static HstFont g_hstFont;
static HstFont g_hstFontM;                               // its sheet's line, baseline and capitals
static unsigned g_hstFontCrc;
static const BYTE *g_hstFontSeen;                        // the live font struct last checked
static int g_hstPeakV, g_hstPeakS, g_hstDraws, g_hstLowLogged, g_hstFontLogged, g_hstDrawLogged;
static const char *const kHsdKind[2] = { "atlas", "font sheet" };
static const char *const kHsdStyleName[HSS_N] = { "Stock", "Glass", "Grunge", "Abstract", "Flat" };

static int HsdStyleOf(int style) { return style > HSS_STOCK && style < HSS_N ? style : HSS_GLASS; }

static void HstInstall(void)  // DllMain (Init): the hidden key only
{
    g_hstEnable = g_iniFallback ? 1 : GetPrivateProfileIntA("HUD", "StyleModule", 1, g_iniPath) != 0;
    if (!g_hstEnable) Log("hud style: off ([HUD] StyleModule=0, hidden): the HUD stays stock and the floating menu cannot open");
}

// ---------------------------------------------------------------- the bake (worker thread: no device, no game memory, no log)
static void HsdHalf32(const DWORD *a, const DWORD *b, DWORD *o, int n)  // n texels of the next level from two rows (2 x 2 mean)
{
    int i;
    for (i = 0; i < n; ++i, a += 2, b += 2) {
        const DWORD lo = (a[0] & 0xFF00FF) + (a[1] & 0xFF00FF) + (b[0] & 0xFF00FF) + (b[1] & 0xFF00FF) + 0x020002;
        const DWORD hi = (a[0] >> 8 & 0xFF00FF) + (a[1] >> 8 & 0xFF00FF) + (b[0] >> 8 & 0xFF00FF) + (b[1] >> 8 & 0xFF00FF) + 0x020002;
        o[i] = (lo >> 2 & 0xFF00FF) | (hi >> 2 & 0xFF00FF) << 8;
    }
}
static void HsdHalf16(const WORD *a, const WORD *b, WORD *o, int n)  // the same for the font's 0xAAAA texels (four equal nibbles)
{
    int i;
    for (i = 0; i < n; ++i, a += 2, b += 2) o[i] = (WORD)((((a[0] & 15) + (a[1] & 15) + (b[0] & 15) + (b[1] & 15) + 2) >> 2) * 0x1111);
}
static void HsdFontRow16(const FnFont *f, int y, WORD *o)  // the coverage as premultiplied white, 4 bits a channel
{
    BYTE c[HSDV_TEXN];
    int x;
    HstFontRow(f->pix, y, c);
    for (x = 0; x < HSDV_TEXN; ++x) o[x] = (WORD)((c[x] + 8) / 17 * 0x1111);
}
static int HsdBakeRows(HsdJob *j, const FnFont *font)  // 1 = every row handed over; 0 = cancelled
{
    int y, r, l;
    for (y = 0; y < HSDV_TEXN; y += HSDV_ROWS) {
        HsdStrip *s = &j->s[y / HSDV_ROWS % HSDV_STRIPS];
        while (s->full) {  // the game thread has not taken it yet (no frame is drawn while the game loads)
            if (j->cancel) return 0;
            WaitForSingleObject(g_hstEvt, 200);
        }
        for (r = 0; r < HSDV_ROWS; ++r) {
            BYTE *o = s->lv[0] + r * HSDV_TEXN * j->bpp;
            if (j->cancel) return 0;
            if (font) HsdFontRow16(font, y + r, (WORD *)o);
            else HstAtlasRow(j->style, y + r, (unsigned *)o);
        }
        for (l = 1; l < j->levels; ++l) {
            const int w = HSDV_TEXN >> l, up = (w * 2) * j->bpp;
            for (r = 0; r < HSDV_ROWS >> l; ++r) {
                const BYTE *a = s->lv[l - 1] + 2 * r * up;
                BYTE *o = s->lv[l] + r * w * j->bpp;
                if (font) HsdHalf16((const WORD *)a, (const WORD *)(a + up), (WORD *)o, w);
                else HsdHalf32((const DWORD *)a, (const DWORD *)(a + up), (DWORD *)o, w);
            }
        }
        InterlockedExchange(&s->full, 1);
    }
    return 1;
}
static int HsdBakeFont(HsdJob *j)  // the first good sheet of the list, mapped (3.2 MB of address space for the bake only)
{
    int k, good = 0;
    strcpy_s(j->why, sizeof j->why, "no .sh4font found");
    for (k = 0; k < j->npath && !good && !j->cancel; ++k) {
        HANDLE f = U8CreateFile(j->path[k], GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL), m;
        const unsigned char *v = NULL;
        const char *bad = "wrong file size";
        FnSheet sh;
        if (f == INVALID_HANDLE_VALUE) continue;
        m = GetFileSize(f, NULL) == (DWORD)FN_FILE_BYTES ? CreateFileMappingA(f, NULL, PAGE_READONLY, 0, 0, NULL) : NULL;
        if (m) {
            v = (const unsigned char *)MapViewOfFile(m, FILE_MAP_READ, 0, 0, 0);
            bad = "it could not be read";
        }
        __try {
            if (v && (bad = FnSheetParse(v, FN_FILE_BYTES, &sh)) == NULL) {
                if (!sh.font[0].present) bad = "no font 0";
                else {
                    HstFontMeasure(sh.font[0].pix, &j->m);
                    j->crc = sh.font[0].crc;
                    good = HsdBakeRows(j, &sh.font[0]);
                }
            }
        } __finally {
            if (v) UnmapViewOfFile(v);
            if (m) CloseHandle(m);
            CloseHandle(f);
        }
        if (bad) strcpy_s(j->why, sizeof j->why, bad);
    }
    return good;
}
static DWORD WINAPI HsdWorker(void *arg)
{
    HsdJob *j = (HsdJob *)arg;
    const HMODULE self = j->self;  // (after done the job is the game thread's again)
    __try {
        j->good = j->kind == HSD_FONT ? HsdBakeFont(j) : HsdBakeRows(j, NULL);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        j->good = -1;
    }
    InterlockedExchange(&j->done, 1);
    FreeLibraryAndExitThread(self, 0);
    return 0;
}

// ---------------------------------------------------------------- the bake's start and end (game thread)
static void HsdFailed(int k, const char *why)  // the plain shapes stay; tried again twice, 10 s apart; one line a device
{
    g_hstFail[k].at = HSDV_TICK();
    ++g_hstFail[k].n;
    if (!g_hstFail[k].logged++)
        Log("hud style: the %s could not be made (%s): %s", kHsdKind[k], why, k ? "the plain letters are drawn" : "plain shapes are drawn");
}
static int HsdMayTry(int k, DWORD now) { return !g_hstFail[k].n || (g_hstFail[k].n < HSDV_TRIES && now - g_hstFail[k].at >= HSDV_RETRY_MS); }
static void HsdCancel(void)
{
    if (!g_hstJob.kind || g_hstJob.cancel) return;
    InterlockedExchange(&g_hstJob.cancel, 1);
    SetEvent(g_hstEvt);
}
static void HsdJobEnd(void)  // only after done
{
    if (g_hstJob.mem) VirtualFree(g_hstJob.mem, 0, MEM_RELEASE);
    g_hstJob.mem = NULL;
    g_hstJob.kind = 0;
}
static int HsdJobStart(int kind, int style, const char *key, DWORD now)
{
    HsdJob *j = &g_hstJob;
    const int bpp = kind == HSD_FONT ? 2 : 4, levels = kind == HSD_FONT ? HSDV_LV_FONT : HSDV_LV_ATLAS;
    SIZE_T one = 0, at = 0;
    HANDLE t = NULL;
    int i, l, layer;
    for (l = 0; l < levels; ++l) one += (SIZE_T)(HSDV_TEXN >> l) * (HSDV_ROWS >> l) * bpp;
    memset(j, 0, sizeof *j);
    if (!g_hstEvt) g_hstEvt = CreateEventA(NULL, FALSE, FALSE, NULL);
    j->mem = (BYTE *)VirtualAlloc(NULL, one * HSDV_STRIPS, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (g_hstEvt && j->mem && GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, (LPCSTR)(ULONG_PTR)HsdWorker, &j->self)) {
        for (i = 0; i < HSDV_STRIPS; ++i)
            for (l = 0; l < levels; ++l) j->s[i].lv[l] = j->mem + at, at += (SIZE_T)(HSDV_TEXN >> l) * (HSDV_ROWS >> l) * bpp;
        j->kind = kind, j->style = style, j->bpp = bpp, j->levels = levels, j->t0 = now;
        if (kind == HSD_FONT) {  // the places to look are made here (the custom layers are the game thread's)
            strcpy_s(j->key, sizeof j->key, key);
            if (key[0]) strcpy_s(j->path[j->npath++], MAX_PATH, key);
            for (i = 0; j->npath < HSDV_PATHS && CuFontPath(i, "EBGaramond", j->path[j->npath], MAX_PATH, &layer); ++i)
                if (j->path[j->npath][0]) ++j->npath;
        }
        t = CreateThread(NULL, 256 * 1024, HsdWorker, j, STACK_SIZE_PARAM_IS_A_RESERVATION, NULL)  /* (HstAtlasRow: 30 KB of stack) */;
        if (!t) FreeLibrary(j->self);
    }
    if (!t) {
        HsdJobEnd();
        HsdFailed(kind == HSD_FONT, "no memory or thread for the bake");
        return 0;
    }
    SetThreadPriority(t, THREAD_PRIORITY_BELOW_NORMAL);
    CloseHandle(t);
    return 1;
}
static void HsdRelease(void **tex)
{
    if (*tex && g_hstDev && (void *)DEV == g_hstDev) ((Release_t)VT(*tex, VT_RELEASE))(*tex);  // (else it was the old device's)
    *tex = NULL;
}
static void HsdFreeAll(void)
{
    const int had = (g_hstTex[0] != NULL) + (g_hstTex[1] != NULL);
    HsdCancel();
    HsdRelease(&g_hstTex[0]);
    HsdRelease(&g_hstTex[1]);
    HsdRelease(&g_hstNext);
    g_hstFont.ready = 0;
    g_hstFontSeen = NULL;
    if (had) LogV("hud style: unused for %d s: %d texture(s) released", HSDV_FREE_MS / 1000, had);
}
static const char *HsdFontKey(void) { return g_fnState == 1 ? g_fnSrc : ""; }  // the Font row's sheet; "" = EB Garamond

static void HsdStep(DWORD now)  // HstWant: what is wanted, and the next bake
{
    HsdJob *const j = &g_hstJob;
    int u, want = -1, k;
    for (u = 1; u >= 0; --u)  // both read the same row; should they differ, the HUD's counts
        if (g_hstWant[u].on && now - g_hstWant[u].at < HSDV_STALE_MS) want = g_hstWant[u].style;
    if (want < 0) {
        if ((j->kind || g_hstTex[0] || g_hstTex[1] || g_hstNext) && now - g_hstLast >= HSDV_FREE_MS) HsdFreeAll();
    } else {
        g_hstStyleNow = want;
        if (j->kind == HSD_ATLAS && j->style != want) HsdCancel();
        if (j->kind == HSD_FONT && strcmp(j->key, HsdFontKey())) HsdCancel();
    }
    if (j->kind && j->cancel && j->done) HsdJobEnd();  // (the texture it began is filled again by the next one)
    if (want < 0 || j->kind) return;
    if (strcmp(g_hstTexKey, HsdFontKey()) && g_hstFail[1].n) g_hstFail[1].n = 0;  // another font: tried at once
    k = (!g_hstTex[0] || g_hstTexStyle != want) && HsdMayTry(0, now) ? 0 : (!g_hstTex[1] || strcmp(g_hstTexKey, HsdFontKey())) && HsdMayTry(1, now) ? 1 : -1;
    if (k < 0) {
        HsdRelease(&g_hstNext);  // (a cancelled bake's, when the old style came back)
        return;
    }
    if (g_hstLowAt && now - g_hstLowAt < HSDV_RETRY_MS) return;
    g_hstLowAt = 0;
    if (HSDV_VA_MB() < HSDV_VA_MIN_MB) {
        if (!g_hstLowLogged++)
            Log("hud style: the address space has %d MB left, under %d: %s", HSDV_VA_MB(), HSDV_VA_MIN_MB,
                g_hstTex[k] ? "the old texture is used again" : "plain shapes are drawn until there is room");
        if (g_hstNext && g_hstNextKind != k) HsdRelease(&g_hstNext);
        if (!g_hstNext) g_hstNext = g_hstTex[k], g_hstNextKind = k, g_hstTex[k] = NULL;
        if (k) g_hstFont.ready = 0;
        if (!g_hstNext) {
            g_hstLowAt = now ? now : 1;
            return;
        }
    }
    HsdJobStart(k ? HSD_FONT : HSD_ATLAS, want, HsdFontKey(), now);
}
static void HsdFault(const char *where, DWORD code)
{
    g_hstOff = 1;
    HsdCancel();
    Log("hud style: fault %08lX while %s: the module is off for this session", code, where);
}
static void HstWant(int user, int on, int style)
{
    const DWORD now = HSDV_TICK();
    const int u = user == HSU_MENU;
    if (g_hstOff || !g_hstEnable) {
        if (g_hstJob.kind && g_hstJob.done) HsdJobEnd();
        return;
    }
    g_hstWant[u].on = on != 0, g_hstWant[u].style = HsdStyleOf(style), g_hstWant[u].at = now;
    if (on) g_hstLast = now;
    __try {
        HsdStep(now);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        HsdFault("starting a bake", GetExceptionCode());
    }
}

// ---------------------------------------------------------------- the textures (game thread, HstReady)
static int HsdLost(void *dev) { return ((HRESULT(STDMETHODCALLTYPE *)(void *))VT(dev, 3))(dev) != 0; }  // TestCooperativeLevel
static DWORD g_hstPs[3];
static BYTE g_hstPsBad[3];
static int g_hstPsLogged;
static void HsdDevice(void *dev)
{
    if (dev == g_hstDev) return;
    if (g_hstDev) {  // the handles went with the old device (not released)
        LogV("hud style: a new device (%p, was %p): the textures and shaders are made again", dev, g_hstDev);
        if (g_hstJob.y > 0) HsdCancel();  // (its first rows are in the old device's texture)
    }
    g_hstDev = dev;
    g_hstTex[0] = g_hstTex[1] = g_hstNext = NULL;
    g_hstFont.ready = 0, g_hstFontSeen = NULL;
    memset(g_hstPs, 0, sizeof g_hstPs);
    memset(g_hstPsBad, 0, sizeof g_hstPsBad);
    memset(g_hstFail, 0, sizeof g_hstFail);
    g_hstPsLogged = 0;
}
static const char *HsdUpload(void *dev, HsdJob *j, HsdStrip *s)  // one strip into the texture being filled; NULL = good
{
    const int k = j->kind == HSD_FONT;
    int l, r;
    if (g_hstNext && g_hstNextKind != k) HsdRelease(&g_hstNext);
    if (!g_hstNext) {
        if (FAILED(((SpCreateTex_t)VT(dev, SPV_CREATETEX))(dev, HSDV_TEXN, HSDV_TEXN, j->levels, 0, k ? 26 /*A4R4G4B4*/ : 21 /*A8R8G8B8*/,
                                                            1 /*MANAGED*/, &g_hstNext)) || !g_hstNext) {
            g_hstNext = NULL;
            return "CreateTexture failed";
        }
        g_hstNextKind = k;
    }
    for (l = 0; l < j->levels; ++l) {
        const int rows = HSDV_ROWS >> l, bytes = (HSDV_TEXN >> l) * j->bpp;
        struct { int pitch; BYTE *bits; } lr = { 0, NULL };
        RECT rc;
        rc.left = 0, rc.right = HSDV_TEXN >> l, rc.top = j->y >> l, rc.bottom = rc.top + rows;
        if (FAILED(((SpLock_t)VT(g_hstNext, 16))(g_hstNext, (UINT)l, &lr, &rc, 0))) return "LockRect failed";
        if (lr.bits && lr.pitch >= bytes)
            for (r = 0; r < rows; ++r) memcpy(lr.bits + r * lr.pitch, s->lv[l] + r * bytes, bytes);
        ((SpUnlock_t)VT(g_hstNext, 17))(g_hstNext, (UINT)l);
        if (!lr.bits || lr.pitch < bytes) return "LockRect gave no rows";
    }
    return NULL;
}
static void HsdPump(void *dev)  // the strips that are ready (one texture a frame), then the finished texture takes over
{
    HsdJob *const j = &g_hstJob;
    const LONG done = j->done;  // read first: every strip the worker will ever fill is then full
    const int k = j->kind == HSD_FONT;
    const char *why = NULL;
    int n = 0;
    if (!j->kind || j->cancel) return;
    if (g_hstUpFrame == g_fxFrame && HSDV_TICK() - g_hstUpAt < 100) return;  // (the time: should the frame counter ever stand still)
    while (n < HSDV_STRIPS && j->y < HSDV_TEXN && !why) {
        HsdStrip *s = &j->s[j->y / HSDV_ROWS % HSDV_STRIPS];
        if (!s->full) break;
        why = HsdUpload(dev, j, s);
        if (why) break;
        j->y += HSDV_ROWS;
        InterlockedExchange(&s->full, 0);
        SetEvent(g_hstEvt);
        ++n;
    }
    if (n || why) g_hstUpFrame = g_fxFrame, g_hstUpAt = HSDV_TICK(), ++j->frames;
    if (!why && done && j->y < HSDV_TEXN && !j->s[j->y / HSDV_ROWS % HSDV_STRIPS].full) why = j->good < 0 ? "the bake faulted" : j->why;
    if (why) {
        HsdFailed(k, why);
        if (k) strcpy_s(g_hstTexKey, sizeof g_hstTexKey, j->key);
        HsdRelease(&g_hstNext);
        HsdCancel();
        return;
    }
    if (j->y < HSDV_TEXN || !done) return;
    HsdRelease(&g_hstTex[k]);
    g_hstTex[k] = g_hstNext, g_hstNext = NULL;
    g_hstFail[k].n = 0;
    if (k) {
        strcpy_s(g_hstTexKey, sizeof g_hstTexKey, j->key);
        g_hstFontM = j->m, g_hstFontCrc = j->crc;
        g_hstFont.ready = 0, g_hstFontSeen = NULL, g_hstFontLogged = 0;
    } else g_hstTexStyle = j->style;
    LogV("hud style: the %s%s%s is ready (%lu ms, %d frames of upload)", kHsdKind[k], k ? "" : ", style ",
         k ? "" : kHsdStyleName[j->style],
         HSDV_TICK() - j->t0, j->frames);
    HsdJobEnd();
}
static void HsdFontCheck(void)  // the letters' widths and kerning come from the game's own font 0, when the sheet was made for it
{
    const BYTE *font = *(const BYTE *const volatile *)(ULONG_PTR)FN_VA_FONT;
    if (!g_hstTex[1] || font == g_hstFontSeen) return;
    g_hstFontSeen = font;
    g_hstFont.ready = font && FnStockCrc(0, font) == g_hstFontCrc;  // v4.2.0 CYR: the font's own bytes, also while Cyrillic letters are on
    if (g_hstFont.ready) {
        FnStockMetrics(0, font, g_hstFont.width, g_hstFont.kern);  // v4.2.0 CYR: was two memcpy of the live bytes
        g_hstFont.lineH = g_hstFontM.lineH, g_hstFont.base = g_hstFontM.base, g_hstFont.cap = g_hstFontM.cap;
    } else if (font && !g_hstFontLogged++) Log("hud style: the game's font is not the one the sheet was made for: the plain letters are drawn");
}
static int HstReady(void *dev)
{
    int bits = 0;
    if (g_hstOff || !g_hstEnable || !dev) return 0;
    __try {
        HsdDevice(dev);
        if (g_hstJob.kind && !HsdLost(dev)) HsdPump(dev);
        HsdFontCheck();
        if (g_hstTex[0]) bits |= g_hstTexStyle == g_hstStyleNow ? HSD_ATLAS : HSD_OLD;
        if (g_hstTex[1] && g_hstFont.ready) bits |= HSD_FONT;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        HsdFault("uploading", GetExceptionCode());
        return 0;
    }
    return bits;
}
static int HstShownStyle(void) { return g_hstOff || !g_hstTex[0] ? 0 : g_hstTexStyle; }  // the atlas's on screen; 0 = none
// HstReady for a caller, before HstLookMake: look.cells. While a new style is baked the pick keeps the one on screen.
static int HstCells(void *dev, HstPick *p)
{
    if (!(HstReady(dev) & (HSD_ATLAS | HSD_OLD))) return 0;
    p->style = g_hstTexStyle;
    return 1;
}
static const HstFont *HstFontNow(void) { return &g_hstFont; }
static int HstVisionNow(float *fsK)
{
    if (fsK) *fsK = kPvFsK[PvFsNow()];
    return HbThemeLookNow();
}

// ---------------------------------------------------------------- drawing
// The blend is ONE / INVSRCALPHA on premultiplied colours (alpha 0 = additive light). Atlas and font are premultiplied; a
// game texture is not, so its shader multiplies its alpha in.
#define HSDV_V0   0x90E40000u  // v0, the vertex colour
#define HSDV_T0A  0xB0FF0000u  // t0.a replicated
#define HSDV_RGB(n) (0x80070000u | (n))
#define HSDV_A(n)   (0x80080000u | (n))
enum { HSDM_NONE, HSDM_PLAIN, HSDM_TEX, HSDM_GREY, HSDM_USER, HSDM_USERGREY };
static const DWORD kHsdPsGrey[] = { PS_VER, PS_TEX(0),
    I_DP3, D_R(0), S_T(0), S_C(0),              // luma
    I_MUL, HSDV_RGB(0), S_R(0), HSDV_V0,          // x the vertex colour
    I_MUL, HSDV_A(0), S_T(0), HSDV_V0, PS_END };
static const DWORD kHsdPsUser[] = { PS_VER, PS_TEX(0),
    I_MUL, D_R(0), S_T(0), HSDV_V0,
    I_MUL, HSDV_RGB(0), S_R(0), HSDV_T0A, PS_END };  // straight alpha -> premultiplied
static const DWORD kHsdPsUserGrey[] = { PS_VER, PS_TEX(0),
    I_DP3, D_R(1), S_T(0), S_C(0),
    I_MUL, HSDV_RGB(1), S_R(1), HSDV_T0A,
    I_MUL, HSDV_RGB(0), S_R(1), HSDV_V0,
    I_MUL, HSDV_A(0), S_T(0), HSDV_V0, PS_END };
static DWORD HsdShader(void *dev, int i)  // 0 = failed: the caller falls back to the fixed stage
{
    static const DWORD *const kCode[3] = { kHsdPsGrey, kHsdPsUser, kHsdPsUserGrey };
    HRESULT hr;
    if (g_hstPs[i] || g_hstPsBad[i]) return g_hstPs[i];
    hr = ((FxCreatePs_t)VT(dev, FXV_CREATEPS))(dev, kCode[i], &g_hstPs[i]);
    if (FAILED(hr) || !g_hstPs[i]) {
        g_hstPs[i] = 0, g_hstPsBad[i] = 1;
        if (!g_hstPsLogged++) Log("hud style: CreatePixelShader failed (hr %08lX): plain one-coloured shapes under the filters", (unsigned long)hr);
    }
    return g_hstPs[i];
}
// The states we set that FxSave does not keep. One that cannot be read is left alone (not set either).
static const DWORD kHsdRs[][2] = { { 8 /*FILLMODE*/, 3 /*SOLID*/ }, { 9 /*SHADEMODE*/, 2 /*GOURAUD*/ } };
static const DWORD kHsdTss[][2] = { { 19 /*MIPMAPLODBIAS*/, 0 }, { 20 /*MAXMIPLEVEL*/, 0 }, { 28 /*RESULTARG*/, 1 /*CURRENT*/ } };
typedef struct { int have; DWORD rs[2], tss[3]; float c0[4]; } HsdExtra;
static int HsdExtraSet(void *dev, HsdExtra *x)  // 0 = the shader constant could not be read: nothing changed, nothing drawn
{
    static const float kLuma[4] = { 0.299f, 0.587f, 0.114f, 0.0f };
    int i;
    x->have = 0;
    if (FAILED(((FxPsc_t)VT(dev, FXV_GETPSC))(dev, 0, x->c0, 1))) return 0;
    x->have = 32;
    ((FxPsc_t)VT(dev, FXV_SETPSC))(dev, 0, (void *)kLuma, 1);
    for (i = 0; i < 2; ++i)
        if (SUCCEEDED(((SpGetRS_t)VT(dev, SPV_GETRS))(dev, kHsdRs[i][0], &x->rs[i]))) {
            x->have |= 1 << i;
            ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, kHsdRs[i][0], kHsdRs[i][1]);
        }
    for (i = 0; i < 3; ++i)
        if (SUCCEEDED(((SpGetTSS_t)VT(dev, SPV_GETTSS))(dev, 0, kHsdTss[i][0], &x->tss[i]))) {
            x->have |= 4 << i;
            ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, kHsdTss[i][0], kHsdTss[i][1]);
        }
    return 1;
}
static void HsdExtraBack(void *dev, HsdExtra *x)
{
    int i;
    for (i = 0; i < 2; ++i)
        if (x->have & 1 << i) ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, kHsdRs[i][0], x->rs[i]);
    for (i = 0; i < 3; ++i)
        if (x->have & 4 << i) ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, kHsdTss[i][0], x->tss[i]);
    if (x->have & 32) ((FxPsc_t)VT(dev, FXV_SETPSC))(dev, 0, x->c0, 1);
    x->have = 0;
}
static void HsdMode(void *dev, int mode)
{
    DWORD ps = 0, op = 4 /*MODULATE*/, arg = 2 /*TEXTURE*/, src = 2 /*ONE*/;
    if (mode == HSDM_PLAIN) op = 3 /*SELECTARG2 = the vertex colour*/;
    if (mode >= HSDM_GREY && !(ps = HsdShader(dev, mode - HSDM_GREY))) {  // no shader: the shape in the vertex colour, or the
        if (mode == HSDM_USER) src = 5 /*SRCALPHA*/;                    // game texture with the usual blend
        else arg = 2 | 0x20 /*ALPHAREPLICATE*/;
    }
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, ps);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, op);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, arg);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, op);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 19 /*SRCBLEND*/, src);
}
static int HsdKeepPlain(HstVtx *v, int n)  // without its texture only the plain shapes of a segment are drawn (one white texel)
{
    int i, m = 0;
    for (i = 0; i + 2 < n; i += 3)
        if (v[i].u == v[i + 1].u && v[i].u == v[i + 2].u && v[i].v == v[i + 1].v && v[i].v == v[i + 2].v) {
            if (m != i) memmove(&v[m], &v[i], 3 * sizeof *v);
            m += 3;
        }
    return m;
}
static int HsdSegs(void *dev, HstBatch *b, const HstLook *l)  // our states (from FxBase's) and the draws; 1 = all drawn
{
    const int atlas = g_hstTex[0] && !(l && l->cells && HsdStyleOf(l->style) != g_hstTexStyle);  // (cells of another style: none)
    int i, ok = 1, mode = HSDM_NONE;
    FxBase(dev);  // no z, fog, alpha test, stencil, culling; stage 0 clamped and linear, the others off
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 27 /*ALPHABLENDENABLE*/, 1);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 20 /*DESTBLEND*/, 6 /*INVSRCALPHA*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 18 /*MIPFILTER*/, 2 /*LINEAR*/);
    for (i = 0; i < b->nseg && i < HST_SEG_MAX; ++i) {
        const HstSeg *g = &b->seg[i];
        const int end = i + 1 < b->nseg ? b->seg[i + 1].first : b->n;
        int n = end - g->first, m;
        void *tex = g->tex == HST_USER ? g->user : g->tex == HST_FONT ? (g_hstFont.ready ? g_hstTex[1] : NULL) : atlas ? g_hstTex[0] : NULL;
        if (g->first < 0 || end > b->n || n < 3 || (g->tex == HST_USER && !tex)) continue;
        n -= n % 3;
        if (!tex && (n = HsdKeepPlain(&b->v[g->first], n)) == 0) continue;
        m = !tex ? HSDM_PLAIN : g->tex == HST_USER ? (g->grey ? HSDM_USERGREY : HSDM_USER)
            : g->tex == HST_ATLAS && (g->grey || (l && l->grey)) ? HSDM_GREY : HSDM_TEX;
        if (m != mode) HsdMode(dev, mode = m);
        ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, tex);
        if (FAILED(((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, (UINT)(n / 3), &b->v[g->first], sizeof(HstVtx)))) ok = 0;
    }
    return ok;
}
static int HsdDrawX(void *dev, HstBatch *b, const HstLook *l, int inside)
{
    FxSaved sv;
    HsdExtra x;
    volatile int saved = 0, ok = 0;
    x.have = 0;
    if (!b) return 0;
    if (g_hstOff || !g_hstEnable || !dev || !b->v) goto out;
    if (b->n > g_hstPeakV) g_hstPeakV = b->n;
    if (b->nseg > g_hstPeakS) g_hstPeakS = b->nseg;
    if (++g_hstDraws == 3600) LogV("hud style: the largest batch so far: %d vertices, %d segments", g_hstPeakV, g_hstPeakS);
    __try {
        HsdDevice(dev);
        if (HsdLost(dev)) ok = 0;
        else if (b->n < 3) ok = 1;  // nothing to draw (all faded out)
        else if (inside || FxSave(dev, &sv, 0)) {
            saved = 1;
            if (HsdExtraSet(dev, &x)) ok = HsdSegs(dev, b, l);
            HsdExtraBack(dev, &x);
            if (inside) {  // left as FxBase sets it, without a shader or texture; the caller's FxRestore does the rest
                FxBase(dev);
                ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
                ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, NULL);
            } else FxRestore(dev, &sv);
            saved = 0;
            if (!ok && !g_hstDrawLogged++) Log("hud style: a draw or a state query failed (logged once)");
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ok = 0;
        HsdFault("drawing", GetExceptionCode());
        __try {
            if (saved) HsdExtraBack(dev, &x);
            if (saved && !inside) FxRestore(dev, &sv);
        } __except (EXCEPTION_EXECUTE_HANDLER) { }
    }
out:
    b->n = 0, b->nseg = 0;
    return ok;
}
// Everything is put back as it was: also inside another FxSave .. FxRestore. The caller checks FxOnBackBuffer.
static int HstDraw(void *dev, HstBatch *b, const HstLook *l) { return HsdDrawX(dev, b, l, 0); }
// Cheaper, for a caller between its own FxSave and FxRestore: afterwards the states are FxBase's (set yours again).
static int HstDrawIn(void *dev, HstBatch *b, const HstLook *l) { return HsdDrawX(dev, b, l, 1); }

// DllMain, DLL_PROCESS_DETACH. At process exit the other threads are gone and nothing is touched. At an unload no bake runs
// (it holds a reference to this dll); the textures stay with their device.
static void HstDetach(int processExit)
{
    g_hstOff = 1;
    if (processExit) return;
    if (g_hstJob.kind && g_hstJob.done) HsdJobEnd();
    if (g_hstEvt && !g_hstJob.kind) CloseHandle(g_hstEvt), g_hstEvt = NULL;
}
