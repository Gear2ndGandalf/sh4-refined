// ================================================================ v3.89 W: See Through Walls ([Camera] SeeThrough = Off / Small / Wide)
// The user: "see through a wall or thing that is in the way" of the over-the-shoulder camera. Behaviour notes: staging\v388in\notes\INV_E.md
// point 4; the pure rules and their reasons: walls_sim.h (test\walls_sim_test.c). Included by sh4windowmod.c after hud.inc (it asks
// hudbars.inc HbThemeLookNow, dof.inc's walls' depth fill, camera.inc, noclip_world.h) and before look.inc / layout.inc / menurows.inc.
//
// Sites (GOG v7, two 5-byte calls in the map drawer 0x424830, the part in ebx):
//   0x42490E `E8 6D FC FF FF` (call 424580, a part without lights) and 0x424915 `E8 B6 FD FF FF` (call 4246D0, a lit part) -> our stubs.
// They are in only while the row is Small or Wide, SH4 Refined's shoulder camera owns the view and it is on; else the game's bytes stand
// there. Other bytes there (another mod, for example the cheat table) = nothing is patched, one log line, and the eye keeps the old rule.
//
// A frame: the first room part drawn works the frame out (StwFrame): is the drawn camera the one CamFrame made; which planes block; the oval
// round her; the verdict of every part of the room's lists. A part of the room model that has something to open is then drawn by the game's
// own function two or three times, on pixels that never overlap:
//   1. the oval is marked in stencil bit 0x80 (a soft rim = a dot pattern);  the whole part where the mark is NOT set (outside the oval the
//      picture is the game's own, bit for bit);
//   2. where it is set: what the keep planes keep (user clip planes) above her feet's level;  3. where it is set: what lies below it.
// Then the mark is taken away and every state goes back. Parts that are not in the room's lists (doors, items, furniture and story things
// draw through the same function) are never touched; characters do not come this way at all.
#include "walls_sim.h"

static volatile LONG g_stwMode = STW_WIDE;  // the row
static LONG g_stwSnapMode = STW_WIDE;       // as Options opened
static int g_stwIn;       // our calls stand at both sites
static int g_stwRefused;  // the bytes there are not the game's (or could not be written): off for this session
static int g_stwFault;    // a fault, a device without what it needs, 3 failed draws: off for this session
static int g_stwBusy;     // a part is being drawn in pieces
static int g_stwReady;    // the draw side has been seen working (the eye may stand past a wall only then)
static int g_stwNoRoom;   // shown frames in a row in which the room's lists could not be read
static int g_stwFails;    // failed draws
static float g_stwEye[2][3];  // the eyes of CamFrame's last two matrices (the drawn camera is one tick late)
static int g_stwEyeOk[2];
static volatile LONG g_stwQ, g_stwRoomQ;

#define STW_BIT 0x80u
#define STW_PARTS 768
#define STW_CUT_MAX 24    // parts drawn in pieces in one picture
#define STW_SEG 48
#define STW_VERTS (STW_SEG * 9)
#define STW_MAT ((const float *)(ULONG_PTR)0xED8510)  // world -> clip of the list being drawn (screenfx.inc v3.24.0: c7..c10 = its transpose)
#define STW_CAM ((const float *)(ULONG_PTR)0xFD5AC0)  // the drawn camera: rows right, down, forward, eye
typedef struct { const BYTE *part; const float *box; BYTE verdict; } StwSlot;
static StwSlot g_stwPart[STW_PARTS];
static int g_stwPartN, g_stwCur, g_stwMore;
static const BYTE *g_stwLo, *g_stwHi;
static struct {
    LONG frame;
    int act, fill, cuts;       // this frame: opens; the dark ground is still to be drawn; parts cut so far
    int timed, tries;          // the clock has been read for this picture; how many matrices were looked at
    float m[16], vp[4], eye[3], chest[3], floorY;
    int fromOk, eyeIn;         // the eye stands past a wall (StwOpening); it stands in the room's open space
    double inv[16];
    StwPlanes pl;
    StwOval oval;
    int look;
    float clip[STW_PLANES + 1][4], clipFloor[4];
} g_stwF = { -1 };
static float g_stwOpen = 1.0f;   // the eased size
static StwPlanes g_stwLast;      // the planes that blocked last: they stay until the opening has closed (else it would open other things meanwhile)
static StwBody g_stwBody = { 45.0f, 45.0f, 180.0f, 150.0f };
static int g_stwSnapNow = 1;     // the next frame starts at its target
static __int64 g_stwT;           // QueryPerformanceCounter of the last frame worked out
static unsigned g_stwFogRgb;     // the fog's colour (fog.inc) and the frame it was drawn in
static LONG g_stwFogFrame = -100;
static void *g_stwTex[STWX_N], *g_stwDev;
static int g_stwDevOk;           // 1 eight stencil bits and four clip planes, 0 not (said once), -1 not read yet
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
static void StwFogNote(unsigned rgb) { g_stwFogRgb = rgb, g_stwFogFrame = g_fxFrame; }  // fog.inc FogFrame: this frame's colour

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
        g_stwIn = 1, g_stwSnapNow = 1, g_stwReady = 0, g_stwNoRoom = 0;
        LogV("see through walls: %s: 0042490E / 00424915 (the room parts' draw calls) are ours", kStwName[g_stwMode]);
        return;
    }
    for (k = 0; k < 2; ++k)
        if (StwSiteOurs(k)) Poke(kStwSite[k].va, kStwSite[k].b, 5);
        else LogAnomaly("see through walls", "%08lX is no longer ours: left as it is", kStwSite[k].va);
    g_stwIn = g_stwReady = 0, g_stwF.act = 0, g_stwF.fromOk = 0;
    LogV("see through walls: the game's own bytes are back at 0042490E / 00424915");
}

// ---------------------------------------------------------------- the camera's side (camera.inc)
static int StwCamMode(void) { return g_stwIn && g_stwReady && !g_stwFault ? (int)g_stwMode : STW_OFF; }  // may the eye stay past a wall now
// CamFrame's eye (NULL: this tick shows another camera, or first person): the drawn camera is compared with the last two
static void StwNoteEye(const float *eye)
{
    memcpy(g_stwEye[1], g_stwEye[0], sizeof g_stwEye[0]);
    g_stwEyeOk[1] = g_stwEyeOk[0];
    g_stwEyeOk[0] = eye != NULL;
    if (eye) memcpy(g_stwEye[0], eye, sizeof g_stwEye[0]);
}
static int StwShown(const float *eye)
{
    return (g_stwEyeOk[0] && CamDist2(eye, g_stwEye[0]) < 1.0f) || (g_stwEyeOk[1] && CamDist2(eye, g_stwEye[1]) < 1.0f);
}
// the room's doors (their lines on the floor), once a room: a door is not opened, so the eye does not go behind one
#define STW_DOORS 32
static struct { float x0, z0, x1, z1, y; } g_stwDoor[STW_DOORS];
static int g_stwDoorN;
static void StwDoors(void)
{
    static const Site kNum = { 0x4FA040, { 0x55, 0x8B, 0xEC, 0xA1, 0x90, 0x5A, 0xFD, 0x00 }, 8 }, kGet = { 0x4FA070, { 0x55, 0x8B, 0xEC, 0xA1, 0x90, 0x5A, 0xFD, 0x00 }, 8 };
    static DWORD s_key = 0xFFFFFFFFu, s_coll;
    static int s_ok = -1;
    const DWORD room = *(volatile const DWORD *)0xFD5A94, key = *(volatile const DWORD *)0xFD5A90 << 16 | (room & 0xFFFF), coll = *(volatile const DWORD *)0x12F6D70;
    int i, n;
    if (key == s_key && coll == s_coll) return;
    s_key = key, s_coll = coll, g_stwDoorN = 0;
    if (s_ok < 0) s_ok = SiteOk(&kNum) && SiteOk(&kGet);
    if (!s_ok || room < 1 || room >= 0x100) return;
    n = ((int(__cdecl *)(unsigned))0x4FA040)((unsigned)room);
    for (i = 0; i < n && g_stwDoorN < STW_DOORS; ++i) {
        const float *x = ((const float *(__cdecl *)(unsigned, unsigned))0x4FA070)((unsigned)room, (unsigned)i);
        if (!x || !_finite(x[0] + x[2] + x[4] + x[5] + x[6])) continue;
        g_stwDoor[g_stwDoorN].x0 = x[0], g_stwDoor[g_stwDoorN].z0 = x[2], g_stwDoor[g_stwDoorN].x1 = x[4];
        g_stwDoor[g_stwDoorN].y = x[5], g_stwDoor[g_stwDoorN++].z1 = x[6];
    }
}
// StwBoom's question: a door, or something loose (the collision's polygons of doors, cages and props are no solid space of the room's own)
static int StwThing(void *ctx, const float *cross, const float *plane)
{
    const float l = sqrtf(plane[0] * plane[0] + plane[1] * plane[1] + plane[2] * plane[2]);
    float s;
    int i;
    (void)ctx;
    if (!(l > 1e-6f)) return 1;
    StwDoors();
    for (i = 0; i < g_stwDoorN; ++i)
        if (fabsf(g_stwDoor[i].y - *(volatile const float *)0x10A0F64) < 250.0f &&
            StwLineDist(cross, g_stwDoor[i].x0, g_stwDoor[i].z0, g_stwDoor[i].x1, g_stwDoor[i].z1) < 90.0f) return 1;
    for (s = -6.0f; s < 7.0f; s += 12.0f)
        if (NwSolid(NULL, cross[0] + plane[0] / l * s, cross[1] + plane[1] / l * s, cross[2] + plane[2] / l * s) == 1) return 0;
    return 1;
}

// ---------------------------------------------------------------- the frame
// The room's and the extra model's lists 0 .. 2 (dof.inc DofHfQ1 reads them the same way), each frame: 60 to 100 parts
static void StwRoomParts(void)
{
    int k, li, i;
    g_stwPartN = 0, g_stwLo = (const BYTE *)(ULONG_PTR)0xFFFFFFFFu, g_stwHi = NULL, g_stwMore = 0;
    for (k = 0; k < 2; ++k) {
        const BYTE *data = *(const BYTE *const *)(ULONG_PTR)(0xFD6C50u + 0x14u * (unsigned)k + 0x0Cu);
        if (!data || *(const DWORD *)data != 0xFC030001u) continue;
        for (li = 0; li < 3; ++li) {
            const int o = *(const int *)(data + 8 + 4 * li), n = o > 0 ? *(const int *)(data + o) : 0;
            const BYTE *p = n > 0 && n < 4096 ? data + o + *(const int *)(data + o + 4) : NULL;
            for (i = 0; p && i < n; ++i) {
                const int next = *(const int *)p, box = *(const int *)(p + 0x14);
                StwSlot *s;
                if (g_stwPartN >= STW_PARTS) { g_stwMore = 1; break; }  // (the rest is drawn as ever)
                s = &g_stwPart[g_stwPartN++];
                s->part = p, s->box = box ? (const float *)(p + box) : NULL, s->verdict = STWP_PLAIN;
                if (*(const short *)(p + 0x18)) s->box = NULL;  // a matrix of its own: where its box stands is not known: cut by the planes alone
                if (p < g_stwLo) g_stwLo = p;
                if (p > g_stwHi) g_stwHi = p;
                p = next ? p + next : NULL;
            }
        }
    }
}
static int StwBones(const float *feet, float out[25][3])  // the player's bones this frame (as svveins.inc SvvBones)
{
    int b, n = 0, nb = 25;
    __try {
        const BYTE *model = *(const BYTE *const *)(0x10A0F20 + 0x1B0), *skel;
        const float *mats;
        if ((ULONG_PTR)model < 0x10000) return 0;
        mats = *(const float *const *)(model + 0xC0);
        skel = *(const BYTE *const *)(model + 0xE0);
        if (!mats) return 0;
        if (skel) nb = *(const int *)(skel + 0x14);
        for (b = 0; b < 25 && b < nb; ++b) {
            const float *m = mats + 16 * b + 12;
            if (_finite(m[0] + m[1] + m[2]) && fabsf(m[0] - feet[0]) < 300.0f && fabsf(m[1] - feet[1]) < 400.0f && fabsf(m[2] - feet[2]) < 300.0f)
                memcpy(out[n++], m, 12);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
    return n;
}
static int StwRay(CamOaCtx *oa, const float *from, const float *eye, float *plane)  // from her side to just past the eye; CamFrame's two passes apply
{
    float seg[8], d[3], l;
    int k;
    for (k = 0; k < 3; ++k) d[k] = eye[k] - from[k];
    l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (!(l > 1.0f)) return 0;
    for (k = 0; k < 3; ++k) seg[k] = from[k], seg[4 + k] = eye[k] + d[k] / l * STW_PRE;
    seg[3] = seg[7] = 1.0f;
    return CamRayGame(oa, seg, plane);
}
static int StwLook(void)
{
    switch (HbThemeLookNow()) {
    case HBT_THERMAL: return STWL_THERMAL;
    case HBT_SPIRIT: case HBT_SKETCH: return STWL_HARD;
    case HBT_NV: return STWL_NV;
    case HBT_MONO: case HBT_IR: return STWL_MONO;
    }
    return g_dofOn && g_dofPlay && !g_dofFailed ? STWL_DOF : STWL_PLAIN;
}
static void StwRoomNote(DWORD room)
{
    if (room == g_stwRoom) return;
    if (g_stwRoomFrames && LogQuota(&g_stwRoomQ, 200))
        LogV("see through walls: room %lu:%lX: %d picture(s) with the eye behind a wall or ceiling, at most %d room part(s) opened in one", g_stwRoom >> 16,
             g_stwRoom & 0xFFFF, g_stwRoomFrames, g_stwRoomCut);
    g_stwRoom = room, g_stwRoomCut = g_stwRoomFrames = 0, g_stwSnapNow = 1;
}
static void StwFrame(void *dev, int again)  // again: the same picture with another matrix (time passes once a picture)
{
    const float *feet = (const float *)0x10A0F60, *cam = STW_CAM;
    const DWORD stage = *(volatile const DWORD *)0xFD5A90, room = *(volatile const DWORD *)0xFD5A94;
    float mid[3], head[3], hip[3], side[2][3], bone[25][3], plane[4], dt = 0.0f, f;
    int i, k, solid, chestHit;
    __int64 now, hz;
    StwBody body;
    CamOaCtx oa;
    Viewport8 vp;
    g_stwF.frame = g_fxFrame, g_stwF.act = 0, g_stwF.fromOk = 0, g_stwCur = -1;
    if (!again) g_stwF.cuts = g_stwF.fill = g_stwF.timed = g_stwF.tries = 0;
    memcpy(g_stwF.m, STW_MAT, sizeof g_stwF.m);
    if (!StwShown(cam + 12) || !_finite(feet[0] + feet[1] + feet[2])) {  // a cut-scene, a fixed view, first person, Room 302, a peephole
        g_stwSnapNow = 1;
        return;
    }
    if (!StwMatOk(g_stwF.m, cam) || !StwInvert(g_stwF.m, g_stwF.inv)) {
        static int s_n;
        if (++s_n == 300) LogAnomaly("see through walls", "the room's matrix does not match the shoulder camera (300 pictures): nothing opens, and the camera "
                                     "keeps in front of walls");
        if (s_n >= 300) g_stwReady = 0;
        return;
    }
    if (FAILED(((Viewport_t)VT(dev, VT_GETVP))(dev, &vp)) || vp.w < 16 || vp.h < 16) return;
    StwRoomNote(stage << 16 | (room & 0xFFFF));
    StwRoomParts();
    if (!g_stwPartN) {
        if (++g_stwNoRoom >= 30) g_stwReady = 0;  // a room whose model cannot be read: the eye keeps the old rule there
        return;
    }
    g_stwNoRoom = 0, g_stwReady = 1;
    g_stwF.vp[0] = (float)vp.x, g_stwF.vp[1] = (float)vp.y, g_stwF.vp[2] = (float)vp.w, g_stwF.vp[3] = (float)vp.h;
    memcpy(g_stwF.eye, cam + 12, sizeof g_stwF.eye);
    for (k = 0; k < 3; ++k) mid[k] = head[k] = hip[k] = g_stwF.chest[k] = feet[k];
    mid[1] -= STW_MID, head[1] -= STW_HEAD, hip[1] -= STW_HIP, g_stwF.chest[1] -= STW_CHEST;
    for (k = 0; k < 3; ++k) side[0][k] = g_stwF.chest[k] - cam[k] * STW_SIDE, side[1][k] = g_stwF.chest[k] + cam[k] * STW_SIDE;
    g_stwF.floorY = feet[1] - STW_FLOOR;
    // what blocks: rays from her body to the eye (the same invisible walls are passed as in CamFrame), then a ceiling between them
    memset(&oa, 0, sizeof oa);
    oa.on = g_camOpenAir && CamOpenAirRoom(stage, room);
    oa.pos = feet;
    oa.pitOn = g_camPitPass && CamPitRoom(stage, room) && !CamPitIn(feet[0], feet[2]);
    memset(&g_stwF.pl, 0, sizeof g_stwF.pl);
    if (*(volatile const DWORD *)0x12F6D74) {
        chestHit = StwRay(&oa, g_stwF.chest, g_stwF.eye, plane) && StwAddPlane(&g_stwF.pl, plane, mid, g_stwF.eye);
        if (!chestHit) {  // (both: one alone is an edge she looks past)
            float p2[4];
            if (StwRay(&oa, head, g_stwF.eye, plane) && StwRay(&oa, hip, g_stwF.eye, p2)) StwAddPlane(&g_stwF.pl, p2, mid, g_stwF.eye);
        }
        for (i = 0; i < 2 && g_stwF.pl.blocked; ++i)  // a corner: the second wall
            if (StwRay(&oa, side[i], g_stwF.eye, plane)) StwAddPlane(&g_stwF.pl, plane, mid, g_stwF.eye);
        solid = NwSolid(NULL, g_stwF.eye[0], g_stwF.eye[1], g_stwF.eye[2]) == 1;
        g_stwF.pl.outside = g_stwF.pl.blocked && (solid || g_stwF.pl.past < 0.0f);
        g_stwF.eyeIn = !solid;
        g_stwF.fromOk = StwOpening(&g_stwF.pl, g_stwF.chest, g_stwF.eye, plane);
    }
    for (i = 0; i < g_stwPartN; ++i)
        if (g_stwPart[i].box && StwCeiling(g_stwPart[i].box, g_stwPart[i].box + 4, g_stwF.eye, g_stwF.chest, head[1] - 25.0f)) {
            StwAddCeiling(&g_stwF.pl, g_stwPart[i].box[5], g_stwF.eye);
            break;
        }
    if (!g_stwF.pl.blocked) StwFreeView(&g_stwF.pl, mid, g_stwF.eye);
    // how large (real time: it also moves while the game stands in the floating menu)
    QueryPerformanceCounter((LARGE_INTEGER *)&now);
    QueryPerformanceFrequency((LARGE_INTEGER *)&hz);
    if (!g_stwF.timed) dt = hz > 0 ? (float)((double)(now - g_stwT) / (double)hz) : 0.0f, g_stwT = now;
    if (!(dt < 0.5f)) g_stwSnapNow = 1;
    f = StwTarget((int)g_stwMode, &g_stwF.pl);
    i = StwBones(feet, bone);
    StwBodyFit(g_stwF.m, g_stwF.vp, mid, (const float(*)[3])bone, i, &body);
    if (g_stwSnapNow) g_stwOpen = f, g_stwBody = body, g_stwSnapNow = 0, g_stwLast.n = 0;
    else g_stwOpen = StwStep(g_stwOpen, f, dt, &g_stwF.pl), StwBodyEase(&g_stwBody, &body, dt);
    if (g_stwF.pl.blocked) g_stwLast = g_stwF.pl;
    else if (g_stwLast.n && g_stwOpen > 1.02f) memcpy(g_stwF.pl.keep, g_stwLast.keep, sizeof g_stwLast.keep), g_stwF.pl.n = g_stwLast.n;
    else g_stwLast.n = 0;
    g_stwF.look = StwLook();
    if (!StwMakeOval(g_stwF.m, g_stwF.vp, mid, &g_stwBody, g_stwOpen, kStwRim[g_stwF.look].rim, &g_stwF.oval)) return;  // she is not before the eye
    for (k = 0; k < g_stwF.pl.n; ++k)
        if (!StwClipPlane(g_stwF.inv, g_stwF.pl.keep[k], g_stwF.clip[k])) return;
    {   // above her feet's level: y <= floorY (y grows down); below it: the other way
        const float up[4] = { 0.0f, -1.0f, 0.0f, g_stwF.floorY };
        if (!StwClipPlane(g_stwF.inv, up, g_stwF.clip[g_stwF.pl.n])) return;
        for (k = 0; k < 4; ++k) g_stwF.clipFloor[k] = -g_stwF.clip[g_stwF.pl.n][k];
    }
    for (i = 0; i < g_stwPartN; ++i)
        g_stwPart[i].verdict = (BYTE)StwPart(g_stwF.m, g_stwF.vp, &g_stwF.pl, g_stwF.floorY, &g_stwF.oval, g_stwPart[i].box, g_stwPart[i].box ? g_stwPart[i].box + 4 : NULL);
    if (!g_stwF.timed) {
        g_stwF.fill = g_stwF.pl.blocked && g_stwF.pl.outside && g_stwF.pl.past > 0.0f;
        if (g_stwF.fill) ++g_stwRoomFrames;
    }
    g_stwF.timed = 1;
    g_stwF.act = 1;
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
enum { STWD_MARK, STWD_ERASE, STWD_FILL };
#define STW_SETRS(d, s, v) (((SpSetRS_t)VT(d, SPV_SETRS))(d, s, v))
#define STW_GETRS(d, s, v) (((SpGetRS_t)VT(d, SPV_GETRS))(d, s, v))
// n vertices (screen space) as a mark, an eraser or the dark ground. Every state touched is read first and put back. 0 = not drawn.
static int StwDraw(void *dev, int what, void *tex, const SpVtx *v, int n)
{
    const DWORD st = what != STWD_FILL;
    const DWORD set[STW_NRS] = { !st, 0, what == STWD_MARK, 1 /*NONE*/, 5 /*GREATER: only where nothing is drawn yet*/, 254, 7 /*GREATEREQUAL*/, 0, 0, 2 /*GOURAUD*/, 0, 0,
                                st ? 0u : 7u, st, 1 /*KEEP*/, 1, what == STWD_MARK ? 3u /*REPLACE*/ : 2u /*ZERO*/, 8 /*ALWAYS*/, STW_BIT, 0xFF, STW_BIT };
    DWORD rs[STW_NRS], tss[STW_NTSS], vs = 0, ps = 0;
    void *oldTex = NULL, *oldVb = NULL;
    UINT stride = 0;
    int i, ok;
    for (i = 0; i < STW_NRS; ++i)
        if (FAILED(STW_GETRS(dev, kStwRs[i], &rs[i]))) return 0;  // (nothing set yet)
    for (i = 0; i < STW_NTSS; ++i)
        if (FAILED(((SpGetTSS_t)VT(dev, SPV_GETTSS))(dev, kStwTss[i][0], kStwTss[i][1], &tss[i]))) return 0;
    if (FAILED(((SpGetDW_t)VT(dev, SPV_GETVS))(dev, &vs)) || FAILED(((SpGetDW_t)VT(dev, SPV_GETPS))(dev, &ps))) return 0;
    if (FAILED(((SpGetTex_t)VT(dev, SPV_GETTEX))(dev, 0, &oldTex))) return 0;                     // AddRef'd
    if (FAILED(((SpGetStream_t)VT(dev, SPV_GETSTREAM))(dev, 0, &oldVb, &stride))) oldVb = NULL;  // AddRef'd
    for (i = 0; i < STW_NRS; ++i) STW_SETRS(dev, kStwRs[i], set[i]);
    for (i = 0; i < STW_NTSS; ++i) ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, kStwTss[i][0], kStwTss[i][1], kStwTss[i][2]);
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);  // XYZRHW | DIFFUSE | TEX1
    ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, tex);
    ok = SUCCEEDED(((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, (UINT)(n / 3), v, sizeof(SpVtx)));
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
    return ok;
}
static void StwV(SpVtx *v, float x, float y, float z, DWORD c, float cell)
{
    v->x = x - 0.5f, v->y = y - 0.5f, v->z = z, v->rhw = 1.0f, v->c = c;
    v->u = x / (8.0f * cell), v->v = y / (8.0f * cell);
}
static void StwRect(SpVtx *v, float x0, float y0, float x1, float y1, float z, DWORD c)
{
    StwV(v, x0, y0, z, c, 1), StwV(v + 1, x1, y0, z, c, 1), StwV(v + 2, x1, y1, z, c, 1);
    StwV(v + 3, x0, y0, z, c, 1), StwV(v + 4, x1, y1, z, c, 1), StwV(v + 5, x0, y1, z, c, 1);
}
// the oval as triangles: the open middle, and the rim whose alpha falls from 1 to 0 (the dot pattern turns it into dots)
static int StwOvalTris(SpVtx *v, const StwOval *o, const StwRim *r, float vpH)
{
    const float in = 1.0f - r->rim, cell = (float)StwCell(r->cell, vpH);
    float c0 = 1.0f, s0 = 0.0f;
    int i, n = 0;
    for (i = 1; i <= STW_SEG; ++i) {
        const float a = 6.2831853f * (float)i / STW_SEG, c1 = i == STW_SEG ? 1.0f : cosf(a), s1 = i == STW_SEG ? 0.0f : sinf(a);
        const float ix0 = o->cx + o->rx * in * c0, iy0 = o->cy + o->ry * in * s0, ix1 = o->cx + o->rx * in * c1, iy1 = o->cy + o->ry * in * s1;
        StwV(&v[n++], o->cx, o->cy, 0, 0xFF000000u, cell), StwV(&v[n++], ix0, iy0, 0, 0xFF000000u, cell), StwV(&v[n++], ix1, iy1, 0, 0xFF000000u, cell);
        if (r->rim > 0.0f) {
            const float ox0 = o->cx + o->rx * c0, oy0 = o->cy + o->ry * s0, ox1 = o->cx + o->rx * c1, oy1 = o->cy + o->ry * s1;
            StwV(&v[n++], ix0, iy0, 0, 0xFF000000u, cell), StwV(&v[n++], ox0, oy0, 0, 0, cell), StwV(&v[n++], ox1, oy1, 0, 0, cell);
            StwV(&v[n++], ix0, iy0, 0, 0xFF000000u, cell), StwV(&v[n++], ox1, oy1, 0, 0, cell), StwV(&v[n++], ix1, iy1, 0, 0xFF000000u, cell);
        }
        c0 = c1, s0 = s1;
    }
    return n;
}
static void StwTexFree(void)  // the rim's patterns of an older device (guarded as dof.inc DofFreeOld: forgotten if already gone)
{
    int i;
    for (i = 0; i < STWX_N; ++i) {
        void *t = g_stwTex[i];
        g_stwTex[i] = NULL;  // (first: a fault never brings us back to it)
        __try {
            if (t) ((Release_t)VT(t, VT_RELEASE))(t);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            static int s_said;
            if (!s_said++) Log("see through walls: a pattern of an older Direct3D device was gone already: forgotten (logged once)");
        }
    }
}
static int StwDevReady(void *dev)  // 1 = this device can do it
{
    void *ds = NULL;
    FxSurfDesc8 z;
    int i, x, y;
    if (dev != g_stwDev) {
        DWORD caps[53];  // D3DCAPS8, 212 bytes: MaxUserClipPlanes at +164
        g_stwDev = dev, g_stwDevOk = 1;
        StwTexFree();
        memset(caps, 0, sizeof caps);
        if (FAILED(((HRESULT(STDMETHODCALLTYPE *)(void *, void *))VT(dev, 7 /*GetDeviceCaps*/))(dev, caps)) || caps[41] < STW_PLANES + 1) {
            g_stwDevOk = 0;
            StwDie("this graphics device has fewer than 4 clip planes");
        }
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
    for (i = 0; i < STWX_N; ++i) {
        struct { int pitch; BYTE *bits; } lr;
        void *t = NULL;
        if (g_stwTex[i]) continue;
        if (FAILED(((SpCreateTex_t)VT(dev, SPV_CREATETEX))(dev, 8, 8, 1, 0, 21 /*A8R8G8B8*/, 1 /*MANAGED: it outlives a Reset*/, &t)) || !t) {
            StwFail("the rim's 8 x 8 pattern could not be made");
            return 0;
        }
        if (FAILED(((SpLock_t)VT(t, 16))(t, 0, &lr, NULL, 0))) {
            ((Release_t)VT(t, VT_RELEASE))(t);
            StwFail("the rim's 8 x 8 pattern could not be written");
            return 0;
        }
        for (y = 0; y < 8; ++y)
            for (x = 0; x < 8; ++x) ((DWORD *)(lr.bits + y * lr.pitch))[x] = (DWORD)StwThreshold(i, x, y) << 24;
        ((SpUnlock_t)VT(t, 17))(t, 0);
        g_stwTex[i] = t;
    }
    return 1;
}
// The room's outside: before its first part the empty picture becomes dark, or the fog's colour while the fog draws. Only pixels nothing has
// been drawn on (the depth test GREATER at the far end, as dof.inc marks its holes).
static void StwGround(void *dev)
{
    const float p22 = *(volatile float *)(0x12E3ED0 + 4 * 10), p32 = *(volatile float *)(0x12E3ED0 + 4 * 14), *vp = g_stwF.vp;
    const float z = DofProjOk(p22, p32) ? DofDepthAt(DOF_HOLE_W, p22, p32) : 0.0f;
    const LONG age = g_fxFrame - g_stwFogFrame;
    SpVtx v[6];
    if (!(z > 0.0f && z < 1.0f)) return;
    StwRect(v, vp[0], vp[1], vp[0] + vp[2], vp[1] + vp[3], z, 0xFF000000u | (age >= 0 && age <= 3 ? g_stwFogRgb & 0xFFFFFFu : 0x060606u));
    if (!StwDraw(dev, STWD_FILL, NULL, v, 6)) StwFail("the dark ground behind the room could not be drawn");
}

// ---------------------------------------------------------------- one part
static int StwWants2(const BYTE *part)
{
    void *dev = DEV;
    int i, n;
    if (!dev) return 0;
    if (g_stwF.frame != g_fxFrame) StwFrame(dev, 0);
    else if (memcmp(g_stwF.m, STW_MAT, sizeof g_stwF.m) && g_stwF.tries < 8) {
        if (part < g_stwLo || part > g_stwHi) return 0;  // (a prop's own list: not ours)
        ++g_stwF.tries;
        StwFrame(dev, 1);
    }
    if (!g_stwF.act || part < g_stwLo || part > g_stwHi) return 0;
    for (n = g_stwPartN, i = g_stwCur + 1; n > 0; --n, ++i) {  // they are drawn in the lists' order: the next one, as a rule
        if (i >= g_stwPartN) i = 0;
        if (g_stwPart[i].part == part) break;
    }
    if (n <= 0) return 0;  // not a part of the room: a door, an item, furniture, a story thing
    g_stwCur = i;
    if (g_stwF.fill) {
        g_stwF.fill = 0;
        StwGround(dev);
    }
    if (g_stwPart[i].verdict == STWP_PLAIN || g_stwFault) return 0;
    if (g_stwF.cuts >= STW_CUT_MAX) {
        static volatile LONG s_q;
        static DWORD s_room = 0xFFFFFFFFu;  // v3.90: once a room, not once a picture
        if (g_stwF.cuts++ == STW_CUT_MAX && s_room != g_stwRoom && (s_room = g_stwRoom, LogQuota(&s_q, 5)))
            Log("see through walls: more than %d room parts to open in one picture (room %lu:%lX): the rest is drawn whole", STW_CUT_MAX, g_stwRoom >> 16, g_stwRoom & 0xFFFF);
        return 0;
    }
    if (!g_stwF.cuts && !StwDevReady(dev)) return 0;
    ++g_stwF.cuts;
    if (g_stwF.cuts > g_stwRoomCut) g_stwRoomCut = g_stwF.cuts;
    return 1;
}
static int __cdecl StwWants(const BYTE *part)  // both stubs: 1 = this part is drawn in pieces (StwCut), 0 = the game's own call goes on
{
    if (g_stwBusy || g_stwFault || g_dofHfGameHeld) return 0;  // (g_dofHfGameHeld: dof.inc draws the lists again for the walls' depth: whole)
    __try {
        return StwWants2(part);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_stwF.act = 0;
        StwDie("a fault while working out what blocks the view");
        return 0;
    }
}
static DWORD g_stwStKeep[8];  // the game's stencil states at the part
static int g_stwMarked, g_stwHeld;
static float g_stwClipKeep[STW_PLANES + 1][4];  // whoever set these planes before (nobody has one on: StwBegin): put back by StwEnd
static unsigned g_stwClipKept;                  // bit i: plane i is kept
static void StwStencil(void *dev, DWORD func)  // the part's pieces: where our bit is (EQUAL) / is not (NOTEQUAL) set; nothing is written
{
    static const DWORD kKeep[3] = { 53, 54, 55 };
    int i;
    g_stwHeld = 1;
    STW_SETRS(dev, 52, 1);
    for (i = 0; i < 3; ++i) STW_SETRS(dev, kKeep[i], 1 /*KEEP*/);
    STW_SETRS(dev, 56, func), STW_SETRS(dev, 57, STW_BIT), STW_SETRS(dev, 58, STW_BIT), STW_SETRS(dev, 59, 0);
}
static int StwBegin(void *dev)  // 1 = marked; the whole part may be drawn outside the mark
{
    const StwRim *r = &kStwRim[g_stwF.look];
    DWORD clip = 1;
    int i, n;
    g_stwMarked = g_stwHeld = 0, g_stwClipKept = 0;
    for (i = 0; i < 8; ++i)
        if (FAILED(STW_GETRS(dev, kStwRs[STW_ST + i], &g_stwStKeep[i]))) return 0;
    if (FAILED(STW_GETRS(dev, 152 /*CLIPPLANEENABLE*/, &clip)) || clip || g_stwStKeep[0]) {  // somebody clips or uses the stencil here already
        static volatile LONG s_q;
        if (LogQuota(&s_q, 3)) Log("see through walls: a room part is drawn with clip planes %lX, stencil %lu: left whole", clip, g_stwStKeep[0]);
        return 0;
    }
    n = StwOvalTris(g_stwV, &g_stwF.oval, r, g_stwF.vp[3]);
    g_stwMarked = 1;
    if (!StwDraw(dev, STWD_MARK, g_stwTex[r->tex], g_stwV, n)) {
        StwFail("the opening's mark could not be drawn");
        return 0;
    }
    StwStencil(dev, 6 /*NOTEQUAL*/);
    return 1;
}
static void StwEnd(void *dev)  // every way out: no clip plane, the game's stencil states, our bit gone
{
    int i;
    if (g_stwHeld) {
        g_stwHeld = 0;
        STW_SETRS(dev, 152, 0);
        for (i = 0; i < STW_PLANES + 1; ++i)
            if (g_stwClipKept >> i & 1) ((WartClipPlane_t)VT(dev, 48 /*SetClipPlane*/))(dev, (DWORD)i, g_stwClipKeep[i]);
        g_stwClipKept = 0;
        for (i = 7; i >= 0; --i) STW_SETRS(dev, kStwRs[STW_ST + i], g_stwStKeep[i]);
    }
    if (g_stwMarked) {
        const StwOval *o = &g_stwF.oval;
        const float *vp = g_stwF.vp;
        const float x0 = o->cx - o->rx - 2, y0 = o->cy - o->ry - 2, x1 = o->cx + o->rx + 2, y1 = o->cy + o->ry + 2;
        SpVtx v[6];
        g_stwMarked = 0;
        StwRect(v, x0 < vp[0] ? vp[0] : x0, y0 < vp[1] ? vp[1] : y0, x1 > vp[0] + vp[2] ? vp[0] + vp[2] : x1, y1 > vp[1] + vp[3] ? vp[1] + vp[3] : y1, 0, 0);
        if (!StwDraw(dev, STWD_ERASE, NULL, v, 6)) StwFail("the opening's mark could not be taken away");
    }
}
static int StwClip(void *dev, const float (*p)[4], int n)
{
    int i;
    for (i = 0; i < n && i < STW_PLANES + 1; ++i)  // (a device that cannot tell them: nothing to put back)
        if (!(g_stwClipKept >> i & 1) && SUCCEEDED(((WartClipPlane_t)VT(dev, 49 /*GetClipPlane*/))(dev, (DWORD)i, g_stwClipKeep[i]))) g_stwClipKept |= 1u << i;
    for (i = 0; i < n; ++i)
        if (FAILED(((WartClipPlane_t)VT(dev, 48 /*SetClipPlane*/))(dev, (DWORD)i, (float *)p[i]))) {
            STW_SETRS(dev, 152, 0);  // no clip: the part stands whole in the opening
            StwFail("the device refused a clip plane");
            return 0;
        }
    STW_SETRS(dev, 152, (1u << n) - 1);
    return 1;
}
// The part in its pieces. The game's own function always runs at least once and outside our __try: its own faults stay the game's.
static void __cdecl StwCut(int lit)
{
    void *dev = DEV;
    const int floor = g_stwPart[g_stwCur].verdict == STWP_CUT_FLOOR;
    int go = 0;
    g_stwBusy = 1;
    g_stwFnNow = g_stwFn[lit != 0];
    __try {
        go = StwBegin(dev);
        if (!go) StwEnd(dev);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        go = 0;
        StwDie("a fault while marking the opening");
    }
    StwCallPart();  // outside the oval (or, without a mark, all of it)
    if (go) {
        __try {
            StwStencil(dev, 3 /*EQUAL*/);
            go = StwClip(dev, (const float(*)[4])g_stwF.clip, g_stwF.pl.n + 1) ? 1 : 2;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            StwDie("a fault while setting the clip planes");
            go = 2;
        }
        StwCallPart();  // in the oval: what stays (go 2: all of it)
        if (go == 1 && floor) {
            __try {
                go = StwClip(dev, (const float(*)[4])g_stwF.clipFloor, 1);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                StwDie("a fault while setting the floor's clip plane");
                go = 0;
            }
            StwCallPart();  // in the oval: her floor
        }
        {
            static int s_said;
            if (!s_said && g_stwF.pl.blocked) {
                s_said = 1;
                Log("see through walls: first opening (room %lu:%lX): the eye %.0f past %s, %d plane(s), %.1f times her outline, %d room part(s) known%s",
                    g_stwRoom >> 16, g_stwRoom & 0xFFFF, g_stwF.pl.past, g_stwF.pl.outside ? "the room's wall or ceiling" : "something in the room", g_stwF.pl.n,
                    g_stwOpen, g_stwPartN, g_stwMore ? " (more than the table holds: the rest stays whole)" : "");
            }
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
    if (!g_stwIn || !g_stwF.act || !g_stwF.fromOk || age < 0 || age > 2 || eye == s_from || !(CamDist2(eye, g_stwF.eye) < 3600.0f)) return eye;
    if (!StwOpening(&g_stwF.pl, g_stwF.chest, eye, s_from)) return eye;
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
