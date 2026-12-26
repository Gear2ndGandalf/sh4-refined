// ================================================================ v3.89 W: See Through Walls ([Camera] SeeThrough = Off / Small / Wide)
// Made anew in v3.91 WALLS. The user: parts of the map came and went, a black oval stood round Eileen: "Make 1 to 1 like the Cheat Tables
// version". The pure rules: walls_sim.h (test\walls_sim_test.c). Included by sh4windowmod.c after hud.inc (it asks hudbars.inc HbThemeLookNow,
// dof.inc's walls' depth fill, camera.inc, noclip_world.h) and before look.inc / layout.inc / menurows.inc.
//
// Sites (GOG v7, two 5-byte calls in the map drawer 0x424830, the part in ebx):
//   0x42490E `E8 6D FC FF FF` (call 424580, a part without lights) and 0x424915 `E8 B6 FD FF FF` (call 4246D0, a lit part) -> our stubs.
// They are in only while the row is Small or Wide, SH4 Refined's shoulder camera owns the view and it is on; else the game's bytes stand
// there. Other bytes there (another mod, for example the cheat table) = nothing is patched, one log line, and the eye keeps the old rule.
//
// v3.91.1 SEE: what opens is no longer all before one endless plane (things on its far side stayed solid, far walls on its near side went: the user's
// Subway). Our copy of the room's triangles (StwWorld) is asked which surfaces hide the place she is in: walls_see.h.
//
// A picture: the first part drawn works out the opening (StwFrame): a grid of cells over her, and in each cell up to four planes, and one more over
// her body: what lies before one of them goes. Cells with the same planes are one set. Every part that comes through the two calls (the room, doors, items, furniture, story things;
// characters do not come this way) is asked by its box (SeeReach). One that reaches into a set before its planes is drawn by the game's own function
// 1 + n times:
//   1. the cells of the n sets are marked in stencil bit 0x80, in a fine pattern while they open and at the rim; the part goes on beside the marks;
//   2. for each set: only its marks, and only what lies behind its planes (user clip planes). Then the mark is taken away and every state goes back.
// No other pixel is ever written. (The Darkness's own hook sits inside the game's two functions, so it runs every time.)
#include "walls_sim.h"
#include "walls_see.h"
static int DrkRoomStands(void);  // dark.inc

static volatile LONG g_stwMode = STW_WIDE;  // the row
static LONG g_stwSnapMode = STW_WIDE;       // as Options opened
static int g_stwIn;       // our calls stand at both sites
static int g_stwRefused;  // the bytes there are not the game's (or could not be written): off for this session
static int g_stwFault;    // a fault, a device without what it needs, 3 failed draws: off for this session
static int g_stwBusy;     // a part is being drawn in halves
static int g_stwReady;    // the draw side has been seen working (the eye may stand past a wall only then)
static int g_stwFails;    // failed draws
static struct { float eye[3], back, wall, plane[4]; int ok; } g_stwCam[2];  // CamFrame's last two eyes (the drawn camera is one tick late), and what
                                                                            // stands behind her: how far the eye, how far the first wall, its plane
static volatile LONG g_stwQ, g_stwRoomQ;

#define STW_BIT 0x80u
#define STW_VERTS (SEE_CELLS * 6)
#define STW_SETS ((1 << SEE_PLANES) - 1)
#define STW_MAT ((const float *)(ULONG_PTR)0xED8510)  // object -> clip of the list being drawn (a part's box is tested with it, as the game's own cull does)
#define STW_CAMERA (*(const BYTE *const volatile *)(ULONG_PTR)0xED83D0)  // the camera the lists are drawn with: +0 its rows right, down, forward, eye; +240 world -> clip, y down
#define STW_PARTMAT ((const float *)(ULONG_PTR)0xF28F00)  // the same for a part with a matrix number of its own (+18), set just before the call
#define STW_PLACE ((const float *)(ULONG_PTR)0x10A1B70)  // where the player stands (gumguard.inc)
#define STW_TALL_HENRY 330.0f   // standing, to the crown [inferred: his head bone stands at 292, hers at 280, and the crown about 38 above it]
#define STW_TALL_EILEEN 318.0f
typedef struct { int bits, at, n; float in[4]; } StwCellSet;  // the planes that hold in these cells, their corners in g_stwV, their place in the picture
static struct {
    LONG frame, on;            // g_fxFrame of the last picture worked out, and of the last one with a view
    int act, view, cuts;       // something is open in this picture; the view is ours; parts drawn in pieces so far
    float m[16], feet[3], high, eye[3], chest[3];  // what the view was made from
    double inv[16];            // clip space -> world
    float vp[4];
    int blocked, fromOk, eyeIn;  // a wall is nearer than the eye; the eye stands past it (StwOpening); it stands in the room's open space
    float wall[4];
    int look;
    SeeView v;
    float clip[SEE_PLANES][4];  // the planes in clip space
    StwCellSet set[STW_SETS];
    int sets;
} g_stwF = { -1, -1 };
static SeeCut g_stwCut;
static struct { int n, set[STW_SETS], all[STW_SETS]; } g_stwPart;  // the part at hand: the sets that take something of it (all: nothing is left of it there)
static int g_stwPlaneMax;        // clip planes of this device
static __int64 g_stwT;           // QueryPerformanceCounter of the last picture worked out
static void *g_stwTex, *g_stwDev;
static int g_stwDevOk;           // 1 eight stencil bits and a clip plane, 0 not (said once)
static SpVtx g_stwV[STW_VERTS];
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
static const struct { DWORD va; BYTE b[5]; } kStwSite[2] = { { 0x42490E, { 0xE8, 0x6D, 0xFC, 0xFF, 0xFF } }, { 0x424915, { 0xE8, 0xB6, 0xFD, 0xFF, 0xFF } } };
static DWORD g_stwFn[2] = { 0x424580, 0x4246D0 }, g_stwFnNow;
static struct { DWORD xdi, xsi, xbp, xsp, xbx, xdx, xcx, xax; } g_stwR;  // the registers at the call
static DWORD g_stwOutA, g_stwOutC, g_stwOutD, g_stwEsp, g_stwArgEsp, g_stwClean;
static __declspec(align(16)) BYTE g_stwFx[2][512];  // the SSE / x87 state at the call and after the game's function
static int __cdecl StwWants(const BYTE *part);
static void __cdecl StwCut(int lit);
// The game's part function once, as its caller called it: every register, and the 8 dwords above the return address again (whatever it
// takes there; INV_E does not say, so nothing is assumed). What it leaves in eax / ecx / edx / SSE and takes off the stack is kept.
static __declspec(naked) void StwCallPart(void)
{
    __asm {
        push ebp
        push ebx
        push esi
        push edi
        mov g_stwEsp, esp
        mov esi, g_stwR.xsp
        push dword ptr [esi + 32]
        push dword ptr [esi + 28]
        push dword ptr [esi + 24]
        push dword ptr [esi + 20]
        push dword ptr [esi + 16]
        push dword ptr [esi + 12]
        push dword ptr [esi + 8]
        push dword ptr [esi + 4]
        mov g_stwArgEsp, esp
        fxrstor g_stwFx
        mov eax, g_stwR.xax
        mov ecx, g_stwR.xcx
        mov edx, g_stwR.xdx
        mov ebx, g_stwR.xbx
        mov esi, g_stwR.xsi
        mov edi, g_stwR.xdi
        mov ebp, g_stwR.xbp
        call dword ptr [g_stwFnNow]
        mov g_stwOutA, eax
        mov g_stwOutC, ecx
        mov g_stwOutD, edx
        fxsave g_stwFx + 512
        mov eax, esp
        sub eax, g_stwArgEsp
        mov g_stwClean, eax
        mov esp, g_stwEsp
        pop edi
        pop esi
        pop ebx
        pop ebp
        ret
    }
}
#define STW_STUB(name, k, off)                                                                                          \
    static __declspec(naked) void name(void)                                                                           \
    {                                                                                                                  \
        __asm { fxsave g_stwFx }                                                                                        \
        __asm { pushfd }                                                                                               \
        __asm { pushad }                                                                                               \
        __asm { cld }                                                                                                  \
        __asm { push ebx }                                                                                             \
        __asm { call StwWants }                                                                                         \
        __asm { add esp, 4 }                                                                                           \
        __asm { test eax, eax }                                                                                        \
        __asm { jnz cut }                                                                                              \
        __asm { fxrstor g_stwFx }                                                                                       \
        __asm { popad }                                                                                                \
        __asm { popfd }                                                                                                \
        __asm { jmp dword ptr [g_stwFn + off] }                                                                         \
    __asm { cut: }                                                                                                     \
        __asm { popad }                                                                                                \
        __asm { popfd }                                                                                                \
        __asm { mov g_stwR.xdi, edi }                                                                                   \
        __asm { mov g_stwR.xsi, esi }                                                                                   \
        __asm { mov g_stwR.xbp, ebp }                                                                                   \
        __asm { mov g_stwR.xsp, esp }                                                                                   \
        __asm { mov g_stwR.xbx, ebx }                                                                                   \
        __asm { mov g_stwR.xdx, edx }                                                                                   \
        __asm { mov g_stwR.xcx, ecx }                                                                                   \
        __asm { mov g_stwR.xax, eax }                                                                                   \
        __asm { push k }                                                                                               \
        __asm { call StwCut }                                                                                           \
        __asm { add esp, 4 }                                                                                           \
        __asm { mov ecx, g_stwClean }                                                                                   \
        __asm { mov eax, [esp] }                                                                                       \
        __asm { add esp, ecx }                                                                                         \
        __asm { mov [esp], eax }                                                                                       \
        __asm { fxrstor g_stwFx + 512 }                                                                                 \
        __asm { mov eax, g_stwOutA }                                                                                    \
        __asm { mov ecx, g_stwOutC }                                                                                    \
        __asm { mov edx, g_stwOutD }                                                                                    \
        __asm { ret }                                                                                                  \
    }
STW_STUB(hkStwPlain, 0, 0)  // 42490E: was `call 424580`
STW_STUB(hkStwLit, 1, 4)    // 424915: was `call 4246D0`

static int StwSiteOurs(int k)
{
    const BYTE *p = (const BYTE *)(ULONG_PTR)kStwSite[k].va;
    const void *to = k ? (const void *)hkStwLit : (const void *)hkStwPlain;
    return p[0] == 0xE8 && *(const DWORD *)(p + 1) == (DWORD)(ULONG_PTR)to - (kStwSite[k].va + 5);
}
static int StwSiteStock(int k) { return !memcmp((const void *)(ULONG_PTR)kStwSite[k].va, kStwSite[k].b, 5); }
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
        const int bad = !StwSiteStock(0) ? 1 : !StwSiteStock(1) ? 2 : !SiteOk(&kDraw) ? 3 : !SiteOk(&kRay) || !SiteOk(&kIn) || !SiteOk(&kHas) ? 4 : 0;
        if (bad) {
            static const char *const kWhat[4] = { "0042490E", "00424915", "the map drawer 00424830", "the collision queries 00561CA0 / CB0 / CD0" };
            const BYTE *p = (const BYTE *)(ULONG_PTR)kStwSite[bad == 2].va;
            g_stwRefused = 1;
            {
                const DWORD to = kStwSite[bad == 2].va + 5 + *(const DWORD *)(p + 1);
                const int pe = bad < 3 && p[0] == 0xE8 && g_camPe && to >= g_camPeLo && to < g_camPeHi;
                LogAnomaly("see through walls", "%s is not the game's code (%02X %02X %02X %02X %02X; %s): nothing changed there, off for this session",
                           kWhat[bad - 1], p[0], p[1], p[2], p[3], p[4], pe ? "Playable Eileen's hook" : "another mod, or the cheat table's see-through?");
            }
            return;
        }
        for (k = 0; k < 2; ++k)
            if (!PokeBranch(kStwSite[k].va, 0xE8, k ? (const void *)hkStwLit : (const void *)hkStwPlain, 5) || !StwSiteOurs(k)) {
                for (; k >= 0; --k) Poke(kStwSite[k].va, kStwSite[k].b, 5);
                g_stwRefused = 1;
                LogAnomaly("see through walls", "0042490E / 00424915 could not be written: the game's bytes are back, off for this session");
                return;
            }
        g_stwIn = 1, g_stwReady = 0, SeeForget(&g_stwCut);
        LogV("see through walls: %s: 0042490E / 00424915 (the map parts' draw calls) are ours", kStwName[g_stwMode]);
        return;
    }
    for (k = 0; k < 2; ++k)
        if (StwSiteOurs(k)) Poke(kStwSite[k].va, kStwSite[k].b, 5);
        else LogAnomaly("see through walls", "%08lX is no longer ours: left as it is", kStwSite[k].va);
    g_stwIn = g_stwReady = 0, g_stwF.act = g_stwF.view = 0, g_stwF.fromOk = 0;
    StwWorldDrop();
    LogV("see through walls: the game's own bytes are back at 0042490E / 00424915");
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
// Spirit Vision and Memo Sketch draw a line at every edge of the picture: dots would be a cloud of lines there, so the opening has one clean rim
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
static void StwCells(void);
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
        if ((DWORD)(g_fxFrame - g_stwF.on) > 5u) SeeForget(&g_stwCut);  // the view was away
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
    if (!SeeStep(&g_stwWorld.w, v, &g_stwCut, dt)) return;
    for (k = 0; k < g_stwCut.np; ++k)
        if (!StwClipPlane(g_stwF.inv, g_stwCut.cut[k], g_stwF.clip[k])) return;
    g_stwF.look = StwLook();
    StwCells();
    g_stwF.act = g_stwF.sets > 0;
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
// The cells' pattern into our stencil bit, or out of it. Every state touched is read first and put back. 0 = not drawn.
static int StwDraw(void *dev, int what, int at, int count)  // the corners at .. at + count - 1 of g_stwV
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
        ok = SUCCEEDED(((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, (UINT)(count / 3), g_stwV + at, sizeof(SpVtx)));
    } __finally {  // (also when the device faults in it: StwCut takes the fault, the game goes on with its own states)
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
static void StwCorner(SpVtx *v, int at, float share, const float *one)  // a point of the grid
{
    float x, y, r;
    SeeAtGrid(&g_stwF.v, at, &x, &y, &r);
    v->x = g_stwF.vp[0] + (0.5f + 0.5f * x) * g_stwF.vp[2], v->y = g_stwF.vp[1] + (0.5f - 0.5f * y) * g_stwF.vp[3], v->z = 0.0f, v->rhw = 1.0f;
    v->c = (DWORD)(255.0f * share + 0.5f) << 24;
    v->u = one ? one[0] : (v->x + 0.5f) * 0.125f, v->v = one ? one[1] : (v->y + 0.5f) * 0.125f;  // one texel of the 8 x 8 tile a pixel
}
// The open cells as triangles, set by set; whole ones side by side are one piece. In the looks that draw lines the same threshold holds for every
// pixel (one texel of the tile): no dots, a clean rim at half the way.
static void StwCells(void)
{
    const int hard = g_stwF.look;
    float s[SEE_N], one[2] = { 0.0f, 0.0f };
    int i, k, x, y, bits, n = 0;
    if (hard)
        for (i = 0; i < 64; ++i)
            if (StwThreshold(i & 7, i >> 3) == 129) one[0] = ((i & 7) + 0.5f) * 0.125f, one[1] = ((i >> 3) + 0.5f) * 0.125f;
    for (i = 0; i < SEE_N; ++i) {
        float a, b, r;
        SeeAtGrid(&g_stwF.v, i, &a, &b, &r);
        s[i] = g_stwCut.share[i] * SeeRim(r);
    }
    g_stwF.sets = 0;
    for (bits = 1; bits < 1 << g_stwCut.np; ++bits) {
        StwCellSet *const o = &g_stwF.set[g_stwF.sets];
        o->bits = bits, o->at = n, o->in[0] = o->in[1] = 9.0f, o->in[2] = o->in[3] = -9.0f;
        for (y = 0; y < SEE_NY - 1; ++y)
            for (x = 0; x < SEE_NX - 1; ++x) {
                const int a = y * SEE_NX + x;
                int e = a + 1;
                if (g_stwCut.cell[y * (SEE_NX - 1) + x] != bits || !(s[a] + s[a + 1] + s[a + SEE_NX] + s[a + SEE_NX + 1] > 0.0f)) continue;
                if (s[a] >= 1.0f && s[a + 1] >= 1.0f && s[a + SEE_NX] >= 1.0f && s[a + SEE_NX + 1] >= 1.0f)
                    while (x + 2 < SEE_NX && g_stwCut.cell[y * (SEE_NX - 1) + x + 1] == bits && s[e + 1] >= 1.0f && s[e + 1 + SEE_NX] >= 1.0f) ++x, ++e;
                {
                    const int c[6] = { a, e, a + SEE_NX, e, e + SEE_NX, a + SEE_NX };
                    for (k = 0; k < 6; ++k) StwCorner(&g_stwV[n++], c[k], s[c[k]], hard ? one : NULL);
                }
                {
                    float p[2], q[2], r;
                    SeeAtGrid(&g_stwF.v, a, &p[0], &p[1], &r), SeeAtGrid(&g_stwF.v, e + SEE_NX, &q[0], &q[1], &r);
                    for (k = 0; k < 2; ++k) o->in[k] = p[k] < o->in[k] ? p[k] : o->in[k], o->in[2 + k] = q[k] > o->in[2 + k] ? q[k] : o->in[2 + k];
                }
            }
        if (n > o->at) o->n = n - o->at, ++g_stwF.sets;
    }
}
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
        DWORD caps[53];  // D3DCAPS8, 212 bytes: MaxUserClipPlanes at +164
        g_stwDev = dev, g_stwDevOk = 1;
        StwTexFree();
        memset(caps, 0, sizeof caps);
        if (FAILED(((HRESULT(STDMETHODCALLTYPE *)(void *, void *))VT(dev, 7 /*GetDeviceCaps*/))(dev, caps)) || caps[41] < 1) {
            g_stwDevOk = 0;
            StwDie("this graphics device has no clip planes");
        }
        g_stwPlaneMax = caps[41] < SEE_PLANES ? (int)caps[41] : SEE_PLANES;  // (what it says beyond that is of no use to us)
        g_stwCut.most = g_stwPlaneMax;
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

// ---------------------------------------------------------------- one part
static int StwWants2(const BYTE *part)
{
    void *const dev = DEV;
    const BYTE *const cam = STW_CAMERA;
    const int box = *(const int *)(part + 0x14);
    float m[16];
    int k;
    if (!dev || !cam) return 0;
    memcpy(m, cam + 0x240, sizeof m);
    for (k = 1; k < 16; k += 4) m[k] = -m[k];  // the drawer turns y over behind this
    if (g_stwF.frame != g_fxFrame || memcmp(g_stwF.m, m, sizeof m) || memcmp(g_stwF.feet, STW_PLACE, sizeof g_stwF.feet)) StwFrame(dev, cam, m);
    if (!g_stwF.view) return 0;
    StwThingSeen(part);
    if (!g_stwF.act) return 0;
    for (g_stwPart.n = 0, k = 0; k < g_stwF.sets; ++k) {
        const int in = SeeReach(box ? (const float *)(part + box) : NULL, STW_MAT, g_stwF.clip, g_stwF.set[k].bits, g_stwF.set[k].in);
        if (in) g_stwPart.set[g_stwPart.n] = k, g_stwPart.all[g_stwPart.n++] = in == 2;
    }
    if (!g_stwPart.n) return 0;
    if (++g_stwF.cuts > g_stwRoomCut) g_stwRoomCut = g_stwF.cuts;
    return 1;
}
static int __cdecl StwWants(const BYTE *part)  // both stubs: 1 = this part is drawn in pieces (StwCut), 0 = the game's own call goes on
{
    if (g_stwBusy || g_stwFault || g_dofHfGameHeld) return 0;  // (g_dofHfGameHeld: dof.inc draws the lists again for the walls' depth: whole)
    __try {
        return StwWants2(part);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        static int s_n;
        g_stwF.act = g_stwF.view = g_stwReady = 0;
        StwWorldDrop();  // (a door's next room while it is read in: the copy is made again)
        if (++s_n >= 10) StwDie("the tenth fault while working out what blocks the view");
        else if (LogQuota(&g_stwQ, 10)) Log("see through walls: a fault while working out what blocks the view (%d of 10): this picture stays whole", s_n);
        return 0;
    }
}
static DWORD g_stwStKeep[8], g_stwPlanes;  // the game's stencil states at the part; which clip planes were on
static float g_stwPlaneKeep[SEE_PLANES][4];  // the clip planes as somebody left them (never set: zeros, which cut nothing)
static int g_stwHeld;
static int g_stwMarkAt, g_stwMarkN;          // the corners whose cells are marked now
static int StwMark(void *dev, int at, int n)  // these cells and no others are marked
{
    if (g_stwMarkN) {
        if (g_stwMarkAt == at && g_stwMarkN == n) return 1;
        if (!StwDraw(dev, STWD_ERASE, g_stwMarkAt, g_stwMarkN)) return 0;
        g_stwMarkN = 0;
    }
    if (n) {
        g_stwMarkAt = at, g_stwMarkN = n;  // (first: half a mark is taken away, too)
        if (!StwDraw(dev, STWD_MARK, at, n)) return 0;
    }
    return 1;
}
static void StwTest(void *dev, DWORD func)  // only where the mark is (3) or is not (6); nothing is written to the stencil
{
    const DWORD set[8] = { 1, 1 /*KEEP*/, 1, 1, func, STW_BIT, STW_BIT, 0 };
    int i;
    for (i = 0; i < 8; ++i) STW_SETRS(dev, kStwRs[STW_ST + i], set[i]);
}
static void StwBack(void *dev)  // the stencil states and clip planes as they were
{
    int i;
    for (i = 7; i >= 0; --i) STW_SETRS(dev, kStwRs[STW_ST + i], g_stwStKeep[i]);
    STW_SETRS(dev, 152 /*CLIPPLANEENABLE*/, g_stwPlanes);
}
static int StwBegin(void *dev)  // 1 = the part may be drawn beside the marks
{
    const StwCellSet *const a = &g_stwF.set[g_stwPart.set[0]], *const b = &g_stwF.set[g_stwPart.set[g_stwPart.n - 1]];
    int i;
    g_stwHeld = g_stwMarkN = 0;
    for (i = 0; i < 8; ++i)
        if (FAILED(STW_GETRS(dev, kStwRs[STW_ST + i], &g_stwStKeep[i]))) return 0;
    if (FAILED(STW_GETRS(dev, 152, &g_stwPlanes))) return 0;
    for (i = 0; i < g_stwPlaneMax; ++i)
        if (FAILED(((WartClipPlane_t)VT(dev, 49 /*GetClipPlane*/))(dev, (DWORD)i, g_stwPlaneKeep[i]))) {
            if (g_stwPlanes >> i & 1) return 0;  // somebody's plane that we could not put back: the part stays whole
            memset(g_stwPlaneKeep[i], 0, sizeof g_stwPlaneKeep[i]);
        }
    g_stwHeld = 1;
    // (the sets between the first and the last that take nothing of this part: their cells are drawn like the others, whole)
    if (!StwMark(dev, a->at, b->at + b->n - a->at)) {
        StwFail("the opening's mark could not be drawn");
        return 0;
    }
    StwTest(dev, 6 /*NOTEQUAL*/);
    return 1;
}
static int StwPiece(void *dev, int i)  // set i of the picture: its marks alone, behind its planes (none if they take nothing of this part); 0 = nothing to draw
{
    const StwCellSet *const o = &g_stwF.set[i];
    DWORD on = g_stwPlanes;
    int k, j, at = 0, mine = 0;
    for (j = 0; j < g_stwPart.n; ++j)
        if (g_stwPart.set[j] == i) {
            if (g_stwPart.all[j]) return 0;
            mine = 1;
        }
    StwBack(dev);
    if (!StwMark(dev, o->at, o->n)) {
        StwFail("the opening's mark could not be drawn");
        return -1;
    }
    for (k = 0; k < SEE_PLANES && mine; ++k) {
        float p[4];
        if (!(o->bits >> k & 1)) continue;
        while (at < g_stwPlaneMax && g_stwPlanes >> at & 1) ++at;  // (a plane in use stays in use; more than there are free ones: the rest cuts nothing)
        if (at >= g_stwPlaneMax) break;
        for (j = 0; j < 4; ++j) p[j] = -g_stwF.clip[k][j];
        if (FAILED(((WartClipPlane_t)VT(dev, 48 /*SetClipPlane*/))(dev, (DWORD)at, p))) {
            StwFail("the device refused a clip plane");
            return -1;
        }
        on |= 1u << at++;
    }
    STW_SETRS(dev, 152, on);
    StwTest(dev, 3 /*EQUAL*/);
    return 1;
}
static void StwEnd(void *dev)  // every way out: the clip planes and the stencil states as they were, our bit gone
{
    int i;
    if (!g_stwHeld) return;
    g_stwHeld = 0;
    StwBack(dev);
    for (i = 0; i < g_stwPlaneMax; ++i) ((WartClipPlane_t)VT(dev, 48))(dev, (DWORD)i, g_stwPlaneKeep[i]);
    if (!StwMark(dev, 0, 0)) StwFail("the opening's mark could not be taken away");
    g_stwMarkN = 0;
}
// The part in its pieces. The game's own function always runs at least once and outside our __try: its own faults stay the game's.
static void __cdecl StwCut(int lit)
{
    void *const dev = DEV;
    int go = 0, i;
    g_stwBusy = 1;
    g_stwFnNow = g_stwFn[lit != 0];
    __try {
        go = StwBegin(dev);
        if (!go) StwEnd(dev);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        go = 0;
        StwDie("a fault while marking the opening");
    }
    StwCallPart();  // beside the opening (or, without a mark, all of it)
    if (go) {
        static int s_said;
        for (i = g_stwPart.set[0]; i <= g_stwPart.set[g_stwPart.n - 1] && go > 0; ++i) {
            int now = -1;
            __try {
                now = StwPiece(dev, i);
                if (now < 0) StwBack(dev);  // the rest could not be set up: the part whole, once
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                StwDie("a fault while setting up a piece");
            }
            if (now < 0) go = -1;
            if (now) StwCallPart();
        }
        if (!s_said && g_stwF.blocked) {
            s_said = 1;
            Log("see through walls: first wall in the way (room %lu:%lX): the eye %.0f from the shoulder, the wall %.0f; %d set(s) of cells, %d plane(s) (the device "
                "has %d), %d line(s) asked", g_stwRoom >> 16, g_stwRoom & 0xFFFF, g_stwCam[0].back, g_stwCam[0].wall, g_stwF.sets, g_stwCut.np, g_stwPlaneMax, g_stwCut.rays);
        }
    }
    __try {
        StwEnd(dev);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        StwDie("a fault while putting the device's states back");
    }
    g_stwBusy = 0;
}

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
    int known, v, missing = 0;
    if (atInit) {
        char was[8];
        missing = !g_iniFallback && !GetPrivateProfileStringA("Camera", "SeeThrough", "", was, sizeof was, g_iniPath);
        IniStr("Camera", "SeeThrough", b, sizeof b);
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
        if (!StwSiteOurs(0) || !StwSiteOurs(1)) {
            LogAnomaly("see through walls", "0042490E / 00424915 were rewritten by another mod: off for this session");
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
