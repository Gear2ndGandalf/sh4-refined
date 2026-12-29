// ================================================================ v3.106.0 CHP: the pictures of the Chances pages (an item, an enemy)
// The page's draw code (hkFxPageFrame's place: over the page's window, under its text) calls, every frame it wants one:
//   ChpPicItem(item, x, y, w, h, alpha)    item = the game's item number (kWtItems[].item; 0x80 .. 0x84 Eileen's weapons)
//   ChpPicEnemy(key, x, y, w, h, alpha)    key = index in kWtEnemies
// x, y, w, h: page units (512 x 448); the picture is square and stands in the middle of that box, never stretched. 0 = not there (asked for: a frame or
// three; or it cannot be had: one line in the log), 1 = there (drawn, with the page's own fade). ChpPicEnd() when the page is left: everything goes.
// Why not the game's own loader for the items: data\item_l.bin is only in the file lists of Room 302 (stagefile_stage01*.c); anywhere else 0x573470
// would put its 1.8 MB into the game's arena in the middle of a room, or on the title, and nothing takes it out before the next stage. So the 48 KB
// round the one cell are read here, the same in all three places, on a worker thread. notes: staging\v3106in\chances\NOTES_C.md.
// Textures: MANAGED, one a picture (item 128 x 128, enemy 256 or 512), at most CHP_PICS; given back a second after the last draw should ChpPicEnd be missed,
// and before a device reset. Nothing runs while no such page is open but one test of g_chp.live a frame.
#ifndef CHPICS_INC
#define CHPICS_INC  // (chpwin.inc: the real functions are here)
#include "chpics_sim.h"
enum { CHP_NONE, CHP_READING, CHP_READ, CHP_READY, CHP_BAD };
enum { CHP_ITEM, CHP_ENEMY };
#define CHP_PICS 6
#define CHP_KEEP_MS 1000u
#define CHP_DAT "data\\enemy_pics.dat"
#ifndef CHP_FADE               // (the host test has its own)
#define CHP_FADE (*(volatile int *)0x137F98C)       // the game's global fade: 0 clear .. 0x80 black
#define CHP_PAUSE_COPY (*(volatile int *)0x12E3E2C == 1)  // the pause picture is copied in this frame
#define CHP_OWN_LOADED (((void *(__cdecl *)(DWORD))0x5736D0)(0xF000F008) != NULL)  // FileLookupResident(item_l.bin): only looks
#define CHP_TABLE ((const signed char *)CHP_ITEM_TABLE)
#endif
typedef struct {
    volatile LONG state;       // the reader thread's last write is READ or BAD; everything else is the game thread's
    int kind, id, level, whole;  // whole: the reason is the whole file's
    ChpCut c;
    BYTE *buf;
    void *tex, *dev;
    DWORD used, asked;
    const char *why;
} ChpPic;
static ChpPic g_chpPic[CHP_PICS];
static struct {
    int live, dead;            // a picture was asked for and not everything is given back; a fault: off for this start
    int off[2];                // the file of this kind is no good (until the page is left)
    DWORD seen;
    char path[2][MAX_PATH];
    const char *said[2];       // the reason already in the log
    int reads, made;           // (for the log and the tests)
} g_chp;
static volatile LONG g_chpLogQ;
static int g_chpReadySaid;

static DWORD WINAPI ChpReadThread(LPVOID arg)
{
    ChpPic *p = (ChpPic *)arg;
    BYTE head[CHP_DAT_HEAD], *buf = NULL;
    const char *why = NULL;
    const unsigned want = p->kind == CHP_ITEM ? CHP_ITEM_HEAD : CHP_DAT_HEAD;
    unsigned tex = 0, cell = 0;
    int whole = 1;
    LARGE_INTEGER fs, at;
    DWORD got = 0;
    HANDLE f = U8CreateFile(g_chp.path[p->kind], GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL);
    if (f == INVALID_HANDLE_VALUE) why = GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_PATH_NOT_FOUND ? "the file is missing" : "it cannot be opened";
    else if (!GetFileSizeEx(f, &fs) || !ReadFile(f, head, want, &got, NULL)) why = "it cannot be read";
    else if (p->kind == CHP_ENEMY) why = ChpDatCut(head, got, (unsigned long long)fs.QuadPart, kWtEnemies[p->id].key, p->level, &p->c, &whole);
    else if ((why = ChpItemCell(CHP_TABLE, CHP_ITEM_ROWS, p->id, &tex, &cell)) != NULL) whole = 0;
    else why = ChpItemCut(head, got, (unsigned long long)fs.QuadPart, tex, cell, &p->c);
    if (!why) {
        at.QuadPart = p->c.at;
        whole = 0;
        if (!(buf = (BYTE *)VirtualAlloc(NULL, p->c.span, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE))) why = "no memory for it";
        else if (!SetFilePointerEx(f, at, NULL, FILE_BEGIN) || !ReadFile(f, buf, p->c.span, &got, NULL) || got != p->c.span) why = "it cannot be read to its end";
        else why = ChpPack(buf, &p->c);
    }
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    if (why && buf) VirtualFree(buf, 0, MEM_RELEASE), buf = NULL;
    p->buf = buf, p->why = why, p->whole = whole;
    InterlockedExchange(&p->state, why ? CHP_BAD : CHP_READ);
    return 0;
}

static void ChpRelease(ChpPic *p)  // game thread, no read running on it
{
    if (p->tex) {
        __try {  // (an older device's objects may be gone already: as ObgRelease)
            ((Release_t)VT(p->tex, VT_RELEASE))(p->tex);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    if (p->buf) VirtualFree(p->buf, 0, MEM_RELEASE);
    p->tex = p->dev = NULL, p->buf = NULL;
    InterlockedExchange(&p->state, CHP_NONE);
}
static void ChpReleaseAll(void)  // a picture still being read goes at a later frame end (ChpFrameEnd)
{
    int i, left = 0;
    for (i = 0; i < CHP_PICS; ++i)
        if (g_chpPic[i].state == CHP_READING) ++left;
        else if (g_chpPic[i].state != CHP_NONE) ChpRelease(&g_chpPic[i]);
    g_chp.off[0] = g_chp.off[1] = 0;
    g_chp.live = left;
}
void ChpPicEnd(void)
{
    if (!g_chp.live) return;
    g_chp.seen = GetTickCount() - CHP_KEEP_MS - 1;  // (what is still being read: ChpFrameEnd)
    ChpReleaseAll();
}
static void ChpFrameEnd(void)  // FrameEndC
{
    if (g_chp.live && GetTickCount() - g_chp.seen > CHP_KEEP_MS) ChpReleaseAll();
}
static void ChpBeforeReset(void)  // dof.inc DofBeforeReset (MANAGED would live through it; the size may be another one after it)
{
    if (g_chp.live) ChpReleaseAll(), g_chp.live = 1;
}

static ChpPic *ChpSlot(int kind, int id, int level)  // the picture's place; a new one takes a free place, else the one not drawn for longest
{
    ChpPic *best = NULL;
    int i;
    for (i = 0; i < CHP_PICS; ++i) {
        ChpPic *p = &g_chpPic[i];
        if (p->state != CHP_NONE && p->kind == kind && p->id == id && p->level == level) return p;
        if (p->state == CHP_READING) continue;
        if (!best || (best->state != CHP_NONE && (p->state == CHP_NONE || (LONG)(p->used - best->used) < 0))) best = p;
    }
    if (!best) return NULL;  // (every place is being read into: the next frame)
    if (best->state != CHP_NONE) ChpRelease(best);
    best->kind = kind, best->id = id, best->level = level, best->why = NULL, best->used = GetTickCount();
    return best;
}
static void ChpSay(ChpPic *p)  // once for a reason
{
    if (p->whole) g_chp.off[p->kind] = 1;
    if (!p->why || g_chp.said[p->kind] == p->why) return;
    g_chp.said[p->kind] = p->why;
    if (LogQuota(&g_chpLogQ, 12))
        Log("chances pictures: %s: %s: no picture of %s%s", g_chp.path[p->kind], p->why, p->whole ? p->kind == CHP_ITEM ? "the items" : "the enemies" : p->kind == CHP_ITEM ? "item " : "",
            p->whole ? "" : p->kind == CHP_ENEMY ? kWtEnemies[p->id].key : "");
}
static void ChpAsk(ChpPic *p)
{
    HANDLE th;
    char ship[MAX_PATH];
    if (!g_chp.path[p->kind][0]) {
        if (p->kind == CHP_ITEM) sprintf_s(g_chp.path[0], MAX_PATH, "%sdata\\item_l.bin", g_dir);
        else if (_snprintf_s(g_chp.path[1], MAX_PATH, _TRUNCATE, "%s" CHP_DAT, OwnShip(ship, sizeof ship)) < 0) g_chp.path[1][0] = 0;
    }
    ++g_chp.reads, p->asked = GetTickCount();
    InterlockedExchange(&p->state, CHP_READING);
    if ((th = CreateThread(NULL, 0, ChpReadThread, p, 0, NULL)) != NULL) CloseHandle(th);
    else p->why = "no thread to read it", p->whole = 0, InterlockedExchange(&p->state, CHP_BAD);
}
static void ChpMake(ChpPic *p, void *dev)  // READ -> READY (or BAD)
{
    struct { int pitch; BYTE *bits; } lr;
    const unsigned t = ChpTexSide(p->c.side);
    void *tex = NULL;
    unsigned r;
    HRESULT hr = ((WartCreateTex_t)VT(dev, WARTV_CREATETEX))(dev, t, t, 1, 0, p->c.fmt, 1 /* MANAGED */, &tex);
    if (FAILED(hr) || !tex || FAILED(((WartLock_t)VT(tex, 16))(tex, 0, (int *)&lr, NULL, 0)) || !lr.bits) {
        if (tex) ((Release_t)VT(tex, VT_RELEASE))(tex);
        ChpRelease(p);
        p->why = "the device made no texture for it", p->whole = 0;
        InterlockedExchange(&p->state, CHP_BAD);
        return;
    }
    for (r = 0; r < t / 4; ++r) {  // the picture in the corner, clear blocks (all zero) round it
        BYTE *to = lr.bits + (size_t)r * lr.pitch;
        memset(to, 0, t / 4 * 16);
        if (r < p->c.rows) memcpy(to, p->buf + (size_t)r * p->c.row, p->c.row);
    }
    ((WartUnlock_t)VT(tex, 17))(tex, 0);
    VirtualFree(p->buf, 0, MEM_RELEASE);
    p->buf = NULL, p->tex = tex, p->dev = dev;
    ++g_chp.made;
    InterlockedExchange(&p->state, CHP_READY);
    if (!(g_chpReadySaid >> p->kind & 1) && (g_chpReadySaid |= 1 << p->kind))  // once an item, once an enemy
        LogV("chances pictures: %s %d (%ux%u in a %ux%u texture) from %s, ready after %lu ms", p->kind == CHP_ITEM ? "item" : "enemy", p->id, p->c.side, p->c.side, t, t,
             g_chp.path[p->kind], GetTickCount() - p->asked);
}

static int ChpDraw(int kind, int id, float x, float y, float w, float h, float alpha)
{
    void *const dev = DEV;
    const float W = FxW(), H = FxH();
    float r[4], e, u;
    volatile int saved = 0;
    FxSaved sv;
    ChpPic *p;
    DWORD c;
    if (g_chp.dead || !dev || !ChpFit(W, H, SH4WM_Scale2D(), x, y, w, h, r)) return 0;
    __try {
        g_chp.live = 1, g_chp.seen = GetTickCount();
        if (g_chp.off[kind] || (p = ChpSlot(kind, id, kind == CHP_ENEMY ? ChpLevelOf(r[3] - r[1]) : 0)) == NULL) return 0;
        p->used = g_chp.seen;
        if (p->state == CHP_READY && p->dev != dev) ChpRelease(p);
        if (p->state == CHP_NONE) ChpAsk(p);
        if (p->state == CHP_READ) ChpMake(p, dev);
        if (p->state == CHP_BAD) ChpSay(p);
        if (p->state != CHP_READY) return 0;
        c = ChpDiffuse(alpha, GrFadeA256(CHP_FADE));  // the page comes and goes with the game's global fade (as graph.inc)
        if (c < 0x01000000u || CHP_PAUSE_COPY) return 1;  // black; or the pause picture is copied now: not drawn into it (as graph.inc)
        if (!FxOnBackBuffer(dev) || !FxSave(dev, &sv, 0)) return 1;
        saved = 1;
        FxBase(dev);  // (stage 0: the picture times the diffuse; one linear sample, clamped)
        ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
        ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);
        ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 27 /*ALPHABLENDENABLE*/, 1);
        ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 19 /*SRCBLEND*/, 5 /*SRCALPHA*/);
        ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 20 /*DESTBLEND*/, 6 /*INVSRCALPHA*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 4 /*MODULATE*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 2 /*TEXTURE*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 6 /*ALPHAARG2*/, 0 /*DIFFUSE*/);
        FxSampler(dev, p->tex, 0, 0);
        u = 1.0f / (float)ChpTexSide(p->c.side), e = (float)p->c.side * u;  // half a texel in: nothing of the clear blocks beside it at its edge
        FxRect(dev, c, r[0], r[1], r[2], r[3], 0.5f * u, 0.5f * u, e - 0.5f * u, e - 0.5f * u);
        saved = 0;
        FxRestore(dev, &sv);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_chp.dead = 1;
        LogAnomaly("chances pictures", "drawing one faulted: none for the rest of this start");
        if (saved) {
            __try { FxRestore(dev, &sv); } __except (EXCEPTION_EXECUTE_HANDLER) { }
        }
        return 0;
    }
    return 1;
}
int ChpPicItem(int item, float x, float y, float w, float h, float alpha)
{
    return item >= 0 && item <= 0xFF ? ChpDraw(CHP_ITEM, item, x, y, w, h, alpha) : 0;
}
int ChpPicEnemy(int key, float x, float y, float w, float h, float alpha)
{
    return key >= 0 && key < WT_N_ENEMIES ? ChpDraw(CHP_ENEMY, key, x, y, w, h, alpha) : 0;
}

#endif
// ================================================================ v3.106.0 CHP (end)
