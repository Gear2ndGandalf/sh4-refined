// ================================================================ v3.89 W: See Through Walls ([Camera] SeeThrough = Off / Small / Wide)
// Made anew in v3.91 WALLS. The user: parts of the map came and went, a black oval stood round Eileen: "Make 1 to 1 like the Cheat Tables
// version". The pure rules: walls_sim.h (test\walls_sim_test.c). Included by sh4windowmod.c after hud.inc (it asks hudbars.inc HbThemeLookNow,
// dof.inc's walls' depth fill, camera.inc, noclip_world.h) and before look.inc / layout.inc / menurows.inc.
//
// Sites (GOG v7; v3.91.2 GROUP), two 6-byte calls through the device, DrawIndexedPrimitive, in the drawers of a map part:
//   0x4246A2 `FF 91 1C 01 00 00` in 0x424580 (a part without lights, the part in edi) and 0x4247E6 `FF 92 1C 01 00 00` in 0x4246D0 (a lit part, ebx) -> our stubs.
// They are in only while the row is Small or Wide, SH4 Refined's shoulder camera owns the view and it is on; else the game's bytes stand
// there. The two calls of those drawers in the map drawer 0x424830 (0x42490E, 0x424915; ours until v3.91.1) must be the game's: other bytes there
// or here (another mod, for example the cheat table) = nothing is patched, one log line, and the eye keeps the old rule.
//
// v3.91.2 GROUP: whole groups come and go: a pillar, a crate, a pipe, a wall from corner to corner. No clip planes, no cells (until v3.91.1 they cut
// what they met in rectangles). walls_group.h makes the groups, once a room; walls_show.h says which ones go; walls_world.inc holds the room.
//
// A picture: the first part drawn works out which groups go (StwFrame). Then for each part, when the game is about to draw it (its textures, buffers,
// shader and states are set, also the Darkness's own):
//   * none of its groups goes: the game's own draw, untouched. All of them are gone: no draw;
//   * else its triangles are drawn from an index list of ours, sorted by group: those that stay. The game's indices and every state go back.
// v3.91.3 WALL: what is on its way, and walls and things as large as a wall that are "gone", are drawn late as one faint layer: walls_layer.inc.
// Without it (SeeThroughFaint=0, a device that refuses) what is on its way is drawn in a fine pattern (marked in stencil bit 0x80 first, taken away
// behind it) and then goes completely, as in v3.91.2. Spirit Vision and Memo Sketch: at once and completely, always.
// Any doubt (no list, a part that is not what we read, a refusal, a fault) = the game's own draw of the whole part.
#include "walls_sim.h"
#include "walls_see.h"
#include "walls_group.h"
#include "walls_show.h"
static int DrkRoomStands(void);  // dark.inc
static void StlFrame(void *dev, int act, int look), StlFree(void);  // v3.91.3 WALL: walls_layer.inc
static int g_stlOn;
static HRESULT(__stdcall *g_stwFigDip)(const BYTE *part, void *dev, DWORD type, UINT low, UINT nv, UINT at, UINT prims);  // v3.95.1 WALL2: walls_fig.inc; screenfx.inc hkGvDip asks it

static volatile LONG g_stwMode = STW_WIDE;  // the row
static LONG g_stwSnapMode = STW_WIDE;       // as Options opened
static int g_stwIn;       // our calls stand at both sites
static int g_stwRefused;  // the bytes there are not the game's (or could not be written): off for this session
static int g_stwFault;    // a fault, a device without what it needs, 3 failed draws: off for this session
static int g_stwBusy;     // a part is being drawn by us
static int g_stwReady;    // the draw side has been seen working (the eye may stand past a wall only then)
static int g_stwFails;    // failed draws
static struct { float eye[3], back, wall, plane[4]; int ok; } g_stwCam[2];  // CamFrame's last two eyes (the drawn camera is one tick late), and what
                                                                            // stands behind her: how far the eye, how far the first wall, its plane
static volatile LONG g_stwQ, g_stwRoomQ;

#define STW_BIT 0x80u
#define STW_MAT ((const float *)(ULONG_PTR)0xED8510)  // object -> clip of the list being drawn (a part's box is tested with it, as the game's own cull does)
#define STW_CAMERA (*(const BYTE *const volatile *)(ULONG_PTR)0xED83D0)  // the camera the lists are drawn with: +0 its rows right, down, forward, eye; +240 world -> clip, y down
#define STW_PARTMAT ((const float *)(ULONG_PTR)0xF28F00)  // the same for a part with a matrix number of its own (+18), set just before the call
#define STW_PLACE ((const float *)(ULONG_PTR)0x10A1B70)  // where the player stands (gumguard.inc)
#define STW_TALL_HENRY 330.0f   // standing, to the crown [inferred: his head bone stands at 292, hers at 280, and the crown about 38 above it]
#define STW_TALL_EILEEN 318.0f
static struct {
    LONG frame, on;            // g_fxFrame of the last picture worked out, and of the last one with a view
    int act, view, cuts;       // something is open in this picture; the view is ours; parts drawn otherwise than by the game so far
    float m[16], feet[3], high, eye[3], chest[3];  // what the view was made from
    double inv[16];            // clip space -> world
    float vp[4];
    int blocked, fromOk, eyeIn;  // a wall is nearer than the eye; the eye stands past it (StwOpening); it stands in the room's open space
    float wall[4];
    int look;
    SeeView v;
} g_stwF = { -1, -1 };
static Show g_stwShow;
static __int64 g_stwT;           // QueryPerformanceCounter of the last picture worked out
static void *g_stwTex, *g_stwDev;
static int g_stwDevOk;           // 1 eight stencil bits, 0 not (said once)
static DWORD g_stwRoom = 0xFFFFFFFFu;
static int g_stwRoomCut, g_stwRoomFrames;

static void StwDie(const char *why)
{
    if (g_stwFault) return;
    g_stwFault = 1, g_stwReady = 0;
    LogAnomaly("see through walls", "%s: off for this session (the camera keeps in front of walls, as with Off)", why);
}
static void StwFail(const char *what)
{
    void *const dev = DEV;
    if (!dev || ((HRESULT(STDMETHODCALLTYPE *)(void *))VT(dev, 3 /*TestCooperativeLevel*/))(dev) != 0) return;  // a lost device: not our fault, it comes back
    if (++g_stwFails >= 3) StwDie(what);
    else if (LogQuota(&g_stwQ, 10)) Log("see through walls: %s (%d of 3)", what, g_stwFails);
}

// ---------------------------------------------------------------- the two calls
static const struct { DWORD va; BYTE b[6]; } kStwSite[2] = { { 0x4246A2, { 0xFF, 0x91, 0x1C, 0x01, 0x00, 0x00 } }, { 0x4247E6, { 0xFF, 0x92, 0x1C, 0x01, 0x00, 0x00 } } };
static const struct { DWORD va; BYTE b[5]; } kStwOuter[2] = { { 0x42490E, { 0xE8, 0x6D, 0xFC, 0xFF, 0xFF } }, { 0x424915, { 0xE8, 0xB6, 0xFD, 0xFF, 0xFF } } };
typedef HRESULT(STDMETHODCALLTYPE *StwDip_t)(void *, DWORD, UINT, UINT, UINT, UINT);
enum { STWV_DIP = 71, STWV_MAKEIB = 24, STWV_SETIDX = 85, STWV_GETIDX = 86, STWB_LOCK = 11, STWB_UNLOCK = 12 };
static HRESULT __stdcall StwDip(const BYTE *part, void *dev, DWORD type, UINT low, UINT nv, UINT at, UINT prims);
static int (*g_stwFaded)(const BYTE *part, int room);  // v3.92 L6: lantern_pass.inc (NULL while it is off): this part, or groups of it, are on their way; v3.109.0 WALLS: its number there + 1, 0: no light on it
static int g_stwLamp;  // ... for walls_layer.inc StlTake
// The game's call with the part before its arguments. StwDip takes them all off the stack, as the device's function does; it keeps ebx, esi, edi, ebp,
// and nothing else lives across that call in the game's code.
static __declspec(naked) void hkStwPlain(void)  // 4246A2: edi = the part
{
    __asm {
        pop eax
        push edi
        push eax
        jmp StwDip
    }
}
static __declspec(naked) void hkStwLit(void)  // 4247E6: ebx = the part
{
    __asm {
        pop eax
        push ebx
        push eax
        jmp StwDip
    }
}

static int StwSiteOurs(int k)
{
    const BYTE *p = (const BYTE *)(ULONG_PTR)kStwSite[k].va;
    const void *to = k ? (const void *)hkStwLit : (const void *)hkStwPlain;
    return p[0] == 0xE8 && *(const DWORD *)(p + 1) == (DWORD)(ULONG_PTR)to - (kStwSite[k].va + 5) && p[5] == 0x90;
}
static int StwSiteStock(int k) { return !memcmp((const void *)(ULONG_PTR)kStwSite[k].va, kStwSite[k].b, 6); }
static const void *g_stwOuter[2];  // v4.1.0 SPOTS: spots.inc's two stubs while they stand there (they call the game's drawer first)
static int StwOuterStock(int k)  // the game's call, or ours
{
    const BYTE *const p = (const BYTE *)(ULONG_PTR)kStwOuter[k].va;
    return !memcmp(p, kStwOuter[k].b, 5) || (g_stwOuter[k] && p[0] == 0xE8 && *(const DWORD *)(p + 1) == (DWORD)(ULONG_PTR)g_stwOuter[k] - (kStwOuter[k].va + 5));
}
static void StwWorldDrop(void);
// The calls in or out, by the settings now (every tick, and at once when the row changes). Off = the game's own bytes.
static void StwApply(void)
{
    const int want = g_stwMode != STW_OFF && !g_stwFault && !g_stwRefused && !g_frameMode && CamOurs() && !g_camFault && g_cam.on;
    int k;
    if (want == g_stwIn || g_stwBusy) return;
    if (want) {
        static const Site kDraw = { 0x424830, { 0x55, 0x8B, 0xEC, 0x53, 0x8B, 0x5D, 0x08, 0x56 }, 8 };
        static const Site kRay = { 0x561CD0, { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x83, 0xEC, 0x24, 0x53, 0x56, 0x57 }, 12 };
        static const Site kIn = { 0x561CB0, { 0xA1, 0x78, 0x6D, 0x2F, 0x01, 0x85, 0xC0, 0x75, 0x01, 0xC3, 0x8B, 0x4C }, 12 };
        static const Site kHas = { 0x561CA0, { 0x8B, 0x0D, 0x78, 0x6D, 0x2F, 0x01, 0x33, 0xC0, 0x85, 0xC9, 0x0F, 0x95 }, 12 };
        const int bad = !StwOuterStock(0) ? 1 : !StwOuterStock(1) ? 2 : !SiteOk(&kDraw) ? 3 : !SiteOk(&kRay) || !SiteOk(&kIn) || !SiteOk(&kHas) ? 4 : !StwSiteStock(0) ? 5 : !StwSiteStock(1) ? 6 : 0;
        if (bad) {
            static const char *const kWhat[6] = { "0042490E", "00424915", "the map drawer 00424830", "the collision queries 00561CA0 / CB0 / CD0",
                                                 "004246A2", "004247E6" };
            const BYTE *p = (const BYTE *)(ULONG_PTR)(bad > 4 ? kStwSite[bad == 6].va : kStwOuter[bad == 2].va);
            g_stwRefused = 1;
            {
                const DWORD to = (DWORD)(ULONG_PTR)p + 5 + *(const DWORD *)(p + 1);
                const int pe = (bad < 3 || bad > 4) && p[0] == 0xE8 && g_camPe && to >= g_camPeLo && to < g_camPeHi;
                LogAnomaly("see through walls", "%s is not the game's code (%02X %02X %02X %02X %02X; %s): nothing changed there, off for this session",
                           kWhat[bad - 1], p[0], p[1], p[2], p[3], p[4], pe ? "Playable Eileen's hook" : "another mod, or the cheat table's see-through?");
            }
            return;
        }
        for (k = 0; k < 2; ++k)
            if (!PokeBranch(kStwSite[k].va, 0xE8, k ? (const void *)hkStwLit : (const void *)hkStwPlain, 6) || !StwSiteOurs(k)) {
                for (; k >= 0; --k) Poke(kStwSite[k].va, kStwSite[k].b, 6);
                g_stwRefused = 1;
                LogAnomaly("see through walls", "004246A2 / 004247E6 could not be written: the game's bytes are back, off for this session");
                return;
            }
        g_stwIn = 1, g_stwReady = 0, ShowForget(&g_stwShow);
        LogV("see through walls: %s: 004246A2 / 004247E6 (the map parts' draw calls) are ours", kStwName[g_stwMode]);
        return;
    }
    for (k = 0; k < 2; ++k)
        if (StwSiteOurs(k)) Poke(kStwSite[k].va, kStwSite[k].b, 6);
        else LogAnomaly("see through walls", "%08lX is no longer ours: left as it is", kStwSite[k].va);
    g_stwIn = g_stwReady = 0, g_stwF.act = g_stwF.view = 0, g_stwF.fromOk = 0;
    StwWorldDrop();
    StlFree();  // v3.91.3 WALL
    LogV("see through walls: the game's own bytes are back at 004246A2 / 004247E6");
}

// ---------------------------------------------------------------- the camera's side (camera.inc)
static int StwCamMode(void) { return g_stwIn && g_stwReady && !g_stwFault ? (int)g_stwMode : STW_OFF; }  // may the eye stay past a wall now
// CamFrame's eye (NULL: this tick shows another camera, or first person); how far from the shoulder it stands, how far the first wall, and its plane
static void StwNoteEye(const float *eye, float back, float wall, const float *plane)
{
    g_stwCam[1] = g_stwCam[0];
    g_stwCam[0].ok = eye != NULL;
    if (!eye) return;
    memcpy(g_stwCam[0].eye, eye, sizeof g_stwCam[0].eye);
    memcpy(g_stwCam[0].plane, plane, sizeof g_stwCam[0].plane);
    g_stwCam[0].back = back, g_stwCam[0].wall = wall;
}
static int StwShown(const float *eye)  // the drawn camera is ours: it stands near one of the last two eyes
{
    int k;
    for (k = 0; k < 2; ++k)
        if (g_stwCam[k].ok && fabsf(eye[0] - g_stwCam[k].eye[0]) + fabsf(eye[1] - g_stwCam[k].eye[1]) + fabsf(eye[2] - g_stwCam[k].eye[2]) <= 300.0f) return 1;
    return 0;
}

// ---------------------------------------------------------------- the picture
// Spirit Vision and Memo Sketch draw a line at every edge of the picture: dots would be a cloud of lines there, so a group goes at once, half way
static int StwLook(void) { const int l = HbThemeLookNow(); return l == HBT_SPIRIT || l == HBT_SKETCH; }
static void StwRoomNote(DWORD room)
{
    if (room == g_stwRoom) return;
    if (g_stwRoomFrames && LogQuota(&g_stwRoomQ, 200))
        LogV("see through walls: room %lu:%lX: %d picture(s) with the eye behind a wall, at most %d part(s) opened in one", g_stwRoom >> 16,
             g_stwRoom & 0xFFFF, g_stwRoomFrames, g_stwRoomCut);
    g_stwRoom = room, g_stwRoomCut = g_stwRoomFrames = 0;
}
static int StwDevReady(void *dev);
#include "walls_world.inc"
static void StwFrame(void *dev, const BYTE *cam, const float *m)  // m: world -> clip, y up
{
    const float *const feet = STW_PLACE, *const eye = (const float *)(cam + 0x30);
    const int fresh = g_stwF.frame != g_fxFrame;
    const int blocked = g_stwCam[0].ok && StwBlocked(g_stwCam[0].back, g_stwCam[0].wall);
    __int64 now = 0, hz = 0;
    float dt = 0.0f, x, y, w;
    Viewport8 vp;
    SeeView *const v = &g_stwF.v;
    int k;
    g_stwF.frame = g_fxFrame, g_stwF.act = g_stwF.view = g_stwF.fromOk = 0;
    StlFrame(dev, 0, 0);  // v3.91.3 WALL
    memcpy(g_stwF.m, m, sizeof g_stwF.m), memcpy(g_stwF.feet, feet, sizeof g_stwF.feet);
    if (fresh) g_stwF.cuts = 0;
    if (!StwShown(eye) || !_finite(feet[0] + feet[1] + feet[2])) return;  // a cut-scene, a fixed view, first person, Room 302, a peephole
    if (!StwMatOk(m, (const float *)cam)) {
        static int s_n;
        if (++s_n == 300) LogAnomaly("see through walls", "the camera's matrix does not match the shoulder camera (300 pictures): nothing opens, and the camera "
                                     "keeps in front of walls");
        if (s_n >= 300) g_stwReady = 0;
        return;
    }
    if (FAILED(((Viewport_t)VT(dev, VT_GETVP))(dev, &vp)) || vp.w < 16 || vp.h < 16) return;
    if (!StwDevReady(dev) || !StwInvert(m, g_stwF.inv)) return;
    if (fresh) {
        StwRoomNote(*(volatile const DWORD *)0xFD5A90 << 16 | (*(volatile const DWORD *)0xFD5A94 & 0xFFFF));
        QueryPerformanceCounter((LARGE_INTEGER *)&now);  // (real time: it also moves while the game stands in the floating menu)
        QueryPerformanceFrequency((LARGE_INTEGER *)&hz);
        dt = hz > 0 ? (float)((double)(now - g_stwT) / (double)hz) : 0.0f;
        g_stwT = now;
        if (blocked) ++g_stwRoomFrames;
        if ((DWORD)(g_fxFrame - g_stwF.on) > 5u && g_fxEndPhase != 2) ShowForget(&g_stwShow);  // the view was away (v3.102.0 FLICK: behind a menu's photo it was not: an opened wall stays open)
        g_stwF.on = g_fxFrame;
    }
    g_stwF.vp[0] = (float)vp.x, g_stwF.vp[1] = (float)vp.y, g_stwF.vp[2] = (float)vp.w, g_stwF.vp[3] = (float)vp.h;
    g_stwF.high = TpPeOn() == 1 ? STW_TALL_EILEEN : STW_TALL_HENRY;
    for (k = 0; k < 3; ++k) g_stwF.eye[k] = eye[k], g_stwF.chest[k] = feet[k];
    g_stwF.chest[1] -= STW_CHEST;
    g_stwF.blocked = blocked;
    if (blocked) {
        float at[3];
        memcpy(g_stwF.wall, g_stwCam[0].plane, sizeof g_stwF.wall);
        g_stwF.fromOk = StwOpening(g_stwF.wall, g_stwF.chest, eye, at);
        g_stwF.eyeIn = NwSolid(NULL, eye[0], eye[1], eye[2]) != 1;
    }
    g_stwF.view = 1;
    if (!StwWorldReady(fresh)) {  // the room's copy is being made (the first pictures after a door: nothing opens yet), or cannot be: the eye keeps in front of walls
        if (g_stwWorld.state == STWW_NO || g_stwWorld.pictures > 60) g_stwReady = 0;
        return;
    }
    g_stwReady = 1;
    StwThings();
    for (k = 0; k < 3; ++k) v->right[k] = ((const float *)cam)[k], v->down[k] = ((const float *)cam)[4 + k], v->fwd[k] = ((const float *)cam)[8 + k], v->eye[k] = eye[k], v->feet[k] = feet[k];
    x = sqrtf(m[0] * m[0] + m[4] * m[4] + m[8] * m[8]), y = sqrtf(m[1] * m[1] + m[5] * m[5] + m[9] * m[9]), w = sqrtf(m[3] * m[3] + m[7] * m[7] + m[11] * m[11]);
    v->kx = x > 0.0f ? w / x : 0.0f, v->ky = y > 0.0f ? w / y : 0.0f, v->high = g_stwF.high;
    if (!SeeAimAt(v, kStwWide[g_stwMode])) return;  // too near, or she is not before the eye
    g_stwF.look = StwLook();
    g_stwF.act = ShowStep(&g_stwWorld.w, v, &g_stwShow, g_stwWorld.grp, g_stwWorld.ng, g_stwMode == STW_WIDE, dt);
    StlFrame(dev, g_stwF.act, g_stwF.look);  // v3.91.3 WALL
}

// ---------------------------------------------------------------- the device
static const DWORD kStwRs[] = { 7 /*ZENABLE*/, 14 /*ZWRITEENABLE*/, 15 /*ALPHATESTENABLE*/, 22 /*CULLMODE*/, 23 /*ZFUNC*/, 24 /*ALPHAREF*/, 25 /*ALPHAFUNC*/,
                               27 /*ALPHABLENDENABLE*/, 28 /*FOGENABLE*/, 9 /*SHADEMODE*/, 128 /*WRAP0*/, 137 /*LIGHTING*/, 168 /*COLORWRITEENABLE*/,
                               52 /*STENCILENABLE*/, 53 /*FAIL*/, 54 /*ZFAIL*/, 55 /*PASS*/, 56 /*FUNC*/, 57 /*REF*/, 58 /*MASK*/, 59 /*WRITEMASK*/ };
static const DWORD kStwTss[][3] = { { 0, 1 /*COLOROP*/, 2 }, { 0, 2 /*COLORARG1*/, 0 }, { 0, 4 /*ALPHAOP*/, 7 /*ADD*/ }, { 0, 5 /*ALPHAARG1*/, 2 /*TEXTURE*/ },
                                   { 0, 6 /*ALPHAARG2*/, 0 /*DIFFUSE*/ }, { 0, 11 /*TEXCOORDINDEX*/, 0 }, { 0, 13 /*ADDRESSU*/, 1 /*WRAP*/ }, { 0, 14, 1 },
                                   { 0, 16 /*MAGFILTER*/, 1 /*POINT*/ }, { 0, 17, 1 }, { 0, 18 /*MIPFILTER*/, 0 }, { 0, 24 /*TRANSFORM*/, 0 },
                                   { 1, 1, 1 /*DISABLE*/ }, { 1, 4, 1 } };
enum { STW_NRS = sizeof kStwRs / sizeof kStwRs[0], STW_NTSS = sizeof kStwTss / sizeof kStwTss[0], STW_ST = 13 /* kStwRs' first stencil state */ };
enum { STWD_MARK, STWD_ERASE };
#define STW_SETRS(d, s, v) (((SpSetRS_t)VT(d, SPV_SETRS))(d, s, v))
#define STW_GETRS(d, s, v) (((SpGetRS_t)VT(d, SPV_GETRS))(d, s, v))
// The pattern into our stencil bit, or out of it. Every state touched is read first and put back. 0 = not drawn.
static int StwDraw(void *dev, int what, const SpVtx *v)  // two triangles
{
    const DWORD set[STW_NRS] = { 0, 0, 1, 1 /*NONE*/, 8 /*ALWAYS*/, 255, 7 /*GREATEREQUAL*/, 0, 0, 2 /*GOURAUD*/, 0, 0, 0,
                                1, 1 /*KEEP*/, 1, what == STWD_MARK ? 3u /*REPLACE*/ : 2u /*ZERO*/, 8 /*ALWAYS*/, STW_BIT, 0xFF, STW_BIT };
    DWORD rs[STW_NRS], tss[STW_NTSS], vs = 0, ps = 0;
    void *oldTex = NULL, *oldVb = NULL;
    UINT stride = 0;
    int i, ok = 0;
    for (i = 0; i < STW_NRS; ++i)
        if (FAILED(STW_GETRS(dev, kStwRs[i], &rs[i]))) return 0;  // (nothing set yet)
    for (i = 0; i < STW_NTSS; ++i)
        if (FAILED(((SpGetTSS_t)VT(dev, SPV_GETTSS))(dev, kStwTss[i][0], kStwTss[i][1], &tss[i]))) return 0;
    if (FAILED(((SpGetDW_t)VT(dev, SPV_GETVS))(dev, &vs)) || FAILED(((SpGetDW_t)VT(dev, SPV_GETPS))(dev, &ps))) return 0;
    if (FAILED(((SpGetTex_t)VT(dev, SPV_GETTEX))(dev, 0, &oldTex))) return 0;                     // AddRef'd
    if (FAILED(((SpGetStream_t)VT(dev, SPV_GETSTREAM))(dev, 0, &oldVb, &stride))) oldVb = NULL;  // AddRef'd
    __try {
        for (i = 0; i < STW_NRS; ++i) STW_SETRS(dev, kStwRs[i], set[i]);
        for (i = 0; i < STW_NTSS; ++i) ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, kStwTss[i][0], kStwTss[i][1], kStwTss[i][2]);
        ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
        ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);  // XYZRHW | DIFFUSE | TEX1
        ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, g_stwTex);
        ok = SUCCEEDED(((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, 2, v, sizeof(SpVtx)));
    } __finally {  // (also when the device faults in it: StwDip takes the fault, the game goes on with its own states)
        ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, oldTex);
        if (oldVb) {
            ((SpSetStream_t)VT(dev, SPV_SETSTREAM))(dev, 0, oldVb, stride);
            ((Release_t)VT(oldVb, VT_RELEASE))(oldVb);
        }
        if (oldTex) ((Release_t)VT(oldTex, VT_RELEASE))(oldTex);
        ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, vs);
        ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, ps);
        for (i = 0; i < STW_NTSS; ++i) ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, kStwTss[i][0], kStwTss[i][1], tss[i]);
        for (i = STW_NRS - 1; i >= 0; --i) STW_SETRS(dev, kStwRs[i], rs[i]);
    }
    return ok;
}
// the pattern over a place of the picture (in: x0, y0, x1, y1, -1 .. 1, y up), so thick (0 .. 255)
static void StwQuad(SpVtx *o, const float *in, int thick)
{
    static const BYTE kX[6] = { 0, 1, 0, 1, 1, 0 }, kY[6] = { 0, 0, 1, 0, 1, 1 };
    int i;
    for (i = 0; i < 6; ++i, ++o) {
        const float x = in[kX[i] ? 2 : 0], y = in[kY[i] ? 1 : 3];
        o->x = floorf(g_stwF.vp[0] + (0.5f + 0.5f * x) * g_stwF.vp[2]) - 0.5f, o->y = floorf(g_stwF.vp[1] + (0.5f - 0.5f * y) * g_stwF.vp[3]) - 0.5f, o->z = 0.0f, o->rhw = 1.0f;
        o->c = (DWORD)thick << 24, o->u = (o->x + 0.5f) * 0.125f, o->v = (o->y + 0.5f) * 0.125f;  // one texel of the 8 x 8 tile a pixel
    }
}
static void StwSplitsFree(void);
static void StwTexFree(void)  // the pattern of an older device (guarded as dof.inc DofFreeOld: forgotten if already gone)
{
    void *const t = g_stwTex;
    g_stwTex = NULL;  // (first: a fault never brings us back to it)
    __try {
        if (t) ((Release_t)VT(t, VT_RELEASE))(t);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        static int s_said;
        if (!s_said++) Log("see through walls: a pattern of an older Direct3D device was gone already: forgotten (logged once)");
    }
}
static int StwDevReady(void *dev)  // 1 = this device can do it
{
    void *ds = NULL;
    FxSurfDesc8 z;
    int x, y;
    if (dev != g_stwDev) {
        g_stwDev = dev, g_stwDevOk = 1;
        StwTexFree();
        StwSplitsFree();
        StwFigIbFree();  // v3.95.1 WALL2
        StlFree();  // v3.91.3 WALL
    }
    if (!g_stwDevOk) return 0;
    // (each picture that needs it: a Reset may change the format)
    memset(&z, 0, sizeof z);
    if (FAILED(((GetSurf_t)VT(dev, DOFVT_GETDS))(dev, &ds)) || !ds) return 0;
    if (FAILED(((FxGetDesc_t)VT(ds, 8))(ds, &z))) z.fmt = 0;
    ((Release_t)VT(ds, VT_RELEASE))(ds);
    if (DofStencil8(z.fmt) != 1) {
        char s[96];
        sprintf_s(s, sizeof s, "the depth buffer (%s) has no 8 stencil bits", DofFmtName(z.fmt));
        StwDie(s);
        return 0;
    }
    if (!g_stwTex) {
        struct { int pitch; BYTE *bits; } lr;
        void *t = NULL;
        if (FAILED(((SpCreateTex_t)VT(dev, SPV_CREATETEX))(dev, 8, 8, 1, 0, 21 /*A8R8G8B8*/, 1 /*MANAGED: it outlives a Reset*/, &t)) || !t) {
            StwFail("the 8 x 8 pattern could not be made");
            return 0;
        }
        if (FAILED(((SpLock_t)VT(t, 16))(t, 0, &lr, NULL, 0))) {
            ((Release_t)VT(t, VT_RELEASE))(t);
            StwFail("the 8 x 8 pattern could not be written");
            return 0;
        }
        for (y = 0; y < 8; ++y)
            for (x = 0; x < 8; ++x) ((DWORD *)(lr.bits + y * lr.pitch))[x] = (DWORD)StwThreshold(x, y) << 24;
        ((SpUnlock_t)VT(t, 17))(t, 0);
        g_stwTex = t;
    }
    return 1;
}

#include "walls_layer.inc"  // v3.91.3 WALL

// ---------------------------------------------------------------- one part
static struct { StwPart *room; int level, big; float lo[3], hi[3]; } g_stwPart;  // the part at hand: the room's (its groups say what goes), or a thing: how far it is gone, its box
static int StwEff(int level) { return g_stwF.look ? level >= 128 ? 255 : 0 : level; }  // (Spirit Vision, Memo Sketch: at once)
static int StwPartLevel(const BYTE *part)  // the part at hand -> g_stwPart; how far it (or the first of its groups that goes) is gone
{
    int k;
    g_stwPart.level = g_stwPart.big = 0, g_stwPart.room = StwPartOf(part);
    if (g_stwPart.room) {
        const StwPart *const q = g_stwPart.room;
        for (k = 0; k < q->runs && !g_stwPart.level; ++k) g_stwPart.level = StwEff(ShowLevel(&g_stwShow, g_stwWorld.grp, q->run[k].group));
    } else g_stwPart.level = StwEff(StwThingLevel(part, g_stwPart.lo, g_stwPart.hi, &g_stwPart.big)), g_stwPart.big = StwEff(g_stwPart.big);
    return g_stwPart.level;
}
// v4.1.0 SPOTS: a group that one of these triangles belongs to is gone or on its way (ord: their numbers among the triangles of the room part's strip)
// v4.4.0 LOOSE: a part that is not the room's own is a thing: it goes as a whole, and its paint with it
static int StwTrisGone(const BYTE *part, const int *ord, int n)
{
    const StwPart *q;
    int i, was = -1;
    if (!g_stwIn || g_stwFault || !g_stwF.act || g_stwF.frame != g_fxFrame) return 0;
    if (!(q = StwPartOf(part))) {
        float lo[3], hi[3];
        return StwEff(StwThingLevel(part, lo, hi, &i)) != 0;
    }
    if (!q->runs) return 0;
    for (i = 0; i < n; ++i) {
        const int g = ord[i] < q->nt ? g_stwWorld.of[q->first + ord[i]] : was;
        if (g != was && StwEff(ShowLevel(&g_stwShow, g_stwWorld.grp, g))) return 1;
        was = g;
    }
    return 0;
}
static int StwWants2(const BYTE *part)
{
    void *const dev = DEV;
    const BYTE *const cam = STW_CAMERA;
    float m[16];
    int k;
    if (!dev || !cam) return 0;
    memcpy(m, cam + 0x240, sizeof m);
    for (k = 1; k < 16; k += 4) m[k] = -m[k];  // the drawer turns y over behind this
    if (g_stwF.frame != g_fxFrame || memcmp(g_stwF.m, m, sizeof m) || memcmp(g_stwF.feet, STW_PLACE, sizeof g_stwF.feet)) StwFrame(dev, cam, m);
    if (!g_stwF.view) return 0;
    StwThingSeen(part);
    if (!g_stwF.act) return 0;
    if (!StwPartLevel(part)) return 0;
    if (++g_stwF.cuts > g_stwRoomCut) g_stwRoomCut = g_stwF.cuts;
    return 1;
}
static int StwWants(const BYTE *part)  // 1 = something of this part goes, 0 = the game's own draw
{
    if (g_stwBusy || g_stwFault) return 0;
    if (g_dofHfGameHeld && (!g_stlOn || !g_stwIn || !g_stwF.act || g_stwF.frame != g_fxFrame)) return 0;  // (dof.inc draws the lists again for the walls' depth: whole ...
    __try {
        return g_dofHfGameHeld ? StwPartLevel(part) != 0 : StwWants2(part);  // ... v3.91.3 WALL: but what goes in this picture gets no depth there either)
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        static int s_n;
        g_stwF.act = g_stwF.view = g_stwReady = 0;
        StwWorldDrop();  // (a door's next room while it is read in: the copy is made again)
        if (++s_n >= 10) StwDie("the tenth fault while working out what blocks the view");
        else if (LogQuota(&g_stwQ, 10)) Log("see through walls: a fault while working out what blocks the view (%d of 10): this picture stays whole", s_n);
        return 0;
    }
}
static struct { DWORD st[8]; void *ib; UINT base; int st_, ib_, mark; SpVtx v[6]; } g_stwKeep;  // the game's stencil states and indices; which of them are to go back; a mark stands
static int StwTest(void *dev)  // only beside the mark; nothing is written to the stencil. 0 = refused
{
    const DWORD set[8] = { 1, 1 /*KEEP*/, 1, 1, 6 /*NOTEQUAL*/, STW_BIT, STW_BIT, 0 };
    int i;
    for (i = 0; i < 8; ++i) if (FAILED(STW_GETRS(dev, kStwRs[STW_ST + i], &g_stwKeep.st[i]))) return 0;
    g_stwKeep.st_ = 1;
    for (i = 0; i < 8; ++i) STW_SETRS(dev, kStwRs[STW_ST + i], set[i]);
    return 1;
}
static void StwBack(void *dev)  // the stencil states as they were, the mark gone
{
    int i;
    if (g_stwKeep.st_) for (g_stwKeep.st_ = 0, i = 7; i >= 0; --i) STW_SETRS(dev, kStwRs[STW_ST + i], g_stwKeep.st[i]);
    if (g_stwKeep.mark) {
        if (++g_stwKeep.mark > 3) return;  // (a fault in the eraser: once more on the way out)
        if (!StwDraw(dev, STWD_ERASE, g_stwKeep.v)) StwFail("the pattern's mark could not be taken away");
        g_stwKeep.mark = 0;
    }
}
static int StwVeil(void *dev, const float *lo, const float *hi, int level)  // the pattern over this box; what is drawn now goes beside it. 0 = could not
{
    float in[4];
    StwPlaceOf(lo, hi, in);
    StwQuad(g_stwKeep.v, in, level);
    g_stwKeep.mark = 1;  // (first: half a mark is taken away, too)
    if (StwDraw(dev, STWD_MARK, g_stwKeep.v) && StwTest(dev)) return 1;
    StwFail("the pattern could not be drawn");
    StwBack(dev);
    return 0;
}
static void StwDrawBack(void *dev)  // every way out: all as the game had it
{
    StwBack(dev);
    if (g_stwKeep.ib_) {
        g_stwKeep.ib_ = 0;
        ((DofSetIdx_t)VT(dev, STWV_SETIDX))(dev, g_stwKeep.ib, g_stwKeep.base);
        if (g_stwKeep.ib) ((Release_t)VT(g_stwKeep.ib, VT_RELEASE))(g_stwKeep.ib);  // (GetIndices AddRef'd)
        g_stwKeep.ib = NULL;
    }
}
// What stays of a part's groups (their levels: g_stwWorld.now_), from our sorted list; the rest late, or in the pattern. 1 = done; 0 = the whole part is still to be drawn
// (v3.95.1 WALL2: a function of its own, for walls that are a figure too)
static int StwRunsDraw(void *dev, const StwRun *run, int n, void *ib, UINT nv)
{
    const StwDip_t dip = (StwDip_t)VT(dev, STWV_DIP);
    int i, k, all = 1;
    for (i = 0; i < n; ++i) if (g_stwWorld.now_[i] < 255) all = 0;
    if (FAILED(((DofGetIdx_t)VT(dev, STWV_GETIDX))(dev, &g_stwKeep.ib, &g_stwKeep.base))) return all;
    g_stwKeep.ib_ = 1;
    if (FAILED(((DofSetIdx_t)VT(dev, STWV_SETIDX))(dev, ib, 0))) return all;
    for (i = 0; i < n; i = k) {  // what stays; neighbours in one draw
        int c = 0;
        for (k = i; k < n && !g_stwWorld.now_[k]; ++k) c += run[k].n;
        if (c && FAILED(dip(dev, 4 /*TRIANGLELIST*/, 0, nv, 3u * (UINT)run[i].at, (UINT)c))) {
            StwFail("the device refused the sorted part");
            return 0;
        }
        if (k == i) ++k;
    }
    if (g_stlOn) {  // v3.91.3 WALL: the rest late, as one faint layer; what cannot be written down is gone
        const float *const lamp = DrkLampAt();
        if (!g_dofHfGameHeld && StlTake(dev, 4, 0, nv))
            for (i = 0; i < n; ++i)
                if (g_stwWorld.now_[i]) {  // v3.109.0 WALLS: less of it close to the eye, and nothing of a black one
                    const float pane = DrkPane(lamp ? ShowLitOf(g_stwWorld.grp, run[i].group, g_stwF.eye, lamp) : 1.0f);
                    StlPiece(3u * (UINT)run[i].at, (UINT)run[i].n, StlStays(g_stwWorld.now_[i], ShowBig(&g_stwShow, g_stwWorld.grp, run[i].group), ShowNearOf(g_stwWorld.grp, run[i].group, g_stwF.eye) * pane));
                }
        return 1;
    }
    for (i = 0; i < n; ++i) {  // what is on its way: all groups that are equally far (sixteen steps) together
        const int l = g_stwWorld.now_[i];
        int bad = 0;
        float lo[3] = { 1e30f, 1e30f, 1e30f }, hi[3] = { -1e30f, -1e30f, -1e30f };
        if (!l || l == 255) continue;
        for (k = i; k < n; ++k)
            if (g_stwWorld.now_[k] >> 4 == l >> 4 && g_stwWorld.now_[k] != 255) {
                const Group *const g = &g_stwWorld.grp[run[k].group];
                int a;
                for (a = 0; a < 3; ++a) lo[a] = g->lo[a] < lo[a] ? g->lo[a] : lo[a], hi[a] = g->hi[a] > hi[a] ? g->hi[a] : hi[a];
            }
        (void)StwVeil(dev, lo, hi, l);  // (refused: they stand whole in this picture)
        for (k = i; k < n; ++k) {
            int c = 0, a = k;
            for (; k < n && g_stwWorld.now_[k] >> 4 == l >> 4 && g_stwWorld.now_[k] != 255; g_stwWorld.now_[k++] = 0) c += run[k].n;
            if (c && FAILED(dip(dev, 4, 0, nv, 3u * (UINT)run[a].at, (UINT)c))) bad = 1;
        }
        StwBack(dev);
        if (bad) {
            StwFail("the device refused a part on its way");
            return 0;
        }
    }
    return 1;
}
// 1 = the part is drawn (or nothing of it is left), 0 = the game's own draw of the whole part: nothing of ours yet, or the device refused one of our
// pieces (what is drawn already is drawn over at the same depth; no piece is ever missing)
static int StwDrawPart(void *dev, DWORD type, UINT low, UINT nv, UINT at, UINT prims)
{
    StwPart *const q = g_stwPart.room;
    const StwSplit *s;
    int i, all = 1, faint = 0;
    memset(&g_stwKeep, 0, sizeof g_stwKeep);
    if (!q) {  // a thing: all of it
        if (g_stlOn) {  // v3.91.3 WALL
            const float *const lamp = DrkLampAt();
            const float pane = DrkPane(lamp ? ShowLitBox(g_stwPart.lo, g_stwPart.hi, g_stwF.eye, lamp) : 1.0f);  // v3.109.0 WALLS
            const int a = StlStays(g_stwPart.level, g_stwPart.big, ShowNearBox(g_stwPart.lo, g_stwPart.hi, g_stwF.eye) * pane);
            if (a && !g_dofHfGameHeld && StlTake(dev, type, low, nv)) StlPiece(at, prims, a);
            return 1;
        }
        if (g_stwPart.level >= 255) return 1;
        if (!StwVeil(dev, g_stwPart.lo, g_stwPart.hi, g_stwPart.level)) return 0;
        if (SUCCEEDED(((StwDip_t)VT(dev, STWV_DIP))(dev, type, low, nv, at, prims))) return 1;
        StwFail("the device refused a thing on its way");
        return 0;
    }
    for (i = 0; i < q->runs; ++i) {
        const int l = g_stwWorld.now_[i] = (BYTE)StwEff(ShowLevel(&g_stwShow, g_stwWorld.grp, q->run[i].group));
        if (l < 255) all = 0;
        else if (g_stlOn && !g_dofHfGameHeld && ShowBig(&g_stwShow, g_stwWorld.grp, q->run[i].group)) faint = 1;
    }
    if (all && !faint) return 1;
    if (type != 5 || low || at) return all;
    if (!(s = StwSplitOf(dev, q, nv, prims + 2))) return all;
    return StwRunsDraw(dev, s->run, q->runs, s->ib, nv);
}
// Both stubs: the game draws a part. The game's own draw runs outside our __try: its own faults stay the game's.
static HRESULT __stdcall StwDip(const BYTE *part, void *dev, DWORD type, UINT low, UINT nv, UINT at, UINT prims)
{
    int done = 0;
    if (StwWants(part)) {
        g_stwLamp = g_stwFaded && !g_dofHfGameHeld ? g_stwFaded(part, g_stwPart.room != NULL) : 0;  // v3.92 L6
        g_stwBusy = 1;
        __try {
            __try {
                done = StwDrawPart(dev, type, low, nv, at, prims);
            } __finally {
                StwDrawBack(dev);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            done = 0;
            StwDie("a fault while a part was drawn");
        }
        g_stwBusy = 0;
        if (done && g_stwF.blocked) {
            static int s_said;
            if (!s_said) {
                s_said = 1;
                Log("see through walls: first wall in the way (room %lu:%lX): the eye %.0f from the shoulder, the wall %.0f; %d of %d group(s) go, %d line(s) asked",
                    g_stwRoom >> 16, g_stwRoom & 0xFFFF, g_stwCam[0].back, g_stwCam[0].wall, g_stwShow.n, g_stwWorld.ng - 1, g_stwShow.rays);
            }
        }
    }
    return done ? 0 : ((StwDip_t)VT(dev, STWV_DIP))(dev, type, low, nv, at, prims);
}

#include "walls_fig.inc"  // v3.95.1 WALL2: walls that are a figure

// ---------------------------------------------------------------- "is it in sight" (Item Shine, the enemy bars, Thermal Vision's prints)
// Those tests cast a ray from the eye. While the eye stands past a wall they start from the opening instead (her side of the wall).
// *both = the eye itself also stands in the room's open space (past a pillar): what either of the two sees is in sight. Outside the room
// the eye's own ray says nothing (the query finds no wall for a start inside solid space).
static const float *StwSightFrom(const float *eye, int *both)
{
    static float s_from[4];
    const LONG age = g_fxFrame - g_stwF.frame;
    *both = 0;
    // (a test may run a picture or two after the one worked out: the eye has moved a little: the place is taken from this eye)
    if (!g_stwIn || !g_stwF.fromOk || age < 0 || age > 2 || eye == s_from || !(CamDist2(eye, g_stwF.eye) < 3600.0f)) return eye;
    if (!StwOpening(g_stwF.wall, g_stwF.chest, eye, s_from)) return eye;
    *both = g_stwF.eyeIn;
    return s_from;
}

// ---------------------------------------------------------------- the setting, the tick, the Options row
static void StwReadIni(int atInit)  // camera.inc CamReadIni
{
    char b[32];
    int known, v, k, missing = 0;
    if (atInit) {
        char was[8];
        missing = !g_iniFallback && !GetPrivateProfileStringA("Camera", "SeeThrough", "", was, sizeof was, g_iniPath);
        IniStr("Camera", "SeeThrough", b, sizeof b);
        k = GetPrivateProfileIntA("Camera", "SeeThroughFaint", 25, g_iniPath);  // v3.91.3 WALL (hidden): percent of a wall that stay, 0 = it goes completely
        g_stlFaint = g_iniFallback ? 25 : k < 0 ? 0 : k > 60 ? 60 : k;
    } else if (g_iniFallback) return;
    else GetPrivateProfileStringA("Camera", "SeeThrough", kStwName[g_stwMode], b, sizeof b, g_iniPath);
    v = StwModeOfText(b, &known);
    if (!known && (atInit || v != (int)g_stwMode)) Log("camera: [Camera] SeeThrough=%s is not Off, Small or Wide: Wide", b);
    if (missing) Log("camera: See Through Walls is new and starts at Wide for everybody, also after an update ([Camera] SeeThrough); no other setting changed");
    if (v != (int)g_stwMode) {
        if (!atInit) LogV("camera: [Camera] SeeThrough read again: %s", kStwName[v]);
        if (!atInit && g_snapOn) g_stwSnapMode = v;
        InterlockedExchange(&g_stwMode, v);
        if (!atInit) StwApply();
    }
    if (atInit && g_frameMode) Log("camera: See Through Walls does nothing with [Window] FrameMode=1");
}
static void StwSet(int v, const char *from)
{
    const LONG was = g_stwMode;
    if (v < 0 || v >= STW_MODES || v == (int)was) return;
    InterlockedExchange(&g_stwMode, v);
    StwApply();
    g_cam.see = StwCamMode() ? v : STW_OFF;
    ++g_cam.seeSeq;  // the floating menu's standing picture: the camera runs again (menulive.inc MfCamRefresh compares g_cam)
    if (!g_iniFallback && !WritePrivateProfileStringA("Camera", "SeeThrough", kStwName[v], g_iniPath))
        Log("camera: [Camera] SeeThrough=%s applies now but could not be saved in SH4Refined.ini (error %lu)", kStwName[v], GetLastError());
    else
        Log("camera: [Camera] SeeThrough=%s (was %s; %s)", kStwName[v], kStwName[was], from);
}
static void StwTick(void)  // camera.inc CamTick (inside its __try)
{
    static DWORD s_t;
    const DWORD now = GetTickCount();
    StwApply();
    if (g_stwIn && now - s_t >= 5000) {  // as CamIntegrity
        s_t = now;
        if (!StwSiteOurs(0) || !StwSiteOurs(1) || !StwOuterStock(0) || !StwOuterStock(1)) {
            LogAnomaly("see through walls", "0042490E / 00424915 / 004246A2 / 004247E6 were rewritten by another mod: off for this session");
            g_stwRefused = 1;
            StwApply();
        }
    }
}
static DWORD g_stwIds[STW_MODES], g_stwLine[STW_MODES];
static void StwIdsMake(void)
{
    static int s_made;
    if (s_made) return;
    g_stwIds[0] = (DWORD)Ol4Add(OLW_STEERING_SEE_THROUGH_WALLS_V_OFF), g_stwLine[0] = (DWORD)Ol4Add(OLW_STEERING_SEE_THROUGH_WALLS_VD_OFF);
    g_stwIds[1] = (DWORD)Ol4Add(OLW_STEERING_SEE_THROUGH_WALLS_V_SMALL), g_stwLine[1] = (DWORD)Ol4Add(OLW_STEERING_SEE_THROUGH_WALLS_VD_SMALL);
    g_stwIds[2] = (DWORD)Ol4Add(OLW_STEERING_SEE_THROUGH_WALLS_V_WIDE), g_stwLine[2] = (DWORD)Ol4Add(OLW_STEERING_SEE_THROUGH_WALLS_VD_WIDE);
    s_made = 1;
}
static int StwDead(void) { return g_stwFault || g_stwRefused || g_frameMode; }
static int StwGrey(void) { return OlCamGrey(OL_CAM_TURN) || StwDead(); }
static int __cdecl StwIn(BYTE *c, int k)
{
    int v;
    (void)c, (void)k;
    if (StwGrey()) return GreyRowBuzz();
    v = StepValue((int)g_stwMode, STW_MODES);
    if (v >= 0) StwSet(v, "Options");
    return 0;
}
static int __cdecl StwGet(void) { return (int)g_stwMode; }
static int __cdecl StwDesc(void)
{
    StwIdsMake();
    if (OlCamGrey(OL_CAM_TURN)) return OlCamDesc(OL_CAM_TURN);
    return StwDead() ? Ol4Add(OLW_OFF_SESSION) : (int)g_stwLine[g_stwMode];
}
static void StwFillRow(DWORD *r, int label)  // layout.inc OlSrcNew: OLS_SEETHRU
{
    StwIdsMake();
    FillRow(r, StwIn, StwGet, g_stwIds, STW_MODES, label, StwDesc);
}
static int StwRowChanged(void) { return g_snapOn && g_stwMode != g_stwSnapMode; }
static void StwSnapshot(void) { g_stwSnapMode = g_stwMode; }                                        // camera.inc CamSnapshot
static void StwDiscard(void) { if (g_snapOn) StwSet((int)g_stwSnapMode, "Options: No at the exit"); }  // camera.inc CamDiscard
static int StwLkGrey(int page, int row)  // look.inc LkRowGrey: drawn grey
{
    const DWORD *t;
    if ((unsigned)page >= LP_MAX || !g_lpTable[page] || (unsigned)row >= (unsigned)g_lpCount[page]) return 0;
    t = g_lpTable[page] + 7 * row;
    return t[0] == (DWORD)(ULONG_PTR)StwIn && StwGrey();
}
