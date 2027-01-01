// ================================================================ v3.91 DARK: the true Darkness, rooms and props (the Darkness row, [ScreenEffects] DarkLevel)
// The rules, the numbers and the shader: dark_sim.h (test\dark_sim_test.c). This file: the call site, the shader's life, the room's
// statistics and lamps, the gates, the log (test\dark_host_test.c runs the game's own draw loop with it). Units D1, D4, D2 of
// staging\v390in\notes\INV_DARK.md, and its lit rooms; people, glow and fog, and the row follow. Included after walls.inc.
//
// The sites (GOG v7), both `call 404EA0` (select a vertex shader by a number; the caller pops it):
//   0x424681 `E8 1A 08 FE FF`, before it `push 20001000`, in 0x424580: a part the game does not light (edi = the part);
//   0x4247C5 `E8 D6 06 FE FF`, before it `push edi` (the number), in 0x4246D0: a part it lights itself (ebx = the part): the Forest World
//   after the Apartment World is done, two rooms of the Building World then, one room of stage 8 and a cut-scene (SgEmSetLightMode 3).
// Ours sets our shader and its constants (c74 .. c91; v3.91 PITCH: .. c93 with a carried light, c72 .. c93 at Pitch Black) instead, or passes the call on: then the draw is the game's, byte for byte.
// Constants: the exe writes c72 .. c93 at one place only, 0x428E84 (a body part's bones, c34 .. c93, just before that part is drawn), and no
// shader but those reads them; nothing else in Refined or Playable Eileen writes them (dof.inc puts all 96 back as they were).
// The hook stands only while a step is chosen (and 0.5 s after Off, while the light comes back): with Off the game's bytes stand.
// Nothing of the game's data is written. Any doubt = the game's own drawing: other bytes, no shader, a lost device, a fault, a vision that
// lifts the darkness (Night Vision, Night Mono, Infrared, Thermal: post_sim.h DkGate), a menu's own 3D view.
#include "dark_sim.h"

static volatile LONG g_drkLevel;          // DS_*
static int g_drkIn;                       // our call stands at 0x424681 (1), at 0x4247C5 (2)
static int g_drkRefused, g_drkFault;      // off for this session (said once): the game's code is not what we know / a fault, no shader
static int g_drkFails;                    // failed device calls on a device that is not lost
#define DRK_VS (1 + DS_LIT_N)
static DWORD g_drkVsA[DS_K_N * DRK_VS];    // our shaders (0 the unlit one; the others are made when first asked for; v3.91 PITCH: a set for each DS_K_*) and their device
#define g_drkVs g_drkVsA[0]
static void *g_drkDev;
static DsLook g_drkNow = { 1.0f, 1.0f, 1.0f, 1.0f }, g_drkFrom = { 1.0f, 1.0f, 1.0f, 1.0f };
static int g_drkTo;                       // the step the look is moving to ...
static int g_drkScene;                    // v3.101.1 SCENE: a cutscene stands (or stands behind the pause)
static float g_drkT = 1.0f, g_drkClock = -1.0f;  // ... how far, and the last picture's time (FxSecs)
static volatile LONG g_drkQ, g_drkRoomQ;
static struct {
    LONG frame;                           // the picture (g_fxFrame) this was worked out for
    int act;                              // our shader draws in it
    int n, lamps, candles, windows, own;
    DsLamp lamp[DS_LIST];
    int parts, lit, ours, most;                // counted for the room's line
    __int64 ticks;
} g_drkF = { -1 };
static struct { const BYTE *model[2]; DWORD room, sig; int have, shown, said, view; const DsHome *home; DsStats st; DsHist h; } g_drkRoom;
#define DRK_CACHE 1024                    // parts that are not the room's: flat or not (a power of two)
static struct { const BYTE *part; int nv, ni; float lo, hi; int flat; } g_drkPart[DRK_CACHE];
static int g_drkPartN;
static DsCarry g_drkCarry;                // v3.91 b3: the lantern in this picture
static const BYTE *g_drkCarrier;          // v3.91.2 LANT2: the model that carries it in a cutscene (NULL: the player's own)
static void DrmDrop(void), DrmFrame(void *dev), DrmBind(void *dev, const BYTE *part, int lit, BYTE *frame);  // v3.91 MESH: dark_mesh.inc
static void LanFrame(void);               // ... lantern.inc: fills it (called once a picture, only while the darkness is drawn)
// v3.92 L6: the lantern's own light pass (lantern_pass.inc; NULL while it is off): once a picture (1: it lights this one), a part, let go (1: of all)
static int g_drkCarryOut;                 // the pass lights this picture: the rooms' shader leaves the lantern out
static int (*g_drkLpFrame)(void *dev);
static void (*g_drkLpPart)(void *dev, const BYTE *part, int lit, const BYTE *frame, const float w[3][4], const float *mn, const float *mx);
static void (*g_drkLpDrop)(int all);
// v3.91.3 SKY: the empty background, dimmed before the first part of a picture (dark_sky.inc, included later, gives it its value; NULL without that file)
static void (*g_drkSky)(void *dev);
static LONG g_drkSkyFrame = -1;           // the picture (g_fxFrame) it was dimmed in

typedef HRESULT(STDMETHODCALLTYPE *DrkCreate_t)(void *, const DWORD *, const DWORD *, DWORD *, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *DrkDw_t)(void *, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *DrkGet_t)(void *, DWORD *);
typedef HRESULT(STDMETHODCALLTYPE *DrkConst_t)(void *, DWORD, const void *, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *DrkCoop_t)(void *);
enum { DRKV_COOP = 3, DRKV_CREATEVS = 75, DRKV_SETVS = 76, DRKV_GETVS = 77, DRKV_DELETEVS = 78, DRKV_SETVSC = 79 };

static const Site kDrkSite = { 0x42467C, { 0x68, 0x00, 0x10, 0x00, 0x20, 0xE8, 0x1A, 0x08, 0xFE, 0xFF, 0x8B, 0x55, 0xF4 }, 13 };  // push 20001000; call 404EA0
static const Site kDrkSel = { 0x404EA0, { 0x8B, 0x44, 0x24, 0x04, 0x8B, 0xC8, 0xC1, 0xE9, 0x1C, 0x49 }, 10 };  // the selector: by the number's top digit
static const Site kDrkSel2 = { 0x404F4B, { 0xF6, 0xC4, 0xF0, 0x74, 0x1C, 0x8B, 0x0D, 0xD0, 0xAF, 0x5E, 0x00 }, 11 };  // ... a number with 0xF000 set: [5EAFD0]
static const Site kDrkMtx = { 0x4248B8, { 0xA1, 0x2C, 0x88, 0xED, 0x00, 0x8B, 0xCF, 0xC1, 0xE1, 0x06, 0x03, 0xC8 }, 12 };  // the part's matrix: [ED882C] + 64 i
static const Site kDrkIdx = { 0x424904, { 0x89, 0x3D, 0x20, 0x8E, 0xF2, 0x00, 0x75, 0x09, 0x8B, 0xFB }, 10 };  // mov [F28E20], i; jne; mov edi, ebx (the part)
static const Site kDrkBone = { 0x422A3B, { 0xA3, 0x00, 0x84, 0xED, 0x00, 0x0F, 0x84 }, 7 };                     // [ED8400] = the object's bone, 0: none
static const Site kDrkWorld = { 0x422A46, { 0x68, 0x90, 0x84, 0xED, 0x00, 0x50, 0xE8 }, 7 };                    // ... else its matrix to ED8490

static const Site kDrkSiteLit = { 0x4247C4, { 0x57, 0xE8, 0xD6, 0x06, 0xFE, 0xFF, 0x8B, 0x4D, 0xE8 }, 9 };  // push edi; call 404EA0
static const Site kDrkLitPart = { 0x4246D6, { 0x56, 0x8B, 0x73, 0x08, 0x57, 0x8B, 0xC3, 0x03, 0xF3 }, 9 };  // mov esi, [ebx + 8]; mov eax, ebx (the part)
static const Site kDrkLitSel = { 0x404F75, { 0x8B, 0xC8, 0xC1, 0xE9, 0x08, 0x8B, 0xF8, 0x83, 0xE1, 0x0F, 0x8D, 0x0C, 0x89, 0xC1, 0xEF, 0x04, 0x83, 0xE7, 0x0F, 0x03, 0xCF, 0x8D, 0x0C, 0x49, 0x83, 0xE0, 0x0F, 0x8D, 0x04, 0x48 }, 30 };  // its number -> the table's entry (DsLitEntry)

static int DrkSiteOurs(int k);
static void DrkForeign(int bit, DWORD va)
{
    g_drkIn &= ~bit, g_drkRefused = 1, g_drkF.act = 0;
    LogAnomaly("darkness", "%08lX was changed by someone else since: left as it is, off for this session", va);
}
static void DrkOut(void)  // the game's bytes back, each site on its own (one that cannot be written now is tried again when a part is drawn there, or the level
// changes; until then our call there only passes the game's choice on)
{
    if (g_drkIn & 1 && !DrkSiteOurs(0)) DrkForeign(1, 0x424681);
    if (g_drkIn & 2 && !DrkSiteOurs(1)) DrkForeign(2, 0x4247C5);
    if (g_drkIn & 1 && Poke(0x424681, kDrkSite.stock + 5, 5)) g_drkIn &= ~1;
    if (g_drkIn & 2 && Poke(0x4247C5, kDrkSiteLit.stock + 1, 5)) g_drkIn &= ~2;
}
static void DrkDie(const char *why)
{
    if (g_drkFault) return;
    g_drkFault = 1, g_drkF.act = 0;  // v3.91 PITCH: the other units stop with it, in this picture too
    DrkOut();
    DrmDrop();  // v3.91 MESH
    if (g_drkLpDrop) g_drkLpDrop(1);  // v3.92 L6
    LogAnomaly("darkness", "%s: off for this session, the rooms are drawn as the game draws them", why);
}
static int DrkLost(void *dev) { return ((DrkCoop_t)VT(dev, DRKV_COOP))(dev) != 0; }
static void DrkFail(void *dev, const char *what, HRESULT hr)
{
    char b[96];
    if (DrkLost(dev)) return;  // it comes back
    _snprintf_s(b, sizeof b, _TRUNCATE, "%s failed (%08lX)", what, (unsigned long)hr);
    if (++g_drkFails >= 3) DrkDie(b);
    else if (LogQuota(&g_drkQ, 10)) Log("darkness: %s (%d of 3)", b, g_drkFails);
}

// ---------------------------------------------------------------- the shader
static int DrkMake(void *dev, int entry, int slot, int kind)  // entry: the game's shader in its table; slot, kind (DS_K_*): ours in g_drkVsA
{
    static unsigned s_code[DS_SHADER_MAX];
    static const DWORD kDecl[7] = { 0x20000000, 0x40020000, 0x40040001, 0x40010002, 0xFFFFFFFF };  // stream 0: v0 place, v1 colour, v2 texture place
    static const DWORD kDeclLit[7] = { 0x20000000, 0x40020000, 0x40040001, 0x40010002, 0x20000001, 0x40020003, 0xFFFFFFFF };  // stream 1: v3 normal
    const DWORD *const e = (const DWORD *)(ULONG_PTR)(0x5EAFD0u + 16u * (unsigned)entry);  // handle, declaration, code
    HRESULT hr;
    DWORD h = 0;
    int n, ops = 0;
    if (e[1] < 0x5B7000 || e[1] > 0x5F0000 || e[2] < 0x5B7000 || e[2] > 0x5F0000 ||
        memcmp((const void *)(ULONG_PTR)e[1], slot ? kDeclLit : kDecl, slot ? 28 : 20)) {
        DrkDie("the game's room shader (table 005EAFD0) is not the one we know");
        return 0;
    }
    n = DsBuildK(kind, (const unsigned *)(ULONG_PTR)e[2], 512, s_code, &ops);
    if (n <= 0) {
        char b[80];
        _snprintf_s(b, sizeof b, _TRUNCATE, "the game's room shader %d could not be extended (%d)", entry, n);
        DrkDie(b);
        return 0;
    }
    hr = ((DrkCreate_t)VT(dev, DRKV_CREATEVS))(dev, (const DWORD *)(ULONG_PTR)e[1], (const DWORD *)s_code, &h, 0);
    if (FAILED(hr) || !h) {
        DrkFail(dev, "making a room shader", hr);
        return 0;
    }
    g_drkVsA[kind * DRK_VS + slot] = h, g_drkDev = dev;
    if (LogQuota(&g_drkQ, 10)) Log("darkness: the %s shader%s is made (%d instructions of 128)", slot ? "lit rooms'" : "room", kind == DS_K_PITCH ? " for Pitch Black" : kind == DS_K_CARRY ? " with the carried light" : "", ops);
    return 1;
}
static int DrkShader(void *dev)
{
    if (g_drkVs && g_drkDev == dev) return 1;
    memset(g_drkVsA, 0, sizeof g_drkVsA);  // (a new device: the old one took its shaders along)
    return DrkMake(dev, 0, 0, DS_K_ROOM);
}
static void DrkBeforeReset(void)  // post.inc PpBeforeReset (0x402DF4): ours go before the game's Reset, made again when a room is drawn
{
    DWORD vs[DS_K_N * DRK_VS], cur = 0;
    void *const dev = DEV, *const mine = g_drkDev;
    int k, n = 0;
    DrmDrop();  // v3.91 MESH: the finer floors go too, made again afterwards
    if (g_drkLpDrop) g_drkLpDrop(0);  // v3.92 L6
    memcpy(vs, g_drkVsA, sizeof vs), memset(g_drkVsA, 0, sizeof g_drkVsA), g_drkDev = NULL;
    if (!vs[0] || !dev || mine != dev) return;
    __try {
        if (FAILED(((DrkGet_t)VT(dev, DRKV_GETVS))(dev, &cur))) cur = 0;
        for (k = 0; k < DS_K_N * DRK_VS; ++k) {
            if (!vs[k]) continue;
            if (cur == vs[k]) ((DrkDw_t)VT(dev, DRKV_SETVS))(dev, 2);  // (D3DFVF_XYZ: not bound while it goes)
            ((DrkDw_t)VT(dev, DRKV_DELETEVS))(dev, vs[k]), ++n;
        }
        LogV("darkness: %d room shader(s) released before a device reset", n);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        DrkDie("a fault while the room shaders were released");
    }
}

// ---------------------------------------------------------------- v3.99.0 JOIN: daylight for Playable Eileen's street
// Her next version walks the street of two endings in the game itself, a day scene. Her dll says so: int __cdecl SH4PE_Daylight(void), 1 while the
// street stands. Then the picture is the game's own (DrkGateNow 0), and both ends lie behind a full black, so nothing eases there. We say that we
// read it with SH4R_Daylight (winmm.def); without that she leaves the street out. Contract: her staging\s88_remake\st1\DAYLIGHT_CONTRACT.md.
int SH4R_Daylight = 1;
typedef int(__cdecl *DrkDay_t)(void);
static DrkDay_t g_drkDayFn;
static int g_drkDayKnown;                 // her dll was looked at: it has the export or not (it may load after this dll)
static int g_drkDay, g_drkDayOver;        // this picture is hers; the first one after it (lantern.inc sets the flame anew)
static int DrkDaylight(void)              // once a picture, only while a step is chosen
{
    static DWORD s_next;
    static int s_tried;
    if (!g_drkDayKnown && (!s_tried || (LONG)(GetTickCount() - s_next) >= 0)) {  // once a second at most, until her dll is there
        HMODULE ds = GetModuleHandleA("dsound.dll");
        s_tried = 1, s_next = GetTickCount() + 1000;
        if (ds && GetProcAddress(ds, "SH4PE_Patches")) {
            g_drkDayFn = (DrkDay_t)(void *)GetProcAddress(ds, "SH4PE_Daylight"), g_drkDayKnown = 1;
            if (g_drkDayFn) Log("darkness: Playable Eileen can ask for daylight (SH4PE_Daylight)");
        }
    }
    if (!g_drkDayFn) return 0;
    __try {
        return g_drkDayFn() == 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_drkDayFn = NULL;
        LogAnomaly("darkness", "a fault in Playable Eileen's SH4PE_Daylight: not asked again in this session, the darkness is drawn as chosen");
        return 0;
    }
}

// ---------------------------------------------------------------- a picture
static int DrkGateNow(void)  // 0 = drawn as the game draws it; else 1. Play and cut-scenes alike
{
    const int phase = *(volatile int *)0xFD5C20;
    const int filter = phase == 1 && FxCutOff() ? 0 : PpFilterNow();
    if (g_drkDay) return 0;  // v3.99.0 JOIN
    if (!FxGameplay() || FqEndScreen(*(volatile int *)0x1236D4C, *(volatile int *)0x1236D50, *(volatile int *)0x1236D54)) return 0;
    if (!DkGate(filter)) return 0;
    if (phase == 0 || phase == 1) return 1;
    if (phase == 2 && *(volatile int *)0x107BF54 == 1) {  // the world drawn on behind an overlay (as post.inc PpSceneGate); any other 3D view of a menu stays lit
        const DWORD cb = *(volatile DWORD *)0x107BF5C;
        return cb == 0x50A5A0 || cb == DcAskFrameAddr() || (MfOpen() && cb == MfCbAddr());
    }
    return 0;
}
// v3.102.0 FLICK: the game's phase as the picture before ended (screenfx.inc FxAfterPost). 2 before a picture of the world: a menu lay over it (a photo, or the living
// picture); 1 with phase 0 now: the picture in which a cutscene ends, drawn on by the scene's own steps
static int g_fxEndPhase;
static void DrkEase(void)
{
    static LONG s_at;
    const int photo = g_fxEndPhase == 2 && g_fxFrame - s_at > 1;  // v3.102.0 FLICK: the first picture behind a photo is the next one of play: the change goes on where it stood
    const float now = FxSecs(), dt = g_drkClock < 0.0f || photo ? 0.0f : now - g_drkClock;
    const int scene = DsSceneNow(g_drkScene, *(volatile int *)0xFD5C20), to = DsSceneStep(DsLevel((int)g_drkLevel), scene);
    g_drkClock = now, s_at = g_fxFrame;
    if (scene != g_drkScene) {  // v3.101.1 SCENE: into it and out of it is a cut: at once
        g_drkScene = scene;
        if (to != g_drkTo) {
            if (LogQuota(&g_drkQ, 10)) LogV("darkness: %s: %s", scene ? "a cutscene" : "the cutscene is over", kDsName[to]);
            g_drkTo = to, g_drkT = 1.0f, g_drkFrom = kDsLook[to];
        }
    }
    if (to != g_drkTo) g_drkFrom = g_drkNow, g_drkTo = to, g_drkT = 0.0f;
    else if (g_drkT < 1.0f && dt > 0.0f) g_drkT += dt / DS_EASE_S;
    if (g_drkT > 1.0f) g_drkT = 1.0f;
    g_drkNow = DsMix(&g_drkFrom, &kDsLook[to], g_drkT);
}
static const BYTE *DrkModel(int k)  // 0 the room's model, 1 the extra one (NULL: none)
{
    const BYTE *const m = *(const BYTE *const *)(ULONG_PTR)(0xFD6C50u + 0x14u * (unsigned)k + 0x0Cu);
    return m && *(const DWORD *)m == DS_MAGIC ? m : NULL;
}
static int DrkViews(const BYTE *m, const DsHome *h)  // the parts of a room's model that lie outside its windows
{
    int k, i, n = 0;
    for (k = 0; k < 2; ++k) {
        const int o = *(const int *)(m + 8 + 4 * k);
        const BYTE *p = o ? m + o + *(const int *)(m + o + 4) : NULL;
        for (i = o ? *(const int *)(m + o) : 0; i > 0 && i < 4096; --i, p += *(const int *)p) {
            const int box = *(const int *)(p + 0x14);
            if (box && DsOutside(h, (const float *)(p + box), (const float *)(p + box + 16))) ++n;
            if (!*(const int *)p) break;
        }
    }
    return n;
}
// v3.91.1: the room stands. While a door's next room loads (about 0.1 s) the room's number is the new one already, but the model and the collision
// are still the old room's places, with the new files being read over them. The game stops drawing the room for just that time: [FD6C78] is 0 from
// the door on and 1 right after 0x4F0910 has put the new files in place (RoomInitLoad 0x4F0AC0). Its collision file has to be a whole one too
static int DrkRoomStands(void)
{
    const BYTE *const c = *(const BYTE *const volatile *)0x12F6D70;
    if (!*(volatile int *)0xFD6C78) return 0;
    if (!c) return 1;  // (a room without collision)
    return *(const WORD *)c == 0xFF11 && *(volatile DWORD *)0x12F6D74 == (DWORD)(ULONG_PTR)c + *(const DWORD *)(c + 4) &&
           *(volatile DWORD *)0x12F6D78 == (c[2] & 2 ? (DWORD)(ULONG_PTR)c + *(const DWORD *)(c + 8) : 0u);
}
static void DrkRoom(void)  // D4: a new room, its statistics (once)
{
    const BYTE *const a = DrkModel(0), *const b = DrkModel(1);
    const DWORD room = *(volatile DWORD *)0xFD5A90 << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF);
    DWORD sig = 0;
    int i;
    for (i = 0; i < 8; ++i) sig = sig * 31u + (a ? ((const DWORD *)a)[i] : 0u), sig = sig * 31u + (b ? ((const DWORD *)b)[i] : 0u);
    if (g_drkRoom.have && g_drkRoom.model[0] == a && g_drkRoom.model[1] == b && g_drkRoom.room == room && g_drkRoom.sig == sig) return;
    memset(&g_drkRoom, 0, sizeof g_drkRoom);
    memset(g_drkPart, 0, sizeof g_drkPart), g_drkPartN = 0;
    g_drkRoom.model[0] = a, g_drkRoom.model[1] = b, g_drkRoom.room = room, g_drkRoom.sig = sig;
    if (a) DsScan(a, &g_drkRoom.h);
    if (b) DsScan(b, &g_drkRoom.h);
    g_drkRoom.st = DsStatsOf(&g_drkRoom.h);
    g_drkRoom.home = g_drkRoom.st.flat ? DsHomeOf((int)(room >> 16), (int)(room & 0xFF)) : NULL;
    if (a && g_drkRoom.home) g_drkRoom.view = DrkViews(a, g_drkRoom.home);
    g_drkRoom.have = 1;
}
static void DrkLamps(void)  // the game's list of lights as it is now, the placed candles, Room 302's windows
{
    const BYTE *const hs = (const BYTE *)0x10A28E0;
    int i, n = *(volatile int *)0x10A1EB4;
    // the one light the player carries (0x10A5040: +50 set while it is lit, +54 its place in the list): a burning Torch, the stun gun's zap,
    // Playable Eileen's shots. No gun of the game adds a light: its muzzle flash is a picture, drawn later and not by this shader.
    const int own = *(volatile DWORD *)0x10A5090 == 0x10A5040 ? *(volatile int *)0x10A5094 : -1;
    g_drkF.n = g_drkF.lamps = g_drkF.candles = g_drkF.windows = g_drkF.own = 0;
    for (i = 0; i < 32; ++i) {
        const BYTE *const s = (const BYTE *)(ULONG_PTR)(0x12E4280u + 0xC0u * (unsigned)i);  // colour +0, place +20, type +30, range end +38, used +B8
        if (!s[0xB8] || *(const int *)(s + 0x30) != 3) continue;                               // (3: a light with a place)
        if (i == own) {
            if (DsFromOwn((const float *)(s + 0x20), (const float *)s, *(const float *)(s + 0x38), &g_drkF.lamp[g_drkF.n])) ++g_drkF.n, ++g_drkF.own;
        } else if (DsFromLight((const float *)(s + 0x20), (const float *)s, *(const float *)(s + 0x38), &g_drkF.lamp[g_drkF.n])) ++g_drkF.n, ++g_drkF.lamps;
    }
    for (i = 0; i < n && i < 32; ++i) {  // type 2 = a placed candle, as holy.inc and screenfx.inc read it
        const BYTE *const e = hs + 0x30 * i;
        float burn = 0.0f;
        if (*(const int *)e != 2) continue;
        __try {
            const BYTE *const o = *(const BYTE *const *)(e + 4), *const w = o ? *(const BYTE *const *)(o + 0x408) : NULL;
            const BYTE *const rec = w ? *(const BYTE *const *)(w + 0xF0) : NULL;
            if (rec) burn = *(const float *)(rec + 0x20);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            continue;
        }
        if (DsFromCandle((const float *)(e + 0x10), burn, &g_drkF.lamp[g_drkF.n])) ++g_drkF.n, ++g_drkF.candles;
    }
    for (i = 0; i < 2 && g_drkRoom.view; ++i)
        if (DsFromWindow(g_drkRoom.home, i, &g_drkF.lamp[g_drkF.n])) ++g_drkF.n, ++g_drkF.windows;
}
static void DrkSay(void)  // the room's line, from the picture before this one (verbose)
{
    LARGE_INTEGER f;
    const DsStats *const s = &g_drkRoom.st;
    if (!g_drkF.act || g_drkRoom.said || !g_drkRoom.have || ++g_drkRoom.shown < 30) return;
    g_drkRoom.said = 1;
    if (!QueryPerformanceFrequency(&f) || !f.QuadPart) f.QuadPart = 1;
    if (LogQuota(&g_drkRoomQ, 200))
        LogV("darkness: stage %lX room %lX: %s; baked light: median %.2f, brightest 3 %% %.2f%s (%d parts, %d triangles%s); lights with a pool %d, "
             "candles %d, the player's own %d, windows %d; in one picture %d part(s) (%d lit by the game), %d through our shader, at most %d pool(s) a part, %.3f ms of CPU",
             g_drkRoom.room >> 16, g_drkRoom.room & 0xFFFF, kDsName[g_drkTo], s->lo, s->hi, s->flat ? ": flat, the pools come from the list of lights" : "",
             g_drkRoom.h.parts, g_drkRoom.h.tris, g_drkRoom.h.bad ? ", some not readable" : "", g_drkF.lamps, g_drkF.candles, g_drkF.own, g_drkF.windows, g_drkF.parts, g_drkF.lit, g_drkF.ours, g_drkF.most,
             1000.0 * (double)g_drkF.ticks / (double)f.QuadPart);
}
static void DrkFrame(void)
{
    static int s_gate = -1;
    int gate;
    DrkSay();
    g_drkF.frame = g_fxFrame, g_drkF.act = 0;
    g_drkCarryOut = 0;  // v3.92 L6
    g_drkF.parts = g_drkF.lit = g_drkF.ours = g_drkF.most = 0, g_drkF.ticks = 0;
    DrkEase();
    if (g_drkRefused || (DsPlain(&g_drkNow) && g_drkTo == DS_OFF)) DrmDrop();  // v3.91 MESH
    if (g_drkRefused) {  // v3.91 DFIX: off for this session. A site that could not be put back is tried again; until then our call there passes on
        if (g_drkIn) DrkOut();
        return;
    }
    if (DsPlain(&g_drkNow) && g_drkTo == DS_OFF) {  // Off and the light is back: out
        if (!g_drkIn) return;  // v3.91 PITCH: out already (another unit asks in every picture)
        DrkOut();
        if (!g_drkIn && LogQuota(&g_drkQ, 10)) Log("darkness: Off, the game's own code is back at 00424681 and 004247C5");
        return;
    }
    {  // v3.99.0 JOIN: daylight. A step chosen meanwhile (or shortly before) has arrived when it ends
        const int day = DrkDaylight();
        if (day != g_drkDay && LogQuota(&g_drkQ, 10)) Log("darkness: %s", day ? "Playable Eileen asks for daylight: the game's own light" : "the daylight is over: back at once");
        if (g_drkDay && !day) g_drkDayOver = 1;
        g_drkDay = day;
        if (day) g_drkT = 1.0f, g_drkNow = g_drkFrom = kDsLook[g_drkTo];
    }
    gate = DrkGateNow();
    if (gate != s_gate) {
        s_gate = gate;
        if (LogQuota(&g_drkQ, 10)) LogV("darkness: %s (phase %d, filter %d)", gate ? "drawn" : "lifted, the game's own light", *(volatile int *)0xFD5C20, PpFilterNow());
    }
    if (!gate || !DEV || !DrkShader(DEV)) return;
    if (*(volatile int *)0xFD6C78) DrkRoom();
    else if (!g_drkRoom.have) return;  // v3.91.1: (a room is being read; a look through a peephole keeps the numbers of the room she is in)
    DrkLamps();
    g_drkCarry.on = 0;
    LanFrame();
    DrmFrame(DEV);  // v3.91 MESH
    if (g_drkLpFrame) g_drkCarryOut = g_drkLpFrame(DEV);  // v3.92 L6
    g_drkF.act = 1;
}
// v3.91 b3: for the other units (glows, fog, figures, decals). The caller has its own fault guard. All say "nothing" while the darkness is
// off, lifted by a vision, refused or not drawn in this picture
static int DrkPicture(void)
{
    if (g_drkFault || g_drkRefused) return 0;  // v3.91 PITCH: also within the picture in which it stopped
    if (!g_drkIn && g_drkLevel == DS_OFF && g_drkTo == DS_OFF && g_drkT >= 1.0f) return 0;  // Off and eased out: no work
    if (g_drkF.frame != g_fxFrame) DrkFrame();
    return g_drkF.act && !g_drkFault && !g_drkRefused;
}
static float DrkPitch(void) { return DrkPicture() ? g_drkNow.pitch : 0.0f; }              // 0 .. 1: how far into Pitch Black
static float DrkGlow(int own) { return DrkPicture() ? DsGlow(&g_drkNow, own) : 1.0f; }    // lamp glow, haze, light sprites; own: the player's
static float DrkFog(void) { return DrkPicture() ? g_drkNow.fog : 1.0f; }                  // the fogs' colour
static int DrkSkyDone(void) { return g_drkSkyFrame == g_fxFrame; }  // v3.91.3 SKY: this picture's background is dimmed already

#include "dark_mesh.inc"  // v3.91 MESH

// ---------------------------------------------------------------- a part
static const BYTE *g_drkLike;  // v4.4.0 LOOSE: spots.inc: the part at hand is paint on this one and goes by its brightness (NULL: by its own)
static DsStats DrkPartStats(const BYTE *part)  // what the curve holds on to for this part
{
    const BYTE *const mtx = *(const BYTE *const *)0xED882C;
    const DsStats s = g_drkRoom.st;
    float lo, hi;
    int k, flat, nv, ni;
    unsigned h;
    for (k = 0; k < 2; ++k)
        if (g_drkRoom.model[k] && mtx == g_drkRoom.model[k] + *(const int *)(g_drkRoom.model[k] + 0x14)) return DsOfPart(&s, 1, 0, 0, 0);  // the room's own
    if (s.flat) return s;  // (round 2: a prop in a flat room goes by the pools; no need to look at it)
    if (g_drkLike) part = g_drkLike;
    {
        const BYTE *const r = part + *(const int *)(part + 8);
        ni = *(const int *)(r + 0x20), nv = *(const int *)(r + 0x24);
    }
    for (h = (unsigned)(ULONG_PTR)part * 2654435761u >> 22, k = 0; k < 16; ++k, h = (h + 1) & (DRK_CACHE - 1))
        if (!g_drkPart[h].part || g_drkPart[h].part == part) break;
    if (k < 16 && g_drkPart[h].part && g_drkPart[h].nv == nv && g_drkPart[h].ni == ni) {
        flat = g_drkPart[h].flat, lo = g_drkPart[h].lo, hi = g_drkPart[h].hi;
    } else {
        flat = DsPartFlat(part, &lo, &hi);
        if (k < 16) {
            g_drkPart[h].part = part, g_drkPart[h].nv = nv, g_drkPart[h].ni = ni;
            g_drkPart[h].flat = flat, g_drkPart[h].lo = lo, g_drkPart[h].hi = hi, ++g_drkPartN;
        }
    }
    return DsOfPart(&s, 0, flat, lo, hi);
}
static int DrkPart(const BYTE *part, int entry, int slot, BYTE *frame)  // 1 = our shader and its constants are set. slot > 0: a part the game lights
{
    static __declspec(align(16)) float s_c[DS_PN][4];
    void *const dev = DEV;
    const float *const world = *(const DWORD *)0xED8400 ? (const float *)0xED8490 : NULL;  // no bone: the room's own space is the world
    const BYTE *const mtx = *(const BYTE *const *)0xED882C;
    const int idx = *(const int *)0xF28E20, box = *(const int *)(part + 0x14);
    float mn[3], mx[3];
    int pick[DS_LAMPS], n, kind, vs;
    HRESULT hr;
    DsStats st;
    static const DsCarry s_none;
    const DsCarry *const carry = g_drkCarryOut ? &s_none : &g_drkCarry;  // v3.92 L6
    if (!dev || dev != g_drkDev || !mtx || idx < 0 || idx > 0x7FFF) return 0;
    st = DrkPartStats(part);
    if (box) DsBox((const float *)(part + box), (const float *)(part + box + 16), world, mn, mx);
    if (box && DsOutside(g_drkRoom.home, mn, mx)) st.flat = DS_SHINES;  // the street in the window
    kind = DsKind(&g_drkNow, carry, box ? mn : NULL, box ? mx : NULL), vs = kind * DRK_VS + slot;  // v3.91 PITCH
    if (!g_drkVsA[vs] && !DrkMake(dev, entry, slot, kind)) {
        g_drkF.act = 0;  // (this picture goes on as the game's)
        return 0;
    }
    n = DsPick(g_drkF.lamp, g_drkF.n, box ? mn : NULL, box ? mx : NULL, kind != DS_K_PITCH && (st.flat || slot), pick);  // (a lit part has its lamps' light in it: they count)
    DsConstsK(kind, s_c, (const float *)(mtx + 64 * idx), world, &g_drkNow, &st, g_drkF.lamp, pick, n, carry);
    hr = ((DrkConst_t)VT(dev, DRKV_SETVSC))(dev, kDsFirst[kind], s_c[kDsFirst[kind] - DS_P0], kDsRows[kind]);
    if (!FAILED(hr) && FAILED(hr = ((DrkDw_t)VT(dev, DRKV_SETVS))(dev, g_drkVsA[vs])))
        memset(g_drkVsA, 0, sizeof g_drkVsA), g_drkDev = NULL;  // v3.91 DFIX: a new device at the old one's address does not know them: made anew
    if (FAILED(hr)) {
        g_drkF.act = 0;  // (this picture goes on as the game's; the caller selects the game's shader now)
        DrkFail(dev, "setting the room shader", hr);
        return 0;
    }
    DrmBind(dev, part, slot, frame);  // v3.91 MESH: the finer copy of a part with big triangles
    if (g_drkLpPart) g_drkLpPart(dev, part, slot, frame, (const float(*)[4])s_c[2], box ? mn : NULL, box ? mx : NULL);  // v3.92 L6
    if (n > g_drkF.most) g_drkF.most = n;
    ++g_drkF.ours;
    return 1;
}
// v3.109.0 WALLS: for walls.inc: where the lantern is, NULL: it has no light pass of its own in this picture
static const float *DrkLampAt(void) { return g_drkCarryOut && g_drkF.act && DsCarryOk(&g_drkCarry) ? g_drkCarry.p : NULL; }
// a wall of Pitch Black that no lantern lights is a black pane: it shows nothing and took a quarter of the picture's light, which came and went with it
static float DrkPane(float lit) { return !g_drkF.act ? 1.0f : 1.0f - g_drkNow.pitch * (DsCarryOk(&g_drkCarry) ? 1.0f - lit : 1.0f); }
static int DrkPartOn(const BYTE *part, int entry, int slot, BYTE *frame)
{
    int r = 0;
    if (g_drkFault) return 0;
    __try {
        LARGE_INTEGER a, z;
        const int timed = g_drkRoom.have && !g_drkRoom.said && g_drkRoom.shown == 29;  // the picture the room's line speaks of
        if (g_drkF.frame != g_fxFrame) DrkFrame();
        ++g_drkF.parts, g_drkF.lit += slot != 0;
        if (g_drkF.act) {
            if (timed) QueryPerformanceCounter(&a);
            r = DrkPart(part, entry, slot, frame);
            if (timed) QueryPerformanceCounter(&z), g_drkF.ticks += z.QuadPart - a.QuadPart;
            if (r && g_drkF.parts == 1 && g_drkSky) g_drkSky(DEV);  // v3.91.3 SKY: (our shader is set, nothing of this picture is drawn yet)
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r = 0;
        DrkDie("a fault while a room was drawn");
    }
    return r;
}
static int __cdecl DrkSelect(unsigned id, const BYTE *part, BYTE *frame)  // v3.91 MESH: frame, the drawer's ebp
{
    int slot = 0;
    const int entry = id == 0x20001000u ? 0 : DsLitEntry(id, &slot);
    if (entry >= 0 && DrkPartOn(part, entry, id == 0x20001000u ? 0 : slot + 1, frame)) return 1;
    return ((int(__cdecl *)(unsigned))0x404EA0)(id);  // the game's own choice
}
static __declspec(naked) void hkDrkSelect(void)  // 424681: was `call 404EA0` (cdecl, one number); edi = the part
{
    __asm {
        mov eax, [esp + 4]
        push ebp
        push edi
        push eax
        call DrkSelect
        add esp, 12
        ret
    }
}
static __declspec(naked) void hkDrkSelectLit(void)  // 4247C5: the same; ebx = the part
{
    __asm {
        mov eax, [esp + 4]
        push ebp
        push ebx
        push eax
        call DrkSelect
        add esp, 12
        ret
    }
}

// ---------------------------------------------------------------- in and out
static const void *DrkTo(int k) { return k ? (const void *)hkDrkSelectLit : (const void *)hkDrkSelect; }
static int DrkSiteOurs(int k)
{
    const DWORD va = k ? 0x4247C5 : 0x424681;
    const BYTE *const p = (const BYTE *)(ULONG_PTR)va;
    return p[0] == 0xE8 && *(const DWORD *)(p + 1) == (DWORD)(ULONG_PTR)DrkTo(k) - (va + 5);
}
static void DrkApply(void)  // the call in when a step is chosen; it goes out by itself (DrkFrame) once Off has eased out
{
    if (g_drkIn == 1 || g_drkIn == 2) DrkOut();  // one site could not be put back earlier: first finish that
    if (g_drkIn || g_drkRefused || g_drkFault || g_drkLevel == DS_OFF) return;
    if (!g_ppResetHook) {  // without it our shader could not be freed before a device reset
        g_drkRefused = 1;
        LogAnomaly("darkness", "the device reset hook (post effects, 00402DF4) is not in place: off for this session");
        return;
    }
    if (!SiteOk(&kDrkSite) || !SiteOk(&kDrkSel) || !SiteOk(&kDrkSel2) || !SiteOk(&kDrkMtx) || !SiteOk(&kDrkIdx) || !SiteOk(&kDrkBone) || !SiteOk(&kDrkWorld) ||
        !SiteOk(&kDrkSiteLit) || !SiteOk(&kDrkLitPart) || !SiteOk(&kDrkLitSel)) {
        const BYTE *const p = (const BYTE *)0x424681, *const q = (const BYTE *)0x4247C5;
        g_drkRefused = 1;
        LogAnomaly("darkness", "the room drawers 00424580 / 004246D0 or what it stands on is not the game's code (00424681: %02X %02X %02X %02X %02X, "
                   "004247C5: %02X %02X %02X %02X %02X): nothing changed there, off for this session (another mod?)", p[0], p[1], p[2], p[3], p[4], q[0], q[1], q[2], q[3], q[4]);
        return;
    }
    if (!PokeBranch(0x424681, 0xE8, (const void *)hkDrkSelect, 5) || !DrkSiteOurs(0) ||
        !PokeBranch(0x4247C5, 0xE8, (const void *)hkDrkSelectLit, 5) || !DrkSiteOurs(1)) {
        const DWORD bad = DrkSiteOurs(0) ? 0x4247C5 : 0x424681;
        g_drkRefused = 1;
        g_drkIn = (DrkSiteOurs(0) ? 1 : 0) | (DrkSiteOurs(1) ? 2 : 0);  // v3.91 DFIX: what really stands there now, not what was meant
        DrkOut();
        LogAnomaly("darkness", "%08lX could not be written: %s, off for this session", bad,
                   g_drkIn ? "the other place could not be put back yet, it only passes the game's own choice on" : "the game's bytes are back");
        return;
    }
    g_drkIn = 3;
}
// v3.91 DROW: [ScreenEffects] DarkLevel is the Darkness row's own key (fxrows.inc: Options and the floating menu): Off, Low, Medium, High, Ultra, Pitch Black.
// Without it the row of v3.90 and earlier counts ([ScreenEffects] Darkness, never written: an older dll finds its own) at its matching step
static int DrkIniLevel(int *old)  // the step the ini holds; *old (may be NULL): it came from the old key
{
    char b[24];
    int v;
    if (old) *old = 0;
    GetPrivateProfileStringA("ScreenEffects", "DarkLevel", "", b, sizeof b, g_iniPath);
    if (b[0]) {
        v = DsParse(b);
        if (v >= 0) return v;
        if (LogQuota(&g_drkQ, 10)) Log("darkness: [ScreenEffects] DarkLevel=%s is not a value (Off, Low, Medium, High, Ultra, Pitch Black): Off", b);
        return DS_OFF;
    }
    GetPrivateProfileStringA("ScreenEffects", "Darkness", "", b, sizeof b, g_iniPath);
    v = DsFromOldWord(b);
    if (old) *old = v >= 0;
    return v < 0 ? DS_OFF : v;
}
static void DrkTake(int v, int atInit)  // a step to the drawing (the game's thread, never inside a room's draw)
{
    if (atInit) g_drkTo = v, g_drkT = 1.0f, g_drkNow = g_drkFrom = kDsLook[v];  // (a start is dark at once; only a change eases)
    if (v == g_drkLevel) return;
    InterlockedExchange(&g_drkLevel, v);
    DrkApply();
    if (LogQuota(&g_drkQ, 10))
        Log("darkness: %s (away from light x %.2f, lamps x %.2f)%s", kDsName[v], kDsLook[v].b, kDsLook[v].k, v && g_drkIn != 3 ? ": not in place" : "");
}
static void DrkRowSet(int v) { DrkTake(DsLevel(v), 0); }
// read at the start and again when the ini changes (items.inc SpIniPoll); the row follows
static void DrkReadIni(int atInit)
{
    const int v = DrkIniLevel(NULL);
    FxrDarkShow(v);
    DrkTake(v, atInit);
}
static int g_drkInstalled;
static void DrkInstall(void) { g_drkInstalled = 1; DrkReadIni(1); }
// why the row is grey: the drawing needs the post effects' device reset hook (PostEffects=0: none), or it has stopped for this session
static const char *DrkRowWhy(void)
{
    if (g_drkInstalled && !g_ppResetHook) return g_ppOn ? OLW_OFF_SESSION : OLW_DARK_NOPOST;
    return g_drkRefused || g_drkFault ? OLW_OFF_SESSION : NULL;
}
static int DrkStepNow(void) { return g_drkTo; }  // v3.119.0 DKBACK: the step this picture has or eases to
static int DrkDrawn(void) { return g_drkF.act; }  // the rooms of this picture are darkened (post.inc: the pause picture taken from it)
